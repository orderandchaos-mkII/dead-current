#!/usr/bin/env python3
"""Build the local map catalogue from World Studio and the shipped client files."""
import argparse
import base64
import csv
import gzip
import io
import json
import struct
import subprocess
import tempfile
import zlib
from collections import Counter
from pathlib import Path

import models
from models import ROOT, OUTPUT, compact, rounded, encode
import plates

# Preserve the last placement snapshot for each retired district. An
# archived map must never silently disappear from the reuse index.
DISTRICTS = {
    'switchyard': 'switchyard', 'breakwater-docks': 'breakwater', 'meridian-ward': 'meridian',
    'highcross': 'highcross', 'blackpine': 'blackpine'
}
KEEP = {'highcross', 'blackpine'}
PREFIX = 'window.DCMaps.push('


def packed_map(stem):
    """Count triangles with a direct art reference. Indirect shader samples
    (e.g. paint, puddles, window reflections) are intentionally excluded."""
    with gzip.open(ROOT/f'docs/play/data/{stem}.bin.gz', 'rb') as mesh:
        groups, vertices = map(int, struct.unpack('<2f', mesh.read(8)))
        mesh.seek(groups*24, 1)
        if not (0 < groups <= 4096 and 0 < vertices < 2**24 and vertices % 3 == 0):
            raise ValueError(f'Invalid V16 header for {stem}')
        counts = Counter()
        remaining = vertices
        shared = paged = False
        while remaining:
            n = min(remaining, 3*65536)
            data = mesh.read(n*16)
            if len(data) != n*16:
                raise ValueError('Short mesh in '+stem)
            if remaining == vertices:
                shared = data[13:16] in (b'DCI', b'DCP')
                paged = data[13:16] == b'DCP'
            mat = data[12::48]
            tag = data[15::48]
            for code in (109, 111, 112):
                start = mat.find(code)
                while start != -1:
                    slot = 8+tag[start]//4 if code == 109 else 20+tag[start]
                    counts[f'wallInk:{slot}'] += 1
                    start = mat.find(code, start+1)
            for code in range(20, 44):
                counts[f'prints:{code-20}'] += mat.count(code)
            remaining -= n
        models = copies = local = expanded = 0
        if shared:
            mesh.seek(2048*2048*4, 1)
            magic, models, expected, instances = struct.unpack('<4s3I', mesh.read(16))
            if magic != b'DCI1' or models > 4096:
                raise ValueError('Invalid shared geometry in '+stem)
            # Instanced props do not carry any of the print-sheet material IDs.
            for _ in range(models):
                n, placements = struct.unpack('<2I', mesh.read(8))
                if n % 3 or not n or not placements:
                    raise ValueError('Invalid model in '+stem)
                local += n
                copies += placements
                expanded += n*placements
                mesh.seek(n*24 + placements*32, 1)
            if (local, copies) != (expected, instances):
                raise ValueError('Short model table in '+stem)
        if paged:
            magic, size, pages = struct.unpack('<4s2I', mesh.read(12))
            if magic != b'DCP1' or size != 8192*3 or pages != (vertices+size-1)//size:
                raise ValueError('Invalid page index in '+stem)
            if len(mesh.read((pages+1)*4)) != (pages+1)*4:
                raise ValueError('Short page index in '+stem)
        if mesh.read(1):
            raise ValueError('Unexpected mesh tail in '+stem)
    return dict(stem=stem, batches=groups, triangles=vertices//3, sharedModels=models,
                placementsShared=copies, sharedTriangles=local//3, expandedTriangles=expanded//3,
                paged=paged,
                prints={k:v for k,v in counts.items() if v})


