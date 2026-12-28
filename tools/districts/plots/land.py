"""Measured building lines and ground reservations from the two live districts."""

import json
import math
import os
from pathlib import Path
from types import SimpleNamespace as NS

import shapely as s
from shapely import LineString, Point, Polygon, box
from shapely import affinity as af

scratch = Path(os.environ["DC_UNDERLAY"])


def pieces(g):
    if g is None or g.is_empty:
        return
    if g.geom_type == "Polygon":
        yield g
    elif hasattr(g, "geoms"):
        for p in g.geoms:
            yield from pieces(p)


def clean(g, k=0.001):
    return s.union_all([p for p in pieces(g) if p.area > k])


def union(items):
    return s.union_all(list(items))


def shape(x, z, w, d, theta=0):
    return af.rotate(box(x - w / 2, z - d / 2, x + w / 2, z + d / 2), theta, origin=(x, z), use_radians=True)


def flatcoords(seq):
    return [round(float(x), 2) for point in seq for x in point]


def path(g, eps=0.045):
    polys = []
    for p in pieces(g.simplify(eps) if eps else g):
        if p.area < 0.012:
            continue
        polys.append([flatcoords(r.coords[:-1]) for r in [p.exterior, *p.interiors]])
    return polys


def segment(xs, ys, width):
    return LineString([xs, ys]).buffer(width * 0.5, cap_style=2)


def oriented(cx, cz, ux, uz, width, depth):
    return shape(cx, cz, width, depth, math.atan2(-ux, uz))


def door(x, z, w, nx, nz, id=-1):
    return NS(x=x, z=z, w=w, nx=nx, nz=nz, id=id, point=Point(x, z))


def lot(id, title, roof, doors, zone, access, kind, base=None):
    return NS(
        id=id,
        name=title,
        roof=roof,
        foot=base if base is not None else roof,
        doors=doors,
        zone=zone,
        access=access,
        kind=kind,
        pt=roof.centroid,
    )


def terrain(key):
    p = json.loads((scratch / (key + ".json")).read_text())
    street = []
    side = []
    shapes = []
    for a in p["ground"]:
        points = [(r["x"], r["z"]) for r in a["points"]]
        if a["closed"]:
            shapes.append(Polygon(points))
            continue
        kerb = 1.25 if a["groundType"] == "road_tarmac" else 0.85
        centre = LineString(points)
        street.append(centre.buffer(a["width"] / 2, cap_style=2, join_style=2))
        side.append(centre.buffer(a["width"] / 2 + kerb, cap_style=2, join_style=2))
    land = Polygon(p["perimeter"])
    assert land.is_valid
    carriage = union(street) & land
    public = union(side) & land
    fronts = union(shapes) & land
    lots = []
    for a in p["lots"]:
        doors = [door(x, z, w, u, v, int(n)) for x, z, w, n, u, v in a["doors"]]
        lots.append(lot(a["address"], a["name"], Polygon(a["plan"]), doors, a["address"][0], "open", a["kind"]))
    for i, (h, l) in enumerate(zip(p.get("works", {}).get("halls", []), p.get("works", {}).get("layouts", []))):
        zone, name, x, z, w, d, kind, turn = h
        doors = [door(*a) for a in l["doors"]]
        lots.append(lot("M%02d" % (i + 1), name, shape(x, z, w, d, math.radians(turn)), doors, zone, "hall", kind))
    opened = lots.copy()
    for i, (title, (x, z, w, d, degrees), h) in enumerate(p["compounds"]):
        closest = min(opened, key=lambda a: a.pt.distance(Point(x, z)))
        lots.append(
            lot(
                "X%02d" % (i + 1),
                title,
                shape(x, z, w, d, math.radians(degrees)),
                [],
                closest.zone,
                "sealed",
                "compound",
            )
        )
    for i, (x, z, w, d, cx, cz, w1, d1, h, turn) in enumerate(p.get("podiums", [])):
        closest = min(opened, key=lambda a: a.pt.distance(Point(x, z)))
        lots.append(
            lot(
                "T%03d" % (i + 1),
                "Podium by " + closest.name,
                shape(x, z, w, d, turn),
                [],
                closest.zone,
                "sealed",
                "podium",
                shape(cx, cz, w1, d1, turn),
            )
        )
    rails = [LineString(t) for t in p.get("works", {}).get("tracks", [[[-305.3, 55.795], [305.3, -35.795]]])]
    gates = [Point(x, z) for x, z in p["crossings"]]
    railwidth = 3.3 if key == "P" else 5.4
    railbank = union(r.buffer(railwidth, cap_style=2) for r in rails) & land
    # Under the viaduct and across the main line, protect all six playable openings.
    if key == "H":
        barrier = railbank - union(pt.buffer(7) for pt in gates)
    else:
        barrier = box(9, -450, 25, 450) - union(pt.buffer(13) for pt in gates)
    walls = [LineString([(x, z), (u, v)]) for x, z, u, v, _ in p["walls"]] + [
        LineString(row) for row in p.get("works", {}).get("cordon", [])
    ]
    fences = union(w.buffer(0.18, cap_style=3) for w in walls)
    occupied = union(b.foot for b in lots)
    roofs = union(b.roof for b in lots)
    byid = {b.id: b for b in lots}
    assert len(byid) == len(lots)
    return NS(
        key=key,
        p=p,
        land=land,
        lots=lots,
        opened=opened,
        lookup=byid,
        public=public,
        street=carriage,
        side=public - carriage,
        pads=fronts,
        rails=rails,
        gates=gates,
        railbank=railbank,
        barrier=barrier,
        walls=walls,
        fences=fences,
        foot=occupied,
        roofs=roofs,
    )


def parcels(k):
    q = terrain(k)
    q.book = json.loads((Path("design/maps") / district(k) / "plots.json").read_text())
    for lot in q.opened:
        address = q.book["buildings"][lot.id]
        assert len(lot.doors) == len(address["paths"]), lot.id
        for door, (main, coords) in zip(lot.doors, address["paths"]):
            door.main = main
            assert math.dist((door.x, door.z), coords[:2]) < 1.5, (lot.id, coords[:2])
        front = next(d for d in lot.doors if d.main)
        lot.theta = math.atan2(front.nz, front.nx) - math.pi / 2
    return q


def district(k):
    return {"H": "highcross", "P": "blackpine"}[k]
