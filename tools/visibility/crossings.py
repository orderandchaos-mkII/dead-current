"""Measure first-person movement through wet bushes in a native release build."""
import argparse
import csv
from pathlib import Path
import statistics
import subprocess

from presets import PRESETS
from report import MAPS, percentile, write


GAITS = ('walk', 'crouch', 'crawl', 'sprint')


def cross(build, assets, area, preset, width, save):
    height = width * 9 // 16
    cmd = [build / 'visibility-survey', str(assets) + '/', str(area), str(width),
           str(PRESETS[preset]), '0', '1', '-', 'crossing', str(height)]
    result = subprocess.run(cmd, text=True, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stderr)
    if save:
        (save / f'{area}-{preset}-{width}.csv').write_text(result.stdout)
    frames = list(csv.DictReader(result.stdout.splitlines()))
    if not frames or any(int(r['frame']) != i for i, r in enumerate(frames)):
        raise ValueError('Incomplete crossing')
    log = result.stderr.splitlines()
    gpu = log[0]
    scene, = [line.split(',')[1] for line in log if line.startswith('scene,')]
    contacts = {}
    for line in log:
        if line.startswith('crossing,'):
            _, gait, sounds, nearest = line.split(',')
            contacts[gait] = (int(sounds), float(nearest))
    if tuple(contacts) != GAITS:
        raise ValueError(f'Missing passes in {log}')
    # Keep speeds, swing, position and the sound events fixed as we change
    # quality or output dimensions. Only count frames during movement.
    route = [tuple(r[k] for k in ('view', 'x', 'z', 'yaw', 'pitch')) for r in frames]
    rows = []
    for gait in GAITS:
        stroke_count, offset = contacts[gait]
        active = [r for r in frames if r['view'] == gait]
        times = [float(r['ms']) for r in active]
        if not times or min(times) <= 0 or stroke_count < 1 or offset > .12:
            raise ValueError(f'Incomplete {gait} on {MAPS[area]}')
        rows.append(dict(district=MAPS[area], preset=preset, output=f'{width}x{height}',
                         scene=scene, gpu=gpu, gait=gait, frames=len(times),
                         brush_sounds=stroke_count, closest_m=offset,
                         p50_ms=round(statistics.median(times), 2),
                         p95_ms=round(percentile(times, 95), 2),
                         over_25ms=sum(t > 25 for t in times),
                         p95_triangles=percentile([int(r['triangles']) for r in active], 95)))
    return (gpu, route, contacts), rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=Path('build/raids'))
    parser.add_argument('--assets', type=Path, help='Use a packaged native assets directory')
    parser.add_argument('--presets', nargs='+', choices=PRESETS, default=list(PRESETS))
    parser.add_argument('--widths', nargs='+', type=int, default=[1280, 1920])
    parser.add_argument('--csv', type=Path, required=True)
    parser.add_argument('--save', type=Path, help='Keep frame logs in this directory')
    args = parser.parse_args()
    if any(w < 384 or w > 4096 or w % 16 for w in args.widths):
        parser.error('Choose 16:9 output widths divisible by 16 between 384 and 4096')
    if args.save:
        args.save.mkdir(parents=True, exist_ok=True)
    rows = []
    for area in MAPS:
        reference = None
        for width in dict.fromkeys(args.widths):
            for preset in dict.fromkeys(args.presets):
                check, passes = cross(args.build, args.assets or args.build / 'assets',
                                      area, preset, width, args.save)
                if reference is not None and check != reference:
                    raise ValueError(f'Route or sound mismatch in {MAPS[area]} {preset} at {width}')
                reference = check
                rows.extend(passes)
                write(args.csv, rows)
                print(MAPS[area], width, preset, 'p95 ms',
                      *(f'{r["gait"]} {r["p95_ms"]:.2f}' for r in passes), flush=True)


if __name__ == '__main__':
    main()
