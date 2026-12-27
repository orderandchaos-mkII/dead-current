"""Cut the two dry mono tin sounds into a little-endian DCA1 bank."""
import argparse
from pathlib import Path
import struct
import wave

ROOT = Path(__file__).resolve().parents[2]
RATE = 48000
CUTS = ((312, 190), (1000, 1490))  # milliseconds, impact then roll


def render():
    bank = bytearray(struct.pack("<4sHH", b"DCA1", RATE, len(CUTS)))
    with wave.open(str(Path(__file__).with_name("aluminium.wav")), "rb") as source:
        if (source.getframerate(), source.getnchannels(), source.getsampwidth()) != (RATE, 1, 2):
            raise ValueError("Expected mono 48 kHz S16 PCM")
        for start, duration in CUTS:
            source.setpos(start * RATE // 1000)
            n = duration * RATE // 1000
            pcm = struct.unpack(f"<{n}h", source.readframes(n))
            # Ease at both joins, including the loop seam.
            samples = [round(x * min(i, n-1-i, 650) / 650) for i, x in enumerate(pcm)]
            bank.extend(struct.pack(f"<I{n}h", n, *samples))
    return bank


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--check", action="store_true")
    dst = ROOT / "assets/tin.dca"
    data = render()
    if args.parse_args().check:
        if dst.read_bytes() != data:
            raise SystemExit("Out of date tin bank. Run python3 tools/atmosphere/foley.py")
    else:
        dst.write_bytes(data)
    print(f"{len(data)} bytes in {dst.name}")
