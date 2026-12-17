#!/usr/bin/env python3
"""Original 80 BPM scores for the three cast films. No sample libraries.
Render on a 48 kHz sample clock with 22.5 picture frames per quarter note.
An 18 second turn spans six bars. A 24 second turn spans eight.
"""
from functools import lru_cache
from pathlib import Path
import csv
import math
import re
import subprocess
import sys
import wave

import numpy as np

from promos import FILMS, FF, FPS, OUT, REELS

HZ = 48000
BEAT = HZ*3//4
sin, exp, pi = np.sin, np.exp, np.pi
tau = 2*pi


def clock(seconds):
    return np.arange(round(seconds*HZ))/HZ


def hz(n):
    return 440*2**((n-69)/12)


def gate(t, rise, fall):
    return np.minimum(1, t/rise)*np.minimum(1, (t[-1]-t)/fall)


def filtered(x, lo, hi):
    f = np.fft.rfftfreq(len(x), 1/HZ)
    response = 1/np.sqrt((1+(lo/(f+.1))**6)*(1+(f/hi)**8))
    return np.fft.irfft(np.fft.rfft(x)*response, len(x))


def noise(t, low, high, seed):
    x = filtered(np.random.default_rng(seed).standard_normal(len(t)), low, high)
    return x/x.std()


def saw(p):
    return 1.05*np.arctan(5*sin(p)/(6.3+5*np.cos(p)))


def stamp(x):
    return x.astype(np.float32)


@lru_cache(None)
def kick(heavy):
    t = clock(.74)
    pitch = 48 if heavy else 54
    p = tau*(pitch*t+4.18*(1-exp(-t/.032))+.53*(1-exp(-t/.0022)))
    x = np.tanh(1.74*sin(p))*exp(-t*(6.9 if heavy else 9.0))
    x += .25*noise(t, 900, 5100, 777)*exp(-170*t)
    x += .135*sin(p*2.04)*exp(-15*t)
    return stamp(x*gate(t,.0004,.1))


@lru_cache(None)
def snare(hard):
    t = clock(.68)
    p = tau*(162*t+3.5*(1-exp(-t/.032)))
    shell = (.94*sin(p)+.48*sin(1.66*p+.4))*exp(-t*23)
    sizzle = noise(t,1220,8400,303)
    claps = sum(exp(-np.maximum(0,t-.009*i)*63)*(t>=.009*i) for i in range(3))
    wire = sizzle*(.32*claps+.21*exp(-t*13))
    gate_time = .246 if hard else .348
    room = (noise(t,305,2970,101)*.23+.04*sizzle)
    room *= np.interp(t,[0,.02,.065,gate_time-.025,gate_time,.67],[0,.12,.78,.52,0,0])
    return stamp(np.tanh((shell+wire+room)*1.55)*gate(t,.0007,.036))


@lru_cache(None)
def tom(n):
    t = clock(.81)
    p = tau*hz(n)*(t+.038*(1-exp(-t/.043)))
    x = (sin(p)+.36*sin(1.46*p+.1))*exp(-t*6.2) + .2*noise(t,411,3200,129)*exp(-90*t)
    return stamp(np.tanh(x*1.3)*gate(t,.0008,.08))


@lru_cache(None)
def hat(opened):
    t = clock(.69 if opened else .134)
    dust = noise(t,5720,12700,987)
    metal = sum(sin(tau*f*t) for f in [6387,7484,8991,10359])*.108
    return stamp((dust*.58+metal)*exp(-t*(12.3 if opened else 49))*gate(t,.001,.032))


@lru_cache(None)
def floor(n, length, colour):
    t = clock(.75*length+.054)
    p = tau*hz(n)*(t+.0044*(1-exp(-t/.013)))
    decay = exp(-t*6.1)
    head = sin(p+.46*decay*sin(2*p))
    harmonics = (.62*saw(p*2.003)+.49*saw(p*1.992+.36)+.26*sin(p*3.01))
    x = head*.92 + harmonics*(.21+.74*decay)
    if colour==1:
        x += .48*np.tanh(1.8*sin(p*2+.315*sin(.54*p)))*exp(-t*5.1)
    elif colour==2:
        x += (.6*saw(p*4.012)+.41*saw(p*3.969-.25))*exp(-t*7.5)
    x = np.tanh(x*1.32)*gate(t,.009,.083)*(.67+.33*decay)
    return stamp(filtered(x,26,1200))


