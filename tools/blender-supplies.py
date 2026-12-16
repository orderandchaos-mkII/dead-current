"""Author and print evasion supplies or energy collectibles in a clean offline Blender session.

blender -b --factory-startup --python-exit-code 1 -P tools/blender-supplies.py -- \
  --output assets/escape-items.bin.gz --proof captures/local/blender/supplies.png

Add --ammo and use --output build/energy-items.bin.gz to print the three
energy collectibles. Run the local C++ atlas packer to assemble both sets.

The game draws the paper behind these straight-alpha cutouts. Each source
plate uses one row of 100 px cells before the atlas is packed.
"""
import argparse
import gzip
from math import cos, sin, pi, tau
from pathlib import Path
import struct
import sys
import zlib

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
import numpy as np

COLORS = {
    'ink': '191224', 'rubber': '383043', 'iron': '807786', 'pewter': 'bfada0',
    'paper': 'ffe9bd', 'bone': 'f4dfbf', 'copper': 'c37248', 'gold': 'ffac20',
    'honey': 'ffcd20', 'spark': 'fff9af', 'salmon': 'ff435b', 'cherry': 'bc254c',
    'pink': 'ff4997', 'grape': '883b94', 'navy': '29395e', 'blue': '4989ca',
    'ice': '92defc', 'foam': 'deffff', 'teal': '118b88', 'glass': '25d69c',
    'mint': '9bffcb', 'lime': 'c2ff47'
}
slots = list(COLORS)
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))


class Model:
    """One mesh per fictional object. No texture baking or external assets."""

    def __init__(self, name):
        self.bm = bmesh.new()
        self.name = name

    def finish(self):
        bm = self.bm
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bm.normal_update()
        data = bpy.data.meshes.new(self.name)
        bm.to_mesh(data)
        bm.free()
        if data.validate(verbose=True):
            raise ValueError('Invalid mesh in '+self.name)
        for slot in slots:
            data.materials.append(bpy.data.materials[slot])
        obj = bpy.data.objects.new(self.name, data)
        bpy.context.scene.collection.objects.link(obj)
        return obj

    def box(self, key, pos, size, edge=0, angle=0):
        transform = Matrix.Translation(pos) @ Matrix.Rotation(angle,4,'Z') @ Matrix.Diagonal((*size,1))
        old = set(self.bm.faces)
        verts = bmesh.ops.create_cube(self.bm, size=1, matrix=transform)['verts']
        faces = {f for v in verts for f in v.link_faces}
        if edge:
            edges = {e for f in faces for e in f.edges}
            # Preserve creation order so two atlas bakes have identical bevels.
            bmesh.ops.bevel(self.bm, geom=[e for e in self.bm.edges if e in edges],
                                     offset=edge, segments=1, affect='EDGES')
        for face in self.bm.faces:
            if face not in old:
                face.material_index = slots.index(key)

    def lathe(self, profile, pos=(0,0,0), axis=Z, n=24):
        # Each (height,radius,pigment) colors the interval below that ring.
        base = Vector(pos)
        direction = Vector(axis).normalized()
        u = direction.orthogonal().normalized()
        v = direction.cross(u)
        radial = [u*cos(i*tau/n) + v*sin(i*tau/n) for i in range(n)]
        previous = []
        for height,radius,key in profile:
            ring = [self.bm.verts.new(base + direction*height + a*radius) for a in radial]
            if previous:
                for i in range(n):
                    face = self.bm.faces.new([previous[i-1],previous[i],ring[i],ring[i-1]])
                    face.material_index = slots.index(key)
            else:
                self.bm.faces.new(ring[::-1]).material_index = slots.index(key)
            previous = ring
        self.bm.faces.new(previous).material_index = slots.index(key)

    def disk(self, key, pos, r, height, axis=Z, n=18):
        self.lathe([(-height/2,r,key),(height/2,r,key)],pos,axis,n)

    def brush(self, key, points, r, guide=Y):
        previous = []
        for j,point in enumerate(points):
            tangent = (Vector(points[min(len(points)-1,j+1)]) -
                       Vector(points[max(j-1,0)])).normalized()
            a = guide.cross(tangent).normalized()*r
            b = tangent.cross(a)
            ring = [self.bm.verts.new(Vector(point) + a*cos(i*pi/4)+b*sin(i*pi/4)) for i in range(8)]
            if previous:
                for i in range(8):
                    self.bm.faces.new([previous[i-1],previous[i],ring[i],ring[i-1]]).material_index=slots.index(key)
            else:
                self.bm.faces.new(ring[::-1]).material_index = slots.index(key)
            previous = ring
        self.bm.faces.new(previous).material_index = slots.index(key)


