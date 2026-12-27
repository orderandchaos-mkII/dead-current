"""Cut the performance reels on 30-frame boundaries. Source frames are zero based."""
from pathlib import Path
from dataclasses import dataclass
import argparse, json, subprocess, tempfile
from record_angles import camera_file, ROOT, WORK, DAILIES, FF, COLOR, SIGNAL, CAST, stem

TEMP=DAILIES
EDIT=WORK/'Edit'
CLIPS=EDIT/'Clips'
MIX=EDIT/'Audio'
TIMESCALE=30

# (timeline in, source, first exposure, source ticks per picture)
# The Hart moves continuously from tick 28 through 140 across seven lenses.
HART=[
    (0,'2H',1,2), (12,'2T',6,1), (52,'2B',28,2), (60,'2C',44,1),
    (73,'2E',57,1), (84,'2G',68,1), (94,'2I',78,1), (106,'2D',90,2),
    (120,'2A',118,2), (132,'8T',0,1)
]
# Different lead-ins leave space for the Porter's hang time, the second
# shock wave and the Choir's captive POV. The last eight beats intercut
# alternate angles at the point of attack.
THROUGHBORN=[
    (0,'0X',10,1), (15,'2X',25,1), (27,'0X',37,1),
    (50,'3C',14,2), (62,'3T',0,1), (108,'3B',57,2), (116,'3G',73,2),
    (125,'3D',91,1), (137,'3A',103,2),
    (150,'2H',1,2), (164,'2T',2,1), (208,'2C',18,2), (226,'2E',54,2),
    (233,'2G',68,1), (243,'2A',78,1),
    (262,'1T',0,1), (308,'1B',37,2), (316,'1E',53,2), (325,'1C',71,1),
    (344,'4C',0,2), (363,'4T',0,1), (410,'4B',51,2), (420,'4E',71,2),
    (438,'4D',107,2), (445,'4C',121,2),
    (452,'7B',0,2), (464,'7T',3,1), (507,'7F',31,2), (523,'7D',63,1),
    (540,'7C',80,2),
    (550,'9T',3,1), (594,'9B',14,2), (611,'9C',48,2), (624,'9A',74,2),
    (635,'9G',96,2),
    (662,'5T',2,1), (706,'5F',18,2), (718,'5B',42,2), (726,'5C',58,2),
    (735,'5A',76,1),
    (750,'3C',97,2), (762,'2I',76,1), (772,'4A',119,2), (781,'7F',71,2),
    (790,'9D',179,2), (804,'5B',67,2), (816,'1G',66,1), (825,'0T',0,1)
]
# A separate night raid. Stay close to the working lights, saving the
# widest angles for the beam and the lightning strike.
BLACKOUT=[
    (0,'5B',1,2), (10,'5A',21,2), (16,'5B',33,2), (30,'5A',61,1),
    (60,'1B',3,2), (78,'1A',39,2), (89,'1B',61,1), (97,'1A',69,1),
    (120,'4B',31,2), (141,'4A',73,2), (157,'4B',105,2), (166,'4A',123,2),
    (180,'7B',3,2), (203,'7A',49,2), (210,'7B',63,1), (218,'7A',71,1),
    (240,'2A',8,2), (252,'2B',32,2), (264,'2A',56,1), (300,'6T',0,1)
]
# Two continuous night encounters. Let the shutters fill the screen and
# pass the colour to the Bell. Both hits and the second toll land on beats.
LIGHTS_OUT=[
    (0,'5B',1,1), (10,'5C',11,2), (22,'5F',35,2), (30,'5B',51,1),
    (40,'5A',61,1), (53,'5C',74,1), (64,'5D',85,2), (76,'5A',109,2),
    (84,'4B',1,2), (99,'4C',31,2), (116,'4B',65,1), (125,'4E',74,1),
    (137,'4C',86,1), (150,'4A',99,2), (160,'4D',119,1), (177,'4E',136,2),
    (192,'8T',0,1)
]
FILMS={'Relay-Hart':(180,HART),'Throughborn':(900,THROUGHBORN),
       'Blackout':(360,BLACKOUT),'Lights-Out':(240,LIGHTS_OUT)}
ART={0:'The_Throughborn',8:'Play_The_Demo',6:'Blackout'}
ART.update(CAST)
# Source marks on these performances. Don't silently reuse an old cut or
# a sound cue if an updated map changes the run-up, hit or release.
MARKS={2:dict(attack=57,hit=80),3:dict(attack=62,hit=103),
       1:dict(attack=68,hit=75),4:dict(attack=74,hit=93,second=133),
       7:dict(attack=73,hit=75),9:dict(attack=65,hit=82,throw=187),
       5:dict(attack=55,hit=81)}

