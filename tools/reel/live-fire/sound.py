"""Contact. A 24-bar score and the Live Fire stereo dub, at 48 kHz."""
import sys

import numpy as np

from cut import BASE, WORK, RAW, SPF, BAR, HZ, TOTAL, cuts

# Instrument bank shared with the other Dead Current films. Every part is
# sequenced here. The stems from those films aren't in this mix.
sys.path.insert(0, str(BASE / 'tools/reel/crossfire'))
import score as bank
sys.path.pop(0)

N = TOTAL * SPF
bank.rng = np.random.default_rng(194624)
bank.N = N
T = np.arange(N) / HZ
f = T * 60


def bus():
    return np.zeros((N, 2), dtype=np.float32)


def put(track, frame, source, gain=1., pan=0.):
    bank.add(track, frame * SPF, source, gain, pan)


def gain_map(knots):
    a, b = zip(*knots)
    return np.interp(f, a, b).astype(np.float32)[:, None]


def room(send, seconds):
    return bank.plate(send, seconds, 3700)


def resonator(note, seconds=.54):
    t = bank.clock(seconds)
    phase = bank.hz(note) * (t + .00035 * np.sin(t * 33))
    y = []
    for pol in (-1, 1):
        p = phase * (1 + pol * .0045)
        bell = bank.sine(p + .41 * bank.sine(1.99*p)*np.exp(-17*t))
        bell += .22 * bank.sine(3.01*p) * np.exp(-11*t)
        bell += .11 * bank.sine(5.17*p) * np.exp(-27*t)
        y.append(bell * np.exp(-3.2*t/seconds) * bank.fade(t, .002, .11))
    return bank.norm(np.stack(y, axis=1))


def whoosh(seconds, front=1., pitch=1.):
    t = bank.clock(seconds)
    u = t / seconds
    fly = bank.s(t, 0, seconds)
    tone = bank.sine(np.cumsum(61 + 350*pitch*(1-fly)**1.4) / HZ)
    x = (.24*tone + bank.noise(t, 115, 1240) + .38*bank.noise(t, 2500, 8800))
    x = np.tanh(x*.69) * np.sin(np.pi*u)**2.4
    return bank.norm(np.column_stack([x * (1.5-front*fly), np.roll(x, 25)*(1.5-front*(1-fly))]))


