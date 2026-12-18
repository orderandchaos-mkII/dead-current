"""Create the street shelf and portable mesh library in background Blender.

blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/streets/build.py
Use -- --import-file path.blend to export local edits from a saved copy.
"""
from pathlib import Path
import argparse
import sys
import json
import bpy
from mathutils import Vector

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
sys.path.insert(0,str(HERE))
from form import inks, sections, registry
from transit import transit
from perimeter import perimeter
from works import works
from fleet import fleet
from green import green
from links import links,utilities
from grid import grid
from flood import flood
from alley import alley
from freight import freight
from holdings import holdings
from elevation import elevation
from harbour import harbour
from siding import siding
from parish import parish
from contacts import contacts
from kerb import kerb
from curfew import curfew

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--import-file',type=Path)
parser.add_argument('--shelf',type=Path,default=ROOT/'captures/local/blender/Street Works.blend')
parser.add_argument('--output',type=Path,default=ROOT/'art/streets/library.js')
parser.add_argument('--glb',type=Path)
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
if not bpy.app.background or bpy.data.is_dirty:
    raise ValueError('Run in a fresh background Blender process')


def exposed_faces(model):
    """Remove both internal caps where two solid pieces mate exactly."""
    seen={}
    for poly,c,section in model.polys:
        key=tuple(sorted(poly))
        if key in seen:
            other=seen[key]
            if other is None or section!=other[2]:
                raise ValueError(model.ident+' ambiguous seam')
            winding=other[0]
            j=winding.index(poly[0])
            if not all(winding[(j-i)%len(poly)]==a for i,a in enumerate(poly)):
                raise ValueError(model.ident+' duplicate surface')
            seen[key]=None
        else:
            seen[key]=(poly,c,section)
    return [face for face in seen.values() if face]


def draw():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    for key,col in inks.items():
        mat=bpy.data.materials.new(key)
        mat.diffuse_color=(*((v/255)**2.2 for v in bytes.fromhex(col)),1)
        mat.roughness=.34 if key in ('pane','glass','enamel','fuel') else .79
    transit()
    perimeter()
    fleet()
    works()
    green()
    links()
    utilities()
    grid()
    flood()
    alley()
    freight()
    holdings()
    elevation()
    harbour()
    siding()
    parish()
    contacts()
    kerb()
    curfew()
    group=None
    z=0
    for k,(ident,s) in enumerate(registry.items()):
        info=s.info
        s.polys=exposed_faces(s)
        if info['group']!=group:
            group=info['group']
            col=bpy.data.collections.new(group.title())
            scene.collection.children.link(col)
            x=0
            z+=12
        mesh=bpy.data.meshes.new(ident)
        mesh.from_pydata([(x,-v,h) for x,h,v in s.points],[],[p for p,c,i in s.polys])
        if mesh.validate(verbose=True):
            raise ValueError(ident+' needs mesh repairs')
        pigments=list(dict.fromkeys(c for _,c,_ in s.polys))
        for key in pigments:
            mesh.materials.append(bpy.data.materials[key])
        component=mesh.attributes.new(name='dc_section',type='INT',domain='FACE')
        for poly,(_,c,i) in zip(mesh.polygons,s.polys):
            poly.material_index=pigments.index(c)
            component.data[poly.index].value=i
        mesh.update()
        obj=bpy.data.objects.new(ident,mesh)
        col.objects.link(obj)
        obj['dc_street']=json.dumps(info,ensure_ascii=False)
        obj['dc_order']=k
        w=obj.dimensions.x
        obj.location=(x+w*.5,z,0)
        for port in info.get('ports',[]):
            marker=bpy.data.objects.new(ident+'.'+port['name'],None)
            marker.parent=obj
            marker.empty_display_type='SINGLE_ARROW'
            marker.empty_display_size=.31
            marker.show_in_front=True
            marker.hide_render=True
            def xyz(p):return Vector((p[0],-p[2],p[1]))
            marker.location=xyz(port['position'])
            marker.rotation_euler=xyz(port['direction']).to_track_quat('Z','Y').to_euler()
            col.objects.link(marker)
        x+=w+2.35
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                view=a.spaces.active
                view.clip_end=500
                view.shading.color_type='MATERIAL'
                view.overlay.show_floor=False
                view.region_3d.view_location=(13,z/2+5,1)
                view.region_3d.view_distance=81
    bpy.context.preferences.filepaths.save_version=0
    path=args.shelf.resolve()
    path.parent.mkdir(exist_ok=True,parents=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)


