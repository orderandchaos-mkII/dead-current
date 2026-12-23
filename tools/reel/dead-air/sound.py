"""Compose and dub Dead air. Timings are seconds unless explicitly marked."""
from __future__ import annotations

import sys
import wave
import numpy as np
from edit import FPS, FRAMES, ROOT, WORK, shots, social, commercial

sys.path.insert(0, str(ROOT / "tools/reel/crossfire"))
import score as synth

HZ = 48000
N = synth.N = HZ * FRAMES // FPS
synth.rng = np.random.default_rng(2101986)
H = HZ // 60
clock, sine, fade = synth.clock, synth.sine, synth.fade
norm, noise = synth.norm, synth.noise
T = np.arange(N, dtype=np.float32) / HZ
media = ROOT / 'docs/media/audio'


def put(bus, at, sound, gain=1, pan=0):
    synth.add(bus, at * HZ, sound, gain, pan)


def envelope(x, corners):
    t, v = zip(*corners)
    x *= np.interp(T[:len(x)], t, v).astype(np.float32)[:, None]


def whistle(notes, duration, sweep=0):
    """Bowed glass with the slow speed drift of the exchange tape."""
    t = clock(duration)
    y = []
    for sign in [-1, 1]:
        a = 0
        for i, note in enumerate(notes):
            f = synth.hz(note)
            p = f * (t * (1 + .0013*sign) + .0012*sine(.7*t+i) + sweep*t*t/duration)
            a += sine(p + .17*sine(2*p + sign*.14)) * (.64 + .27*sine(t*.4 + i*.2))
            a += .29*sine(p*1.995 + .02*sine(t*4))
        y.append(a + noise(t, 260, 1650)*.09)
    return norm(np.stack(y, axis=1)*fade(t, duration*.32, duration*.37)[:, None])


def sweep(length, pan):
    t = clock(length)
    p = t/length
    q = np.exp(-((p-.53)*4.4)**2)
    x = .48*noise(t, 94, 540) + .24*noise(t, 580, 5200)*q
    x += .14*sine(t*(192 - 78*p) + .083*sine(57*t))
    x *= q*fade(t, .05, .1)
    return norm(np.stack([x*(1 + (p-.5)*pan), np.roll(x, 61)*(1 - (p-.5)*pan)], axis=1))


