"""Boundary schedule. Every break has a gate, failed panels or a lost masonry bay.
Dimensions are metres. Heights are measured up from adjacent hardstanding.
These solids and their openings feed both the 3D pass and the drawn site plan."""

import math

import numpy as np
from blockart import Basis, R, pos
from land import flatcoords, segment
from shapely import Point, Polygon
from skin import azimuth, rgb, ribbon


def line(a, b):
    return Basis(a, azimuth(a, b)), math.dist(a, b)


def footprint_mark(m, k, pts, h, w, comment="", obstacle=True, zone="", rise=0.0):
    if not hasattr(m, "fences"):
        m.fences = []
    m.fences.append(dict(kind=k, xy=flatcoords(pts), h=round(h, 3), w=w, why=comment, zone=zone))
    if obstacle:
        g = ribbon(pts, w)
        m.barrier(g, k, h + rise)
        m.edges.append([k, *m.geometry(g), h])


def foundation(m, a, b, depth, h, finish="run"):
    g = segment(a, b, depth)
    m.span(g.buffer(0.089, join_style=2), finish, h + 0.004, theta=azimuth(a, b), datum=a)
    m.span(g, "stone", h + 0.008, theta=azimuth(a, b), datum=a)


def square(m, p, sz, h, b, c="4e5149", code=139):
    m.solid(R(p[0] - sz * 0.5, p[1] - sz * 0.5, p[0] + sz * 0.5, p[1] + sz * 0.5), c, h, b, code)


def post(m, ax, x, base, h, w=0.097, colour="3f534b", accent="b46135", cap=True):
    def stem(w, b, t, tone, code=139):
        m.housing(ax, x - w / 2, -w / 2, x + w / 2, w / 2, base + b, base + t, tone, code)

    stem(w + 0.11, -0.08, 0.08, "727067", 138)
    stem(w + 0.064, 0.08, 0.117, "4a483f")
    stem(w, 0.088, h + 0.035, colour)
    stem(w + 0.025, 0.138, min(h - 0.02, 0.327), "594735")
    if accent:
        stem(w + 0.002, h * 0.55, h * 0.55 + 0.118, accent)
        stem(w + 0.002, h * 0.55 + 0.134, h * 0.55 + 0.18, "b5ae88")
    if cap:
        stem(w + 0.021, h + 0.028, h + 0.068, "5e6357")


def cable(m, a, b, w, c, code=139):
    # Two narrow crossing strips. As on a full-size mesh panel, the wire doesn't
    # read as an opaque textured wall viewed edge-on.
    v = np.array(a, float)
    d = np.array(b, float)
    u = d - v
    if np.linalg.norm(u) < 0.0001:
        return
    ref = [1, 0, 0] if abs(u[1]) > math.hypot(u[0], u[2]) else [0, 1, 0]
    e = np.cross(u, ref)
    e = e / max(np.linalg.norm(e), 1e-8)
    f = np.cross(u, e)
    f = f / max(np.linalg.norm(f), 1e-8)
    for axis, norm in [(e, f), (f, e)]:
        v0, v1, v2, v3 = v - axis * w, d - axis * w, d + axis * w, v + axis * w
        m.verts([v0, v1, v2, v0, v2, v3, v2, v1, v0, v3, v2, v0], c, norm, code)


def wires(m, ax, x0, x1, bottom, top, colour="637168", r=0.0095, step=0.153, tie=True):
    L = x1 - x0
    n = max(1, round(L / step))
    ht = top - bottom
    for i in range(1, n):
        v = x0 + L * i / n
        cable(m, pos(ax(v, 0), bottom), pos(ax(v, 0), top), r, rgb(colour) * (0.95 + 0.064 * math.sin(i * 4.92)))
    if tie:
        j = max(1, round(ht / 0.202))
        for i in range(1, j):
            h = bottom + ht * i / j
            cable(m, pos(ax(x0, 0.007), h), pos(ax(x1, 0.007), h), r * 0.75, colour)


