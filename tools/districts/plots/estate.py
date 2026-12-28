import math

from blockart import Basis, P, R, bollard, channel, grass, manhole, seat, shrub
from boundaries import breach, fence, gate, masonry
from shapely import LineString
from vehicles import pathwash, reserve


def spine_wash(m):
    q = m.q
    axles = pathwash()
    envelope = reserve(m, axles, "Utility van", 2.01, 3.58, 1.07)
    lane = LineString(axles)
    road = (lane.buffer(2.05, cap_style=2, quad_segs=7) | envelope.buffer(0.41, quad_segs=5)).simplify(0.029)
    road = road.buffer(0.26).buffer(-0.26).simplify(0.025) - q.street
    # The traffic strip is an existing northern stub extended to the east street.
    # Handcarts may reach its west side, the axial footway never becomes a carriageway.
    m.span(road.buffer(0.31, join_style=2) - q.street, "mortar", 0.064)
    m.span(road, "lane", 0.071)
    m.span(road - road.buffer(-0.162), "run", 0.073)
    shoulder = R(-150.57, -324.07, -144.51, -318.43)
    m.span(shoulder, "basalt", 0.068)
    m.span(R(-153.85, -322.84, -149.71, -319.83), "flag", 0.073)
    m.declare(road, "service", "One-way utility lane")
    # Square corners for the pedestrian crossings and a wider mouth only on the bends.
    for p, t in [((-142.54, -330.4), math.pi / 2), ((-126.42, -313.11), 0)]:
        frame = Basis(p, t)
        for side in [-1, 1]:
            m.edge([frame(-0.81, side * 0.43), frame(0.0, 0), frame(-0.81, -side * 0.43)], 0.088, "faded", 0.08)
    for x in [-137.43, -135.87, -132.74, -129.56, -123.21, -120.03]:
        m.edge([(x, -311.37), (x + 0.78, -311.37)], 0.07, "faded", 0.085)
    channel(m, (-135.61, -311.19), (-121.76, -311.19), 0.124, 0.081)
    channel(m, (-144.49, -337.72), (-144.49, -321.07), 0.148, 0.087)
    manhole(m, (-140.61, -316.39), 0.315, 0.089)
    manhole(m, (-124.57, -312.66), 0.251, 0.089)
    m.span(R(-150.41, -323.27, -148.4, -318.66), "setts", 0.083)
    # Stopping space beside the refuse store and hardstand. Sight lines out
    # from behind the transformer clear before the bend, with no door on the running lane.
    for z in [-323.97, -318.53]:
        bollard(m, (-148.27, z), 0.845, 0.084, "934730")
    # A kerb lane to the east two shops. Neither shop is part of the laundry garden.
    shoulder = R(-125.55, -316.9, -122.96, -280.12)
    m.span(shoulder, "grey", 0.063, theta=math.pi / 2)
    m.span(R(-125.55, -315.31, -122.94, -310.74), "setts", 0.077)
    for z in [-312.07, -313.13, -314.2]:
        m.edge([(-125.17, z), (-123.33, z)], 0.37, "faded", 0.085)
    m.span(R(-124.5, -294.13, -117.71, -291.07), "flag", 0.077)
    m.span(R(-121.69, -298.46, -117.7, -288.37), "basalt", 0.072)
    m.span(R(-125.56, -345.75, -123.11, -316.52), "grey", 0.064)
    m.span(R(-124.91, -346.79, -121.19, -344.11), "flag", 0.078)
    m.span(R(-123.92, -347.65, -121.33, -339.77), "basalt", 0.069)
    m.span(R(-123.7, -337.8, -121.57, -321.82), "loam", 0.067)
    m.span(R(-123.21, -304.83, -121.6, -294.59), "grass", 0.069)
    for z in [-334.92, -332.57, -330.1, -326.7, -323.03, -303, -301, -298.62, -296.38]:
        shrub(m, (-122.32, z), 0.68, 0.93 + m.random.uniform(-0.13, 0.12), 0.058, "dark")
    m.route(
        [(-118.16, -292.48), (-124.24, -292.48), (-124.24, -345.51), (-121.65, -345.51)],
        2.23,
        "resident",
        "Shop doors via rear lane",
    )
    m.pin(
        -142.51,
        -321.38,
        "Utility lane",
        "Follow the existing northern spur around the tower base and out onto the east street. The van can leave forwards.",
    )


