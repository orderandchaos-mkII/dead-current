"""Conform game sound, deck transport and score to the picture edits."""
import score as m
import numpy as np
from score import FRAME, HZ, N, HERE, OUT, clock, norm, sine, noise, fade, save, empty, colour
import argparse
import os
from pathlib import Path
import subprocess

ROOT = HERE.parents[2]

def find_ableton_score(explicit=None):
    if explicit:
        return Path(explicit)
    candidates = [
        ROOT / 'ableton/Dead-Current-Crossfire/Afterimage-Ableton.wav',
        OUT / 'Afterimage-Ableton.wav',
    ]
    for c in candidates:
        if c.is_file():
            return c
    d = ROOT / 'ableton/Dead-Current-Crossfire'
    if d.is_dir():
        wavs = sorted(list(d.glob('*.wav')) + list(d.glob('*.aif')) + list(d.glob('*.aiff')),
                      key=lambda p: p.stat().st_mtime, reverse=True)
        if wavs:
            return wavs[0]
    return None

def load_ableton_bed(path: Path):
    ff = os.environ.get('FFMPEG', 'ffmpeg')
    if ff == 'ffmpeg':
        for exe in sorted((ROOT / 'build/turntable-tools/imageio_ffmpeg/binaries').glob('ffmpeg-*')):
            if exe.is_file():
                ff = str(exe)
                break
    res = subprocess.run(
        [ff, '-v', 'error', '-i', str(path), '-ac', '2', '-ar', str(HZ), '-f', 'f32le', 'pipe:1'],
        capture_output=True, check=True,
    )
    x = np.frombuffer(res.stdout, dtype='<f4').reshape(-1, 2).copy()
    if len(x) < N:
        x = np.vstack([x, np.zeros((N - len(x), 2), dtype=np.float32)])
    else:
        x = x[:N]
    # Match target RMS (~0.28) so gameplay SFX, Ox roars, and music ducks sit cleanly.
    rms = float(np.sqrt(np.mean(x * x)))
    if rms > 1e-5:
        x *= (0.28 / rms)
    # Clean tail fade on the final 0.5s so there is never an abrupt end click.
    x *= m.s(np.arange(N), N - 1, N - HZ * 0.50)[:, None].astype(np.float32)
    print(f'Loaded Ableton score: {path} (raw rms={rms:.4f} -> scaled rms=0.2800)')
    return x

def cuts():
    lines = (HERE/'cut.tsv').read_text().splitlines()
    entries=[l.split('|')[0].split() for l in lines if l and l[0]!='#']
    for (start,name,first,style),nxt in zip(entries,entries[1:]):
        yield int(start), name, int(first), style, int(nxt[0])-int(start)