@lru_cache(200)
def strings(n, bars, register):
    # Three free-running oscillators, with individual tape wander. The
    # higher register has a narrow vocal band during the Choir's builds.
    t = clock(3*bars+1.48)
    p = tau*hz(n)*(t+.00073*sin(2.1*t+n)+.00016*sin(4.89*t+.5*n))
    x = (.48*saw(p*1.0049+.074)+.47*saw(p*.992-1.37)+.42*saw(p*1.002-2.448))
    x += .29*sin(p*.999+.63*sin(p*2.004+.48*sin(t*1.03)))
    if register==1:
        x = .49*x+.63*sin(p+.48*sin(p+.7*t))
        for formant in (720,1125,2540):
            multiple = round(formant/hz(n))
            x += .105*sin(p*multiple+.56*sin(2.3*t+multiple))*(.67+.33*sin(.94*t+n))
    elif register==2:
        x += .29*saw(p*1.997+.46*sin(t*6))+.31*saw(2.012*p)
    env = gate(t,.31 if register!=2 else .117,1.49)*(.78+.22*sin(2.19*t+.94*n))
    return stamp(filtered(x*env,104,2900 if register==2 else 1850))


@lru_cache(140)
def keys(n, bright):
    t = clock(1.19)
    p = tau*hz(n)*(t+.00011*sin(22*t)+.000031*sin(42*t))
    fm = (1.53*exp(-t*15)+.217)*sin(p*(2.012 if bright else 1.001))
    x = sin(p+fm)+.26*sin(2.006*p+.61*sin(3*p))+.115*sin(5.012*p)
    x += .32*saw(p*1.006+.11)
    envelope = gate(t,.0038,.104)*exp(-t*(4.72 if bright else 6.45))
    return stamp(filtered(x*envelope,130,5530 if bright else 2340))


@lru_cache(120)
def lead(n, beats, portamento, voice):
    t = clock(.75*beats+.39)
    vib = .00041*sin(t*31)*np.minimum(1,t/.53)+.000283*sin(t*5.6)
    p = tau*hz(n)*(t+vib+(2**(portamento/12)-1)*.068*(1-exp(-t/.068)))
    x = .32*sin(p+.35*sin(2*p))
    for detune, phase in [(-.007,.82),(-.002,1.6),(.003,1.2),(.0083,0)]:
        q = p*(1+detune)+phase
        x += .29*saw(q)
        if voice==1:
            x += .13*saw(2*q)
        else:
            x += .127*sin(q+.44*sin(.5*q))
    env = gate(t,.09 if voice==0 else .034,.412)*(.68+.32*exp(-t*4))
    return stamp(filtered(x*env,147,3870 if voice else 2010))


@lru_cache(None)
def swash(length, backward):
    t = clock(length)
    u = t/length
    x = noise(t,390,4000,551)+.34*noise(t,4400,9100,515)
    y = noise(t,84,670,782)
    env = (1-u)**2.55
    wave = ((x+.43*y)*env+.25*y*(1-u))*gate(t,.021,.092)
    return stamp(wave[::-1] if backward else wave)


@lru_cache(None)
def impact(n):
    t = clock(3.8)
    p = tau*(hz(n)*t+6.75*(1-exp(-t/.081)))
    body = (sin(p)+.37*saw(2.01*p))*exp(-t*1.58)
    crash = .37*noise(t,60,820,418)*exp(-t*2.3)+.18*noise(t,802,7050,412)*exp(-t*1.78)
    return stamp((body+crash)*gate(t,.004,.27))


