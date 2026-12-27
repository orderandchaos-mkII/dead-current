"""Publish the local, single-decoder 60 fps camera room."""
import json
import shutil
from pathlib import Path
from record_angles import camera_file, WORK, ROOT, CAST, ROLLS, NIGHT_ROLLS, LENSES, stem
from edit_angles import MARKS
from edit_projects import NAMES

FONTS=('Anton-Regular.ttf','Anton-OFL.txt','space-grotesk-regular-latin.29d733b0.woff2',
       'space-grotesk-bold-latin.24928473.woff2','space-grotesk-OFL.txt')
# A few starting cuts for each full take, in 60 Hz source frames. These
# sequences are distinct from the graded, retimed 30p promos in Edit/.
TAKES={
    2: ('Meridian Exchange','Launch', '0H 19B 44C 57E 68G 78I 94D 118A'),
    3: ('Switchyard','Leap', '0C 35B 72G 91D 103A 121C'),
    1: ('Breakwater','Pulse', '0B 28A 50E 70C 95G'),
    4: ('Meridian Ward','Toll', '0D 44B 73E 91C 112A 140D'),
    7: ('Meridian Ward','Beam', '0B 31F 56D 69A 87C'),
    9: ('Meridian Ward','Rush', '0B 38C 72A 95G 163D 192A'),
    5: ('Breakwater','Dive', '0F 25B 44C 72A 96D'),
}
SHORT={3:'Lost Property Man',2:'Relay Hart',1:'Listener',4:'Night Bell',7:'Negative',
       9:'Choir',5:'Moth'}
NIGHT_EDITS={5:'0B 11C 35F 51B 61A 74C 85D 109A',
             4:'0B 31C 65B 74E 86C 99A 119D 136E',
             2:'0A 32B 56A 108B 134A',1:'0B 39A 61B 69A',7:'0B 49A 63B 71A'}


def performances(full=True,ready_only=False,night=False):
    records=[]
    rolls=NIGHT_ROLLS if night else ROLLS
    directory=WORK/'Blackout' if night else WORK
    for subject,(place,action,angles) in TAKES.items():
        if subject not in rolls:
            continue
        name=CAST[subject]
        base=('Blackout-' if night else '')+name
        if ready_only and not (WORK/'Review'/(base+'.mp4')).exists():
            continue
        info=json.loads((directory/(name+'.json')).read_text())
        if night:
            assert info==json.loads((WORK/(name+'.json')).read_text())
            angles=NIGHT_EDITS[subject]
        assert all(info[k]==v for k,v in MARKS[subject].items())
        options=[dict(id=x, label=LENSES[x], file=stem(subject,x)) for x in sorted(rolls[subject])]
        for cam in options:
            assert (directory/'Proxy'/(cam['file']+'.mp4')).is_file()
            if full:
                source=camera_file(directory,cam['file'])
                assert source.is_file()
                if source.suffix=='.mp4':
                    cam['archive']=True
        assert (WORK/'Review'/(base+'.mp4')).exists()
        program=[[int(m[:-1]),m[-1]] for m in angles.split()]
        assert all(a<info['frames'] and b in rolls[subject] for a,b in program)
        records.append(dict(**info,name=NAMES[subject],short=SHORT[subject],base=base,night=night,
                            place=place,action=action,cameras=options,cuts=program))
    return records


def render(full=True,ready_only=False):
    records=performances(full,ready_only)
    blackout=performances(full,ready_only,True)
    template=Path(__file__).with_name('camera_room.html').read_text()
    config=json.dumps({'full':full,'takes':records,'blackout':blackout},ensure_ascii=False,separators=(',',':'))
    return template.replace('/*CAMERAS*/null',config)


def publish(ready_only=False):
    (WORK/'Fonts').mkdir(exist_ok=True)
    for name in FONTS:
        shutil.copyfile(ROOT/'docs/fonts'/name,WORK/'Fonts'/name)
    (WORK/'index.html').write_text(render(True,ready_only))
    if not ready_only:
        records=performances()+performances(night=True)
        (WORK/'Cameras.json').write_text(json.dumps(records,indent=2)+'\n')
    print(WORK/'index.html')


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--available',action='store_true',help='preview only the finished rolls')
    publish(p.parse_args().available)
