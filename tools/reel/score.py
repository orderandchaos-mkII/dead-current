"""Dead Current | The Last Broadcast
Offline score and stereo mix. Run in the project root with numpy.
Frame numbers cue the same 24 fps edit as camera.hpp. One beat = 15 frames.
"""
from pathlib import Path
import wave
import numpy as np

BUILD = Path('captures/local/showreel')
HZ, SPF = 48000, 2000
N = 720 * SPF
rng = np.random.default_rng(931707)
tau = np.pi * 2
s, ex = np.sin, np.exp


def bus():
    return np.zeros((N, 2))


def seconds(length):
    return np.arange(round(length * HZ)) / HZ


def freq(note):
    return 440 * 2 ** ((note - 69) / 12)


def curve(t, points):
    a, b = zip(*points)
    return np.interp(t, a, b)


def edge(x):
    u = np.clip(x, 0, 1)
    return u * u * (3 - 2 * u)


def env(t, a, r):
    return edge(t / a) * edge((t[-1] - t) / r)


def noise(t, lo=85, hi=1300, power=2):
    z = rng.standard_normal(len(t))
    h = np.fft.rfftfreq(len(t), 1 / HZ)
    h = (h / (h + lo)) ** 2 / (1 + (h / hi) ** power)
    x = np.fft.irfft(np.fft.rfft(z) * h, n=len(t))
    return x / np.std(x)


def tape(t, phase):
    return (.00068 * s(4.73 * t + phase) + .000049 * s(23.5 * t + 2.4 * phase)
            + .000012 * s(68.4 * t + phase) + .00083 * s(1.85 * t + phase))


def put(dst, frame, x, pan=0., wet=0.):
    index = int(round(frame * SPF))
    n = min(N - index, len(x))
    if n <= 0:
        return
    v = x[:n]
    if v.ndim == 1:
        v = v[:, None]
    p = pan[:n, None] if isinstance(pan, np.ndarray) else pan
    v = v * np.sqrt(1 + p * np.array([-1, 1]))
    dst[index:index + n] += v
    if wet:
        sends[index:index + n] += v * wet


def room(source, rt):
    """Decorrelated room, early wall returns, shorter high-frequency tail."""
    size = 1 << (len(source) + int(HZ * rt)).bit_length()
    wet = np.zeros_like(source)
    t = seconds(rt)
    for ch in range(2):
        ir = np.zeros_like(t)
        for lo, hi, decay, amp in [(87, 1420, 6.7, .83), (1300, 5300, 13, .34),
                                   (3900, 8100, 22, .21)]:
            z = noise(t, lo, hi, power=4) * ex(-decay * t / rt) * edge((t - .042) * 18)
            ir += z * (amp / np.linalg.norm(z))
        for ms, energy in [(37, .35), (63, -.29), (93, .20), (134, .18), (189, -.13), (222, .10)]:
            ir[int(HZ * (.001 * ms + rng.uniform(-.005, .006)))] += energy
        x = source[:, ch] * .77 + source[:, 1-ch] * .23
        h = np.fft.rfftfreq(size, 1/HZ)
        cut = (h / (h + 220)) ** 1.65
        wet[:, ch] = np.fft.irfft(np.fft.rfft(x, size) * np.fft.rfft(ir, size) * cut, size)[:N]
    return wet


def string(frame, end, notes, gain, rise=.7, fade=1.1, tension=0., pan=0.):
    """Two staggered desks of strings bowed across an old tape loop."""
    t = seconds((end - frame) / 24)
    c = t / t[-1]
    for i, note in enumerate(notes):
        pos = .69 * (2 * (i+.5) / len(notes) - 1)
        for side in (-1, 1):
            detune = side * .0029 + rng.uniform(-.002, .002)
            k = rng.uniform(0, tau)
            clock = t + tape(t, k) + tension * c**3 * .009
            phase = tau * freq(note) * (1+detune) * clock + k
            expression = .73 + .14 * s(2*t+k) + .13 * s(4.5*t+k*3)
            x = np.zeros_like(t)
            for h in range(1, 11):
                a = h ** -1.37 * (1. if h % 2 else .73)
                if h >= 4:
                    a *= (.47 + tension * c + .31 * s(t * 5.8 + k)) * expression
                x += a * s(h * phase + .4 * s(1.53 * t + h * k))
            x += noise(t, 500, 2300) * .022
            x *= gain * expression * env(t, rise*(1+side*.13), fade) / np.sqrt(2*len(notes))
            put(pads, frame, x, np.clip(pos*.7 + .49*side + pan, -.94,.94), .41)


