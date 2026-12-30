"""Background Blender entry point. Use tools/render-icons.py for selection and packing."""
import importlib.util
import json
import math
from pathlib import Path
import sys
import zlib

import bpy
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path[:0]=[str(p) for p in Path(__file__).resolve().parents[:2]]
import catalog as cat
import retopology
from blender_shelf import save_library
import studio

spec=importlib.util.spec_from_file_location('supplies',cat.ROOT/'tools/blender-supplies.py')
supplies=importlib.util.module_from_spec(spec)
sys.modules['supplies']=supplies
spec.loader.exec_module(supplies)
inked=('spark','mint','foam','glass','honey','lime','paper','fire')
camera={
    'Prism':(.92,-.685,.42),'Oracle':(.82,-.94,.52),'Glass':(1,-.545,.52),
    'Flux':(.55,-1,.71),'Reservoir':(-.47,-1,.57),'Torch':(-1,-.68,.71),
    'Surge':(-.92,-1,.54),'Hush':(-.94,-1,.43),'Echo':(1,-1,.51),
    'Pinpoint':(.83,-1,.47),'Horizon':(-.81,-1,.45),'Drum':(-.52,-1,.41),
    'Flywheel':(.43,-1,.48),'Choke':(-1,-.76,.48),'Veil':(-.83,-1,.43),
    'Gyro':(.47,-1,.64),'Cascade':(.58,-1,.49),'Laser':(-1,-.81,.45),
    'Cradle':(.63,-1,.47),'Strut':(.54,-1,.44),'Lance':(-.83,-1,.41),'Stub':(-.89,-1,.49),
    'QuickMag':(.61,-1,-.46),'WellMag':(-.66,-1,.36),'SpineMag':(.52,-1,.39),'HeelMag':(-.74,-1,-.37),
    'DuskCoil':(.57,-1,.39),'RedlineCoil':(.57,-1,.39)
}

def part_layout(native):
    """One editable mesh per item. Derive the fitted transforms from game geometry."""
    def extra(whole,base):
        from collections import Counter
        used=Counter(map(tuple,native[base]))
        result=[]
        for tri in native[whole]:
            t=tuple(tri)
            if used[t]:
                used[t]-=1
            else:
                result.append(tri)
        if any(used.values()) or not result:
            raise ValueError('Expected a superset of '+base+' in '+whole)
        return result
    master={k:native[cat.module_mesh(k)] for k in cat.MODULES if k!='Glass'}
    master['Glass']=extra('Lumen.Prism.Glass','Lumen.Prism')
    layouts={k:[(k,(0,0,0))] for k in cat.ITEMS}
    for key in cat.FRAMES:
        # Iron sights disappear when a mounted optic is present. The
        # underlying body stays editable once for every configuration.
        master[key]=native[key+'.body']
        layouts[key+'.body']=list(layouts[key])
        if native[key]!=native[key+'.body']:
            master[key+'.irons']=extra(key,key+'.body')
            layouts[key].append((key+'.irons',(0,0,0)))
    for key,triangles in native.items():
        if key in layouts:
            continue
        parent,part=key.rsplit('.',1)
        if part=='Glass':
            triangles=extra(key,parent)
        elif part=='Lance' and '.' in parent:
            part=parent.split('.')[1]
        source=master[part]
        delta=tuple(x-y for x,y in zip(triangles[0][:3],source[0][:3]))
        if len(source)!=len(triangles) or any(
            any(abs(actual[j]-v-delta[j%3])>1 for j,v in enumerate(tri[:9])) or actual[9:]!=tri[9:]
            for actual,tri in zip(triangles,source)):
            raise ValueError('Unique shape needs a new source mesh for '+key)
        layouts[key]=(layouts[parent] if part=='Glass' else [])+[(part,tuple(v*.00001 for v in delta))]
    return master,layouts