def compose():
    kit, low, mid, glass, melody, fx = [bus() for _ in range(6)]
    kick, snare = bank.synth_kick(True), bank.synth_snare(True)
    # The score opens underneath the first volley, then expands from
    # half-time into repeated sixteenths. The mechanical bar is unscored.
    roots = (29, 29, 29, 29, 29, 25, 32, 27, 28, None, None, None,
             29, 29, 25, 27, 29, 25, 28, 29, 32, 28, 29, 29)
    for bar, root in enumerate(roots):
        at = bar*BAR
        if root is None:
            continue
        if bar == 0:
            put(fx, 6, bank.synth_sub_drop(35, .73), .22)
            put(fx, 24, bank.synth_horn(29, 1.29), .125)
            put(glass, 66, resonator(77), .062, -.35)
            continue
        if bar == 23:
            put(glass, at, resonator(72, 1.32), .057, -.31)
            put(glass, at+12, resonator(77, 1.23), .080, .30)
            continue
        half = bar in (1, 2, 7, 8, 16, 17, 19, 20, 22)
        # Leave the high end clear during the Shrike burst.
        ending = bar >= 19
        positions = (0, 7, 10, 14) if half else (0, 3, 6, 8, 10, 14)
        if bar in (2, 12, 22):
            positions = (0, 10)
        if bar == 21:
            positions = (0, 4, 6)
        for i in positions:
            put(kit, at+i*6, kick, .38 if i == 0 else .255 if i % 4 == 0 else .194)
        if bar not in (21, 22):
            for i in ((8,) if half else (4, 12)):
                put(kit, at+i*6, snare, .226 if half else .189)
                put(kit, at+i*6+.77, bank.synth_clap(), .083, .16)
        for i in (range(2, 16, 4) if half or bar in (14, 15) else range(0, 16, 2)):
            if bar >= 21 or bar == 2:
                continue
            op = i in (6, 14)
            put(kit, at+i*6+.18*(i%3), bank.synth_hat('open' if op else 'closed'),
                .051 if op else .038, -.37 if i%4 else .37)
        steps = ((0, 0, 2.3), (3, 0, 1.5), (6, 12, 1.1), (8, 0, 2.4),
                 (11, 7, 1.6), (14, 12, 1.4))
        if half:
            steps = ((0, 0, 5.1), (7, 12, 1.1), (10, 0, 2.8), (14, 7, 1.17))
        if bar in (2, 12, 22):
            steps = ((0, 0, 8.4), (10, 12, 2.9), (13, 7, 1.6))
        if bar == 21:
            steps = ((0, 0, 2.7), (4, 0, 1.6))
        for i, shift, length in steps:
            sub, growl = bank.synth_motor(root+shift, length, i%4==0, 2 if ending else 1)
            put(low, at+i*6, sub, .168 if not shift else .117)
            put(mid, at+i*6, growl, .158 if not shift else .092)
        if bar in (2, 7, 12, 18, 19, 20, 22):
            put(mid, at, bank.synth_drive_wall(root+12, .90), .084 if not ending else .107)
        if bar in (2, 12, 19, 22):
            put(fx, at, bank.synth_sub_drop(36, 1.01), .135)
            put(kit, at, bank.synth_hat('crash'), .09, -.2)
        if bar in (2, 6, 13, 17, 19, 22):
            put(mid, at, bank.synth_horror_brass((root+12, root+19, root+27), 8.93, True), .138)
        if bar in (3, 4, 5, 6, 7, 8, 13, 14, 15, 16, 17, 18, 20):
            pitches = (36, 31, 24, 31, 36, 31)
            for i, shift in zip((0, 3, 6, 8, 11, 14), pitches):
                put(glass, at+6*i, bank.synth_pendulum(root+shift), .065,
                    .39 if (bar+i)%2 else -.39)

    # Recurring five-note call. The full response only arrives on the charge.
    hook = [(0, 65, 3.6), (4, 72, 1.8), (7, 68, 4.4), (12, 67, 1.7), (14, 65, 2.)]
    for bar, change, gain in [(2, 0, .106), (5, -5, .08), (12, 0, .111),
                              (17, -5, .072), (19, 0, .094), (22, 0, .126)]:
        prev = None
        for i, pitch, length in hook:
            note = pitch+change
            put(melody, bar*BAR+i*6, bank.synth_cry_lead(note, length, prev, .87), gain)
            prev = note
    for i, note in ((0, 68), (3, 72), (7, 75), (12, 72), (16, 64), (19, 65)):
        put(melody, 20*BAR+i*6, bank.synth_cry_lead(note, 2.72, None, .97), .097)
    for at, note in [(144, 44), (162, 41), (174, 37), (180, 35), (186, 33),
                     (846, 46), (852, 40), (858, 36), (1392, 38), (1812, 40), (1818, 38)]:
        put(kit, at, bank.synth_tom(note), .16, -.21 if at%4 else .17)
    for stop, length, level in [(192, 72, .136), (672, 43, .113), (1200, 42, .136),
                                (1392, 63, .11), (1584, 19, .085), (1824, 58, .121), (2112, 42, .143)]:
        put(fx, stop-length, bank.synth_riser(length/60), level)
    for i, tone in enumerate((41, 44, 48, 52)):
        put(fx, 864+24*i, bank.synth_piston(tone), .099)
    put(fx, 938, bank.synth_horn(29, 1.97), .077)
    put(fx, 961, resonator(77, 1.6), .045, .24)
    put(fx, 1001, resonator(72, .75), .036, -.26)
    put(fx, 1824, bank.synth_horn(28, 1.65), .103)
    put(fx, 2112, bank.synth_horn(41, 2.66), .11)
    put(fx, 2208, bank.synth_sub_drop(32, 1.35), .096)
    harmonic = bank.dark_delay(glass+melody, .3, [.21, .104, .07])
    harmonic += room(harmonic, 1.07)*.164
    mid += room(mid, .75)*.052
    # Rests leave space for the bypass, the single rail report and the hinge.
    ride = gain_map([(0, .88), (135, .88), (156, 1.07), (270, 1.08),
        (286, .78), (471, .84), (486, .93), (670, .93), (672, .77), (829, .84),
        (864, .60), (956, .47), (999, .67), (1032, .062), (1056, .01), (1150, .33),
        (1198, .97), (1200, .84), (1390, .84), (1392, .69), (1549, .72), (1578, .93),
        (1586, .73), (1662, .73), (1673, .45), (1739, .44), (1777, .79),
        (1824, .95), (1870, .89), (1880, .73), (2053, .78), (2064, .38),
        (2112, 1.06), (2240, .88), (2298, .05), (2304, 0.)])
    return (kit+low+mid+harmonic+fx)*ride


