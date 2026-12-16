"""Catalogue, dependency selection and the DCI3 texture format. Standard library only."""
import binascii
import gzip
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import zlib

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT/'art/icons'
SRC = ROOT/'tools/stash'
CATALOGUE = json.loads((ART/'catalogue.json').read_text())
ITEMS = {r['key']: r for r in CATALOGUE}
FRAMES = ('Lumen', 'Vesper', 'Kite')
MODULES = ('Prism','Oracle','Reservoir','Flux','Hush','Surge','Echo','Glass','Torch')
SUPPLIES = tuple(ITEMS)[45:]
WEARABLES = tuple(ITEMS)[28:39]
RUNTIME = ROOT/'assets/items.bin.gz'
WIDTH, HEIGHT, PAD = 1024, 1024, 4
HEADER = struct.Struct('<4sHHHH')
RECORD = struct.Struct('<4B6H')
PNG = b'\x89PNG\r\n\x1a\n'

def slug(text):
    return re.sub('[^a-z0-9]', '', text.lower())

def filename(key):
    return key.lower().replace('.', '--')+'.png'

def digest(data):
    return hashlib.sha256(data).hexdigest()

def mesh_source():
    return json.loads(gzip.decompress((ART/'devices.json.gz').read_bytes()))

def job_keys():
    return list(ITEMS)+[key for key in mesh_source() if '.' in key]

def groups():
    result = {
        'weapons': FRAMES, 'mods': (*MODULES,'NightGlass','Liner'), 'ammo': tuple(ITEMS)[50:],
        'equipment': WEARABLES, 'evasion': SUPPLIES[:5],
        'food': ('Water','Ration'), 'electronics': ('Circuit','Recording','Cassette','Cell','Coil'),
    }
    for row in CATALOGUE:
        group = slug(row['group'])
        if group!='weaponsammo':
            result.setdefault(group, []).append(row['key'])
    return result

def select(names, categories):
    names = [a for value in names for a in value.split(',')]
    categories = [a for value in categories for a in value.split(',')]
    lookup = {slug(row[field]):row['key'] for row in CATALOGUE for field in ('name','key')}
    lookup.update({str(row['id']):row['key'] for row in CATALOGUE})
    selected = set()
    for name in names:
        if slug(name) not in lookup:
            raise ValueError(f'Unknown inventory item {name!r}. Run --list.')
        selected.add(lookup[slug(name)])
    available = groups()
    for name in categories:
        if slug(name)=='weaponsammo':
            selected.update(FRAMES)
            selected.update(available['ammo'])
            continue
        if slug(name) not in available:
            raise ValueError(f'Unknown group {name!r}. Choose from {", ".join(available)}.')
        selected.update(available[slug(name)])
    return [key for key in job_keys() if not selected or selected.intersection(key.split('.'))]

def dependencies(key):
    # A lens has two fitted silhouettes. The body, camera and pigments
    # participate in every mounted layer and its contact shadow.
    parts = key.split('.')
    if parts[0] in FRAMES:
        return [key] if len(parts)==1 or parts[1]=='body' else [key, parts[0]+'.body' if parts[0]!='Kite' else 'Kite']
    if key=='Glass':
        return ['Lumen.Prism','Lumen.Prism.Glass']
    if key in MODULES:
        return ['Lumen.'+key]
    return []

def read_lighting(path):
    rig=json.loads(path.read_text())
    def number(v):
        return type(v) in (float,int) and math.isfinite(v)
    if not isinstance(rig,dict):
        raise ValueError('Lighting preset must be a JSON object.')
    for key in ('key_direction','key_colour','fill_colour','rim_colour','bounce_colour','ink_colour','device_camera'):
        vector=rig.get(key)
        if not isinstance(vector,list) or len(vector)!=3 or not all(map(number,vector)):
            raise ValueError('Expected three finite values for '+key)
        if key.endswith('_colour') and (min(vector)<0 or max(vector)>(255 if key=='ink_colour' else 8)):
            raise ValueError('Invalid colour range for '+key)
    if not any(rig['device_camera'][:2]) or not any(rig['key_direction']):
        raise ValueError('Use a nonzero key direction and a camera off the vertical axis.')
    for key in ('samples_per_axis','outline','rim_strength','bounce_strength','contact_strength',
                'emission','contrast','exposure','hatching','wear','grain','device_roll_degrees'):
        if not number(rig.get(key)) or (key!='device_roll_degrees' and rig[key]<0):
            raise ValueError('Invalid setting for '+key)
    if not rig['exposure'] or not rig['contrast']:
        raise ValueError('Exposure and contrast must be positive.')
    s=rig['samples_per_axis']
    if not isinstance(s,int) or not 1<=s<=6 or not 0.25<=rig['outline']<=3:
        raise ValueError('Set samples_per_axis between 1 and 6 and outline between 0.25 and 3')
    return rig

