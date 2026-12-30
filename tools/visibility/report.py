"""Summarise visibility-survey CSV runs and the browser probe. Standard library only."""
import argparse
import csv
import json
import math
from pathlib import Path
import re
import statistics

MAPS = {3: 'Highcross', 4: 'Blackpine Works'}


def percentile(values, pct):
    return sorted(values)[math.ceil(len(values) * pct / 100) - 1]


def timings(path):
    with path.open() as source:
        all_rows = list(csv.DictReader(source))
    rows = [r for r in all_rows if r['view'] == 'play' and int(r['frame']) > 40]
    if not rows:
        raise ValueError(f'No gameplay frames in {path}')
    ms = [float(r['ms']) for r in rows]
    worst = rows[ms.index(max(ms))]
    peak = max(float(r['ms']) for r in rows if 570 <= int(r['frame']) <= 675)
    rss = re.search(r'(\d+)\s+maximum resident set size', path.with_suffix('.log').read_text())
    return dict(frames=len(rows), **{f'p{p}_ms': round(percentile(ms, p), 2) for p in (50, 95, 99)},
                max_ms=round(max(ms), 2), over_60hz=sum(x > 1000/60 for x in ms),
                opening_peak_ms=round(peak, 2), worst_tick=int(worst['frame']),
                p95_draws=percentile([int(r['draws']) for r in rows], 95),
                p95_triangles=percentile([int(r['triangles']) for r in rows], 95),
                mean_triangles=round(statistics.mean(int(r['triangles']) for r in rows)),
                peak_rss_MiB=round(int(rss[1])/1048576, 2) if rss else '',
                depth_skips=sum(int(r['hidden']) for r in rows),
                portal_skips=sum(int(r['portals']) for r in rows),
                room_skips=sum(int(r['rooms']) for r in rows),
                page_faults=sum(int(r['misses']) for r in all_rows),
                prefetched=sum(int(r['prefetch']) for r in all_rows),
                evictions=int(rows[-1]['evictions']))


def write(path, rows):
    with path.open('w', newline='') as output:
        writer = csv.DictWriter(output, fieldnames=rows[0].keys(), lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runs', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    args.output.mkdir(exist_ok=True, parents=True)
    native, allocations, browser = [], [], []
    for area, name in MAPS.items():
        for key in ('a', 'b'):
            stem = f'all{area}{key}'
            with (args.runs/f'{stem}-alloc.csv').open() as f:
                objects = list(csv.DictReader(f))
            for entry in objects:
                entry['district'] = name
            allocations.extend(objects)
            head = {k: objects[0][k] for k in ('district', 'profile', 'resolution')}
            result = timings(args.runs/f'{stem}.csv')
            print(*head.values(), result)
            if result['frames'] < 1000:
                raise ValueError('Replay ended too early')
            native.append(dict(**head, **result))
    for stage in ('before', 'after'):
        with (args.runs/f'web{stage}.jsonl').open() as f:
            for line in f:
                row = json.loads(line)
                if stage == 'after' and row['copies'] == 0:
                    raise ValueError('No instanced WebGL draws')
                browser.append(dict(district=MAPS[row.pop('area')], profile='Medium',
                                    resolution='1600x900', visibility=stage, **row))
    write(args.output/'visibility.csv', native)
    write(args.output/'graphics-allocations.csv', allocations)
    write(args.output/'webgl-visibility.csv', browser)


if __name__ == '__main__':
    main()
