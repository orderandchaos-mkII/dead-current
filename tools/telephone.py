#!/usr/bin/env python3
"""Master original telephone performances. Offline, never calls a paid service.

Raw 24 kHz performances and audition copies stay on the recording workstation.
The game ships only the band-limited line mix at 8 kHz. Independent call IDs
let us replace one reading without changing the puzzle or its timing model.
"""
import argparse
from array import array
import json
import math
from pathlib import Path
import random
import struct
import sys
import wave
import zlib

root = Path(__file__).resolve().parents[1]
folder = root / 'captures/local/audio/choir/telephone'
cast = json.loads((root / 'art/audio/telephone/scripts.json').read_text())
bank = root / 'assets/telephone.dcl'
header = root / 'src/calls.hpp'
hz = 8000
tau = math.tau
effects = ['static', 'scream', 'roof', 'breath', 'testtone', 'dead']
names = [s['key'] for s in cast] + effects

def take(key):
    pcm = array('h', (folder / (key + '.pcm')).read_bytes())
    if sys.byteorder != 'little':
        pcm.byteswap()
    assert hz < len(pcm) < 24_000 * 11
    # Cut only silent edges. Preserve a caller thinking between two phrases.
    first = max(0, next(i for i, x in enumerate(pcm) if abs(x)>380)-1100)
    last = len(pcm)-max(0,next(i for i,x in enumerate(reversed(pcm)) if abs(x)>380)-2150)
    pcm = pcm[first:last]
    # Carbon mic, overdriven line and two stages of receiver roll-off.
    peak = max(abs(x) for x in pcm)
    dc = low = lag = edge = high = 0.
    audio = []
    for j, x in enumerate(pcm):
        v = x / peak
        dc += .074 * (v - dc)
        edge += .42 * (v - edge)
        v = math.tanh(2.22 * (v - dc) + .97 * (v - edge))
        high += .051 * (v-high)
        low += .49 * (v-high-low)
        lag += .53 * (low-lag)
        if j%3==0:
            audio.append(lag)
    return audio

def ring(t, at, freq, decay):
    d = t - at
    return math.sin(tau*freq*d)*math.exp(-decay*d) if 0 <= d < 8/decay else 0.

