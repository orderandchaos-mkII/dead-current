"""Site-specific street sections and furniture, drawn directly in world units.
The plan takes the exact sections, retaining faces and furniture from this geometry.
The collider and the drawing share the same plan dimensions."""

import math
import random

import numpy as np
import shapely as s
from land import clean, flatcoords, path, pieces, segment, shape
from shapely import Point, Polygon, box
from shapely import affinity as af
from skin import Mesh, azimuth, palette, rgb, ribbon, signed

palette.update(
    {
        "tie": (21, "5b4535"),
        "oak": (21, "83634b"),
        "conduit": (10, "485052"),
        "creep": (17, "6d695c"),
        "tide": (3, "5e7372"),
        "earthen": (6, "544536"),
        "lime": (8, "c0ca76"),
        "paint": (8, "f6d67c"),
    }
)
palette.update(
    {
        "grey": (3, "80827c"),
        "setts": (4, "7e7264"),
        "charcoal": (4, "454a49"),
        "banded": (17, "745345"),
        "warm": (4, "a35d40"),
        "cool": (3, "87877c"),
        "bed": (5, "514535"),
        "rough": (7, "343638"),
        "dressed": (3, "a09f91"),
        "cover": (20, "584c41"),
        "run": (10, "4c4a42"),
        "flint": (6, "716856"),
        "asphalt": (7, "393d3b"),
        "soiled": (3, "51514b"),
        "dirty": (3, "60605b"),
        "bedmoss": (5, "354630"),
        "rededge": (8, "d64b33"),
        "faded": (8, "b1a888"),
        "pale": (8, "cfc998"),
        "wear": (7, "232923"),
        "mortar": (10, "7e7d70"),
        "boarding": (17, "a5884c"),
        "wash": (3, "646c69"),
        "herring": (22, "895140"),
        "plinth": (2, "615c54"),
        "garden": (6, "515637"),
        "basalt": (2, "68695f"),
        "grass": (5, "515b38"),
        "cast": (23, "474848"),
        "rock": (6, "63594b"),
        "step": (10, "898477"),
        "lane": (7, "434643"),
        "ring": (10, "685d4a"),
        "loam": (5, "504432"),
        "gritway": (6, "887659"),
        "lichen": (5, "41503a"),
        "bark": (16, "866446"),
        "sleep": (21, "625345"),
        "water": (7, "263334"),
        "sill": (10, "ada698"),
    }
)


def P(*pairs):
    return Polygon(pairs)


def R(x1, z1, x2, z2):
    return box(x1, z1, x2, z2)


def mitre(x0, z0, x1, z1, cut):
    return P(
        (x0, z0 + cut),
        (x0 + cut, z0),
        (x1 - cut, z0),
        (x1, z0 + cut),
        (x1, z1 - cut),
        (x1 - cut, z1),
        (x0 + cut, z1),
        (x0, z1 - cut),
    )


def plus(a, b):
    return (a[0] + b[0], a[1] + b[1])


def minus(a, b):
    return (a[0] - b[0], a[1] - b[1])


def times(x, a):
    return (a[0] * x, a[1] * x)


def hat(a):
    return times(1 / math.hypot(*a), a)


def perp(a):
    return (-a[1], a[0])


def mix(a, b, t):
    return plus(a, times(t, minus(b, a)))


def pos(pt, y):
    return [pt[0], y, pt[1]]


class Basis:
    def __init__(self, at, angle):
        self.at = tuple(at)
        self.angle = angle
        self.u = (math.cos(angle), math.sin(angle))
        self.v = perp(self.u)

    def offset(self, x, z):
        return plus(times(x, self.u), times(z, self.v))

    def __call__(self, x, z):
        return plus(self.at, self.offset(x, z))

    def inv(self, p):
        dx, dz = minus(p, self.at)
        return (dx * self.u[0] + dz * self.u[1], dx * self.v[0] + dz * self.v[1])

    def transform(self, g):
        return af.affine_transform(g, [self.u[0], self.v[0], self.u[1], self.v[1], *self.at])

    def rect(self, x0, z0, x1, z1):
        return self.transform(R(x0, z0, x1, z1))

    def poly(self, *points):
        return P(*(self(*p) for p in points))

    def shift(self, x, z, r=0):
        return Basis(self(x, z), self.angle + r)


