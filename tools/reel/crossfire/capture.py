"""Record the source frames used by cut.tsv. Run from any directory."""
from argparse import ArgumentParser
from collections import defaultdict
from pathlib import Path
import subprocess

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
W=ROOT/'captures/local/crossfire'
# Rail motion interpolates over the entire take. The edit may use a short handle.
LENGTH={
    'approach':120, 'breaker':180, 'charge':54, 'clash':174, 'claw':170, 'crane':285,
    'cross':218, 'docks':78, 'duel':268, 'exit':267, 'face':295, 'fence':272,
    'ferry':169, 'flight':1700, 'guard':48, 'halo':85, 'hero':60, 'hook':230,
    'hunted':290, 'ice-wide':96, 'intercept':60, 'leap':216, 'loot':504, 'lumen':180,
    'mill':84, 'moon':174, 'ox-low':136, 'ox-wide':96, 'pincer':290, 'ram':270,
    'rear':172, 'reverse':272, 'runline':850, 'rush':124, 'shrike':180, 'side':208,
    'sky':79, 'steel':72, 'title':224, 'venin':86, 'vesper':180
}

def schedule():
    # Collect the exposed ranges for a roll. The sound runs continuously
    # from frame zero on every pass even when PNG readback starts later.
    cuts=[x.split('|')[0].split() for x in (HERE/'cut.tsv').read_text().splitlines() if x and x[0]!='#']
    out=defaultdict(list)
    for (f,name,start,kind),nxt in zip(cuts,cuts[1:]):
        if kind in {'black','portrait','atlas','bench','assembly'}: continue
        a=int(start)
        b=a+int(nxt[0])-int(f)
        if not 0<=a<b<=LENGTH[name]:
            raise ValueError((name,a,b))
        out[name].append((a,b))
    for name,moments in out.items():
        ranges=[]
        for a,b in sorted(moments):
            if ranges and a<=ranges[-1][1]+12:
                ranges[-1]=(ranges[-1][0],max(ranges[-1][1],b))
            else:
                ranges.append((a,b))
        yield name,ranges

def main():
    parser=ArgumentParser(description=__doc__)
    parser.add_argument('--build',type=Path,default=ROOT/'build/streets')
    parser.add_argument('--list',action='store_true',help='Print the camera schedule')
    parser.add_argument('rolls',nargs='*',help='Roll names, samples, atlas or bench. Default is all.')
    args=parser.parse_args()
    plan=dict(schedule())
    options=set(plan)|{'atlas','bench','samples'}
    use=set(args.rolls) or options
    if use-options:parser.error('Unknown roll '+str(use-options))
    build=args.build.resolve()
    def run(*cmd):
        print(' '.join(map(str,cmd)),flush=True)
        if not args.list:subprocess.run(list(map(str,cmd)),cwd=ROOT,check=True)
    cmd=build/'crossfire',str(build/'assets')+'/'
    for name,ranges in plan.items():
        if name in use:
            for a,b in ranges:
                run(*cmd,W/'negative',name,1920,1,LENGTH[name],a,b)
    if 'samples' in use:run(*cmd,W,'samples',640,0)
    sites=use & {'atlas','bench'}
    if sites:run('node',HERE/'screens.cjs','both' if len(sites)==2 else sites.pop(),1)

if __name__=='__main__':main()
