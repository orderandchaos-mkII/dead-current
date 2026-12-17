"""Bake the two raid states and two distances per prop. Offline, no requests.
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/loot-meshes.py
"""
import gzip
import json
import struct
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

ROOT=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
for name in ('tools','tools/containers','tools/stash'):
    sys.path.insert(0,str(ROOT/name))
import studio
import forms
import pickups
import reconstruct
import distant

TYPES=json.loads((ROOT/'art/containers/catalogue.json').read_text())
ITEMS=json.loads((ROOT/'art/icons/catalogue.json').read_text())
# gear.hpp reserves all indices from RelaySlip on for papers and quest
# items without loose meshes. The first container follows the surface table.
SURFACE_ITEMS=next(entry['id'] for entry in ITEMS if entry['key']=='RelaySlip')
# Longest side in metres. A pick-up fits on a 20 cm square support.
LOOSE={
    'Water':.247,'Ration':.178,'Patch':.153,'Cell':.178,'Cable':.193,
    'Motor':.20,'Tape':.135,'Circuit':.169,'Amber':.131,'Pearl':.124,
    'Prism':.184,'Bandage':.138,'Trauma':.193,'Stim':.173,'Salts':.139,
    'Flare':.232,'Glowstick':.224,'Torch':.184,'Cassette':.128,'Coil':.181,
    'Idol':.22,'Antiserum':.167,'FogCapsule':.172,'EchoLure':.197,
    'FlareBulb':.164,'TanglePad':.184,'LumenShard':.163,'VesperRibbon':.16,
    'KiteSpark':.151,'LumenCinder':.174,'VesperLace':.164,'KiteWisp':.151
}
assert LOOSE.keys() <= {entry['key'] for entry in ITEMS if entry['id']<SURFACE_ITEMS}
TRI=struct.Struct('<9h6H4B')
SIDE=512
UNIT=4096
PAINT={}
def ink(rgb,mat):
    key=tuple(rgb)+(mat,)
    if key not in PAINT:
        name='DC '+'%02x%02x%02x'%tuple(rgb)
        PAINT[key]=studio.pigment(name,rgb,mat==1)
    return PAINT[key]

def make_object(name,faces,prints):
    # Weld the generated shell's corners in Blender, leaving UV seams on
    # loops. A seam or a bevel cannot introduce an extra draw call.
    verts,polys,indices,uvs=[],[],{},[]
    slots,assignment={},[]
    for points,rgb,mat,uv in faces:
        ids=[]
        for x,y,z in points:
            key=(round(x,6),round(-z,6),round(y,6))
            if key not in indices:
                indices[key]=len(verts)
                verts.append(key)
            ids.append(indices[key])
        if len(set(ids))<3:continue
        polys.append(ids)
        uvs.extend(uv)
        material=prints[mat-45] if mat>=45 else ink(rgb,mat)
        if material not in slots:slots[material]=len(slots)
        assignment.append(slots[material])
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],polys)
    for mat in slots:mesh.materials.append(mat)
    mesh.polygons.foreach_set('material_index',assignment)
    layer=mesh.uv_layers.new(name='UVMap')
    layer.data.foreach_set('uv',np.asarray(uvs,np.float32).ravel())
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    return obj