class Place(Mesh):
    def __init__(self, q, envelope, tag):
        super().__init__(q, envelope)
        self.tag = tag
        self.random = random.Random(tag)
        self.block = envelope
        self.domain = envelope - q.foot
        self.plan = []
        self.edges = []
        self.no_go = []
        self.routes = []
        self.notes = []
        self.bounds = []
        self.load = []

    def geometry(self, g):
        return (path(g, 0.02), [round(v, 2) for v in g.bounds])

    def span(self, g, style, height=0.04, note="", theta=0, datum=(0, 0), scale=1.0, trim=True):
        if trim:
            g = g.intersection(self.domain)
        if g.is_empty or g.area < 0.0003:
            return
        if not g.is_valid:
            g = clean(s.make_valid(g))
        self.plan.append([round(height, 4), style, *self.geometry(g), note])
        self.tri(g, height, style, theta, datum, scale=scale)
        return g

    def edge(self, points, w, style, h=0.063):
        self.span(ribbon(points, w), style, h, theta=azimuth(points[0], points[-1]), datum=points[0])

    def wallshadow(self, shape, depth=0.16, level=0.07, kind="run"):
        self.span(shape.buffer(depth, join_style=2) - shape, kind, level)

    def solid(self, g, col="676659", top=0.42, base=0.0, code=113, lit=1.0, kind="", save=False):
        if g.area < 0.00004:
            return
        shade = rgb(col) if isinstance(col, str) else np.array(col)
        if save:
            self.edges.append([kind, *self.geometry(g), top])
        for poly in pieces(g):
            if len(poly.exterior.coords) == 5 and not poly.interiors:
                a, b, c, d = [pos(p, top) for p in signed(poly).exterior.coords[:-1]]
                self.verts([a, b, c, a, c, d], shade * 1.078 * lit, (0, 1, 0), code)
            else:
                tri = s.constrained_delaunay_triangles(poly)
                xyz = s.get_coordinates(signed(tri))
                if len(xyz):
                    self.verts(
                        [pos(pt, top) for pt in xyz.reshape(-1, 4, 2)[:, :3, :].reshape(-1, 2)],
                        shade * 1.078 * lit,
                        (0, 1, 0),
                        code,
                    )
            for ring in [signed(poly).exterior, *signed(poly).interiors]:
                for a, b in zip(ring.coords, ring.coords[1:]):
                    if math.dist(a, b) < 0.0005:
                        continue
                    d = hat(minus(b, a))
                    n = perp(d)
                    u, v, w, x = pos(a, base), pos(b, base), pos(b, top), pos(a, top)
                    self.verts(
                        [u, w, v, u, x, w],
                        shade * lit * (0.923 + 0.061 * n[0] + 0.049 * n[1]),
                        (n[0], 0, n[1]),
                        code,
                    )

    def outline(self, g, c="827b69", w=0.13, h=0.18, bottom=0.001, kind="kerb"):
        self.solid(g - g.buffer(-w, join_style=2), c, h, bottom, 113, kind=kind, save=True)

    def housing(self, basis, x0, z0, x1, z1, base, top, col, mat=113):
        self.solid(basis.rect(x0, z0, x1, z1), col, top, base, mat)

    def pipe(self, a, b, r, col="727365", mat=118, n=7):
        a = np.array(a, dtype=float)
        b = np.array(b, dtype=float)
        forward = b - a
        L = np.linalg.norm(forward)
        if L < 0.0005:
            return
        forward /= L
        other = np.array([1, 0, 0]) if abs(forward[1]) > 0.8 else np.array([0, 1, 0])
        u = np.cross(forward, other)
        u /= np.linalg.norm(u)
        v = np.cross(forward, u)
        shade = rgb(col) if isinstance(col, str) else np.asarray(col)
        face = lambda i: u * math.cos(i * math.tau / n) + v * math.sin(i * math.tau / n)
        ux = face(0)
        for i in range(n):
            vx = face(i + 1)
            norm = (ux + vx) * (0.5 / math.cos(math.pi / n))
            A, B, C, D = a + ux * r, a + vx * r, b + vx * r, b + ux * r
            self.verts([A, B, C, A, C, D], shade * (0.92 + 0.09 * norm[1] + 0.076 * norm[2]), norm, mat)
            ux = vx

    def spindle(self, p, r, start, end, surface="777b70", mat=118, n=8):
        self.pipe(pos(p, start), pos(p, end), r, surface, mat, n)

    def barrier(self, g, symbol, height):
        self.no_go.append((g, symbol, height))

    def declare(self, g, kind, tag):
        self.bounds.append([kind, tag, *self.geometry(g)])

    def pin(self, x, z, title, body):
        self.notes.append([x, z, title, body])

    def route(self, pts, width, role, label):
        self.routes.append([role, width, flatcoords(pts), label])


