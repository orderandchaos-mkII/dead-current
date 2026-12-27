"""Build true 60p multicam scenes, with switchable full-length game cameras."""
import json
import sys
from pathlib import Path
import bpy


def multicam(folder, records, proxy):
    bpy.ops.wm.read_factory_settings(app_template='Video_Editing')
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    base=bpy.context.scene
    name='Camera-Room' if proxy else 'Camera-Room-ProRes'
    scenes=[base]+[base.copy() for _ in records[1:]]
    expected=[]
    for order,(sc,info) in enumerate(zip(scenes,records),1):
        sc.name=f"{order:02d}  {info['name']}  /  "+('Blackout' if info['night'] else 'Dusk')
        sc.use_fake_user=True
        sc.render.fps=60
        sc.render.fps_base=1.
        sc.render.resolution_x=1920
        sc.render.resolution_y=1080
        sc.render.resolution_percentage=100
        sc.render.filepath='//Renders/'+info['base']+'-'
        sc.render.ffmpeg.format='MPEG4'
        sc.render.ffmpeg.codec='H264'
        sc.render.ffmpeg.audio_codec='NONE'
        sc.render.use_sequencer=True
        sc.view_settings.view_transform='Standard'
        sc.frame_start=0
        sc.frame_end=info['frames']-1
        seq=sc.sequence_editor_create()
        cameras={}
        for j,cam in enumerate(info['cameras'],1):
            file=cam['file']
            loc=f'Proxy/{file}.mp4' if proxy else f'Media/{file}.mov'
            if info['night']:
                loc='Blackout/'+loc
            if not proxy and not (folder/loc).is_file():
                loc=str(Path(loc).with_suffix('.mp4'))
            label=cam['id']+'  /  '+cam['label']
            strip=seq.strips.new_movie(label,str(folder/loc),j,0)
            assert strip.fps==60 and strip.content_duration==info['frames']
            strip.color_tag=f'COLOR_{j:02d}'
            strip.select=False
            seq.channels[j].name=label
            cameras[cam['id']]=j
            expected.append((strip,loc))
        top=len(cameras)+1
        seq.channels[top].name='Multicam'
        strip=None
        for i,(frame,id) in enumerate(info['cuts']):
            stop=info['cuts'][i+1][0] if i+1<len(info['cuts']) else info['frames']
            take=seq.strips.new_effect(f"{id}  {frame:03d}",'MULTICAM',top,frame,length=stop-frame)
            take.multicam_source=cameras[id]
            take.color_tag=f'COLOR_{cameras[id]:02d}'
            take.select=i==0
            if i==0:
                seq.active_strip=take
        marks=[(info['action'],info['attack']),
               ('Grab' if info['subject']==9 else 'Impact',info['hit']),
               ('Second wave',info.get('second',-1)),('Throw',info.get('throw',-1))]
        for label,frame in marks:
            if frame>=0:
                sc.timeline_markers.new(label,frame=frame)
        sc.frame_set(0)
    for strip,loc in expected:
        strip.filepath='//'+loc
    path=folder/(name+'.blend')
    bpy.ops.wm.save_as_mainfile(filepath=str(path),relative_remap=False,check_existing=False,compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(path),load_ui=False)
    assert len(bpy.data.scenes)==len(records)
    for sc,info in zip(sorted(bpy.data.scenes,key=lambda s:s.name),records):
        seq=sc.sequence_editor
        assert sc.frame_start==0 and sc.frame_end==info['frames']-1
        raw={v.channel:v for v in seq.strips if v.type=='MOVIE'}
        edit=sorted((v for v in seq.strips if v.type=='MULTICAM'),key=lambda v:v.left_handle)
        assert len(raw)==len(info['cameras']) and len(edit)==len(info['cuts'])
        t=0
        for v,(frame,id) in zip(edit,info['cuts']):
            assert v.left_handle==t==frame
            assert v.multicam_source<len(raw)+1
            source=raw[v.multicam_source]
            assert source.name.startswith(id) and source.left_handle==0 and source.right_handle==info['frames']
            t=v.right_handle
        assert t==info['frames']
        for v in raw.values():
            assert v.filepath.startswith('//') and Path(bpy.path.abspath(v.filepath)).exists()
    print(name,'verified',len(records),'scenes and',len(expected),'cameras',flush=True)


args=sys.argv[sys.argv.index('--')+1:]
root=Path(args[0]).resolve()
data=json.loads((root/'Cameras.json').read_text())
for mode in args[1:] or ['proxy','master']:
    multicam(root,data,mode=='proxy')
