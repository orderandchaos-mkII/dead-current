"""Check soft cover and time identical views through the native renderer."""
import argparse
import csv
import math
from pathlib import Path
import statistics
import subprocess

from presets import PRESETS
from report import MAPS, percentile, write


# Surveyed targets (x, z), approach yaw and distance in metres. Each pair
# includes different openings in the leaves. The edge cases keep awkward
# off-centre views and mixed stands independent of the checks on each species.
# Test all three stances in place.
SIGHTLINES = {
    3: {
        'shrub': [
            (31.206, -256.959, 9.10959, 12), (76.833, 301.358, 3.023527, 12),
            (-152.631, -171.845, 3.372593, 33), (373.571, 355.471, 2.50861, 33),
            (-222.19, -241.407, 5.117922, 56), (-258.795, -211.822, 5.117922, 56),
            (-171.128, -248.027, 6.42147, 78), (42.805, -306.63, 1.51614, 78)],
        'grass': [
            (-234.816, -173.72, 6.88599, 12), (65.684, 333.016, 6.60533, 12),
            (-166.449, -231.812, 2.84814, 33), (47.959, -172.249, 5.117922, 33),
            (23.856, 353.84, 7.91989, 56), (94.553, 335.194, 3.56897, 56),
            (23.856, 353.84, 7.91989, 78), (57.948, 299.521, 6.3863, 78)],
        'thicket': [
            (37.23, 324.474, 1.850329, 12), (42.386, 327.221, 1.501263, 12),
            (-166.692, -264.109, 1.501263, 33), (22.722, 363.265, 0.105, 33),
            (31.802, -266.185, 5.690054, 56), (-156.272, -199.83, 3.595659, 56),
            (51.168, 338.542, 6.03912, 78), (-176.81, -260.636, 0.105, 78)],
        'edge': [
            (22.889, 362.026, 6.98228, 12), (-163.478, -308.802, 5.466988, 12),
            (18.658, -307.959, 4.94907, 33), (73.033, -221.554, 6.76107, 33),
            (44.376, -314.676, 7.48189, 56), (20.046, -308.369, 0.76028, 56),
            (59.077, 343.08, 0.231, 78), (-260.182, -186.779, 1.627264, 78)]},
    4: {
        'shrub': [
            (-364.154, 18.056, 10.91314, 12), (-291.634, -341.296, 2.14968, 12),
            (-364.154, 18.056, 10.91314, 33), (311.231, -342.451, 4.77213, 33),
            (-364.154, 18.056, 10.91314, 56), (-205.28, 392.945, 4.070724, 56),
            (-322.289, 92.06, 4.6253, 78), (355.015, -288.595, 7.46672, 78)],
        'grass': [
            (11.393, -414.91, 6.01833, 12), (134.352, 341.291, 7.70541, 12),
            (-419.632, 61.179, 4.2613, 33), (279.431, -335.616, 6.13653, 33),
            (358.771, -309.883, 5.47732, 56), (-406.156, 56.439, 6.2945, 56),
            (-419.632, 61.179, 4.2613, 78), (328.354, -341.305, 4.76758, 78)],
        'thicket': [
            (-185.662, 239.233, 0.105, 12), (284.071, 305.279, 0.105, 12),
            (245.805, 349.879, 3.944725, 33), (-221.85, 242.173, 0.803132, 33),
            (-335.37, 56.215, 1.850329, 56), (399.357, -269.043, 3.595659, 56),
            (55.822, 372.068, 3.246593, 78), (247.885, 335.228, 1.501263, 78)],
        'edge': [
            (175.165, 16.86, 4.41979, 12), (-78.386, -176.604, 1.627264, 12),
            (-224.889, -186.92, 4.768856, 33), (-215.093, 65.986, 0.580066, 33),
            (294.313, -84.146, 1.627264, 56), (231.912, -346.213, 6.28157, 56),
            (-100.296, -349.052, 4.768856, 78), (-248.303, 148.28, 6.16512, 78)]},
}


