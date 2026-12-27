"""Review the light on matched camera ticks. All picture comes from in-game captures."""
import argparse
from pathlib import Path
import shutil
import subprocess
from edit_angles import WORK, EDIT, TEMP, MIX, FF, COLOR, SIGNAL, shots, check_frames, ff, bitrate
from edit_projects import NAMES
from record_angles import camera_file, ROOT, stem
from camera_room import TAKES

LIGHTING_STILLS=['5-B-215','1-B-197','4-B-215','7-A-235','2-A-240','3-A-263','9-B-204']
TITLES={3:26,2:26,1:27,4:25,7:35,9:26,5:36,0:30}
INK='0x080b15'
MINT='0x62f5d8'
SUN='0xffac74'
WHITE='0xf2f5fa'


def label(s,x,y,size,color=WHITE,span=None):
    timing='' if span is None else f":enable='between(n,{span[0]},{span[1]-1})'"
    value=s.replace(':',r'\:')
    return (f"drawtext=fontfile=docs/fonts/Anton-Regular.ttf:fontsize={size}:fontcolor={color}:"
            f"x={x}:y={y}:text='{value}'"+timing)


def box(x,y,w,h,c):
    return f'drawbox=x={x}:y={y}:w={w}:h={h}:c={c}:t=fill'


def board(inputs,width,filters,dst):
    cols=2
    rows=len(inputs)//cols
    if any(not f.is_file() for f in inputs):
        raise FileNotFoundError([f for f in inputs if not f.is_file()])
    vf=','.join([f'scale={width}:-2:flags=lanczos',f'tile={cols}x{rows}:padding=4:color={INK}']+filters)
    ff('-f','image2pipe','-c:v','png','-i','-','-vf',vf,'-frames:v',1,'-q:v',2,
       '-pix_fmt','yuvj444p','-update',1,dst,input=b''.join(f.read_bytes() for f in inputs))
    print(dst,flush=True)


def lights(dusk,night):
    frames=[folder/(key+'.png') for key in LIGHTING_STILLS for folder in [dusk,night]]
    layers=[f'pad=iw:ih+68:0:68:{INK}',label('DUSK   /   19:40',18,18,30,SUN),
            label('BLACKOUT   /   02:10',534,18,30,MINT),
            box(0,64,512,4,SUN),box(516,64,512,4,MINT)]
    for row,key in enumerate(LIGHTING_STILLS):
        name=NAMES[int(key[0])].upper()
        y=68+292*row+248
        layers.extend([box(0,y,226,40,INK+'@0.84'),label(name,12,y+8,21)])
    board(frames,512,layers,WORK/'Lighting.jpg')


def cards():
    folder=EDIT/'Cards'
    folder.mkdir(exist_ok=True,parents=True)
    frames=[]
    for k,t in TITLES.items():
        path=TEMP/('nightframes' if k in (4,5) else 'titleframes')/f'{k}-{t:04d}.png'
        name=NAMES.get(k,'The Throughborn').replace(' ','-')
        dest=folder/(name+'.png')
        if path.exists() or not dest.is_file():
            shutil.copyfile(path,dest)
        frames.append(dest)
    board(frames,768,[],WORK/'Throughborn-Cards.jpg')


def compare():
    # The two ungraded 60 fps rolls share game tick, camera, action and lens.
    # Select frames by index, avoiding H.264 seeks or nearest-time rounding.
    takes=[s for s in shots('Blackout') if s.source[1]!='T']
    total=takes[-1].end
    layers=[f'pad=1920:720:0:84:{INK}',box(0,80,960,4,SUN),box(960,80,960,4,MINT),
            box(958,84,4,540,INK),label('DUSK    /    19:40',34,22,36,SUN),
            label('BLACKOUT    /    02:10','w-tw-34',22,36,MINT),
            label('DEAD CURRENT','(w-tw)/2',24,31),
            box(0,624,1920,2,'0x343949')]
    subjects=list(dict.fromkeys(int(s.source[0]) for s in takes))
    for i,k in enumerate(subjects):
        group=[s for s in takes if int(s.source[0])==k]
        span=(group[0].start,group[-1].end)
        layers+=[label(f'{i+1:02d}   /   {len(subjects):02d}',34,652,32,MINT,span),
                 label(NAMES[k].upper(),170,648,40,WHITE,span),
                 label(TAKES[k][0].upper(),'w-tw-34',652,32,'0xb6c2d7',span)]
        x=i*1920//len(subjects)
        rule=box(x,712,1920//len(subjects)-3,8,MINT)
        layers.append(rule+f":enable='between(n,{span[0]},{span[1]-1})'")
    tmp=TEMP/'Blackout-Comparison.mp4'
    args=[FF,'-loglevel','error','-xerror','-nostdin','-y','-f','rawvideo','-pix_fmt','yuv420p',
          '-s','1920x540',*SIGNAL,'-framerate',30,'-i','-','-i',MIX/'Blackout-Mix.wav',
          '-map','0:v','-map','1:a','-vf',','.join(layers)+',setsar=1',
          '-af',f'atrim=end_sample={total*1600},afade=t=out:st={total/30-.42}:d=0.42',
          '-c:v','libx264','-crf',16,'-threads',5,'-preset','fast','-g',30,*COLOR,
          '-c:a','aac','-b:a',bitrate('Blackout'),'-movflags','+faststart',tmp]
    with subprocess.Popen(list(map(str,args)),stdin=subprocess.PIPE,cwd=ROOT) as mux:
        for s in takes:
            name=stem(int(s.source[0]),s.source[1])
            pick=f'trim=start_frame={s.first}:end_frame={s.first+s.duration*s.step}'
            if s.step>1:
                pick+=f",select='not(mod(n,{s.step}))'"
            filt=pick+',settb=1/30,setpts=N,scale=960:540:flags=lanczos,format=yuv420p'
            pair=f'[0:v]{filt}[a];[1:v]{filt}[b];[a][b]hstack=inputs=2:shortest=1[out]'
            ff('-i',camera_file(WORK,name),'-threads',3,'-i',camera_file(WORK/'Blackout',name),
               '-filter_complex_threads',3,'-filter_complex',pair,'-map','[out]',
               '-frames:v',s.duration,'-fps_mode','passthrough','-c:v','rawvideo',
               '-pix_fmt','yuv420p','-threads',2,'-f','rawvideo','-',stdout=mux.stdin)
        mux.stdin.close()
        if mux.wait():
            raise RuntimeError('Comparison render failed')
    check_frames(tmp,total)
    target=WORK/tmp.name
    tmp.replace(target)
    print(target,flush=True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--stills',nargs=2,metavar=('DUSK','NIGHT'),type=Path)
    p.add_argument('--cards',action='store_true')
    p.add_argument('--compare',action='store_true')
    a=p.parse_args()
    if a.stills:
        lights(*a.stills)
    if a.cards:
        cards()
    if a.compare or not (a.stills or a.cards):
        compare()
