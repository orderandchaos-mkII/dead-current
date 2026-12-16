#!/usr/bin/env python3
"""Build Dead Current's private voice deck. Never contacts a service or writes game data."""
from concurrent.futures import ProcessPoolExecutor
from hashlib import sha256
from pathlib import Path
from array import array
import argparse
import io
import json
import os
import re
import shutil
import struct
import wave
import subprocess
import zipfile

import dialogue as d
import voice_book as v
import voice_imports

MONITOR = d.root / 'build/voice-monitor'
MASTERS = d.folder / 'masters'
SOURCE = d.source / 'review'
DEST = v.REVIEW
TITLE = 'Dead Current - Voice Review'
ENCODER = ['lame', '--silent', '-r', '--little-endian', '-m', 'm', '-s', '48', '-b', '128', '-']


def sha(data):
    return sha256(data).hexdigest()


def put(path, data):
    tmp = path.with_suffix(path.suffix + '.new')
    tmp.write_bytes(data)
    tmp.replace(path)


def read_json(path):
    try:
        return json.loads(path.read_bytes())
    except (OSError, ValueError):
        return {}


def performance_hash(key, voice, words, pcm):
    return sha(pcm + json.dumps([key, voice, words]).encode())


def render(args):
    row, pilot, version = args
    key = row['id']
    actor = d.cast[row['role']]
    raw = (voice_imports.pcm(Path(row['imported']).read_bytes()) if 'imported' in row
           else pilot if pilot is not None else v.raw_path(row).read_bytes())
    cache = MASTERS / (key + '.json')
    wav = MASTERS / (key + '.wav')
    source = sha(raw + (version + row['hash'] + actor['filter']).encode())
    prior = read_json(cache)
    if prior.get('source') == source:
        files = prior['files']
        if all((d.folder / f).is_file() and sha((d.folder / f).read_bytes()) == s
               for f, s in files.items()):
            return prior['take']
    if len(raw) % 2 or not 4800 <= len(raw) < 8 * 48000:
        raise ValueError(f'Invalid recording length for {key}')
    if max(map(abs, d.samples(raw))) < 100:
        raise ValueError(f'Silent recording for {key}')
    pcm = raw if pilot is not None else d.master({}, raw)
    a = d.samples(pcm)
    n = len(a)
    if n < d.rate // 4 or max(map(abs, a)) >= 32767:
        raise ValueError(f'Short or overloaded master for {key}')
    # The decision refers to this specific performance, speaker and wording.
    # A re-recording or corrected caption invalidates only that decision.
    digest = performance_hash(key, actor['voice'], row['words'], pcm)
    stem = key + '-' + source[:16]
    peaks = [round(100 * max(map(abs, a[j*n//116:(j+1)*n//116])) / 32768)
             for j in range(116)]
    direction = re.findall(r'\[([^\]]+)\]', json.loads(row['body'])['text'])
    take = dict(id=key, hash=digest, file=stem, role=row['role'], scene=row['scene'],
                words=row['words'], direction=' / '.join(direction),
                length=round(n/d.rate, 4), peaks=peaks, pilot=pilot is not None)
    if 'imported' in row:
        take.update(beat=row['beat'],mouth=row['mouth'])
        if row['tone'] is not None:
            take['tone']=row['tone']
    files = [wav]
    put(wav, d.wav(pcm, d.rate))
    for mode, eq in [('dry', 0), ('gear', d.masks.index(actor['filter']))]:
        audio = subprocess.check_output([MONITOR, str(eq)], input=pcm)
        if len(audio) != (n-1)*4 or not 100 < max(map(abs, d.samples(audio))) < 32767:
            raise ValueError(f'Check {mode} monitor output for {key}')
        path = DEST / 'audio' / f'{stem}-{mode}.mp3'
        temp = path.with_suffix('.new.mp3')
        # Supply an actual output file so LAME can write a gapless header.
        subprocess.run([*ENCODER, temp], input=audio, check=True)
        if abs(temp.stat().st_size/16000 - n/d.rate) > .15:
            raise ValueError(f'Check encoded length for {key}')
        temp.replace(path)
        files.append(path)
    put(cache, json.dumps(dict(source=source, take=take,
        files={str(p.relative_to(d.folder)): sha(p.read_bytes()) for p in files})).encode())
    return take


ROOM = d.root / 'build/voice-room'
ROOM_ENCODER = ['lame','--silent','-r','--little-endian','-m','j','-s','48','-b','160','-']


def projection(t):
    if t.get('tone') is not None:
        return t['tone']
    if t['pilot']:
        return next(i for i, scene in enumerate(v.PILOT[t['role']]) if scene == t['scene'])
    if t['scene'] in ('terror','fight','rasp','halo','canker','venin'):
        return 2
    if t['scene'] in ('heard','sweep','shadow','horror','loot','last','idle','clear'):
        return 0
    return 1


def room_group(args):
    # A single mixer per worker avoids reloading the entire sound bank per line.
    rows, signature, mode = args
    result = {}
    if mode not in ('room','inside','outside'):
        raise ValueError('Unknown listening position')
    command=[ROOM,str(Path(ROOM).resolve().parent/'assets')+os.sep]
    if mode!='room':
        command.append('--'+mode)
    with subprocess.Popen(command,
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE) as process:
        try:
            for t in rows:
                key = t['id']
                digest = sha((signature + t['hash'] + str(projection(t))).encode())[:16]
                info = MASTERS / (key + '.' + mode + '.json')
                stem = key + '-' + digest + '-' + mode
                path = DEST / 'audio' / (stem + '.mp3')
                old = read_json(info)
                if old.get('stem') == stem and path.exists() and sha(path.read_bytes()) == old.get('sha'):
                    result[key] = old
                    continue
                with wave.open(str(MASTERS / (key + '.wav')), 'rb') as f:
                    n = f.getnframes()
                    pcm = d.samples(f.readframes(n))
                process.stdin.write(struct.pack('=HHI', t['role'], projection(t), n) + pcm.tobytes())
                process.stdin.flush()
                frames = n*2 + 21600
                data = process.stdout.read(frames*4)
                if len(data) != frames*4:
                    raise RuntimeError(f'Native room preview failed on {key} ({process.poll()})')
                audio = d.samples(data)
                stride = len(audio)/116
                scale = 100/max(map(abs,audio))
                peaks = [round(scale*max(map(abs,audio[int(i*stride):int((i+1)*stride)]))) for i in range(116)]
                tmp = path.with_suffix('.new.mp3')
                subprocess.run([*ROOM_ENCODER, tmp], input=data, check=True)
                if abs(tmp.stat().st_size/20000 - frames/48000) > .15:
                    raise ValueError(f'Check stereo render duration for {key}')
                tmp.replace(path)
                result[key] = dict(stem=stem, sha=sha(path.read_bytes()), peaks=peaks)
                put(info,json.dumps(result[key]).encode())
        finally:
            process.stdin.close()
        if process.wait():
            raise RuntimeError('Room recorder exited abnormally')
    return result


def mixes(takes, workers, mode='room'):
    takes=[t for t in takes if mode=='room' or v.swallowed(t)]
    if not takes:
        return
    signature = sha(ROOM.read_bytes() + str(ROOM_ENCODER).encode())
    workers=max(1,min(workers,len(takes)))
    jobs = [(takes[i::workers],signature,mode) for i in range(workers)]
    if workers==1:
        results=room_group(jobs[0])
    else:
        with ProcessPoolExecutor(max_workers=workers) as pool:
            results = {k: row for group in pool.map(room_group, jobs) for k,row in group.items()}
    for t in takes:
        t[mode] = results[t['id']]['stem']
        t[mode+'Peaks'] = results[t['id']]['peaks']
    print(f'Native stereo {mode} previews', len(results))


def stereo(workers,mode='room'):
    catalogue = d.folder / 'catalogue.json'
    deck = json.loads(catalogue.read_bytes())
    mixes(deck['takes'],workers,mode)
    put(catalogue, json.dumps(deck, ensure_ascii=False, separators=(',',':')).encode())


def build_monitor():
    monitor = d.root / 'tools/voice-monitor.cpp'
    subprocess.run([os.environ.get('CXX', 'c++'), '-O2', '-std=c++17', '-I', d.root/'src',
                    monitor, '-o', MONITOR], check=True)
    return sha(monitor.read_bytes() + (d.root/'src/vocal.hpp').read_bytes()
                  + Path(d.__file__).read_bytes() + str(ENCODER).encode() + b'deck-01')


def batch(workers):
    if not shutil.which('lame'):
        raise SystemExit('Install LAME to encode the two listening mixes.')
    rows = v.book()+list(voice_imports.imports(d.folder/'imports'))
    missing = [r['id'] for r in rows if r['pilot'] is None and 'imported' not in r and not v.raw_path(r).is_file()]
    if missing:
        raise SystemExit(f'{len(missing)} recordings still missing, starting with {missing[0]}')
    pilots = d.unpack()
    for path in [MASTERS, DEST / 'audio', MONITOR.parent]:
        path.mkdir(exist_ok=True, parents=True)
    version = build_monitor()
    work = [(r, None if r['pilot'] is None else pilots[r['pilot']], version) for r in rows]
    takes = []
    with ProcessPoolExecutor(max_workers=workers) as pool:
        for take in pool.map(render, work, chunksize=3):
            takes.append(take)
            if len(takes) % 100 == 0:
                print(f"{len(takes)}/{len(rows)} through the monitor", flush=True)
    if len({t['hash'] for t in takes}) != len(takes):
        raise ValueError('Duplicate take ID')
    print(f"{len(takes)} mastered takes / {sum(t['length'] for t in takes):.1f} seconds", flush=True)
    actors = [dict(key=v.KEYS[i], group='Raider' if i < 5 else 'Militia',
                   **{k: role[k] for k in ('name','voice','art','role','style','bio','filter')})
              for i, role in enumerate(d.cast)]
    deck = dict(version=1, edition=sha(''.join(t['hash'] for t in takes).encode()),
                actors=actors, scenes={k: x[1] for k, x in v.DIRECTIONS.items()}, takes=takes)
    put(d.folder / 'catalogue.json', json.dumps(deck, ensure_ascii=False, separators=(',',':')).encode())


def sampler(deck, cuts):
    """An editorial preview. Only the deck lets listeners vote on each take."""
    source = bytearray()
    sizes = []
    takes = {t['id']: t for t in deck['takes']}
    for cut in cuts:
        t = takes[cut['id']]
        with wave.open(str(MASTERS / (t['id']+'.wav')), 'rb') as f:
            n = f.getnframes()
            sizes.append(n*2)
            source.extend(struct.pack('=HHI', t['role'], projection(t), n))
            source.extend(d.samples(f.readframes(n)).tobytes())
    stereo = io.BytesIO(subprocess.check_output([ROOM, str(Path(ROOM).resolve().parent/'assets')+os.sep], input=source))
    size = 48000*30
    out = array('f',[0.]) * (size*2)
    at = int(48000*.22)
    cues = []
    for cut, n in zip(cuts,sizes):
        pcm = array('h',stereo.read((n+21600)*4))
        t = takes[cut['id']]
        cast = deck['actors'][t['role']]
        for i, x in enumerate(pcm):
            if at*2+i >= len(out):
                break
            out[at*2 + (i ^ int(cut['left']))] += x*cut['gain']
        cues.append(f"{at/48000:05.2f}   {cast['name']} / {cast['role']}    {t['words']}   ({t['id']})")
        at += n + round(cut['gap']*48000)
    if at > size:
        raise ValueError('Adjust the sampler timing for changed recordings.')
    scale = 28200/max(map(abs,out))
    base = d.folder / 'Relay 09 - Eleven Voices'
    with wave.open(str(base.with_suffix('.wav')), 'wb') as w:
        w.setparams((2,2,48000,0,'NONE','not compressed'))
        w.writeframes(array('h',(int(x*scale) for x in out)).tobytes())
    base.with_suffix('.txt').write_text('\n'.join(cues)+'\n')
    subprocess.run(['lame','--silent','-b','192',base.with_suffix('.wav'),base.with_suffix('.mp3')],check=True)


def assemble(archive, make_sample=False):
    # Only this allowlist can enter an export. A reviewer's notes, earlier takes,
    # raw sources and authentication material do not belong in a portable deck.
    catalogue = (d.folder / 'catalogue.json').read_bytes()
    deck = json.loads(catalogue)
    if not deck.get('takes'):
        raise ValueError('Missing audio catalogue')
    cuts = json.loads((d.source / 'sampler.json').read_bytes())
    deck['sampler'] = [c['id'] for c in cuts]
    selected = [t['role'] for t in deck['takes'] if t['id'] in deck['sampler']]
    if sorted(selected) != list(range(len(deck['actors']))) or len(cuts) != len(selected):
        raise ValueError('The sampler should feature every voice exactly once.')
    if make_sample:
        sampler(deck,cuts)
    checks = read_json(d.source / 'listen_again.json')
    for t in deck['takes']:
        check = checks.get(t['id'])
        if check and check['hash'] == t['hash']:
            t['check'] = check['note']
    catalogue = json.dumps(deck, ensure_ascii=False, separators=(',',':')).encode()
    media = {'media/heads/' + a['art'] + '.webp' for a in deck['actors']}
    media.update(['media/' + n for n in ['mark.svg', 'wordmark.svg', 'airwaves.webp', 'fibre.svg']])
    media.update('fonts/' + p.name for p in (d.assets / 'fonts').iterdir()
                 if p.suffix in ('.ttf', '.woff2', '.txt'))
    package = []
    for folder, names in [(d.assets, sorted(media)), (SOURCE, ['index.html','review.css','review.js'])]:
        for name in names:
            path = DEST / name
            path.parent.mkdir(exist_ok=True, parents=True)
            put(path, (folder / name).read_bytes())
            package.append(path)
    data = DEST / 'catalogue.js'
    put(data, b'window.voiceDeck=' + catalogue.replace(b'<', b'\\u003c') + b';\n')
    package.append(data)
    for t in deck['takes']:
        for mode in ('room','inside','outside'):
            if not t.get(mode):
                continue
            audio=DEST / 'audio' / (t[mode]+'.mp3')
            if not audio.is_file():
                raise ValueError(f'Missing {mode} preview {audio.name}')
            package.append(audio)
        for mode in ['gear', 'dry']:
            path = DEST / 'audio' / (t['file'] + '-' + mode + '.mp3')
            if not path.is_file():
                raise ValueError(f'Missing preview {path.name}')
            package.append(path)
    print('Open', DEST / 'index.html')
    if archive:
        bundle = d.folder / (TITLE + '.zip')
        temp = bundle.with_suffix('.new.zip')
        with zipfile.ZipFile(temp, 'w') as z:
            for path in package:
                codec = zipfile.ZIP_STORED if path.suffix == '.mp3' else zipfile.ZIP_DEFLATED
                z.write(path, TITLE + '/' + str(path.relative_to(DEST)), compress_type=codec)
        temp.replace(bundle)
        print('Portable deck', bundle, bundle.stat().st_size)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--jobs', type=int, default=6)
    ap.add_argument('--undertide', action='store_true', help='Render both stereo perspectives for mouth screams')
    ap.add_argument('--room', action='store_true', help='Render a stereo pass using build/voice-room')
    ap.add_argument('--audio-only', action='store_true', help='Only master and build the catalogue')
    ap.add_argument('--ui-only', action='store_true', help='Reuse an existing catalogue and audio')
    ap.add_argument('--sampler', action='store_true', help='Cut the 30-second cast preview with the native mixer')
    ap.add_argument('--zip', action='store_true', help='Also create a portable offline copy')
    args = ap.parse_args()
    if not args.ui_only:
        batch(args.jobs)
    if args.room:
        stereo(args.jobs)
    if args.undertide:
        stereo(args.jobs,'inside')
        stereo(args.jobs,'outside')
    if not args.audio_only:
        assemble(args.zip, args.sampler)