def frame(m, ax, a, b, base, h, colour="455854", braced=False, rail=False):
    # Jointed angle iron with welded metal infill.
    y0 = base + 0.146
    y1 = base + h - 0.067

    def bar(x, z, w, d, t, y, tone=colour):
        m.housing(ax, x, z, x + w, z + d, t, t + y, tone, 139)

    for x in [a, b - 0.049]:
        bar(x, -0.032, 0.049, 0.064, y0, y1 - y0 + 0.044)
    for y in [y0, y1]:
        bar(a, -0.036, b - a, 0.072, y, 0.053)
    for x in [a + 0.014, b - 0.18]:
        for y in [y0 + 0.015, y1 - 0.01]:
            bar(x, -0.044, 0.169, 0.088, y, 0.045, "303c38")
    if rail:
        wires(m, ax, a + 0.041, b - 0.041, y0 + 0.049, y1, colour, 0.017, 0.137, False)
    else:
        wires(m, ax, a + 0.041, b - 0.041, y0 + 0.049, y1, "69746a", 0.009, 0.137)
    if braced:
        m.pipe(
            pos(ax(a + 0.027, -0.041), y0 + 0.023), pos(ax(b - 0.027, -0.041), y1 + 0.014), 0.021, colour, 139, 5
        )


def fence(m, a, b, h=2.22, base=0.068, spacing=2.64, colour="44534b", rail=False, comment="", socket=True):
    ax, L = line(a, b)
    n = max(1, round(L / spacing))
    footprint_mark(m, "rail" if rail else "mesh", [a, b], h, 0.14, comment, rise=base)
    foundation(m, a, b, 0.213, base)
    if socket:
        m.housing(ax, 0, -0.085, L, 0.085, base - 0.056, base + 0.119, "727164", 138)
    for i in range(n + 1):
        x = L * i / n
        m.barrier(ax.rect(x - 0.044, -0.045, x + 0.044, 0.045), "wire post", base + h)
        post(m, ax, x, base, h, 0.105 if i in (0, n) else 0.078, colour, "")
        if i < n:
            frame(m, ax, x + 0.058, x + L / n - 0.058, base, h, colour, (i == 0 or i == n - 1) and not rail, rail)


def strike(m, p, h, kind):
    m.barrier(Point(p).buffer(0.118), kind + " pier", h + 0.09)
    m.edges.append(["pier", *m.geometry(Point(p).buffer(0.11)), h])


def gate(m, a, b, h=1.02, swing=1, base=0.075, comment="", colour="42534f", mode="swing", slide=1):
    ax, L = line(a, b)
    assert L > 0.89
    isLow = h < 1.48
    for x in [0, L]:
        post(m, ax, x, base, h + 0.062, 0.13 if isLow else 0.17, colour, "b54c29" if isLow else "ce8f33")
        strike(m, ax(x, 0), base + h, "gate")
        for s0 in [-1, 1]:
            for i in range(2):
                m.spindle(
                    ax(x - 0.044 + i * 0.088, s0 * 0.105), 0.012, base + 0.068, base + 0.104, "343b38", 139, 6
                )
    footprint_mark(m, "slide" if mode == "slide" else "gate", [a, b], h, L - 0.23, comment, False)
    # A real leaf is drawn in its open position, including its stop and hinge pockets.
    if mode == "slide":
        off = slide * 0.213
        span = 1.02 * L
        tail = L + 0.132 if slide > 0 else -span - 0.132
        leaf = ax.shift(tail, off)
        pathStart = 0 if slide > 0 else tail - 0.25
        pathEnd = tail + span + 0.23 if slide > 0 else L
        m.housing(ax, pathStart, off - 0.096, pathEnd, off + 0.096, base - 0.054, base + 0.034, "545953", 139)
        m.housing(ax, pathStart, off - 0.019, pathEnd, off + 0.019, base + 0.034, base + 0.056, "88816d", 139)
        count = max(1, round(span / 1.95))
        for i in range(count):
            frame(m, leaf, i * span / count, (i + 1) * span / count, base, h, colour, True)
        for x in [0.36, span - 0.36]:
            m.housing(leaf, x - 0.145, -0.057, x + 0.145, 0.057, base + 0.043, base + 0.159, "343d3b", 139)
        m.housing(
            ax,
            tail + span - 0.13,
            off - 0.082,
            tail + span + 0.01,
            off + 0.082,
            base + 0.05,
            base + 0.59,
            "9d5a27",
            139,
        )
        footprint_mark(
            m, "leaf", [leaf(0, 0), leaf(span, 0)], h, 0.117, "Gate parked on the inside track", rise=base
        )
    else:
        start = ax(0.061, swing * 0.073)
        leaf = Basis(start, ax.angle + swing * math.radians(93))
        span = L - 0.163
        frame(m, leaf, 0.019, span, base, h, colour, not isLow, isLow)
        for y in [0.237, h - 0.275]:
            m.spindle(start, 0.055, base + y, base + y + 0.171, "705236", 139)
            m.housing(leaf, -0.053, -0.065, 0.195, 0.064, base + y + 0.061, base + y + 0.122, "563d30", 139)
        m.housing(
            leaf,
            span - 0.126,
            -0.054,
            span + 0.012,
            0.056,
            base + h * 0.61 - 0.153,
            base + h * 0.61 + 0.155,
            "835233",
            139,
        )
        m.pipe(
            pos(leaf(span - 0.087, -0.083), base + h * 0.58),
            pos(leaf(span - 0.087, -0.083), base + h * 0.72),
            0.019,
            "cfb580",
            139,
        )
        m.housing(
            ax, L - 0.096, -0.078, L + 0.001, 0.072, base + h * 0.6 - 0.06, base + h * 0.6 + 0.13, "594733", 139
        )
        m.spindle(leaf(span - 0.123, 0.083), 0.05, base, base + 0.22, "8e784d", 139)
        footprint_mark(m, "leaf", [leaf(0.019, 0), leaf(span, 0)], h, 0.106, "Open leaf", rise=base)
        # Arc scratched by the low corner. Do not give it the weight of a painted line.
        pts = [
            ax(0.06 + (span - 0.077) * math.cos(i * 0.071), swing * (0.07 + (span - 0.077) * math.sin(i * 0.071)))
            for i in range(1, 24)
        ]
        m.span(ribbon(pts, 0.02), "run", base + 0.007)