def tine(frame, note, gain, pan=0., decay=1., shimmer=True):
    """Worn electric piano, a glass tine and an off-centre tape echo."""
    t = seconds(3.8 * decay)
    x = np.zeros_like(t)
    for harmonic, amp, rate, wobble in [(1., .74, 1.69, .0004), (1.003, .38, 2.1, .0009),
                                         (2.002, .29, 3.0, .001), (3.011, .18, 4.9, .0001),
                                         (4.164, .17, 10.4, .001), (6.36, .078, 12., .0008)]:
        p = tau*freq(note)*harmonic*(t + tape(t, 0.) + wobble * s(t*3.41))
        x += amp * s(p + .3 * s(2.02*p) * ex(-t*14)) * ex(-rate*t/decay)
    x += noise(t, 330, 2200) * .19 * ex(-t*89)
    x *= gain * env(t, .004, .2) * (.84 + .16 * s(18.4*t + .6))
    put(keys, frame, x, pan, .74)
    if shimmer:
        put(keys, frame + 11.25, x*.27, -.66, .5)
        put(keys, frame + 22.5, x*.14, .69, .5)
        put(keys, frame + 33.75, x*.055, -.33)


def bass(frame, note, length, gain, grit=.2, slide=0):
    t = seconds(length)
    f = freq(note)
    p = tau*f*(t + .0045*(1-ex(-23*t)) + slide*t*t / length*.5)
    v = ex(-t/length * 2.1)
    x = .95*s(p) + .48*s(p*2) + .23*s(p*3+.03) + .13*s(p*4.01) + .065*s(p*5)
    y = s(2.014*p+.16*s(3*p))+.56*s(p*3.985) + .19*s(6*p)
    x += grit*y*v
    x = np.tanh(1.37*x) * .82 + .24*s(p)
    x *= gain * v * env(t,.008,length*.26)
    put(low, frame, x, 0, .045)


def drum(frame, gain, pitch, life=.89, strike=.38):
    t = seconds(life)
    a = tau*(pitch*t + 3.35*(1-ex(-t*21)) + 1.29*(1-ex(-t*119)))
    x = s(a)+.35*s(1.536*a+.2)+.21*s(2.15*a)
    x += strike*(noise(t,95,1200) * .38 * ex(-t*59) + .27*s(3.21*a)*ex(-t*35))
    x = np.tanh(1.66*x) * ex(-4.6*t/life) * gain * env(t,.0023,.06)
    put(kit, frame, x, 0, .19)


def metal(frame, note, gain, pan, length=.62, gate=1.):
    t = seconds(length)
    a = tau*freq(note)*(t + .0015 * (1 - ex(-29*t)))
    x = .62*s(a) + .41*s(a*1.587) + .22*s(a*2.89) + .16*s(a*4.21)
    x += (.24 + .4*ex(-50*t)) * noise(t, 380, 4300)
    x *= gain * env(t,.0024,length*.15) * ex(-t*3.6/(length*gate))
    put(kit,frame,x,pan,.43)


def horn(frame, note, gain, length=2.6, fall=.086):
    """Ripped low brass. Bend down a partial at the end of the breath."""
    t = seconds(length)
    u = t / length
    for side in (1,-1):
        p = tau*freq(note)*(1+side*.0037)*(t + .009*ex(-31*t) - t*u*fall*.5 + tape(t, side))
        strength = (.5+.5*edge(t/.13))*ex(-2.6 * u)
        summ = np.zeros_like(t)
        for h in range(1,19):
            a = (h**-.82)*(.95 if h%2 else .65)
            summ += a*s(h*p+.067*h*s(18*t+side))*(strength**(.08*h))
        x = np.tanh(1.8*summ + .061*noise(t, 65,1050)) * gain
        x *= strength * env(t,.06,.46)
        put(pads,frame,x,.52*side,.52)


