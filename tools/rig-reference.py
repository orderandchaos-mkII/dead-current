#!/usr/bin/env python3
"""Build or inspect the self-contained Dead Current glTF 2.0 animation reference."""
import argparse
import json
import math
import struct
from collections import defaultdict
from math import acos, atan2, cos, pi, radians, sin, sqrt
from pathlib import Path

DEFAULT = Path(__file__).resolve().parents[1] / "art/models/rig/courier-rig.glb"
ZERO, X, Y, Z = (0., 0., 0.), (1., 0., 0.), (0., 1., 0.), (0., 0., 1.)
IDENTITY = (0., 0., 0., 1.)
SIDES = ((1, ".L"), (-1, ".R"))
CLIPS = {"Idle": 96, "Walk": 30, "Crouch": 60, "Search": 84,
         "Run": 24, "Prone": 60, "Crawl": 36, "TurnL": 24, "TurnR": 24}
RATE = 30
HIP = (0., .900, -.068)
SPAN = .186
LEG = .418
ANKLE = .104


def add(a, b):
    return a[0]+b[0], a[1]+b[1], a[2]+b[2]


def sub(a, b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def scale(a, k):
    return a[0]*k, a[1]*k, a[2]*k


def mix(a, b, t):
    return add(a, scale(sub(b, a), t))


def dot(a, b):
    return sum(i*j for i, j in zip(a, b))


def cross(a, b):
    return a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]


def length(a):
    return sqrt(dot(a, a))


def unit(a):
    n = length(a)
    if n < 1e-10:
        raise ValueError("Degenerate direction")
    return tuple(x/n for x in a)


def plane(v, normal):
    return unit(sub(v, scale(normal, dot(v, normal))))


def axis(a, degrees):
    h = radians(degrees) * .5
    return (*scale(a, sin(h)), cos(h))


def inverse(q):
    return -q[0], -q[1], -q[2], q[3]


def compose(a, b):
    return (*add(add(scale(a, b[3]), scale(b, a[3])), cross(a, b)),
            a[3]*b[3] - a[0]*b[0] - a[1]*b[1] - a[2]*b[2])


def rotate(q, v):
    t = scale(cross(q, v), 2.)
    return add(v, add(scale(t, q[3]), cross(q, t)))


def turn(start, end):
    a, b = unit(start), unit(end)
    if dot(a, b) < -.99999999:
        return axis(plane(X if abs(a[0]) < .99 else Z, a), 180)
    return unit((*cross(a, b), 1. + dot(a, b)))


def orient(direction, lateral=X):
    # The joint's local +Y points down its bone. Choose a consistent bone roll.
    d = unit(direction)
    q = turn(Y, d)
    a, b = rotate(q, X), plane(lateral, d)
    angle = atan2(dot(d, cross(a, b)), dot(a, b))
    return unit(compose(axis(d, math.degrees(angle)), q))


def angles(pitch=0., yaw=0., roll=0.):
    return compose(axis(Y, yaw), compose(axis(Z, roll), axis(X, pitch)))


def transform(p, q):
    """Column-major affine matrix, as required by glTF MAT4 accessors."""
    return (*rotate(q, X), 0., *rotate(q, Y), 0., *rotate(q, Z), 0., *p, 1.)


def inverse_bind(p, q):
    r = inverse(q)
    return transform(rotate(r, scale(p, -1)), r)


def bent_leg(hip, foot, side, spread=.13, pole_hint=None):
    d = sub(foot, hip)
    height = LEG**2 - dot(d, d)*.25
    if height < 0:
        raise ValueError("Foot target exceeds leg length")
    pole = plane(pole_hint if pole_hint is not None else (side*spread, 0., 1.), unit(d))
    return add(mix(hip, foot, .5), scale(pole, sqrt(height)))


def arm_frame(side, spread, flex):
    return compose(axis(X, -flex), axis(Z, side*spread))


def skeleton():
    # Coordinates follow Renderer::human in actor space, in metres. Use an A pose
    # instead of the asymmetric, prop-specific forearm pose of a live courier.
    up = unit((0., .516, .034))
    neck = (0., 1.416, -.034)
    points = {
        "Root": ZERO, "Hips": HIP, "Spine": mix(HIP, neck, .23),
        "Chest": mix(HIP, neck, .62), "Neck": neck, "Head": (0., 1.531, -.012),
    }
    parents = {"Root": None, "Hips": "Root", "Spine": "Hips", "Chest": "Spine",
               "Neck": "Chest", "Head": "Neck"}
    tip = {"Head": (0., 1.781, -.012)}
    for side, suffix in SIDES:
        shoulder = add(sub(neck, scale(up, .051)), (side*SPAN, 0., 0.))
        elbow = add(shoulder, rotate(arm_frame(side, 35, 0), (0., -.319, 0.)))
        fore = arm_frame(side, 28, 12)
        wrist = add(elbow, rotate(fore, (0., -.263, 0.)))
        hip = add(HIP, (side*SPAN*.53, 0., 0.))
        foot = (side*SPAN*.74, ANKLE, 0.)
        leg = [("Thigh", hip), ("Shin", bent_leg(hip, foot, side)),
               ("Foot", foot), ("Toe", add(foot, (0., -.064, .123)))]
        arm = [("Clavicle", (side*.041, 1.366, -.037)), ("UpperArm", shoulder),
               ("Forearm", elbow), ("Hand", wrist),
               ("Fingers", add(wrist, rotate(fore, (0., -.094, 0.))))]
        for start, chain in (("Hips", leg), ("Chest", arm)):
            parent = start
            for label, p in chain:
                key = label + suffix
                points[key], parents[key] = p, parent
                parent = key
        points["Thumb"+suffix] = add(wrist, rotate(fore, (-side*.012, -.036, .036)))
        parents["Thumb"+suffix] = "Hand"+suffix
        tip["Thumb"+suffix] = add(wrist, rotate(fore, (-side*.042, -.101, .054)))
        tip["Fingers"+suffix] = add(wrist, rotate(fore, (-side*.012, -.177, .004)))
        tip["Toe"+suffix] = add(foot, (0., -.064, .201))
    # Explicit continuation joints make branch points unambiguous.
    continuation = {"Hips": "Spine", "Chest": "Neck"}
    rest = {}
    for name, p in points.items():
        if name == "Root":
            rest[name] = IDENTITY
            continue
        end = tip.get(name)
        if end is None:
            child = continuation.get(name) or next(k for k in parents if parents[k] == name)
            end = points[child]
        rest[name] = orient(sub(end, p), Z if name.startswith("Clavicle") else X)
    return points, parents, rest, tip