def snapshot(d):
    placements = []
    for p in d['placements']:
        # -1 authored exterior, -2 solver exterior, non-negative site index.
        site = p['building'] if p['building'] is not None else -1-int(p['automatic'])
        placements.append([p['key'], *rounded(p['transform']), site, p['level'], int(p['layer'])])
    index = {s['address']: i for i, s in enumerate(d['sites'])}
    fittings = []
    for p in d['fitted']:
        fittings.append(['fitted:'+p['id'], *rounded(p['transform']), index[p['address']], p['level'], 1, p['triangles']])
    d['fitted'] = fittings
    for s, plans in zip(d['sites'], d.pop('plans'), strict=True):
        s['point'] = rounded(s['point'])
        s['size'] = rounded(s['size'])
        s['corner'] = rounded(s['corner'])
        s['height'] = round(s['height'], 4)
        s['angle'] = round(s['angle'], 6)
        if len(s['floors']) != s['levels']:
            raise ValueError('Incomplete address '+s['address'])
        for floor, plan in zip(s['floors'], plans, strict=True):
            if floor['title'] != plan['title']:
                raise ValueError('Different plans for '+s['address'])
            for k in ('cells','walls','edges','stair'):
                floor[k] = plan[k]
            floor['dividers'] = [rounded(rect) for key,rect in zip(plan['models'],plan['kit'],strict=True)
                                 if key in ('partition','door-return')]
            floor['stock'] = [idx for idx, *_ in plan['stock']]
    d['placements'] = placements
    d['stock'] = [[round(x, 4) if isinstance(x, float) else x for x in r] for r in d['stock']]
    d.update(packed_map(DISTRICTS[d['id']]))
    return d


def district_data(raw):
    current = {d['id']: d for d in raw['maps']}
    if extra := current.keys()-DISTRICTS.keys():
        raise ValueError(f'Add new districts and game mesh names to DISTRICTS: {extra}')
    result = []
    for key in DISTRICTS:
        if key in KEEP:
            if key not in current:
                raise ValueError('Missing live district '+key)
            d = snapshot(current[key])
        else:
            # Studio may still export a retired scene for asset reuse. Its
            # last shipped mesh counts live in the snapshot, never in play/.
            source = (OUTPUT/f'data/{key}.js').read_text()
            if not source.startswith(PREFIX):
                raise ValueError('Missing archive '+key)
            b64 = json.loads(source[len(PREFIX):].strip().removesuffix(')'))
            d = json.loads(zlib.decompress(base64.b64decode(b64)))
        if d['id'] != key:
            raise ValueError('Wrong district '+key)
        result.append(d)
    return result


def join(rows, maps):
    keys = {row['key'] for row in rows}
    if len(keys) != len(rows):
        raise ValueError('Duplicate inventory key')
    counters = []
    for d in maps:
        usage = Counter(p[0] for p in d['placements'] if not p[0].startswith('container:'))
        usage.update(p[0] for p in d['fitted'])
        usage.update('container:'+r[2] for r in d['stock'] if 'container:'+r[2] in keys)
        usage.update('building:'+s['key'] for s in d['sites'])
        for kind in ('ground', 'wall'):
            usage.update({kind+':'+k:v for k,v in d[kind].items()})
        usage.update(d['prints'])
        if missing := (usage.keys() | {p[0] for p in d['placements']})-keys:
            raise ValueError(f'Preserve these referenced models before retiring a map: {missing}')
        for p in d['placements'] + d['fitted']:
            if p[6] >= 0 and p[7] >= d['sites'][p[6]]['levels']:
                raise ValueError('Out of range floor '+str(p))
        counters.append(usage)
    for row in rows:
        if any(not (ROOT/p).is_file() for p in row['paths']):
            raise ValueError('Missing source in '+row['key']+' '+str(row['paths']))
        row['paths'] = list(dict.fromkeys(row['paths']))
        if row['type'] in ('workshop', 'pickup'):
            continue
        if row['type'] == 'material' and (row['mask'] or row['sampler']=='floorFinish'):
            continue
        row['uses'] = [c[row['key']] for c in counters]
        if row['type'] != 'material':
            recent = any(u for u,d in zip(row['uses'], maps) if d['id'] in KEEP)
            old = any(u for u,d in zip(row['uses'], maps) if d['id'] not in KEEP)
            row['scope'] = ('shared' if old else 'large') if recent else ('small' if old else 'unused')


