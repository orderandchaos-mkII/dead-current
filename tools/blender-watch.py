"""Flood Authority colours, duty log, receiver and the unsigned breakfast.

blender -b --factory-startup --python-exit-code 1 -P tools/blender-watch.py -- --output captures/local/blender/watch.blend
node tools/blender-props.cjs --out art/watch captures/local/blender/watch.blend
node tools/blender-props.cjs --check --out art/watch
"""
import argparse
from math import sin
from pathlib import Path
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', required=True, type=Path)
args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
out = args.output.resolve()
if bpy.data.filepath or bpy.data.is_dirty or out.exists() or out.suffix != '.blend':
    raise ValueError('Run from a fresh Blender session with a new .blend output path')
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
for name, rgb in dict(ink='0b0c17', rubber='171e2d', slate='2d425a', blue='426179',
                      tide='316065', bone='e8c59d', brass='aa8164', berry='e92f62',
                      wine='8d173e', amber='f6a12b', mint='78f3b4').items():
    bpy.data.materials.new(name).diffuse_color = (*((v/255)**2.2 for v in bytes.fromhex(rgb)), 1)


def local(x, up, out):
    return Vector((x, -out, up))


class Model:
    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.slots = []

    def paint(self, face, key):
        if key not in self.slots:
            self.slots.append(key)
        face.material_index = self.slots.index(key)

    def part(self, key, op, matrix, **params):
        for v in op(self.bm, matrix=matrix, **params)['verts']:
            for face in v.link_faces:
                self.paint(face, key)

    def box(self, key, x, up, out, w, h, d, tilt=0):
        mat = Matrix.Translation(local(x,up,out)) @ Matrix.Rotation(tilt,4,'Y')
        self.part(key,bmesh.ops.create_cube,mat @ Matrix.Diagonal((w,d,h,1)),size=1)

    def peg(self,key,a,b,r,n=6):
        a,b = local(*a),local(*b)
        rot = Vector((0,0,1)).rotation_difference(b-a).to_matrix().to_4x4()
        self.part(key,bmesh.ops.create_cone,Matrix.Translation((a+b)*.5) @ rot,
                  segments=n,radius1=r,radius2=r,depth=(b-a).length,cap_ends=True)

    def finish(self,x,y=0):
        if any(not e.is_manifold for e in self.bm.edges):
            raise ValueError('Open shell in '+self.name)
        bmesh.ops.recalc_face_normals(self.bm,faces=list(self.bm.faces))
        data=bpy.data.meshes.new(self.name)
        self.bm.to_mesh(data)
        self.bm.free()
        if data.validate(verbose=True):
            raise ValueError('Invalid mesh in '+self.name)
        for key in self.slots:
            data.materials.append(bpy.data.materials[key])
        obj=bpy.data.objects.new(self.name,data)
        scene.collection.objects.link(obj)
        obj.location=(x,y,0)
        print(self.name,len(data.loop_triangles),'triangles')
        obj.select_set(True)
        bpy.context.view_layer.objects.active=obj


def colours():
    m=Model('authority-flag')
    # One folded textile. The dam, central spillway and two reflected
    # waterlines use the fabric's faces so the emblem never floats free.
    xs=[-.47,-.403,-.279,-.182,-.053,.053,.182,.279,.403,.47]
    hem=[0,.115,.083,.196,.252,.219,.096,.162,.042,.013]
    folds=[-.066,-.034,.032,-.016,-.064,-.032,.033,.018,-.038,.012]
    def column(i,side):
        x=xs[i]
        crest=.224*max(0,1-abs(x)/.34)
        wave=sin(18*x)*.048
        heights=[hem[i],.335+wave,.412+wave,.488+wave,.568+wave,
                 .686,.91+crest,1.029+crest,1.262,1.371,1.435]
        def vertex(h):
            fall=1-h/1.49
            depth=.133+fall*(folds[i]+fall*.06)+side*.012
            return m.bm.verts.new(local(x+fall**2*.072,h,depth))
        return [vertex(h) for h in heights]
    def dye(i,j):
        col=abs(i-4)
        if j==9: return 'rubber'
        if j==8: return 'berry'
        if col==4: return 'wine' if j>0 else 'berry'
        if j==0: return 'wine' if col==3 else 'rubber'
        if j==1: return 'bone'
        if j==3: return 'berry'
        if (j==6 and col<3) or (j==5 and col==2): return 'bone'
        if j==5 and col==0: return 'berry'
        return 'ink' if col<3 else 'slate'
    front, back = [[column(i,side) for i in range(len(xs))] for side in (1,-1)]
    for grid in (front,back):
        for i,(a,b) in enumerate(zip(grid,grid[1:])):
            for j in range(len(a)-1):
                m.paint(m.bm.faces.new([a[j],b[j],b[j+1],a[j+1]]),dye(i,j))
    def perimeter(grid):
        return [a[0] for a in grid]+grid[-1][1:]+[a[-1] for a in grid[-2::-1]]+grid[0][-2:0:-1]
    a,b=perimeter(front),perimeter(back)
    for i in range(len(a)):
        m.paint(m.bm.faces.new([a[i-1],b[i-1],b[i],a[i]]),'rubber')
    # Rear mounting pads meet the wall at local depth zero.
    m.peg('brass',(-.568,1.494,.134),(.568,1.494,.134),.032,8)
    for side in (-1,1):
        m.box('slate',side*.514,1.49,.081,.091,.124,.162)
        m.box('brass',side*.514,1.503,.159,.076,.088,.044)
        m.box('wine',side*.309,1.471,.135,.113,.134,.079)
    m.finish(-.62)


