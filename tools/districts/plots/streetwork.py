"""Paving joints. Use the finished road triangles, including bevels at bends.
All heights are in metres in the same frame as the quantised street model.
"""

import math
from functools import lru_cache

import numpy as np
import shapely as s
from land import union
from shapely import LineString, Polygon

# The exporter stores an up-facing cap, a slightly lower pavement and vertical
# returns. The separately painted centre line also uses material 90.
CAP = (148, 153, 163)
FLAG = (110, 115, 125)
ALLEY = (117, 115, 110)
FACE = (112, 117, 128)


def match(table, ids, rgb):
    return np.all(table.colour[ids] == rgb, axis=1)


def road_parts(table, ids, layer):
    skin = table.mat[ids]
    road = layer == 0
    cap = road & (skin == 90) & match(table, ids, CAP)
    paving = road & (skin == 90) & (match(table, ids, FLAG) | match(table, ids, ALLEY))
    sides = road & (skin == 13) & (table.norm[ids, 1] == 0) & match(table, ids, FACE)
    return cap, paving, sides


GRID = 1 / 512


@lru_cache(maxsize=2)
def street(key):
    from reframe import Baked, grade_roads

    t = Baked(key)
    grade_roads(t)
    return t


def protect(m):
    """Clip the top layer to the real kerb, even on mitred/non-parallel bends.
    Claim the actual inner edge, including the new flares at the crossing.
    Clip the carriageway separately. Striping and the gutter stay on the road.
    """
    t = street(m.q.key)
    ids, _, v, layer = t.neighbourhood(m.block.buffer(4.5))
    cap, pavement, sides = road_parts(t, ids, layer)
    assert cap.any() and sides.any()
    # Keep intact flag courses. At driveways or boarding platforms the
    # original course has been deliberately recessed below the new surface.
    high = np.where(match(t, ids, ALLEY), 0.15, 0.197)
    retained = cap | (pavement & (v[:, :, 1].max(1) > high))
    tops = s.polygons(v[retained][:, :, [0, 2]].astype("f8"))
    set_joint(m, v[retained])
    caps = s.union_all(tops, grid_size=GRID).buffer(0.008, join_style=2, mitre_limit=2)
    face = v[sides & (v[:, :, 1].min(1) > 0.01)]
    # Project the longest horizontal edge of each vertical triangle onto plan.
    a = face[:, 0, [0, 2]]
    b = face[:, 1, [0, 2]]
    c = face[:, 2, [0, 2]]
    lines = s.linestrings(np.stack((a, np.where((a == b).all(1)[:, None], c, b)), axis=1))
    front = union(s.buffer(lines, 0.034, quad_segs=2))
    return s.union_all([front, caps, m.q.street.intersection(m.block.envelope.buffer(2))], grid_size=GRID)


# Two mitred flares and a sloping landing, cut into the walking surface. Use
# the same widths on both banks and in the cap, pavement and tactile strip.
FLAT = 1.64
FLARE = 2.37
HEEL = 0.19
RUN = 2.12
TOE = 71 / 512
KERB = 126 / 512


def transition(r, drop):
    cells = []
    for curb, sign in [(0, 1), (-9, -1)]:

        def p(x, z):
            return r(curb + x * sign, drop + z)

        corners = [p(HEEL, -FLAT), p(HEEL, FLAT), p(RUN, FLARE), p(RUN, -FLARE)]
        cells.append(Polygon(corners))
        for d in (-1, 1):
            cells.append(Polygon([p(0.14, d * FLARE), p(0.14, d * FLAT), p(HEEL, d * FLAT), p(RUN, d * FLARE)]))
        cells.append(Polygon([p(0.14, -FLAT), p(0.14, FLAT), p(HEEL, FLAT), p(HEEL, -FLAT)]))
    return cells


def slope(u, z, drop):
    back = np.maximum(u, -9 - u)
    side = (np.abs(z - drop) - FLAT) / (FLARE - FLAT)
    return np.clip(np.maximum(side, (back - HEEL) / (RUN - HEEL)), 0.0, 1.0)


def stop_surface(v, r, drop):
    # Resolve each face as a whole. No interpolation between road and land
    # datums within a triangle, or between the edges of a long boarding slab.
    xz = v[:, [0, 2]].astype(float) - r.at
    u = xz @ r.u
    z = xz @ r.v
    center = u.reshape(-1, 3).mean(1)
    road = np.repeat((center < 0) & (center > -9), 3)
    raw = v[:, 1].astype(float)
    finish = np.rint(-v[:, 12] - 500).astype(int)
    height = 0.151 + raw
    top = finish > 0
    deck = top & ~road
    # Steps for inlaid warning studs and drains survive on a sloped slab.
    up = slope(u, z, drop)
    offset = np.where(finish == 15, 0.009, 0.0)
    height = np.where(deck, (TOE + offset) * (1.0 - up) + height * up, height)
    height = np.where(road, 0.0695 + raw, height)
    return height


# Stencils can discard a fragment when the painted line has chipped away.
# These are the only finishes which need another surface below them.
STENCILS = (8, 12, 13, 14, 15, 18, 19)


