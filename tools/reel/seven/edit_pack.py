"""Package portable edits or an offline camera room. Never include local machine paths."""
from pathlib import Path
import argparse
import json
import tempfile
from zipfile import ZipFile, ZIP_STORED
from edit_angles import EDIT, WORK, FILMS
from edit_projects import xml_bytes

HELP="""DEAD CURRENT  /  THE THROUGHBORN
Editing notes

Extract the whole folder before opening a project. Keep Clips and Audio beside it.
The MP4 and English VTT are the reference film and its captions.

Open the .blend in Blender 5.3's Video Editing workspace. Press Home over
the sequencer to fit the timeline. The picture is on channel 3, effects on
2 and music on 1. Both stereo WAVs start at the beginning. Their sum is the
mix. Leave the reference Mix.wav off the timeline to avoid doubling the sound.

The Final Cut Pro 7 XML is an alternative interchange for compatible NLEs.
If your editor asks for media, relink to Clips and Audio inside this folder.
The CSV gives the same decisions in frames. 'start' is inclusive and 'end'
is exclusive. Blender displays timeline frame 0 as frame 1. 'offset' is the
edit clip's in point. 'first' is the original source frame at 'source_fps'.

All timelines are 1920 x 1080, square pixels, progressive, 30 fps, 48 kHz.
The graded clips keep the whole camera roll, including unused heads and tails.
Live samples every other 60 Hz tick. Live_Odd starts with tick 1. Slow keeps
every tick for half speed. None of these edits needs a speed or motion plug-in.
The picture titles, the original 30 fps bag reveal and the two stereo tracks are
independent of the action footage. The JSON is a machine-readable cut list.

The separate Camera Room has 39 dusk cameras and 16 night cameras at 60 fps.
Its cuts and cue points use the 60 fps clock. The Moth and Bell each have
five matched angles in both lighting setups.
"""


def bundle(path, sources, generated, direct=False):
    if set(sources)&set(generated):
        raise ValueError('Duplicate names in editing package')
    for file in sources.values():
        if not file.is_file() or not file.stat().st_size:
            raise FileNotFoundError(file)
    with tempfile.TemporaryDirectory(dir=WORK) as tmp:
        part=path if direct else Path(tmp)/path.name
        with ZipFile(part,'w',ZIP_STORED,allowZip64=True) as archive:
            for name,file in sorted(sources.items()):
                archive.write(file,path.stem+'/'+name)
            for name,data in sorted(generated.items()):
                archive.writestr(path.stem+'/'+name,data)
        with ZipFile(part) as archive:
            bad=archive.testzip()
            if bad or len(archive.infolist())!=len(sources)+len(generated):
                raise ValueError(f'Bad archive {path}: {bad}')
        if not direct:
            part.replace(path)
    print(path.name,round(path.stat().st_size/2**20,1),'MiB verified',flush=True)


def cuts(hart=False,direct=False):
    sources={}
    extras={'README.txt':HELP}
    for key in (['Relay-Hart'] if hart else FILMS):
        data=json.loads((EDIT/(key+'.json')).read_text())
        for s in data['cuts']+data['audio']:
            sources[s['file']]=EDIT/s['file']
        for suffix in ['.json','.vtt','.blend','.csv','.mp4']:
            sources[key+suffix]=EDIT/(key+suffix)
        sources['Audio/'+key+'-Mix.wav']=EDIT/'Audio'/(key+'-Mix.wav')
        extras[key+'.xml']=xml_bytes(data,relative=True)
    if not hart:
        for card in (EDIT/'Cards').glob('*.png'):
            sources['Cards/'+card.name]=card
        extras['README.txt']+="""
Throughborn introduces all seven horrors and switches to night for the Bell
and Moth. Lights Out follows those two attacks without name cards. Blackout
is the five-encounter night trailer. Relay Hart isolates the charge.
Cards contains eight full-resolution stills from the moving artwork.
"""
        (EDIT/'README.txt').write_text(extras['README.txt'])
    bundle(WORK/('Relay-Hart-Edit.zip' if hart else 'Throughborn-Edits.zip'),sources,extras,direct)


def desk(direct=False):
    from camera_room import render, FONTS
    sources={f'Fonts/{f}':WORK/'Fonts'/f for f in FONTS}
    sources['Camera-Room.blend']=WORK/'Camera-Room.blend'
    sources['Cameras.json']=WORK/'Cameras.json'
    sources['Blackout-Comparison.mp4']=WORK/'Blackout-Comparison.mp4'
    for take in json.loads((WORK/'Cameras.json').read_text()):
        name='Review/'+take['base']+'.mp4'
        sources[name]=WORK/name
        for cam in take['cameras']:
            file=('Blackout/' if take['night'] else '')+'Proxy/'+cam['file']+'.mp4'
            sources[file]=WORK/file
    for key in FILMS:
        for ext in ['.mp4','.vtt']:
            sources['Edit/'+key+ext]=EDIT/(key+ext)
    bundle(WORK/'Camera-Room.zip', sources, {'index.html':render(False),
            'README.txt':'Extract everything together, then open index.html offline in a browser.\n'
                         'Camera-Room.blend has twelve 60 fps scenes in Blender 5.3. Use the scene picker to switch encounters.\n'
                         'Choose Dusk or Night to review the same action at the same tick. Each has a separate cut.\n'
                         'Each camera has a separate channel below the multicam strip. Frame 0 is the first game tick.\n'
                         'ProRes originals are separate. This copy exports cuts against the 60p MP4s.\n'},direct)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode',choices=['hart','edits','desk','all'],default='all',nargs='?')
    parser.add_argument('--direct',action='store_true',help='write generated ZIPs in place on a small scratch volume')
    args=parser.parse_args()
    mode=args.mode
    if mode in ('hart','all'):
        cuts(True,args.direct)
    if mode in ('edits','all'):
        cuts(direct=args.direct)
    if mode in ('desk','all'):
        desk(args.direct)
