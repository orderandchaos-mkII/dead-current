"""Edit decision list for Live Fire. Picture and sound share this clock."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

BASE = Path(__file__).resolve().parents[3]
OUT = BASE / 'captures/local/weapon-promo/Night-Shift'
RAW = OUT / 'negative'
WORK = BASE / 'build/weapon-promo'
WORK.mkdir(parents=True, exist_ok=True)
FPS, HZ, BAR = 60, 48000, 96
TOTAL = 24 * BAR
SPF = HZ // FPS
TITLE, LOGO = 192, 2112


@dataclass(frozen=True)
class Shot:
    at: int
    who: str
    lens: str
    tick: int
    slow: int = 1
    tall: str = ''

    def frame(self, n):
        return self.tick + (n - self.at) // self.slow

    def roll(self, vertical=False):
        return self.who + '-' + (self.tall if vertical and self.tall else self.lens)


# The first unit and the tracking unit share the same numbered ticks.
# Preserve continuous movement at the cuts even when changing speed.
CUT = [
    Shot(0, 'vesper', 'bore', 17),
    Shot(24, 'vesper', 'pov', 41),
    Shot(72, 'vesper', 'low', 89),
    Shot(96, 'vesper', 'pov', 113),
    Shot(144, 'vesper', 'pov', 161),
    Shot(192, 'intro', 'strips', 0),
    Shot(288, 'lumen', 'left', 9),
    Shot(336, 'lumen', 'pov', 57),
    Shot(372, 'lumen', 'near', 93),
    Shot(396, 'lumen', 'pov', 117),
    # One uninterrupted magazine, with a cut from the muzzle to the Halo.
    Shot(480, 'kite', 'sightline', 7),
    Shot(522, 'kite', 'pov', 49),
    Shot(570, 'kite', 'sidearm', 97),
    Shot(594, 'kite', 'iris', 121),
    Shot(618, 'kite', 'pov', 145),
    Shot(672, 'breaker', 'pov', 6),
    Shot(744, 'breaker', 'opposite', 78),
    Shot(756, 'breaker', 'opposite', 90, 2),
    Shot(780, 'breaker', 'pov', 102),
    Shot(828, 'breaker', 'orbit', 150, 2),
    # The four lock-ups lead to a two-beat pause at the scope.
    Shot(864, 'breaker', 'pov', 213),
    Shot(888, 'kite', 'pov', 178),
    Shot(912, 'morrow', 'pov', 207),
    Shot(936, 'lumen', 'pov', 225),
    Shot(960, 'keel', 'pov', 9),
    Shot(1056, 'keel', 'ride', 0),
    Shot(1128, 'keel', 'near', 108, 2),
    Shot(1170, 'keel', 'pov', 129),
    Shot(1200, 'morrow', 'pov', 11),
    Shot(1248, 'morrow', 'rail', 59, tall='follow'),
    Shot(1296, 'morrow', 'pov', 107),
    Shot(1320, 'morrow', 'near', 131, 2),
    Shot(1344, 'morrow', 'pov', 143),
    Shot(1392, 'shrike', 'bore', 10),
    Shot(1428, 'shrike', 'pov', 46),
    Shot(1464, 'shrike', 'rail', 82, 2),
    Shot(1512, 'shrike', 'low', 106, 2),
    Shot(1560, 'shrike', 'low', 130),
    Shot(1584, 'toll', 'pov', 14),
    Shot(1626, 'toll', 'rail', 56),
    Shot(1668, 'toll', 'pov', 98),
    Shot(1764, 'toll', 'orbit', 194),
    Shot(1780, 'toll', 'pov', 210),
    Shot(1788, 'toll', 'track', 218),
    Shot(1824, 'kiln', 'low', 11, 2),
    Shot(1872, 'kiln', 'back', 35),
    Shot(1920, 'kiln', 'opposite', 83),
    Shot(1944, 'kiln', 'opposite', 107, 2),
    Shot(1992, 'kiln', 'pov', 131),
    Shot(2064, 'kiln', 'low', 203, 2),
    Shot(LOGO, 'outro', 'arms', 0),
    Shot(TOTAL, 'end', '', 0)
]

# The name enters over the first shot and leaves before the finishing hit.
NAMES = [
    (12, 129, 'VESPER', 'PULSE CARBINE', '58f4ec'),
    (291, 409, 'LUMEN', 'PULSE RIFLE', '76ffc0'),
    (483, 594, 'KITE', 'PULSE PISTOL', '72cfff'),
    (675, 785, 'BREAKER', 'PUMP SHOTGUN', 'ffbf4e'),
    (962, 1054, 'KEEL', 'PRECISION RIFLE', 'a8afff'),
    (1202, 1318, 'MORROW', 'LONGSLIDE PISTOL', 'ff885a'),
    (1394, 1504, 'SHRIKE', 'COMPACT SMG', 'ff649f'),
    (1586, 1697, 'TOLL', 'TWIN SHOTGUN', 'ff6462'),
]


def cuts():
    return zip(CUT, CUT[1:])


def capture_plan():
    """Only expose frames used in either layout, including the cover and split screen."""
    rolls = {}
    for a, b in cuts():
        if a.who in ('intro', 'outro'):
            continue
        for tall in (False, True):
            rolls.setdefault(a.roll(tall), set()).update(range(a.tick, a.frame(b.at)))
    for roll, start, end in [('lumen-pov', 169, 273), ('vesper-pov', 161, 255),
                             ('morrow-pov', 151, 259), ('kiln-low', 188, 189)]:
        rolls[roll].update(range(start, end))
    for roll, frames in rolls.items():
        run = sorted(frames)
        start = run[0]
        for p, q in zip(run, run[1:]+[run[-1]+2]):
            if p+1 < q:
                yield (*roll.split('-'), start, p+1, 1)
                start = q


def charts():
    with (WORK / 'takes.txt').open('w') as f:
        for row in capture_plan():
            print(*row, file=f)
    for vertical in (False, True):
        with (WORK / ('portrait.txt' if vertical else 'wide.txt')).open('w') as f:
            for now, after in cuts():
                assert after.at > now.at and (after.at-now.at) % now.slow == 0
                print(now.at, after.at, now.roll(vertical), now.tick, now.slow, file=f)
    with (WORK / 'names.txt').open('w') as f:
        for first, end, name, kind, colour in NAMES:
            print(first, end, name, colour, kind, file=f)


if __name__ == '__main__':
    charts()
    print(f'{TOTAL} frames, {TOTAL/FPS:g} s')
