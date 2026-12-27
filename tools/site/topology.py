"""Export the editable libraries to the Field Atlas, one surface and two sets of edges.

blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/site/topology.py
Append -- --check to compare with the checked-in viewer data without writing.
"""
import base64
import csv
import gzip
import json
import math
from pathlib import Path
import re
import struct
import sys

import bpy

ROOT = Path(__file__).resolve().parents[2]
MODELS = ROOT / 'art/models'
DEST = ROOT / 'docs/atlas/topology'
sys.path.insert(0, str(ROOT / 'tools'))
from retopology import face_edges, input_edges, require


# The first three rows match captures/Retopology.webp, including the run pose.
# The remaining five give one example from each other library.
FEATURED = {
    ('Characters', 'Lamplighter  /  Fitted'): (41, 10),
    ('District Props', 'boiler'): (32, 16),
    ('Stash', 'Lumen'): (22, 18),
    ('Creatures', 'kiln-lod0'): (26, 18),
    ('Street Works', 'trawler'): (49, 17),
    ('Finds', 'Tackle box / Open / Near'): (30, 27),
    ('Frontages', 'rail-lamp'): (30, 14),
    ('Crossings', 'flood-wheel'): (25, 12),
}
LIBRARIES = ['Characters', 'Creatures', 'District Props', 'Street Works',
             'Stash', 'Finds', 'Frontages', 'Crossings']
# Some source meshes face away from the rest of their library. Look down
# the length of the detached sight pairs to show both pieces at useful scale.
ANGLES = {
    'Creatures': {'choir-lod0': (202, 12), 'undertide-lod0': (161, 13),
                  'claw • close': (66, 43), 'claw • mid': (66, 43)},
    'District Props': {'drain-grate': (20, 44), 'silt-grate': (20, 44),
                       'hatch': (24, 44), 'vhs': (23, 41), 'hymnal': (26, 43)},
    'Crossings': {'sluice-banks': (59, 21), 'flood-sills': (46, 25),
                  'wax-circle': (30, 51), 'rail-bed': (30, 32)},
}
CAST = json.loads((ROOT / 'docs/atlas/cast.js').read_text().split('window.CastTable = ')[1])
ITEMS = {v['key']: v['name'] for v in json.loads((ROOT / 'art/icons/catalogue.json').read_text())}


def encoded(data):
    return base64.b64encode(gzip.compress(data, compresslevel=6, mtime=0)).decode('ascii')


def swatch(linear):
    return bytes(round(255*min(max(v, 0), 1)**(1/2.2)) for v in linear[:3])


def normal(vector):
    return struct.pack('<3b', *(round(127*v) for v in vector))


def geometry(obj, mesh, paint_count):
    """Little-endian stream. The viewer uses the same triangle for all three columns.

    Counts (2H), local points (3f each), then per triangle two bytes (edge
    masks, 1-based paint layer) and three corners. A corner has the vertex
    index (H), split normal (3b), then sRGB (3B) or UV (2H) for painted finds.
    """
    original = input_edges(obj.data)
    rebuilt = face_edges(mesh)
    require(len(original) == len(rebuilt), obj.name + ' changed triangulation in pose')
    require(sum(m.bit_count() for m in original) == len(original) + 2*mesh['dc_source_counts'][1],
            obj.name + ' invalid input edges')
    data = bytearray(struct.pack('<HH', len(mesh.vertices), len(rebuilt)))
    for vertex in mesh.vertices:
        data.extend(struct.pack('<3f', *vertex.co))
    layers = [mat.get('dc_layer', -1)+1 for mat in mesh.materials]
    materials = [swatch(mat.diffuse_color) for mat in mesh.materials]
    colour = mesh.color_attributes.active_color
    tint = [swatch(v.color) for v in colour.data] if colour else None
    normals = [normal(v.vector) for v in mesh.corner_normals]
    facets = obj.modifiers.get('Render facets')
    uv = mesh.uv_layers.active
    for tri in mesh.loop_triangles:
        i, mat = tri.index, tri.material_index
        layer = layers[mat]
        require(0 <= layer <= paint_count, obj.name + ' invalid paint index')
        data.extend((original[i] | rebuilt[i] << 3, layer))
        for vertex, loop in zip(tri.vertices, tri.loops):
            data.extend(struct.pack('<H', vertex))
            data.extend(normal(tri.normal) if facets else normals[loop])
            if layer:
                u, v = uv.data[loop].uv
                data.extend(struct.pack('<2H', *(round(min(1, max(0, x))*65535) for x in (u, v))))
            else:
                data.extend(tint[loop] if tint else materials[mat])
    return encoded(bytes(data))