def wash(start, end, gain, pan=0., high=False):
    t = seconds((end-start)/24)
    u = t/t[-1]
    wind = noise(t,310 if high else 75, 4200 if high else 1160, 4)
    v = (u**2.4) * env(t,.12,.04)
    z = .31 * s(tau*(125*t + 115*t*u*u)) + .29 * s(tau*(195*t + 217*t*u*u)) if high else 0.
    put(keys,start, (wind + z) * v * gain, pan+.26*s(6*t),.28)


def rise(start, end, gain):
    t = seconds((end-start)/24)
    u = t/t[-1]
    for i in range(7):
        k = i-2
        # Overlapping pitch sweeps through a fixed spectral window.
        f = 83 * 2**(k + u*2.17)
        a = tau * np.cumsum(f)/HZ + .2*s(i+33*t)
        amp = ex(-.7*(np.log2(f/874))**2)
        x = s(a+tape(t,i)*1340.) + .34*s(1.007*a)
        put(pads,start,x*amp*gain*u**1.45*env(t,.25,.024),s(t*1.7+i)*.62,.23)


low, pads, kit, keys, sends = [bus() for _ in range(5)]

# A distant shortwave set. One voice flutters behind the receiver's mains hum.
def receiver():
    t = seconds(2.5)
    on = edge(t/.055)*edge((2.5-t)/.024)
    v = noise(t, 1450, 7300, 4)
    whine = s(tau*818.4*(t + tape(t, 2))) * (s(tau*55*t)*.2+1)
    x = .0026*whine + .0036*v + .010*s(tau*98.4*t + .24*s(t*55))
    x += (.058*v+.032*whine) * (ex(-76*t)+.3*ex(-240*abs(t-.16))+.57*ex(-63*abs(t-2.42)))
    put(keys,0,x*on,.12,.18)
    for frame, hz in [(3,1220),(7,814),(44,1216),(47,816),(50,822)]:
        t = seconds(.063)
        put(keys,frame,.012*env(t,.006,.012)*s(tau*hz*t),-.23,.5)


receiver()
# A three-note call in C minor with a flattened second. The first two
# intervals return in the chapel, and take longer to resolve in the end card.
for start, key, level, side, decay in [
    (4,72,.068,-.16,1.2), (23,67,.050,.15,.94), (46,73,.046,-.25,.86),
    (60,72,.051,.22,1.1), (85,55,.036,-.3,.94), (118,68,.052,-.12,1.2),
    (138.75,67,.042,.31,1), (165,60,.050,-.15,1.35), (182,63,.037,.22,1.13),
    (210,79,.047,-.18,.8), (222,78,.030,.2,1.19),
    (255,60,.061,.17,.91), (277.5,67,.035,-.24,1), (300,60,.04,.17,1.43),
    (323,67,.04,.33,1.), (345,73,.066,-.16,1.22), (360,77,.04,.28,.83),
    (375,79,.047,-.27,.9), (390,72,.069,.25,1.51), (404,67,.053,.02,1.03),
    (420,73,.045,-.3,1.), (433,72,.065,.16,1.2), (452,67,.028,.12,.97),
    (480,75,.052,.22,1.14), (525,80,.049,-.27,.84), (555,79,.050,.2,.66),
    (585,85,.042,.3,.67), (632,72,.089,-.11,1.25), (651,67,.071,.19,1.05),
    (672,73,.055,-.21,.92), (686,72,.050,.16,1.11)]:
    tine(start, key, level, side, decay)

