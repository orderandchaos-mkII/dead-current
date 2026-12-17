"""Assemble one sequence in Blender, then decode the result before publishing it."""
import sys
from pathlib import Path

import bpy
import numpy as np

mode,folder,dest,slug,width=sys.argv[sys.argv.index('--')+1:]
source,output=Path(folder).resolve(),Path(dest).resolve()
width=int(width)
height=width*9//16
lines=(source/(slug+'.tsv')).read_text().splitlines()
title,group,tint,count,fps=lines[0].split('\t')
n,fps=int(count),int(fps)
path=output/(slug+'.mp4')
s=bpy.context.scene
s.frame_start,s.frame_end=1,n
s.view_settings.view_transform='Standard'
s.view_settings.look='None'
s.sequencer_colorspace_settings.name='sRGB'
r=s.render
r.resolution_x,r.resolution_y,r.resolution_percentage=width,height,100
r.fps,r.fps_base=fps,1
r.dither_intensity=0
e=s.sequence_editor_create()

if mode=='encode':
    paths=[source/f'{slug}-{i+1000}.tga' for i in range(n)]
    for image in paths:
        if image.stat().st_size!=18+width*height*3:
            raise RuntimeError(f'Truncated frame {image}')
    strip=e.strips.new_image(title,str(paths[0]),1,1)
    for image in paths[1:]:
        strip.elements.append(image.name)
    if strip.duration!=n:raise RuntimeError('Sequence length')
    r.image_settings.media_type='VIDEO'
    r.image_settings.file_format='FFMPEG'
    r.filepath=str(path)
    q=r.ffmpeg
    q.format,q.codec='MPEG4','H264'
    q.constant_rate_factor='CUSTOM'
    q.custom_constant_rate_factor=16
    q.ffmpeg_preset='GOOD'
    q.gopsize=30
    q.audio_codec='NONE'
    s.frame_set(1)
    bpy.ops.render.render(animation=True)
elif mode=='verify':
    strip=e.strips.new_movie(title,str(path),1,1)
    if (strip.duration!=n or strip.fps!=fps or strip.elements[0].orig_width!=width
            or strip.elements[0].orig_height!=height):
        raise RuntimeError(f'Unexpected frames or dimensions in {path}')
    r.image_settings.file_format='JPEG'
    r.image_settings.color_mode='RGB'
    r.image_settings.quality=96
    folder=output/'checks'/slug
    folder.mkdir(exist_ok=True,parents=True)
    # Probe the boundary and middle of each motion, all quarters of the turn
    # and both sides of the loop. Compare the actual decoded pixels with GL.
    cuts=[int(line.split('\t')[0]) for line in lines[1:]]+[n]
    probe=set(cuts[:-1])|{0,n//4,n//2,n*3//4,n-1}
    probe.update((a+b)//2 for a,b in zip(cuts,cuts[1:]))
    peak=0.
    for f in sorted(probe):
        s.frame_set(f+1)
        r.filepath=str(folder/f'{f:04d}.jpg')
        bpy.ops.render.render(write_still=True)
        if not Path(r.filepath).is_file():raise RuntimeError('Failed decode')
        image=bpy.data.images.load(r.filepath,check_existing=False)
        try:
            decoded=np.empty(width*height*4,dtype='float32')
            image.pixels.foreach_get(decoded)
            # A byte-backed sRGB image supplies normalised display values.
            pixels=decoded.reshape(height,width,4)[::7,::7,:3]
            original=np.fromfile(source/f'{slug}-{1000+f}.tga',dtype='uint8',offset=18)
            original=original.reshape(height,width,3)[::7,::7,::-1]
            err=float(abs(255*pixels-original).mean())
            peak=max(peak,err)
            if not err<7:raise RuntimeError(f'Frame {f} mismatch of {err:.2f} levels')
        finally:
            bpy.data.images.remove(image)
    print(f'Checked {title}, {n} frames, {fps} fps, {len(probe)} decoded poses, max mean error {peak:.2f}')
else:
    raise RuntimeError('Expected encode or verify')
