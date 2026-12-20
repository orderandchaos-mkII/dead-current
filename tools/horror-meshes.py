"""Sculpt the modular creature kit, triangulate it in Blender and bake two LODs.
blender -b --factory-startup -P tools/horror-meshes.py -- --studio
X across, Y up, Z out of the face. Limb pieces run up their Y axis, 0 to 1.
The runtime fits each piece between a pair of animated joints.
"""
import argparse
import bpy
import bmesh
import gzip
import math
import pathlib
import struct
import sys
from mathutils import Vector

root = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0,str(root/'tools'))
import retopology
from blender_shelf import save_library

pi, sin, cos = math.pi, math.sin, math.cos
palette = dict(ink='211626', skin='723448', blood='963040', chord='c07c72',
               ivory='e0bb91', bone='a37d63', dark='391b2b', rose='a8525c',
               rind='45314b', coat='393958', metal='ab754e', patina='426360')


def pack_piece(mesh,out,slots=None):
    """Both the recipe and the editable mesh use the engine's DCA1 packing."""
    mesh.calc_loop_triangles()
    count=len(mesh.loop_triangles)
    if not 0<len(mesh.vertices)<=2048 or not 0<count<=4096:
        raise ValueError('Invalid anatomy budget on '+mesh.name)
    out.extend(struct.pack('<HH',len(mesh.vertices),count))
    def quantize(v,scale):
        return tuple(round(k*scale) for k in (v.x,v.z,-v.y))
    points=[]
    for v in mesh.vertices:
        p=quantize(v.co,12000)
        n=quantize(v.normal,127)
        if any(not -32768<=x<=32767 for x in p) or abs(sum(x*x for x in n)/127**2-1)>.02:
            raise ValueError('Invalid anatomy point on '+mesh.name)
        points.append(p)
        out.extend(struct.pack('<hhhbbb',*p,*n))
    seen=set()
    for t in mesh.loop_triangles:
        # Check again on the packed lattice. Two distinct vertices can round
        # to the same point, or an entire sliver can round to a straight line.
        face=tuple(sorted(points[i] for i in t.vertices))
        a,b,c=face
        ab=[y-x for x,y in zip(a,b)]
        ac=[z-x for x,z in zip(a,c)]
        if face in seen or all(ab[i]*ac[i-1]==ab[i-1]*ac[i] for i in range(3)):
            raise ValueError('Collapsed or duplicate packed triangle on '+mesh.name)
        seen.add(face)
        # Bake a little facet shading over the smooth skin.
        n=t.normal
        shade=round(180+25*n.z-12*n.x-13*n.y-6*sin(t.index*2.6))
        slot=t.material_index if slots is None else slots[t.index]
        out.extend(struct.pack('<HHHBB',*t.vertices,slot,shade))
    return count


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

    def save(self, out, loc, part, materials, args):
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
        # Remember which facets belong to the same sculpted ring. BEAUTY
        # can choose either diagonal, affecting normals and the baked patina.
        if args.studio:
            bm.verts.index_update()
            rings={frozenset(v.index for v in f.verts) for f in bm.faces if len(f.verts)==4}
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
        count=pack_piece(mesh,out)
        print(self.title,len(mesh.vertices),'points',count,'triangles')
        if args.studio:
            obj['dc_part'],obj['dc_lod']=part,int(self.fine)
            if args.studies:
                # The viewport uses vertex colour for the native figures.
                # Use the same display mode for the anatomy library.
                colours=mesh.color_attributes.new('Color','BYTE_COLOR','CORNER')
                for poly in mesh.polygons:
                    for j in poly.loop_indices:
                        colours.data[j].color=mesh.materials[poly.material_index].diffuse_color
            retopology.rebuild(obj,keep_order=True,authored_quads=rings)
            obj.asset_mark()
            obj.asset_data.tags.new('Anatomy')

def mantle(m):
    # A continuous corrugated lip surrounds a real opening, with a thick
    # occipital ridge visible when the animal turns away.
    # Three divisions per socket pick up the crest and both flanks of
    # each groove. Keep the inner lip and the occipital ridge at both LODs.
    n=36 if m.fine else 24
    if m.fine:
        profile=[(.362,.021),(.381,.107),(.417,.142),(.613,.125),
                 (.683,.022),(.652,-.102),(.569,-.215),(.388,-.121)]
        pigment=['blood','rose','skin','skin','rind','skin','dark','blood']
    else:
        profile=[(.362,.021),(.417,.142),(.613,.125),(.66,-.102),(.469,-.211)]
        pigment=['rose','dark','skin','rind','blood']
    rows=[]
    for i in range(n):
        a=2*pi*i/n
        groove=cos(12*a)
        ridge=.016*groove+.01*sin(5*a+.49)+.01*cos(3*a+.57)
        row=[]
        for j,(r,z) in enumerate(profile):
            # Fold the distant brow into the rim at each orbit so it
            # keeps its scalloped outline without a second arch mesh.
            if not m.fine and j==2 and i%2==0:
                r,z=.701,.089
            w=r+ridge*(.58 if r<.45 else 1.08)
            row.append((w*cos(a),1.075*w*sin(a),z*(1+.119*groove)-.014*cos(6*a)))
        rows.append(row)
    def tissue(i,j):
        if not m.fine and i%2 and j==2: return 'bone'
        if m.fine and i%3==1 and j in (0,1,4,5): return 'dark'
        return pigment[j]
    m.bridge(rows,tissue,False,True)
    # Tendinous arch over each orbit, white attachment point at its crown.
    if m.fine:
        for j in range(12):
            a=j*pi/6
            def p(u,r,z):
                return (r*cos(a)-u*sin(a),1.075*r*sin(a)+u*cos(a),z)
            m.rope([p(-.128,.546,.106),p(-.071,.652,.082),p(.002,.716,.063),
                    p(.096,.646,.076),p(.13,.548,.094)],
                   [.024,.046,.031,.042,.018],['dark','bone','chord','skin'],3)
            m.rope([p(.08,.422,-.126),p(.016,.495,-.227),p(-.045,.632,-.132)],
                   [.047,.033,.056],['chord','skin'],3)
    # Inferior muscle pad. The six legs insert here. Its upper margin
    # stays outside the silhouette of the inner mouth.
    m.loft([(-.726,.15,.107,0,-.077),(-.606,.391,.214,0,-.054),
            (-.527,.472,.213,0,-.077),(-.481,.216,.16,0,-.116)],['dark','skin','blood'],8)

