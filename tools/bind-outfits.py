#!/usr/bin/env python3
"""Bind the eight native outfits to the shared human rig, without modifying the rig."""
import argparse
import copy
import json
import math
import os
import runpy
import shlex
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

BASE = Path(__file__).resolve().parents[1]
RIG = BASE / "art/models/rig/courier-rig.glb"
OUT = BASE / "art/models/skinned"
# The same daytime gear as the native LOD fixtures.
CAST = {"courier": (0, 7), "warden": (1, 0), "constable": (1, 16), "marsh-patrol": (1, 32),
        "lamplighter": (3, 5), "mire-runner": (3, 22), "switchback": (3, 36), "linekeeper": (3, 55)}
CHANNELS = {"SCALAR": 1, "VEC3": 3, "VEC4": 4, "MAT4": 16}
FORMATS = {5121: "B", 5123: "H", 5126: "f"}


def dot(a, b):
    return sum(i*j for i, j in zip(a, b))


def sub(a, b):
    return tuple(i-j for i, j in zip(a, b))


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def smooth(x, lo, hi):
    t = min(1., max(0., (x-lo)/(hi-lo)))
    return t*t*(3.-2.*t)


def linear(c):
    c = min(1., max(0., c))
    return c/12.92 if c <= .04045 else ((c+.055)/1.055)**2.4


def load(file):
    data = file.read_bytes()
    magic, version, length, js, k = struct.unpack_from("<4sIII4s", data)
    n, tag = struct.unpack_from("<I4s", data, 20+js)
    if (magic, version, length, k, tag, n) != (b"glTF", 2, len(data), b"JSON", b"BIN\0", len(data)-28-js):
        raise ValueError(f"Malformed GLB {file}")
    return json.loads(data[20:20+js]), data[28+js:]


def read(doc, buf, idx):
    a = doc["accessors"][idx]
    v = doc["bufferViews"][a["bufferView"]]
    fmt = struct.Struct("<" + FORMATS[a["componentType"]]*CHANNELS[a["type"]])
    start = v.get("byteOffset", 0) + a.get("byteOffset", 0)
    step = v.get("byteStride", fmt.size)
    return [fmt.unpack_from(buf, start + i*step) for i in range(a["count"])]


