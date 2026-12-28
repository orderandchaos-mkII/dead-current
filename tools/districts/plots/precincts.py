"""Detailed site layouts, tied to real building positions and street lines."""

import math

import numpy as np
from blockart import (
    Basis,
    P,
    Place,
    R,
    bollard,
    border,
    channel,
    clothlines,
    curb,
    dotted,
    garden,
    grass,
    manhole,
    minus,
    mitre,
    pos,
    railing,
    shrub,
)
from land import oriented, pieces, segment, union
from shapely import LineString, Point
from shapely.ops import nearest_points
from skin import ribbon


def deboss(m, g, c="run", h=0.073, width=0.13):
    m.span(g - g.buffer(-width, join_style=2), c, h)


def frameWalk(m, g, surface, h, edge="charcoal", w=0.145, axis=0, at=(0, 0)):
    body = g.buffer(-w, join_style=2)
    m.span(g, edge, h - 0.004, theta=axis, datum=at)
    m.span(body, surface, h, theta=axis, datum=at)


def serviceWall(m, a, b, top=1.35):
    ray = minus(b, a)
    L = math.hypot(*ray)
    g = segment(a, b, 0.192)
    m.solid(g, "777769", top, 0.024, 113, kind="wall", save=True)
    m.wallshadow(g, 0.095, 0.087, "dirty")
    m.solid(segment(a, b, 0.232), "8d8777", top + 0.071, top - 0.019, 113)
    m.solid(segment(a, b, 0.215), "494d46", 0.23, 0.07, 113)
    for i in range(1, math.ceil(L / 0.24)):
        h = 0.17 + i * 0.24
        if h < top:
            m.solid(segment(a, b, 0.197), "414740", h, h - 0.012, 113)
    m.barrier(g, "screen", top + 0.071)


def residual(m, g, wall=0.76):
    # Under building projections and along the wall retain a tapered damp plinth.
    m.span(g, "dirty", 0.032)
    m.span((m.q.foot.buffer(wall, join_style=2) - m.q.foot) & g, "run", 0.042)
    m.span((m.q.foot.buffer(0.21, join_style=2) - m.q.foot) & g, "asphalt", 0.05)


