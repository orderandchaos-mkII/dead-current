"""Build editable Blender surfaces from the game's render meshes.

Work in face corners. A render vertex may be split at every hard edge,
whereas coincident points on two independent parts must stay independent.
Only stitch across a shared, oppositely directed edge. Keep UVs, colour and
split normals on corners, and require identical weights at a weld.
"""
from collections import Counter, defaultdict
from math import cos, isfinite, radians

import bmesh
from mathutils import Vector


def require(ok, message):
    if not ok:
        raise ValueError(message)


def exposed_faces(name, panels):
    """Only for solid generators. Drop both internal caps at an exact join."""
    seen = {}
    for poly, pigment, section in panels:
        key = tuple(sorted(poly))
        if key not in seen:
            seen[key] = poly, pigment, section
            continue
        other = seen[key]
        require(other and section == other[2], name + ' ambiguous seam')
        winding = other[0]
        j = winding.index(poly[0])
        require(all(winding[(j-i) % len(poly)] == a for i, a in enumerate(poly)),
                name + ' duplicate surface')
        seen[key] = None
    return [face for face in seen.values() if face]


def weights(vertex):
    return tuple(sorted((g.group, g.weight) for g in vertex.groups))


def corners(mesh):
    """Everything that must survive at each rendered corner, except normals."""
    uv = mesh.uv_layers.active
    colour = mesh.color_attributes.active_color
    points = [(tuple(v.co), weights(v)) for v in mesh.vertices]
    return [(points[l.vertex_index],
             tuple(uv.data[l.index].uv) if uv else (),
             tuple(colour.data[l.index].color_srgb) if colour else ()) for l in mesh.loops]


def surface(mesh, data=None):
    """Winding-sensitive triangle multiset, independent of indexing and face order."""
    if data is None:
        data = corners(mesh)
    section = mesh.attributes.get('dc_section')
    result = Counter()
    for t in mesh.loop_triangles:
        a, b, c = (data[i] for i in t.loops)
        band = section.data[t.polygon_index].value if section else 0
        result[t.material_index, band, min((a, b, c), (b, c, a), (c, a, b))] += 1
    return result


def triangle_order(mesh):
    """Identify each triangle by its corners, independent of the first vertex."""
    points = [tuple(v.co) for v in mesh.vertices]
    order = {}
    for t in mesh.loop_triangles:
        abc = tuple(points[i] for i in t.vertices)
        start = abc.index(min(abc))
        order[abc[start:] + abc[:start]] = t.index, (-start) % 3
    require(len(order) == len(mesh.loop_triangles), mesh.name + ' repeated triangle')
    return order


def face_edges(mesh):
    """Three bits per render triangle. Bit k marks the side from k to k+1.

    An edge inside a quad or an n-gon belongs to the tessellation only.
    Record the boundary per triangle so touching panels stay independent.
    """
    masks = []
    for tri in mesh.loop_triangles:
        size = mesh.polygons[tri.polygon_index].loop_total
        ids = tri.loops
        masks.append(sum(1 << k for k in range(3)
                         if abs(ids[k] - ids[(k+1) % 3]) in (1, size-1)))
    require(sum(m.bit_count() for m in masks) == len(mesh.loops), mesh.name + ' face boundaries')
    return masks


def input_edges(mesh):
    """Read input outlines in the same order as the editable loop triangles."""
    if mesh['dc_source_counts'][1] == len(mesh.loop_triangles):
        return [7] * len(mesh.loop_triangles)
    masks = mesh.get('dc_input_edges')
    require(masks is not None and len(masks) == len(mesh.loop_triangles),
            mesh.name + ' needs its original face boundaries from a fresh rebuild')
    return list(masks)


