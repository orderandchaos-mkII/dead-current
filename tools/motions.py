#!/usr/bin/env python3
"""Bake the eight reviewed glTF skins into one small native motion bank.
Only the fixed Dead Current skeleton, four loopable actions and local outfits
are accepted. The shipped game needs no glTF parser or authoring tools.
"""
import argparse
import gzip
import importlib.util
import math
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT/'art/models/skinned'
DEST = ROOT/'assets/motions.bin.gz'
spec = importlib.util.spec_from_file_location("human", ROOT/"tools/rig-reference.py")
rig = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rig)
require = rig.require
OUTFITS = ['lamplighter', 'mire-runner', 'switchback', 'linekeeper',
           'courier', 'warden', 'constable', 'marsh-patrol']
# Fixed-point coefficients in column-major order. Four affine columns,
# three components per column, one set per bone and frame.
def bake(doc, arrays):
    skin = doc['skins'][0]
    ids = skin['joints']
    require(ids == list(range(26)), 'Unknown joint order')
    nodes = doc['nodes']
    parent = {kid:i for i,n in enumerate(nodes) for kid in n.get('children', [])}
    require(set(parent)==set(ids[1:]) and all(parent[i]<i for i in parent),'Non-hierarchical skin')
    ibm = arrays[skin['inverseBindMatrices']]
    bank = bytearray()
    animations = {anim['name']:anim for anim in doc['animations']}
    for name,frames in rig.CLIPS.items():
        anim = animations[name]
        channels = {}
        for c in anim['channels']:
            sampler=anim['samplers'][c['sampler']]
            key=(c['target']['node'], c['target']['path'])
            times=arrays[sampler['input']]
            require(sampler.get('interpolation')=='LINEAR' and len(times)==frames+1
                    and all(abs(t[0]-i/30)<.00001 for i,t in enumerate(times)), name+' timing')
            channels[key]=arrays[sampler['output']]
        require(len(channels)==26, name+' missing channels')
        bank.extend(struct.pack('<H',frames))
        # Frame N duplicates frame zero. Interpolate over the loop in C++.
        for f in range(frames):
            global_pose=[]
            for i in ids:
                def channel(kind):
                    return channels[i,kind][f] if (i,kind) in channels else nodes[i][kind]
                m=rig.matrix(channel('translation'),channel('rotation'))
                if i: m=rig.multiply(global_pose[parent[i]],m)
                global_pose.append(m)
                final=rig.multiply(m,ibm[i])
                bank.extend(struct.pack('<12h',*(round(v*8192) for j,v in enumerate(final) if (j&3)!=3)))
    return bank


def srgb(v):
    return round(min(1,max(0,12.92*v if v<=.0031308 else 1.055*v**(1/2.4)-.055))*255)


def compress_mesh(doc, arrays):
    vertices,indices,lookup=bytearray(),[],{}
    stride=struct.Struct('<3h3b3BB4B4B')
    for group in doc['meshes'][0]['primitives']:
        material=doc['materials'][group['material']]
        emissive=int(any(material.get('emissiveFactor',[])))
        attrs=group['attributes']
        data=[arrays[attrs[key]] for key in ('POSITION','NORMAL','COLOR_0','JOINTS_0','WEIGHTS_0')]
        require(len({len(a) for a in data})==1,'Mismatched buffers')
        remap=[]
        for pos,n,col,bones,weights in zip(*data):
            require(abs(sum(weights)-1)<.00001 and all(0<=b<26 for b in bones),'Bad weight')
            w=[round(v*255) for v in weights]
            w[w.index(max(w))]+=255-sum(w)
            packed=stride.pack(*(round(v*8192) for v in pos),*(round(v*127) for v in n),
                               *(srgb(v) for v in col),emissive,*bones,*w)
            if packed not in lookup:
                lookup[packed]=len(lookup)
                vertices.extend(packed)
            remap.append(lookup[packed])
        indices.extend(remap[i] for i, in arrays[group['indices']])
    require(0<len(lookup)<8192 and 0<len(indices)<20000 and len(indices)%3==0,
            'Outfit exceeds the field model budget')
    return struct.pack('<HH',len(lookup),len(indices))+vertices+struct.pack(f'<{len(indices)}H',*indices)


def build():
    data=bytearray(b'DCM1')
    reference=None
    for stem in OUTFITS:
        doc,arrays=rig.unpack((SRC/(stem+'.glb')).read_bytes())
        # Source files must genuinely use the same binds and animation keys.
        shared = 1 + len(rig.CLIPS) * 27
        signature=(doc['nodes'][:26], doc['skins'], doc['animations'], arrays[:shared])
        if reference is None:
            reference = signature
            data.extend(bake(doc,arrays))
        require(reference==signature,stem+' has a different rig or clips')
        data.extend(compress_mesh(doc,arrays))
    return bytes(data)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true')
    options=parser.parse_args()
    raw=build()
    if options.check:
        require(gzip.decompress(DEST.read_bytes())==raw,'Stale motion bank')
    else:
        packed=gzip.compress(raw,compresslevel=9,mtime=0)
        require(gzip.decompress(packed)==raw,'Compression failure')
        DEST.write_bytes(packed)
    print(f'Eight skins, {len(rig.CLIPS)} shared actions. {DEST.stat().st_size:,} bytes on disk, {len(raw):,} bytes decoded.')
