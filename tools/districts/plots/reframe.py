"""Measure and regrade only the street sections where a crossing meets the pavement."""

import struct

import numpy as np
import shapely as s
from blockart import R
from land import district, scratch
from precincts import busAxis, dropstop
from shapely import box


class Baked:
    def __init__(self, k, source=None):
        self.key = k
        self.raw = np.memmap(source or scratch / (district(k) + ".bin"), dtype="u1", mode="c")
        self.changes = {}
        count, n = map(int, struct.unpack_from("<ff", self.raw, 0))
        self.batches = np.ndarray((count, 6), "<f4", buffer=self.raw, offset=8)
        self.offset = 8 + count * 24
        self.n = n
        data = np.ndarray((n, 16), dtype="u1", buffer=self.raw, offset=self.offset)
        self.xyz = data[:, :6].view("<i2")
        self.norm = data[:, 9:12].view("i1")
        self.mat = data[:, 12]
        self.colour = data[:, 6:9]

    def neighbourhood(self, near):
        x0, z0, x1, z1 = near.bounds
        batches = self.batches[
            (self.batches[:, 2] > x0 - 65)
            & (self.batches[:, 2] < x1 + 65)
            & (self.batches[:, 3] > z0 - 65)
            & (self.batches[:, 3] < z1 + 65)
        ]
        indexes = []
        offset = []
        coords = []
        layers = []
        for start, n, x, z, r, l in batches:
            start, n = int(start), int(n)
            if n == 0:
                continue
            origin = [x, 96 if l == 5 else 0, z]
            v = (self.xyz[start : start + n].astype("f4") / 512 + np.array(origin, dtype="f4")).reshape((-1, 3, 3))
            center = v.mean(1)
            ids = np.flatnonzero(
                (center[:, 0] >= x0) & (center[:, 0] <= x1) & (center[:, 2] >= z0) & (center[:, 2] <= z1)
            )
            if len(ids):
                indexes.append(start + ids * 3)
                offset.append(np.tile(origin, (len(ids), 1)))
                coords.append(v[ids])
                layers.append(np.full(len(ids), l))
        return np.concatenate(indexes), np.concatenate(offset), np.concatenate(coords), np.concatenate(layers)


def update(t, ids, newpos):
    # Identify a kerb by its measured corners. Vertex indices, cell order and
    # unrelated prop edits must never change which street gets a dropped kerb.
    for index, positions in zip(ids, newpos):
        batch = np.searchsorted(t.batches[:, 0], index, side="right") - 1
        x, z = t.batches[batch, 2:4]
        origin = np.rint([x * 512, 0, z * 512]).astype(int)
        old = t.xyz[index : index + 3].astype(int)
        new = np.rint(positions * 512).astype(int)
        assert abs(new).max() < 32767
        for before, after in zip(old, new):
            if not np.array_equal(before, after):
                key = (int(t.mat[index]), *map(int, before + origin))
                target = list(map(int, after + origin))
                assert t.changes.setdefault(key, target) == target
        t.xyz[index : index + 3] = new


def fold_kerb(t, r, drop):
    # Retain the actual outer face and cap. Seat the replaced sidewalk as a
    # base below the paving. The two ends land on existing complete panels.
    from streetwork import FLARE, FLAT, KERB, TOE, road_parts

    ids, origin, tri, layer = t.neighbourhood(r.rect(-11.1, -30, 2.1, 36))
    cap, slab, sides = road_parts(t, ids, layer)
    xz = tri[:, :, [0, 2]].astype(float) - r.at
    u = xz @ r.u
    v = xz @ r.v
    mid = u.mean(1)
    use = (cap | slab | sides) & (np.minimum(abs(mid), abs(mid + 9)) < 1.32) & (v.mean(1) > -26) & (v.mean(1) < 32)
    assert use.any()
    xyz = tri[use].astype(float)
    u = u[use]
    v = v[use]
    y = xyz[:, :, 1]
    # Align the two inner joints to the edge of the tactile crossing. The
    # neighbouring joints start the flare. All copies of a vertex move together.
    delta = v - drop
    move = np.where(np.abs(delta) < 1.3, FLAT, np.where(np.abs(delta) < 2.86, FLARE, np.abs(delta)))
    dv = move * np.sign(delta) - delta
    xyz[:, :, [0, 2]] += dv[:, :, None] * np.asarray(r.v)
    support = np.clip((move - FLAT) / (FLARE - FLAT), 0.0, 1.0)
    inside = np.clip(np.minimum((v + 26.18) / 1.54, (32.43 - v) / 1.54), 0.0, 1.0)
    rear = slab[use, None] | (sides[use, None] & (np.maximum(u, -9 - u) > 0.8))
    top = np.where(rear, 0.103 + 0.073 * support, TOE + (KERB - TOE) * support)
    y[:] = np.where(y > 0.18, y + (top - y) * inside, y)
    update(t, ids[use], xyz - origin[use, None, :])


def flatten(t, region, level=71 / 512):
    ids, origin, v, layer = t.neighbourhood(region.buffer(3.75))
    from streetwork import road_parts

    cap, slab, side = road_parts(t, ids, layer)
    pick = cap | slab | side
    p = v[pick]
    belongs = s.intersects_xy(region, p[:, :, 0], p[:, :, 2])
    y = p[:, :, 1]
    road_face = side[pick, None] & (y > 0.18) & (p[:, :, 1].min(1)[:, None] > 0)
    # The slab beneath a new driveway sits below its exposed stone nosing.
    top = np.where(cap[pick, None] | road_face, level, 61 / 512)
    p[:, :, 1] = np.where(belongs & (y > 0.149) & (y < 0.265), top, y)
    moved = belongs.any(1)
    if moved.any():
        update(t, ids[pick][moved], p[moved] - origin[pick][moved, None, :])


def grade_roads(t):
    if t.key == "P":
        fold_kerb(t, busAxis, dropstop)
        flatten(t, R(-165.38, -211.04, -158.28, -207.52))
        return
    from market import pullin
    from vehicles import body

    footprint = s.union_all(body(pullin(), 2.48, 4.77, 1.25))
    flatten(t, footprint.buffer(1.14))
    flatten(t, box(-104.52, -308.23, -100.96, -302.42))
