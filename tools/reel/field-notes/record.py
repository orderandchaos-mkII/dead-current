#!/usr/bin/env python3
"""Stream one native take to H.264. Only finished, decoded MP4s leave the work directory."""
from __future__ import annotations

import argparse
import json
import math
import os
from pathlib import Path
import re
import shutil
import subprocess as sp
import tempfile

ROOT = Path(__file__).resolve().parents[3]
STUDIO = Path(__file__).resolve().parent
WORK = ROOT / "build/field-notes"
PACK = ROOT / "captures/local/Dead-Current-Media-Pack"
BUILD = Path(os.environ.get("DC_BUILD", ROOT / "build/raids")).resolve()
CAMERA = BUILD / "field-recorder"
FPS = 30
RATE = 48000
FF = os.environ.get("FFMPEG") or shutil.which("ffmpeg") or next(
    (ROOT / "build/turntable-tools/imageio_ffmpeg/binaries").glob("ffmpeg-*"), "ffmpeg")
QUIET = [FF, "-hide_banner", "-nostdin", "-y", "-loglevel", "error"]
BT709 = ["-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709", "-color_range", "tv"]


def run(*args, **options):
    return sp.run([str(x) for x in args], check=True, **options)


def video(crf=18, rate="12M", preset="fast"):
    return ["-c:v", "libx264", "-pix_fmt", "yuv420p", "-profile:v", "high", "-level", "4.1",
            "-preset", preset, "-crf", str(crf), "-maxrate", rate, "-bufsize", "20M",
            "-g", "60", "-keyint_min", "12", "-threads", "7", *BT709]


def finish(path, dest):
    """Decode both streams to EOF and check the file starts with the index."""
    run(*QUIET, "-xerror", "-i", path, "-map", "0:v:0", "-map", "0:a:0", "-f", "null", "-")
    with path.open("rb") as fh:
        header = fh.read(256)
        if b"ftyp" not in header or b"moov" not in header:
            raise ValueError(f"Missing front index in {path}")
    dest.parent.mkdir(parents=True, exist_ok=True)
    path.replace(dest)
    print(f"Verified {dest.name}  {dest.stat().st_size/1e6:.2f} MB", flush=True)


def soundtrack(path, target=-17, ceiling=.67):
    """Measure this take. Preserve the dynamics and leave room for AAC peaks."""
    raw = ["-f", "f32le", "-ar", str(RATE), "-ac", "2", "-i", path]
    norm = f"loudnorm=I={target}:TP=-1.8:LRA=14"
    result = run(FF, "-hide_banner", "-nostdin", "-nostats", *raw, "-af", norm + ":print_format=json",
                 "-f", "null", "-", stderr=sp.PIPE, text=True)
    info = json.loads(result.stderr[result.stderr.rfind("{"):result.stderr.rfind("}")+1])
    if not math.isfinite(float(info["input_i"])):
        raise ValueError("Silent game mix")
    print(f"Source  {info['input_i']} LUFS   {info['input_tp']} dBTP", flush=True)
    filters = (norm + f":measured_I={info['input_i']}:measured_LRA={info['input_lra']}"
               f":measured_TP={info['input_tp']}:measured_thresh={info['input_thresh']}"
               f":offset={info['target_offset']}:linear=true,aresample=192000,"
               f"alimiter=limit={ceiling}:attack=4:release=80:level=false:latency=true,aresample=48000")
    return raw, filters