def antiserum():
    m = Model('Antiserum')
    m.lathe([(0,.23,'rubber'),(.037,.267,'pewter'),(.082,.273,'iron'),(.091,.26,'rubber'),
             (.132,.275,'glass'),(.26,.275,'glass'),(.263,.286,'ink'),(.56,.286,'teal'),
             (.57,.272,'paper'),(.695,.272,'glass'),(.784,.206,'mint'),(.81,.175,'glass'),
             (.84,.175,'rubber'),(.856,.212,'pewter'),(.888,.223,'iron'),
             (.985,.223,'rubber'),(1.012,.204,'pewter'),(1.023,.15,'teal')])
    for i in range(16):
        a=i*tau/16
        m.box('iron',(.214*cos(a),.214*sin(a),.938),(.046,.056,.095),.009,a)
    # A single oversized porcelain cross remains visible at one inventory cell.
    m.box('paper',(0,-.286,.412),(.274,.024,.095))
    m.box('paper',(0,-.286,.412),(.095,.024,.274))
    m.box('salmon',(.127,-.187,.896),(.068,.085,.249),.012,.48)
    m.box('foam',(-.127,-.241,.642),(.043,.025,.095),.007,-.46)
    m.box('foam',(-.127,-.241,.197),(.042,.023,.058),.007,-.46)
    m.disk('rubber',(0,0,1.027),.104,.015)
    m.disk('glass',(0,0,1.039),.073,.012)
    return m.finish(),(-.13,-1,.238),-.143


def fog():
    m = Model('Fog capsule')
    m.lathe([(.05,.244,'ink'),(.084,.326,'iron'),(.16,.354,'pewter'),
             (.188,.348,'rubber'),(.229,.362,'navy'),(.294,.423,'blue'),
             (.58,.446,'blue'),(.727,.389,'ice'),(.771,.352,'blue'),
             (.785,.341,'ink'),(.847,.344,'pewter'),(.891,.305,'iron'),
             (.894,.253,'rubber'),(.882,.22,'navy'),(.913,.197,'glass')])
    # A stylized fog bank made of three staggered sweeps across blue enamel.
    for row in range(3):
        curve = []
        x0 = -.289 if row==1 else -.228
        for i in range(17):
            x=x0*(1-i/8)
            z=.325+row*.121+.031*sin(x*18-.5)
            radius=.443+(z-.35)*.077
            curve.append((x,-(radius*radius-x*x)**.5,z))
        m.brush('foam',curve,.031)
    for i in range(8):
        a=i*tau/8
        m.box('gold' if i%4==3 else 'navy',(.339*cos(a),.339*sin(a),.82),(.047,.082,.085),.008,a)
    for side in (-1,1):
        m.brush('navy',[(side*.288,-.146,.184),(side*.362,-.218,.321),
                         (side*.374,-.217,.539),(side*.323,-.159,.756)],.039)
    m.disk('ice',(0,0,.924),.119,.019)
    m.disk('navy',(0,0,.938),.075,.021)
    return m.finish(),(.314,-1,.443),.266


def echo():
    m = Model('Echo lure')
    m.box('rubber',(0,.036,.431),(.922,.386,.781),.074)
    m.box('copper',(0,-.101,.431),(.941,.227,.749),.057)
    m.box('gold',(0,-.214,.431),(.896,.086,.702),.04)
    m.box('navy',(.299,-.258,.43),(.241,.067,.581),.022)
    for i in range(4):
        m.box('mint' if i!=3 else 'salmon',(.297,-.303,.258+i*.103),
              (.133-.019*i,.037,.062),.008)
    # A single exaggerated speaker eye and a half-raised carrying loop.
    m.lathe([(0,.309,'ink'),(.056,.335,'pewter'),(.094,.329,'iron'),
             (.117,.283,'rubber'),(.144,.237,'ink'),(.096,.179,'grape'),
             (.087,.131,'cherry'),(.123,.105,'pink'),(.15,.071,'salmon')],
            (-.138,-.248,.421),-Y)
    m.brush('rubber',[(-.334,.005,.811),(-.296,.005,.979),(-.244,.005,1.019),
                      (.202,.005,1.019),(.263,.005,.968),(.3,.005,.824)],.044)
    m.box('cherry',(.327,-.082,.847),(.139,.114,.067),.014)
    for i in range(4):
        m.box('iron',(.466,.034,.232+i*.123),(.023,.186,.056),.01)
    return m.finish(),(.531,-1,.393),-.093


