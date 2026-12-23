"""Run with blender -b --factory-startup -P blender_edit.py -- /path/to/Film.json."""
import json
from pathlib import Path
import sys

import bpy


def conform(source):
    data=json.loads(source.read_text())
    folder=source.parent
    bpy.ops.wm.read_factory_settings(app_template='Video_Editing')
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    scene=bpy.context.scene
    scene.name=data['name']
    seq=scene.sequence_editor_create()
    render=scene.render
    render.fps,render.fps_base=data['fps'],1.
    render.resolution_x=data['width']
    render.resolution_y=data['height']
    render.resolution_percentage=100
    render.use_sequencer=True
    render.filepath='//Renders/'+scene.name+'-'
    render.ffmpeg.format='MPEG4'
    render.ffmpeg.codec='H264'
    render.ffmpeg.audio_codec='AAC'
    render.ffmpeg.audio_bitrate=256
    render.ffmpeg.audio_mixrate=48000
    scene.view_settings.view_transform='Standard'
    scene.frame_start=1
    scene.frame_end=data['total']
    for position,s in enumerate(data['cuts'],1):
        start=1+s['start']-s['offset']
        path=folder/s['file']
        v=seq.strips.new_movie(f'{position:02d}  {s["name"]}',str(path),3,start)
        if v.content_duration!=s['length'] or abs(v.fps-data['fps'])>.01:
            raise ValueError(f'Unexpected conform for {path.name} ({v.content_duration}, {v.fps})')
        v.left_handle_offset=s['offset']
        v.right_handle_offset=s['length']-s['offset']-(s['end']-s['start'])
        v.channel=3
        v.color_tag='COLOR_'+str(s['color']).zfill(2)
        v.select=False
        if v.left_handle!=1+s['start'] or v.right_handle!=1+s['end']:
            raise ValueError(f'Incorrect trim on {path}')
    for j,s in enumerate(data['audio'],1):
        a=seq.strips.new_sound(s['name'], str(folder/s['file']),j,1)
        a.color_tag='COLOR_04' if j==1 else 'COLOR_05'
        a.select=False
        if a.duration!=data['total']:
            raise ValueError(f'Sound duration {a.duration} for {s["file"]}')
    for j,name in enumerate(['Music','Effects','Picture'],1):
        seq.channels[j].name=name
    for marker in data['markers']:
        scene.timeline_markers.new(marker['name'],frame=1+marker['frame'])
    scene.frame_set(1)
    # Set paths *after* both handles are set. A relative path has no meaning
    # until the project itself exists in its final directory.
    for strip in list(seq.strips):
        if strip.type=='MOVIE':
            strip.filepath='//Clips/'+Path(strip.filepath).name
        if strip.type=='SOUND':
            strip.sound.filepath='//Audio/'+Path(strip.sound.filepath).name
    out=source.with_suffix('.blend')
    bpy.ops.wm.save_as_mainfile(filepath=str(out),check_existing=False,relative_remap=False,
                               compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(out),load_ui=False)
    sc=bpy.context.scene
    vids=[]
    audio=[]
    for strip in sc.sequence_editor.strips:
        if strip.type=='MOVIE':
            vids.append(strip)
            path=strip.filepath
        elif strip.type=='SOUND':
            audio.append(strip)
            path=strip.sound.filepath
        else:
            raise ValueError('Unplanned strip '+strip.type)
        if not path.startswith('//') or not Path(bpy.path.abspath(path)).is_file():
            raise FileNotFoundError(path)
    assert len(vids)==len(data['cuts']) and len(audio)==2
    for strip,s in zip(sorted(vids,key=lambda v:v.left_handle),data['cuts']):
        assert strip.left_handle==1+s['start'] and strip.right_handle==1+s['end']
        assert strip.left_handle_offset==s['offset'] and strip.channel==3
        assert strip.filepath=='//'+s['file']
        assert strip.content_duration==s['length']
    for a in audio:
        assert a.left_handle==1 and a.right_handle==1+data['total']
    print('Verified', out.name,len(vids),'picture strips and two stereo stems')


for arg in sys.argv[sys.argv.index('--')+1:]:
    conform(Path(arg).resolve())
