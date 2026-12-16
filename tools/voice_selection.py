#!/usr/bin/env python3
"""Prepare an offline handoff from a Voice Review JSON backup. Never alters the game."""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import shutil
import tempfile
import wave

import dialogue
from voice_review import MASTERS, performance_hash

FOLDER = dialogue.folder
FORMAT = 'dead-current/review/1'


def sheet(path, rows):
    def cell(text):
        return "'" + text if text.lstrip().startswith(('=', '+', '-', '@')) else text

    with path.open('w', newline='', encoding='utf-8-sig') as out:
        data = csv.writer(out)
        fields = ('id', 'voice', 'role', 'situation', 'direction', 'line', 'note', 'hash')
        data.writerow(fields)
        for row in rows:
            data.writerow([cell(row[k]) for k in fields])


def check(backup, deck):
    if backup.get('format') != FORMAT or backup.get('edition') != deck['edition']:
        raise ValueError('Different review edition. Import the backup in the current deck and export again.')
    decisions = backup.get('decisions')
    if not isinstance(decisions, list) or len(decisions) != len(deck['takes']):
        raise ValueError('Use a complete JSON backup including the remaining unreviewed takes.')
    lookup = {t['id']: t for t in deck['takes']}
    groups = {'approved': [], 'ditched': [], 'pending': []}
    for r in decisions:
        key = r.get('id') if isinstance(r, dict) else None
        t = lookup.pop(key, None) if isinstance(key, str) else None
        if not t or not re.fullmatch(r'[a-z][a-z0-9-]{1,62}', key) or r.get('hash') != t['hash']:
            raise ValueError(f'Unknown, changed or repeated performance {key}')
        verdict = r.get('verdict')
        note = r.get('note')
        if not isinstance(verdict, str) or verdict not in groups or not isinstance(note, str) or len(note)>500:
            raise ValueError(f'Invalid decision for {key}')
        a = deck['actors'][t['role']]
        groups[verdict].append(dict(id=key, hash=t['hash'], voice=a['name'], role=a['role'],
            character=a['key'], situation=deck['scenes'][t['scene']], scene=t['scene'],
            direction=t['direction'], line=t['words'], note=note, pilot=t['pilot']))
    return groups


def stage(filename, folder=FOLDER, masters=MASTERS):
    source = filename.read_bytes()
    deck = json.loads((folder/'catalogue.json').read_bytes())
    backup = json.loads(source)
    if not isinstance(backup, dict):
        raise ValueError('Choose a Voice Review JSON export.')
    groups = check(backup, deck)
    root = folder/'selections'
    root.mkdir(exist_ok=True)
    out = root / ('review-' + sha256(source).hexdigest()[:16])
    if out.exists():
        raise FileExistsError(f'This exact backup was already staged at {out}')
    # A partial copy never appears as a finished selection.
    with tempfile.TemporaryDirectory(dir=root) as temp:
        stage = Path(temp)
        for item in groups['approved']:
            key = item['id']
            name = key+'.wav'
            relative = Path('approved',item['character'],name)
            target = stage / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(masters/name, target)
            with wave.open(str(target), 'rb') as f:
                if (f.getnchannels(), f.getsampwidth(), f.getframerate()) != (1,2,24000):
                    raise ValueError(f'Invalid master format for {key}')
                samples = f.getnframes()
                raw = f.readframes(samples)
            voice = next(a['voice'] for a in deck['actors'] if a['key'] == item['character'])
            digest = performance_hash(key, voice, item['line'], raw)
            if digest != item['hash'] or len(raw) != samples*2:
                raise ValueError(f'Damaged or changed master for {key}')
            item.update(path=relative.as_posix(), samples=samples)
        manifest = dict(edition=deck['edition'], rate=24000,
                        counts={k:len(v) for k,v in groups.items()}, takes=groups['approved'])
        (stage/'approved.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
        sheet(stage/'retakes.csv',groups['ditched'])
        sheet(stage/'pending.csv',groups['pending'])
        (stage/'decisions.json').write_bytes(source)
        stage.rename(out)
    return out, manifest['counts']


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('backup', type=Path, help='JSON downloaded from Export → Save complete backup')
    args = parser.parse_args()
    try:
        path, counts = stage(args.backup)
        print('Selection', path)
        print(', '.join(f'{v} {k}' for k, v in counts.items()))
    except (ValueError, OSError, wave.Error, EOFError) as error:
        parser.error(str(error))
