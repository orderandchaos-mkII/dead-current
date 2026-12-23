"""Give the team an effects-only version and a small, self-contained share kit."""
import shutil
import json
import base64
import subprocess as sp
import wave
from zipfile import ZipFile

import numpy as np
from cut import BASE, HZ, OUT, WORK, SPF, TOTAL, FPS, NAMES, CUT, LOGO, cuts
from deliver import FF, LOG, NAME, CAP, META, SHARE, TITLE, master, stem, optional_captions
from sound import bank
from verify import inspect

EXTRAS = OUT/'Extras'


def effects():
    # Give the weapons their own pass without the score or the music bus.
    text = CAP.read_text()
    for original, edit in [
            ('Magazines snap into place.\nA heavy synth riff kicks in.', 'Magazines snap into place.'),
            ('The music falls away.\nRounds', 'Rounds'),
            ('venom.\nThe synth riff returns.', 'venom.'),
            ('The synth riff resolves.\nOne last metallic click.', 'Two metallic clicks ring out.')]:
        assert text.count(original) == 1
        text = text.replace(original, edit)
    x = np.fromfile(WORK/'action.f32', '<f4').reshape(-1, 2)
    assert len(x) == TOTAL*SPF
    y = bank.colour(x, 27, 18750, power=4)
    y = (.814*np.tanh(y*.99/.814)).astype('<f4')
    pcm = WORK/'effects.f32'
    y.tofile(pcm)
    for vertical in (False, True):
        cap = EXTRAS/(stem(vertical)+'-Effects.vtt')
        cap.write_text(text)
        path = cap.with_suffix('.mp4')
        sp.run([FF, *LOG, '-i', master(vertical), '-f', 'f32le', '-ar', str(HZ), '-ac', '2', '-i', pcm,
                '-i', cap, '-map', '0:v', '-map', '1:a', '-map', '2:s', '-c:v', 'copy',
                '-c:a', 'aac', '-b:a', '288k', *META, '-metadata', 'title='+TITLE+' · Effects', path],
               check=True)
        optional_captions(path)
        inspect(path, vertical, False, y, cap)
    with wave.open(str(WORK/'Contact.wav'), 'rb') as src:
        assert src.getnframes() == TOTAL*SPF and src.getframerate() == HZ and src.getnchannels() == 2
    shutil.copyfile(WORK/'Contact.wav', EXTRAS/'Contact.wav')


def screening_room():
    # Start each chapter on the shot that introduces the name. Morrow
    # also appears in the earlier reload montage, before Keel's chapter.
    chapters = []
    for cue, _, name, kind, colour in NAMES:
        shot = next(a for a, b in cuts() if a.at <= cue < b.at)
        assert shot.who == name.lower()
        chapters.append(dict(name=name.title(), kind=kind.title().replace('Smg', 'SMG'),
                             at=shot.at/FPS, hue='#'+colour))
    finale = next(shot.at for shot in CUT if shot.who == 'kiln')
    chapters.append(dict(name='Kiln Ox', kind='Vesper finale', at=finale/FPS, hue='#ff6248'))
    # One small contact sheet gives the viewer all the thumbnails offline.
    stills = (7, 313, 504, 708, 1088, 1245, 1411, 1621, 1840)
    starts = [round(c['at']*FPS) for c in chapters] + [LOGO]
    assert len(stills) == len(chapters)
    assert all(a <= n < b for a, n, b in zip(starts, stills, starts[1:]))
    select = '+'.join(f'eq(n,{n})' for n in stills)
    sheet = WORK/'chapters.jpg'
    sp.run([FF, *LOG, '-threads', '3', '-i', master(False),
            '-vf', f"select='{select}',crop=1504:800:208:0,scale=240:128:flags=lanczos,tile=3x3",
            '-frames:v', '1', '-q:v', '2', sheet], check=True)

    def data(file, mime):
        return 'data:'+mime+';base64,'+base64.b64encode(file.read_bytes()).decode('ascii')

    # No fetch requests are needed for local files, including caption tracks.
    replacements = {
        '@@NIGHT@@': ('<a href="Dead-Current-Blackout.mp4">Watch Blackout · Full night</a>'
                      '<a href="Dead-Current-Night-Clips.zip" download>9 night clips ↓</a>'
                      if (OUT/'Dead-Current-Night-Clips.zip').exists() else ''),
        '@@SHEET@@': data(sheet, 'image/jpeg'),
        '@@WORDMARK@@': data(BASE/'docs/media/wordmark.svg', 'image/svg+xml'),
        '@@MARK@@': data(BASE/'docs/media/mark.svg', 'image/svg+xml'),
        '@@FONT@@': data(BASE/'docs/fonts/space-grotesk-bold-latin.24928473.woff2', 'font/woff2'),
        '@@CHAPTERS@@': json.dumps(chapters),
        '@@OUTRO@@': str(LOGO/FPS),
        '@@CAPTIONS@@': json.dumps([CAP.read_text(), (EXTRAS/(NAME+'-Effects.vtt')).read_text()]),
        '@@STEM@@': NAME,
    }
    source = CAP.with_name('player.html').read_text()
    for variable, value in replacements.items():
        source = source.replace(variable, value)
    assert '@@' not in source
    (OUT/'index.html').write_text(source)


def kit():
    package = OUT/(NAME+'-Share.zip')
    files = [SHARE/(stem(tall)+ext) for tall in (False, True) for ext in ('.mp4', '.jpg', '.vtt')]
    for path in files:
        assert path.is_file() and 0 < path.stat().st_size < 25_000_000, path
    with ZipFile(package, 'w') as archive:
        for path in files:
            archive.write(path, path.name)
    with ZipFile(package) as archive:
        assert archive.testzip() is None
        assert archive.namelist() == [path.name for path in files]
    print(package, f'{package.stat().st_size/1e6:.1f} MB')


if __name__ == '__main__':
    EXTRAS.mkdir(exist_ok=True)
    effects()
    kit()
    screening_room()
