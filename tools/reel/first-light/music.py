"""Eight minutes. Instrumental cue and synchronised Foley for both First light edits.
Run once per edit so instrument caches and random streams start in the same state.
"""
from __future__ import annotations

import sys
from functools import lru_cache
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
WORK = ROOT / "build/first-light"
sys.path.insert(0, str(HERE.parent / "crossfire"))
import score as kit

if len(sys.argv) != 2 or sys.argv[1] not in ("opening", "rip", "boards", "origin"):
    raise SystemExit("music.py boards|origin|opening|rip")
mode = sys.argv[1]
short = mode in ("origin", "rip")
current = mode in ("origin","boards")
shots, length = {}, 0
for line in (HERE/(mode + ".cut")).read_text().splitlines():
    name, offset, frames = line.split()
    shots[name] = length - int(offset) / 24
    length += int(frames) / 24
assert length == (30 if short else 108 if current else 90)
RATE, N = 48000, int(length * 48000)
kit.N = N
rng = kit.rng = np.random.default_rng(17111980 + N)
clock, sine, saw, hz = kit.clock, kit.sine, kit.soft_saw, kit.hz
norm, noise, fade = kit.norm, kit.noise, kit.fade
music, melody, drums, fx = [kit.empty() for _ in range(4)]
T = np.arange(N, dtype=np.float32) / RATE


def put(bus, sec, x, gain, pan=0):
    kit.add(bus, sec * RATE, x, gain, pan)


def at(name, offset, x, gain, pan=0):
    put(fx, shots[name] + offset, x, gain, pan)


def bend(x, points):
    ticks, amps = zip(*points)
    return x * np.interp(T[:len(x)], ticks, amps).astype("f")[:, None]


@lru_cache(maxsize=76)
def strings(notes, life, attack=.5, fall=0.):
    """Pair of four-pole filtered oscillators bowed into each note."""
    t = clock(life)
    pair = []
    for side in (-1, 1):
        layer = np.zeros_like(t)
        for j, note in enumerate(notes):
            phase = hz(note)*(t*(1+.0016*side) + .00035*sine(.309*t+j) + fall*t*t/life)
            layer += (saw(phase) + .36*saw(phase*2.006+side*.007)
                      + .56*sine(phase+.07*sine(phase*2))) * (.82+.18*sine(.133*t+.86*j+side*.12))
        pair.append(kit.colour(layer, 64, 1850) + .021*noise(t, 400, 1700))
    return norm(np.stack(pair, axis=1)*fade(t, attack, min(life*.3, 1.14))[:, None]).astype("f")


@lru_cache(maxsize=108)
def key(note, life=.48, sharp=False):
    """Detuned pulse keys with a short exponential filter sweep."""
    t = clock(life)
    p = hz(note)*(t+.00013*sine(.76*t))
    e = np.exp(-t*5.4/life)
    a = saw(p+.13*e*sine(2*p)) + .62*saw(p*1.006+.21)
    a += .65*sine(p+.21*e*sine(p*3.001))
    a += (.56 if sharp else .11)*saw(p*2+.11*sine(p*4))*e
    a = kit.colour(np.tanh(a), 57, 3400 if sharp else 1500)
    return norm((e+.05)*a*fade(t,.002,.1))


@lru_cache(maxsize=76)
def pulse(note, life=.4, buzz=0):
    t = clock(life)
    p = hz(note)*t + .85*(1-np.exp(-105*t))
    a = sine(p)+.44*sine(2*p)+.13*saw(2.004*p)
    a += (.19+.26*buzz)*saw(2*p+.22*sine(p*6)*np.exp(-t*23))
    a = np.tanh(1.48*a)*np.exp(-1.5*t/life)*fade(t,.003,life*.27)
    return norm(kit.colour(a, 29, 975+510*buzz))


def motive(start, volume, transposition=0, tempo=1, reverse=False):
    # Four notes return on the second receiver. The last pair closes up.
    # The intervals are shared with On the line, shifted to D in 1980.
    cell = (74, 69, 64, 65)
    for i, (off, note) in enumerate(zip((0, .75, 1.5, 1.75), cell[::-1] if reverse else cell)):
        put(melody, start+tempo*off, key(note+transposition, .89, True),
            volume*[1,.78,.8,.62][i], -.22 if i%2 else .26)