def wash(q):
    block = next(g for g in pieces(q.land - q.street) if g.contains(Point(-160, -306)))
    m = Place(q, block, "Wash court")
    # A04 and A05 have their own access on the east street. Their return joins
    # across a service spine, behind T013, well outside the residents' green.
    east = block.intersection(R(-124.3, -382, -93, -278))
    north = block.intersection(R(-201, -401, -124.3, -329.2))
    forecourt = block.intersection(R(-191, -329.2, -124.3, -276))
    base = block - q.public
    residual(m, block - q.street)
    m.span(q.side & block, "grey", 0.033)
    # Give the whole perimeter one footway. Private paths only branch off inwards.
    rim = block - block.buffer(-2.56, join_style=2)
    m.span(rim, "cool", 0.055)
    m.span(block - block.buffer(-0.48, join_style=2), "charcoal", 0.056)
    m.span((block.buffer(-1.92, join_style=2) - block.buffer(-2.11, join_style=2)), "run", 0.056)
    m.declare(forecourt & base, "estate", "Union and laundry")
    m.declare(north & base, "homes", "Nurses’ houses")
    m.declare(east & base, "shops", "East shops")
    from estate import spine_wash, westgarden
    from estate import utility as yard_entry

    spine_wash(m)
    # The setback of the bin court follows the side of the electrical cabin.
    utility = R(-170.25, -322.65, -151.5, -313.8)
    m.span(utility, "basalt", 0.058)
    m.span(R(-170, -321.52, -151.55, -320.31), "dirty", 0.059)
    m.span(R(-163.08, -318.53, -154.94, -313.78), "plinth", 0.063)
    channel(m, (-162.5, -313.94), (-155.46, -313.94), 0.2, 0.084)
    m.declare(utility, "service", "Bin store and substation")
    for x, z, x1, z1 in [
        (-168.7, -314.05, -168.7, -318.61),
        (-168.7, -314.05, -163.86, -314.05),
        (-163.86, -314.05, -163.86, -318.61),
    ]:
        serviceWall(m, (x, z), (x1, z1), 1.24)
    # A normal return gives the laundry a hard apron to set down trolleys, away from the lawn.
    landing = Basis((-173.1, -312.61), math.radians(-11))
    m.span(landing.rect(-0.12, -4.4, 2.612, 7.85), "basalt", 0.059, theta=landing.angle)
    m.span(landing.rect(0, -1.46, 1.8, 1.46), "dressed", 0.084, theta=landing.angle)
    m.span(landing.rect(0.07, -1.1, 0.58, 1.1), "charcoal", 0.089, theta=landing.angle)
    channel(m, landing(1.67, -1.47), landing(1.67, 1.47), 0.124, 0.099)
    # Union public entrance and the covered passage beside T013.
    front = R(-172.17, -283.8, -147.24, -277.03)
    frameWalk(m, front, "grey", 0.064, "stone", 0.38, 0, (-160, -282.83))
    walk = R(-165.28, -282.98, -154.72, -279.34)
    m.span(walk, "setts", 0.068, theta=0, datum=(-160, -283.45))
    m.span(R(-161.43, -283.68, -158.57, -276.91), "flag", 0.071, theta=0, datum=(-160, -283.51))
    m.span(R(-161.16, -283.54, -158.84, -282.68), "charcoal", 0.074)
    channel(m, (-164.81, -279.58), (-155.19, -279.58), 0.18, 0.085)
    # Main resident routes form two sides of one inhabited court.
    west = [
        (-183.37, -291.1),
        (-178.38, -291.1),
        (-174.86, -294.62),
        (-174.86, -298.40),
        (-173.11, -300.15),
        (-165.88, -300.15),
        (-160, -300.15),
        (-147.71, -300.15),
        (-147.71, -278.03),
    ]
    walking = LineString(west).buffer(1.27, cap_style=2, join_style=3)
    walkin = R(-167.32, -312.20, -164.94, -299.8)
    top = R(-172.63, -313.49, -147.88, -311.05)
    eastRoute = R(-149.18, -311.95, -146.74, -300.09)
    apron = R(-162.19, -301.06, -157.81, -298.21)
    circulation = union([walking, walkin, top, eastRoute, apron])
    m.span(circulation.buffer(0.106, join_style=2), "stone", 0.068)
    frameWalk(m, circulation, "herring", 0.076, "setts", 0.181, 0, (-160, -300.15))
    m.span(apron, "cool", 0.078, datum=(-160, -298.5))
    m.span(R(-161.21, -299.33, -158.8, -298.5), "charcoal", 0.087)
    channel(m, (-161.97, -299.56), (-158.03, -299.56), 0.174, 0.092)
    m.declare(circulation, "path", "Public cut-through")
    # The old tree is a separate retained planter. Benches face the growing ground.
    ash = mitre(-170.36, -308.7, -167.61, -302.31, 0.47)
    garden(
        m,
        ash,
        [
            (-169.66, -307.56, 0.74, 0.63, "green"),
            (-168.6, -307.49, 0.59, 0.58, "warm"),
            (-169.22, -303.02, 0.57, 0.46, "dark"),
            (-168.24, -303.28, 0.45, 0.68, "rust"),
        ],
        0.255,
        0.409,
        0.193,
        170,
    )
    # A modest washing green, not a planted disc around a door.
    lawn = mitre(-164.75, -310.69, -149.48, -301.89, 0.52)
    hard = lawn.buffer(0.19, join_style=2) - lawn
    m.span(hard, "stone", 0.078)
    m.span(lawn, "grass", 0.094)
    m.span(lawn - lawn.buffer(-0.34), "bedmoss", 0.104)
    m.declare(lawn, "green", "Shared drying green")
    grass(m, lawn.buffer(-0.04) - lawn.buffer(-0.66), 265, 0.65, 0.102)
    grass(m, lawn.buffer(-0.77), 87, 0.48, 0.096)
    # A break next to each door. Steel rails along the laundry edge keep carts off the grass.
    railing(m, (-164.52, -309.76), (-164.52, -304.02), 0.71, 1.89, "61756e", "b6643c", 0.093, False)
    railing(m, (-163.81, -310.49), (-155.91, -310.49), 0.71, 1.63, "61756e", "b6643c", 0.093, False)
    curb(m, [(-164.72, -303.9), (-164.72, -302.42), (-164.2, -301.92), (-162.34, -301.92)], 0.178, 0.15)
    # Low concrete seat wall and backed planting towards the boiler house.
    bed = mitre(-157.91, -303.63, -149.78, -302.02, 0.34)
    garden(
        m,
        bed,
        [
            (-156.96, -302.9, 0.67, 0.54, "grey"),
            (-155.48, -302.75, 0.78, 0.79, "dark"),
            (-154.5, -302.7, 0.55, 0.74, "warm"),
            (-151.65, -302.7, 0.65, 0.58, "green"),
            (-150.5, -302.71, 0.58, 0.86, "dark"),
        ],
        0.32,
        0.444,
        0.226,
        85,
    )
    back = mitre(-151.36, -310.37, -149.69, -304.63, 0.34)
    garden(
        m,
        back,
        [
            (-150.4, -309.36, 0.76, 0.7, "green"),
            (-150.47, -307.51, 0.9, 1.06, "dark"),
            (-150.45, -305.47, 0.71, 0.9, "grey"),
        ],
        0.29,
        0.404,
        0.195,
        105,
    )
    # Timber slats on the coping and a bench on the paved return.
    for x in [-156.4, -152.64]:
        for z in (-301.95, -302.068, -302.183):
            m.solid(R(x - 1.09, z - 0.049, x + 1.09, z + 0.049), "956046", 0.485, 0.436, 136)
    curb(m, [(-149.52, -304.33), (-149.52, -302.4), (-149.83, -302.05)], 0.18)
    m.span(R(-151.1, -304.53, -149.51, -303.62), "setts", 0.122)
    clothlines(m, (-162.86, -307.74), (-153.01, -307.74), 0.104)
    channel(m, (-164.16, -301.6), (-150.08, -301.6), 0.164, 0.095)
    manhole(m, (-147.96, -304.11), 0.274, 0.105)
    for x in [-149.34, -146.74]:
        bollard(m, (x, -310.45), 0.81, 0.081)
    # A continuous perimeter and distinct public shop entrances.
    for i in ["A02", "A03", "A04", "A05"]:
        b = q.lookup[i]
        for d in b.doors:
            if i == "A02" and not d.main:
                continue
            side = nearest_points(d.point, block.exterior)[1]
            if d.main:
                vec = LineString([d.point, side])
                g = vec.buffer(1.17 if i == "A03" else 1.4, cap_style=2, join_style=2)
                frameWalk(m, g, "flag" if i != "A03" else "brick", 0.066, "stone", 0.144, b.theta, (d.x, d.z))
            else:
                m.span(oriented(d.x + d.nx, d.z + d.nz, d.nx, d.nz, 3.05, 2.1), "grey", 0.068, theta=b.theta)
    # The lower loop is a shared courtyard. The tall podium separates it from retail.
    m.route(west, 2.54, "public", "Loop to avenue")
    m.route(
        [
            (-172.93, -312.62),
            (-171.22, -312.98),
            (-169.62, -312.26),
            (-166.11, -312.26),
            (-166.11, -300.15),
            (-160, -300.15),
            (-160, -298.63),
        ],
        2.38,
        "resident",
        "Laundry to union",
    )
    m.route([(-148, -300.17), (-148, -312.42), (-152.8, -312.42)], 2.41, "resident", "Trolley access")
    m.pin(
        -168.5,
        -305.57,
        "The ash",
        "Keep the trunk and give the root bed a raised edge. Move the bins to the service side.",
    )
    m.pin(
        -158,
        -307.76,
        "Drying green",
        "The three-sided lawn belongs to the laundry and the tenants’ union. Steel rails protect it from trolleys.",
    )
    m.pin(
        -162.7,
        -300.18,
        "Through path",
        "A dry link runs between the two perimeter streets. The front of the union still faces the southern street.",
    )
    m.pin(
        -166.23,
        -315.83,
        "Bin store",
        "A three-sided enclosure opens to the loading path. The carts can reach the wash house without crossing the green.",
    )
    yard_entry(m)
    westgarden(m)
    # Recess trees into the flag courses at the houses and on the east
    # pavement. The large ash on the drying green has its own raised bed.
    from measure import trunks

    for x, z, w in trunks(q.key):
        if not block.contains(Point(x, z)) or lawn.distance(Point(x, z)) < 3:
            continue
        r = 0.49 + float(w) * 0.41
        x, z = float(x), float(z)
        pit = mitre(x - r, z - r, x + r, z + r, 0.14)
        m.span(pit, "stone", 0.075, datum=(x, z))
        m.span(pit.buffer(-0.11, join_style=2), "loam", 0.077, datum=(x, z))
    return m


