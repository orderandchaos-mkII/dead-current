#!/usr/bin/env python3
"""Capture any subset of the cast with the game's own offscreen target.

Run python3 tools/reel/turntables/make.py --help for examples and options.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from gallery import HERE, ROOT, DEFAULT, rows, publish


def main():
    parser=argparse.ArgumentParser(description=__doc__,
        epilog='Examples: make.py kiln moth | make.py --group raiders | make.py --list')
    parser.add_argument('subjects',nargs='*',help='Optional space separated model stems')
    parser.add_argument('--group',choices=('horrors','militia','raiders'))
    parser.add_argument('--build',type=Path,default=ROOT/'build/show',help='Configured DC_ANGLE_DIR build')
    parser.add_argument('--out',type=Path,default=DEFAULT)
    parser.add_argument('--width',type=int,default=1920,help='Multiple of 32, 640 to 2560')
    parser.add_argument('--blender',default=os.getenv('BLENDER') or shutil.which('blender') or
                        '/Applications/Blender.app/Contents/MacOS/Blender')
    parser.add_argument('--list',action='store_true')
    parser.add_argument('--keep-frames',action='store_true')
    parser.add_argument('--skip-existing',action='store_true',help='Resume an interrupted batch')
    parser.add_argument('--from-frames',type=Path,help='Encode and check a previously captured TGA sequence')
    parser.add_argument('--jobs',type=int,default=1,choices=(1,2,3),help='Simultaneous native render processes')
    args=parser.parse_args()
    if args.width%32 or not 640<=args.width<=2560:parser.error('Invalid frame width')
    build=args.build.resolve()
    assets=ROOT/'assets'
    out=args.out.resolve()
    notes=out/'notes'
    notes.mkdir(exist_ok=True,parents=True)
    runtime=next((k.partition('=')[2] for k in (build/'CMakeCache.txt').read_text().splitlines()
                  if k.startswith('DC_ANGLE_DIR:PATH=')),None)
    if not runtime:parser.error('Configure the native capture target with DC_ANGLE_DIR first')
    subprocess.run(['cmake','--build',build,'--target','dead-current-capture','--parallel','4'],check=True)
    env=dict(os.environ,VK_ICD_FILENAMES=str(Path(runtime)/'vk_swiftshader_icd.json'))
    def expose(dest,slug,*options):
        subprocess.run([build/'dead-current-capture',str(assets)+'/',str(dest)+'/',
                        '--turntable',str(args.width),slug,*options],env=env,cwd=runtime,check=True)
    expose(notes,'list')
    cast=rows(notes/'roster.tsv')
    keys={k[0] for k in cast}
    if not set(args.subjects)<=keys:parser.error('Unknown model, check --list')
    selected=[k[0] for k in cast if (not args.subjects or k[0] in args.subjects) and
              (not args.group or k[2].lower()==args.group)]
    if args.list:
        print((notes/'roster.tsv').read_text())
        return
    if not selected:parser.error('No subjects selected')
    def render(slug):
        film=out/(slug+'.mp4')
        track=notes/(slug+'.tsv')
        if args.skip_existing and film.is_file() and track.is_file():
            print('Kept',film,flush=True)
            return
        print('Recording',slug,flush=True)
        tmp=Path(tempfile.mkdtemp(prefix=slug+'-',dir=out))
        frames=args.from_frames.resolve() if args.from_frames else tmp
        if not args.from_frames:
            expose(tmp,slug,'0','0','1','tga')
        for mode in ('encode','verify'):
            log=notes/(slug+'-'+mode+'.log')
            with log.open('w') as report:
                cmd=[args.blender,'-b','--factory-startup','-t','3','--disable-autoexec','-noaudio',
                     '--python-exit-code','1','-P',HERE/'encode.py','--',mode,frames,tmp,slug,str(args.width)]
                result=subprocess.run(cmd,stdout=report,stderr=subprocess.STDOUT)
            if result.returncode:
                raise RuntimeError(f'{slug} {mode} failed. Frames in {frames}\n'+
                                   '\n'.join(log.read_text().splitlines()[-16:]))
        # Never replace a previously verified movie with an unfinished take.
        checks=notes/'checks'/slug
        checks.parent.mkdir(exist_ok=True)
        # Retiming a cue can change which frames are sampled. Retire the
        # previous proof set as a whole so old frames cannot survive it.
        if checks.exists():
            checks.replace(tmp/'previous-checks')
        (tmp/'checks'/slug).replace(checks)
        shutil.copyfile(frames/(slug+'.tsv'),tmp/'cues.txt')
        (tmp/'cues.txt').replace(track)
        (tmp/film.name).replace(film)
        if args.keep_frames and not args.from_frames:
            print('Kept raw capture in',tmp,flush=True)
        else:
            shutil.rmtree(tmp)
        print(next(line for line in log.read_text().splitlines() if line.startswith('Checked ')),flush=True)
    with ThreadPoolExecutor(args.jobs) as pool:
        list(pool.map(render,selected))
    publish(out)


if __name__=='__main__':
    main()