def model_csv(rows, maps):
    output = io.StringIO()
    writer = csv.writer(output, lineterminator='\n')
    writer.writerow(['key','name','bank','group','cost_type','triangles','far','open','open_far',
                     'width_m','height_m','depth_m','authored_hulls','sockets','shelves','scope',
                     *[m['title'] for m in maps],'sources'])
    for r in sorted(rows, key=lambda r:r['key']):
        if r['type'] not in ('model','workshop','pickup','fitted'):
            continue
        lod = r.get('lod',{})
        unit = 'Studio' if r['type']=='model' else 'Workshop'
        if lod:
            unit = 'Find bank'
        elif r['type'] == 'fitted':
            unit = 'Fitted example'
        elif r['key']=='prop:crate':
            unit = 'Studio proxy'
        writer.writerow([r['key'],r['title'],r['bank'],r['group'],unit,r['triangles'],
                         lod.get('closedFar',''),lod.get('openNear',''),lod.get('openFar',''),
                         *r['bounds'],len((r.get('cover') or {}).get('boxes',[])),
                         len(r.get('ports',[])),len(r.get('surfaces',[])),r.get('scope','untracked'),
                         *r.get('uses',['']*len(maps)),' | '.join(r['paths'])])
    return output.getvalue()


def archive_csv(rows, maps):
    entries = [r for r in rows if r.get('scope')=='small']
    output = io.StringIO()
    writer = csv.writer(output, lineterminator='\n')
    writer.writerow(['type','key','name','group','unit',*[m['title'] for m in maps],
                     'model_triangles','example_triangles','sources'])
    for r in sorted(entries, key=lambda r:(r['type'],r['group'],r['title'])):
        unit = dict(model='placements', building='sites', wall='segments', ground='strokes')[r['type']]
        writer.writerow([r['type'],r['key'],r['title'],r['group'],unit,*r['uses'],
                         r.get('triangles',''),r.get('sample',''),' | '.join(r['paths'])])
    return output.getvalue()


def measurements():
    """Read the dated measurements. A map rebuild cannot refresh timings."""
    def pair(name):
        runs = {}
        with (OUTPUT/name).open() as source:
            for row in csv.DictReader(source):
                key = row['district'], row['profile'], row['resolution']
                pair = runs.setdefault(key, {})
                if row['schedule'] in pair:
                    raise ValueError(f'Duplicate schedule in {name} for {key}')
                pair[row['schedule']] = row
        if not runs or any(set(p) != {'original','staggered'} for p in runs.values()):
            raise ValueError(f'Each baseline in {name} needs a matching replay')
        return {key: dict(p['staggered'], original=p['original']['opening_peak_ms'])
                for key, p in runs.items()}

    payload = Counter()
    with (OUTPUT/'graphics-allocations.csv').open() as source:
        for r in csv.DictReader(source):
            payload[r['district'], r['profile'], r['resolution']] += int(r['bytes'])
    def current(name, history):
        recent = {}
        with (OUTPUT/name).open() as source:
            for row in csv.DictReader(source):
                if row.get('visibility', 'after') != 'after':
                    continue
                key = row['district'], row['profile'], row['resolution']
                if key in recent or key not in history:
                    raise ValueError(f'Unexpected profile in {name} for {key}')
                prior = history[key]
                recent[key] = dict(row, original=prior['original'],
                                   staggered=prior['opening_peak_ms'],
                                   prior_p95=prior.get('p95_ms'))
        if recent.keys() != history.keys():
            raise ValueError(f'Missing measurement in {name}')
        return recent

    native = current('visibility.csv', pair('frame-times.csv'))
    web = current('webgl-visibility.csv', pair('browser-times.csv'))
    if set(payload) != set(native) or set(web) != {k for k in native if k[1]=='High'}:
        raise ValueError('Mismatched native, browser or graphics measurements')
    return [dict(row, payload=payload[k], web=web.get(k)) for k, row in native.items()]


