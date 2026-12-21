"""Mux the HD films and encode lightweight, fast-start 720p review copies."""
import os
import sys

from cuts import EDITS, HZ, WORK, ffmpeg
from pictures import X264


def finish(cut):
    print('Publishing locally', cut.stem, flush=True)
    picture = WORK / (cut.name + '.mp4')
    sound = WORK / (cut.name + '.wav')
    master = WORK / (cut.stem + '.part.mp4')
    src = ['-v', 'error', '-i', picture, '-i', sound, '-map', '0:v:0', '-map', '1:a:0']
    meta = ['-map_metadata', '-1', '-metadata', 'artist=Dead Current', '-metadata',
            'title=Dead Current / Overdrive' + (' / Vertical' if cut.tall else ''),
            '-metadata', 'comment=Build a weapon in the 3D Armoury. Play the solo demo in your browser.']
    mix = ['-c:a', 'aac', '-ar', HZ, '-ac', '2', '-movflags', '+faststart', *meta]
    ffmpeg(*src, '-c:v', 'copy', *mix, '-b:a', '288k', master)
    master.replace(cut.master)
    cut.share.parent.mkdir(exist_ok=True, parents=True)
    size = '720:1280' if cut.tall else '1280:720'
    share = WORK / (cut.stem + '-share.part.mp4')
    params = ['-vf', 'scale=' + size + ':flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt709,setsar=1',
              *X264, '-b:v', '4300k', '-maxrate', '6700k', '-bufsize', '8600k',
              '-passlogfile', WORK / (cut.name + '-rate')]
    ffmpeg('-v', 'error', '-i', picture, '-an', *params, '-pass', '1', '-f', 'null', os.devnull)
    ffmpeg(*src, *params, '-pass', '2', *mix, '-b:a', '192k', share)
    share.replace(cut.share)
    assert cut.share.stat().st_size < 25_000_000


if __name__ == '__main__':
    for name in sys.argv[1:] or EDITS:
        finish(EDITS[name])
