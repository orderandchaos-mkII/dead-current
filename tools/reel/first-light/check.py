"""Test the films, without uploading any footage or touching the game."""
import argparse
import os
from pathlib import Path
import re
from struct import unpack_from
import subprocess
import wave
import numpy as np

ROOT = Path(__file__).resolve().parents[3]
WORK = ROOT / 'build/first-light'
FF = os.environ.get('FFMPEG', 'ffmpeg')


def boxes(buf,l,r):
    while l<r:
        n,key=unpack_from('>I4s',buf,l)
        assert 8<=n<=r-l, (key,n)
        yield key,(l+8,l+n)
        l+=n


def inspect(path,n,fix):
    # mov_text defaults to visible on some players. Disable only the caption
    # track of these muxes. The user can still turn on English sound captions.
    with path.open('r+b' if fix else 'rb') as f:
        buf=f.read(1024*1024)
        top=boxes(buf,0,len(buf))
        for name,span in top:
            if name==b'moov':
                break
            assert name in [b'ftyp',b'free'], 'Not fast start'
        tracks=[]
        for key,sp in boxes(buf,*span):
            if key!=b'trak':
                continue
            tr=dict(boxes(buf,*sp))
            md=dict(boxes(buf,*tr[b'mdia']))
            start=md[b'hdlr'][0]+8
            kind=buf[start:start+4]
            tracks.append(kind)
            if kind==b'vide':
                hz=unpack_from('>I',buf,md[b'mdhd'][0]+12)[0]
                table=dict(boxes(buf,*dict(boxes(buf,*md[b'minf']))[b'stbl']))
                runs,count,duration=unpack_from('>III',buf,table[b'stts'][0]+4)
                assert (runs,count,duration*24)==(1,n,hz)
            if kind in (b'sbtl',b'text',b'subt'):
                assert b'English CC' in buf[slice(*sp)] and b'tx3g' in buf[slice(*sp)]
                off=tr[b'tkhd'][0]+3
                if fix:
                    f.seek(off)
                    f.write(bytes([buf[off]&254]))
                else:
                    assert buf[off]&1==0
        assert len(tracks)==3 and b'vide' in tracks and b'soun' in tracks
        assert set(tracks) & {b'sbtl',b'text',b'subt'}


def cues(text,end):
    def stamp(s):
        a,b,c=map(int,re.fullmatch(r'(?:00:)?(\d\d):(\d\d)\.(\d\d\d)',s).groups())
        return a*60000+1000*b+c
    head,*blocks=re.split(r'\n\n+',text.strip())
    assert head=='WEBVTT' and blocks
    items=[]
    last=0
    for block in blocks:
        times,copy=block.split('\n',1)
        a,b=map(stamp,times.split(' --> '))
        assert last<=a<b<=end
        assert re.fullmatch(r'\[[^\[\]]+\]',copy)
        items.append((a,b,copy))
        last=b
    return items


def test(path,fix):
    short=path.stem.startswith('Dead-Current-The-Rip')
    current=path.stem.endswith('-Storyboard')
    variant=('origin' if short else 'boards') if current else ('rip' if short else 'opening')
    n=720 if short else 2592 if current else 2160
    if 'Master' not in path.stem:
        assert path.stat().st_size < 100*1024**2, 'Check web export size'
    inspect(path,n,fix)
    if fix:
        inspect(path,n,False)
    def run(*args):
        return subprocess.run([FF,'-nostdin','-hide_banner','-nostats','-v','info','-xerror',
                               '-i',path,*args],check=True,capture_output=True)
    cc=run('-map','0:s','-f','webvtt','-')
    log=cc.stderr.decode()
    for token in ['1920x1080','yuv420p(tv, bt709','Video: h264 (High)','48000 Hz, stereo','Audio: aac (LC)']:
        assert token in log,token
    sidecar=ROOT/'captures'/path.name.replace('-Master','').replace('.mp4','.vtt')
    assert cues(cc.stdout.decode(),n*1000/24)==cues(sidecar.read_text(),n*1000/24)
    data=run('-map','0:v','-vf','scale=192:108:flags=area,format=gray','-f','rawvideo','-',
             '-map','0:a','-af','ebur128=peak=true:framelog=verbose','-f','null','-')
    frames=np.frombuffer(data.stdout,'u1').reshape(n,192*108)
    intensity=frames.mean(axis=1)
    times=np.arange(n)/24
    excepts=(times<.67)|(times>n/24-.72)
    if not short and not current:
        excepts|=(times>69.2)&(times<71.66)
    assert np.min(intensity[~excepts])>4,'Unplanned black frame'
    delta=np.mean(abs(np.diff(frames.astype('i2'),axis=0)),axis=1)
    pos=0
    motion={'sun','jet','road','earth','tracking','collision'}
    for line in (Path(__file__).parent/(variant+'.cut')).read_text().splitlines():
        key,_,length=line.split()
        stop=pos+int(length)
        if current and pos:
            assert delta[pos-1]>2, key+' missing board cut'
        if not current and key in motion:
            assert np.mean(delta[pos:stop-1]>.025)>.86, key+' unexpectedly static'
        if current and key=='beam':
            assert np.max(delta[pos:stop-1])>.08, 'Beam did not fire'
        pos=stop
    assert pos==n
    levels=data.stderr.decode()
    level=float(re.findall(r'I:\s+(-?[.\d]+) LUFS',levels)[-1])
    peak=float(re.findall(r'Peak:\s+(-?[.\d]+) dBFS',levels)[-1])
    assert -16.5<level<-13 and peak<=-1.0,(level,peak)
    # Compare decoded AAC with the synthesised music and effects, one second
    # at a time. This also detects timing errors or an accidental speech track.
    master=WORK/(variant+'-premix.wav')
    if master.exists():
        with wave.open(str(master),'rb') as f:
            assert (f.getframerate(),f.getnchannels(),f.getnframes())==(48000,2,n*2000)
            original=np.frombuffer(f.readframes(n*2000),'<i2').astype('f')
        raw=run('-map','0:a','-f','s16le','-').stdout
        decoded=np.frombuffer(raw,'<i2')
        assert 0<=len(decoded)-len(original)<2048
        def power(d):
            return np.mean((d.reshape(-1,96000))**2,axis=1)
        err=power(decoded[:len(original)]-original*10**(-.8/20))/np.maximum(1,power(original))
        assert np.max(err)<.06, (np.max(err),np.argmax(err))
    print(path.name,'/',n,'frames /',len(cues(cc.stdout.decode(),n*1000/24)),
          'cues /',level,'LUFS /',peak,'dBTP /',round(path.stat().st_size/1e6,1),'MB')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--finish',action='store_true')
    parser.add_argument('files',type=Path,nargs='+')
    opts=parser.parse_args()
    for name in opts.files:
        test(name,opts.finish)
