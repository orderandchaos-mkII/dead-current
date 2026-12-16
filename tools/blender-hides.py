"""Author the two municipal covers and the tied rag used by the couriers.

blender -b --factory-startup --python-exit-code 1 -P tools/blender-hides.py -- --output captures/local/blender/hides.blend
node tools/blender-props.cjs --out art/hides captures/local/blender/hides.blend
node tools/blender-props.cjs --check --out art/hides
"""
import argparse
from math import cos, sin, pi, tau
from pathlib import Path
import sys

import bpy
import bmesh
from mathutils import Matrix, Vector

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output',type=Path,required=True)
args = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
out = args.output.resolve()
if bpy.data.filepath or bpy.data.is_dirty or out.exists() or out.suffix != '.blend':
    raise ValueError('Use a fresh Blender session and a new .blend output path')
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
colors = dict(ink='0b0c17', rubber='171e2d', slate='2d425a', blue='426179',
              tide='316065', bone='e8c59d', brass='aa8164', berry='e92f62', wine='8d173e')
for key, rgb in colors.items():
    bpy.data.materials.new(key).diffuse_color = (*((v/255)**2.2 for v in bytes.fromhex(rgb)), 1)


class Piece:
    """Ground pivot in Blender metres. Retain the editable joined shells."""
    def __init__(self,name):
        self.name=name
        self.bm=bmesh.new()
        self.keys=[]

    def solid(self,key,op,**params):
        if key not in self.keys:
            self.keys.append(key)
        verts=op(self.bm,**params)['verts']
        for v in verts:
            for f in v.link_faces:
                f.material_index=self.keys.index(key)

    def box(self,key,at,size,angle=0,fall=0):
        matrix=(Matrix.Translation(at) @ Matrix.Rotation(angle,4,'Z') @
                Matrix.Rotation(fall,4,'Y') @ Matrix.Diagonal((*size,1)))
        self.solid(key,bmesh.ops.create_cube,size=1,matrix=matrix)

    def round(self,key,at,size,h,n=12):
        self.solid(key,bmesh.ops.create_cone,segments=n,radius1=size,radius2=size,
                   depth=h,cap_ends=True,matrix=Matrix.Translation(at))

    def finish(self,at):
        if any(not e.is_manifold for e in self.bm.edges):
            raise ValueError('Open shell in '+self.name)
        bmesh.ops.recalc_face_normals(self.bm,faces=list(self.bm.faces))
        data=bpy.data.meshes.new(self.name)
        self.bm.to_mesh(data)
        self.bm.free()
        if data.validate(verbose=True):
            raise ValueError('Invalid mesh in '+self.name)
        for key in self.keys:
            data.materials.append(bpy.data.materials[key])
        obj=bpy.data.objects.new(self.name,data)
        scene.collection.objects.link(obj)
        obj.location=at
        print(self.name,len(data.loop_triangles),'triangles')
        obj.select_set(True)
        bpy.context.view_layer.objects.active=obj


def chalk(m,x,y,z):
    # One short and one long stroke in old ivory paint. Neither emits light.
    m.box('bone',(x-.033,y,z),(.025,.121,.009),-.36)
    m.box('bone',(x+.031,y+.015,z),(.025,.079,.009),-.39)


lid=Piece('service-cover')
lid.round('rubber',(0,0,.047),.36,.094,12)
lid.round('brass',(0,0,.095),.338,.021,12)
lid.round('ink',(0,0,.108),.312,.019,12)
lid.round('tide',(0,0,.116),.29,.018,12)
for i in range(4):
    a=(i+.5)*pi/2
    lid.round('rubber',(.251*cos(a),.251*sin(a),.128),.024,.019,5)
for s in (-1,1):
    lid.box('ink',(s*.124,0,.128),(.069,.248,.018))
    lid.box('blue',(s*.137,-.007,.138),(.042,.217,.017))
lid.box('slate',(0,.119,.141),(.174,.037,.037))
chalk(lid,0,-.061,.13)
lid.finish((-.97,0,0))

grate=Piece('silt-grate')
grate.box('rubber',(0,0,.045),(.694,.525,.09))
grate.box('slate',(0,0,.093),(.663,.489,.033))
grate.box('ink',(0,.039,.11),(.566,.318,.019))
for i in range(-3,4):
    grate.box('blue' if i in (-2,1) else 'slate',(i*.072,.039,.126),(.032,.331,.024))
for s in (-1,1):
    grate.box('brass',(s*.281,.039,.126),(.046,.341,.023))
    grate.round('ink',(s*.283,-.179,.115),.021,.021,6)
grate.box('tide',(0,-.169,.117),(.249,.118,.021))
chalk(grate,0,-.176,.132)
grate.finish((0,0,0))

rag=Piece('courier-knot')
# A short split switch driven into the verge. Two torn tails catch the rain.
rag.box('brass',(-.07,0,.204),(.048,.044,.408))
rag.box('rubber',(-.058,.019,.386),(.045,.042,.122),0,.22)
rag.box('wine',(-.07,0,.319),(.074,.072,.104),-.22)
rag.box('berry',(-.062,-.004,.301),(.083,.081,.057),.093)
rag.box('berry',(.001,-.019,.276),(.123,.031,.071),.036,.34)
rag.box('wine',(.093,-.007,.227),(.118,.027,.068),.213,.604)
rag.box('berry',(.162,.007,.187),(.068,.024,.061),.19,.328)
rag.box('bone',(.17,-.007,.184),(.016,.012,.063),.19,.328)
rag.box('wine',(-.054,-.029,.216),(.14,.028,.052),-.15,1.369)
rag.box('berry',(-.019,-.031,.129),(.068,.025,.052),.12,1.078)
rag.finish((.77,0,0))

bpy.context.view_layer.update()
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        view=area.spaces.active
        view.shading.color_type='MATERIAL'
        view.overlay.show_overlays=False
        view.region_3d.view_distance=2.5
        view.region_3d.view_location=(-.15,0,.19)
        view.region_3d.view_rotation=Vector((0,1,-1.48)).to_track_quat('-Z','Y')
out.parent.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out),compress=True)