# Smeared slow chords. Open fifths under the Relay, a rising second over
# the eclipse, and a wider pair of violin lines when the masks appear.
for a,b,notes,level,attack,release,strain in [
    (0,95,[36,43,55,62],.044,1.45,1.53,.02),
    (36,137,[48,55,63,67],.050,1.78,1.34,.07),
    (102,181,[44,51,55,60],.058,1.16,1.12,.06),
    (151,239,[41,48,60,68],.045,1.49,1.54,.16),
    (181,239,[79,80],.018,2.05,.17,.25),
    (229,326,[36,43,48,63],.053,1.35,1.19,.05),
    (282,361,[32,44,51,60],.049,1.61,.79,.06),
    (325,403,[37,44,53,61,67],.057,1.46,.89,.12),
    (366,438,[55,72,73],.029,1.69,.65,.17),
    (421,499,[36,48,55,63,70],.063,.84,1,.05),
    (436,485,[72,75,79],.046,1.37,.3,.19),
    (469,544,[32,39,48,60,67],.058,.77,.72,.12),
    (509,570,[41,48,56,68],.051,.71,.76,.07),
    (540,616,[37,44,53,60,67],.073,.58,.19,.39),
    (565,616,[61,74,79],.045,1.1,.1,.55),
    (630,726,[36,43,48,55,63,74],.075,.72,2.,.03),
    (649,729,[72,79],.037,.88,1.89,.06)]:
    string(a,b,notes,level,attack,release,strain)

for frame,note,g,life,bend in [
    (45,36,.042,3.1,.03),(105,32,.038,2.2,.02),(255,36,.061,2.8,.13),
    (330,37,.058,1.99,.09),(420,36,.085,2.03,.18),(510,41,.054,1.94,.19),
    (585,37,.087,1.28,.32),(630,36,.102,3.78,.023),(631,43,.054,3.35,.039)]:
    horn(frame,note,g,life,bend)

# A low rotor, irregularly accented over the 96 bpm grid. The room falls
# away completely at the altar before the second half doubles in speed.
for frame, base, beats, level, pace in [
        (60,24,8,.084,7.5),(120,20,6,.084,7.5),(165,29,6,.068,7.5),
        (240,24,8,.103,7.5),(300,20,6,.112,7.5),(345,25,6,.091,7.5),
        (435,24,6,.088,7.5),(480,20,12,.089,3.75),(525,29,8,.084,3.75),
        (555,25,8,.11,3.75),(585,24,8,.106,3.75)]:
    for n in range(beats):
        offset = [0,12,0,19,0,12,7,12][n%8]
        strength = [1,.49,.72,.41,.81,.56,.72,.53][n%8]
        amp = level * strength
        # Double the lowest octave in the pocket of small laptop speakers.
        if base + offset <= 20:
            offset += 12
        bass(frame+n*pace,base+offset,.41 if pace>5 else .226,amp,.62)

for frame,note,life,level in [
        (11,24,2.03,.061),(60,24,2.4,.094),(120,32,1.88,.087),
        (165,29,1.77,.072),(210,31,1.2,.051),(240,24,2.69,.088),
        (300,32,1.95,.09),(345,25,2.1,.08),(390,24,1.45,.067),
        (435,24,2.15,.099),(480,32,1.95,.08),(525,29,1.22,.096),
        (555,25,1.36,.091),(585,24,1.33,.081),
        (630,24,3.69,.173),(659,24,2.33,.071)]:
    bass(frame,note,life,level,.2,-.011)

for frame,level,pitch,life in [
        (44.8,.147,47,1.58),(89.9,.086,59,.76),(120,.139,49,1.36),(165,.091,63,.81),
        (194.84,.063,61,.67),(232.5,.061,96,.43),(254.8,.176,53,1.38),
        (251,.061,72,.47),(270,.125,55,.89),(292.5,.076,81,.52),
        (300,.164,55,1.24),(315,.098,66,.77),(330,.157,48,1.32),(337.5,.094,72,.43),
        (367.5,.111,65,.76),(375,.106,62,.6),(390,.125,51,1.45),(412.5,.069,67,.59),
        (420,.18,42,1.57),(465,.114,54,.77),(472.5,.09,76,.49),
        (480,.154,53,1.32),(509.8,.127,62,.66),(517.5,.075,79,.42),
        (525,.155,52,1.25),(540,.126,59,.76),(547.5,.07,87,.33),
        (555,.162,53,1.16),(570,.105,71,.64),(577.5,.119,71,.51),
        (585,.161,46,.95),(596.2,.122,65,.59),(603.5,.118,78,.48),(609,.106,89,.32),
        (630,.232,44,2.04),(630.7,.106,65,1.36)]:
    drum(frame,level,pitch,life)