class Rig:
    def __init__(self, file):
        doc, buf = load(file)
        skin, = doc["skins"]
        names = [doc["nodes"][i]["name"] for i in skin["joints"]]
        if len(names) != 26 or names[0] != "Root":
            raise ValueError("Expected the 26-joint Dead Current humanoid")
        self.index = {name: i for i, name in enumerate(names)}
        self.rest = {}
        self.capture = ""
        for name, matrix in zip(names, read(doc, buf, skin["inverseBindMatrices"])):
            # Inverse of the rigid inverse bind. The second column of the
            # resulting rotation points along the corresponding bone.
            p = tuple(-dot(matrix[i:i+3], matrix[12:15]) for i in (0, 4, 8))
            direction = matrix[1:10:4]
            self.rest[name] = p
            self.capture += name + " " + " ".join(map(str, p+direction)) + "\n"
        if self.rest["Hand.L"][0] <= 0 or self.rest["Hand.R"][0] >= 0:
            raise ValueError("Expected glTF +X on the character's left")

        # Preserve original binary samples, hierarchy and inverse binds. Drop
        # every accessor belonging to the reference mannequin.
        old_accessors = doc["accessors"]
        old_views = doc["bufferViews"]
        doc["accessors"], doc["bufferViews"] = [], []
        self.blob = bytearray()
        ids = {}

        def retain(idx):
            if idx not in ids:
                a = old_accessors[idx].copy()
                v = old_views[a["bufferView"]].copy()
                off = v.get("byteOffset", 0)
                v["byteOffset"] = len(self.blob)
                self.blob.extend(buf[off:off+v["byteLength"]])
                self.blob.extend(bytes(-len(self.blob) % 4))
                a["bufferView"] = len(doc["bufferViews"])
                doc["bufferViews"].append(v)
                ids[idx] = len(doc["accessors"])
                doc["accessors"].append(a)
            return ids[idx]

        skin["inverseBindMatrices"] = retain(skin["inverseBindMatrices"])
        for clip in doc["animations"]:
            for sampler in clip["samplers"]:
                for k in ("input", "output"):
                    sampler[k] = retain(sampler[k])
        doc["asset"]["generator"] = "Dead Current / native outfits / tools/bind-outfits.py"
        doc["materials"] = []
        doc["meshes"] = []
        self.doc = doc

    def skin(self, part, side, point):
        """Paint by garment section. Distances are only evaluated on that section's own chain."""
        suffix = ".R" if side > 0 else ".L"
        x, y, z = point
        if part == "Lantern":
            # Sample the poncho once at the top of the hanging strap.
            # All vertices of the casing share the same transform, even
            # when the cloth beneath it folds over a raised knee.
            x, y, z = -.181*side, .96, .234
            part = "Cape"

        def along(a, b):
            start, end = self.rest[a+suffix], self.rest[b+suffix]
            axis = sub(end, start)
            return dot(sub(point, start), axis)/dot(axis, axis)

        def pair(a, b, t):
            return [(a, 1.-t), (b, t)]

        def limb(a, b, t):
            return pair(a+suffix, b+suffix, t)

        def trunk(hip=.90, spine=1.07):
            if y < spine:
                return pair("Hips", "Spine", smooth(y, hip, spine))
            return pair("Spine", "Chest", smooth(y, spine, 1.27))

        if part in ("Pack", "Chest", "Head"):
            weights = [("Chest" if part == "Pack" else part, 1.)]
        elif part == "Belt":
            weights = pair("Hips", "Spine", .14)
        elif part == "Collar":
            weights = pair("Chest", "Neck", .16 + .32*smooth(y, 1.365, 1.512))
        elif part == "Plait":
            weights = pair("Chest", "Head", smooth(y, 1.343, 1.586))
        elif part == "Hose":
            weights = pair("Head", "Chest", smooth(side, .03, .97))
        elif part == "Torso":
            weights = trunk()
        elif part == "Cape":
            # The wide oilskin spans both raised knees. The shin origins
            # track those knees without pulling the front back into the
            # abdomen when the thighs rotate above horizontal in a squat.
            front = smooth(z, -.19, .14)
            lift = smooth(y, 1.65, .25)*(.30+.63*front)*smooth(y, 1.425, 1.18)
            left = smooth(x, -.32, .32)
            weights = [(name, (1.-lift)*w) for name, w in trunk(.72, 1.03)]
            weights.extend([("Shin.L", lift*left), ("Shin.R", lift*(1.-left))])
        elif part == "Hem":
            # Fade the leg influence around the split coat and up into the torso.
            front = smooth(z, -.38, .115)
            t = smooth(y, 1.30, .731)*(.39+.61*front)
            width = .265
            # Keep both halves identical at the centre back. Only the
            # split front follows its own leg across the centre line.
            x -= side*.24*smooth(z, 0., .115)
            knee = smooth(y, .69, .22)*front
            left = smooth(x, -width, width)
            weights = [(name, (1.-t)*w) for name, w in trunk()]
            for sign, frac, label in ((1, left, ".L"), (-1, 1.-left, ".R")):
                # At most one shin and the hips contribute below the knees,
                # leaving room for both thighs at the four-joint limit.
                bend = knee*smooth(sign*x, 0., .17)
                weights.extend([("Thigh"+label, t*frac*(1.-bend)), ("Shin"+label, t*frac*bend)])
        elif part == "Boot":
            weights = limb("Foot", "Toe", smooth(z, .076, .143))
        elif part == "Calf":
            weights = [("Shin"+suffix, 1.)]
        elif part == "Knee":
            weights = limb("Thigh", "Shin", .53)
        elif part in ("Thigh", "Shin"):
            # A single field through the whole trouser keeps coincident rings
            # welded. Projecting each cuff onto its own bone pinches the back
            # of the knee and inverts the fabric in a deep crouch.
            t = .5+(self.rest["Shin"+suffix][1]-y)/.43
            if t <= 0.:
                drop = self.rest["Thigh"+suffix][1]-y
                weights = pair("Hips", "Thigh"+suffix, .42+.58*smooth(drop, -.12, .16))
            elif t >= 1.:
                weights = limb("Shin", "Foot", .43*smooth(along("Shin", "Foot"), .83, 1.))
            else:
                weights = limb("Thigh", "Shin", .5*(t+smooth(t, 0., 1.)))
        elif part == "Pauldron":
            weights = [("UpperArm"+suffix, 1.)]
        elif part in ("Upper", "Sleeve"):
            # One field across both rings avoids a weight discontinuity
            # around the inside of the elbow as the forearm curls up.
            upper = along("UpperArm", "Forearm")
            lower = along("Forearm", "Hand")
            elbow = .5*(upper-1.+lower)
            if elbow < -.5:
                weights = limb("Clavicle", "UpperArm", .8+.2*smooth(upper, -.24, .44))
            elif elbow > .5:
                weights = limb("Forearm", "Hand", .43*smooth(lower, .84, 1.07))
            else:
                weights = limb("UpperArm", "Forearm", smooth(elbow, -.44, .44))
        elif part == "Hand":
            t = along("Hand", "Fingers")
            weights = (limb("Forearm", "Hand", .66+.34*smooth(t, 0., .25)) if t < .5
                       else limb("Hand", "Fingers", .29*smooth(t, .76, 1.05)))
        elif part == "Fingers":
            weights = limb("Hand", "Fingers", .26+.74*smooth(along("Hand", "Fingers"), .89, 1.22))
        elif part == "Thumb":
            weights = limb("Hand", "Thumb", .34+.66*smooth(along("Hand", "Thumb"), .8, 1.55))
        else:
            raise ValueError(f"Unmarked garment {part}")

        pairs = sorted(((self.index[k], w) for k, w in weights if w > .00001), key=lambda p: -p[1])
        if not 1 <= len(pairs) <= 4:
            raise ValueError(f"Invalid weights {pairs}")
        pairs += [(0, 0.)]*(4-len(pairs))
        total = sum(w for i, w in pairs)
        return tuple(i for i, w in pairs), tuple(w/total for i, w in pairs)