def masonry(
    m, a, b, h=1.19, base=0.069, brick=True, tint="805344", spacing=3.4, ends=True, comment="", mode="brick"
):
    ax, L = line(a, b)
    w = 0.29 if brick else 0.255
    footprint_mark(m, mode if brick else "concrete", [a, b], h, w + 0.06, comment, rise=base)
    foundation(m, a, b, w + 0.19, base)
    n = max(1, round(L / spacing))

    def brickrow(t0, t1, bt, hi, w0, c, shader=143):
        m.housing(ax, t0, -w0 * 0.5, t1, w0 * 0.5, base + bt, base + hi, c, shader)

    brickrow(0, L, -0.082, h - 0.104, w, tint, 143 if brick else 138)
    brickrow(0, L, -0.025, 0.235, w + 0.023, "60554c" if brick else "57584e", 138)
    brickrow(0, L, h - 0.114, h - 0.077, w + 0.015, "393833", 138)
    for i in range(n):
        t0 = i * L / n
        t1 = t0 + L / n
        for j in range(3):
            lo = t0 + j * (t1 - t0) / 3
            brickrow(
                lo + 0.005,
                lo + (t1 - t0) / 3 - 0.005,
                h - 0.081,
                h,
                w + 0.065,
                rgb("9b9183") * m.random.uniform(0.93, 1.06),
                138,
            )
        if not brick:
            for t in [t0 + min(0.25, L / (n * 4)), t1 - min(0.25, L / (n * 4))]:
                for y in [0.325, h - 0.223]:
                    brickrow(t - 0.014, t + 0.014, y - 0.012, y + 0.012, w + 0.012, "423f39", 138)
            for y in np.arange(0.63, h - 0.21, 0.44):
                brickrow(t0, t1, y, y + 0.009, w + 0.005, "45483e", 138)
            brickrow(t0, t0 + 0.025, 0.17, h - 0.104, w + 0.007, "464641", 138)
    if brick:
        rows = round((h - 0.345) / 0.089)
        for j in range(rows):
            y = 0.24 + j * (h - 0.351) / rows
            brickrow(0, L, y, y + 0.009, w + 0.004, "574742", 138)
        if h > 1.1:
            brickrow(0, L, h - 0.255, h - 0.167, w + 0.006, "603a2c", 143)
    for i in range(n + 1):
        if not ends and i in (0, n):
            continue
        x = i * L / n
        u = 0.192 if brick else 0.164
        brickrow(x - u, x + u, 0.0, h + 0.033, w + 0.115, rgb(tint) * 0.87, 143 if brick else 138)
        brickrow(x - u - 0.025, x + u + 0.025, h + 0.03, h + 0.103, w + 0.169, "868173", 138)
        brickrow(x - u - 0.025, x + u + 0.025, 0.001, 0.19, w + 0.166, "5c5350", 138)
        strike(m, ax(x, 0), base + h, "wall")


