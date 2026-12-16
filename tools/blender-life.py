"""Make an editable Blender source scene for the missing passengers.

blender -b --factory-startup --python-exit-code 1 -P tools/blender-life.py -- --output captures/local/blender/life.blend
node tools/blender-props.cjs --out art/life captures/local/blender/life.blend
node tools/blender-props.cjs --check --out art/life

The importer extracts the saved mesh selection. The initial scene and the
base mesh files are separate from all user edits in art/overrides/props.
"""
import argparse
from math import cos, sin, pi, tau
from pathlib import Path
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])
out = args.output.resolve()
if out.exists() or out.suffix != '.blend':
    raise ValueError('Choose a fresh .blend output path')
if bpy.data.filepath or bpy.data.is_dirty:
    raise ValueError('Run with --factory-startup in a fresh Blender process')

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 1
# Viewport previews only. The importer and game match by pigment name.
colors = dict(ink='0b0c17', rubber='171e2d', slate='2d425a', blue='426179',
              tide='316065', bone='e8c59d', brass='aa8164', berry='e92f62',
              wine='8d173e', glass='102f32', mint='78f3b4')
materials = {}
for pigment, rgb in colors.items():
    mat = bpy.data.materials.new(pigment)
    mat.diffuse_color = (*((n/255)**2.2 for n in bytes.fromhex(rgb)), 1.0)
    materials[pigment] = mat
sides = (-1, 1)
Z, front, X = Vector((0, 0, 1)), Vector((0, -1, 0)), Vector((1, 0, 0))


def rotate(axis, angle):
    return Matrix.Rotation(angle, 4, axis)


class Model:
    """Blender axes, -Y front. Keep the editable faces and flat shading."""

    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.slots = []

    def color(self, key):
        if key not in self.slots:
            self.slots.append(key)
        return self.slots.index(key)

    def primitive(self, key, op, pos, scale, rot=None, **params):
        matrix = Matrix.Translation(Vector(pos))
        if rot is not None:
            matrix @= rot
        matrix @= Matrix.Diagonal((*scale, 1))
        verts = op(self.bm, matrix=matrix, **params)['verts']
        index = self.color(key)
        for v in verts:
            for f in v.link_faces:
                f.material_index = index

    def box(self, key, pos, size, rot=None):
        self.primitive(key, bmesh.ops.create_cube, pos, size, rot, size=1)

    def soft(self, key, pos, radii, rot=None, detail=1):
        self.primitive(key, bmesh.ops.create_icosphere, pos, radii, rot,
                       subdivisions=detail, radius=1)

    def disc(self, key, pos, radius, length, axis=front, n=8):
        rot = Z.rotation_difference(Vector(axis)).to_matrix().to_4x4()
        self.primitive(key, bmesh.ops.create_cone, pos, (1, 1, 1), rot,
                       cap_ends=True, segments=n, radius1=radius, radius2=radius, depth=length)

    def tube(self, key, a, b, radius, n=5):
        a, b = Vector(a), Vector(b)
        self.disc(key, (a + b) / 2, radius, (a - b).length, b - a, n)

    def shell(self, rings, colors, caps=None, close=False):
        # Shape cross-sections in CCW order towards the advancing end.
        loops = [[self.bm.verts.new(p) for p in loop] for loop in rings]
        if close:
            loops.append(loops[0])
        for a, b, key in zip(loops[:-1], loops[1:], colors, strict=True):
            for i in range(len(a)):
                face = self.bm.faces.new([a[i-1], a[i], b[i], b[i-1]])
                face.material_index = self.color(key)
        if caps:
            self.bm.faces.new(loops[0][::-1]).material_index = self.color(caps[0])
            self.bm.faces.new(loops[-1]).material_index = self.color(caps[1])

    def tyre(self, pos, radius, width, depth, rubber, rim, axis=X, n=12):
        direction = Vector(axis)
        u = direction.orthogonal().normalized()
        v = direction.cross(u)
        def loop(d, r):
            return [Vector(pos) + direction*d + (u*cos(a*tau/n)+v*sin(a*tau/n))*r for a in range(n)]
        d, r = depth*.5, radius-width
        self.shell([loop(-d, radius), loop(d, radius), loop(d, r), loop(-d, r)],
                   [rubber, rim, rubber, rim], close=True)

    def finish(self, location, pose=None):
        if pose is not None:
            bmesh.ops.transform(self.bm, matrix=pose, verts=list(self.bm.verts))
        floor = min(v.co.z for v in self.bm.verts)
        # All floor props have centred pivots, including the tipped chair.
        # Use the back panel as the mounting plane for the wall rack.
        def centre(axis):
            values = [v.co[axis] for v in self.bm.verts]
            if self.name == 'letterboxes' and axis == 1:
                return max(values)
            return (min(values) + max(values)) * .5
        origin = Vector((centre(0), centre(1), floor))
        for v in self.bm.verts:
            v.co -= origin
        if any(not e.is_manifold for e in self.bm.edges):
            raise ValueError('Open edge in ' + self.name)
        bmesh.ops.recalc_face_normals(self.bm, faces=list(self.bm.faces))
        mesh = bpy.data.meshes.new(self.name)
        self.bm.to_mesh(mesh)
        self.bm.free()
        if mesh.validate(verbose=True):
            raise ValueError('Invalid mesh in ' + self.name)
        for key in self.slots:
            mesh.materials.append(materials[key])
        obj = bpy.data.objects.new(self.name, mesh)
        scene.collection.objects.link(obj)
        obj.location = location
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        print(self.name, len(mesh.loop_triangles), 'triangles')


