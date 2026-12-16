#!/usr/bin/env python3
"""Read the district cast and generate a resumable, offline list of recording requests.
No network or API credentials are used by this command. IDs survive re-recordings.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
import sys

import dialogue

ROOT = dialogue.root
SOURCE = dialogue.source / "scripts"
SESSION = ROOT / "build/vo/cast"
REVIEW = dialogue.folder / "review"
TAKES = dialogue.folder / "takes"
KEYS = "wire lamp mire switch line warden relief registry stairs boat watch".split()
# The two listener perspectives use one master and distinct runtime processing.
MOUTH = {'wire': (3, 2), 'lamp': (0, 2), 'mire': (1, 3), 'switch': (5, 1),
         'line': (2, 0), 'warden': (5, 4), 'relief': (1, 0), 'registry': (1, 4),
         'stairs': (1, 0), 'boat': (3, 1), 'watch': (1, 2)}


def swallowed(t):
    if t['scene'] != 'terror':
        return False
    if 'mouth' in t:
        return t['mouth']
    key = KEYS[t['role']]
    return t['id'] in {f'{key}-terror-{n:02d}' for n in MOUTH[key]}


# For paired challenges the ordinal means sound, direction, injury, sight of
# a creature, departure. Partners can answer without knowing the exact prompt.
DIRECTIONS = {
    "idle": (8, "Off duty", "muttering to yourself", "conversational", "quietly"),
    "loot": (4, "Searching a bag", "under your breath", "muttering"),
    "heard": (5, "Heard a noise", "whispers", "low, suspicious", "hushed"),
    "sweep": (5, "Investigating", "quietly", "urgent whisper", "softly"),
    "shadow": (4, "Possible movement", "whispers", "nervous whisper"),
    "clear": (4, "False alarm", "relieved", "quietly", "exhales"),
    "contact": (5, "Raider spotted", "shouts", "commanding", "urgent"),
    "hunt": (5, "Closing in", "calling out", "coldly", "taunting"),
    "lost": (4, "Lost contact", "frustrated", "breathless", "worried"),
    "fight": (5, "Under pressure", "shouts", "angry", "urgent shout"),
    "hurt": (5, "Wounded", "pained", "gasps", "breathless"),
    "spent": (4, "Out of breath", "panting", "breathing heavily"),
    "horror": (5, "Horror nearby", "fearful whisper", "barely audible", "whispers"),
    "rasp": (2, "Rasp rush", "urgent shout", "alarmed"),
    "venin": (2, "Venin poison", "shouts", "struggling to breathe"),
    "halo": (2, "Halo charge", "urgent", "shouts"),
    "canker": (2, "Canker bile", "alarmed", "disgusted"),
    "terror": (5, "Horror attack", "screaming in terror", "terrified", "panicking"),
    "loss": (4, "Somebody down", "shaken", "quietly", "shocked"),
    "call": (5, "Ask a partner", "hushed", "urgent", "worried", "whispering", "calling out"),
    "answer": (5, "Answer a partner", "quietly", "urgent", "winded", "whispers", "calling out"),
    "signal": (4, "Doors and signals", "softly", "quietly", "urgent shout", "relieved"),
    "last": (3, "Last breath", "fading", "weakly", "whispers"),
    "bluff": (5, "Bluff", "friendly", "nervous", "persuasive"),
    "mercy": (4, "Plead", "pleading", "frantic", "desperate"),
    "tease": (5, "Taunt", "teasing", "mocking", "amused", "coldly"),
    "truce": (4, "Offer a truce", "gently", "conversational", "relieved"),
    "extract": (2, "Leaving together", "urgent shout", "breathless"),
}
PILOT = [
    ("heard","bluff","hurt"), ("heard","tease","terror"), ("heard","bluff","terror"),
    ("shadow","tease","terror"), ("heard","contact","terror"), ("heard","contact","terror"),
    ("shadow","contact","terror"), ("clear","hunt","terror"), ("clear","tease","terror"),
    ("shadow","hunt","terror"), ("heard","contact","terror"),
]
def caption(text):
    return re.sub(r'\s+', ' ', re.sub(r'\[.*?\]\s*', '', text)).strip()

def entry(role,scene,number,performance,pilot=None):
    actor=dialogue.cast[role]
    key=KEYS[role]+"-"+scene+"-"+str(number).zfill(2)
    prompt=performance['text']
    words=caption(prompt)
    if not words or '[' in words or ']' in words or len(prompt)>200:
        raise ValueError(f"Check {key} {prompt}")
    payload=dict(text=prompt, model_id="eleven_v4",
                 voice_settings=dict(stability=.5,similarity_boost=.85),
                 seed=performance.get('seed',int(sha256(key.encode()).hexdigest()[:7],16)))
    body=json.dumps(payload,separators=(',',':'),ensure_ascii=False)
    digest=sha256((actor['id']+' '+body).encode()).hexdigest()[:14]
    return {'id':key,'role':role,'scene':scene,'cue':performance.get('cue',DIRECTIONS[scene][1]),
            'words':words,'pilot':pilot,'hash':digest,'body':body}

def book(chosen=KEYS):
    lines=[]
    if len(set(chosen))!=len(chosen):raise ValueError("Select each voice once")
    for castkey in chosen:
        role=KEYS.index(castkey)
        actor=dialogue.cast[role]
        for n,scene in enumerate(PILOT[role]):
            lines.append(entry(role,scene,0,actor['lines'][n],role*3+n))
        script=(SOURCE/(castkey+'.txt')).read_text().strip()
        sections=re.split(r'^## ([a-z]+)\s*$',script,flags=re.M)
        expected=list(DIRECTIONS)[:28 if role<5 else 23]
        if sections[0] or sections[1::2]!=expected:
            raise ValueError(f"Missing or reordered scenes in {castkey}")
        for scene,content in zip(sections[1::2],sections[2::2]):
            rows=content.strip().splitlines()
            size,_,*tone=DIRECTIONS[scene]
            if len(rows)!=size:raise ValueError(f"{castkey} / {scene} expected {size} takes, got {len(rows)}")
            for i,row in enumerate(rows):
                if not row or row!=row.strip():raise ValueError(f"Whitespace at {castkey}/{scene}/{i}")
                if not row.startswith('['):
                    row='['+tone[i%len(tone)]+'] '+row
                lines.append(entry(role,scene,i+1,dict(text=row)))
    if len({l['id'] for l in lines})!=len(lines): raise ValueError('Duplicate recording IDs')
    return lines

def take_id(row):
    return row['id']+'-'+row['hash']

def raw_path(row):
    return TAKES/(take_id(row)+'.pcm')

def prepare(chosen):
    lines=book(chosen)
    queue=[]
    samples=dialogue.unpack()
    SESSION.mkdir(exist_ok=True,parents=True)
    TAKES.mkdir(exist_ok=True,parents=True)
    captions={}
    for line in lines:
        who=KEYS[line['role']]
        cleaned=re.sub('[^a-z0-9]','',line['words'].lower())
        if cleaned in captions:
            raise ValueError(f"Repeated line {captions[cleaned]} / {line['id']} - {line['words']}")
        captions[cleaned]=line['id']
        if line['pilot'] is not None:
            if not samples[line['pilot']]:raise ValueError('Missing audition')
            continue
        stem=take_id(line)
        path=raw_path(line)
        if path.exists():
            if path.stat().st_size<4800 or path.stat().st_size%2:raise ValueError(f"Damaged take {stem}")
            continue
        payload=line['body']
        (SESSION/(stem+'.json')).write_text(payload)
        queue.append((stem,dialogue.cast[line['role']]['id'],len(json.loads(payload)['text'])))
    (SESSION/('queue-'+('-'.join(chosen) if len(chosen)<len(KEYS) else 'all')+'.json')).write_text(json.dumps(queue))
    print(f"{len(lines)} lines, {len(lines)-len(queue)} in hand, {len(queue)} requests for {sum(q[2] for q in queue):,} characters.")
if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('names',nargs='*',metavar="VOICE",help=', '.join(KEYS))
    opts=ap.parse_args()
    prepare(opts.names or KEYS)
