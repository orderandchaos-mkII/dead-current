"""Check the editable libraries against the model sources. Run in background Blender.

blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tests/blender-topology.py
Pass -- --write to update the per-asset report after a deliberate rebuild.
"""
import csv
import gzip
import io
import json
from collections import Counter
from pathlib import Path
import runpy
import sys
import tempfile

import bpy
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
MODELS = ROOT / 'art/models'
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/stash')]
import catalog
from retopology import (check, exposed_faces, face_edges, input_edges, rebuild, require,
                        surface, triangle_order, weights)


def check_edge_cases():
    """Distinguish a render split, a UV seam and two moving panels."""
    a, b, c, d = (0, 0, 0), (1, 0, 0), (1, 1, 0), (0, 1, 0)
    for kind, vertices, faces in [('panel', 4, 1), ('uv', 4, 2), ('paint', 4, 2),
                                  ('section', 6, 2), ('weight', 6, 2), ('point', 6, 2)]:
        mesh = bpy.data.meshes.new(kind)
        obj = bpy.data.objects.new(kind, mesh)
        bpy.context.collection.objects.link(obj)
        coords = [a, b, c, a, c if kind != 'point' else (-1, 0, 0), d]
        mesh.from_pydata(coords, [], [(0, 1, 2), (3, 4, 5)])
        if kind == 'uv':
            mesh.uv_layers.new().data[3].uv = (.75, .5)
        elif kind == 'paint':
            mesh.color_attributes.new('ink', 'BYTE_COLOR', 'CORNER').data[3].color = (1, 0, 0, 1)
        elif kind == 'section':
            mesh.attributes.new('dc_section', 'INT', 'FACE').data[1].value = 1
        elif kind == 'weight':
            obj.vertex_groups.new(name='hinge').add([3, 4, 5], 1, 'REPLACE')
        mesh.update()
        before = surface(mesh)
        rebuild(obj)
        require((len(mesh.vertices), len(mesh.polygons)) == (vertices, faces), kind)
        require(surface(mesh) == before, kind + ' data')
        if kind == 'uv':
            require(sum(e.use_seam for e in mesh.edges) == 1, 'UV seam')
    require(not exposed_faces('join', [([0, 1, 2], 0, 0), ([1, 0, 2], 0, 0)]), 'Internal cap')

    # A sloped pentagon and two triangles sharing a panel. Their original
    # edges must remain identifiable after the triangles are reordered.
    mesh = bpy.data.meshes.new('Original outlines')
    obj = bpy.data.objects.new(mesh.name, mesh)
    bpy.context.collection.objects.link(obj)
    mesh.from_pydata([a, b, c, d, (1.5, .5, .125), (0, -1, 0), (1, -1, 0)], [],
                     [(2, 3, 0, 1, 4), (0, 5, 6), (6, 1, 0)])
    mesh.update()

    def outlines(masks):
        return Counter((tuple(mesh.vertices[t.vertices[k]].co), tuple(mesh.vertices[t.vertices[(k+1) % 3]].co))
                       for t, mask in zip(mesh.loop_triangles, masks)
                       for k in range(3) if mask & (1 << k))

    original = outlines(face_edges(mesh))
    rebuild(obj)
    require(original == outlines(input_edges(mesh)), 'Lost authoring boundaries')
    require(original != outlines(face_edges(mesh)), 'Expected a rebuilt panel')


def compare_glb(obj, path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(path), import_shading='NORMALS')
    added = set(bpy.data.objects) - before
    ref, = [o for o in added if o.type == 'MESH' and (not obj.find_armature() or o.find_armature())]
    src, mesh = ref.data, obj.data
    if path.parent.name == 'rig':
        # The monochrome solid viewport needs the mannequin's material
        # colours on its corners to display it alongside the painted skins.
        colour = src.color_attributes.new('Color', 'BYTE_COLOR', 'CORNER')
        for poly in src.polygons:
            for j in poly.loop_indices:
                colour.data[j].color = src.materials[poly.material_index].diffuse_color
    require(surface(src) == surface(mesh), obj.name + ' GLB surface or corner data')

    # Split normals use Blender's angular encoding. Compare the directions
    # of corresponding corners after the welded mesh has been saved and read.
    order = triangle_order(src)
    a, b = src.corner_normals, mesh.corner_normals
    for key, (i, turn) in triangle_order(mesh).items():
        j, start = order[key]
        original, actual = src.loop_triangles[j].loops, mesh.loop_triangles[i].loops
        require(all(a[original[k-start]].vector.dot(b[actual[k-turn]].vector) > .9999
                    for k in range(3)), obj.name + ' GLB normals')
    if obj.find_armature():
        return ref
    for old in added:
        bpy.data.objects.remove(old, do_unlink=True)


