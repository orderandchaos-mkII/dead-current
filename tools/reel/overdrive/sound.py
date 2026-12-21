"""Original 150/160 bpm picture score and game-sampled sound design for Overdrive.

Cues are authored in picture frames (1,600 stereo samples). Both versions
are independently sequenced, including the short edit's five-beat cards.
"""
from functools import lru_cache
from importlib.util import module_from_spec, spec_from_file_location
import subprocess
import sys

import numpy as np

from cuts import EDITS, FPS, GUNS, HERE, HZ, ROOT, TICK, WORK, ffmpeg

# Borrow just the game's established drum machine and oscillator voices.
spec = spec_from_file_location('voices', HERE.parent / 'crossfire' / 'score.py')
v = module_from_spec(spec)
spec.loader.exec_module(v)
clock, norm, noise, sine, fade, hz, colour = v.clock, v.norm, v.noise, v.sine, v.fade, v.hz, v.colour
assert v.HZ == HZ and v.STEP == TICK * 3


@lru_cache(None)
def sample(stem):
    source = ROOT / 'docs/armoury/audio' / (stem + '.mp3')
    raw = ffmpeg('-loglevel', 'error', '-i', source, '-ac', 1, '-ar', HZ, '-f', 'f32le',
                 '-', stdout=subprocess.PIPE).stdout
    return np.frombuffer(raw, dtype='<f4').astype(float)