def splinter(m, ax, x, z, w, d, bt, h, colour, shear=0, tilt=0, depth=0, fracture=0.17):
    # A chipped block with a pitched top. The mesh is shared by the rubble and the two torn returns.
    n = m.random
    noise = lambda d: n.uniform(-1, 1) * d * fracture
    lower = []
    upper = []
    for u, v in [(-0.5, -0.5), (-0.5, 0.5), (0.5, 0.5), (0.5, -0.5)]:
        xx = x + u * w
        zz = z + v * d
        lower.append(pos(ax(xx + noise(w) * 0.4, zz + noise(d) * 0.4), bt + tilt * u + depth * v))
        upper.append(pos(ax(xx + shear + noise(w), zz + noise(d)), bt + h + tilt * u + depth * v + noise(h)))
    col = rgb(colour) if isinstance(colour, str) else colour

    def face(a, b, c, d, fac):
        normal = np.cross(np.subtract(b, a), np.subtract(c, a))
        normal /= max(0.00001, np.linalg.norm(normal))
        m.verts([a, b, c, a, c, d], col * fac, normal, 138)

    face(*upper, 1.11)
    for i in range(4):
        face(lower[i - 1], lower[i], upper[i], upper[i - 1], 0.78 + 0.11 * (i % 2))


def breach(m, a, b, h=2.12, base=0.072, comment="", impact=-1, grey=False):
    # The void is larger than a gate. A stepped core extends on each side of a
    # kept-clear foot track through a spill of fractured stretcher faces.
    ax, L = line(a, b)
    rng = m.random
    assert L >= 6.35
    tone = [
        "99614a",
        "925944",
        "774635",
        "67443e",
        "8c5b44",
        "674637",
        "7f4936",
        "ab7956",
        "855640",
        "554f43",
        "988674",
    ]
    if grey:
        tone = ["716f63", "8e897e", "797566", "595545", "a8a18c", "a59c91", "65615c"]
    middle = 0.54 * L
    footprint_mark(m, "break", [a, b], h, L, comment, False)
    dirt = segment(a, b, 0.415)
    m.span(dirt, "run", base + 0.014, theta=ax.angle)
    m.span(segment(a, b, 0.26), "rock", base + 0.019, theta=ax.angle)
    # The cracked footing is worn down across the middle. The sides are ragged,
    # in different places on each face, with uneven ledges and fallen headers.
    for side, extent in [(0, 0.34), (1, 0.258)]:
        n = round((h - 0.075) / (0.178 if grey else 0.094))
        course = (h - 0.08) / n
        direction = 1 if not side else -1
        origin = L if side else 0
        reach = extent * L
        colour = rgb("71645c" if grey else "6b453a")
        for j in range(n):
            f = j / (n - 1)
            offset = reach * (1 - f ** (0.72 if not side else 1.52))
            end = round((offset + 0.142 * (j % 2) + rng.uniform(-0.139, 0.176)) / 0.24) * 0.24 - 0.121 * (j % 2)
            end = max(0.05, min(reach, end))
            stop = origin + direction * end
            edge = 0.24 if j % 2 else 0.306
            mid = origin + direction * max(0.036, end - edge)
            y = j * course + base
            m.housing(
                ax,
                min(origin, mid) - 0.006,
                -0.146,
                max(origin, mid) + 0.006,
                0.146,
                y,
                y + course - 0.008,
                colour * rng.uniform(0.77, 1.26),
                143,
            )
            xmid = (mid + stop) * 0.5
            splinter(
                m,
                ax,
                xmid,
                0.006,
                abs(mid - stop) + 0.036,
                0.28,
                y,
                course - 0.003,
                rng.choice(tone),
                rng.uniform(-0.042, 0.042),
                rng.uniform(-0.035, 0.035),
                rng.uniform(-0.015, 0.012),
            )
            if j % 4 == 2 and j > 3:
                m.housing(
                    ax, xmid - 0.07, -0.151, xmid + 0.067, 0.151, y + 0.005, y + course - 0.009, "a28a74", 138
                )
            if j in (0, round(0.27 * n), round(0.65 * n)):
                x1 = origin + direction * end
                footprint_mark(
                    m, "scar", [ax(origin, 0), ax(x1, 0)], h * (1 - j / n), 0.33, "Toothed return", False
                )
                m.barrier(segment(ax(origin, 0), ax(x1, 0), 0.323), "scar", y + course)
        # An uneven apron of blocks. Keep two metres of usable ground, even at the toe.
        toe = min(reach + 0.59, (L - middle if side else middle) - 1.16)
        for index in range(round(24 * toe)):
            fraction = rng.random()
            dx = fraction * toe
            flare = 1.04 * (1.16 - 0.74 * fraction) + 0.34
            z = (0.13 + rng.random() * flare) * (1 if rng.random() < 0.81 else -0.128) * impact
            x = origin + direction * dx
            size = (
                rng.uniform(0.24, 0.56) * (1.22 - fraction * 0.31) if index % 9 == 0 else rng.uniform(0.062, 0.313)
            )
            ht = rng.uniform(0.23, 0.68) * size
            foot = base + rng.uniform(-0.045, 0.026) + (0.55 - fraction * 0.28) * max(0, 0.88 - abs(z)) ** 1.26
            loc = ax.shift(x, z, rng.uniform(-1.52, 1.52))
            splinter(
                m,
                loc,
                0,
                0,
                size,
                rng.uniform(0.33, 0.81) * size,
                foot,
                ht,
                rng.choice(tone),
                rng.uniform(-0.021, 0.023),
                size * rng.uniform(-0.63, 0.63),
                size * rng.uniform(-0.32, 0.38),
            )
            if index % 3 == 0:
                g = loc.rect(-size * 0.61, -size * 0.4, size * 0.61, size * 0.4)
                m.span(g, "rock", base + 0.027, theta=loc.angle)
                m.edges.append(["debris", *m.geometry(g), round(foot + ht, 2)])
        # Ground the heap below the larger bricks, with small broken mortar at the margins.
        for i in range(round(toe * 7)):
            d = (i + 0.5) / (toe * 7)
            x = origin + direction * toe * d
            loc = ax.shift(x, 0.183 * impact, rng.uniform(-0.09, 0.09))
            splinter(
                m,
                loc,
                0,
                0,
                0.29,
                1.24 - 0.61 * d,
                base - 0.11,
                0.385 - 0.197 * d,
                "665347" if not grey else "57554b",
                -0.022,
                0.056,
                0.095 * impact,
                0.34,
            )
        # Mark the heap as cover to the path checker, down to the toe.
        m.barrier(
            ax.rect(
                min(origin, origin + direction * toe),
                -0.47 * impact,
                max(origin, origin + direction * toe),
                1.48 * impact,
            ),
            "brick fall",
            base + 0.31,
        )
        for j in range(3):
            x = origin + direction * (0.18 + rng.uniform(0, 1.12))
            z = impact * (0.88 + 0.43 * j)
            loc = ax.shift(x, z, rng.uniform(-0.64, 0.73))
            splinter(
                m,
                loc,
                0,
                0,
                0.69 if j == 1 else 0.43,
                0.29,
                base - 0.037,
                0.149,
                "9a8d7f",
                0.055,
                0.106,
                -0.023,
                0.23,
            )
    for i in range(44):
        x = rng.uniform(0.06, L - 0.06)
        z = rng.uniform(-1.52, 1.81) * impact
        length = rng.uniform(0.018, 0.116)
        loc = ax.shift(x, z, rng.uniform(-2.6, 2.6))
        splinter(m, loc, 0, 0, length, length * 0.72, base + 0.011, length * 0.48, rng.choice(tone))
    return ax(middle, 0)


