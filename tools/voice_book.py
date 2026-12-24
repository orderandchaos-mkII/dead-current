#!/usr/bin/env python3
"""Load the released cast and its cue sheets for offline editing and review."""
import argparse
from hashlib import sha256
import json
import re

import dialogue

ROOT = dialogue.root
SOURCE = dialogue.source / "scripts"
REVIEW = dialogue.folder / "review"
TAKES = dialogue.folder / "takes"
KEYS = "wire lamp mire switch line warden relief registry stairs boat watch".split()
# The two listener perspectives use one master and distinct runtime processing.
MOUTH = {k: (1, 2) for k in KEYS}

def swallowed(t):
    if t['scene'] != 'terror':
        return False
    if 'mouth' in t:
        return t['mouth']
    key = KEYS[t['role']]
    return t['id'] in {f'{key}-terror-{n:02d}' for n in MOUTH[key]}


# Order is the DCV3 editing ABI, including categories available to imports.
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
PILOT = [("heard","contact","terror")] * len(KEYS)
FIELD = {
    'terror': 'Grab Taken', 'heard': 'Steps Shots', 'fight': 'Incoming Reload Fighting StillUp Pinned Heavy',
    'hurt': 'Wound Bitten', 'lost': 'Lost', 'horror': 'Horror Operator Listener Hart Porter Bell Moth Collector Negative Kiln Closing Down',
    'rasp': 'Rasp', 'venin': 'Venin', 'halo': 'Halo', 'canker': 'Canker', 'hunt': 'Run',
    'call': 'Cover Hold Check Flank Rear Support Together Split Break Infighting',
    'answer': 'Ack Set Blocked', 'loss': 'Ally'
}
SCENE = {key: (scene, n) for scene, labels in FIELD.items()
         for n, key in enumerate(labels.split(), 1)}
# Warden has the entire vocabulary. Keep the specific event separate from
# its review category so "shots fired" cannot be selected for a footstep.
CALLS = [line.split(' | ',1)[0] for line in (SOURCE/'warden.txt').read_text().splitlines()]
ORDINALS = {SCENE[key]: n for n,key in enumerate(CALLS,1)}


def command(t):
    if 'beat' in t:  # Independently imported recording
        return 0
    suffix = t['id'].rsplit('-',1)[-1]
    return ORDINALS.get((t['scene'],int(suffix)),0) if suffix.isdecimal() else 0


def field_tone(command_number):
    call = CALLS[command_number-1]
    if call == 'Steps':
        return 0
    if call in ('Grab','Taken','Wound','Bitten'):
        return 2
    return 1


def caption(text):
    return re.sub(r'\s+', ' ', re.sub(r'\[.*?\]\s*', '', text)).strip()

def entry(role,scene,number,performance,pilot=None):
    actor=dialogue.cast[role]
    key=KEYS[role]+"-"+scene+"-"+str(number).zfill(2)
    prompt=performance['text']
    words=caption(prompt)
    if not words or '[' in words or ']' in words or len(prompt)>200:
        raise ValueError(f"Check {key} {prompt}")
    body=json.dumps({'text':prompt},separators=(',',':'),ensure_ascii=False)
    digest=sha256((actor['voice']+' '+body).encode()).hexdigest()[:14]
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
        role_start=len(lines)
        for line in (SOURCE/(castkey+'.txt')).read_text().splitlines():
            label,text=line.split(' | ',1)
            scene,number=SCENE[label]
            take=entry(role,scene,number,dict(cue=label,text=text))
            if command(take)!=len(lines)-role_start+1:
                raise ValueError(f'Check event order in {castkey}.txt at {label}')
            lines.append(take)
    if len({t['id'] for t in lines})!=len(lines):
        raise ValueError('Duplicate role and cue')
    return lines


def take_id(row):
    return row['id']+'-'+row['hash']

def raw_path(row):
    return TAKES/(take_id(row)+'.pcm')

def prepare(chosen):
    lines=book(chosen)
    missing=[take_id(row) for row in lines if row['pilot'] is None and not raw_path(row).is_file()]
    print(f"{len(lines)} scripted performances, {len(missing)} missing local sources.")
    if missing:
        print('First missing source',missing[0])


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('names',nargs='*',metavar="VOICE",help=', '.join(KEYS))
    opts=ap.parse_args()
    prepare(opts.names or KEYS)