def mixdown(silent, recording, movie, frames, title, target=-17, ceiling=.67, tail=.24):
    """Keep both the transient weight and safe decoded peaks, including AAC overshoot."""
    raw, loud = soundtrack(recording, target, ceiling)
    end = max(0., frames/FPS-tail)
    # Check the decoded programme. A pre-encoder meter alone misses sharp
    # transients introduced by AAC. Any retry starts from the float track.
    for gain in (0, -1.5, -3., -5.):
        run(*QUIET, "-i", silent, *raw, "-map", "0:v:0", "-map", "1:a:0", "-c:v", "copy",
            # Derive the clock from the sample count, including the final partial block.
            "-af", f"{loud},asetpts=N/SR/TB,atrim=end_sample={frames*(RATE//FPS)},"
            f"volume={gain}dB,afade=t=in:d=0.022,afade=t=out:st={end}:d={tail}",
            "-c:a", "aac", "-aac_coder", "fast", "-b:a", "192k", "-cutoff", "16500", "-ar", RATE,
            "-bsf:v", "h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:sample_aspect_ratio=1/1",
            *BT709, "-movflags", "+faststart+write_colr", "-map_metadata", "-1",
            "-metadata", "title=Dead Current / " + title.replace("-", " "), movie)
        meter = run(FF, "-hide_banner", "-nostdin", "-nostats", "-i", movie, "-vn",
                    "-af", "ebur128=peak=true:framelog=verbose", "-f", "null", "-",
                    stderr=sp.PIPE, text=True)
        peak = float(re.search(r"Peak:\s+(-?[\d.]+) dBFS", meter.stderr)[1])
        print(f"Decoded peak {peak} dBTP", flush=True)
        if peak <= -1:
            return
    raise ValueError("AAC overshoot above delivery target")


