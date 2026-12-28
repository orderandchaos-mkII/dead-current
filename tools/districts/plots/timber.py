"""Blackpine Works. Reopen the shutter at the grading end of the green chain."""

import math

import numpy as np
from blockart import Basis, P, Place, R, bollard, channel, grass, pos, railing
from boundaries import fence, footprint_mark, gate, line, square
from land import pieces
from market import bevel
from shapely import Point
from skin import ribbon
from vehicles import fillets, reserve


def timber_loads(m):
    # Two surveyed jersey barriers, parallel to the road, with a stagger
    # at the grading office. Keep their original solids and put a short
    # inward-swinging gate between the end stops.
    for x, z in [(-185.50, -214.455), (-180.18, -214.445)]:
        block = Basis((x, z), math.radians(-6.26))
        footprint_mark(
            m,
            "concrete",
            [block(-2.095, 0), block(2.095, 0)],
            1.22,
            0.347,
            "Existing concrete barrier along the grading frontage.",
            False,
        )
    gate(
        m,
        (-183.44, -214.46),
        (-182.25, -214.43),
        1.285,
        -1,
        0.091,
        "Pedestrian wicket opposite the timber grading counter.",
        "a57532",
    )
    landing = P(
        (-183.84, -217.55),
        (-181.82, -217.75),
        (-181.97, -215.11),
        (-182.24, -214.24),
        (-181.94, -213.64),
        (-181.62, -212.42),
        (-184.05, -212.42),
        (-183.5, -214.15),
        (-183.84, -215.52),
    )
    bevel(m, landing, 0.089, "cool", "charcoal", 0.119, math.pi / 2, (-182.84, -214.45))
    channel(m, (-183.39, -213.89), (-182.26, -213.89), 0.137, 0.101)
    m.span(R(-183.41, -213.72, -182.28, -213.41), "warning", 0.098)
    m.declare(landing, "path", "Grading office wicket")
    m.route(
        [(-182.84, -212.62), (-182.84, -214.42), (-182.85, -216.95), (-183.17, -218.78)],
        0.96,
        "resident",
        "Timber grading counter",
    )


def entrance():
    return fillets([(-183.47, -202.835), (-162.47, -205.14), (-162.47, -241.44)], [8.08], 0.084)


def chip(m, p, d, k, scale):
    # Drift towards the stacks, with clean wheel tracks through the thin spill.
    r = m.random
    for _ in range(k):
        u = r.random() ** 1.68
        ang = r.uniform(-0.62, 0.56)
        a = p(r.uniform(-d, d), 0.07 + u * 1.26)
        q = Basis(a, p.angle + ang + r.uniform(-0.6, 0.8))
        s0 = r.uniform(0.062, 0.218) * scale
        th = r.uniform(0.009, 0.046) * scale
        bt = 0.087 + r.uniform(0.002, 0.017)
        tone = r.choice(["91704d", "a47b55", "715437", "765935", "b0986f", "603f29"])
        m.verts(
            [
                pos(q(-s0 * 0.5, -th), bt),
                pos(q(0, 0.37 * th), bt + 0.005),
                pos(q(s0 * 0.51, th * 0.02), bt + 0.001),
                pos(q(-s0 * 0.5, -th), bt),
                pos(q(0.34 * s0, -th * 0.36), bt + 0.007),
                pos(q(s0 * 0.51, 0), bt),
            ],
            tone,
            (0, 1, 0),
            136,
        )