def bulb():
    m = Model('Flare bulb')
    m.lathe([(0,.129,'copper'),(.043,.161,'gold'),
             (.089,.161,'ink'),(.106,.214,'iron'),(.178,.223,'pewter'),
             (.227,.209,'rubber'),(.261,.24,'gold'),(.301,.228,'copper'),
             (.35,.211,'ink'),(.407,.208,'copper'),(.533,.291,'gold'),
             (.681,.349,'honey'),(.811,.332,'honey'),(.925,.286,'honey'),
             (1.03,.18,'honey'),(1.066,.081,'spark')],n=16)
    for i in range(10):
        a=i*tau/10
        m.box('rubber',(.224*cos(a),.224*sin(a),.143),(.066,.071,.113),.014,a)
    # An eight-pointed ivory glint on the yellow glass.
    vertices=[]
    for i in range(16):
        a=i*tau/16
        r=.215 if i%4==0 else .147 if i%2==0 else .071
        vertices.append(m.bm.verts.new((r*cos(a),-.355,.761+r*sin(a))))
    m.bm.faces.new(vertices).material_index = slots.index('spark')
    m.brush('foam',[(-.19,-.185,.917),(-.236,-.205,.856),(-.258,-.208,.785)],.021)
    return m.finish(),(-.124,-1,.219),.369


def tangle():
    m = Model('Tangle pad')
    m.box('rubber',(0,0,.133),(1.08,1.01,.255),.101)
    m.box('grape',(0,0,.238),(1.073,1.016,.19),.082)
    m.box('ink',(0,0,.338),(.925,.869,.071),.034)
    m.box('cherry',(0,0,.378),(.847,.786,.033),.016)
    # Curling, sticky spiral printed across the broad face.
    path=[]
    for i in range(70):
        t=i/69
        a=t*tau*1.926+.31
        r=.044+t*.314
        path.append((r*cos(a),r*sin(a),.397))
    m.brush('lime',path,.043,Z)
    for x in (-1,1):
        for y in (-1,1):
            m.box('pewter',(x*.433,y*.392,.266),(.187,.174,.215),.029)
            m.disk('ink',(x*.433,y*.392,.376),.042,.021,Z,8)
    for x in (-.207,0,.207):
        m.box('mint',(x,-.509,.186),(.124,.027,.065),.01)
    return m.finish(),(.427,-.77,1.026),-.138


# Energy collectibles. A cut stone, a loop of luminous tape and a lightning
# seal keep their identity at the size of a single inventory cell.
def shard():
    m=Model('Lumen shard')
    # Asymmetric crystal facets with one very light fractured edge.
    base=[(-.295,-.13,.364),(-.083,-.263,.363),(.166,-.196,.365),
          (.294,.052,.37),(.117,.223,.365),(-.181,.194,.364)]
    shoulders=[(-.26,-.114,.845),(-.055,-.214,.971),(.145,-.155,.943),
               (.231,.063,.793),(.078,.211,.784),(-.147,.165,.905)]
    bottom=[m.bm.verts.new(p) for p in base]
    top=[m.bm.verts.new(p) for p in shoulders]
    apex=m.bm.verts.new((.094,.049,1.223))
    for j in range(6):
        wall=('teal','glass','ice','teal','blue','mint')[j]
        cap=('glass','mint','foam','glass','ice','mint')[j]
        m.bm.faces.new([bottom[j-1],bottom[j],top[j],top[j-1]]).material_index=slots.index(wall)
        m.bm.faces.new([top[j-1],top[j],apex]).material_index=slots.index(cap)
    m.bm.faces.new(bottom).material_index=slots.index('ink')
    m.brush('foam',[(-.112,-.246,.525),(-.090,-.224,.687),(-.062,-.22,.721),
                     (-.104,-.208,.857)],.019)
    m.lathe([(0,.232,'ink'),(.064,.307,'iron'),(.125,.312,'rubber'),
             (.14,.326,'copper'),(.187,.33,'gold'),(.212,.35,'ink'),
             (.301,.352,'navy'),(.352,.387,'pewter'),(.406,.387,'copper'),
             (.438,.356,'gold'),(.445,.306,'ink')],n=8)
    for i in (-1,1):
        m.box('navy',(i*.299,-.15,.423),(.085,.115,.386),.024,i*.71)
        m.box('gold',(i*.299,-.152,.559),(.104,.131,.091),.021,i*.71)
    m.box('ink',(0,-.328,.273),(.317,.086,.13),.028)
    m.box('mint',(0,-.377,.272),(.216,.022,.041),.005)
    return m.finish(),(.252,-1,.297),.44