def fig(start, bars, power=.22, hard=False):
    """D minor sequence. Step length is 125 ms, 120 beats per minute."""
    for bar in range(bars):
        root = [38,34,31,39][bar % 4]
        if hard:
            root = [38,38,34,39,38,41,34,33][bar % 8]
        for i in range(16):
            t = start + bar*2 + .125*i
            if hard:
                if i not in (0,5,8,14):
                    note = root + (12 if i in [3,7,9,11,15] else 0)
                    put(music,t,pulse(note,.151,1),power*(1 if i%2 else .72))
                if i%4 == 0 or (bar%4==3 and i==14):
                    put(drums,t,kit.synth_kick(True),power*1.89)
                if i in [4,12]:
                    put(drums,t,kit.synth_snare(True),power*1.18)
                if i%2:
                    put(drums,t,kit.synth_hat("open" if i in [3,11] else "closed"),
                        power*.41, .41 if i%4==3 else -.33)
            else:
                if i in [0,6,12]:
                    put(music,t,pulse(root if i!=6 else root+7,.492),power*(.87 if i else 1.17))
                if i in [0,3,6,10,12,15]:
                    pitch = root+[24,31,24,19,24,36][[0,3,6,10,12,15].index(i)]
                    put(melody,t,key(pitch,.371),power*(.53 if i else .85), -.21 if i%3 else .18)


def boom(note=32, life=2.7):
    t = clock(life)
    p = hz(note)*t + 2.28*(1-np.exp(-t*38)) - 1.22*t*t
    v = np.tanh(1.58*sine(p)) * np.exp(-t*1.76)
    v += noise(t,60,220)*np.exp(-4.61*t)*.47
    v += noise(t,320,2540)*np.exp(-14.2*t)*.37
    return norm(v*fade(t,.0012,.32))


def draft(life, bright=1, reverse=False):
    """Rushing air, moving left to right, with a falling resonant edge."""
    t = clock(life)
    u = t/life
    k = np.exp(-((u-.53)*5.01)**2)
    val = noise(t,80,576)*.73+.23*noise(t,555,6430)*bright*k
    val += .73*sine((148-47*u)*t+.11*sine(38*t)) + .29*sine(t*(984-374*u))
    val *= k*fade(t,.027,.041)
    a = norm(np.stack([val*(1.41-u), np.roll(val,13)*(.41+u)], axis=1))
    return a[::-1] if reverse else a


def glass(f=917, life=.68, decay=6):
    t=clock(life)
    p=f*t
    tone=sine(p)+.47*sine(1.013*p)+.37*sine(2.641*p)+.14*sine(p*4.86)
    tone+=.07*noise(t,1205,7844)*np.exp(-101*t)
    return norm(tone*np.exp(-decay*t)*fade(t,.00072,.06))


def phone(start, gain):
    for pos in [0,.43]:
        for i in range(9):
            a = start+pos+i*.0355
            put(fx,a,glass((778,1043)[i%2],.36,14),gain*(1-.13*i/9), .17*(-1)**i)
            put(fx,a,kit.synth_rim(),gain*.41, -.12)


def static(life, low, high):
    t=clock(life)
    env=fade(t,min(.33,life/5),min(.45,life/5))
    return norm(np.stack([noise(t,low,high)*env,noise(t,low,high)*env],axis=1))


def rain(start, life, gain):
    put(fx,start,static(life,488,7531),gain)
    put(fx,start,static(life,77,680),1.16*gain)
    for _ in range(int(life*19)):
        t=clock(.076)
        pitch=rng.uniform(367,3300)
        y=noise(t,1050,6840)*np.exp(-t*166)+sine(pitch*t+9315*t*t)*np.exp(-t*88)
        put(fx,start+rng.uniform(0,life),y*fade(t,.0007,.012),rng.uniform(.032,.19)*gain,rng.uniform(-.86,.86))


def knock(pitch):
    t=clock(.21)
    w=np.exp(-45*t)*noise(t,220,1220)*.66+.54*sine(t*pitch)*np.exp(-24*t)
    w+=.21*noise(t,1800,4970)*np.exp(-168*t)
    return norm(w*fade(t,.0008,.027))