def pram():
    m = Model('lost-pram')
    # Flared bassinet. The contrasting rim folds inward around an empty bed.
    def bath(w, d, z):
        return [(x*w, y*d, z) for x,y in ((-.71,-1),(.71,-1),(1,-.77),(1,.81),
                                          (.79,1),(-.79,1),(-1,.81),(-1,-.77))]
    m.shell([bath(.218,.391,.431), bath(.267,.454,.576), bath(.28,.476,.647),
             bath(.282,.479,.678), bath(.248,.442,.678), bath(.219,.397,.523)],
            ['tide','blue','bone','bone','slate'], ('rubber','wine'))
    # The concertina hood is intentionally half open. Sweep a thick arch
    # towards the front to keep the underside legible from crouch height.
    angles = [0,.38,.77,1.17,1.57,1.81]
    def canopy(a):
        def at(x,r):
            return (x, .017+cos(a)*r, .67+sin(a)*r)
        return [at(x,r) for x,r in ((.277,.05),(.277,.36),(.214,.456),(-.214,.456),
                                     (-.277,.36),(-.277,.05),(-.252,.05),(-.252,.35),
                                     (-.201,.427),(.201,.427),(.252,.35),(.252,.05))]
    m.shell([canopy(a) for a in angles], ['slate','tide','blue','tide','berry'], ('blue','bone'))
    m.box('wine', (0,-.278,.577), (.416,.26,.102), rotate('X',-.14))
    m.box('berry', (0,-.242,.633), (.421,.073,.027), rotate('X',-.14))
    for side in sides:
        x=side*.222
        m.tube('bone',(x,-.307,.151),(x,.368,.488),.017)
        m.tube('blue',(x,.308,.151),(x,-.355,.487),.023)
        m.tube('rubber',(x,.313,.473),(x,.619,1.007),.021)
        m.disc('brass',(side*.288,.018,.677),.052,.037,X)
        for y in (-.303,.303):
            center = (side*.254,y,.148)
            m.tyre(center,.148,.036,.054,'rubber','bone',n=10)
            for a in (0,pi/3,2*pi/3):
                dy,dz=.121*cos(a),.121*sin(a)
                m.tube('slate',(center[0],y-dy,.148-dz),(center[0],y+dy,.148+dz),.012,4)
            m.disc('berry',center,.041,.081,X)
    m.tube('berry',(-.25,.619,1.007),(.25,.619,1.007),.027,7)
    m.box('rubber',(0,0,.428),(.483,.721,.043))
    m.finish((-1.4,1.6,0))


