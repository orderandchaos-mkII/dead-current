#!/usr/bin/env python3
"""Print three stand-alone films from the native split-screen takes, at 30 fps."""
import argparse
import csv
from dataclasses import dataclass
import os
import re
from pathlib import Path
import shlex
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
OUT = ROOT / 'captures/local/turntables/promos'
REELS = OUT / 'work'
ART = OUT / 'plates'
BIN = ROOT / 'build/turntable-tools'
FF = os.getenv('FFMPEG', 'ffmpeg')
FPS = 30


@dataclass(frozen=True)
class Cut:
    name: str
    tag: str
    group: str
    song: str
    order: tuple

    @property
    def slug(self):
        return self.name.replace(' ', '-')

    @property
    def seconds(self):
        return 18 if self.group == 'Horrors' else 24

    @property
    def length(self):
        return 12 + self.seconds * len(self.order)

    def shots(self):
        yield 'open', self.name, 6
        for key in self.order:
            yield key, ROSTER[key][0], self.seconds
        yield 'end', 'Dead Current', 6


# A different silhouette and light at every cut. Leave a minimum of two
# other encounters between creatures built on the same Hollow anatomy.
FILMS = {
    'horrors': Cut('The Horrors', 'HORRORS', 'Horrors', 'The Return Wire',
                   ('caller', 'halo', 'porter', 'hart', 'rasp', 'moth', 'toll', 'venin',
                    'listener', 'bell', 'canker', 'negative', 'kiln', 'undertide', 'choir')),
    'authority': Cut('Flood Authority', 'AUTHORITY', 'Militia', 'The Blue Line',
                     ('warden', 'constable', 'marsh-patrol')),
    'raiders': Cut('The Raiders', 'RAIDERS', 'Raiders', 'Last Ferry',
                   ('lamplighter', 'mire-runner', 'courier', 'switchback', 'linekeeper')),
}
ROSTER = {}


def check_roster(source):
    with (source/'notes/roster.tsv').open() as f:
        rows = list(csv.reader(f, delimiter='\t'))
    ROSTER.clear()
    ROSTER.update((k, row) for k, *row in rows)
    keys = [key for cut in FILMS.values() for key in cut.order]
    if len(rows) != len(keys) or len(set(keys)) != len(keys) or set(keys) != ROSTER.keys():
        raise ValueError('The three cuts must cover the complete cast exactly once')
    anatomy = {'rasp', 'halo', 'venin', 'canker'}
    positions = [i for i, slug in enumerate(FILMS['horrors'].order) if slug in anatomy]
    if len(positions)!=4 or any(b-a < 3 for a,b in zip(positions, positions[1:])):
        raise ValueError('Separate related Hollow models by at least two other encounters')
    for cut in FILMS.values():
        last = None
        for key in cut.order:
            name, group, tint, count, fps = ROSTER[key]
            if group != cut.group or int(count) != FPS * cut.seconds or int(fps) != FPS or last == tint:
                raise ValueError(f'Check {name} duration, group and backdrop in {cut.name}')
            last = tint


def run(*args, **kw):
    return subprocess.run(args, check=True, **kw)


def compile_titles():
    BIN.mkdir(parents=True, exist_ok=True)
    pkg = subprocess.check_output(['pkg-config', '--cflags', '--libs', 'cairo', 'libpng'], text=True)
    run(os.getenv('CXX', 'c++'), '-std=c++17', '-O3', '-ffast-math', HERE/'slates.cpp',
        *shlex.split(pkg), '-o', BIN/'slates')


def local_number(cut, key):
    # The silent archive uses a permanent ID. This print has its own sequence.
    color = '0xfffbe0' if ROSTER[key][2] == 'Electric blue' else '0x0e0d20'
    text = f'{cut.tag}   /   {cut.order.index(key)+1:02}'
    return ("delogo=x=1652:y=70:w=218:h=31,drawtext=fontfile=docs/fonts/OverpassMono-Bold.ttf:"
            f"text='{text}':x=1860-tw:y=76:fontcolor={color}:fontsize=20")


