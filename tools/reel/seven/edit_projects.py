"""Build the camera cut list, NLE interchange, stems and accessible share copies."""
import argparse
import csv
import json
import shutil
from pathlib import Path
from xml.etree import ElementTree as ET
from edit_angles import EDIT, MIX, FILMS, ROOT, TIMESCALE, COLOR, ff, markers, shots, ART

PUBLIC={'Throughborn':'Dead-Current-Throughborn-Recut','Relay-Hart':'Dead-Current-Relay-Hart',
        'Blackout':'Dead-Current-Blackout','Lights-Out':'Dead-Current-Lights-Out'}
NAMES={2:'Relay Hart',1:'The Listener',3:'Lost Property Man',4:'Night Bell',
       7:'The Negative',9:'The Choir',5:'Transformer Moth'}
EVENTS={'attack':'Attack','hit':'Hit','second':'Second wave','throw':'Throw',
        'title':'Name','repeat':'Second toll'}
SUBS={
    'Lights-Out':[(0,33,'[Wings beating]'),(34,80,'[A crackle, then a sharp impact]'),
                  (85,122,'[A bell swells]'),(125,188,'[Two blasts roll across the road]'),
                  (197,240,'Dead Current\nPlay the demo')],
    'Blackout':[(0,58,'[Wings crackle beneath a streetlight]'),
                (60,117,'[A rising pulse snaps]'),
                (120,178,'[Two bell strikes]'),
                (180,237,'[An electric whine cuts through the rain]'),
                (240,298,'[Thunder rolls over pounding hooves]'),
                (305,360,'Dead Current\nBlackout')],
    'Relay-Hart':[(0,12,'[Hooves on wet asphalt]'),(16,50,'Relay Hart'),
                  (55,90,'[Antlers crackle. Thunder rolls.]'),
                  (96,128,'[Impact and skidding boots]'),(137,180,'Dead Current\nPlay the demo')],
    'Throughborn':[(0,47,'[A bag rustles, then tears open.]'),
                   (50,112,'[Synths accelerate]  Lost Property Man'),
                   (115,149,'[A heavy slam]'),(156,207,'Relay Hart'),
                   (223,261,'[Thunder and an impact]'),(266,306,'The Listener'),
                   (311,344,'[A pulse sweeps past]'),(365,411,'Night Bell'),
                   (417,455,'[Two bell strikes]'),(464,508,'The Negative'),
                   (510,544,'[A rising electrical whine]'),(551,600,'The Choir'),
                   (610,656,'[Overlapping wails]'),(664,706,'Transformer Moth'),
                   (712,747,'[Rapid wingbeats]'),(753,818,'[Impacts build, then drop out.]'),
                   (831,900,'Dead Current\nThe Throughborn')]
}


def stamp(frame):
    ms=round(frame*1000/TIMESCALE)
    return f'00:{ms//60000:02}:{ms//1000%60:02}.{ms%1000:03}'


def publish(key):
    text='WEBVTT\n\n'
    end=0
    for a,b,caption in SUBS[key]:
        assert end<=a<b<=FILMS[key][0]
        text+=f'{stamp(a)} --> {stamp(b)}\n{caption}\n\n'
        end=b
    (EDIT/(key+'.vtt')).write_text(text)
    dst=ROOT/'captures'/PUBLIC[key]
    shutil.copyfile(EDIT/(key+'.vtt'),dst.with_suffix('.vtt'))
    master=EDIT/(key+'.mp4')
    if master.stat().st_size>85*1024**2:
        # Keep the high-bitrate reference in the kit. Bound the share copy
        # for repository and browser delivery while preserving the mix.
        ff('-i',master,'-map','0:v:0','-map','0:a:0','-c:v','libx264','-threads',5,
           '-preset','medium','-crf',20,'-maxrate','19M','-bufsize','24M',
           '-g',30,'-pix_fmt','yuv420p',*COLOR,'-movflags','+faststart','-c:a','copy',
           dst.with_suffix('.mp4'))
    else:
        shutil.copyfile(master,dst.with_suffix('.mp4'))


def project(key):
    total = FILMS[key][0]
    cuts=[]
    for i,s in enumerate(shots(key)):
        path,length,_=s.clip()
        if not path.is_file():
            raise FileNotFoundError(path)
        id,letter=int(s.source[0]),s.source[1]
        source_rate=30 if letter in 'TX' else 60
        speed='Half' if source_rate==60 and s.step==1 else 'Live'
        name=path.stem.replace('_',' ')
        cuts.append(dict(name=name, file=path.relative_to(EDIT).as_posix(), length=length,
                         start=s.start, end=s.end, offset=s.offset,
                         source=s.source, first=s.first, tick_step=s.step,
                         source_fps=source_rate, speed=speed, color=(id+1)%9+1))
    audio=[]
    for name in ('Music','Effects'):
        path=MIX/(key+'-'+name+'.wav')
        if not path.is_file():
            raise FileNotFoundError(path)
        audio.append(dict(name=name,file=path.relative_to(EDIT).as_posix(),
                          length=total,start=0,end=total,offset=0))
    events=[]
    for (id,event),frame in sorted(markers(key).items(), key=lambda v:v[1]):
        name=NAMES.get(id,ART[id].replace('_',' '))
        if event!='title':
            name+=' / '+('Capture' if event=='hit' and id==9 else EVENTS[event])
        events.append(dict(frame=frame,name=name,kind=event))
    return dict(name=key, fps=TIMESCALE, total=total, width=1920, height=1080,
                cuts=cuts, audio=audio, markers=events)