def fingerprints(rig):
    native = mesh_source()
    geom = {k:digest(json.dumps(v).encode()) for k,v in native.items()}
    shared = [SRC/'bake.py', SRC/'studio.py', ROOT/'tools/blender-supplies.py']
    # A change to a CLI example in a module docstring cannot change a
    # pixel. Fingerprint the executable source, including shader string data.
    import ast
    def render_source(path):
        data=path.read_bytes()
        tree=ast.parse(data)
        if ast.get_docstring(tree) is not None:
            return b''.join(data.splitlines(keepends=True)[tree.body[0].end_lineno:])
        return data
    session = b''.join(hashlib.sha256(render_source(p)).digest() for p in shared)
    session += json.dumps(read_lighting(rig),sort_keys=True).encode()
    out = {}
    for key in job_keys():
        deps = dependencies(key)
        h = hashlib.sha256(session+key.encode())
        for mesh in deps:
            h.update(geom[mesh].encode())
        if not deps and key not in SUPPLIES:
            h.update((SRC/'primitives.py').read_bytes())
            h.update((SRC/('wearables.py' if key in WEARABLES else 'objects.py')).read_bytes())
        h.update(json.dumps(ITEMS[key.split('.')[0]]).encode())
        out[key]=h.hexdigest()
    return out

def png_bytes(w,h,rgba):
    def chunk(tag,data):
        return struct.pack('>I',len(data))+tag+data+struct.pack('>I',binascii.crc32(tag+data))
    if len(rgba)!=w*h*4:
        raise ValueError('Wrong RGBA byte count')
    rows=b''.join(b'\0'+rgba[y*w*4:(y+1)*w*4] for y in range(h))
    header=struct.pack('>IIBBBBB',w,h,8,6,0,0,0)
    return PNG+chunk(b'IHDR',header)+chunk(b'IDAT',zlib.compress(rows,9))+chunk(b'IEND',b'')

def pixels(data):
    """Read the studio's own straight-alpha, filter-zero PNG cache."""
    if data[:8]!=PNG or data[12:16]!=b'IHDR' or data[37:41]!=b'IDAT':
        raise ValueError('Wrong cache header')
    w,h,depth,kind,_,_,interlace=struct.unpack('>IIBBBBB',data[16:29])
    if not (0<w<=1024 and 0<h<=1024 and depth==8 and kind==6 and interlace==0):
        raise ValueError('Bad plate bounds')
    n=struct.unpack('>I',data[33:37])[0]
    raw=zlib.decompress(data[41:41+n])
    stride=4*w+1
    if len(raw)!=stride*h or any(raw[::stride]):
        raise ValueError('Unexpected scanlines')
    return w,h,b''.join(raw[start+1:start+stride] for start in range(0,len(raw),stride))

def read_manifest(cache):
    path=cache/'index.json'
    if not path.is_file():
        return {}
    return json.loads(path.read_text())

def fresh(cache,records,key,fingerprint):
    path=cache/filename(key)
    r=records.get(key,{})
    return (r.get('source')==fingerprint and path.is_file() and
            digest(path.read_bytes())==r.get('sha256'))

def code(key):
    names=key.split('.')
    host = 255 if len(names)==1 else ITEMS[names[0]]['id']
    item = ITEMS[names[0]]['id'] if len(names)==1 or names[1]=='body' else ITEMS[names[1]]['id']
    extra = 255 if len(names)<3 else ITEMS[names[2]]['id']
    return host,item,extra,0

def pack(files, records):
    """Keep four clear texels on every side. Tall sprites go first."""
    keys=job_keys()
    plates={}
    for key in keys:
        raw=files[key].read_bytes()
        if digest(raw)!=records[key]['sha256']:
            raise ValueError(f'{key} cache changed. Render that item again.')
        w,h,rgba=pixels(raw)
        x,y=records[key]['offset']
        if x<0 or y<0 or x+w>512 or y+h>512 or not any(rgba[3::4]):
            raise ValueError('Invalid bounds for '+key)
        plates[key]=(w,h,rgba,x,y)
    atlas=bytearray(WIDTH*HEIGHT*4)
    rows=[]
    rec={}
    for key in sorted(keys, key=lambda k:(-plates[k][1],-plates[k][0],k)):
        w,h,rgba,x,y=plates[key]
        row=next((r for r in rows if r[0]+w+2*PAD<=WIDTH),None)
        if row is None:
            top=rows[-1][1]+rows[-1][2]+2*PAD if rows else PAD
            row=[0,top,h]
            rows.append(row)
        u,v=row[0]+PAD,row[1]
        if u+w+PAD>WIDTH or v+h+PAD>HEIGHT:
            raise ValueError(f'Atlas full at {key}, row {v+h+PAD} / {HEIGHT}')
        row[0]+=w+2*PAD
        for j in range(h):
            at=4*((v+j)*WIDTH+u)
            atlas[at:at+4*w]=rgba[j*4*w:(j+1)*4*w]
        rec[key]=RECORD.pack(*code(key),u,v,w,h,x,y)
    header=HEADER.pack(b'DCI3',len(ITEMS),len(keys),WIDTH,HEIGHT)
    data=header+b''.join(rec[k] for k in keys)+atlas
    return gzip.compress(data,compresslevel=9,mtime=0), rows[-1][1]+rows[-1][2]+PAD

