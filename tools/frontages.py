"""Build/edit the Dead Current architectural kit in Blender. See MODELS.md."""
import bpy
import gzip
import json
import math
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'tools'))
import retopology
from blender_shelf import arrange, save_library

library = root / "art/models/Dead Current - Frontages.blend"
export = root / "art/models/native/frontages.json.gz"
args = sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
ink = "17132a"
lip = "596475"
iron = "353947"
iron2 = "232435"
dust = "bd9a68"
oxide = "9e493d"
chalk = "dec79f"
teal = "277375"
jade = "+51efb1"
rose = "+ff266f"
blue = "+58cffa"
bone = "+ffc37b"

def paint(name):
    m = bpy.data.materials.get(name)
    if not m:
        m = bpy.data.materials.new(name)
        m["dc_light"] = int(name.startswith("+"))
        colour = bytes.fromhex(name.lstrip("+"))
        m.diffuse_color = [pow(x / 255, 2.2) for x in colour] + [1.]
    return m

# Local origin is at the mounting surface. Up is Z, positive relief is -Y.
def start():
    global vertices, polygons, names, indices
    vertices, polygons, names, indices = [], [], [], {}

def polygon(points,colour):
    face = []
    for u, v, d in points:
        key = (round(u, 6), round(-d, 6), round(v, 6))
        if key not in indices:
            indices[key] = len(vertices)
            vertices.append(key)
        face.append(indices[key])
    polygons.append(face)
    names.append(colour)

def shape(points, depth, col):
    polygon([(u,v,depth) for u,v in points], col)

def panel(x,y,d,w,h,col):
    a, b = x - w*.5, x+w*.5
    shape([(a,y),(b,y),(b,y+h),(a,y+h)], d, col)

def stripe(x,y,X,Y,d,width,col):
    s = width*.5 / math.hypot(X-x,Y-y)
    u,v = (Y-y)*s,(x-X)*s
    shape([(x+u,y+v),(X+u,Y+v),(X-u,Y-v),(x-u,y-v)],d,col)

def cast(x,y,d,w,h,depth,col,cut=0,side=iron2):
    a,b=x-w*.5,x+w*.5
    top=y+h
    k=min(w*.45,h*.45,cut)
    rect=[(a,y),(b,y),(b,top),(a,top)]
    pts=[(a+k,y),(b-k,y),(b,y+k),(b,top-k),(b-k,top),(a+k,top),(a,top-k),(a,y+k)] if k else rect
    shape(pts,d+depth,col)
    # No coplanar backing plate on the mounting plane.
    for p,q in zip(pts,pts[1:]+pts[:1]):
        polygon([(*p,d),(*q,d),(*q,d+depth),(*p,d+depth)],side if p[0]<=q[0] else lip)

def disc(x,y,d,r,col,aspect=1,n=14):
    shape([(x+r*math.cos(j*math.tau/n),y+aspect*r*math.sin(j*math.tau/n)) for j in range(n)],d,col)

def lettering(word,x,y,d,w,h,col,skew=0):
    font=bpy.data.curves.new("type","FONT")
    font.font=letters
    font.body=word
    font.space_character=1.12
    font.resolution_u=2
    font.shear=skew
    font.fill_mode='FRONT'
    label=bpy.data.objects.new("temporary type",font)
    bpy.context.collection.objects.link(label)
    deps=bpy.context.evaluated_depsgraph_get()
    mesh=label.evaluated_get(deps).to_mesh()
    def limits(i):
        values=[v.co[i] for v in mesh.vertices]
        return min(values),max(values)-min(values)
    a,sw=limits(0)
    b,sh=limits(1)
    for t in mesh.loop_triangles:
        pts=[mesh.vertices[k].co for k in t.vertices]
        if t.normal.z<0:pts.reverse()
        polygon([(x+w*((u-a)/sw-.5),y+h*(v-b)/sh,d) for u,v,_ in pts],col)
    label.evaluated_get(deps).to_mesh_clear()
    bpy.data.objects.remove(label,do_unlink=True)
    bpy.data.curves.remove(font)