def score():
    """'On the line' / 120 bpm. A four-note call over a broken octave figure."""
    drums, bottom, keys, arps, echo = (synth.empty() for _ in range(5))
    duck = np.ones(N, np.float32)

    def kick(at, level=1):
        put(drums, at, synth.synth_kick(level>.8), .55*level)
        j = round(at*HZ)
        t = clock(.244)
        duck[j:j+len(t)] *= 1 - .71*np.exp(-14*t)*synth.s(t, 0, .003)

    def snare(at, level):
        put(drums, at, synth.synth_snare(level>.76), level*.295)
        put(drums, at+.009, synth.synth_clap(), level*.151, .19)

    def phrase(at, root, pattern, energy, level=1):
        # A pair of hexadecimal digits per note. Position in sixteenths, then length.
        for attack, length in zip(pattern[::2], pattern[1::2]):
            i, dur = int(attack, 16), int(length, 16)
            note = root + (12 if i in (3,7,10,15) else 0)
            sub, growl = synth.synth_motor(note, dur*1.25-.23, i%4 in (0,3), energy)
            put(bottom, at+i/8, sub, level*.221)
            put(bottom, at+i/8, growl, level*(.128+energy*.018))

    def beat(at, energy=1, length=16):
        k = [[0, 6, 11], [0, 4, 8, 12], [0, 3, 6, 8, 12, 14], [0, 4, 8, 11, 12]][energy]
        for i in range(length):
            a = at+i/8
            if i in k:
                kick(a, .89 if i%4==0 else .64)
            if i in ([8] if energy==0 else [4, 12]):
                snare(a,.9 if energy else .67)
            if i%2==0 or energy>1:
                name = "open" if i%4==2 and energy else "closed"
                put(drums, a+.002*(i%2), synth.synth_hat(name),
                    (.067 if i%4==2 else .038 if i%2==0 else .024), .31 if i%4==2 else -.32)
            if i in (3,11,15):
                put(drums,a,synth.synth_rim(), .046 if energy else .084,-.22)

    def chord(at, notes, dur, gain, soft=False):
        put(keys, at, synth.synth_horror_brass(notes,dur*10,soft),gain)

    def call(at, notes, level, unravel=0):
        for i, n in enumerate(notes):
            put(arps, at+i*.375, synth.synth_pendulum(n+unravel*i, .76), level*(1-.063*i), (-1)**i*.39)

    def answer(at, notes, level=.158):
        prev = None
        for step, note, length in notes:
            put(keys, at+step*.125, synth.synth_cry_lead(note, length*1.25, prev), level)
            prev = note

    # A bell answers the receiver. The tape stops at the cut to the rifle.
    theme = (79, 74, 69, 70)
    put(keys,0,whistle([55,62,68],4.81,.011),.078)
    put(bottom,.05,synth.synth_sub_drop(34,2.07),.223)
    call(.375,theme,.163)
    put(keys,1.79,synth.synth_horn(43,.74)[::-1],.204)
    put(bottom,2.47,synth.synth_sub_drop(34,1.94),.226)
    kick(2.5,.57)
    call(2.625,(67,62,57,58),.167)
    put(keys,3.48,synth.synth_riser(1.49),.19)
    put(echo,4.48,synth.synth_piston(42),.158)
    # The call in G minor. Three descending steps followed by a semitone up.
    put(keys,5,synth.synth_horn(43,2.47),.158)
    put(bottom,5,synth.synth_sub_drop(31),.18)
    put(keys,5,whistle([58,62,69],4),.079)
    for j,(root,notes) in enumerate([(31,theme),(27,(79,75,70,72))]):
        a = 5+j*2
        phrase(a,root,"043182c2" if j else "0484",0,.7)
        kick(a,.83)
        kick(a+.75,.47)
        put(drums,a+1,synth.synth_piston(55),.136)
        chord(a,(root+12, root+19, 58, 62),1.77,.11,True)
        call(a,notes,.132)
    # Assembly, establishing shot, running approach. Double the bass rhythm.
    for i,root in enumerate((31,34,27,29)):
        a = 9+2*i
        beat(a,0 if not i else 1)
        phrase(a, root, "0331426282a1b1c3" if i!=3 else "023142618191a2c2e2",1)
        chord(a, (root+12,root+19,root+24,62 if i<3 else 60),1.23,.156)
        call(a,[theme,(77,74,70,69),(75,70,67,65),(72,69,65,63)][i],.132)
        if i in (0,2):
            put(drums,a,synth.synth_hat('crash'),.137)
    answer(12.98,[(0,67,5),(6,70,2),(9,69,5),(16,65,4),(22,62,6)],.122)
    put(keys,15.55,synth.synth_riser(1.93),.156)
    for i,n in enumerate([55,50,46,43]):
        put(drums,17+i/8,synth.synth_tom(n),.21,.5-i*.32)
    kick(17.5)
    put(bottom,17.50,synth.synth_sub_drop(31,1.4),.235)
    put(keys,17.52,synth.synth_horn(43,1.51),.146)
    put(keys,18.07,whistle([58,64,69],3.9,-.004),.071)
    # Heartbeat under the tape transfer. Accelerate into the mill.
    for off in [18.61,19.64,20.57,21.34]:
        kick(off,.48)
        kick(off+.17,.31)
    call(19.125,(67,62,57,58),.134)
    put(keys,20.63,synth.synth_riser(1.36),.18)

    # Mill, Hart and the swarm. Fracture the call, then leave the Bell exposed.
    for a,root,count,energy in [(22,31,16,3),(24,27,12,1),(25.5,28,16,0),(27.5,31,16,2)]:
        beat(a,energy,count)
        phrase(a,root,"01314151628291b1c2e1f1" if count==16 else "0231426282a1b1",energy)
        chord(a,(root+12,root+19,root+24),1.09,.171)
        put(drums,a,synth.synth_hat('crash'),.128)
    answer(22,[(0,67,4),(6,74,2),(9,70,3),(14,69,1),(16,67,5),(22,63,4)],.141)
    put(keys,25.5,synth.synth_horn(40,2.35),.182)
    put(keys,26.54,synth.synth_riser(.95),.144)
    call(25.5,(80,74,69,70),.138)
    answer(27.5,[(0,67,5),(6,74,1),(8,75,3),(12,74,3)],.161)
    put(bottom,29.47,synth.synth_sub_drop(33),.185)
    put(keys,29.5,whistle([70,73,74],1.78,-.04),.093)
    put(arps,30.36,synth.synth_pendulum(74,1.4),.177)
    put(keys,30.44,synth.synth_riser(.82),.19)

    # Run for the gate. Build to the shriek, drop to the timed field, then accelerate.
    for a,root,count in [(31.25,31,10),(32.5,34,16),(34.5,26,12)]:
        beat(a,2,count)
        phrase(a,root,("0231416282" if count==10 else "0231416282a1b1" if count==12 else "0231416282a1b1c1e2"),2)
        chord(a,(root+12,root+19,root+24),.82,.17)
    answer(31.25,[(0,67,3),(4,69,2),(7,70,2),(10,74,6),(18,77,3),(22,74,3)],.159)
    put(keys,34.25,synth.synth_riser(1.71),.199)
    put(bottom,36,synth.synth_sub_drop(31,1.6),.156)
    put(keys,36,synth.synth_horn(43,1.92),.19)
    for j in range(4):
        a = 36+j
        root = [31,27,26,26][j]
        kick(a)
        if j:
            kick(a+.5,.83)
        phrase(a,root,["0462","024262","0221415262","01213141516171"][j],j)
        put(drums,a,synth.synth_piston(55),.128)
        if j>0:
            snare(a+.5,.68)
        if j>1:
            for k in range(8):
                put(drums,a+k*.125,synth.synth_hat('closed'),.047 if k%2==0 else .026,.3-k*.08)
        chord(a, (root+12,root+19, 62, 67 if j<3 else 66),.64,.113)
    call(36,theme,.174)
    call(37.5,(79,74,69,70),.157)
    put(keys,37.63,synth.synth_riser(2.97),.219)
    put(keys,39,whistle([74,81,86],1.67,.032),.118)
    for j in range(7):
        put(drums,39.98+j/12,synth.synth_tom(41+j*2),.135+j*.009,.4-j*.13)
    # Echo the opening four notes over the eclipse.
    kick(41)
    put(bottom,41,synth.synth_sub_drop(31,2.14),.251)
    put(keys,41,synth.synth_horn(43,2.19),.18)
    chord(41,(43,50,58,62,69),1.38,.176)
    put(drums,41,synth.synth_hat('crash'),.129)
    call(41,theme,.16)
    put(keys,41,whistle([55,62,69,70],4.94,-.005),.071)
    call(42.875,(67,62,57,58),.126)
    put(arps,44.65,synth.synth_pendulum(67,1.43),.128)
    arp = synth.dark_delay(arps,.375,[.31,.205,.108,.063])
    wet = synth.plate(arps+keys*.37+echo+drums*.085,1.88,3850)
    sound = (bottom+keys*.92)*duck[:,None]+drums+arp+echo+.127*wet
    envelope(sound, [(0,.93),(.5,1),(4.2,.97),(4.75,1),(9,1),(17.45,.92),(18.63,.86),
                     (20,.94),(21.35,.88),(21.98,.96),(29.47,.86),(29.6,.71),(31.19,.85),
                     (36,.96),(36.91,.84),(38.85,.80),(39,.67),(39.48,.72),(40.46,.96),
                     (40.69,0),(40.99,0),(41,1),(42,1),(42.67,.92),
                     (44.94,.81),(45.52,.51),(45.65,0)])
    return sound


