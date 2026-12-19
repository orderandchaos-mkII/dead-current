"""Film two synchronized views of three powered rails. Separate from the promo."""
import argparse
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / 'captures/local/laser'
GUNS = [('shrike', 'COMPACT SMG'), ('kite', 'PULSE PISTOL'), ('toll', 'TWIN SHOTGUN')]
FPS, LENGTH = 30, 150


def render(build):
    for gun, _ in GUNS:
        for camera in ('rail', 'witness'):
            subprocess.run([build / 'crossfire', str(build / 'assets') + '/', OUT,
                            camera + '-' + gun, '1152', '1', str(LENGTH)], cwd=ROOT, check=True)


def edit(ff):
    fonts = ('assets/fonts/OverpassMono-Bold.ttf', 'docs/fonts/Anton-Regular.ttf')
    inputs, filters, segments = [], [], []
    for i, (gun, kind) in enumerate(GUNS):
        a, b = [OUT / (camera + '-' + gun) for camera in ('rail', 'witness')]
        if (a / 'blocking.tsv').read_bytes() != (b / 'blocking.tsv').read_bytes():
            raise ValueError(f'Unsynchronised takes for {gun}')
        for view in (a, b):
            if not all((view / f'{j:04}.png').exists() for j in range(LENGTH)):
                raise ValueError(f'Incomplete take {view}')
            inputs += ['-framerate', str(FPS), '-i', view / '%04d.png']
        sound = a / 'raid.f32'
        if sound.stat().st_size != LENGTH * 48000 // FPS * 2 * 4:
            raise ValueError(f'Incorrect audio length for {gun}')
        inputs += ['-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', sound]

        def text(label, x, y, size, colour='eef0e8', headline=False, during=''):
            return (f"drawtext=fontfile={fonts[int(headline)]}:text='{label}':"
                    f"fontsize={size}:fontcolor=0x{colour}:x={x}:y={y}{during}")

        layers = [
            f'[{3*i}:v][{3*i+1}:v]hstack',
            'scale=1920:540:flags=lanczos,setsar=1',
            'pad=1920:688:0:84:color=0x0c0c18',
            'drawbox=958:84:4:540:0x0c0c18:t=fill',
            'drawbox=30:21:6:41:0xff536b:t=fill',
            text('DEAD CURRENT', 53, 21, 39, headline=True),
            text('LASER SIGHT', 317, 34, 21, 'ff687e'),
            text(f'0{i+1}   /   {kind}', 'w-tw-230', 33, 21, '76ead6'),
            text(gun.upper(), 'w-tw-32', 17, 46, headline=True),
            text('01   FIRST PERSON', 30, 646, 23, '76ead6'),
            text('02   OBSERVER', 990, 646, 23, '76ead6')
        ]
        for stage, start, end in [('LAST ROUND', 0, 26), ('RELOAD', 27, 87),
                                  ('MELEE', 88, 117), ('AIM DOWN SIGHTS', 118, 149)]:
            layers.append(text(stage, 'w-tw-30', 646, 23,
                               during=f":enable='between(n,{start},{end})'"))
        filters.append(','.join(layers) + f',format=yuv420p[v{i}]')
        filters.append(f'[{3*i+2}:a]volume=4dB,afade=in:d=0.015,afade=out:st=4.96:d=0.04[a{i}]')
        segments.append(f'[v{i}][a{i}]')
    filters.append(''.join(segments) + f'concat=n={len(GUNS)}:v=1:a=1[v][a]')
    movie = OUT / 'Dead-Current-Laser.mp4'
    staged = movie.with_suffix('.part.mp4')
    subprocess.run([ff, '-y', '-v', 'error', *inputs, '-filter_complex', ';'.join(filters),
                    '-map', '[v]', '-map', '[a]', '-c:v', 'libx264', '-crf', '16', '-preset', 'fast',
                    '-c:a', 'aac', '-b:a', '224k', '-movflags', '+faststart',
                    '-metadata', 'title=Dead Current • Laser sight', staged], cwd=ROOT, check=True)
    subprocess.run([ff, '-v', 'error', '-xerror', '-i', staged, '-f', 'null', '-'], check=True)
    staged.replace(movie)
    print(movie)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--edit', action='store_true', help='Reuse existing synchronized takes')
    parser.add_argument('--build', type=Path, default=ROOT / 'build/streets')
    args = parser.parse_args()
    if not args.edit:
        render(args.build.resolve())
    edit(os.environ.get('FFMPEG', 'ffmpeg'))
