import math
import random

from blockart import channel, grass, manhole, pos, seat, shrub
from boundaries import fence, gate, masonry, ripped_panel
from land import union
from shapely import Point
from skin import ribbon


def drill(m, r):
    # One controlled link between the two occupied buildings. Both facades have
    # independent exits onto the parallel path inside the original perimeter fence.
    b = 0.076
    pad = r.poly((10.56, 4.81), (31.33, 1.38), (31.16, 16.55), (10.12, 16.28), (10.12, 13.53), (10.59, 13.05))
    m.span(pad, "pours", b, theta=r.angle, datum=r.at)
    m.span(pad - pad.buffer(-0.34, join_style=2), "run", b + 0.003)
    m.declare(pad, "service", "Barracks service court")
    # Wing walls meet the corners. The first sliding leaf parks on the *yard*
    # side of the line and doesn't swing into the street or the planters.
    fence(
        m,
        r(10.81, 5.165),
        r(10.81, 9.56),
        2.14,
        b,
        2.27,
        comment="Keep the public footway outside the equipment court.",
    )
    gate(
        m,
        r(10.81, 9.56),
        r(10.81, 12.56),
        2.14,
        -1,
        b,
        "Vehicle-free entrance onto the barracks crossing",
        mode="slide",
        slide=-1,
    )
    masonry(
        m,
        r(10.81, 12.56),
        r(10.81, 16.12),
        1.19,
        b,
        False,
        "777468",
        4.16,
        True,
        "A short, solid flank screens the wheeled bins.",
    )
    # Continuous return around a refuse pad. The old wheelie bin stays within its original footprint.
    m.span(r.rect(11.15, 11.53, 18.52, 15.89), "basalt", 0.088, theta=r.angle, datum=r.at)
    channel(m, r(11.64, 11.62), r(18.16, 11.62), 0.121, 0.102)
    masonry(
        m,
        r(10.81, 15.76),
        r(18.44, 15.76),
        1.19,
        0.08,
        False,
        "68695d",
        3.87,
        False,
        "Bin bay against the blank return",
    )
    masonry(m, r(18.44, 15.76), r(18.44, 13.23), 1.19, 0.08, False, "68695d", 2.6, False)
    # Two equipment benches on a raised strip, each clear of the egress to the north.
    hut = r.poly((11.21, 5.29), (30.66, 1.9), (30.69, 5.51), (14.1, 8.41), (11.21, 8.41))
    m.span(hut, "basalt", 0.087, theta=r.angle, datum=r.at)
    ax = r.shift(12.73, 5.74, -r.angle)
    for x in [2.6, 6.6, 10.6]:
        bench = ax.shift(x, 1.44, math.pi)
        seat(m, bench, 2.71, 0.087, "825946")
        for sign in [-1, 1]:
            p = ax(x + 1.58 * sign, 1.07)
            m.spindle(p, 0.044, 0.081, 1.79, "455451", 139)
            m.spindle(p, 0.099, 0.08, 0.173, "6d6557", 138)
            m.barrier(Point(p).buffer(0.106), "kit rail", 1.79)
        m.pipe(pos(ax(x - 1.58, 1.07), 1.77), pos(ax(x + 1.58, 1.07), 1.77), 0.041, "596359", 139, 7)
        for hook in [-1.04, -0.52, 0, 0.52, 1.04]:
            m.pipe(pos(ax(x + hook, 1.07), 1.71), pos(ax(x + hook, 1.23), 1.63), 0.018, "8e6543", 139, 5)
    channel(m, ax(0.14, 2.22), ax(13.06, 2.22), 0.172, 0.102)
    # Chalk utility lines end *before* the gate travel. A covered gully serves the low point.
    for u in [19.63, 23.5, 27.24]:
        for t in [7.77, 12.45]:
            m.edge([r(u - 0.48, t), r(u + 0.48, t)], 0.073, "faded", 0.096)
    channel(m, r(29.59, 14.81), r(29.59, 2.89), 0.17, 0.093)
    manhole(m, r(23.89, 14.19), 0.34, 0.103)

    # End of the company compound. Wires folded into the rough, broad shortcut
    # beside a smaller hinged staff gate. The perimeter outside this line remains.
    def point(s0):
        return r(31.265 - 0.0125 * (s0 - 6), s0)

    fence(m, point(1.638), point(2.72), 2.18, b)
    gate(m, point(2.72), point(4.74), 2.16, -1, b, "Staff gate to the patrol path")
    fence(m, point(4.74), point(6.47), 2.18, b)
    opening = ripped_panel(
        m,
        point(6.47),
        point(14.51),
        2.18,
        b,
        -1,
        "Three bays lost beside the personnel gate. Both approaches remain visible.",
    )
    fence(m, point(14.51), point(16.255), 2.18, b)
    verge = r.rect(31.43, -18.68, 38.56, 33.66) - pad
    m.span(verge, "loam", 0.065, theta=r.angle)
    path = [(32.32, -16.77), (32.32, -7.31), (34.98, -2.58), (34.98, 27.24), (33, 30.14), (33, 33.43)]
    loop = r.transform(ribbon(path, 2.34))
    branch = r.rect(30.81, 2.74, 35.07, 4.63)
    m.span(loop | branch, "gritway", 0.083, theta=r.angle)
    m.span((loop | branch) - (loop | branch).buffer(-0.15), "rock", 0.088, theta=r.angle)
    m.declare(loop, "path", "Rear patrol path")
    scuff = r.poly((29.84, 9.2), (32.24, 9.63), (35.19, 9.04), (35.23, 12.69), (32.82, 11.85), (30.71, 11.89))
    # Wear fans onto the grass by the torn mesh. Interrupt the edge in little stones
    # instead of leaving a perfect dark quadrilateral across the patrol path.
    source = r.rect(31.11, 9.51, 34.01, 11.76)
    rng = random.Random(37)
    fan = union(
        Point(r(rng.uniform(30.94, 34.17), rng.uniform(9.55, 11.70))).buffer(rng.uniform(0.13, 0.59), quad_segs=3)
        for i in range(128)
    )
    m.span(fan | source, "gritway", 0.088, theta=r.angle)
    for _ in range(58):
        x, z = r(rng.uniform(29.2, 34.88), rng.uniform(9.16, 12.02))
        m.span(
            Point(x, z).buffer(rng.uniform(0.046, 0.119), quad_segs=2),
            rng.choice(["rock", "loam", "gritway"]),
            0.09,
            theta=r.angle,
        )
    for s0 in [10.09, 11.33]:
        m.span(r.rect(30.42, s0 - 0.077, 34.27, s0 + 0.073), "rut", 0.096, theta=r.angle)
    patches = (
        verge
        - loop.buffer(0.15)
        - scuff.buffer(0.34)
        - branch.buffer(0.32)
        - r.rect(30, -20, 34, -10)
        - r.rect(30, 26, 38, 33)
    )
    grass(m, patches, 735, 1.4, 0.061)
    for t in [-9, -6.83, -5, -2.4, 0.33, 1.61, 5.7, 8.14, 13.7, 14.83, 19, 23.2]:
        shrub(
            m,
            r(37.44, t),
            m.random.uniform(0.72, 1.19),
            m.random.uniform(0.57, 1.32),
            0.06,
            m.random.choice(["rust", "dark", "green", "warm"]),
        )
    back = []
    for key in ["H01", "H02"]:
        door = next(d for d in m.q.lookup[key].doors if not d.main)
        a = (door.x + door.nx * 0.33, door.z + door.nz * 0.33)
        u, t = r.inv(a)
        point2 = r(32.32 if key == "H01" else 33.06, t)
        m.span(ribbon([(door.x, door.z), point2], 2.16), "basalt", 0.102, theta=r.angle)
        back.append((a, point2))
    m.route(
        [back[0][0], back[0][1], *[r(*p) for p in path[1:-2]], back[1][1], back[1][0]],
        2.16,
        "resident",
        "Rear doors via patrol path",
    )
    m.route(
        [
            r(6.61, 11.04),
            r(9.23, 11.04),
            r(13.25, 10.11),
            r(18.84, 10.21),
            r(25.3, 10.21),
            opening,
            r(34.99, 10.68),
        ],
        2.1,
        "resident",
        "Gate to torn fence",
    )
    m.route([r(27.45, 10.05), r(27.45, 4.93), r(28.75, 3.7), r(34.97, 3.7)], 1.55, "resident", "Staff wicket")
    m.pin(
        *r(10.8, 11.1),
        "Slide gate",
        "The leaf rolls beside the first dormitory. The solid return covers the bin pad, with a view through the wire above the other side.",
    )
    m.pin(
        *opening,
        "Three lost panels",
        "Folded wire and snapped posts open a visible shortcut to the route behind both sleeping blocks. The smaller staff gate still works as a second route.",
    )
