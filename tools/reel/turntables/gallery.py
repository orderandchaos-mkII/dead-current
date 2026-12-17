#!/usr/bin/env python3
"""Build an offline, seekable cast viewer from verified movies and native cue sheets."""
import argparse
import csv
import json
from pathlib import Path
import shutil

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
DEFAULT = ROOT / 'captures/local/turntables/final'


def rows(path):
    with path.open(encoding='utf8') as stream:
        return list(csv.reader(stream, delimiter='\t'))


def collect(out, require_all=False):
    notes = out / 'notes'
    clips = []
    for number, row in enumerate(rows(notes / 'roster.tsv'), start=1):
        slug, name, group, tint, count, rate = row
        film = out / (slug + '.mp4')
        if not require_all and not film.exists():
            continue
        track = rows(notes / (slug + '.tsv'))
        cues = [(int(start), label) for start, label in track[1:]]
        frames, fps = int(count), int(rate)
        if (not film.stat().st_size or track[0] != row[1:] or not cues or cues[0][0] != 0
                or any(not a[1] or a[0] >= b[0] for a, b in zip(cues, cues[1:] + [(frames, '')]))
                or not (notes / 'checks' / slug / '0000.jpg').is_file()):
            raise ValueError(f'Incomplete preview or mismatched cue sheet for {slug}')
        clips.append(dict(slug=slug, number=number, name=name, group=group, tint=tint,
                          frames=frames, fps=fps, cues=cues))
    if not clips:
        raise ValueError('No movies have been captured in ' + str(out))
    return clips


def publish(out, require_all=False):
    clips = collect(out, require_all)
    # The page opens straight off disk, including when moved to a different machine.
    # No request for a JSON file, a CDN font, a player library or a local server.
    media = out / 'notes' / 'assets'
    media.mkdir(exist_ok=True, parents=True)
    for name in ['mark.svg', 'wordmark.svg']:
        shutil.copyfile(ROOT / 'docs/media' / name, media / name)
    for weight in ['regular', 'bold']:
        face, = (ROOT / 'docs/fonts').glob(f'space-grotesk-{weight}-latin.*.woff2')
        shutil.copyfile(face, media / (weight + '.woff2'))
    licence = ROOT / 'docs/fonts/space-grotesk-OFL.txt'
    shutil.copyfile(licence, media / licence.name)
    template = (HERE / 'viewer.html').read_text(encoding='utf8')
    page = template.replace('/*CLIPS*/[]', json.dumps(clips).replace('<', r'\u003c'))
    (out / 'index.html').write_text(page, encoding='utf8')
    print(f'{len(clips)} character previews in {out / "index.html"}')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out', type=Path, default=DEFAULT)
    p.add_argument('--require-all', action='store_true')
    args = p.parse_args()
    publish(args.out.resolve(), args.require_all)