def pack(obj, graph):
    ident=obj.name
    if tuple(obj.scale)!=(1.,1.,1.) or any(abs(v)>1e-6 for v in obj.rotation_euler):
        raise ValueError(ident+': apply scale and rotation')
    model=json.loads(obj['dc_street'])
    owner=obj.evaluated_get(graph)
    mesh=owner.to_mesh(preserve_all_data_layers=True,depsgraph=graph)
    try:
        mesh.calc_loop_triangles()
        component=mesh.attributes.get('dc_section')
        if not component:raise ValueError(ident+' lost the dc_section face attribute')
        # Int millimetres. One rounding step at the end when the scene is
        # packed onto the native 1/64 metre lattice.
        pts=[(round(v.co.x*1000),round(v.co.z*1000),round(-v.co.y*1000)) for v in mesh.vertices]
        if not pts or any(abs(x)>24000 for p in pts for x in p):raise ValueError(ident+' outside build volume')
        groups={}
        for tri in mesh.loop_triangles:
            a,b,c=tri.vertices
            p,q,r=(Vector(pts[j]) for j in (a,b,c))
            if (q-p).cross(r-p).length<1:raise ValueError((ident,'collapsed face',tuple(p),tuple(q),tuple(r)))
            key=mesh.materials[tri.material_index].name
            section=sections[component.data[tri.polygon_index].value]
            groups.setdefault(section,[]).extend([a,b,c,list(inks).index(key)])
        count=sum(len(v)//4 for v in groups.values())
        if not 0<count<=2100:raise ValueError((ident,'triangle count',count))
        model.update(verts=[t for p in pts for t in p],parts=groups)
        bounds=[(min(pts,key=lambda p:p[j])[j],max(pts,key=lambda p:p[j])[j]) for j in range(3)]
        # Hung leaves clear the ground while the supporting posts do not.
        gap=.15 if model.get('post') else .04
        # The origin of a floating hull is its waterline. Pier piles
        # extend below the surface to hold the deck over the tidal pool.
        bed={'trawler':-.66,'pile':-.45,'landing':-1.3}.get(ident,-.22)
        if not bed<=bounds[1][0]/1000<=gap:raise ValueError((ident,'check ground level',bounds))
        print(f'{ident:<21} {count:>4} triangles   '+' x '.join(f'{(b-a)/1000:.2f}' for a,b in bounds),flush=True)
        return model
    finally:
        owner.to_mesh_clear()


if args.import_file:
    bpy.ops.wm.open_mainfile(filepath=str(args.import_file.resolve()),use_scripts=False)
else:
    draw()
graph=bpy.context.evaluated_depsgraph_get()
library={}
for obj in sorted([o for o in bpy.context.scene.objects if 'dc_street' in o],key=lambda x:x['dc_order']):
    library[obj.name]=pack(obj,graph)
    if args.glb:
        args.glb.mkdir(exist_ok=True,parents=True)
        bpy.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        at=obj.location.copy()
        obj.location=(0,0,0)
        bpy.ops.export_scene.gltf(filepath=str((args.glb/(obj.name+'.glb')).resolve()),use_selection=True,
                                  export_format='GLB',export_animations=False,export_extras=True)
        obj.location=at
if not library:raise ValueError('No tagged meshes')
code=lambda v:json.dumps(v,ensure_ascii=False,separators=(',',':'))
text='// Blender street shelf. Rebuild with tools/streets/build.py\nconst StreetKit={inks:'+code(inks)+',models:{\n'
text+=',\n'.join(code(k)+':'+code(val) for k,val in library.items())
text+="\n}}\nif(typeof module!=='undefined')module.exports=StreetKit\n"
args.output.parent.mkdir(exist_ok=True,parents=True)
if not args.output.exists() or args.output.read_text()!=text:
    args.output.write_text(text)