def finish(name):
    panels = retopology.exposed_faces(name, ((p, m, 0) for p, m in zip(polygons, names)))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices,[],[p for p, _, _ in panels])
    mesh.update()
    materials = list(dict.fromkeys(names))
    for m in materials:mesh.materials.append(paint(m))
    for f, (_, m, _) in zip(mesh.polygons,panels):f.material_index=materials.index(m)
    obj = bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    obj["dc_facade"]=True
    retopology.rebuild(obj)
    obj.asset_mark()

def make_kit():
    global letters
    bpy.ops.wm.read_factory_settings(use_empty=True)
    letters=bpy.data.fonts.load(str(root/"assets/fonts/Inter-SemiBold.ttf"))
    # Recessed runner with a replaceable impact toe, piston and enamel chevrons.
    start()
    cast(0,0,0,.32,2.94,.112,ink,.024)
    cast(0,.57,.11,.257,2.18,.054,iron,.044)
    panel(0,.65,.171,.11,1.96,ink)
    panel(-.042,.7,.179,.037,1.85,lip)
    cast(0,.025,.11,.359,.55,.11,iron,.061)
    panel(0,.122,.229,.234,.065,dust)
    cast(0,1.06,.18,.209,.413,.073,lip,.05)
    panel(0,1.12,.259,.143,.277,ink)
    for v in [1.17,1.31]:
        for s in [-1,1]:stripe(0,v+.04,s*.06,v,.265,.028,jade)
    cast(0,2.48,.163,.372,.42,.097,iron,.067)
    for i in range(3):panel(0,2.55+.094*i,.27,.22,.04,ink)
    finish("guide")
    # Signal lamp and dogs sit above the opening, not across the sightline.
    start()
    cast(0,0,0,4.15,.594,.206,ink,.098)
    cast(0,.084,.2,3.9,.456,.12,iron,.083)
    panel(0,.135,.331,2.73,.185,ink)
    for side in [-1,1]:
        cast(side*1.633,.047,.313,.407,.424,.118,iron2,.066)
        for j in range(3):
            stripe(side*1.792,.123+j*.096,side*1.497,.167+j*.096,.441,.052,dust)
    panel(0,.415,.333,2.627,.047,lip)
    finish("motor")
    start()
    # Thick folded profile. The shaded face and rim stay legible through fog.
    cast(0,0,0,.43,4,.109,ink)
    cast(0,.06,.103,.265,3.865,.099,iron)
    panel(-.083,.11,.21,.046,3.66,lip)
    for y in [.24,3.37]:
        cast(0,y,.188,.354,.313,.06,iron2,.038)
        panel(0,y+.071,.259,.293,.103,oxide)
    finish("brace")
    start()
    cast(0,.0,.0,4.6,.38,.44,ink,.076)
    cast(0,.19,.36,4.33,.237,.27,teal,.049)
    panel(0,.26,.641,4.1,.073,lip)
    for s in [-1,1]:
        stripe(1.76*s,.075,1.96*s,.416,.66,.096,dust)
        stripe(1.47*s,.075,1.67*s,.416,.66,.096,dust)
    finish("visor")
    start()
    cast(0,0,0,1.46,.736,.11,ink,.066)
    cast(0,.064,.109,1.34,.61,.06,iron2,.046)
    for j in range(5):
        v=.119+j*.106
        polygon([(-.57,v,.232),(.57,v,.232),(.57,v+.074,.174),(-.57,v+.074,.174)],lip if j==4 else iron)
    finish("vent")
    # Each district gets a small family of related but individually drawn marks.
    start()
    cast(0,0,0,5.882,1.076,.162,ink,.165)
    panel(0,.126,.173,5.38,.041,teal)
    lettering("RELAY",.54,.246,.185,3.897,.616,jade,.16)
    for j,h in enumerate([.128,.296,.68,.496,.241,.155]):
        panel(-2.43+j*.13,.543-h*.5,.194,.073,h,rose)
    finish("relay")
    start()
    cast(0,0,0,8.18,1.455,.065,"223740",.08)
    panel(0,.108,.082,7.92,.053,teal)
    lettering("SPINDLE",.79,.327,.083,5.877,.862,chalk,.196)
    for i in range(3):
        stripe(-3.85+i*.335,.32,-3.41+i*.335,1.221,.09,.218,oxide if i==0 else dust)
    finish("spindle")
    start()
    cast(0,.0,0,4.113,.813,.098,ink,.064)
    lettering("FERRY",.043,.165,.107,2.797,.466,chalk)
    for s in [-1,1]:panel(1.754*s,.18,.113,.111,.464,jade)
    finish("ferry")
    start()
    cast(0,0,0,5.58,.738,.114,"193138",.075)
    lettering("EXCHANGE",0,.139,.126,4.9,.467,jade,.08)
    finish("exchange")
    start()
    lettering("DRAIN",0,.109,.021,6.1,1.52,chalk,-.08)
    panel(0,0,.016,6.3,.043,dust)
    finish("drain")
    start()
    # Long torn banner. The missing segment in the ring points at the altar.
    shape([(-.701,.261),(-.263,.593),(-.152,.21),(.144,.0),(.275,.417),(.698,.209),
           (.626,1.116),(.72,2.76),(.72,3.73),(-.72,3.73),(-.69,1.057)],.063,"42152f")
    cast(0,3.681,0,1.73,.091,.107,iron,.036)
    for s in [-1,1]:
        stripe(.645*s,.42,.65*s,3.6,.074,.039,oxide)
        stripe(.543*s,1.31,0,.754,.081,.043,dust)
        stripe(.531*s,2.861,0,3.445,.081,.043,dust)
    disc(0,2.14,.085,.536,chalk,n=20)
    disc(0,2.14,.092,.463,ink,n=19)
    shape([(-.475,2.11),(-.15,2.31),(0,2.34),(.18,2.305),(.466,2.11),
           (.092,1.925),(-.126,1.934)],.108,dust)
    disc(.011,2.139,.115,.133,ink,1.38)
    disc(.019,2.17,.126,.053,rose,1.56)
    stripe(0,1.805,0,1.127,.117,.074,oxide)
    stripe(.18,1.827,.17,1.441,.118,.043,oxide)
    finish("vigil")
    start()
    cast(0,0,0,.49,3.58,.058,ink,.05)
    panel(0,.096,.072,.337,3.402,chalk)
    for j in range(16):
        panel(-.049 if j%4 else 0,.187+j*.215,.086,.241 if j%4 else .33,.066 if j%4 else .121,ink if j<12 else oxide)
    finish("gauge")
    # High street identity seen between the trunks and along the skyline.
    for name,word,col in [("mast","AIR",rose),("tower","VOLT",blue)]:
        start()
        cast(0,0,0,1.23,5.632,.376,ink,.176)
        panel(0,.231,.39,1.029,5.17,"182143")
        for s in [-1,1]:panel(s*.488,.251,.404,.049,5.115,col)
        for i,letter in enumerate(reversed(word)):
            y=.319+4.93*i/len(word)
            lettering(letter,0,y+.1,.421,.662 if letter!="I" else .208,3.826/len(word),col)
        finish(name)
    # Two brackets make this readable obliquely from the threshold.
    start()
    cast(0,0,0,2.48,.86,.124,ink,.11)
    lettering("VOLT",0,.131,.134,1.997,.56,rose,.193)
    finish("volt")
    start()
    cast(0,0,0,2.773,2.36,.107,ink,.096)
    lettering("04",0,.362,.12,2.08,1.668,dust,.083)
    for j in range(9):
        stripe(-1.22+.275*j,.089,-1.082+.275*j,.241,.123,.135,oxide if j%3 else chalk)
    finish("cold")

    # Enamel stop plates have the lettering cast into the relief. A chipped
    # lower corner and the two bolts keep the silhouette bold at street scale.
    for title,col in [("09",jade),("YARD",bone),("PINE",jade),("LIFT",rose),("QUAY",blue)]:
        start()
        cast(0,0,0,1.56,.604,.091,ink,.064)
        panel(0,.052,.098,1.43,.5,"1e3b47" if title in ("09","PINE","QUAY") else "482134")
        for i in [-1,1]:
            panel(i*.596,.128,.107,.029,.337,dust)
            disc(i*.668,.302,.109,.022,lip,n=6)
        lettering(title,0,.149,.114,.46 if title=="09" else 1.032,.308,col,.047)
        stripe(-.75,.035,.58,.035,.111,.027,chalk)
        finish("stop-"+title.lower())
    start()
    # Wound cable, worn meter and the ceramic fuse box below it.
    cast(0,0,0,.796,1.44,.174,ink,.056)
    cast(-.008,.051,.154,.706,1.331,.05,teal,.036)
    cast(0,.74,.194,.604,.558,.065,iron2,.05)
    disc(0,1.014,.27,.212,ink,n=12)
    disc(0,1.014,.279,.166,chalk,n=12)
    stripe(0,1.014,.093,1.087,.286,.038,oxide)
    for i in [-1,0,1]:
        cast(i*.164,.265,.198,.115,.326,.053,ink,.018)
        panel(i*.164,.37+i*.064,.266,.079,.116,oxide if i else bone)
    panel(0,.143,.21,.464,.039,lip)
    finish("feeder")
    start()
    # Rail yard call light with a broad hood. Only the lower lamp works.
    cast(0,0,0,.36,.806,.23,ink,.047)
    for i,col in [(0,rose),(1,iron)]:
        y=.216+i*.359
        disc(0,y,.241,.137,lip,n=10)
        disc(0,y,.251,.103,col,n=10)
        cast(0,y+.132,.195,.378,.056,.217,iron2,.022)
    finish("rail-lamp")
    salt_growths()
    scene=bpy.context.scene
    scene.name="Frontages"
    for obj in scene.objects:
        obj.asset_data.tags.new(scene.name)
    arrange([[obj] for obj in scene.objects],direction=(-.1,1,-.12),wall=True)