def ff(*args,**kwargs):
    return subprocess.run(list(map(str,[FF,'-hide_banner','-nostdin','-loglevel','error','-xerror',
                              '-y','-threads',3,*args])), check=True,**kwargs)


@dataclass
class Shot:
    start:int
    source:str
    first:int
    step:int
    end:int
    night:bool=False

    @property
    def duration(self):
        return self.end-self.start

    @property
    def phase(self):
        return self.first%self.step

    @property
    def offset(self):
        return self.first//self.step

    def parts(self):
        """Return a complete roll, with handles, for every edit decision."""
        first,letter=self.source
        id=int(first)
        if letter=='T':
            frames=80 if id in (0,6,8) else 48
            alternate=self.night and id in (4,5)
            batch='nightframes' if alternate else 'titleframes'
            title='Title_Blackout_' if alternate else 'Title_'
            return title+ART[id],frames,['-framerate',30,'-start_number',0,'-i',
                                TEMP/batch/(first+'-%04d.png')]
        if letter=='X':
            return 'Cold_open_'+first,80,['-framerate',30,'-start_number',1000,
                '-i',TEMP/'inserts'/(first+'-%04d.png')]
        folder=WORK/'Blackout' if self.night else WORK
        metadata=json.loads((folder/(CAST[id]+'.json')).read_text())
        for cue,frame in MARKS[id].items():
            if metadata.get(cue)!=frame:
                raise ValueError(f'{CAST[id]} {cue} moved from {frame} to {metadata.get(cue)}. Recheck the cut.')
        name=stem(id,letter)
        label='Blackout_'+name if self.night else name
        return label,metadata['frames'],['-i',camera_file(folder,name)]

    def clip(self):
        name,frames,source=self.parts()
        if self.source[1] not in 'TX':
            name+=('_Slow' if self.step==1 else '_Live')+('_Odd' if self.phase else '')
        length=len(range(self.phase,frames,self.step))
        if self.offset<0 or self.duration<1 or self.offset+self.duration>length:
            raise ValueError(f'Handle outside camera roll: {self}, roll length {length}')
        return CLIPS/(name+'.mp4'),length,source

    def develop(self,refresh=False):
        file,length,source=self.clip()
        newest=Path(source[-1])
        if self.source[1]=='T':
            newest=Path(str(newest)%(length-1))
        if self.source[1]=='X':
            newest=Path(str(newest)%(1000+length-1))
        if file.exists() and not refresh and (not newest.exists() or file.stat().st_mtime>=newest.stat().st_mtime):
            return file
        if not newest.exists():
            raise FileNotFoundError(f'Record the source frames before refreshing {file.name}')
        print('Printing',file.name,length,flush=True)
        # Rate changes are integer samples of the native action. The 30p
        # source rolls stay continuous and usable in an editor without plug-ins.
        filters=[]
        if self.step>1:
            filters.append(f"select='eq(mod(n,{self.step}),{self.phase})'")
        filters+=['settb=1/30','setpts=N']
        if self.source[1] in 'TX':
            filters+=['scale=1920:1080:out_color_matrix=bt709:out_range=tv:flags=lanczos',
                      'format=yuv420p']
        else:
            filters+=['scale=in_color_matrix=bt709:out_color_matrix=bt709:flags=lanczos',
                      'format=yuv420p']
        if self.night and self.source[1]!='T':
            # Open the middle greys without lifting black. The flash,
            # coloured lamps and reflections stay below paper white.
            filters+=['eq=gamma=1.19:gamma_weight=0.84:saturation=1.10',
                      'colorbalance=bs=0.016:rh=0.012']
        elif self.source[1]!='T':
            filters += ['eq=contrast=1.067:saturation=1.125:brightness=0.014',
                        'colorbalance=bs=0.014:rh=0.014:gh=0.002','vignette=PI/8']
        filters+=['setsar=1']
        with tempfile.TemporaryDirectory(dir=CLIPS) as tmp:
            dest=Path(tmp)/file.name
            ff(*source,'-map','0:v:0','-an','-filter_threads',3,'-vf',','.join(filters),
               '-r',30,'-fps_mode','cfr','-frames:v',length,'-c:v','libx264','-g',12,
               '-threads',4,'-preset','veryfast','-crf',15,'-pix_fmt','yuv420p',*COLOR,
               '-movflags','+faststart',dest)
            check_frames(dest,length)
            dest.replace(file)
        return file


def check_frames(file,expected):
    raw=ff('-i',file,'-an','-vf','scale=96:54:flags=area,format=gray','-fps_mode','passthrough',
           '-f','rawvideo','-',stdout=subprocess.PIPE).stdout
    if len(raw)!=96*54*expected:
        raise ValueError(f'{file} expected {expected} frames, received {len(raw)/(96*54)}')
    return raw


