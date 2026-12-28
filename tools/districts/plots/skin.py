"""Emit world space solids and ground inlays in metres."""

import math
import random

import numpy as np
import shapely as s
from land import clean, pieces, segment, shape
from shapely import LineString, Point

palette = {
    "scatter": (1, "555658"),
    "verge": (1, "686962"),
    "yards": (2, "71746f"),
    "pours": (2, "81877f"),
    "path": (3, "808782"),
    "band": (3, "737d7d"),
    "flag": (3, "8a928b"),
    "rose": (4, "9b5946"),
    "brindle": (4, "754838"),
    "honey": (4, "816551"),
    "soil": (5, "4f4236"),
    "sward": (5, "354636"),
    "gravel": (6, "685d49"),
    "ballast": (6, "4b4744"),
    "mac": (7, "353b40"),
    "blacktop": (7, "454644"),
    "yellow": (8, "e6b950"),
    "lemon": (8, "f5df67"),
    "cream": (8, "dfdcb9"),
    "verm": (8, "cf3f3a"),
    "white": (8, "d8e3d4"),
    "blue": (8, "2c8c9e"),
    "cyan": (8, "32a29e"),
    "red": (8, "ae3d39"),
    "steel": (9, "666362"),
    "rim": (10, "a4a293"),
    "stone": (10, "727574"),
    "black": (10, "333635"),
    "slotted": (11, "605d57"),
    "warning": (12, "efb54f"),
    "check": (12, "d7cb98"),
    "rut": (13, "323033"),
    "mud": (13, "443628"),
    "hatch": (14, "dbbd71"),
    "stud": (15, "de9d39"),
    "chips": (16, "795536"),
    "slate": (17, "687778"),
    "brick": (17, "804039"),
    "dash": (18, "e5e1bb"),
    "plate": (20, "645d55"),
    "kiosk": (17, "618987"),
    "fire": (8, "d35236"),
    "moss": (6, "525836"),
    "soot": (7, "454443"),
}


def rgb(color):
    if color in palette:
        color = palette[color][1]
    return np.array([v / 255 for v in bytes.fromhex(color)])


def filter_area(poly, small=0.02):
    return clean(poly, small)


def spine(t):
    return LineString(t.points)


def ribbon(points, width, cap=2):
    return LineString(points).buffer(width * 0.5, cap_style=cap, join_style=3, quad_segs=4)


def azimuth(a, b):
    return math.atan2(b[1] - a[1], b[0] - a[0])


def axes2(theta):
    return np.array([[math.cos(theta), -math.sin(theta)], [math.sin(theta), math.cos(theta)]])


def signed(g):
    return s.orient_polygons(g, exterior_cw=True)


def axisline(line):
    return azimuth(line.coords[0], line.coords[-1])


class Mesh:
    def __init__(self, q, env):
        self.q = q
        self.env = env
        self.pool = []
        self.faces = 0
        self.random = random.Random(ord(q.key))
        self.underlying = env.intersection(q.land) - q.foot - q.street - q.railbank
        self.inlays = []
        self.baking = False

    def setInlays(self):
        from streetwork import pavement

        self.baking = True
        pavement(self, palette)
        self.inlays = []

    def tri(self, g, h, kind, bearing=0, origin=(0, 0), colour=None, scale=1.0, terrain=False):
        if g is None or g.is_empty:
            return
        g = clean(s.make_valid(g), 0.0002) if not g.is_valid else g
        if g.area < (1e-8 if self.baking else 0.0001):
            return
        if not self.baking:
            self.inlays.append(
                (g, h, kind, bearing, origin, colour, scale, terrain, getattr(self, "onRoad", False))
            )
            return
        tris = s.constrained_delaunay_triangles(g)
        if tris.is_empty:
            return
        coords = s.get_coordinates(signed(tris))
        if len(coords) % 4:
            raise RuntimeError("Expected triangles")
        a = coords.reshape(-1, 4, 2)[:, :3, :].reshape(-1, 2)
        if not len(a):
            return
        data = np.empty((len(a), 13), dtype="f4")
        data[:, 0] = a[:, 0]
        data[:, 2] = a[:, 1]
        data[:, 1] = h
        data[:, 3:6] = rgb(colour or kind) * scale
        data[:, 6:9] = [0, 1, 0]
        data[:, 9] = 134 if terrain or kind in ("soil", "sward", "moss", "gravel", "ballast", "chips") else 116
        data[:, 10:12] = (a - origin) @ axes2(bearing)
        data[:, 12] = -500 - palette[kind][0]
        self.faces += len(a) // 3
        self.pool.append(data)

    def verts(self, f, colour, norm=(0, 1, 0), mat=3):
        # Opaque side faces, rubble, and individual old leaves get the stock ink material.
        a = np.asarray(f)
        if not len(a):
            return
        data = np.zeros((len(a), 13), dtype="f4")
        data[:, 0:3] = a
        data[:, 3:6] = rgb(colour) if isinstance(colour, str) else colour
        data[:, 6:9] = norm
        data[:, 9] = mat
        self.pool.append(data)
        self.faces += len(a) // 3

    def volume(self, poly, top, kind, base=0.002, colour=None, theta=0, origin=(0, 0)):
        self.tri(poly, top, kind, theta, origin, colour)
        for obj in pieces(signed(poly)):
            for ring in [obj.exterior, *obj.interiors]:
                for a, b in zip(ring.coords, ring.coords[1:]):
                    if math.dist(a, b) < 0.001:
                        continue
                    u, v = math.cos(azimuth(a, b)), math.sin(azimuth(a, b))
                    x0, y0 = a
                    x1, y1 = b
                    c = [x0, base, y0]
                    d = [x0, top, y0]
                    e = [x1, base, y1]
                    f = [x1, top, y1]
                    self.verts([c, e, d, e, f, d], rgb(colour or kind) * 0.61, (-v, 0, u))

    def line(self, a, b, width, kind, h=0.061, clip=None, colour=None):
        poly = segment(a, b, width)
        if clip is not None:
            poly = poly & clip
        self.tri(poly, h, kind, azimuth(a, b), a, colour)

    def linework(self, points, width, kind, h=0.061, clip=None):
        for a, b in zip(points, points[1:]):
            self.line(a, b, width, kind, h, clip)

    def drain(self, a, b, w=0.285, h=0.069, k="steel"):
        self.line(a, b, w + 0.18, "black", h - 0.008)
        self.line(a, b, w + 0.066, "rim", h - 0.005)
        self.line(a, b, w + 0.029, "black", h - 0.002)
        self.line(a, b, w, k, h)

    def cover(self, x, z, w=0.83, d=0.56, theta=0, h=0.072):
        for dh, add, kind in [
            (-0.009, 0.18, "black"),
            (-0.006, 0.093, "stone"),
            (-0.003, 0.043, "black"),
            (0, 0, "plate"),
        ]:
            self.tri(shape(x, z, w + add, d + add, theta), h + dh, kind, theta, (x, z))
        for u in (-1, 1):
            for v in (-1, 1):
                p = axes2(theta) @ np.array([u * w * 0.41, v * d * 0.39]) + np.array([x, z])
                self.tri(Point(p).buffer(0.036, quad_segs=2), h + 0.003, "black")

    def kerb(self, a, b, w=0.17, h=0.131, colour="rim"):
        self.volume(segment(a, b, w), h, colour, theta=azimuth(a, b), origin=a)

    def frame(self, g, w, h=0.09):
        for p in pieces(g):
            for a, b in zip(p.exterior.coords, p.exterior.coords[1:]):
                self.kerb(a, b, w, h)
