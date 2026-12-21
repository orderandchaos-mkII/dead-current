"""1080p masters and smaller 720p review copies. Both retain the full mix."""
import argparse
import os
import shutil
import subprocess
from track import ROOT, WORK, OUT, FPS, HZ, SIZES, name, ffmpeg

VIDEO = ['-c:v', 'libx264', '-preset', 'medium', '-profile:v', 'high', '-level:v', '4.1',
         '-pix_fmt', 'yuv420p', '-threads', os.getenv('STUDIO_THREADS', '6'),
         '-color_primaries', 'bt709', '-color_trc', 'bt709', '-colorspace', 'bt709',
         '-bsf:v', 'h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1',
         '-g', '60', '-bf', '3', '-movflags', '+faststart']
FILTER = ('scale=iw:ih:flags=lanczos+accurate_rnd+full_chroma_int:'
          'in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,setsar=1')


def picture(cut):
    size = '1080x1920' if cut == 'tall' else '1920x1080'
    partial = WORK / (cut+'-picture.part.mp4')
    subprocess.run([WORK/'picture', cut, '--cover'], cwd=ROOT, check=True)
    shutil.copyfile(WORK/(cut+'-cover.png'), OUT/(name(cut)+'.png'))
    print('Grading and encoding', cut, flush=True)
    with subprocess.Popen([WORK/'picture', cut, '--pipe'], cwd=ROOT,
                          stdout=subprocess.PIPE) as pipe:
        try:
            ffmpeg('-v', 'error', '-f', 'rawvideo', '-pixel_format', 'bgra',
                   '-video_size', size, '-framerate', FPS, '-i', 'pipe:0',
                   '-an', '-vf', FILTER, *VIDEO, '-crf', 15, partial, stdin=pipe.stdout)
        finally:
            pipe.stdout.close()
        if pipe.wait():
            raise RuntimeError(f'Picture pass failed for {cut}')
    partial.replace(WORK / (cut+'.mp4'))


def mux(cut):
    print('Adding sound', cut, flush=True)
    basename = name(cut)
    master = WORK / (cut+'-mix.part.mp4')
    inputs = ['-v', 'error', '-i', WORK/(cut+'.mp4'), '-i', WORK/(cut+'.wav'),
              '-map', '0:v:0', '-map', '1:a:0']
    meta = ['-map_metadata', '-1', '-metadata', 'artist=Dead Current', '-metadata',
            'title=World Studio / Canal District' + (' / Vertical' if cut=='tall' else ''),
            '-metadata', 'comment=A level editor demonstration for Dead Current.']
    mix = ['-c:a', 'aac', '-ar', HZ, '-ac', '2', '-movflags', '+faststart', *meta]
    ffmpeg(*inputs, '-c:v', 'copy', *mix, '-b:a', '288k', master)
    master.replace(OUT / (basename+'.mp4'))

    size = '720:1280' if cut=='tall' else '1280:720'
    vf = 'scale='+size+':flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt709,setsar=1'
    # 44 seconds at 4.25 Mbit/s plus the stereo AAC fits a 25 MB attachment.
    params = ['-vf', vf, *VIDEO, '-b:v', '4250k', '-maxrate', '6800k', '-bufsize', '8500k',
              '-passlogfile', WORK/(cut+'-pass')]
    ffmpeg('-v', 'error', '-i', WORK/(cut+'.mp4'), '-an', *params, '-pass', '1', '-f', 'null', os.devnull)
    ffmpeg(*inputs, *params, '-pass', '2', *mix, '-b:a', '192k', master)
    dest = OUT/'Share'/(basename+'.mp4')
    master.replace(dest)
    if dest.stat().st_size>=25_000_000:
        raise ValueError('Review copy exceeds 25 MB')


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('mode', choices=['picture','mix','all'])
    p.add_argument('cuts', nargs='*', default=list(SIZES))
    opts = p.parse_args()
    (OUT/'Share').mkdir(exist_ok=True, parents=True)
    for chosen in opts.cuts:
        if opts.mode in ('picture','all'):
            picture(chosen)
        if opts.mode in ('mix','all'):
            mux(chosen)