@lru_cache(48)
def teeth(n,beats):
    # Pulse-width modulation through a closing low pass for the sequencer.
    t = clock(beats*.75+.048)
    p = tau*hz(n)*(t+.0007*(1-exp(-54*t)))
    pulse = .84*sin(p) + .49*saw(2.003*p+.847)
    high = .52*saw(p+2.43+.78*sin(t*17))+.6*saw(3.995*p)
    tone = np.tanh(2*(pulse+high*(.17+.83*exp(-18*t))))
    return stamp(filtered(tone*gate(t,.003,.057)*exp(-2.5*t),65,2680))


@lru_cache(32)
def cry(n,beats,bend):
    # A bank of tape oscillators splits, rises towards the same pitch and
    # falls apart again. No recorded voices or combat sounds.
    t = clock(beats*.75)
    u = t/t[-1]
    vibrato = .00134*sin(31*t+.4*sin(9.7*t))*(.42+.58*u)
    pressure = .6+.38*sin(8.4*t+.58*sin(13.1*t))
    drift = np.interp(u,[0,.36,.63,.84,1],[-3,.2,0,bend,bend-2])
    p = tau*hz(n)*(np.cumsum(np.exp2(drift/12))/HZ+vibrato)
    x = .41*sin(p+.5*pressure*sin(p*1.009))+.44*saw(.994*p)
    x += .32*saw(1.013*p+4.11)+.27*saw(2*p+.17*sin(22.3*t))
    x += .12*sin(3.04*p+.5*sin(12*t))
    arc = np.sin(pi*u)**1.51
    return stamp(filtered(x*arc*(.71+.31*pressure),293,2850))


@lru_cache(16)
def piston(n):
    # Gated iron and low brass sharing a single envelope.
    t = clock(.741)
    p = tau*hz(n)*(t+.045*(1-exp(-t/.022)))
    x = .61*sin(p+1.83*sin(2.08*p)*exp(-5.2*t)) + .63*saw(1.013*p)
    x += .3*saw(1.994*p+.34*sin(29*t))+.31*saw(3.012*p)
    x += .22*noise(t,165,3720,200)*exp(-41*t)
    return stamp(filtered(np.tanh(x*1.47)*exp(-5.9*t)*gate(t,.005,.13),85,3250))


def plate(track, seconds, wet, seed):
    # Overlap-add a dark, decorrelated stereo impulse. Keep memory bounded
    # on the longer film and stop the reflections at picture end.
    block = 1<<17
    t = clock(seconds)
    n = 1 << (len(t)+block-1).bit_length()
    for ch in (0,1):
        decay = exp(-5.4*t/seconds)*np.minimum(1,t/.075)
        ir = noise(t,355,4220,seed+ch)*decay
        ir[:1302] = 0
        ir *= wet/np.linalg.norm(ir)
        transfer = np.fft.rfft(ir,n)
        dry = track[:,ch].copy()
        for i in range(0,len(track),block):
            x = dry[i:i+block]
            out = np.fft.irfft(np.fft.rfft(x,n)*transfer,n)
            size = min(len(x)+len(t)-1,len(track)-i)
            track[i:i+size,ch] += out[:size]


def echo(track, beats, repeats):
    dry = track.copy()
    for i,level in enumerate(repeats,1):
        n = round(beats*BEAT*i)
        track[n:] += dry[:-n,::(-1 if i%2 else 1)]*level

# Relative to the tonic. The low inverted bass keeps each phrase in the
# first two octaves of the synth, while the pads move by a few notes.
HARMONY = {
    'i':   ( 0, (12,19,27,34)), 'ii':  ( 1, (13,20,29,36)),
    'sus': ( 0, (12,19,26,31)), 'iv':  ( 5, (17,24,32,39)),
    'V':   ( 7, (14,19,26,35)), 'vi':  (-4, (15,20,27,36)),
    'VII': (-2, (17,22,26,34)), 'III': ( 3, (15,22,31,38)),
    'tr':  ( 6, (18,24,30,37)), 'v':   ( 7, (14,19,26,34))
}