def rumble(life, base=114):
    t=clock(life)
    u=t/life
    env=fade(t,.38,.45)
    e=np.stack([env*(.53+.41*sine(t*.24)),env*(.53+.41*sine(t*.18+.15))],1)
    return norm(e*(static(life,33,base)+.29*static(life,164,740)))


def physics():
    # All of these cues follow negative timecodes, shared by the 30 s insert.
    t=clock(2.73)
    pulse=sine(t*(287+187*t)+.22*sine(t*81))+.84*saw(t*(156+111*t))
    at("beam",.51,norm(pulse*fade(t,2.2,.18)),.069)
    at("beam",1.59,knock(143),.29,-.33)
    at("beam",1.11,draft(1.55),.29)
    at("collision",.38,draft(1.68,1.4,True),.46)
    at("collision",1.32,boom(39,1.8),.82)
    for j in range(39):
        at("collision",1.33+rng.uniform(0,.75),glass(rng.uniform(1840,4635),.42,18),.024,rng.uniform(-.91,.91))
    if not short:
        at("tracking",0,static(5,205,594),.06)
        for i in range(21):
            at("tracking",.12+.046*i,knock(555),.12,-.42)
        at("tracking",1.25,knock(271),.33)
        at("tracking",1.29,glass(597,.37,16),.12)
        for i in range(8):
            at("tracking",1.9+2.51*(1-.61**i),key(69+i,.22),.073,.4)
    at("infall",.24,rumble(4),.45)
    at("sun",.26,rumble(5.28),.52)
    at("sun",1.91,draft(3.32,.46,True),.34)
    at("sun",4.2,boom(33),.68)
    at("sun",4.25,glass(621,1.82,2.8),.123)
    at("jet",.59,kit.synth_sub_drop(39,2.2),.45)
    at("jet",.04,draft(1.43,.74),.33)
    at("jet",.67,rumble(3.12,530),.341)
    at("jet",.78,static(2.87,998,5621),.193)
    for j in range(34):
        t = clock(rng.uniform(.104,.247))
        f = rng.uniform(982,3461)
        zipline = sine(f*t*(1-.396*t/t[-1])+.13*sine(76*t)) + .62*noise(t,841,7321)
        at("jet",.74+.077*j,norm(zipline*fade(t,t[-1]*.51,t[-1]*.43)),rng.uniform(.041,.087),rng.uniform(-.87,.87))
    at("jet",2.93,draft(1.71,.37),.68)
    at("earth",.56,draft(1.22,.36),.36)
    at("earth",1.034,glass(1008,.97,3),.148)
    for i in range(52):
        a=rng.uniform(1.71,3.81)
        at("earth",a,knock(rng.uniform(310,950)),rng.uniform(.078,.169),rng.uniform(-.94,.94))
    at("earth",3.73,boom(37,1.58),.65)
    at("earth",4.15,draft(1.34),.4)
    rain(shots["road"]-.27,10.39,.167)
    at("road",.52,draft(1.09,1.3),.62)
    at("road",1.107,boom(31),.97)
    # Breaking tarmac. Left and right fracture sounds separate as the hole opens.
    for j in range(154):
        u=rng.random()**2
        at("road",1.1+2.51*u,knock(60+521*rng.random()),(.076+.21*rng.random())*(1-.63*u),
           (-1)**j*min(.94,u+.21))
    at("road",1.27,static(2.41,149,1223),.25)
    # Traction motors accelerate. Shift the pass-by down in pitch at the window.
    t=clock(6.51)
    p=np.cumsum(105+28*t-92*kit.s(t,3.75,4.86))/RATE
    tram=saw(p)+.46*saw(2.203*p+.07*sine(p*5.9))+.21*sine(p*5.11)
    tram+=.22*noise(t,379,2855)+.66*noise(t,43,147)
    tram=norm(tram*fade(t,3.28,1.54))
    at("road",3.18,np.stack([tram*.88,np.roll(tram,31)],axis=1),.53)
    for j in range(11):
        x=4.44+j*.41-.009*j*j
        for gap in [0,.084]:
            at("road",x+gap,knock(174-gap*472),.16+.017*j,.52-.1*j)
    for gap in [4.81,5.165]:
        at("road",gap,glass(643,1.39,3.7),.22,.12)
    at("passengers",-.33,draft(.85,.56),.49,-.15)
    # The sea hits hard and then all the high frequencies die under the water.
    at("sea",-.45,draft(1.14),.54)
    at("sea",.01,boom(34),1)
    at("sea",0,static(1.79,180,4220),.64)
    at("sea",.08,rumble(2.99,154),.87)
    at("sea",.25,static(2.23,117,861),.62)
    at("sea",1.14,kit.synth_sub_drop(35,1.65),.41)