def native_mesh(key,triangles):
    """Re-index the native triangle soup without altering hard material edges."""
    point={}
    faces=[]
    palette={}
    colour=[]
    for tri in triangles:
        face=[]
        for j in (0,6,3):
            v=tuple(c*.00001 for c in tri[j:j+3])
            face.append(point.setdefault(v,len(point)))
        if len(set(face))!=3:
            continue
        faces.append(face)
        col=tuple(tri[9:])
        colour.append(palette.setdefault(col,len(palette)))
    mesh=bpy.data.meshes.new(key)
    mesh.from_pydata(list(point.keys()),[],faces)
    for rgba in palette:
        name='Enamel '+bytes(rgba).hex()
        mesh.materials.append(studio.pigment(name,rgba[:3],rgba[3]))
    for face,index in zip(mesh.polygons,colour):
        face.material_index=index
    mesh.update()
    if mesh.validate(verbose=False):
        raise ValueError('Invalid native triangles in '+key)
    obj=bpy.data.objects.new(key,mesh)
    bpy.context.scene.collection.objects.link(obj)
    return obj,camera.get(key,(-.3,-1,.31)),(-.19 if key in cat.MODULES else 0)

def source(key,native):
    if key in native:
        return native_mesh(key,native[key])
    if key in cat.SUPPLIES:
        i=cat.SUPPLIES.index(key)
        return (supplies.antiserum,supplies.fog,supplies.echo,supplies.bulb,supplies.tangle,
                supplies.shard,supplies.ribbon,supplies.spark)[i]()
    if key in cat.EXTRAS:
        import specimens
        return specimens.build(key)
    if key in cat.AMMO:
        import loads
        return loads.build(key)
    if key in cat.WEARABLES:
        import wearables
        return wearables.build(key)
    if key in cat.WORKSHOP:
        import workshop
        return workshop.build(key)
    import objects
    return objects.build(key)