# Each block is a particular actor, written in picture order. Bass character,
# kit density and lead colour change while the pulse stays locked.
CHARTS = {
    'horrors': [
        ('i i sus vi ii V',       1, 'bells'),   # Receiver
        ('i i vi vi VII V',      2, 'answer'),
        ('i ii i i iv V',        3, 'march'),
        ('vi vi iv iv i V',      1, 'ghost'),
        ('i i tr ii i V',        3, 'climb'),
        ('vi VII i i III VII',   2, 'glass'),
        ('iv iv i ii i V',       1, 'bells'),
        ('i ii vi VII i v',      3, 'march'),
        ('sus i ii ii iv iv',    0, 'ghost'),
        ('vi iv i i ii V',       2, 'bells'),
        ('i tr i vi iv V',       3, 'climb'),
        ('iv vi i i VII VII',    2, 'answer'),
        ('i i tr tr ii V',       3, 'march'),
        ('vi ii sus i iv V',     2, 'glass'),
        ('i sus vi iv ii V',     3, 'choir'),
    ],
    'authority': [
        ('i i ii i iv iv vi V',        2, 'march'),
        ('vi vi i i vi iv ii V',       1, 'answer'),
        ('i i ii V i vi iv V',         3, 'climb'),
    ],
    'raiders': [
        ('i i vi vi VII VII iv v',     1, 'glass'),
        ('vi VII i i vi VII iv v',     2, 'answer'),
        ('i i v v iv iv vi VII',       3, 'climb'),
        ('iv iv vi vi i i VII V',      1, 'ghost'),
        ('vi VII i i iv vi VII V',     3, 'answer'),
    ],
}


STRIKES = dict(caller='Signal lock', halo='Discharge', porter='Slam', hart='Gore',
               rasp='Pounce', moth='Dive', toll='Punch', venin='Spit', listener='Pressure wave',
               bell='Toll', canker='Retch', negative='Exposure', kiln='Ram',
               undertide='Leap', choir='Hold')


def cue_time(source, slug):
    with (source/'notes'/(slug+'.tsv')).open() as sheet:
        rows = csv.reader(sheet, delimiter='\t')
        next(rows)
        for frame, label in rows:
            if label == STRIKES[slug]:
                return int(frame)/FPS
    raise ValueError('Missing strike for '+slug)


