#!/usr/bin/env python3
"""Write delivery information and frame-accurate navigation for the pack."""
import csv
import json
from pathlib import Path

from catalog import DISTRICTS, CLIPS, RAIDS, as_time, district, movies, photos, weather
from cuts import sheet
from record import PACK, WORK

GUIDE = PACK / "Guide"
MATERIALS = ["Worn plate", "Pine boards", "Brickwork", "Cast concrete", "Rock", "Wired glass", "Ribbed steel"]


def timestamp(frame):
    minutes, ms = divmod(round(frame*1000/30), 60000)
    return f"00:{minutes:02}:{ms//1000:02}.{ms%1000:03}"


def chapters(item, weather_stills):
    # The camera boards, like every edit, use whole film frames.
    marks = item["chapters"]
    if item["title"] == "After Rain":
        marks = [dict(text=i["title"], frame=i["frame"], at=as_time(i["frame"])) for i in weather_stills]
    if item["title"] == "Surface Layers":
        marks = [dict(text=name, frame=i*150, at=as_time(i*150)) for i, name in enumerate(MATERIALS)]
    if not marks:
        return
    prefix = "Raids" if item["section"] == "Playthroughs" else "Surfaces"
    path = GUIDE/"Chapters"/(prefix+"-"+Path(item["file"]).stem+".vtt")
    path.parent.mkdir(exist_ok=True, parents=True)
    item.update(chapters=marks, track=path.relative_to(PACK).as_posix())
    lines = ["WEBVTT", ""]
    end = [m["frame"] for m in marks[1:]]+[item["frames"]]
    for mark, stop in zip(marks, end):
        if not 0 <= mark["frame"] < stop:
            raise ValueError("Chapter timing in "+item["file"])
        lines.extend([timestamp(mark["frame"])+" --> "+timestamp(stop), mark["text"], ""])
    path.write_text("\n".join(lines), encoding="utf-8")


