"""Encode native motion studies after capture.sh --tour --investigate film.
For capture.sh --tour --creatures film append -- --creatures to the Blender command.
"""
import sys
from array import array
from pathlib import Path
from wave import open as open_wav

import bpy

library = Path(__file__).resolve().parents[2]/'captures/local'
clips = library / 'clips'
clips.mkdir(parents=True, exist_ok=True)
name, seconds = (('melee', 12) if '--melee' in sys.argv else
                 ('ordnance', 12) if '--ordnance' in sys.argv else
                 ('throws', 12) if '--throws' in sys.argv else
                 ('kiln', 16) if '--kiln' in sys.argv else
                 ('negative', 12) if '--negative' in sys.argv else
                 ('porter', 19) if '--porter' in sys.argv else
                 ('moth', 12) if '--moth' in sys.argv else
                 ('operator', 13) if '--operator' in sys.argv else
                 ('visitors', 36) if '--visitors' in sys.argv else
                 ('choir', 18) if '--choir' in sys.argv else
                 ('pursuit', 12) if '--pursuit' in sys.argv else
                 ('swallow', 8) if '--swallow' in sys.argv else
                 ('undertide', 18) if '--undertide' in sys.argv else
                 ('throughborn', 30) if '--creatures' in sys.argv else
                 ('falls', 24) if '--falls' in sys.argv else ('investigation', 10))
root = library / 'sequences' / name
frames = [root / f'{name}-{i}.png' for i in range(1000, 1000 + 30*seconds)]
samples = array('f', (root / f'{name}.f32').read_bytes())
assert len(samples) == 48000 * 2 * seconds and all(p.is_file() for p in frames)
# Preserve the game mix and make one gain adjustment for the whole reel.
gain = .8 / max(.001, max(map(abs, samples)))
with open_wav(str(root / f'{name}.wav'), 'wb') as w:
    w.setparams((2, 2, 48000, 0, 'NONE', ''))
    w.writeframes(array('h', (round(x * 32767 * gain) for x in samples)).tobytes())

s = bpy.context.scene
s.frame_start, s.frame_end = 1, len(frames)
s.view_settings.view_transform = 'Standard'
s.view_settings.look = 'None'
s.sequencer_colorspace_settings.name = 'sRGB'
r = s.render
r.resolution_x, r.resolution_y, r.resolution_percentage = 1280, 720, 100
r.fps, r.fps_base = 30, 1
r.dither_intensity = 0
r.image_settings.media_type = 'VIDEO'
r.image_settings.file_format = 'FFMPEG'
r.filepath = str(clips / f'{name}.mp4')
q = r.ffmpeg
q.format, q.codec = 'MPEG4', 'H264'
q.constant_rate_factor = 'CUSTOM'
q.custom_constant_rate_factor = 19
q.ffmpeg_preset = 'GOOD'
q.audio_codec, q.audio_channels = 'AAC', 'STEREO'
q.audio_mixrate, q.audio_bitrate = 48000, 384
e = s.sequence_editor_create()
img = e.strips.new_image(name, str(frames[0]), 1, 1)
for frame in frames[1:]:
    img.elements.append(frame.name)
audio = e.strips.new_sound(name + ' mix', str(root / f'{name}.wav'), 2, 1)
assert img.duration == audio.duration == len(frames)
s.frame_set(1)
bpy.ops.render.render(animation=True)
