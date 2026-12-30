"""Measure matched local raids across graphics presets on the current GPU."""
import argparse
import csv
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from report import MAPS, percentile, write

PRESETS = dict(eco=0, low=1, medium=2, high=5, ultra=6, cinematic=7)


def run(build, path, area, quality, ticks):
    cmd = [build/'visibility-survey', str(build/'assets')+'/', str(area), '1280', str(quality),
           str(-ticks), '1', '-', 'default', '800']
    env = dict(os.environ, DC_VISIBILITY_ALLOCATIONS=str(path.with_suffix('.objects')))
    with path.open('w') as frames, path.with_suffix('.log').open('w') as log:
        subprocess.run(cmd, stdout=frames, stderr=log, env=env, check=True)


def read(path, area, name):
    # Keep the entire route for comparison, including loading and inventory frames.
    with path.open() as f:
        frames = list(csv.DictReader(f))
    route = [tuple(row[k] for k in ('frame', 'view', 'x', 'z', 'yaw', 'pitch')) for row in frames]
    with path.with_suffix('.objects').open() as f:
        objects = list(csv.DictReader(f))
    if not objects or any(row['profile'].lower() != name or
                          row['district'] != MAPS[area].split()[0].lower() for row in objects):
        raise ValueError(f'Unexpected preset or district in {path}')
    log = path.with_suffix('.log').read_text().splitlines()
    if len(log) < 2 or not log[1].endswith((' shot', ' shots')):
        raise ValueError(f'Missing end of replay in {path}')
    # Accept logs from the earlier survey which always used plural labels.
    journey = log[1].replace(', 1 searches,', ', 1 search,').replace(', 1 shots', ', 1 shot')
    samples = [f for f in frames if f['view'] == 'play' and int(f['frame']) > 40]
    if not samples or len(frames) < 901 or any(int(f['frame']) != i for i, f in enumerate(frames)):
        raise ValueError(f'Incomplete replay in {path}')
    return (log[0], journey, route), objects, samples


def summary(paths, area, name, reference):
    timings, samples, tails = [], [], []
    payload = 0
    scene = None
    for path in paths:
        key, objects, frames = read(path, area, name)
        if reference is not None and key != reference:
            raise ValueError(f'GPU, route, search or shot mismatch in {path}')
        reference = key
        if scene is not None and scene != objects[0]['resolution']:
            raise ValueError(f'Scene resolution changed across runs in {path}')
        scene = objects[0]['resolution']
        payload = max(payload, sum(int(row['bytes']) for row in objects))
        times = [float(f['ms']) for f in frames]
        timings.extend(times)
        samples.extend(frames)
        tails.append(percentile(times, 95))
    gpu, journey, _ = reference
    return reference, dict(
        district=MAPS[area], profile=objects[0]['profile'], scene=scene,
        gpu=gpu, journey=journey, runs=len(paths), frames=len(samples),
        **{f'p{p}_ms': round(percentile(timings, p), 2) for p in (50, 95, 99)},
        min_run_p95_ms=round(min(tails), 2), max_run_p95_ms=round(max(tails), 2),
        over_25ms=sum(ms > 25 for ms in timings), payload_MiB=round(payload/1048576, 2),
        p95_draws=percentile([int(f['draws']) for f in samples], 95),
        p95_triangles=percentile([int(f['triangles']) for f in samples], 95))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=Path('build/raids'))
    parser.add_argument('--presets', nargs='+', choices=PRESETS, default=list(PRESETS))
    parser.add_argument('--ticks', type=int, default=3600)
    parser.add_argument('--csv', type=Path, help='Save the summary as CSV')
    io = parser.add_mutually_exclusive_group()
    io.add_argument('--save', type=Path, help='Keep raw frame logs in a new directory')
    io.add_argument('--read', nargs='+', type=Path, help='Pool saved runs without rendering')
    args = parser.parse_args()
    if args.ticks < 900:
        parser.error('Use at least 900 ticks to include the opening encounters')
    if args.read and len(set(p.resolve() for p in args.read)) != len(args.read):
        parser.error('Each run directory can be counted only once')
    if args.save:
        args.save.mkdir(parents=True)
    results = []
    with TemporaryDirectory() as tmp:
        roots = args.read or [args.save or Path(tmp)]
        for area, district in MAPS.items():
            reference = None
            print(f'{district}   1280 x 800   ms/frame', flush=True)
            for name in dict.fromkeys(args.presets):
                quality = PRESETS[name]
                paths = [root/f'{area}-{quality}.csv' for root in roots]
                if not args.read:
                    run(args.build, paths[0], area, quality, args.ticks)
                reference, row = summary(paths, area, name, reference)
                results.append(row)
                print('  {profile:10} {scene:9}  median {p50_ms:6.2f}  p95 {p95_ms:6.2f}  '
                      'over 25 ms {over_25ms:4}/{frames}  {payload_MiB:6.1f} MiB'.format(**row),
                      flush=True)
            print(f'  {reference[0]}   {reference[1]}')
    if args.csv:
        write(args.csv, results)


if __name__ == '__main__':
    main()