def apron(m):
    g = R(-159.39, -237.73, -137.77, -214.88)
    m.span(g, "loam", 0.047)
    storage1 = R(-158.37, -237.38, -153.36, -227.91)
    storage2 = R(-158.34, -226.63, -155.14, -217.14)
    storage3 = R(-153.93, -226.0, -137.86, -216.32)
    for a in [storage1, storage2, storage3]:
        bevel(m, a, 0.069, "chips", "sleep", 0.19, 0.5 * math.pi)
        m.declare(a, "timber", "Dunnage and stacked stock")
    m.span(R(-154.72, -237.26, -152.08, -236.78), "sill", 0.079)
    m.span(R(-158.65, -227.98, -137.79, -226.59), "rock", 0.073)
    for x0 in [-157.72, -155.57]:
        for z0 in [-232.77, -221.91]:
            if x0 > -156 and z0 > -226:
                continue
            for s0 in [-3.47, 0, 3.47]:
                m.solid(R(x0 - 0.03, z0 + s0 - 0.11, x0 + 2.17, z0 + s0 + 0.11), "715237", 0.114, 0.049, 136)
    # Grass grows where cross traffic cannot reach the log banks.
    margin = R(-152.19, -237.36, -137.81, -235.66)
    m.span(margin, "ballast", 0.065)
    grass(m, margin, 143, 0.67, 0.069)
    for x, z, angle, L in [
        (-157.5, -232.74, 1.57, 4.13),
        (-157.57, -222.61, 1.57, 4.43),
        (-142.05, -216.71, 0.07, 3.36),
        (-149.16, -222.29, 0, 3.16),
        (-151.34, -229.34, 3.09, 3.35),
    ]:
        chip(m, Basis((x, z), angle), L, 133, 1.08)
    # Log stanchions retain the round stock and leave the wet ends visible.
    for x, z in [(-141.83, -218.97), (-149.85, -216.38)]:
        base = Basis((x, z), 0 if x > -145 else math.atan2(-9, 82))
        for t in [-1, 1]:
            for off in [-2, 2]:
                p = base(off, t * 2.191)
                square(m, p, 0.155, 1.09, 0.033, "8d4b2e", 139)
                square(m, p, 0.178, 1.24, 1.056, "bf975d", 139)
                square(m, p, 0.094, 1.287, 1.218, "55514b", 139)
                m.barrier(Point(p).buffer(0.124), "stay", 1.21)
                m.edges.append(["post", *m.geometry(Point(p).buffer(0.101)), 1.21])


def vehicular(m):
    curve = entrance()
    corridor = reserve(m, curve, "Green chain delivery", 2.45, 4.86, 1.24)
    # The loading lane aligns to a five metre shutter. Keep the gate well back
    # from the road so the steering is nearly straight as the vehicle enters.
    head = R(-164.898, -240.38, -159.77, -214.07)
    mouth = P(
        (-165.05, -217.21),
        (-159.81, -217.21),
        (-158.57, -212.18),
        (-157.57, -211.08),
        (-165.47, -209.17),
        (-165.53, -212.77),
    )
    entry = head | mouth | (corridor.buffer(0.31) - m.q.street)
    bevel(m, entry, 0.079, "yards", "charcoal", 0.19, math.pi / 2, (-162.42, -240))
    m.declare(entry, "service", "Mill feed lane")
    for x in [-164.59, -160.21]:
        m.edge([(x, -239.66), (x, -214.37)], 0.115, "yellow", 0.084)
    # Compressed sawdust caught in the tyre impressions. Vary the earlier route
    # a little where wheels approach the gate, then align it between the posts.
    grad = np.gradient(curve, axis=0)
    grad /= np.linalg.norm(grad, axis=1)[:, None]
    for sign in [-1, 1]:
        for j in range(2):
            nd = curve + np.c_[-grad[:, 1], grad[:, 0]] * (sign * 0.92 + 0.074 * j)
            m.span(ribbon(nd, 0.19 if j == 0 else 0.146) & entry, "rut", 0.085 + j * 0.0025, theta=1.57)
    for x in [-164.42, -160.49]:
        for z in [-238.53, -232.88, -226.98, -219.92]:
            m.edge([(x, z), (x + 0.174, z)], 0.093, "pale", 0.089)
    # Drained threshold, two impact guards and a faded stop bar.
    channel(m, (-164.86, -239.65), (-159.97, -239.65), 0.183, 0.096)
    for x in [-165.087, -159.726]:
        bollard(m, (x, -239.01), 1.09, 0.079, "c69937")
        bollard(m, (x, -236.04), 0.92, 0.078, "c69937")
    m.span(R(-164.45, -216.62, -160.44, -216.37), "faded", 0.089)
    m.span(R(-159.77, -236.11, -158.12, -216.89), "gritway", 0.075)
    for u in [-235.82, -230.41, -222.77, -218.41]:
        m.span(R(-159.67, u, -158.47, u + 0.53), "warning", 0.083)
    channel(m, (-159.36, -235.55), (-159.36, -217.1), 0.143, 0.096)