def label_and_camera(project, obj):
    raw = obj.name
    title, *variant = re.split(r'\s+[/•]\s+', raw)
    angles = (31, 20)
    if project == 'Characters':
        angles = (30, 10)
    elif project == 'Creatures':
        if 'anatomy' in obj:
            title = title.capitalize()
            variant = ['Anatomy', variant[0].capitalize()]
            angles = (35, 21)
        else:
            name, level = raw.rsplit('-lod', 1)
            title = CAST.get(name, {}).get('name', name.title())
            variant = ['LOD '+level]
            angles = (28, 14)
    elif project == 'Street Works':
        entry = json.loads(obj.get('dc_street') or obj['dc_review'])
        title, angles = entry['title'], entry['view']
        if 'dc_review' in obj:
            variant = ['Review']
    elif project == 'Stash':
        key = raw.split('.')[0]
        title = ITEMS[key]
        if raw.endswith('.irons'):
            variant = ['Iron sights']
        x, y, z = obj['dc_camera']
        angles = [round(math.degrees(v), 1) for v in
                  (math.atan2(x, -y), math.atan2(z, math.hypot(x, y)), obj['dc_roll'])]
        if variant:
            angles = (74 if key in ('Kite', 'Morrow', 'Vesper') else 78, 8)
    elif project == 'Finds':
        if 'Source' in obj:
            title = raw.rsplit('-', 1)[0].replace('-', ' ').capitalize()
            variant = ['Textured source']
        elif 'dc_item' in obj:
            title = ITEMS[title]
        elif 'dc_index' not in obj and 'Local' not in variant:
            variant.append('Workshop')
        angles = (32, 30)
    else:
        title = raw.replace('-', ' ').capitalize()
        if project == 'Frontages':
            angles = (20, 12)
    angles = ANGLES.get(project, {}).get(raw, angles)
    return title, ' · '.join(variant), FEATURED.get((project, raw), angles)


def collect(report, paint_count):
    by_name = {}
    for project in LIBRARIES:
        path = MODELS / f'Dead Current - {project}.blend'
        bpy.ops.wm.open_mainfile(filepath=str(path), load_ui=False, use_scripts=False)
        if project == 'Characters':
            # Evaluate all fitted skins on the same animation frame. Native
            # reference poses are separate, already posed meshes.
            for col in bpy.data.collections:
                if col.name.endswith('/  Skins'):
                    for child in col.children:
                        child.hide_viewport = False
            bpy.context.scene.frame_set(308)
        graph = bpy.context.evaluated_depsgraph_get()
        for obj in bpy.data.objects:
            if obj.type != 'MESH' or not obj.asset_data:
                continue
            key = project, obj.name
            mesh = obj.evaluated_get(graph).data if obj.find_armature() else obj.data
            v0, f0, q0 = obj.data['dc_source_counts']
            v, f = len(mesh.vertices), len(mesh.polygons)
            q = sum(poly.loop_total == 4 for poly in mesh.polygons)
            require(report.pop(key) == [v0, v, f0, f, q0, q, f-q, f+q], obj.name + ' stale mesh report')
            title, variant, view = label_and_camera(project, obj)
            slug = re.sub(r'[^a-z0-9]+', '-', '-'.join(key).lower()).strip('-')
            row = dict(id=slug, library=project, name=obj.name, title=title, variant=variant, view=view,
                       inputVertices=v0, vertices=v, inputFaces=f0, faces=f, inputQuads=q0, quads=q)
            by_name[key] = row, geometry(obj, mesh, paint_count)
        print(project, 'exported', flush=True)
    require(not report, f'Missing models {list(report)}')
    require(len({r['id'] for r, _ in by_name.values()}) == len(by_name), 'Repeated asset ID')
    return [by_name.pop(k) for k in FEATURED] + list(by_name.values())


def generate():
    # Only include the five downsampled paints, never source images or file paths.
    bank = gzip.decompress((ROOT / 'assets/finds.bin.gz').read_bytes())
    magic, _, _, side, count = struct.unpack_from('<4s4H', bank)
    require(magic == b'DCF1' and side == 512, 'Unknown paint bank')
    stride = side*side*3
    paint = [encoded(bank[12+i*stride:12+(i+1)*stride]) for i in range(count)]
    with (MODELS / 'topology.csv').open(newline='') as stream:
        reader = csv.reader(stream)
        next(reader)
        report = {(project, name): list(map(int, fields)) for project, name, *fields in reader}
    entries = collect(report, count)
    # Small script chunks work over file:// as well as under the Pages subpath.
    # A visitor downloads only the groups they scroll into.
    size = 16
    index = dict(libraries=LIBRARIES, blockSize=size, assets=[row for row, _ in entries])
    compact = lambda data: json.dumps(data, separators=(',', ':'), ensure_ascii=False)
    files = {'index.js': 'Field.topologyIndex='+compact(index)+'\n',
             'paint.js': 'Field.topologyPaint='+compact(paint)+'\n'}
    for i in range(0, len(entries), size):
        values = [data for _, data in entries[i:i+size]]
        files[f'{i//size:02}.js'] = f'Field.topologyBlocks[{i//size}]='+compact(values)+'\n'
    return files


if __name__ == '__main__':
    require(bpy.app.background and not bpy.data.filepath, 'Start with an empty background session')
    check = '--' in sys.argv and '--check' in sys.argv[sys.argv.index('--')+1:]
    files = generate()
    if not check:
        DEST.mkdir(exist_ok=True)
    for name, text in files.items():
        path = DEST / name
        if check:
            require(path.read_text() == text, 'Stale viewer data '+name)
        elif not path.exists() or path.read_text() != text:
            path.write_text(text)
    require({p.name for p in DEST.glob('*.js')} == files.keys(), 'Unexpected topology data files')
    print('Verified', len(files), 'files,', sum(len(t.encode()) for t in files.values()), 'bytes')