def compare_poses(skins):
    # Drive a fresh GLB and its editable counterpart with the same rig. Map
    # split render vertices by bind position AND weight, including the seams.
    def bind(vertex):
        return tuple(vertex.co), weights(vertex)

    def evaluated(obj, deps):
        vertices = obj.evaluated_get(deps).data.vertices
        xyz = np.empty(3*len(vertices), dtype=np.float32)
        vertices.foreach_get('co', xyz)
        return xyz.reshape(-1, 3)

    scene = bpy.context.scene
    for collection in bpy.data.collections:
        if collection.name.endswith('/  Skins'):
            for child in collection.children:
                child.hide_viewport = False
    pairs = []
    for obj, ref in skins:
        arm = obj.find_armature()
        require(ref.vertex_groups.keys() == obj.vertex_groups.keys(), obj.name + ' bone order')
        ref.parent = arm
        for mod in ref.modifiers:
            if mod.type == 'ARMATURE':
                mod.object = arm
        index = {bind(v): v.index for v in obj.data.vertices}
        require(index.keys() == {bind(v) for v in ref.data.vertices}, obj.name + ' bind data')
        pairs.append((obj, ref, [index[bind(v)] for v in ref.data.vertices]))

    frames = [1, 23, 50, 96, 97, 104, 122, 156, 157, 187, 216, 217, 258, 300, 301, 305,
              346, 349, 379, 408, 409, 418, 471, 480, 481, 493, 504, 505, 517, 528]
    for frame in frames:
        scene.frame_set(frame)
        deps = bpy.context.evaluated_depsgraph_get()
        for obj, ref, ids in pairs:
            require(obj.visible_get() and ref.visible_get(), obj.name + ' hidden skin')
            delta = evaluated(obj, deps)[ids] - evaluated(ref, deps)
            require(np.linalg.norm(delta, axis=1).max() < 1e-6, f'{obj.name} deformation at {frame}')
    print(f'Checked {len(skins)} skins across {len(frames)} frames')


def check_bank(export, name):
    with tempfile.TemporaryDirectory() as temp:
        restored = Path(temp) / name
        export(restored)
        require(gzip.decompress(restored.read_bytes()) ==
                gzip.decompress((ROOT / 'assets' / name).read_bytes()), name + ' changed')


def check_anatomy_precision(pack):
    # Both inputs are valid in Blender and fail only after coordinate packing.
    for points in [[(0, 0, 0), (.005, .000025, 0), (.01, 0, 0)],
                   [(x, y, z) for z in (0, .00001) for x, y in ((0, 0), (1, 0), (0, 1))]]:
        mesh = bpy.data.meshes.new('Precision test')
        try:
            mesh.from_pydata(points, [], [(i, i+1, i+2) for i in range(0, len(points), 3)])
            mesh.update()
            check(mesh)
            try:
                pack(mesh, bytearray())
            except ValueError as error:
                require('packed triangle' in str(error), str(error))
            else:
                raise AssertionError('Accepted invalid quantized anatomy')
        finally:
            bpy.data.meshes.remove(mesh)