def human():
    # No speech samples. The telephone ring and the wood knocks are synthesised.
    rain(.01,3.89,.059)
    for i in range(7):
        put(fx,.25+i*.18,knock(327),.097,-.5)
    for sec in [1.25,2.25,3.25]:
        put(fx,sec,glass(460,.22,34),.051,.4)
    put(fx,27,rumble(2.75),.1)
    phone(29.82,.108)
    phone(31.81,.095)
    rain(29.86,18.29,.1)
    at("eye",.15,knock(382),.23)
    at("eye",.31,static(4.07,461,2581),.069)
    t=clock(.31)
    for i in range(7):
        u=.098*i
        buzz=norm((saw(t*(85+6*i))+noise(t,287,1481)*.24)*fade(t,.012,.054))
        at("bells",u,buzz,.142,.38-.13*i)
        at("bells",u,glass(622+74*i,.83,5),.057,.38-.13*i)
        at("bells",u,knock(123+i*12),.213,.38-.13*i)
    at("bells",.07,rumble(1.29,320),.29)
    for i in range(5):
        at("bells",.42+i*.429,knock(114-i*4),.34,-.31+i*.13)
    at("knot",-.14,draft(1.67,1.8),.27)
    at("knot",.09,static(3.72,170,2510),.154)
    at("knot",2.02,static(.46,410,4231),.223,-.48)
    at("hold",.16,knock(348),.233)
    for j in range(7):
        at("hold",.52+j*.282,knock(182-(j%3)*7),.197+j*.018,.28-.08*j)
    rain(70.83,15.11,.092)
    put(fx,70.935,draft(.93,.62,True),.33)
    phone(75.84,.079)
    put(fx,76.85,knock(277),.19)
    put(fx,78.82,static(2.94,405,1764),.1)
    at("offer",-.15,static(.59,87,719),.351)
    at("offer",.08,knock(160),.41)
    for i,x in enumerate([.07,.146,.23,.251,.369,.672]):
        at("offer",x,glass(1345+i*149,.41,16),.142,.22-.067*i)
    at("logo",-.59,draft(1.11,.75,True),.35)
    at("logo",.08,boom(41,2.2),.71)


