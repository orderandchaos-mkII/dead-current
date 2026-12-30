"""Render matched scripted frames with and without each atmospheric layer.

Uses the release probe and glFinish. Run the timings without captures or
other graphics work. No sample survives outside the requested output folder.
"""
import argparse
import csv
import math
from pathlib import Path
import statistics
import subprocess

MODES = {'stock':(0,0), 'ground':(1,0), 'wake':(3,0), 'debris':(4,128),
         'gust':(4,512), 'smoke':(8,0), 'visor':(16,0), 'together':(31,384)}
CAMERAS = ('road', 'street')
QUALITY = {'Medium': (1600,2), 'High': (1920,5), 'Ultra': (1920,6), 'Cinematic': (1920,7)}
TICKS = 450
WARM = 45


def percentile(values, percent):
    return sorted(values)[math.ceil(len(values)*percent/100)-1]


def run(build, folder, shot, quality, mode, repeat):
    name = f'{shot}-{quality}-{mode}-{repeat}'
    width, level = QUALITY[quality]
    flags, pieces = MODES[mode]
    args = [build/'atmosphere-probe',str(build/'assets')+'/',shot,flags,width,level,TICKS,pieces,'-']
    with (folder/f'{name}.csv').open('w') as log:
        subprocess.run(list(map(str,args)),stdout=log,check=True)


def read(path, shot, mode):
    with path.open() as source:
        rows = list(csv.DictReader(source))
    if len(rows)!=TICKS or [int(x['frame']) for x in rows]!=list(range(TICKS)):
        raise ValueError(f'Incomplete recording in {path}')
    if any(int(x['blocked']) for x in rows):
        raise ValueError(f'Blocked route in {path}')
    reports = [int(x['frame']) for x in rows if int(x['shot'])]
    if len(reports)<3 or reports[0]!=77:
        raise ValueError(f'Missing reports in {path}')
    if MODES[mode][0]&8 and int(rows[-1]['smoke'])!=len(reports):
        raise ValueError(f'Unexpected plume count in {path}')
    if shot=='road' and MODES[mode][0]&2 and int(rows[-1]['wakes'])<30:
        raise ValueError(f'Missing disturbance in {path}')
    return reports,[float(r['ms']) for r in rows[WARM:]]


def report(folder, repeats):
    results=[]
    for quality,(width,_) in QUALITY.items():
        for shot in CAMERAS:
            baseline=[]
            reports=None
            for mode in MODES:
                if not (folder/f'{shot}-{quality}-{mode}-0.csv').exists():
                    continue
                times,medians,changes=[],[],[]
                for i in range(repeats):
                    group=f'{shot}-{quality}-{mode}-{i}'
                    shots,t=read(folder/f'{group}.csv',shot,mode)
                    if reports and shots!=reports:
                        raise ValueError(f'Different shot times in {group}')
                    reports=shots
                    if mode=='stock':
                        baseline.append(t)
                    medians.append(statistics.median(t))
                    times.extend(t)
                    changes.append(statistics.median(t)-statistics.median(baseline[i]))
                results.append(dict(scene=shot,quality=quality,width=width,layer=mode,
                                    counts=MODES[mode][1],runs=repeats,frames=len(times),
                                    median_ms=round(statistics.median(times),3),
                                    p95_ms=round(percentile(times,95),3),
                                    p99_ms=round(percentile(times,99),3),
                                    delta_median_ms=round(statistics.median(changes),3),
                                    min_delta_ms=round(min(changes),3),max_delta_ms=round(max(changes),3),
                                    worst_ms=round(max(times),3),over_60hz=sum(t>1000/60 for t in times)))
    with (folder/'atmosphere.csv').open('w',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=results[0].keys(),lineterminator='\n')
        writer.writeheader()
        writer.writerows(results)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('--build',type=Path,default=Path('build/raids'))
    parser.add_argument('--runs',type=int,default=3)
    parser.add_argument('--report-only',action='store_true')
    args=parser.parse_args()
    if args.runs<1:
        parser.error('Supply at least one run')
    args.folder.mkdir(parents=True,exist_ok=True)
    if not args.report_only:
        for i in range(args.runs):
            for quality in QUALITY:
                for shot in CAMERAS:
                    names = [k for k in MODES if (k!='visor' or shot=='street') and
                             (k!='wake' or shot=='road')]
                    # Rotate the order so the baseline is not always first.
                    n=(i*3)%len(names)
                    for mode in names[n:]+names[:n]:
                        print(quality,shot,mode,i,flush=True)
                        run(args.build,args.folder,shot,quality,mode,i)
    report(args.folder,args.runs)


if __name__=='__main__':
    main()
