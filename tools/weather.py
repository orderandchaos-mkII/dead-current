#!/usr/bin/env python3
"""Edit the ten local weather takes into the stereo bank used by both clients.

The shipped bank is ready to play. Repacking requires the original stereo
MP3s and ffmpeg only. This tool never contacts the generation service.
"""
from array import array
import argparse
import math
from pathlib import Path
import struct
import subprocess
import sys
import zlib

RATE = 24000

# Keep the order in sync with StormAudio::Sound. Trim quiet lead-ins *before*
# applying the game's sound travel time. Match sustained power between takes,
# leaving the transients and relative dynamics of each recording intact.
# Name, start and end (s), loop overlap (s), target stereo RMS, filter chain.
TAKES = [
    ('wind', 0, 10, .62, .085, 'highpass=f=36,equalizer=f=2700:t=q:w=.75:g=-4'),
    ('street', 0, 10, .42, .090, 'highpass=f=90,treble=f=3700:g=-5,equalizer=f=630:t=q:w=1:g=2'),
    ('glass', 0, 9, .35, .085, 'highpass=f=80,treble=f=5100:g=-2'),
    ('carrier', 0, 10, .71, .078, 'highpass=f=70,lowpass=f=3300'),
    ('strain', .27, 5.16, 0, .079, 'highpass=f=46,equalizer=f=450:t=q:w=.8:g=-3'),
    ('induction', .08, 1.4, 0, .045, 'highpass=f=480,lowpass=f=6800'),
    ('peal', .62, 7.6, 0, .100, 'highpass=f=23,equalizer=f=155:t=q:w=.7:g=4'),
    ('rip', .12, 6.5, 0, .093, 'highpass=f=27,equalizer=f=95:t=q:w=1.1:g=2,treble=f=3750:g=-2'),
    ('fork', .89, 7.4, 0, .092, 'highpass=f=26,equalizer=f=125:t=q:w=1:g=2'),
    ('crawler', .50, 8.48, 0, .092, 'highpass=f=25,equalizer=f=180:t=q:w=.75:g=2'),
]


def separate_drops(pcm, name, drops):
    # Pull the three most recognisable hits out of each bed. Replace their
    # positions with a short patch of nearby rain on both channels, then
    # keep six individually playable 100 ms sounds.
    for t in {'street': (.669, 2.802, 7.092), 'glass': (2.748, 5.031, 7.698)}[name]:
        start = round((t-.025) * RATE)
        size = RATE//10
        hit = pcm[2*start:2*(start+size)]
        peak = max(map(abs, hit))
        for i in range(size):
            fade = min(1., i / 360, (size-i-1) / 1500)
            angle = min(1., i / 420, (size-i-1) / 520) * math.pi/2
            for ch in (0, 1):
                j = 2*(start+i)+ch
                pcm[j] = pcm[j]*math.cos(angle) + pcm[j+3*size]*math.sin(angle)
                drops.append(round(28000*fade*hit[2*i+ch]/peak))


def receiver(pcm):
    # Charge hitting the radio aerial. Break the static into a few short
    # bursts, then let a sliding, lightly excited resonance fall away.
    for ch in (0, 1):
        x = y = 0.
        for i in range(len(pcm)//2):
            t = i / RATE
            freq = 2*math.pi/RATE * (380 + 3840 / (1 + 7.3*t)**2) * (1-.043*ch)
            env = sum(a*math.exp((start-t)/length) for start, length, a in
                      ((0, .026, 1.), (.048, .011, .44), (.112, .032, .68), (.176, .013, .28))
                      if t >= start)
            hiss = pcm[2*i+ch]
            y = (y - freq*x + .042*hiss) * .997
            x = (x + freq*y) * .997
            pcm[2*i+ch] = hiss*env + x*min(1., t*12)*math.exp(-3.5*t)*.93


def edit(folder, ffmpeg, drops, name, start, end, overlap, level, filters):
    cmd = [ffmpeg, '-nostdin', '-v', 'error', '-i', folder / (name + '.mp3'),
           '-af', filters, '-ac', '2', '-ar', str(RATE), '-f', 'f32le', '-']
    pcm = array('f', subprocess.check_output(cmd))
    if sys.byteorder != 'little':
        pcm.byteswap()
    a, b = round(start * RATE), round(end * RATE)
    if len(pcm) < 2 * b:
        raise ValueError('Short take ' + name)
    pcm = pcm[2*a:2*b]
    if name in ('street', 'glass'):
        separate_drops(pcm, name, drops)
    if name == 'induction':
        receiver(pcm)
    if name in ('peal', 'rip', 'fork', 'crawler'):
        # Bring up the distant channel returns without changing the crack.
        for i in range(len(pcm)//2):
            depth = min(1., max(0., (i/RATE-1.6)/3.0))
            for ch in (0, 1):
                pcm[2*i+ch] *= 1 + 1.86*depth
    if name == 'wind':
        # Keep the gust's changing colour. Its intensity follows the game.
        for i in range(len(pcm)//2):
            amount = min(1., max(0., (i/RATE-2.8)/1.5), max(0., (8.6-i/RATE)/2.4))
            for ch in (0, 1):
                pcm[2*i+ch] *= 1 - .61*amount
    n = round(overlap * RATE)
    if n:
        # Crossfade in stereo. Continue immediately after the head, so the
        # first and last samples remain neighbours on the original waveform.
        for i in range(n):
            phase = .5 * math.pi * i / (n-1)
            for ch in (0, 1):
                j = 2*i+ch
                pcm[j-2*n] = math.cos(phase)*pcm[j-2*n] + math.sin(phase)*pcm[j]
        pcm = pcm[2*n:]
    else:
        for i in range(len(pcm)//2):
            gain = min(1., i / 96, (len(pcm)//2-1-i) / min(RATE*.48, len(pcm)//6))
            pcm[2*i] *= gain
            pcm[2*i+1] *= gain
    rms = math.sqrt(sum(x*x for x in pcm) / len(pcm))
    if not (.0001 < rms < 1.):
        raise ValueError('Invalid take ' + name)
    gain = level / rms

    def sample(x):
        x *= gain
        if abs(x) > .52:
            x = math.copysign(.52 + .44*math.tanh((abs(x)-.52)/.44), x)
        return round(32767 * x)

    data = array('h', map(sample, pcm))
    print(f'{name:12} {len(data)//2:7} frames, peak {max(map(abs,data))/32767:.3f}')
    if sys.byteorder != 'little':
        data.byteswap()
    return struct.pack('<I', len(data)//2) + data.tobytes()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--ffmpeg', default='ffmpeg')
    parser.add_argument('--out', type=Path, default=Path('assets/weather.dca'))
    args = parser.parse_args()
    drops = array('h')
    audio = b''.join(edit(args.directory, args.ffmpeg, drops, *take) for take in TAKES)
    if sys.byteorder != 'little':
        drops.byteswap()
    audio += struct.pack('<I', len(drops)//2) + drops.tobytes()
    args.out.write_bytes(struct.pack('<4sHHI', b'DCW1', RATE, len(TAKES)+1, zlib.crc32(audio)) + audio)
