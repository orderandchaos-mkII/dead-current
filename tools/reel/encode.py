"""Assemble the camera rolls and mix in Blender VSE. Run via render.sh."""
from pathlib import Path
import sys
import bpy

args = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
seven = '--seven' in args
compact = '--compact' in args
root = Path('captures/local', 'seven' if seven else 'showreel').resolve()
frames = root/'frames'
duration = int(args[0]) if args else 720
crf = int(args[1]) if len(args)>1 else 16
name = ('mux' if duration == 720 else 'proof-mux') + ('-small' if crf >= 20 else '')
if compact:
    name += '-720'
files = [frames / f'{f:04d}.png' for f in range(duration)]
for path in files + [root/'master.wav']:
    if not path.is_file():
        raise FileNotFoundError(path)
s = bpy.context.scene
r = s.render
r.resolution_x, r.resolution_y = (1280, 720) if compact else (1920, 1080)
r.resolution_percentage = 100
r.fps, r.fps_base = 24, 1
r.dither_intensity = 0.
s.frame_start, s.frame_end = 1, duration
s.view_settings.view_transform = 'Standard'
s.view_settings.look = 'None'
s.sequencer_colorspace_settings.name = 'sRGB'
r.image_settings.media_type = 'VIDEO'
r.image_settings.file_format = 'FFMPEG'
r.filepath = str(root/(name+'.mp4'))
q = r.ffmpeg
q.format, q.codec = 'MPEG4', 'H264'
q.constant_rate_factor = 'CUSTOM'
q.custom_constant_rate_factor = crf
q.ffmpeg_preset = 'GOOD' if crf >= 20 else 'BEST'
q.gopsize = 24
q.use_max_b_frames = True
q.max_b_frames = 3
q.audio_codec = 'AAC'
q.audio_mixrate = 48000
q.audio_channels = 'STEREO'
q.audio_bitrate = 320
e = s.sequence_editor_create()
img = e.strips.new_image('Dead Current', str(files[0]), 1, 1, fit_method='FIT')
for f in files[1:]:
    img.elements.append(f.name)
title = 'Channel Seven' if seven else 'The Last Broadcast'
sound = e.strips.new_sound(title, str(root/'master.wav'), 2, 1)
assert len(img.elements) == duration and img.duration == duration
assert sound.duration == 720
s.frame_set(1)
bpy.ops.render.render(animation=True)
print('Assembled',duration,'frames to',r.filepath)