def railing(m, a, b, height=0.84, gap=2.08, colour="939783", shoe="b84834", base=0.07, stems=True):
    run = math.dist(a, b)
    m.barrier(segment(a, b, 0.14), "guide rail", base + height)
    m.edges.append(["guard", *m.geometry(segment(a, b, 0.12)), base + height])
    n = max(1, round(run / gap))
    # Returned ends, recessed cast shoes and a weathered lower rail.
    v = hat(minus(b, a))
    for i in range(n + 1):
        p = mix(a, b, i / n)
        m.spindle(p, 0.075, base - 0.066, base + 0.134, "414744", n=7)
        m.spindle(p, 0.036, base + 0.1, base + height - 0.14, colour)
        m.spindle(p, 0.038, base + 0.17, base + 0.315, shoe)
        if i != n and i != 0:
            m.spindle(p, 0.034, base + height - 0.14, base + height, colour)
    for h, r in [(height, 0.035), (0.35, 0.022)]:
        m.pipe(
            pos(plus(a, times(0.14 if h == height else 0, v)), base + h),
            pos(plus(b, times(-0.14 if h == height else 0, v)), base + h),
            r,
            colour,
        )
    for p, t in [(a, 1), (b, -1)]:
        for j in range(4):

            def curve(i):
                theta = i * math.pi / 8
                return pos(
                    plus(p, times(t * 0.14 * (1.0 - math.cos(theta)), v)),
                    base + height - 0.14 + 0.14 * math.sin(theta),
                )

            m.pipe(curve(j), curve(j + 1), 0.036, colour)
        m.pipe(
            pos(plus(p, times(0.19 * t, v)), base + height),
            pos(plus(p, times(0.62 * t, v)), base + height),
            0.0365,
            shoe,
        )
    if stems:
        for j in range(1, n * 3):
            if not j % 3:
                continue
            p = mix(a, b, j / (n * 3))
            m.spindle(p, 0.012, base + 0.35, base + height, colour, n=4)


def curb(m, points, h=0.156, width=0.185, lo=0.018, col="817c6b", pitch=1.22):
    m.edges.append(["kerb", *m.geometry(ribbon(points, width)), h])
    for a, b in zip(points, points[1:]):
        length = math.dist(a, b)
        n = max(1, round(length / pitch))
        for i in range(n):
            p0 = mix(a, b, (i + 0.005) / n)
            p1 = mix(a, b, (i + 0.995) / n)
            g = segment(p0, p1, width)
            m.solid(g, col, h + m.random.uniform(-0.003, 0.003), lo, 113, m.random.uniform(0.9, 1.07))


def channel(m, a, b, width=0.27, h=0.077):
    axis = azimuth(a, b)
    m.span(segment(a, b, width + 0.18), "run", h - 0.008, theta=axis, datum=a)
    m.span(segment(a, b, width + 0.08), "stone", h - 0.006, theta=axis, datum=a)
    m.span(segment(a, b, width + 0.024), "black", h - 0.004, theta=axis, datum=a)
    m.span(segment(a, b, width), "slotted", h, theta=axis, datum=a)