def raw(path):
    return np.fromfile(path, '<f4')


def stretch(x):
    # Half speed, with a sample between each original pair.
    out = np.repeat(x, 2, axis=0)
    out[1:-1:2] = .5*(x[1:] + x[:-1])
    return out


def foley(takes, picture=shots):
    """Follow sync through changes of lens. Include tails on the audio edits."""
    sound = synth.empty()
    gains = {'phone': .77, 'front': 1.75, 'desk': 3.25, 'run': 1.24, 'in': .89,
             'face': .68, 'bore': .435, 'job':1.11, 'kit':1.9, 'choir': .85,
             'circle':3.10, 'pier':1.42, 'crane': 1.9, 'pov': .54, 'lumen': .64}
    for s in picture:
        if s.roll in ('black', 'bench'):
            continue
        src = raw(takes / s.roll / "audio.f32").reshape(-1, 2)
        first = s.sound * H
        tail = 4 if s.roll == "job" and s.lens == "through" else 2
        start, length = max(0, first-H), s.length*s.stride*H
        assert len(src) >= first+length, s
        y = src[start:first+length+tail*H].copy()
        if s.stride == 1:
            y = stretch(y)
        t = clock(len(y)/HZ)
        y *= fade(t,.015,.033)[:,None]
        level = gains.get(s.lens, gains.get(s.roll, 1.0))
        if s.at == 126:
            level = .39
        if s.roll=="lumen" and s.lens=="pov":
            level = 1.43
        if s.roll=="job" and s.lens=="hud":
            level = 2.76
        if s.lens == "through":
            level = 2.34
        put(sound, s.at/FPS-(first-start)*2/(HZ*s.stride), y, level)
    return sound