@lru_cache(None)
def rack(stem, which):
    # Find successive sharp attacks in the real magazine and action recordings.
    raw = sample('reload-' + stem)
    envelope = np.abs(raw[:len(raw) // 240 * 240].reshape(-1, 240)).max(axis=1)
    onset = np.flatnonzero(envelope > max(envelope) * .22)
    attacks = onset[np.r_[True, np.diff(onset) >= 18]]
    start = int(attacks[which % len(attacks)]) * 240
    src = raw[max(0, start-48):start+int(HZ*.147)]
    return norm(colour(src, 165, 8200) * fade(clock(len(src)/HZ), .0006, .018))


def rate(x, r):
    return np.interp(np.arange(0., len(x)-1, r), np.arange(len(x)), x)


def swish(length=.27, rise=True, bright=1):
    t = clock(length)
    d = t/length if rise else 1-t/length
    col = .34 * noise(t, 1500, 7200*bright) + .82 * noise(t, 270, 1690) + noise(t, 60, 430)
    motor = 92 * (1. + 3.3*d*d)
    phase = np.cumsum(motor) / HZ
    x = (col + .83*sine(phase) + .4*sine(phase*2.005)) * d**2
    return norm(x * fade(t, .023 if rise else .002, .006 if rise else .038))


def contact(note, body=.23):
    t = clock(body)
    # Paired solenoid, short enamel ring and a rising confirmation tone.
    q = hz(note)
    tap = noise(t, 1800, 9500) * np.exp(-206*t) * .75
    ring = sum(sine(t*f)*np.exp(-t*k) * amp for f,k,amp in
               [(739, 100, .4), (1883, 66, .34), (3442, 43, .2), (5130, 119, .15)])
    ping = sine(q*t + .82*sine(t*q*2)*np.exp(-67*t) + .11*np.exp(-120*t))
    latch = sine(154*t+.44*(1-np.exp(-175*t))) * np.exp(-t*64)
    return norm((tap+ring+ping*np.exp(-t*21)*.54 + .83*latch)*fade(t, .0005, .023))


@lru_cache(None)
def key(note, duration=.52):
    """Chorused FM tines with a pulse-width octave buried behind them."""
    t = clock(duration)
    p = hz(note)*t
    transient = .23*np.exp(-t*21)+.042
    gate = fade(t, .004, min(.16, duration*.41))*np.exp(-3.55*t/duration)
    sides = []
    for side in (-1, 1):
        q = p + .075*sine(3.15*t+.15*side)+.0021*p*side
        a = sine(q+transient*sine(2.003*q))
        b = sine(q*3.004+.65*transient*sine(7.006*q))
        pulse = v.soft_saw(2*q) - v.soft_saw(2*q+.33+.09*sine(.43*t))
        sides.append((a + .2*b + .17*pulse)*gate)
    return norm(colour(np.stack(sides, axis=1), 135, 6150))


@lru_cache(None)
def pad(chord, length):
    """Wide, slow tape strings. Leave the centre to the action sounds."""
    t = clock(length+.34)
    stereo = []
    for side in (-1, 1):
        x = np.zeros_like(t)
        for j, note in enumerate(chord):
            q = t*hz(note) + .16*j + .019*sine(5.4*t+j)
            q += .0019*q*side+.041*sine(.88*t+.17*j+.32*side)
            x += .76*v.soft_saw(q) + .46*v.soft_saw(q*1.004-.13*side)
            x += .44*sine(q*2.001)
        stereo.append(np.tanh(x*.68)*fade(t, .11, .42))
    return norm(colour(np.stack(stereo, axis=1), 158, 2270, 2))


# The bass changes with the print colour. Top notes share a short F minor
# figure but answer it in different registers on the long and short cuts.
HARMONY = [
    (29, (53, 56, 60, 67), (72, 75, 77, 79, 77, 72)),
    (37, (53, 56, 61, 65), (73, 72, 68, 65, 68, 72)),
    (39, (51, 55, 58, 65), (70, 75, 79, 77, 75, 70)),
    (36, (51, 55, 58, 60), (67, 70, 72, 75, 70, 67)),
    (29, (53, 56, 60, 67), (77, 80, 84, 82, 80, 77)),
    (32, (51, 56, 60, 67), (79, 77, 75, 72, 68, 75)),
    (37, (49, 56, 61, 65), (77, 73, 68, 72, 73, 77)),
    (36, (52, 55, 58, 60), (79, 76, 72, 73, 72, 67)),
]


class Sequence:
    def __init__(self, cut):
        self.cut = cut
        # Reproducible when the vertical version is rendered on its own.
        v.rng = np.random.default_rng(18101986 + cut.length)
        for name in dir(v):
            fn = getattr(v, name)
            if name.startswith('synth_') and hasattr(fn, 'cache_clear'):
                fn.cache_clear()
        self.n = cut.length * TICK
        self.sub, self.bass, self.chords, self.keys, self.lead, self.drums, self.actions, self.foley = (
            np.zeros((self.n, 2), np.float32) for _ in range(8))
        self.push = np.ones(self.n, np.float32)
        self.impact = np.ones(self.n, np.float32)
        self.cues = []

    def put(self, bus, frame, a, level, pan=0):
        v.add(bus, frame*TICK, a, level, pan)

    def sidechain(self, envelope, frame, depth, life):
        t = clock(life)
        a = int(round(frame*TICK))
        b = min(a+len(t), self.n)
        if b <= a or a < 0:
            return
        curve = 1-depth*(1-v.s(t, .012, life))**2
        ahead = min(a, 192)
        if ahead:
            envelope[a-ahead:a] *= np.linspace(1, 1-depth, ahead, endpoint=False)
        envelope[a:b] = np.minimum(envelope[a:b], curve[:b-a])

    def fx(self, frame, name, wave, level, pan=0, wet=False):
        self.cues.append((frame, name))
        self.put(self.actions if wet else self.foley, frame, wave, level, pan)

    def kick(self, frame, gain=1, heavy=True):
        self.put(self.drums, frame, v.synth_kick(heavy), .85*gain)
        self.sidechain(self.push, frame, .78*gain, .211)

    def snare(self, frame, level=1, clap=False):
        self.put(self.drums, frame, v.synth_snare(True), .556*level)
        if clap:
            self.put(self.drums, frame+.29, v.synth_clap(), .235*level, -.2)

    def motor(self, f, note, steps, level, sharp=1, accent=False):
        sub, drive = v.synth_motor(note, steps, accent, sharp)
        self.put(self.sub, f, sub, .478*level)
        self.put(self.bass, f, drive, .421*level)

    def bench(self):
        n = self.cut.intro
        unit = n / 240
        last = self.cut.locks[-1]
        self.fx(0, 'power up', swish(.54, False), .58, -.1, True)
        self.fx(0, 'relay', rack('lumen', 0), .61, .04)
        self.put(self.sub, 0, v.synth_sub_drop(29, 1.5), .50)
        self.put(self.chords, 0, pad((48, 53, 56, 67), n/FPS*.56), .31)
        for i, note in enumerate((65, 68, 72, 79, 77)):
            self.put(self.keys, unit*(6, 12, 18, 27, 36)[i], key(note, 1.32), .105, .44-i*.22)
        self.put(self.chords, n*.47, pad((49, 53, 56, 60), n/FPS*.34), .25)
        self.put(self.chords, 0, v.synth_horn(41, n/FPS*.53), .18)
        for i, start in enumerate(range(0, last-5, 6)):
            depth = .21+.32*start/n
            if i % 2 == 0 or start > last*.54:
                tone = [65, 72, 68, 75, 65, 72, 80, 79][i%8]
                self.put(self.keys, start+.34, key(tone, .48), .16*depth, .52*(-1)**i)
            if i % 4 == 0 and i > 0:
                self.kick(start, .26+.52*start/n, False)
            if i % 2 == 0 or start > last*.56:
                self.motor(start, 29 if start < n*.47 else 37, 1.67, depth+.16, 0, i%4 == 0)
            if i > 1:
                self.put(self.drums, start, v.synth_rim(), depth*.23, (-1)**i*.3)
        notes = (65, 68, 72, 73, 77, 80, 82, 84, 85, 89)
        # The latch, not the beginning of the travel, is the sync point.
        prev = 0
        for j, (frame, note, tick) in enumerate(zip(self.cut.locks, notes, GUNS[0]['mounting'])):
            pan = (-.03, .26, -.56, .5, -.27, -.25, .12, .15, -.5, -.2)[j]
            span = frame-prev
            start = prev + span*(.46 if not prev else .34)
            if span > 6:
                self.fx(start, 'pick '+tick['part'], rate(rack('lumen', j), 1.15+.06*j),
                        .31, -pan*.6)
            length = min(.45, (frame-start)/FPS)
            self.fx(frame-length*FPS, 'guide', swish(length), .22 if span > 4 else .12, pan)
            self.fx(frame, 'fit '+tick['part'], rate(rack('lumen', j+1), .88+.046*j),
                    .67 if j < 6 else .51, pan*.61)
            self.fx(frame, 'contact', contact(note), .52 if j < 5 else .44, pan, True)
            self.sidechain(self.impact, frame, .34, .185)
            self.put(self.keys, frame+.56, key(note, min(.95, .04*span+.28)), .22, -pan)
            prev = frame
        self.fx(n*.39, 'accelerate', v.synth_riser(n*.39/FPS), .38, 0, True)
        # Drop the rhythm out as the attachments unfold, catch the release in stereo.
        self.fx(last, 'unlatch', swish(.5, False), .43, 0, True)
        self.fx(last, 'vacuum', v.synth_sub_drop(41, .82), .43, 0, True)
        for j, q in enumerate([60, 65, 68, 72, 79]):
            self.put(self.keys, (192+j*2.1)*unit, key(q, .84), .17, -.68+j*.34)
        lock = round(222*unit)
        self.fx(lock-14*unit, 'snap in', swish(14*unit/FPS, True, 1.22), .65)
        self.fx(lock, 'receiver', rate(rack('lumen', -1), .81), .84, 0, True)
        self.fx(lock+.69, 'bolt', rack('lumen', -2), .55)
        self.fx(lock+.44, 'strike', v.synth_piston(41), .39, .05, True)
        self.fx(n-9*unit, 'whip', swish(9*unit/FPS), .62, -.43)
        self.fx(n-7*unit, 'whip return', swish(7*unit/FPS), .59, .43)

    def changes(self, index, start, notes):
        stem = GUNS[index]['name'].lower()
        # Every card is introduced with that frame's own in-game report.
        self.fx(start, stem, norm(sample(stem)), .92, 0, True)
        self.fx(start, 'thud', swish(.30, False, .74), .35, .11, True)
        self.sidechain(self.impact, start, .5, .27)
        self.put(self.drums, start, v.synth_hat('crash'), .34 if index%2 == 0 else .22, .15)
        for j, change in enumerate((24, 40, 56, 72)):
            slot = start+int(np.ceil(change*self.cut.hold/96))
            strength = .412 if j == 3 else .255
            pan = -.31 if j%2 else .31
            self.fx(slot, stem+' '+ 'BCDA'[j], rate(rack(stem, (j+index)%4), .89+((index+j*2)%6)*.093), strength, pan)
            self.fx(slot-.25, 'detent', contact(notes[(j+1)%3]+5, .129), .19, -.33*pan)
        if index == len(GUNS)-1 or index % 2:
            self.fx(start+self.cut.hold-7, 'into next', swish(7/FPS, True), .34, .06, True)

    def montage(self):
        long = self.cut.hold == 96
        steps = int(self.cut.hold/3)
        where = self.cut.intro
        for i, (root, chord, phrase) in enumerate(HARMONY):
            start = where+i*self.cut.hold
            self.changes(i, start, phrase)
            self.put(self.chords, start, pad(chord, self.cut.hold/FPS), .23)
            self.put(self.chords, start, v.synth_horror_brass(chord, 4.5, i in (2, 6), .008), .235)
            if i in (0, 3, 4, 7):
                self.put(self.bass, start, v.synth_drive_wall(root, self.cut.hold/48),
                         .142 if i != 3 else .088)
            # Uneven rests in the bass leave room for the snap of each variant.
            for j in range(steps):
                f = start+3*j
                pos = j%16
                second = j >= 16
                close = i == 7 and j >= steps-5
                if close:
                    if j==steps-5:
                        self.put(self.drums, f, v.synth_tom(42), .44, -.46)
                        self.put(self.drums, f+4, v.synth_tom(36), .56, .34)
                        self.put(self.drums, f+8, v.synth_tom(29), .58)
                    continue
                slip = .135 if j%2 else 0
                cond = (i%2 and second) or (i%2 and not long)
                if (pos in (0, 8) or (pos == 6 and cond) or (pos == 11 and not cond)) and not (long and i==3 and 0<j<14):
                    self.kick(f, .92 if pos in (6, 11) else .99)
                if pos in (4, 12) and not (long and i==3 and j < 14):
                    self.snare(f+.09, 1, pos==12 or i>=4)
                if pos==15 and cond and (long or i%2):
                    self.snare(f+.23, .33)
                if j%2 == 0 or (cond and j%4 == 3):
                    gain = (.23 if pos%4 == 2 else .117 if j%2 == 0 else .095)
                    self.put(self.drums, f+slip, v.synth_hat('open' if pos in (6, 14) else 'closed'),
                             gain, .16 if j%4 == 2 else -.25)
                if pos in (7, 13) and (second or i>2):
                    self.put(self.drums, f+.14, v.synth_rim(), .122, -.34)
                if pos in (3, 9) or (pos in (4, 12) and not cond):
                    continue
                delta = 12 if pos in (2, 7, 13) else 7 if pos in (6, 15) else 0
                if i == 3 and not second and pos in (5, 10, 14):
                    continue
                level = .83 if delta else .98
                self.motor(f+slip*.34, root+delta,
                           1.62 if pos in (2,8) else .85 if delta else .95,
                           level, 2 if i>3 else 1, pos in (0,2,10,12))
            at = (2, 5, 8, 14, 22, 27) if long else (2, 5, 8, 11, 14, 17)
            for k, (off, tone) in enumerate(zip(at, phrase)):
                self.put(self.keys, start+3*off, key(tone, .58), .193, (-1)**k*.37)
            for k in range(1 if long else 0, steps, 4):
                self.put(self.keys, start+3*k+.18, key(chord[(k//4)%4]+12, .39), .109, (-1)**(k//4)*.52)
            if long:
                a = [(8, 4, 2), (14, 6, 3), (22, 2.5, 4), (27, 3, 5)]
                b = [(2, 4.5, 0), (8, 8, 2), (18, 2.5, 3), (23, 7, 5)]
                hook = b if i%2 else a
                if i==3:
                    hook = [(2, 6, 0), (18, 6, 3)]
            else:
                hook = [(5, 2., 1), (8, 4.5, 2), (14, 4., 4)]
            prior = None
            for off, span, k in hook:
                if i == 7 and off >= steps-5:
                    continue
                n = phrase[k]
                prev = prior if prior and abs(n-prior) <= 5 else n-2
                level = .285 if i<4 else .314
                self.put(self.lead, start+3*off, v.synth_cry_lead(n, span, prev, .86), level)
                self.put(self.lead, start+3*off, key(n, .46), .135, (-1)**i*.22)
                prior = n
            if i in (1, 3, 5) and long:
                for j in range(3):
                    self.put(self.drums, start+82.25+3.25*j, v.synth_tom(48-4*j), .28+.08*j, -.42+.39*j)
            if i in (2, 5, 7):
                self.fx(start+self.cut.hold-31, 'lift', v.synth_riser(1.), .19, 0, True)

    def punch(self):
        """A 160 bpm single-bar hook per weapon. No bench or count-in."""
        step = self.cut.hold/16
        for i, (root, chord, phrase) in enumerate(HARMONY):
            first = i*self.cut.hold
            self.changes(i, first, phrase)
            self.put(self.chords, first, v.synth_horror_brass(chord, 6, False, .016), .26)
            self.put(self.chords, first, pad(chord, 1.47), .26)
            self.put(self.bass, first, v.synth_drive_wall(root, .92), .147)
            for j in range(16):
                f = first+j*step
                if j in (0, 6, 8 if i%2 else 10):
                    self.kick(f, .96)
                if j in (4, 12):
                    self.snare(f+.07, .94, j==12)
                if i==7 and j>=10:
                    if j in (10, 12, 14):
                        self.put(self.drums, f, v.synth_tom(45-3*(j-10)), .56, (12-j)*.3)
                    continue
                if j%2==0:
                    self.put(self.drums, f, v.synth_hat('open' if j in (6,14) else 'closed'),
                             .214 if j%4 else .137, .22 if j%4 else -.18)
                if j in (3, 7, 9, 14):
                    continue
                delta = 12 if j in (2, 6, 8, 12) else 7 if j == 13 else 0
                self.motor(f, root+delta, 1.46 if j in (2, 8, 13) else .78, 1, 2, j%2==0)
            for j, (unit, span) in enumerate(((1, 1.55), (4, 2.6), (7, 4.3), (12, 2.67))):
                t = first+step*unit
                note = phrase[(j+(i%2))%6]
                if not (i == 7 and unit>10):
                    self.put(self.keys, t, key(note, .55), .208, .33*(-1)**j)
                    if i%2 or j!=1:
                        self.put(self.lead, t, v.synth_cry_lead(note, span, note-1, .8), .261)
            if i in (3, 7):
                self.fx(first+17, 'pickup', v.synth_riser(.9), .31, 0, True)

    def end(self):
        if self.cut.reprise:
            f = self.cut.end_cards
            self.kick(f)
            self.put(self.sub, f, v.synth_sub_drop(29, 1.1), .62)
            self.put(self.chords, f, v.synth_horror_brass((41, 48, 53, 56, 60), 10, False, .042), .33)
            for i in range(4):
                self.fx(f+i, 'rack wall', rack(GUNS[i]['name'].lower(), -1), .4, -.57+.38*i)
            self.snare(f+12, .91, True)
            self.kick(f+18, .89)
            for j in (0, 2, 4, 6, 7, 10):
                self.motor(f+3*j, 29 if j!=7 else 41, 1.63, .69, 2, True)
            self.put(self.drums, f+24, v.synth_tom(45), .51, -.25)
            self.put(self.drums, f+30, v.synth_tom(38), .46, .29)
            self.put(self.drums, f+33, v.synth_tom(33), .53)
            self.fx(f+14, 'into logo', v.synth_riser(1.1), .31, 0, True)
        f = self.cut.closing
        self.fx(f-8, 'print', swish(8/FPS), .57)
        self.fx(f, 'release', swish(.96, False, .78), .76, 0, True)
        self.kick(f)
        self.put(self.sub, f, v.synth_sub_drop(29, 2.23), .65)
        self.put(self.chords, f, v.synth_horn(41, 2.13), .32)
        self.put(self.chords, f, pad((41, 48, 56, 60, 67), self.cut.finish/FPS-.63), .40)
        self.put(self.drums, f, v.synth_hat('crash'), .33, -.09)
        self.fx(f+9, 'play', contact(77), .47, .03, True)
        self.snare(f+12, .83, True)
        self.fx(f+17, 'transmit', rate(rack('keel', -2), .94), .35, .28)
        for j, (offset, note) in enumerate([(0, 65), (6, 68), (9, 72), (18, 79), (24, 77)]):
            self.put(self.lead, f+offset, key(note, 1.8 if j<4 else 2.85),
                     .26 if j<4 else .36, -.2+.1*j)
        self.put(self.chords, f+24, v.synth_horror_brass((41, 53, 60, 68), 9, True, .01), .19)
        self.kick(f+24, .75, False)
        for j in range(4):
            self.put(self.keys, f+42+j*6, key([72, 68, 65, 77][j], 1.6), .089, (-1)**j*.56)
        self.fx(f+64, 'relay off', rate(rack('kite', 1), .72), .29, -.1, True)
        self.fx(f+66, 'confirmation', contact(65), .19, .11, True)

    def room(self, track, seconds, hi):
        # Preserve the synth bank's normal duration outside this offline pass.
        size = v.N
        try:
            v.N = self.n
            return v.plate(track, seconds, hi)
        finally:
            v.N = size

    def mix(self):
        if self.cut.intro:
            self.bench()
            self.montage()
        else:
            self.punch()
        self.end()
        (WORK / f'{self.cut.name}.cues.tsv').write_text(
            ''.join(f'{at:8.2f}\t{cue}\n' for at, cue in sorted(self.cues)))
        lead = v.dark_delay(self.lead+.81*self.keys, .3, [.25, .14, .08, .045])
        send = lead*.66 + self.chords*.58 + self.actions*.23 + self.foley*.125
        space = self.room(send, 1.24, 3960) * .32
        space += self.room(self.drums*.23+self.actions*.39, .48, 3400)*.22
        hit = self.impact[:, None]
        push = self.push[:, None]
        song = (self.bass*(.27+.73*push) + self.sub*push + self.chords*(.66+.34*push)
                + lead + space)*hit
        song += self.drums * (.78+.22*hit)
        # One tiny pocket before the first reveal. A quiet power supply remains
        # underneath the mechanical clicks and returns under the corridor logo.
        x = np.arange(self.n)/TICK
        power = np.ones_like(x)
        if self.cut.intro:
            power = .72-.53*v.s(x, self.cut.locks[-1], self.cut.intro*.865)
            power += .81*v.s(x, self.cut.intro-3, self.cut.intro)
        room = (noise(x, 132, 1190)*.009+.022*sine(x*50/FPS)+.008*sine(x*100/FPS))
        bed = 1-v.s(x, .9*self.cut.intro, self.cut.intro) if self.cut.intro else 0
        air = room*np.maximum(bed, v.s(x, self.cut.closing, self.cut.closing+20))
        song = song*power[:, None]+self.actions+self.foley+air[:, None]
        song *= (v.s(x, 0, .11)*v.s(x, self.cut.length-.01, self.cut.length-23))[:, None]
        return master(song)


def master(song):
    # Band-limit, centre the sub and parallel-saturate only the peaks. Use a
    # stereo-linked, look-ahead ceiling before AAC, with a short release.
    track = colour(song, 24, 16600)
    mid = .5*(track[:, 0]+track[:, 1])
    side = .5*colour(track[:, 0]-track[:, 1], 120, 15800, 2)
    full = np.stack([mid+side, mid-side], axis=1)
    full *= .174/np.sqrt(np.mean(full**2))
    full = .76*full+.24*np.tanh(2.1*full)*.55
    bank = np.max(np.abs(full).reshape(-1, 96, 2), axis=(1, 2))
    cap = np.minimum(1., .776/np.maximum(bank, 1e-7))
    for i in range(len(cap)-2, -1, -1):
        cap[i] = min(cap[i], cap[i+1]+.091)
    for i in range(1, len(cap)):
        cap[i] = min(cap[i], cap[i-1]+.015)
    cap = np.minimum(np.minimum(np.r_[cap[0],cap[:-1]], np.r_[cap[1:],cap[-1]]), cap)
    full *= np.interp(np.arange(len(full)), np.arange(len(cap))*96+48, cap)[:, None]
    assert np.isfinite(full).all() and np.max(np.abs(full)) <= .777
    return full


if __name__ == '__main__':
    for name in sys.argv[1:] or EDITS:
        print('Scoring', name, flush=True)
        out = Sequence(EDITS[name]).mix()
        v.save(WORK / (name + '.wav'), out)
        print(f'{name} {len(out)/HZ:g}s / {20*np.log10(np.sqrt(np.mean(out**2))):.2f} dB RMS', flush=True)
