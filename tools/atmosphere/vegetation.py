"""Cut a private, dry foliage take into the game's mono DCA1 contact bank.

The 24 s source stays with the recording session. Only the finished bank ships.
Order within each row follows the four contact variations in Game::emit.
"""
import argparse
import math
from pathlib import Path
import struct
import wave

ROOT = Path(__file__).resolve().parents[2]
RATE = 48000
# Milliseconds. Select separate strokes and leave room for the brush to release.
CUTS = (
    ((665, 307), (1200, 382), (3370, 412), (4514, 382)),       # short grass
    ((6810, 522), (7495, 481), (9760, 552), (10545, 483)),     # dry seed heads
    ((12995, 472), (13660, 544), (15754, 526), (16440, 480)),  # broad leaves
    ((18542, 413), (19015, 432), (20020, 458), (20706, 487)),  # woody brush
)


def contact(pcm, family):
    # Mid signal, a gentle rumble cut and a darker high end on broad leaves.
    low = math.exp(-2 * math.pi * (155, 125, 88, 109)[family] / RATE)
    high = math.exp(-2 * math.pi * (6300, 11300, 3950, 8900)[family] / RATE)
    points = []
    rumble = tip = smooth = 0
    n = len(pcm) // 2
    for i in range(n):
        sample = (pcm[i*2] + pcm[i*2+1]) * 0.5
        rumble += (1 - low) * (sample - rumble)
        tip += (1 - high) * (sample - rumble - tip)
        smooth += (1 - high) * (tip - smooth)
        # A soft attack and a longer, asymmetric tail. Keep the stem clicks.
        t = min(i / (n * 0.16), (n - 1 - i) / (n * 0.38), 1.)
        points.append(smooth * math.sin(t * math.pi * 0.5)**2)
    rms = math.sqrt(sum(x*x for x in points) / n)
    if rms < 0.25:
        raise ValueError("Empty foliage stroke")
    # A single twig snap should not turn down the rest of the movement.
    # Round off only the strongest transients.
    gain = (1780, 1940, 2190, 2260)[family] / rms
    def limit(x):
        over = max(abs(x) - 17000, 0)
        if over:
            x = math.copysign(17000 + 11600*over/(11600+over), x)
        return round(x)
    return struct.pack(f"<I{n}h", n, *(limit(x * gain) for x in points))


def render(path):
    bank = bytearray(struct.pack("<4sHH", b"DCA1", RATE, len(CUTS)*4))
    with wave.open(str(path), "rb") as f:
        if (f.getframerate(), f.getnchannels(), f.getsampwidth()) != (RATE, 2, 2):
            raise ValueError("Expected a stereo PCM16 recording at 48 kHz")
        for family, strokes in enumerate(CUTS):
            for start, length in strokes:
                f.setpos(start * RATE // 1000)
                n = length * RATE // 1000
                bank.extend(contact(struct.unpack(f"<{n*2}h", f.readframes(n)), family))
    return bank


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    data = render(args.source)
    dst = ROOT / "assets/foliage.dca"
    if args.check:
        if dst.read_bytes() != data:
            raise SystemExit("The foliage bank differs from this session.")
    else:
        dst.write_bytes(data)
    print(len(data), "bytes in", dst.name)