def crew(m):
    # Pin the two adjacent entries to surviving roadblocks. A pedestrian leaf
    # parks against the end, inside the property. No running lane through the office.
    z = -214.44
    fence(m, (-187.68, -218.47), (-187.68, z), 1.19, 0.064, 2.0, rail=True)
    fence(m, (-178.04, z), (-167.49, z), 2.23, 0.064, 2.24)
    gate(m, (-167.49, z), (-165.32, z), 2.17, -1, 0.08, "Worker entrance on the grading side", "735040")
    gate(
        m,
        (-165.32, z),
        (-159.59, z),
        2.24,
        1,
        0.077,
        "Retract the full-width truck leaf along the stock fence.",
        "475955",
        "slide",
        1,
    )
    fence(m, (-159.59, z), (-153.465, z), 2.23, 0.065, 2.08)
    fence(m, (-153.465, z), (-153.38, -212.09), 2.23, 0.068, 2.15)
    # Maintain clear lateral passage at the grading door. A low guide rail
    # separates boots from tyres, then ends against a pair of impact bollards.
    railing(m, (-165.18, -215.07), (-165.18, -235.31), 0.973, 2.23, "a58d54", "653934", 0.084, True)
    m.span(R(-167.82, -236.96, -165.18, -210.64), "gritway", 0.073)
    m.span(R(-167.47, -220.42, -165.19, -210.66), "cool", 0.084, theta=1.57)
    m.span(R(-167.94, -236.21, -165.29, -219.89), "grey", 0.079, theta=1.57)
    grade = m.q.lookup["A04"]
    v = Basis((grade.pt.x, grade.pt.y), math.radians(-6))
    brim = v.rect(-11.28, 7.35, 11.68, 10.49)
    bevel(m, brim, 0.092, "grey", "run", 0.166, v.angle, v.at)
    m.declare(brim, "path", "Grading porch")
    m.span(R(-173.83, -217.4, -165.37, -214.82), "cool", 0.089)
    m.span(R(-169.11, -237.32, -165.32, -234.97), "basalt", 0.084)
    for dr in grade.doors:
        ax = Basis((dr.x, dr.z), math.atan2(dr.nz, dr.nx) - math.pi / 2)
        m.span(ax.rect(-1.42, -0.31, 1.42, 0.87), "setts", 0.102, theta=ax.angle)
        channel(m, ax(-1.25, 1.11), ax(1.25, 1.11), 0.13, 0.107)
    m.span(R(-193.22, -238.87, -165.41, -235.11), "gritway", 0.057)
    # An independent route to the dispatch scales stays behind the movement line.
    m.span(R(-164.84, -239.28, -126.43, -236.74), "grey", 0.068, theta=0)
    m.span(R(-164.47, -238.49, -160.51, -236.86), "hatch", 0.103, theta=0, datum=(-164.4, -238.4))
    for k in [-238.47, -236.89]:
        m.edge([(-164.47, k), (-160.51, k)], 0.11, "lemon", 0.11)
    m.span(R(-132.92, -239.16, -127.8, -231.46), "basalt", 0.067)
    m.span(R(-136.29, -234.47, -119.15, -231.4), "yards", 0.075)
    m.declare(R(-164.39, -238.42, -160.58, -236.94), "crossing", "Controlled staff crossing")
    m.span(R(-189.04, -213.81, -165.58, -211.19), "gritway", 0.078)
    m.route(
        [
            (-188.6, -212.58),
            (-167.18, -212.58),
            (-166.36, -213.4),
            (-166.36, -216.77),
            (-167.14, -217.55),
            (-177.24, -218.15),
            (-177.22, -219.39),
        ],
        1.76,
        "resident",
        "Wicket to grading",
    )
    m.route(
        [
            (-166.23, -215.68),
            (-166.01, -220.94),
            (-166.26, -234.81),
            (-166.59, -237.65),
            (-178.91, -237.54),
            (-178.91, -234.52),
        ],
        1.63,
        "resident",
        "Grading return",
    )
    m.route(
        [(-166.57, -237.63), (-129.5, -237.63), (-129.5, -232.99), (-129.5, -231.75)],
        1.51,
        "cross",
        "Scales via marked crossing",
    )


