"""Make an offline, self-contained viewing room and approved media only."""
import json
import shutil
import zipfile
from pathlib import Path

from track import ATLAS, FPS, HERE, OUT, ROOT, SIZES, STEM, WORK, edit, name

PLAY = ATLAS.rsplit('/atlas/',1)[0]+'/play/'
ASSETS = {
    'media/mark.svg':'mark.svg',
    'media/wordmark.svg':'wordmark.svg',
    'fonts/Anton-Regular.ttf':'Anton-Regular.ttf',
    'fonts/Anton-OFL.txt':'Anton-OFL.txt',
    'fonts/space-grotesk-regular-latin.29d733b0.woff2':'body.woff2',
    'fonts/space-grotesk-OFL.txt':'Space-Grotesk-OFL.txt',
}
# No voice-over. Include sound and the visual change it accompanies.
TEXT = {
    'open':'[An electrical buzz and a glassy synth motif]\nDead Current presents World Studio.',
    'land':'[Two low taps]\nContour lines rise on an empty grid.',
    'water':'[Water laps against the banks]\nA canal curves through the district.',
    'main':'The first road bridges the canal.',
    'roads':'Two side streets join the main road.',
    'curve':'A drag on a handle bends the road.',
    'shops':'[A pencil rasps, then a click]\nShops and a car park fill the block.',
    'houses':'Terraced homes appear across the street.',
    'yard':'A workshop fills the yard.',
    'ridge':'Cottages rise on the ridge.',
    'section':'[A latch snaps]\nThe roof lifts off to reveal the workbenches.',
    'sign':'[Electrical crackle]\nA neon sign turns towards the crossing.',
    'check':'The editor checks the new district.\n23 buildings and 48 entrances.',
    'dive':'[The beat falls away over wind and water]\nThe view drops towards the bridge.',
    'cross':'The bridge leads back to the high street.',
    'lights':'[Relays click]\nDay turns to dusk, then night.',
    'walk':'[A compressor hums under the beat]\nThe neon reflects on the wet road.',
    'close':'[The last chord rings out]\nExplore the three raid maps in the Field Atlas.',
}
MOBILE = {
    'open':'[Synth chimes] World Studio',
    'land':'Two taps raise the land.',
    'water':'[Lapping water] A canal curves through.',
    'main':'A road bridges the water.',
    'roads':'Side streets join.',
    'curve':'The road bends.',
    'shops':'[A click] The high street fills in.',
    'houses':'Terraces appear opposite.',
    'yard':'The tool adds a workshop.',
    'section':'The roof lifts off.',
    'sign':'[Buzzing] The sign turns.',
    'dive':'Wind sweeps over the crossing.',
    'lights':'[Two clicks] Day fades to night.',
    'close':'[Synth fades] Explore the Field Atlas.',
}
CHAPTERS=[('open','Canal District'),('land','Terrain and water'),('main','Roads and bridges'),
          ('shops','Shops and homes'),('section','Interiors and neon'),('dive','Street view')]


def stamp(f):
    secs,millis=divmod(round(f*1000/FPS),1000)
    return f'00:{secs//60:02}:{secs%60:02}.{millis:03}'


def row(cut):
    stem=name(cut)
    main=OUT/(stem+'.mp4')
    small=OUT/'Share'/(stem+'.mp4')
    png=OUT/(stem+'.png')
    paths=[main,small,png]
    a=edit(cut)
    vtt=['WEBVTT','']
    subs=[]
    labels=MOBILE if cut=='tall' else TEXT
    for seq,((shot,i),j) in enumerate(zip(a.items(),list(a.values())[1:]),1):
        begin,end=stamp(i),stamp(j-1)
        label=labels[shot]
        vtt.extend([f'{begin} --> {end} line:9%',label,''])
        subs.extend([str(seq),f'{begin} --> {end}'.replace('.',','),label,''])
    caps=OUT/'Captions'
    caps.mkdir(exist_ok=True)
    for kind,data in [('vtt',vtt),('srt',subs)]:
        p=caps/(stem+'.'+kind)
        p.write_text('\n'.join(data)+'\n')
        paths.append(p)
    links={k:p.relative_to(OUT).as_posix() for k,p in zip(('master','share','cover','vtt','srt'),paths)}
    return dict(**links, text='\n'.join(vtt)+'\n', size='1080 × 1920' if cut=='tall' else '1920 × 1080',
                mb=round(main.stat().st_size/1e6,1),small=round(small.stat().st_size/1e6,1),
                cues=[(a[key]/FPS,value) for key,value in CHAPTERS]),paths


def archive(suffix,files):
    dst=OUT/(STEM+'-'+suffix+'.zip')
    tmp=WORK/(suffix+'.part.zip')
    with zipfile.ZipFile(tmp,'w',compression=zipfile.ZIP_DEFLATED) as z:
        for p in files:
            z.write(p,p.relative_to(OUT),compress_type=zipfile.ZIP_STORED if p.suffix in ('.mp4','.png') else zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(tmp) as z:
        assert not z.testzip()
        assert set(z.namelist())=={p.relative_to(OUT).as_posix() for p in files}
    tmp.replace(dst)
    print(dst.name,len(files),round(dst.stat().st_size/1e6,1),'MB')


def make():
    rows,media=zip(*[row(c) for c in SIZES])
    files=[p for group in media for p in group]
    (OUT/'Assets').mkdir(exist_ok=True)
    for source,leaf in ASSETS.items():
        dest=OUT/'Assets'/leaf
        shutil.copyfile(ROOT/'docs'/source, dest)
        files.append(dest)
    html=(HERE/'screening.html').read_text().replace('@@CUTS@@',json.dumps(rows)).replace('@@ATLAS@@',ATLAS).replace('@@PLAY@@',PLAY)
    page=OUT/'index.html'
    page.write_text(html)
    post=OUT/'Post.txt'
    post.write_text(f"""DEAD CURRENT   /   WORLD STUDIO

That pink sign on the corner? A few seconds ago, there wasn't a road.

Watch Canal District take shape in World Studio, our level editor for Dead Current. Two banks, one bridge and 23 buildings, right down to the workbenches inside the factory.

Explore the three playable districts in the Field Atlas
{ATLAS}

Play Dead Current in your browser with a keyboard and mouse
{PLAY}

SHORT CUT

Draw a canal. Bridge it. Build a high street and switch on the neon.
A look inside World Studio, the level editor behind Dead Current.
{ATLAS}
""")
    files.extend([post,page])
    archive('Kit',files)
    archive('Share',[p for p in files if p.parent==OUT/'Share' or p.suffix in ('.vtt','.srt') or p==post])
    # No project data or internal reporting in either public-facing zip.
    demo=OUT/'Studio'
    demo.mkdir(exist_ok=True)
    for file,leaf in [('district.json','Canal-District.json'),('checks.json','World-checks.json')]:
        src=WORK/'wide'/file
        if src.read_bytes()!=(WORK/'tall'/file).read_bytes():
            raise ValueError('Source district mismatch')
        shutil.copyfile(src,demo/leaf)


if __name__=='__main__':
    make()