def shots(key):
    total,rows=FILMS[key]
    if rows[0][0]!=0:raise ValueError('Missing head')
    cuts=[Shot(*s,rows[i+1][0] if i+1<len(rows) else total,
               night=key in ('Blackout','Lights-Out') or (key=='Throughborn' and s[1][0] in '45'))
          for i,s in enumerate(rows)]
    for a,b in zip(cuts,cuts[1:]):
        same_raid=(a.source[1] not in 'TX' and b.source[1] not in 'TX' and a.source[0]==b.source[0])
        if (same_raid or a.source[1]==b.source[1]=='X') and b.first!=a.first+a.step*a.duration:
            raise ValueError(f'Broken match on action between {a} and {b}')
    return cuts


def markers(key):
    """The first timeline frame showing an event, using the lens live at that moment."""
    cues={}
    for cut in shots(key):
        id,letter=int(cut.source[0]),cut.source[1]
        if letter=='X':
            continue
        if letter=='T':
            cues[id,'title']=cut.start+max(0,13-cut.first) if id in CAST else cut.start
            continue
        events=MARKS[id]
        if id==4:
            events=dict(events,repeat=events['attack']+events['second']-events['hit'])
        for name,tick in events.items():
            f=(tick-cut.first+cut.step-1)//cut.step
            if 0<=f<cut.duration:
                cues.setdefault((id,name),cut.start+f)
    return cues


def bitrate(key):
    # The first wing beat and synth attack coincide. At lower AAC rates
    # the first 13 ms of the decoded signal can overshoot the WAV by 4 dB.
    return '352k' if key in ('Blackout','Lights-Out') else '256k'


def redub(key):
    file=EDIT/(key+'.mp4')
    dst=TEMP/(key+'-redub.mp4')
    ff('-i',file,'-i',MIX/(key+'-Mix.wav'),'-map','0:v:0','-map','1:a:0',
       '-c:v','copy','-c:a','aac','-ar','48000','-b:a',bitrate(key),'-movflags','+faststart',dst)
    check_frames(dst,FILMS[key][0])
    dst.replace(file)


def master(key,refresh=False):
    CLIPS.mkdir(exist_ok=True,parents=True)
    MIX.mkdir(exist_ok=True,parents=True)
    cuts=shots(key)
    for shot in cuts:
        shot.develop(refresh)
    file=EDIT/(key+'.mp4')
    total=FILMS[key][0]
    # Decode in cut order. Avoid seeking into an H.264 GOP at a transition.
    sound=MIX/(key+'-Mix.wav')
    if not sound.is_file():
        raise FileNotFoundError(sound)
    dst=TEMP/(key+'-final.mp4')
    # The raw pipe has no header. Describe the source matrix as well as
    # the output, or FFmpeg can apply an extra BT.601 to BT.709 conversion.
    args=[FF,'-loglevel','error','-nostdin','-y','-f','rawvideo','-pix_fmt','yuv420p','-s','1920x1080',
          *SIGNAL,'-framerate',30,'-i','-','-i',sound,'-map','0:v','-map','1:a','-threads',6,
          '-vf','setsar=1',
          '-c:v','libx264','-crf',18,'-g',30,'-preset','medium',*COLOR,'-movflags','+faststart',
          '-c:a','aac','-b:a',bitrate(key),'-ar','48000','-metadata','artist=Dead Current',
          '-metadata','title=Dead Current | '+key.replace('-',' '),dst]
    with subprocess.Popen(list(map(str,args)),stdin=subprocess.PIPE) as mux:
        for cut in cuts:
            clip=cut.clip()[0]
            ff('-ss',f'{cut.offset/30:.9f}','-i',clip,'-frames:v',cut.duration,
               '-fps_mode','passthrough','-an','-c:v','rawvideo','-pix_fmt','yuv420p',
               '-threads',2,'-f','rawvideo','-',stdout=mux.stdin)
        mux.stdin.close()
        if mux.wait():raise RuntimeError('Encoding failed')
    check_frames(dst,total)
    dst.replace(file)
    print(file,flush=True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('film',choices=FILMS)
    p.add_argument('--refresh',action='store_true')
    p.add_argument('--clips',action='store_true')
    p.add_argument('--audio',action='store_true',help='replace the mix without re-encoding the picture')
    args=p.parse_args()
    if args.audio:
        redub(args.film)
    elif args.clips:
        CLIPS.mkdir(exist_ok=True,parents=True)
        for shot in shots(args.film):
            shot.develop(args.refresh)
    else:
        master(args.film,args.refresh)
