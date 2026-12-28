"""Highcross · Market Hall. A dry front arcade and a recessed goods platform to the south."""

import math

import numpy as np
from blockart import Basis, P, Place, R, bollard, channel, garden, manhole, mitre
from boundaries import fence, gate, masonry, splinter
from land import pieces
from skin import rgb
from vehicles import fillets, reserve


def pullin():
    return fillets(
        [
            (-184.11, 142.96),
            (-173.52, 141.53),
            (-159.83, 137.21),
            (-151.28, 137.21),
            (-139.81, 142.24),
            (-119.1, 144.37),
        ],
        [9.54, 9.45, 8.3, 9],
        0.115,
    )


def bevel(m, g, h, fill, course, band=0.125, axis=0, datum=(0, 0)):
    m.span(g, course, h - 0.005, theta=axis, datum=datum)
    m.span(g.buffer(-band, join_style=2), fill, h, theta=axis, datum=datum)


def taper(m):
    # Rear axle through a lay-by beside the five metre side street. The
    # delivery truck opens into the goods gate, with no reversing in foot traffic.
    sweep = reserve(m, pullin(), "Market delivery", 2.48, 4.77, 1.25)
    return sweep


def market(q):
    block = next(p for p in pieces(q.land - q.street) if p.contains(q.lookup["E01"].pt))
    m = Place(q, block, "Market hall")
    sweep = taper(m)
    sales(m, block)
    receiving(m, block, sweep)
    return m


def grade_market(m):
    from measure import level

    # One construction datum on either face, including across the old service kerb.
    verts = np.vstack(m.pool)
    p = verts[:, [0, 2]].astype(float)
    paper = (p[:, 1] > 133) & (verts[:, 1] < 0.112) & (p[:, 0] < -140)
    grade = np.where(paper, 0.061, np.maximum(0.047, np.minimum(0.14, (149.0 - p[:, 1]) * 0.009)))
    grade = np.where((p[:, 1] > 96) & (p[:, 1] < 110), 0.147, grade)
    # Recess is lower than the delivery platform.
    grade = np.where(
        (verts[:, 1] > 0.0897) & (verts[:, 1] < 0.110) & (p[:, 1] > 134) & (p[:, 0] < -139), 0.067, grade
    )
    verts[:, 1] += grade - level("H", p)
    m.pool = [verts]


def tray(m, r, x, z, y, size=0.68, tint="886231", length=0.92, full=True):
    # Slatted fruit crates with dark corners and a few battered early plastic return trays.
    width = size * 0.59
    base = r.shift(x, z, m.random.uniform(-0.06, 0.06))
    c = rgb(tint)
    w = length * 0.5
    m.housing(base, -w, -width, w, width, y, y + 0.046, c * 0.74, 136)
    for a in [-1, 1]:
        for b in [-1, 1]:
            t = (w - 0.04) * a
            u = (width - 0.04) * b
            m.housing(base, t - 0.026, u - 0.026, t + 0.026, u + 0.026, y, y + 0.33, c * 0.81, 136)
    for i in range(3):
        b = y + 0.04 + 0.092 * i
        for sign in [-1, 1]:
            m.housing(
                base, -w, sign * width - 0.012, w, sign * width + 0.012, b, b + 0.068, c * (0.8 + i * 0.092), 136
            )
            m.housing(
                base, sign * w - 0.014, -width, sign * w + 0.014, width, b, b + 0.068, c * (0.76 + i * 0.097), 136
            )
    if full:
        m.housing(base, -w + 0.034, 0.042 - width, w - 0.031, width - 0.042, y + 0.09, y + 0.22, "423a25", 136)
        for j in range(3):
            for i in range(4):
                seed = base.shift((i - 1.5) * w * 0.456, (j - 1) * width * 0.59, m.random.uniform(-0.54, 0.44))
                splinter(
                    m,
                    seed,
                    0,
                    0,
                    w * 0.33,
                    width * 0.36,
                    y + 0.214,
                    0.075,
                    m.random.choice(["984225", "806431", "b77239", "a9682e", "a29953"]),
                    0.017,
                    0.018,
                    0.027,
                    0.18,
                )
    g = base.rect(-w, -width, w, width)
    m.edges.append(["crate", *m.geometry(g), y + 0.33])
    m.barrier(g, "case", y + 0.31)