def ripped_panel(m, a, b, h=2.19, base=0.074, push=1, comment=""):
    """Torn welded wire. The centre run has been folded back by a vehicle.
    No polygons cross the usable gap. The bases identify former post positions."""
    ax, L = line(a, b)
    rng = m.random
    assert L > 6.1
    footprint_mark(m, "torn", [a, b], h, L, comment, False)
    m.span(segment(a, b, 0.241), "dirty", base + 0.007, theta=ax.angle)
    m.span(segment(a, b, 0.114), "run", base + 0.011, theta=ax.angle)
    for side in [0, 1]:
        d = -1 if side else 1
        x0 = L if side else 0
        reach = 2.16 if side else 2.61
        fall = 1.15 if side else 1.74
        pitch = 0.17 if side else 1.04

        # Fused ends have pulled away from the posts. The free edge sags
        # and twists away from the walking surface, all wires sharing one tear.
        def tip(t, y):
            w = math.sin(t * math.pi * 0.83) * 0.12
            kink = min(1, max(0, (t - 0.39) * 7)) - 0.36 * min(1, max(0, (t - 0.53) * 14))
            u = x0 + d * reach * (t - 0.16 * t * t + 0.10 * t * y + 0.049 * kink * (0.8 - y))
            z = push * (
                fall * (t * t * (0.64 + 0.39 * y))
                + 0.63 * t * y * pitch
                + 0.12 * math.sin(t * math.tau)
                + 0.17 * kink
            )
            v = (
                base
                + 0.113
                + (h - 0.18) * y * (1 - 0.8 * pitch * t * t)
                - 0.20 * t * (1 - y)
                + 0.13 * math.sin(4 * t) * y
                - 0.42 * kink * (0.22 + 0.78 * y)
                + 0.041 * math.sin(17 * t) * y
            )
            return pos(ax(u, z), max(v, base + 0.018) + w * 0.06)

        for j in range(18):
            t = j / 18
            for k in range(10):
                cable(m, tip(t, k / 10), tip(t, (k + 1) / 10), 0.0087, "654d39" if j % 4 == 0 else "617161")
            if j < (13 if side else 16):
                cable(m, tip(t, 1), tip((j + 1) / 18, 1), 0.0275, "4a544a")
            cable(m, tip(t, 0), tip((j + 1) / 18, 0), 0.021, "3d4c44")
        for j in range(1, 12):
            y = j / 12
            offset = rng.uniform(-0.09, 0.085)
            for k in range(12):
                cable(m, tip(k / 12, y), tip((k + 1) / 12, y), 0.007, "68766a")
            p = tip(1, y)
            q = tip(1 + rng.uniform(0.02, 0.096), y + offset)
            cable(m, p, q, 0.0091, "7d664f")
        # Bent post and a twisted top rail. Original frame ground return is still visible.
        origin = ax(x0 + d * reach, push * 0.08)
        postEnd = ax(x0 + d * reach * 0.9, push * (fall + 0.33))
        m.pipe(
            pos(origin, base + 0.117), pos(postEnd, base + (0.56 if side == 0 else 1.56)), 0.052, "54554c", 139, 6
        )
        m.pipe(tip(0.91, 0.998), tip(1.02, 0.86), 0.022, "805136", 139)
        for pt in [origin, ax(x0 + d * reach * 0.63, push * 0.16)]:
            socket = Point(pt).buffer(0.147, quad_segs=4)
            m.solid(socket, "767263", base + 0.065, base - 0.012, 138)
            m.solid(Point(pt).buffer(0.055, quad_segs=2), "363e3c", base + 0.082, base + 0.064, 139)
        outline = Polygon(
            [
                ax(x0, 0),
                ax(x0 + d * reach, push * 0.026),
                ax(x0 + d * reach, push * (fall + 0.4)),
                ax(x0 + d * reach * 0.52, push * 0.84),
            ]
        )
        m.edges.append(["wreck", *m.geometry(outline), h])
        m.barrier(outline.buffer(0.083), "folded mesh", base + h - 0.43)
        for i in range(24):
            x = x0 + d * rng.uniform(0.2, reach + 0.18)
            z = push * rng.uniform(-0.38, 1.4)
            bit = ax.shift(x, z, rng.uniform(-2, 2))
            splinter(
                m,
                bit,
                0,
                0,
                rng.uniform(0.06, 0.23),
                0.104,
                base + 0.009,
                0.056,
                rng.choice(["857964", "6f6d5a", "63625b"]),
            )
    for u in [0.5 * L - 0.46, 0.5 * L + 0.46]:
        m.span(ax.rect(u - 0.101, -2.51, u + 0.097, 2.11), "rut", base + 0.016, theta=ax.angle + 0.5 * math.pi)
    return ax(L * 0.53, 0)
