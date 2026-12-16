"""Editable municipal switch cabinet and double-sided gate badge.

blender -b --factory-startup --python-exit-code 1 -P tools/blender-circuit.py -- --output captures/local/blender/circuit.blend
node tools/blender-props.cjs --out art/circuit captures/local/blender/circuit.blend
node tools/blender-props.cjs --check --out art/circuit
"""
import argparse
from math import cos, sin, tau
from pathlib import Path
import sys

import bpy
import bmesh
from mathutils import Vector

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
out = args.output.resolve()
if bpy.data.filepath or bpy.data.is_dirty or out.exists() or out.suffix != '.blend':
    raise ValueError('Use a fresh Blender session and a new .blend output path')
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
colors = dict(ink='0b0c17', rubber='171e2d', slate='2d425a', blue='426179',
              tide='316065', bone='e8c59d', brass='aa8164', berry='e92f62',
              wine='8d173e', amber='f6a12b', mint='78f3b4')
for key, rgb in colors.items():
    bpy.data.materials.new(key).diffuse_color = (*((v/255)**2.2 for v in bytes.fromhex(rgb)), 1)


class Panel:
    """Cut each enamel profile on the front plane, then give it thickness."""
    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.keys = []

    def face(self, ring, key):
        if key not in self.keys:
            self.keys.append(key)
        self.bm.faces.new(ring).material_index = self.keys.index(key)

    def press(self, key, points, back, front, rim=None):
        def profile(depth):
            return [self.bm.verts.new((x,-depth,y)) for x,y in points]
        a,b = profile(back),profile(front)
        self.face(a[::-1], rim or key)
        for i in range(len(a)):
            self.face([a[i-1],a[i],b[i],b[i-1]], rim or key)
        self.face(b,key)

    def block(self, key, x, y, w, h, a, b, cut=0, rim=None):
        l,r = x-w/2, x+w/2
        u,v = y-h/2, y+h/2
        pts = ([(l+cut,u),(r-cut,u),(r,u+cut),(r,v-cut),(r-cut,v),(l+cut,v),(l,v-cut),(l,u+cut)]
               if cut else [(l,u),(r,u),(r,v),(l,v)])
        self.press(key,pts,a,b,rim)

    def stud(self,key,x,y,r,front):
        pts = [(x+r*cos(i*tau/6),y+r*sin(i*tau/6)) for i in range(6)]
        self.press(key,pts,front-.023,front,'rubber')

    def badge(self,x,y,z):
        self.block('bone',x,y,.412,.48,z,z+.03,.052,'brass')
        self.block('ink',x,y,.362,.431,z+.029,z+.049,.041,'rubber')
        # The split runs diagonally through the lightning silhouette. The
        # same enamel chips sit in opposing corners on the gate and panel.
        for sign in (-1,1):
            stroke = [(.088,.196),(-.016,.196),(-.129,-.017),(.022,.036)]
            pts = [(x+u*sign, y+v*sign) for u,v in stroke]
            self.press('amber',pts,z+.046,z+.062,'brass')
            self.block('mint',x-.134*sign,y+.149*sign,.044,.044,z+.047,z+.062)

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


# Low footing and a pair of oxidised folds below the service door.
box=Panel('service-panel')
box.block('rubber',0,.068,.9,.136,-.31,.31)
box.block('brass',0,.146,.825,.056,-.28,.28)
box.block('slate',0,.379,.683,.453,-.218,.153,.037,'rubber')
box.block('rubber',0,.379,.522,.281,.152,.169,.022)
for n in range(3):
    box.block('blue',0,.293+.081*n,.462,.038,.168,.199,0,'slate')
box.block('tide',0,1.111,.806,1.186,-.244,.168,.047,'slate')
box.block('ink',0,1.11,.741,1.106,.162,.184,.032)
box.block('tide',0,1.11,.71,1.074,.183,.202,.024)
box.block('blue',0,.615,.647,.045,.201,.211)
box.badge(-.093,.934,.201)

# Cast switch rocker in a deep surround, two thick hinges opposite.
box.block('rubber',.229,.946,.159,.471,.202,.233,.028)
box.block('ink',.229,.974,.101,.292,.232,.245,.021)
box.block('brass',.229,.973,.05,.233,.239,.277)
box.block('wine',.229,.887,.161,.116,.246,.293,.023)
box.block('berry',.229,.901,.137,.061,.29,.309,.016)
for y in (.733,1.153):
    box.block('brass',-.367,y,.089,.132,.162,.232,.014)
    box.block('slate',-.373,y,.101,.067,.216,.249)

# Black status lens. The native state indicator is a separate, live surface.
box.block('rubber',0,1.42,.656,.299,.197,.231,.045)
box.block('bone',0,1.42,.609,.235,.23,.25,.029,'brass')
box.block('ink',0,1.42,.48,.14,.247,.268)
for x in (-.27,.27):
    box.stud('slate',x,1.42,.018,.268)
for sign in (-1,1):
    for i in range(3):
        box.block('ink',sign*.405,1.022+.112*i,.019,.072,-.184,.081)
        box.block('blue',sign*.419,1.05+.112*i,.027,.024,-.192,.088)
    box.block('bone',sign*.406,.723,.019,.062,-.226,.115)
    box.block('brass',sign*.294,.363,.053,.123,-.26,-.211)
box.block('rubber',0,1.706,.849,.117,-.27,.257,.028)
box.block('bone',0,1.765,.898,.11,-.299,.303,.026,'brass')
box.block('amber',0,1.761,.477,.043,.301,.31)
box.block('ink',0,1.099,.496,.742,-.251,-.24)
box.block('slate',0,1.099,.458,.705,-.264,-.249)
box.finish((-.364,0,0))

seal=Panel('circuit-badge')
seal.badge(0,.24,0)
seal.finish((.52,0,0))

bpy.context.view_layer.update()
for area in bpy.context.screen.areas:
    if area.type == 'VIEW_3D':
        view=area.spaces.active
        view.shading.color_type='MATERIAL'
        view.overlay.show_overlays=False
        view.region_3d.view_distance=2.86
        view.region_3d.view_location=(-.09,0,.902)
        view.region_3d.view_rotation=Vector((-.315,1,-.22)).to_track_quat('-Z','Y')
out.parent.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out),compress=True)
