"""Test the actual packed streets and dropped crossings in a native or web build."""

import gzip
import os
import shutil
import sys
import tempfile
from pathlib import Path

os.environ.setdefault("DC_UNDERLAY", "build/raids/districts")
import numpy as np
import shapely as s
from land import district
from reframe import Baked, busAxis, dropstop
from shapely import STRtree, box
from streetwork import FLARE, FLAT, KERB, TOE, match, road_parts


def check_coordinates(t):
    """Decode the signed upper byte, shared middle nibbles and low bytes as in scene.vert.

    A metric UV transform can rotate a paver or a stripe. It must preserve
    the ground length of each edge, including at negative tile coordinates.
    """
    ids = np.flatnonzero((t.mat >= 161) & (t.mat <= 215))
    assert len(ids) > 0 and len(ids) % 3 == 0
    origin = t.batches[np.searchsorted(t.batches[:, 0], ids, side="right") - 1, 2:4]
    ground = t.xyz[ids][:, [0, 2]] / 512 + origin
    data = np.ndarray((t.n, 16), dtype="u1", buffer=t.raw, offset=t.offset)[ids]
    high = data[:, [9, 11]].copy().view("i1").astype(int)
    mid = np.stack((data[:, 15] % 16, data[:, 15] // 16), axis=1).astype(int)
    uv = (high * 4096 + mid * 256 + data[:, 13:15]) / 512

    def lengths(points):
        tris = points.reshape(-1, 3, 2)
        return np.linalg.norm(tris - np.roll(tris, 1, axis=1), axis=2)

    worst = abs(lengths(ground) - lengths(uv)).max()
    assert worst < 0.004, (t.key, "stretched paving", worst)
    print(f"{t.key} {len(ids) // 3} textured faces, maximum edge error {worst * 1000:.2f} mm")


def paving(t):
    ids = np.flatnonzero((t.mat[::3] >= 161) & (t.mat[::3] <= 215)) * 3
    at = t.batches[np.searchsorted(t.batches[:, 0], ids, side="right") - 1]
    pos = t.xyz.reshape(-1, 3, 3)[ids // 3] / 512 + at[:, None, [2, 2, 3]] * np.array([1.0, 0.0, 1.0])
    assert np.all(at[:, 5] == 0) and (t.norm[ids, 1] == 127).all()
    # Flat cadastral ground was cut directly into the original plate. There
    # is no second surface beneath it. Check raised courses and paint here.
    use = pos[:, :, 1].max(1) > 0.001
    return pos[use], (t.mat[ids[use]] & 31)


def edge_segments(t, area):
    # For each pair of triangles on a front, choose the triangle carrying
    # both bottom corners. There is one, even on the sloping drops.
    ids, origin, v, l = t.neighbourhood(area.buffer(4))
    cls = road_parts(t, ids, l)[2] | ((t.mat[ids] == 113) & match(t, ids, [147, 144, 134]))
    at = v[:, :, 1]
    mask = (
        cls & (np.abs(at[:, 0] - 59 / 512) < 0.0001) & (np.abs(at[:, 1] - 59 / 512) < 0.0001) & (at[:, 2] > 0.126)
    )
    seg = v[mask][:, :2, [0, 2]].astype(float)
    seg = seg[np.linalg.norm(seg[:, 0] - seg[:, 1], axis=1) > 0.003]
    return s.linestrings(seg)


def survey(t, k, tris, paint, verbose=False):
    checks = []
    areas = (
        [("Wash court", box(-191, -388, -101, -277)), ("Market hall", box(-208, 96, -111, 144))]
        if k == "H"
        else [("Barracks halt", busAxis.rect(-26.1, -26.4, 39.2, 37)), ("Green chain", box(-242, -248, -114, -201))]
    )
    planar = s.polygons(tris[:, :, [0, 2]])
    ix = STRtree(planar)
    for tag, area in areas:
        lines = edge_segments(t, area)
        assert len(lines) > 50
        a, b = ix.query(lines, predicate="intersects")
        lengths = s.length(s.intersection(lines[a], planar[b]))
        hits = lengths > 0.0005
        print(
            f"{k} {tag}: {len(lines)} kerb sections, {len(set(a[hits]))} breached, {sum(lengths):.3f} m intersection",
            flush=True,
        )
        if verbose:
            for i, j in list(zip(a[hits], b[hits]))[:3]:
                print(" ", paint[j], np.round(tris[j], 4).flatten(), lines[i])
        checks.append((len(lines), len(set(a[hits])), sum(lengths)))
    return checks


def bed_planes(tri):
    a, b, c = tri.transpose(1, 0, 2)
    normal = np.cross(b - a, c - a)
    assert (np.abs(normal[:, 1]) > 1e-11).all()
    return np.stack((-normal[:, 0], -normal[:, 2], np.sum(normal * a, axis=1)), axis=1) / normal[:, 1:2]


def depth_test(t, tris, tag="inlays"):
    # A decal may have backing. Require actual physical separation. Test the
    # difference in elevation at every vertex of the projected intersection,
    # where the two affine height functions attain their extreme values.
    here = s.polygons(tris[:, :, [0, 2]])
    if tag == "district":
        ids, _, xyz, l = t.neighbourhood(box(*s.total_bounds(here)))
        keep = (
            (l == 0)
            & np.isin(t.mat[ids], [2, 90, 91, 116, 134])
            & (t.norm[ids, 1] > 126)
            & (xyz[:, :, 1].max(1) < 0.32)
        )
        other = xyz[keep].astype(float)
    else:
        other = tris
    there = s.polygons(other[:, :, [0, 2]])
    a, b = STRtree(there).query(here, predicate="intersects")
    if tag == "inlays":
        both = a < b
        a, b = a[both], b[both]
    margin = 0.0015
    near = (tris[a, :, 1].min(1) < other[b, :, 1].max(1) + margin) & (
        tris[a, :, 1].max(1) > other[b, :, 1].min(1) - margin
    )
    a, b = a[near], b[near]
    common = s.intersection(here[a], there[b])
    area = s.area(common)
    use = area > 1e-5
    if use.any():
        x, y = a[use], b[use]
        heights = bed_planes(tris[x]) - bed_planes(other[y])
        pts, i = s.get_coordinates(common[use], return_index=True)
        diff = (heights[i, :2] * pts).sum(1) + heights[i, 2]
        lo, hi = np.full(len(x), np.inf), np.full(len(x), -np.inf)
        np.minimum.at(lo, i, diff)
        np.maximum.at(hi, i, diff)
        fail = ((lo < -0.00015) & (hi > 0.00015)) | (np.maximum(abs(lo), abs(hi)) < margin)
        if fail.any():
            j = np.flatnonzero(fail)
            if "--detail" in sys.argv:
                for index in j[:18]:
                    print(
                        "cross",
                        x[index],
                        y[index],
                        float(common[use][index].area),
                        lo[index],
                        hi[index],
                        common[use][index].centroid,
                    )
                for index in j[:3]:
                    print("vertices", tris[x[index]].ravel(), other[y[index]].ravel())
            raise AssertionError(
                (t.key, tag, "intersecting or nearly coincident surfaces", len(j), common[use][j[0]].centroid)
            )
    print(t.key, tag, "clear of crossing or near-coincident ground surfaces")


def crossing(t):
    ids, _, v, l = t.neighbourhood(busAxis.rect(-11, dropstop - 5, 2, dropstop + 5))
    cap = road_parts(t, ids, l)[0]
    xyz = v[cap].reshape(-1, 3)
    offset = xyz[:, [0, 2]] - busAxis.at
    u = offset @ busAxis.u
    z = offset @ busAxis.v - dropstop
    for bank in [0, -9]:
        at = abs(u - bank) < 0.01
        for sign in [-1, 1]:
            for d, y in [(FLAT, TOE), (FLARE, KERB)]:
                use = at & (abs(z - d * sign) < 0.002)
                assert use.any() and (abs(xyz[use, 1] - y) < 0.0001).all(), (bank, sign, d)
        assert (xyz[at & (abs(z) < FLAT + 0.002), 1] == TOE).all()
    print("Both banks align with the crossing and its two flares.")


def check(key, dir, work):
    name = district(key) + ".bin"
    with gzip.open(dir / (name + ".gz"), "rb") as src, (work / name).open("wb") as out:
        shutil.copyfileobj(src, out, length=1 << 22)
    t = Baked(key, work / name)
    check_coordinates(t)
    tris, paint = paving(t)
    print(key, len(tris), "raised paving and stencil triangles")
    reports = survey(t, key, tris, paint, "--detail" in sys.argv)
    assert [n for n, _, _ in reports] == ([383, 276] if key == "H" else [194, 205])
    for n, h, length in reports:
        assert not h and length < 0.001
    depth_test(t, tris)
    depth_test(t, tris, "district")
    if key == "P":
        crossing(t)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="dc-road-check-") as tmp:
        directory = Path(sys.argv[1] if len(sys.argv) > 1 else "build/raids/districts")
        for k in "HP":
            if "--district" in sys.argv and k != sys.argv[sys.argv.index("--district") + 1]:
                continue
            check(k, directory, Path(tmp))
