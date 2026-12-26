#!/usr/bin/env python3
"""Record the Ultra weather survey or a district walk with the desktop stereo mixer."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile


def record(build, target, ffmpeg, district=None):
    target.mkdir(parents=True, exist_ok=True)
    base = [str(build / 'district-survey'), str(build / 'assets') + '/']
    run = [ffmpeg, '-hide_banner', '-nostdin', '-v', 'error', '-y']
    if district:
        name = 'Blackpine Works' if district == 'blackpine' else 'Highcross'
        plan = Path(__file__).resolve().parents[1] / 'design/maps' / district / 'walk.txt'
        ticks = sum(int(row.split()[1]) for row in plan.read_text().splitlines() if row.strip())
        survey = [district + '-film', plan]
        title = f'Dead Current | {name}, 1991'
        description = 'An empty district. Ultra game capture and stereo field mix. Lightning.'
        filename = district.capitalize() + '.mp4'
        rate, buffer = '12500k', '24000k'
        fade = f'fade=t=in:d=0.36,fade=t=out:st={ticks / 60 - .84:.6f}:d=0.83'
        picture = 'vflip,' + fade
        sound = 'volume=8dB,' + fade.replace('fade', 'afade')
    else:
        subprocess.run([*base, str(target) + '/', '--survey', 'weather'], check=True)
        ticks = 72 * 60
        survey = ['weather-film']
        title = 'Dead Current | Weather over the floodplain'
        description = 'Ultra game capture and live stereo mix. Three lightning flashes.'
        filename = 'Dead-Current-Weather.mp4'
        rate, buffer = '7900k', '14000k'
        picture, sound = 'vflip', 'volume=6dB'

    # The raw frames go straight through a pipe so this also fits on laptops.
    with tempfile.TemporaryDirectory(dir=target) as scratch:
        pipe = Path(scratch) / 'front.rgba'
        os.mkfifo(pipe)
        video = Path(scratch) / 'film.mp4'
        track = Path(scratch) / 'front.f32'
        encoder = subprocess.Popen([
            *run, '-f', 'rawvideo', '-video_size', '1920x1080', '-pixel_format', 'rgba',
            '-framerate', '30', '-i', pipe, '-vf', picture, '-pix_fmt', 'yuv420p',
            '-c:v', 'libx264', '-threads', '4', '-preset', 'veryfast', '-crf', '18',
            '-maxrate', rate, '-bufsize', buffer, video])
        try:
            subprocess.run([*base, scratch + '/', '--survey', *survey],
                           check=True, timeout=1800)
            if encoder.wait(timeout=60):
                raise RuntimeError('Video encode failed')
        finally:
            if encoder.poll() is None:
                encoder.kill()
                encoder.wait()
        if track.stat().st_size != ticks*800*2*4:
            raise RuntimeError('Incomplete stereo track')
        subprocess.run([
            *run, '-i', video, '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', track,
            '-map', '0:v', '-map', '1:a', '-c:v', 'copy', '-af', sound,
            '-c:a', 'aac', '-b:a', '256k', '-movflags', '+faststart',
            '-metadata', 'title=' + title, '-metadata', 'comment=' + description,
            target / filename], check=True)
        if not district:
            track.replace(target / 'front.f32')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=Path('build/raids'))
    parser.add_argument('--out', type=Path)
    parser.add_argument('--ffmpeg', default='ffmpeg')
    choice = parser.add_mutually_exclusive_group()
    for district in ('blackpine', 'highcross'):
        choice.add_argument('--' + district, dest='district', action='store_const', const=district,
                            help='film the ' + district + ' field guide')
    args = parser.parse_args()
    default = args.build if args.district else Path('captures/local/weather/mix')
    record(args.build, args.out or default, args.ffmpeg, args.district)
