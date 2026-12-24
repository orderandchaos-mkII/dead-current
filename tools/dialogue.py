#!/usr/bin/env python3
"""Master the field sessions or rebuild listening copies from the shipped bank.
Nothing here sends text to a service or requires an API key. See VOICES.md.
"""
from array import array
from pathlib import Path
from math import sqrt, tanh
import argparse
import base64
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import wave

root = Path(__file__).resolve().parents[1]
source = root/'art/audio/dialogue'
cast = json.loads((source/'cast.json').read_text())
folder = root/'captures/local/audio/field/dialogue'
bank = root/'assets/dialogue.dcv'
assets = root/'docs'
rate = 24000
masks = ['Open', 'Cloth', 'Helmet', 'Respirator', 'Pressure mask']


def samples(x):
    a = array('h', x)
    if sys.byteorder != 'little':
        a.byteswap()
    return a


def master(clip, raw):
    a = samples(raw)
    if 'end_ms' in clip:
        a = a[:24 * clip['end_ms']]
    if not 2400 < len(a) < 8*rate:
        raise ValueError('Bad take length')
    # 10 ms windows. Preserve breaths and consonants, remove the dead
    # run-up and allow the last vowel to clear before the exit fade.
    energy = [sqrt(sum(x*x for x in a[i:i+240]) / 240.) for i in range(0, len(a), 240)]
    peak = max(energy)
    threshold = max(15, peak*.032)
    gates = [i for i in range(len(energy)-1) if min(energy[i:i+2]) > threshold]
    if not gates:
        raise ValueError('Silent take')
    # A hiss or a final stop can sit 40 dB below the shouted vowel, often
    # across a brief closure. Follow connected quiet energy out from the
    # strong speech, but stop at room tone rather than including the run-up.
    noise = sorted(energy)[len(energy)//8]
    quiet = max(12, peak*.003, min(3.5*noise, peak*.009))
    def edge(start, step, distance):
        found = start
        for j in range(1, distance+1):
            i = start+j*step
            if not 0 <= i < len(energy) or abs(i-found)>15:
                break
            if min(energy[i], energy[i-step]) >= quiet:
                found = i
        return found
    first = max(0, min(gates[0]-6, edge(gates[0],-1,23)-3))
    last = min(len(energy), max(gates[-1]+13, edge(gates[-1]+1,1,38)+6))
    a = a[first*240:last*240]
    active = [x for x in energy if x > peak*.11]
    gain = 4480/sqrt(sum(x*x for x in active)/len(active))
    # Ease up the soft consonants on either side of a shout. Look ahead
    # two frames to leave the vowel and the next attack at their dry level.
    level = []
    for i in range(first,last):
        nearby = max(energy[max(0,i-2):i+3])
        lift = min(2.6, max(1., (.18*peak/max(1,nearby))**.28))
        level.append(1+(lift-1)*min(1.,nearby/quiet))
    level.append(level[-1])
    dc = 0.
    for i,x in enumerate(a):
        dc += .017*(x-dc)
        block, t = divmod(i,240)
        boost = level[block]+(level[block+1]-level[block])*(t/240.)
        val = (x-dc)*gain*boost
        fade = min(1.,i/140.,(len(a)-1-i)/480.)
        a[i] = round(28800*fade*tanh(val/28800))
    if sys.byteorder != 'little':
        a.byteswap()
    return a.tobytes()


def take_list():
    return [t for role in cast for t in role['lines']]


def pack():
    import patrol_voices
    patrol_voices.pack(folder.parent)
    return unpack()


def unpack():
    with bank.open('rb') as stream:
        if stream.read(12) != struct.pack('<4sHHI', b'DVC1', len(cast), 3, rate):
            raise ValueError('Wrong voice bank')
        return [stream.read(2*struct.unpack('<I',stream.read(4))[0]) for _ in take_list()]


def wav(pcm, hz):
    file = io.BytesIO()
    with wave.open(file,'wb') as out:
        out.setparams((1,2,hz,0,'NONE',''))
        out.writeframes(pcm)
    return file.getvalue()


def uri(data, kind):
    return 'data:'+kind+';base64,'+base64.b64encode(data).decode('ascii')


def mp3(pcm):
    if shutil.which('lame'):
        data = subprocess.check_output(['lame','--silent','-r','--little-endian','-m','m',
                                        '-s','48','-b','112','-','-'],input=pcm)
        return uri(data,'audio/mpeg')
    return uri(wav(pcm,48000),'audio/wav')


def audition(dry):
    folder.mkdir(parents=True,exist_ok=True)
    monitor = root/'build/voice-monitor'
    monitor.parent.mkdir(exist_ok=True)
    subprocess.run([os.environ.get('CXX','c++'),'-O2','-std=c++17','-I',root/'src',
                    root/'tools/voice-monitor.cpp','-o',monitor],check=True)
    playlist = bytearray()
    heads = {}
    listing = ['DEAD CURRENT    /    DIALOGUE 01','']
    for i,role in enumerate(cast):
        role['index'] = i
        stem = role['art']
        heads[stem] = uri((assets/f'media/heads/{stem}.webp').read_bytes(),'image/webp')
        listing.append(f"{i+1:02}    {role['name']}  /  {role['role']}")
        for j,line in enumerate(role['lines']):
            pcm = dry[3*i+j]
            line['words'] = re.sub(r'\[.*?\] *','',line['text']).strip()
            line['length'] = round(len(pcm)/(2*rate),2)
            line['start'] = round(len(playlist)/96000,2)
            amp = samples(pcm)
            stride = len(amp)//110
            line['peaks'] = [round(100*max(map(abs,amp[k*stride:(k+1)*stride]))/32768)
                             for k in range(110)]
            listing.append(f"{line['start']:6.2f}    {line['cue']:14}  {line['words']}")
            for mode in ('dry','gear'):
                eq = 0 if mode=='dry' else masks.index(role['filter'])
                take = subprocess.check_output([monitor,str(eq)],input=pcm)
                line[mode] = mp3(take)
                if mode=='gear':
                    playlist.extend(take)
                    playlist.extend(bytes(88000 if j==2 else 35520))
        listing.append('')
    reel = folder/'Dead Current - Cast 01.wav'
    reel.write_bytes(wav(playlist,48000))
    (folder/'tracklist.txt').write_text('\n'.join(listing))
    if shutil.which('lame'):
        subprocess.run(['lame','--silent','-b','128',reel,reel.with_suffix('.mp3')],check=True)
    print('Takes',len(dry),'dry',round(sum(map(len,dry))/48000,2),'seconds incl gaps',len(playlist)/96000)
    fonts = assets/'fonts'
    html = (source/'listen.html').read_text()
    for tag,data in [('CAST',json.dumps(cast).replace('</','<\\/')),('HEADS',json.dumps(heads)),
                     ('MONO',uri((fonts/'OverpassMono-Bold.ttf').read_bytes(),'font/ttf')),
                     ('TITLE',uri((fonts/'Anton-Regular.ttf').read_bytes(),'font/ttf')),
                     ('BODY',uri((fonts/'space-grotesk-regular-latin.29d733b0.woff2').read_bytes(),'font/woff2')),
                     ('LICENSES','\n'.join(p.read_text() for p in sorted(fonts.glob('*OFL*'))))]:
        html = html.replace('@@'+tag+'@@',data)
    (folder/'index.html').write_text(html)


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pack',action='store_true',help='Rebuild the game bank from the local raw takes')
    parser.add_argument('--listen',action='store_true',help='Produce the local audition reel and HTML player')
    args = parser.parse_args()
    dry = pack() if args.pack else unpack()
    if args.listen:
        audition(dry)
    if not args.pack and not args.listen:
        parser.print_help()
