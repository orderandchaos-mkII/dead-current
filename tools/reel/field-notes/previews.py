#!/usr/bin/env python3
"""Prepare delivery-size film posters and browser previews from the actual takes."""
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import shutil

from catalog import movies, photos, weather
from record import PACK, QUIET, ROOT, WORK, run


def save_preview(item):
    src, dst = PACK/item["file"], PACK/item["thumb"]
    dst.parent.mkdir(parents=True, exist_ok=True)
    if dst.exists() and dst.stat().st_mtime > max(src.stat().st_mtime,
            Path(__file__).stat().st_mtime, Path(__file__).with_name("catalog.py").stat().st_mtime):
        return
    tmp = dst.with_suffix(".part"+dst.suffix)
    if "poster" in item:
        shape = "720:1280" if item["width"] < item["height"] else "1280:720"
        run(*QUIET, "-ss", f"{item['poster']/30:.8f}", "-i", src, "-frames:v", "1",
            "-vf", f"scale={shape}:flags=lanczos:out_color_matrix=bt601:out_range=full",
            "-pix_fmt", "yuvj420p", "-q:v", "2", "-update", "1", tmp)
    else:
        cover = item.get("front")
        size = "1920:1080" if cover else "720:405"
        run(*QUIET, "-i", src, "-frames:v", "1", "-vf", f"scale={size}:flags=lanczos,format=yuv420p",
            "-c:v", "libwebp", "-quality", "92" if cover else "81", tmp)
    if tmp.stat().st_size < 2500:
        raise ValueError(str(src)+" produced a tiny preview")
    tmp.replace(dst)


def prepare():
    items = dict(movies=movies(), photos=photos(), weather=weather())
    (WORK/"catalog.json").write_text(json.dumps(items, ensure_ascii=False, indent=2)+"\n")
    for src, dest in [("title.svg", "Brand/Dead-Current.svg"), ("mark.svg", "Brand/Mark.svg")]:
        target = PACK/dest
        target.parent.mkdir(exist_ok=True)
        shutil.copyfile(ROOT/"docs/media"/src, target)
    fonts = PACK/"Guide/Fonts"
    fonts.mkdir(parents=True, exist_ok=True)
    for font in ("Anton-Regular.ttf", "Anton-OFL.txt", "OverpassMono-Bold.ttf", "OFL.txt",
                 "space-grotesk-OFL.txt", "space-grotesk-bold-latin.24928473.woff2",
                 "space-grotesk-regular-latin.29d733b0.woff2"):
        shutil.copyfile(ROOT/"docs/fonts"/font, fonts/font)
    previews = items["movies"]+items["photos"]+[
        dict(file="Screenshots/Horrors/Arc-Light.png", thumb="Guide/Previews/Front.webp", front=True)]
    with ThreadPoolExecutor(max_workers=3) as pool:
        list(pool.map(save_preview, previews))
    print(f"Ready • {len(previews)} previews")


if __name__ == "__main__":
    prepare()
