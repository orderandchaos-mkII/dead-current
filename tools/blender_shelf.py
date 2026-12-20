"""Arrange Blender libraries without changing asset dimensions or local origins."""
from math import sqrt

import bpy
from mathutils import Vector


def arrange(rows, gap=.4, direction=(-.28, 1, -.88), wall=False):
    """Arrange families on the floor or against a wall in an orthographic view."""
    bpy.context.view_layer.update()
    # Lay out in camera space at true scale. The projected depth includes the
    # entire height, so a tall cabinet never covers the following row of props.
    view_rotation = Vector(direction).to_track_quat('-Z', 'Y')
    project = view_rotation.inverted()
    ex = project @ Vector((1, 0, 0))
    ey = project @ Vector((0, 0, 1) if wall else (0, 1, 0))

    def ground(u, v):
        # Preserve each pivot on its mounting plane.
        det = ex.x * ey.y - ex.y * ey.x
        x, y = (u*ey.y - v*ey.x)/det, (v*ex.x - u*ex.y)/det
        return (x, 0., y) if wall else (x, y, 0.)

    lines = []
    for row in rows:
        row.sort(key=lambda obj: (obj.dimensions.z, obj.name))
        line, x, height = [], 0., 0.
        for obj in row:
            corners = [project @ Vector(corner) for corner in obj.bound_box]
            left, right = min(p.x for p in corners), max(p.x for p in corners)
            bottom, top = min(p.y for p in corners), max(p.y for p in corners)
            line.append((obj, x-left, -bottom))
            x += right - left + gap
            height = max(height, top - bottom)
        lines.append((x-gap, height, line))

    def layout(width):
        # Place families side by side, tallest at the rear. Try several widths
        # so a new family does not leave the shelf in a tall, narrow column.
        remaining = sorted(lines, key=lambda l: (l[1], l[0]), reverse=True)
        positions = []
        y = 0.
        while remaining:
            band, used, height = [], 0., remaining[0][1]
            for line in remaining[:]:
                w, h, contents = line
                if band and used + w > width:
                    continue
                band.extend((obj, used + u, v) for obj, u, v in contents)
                used += w + 2*gap
                remaining.remove(line)
            y += height
            positions.extend((obj, u-(used-2*gap)*.5, v-y) for obj, u, v in band)
            y += 2*gap
        return max(width, (y-2*gap)*1.8), y-2*gap, positions

    width = max(max(w for w, _, _ in lines), sqrt(sum(w*h for w, h, _ in lines)))
    extent, depth, positions = min((layout(width*(1 + i*.025)) for i in range(65)), key=lambda p: p[0])
    for obj, u, v in positions:
        obj.location = ground(u, v+depth*.5)

    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = None
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                view = area.spaces.active
                view.overlay.show_floor = False
                view.overlay.show_axis_x = view.overlay.show_axis_y = False
                view.overlay.show_relationship_lines = False
                view.overlay.show_cursor = False
                view.clip_end = 500
                view.shading.light = 'STUDIO'
                view.shading.color_type = 'MATERIAL'
                view.shading.show_cavity = True
                view.shading.show_object_outline = True
                view.region_3d.view_location = (0, 0, 0)
                view.region_3d.view_distance = extent*.82
                view.region_3d.view_rotation = view_rotation
                view.region_3d.view_perspective = 'ORTHO'


def face_colours(mesh, paints):
    """Supply the ink studio with a swatch for each face, including painted loot."""
    import numpy as np

    attr = mesh.color_attributes.active_color
    triangles = mesh.loop_triangles
    if attr:
        palette = np.array([v.color_srgb[:3] for v in attr.data])
        return palette[[tuple(t.loops) for t in triangles]].mean(axis=1)*255

    palette = np.array([mat.diffuse_color[:3] for mat in mesh.materials])
    rgb = palette[[t.material_index for t in triangles]]
    for index, mat in enumerate(mesh.materials):
        if 'dc_layer' not in mat:
            continue
        if mat not in paints:
            image, = [n.image for n in mat.node_tree.nodes if n.type == 'TEX_IMAGE']
            w, h = image.size
            pixels = np.empty(w*h*4, np.float32)
            image.pixels.foreach_get(pixels)
            paints[mat] = pixels.reshape(h, w, 4)[::4, ::4, :3].copy()
        pixels = paints[mat]
        h, w, _ = pixels.shape
        uv = mesh.uv_layers.active.data
        for t in triangles:
            if t.material_index == index:
                u, v = np.mean([uv[j].uv for j in t.loops], axis=0)
                rgb[t.index] = pixels[round(v*(h-1)), round(u*(w-1))]
    return np.clip(rgb, 0, 1)**(1/2.2)*255


def save_library(path):
    """Pack Asset Browser previews from the local geometry without a GPU."""
    import numpy as np
    from pathlib import Path
    from zlib import crc32
    from stash import catalog, studio

    side = 128
    rig = catalog.read_lighting(catalog.ART / 'studio.json')
    rig.update(samples_per_axis=2, grain=2., outline=1., hatching=.12, wear=.27,
               fill_colour=[.46, .42, .57], exposure=1.12)
    paints = {}
    for obj in bpy.data.objects:
        if obj.type != 'MESH' or not obj.asset_data:
            continue
        mesh = obj.data
        obj.asset_data.author = 'Dead Current'
        if not obj.asset_data.description:
            quads = sum(p.loop_total == 4 for p in mesh.polygons)
            obj.asset_data.description = (f'{len(mesh.vertices):,} vertices, {quads:,} quads, '
                                          f'{len(mesh.polygons)-quads:,} triangles')
        # Frame the bind mesh independently of its display position and pose.
        transform = obj.matrix_basis.to_3x3()
        points = [transform @ v.co for v in mesh.vertices]
        faces = [tuple(t.vertices) for t in mesh.loop_triangles]
        lights = [float(m.get('dc_light', m.get('dc_glow', False))) for m in mesh.materials]
        glow = [lights[t.material_index] for t in mesh.loop_triangles]
        geometry = points, faces, range(len(faces)), face_colours(mesh, paints), glow
        camera = obj.get('dc_camera', (.56, -1, .27 if mesh.color_attributes else .51))
        buf = studio.raster([(geometry, (0, 0, 0))], camera, obj.get('dc_roll', 0),
                            None, side, side, rig['samples_per_axis'])
        pixels, (x, y) = studio.lighting(buf, rig, crc32(obj.name.encode()))
        h, w, _ = pixels.shape
        square = np.zeros((side, side, 4), np.uint8)
        square[y:y+h, x:x+w] = pixels
        # Blender stores preview rows bottom-up in premultiplied RGBA.
        square[:, :, :3] = (square[:, :, :3].astype(np.uint16)*square[:, :, 3:]+127)//255
        preview = obj.preview_ensure()
        preview.image_size = side, side
        preview.image_pixels = square[::-1].copy().view(np.int32).ravel().tolist()
        preview.is_image_custom = True

    path = Path(path).resolve()
    path.parent.mkdir(exist_ok=True, parents=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(path), compress=True, relative_remap=True)
