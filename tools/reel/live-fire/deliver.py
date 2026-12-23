"""Export the 60p films, posters, optional English sound captions and share copies."""
import os
from pathlib import Path
import shutil
import subprocess as sp
import sys
import time

from cut import BASE, OUT, WORK, SPF, TOTAL, FPS, charts, cuts

HERE = Path(__file__).resolve().parent
FF = os.environ.get('FFMPEG') or shutil.which('ffmpeg') or str(next(
    (BASE/'build/turntable-tools/imageio_ffmpeg/binaries').glob('ffmpeg-*')))
CAP = HERE / 'Live-Fire.vtt'
TITLE = 'Dead Current · Live Fire · Night Shift'
NAME = 'Dead-Current-Live-Fire-Night-Shift'
MASTERS = OUT / 'Masters'
SHARE = OUT / 'Share'
LOG = ['-hide_banner', '-v', 'error', '-nostdin', '-y']
COLOUR = ['-color_range', 'tv', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709']
VIDEO = ['-c:v', 'libx264', '-profile:v', 'high', '-level:v', '4.2',
         '-pix_fmt', 'yuv420p', '-x264-params', 'colorprim=bt709:transfer=bt709:colormatrix=bt709',
         '-g', '120', '-threads', '5', '-video_track_timescale', '60000']
META = ['-metadata', 'title='+TITLE, '-metadata', 'artist=Dead Current',
        '-metadata', 'comment=Eight weapons in action. Staged in the native game.',
        '-metadata:s:s:0', 'language=eng', '-metadata:s:s:0', 'handler_name=English (sound captions)',
        '-disposition:s:0', '0', '-c:s', 'mov_text', '-movflags', '+faststart+write_colr']
TAG = ',format=yuv420p,setparams=range=tv:color_primaries=bt709:color_trc=bt709:colorspace=bt709'


def stem(tall):
    return NAME+('-Vertical' if tall else '')


def master(tall):
    return MASTERS / (stem(tall)+'.mp4')


def share(tall):
    return SHARE / (stem(tall)+'.mp4')


def check_input(vertical):
    d = OUT / ('negative-vertical' if vertical else 'negative')
    for a, b in cuts():
        if a.who in ('intro', 'outro'):
            continue
        for n in range(a.at, b.at, a.slow):
            pic = d / a.roll(vertical) / f'{a.frame(n):03d}.jpg'
            if not pic.is_file():
                raise RuntimeError(f'Missing {pic}')
    assert (WORK / 'mix.f32').stat().st_size == TOTAL*SPF*8


def optional_captions(path):
    # FFmpeg enables the first subtitle track in a single-language MP4 even
    # with disposition 0. Clear only track_enabled on the timed text track.
    # Leave the samples, the movie index, and the audio and video flags intact.
    def boxes(f, start, stop):
        while start + 8 <= stop:
            f.seek(start)
            length = int.from_bytes(f.read(4), 'big')
            kind = f.read(4)
            if length < 8 or start + length > stop:
                raise ValueError(f'Invalid MP4 box {kind!r}')
            yield kind, start+8, start+length
            start += length

    with path.open('r+b') as f:
        root = {k: (a,b) for k,a,b in boxes(f, 0, path.stat().st_size)}
        text_tracks = 0
        for kind, begin, end in boxes(f, *root[b'moov']):
            if kind != b'trak':
                continue
            track = {k: (a,b) for k,a,b in boxes(f, begin, end)}
            media = {k: (a,b) for k,a,b in boxes(f, *track[b'mdia'])}
            f.seek(media[b'hdlr'][0]+8)
            if f.read(4) not in (b'sbtl', b'subt', b'text'):
                continue
            text_tracks += 1
            enabled = track[b'tkhd'][0]+3
            f.seek(enabled)
            flags = f.read(1)[0]
            f.seek(enabled)
            f.write(bytes([flags & 0xfe]))
        if text_tracks != 1:
            raise ValueError('Expected one English caption track')


def encode(tall):
    layout = 'portrait' if tall else 'wide'
    size = '1080x1920' if tall else '1920x1080'
    check_input(tall)
    movie = master(tall)
    command = [str(WORK/'film'), layout, '0', str(TOTAL), os.environ.get('LIVE_FIRE_WORKERS','3')]
    print(f'{layout}  {TOTAL} frames  {size}', flush=True)
    start = time.monotonic()
    with sp.Popen(command, stdout=sp.PIPE, cwd=BASE) as src:
        try:
            sp.run([FF, *LOG, '-f', 'rawvideo', '-pix_fmt', 'bgra', '-s', size, '-framerate', str(FPS),
                    '-i', 'pipe:0', '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', WORK/'mix.f32',
                    '-i', CAP, '-map', '0:v', '-map', '1:a', '-map', '2:s',
                    '-filter_threads', '2', '-vf', 'scale=in_range=full:out_range=tv:out_color_matrix=bt709'+TAG,
                    *VIDEO, *COLOUR, '-preset', 'medium', '-crf', '17', '-maxrate', '29M', '-bufsize', '40M',
                    '-force_key_frames', '0,2.4,3.2,4.8,8,11.2,14.4,16,17.6,20,23.2,26.4,30.4,35.2',
                    '-c:a', 'aac', '-b:a', '288k', '-ar', '48000', *META, movie],
                   stdin=src.stdout, check=True)
        finally:
            src.stdout.close()
        if src.wait():
            raise RuntimeError('Print stopped')
    optional_captions(movie)
    print(f'{movie.name}  {movie.stat().st_size/1e6:.1f} MB  {time.monotonic()-start:.1f} seconds',flush=True)


def preview(tall):
    # Keep the compact copy at 60 fps so no one-tick flash disappears.
    dims = '720:1280' if tall else '1280:720'
    out = share(tall)
    sp.run([FF, *LOG, '-i', master(tall), '-map', '0:v', '-map', '0:a', '-map', '0:s',
            '-vf', 'scale='+dims+':flags=lanczos'+TAG, *VIDEO, *COLOUR, '-preset', 'medium', '-crf', '20',
            '-maxrate', '4710k', '-bufsize', '5800k', '-c:a', 'copy', *META, out],check=True)
    optional_captions(out)
    print(f'{out.name}  {out.stat().st_size/1e6:.1f} MB', flush=True)


def poster(tall):
    layout = 'portrait' if tall else 'wide'
    sp.run([WORK/'film', layout, 'cover'], cwd=BASE, check=True)
    for d in MASTERS, SHARE:
        shutil.copyfile(CAP, d/(stem(tall)+'.vtt'))
    shutil.copyfile(WORK/(layout+'-cover.png'), MASTERS/(stem(tall)+'.png'))
    sp.run([FF, *LOG, '-i', WORK/(layout+'-cover.png'), '-q:v', '4', '-pix_fmt', 'yuvj444p',
            '-frames:v', '1', SHARE/(stem(tall)+'.jpg')], check=True)


if __name__=='__main__':
    MASTERS.mkdir(exist_ok=True)
    SHARE.mkdir(exist_ok=True)
    charts()
    for vertical in (False, True):
        if ('wide' in sys.argv and vertical) or ('portrait' in sys.argv and not vertical):
            continue
        if '--share-only' not in sys.argv:
            poster(vertical)
            encode(vertical)
        if '--master-only' not in sys.argv:
            preview(vertical)
