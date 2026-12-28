"""Rebuild the district property meshes from a fresh uncut Studio survey.

Run from the repository root with numpy and shapely 2.1+ available. Normal
game builds use the checked-in meshes and do not require this environment.
"""

import argparse
import gzip
import json
import os
import subprocess
import tempfile
from pathlib import Path


def cells(g):
    """Collision uses axis-aligned blocks. Follow rotated edges in narrow strips."""
    for poly in pieces(g):
        x0, z0, x1, z1 = poly.bounds
        if (x1 - x0) * (z1 - z0) - poly.area < 0.00005:
            yield poly.bounds
            continue
        depth = x1 - x0 < z1 - z0
        n = max(1, math.ceil((z1 - z0 if depth else x1 - x0) / 0.097))
        t = np.linspace(z0 if depth else x0, z1 if depth else x1, n + 1)
        windows = s.box(x0, t[:-1], x1, t[1:]) if depth else s.box(t[:-1], z0, t[1:], z1)
        for part in s.intersection(poly, windows):
            for face in pieces(part):
                if face.area > 0.000004:
                    yield face.bounds


def obstacles(p):
    rows = []
    for g, kind, top in p.no_go:
        # An open-panel leaf stops movement. It has a real opening beyond
        # its tip. Piers and angle iron posts remain independent hard targets.
        tag = -6 if kind in ("mesh", "leaf", "rail", "folded mesh", "guide rail") else 0
        for x, z, u, v in cells(g):
            rows.append([(x + u) * 0.5, (z + v) * 0.5, max(u - x, 0.003), max(v - z, 0.003), 0.0, top, tag])
    if not rows:
        return []
    b = np.array(rows)
    x, z = b[:, 0], b[:, 1]
    grade = level(p.q.key, b[:, :2])
    if p.tag == "Barracks halt":
        b[:, 5] += 0.151 - grade
    if p.tag == "Market hall":
        step = np.where((z > 96) & (z < 110), 0.147, np.clip((149.0 - z) * 0.009, 0.047, 0.14))
        b[:, 5] += step - grade
    if p.tag == "Green chain":
        weight = np.clip(np.minimum(x + 194, -116 - x) / 3.0, 0.0, 1.0)
        b[:, 5] += (0.061 - grade) * weight
    assert np.isfinite(b).all() and b[:, 5].min() > 0.05 and b[:, 5].max() < 5.0
    return b.round(5).tolist()


def encode(points):
    xyz = np.rint(points[:, :3] * 512).astype("i4")
    pigment = np.rint(np.clip(points[:, 3:6] * 255, 0, 255)).astype("i4")
    n = points[:, 6:9].astype(float)
    n = np.rint(127 * n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1.0e-5)).astype("i4")
    m = points[:, 9].astype("i4")
    uv = np.rint(points[:, 10:12] * 512).astype("i4")
    course = points[:, 12] < -500
    finish = -points[course, 12].astype("i4") - 500
    assert abs(uv).max() < 262144 and 0 < finish.min() <= finish.max() <= 23
    assert np.isin(m[course], [116, 134]).all()
    m[course] = np.where(m[course] == 116, 160, 192) + finish
    data = np.column_stack([xyz, pigment, n, m, uv]).reshape(-1, 3, 12)
    a, b, c = data[:, :, :3].astype("i8").transpose(1, 0, 2)
    # The street format is quantised. A flake below that precision should
    # disappear here rather than turn into a singular normal in the shader.
    normal = np.cross(b - a, c - a)
    valid = np.any(normal != 0, axis=1)
    good = data[valid].reshape(-1, 12)
    vertices, ids = np.unique(good, axis=0, return_inverse=True)
    assert np.isfinite(points).all()
    return vertices.tolist(), ids.reshape(-1, 3).tolist()


def bake(k, plans=None):
    q = parcels(k)
    places = [f(q) for f in sites(k)]
    floor, count = floor_mesh(q, places)
    street_data = street(k)
    solids = []
    atlas = []
    banks = [floor]
    for p in places:
        p.setInlays()
        if p.tag == "Barracks halt":
            grade_stop(p)
        if p.tag == "Green chain":
            grade_mill(p)
        if p.tag == "Market hall":
            grade_market(p)
        stitch(p)
        extra = np.vstack(p.pool)
        extra[:, 1] += level(k, extra[:, [0, 2]])
        banks.append(extra)
        solids.extend(obstacles(p))
        atlas.append(dict(name=p.tag, fences=p.fences, routes=p.routes, notes=p.notes))
    if plans is not None:
        # Retain the actual footprints and swept vehicle paths for drafting.
        # Keep the working drawings out of runtime and public atlas data.
        plans.mkdir(parents=True, exist_ok=True)
        records = [
            dict(**meta, ground=p.plan, edges=p.edges, areas=p.bounds, vehicles=p.load)
            for p, meta in zip(places, atlas)
        ]
        (plans / (district(k) + ".json")).write_text(
            json.dumps(records, allow_nan=False, ensure_ascii=False) + "\n"
        )
    points, faces = encode(np.vstack(banks))
    corners = [[*source, *to] for source, to in sorted(street_data.changes.items())]
    print(
        k,
        len(points),
        "vertices",
        len(faces),
        "triangles",
        len(corners),
        "graded corners",
        len(solids),
        "solids",
        flush=True,
    )
    data = dict(vertices=points, faces=faces, corners=corners, foundation=count, solids=solids, atlas=atlas)
    return json.dumps(data, separators=(",", ":"), allow_nan=False, ensure_ascii=False).encode()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--plans", type=Path, help="write working plan geometry and vehicle paths to this folder")
    parser.add_argument("--survey", type=Path, help="reuse a raw --plot-base export")
    parser.add_argument("--check", action="store_true", help="compare with both shipping sources")
    parser.add_argument("--district", choices=["H", "P", "HP"], default="HP")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="dc-plots-") as work:
        root = Path.cwd()
        scratch = (args.survey or Path(work)).resolve()
        os.environ["DC_UNDERLAY"] = str(scratch)
        import math

        import numpy as np
        import shapely as s
        from grounds import floor_mesh
        from land import district, parcels, pieces
        from market import grade_market
        from measure import level
        from precincts import grade_stop, sites
        from streetwork import stitch, street
        from timber import grade_mill

        studio = root / "tools/studio-rs"
        if not args.survey:
            subprocess.run(["cargo", "build", "--release", "--locked"], cwd=studio, check=True)
        for k in args.district:
            if not args.survey:
                binary = studio / os.environ.get("CARGO_TARGET_DIR", "target") / "release/dead-current-studio"
                subprocess.run([binary, "--export-" + district(k), scratch, "--plot-base"], check=True)
            asset = root / "design/maps" / district(k) / "surface.json.gz"
            output = bake(k, args.plans)
            if args.check:
                # Compare the content, not gzip headers or zlib version.
                if gzip.decompress(asset.read_bytes()) != output:
                    raise SystemExit("Rebake " + str(asset))
            else:
                asset.write_bytes(gzip.compress(output, compresslevel=9, mtime=0))