BIND, PARENT, REST, TIP = skeleton()
NAMES = list(BIND)
INDEX = {k: i for i, k in enumerate(NAMES)}


def local(bone, p, q):
    parent = PARENT[bone]
    if not parent:
        return p[bone], q[bone]
    r = inverse(q[parent])
    return rotate(r, sub(p[bone], p[parent])), unit(compose(r, q[bone]))


def smooth(t):
    t = max(0., min(1., t))
    return t*t*(3-2*t)


def walk_foot(side, phase):
    # 60% support, 40% swing. The flat part of support tracks backwards at
    # 0.8 m/s in model space. Pivot about the heel on landing and toe on push-off.
    u = max(0., (phase-.6)/.4)
    lift = .102 * 16*u*u*(1-u)*(1-u)
    stride = .19 - .80*phase + .80*smooth(u)
    pitch = (-8*(1-smooth(phase/.12)) + 21*smooth((phase-.45)/.15)
             - 29*smooth(u))
    angle = axis(X, pitch)
    pivot = (0., -ANKLE, .204 if pitch >= 0 else -.092)
    contact = (side*SPAN*.74, ANKLE+lift, stride)
    ankle = add(contact, sub(pivot, rotate(angle, pivot)))
    return ankle, angle, axis(X, pitch - 4*lift/.102)


def run_foot(side, phase):
    # 54% support, 46% swing so one boot always maintains ground contact while
    # delivering deep knee drive, heel strike and strong toe push-off.
    u = max(0., (phase-.54)/.46)
    lift = .158 * 16*u*u*(1-u)*(1-u)
    stride = .24 - .96*phase + .96*smooth(u)
    pitch = (-11*(1-smooth(phase/.11)) + 26*smooth((phase-.38)/.16)
             - 37*smooth(u))
    angle = axis(X, pitch)
    pivot = (0., -ANKLE, .204 if pitch >= 0 else -.092)
    contact = (side*SPAN*.70, ANKLE+lift, stride)
    ankle = add(contact, sub(pivot, rotate(angle, pivot)))
    return ankle, angle, axis(X, pitch - 6*lift/.158)


def turn_foot(side, phase, turn_dir):
    # Arma-style turn-in-place step: alternate planting one boot while lifting
    # and pivoting the other foot cleanly in the turn direction.
    u = max(0., (phase-.54)/.46)
    lift = .074 * 16*u*u*(1-u)*(1-u)
    yaw_deg = turn_dir * (10. * sin(2*pi*phase))
    pitch = 10. * smooth((phase-.42)/.12) - 10. * smooth(u)
    angle = compose(axis(Y, yaw_deg), axis(X, pitch))
    pivot = (0., -ANKLE, .204 if pitch >= 0 else -.092)
    z_step = side * turn_dir * .055 * sin(2*pi*phase)
    x_step = side * (SPAN*.76 + .022 * lift / .074)
    contact = (x_step, ANKLE+lift, z_step)
    ankle = add(contact, sub(pivot, rotate(angle, pivot)))
    return ankle, angle, compose(axis(Y, yaw_deg), axis(X, pitch - 3*lift/.074))


def prone_foot(side, prone, crawl_phase=None):
    # Toe-planted military prone boot: pivots around the sole tip so the toe
    # remains cleanly grounded while legs extend backward and splay outward.
    lift = 0.
    z_crawl = 0.
    x_splay = 0.
    if crawl_phase is not None:
        u = max(0., (crawl_phase-.56)/.44)
        lift = .042 * 16*u*u*(1-u)*(1-u)
        z_crawl = .14 * (.28 - crawl_phase + smooth(u))
        x_splay = .045 * 16*u*u*(1-u)*(1-u)
    pitch = 58. * prone
    yaw_deg = -side * 16. * prone
    angle = compose(axis(Y, yaw_deg), axis(X, pitch))
    pivot = (0., -ANKLE, .204)
    x = side * (SPAN*.74*(1.-prone) + (.175 + x_splay)*prone)
    z = (-1.18 + z_crawl) * prone
    contact = (x, ANKLE + lift, z)
    ankle = add(contact, sub(pivot, rotate(angle, pivot)))
    return ankle, angle, compose(axis(Y, yaw_deg), axis(X, pitch * .88))