# Close, foliage-heavy views. No surface shader swap in the control.
VIEWS = {
    3: [(71.463, 299.545, 1.66, -.231), (46.429, -315.484, 4.15, -.231),
        (35.672, -314.578, 3.32, -.528), (-199.294, -244.392, 4.15, -.528)],
    4: [(230.056, -186.353, 0, -.231), (-242.549, -61.500, 4.15, -.231),
        (301.699, -298.905, 1.66, -.231), (284.523, 14.876, .83, -.231)],
}


def run(build, area, name, mode, inputs, steps):
    cmd = [build/'visibility-survey', str(build/'assets')+'/', str(area), '1280',
           str(PRESETS[name.removesuffix('-1x')]), str(steps), '1', '-', mode, '800']
    if name.endswith('-1x'):
        cmd.append('--no-supersampling')
    cameras = ''.join(' '.join(map(str, row))+'\n' for row in inputs)
    result = subprocess.run(cmd, text=True, capture_output=True, input=cameras)
    if result.returncode:
        raise RuntimeError(result.stderr)
    frames = list(csv.DictReader(result.stdout.splitlines()))
    expected = len(inputs) * (steps or 4)
    if len(frames) != expected+1 or frames[0]['view'] != 'load':
        raise ValueError('Incomplete survey')
    lines = result.stderr.splitlines()
    return lines[0], frames[1:], [line.split(',')[1:] for line in lines if line.startswith('probe,')]


def targets(area):
    for kind, stands in SIGHTLINES[area].items():
        for x, z, yaw, length in stands:
            zoom = {12: 1, 33: 2.5, 56: 4, 78: 6}[length]
            for pose, aim in enumerate([1.04, .78, .44]):
                camera = (x-length*math.sin(yaw), z+length*math.cos(yaw), 0, yaw,
                          math.atan2(aim-1.62, length), zoom, x, z, pose, kind)
                yield kind, length, camera


def cover(build, area, name):
    shots = list(targets(area))
    gpu, _, results = run(build, area, name, 'concealment', [c for _, _, c in shots], 0)
    if len(results) != len(shots):
        raise ValueError('Missing depth comparison')
    rows = []
    for i, (kind, length, camera) in enumerate(shots):
        index, w, h, clear, planted, open_eye, seen = map(int, results[i])
        if name.endswith('-1x') and (w, h) != (1280, 800):
            raise ValueError(f'Expected output resolution on {name}, got {w}x{h}')
        if index != i or clear < 80 or not 0 <= planted <= clear or not 0 <= seen <= open_eye <= 1:
            raise ValueError(f'Check target {area}/{name}/{i}: {results[i]}')
        rows.append(dict(district=MAPS[area], preset=name, gpu=gpu, scene=f'{w}x{h}',
                         target=i, kind=kind, metres=length, zoom=camera[5],
                         pose=('standing', 'crouching', 'prone')[camera[8]],
                         bare_pixels=clear, planted_pixels=planted, visible_pct=round(100*planted/clear, 3),
                         open_eye=open_eye, guard_sight=seen))
    return rows


