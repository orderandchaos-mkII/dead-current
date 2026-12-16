"""Sculpt the modular creature kit, triangulate it in Blender and bake two LODs.
blender -b --factory-startup -P tools/horror-meshes.py -- --studio
X across, Y up, Z out of the face. Limb pieces run up their Y axis, 0 to 1.
The runtime fits each piece between a pair of animated joints.
"""
import bpy
import bmesh
import gzip
import math
import pathlib
import struct
import sys
from mathutils import Vector

root = pathlib.Path(__file__).resolve().parent.parent
pi, sin, cos = math.pi, math.sin, math.cos
palette = dict(ink='211626', skin='723448', blood='963040', chord='c07c72',
               ivory='e0bb91', bone='a37d63', dark='391b2b', rose='a8525c',
               rind='45314b', coat='393958', metal='ab754e', patina='426360')
materials = []
for name, value in palette.items():
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = [int(value[i:i+2],16)/255 for i in (0,2,4)] + [1]
    materials.append(mat)

class Piece:
    def __init__(self, title, fine):
        self.title = title
        self.fine = fine
        self.points, self.faces, self.colors = [], [], []
    def face(self, vertices, material):
        self.faces.append(tuple(vertices))
        self.colors.append(list(palette).index(material))
    def bridge(self, rows, colors, caps=True, loop=False):
        n = len(rows[0])
        first = len(self.points)
        for row in rows:
            assert len(row) == n
            self.points.extend(row)
        if loop:
            rows = rows + rows[:1]
        for k in range(len(rows)-1):
            a = first + k*n
            b = first if loop and k==len(rows)-2 else a+n
            for j in range(n):
                m = (j+1)%n
                color = colors(k,j) if callable(colors) else colors[min(k,len(colors)-1)]
                self.face((a+j,a+m,b+m,b+j),color)
        if caps:
            self.face(reversed(range(first,first+n)), colors(0,0) if callable(colors) else colors[0])
            self.face(range(len(self.points)-n,len(self.points)), colors(0,0) if callable(colors) else colors[-1])
    def loft(self, rings, colors, sides=7):
        # Section = height, width, depth, transverse shift, axial shift.
        rows=[]
        n = sides if self.fine else max(4,(sides+1)//2)
        for y,w,d,x,z in rings:
            rows.append([(x+w*cos(2*pi*j/n), y, z+d*sin(2*pi*j/n)) for j in range(n)])
        self.bridge(rows,colors)
    def rope(self, path, widths, colors, sides=4):
        pts = [Vector(x) for x in path]
        rows = []
        axis = None
        for i,p in enumerate(pts):
            normal = (pts[min(i+1,len(pts)-1)]-pts[max(0,i-1)]).normalized()
            if axis is None:
                axis = min((Vector(x) for x in [(1,0,0),(0,1,0),(0,0,1)]),key=lambda v:abs(normal.dot(v)))
            axis = (axis-axis.dot(normal)*normal).normalized()
            other = normal.cross(axis)
            rows.append([p+widths[i]*(axis*cos(j*2*pi/sides)+other*sin(j*2*pi/sides)) for j in range(sides)])
        self.bridge(rows,colors)

    def save(self, out, loc):
        mesh=bpy.data.meshes.new(self.title)
        mesh.from_pydata([(v[0],-v[2],v[1]) for v in self.points],[],self.faces)
        for mat in materials:
            mesh.materials.append(mat)
        for f,c in zip(mesh.polygons,self.colors):
            f.material_index=c
            f.use_smooth=True
        bm=bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bmesh.ops.triangulate(bm,faces=list(bm.faces),quad_method='BEAUTY',ngon_method='BEAUTY')
        assert all(e.is_manifold for e in bm.edges), self.title
        assert all(f.calc_area()>1e-9 for f in bm.faces)
        bm.to_mesh(mesh)
        bm.free()
        mesh.update()
        obj=bpy.data.objects.new(self.title,mesh)
        bpy.context.collection.objects.link(obj)
        obj.location=loc
        obj['anatomy']=self.title
        mesh.calc_loop_triangles()
        out.extend(struct.pack('<HH',len(mesh.vertices),len(mesh.loop_triangles)))
        def q(v):
            return (v.x,v.z,-v.y)
        for v in mesh.vertices:
            out.extend(struct.pack('<hhhbbb',*[round(k*12000) for k in q(v.co)],
                                   *[round(127*k) for k in q(v.normal)]))
        for t in mesh.loop_triangles:
            # Bake a little facet shading over the smooth skin.
            n=t.normal
            shade=round(180+25*n.z-12*n.x-13*n.y-6*sin(t.index*2.6))
            out.extend(struct.pack('<HHHBB',*t.vertices,t.material_index,shade))
        print(self.title,len(mesh.vertices),'points',len(mesh.loop_triangles),'triangles')

def mantle(m):
    # A continuous corrugated lip surrounds a real opening, with a thick
    # occipital ridge visible when the animal turns away.
    n=60 if m.fine else 36
    profile=[(.362,.021),(.381,.107),(.417,.142),(.496,.149),(.613,.125),
             (.683,.022),(.652,-.102),(.569,-.215),(.469,-.211),(.388,-.121)]
    pigment=['blood','rose','dark','skin','skin','rind','skin','dark','blood','dark']
    if not m.fine:
        profile=profile[::2]
        pigment=['rose','dark','skin','rind','blood']
    rows=[]
    for i in range(n):
        a=2*pi*i/n
        groove=cos(12*a)
        ridge=.016*groove+.01*sin(5*a+.49)+.01*cos(3*a+.57)
        row=[]
        for r,z in profile:
            w=r+ridge*(.58 if r<.45 else 1.08)
            row.append((w*cos(a),1.075*w*sin(a),z*(1+.119*groove)-.014*cos(6*a)))
        rows.append(row)
    def tissue(i,j):
        if m.fine and i%5==2 and j in [0,1,2,5,6,7]: return 'dark'
        return pigment[j]
    m.bridge(rows,tissue,False,True)
    # Tendinous arch over each orbit, white attachment point at its crown.
    for j in range(12):
        a=j*pi/6
        def p(u,r,z):
            return (r*cos(a)-u*sin(a),1.075*r*sin(a)+u*cos(a),z)
        if m.fine:
            m.rope([p(-.128,.546,.106),p(-.071,.652,.082),p(.002,.716,.063),
                    p(.096,.646,.076),p(.13,.548,.094)],
                   [.024,.046,.031,.042,.018],['dark','bone','chord','skin'])
            m.rope([p(.08,.422,-.126),p(.016,.495,-.227),p(-.045,.632,-.132)],
                   [.047,.033,.056],['chord','skin'])
        else:
            m.rope([p(-.119,.588,.071),p(0,.696,.075),p(.111,.559,.069)],[.05,.04,.05],['bone','skin'],3)
    # Inferior muscle pad. The six legs insert here. Its upper margin
    # stays outside the silhouette of the inner mouth.
    m.loft([(-.726,.15,.107,0,-.077),(-.606,.391,.214,0,-.054),
            (-.527,.472,.213,0,-.077),(-.481,.216,.16,0,-.116)],['dark','skin','blood'],12)

def thigh(m):
    m.loft([(-.043,.085,.088,0,0),(.064,.135,.116,.007,0),(.26,.123,.099,.009,.016),
            (.54,.093,.08,.019,.009),(.79,.052,.057,.012,-.009),
            (.94,.078,.074,0,0),(1.048,.061,.05,0,0)],['dark','skin','blood','chord','bone','ivory'],7)
    if m.fine:
        m.rope([(-.065,.12,.044),(-.059,.33,.099),(-.045,.596,.058),(-.039,.893,.009)],
               [.026,.038,.023,.012],['chord','blood','chord'])
        m.rope([(.085,.12,-.016),(.14,.337,.041),(.099,.573,.059),(.045,.903,.016)],
               [.026,.029,.025,.019],['rind','chord','bone'])
def tibia(m):
    m.loft([(-.061,.052,.041,0,0),(.027,.076,.079,.005,.007),(.14,.061,.064,0,0),
            (.31,.036,.035,0,.01),(.76,.029,.036,-.012,.023),(.93,.055,.053,0,.016),
            (1.043,.046,.043,0,0)],['dark','ivory','bone','bone','ivory','dark'],6)
    if m.fine:
        m.rope([(.034,.055,-.022),(.077,.266,-.044),(.029,.763,-.042),(.015,.975,-.024)],
               [.021,.019,.012,.019],['blood','chord','blood'])
def claw(m):
    m.loft([(-.06,.051,.053,0,0),(.14,.054,.063,0,.008),(.42,.038,.051,0,.026),
            (.78,.018,.031,0,.02),(1,.004,.009,0,0)],['skin','bone','ivory','dark'],6)
    if m.fine:
        m.rope([(.022,.036,-.007),(.037,.104,-.064),(.019,.259,-.097)],[.026,.013,.005],['bone','ivory'])

def skull(m):
    # Elongated, nearly human face. Separate jaw motion opens a cavity
    # between two cheek arches while the eye sockets keep their shape.
    m.loft([(-.75,.42,.27,0,-.07),(-.36,.65,.45,0,-.08),(.08,.94,.66,0,-.117),
            (.39,.969,.691,0,-.109),(.63,1.026,.81,0,.007),
            (1.04,.929,.78,0,-.043),(1.35,.697,.627,0,-.123),(1.56,.271,.398,0,-.12)],
           ['blood','bone','bone','ivory','ivory','ivory','bone'],12)
    for s in [-1,1]:
        def p(x,y,z): return (s*x,y,z)
        m.rope([p(.84,.28,.13),p(.72,.08,.6),p(.51,-.48,.641),p(.39,-.93,.529)],
               [.157,.197,.125,.055],['ivory','bone','ivory'],5)
        m.rope([p(.086,.479,.705),p(.325,.721,.764),p(.566,.746,.688),p(.846,.431,.4)],
               [.053,.12,.101,.08],['bone','ivory','bone'],4)
        if m.fine:
            m.rope([p(.533,.089,.703),p(.48,-.196,.672),p(.379,-.488,.748)],
                   [.039,.031,.01],['dark','blood'])
            m.rope([p(.41,1.42,.226),p(.517,1.102,.544),p(.348,.954,.73),p(.428,.712,.745)],
                   [.018,.027,.014,.017],['bone','dark','rose'],3)
    m.loft([(-.09,.161,.12,0,.635),(.094,.092,.15,0,.655),
            (.43,.136,.17,0,.616),(.61,.068,.12,0,.613)],['bone','ivory','ivory'],5)
def lower(m):
    m.loft([(-.47,.186,.137,0,.074),(-.331,.346,.222,0,.053),
            (-.214,.366,.167,0,.076),(-.143,.296,.123,0,.049)],['bone','ivory','blood'],7)
    for s in [-1,1]:
        m.rope([(s*.25,-.292,.063),(s*.388,-.112,.013),(s*.427,.433,-.11)],
               [.101,.091,.062],['bone','ivory'],5)
    if m.fine:
        for i in range(-2,3):
            m.rope([(i*.091,-.188,.112),(i*.082,-.053+.021*(i%2),.104)],
                   [.043,.031],['ivory'])
def mitt(m):
    m.loft([(-.067,.41,.427,0,0),(.129,.611,.409,0,-.082),(.471,.931,.421,0,0),
            (.824,1,.408,0,.13),(.973,.865,.292,0,.187)],['bone','blood','skin','bone'],8)
    for j in range(4):
        x=(j-1.5)*.465
        m.rope([(x*.4,.122,.219),(x*.89,.581,.397),(x,.894,.428),(x,1.022,.121)],
               [.077,.086,.136,.104],['chord','ivory','bone'],4)
def pressure(m):
    # A heavy stepped pressure collar around a ruptured membrane. Radial
    # corroded bridges repeat the pitch of the bone ribs behind the eyes.
    n=64 if m.fine else 32
    rows=[]
    for i in range(n):
        a=i*2*pi/n
        rows.append([(r*cos(a),r*sin(a),z) for r,z in
                     [(.779,-.139),(.795,.057),(.847,.104),(.885,.113),(.891,.055),
                      (1,.055),(1.041,.008),(1.111,-.249),(1.016,-.34),(.84,-.312)]])
    paint=['ink','patina','metal','dark','metal','patina','metal','patina','rind','ink']
    m.bridge(rows,lambda i,j: ('patina' if i%13 in (2,3) and j in (4,6) else paint[j]),False,True)
    for i in range(16):
        a=i*pi/8
        def p(r,z):return (r*cos(a),r*sin(a),z)
        m.rope([p(.945,.043),p(.945,.107)],[.051,.044],['metal' if i%3 else 'patina'],6)
        m.rope([p(.846,-.081),p(.731,.013),p(.611+.075*sin(3*i),-.012)],
               [.082,.051,.016],['skin','chord'],5)
def sac(m):
    m.loft([(-1,.19,.18,.16,0),(-.77,.69,.59,.01,.106),(-.452,.929,.91,-.051,.039),
            (.046,1,.99,.038,0),(.558,.81,.825,.119,-.133),(.867,.494,.56,.146,-.118),
            (1,.179,.26,.06,-.129)],['dark','rose','chord','chord','skin','dark'],11)
    for i in range(7 if m.fine else 4):
        a=i*2*pi/(7 if m.fine else 4)
        def p(r,h,f):return (r*cos(a+f),h,r*sin(a+f))
        m.rope([p(.25,-.92,0),p(.927,-.498,.117),p(1.01,.019,.29),
                p(.84,.541,.24),p(.33,.96,.352)],[.079,.039,.065,.05,.14],
               ['skin','blood','blood','skin'],4)

def bonnet(m):
    # The diving bell and the Listener's horn share a flared, hollow end.
    # A double wall prevents light leaking through the inside of the lip.
    n=22 if m.fine else 12
    profile=[(.5,1.012),(.607,.926),(.581,.849),(.67,.808),(.684,.611),(.808,.211),
             (1.024,.063),(1.04,-.017),(.947,-.03),(.827,.108),(.653,.318),(.572,.692),(.448,.921)]
    rows=[]
    for j in range(n):
        a=pi*2*j/n
        rows.append([(r*cos(a),y+.018*sin(a*3.86),r*sin(a)) for r,y in profile])
    pigment=['metal','dark','metal','patina','patina','metal','patina','metal','ink','ink','dark','ink','dark']
    m.bridge(rows,lambda i,j: ('bone' if m.fine and j==4 and i in (3,12,18) else pigment[j]),False,True)
    if m.fine:
        for k in range(12):
            a=k*pi/6
            def p(y,r):return (cos(a)*r,y,sin(a)*r)
            m.rope([p(.783,.671),p(.486,.741),p(.224,.813)],[.026,.016,.031],['metal','patina'])
def baggage(m):
    # Battered box with a recessed front pocket and double harness.
    def box(origin,w,h,d,color,border):
        x,y,z=origin
        rows=[]
        for k in [-1,-.76,.75,1]:
            a=.89 if abs(k)==1 else 1
            rows.append([(x+dx*a*w,y+h*k,z+dz*a*d)
                         for dx,dz in [(1,.7),(.83,1),(-.85,1),(-1,.72),(-1,-.8),(-.79,-1),(.83,-1),(1,-.83)]])
        m.bridge(rows,[border,color,border])
    box((0,0,0),1,.65,.48,'skin','dark')
    box((.027,-.061,.503),.763,.373,.107,'skin','rind')
    box((.027,.134,.584),.779,.142,.08,'rind','skin')
    if m.fine:
        for sign in (-1,1):
            box((sign*.651,0,0),.067,.677,.543,'ink','bone')
            box((sign*.65,.01,.593),.093,.162,.066,'metal','dark')
            box((sign*.65,.01,.665),.046,.088,.022,'ink','ink')
        m.rope([(-.356,.59,.031),(-.302,.84,.071),(.292,.838,.052),(.337,.58,.002)],
               [.052,.066,.061,.072],['metal','ink','metal'])
def deer(m):
    # Long nasal bridge and open cheeks. The neck enters the back of
    # the cranium. The hooves use the short end of the same bone palette.
    m.loft([(-1.04,.174,.103,0,.324),(-.88,.316,.169,0,.342),(-.65,.235,.233,0,.27),
            (-.14,.292,.282,0,.189),(.166,.481,.364,0,.089),(.528,.51,.454,0,-.021),
            (.782,.386,.342,0,-.09),(.929,.172,.197,0,-.049)],
           ['dark','ivory','bone','ivory','bone','ivory','bone'],10)
    for s in [-1,1]:
        m.rope([(s*.41,.522,.048),(s*.488,.121,.168),(s*.281,-.163,.206),(s*.248,-.597,.316)],
               [.109,.139,.086,.029],['bone','ivory','ivory'],5)
        if m.fine:
            m.rope([(s*.035,.62,.355),(s*.114,.124,.476),(s*.083,-.43,.516),(s*.047,-.816,.518)],
                   [.041,.032,.022,.031],['ivory','ivory','bone'])
            m.rope([(s*.416,.487,-.198),(s*.719,.591,-.189),(s*.988,.514,-.318)],
                   [.078,.136,.009],['blood','dark'])
def cassock(m):
    m.loft([(-.051,.473,.791,0,-.106),(.144,.776,.973,.013,-.04),(.405,.812,.819,.039,-.073),
            (.724,1.009,.91,.021,.038),(.854,1.057,.879,-.016,.038),(.976,.611,.666,0,-.018),
            (1.074,.521,.59,0,.107)],['ink','skin','skin','skin','rind','ink'],14)
    for side in (-1,1):
        m.rope([(side*.393,.923,.432),(side*.652,.795,.735),(side*.295,.567,.89),
                (side*.047,.294,.808)],[.149,.154,.106,.043],['rind','skin','dark'],5)
        if m.fine:
            m.rope([(side*.373,.983,.518),(side*.697,.872,.77),(side*.506,.756,.848),
                    (side*.051,.363,.876)],[.036,.041,.025,.014],['bone','metal','metal'])
            for j in range(4):
                m.rope([(side*.321,.131+.088*j,.767),(side*.321,.131+.088*j,.931)],[.057,.038],['metal'])
def collector(m):
    m.loft([(-.281,.831,.782,0,0),(-.136,.891,.811,0,.022),(.013,.942,.872,0,.011),
            (.283,1.067,1.011,-.043,-.044),(.583,.963,.921,-.059,.074),(.73,.67,.611,-.024,.118)],
           ['ink','metal','ink','coat','coat'],14)
    m.loft([(-.33,.326,.491,0,.68),(-.236,.906,.668,0,.643),
            (-.193,.816,.652,0,.621)],['dark','ink'],12)
    if m.fine:
        m.rope([(0,.227,.901),(0,.245,1.061)],[.233,.19],['metal'],7)
        m.rope([(0,.241,1.02),(0,.241,1.088)],[.144,.124],['patina'],6)
def boot(m):
    m.loft([(0,.672,.973,0,.25),(.087,.776,1.121,0,.277),(.261,.752,1.045,0,.213),
            (.421,.673,.763,0,.091),(.626,.529,.504,0,-.233),(.873,.612,.521,0,-.266),
            (1,.621,.534,0,-.246)],['dark','ink','rind','skin','skin','bone'],9)
    if m.fine:
        for i in range(3):
            m.rope([(-.362,.532+i*.107,.194),(.076,.46+i*.104,.472),(.422,.517+i*.105,.262)],
                   [.074,.042,.052],['ink','metal'])
for obj in list(bpy.context.scene.objects):
    bpy.data.objects.remove(obj,do_unlink=True)
parts=[mantle,thigh,tibia,claw,skull,lower,mitt,pressure,sac,bonnet,baggage,deer,cassock,collector,boot]
packed=bytearray(b'DCA1'+struct.pack('<HH',len(parts),2))
for i,make in enumerate(parts):
    for fine in [False,True]:
        m=Piece(make.__name__+(' • close' if fine else ' • mid'),fine)
        make(m)
        m.save(packed,(i*2.72,0,4.2*int(fine)))
file=root/'assets/horrors.bin.gz'
file.write_bytes(gzip.compress(bytes(packed),mtime=0))
print(file,len(packed),'raw',file.stat().st_size,'compressed')
if '--studio' in sys.argv:
    (root/'captures/local/blender').mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'captures/local/blender/Dead Current - Throughborn.blend'),compress=True)
