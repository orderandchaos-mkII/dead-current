#!/usr/bin/env python3
"""Pack the approved mono-compatible stereo field textures into the game bank.

Run with a folder of 44.1 kHz stereo, 16-bit WAVs. The shipped DCA1 file is
ready to play. This offline tool never requests synthesis or reads credentials.
"""
import argparse
import math
from array import array
from pathlib import Path
import struct
import sys
import wave

RATE = 22050
NAMES = ("poplars", "draft", "fenders", "awning", "compressor", "idler")


def read(path):
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 44100):
            raise ValueError(f"Unexpected PCM format in {path.name}")
        raw = array("h", wav.readframes(wav.getnframes()))
    if sys.byteorder == "big":
        raw.byteswap()
    if not RATE*4 <= len(raw) <= RATE*40:
        raise ValueError(f"Use a 1 to 10 second recording for {path.name}")
    prev = y = 0
    a = math.exp(-2*math.pi*26/44100)
    mono = []
    for l, r in zip(raw[0::2], raw[1::2]):
        x = (l+r)/65536
        y = a*(y+x-prev)
        mono.append(y)
        prev = x
    # Windowed sinc, 9.45 kHz cutoff. Downsample before forming the join.
    def tap(i):
        w = math.pi*i*3/7
        return (math.sin(w)/w if i else 1) * (.5+.5*math.cos(math.pi*i/25))
    fir = [tap(i) for i in range(-24, 25)]
    total = sum(fir)
    return [sum(x*y for x, y in zip(fir, mono[i:i+49]))/total
            for i in range(0, len(mono)-49, 2)]


def loop(pcm):
    # Blend the end over the beginning. Continue from the first sample after
    # the crossfade so both endpoints have an unbroken waveform.
    n = round(.16*RATE)
    mid = pcm[n:-n]
    for i, (tail, head) in enumerate(zip(pcm[-n:], pcm[:n])):
        t = math.pi*.5*i/(n-1)
        mid.append(tail*math.cos(t)+head*math.sin(t))
    peak = max(map(abs, mid))
    rms = math.sqrt(sum(x*x for x in mid)/len(mid))
    if rms < 1.e-5:
        raise ValueError("Silent recording")
    # Gradually round only the tallest droplets and leaf transients.
    # A single outlier should not bury the entire bed under the wind.
    gain = .088/rms
    def limit(x):
        return x if abs(x) <= .4 else math.copysign(.4+.42*math.tanh((abs(x)-.4)/.42),x)
    values = [limit(x*gain) for x in mid]
    peak = max(map(abs, values))
    rms = math.sqrt(sum(x*x for x in values)/len(values))
    clip = array("h", (round(v*32767) for v in values))
    if sys.byteorder == "big":
        clip.byteswap()
    return clip, peak, rms


def main():
    options = argparse.ArgumentParser(description=__doc__)
    options.add_argument("directory", type=Path)
    options.add_argument("--out", type=Path, default=Path("assets/ambience.dca"))
    args = options.parse_args()
    bank = bytearray(struct.pack("<4sHH", b"DCA1", RATE, len(NAMES)))
    for name in NAMES:
        clip, peak, rms = loop(read(args.directory/f"{name}.wav"))
        print(f"{name:12s} {len(clip)/RATE:.2f}s  peak {peak:.3f}  RMS {rms:.3f}")
        bank += struct.pack("<I", len(clip))+clip.tobytes()
    args.out.write_bytes(bank)


if __name__ == "__main__":
    main()
