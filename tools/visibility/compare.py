"""Compare RGB or depth and surface masks across matching visibility-survey runs."""
import argparse
import csv
from pathlib import Path
import subprocess
import tempfile


def compare(first, second, width, tolerance, coverage=False):
    fields = ('frame','view','x','z','yaw','pitch')
    if coverage:
        fields += ('sceneWidth','sceneHeight')
    with first.with_suffix('.csv').open() as a, second.with_suffix('.csv').open() as b:
        views = [[tuple(row[k] for k in fields) for row in csv.DictReader(f)] for f in (a,b)]
    if not views[0] or views[0] != views[1]:
        raise ValueError(f'Camera sequences differ for {first} and {second}')
    size = width * (width*9//16) * 4
    exact = worst = samples = changed = 0
    with first.with_suffix('.rgba').open('rb') as a, second.with_suffix('.rgba').open('rb') as b:
        for row in views[0]:
            camera = ' '.join(row)
            if coverage:
                w,h = map(int,row[-2:])
                if w <= 0 or h <= 0:
                    raise ValueError(f'Invalid scene dimensions on {camera}')
                samples += w*h
                size = w*h*5
            left, right = a.read(size), b.read(size)
            if len(left) != size or len(right) != size:
                raise ValueError(f'Short read on {camera}')
            if left == right:
                exact += 1
                continue
            if coverage:
                # Always require bit-exact depth. The trailing mask is a
                # quantised colour channel, including fractional wetness.
                end = w*h*4
                if left[:end] != right[:end]:
                    raise ValueError(f'{first} vs {second} at {camera} differs in depth')
                delta = 0
                for x,y in zip(left[end:],right[end:]):
                    if x != y:
                        changed += 1
                        delta = max(delta,abs(x-y))
            else:
                # The window-system alpha channel may be unspecified.
                delta = max(abs(x-y) for channel in range(3)
                            for x,y in zip(left[channel::4],right[channel::4]))
            exact += int(delta == 0)
            worst = max(worst,delta)
            if delta > tolerance:
                raise ValueError(f'{first} vs {second} at {camera} differs by {delta}/255')
        if a.read(1) or b.read(1):
            raise ValueError('Unexpected extra frames')
    result = f'max {worst}/255'
    if coverage:
        result = f'{samples:,} exact depth samples, {changed:,} mask differences, {result}'
    print(f'{first.name} vs {second.name}   {exact}/{len(views[0])} exact   {result}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build',type=Path,default=Path('build/raids'))
    parser.add_argument('--areas',nargs='+',default=(3,4),type=int,choices=range(5))
    parser.add_argument('--modes',nargs='+',default=('unculled','reference'))
    parser.add_argument('--width',type=int,default=384)
    parser.add_argument('--quality',type=int,default=2)
    parser.add_argument('--ticks',type=int,default=0)
    parser.add_argument('--stride',type=int,default=4)
    parser.add_argument('--tolerance',type=int,default=1)
    parser.add_argument('--coverage',action='store_true',
                        help='require exact internal depth and check the surface mask against --tolerance')
    opts = parser.parse_args()
    modes = {'complete','unculled','reference','stress','coarse','fine','always','resident','portals','hiz'}
    if not set(opts.modes) <= modes or not 0 <= opts.tolerance <= 255 or opts.ticks < 0:
        parser.error('Use a comparison mode, nonnegative ticks and an 8-bit tolerance')
    for area in opts.areas:
        with tempfile.TemporaryDirectory() as folder:
            def capture(mode):
                out = Path(folder)/f'{mode}{area}'
                with out.with_suffix('.csv').open('w') as log:
                    subprocess.run([opts.build/'visibility-survey',str(opts.build/'assets')+'/',
                                    str(area),str(opts.width),str(opts.quality),str(opts.ticks),
                                    str(opts.stride),out.with_suffix('.rgba'),mode] +
                                   (['--coverage'] if opts.coverage else []),stdout=log,check=True)
                return out
            default = capture('default')
            for mode in opts.modes:
                other = capture(mode)
                compare(default,other,opts.width,opts.tolerance,opts.coverage)
                other.with_suffix('.rgba').unlink()


if __name__ == '__main__':
    main()