def handheld():
    """Keep the matched preset trials separate from the older visibility runs."""
    presets = ('Eco', 'Low', 'Medium', 'High', 'Ultra', 'Cinematic')
    districts = ('Highcross', 'Blackpine Works')
    with (OUTPUT/'graphics-presets.csv').open() as source:
        rows = list(csv.DictReader(source))
    keys = {(r['district'], r['profile']) for r in rows}
    if len(rows) != len(keys) or keys != {(d, p) for d in districts for p in presets}:
        raise ValueError('Expected one measurement per district and preset')
    for district in districts:
        routes = {(r['gpu'], r['journey'], r['runs'], r['frames']) for r in rows
                  if r['district'] == district}
        if len(routes) != 1:
            raise ValueError('Mismatched handheld replays for '+district)
    manifest = json.loads((ROOT/'docs/play/manifest.json').read_text())
    return dict(rows=rows, download=sum(f['bytes'] for f in manifest))


def build(folder, *, check_retirement=False):
    raw = json.loads((folder/'inventory.json').read_text())
    if check_retirement:
        raw['maps'] = [m for m in raw['maps'] if m['id'] in KEEP]
    bank = {}
    models.studio(raw, folder, bank)
    rows = raw['models']
    models.finds(rows, bank)
    rows.extend(models.fitted(raw, folder, bank))
    rows.extend(models.workshop(bank))
    maps = district_data(raw)
    rows.extend(models.brushes(raw, maps, folder, bank))
    materials, proofs = plates.catalogue(maps)
    rows.extend(materials)
    join(rows, maps)
    files = {
        'models.csv': model_csv(rows, maps),
        'small-map-assets.csv': archive_csv(rows, maps),
        'data/entries.js': 'window.DCEntries='+compact(rows)+'\n',
        'data/geometry.js': 'window.DCGeometry='+compact(bank)+'\n',
        'data/plates.js': 'window.DCPlates='+compact(proofs)+'\n',
        'data/timings.js': ('window.DCTimings='+compact(measurements())+'\n'
                            'window.DCHandheld='+compact(handheld())+'\n'),
    }
    for district in maps:
        files['data/'+district['id']+'.js'] = PREFIX+compact(encode(compact(district).encode()))+')\n'
    print('Library', dict(Counter(row['type'] for row in rows)))
    print('Studio model usage', dict(Counter(r['scope'] for r in rows if r['type']=='model')))
    print(f"{len(bank)} geometry previews, {len(proofs)} proof sheets, {sum(len(s.encode()) for s in files.values()):,} bytes")
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--input', type=Path, help='Reuse an existing --asset-catalogue export')
    parser.add_argument('--check', action='store_true', help='Fail if the version on disk is stale')
    parser.add_argument('--check-retirement', action='store_true',
                        help='Check the whole catalogue using saved surveys for the smaller maps')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        if not args.input:
            subprocess.run(['cargo','run','--offline','--release','--locked','--manifest-path',
                            str(ROOT/'tools/studio-rs/Cargo.toml'),'--','--asset-catalogue',temp], check=True)
        files = build(args.input or Path(temp), check_retirement=args.check_retirement)
    stale = []
    for name, content in files.items():
        path = OUTPUT/name
        if path.is_file() and path.read_bytes()==content.encode():
            continue
        if args.check or args.check_retirement:
            stale.append(name)
        else:
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_bytes(content.encode())
    if stale:
        raise SystemExit('Stale map catalogue: '+', '.join(stale))


if __name__ == '__main__':
    main()