def compose(key, source):
    cut = FILMS[key]
    n = cut.length*HZ
    idx = list(FILMS).index(key)
    root = (30,28,33)[idx]
    def bus():
        return np.zeros((n,2),np.float32)
    rhythm, bass, pads, seq, solo = [bus() for _ in range(5)]
    kicks = []

    def hit(track, beat, sound, vol, pan=0, lag=0):
        pos = round(BEAT*beat+lag*HZ)
        first = max(0,-pos)
        end = min(n-pos,len(sound))
        if first>=end:
            return
        for ch,g in enumerate((1-pan,1+pan)):
            track[pos+first:pos+end,ch] += sound[first:end]*(vol*math.sqrt(g))

    def roll(end, power, long=False):
        line = [(1,45,-.43),(.5,40,.5),(.25,36,.15)]
        if long:
            line = [(1.75,48,-.2),(1.5,42,.2)] + line
        for j,(time,pitch,pan) in enumerate(line):
            hit(rhythm,end-time,tom(pitch),power*(.64+j*.085),pan)

    def accent(b, full):
        hit(solo,b-1.75,swash(1.3125,True),.085 if full else .04,-.27)
        hit(solo,b,swash(2.1,False),.064 if full else .038,.33)
        if full:
            hit(rhythm,b,impact(root),.213)

    def foot(b,level):
        hit(rhythm,b,kick(idx!=2),level)
        kicks.append(b)

    def stab(b,harmony,length,gain,voice):
        for i,p in enumerate(harmony):
            hit(pads,b,strings(root+p,length,voice),gain*(.89 if i==3 else 1),(-.46,.46,-.21,.21)[i],.013*i)

    def motif(b, bar, theme, notes, bass_note):
        # Short, playable calls. A slower reply leaves room between the lead
        # and its dotted echo. Different lines return across the longer cut.
        choices = {
            'bells': ((0,12,1.2),(1.5,7,.7),(3,15,.9)),
            'answer': ((0,15,1.15),(1.5,14,.4),(2,12,1.54)),
            'climb': ((.5,0,.62),(1.5,7,.52),(2.25,12,1.42)),
            'glass': ((0,19,1.23),(1.75,15,1),(3,14,.8)),
            'ghost': ((0,14,2.41),(2.75,12,1.29)),
            'march': ((0,0,.49),(1.5,0,.49),(2.5,12,.56)),
            'choir': ((0,7,.56),(.75,12,.97),(2,14,.57),(3,15,.89)),
        }
        if bar in (0,4):
            line = choices[theme]
            for j,(offset,p,dur) in enumerate(line):
                if bar==4:
                    # Answer in the current chord.
                    p = notes[(2+j)%len(notes)]-12
                note = root+24+p
                if theme=='bells':
                    hit(solo,b+offset,keys(note+12,True),.106,(-.26,.21,-.12)[j])
                else:
                    amount = .144 if theme!='ghost' else .108
                    hit(solo,b+offset,lead(note,dur,-2 if j==0 else 1,idx),amount,(-.14,.12,-.046,.15)[j])
        elif bar==2 and theme not in ('ghost','bells'):
            hit(solo,b+.5,lead(root+notes[2]+12,2.51,-5,idx),.106,.13)
        elif bar==6:
            for j,pitch in enumerate((notes[1], notes[2], notes[3], notes[2])):
                hit(solo,b+j*.75,keys(root+12+pitch,True),.095,-.45+.3*j)
        elif bar in (1,3) and theme in ('ghost','bells','choir'):
            hit(seq,b+.243,keys(root+bass_note+43,False),.077,-.5 if bar==1 else .5)

    # Two bars of leader. The first percussive hit lands on the brush line.
    hit(pads,0,strings(root+12,2,1),.165,-.14)
    hit(pads,0,strings(root+19,2,0),.148,.23)
    hit(solo,0,swash(.75,True),.106,.15)
    hit(rhythm,1,impact(root),.44)
    hit(solo,1,keys(root+48,True),.13,-.08)
    hit(solo,2.5,keys(root+43,True),.115,.32)
    hit(solo,4,lead(root+36,2.17,-3,idx),.108,-.19)
    for j in range(3):
        hit(bass,4+j*.75,floor(root,.53,idx),.209)
    if idx==0:
        hit(solo,-.5,cry(root+42,5,2),.122,-.22)
        hit(solo,1.75,cry(root+39,4.5,-2),.111,.39)
        for j in range(5):
            hit(seq,5+j*.5,teeth(root+12,.271),.075,-.15)
    elif idx==1:
        for j,time in enumerate([1,1.5,1.75,4,5,5.5,6,6.25]):
            hit(rhythm,time,piston(root+12),.27 if j%3==0 else .134,.44*(-1)**j)
    roll(8,.26)
    beat = 8
    assert len(CHARTS[key])==len(cut.order)
    for chapter,(chart,level,theme) in enumerate(CHARTS[key]):
        phrase = chart.split()
        assert 3*len(phrase)==cut.seconds
        accent(beat,chapter in (0,4,8,12,len(cut.order)-1))
        # An early bell or a rising cluster leads into a strike. Different
        # timings are taken from the motion labels in each native study.
        if idx==0:
            cue = cue_time(source, cut.order[chapter])
            attack = beat+cue/.75
            for j,p in enumerate([43,44,31] if theme in ('ghost','choir','climb') else [43,42]):
                hit(solo,attack-3.9+.82*j,cry(root+p,4.9,-2 if j else 2),.097,.33*(-1)**j)
            hit(rhythm,attack,impact(root),.222)
            if theme=='choir':
                hit(solo,attack-.52,cry(root+51,4.7,-4),.201,.077)
                hit(solo,attack,cry(root+55,4.1,1),.112,-.166)
            if chapter in (0,3,8,13):
                hit(solo,beat+.45,cry(root+36,6,-4),.129,-.25)
            if chapter in (0,9):
                for i in range(3):
                    hit(solo,attack+i*.53,keys(root+54-i*5,True),.085,.22)
        for bar,chord in enumerate(phrase):
            b = beat + 4*bar
            degree, notes = HARMONY[chord]
            bottom = root+degree
            if bottom<26: bottom+=12
            if bottom>=39: bottom-=12
            final = bar==len(phrase)-1
            if not bar or chord!=phrase[bar-1] or bar>1 and phrase[bar-2]==chord:
                span = 2 if not final and phrase[bar+1]==chord else 1
                voice = 1 if theme in ('ghost','bells','choir') else 2 if idx==1 or level==3 else 0
                stab(b-.084, notes, span, .101 if level<2 else .089, voice)
            # Different amounts of space around the same tape clock.
            pattern = [(0,0,.94),(2.5,0,.84)]
            if level:
                pattern = (
                    [(0,0,.49),(.75,0,.28),(1.5,12,.45),(2,0,.46),(3,7,.36),(3.5,0,.25)],
                    [(0,0,.44),(.5,0,.36),(1,12,.32),(1.75,0,.3),(2,0,.46),(2.75,0,.3),(3.5,12,.31)],
                    [(0,0,.64),(.75,12,.4),(1.5,0,.41),(2,0,.5),(2.75,7,.33),(3.5,12,.34)]
                )[idx]
            for j,(offset,octave,span) in enumerate(pattern):
                if level==1 and j in (1,3) or final and offset>=3.25:
                    continue
                hit(bass,b+offset, floor(bottom+octave,span,idx),.305 if octave==0 else .158)
            if idx==0 and level>0:
                # A constant, slightly detuned low motor changes octave as
                # the figure turns. Leave the last two beats open.
                for j,p in enumerate((0,0,12,1,0,0,7,0)):
                    if final and j>=4 or level==1 and j%2: continue
                    hit(seq,b+j*.5,teeth(bottom+p+12,.324),.102 if j%3==0 else .067,(-1)**j*.187)
            if idx==1:
                strikes = (0,.75,1,2.5,3,3.5) if level==3 else (0,1,2.5,3.25)
                for j,step in enumerate(strikes):
                    if final and step>=3 or level==1 and j%2: continue
                    hit(rhythm,b+step,piston(bottom+12+7*(j%3==2)),.167+.086*(j==0),(-1)**j*.24)
                if bar in (0,3,6):
                    for k in range(3):
                        hit(solo,b+k*.023,lead(root+notes[k],1.12,-7,1),.089,.19*(k-1))
            # Half-time backbeat early on, then open the gate for the attack.
            if level or bar in (0,4):
                foot(b,.465)
                if level:
                    foot(b+2.5 if idx!=1 else b+2,.398)
                    if level>=2:
                        foot(b+1.5,.309)
                        if level==3 and not final: foot(b+3.5,.276)
                backs = [1,3] if level>=2 or idx==1 else [2]
                if idx==0 and (theme!='march' or bar<3):
                    backs = [] if level<=1 else [2]
                for off in backs:
                    if final and off==3: continue
                    hit(rhythm,b+off,snare(idx==1),.235 if idx==1 else .204,lag=.011)
                    if idx==1:
                        hit(rhythm,b+off-.125,snare(True),.093,-.327)
                        hit(rhythm,b+off+.125,tom(45),.157,.34)
                    if idx==0:
                        hit(rhythm,b+off,tom(37),.175,.17)
            if level:
                for j in range(8):
                    if not j%2 and level<2: continue
                    opened = j==7 and bar%2==0 or level==3 and j==3
                    hit(rhythm,b+j*.5,hat(opened),.060 if j%2 else .03,.263 if j%3==0 else -.235,
                        .014 if j%2 else .0)
                if level==3 and bar%2==1:
                    for off in [1.25,1.75,3.25]:
                        hit(rhythm,b+off,hat(False),.03,.32)
            if final:
                roll(b+4,.244 if level!=0 else .117, level>2)
            elif bar in (1,3) and level>1:
                hit(rhythm,b+3.75,tom(48),.082,.57)
                hit(rhythm,b+3.5,tom(42),.104,-.46)
            pattern = ((0,2,1,0,2,3,1,2), (0,0,2,1,0,2,3,2), (0,1,2,3,1,3,2,1))[idx]
            for j,choice in enumerate(pattern):
                if idx==0 and level<2 and j%3: continue
                if level==0 or (level==1 and j in (1,3,4,7)) or (final and j>5):
                    continue
                note = root+notes[choice]+(12 if theme!='march' else 0)
                hit(seq,b+j*.5,keys(note,idx!=1),.071 if j in (0,3) else .047,.56*sin(j*1.75))
            motif(b,bar,theme,notes,degree)
        beat += 4*len(phrase)
    assert (beat+8)*BEAT==n
    # Land on the wordmark, leaving a long decay over the silhouette.
    accent(beat,False)
    hit(rhythm,beat+.5,impact(root),.474)
    stab(beat+.46,(12,19,26,34),1,.135,1)
    hit(solo,beat+.5,keys(root+48,True),.167,-.135)
    hit(solo,beat+2,keys(root+43,True),.106,.275)
    hit(bass,beat+.5,floor(root,2.84,idx),.215)
    if idx==0:
        # Pull down the warm pad in favour of the high cluster and bass.
        pads *= .661
        bass *= 1.217
        solo *= 1.169
        hit(solo,beat+.153,cry(root+43,6,-1),.107,-.2)
    if idx==1:
        pads *= .60
        seq *= .86
        bass *= 1.13
    echo(seq,.75,[.315,.154,.083])
    echo(solo,.75,[.315,.168,.071])
    plate(pads,2.17,.443,510)
    plate(solo,2.34,.491,811)
    plate(rhythm,.56,.114,774)
    # Let the kick through the bass. Leave transients on the lead alone.
    t = clock(.38)
    duck = stamp(1-.512*exp(-9.6*t)*gate(t,.001,.072))[:,None]
    for k in kicks:
        pos = round(k*BEAT)
        bass[pos:pos+len(duck)] *= duck
        pads[pos:pos+len(duck)] *= (.41+.59*duck)
    for stem in [pads,bass,seq,solo]:
        rhythm += stem
    for i in range(0,n,HZ):
        x = rhythm[i:i+HZ]
        x[:] = np.tanh(1.29*x)
    rhythm[:480] *= np.linspace(0,1,480)[:,None]
    rhythm[-2*HZ:] *= np.linspace(1,0,HZ*2)[:,None]
    return rhythm