def radio():
    m=Model('sentry-radio')
    # Portable shortwave receiver in a rubber carrying frame.
    m.box('rubber',0,.142,0,.496,.266,.309)
    m.box('tide',0,.151,.119,.464,.218,.099)
    m.box('ink',0,.156,.171,.431,.181,.027)
    for side in (-1,1):
        m.box('slate',side*.224,.146,.001,.059,.292,.324)
        m.box('blue',side*.228,.21,.165,.047,.093,.027)
        m.box('ink',side*.103,.309,-.028,.029,.097,.05)
    m.box('rubber',0,.356,-.028,.259,.043,.057)
    m.box('brass',0,.362,-.029,.148,.043,.061)
    # Cream speaker cloth, stepped tuning scale, nickel and red dials.
    m.box('bone',-.112,.16,.184,.141,.146,.016)
    for i in range(4):
        m.box('slate',-.112,.109+i*.034,.194,.128,.017,.012)
    m.box('brass',.077,.196,.187,.198,.069,.019)
    m.box('mint',.077,.197,.196,.177,.041,.011)
    m.box('ink',.054,.199,.203,.014,.051,.009)
    for x,col,r in ((.026,'berry',.03),(.128,'blue',.042)):
        m.peg('rubber',(x,.111,.183),(x,.111,.213),r+.008,8)
        m.peg(col,(x,.111,.207),(x,.111,.23),r,8)
        m.box('bone',x,.119,.232,.011,.026,.009,.354)
    m.peg('brass',(-.178,.265,-.108),(-.178,.319,-.108),.027)
    m.peg('rubber',(-.178,.312,-.108),(-.234,.763,-.108),.01,5)
    m.peg('berry',(-.233,.75,-.108),(-.236,.777,-.108),.014,5)
    m.finish(.293)


def log():
    m=Model('watch-log')
    # Brass spring clip, water-stained stub sheets and tally strokes,
    # with an unmarked final row. A wax pencil sits in the right loop.
    m.box('wine',0,.223,.012,.341,.446,.024)
    m.box('rubber',0,.228,.026,.311,.391,.023)
    m.box('brass',0,.226,.038,.278,.343,.013,-.073)
    m.box('bone',0,.219,.046,.262,.34,.012,.031)
    m.box('slate',0,.402,.053,.131,.061,.024)
    m.box('brass',0,.418,.068,.077,.024,.016)
    m.box('wine',-.012,.326,.054,.19,.025,.012)
    for j,w in enumerate((.107,.144,.093,.15)):
        h=.272-j*.052
        m.box('slate',-.112+.5*w,h,.054,w,.014,.012)
        if j<3: m.box('wine',.078,h,.055,.051,.017,.014,-.53)
    m.box('rubber',.158,.177,.042,.052,.083,.044)
    m.peg('amber',(.163,.057,.064),(.163,.332,.064),.013)
    m.finish(.886)


def tin():
    m=Model('ration-tin')
    # Chalk-white rim around a half-eaten ration. A little key remains
    # caught in the rolled lid. Broad stripes read from chest height.
    m.box('rubber',0,.044,0,.179,.088,.137)
    m.box('wine',0,.049,0,.186,.051,.142)
    m.box('bone',0,.049,.071,.097,.042,.009)
    m.box('berry',.018,.049,.076,.032,.04,.009,.388)
    m.box('brass',0,.09,0,.195,.021,.147)
    m.box('ink',0,.1,0,.171,.009,.121)
    m.box('brass',-.031,.106,0,.094,.009,.094)
    m.box('bone',.056,.137,0,.093,.014,.121,-.941)
    m.peg('blue',(.082,.169,-.068),(.082,.169,.068),.017,8)
    m.peg('brass',(.082,.169,.05),(.082,.169,.097),.009)
    m.box('rubber',.082,.171,.096,.053,.027,.013,.296)
    m.finish(.733,-.264)


colours()
radio()
log()
tin()
bpy.context.view_layer.update()
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        view=area.spaces.active
        view.shading.color_type='MATERIAL'
        view.overlay.show_overlays=False
        view.region_3d.view_distance=2.64
        view.region_3d.view_location=(-.06,0,.667)
        view.region_3d.view_rotation=Vector((-.191,1,-.204)).to_track_quat('-Z','Y')
out.parent.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out),compress=True)
