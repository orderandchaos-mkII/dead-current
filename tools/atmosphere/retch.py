"""Cut the ElevenLabs library performances into the raider's 48 kHz mono bank.

Offline edit only. Supply a local folder of source takes, named as follows.
The build and game only need the finished assets/retch.dca.

  heave.ogg   https://api.elevenlabs.io/v1/shared-sound-generations/YKHrYIzqJwQ2tLTbXBP5/audio
  floor.ogg   https://api.elevenlabs.io/v1/shared-sound-generations/Pq4CUHmHAyqpc4iH6o30/audio
  throat.ogg  https://api.elevenlabs.io/v1/shared-sound-generations/5JDuFpgy2TMQOndRvdUb/audio
  cough.mp3   https://eleven-public-cdn.elevenlabs.io/payloadcms/xbecxhu0lvk.mp3
  wheeze.mp3  https://eleven-public-cdn.elevenlabs.io/payloadcms/1mn2w3qotve.mp3
  retch.mp3   https://eleven-public-cdn.elevenlabs.io/payloadcms/y33x6tht39-barf-sfx-1.mp3
  drip.mp3    https://eleven-public-cdn.elevenlabs.io/payloadcms/2rni39r3klz-barf-sfx-3.mp3
  gasp.mp3    https://eleven-public-cdn.elevenlabs.io/payloadcms/ufhmcwzjm0i-barf-sfx-5.mp3
"""
import argparse
import array
import math
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
RATE = 48000
MS = RATE // 1000


def cut(folder, ffmpeg, name, start, end, pitch, level, offset=0, attack=9):
    """Trim in source ms. Set the loudest 60 ms to level dB before layering."""
    filters = (f"atrim=start={start/1000}:end={end/1000},asetpts=PTS-STARTPTS,"
               f"aresample={RATE},asetrate={round(RATE*pitch)},aresample={RATE},"
               "highpass=f=83,lowpass=f=14200")
    raw = subprocess.check_output([ffmpeg, "-nostdin", "-v", "error", "-i", str(folder/name),
                                   "-ac", "1", "-af", filters, "-f", "f32le", "-"])
    samples = array.array("f", raw)
    if sys.byteorder == "big":
        samples.byteswap()
    if abs(len(samples) - (end-start)*MS/pitch) > 2*MS:
        raise ValueError(f"Short take in {name}")
    window = 60*MS
    power = max(sum(v*v for v in samples[i:i+window]) for i in range(0,len(samples),window//2))
    gain = 10**(level/20)*math.sqrt(window/power)
    n = len(samples)
    return [0.0]*(offset*MS) + [x*gain*min(1, i/(attack*MS), (n-1-i)/(36*MS))
                               for i,x in enumerate(samples)]


def layer(*parts):
    mix = [0.0]*max(map(len,parts))
    for stem in parts:
        for i, x in enumerate(stem):
            mix[i] += x
    # Ease the occasional sharp transient into headroom for the room return.
    pcm = [round(30000*math.tanh(v)) for v in mix]
    return struct.pack(f"<I{len(pcm)}h", len(pcm), *pcm)


def render(folder, ffmpeg):
    def take(*args):
        return cut(folder, ffmpeg, *args)

    # Order in retch.hpp. Breathing and throat layers stay on the vocal path.
    # Both hits start on contact with the ground, outside the mask.
    clips = [
        layer(take("gasp.mp3", 68, 628, .94, -21)),
        layer(take("gasp.mp3", 107, 675, 1.12, -22)),
        layer(take("heave.ogg", 1294, 2090, 1.01, -10),
              take("floor.ogg", 786, 1280, .96, -21, 241),
              take("wheeze.mp3", 801, 1170, 1.02, -27, 553)),
        layer(take("retch.mp3", 1230, 1720, .91, -10),
              take("heave.ogg", 1820, 2470, 1.09, -18, 186),
              take("wheeze.mp3", 776, 1186, 1.11, -25, 579)),
        layer(take("throat.ogg", 16480, 16920, .93, -11),
              take("heave.ogg", 1810, 2440, 1.05, -19, 190),
              take("throat.ogg", 11088, 11480, 1.05, -25, 545)),
        layer(take("cough.mp3", 670, 1150, .94, -11),
              take("floor.ogg", 778, 1280, 1.04, -19, 175),
              take("throat.ogg", 11062, 11425, 1.02, -27, 523)),
        layer(take("wheeze.mp3", 360, 718, .967, -13),
              take("heave.ogg", 1825, 2475, 1.14, -20, 141)),
        layer(take("wheeze.mp3", 0, 391, .96, -13, 27, 131),
              take("floor.ogg", 797, 1270, .92, -19, 159)),
        layer(take("throat.ogg", 9410, 10130, .94, -12),
              take("floor.ogg", 808, 1240, 1.09, -21, 204)),
        layer(take("throat.ogg", 18390, 18880, .97, -13),
              take("heave.ogg", 1835, 2420, 1.19, -20, 143)),
        layer(take("floor.ogg", 1760, 2420, .93, -21),
              take("heave.ogg", 2040, 2480, .94, -23),
              take("drip.mp3", 645, 1595, 1.01, -28, 139)),
        layer(take("floor.ogg", 3205, 3910, .95, -26),
              take("drip.mp3", 868, 1900, 1.04, -24, 13)),
        layer(take("wheeze.mp3", 746, 1210, 1.06, -23),
              take("wheeze.mp3", 1180, 1750, 1.05, -20, 368)),
        layer(take("throat.ogg", 10887, 11050, .96, -22),
              take("throat.ogg", 11055, 11539, .91, -22, 139)),
    ]
    return struct.pack("<4sHH", b"DCA1", RATE, len(clips))+b"".join(clips)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sources", type=Path, nargs="?",
                        default=ROOT/"captures/local/audio/elevenlabs-rejection")
    parser.add_argument("--ffmpeg", default="ffmpeg")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    dst = ROOT/"assets/retch.dca"
    bank = render(args.sources, args.ffmpeg)
    if args.check:
        if dst.read_bytes() != bank:
            raise SystemExit("Rebuild assets/retch.dca")
    else:
        dst.write_bytes(bank)