def utility(m):
    # Washhouse to tower 12. Three bays of the old yard wall have come down.
    m.span(R(-174.61, -329.92, -147.04, -323.58), "yards", 0.067)
    m.span(R(-172.89, -329.92, -146.99, -326.47), "setts", 0.071)
    m.span(R(-173.33, -323.89, -149.88, -317.73), "basalt", 0.067)
    # At the west corner the wall returns onto the actual face of the wash house.
    masonry(m, (-174.44, -322.96), (-174.16, -324.16), 2.09, 0.069, True, "81503d", 3.25, False)
    masonry(m, (-174.16, -324.16), (-171.02, -324.16), 2.09, 0.069, True, "81503d", 3.25, False)
    gate(m, (-171.02, -324.16), (-168.48, -324.16), 1.93, 1, 0.071, "Caretaker’s original yard gate", "3b514f")
    masonry(
        m,
        (-168.48, -324.16),
        (-162.33, -324.16),
        2.09,
        0.069,
        True,
        "81503d",
        3.15,
        True,
        "Screen the back of the electrical cabin",
    )
    opening = breach(
        m,
        (-162.33, -324.16),
        (-153.12, -324.16),
        2.09,
        0.069,
        "The old enclosure has lost three brick bays beside the podium.",
        1,
    )
    masonry(
        m,
        (-153.12, -324.16),
        (-147.08, -324.16),
        2.09,
        0.069,
        True,
        "81503d",
        2.75,
        True,
        "Screen the service lane from the covered pedestrian arcade",
    )
    masonry(m, (-147.08, -324.16), (-147.08, -329.96), 2.09, 0.069, True, "81503d", 3.48, False)
    m.span(R(-173.43, -322.66, -169.41, -317.97), "grey", 0.076)
    m.span(R(-165.62, -322.29, -151.88, -320.03), "grey", 0.078)
    # Tall slats screen the transformer only. The unlocked yard path remains outside the compound.
    fence(
        m,
        (-162.46, -313.99),
        (-162.46, -318.61),
        1.98,
        0.072,
        2.32,
        "564f43",
        False,
        "Separate the transformer from the bin enclosure.",
    )
    fence(m, (-162.46, -318.61), (-155.19, -318.61), 1.98, 0.072, 2.41, "564f43")
    fence(m, (-155.19, -318.61), (-154.65, -317.44), 1.98, 0.072, 2.51, "564f43")
    # Locked and screened access lies on the service side. No gap in the north rail.
    fence(m, (-154.65, -317.44), (-154.65, -314), 1.98, 0.072, 1.72, "564f43")
    fence(m, (-154.65, -314), (-155.27, -313.99), 1.98, 0.072, 2.51, "564f43")
    fence(m, (-162.46, -313.99), (-160.86, -313.99), 1.98, 0.072, 2.51, "564f43")
    # Gate panels for the closed transformer fence, marked by hasps on both leaves.
    for z in [-315.72, -315.48]:
        m.solid(R(-154.73, z - 0.053, -154.54, z + 0.053), "d79841", 1.38, 1.02, 139)
    # Access is at the open side of the bin yard. Staff push bins and trolleys
    # along the clear back apron to the van. The 1.7 m gap is not a vehicle road.
    m.route(
        [(-166.09, -317.87), (-166.09, -321.25), (-162.69, -321.25), (-149.68, -321.25), (-145.08, -321.25)],
        1.97,
        "resident",
        "Bin store to van",
    )
    m.route(
        [(-169.77, -321.25), (-169.77, -325.36), (-157.37, -325.36), opening, (-157.37, -321.19)],
        1.35,
        "resident",
        "Gate and lost wall bays",
    )
    m.route(
        [(-171.25, -312.49), (-170.03, -314.23), (-170.03, -318.21), (-169.77, -321.25), (-166.09, -321.25)],
        1.74,
        "resident",
        "Wash house to bin store",
    )
    m.pin(
        *opening,
        "Lost brick bays",
        "The old wall remains on both sides of a broad break. Cut through to the arcade or use the caretaker’s gate.",
    )
    m.pin(
        -169.77,
        -324.16,
        "Caretaker’s gate",
        "A hanging steel leaf turns back onto a clear patch of service paving.",
    )


def westgarden(m):
    # A gate and a wall turn the unsorted strip between pavement and gable into a small
    # residents' garden. The existing concrete run up to the washhouse is kept in place.
    a = (-181.22, -292.52)
    b = (-181.22, -289.59)
    masonry(m, (-181.22, -293.82), a, 1.16, 0.061, True, "844d3d", 4.12, False)
    gate(m, a, b, 1.13, -1, 0.075, "Garden path gate", "37635a")
    corner = (-185.02, -280.66)
    end = (-170.67, -280.66)
    masonry(m, b, corner, 1.17, 0.064, True, "855442", 3.19, True, "Retain the corner garden above the footway")
    masonry(
        m, corner, end, 1.17, 0.064, True, "855442", 3.6, True, "Low frontage wall. Leave a landing on both sides."
    )
    masonry(m, end, (-170.67, -283.02), 1.17, 0.064, True, "855442", 3.6, False)
    turf = P((-180.94, -289.41), (-184.54, -280.94), (-170.89, -280.94), (-170.89, -289.49))
    frameWalkTower = R(-174.71, -289.76, -170.71, -281.08)
    m.span(turf, "grass", 0.078)
    m.span(frameWalkTower, "setts", 0.084)
    m.span(R(-175.32, -291.48, -172.74, -288.91), "herring", 0.089)
    grass(m, turf - frameWalkTower, 245, 0.73, 0.074)
    for x, z in [
        (-179.68, -288.72),
        (-180.12, -287.31),
        (-181.29, -285.23),
        (-181.69, -284.14),
        (-171.78, -282.33),
    ]:
        shrub(m, (x, z), 0.69, 0.78, 0.078, "green")
    seat(m, Basis((-171.88, -285.61), math.pi / 2), 2.21, 0.088, "745337", True)
    seat(m, Basis((-171.88, -288.13), math.pi / 2), 1.82, 0.088, "76523b")
    m.declare(turf, "green", "Side garden")
    m.pin(
        -177.79,
        -280.66,
        "Low garden wall",
        "Solid at crouch height. Keep a strip of open ground on each side, with a proper gate round the corner.",
    )
    # The path from the public street meets the two doors without climbing the wall.
    m.route(
        [(-174.18, -285.11), (-174.18, -291.15), (-178.31, -291.15)], 2.04, "resident", "Garden gate to benches"
    )