def xml_bytes(data, relative=False, base=EDIT):
    """Final Cut Pro 7 XML, with one picture track and two stereo pairs."""
    def node(parent, tag, value=None, **attrs):
        sub=ET.SubElement(parent,tag,attrs)
        if value is not None:
            sub.text=str(value)
        return sub

    def rate(parent):
        r=node(parent,'rate')
        node(r,'timebase',data['fps'])
        node(r,'ntsc','FALSE')

    def video(parent):
        info=node(parent,'samplecharacteristics')
        rate(info)
        node(info,'width',data['width'])
        node(info,'height',data['height'])
        node(info,'anamorphic','FALSE')
        node(info,'pixelaspectratio','square')
        node(info,'fielddominance','none')

    def audio(parent):
        info=node(parent,'samplecharacteristics')
        node(info,'depth',16)
        node(info,'samplerate',48000)

    def source(item, spec, kind):
        name=spec['file']
        if name in files:
            node(item,'file',id=files[name])
            return
        uid=f'file-{len(files)+1}'
        files[name]=uid
        file=node(item,'file',id=uid)
        node(file,'name',Path(name).name)
        node(file,'pathurl',name if relative else (base/name).resolve().as_uri())
        rate(file)
        node(file,'duration',spec['length'])
        tc=node(file,'timecode')
        rate(tc)
        node(tc,'string','00:00:00:00')
        node(tc,'frame',0)
        node(tc,'displayformat','NDF')
        stream=node(node(file,'media'),kind)
        if kind=='audio':
            audio(stream)
            node(stream,'channelcount',2)
        else:
            video(stream)

    def strip(track, spec, kind, uid, channel):
        item=node(track,'clipitem',id=uid)
        node(item,'name',spec['name'])
        node(item,'enabled','TRUE')
        node(item,'duration',spec['length'])
        rate(item)
        node(item,'start',spec['start'])
        node(item,'end',spec['end'])
        node(item,'in',spec['offset'])
        node(item,'out',spec['offset']+spec['end']-spec['start'])
        source(item,spec,kind)
        origin=node(item,'sourcetrack')
        node(origin,'mediatype',kind)
        node(origin,'trackindex',channel)
        return item

    files={}
    root=ET.Element('xmeml',version='5')
    seq=node(root,'sequence',id='sequence-1')
    node(seq,'name',data['name'])
    node(seq,'duration',data['total'])
    rate(seq)
    tc=node(seq,'timecode')
    rate(tc)
    node(tc,'string','00:00:00:00')
    node(tc,'frame',0)
    node(tc,'displayformat','NDF')
    media=node(seq,'media')
    picture=node(media,'video')
    video(node(picture,'format'))
    v=node(picture,'track')
    for i,spec in enumerate(data['cuts'],1):
        strip(v,spec,'video',f'v-{i}',1)
    if data['audio']:
        sound=node(media,'audio')
        node(sound,'numOutputChannels',2)
        audio(node(sound,'format'))
        outputs=node(sound,'outputs')
        for side in (1,2):
            group=node(outputs,'group')
            node(group,'index',side)
            node(group,'numchannels',1)
            node(group,'downmix',0)
            node(node(group,'channel'),'index',side)
        for j,spec in enumerate(data['audio']):
            for side in (1,2):
                track=node(sound,'track')
                item=strip(track,spec,'audio',f'a-{j*2+side}',side)
                for sibling in (1,2):
                    link=node(item,'link')
                    node(link,'linkclipref',f'a-{j*2+sibling}')
                    node(link,'mediatype','audio')
                    node(link,'trackindex',j*2+sibling)
                    node(link,'clipindex',1)
                    node(link,'groupindex',1)
                node(track,'enabled','TRUE')
                node(track,'outputchannelindex',side)
    for mark in data['markers']:
        m=node(seq,'marker')
        node(m,'name',mark['name'])
        node(m,'in',mark['frame'])
        node(m,'out',-1)
    ET.indent(root)
    return b'<?xml version="1.0" encoding="UTF-8"?>\n<!DOCTYPE xmeml>\n'+ET.tostring(root,encoding='utf-8')


def save(key):
    data=project(key)
    (EDIT/(key+'.json')).write_text(json.dumps(data,indent=2)+'\n')
    (EDIT/(key+'.xml')).write_bytes(xml_bytes(data))
    with (EDIT/(key+'.csv')).open('w',newline='') as f:
        cols=['file','start','end','offset','length','source','first','tick_step','source_fps','speed']
        w=csv.DictWriter(f,cols,extrasaction='ignore')
        w.writeheader()
        w.writerows(data['cuts'])
    publish(key)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('keys', nargs='*', default=list(FILMS))
    for key in p.parse_args().keys:
        save(key)