def effects(takes):
    def cue(name):
        with wave.open(str(media/(name+".wav"))) as f:
            assert (f.getframerate(), f.getnchannels(), f.getsampwidth()) == (HZ,1,2)
            return np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(np.float32)/32768

    ring, up, down, jump, clink = [raw(takes / (name + ".f32"))
                                   for name in ('ring','up','down','jump','clink')]
    x = synth.empty()
    static = norm(noise(clock(.3),400,3620))*.38
    put(x,0,ring[:round(.44*HZ)]*fade(clock(.44),.002,.082),.678,.11)
    put(x,.33,up,.61,-.19)
    put(x,1.07,stretch(up),.35,-.2)
    # Splice flutter and a motor that rises in pitch as the reel runs out.
    t = clock(1.37)
    spin = .48*noise(t,310,3390)+.11*sine(t*(125+33*t)+.08*sine(17*t))
    spin *= (.5 + .47*sine(t*(10+5*t))) * fade(t,.083,.043)
    put(x,1.09,norm(spin),.087,-.11)
    put(x,2.36,clink,.42,.27)
    put(x,4.38,cue('choir-warning'),.53,-.12)
    put(x,4.78,static[:round(.26*HZ)]*fade(clock(.26),.008,.019),.57)
    put(x,5.02,down,.44,.3)
    for at,level,pan in [(4.99,.26,1.6),(6.84,.14,.9),(9,.32,-1.3),(11,.187,1.8),
                         (13,.27,-1.87),(14.98,.244,.91),(17.46,.172,-.9),(18.49,.18,1.71),
                         (21,.122,-1),(22.16,.19,1.6),(25.43,.24,-1.1),(27.11,.32,1.5),
                         (29.49,.217,.99),(32.53,.241,-1.2),(35.93,.31,.8),(39.04,.18,-1.3),
                         (40.50,.369,1.22),(41,.26,-1.1)]:
        put(x,at-.16,sweep(.32,pan),level)
    # Clean mechanical transients, placed on separate module trajectories.
    for a,pit,pan in [(11.1,64,-.17),(11.28,72,.31),(11.51,60,.16),
                      (12.49,61,-.26),(12.65,64,.31),(12.74,48,0)]:
        put(x,a,synth.synth_piston(pit),.167,pan)
        put(x,a+.011,up,.326,pan)
    put(x,12.79,down,.418)
    put(x,17.63,stretch(up),.35)
    put(x,18.41,up,.49,-.24)
    put(x,18.95,up,.418,.21)
    put(x,20.10,down,.48,-.18)
    put(x,21.4,clink,.45)
    put(x,25.52,cue('hart-presence'),.531)
    put(x,26.64,cue('hart-warning'),.857,-.14)
    put(x,27.19,synth.synth_sub_drop(34,.68),.196)
    put(x,27.5,cue('rasp-warning'),.268,-.25)
    put(x,29.53,cue('moth-warning'),.68,-.21)
    put(x,30.34,cue('bell-warning'),.812,.13)
    put(x,32.32,cue('kiln-warning'),.635,.18)
    put(x,34.29,cue('choir-presence'),.848)
    put(x,35.13,cue('choir-warning'),.76)
    for j in range(3):
        put(x,36.07+j,synth.synth_rim(),.138)
    # Charge completion, jump and portal arrival.
    put(x,39.04,synth.synth_pendulum(86,.94),.115)
    put(x,39.05,synth.synth_horn(43,1.61)[::-1],.19)
    # The camera stops on the last playable tick. Take the full arrival tail
    # from the same mixer bank and let the title pick it up across the mute.
    put(x,40.45,jump,.75)
    put(x,40.54,static[:round(.15*HZ)]*fade(clock(.15),.014,.031),.37)
    put(x,41,stretch(down),.48,.11)
    put(x,41,jump,.43)
    put(x,45.53,down,.56)
    return x


