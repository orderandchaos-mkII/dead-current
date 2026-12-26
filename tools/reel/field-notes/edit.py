#!/usr/bin/env python3
"""Frame-accurate cut lists for Field Notes. One stereo game mix per timeline."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from tempfile import TemporaryDirectory

from record import PACK, QUIET, RATE, WORK, finish, mixdown, run, video

FPS = 30
SAMPLES = RATE // FPS


def timecode(frames):
    return f"{frames/FPS:.7f}"


@dataclass
class Cut:
    file: str
    first: int
    end: int
    db: float

    @property
    def source(self):
        if self.file.startswith("@"):
            return WORK/"edits"/"Assembly"/(self.file[1:]+".mp4")
        if self.file.startswith("V-"):
            return WORK/"edits"/"Portrait"/(self.file+".mp4")
        return PACK/(self.file+".mp4")

    @property
    def count(self):
        return self.end-self.first


class Edit:
    def __init__(self, name, section="Promos"):
        self.name, self.section = name, section
        self.tall = section=="Vertical"
        self.cuts = []
        self.titles = []
        self.frame = 0

    def shot(self, source, first, end, level=0):
        if not 0<=first<end:
            raise ValueError((first, end))
        self.cuts.append(Cut(source, first, end, level))
        self.frame += end-first
        return self

    def label(self, name, duration, delay=0):
        self.titles.append((name, self.frame+delay, duration))
        return self

    def describe(self, writer):
        f=0
        for c in self.cuts:
            writer.writerow([self.section, self.name, f, f+c.count, c.file.replace("@",""), c.first, c.end, c.db])
            f+=c.count

    def export(self):
        dest=PACK/self.section/(self.name+".mp4")
        print(f"{self.section}/{self.name}  {self.frame} frames  {self.frame/FPS:.2f}s",flush=True)
        args,graph,links=[],[],[]
        for i,c in enumerate(self.cuts):
            if not c.source.exists():
                raise FileNotFoundError(c.source)
            args.extend(["-threads","2","-ss",timecode(c.first),"-t",timecode(c.count+1),"-i",c.source])
            # Timestamp zero is the first decoded frame. Audio is cut in
            # 1600-sample blocks. A short ramp removes edit clicks.
            graph.append(f"[{i}:v]trim=end_frame={c.count},setpts=PTS-STARTPTS,setsar=1[v{i}]")
            graph.append(f"[{i}:a]aresample=48000:async=1:first_pts=0,apad,"
                         f"atrim=end_sample={c.count*SAMPLES},asetpts=N/SR/TB,volume={c.db}dB,"
                         f"afade=in:ns=490,afade=out:ss={c.count*SAMPLES-940}:ns=940[a{i}]")
            links.append(f"[v{i}][a{i}]")
        graph.append("".join(links)+f"concat=n={len(links)}:v=1:a=1[v0all][mixed]")
        graph.append("[v0all]fps=30,format=yuv420p[base]")
        now="base"
        # Transparent credits are typeset once. The film itself stays in
        # its native frame and its original colour space.
        for j,(name,start,duration) in enumerate(self.titles):
            if start<0 or start+duration>self.frame:
                raise ValueError((name,start,duration))
            art=WORK/"cards"/(name+".png")
            n=j+len(self.cuts)
            hold=name=="wardrobe"
            args.extend(["-threads","1","-loop","1","-framerate","30","-t",timecode(duration),"-i",art])
            fade="" if hold else (f"fade=in:start_frame=0:nb_frames=5:alpha=1,"
                                  f"fade=out:start_frame={duration-9}:nb_frames=8:alpha=1,")
            graph.append(f"[{n}:v]format=rgba,{fade}setpts=PTS-STARTPTS+{start}/30/TB[card{j}]")
            x="0" if hold or name in ("end","short","four","v-four") else (
                f"'-50*pow(1-clip((t-{timecode(start)})*4,0,1),3)'")
            graph.append(f"[{now}][card{j}]overlay=x={x}:y=0:repeatlast=0:eof_action=pass[o{j}]")
            now=f"o{j}"
        graph.append(f"[{now}]fade=in:n=4,fade=out:s={self.frame-9}:n=8[out]")
        with TemporaryDirectory(dir=WORK,prefix="edit-"+self.name+"-") as folder:
            silent=Path(folder)/"picture.mp4"
            stereo=Path(folder)/"mix.f32"
            movie=Path(folder)/"film.mp4"
            run(*QUIET,*args,"-filter_complex_threads","5","-filter_complex",";".join(graph),
                "-map","[out]","-an",*video(17,"10M" if self.tall else "11M","medium"),silent,
                "-map","[mixed]","-vn","-c:a","pcm_f32le","-ar",RATE,"-ac","2","-f","f32le",stereo)
            if stereo.stat().st_size != 2*4*SAMPLES*self.frame:
                raise ValueError(f"Incorrect length for {stereo}")
            mixdown(silent,stereo,movie,self.frame,self.name,-16,.52,.4)
            finish(movie,dest)
