"""Check delivered frames, audio alignment, trigger marks and captions."""
from __future__ import annotations

import re
import sys
import json
import subprocess as sp
from zipfile import ZipFile
import numpy as np

from cut import WORK, RAW, OUT, HZ, SPF, TOTAL, cuts
from deliver import FF, CAP, NAME, master, share, stem


def decode(path, args):
    return sp.check_output([FF, '-v', 'error', '-xerror', '-nostdin', '-i', path, *args], stderr=sp.PIPE)


def caption_cues(s):
    # FFmpeg drops the leading hours for sub-hour times in WebVTT.
    return [re.sub(r'(?<![0-9:])00:(?=\d\d:\d\d\.)', '', line.strip())
            for line in s.splitlines() if line.strip() and not line.startswith('WEBVTT')]


def check_takes():
    keys = {'vesper', 'kite', 'lumen', 'morrow', 'shrike', 'breaker', 'toll', 'keel', 'kiln'}
    trace = {}
    for name in keys:
        manifest = name+'.tsv'
        text = (RAW/manifest).read_text()
        assert text == (OUT/'negative-vertical'/manifest).read_text()
        assert (RAW/(name+'.f32')).read_bytes() == (OUT/'negative-vertical'/(name+'.f32')).read_bytes()
        shots = [row for row in map(str.split, text.splitlines()) if row[1:3] == ['0', 'fire']]
        misses = [row[0] for row in shots if row[3] != '1']
        assert shots and not misses, (name, 'check encounter blocking', misses)
        trace[name] = {int(row[0]) for row in shots}
    for stem in ('keel-shot.pcm', 'keel-hit.pcm'):
        pickup = (RAW/stem).read_bytes()
        assert len(pickup) == HZ*8 and pickup == (OUT/'negative-vertical'/stem).read_bytes()
    landed = {k: [] for k in sorted(keys)}
    pending = {k: events.copy() for k, events in trace.items()}
    for a, b in cuts():
        if a.who not in keys:
            continue
        if a.lens=='ride':
            pending['keel'].remove(105)
            landed['keel'].append(a.at)
            continue
        for n in range(a.at, b.at, a.slow):
            tick = a.frame(n)
            if tick in trace[a.who]:
                pending[a.who].remove(tick)
                landed[a.who].append(n)
    assert all(landed.values()) and not any(pending.values()), pending
    assert sum(map(len, landed.values())) == 69
    assert landed['kite'] == [504, 528, 552, 576, 600, 624]
    shots = [line.split() for line in (RAW/'kite.tsv').read_text().splitlines()
             if line.split()[1:3] == ['0', 'fire']]
    assert all(row[3] == '1' and float(row[4]) > 0 for row in shots[:-1])
    assert shots[-1][3:5] == ['1', '0']
    return landed


def audio(path, original, bounds=(-15,-13)):
    # AAC pads the last packet. Align to the edited PCM without counting padding.
    raw = decode(path, ['-map', '0:a:0', '-f', 'f32le', '-ac', '2', '-ar', '48000', 'pipe:1'])
    x = np.frombuffer(raw, '<f4').reshape(-1, 2)
    assert len(original)<=len(x)<len(original)+1024
    x = x[:len(original)]
    assert np.isfinite(x).all()
    peak = np.max(np.abs(x))
    assert peak<.99
    corr = []
    for i in range(0,len(x),HZ):
        a, b = original[i:i+HZ].ravel(), x[i:i+HZ].ravel()
        if np.max(np.abs(a)) < .0003:
            assert np.max(np.abs(b)) < .002
        else:
            corr.append(float(np.dot(a,b) / np.sqrt(np.dot(a,a)*np.dot(b,b))))
    assert min(corr)>.955, min(corr)
    result = sp.run([FF, '-hide_banner', '-nostdin', '-i', path, '-vn', '-af', 'ebur128=peak=true',
                     '-f','null','-'], check=True, stderr=sp.PIPE, text=True)
    report = result.stderr.split('Summary:')[-1]
    lufs = float(re.search(r'I:\s+(-?[0-9.]+) LUFS', report)[1])
    tp = float(re.search(r'Peak:\s+(-?[0-9.]+) dBFS', report)[1])
    assert bounds[0] < lufs < bounds[1] and tp < -1, (path,lufs,tp)
    return dict(peak_dbtp=tp, integrated_lufs=lufs, min_stereo_correlation=round(min(corr),4))


