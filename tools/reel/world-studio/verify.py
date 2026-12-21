"""Check both exports end to end, including the actual Studio renders."""
import argparse
from itertools import groupby
import json
import re
import subprocess
import wave

import numpy as np
from track import ATLAS, OUT, ROOT, WORK, SIZES, TICK, FPS, HZ, ffmpeg, edit, name


def scene_test():
    def same(filename):
        a,b = [(WORK/c/filename).read_bytes() for c in SIZES]
        assert a==b, filename+' differs between edits'
        return json.loads(a)
    scene = same('district.json')
    checks = same('checks.json')
    assert len(scene['districts'])==4 and len(scene['terrainNodes'])==2
    assert scene['props'][0]['assetId']=='neon-totem-sign'
    assert not checks['issues'], checks
    assert [checks[k] for k in ('buildings','entrances','gates','inside')]==[23,48,10,111]
    assert checks['triangles']>300_000
    return checks


def events(cut):
    with (WORK/(cut+'.events')).open() as src:
        cues = [(float(time),label) for time,label in
                (l.strip().split('\t') for l in src if l.strip())]
    shots = {q['id']:q for q in json.loads((WORK/(cut+'.json')).read_bytes())[3]}
    clock = edit(cut)
    assert sorted(shots)==list(range(clock['end']))
    sequence = {q: [clock[q],e] for q,e in zip(clock,list(clock.values())[1:])}
    for scene, threshold, label in [('water',6.8,'water commit'),('main',10.4,'main commit'),
           ('shops',24.1,'shops commit'),('houses',28.,'houses commit'),('yard',33.4,'yard commit'),
           ('ridge',37.,'ridge commit'),('sign',42.9,'sign set')]:
        if scene in sequence:
            pos = next(n for n in range(*sequence[scene]) if shots[n]['time']>=threshold)
            assert (pos,label) in cues, (cut,pos,label)
    for level in [1,2]:
        pos = next(n for n in range(*sequence['lights']) if shots[n]['light']==level)
        assert (pos,'relay '+str(level)) in cues
    pos = next(n for n in range(*sequence['section']) if shots[n].get('roofs_off'))
    assert (pos,'roof') in cues
    return cues


