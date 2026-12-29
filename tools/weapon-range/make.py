#!/usr/bin/env python3
"""Build a self-contained, offline weapon range using the real WebGL client."""
import argparse
import base64
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "wasm"))
import build as web

OUT = Path("build/weapon-range")
GUNS = "lumen vesper kite keel shrike morrow breaker toll".split()


def encode(file):
    return base64.b64encode(file.read_bytes()).decode("ascii")


def bundle(poster):
    fonts = Path("docs/fonts")
    media = Path("docs/media")
    assets = {
        "logo": media / "wordmark.svg",
        "mark": media / "mark.svg",
        "headline": fonts / "Anton-Regular.ttf",
        "text": next(fonts.glob("space-grotesk-regular-*.woff2")),
        "bold": next(fonts.glob("space-grotesk-bold-*.woff2")),
        "mono": fonts / "OverpassMono-Bold.ttf",
    }
    page = (HERE / "index.html").read_text()
    for key, file in [("style", HERE / "range.css"), ("runtime", Path("docs/play/runtime.js")),
                      ("script", HERE / "range.js")]:
        page = page.replace("@@" + key + "@@", file.read_text())
    for key, file in assets.items():
        page = page.replace("@@" + key + "@@", encode(file))
    poster = poster or media / "floodline.webp"
    page = page.replace("@@poster@@", "data:image/" + poster.suffix[1:] + ";base64," + encode(poster))
    icons = [encode(media / "items" / (gun + ".webp")) for gun in GUNS]
    page = page.replace("@@icons@@", json.dumps(icons))
    manifest = json.loads((web.DEST / "manifest.json").read_text())
    # Package the same district and print tables the browser client links.
    files = {a["path"].replace("data/", "assets/"): encode(web.DEST / a["path"])
             for a in manifest}
    file = OUT / "index.html"
    file.write_text(page.replace("@@files@@", json.dumps(files, separators=(",", ":"))))
    print(file.resolve(), f"({file.stat().st_size / 1e6:.1f} MB)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-j", "--jobs", type=int, default=4)
    parser.add_argument("--html-only", action="store_true", help="Reuse the last compiled client")
    parser.add_argument("--native", type=Path, default=OUT / "native", help="CMake directory for district and sound data")
    parser.add_argument("--poster", type=Path, help="Use a captured frame as the start screen")
    args = parser.parse_args()
    web.BUILD, web.DEST, web.RAIDS = OUT / "web", OUT / "stage", args.native
    if not args.html_only:
        for folder in (web.BUILD, web.DEST):
            folder.mkdir(parents=True, exist_ok=True)
        web.run("cmake", "-S", ".", "-B", web.RAIDS, "-DCMAKE_BUILD_TYPE=Release",
                "-DDC_HIGHCROSS=ON", "-DDC_BLACKPINE=ON")
        web.run("cmake", "--build", web.RAIDS, "--parallel", str(args.jobs), "--target", "sound-bank",
                "district-layout", "district-prints", "works-prints")
        web.FLAGS, web.LLD = web.configure()
        web.FLAGS.extend(("-DDC_HIGHCROSS", "-DDC_BLACKPINE"))
        web.link(args.jobs, HERE / "range.cpp")
        web.stage()
    bundle(args.poster)


if __name__ == "__main__":
    main()
