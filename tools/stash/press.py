"""Large ink impressions of the editable stash models for the field catalogue.

Run in background Blender, with -- followed by an output directory. Optional
item keys after the directory limit the proof to the named models.
"""
from pathlib import Path
import math
import sys
import zlib

import bpy
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bake
import catalog as cat
import studio


def preview(dst,keys,meshes,layout,objects,rig):
    """Render the sampler at 3×, preserving the inventory's exact rectangles."""
    cameras=cat.frame_cameras(meshes)
    manifest=cat.read_manifest(cat.ART/'plates')
    geometry={name:studio.geometry(model[0]) for name,model in objects.items()}
    rig.update(samples_per_axis=1,outline=3)
    def draw(k):
        frame=k.split('.')[0]
        width,height=(228,176) if frame in cat.SIDEARMS else (292,216)
        sources=[(geometry[n],offset) for n,offset in layout[k]]
        return studio.raster(sources,rig['device_camera'],math.radians(rig['device_roll_degrees']),
                             cameras[frame],width*3,height*3,1)
    body=None
    for k in sorted(keys):
        frame=k.split('.')[0]
        if frame!=body:
            base=draw(frame+'.body')
            body=frame
        pixels,(x,y)=studio.lighting(base if k.endswith('.body') else draw(k),rig,zlib.crc32(k.encode()),
                                     under=base if '.' in k and not k.endswith('.body') else None)
        filename=cat.filename(k)
        w,h,_=cat.pixels((cat.ART/'plates'/filename).read_bytes())
        x-=3*manifest[k]['offset'][0]
        y-=3*manifest[k]['offset'][1]
        box=np.zeros((3*h,3*w,4),np.uint8)
        # Keep one common origin even if the ink edge shifts by a texel.
        x0,y0=max(0,x),max(0,y)
        x1,y1=min(3*w,x+pixels.shape[1]),min(3*h,y+pixels.shape[0])
        box[y0:y1,x0:x1]=pixels[y0-y:y1-y,x0-x:x1-x]
        if not box[:,:,3].any():
            raise ValueError('Blank workbench image for '+k)
        (dst/filename).write_bytes(cat.png_bytes(3*w,3*h,box.tobytes()))
        print(k,w*3,h*3,flush=True)


def main():
    dst,*keys=sys.argv[sys.argv.index('--')+1:]
    dst=Path(dst)
    dst.mkdir(exist_ok=True,parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    shelf=cat.ROOT/'art/models/Dead Current - Stash.blend'
    meshes=cat.mesh_source()
    _,layout=bake.part_layout(meshes)
    sampler=keys and keys[0]=='--preview'
    if sampler:
        keys=keys[1:]
    if not keys:
        keys=[*cat.FRAMES,*cat.MODULES,'NightGlass','Liner',*cat.AMMO]
    objects=bake.load_edits(str(shelf),{name for k in keys for name,_ in layout[k]})
    bpy.context.view_layer.update()
    rig=cat.read_lighting(cat.ART/'studio.json')
    if sampler:
        return preview(dst,keys,meshes,layout,objects,rig)
    rig.update(samples_per_axis=1,outline=2.6,hatching=.34,grain=6,wear=.6)
    for k in keys:
        _,camera,roll=objects[k]
        sources=[(studio.geometry(objects[n][0]),offset) for n,offset in layout[k]]
        if k in cat.FRAMES:
            camera=(.188,-1,.171)
            roll=math.radians(-1.2)
            width=1650 if k in cat.SIDEARMS else 2272
            # Every drawing gets an independent close profile. The camera
            # fits the visible silhouette without an unprinted layer margin.
            coords=studio.project(sources,camera,roll)[-1]
            height=math.ceil((abs(coords[:,1]).max()*2+.026)*width)
        else:
            width=height=448
        raster=studio.raster(sources,camera,roll,None,width,height,1)
        rgba,_=studio.lighting(raster,rig,zlib.crc32(k.encode()))
        del raster
        h,w=rgba.shape[:2]
        (dst/cat.filename(k)).write_bytes(cat.png_bytes(w,h,rgba.tobytes()))
        print(k,w,h,flush=True)


if __name__=='__main__':
    main()
