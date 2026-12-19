"""Decode each complete deliverable and check delivery, cadence and sound sync."""
import os
from pathlib import Path
import re
import subprocess
import sys
import wave
import numpy as np

W=Path(__file__).resolve().parents[3]/'captures/local/crossfire'
FF=os.environ.get('FFMPEG','ffmpeg')
N=2688
FPS=30
RATE=48000

def check(condition,message):
    if not condition:
        raise ValueError(message)

def decode(src,options):
    res=subprocess.run([FF,'-xerror','-nostdin','-nostats','-hide_banner','-i',str(src),*options,'pipe:1'],
        capture_output=True,check=False)
    log=res.stderr.decode()
    check(res.returncode==0,log[-1200:])
    return res.stdout,log

def verify(src):
    picture,hdr=decode(src,['-an','-vf','scale=160:90:flags=area','-fps_mode','passthrough',
                            '-pix_fmt','gray','-f','rawvideo'])
    source=hdr.partition('Stream mapping:')[0]
    size='1280x720' if 'Share' in src.name else '1920x1080'
    for token in (size,'30 fps','bt709','yuv420p','h264','aac','48000 Hz, stereo','00:01:29.60'):
        check(token in source,'Missing '+token+' in '+source)
    head=src.open('rb').read(128)
    check(b'moov' in head,'The index needs to precede the picture')
    frames=np.frombuffer(picture,np.uint8).reshape(-1,90*160)
    check(len(frames)==N,f'{src.name} has {len(frames)} frames')
    dark=set(np.flatnonzero(frames.max(1)<7))
    expected=set(range(57,60))|set(range(2442,2448))|set(range(2681,2688))
    check(dark.issubset(expected|{56,2680}) and expected.issubset(dark),f'Check black frames {sorted(dark^expected)}')
    delta=np.abs(np.diff(frames.astype('int16'),axis=0)).mean(axis=1)
    edges=np.flatnonzero(np.r_[True,delta>.12,True])
    a=np.argmax(np.diff(edges))
    hold=edges[a+1]-edges[a]
    print(src.name,size,'frames',len(frames),'longest hold',hold,'at',edges[a],flush=True)
    check(hold<30,'Possible stalled capture')
    audio,level=decode(src,['-vn','-af','ebur128=peak=true','-f','f32le'])
    after=level.rsplit('Summary:',1)[-1]
    lufs=float(re.search(r'I:\s+(-?\d+\.\d+) LUFS',after).group(1))
    peak=float(re.search(r'Peak:\s+(-?\d+\.\d+) dBFS',after).group(1))
    y=np.frombuffer(audio,'<f4').reshape(-1,2)
    with wave.open(str(W/'Crossfire.wav'),'rb') as sound:
        check(sound.getnframes()==N*RATE//FPS and sound.getframerate()==RATE,'Incorrect length in mix')
        ref=np.frombuffer(sound.readframes(sound.getnframes()),'<i2').reshape(-1,2).astype('f')/32768.
    check(0<=len(y)-len(ref)<1024,'AAC length mismatch')
    y=y[:len(ref)]
    check(np.isfinite(y).all() and np.max(abs(y))<1,'Invalid or clipping samples')
    corr=np.sum(y*ref,axis=0)/np.sqrt(np.sum(y*y,axis=0)*np.sum(ref*ref,axis=0))
    check(min(corr)>.96,'Drift, delay or swapped channels')
    check(-16<lufs<-12 and peak<-1,'Levels out of range')
    print(f'{len(y)/RATE:.3f} seconds, {lufs} LUFS, {peak} dBTP, channel correlation with PCM {corr}')
    if 'Share' in src.name:
        check(src.stat().st_size<50_000_000,'Share copy over 50 MB')

if __name__=='__main__':
    files=list(map(Path,sys.argv[1:])) or [W/('Dead-Current-Crossfire'+ext+'.mp4') for ext in ('','-Share')]
    for file in files:verify(file)