def sites(k):
    from market import market
    from timber import mill

    return [wash, market] if k == "H" else [depot, mill]


busAxis = Basis((251.79028255, 98.09702225), math.atan2(13, 75))


def stop_post(m, r, x, z):
    p = r(x, z)
    m.solid(r.rect(x - 0.147, z - 0.14, x + 0.147, z + 0.14), "303633", 0.161, 0.048, 113)
    m.spindle(p, 0.066, 0.13, 3.19, "b2b391", 118)
    m.spindle(p, 0.084, 0.114, 0.638, "3c4743")
    for b in [0.88, 1.16, 1.44]:
        m.spindle(p, 0.069, b, b + 0.14, "b33f31", 114)
    # Pressed steel timetable, face to the pavement.
    panel = r.shift(x + 0.045, z)

    def plate(x0, z0, x1, z1, bt, t, c, code=114):
        m.housing(panel, x0, z0, x1, z1, bt, t, c, code)

    plate(-0.03, -0.255, 0.054, 0.255, 1.23, 1.91, "30413e")
    plate(0.053, -0.220, 0.072, 0.22, 1.25, 1.875, "b6a980")
    plate(0.07, -0.23, 0.078, 0.23, 1.793, 1.88, "99273c")
    for j in range(8):
        for s in (-0.147, 0.015, 0.097):
            plate(0.075, s, 0.079, s + 0.061, 1.31 + j * 0.055, 1.321 + j * 0.055, "383735")
    # An enamel roundel gives the stop a recognisable silhouette from both ends of the road.
    n = r.u
    m.pipe(pos(r(x - 0.081, z), 2.77), pos(r(x + 0.081, z), 2.77), 0.455, "35454c", 114, 20)
    for sig in (-1, 1):
        for k, (rad, tone) in enumerate([(0.446, "dad2a4"), (0.417, "19404b"), (0.345, "ada879")]):
            w = 0.079 + k * 0.008
            dot = pos(r(x + sig * (w + 0.01), z), 2.77)
            pieces = []
            for i in range(20):
                face = lambda a: pos(
                    r(x + sig * (w + 0.01), z + rad * math.cos(a * math.tau / 20)),
                    2.77 + rad * math.sin(a * math.tau / 20),
                )
                pieces.extend([dot, face(i), face(i + sig)])
            m.verts(pieces, tone, [n[0] * sig, 0, n[1] * sig], 114)
        for j, (z0, z1, y0, y1, tone) in enumerate(
            [
                (-0.221, 0.221, 2.65, 2.96, "1d434f"),
                (-0.174, 0.174, 2.78, 2.922, "c8c59a"),
                (-0.021, 0.021, 2.76, 2.922, "244349"),
                (-0.165, -0.095, 2.58, 2.68, "1d434f"),
                (0.095, 0.165, 2.58, 2.68, "1d434f"),
            ]
        ):
            off = sig * (0.106 + j * 0.002)
            plate(off - 0.001, z0, off + 0.001, z1, y0, y1, tone)
    m.barrier(Point(p).buffer(0.103), "stop pole", 3.2)
    m.edges.append(["post", *m.geometry(Point(p).buffer(0.145)), 3.2])