def library(objects,filename):
    # The grid origin is saved separately, so artist offsets and rotations
    # still affect the object when it is brought back into the studio.
    groups={}
    for key in sorted(objects):
        i=cat.ITEMS[key.split('.')[0]]['id']
        obj,view,roll=objects[key]
        # The ray caster resolves coplanar ink in submission order. Keep just
        # the old triangle ordering and starting corners, never a second mesh.
        retopology.rebuild(obj,keep_order=True)
        title=cat.ITEMS[key.split('.')[0]]['group'].title()
        if title not in groups:
            groups[title]=bpy.data.collections.new(title)
            bpy.context.scene.collection.children.link(groups[title])
        coll=groups[title]
        for original in list(obj.users_collection):
            original.objects.unlink(obj)
        coll.objects.link(obj)
        offset=Vector(((i%11-5)*1.68,0,(4.5-i//11)*1.68))
        obj.location+=offset
        obj['dc_origin']=list(offset)
        obj['dc_camera']=list(view)
        obj['dc_roll']=float(roll)
        obj['dc_item']=key
        obj.asset_mark()
        obj.asset_data.tags.new(title)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                area.spaces.active.shading.color_type='MATERIAL'
                area.spaces.active.overlay.show_floor=False
                area.spaces.active.overlay.show_axis_x=False
                area.spaces.active.overlay.show_cursor=False
                area.spaces.active.region_3d.view_rotation=(.70710678,.70710678,0,0)
                area.spaces.active.region_3d.view_distance=25
                area.spaces.active.region_3d.view_perspective='ORTHO'
    bpy.context.scene['instructions']='Edit named meshes in place. Keep dc_origin and dc_item. Each loose part also drives every fitted view. Use tools/render-icons.py --blend.'
    bpy.context.view_layer.update()
    save_library(filename)

def load_edits(path,needed):
    if not path:
        return {}
    with bpy.data.libraries.load(path,link=False) as (src,dst):
        dst.objects=[name for name in src.objects if name in needed]
    out={}
    for obj in dst.objects:
        if obj.type!='MESH' or 'dc_item' not in obj:
            raise ValueError('Expected a named, editable icon mesh, got '+obj.name)
        bpy.context.scene.collection.objects.link(obj)
        obj.location-=Vector(obj['dc_origin'])
        out[obj['dc_item']]=obj,tuple(obj['dc_camera']),float(obj['dc_roll'])
    if set(out)!=needed:
        raise ValueError('Required studio objects missing from blend file   '+str(needed-set(out)))
    return out

def run(options):
    if bpy.data.filepath or bpy.data.is_dirty:
        raise ValueError('Use a clean, background session')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig=cat.read_lighting(Path(options['lighting']))
    s=rig['samples_per_axis']
    dst=Path(options['out'])
    keys=options['keys']
    meshes=cat.mesh_source()
    cameras=cat.frame_cameras(meshes)
    native,layouts=part_layout(meshes)
    draws=set(keys)
    for key in keys:
        if '.' in key and not key.endswith('.body'):
            draws.add(cat.dependencies(key)[1])
    required={item for drawing in draws for item,offset in layouts[drawing]}
    if options['blend']:
        objects=load_edits(options['blend'],required)
    else:
        import primitives
        for name,hexcolour in supplies.COLORS.items():
            studio.pigment(name,bytes.fromhex(hexcolour),name in inked)
        objects={}
        for key in sorted(required):
            model=source(key,native)
            model[0].name=key
            objects[key]=model
    bpy.context.view_layer.update()
    geometry={name:studio.geometry(model[0]) for name,model in objects.items()}
    hashes={name:studio.signature(geometry[name],view,roll) for name,(_,view,roll) in objects.items()}
    signatures={}
    for key in keys:
        drawings=[key]
        if '.' in key and not key.endswith('.body'):
            drawings.append(cat.dependencies(key)[1])
        parts=[(hashes[part],offset) for drawing in drawings for part,offset in layouts[drawing]]
        signatures[key]=cat.digest(json.dumps(parts).encode())
    (dst/'signatures.json').write_text(json.dumps(signatures))
    if options.get('scan'):
        return
    cache={}
    def draw(key):
        if key in cache:
            return cache[key]
        frame=key.split('.')[0]
        _,view,roll=objects[layouts[key][0][0]]
        sources=[(geometry[part],offset) for part,offset in layouts[key]]
        if frame in cat.FRAMES:
            view=tuple(rig['device_camera'])
            roll=math.radians(rig['device_roll_degrees'])
            w,h=(228,176) if frame in cat.SIDEARMS else (292,216)
            bounds=cameras[frame]
        else:
            info=cat.ITEMS[key]
            area=info['width']*info['height']
            # 1x1 art remains oversampled against 38–50 px stash cells.
            w=h=101 if area==1 else 132 if area<=3 else 148
            if key in cat.WORKSHOP:
                w=h=96
            bounds=None
        try:
            data=studio.raster(sources,view,roll,bounds,w,h,s)
        except ValueError as error:
            raise ValueError(f'{key}   {error}') from error
        if key.endswith('.body'):
            cache[key]=data
        return data
    result={}
    for i,key in enumerate(keys):
        base=None
        if '.' in key and not key.endswith('.body'):
            base=draw(cat.dependencies(key)[1])
        try:
            pixels,offset=studio.lighting(draw(key),rig,zlib.crc32(key.encode()),under=base)
        except ValueError as error:
            raise ValueError(f'{key}   {error}') from error
        h,w=pixels.shape[:2]
        result[key]=offset if key.split('.')[0] in cat.FRAMES else [0,0]
        (dst/cat.filename(key)).write_bytes(cat.png_bytes(w,h,pixels.tobytes()))
        print(f'  {i+1:2}/{len(keys)}  {key:<24} {w:3} x {h:3}',flush=True)
    if options['library']:
        library(objects,options['library'])
    (dst/'result.json').write_text(json.dumps(result))

if __name__=='__main__':
    run(json.loads(Path(sys.argv[sys.argv.index('--')+1]).read_text()))