def pose(clip, t):
    """Bake world-space motion, then return joint-local channels for glTF."""
    phase = 2*pi*t
    idle = float(clip == "Idle")
    walk = float(clip == "Walk")
    run = float(clip == "Run")
    turn_l = float(clip == "TurnL")
    turn_r = float(clip == "TurnR")
    turning = turn_l + turn_r
    turn_dir = 1. if turn_l else (-1. if turn_r else 0.)
    crawl = float(clip == "Crawl")
    # Arma-style staged Stand -> Crouch -> Prone -> Crouch -> Stand curve.
    if clip == "Prone":
        prone_stage = smooth((t-.14)/.22) * smooth(((1.-t)-.14)/.22)
        crouch_stage = smooth(t/.18) * smooth((1.-t)/.18) * (1. - prone_stage)
    else:
        prone_stage = crawl
        crouch_stage = smooth(t/.36)*smooth((1-t)/.36) if clip == "Crouch" else 0.
    crouch = crouch_stage
    prone = prone_stage
    search = smooth(t/.28)*smooth((1-t)/.26) if clip == "Search" else 0.
    sweep = search*sin(phase*2)
    wind = idle*sin(phase)
    sway = (walk + 1.35*run)*sin(phase)
    twist = (walk + 1.65*run)*cos(phase)
    crawl_sway = crawl*sin(phase)
    crawl_surge = crawl*cos(phase)
    turn_twist = turn_dir * (18. * sin(phase))
    p, delta = {"Root": ZERO}, {"Root": IDENTITY}
    hip_x = .013*wind + .024*sway + .02*sweep - .038*crawl_sway + .018*turning*sin(phase)
    hip_y = (.900 + .004*wind - walk*(.018 + .012*cos(2*phase))
             - run*(.048 + .026*cos(2*phase)) - .447*crouch - .209*search
             - .636*prone + .014*crawl*abs(sin(phase)) - .032*turning)
    hip_z = (-.068 - .227*crouch - .131*search - .046*run
             - .562*prone + .028*crawl_surge)
    p["Hips"] = (hip_x, hip_y, hip_z)
    delta["Hips"] = angles(24*crouch + 17*search + 8*run + 72*prone,
                           -5*twist + 8*crawl_sway + .35*turn_twist,
                           1.8*sway + .7*wind - 5*crawl_sway)
    delta["Spine"] = angles(1.2*wind + 4*walk + 15*run + 36*crouch + 34*search + 74*prone,
                            2*twist + 4*sweep - 6*crawl_sway + .72*turn_twist,
                            -1.5*run*sin(phase) + 4*crawl_sway)
    delta["Chest"] = angles(1.7*wind + 5*walk + 18*run + 42*crouch + 48*search + 64*prone,
                            7*twist + 1.4*wind + 11*sweep - 9*crawl_sway + 1.15*turn_twist,
                            -2*sway + 5*crawl_sway)
    delta["Neck"] = angles(18*crouch + 39*search + .7*wind + 8*run + 34*prone,
                           5*sweep + 1.35*turn_twist)
    delta["Head"] = angles(-.7*wind + 8*crouch + 31*search + 2*run + 8*prone,
                           4*wind + 15*sweep + 1.55*turn_twist, -.7*wind)

    def place(name):
        parent = PARENT[name]
        return add(p[parent], rotate(delta[parent], sub(BIND[name], BIND[parent])))

    for name in ("Spine", "Chest", "Neck", "Head"):
        p[name] = place(name)
    for side, suffix in SIDES:
        thigh, shin, foot, toe = (k+suffix for k in ("Thigh", "Shin", "Foot", "Toe"))
        p[thigh] = place(thigh)
        foot_phase = (t + (0 if side==1 else .5)) % 1
        if walk:
            p[foot], delta[foot], delta[toe] = walk_foot(side, foot_phase)
        elif run:
            p[foot], delta[foot], delta[toe] = run_foot(side, foot_phase)
        elif turning:
            p[foot], delta[foot], delta[toe] = turn_foot(side, foot_phase, turn_dir)
        elif prone > .001:
            p[foot], delta[foot], delta[toe] = prone_foot(side, prone, foot_phase if crawl else None)
        else:
            p[foot], delta[foot], delta[toe] = BIND[foot], IDENTITY, IDENTITY
        if prone > .05:
            # Blend knee pole smoothly from forward (+Z) when upright to outward (+X) when prone.
            c_lift = .10*max(0., sin(2*pi*foot_phase)) if crawl else 0.
            pole_hint = (side*(.13 + .33*crouch + .98*prone), (.12 + c_lift)*prone, 1. - .82*prone)
            p[shin] = bent_leg(p[thigh], p[foot], side, pole_hint=pole_hint)
        else:
            p[shin] = bent_leg(p[thigh], p[foot], side, .13 + .33*crouch + .13*search + .05*turning)
        for k, child in ((thigh, shin), (shin, foot)):
            delta[k] = turn(sub(BIND[child], BIND[k]), sub(p[child], p[k]))
        p[toe] = place(toe)

        clav, upper, fore, hand, fingers, thumb = (k+suffix for k in
            ("Clavicle", "UpperArm", "Forearm", "Hand", "Fingers", "Thumb"))
        crawl_arm = side*crawl*cos(phase)
        delta[clav] = compose(delta["Chest"], angles(yaw=-side*6*search + 12*crawl_arm, roll=side*(wind+.8*sway)))
        swing = -side*(walk + 2.15*run)*cos(phase-.25)
        reach = search*(1 + side*.36*sin(phase*3))
        prone_brace = 4.*prone*(1.-prone) if side == 1 else 0.
        pitch = (-5 + 19*swing - 8*run + 1.8*wind + 27*crouch + 34*reach
                 + 76*prone + 16*crawl_arm + 14*prone_brace)
        flex = (16 + 18*swing + 34*run + 2.2*wind + 64*crouch + 48*search - side*10*sweep
                + 96*prone + 12*crawl_arm - 10*prone_brace + 14*turning)
        spread = 13 + 1.5*wind + 8*crouch + 6*search + 4*run + 42*prone - 26*crawl_arm
        # Arms swing opposite the leading leg. Search alternates two reaches.
        delta[upper] = compose(arm_frame(side, spread, pitch), inverse(arm_frame(side,35,0)))
        rest_fore = inverse(arm_frame(side,28,12))
        delta[fore] = compose(arm_frame(side, 2-9*crouch-18*search-18*prone, flex), rest_fore)
        palm = arm_frame(side, -2-8*crouch-12*search-12*prone, flex-10-15*search-6*prone)
        delta[hand] = compose(palm, rest_fore)
        curl = 14 + 5*walk + 16*run + 7*crouch + search*(9+side*9*cos(phase*3)) + 8*prone
        delta[fingers] = compose(compose(palm,axis(Z,-side*curl)),rest_fore)
        delta[thumb] = compose(compose(palm,axis(Z,-side*curl*.4)),rest_fore)
        for name in (clav, upper, fore, hand, fingers, thumb):
            p[name] = place(name)
    q = {k: unit(compose(delta[k], REST[k])) for k in NAMES}
    return {k: local(k,p,q) for k in NAMES}


# Deliberately separate sewn layers and fittings, but shared ring vertices across
# each bend. A material per finish makes the mannequin easy to recolour in Blender.
SWATCHES = {
    "Oilskin": "237478", "Storm flap": "348e8b", "Indigo": "333b5c",
    "Rubber": "192331", "Sole": "10151f", "Webbing": "304458",
    "Canvas": "a5764d", "Enamel": "d9ccb2", "Glass": "14354a",
    "Signal": "f04a7b", "Dial": "77f6cf", "Nickel": "91a0a4",
}
BEVEL = ((1., -.65), (1., .65), (.65, 1.), (-.65, 1.), (-1., .65),
         (-1., -.65), (-.65, -1.), (.65, -1.))


def circle(n):
    return [(cos(i*2*pi/n), sin(i*2*pi/n)) for i in range(n)]