def manhole(m, p, r=0.37, h=0.082):
    circle = Point(p).buffer(r, quad_segs=9)
    m.span(circle.buffer(0.08), "run", h - 0.008)
    m.span(circle.buffer(0.029), "cast", h - 0.004)
    m.span(circle, "plate", h, datum=p)
    m.edges.append(["cover", *m.geometry(circle), h])
    for a in [-0.68, 0.68]:
        m.span(shape(p[0] + a * r, p[1], 0.065, 0.11, 0), "black", h + 0.003)


def bollard(m, p, top=0.84, base=0.06, c="ac4a36"):
    m.span(Point(p).buffer(0.275, quad_segs=4), "run", base + 0.006)
    m.spindle(p, 0.119, base, base + 0.108, "42413b")
    m.spindle(p, 0.078, base + 0.067, base + top, c, 114, n=9)
    m.spindle(p, 0.081, base + top - 0.154, base + top - 0.062, "e6d4ac", n=9)
    m.solid(Point(p).buffer(0.081, quad_segs=3), "423f36", base + top + 0.015, base + top - 0.026, 118)
    m.edges.append(["post", *m.geometry(Point(p).buffer(0.135)), top + base])
    m.barrier(Point(p).buffer(0.13), "bollard", base + top)


def seat(m, basis, length=2.05, h=0.08, paint="8c5636", arms=False):
    a = basis
    L = length / 2
    m.barrier(a.rect(-L, -0.255, L, 0.274), "bench", h + 0.82)
    m.edges.append(["bench", *m.geometry(a.rect(-L, -0.27, L, 0.29)), h + 0.82])
    m.wallshadow(a.rect(-L + 0.1, -0.134, L - 0.1, 0.21), 0.083, h + 0.006, "dirty")

    def boxy(*args):
        m.housing(a, *args)

    for s0 in [-1, 1]:
        x = (L - 0.19) * s0
        boxy(x - 0.083, -0.272, x + 0.083, 0.232, h, h + 0.082, "404544", 114)
        boxy(x - 0.05, -0.185, x + 0.05, 0.161, h + 0.075, h + 0.368, "505c58", 118)
        boxy(x - 0.042, -0.3, x + 0.042, 0.263, h + 0.325, h + 0.388, "344044", 114)
        boxy(x - 0.038, 0.178, x + 0.038, 0.237, h + 0.366, h + 0.91, "3d4947", 114)
        if arms:
            m.pipe(pos(a(x, -0.24), h + 0.396), pos(a(x, -0.24), h + 0.575), 0.022)
            m.pipe(pos(a(x, -0.24), h + 0.575), pos(a(x, 0.24), h + 0.575), 0.022)
    for i in range(5):
        z = -0.275 + 0.103 * i
        boxy(-L, z, L, z + 0.087, h + 0.381, h + 0.436, rgb(paint) * m.random.uniform(0.86, 1.1), 136)
        for side in (-1, 1):
            x = (L - 0.19) * side
            m.solid(Point(a(x, z + 0.041)).buffer(0.013, quad_segs=2), "303534", h + 0.447, h + 0.434, 118)
    for j in range(2):
        boxy(-L, 0.111, L, 0.17, h + 0.58 + j * 0.17, h + 0.719 + j * 0.17, rgb(paint) * (1 - 0.07 * j), 136)