def salt_growths():
    """Concrete hosts are one metre thick. Their Y faces clip through the
    flattened roots, which hug the pillars all the way down to wet ground."""
    from mathutils import Vector
    dark, middle, pale = "221423", "5e344c", "bd8777"
    layers=[dark,middle,"7e4359",dark,"43233f","6c4957",dark]
    tooth=["71574b","dbc79f","e2b294","9f635c","664354"]
    organ=[dark,"812542","c82c59","ec6b7c","831535"]
    def tube(nodes,colours,depth=1,twist=.19,tip=None):
        last=None
        n=len(colours)
        for i,(x,y,z,r) in enumerate(nodes):
            p=Vector((x,y,z))
            d=(Vector(nodes[min(len(nodes)-1,i+1)][:3])-Vector(nodes[max(0,i-1)][:3])).normalized()
            across=d.cross(Vector((0,0,1))).normalized()
            normal=d.cross(across)
            ring=[]
            for j in range(n):
                a=j*math.tau/n+i*twist
                v=across*(r*math.cos(a))+normal*(r*math.sin(a))
                ring.append((x+v.x,y+v.y,z+v.z*depth))
            if last is None:
                polygon(list(reversed(ring)),dark)
            else:
                for j,col in enumerate(tip if i>=2 and tip else colours):
                    polygon([last[j-1],last[j],ring[j],ring[j-1]],col)
            last=ring
        polygon(last,colours[1])

    # Flexor roots grip both sides of each wall. The meshes interlock
    # slightly at their joins, just as they do at the slab's broken edge.
    start()
    for face in [-1,1]:
        # The frill is embedded along its back edge. A dark web broadens
        # the shoulders, so a distant profile never rests on three stilts.
        for hand in [-1,1]:
            f=hand*face
            shell=[(.037,.17,.494),(.15,.626,.522),(.597,.46,.471),(.84,.615,.538),
                   (1.251,.402,.486),(1.072,.826,.557),(1.39,.959,.461),
                   (.759,1.014,.555),(.041,1.012,.59)]
            pts=[(hand*u,y,d*face) for u,y,d in shell]
            tip=(.537*hand,.846,.67*face)
            for i,col in enumerate([dark,middle,dark,"42243d",dark,"382637",dark,middle,"542742"]):
                a,b=pts[i-1],pts[i]
                polygon([a,b,tip] if f>0 else [b,a,tip],col)
            tube([(hand*1.33,-.017,.496*face,.102),(hand*.562,.172,.503*face,.077),
                  (hand*.159,.11,.48*face,.156)], [dark,middle,dark,"704255"],.63)
        for j in [-1,0,1]:
            d=.497*face
            tube([(j*1.144,-.025,d,.255),(j*.98,.21,d,.218),
                  (j*.74+.137*face,.52,d,.132),(j*.91,.8,d,.213),
                  (j*.57,.963,d,.274),(j*.21,1.046,.32*face,.294)],layers,.468)
        tube([(-1.32,.984,.335*face,.096),(-.61,.977,.336*face,.235),
              (.087,1,.38*face,.26),(.85,.991,.38*face,.267),
              (1.31,.933,.486*face,.134)],layers,.86)
        tube([(-.19,1.045,.633*face,.026),(-.432,.81,.564*face,.044),
              (-.23,.765,.541*face,.033),(-.12,.592,.54*face,.009)],
             [middle,"b83762",rose,middle],.6)
    finish("slab-roots")

    # Forked, shell-backed sail. The pale teeth point into a slit down
    # the middle. Keep a single, legible fork above the skyline.
    start()
    tube([(.25,-.3,0,1.05),(-.13,.345,0,1.06),(-.509,1.27,.148,.814),
          (-1.23,2.32,.341,.556),(-1.337,3.17,.296,.392),
          (-.935,3.989,.28,.291),(-.188,4.684,.32,.026)],layers,.728)
    tube([(.1,.23,.07,.83),(.848,1.08,-.084,.693),(1.251,1.87,-.2,.44),
          (1.235,2.83,-.178,.286),(.817,3.53,-.232,.046)],layers)
    tube([(-.57,.03,0,.53),(-1.65,.625,.013,.412),
          (-1.96,1.31,.13,.295),(-2.037,2.217,.12,.024)],layers,.774)
    for i,(x,y,z,r) in enumerate([(-.945,1.83,.27,.26),(-1.265,2.46,.29,.221),
                                  (-1.28,3.04,.29,.186),(-1.17,3.62,.26,.116),
                                  (1.02,1.57,-.13,.21),(1.26,2.15,-.16,.198),
                                  (1.27,2.74,-.164,.157)]):
        s=1 if x<0 else -1
        tube([(x,y,z,r),(x+s*(r+.378),y+.05,z*.72,r*.67),
              (x+s*(r*2+.454),y+.39,z*.5,.016)],tooth)
    for face in [-1,1]:
        tube([(.17,.472,.5*face,.173),(-.498,1.13,.62*face,.237),
              (-.94,1.968,.52*face,.128),(-1.38,2.568,.303*face,.016)],organ)
        tube([(.548,.278,.49*face,.058),(.907,1.01,.574*face,.053),
              (.967,1.45,.401*face,.03),(1.214,1.72,.309*face,.009)],
             [dark,"cd3c5a",rose,rose,dark])
    finish("slab-jaw")

    # A low ridge with swept-back ivory shields. The upward profile differs
    # from the two high forks even from the opposite side of the water.
    start()
    tube([(-2.542,-.052,.1,.083),(-1.569,.314,.03,.591),(-.671,.589,-.126,.764),
          (.335,.538,0,.691),(1.143,.191,.031,.641),(2.499,-.08,.051,.084)],layers,.93)
    for i,(x,h) in enumerate([(-1.64,1.573),(-.917,2.168),(-.25,3.351),(.486,2.635),(1.1,1.676),(1.721,1.369)]):
        v=.173*(-1)**i
        tube([(x,.221,v,.389),(x-.058,h*.537,v,.383),
              (x+.178,h*.826,v*1.85,.206),(x+.65,h,v,.021)],layers,tip=tooth+[middle,dark])
        for face in [-1,1]:
            tube([(x,.145,.297*face,.144),(x+.068,.593,.6*face,.168),
                  (x-.09,.887,.563*face,.045)],organ)
    finish("slab-comb")

    # Three-legged broadcast mast. Each diagonal is a closed section and
    # the three pads sit inside the footprint of the supporting rooftop.
    start()
    lattice=[ink,"412336","233441","735164"]
    def column(a,b,r,materials=lattice):
        x,y,z=a
        u,v,w=b
        tube([(x,y,z,r),(u,v,w,r)],materials,twist=0)
    def foot(i,j):
        breadth=[1.48,1.21,.88,.576,.344][j]
        return (breadth*[-1,1,0][i],-.04+j*2.02,breadth*[.62,.62,-1][i])
    for i in range(3):
        x,_,z=foot(i,0)
        column((x,-.03,z),(x,.42,z),.25)
        column(foot(i,0),foot(i,4),.106)
        for j in range(4):
            a,b=foot(i,j),foot((i+1)%3,j)
            column(a,b,.061)
            column(a,foot((i+1)%3,j+1),.066)
    column((0,7.83,0),(0,8.47,0),1.14)
    column((0,8.4,0),(0,11.82,0),.112)
    column((0,11.69,0),(0,11.93,0),.184,[rose]*5)
    for i in range(3):
        w=1.34-.3*i
        column((-w,8.87+.71*i,0),(w,8.87+.71*i,0),.069)
    finish("signal-mast")