def inventory(items):
    films, shots, pairs = items["movies"], items["photos"], items["weather"]
    fields = ["ID", "Section", "Title", "District", "Capture", "Path", "Width", "Height", "Bytes", "Frames",
              "Duration (mm:ss:ff)", "Source", "Source in (frame)", "Cover (frame)", "LUFS-I", "dBTP", "Description"]
    index = {}
    for name, i, start, _, hud in CLIPS:
        index[name] = (district(i), DISTRICTS[i]+(" / clean" if not hud else ""), start)
    with (GUIDE/"Shot-List.csv").open("w", encoding="utf-8", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(fields)
        for v in films:
            area, src, begin = index.get(Path(v["file"]).stem, ("","",""))
            if v["section"] in ("Districts", "Playthroughs"):
                area = v["title"]
            if v["file"]=="Textures/Blackpine-Canopy.mp4":
                area = "Blackpine Works"
            if v["file"].endswith("Undertide.mp4"):
                area = "Highcross"
            writer.writerow([v["id"], v["section"], v["title"], area, v["mode"], v["file"], v["width"],
                             v["height"], v["bytes"], v["frames"], as_time(v["frames"],True), src, begin,
                             v["poster"], v["lufs"], v["peak"], v["text"]])
        for s in shots:
            writer.writerow([s["id"], s["section"], s["title"], s["area"], s["mode"], s["file"],
                             s["width"],s["height"],s["bytes"],"","",s["source"],s["frame"],"","","",""])
        for i, pair in enumerate(pairs):
            for label, name in [("A", "dry"), ("B", "wet")]:
                file = pair[name]
                writer.writerow([f"W{i+1:02}{label}", "Comparison", pair["title"], pair["area"],
                                 "Dry" if label=="A" else "Rain", file, 1920, 1080, (PACK/file).stat().st_size,
                                 "","","Comparison","","","","","Matched weather still"])
    with (GUIDE/"Raid-Markers.csv").open("w", encoding="utf-8", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(["ID","District","Video","Seed","Loadout","Event","mm:ss:ff","Frame"])
        for v in films:
            if v["section"] == "Playthroughs":
                seed, kit = RAIDS[next(i for i,name in DISTRICTS.items() if name==Path(v["file"]).stem)]
                for mark in v["chapters"]:
                    writer.writerow([v["id"],v["title"],v["file"],seed,kit,mark["text"],
                                     as_time(mark["frame"],True),mark["frame"]])
    sheet()


PRESS = """# Dead Current

## Short description

Kestrel, 1991. Raiders search flooded industrial districts for supplies, equipment and lost technology. Find what you came for and reach an extraction point before time runs out.

## About the game

Dead Current is a first-person extraction shooter set eleven years after the Rip flooded entire cities. In the floodplain, a patrol can be a threat or a way out. Lead a Horror into its line of fire, slip through a shop while the militia are busy and listen for the footfalls that follow you inside.

Highcross is a city of rail lines, hospital blocks and concrete towers. In Blackpine Works, a road through the forest leads to a sawmill, a cold furnace and a military checkpoint. Both districts have five contracts. Raid for supplies, fit a weapon and get to a lit pad. Stay clear of the red ring for four seconds. When it opens, jump.

## About this footage

- Recorded in Dead Current at Ultra. The browser preview starts on High for new profiles.
- The solo playthroughs use automated controls and prepared loadouts. Every run plays continuously against the game AI. The camera tours, encounters and wardrobe demonstrations are directed in the engine.
- The audio is the game mix. The promo edits include titles and level changes. The material study adds diagrams from the texture plates.
- Content includes gunfire, blood, strong language, sudden creature attacks and flashing lights.

## Links

- [Dead Current](https://orderandchaos-mkii.github.io/dead-current/)
- [Solo browser preview](https://orderandchaos-mkii.github.io/dead-current/play/)
- [Field Atlas](https://orderandchaos-mkii.github.io/dead-current/atlas/)
- [Armoury](https://orderandchaos-mkii.github.io/dead-current/armoury/)
"""

README = """# Dead Current · Field Notes

Open **index.html** in a browser. The full folder plays offline. Use arrow keys to move between shots, Escape to close the viewer and the labelled time marks to jump through a raid. Keep the subfolders together.

**Contains gunfire, blood, strong language, sudden attacks and flashing lights.**

## Start with these

| Story | Wide edit | Portrait cut |
| --- | --- | --- |
| Gameplay | [Four Seconds](Promos/Four-Seconds.mp4) | [15 seconds](Vertical/Four-Seconds.mp4) |
| Horrors | [Within Earshot](Promos/Within-Earshot.mp4) | [15 seconds](Vertical/Within-Earshot.mp4) |
| Raider customisation | [Field Kit](Promos/Field-Kit.mp4) | [15 seconds](Vertical/Field-Kit.mp4) |

[Key art](Brand/Key-Art.jpg) · [Portrait art](Brand/Story.jpg) · [Share card](Brand/Share.jpg) · [Transparent title](Brand/Dead-Current.png) · [Press notes](Guide/Press-Notes.md)

## Footage

- **Playthroughs** contains two uninterrupted runs from deployment to raid report. Controls are automated, with a fixed seed and a prepared loadout. Each run searches three sites against the live simulation. Outcomes are specific to those runs.
- **Districts** contains two 24-second camera tours. **Clips** contains ten short selections. Clear Sight hides the interface. Militia Crossfire starts the factions close together and lets them fight. Fitting Room shows the editor on a local profile with the collection available.
- **Textures** contains four studies. After Rain compares paired native passes on the same camera path. Surface Layers shows actual channel data for seven materials. The two other studies cover dressed interiors and moving forest sightlines. The twelve stills in Comparison are matched camera positions.
- **Screenshots** contains 80 Ultra PNGs at 2560 × 1440, including live HUD frames, environmental studies and directed encounters. The comparison stills are separate 1920 × 1080 PNGs.
- **Contact-Sheets** matches each item to [the shot list](Guide/Shot-List.csv). The 24 JPEG covers in **Thumbnails** mirror the film folders.

## Editing

All films are progressive H.264 MP4 at 30 fps, BT.709, with stereo 48 kHz AAC. Portrait films were framed separately at 1080 × 1920. The other films are 1920 × 1080. All audio is from the game. No music bed was added.

[Shot list](Guide/Shot-List.csv) · [Raid events](Guide/Raid-Markers.csv) · [Promo and clip edits](Guide/Cut-List.csv)

Frame numbers start at zero. Out points are exclusive. Timecode uses minutes, seconds and frames. Source names in the cut list identify the takes, including temporary camera passes that were retired after delivery. Files in Guide/Chapters are WebVTT chapter markers. The font licences are in Guide/Fonts.
"""


def prepare():
    GUIDE.mkdir(exist_ok=True)
    items = dict(movies=movies(), photos=photos(), weather=weather())
    for item in items["movies"]:
        chapters(item, items["weather"])
        item["download"] = item["id"]+"-"+item["file"].replace("/", "-")
    inventory(items)
    (GUIDE/"Press-Notes.md").write_text(PRESS, encoding="utf-8")
    (PACK/"README.md").write_text(README, encoding="utf-8")
    (WORK/"catalog.json").write_text(json.dumps(items, ensure_ascii=False, indent=2)+"\n", encoding="utf-8")
    return items


if __name__ == "__main__":
    prepare()
