"""Local technical checks, independent of the renderer. No uploads or transcodes."""
from pathlib import Path
from struct import unpack_from
import argparse
import os
import re
import subprocess
import wave

import numpy as np

from edit import FPS, FRAMES, ROOT, WORK

FFMPEG = os.environ.get("FFMPEG", "ffmpeg")


def boxes(data, first=0, last=None):
    last = len(data) if last is None else last
    while first < last:
        length, kind = unpack_from('>I4s', data, first)
        assert 8 <= length <= last-first, (length, kind)
        yield kind, (first+8, first+length)
        first += length


def samples(path, frames):
    with wave.open(str(path),'rb') as f:
        assert f.getparams()[:4] == (2,2,48000,frames*48000//FPS)
        return np.frombuffer(f.readframes(f.getnframes()),'<i2').astype('int32')


def check_file(path, finish=False):
    portrait = 'Vertical' in path.name
    spot = '-30.' in path.name
    width, height, frames = (1080, 1920, 450) if portrait else (1920, 1080, 900 if spot else FRAMES)
    suffix = '-Vertical' if portrait else '-30' if spot else ''
    cc = ROOT/'captures'/('Dead-Current-Promo'+suffix+'.vtt')
    # FFmpeg enables the first timed-text track on some MOV muxers, even with
    # disposition=0. Leave this English captions track selectable and off at open.
    with path.open("r+b" if finish else "rb") as f:
        header = f.read(1048576)
        idx = 0
        while header[idx+4:idx+8] in (b'ftyp',b'free'):
            idx += unpack_from('>I',header,idx)[0]
        length,name = unpack_from('>I4s',header,idx)
        assert name==b'moov' and idx+length < len(header), "Missing fast start"
        tracks = {}
        for box, span in boxes(header, idx+8, idx+length):
            if box != b'trak':
                continue
            track = dict(boxes(header,*span))
            meta = dict(boxes(header,*track[b'mdia']))
            handler = meta[b'hdlr'][0]
            kind = header[handler+8:handler+12]
            tracks[kind] = track
            if kind == b'vide':
                timescale = unpack_from('>I', header, meta[b'mdhd'][0]+12)[0]
                inner = dict(boxes(header,*meta[b'minf']))
                table = dict(boxes(header,*inner[b'stbl']))
                entries, count, delta = unpack_from('>III',header,table[b'stts'][0]+4)
                assert entries == 1 and count == frames and timescale == delta*FPS
            elif kind in (b'sbtl',b'text',b'subt'):
                offset = track[b'tkhd'][0]+3
                assert b'English CC' in header[slice(*span)] and b'tx3g' in header[slice(*span)]
                if finish:
                    f.seek(offset)
                    f.write(bytes([header[offset]&254]))
                else:
                    assert header[offset]&1 == 0
        assert len(tracks)==3 and b'vide' in tracks and b'soun' in tracks
        assert tracks.keys() & {b'sbtl', b'text', b'subt'}
    print(path, '/', round(path.stat().st_size/1000000,1),'MB /', frames, 'frames',flush=True)

    def run(*args):
        return subprocess.run([FFMPEG,'-nostdin','-hide_banner','-nostats','-xerror','-i',path,*args],
                              stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True)
    # Compare all accessible copy with the sidecar and validate the stream labels.
    converted=run('-map','0:s:0','-f','webvtt','-')
    info = converted.stderr.decode()
    assert f'{width}x{height}' in info and 'yuv420p(tv, bt709,' in info
    assert 'Video: h264 (High)' in info and 'Audio: aac (LC)' in info and '48000 Hz, stereo' in info
    def cues(txt):
        # FFmpeg omits the zero hour field on short cues. Require identical
        # millisecond boundaries, line breaks and wording for both formats.
        def milliseconds(code):
            m, s, ms = map(int, re.fullmatch(r'(?:00:)?(\d\d):(\d\d)\.(\d{3})',code).groups())
            return (m*60+s)*1000+ms

        head, *blocks = re.split(r'\n\n+',txt.strip())
        assert head=='WEBVTT' and blocks
        end, entries = 0, []
        for block in blocks:
            time, body = block.split('\n',1)
            start, stop = map(milliseconds,time.split(' --> '))
            assert end <= start < stop <= frames*1000//FPS and body.strip()
            assert re.fullmatch(r'\[[^\[\]]+\]',body), "Sound descriptions only"
            entries.append((start,stop,body))
            end = stop
        return entries
    assert cues(cc.read_text())==cues(converted.stdout.decode())
    # Decode every frame and both audio channels, even if only a summary is printed.
    w, h = width//12,height//12
    result=run('-map','0:v','-vf',f'scale={w}:{h}:flags=area,format=gray','-f','rawvideo','-',
               '-map','0:a','-af','ebur128=peak=true:framelog=verbose','-f','null','-')
    buf=np.frombuffer(result.stdout,'u1').reshape(-1,w*h)
    assert len(buf)==frames
    delta=np.mean(abs(np.diff(buf.astype('int16'),axis=0)),axis=1)
    runs=np.diff(np.r_[0,np.flatnonzero(delta>.045)+1,len(buf)])
    print('Longest near-static section',int(max(runs)), 'frames. Dark frames',
          np.flatnonzero(buf.mean(axis=1)<12).tolist()[:24])
    assert max(runs)<FPS//2
    log=result.stderr.decode()
    integrated=float(re.findall(r'I:\s+(-?[.0-9]+) LUFS',log)[-1])
    peak=float(re.findall(r'Peak:\s+(-?[.0-9]+) dBFS',log)[-1])
    print('Integrated',integrated,'LUFS. True peak',peak,'dBTP')
    assert -16.5 <= integrated <= -12.5 and peak <= -1
    # Check the final AAC against the corresponding instrumental print. For
    # the long edit also reconstruct the exact pre-encode mix from both stems.
    reference=WORK/('portrait.wav' if portrait else 'spot.wav' if spot else 'mix.wav')
    if finish or reference.is_file():
        original=samples(reference,frames)
        if frames==FRAMES:
            local=ROOT/'captures/local/dead-air'
            assert np.array_equal(samples(local/'On-the-Line.wav',frames)+
                                  samples(local/'Game-and-Effects.wav',frames),original)
        pcm=run('-map','0:a:0','-f','s16le','-').stdout
        decoded=np.frombuffer(pcm,'<i2')
        assert 0 <= len(decoded)-len(original) < 2048
        # One window per half-second also catches a changed or late opening.
        def power(x):
            return np.mean(x.astype('float64').reshape(-1,48000)**2,axis=1)
        relative=power(decoded[:len(original)]-original)/np.maximum(1,power(original))
        print('Instrumental audio check, highest 0.5 s error power',
              round(10*np.log10(max(relative)),1),'dB')
        assert max(relative)<.05
    print('OK',flush=True)


if __name__ == "__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument('--finish',action='store_true',help='Disable default subtitles on the new exports')
    parser.add_argument('files',nargs='+',type=Path)
    args=parser.parse_args()
    for path in args.files:
        check_file(path,args.finish)