def inspect(path, vertical, small, original, captions=CAP, *, frames=TOTAL,
            fade=26, bounds=(-15,-13), changes=None):
    print(path.name, path.parent.name, flush=True)
    with path.open('rb') as src:
        head = src.read(512*1024)
        assert 0<head.find(b'moov')<head.find(b'mdat'), 'MP4 needs fast start'
    details = sp.run([FF, '-hide_banner', '-i', path], stderr=sp.PIPE, text=True).stderr
    w, h = (1280, 720) if small else (1920,1080)
    if vertical:
        w,h = h,w
    video = next(line for line in details.splitlines() if 'Video:' in line)
    assert 'h264' in video and '60 fps' in video and f'{w}x{h}' in video and 'bt709' in video and 'unknown' not in video
    subtitle = next((line for line in details.splitlines() if 'Subtitle:' in line),None)
    if captions is None:
        assert not subtitle
    else:
        assert subtitle and '(eng)' in subtitle and '(default)' not in subtitle, subtitle
        caps = decode(path, ['-map','0:s:0','-f','webvtt','pipe:1']).decode()
        assert caption_cues(caps)==caption_cues(captions.read_text()), caps
    assert f'Duration: 00:00:{frames/60:05.2f}' in details and '48000 Hz, stereo' in details
    p,q = (90,160) if vertical else (160,90)
    buf = decode(path, ['-map','0:v:0','-vf',f'scale={p}:{q}:flags=area,format=gray','-fps_mode','passthrough',
                        '-f','rawvideo','pipe:1'])
    y = np.frombuffer(buf, np.uint8).reshape(-1,p*q)
    assert len(y) == frames and len(original)==frames*SPF
    means = y.mean(axis=1)
    # A short fade out is part of the film. No other unexposed frames.
    assert min(means[:frames-fade]) > 7, (path,int(means[:frames-fade].argmin()))
    contrast = y[:frames-fade].std(axis=1)
    assert min(contrast) > 1.7
    d = np.abs(np.diff(y.astype(np.int16), axis=0)).mean(axis=1)
    quiet = np.flatnonzero(d>.14)
    holds = np.diff(quiet)
    assert max(holds) < 15
    # Screen the largest jumps between cuts for scenery clipping.
    if changes is None:
        changes = [a.at for a,b in cuts()]
    jumps = [int(i+1) for i in np.argsort(d)[::-1] if all(abs(i+1-at)>4 for at in changes)][:12]
    levels = audio(path, original, bounds)
    report = dict(frames=len(y),width=w,height=h,duration=len(y)/60,bytes=path.stat().st_size,
                  max_held_frames=int(max(holds)),largest_changes=jumps,**levels)
    print(report,flush=True)
    return report


def check_night():
    from night import NEG, SCENES, LENGTH, MOVIE, CLIPS, KIT, filename, prepare_audio, parts
    result = {}
    start = 0
    changes = []
    triggers = []
    soundtrack = []
    with ZipFile(KIT) as archive:
        assert archive.namelist() == [filename(i) for i in range(len(SCENES))]
        for i, scene in enumerate(SCENES):
            key, end, gain, *_ = scene
            changes.extend(start+a for _,a,_ in parts(scene))
            lines = (NEG/(key+'.tsv')).read_text().splitlines()
            shots = [row for row in map(str.split,lines) if row[1:3]==['0','fire']]
            assert shots and all(int(row[0])<end and row[3]=='1' for row in shots), key
            triggers.extend(start+int(row[0]) for row in shots)
            x = np.fromfile(NEG/(key+'.f32'),'<f4').reshape(-1,2)
            soundtrack.append(prepare_audio(x,end,gain,.175 if key=='kiln' else .015))
            clip = CLIPS/filename(i)
            assert archive.read(clip.name)==clip.read_bytes()
            result[str(clip.relative_to(OUT))] = inspect(clip,False,False,
                prepare_audio(x,LENGTH,gain),None,frames=LENGTH,fade=0,bounds=(-19,-13),changes=[])
            start += end
    assert len(triggers)==69 and start==2004
    result['trigger_frames'] = triggers
    result[MOVIE.name] = inspect(MOVIE,False,False,np.concatenate(soundtrack),MOVIE.with_suffix('.vtt'),
                                 frames=start,fade=18,changes=changes)
    assert MOVIE.with_suffix('.jpg').stat().st_size>0
    (WORK/'night-verified.json').write_text(json.dumps(result,indent=2)+'\n')
    print('Verified the 33.4 s night edit, 69 shots and nine clean 4.8 s takes.',flush=True)


def check_delivery(report):
    effects = np.fromfile(WORK/'effects.f32', '<f4').reshape(-1, 2)
    assert len(effects) == TOTAL*SPF
    files = []
    for vertical in (False, True):
        path = OUT/'Extras'/(stem(vertical)+'-Effects.mp4')
        report[str(path.relative_to(OUT))] = inspect(path, vertical, False, effects, path.with_suffix('.vtt'))
        assert master(vertical).with_suffix('.png').stat().st_size > 0
        for movie in (master(vertical), share(vertical)):
            assert movie.with_suffix('.vtt').read_bytes() == CAP.read_bytes()
        files.extend(share(vertical).with_suffix(ext) for ext in ('.mp4', '.jpg', '.vtt'))
    assert (OUT/'Extras/Contact.wav').read_bytes() == (WORK/'Contact.wav').read_bytes()
    assert (OUT/'index.html').is_file()
    with ZipFile(OUT/(NAME+'-Share.zip')) as archive:
        assert sorted(archive.namelist()) == sorted(p.name for p in files)
        for p in files:
            assert 0 < p.stat().st_size < 25_000_000
            assert archive.read(p.name) == p.read_bytes()
    print('Verified captions, covers, score and all six share files.', flush=True)


if __name__ == '__main__':
    if '--night' in sys.argv:
        check_night()
        sys.exit(0)
    original = np.fromfile(WORK/'mix.f32','<f4').reshape(-1,2)
    assert len(original) == TOTAL*SPF
    trace = check_takes()
    print('On-screen shots',sum(map(len,trace.values())),flush=True)
    report = {'trigger_frames':trace}
    for vertical in (False, True):
        if ('wide' in sys.argv and vertical) or ('portrait' in sys.argv and not vertical):
            continue
        for small in (False, True):
            if '--master-only' in sys.argv and small:
                continue
            filename = share(vertical) if small else master(vertical)
            report[str(filename.relative_to(OUT))]=inspect(filename,vertical,small,original)
    if '--delivery' in sys.argv:
        check_delivery(report)
        if (OUT/'Night-Clips').is_dir():
            check_night()
    (WORK/'verified.json').write_text(json.dumps(report, indent=2)+'\n')
