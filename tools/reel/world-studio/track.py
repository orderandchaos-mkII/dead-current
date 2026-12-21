"""Edit decisions in frames and the matching Studio clock, in seconds.

Both cuts solve the same blank scene once. Camera-only shots can be placed
anywhere in the edit, including a flash-forward on the first frame.
"""
import argparse
import json
import math
import os
import shutil
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
WORK = ROOT / 'build/world-studio-reel'
OUT = ROOT / 'captures/local/world-studio'
FPS, HZ = 30, 48000
TICK = HZ // FPS
FF = os.getenv('FFMPEG') or shutil.which('ffmpeg') or str(next(
    (ROOT / 'build/turntable-tools/imageio_ffmpeg/binaries').glob('ffmpeg-*'), 'ffmpeg'))
STEM = 'Dead-Current-World-Studio'
ATLAS = 'https://orderandchaos-mkii.github.io/dead-current/atlas/'
# label, widescreen in, portrait in, demo source start and end
TRACK = [
    ('open',      0,    0, 44.8, 44.8),
    ('land',     60,   45, 1.31, 4.46),
    ('water',   120,   90, 4.53, 7.36),
    ('main',    180,  135, 7.82, 10.77),
    ('roads',   246,  180, 10.8, 16.47),
    ('curve',   300,  210, 16.54, 21.43),
    ('shops',   360,  246, 21.55, 25.42),
    ('houses',  450,  306, 25.53, 29.44),
    ('yard',    525,  360, 30.92, 34.74),
    ('ridge',   600, None, 34.88, 38.13),
    ('section', 660,  405, 38.24, 38.24),
    ('sign',    750,  450, 38.48, 43.16),
    ('check',   840, None, 43.3, 43.3),
    ('dive',    900,  510, 43.6, 43.6),
    ('cross',   990, None, 43.7, 43.7),
    ('lights', 1050,  564, 43.8, 43.8),
    ('walk',   1140, None, 44.1, 44.1),
    ('close',  1200,  630, 44.6, 44.6),
    ('end',    1320,  720, 0.0, 0.0),
]
# Cropping the sides of the extra-wide native portrait capture keeps all
# controls outside the active plan. Only the shot framing changes.
SIZES = {'wide': (1920, 1080, 1.30), 'tall': (1728, 1920, 1.10)}


def name(cut):
    return STEM + ('-Vertical' if cut == 'tall' else '')


def ffmpeg(*args, **options):
    return subprocess.run([FF, '-nostdin', '-hide_banner', '-y', *map(str, args)],
                          check=True, **options)


def edit(cut):
    return {t[0]: t[1 + (cut == 'tall')] for t in TRACK if t[1 + (cut == 'tall')] is not None}


def mix(a, b, x):
    if isinstance(a, (tuple, list)):
        return [round(mix(i, j, x), 5) for i, j in zip(a, b)]
    return a + (b - a) * x


def ease(x, l=0., r=1.):
    t = max(0., min(1., (x-l) / (r-l)))
    return t*t*(3.-2.*t)