def mill(q):
    block = next(p for p in pieces(q.land - q.street) if p.contains(q.lookup["A04"].pt))
    m = Place(q, block.intersection(R(-242, -248, -114, -201)), "Green chain")
    m.span(m.domain, "flint", 0.032)
    m.span((block - block.buffer(-2.15, join_style=2)) & m.domain, "gritway", 0.053)
    m.span((m.q.foot.buffer(0.58, join_style=2) - m.q.foot) & m.domain, "rock", 0.043)
    timber_loads(m)
    apron(m)
    vehicular(m)
    crew(m)
    stockside(m)
    m.pin(
        -162.48,
        -214.41,
        "Truck gate",
        "Set the sliding gate back from the road. The delivery vehicle finishes its turn before reaching the stock rows.",
    )
    m.pin(
        -166.35,
        -214.44,
        "Staff gate",
        "Use a separate wicket beside the sliding leaf. The low rail keeps the grading walk clear of wheels.",
    )
    m.pin(
        -155.51,
        -231.83,
        "Timber racks",
        "Recover a blocked shutter by turning the stacked timber and keeping it off the traffic strip.",
    )
    m.pin(
        -162.43,
        -237.67,
        "Shutter line",
        "One marked staff crossing links grading to dispatch. Check both directions here.",
    )
    m.pin(
        -141.66,
        -218.73,
        "Log bank",
        "Round stock lies between stanchions on bearers, away from the office entrances.",
    )
    return m


def grade_mill(m):
    # Hold paint, old wear and the walk to the same construction datum. A lifted
    # corner at the mill slab otherwise buries the crossing in the loading lane.
    from measure import level

    verts = np.vstack(m.pool)
    p = verts[:, [0, 2]].astype(float)
    lev = level("P", p)
    weight = np.clip(np.minimum(p[:, 0] + 194, -116 - p[:, 0]) / 3.0, 0.0, 1.0)
    verts[:, 1] += (0.061 - lev) * weight
    m.pool = [verts]


def stockside(m):
    # Two surviving roadside barricades bookend a reinforced panel run.
    # Sawn stop boards run inside the mesh, above the damp base of the fence.
    a = (-153.38, -212.09)
    b = (-144.18, -213.09)
    fence(m, a, b, 2.16, 0.072, 2.35, "485947", False, "Return the stock fence onto the two surviving barriers.")
    ax, L = line(a, b)
    for bay in range(4):
        left = bay * L / 4 + 0.071
        for j in range(4 if bay != 2 else 3):
            y = 0.244 + 0.189 * j
            paint = ["7a5f46", "735542", "886b49", "684d37", "867054"]
            m.housing(ax, left, -0.095, left + L / 4 - 0.138, -0.042, y, y + 0.18, paint[(bay * 4 + j) % 5], 143)
            for x in [left + 0.096, left + L / 4 - 0.24]:
                m.housing(ax, x - 0.023, -0.115, x + 0.023, -0.09, y + 0.051, y + 0.094, "504d43", 139)
    fence(m, (-138.73, -213.88), (-137.11, -214.06), 2.13, 0.075, 1.9)
    fence(m, (-137.11, -214.06), (-137.11, -216.51), 2.13, 0.073, 2.35)
    m.span(P((-153.47, -213.1), (-144.15, -214.12), (-144.19, -213.19), (-153.48, -212.16)), "rock", 0.069)
    for x in [-152.31, -149.89, -147.23, -145.47]:
        chip(m, Basis((x, -212.12 - (x + 153.3) * 0.109), -0.11 + math.pi), 0.96, 63, 0.83)
    bed = P(
        (-152.99, -211.82),
        (-144.31, -212.75),
        (-144.87, -211.69),
        (-148.19, -211.33),
        (-150.51, -210.67),
        (-152.91, -210.72),
    )
    m.span(bed, "loam", 0.083)
    grass(m, bed, 183, 1.06, 0.078)