def wheelchair():
    m = Model('wheelchair')
    # Old transit chair with a fabric sling and striped foot plates. Build
    # it upright, then rest the outside of the large wheel on the floor.
    for side in sides:
        x=side*.236
        wheel=(side*.313,.121,.329)
        m.tyre(wheel,.329,.041,.056,'ink','bone')
        for a in range(5):
            dy,dz=.297*cos(pi*a/5),.297*sin(pi*a/5)
            m.tube('blue',(wheel[0],.121-dy,.329-dz),(wheel[0],.121+dy,.329+dz),.012,4)
        m.disc('tide',(side*.278,.121,.329),.066,.129,X)
        m.disc('berry',(side*.336,.121,.329),.033,.021,X)
        m.tube('slate',(x,.15,.238),(x,.286,.963),.022)
        m.tube('rubber',(x,.277,.929),(x,.412,.949),.029,6)
        m.tube('blue',(x,-.224,.227),(x,.162,.269),.026)
        m.tube('bone',(x,-.22,.19),(x,-.184,.668),.019)
        m.tube('blue',(x,.197,.541),(x,-.372,.151),.019)
        m.tube('rubber',(x,-.231,.672),(x,.216,.672),.036,6)
        m.disc('rubber',(x,-.219,.096),.096,.042,X)
        m.disc('bone',(x,-.219,.096),.051,.051,X)
        m.box('slate',(side*.146,-.401,.147),(.214,.17,.029),rotate('X',-.19))
        m.box('berry',(side*.146,-.474,.163),(.215,.029,.031),rotate('X',-.19))
    m.box('tide',(0,.245,.738),(.488,.064,.354),rotate('X',-.166))
    m.box('bone',(0,.24,.878),(.469,.028,.058),rotate('X',-.166))
    m.box('rubber',(0,0,.474),(.498,.417,.067))
    m.box('blue',(0,0,.518),(.439,.399,.044))
    m.box('wine',(.108,-.039,.553),(.086,.343,.023),rotate('Z',-.323))
    for side in sides:
        m.tube('brass',(side*.226,.083,.451),(-side*.226,.088,.217),.018)
    m.finish((.15,1.6,0),rotate('Y',-pi/2))


def rabbit():
    m = Model('stitched-rabbit')
    m.soft('brass',(0,.02,.112),(.095,.087,.122))
    m.soft('bone',(0,-.067,.106),(.061,.016,.071))
    for side in sides:
        m.soft('brass',(side*.082,-.078,.045),(.061,.096,.053),rotate('Z',side*.21))
        m.soft('bone',(side*.082,-.156,.044),(.041,.02,.033))
        m.soft('brass',(side*.102,-.036,.119),(.038,.05,.082),rotate('Y',-side*.31))
    m.disc('berry',(0,0,.184),.096,.042,Z)
    m.soft('wine',(-.064,-.085,.145),(.024,.019,.072),rotate('Y',.39))
    m.soft('bone',(0,-.009,.251),(.117,.095,.093),rotate('Y',-.11),2)
    for side,angle,h in [(-1,-.255,.395),(1,.793,.357)]:
        x=side*.071
        m.soft('bone',(x,.003,h),(.039,.032,.108),rotate('Y',angle))
        m.soft('berry',(x,-.024,h),(.019,.014,.068),rotate('Y',angle))
    m.disc('ink',(-.046,-.099,.262),.021,.021,front)
    m.disc('mint',(-.048,-.11,.267),.007,.009,front,6)
    for a in (-1,1):
        m.tube('ink',(.026,-.101,.26+a*.021),(.064,-.101,.26-a*.021),.007,4)
    m.soft('brass',(0,-.098,.223),(.05,.034,.031))
    m.soft('ink',(0,-.129,.233),(.019,.012,.012))
    m.finish((1.11,1.5,0))


def tug():
    m = Model('toy-tug')
    def hull(k, z):
        return [(x*k,y*k,z) for x,y in ((0,-.215),(.106,-.118),(.106,.143),
                                          (.069,.185),(-.069,.185),(-.106,.143),(-.106,-.118))]
    m.shell([hull(.77,.02),hull(.97,.083),hull(1,.11),hull(1,.129)],
            ['wine','berry','bone'],('ink','brass'))
    m.box('bone',(0,.009,.17),(.159,.165,.093))
    m.box('glass',(0,.011,.194),(.165,.177,.038))
    m.box('tide',(0,.009,.226),(.191,.196,.028))
    m.box('bone',(0,-.08,.19),(.018,.015,.057))
    m.disc('wine',(0,.018,.283),.036,.093,Z)
    m.disc('ink',(0,.018,.33),.044,.026,Z)
    for s in sides:
        m.tyre((s*.11,.037,.104),.037,.017,.018,'ink','rubber',n=8)
        for y in (-.089,.094):
            m.disc('slate',(s*.069,y,.042),.042,.032,X)
    m.finish((1.6,1.5,0))


