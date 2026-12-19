"""Dead Current · Crossfire — Studio Dark 80s Synth Club Score (150 BPM).

56 bars = 224 beats = 896 sixteenths = 89.600 seconds exact at 48 kHz stereo
(1 sixteenth = 4800 samples, 1 picture frame @ 30 fps = 1600 samples).

Sonic DNA: Channel Seven (Throughborn) + Gesaffelstein / Perturbator /
Carpenter Brut / Kavinsky underground Berlin darksynth club.
  - Pure mono sub (<130 Hz) + snarling resonant saw Motor Bass + stereo Drive Wall
  - Real kick-triggered sidechain ducking across bass, drive, and brass buses
  - Dark F# Phrygian / chromatic horror-club harmony (F#m -> D -> G bII -> Fm/C#)
  - Seven distinct movements synced to cut.tsv (zero repetitive loops)
  - Dark low-passed concrete club plate reverb & filtered ping-pong tape delay
  - Clean studio master with lookahead peak control and M/S mono-sub crossover.

Exports:
  captures/local/crossfire/music.f32      (48 kHz stereo float32 bed for mix.py)
  captures/local/crossfire/Afterimage.wav (16-bit mastered standalone score)
"""
from __future__ import annotations
from functools import lru_cache
from pathlib import Path
import wave
import numpy as np

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[2] / 'captures/local/crossfire'
OUT.mkdir(parents=True, exist_ok=True)

HZ, STEP, FRAME = 48000, 4800, 1600
BARS = 56
N = STEP * BARS * 16  # 4,300,800 samples = 89.600s exact
rng = np.random.default_rng(861286)
tau = 2.0 * np.pi


def clock(seconds: float) -> np.ndarray:
    return np.arange(max(1, round(HZ * seconds)), dtype=np.float64) / HZ


def hz(note: float) -> float:
    return 440.0 * (2.0 ** ((note - 69.0) / 12.0))


def sine(p):
    return np.sin(tau * p)


def soft_saw(p):
    """Band-softened analog sawtooth (Channel-Seven style: warm grit, zero harsh digital aliasing)."""
    return np.arctan(6.0 * np.sin(tau * p) / (1.65 + 6.0 * (1.0 + np.cos(tau * p)))) * 1.05


def s(t, a: float, b: float):
    v = np.clip((t - a) / (b - a), 0.0, 1.0)
    return v * v * (3.0 - 2.0 * v)


def fade(t: np.ndarray, a: float, r: float) -> np.ndarray:
    return s(t, 0.0, max(1e-5, a)) * (1.0 - s(t, max(0.0, t[-1] - r), t[-1]))


def norm(x: np.ndarray, gain: float = 1.0) -> np.ndarray:
    return x * (gain / (1e-6 + float(np.max(np.abs(x)))))


def colour(x: np.ndarray, lo: float, hi: float, power: int = 3) -> np.ndarray:
    n = len(x)
    f = np.fft.rfftfreq(n, 1.0 / HZ)
    eq = 1.0 / np.sqrt(1.0 + (f / hi) ** (2 * power))
    if lo > 0:
        eq *= 1.0 / np.sqrt(1.0 + (lo / np.maximum(0.1, f)) ** (2 * power))
    shape = (-1,) + (1,) * (x.ndim - 1)
    return np.fft.irfft(np.fft.rfft(x, axis=0) * eq.reshape(shape), n=n, axis=0)


def noise(t: np.ndarray, lo: float = 0.0, hi: float = 15000.0) -> np.ndarray:
    z = colour(rng.normal(0.0, 1.0, len(t)), lo, hi, power=3)
    return z / max(1e-6, float(np.std(z)))


def add(bus: np.ndarray, sample: float, a: np.ndarray, gain: float = 1.0, pan: float = 0.0) -> None:
    j = int(round(sample))
    l, r = max(0, -j), min(len(a), len(bus) - j)
    if r <= l:
        return
    x = a[l:r]
    if x.ndim == 1:
        x = x[:, None]
    p = float(np.clip(pan, -0.95, 0.95))
    bus[j + l:j + r] += (x * (gain * np.sqrt([1.0 - p, 1.0 + p]))).astype(np.float32)


def put(bus: np.ndarray, step: float, a: np.ndarray, gain: float = 1.0, pan: float = 0.0) -> None:
    add(bus, round(step * STEP), a, gain, pan)


def empty() -> np.ndarray:
    return np.zeros((N, 2), dtype=np.float32)


def save(path: Path, x: np.ndarray) -> None:
    # TPDF dither to 16-bit stereo WAV
    dither = (rng.random(x.shape) - rng.random(x.shape)) / 32768.0
    pcm = np.rint(np.clip(x + dither, -1.0, 1.0) * 32767.0).astype('<i2')
    with wave.open(str(path), 'wb') as f:
        f.setparams((2, 2, HZ, len(x), 'NONE', ''))
        f.writeframes(pcm.tobytes())


# =============================================================================
# STUDIO INSTRUMENT SYNTHESIZERS
# =============================================================================

@lru_cache(maxsize=4)
def synth_kick(heavy: bool = True) -> np.ndarray:
    """Deep, punchy industrial-80s DMX/909 hybrid club kick with tight chest thump & crisp beater click."""
    t = clock(0.42)
    base_hz = 46.5 if heavy else 51.0
    p = base_hz * t + 2.45 * (1.0 - np.exp(-t / 0.026)) + 0.72 * (1.0 - np.exp(-t / 0.0022)) - 2.8 * t * t
    body = np.tanh(2.45 * sine(p)) * np.exp(-t * 9.8) + 0.55 * sine(p) * np.exp(-t * 7.2)
    punch = 0.38 * sine(2.0 * p + 0.12) * np.exp(-t * 36.0)
    click = 0.24 * noise(t, 2200, 7600) * np.exp(-t * 260.0)
    x = (body + punch + click) * fade(t, 0.0003, 0.085)
    return norm(colour(x, 28, 9500, power=2))


@lru_cache(maxsize=4)
def synth_snare(hard: bool = True) -> np.ndarray:
    """Fat 80s LinnDrum / Channel-Seven gated snare with chest crack + tight dark gated room tail."""
    t = clock(0.46)
    f = 182.0 * t + 1.15 * (1.0 - np.exp(-t / 0.011)) - 14.0 * t * t
    shell = 0.85 * sine(f) * np.exp(-t * 21.0) + 0.42 * sine(1.52 * f + 0.15) * np.exp(-t * 29.0)
    snap = noise(t, 950, 7400) * (0.62 * np.exp(-t * 16.0) + 0.34 * np.exp(-t * 88.0))
    # Layered micro-flammed handclap crack (classic 80s club punch!)
    clap = np.zeros_like(t)
    c_noise = noise(t, 750, 4200)
    for delay_s in (0.0, 0.009, 0.019, 0.029):
        u = np.maximum(0.0, t - delay_s)
        clap += 0.28 * c_noise * np.exp(-52.0 * u) * (t >= delay_s)
    dry = np.tanh((shell + snap + (0.65 if hard else 0.35) * clap) * 1.65)
    # Tight dark gated stereo room (210ms gate — zero airy hiss!)
    gate_env = np.interp(t, [0.0, 0.018, 0.055, 0.185, 0.225, 0.46], [0.0, 0.25, 1.0, 0.72, 0.0, 0.0])
    room_l = noise(t, 280, 3400) * gate_env * 0.28
    room_r = noise(t, 280, 3400) * gate_env * 0.28
    st = np.stack([dry + room_l, dry + room_r], axis=1)
    return norm(st * fade(t, 0.0004, 0.065)[:, None])