def video(key, cut, source):
    dest = REELS/key
    dest.mkdir(parents=True, exist_ok=True)
    index = str(list(FILMS).index(key))
    args = [FF, '-loglevel', 'error', '-y', '-threads', '3', '-filter_threads', '2']
    encode = ['-an', '-pix_fmt', 'yuv420p', '-c:v', 'libx264', '-threads', '6', '-crf', '16',
              '-preset', 'fast', '-profile:v', 'high', '-level:v', '4.2', '-g', '60',
              '-colorspace', 'bt709', '-color_trc', 'bt709', '-color_primaries', 'bt709',
              '-video_track_timescale', '15360']
    for stem, name, seconds in cut.shots():
        part = dest/(stem+'.tmp.mp4')
        print(f'{key}   {name}   /   {seconds}s', flush=True)
        if stem in ('open', 'end'):
            run(BIN/'slates', index, stem, ART/(key+'-'+stem+'.png'))
            with subprocess.Popen([BIN/'slates', index, stem], stdout=subprocess.PIPE) as raw:
                run(*args, '-f', 'rawvideo', '-s', '1920x1080', '-pix_fmt', 'rgb24',
                    '-framerate', str(FPS), '-i', 'pipe:0', '-vf', 'scale=out_color_matrix=bt709',
                    *encode, part, stdin=raw.stdout)
                if raw.wait():
                    raise RuntimeError('Failed to print '+stem)
        else:
            run(*args, '-i', source/(stem+'.mp4'), '-vf', local_number(cut, stem), *encode, part)
        part.replace(dest/(stem+'.mp4'))


def timeline(key, cut):
    dest = REELS/key
    contents = []
    meta = [';FFMETADATA1', f'title=Dead Current / {cut.name}', 'artist=Dead Current',
            f'comment=Original score / {cut.song}']
    start = 0
    for stem, name, seconds in cut.shots():
        contents += [f"file '{stem}.mp4'", f'duration {seconds}']
        meta += ['[CHAPTER]', 'TIMEBASE=1/30', f'START={FPS*start}', f'END={FPS*(start+seconds)}',
                 'title='+name]
        start += seconds
    assert start == cut.length
    (dest/'assembly.txt').write_text('\n'.join(contents)+'\n')
    (dest/'chapters.txt').write_text('\n'.join(meta)+'\n')


def mux(key, cut):
    timeline(key, cut)
    dest = REELS/key
    path = dest/(cut.slug+'.mp4')
    # A fresh take has priority. Archived AAC can be remuxed without another encode.
    score = OUT/(cut.song+'.wav')
    audio = ['-c:a', 'aac', '-b:a', '256k']
    if not score.is_file():
        score = score.with_suffix('.m4a')
        audio = ['-c:a', 'copy']
    run(FF, '-loglevel', 'error', '-y', '-f', 'concat', '-i', dest/'assembly.txt',
        '-i', score, '-f', 'ffmetadata', '-i', dest/'chapters.txt',
        '-map', '0:v:0', '-map', '1:a:0', '-map_metadata', '2', '-map_chapters', '2',
        '-c:v', 'copy', '-video_track_timescale', '15360', *audio,
        '-movflags', '+faststart', path)
    verify(key, cut, path)
    path.replace(OUT/(cut.slug+'.mp4'))


def check_media(report, cut, size):
    header = report.split('Stream mapping:')[0]
    chapters = re.findall(r'Chapter #0:\d+: start ([\d.]+), end ([\d.]+)\s+Metadata:\s+title\s*:\s*([^\n]+)', header)
    expected = list(cut.shots())
    current = 0
    if len(chapters)!=len(expected):
        raise ValueError('Unexpected chapter count')
    for (start, end, title), (_, name, seconds) in zip(chapters, expected):
        if float(start)!=current or float(end)!=current+seconds or title.strip()!=name:
            raise ValueError('Incorrect chapter for '+name)
        current += seconds
    frames = re.search(r'frame=\s*(\d+)', report)
    if (not frames or int(frames[1])!=cut.length*FPS or size not in header
            or '48000 Hz, stereo' not in header or '30 fps' not in header):
        raise ValueError('Unexpected stream format or length')


