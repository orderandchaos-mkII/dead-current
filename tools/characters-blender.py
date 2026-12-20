"""Create a separate, editable animation and wardrobe project using Blender 5.
Run from Blender's background mode with factory settings. See MODELS.md in the project root.
"""
from pathlib import Path
import argparse
import math
import sys

import bpy
from mathutils import Vector, Euler

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import retopology
from blender_shelf import save_library

MODELS = ROOT / 'art/models'
RIVALS = ['lamplighter', 'mire-runner', 'switchback', 'linekeeper']
OTHERS = ['courier', 'warden', 'constable', 'marsh-patrol']
ORDER = RIVALS + OTHERS
TITLE = dict(zip(ORDER,['Lamplighter','Mire Runner','Switchback','Linekeeper','Wire Runner',
                       'Flood Warden','Canal Constable','Marsh Patrol']))
CLIPS = [('Idle', 1, 1), ('Walk', 97, 2), ('Crouch', 157, 1), ('Search', 217, 1),
         ('Run', 301, 2), ('Prone', 349, 1), ('Crawl', 409, 2), ('TurnL', 481, 1), ('TurnR', 505, 1)]
FPS = 30
ROOT_NAME = 'DC  /  Deform'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, default=ROOT / 'captures/local/blender/Dead Current - Characters.blend')
parser.add_argument('--verify', action='store_true')
parser.add_argument('--render', type=Path)
parser.add_argument('--preview', action='store_true',help='Test the layout with just the candidate and static meshes')
args = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
args.output = args.output.resolve()

def require(test,msg):
    if not test:
        raise RuntimeError(msg)

def setup(scene):
    scene.unit_settings.system = 'METRIC'
    scene.render.fps = FPS
    scene.render.fps_base = 1
    scene.frame_start = 1
    scene.frame_end = 528
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 12 if not args.preview else 3
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.render.resolution_x = 1920 if not args.preview else 1080
    scene.render.resolution_y = 900 if not args.preview else 506
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.world = bpy.data.worlds.new(scene.name+' / Twilight')
    scene.world.use_nodes = True
    scene.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.06,.045,.128,1)
    scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.52
    for clip, frame, _ in CLIPS:
        scene.timeline_markers.new(clip.upper(),frame=frame)
    return scene

def folder(parent,name):
    c = bpy.data.collections.new(name)
    parent.children.link(c)
    return c

def move(ob,col):
    for link in list(ob.users_collection):
        link.objects.unlink(ob)
    col.objects.link(ob)

def get_glb(path):
    """Keep skin and GLB-declared meshes only, discarding importer helper shapes."""
    require(path.is_file(),f'Missing {path}')
    existing = set(bpy.data.objects)
    before = set(bpy.data.actions)
    bpy.ops.object.select_all(action='DESELECT')
    result = bpy.ops.import_scene.gltf(filepath=str(path), import_pack_images=True)
    require('FINISHED' in result,str(path))
    added = set(bpy.data.objects)-existing
    arms = [ob for ob in added if ob.type=='ARMATURE']
    arm = arms[0] if arms else None
    meshes = []
    for ob in added:
        if ob==arm:
            continue
        if ob.type=='MESH' and (not arm or ob.parent==arm or any(m.type=='ARMATURE' for m in ob.modifiers)):
            meshes.append(ob)
        elif ob.type=='MESH':
            for bone in arm.pose.bones:
                if bone.custom_shape==ob:
                    bone.custom_shape=None
            bpy.data.objects.remove(ob,do_unlink=True)
    require(len(meshes)==1,f'Expected a single mesh in {path}')
    retopology.rebuild(meshes[0])
    meshes[0]['Source'] = path.relative_to(ROOT).as_posix()
    meshes[0].asset_mark()
    meshes[0].asset_data.tags.new('Fitted' if arm else 'Native LOD')
    return meshes[0],arm,list(set(bpy.data.actions)-before)

