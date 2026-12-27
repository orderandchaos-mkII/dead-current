"""Read the live asset banks. Preview coordinates never replace the authoring data."""
import base64
import gzip
import json
import re
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STUDIO = 'tools/studio-rs/src/'
MODELS = 'art/models/Dead Current - '
OUTPUT = ROOT / 'design/maps/catalogue'


def compact(value):
    return json.dumps(value, ensure_ascii=False, separators=(',', ':'), allow_nan=False)


def encode(data):
    return base64.b64encode(zlib.compress(data, 9)).decode('ascii')


def rounded(numbers):
    return [round(n, 5) for n in numbers]


def studio_triangles(raw, stride):
    """AssetMesh uses ten floats per vertex. A composed Vertex adds a layer."""
    face = struct.Struct('<' + str(3 * stride) + 'f')
    for f in face.iter_unpack(raw):
        pos = f[0:3] + f[stride:stride+3] + f[2*stride:2*stride+3]
        yield pos, tuple(max(0, min(255, round(c*255))) for c in f[6:9])


def geometry(bank, key, triangles):
    # Flat preview: XYZ relative to the centre in 16 bits per axis, RGB per
    # triangle. Retain each mesh pivot so assembled rooms stay in register.
    faces = list(triangles)
    if not faces or key in bank:
        raise ValueError(f'Empty or repeated preview {key}')
    lo, hi = [], []
    for axis in range(3):
        values = [n for p, _ in faces for n in p[axis::3]]
        lo.append(min(values))
        hi.append(max(values))
    centre = [(a+b)*0.5 for a, b in zip(lo, hi)]
    size = [b-a for a, b in zip(lo, hi)]
    unit = max(size)/65534
    pack = struct.Struct('<9h3B').pack
    blob = bytearray()
    for pos, colour in faces:
        blob.extend(pack(*(round((v-centre[j % 3])/unit) for j, v in enumerate(pos)), *colour))
    bank[key] = [rounded(centre), unit, encode(blob)]
    return dict(bounds=rounded(size), triangles=len(faces), center=rounded(centre))


def glb_info(path):
    data = (ROOT / path).read_bytes()
    magic, version, length, size, kind = struct.unpack_from('<4sIII4s', data)
    if (magic, version, length, kind) != (b'glTF', 2, len(data), b'JSON'):
        raise ValueError(path)
    return json.loads(data[20:20+size])['nodes'][0]['extras']


def model_sources(model, fittings, limits):
    src, name = model['key'].split(':')
    model['type'] = 'model'
    model['bank'] = {'prop': 'District Props', 'street': 'Street Works',
                     'review': 'Review' if model['packed'] else 'Studio fittings',
                     'container': 'Containers'}[src]
    if src == 'prop':
        glb = f'art/models/props/{name}.glb'
        extra = glb_info(glb)
        model.update({k: extra[k] for k in ['surfaces', 'clearance', 'ports'] if k in extra})
        model['limit'] = limits[name]
        model['paths'] = [glb, 'tools/prop-kit.cjs', MODELS+'District Props.blend']
        if 'ports' in model:
            model['paths'].append('art/PIPEWORK.md')
    elif src == 'container':
        model['paths'] = ['art/containers/catalogue.json', MODELS+'Finds.blend',
                          'src/loot-art.cpp', 'tools/loot-meshes.py']
    elif model['packed']:
        model['paths'] = ['art/streets/'+('library.js' if src == 'street' else 'new-props.js'),
                          MODELS+'Street Works.blend']
    else:
        match = re.search(r'\(\s*"'+re.escape(name)+r'"\s*,\s*"[^"]+"\s*,\s*"[^"]+"\s*,\s*(\w+)::', fittings)
        if match:
            model['paths'] = [STUDIO+'fixtures/fittings/'+match[1]+'.rs', STUDIO+'fixtures/fittings.rs']
        elif name in ('operator-island', 'line-relays'):
            model['paths'] = [STUDIO+'exchange.rs', STUDIO+'fixtures.rs']
        else:
            model['paths'] = [STUDIO+('fixtures/fittings.rs' if '"'+name+'"' in fittings else 'fixtures.rs')]