@lru_cache(maxsize=4)
def synth_clap() -> np.ndarray:
    """Crisp stereo 80s LinnDrum handclap for club offbeats and builds."""
    t = clock(0.28)
    out = []
    for _ in range(2):
        n = noise(t, 780, 4800)
        x = np.zeros_like(t)
        for d in (0.0, 0.011, 0.021, 0.032):
            u = np.maximum(0.0, t - d)
            x += n * np.exp(-46.0 * u) * (t >= d)
        x += 0.32 * n * np.exp(-15.0 * t)
        out.append(np.tanh(x * 1.35) * fade(t, 0.0006, 0.05))
    return norm(np.stack(out, axis=1))


@lru_cache(maxsize=2)
def synth_rim() -> np.ndarray:
    """Tight dark LinnDrum rimshot for stripped bunker breakdowns."""
    t = clock(0.11)
    x = 0.8 * sine(465.0 * t + 0.15 * np.exp(-t * 140)) * np.exp(-t * 62)
    x += 0.5 * sine(1680.0 * t) * np.exp(-t * 95) + 0.35 * noise(t, 900, 4600) * np.exp(-t * 110)
    return norm(np.tanh(x * 1.6) * fade(t, 0.0003, 0.02))


@lru_cache(maxsize=12)
def synth_hat(kind: str) -> np.ndarray:
    """Dark, crisp 909/LD metallic hats & crash — filtered so NEVER bright or airy."""
    if kind == 'closed':
        t, dec, lo, hi = clock(0.095), 54.0, 4800, 10800
    elif kind == 'open':
        t, dec, lo, hi = clock(0.32), 11.5, 4400, 10400
    else:  # crash
        t, dec, lo, hi = clock(1.95), 2.6, 2600, 9600
    metal = sum(sine(t * f) * sine(t * g) for f, g in [(5321, 1619), (3417, 2389), (4127, 2903), (6011, 1483)])
    x = (noise(t, lo, hi) + 0.19 * colour(metal, lo, hi, power=2)) * np.exp(-dec * t)
    return norm(x * fade(t, 0.0006, min(0.06, t[-1] * 0.35)))


@lru_cache(maxsize=16)
def synth_tom(note: int) -> np.ndarray:
    """Heavy, punchy 80s Oberheim DMX tom with dramatic pitch sweep."""
    t = clock(0.46)
    f0 = hz(note)
    p = f0 * t + (f0 * 0.72) * 0.048 * (1.0 - np.exp(-t / 0.048)) - 9.0 * t * t
    x = 0.92 * sine(p + 0.42 * sine(2.0 * p) * np.exp(-24.0 * t))
    x += 0.22 * noise(t, 1200, 4600) * np.exp(-58.0 * t)
    return norm(np.tanh(x * 1.78) * np.exp(-7.2 * t) * fade(t, 0.0008, 0.07))


@lru_cache(maxsize=512)
def synth_motor(note: int, span_steps: float, accent: bool, bright_level: int = 1) -> tuple[np.ndarray, np.ndarray]:
    """Channel-Seven style dark 16th-note Motor Bass: returns (pure_sub, resonant_saw_growl).

    bright_level: 0=brooding dark, 1=standard dark club, 2=rising chase acid, 3=climax snarl.
    """
    dur = max(0.115, span_steps * 0.10 + 0.025)
    t = clock(dur)
    f0 = hz(note)
    p = f0 * t + 0.048 * (1.0 - np.exp(-t / 0.0020))
    e = fade(t, 0.0018, min(0.036, dur * 0.30))

    # Pure mono fundamental sub (clean 40..75 Hz weight — never muddy!)
    sub_note = note if note <= 36 else note - 12
    sub_f = hz(sub_note)
    ps = sub_f * t + 0.035 * (1.0 - np.exp(-t / 0.0020))
    sub = sine(ps) * e * (0.72 + 0.28 * np.exp(-13.0 * t))

    # Snarling resonant low-pass sawtooth motor (upper harmonics sculpted dynamically!)
    cut_lo = (165.0, 225.0, 340.0, 290.0)[bright_level]
    cut_hi = (780.0, 1420.0, 2350.0, 1950.0)[bright_level] * (1.28 if accent else 0.72)
    decay_k = 15.0 if accent else 26.0
    cut = cut_lo + cut_hi * np.exp(-decay_k * t)

    y = np.zeros_like(t)
    max_h = min(28, int(9000.0 / max(40.0, f0)))
    for h in range(1, max_h + 1):
        a = (h * f0) / cut
        # 4-pole resonant analog low-pass response!
        g = 1.0 / (1.0 + a ** 4.5) + 0.46 * np.exp(-16.0 * (a - 1.0) ** 2)
        osc = sine(p * h) + 0.72 * sine(p * (h * 1.0075) + 0.11 * h)
        y += osc * g / h
    growl = np.tanh(y * 1.98 + 0.26 * sine(2.0 * p))
    growl = colour(growl, 72.0, 3800.0, power=2) * e * (0.48 + 0.56 * np.exp(-15.0 * t))
    return norm(sub), norm(growl)


@lru_cache(maxsize=64)
def synth_drive_wall(note: int, bars: float) -> np.ndarray:
    """Wide stereo distorted analog saw wall (Channel-Seven 'teeth') for massive drops & climaxes."""
    t = clock(bars * 1.60)
    f0 = hz(note)
    p = f0 * t + 0.0022 * np.sin(16.0 * t)
    mod = 0.07 * np.sin(18.0 * t) + 0.28
    out = []
    for side in (-1.0, 1.0):
        q = p * (1.0 + side * 0.0085) + (0.0 if side < 0 else 0.23)
        osc = 0.68 * soft_saw(q) + 0.62 * soft_saw(2.0 * q + mod) + 0.28 * soft_saw(3.0 * q)
        w = np.tanh(osc * 2.45)
        w = colour(w, 130.0, 2150.0, power=3)
        out.append(w)
    st = np.stack(out, axis=1) * fade(t, 0.025, 0.14)[:, None]
    return norm(st)


@lru_cache(maxsize=64)
def synth_horror_brass(notes: tuple[int, ...], span_steps: float, dark: bool = False, drop: float = 0.03) -> np.ndarray:
    """Heavy, menacing, detuned low-mid Blade Runner / Channel-Seven horror brass slab."""
    dur = span_steps * 0.10 + 0.34
    t = clock(dur)
    u = t / dur
    env_a = fade(t, 0.042 if not dark else 0.12, 0.32)
    edge = np.interp(t, [0.0, 0.055, 0.24, 0.65, 1.8], [0.22, 1.0, 0.66, 0.34, 0.16])
    out = [np.zeros_like(t), np.zeros_like(t)]
    for i, n in enumerate(notes):
        f0 = hz(n)
        for ch, side in enumerate((-1.0, 1.0)):
            det = side * (0.0042 + 0.0014 * i)
            p = f0 * (1.0 + det) * (t - drop * t * (u ** 3) * 0.25 + 0.00045 * np.sin(14.0 * t + i)) + 0.17 * i + 0.31 * ch
            w = 0.45 * sine(p + 0.72 * edge * sine(2.0 * p))
            w += 0.42 * soft_saw(p * 1.003) + 0.38 * soft_saw(p * 0.996 + 0.21)
            if not dark:
                w += 0.22 * edge * soft_saw(2.0 * p)
            out[ch] += w / np.sqrt(len(notes))
    st = np.stack(out, axis=1)
    st = np.tanh(st * 1.45)
    st = colour(st, 125.0, 1850.0 if dark else 3100.0, power=3)
    return norm(st * (env_a * (0.72 + 0.28 * edge))[:, None])