def verify(key, cut, path):
    # Compare every compressed video sample to the ordered sources. Decode
    # through both cut points as well, including the first and last sounds.
    dest = REELS/key
    def samples(source):
        data = subprocess.check_output([FF, '-v', 'error', '-i', source, '-map', '0:v:0',
                                        '-c', 'copy', '-f', 'framehash', '-'])
        return [s.split(b',') for s in data.splitlines() if s[:1]==b'0']
    def hashes(rows):
        return [s[-1].strip() for s in rows]
    final = samples(path)
    expected = []
    for stem, name, seconds in cut.shots():
        frames = samples(dest/(stem+'.mp4'))
        if len(frames) != FPS*seconds:
            raise ValueError('Wrong length in '+name)
        expected.extend(hashes(frames))
    if len(final)!=cut.length*FPS:
        raise ValueError('Wrong frame count')
    # The H.264 concat demuxer can prepend parameter sets to keyframes.
    # Compare the actual mux inputs so these in-band headers match.
    if hashes(final)!=expected:
        reference = dest/'picture-check.mp4'
        run(FF, '-v', 'error', '-y', '-f', 'concat', '-i', dest/'assembly.txt',
            '-map', '0:v:0', '-c', 'copy', reference)
        if hashes(final)!=hashes(samples(reference)):
            raise ValueError('One or more picture samples changed')
        reference.unlink()
    pts = sorted(int(s[2]) for s in final)
    if pts!=[i*512 for i in range(len(final))]:
        raise ValueError(f'Non-contiguous timestamps {pts[:6]}')
    proof = dest/'playback.log'
    with proof.open('w') as log:
        run(FF, '-hide_banner', '-nostats', '-xerror', '-threads', '4', '-i', path,
            '-map', '0:v:0', '-map', '0:a:0', '-af', 'ebur128=peak=true:framelog=verbose',
            '-f', 'null', '-', stderr=log)
    report = proof.read_text()
    check_media(report, cut, '1920x1080')
    print(cut.name, len(final), 'frames', report.split('Summary:')[-1].strip(), flush=True)


def share(cut):
    dest = OUT/'share'
    dest.mkdir(exist_ok=True)
    filename = cut.slug+'.mp4'
    part = dest/(cut.slug+'.tmp.mp4')
    # Keep the complete turns, timings and chapter markers. One encode
    # for smaller displays, preserving the already checked audio bitstream.
    run(FF, '-v', 'error', '-y', '-threads', '3', '-i', OUT/filename, '-map', '0:v:0',
        '-map', '0:a:0', '-map_metadata', '0', '-map_chapters', '0', '-filter_threads', '2',
        '-vf', 'scale=1280:720:flags=lanczos', '-c:v', 'libx264', '-threads', '6',
        '-crf', '19', '-preset', 'fast', '-pix_fmt', 'yuv420p', '-maxrate', '2080k',
        '-bufsize', '3900k', '-g', '60', '-c:a', 'copy', '-movflags', '+faststart', part)
    check = run(FF, '-nostats', '-hide_banner', '-xerror', '-threads', '3', '-i', part,
                '-map', '0:a:0', '-map', '0:v:0', '-f', 'null', '-', stderr=subprocess.PIPE)
    report = check.stderr.decode()
    check_media(report, cut, '1280x720')
    part.replace(dest/filename)
    print(cut.name, round((dest/filename).stat().st_size/1e6,1), 'MB', flush=True)


def main():
    os.chdir(ROOT)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('films', nargs='*', help='horrors authority raiders, default all')
    parser.add_argument('--source', type=Path, default=OUT.parent/'final')
    parser.add_argument('--only', choices=['video', 'score', 'mux', 'share', 'check'])
    args = parser.parse_args()
    keys = args.films or list(FILMS)
    if any(k not in FILMS for k in keys):
        parser.error('Unknown film')
    check_roster(args.source)
    ART.mkdir(parents=True, exist_ok=True)
    if args.only in (None, 'video'):
        compile_titles()
    for key in keys:
        cut = FILMS[key]
        if args.only in (None, 'video'):
            video(key, cut, args.source)
        if args.only in (None, 'score'):
            run(sys.executable, '-B', HERE/'score.py', key, args.source)
        if args.only in (None, 'mux'):
            mux(key, cut)
        if args.only in (None, 'share'):
            share(cut)
        if args.only == 'check':
            verify(key, cut, OUT/(cut.slug+'.mp4'))


if __name__=='__main__':
    main()
