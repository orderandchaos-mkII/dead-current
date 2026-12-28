"""Cut street-facing property ground directly into the original district floor.

The main plate stays at its surveyed elevation. Beds, worn yards, entrances
and footpaths are neighbouring faces, not alpha decals. Retain the sloped
perimeter, underpasses and raised road assembly in their native meshes.
"""

import math
import random
from collections import defaultdict

import numpy as np
import shapely as s
from blockart import Basis, mitre
from land import clean, pieces, union
from shapely import LineString, Polygon, box
from skin import axes2, azimuth, palette, rgb, signed
from streetwork import street

GRID = 1 / 512

# Ground at the working face, the door itself and the public approach.
# Groups share a material family where the sites have the same use.
FAMILY = {
    "linen": ("cool", "pours", "grey"),
    "courtyard": ("setts", "herring", "flag"),
    "garden": ("grass", "brindle", "honey"),
    "communal": ("garden", "warm", "grey"),
    "arcade": ("band", "dressed", "setts"),
    "medical": ("basalt", "cool", "flag"),
    "freight": ("lane", "yards", "scatter"),
    "trams": ("ballast", "plinth", "slate"),
    "mill": ("chips", "yards", "gritway"),
    "workshop": ("scatter", "pours", "grey"),
    "furnace": ("ballast", "basalt", "rock"),
    "intake": ("verge", "plinth", "soiled"),
    "patrol": ("rock", "caststone", "basalt"),
    "fleet": ("asphalt", "yards", "slate"),
    "camp": ("lichen", "yards", "gritway"),
}
palette["caststone"] = (2, "71746a")
palette["smoked"] = (7, "505456")
palette["border"] = (10, "535653")
palette["clinker"] = (6, "554f46")
palette["field"] = (5, "434a34")
palette["worn"] = (6, "776853")
palette["rails"] = (6, "4a4640")
palette["breakstone"] = (6, "676258")
palette["dock"] = (2, "676960")


def assign(key):
    # Each row corresponds to named holdings in plots.json. A gatehouse by
    # a transfer yard does not turn the whole siding into a guard parade.
    if key == "H":
        groups = {
            "linen": [6, 57],
            "courtyard": [25, 27, 31, 33, 35, 42, 50],
            "garden": [21, 24, 29],
            "communal": [23, 47],
            "arcade": [12, 16, 20, 30, 32, 40, 43, 45, 51, 54, 59],
            "medical": [1, 13, 48, 49, 58],
            "freight": [7, 15, 18, 37, 38, 41],
            "trams": [2, 5, 52],
            "workshop": [8, 11, 19, 26, 55],
            "intake": [4, 9, 10, 14, 22, 28, 34, 44, 46, 53, 56],
            "patrol": [3, 17, 36],
            "fleet": [39],
        }
    else:
        groups = {
            "camp": [1, 5, 11, 35, 39],
            "communal": [2, 10, 37, 41],
            "mill": [4, 15, 34],
            "trams": [28, 36],
            "freight": [7, 22, 25, 29, 31],
            "arcade": [33, 38, 42],
            "furnace": [3, 16, 17, 26],
            "medical": [18, 24],
            "workshop": [19, 20, 27, 40],
            "intake": [12, 14],
            "patrol": [6, 9, 13, 23, 32],
            "fleet": [8, 21, 30],
        }
    result = {}
    for family, ids in groups.items():
        for i in ids:
            g = "%s%02d" % (key, i)
            assert g not in result
            result[g] = family
    return result


def rings(data):
    def loop(values):
        return np.reshape(values, (-1, 2))

    def poly(r):
        return Polygon(loop(r[0]), [loop(o) for o in r[1:]])

    return clean(s.union_all([s.make_valid(poly(row)) for row in data]))


def buffer(p, r):
    return p.buffer(r, cap_style=2, join_style=2, mitre_limit=1.7)


def tidy(p, w):
    if p.is_empty:
        return p
    return clean(buffer(buffer(p, -w), w).intersection(p).simplify(0.066), 0.27)


def close(p, w):
    return buffer(buffer(p, w), -w)


