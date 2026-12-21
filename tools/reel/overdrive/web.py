"""Export the two Overdrive cuts, workbench links and caption tracks for Pages."""
import json
import shutil
from urllib.parse import urlsplit

from cuts import EDITS, FPS, GUNS, OUT, ROOT, ffmpeg
from package import caption

DEST = ROOT/'docs/armoury'


def film(cut, name):
    cover = OUT/'Cards'/('Vertical' if cut.tall else 'Wide')/'Overdrive.png'
    size = '720:1280' if cut.tall else '1280:720'
    ffmpeg('-v', 'error', '-i', cover, '-vf', f'scale={size}:flags=lanczos',
           '-frames:v', 1, '-c:v', 'libwebp', '-quality', 92, DEST/(name+'.webp'))
    shutil.copyfile(cut.share, DEST/(name+'.mp4'))
    text = caption(cut).rstrip()+'\n'
    (DEST/(name+'.vtt')).write_text(text)
    return dict(file=name, duration=cut.length//FPS, start=cut.intro/FPS,
                hold=cut.hold/FPS, closing=cut.closing/FPS, captions=text)


def export():
    cuts = [film(EDITS['wide'], 'overdrive'), film(EDITS['story'], 'overdrive-short')]
    builds = []
    for gun in GUNS:
        link = urlsplit(gun['looks'][0]['url'])
        if not link.fragment.startswith('v1.') or not link.path.endswith('/armoury/'):
            raise ValueError('Missing Armoury link for '+gun['name'])
        builds.append(dict(frame=gun['name'], title=gun['title'], hash='#'+link.fragment))

    # Keep the player independent of the much larger game and Armoury databases.
    player = DEST/'overdrive.js'
    text = player.read_text()
    start, end = '  // Film data from tools/reel/overdrive/web.py\n', '  // End film data'
    first = text.index(start)+len(start)
    last = text.index(end, first)
    data = ''
    for name, rows in [('cuts', cuts), ('builds', builds)]:
        data += '  const '+name+'=[\n    '+',\n    '.join(map(json.dumps, rows))+'\n  ];\n'
    player.write_text(text[:first]+data+text[last:])


if __name__ == '__main__':
    export()