def pavement(m, palette):
    # Keep shared edges on the exporter's 1/512 m
    # grid. Partition before triangulation so a joint belongs to one surface,
    # even when two heights coincide after grading, or one long face crosses
    # several ramp breaks.
    reserve = protect(m)
    rows = sorted(m.inlays, key=lambda row: round(row[1], 6))
    shapes = s.set_precision([row[0] for row in rows], GRID)
    mask = np.array([not row[-1] for row in rows])
    linework = list(s.boundary(shapes)) + [reserve.boundary]
    linework.extend(cell.boundary for cell in getattr(m, "slopeCells", []))
    # Share the grid cuts before quantisation. Independent longest-edge
    # subdivision can round a midpoint to the other side of a long seam.
    x, z, r, b = m.block.buffer(12).bounds
    linework.extend(LineString([(a, z), (a, b)]) for a in range(math.floor(x / 16) * 16, math.ceil(r), 16))
    linework.extend(LineString([(x, a), (r, a)]) for a in range(math.floor(z / 16) * 16, math.ceil(b), 16))
    edges = s.union_all(linework, grid_size=GRID)
    cells = s.get_parts(s.polygonize(s.get_parts(edges)))
    point = s.point_on_surface(s.set_precision(cells, 0))
    landed = s.contains(reserve, point)
    bucket = [[] for _ in cells]
    for i, j in zip(*s.STRtree(shapes).query(point, predicate="within")):
        if mask[j] and landed[i]:
            continue
        bucket[i].append(j)
    for poly, candidates in zip(cells, bucket):
        if not candidates or poly.area < 1e-8:
            continue
        # Higher detail wins, with later lines winning ties. Textures use
        # the original local coordinates even when the mesh has been cut.
        solid = None
        stencil = None
        for j in sorted(candidates, reverse=True):
            if palette[rows[j][2]][0] in STENCILS:
                if stencil is None:
                    stencil = j
            else:
                solid = j
                break
        base = 0.0
        for j in (solid, stencil):
            if j is None:
                continue
            _, h, kind, bearing, origin, colour, scale, terrain, road = rows[j]
            y = h if h > 0.057 else 0.047 if h >= 0.043 else 0.041
            if j == stencil:
                y = max(base + 0.005, y)
            base = y
            m.tri(poly, y, kind, bearing, origin, colour, scale, terrain)


def set_joint(m, ribbons):
    # Keep the as-built elevations on each exposed edge for the return
    # between the footway and the stone. Drop shared triangulation diagonals.
    sides = np.stack((ribbons, np.roll(ribbons, -1, axis=1)), axis=2).reshape(-1, 2, 3)
    span = sides[:, :, [0, 2]]
    segments = np.sort(np.ascontiguousarray(span.astype("f4")).view("<u8").reshape(-1, 2))
    keys, at, num = np.unique(segments, axis=0, return_index=True, return_counts=True)
    m.stopEdges = sides[at[num == 1]].astype("f8")


def stitch(m):
    from measure import level

    # Emit a single riser for an actual step. Printed lines do not own a
    # slab edge. All powers of two in the survey grid fit exactly in f32.
    raw = np.vstack(m.pool).reshape(-1, 3, 13)
    kind = np.rint(-raw[:, 0, 12] - 500).astype(int)
    top = raw[(kind > 0) & ~np.isin(kind, STENCILS)]
    ab = np.stack((top, np.roll(top, -1, axis=1)), axis=2).reshape(-1, 2, 13)
    keys = np.ascontiguousarray(ab[:, :, [0, 2]]).view("<u8").reshape(-1, 2)
    keys = np.sort(keys, axis=1)
    idx = np.lexsort((keys[:, 0], keys[:, 1]))
    start = np.flatnonzero(np.r_[True, (np.diff(keys[idx], axis=0) != 0).any(1)])
    count = np.diff(np.r_[start, len(ab)])
    assert (count <= 2).all(), (m.tag, count.max())
    left = ab[idx[start]]
    right = ab[idx[start + count - 1], ::-1]
    a = left[:, :, :3].astype(float)
    b = right[:, :, :3].astype(float)
    rim = count == 1
    b[rim] = a[rim]
    b[rim, :, 1] -= 0.26
    segments = m.stopEdges
    xz = segments[:, :, [0, 2]]
    pts = a[rim][:, :, [0, 2]].reshape(-1, 2)
    ix = s.STRtree(s.linestrings(xz)).nearest(s.points(pts))
    ray = xz[ix, 1] - xz[ix, 0]
    along = np.clip(np.sum((pts - xz[ix, 0]) * ray, axis=1) / np.maximum(1e-14, np.sum(ray * ray, axis=1)), 0, 1)
    heel = segments[ix, 0] + along[:, None] * (segments[ix, 1] - segments[ix, 0])
    distance = np.linalg.norm(heel[:, [0, 2]] - pts, axis=1).reshape(-1, 2)
    match = distance.max(1) < 0.018
    # A narrow recessed joint bridges to the exact sloping stone. No
    # arbitrarily lifted sheets or depth offsets over the original flags.
    heel[:, 1] -= level(m.q.key, heel[:, [0, 2]])
    b[np.flatnonzero(rim)[match]] = heel.reshape(-1, 2, 3)[match]
    keep = rim | (np.abs(a[:, :, 1] - b[:, :, 1]).max(1) > 0.00003)
    a = a[keep]
    b = b[keep]
    colour = left[keep, 0, 3:6] * 0.64
    quads = np.stack([a[:, 0], a[:, 1], b[:, 0], a[:, 1], b[:, 1], b[:, 0]], axis=1)
    pts = quads.reshape(-1, 3, 3)
    xyz = pts.copy()
    xyz[:, :, 1] += level(m.q.key, pts[:, :, [0, 2]])
    n = np.cross(xyz[:, 1] - xyz[:, 0], xyz[:, 2] - xyz[:, 0])
    length = np.linalg.norm(n, axis=1)
    n = n / np.maximum(length[:, None], 1e-15)
    valid = length > 1e-8
    n[n[:, 1] < -0.01] *= -1.0
    m.verts(pts[valid].reshape(-1, 3), np.repeat(colour, 2, axis=0)[valid].repeat(3, 0), n[valid].repeat(3, 0), 113)