def grass(m, g, count, scale=0.9, level=0.15, seeds=None):
    if g.is_empty:
        return
    rng = m.random
    L, T, R0, B = g.bounds
    s.prepare(g)
    # Clumps grow from a few root points, leaving compacted ground in between.
    tints = seeds or ["6c7337", "556239", "687035", "485b34", "7a7745", "797645", "575735", "798057"]
    points = []
    for attempt in range(count * 20):
        if len(points) >= count:
            break
        x = rng.uniform(L, R0)
        z = rng.uniform(T, B)
        if not s.contains_xy(g, x, z):
            continue
        points.append((x, z))
    for x, z in points:
        shade = rgb(rng.choice(tints)) * rng.uniform(0.61, 1.03)
        size = scale * rng.uniform(0.45, 1.24)
        leaves = []
        for j in range(rng.randrange(3, 8)):
            r = rng.random() * math.tau
            leaflen = size * rng.uniform(0.092, 0.305)
            w = size * rng.uniform(0.006, 0.027)
            R = rng.uniform(0.05, 0.15) * size
            dx, dz = math.cos(r), math.sin(r)
            u, v = x + R * 0.32 * dx, z + R * 0.32 * dz
            leaves.extend(
                [
                    (u + w * dz, level, v - w * dx),
                    (u - w * dz, level, v + w * dx),
                    (u + dx * R, level + leaflen, v + dz * R),
                ]
            )
        m.verts(leaves, shade, (0.12, 0.92, 0.24), 3)


def shrub(m, at, radius=0.73, height=0.91, h=0.11, style="green"):
    m.edges.append(["shrub", *m.geometry(Point(at).buffer(radius * 0.74, quad_segs=4)), h + height])
    rng = m.random
    base = rgb(
        {
            "green": "435635",
            "warm": "5a602e",
            "dark": "304833",
            "hedge": "31493a",
            "rust": "83502c",
            "grey": "53604a",
        }[style]
    )
    # Uneven clumps, shaded undergrowth and leaf groups break up the silhouette.
    for i in range(6):
        p = math.tau * i / 5
        r = radius * rng.uniform(0.48, 0.71) if i else 0
        off = plus(at, (r * math.cos(p), r * math.sin(p)))
        crown = h + height * (rng.uniform(0.66, 0.96) if i else 1.0)
        root = h + 0.055
        mid = h + (crown - h) * 0.57
        rv = radius * (0.63 if i else 0.72)
        m.pipe(pos(at, h), pos(off, mid), 0.022, "52452c", 136, 4)
        ring = []
        for j in range(7):
            a = p + j * math.tau / 7
            dep = rv * rng.uniform(0.68, 1.18)
            ring.append(
                (off[0] + dep * math.cos(a), mid + rng.uniform(-0.12, 0.12) * height, off[1] + dep * math.sin(a))
            )
        for j in range(7):
            A, B = ring[j], ring[(j + 1) % 7]
            color = base * rng.uniform(0.81, 1.15)
            m.verts([A, B, pos(off, crown)], color, (0.05, 0.8, 0.32), 135)
            m.verts([B, A, pos(off, root)], color * 0.64, (0.17, 0.44, 0.54), 135)
        for j in range(10):
            ix = rng.randrange(7)
            rad = ring[ix]
            f = rng.uniform(0.2, 1)
            o = np.array(rad) * f + np.array(pos(off, crown)) * (1 - f)
            size = rng.uniform(0.058, 0.175) * radius
            color = base * rng.uniform(1.0, 1.78)
            leaves = []
            for ang in [0.0, 2.3, 4.5]:
                x, y, z = o
                ax = math.cos(ang + p) * size
                az = math.sin(ang + p) * size
                leaves.extend(
                    [
                        (x, y - 0.014, z),
                        (x + ax - az * 0.45, y + size * 0.61, z + az + ax * 0.45),
                        (x + ax * 1.5, y + size, z + az * 1.5),
                    ]
                )
            m.verts(leaves, color, (0, 0.78, 0.37), 3)


