"""Build and reopen the editable Blender asset shelf from local district GLBs.

blender -b --factory-startup --python-exit-code 1 -P tools/props-blender.py -- --output shelf.blend
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys

import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'tools'))
import retopology
from blender_shelf import arrange, save_library

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, default=root / 'captures/local/blender/Dead Current - District Props.blend')
args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
out = args.output.resolve()

# Display groups, not a file manifest. Fresh exports are included even before
# assigning them a family here. Port and surface metadata are sufficient for
# modular pipes and loot furniture.
families = {
    'Signal': 'terminal television mains service-lamp radio cassette-deck rotary-phone vhs',
    'Domestic': 'chair desk sofa cupboard kettle desk-fan ashtray laundry-rack suitcase locker',
    'Retail': 'till market-scale receipt-roll milk-crate shopping-basket chest-freezer shutter-chain '
              'bottle soda-can bottle-crate vending-machine cigarette-machine',
    'Storage': 'carton crate shelves pallet fuel-can bin trash toolbox parts-rack',
    'Furnishings': '',
    'Pipe network': '',
    'Utilities': 'service-panel circuit-badge pipe-elbow drum fuel-pump generator vent-box fuse-box wire-bundle cable-reel conduit',
    'Plant': 'punch-clock timecards welding-curtain oil-pan chain-hoist hand-truck pressure-gauge '
             'floodlight gas-canister gas-bottle welder welding-mask water-pump',
    'Workshop': 'lathe drill-press compressor motor gearbox flywheel rolling-cabinet pallet-jack',
    'Boiler room': 'boiler steam-pipes manifold reservoir cellar-doors hatch',
    'Street': 'payphone phone-booth parking-meter bus-shelter umbrella newsstand drain-grate road-lantern neon-sign',
    'Boundaries': 'mesh-fence sheet-fence timber-fence gate brick-wall broken-wall concrete-wall corner-post short-wall',
    'Chapel': 'pew altar lectern candles hymnal font organ',
    'Traffic': 'saloon motorbike tractor truck van garbage-truck',
    'Buildings': 'relay-shell',
    'Flood Authority': 'authority-flag watch-log sentry-radio ration-tin',
    'Couriers': 'service-cover silt-grate courier-knot',
    'Last ferry': 'lost-pram wheelchair stitched-rabbit toy-tug boombox letterboxes returned-mail',
}
groups = {name: family for family, names in families.items() for name in names.split()}
shelves = {family: [] for family in families}
documents = {}
for path in sorted((root / 'art/models/props').glob('*.glb')):
    buf = path.read_bytes()
    magic, version, size, length, chunk = struct.unpack_from('<4sIII4s', buf)
    if (magic, version, size, chunk) != (b'glTF', 2, len(buf), b'JSON'):
        raise ValueError(f'Invalid district GLB: {path}')
    doc = json.loads(buf[20:20 + length])
    node, = doc['nodes']
    name, extras = node['name'], node['extras']
    if name != path.stem or not extras.get('metres'):
        raise ValueError(f'Unexpected name or units: {path}')
    family = ('Pipe network' if extras.get('ports') else 'Furnishings' if extras.get('surfaces')
              else groups.get(name, 'Other'))
    shelves.setdefault(family, []).append(path)
    documents[name] = doc
if not documents:
    raise ValueError('No district GLBs found. Run node tools/export-props.cjs first.')


def blender(point):
    """glTF +Y up, +Z forward becomes Blender +Z up, -Y forward."""
    x, y, z = point
    return Vector((x, -z, y))


def anchors(extras):
    for port in extras.get('ports', ()):
        yield 'port_' + port['name'], blender(port['position']), blender(port['direction']), port['radius']
    for i, xyz in enumerate(extras.get('surfaces', ()), 1):
        yield f'surface_{i:02}', blender(xyz), Vector((0, 0, 1)), 0.


def attach(obj, shelf, extras):
    # Child empties follow transforms in the workshop. Mesh custom properties
    # keep the same local coordinates available on single-object asset imports.
    for key, position, direction, radius in anchors(extras):
        marker = bpy.data.objects.new(f'{obj.name}.{key}', None)
        shelf.objects.link(marker)
        marker.parent = obj
        marker.location = position
        marker.empty_display_type = 'SINGLE_ARROW' if radius else 'PLAIN_AXES'
        marker.empty_display_size = radius * 1.5 if radius else .105
        marker.rotation_mode = 'QUATERNION'
        marker.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(direction)
        marker.hide_render = True
        marker.show_in_front = True
        obj[key] = list(position)
        if radius:
            marker['radius_m'] = radius
            obj[key + '_direction'] = list(direction)
            obj[key + '_radius_m'] = radius
    if extras.get('clearance'):
        w, h, d = extras['clearance']
        obj['clear_xyz_m'] = [float(w), float(d), float(h)]


bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.name = 'District workshop'
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1
pigments = {}
rows = []
for family, paths in shelves.items():
    if not paths:
        continue
    shelf = bpy.data.collections.new(family)
    scene.collection.children.link(shelf)
    for path in paths:
        name = path.stem
        extras = documents[name]['nodes'][0]['extras']
        bpy.ops.object.select_all(action='DESELECT')
        if 'FINISHED' not in bpy.ops.import_scene.gltf(filepath=str(path), import_shading='NORMALS',
                                                       merge_vertices=False):
            raise ValueError('Failed to load ' + name)
        obj, = [o for o in bpy.context.selected_objects if o.type == 'MESH']
        for c in list(obj.users_collection):
            c.objects.unlink(obj)
        shelf.objects.link(obj)
        obj.name = obj.data.name = name
        if obj.data.validate():
            raise ValueError('Invalid geometry: ' + name)
        for slot in obj.material_slots:
            key = slot.material.name.split('.')[0]
            slot.material = pigments.setdefault(key, slot.material)
        retopology.rebuild(obj)
        obj.asset_mark()
        obj.asset_data.description = f"{family} / {extras['triangles']} triangles / local GLB"
        for tag in [family, 'Kestrel', 'Silt Marsh']:
            obj.asset_data.tags.new(tag)
        attach(obj, shelf, extras)
    rows.append([bpy.data.objects[p.stem] for p in paths])
for material in list(bpy.data.materials):
    if not material.users:
        bpy.data.materials.remove(material)

arrange(rows)
save_library(out)
bpy.ops.wm.open_mainfile(filepath=str(out), load_ui=False)

# Verify after serialization, including material assignment and axis mapping.
meshes = {obj.name: obj for obj in bpy.data.objects if obj.type == 'MESH'}
assert meshes.keys() == documents.keys()
total = Counter()
for name, obj in meshes.items():
    doc = documents[name]
    extras = doc['nodes'][0]['extras']
    retopology.check(obj.data)
    triangles = obj.data.loop_triangles
    assert obj.asset_data and len(triangles) == extras['triangles'], name
    assert all(t.area > 1e-9 for t in triangles), name
    assert abs(min(v.co.z for v in obj.data.vertices)) < .00001, name
    normals = obj.data.corner_normals
    assert all(t.normal.dot(normals[i].vector) > .999 for t in triangles for i in t.loops), name
    expected = Counter()
    for prim in doc['meshes'][0]['primitives']:
        material = doc['materials'][prim['material']]['name']
        expected[material] += doc['accessors'][prim['indices']]['count'] // 3
    assert expected == Counter(obj.material_slots[t.material_index].material.name for t in triangles), name
    total['triangles'] += len(triangles)
    total['quads'] += sum(p.loop_total == 4 for p in obj.data.polygons)
    for key, position, direction, radius in anchors(extras):
        marker = bpy.data.objects[f'{name}.{key}']
        assert marker.parent == obj and (marker.location-position).length < 1e-5, marker.name
        assert (marker.rotation_quaternion @ Vector((0, 0, 1))-direction).length < 1e-5, marker.name
        assert (Vector(obj[key])-position).length < 1e-5, marker.name
        if radius:
            assert abs(marker['radius_m'] - radius) < 1e-6, marker.name
        total['ports' if radius else 'surfaces'] += 1
print(f"Reopened {len(meshes)} editable district assets in {len(rows)} groups, "
      f"{total['quads']} quads, {total['triangles']} render triangles, "
      f"{total['ports']} pipe sockets, {total['surfaces']} loot surfaces")