def studio(raw, folder, bank):
    fittings = (ROOT / STUDIO / 'fixtures/fittings.rs').read_text()
    readme = (ROOT / 'art/models/props/README.md').read_text()
    limits = {k: int(v) for k, v in re.findall(r'^\| \[([^]]+)\].*?\| \d+ \| (\d+) \|', readme, re.M)}
    topology = json.loads((ROOT/'docs/atlas/topology/index.js').read_text().split('=', 1)[1])
    views = {(m['library'], m['name']): m['view'][:2] for m in topology['assets']}
    with (folder/'models.bin').open('rb') as stream:
        for m in raw['models']:
            key = m['key']
            src, name = key.split(':')
            blob = stream.read(m['triangles']*120)
            if len(blob) != m['triangles']*120:
                raise ValueError(f'Truncated geometry for {key}')
            m['placementBounds'] = rounded(m['placementBounds'])
            if m['cover'] is not None:
                m['cover'] = {k: [rounded(b) for b in v] for k, v in m['cover'].items()}
            model_sources(m, fittings, limits)
            m['view'] = views.get(('Street Works' if src != 'prop' else 'District Props', name), [31, 19])
            if src == 'container':
                # The game has a four-way LOD/state matrix for each pickup.
                # Keep the simple Studio proxy cost as a separate number.
                m['proxy'] = m.pop('triangles')
                continue
            m.update(geometry(bank, key, studio_triangles(blob, 10)))
        if stream.read(1):
            raise ValueError('Unconsumed Studio geometry')


def workshop(bank):
    entries = []
    for file, group, source in [('frontages', 'Frontages', 'tools/frontages.py'),
                                ('crossings', 'Crossings', 'tools/thresholds.py')]:
        path = f'art/models/native/{file}.json.gz'
        library = json.loads(gzip.decompress((ROOT/path).read_bytes()))
        for name, mesh in sorted(library.items()):
            key = file+':'+name
            v = mesh['v']
            shapes = ((v[a]+v[b]+v[c], mesh['p'][k][:3]) for a, b, c, k in mesh['t'])
            row = dict(key=key, title=name.replace('-', ' ').capitalize(), group=group, bank='Workshop',
                       type='workshop', view=[26, 19], paths=[MODELS+group+'.blend', path, source, 'tools/facades.cjs'])
            row.update(geometry(bank, key, shapes))
            for field in ('floor', 'lamp'):
                if mesh.get(field):
                    row[field] = mesh[field]
            entries.append(row)
    return entries


