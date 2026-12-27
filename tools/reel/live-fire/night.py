"""Full night, weapon torches, native sound. Shoot a clean POV and a multicamera cut."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess as sp
from tempfile import TemporaryDirectory
from zipfile import ZipFile
import numpy as np

from cut import BASE, OUT, WORK, HZ, FPS, SPF
from deliver import FF, LOG, META, COLOUR, VIDEO, TAG, optional_captions

NEG = WORK/'torch-takes'
CLIPS = OUT/'Night-Clips'
MOVIE = OUT/'Dead-Current-Blackout.mp4'
KIT = OUT/'Dead-Current-Night-Clips.zip'
LENGTH = 288
# PNS and intensity stereo together can push the Keel report past full
# scale on decode. Preserve the transient in both channels instead.
AUDIO = ['-c:a','aac','-b:a','320k','-aac_pns','0','-aac_is','0']
# Each camera change is a game tick. The whole take, including its reload,
# is also supplied separately in real time from the operator's perspective.
# weapon, trim out, gain (dB), shadow curve, poster tick, sound caption, cuts
SCENES = [
    ('vesper', 210, -.6, .86, 23, 'Vesper fires two bursts.\nA magazine clicks into place.',
     [(0,'lamp'),(41,'pov'),(67,'wash'),(98,'pov')]),
    ('lumen', 222, -.5, .86, 103, 'Rifle fire from two directions.\nLumen answers in a steady rhythm.',
     [(0,'wash'),(59,'pov'),(93,'orbit'),(129,'pov'),(183,'chamber')]),
    ('kite', 210, 2., .83, 31, 'Kite cracks six times.\nAn electric arc sweeps past.',
     [(0,'lamp'),(47,'wash'),(94,'pov'),(119,'track'),(166,'pov')]),
    ('breaker', 228, 1.5, .86, 97, 'Three blasts from the Breaker.\nThe pump slides back.',
     [(0,'pov'),(65,'wash'),(108,'pov'),(177,'chamber')]),
    ('keel', 228, 3.0, .79, 34, 'A shot whistles by.\nKeel fires once. The bolt snaps back.',
     [(0,'pov'),(24,'lamp'),(59,'pov'),(106,'near'),(148,'orbit'),(187,'pov')]),
    ('morrow', 204, 2., .94, 134, 'Three heavy pistol shots.\nVenom sizzles on the ground.',
     [(0,'wash'),(61,'pov'),(109,'rail'),(153,'pov')]),
    ('shrike', 198, -1., .92, 104, 'The Shrike rattles through two bursts.\nAn electric arc crackles.',
     [(0,'pov'),(44,'wash'),(92,'chamber'),(130,'pov')]),
    ('toll', 246, 1., .92, 50, 'Two blasts. The barrels swing open.\nA third blast cuts through the hiss.',
     [(0,'lamp'),(57,'pov'),(110,'chamber'),(156,'pov'),(202,'track')]),
    ('kiln', 258, -.5, .88, 115, 'The Kiln Ox charges.\nA long burst ends in a heavy thud.',
     [(0,'low'),(44,'wash'),(91,'orbit'),(131,'pov'),(184,'chamber'),(213,'track')]),
]


def filename(i):
    item = SCENES[i][0]
    return f'{i+1:02d}-'+('Vesper-Kiln-Ox' if item=='kiln' else item.title())+'.mp4'


def parts(scene):
    _, end, *_, angles = scene
    for (a, lens), (b, _) in zip(angles, angles[1:]+[(end, '')]):
        assert 0 <= a < b <= LENGTH
        yield lens, a, b


def prepare_audio(x, frames, gain, fade=.018):
    assert len(x)==LENGTH*SPF and np.isfinite(x).all()
    mix = x[:frames*SPF].copy() * 10**(gain/20)
    # Keep all shot dynamics. Only ramp the outer edges of the recording.
    for side, seconds in ((mix,.004),(mix[::-1],fade)):
        n = round(seconds*HZ)
        side[:n] *= np.sin(np.linspace(0,np.pi/2,n))[:,None]**2
    assert np.max(np.abs(mix))<.87
    return mix.astype('<f4')


def encode(images, out, gamma, audio=None, fade=0):
    # JPEG is full-range BT.601. Raise the deep shadows before conversion.
    vf = (f"lutyuv=y='pow(val/maxval,{gamma})*maxval',"
          'scale=in_range=full:in_color_matrix=bt601:out_range=tv:out_color_matrix=bt709'+TAG)
    if fade:
        vf += f',fade=out:start_frame={fade-18}:nb_frames=17'
    cmd = [FF, *LOG, '-framerate', str(FPS), '-i', images/'%03d.jpg']
    if audio is not None:
        cmd += ['-f','f32le','-ar',str(HZ),'-ac','2','-i',audio,*AUDIO,
                '-metadata','title=Dead Current · '+out.stem[3:].replace('-', ' ')+' · Night POV']
    sp.run([*cmd, '-filter_threads','2','-vf',vf,*VIDEO,*COLOUR,
            '-preset','fast','-crf','16','-maxrate','28M','-bufsize','35M',
            '-movflags','+faststart+write_colr',out],check=True)


def capture(i, assets):
    scene = SCENES[i]
    key, end, gain, gamma, *_ = scene
    print(f'Night {i+1}/{len(SCENES)}  {key}', flush=True)
    with TemporaryDirectory(prefix=key+'-', dir=NEG) as folder:
        tmp = Path(folder)
        plan = tmp/'takes.txt'
        with plan.open('w') as f:
            print(key, 'pov', 0, LENGTH, 1, file=f)
            for lens, a, b in parts(scene):
                if lens!='pov':
                    print(key, lens, a, b, 1, file=f)
        sp.run([WORK/'shoot',str(assets)+'/',tmp,'1920','1080',plan,'night-'+key],check=True,cwd=BASE)
        for ext in ('.tsv','.f32'):
            shutil.copyfile(tmp/(key+ext),NEG/(key+ext))
        x = np.fromfile(tmp/(key+'.f32'),'<f4').reshape(-1,2)
        pcm = tmp/'operator.f32'
        prepare_audio(x,LENGTH,gain).tofile(pcm)
        # Reuse exposed frames for the action edit without re-encoding them.
        sequence = tmp/'cut'
        sequence.mkdir()
        for lens, a, b in parts(scene):
            for tick in range(a,b):
                frame = f'{tick:03d}.jpg'
                os.link(tmp/(key+'-'+lens)/frame, sequence/frame)
        clean = tmp/filename(i)
        encode(tmp/(key+'-pov'),clean,gamma,pcm)
        encode(sequence,tmp/'edit.mp4',gamma,fade=end if key=='kiln' else 0)
        clean.replace(CLIPS/clean.name)
        (tmp/'edit.mp4').replace(NEG/(key+'.mp4'))
        print('Saved',CLIPS/clean.name,flush=True)


def timestamp(frame):
    ms = round(frame*1000/FPS)
    return f'00:{ms//60000:02d}:{ms//1000%60:02d}.{ms%1000:03d}'


def assemble():
    # Stitch the picture only. Encode audio once across every cut to avoid
    # inserting an AAC delay at each chapter boundary.
    reels, pcm, cap = NEG/'takes.ffconcat', NEG/'mix.f32', MOVIE.with_suffix('.vtt')
    start = 0
    with reels.open('w') as files, pcm.open('wb') as track, cap.open('w') as cc:
        print('WEBVTT\n', file=cc)
        for key, end, gain, _, _, text, _ in SCENES:
            print('file',key+'.mp4',file=files)
            print('duration',end/FPS,file=files)
            x = np.fromfile(NEG/(key+'.f32'),'<f4').reshape(-1,2)
            prepare_audio(x,end,gain,.175 if key=='kiln' else .015).tofile(track)
            print(timestamp(start),'-->',timestamp(start+end),file=cc)
            print('['+text+']\n',file=cc)
            start += end
    sp.run([FF,*LOG,'-f','concat','-i',reels,'-f','f32le','-ar',str(HZ),'-ac','2','-i',pcm,
            '-i',cap,'-map','0:v','-map','1:a','-map','2:s','-c:v','copy','-video_track_timescale','60000',
            *AUDIO,*META,'-metadata','title=Dead Current · Blackout',MOVIE],check=True)
    optional_captions(MOVIE)
    sp.run([FF,*LOG,'-ss','0.32','-i',MOVIE,'-frames:v','1','-q:v','2',MOVIE.with_suffix('.jpg')],check=True)
    with ZipFile(KIT,'w') as archive:
        for i in range(len(SCENES)):
            archive.write(CLIPS/filename(i),filename(i))
    print(MOVIE, start, 'frames', start/FPS, 'seconds',flush=True)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--assets',type=Path,default=WORK/'game/assets')
    p.add_argument('--assemble',action='store_true',help='reuse recorded night takes')
    p.add_argument('--only',choices=[s[0] for s in SCENES],help='retake a single weapon')
    args = p.parse_args()
    CLIPS.mkdir(exist_ok=True,parents=True)
    NEG.mkdir(exist_ok=True,parents=True)
    if not args.assemble:
        for i, scene in enumerate(SCENES):
            if not args.only or scene[0]==args.only:
                capture(i,args.assets.resolve())
    if not args.only or all((NEG/(s[0]+'.mp4')).is_file() for s in SCENES):
        assemble()
