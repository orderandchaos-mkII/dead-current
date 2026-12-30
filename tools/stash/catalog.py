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
FRAMES = ('Lumen','Vesper','Kite','Keel','Shrike','Morrow','Breaker','Toll')
SIDEARMS = ('Kite','Morrow')
MODULES = ('Prism','Oracle','Reservoir','Flux','Hush','Surge','Echo','Glass','Torch',*tuple(ITEMS)[78:95],
           'QuickMag','WellMag','SpineMag','HeelMag','DuskCoil','RedlineCoil')
AMMO = (*tuple(ITEMS)[50:56],*tuple(ITEMS)[76:78],*tuple(ITEMS)[95:103])
SUPPLIES = tuple(ITEMS)[45:53]
TROPHIES = tuple(row['key'] for row in CATALOGUE if row['group'].upper()=='SPECIMENS')
EXTRAS = tuple(ITEMS)[53:71]+tuple(k for k in TROPHIES if k not in tuple(ITEMS)[53:71])
WEARABLES = tuple(ITEMS)[28:39]
WORKSHOP = tuple(k for k in ITEMS if k.startswith('Mat') or ITEMS[k]['group']=='KEYS')
RUNTIME = ROOT/'assets/items.bin.gz'
WIDTH, HEIGHT, PAD = 1024, 2048, 4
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
        'weapons': FRAMES, 'mods': (*MODULES,'NightGlass','Liner'), 'ammo': AMMO,
        'research': TROPHIES, 'paper': tuple(ITEMS)[61:69], 'cursed': ('RedReel','DiverBell'),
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
        return [key] if len(parts)==1 or parts[1]=='body' else [key, parts[0]+'.body']
    if key=='Glass':
        return ['Lumen.Prism','Lumen.Prism.Glass']
    if key in MODULES:
        return [module_mesh(key)]
    return []

def module_mesh(key):
    # Use an appropriate host for each ammunition family. The fitted
    # versions use the same source mesh with a different translation.
    host={'Choke':'Breaker','WellMag':'Keel','SpineMag':'Shrike','HeelMag':'Morrow'}.get(key,'Lumen')
    return host+'.'+key

def frame_cameras(native):
    """Fit a single camera to the full set of silhouettes, including
    extended barrels. Keep the camera fixed while editing the Blender shelf."""
    limits={k:[[math.inf]*3,[-math.inf]*3] for k in FRAMES}
    for key,triangles in native.items():
        low,high=limits[key.split('.')[0]]
        for t in triangles:
            for i in range(3):
                low[i]=min(low[i],t[i],t[i+3],t[i+6])
                high[i]=max(high[i],t[i],t[i+3],t[i+6])
    cameras={}
    for frame,(low,high) in limits.items():
        centre=[(l+h)*.000005 for l,h in zip(low,high)]
        # A compact pistol with an optic and a magazine can be taller
        # than the original width-based crop. Leave extra vertical space
        # for the slight tilt of the shared camera.
        w,h=(228,176) if frame in SIDEARMS else (292,216)
        span=max((high[0]-low[0])*.0000107,(high[2]-low[2])*.0000115*w/h)
        cameras[frame]=centre,span
    return cameras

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
    cameras = frame_cameras(native)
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
        frame=key.split('.')[0]
        if frame in cameras:
            h.update(json.dumps(cameras[frame]).encode())
        if not deps and key not in SUPPLIES:
            h.update((SRC/'primitives.py').read_bytes())
            module='specimens' if key in EXTRAS else 'wearables' if key in WEARABLES else 'loads' if key in AMMO else 'workshop' if key in WORKSHOP else 'objects'
            h.update((SRC/(module+'.py')).read_bytes())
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

def layout(plates):
    """Place each crop against the first open lower edge. Adjacent images
    share one transparent gutter. Reserve an equal gutter at the sheet edge."""
    def arrange(order):
        # Retain the maximal free rectangles, including overlapping options.
        # Sorting by y then x leaves the result independent of set iteration.
        free={(PAD,PAD,WIDTH,HEIGHT*2)}
        placed={}
        for key in order:
            w,h=plates[key][:2]
            x,y=min(( (l,t) for l,t,r,b in free if r-l>=w+PAD and b-t>=h+PAD ),
                    key=lambda p:(p[1],p[0]),default=(0,HEIGHT*2))
            right,bottom=x+w+PAD,y+h+PAD
            if bottom>HEIGHT:
                return None
            placed[key]=(x,y)
            options=set()
            for l,t,r,b in free:
                if r<=x or l>=right or b<=y or t>=bottom:
                    options.add((l,t,r,b))
                    continue
                if x>l: options.add((l,t,x,b))
                if y>t: options.add((l,t,r,y))
                if right<r: options.add((right,t,r,b))
                if bottom<b: options.add((l,bottom,r,b))
            free={(l,t,r,b) for l,t,r,b in options if not any(
                i<=l and j<=t and m>=r and n>=b and (i,j,m,n)!=(l,t,r,b) for i,j,m,n in options)}
        return placed
    # Edits to a single mesh can change the best placement order.
    for metric in (lambda w,h:w+h, min, lambda w,h:w*h, lambda w,h:h, max, lambda w,h:w+2*h):
        order=sorted(plates,key=lambda k:(-metric(*plates[k][:2]),-plates[k][0],k))
        positions=arrange(order)
        if positions is not None:
            return positions
    raise ValueError(f'Atlas full. Cannot place {len(plates)} crops within {WIDTH} x {HEIGHT}')

def pack(files, records):
    """Keep four clear texels on every side."""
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
    positions=layout(plates)
    rec={}
    height=0
    for key in keys:
        w,h,rgba,x,y=plates[key]
        u,v=positions[key]
        height=max(height,v+h+PAD)
        for j in range(h):
            at=4*((v+j)*WIDTH+u)
            atlas[at:at+4*w]=rgba[j*4*w:(j+1)*4*w]
        rec[key]=RECORD.pack(*code(key),u,v,w,h,x,y)
    header=HEADER.pack(b'DCI3',len(ITEMS),len(keys),WIDTH,HEIGHT)
    data=header+b''.join(rec[k] for k in keys)+atlas
    return gzip.compress(data,compresslevel=9,mtime=0), height
