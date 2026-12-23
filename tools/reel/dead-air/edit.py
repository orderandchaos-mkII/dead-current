"""Dead Current / Dead air. Thirty frame timeline, sixty tick camera."""
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
WORK = ROOT / "build/dead-air"
FPS = 30
FRAMES = FPS * 46


@dataclass(frozen=True)
class Shot:
    at: int
    length: int
    roll: str
    lens: str
    tick: int
    stride: int

    def camera(self):
        return f"{self.roll} {self.lens} {self.tick} {self.tick + self.length * self.stride} {self.stride}"

    @property
    def sound(self):
        # The second half of this take starts after 180 ticks in the inventory.
        return self.tick + (180 if self.roll == "job" and self.lens != "kit" else 0)


# In points. No speed interpolation. A stride of one exposes every tick at half speed.
cuts = [
    (   0, "phone",   "line",     22, 2),
    (  34, "desk",    "reel",     16, 2),
    (  75, "run",     "in",      154, 2),
    ( 126, "choir",   "B",         7, 2),
    ( 150, "front",   "air",      20, 1),   # Mara
    ( 270, "run",     "face",      3, 1),
    ( 330, "bench",   "parts",     5, 2),
    ( 390, "crane",   "yard",     17, 2),
    ( 450, "run",     "track",    12, 2),
    ( 473, "run",     "clock",    54, 2),
    ( 525, "desk",    "tape",     34, 2),
    ( 555, "job",     "kit",      10, 2),
    ( 630, "lumen",   "bore",      2, 1),   # outside the mill
    ( 666, "lumen",   "impact",   38, 2),
    ( 681, "lumen",   "hud",      68, 2),
    ( 732, "lumen",   "pov",     187, 2),
    ( 765, "hart",    "H",         7, 2),
    ( 786, "hart",    "E",        49, 1),
    ( 810, "hart",    "I",        73, 1),
    ( 825, "vesper",  "pov",      16, 2),
    ( 857, "vesper",  "impact",   80, 2),
    ( 873, "vesper",  "pov",     112, 2),
    ( 885, "moth",    "A",        12, 2),
    ( 911, "bell",    "B",        32, 2),
    ( 938, "breaker", "pov",      25, 2),
    ( 975, "kiln",    "shoulder", 18, 2),
    ( 997, "kiln",    "pov",     102, 2),
    (1035, "choir",   "C",        29, 2),
    (1056, "choir",   "G",        86, 2),
    (1080, "job",     "high",     20, 2),   # Dust Lane
    (1110, "job",     "circle",  147, 2),
    (1140, "job",     "hud",     240, 2),
    (1185, "job",     "leap",    338, 1),
    (1215, "job",     "through", 362, 1),
    (1221, "black",   "cut",       0, 1),
    (1230, "pier",    "eclipse",  24, 2),
]
shots = [Shot(at, (cuts[i+1][0] if i+1 < len(cuts) else FRAMES) - at, *args)
         for i, (at, *args) in enumerate(cuts)]
assert shots[0].at == 0 and all(s.length > 0 for s in shots)

# Vertical negative uses the same ticks, a different camera gate and a fresh dub.
# Each pair is the edit point in the short followed by its in-point in the trailer.
short = [(0,271), (36,351), (75,651), (90,393), (126,480),
         (171,695), (207,825), (229,857), (244,790), (264,813),
         (276,1056), (300,1154), (331,1189), (357,1218), (360,1260)]
spot = [(0,271), (36,351), (75,651), (90,681), (165,390), (405,765), (615,1035)]


def conform(sequence, duration):
    """Make a frame map for the printer and matching production-sound regions."""
    selected, picture = [], []
    for i, (start, frame) in enumerate(sequence):
        stop = sequence[i+1][0] if i+1 < len(sequence) else duration
        assert len(selected) == start
        while start < stop:
            source = next(s for s in shots if s.at <= frame < s.at + s.length)
            span = min(stop-start, source.at+source.length-frame)
            picture.append(Shot(start, span, source.roll, source.lens,
                                source.tick + source.stride*(frame-source.at), source.stride))
            selected.extend(range(frame, frame+span))
            start += span
            frame += span
    assert len(selected) == duration
    return selected, picture


short_frames, social = conform(short, FPS*15)
spot_frames, commercial = conform(spot, FPS*30)


def write():
    WORK.mkdir(exist_ok=True, parents=True)
    (WORK / "plan.txt").write_text("".join(s.camera() + "\n" for s in shots if s.roll != "black"))
    (WORK / "portrait.txt").write_text("".join(s.camera() + "\n" for s in social if s.roll != "bench"))
    for label, sequence in (("portrait",short_frames), ("spot",spot_frames)):
        (WORK / f"{label}-edit.txt").write_text("".join(f"{f}\n" for f in sequence))
    with (WORK / "edit.txt").open("w") as f:
        for s in shots:
            for i in range(s.length):
                print(s.roll, s.lens, s.tick + i*s.stride, i, s.length, file=f)


if __name__ == "__main__":
    write()
