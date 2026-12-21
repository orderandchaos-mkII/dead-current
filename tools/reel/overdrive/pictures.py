"""Offline BGRA frames to HD Rec.709. No player, screen recording or network required."""
import argparse
import os
import subprocess

from cuts import EDITS, FPS, GUNS, LOOPS, OUT, ROOT, WORK, ffmpeg, loop_name

X264 = ['-c:v', 'libx264', '-preset', 'medium', '-profile:v', 'high', '-level:v', '4.1',
        '-pix_fmt', 'yuv420p', '-threads', os.getenv('OVERDRIVE_THREADS', '6'),
        '-color_primaries', 'bt709', '-color_trc', 'bt709', '-colorspace', 'bt709',
        '-bsf:v', 'h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1',
        '-g', '48', '-bf', '3', '-movflags', '+faststart']
FILTER = ('scale=iw:ih:flags=lanczos+accurate_rnd+full_chroma_int:'
          'in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,setsar=1')


def film(cut, start, count, output, shape, title, crf=15):
    width, height = shape
    output.parent.mkdir(exist_ok=True, parents=True)
    partial = WORK / (output.stem + '.part.mp4')
    # Both stages must succeed before replacing an existing master.
    with subprocess.Popen([WORK / 'film', cut, '--pipe', str(start), str(start + count)],
                          cwd=ROOT, stdout=subprocess.PIPE) as frames:
        try:
            ffmpeg('-v', 'error', '-f', 'rawvideo', '-pixel_format', 'bgra',
                   '-video_size', f'{width}x{height}', '-framerate', FPS, '-i', 'pipe:0',
                   '-an', '-vf', FILTER, *X264, '-crf', crf, '-metadata', 'title=' + title,
                   partial, stdin=frames.stdout)
        finally:
            frames.stdout.close()
        if frames.wait():
            raise RuntimeError(f'Failed to render {cut}')
    partial.replace(output)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('cuts', nargs='*', default=[*EDITS, 'loops'])
    parser.add_argument('--loop', type=int, choices=range(1, len(GUNS) + 1))
    args = parser.parse_args()
    for name in args.cuts:
        if name == 'loops':
            for i, gun in enumerate(GUNS):
                if args.loop is not None and i != args.loop - 1:
                    continue
                film(name, i * LOOPS, LOOPS, OUT / 'Loops' / (loop_name(i) + '.mp4'),
                     (1920, 1080), 'Dead Current / ' + gun['name'] + ' / ' + gun['title'], 16)
        else:
            cut = EDITS[name]
            film(name, 0, cut.length, WORK / (name + '.mp4'), cut.shape, cut.stem)


if __name__ == '__main__':
    main()
