"""Decode every deliverable, check picture motion, stereo master and print codes."""
import argparse
import json
import re
import subprocess
import wave

import numpy as np

from cuts import EDITS, FPS, GUNS, HZ, LOOPS, OUT, TICK, WORK, ffmpeg, loop_name


def stats(path, vertical=False, count=LOOPS, share=False, cut=None):
    movie = path.read_bytes()
    assert movie.index(b'moov') < movie.index(b'mdat'), 'MP4 does not fast start'
    del movie
    size = (1280, 720) if share else (1920, 1080)
    w, h = size[::-1] if vertical else size
    dims = (90, 160) if vertical else (160, 90)
    # Present every frame in sequence. A dropped, black or frozen frame
    # must be investigated, not hidden behind the container's duration.
    r = ffmpeg('-xerror', '-nostats', '-i', path, '-an', '-vf',
               f'scale={dims[0]}:{dims[1]}:flags=area,format=gray', '-fps_mode', 'passthrough',
               '-f', 'rawvideo', '-', stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    meta = r.stderr.decode()
    assert 'Video: h264 (High)' in meta and f'{w}x{h} [SAR 1:1' in meta and ', 30 fps' in meta
    assert 'yuv420p(tv, bt709, progressive)' in meta, 'Incomplete colour tags'
    luma = np.frombuffer(r.stdout, np.uint8).reshape((-1, dims[1], dims[0])).astype(np.int16)
    assert len(luma) == count, f'Unexpected frame count {path}'
    assert luma.std(axis=(1, 2)).min() > 6
    delta = np.abs(luma[1:]-luma[:-1]).mean(axis=(1, 2))
    assert delta.min() > .003
    data = {'file': str(path.relative_to(OUT)), 'shape': f'{w}x{h}', 'frames': count,
            'seconds': count/FPS, 'bytes': path.stat().st_size}
    if not cut:
        assert 'Audio:' not in meta
        seam = np.abs(luma[-1]-luma[0]).mean()
        nearby = np.r_[delta[:8],delta[-8:]]
        data['seamRatio'] = round(float(seam/nearby.mean()), 3)
        assert seam < nearby.max()*1.85 and seam > nearby.min()*.3
    else:
        assert 'Audio: aac (LC)' in meta and '48000 Hz, stereo' in meta
        checks = np.floor((np.arange(8)+.42)*cut.hold+cut.intro).astype(int)
        for n in checks:
            assert luma[n].std() > 25
        for n in range(cut.intro or cut.hold, cut.end_cards, cut.hold):
            assert delta[n-1]>8, f'Expected card transition at {n}'
        data.update(audio(path, cut))
    print(data, flush=True)
    return data


def audio(path, cut):
    with wave.open(str(WORK / (cut.name+'.wav')), 'rb') as wav:
        assert wav.getframerate()==HZ and wav.getnchannels()==2 and wav.getsampwidth()==2
        assert wav.getnframes()==cut.length*TICK
        ref = np.frombuffer(wav.readframes(wav.getnframes()), '<i2').reshape(-1,2)/32768
    data = ffmpeg('-xerror', '-nostats', '-i', path, '-vn', '-af', 'ebur128=peak=true',
                  '-f', 'f32le', '-', stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    level = data.stderr.decode().split('Summary:')[-1]
    loud = float(re.search(r'I:\s+(-?[.\d]+) LUFS', level)[1])
    peak = float(re.search(r'Peak:\s+(-?[.\d]+) dBFS', level)[1])
    samples = np.frombuffer(data.stdout, '<f4').reshape(-1, 2)
    assert -15 < loud < -13 and peak <= -1, (loud, peak)
    assert len(ref)<=len(samples)<len(ref)+1024 and np.max(np.abs(samples)) < .94
    assert np.sqrt(np.mean((samples[:, 0]-samples[:, 1])**2)) > .008
    corr = []
    for i in range(0,len(ref),HZ):
        for ch in range(2):
            corr.append(np.corrcoef(ref[i:i+HZ,ch], samples[i:i+HZ,ch])[0,1])
    assert min(corr) > .96, (path, min(corr))
    # Live sound events and mod detents share the rendered frame clock.
    events = set()
    for line in (WORK / (cut.name + '.cues.tsv')).read_text().splitlines():
        t, cue = line.split('\t')
        events.add((float(t), cue))
    for f, step in zip(cut.locks,GUNS[0]['mounting']):
        assert (f, 'fit '+step['part']) in events
    for i, gun in enumerate(GUNS):
        name = gun['name'].lower()
        first = cut.intro+i*cut.hold
        assert (first,name) in events
        for n, tag in zip((24,40,56,72), 'BCDA'):
            assert (first+np.ceil(n*cut.hold/96), name+' '+tag) in events
    return {'LUFS': loud, 'dBTP': peak, 'minChannelCorrelation': round(float(min(corr)),4)}


def extract_codes():
    files = []
    for cut in EDITS.values():
        if cut.tall:
            continue
        for key, movie in [('master', cut.master), ('share', cut.share)]:
            for frame in (cut.closing+24, cut.closing+cut.finish//2, cut.length-1):
                p = WORK / f'code-{key}-{frame}.png'
                ffmpeg('-v','error','-ss',frame/FPS,'-i',movie,'-frames:v',1,'-update',1,p)
                files.append(p)
    return files


def check_codes():
    codes = extract_codes()
    targets = subprocess.check_output([WORK / 'read-code', *codes], text=True).splitlines()
    assert targets == [GUNS[0]['looks'][0]['url']] * len(codes)
    print('Verified editable High Beam links on master and share frames.')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--qr', action='store_true')
    ap.add_argument('--extract-qr', action='store_true')
    args = ap.parse_args()
    if args.qr:
        check_codes()
        return
    if args.extract_qr:
        extract_codes()
        return
    report = []
    for cut in EDITS.values():
        for share, file in [(False, cut.master),(True, cut.share)]:
            report.append(stats(file, cut.tall, cut.length, share, cut))
    for i, gun in enumerate(GUNS):
        report.append(stats(OUT / 'Loops' / (loop_name(i)+'.mp4')))
    (WORK / 'verified.json').write_text(json.dumps(report, indent=2)+'\n')
    print('Verified', sum(item['frames'] for item in report), 'frames.')


if __name__ == '__main__':
    main()
