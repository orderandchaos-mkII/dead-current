"""Fast-start a Blender H.264/AAC movie. No audio or video re-encoding.

This writer accepts the non-fragmented, 32-bit headers produced by the reel
encoder. Keep the priming delay in the edit list. Limit the final AAC packet's
presentation to the exact PCM sample count on the 24 fps picture timeline.
"""
from pathlib import Path
from struct import pack, unpack_from
import sys


def u32(data, offset):
    return unpack_from('>I', data, offset)[0]


def put32(data, offset, value):
    return data[:offset] + pack('>I',value) + data[offset+4:]


def boxes(data):
    offset = 0
    while offset < len(data):
        size = u32(data,offset)
        if size < 8 or offset + size > len(data):
            raise ValueError("Unexpected MP4 box")
        yield data[offset+4:offset+8], data[offset+8:offset+size]
        offset += size


def atom(kind, payload):
    return pack('>I', len(payload)+8) + kind + payload


def child(data, *path):
    for key in path:
        data, = [payload for kind,payload in boxes(data) if kind == key]
    return data


def describe(track):
    handler = child(track,b'mdia',b'hdlr')[8:12]
    mdhd = child(track,b'mdia',b'mdhd')
    table = child(track,b'mdia',b'minf',b'stbl')
    sample = child(table,b'stsd')[12:16]
    count = u32(child(table,b'stsz'),8)
    elst = child(track,b'edts',b'elst')
    if mdhd[0] or elst[0] or u32(elst,4)!=1:
        raise ValueError("Expected simple version 0 track headers")
    return handler, sample, count, u32(mdhd,12), u32(mdhd,16), u32(elst,12)


def faststart(src, dst, frames=720):
    atoms = list(boxes(src.read_bytes()))
    if [k for k,v in atoms] != [b'ftyp',b'free',b'mdat',b'moov']:
        raise ValueError('Expected a fresh Blender MP4 export')
    ftyp, free, stream, movie = [v for k,v in atoms]
    mvhd = child(movie,b'mvhd')
    timescale = u32(mvhd,12)
    assert mvhd[0] == 0 and timescale*frames%24 == 0
    ticks = timescale*frames//24
    tracks = [describe(t) for k,t in boxes(movie) if k==b'trak']
    (vh,video,nv,vr,vt,_), (ah,audio,na,ar,at,priming) = tracks
    assert (vh,video,nv)==(b'vide',b'avc1',frames) and vt*24 == frames*vr
    assert (ah,audio,ar)==(b'soun',b'mp4a',48000)
    assert priming==1024 and abs(na*1024-at)<=3
    samples = priming + ar*frames//24
    last = samples-(na-1)*1024
    if not 1 <= last <= 1024:
        raise ValueError('AAC tail is longer than a single packet')

    def rewrite(data, shift=0, sound=False):
        chunks=[]
        for k,v in boxes(data):
            if k in (b'trak', b'edts', b'mdia', b'minf', b'stbl'):
                nested = (describe(v)[0]==b'soun') if k==b'trak' else sound
                v = rewrite(v, shift, nested)
            elif k==b'mvhd':
                v = put32(v,16,ticks)
            elif k==b'tkhd':
                assert not v[0]
                v = put32(v,20,ticks)
            elif k==b'elst':
                v = put32(v,8,ticks)
            elif sound and k==b'mdhd':
                v = put32(v,16,samples)
            elif sound and k==b'stts':
                # One frame of delay, followed by 48kHz AAC-LC frames.
                v = pack('>6I',0,2,na-1,1024,1,last)
            elif k==b'stco':
                count = u32(v,4)
                assert len(v)==8+count*4
                v = v[:8]+b''.join(pack('>I',u32(v,i)+shift) for i in range(8,len(v),4))
            elif k==b'co64':
                raise ValueError("Expected a movie under 4GB")
            chunks.append(atom(k,v))
        return b''.join(chunks)

    delta = len(rewrite(movie))+8
    updated = rewrite(movie,delta)
    assert len(updated)+8==delta
    assert u32(child(updated,b'mvhd'),16)==ticks
    for k,t in boxes(updated):
        if k!=b'trak':
            continue
        h,codec,n,rate,dur,skip = describe(t)
        st = child(t,b'mdia',b'minf',b'stbl')
        assert u32(child(t,b'tkhd'),20)==ticks and u32(child(t,b'edts',b'elst'),8)==ticks
        times = child(st,b'stts')
        assert sum(u32(times,i)*u32(times,i+4) for i in range(8,len(times),8))==dur
        assert (dur-(skip if h==b'soun' else 0))*24 == rate*frames
        print(codec.decode(),n,'packets,',round(ticks/timescale,6),'seconds')
    with dst.open('wb') as file:
        for k,v in ((b'ftyp',ftyp),(b'moov',updated),(b'free',free),(b'mdat',stream)):
            file.write(atom(k,v))
    print(dst,dst.stat().st_size,'bytes')


if __name__ == '__main__':
    faststart(Path(sys.argv[1]),Path(sys.argv[2]),int(sys.argv[3]) if len(sys.argv)>3 else 720)
