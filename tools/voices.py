#!/usr/bin/env python3
"""Build, inspect and edit the local Dead Current dialogue bank. No service calls."""
import argparse
import csv
import hashlib
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import wave
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import dialogue as d
import voice_book as book
import voice_imports
import voice_selection
import voice_review as review

ROOT = d.root
BASE = d.folder
BUILD = ROOT / 'build'
BANK = 'cast.dcv'
# DCV2 header and fixed-size directory. Integers are little-endian. See src/cast.cpp.
HEADER = struct.Struct('<4sIIII')
RECORD = struct.Struct('<IIIIHHBBBB64s168s')
TONES = ('whisper', 'call', 'yell')
SCENES = tuple(book.DIRECTIONS)
LIMIT = 8192
swallowed=book.swallowed

# Specific calls for the post to send another patrol. All other fight lines
# are reserved for general combat, including newly imported untagged takes.
HELP = {'warden': (2,), 'relief': (2,), 'registry': (3,), 'stairs': (2,4,5),
        'boat': (5,), 'watch': (2,4)}


def beat(t):
    if 'beat' in t:
        return t['beat']
    key = book.KEYS[t['role']]
    if t['scene']=='hurt':
        # 0 any injury, 1 torso/head, 2 arm, 3 leg.
        return {'wire-hurt-01':2, 'wire-hurt-04':3, 'lamp-hurt-02':1,
                'lamp-hurt-05':1, 'mire-hurt-03':2, 'switch-hurt-01':2,
                'switch-hurt-02':2, 'switch-hurt-03':3, 'line-hurt-02':2,
                'line-hurt-04':3, 'line-hurt-05':1}.get(t['id'],0)
    if t['scene']=='fight' and key in HELP:
        return int(t['id'] in {f'{key}-fight-{n:02d}' for n in HELP[key]})
    return int(t['id'].rsplit('-',1)[1])


TRIGGERS = dict(zip(SCENES, (
    'Quiet patrol', 'Container search', 'Heard movement', 'Investigating a sound',
    'Partial sighting', 'Search ended', 'Raider recognised', 'Chasing a raider',
    'Contact lost', 'Under pressure', 'Wounded', 'Recovering from a run',
    'Horror detected', 'Rasp wind-up', 'Venin wind-up', 'Halo wind-up', 'Canker wind-up',
    'Horror inflicted damage', 'Nearby ally fell', 'Question to partner', 'Response to partner',
    'Door, disturbed loot, siren or exit', 'Last breath',
    'Feigning a truce', 'Wounded raider pleading', 'Raider taunt', 'Player truce', 'Extraction call',
)))


def digest(b):
    return hashlib.sha256(b).hexdigest()


def read(path, default=None):
    if default is not None and not path.exists():
        return default
    return json.loads(path.read_bytes())


def relative(p):
    try:
        return str(p.relative_to(ROOT))
    except ValueError:
        return str(p)


def wire_id(row):
    # A different performance of the same named line must not silently play
    # on a client with an older bank. Zero selects the legacy pilot command.
    return int(row['hash'][:8],16) & 0x7fffffff


def master(folder, take, actor):
    name = take['id']
    path = folder / 'masters' / (name+'.wav')
    with wave.open(str(path),'rb') as w:
        n = w.getnframes()
        if w.getparams()[:3] != (1,2,24000) or not 2400 <= n <= 192000:
            raise ValueError(f'{name} needs a mono 24 kHz signed 16-bit master under 8 s')
        pcm = w.readframes(n)
    if len(pcm) != n*2 or review.performance_hash(name, actor['voice'], take['words'], pcm) != take['hash']:
        raise ValueError(f'Changed or damaged master {path}. Import it as a new take.')
    return pcm


