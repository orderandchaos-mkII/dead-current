"""Private, additive WAV imports. Keep the original bytes and never renumber a script."""
from array import array
from functools import lru_cache
from hashlib import sha256
from io import BytesIO
import json
import math
from pathlib import Path
import re
import sys
import wave

import dialogue as d
import voice_book as book


def pcm(data):
    """Downmix PCM16/24 and resample to the game's mono 24 kHz with a windowed sinc."""
    with wave.open(BytesIO(data),'rb') as f:
        rate, channels, n, width = f.getframerate(), f.getnchannels(), f.getnframes(), f.getsampwidth()
        if (f.getcomptype()!='NONE' or width not in (2,3) or channels not in (1,2)
                or rate not in (22050,24000,32000,44100,48000,88200,96000) or not rate/4<=n<8*rate):
            raise ValueError('Expected a mono or stereo 16/24-bit PCM WAV, 0.25 to under 8 seconds')
        data=f.readframes(n)
    if len(data)!=n*width*channels:
        raise ValueError('Incomplete WAV')
    if width==2:
        a=d.samples(data)
    else:
        a=array('h',(int.from_bytes(data[i+1:i+3],'little',signed=True) for i in range(0,len(data),3)))
    if channels==2:
        a=array('h',((left+right)//2 for left,right in zip(a[::2],a[1::2])))
    if rate!=d.rate:
        # Typical source rates have only 1 to 160 distinct fractional phases.
        cutoff=.94*min(1,d.rate/rate)
        radius=math.ceil(12/cutoff)

        @lru_cache(maxsize=160)
        def taps(phase):
            weights=[]
            for j in range(-radius+1,radius+1):
                x=j-phase/d.rate
                a=math.pi*x*cutoff
                window=.5+.5*math.cos(math.pi*x/radius)
                weights.append(window*(math.sin(a)/a if a else 1))
            s=sum(weights)
            return tuple(w/s for w in weights)
        padded=array('h',[0])*(radius-1)+a+array('h',[0])*radius
        a=array('h')
        for i in range(n*d.rate//rate):
            centre, phase=divmod(i*rate,d.rate)
            value=sum(v*padded[centre+j] for j,v in enumerate(taps(phase)))
            a.append(max(-32768,min(32767,round(value))))
    if max(a)-min(a)<240:
        raise ValueError('Silent or DC-only recording')
    if sys.byteorder!='little':
        a.byteswap()
    return a.tobytes()


def describe(role, scene, words, data, slug=None, beat=None, direction='live take', tone=None,
             mouth=False):
    if role not in book.KEYS or scene not in book.DIRECTIONS:
        raise ValueError('Unknown role or cue')
    if role not in book.KEYS[:5] and scene in ('bluff','tease','truce','mercy','extract'):
        raise ValueError('That cue is reserved for raiders')
    if (not words or len(words.encode())>167 or not words.isprintable() or
            not direction or len(direction)>128 or not direction.isprintable() or
            '[' in direction or ']' in direction):
        raise ValueError('Supply a printable caption up to 167 bytes and a short direction')
    if scene in ('call','answer','signal'):
        if beat not in range(1,5 if scene=='signal' else 6):
            raise ValueError('Supply --beat 1–5 for conversations or 1–4 for signals')
    elif beat is not None:
        raise ValueError('Only questions, answers and signals have numbered beats')
    if mouth and (scene!='terror' or tone not in (None,2)):
        raise ValueError('Use --mouth with a terror cue at yell volume')
    if tone not in (None,0,1,2):
        raise ValueError('Invalid delivery')
    digest=sha256(data).hexdigest()
    slug=slug or 'take-'+digest[:10]
    if not re.fullmatch(r'[a-z][a-z0-9]*(?:-[a-z0-9]+)*',slug):
        raise ValueError('Use a short lowercase slug such as first-night')
    name=role+'-'+scene+'-'+slug
    if len(name)>63:
        raise ValueError('Use a shorter slug')
    return dict(id=name,role=role,scene=scene,words=words,slug=slug,beat=beat,direction=direction,
                tone=tone,mouth=mouth,sha256=digest)


def row(meta, path):
    path=Path(path)
    data=path.read_bytes()
    if meta!=describe(data=data,**{k:v for k,v in meta.items() if k not in ('id','sha256')}) or \
            path.name!=meta['id']+'.wav':
        raise ValueError('Changed or mismatched import '+path.name)
    return dict(id=meta['id'],role=book.KEYS.index(meta['role']),scene=meta['scene'],
                words=meta['words'],pilot=None,beat=meta['beat'] or 0,
                mouth=meta['mouth'],tone=meta['tone'],imported=str(path),
                hash=sha256(json.dumps(meta,sort_keys=True).encode()).hexdigest(),
                body=json.dumps({'text':'['+meta['direction']+'] '+meta['words']}))


def imports(directory):
    for path in sorted(directory.glob('*.json')):
        yield row(json.loads(path.read_bytes()),path.with_suffix('.wav'))