def save_data(path,extra=None):
    result={}
    deps=bpy.context.evaluated_depsgraph_get()
    for obj in sorted(bpy.context.scene.objects,key=lambda o:o.name):
        if not obj.get("dc_facade"):continue
        mesh=obj.evaluated_get(deps).to_mesh()
        colours=[]
        for mat in mesh.materials:
            rgb=[round(pow(max(0,min(1,c)),1/2.2)*255) for c in mat.diffuse_color[:3]]
            colours.append([*rgb,int(mat.get("dc_light",0))])
        data=[[round(a,5) for a in [v.co.x,v.co.z,-v.co.y]] for v in mesh.vertices]
        triangles=[[int(i) for i in (*t.vertices,t.material_index)] for t in mesh.loop_triangles if t.area>1e-7]
        if not triangles or len(triangles)>800:raise ValueError(obj.name+" exceeds draw budget")
        result[obj.name]=dict(p=colours,v=data,t=triangles)
        if extra: result[obj.name].update(extra(obj))
        obj.evaluated_get(deps).to_mesh_clear()
        print(obj.name,len(triangles))
    if not result:raise ValueError("No marked architectural meshes")
    path.write_bytes(gzip.compress(json.dumps(result,separators=(',',':')).encode(),mtime=0))

if __name__ == "__main__" and "--create" in args:
    if library.exists() and "--replace" not in args:raise FileExistsError(library)
    make_kit()
    save_library(library)
if __name__ == "__main__" and "--export" in args:
    if "--create" not in args and not bpy.data.filepath:raise ValueError("Open the library to export")
    save_data(export)
