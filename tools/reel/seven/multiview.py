"""Make one time-locked mosaic per replay for the offline switching desk."""
import subprocess
from record_angles import WORK, FF, COLOR, CAST, ROLLS, NIGHT_ROLLS, LENSES, stem


def ff(*params):
    subprocess.run(list(map(str,[FF,'-nostdin','-loglevel','error','-y','-xerror',*params])),check=True)


def grid(subject,night=False):
    directory=WORK/'Review'
    directory.mkdir(exist_ok=True)
    source=WORK/'Blackout' if night else WORK
    angles=sorted((NIGHT_ROLLS if night else ROLLS)[subject])
    cols=2 if len(angles)==2 else 3
    wx,dy=1920//cols,1080//cols
    inputs,rows=[],[]
    for i,c in enumerate(angles):
        inputs.extend(['-threads',2,'-i',source/'Proxy'/(stem(subject,c)+'.mp4')])
        rows.append(f'[{i}:v]scale={wx}:{dy}:flags=lanczos,setsar=1[v{i}]')
    # A single decoder drives both the program monitor and every preview.
    # Five angles leave a spare surface for the frame/cue display in HTML.
    layout='|'.join(f'{i%cols*wx}_{i//cols*dy}' for i in range(len(angles)))
    rows.append(''.join(f'[v{i}]' for i in range(len(angles)))+
                f'xstack=inputs={len(angles)}:layout={layout}:shortest=1:fill=black[out]')
    file=directory/(('Blackout-' if night else '')+CAST[subject]+'.mp4')
    ff(*inputs,'-filter_complex_threads',4,'-filter_complex',';'.join(rows),'-map','[out]',
       '-an','-c:v','libx264','-threads',5,'-preset','fast','-g',12,'-crf',16,
       '-pix_fmt','yuv420p',*COLOR,'-movflags','+faststart',file)
    return file


def comparison():
    file=WORK/'Review/Hart.mp4'
    text='drawtext=fontfile=docs/fonts/Anton-Regular.ttf:fontsize=22:box=1:boxcolor=0x08091d@0.94:boxborderw=6'
    filters=[]
    for i,c in enumerate(ROLLS[2]):
        x,y=640*(i%3),360*(i//3)
        filters.append(f'drawbox=x={x}:y={y}:w=640:h=360:c=0x171227:t=2')
        filters.append(f"{text}:fontcolor=0x68ffe5:x={x+20}:y={y+18}:text='{c}    /    {LENSES[c].upper()}'")
    # The first 80 frames run at normal speed. The second pass uses every
    # 60 Hz sample at 30 fps, with one extra second at the first wounded tick.
    graphs=['[0:v]split=2[full][slow]',
            '[full]select=not(mod(n\\,2)),settb=1/30,setpts=N[a]',
            '[slow]settb=1/30,setpts=N,loop=loop=30:size=1:start=81,setpts=N[b]',
            '[a][b]concat=n=2:v=1:a=0,settb=1/30,setpts=N,'+','.join(filters)+','+
            f"{text}:fontcolor=white:x=w-39-tw:y=1030:text='REAL TIME':enable='lt(n,80)',"+
            f"{text}:fontcolor=white:x=w-39-tw:y=1030:text='HALF SPEED':enable='between(n,80,159)+gte(n,191)',"+
            f"{text}:fontcolor=0xffbb6e:x=w-39-tw:y=1030:text='HIT    /    080':enable='between(n,160,190)'[out]"]
    ff('-i',file,'-filter_complex',';'.join(graphs),'-map','[out]','-r',30,'-an',
       '-c:v','libx264','-preset','fast','-crf',17,'-threads',6,'-pix_fmt','yuv420p',
       *COLOR,'-movflags','+faststart',WORK/'Hart-Nine-Cameras.mp4')


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rolls')
    parser.add_argument('--night',action='store_true')
    args=parser.parse_args()
    for n in (map(int,args.rolls) if args.rolls else (NIGHT_ROLLS if args.night else ROLLS)):
        print('Rendering',CAST[n],flush=True)
        grid(n,args.night)
        if n==2 and not args.night:
            comparison()
