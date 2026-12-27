#!/usr/bin/env python3
"""Publish original frames from the production renderer after decoding every selected image."""
from struct import unpack

from record import STUDIO, PACK, QUIET, WORK, run


def frames(source, section, mapping, width=2560):
    take = WORK/"checks"/source
    dest = PACK/section
    jobs = []
    for frame, name in mapping.items():
        stem = str(frame).zfill(6) if isinstance(frame, int) else frame
        image = take/(stem+".png")
        with image.open("rb") as fh:
            info = fh.read(24)
        if info[1:4] != b"PNG" or unpack(">II", info[16:24]) != (width, width*9//16):
            raise ValueError(image)
        run(*QUIET, "-xerror", "-i", image, "-f", "null", "-")
        jobs.append((image, dest/(name+".png")))
    dest.mkdir(exist_ok=True, parents=True)
    for image, target in jobs:
        image.replace(target)
    print(f"Verified {len(jobs)} photographs in {section}", flush=True)


def schedule(name):
    return [line.split() for line in (STUDIO/(name+".shots")).read_text().splitlines()
            if line.strip() and not line.startswith("#")]


def places():
    frames("Places", "Screenshots/Places", {s[0]:s[0] for s in schedule("Places")})


def comparisons():
    frames("Comparison", "Textures/Comparison", {s[0]:s[0] for s in schedule("Comparison")}, 1920)

MONSTERS = {
    28: "Rasp",
    115: "Venin",
    218: "Porter",
    321: "Bell",
    408: "Operator",
    504: "Listener",
    594: "Arc-Light",
    605: "Rush",
    696: "Prism",
    734: "Discharge",
    788: "Canker",
    891: "Moth",
    976: "Negative",
    1075: "Collector",
    1177: "Hart",
    1270: "Kiln",
    1367: "Halo",
    1465: "Firing",
    1476: "Toxic",
}
RUNS = {
    3: {95: "Estate", 1161: "Cash-Drawer", 1680: "Vesper", 1803: "New-Magazine",
        4560: "Return-Fire", 5060: "At-the-Wall", 6872: "Turnstile", 7248: "Four-Seconds"},
    4: {96: "Forest-Road", 534: "Under-Eclipse", 1294: "First-Case", 1485: "Shrike",
        3792: "Warehouse", 4723: "Spur-Line", 6617: "Open-Ring"},
}


def horrors():
    frames("Company", "Screenshots/Horrors", MONSTERS)


def gameplay():
    for i, mapping in RUNS.items():
        frames(f"Game{i}", "Screenshots/Raids", mapping)

CLOTHING = {
    34: "Mantle",
    134: "Circuit-Hood",
    230: "Web-Rig",
    326: "Weave-Vest",
    422: "Shell-Helmet",
    509: "Signal-Aerial",
    605: "Courier-Pack",
    728: "Full-Kit",
    792: "Lumen-Fire",
    875: "Running",
    1022: "Cable-Wraps",
}


def clothing():
    frames("Gear", "Screenshots/Raider", CLOTHING)

CLOSE = {166: "Choir", 394: "Undertide"}
PATROLS = {567: "Gantry-Fight", 708: "Crossfire", 840: "Kiln-Ox-Ambush"}


def incidents():
    frames("Stories", "Screenshots/Horrors", CLOSE)
    frames("Stories", "Screenshots/Skirmishes", PATROLS)