def master(key, source):
    y = compose(key, source)
    cut = FILMS[key]
    folder = REELS/key
    folder.mkdir(parents=True, exist_ok=True)
    if len(y)!=cut.length*HZ or not np.isfinite(y).all():
        raise ValueError('Bad studio print')
    # Measure rather than peak normalising. No limiter pumping on the tails.
    with subprocess.Popen([FF,'-nostats','-hide_banner','-f','f32le','-ar',str(HZ),'-ac','2',
                           '-i','-','-af','ebur128=peak=true:framelog=verbose','-f','null','-'],
                          stdin=subprocess.PIPE,stderr=subprocess.PIPE) as process:
        _,err = process.communicate(memoryview(y).cast('B'))
        if process.returncode:
            raise RuntimeError(err.decode())
    report = err.decode().split('Summary:')[-1]
    loudness = float(re.search(r'I:\s+(-?[0-9.]+) LUFS',report)[1])
    peak = float(re.search(r'Peak:\s+(-?[0-9.]+) dBFS',report)[1])
    gain = min(-15.7-loudness,-2.1-peak)
    y *= 10**(gain/20)
    (folder/'mix.txt').write_text(report+f'\nApplied gain {gain:.2f} dB\n')
    print(cut.song,cut.length,'seconds',round(loudness+gain,1),'LUFS',round(peak+gain,1),'dBTP',flush=True)
    with wave.open(str(OUT/(cut.song+'.wav')),'wb') as f:
        f.setparams((2,2,HZ,0,'NONE',''))
        for i in range(0,len(y),HZ):
            f.writeframesraw(np.rint(np.clip(y[i:i+HZ],-1,1)*32766).astype('<i2').tobytes())


if __name__=='__main__':
    master(sys.argv[1], Path(sys.argv[2]) if len(sys.argv)>2 else OUT.parent/'final')
