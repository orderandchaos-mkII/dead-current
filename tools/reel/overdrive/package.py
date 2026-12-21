"""Package only finished, original media and the press kit's local dependencies."""
import csv
import json
import shutil
import zipfile
from pathlib import Path

from cuts import CAT, EDITS, FPS, GUNS, HERE, OUT, ROOT, WORK, loop_name


def stamp(frame):
    whole = round(1000*frame/FPS)
    seconds, ms = divmod(whole, 1000)
    return f'00:{seconds//60:02}:{seconds%60:02}.{ms:03}'


def caption(cut):
    cues = []
    if cut.intro:
        cues.append((0,'[Synth hum. A sight clicks onto a Lumen.]'))
        cues.append((cut.intro//2,'[The clicks accelerate. Ten parts lock in.]'))
    for i, gun in enumerate(GUNS):
        cues.append((cut.intro+i*cut.hold,
                     f"[{gun['name']} fires]  {gun['title']}"))
    if cut.reprise:
        cues.append((cut.end_cards, '[Drum fill]  Eight frames. Over three million loadouts.'))
    cues.append((cut.closing, '[Synth chord fades]  Dead Current\nPlay in your browser'))
    text = 'WEBVTT\n\n'
    for i, (frame, line) in enumerate(cues):
        end = cues[i+1][0] if i+1 < len(cues) else cut.length
        text += f'{stamp(frame)} --> {stamp(end)} line:90%\n{line}\n\n'
    return text


def local(p):
    return p.relative_to(OUT).as_posix()


def info():
    cards = []
    rows = []
    sockets = {}
    for i, gun in enumerate(GUNS):
        name = f"{i+1:02d}-{gun['name'].upper()}.png"
        links = []
        for code, config in zip('ABCD',gun['looks']):
            parts = {p['socket']:p['part'] for p in config['list']}
            sockets.update(parts)
            rows.append({'Weapon':gun['name'], 'Setup':code, 'Build':gun['title'] if code=='A' else '',
                         'Capacity':config['stats']['capacity'], 'Armoury':config['url'], **parts})
            links.append({'url':config['url'], 'title':', '.join(parts.values())})
        cards.append({'title':gun['title'], 'name':gun['name'], 'ink':gun['ink'], 'links':links,
                      'wide':'Cards/Wide/'+name, 'tall':'Cards/Vertical/'+name,
                      'loop':'Loops/'+loop_name(i)+'.mp4'})
    with open(OUT/'Builds.csv','w',newline='',encoding='utf-8-sig') as f:
        writer = csv.DictWriter(f,fieldnames=['Weapon','Setup','Build','Capacity',*sockets,'Armoury'])
        writer.writeheader()
        writer.writerows(rows)
    edits = []
    for cut in EDITS.values():
        width, height = cut.shape
        vtt = caption(cut)
        cc = OUT/'Captions'/(cut.stem+'.vtt')
        cc.write_text(vtt)
        edits.append(dict(title=('Full build' if cut.intro else 'Card rush') +
                          (' · Vertical' if cut.tall else ' · Wide'), tall=cut.tall,
                          src=local(cut.master), share=local(cut.share), time=stamp(cut.length)[3:8],
                          poster='Cards/'+('Vertical/' if cut.tall else 'Wide/')+'01-LUMEN.png',
                          dimensions=f'{width} × {height}',vtt=vtt,cc=local(cc),
                          mb=round(cut.master.stat().st_size/1e6,1),
                          small=round(cut.share.stat().st_size/1e6,1)))
    return {'edits':edits,'guns':cards}


def zipped(name, files):
    path = OUT/(name+'.zip')
    with zipfile.ZipFile(path,'w') as z:
        for p in sorted(files):
            kind = zipfile.ZIP_STORED if p.suffix in ('.mp4','.png','.woff2') else zipfile.ZIP_DEFLATED
            z.write(p, name+'/'+local(p), compress_type=kind)
    with zipfile.ZipFile(path,'r') as z:
        assert z.testzip() is None
    print(name, len(files), 'files', round(path.stat().st_size/1e6,1), 'MB')


def package():
    assets = OUT/'Assets'
    assets.mkdir(exist_ok=True)
    (OUT/'Captions').mkdir(exist_ok=True)
    originals = {
        'media/mark.svg':'mark.svg','media/wordmark.svg':'wordmark.svg',
        'fonts/Anton-Regular.ttf':'Anton-Regular.ttf','fonts/Anton-OFL.txt':'Anton-OFL.txt',
        'fonts/space-grotesk-regular-latin.29d733b0.woff2':'body.woff2',
        'fonts/space-grotesk-OFL.txt':'Space-Grotesk-OFL.txt'}
    for source,target in originals.items():
        shutil.copyfile(ROOT/'docs'/source, assets/target)
    data = info()
    html = (HERE/'gallery.html').read_text()
    html = html.replace('@site@',CAT['website']).replace('@play@',CAT['play'])
    html = html.replace('@data@',json.dumps(data).replace('<',r'\u003c'))
    (OUT/'index.html').write_text(html)
    (OUT/'Post.txt').write_text(
        'DEAD CURRENT   /   OVERDRIVE\n\n'
        'A stock Lumen holds twelve rounds. Ten fittings later, High Beam holds twenty-six. '
        'Watch the build, then change it yourself.\n\n'
        f"Mod High Beam in the 3D Armoury\n{GUNS[0]['looks'][0]['url']}\n\n"
        f"Play a solo raid in your browser\n{CAT['play']}\n"
        'Keyboard and mouse required. The Armoury is a separate sandbox.\n')
    # All archive names come from the edition manifest. No working files or reference clips.
    stills = {OUT/'Cards'/folder/(name+'.png') for name in ('Overdrive','Overdrive-15')
              for folder in ('Wide','Vertical')}
    quick = stills | {OUT/'Post.txt', OUT/'Builds.csv'}
    for edit in data['edits']:
        quick.update(OUT/edit[key] for key in ('share','cc'))
    full = quick | {OUT/'index.html'} | {assets/f for f in originals.values()}
    full.update(OUT/edit['src'] for edit in data['edits'])
    for g in data['guns']:
        full.update(OUT/g[key] for key in ('loop','wide','tall'))
    zipped('Dead-Current-Overdrive-Share', quick)
    zipped('Dead-Current-Overdrive-Kit', full)


if __name__ == '__main__':
    package()