def check_finds(objects):
    tools = runpy.run_path(str(ROOT / 'tools/loot-meshes.py'))
    boxes = tools['TYPES']
    layers = sum('source' in entry for entry in boxes)
    require(len([i for i in bpy.data.images if i.packed_file]) == layers, 'Missing paint')
    for obj in objects:
        if 'Source' in obj:
            require(obj.data.uv_layers, obj.name + ' paint UVs')
        if 'dc_index' in obj:
            k, limit = obj['dc_index'], tools['SURFACE_ITEMS']
            if k < limit:
                require(obj['dc_item'] == catalog.CATALOGUE[k]['key'], obj.name)
            else:
                require(obj['dc_pool'] == boxes[k-limit-1]['pool'], obj.name)
    workshop = [o for o in objects if 'dc_index' not in o]
    require(len(workshop) == 2*len(boxes) + 3*layers, 'Container workshop')
    check_bank(tools['export_library'], 'finds.bin.gz')


def check_facets():
    # Evaluate the render-only fixed diagonal on an in-memory copy of each
    # open scene. Check every UV, colour, face material and section again.
    for scene in bpy.data.scenes:
        bpy.context.window.scene = scene
        changed = []
        for obj in scene.objects:
            mod = obj.modifiers.get('Render facets')
            if mod:
                require(mod.show_render and not mod.show_viewport, obj.name + ' facet visibility')
                mod.show_viewport = True
                changed.append(obj)
        deps = bpy.context.evaluated_depsgraph_get()
        for obj in changed:
            evaluated = obj.evaluated_get(deps).data
            require(all(p.loop_total == 3 for p in evaluated.polygons)
                    and surface(obj.data) == surface(evaluated), obj.name + ' render facets')


