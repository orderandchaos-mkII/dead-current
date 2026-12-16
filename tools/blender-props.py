"""Read a district workshop in Blender and write an exclusive, temporary mesh dump.

The companion Node command supplies the output path, validates the game data
and installs overrides. The source .blend stays read-only.
"""
import argparse
import json
from pathlib import Path
import re
import sys

import bpy
from mathutils import Matrix, Vector


def game(point):
    """Blender +Z up, -Y forward to the game's +Y up, +Z forward."""
    x, y, z = point
    return [float(x), float(z), -float(y)]


def anchors(obj):
    result = {}
    for key in obj.keys():
        if not re.fullmatch(r'port_[A-D]|surface_\d+', key):
            continue
        position = Vector(obj[key])
        port = key.startswith('port_')
        direction = Vector(obj[key + '_direction']) if port else Vector((0, 0, 1))
        radius = float(obj[key + '_radius_m']) if port else 0
        # Shelf assets can also be appended without the display empties.
        marker = bpy.data.objects.get(obj.name + '.' + key)
        if marker:
            transform = marker.matrix_local
            forward = transform.to_3x3() @ Vector((0, 0, 1))
            if (marker.parent != obj or (transform.translation - position).length > 1e-5 or
                    (forward - direction).length > 1e-5 or
                    (port and abs(marker.get('radius_m', 0) - radius) > 1e-5)):
                raise ValueError(f'{obj.name}: moved workshop marker {key}')
        result[key] = dict(position=game(position), direction=game(direction), radius=radius)
    return result


def extract(obj, graph):
    if obj.type != 'MESH' or obj.mode != 'OBJECT':
        raise ValueError(f'{obj.name}: save the prop as a mesh in Object Mode')
    evaluated = obj.evaluated_get(graph)
    # The shelf arranges objects by translation. Never bake that offset.
    basis = evaluated.matrix_world.to_3x3() - Matrix.Identity(3)
    if any(abs(c) > 1e-5 for row in basis for c in row):
        raise ValueError(f'{obj.name}: apply Rotation & Scale, keep the floor origin')
    mesh = evaluated.to_mesh()
    try:
        mesh.calc_loop_triangles()
        vertices, triangles, indices = [], [], {}
        for tri in mesh.loop_triangles:
            index = mesh.polygons[tri.polygon_index].material_index
            material = (evaluated.material_slots[index].material
                        if index < len(evaluated.material_slots) else None)
            if material is None:
                raise ValueError(f'{obj.name}: unassigned material on polygon {tri.polygon_index}')
            # Blender appends numbered suffixes when duplicating a material.
            pigment = re.sub(r'\.\d{3,}$', '', material.name)
            corners = []
            for i in tri.vertices:
                if i not in indices:
                    indices[i] = len(vertices)
                    vertices.append(game(mesh.vertices[i].co))
                corners.append(indices[i])
            triangles.append([*corners, pigment])
        data = dict(version=1, name=obj.name, vertices=vertices, triangles=triangles,
                    anchors=anchors(obj))
        if 'clear_xyz_m' in obj:
            width, depth, height = obj['clear_xyz_m']
            data['clearance'] = [width, height, depth]
        return data
    finally:
        evaluated.to_mesh_clear()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('objects', nargs='*')
    args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:])
    if not bpy.data.filepath:
        raise ValueError('Open an edited workshop .blend before running the reader')
    if abs(bpy.context.scene.unit_settings.scale_length - 1) > 1e-6:
        raise ValueError('The district workshop uses one metre per Blender unit')
    if args.objects:
        if len(set(args.objects)) != len(args.objects):
            raise ValueError('Duplicate prop name')
        objects = []
        for name in args.objects:
            obj = bpy.context.scene.objects.get(name)
            if not obj:
                raise ValueError(f'Missing mesh {name} in the active scene')
            objects.append(obj)
    else:
        objects = [o for o in bpy.context.selected_objects if o.type == 'MESH']
    if not objects:
        raise ValueError('No meshes selected. Save the selection or pass object names.')
    graph = bpy.context.evaluated_depsgraph_get()
    data = [extract(o, graph) for o in sorted(objects, key=lambda o: o.name)]
    with args.output.open('x', encoding='utf8') as out:
        json.dump(data, out, allow_nan=False, separators=(',', ':'))


main()