def produce(options):
    os.chdir(ROOT)
    WORK.mkdir(exist_ok=True, parents=True)
    stride = options.step
    name = options.name
    board = options.board
    base = (WORK / "edits") if options.work else PACK
    dest = (base / options.section / (name + ".mp4")).resolve()
    if not dest.is_relative_to(base) or not re.fullmatch(r"[a-zA-Z0-9_-]+", name):
        raise ValueError(name)
    tmp = WORK / "checks" / name
    if options.stills:
        tmp.mkdir(parents=True, exist_ok=True)
    if options.select:
        if not options.stills or stride != 1:
            raise ValueError("Use --select with --stills and single frame steps")
        numbers = sorted(set(map(int, options.select.split(","))))
        if numbers[0] < 0:
            raise ValueError("Frame numbers begin at zero")
        options.start, options.stop = numbers[0], numbers[-1] + 1
    if board and options.stills:
        raise ValueError("Choose board or stills")
    if not board and not options.stills and stride != 1:
        raise ValueError("Movies need every frame")
    if shutil.disk_usage(WORK).free < 1024**3:
        raise OSError("Not enough scratch space for the next take")
    with tempfile.TemporaryDirectory(dir=WORK, prefix=name + "-") as temp:
        recording = Path(temp) / "stereo.f32"
        silent = Path(temp) / "picture.mp4"
        movie = Path(temp) / "delivery.mp4"
        w = options.width
        geometry, preview = f"{w}x{w*9//16}", "304:171"
        env = os.environ.copy()
        env.pop("DC_PORTRAIT", None)
        env.pop("DC_STILLS", None)
        if options.portrait is not None:
            if options.district:
                raise ValueError("District supers use the landscape gate")
            w, geometry, preview = 3424, "1080x1920", "162:288"
            env["DC_PORTRAIT"] = str(options.portrait)
        command = list(map(str, [CAMERA, str(BUILD/"assets") + "/", w, stride, options.start, options.stop,
                   "-" if options.stills or board else recording, tmp if options.stills else "-", *options.take]))
        log = WORK / (("district-" if options.district else "") + name + ".txt")
        print(" ".join(command), flush=True)
        with log.open("w") as record:
            if options.stills:
                if options.select:
                    env["DC_STILLS"] = options.select
                run(*command, stderr=record, stdout=sp.DEVNULL, env=env)
                if options.select and ("Frames " + str(len(numbers)) + " /") not in log.read_text():
                    raise ValueError("Incomplete frame selection")
                return
            if board:
                output = ["-vf", "vflip,scale=" + preview + ":flags=lanczos,tile=" + board + ":padding=2:margin=1",
                          "-q:v", "2", "-fps_mode", "passthrough", WORK / (name + "-%02d.jpg")]
            else:
                transfer = "scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p"
                output = ["-vf", "vflip," + transfer]
                if options.district:
                    art = WORK / "cards" / (name + ".png")
                    composite = ("[0:v]vflip,format=rgba[stage];[1:v]format=rgba,"
                                 "fade=in:st=0.12:d=0.24:alpha=1,fade=out:st=2.36:d=0.46:alpha=1[sign];"
                                 "[stage][sign]overlay=x='-62*pow(max(0,1-t*2.6),3)':y=0:"
                                 "eof_action=pass:repeatlast=0:format=rgb," + transfer +
                                 ",fade=in:d=0.16,fade=out:st=23.68:d=0.32")
                    output = ["-loop", "1", "-framerate", "30", "-t", "2.95", "-i", art,
                              "-filter_complex", composite]
                if options.layers:
                    inputs = []
                    graph = ["[0:v]vflip,format=rgba[base0]"]
                    for i in range(7):
                        card = WORK / "cards" / f"layer-{i}.png"
                        inputs.extend(["-threads", "1", "-loop", "1", "-framerate", FPS, "-t", "4.60", "-i", card])
                        graph.append(f"[{i+1}:v]format=rgba,fade=in:d=0.18:alpha=1,"
                                     f"fade=out:st=4.15:d=0.42:alpha=1,setpts=PTS-STARTPTS+{i*5}/TB[c{i}]")
                        graph.append(f"[base{i}][c{i}]overlay=x='62-100*pow(1-clip((t-{i*5})*3,0,1),3)':"
                                     f"y=73:repeatlast=0:eof_action=pass:format=rgb[base{i+1}]")
                    graph.append("[base7]" + transfer + ",fade=in:d=0.18,fade=out:st=34.6:d=0.4")
                    output = [*inputs, "-filter_complex_threads", "5", "-filter_complex", ";".join(graph)]
                output.extend([*video(options.crf, options.rate), silent])
            with sp.Popen(command, stdout=sp.PIPE, stderr=record, env=env) as stage:
                try:
                    run(*QUIET, "-f", "rawvideo", "-pixel_format", "rgba", "-s", geometry,
                        "-framerate", FPS, "-i", "pipe:0", *output, stdin=stage.stdout)
                finally:
                    stage.stdout.close()
                if stage.wait():
                    raise ValueError(log.read_text()[-1000:])
        if board:
            return
        frames = int(re.search(r"Frames (\d+) /", log.read_text())[1])
        if recording.stat().st_size != frames * (RATE // FPS) * 2 * 4:
            raise ValueError("A/V blocks do not match")
        if options.extract and "End 1 " not in log.read_text():
            raise ValueError("Run did not extract as rehearsed")
        ceiling = (.42 if name=="Switchyard" else .48) if options.extract else .67
        mixdown(silent, recording, movie, frames, name, options.lufs, ceiling)
        finish(movie, dest)
        if options.extract and options.section == "Playthroughs":
            (WORK / "timelogs").mkdir(exist_ok=True)
            shutil.copyfile(log, WORK / "timelogs" / log.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--width", type=int, default=1920)
    parser.add_argument("--start", type=int, default=0, help="Inclusive first picture at 30 fps")
    parser.add_argument("--stop", type=int, default=9000, help="Exclusive end picture at 30 fps")
    parser.add_argument("--step", type=int, default=1)
    parser.add_argument("--board", help="Print preview sheets, for example 5x4")
    parser.add_argument("--stills", action="store_true", help="Write individual frames for selection")
    parser.add_argument("--portrait", type=int, metavar="PAN", help="9:16 film gate, horizontal adjustment in pixels")
    parser.add_argument("--select", help="Comma separated frame numbers for stills")
    parser.add_argument("--work", action="store_true", help="Temporary editing copy in build/")
    parser.add_argument("--section", default="Playthroughs")
    parser.add_argument("--rate", default="10M")
    parser.add_argument("--crf", type=int, default=18)
    parser.add_argument("--lufs", type=float, default=-17.0)
    parser.add_argument("--extract", action="store_true")
    parser.add_argument("--layers", action="store_true", help="35 second material channel study")
    parser.add_argument("--district", action="store_true", help="24 second district reveal with location credit")
    parser.add_argument("name")
    parser.add_argument("take", nargs="+")
    produce(parser.parse_args())