def coverage(project, objects, glbs):
    skins = []

    def match(folder, group, source=lambda obj: obj['Source']):
        for obj in group:
            path = MODELS / folder / Path(source(obj)).name
            require(path in glbs, obj.name + ' missing or duplicate GLB')
            glbs.remove(path)
            ref = compare_glb(obj, path)
            if ref is not None:
                skins.append((obj, ref))

    if project == 'Characters':
        for family in ('skinned', 'rig', 'native'):
            match(family, [o for o in objects if Path(o['Source']).parent.name == family])
        require(len(skins) == 1 + len(list((MODELS / 'skinned').glob('*.glb'))), 'Character skins')
        compare_poses(skins)
    elif project == 'District Props':
        match('props', objects, lambda o: o.name + '.glb')
    elif project == 'Creatures':
        visitors = [o for o in objects if o.users_scene[0].name.endswith('Throughborn')]
        match('throughborn', visitors)
        poses = {o.name for o in objects if 'anatomy' not in o and o not in visitors}
        hollows = {f'{stem}-lod{lod}' for stem in ('rasp', 'venin', 'halo', 'canker') for lod in range(3)}
        require(poses == hollows | {'choir-lod0', 'undertide-lod0'}, 'Horror studies')
        tools = runpy.run_path(str(ROOT / 'tools/horror-meshes.py'))
        check_anatomy_precision(tools['pack_piece'])
        check_bank(tools['export_library'], 'horrors.bin.gz')
    elif project in ('Crossings', 'Frontages'):
        archive = MODELS / 'native' / (project.lower()+'.json.gz')
        parts = json.loads(gzip.decompress(archive.read_bytes()))
        for obj in objects:
            expected = parts.pop(obj.name)
            mesh = obj.data
            require([[round(x, 5) for x in (v.co.x, v.co.z, -v.co.y)] for v in mesh.vertices]
                    == expected['v'], obj.name + ' points')
            require([[*t.vertices, t.material_index] for t in mesh.loop_triangles] == expected['t'],
                    obj.name + ' triangles')
            if 'dc_details' in obj:
                for name, value in json.loads(obj['dc_details']).items():
                    require(expected[name] == value, obj.name + ' ' + name)
        require(not parts, 'Missing architectural meshes')
    elif project == 'Street Works':
        # Each library entry is a single line of JSON inside a JS wrapper.
        kit = (ROOT / 'art/streets/library.js').read_text()
        models = json.loads('{' + kit.split(',models:{\n')[1].split('\n}}')[0] + '}')
        review = ROOT / 'art/streets/new-props.js'
        if review.is_file():
            extra, _ = json.JSONDecoder().raw_decode(review.read_text().split('const models = ')[1].lstrip())
            require(extra.keys() == {o.name for o in objects if 'dc_review' in o}, 'Review models')
        for obj in objects:
            require('dc_section' in obj.data.attributes, obj.name + ' sections')
            if 'dc_street' in obj:
                data = models.pop(obj.name)
                require(len(obj.data.loop_triangles) == sum(len(p)//4 for p in data['parts'].values()), obj.name)
                require(len(obj.children) == len(data.get('ports', [])), obj.name + ' ports')
        require(not models, 'Missing street stock')
    elif project == 'Finds':
        check_finds(objects)
        match('fal', [o for o in objects if 'Source' in o])
    elif project == 'Stash':
        native = catalog.mesh_source()
        irons = {k+'.irons' for k in catalog.FRAMES if native[k] != native[k+'.body']}
        require({o['dc_item'] for o in objects} == set(catalog.ITEMS) | irons, 'Stash models')
        for obj in objects:
            order = obj.data['dc_draw_order']
            require(sorted(i//3 for i in order) == list(range(len(obj.data.loop_triangles))), obj.name)
    else:
        raise ValueError('Unknown library ' + project)


def report():
    output = io.StringIO()
    writer = csv.writer(output, lineterminator='\n')
    writer.writerow(('project', 'asset', 'input_vertices', 'vertices', 'input_faces', 'faces',
                     'input_quads', 'quads', 'triangle_faces', 'render_triangles'))
    glbs = set(MODELS.rglob('*.glb'))
    totals = Counter(glbs=len(glbs))
    for project in ('Characters', 'Creatures', 'Crossings', 'District Props', 'Finds',
                    'Frontages', 'Stash', 'Street Works'):
        path = MODELS / f'Dead Current - {project}.blend'
        bpy.ops.wm.open_mainfile(filepath=str(path), load_ui=False, use_scripts=False)
        objects = []
        seen = set()
        for obj in bpy.data.objects:
            if obj.type != 'MESH' or not obj.asset_data:
                continue
            require(obj.preview and obj.preview.is_image_custom and any(obj.preview.image_pixels),
                    obj.name + ' missing asset preview')
            mesh = obj.data
            require(mesh not in seen, 'Duplicate asset ' + obj.name)
            seen.add(mesh)
            require(not mesh.validate(), obj.name + ' needs repairs')
            check(mesh)
            v0, f0, q0 = mesh['dc_source_counts']
            v, f = len(mesh.vertices), len(mesh.polygons)
            q = sum(p.loop_total == 4 for p in mesh.polygons)
            require(q > 0 and len(mesh.loop_triangles) == f+q, obj.name + ' tessellation')
            for masks, count in ((input_edges(mesh), f0), (face_edges(mesh), f)):
                require(all(0 <= m <= 7 for m in masks)
                        and sum(m.bit_count() for m in masks) == len(masks) + 2*count,
                        obj.name + ' incorrect comparison edges')
            writer.writerow((project, obj.name, v0, v, f0, f, q0, q, f-q, f+q))
            totals.update(models=1, vertices=v, quads=q, triangles=f-q, rendered=f+q)
            objects.append(obj)
        for mesh in set(bpy.data.meshes) - seen:
            # Studio floors, backdrops and plinths are already six-quad boxes.
            require(project == 'Characters' and len(mesh.vertices) == 8 and len(mesh.polygons) == 6
                    and all(p.loop_total == 4 for p in mesh.polygons), mesh.name + ' untracked model')
        coverage(project, objects, glbs)
        if any(o.modifiers.get('Render facets') for o in objects):
            check_facets()
        print(project, len(objects), 'editable meshes')
    require(not glbs, f'Unrepresented sources {glbs}')
    print(dict(totals))
    return output.getvalue()


if __name__ == '__main__':
    require(bpy.app.background and not bpy.data.filepath, 'Start in an empty background session')
    check_edge_cases()
    text = report()
    report_path = MODELS / 'topology.csv'
    if '--' in sys.argv and '--write' in sys.argv[sys.argv.index('--')+1:]:
        report_path.write_text(text)
    else:
        require(text == report_path.read_text(), 'Stale topology.csv')