def draw_order(mesh):
    """Recover triangle order for ink tie-breaks and packed game meshes."""
    order = mesh.get('dc_draw_order')
    triangles = mesh.loop_triangles
    if order is None or len(order) != len(triangles):
        # A topology edit can change the number of faces.
        return ((t, 0) for t in triangles)
    require(sorted(n//3 for n in order) == list(range(len(triangles))), mesh.name + ' invalid draw order')
    return ((triangles[n//3], n % 3) for n in order)


def quality(points, quad):
    """Prefer orthogonal strips. Reject reflex, nearly straight and folded corners."""
    a, b, c, d = (points[i] for i in quad)
    ab, bc, cd, da = ((q - p).normalized() for p, q in ((a, b), (b, c), (c, d), (d, a)))
    u, v = ab.cross(bc), cd.cross(da)
    n = (u + v).normalized()
    return min(n.dot(w) for w in (u, bc.cross(cd), v, da.cross(ab)))


def connect(mesh, data, normals, flat, authored_quads):
    # Use a separate union-find node per corner, even on originally indexed
    # meshes. Two sheets touching only at a point must not form a bow tie.
    parent = list(range(len(data)))

    def root(i):
        while i != parent[i]:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    ids = {}
    point = [ids.setdefault(key, len(ids)) for key, uv, colour in data]
    xyz = [Vector(key[0]) for key, uv, colour in data]
    sections = mesh.attributes.get('dc_section')
    groups = [(p.material_index, sections.data[p.index].value if sections else 0)
              for p in mesh.polygons]
    tris, source, axes = [], [], []
    edges = defaultdict(list)
    for t in mesh.loop_triangles:
        loops = tuple(t.loops)
        require(len({point[i] for i in loops}) == 3 and t.area > 0, f'{mesh.name} collapsed triangle {t.index}')
        tris.append(loops)
        source.append(t.polygon_index)
        axes.append(t.normal)
        for i, a in enumerate(loops):
            b, c = loops[i - 2], loops[i - 1]
            edges[min(point[a], point[b]), max(point[a], point[b])].append((t.index, a, b, c))

    candidates = []
    for links in edges.values():
        if len(links) != 2:
            continue
        (i, a, b, c), (j, x, y, d) = links
        if point[a] != point[y] or point[c] == point[d]:
            continue
        # Keep moving parts (for example the car boot) separate from the body.
        f, g = source[i], source[j]
        if groups[f][1] != groups[g][1]:
            continue
        parent[root(a)] = root(y)
        parent[root(b)] = root(x)
        if groups[f] != groups[g] or data[a] != data[y] or data[b] != data[x]:
            continue
        if f == g and mesh.polygons[f].loop_total == 4:
            # Preserve authored ring strips, except where a tight bend has
            # folded the strip back over itself.
            quad = tuple(mesh.polygons[f].loop_indices)
            if quality(xyz, quad) > .05:
                candidates.append((-2., i, j, quad))
            continue
        if f != g and (mesh.polygons[f].loop_total != 3 or mesh.polygons[g].loop_total != 3):
            continue
        # The two sides of a thin tetrahedral pocket can project to the same
        # four corners. Pairing both diagonals would create duplicate quads.
        if (min(point[c], point[d]), max(point[c], point[d])) in edges:
            continue
        # Blender tessellates a convex quad along 0-2. Retain that exact
        # diagonal for skin deformation, per-vertex lighting and UV interpolation.
        quad = (b, c, a, d)
        if authored_quads and frozenset(mesh.loops[k].vertex_index for k in quad) in authored_quads:
            # At a tight bend Blender may flip the diagonal to avoid a
            # folded quad. Keep those facets separate.
            if axes[i].dot(axes[j]) > .25 and quality(xyz, quad) > .05:
                candidates.append((-2., i, j, quad))
            continue
        alignment = axes[i].dot(axes[j])
        if alignment < cos(radians(25 if flat else 32)):
            continue
        if not flat and (normals[a].dot(normals[y]) < .99999 or normals[b].dot(normals[x]) < .99999):
            continue
        score = quality(xyz, quad) - (1 - alignment)
        if score > .15:
            candidates.append((-score, i, j, quad))

    # A rectangle wins over a possible diagonal crossing into the next panel.
    # The index tie-break is stable across rebuilds of equal-scoring strips.
    faces = dict(enumerate(tris))
    facets = False
    used = set()
    for _, i, j, quad in sorted(candidates):
        if i not in used and j not in used:
            if flat and axes[i].dot(axes[j]) < .99999:
                facets = True
            faces[i] = quad
            del faces[j]
            used.update((i, j))

    indices = [root(i) for i in range(len(parent))]
    # Index the new vertices in source order where possible.
    roots = sorted({indices[i] for f in faces.values() for i in f},
                   key=lambda i: (mesh.loops[i].vertex_index, i))
    lookup = {r: i for i, r in enumerate(roots)}
    return ([data[i][0] for i in roots],
            [tuple(lookup[indices[i]] for i in face) for face in faces.values()],
            [groups[source[i]] for i in faces],
            [i for face in faces.values() for i in face], facets)


def check(mesh, *, closed=False):
    """Allow open rims and cloth, reject loose, branched or flipped edge fans."""
    require(all(isfinite(x) for v in mesh.vertices for x in v.co), f'{mesh.name} invalid coordinate')
    require(all(t.area > 0 for t in mesh.loop_triangles), f'{mesh.name} collapsed triangle')
    points = [tuple(v.co) for v in mesh.vertices]
    panels = {tuple(sorted(points[i] for i in t.vertices)) for t in mesh.loop_triangles}
    require(len(panels) == len(mesh.loop_triangles), f'{mesh.name} coincident triangles')
    bm = bmesh.new()
    try:
        bm.from_mesh(mesh)
        require(all(e.is_contiguous or (not closed and e.is_boundary) for e in bm.edges), f'{mesh.name} invalid edge')
        require(all(v.is_manifold for v in bm.verts), f'{mesh.name} disconnected vertex fan')
        require(bm.faces and all(3 <= len(f.verts) <= 4 and f.calc_area() > 0 for f in bm.faces),
                f'{mesh.name} invalid face')
        require(all(quality([v.co for v in f.verts], range(4)) > .05
                    for f in bm.faces if len(f.verts) == 4), f'{mesh.name} folded quad')
    finally:
        bm.free()


def rebuild(obj, *, keep_order=False, authored_quads=None):
    """Retopologize a generated object in place, including its linked instances."""
    m = obj.data
    require(obj.mode == 'OBJECT' and not m.shape_keys, f'{obj.name} needs an unposed source mesh')
    colour = m.color_attributes.active_color
    uv = m.uv_layers.active
    section = m.attributes.get('dc_section')
    layers = {'position', 'sharp_edge', 'sharp_face', 'custom_normal', 'material_index', 'dc_section'}
    if colour:
        require(colour.domain == 'CORNER', f'{obj.name} needs corner colours')
        layers.add(colour.name)
    if uv:
        layers.add(uv.name)
    unknown = {a.name for a in m.attributes if not a.name.startswith('.')} - layers
    require(not unknown, f'{obj.name} has unhandled attributes {unknown}')
    data = corners(m)
    before = surface(m, data)
    boundaries = face_edges(m) if len(m.polygons) != len(m.loop_triangles) else None
    if keep_order or boundaries:
        original = triangle_order(m)
    # When a non-planar n-gon is split, the new faces need the original
    # corner normals too. Ordinary flat panels can keep flat shading.
    normals = [n.vector.copy() for n in m.corner_normals]
    custom = m.has_custom_normals or any(p.use_smooth for p in m.polygons)
    flat = not custom and not obj.modifiers and all(p.loop_total == 3 for p in m.polygons)
    points, faces, bands, loops, facets = connect(m, data, normals, flat, authored_quads)
    source = len(m.vertices), len(m.polygons), sum(p.loop_total == 4 for p in m.polygons)
    group_names = [g.name for g in obj.vertex_groups]
    uv_name = uv.name if uv else None
    colour_type = (colour.name, colour.data_type) if colour else None
    tagged = section is not None
    # Mesh IDs are shared by the fitted outfits and their preview armatures.
    # Keeping the ID also keeps material slots, object metadata and modifiers.
    m.clear_geometry()
    m.from_pydata([co for co, _ in points], [], faces)
    m.polygons.foreach_set('material_index', [mat for mat, band in bands])
    if tagged:
        attr = m.attributes.new('dc_section', 'INT', 'FACE')
        attr.data.foreach_set('value', [band for mat, band in bands])
    if uv_name:
        uv = m.uv_layers.new(name=uv_name)
        uv.data.foreach_set('uv', [x for i in loops for x in data[i][1]])
        # Make the UV islands usable for editing after welding their borders.
        edge_uv = {}
        for face in m.polygons:
            ring = tuple(face.loop_indices)
            for j, a in enumerate(ring):
                b = ring[j-1]
                edge = m.loops[b].edge_index
                pair = (data[loops[b]][1], data[loops[a]][1])
                if edge in edge_uv and edge_uv[edge] != pair[::-1]:
                    m.edges[edge].use_seam = True
                edge_uv[edge] = pair
    if colour_type:
        colour = m.color_attributes.new(*colour_type, 'CORNER')
        colour.data.foreach_set('color_srgb', [x for i in loops for x in data[i][2]])
    for name in group_names:
        obj.vertex_groups.new(name=name)
    by_weight = defaultdict(list)
    for i, (_, influences) in enumerate(points):
        for pair in influences:
            by_weight[pair].append(i)
    for (group, weight), verts in by_weight.items():
        obj.vertex_groups[group].add(verts, weight, 'REPLACE')
    if facets:
        # Flat, palette-only triangle meshes have no authored split normals.
        # Keep curved strips editable in the viewport, and restore the exact
        # facets for final Blender renders. Game exporters read loop triangles.
        mod = obj.modifiers.new('Render facets', 'TRIANGULATE')
        mod.quad_method = 'FIXED'
        mod.show_viewport = False
    elif custom or any(n.vector.dot(normals[i]) <= .9999 for n, i in zip(m.corner_normals, loops)):
        m.shade_smooth()
        m.normals_split_custom_set([normals[i] for i in loops])
    m.update()
    require(not m.validate(), f'{obj.name} needed mesh repairs')
    require(before == surface(m), f'{obj.name} changed render triangles or corner data')
    require(facets or all(n.vector.dot(normals[i]) > .9999 for n, i in zip(m.corner_normals, loops)),
            f'{obj.name} changed corner normals')
    check(m)
    if keep_order or boundaries:
        current = triangle_order(m)
    if boundaries:
        # Preserve authored edges for the comparison viewer, including n-gons.
        # Pair triangles by oriented corners, accounting for cyclic rotation.
        masks = [0] * len(boundaries)
        for key, (i, turn) in original.items():
            j, new_turn = current[key]
            shift = (turn-new_turn) % 3
            masks[j] = ((boundaries[i] << shift) | (boundaries[i] >> (3-shift))) & 7
        m['dc_input_edges'] = masks
    if keep_order:
        # One integer per triangle encodes its index and cyclic rotation.
        m['dc_draw_order'] = [3*current[key][0] + (turn-current[key][1]) % 3
                              for key, (_, turn) in original.items()]
    m['dc_source_counts'] = source
    return m