def ribbon():
    m=Model('Vesper ribbon')
    # The reel carries a broad enamel stripe that continues into a loose
    # strip. Three wedge-shaped windows reveal the dark hub below.
    centre=(-.139,.036,.564)
    m.lathe([(-.207,.449,'ink'),(-.186,.483,'copper'),(-.133,.486,'gold'),
             (-.103,.418,'rubber'),(.107,.421,'pink'),(.122,.468,'ink'),
             (.165,.464,'pewter')],centre,Y,32)
    face=lambda y:(centre[0],y,centre[2])
    m.disk('rubber',face(-.178),.415,.053,Y,32)
    m.disk('cherry',face(-.210),.387,.039,Y,32)
    m.disk('pink',face(-.236),.344,.018,Y,32)
    m.disk('grape',face(-.247),.280,.019,Y,32)
    m.disk('pink',face(-.261),.245,.021,Y,32)
    m.disk('navy',face(-.279),.192,.029,Y,24)
    m.disk('pewter',face(-.299),.137,.034,Y,12)
    m.disk('ink',face(-.322),.064,.031,Y,12)
    for i in range(3):
        a=i*tau/3+.16
        m.disk('rubber',(centre[0]+.301*cos(a),-.253,centre[2]+.301*sin(a)),.067,.033,Y,12)
    # Curved tape with a cream edge and dark square leader.
    path=[(.162,.88),(.305,.797),(.39,.617),(.39,.398),(.326,.273),
          (.184,.143),(.235,.039),(.408,.005),(.568,.077),(.617,.169)]
    last=None
    for j,(x,z) in enumerate(path):
        y=-.021-.02*j
        band=[m.bm.verts.new((x,y+dy,z)) for dy in (-.157,-.114,.07,.132)]
        if last:
            for i,key in enumerate(('salmon','pink','paper')):
                f=m.bm.faces.new((last[i],last[i+1],band[i+1],band[i]))
                f.material_index=slots.index(key)
        last=band
    m.box('ink',(.621,-.218,.194),(.091,.332,.112),.021)
    m.box('gold',(.624,-.218,.234),(.112,.342,.059),.011)
    return m.finish(),(.33,-1,.45),-.23


def spark():
    m=Model('Kite spark')
    # A tiny enamel token set into a stepped square of white ceramic.
    m.box('ink',(0,.009,.517),(.936,.321,.929),.107)
    m.box('pewter',(0,-.042,.516),(.910,.306,.909),.098)
    m.box('navy',(0,-.163,.516),(.835,.146,.831),.069)
    m.disk('copper',(0,-.243,.518),.379,.064,Y,8)
    m.disk('honey',(0,-.279,.518),.346,.049,Y,8)
    m.disk('rubber',(0,-.313,.518),.304,.044,Y,8)
    for x in (-.318,.318):
        for h in (.198,.836):
            m.disk('paper',(x,-.24,h),.055,.036,Y,8)
    for x in (-.23,0,.23):
        m.box('copper',(x,.002,1.005),(.142,.184,.111),.019)
        m.box('gold',(x,-.034,1.037),(.146,.155,.049),.013)
    # The jagged flash is intentionally oversized for the smallest view.
    flash=[(.014,.804),(-.188,.469),(-.043,.469),(-.117,.229),
           (.188,.586),(.039,.586),(.14,.804)]
    for j,key in enumerate(('honey','spark')):
        scale=1.04 if j==0 else .82
        pts=[m.bm.verts.new((x*scale,-.356-.017*j,.517+(z-.517)*scale)) for x,z in flash]
        m.bm.faces.new(pts).material_index=slots.index(key)
    return m.finish(),(-.284,-1,.339),-.25