def surface(part, emissive, rgb):
    if emissive:
        return "Signal", rgb
    if part in ("Pack", "Belt", "Chest", "Hose"):
        return "Field gear", ()
    if part in ("Boot", "Calf", "Knee", "Shin", "Thigh"):
        return "Legs and boots", ()
    if part in ("Head", "Plait"):
        return "Head", ()
    if part in ("Hand", "Fingers", "Thumb", "Upper", "Sleeve", "Pauldron"):
        return "Sleeves and gloves", ()
    return "Coat", ()


def capture(binary, rig, faction, look):
    text = subprocess.run([binary, str(faction), str(look)], input=rig.capture, text=True,
                          stdout=subprocess.PIPE, check=True).stdout
    parts = {}
    tri = []
    for line in text.splitlines():
        if line.startswith("#"):
            if tri:
                raise ValueError("Section boundary inside triangle")
            _, part, arg = line.split()
            side = float(arg)
            continue
        row = tuple(map(float, line.split()))
        p, n, rgb = row[:3], row[3:6], tuple(map(linear, row[6:9]))
        if not all(map(math.isfinite, row)) or abs(dot(n, n)-1) > .0001:
            raise ValueError(f"Invalid native vertex in {part}")
        # Keep face ink and garment materials on the non-emissive mesh.
        # Splitting a shaded triangle by vertex colour breaks its indices.
        tag = surface(part, (int(row[9]) & 255) in (1, 70, 73, 74, 75, 83), rgb)
        vertices, indices = parts.setdefault(tag, ({}, []))
        v = p, n, rgb, *rig.skin(part, side, p)
        tri.append((vertices.setdefault(v, len(vertices)), p))
        if len(tri) == 3:
            (ia, a), (ib, b), (ic, c) = tri
            norm = cross(sub(b, a), sub(c, a))
            if dot(norm, norm) < 1.e-16:
                raise ValueError(f"Degenerate triangle in {part}")
            if dot(norm, n) < 0:
                ib, ic = ic, ib
            indices.extend((ia, ib, ic))
            tri.clear()
    if tri or not parts:
        raise ValueError("Incomplete mesh")
    return parts