def master(score_path=None):
    ableton_wav = find_ableton_score(score_path)
    if ableton_wav is not None:
        bed = load_ableton_bed(ableton_wav)
    else:
        bed = np.fromfile(OUT/'music.f32','<f4').reshape(N,2)
    field,foley,desk=empty(),empty(),empty()
    def fx(frame,a,gain=1,pan=0,layer=None):
        m.add(foley if layer is None else layer,frame*FRAME,a,gain,pan)
    def cue(frame,name,gain,pan=0,speed=1):
        a=np.fromfile(OUT/'samples'/(name+'.f32'),'<f4')
        if speed!=1:a=np.interp(np.arange(0,len(a)-1,speed),np.arange(len(a)),a)
        fx(frame,norm(a)*fade(clock(len(a)/HZ),.001,.012),gain,pan)
    def wash(frame,seconds,level,pan=0,rise=True):
        t=clock(seconds)
        p=t/seconds
        amp=(.16+.84*p*p) if rise else np.exp(-p*6)
        air=noise(t,430,7100)*.53+noise(t,90,750)*.75
        tune=49*t+83*t*p
        body=(sine(tune)+.4*sine(tune*1.5))*amp
        snd=norm((air+body)*amp*fade(t,.07 if rise else .013,.014 if rise else .17))
        if rise:frame-=seconds*30
        fx(frame,snd,level,pan,desk)
    def slam(frame,level=1):
        t=clock(1.43)
        x=sine(40*t+4.3*(1-np.exp(-t*15)))+.36*sine(63*t+4*(1-np.exp(-t*7)))
        effect=.51*np.tanh(1.76*x)*np.exp(-3.72*t)+.259*noise(t,61,1440)*np.exp(-9.64*t)
        fx(frame,effect*fade(t,.00087,.26),level,0,desk)
    def blip(frame,pitch,gain,pan=0,span=.168):
        t=clock(span)
        y=sine(t*pitch+.143*np.exp(-t*40)*sine(t*pitch*2))+.24*sine(pitch*1.997*t)
        fx(frame,norm(y)*fade(t,.002,.05)*np.exp(-16*t),gain,pan,desk)
    # Two 800-sample game blocks per picture, with a short audio handle
    # before and after each cut to keep tails from clicking.
    masses={'load':2.4,'sweep':.74,'field':1.02,'actor':.86,'live':1.32,'search':1.46}
    for frame,name,begin,style,duration in cuts():
        if style not in masses:continue
        f=OUT/'negative'/name/'raid.f32'
        x=np.fromfile(f,dtype='<f4').reshape(-1,2)
        a=begin*FRAME
        b=a+duration*FRAME
        assert b<=len(x), (name,b,len(x))
        handle=min(a,720)
        end=min(b+4080,len(x))
        take=x[a-handle:end]
        arm=fade(clock(len(take)/HZ),.014,.071)[:,None]
        m.add(field,frame*FRAME-handle,take*arm,masses[style])
    # Control panel, contact sheet and five different socket detents.
    cue(143,'line',.43)
    for j in (144,149,153,174,180,183,210,235,241):
        blip(j,[493.88,554.36,659.25,739.99,830.61][j%5]*(2 if j<154 else 1),.122 if j==210 else .073,.2)
    for j in (151,165,194,232,247):
        t=clock(.105)
        a=noise(t,900,7300)*np.exp(-t*47)*fade(t,.003,.04)
        fx(j,a,.050,.55*(-1)**j,desk)
    cue(209,'end',.46,.27)
    cue(425,'cloth',.24)
    for j,q in enumerate((432,444,456,468,480,492)):
        side=.37*(-1)**j
        cue(q-1,'line' if j%2 else 'end',.49,side,1+.11*j)
        blip(q,[277,370,440,554,554,739.99][j],.138,-side)
        t=clock(.28)
        a=noise(t,142,1620)*np.exp(-35*t)*.47+sine(84*t+2*(1-np.exp(-74*t)))*np.exp(-30*t)
        fx(q,a*fade(t,.0005,.15),.33,0,desk)
    for j in (512,514,517):
        blip(j,622.25*2**((j-512)/12),.047,(-1)**j*.3,.066)
    wash(543,1.2,.42,-.46)
    wash(556,.69,.43,.48,False)
    cue(560,'hit-1',.46,.2,1.6)
    # Reloads come straight from the action tracks. The insert on every
    # second beat gets a metal transient with a different pitch.
    for j,frame in enumerate([580,593,617,638,646,655,664]):
        cue(frame,'end' if j%2 else 'line',.28,-.24+.073*j,1.47-.09*j)
    cue(579,'hit-1',.29,-.44,1.6)
    cue(964,'cloth',.22,.37)
    cue(981,'line',.34,.32,1.15)
    cue(1031,'end',.44,-.28,1.0)
    # Extra perspective on an off-camera opponent and passing rounds.
    for frame,pan,level in [(705,.33,.43),(728,-.68,.44),(778,-.47,.31),(860,.51,.27),(1394,.58,.29),
                            (1468,-.45,.34),(1548,-.56,.32),(1660,-.28,.32),(1938,.38,.22),(2102,.42,.36),(2140,-.5,.42)]:
        cue(frame,'hit-8',level,pan,1.08)
    for frame in [747,810,918,935,1440,1536,1690,1740,1962,2066,2167]:
        cue(frame,'hit-14',.29,.22*(-1)**frame)
    for frame,kind,level,pan in [(1218,1,.30,-.22),(1232,8,.44,-.12),(1247,2,.52,-.15),
            (1328,3,.31,.16),(1388,4,.44,-.28),(1420,5,.46,-.15),(1540,3,.40,.18),(1616,4,.44,-.20),
            (1788,3,.44,-.10),(1816,4,.48,.06),(1938,4,.50,.0),(1960,7,.52,.0)]:
        cue(frame,'ox-'+str(kind),level,pan)
    cue(1512,'cloth',.24,.14)
    cue(1584,'cloth',.26,-.10)
    # Hiss, downward pressure and damped impact inside the throat.
    for frame,amount in [(46,.38),(2402,.56)]:
        t=clock(.96)
        a=noise(t,90,1300)*.5+np.tanh(sine(128*t-46*t*t)*2)
        fx(frame,a*fade(t,.03,.49)*np.exp(-3*t),amount,0,desk)
        cue(frame+3,'hit-14',.46,.07,.61)
    # Bar changes and the lamp's eye catch.
    for i,secs,lev in [(60,.42,.72),(143,.7,.38),(264,.8,.47),(336,.23,.24),(384,.38,.58),
                       (432,.25,.4),(504,.31,.39),(576,.28,.43),(672,.33,.5),(744,.18,.25),
                       (960,.18,.28),(1056,.42,.42),(1188,.34,.34),(1248,1.0,.68),(1344,.54,.52),
                       (1416,.32,.42),(1512,.26,.34),(1584,.34,.44),(1656,.22,.32),(1728,2.2,.72),
                       (1938,.32,.46),(2016,.35,.44),
                       (2136,.18,.29),(2208,.44,.49),(2376,.23,.28),(2448,.33,.89),(2568,.34,.46)]:
        wash(i,secs,lev,.31 if i%7 else -.36)
    for i,lev in [(0,.52),(60,1.08),(264,.55),(384,.89),(504,.42),(672,.77),(1056,.57),
                  (1248,1.08),(1344,.65),(1416,.68),(1512,.48),(1584,.56),(1728,1),(1820,.62),
                  (1960,.86),(2016,.62),(2208,.52),(2376,.87),(2448,1.18),(2568,.71)]:
        slam(i,lev)
        wash(i,1.13,.44*lev,-.08,False)
    for i,lev in [(60,.98),(62,.74),(64,.48),(140,.91),(382,.91),(430,.91),(504,.91),
                  (1248,.96),(1340,.91),(2375,.91),(2443,.91),(2566,.91),(2651,.91)]:
        t=clock(.161)
        stripe=np.sign(sine((65+23*sine(t*55))*t))
        audio=.22*noise(t,460,11500)*stripe+.085*sine(t*1405)*np.sign(sine(t*90))
        fx(i,audio*fade(t,.0006,.046)*np.exp(-16.1*t),lev,0,desk)
    for i,level in [(2317,.09),(2336,.12),(2350,.15),(2362,.19)]:
        blip(i,1096,level,.1,.109)
    cue(2651,'end',.33)
    # The soundtrack dips around gameplay. Keep the ambience in mono, with
    # enough room along the sides for reflections and moving combatants.
    def gain(points):
        return np.interp(np.arange(N)/FRAME,*zip(*points))[:,None].astype(np.float32)
    bed*=gain([(0,.72),(43,.53),(51,.09),(59,.09),(61,.88),(146,.92),(380,.91),(536,.83),
         (576,.49),(664,.49),(672,.91),(737,.87),(744,.66),(794,.64),(806,.43),(850,.46),
         (868,.66),(954,.68),(962,.62),(1046,.66),(1056,.91),(1236,.92),(1248,.94),(1335,.72),
         (1344,.72),(1416,.76),(1512,.72),(1584,.78),(1716,.92),(1745,.84),
         (1776,.68),(1840,.62),(1938,.74),(1960,.82),(2016,.88),(2184,.88),
         (2208,.73),(2352,.44),(2372,.12),(2401,.16),(2435,.03),
         (2447,.02),(2451,.98),(2568,.92),(2651,.79),(2679,0)])
    scene=field+foley*.78+desk*.83
    scene+=m.plate(foley,.78)*.266
    # The compressor follows the two channels together. A lookahead of
    # 12 ms leaves the initial report clear without a hard digital clip.
    bus=colour(scene+bed,24,18400,2)
    bus*=gain([(0,0),(1,1),(53.5,1),(56.8,.02),(59.8,.02),(60.15,1),(2372,1),(2374,.12),
               (2376,.94),(2436,1),(2442,.02),(2447,.03),(2448.7,1),(2654,1),(2682,0)])
    pk=np.abs(bus.reshape(-1,96,2)).max((1,2))
    reduction=np.minimum(.85,.47/np.maximum(.001,pk))
    for i in range(1,len(reduction)):
        reduction[i]=min(reduction[i],.02*.85+.98*reduction[i-1])
    for i in range(len(reduction)-2,-1,-1):
        reduction[i]=min(reduction[i],.176*.85+.824*reduction[i+1])
    bus*=np.interp(np.arange(N)/96,np.arange(len(pk))+.5,reduction)[:,None]
    bus=np.tanh(bus*1.7)
    np.asarray(bus,dtype='<f4').tofile(OUT/'master.f32')
    np.asarray(scene,dtype='<f4').tofile(OUT/'effects.f32')
    print('peak / rms',abs(bus).max(),np.sqrt((bus*bus).mean()))
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--trim',type=float,default=-4.3)
    p.add_argument('--gain-only',action='store_true')
    p.add_argument('--score',type=str,default=None,help='External WAV/AIFF score bounce (e.g. from Ableton Live)')
    args=p.parse_args()
    if not args.gain_only:master(args.score)
    bus=np.fromfile(OUT/'master.f32','<f4').reshape(N,2)*10**(args.trim/20)
    assert np.isfinite(bus).all() and np.max(abs(bus))<1
    save(OUT/'Crossfire.wav',bus)