@lru_cache(maxsize=128)
def synth_pendulum(note: int, life: float = 0.38) -> np.ndarray:
    """Cold, dark metallic FM/glass pluck (Channel-Seven 'glass') — sharp & hypnotic, zero airy mud."""
    t = clock(life)
    p = hz(note) * (t + 0.00030 * np.sin(24.0 * t))
    mod = (0.32 + 1.25 * np.exp(-32.0 * t)) * sine(2.012 * p)
    x = sine(p + mod) + 0.28 * sine(2.008 * p + 0.28 * sine(4.99 * p)) + 0.12 * sine(4.98 * p)
    x = colour(x, 260.0, 4800.0, power=2)
    return norm(x * fade(t, 0.0016, 0.06) * np.exp(-t * 5.8 / life))


@lru_cache(maxsize=128)
def synth_cry_lead(note: int, span_steps: float, from_note: int | None = None, grit: float = 1.0) -> np.ndarray:
    """Lush, menacing Prophet/Oberheim unison portamento darksynth lead (zero buzzy kazoo harshness)."""
    dur = span_steps * 0.10 + 0.22
    t = clock(dur)
    lean = 0.0 if from_note is None else float(from_note - note)
    pitch_curve = hz(note + lean * np.exp(-t / 0.052) + 0.11 * np.sin(27.0 * t) * np.minimum(1.0, 2.4 * t))
    p = np.cumsum(pitch_curve) / HZ
    # Warm dynamic analog filter contour: bright biting attack settling into dark velvety brass-saw!
    env_flt = 0.35 + 0.65 * np.exp(-t * 4.8)
    out = []
    for side in (-1.0, 1.0):
        # 4-voice wide analog unison detune
        w = np.zeros_like(t)
        for d_i, det in enumerate((-0.0085, -0.0028, 0.0031, 0.0088)):
            q = p * (1.0 + det * side) + 0.19 * d_i
            w += 0.26 * soft_saw(q)
        # Warm analog body + sub-octave weight (no harsh square buzz!)
        w += 0.34 * sine(p + 0.38 * env_flt * sine(2.0 * p)) + 0.24 * sine(0.5 * p)
        # Warm nonlinear console drive (clean, thick, never over-clipped!)
        w = np.tanh(w * (1.32 * grit))
        # Dynamic dark-warm tilt: blend bright body on attack with velvety low-pass tail
        w_dark = colour(w, 165.0, 1550.0, power=3)
        w_bite = colour(w, 220.0, 3400.0, power=3)
        out.append(w_dark * 0.65 + w_bite * (0.45 * env_flt))
    st = np.stack(out, axis=1)
    return norm(st * ((0.78 + 0.22 * np.exp(-t * 5.0)) * fade(t, 0.014, 0.18))[:, None])


@lru_cache(maxsize=16)
def synth_piston(note: int) -> np.ndarray:
    """Heavy industrial metallic piston strike for Workbench electro stomp (from turntables/score.py)."""
    t = clock(0.32)
    p = hz(note) * (t + 0.032 * (1.0 - np.exp(-t / 0.018)))
    x = 0.65 * sine(p + 1.75 * sine(2.08 * p) * np.exp(-6.5 * t)) + 0.58 * soft_saw(1.011 * p)
    x += 0.24 * noise(t, 200, 3200) * np.exp(-44.0 * t)
    return norm(colour(np.tanh(x * 1.65) * np.exp(-8.5 * t) * fade(t, 0.003, 0.06), 110, 3200, power=2))


@lru_cache(maxsize=16)
def synth_horn(note: int, seconds: float = 2.2) -> np.ndarray:
    """Ripped abyssal low brass horn (The-Last-Broadcast style) for cold open & Kiln Ox Boss Card."""
    t = clock(seconds)
    u = t / seconds
    out = []
    for side in (-1.0, 1.0):
        p = hz(note) * (1.0 + side * 0.0042) * (t + 0.008 * np.exp(-28.0 * t) - 0.045 * t * u)
        strength = (0.55 + 0.45 * s(t, 0.0, 0.12)) * np.exp(-2.1 * u)
        w = 0.55 * soft_saw(p) + 0.45 * soft_saw(2.0 * p + 0.11 * side) + 0.30 * sine(p)
        w = np.tanh(2.1 * w + 0.06 * noise(t, 65, 950)) * strength * fade(t, 0.045, 0.38)
        out.append(colour(w, 42, 1650, power=3))
    return norm(np.stack(out, axis=1))


def synth_riser(seconds: float) -> np.ndarray:
    """Dark industrial filtered noise + pitch-climbing synth riser before big drops."""
    t = clock(seconds)
    u = t / seconds
    w = noise(t, 180, 4200) * 0.55 + noise(t, 65, 650) * 0.45
    sweep_f = 95.0 * (2.0 ** (2.6 * u * u))
    p = np.cumsum(sweep_f) / HZ
    tone = 0.42 * soft_saw(p) + 0.32 * soft_saw(p * 1.007)
    st = np.stack([w + tone, np.roll(w, 190) + tone], axis=1)
    return norm(colour(st, 90, 4800, power=2) * (u ** 2.1 * fade(t, 0.08, 0.02))[:, None])


def synth_sub_drop(note: int = 30, seconds: float = 1.8) -> np.ndarray:
    """Massive dark sub-bass pitch drop on major impacts & finale."""
    t = clock(seconds)
    f0 = hz(note)
    p = f0 * t + 36.0 * 0.024 * (1.0 - np.exp(-t / 0.024)) - 5.2 * t * t
    x = np.tanh(1.65 * sine(p)) * np.exp(-1.75 * t) * fade(t, 0.004, 0.22)
    return norm(x)


# =============================================================================
# STUDIO FX: DARK CONCRETE PLATE REVERB & FILTERED PING-PONG DELAY
# =============================================================================

def dark_delay(x: np.ndarray, seconds: float, returns: list[float]) -> np.ndarray:
    """Filtered stereo ping-pong tape delay (zero muddy sub, zero bright shrillness)."""
    src = colour(x, 280.0, 2650.0, power=2).astype(np.float32)
    out = x.copy()
    for i, g in enumerate(returns):
        lag = round(seconds * (i + 1) * HZ)
        if lag < len(x):
            out[lag:] += src[:-lag, ::(-1 if i % 2 == 0 else 1)] * g
    return out


def plate(x: np.ndarray, seconds: float = 1.05, hi: float = 3400.0) -> np.ndarray:
    """Dark concrete underground club plate reverb (zero bass mud, zero bright airy shimmer)."""
    t = clock(seconds)
    out = empty()
    length = 262144
    advance = length - len(t)
    for ch in range(2):
        kernel = noise(t, 220.0, hi) * s(t, 0.0, 0.022) * np.exp(-5.8 * t / seconds) * fade(t, 0.004, 0.09)
        kernel /= max(1e-6, float(np.sqrt(np.sum(kernel ** 2))))
        k = np.fft.rfft(kernel, n=length)
        for j in range(0, len(x), advance):
            v = x[j:j + advance, ch] * 0.72 + x[j:j + advance, 1 - ch] * 0.28
            seg = np.fft.irfft(np.fft.rfft(v, n=length) * k)[:len(out[j:j + length])]
            out[j:j + length, ch] += seg.astype(np.float32)
    return out


# =============================================================================
# COMPOSITION & STUDIO MIX (56 BARS = 89.600s LOCKED TO cut.tsv)
# =============================================================================