def schedule(arm, actions):
    ad=arm.animation_data_create()
    ad.action=None
    for t in list(ad.nla_tracks):
        ad.nla_tracks.remove(t)
    track=ad.nla_tracks.new()
    track.name='01  /  Motion review'
    for name,start,repeats in CLIPS:
        act=actions[name]
        act.use_fake_user=True
        strip=track.strips.new(name,start,act)
        strip.repeat=repeats
        strip.extrapolation='NOTHING'
        strip.blend_type='REPLACE'
        if len(act.slots):
            strip.action_slot=act.slots[0]
    ad.use_nla=True
    arm.data.display_type='STICK'
    arm.show_in_front=False
    arm.data.show_names=False
    arm.data.show_axes=False
    arm['Guide']='     '.join(f'{start}   {name}' for name, start, _ in CLIPS)
    arm['Rig']='25 weighted joints and a ground root. Add a separate control rig before editing animation.'
    require(len(arm.data.bones)==26,'Unexpected skeleton')
    for bone in arm.pose.bones:
        bone.custom_shape=None

def rebind(mesh,src,arm):
    require(src is not None and len(src.data.bones)==26,'Skeleton mismatch at '+mesh.name)
    for b in src.data.bones:
        match=arm.data.bones[b.name]
        require(max(abs(value) for row in b.matrix_local-match.matrix_local for value in row)<.0004,
                f'Bind transforms differ at {mesh.name} / {b.name}')
    mesh.parent=arm
    for mod in mesh.modifiers:
        if mod.type=='ARMATURE':
            mod.object=arm
    require(mesh.find_armature()==arm,'Failed to bind '+mesh.name)
    for group in mesh.vertex_groups:
        require(group.name in arm.data.bones,'Unknown bone '+group.name)

def convert_colours(ob):
    # In Solid mode Blender expects a single colour source per viewport.
    # Give the material-only mannequin a matching colour attribute as well.
    if ob.data.color_attributes:
        return
    attr=ob.data.color_attributes.new(name='Color',type='BYTE_COLOR',domain='CORNER')
    for poly in ob.data.polygons:
        m=ob.data.materials[poly.material_index]
        for i in poly.loop_indices:
            attr.data[i].color=m.diffuse_color

def reference(name, col, head, x, z):
    where='headshots' if head else 'authority' if name in ('constable','marsh-patrol') else 'characters'
    path=ROOT/'art'/where/(name+'.png')
    image=bpy.data.images.load(str(path),check_existing=True)
    image.name=TITLE[name]+(' / Face' if head else ' / Figure')
    image.pack()
    obj=bpy.data.objects.new(image.name,None)
    obj.empty_display_type='IMAGE'
    obj.data=image
    obj.empty_display_size=1.13 if head else 2.09
    obj.empty_image_depth='BACK'
    obj.rotation_euler=(math.pi*.5,0,0)
    obj.location=(x,.21,z)
    obj.hide_render=True
    obj.hide_select=True
    col.objects.link(obj)

def material(name, base, glow=0, metallic=0, rough=.41):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*base,1.)
    m.use_nodes=True
    bsdf=m.node_tree.nodes.get('Principled BSDF')
    bsdf.inputs['Base Color'].default_value=m.diffuse_color
    bsdf.inputs['Metallic'].default_value=metallic
    bsdf.inputs['Roughness'].default_value=rough
    if glow:
        bsdf.inputs['Emission Color'].default_value=m.diffuse_color
        bsdf.inputs['Emission Strength'].default_value=glow
    return m

def block(col,name,pos,dims,mat,bev=0):
    verts=[(i*dims[0]/2,j*dims[1]/2,k*dims[2]/2) for k in(-1,1)for j in(-1,1)for i in(-1,1)]
    faces=[(0,2,3,1),(4,5,7,6),(0,1,5,4),(1,3,7,5),(3,2,6,7),(2,0,4,6)]
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    mesh.materials.append(mat)
    ob=bpy.data.objects.new(name,mesh)
    col.objects.link(ob)
    ob.location=pos
    if bev:
        bevel=ob.modifiers.new('Rolled edges','BEVEL')
        bevel.width=bev
        bevel.segments=2
    convert_colours(ob)
    return ob