def cue(shot, u, n, time, tall):
    q = {'id': n, 'time': round(time, 5), 'animation': round(n / FPS, 5),
         'mode': 'world', 'light': 0}
    zoom = 1. / 1.1 if tall else 1. / 1.30
    full = [0., 0., (4.25 if tall else 5.40)*zoom]
    # Keep key points out of the copy area. Camera motion is real perspective
    # throughout. At road height the deck supplies both eye and look datum.
    def cam(a, b, height=None, e=None):
        q['lens'] = mix(a, b, u if e is None else e)
        if height:
            q['height_from'] = height

    def plan(position):
        q.update(mode='plan', plan=position)

    if shot == 'open':
        q['light'] = 2
        if tall:
            cam([33.5, 1.64, -1.15, 45.3, 3.88, -10.36],
                [36.9, 1.5, -1.95, 45.15, 3.66, -10.40], 'road')
        else:
            cam([31.45, 1.7, -3.5, 42.1, 2.47, -16.9],
                [36.0, 1.46, -3.15, 42.8, 2.56, -15.13], 'road')
    elif shot == 'land':
        plan(mix([0., 0., full[2]*.86], full, ease(u)))
    elif shot in ('water', 'main', 'roads'):
        plan(full)
    elif shot == 'curve':
        plan([36.8, -33, (15.1 if tall else 14.3)*zoom])
    elif shot == 'shops':
        plan([65, -31, (13.55 if tall else 10.38)*zoom])
    elif shot == 'houses':
        plan([65, 32, (13.55 if tall else 10.45)*zoom])
    elif shot in ('yard', 'ridge'):
        if shot == 'yard':
            plan([-69, 38, (12.4 if tall else 7.4)*zoom])
            cam([-28, 32, 60, -63, 3, 35], [-36, 28, 64, -63, 3, 35])
        else:
            plan([-69, -27, 7.12*zoom])
            cam([-37, 26, -4, -66, 4, -32], [-35, 25, -11, -66, 4, -32])
        if not tall:
            q.update(mode='split', clean=True)
    elif shot == 'section':
        q['roofs_off'] = u >= (0.21 if tall else 0.255)
        cam([-65, 28, 20, -60, 3.2, 36.5], [-56, 17.5, 25, -59.25, 2.7, 35.7]) if not tall else cam(
            [-73, 49, 15, -60, 4, 36.4], [-54, 43, 22, -60, 3, 35.7])
    elif shot == 'sign':
        q.update(mode='tool', light=1)
        cam([35.3, 10.25, -5.0, 44.4, 7.0, -12.8],
            [37.6, 8.88, -3.64, 45.2, 7.32, -10.45])
    elif shot == 'check':
        plan(full)
        q['checks'] = u < 0.89
    elif shot == 'dive':
        # A dolly down the canal, pitching from the plan to the horizon.
        # The starting frame looks north with the same orientation as Studio.
        f = 1.0 - (1.0 - u)**2.28
        turn = math.radians(50.0 if tall else 47.85) * ease(u, 0, .91)
        reach = mix(.15, 43.0 if tall else 38.18, f)
        x, y, z = mix([0, 212 if tall else 151, .1],
                      [-25, 14, 18] if tall else [-20.4, 10.85, 17], f)
        q['lens'] = [x, y, z, x+math.sin(turn)*reach, mix(4, 2.25 if tall else 3.5, f),
                     z-math.cos(turn)*reach]
    elif shot == 'cross':
        cam([-19, 1.66, -0.10, 31, 3.5, -5.7], [-5.5, 1.64, -.85, 41, 4.4, -6.5], 'road')
    elif shot == 'lights':
        q['light'] = 2 if u >= .555 else int(u >= .25)
        if tall:
            cam([29.5, 1.64, -1.09, 45.6, 3.2, -10.5], [36.5, 1.54, -1.6, 45.6, 3., -10.5], 'road')
        else:
            cam([28.9, 2.30, -2.31, 47.4, 3.28, -7.7], [38.5, 1.62, -2.4, 47.2, 2.48, -8.3], 'road')
    elif shot == 'walk':
        q['light'] = 2
        cam([42.28, 1.61, -5.56, 53.8, 2.18, -8.92], [48.2, 1.61, -5.25, 60.6, 2.56, -7.70], 'road')
    elif shot == 'close':
        q['light'] = 1
        cam([43, 58, 78, -24, 4, -8], [72, 71, 67, -20, 4, -14])
    else:
        raise ValueError(shot)
    return q

def make(cut, proof=False, frames=()):
    WORK.mkdir(exist_ok=True, parents=True)
    markers = edit(cut)
    files = []
    table = []
    sample = []
    for (label, i), j in zip(markers.items(), list(markers.values())[1:]):
        a, b = next(item[3:] for item in TRACK if label == item[0])
        for n in range(i, j):
            u = (n-i)/(j-i-1)
            c = cue(label, u, n, mix(a, b, u), cut == 'tall')
            table.append(f"{n} {label} {i} {j} {c['mode']} {c['light']} {int(c.get('roofs_off', False))}")
            # Include the frame immediately before and after a physical change.
            if frames:
                if n not in frames:
                    continue
            elif proof:
                pick = {0, 2, (j-i)//4, (j-i)//2, int((j-i)*.76), (j-i)-1}
                if n-i not in pick:
                    continue
            sample.append(n)
            files.append(c)
    roll = cut + ('-proof' if proof else '')
    if not files:
        raise ValueError('Empty roll')
    files.sort(key=lambda c: (c['time'], c['id']))
    (WORK / (roll + '.json')).write_text(json.dumps([*SIZES[cut], files], separators=(',', ':')))
    (WORK / (cut + '.edit')).write_text('\n'.join(table)+'\n')
    if proof:
        (WORK / (roll + '.txt')).write_text(' '.join(map(str, sample))+'\n')
    print(roll, len(files), 'frames')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('cuts', nargs='*', default=list(SIZES))
    parser.add_argument('--proof', action='store_true')
    parser.add_argument('--frames', type=int, nargs='+')
    args = parser.parse_args()
    for version in args.cuts:
        make(version, args.proof, args.frames)
