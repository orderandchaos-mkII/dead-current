"""Encode and check Seven Warnings. Only copy verified movies to captures."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import wave
import zipfile

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "captures"
WORK = OUT / "local/throughborn"
FF = os.getenv("FFMPEG") or shutil.which("ffmpeg") or str(next(
    (ROOT / "build/turntable-tools/imageio_ffmpeg/binaries").glob("ffmpeg-*"), "ffmpeg"))
FPS, HZ = 30, 48000
MOVIES = {
    "wide": ("Dead-Current-Throughborn", "long"),
    "vertical": ("Dead-Current-Throughborn-Vertical", "short"),
    "escape": ("Dead-Current-Moth-Escape", "escape"),
    "square": ("Dead-Current-The-Horrors", "square"),
    "tall": ("Throughborn-Vertical-30", "long"),
    "short": ("Throughborn-Wide-15", "short"),
}
SHARE = ("wide", "vertical", "escape", "square")
# The trim frames are from the actual edits, including both phone lenses.
PROGRAMME = {
    "wide": ("The Throughborn", 876, "Seven encounters. The Relay Hart hits at 4 seconds. The Choir grabs the raider at 25.6."),
    "square": ("The Horrors", 548, "Meet all fifteen creatures, from the Night Operator to the Choir."),
    "escape": ("Lose the Moth", 15, "At 3.6 seconds, watch the Moth turn toward the next streetlight. The runner keeps going."),
    "vertical": ("Vertical teaser", 30, "Four attacks in fifteen seconds. The Hart, Lost Property Man, the Negative and the Choir."),
    "tall": ("Full vertical cut", 600, "All seven encounters, filmed for a phone. Watch the Moth take flight before it dives."),
    "short": ("Widescreen teaser", 120, "A quick look at four of the Throughborn, ending in the Choir’s grip."),
}


def ff(*args, **kwargs):
    return subprocess.run([FF, "-hide_banner", "-nostdin", "-nostats", "-y", *map(str, args)],
                          check=True, **kwargs)


def timecode(frame):
    seconds, ms = divmod(round(frame * 1000 / FPS), 1000)
    return f"00:00:{seconds:02d}.{ms:03d}"


def timing(cut):
    if cut == "escape":
        return 360, 312, []
    if cut == "square":
        return 600, 564, []
    rows = (WORK / (cut + ".cues")).read_text().splitlines()
    (length, title), *lineup = [list(map(int, row.split())) for row in rows]
    return length, title, lineup


def captions(cut):
    length, title, lineup = timing(cut)
    # Describe the audible cues as well as the printed survival advice.
    descriptions = {
        2: ("Relay Hart · Cut sideways", "A low call, then a crack and a thud."),
        1: ("The Listener · Find solid cover", "A rising whine breaks into a blast."),
        3: ("Lost Property Man · Dodge the slam", "A rattle, then a heavy crash."),
        4: ("Night Bell · Jump both waves", "Two metallic strikes ring out."),
        7: ("The Negative · Leave the mark", "A high whine snaps into a hiss."),
        5: ("Transformer Moth · Lead it to the next lamp", "Electric buzz and rushing wings."),
        9: ("The Choir · Dodge the rush", "A sob swells into a chorus of wails."),
    }
    if cut == "square":
        cues = [(0, 24, "The Horrors\n[Synth bass and a sob.]")]
        sounds = ("Chitter and snapping claws", "Gurgle and spit", "A rising whine", "A wet retch",
                  "A chorus of wails", "A splash and a bite", "A signal chirps", "A blast of noise",
                  "A low call and a crack", "Luggage rattles", "Metal tolls twice", "A sharp buzz",
                  "A chime and a thud", "A shutter snaps", "A roar and a hiss")
        for i, item in enumerate((WORK / "square.cues").read_text().splitlines()):
            slot, name = item.split(" ", 1)
            cues.append((24 + 36*i, 60 + 36*i, f"{name.title()}\n[{sounds[int(slot)]}.]"))
    elif cut == "escape":
        cues = [
            (0, 48, "Lose the Moth\n[Synth bass and a fluttering hum.]"),
            (48, 84, "It sees you.\n[The buzz climbs.]"),
            (84, 147, "Sprint under the next streetlight.\n[Footsteps and a chime.]"),
            (147, 234, "It breaks off for five seconds.\n[The pitch drops.]"),
            (234, 312, "Get out of sight.\n[Wings buzz around the new lamp.]"),
        ]
    else:
        first = lineup[0][1]
        cues = []
        if first >= FPS:
            cues.append((0, first, "The Throughborn\n[A bass hit and a sharp hiss.]"))
        for k, start, action, attack, hit, release, end in lineup:
            name, sound = descriptions[k]
            if cut == "short" and not cues:
                start = 0
                name = "[Synth bass]\n" + name
            cues.append((start, action, name))
            if k == 9:
                cues.append((action, release, f"[{sound}]"))
                # The rushing air rings out under the start of the title.
                cues.append((release, end + 8, "[A rush of air. A hard landing.]"))
            else:
                cues.append((action, end, f"[{sound}]"))
    cues.append((max(title, cues[-1][1]), length, "Dead Current · Play the demo\n[Two notes echo away.]"))
    output = "WEBVTT\n\n"
    last = 0
    for start, end, text in cues:
        assert last == start < end <= length
        output += f"{timecode(start)} --> {timecode(end)}\n{text}\n\n"
        last = end
    return output.rstrip() + "\n"


def encode(movie, name, cut, crf):
    frames, _, _ = timing(cut)
    source = WORK / "prints" / name
    for i in range(frames):
        if not (source / f"{i:04d}.png").is_file():
            raise RuntimeError(f"{name} frame {i} is missing")
    ff("-v", "error", "-xerror", "-framerate", FPS, "-start_number", 0, "-i", source / "%04d.png",
       "-i", WORK / f"{cut}-mix.wav", "-map", "0:v", "-map", "1:a",
       "-vf", "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p,setsar=1,"
              "setparams=range=tv:color_primaries=bt709:color_trc=bt709:colorspace=bt709",
       "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
       "-c:v", "libx264", "-crf", crf, "-preset", "medium", "-threads", 6, "-g", 60,
       "-c:a", "aac", "-b:a", "224k", "-ar", HZ, "-movflags", "+faststart", movie)


def verify(movie, name, cut):
    frames, title, lineup = timing(cut)
    tall = name in ("vertical", "tall")
    w, h = (1080, 1920) if tall else (1920, 1080)
    if name == "square":
        w = h = 1080
    with movie.open("rb") as file:
        header = file.read(262144)
    assert 0 < header.index(b"moov") < header.index(b"mdat")
    decoded = ff("-xerror", "-i", movie, "-an", "-vf",
                 f"scale={w//12}:{h//12}:flags=area,format=gray",
                 "-fps_mode", "passthrough", "-f", "rawvideo", "-",
                 stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    meta = decoded.stderr.decode().split("Stream mapping:")[0]
    assert "Video: h264 (High)" in meta and f"{w}x{h} [SAR 1:1" in meta and ", 30 fps" in meta, meta
    assert "yuv420p(tv, bt709, progressive)" in meta and "Audio: aac (LC)" in meta and "48000 Hz, stereo" in meta
    image = np.frombuffer(decoded.stdout, np.uint8).reshape(-1, h//12, w//12).astype(np.int16)
    assert len(image) == frames and image.std(axis=(1, 2)).min() > 6
    changes = np.abs(np.diff(image, axis=0)).mean(axis=(1, 2))
    assert changes.min() > .003, (movie, changes.min(), changes.argmin())
    edits = [title, 48, 84, 147, 234] if cut == "escape" else [title]
    if cut == "square":
        edits.extend(range(24, title, 36))
    for k, start, action, attack, hit, release, end in lineup:
        edits.extend((start, action))
        assert action <= attack < hit < end
    for t in edits:
        assert changes[t-1] > 6, (movie, t, changes[t-1])
    with wave.open(str(WORK / f"{cut}-mix.wav"), "rb") as wav:
        assert wav.getnframes() == frames * HZ // FPS
        assert wav.getframerate() == HZ and wav.getnchannels() == 2 and wav.getsampwidth() == 2
        ref = np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1, 2)/32768
    data = ff("-xerror", "-i", movie, "-vn", "-af", "ebur128=peak=true", "-f", "f32le", "-",
              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    samples = np.frombuffer(data.stdout, "<f4").reshape(-1, 2)
    level = data.stderr.decode().split("Summary:")[-1]
    loud = float(re.search(r"I:\s+(-?[.\d]+) LUFS", level)[1])
    peak = float(re.search(r"Peak:\s+(-?[.\d]+) dBFS", level)[1])
    assert -15 < loud < -13 and peak <= -1 and len(ref) <= len(samples) < len(ref)+1024, (loud, peak, len(samples))
    correlation = min(np.corrcoef(ref[i:i+HZ, ch], samples[i:i+HZ, ch])[0, 1]
                      for i in range(0, len(ref), HZ) for ch in (0, 1))
    assert correlation > .96, (movie, correlation)
    record = dict(movie=movie.name, width=w, height=h, frames=frames, seconds=frames//FPS,
                  bytes=movie.stat().st_size, LUFS=loud, true_peak=peak, correlation=round(float(correlation), 4))
    print(record, flush=True)
    return record


def film(name, *, check=False, master=False):
    stem, cut = MOVIES[name]
    movie = WORK / (stem + ("-Master" if master else "") + ".mp4")
    if not check:
        encode(movie, name, cut, 19 if master else 23)
        movie.with_suffix(".vtt").write_text(captions(cut), encoding="utf-8")
    assert movie.with_suffix(".vtt").read_text(encoding="utf-8") == captions(cut)
    return verify(movie, name, cut)


def gallery():
    playlist = []
    files = []
    for key, (title, frame, line) in PROGRAMME.items():
        stem, cut = MOVIES[key]
        shape, size, label = "landscape", "1920 × 1080", "Widescreen"
        if key in ("tall", "vertical"):
            shape, size, label = "portrait", "1080 × 1920", "Vertical"
        if key == "square":
            shape, size, label = "square", "1080 × 1080", "Square"
        vtt, poster = WORK / (stem + ".vtt"), WORK / (stem + ".jpg")
        ff("-v", "error", "-i", WORK / "prints" / key / f"{frame:04d}.png",
           "-frames:v", 1, "-q:v", 2, "-update", 1, poster)
        playlist.append(dict(stem=stem, title=title, length=timing(cut)[0]//FPS, size=size, format=label,
                             shape=shape, line=line, cues=vtt.read_text(encoding="utf-8")))
        files.extend((vtt.with_suffix(".mp4"), vtt, poster))
    template = Path(__file__).with_name("player.html").read_text(encoding="utf-8")
    index = WORK / "index.html"
    index.write_text(template.replace("/* PLAYLIST */[]", json.dumps(playlist)), encoding="utf-8")
    archive = WORK / "Dead-Current-Promos.zip"
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_STORED) as z:
        for file in [index, *files]:
            z.write(file, file.name)
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None


def package():
    hero = MOVIES["wide"][0]
    (OUT / "audio").mkdir(exist_ok=True)
    cover = WORK / "prints/wide/0876.png"
    # Keep the original download link. A plain MP4 plus its VTT works in
    # players that discover subtitles by basename after extraction.
    archive = WORK / (hero + ".mp4.zip")
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_STORED) as z:
        for ext in (".mp4", ".vtt"):
            z.write(WORK / (hero + "-Master" + ext), hero + ext)
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
    assert archive.stat().st_size < 100*1024**2
    gallery()
    for name in SHARE:
        for ext in (".mp4", ".vtt"):
            shutil.copyfile(WORK / (MOVIES[name][0] + ext), OUT / (MOVIES[name][0] + ext))
    subprocess.run(["cwebp", "-quiet", "-q", "93", "-sharp_yuv", cover, "-o",
                    OUT / "Throughborn-Title.webp"], check=True)
    ff("-v", "error", "-xerror", "-i", WORK / "long-score.wav", "-c:a", "aac",
       "-b:a", "224k", "-movflags", "+faststart", OUT / "audio/Seven-Warnings.m4a")
    shutil.copyfile(archive, OUT / archive.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument("--check", action="store_true", help="verify an existing export")
    actions.add_argument("--package", action="store_true", help="verify and package existing exports")
    parser.add_argument("--only", choices=(*MOVIES, "master"), help="one working copy, no packaging")
    args = parser.parse_args()
    if args.package and args.only:
        parser.error("packaging requires all films")
    results = []
    for key in ([args.only] if args.only else [*MOVIES, "master"]):
        results.append(film("wide" if key == "master" else key, check=args.check or args.package,
                            master=key == "master"))
    if not args.only:
        (WORK / "verification.json").write_text(json.dumps(results, indent=2) + "\n")
        if not args.check:
            package()