def canal_test(cut):
    # Check the water pixels in the actual panel after the stroke commits.
    # Upstream and downstream persist. At the bridge the road draws on top.
    w,h,_ = SIZES[cut]
    clock = edit(cut)
    def water(n):
        data = np.memmap(WORK/cut/f'{n:04d}.rgba',dtype=np.uint8,mode='r',shape=(h,w,4))
        area = data[int(h*.27):int(h*.73),w//2-215:w//2+215,:3]
        counts=np.all(area==[25,55,72],axis=2).sum(axis=1)
        return [int(counts[int(len(counts)*u)]) for u in (.23,.50,.82)]
    before = water(clock['water']-1)
    wet = water(clock['main']-2)
    after = water(clock['curve']-1)
    assert before==[0,0,0] and min(wet)>=35
    assert after[0]>=35 and after[-1]>=35 and after[1]==0
    return {'water_pixels': [before,wet,after]}


def audio(cut, movie):
    with wave.open(str(WORK/(cut+'.wav')),'rb') as src:
        assert src.getframerate()==HZ and src.getnchannels()==2 and src.getsampwidth()==2
        assert src.getnframes()==edit(cut)['end']*TICK
        ref=np.frombuffer(src.readframes(src.getnframes()),'<i2').reshape(-1,2)/32768
    run=ffmpeg('-xerror','-nostats','-i',movie,'-vn','-af','ebur128=peak=true','-f','f32le','-',
               stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    level=run.stderr.decode().split('Summary:')[-1]
    loud=float(re.search(r'I:\s+(-?[.\d]+) LUFS',level)[1])
    peak=float(re.search(r'Peak:\s+(-?[.\d]+) dBFS',level)[1])
    samples=np.frombuffer(run.stdout,'<f4').reshape(-1,2)
    assert -15<loud<-13 and peak<=-1, (loud,peak)
    assert len(ref)<=len(samples)<len(ref)+1024
    assert np.sqrt(np.mean((samples[:,0]-samples[:,1])**2))>.008
    # Each decoded second must still line up on both channels, including
    # the line going down, both lighting changes and the release tail.
    sync = min(np.corrcoef(ref[i:i+HZ,c],samples[i:i+HZ,c])[0,1]
               for i in range(0,len(ref),HZ) for c in range(2))
    assert sync>.96, (sync,movie)
    return {'LUFS':loud,'dBTP':peak,'min_audio_correlation':round(float(sync),4)}


def picture(cut,variant,cues):
    share = variant != 'master'
    if variant == 'web':
        stem = 'world-studio' + ('-short' if cut == 'tall' else '')
        path = ROOT/'docs/world-builder'/(stem+'.mp4')
        assert path.with_suffix('.vtt').read_bytes()==(OUT/'Captions'/(name(cut)+'.vtt')).read_bytes()
    else:
        path=(OUT/'Share' if share else OUT)/(name(cut)+'.mp4')
    head=path.read_bytes()
    assert head.index(b'moov')<head.index(b'mdat')
    if share:
        assert len(head)<25000000
    del head
    size=(1280,720) if share else (1920,1080)
    w,h=size[::-1] if cut=='tall' else size
    a,b=(90,160) if cut=='tall' else (160,90)
    run=ffmpeg('-xerror','-nostats','-i',path,'-an','-vf',f'scale={a}:{b}:flags=area,format=gray',
               '-fps_mode','passthrough','-f','rawvideo','-',stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    meta=run.stderr.decode()
    assert 'Video: h264 (High)' in meta and f'{w}x{h} [SAR 1:1' in meta and ', 30 fps' in meta
    assert 'yuv420p(tv, bt709, progressive)' in meta
    assert 'Audio: aac (LC)' in meta and '48000 Hz, stereo' in meta
    luma=np.frombuffer(run.stdout,np.uint8).reshape(-1,b,a).astype(np.int16)
    clock=edit(cut)
    assert len(luma)==clock['end']
    assert luma.std(axis=(1,2)).min()>5
    delta=abs(luma[1:]-luma[:-1]).mean(axis=(1,2))
    holds=[sum(1 for _ in frames) for still,frames in groupby(delta<.032) if still]
    # A brief still after the lasso shows the generated block.
    assert max(holds,default=0)<FPS*1.6, (cut,holds)
    for frame,label in cues:
        if label in ('shops commit','houses commit','ridge commit','yard commit','roof','relay 1','relay 2'):
            assert delta[int(frame)-1]>1., (cut,frame,label,delta[int(frame)-1])
    report = dict(file=str(path.relative_to(ROOT)),dimensions=[w,h],frames=len(luma),
                  bytes=path.stat().st_size,max_hold_frames=max(holds,default=0))
    report.update(audio(cut,path))
    print(report,flush=True)
    return path,report


def check(qr=False,raw=True,web=False):
    report = {'scene':scene_test(),'movies':[],'editor':{}}
    if web:
        for filename in ['checks.json','district.json']:
            assert (WORK/'wide'/filename).read_bytes()==(WORK/'web'/filename).read_bytes()
    codes=[]
    for cut in SIZES:
        sync=events(cut)
        if raw:
            report['editor'][cut]=canal_test(cut)
        for variant in (['master','share','web'] if web else ['master','share']):
            movie,video=picture(cut,variant,sync)
            report['movies'].append(video)
            if qr:
                clock=edit(cut)
                for f in (clock['close']+6,(clock['close']+clock['end'])//2,clock['end']-1):
                    png=WORK/f'atlas-{cut}-{variant}-{f}.png'
                    ffmpeg('-v','error','-ss',f/FPS,'-i',movie,'-frames:v',1,'-update',1,png)
                    codes.append(png)
    if qr:
        decoded=subprocess.check_output([WORK/'read-code', *codes],text=True).splitlines()
        assert decoded==[ATLAS]*len(codes)
        report['qr_samples']=len(decoded)
        print('Decoded',len(decoded),'Atlas codes.')
    (WORK/'delivery.json').write_text(json.dumps(report,indent=2)+'\n')


if __name__ == '__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--qr',action='store_true')
    p.add_argument('--without-raw',action='store_true')
    p.add_argument('--web',action='store_true')
    opts=p.parse_args()
    check(opts.qr,not opts.without_raw,opts.web)
