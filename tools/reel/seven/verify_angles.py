"""Check each sync roll, reference edit, archive and audio print without a GUI."""
import argparse
import csv
import json
import re
import subprocess
import wave
import zlib
from pathlib import Path
from urllib.parse import unquote, urlparse
import xml.etree.ElementTree as ET
from zipfile import ZipFile

import numpy as np
from edit_angles import FF, WORK, ROOT, EDIT, MIX, FILMS, MARKS, shots
from edit_projects import PUBLIC, project
from record_angles import camera_file, CAST, ROLLS, NIGHT_ROLLS, stem


def decode(path, count, fps, grid=0, *, tagged=True):
    w,h=(96,54) if not grid else (192 if grid==1 else 288,54*grid)
    proc=subprocess.run([FF,'-loglevel','info','-hide_banner','-nostdin','-xerror','-threads','3',
        '-i',str(path),'-an','-map','0:v:0','-filter_threads','2',
        '-vf',f'scale={w}:{h}:flags=area,format=gray','-fps_mode','passthrough',
        '-f','rawvideo','-'],check=True,capture_output=True)
    meta=proc.stderr.decode(errors='replace')
    video=next(line for line in meta.splitlines() if 'Video:' in line)
    size={1:'1920x540',2:'1920x720'}.get(grid,'1920x1080')
    assert f'{fps} fps' in video and size in video,(path,video)
    if tagged:
        assert 'bt709, progressive' in video,(path,video)
    if path.suffix=='.mov':
        assert 'prores (Standard)' in video and 'yuv422p10le' in video and '00:00:00:00' in meta
    else:
        assert 'h264' in video,(path,video)
    assert len(proc.stdout)==count*w*h,(path,count,len(proc.stdout)/(w*h))
    return np.frombuffer(proc.stdout,np.uint8).reshape(count,h,w).astype(np.int16)


def distance(a,b):
    return np.abs(a-b).mean(axis=(1,2))


