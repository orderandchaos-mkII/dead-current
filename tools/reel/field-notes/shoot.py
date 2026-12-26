#!/usr/bin/env python3
"""Reproduce the Field Notes edition using the native camera."""
import argparse
import sys

import cuts
import gallery
import guide
import materials
import photos
import previews
import retire
import verify
from catalog import CLIPS, DISTRICTS, RAIDS
from record import BUILD, PACK, STUDIO, WORK, run


def record(*args):
    run(sys.executable, STUDIO/"record.py", *args)


def camera(sheet, mode="set"):
    return (mode, 1986, STUDIO/(sheet+".shots"), "*")


def raid(i, hud=1):
    seed, kit = RAIDS[i]
    return ("raid", seed, i, kit, hud)


def film(section, name, take, stop, *, first=0, rate=11, crf=17, lufs=-17, flags=()):
    record("--section", section, "--start", first, "--stop", stop, "--rate", f"{rate}M",
           "--crf", crf, "--lufs", lufs, *flags, name, *take)


def capture():
    run("cmake", "--build", BUILD, "--target", "field-recorder", "-j", 5)
    run("node", STUDIO/"cards.cjs")
    for i, name in enumerate(DISTRICTS):
        film("Playthroughs", name, raid(i), 10900, rate=8, crf=19, flags=("--extract",))
        film("Districts", name, camera(name), 720, rate=9, crf=18, lufs=-19, flags=("--district",))
    for name, i, start, end, hud in CLIPS:
        film("Clips", name, raid(i,hud), end, first=start)
    film("Clips", "Fitting-Room", ("wardrobe",1251), 568)
    for name in ("Dry", "Rain"):
        film("Texture", name, camera(name), 1080, rate=21, crf=14, lufs=-20, flags=("--work",))
    materials.rainfall()
    film("Textures", "Surface-Layers", camera("Layers"), 1050, rate=10, crf=16, lufs=-19, flags=("--layers",))
    film("Textures", "Lived-In", camera("Details"), 960, rate=10, lufs=-19)
    film("Textures", "Blackpine-Canopy", camera("Canopy"), 709, lufs=-19)


def stills():
    def selection(name, take, mapping):
        record("--stills", "--width", 2560, "--select", ",".join(map(str, mapping)), name, *take)
    record("--stills", "--width", 2560, "Places", *camera("Places"))
    photos.places()
    record("--stills", "Comparison", *camera("Comparison"))
    photos.comparisons()
    for i, mapping in enumerate(photos.RUNS):
        selection(f"Game{i}",raid(i),mapping)
    photos.gameplay()
    selection("Company",camera("Encounters","duel"),photos.MONSTERS)
    photos.horrors()
    selection("Gear",camera("Raider","kit"),photos.CLOTHING)
    photos.clothing()
    selection("Stories",camera("Incidents","duel"),photos.CLOSE | photos.PATROLS)
    photos.incidents()
    record("--stills","--portrait",64,"--select",594,"Cover",*camera("Encounters","duel"))


def assemble():
    trouble = camera("Incidents","duel")
    cast = camera("Encounters","duel")
    outfit = camera("Raider","kit")
    for name, take, start, end, rate in [
        ("Horrors",cast,0,1536,22), ("Incidents",trouble,0,1248,23),
        ("Raider",outfit,0,1104,22), ("Gate",raid(0,0),4776,4905,21)
    ]:
        film("Assembly",name,take,end,first=start,rate=rate,crf=14,flags=("--work",))
    for name, take, start, end, pan in [
        ("Ear",trouble,0,526,0), ("Stalk",cast,0,354,0), ("Arc",cast,576,759,85),
        ("Wings",cast,864,1300,0), ("Closet",("wardrobe",1251),0,478,0),
        ("Kit",outfit,0,1090,0), ("Street",raid(2,0),320,672,114),
        ("Escape",raid(0,0),4632,4950,44), ("Factory",raid(4,0),3720,3962,85)
    ]:
        film("Portrait","V-"+name,take,end,first=start,rate=18,crf=15,flags=("--work","--portrait",pan))
    for edit in cuts.films():
        edit.export()


def publish_local(write_site):
    verify.verify([])
    previews.prepare()
    run("node", STUDIO/"brand.cjs")
    data = guide.prepare()
    gallery.local(data)
    run("node", STUDIO/"check.cjs", PACK/"index.html", "--all")
    if write_site:
        gallery.site(data)
    retire.clean()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", choices=["capture","stills","assemble","finish","all"])
    parser.add_argument("--site", action="store_true", help="Also refresh website files under docs/")
    args = parser.parse_args()
    WORK.mkdir(exist_ok=True, parents=True)
    for name, task in [("capture", capture),("stills",stills),("assemble",assemble)]:
        if args.stage in (name,"all"):
            task()
    if args.stage in ("finish","all"):
        publish_local(args.site)