def texture(img):
    # Reduce the 2K paint maps in linear light for the shared runtime atlas.
    w,h=img.size
    assert w==h and w%SIDE==0
    values=np.empty(w*h*4,np.float32)
    img.pixels.foreach_get(values)
    rgb=values.reshape(SIDE,h//SIDE,SIDE,w//SIDE,4).mean(axis=(1,3))[:,:,:3]
    srgb=np.where(rgb<=.0031308,rgb*12.92,1.055*np.maximum(0,rgb)**(1/2.4)-.055)
    return (np.clip(srgb*63+.5,0,63).astype('uint8')*4).tobytes()

def read_object(obj,limit=None):
    if limit:
        mod=obj.modifiers.new('Silhouette','DECIMATE')
        mod.ratio=min(1.,limit/max(1,len(obj.data.polygons)))
        mod.use_collapse_triangulate=True
    ev=obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh=ev.to_mesh()
    try:
        mesh.calc_loop_triangles()
        materials=[]
        for m in mesh.materials:
            index=m.get('dc_layer',-1)
            if index>=0:materials.append(((255,255,255),45+index))
            else:
                rgb=tuple(min(255,round(studio.srgb(max(0,c))*255)) for c in m.diffuse_color[:3])
                materials.append((rgb,1 if m.get('dc_glow') else 13))
        layer=mesh.uv_layers.active
        pts=[(v.co.x,v.co.z,-v.co.y) for v in mesh.vertices]
        result=[]
        for t in mesh.loop_triangles:
            rgb,mat=materials[t.material_index]
            uv=[layer.data[j].uv[:] for j in t.loops] if mat>=45 else ((0,0),)*3
            result.append((tuple(pts[j] for j in t.vertices),rgb,mat,uv))
        return result
    finally:
        ev.to_mesh_clear()
        if limit:obj.modifiers.remove(mod)

def loose_geometry(obj,key,budget):
    # The sculpt is mostly quads and bevels. Blender's collapse ratio
    # applies to evaluated triangles, including the existing modifiers.
    evaluated=obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    evaluated.calc_loop_triangles()
    ratio=min(1.,budget/max(1,len(evaluated.loop_triangles)))
    mod=obj.modifiers.new('Raid size','DECIMATE')
    mod.ratio=ratio
    mod.use_collapse_triangulate=True
    points,faces,slots,inks,lit=studio.geometry(obj)
    obj.modifiers.remove(mod)
    a=np.array([(p.x,p.z,-p.y) for p in points])
    a-=a.min(axis=0)
    ext=a.max(axis=0)
    a[:,0]-=ext[0]/2
    a[:,2]-=ext[2]/2
    a*=min(LOOSE[key]/max(ext),.2/max(ext[0],ext[2]),.269/ext[1])
    pickups.anchor(key,a,faces,UNIT)
    colours=[tuple(int(np.clip(round(v),0,255)) for v in c) for c in inks]
    return [(tuple(a[j] for j in tri),colours[s],1 if lit[s] else 13,((0,0),)*3)
            for tri,s in zip(faces,slots)]

def encode(faces):
    # Ground again after decimation. Discard triangles that collapse on
    # the final 1/4096 m lattice, and reject a floating surviving layer.
    points=np.array([tri for tri,*_ in faces],np.float64)
    points[:,:,1]-=points[:,:,1].min()
    p=np.rint(points*UNIT).astype(np.int64)
    valid=np.any(np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]),axis=1)
    p=p[valid]
    p[:,:,1]-=p[:,:,1].min()
    if not len(p) or np.abs(p).max()>=4096*3:raise ValueError('Invalid mesh extents')
    data=bytearray()
    # Simplifying a zipper, strap or panel can fold two faces onto exactly
    # the same lattice points. Loot is opaque and drawn double sided with
    # GL_LESS, so only the first face ever contributes its colour and UV.
    seen=set()
    for coords,i in zip(p,np.nonzero(valid)[0]):
        key=tuple(sorted(map(tuple,coords)))
        if key in seen:continue
        seen.add(key)
        _,rgb,mat,uv=faces[i]
        tex=[min(65535,max(0,round(65535*a))) for pair in uv for a in pair]
        data.extend(TRI.pack(*coords.ravel(),*tex,*rgb,mat))
    return data

def record(index,state,near,far):
    a,b=encode(near),encode(far)
    count=len(a)//TRI.size,len(b)//TRI.size
    print('  mesh %2d.%d   %4d / %4d'%(index,state,*count))
    return struct.pack('<4H',index,state,*count)+a+b

def save(path,rows,texture_layers):
    payload=struct.pack('<4s4H',b'DCF1',SURFACE_ITEMS,len(rows),SIDE,len(texture_layers))
    payload+=b''.join(texture_layers)+b''.join(rows)
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(gzip.compress(payload,compresslevel=9,mtime=0))
    print(path.name,len(rows),'meshes,',path.stat().st_size,'bytes')