def plate(model, size, seed):
    """Orthographic ink pass from Blender triangle, depth and normal buffers."""
    obj, camera, roll = model
    eye = Vector(camera).normalized()
    up = Z - eye*eye.z
    up.normalize()
    right = up.cross(eye)
    right, up = right*cos(roll)-up*sin(roll), right*sin(roll)+up*cos(roll)
    mesh = obj.data
    mesh.calc_loop_triangles()
    vertices = [(v.co.dot(right), v.co.dot(up), v.co.dot(eye)) for v in mesh.vertices]
    triangles = [t.vertices[:] for t in mesh.loop_triangles]
    pigments = [t.material_index for t in mesh.loop_triangles]
    tree = BVHTree.FromPolygons(vertices,triangles,all_triangles=True)
    extent = np.asarray(vertices)
    x,y,_ = (extent.max(0)+extent.min(0))*.5
    step = np.ptp(extent,axis=0).max()/(size*.91)
    n = np.zeros((size,size,3), np.float32)
    depth = np.full((size,size),-8,np.float32)
    material = np.zeros((size,size),np.uint8)
    # Very slight hand motion at the contour. The noise seed and all sample
    # positions are fixed so the same edition can be checked byte for byte.
    iy,ix = np.indices((size,size),dtype=np.float32)
    jx = .59*np.sin(.086*iy+.024*ix)+.43*np.cos(.237*iy)
    jy = .46*np.cos(.094*ix+.021*iy)+.38*np.sin(.276*ix)
    px = x+(ix-size*.5+.5+jx)*step
    py = y-(iy-size*.5+.5+jy)*step
    for v in range(size):
        for u in range(size):
            pt,normal,index,_ = tree.ray_cast((px[v,u],py[v,u],4),(0,0,-1))
            if index is not None:
                depth[v,u]=pt.z
                n[v,u]=normal if normal.z >= 0 else -normal
                material[v,u]=pigments[index]
    occupied = depth > -7
    # Cut a heavier outer contour than interior seams. Contact shade
    # follows nearby fragments with greater depth in the same view.
    def shift(p,dx,dy):
        return np.roll(p,(dx,dy),(1,0))
    def grow(p,radius):
        return np.maximum.reduce([shift(p,dx,dy) for dx in range(-radius,radius+1)
                                  for dy in range(-radius,radius+1) if dx*dx+dy*dy<=radius*radius+1])
    seam = np.zeros_like(occupied)
    for dx,dy in ((0,1),(1,0)):
        near = shift(depth,dx,dy)
        plane = (shift(n,dx,dy)*n).sum(axis=2)
        seam |= (np.abs(near-depth)>.035)|(material!=shift(material,dx,dy))|(plane<.53)
    ao=np.zeros_like(depth)
    for dx,dy in ((1,0),(-1,0),(0,1),(0,-1),(1,-1),(-1,1),(-1,-1),(1,1)):
        ao+=(shift(depth,dx*9,dy*9)-depth>.024)*.031
        ao+=(shift(depth,dx*21,dy*21)-depth>.058)*.023

    rng=np.random.default_rng(seed)
    speckle=rng.random(depth.shape,dtype=np.float32)
    light=(n@np.array([-.547,.583,.601],np.float32)).clip(-1,1)
    tones = np.array([list(bytes.fromhex(c)) for c in COLORS.values()],np.float32)
    base = tones[material]
    luminous=np.isin(material,[slots.index(k) for k in ('spark','foam','mint','glass','honey','lime','paper')])
    strength=np.select([light<-.26,light<.13,light<.47,light<.74],[.33,.54,.74,.96],1.08)
    strength=np.where(luminous,.28+.79*strength,strength)
    strength=(strength-ao*.89).clip(.13,1.12)
    shade=np.array([29,13,35])
    color=shade+(base-shade)*strength[...,None]
    color[material==slots.index('spark')]=[255,251,194]
    # Broken highlights along the enamel and lacquer, plus a cool right rim.
    flash = n @ np.array([-.5,.316,.806],np.float32)
    rim = (n[:,:,0]>.68)&(n[:,:,2]<.49)&(n[:,:,1]>-.66)
    flash_mask=(flash>.967)|(rim&(light>.065))
    color[flash_mask]=.38*color[flash_mask]+.62*np.array([255,243,205])
    # Irregular slivers of dry-brush hatching on the shadow side.
    grain = rng.standard_normal(depth.shape,dtype=np.float32)
    nib = np.sin(ix*.036+iy*.021)+np.sin(iy*.112)
    marks = np.mod(ix-iy*.64+1.41*nib+grain*.56,10.8)
    hatch = (marks < 2.3)&(strength<.64)&(speckle>.17)
    hatch |= (np.mod(ix+iy*.81+nib*.67,15)<1.58)&(strength<.39)
    color[hatch]*=.27
    color += (grain*6.4 + nib*1.41)[...,None]
    color[(speckle>.985)&(strength<.91)]*=.33
    color[grow(speckle<.00051,1)]*=.39
    color[grow(speckle>.99962,1)]=[251,222,180]
    line=grow(seam,1)
    line|=grow(seam,2)&(nib>.63)
    mask=grow(occupied,5)
    contour=mask&grow(~occupied,3)
    color[line|contour]=[15,10,23]
    # A flecked ivory edge on the light-facing side of silhouettes.
    edge=(~contour)&occupied&shift(~occupied,5,4)&(strength>.65)&(speckle>.19)
    color[edge]=[255,232,177]
    pixels=np.zeros((size,size,4),np.uint8)
    pixels[:,:,:3]=color.clip(0,255).astype(np.uint8)
    pixels[~mask]=0
    pixels[:,:,3]=mask*255
    vv,uu=np.nonzero(mask)
    return pixels[vv.min():vv.max()+1,uu.min():uu.max()+1]


