"""Build the field reel and locked A/B loops with the private native renderer.

Use from the repository root. RGBA goes straight to FFmpeg. Each A/B pair
is encoded into one video so both views always share exactly one clock.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

# Shot, in tick, out tick, gain in dB relative to game mix
EDIT = [('door', 0, 300, 8), ('road', 0, 450, -1),
        ('witness', 180, 450, 0), ('street', 0, 450, -2)]
FIELD = [('forest', 0, 300, 8), ('yard', 15, 255, 7), ('shop', 32, 272, 7),
         ('clear', 0, 120, 5), ('patchy', 0, 120, 5), ('fog', 0, 150, 5)]
PRINTS = [('standing', 0, 190, 5), ('paper', 0, 174, 5), ('print', 30, 153, 5)]
ROOMS = [('inside', 0, 183, -2), ('works', 164, 427, -2), ('upstairs', 27, 199, -2)]
DOORS = [('grocer', 32, 298, 4), ('shutter', 0, 423, 5), ('awning', 59, 291, 5)]
VISOR = [('dayrain', 0, 900, 3)]
SIDEARM = [('sidearm', 0, 450, -2)]

# Key, shot, first tick, exclusive last tick, alternate shot or bit removed in A
PAIRS = [('wind', 'door', 45, 270, 'still-door'), ('wake', 'road', 72, 246, 2),
         ('barrel', 'road', 231, 447, 8), ('glass', 'street', 226, 418, 16),
         ('leaves','forest', 50, 266, 'still-forest'), ('dust','shop', 52, 250, 'still-shop'),
         ('fogbank','fog', 0, 120, 'clear'), ('paper','standing', 56, 176, 'still-standing')]
COLOUR = ['-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709']
ENCODE = ['-c:v', 'libx264', '-preset', 'fast', '-profile:v', 'high', '-pix_fmt', 'yuv420p', '-g', '120']
FAST = ['-movflags', '+faststart']
FRAMESIZE = '1152x648'


def clip_filter(start, end, width):
    return (f'trim=start_frame={start}:end_frame={end},setpts=PTS-STARTPTS,'
            f'vflip,scale={width}:-2:flags=lanczos:out_color_matrix=bt709,format=yuv420p')


def shoot(build, ff, scene, layers, end, outputs, audio=None):
    args = [build/'atmosphere-probe', str(build/'assets')+'/', scene, layers, 1920, 6,
            end, 384, 'pipe']
    if audio:
        args.append(audio)
    with subprocess.Popen(list(map(str, args)), stdout=subprocess.PIPE) as game:
        try:
            subprocess.run([*ff, '-f', 'rawvideo', '-pixel_format', 'rgba', '-video_size',
                            '1920x1080', '-framerate', '60', '-i', 'pipe:0', *outputs],
                           stdin=game.stdout, check=True)
        finally:
            game.stdout.close()
        if game.wait():
            raise RuntimeError(f'Render failed for {scene}, mask {layers}')
    if audio and audio.stat().st_size != end*800*8:
        raise ValueError(f'Incorrect audio length for {scene}')


def raw_output(tmp, key, label, start, end):
    return ['-map', '0:v', '-vf', clip_filter(start, end, 1152), '-r:v', '60', '-f', 'rawvideo',
            tmp/f'{key}-{label}.yuv']


def pair(ff, tmp, key, total, dest):
    raw = ['-f', 'rawvideo', '-pix_fmt', 'yuv420p', '-video_size', FRAMESIZE,
           '-framerate', '30', '-i']
    files = [tmp/f'{key}-{side}.yuv' for side in ('off', 'on')]
    lengths = [f.stat().st_size / (1152*648*3//2) for f in files]
    if lengths != [total, total]:
        raise ValueError(f'Incorrect A/B frame count for {key}, wanted {total}, got {lengths}')
    subprocess.run([*ff, *raw, files[0], *raw, files[1], '-filter_complex', '[0:v][1:v]vstack',
                    '-an', *ENCODE, '-r:v', '30', '-crf', '19', *COLOUR, *FAST, dest/f'{key}.mp4'], check=True)
    for f in files:
        f.unlink()


def drying(build, ff, tmp, dest):
    """Two continuous weather transitions at three times normal speed."""
    font = 'docs/fonts/OverpassMono-Bold.ttf'
    def label(text, x, colour, when='1'):
        return (f"drawtext=fontfile={font}:text='{text}':fontsize=26:fontcolor=0x{colour}:"
                f"x={x}:y=923:enable='{when}'")
    takes = [('drysky', 'CLEARING SKY', 599, 1872), ('coverrain', 'UNDER THE AWNING', 372, 1728)]
    for shot, title, stop, end in takes:
        filters = ['framestep=3', 'setpts=N/(60*TB)', 'vflip',
                   'scale=1600:900:flags=lanczos:out_color_matrix=bt709', 'format=yuv420p',
                   'pad=1600:970:0:0:0x0a151c', label(title, 36, 'e6edf5'),
                   label('RAIN REACHES GLASS', 554, '94cdff', f'lt(n,{stop/3})'),
                   label('NO NEW DROPS', 554, '80f4da', f'gte(n,{stop/3})'),
                   label(r'%{eif\:n/20\:d\:2} s   /   3x', 1340, 'e6edf5')]
        shoot(build, ff, shot, 31, end, ['-vf', ','.join(filters), '-an', '-r:v', '60',
              *ENCODE, '-crf', '16', *COLOUR, tmp/f'{shot}.mp4'])
    playlist = tmp/'takes.txt'
    playlist.write_text(''.join(f"file '{shot}.mp4'\n" for shot, *_ in takes))
    subprocess.run([*ff, '-f', 'concat', '-i', playlist, '-c', 'copy', *FAST,
                    dest/'drying.mp4'], check=True)


def edit(ff, tmp, dest, shots, name):
    playlist = tmp/'clips.txt'
    playlist.write_text(''.join(f"file '{scene}.mp4'\n" for scene, *_ in shots))
    sources, filters, mix = [], [], ''
    for i, (scene, start, end, gain) in enumerate(shots, 1):
        sources.extend(['-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', tmp/f'{scene}.f32'])
        filters.append(f'[{i}:a]atrim=start_sample={start*800}:end_sample={end*800},'
                       f'asetpts=PTS-STARTPTS,volume={gain}dB,afade=t=in:d=0.045,'
                       f'afade=t=out:st={(end-start)/60-.16:.4f}:d=0.16[a{i}]')
        mix += f'[a{i}]'
    filters.append(f'{mix}concat=n={len(shots)}:v=0:a=1,alimiter=limit=0.84:level=0:latency=1[mix]')
    file = dest/name
    subprocess.run([*ff, '-f', 'concat', '-i', playlist, *sources, '-filter_complex',
                    ';'.join(filters), '-map', '0:v', '-map', '[mix]', '-c:v', 'copy',
                    '-c:a', 'aac', '-b:a', '192k', *FAST, file], check=True)
    if shots is not EDIT:
        return
    subprocess.run([*ff, '-ss', '7.78', '-i', file, '-frames:v', '1', '-q:v', '2',
                    dest/'crossing.jpg'], check=True)


def render(args, tmp):
    ff = [args.ffmpeg, '-hide_banner', '-loglevel', 'error', '-xerror', '-y']
    dest = args.dest
    dest.mkdir(parents=True, exist_ok=True)
    if args.drying:
        return drying(args.build, ff, tmp, dest)
    if args.gun_study:
        study = [('road', 206, 434, -2), ('street', 206, 434, -3), ('witness', 205, 433, -1)]
        for scene, a, b, _ in study:
            x, y = (334, 156) if scene=='witness' else (552, 300)
            view = (f'trim=start_frame={a}:end_frame={b},setpts=PTS-STARTPTS,vflip,'
                    f'crop=1152:648:{x}:{y},scale=1152:648:out_color_matrix=bt709,format=yuv420p')
            outputs = ['-map', '0:v', '-vf', view, '-r:v', '60', *ENCODE, '-crf', '16',
                       *COLOUR, tmp/f'{scene}.mp4']
            shoot(args.build, ff, scene, 31, b, outputs, tmp/f'{scene}.f32')
        edit(ff, tmp, dest, study, 'gun-smoke.mp4')
        return
    shots, film = (FIELD, 'field-weather.mp4') if args.field else (EDIT, 'dead-current-atmosphere.mp4')
    if args.prints:
        shots, film = PRINTS, 'torn-print.mp4'
    if args.rooms:
        shots, film = ROOMS, 'shelter.mp4'
    if args.doorways:
        shots, film = DOORS, 'doorways.mp4'
    if args.visor:
        shots, film = VISOR, 'visor.mp4'
    if args.sidearm:
        shots, film = SIDEARM, 'highcross-sidearm.mp4'
    for scene, start, end, _ in shots:
        selected = [(k, a, b, layer) for k, s, a, b, layer in PAIRS if s == scene]
        outputs = ['-map', '0:v', '-vf', clip_filter(start, end, 1600), '-r:v', '60', *ENCODE,
                   '-crf', '18', *COLOUR, tmp/f'{scene}.mp4']
        for key, a, b, _ in selected:
            outputs.extend(raw_output(tmp, key, 'on', a, b))
        shoot(args.build, ff, scene, 31, end, outputs, tmp/f'{scene}.f32')
        for key, a, b, layer in selected:
            alternate = isinstance(layer, str)
            shoot(args.build, ff, layer if alternate else scene, 31 if alternate else 31 ^ layer,
                  b, raw_output(tmp, key, 'off', a, b))
            pair(ff, tmp, key, b-a, dest)
    edit(ff, tmp, dest, shots, film)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--prints', action='store_true')
    mode.add_argument('--rooms', action='store_true')
    mode.add_argument('--doorways', action='store_true')
    mode.add_argument('--visor', action='store_true')
    mode.add_argument('--sidearm', action='store_true')
    mode.add_argument('--drying', action='store_true')
    mode.add_argument('--gun-study', action='store_true')
    mode.add_argument('--field', action='store_true')
    parser.add_argument('--ffmpeg', default=shutil.which('ffmpeg'))
    parser.add_argument('--build', type=Path, default=Path('build/raids'))
    parser.add_argument('--dest', type=Path, default=Path('design/atmosphere'))
    args = parser.parse_args()
    if not args.ffmpeg:
        parser.error('Specify --ffmpeg or install FFmpeg with libx264')
    with TemporaryDirectory(prefix='dc-atmosphere-') as folder:
        render(args, Path(folder))