for i in range(8):
    metal(209.85+i*3.75,54 if i%3 else 66,.016+i*.0026,.51 if i%2 else -.48,.17)
for start,count in [(240,20),(435,24),(525,24)]:
    for i in range(count):
        frame = start + i*3.75
        if 423 < frame < 453 or i%4 == 0:
            continue
        metal(frame, [48,66,54,62,60,67][i%6], [.012,.019,.024,.01][i%4],
              .45 if i%2 else -.51, .128 if i%2 else .2)
for frame,note,gain,side in [
    (60,38,.046,.51),(120,43,.041,-.36),(240,43,.072,.12),(262.5,53,.053,-.51),
    (292.5,48,.044,.49),(315,47,.079,-.29),(337.5,42,.051,.41),
    (345,38,.064,-.13),(390,43,.052,.17),(435,36,.072,-.23),
    (480,48,.063,.22),(525,46,.063,-.12),(570,50,.068,-.43),
    (585,37,.064,.42),(630,36,.084,-.18)]:
    metal(frame,note,gain,side,1.62)

for start,end,gain,side,bright in [
    (24,45,.028,-.31,False),(87,105,.021,.27,False),(190,210,.011,-.12,True),
    (233,255,.039,.1,False),(276,300,.026,-.15,False),(307,330,.031,.21,False),
    (353,375,.030,-.25,False),(385,420,.041,.25,True),(438,465,.032,-.14,False),
    (503,522,.034,-.59,True),(534,555,.03,.23,True),(554,585,.036,.18,False),
    (580,615,.056,-.13,True),(627.5,631,.021,.05,False)]:
    wash(start,end,gain,side,bright)
rise(348,375,.010)
rise(391,419,.013)
rise(511,615,.024)
rise(566,615,.018)

# The aperture contracts into three close, inharmonic voices as the shell
# closes. The same interval was on the receiver, slowed down below speech.
for start, note, end, bend in [(463, 48, 539, -.032), (506, 55, 563, .023),
                                (543, 61, 615, -.065), (566, 60, 615, .047)]:
    t = seconds((end-start)/24.)
    breath = noise(t, 250, 1850)
    for sign in (-1, 1):
        phase = tau*freq(note)*(t + sign*tape(t, sign) + bend*t*t/t[-1])
        ring = .58*s(phase) + .24*s(2.006*phase) + .13*s(4.019*phase)
        put(pads,start,.038*ring*env(t,.42,.16)*(.92+.16*breath),.64*sign,.24)

# The field recording and the score share the same beat of silence. Leave
# the gaps in the spoken phrases intact, including the breath before "Ellie".
ff = np.arange(N) / SPF
music = low + pads + kit + keys + .7 * room(sends, 3.54)
music *= curve(ff, [(0,.8),(50,1),(165,.9),(204,.83),(240,1),(330,.95),(375,.9),
                    (399,.72),(419,.86),(445,.89),(465,.97),(480,.87),(516,.93),
                    (563,.95),(588,.97),(611,1.12),(615,1),(630,1),(700,.89)])[:,None]


def stem(name):
    return np.fromfile(BUILD/(name+'.f32'),'<f4').reshape(N,2).astype(float)


ambience = curve(ff,[(0,.84),(44,1.05),(62,1.24),(94,1.26),(107,.41),(135,.42),
                    (164,.52),(198,.97),(244,1.32),(356,1.32),(363,.48),(392,.46),
                    (418,.58),(476,1.06),(525,.93),(583,.81),(593,.2),(615,0),(630,.47),(717,.74)])