def encode(rig, name, parts):
    doc = copy.deepcopy(rig.doc)
    blob = rig.blob.copy()

    def accessor(rows, kind, component=5126, target=34962, bounds=False):
        rows = list(rows)
        fmt = struct.Struct("<" + FORMATS[component]*CHANNELS[kind])
        raw = b"".join(fmt.pack(*r) for r in rows)
        a = {"bufferView": len(doc["bufferViews"]), "componentType": component,
             "type": kind, "count": len(rows)}
        if bounds:
            xyz = list(zip(*fmt.iter_unpack(raw)))
            a.update(min=list(map(min, xyz)), max=list(map(max, xyz)))
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(raw),
                                   "target": target})
        doc["accessors"].append(a)
        blob.extend(raw)
        blob.extend(bytes(-len(blob) % 4))
        return len(doc["accessors"])-1

    labels = ("POSITION", "NORMAL", "COLOR_0", "JOINTS_0", "WEIGHTS_0")
    prims = []
    for (label, light), (vertices, indices) in parts.items():
        mat = {"name": label, "doubleSided": True,
               "pbrMetallicRoughness": {"metallicFactor": 0., "roughnessFactor": .88}}
        if light:
            mat["name"] += f" {len(prims)}"
            mat["emissiveFactor"] = light
        doc["materials"].append(mat)
        attrs = {label: accessor(col, "VEC4" if i >= 3 else "VEC3", 5121 if i == 3 else 5126,
                                 bounds=i == 0) for i, (label, col) in enumerate(zip(labels, zip(*vertices)))}
        idx = accessor(((i,) for i in indices), "SCALAR", 5123, 34963)
        prims.append({"attributes": attrs, "indices": idx, "material": len(prims)})
    title = name.replace("-", " ").title()
    actor, = [n for n in doc["nodes"] if "mesh" in n]
    actor["name"] = title
    actor["extras"] = {"source": "native-procedural", "bindPose": "A", "faction": CAST[name][0],
                       "look": CAST[name][1]}
    doc["scenes"][0]["name"] = title
    doc["meshes"] = [{"name": title+" outfit", "primitives": prims}]
    doc["buffers"] = [{"byteLength": len(blob)}]
    text = json.dumps(doc, separators=(",", ":"), allow_nan=False).encode()
    text += b" "*(-len(text) % 4)
    return (struct.pack("<4sIII4s", b"glTF", 2, 28+len(text)+len(blob), len(text), b"JSON") +
            text + struct.pack("<I4s", len(blob), b"BIN\0") + blob)