def main():
    if bpy.data.filepath or bpy.data.is_dirty:raise RuntimeError('Run with --factory-startup')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rows,compare,images,prints=[],[],[],[]
    groups={}
    for group in ('Sealed','Searched','Local comparison'):
        collection=bpy.data.collections.new(group)
        bpy.context.scene.collection.children.link(collection)
        groups[group]=collection
    for i,entry in enumerate(TYPES):
        print(entry['name'])
        assert entry['id']==i+1
        source=None
        if 'source' in entry:
            source,mat,img=reconstruct.source(ROOT,entry)
            assert len(images)==i
            prints.append(mat)
            images.append(texture(img))
        for opened in (0,1):
            for alternate in range(2 if source else 1):
                label='Local comparison' if alternate else 'Searched' if opened else 'Sealed'
                mesh=(reconstruct.rebuild(entry,source,opened) if source and not alternate
                      else forms.design(entry,opened))
                name=entry['name']+(' / Open' if opened else ' / Closed')+(' / Local' if alternate else '')
                obj=make_object(name,mesh,prints)
                groups[label].objects.link(obj)
                # Preserve textured lip seams and legible painted labels.
                # The three wearable types also supply animated body panels.
                wearable=entry['pool'] in {'Duffel','Field','Suitcase'}
                if source and not alternate and not wearable:
                    near=read_object(obj,1500 if opened else 960)
                else:
                    near=read_object(obj)
                if entry['pool']=='Drum':
                    far=pickups.drum(entry['size'],opened)
                elif source and opened and not alternate:
                    extras=distant.lining(entry)
                    shell=make_object('Distant shell',reconstruct.rebuild(entry,source,True,trim=False),prints)
                    groups[label].objects.link(shell)
                    try:
                        far=read_object(shell,225-len(extras))+extras
                    finally:
                        data=shell.data
                        bpy.data.objects.remove(shell,do_unlink=True)
                        bpy.data.meshes.remove(data)
                else:
                    design=distant.design(entry,opened) if not source else None
                    far=design or read_object(obj,225 if opened else 160)
                table=compare if alternate else rows
                table.append(record(SURFACE_ITEMS+entry['id'],opened,near,far))
                obj['dc_pool']=entry['pool']
                obj['dc_searched']=bool(opened)
                obj.location=((i%5)*1.74,((i//5)*2+opened+8*alternate)*1.63,0)
    # Save the studio on request. It is never needed by a build or a raid.
    if '--studio' in sys.argv:
        path=ROOT/'captures/local/blender'/'Dead Current - Containers.blend'
        path.parent.mkdir(parents=True,exist_ok=True)
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
    scene=str(ROOT/'art/models/Dead Current - Stash.blend')
    with bpy.data.libraries.load(scene,link=False) as (src,dst):
        dst.objects=[name for name in src.objects if name in LOOSE]
    objects={o['dc_item']:o for o in dst.objects}
    if set(objects)!=set(LOOSE):raise ValueError('Missing '+str(LOOSE.keys()-objects.keys()))
    for entry in ITEMS:
        key=entry['key']
        if key not in LOOSE:continue
        obj=objects[key]
        bpy.context.scene.collection.objects.link(obj)
        obj.location-=Vector(obj['dc_origin'])
        print(key)
        if key in pickups.profiles or key in pickups.distant:
            points=studio.geometry(obj)[0]
            ext=np.ptp([(p.x,p.z,-p.y) for p in points],axis=0)
            size=ext*min(LOOSE[key]/max(ext),.2/max(ext[0],ext[2]),.269/ext[1])
            far=pickups.make(key,size,False)
        else:
            far=loose_geometry(obj,key,130 if key in {'Pearl','Prism'} else 186)
        near=(pickups.make(key,size,True) if key in pickups.profiles else
              loose_geometry(obj,key,760 if key=='VesperRibbon' else 620))
        rows.append(record(entry['id'],0,near,far))
    assert len(rows)==2*len(TYPES)+len(LOOSE)
    save(ROOT/'assets/finds.bin.gz',rows,images)
    save(ROOT/'captures/local/containers-local.bin.gz',compare,[])

if __name__=='__main__':main()