def bearing(b):
    if b.doors:
        return b.theta
    a, c = list(b.foot.exterior.coords)[:2]
    return azimuth(a, c)


def foundation(key):
    t = street(key)
    ids = np.flatnonzero(np.isin(t.mat[::3], [116, 134])) * 3
    ids = ids[(t.xyz[:, 1].reshape(-1, 3)[ids // 3] == 0).all(axis=1)]
    origin = t.batches[np.searchsorted(t.batches[:, 0], ids, side="right") - 1, 2:4]
    xyz = t.xyz.reshape(-1, 3, 3)[ids // 3][:, :, [0, 2]] / 512 + origin[:, None, :]
    plate = s.polygons(xyz)
    shape = s.union_all(plate, grid_size=GRID).simplify(0.0001)
    hard = s.union_all(plate[t.mat[ids] == 116], grid_size=GRID).simplify(0.0001)
    assert abs(s.area(plate).sum() - shape.area) < 0.0001
    return shape, hard, len(ids)


def properties(q, details, plate, hard):
    schedule = assign(q.key)
    assert set(schedule) == {g["g"] for g in q.book["groups"]}
    rows = []

    def add(layer, g, kind, angle=0, at=(0.0, 0.0)):
        if g.is_empty:
            return
        for part in pieces(g):
            if part.area > 0.009:
                rows.append((layer, part, kind, angle, at))

    add(0, plate, "land")
    add(1, hard, "slab")
    # Kerbs and road closures keep their own sloping flags. The narrow
    # overlap under a door or existing footway hides gaps at angled joins.
    reservation = q.railbank | buffer(q.street, 0.28) | union([d.block for d in details])
    free = ((q.land - reservation) - buffer(q.foot, -0.18)) & buffer(plate, -0.032)
    court_styles = {
        "garden": "grass",
        "service": "yards",
        "square": "cool",
        "timber": "chips",
        "parade": "caststone",
        "rail": "rails",
    }
    for c in q.book["courts"]:
        site = rings(c["r"]) & free
        if site.is_empty:
            continue
        lot = q.lookup[c["ids"][0]]
        style = court_styles[c["kind"]]
        if c["kind"] == "garden" and q.key == "P":
            style = "field"
        if c["kind"] == "service" and schedule[c["g"]] == "furnace":
            style = "clinker"
        if c["kind"] == "service" and schedule[c["g"]] == "fleet":
            style = "smoked"
        if c["kind"] == "square" and schedule[c["g"]] == "arcade":
            style = "setts"
        if c["kind"] == "service" and schedule[c["g"]] == "freight":
            style = "dock"
        centre = lot.pt.coords[0]
        theta = bearing(lot)
        field = tidy(site, 0.44)
        add(5, field, "border" if c["kind"] in ("garden", "square", "parade") else "breakstone", theta, centre)
        add(6, buffer(field, -0.21 if c["kind"] == "garden" else -0.34), style, theta, centre)
    # Build the land immediately used by the property. A cadastral line
    # across an empty yard is not a reason to change the asphalt.
    paths = defaultdict(list)
    closest = {}
    for site in q.book["units"]:
        family = schedule[site["g"]]
        floor, entry, approach = FAMILY[family]
        boundary = rings(site["shape"])
        dom = boundary & free
        if dom.is_empty:
            continue
        buildings = [q.lookup[x] for x in site["ids"]]
        principal = next((b for b in buildings if b.doors), buildings[0])
        at = principal.pt.coords[0]
        angle = bearing(principal)
        apron = {k: rings(v) & free for k, v in site["apron"].items()}
        body = union(b.foot for b in buildings)
        # Use a setback on residences, a turning margin at the works,
        # and an inspection strip on the blind side of tower bases.
        width = {
            "rail": 2.2,
            "secure": 3.15,
            "garden": 4.28,
            "timber": 5.35,
            "plant": 1.78,
            "public": 2.77,
            "yard": 4.47,
        }[site["kind"]]
        inner = buffer(body, width)
        if apron:
            inner = inner | buffer(union(apron.values()), 0.68)
        main = tidy(dom & close(inner, 0.88), 0.27)
        add(2, main, floor, angle, at)
        base = buffer(body, 0.52 if site["kind"] != "plant" else 0.92) & dom
        add(4, base, "breakstone" if q.key == "P" else "run", angle, at)
        add(7, buffer(body, 0.176) & dom, "border", angle, at)
        for role, shape in apron.items():
            if role == "plinth":
                add(8, shape, "plinth", angle, at)
                continue
            public = role == "front"
            style = entry if public or role == "yard" else "soiled"
            add(20, shape, "stone" if public else "border", angle, at)
            add(21, buffer(shape, -0.166 if public else -0.115), style, angle, at)
        for b in buildings:
            for door, (main, way) in zip(b.doors, q.book["buildings"][b.id]["paths"]):
                line = LineString(np.reshape(way, (-1, 2)))
                path = approach if main else "soiled" if q.key == "H" else "worn"
                radius = 1.16 if main else 0.827
                if main and family in ("arcade", "medical", "courtyard"):
                    radius = 1.49
                if main and b.access == "hall":
                    radius = min(2.58, max(1.32, door.w * 0.5 + 0.23))
                # Carry the whole trip across shared land. Bring the branch
                # tight to its own landing, aligned with the jambs.
                paths[(site["g"], path, main)].append(buffer(line, radius))
                closest[site["g"]] = (angle, at)
                front = math.atan2(door.nz, door.nx) - math.pi / 2
                r = Basis((door.x, door.z), front)
                step = door.w * 0.5 + 0.26
                add(24, r.rect(-step, 0.098, step, 0.68) & free, "basalt", front, r.at)
                if main and door.w < 3.1:
                    add(25, r.rect(-step + 0.08, 0.49, step - 0.08, 0.61) & free, "run", front, r.at)
    for (group, path, main), pieces_ in paths.items():
        angle, at = closest[group]
        path_shape = (close(union(pieces_), 0.64) & free).simplify(0.064)
        if main:
            add(11, buffer(path_shape, 0.121) & free, "border", angle, at)
        add(13 if main else 10, path_shape, path, angle, at)
    tree_beds(q, sorted(rows, key=lambda r: r[0]), free, add)
    return sorted(rows, key=lambda r: r[0])


def tree_beds(q, rows, free, add):
    from measure import trunks

    # Use the final trunk centres, including the mill's forest. An offset
    # planting cut can extend into an adjoining lawn without paving over it.
    wood = trunks(q.key)
    roots = s.points(wood[:, :2])
    candidates = s.STRtree([row[1] for row in rows])
    i, j = candidates.query(roots, predicate="dwithin", distance=0.62)
    surface = np.zeros(len(roots), dtype=int)
    np.maximum.at(surface, i, j)
    s.prepare(free)
    count = 0
    for n in np.flatnonzero(surface):
        tree = roots[n]
        layer, shape, style, angle, _ = rows[surface[n]]
        if not s.contains(free, tree):
            continue
        if layer > 1 and palette[style][0] in (5, 6, 16):
            # A soft yard needs no additional planting edge. Find paved
            # walkways cutting into it, including just the edge of a slab.
            nearby = [
                a
                for a in candidates.query(tree, predicate="dwithin", distance=0.51)
                if rows[a][0] > 1 and palette[rows[a][2]][0] not in (5, 6, 16)
            ]
            if not nearby:
                continue
            _, shape, style, angle, _ = rows[max(nearby)]
        x, z, w = map(float, wood[n])
        basis = Basis((x, z), angle)
        radius = 0.54 + 0.42 * w
        if q.key == "H" or style in ("cool", "grey", "setts", "band", "flag", "herring", "basalt", "border"):
            # City trees sit in a squared pit with a flush battered rim.
            r = radius
            pit = basis.transform(mitre(-r, -r, r, r, 0.155))
            add(30, pit & free, "stone", angle, basis.at)
            add(31, buffer(pit, -0.096) & free, "run", angle, basis.at)
            add(32, buffer(pit, -0.151) & free, "loam", angle, basis.at)
        else:
            # In the works the unsealed edge erodes back to chips and soil.
            rng = random.Random((round(x * 512) << 20) + round(z * 512))
            outline = []
            for k in range(9):
                a = (k + rng.uniform(-0.18, 0.18)) * math.tau / 9
                r = radius * rng.uniform(0.86, 1.32)
                outline.append(basis(math.cos(a) * r, math.sin(a) * r))
            pit = Polygon(outline)
            add(30, pit & free, "breakstone", angle, basis.at)
            add(31, buffer(pit, -0.128) & free, "loam", angle, basis.at)
        count += 1
    print(q.key, count, "tree beds", flush=True)


def floor_mesh(q, details):
    plate, hard, count = foundation(q.key)
    rows = properties(q, details, plate, hard)
    # A single snapped planar partition. No paper-thin overlaps, no
    # co-planar triangles on paths which share part of their route.
    polys = s.set_precision([r[1] for r in rows], GRID)
    x, z, r, b = plate.bounds
    grid = [LineString([(n, z - 1), (n, b + 1)]) for n in range(-480, 497, 16)]
    grid.extend(LineString([(x - 1, n), (r + 1, n)]) for n in range(-480, 497, 16))
    # Intersections with oblique perimeter edges (1:5 on Highcross) may
    # not lie on the packing grid. Tile right up to the bounding rectangles
    # of these few edges. Preserve the surveyed line inside each rectangle.
    corners = []
    for part in pieces(plate):
        for ring in (part.exterior, *part.interiors):
            for (x, z), (u, v) in zip(ring.coords, ring.coords[1:]):
                if x != u and z != v and abs(x - u) != abs(z - v):
                    corners.append(box(x, z, u, v))
    if corners:
        shield = union(corners)
        grid = list(s.difference(grid, shield)) + [shield.boundary]
    lines = s.union_all(list(s.boundary(polys)) + grid, grid_size=GRID)
    faces = s.get_parts(s.polygonize(s.get_parts(lines)))
    # An interior point on a sub-grid sliver must not snap back to its edge.
    mid = s.point_on_surface(s.set_precision(faces, 0))
    source = np.full(len(mid), -1, dtype=int)
    i, j = s.STRtree(polys).query(mid, predicate="within")
    np.maximum.at(source, i, j)
    take = (source >= 0) & s.contains(plate, mid)
    faces = faces[take]
    source = source[take]
    assert s.coverage_union_all(faces).equals(plate), (s.area(faces).sum(), plate.area)
    tris, which = s.get_parts(s.constrained_delaunay_triangles(faces), return_index=True)
    xy = s.get_coordinates(signed(tris)).reshape(-1, 4, 2)[:, :3].copy()
    paint = source[which]
    assert abs(s.area(tris).sum() - plate.area) < 0.002
    styles = np.array([r[2] for r in rows])[paint]
    shades = dict(palette, land=(0, "3a3f2e"), slab=(0, "606865" if q.key == "H" else "606463"))
    pigment = np.array([rgb(shades[r[2]][1]) for r in rows])[paint]
    finish = np.array([shades[r[2]][0] for r in rows])[paint]
    soil = (styles == "land") | np.isin(finish, [5, 6, 16])
    basis = np.array([axes2(r[3]) for r in rows])[paint]
    origin = np.array([r[4] for r in rows])[paint]
    uv = (xy - origin[:, None, :]) @ basis
    uv[finish == 0] = 0.0
    assert abs(uv).max() < 512
    # Same interchange format as the four detailed precincts.
    vertices = np.zeros((len(xy), 3, 13), dtype="f4")
    vertices[:, :, 0] = xy[:, :, 0]
    vertices[:, :, 2] = xy[:, :, 1]
    vertices[:, :, 3:6] = pigment[:, None, :]
    vertices[:, :, 7] = 1.0
    vertices[:, :, 9] = np.where(soil, 134, 116)[:, None]
    vertices[:, :, 10:12] = uv
    vertices[:, :, 12] = np.where(finish > 0, -500 - finish, 0)[:, None]
    print(
        q.key,
        "ground",
        len(tris),
        "triangles replacing",
        count,
        "on",
        round(plate.area),
        "m²,",
        round(s.area(tris[finish > 0]).sum()),
        "m² dressed",
        flush=True,
    )
    return vertices.reshape(-1, 13), count