def boombox():
    m = Model('boombox')
    m.box('slate',(0,.004,.144),(.5,.152,.249))
    m.box('bone',(0,-.072,.144),(.481,.022,.228))
    m.box('rubber',(0,-.084,.21),(.445,.016,.056))
    m.box('berry',(-.029,-.098,.21),(.031,.012,.043))
    for x in (-.194,-.145,-.096,.092,.141,.19):
        m.box('mint',(x,-.097,.208),(.016,.014,.016))
    m.box('ink',(0,-.091,.102),(.123,.029,.094))
    m.box('wine',(0,-.11,.111),(.102,.014,.042))
    for side in sides:
        x=side*.154
        m.disc('rubber',(x,-.092,.103),.079,.041,front,12)
        m.disc('ink',(x,-.114,.103),.056,.018,front,10)
        m.disc('blue',(x,-.124,.103),.026,.017)
        m.box('rubber',(x,.006,.312),(.028,.034,.137))
        m.box('rubber',(x,.007,.017),(.145,.13,.034))
        m.disc('bone',(side*.029,-.118,.111),.013,.014,front,6)
    m.box('ink',(0,.006,.381),(.338,.042,.03))
    for i in range(5):
        m.box('berry' if not i else 'brass',((i-2)*.041,-.034,.278),(.033,.049,.022))
    m.finish((-1.35,.37,0))


def letterboxes():
    m = Model('letterboxes')
    m.box('rubber',(0,.016,.44),(1.384,.253,.88))
    for col in (-1,0,1):
        x=col*.445
        for row in (0,1,2):
            z=.178+row*.263
            open_box=(row==1 and col==0)
            if open_box:
                m.box('ink',(x,-.115,z),(.414,.022,.243))
                m.box('blue',(x,-.239,z-.088),(.404,.037,.247),rotate('X',-1.366))
                for i in range(3):
                    m.box('bone' if i!=1 else 'brass',(x+i*.041-.051,-.22,z-.047+i*.033),
                          (.246,.198,.029),rotate('Z',i*.18-.14))
            else:
                m.box('tide' if (row+col)%3 else 'slate',(x,-.122,z),(.417,.032,.242))
                m.box('ink',(x,-.146,z+.045),(.329,.014,.041))
                m.box('bone',(x-.091,-.146,z-.047),(.136,.014,.058))
    m.box('berry',(0,-.134,.871),(1.396,.078,.041))
    m.box('bone',(.446,-.183,.729),(.231,.147,.022),rotate('X',.373))
    m.finish((-.179,.34,0))


def letters():
    m = Model('returned-mail')
    m.box('brass',(0,0,.029),(.289,.194,.058),rotate('Z',.113))
    m.box('bone',(0,0,.065),(.281,.172,.026))
    m.box('berry',(.091,.041,.083),(.057,.048,.012))
    for i in (0,1):
        m.box('ink',(-.01,-.013-i*.03,.083),(.095-.023*i,.012,.011))
    m.box('wine',(-.088,0,.044),(.032,.219,.088))
    m.box('berry',(-.088,0,.089),(.034,.213,.012))
    m.finish((1.14,.408,0))


pram()
wheelchair()
rabbit()
tug()
boombox()
letterboxes()
letters()

# Preserve the source axes and floor pivots. The shelf reader ignores location.
bpy.context.view_layer.update()
for area in bpy.context.screen.areas:
    if area.type == 'VIEW_3D':
        view = area.spaces.active
        view.shading.color_type = 'MATERIAL'
        view.overlay.show_overlays = False
        view.region_3d.view_distance = 3.85
        view.region_3d.view_location = (0,1,.491)
        view.region_3d.view_rotation = Vector((-.28,1,-.38)).to_track_quat('-Z','Y')
out.parent.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out), compress=True)