def music() -> np.ndarray:
    drums, sub_bus, bass_bus, drive_bus, brass_bus, seq_bus, lead_bus, fx_bus = (empty() for _ in range(8))

    k_heavy, k_tight = synth_kick(True), synth_kick(False)
    sn_hard, sn_soft = synth_snare(True), synth_snare(False)
    clap_s, rim_s = synth_clap(), synth_rim()
    hat_c, hat_o, crash_s = synth_hat('closed'), synth_hat('open'), synth_hat('crash')

    # Real kick-triggered sidechain ducking envelope (makes bass, drive & brass PUMP!)
    pump = np.ones(N, dtype=np.float32)

    def kick_hit(step: float, gain: float = 1.0, heavy: bool = True, duck_depth: float = 0.74):
        put(drums, step, k_heavy if heavy else k_tight, gain * 0.94)
        t = clock(0.24)
        j = int(round(step * STEP))
        if 0 <= j < N:
            seg = pump[j:j + len(t)]
            curve = (1.0 - duck_depth * np.exp(-13.5 * t) * s(t, 0.0, 0.004))[:len(seg)]
            seg[:] = np.minimum(seg, curve.astype(np.float32))

    def tom_roll(start_step: float, power: float = 1.0):
        """Dramatic descending stereo 80s DMX tom cascade (8 steps = 2 beats)."""
        for off, note, g, pan in [
            (0.0, 52, 0.44,  0.56),
            (1.0, 49, 0.46,  0.34),
            (2.0, 46, 0.52,  0.08),
            (4.0, 42, 0.58, -0.18),
            (5.0, 39, 0.46, -0.38),
            (6.0, 35, 0.68, -0.58),
        ]:
            put(drums, start_step + off, synth_tom(note), g * power, pan)

    def add_motor_bar(q: int, root: int, next_root: int | None, bar_idx: int,
                      bright: int = 1, gain: float = 1.0, phryg: bool = True, skip_steps=()):
        """Channel-Seven 16th-note relentless Motor Bass (separate mono sub + snarling saw)."""
        for j in range(16):
            if j in skip_steps:
                continue
            n = root
            octave_jump = j in (3, 6, 9, 13)
            if octave_jump:
                n += 12
            elif j == 11 and bar_idx % 2 == 0:
                n += 7
            elif phryg and j == 14 and bar_idx % 2 == 1 and root in (30, 28):
                n += 1  # Evil Phrygian half-step (F# -> G)!
            elif next_root is not None and j == 15 and bar_idx % 2 == 1:
                n = next_root - 1 if abs((next_root - 1) - root) <= 5 else root
            accent = j % 4 in (0, 2)
            sub_w, growl_w = synth_motor(n, 1.0, accent, bright)
            sub_g = (0.34 if not octave_jump else 0.14) * gain
            grw_g = (0.46 if accent else 0.34) * gain
            put(sub_bus, q + j, sub_w, sub_g, 0.0)
            put(bass_bus, q + j, growl_w, grw_g, 0.0)

    # Dark Channel-Seven Horror Brass voicings (exact common-tone A on F chord: 41,48,53,57!)
    BRASS = {
        30: (42, 49, 54, 57),  # F#m (F#2, C#3, F#3, A3)
        26: (38, 45, 50, 54),  # D   (D2,  A2,  D3,  F#3)
        31: (43, 50, 55, 59),  # G   (G2,  D3,  G3,  B3 — Phrygian bII!)
        29: (41, 48, 53, 57),  # F   (F2,  C3,  F3,  A3 — Channel-Seven chromatic dark drop w/ common-tone A!)
        25: (37, 44, 49, 53),  # C#  (C#2, G#2, C#3, F3 — dark harmonic-minor V pull!)
        28: (40, 47, 52, 55),  # Em  (E2,  B2,  E3,  G3 — dark minor!)
        23: (47, 50, 54, 59),  # Bm  (B2,  D3,  F#3, B3)
    }

    def add_brass(q: int, root: int, span_steps: float = 11.5, gain: float = 0.42,
                  dark: bool = False, drop: float = 0.032, rehit: bool = False):
        put(brass_bus, q, synth_horror_brass(BRASS[root], span_steps, dark=dark, drop=drop), gain, 0.0)
        if rehit:
            put(brass_bus, q + 10, synth_horror_brass(BRASS[root], 5.0, dark=dark, drop=0.01), gain * 0.78, 0.0)

    def add_pendulum(q: int, root: int, bar_idx: int, gain: float = 0.28, high: bool = False):
        """Channel-Seven cold metallic Phrygian pendulum: [F#, C#, F#, G, F#, C#, A, G]."""
        shift = 12 if high else 0
        if root == 29:    # F (common-tone A!)
            seq = (53, 60, 65, 69, 67, 65, 60, 57)
        elif root == 25:  # C#
            seq = (49, 56, 61, 62, 61, 56, 53, 56)
        else:             # F# Phrygian pendulum!
            seq = ((54, 61, 66, 67, 66, 61, 57, 55) if bar_idx % 2 == 0
                   else (54, 61, 66, 69, 67, 66, 61, 55))
        pans = (-0.34, 0.36, -0.44, 0.28)
        for j in range(8):
            g = gain * (1.0 if j % 2 == 0 else 0.76)
            put(seq_bus, q + j * 2, synth_pendulum(seq[j] + shift, 0.36), g, pans[j % 4])

    def add_club_drums(q: int, bar_idx: int, density: int = 2, is_fill: bool = False):
        """Punchy dark 80s club drums (syncopated Channel-Seven ghost kicks, gated snare+clap, crisp hats)."""
        if is_fill:
            kick_hit(q, 0.98)
            kick_hit(q + 4, 0.90)
            put(drums, q + 4, sn_hard, 0.84, -0.03)
            put(drums, q + 4, clap_s, 0.36, 0.05)
            for s_i in range(8):
                if s_i % 4 == 2:
                    put(drums, q + s_i, hat_o, 0.22, -0.22)
                elif s_i % 2 == 0:
                    put(drums, q + s_i, hat_c, 0.13, 0.20)
            return

        # 4-on-the-floor heavy kick + Channel-Seven syncopated push kicks
        for off in (0, 4, 8, 12):
            kick_hit(q + off, 1.0 if density >= 2 else 0.92, heavy=True)
        if density >= 2 and bar_idx % 2 == 1:
            kick_hit(q + 10, 0.66, heavy=False, duck_depth=0.45)
        if density >= 3 and bar_idx % 2 == 0:
            kick_hit(q + 14, 0.64, heavy=False, duck_depth=0.42)

        # Gated snare + layered stereo clap on 2 & 4
        if density >= 1:
            for off in (4, 12):
                put(drums, q + off, sn_hard if density >= 2 else sn_soft, 0.86 if off == 4 else 0.80, -0.03)
                put(drums, q + off, clap_s, 0.38 if density >= 2 else 0.24, 0.06)
        if density >= 3 and bar_idx % 2 == 1:
            put(drums, q + 15, sn_soft, 0.24, 0.30)

        # Dark crisp 16th club hats (offbeat 909 open hat is the heartbeat!)
        for s_i in range(16):
            if s_i % 4 == 2:
                put(drums, q + s_i, hat_o, 0.24 if density >= 2 else 0.18, -0.24 if bar_idx % 2 == 0 else 0.24)
            elif s_i % 2 == 0 or density >= 2:
                v = 0.14 if s_i % 4 == 0 else 0.075
                put(drums, q + s_i + (0.04 if s_i % 2 else 0.0), hat_c, v * rng.uniform(0.85, 1.15), 0.26 * (-1) ** s_i)

    def add_lead_phrase(notes: list[tuple[float, int, float, int | None]], gain: float = 0.44, grit: float = 1.0):
        """Place a searing MONO portamento Cry Lead phrase (step, midi, span_steps, glide_from)."""
        for step, n, span, frm in notes:
            put(lead_bus, step, synth_cry_lead(n, span, frm, grit=grit), gain, -0.04)

    # =========================================================================
    # ACT 1: UNDERTIDE COLD OPEN -> CROSSFIRE GLITCH DROP -> FIELD ATLAS -> LAMPLIGHTER
    # (Bars 0..8, steps 0..144, beats 0..36)
    # =========================================================================
    # Bar 0 (steps 0..16): Ominous Last-Broadcast cold open -> HARD BLACKOUT steps 14..20!
    put(brass_bus, 0, synth_horn(30, 1.45), 0.56, 0.0)
    add_brass(0, 30, span_steps=12.5, gain=0.40, dark=True)
    for stp in (0, 4, 8, 12):
        kick_hit(stp, 0.94)
        sub_w, grw_w = synth_motor(30 if stp < 12 else 31, 2.2, True, 0)
        put(sub_bus, stp, sub_w, 0.40)
        put(bass_bus, stp, grw_w, 0.46)
    for j, n in enumerate((54, 61, 66, 67, 66, 61, 55)):
        put(seq_bus, j * 2, synth_pendulum(n, 0.40), 0.26, -0.25 + 0.08 * j)

    # Step 20 (Frame 60 — CROSSFIRE GLITCH DROP!): Monstrous slam -> immediate dark club motor!
    put(drums, 20, crash_s, 0.34, -0.15)
    put(fx_bus, 20, synth_sub_drop(30, 1.2), 0.52)
    kick_hit(20, 1.05)
    put(drums, 20, sn_hard, 0.92, 0.0)
    put(drums, 20, clap_s, 0.44, 0.0)
    add_brass(20, 30, span_steps=12.0, gain=0.46)
    add_brass(32, 31, span_steps=14.0, gain=0.42)
    for stp in (24, 28, 32, 36, 40, 44):
        kick_hit(stp, 0.95)
    for stp in (28, 36, 44):
        put(drums, stp, sn_hard, 0.82, -0.03)
        put(drums, stp, clap_s, 0.36, 0.05)
    for s_i in range(24, 48):
        if s_i % 4 == 2:
            put(drums, s_i, hat_o, 0.21, -0.22)
        elif s_i % 2 == 0:
            put(drums, s_i, hat_c, 0.12, 0.24)
    # Rolling 16th motor bass right out of the drop (F# -> G Phrygian menace!)
    for s_i in range(20, 48):
        root = 30 if s_i < 32 else 31
        j = (s_i - 20) % 16
        n = root + (12 if j in (3, 6, 9, 13) else (7 if j == 11 else 0))
        sub_w, grw_w = synth_motor(n, 1.0, j % 4 in (0, 2), 1)
        put(sub_bus, s_i, sub_w, 0.34 if j not in (3, 6, 9, 13) else 0.14)
        put(bass_bus, s_i, grw_w, 0.46 if j % 4 in (0, 2) else 0.34)

    # Bars 3..6 (steps 48..112 — Field Atlas -> Ice Docks Approach): F#m -> D -> G -> Fm
    # Cold Pendulum drives relentlessly (Lead SILENT!)
    act1_prog = [(30, 26), (26, 31), (31, 29), (29, 30)]
    for idx, (r, nr) in enumerate(act1_prog):
        bar = 3 + idx
        q = bar * 16
        is_fill = (bar == 6)
        if bar == 3:
            put(drums, q, crash_s, 0.28, 0.18)
        add_club_drums(q, idx, density=2, is_fill=is_fill)
        add_motor_bar(q, r, nr, idx, bright=1, gain=1.0)
        add_brass(q, r, span_steps=11.0, gain=0.38)
        add_pendulum(q, r, idx, gain=0.28, high=False)
        if is_fill:
            put(fx_bus, q + 8, synth_riser(0.80), 0.22)
            tom_roll(q + 8, 1.0)

    # Bars 7..8 (steps 112..144 — LAMPLIGHTER REVEAL & CARD!): F#m -> D — Cry Lead Theme A!
    for idx, (r, nr) in enumerate([(30, 26), (26, 30)]):
        bar = 7 + idx
        q = bar * 16
        if bar == 7:
            put(drums, q, crash_s, 0.36, -0.20)
            put(fx_bus, q, synth_sub_drop(30, 1.0), 0.42)
        add_club_drums(q, idx, density=3)
        add_motor_bar(q, r, nr, idx, bright=2, gain=1.05)
        put(drive_bus, q, synth_drive_wall(r, 0.96), 0.30)
        add_brass(q, r, span_steps=12.0, gain=0.44, rehit=True)

    # HOOK #1 (Lamplighter swaggering Phrygian Cry Lead — steps 112..144!)
    add_lead_phrase([
        (112.0, 66, 5.5, 61), (118.0, 67, 2.0, None), (120.0, 66, 3.8, 67), (124.0, 61, 3.8, 66),
        (130.0, 64, 2.0, None), (132.0, 62, 3.8, 64), (136.0, 61, 7.2, 62),
    ], gain=0.39, grit=1.0)

    # =========================================================================
    # ACT 2: WORKBENCH (GESAFFELSTEIN INDUSTRIAL STOMP) + 4x RELOAD BREAKDOWN
    # (Bars 9..13, steps 144..224, beats 36..56)
    # =========================================================================
    # Bars 9..11 (steps 144..192 — Workbench & Exploded View): Cold mechanical stomp (F#m -> G -> Em)
    for idx, r in enumerate([30, 31, 28]):
        bar = 9 + idx
        q = bar * 16
        if bar == 9:
            put(drums, q, crash_s, 0.30, 0.20)
        add_club_drums(q, idx, density=2)
        # Mechanical Gesaffelstein syncopated stomp bass + iron piston strikes!
        stomp_steps = [(0, 0, 1.4, True), (2, 0, 0.9, False), (3, 12, 1.0, True),
                       (5, 0, 0.9, False), (6, 7, 1.4, True), (8, 0, 1.4, True),
                       (10, 12, 1.0, True), (12, 0, 1.2, False), (14, 7, 1.5, True)]
        for off, semi, sp, acc in stomp_steps:
            sub_w, grw_w = synth_motor(r + semi, sp, acc, 1)
            put(sub_bus, q + off, sub_w, 0.36 if semi == 0 else 0.14)
            put(bass_bus, q + off, grw_w, 0.48 if acc else 0.36)
        for p_i, p_off in enumerate((0, 4, 10, 13)):
            put(drums, q + p_off, synth_piston(r + 12 + (7 if p_i == 2 else 0)), 0.34, 0.28 * (-1) ** p_i)
        add_brass(q, r, span_steps=9.0, gain=0.34, dark=True)
        if bar >= 10:
            add_pendulum(q, r, idx, gain=0.28, high=False)

    # Bars 12..13 (steps 192..224 — 4x Reload Flurry): Stripped dark bunker breakdown (F#m -> C#)
    for idx, r in enumerate([30, 25]):
        bar = 12 + idx
        q = bar * 16
        kick_hit(q, 0.88)
        kick_hit(q + 8, 0.84)
        put(drums, q + 4, rim_s, 0.38, -0.22)
        if bar == 12:
            put(drums, q + 12, rim_s, 0.38, 0.22)
        sub_w, grw_w = synth_motor(r, 6.0, True, 0)
        put(sub_bus, q, sub_w, 0.36)
        put(bass_bus, q, grw_w, 0.34)
        put(sub_bus, q + 8, sub_w, 0.34)
        add_brass(q, r, span_steps=14.0, gain=0.38, dark=True)
        if bar == 13:
            put(fx_bus, q, synth_riser(1.60), 0.30)
            for k_i, off in enumerate((0, 2, 4, 6)):
                put(drums, q + off, sn_hard, 0.48 + 0.10 * k_i, 0.0)
                put(drums, q + off, clap_s, 0.26 + 0.05 * k_i, 0.0)
            tom_roll(q + 8, 1.08)

    # =========================================================================
    # ACT 3: DROP #1 — ICE DOCKS DARK CLUB FIREFIGHT + VESPER LOOT
    # (Bars 14..21, steps 224..352, beats 56..88)
    # Channel-Seven Dark Progression: F#m -> D -> G -> Fm | F#m -> D -> [Loot:] G -> C#
    # =========================================================================
    act3_prog = [
        (30, 26), (26, 31), (31, 29), (29, 30),
        (30, 26), (26, 31),
        (31, 25), (25, 30),  # Bars 20..21: Vesper Loot half-time!
    ]
    for idx, (r, nr) in enumerate(act3_prog):
        bar = 14 + idx
        q = bar * 16
        loot_zone = (bar >= 20)
        if bar in (14, 18):
            put(drums, q, crash_s, 0.38, -0.22)
            put(fx_bus, q, synth_sub_drop(r, 1.1), 0.42)

        if not loot_zone:
            add_club_drums(q, idx, density=3)
            add_motor_bar(q, r, nr, idx, bright=2, gain=1.06)
            put(drive_bus, q, synth_drive_wall(r, 0.96), 0.32)
            add_brass(q, r, span_steps=12.0, gain=0.44, rehit=(idx % 2 == 0))
        else:
            # Slick dark half-time club pocket for Vesper drag-and-drop!
            is_fill = (bar == 21)
            kick_hit(q, 0.92)
            if not is_fill:
                kick_hit(q + 6, 0.72, heavy=False, duck_depth=0.48)
                put(drums, q + 8, sn_hard, 0.84, -0.02)
                put(drums, q + 8, clap_s, 0.34, 0.06)
            else:
                put(fx_bus, q + 8, synth_riser(0.80), 0.24)
                tom_roll(q + 8, 1.0)
            for s_i in range(0, 8 if is_fill else 16, 2):
                if s_i % 4 == 2:
                    put(drums, q + s_i, hat_o, 0.18, -0.22)
                else:
                    put(drums, q + s_i, hat_c, 0.11, 0.20)
            for off, semi, sp in ((0, 0, 5.0), (6, 12, 1.5), (8, 0, 5.0)):
                sub_w, grw_w = synth_motor(r + semi, sp, True, 0)
                put(sub_bus, q + off, sub_w, 0.34 if semi == 0 else 0.12)
                put(bass_bus, q + off, grw_w, 0.40)
            add_brass(q, r, span_steps=13.0, gain=0.36, dark=True)
            add_pendulum(q, r, idx, gain=0.25, high=False)

    # HOOK #2 (Ice Docks Firefight — fierce, dark Channel-Seven Phrygian Cry Lead, steps 224..320!)
    add_lead_phrase([
        # Bars 14..15 (F#m -> D)
        (224.0, 66, 5.5, 61), (230.0, 67, 2.0, None), (232.0, 66, 3.8, 67), (236.0, 61, 3.8, 66),
        (242.0, 64, 2.0, None), (244.0, 62, 3.8, 64), (248.0, 61, 7.2, 62),
        # Bars 16..17 (G -> F chromatic horror drop w/ silky common-tone A!)
        (256.0, 67, 5.5, 62), (262.0, 66, 2.0, None), (264.0, 62, 3.8, 66), (268.0, 67, 3.8, 62),
        (272.0, 65, 5.5, 67), (278.0, 64, 2.0, None), (280.0, 60, 3.8, 64), (284.0, 57, 3.8, 60),
        # Bars 18..19 (F#m -> D soaring dark answer!)
        (288.0, 69, 5.5, 66), (294.0, 67, 2.0, None), (296.0, 66, 3.8, 67), (300.0, 61, 3.8, 66),
        (306.0, 62, 2.0, None), (308.0, 61, 3.8, 62), (312.0, 57, 7.2, 61),
    ], gain=0.40, grit=1.02)

    # =========================================================================
    # ACT 4: SPINDLE WORKS RISING ACID CHASE -> KILN OX BOSS CARD
    # (Bars 22..27, steps 352..448, beats 88..112)
    # =========================================================================
    # Bars 22..25 (steps 352..416): Relentless dark pursuit with rising filter brightness!
    # F#m -> D -> G -> C# (Cold Pendulum climbs in tension, Lead SILENT!)
    chase_prog = [(30, 26), (26, 31), (31, 25), (25, 30)]
    for idx, (r, nr) in enumerate(chase_prog):
        bar = 22 + idx
        q = bar * 16
        is_fill = (bar == 25)
        if bar == 22:
            put(drums, q, crash_s, 0.34, 0.22)
        add_club_drums(q, idx, density=3, is_fill=is_fill)
        add_motor_bar(q, r, nr, idx, bright=min(3, 1 + idx), gain=1.06,
                      skip_steps=(12, 13, 14, 15) if is_fill else ())
        put(drive_bus, q, synth_drive_wall(r, 0.72 if is_fill else 0.96), 0.22 + 0.04 * idx)
        add_brass(q, r, span_steps=12.0, gain=0.38 + 0.03 * idx)
        add_pendulum(q, r, idx, gain=0.28 + 0.025 * idx, high=(idx >= 2))
        if is_fill:
            put(fx_bus, q + 8, synth_riser(0.80), 0.36)
            for k_i, off in enumerate((8, 9, 10, 11)):
                put(drums, q + off, sn_hard, 0.72 + 0.08 * k_i, 0.0)
            for off, note, pan in ((12, 46, 0.35), (13, 42, 0.10), (14, 38, -0.22), (15, 33, -0.50)):
                put(drums, q + off, synth_tom(note), 0.66, pan)

    # Bars 26..27 (steps 416..448 — KILN OX TARANTINO BOSS CARD!!): Monstrous F#m -> G bII horror horns!
    put(drums, 416, crash_s, 0.42, -0.15)
    put(fx_bus, 416, synth_sub_drop(30, 1.7), 0.62)
    put(brass_bus, 416, synth_horn(30, 2.2), 0.62, 0.0)
    kick_hit(416, 1.10)
    put(drums, 416, sn_hard, 1.00, 0.0)
    put(drums, 416, clap_s, 0.50, 0.0)
    add_brass(416, 30, span_steps=14.0, gain=0.52, drop=0.05)

    kick_hit(426, 0.96)
    put(drums, 426, sn_hard, 0.86, 0.0)
    sub_w, grw_w = synth_motor(31, 5.0, True, 2)
    put(sub_bus, 426, sub_w, 0.44)
    put(bass_bus, 426, grw_w, 0.52)

    kick_hit(432, 1.02)
    put(drums, 432, sn_hard, 0.90, 0.0)
    put(brass_bus, 432, synth_horn(31, 1.4), 0.56, 0.0)
    add_brass(432, 31, span_steps=12.0, gain=0.48, drop=0.05)
    tom_roll(440, 1.05)

    # =========================================================================
    # ACT 5: AERIAL SPLIT & BUNKER BREAKDOWN -> MASSIVE BUILDUP
    # (Bars 28..35, steps 448..576, beats 112..144)
    # =========================================================================
    # Bar 28 (steps 448..464): Aerial dive impact
    put(drums, 448, crash_s, 0.36, 0.20)
    kick_hit(448, 1.00)
    kick_hit(456, 0.88)
    put(drums, 456, sn_hard, 0.82, 0.0)
    sub_w, grw_w = synth_motor(30, 7.0, True, 0)
    put(sub_bus, 448, sub_w, 0.40)
    put(bass_bus, 448, grw_w, 0.42)
    add_brass(448, 30, span_steps=13.0, gain=0.42, dark=True)

    # Bars 29..32 (steps 464..528): Claustrophobic dark Berlin bunker pulse (F#m -> F#m -> Em -> G)
    for idx, r in enumerate([30, 30, 28, 31]):
        bar = 29 + idx
        q = bar * 16
        kick_hit(q, 0.82, duck_depth=0.50)
        kick_hit(q + 8, 0.78, duck_depth=0.50)
        put(drums, q + 4, rim_s, 0.34, -0.26)
        put(drums, q + 12, rim_s, 0.34, 0.26)
        sub_w, grw_w = synth_motor(r, 5.5, False, 0)
        put(sub_bus, q, sub_w, 0.32)
        put(bass_bus, q, grw_w, 0.28)
        put(sub_bus, q + 8, sub_w, 0.28)
        add_brass(q, r, span_steps=14.0, gain=0.34, dark=True)
        # Eerie cold pendulum pings echoing through the warehouse
        put(seq_bus, q + 2, synth_pendulum(66 if r != 31 else 67, 0.48), 0.26, -0.36)
        put(seq_bus, q + 10, synth_pendulum(61 if r != 31 else 62, 0.48), 0.22, 0.36)

    # Bars 33..35 (steps 528..576): THE BIGGEST CLUB BUILDUP INTO DROP #2! (D -> G -> C#)
    put(fx_bus, 544, synth_riser(3.20), 0.42)
    for idx, (r, nr) in enumerate([(26, 31), (31, 25), (25, 30)]):
        bar = 33 + idx
        q = bar * 16
        is_last = (bar == 35)
        add_club_drums(q, idx, density=2, is_fill=is_last)
        add_motor_bar(q, r, nr, idx, bright=1 + idx, gain=0.98 + 0.05 * idx,
                      skip_steps=(12, 13, 14, 15) if is_last else ())
        add_brass(q, r, span_steps=13.0, gain=0.38 + 0.05 * idx)
        add_pendulum(q, r, idx, gain=0.28 + 0.03 * idx, high=(idx >= 1))
        if bar == 34:
            for k_i in range(8):
                put(drums, q + k_i * 2, sn_hard, 0.46 + 0.06 * k_i, 0.0)
                put(drums, q + k_i * 2, clap_s, 0.24 + 0.03 * k_i, 0.0)
        elif bar == 35:
            for k_i in range(8):
                put(drums, q + k_i, sn_hard, 0.62 + 0.05 * k_i, 0.0)
                put(drums, q + k_i, clap_s, 0.32 + 0.02 * k_i, 0.0)
            tom_roll(q + 8, 1.15)

    # =========================================================================
    # ACT 6: DROP #2 — BLOOD-RAVE KILN OX BOSS DUEL & HORROR MONTAGE
    # (Bars 36..45, steps 576..736, beats 144..184)
    # Full Channel-Seven fury: F#m -> D -> G -> Fm | Bm -> D -> Em -> G | F#m -> C#
    # =========================================================================
    climax_prog = [
        (30, 26), (26, 31), (31, 29), (29, 23),
        (23, 26), (26, 28), (28, 31), (31, 30),
        (30, 25), (25, 28),
    ]
    for idx, (r, nr) in enumerate(climax_prog):
        bar = 36 + idx
        q = bar * 16
        is_fill = (bar in (39, 43, 45))
        if bar in (36, 40, 44):
            put(drums, q, crash_s, 0.42, -0.20)
            put(fx_bus, q, synth_sub_drop(r, 1.2), 0.50)
        add_club_drums(q, idx, density=3, is_fill=is_fill)
        add_motor_bar(q, r, nr, idx, bright=3, gain=1.10)
        put(drive_bus, q, synth_drive_wall(r, 0.96), 0.36)
        add_brass(q, r, span_steps=12.5, gain=0.48, rehit=(not is_fill and idx % 2 == 0))
        if is_fill:
            tom_roll(q + 8, 1.12)

    # HOOK #3 (Blood-Rave Boss Duel Cry Lead — lush dark unison climb on Ox Kill!, steps 576..736!)
    climax_main = [
        # Bars 36..37 (F#m -> D)
        (576.0, 66, 5.5, 61), (582.0, 67, 2.0, None), (584.0, 66, 3.8, 67), (588.0, 61, 3.8, 66),
        (594.0, 64, 2.0, None), (596.0, 62, 3.8, 64), (600.0, 61, 7.2, 62),
        # Bars 38..39 (G -> F chromatic drop w/ common-tone A!)
        (608.0, 67, 5.5, 62), (614.0, 66, 2.0, None), (616.0, 62, 3.8, 66), (620.0, 67, 3.8, 62),
        (624.0, 65, 5.5, 67), (630.0, 64, 2.0, None), (632.0, 60, 3.8, 64), (636.0, 57, 3.8, 60),
        # Bars 40..43 (Bm -> D -> Em -> G — Ox Charge #2 & Point-Blank Kill APEX!)
        (640.0, 71, 5.5, 66), (646.0, 74, 2.0, None), (648.0, 71, 3.8, 74), (652.0, 66, 3.8, 71),
        (656.0, 74, 5.5, 69), (662.0, 73, 2.0, None), (664.0, 69, 3.8, 73), (668.0, 66, 3.8, 69),
        (672.0, 76, 5.5, 71), (678.0, 74, 2.0, None), (680.0, 71, 3.8, 74), (684.0, 67, 3.8, 71),
        (688.0, 79, 6.0, 74), (694.0, 78, 3.8, 79), (698.0, 74, 5.2, 78),
        # Bars 44..45 (F#m -> C# — Horror Montage!)
        (704.0, 78, 5.5, 73), (710.0, 79, 2.0, None), (712.0, 78, 3.8, 79), (716.0, 73, 3.8, 78),
        (720.0, 77, 5.5, 73), (726.0, 73, 3.8, 77), (730.0, 68, 5.2, 73),
    ]
    add_lead_phrase(climax_main, gain=0.41, grit=1.04)
    # Subtle lower-octave dark brass shadow on bars 40..45 (keeps clarity without crowding!)
    add_lead_phrase([(s_t, n - 12, sp, (f - 12 if f is not None else None))
                     for s_t, n, sp, f in climax_main if s_t >= 640.0], gain=0.19, grit=0.92)

    # =========================================================================
    # ACT 7: EAST FERRY HEARTBEAT -> UNDERTIDE SILENCE -> DEAD CURRENT FINALE
    # (Bars 46..55, steps 736..896, beats 184..224)
    # =========================================================================
    # Bars 46..49 (steps 736..800): Urgent dark extraction heartbeat (Em -> Em -> G -> C#)
    for idx, r in enumerate([28, 28, 31, 25]):
        bar = 46 + idx
        q = bar * 16
        if bar < 49:
            for off in (0, 2, 8, 10):
                kick_hit(q + off, 0.90, duck_depth=0.55)
            put(drums, q + 4, rim_s, 0.36, -0.24)
            put(drums, q + 12, rim_s, 0.36, 0.24)
            sub_w, grw_w = synth_motor(r, 6.0, True, 0)
            put(sub_bus, q, sub_w, 0.34)
            put(bass_bus, q, grw_w, 0.32)
            put(sub_bus, q + 8, sub_w, 0.32)
            add_brass(q, r, span_steps=14.0, gain=0.38, dark=True)
            add_pendulum(q, r, idx, gain=0.26 + 0.03 * idx, high=False)
        else:
            # Bar 49: Final 0.1s tension -> cuts to silence for Undertide!
            kick_hit(q, 0.88)
            kick_hit(q + 2, 0.80)
            sub_w, grw_w = synth_motor(r, 7.0, True, 0)
            put(sub_bus, q, sub_w, 0.34)
            add_brass(q, r, span_steps=11.0, gain=0.38, dark=True)

    # Bar 50 (steps 800..816 — Undertide jaws close & blackout): TOTAL CHILLING SILENCE!

    # Bars 51..54 (steps 816..880 — DEAD CURRENT / PLAY THE DEMO FINALE!):
    # Final swaggering dark anthem reprise (F#m -> D -> G -> C#)
    outro_prog = [(30, 26), (26, 31), (31, 25), (25, 30)]
    for idx, (r, nr) in enumerate(outro_prog):
        bar = 51 + idx
        q = bar * 16
        is_fill = (bar == 54)
        if bar == 51:
            put(drums, q, crash_s, 0.44, -0.18)
            put(fx_bus, q, synth_sub_drop(30, 1.3), 0.56)
        add_club_drums(q, idx, density=3, is_fill=is_fill)
        add_motor_bar(q, r, nr, idx, bright=3, gain=1.10)
        put(drive_bus, q, synth_drive_wall(r, 0.96), 0.36)
        add_brass(q, r, span_steps=12.5, gain=0.48, rehit=(not is_fill and idx % 2 == 0))
        if is_fill:
            tom_roll(q + 8, 1.15)

    outro_lead = [
        (816.0, 78, 5.5, 73), (822.0, 79, 2.0, None), (824.0, 78, 3.8, 79), (828.0, 73, 3.8, 78),
        (832.0, 81, 5.5, 78), (838.0, 79, 2.0, None), (840.0, 78, 3.8, 79), (844.0, 74, 3.8, 78),
        (848.0, 79, 5.5, 74), (854.0, 78, 2.0, None), (856.0, 74, 3.8, 78), (860.0, 71, 3.8, 74),
        (864.0, 77, 5.5, 73), (870.0, 73, 3.8, 77), (874.0, 68, 5.2, 73),
    ]
    add_lead_phrase(outro_lead, gain=0.40, grit=1.04)
    add_lead_phrase([(s_t, n - 12, sp, (f - 12 if f is not None else None))
                     for s_t, n, sp, f in outro_lead], gain=0.20, grit=0.92)

    # Bar 55 (steps 880..896): MONOLITHIC F#m FINAL SLAM decaying cleanly to 89.600s!
    put(drums, 880, crash_s, 0.44, 0.0)
    put(fx_bus, 880, synth_sub_drop(30, 1.55), 0.60)
    put(brass_bus, 880, synth_horn(30, 1.55), 0.58, 0.0)
    kick_hit(880, 1.10)
    put(drums, 880, sn_hard, 0.96, 0.0)
    put(drums, 880, clap_s, 0.44, 0.0)
    add_brass(880, 30, span_steps=12.5, gain=0.52, drop=0.04)
    add_lead_phrase([(880.0, 66, 12.5, 73)], gain=0.42, grit=1.0)

    # =========================================================================
    # STUDIO BUS MIXING, SIDECHAIN PUMPING & DARK CONCRETE SPACE
    # =========================================================================
    # Filtered ping-pong tape delay on Pendulum & Cry Lead ONLY (keeps bass/drums razor dry!)
    seq_wet = dark_delay(seq_bus, 0.30, [0.34, 0.16, 0.07])
    lead_wet = dark_delay(lead_bus, 0.30, [0.24, 0.10])

    # Dark concrete club plate reverb (220..3400 Hz — warm moody space, zero airy hiss!)
    room_send = (0.55 * brass_bus + 0.65 * lead_bus + 0.30 * seq_bus + 0.18 * drums).astype(np.float32)
    room_wet = plate(room_send, seconds=1.05, hi=3200.0) * 0.34

    # Apply real kick-triggered sidechain pumping!
    p_heavy = (0.22 + 0.78 * pump)[:, None]
    p_med = (0.42 + 0.58 * pump)[:, None]

    low_end = (sub_bus + bass_bus + 0.85 * drive_bus) * p_heavy
    harmonics = (brass_bus + seq_wet + lead_wet + room_wet) * p_med
    raw = (drums + low_end + harmonics + fx_bus).astype(np.float64)

    # =========================================================================
    # STUDIO MASTERING: M/S MONO-SUB CROSSOVER + ANALOG GLUE + LOOKAHEAD LIMITER
    # =========================================================================
    f = np.fft.rfftfreq(N, 1.0 / HZ)
    hp = 1.0 / np.sqrt(1.0 + (24.0 / np.maximum(f, 0.01)) ** 6)
    lp = 1.0 / np.sqrt(1.0 + (f / 16800.0) ** 6)
    # Subtle dark analog console curve: +1.2 dB chest punch at 110 Hz, gentle -1.0 dB tame at 6 kHz
    console_eq = (1.0 + 0.14 * np.exp(-0.5 * ((f - 110.0) / 55.0) ** 2)
                  - 0.10 * np.exp(-0.5 * ((f - 6200.0) / 2800.0) ** 2))
    spec = np.fft.rfft(raw, axis=0)
    mid = spec.mean(axis=1)[:, None]
    wide = np.clip((f - 95.0) / 80.0, 0.0, 1.0)[:, None]  # Pure mono below 95 Hz, full stereo above 175 Hz!
    spec = (mid + (spec - mid) * wide) * (hp * lp * console_eq)[:, None]
    y = np.fft.irfft(spec, n=N, axis=0)

    # Clean warm analog console saturation
    y = np.tanh(y * 1.18) / 1.18

    # Transparent lookahead peak limiter (preserves kick & snare transients!)
    blk = 120
    pk = np.max(np.abs(y.reshape(-1, blk, 2)), axis=(1, 2))
    ceil = 0.88
    g = np.minimum(1.0, ceil / np.maximum(1e-5, pk))
    for i in range(len(g) - 2, -1, -1):
        g[i] = min(g[i], g[i + 1] + 0.09)
    for i in range(1, len(g)):
        g[i] = min(g[i], g[i - 1] + 0.014)
    y *= np.interp(np.arange(N), np.arange(len(g)) * blk + blk * 0.5, g)[:, None]

    # Clean fade-in (10ms) and fade-out (0.55s) so zero clicks on edges
    y *= (s(np.arange(N), 0, HZ * 0.01) * s(np.arange(N), N - 1, N - HZ * 0.55))[:, None]

    # Normalize bed RMS to 0.280 for mix.py, preserving generous headroom & transients
    rms = float(np.sqrt(np.mean(y * y)))
    bed = y * (0.280 / max(1e-6, rms))
    bed = np.clip(bed, -0.92, 0.92)
    return bed.astype(np.float32)


if __name__ == '__main__':
    print('Rendering Dead Current · Crossfire dark synth club score (89.6s @ 48 kHz)...', flush=True)
    score = music()
    peak_db = 20.0 * np.log10(max(1e-6, float(np.max(np.abs(score)))))
    rms_db = 20.0 * np.log10(max(1e-6, float(np.sqrt(np.mean(score * score)))))
    print(f'Rendered music.f32: peak={peak_db:.2f} dBFS | rms={rms_db:.2f} dBFS', flush=True)
    score.tofile(OUT / 'music.f32')
    # Standalone studio master: clean -1.5 dBTP ceiling, zero clipping or over-squashing
    standalone = np.tanh(score * 1.05) * (0.84 / max(1e-6, float(np.max(np.abs(np.tanh(score * 1.05))))))
    save(OUT / 'Afterimage.wav', standalone)
    print(f'Wrote {OUT / "Afterimage.wav"}', flush=True)
