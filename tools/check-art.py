#!/usr/bin/env python3
"""Check production art on disk, including final packed files. No renderer required."""
import gzip
import json
import re
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/stash'))
import catalog as cat

ART = ROOT / 'art'
ASSETS = ROOT / 'assets'
WEB = ROOT / 'docs/media'


def require(condition, what):
    if not condition:
        raise ValueError(str(what))


def unique_files(paths, magic):
    seen = {}
    for p in paths:
        raw = p.read_bytes()
        require(raw.startswith(magic) and len(raw) > 100, p)
        if magic == b'RIFF':
            require(raw[8:12] == b'WEBP', p)
        fingerprint = cat.digest(raw)
        require(fingerprint not in seen, f'{p} duplicates {seen.get(fingerprint)}')
        seen[fingerprint] = p
    return len(seen)


def icons():
    folder = cat.ART / 'plates'
    manifest = cat.read_manifest(folder)
    keys = cat.job_keys()
    require(set(keys) == manifest.keys(), 'Module and item manifest mismatch')
    files = {k: folder / cat.filename(k) for k in keys}
    rebuilt, _ = cat.pack(files, manifest)
    require(gzip.decompress(rebuilt) == gzip.decompress(cat.RUNTIME.read_bytes()), 'Stale inventory atlas')
    unique_files((files[k] for k in cat.ITEMS), cat.PNG)
    # The browser preview exports the combinations in its fits table. The
    # independent 3D armoury reads the complete set from the device meshes.
    script = (ROOT / 'docs/catalogue.js').read_text()
    web = json.loads(script.split('window.DCData=')[1].strip().rstrip(';'))
    items = [item['key'] for item in web['items']]
    require(items == list(cat.ITEMS), 'Browser item catalogue order')
    preview = set(items)
    for frame, *fields in web['fits']:
        parts = [items[i] if i >= 0 else None for i in fields[:web['partCount']]]
        if parts[0]:
            preview.add(items[frame] + '.body')
        for slot, part in enumerate(parts):
            if part and part != 'Glass':
                suffix = ('.Glass' if slot == 0 and parts[3] == 'Glass' else
                          '.Lance' if slot == 2 and parts[8] == 'Lance' else '')
                preview.add(f'{items[frame]}.{part}{suffix}')
    require(preview == web['sprites'].keys() and preview <= files.keys(), 'Browser fitted layers')
    unique_files((WEB / 'items' / files[k].with_suffix('.webp').name for k in preview), b'RIFF')
    print(f'{len(cat.ITEMS)} distinct items and {len(keys)-len(cat.ITEMS)} native overlays. '
          f'All {len(preview)} browser plates present.')


def loot():
    data = gzip.decompress((ASSETS / 'finds.bin.gz').read_bytes())
    magic, limit, n, side, textures = struct.unpack_from('<4s4H', data)
    require(magic == b'DCF1' and limit == cat.ITEMS['RelaySlip']['id'], 'Pickup header')
    at = 12 + textures * side ** 2 * 3
    records = {}
    for _ in range(n):
        k, state, near, far = struct.unpack_from('<4H', data, at)
        require((k, state) not in records and near > 0 and far > 0, (k, state, near, far))
        at += 8
        records[k, state] = tuple(cat.digest(data[at+34*a:at+34*b]) for a, b in [(0, near), (near, near+far)])
        at += 34 * (near + far)
    require(at == len(data), 'Truncated pickup data')
    boxes = json.loads((ART / 'containers/catalogue.json').read_text())
    for box in boxes:
        k = limit + box['id']
        sealed, searched = records.pop((k, 0)), records.pop((k, 1))
        require(all(a != b for a, b in zip(sealed, searched)), box['name'])
    source = (ROOT / 'src/finds.cpp').read_text()
    table = source.split('Table tables[]={')[1].split('};')[0]
    active = set(re.findall(r'\{(\w+),\d+\}', table))
    require(all(k < limit and state == 0 for k, state in records), 'Invalid pickup index')
    present = {cat.CATALOGUE[k]['key'] for k, _ in records}
    relics = set(re.findall(r'k==(\w+)', source.split('bool isSurfaceItem')[1].split('return true')[0]))
    require(present == active | relics, f'Check loose mesh keys {sorted(present ^ (active | relics))}')
    print(f'{len(boxes)} containers with sealed and searched meshes. {len(active)} ordinary loose items '
          f'and {len(relics)} relics. All have near and far models.')