def meter(name, mix):
    # Each cut animates the title strip to its own final instrumental mix.
    bars = mix.mean(axis=1).reshape(-1,40,HZ//FPS//40)
    rms = np.sqrt(np.mean(bars**2,axis=2))
    np.savetxt(WORK/(name+"-meter.txt"),np.minimum(.36,1.28*rms),fmt="%.4f")


def master(x, *, with_curve=False):
    # Linked-channel, 4 ms look-ahead. Keep the hit, recover between beats.
    unit = 96
    peaks = np.max(abs(x).reshape(-1,unit,2), axis=(1,2))
    g = np.minimum(1,.818/np.maximum(1.e-6,peaks))
    for i in range(1,len(g)):
        g[i] = min(g[i], .967*g[i-1]+.033)
    for i in range(len(g)-2,-1,-1):
        g[i] = min(g[i], .71*g[i+1]+.29)
    g = np.minimum(np.roll(g,-1),np.minimum(g,np.roll(g,1)))
    v = np.interp(np.arange(len(x)), unit*(.5+np.arange(len(g))), g)
    y = x*v[:,None]
    print("Peak %.2f dB. RMS %.2f dB. Max reduction %.2f dB."%(
        20*np.log10(np.max(abs(y))), 10*np.log10(np.mean(y*y)), -20*np.log10(g.min())))
    return (y,v[:,None]) if with_curve else y


def export_stems(music, curve):
    """Two stereo tracks that add back to the exact dithered master at unity."""
    root = ROOT/"captures/local/dead-air"
    root.mkdir(parents=True, exist_ok=True)
    with wave.open(str(WORK/"mix.wav"),"rb") as f:
        mixed = np.frombuffer(f.readframes(N),'<i2').reshape(N,2)
    score_pcm = np.rint(music*curve*32767).astype('int32')
    for name, samples in [('On-the-Line',score_pcm),('Game-and-Effects',mixed-score_pcm)]:
        assert samples.min()>=-32768 and samples.max()<=32767
        with wave.open(str(root/(name+".wav")),"wb") as out:
            out.setparams((2,2,HZ,N,'NONE',''))
            out.writeframes(samples.astype('<i2').tobytes())


def short_mix(music, fx, takes, spot):
    """A three-second instrumental opening timed to the workbench and muzzle flash."""
    length = (30 if spot else 15)*HZ
    cue = np.zeros((length,2), np.float32)

    def dub(x, at, source, duration, gain, attack=.006, release=.026):
        start, count = round(source*HZ),round(duration*HZ)
        part = x[start:start+count]
        put(cue,at,part*fade(clock(duration),attack,release)[:,None],gain)

    dub(music,0,41,2.83,.94,.001,.24)
    put(cue,.11,whistle([55,62,69],2.77,.011),.084)
    put(cue,1.185,synth.synth_kick(False),.31)
    dub(fx,1.19,11.68,1.26,1.23)
    put(cue,1.27,synth.synth_piston(69),.214,.17)
    put(cue,1.564,synth.synth_piston(61),.19,-.29)
    put(cue,2.285,synth.synth_piston(42),.26)
    put(cue,1.84,synth.synth_riser(1.01),.156)
    put(cue,2.85,synth.synth_sub_drop(31,1.46),.212)
    field = foley(takes, commercial if spot else social)
    envelope(field,[(0,.47),(1,.41),(2.49,.51),(2.68,1.38),(2.99,1.4),(3.25,1)])
    if spot:
        dub(music,2.994,21.994,2.506,1)
        dub(music,5.494,12.994,5.506,1)
        dub(fx,5.364,12.864,5.636,.92)
        dub(music,10.99,4.99,2.51,.97)
        dub(fx,11,18.5,2.41,1)
        dub(music,13.494,25.494,7.006,1)
        dub(fx,13.36,25.36,7.12,1)
        dub(music,20.494,34.494,9.506,1,.006,.36)
        dub(fx,20.494,34.494,7.72,1)
        put(cue,1.07,sweep(.27,-1.4),.128)
        put(cue,2.37,sweep(.27,1.32),.19)
        put(cue,12.65,synth.synth_riser(.832),.162)
        put(cue,29.55,raw(takes/"down.f32"),.51)
        envelope(field,[(0,1),(26.63,1),(26.72,0),(27,0),(27.01,1)])
        cue += field[:length]
        cue += .048*synth.plate(field,.86,3400)[:length]
        envelope(cue,[(0,0),(.004,1),(26.63,1),(26.72,0),(26.987,0),(27,1),(29.78,1),(29.994,0)])
        y = master(cue)
        meter("spot",y)
        synth.save(WORK/"spot.wav",y)
        return
    dub(music,2.994,12.994,3.006,1)
    dub(music,5.994,21.994,3.23,.94)
    dub(music,9.17,35.17,.83,.92)
    dub(music,9.994,38.744,1.915,1)
    dub(music,11.995,40.995,3.005,1,.004,.33)
    dub(fx,7.05,27.5,.68,.84)
    dub(fx,8.13,26.57,.86,.95)
    dub(fx,9.14,35.04,.86,.96)
    dub(fx,10.01,38.51,1.83,.92)
    dub(fx,11.88,40.88,.55,1)
    for j,a in enumerate([1.2,2.5,4.2,5.7,6.9,8.133,8.8,9.2,9.97,11.033]):
        put(cue,a-.11,sweep(.22,(-1)**j*1.2),.11 if j<2 else .228, (-1)**j*.18)
    envelope(field,[(9.93,1),(10.83,.97),(11.71,1.1),(11.89,0),(12.32,.69)])
    cue += field[:length]
    cue += .036*synth.plate(field,.72,3650)[:length]
    put(cue,14.49,raw(takes/"down.f32"),.5)
    envelope(cue,[(0,0),(.004,1),(11.87,1),(11.93,0),(11.995,0),(12,1),(14.59,1),(14.974,0)])
    y = master(cue)
    meter("portrait",y)
    synth.save(WORK/"portrait.wav",y)


def mix(draft=False, portrait=False, spot=False):
    takes = WORK/("scout" if draft else "rush")
    music = score()
    fx = effects(takes)
    if portrait or spot:
        return short_mix(music,fx,takes,spot)
    field = foley(takes)
    print("Bus RMS in dB, by second. Score / production / effects")
    for a in range(FRAMES//FPS):
        print("%02d"%a, *(round(10*np.log10(1.e-8+np.mean(y[HZ*a:HZ*(a+1)]**2))) for y in [music,field,fx]))
    location = field+fx
    location += .056*synth.plate(location,.75,3850)
    envelope(location, [(0,1),(40.63,1),(40.72,0),(40.96,0),(41,1),(45.76,1),(45.9,0)])
    for track in (music,location):
        envelope(track, [(0,0),(.004,1),(45.83,1),(45.99,0)])
    y, curve = master(music+location,with_curve=True)
    meter("film",y)
    synth.save(WORK/"mix.wav",y)
    if "--stems" in sys.argv:
        export_stems(music,curve)


if __name__ == "__main__":
    mix("--draft" in sys.argv, "--portrait" in sys.argv, "--spot" in sys.argv)