def label(col,name,where,size,mat):
    data=bpy.data.curves.new(name,'FONT')
    data.body=name
    data.size=size
    data.align_x='CENTER'
    data.align_y='CENTER'
    data.extrude=.0008
    data.space_character=1.15
    data.materials.append(mat)
    ob=bpy.data.objects.new(name,data)
    col.objects.link(ob)
    ob.rotation_euler.x=math.pi*.5
    ob.location=where
    return ob

def point(col,name,data,location,at):
    ob=bpy.data.objects.new(name,data)
    col.objects.link(ob)
    ob.location=location
    ob.rotation_euler=(Vector(at)-Vector(location)).to_track_quat('-Z','Y').to_euler()
    return ob

def studio(scene,cast,actors, title, lab=False):
    room=folder(scene.collection,title+'  /  Studio')
    art=folder(room,title+'  /  Stage')
    tech=folder(room,title+'  /  Light and camera')
    dark=material('Tarmac',(.019,.016,.041),metallic=.35,rough=.35)
    panel=material('Violet powder coat',(.058,.035,.105),metallic=.12,rough=.64)
    hot=material('Foundry pink',(.94,.016,.193),1.5)
    cool=material('Verdigris',(.068,.875,.60),1.45)
    cream=material('Bone',(.88,.805,.681),.8)
    width=3.15 if lab else 6.39
    block(art,'Floor',(0,0,-.216),(width*3,9,.059),dark)
    block(art,'Backing',(0,1.52,1),(width*3,.114,6),dark)
    for i,stem in enumerate(cast):
        x=(i-(len(cast)-1)*.5)*1.47
        ob=actors[stem]
        if not lab:
            ob.location.x=x
            ob.rotation_mode="XYZ"
            ob.rotation_euler.z=math.radians([14,6,-6,-14][i])
        trim=cool if (i%2) else hot
        block(art,TITLE.get(stem,'Fitting')+'  /  Ground',(x,0,-.092),(1.426,1.19,.18),dark,.018)
        block(art,'Inlay',(x,-.602,-.015),(1.38,.008,.011),trim)
        block(art,'Panel',(x,1.377,1.224),(1.42,.05,3.24),panel,.047)
        block(art,'Border',(x-.673,1.325,1.386),(.012,.016,2.671),trim)
        label(art,TITLE.get(stem,'Shared rig').upper(),(x,-.604,-.086),.092,cream)
        for j in range(3):
            tick=block(art,'Index',(x-.15+j*.15,1.274,2.177),(.082,.016,.107),trim)
            tick.rotation_euler.y=.269
    for name,pos,power,rgb,size in [
        ('Paper',(-1,-4.3,5.1),710,(1,.813,.71),4.1),
        ('Debris',(2,-2.4,1.74),107,(.47,.55,1),3.3),
        ('Canal',(-2,1.01,3.3),394,(.047,1,.67),2.7),
        ('Relay',(2.4,.93,3.4),544,(1,.032,.214),2.4)]:
        data=bpy.data.lights.new(title+' / '+name,'AREA')
        data.energy=power
        data.color=rgb
        data.shape='DISK'
        data.size=size
        point(tech,name,data,pos,(0,0,1))
    data=bpy.data.cameras.new(title+' / Lens')
    data.type='ORTHO'
    data.ortho_scale=5.85 if lab else width
    scene.camera=point(tech,title+' / Camera',data,(0,-10,2.26),(0,0,1.007))
    tech.hide_viewport=True
    if lab:
        art.hide_viewport=True
    return room


def scene_for_cast(name,stems,arm,templates,actions):
    scene=setup(bpy.data.scenes.new(name))
    base=folder(scene.collection,name+'  /  Players')
    actors={}
    for stem in stems:
        col=folder(base,TITLE[stem]+'  /  Review')
        target=arm.copy()
        target.name=TITLE[stem]+'  /  Armature'
        col.objects.link(target)
        # Separate actions by object, with one shared set of action datablocks.
        target.animation_data_clear()
        schedule(target,actions)
        ob=templates[stem].copy()
        ob.asset_clear()
        ob.name=TITLE[stem]+'  /  Preview'
        col.objects.link(ob)
        rebind(ob,arm,target)
        actors[stem]=target
    studio(scene,stems,actors,name)
    scene.frame_set(23)
    return scene

