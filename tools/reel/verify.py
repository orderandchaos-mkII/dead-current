"""Decode the delivered MP4, including the audio. Run in a fresh Blender."""
from pathlib import Path
import bpy
import sys
import wave
import numpy as np

args = sys.argv[sys.argv.index('--')+1:]
path = Path(args[0]).resolve()
n = int(args[1]) if len(args)>1 else 720
study='--study' in args[2:]
seven='--seven' in args[2:]
fps=30 if study else 24
frames=n*48000//fps
library=Path('captures/local')
project = library/('seven' if seven else 'showreel')
out = (library/'clips' if study else project)/(path.stem+'-decoded')
out.mkdir(exist_ok=True,parents=True)
master=(library/'sequences'/path.stem/(path.stem+'.f32') if study else project/'master.f32')
s = bpy.context.scene
s.frame_start, s.frame_end = 1,n
s.render.fps = fps
s.render.fps_base = 1
s.view_settings.view_transform = 'Standard'
s.render.resolution_percentage = 100
s.render.resolution_x, s.render.resolution_y = (1280,720) if study or '--compact' in args else (1920,1080)
s.render.dither_intensity = 0.
e = s.sequence_editor_create()
v = e.strips.new_movie('Picture', str(path), 1, 1)
a = e.strips.new_sound('Sound', str(path), 2, 1)
print('Decoded duration',v.duration,a.duration,'rate',v.fps,flush=True)
assert v.duration==n and v.fps==fps
assert abs(a.duration-n)<=1
bpy.ops.sound.mixdown(filepath=str(out/'stereo.wav'),accuracy=512,container='WAV',
                       codec='PCM',format='S16',mixrate=48000,channels='STEREO')
# Some decoders round up the final mixdown block. Compare only the actual
# timeline, including both sides of the title cut and both stereo channels.
with wave.open(str(out/'stereo.wav'),'rb') as track:
    assert (track.getnchannels(),track.getframerate(),track.getsampwidth())==(2,48000,2)
    assert frames <= track.getnframes() < frames+1024
    decoded = np.frombuffer(track.readframes(frames),'<i2').astype(float).reshape(-1,2)/32768
source = np.fromfile(master,'<f4').reshape(-1,2)[:frames]
assert np.max(abs(decoded)) < .99
for ch in range(2):
    for second in range(n//fps):
        span = slice(second*48000,(second+1)*48000)
        correlation = np.corrcoef(decoded[span,ch],source[span,ch])[0,1]
        if not correlation > .97:
            raise RuntimeError(f'Audio mismatch at second {second}, channel {ch}')
print('Checked both channels against the stereo master')
r = s.render
r.image_settings.file_format='PNG'
r.image_settings.color_mode='RGB'
r.image_settings.compression=8
keyframes = (0,18,44,45,90,122,153,191,232,256,265,272,294,322,329,367,410,434,448,458,470,
             497,516,528,555,577,591,592,605,614,615,629,630,637,686,704,713,719)
if seven:
    keyframes = sorted(set(range(0,n,12)) | {10,19,37,60,100,190,270,350,430,440,453,459,460,470,484,500,506,507,519,520,590,610,631,638,648,653,657,660,686,714,719})
if study:
    # Cover every cut of a study, including the tail beyond a 30s promo.
    keyframes = sorted(set(range(0, n, fps)) | {n-1})
    if path.stem == 'visitors':
        keyframes = sorted(set(keyframes) | {i*120+61 for i in range(9)})
for frame in keyframes:
    if frame>=n:
        break
    r.filepath=str(out/f'{frame:04d}.png')
    s.frame_set(frame+1)
    bpy.ops.render.render(write_still=True)
    if not Path(r.filepath).is_file():
        raise RuntimeError('Unable to decode frame '+str(frame))
print('Decoded and checked',path)