def influences(w):
    if isinstance(w, str):
        return ((INDEX[w], 1.),)
    a, b, t = w
    return tuple((INDEX[k], v) for k, v in ((a, 1.-t), (b, t)) if v > 0.)


class Part:
    def __init__(self):
        self.position, self.normal, self.weights, self.indices = [], [], [], []

    def vertex(self, point, weight):
        self.position.append(point)
        self.normal.append(ZERO)
        self.weights.append(influences(weight(point) if callable(weight) else weight))
        return len(self.position)-1

    def tri(self, a, b, c):
        p = self.position
        normal = unit(cross(sub(p[b], p[a]), sub(p[c], p[a])))
        for i in (a, b, c):
            self.normal[i] = add(self.normal[i], normal)
            self.indices.append(i)

    def quad(self, a, b, c, d):
        self.tri(a, b, c)
        self.tri(c, d, a)


def mannequin():
    parts = defaultdict(Part)

    def loft(material, rows, profile=BEVEL, lateral=X, direction=None):
        part = parts[material]
        rings = []
        for i, (origin, width, depth, weight) in enumerate(rows):
            tangent = direction or unit(sub(rows[min(i+1, len(rows)-1)][0], rows[max(i-1, 0)][0]))
            across = plane(lateral, tangent)
            along = cross(tangent, across)
            ring = [part.vertex(add(origin, add(scale(across, width*x), scale(along, depth*z))), weight)
                    for x,z in profile]
            if rings:
                last = rings[-1]
                for j in range(len(profile)):
                    part.quad(last[j-1], last[j], ring[j], ring[j-1])
            rings.append(ring)
        for i in (0, -1):
            centre = part.vertex(rows[i][0], rows[i][3])
            ring = rings[i] if i == -1 else rings[i][::-1]
            for j in range(len(profile)):
                part.tri(centre, ring[j-1], ring[j])

    def section(material, a, b, r0, r1, bone, depth=1., lateral=X, profile=BEVEL):
        loft(material, [(a, r0, r0*depth, bone), (b, r1, r1*depth, bone)], profile, lateral)

    def block(material, p, radii, weight, q=IDENTITY):
        part = parts[material]
        axes = [scale(rotate(q, axis), size) for axis, size in zip((X,Y,Z), radii)]
        for i in range(3):
            for sign in (-1, 1):
                c = add(p, scale(axes[i], sign))
                a, b = axes[(i+1)%3], scale(axes[(i+2)%3], sign)
                points = [add(c, add(scale(a, x), scale(b, y))) for x,y in ((-1,-1),(1,-1),(1,1),(-1,1))]
                part.quad(*(part.vertex(v, weight) for v in points))

    def body(material, bone, rings, profile=None):
        loft(material, [((0., y, z), w, d, bone) for y,z,w,d in rings], profile or circle(12), direction=Y)

    # Jacket, hip yoke, radio straps, high collar and ribbed neck gaiter.
    waist = ("Hips", "Spine", .22)
    ribs = ("Spine", "Chest", .68)
    loft("Oilskin", [
        ((0., .823, -.069), .172, .119, "Hips"),
        ((0., .895, -.068), .188, .126, "Hips"),
        ((0., .964, -.063), .164, .118, waist),
        ((0., 1.039, -.059), .161, .127, ("Hips","Spine",.82)),
        ((0., 1.126, -.058), .176, .128, ("Spine","Chest",.16)),
        ((0., 1.214, -.048), .191, .137, ribs),
        ((0., 1.313, -.041), .204, .13, "Chest"),
        ((0., 1.374, -.036), .176, .106, "Chest"),
        ((0., 1.412, -.034), .097, .081, "Chest")], circle(12), direction=Y)
    body("Rubber", waist, [(.914,-.066,.187,.139), (.978,-.061,.18,.134)])
    block("Nickel", (0., .946, .078), (.048,.026,.009), waist)
    block("Rubber", (0., .946, .089), (.032,.014,.005), waist)
    body("Rubber", ("Neck","Head",.45), [(1.38,-.034,.084,.087),(1.54,-.012,.084,.085)])
    body("Storm flap", ("Chest","Neck",.27),
         [(1.335,-.042,.144,.137),(1.402,-.053,.161,.148),(1.484,-.060,.139,.123)])
    body("Webbing", ("Chest","Neck",.27), [(1.465,-.06,.15,.132),(1.489,-.06,.142,.126)])
    loft("Rubber", [((0.,.977,.061),.011,.012,waist), ((0.,1.099,.07),.012,.009,"Spine"),
                    ((0.,1.224,.09),.012,.01,ribs), ((0.,1.395,.087),.013,.012,"Chest")])
    block("Nickel", (0.,1.321,.105), (.009,.018,.004), "Chest")
    for side, suffix in SIDES:
        # Canvas side pouches sit on the waist instead of floating with the legs.
        centre = (.111*side,.939,.052)
        q = axis(Y, side*27)
        block("Canvas", centre, (.052,.059,.037), waist, q)
        block("Enamel", add(centre,rotate(q,(0.,.034,.039))), (.053,.018,.004), waist, q)
        block("Rubber", add(centre,rotate(q,(0.,-.005,.044))), (.012,.028,.004), waist, q)
        loft("Webbing", [((.119*side,.96,.035),.023,.012,waist),
                         ((.107*side,1.12,.049),.023,.015,"Spine"),
                         ((.098*side,1.235,.079),.026,.015,ribs),
                         ((.119*side,1.354,.059),.027,.019,"Chest"),
                         ((.121*side,1.399,-.04),.026,.02,"Chest"),
                         ((.115*side,1.349,-.143),.026,.017,"Chest"),
                         ((.103*side,1.208,-.16),.024,.016,ribs),
                         ((.112*side,.96,-.166),.024,.019,waist)])
        block("Nickel", (side*.107,1.146,.073), (.026,.021,.008), ribs)
        block("Rubber", (side*.107,1.146,.082), (.017,.01,.004), ribs)
    block("Rubber", (-.087,1.264,.105), (.05,.071,.021), "Chest")
    block("Dial", (-.087,1.292,.128), (.035,.013,.004), "Chest")
    for j in range(3):
        block("Nickel", (-.087,1.233+j*.011,.128), (.028,.002,.003), "Chest")
    block("Enamel", (.099,1.259,.102), (.047,.024,.006), "Chest")
    block("Signal", (.098,1.259,.109), (.034,.009,.003), "Chest")

    # Compact soft hood under a chipped pale shell, smoked lens and two cheek filters.
    body("Rubber","Head",[(1.483,-.006,.077,.072),(1.522,-.011,.101,.11),
                           (1.588,-.021,.124,.131),(1.685,-.024,.127,.126),
                           (1.730,-.028,.091,.095)])
    body("Enamel","Head",[(1.652,-.016,.134,.143),(1.696,-.022,.132,.136),
                           (1.752,-.029,.102,.103),(1.781,-.033,.048,.056)])
    body("Webbing","Head",[(1.648,-.012,.14,.155),(1.668,-.015,.138,.153)])
    body("Glass","Head",[(1.58,.093,.081,.036),(1.599,.092,.11,.047),
                          (1.647,.092,.115,.046)], BEVEL)
    block("Dial", (0.,1.622,.140), (.069,.005,.003), "Head")
    block("Signal", (.091,1.625,.136), (.009,.013,.003), "Head",axis(Y,23))
    body("Webbing","Head",[(1.479,.077,.048,.047),(1.536,.083,.073,.062),
                            (1.588,.095,.054,.046)], BEVEL)
    for j in range(3):
        block("Rubber", (0.,1.518+j*.013,.146), (.032,.003,.006), "Head")
    for side,_ in SIDES:
        section("Rubber", (.063*side,1.529,.075), (.081*side,1.536,.132),
                .034,.033,"Head",profile=circle(8))
        section("Nickel", (.081*side,1.536,.132), (.083*side,1.537,.14),
                .027,.026,"Head",profile=circle(8))
        section("Webbing", (.102*side,1.596,-.019), (.141*side,1.596,-.019),
                .061,.055,"Head",lateral=Y)
        section("Canvas", (.14*side,1.596,-.019), (.149*side,1.596,-.019),
                .037,.034,"Head",lateral=Y)

    for side, suffix in SIDES:
        thigh, shin, foot, toe = (k+suffix for k in ("Thigh", "Shin", "Foot", "Toe"))
        socket, knee, ankle = (BIND[k] for k in (thigh, shin, foot))
        upper_leg = lambda t: mix(socket,knee,t)
        lower_leg = lambda t: mix(knee,ankle,t)
        loft("Indigo", [
            (upper_leg(-.08), .093,.099, ("Hips",thigh,.4)),
            (upper_leg(.13), .102,.111, ("Hips",thigh,.87)),
            (upper_leg(.46), .102,.113, thigh),
            (upper_leg(.72), .089,.091, thigh),
            (upper_leg(.88), .092,.086, (thigh,shin,.08)),
            (knee,.086,.083, (thigh,shin,.50)),
            (lower_leg(.13),.079,.078,(thigh,shin,.9)),
            (lower_leg(.28),.082,.079,shin),
            (lower_leg(.58),.067,.068,shin)])
        pocket = add(upper_leg(.42), (.094*side, .0, -.014))
        block("Webbing", pocket, (.019,.077,.063), thigh,axis(X,-18))
        block("Canvas", add(pocket,(side*.018,.039,-.013)),(.008,.023,.067),thigh,axis(X,-18))
        # The floating knee cap is carried by both bones at the crease.
        guard = add(knee,(0.,0.,.068))
        section("Rubber",sub(guard,(0.,.075,0.)),add(guard,(0.,.07,0.)),
                .073,.079,(thigh,shin,.52),depth=.43)
        block("Webbing", add(guard,(0.,0.,.031)),(.053,.048,.009),(thigh,shin,.52))
        section("Rubber",lower_leg(.32),ankle,.086,.058,shin)
        section("Webbing",lower_leg(.29),lower_leg(.39),.092,.09,shin)
        section("Webbing",lower_leg(.69),lower_leg(.79),.075,.074,shin)
        block("Nickel", add(lower_leg(.35),(side*.067,0.,.051)),(.019,.014,.011),shin)

        # The continuous sole extends 92 mm behind the ankle and 204 mm forward.
        def boot_weight(p):
            return foot, toe, max(0., min(1., (p[2]-.08)/.06))

        def boot_pos(y,z):
            return ankle[0], y, z

        loft("Sole", [(boot_pos(.0,.056),.076,.148,boot_weight),
                      (boot_pos(.029,.056),.076,.148,boot_weight),
                      (boot_pos(.04,.056),.074,.143,boot_weight)], direction=Y)
        loft("Rubber", [(boot_pos(.032,.056),.071,.144,boot_weight),
                        (boot_pos(.076,.051),.071,.143,boot_weight),
                        (boot_pos(.105,.027),.066,.113,boot_weight),
                        (boot_pos(.162,-.006),.061,.066,foot)],direction=Y)
        for j in range(3):
            block("Nickel",boot_pos(.10+j*.018,.146-j*.023),(.037,.004,.009),foot,axis(X,39))

        clav, upper, fore, hand, fingers, thumb = (k+suffix for k in
            ("Clavicle", "UpperArm", "Forearm", "Hand", "Fingers", "Thumb"))
        shoulder, elbow, wrist = (BIND[k] for k in (upper,fore,hand))
        arm = lambda t: mix(shoulder,elbow,t)
        sleeve = lambda t: mix(elbow,wrist,t)
        loft("Oilskin", [(arm(-.18),.063,.078,(clav,upper,.42)),
                         (arm(.045),.091,.102,(clav,upper,.75)),
                         (arm(.28),.09,.091,upper),
                         (arm(.68),.081,.083,upper),
                         (arm(.88),.071,.072,(upper,fore,.10)),
                         (elbow,.073,.076,(upper,fore,.52)),
                         (sleeve(.14),.07,.074,(upper,fore,.92)),
                         (sleeve(.36),.072,.072,fore),
                         (sleeve(.65),.059,.064,fore),
                         (sleeve(.91),.052,.055,(fore,hand,.15))])
        if side < 0:
            for t in (.34,.52):
                section("Signal",arm(t),arm(t+.093),.093,.091,upper)
        else:
            section("Storm flap",arm(.24),arm(.54),.096,.092,upper)
        section("Webbing",sleeve(.68),sleeve(.9),.066,.058,fore)
        section("Rubber",sleeve(.86),sleeve(1.03),.059,.046,(fore,hand,.35))

        glove = arm_frame(side,28,12)
        def palm(x, y, z):
            return add(wrist, rotate(glove, (side*x,-y,z)))
        loft("Rubber", [(palm(0,0,0),.037,.042,(fore,hand,.7)), (palm(0,.047,0),.032,.048,hand),
                        (palm(0,.096,0),.024,.043,(hand,fingers,.17))])
        block("Webbing",palm(.027,.062,0),(.006,.027,.036),hand,glove)
        for i, reach in enumerate((.064,.08,.087,.077)):
            z = (i-1.5)*.021
            loft("Rubber",[(palm(0,.085,z),.015,.011,(hand,fingers,.32)),
                           (palm(0,.108,z),.014,.010,fingers),
                           (palm(-.005,.094+reach*.66,z),.012,.010,fingers),
                           (palm(-.015,.094+reach,z),.009,.008,fingers)],circle(6))
        loft("Rubber",[(BIND[thumb],.021,.019,(hand,thumb,.45)),
                       (palm(-.031,.069,.057),.016,.016,thumb),
                       (TIP[thumb],.011,.012,thumb)],circle(7))
    return parts