def verify_packets(encoded, frames):
    skip, = struct.unpack_from('<H',encoded)
    if skip > 480:
        raise ValueError('Invalid decoder delay')
    offset = 2
    for _ in range((frames+skip+479)//480):
        size, = struct.unpack_from('<H',encoded,offset)
        if not 1 <= size <= 1275:
            raise ValueError('Invalid packet size')
        offset += 2 + size
    if offset != len(encoded):
        raise ValueError('Truncated packets')
    return skip


class Library:
    def __init__(self, folder=BASE, build=BUILD):
        self.folder = folder
        self.build = build
        self.directory = folder/'bank'
        self.state_path = self.directory/'library.json'
        self.cache = folder/'encoded'
        self.deck = read(folder/'catalogue.json')
        self.state = read(self.state_path,dict(mode='development', disabled=[], reviews={}))
        if (self.state.get('mode') not in ('development','approved') or
                not isinstance(self.state.get('disabled'),list) or not isinstance(self.state.get('reviews'),dict)):
            raise ValueError('Unrecognised library settings')
        self.actors = self.deck['actors']
        if [a['key'] for a in self.actors] != book.KEYS or tuple(self.deck['scenes']) != SCENES:
            raise ValueError('Unexpected cast or cue order. Rebuild the voice catalogue.')
        self.takes = {}
        keys = set()
        for t in self.deck['takes']:
            name = t['id']
            key = wire_id(t)
            if (not re.fullmatch('[a-z][a-z0-9-]{1,62}', name) or name in self.takes or
                not key or key in keys or t['scene'] not in SCENES or not 0 <= t['role'] < len(self.actors)):
                raise ValueError(f'Duplicate or invalid line {name}')
            if not name.startswith(book.KEYS[t['role']]+'-'+t['scene']+'-'):
                raise ValueError(f'Inconsistent character or cue for {name}')
            keys.add(key)
            self.takes[name] = t
        self.originals = {r['id']: r for r in book.book()}
        self.encoder = build/'voice-encode'

    def decision(self,t):
        status = self.state['reviews'].get(t['id'],{})
        return status if status.get('hash') == t['hash'] else {}

    def why(self,t):
        if t['id'] in self.state['disabled']:
            return 'disabled'
        verdict = self.decision(t).get('verdict','pending')
        if verdict == 'ditched':
            return 'ditched'
        if self.state['mode'] == 'approved' and verdict != 'approved':
            return 'pending'
        return ''

    def encode(self, t):
        pcm = master(self.folder,t,self.actors[t['role']])
        path = self.cache / (t['id']+'-'+t['hash'][:16]+'-48k.opus-packets')
        cached = path.is_file()
        data = path.read_bytes() if cached else b''
        if len(data)<36 or hashlib.sha256(data[32:]).digest() != data[:32]:
            encoded = subprocess.check_output([self.encoder],input=pcm)
            verify_packets(encoded,len(pcm)//2)
            review.put(path,hashlib.sha256(encoded).digest()+encoded)
            cached = False
        else:
            encoded = data[32:]
        skip = verify_packets(encoded,len(pcm)//2)
        return (t,encoded[2:],len(pcm)//2,skip,cached)

    def source(self,t):
        row = self.originals.get(t['id'])
        if not row:
            return self.folder/'imports'/(t['id']+'.wav')
        if row['pilot'] is not None:
            return d.bank
        return self.folder/'takes'/(book.take_id(row)+'.pcm')

    def index_row(self,t):
        key, actor = t['id'], self.actors[t['role']]
        reason = self.why(t)
        scene = t['scene']
        tone = review.projection(t)
        pilot = self.originals.get(key,{}).get('pilot')
        text_file = d.source/'cast.json' if pilot is not None else book.SOURCE/(actor['key']+'.txt')
        if key not in self.originals:
            text_file = self.folder/'imports'/(key+'.json')
        return dict(id=key, role=actor['key'], name=actor['name'], character=actor['role'], actor=actor['voice'],
                    scene=scene, beat=beat(t), mouth=swallowed(t),
                    trigger=('Call for help' if scene=='fight' and actor['key'] in HELP and beat(t)==1
                             else TRIGGERS[scene]+(' / Undertide grab' if swallowed(t) else '')),
                    wheel=TONES[tone] if t['role']<5 else '',
                    range=TONES[tone], enabled=not bool(reason), excluded=reason,
                    verdict=self.decision(t).get('verdict','pending'), words=t['words'],
                    direction=t['direction'], wire=wire_id(t), hash=t['hash'],
                    script=relative(text_file), source=relative(self.source(t)),
                    master=relative(self.folder/'masters'/(key+'.wav')), offset='', bytes='', samples='')

    def bake(self,jobs=5):
        if not self.encoder.is_file():
            raise ValueError(f'Build the local encoder first with cmake --build {self.build} --target voice-encode')
        self.directory.mkdir(parents=True,exist_ok=True)
        self.cache.mkdir(parents=True,exist_ok=True)
        index, audio = bytearray(), bytearray()
        report = {key:self.index_row(t) for key,t in self.takes.items()}
        active = [t for t in self.takes.values() if report[t['id']]['enabled']]
        if len(active)>LIMIT:
            raise ValueError(f'More than {LIMIT} active takes')
        updated = 0
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            for t,block,samples,skip,cached in pool.map(self.encode,active):
                name = t['id']
                details = report[name]
                key = name.encode('ascii')
                words = t['words'].encode('utf-8')
                if not 0<len(words)<168 or b'\0' in words:
                    raise ValueError(f'Invalid or overlong caption for {name}')
                ordinal = beat(t)
                tone = review.projection(t)
                index.extend(RECORD.pack(wire_id(t),len(audio),len(block),samples,skip,ordinal,
                                         t['role'],tone,SCENES.index(t['scene']),int(t['pilot']) | (2*int(swallowed(t))),key,words))
                details.update(offset=HEADER.size+len(active)*RECORD.size+len(audio),bytes=len(block),samples=samples)
                audio.extend(block)
                updated += int(not cached)
        crc = zlib.crc32(audio,zlib.crc32(index))
        payload = HEADER.pack(b'DCV2',len(active),len(index),len(audio),crc) + index + audio
        if len(payload)>256*1024*1024:
            raise ValueError('Cast bank exceeds the runtime limit')
        sheet = io.StringIO()
        fields = list(next(iter(report.values())))
        writer = csv.DictWriter(sheet,fieldnames=fields)
        writer.writeheader()
        for item in report.values():
            writer.writerow({k:"'"+v if isinstance(v,str) and v.lstrip().startswith(('=', '+', '-', '@')) else v
                             for k,v in item.items()})
        manifest = dict(bank=BANK, mode=self.state['mode'], active=len(active), stored=len(report),
                        sha256=digest(payload), fingerprint=crc, entries=list(report.values()))
        review.put(self.directory/BANK,payload)
        review.put(self.directory/'lines.csv',sheet.getvalue().encode('utf-8-sig'))
        review.put(self.directory/'index.json',json.dumps(manifest,ensure_ascii=False,indent=1).encode())
        review.put(self.state_path,json.dumps(self.state,ensure_ascii=False,indent=1).encode())
        print(f"Packed {len(active)}/{len(report)} voices in {len(payload)/1e6:.2f} MB. "
              f"{updated} new encodes, {len(active)-updated} reused.")
        return manifest

    def disable(self,ids,hide):
        unknown=set(ids)-self.takes.keys()
        if unknown:
            raise ValueError('Unknown take ID ' + ', '.join(sorted(unknown)))
        current=set(self.state['disabled'])
        self.state['disabled']=sorted(current.union(ids) if hide else current.difference(ids))

    def apply(self,backup):
        if not isinstance(backup,dict):
            raise ValueError('Expected a complete Voice Review backup')
        groups=voice_selection.check(backup,self.deck)
        # Replacing a judgement with "pending" must also work after undo.
        self.state['reviews']={
            row['id']:dict(hash=row['hash'],verdict=verdict,note=row['note'])
            for verdict,rows in groups.items() for row in rows if verdict!='pending' or row['note']}
        print(', '.join(f'{len(rows)} {k}' for k,rows in groups.items()))

    def show(self,query):
        results=[]
        for t in self.takes.values():
            entry=self.index_row(t)
            fields=('id','name','actor','role','scene','words','trigger')
            if query.casefold() in ' '.join(entry[k] for k in fields).casefold():
                results.append(entry)
        if query in self.takes:
            key=self.index_row(self.takes[query])
            current=read(self.directory/'index.json',dict(entries=[]))
            for row in current['entries']:
                if row['id']==query and row['hash']==key['hash']:
                    key.update({f:row[f] for f in ('offset','bytes','samples')})
                    break
            print(json.dumps(key,ensure_ascii=False,indent=2))
        else:
            for r in results:
                print(r['id'],r['excluded'] or 'active',r['words'],sep='\t')
            print(len(results),'performances')

    def add(self,data,**details):
        meta=voice_imports.describe(data=data,**details)
        key=meta['id']
        directory=self.folder/'imports'
        directory.mkdir(parents=True,exist_ok=True)
        wav=directory/(key+'.wav')
        info=wav.with_suffix('.json')
        if key in self.takes or key in self.originals or wav.exists() or info.exists():
            raise ValueError('That ID is already in use. Choose a different --slug for a new performance.')
        if len(self.takes)>=LIMIT:
            raise ValueError('Voice catalogue full')
        voice_imports.pcm(data) # validate before touching any recording
        if not shutil.which('lame') or not review.ROOM.is_file():
            raise ValueError('Install LAME and build voice-room first')
        with tempfile.TemporaryDirectory(dir=directory) as tmp:
            temp=Path(tmp)/wav.name
            temp.write_bytes(data)
            row=voice_imports.row(meta,temp)
            t=review.render((row,None,review.build_monitor()))
            if not wire_id(t) or any(wire_id(v)==wire_id(t) for v in self.takes.values()):
                raise ValueError('Duplicate recording fingerprint. Use a different --slug.')
            for mode in ('room','inside','outside'):
                review.mixes([t],1,mode)
            temp.rename(wav)
            review.put(info,json.dumps(meta,ensure_ascii=False,indent=2).encode())
        self.takes[key]=t
        self.deck['takes'].append(t)
        self.deck['edition']=digest(''.join(t['hash'] for t in self.takes.values()).encode())
        review.put(self.folder/'catalogue.json',json.dumps(self.deck,ensure_ascii=False,separators=(',',':')).encode())
        print('Added',key)
        return key


def sync(lib):
    """The target stages the bank and re-signs the macOS app after copying."""
    target='mac-app' if sys.platform=='darwin' else 'dead-current'
    subprocess.run(['cmake','--build',lib.build,'--parallel','5','--target',target],check=True)
    path=lib.build/'assets'/BANK
    if not path.is_file() or digest(path.read_bytes())!=digest((lib.directory/BANK).read_bytes()):
        raise ValueError('Bank baked locally but not staged. Check DC_PRIVATE_VOICES and DC_CAST_BANK in CMake.')
    subprocess.run([lib.build/'dead-current','--voice-check'],cwd=ROOT,check=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    actions=parser.add_subparsers(dest='action',required=True)
    find=actions.add_parser('find',help='Search captions, roles and triggers or show one ID')
    find.add_argument('query')
    for name in ['bake','add','apply','remove','restore']:
        p=actions.add_parser(name)
        p.add_argument('--bank-only',action='store_true',help='Skip the local native and Mac rebuild')
        p.add_argument('--jobs',type=int,choices=range(1,17),default=5)
        if name in ('bake','apply'):
            mode=p.add_mutually_exclusive_group()
            mode.add_argument('--approved-only',dest='mode',action='store_const',const='approved')
            mode.add_argument('--development',dest='mode',action='store_const',const='development')
        if name in ('remove','restore'):
            p.add_argument('ids',nargs='+')
        if name=='apply':
            p.add_argument('backup',type=Path,help='Complete JSON backup exported by Voice Review')
        if name=='add':
            p.add_argument('role',choices=book.KEYS)
            p.add_argument('scene',choices=SCENES)
            p.add_argument('wav',type=Path)
            p.add_argument('caption')
            p.add_argument('--slug',help='Unique suffix, defaults to a fingerprint of this WAV')
            p.add_argument('--direction',default='live take')
            p.add_argument('--beat',type=int,help='Matching prompt or signal number')
            p.add_argument('--tone',choices=TONES)
            p.add_argument('--mouth',action='store_true',help='Terror take eligible for an Undertide grab')
    args=parser.parse_args()
    try:
        lib=Library()
        if args.action=='find':
            lib.show(args.query)
            return
        if getattr(args,'mode',None):
            lib.state['mode']=args.mode
        if args.action=='apply':
            lib.apply(read(args.backup))
        elif args.action in ('remove','restore'):
            lib.disable(args.ids,args.action=='remove')
        elif args.action=='add':
            lib.add(args.wav.read_bytes(),role=args.role,scene=args.scene,words=args.caption,
                    slug=args.slug,direction=args.direction,beat=args.beat,
                    tone=None if args.tone is None else TONES.index(args.tone),mouth=args.mouth)
            review.assemble(True)
        lib.bake(args.jobs)
        if not args.bank_only:
            sync(lib)
    except (OSError,ValueError,KeyError,EOFError,wave.Error,subprocess.CalledProcessError) as e:
        parser.error(str(e))


if __name__=='__main__':
    main()
