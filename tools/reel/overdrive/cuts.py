"""Shared frame clock, build catalogue and output settings for Overdrive."""
from dataclasses import dataclass
from pathlib import Path
import json
import os
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
WORK = ROOT / 'build/overdrive'
OUT = ROOT / 'captures/local/overdrive'
FPS = 30
HZ = 48000
TICK = HZ // FPS
FF = os.getenv('FFMPEG') or shutil.which('ffmpeg') or str(next(
    (ROOT / 'build/turntable-tools/imageio_ffmpeg/binaries').glob('ffmpeg-*'), 'ffmpeg'))
CAT = json.loads((WORK / 'lineup.json').read_text())
GUNS = CAT['builds']
LOOPS = 144


@dataclass(frozen=True)
class Cut:
    name: str
    tall: bool
    intro: int
    hold: int
    reprise: int
    finish: int
    stem: str

    @property
    def shape(self):
        return (1080, 1920) if self.tall else (1920, 1080)

    @property
    def end_cards(self):
        return self.intro + len(GUNS) * self.hold

    @property
    def closing(self):
        return self.end_cards + self.reprise

    @property
    def length(self):
        return self.closing + self.finish

    @property
    def locks(self):
        if not self.intro:
            return []
        return [round(v['frameAt'] * self.intro / 240 + 1e-9) for v in GUNS[0]['mounting']]

    @property
    def master(self):
        return OUT / (self.stem + '.mp4')

    @property
    def share(self):
        return OUT / 'Share' / (self.stem + '-Share.mp4')


def manifest():
    for line in (HERE / 'edits.tsv').read_text().splitlines():
        if not line.strip() or line.startswith('#'):
            continue
        name, vertical, *args, stem = line.split()
        yield Cut(name, bool(int(vertical)), *map(int, args), stem)


EDITS = {cut.name: cut for cut in manifest()}


def loop_name(i):
    gun = GUNS[i]
    return f"{i+1:02d}-{gun['name']}-{gun['title'].replace(' ', '-')}"


def ffmpeg(*args, **kwargs):
    return subprocess.run([FF, '-hide_banner', '-nostdin', '-y', *map(str, args)],
                          cwd=ROOT, check=True, **kwargs)