def opening():
    put(music,.02,strings((38,50,57,65),8.43,1.46),.31)
    motive(1.01,.124,0,1.05)
    fig(4,4,.264)
    put(music,7.37,strings((39,50,55,63),4.95,.64,-.024),.27)
    put(drums,9.32,kit.synth_kick(False),.39)
    put(music,12,strings((43,51,58,69),5.2,1.7),.203)
    put(melody,14.28,key(74,1.98),.172,-.31)
    fig(17,5,.307)
    for i,notes in enumerate([(38,45,57,65),(34,41,55,62),(31,46,55,62),(39,46,51,67),(38,45,50,63)]):
        put(music,17+2*i,strings(notes,2.54,.45,-.011 if i==4 else 0),.269)
    for i in range(8):
        put(drums,21+i*.5,kit.synth_tom([38,45,50,46,39,43,51,45][i]),.242+.03*i)
    for i,note in enumerate([38,39,46,50,43]):
        put(melody,21.09+i,kit.synth_horror_brass((note,note+7,note+12),10,True,.07),.202)
    put(melody,24.75,kit.synth_cry_lead(62,14,63,.54),.115)
    put(music,25.21,kit.synth_sub_drop(38,1.85),.4)
    put(melody,27.02,glass(440,2.68,1.27),.105)
    put(music,29.6,strings((46,50,58),8.41,1.65),.16)
    motive(32.91,.161,-12,1.43)
    put(music,38,pulse(38,.89),.28)
    put(music,39.58,strings((43,50,58,62),6.03,1.39),.29)
    motive(41.06,.21,0,1.62)
    put(music,45,strings((37,49,62),3.13,1.33),.197)
    fig(48,5,.298)
    for i in range(5):
        put(music,48+2*i,strings([(38,45,53,62),(39,50,55,63),(46,53,62,69),
                                  (31,43,58,65),(39,46,58,63)][i],2.4,.37),.31)
        for j in [0,3,6]:
            put(drums,48+2*i+.25*j,kit.synth_tom((38,41,45)[j//3]),.39)
    for i,notes in enumerate([(38,45,53),(39,46,55),(46,53,62),(43,50,58)]):
        put(melody,48+2*i,kit.synth_horror_brass(notes,16,True,.028),.198)
    put(music,58.06,strings((38,45,63,65),6.79,.39,-.019),.34)
    for i in range(13):
        put(music,58.13+i*.5,pulse(38,.44,1),.39)
        put(drums,58.13+i*.5,kit.synth_kick(False),.31+.016*i)
        put(melody,58.38+i*.5,key(62+[0,0,1,7][i%4],.35,True),.12+i*.007)
    put(melody,65.04,glass(880,1.87,2.76),.103)
    put(music,67,strings((34,46,53),2.71,.022,-.065),.341)
    # The same interval returns in 1991 with a new bass voicing and gated drums.
    fig(71,3,.286,True)
    for i,root in enumerate([38,38,34]):
        put(music,71+2*i,kit.synth_horror_brass((root,root+12,root+19),15,False,.061),.187)
    put(music,71,strings((38,45,62,65),4.47,.63),.253)
    motive(71.13,.204,5,1)
    motive(73.13,.17,-7,1,True)
    put(music,75,strings((34,53,62,69),6.87,.3),.237)
    motive(77.05,.133,0,1,True)
    put(music,79.82,strings((39,50,58),2.17,.82),.17)
    fig(82,2,.306,True)
    for j in range(8):
        put(melody,82.25+j*.5,key([62,69,75,74,67,62,57,58][j],.46,True),.143,.27*(-1)**j)
    for t,note in enumerate([48,46,43,38]):
        put(drums,85.5+t*.125,kit.synth_tom(note),.456)
    put(music,86.04,strings((38,45,50,62,65),3.64,.087,-.012),.53)
    motive(86.21,.218,5,1)
    put(melody,88.18,glass(586,1.59,2.7),.082)


def insert():
    # New downbeats for the compressed cuts. No fragment of Eli's call.
    fig(0,5,.236)
    put(music,0,strings((38,50,57,65),4.35,.5),.352)
    put(music,4.48,strings((39,50,55,63),6.7,.8,-.014),.37)
    motive(4.77,.138,0,1.22)
    for i in range(8):
        put(drums,7+i*.5,kit.synth_tom(36 if i%2 else 40),.27+.032*i)
    fig(11.5,4,.271,True)
    put(music,11.5,strings((38,45,53,62),4.4,.36),.296)
    motive(12,.183,-12)
    put(music,15.41,strings((39,46,55,62),4.8,.64),.248)
    put(music,21.1,strings((38,45,51,65),5.81,.28,-.016),.42)
    for i in range(11):
        put(music,21.13+i*.5,pulse(38,.409,1),.36)
        put(drums,21.13+i*.5,kit.synth_kick(False),.36+.014*i)
        put(melody,21.38+i*.5,key(62+[0,0,1,7][i%4],.36,True),.14)
    put(music,28,strings((34,46,53),1.83,.016,-.092),.43)


def storyboard():
    # Cues follow the current boards, including the gap between what
    # happened near the Sun and what the lab could work out afterwards.
    mark=lambda key: shots[key]
    dark=mark("blackout")
    street=mark("tram")
    lab=mark("refuge")
    confession=mark("broadcast")
    chord=lambda time,notes,life,gain=.27,rise=.34: put(music,time,strings(notes,life,rise),gain)
    chord(0,(38,45,53,76),dark,.24,.18)
    put(fx,0,static(dark,200,1100),.046)
    # Five paired transmissions leave the same rhythm on the glass.
    for instrument,start in (("beam",dark-2.01),("proof",mark("proof")+.13)):
        for i in range(5):
            for pulseNo in range(2):
                put(fx,start+i*.343+pulseNo*.106,glass(1174 if instrument=="beam" else 587,.28,19),
                    .128 if instrument=="beam" else .21,.55*(-1)**pulseNo)
    put(fx,dark-1.72,draft(1.87,.51,True),.33)
    put(fx,dark-.02,static(.36,718,6304),.33)
    put(fx,dark+.04,rumble(1.38),.12)
    if not short:
        phone(mark("extension")-.54,.12)
        phone(mark("extension")+1.43,.114)
        chord(9,(38,50,65),7,.17)
        motive(11.96,.22,tempo=1.16)
        put(fx,12,static(4.49,350,1602),.067)
        rain(16.32,8.29,.154)
        for i in range(6):
            at("bells",i*.23,knock(220+i*50),.24,(-1)**i*.5)
            at("bells",i*.23+.05,glass(742+i*9,.75,4.8),.111,(-1)**i*.5)
        fig(16.5,3,.207)
        chord(18.5,(34,45,57,64),4.1,.24)
        at("hold",.12,glass(741,1.51,2),.136)
        at("hold",.21,rumble(2.4),.38)
    # The daylight in the road is the first impact seen from Earth.
    put(fx,street-.65,draft(1.15),.55)
    rain(street-.22,lab-street+.4,.15)
    at("tram",0,boom(32),.92)
    at("tram",0,static(1.25,141,1420),.23)
    for i in range(82):
        dt=rng.random()**2
        at("tram",1.83*dt,knock(66+466*rng.random()),.19*(1-.65*dt),(-1)**i*(.23+.65*dt))
    t=clock(mark("breach")-street+.12)
    phase=np.cumsum(144+21*t-105*kit.s(t,t[-1]*.46,t[-1]*.69))/RATE
    motor=norm((saw(phase)+.43*saw(2.2*phase)+.53*noise(t,40,160))*fade(t,1.25,.85))
    at("tram",0,np.stack([motor,np.roll(motor,19)],axis=1),.34)
    for i in range(7):
        stamp=.24+i*.393-.011*i**2
        for gap in [0,.093]:
            at("tram",stamp+gap,knock(128),.21,.73-.21*i)
    for delay in (.37,.68):
        at("tram",delay,glass(643,1.4,3.9),.22,.21)
    at("passengers",-.49,draft(.88,.78),.47)
    at("breach",-.13,kit.synth_sub_drop(47,1.71),.46)
    chord(mark("breach"),(32,44,54,68,69),mark("sea")-mark("breach"),.42,.021)
    for i in range(8):
        at("breach",.24*i,knock(118+i*8),.31,.61*(-1)**i)
        at("breach",.24*i+.085,knock(256),.16,.61*(-1)**i)
    at("sea",-.45,draft(1.14),.54)
    at("sea",0,boom(34),.86)
    at("sea",0,static(1.7,180,4220),.52)
    at("sea",.08,rumble(2.49,154),.82)
    at("sea",.28,kit.synth_sub_drop(35,1.65),.35)
    chord(lab,(34,46,53,62),mark("proof")-lab+.24,.27)
    at("refuge",.15,static(1.65,1434,6190),.15,.51)
    for i in range(4):
        at("refuge",.11+.4*i,knock(139),.244,-.44)
    at("shelter",.25,glass(880,.93,2.8),.14)
    if not short:motive(mark("shelter")+.27,.148,-12)
    at("infall",-.33,draft(1.41,.57,True),.46)
    at("infall",0,rumble(4),.44)
    chord(mark("infall"),(38,45,52,65),confession-mark("infall"),.28)
    at("umbra",0,boom(33),.71)
    at("umbra",.52,glass(621,1.63,2.8),.093)
    at("shower",-.69,draft(1.42,.66),.39)
    at("shower",0,rumble(2.37,530),.29)
    for i in range(18):
        at("shower",.107*i,key(86-i%7,.22),.057,rng.uniform(-.84,.84))
    at("broadcast",-.14,static(.45,1234,7603),.33)
    at("broadcast",.07,static(2.7 if short else 3.78,217,1160),.082)
    if short:
        motive(confession+.14,.19,-12)
        at("slate",0,boom(38,1),.59)
        return
    at("chapel",0,glass(328,3.78,.82),.239,-.26)
    at("chapel",1.2,glass(489,2.45,1.63),.19,.21)
    chord(59,(31,43,58,62,65),4.71,.251)
    # A key turns. The bar takes the place of percussion.
    at("seized",.14,glass(1301,.27,24),.14,-.4)
    at("seized",.32,knock(114),.44)
    at("seized",.42,knock(81),.28)
    fig(63,4,.187,True)
    for i in range(8):
        at("foundry",i*.5,knock(151),.254)
        at("foundry",i*.5+.36,static(.16,233,1360),.21,.7*(-1)**i)
    at("trial",-.3,rumble(2.26),.54)
    at("trial",.72,draft(1.37,.74,True),.39)
    at("trial",1.9,boom(41,.62),.75)
    at("trial",1.93,static(.21,144,3150),.57)
    # The quiet lasts for the actual duration of the null.
    at("null",.19,static(7.8,254,1161),.023)
    for i in range(8):
        at("null",i+.43,glass(558,.33,15),.067,.14)
    at("cassette",0,boom(32,2.21),.49)
    at("cassette",.48,knock(320),.26,-.38)
    at("cassette",.61,knock(210),.18,-.54)
    chord(83,(38,45,53,60,62),4.28,.34)
    fig(83,2,.198)
    rain(83,4.46,.13)
    phone(86.84,.13)
    at("mara",0,static(4.82,180,1163),.06)
    motive(88.14,.207,reverse=True)
    chord(90,(34,41,53,57,64),6.87,.23)
    motive(93.06,.218)
    at("offer",.21,knock(192),.28,-.19)
    fig(97,5,.246,True)
    rain(97,9.85,.118)
    at("streak",.17,draft(3.53),.56)
    at("impact",-.09,boom(36),.72)
    at("impact",.08,static(1.58,216,2433),.31)
    for i in range(7):
        at("impact",.27*i+.52,knock(122),.23,.4*(-1)**i)
    at("four",-.52,draft(1.28),.41)
    at("four",.11,knock(100),.36)
    motive(103.07,.203,12)
    at("slate",-.02,boom(38,1),.53)


if current:
    storyboard()
else:
    if short:
        insert()
    else:
        opening()
        human()
    physics()
for lag, gain in [(.375,.29),(.75,.146),(1.125,.081)]:
    delay = int(RATE*lag)
    music[delay:] += melody[:-delay,::-1]*gain
music += melody
music += .27*kit.plate(music,1.72,4200)
fx += .174*kit.plate(fx,1.09,3200)
if not short and not current:
    music = bend(music, [(0,1),(26.79,1),(27,.31),(29,.85),(38,1),(45,.86),(48,1),
                         (64.67,1),(65,.19),(66.9,.36),(67,.96),(69.84,0),
                         (70.85,0),(71,1),(75.74,.89),(76.5,.79),(81.74,.88),(82,1),(90,1)])
    fx = bend(fx,[(0,1),(64.94,1),(65.4,.18),(66.78,.11),(67,1),(69.6,.68),(70,0),(70.73,0),(71,1)])
    drums = bend(drums,[(0,1),(75.73,1),(76.5,.08),(81.59,0),(82,1)])
music += drums
# Linked slow riding into a mild saturator. Stage the master for a measured
# gain pass with the EBU R128 meter in finish.sh.
x = (music+fx)*fade(T,.04,.335 if short else .68)[:, None]
rms = np.sqrt(np.mean(x.reshape(-1,24000,2)**2,axis=(1,2)))
curve = np.minimum(2.05,.163 / np.maximum(.005,rms))
curve = np.convolve(np.pad(curve,(2,2),mode="edge"),np.array([.07,.22,.42,.22,.07]),mode="valid")
y = np.interp(np.arange(N)/24000,np.arange(len(curve))+.5,curve)
mix = np.tanh(x*y[:,None]*1.16)*.846
kit.save(WORK/(mode+"-premix.wav"),mix)
print(mode, len(mix), "stereo frames", "peak", round(float(np.max(abs(mix))),3))