def scene_lods():
    scene=setup(bpy.data.scenes.new('04  /  Native LODs'))
    # Always import into the current scene, then move to an isolated collection.
    for level,distance in enumerate([2,14,36]):
        row=folder(scene.collection,'LOD %d  /  %d m'%(level,distance))
        for i,stem in enumerate(ORDER):
            ob,arm,_=get_glb(MODELS/'native'/f'{stem}-lod{level}.glb')
            require(arm is None,'Native reference should have no skeleton')
            ob.name=TITLE[stem]+'  /  LOD '+str(level)
            ob.location=((i-3.5)*1.18,0,(2-level)*2.24)
            ob['Triangles']=len(ob.data.loop_triangles)
            move(ob,row)
    return scene

def set_view():
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type!='VIEW_3D':
                continue
            view=area.spaces.active
            view.clip_start=.004
            view.clip_end=180
            view.shading.type='SOLID'
            view.shading.light='STUDIO'
            view.shading.color_type='VERTEX'
            view.shading.show_cavity=True
            view.shading.cavity_type='WORLD'
            view.shading.show_shadows=False
            view.shading.show_object_outline=True
            view.shading.background_type='VIEWPORT'
            view.shading.background_color=(.026,.018,.05)
            view.overlay.show_floor=False
            view.overlay.show_axis_x=False
            view.overlay.show_axis_y=False
            view.overlay.show_text=True
            view.overlay.show_cursor=False
            view.overlay.show_relationship_lines=False
            view.region_3d.view_distance=3.05
            view.region_3d.view_perspective='ORTHO'
            view.region_3d.view_location=Vector((0,0,.947))
            view.region_3d.view_rotation=Euler((math.pi*.5,0,0)).to_quaternion()
            view.show_region_ui=False

def build():
    require(bpy.app.background,'Run only in background mode. Open files are never changed.')
    require(not bpy.data.filepath,'Run only with an empty factory startup.')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    lab=setup(bpy.context.scene)
    lab.name='01  /  Motion Lab'
    skeleton=folder(lab.collection,'01  /  Deform rig')
    closet=folder(lab.collection,'02  /  Skins')
    plates=folder(lab.collection,'03  /  Ink references')
    guide,master,clips=get_glb(MODELS/'rig'/'courier-rig.glb')
    master.name=ROOT_NAME
    master.data.name='Humanoid  /  26'
    guide.name='Fitting mannequin'
    move(master,skeleton)
    ref=folder(closet,'00  /  Fitting mannequin')
    ref.hide_viewport=ref.hide_render=not args.preview
    move(guide,ref)
    convert_colours(guide)
    actions={act.name:act for act in clips}
    schedule(master,actions)
    poses={}
    for i,stem in enumerate(ORDER):
        sheet=folder(plates,'%02d  /  '%(i+1)+TITLE[stem]+' art')
        reference(stem,sheet,False,-1.355,.946)
        reference(stem,sheet,True,1.211,1.153)
        sheet.hide_viewport=i!=0
        if args.preview:
            poses[stem]=guide
            continue
        ob,arm,fresh=get_glb(MODELS/'skinned'/(stem+'.glb'))
        rebind(ob,arm,master)
        ob.name=TITLE[stem]+'  /  Fitted'
        coll=folder(closet,'%02d  /  '%(i+1)+TITLE[stem])
        move(ob,coll)
        coll.hide_viewport=coll.hide_render=i!=0
        poses[stem]=ob
        bpy.data.objects.remove(arm,do_unlink=True)
        for act in fresh:
            bpy.data.actions.remove(act)
    studio(lab,[RIVALS[0]],{RIVALS[0]:master},'Fitting',lab=True)
    scene_for_cast('02  /  Rival scavengers',RIVALS,master,poses,actions)
    scene_for_cast('03  /  Courier and Authority',OTHERS,master,poses,actions)
    scene_lods()
    bpy.context.window.scene=lab
    lab.frame_set(1)
    set_view()
    guide_text=bpy.data.texts.new('READ ME')
    guide_text.write("""DEAD CURRENT    /    Animation library
This project opens on the 26-bone human deformation rig at one Blender unit per metre.
Play the timeline or jump to a marker. Idle begins at 1, Walk at 97, Crouch at 157 and Search at 217.
Run starts at 301, Prone at 349, Crawl at 409, TurnL at 481 and TurnR at 505.
Keep one collection in Skins visible. Use the monitor and camera columns to switch both viewport and render.
Open Ink references to toggle the corresponding full-length drawing and portrait.
The drawing is a packed image empty. It remains invisible in a render.
To inspect the skeleton through clothing, enable In Front on the armature.
Actions are arranged in one non-linear animation track. The deformation bones can serve as targets for an animator's control rig.

The scene selector contains the rivals, the player and patrols, and the reference mesh comparison.
Press Home to frame the current scene. Numpad 0 switches to the camera on either character stage.
The LOD scene uses the original native game poses for comparison at three distances.
All scenes use original local assets.
""")
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=master
    master.select_set(True)
    bpy.data.orphans_purge(do_local_ids=True,do_linked_ids=True,do_recursive=True)
    save_library(args.output)
    print('Saved',args.output,args.output.stat().st_size)