def sales(m, block):
    m.span(block, "dirty", 0.043)
    m.span(block - block.buffer(-2.54, join_style=2), "grey", 0.071)
    m.span(block - block.buffer(-0.31, join_style=2), "stone", 0.076)
    m.span((m.q.foot.buffer(0.23, join_style=2) - m.q.foot) & block, "run", 0.062)
    # The old cart and two long fitted produce stands set three distinct margins.
    # Shopping is along the facade, walking on the flat granite strip just outside.
    market = P(
        (-174.18, 100.97),
        (-119.52, 100.97),
        (-116.64, 103.85),
        (-116.64, 106.93),
        (-123.6, 106.93),
        (-125.91, 109.24),
        (-166.2, 109.24),
        (-168.52, 106.92),
        (-174.2, 106.92),
    )
    bevel(m, market, 0.082, "setts", "basalt", 0.22, 0, (-146.0, 107))
    promenade = P(
        (-187.6, 100.9),
        (-120.22, 100.9),
        (-114.24, 106.88),
        (-114.24, 120.84),
        (-116.81, 120.84),
        (-116.81, 108.08),
        (-121.32, 103.57),
        (-187.6, 103.57),
    )
    bevel(m, promenade, 0.091, "dressed", "stone", 0.145, 0, (-146.0, 102.14))
    door = R(-148.37, 97.22, -143.63, 107.18)
    m.span(door, "grey", 0.085, datum=(-146, 107.0))
    m.span(R(-147.18, 97.22, -144.82, 107.16), "herring", 0.09, datum=(-146, 107.0))
    m.span(R(-147.15, 106.29, -144.85, 107.18), "charcoal", 0.098)
    for x0, x1 in [(-165.15, -148.25), (-143.47, -126.5)]:
        g = R(x0, 103.58, x1, 107.03)
        m.span(g, "brick", 0.085, datum=(x0, 107))
        m.span(R(x0, 105.88, x1, 107.03), "charcoal", 0.092)
        channel(m, (x0, 103.65), (x1, 103.65), 0.133, 0.098)
    channel(m, (-148.23, 106.14), (-143.77, 106.14), 0.158, 0.106)
    m.declare(market, "market", "Market stalls")
    m.declare(promenade, "path", "Public promenade")
    manhole(m, (-127.04, 102.02), 0.335, 0.10)
    # Open to the street, no enclosure or gate through the stalls. Two small
    # beds take the angle between the building line and the street reservation.
    g = mitre(-158.59, 97.55, -152.55, 100.51, 0.43)
    garden(
        m,
        g,
        [
            (-157.77, 99.59, 0.75, 0.94, "warm"),
            (-156.69, 99.67, 0.81, 0.73, "grey"),
            (-153.41, 98.56, 0.75, 0.86, "green"),
        ],
        0.32,
        0.48,
        0.184,
        145,
    )
    for i in range(3):
        m.solid(R(-155.6, 100.18 + i * 0.093, -153.44, 100.26 + i * 0.093), "895a37", 0.539, 0.466, 136)
    g = mitre(-136.85, 97.72, -129.46, 100.52, 0.41)
    garden(
        m,
        g,
        [
            (-135.84, 98.66, 0.74, 0.71, "green"),
            (-134.47, 98.86, 0.87, 0.82, "rust"),
            (-131.67, 98.66, 0.67, 0.81, "grey"),
            (-130.51, 98.63, 0.75, 0.87, "dark"),
        ],
        0.29,
        0.44,
        0.184,
        145,
    )
    for i in range(3):
        m.solid(R(-134.3, 100.19 + i * 0.092, -131.3, 100.26 + i * 0.092), "845435", 0.49, 0.432, 136)
    for x in [-147.97, -144.04]:
        bollard(m, (x, 99.12), 0.78, 0.085, "48514e")
    # Crates end at the edge of the awning. No stall intrudes into the dry strip.
    r = Basis((0, 0), 0)
    for n, (x, z, num) in enumerate(
        [
            (-161.45, 105.89, 2),
            (-162.36, 105.93, 1),
            (-151.91, 106.03, 1),
            (-139.2, 105.58, 2),
            (-129.59, 105.81, 3),
            (-128.57, 105.78, 1),
        ]
    ):
        for level in range(num):
            tray(
                m,
                r,
                x + 0.016 * level,
                z,
                0.094 + level * 0.328,
                0.58,
                ["29655b", "93633f", "995337"][n % 3],
                0.79,
                level == num - 1 and n != 2,
            )
    # Cover the west passage between the sealed tower foot and the market wall.
    west = P(
        (-168.71, 103.47),
        (-165.69, 103.47),
        (-165.69, 133.58),
        (-167.18, 138.77),
        (-170.12, 137.32),
        (-168.71, 133.46),
    )
    bevel(m, west, 0.091, "grey", "stone", 0.155, math.pi / 2, (-167, 103.12))
    channel(m, (-165.93, 108.1), (-165.93, 131.16), 0.147, 0.111)
    m.declare(west, "path", "West passage")
    m.route(
        [(-182.76, 102.25), (-120.82, 102.25), (-115.53, 107.54), (-115.53, 117.84)],
        2.52,
        "public",
        "Promenade around the stalls",
    )
    m.route([(-146, 106.84), (-146, 97.29)], 2.24, "public", "Main market door")
    m.route([(-167.06, 102.24), (-167.06, 133.49), (-168.48, 137.07)], 2.39, "public", "West passage")
    m.pin(
        -152.8,
        102.27,
        "Stall walk",
        "Two bands follow the shopfront. Trade on brick under the awnings and pass behind the queue on slabs.",
    )
    m.pin(
        -166.93,
        117.84,
        "West passage",
        "A continuous route past the tower. Leave it open even when the market shuts.",
    )


