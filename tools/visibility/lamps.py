"""Check pole bases and measure road proximity in both built district plans."""
import argparse
import json
import math
from pathlib import Path
from statistics import median

MAPS = Path(__file__).resolve().parents[2] / "design/maps"
# Same horizontal arm length as StreetLamp::OUTREACH in urban_wfc.rs.
ARM = 1.4


def survey(key):
    if key == "H":
        return json.loads((MAPS / "highcross/lighting.json").read_text())
    groups = json.loads((MAPS / "blackpine/freight.json").read_text())
    return [(x, z, angle, kind) for records in groups.values()
            for kind, x, z, angle, *_ in records if kind in ("Light", "Flood")]


def roads(district):
    for road in district["ground"]:
        if road["groundType"] != "road_tarmac":
            continue
        points = road["points"]
        start = 0.
        for a, b in zip(points, points[1:]):
            dx, dz = b["x"] - a["x"], b["z"] - a["z"]
            length = math.hypot(dx, dz)
            if length < .01:
                continue
            yield a["x"], a["z"], dx / length, dz / length, length, road["width"] / 2, start
            start += length


def clearance(pole, road):
    x, z, dx, dz, length, radius, _ = road
    u, v = pole[0] - x, pole[1] - z
    t = min(length, max(0., u * dx + v * dz))
    return math.hypot(u - t * dx, v - t * dz) - radius


def check(directory, key):
    district = json.loads((directory / f"{key}.json").read_text())
    bases, segments = district["streetLamps"], list(roads(district))
    # Match positions rather than relying on an author's JSON group order.
    readings = survey(key)
    by_position = {(round(x, 3), round(z, 3)): math.radians(a) for x, z, a, _ in readings}
    if not segments or len(bases) < 2 or len(bases) != len(readings) or len(by_position) != len(bases):
        raise ValueError(f"{key} needs the latest full district export with unique pole bases")
    heads, distances, offsets = [], [], []
    for i, (x, z) in enumerate(bases):
        angle = by_position.pop((round(x, 3), round(z, 3)), None)
        if angle is None:
            raise ValueError(f"{key} missing or duplicate pole at {x:.3f}, {z:.3f}. Rebuild the district.")
        heads.append((x + ARM * math.sin(angle), z + ARM * math.cos(angle)))
        distances.append(min(math.dist((x, z), p) for j, p in enumerate(bases) if j != i))
        offsets.append(min(clearance((x, z), s) for s in segments))

    samples = near = far = 0
    for x, z, dx, dz, length, _, start in segments:
        # Carry the metre grid through bends so a vertex never gets sampled twice.
        for m in range(math.ceil(start), math.ceil(start + length)):
            pt = (x + (m - start) * dx, z + (m - start) * dz)
            distance = min(math.dist(pt, p) for p in heads)
            samples += 1
            near += distance <= 15
            far += distance > 30
    floods = sum(kind in ("Apron", "Flood") for _, _, _, kind in readings)
    print(f"{key}   {len(heads)} poles including {floods} floods   "
          f"nearest neighbour {median(distances):.1f} m median, {min(distances):.2f} m minimum")
    print(f"    {samples:,} centreline samples   {near / samples:.1%} within 15 m   "
          f"{far:,} over 30 m   closest road edge {min(offsets):.3f} m")
    intrusions = [(pos, gap) for pos, gap in zip(bases, offsets) if gap < -.05]
    for (x, z), gap in intrusions:
        print(f"    Pole at {x:.2f}, {z:.2f} extends {-gap:.2f} m inside the road")
    return len(intrusions)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--districts", type=Path, default=Path("build/raids/districts"))
    args = parser.parse_args()
    if sum(check(args.districts, key) for key in ("H", "P")):
        raise SystemExit("Check the poles inside tarmac before exporting.")