fx = curve(ff,[(0,.45),(45,.65),(116,.65),(127,.72),(142,.74),(146,.41),(183,.38),
              (199,.81),(210,.47),(253,.41),(260,.64),(296,.56),(304,.69),(330,.59),
              (375,.77),(408,.62),(417,.63),(429,.42),(449,.46),(465,.68),(506,.49),
              (514,.61),(525,.55),(555,.61),(570,.48),(591,.42),(593,.23),(610,.35)])
location = stem('spot')*fx[:,None]+stem('air')*ambience[:,None]
# Two game renders of one take. Cross the shell once without restarting
# the line or letting the warehouse reverberation into the close mic.
inside = edge((ff-591.32)/1.38)[:,None]
words = stem('voices')*(1-inside)*curve(ff,[(0,1.96),(194,1.96),(206,2.35),
                                          (258,2.35),(565,1.78),(590,1.77)])[:,None]
close = stem('throat')*inside*1.49
duck = curve(ff,[(0,1),(139,1),(146,.51),(188,.51),(196,1),(205,1),(211,.43),
                 (250,.46),(256,1),(568,1),(574,.53),(591,.56),(594,.26),(610,.39),(615,1)])
mix = music*duck[:,None] + location + words + close + .13*room(location+.3*words,2.64)


def master(mix):
    # The one-frame dip avoids a wide-band pop on the cut. Keep the impact
    # transients intact. All gain reduction is linked across the stereo pair.
    filt = np.fft.rfftfreq(N,1/HZ)
    hp = 1 / np.sqrt(1 + (24/np.maximum(filt, .01))**8)
    image = np.fft.rfft(mix,axis=0)
    # Keep sub octaves in the centre. Gentle broad presence lift for soft speakers.
    centre = image.mean(axis=1)[:,None]
    air = 1 + .15*np.exp(-.5*((filt-2500)/1600)**2)
    wide = np.clip(filt/140.,0,1)
    image = (centre + (image - centre)*wide[:,None]) * (hp*air)[:,None]
    y = np.fft.irfft(image,axis=0)
    block = 960
    ms = np.mean(y.reshape(-1,block*2)**2,axis=1)
    energy = np.sqrt(np.convolve(ms, np.hanning(19)/9,mode='same'))
    ride = (.122/np.maximum(.122,energy))**.68
    ride = np.interp(np.arange(N),np.arange(len(ride))*block+block/2,ride)
    y *= (ride*1.82)[:,None]
    p = np.max(np.abs(y.reshape(-1,240)),axis=1)
    g = .86/np.maximum(.86,p)
    for j in range(len(g)-2,-1,-1):
        g[j] = min(g[j],g[j+1]+.085)
    for j in range(1,len(g)):
        g[j] = min(g[j],g[j-1]+.012)
    g = np.minimum(g,np.minimum(np.r_[g[1:],1],np.r_[1,g[:-1]]))
    y *= np.interp(np.arange(N),np.arange(len(g))*120+60,g)[:,None]
    y = np.tanh(y*.84)/.84
    y *= (edge(ff/.68) * (edge((615-ff)/1.47) + edge((ff-628.9)/1.15)) *
          edge((719.9-ff)/18.))[:,None]
    return y


def save(path,x):
    if not np.isfinite(x).all() or np.max(abs(x)) > .98:
        raise ValueError('Invalid level in '+str(path))
    # TPDF dither to 24-bit PCM at the last stage only.
    q = np.round(8388607*x + rng.random(x.shape) - rng.random(x.shape)).astype('<i4')
    with wave.open(str(path),'wb') as track:
        track.setparams((2,3,HZ,N,'NONE','NONE'))
        track.writeframes(q.view(np.uint8).reshape(-1,4)[:,:3].tobytes())
    rms = np.sqrt(np.mean(x.reshape(30,-1)**2,axis=1))
    print(path,'peak %.2f dBFS' % (20*np.log10(np.max(abs(x)))),
          'per-second RMS',np.round(20*np.log10(rms)).astype(int))


for name, print_mix in [('score',music),('master',mix)]:
    y = master(print_mix)
    y.astype('<f4').tofile(BUILD/(name+'.f32'))
    save(BUILD/(name+'.wav'),y)
