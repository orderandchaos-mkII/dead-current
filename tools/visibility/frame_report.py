#!/usr/bin/env python3
"""Summarise one or more CSVs written by the offline frame-survey target."""
import argparse
import csv
import math
from collections import defaultdict
from pathlib import Path
from statistics import mean, median


def percentile(values, q):
    """Nearest rank, including the entire tail on short samples."""
    return sorted(values)[math.ceil(len(values)*q/100)-1]


def describe(values):
    return (f'{mean(values):8.3f} {median(values):8.3f} '
            f'{percentile(values,95):8.3f} {percentile(values,99):8.3f}')


def film_report(rows):
    effects = defaultdict(list)
    for row in rows:
        if not 0 <= row['changed'] <= row['pixels'] or row['pixels'] <= 0:
            raise ValueError('Invalid pixel counts')
        effects[row['effect']].append(row)
    print('Paired film measurements in ms. Positive deltas mean the effect cost time.')
    for effect, samples in sorted(effects.items()):
        active = [r for r in samples if r['changed']]
        print(f'{effect}: visible in {len(active)}/{len(samples)} samples')
        if active:
            coverage = median(100*r['changed']/r['pixels'] for r in active)
            print(f'  median changed area {coverage:.2f}% on visible samples')
            for key in ('full_ms', 'without_ms', 'difference_ms'):
                print(f'  {key:16} {describe([r[key] for r in active])}')
        inactive = [r['difference_ms'] for r in samples if not r['changed']]
        if inactive:
            print(f'  no visible change, median delta {median(inactive):+.3f} ms')


def frame_report(rows, budget, worst):
    views = defaultdict(list)
    for row in rows:
        views[row['view']].append(row)
    # Cumulative shot counts date a trigger pull exactly only at stride 1.
    if all(b['frame']==a['frame']+1 for a,b in zip(rows,rows[1:])):
        for prev, row in zip(rows,rows[1:]):
            if row['shots'] > prev['shots'] and row['view']=='play':
                views['shot frames (subset)'].append(row)
    for view, samples in views.items():
        totals = [r['ms'] for r in samples]
        missed = sum(x>budget for x in totals)
        unit = 'frame' if len(samples)==1 else 'frames'
        print(f'{view}: {len(samples)} {unit}, {missed} over {budget:g} ms ({100*missed/len(totals):.2f}%)')
        print(f'  {"total":16} {describe(totals)}')
        if view=='shot frames (subset)':
            continue
        keys = samples[0].keys()
        if 'solid' in keys:
            print(f'  solid shader on {int(sum(r["solid"] for r in samples))} frames')
        print('  shadow tiles ' + ', '.join(f'{k[:-6]} {int(sum(r[k] for r in samples))}'
                                          for k in keys if k.endswith('_tiles')))
        for suffix, title in (('_ms','Outside the passes'), ('_cpu','CPU submission, including any driver waits'),
                              ('_gpu','GPU elapsed queries'), ('_fence','Serialised submission plus GPU completion')):
            series = {k[:-len(suffix)]:[r[k] for r in samples] for k in keys if k.endswith(suffix)}
            if not series:
                continue
            print(f'  {title}')
            for name, values in sorted(series.items(),key=lambda pair:-sum(pair[1])):
                if any(values):
                    print(f'  {name:16} {describe(values)}')
        if worst:
            print('  Slow frames (frame, total ms, end wait ms, fixed tiles)')
            for r in sorted(samples,key=lambda r:-r['ms'])[:worst]:
                fixed = int(r['sky_tiles']+r['lamp_tiles']+r['pole_tiles'])
                print(f'  {int(r["frame"]):6} {r["ms"]:8.3f} {r["wait_ms"]:8.3f} {fixed:5}')


def report(path, warmup, budget, worst):
    rows = []
    with path.open(newline='') as stream:
        reader = csv.DictReader(stream)
        fields = set(reader.fieldnames or ())
        film = 'effect' in fields
        required = {'frame','effect','full_ms','without_ms','difference_ms','changed','pixels'} if film else {
            'frame','ms','view','shots','wait_ms','sky_tiles','lamp_tiles','pole_tiles','live_tiles','setup_cpu'}
        if not fields.issuperset(required):
            raise ValueError('Expected DC_TRACE_PATH output from frame-survey')
        for row in reader:
            if None in row or None in row.values():
                raise ValueError(f'Incomplete CSV row {reader.line_num}')
            if int(row['frame'])<=warmup:
                continue
            for key in fields-{'effect','view'}:
                row[key] = float(row[key])
                if not math.isfinite(row[key]):
                    raise ValueError(f'Non-finite {key} on row {reader.line_num}')
            rows.append(row)
    if not rows:
        raise ValueError('No samples after warm-up')
    print(f'\n{path}\n  {"Milliseconds":16}     mean   median      p95      p99')
    if film:
        film_report(rows)
    else:
        frame_report(rows,budget,worst)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files',type=Path,nargs='+')
    parser.add_argument('--warmup',type=int,default=40,help='skip load and this many frames (default 40)')
    parser.add_argument('--budget',type=float,default=25,help='frame budget in milliseconds')
    parser.add_argument('--worst',type=int,default=3,help='slow frames to list per view')
    args = parser.parse_args()
    if args.warmup<0 or args.worst<0 or not 0<args.budget<math.inf:
        parser.error('Require non-negative frame counts and a finite, positive budget')
    for path in args.files:
        try:
            report(path,args.warmup,args.budget,args.worst)
        except (ValueError,OSError,csv.Error) as error:
            parser.error(f'{path}: {error}')


if __name__=='__main__':
    main()