def thigh(m):
    rings=[(-.043,.085,.088,0,0),(.064,.135,.116,.007,0),(.26,.123,.099,.009,.016),
           (.54,.093,.08,.019,.009),(.79,.052,.057,.012,-.009),
           (.94,.078,.074,0,0),(1.048,.061,.05,0,0)]
    if m.fine:
        m.loft(rings,['dark','skin','blood','chord','bone','ivory'],5)
        m.rope([(-.065,.12,.044),(-.059,.33,.099),(-.045,.596,.058),(-.039,.893,.009)],
               [.026,.038,.023,.012],['chord','blood','chord'],3)
        m.rope([(.085,.12,-.016),(.14,.337,.041),(.099,.573,.059),(.045,.903,.016)],
               [.026,.029,.025,.019],['rind','chord','bone'],3)
    else:
        m.loft([rings[i] for i in (0,1,3,4,6)],['dark','skin','blood','bone'])
def tibia(m):
    # Keep the short ivory bands and dark cuffs aligned between LODs.
    m.loft([(-.061,.052,.041,0,0),(.027,.076,.079,.005,.007),(.192,.047,.05,0,.004),
            (.76,.029,.036,-.012,.023),(.93,.055,.053,0,.016),(1.043,.046,.043,0,0)],
           ['dark','ivory','bone','ivory','dark'],5)
    if m.fine:
        m.rope([(.034,.055,-.022),(.077,.266,-.044),(.029,.763,-.042),(.015,.975,-.024)],
               [.021,.019,.012,.019],['blood','chord','blood'],3)
def claw(m):
    m.loft([(-.06,.051,.053,0,0),(.14,.054,.063,0,.008),(.42,.038,.051,0,.026),
            (.78,.018,.031,0,.02),(1,.004,.009,0,0)],['skin','bone','ivory','dark'],5)
    if m.fine:
        m.rope([(.022,.036,-.007),(.037,.104,-.064),(.019,.259,-.097)],[.026,.013,.005],['bone','ivory'],3)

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
            (.824,1,.408,0,.13),(.973,.865,.292,0,.187)],['bone','blood','skin','bone'],6)
    if not m.fine:
        return
    for j in range(4):
        x=(j-1.5)*.465
        m.rope([(x*.4,.122,.219),(x*.89,.581,.397),(x,.894,.428),(x,1.022,.121)],
               [.077,.086,.136,.104],['chord','ivory','bone'],3)