def cost(build, area, name, steps):
    # Two passes in each direction against the same deterministic gust.
    inputs = [(x, z, 0, yaw, pitch, 1, 0, 0, -1, enabled)
              for x, z, yaw, pitch in VIEWS[area] for enabled in (0, 1, 1, 0)]
    gpu, frames, _ = run(build, area, name, 'plants', inputs, steps)
    base, live, draws, triangles = [], [], [], []
    for start in range(0, len(frames), 4*steps):
        for f in range(steps//10, steps):
            group = [frames[start+n*steps+f] for n in range(4)]
            if [r['view'] for r in group] != ['control', 'planted', 'planted', 'control'] or len({
                    tuple(r[k] for k in ('x', 'z', 'yaw', 'pitch')) for r in group}) != 1:
                raise ValueError('Camera mismatch')
            for a, b in ((group[0], group[1]), (group[3], group[2])):
                base.append(float(a['ms']))
                live.append(float(b['ms']))
                draws.append(int(b['draws'])-int(a['draws']))
                triangles.append(int(b['triangles'])-int(a['triangles']))
    bare, planted = statistics.median(base), statistics.median(live)
    return dict(district=MAPS[area], preset=name, gpu=gpu, pairs=len(base),
                bare_median_ms=round(bare, 2), planted_median_ms=round(planted, 2),
                delta_ms=round(planted-bare, 2), bare_p95_ms=round(percentile(base, 95), 2),
                planted_p95_ms=round(percentile(live, 95), 2),
                extra_draws=statistics.median(draws), extra_triangles=statistics.median(triangles))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=Path('build/raids'))
    parser.add_argument('--presets', nargs='+', choices=[*PRESETS, 'ultra-1x', 'cinematic-1x'],
                        default=list(PRESETS))
    parser.add_argument('--cover', type=Path, help='Save paired target pixel counts to CSV')
    parser.add_argument('--cost', type=Path, help='Time the close views too and save a separate CSV')
    parser.add_argument('--steps', type=int, default=150)
    args = parser.parse_args()
    if args.steps < 60 or (args.cover and args.cost and args.cover.resolve() == args.cost.resolve()):
        parser.error('Use at least 60 frames per pan and separate result files')
    measurements, timings = [], []
    worst = lower_gain = hidden = hidden_from_guard = 0
    for area in MAPS:
        profiles = []
        for name in dict.fromkeys(args.presets):
            rows = cover(args.build, area, name)
            profiles.append(rows)
            measurements.extend(rows)
            if args.cover:
                write(args.cover, measurements)
            if args.cost:
                timings.append(cost(args.build, area, name, args.steps))
                write(args.cost, timings)
                print(timings[-1], flush=True)
        for group in zip(*profiles):
            values = [r['visible_pct'] for r in group]
            worst = max(worst, max(values)-min(values))
            # Keep a tighter guard on a silhouette that disappeared entirely.
            # One subpixel opening can still resolve on a different grid.
            if min(values) == 0 and max(values) > 2:
                raise ValueError(f'Exposed concealed target {MAPS[area]}/{group[0]["target"]}: {values}')
            eye = group[0]
            if any((r['open_eye'], r['guard_sight']) != (eye['open_eye'], eye['guard_sight']) for r in group):
                raise ValueError(f'Guard sight changed by preset at {MAPS[area]}/{eye["target"]}')
            if max(values) == 0:
                hidden += 1
                hidden_from_guard += eye['open_eye']
                if eye['guard_sight']:
                    raise ValueError(f'Guard saw a fully concealed raider at {MAPS[area]}/{eye["target"]}')
            by_tier = {r['preset']: r['visible_pct'] for r in group}
            if 'eco' in by_tier and 'cinematic' in by_tier:
                lower_gain = max(lower_gain, by_tier['eco']-by_tier['cinematic'])
        for kind, pose in [('shrub', 'crouching'), ('grass', 'prone'), ('thicket', 'prone')]:
            for distance in (12, 33, 56, 78):
                for rows in profiles:
                    visible = [r['visible_pct'] for r in rows if r['pose'] == pose and
                               r['kind'] == kind and r['metres'] == distance]
                    if min(visible) > 15:
                        raise ValueError(f'Missing {kind} at {distance} m in {MAPS[area]} on {rows[0]["preset"]}')
        # Broad bushes should leave glimpses of a person even near their
        # centre. Test the distribution rather than one lucky camera angle.
        for rows in profiles:
            def median(pose):
                return statistics.median(r['visible_pct'] for r in rows
                                         if r['kind'] == 'thicket' and r['pose'] == pose)
            if not 0 < median('prone') < median('crouching') < median('standing'):
                raise ValueError(f'Check bush height and openings in {MAPS[area]} on {rows[0]["preset"]}')
    print(f'{len(measurements)} depth comparisons. Largest visible fraction spread {worst:.2f} percentage points.')
    print(f'{hidden} poses hidden at every tested setting.')
    print(f'{hidden_from_guard} of those broke guard sight within recognition range.')
    if 'eco' in args.presets and 'cinematic' in args.presets:
        print(f'Largest gain in visibility from Cinematic to Eco: {lower_gain:.2f} percentage points.')
    # Raster grids differ. A missing stand can cause an abrupt 100-point jump.
    if worst > 8:
        raise ValueError('Inspect cross-preset concealment')


if __name__ == '__main__':
    main()
