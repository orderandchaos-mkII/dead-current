"""Measure the Studio's cached East Anglian OSM samples without a network or GIS packages.

Prints aggregate, descriptive statistics only. © OpenStreetMap contributors, ODbL.
See https://www.openstreetmap.org/copyright and RESEARCH.md for sampling limitations.
"""
from collections import Counter
import json
from math import cos, dist, radians
from pathlib import Path
from statistics import median

CACHE = Path(__file__).resolve().parents[1] / 'assets' / 'osm-cache'
WALK = {'footway', 'pedestrian', 'path', 'steps', 'living_street'}
DRIVE = {'motorway', 'trunk', 'primary', 'secondary', 'tertiary', 'residential',
         'unclassified', 'road', 'service', 'motorway_link', 'trunk_link', 'primary_link',
         'secondary_link', 'tertiary_link'}


def in_box(p, bounds):
    return -bounds[0] <= p[0] <= bounds[0] and -bounds[1] <= p[1] <= bounds[1]


def clipped_length(a, b, bounds):
    start, stop = 0., 1.
    for x, y, half in zip(a, b, bounds):
        if x == y:
            if abs(x) > half:
                return 0.
            continue
        t0, t1 = sorted(((-half - x) / (y - x), (half - x) / (y - x)))
        start, stop = max(start, t0), min(stop, t1)
    return dist(a, b) * max(0., stop - start)


def study(path):
    data = json.loads(path.read_text())
    b = data['bounds']
    lat, lon = ((b['min' + k] + b['max' + k]) * .5 for k in ('lat', 'lon'))
    east, north = 111320 * cos(radians(lat)), 111320
    box = (b['maxlon'] - lon) * east, (b['maxlat'] - lat) * north
    xy = {e['id']: ((e['lon'] - lon) * east, (e['lat'] - lat) * north)
          for e in data['elements'] if e['type'] == 'node'}
    streets = Counter()
    counts = Counter()
    footprints = []
    for e in data['elements']:
        if e['type'] != 'way' or 'tags' not in e:
            continue
        tags, ids = e['tags'], e['nodes']
        if not ids or any(i not in xy for i in ids):
            continue
        points = [xy[i] for i in ids]
        road = tags.get('highway')
        if road in WALK | DRIVE and tags.get('area') != 'yes':
            streets[road] += sum(clipped_length(a, b, box) for a, b in zip(points, points[1:]))
        if tags.get('building', 'no') == 'no' or len(ids) < 4 or ids[0] != ids[-1]:
            continue
        if not all(in_box(p, box) for p in points):
            continue
        area = abs(sum(x * v - z * u for (x, z), (u, v) in zip(points, points[1:]))) * .5
        if area < 12:
            continue
        edges = {tuple(sorted((a, b))) for a, b in zip(ids, ids[1:]) if dist(xy[a], xy[b]) >= 1.}
        counts.update(edges)
        footprints.append((area, edges))
    sizes = sorted(a for a, _ in footprints)
    shared = sum(any(counts[e] > 1 for e in edges) for _, edges in footprints)
    length = sum(streets.values())
    pct = lambda v, d: f'{100 * v / d:.0f}%' if d else '–'
    return (path.stem, len(sizes), f'{median(sizes):.0f}' if sizes else '–',
            f'{sizes[int(.9 * (len(sizes) - 1))]:.0f}' if sizes else '–',
            pct(shared, len(sizes)), pct(sum(streets[k] for k in WALK), length),
            pct(streets['service'], length))


if __name__ == '__main__':
    print('| OSM sample | Outlines | Median m² | P90 m² | Shared edge | Walk | Service |')
    print('|---|---:|---:|---:|---:|---:|---:|')
    for path in sorted(CACHE.glob('[0-9][0-9]_*.json')):
        print('| ' + ' | '.join(map(str, study(path))) + ' |')