def cast():
    src = (ROOT / 'src/archive.hpp').read_text()
    names = re.findall(r'"([\w-]+)"', src.split('stems[] = {')[1].split('};')[0])
    forms = re.findall(r'"([\w-]+)"', src.split('formName[forms]={')[1].split('};')[0])
    subjects = names + forms[1:]
    for category, folders in [
        ('heads', ['headshots', 'aftershock/heads']),
        ('figures', ['ink-traders', 'characters', 'horrors', 'authority', 'aftershock/figures'])
    ]:
        plates = []
        for s in subjects:
            matches = [ART / folder / (s+'.png') for folder in folders if (ART / folder / (s+'.png')).is_file()]
            require(len(matches) == 1, f'{s} needs one {category} source, got {matches}')
            plates.extend(matches)
        unique_files(plates, cat.PNG)
        unique_files((WEB / category / (s+'.webp') for s in subjects), b'RIFF')
    data = (ASSETS / 'folio.bin').read_bytes()
    require(data[:4] == b'DCF8', 'Recheck directory layout')
    # Each entry is a compressed palette and independent pixel array.
    pages = [(len(names), 672), (len(names), 448), (len(names), 672), (len(forms), 672),
             (len(forms), 448), (10, 448), (8, 448)]
    start = 4 + 4*sum(n for n, h in pages)
    offset = 4
    for view, (n, height) in enumerate(pages):
        for i in range(n):
            end, = struct.unpack_from('<I', data, offset)
            offset += 4
            empty = (view == 2 and i >= 3) or (view in (3, 4) and not i)
            require(start <= end <= len(data) and (end == start) == empty, (view, i))
            if not empty:
                require(len(zlib.decompress(data[start:end])) == 768+448*height, (view, i))
            start = end
    require(start == len(data), 'Extra pages')
    print(f'{len(subjects)} matched full bodies and portraits. All archive blocks decoded.')
    require(data == (ROOT / 'docs/play/data/folio.bin').read_bytes(), 'Repack browser folio')


def world():
    def glb(folder):
        models = sorted((ART / 'models' / folder).glob('*.glb'))
        for path in models:
            raw = path.read_bytes()
            require(struct.unpack_from('<4sII', raw) == (b'glTF', 2, len(raw)), path)
            size, kind = struct.unpack_from('<I4s', raw, 12)
            require(kind == b'JSON' and json.loads(raw[20:20+size])['meshes'], path)
        return models
    props = glb('props')
    still = [f.stem for f in props if (ART / 'prop-studies' / (f.stem+'.png')).is_file()]
    print(f'{len(props)} prop GLBs, {len(still)} same-name prop paintings')
    humans = {p.stem for p in glb('skinned')}
    require({p.stem for p in glb('native')} == {f'{k}-lod{d}' for k in humans for d in (0, 1, 2)}, 'Human distances')
    near = {p.stem for p in glb('throughborn')}
    visitors = {s[:-5] for s in near}
    require(near == {f'{k}-lod{d}' for k in visitors for d in (0, 2)}, 'Visitor distances')
    print(f'{len(humans)} fitted outfits and {len(visitors)} visitor export pairs')
    for archive in ('crossings', 'frontages'):
        parts = json.loads(gzip.decompress((ART / 'models/native' / (archive+'.json.gz')).read_bytes()))
        require(parts and all(parts.values()), archive)
        print(archive, len(parts))
    prints = gzip.decompress((ASSETS / 'prints.bin.gz').read_bytes())
    require(len(prints) == 24*256*256*3, 'World prints')
    require(len({prints[p:p+196608] for p in range(0,len(prints),196608)}) == 24, 'Duplicate prints')


if __name__ == '__main__':
    icons()
    loot()
    cast()
    world()
