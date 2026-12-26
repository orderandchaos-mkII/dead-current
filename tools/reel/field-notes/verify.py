#!/usr/bin/env python3
"""Decode all deliverables, check timing and measure the actual AAC tracks."""
import argparse
import json
from pathlib import Path
import re
import subprocess as sp
from tempfile import TemporaryDirectory

from record import BT709, FF, PACK, QUIET, WORK, run


def info(path):
    return sp.run([str(FF),"-nostdin","-hide_banner","-i",str(path)],
                  stderr=sp.PIPE,text=True).stderr


def decode(path):
    with path.open("rb") as f:
        start=f.read(256)
    if b"ftyp" not in start or b"moov" not in start:
        raise ValueError("Missing MP4 fast start")
    result=run(FF,"-hide_banner","-nostdin","-nostats","-xerror","-progress","pipe:1","-i",path,
               "-map","0:v:0","-map","0:a:0","-vf","blackdetect=d=0.7:pic_th=0.99:pix_th=0.09",
               "-af","ashowinfo,ebur128=peak=true:framelog=verbose","-f","null","-",
               stdout=sp.PIPE,stderr=sp.PIPE,text=True)
    header=result.stderr
    if not all(term in header for term in ["Video: h264 (High)","30 fps","Audio: aac (LC)","48000 Hz, stereo",
                                          "yuv420p(tv, bt709, progressive)","SAR 1:1"]):
        raise ValueError("Unexpected stream encoding "+header[:930])
    if "black_start:" in header:
        raise ValueError(f"Long fade in {path}")
    w,h=map(int,re.search(r"Video: h264 .*?, (\d+)x(\d+) ",header).groups())
    frames=int(re.findall(r"^frame=(\d+)",result.stdout,re.MULTILINE)[-1])
    if abs(int(re.findall(r"out_time_us=(\d+)",result.stdout)[-1])/1e6-frames/30)>.06:
        raise ValueError("A/V drift")
    # Container end time alone misses timestamp gaps near the loudness
    # filter's final partial block. Check every decoded audio timestamp.
    sample=0
    for start,length in re.findall(r"ashowinfo_\d+ @ [^\]]+\] n:\d+ pts:(-?\d+) .*?nb_samples:(\d+)",header):
        if int(start)!=sample:
            raise ValueError(f"Non-contiguous audio at sample {sample} in {path}")
        sample+=int(length)
    if not frames*1600<=sample<frames*1600+1024:
        raise ValueError(f"Audio length {sample} does not match {frames} frames in {path}")
    duration=re.search(r"Duration: (\d+):(\d+):([\d.]+)",header)
    if not duration or abs(int(duration[1])*3600+int(duration[2])*60+float(duration[3])-frames/30)>.006:
        raise ValueError(f"Incorrect playback clock in {path}")
    peak=float(re.search(r"Peak:\s+(-?[\d.]+) dBFS",header)[1])
    loud=float(re.search(r"I:\s+(-?[\d.]+) LUFS",header)[1])
    return dict(width=w,height=h,frames=frames,peak=peak,lufs=loud,bytes=path.stat().st_size)


def audit(path):
    # Some FFmpeg builds preserve only the matrix on mux. Set consistent
    # CICP flags in the container and stream, without transcoding either.
    present=info(path)
    if "yuv420p(tv, bt709, progressive)" in present and "SAR 1:1" in present:
        data=decode(path)
    else:
        with TemporaryDirectory(dir=WORK,prefix="index-") as temp:
            indexed=Path(temp)/path.name
            run(*QUIET,"-i",path,"-map","0:v:0","-map","0:a:0","-c","copy","-bsf:v",
                "h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:sample_aspect_ratio=1/1",
                *BT709,"-movflags","+faststart+write_colr",indexed)
            data=decode(indexed)
            if abs(data["bytes"]-path.stat().st_size)>8192:
                raise ValueError(f"Unexpected stream size change in {path.name}")
            indexed.replace(path)
    tall=path.parent.name=="Vertical"
    if (data["width"],data["height"])!=((1080,1920) if tall else (1920,1080)):
        raise ValueError(path)
    if tall and data["frames"]!=450:
        raise ValueError("Social edit must run exactly 15 seconds")
    return data


def verify(sections):
    cache=WORK/"probes.json"
    report=json.loads(cache.read_text()) if cache.exists() else {}
    for path in sorted(PACK.rglob("*.mp4")):
        key=path.relative_to(PACK).as_posix()
        if sections and path.parent.name not in sections:
            continue
        data=audit(path)
        report[key]=data
        print(f'{key}  {data["frames"]} frames   {data["lufs"]} LUFS   {data["peak"]} dBTP',flush=True)
        cache.write_text(json.dumps(report,indent=2)+"\n")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sections",nargs="*")
    verify(parser.parse_args().sections)