def verify():
    require(args.output.is_file(),'Missing character project')
    bpy.ops.wm.open_mainfile(filepath=str(args.output),load_ui=False,use_scripts=False)
    scenes=sorted(bpy.data.scenes,key=lambda s:s.name)
    require(len(scenes)==4,'Scene count')
    lab=scenes[0]
    require(set(bpy.data.actions.keys())=={name for name, _, _ in CLIPS},'Unexpected actions')
    require(len([im for im in bpy.data.images if im.packed_file])==16,'Missing packed art')
    require(len([o for o in scenes[-1].objects if o.type=='MESH'])==24,'LOD count')
    for scene in scenes[:3]:
        bpy.context.window.scene=scene
        armatures=[o for o in scene.objects if o.type=='ARMATURE']
        bound=[o for o in scene.objects if o.type=='MESH' and o.find_armature()]
        require(len(armatures)==(1 if scene==lab else 4),'Armature count')
        require(len(bound)==(9 if scene==lab and not args.preview else 1 if scene==lab else 4),'Skin count')
        for a in armatures:
            require(len(a.data.bones)==26,'Incomplete armature')
            strips=a.animation_data.nla_tracks[0].strips
            require([(s.action.name,round(s.frame_start),s.repeat) for s in strips]==CLIPS,'Missing actions')
        for ob in bound:
            require(ob.find_armature() in armatures,'Wrong armature')
            retopology.check(ob.data)
            require(all(abs(sum(g.weight for g in v.groups)-1) < .0001 for v in ob.data.vertices),
                    'Unweighted vertex on '+ob.name)
        for frame in [1, 50, 97, 104, 122, 157, 187, 217, 258, 300, 305, 349, 379, 418, 471, 493, 517]:
            scene.frame_set(frame)
            deps=bpy.context.evaluated_depsgraph_get()
            for ob in bound:
                if not ob.visible_get():
                    continue
                evaluated=ob.evaluated_get(deps)
                z=[v.co.z for v in evaluated.data.vertices]
                require(abs(min(z))<.079 and (.25 if 349<=frame<481 else 1.)<max(z)<2.75,
                        f'{ob.name} frame {frame} height {min(z):.4f} to {max(z):.4f}')
        print('Verified',scene.name,len(armatures),'armatures,',len(bound),'skins')
    bpy.context.window.scene=lab
    lab.frame_set(1)
    print('All 16 references packed. All 24 native LOD meshes present.')

def render():
    args.render.mkdir(exist_ok=True,parents=True)
    for scene in sorted(bpy.data.scenes,key=lambda s:s.name)[1:3]:
        bpy.context.window.scene=scene
        scene.frame_set(32)
        # Never stamp the local blend path into a published render.
        scene.render.use_stamp_filename=False
        scene.render.filepath=str(args.render.resolve()/('rivals.png' if scene.name.startswith('02') else 'authority.png'))
        bpy.ops.render.render(write_still=True,scene=scene.name)

if not args.verify:
    build()
verify()
if args.render:
    render()