COMPONENTS = {5121: "B", 5123: "H", 5126: "f"}
CHANNELS = {"SCALAR": 1, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def linear(hexrgb):
    def decode(v):
        c = v/255.
        return c/12.92 if c <= .04045 else ((c+.055)/1.055)**2.4
    return [decode(x) for x in bytes.fromhex(hexrgb)]


def generate():
    blob = bytearray()
    views, accessors = [], []

    def accessor(rows, kind, component=5126, target=None, bounds=False):
        rows = list(rows)
        fmt = struct.Struct("<" + COMPONENTS[component]*CHANNELS[kind])
        data = b"".join(fmt.pack(*r) for r in rows)
        view = {"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)}
        if target:
            view["target"] = target
        a = {"bufferView": len(views), "componentType": component, "count": len(rows), "type": kind}
        if bounds:
            columns = list(zip(*fmt.iter_unpack(data)))
            a.update(min=list(map(min, columns)), max=list(map(max, columns)))
        views.append(view)
        accessors.append(a)
        blob.extend(data)
        blob.extend(b"\x00"*((-len(blob)) % 4))
        return len(accessors)-1

    nodes = []
    for k in NAMES:
        p, q = local(k, BIND, REST)
        node = {"name": k, "translation": p, "rotation": q}
        children = [INDEX[n] for n in NAMES if PARENT[n] == k]
        if children:
            node["children"] = children
        nodes.append(node)
    nodes.append({"name": "Courier", "mesh": 0, "skin": 0})
    inverse_matrices = accessor((inverse_bind(BIND[k], REST[k]) for k in NAMES), "MAT4")
    materials, primitives = [], []
    for name, part in mannequin().items():
        rgb = linear(SWATCHES[name])
        material = {"name": name, "pbrMetallicRoughness": {
            "baseColorFactor": rgb+[1.], "metallicFactor": .55 if name == "Nickel" else 0.,
            "roughnessFactor": .25 if name == "Glass" else .83}}
        if name in ("Signal","Dial"):
            material["emissiveFactor"] = scale(rgb, .45 if name == "Dial" else .19)
        materials.append(material)
        joint_ids = [[i for i,v in w]+[0]*(4-len(w)) for w in part.weights]
        weights = [[v for i,v in w]+[0.]*(4-len(w)) for w in part.weights]
        attrs = {"POSITION": accessor(part.position, "VEC3", target=34962, bounds=True),
                 "NORMAL": accessor(map(unit,part.normal), "VEC3", target=34962),
                 "JOINTS_0": accessor(joint_ids, "VEC4", 5121, 34962),
                 "WEIGHTS_0": accessor(weights, "VEC4", target=34962)}
        indices = accessor(((i,) for i in part.indices), "SCALAR", 5123, 34963)
        primitives.append({"attributes": attrs, "indices": indices, "material": len(materials)-1})

    animations = []
    for clip, frames in CLIPS.items():
        samples = [pose(clip, i/frames) for i in range(frames+1)]
        times = accessor(((i/RATE,) for i in range(frames+1)), "SCALAR", bounds=True)
        samplers, channels = [], []
        for k in NAMES:
            if k == "Root":
                continue
            for path in (("translation","rotation") if k == "Hips" else ("rotation",)):
                values = []
                for sample in samples:
                    value = sample[k][path == "rotation"]
                    # Keep quaternion signs continuous for interpolation on import.
                    if path == "rotation" and values and dot(value, values[-1]) < 0:
                        value = tuple(-v for v in value)
                    values.append(value)
                output = accessor(values, "VEC3" if path == "translation" else "VEC4")
                channels.append({"sampler": len(samplers), "target": {"node":INDEX[k], "path":path}})
                samplers.append({"input":times, "output":output, "interpolation":"LINEAR"})
        animations.append({"name":clip, "samplers":samplers, "channels":channels})

    document = {
        "asset":{"version":"2.0", "generator":"Dead Current / tools/rig-reference.py"},
        "scene":0, "scenes":[{"name":"Courier reference", "nodes":[0,len(NAMES)]}],
        "nodes": nodes, "meshes":[{"name":"Rain suit", "primitives":primitives}],
        "materials":materials, "animations":animations,
        "skins":[{"name":"CourierRig", "joints":list(range(len(NAMES))), "skeleton":0,
                  "inverseBindMatrices":inverse_matrices}],
        "buffers":[{"byteLength":len(blob)}], "bufferViews":views, "accessors":accessors,
    }
    text = json.dumps(document, separators=(",",":"), allow_nan=False).encode()
    text += b" "*((-len(text))%4)
    return (struct.pack("<4sIII4s",b"glTF",2,28+len(text)+len(blob),len(text),b"JSON") + text +
            struct.pack("<I4s",len(blob),b"BIN\x00") + blob)


# Read the encoded float32 data back. The verifier uses explicit column-major
# matrices instead of the generator's quaternion hierarchy and pose functions.
def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def unpack(data):
    magic, version, size, n, kind = struct.unpack_from("<4sIII4s", data)
    require((magic, version, size, kind) == (b"glTF", 2, len(data), b"JSON") and n % 4 == 0,
            "Invalid GLB header")
    doc = json.loads(data[20:20+n])
    length, kind = struct.unpack_from("<I4s", data, 20+n)
    binary = memoryview(data)[28+n:]
    require(kind == b"BIN\x00" and length == len(binary) == doc["buffers"][0]["byteLength"]
            and length % 4 == 0, "Incorrect binary chunk size")
    require(doc["asset"]["version"] == "2.0" and len(doc["buffers"]) == 1, "Unexpected glTF profile")
    arrays = []
    for a in doc["accessors"]:
        v = doc["bufferViews"][a["bufferView"]]
        fmt = struct.Struct("<" + COMPONENTS[a["componentType"]]*CHANNELS[a["type"]])
        start, end = v["byteOffset"], v["byteOffset"]+v["byteLength"]
        require(v["buffer"] == 0 and start % 4 == 0 and 0 <= start < end <= length and
                end-start == fmt.size*a["count"], "Misaligned or truncated accessor")
        values = list(fmt.iter_unpack(binary[start:end]))
        require(all(math.isfinite(x) for row in values for x in row), "Non-finite accessor")
        if "min" in a:
            cols = list(zip(*values))
            require(a["min"] == list(map(min,cols)) and a["max"] == list(map(max,cols)),
                    "Stored bounds disagree with encoded data")
        arrays.append(values)
    return doc, arrays


def matrix(t, q):
    x,y,z,w = q
    require(abs(dot(q,q)-1.) < .00001, "Non-unit joint rotation")
    return (1-2*y*y-2*z*z, 2*(x*y+z*w), 2*(x*z-y*w), 0.,
            2*(x*y-z*w), 1-2*x*x-2*z*z, 2*(y*z+x*w), 0.,
            2*(x*z+y*w), 2*(y*z-x*w), 1-2*x*x-2*y*y, 0.,
            *t, 1.)


def multiply(a,b):
    return tuple(a[i]*b[j]+a[i+4]*b[j+1]+a[i+8]*b[j+2]+a[i+12]*b[j+3]
                 for j in (0,4,8,12) for i in range(4))


def point(m,p):
    x,y,z = p
    return (m[0]*x+m[4]*y+m[8]*z+m[12],
            m[1]*x+m[5]*y+m[9]*z+m[13],
            m[2]*x+m[6]*y+m[10]*z+m[14])


def deform(matrices, vertex):
    pos, weights = vertex
    p = ZERO
    for joint, w in weights:
        p = add(p,scale(point(matrices[joint],pos),w))
    return p


def inspect_mesh(doc, arrays):
    vertices, triangles, blended, used = [], 0, 0, set()
    soles, visor = [[],[]], []
    for prim in doc["meshes"][0]["primitives"]:
        material = doc["materials"][prim["material"]]["name"]
        attrs = prim["attributes"]
        pos, normals, joints, weights = [arrays[attrs[k]] for k in
            ("POSITION","NORMAL","JOINTS_0","WEIGHTS_0")]
        require(len(pos) == len(normals) == len(joints) == len(weights), "Attribute length mismatch")
        require(all(abs(length(n)-1.) < 1e-5 for n in normals), "Non-unit vertex normal")
        indices = [i for i, in arrays[prim["indices"]]]
        require(len(indices)%3 == 0 and set(indices) == set(range(len(pos))), "Bad triangle index")
        for i in range(0,len(indices),3):
            corners = indices[i:i+3]
            a,b,c = [pos[j] for j in corners]
            face = cross(sub(b,a),sub(c,a))
            require(length(face) > 1e-9, "Zero area bind triangle")
            require(sum(dot(face,normals[j]) for j in corners) > 0., "Inverted triangle winding")
        triangles += len(indices)//3
        for p, ids, values in zip(pos,joints,weights):
            require(all(0 <= i < len(NAMES) for i in ids) and min(values) >= 0.
                    and abs(sum(values)-1.) < 1e-6, "Invalid skin weights")
            weights_used = [(i,w) for i,w in zip(ids,values) if w > 0.]
            require(len({i for i,w in weights_used}) == len(weights_used), "Repeated skin joint")
            used.update(i for i,w in weights_used)
            blended += len(weights_used)>1
            vertex = p, weights_used
            vertices.append(vertex)
            if material == "Sole" and abs(p[1]) < 1e-6:
                soles[p[0] < 0].append(vertex)
            if material == "Dial" and p[1] > 1.6:
                visor.append(p)
    require(used == set(range(1,len(NAMES))) and blended > 200, "Missing weighted joints or transitions")
    require(min(map(len,soles)) >= 8, "Missing sole contacts")
    require(abs(min(p[1] for p,w in vertices)) < 1e-6 and
            abs(max(p[1] for p,w in vertices)-1.781) < .001, "Rest height or ground plane changed")
    require(visor and all(abs(p[1]-1.62)<.013 and p[2]>.13 for p in visor),
            "Visor must face +Z at eye level")
    print(f"{len(vertices)} vertices, {blended} blended, {triangles} triangles")
    return vertices, soles


def check(data):
    doc, arrays = unpack(data)
    nodes, skin = doc["nodes"], doc["skins"][0]
    ids = skin["joints"]
    require([nodes[i]["name"] for i in ids] == NAMES and ids == list(range(len(NAMES)))
            and skin["skeleton"] == 0, "Joint list changed")
    require(nodes[-1].get("skin") == 0 and nodes[-1].get("mesh") == 0 and
            doc["scenes"][doc["scene"]]["nodes"] == [0,len(ids)], "Unexpected scene roots")
    parent = {}
    for i in ids:
        for c in nodes[i].get("children", []):
            require(c > i and c not in parent, "Joint order or parent conflict")
            parent[c] = i
    for i in ids[1:]:
        require(NAMES[parent[i]] == PARENT[NAMES[i]], "Joint parent mismatch")
    bind_t, bind_q = [nodes[i]["translation"] for i in ids], [nodes[i]["rotation"] for i in ids]
    inv = arrays[skin["inverseBindMatrices"]]
    require(len(ids) == len(inv), "Missing inverse binds")

    def world(t,q):
        result = []
        for i in ids:
            m = matrix(t[i],q[i])
            result.append(multiply(result[parent[i]],m) if i else m)
        return result

    rest = world(bind_t,bind_q)
    identity = matrix(ZERO, IDENTITY)
    bind = [multiply(m,ib) for m,ib in zip(rest,inv)]
    error = max(abs(a-b) for m in bind for a,b in zip(m,identity))
    require(error < 1e-5, "Inverse bind mismatch")
    for i, m in enumerate(rest):
        require(length(sub(m[12:15],BIND[NAMES[i]])) < 1e-6, "Rest-joint location mismatch")
    vertices, soles = inspect_mesh(doc,arrays)
    drift = max(length(sub(v[0],deform(bind,v))) for v in vertices)
    require(drift < .00001, "Vertices move in the bind pose")
    print(f"{len(ids)} joints, inverse-bind max error {error:.2g}, bind drift {drift:.2g} m")
    require([a["name"] for a in doc["animations"]] == list(CLIPS), "Unexpected clip set")
    for anim in doc["animations"]:
        clip = anim["name"]
        frames = CLIPS[clip]
        tracks = {}
        for channel in anim["channels"]:
            sampler = anim["samplers"][channel["sampler"]]
            target = channel["target"]
            times, keys = arrays[sampler["input"]], arrays[sampler["output"]]
            key = target["node"], target["path"]
            require(key not in tracks and sampler.get("interpolation") == "LINEAR" and
                    len(times)==len(keys)==frames+1 and
                    all(abs(s[0]-i/RATE)<1e-5 for i,s in enumerate(times)), f"{clip} timing error")
            if key[1] == "rotation":
                require(all(dot(a,b)>0 for a,b in zip(keys,keys[1:])), f"{clip} rotation discontinuity")
            require(length([a-b for a,b in zip(keys[0],keys[-1])]) < .00001, f"{clip} seam")
            tracks[key] = keys
        require(set(tracks) == {(i,"rotation") for i in ids[1:]} | {(INDEX["Hips"],"translation")},
                f"{clip} channels incomplete")
        heights, eyes, wrist_reach, contact_error = [], [], [], 0.
        for step in range(frames*2+1):
            t, q = bind_t[:], bind_q[:]
            for (node,path),keys in tracks.items():
                k = step//2
                v = keys[k]
                if step%2:
                    v = tuple((a+b)*.5 for a,b in zip(v,keys[k+1]))
                    if path=="rotation":
                        v = unit(v)  # Exact halfway slerp for same-hemisphere keys.
                (q if path=="rotation" else t)[node] = v
            matrices = world(t,q)
            joints = [multiply(m,ib) for m,ib in zip(matrices,inv)]
            soles_y = [min(deform(joints,v)[1] for v in sole) for sole in soles]
            heights.append(soles_y)
            eyes.append(point(joints[INDEX["Head"]], (0.,1.62,0.))[1])
            wrist_reach.append([matrices[INDEX["Hand"+s]][14] for _,s in SIDES])
            contact_error = max(contact_error, abs(min(soles_y)))
            for side,(_,s) in enumerate(SIDES):
                if clip in ("Idle", "Crouch", "Search"):
                    ankle = matrices[INDEX["Foot"+s]][12:15]
                    require(length(sub(ankle,BIND["Foot"+s]))<.001, f"{clip} foot moved")
                elif clip=="Walk":
                    phase = (step/(2*frames)+side*.5)%1.
                    if .12 <= phase <= .45:
                        z = matrices[INDEX["Foot"+s]][14]
                        require(abs(z-(.19-.8*phase))<.001, "Unexpected stance speed")
        contact_limit = .012 if clip in ("Prone", "Crawl") else .002
        require(contact_error < contact_limit, f"{clip} ground contact error {contact_error:.6f} m")
        if clip=="Walk":
            for foot in zip(*heights):
                require(.08 < max(foot) < .14 and min(foot)>-.002, "Walk clearance")
            require(heights[15][1] > .06 and heights[45][0] > .06, "Step phases must alternate")
            for leading, step in enumerate((0,frames)):
                require(wrist_reach[step][leading] < -.1 and wrist_reach[step][1-leading] > .15,
                        "Arms must swing opposite the leading leg")
        elif clip=="Run":
            for foot in zip(*heights):
                require(.13 < max(foot) < .21 and min(foot)>-.003, "Run clearance")
            for leading, step in enumerate((0,frames)):
                require(wrist_reach[step][leading] < -.05 and wrist_reach[step][1-leading] > .20,
                        "Run arms must swing opposite the leading leg")
        elif clip=="Crouch":
            require(abs(min(eyes)-1.04)<.015, "Crouched gaze too high or low")
        elif clip=="Prone":
            require(min(eyes)<.62 and max(eyes)>1.58, "Prone transition range")
        elif clip=="Crawl":
            require(max(eyes)<.68 and min(eyes)>.25, "Crawl eye height")
            require(all(max(w)-min(w)>.14 for w in zip(*wrist_reach)), "Crawl arms must alternate")
        elif clip in ("TurnL", "TurnR"):
            for foot in zip(*heights):
                require(.05 < max(foot) < .12 and min(foot)>-.003, f"{clip} step clearance")
        elif clip=="Idle":
            require(.003 < max(eyes)-min(eyes) < .02 and abs(eyes[0]-1.62)<.001, "Idle pose")
        elif clip=="Search":
            require(all(max(w)>.47 for w in zip(*wrist_reach)), "Both hands must reach out")
        print(f"{clip}  {frames/RATE:.2f} s   eye {min(eyes):.3f} to {max(eyes):.3f} m   "
              f"ground error {1000*contact_error:.3f} mm")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", nargs="?", type=Path, default=DEFAULT)
    parser.add_argument("--check", action="store_true", help="Check the saved GLB without writing files")
    args = parser.parse_args()
    try:
        data = args.file.read_bytes() if args.check else generate()
        check(data)
    except (OSError, ValueError, KeyError, IndexError, struct.error) as error:
        parser.error(f"{args.file} failed verification ({error})")
    if not args.check:
        args.file.parent.mkdir(parents=True,exist_ok=True)
        args.file.write_bytes(data)
    print(f"Verified {args.file}  {len(data):,} bytes")


if __name__ == "__main__":
    main()