def border(m, g, top=0.375, grit="787568", plinth="555855", width=0.25, h=0.071):
    # Low precast retaining walls. The coping overhangs the fascia by 24 mm.
    rim = g - g.buffer(-width, join_style=2)
    m.solid(rim, plinth, top - 0.059, h - 0.03, 113, kind="wall", save=True)
    m.solid(rim.buffer(0.022, join_style=2), grit, top, top - 0.065, 113)
    m.barrier(rim, "retaining edge", top)
    m.wallshadow(g, 0.09, h + 0.004, "run")
    for p in pieces(g):
        for a, b in zip(p.exterior.coords, p.exterior.coords[1:]):
            L = math.dist(a, b)
            if L < 1.29:
                continue
            v = hat(minus(b, a))
            u = perp(v)
            for j in range(1, math.ceil(L / 1.6)):
                o = mix(a, b, j / math.ceil(L / 1.6))
                c = segment(plus(o, times(0.33, u)), plus(o, times(-0.33, u)), 0.018)
                m.solid(rim.buffer(0.024, join_style=2) & c, "323733", top + 0.003, top - 0.11, 113)


def garden(m, g, bushes, h=0.27, top=0.38, width=0.19, tufts=75):
    inside = g.buffer(-width + 0.006, join_style=2)
    m.solid(inside, "3b3c2d", h - 0.01, 0.025, 113)
    m.span(inside, "bedmoss", h)
    border(m, g, top=top, width=width)
    grass(m, inside, tufts, 1.23, h - 0.004)
    for x, z, r, t, style in bushes:
        shrub(m, (x, z), r, t, h - 0.018, style)


def clothlines(m, start, end, h=0.096):
    for p in [start, end]:
        m.span(Point(p).buffer(0.248, quad_segs=4), "cover", h + 0.005)
        m.spindle(p, 0.059, h, 2.29, "506264")
        m.spindle(p, 0.071, h, 0.39, "393a36")
        m.spindle(p, 0.06, 0.76, 0.916, "c2aa71")
        m.pipe(pos(plus(p, (0, -1.39)), 2.25), pos(plus(p, (0, 1.39)), 2.25), 0.041, "77817a")
        for z in [-0.75, 0.75]:
            m.pipe(pos(p, 1.58), pos(plus(p, (0, z)), 2.25), 0.024, "596f67")
        m.barrier(Point(p).buffer(0.077), "washing line", 2.29)
        m.edges.append(["post", *m.geometry(Point(p).buffer(0.105)), 2.25])
    for i in range(4):
        z = -1.25 + i * 0.813

        def node(t):
            x, v = mix(start, end, t)
            return (x, 2.262 - (0.143 + 0.018 * i) * math.sin(t * math.pi), v + z - 0.07 * math.sin(t * math.pi))

        for j in range(12):
            m.pipe(node(j / 12), node((j + 1) / 12), 0.0098, "494034", 3, 3)
        for j in range(3, 11, 3):
            x, y, v = node(j / 12)
            m.solid(shape(x, v, 0.022, 0.043, 0), "79502e", y + 0.049, y - 0.075, 136)
        if i not in (1, 3):
            continue
        for offset, width, length, tone in (
            [(0.09, 0.76, 1.02, "a9aaa0"), (0.205, 0.54, 0.67, "7f6c57"), (0.768, 0.92, 1.11, "a39379")]
            if i == 1
            else [(0.526, 1.26, 1.12, "8b9d9d"), (0.698, 0.43, 0.6, "823b34")]
        ):

            def drape(j, k):
                x, y, v = node(offset + width * j / 10 / math.dist(start, end))
                w = math.sin(j * 1.93 + k * 0.52) * 0.036 + math.cos(j * 0.94) * 0.034
                return (x, y - length * k / 4 + 0.015 * math.sin(j * 1.33), v + w + 0.035 * k)

            for j in range(10):
                for k in range(4):
                    A, B, C, D = drape(j, k), drape(j + 1, k), drape(j + 1, k + 1), drape(j, k + 1)
                    m.verts(
                        [A, C, B, A, D, C],
                        rgb(tone) * (0.924 + 0.117 * math.sin(j * 2.4)),
                        (math.sin(j) * 0.3, 0.21, 0.895),
                        3,
                    )


def dotted(m, start, end, spacing=2.4, length=1.43, w=0.098, h=0.08, paint="pale"):
    L = math.dist(start, end)
    for i in range(0, math.floor(L / spacing)):
        m.edge([mix(start, end, i * spacing / L), mix(start, end, (i * spacing + length) / L)], w, paint, h)