def reels(subjects,night=False):
    report={}
    directory=WORK/'Blackout' if night else WORK
    lenses=NIGHT_ROLLS if night else ROLLS
    for k in subjects:
        name=CAST[k]
        info=json.loads((directory/(name+'.json')).read_text())
        assert info==json.loads((WORK/(name+'.json')).read_text())
        assert info['subject']==k and info['fps']==60
        assert all(info[x]==y for x,y in MARKS[k].items())
        n=info['frames']
        cols=2 if len(lenses[k])==2 else 3
        rows=(len(lenses[k])+cols-1)//cols
        mosaic=('Blackout-' if night else '')+name
        multi=decode(WORK/'Review'/(mosaic+'.mp4'),n,60,rows)
        rolls={}
        for i,lens in enumerate(sorted(lenses[k])):
            key=stem(k,lens)
            negative=decode(camera_file(directory,key),n,60)
            proxy=decode(directory/'Proxy'/(key+'.mp4'),n,60)
            y,x=54*(i//cols),96*(i%cols)
            tile=multi[:,y:y+54,x:x+96]
            err=distance(negative,proxy)
            sync=distance(negative,tile)
            motion=distance(negative[1:],negative[:-1])
            same=int(np.count_nonzero(motion==0))
            assert err.max()<1.6 and sync.max()<3,(key,err.max(),sync.max())
            assert same==0 and negative.mean(axis=(1,2)).min()>6,(key,same)
            rolls[lens]=dict(frames=n,proxy_max=round(float(err.max()),3),
                             mosaic_max=round(float(sync.max()),3),duplicates=same)
            print(f'{key} · {n} frames · worst luma error {err.max():.2f} / {sync.max():.2f}',flush=True)
        report[name]=dict(info=info,cameras=rolls)
    return report


def lighting():
    path=WORK/'Blackout-Comparison.mp4'
    raw=subprocess.run([FF,'-loglevel','error','-hide_banner','-nostdin','-xerror','-threads','3',
        '-i',str(path),'-an','-filter_threads','2','-vf',
        'crop=1920:540:0:84,scale=192:54:flags=area,format=gray','-fps_mode','passthrough',
        '-f','rawvideo','-'],check=True,capture_output=True).stdout
    result=np.frombuffer(raw,np.uint8).reshape(-1,54,192).astype(np.int16)
    seen={}
    end=0
    for s in shots('Blackout'):
        if s.source[1]=='T':
            break
        assert s.start==end
        k,letter=int(s.source[0]),s.source[1]
        for start,folder in [(0,WORK),(96,WORK/'Blackout')]:
            key=camera_file(folder,stem(k,letter))
            if key not in seen:
                n=json.loads((folder/(CAST[k]+'.json')).read_text())['frames']
                seen[key]=decode(key,n,60)
            expected=seen[key][s.first:s.first+s.duration*s.step:s.step]
            actual=result[s.start:s.end,:,start:start+96]
            error=distance(actual[:,:,1:-1],expected[:,:,1:-1])
            assert error.max()<2,(key,s.start,error.max())
        end=s.end
    assert len(result)==end
    print('Lighting comparison checked',end,'matched frames',flush=True)


def audio(path, key):
    def read(part):
        with wave.open(str(MIX/(key+'-'+part+'.wav')),'rb') as w:
            n=FILMS[key][0]*1600
            assert w.getparams()[:4]==(2,2,48000,n)
            return np.frombuffer(w.readframes(n),'<i2').reshape(n,2).astype(np.int32)
    master=read('Mix')
    assert abs(master-read('Music')-read('Effects')).max()<=1
    meta=subprocess.run([FF,'-nostdin','-hide_banner','-i',str(path),'-vn','-af',
        'ebur128=peak=true','-f','null','-'],capture_output=True,check=True).stderr.decode()
    assert re.search('Audio: aac.*48000 Hz, stereo',meta)
    loudness=float(re.findall(r'I:\s+(-?[\d.]+) LUFS',meta)[-1])
    peak=float(re.findall(r'Peak:\s+(-?[\d.]+) dBFS',meta)[-1])
    assert -16<loudness<-12 and peak<-1,(path,loudness,peak)
    raw=subprocess.run([FF,'-loglevel','error','-xerror','-i',str(path),'-vn','-ar',
                       '48000','-ac','2','-f','s16le','-'],check=True,capture_output=True).stdout
    aac=np.frombuffer(raw,'<i2').reshape(-1,2)
    assert len(master)<=len(aac)<len(master)+1024
    corr=min(np.corrcoef(x,y)[0,1] for i in range(0,len(master),48000)
             for x,y in zip(master[i:i+48000].T,aac[i:i+48000].T))
    assert corr>.96,(key,corr)
    return dict(lufs=loudness,peak_db=peak,min_correlation=round(float(corr),4))


def film(key):
    data=project(key)
    assert json.loads((EDIT/(key+'.json')).read_text())==data
    with (EDIT/(key+'.csv')).open() as f:
        rows=list(csv.DictReader(f))
    tree=ET.parse(EDIT/(key+'.xml'))
    items=tree.findall('sequence/media/video/track/clipitem')
    audio_items=tree.findall('sequence/media/audio/track/clipitem')
    assert len(audio_items)==4 and len(items)==len(rows)==len(data['cuts'])
    files={f.get('id'):Path(unquote(urlparse(f.findtext('pathurl')).path))
           for f in tree.iter('file') if f.find('pathurl') is not None}
    frames=[]
    t=0
    for shot,item,row in zip(shots(key),items,rows):
        source=files[item.find('file').get('id')]
        assert source==EDIT/row['file']==shot.clip()[0]
        start,end,first,last,length=[int(item.findtext(p)) for p in ('start','end','in','out','duration')]
        assert start==t==int(row['start'])==shot.start and end==shot.end
        assert first==shot.offset and last==first+shot.duration<=length
        video=decode(source,length,30)
        frames.append(video[first:last])
        t=end
    assert t==data['total']
    # A complete reconstruction from the interchange timeline, every frame.
    expect=np.concatenate(frames)
    master=EDIT/(key+'.mp4')
    public=ROOT/'captures'/(PUBLIC[key]+'.mp4')
    result=dict(frames=t,picture_strips=len(items),stereo_stems=2)
    for path,label in ((master,'reference'),(public,'share')):
        actual=decode(path,t,30)
        err=distance(expect,actual)
        assert err.max()<2.25,(path,int(err.argmax()),err.max())
        assert not np.count_nonzero(distance(actual[1:],actual[:-1])==0),path
        assert path.with_suffix('.vtt').read_bytes()==master.with_suffix('.vtt').read_bytes()
        result[label]=dict(file=path.name,average_luma_error=round(float(err.mean()),3),
                           worst_luma_error=round(float(err.max()),3),**audio(path,key))
    print(key,result,flush=True)
    return result


def packages():
    from edit_pack import HELP
    from camera_room import render
    for filename in ['Camera-Room','Relay-Hart-Edit','Throughborn-Edits']:
        with ZipFile(WORK/(filename+'.zip')) as z:
            names=set(z.namelist())
            assert z.testzip() is None
            assert len(names)==len(z.infolist())
            assert all(v.startswith(filename+'/') and '..' not in Path(v).parts for v in names)
            for member in z.infolist():
                rel=member.filename.split('/',1)[1]
                if rel.endswith(('.mp4','.wav','.png','.blend','.vtt')):
                    local=(WORK if filename=='Camera-Room' else EDIT)/rel
                    crc=0
                    with local.open('rb') as src:
                        while buf:=src.read(1024*1024):
                            crc=zlib.crc32(buf,crc)
                    assert crc==member.CRC,(filename,rel)
            if filename=='Camera-Room':
                assert z.read(filename+'/index.html').decode()==render(False)
                assert len([v for v in names if '/Proxy/' in v])==55
                assert len([v for v in names if '/Review/' in v])==12
                assert filename+'/Blackout-Comparison.mp4' in names
                assert z.read(filename+'/Cameras.json')==(WORK/'Cameras.json').read_bytes()
                for key in FILMS:
                    assert filename+'/Edit/'+key+'.mp4' in names
                    assert filename+'/Edit/'+key+'.vtt' in names
                print('Archive checked',filename,flush=True)
                continue
            assert z.read(filename+'/README.txt').decode().startswith(HELP)
            if filename=='Throughborn-Edits':
                assert len([v for v in names if '/Cards/' in v])==8
            for key in (['Relay-Hart'] if filename=='Relay-Hart-Edit' else FILMS):
                xml=ET.fromstring(z.read(filename+'/'+key+'.xml'))
                for file in xml.iter('pathurl'):
                    assert filename+'/'+file.text in names
                for ext in ('.json','.csv','.blend','.vtt'):
                    assert z.read(filename+'/'+key+ext)==(EDIT/(key+ext)).read_bytes()
        print('Archive checked',filename,flush=True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('mode',choices=['all','films','cameras','packages','hart'],default='all',nargs='?')
    args=p.parse_args()
    if args.mode in ('all','cameras'):
        (WORK/'Camera-checks.json').write_text(json.dumps(reels(CAST),indent=2)+'\n')
        (WORK/'Blackout/Camera-checks.json').write_text(json.dumps(reels(NIGHT_ROLLS,True),indent=2)+'\n')
        lighting()
    if args.mode in ('all','films','hart'):
        report={k:film(k) for k in (['Relay-Hart'] if args.mode=='hart' else FILMS)}
        if args.mode!='hart':
            (WORK/'Film-checks.json').write_text(json.dumps(report,indent=2)+'\n')
    if args.mode in ('all','packages'):
        packages()
