"""Inspect skinned GLBs under Blender, without writing back to any model.

blender -b --factory-startup --python-exit-code 1 -P tools/inspect-characters.py -- --out build/inspection
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Matrix

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--source', type=Path, default=root/'art/models/skinned')
parser.add_argument('--out', type=Path, default=root/'build/lived-work/inspection')
parser.add_argument('--width', type=int, default=2560)
parser.add_argument('--check-only', action='store_true')
parser.add_argument('--all-frames', action='store_true', help='Audit every integer sample in each action')
parser.add_argument('--strict', action='store_true', help='Fail if skinning or normal checks flag a triangle')
parser.add_argument('--orbit', metavar='OUTFIT', help='Also review this outfit every 45 degrees')
args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
args.out = args.out.resolve()
args.out.mkdir(parents=True, exist_ok=True)
cast = ('courier', 'warden', 'constable', 'marsh-patrol', 'lamplighter', 'mire-runner', 'switchback', 'linekeeper')
if args.orbit and args.orbit not in cast:
    parser.error('Unknown outfit. Choose '+', '.join(cast))
frames = {'Idle': (0, 24, 48, 72), 'Walk': (0, 7, 15, 22), 'Crouch': (10, 20, 30, 40, 50),
          'Search': (12, 23, 34, 42, 51, 63, 72)}
heads = [('Front', 'Idle', 0, 0, 0), ('Profile', 'Idle', 0, 85, 2),
         ('Rear', 'Idle', 0, 180, 7), ('Crown', 'Idle', 0, -46, 64),
         ('Reach', 'Search', 34, -120, 0)]
body = [('Front', 'Idle', 0, 0, 2), ('Rear', 'Walk', 15, 164, 5),
        ('Stride', 'Walk', 0, 88, 2), ('Crouch', 'Crouch', 30, -36, 0),
        ('Profile', 'Crouch', 30, 86, 0), ('Search', 'Search', 34, 144, 28)]
selected = {(clip, frame) for _, clip, frame, _, _ in heads + body}


def values(collection, key, n, dtype=np.float32):
    out = np.empty(len(collection)*n, dtype=dtype)
    collection.foreach_get(key, out)
    return out.reshape(-1, n)


def length(v):
    return np.linalg.norm(v, axis=-1)


def face_data(tris):
    edges = np.roll(tris, -1, axis=1) - tris
    return np.cross(edges[:, 0], edges[:, 1]), length(edges)


def inspect(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.fps = 30
    bpy.ops.import_scene.gltf(filepath=str((args.source/(name+'.glb')).resolve()),
                               disable_bone_shape=True, merge_vertices=False, import_shading='NORMALS')
    obj, = [o for o in scene.objects if o.type == 'MESH']
    arm = obj.find_armature()
    if arm is None or len(arm.data.bones) != 26:
        raise ValueError(f'{name}: missing district skeleton')
    arm.animation_data.use_nla = False
    mesh = obj.data
    idx = values(mesh.loops, 'vertex_index', 1, np.int32).reshape(-1, 3)
    tri = values(mesh.vertices, 'co', 3)[idx]
    bind, edges = face_data(tri)
    bind_area = length(bind)
    bind /= np.maximum(bind_area[:, None], 1e-12)
    authored = values(mesh.corner_normals, 'vector', 3).reshape(-1, 3, 3)
    alignment = np.einsum('ij,ikj->ik', bind, authored).min(axis=1)
    material = np.array([mesh.materials[f.material_index].name for f in mesh.polygons])
    attr = mesh.color_attributes.active_color
    rgb = values(attr.data, 'color', 4)[:, :3]
    rgb = rgb.reshape(-1, 3, 3) if attr.domain == 'CORNER' else rgb[idx]
    bones = [arm.pose.bones[g.name] for g in obj.vertex_groups]
    weights = np.zeros((len(mesh.vertices), len(bones)), dtype=np.float32)
    for vertex in mesh.vertices:
        for group in vertex.groups:
            weights[vertex.index, group.group] = group.weight
    if np.max(np.abs(weights.sum(axis=1)-1)) > 1e-4:
        raise ValueError(f'{name}: invalid skin weights')
    influence = weights[idx].mean(axis=1)
    # Keep the face and its light sources. Cutting a chest-to-mask hose by
    # weight creates a misleading floating fragment in the isolated view.
    head = (material == 'Head') | (np.char.startswith(material, 'Signal') &
                                    (influence[:, obj.vertex_groups['Head'].index] > .55))
    # Merge coordinates only in the diagnostic arrays. Hard edges, paint
    # seams and separate material primitives produce split glTF vertices.
    welded = np.unique(np.round(tri[head].reshape(-1, 3), 5), axis=0, return_inverse=True)[1].reshape(-1, 3)
    pairs = np.stack([welded, np.roll(welded, 1, axis=1)], axis=2).reshape(-1, 2)
    _, counts = np.unique(np.sort(pairs, axis=1), axis=0, return_counts=True)
    metrics = {'triangles': len(idx), 'head_triangles': int(head.sum()),
               'head_boundary_edges': int((counts == 1).sum()), 'head_nonmanifold_edges': int((counts > 2).sum()),
               'opposed_normals': int((alignment <= 0).sum()), 'min_normal_dot': float(alignment.min()),
               'oblique_normals': [int(i) for i in np.where(alignment < .5)[0]],
               'poses': {}}
    poses = {}
    for clip, samples in frames.items():
        action = bpy.data.actions[clip]
        arm.animation_data.action = action
        arm.animation_data.action_slot = action.slots[0]
        if args.all_frames:
            samples = range(round(action.frame_range[0]), round(action.frame_range[1])+1)
        for frame in samples:
            scene.frame_set(frame)
            posed = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
            points = values(posed.vertices, 'co', 3)[idx]
            normals, edge = face_data(points)
            # Compare actual triangles against their expected direction from
            # the weighted joint rotations, not the static bind orientation.
            matrices = np.array([np.array((b.matrix @ b.bone.matrix_local.inverted()).to_3x3())
                                 for b in bones], dtype=np.float32)
            rotations = (influence @ matrices.reshape(len(bones), 9)).reshape(-1, 3, 3)
            facing = np.einsum('ij,ijk,ik->i', normals, rotations, bind)
            ratio = length(normals) / np.maximum(bind_area, 1e-12)
            stretch = np.max(edge / np.maximum(edges, 1e-8), axis=1)
            reversed_faces = facing < 0
            problem = reversed_faces | (ratio < .22) | (stretch > 2)
            hot = np.where(problem)[0]
            joints = [bones[i].name for i in np.where((influence[hot] > .02).any(axis=0))[0]]
            metrics['poses'][f'{clip} {frame}'] = {
                'reversed': int(reversed_faces.sum()), 'collapsed': int((ratio < .22).sum()),
                'stretched': int((stretch > 2).sum()), 'max_stretch': float(stretch.max()),
                'by_material': dict(Counter(str(n) for n in material[problem])),
                'joints': joints, 'faces': [int(i) for i in hot]}
            if (clip, frame) in selected:
                poses[clip, frame] = points
    worst = max(metrics['poses'], key=lambda k: len(metrics['poses'][k]['faces']))
    flagged = sum(len(v['faces']) for v in metrics['poses'].values())
    print(name, len(metrics['poses']), 'poses,', flagged, 'flagged face samples,',
          metrics['opposed_normals'], 'opposed normals', flush=True)
    if flagged:
        print('    Peak', worst, metrics['poses'][worst]['by_material'], flush=True)
    return (poses, head, rgb), metrics


def emission(color=None):
    mat = bpy.data.materials.new('Review')
    if not mat.use_nodes:
        mat.use_nodes = True
    tree = mat.node_tree
    shader = tree.nodes.new('ShaderNodeEmission')
    if color is None:
        attr = tree.nodes.new('ShaderNodeVertexColor')
        attr.layer_name = 'Review'
        tree.links.new(attr.outputs['Color'], shader.inputs['Color'])
    else:
        shader.inputs['Color'].default_value = (*color, 1)
    tree.links.new(shader.outputs[0], tree.nodes.get('Material Output').inputs[0])
    return mat


def sheet(name, studies, cast_data, detail=False, orbit=None):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 4
    scene.cycles.use_denoising = False
    scene.cycles.max_bounces = 0
    scene.view_settings.view_transform = 'Standard'
    scene.world = bpy.data.worlds.new('Backdrop')
    scene.world.node_tree.nodes['Background'].inputs[0].default_value = (.021, .019, .04, 1)
    camera = bpy.data.cameras.new('Orthographic')
    scene.camera = bpy.data.objects.new('Camera', camera)
    scene.collection.objects.link(scene.camera)
    camera.type = 'ORTHO'
    camera.clip_end = 1000
    columns = [(orbit, a) for a in range(0, 360, 45)] if orbit else [(key, 0) for key in cast]
    cols, rows = len(columns), len(studies)
    col = 2.5
    row = 2.45 if detail else 3.64
    width, height = 1.65 + cols*col, .99 + rows*row
    camera.ortho_scale = max(width, height)
    scene.camera.location = (width*.5, -height*.5, 100)
    scene.render.resolution_x = args.width
    scene.render.resolution_y = round(args.width*height/width)
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    font = bpy.data.fonts.load(str(root/'assets/fonts/OverpassMono-Bold.ttf'))
    white, mint = emission((.96, .825, .61)), emission((.33, .91, .737))

    def label(x, y, string, size, mat, align='CENTER'):
        text = bpy.data.curves.new(string, 'FONT')
        text.body, text.font, text.size = string, font, size
        text.align_x, text.align_y = align, 'CENTER'
        obj = bpy.data.objects.new(string, text)
        scene.collection.objects.link(obj)
        obj.location = (x, -y, 5)
        text.materials.append(mat)

    section = orbit.replace('-', ' ').upper()+'    /    ORBIT' if orbit else (
        'HEAD ISOLATION' if detail else 'POSE CHECK')
    number = '03' if orbit else ('01' if detail else '02')
    label(.18, .27, 'DEAD CURRENT    /    '+section+'    /    BLENDER     30 FPS', .276, mint, 'LEFT')
    label(width-.23, .27, 'INDIVIDUALLY FRAMED     /     '+number, .21, mint, 'RIGHT')
    vertices, colors = [], []
    for c, (stem, angle) in enumerate(columns):
        x = 1.61+(c+.5)*col
        label(x, .752, f'{angle} DEG' if orbit else stem.replace('-', ' ').upper(), .263, white)
        poses, head, rgb = cast_data[stem]
        for j, (title, clip, frame, yaw, pitch) in enumerate(studies):
            y = 1+(j+.5)*row
            u, v = col*.486, row*.488
            panel = np.array([[-u, -v, 0], [u, -v, 0], [u, v, 0], [-u, v, 0]])
            vertices.append(panel[[[0, 1, 2], [2, 3, 0]]]+[x, -y, -8])
            tone = (.095, .075, .15) if c < 4 else (.052, .11, .126)
            colors.append(np.broadcast_to(tone, (2, 3, 3))*(1 if j % 2 else .84))
            if not c:
                label(.18, y-.127, title.upper(), .236, mint, 'LEFT')
                label(.18, y+.156, clip.upper()+' '+str(frame), .163, white, 'LEFT')
            points = poses[clip, frame]
            # Isolate the hood and mask so packs cannot hide them.
            # All full-body tiles retain the neck, pack and layered garments.
            model = points[head] if detail else points
            colormap = rgb[head] if detail else rgb
            rotation = Matrix.Rotation(np.deg2rad(pitch-90), 3, 'X') @ Matrix.Rotation(np.deg2rad(yaw+angle), 3, 'Z')
            projected = model @ np.array(rotation).T
            # Blender coordinates have +Z up and the face points down -Y.
            lo, hi = projected.min(axis=(0, 1)), projected.max(axis=(0, 1))
            scale = min((col-.19)/(hi[0]-lo[0]), (row-.19)/(hi[1]-lo[1]))
            projected = (projected-(lo+hi)*.5)*scale
            n, _ = face_data(projected)
            n /= np.maximum(length(n)[:, None], 1e-9)
            # Controlled studio shading isolates topology from post effects.
            light = .49 + .91*np.maximum(0, n @ [-.48, .615, .627]) + .31*np.abs(n[:, 0])
            surface = colormap*light[:, None, None] + .008
            vertices.append(projected+[x, -y, 0])
            colors.append(surface)
    points = np.concatenate(vertices).reshape(-1, 3).astype(np.float32)
    color = np.concatenate(colors).reshape(-1, 3)
    mesh = bpy.data.meshes.new('Evaluated poses')
    count = len(points)
    mesh.vertices.add(count)
    mesh.vertices.foreach_set('co', points.ravel())
    mesh.loops.add(count)
    mesh.loops.foreach_set('vertex_index', np.arange(count, dtype=np.int32))
    mesh.polygons.add(count//3)
    mesh.polygons.foreach_set('loop_start', np.arange(0, count, 3, dtype=np.int32))
    mesh.update()
    attr = mesh.color_attributes.new(name='Review', type='FLOAT_COLOR', domain='CORNER')
    attr.data.foreach_set('color', np.column_stack([color, np.ones(count)]).astype(np.float32).ravel())
    mesh.materials.append(emission())
    scene.collection.objects.link(bpy.data.objects.new('Reference', mesh))
    scene.render.filepath = str(args.out/(name+'.png'))
    bpy.ops.render.render(write_still=True)


models, report = {}, {}
for stem in cast:
    models[stem], report[stem] = inspect(stem)
(args.out/'mesh-review.json').write_text(json.dumps(report, indent=2)+'\n')
if not args.check_only:
    sheet('heads', heads, models, True)
    sheet('poses', body, models)
    if args.orbit:
        angles = [('Idle', 'Idle', 0, 0, 0), ('Stride', 'Walk', 0, 0, 0), ('Crouch', 'Crouch', 30, 0, 0),
                  ('Crown', 'Crouch', 30, 0, 45), ('Low', 'Crouch', 30, 0, -10), ('Search', 'Search', 34, 0, 0)]
        sheet(args.orbit+'-orbit', angles, models, orbit=args.orbit)
if args.strict:
    bad = [key for key, data in report.items() if data['opposed_normals'] or
           any(p['faces'] for p in data['poses'].values())]
    if bad:
        raise ValueError('Review flagged triangles in '+', '.join(bad))