def reduce_plate(ink,maximum):
    """Area samples in premultiplied colour, straight alpha for the UI."""
    height,width=ink.shape[:2]
    w,h=[round(k*maximum/max(height,width)) for k in (width,height)]
    a=np.arange(6)
    rows=((np.arange(h)[:,None]*12+2*a+1)*height//(h*12)).reshape(-1)
    cols=((np.arange(w)[:,None]*12+2*a+1)*width//(w*12)).reshape(-1)
    samples=ink[rows[:,None],cols[None,:]].reshape(h,6,w,6,4).astype(np.int32)
    alpha=samples[:,:,:,:,3:]
    weights=alpha.sum(axis=(1,3))
    rgb=(samples[:,:,:,:,:3]*alpha).sum(axis=(1,3))//np.maximum(1,weights)
    return np.concatenate((rgb,(weights+18)//36),axis=2).astype(np.uint8)


def proof(path, plates):
    # A compact print proof from the same raw foregrounds, including 48 px.
    sheet=np.full((372,10+244*len(plates),3),(17,15,28),np.uint8)
    for i,ink in enumerate(plates):
        x=10+i*244
        sheet[8:363,x:x+234]=(99,39,56) if len(plates)==3 else [(39,80,70),(35,62,95),(35,62,95),(80,88,46),(35,62,95)][i]
        for y,maxlen in ((122,215),(287,92),(320,48)):
            source=reduce_plate(ink,maxlen)
            h,w=source.shape[:2]
            u=x+(117 if maxlen==215 else 75 if maxlen==92 else 170)-w//2
            v=y-h//2
            dest=sheet[v:v+h,u:u+w]
            a=source[:,:,3:].astype(np.int32)
            dest[:]=(source[:,:,:3]*a+dest*(255-a))//255
    def chunk(tag,data):
        return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
    header=struct.pack('>IIBBBBB',sheet.shape[1],sheet.shape[0],8,2,0,0,0)
    scan=b''.join(b'\0'+row.tobytes() for row in sheet)
    path.parent.mkdir(exist_ok=True,parents=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)+chunk(b'IDAT',zlib.compress(scan))+chunk(b'IEND',b''))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--proof',type=Path)
    parser.add_argument('--ammo',action='store_true')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    if bpy.data.filepath or bpy.data.is_dirty:
        raise ValueError('Start a fresh Blender process with --factory-startup')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for name in slots:
        bpy.data.materials.new(name)
    sizes=bytearray()
    builders=(shard,ribbon,spark) if args.ammo else (antiserum,fog,echo,bulb,tangle)
    atlas=np.zeros((100,100*len(builders),4),np.uint8)
    plates=[]
    for i,build in enumerate(builders):
        model=build()
        ink=plate(model,576,1986+i)
        plates.append(ink)
        cell=reduce_plate(ink,92)
        h,w=cell.shape[:2]
        assert max(w,h)==92 and w*h/5 < (cell[:,:,3]>128).sum() < w*h
        sizes.extend([w,h])
        x=4+100*i
        atlas[4:4+h,x:x+w]=cell
        print(f'{model[0].name}  {w}x{h}  0x{zlib.crc32(cell.tobytes()):08x}',flush=True)
    if args.proof:
        proof(args.proof,plates)
    packed=b'DCI1'+bytes(sizes)+atlas.tobytes()
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_bytes(gzip.compress(packed,compresslevel=9,mtime=0))


if __name__=='__main__':
    main()