dropstop = 11.04
remount = [(252.85, 99.14, 15.41), (251.98, 110.10, 19.82)]


def grade_stop(m):
    from measure import level
    from streetwork import stop_surface

    verts = np.vstack(m.pool)
    xz = verts[:, [0, 2]].astype(float)
    verts[:, 1] = stop_surface(verts, busAxis, dropstop) - level("P", xz)
    m.pool = [verts]


def depot(q):
    r = busAxis
    env = r.rect(-26.1, -26.4, 39.2, 37)
    m = Place(q, env, "Barracks halt")
    shore = env - q.street
    east = shore & r.rect(-0.03, -25.7, 39, 36.26)
    west = shore & r.rect(-26.1, -26.4, -8.95, 36.4)
    residual(m, east)
    residual(m, west)
    # Keep the carriageway intact. A bus already runs beside this kerb, so mark
    # an in-line stop and a separate waiting pad instead of a chicane through the pavement.
    # An abandoned utility vehicle is tucked into the west hardstand. Leave the crossing clear.
    # Continuous kerb lines, with precisely one flush crossing on the pedestrian axis.
    from streetwork import transition

    drop = dropstop
    m.slopeCells = transition(r, drop)
    for bank, inside in [(0, 1), (-9, -1)]:
        m.onRoad = True
        for left, right in [(-24.5, drop - 2.12), (drop + 2.12, 30.44)]:
            # Retain and regrade the existing curb. The plan still shows
            # the run, without building another row of blocks through it.
            edge = r.rect(bank, left, bank + inside * 0.19, right)
            m.edges.append(["kerb", *m.geometry(edge), 0.135])
            m.edge([r(bank - 0.19 * inside, left), r(bank - 0.19 * inside, right)], 0.355, "run", 0.067)
        for off in (-6.9, 6.52, 8.72, 13.28):
            m.span(
                r.rect(bank - inside * 0.349, off - 0.39, bank - inside * 0.061, off + 0.39),
                "steel",
                0.081,
                theta=r.angle + math.pi * 0.5,
            )
        m.onRoad = False
        m.span(
            r.rect(bank + 0.18 * inside, drop - 1.93, bank + inside * 1.59, drop + 1.93),
            "stone",
            0.082,
            theta=r.angle,
        )
        m.span(
            r.rect(bank + 0.27 * inside, drop - 1.68, bank + inside * 0.99, drop + 1.68),
            "stud",
            0.106,
            theta=r.angle,
        )
    # The paint fits the carriageway and stops before the two dropped kerbs.
    m.onRoad = True
    for i in range(9):
        a = -8.82 + 0.985 * i
        m.span(r.rect(a, drop - 1.54, a + 0.51, drop + 1.54), "pale", 0.088, theta=r.angle)
    m.edge([r(-0.44, -14.83), r(-3.35, -14.83), r(-3.35, 7.45), r(-0.44, 7.45)], 0.102, "yellow", 0.079)
    m.edge([r(-0.42, -14.83), r(-0.42, 7.45)], 0.186, "yellow", 0.078)
    dotted(m, r(-3.09, -14.45), r(-3.09, 7.21), 1.71, 0.71, 0.105, 0.078, "faded")
    m.onRoad = False
    m.declare(r.rect(-3.35, -14.83, -0.02, 7.45), "stop", "Kerbside stop")
    m.declare(r.rect(-9, drop - 1.57, 0.03, drop + 1.57), "crossing", "Crossing")
    # Kerb / 2.3 m boarding strip / 2.2 m shelter / 2.35 m through path.
    m.span(east & r.rect(0.12, -24.4, 3.8, 34.36), "dirty", 0.06, theta=r.angle, datum=r.at)
    # Finish against a full width joint at the crossing. The diagonal route
    # behind the shelter must not leave a triangular cut between slab runs.
    tie = drop - 1.63
    platform = r.poly((0.15, -8.64), (2.48, -8.64), (4.97, -6.15), (4.97, tie), (0.15, tie))
    m.span(platform, "stone", 0.092, theta=r.angle, datum=r.at)
    m.span(platform.buffer(-0.18, join_style=2), "cool", 0.096, theta=r.angle, datum=r.at)
    m.span(r.rect(0.24, -8.43, 0.47, 9.23), "mortar", 0.099, theta=r.angle, datum=r.at)
    for off in [1.94]:
        m.span(r.rect(0.53, off - 1.19, 0.83, off + 1.19), "stud", 0.103, theta=r.angle)
    channel(m, r(2.03, -7.88), r(2.03, 9.31), 0.135, 0.11)
    stop_post(m, r, 1.44, 4.27)
    m.declare(platform, "platform", "Shelter and boarding")
    through = [
        (3.05, -24.3),
        (3.05, -17.1),
        (6.06, -12.24),
        (6.06, 6.72),
        (3.77, 10.46),
        (3.77, 20.4),
        (3.94, 29.72),
        (3.77, 34.4),
    ]
    walking = r.transform(LineString(through).buffer(1.175, cap_style=2, join_style=3))
    link = r.rect(0.12, tie, 12.49, drop + 1.63)
    m.span(walking.buffer(0.096, join_style=2), "run", 0.083, theta=r.angle, datum=r.at)
    m.span(walking, "grey", 0.091, theta=r.angle, datum=r.at)
    m.span(link, "cool", 0.094, theta=r.angle, datum=r.at)
    m.span(
        link.intersection(r.rect(4.92, drop - 1.64, 7.74, drop + 1.64)), "setts", 0.095, theta=r.angle, datum=r.at
    )
    m.declare(walking | link, "path", "Through footway")
    m.span(west, "flint", 0.052)
    m.span(west & r.rect(-12.25, -25.66, -9.11, 35.7), "wash", 0.071, theta=r.angle, datum=r.at)
    westPath = r.rect(-18.97, drop - 1.47, -9, drop + 1.47)
    m.span(westPath, "cool", 0.077, theta=r.angle, datum=r.at)
    m.span(r.rect(-26.1, -7.3, -12.25, 5.58) & west, "basalt", 0.063, theta=r.angle, datum=r.at)
    for off in [-6.68, -3.88, -1.06, 1.86, 4.67]:
        m.edge([r(-17.82, off), r(-12.51, off)], 0.084, "faded", 0.074)
    # A scrub strip and a ditch separate the vehicles. The path breaks the rail at the crossing.
    verge = r.rect(-15.17, 6.27, -12.32, 25.12) - westPath
    m.span(verge, "garden", 0.083)
    grass(m, verge, 336, 1.49, 0.082)
    for u, t, ht in [
        (-14.25, 7.16, 1.27),
        (-13.4, 8.16, 0.82),
        (-14.86, 14.81, 0.71),
        (-14.65, 16, 0.76),
        (-14.47, 18, 1.06),
        (-14.3, 19, 0.94),
    ]:
        shrub(m, r(u, t), 0.815, ht, 0.083, "dark")
    for x, z0, z1 in [(-9.61, 3.07, 6.31), (-9.61, 13.33, 21.95), (0.52, 6.44, 8.76)]:
        railing(m, r(x, z0), r(x, z1), 0.79, 2.04, "b9b8a2", "ac3526", 0.074, False)
    # Two doors open onto paving set out from each building, not from the road grid.
    for entry in ["H01", "H02"]:
        b = q.lookup[entry]
        d = next(d for d in b.doors if d.main)
        face = Basis((d.x, d.z), math.atan2(d.nz, d.nx) - math.pi)
        threshold = face.rect(-4.1, -1.87, 0.23, 1.87)
        strip = face.rect(-0.58, -9.43, -0.01, 10.31)
        m.span(strip, "charcoal", 0.075, theta=face.angle, datum=face.at)
        m.span(threshold, "stone", 0.097, theta=face.angle, datum=face.at)
        m.span(face.rect(-2.26, -1.19, -0.34, 1.19), "setts", 0.104, theta=face.angle)
        channel(m, face(-2.34, -1.77), face(-2.34, 1.77), 0.157, 0.116)
        line = nearest_points(Point(face(-2, 0)), walking)[1]
        m.span(ribbon([face(-2, 0), (line.x, line.y)], 2.13), "grey", 0.095, theta=face.angle)
        m.route([face(-0.29, 0), face(-2, 0), (line.x, line.y)], 2.13, "resident", "Barracks entrance")
    # Leave room at the doors. Military housing sits within a low-walled green,
    # with a more secure return between the barracks and the forest fence.
    court = R(261.5, 105.02, 285.9, 115.84)
    rear = r.rect(31.32, -20.42, 34.13, 32.49)
    m.span(court | rear, "flint", 0.059)
    m.span(r.rect(6.07, 9.61, 30.99, 12.47), "yards", 0.062, theta=r.angle)
    m.span(r.rect(12.54, 6.23, 19.14, 15.96), "basalt", 0.065, theta=r.angle)
    m.span(r.rect(1.94, 17.1, 10.5, 36.3), "gritway", 0.057, theta=r.angle)

    bank = r.transform(mitre(7.52, -7.22, 8.99, 2.57, 0.22) & P((7, -7.5), (8.35, -7.5), (10.16, 3.11), (7, 3.11)))
    m.span(bank, "grass", 0.109)
    border(m, bank, 0.422, "878675", "686960", 0.193, 0.094)
    grass(m, bank.buffer(-0.17), 214, 0.98, 0.105)
    for i in range(7):
        shrub(
            m,
            r(min(8.24, 8.00 + 0.14 * i), -6.52 + i * 1.31),
            0.74 - 0.051 * (i % 3),
            0.67 + 0.14 * (i % 3),
            0.17,
            ["green", "warm", "dark", "grey"][i % 4],
        )
    flag = r.transform(mitre(7.61, 5.21, 10.19, 9.14, 0.31))
    garden(
        m,
        flag,
        [
            (*r(8.49, 5.73), 0.69, 0.92, "dark"),
            (*r(9.05, 6.61), 0.91, 1.26, "grey"),
            (*r(8.59, 8.24), 0.68, 0.53, "green"),
        ],
        0.19,
        0.26,
        0.165,
        221,
    )
    # Low rear enclosure keeps service clutter away from the pedestrian strip.
    from garrison import drill

    drill(m, r)
    m.span(r.rect(5.06, 15.46, 9.31, 24.45), "garden", 0.086, theta=r.angle)
    grass(m, r.rect(5.12, 15.83, 9.19, 24.12), 235, 1.04, 0.089)
    for z in [16.1, 20.5, 24.1]:
        shrub(m, r(8.26, z), 0.807, 0.79, 0.103, "green")
    for a, b, wid in [(r(4.96, 15.65), r(4.96, 24.22), 0.7), (r(9.59, 16.24), r(9.59, 24.22), 0.92)]:
        railing(m, a, b, wid, 2.65, "586459", "994032", 0.086, False)
    for s0 in [9.02, 13.07]:
        bollard(m, r(6.55, s0), 0.76, 0.098, "b45532")
    manhole(m, r(5.74, -6.58), 0.297, 0.114)
    manhole(m, r(-10.95, 2.08), 0.277, 0.094)
    curb(m, [r(2, 21.72), r(2, 32.33)], 0.132, 0.146, 0.024)
    for x, z, off in remount:
        g = r.rect(0.45, off - 1.67, 1.17, off + 1.67)
        m.edges.append(["boll", *m.geometry(g), 1.18])
    m.route([r(*p) for p in through], 2.35, "public", "Footway behind the shelter")
    m.route(
        [r(-18.18, drop), r(-10.62, drop), r(-8.5, drop), r(0.5, drop), r(3.77, drop), r(6.6, drop)],
        2.96,
        "cross",
        "Crossing to the west path",
    )
    m.route([r(1.1, -5.81), r(1.1, 3.27)], 2.02, "resident", "Boarding edge")
    from vehicles import reserve

    reserve(m, np.linspace(r(-1.62, -18.98), r(-1.62, 21.23), 420), "Bus alignment", 2.70, 4.23, 4.23)
    m.route([r(-1.62, -23), r(-1.62, 25)], 2.70, "vehicle", "Bus body at the kerb")
    m.pin(
        *r(-1.62, -1.45),
        "In-line bus stop",
        "Use the straight section of the nine-metre road. Keep the bus parallel to the kerb and the swept path clear.",
    )
    m.pin(
        *r(3.54, -1.42),
        "Shelter",
        "A boarding strip along the road keeps passengers out of the footway. The phone and bin sit beside the shelter.",
    )
    m.pin(
        *r(6.06, 2.3),
        "Bypass",
        "Continue the path behind the shelter to both dormitory doors. The planted edge separates it from the windows.",
    )
    m.pin(
        *r(-4.5, drop),
        "Crossing",
        "One straight crossing between two dropped kerbs, well clear of the waiting area.",
    )

    return m