def pressure(m):
    # A heavy stepped pressure collar around a ruptured membrane. Radial
    # corroded bridges repeat the pitch of the bone ribs behind the eyes.
    n=40 if m.fine else 24
    profile=[(.779,-.139),(.795,.057),(.847,.104),(.885,.113),(.891,.055),
             (1,.055),(1.041,.008),(1.111,-.249),(.84,-.312)]
    paint=['ink','patina','metal','dark','metal','patina','metal','rind','ink']
    if not m.fine:
        profile=[profile[i] for i in (0,1,3,4,5,7,8)]
        paint=['ink','patina','dark','metal','metal','rind','ink']
    rows=[]
    for i in range(n):
        a=i*2*pi/n
        rows.append([(r*cos(a),r*sin(a),z) for r,z in profile])
    m.bridge(rows,lambda i,j: ('patina' if i%(n//5)==2 and j in (4,6) else paint[j]),False,True)
    for i in range(16):
        a=i*pi/8
        def p(r,z):return (r*cos(a),r*sin(a),z)
        if m.fine:
            m.rope([p(.945,.043),p(.945,.107)],[.051,.044],['metal' if i%3 else 'patina'],4)
        m.rope([p(.846,-.081),p(.731,.013),p(.611+.075*sin(3*i),-.012)],
               [.082,.051,.016],['skin','chord'],4 if m.fine else 3)
def sac(m):
    m.loft([(-1,.19,.18,.16,0),(-.77,.69,.59,.01,.106),(-.452,.929,.91,-.051,.039),
            (.046,1,.99,.038,0),(.558,.81,.825,.119,-.133),(.867,.494,.56,.146,-.118),
            (1,.179,.26,.06,-.129)],['dark','rose','chord','chord','skin','dark'],8)
    if not m.fine:
        return
    for i in range(6):
        a=i*2*pi/6
        def p(r,h,f):return (r*cos(a+f),h,r*sin(a+f))
        m.rope([p(.25,-.92,0),p(.927,-.498,.117),p(1.01,.019,.29),
                p(.84,.541,.24),p(.33,.96,.352)],[.079,.039,.065,.05,.14],
               ['skin','blood','blood','skin'],3)

def bonnet(m):
    # The diving bell and the Listener's horn share a flared, hollow end.
    # A double wall prevents light leaking through the inside of the lip.
    n=16 if m.fine else 10
    profile=[(.5,1.012),(.607,.926),(.581,.849),(.67,.808),(.684,.611),(.808,.211),
             (1.024,.063),(1.04,-.017),(.947,-.03),(.827,.108),(.653,.318),(.572,.692),(.448,.921)]
    # Keep the double lip and the black throat. The smaller rear
    # trumpets can omit the stepped ferrule at their sockets.
    pigment=['metal','dark','metal','patina','patina','metal','patina','metal','ink','ink','dark','ink','dark']
    keep=(0,1,2,3,5,6,7,8,9,11,12) if m.fine else (0,3,5,6,7,8,9,11)
    rows=[]
    for j in range(n):
        a=pi*2*j/n
        rows.append([(r*cos(a),y+.018*sin(a*3),r*sin(a)) for r,y in (profile[k] for k in keep)])
    m.bridge(rows,lambda i,j: ('bone' if m.fine and keep[j]==3 and i in (2,9,13) else pigment[keep[j]]),False,True)
    if m.fine:
        for k in range(8):
            a=k*pi/4
            def p(y,r):return (cos(a)*r,y,sin(a)*r)
            m.rope([p(.783,.671),p(.486,.741),p(.224,.813)],[.026,.016,.031],['metal','patina'],3)
def baggage(m):
    # Battered box with a recessed front pocket and double harness.
    def box(origin,w,h,d,color,border):
        x,y,z=origin
        rows=[]
        bevel=w>.18 and m.fine
        rim=[(1,.7),(.83,1),(-.85,1),(-1,.72),(-1,-.8),(-.79,-1),(.83,-1),(1,-.83)]
        if w<.18 or (not m.fine and w<1):
            rim=[(1,1),(-1,1),(-1,-1),(1,-1)]
        for k in ([-1,-.76,.75,1] if bevel else [-1,1]):
            a=.89 if bevel and abs(k)==1 else 1
            rows.append([(x+dx*a*w,y+h*k,z+dz*a*d) for dx,dz in rim])
        m.bridge(rows,[border,color,border] if bevel else [color])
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
                   [.041,.032,.022,.031],['ivory','ivory','bone'],3)
            m.rope([(s*.416,.487,-.198),(s*.719,.591,-.189),(s*.988,.514,-.318)],
                   [.078,.136,.009],['blood','dark'],3)
def cassock(m):
    m.loft([(-.051,.473,.791,0,-.106),(.144,.776,.973,.013,-.04),(.405,.812,.819,.039,-.073),
            (.724,1.009,.91,.021,.038),(.854,1.057,.879,-.016,.038),(.976,.611,.666,0,-.018),
            (1.074,.521,.59,0,.107)],['ink','skin','skin','skin','rind','ink'],12)
    for side in (-1,1):
        m.rope([(side*.393,.923,.432),(side*.652,.795,.735),(side*.295,.567,.89),
                (side*.047,.294,.808)],[.149,.154,.106,.043],['rind','skin','dark'],4 if m.fine else 3)
        if m.fine:
            m.rope([(side*.373,.983,.518),(side*.697,.872,.77),(side*.506,.756,.848),
                    (side*.051,.363,.876)],[.036,.041,.025,.014],['bone','metal','metal'],3)
            for j in range(3):
                m.rope([(side*.321,.131+.132*j,.767),(side*.321,.131+.132*j,.931)],[.057,.038],['metal'],3)
def collector(m):
    m.loft([(-.281,.831,.782,0,0),(-.136,.891,.811,0,.022),(.013,.942,.872,0,.011),
            (.283,1.067,1.011,-.043,-.044),(.583,.963,.921,-.059,.074),(.73,.67,.611,-.024,.118)],
           ['ink','metal','ink','coat','coat'],12)
    m.loft([(-.33,.326,.491,0,.68),(-.236,.906,.668,0,.643),
            (-.193,.816,.652,0,.621)],['dark','ink'],10)
    if m.fine:
        m.rope([(0,.227,.901),(0,.245,1.061)],[.233,.19],['metal'],7)
        m.rope([(0,.241,1.02),(0,.241,1.088)],[.144,.124],['patina'],6)
def boot(m):
    m.loft([(0,.672,.973,0,.25),(.087,.776,1.121,0,.277),(.261,.752,1.045,0,.213),
            (.421,.673,.763,0,.091),(.626,.529,.504,0,-.233),(.873,.612,.521,0,-.266),
            (1,.621,.534,0,-.246)],['dark','ink','rind','skin','skin','bone'],8)
    if m.fine:
        for i in (0,2):
            m.rope([(-.362,.532+i*.107,.194),(.076,.46+i*.104,.472),(.422,.517+i*.105,.262)],
                   [.074,.042,.052],['ink','metal'],3)
# The Operator's screen and shutter blades articulate in the renderer.
# Preserve the shape of the electronic fittings even on the distant LOD.
def cathode(m):
    def outline(w,h,z,c=.12,y=0):
        return [(x,Y+y,z) for x,Y in [(-w+c,-h),(w-c,-h),(w,-h+c),(w,h-c),
                (w-c,h),(-w+c,h),(-w,h-c),(-w,-h+c)]]
    m.bridge([outline(.68,.61,-1.08),outline(.78,.76,-.82),outline(.97,.93,-.31),
              outline(1,.96,-.27),outline(.99,.96,.68),outline(.947,.913,.82)],
             ['ink','rind','ink','skin','ivory'])
    m.bridge([outline(.93,.727,.813,.14,.109),outline(.88,.68,.88,.134,.109),
              outline(.809,.603,.929,.14,.109)],['bone','ink'])
    m.rope([(-.43,.93,.079),(-.396,1.22,.079),(.396,1.22,.079),(.43,.93,.079)],
           [.064,.059,.06,.064],['ink','rind','ink'],4 if m.fine else 3)
    for side in [-1,1]:
        m.rope([(side*.947,.09,.012),(side*1.137,.09,.012),(side*1.236,.09,.012),
                 (side*1.269,.09,.012)],[.488,.487,.396,.291],['ink','blood','rose'],9 if m.fine else 6)
        m.rope([(side*.648,.89,0),(side*.944,.913,0),(side*1.103,.495,0)],
               [.061,.056,.09],['metal','ink'],3)
        if m.fine:
            for j in range(4):
                m.rope([(side*.962,-.32+j*.18,-.126),(side*.985,-.32+j*.18,-.419)],
                       [.031,.026],['ink'],3)
    for x in (.25,.567,.79):
        m.rope([(x,-.739,.79),(x,-.739,.936),(x,-.739,.984)],
               [.105,.113,.079],['ink','metal'],6)
    for i in range(6 if m.fine else 3):
        x=-.775+i*(.132 if m.fine else .264)
        m.rope([(x,-.822,.821),(x,-.659,.821)],[.026,.025],['ink'],3)

def iris(m):
    n=18 if m.fine else 10
    rings=[(.45,-.88),(.89,-.5),(1,.062),(.931,.234),(.74,.391),(.616,.253),(.48,.077)]
    def loop(r,z):
        return [(r*cos(j*2*pi/n),r*sin(j*2*pi/n),z) for j in range(n)]
    m.bridge([loop(*p) for p in rings],['dark','blood','ivory','bone','ink','rose'])
    for j in range(0,8,1 if m.fine else 2):
        a=j*pi/4
        m.rope([(.52*cos(a),.52*sin(a),.201),(.89*cos(a),.89*sin(a),.323),
                (1.12*cos(a),1.12*sin(a),.29)],[.049,.094,.048],['metal','ink'],3)

def blade(m):
    rows=[]
    for u,w,d,x,z in [(-.09,.18,.076,0,0),(.109,.24,.112,-.035,.065),(.4,.202,.076,.091,.184),
                      (.77,.108,.046,.221,.215),(1,.008,.008,.404,.123)]:
        rows.append([(x-w,u,z),(x-w*.32,u,z+d),(x+w,u,z),(x,u,z-d)])
    if not m.fine:
        del rows[1]
    m.bridge(rows,lambda i,j: (['bone','ivory','dark','blood'] if i else ['blood','bone','ink','dark'])[j])

def kiln(m):
    # Bind pose in metres about the breastbone. The flank narrows behind
    # the last rib, then flares back out at the greater trochanter. Only
    # that soft section follows the pelvis (see KilnJoints::back).
    n = 12 if m.fine else 8
    sections = [(-1.296,.181,.163,-.054),(-1.193,.393,.329,-.006),
                (-.951,.489,.443,.036),(-.729,.473,.438,.064),
                (-.548,.431,.401,.092),(-.328,.574,.52,.114),
                (-.113,.742,.669,.127),(.21,.791,.772,.103),
                (.438,.767,.721,.074),(.688,.657,.605,.024),
                (.808,.487,.521,-.04),(.844,.259,.378,-.078)]
    if m.fine:
        sections = [sections[i] for i in (0,1,2,4,5,6,7,8,9,11)]
    else:
        sections = [sections[i] for i in (0,2,4,6,7,9,11)]
    rows = []
    for z,w,h,y in sections:
        row = []
        for i in range(n):
            a = 2*pi*i/n
            notch = .032*cos(6*a+.9*z) if m.fine else 0
            row.append((w*cos(a)*(1+notch),y+h*sin(a)*(1-notch),z))
        rows.append(row)
    m.bridge(rows, lambda i,j: 'skin' if j<n//2 else
             'dark' if j in (n*3//4,n*3//4-1) else ('blood' if j%3==0 else 'skin'))

    # Overlapping split scapular plates. The keel stands proud down
    # the middle of each plate and the front lip cuts back to dark bone.
    # Vary the tears in the free edge instead of copying a saddle.
    tiers = [(-.882,.54,.564,.33),(-.526,.675,.742,.358),
             (-.188,.869,.922,.378),(.136,.914,1.012,.376),
             (.459,.865,1.019,.428),(.737,.736,.849,.42),(.926,.551,.734,.233)]
    for side in (-1,1):
        for k,(z,w,h,d) in enumerate(tiers):
            if not m.fine and k==1:
                continue
            # Keep the front lip silhouette and ivory stripe across
            # the LOD switch. Thin out the plates over the spine first.
            rim = m.fine or k>=3
            rows = []
            for i,u in enumerate((-.04,.366,.714,1.) if rim else (-.04,.58,1.)):
                x = side*w*u
                y = h*(1-.596*u**1.52)-.039*u+.043*sin(k*8+i*2+side)
                if u<0:
                    y = h-.055
                tip = z+.043*cos(2*u)-.119*u*u+.041*sin(k*5+side+i*2)
                edge = tip+d*(1 if rim else 1.39)*(.86-.22*u*u)
                root = tip-d*.49
                outer = side*.034
                if rim:
                    rows.append([(x,y-.119,root),(x-outer,y-.065,edge-.049),
                                 (x+outer,y+.015,edge),(x,y+.041,tip+.006)])
                else:
                    rows.append([(x,y-.103,root),(x+outer,y+.012,edge),(x,y+.044,tip)])
            m.bridge(rows,lambda i,j: ('dark','bone' if i==1 else 'ivory','ivory','bone')[j]
                     if rim else ('bone','ivory','bone')[j])
        if m.fine:
            # The raised, sloping strip of oxidised iron over the withers.
            rows = []
            for x,y,z in [(-.018,1.055,.195),(.228,.976,.207),(.474,.819,.143),
                          (.704,.6,.077),(.846,.39,.013),(.904,.197,-.032)]:
                rows.append([(side*(x+v),y+u,z+t) for v,u,t in
                             [(-.034,-.071,-.057),(-.023,-.071,.071),
                              (.023,.018,.071),(.024,.023,-.057)]])
            m.bridge(rows,['patina'])

    # Cast-iron tubes. The bore is hollow down to a blind soot-black
    # plug. The three exit centres are used by the live exhaust.
    for s in [-1,0,1]:
        x = s*.577
        z = -.069 if s else -.163
        y = (1.186-.048*s) if s else 1.417
        foot = .746 if s else 1.028
        w = .132 if s else .154
        profile = [(foot-.204,1.26,'ink'),(foot-.046,1.219,'rind'),
                   (foot-.032,1.36,'metal'),(foot+.054,1.36,'rind'),
                   (foot+.068,1.056,'ink'),(y-.079,.876,'rind'),
                   (y-.066,1.094,'rind'),(y,.997,'metal'),(y,.784,'ink'),
                   (y-.181,.77,'ink')]
        # Keep a stepped lip and a recessed bore. The base is buried.
        profile = [profile[i] for i in ((0,3,4,5,7,8,9) if m.fine else (0,4,7,8,9))]
        rings = []
        for h,r,_ in profile:
            lean = max(0,y-h)*s*.246
            rings.append((h,w*r,w*r,x-lean,z+.128*(y-h)))
        m.loft(rings,lambda i,j: profile[i][2] if i!=2 or not m.fine or j%5 else 'rind',8)

def ox(m):
    # A bovine frontal shield pinched under the orbit, with a long
    # cleft nose. Sculpt the ridges into the section, not a painted face.
    n = 12 if m.fine else 8
    profile = [(-1.047,.173,.198,.796),(-.882,.268,.372,.622),
               (-.627,.337,.492,.506),(-.463,.427,.596,.435),
               (-.263,.622,.738,.239),(-.053,.646,.809,.157),
               (.174,.775,.912,.051),(.488,.817,.922,-.096),
               (.719,.672,.804,-.136),(.86,.402,.523,-.174),
               (.847,.223,.338,-.199)]
    if not m.fine:
        profile = [profile[i] for i in (0,2,4,6,7,8,9)]
    rows = []
    for y,w,d,z in profile:
        row = []
        for j in range(n):
            a = 2*pi*j/n
            edge = max(0,sin(a))
            socket = .24*math.exp(-19*(abs(cos(a))-.763)**2-13*(y+.036)**2)
            seam = (.126 if y<-.62 else .019) if j==n//4 else 0
            row.append((w*cos(a),y+.038*edge*cos(4*a+y*1.9),z+d*sin(a)-edge*socket-seam))
        rows.append(row)
    m.bridge(rows,lambda i,j: 'ivory' if j<n//2 and (i+3*j)%11 else 'bone')
    for s in [-1,1]:
        # Crescent horns curve FORWARD into the silhouette. Irregular
        # growth rings at the base and a broken, fire-eaten horn sheath.
        path=[(.557,.372,-.031,.287),(.779,.398,.023,.345),
              (.858,.424,.024,.316),(1.052,.429,.05,.296),
              (1.263,.334,.119,.288),(1.457,.169,.208,.26),
              (1.589,-.104,.386,.219),(1.613,-.331,.624,.162),
              (1.568,-.505,.802,.101),(1.507,-.584,.863,.053)]
        cols=['ink','bone','rind','ink','rind','rind','metal','metal','chord']
        if m.fine:
            # Seat the two dark keratin growth rings directly in the sweep.
            path=[path[i] for i in (0,1,2,4,5,6,7,9)]
            cols=['ink','bone','rind','ink','rind','metal','chord']
        else:
            path=[path[i] for i in (0,1,4,6,7,9)]
            cols=['bone','rind','rind','metal','chord']
        m.rope([(s*x,y,z) for x,y,z,w in path],[p[3] for p in path],
               cols,8 if m.fine else 5)
        # Two rimmed, empty cavities under the cheek arch.
        m.rope([(s*.651,.061,.277),(s*.531,-.051,.521),(s*.391,-.173,.7)],
               [.166,.215,.104],['ink','ink'],5 if m.fine else 4)
        m.rope([(s*.248,.184,.943),(s*.486,.106,.771),(s*.733,.153,.464)],
               [.037,.116,.057],['ivory','bone'],5 if m.fine else 3)
        m.rope([(s*.077,-.576,1.01),(s*.114,-.82,1.006),(s*.068,-1.082,.996)],
               [.029,.105,.032],['ink','dark'],5 if m.fine else 3)
        if m.fine:
            m.rope([(s*.705,-.061,.347),(s*.511,-.311,.61),
                    (s*.319,-.466,.722),(s*.189,-.961,.892)],
                   [.092,.081,.086,.021],['bone','ivory','bone'],4)
            m.rope([(s*.022,-.595,1.037),(s*.022,-.876,1.033),(s*.032,-1.119,.976)],
                   [.061,.048,.021],['ivory','bone'],4)
    if m.fine:
        m.rope([(-.129,.744,.656),(-.233,.511,.781),(-.074,.299,.887),
                (-.124,.181,.922),(.047,-.089,.942),(-.033,-.392,1.006)],
               [.011,.012,.01,.012,.009,.004],['dark','bone','dark','ink','bone'])

def ermine(m):
    # The ruff has a hollow face for the vacuum tube. Overlapping locks
    # point over and past its rim, leaving a dark socket visible inside.
    n=12 if m.fine else 8
    rows=[]
    for z,w,h,d in [(-.79,.18,.24,.05),(-.53,.84,.79,.09),(-.12,1,1,0),
                    (.31,.86,.91,.04),(.58,.61,.77,0),(.25,.56,.68,0),(.01,.15,.24,0)]:
        rows.append([(w*cos(j*2*pi/n),d+h*sin(j*2*pi/n),z) for j in range(n)])
    m.bridge(rows,lambda i,j: 'ink' if i>=4 else
             ('bone','ivory','bone','metal','dark','bone')[(i+5*j)%6])
    for side in [-1,1]:
        for layer in range(2 if m.fine else 1):
            # Keep the outer locks on their close-up bearings. The second
            # layer and the distant ruff need only one bend per tuft.
            count=7 if layer else 14
            for j in range(0,count,1 if m.fine else 2):
                t=(j+.29+layer*.43)/count
                a=pi*(.54-t*.96)
                z=.36-.62*layer
                dx=cos(a)*side
                dy=sin(a)
                h=.27+.73*t
                l=.23+.09*sin(j*1.63+layer)+.34*h
                sway=side*(.069+.142*sin(j*4.94+layer))
                root=(.73*dx,.78*dy,z-.087)
                bend=(1.13*dx+sway,dy-l*.17,z+.14)
                tip=(dx+sway*1.56+side*.19,dy-l,z+.094+.25*sin(j*3.93))
                end='dark' if j%4==0 else 'ivory'
                if layer or not m.fine:
                    m.rope([root,bend,tip],[.162,.124,.011],['bone',end],3)
                else:
                    m.rope([root,(.99*dx,dy+.036,z+.08),bend,tip],
                           [.162,.159,.102,.011],['bone','bone' if j%3 else 'ivory',end],3)
    # Ribbed collar. It stays attached to the hood when the chest banks.
    m.loft([(-1.14,.331,.296,0,.19),(-.964,.482,.367,0,.19),
            (-.901,.447,.304,0,.19),(-.863,.502,.37,0,.19),
            (-.75,.338,.242,0,.19)],['dark','metal','ink','metal'],8)

def cocoon(m):
    # A split abdominal case, banded like the brass on a cracked insulator.
    m.loft([(-.99,.139,.174,0,-.13),(-.58,.576,.567,0,-.16),(-.2,.83,.78,0,-.11),
            (.07,.97,.92,0,.09),(.56,.78,.81,0,.12),(.797,.61,.62,0,.13),
            (.92,.641,.716,0,.152),(1,.42,.493,0,.14)],
           lambda i,j:'metal' if i==5 else ('ink','dark','rind','blood','ink','ink')[(j+int(i/3))%6],8)
    for sign in [-1,1]:
        for j in range(4 if m.fine else 2):
            y=.53-j*(.21 if m.fine else .42)
            m.rope([(.18*sign,y,-.49),(.87*sign,y-.13,-.19),
                    (.82*sign,y-.27,.56),(.23*sign,y-.433,.93)],
                   [.14,.144,.113,.033],['dark','bone','metal' if j==0 else 'bone'],3)

def reliquary(m):
    # Centuries of wear on the skirt, a thick black interior and a
    # slightly uneven foundry lip. +Z points down the church path.
    n=24 if m.fine else 16
    rows=[]
    profile=[(.215,1.026),(.39,1.004),(.495,.95),(.522,.887),(.528,.854),
             (.473,.836),(.531,.782),(.539,.706),(.578,.523),(.686,.286),
             (.73,.265),(.733,.226),(.841,.146),(.978,.104),(1,.081),
             (1.014,.011),(.98,-.017),(.859,-.018),(.636,.209),(.451,.699),(.191,.944)]
    # Keep the cast steps around the mouth. Long spans on the unlit inside
    # of the shell can bridge directly between the lip, waist and crown.
    rings=range(len(profile)) if m.fine else (0,2,4,5,6,7,8,9,10,11,13,15,17,18,20)
    for j in range(n):
        a=pi*2*j/n
        wear=.008*sin(a*4)-.005*sin(a*9)
        rows.append([(profile[k][0]*cos(a),profile[k][1]+wear,profile[k][0]*sin(a)) for k in rings])
    def patina(i,j):
        j=rings[j]
        if j>=17:return 'ink' if j>17 or i%4 else 'dark'
        if not m.fine and j in (2,13):return 'patina'
        if j in (2,4,9,12,15,16):return 'metal' if (i+j)%11 else 'bone'
        if j in (3,6,10,13):return 'ink'
        return 'patina' if (j*13+i*7)%15>1 else 'rind'
    m.bridge(rows,patina,False,True)
    # Fluted ribs run from the crown to the waist.
    if m.fine:
        for i in range(12):
            a=pi*2*i/12
            def p(y,r):return (r*cos(a),y,r*sin(a))
            m.rope([p(.81,.512),p(.49,.595),p(.304,.68)],
                   [.019,.017,.032],['patina','metal'],3)
    # A tilted yoke with two shoulders mounted on the wooden stock.
    for side in [-1,1]:
        m.rope([(.55*side,.957,-.219),(.46*side,1.135,-.145),
                (.412*side,1.221,-.126),(-.008*side,1.221,-.126)],
               [.093,.096,.084,.087],['dark','bone','metal'],4 if m.fine else 3)

def clapper(m):
    # A hanging, inverted porcelain head. Hollowing around the eye sockets
    # gives the moving lenses a dark shelf. The chin joins the ringing wire.
    n=16 if m.fine else 10
    rows=[]
    rings=[(-.98,.179,.194,.02),(-.906,.496,.464,.09),(-.73,.83,.713,.023),
           (-.486,.983,.911,-.008),(-.249,1,.905,-.027),(-.019,.953,.821,-.03),
           (.163,.908,.886,-.03),(.393,.807,.797,.011),(.603,.722,.742,.032),
           (.788,.501,.621,.124),(.89,.166,.163,.063)]
    for ring,(y,w,d,z) in enumerate(rings):
        # Keep the cheek, socket and lip heights aligned with the moving
        # face even when the distant head loses intermediate rings.
        if not m.fine and ring in (1,3,8):continue
        row=[]
        for i in range(n):
            a=2*pi*i/n
            x=w*cos(a)
            front=max(0,sin(a))
            socket=.124*math.exp(-19*(abs(x)-.412)**2-12*(y+.194)**2)
            lip=.084*math.exp(-42*(y-.416)**2)
            row.append((x,y,z+d*sin(a)-(socket+lip)*front))
        rows.append(row)
    m.bridge(rows,lambda i,j: 'bone' if j>n/2 or (j*13+i*11)%21==2 else 'ivory')
    # A small turned-up nose above the eyes.
    m.loft([(-.206,.071,.12,0,.724),(.09,.172,.154,0,.858),
            (.163,.187,.127,0,.929),(.191,.097,.072,0,.892)],['ivory','bone','dark'],5)
    for side in [-1,1]:
        m.rope([(.79*side,.147,0),(.966*side,.059,.074),
                (1.032*side,-.09,.02),(.937*side,-.184,-.059)],
               [.138,.151,.127,.062],['bone','ivory','bone'],4 if m.fine else 3)

def knuckle(m):
    # The first phalanges fold under, bearing on their callused backs.
    # Keep a broad contact patch at y=0 and a narrow insertion for the wrist.
    palm=[(.017,.602,.592,0,.061),(.216,.907,.806,0,.117),
            (.565,.925,.723,0,.044),(.746,.814,.712,0,-.043),
            (.841,.726,.691,0,-.084),(1.119,.563,.527,0,-.17)]
    m.loft([palm[i] for i in ((0,1,2,4,5) if m.fine else (0,2,4,5))],
           ['dark','bone','ivory','skin'],8)
    for j in [-1,0,1]:
        y = .064*(j==0)-.043*j
        dz = .093*(j==0)+.038*j
        path = [(.384*j,.916+y,.166,.184),(.473*j,.746+y,.503,.293),
                (.564*j,.506+y,.721+dz,.336),(.604*j,.29,.765+dz,.307),
                (.576*j,.107,.665+dz,.237),(.478*j,.201,.324,.186)]
        path=path[:5] if m.fine else [path[i] for i in (0,2,3,4)]
        m.rope([(x,h,z) for x,h,z,w in path],[p[3] for p in path],
               ['ivory','ivory','bone','dark'] if m.fine else ['ivory','bone','rind'],
               5 if m.fine else 4)
        if m.fine:
            m.rope([(.236*j,.999,.094),(.432*j,.835+y,.419),(.591*j,.674+y,.78)],
                   [.046,.098,.032],['ivory','ivory'],3)
            # Use the break in the ivory to suggest a worn nail.
            m.loft([(.028,.159,.132,.566*j,.757+dz),(.211,.241,.153,.607*j,.903+dz),
                    (.405,.163,.079,.597*j,.939+dz)],
                   ['rind','bone'],5)

    # Compress the soft pads below the first crease against the same
    # sole plane at both resolutions. Do this before measuring normals.
    sole = min(h for x,h,z in m.points)-.003
    m.points = [(x, (.081*(h-sole)/(.081-sole) if h<.081 else h), z) for x,h,z in m.points]

def studies(name,folder):
    """Place the native snapshots on shelves, preserving the local pose origin."""
    scene=bpy.data.scenes.new(name)
    scene.unit_settings.system='METRIC'
    bpy.context.window.scene=scene
    paths=sorted(folder.glob('*-lod*.glb'))
    columns=sorted({path.stem.rsplit('-lod',1)[0] for path in paths})
    levels=sorted({path.stem.rsplit('-lod',1)[1] for path in paths})
    rows={}
    for path in paths:
        stem,level=path.stem.rsplit('-lod',1)
        if level not in rows:
            rows[level]=bpy.data.collections.new(name+' / LOD '+level)
            scene.collection.children.link(rows[level])
        bpy.ops.object.select_all(action='DESELECT')
        bpy.ops.import_scene.gltf(filepath=str(path.resolve()),import_shading='NORMALS')
        obj,=[o for o in bpy.context.selected_objects if o.type=='MESH']
        for col in list(obj.users_collection):
            col.objects.unlink(obj)
        rows[level].objects.link(obj)
        obj.name=obj.data.name=path.stem
        obj.location=((columns.index(stem)-(len(columns)-1)*.5)*5.4,0,-5.7*levels.index(level))
        obj['Source']=path.name
        retopology.rebuild(obj)
        obj.asset_mark()
        obj.asset_data.tags.new(name)
    if not rows:
        raise ValueError('Missing exported poses in '+str(folder))
    return scene


parts=[mantle,thigh,tibia,claw,skull,lower,mitt,pressure,sac,bonnet,baggage,deer,cassock,collector,boot,
       cathode,iris,blade,kiln,ox,knuckle,ermine,cocoon,reliquary,clapper]


def header():
    return bytearray(b'DCA1'+struct.pack('<HH',len(parts),2))


def export_library(path):
    """Rebuild the indexed game triangles from the open Anatomy collection."""
    meshes={}
    for obj in bpy.data.objects:
        if 'anatomy' not in obj:
            continue
        key=obj['dc_part'],obj['dc_lod']
        if key in meshes or obj.modifiers or not obj.matrix_local.to_3x3().is_identity:
            raise ValueError('Duplicate part or unapplied modifiers or transforms on '+obj.name)
        meshes[key]=obj.data
    if set(meshes)!={(i,lod) for i in range(len(parts)) for lod in range(2)}:
        raise ValueError('Missing or unexpected anatomy parts')
    packed=header()
    total=0
    for key,mesh in sorted(meshes.items()):
        retopology.check(mesh,closed=True)
        triangles,slots=[],[]
        for tri,turn in retopology.draw_order(mesh):
            ids=tri.vertices[:]
            triangles.append(ids[turn:]+ids[:turn])
            slots.append(list(palette).index(mesh.materials[tri.material_index].name))
        # Recompute the smooth normals on the original triangles. Blender's
        # split normals on editable quads use a different rounding convention.
        temp=bpy.data.meshes.new(mesh.name+' / triangles')
        try:
            temp.from_pydata([v.co for v in mesh.vertices],[],triangles)
            temp.update()
            total+=pack_piece(temp,packed,slots)
        finally:
            bpy.data.meshes.remove(temp)
    if total>26000:
        raise ValueError('Anatomy bank exceeds 26000 triangles')
    path.parent.mkdir(exist_ok=True,parents=True)
    path.write_bytes(gzip.compress(bytes(packed),mtime=0))
    print(path,len(meshes),'anatomy meshes',total,'triangles')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--studio',type=pathlib.Path,nargs='?',
                        const=root/'captures/local/blender/Dead Current - Throughborn.blend')
    parser.add_argument('--studies',type=pathlib.Path,help='Directory made by export-figures --horrors')
    parser.add_argument('--check',action='store_true',help='Compare with the game bank without replacing it')
    parser.add_argument('--export-bank',type=pathlib.Path,help='Repack the open Creatures anatomy into a .bin.gz file')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    if not bpy.app.background:
        raise RuntimeError('Run in a background Blender process')
    if args.export_bank:
        if args.studio or args.studies or args.check or not bpy.data.filepath or not args.export_bank.name.endswith('.bin.gz'):
            parser.error('Open the Creatures project and pass --export-bank path/to/horrors.bin.gz')
        export_library(args.export_bank)
        return
    if args.studies and not args.studio:
        parser.error('--studies requires --studio')
    if bpy.data.filepath or bpy.data.is_dirty:
        raise RuntimeError('Run with --factory-startup')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    materials = []
    for name, value in palette.items():
        mat = bpy.data.materials.new(name)
        mat.diffuse_color = [int(value[i:i+2],16)/255 for i in (0,2,4)] + [1]
        materials.append(mat)

    anatomy=bpy.context.scene
    anatomy.name='03  /  Anatomy'
    anatomy.unit_settings.system='METRIC'
    packed=header()
    for i,make in enumerate(parts):
        for fine in [False,True]:
            m=Piece(make.__name__+(' • close' if fine else ' • mid'),fine)
            make(m)
            m.save(packed,((i%9-4)*3.25,0,3.8*(int(fine)-2*(i//9))),i,materials,args)
    file=root/'assets/horrors.bin.gz'
    if args.check:
        if gzip.decompress(file.read_bytes())!=packed:
            raise ValueError('Anatomy differs from '+str(file))
    else:
        file.write_bytes(gzip.compress(bytes(packed),mtime=0))
    print(file,len(packed),'raw',file.stat().st_size,'compressed')
    if args.studio:
        if args.studies:
            studies('02  /  Throughborn',root/'art/models/throughborn')
            studies('01  /  Horrors',args.studies)
        for screen in bpy.data.screens:
            for area in screen.areas:
                if area.type=='VIEW_3D':
                    view=area.spaces.active
                    view.shading.color_type='VERTEX' if args.studies else 'MATERIAL'
                    view.overlay.show_floor=False
                    view.region_3d.view_rotation=Vector((0,1,-.12)).to_track_quat('-Z','Y')
                    view.region_3d.view_perspective='ORTHO'
                    view.region_3d.view_location=(0,0,-3.5)
                    view.region_3d.view_distance=29
        save_library(args.studio)


if __name__=='__main__':
    main()