def receiving(m, block, sweep):
    q = m.q
    # Cut the loading throat from a swept rigid vehicle body and round the
    # approach. The recess consumes part of the old pavement only inside its ends.
    lip = sweep.buffer(0.223).simplify(0.057) & block
    loading = (lip.buffer(0.35).buffer(-0.35) & block).simplify(0.062)
    m.span(loading.buffer(0.23) - q.street, "charcoal", 0.09)
    m.span(loading, "lane", 0.093)
    m.span((loading - loading.buffer(-0.166)) - q.street.buffer(0.26), "run", 0.095)
    m.declare(loading, "service", "Pull-in for market deliveries")
    m.edge([(-159.62, 138.89), (-147.66, 138.89)], 0.097, "faded", 0.105)
    m.edge([(-159.42, 135.5), (-159.42, 138.94)], 0.084, "yellow", 0.109)
    m.span(R(-158.91, 135.65, -156.89, 138.77), "hatch", 0.104)
    # Loads break down at the tail. A handcart has a straight run to the small
    # service door. Let the staff gate slide alongside the rail, away from the truck.
    apron = R(-165.5, 130.9, -143.26, 134.55)
    m.span(apron, "basalt", 0.117)
    m.span(R(-161.85, 131.21, -144.77, 134.11), "cool", 0.123, datum=(-146, 131))
    m.span(R(-147.4, 130.9, -144.6, 133.51), "setts", 0.129)
    m.span(R(-147.22, 130.9, -144.78, 131.69), "charcoal", 0.132)
    channel(m, (-161.12, 133.98), (-144.52, 133.98), 0.19, 0.141)
    rail = 134.33
    fence(
        m,
        (-164.98, 131),
        (-164.98, rail),
        1.05,
        0.114,
        2.18,
        "3e615c",
        True,
        "Short rail around the loading platform",
    )
    fence(m, (-164.98, rail), (-159.41, rail), 1.05, 0.112, 2.87, "3e615c", True)
    gate(
        m,
        (-159.41, rail),
        (-156.93, rail),
        1.04,
        -1,
        0.115,
        "Returnable cases move from the truck tail to the hall.",
        "37584f",
        "slide",
        -1,
    )
    fence(m, (-156.93, rail), (-148.54, rail), 1.05, 0.113, 2.83, "3e615c", True)
    gate(
        m,
        (-148.54, rail),
        (-146.34, rail),
        1.03,
        -1,
        0.118,
        "Pedestrian gate beside the service door",
        "365854",
        "slide",
        -1,
    )
    masonry(
        m, (-146.34, rail), (-143.46, rail), 1.02, 0.11, True, "785447", 3.06, False, "End of the trolley platform"
    )
    # Screenable waste pen on the downhill end. Two solid returns and a sliding
    # gate put refuse out of sight of the walk to the public corner.
    back = R(-143.51, 131, -133.33, 136.64)
    bevel(m, back, 0.107, "yards", "run", 0.198)
    m.span(R(-143.06, 134.1, -134.01, 136.39), "basalt", 0.112)
    channel(m, (-142.84, 134.27), (-134.07, 134.27), 0.19, 0.12)
    masonry(
        m,
        (-143.39, 131.06),
        (-143.39, 136.71),
        1.91,
        0.107,
        False,
        "7b7669",
        3.07,
        False,
        "Screen the market wash-down from the barrow gate.",
    )
    masonry(m, (-143.39, 136.71), (-138.18, 136.71), 1.91, 0.107, False, "7b7669", 2.77, True)
    gate(
        m,
        (-138.18, 136.71),
        (-135.29, 136.71),
        1.93,
        -1,
        0.106,
        "Gate to the refuse wash-down",
        "434d48",
        "slide",
        -1,
    )
    masonry(m, (-135.29, 136.71), (-133.31, 136.71), 1.91, 0.107, False, "767163", 3.09, False)
    masonry(m, (-133.31, 136.71), (-133.31, 131.05), 1.91, 0.107, False, "767163", 2.84, False)
    for i in range(2):
        for j in range(3 - i):
            tray(m, Basis((0, 0), 0), -163.64 + i * 1.14, 132.14, 0.117 + 0.329 * j, 0.73, "8f5a34", 1.04, False)
    m.declare(apron, "service", "Handcart platform")
    m.declare(back, "service", "Refuse and wash-down")
    # The existing eastern van has its own side access and stays out of the market door line.
    yard = P(
        (-126.94, 108.17),
        (-120.25, 108.17),
        (-117.08, 111.34),
        (-117.08, 133.11),
        (-121.31, 137.34),
        (-126.65, 137.34),
    )
    bevel(m, yard, 0.083, "yards", "setts", 0.28)
    m.span(R(-125.93, 107.89, -123.34, 137.02), "grey", 0.087, theta=math.pi / 2)
    channel(m, (-123.1, 109.53), (-123.1, 133.77), 0.12, 0.101)
    for z in [111.29, 117.11, 122.93, 128.75, 134.57]:
        m.edge([(-121.69, z), (-118.24, z)], 0.083, "faded", 0.094)
    for x in [-121.95, -117.96]:
        m.edge([(x, 111.23), (x, 134.64)], 0.092, "faded", 0.098)
    # A plant trough protects the bay end beside the public pavement.
    bed = mitre(-122.08, 106.89, -117.84, 110.28, 0.51)
    garden(
        m,
        bed,
        [
            (-121.24, 108.04, 0.8, 0.93, "warm"),
            (-120.29, 109.06, 0.74, 1.11, "green"),
            (-118.73, 108.7, 0.73, 0.83, "dark"),
        ],
        0.27,
        0.39,
        0.187,
        129,
    )
    m.route(
        [(-158.1, 136.45), (-158.1, 133.12), (-157.61, 132.63), (-146, 132.63), (-146, 131.16)],
        1.47,
        "resident",
        "Barrows from the tailgate",
    )
    m.route(
        [(-147.46, 135.41), (-147.46, 133.17), (-146, 132.63), (-146, 131.16)], 1.43, "resident", "Staff wicket"
    )
    m.route(
        [(-136.85, 138.1), (-136.85, 135.26), (-140.85, 135.26), (-140.85, 133.99)],
        1.78,
        "resident",
        "Bin collection",
    )
    m.route(
        [(-124.65, 102.35), (-124.65, 135.74), (-126.44, 137.03), (-131.42, 137.03)],
        2.24,
        "public",
        "East service walk",
    )
    m.pin(
        -153.46,
        137.21,
        "Delivery recess",
        "A parallel stop on the five-metre road. The truck can pull out before the lamp post and the old wall.",
    )
    m.pin(
        -158.15,
        134.33,
        "Barrow gate",
        "Cases are unloaded from the tail of the truck. Cross the short platform to the small rear door.",
    )
    m.pin(
        -138.19,
        134.08,
        "Wash-down",
        "The refuse bay has a separate gate. Water and mud stay on this side of the screen.",
    )
