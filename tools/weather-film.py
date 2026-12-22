#!/usr/bin/env python3
"""Record the Ultra weather survey with the game's stereo mixer on desktop."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile


def record(build, target, ffmpeg):
    target.mkdir(parents=True, exist_ok=True)
    base = [str(build / 'district-survey'), str(build / 'assets') + '/']
    run = [ffmpeg, '-hide_banner', '-nostdin', '-v', 'error', '-y']
    subprocess.run([*base, str(target) + '/', '--survey', 'weather'], check=True)
    # The raw frames go straight through a pipe so this also fits on laptops.
    with tempfile.TemporaryDirectory(dir=target) as scratch:
        pipe = Path(scratch) / 'front.rgba'
        os.mkfifo(pipe)
        video = Path(scratch) / 'film.mp4'
        track = Path(scratch) / 'front.f32'
        encoder = subprocess.Popen([
            *run, '-f', 'rawvideo', '-video_size', '1920x1080', '-pixel_format', 'rgba',
            '-framerate', '30', '-i', pipe, '-vf', 'vflip', '-pix_fmt', 'yuv420p',
            '-c:v', 'libx264', '-threads', '4', '-preset', 'veryfast', '-crf', '18',
            '-maxrate', '7900k', '-bufsize', '14000k', video])
        try:
            subprocess.run([*base, scratch + '/', '--survey', 'weather-film'],
                           check=True, timeout=1800)
            if encoder.wait(timeout=60):
                raise RuntimeError('Video encode failed')
        finally:
            if encoder.poll() is None:
                encoder.kill()
                encoder.wait()
        if track.stat().st_size != 72*48000*2*4:
            raise RuntimeError('Incomplete stereo track')
        subprocess.run([
            *run, '-i', video, '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', track,
            '-map', '0:v', '-map', '1:a', '-c:v', 'copy', '-af', 'volume=6dB',
            '-c:a', 'aac', '-b:a', '256k', '-movflags', '+faststart',
            '-metadata', 'title=Dead Current | Weather over the floodplain',
            '-metadata', 'comment=Ultra game capture and live stereo mix. Three lightning flashes.',
            target / 'Dead-Current-Weather.mp4'], check=True)
        track.replace(target / 'front.f32')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=Path('build/raids'))
    parser.add_argument('--out', type=Path, default=Path('captures/local/weather/mix'))
    parser.add_argument('--ffmpeg', default='ffmpeg')
    args = parser.parse_args()
    record(args.build, args.out, args.ffmpeg)