def excerpt(clip, source, frames, rate=1):
    i = source*SPF + np.arange(frames*SPF)*rate
    a = np.arange(len(clip))
    return np.column_stack([np.interp(i, a, c, left=0, right=0) for c in clip.T])


def production():
    film, send = bus(), bus()
    original = {}
    for path in RAW.glob('*.f32'):
        audio = np.fromfile(path, dtype='<f4').reshape(-1, 2)
        assert len(audio) == 288*SPF and np.isfinite(audio).all()
        original[path.stem] = audio
    levels = dict(vesper=1.13, lumen=.91, kite=1.20, breaker=1.08, keel=1.04,
                  morrow=1.21, shrike=.93, toll=1.16, kiln=.95)
    # Consolidate pictures from two cameras into one unbroken audio take.
    runs = []
    for a, b in cuts():
        if 144 <= a.at < 288 or a.who == 'outro' or a.lens == 'ride':
            continue
        if runs and (a.who, a.at, a.slow, a.tick) == (runs[-1][0], runs[-1][2], runs[-1][4],
                runs[-1][3]+(runs[-1][2]-runs[-1][1])//runs[-1][4]):
            runs[-1][2] = b.at
        else:
            runs.append([a.who, a.at, b.at, a.tick, a.slow])
    for who, at, end, n, slow in runs:
        gain = levels[who] * (1.08 if slow == 2 else 1)
        if 864 <= at < 960:
            gain = 1.48
        # Symmetric short fades stop noise-floor discontinuities. Source
        # events on the far side of an edit never leak into the cut.
        x = excerpt(original[who], n, end-at, 1/slow)
        x *= bank.fade(bank.clock((end-at)/60), .0027, .005)[:,None]
        put(film, at, x, gain)
        put(send, at, x, .086 if slow==1 else .164)
    # Match the three hand animations, including the reduced speed on each
    # panel and the staggered reveal. Keep the distant return fire low.
    for who, tick, rate, enter, level, pan in [
            ('vesper', 161, .650, 0, 1.07, 0),
            ('lumen', 169, .726, 6, .34, -.38),
            ('morrow', 151, .750, 18, .56, .36)]:
        count = 144-enter
        x = excerpt(original[who], tick+enter*rate, count, rate)
        x *= bank.fade(bank.clock(count/60), .004 if not enter else .032, .098)[:, None]
        put(film, 144+enter, x, level, pan)
    # The muzzle stays at native pitch. Carry its tail along the rail and
    # let the higher frequencies return as the camera meets the target.
    def pickup(name):
        x = np.fromfile(RAW/('keel-'+name+'.pcm'), dtype='<f4').reshape(-1, 2)
        assert len(x) == HZ and np.isfinite(x).all() and np.max(np.abs(x)) > .01
        return x

    shot = pickup('shot')
    x = excerpt(shot, 0, 41)
    put(film, 1056, x*bank.fade(bank.clock(41/60), .00045, .29)[:, None], 1.41)
    put(send, 1056, x, .58)
    z = bank.colour(excerpt(shot, 0, 73, .33), 38, 1220)
    put(film, 1056, z*bank.fade(bank.clock(73/60), .003, .17)[:,None], .62)
    put(film, 1056, bank.synth_sub_drop(38, 1.4), .21)
    t = bank.clock(1.21)
    p = np.cumsum(205 + 146*np.sin(2.54*t)**2 + 780*bank.s(t, .59, 1.21))/HZ
    ring = bank.sine(p+.28*bank.sine(p*1.92)) + .46*bank.sine(2.002*p)
    beam = (.084*ring+.048*bank.noise(t, 510, 3700))*bank.fade(t, .17, .047)
    bal = np.cos(t*np.pi/.91)
    put(film, 1056, np.column_stack([beam*(.79-.56*bal), beam*(.79+.56*bal)]))
    put(film, 1081, whoosh(.96, 1., 2.1), .177)
    # At the cut, match the close microphone to the first frame of the
    # hit. Give the initial contact a sharp edge followed by a lower tail.
    impact = pickup('hit') * bank.fade(bank.clock(1), .00035, .36)[:,None]
    put(film, 1128, impact, 1.58)
    put(send, 1128, impact, .33)
    put(film, 1128, bank.synth_tom(37), .19)
    put(film, 1128, resonator(84), .074, -.26)
    for stop in (144, 156, 168, 192, 288, 480, 672, 864, 960, 1200, 1392, 1584, 1824, 2112):
        span = 18 if stop in (192, 960, 1824, 2112) else 11
        put(film, stop-span*.61, whoosh(span/60, 1. if stop%192==0 else -.74), .142 if span==18 else .088)
    # Reload punctuation and the last metallic click on the logo.
    for n, pitch in [(864, 1040), (888, 1460), (912, 1180), (936, 1680), (2136, 990), (2268, 810)]:
        t = bank.clock(.155)
        b = (.63*bank.noise(t, 2100, 11200)*np.exp(-48*t) + .48*bank.sine(pitch*t)*np.exp(-94*t))
        click = bank.norm(b*bank.fade(t,.0006,.028))
        put(film, n, click, .164)
        put(film, n+3, click[::2], .087, .23)
    put(send, 2064, excerpt(original['kiln'], 203, 22), .46)
    film += room(send, 1.03)
    return film


def master():
    score = compose()
    fx = production()
    # Use a 5 ms attack and a 110 ms release to pull the score down
    # under each volley.
    peak = np.max(np.abs(fx).reshape(-1, 48, 2), axis=(1, 2))
    rm = np.sqrt(np.mean((fx**2).reshape(-1, 48, 2), axis=(1, 2)))
    env = np.zeros_like(peak)
    for i, v in enumerate(.4*peak+.6*rm):
        old = env[i-1] if i else 0.
        env[i] = old + (v-old)*(.18 if v > old else .009)
    reduction = np.interp(np.arange(N)/48, np.arange(len(env)), np.clip(env-.041, 0, .2))[:, None]
    score *= .94 - 1.36*reduction
    cutoff = gain_map([(0, 0.), (1, 1.), (2278, 1.), (2303.5, 0.)])
    for name, x in [('score', score), ('action', fx)]:
        (cutoff*x).astype('<f4').tofile(WORK / (name+'.f32'))
    y = bank.colour((fx+score)*cutoff, 27, 18750, power=4)
    y *= .972
    y = .818*np.tanh(y/.818)
    assert np.isfinite(y).all() and len(y) == N
    y.astype('<f4').tofile(WORK/'mix.f32')
    bank.save(WORK/'Contact.wav', bank.norm(np.tanh(score*1.42)*cutoff, .846))
    for var, x in [('score', score), ('fx', fx), ('mix', y)]:
        print(var, 'rms %.1f, peak %.1f dBFS' % (20*np.log10(np.sqrt(np.mean(x**2))), 20*np.log10(np.max(np.abs(x)))))


if __name__ == '__main__':
    master()