def mix(key, number):
    rng = random.Random(198607+number)
    spoken = key not in effects
    voice = take(key) if spoken else []
    if key=='rehearsal':
        voice += [0.] * 4200 + take('again')
    if key=='scream':
        # Use just the wordless cry at the end of Switchback's pilot.
        sys.path.insert(0, str(root/'tools'))
        import dialogue
        y = dialogue.samples(dialogue.unpack()[11])[2180*24:2680*24:3]
        voice = [0.]*6300 + [x/17000 for x in y] + [0.]*1800
    lead = rng.randrange(1000,3800)
    n = lead + len(voice) + rng.randrange(2500,4600) if voice else 28800
    noise = thin = wobble = acc = 0.
    pulses = [(rng.uniform(.39, n/hz-.32),rng.uniform(.003,.015)) for _ in range(4)]
    depth = .086 if key in ('peg','congregation','prayer','lodge','bell','priest','confession','dinner') else .019
    delay = 870 + 38*number%390
    out = []
    for i in range(n):
        t = i/hz
        raw = rng.uniform(-1,1)
        noise += .79*(raw-noise)
        thin += .21*(noise-thin)
        fizz = noise-thin
        static = (.036 if spoken else .064) * fizz
        if key=='static':
            static = (.019+.39*math.exp(-19*(t%1.07))+.165*math.sin(9*t)**4)*fizz
        if key=='dead':
            static *= .22
        x = static + .006*math.sin(314.15*t) + .006*math.sin(942.9*t)
        x += .245*ring(t,.034,1137,91)+.185*ring(t,.048,651,71)
        x += .16*ring(t,n/hz-.105,703,81)
        for off, span in pulses:
            if 0<=t-off<span:
                x += .143*fizz
        # Tape wow is less than a sample either way, with occasional bad contact.
        f = i-lead+1.76*math.sin(17.7*t)+.65*math.sin(32*t)
        j = int(f)
        if 0<=j<len(voice)-1:
            y = voice[j]+(voice[j+1]-voice[j])*(f-j)
            wobble += .062*(abs(y)-wobble)
            gate = .51+.49*min(1, wobble*53)
            if key=='scream':
                gate *= .72
            x += .71*y*gate
            if delay<=j and j < len(voice):
                x += depth * voice[j-delay]
                if depth>.05:
                    x += .077*voice[int(.956*j)]
        if key=='roof':
            acc += .095*(raw-acc)
            x += .22*acc
            for at in (.31,.91,1.45,1.88,2.19,2.44,2.64,2.82,2.99,3.14,3.27):
                x += at*.07*(ring(t,at,142,17)+.51*ring(t,at+.037,371,42))
        if key=='breath':
            acc += .16*(raw-acc)
            x += (.1+.76*math.sin(t*5.04)**6)*acc
        if key=='testtone':
            x += .104*math.sin(tau*731*t)*min(1,max(0,(.114-t%.46)*126))
        x += .144*ring(t,.143,353,18)
        z = i-delay*2
        if z>=0:
            x += out[z]*.056
        out.append(x*min(1,i/133,(n-i-1)/240))
    # Keep quiet calls quiet. The fall of the line stays below the loudest vowels.
    active = sorted(x*x for x in out)[len(out)*2//3:]
    scale = min(1.85,.216/math.sqrt(sum(active)/len(active)))
    return [.81*math.tanh(scale*y/.81) for y in out]

def encode(clip):
    return bytes(128+round(127*math.copysign(math.sqrt(abs(x)),x)) for x in clip)

def decode(raw):
    return [((w-128)/127)*abs((w-128)/127) for w in raw]

def save(name,clip):
    samples = array('h',(round(max(-1,min(x,1))*32767) for x in clip))
    if sys.byteorder != 'little':
        samples.byteswap()
    with wave.open(str(folder/(name+'.wav')),'wb') as out:
        out.setparams((1,2,hz,0,'NONE',''))
        out.writeframes(samples.tobytes())

def read(data):
    tag,count,crc = struct.unpack_from('<4sII',data)
    assert tag==b'DCL1' and count==len(names) and zlib.crc32(data[12:])==crc
    clips = {}
    at = 12
    for key in names:
        size, = struct.unpack_from('<I',data,at)
        at += 4
        assert hz//4<size<=hz*12 and at+size<=len(data)
        clips[key] = data[at:at+size]
        at+=size
    assert at==len(data)
    return clips

def listing(clips):
    lines = ['// Generated by tools/telephone.py. The host needs only the lengths.',
             '#pragma once','#include <cstdint>','namespace dc::handset {',
             'enum Take : uint8_t {']
    lines += ['    '+', '.join(k.title() for k in names[i:i+7])+',' for i in range(0,len(names),7)]
    lines += ['    Count','};','inline constexpr unsigned lengths[]{']
    sizes = [str(len(clips[key])) for key in names]
    lines += ['    '+', '.join(sizes[i:i+9])+',' for i in range(0,len(sizes),9)]
    lines += ['};','static_assert(sizeof(lengths)/sizeof(*lengths)==Count);',
              'constexpr int duration(int take) {return int((lengths[take]*60+7999)/8000);}',
              '} // namespace dc::handset','']
    return '\n'.join(lines)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--check',action='store_true')
    p.add_argument('--only', nargs='+', choices=names)
    p.add_argument('--listen',action='store_true')
    args = p.parse_args()
    assert len(names)==len(set(names))
    clips = read(bank.read_bytes()) if args.only or args.check else {}
    if not args.check:
        for i,key in enumerate(names):
            if not args.only or key in args.only:
                clips[key]=encode(mix(key,i))
        payload = b''.join(struct.pack('<I',len(clips[k]))+clips[k] for k in names)
        data = struct.pack('<4sII',b'DCL1',len(names),zlib.crc32(payload))+payload
        assert read(data)==clips
        bank.write_bytes(data)
        header.write_text(listing(clips))
    assert header.read_text()==listing(clips)
    print(len(clips),'calls,',round(sum(len(v) for v in clips.values())/hz,1),'seconds on the line')
    if args.listen:
        folder.mkdir(parents=True,exist_ok=True)
        for key, clip in clips.items():
            save(key,decode(clip))
        for i in range(0,len(names),6):
            save('Side-%02d'%(1+i//6),sum((decode(clips[k])+[0.]*2800 for k in names[i:i+6]),[]))
        save('Selected',sum((decode(clips[k])+[0.]*2950 for k in
                             ['extension','mercy','scream','rehearsal','priest','congregation','lastcar','ringback']),[]))
if __name__=='__main__':
    main()
