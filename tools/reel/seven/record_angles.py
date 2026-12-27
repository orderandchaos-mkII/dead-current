"""Record synced, uncut camera rolls, their 60p proxies and a frame manifest."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[3]
WORK = ROOT / 'captures/local/throughborn/cameras'
BUILD = ROOT / 'build/capture'
DAILIES = ROOT / 'build/throughborn/dailies'
FF = os.getenv('FFMPEG') or shutil.which('ffmpeg') or str(next(
    (ROOT/'build/turntable-tools/imageio_ffmpeg/binaries').glob('ffmpeg-*'), 'ffmpeg'))
CAST = {2:'Hart', 1:'Listener', 3:'Porter', 4:'Bell', 7:'Negative', 5:'Moth', 9:'Choir'}
LENSES = dict(zip('ABCDEFGHI', ('Master', 'Face', 'Shoulder', 'Crane', 'Truck',
                               'Chase', 'POV', 'Hooves', 'Profile')))
# Select a different set for each performance. The Bell's second ring reads
# across the road. The Choir's captive view plays right through the throw.
ROLLS = {2:'ABCDEFGHI', 1:'ABCEG', 3:'ABCDG', 4:'ABCDE', 7:'ABCDF', 5:'ABCFD', 9:'ABCDG'}
NIGHT_ROLLS = {5:'ABCDF', 4:'ABCDE', 7:'AB', 1:'AB', 2:'AB'}
RATE, WIDTH, HEIGHT = 60, 1920, 1080
# Stamp the actual stream too. Some NLEs prefer the bitstream over the
# QuickTime colour atom, especially on ProRes or graded title elements.
SIGNAL = ['-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv']
COLOR = SIGNAL + ['-bsf:v','h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:video_full_range_flag=0']
PRORES = SIGNAL + ['-bsf:v','prores_metadata=color_primaries=bt709:color_trc=bt709:colorspace=bt709']


def stem(subject, angle):
    return f'{subject:02d}_{CAST[subject]}_{angle}_{LENSES[angle]}'


def camera_file(folder, name):
    """Fresh camera rolls use MOV. Archived rolls may have been compacted."""
    mov = folder / 'Media' / (name + '.mov')
    archived = mov.with_suffix('.mp4')
    return mov if mov.is_file() or not archived.is_file() else archived


def mark_prores(mov):
    # Some FFmpeg builds write the primaries in each ProRes frame but
    # omit the QuickTime colr atom on the first pass. Remux without
    # generation loss so the NLE sees the colour space before decoding.
    with tempfile.TemporaryDirectory(dir=mov.parent) as d:
        stamped=Path(d)/mov.name
        subprocess.run([FF,'-nostdin','-y','-loglevel','error','-xerror','-i',str(mov),
                        '-map','0:v:0','-c:v','copy',*PRORES,'-movflags','+write_colr',
                        '-timecode','00:00:00:00',str(stamped)],check=True)
        stamped.replace(mov)


def encoder(raw, name):
    """Camera masters carry no sound, burned-in timecode, grade or branding."""
    source = ['-f','rawvideo','-pixel_format','rgba','-video_size',f'{WIDTH}x{HEIGHT}',
              '-framerate',RATE,'-i',raw]
    filters = ('[0:v]vflip,scale=out_color_matrix=bt709:out_range=tv:flags=bicubic+accurate_rnd,'
               'format=yuv422p10le,setsar=1,split=2[edit][web];[web]format=yuv420p[proxy]')
    # Short GOPs keep timeline scrubs responsive on low-end editing machines.
    mov, preview = raw.parent/(name+'.mov'), raw.parent/(name+'.mp4')
    args = [FF,'-nostdin','-y','-loglevel','error','-xerror',*source,'-filter_complex_threads',3,
            '-filter_complex',filters,'-map','[edit]','-threads',4,'-c:v','prores_ks','-profile:v',2,
            '-timecode','00:00:00:00','-metadata','title='+name,*PRORES,mov,
            '-map','[proxy]','-c:v','libx264','-threads',4,'-preset','veryfast','-crf',18,
            '-g',12,'-bf',2,'-movflags','+faststart',*COLOR,preview]
    return list(map(str,args))


def install(raw, destination, name):
    mov, preview = raw.parent/(name+'.mov'), raw.parent/(name+'.mp4')
    mark_prores(mov)
    for source_file,sub in ((mov,'Media'),(preview,'Proxy')):
        folder = destination/sub
        folder.mkdir(parents=True, exist_ok=True)
        shutil.move(str(source_file),str(folder/source_file.name))


def equipment():
    if os.getenv('ANGLE_DIR'):
        return Path(os.environ['ANGLE_DIR']).resolve()
    libraries = sorted((Path.home()/'Library/Caches/ms-playwright').glob(
        'chromium_headless_shell-*/chrome-headless-shell-mac-*/libEGL.dylib'))
    if not libraries:
        raise RuntimeError('Set ANGLE_DIR to the ANGLE runtime directory')
    return libraries[-1].parent


def recording(binary,assets,destination,mode,subject,*angles):
    runtime = equipment()
    args = [binary, str(assets)+os.sep, str(destination)+os.sep,'--seven',
            str(WIDTH),mode,str(subject),*angles]
    return subprocess.Popen(args,cwd=runtime,env={**os.environ,
        'VK_ICD_FILENAMES':str(runtime/'vk_swiftshader_icd.json')},
        stdout=subprocess.PIPE,text=True)


def perform(*args):
    with recording(*args) as proc:
        trace=proc.communicate()[0]
        if proc.returncode:
            raise subprocess.CalledProcessError(proc.returncode,proc.args,trace)
        return trace


def stream(raw,name,*args):
    # A full uncompressed Choir camera is almost 2 GB. Let the encoder
    # consume the GL rows while the renderer is still shooting. Stop the
    # other end on failure, including a renderer that never opens the FIFO.
    os.mkfifo(raw)
    command=encoder(raw,name)
    command[1:1]=['-progress','pipe:1','-nostats','-stats_period','60']
    with subprocess.Popen(command,stdout=subprocess.PIPE,text=True) as encode:
        try:
            with recording(*args) as camera:
                try:
                    while True:
                        try:
                            trace=camera.communicate(timeout=1)[0]
                            break
                        except subprocess.TimeoutExpired:
                            if encode.poll() not in (None,0):
                                raise RuntimeError(f'Encoder stopped on {name}')
                    if camera.returncode:
                        raise subprocess.CalledProcessError(camera.returncode,camera.args,trace)
                finally:
                    if camera.poll() is None:
                        camera.kill()
            stats=encode.communicate(timeout=120)[0]
            frames=re.findall(r'^frame=(\d+)$',stats,re.M)
            if encode.returncode or not frames or 'progress=end' not in stats:
                raise RuntimeError(f'Incomplete encode for {name}')
            return trace,int(frames[-1])
        finally:
            if encode.poll() is None:
                encode.kill()


def title(subject, binary, assets, printer, output, night=False):
    # A single portrait and matte at a time keeps the working set small.
    output.mkdir(parents=True,exist_ok=True)
    print('Developing title', CAST[subject],flush=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as d:
        perform(binary,assets,d,'portrait',subject,*(['A','night'] if night else []))
        print_command=[printer,output,str(subject),'full',d]
        if night:
            ink=Path(d)/'ink'
            ink.mkdir()
            perform(binary,assets,ink,'portrait',subject)
            print_command.append(ink)
        subprocess.run(print_command,cwd=ROOT,check=True)


def shoot(subject, angle, binary, assets, directory, night=False, direct=False):
    name = stem(subject,angle)
    start = time.monotonic()
    print('Recording', name, flush=True)
    with tempfile.TemporaryDirectory(prefix='expose-',dir=directory) as d:
        raw=Path(d)/f'{subject}-{angle}.rgba'
        args=(binary,assets,d,'angles',subject,angle,*(['night'] if night else []))
        if direct:
            trace,encoded=stream(raw,name,*args)
        else:
            trace=perform(*args)
        line = re.search(r'Roll (\d+) attack (\d+) contact (\d+) damage (\d+)(?: toss (\d+))?\n'
                         r'Frames (\d+) at 60 fps',trace)
        if not line or int(line[1])!=subject:
            raise RuntimeError(trace)
        _,launch,hit,damage,throw,frames = map(int,line.groups('-1'))
        labels = dict(subject=subject, fps=RATE, frames=frames, attack=launch, hit=hit,
                      damage=damage, throw=throw)
        if subject==4:
            wave = re.search(r'Second wave (\d+)',trace)
            if not wave:
                raise RuntimeError('Missing second Bell hit. Rebuild the capture binary.')
            labels['second']=int(wave[1])
        manifest = directory / f'{CAST[subject]}.json'
        if manifest.exists() and json.loads(manifest.read_text())!=labels:
            raise RuntimeError('Different action timings between cameras. Check the map and rebuild this set.')
        if direct:
            if encoded!=frames:
                raise ValueError(f'{name} encoded {encoded} of {frames} frames')
        else:
            if raw.stat().st_size!=WIDTH*HEIGHT*4*frames:
                raise ValueError(f'Incomplete exposure {raw}')
            subprocess.run(encoder(raw,name),check=True)
        install(raw,directory,name)
        manifest.write_text(json.dumps(labels,indent=2)+'\n')
    print(name, frames, 'frames, hit',hit,'in', round(time.monotonic()-start,1),'seconds',flush=True)


def scout(binary,assets):
    # Check each lens against world geometry on every tick, including
    # the unused handles. The stills are a separate look at both raids.
    for period in ('dusk','night'):
        dest=DAILIES/'scout'/period
        dest.mkdir(exist_ok=True,parents=True)
        night=period=='night'
        clock=['night'] if night else []
        rolls=NIGHT_ROLLS if night else ROLLS
        for subject,lenses in rolls.items():
            print(period,CAST[subject],lenses,flush=True)
            print(perform(binary,assets,dest,'angle-test',subject,lenses,*clock),end='')
        perform(binary,assets,dest,'portrait-test','45' if night else '2134759','A',*clock)
        perform(binary,assets,dest,'angle-keys','2134759','AB',*clock)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--binary', type=Path, default=BUILD/'dead-current-capture')
    p.add_argument('--assets', type=Path, default=BUILD/'assets')
    p.add_argument('--out', type=Path, default=WORK)
    p.add_argument('--rolls', help='creature numbers, in shooting order')
    p.add_argument('--angles', default='', help='optional camera letters, e.g. ACI')
    p.add_argument('--resume', action='store_true')
    p.add_argument('--stream',action='store_true',help='encode through a FIFO to avoid raw scratch files')
    p.add_argument('--night', action='store_true', help='record alternate Blackout takes in a separate folder')
    mode=p.add_mutually_exclusive_group()
    mode.add_argument('--scout',action='store_true',help='rehearse both lighting setups and capture comparison stills')
    mode.add_argument('--inserts', action='store_true', help='record the two bag cameras and the skyline')
    mode.add_argument('--titles', type=Path, metavar='PRINTER',
                   help='shoot and print animated names instead of recording action')
    mode.add_argument('--plates',type=Path,help='keep the portrait images and mattes for printing later')
    a = p.parse_args()
    if a.scout:
        scout(a.binary.resolve(),a.assets.resolve())
        return
    out=a.out.resolve()
    if a.stream and not hasattr(os,'mkfifo'):
        p.error('--stream requires a POSIX named pipe')
    if a.night:
        if a.inserts:
            p.error('--night applies to action and title cameras')
        out=out/'Blackout'
    out.mkdir(parents=True, exist_ok=True)
    if a.inserts:
        folder=DAILIES/'inserts'
        folder.mkdir(parents=True,exist_ok=True)
        rolls=a.rolls or '028'
        for r in rolls:
            print('Recording insert',r,flush=True)
            with tempfile.TemporaryDirectory(dir=folder) as tmp:
                perform(a.binary.resolve(),a.assets.resolve(),tmp,'inserts',r)
                for i in range(80):
                    src=Path(tmp)/f'{r}-{1000+i}.png'
                    src.replace(folder/src.name)
        return
    lenses=NIGHT_ROLLS if a.night else ROLLS
    defaults='54' if a.night and (a.titles or a.plates) else ''.join(map(str,lenses))
    for number in a.rolls or defaults:
        subject=int(number)
        if a.plates:
            a.plates.mkdir(parents=True,exist_ok=True)
            print('Exposing portrait',CAST[subject],flush=True)
            perform(a.binary.resolve(),a.assets.resolve(),a.plates.resolve(),'portrait',
                    subject,*(['A','night'] if a.night else []))
            continue
        if a.titles:
            title(subject,a.binary.resolve(),a.assets.resolve(),a.titles.resolve(),
                  DAILIES/('nightframes' if a.night else 'titleframes'),a.night)
            continue
        for angle in a.angles or lenses[subject]:
            name=stem(subject,angle)
            if a.resume and (out/f'{CAST[subject]}.json').exists() and (
                    (out/'Proxy'/(name+'.mp4')).is_file() and camera_file(out,name).is_file()):
                print('Keeping',name,flush=True)
                continue
            if shutil.disk_usage(out).free < (1 if a.stream else 4)*1024**3:
                raise RuntimeError('Not enough space for the next camera and its working frames')
            shoot(subject, angle, a.binary.resolve(), a.assets.resolve(), out, a.night,a.stream)


if __name__=='__main__':
    main()