def verify(file, expected, rig):
    """Compare generated data with float tolerance, then audit the saved skin independently."""
    ref = runpy.run_path(str(BASE / "tools/rig-reference.py"))
    doc, rows = ref["unpack"](file.read_bytes())
    target, reference = ref["unpack"](expected)
    # Position bounds depend on platform libm. unpack already checked them against the data.
    first_geometry = len(rig.doc["accessors"])
    for data in (doc, target):
        for a in data["accessors"][first_geometry:]:
            a.pop("min", None)
            a.pop("max", None)
    if doc != target or rows[:first_geometry] != reference[:first_geometry]:
        raise ValueError(f"Stale rig, clips or mesh layout for {file}")
    for stored, fresh in zip(rows[first_geometry:], reference[first_geometry:]):
        if stored != fresh and any(abs(a-b) > 1e-5 for r, s in zip(stored, fresh) for a, b in zip(r, s)):
            raise ValueError(f"Stale outfit geometry for {file}")

    skin, = doc["skins"]
    parent = {child: i for i in skin["joints"] for child in doc["nodes"][i].get("children", [])}
    world, transforms = {}, []
    for i, inv in zip(skin["joints"], rows[skin["inverseBindMatrices"]]):
        node = doc["nodes"][i]
        local = ref["matrix"](node["translation"], node["rotation"])
        world[i] = ref["multiply"](world[parent[i]], local) if i in parent else local
        transforms.append(ref["multiply"](world[i], inv))
    used, blended = set(), 0
    for prim in doc["meshes"][0]["primitives"]:
        attrs = prim["attributes"]
        pos, norm, colours, joints, weights = (rows[attrs[k]] for k in
                                              ("POSITION", "NORMAL", "COLOR_0", "JOINTS_0", "WEIGHTS_0"))
        indices = [i for i, in rows[prim["indices"]]]
        if len(indices) % 3 or set(indices) != set(range(len(pos))):
            raise ValueError(f"Bad primitive indices in {file}")
        for p, n, colour, ids, w in zip(pos, norm, colours, joints, weights):
            if abs(dot(n, n)-1.) > .0001 or min(colour) < 0. or max(colour) > 1.:
                raise ValueError(f"Invalid normal or colour in {file}")
            pairs = [(j, value) for j, value in zip(ids, w) if value > 0.]
            bones = {j for j, value in pairs}
            if len(bones) != len(pairs) or min(w) < 0. or abs(sum(w)-1.) > 1.e-6:
                raise ValueError(f"Invalid skin weights in {file}")
            used.update(bones)
            blended += len(pairs) > 1
            if math.dist(p, ref["deform"](transforms, (p, pairs))) > 1.e-5:
                raise ValueError(f"Bind transforms move the neutral mesh in {file}")
    if used != set(range(1, len(skin["joints"]))) or not blended:
        raise ValueError(f"Incomplete joint coverage in {file}")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--rig", type=Path, default=RIG)
    cli.add_argument("--out", type=Path, default=OUT)
    cli.add_argument("--check", action="store_true", help="compare without writing files")
    args = cli.parse_args()
    rig = Rig(args.rig)
    with tempfile.TemporaryDirectory() as tmp:
        binary = Path(tmp) / "capture"
        sdl = subprocess.check_output(["pkg-config", "--cflags", "sdl3"], text=True)
        # HumanPose also references the vault joints. Keep their real
        # transforms and strip the unused world and simulation entry points.
        strip = (["-Wl,-dead_strip"] if sys.platform == "darwin" else
                 ["-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections"])
        subprocess.run([*shlex.split(os.getenv("CXX", "c++")), "-std=c++17", "-ffp-contract=off",
                        "-I", BASE/"src", *shlex.split(sdl), BASE/"tools/bind-outfits.cpp",
                        BASE/"src/traversal.cpp", *strip, "-o", binary], check=True)
        if not args.check:
            args.out.mkdir(exist_ok=True, parents=True)
        for name, (faction, look) in CAST.items():
            parts = capture(binary, rig, faction, look)
            result = encode(rig, name, parts)
            file = args.out / (name+".glb")
            if args.check:
                verify(file, result, rig)
            else:
                file.write_bytes(result)
            print(file.name, sum(len(s[1])//3 for s in parts.values()), "triangles,", len(result), "bytes")


if __name__ == "__main__":
    main()