def finds(models, bank):
    """Decode DCF1 sealed/open states and near/far geometry, as in loot-art.cpp."""
    catalogue = json.loads((ROOT/'art/containers/catalogue.json').read_text())
    cases = {entry['id']: 'container:'+entry['pool'] for entry in catalogue}
    pickups = {m['id']: m for m in json.loads((ROOT/'art/icons/catalogue.json').read_text())}
    data = gzip.decompress((ROOT/'assets/finds.bin.gz').read_bytes())
    magic, limit, count, edge, paints = struct.unpack_from('<4s4H', data)
    if magic != b'DCF1' or pickups[limit]['key'] != 'RelaySlip':
        raise ValueError('Unexpected pickup bank version')
    offset = 12 + edge*edge*3*paints
    facet = struct.Struct('<9h6H4B')
    lookup = {r['key']: r for r in models}
    for _ in range(count):
        k, opened, near, far = struct.unpack_from('<4H', data, offset)
        offset += 8
        if k < limit:
            item = pickups[k]
            key = 'pickup:'+item['key']
            model = dict(type='pickup', bank='Loose finds', key=key, title=item['name'],
                         group=item['group'].title(), view=[32, 28],
                         paths=[MODELS+'Finds.blend', 'art/icons/catalogue.json', 'src/finds.cpp'])
            models.append(model)
        else:
            key = cases[k-limit]
            model = lookup[key]
        lod = model.setdefault('lod', {})
        for far_view, n in enumerate((near, far)):
            variant = ('open' if opened else 'closed')+('Far' if far_view else 'Near')
            part = key if not opened and not far_view else key+'/'+variant
            faces = []
            for _ in range(n):
                v = facet.unpack_from(data, offset)
                offset += facet.size
                rgb = list(v[-4:-1])
                # Sample printed faces for a representative tint in the flat preview.
                if v[-1] >= 45:
                    u, t = (sum(v[i:15:2])//3 * edge // 65536 for i in (9, 10))
                    index = 12 + ((v[-1]-45)*edge*edge+t*edge+u)*3
                    rgb = [round(a*b/255) for a, b in zip(rgb, data[index:index+3])]
                faces.append(([p/4096 for p in v[:9]], rgb))
            meta = geometry(bank, part, faces)
            lod[variant] = n
            if key == part:
                model.update(meta)
    if offset != len(data) or any(len(lookup[k].get('lod', {})) != 4 for k in cases.values()):
        raise ValueError('Incomplete pickup variants')


def brushes(raw, maps, folder, bank):
    results = []
    current = {m['id'] for m in raw['maps']}
    archived = None
    # These authored modules branch on landmark keys. Keep the parts that
    # only exist on a roof, service bay or facade discoverable from the brush.
    modules = {STUDIO+file+'.rs': (ROOT/STUDIO/(file+'.rs')).read_text()
               for file in ('mesh_builder/frontages','mesh_builder/heritage','mesh_builder/meridian',
                            'mesh_builder/works','mesh_builder/interiors','landmarks/quay','landmarks/freight')}
    for category, specs in raw['brushes'].items():
        for spec in specs:
            name = spec['id']
            key = category+':'+name
            spec.update(key=key, type=category, bank='Studio brushes',
                        paths=[STUDIO+'catalogue.rs', STUDIO+'mesh_builder.rs'])
            if category == 'ground':
                spec['group'] = 'Water' if spec['water'] else 'Roads' if spec['road'] else 'Surfaces'
                spec['paths'].extend([STUDIO+'streets.rs', STUDIO+'road_solver.rs'])
            else:
                path = folder/(('wall-' if category == 'wall' else '')+name+'.bin')
                # Studio retains the smallest real shell in rotation. When
                # that address is retired, preserve its original preview too.
                sites = [(m, s) for m in maps for s in m['sites']
                         if category == 'building' and s['key'] == name and s['triangles']]
                district, site = min(sites, key=lambda pair: pair[1]['triangles'], default=(None, None))
                if district and district['id'] not in current:
                    if archived is None:
                        previous = (OUTPUT/'data/geometry.js').read_text()
                        archived = json.loads(previous.removeprefix('window.DCGeometry='))
                    bank[key] = archived[key]
                    spec['sample'] = site['triangles']
                    if len(zlib.decompress(base64.b64decode(bank[key][2]))) != spec['sample']*21:
                        raise ValueError('Archived shell differs from its floor survey: '+key)
                else:
                    sample = geometry(bank, key, studio_triangles(path.read_bytes(), 11))
                    spec['sample'] = sample['triangles']
                spec['view'] = [27, 19] if category == 'building' else [25, 14]
                spec['height'] = round(spec['height'], 3)
                if category == 'building':
                    spec['paths'].append(STUDIO+'rooms.rs')
                    spec['paths'].extend(p for p,text in modules.items() if '"'+name+'"' in text)
                    if site:
                        costs = [s['triangles'] for _,s in sites]
                        if spec['sample'] != min(costs):
                            raise ValueError('Incorrect shell for '+key)
                        spec['range'] = [min(costs), max(costs)]
                        spec['example'] = site['address']
                else:
                    spec['thickness'] = round(spec['thickness'], 3)
                    spec['paths'].append(STUDIO+'urban_wfc.rs')
            results.append(spec)
    return results


def fitted(raw, folder, bank):
    """These are generated by the two district interiors passes. They are
    named in floor plans but are not entries in the Studio prop palette."""
    groups = {
        'domestic':'fitted-galley ottoman video-recorder single-bed television-bay',
        'high_street':'pinball turntable enlarger light-table trial-lenses clocks sewing-machine flower-stall fryer tea-urn room-keys luggage sign-jig pneumatic-post gauge-bank model-railway prosthetic-bench',
        'furniture':'mobile-stacks planter-bench reeded-screen twin-terminals mail-trolley tape-drives curtained-bed',
        'instruments':'signal-desk',
        'care':'patient-trolley', 'rail':'ticket-machine', 'trade':'fruit-crates',
    }
    more = {part:module for module, names in groups.items() for part in names.split()}
    results = []
    for d in raw['maps']:
        costs = {}
        for item in d['fitted']:
            costs.setdefault(item['id'], []).append(item['triangles'])
        for name, uses in sorted(costs.items()):
            district = d['id']
            key = 'fitted:'+name
            short = name.removeprefix('hc-')
            if district == 'highcross':
                files = [STUDIO+'highcross/'+fn+'.rs' for fn in ['joinery', 'fittings']]
                if short in more:
                    files.append(STUDIO+'highcross/'+more[short]+'.rs')
            else:
                files = [STUDIO+'blackpine/fitout.rs']
                if name=='tubular-bunk':
                    files.append(STUDIO+'blackpine/dorms.rs')
            raw_geo = (folder/f'fit-{district}-{name}.bin').read_bytes()
            row = dict(type='fitted', key=key, title=short.replace('-',' ').capitalize(),
                       group=d['title'], bank='Built-in fittings', paths=files,
                       view=[28,22], costs=[min(uses),max(uses)])
            row.update(geometry(bank,key,studio_triangles(raw_geo, 11)))
            if row['triangles'] != uses[0]:
                raise ValueError('Bad fitting specimen '+key)
            results.append(row)
    return results
