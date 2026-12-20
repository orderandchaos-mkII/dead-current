"""The eight Dead Current exits. Rebuild with Blender, see MODELS.md.
All dimensions are metres. Positive relief faces the main approach. Solid
footprints and the centre of each signal glass ship with the Blender mesh.
Keep exposed layers separated after the district bake rounds to 1/256 m.
"""
from math import sin, cos, hypot, tau, pi
from pathlib import Path
import sys
import json
import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from blender_shelf import arrange, save_library
from frontages import (root, args, start, polygon, shape, panel, disc, stripe,
                       finish, save_data, ink, lip, iron, iron2, dust, oxide,
                       chalk, teal, jade, rose, blue, bone)

library = root / "art/models/Dead Current - Crossings.blend"
export = root / "art/models/native/crossings.json.gz"
soot, dark, tar, grey = "171324","28202e","372629","737178"
worn, timber, oak, straw, cream = "835240","432d2e","774536","d48442","efd2a3"
patina, dock, wine, brass, red = "244749","3b4850","7c2a36","aa7139","e04235"
ember, flame = "+ff4a20", "+ff9619"
both = (-1,1)


def prism(points,d,t,c,edge=ink):
    a, b = d-t/2, d+t/2
    shape(points,b,c)
    shape(points[::-1],a,c)
    for (x,y),(u,v) in zip(points,points[1:]+points[:1]):
        polygon([(x,y,a),(u,v,a),(u,v,b),(x,y,b)],lip if x>u else edge)


def box(x,y,d,w,h,t,c,edge=ink):
    l,r=x-w/2,x+w/2
    prism([(l,y),(r,y),(r,y+h),(l,y+h)],d,t,c,edge)


def spar(x,y,u,v,d,w,t,c,edge=ink):
    k=.5*w/hypot(u-x,v-y)
    m,n=k*(v-y),k*(x-u)
    prism([(x+m,y+n),(u+m,v+n),(u-m,v-n),(x-m,y-n)],d,t,c,edge)


def ring(x,y,d,r,w,t,c,n=12,first=0,last=tau):
    def at(i,R,Z):
        a=first+(last-first)*i/n
        return x+R*cos(a),y+R*sin(a),d+Z*t/2
    for i in range(n):
        for face in both:
            v=[at(i,r,face),at(i+1,r,face),at(i+1,r-w,face),at(i,r-w,face)]
            polygon(v[::face],c if isinstance(c,str) else c[i%len(c)])
        for R,side in [(r,1),(r-w,-1)]:
            v=[at(i,R,-1),at(i+1,R,-1),at(i+1,R,1),at(i,R,1)]
            polygon(v[::side],ink if side<0 else lip)


def cable(x,y,u,v,d,sag,t=.022,n=7,c=ink):
    def knot(i):
        f=i/n
        return x+(u-x)*f,y+(v-y)*f-sag*4*f*(1-f)
    for i in range(n):
        stripe(*knot(i),*knot(i+1),d,t,c)


def signal(x,y,d):
    # The actual glass is lit per player in render.cpp.
    box(x,y-.275,d,.34,.153,.34,iron)
    box(x,y-.125,d,.204,.237,.204,ink)
    box(x,y+.10,d,.404,.103,.398,soot)
    box(x,y+.20,d,.18,.053,.16,lip)


def end(name,bounds=None,light=None):
    if light:signal(*light)
    finish(name)
    o=bpy.data.objects[name]
    o.asset_data.tags.new('Crossings')
    o["dc_details"]=json.dumps(dict(floor=bounds or [],lamp=light))


def planks(n,length,u,front,top,palette):
    # Continuous sill. Only the timber tops are visible between the kerbs.
    step=length/n
    box(0,.01,front-(n-1)*step*.5,u,top-.028,length,soot)
    for i in range(n):
        z=front-i*step
        a,b=z-step*.486,z+step*.486
        polygon([(-u/2,top,b),(u/2,top,b),(u/2,top,a),(-u/2,top,a)],palette[i%len(palette)])


def rail():
    start()
    # Semaphore mast and a dropped crossing sign. A second striped arm
    # is stuck half way up. The sleepers and rails continue underfoot.
    box(-2.72,-.12,0,.39,6.05,.41,iron)
    box(-2.72,-.12,0,.68,.83,.68,iron2)
    box(-2.72,5.25,0,.79,.69,.58,soot)
    box(-2.72,5.90,0,.96,.14,.77,lip)
    for h in [1.03,1.32,3.89,4.78]:
        box(-2.72,h,0,.438,.134,.45,dust if h<2 else oxide)
    for s in both:
        disc(-2.72,5.57,.30*s,.234,rose,1,10)
        panel(-2.89,1.54,s*.22,.045,2.18,grey)
    spar(-2.59,5.49,-.06,6.18,0,.387,.197,red)
    for x in [-1.11,-.49]:
        spar(x,5.974+(x+.8)*.273,x+.2,6.03+(x+.8)*.273,0,.393,.216,cream)
    for side in both:
        spar(-3.82,3.17-side*.616,-1.62,3.17+side*.616,.31*side,.277,.132,ink)
        for s in both:
            d=.31*side+s*.07
            stripe(-3.76,3.17-side*.585,-1.68,3.17+side*.585,d,.192,cream)
            for e in both:
                u=-2.72+e*.806
                stripe(u,3.17+side*e*.452,u+.118,3.17+side*(e*.452+.066),d+s*.011,.201,red)
    box(2.65,-.09,0,.62,1.74,.707,oxide)
    box(2.65,.12,0,.66,.647,.75,iron)
    box(2.65,1.55,0,.71,.125,.88,ink)
    spar(2.65,.98,1.12,5.89,.48,.24,.198,chalk)
    for i in range(5):
        x=2.52-i*.299
        y=1.4+i*.959
        spar(x,y,x-.138,y+.442,.48,.251,.207,red)
    for s in both:
        disc(2.65,1.26,.48*s,.255,ink,1,8)
        disc(2.65,1.26,.59*s,.135,dust,1,8)
    for i in range(11):
        box(0,.012,-3.55+i*.643,2.57,.048,.227,tar)
    for side in both:
        # Recess the web at both ends of the wider rail head.
        box(side*.764,.05,-.339,.117,.064,7.334,lip)
        box(side*.764,.105,-.339,.142,.019,7.35,grey)
    end("pine-rail",[[-2.72,0,.5,.54,6.04],[2.65,.16,.681,.99,1.75]],(2.65,1.91,0))


def flood():
    start()
    # Concrete cheeks, raised stop logs, a huge rust-red valve wheel.
    for s in both:
        x=3.16*s
        box(x,-.15,0,1.47,4.99,1.77,"65565a",iron)
        box(x,-.15,0,1.666,1.46,2.03,iron)
        box(x,4.48,0,1.67,.37,2.17,ink)
        box(x,4.82,0,1.72,.238,2.22,"8e8273")
        box(x*.828,1.305,0,.173,3.17,2.01,ink)
        box(x*1.168,1.308,0,.146,3.13,1.893,lip)
        for f in both:
            panel(x,1.42,.906*f,.57,2.732,soot)
            for j in range(4):
                y=1.62+j*.608
                stripe(x-.245,y-s*.112,x+.245,y+s*.112,.919*f,.23,straw)
            panel(x-.432*s,.167,1.029*f,.092,1.035,teal)
    box(0,3.273,0,5.18,1.567,.572,teal)
    for j in range(4):
        box(0,3.29+.369*j,0,5.18,.113,.698,patina)
    box(0,4.77,0,5.347,.431,.876,iron2)
    for x in [-1.18,1.18]:
        spar(x,5.17,0,6.17,0,.197,.281,oxide)
    box(0,4.793,0,.42,1.467,.557,iron)
    ring(0,6.15,0,1.638,.247,.312,red,16)
    for i in range(4):
        u,v=1.492*cos(pi*i/4),1.492*sin(pi*i/4)
        spar(-u,6.15-v,u,6.15+v,0,.103,.134,oxide)
    box(0,5.849,0,.589,.597,.571,oxide)
    for s in both:
        disc(0,6.15,s*.294,.208,straw,1,8)
        panel(0,4.927,s*.447,2.7,.053,bone)
    end("flood-wheel",[[3.16*s,0,1.56,1.95,5.06] for s in both]+[[0,0,4.87,.65,1.94,3.27]],
        (3.14,5.305,.31))


def lifebelt(x,y,d,r):
    ring(x,y,d,r,r*.34,.144,[cream,red,red],12)


def ferry():
    start()
    # Quayside swing davit with a wire rope, a bell and a ship's hook.
    for s in both:
        x=s*2.49
        box(x,-.12,0,.59,1.243,.712,patina)
        box(x,.71,0,.771,.345,.852,ink)
        box(x,.876,0,.787,.075,.868,dust)
        box(x,.12,0,.609,.203,.751,iron2)
    box(-2.49,1.06,0,.44,4.478,.499,teal)
    box(-2.49,5.35,0,.54,.43,.58,iron)
    spar(-2.49,4.18,.38,5.246,0,.344,.346,straw)
    spar(-2.49,2.952,-.597,4.946,0,.151,.21,teal)
    spar(-2.49,5.587,.256,5.354,0,.065,.078,ink)
    ring(.399,5.259,0,.278,.152,.387,oxide,8)
    box(.385,3.932,0,.04,1.328,.052,soot)
    box(.385,3.805,0,.104,.263,.126,oxide)
    ring(.251,3.68,0,.171,.063,.066,dust,8,pi*.89,2.52*pi)
    for s in both:
        if s>0:lifebelt(-2.49,1.984,s*.362,.632)
        panel(-2.49,4.771,.261*s,.119,.464,bone)
        box(s*2.49,.05,-1.88,.328,.733,.475,tar)
        box(s*2.49,.525,-.91,.079,.08,2,dock)
        ring(s*2.49,.49,-2.171,.432,.189,.178,soot,10)
    # Strip of a transfer bridge. Break up the highlights at board ends.
    planks(10,4.71,4.66,1.333,.094,[worn,iron2,timber,tar])
    for s in both:
        box(s*1.896,.083,-.726,.121,.054,4.76,teal)
        box(s*2.249,.081,-.728,.122,.093,4.763,dock)
    end("east-davit",[[s*2.49,0,.68,.84,5.68 if s<0 else 1.494] for s in both]+
        [[s*2.49,-1.32,.38,1.94,.77] for s in both],(2.49,1.38,0))


def road():
    start()
    # A tilted wind pump above a broken split-rail fence. The only intact
    # rail spans the road overhead and carries the paired switch badge.
    for s in both:
        box(s*2.527,-.12,0,.337,4.22,.328,timber)
        box(s*2.527,.054,0,.438,.668,.44,iron)
        box(s*2.527,3.45,0,.434,.208,.434,grey)
        box(s*4.821,-.121,0,.236,1.934,.23,worn)
        for j in range(3):
            spar(s*2.55,.47+j*.49,s*4.814,.29+j*.514,.18,.19,.087,[oak,worn,dust][j])
        spar(s*2.6,.397,s*4.753,1.475,-.189,.132,.095,oak)
        spar(s*2.512,2.815,s*1.55,3.857,0,.153,.194,worn)
    box(0,3.836,0,5.842,.302,.295,oak)
    for d in both:
        x=-3.72+d*.781
        spar(x,0,-3.72+d*.14,6.06,0,.167,.26,iron)
    for i in range(4):
        w=.734-.125*i
        spar(-3.72-(-1)**i*w,.397+1.17*i,-3.72+(-1)**i*(w-.114),1.573+1.17*i,0,.101,.178,lip)
    box(-3.72,5.62,0,.635,.891,.828,oxide)
    for i in range(12):
        angle=.09+i*pi/6
        def p(r,w):
            return (-3.72+r*cos(angle)-w*sin(angle),6.145+r*sin(angle)+w*cos(angle))
        if i==7:continue
        ext=1.132 if i==2 else 1.939
        spar(-3.72,6.145,*p(ext-.148,0),.48,.062,.074,ink)
        prism([p(.719,-.082),p(ext,-.278),p(ext,.257),p(.695,.078)],.539,.055,[grey,timber,dust,oxide][i%4])
        if i%3==0:
            shape([p(ext-.25,-.255),p(ext-.097,-.262),p(ext-.097,.225),p(ext-.25,.204)],.58,cream)
    ring(-3.72,6.145,.445,1.573,.068,.094,ink,12)
    disc(-3.72,6.145,.61,.341,ink,1,10)
    disc(-3.72,6.145,.63,.19,red,1,9)
    cable(-2.474,3.54,2.49,3.68,-.093,.399,.047)
    end("farm-crossing",[[s*3.624,0,2.584,.441,1.685] for s in both]+
        [[s*2.527,0,.368,.39,2.37,1.685] for s in both]+
        [[-3.72,0,1.239,.296,3.987,1.685],[0,0,4.8,.32,.308,3.837]],(2.527,4.372,0))


def dredge():
    start()
    # A long lattice boom, bent outriggers and a clamshell bucket left
    # hanging with its lower teeth above a person's head.
    box(-2.95,-.15,0,1.721,1.162,2.14,ink)
    box(-2.95,.86,0,1.558,.284,1.976,iron)
    box(-3.069,1.12,0,1.325,1.918,1.829,oxide)
    box(-3.18,2.99,0,1.761,.249,2.156,tar)
    for side in both:
        panel(-3.077,1.83,.937*side,1.003,.881,soot)
        panel(-3.077,1.921,.949*side,.913,.733,patina)
        panel(-2.97,1.894,.959*side,.055,.762,iron)
        stripe(-3.473,2.421,-2.695,2.306,.966*side,.033,jade)
    spar(-3.495,3.2,-2.944,4.766,0,.16,.287,iron)
    spar(-2.517,3.21,-2.944,4.766,0,.14,.21,iron)
    spar(-2.944,4.766,2.094,8.304,0,.067,.071,ink)
    def knot(i,h):
        return (-2.51+.577*i-.48*h,1.829+.788*i+.29*h)
    for side in both:
        spar(*knot(0,side),*knot(8,side),0,.141,.486,straw if side==1 else oxide)
    for i in range(8):
        spar(*knot(i,(-1)**i),*knot(i+1,(-1)**(i+1)),0,.097,.167,grey)
    box(2.096,7.879,0,.845,.645,.642,iron2)
    box(2.096,8.498,0,.829,.096,.626,red)
    for side in both:
        x=2.096+side*.218
        box(x,5.106,0,.04,2.991,.049,ink)
        spar(x,5.185,x+side*.767,4.213,0,.125,.173,oxide)
        # Bucket halves at slightly different pitches.
        u=2.096+.06*side
        p=[(u,3.433),(u+side*.796,3.574),(u+side*1.11,4.235),(u+.31*side,4.445)]
        prism(p[::side],0,.764,brass if side==1 else worn,iron)
        for j in range(3):
            box(u+side*(.118+.218*j),3.227+j*.047,0,.154,.368,.436,iron)
    box(2.096,4.38,0,.739,.802,.49,ink)
    disc(2.096,4.785,.284,.215,straw,1,9)
    # A low mooring with the same plate as the cab.
    box(2.76,-.16,0,.498,1.847,.591,patina)
    box(2.76,1.42,0,.581,.29,.68,oxide)
    for i in range(3):
        box(2.76,.22+.169*i,0,.526,.083,.618,worn)
    end("dredge",[[2.76,0,.54,.65,2.142],[-2.95,0,1.721,2.083,3.14]],(2.76,1.979,0))


def skiff():
    start()
    for s in both:
        box(s*2.804,-.18,0,.389,5.585,.397,oak)
        for j in range(3):
            box(s*2.804,1.481+j*.123,0,.419,.082,.43,dust)
        spar(s*2.804,3.084,s*1.893,4.246,0,.181,.184,timber)
        box(s*2.804,4.854,0,.455,.384,.445,iron)
        lifebelt(s*2.804,2.509,.263,.48)
    box(0,3.91,0,6.181,.293,.287,timber)
    # Lifted punt with a warped gunwale, rails and a little signal flag.
    for s in both:
        hull=[(-2.418,5.277,s*.47),(-1.615,4.561,s*.327),(1.552,4.561,s*.327),
              (2.387,5.277,s*.47),(1.234,5.092,s*.722),(-1.23,5.092,s*.722)]
        polygon(hull[::s],teal)
        for u,v in [(0,5),(4,3),(5,4)]:
            a,b=hull[u],hull[v]
            polygon([a,b,(b[0],b[1]+.106,b[2]),(a[0],a[1]+.106,a[2])][::s],dust)
        stripe(-1.545,4.692,1.545,4.692,s*.53,.061,ink)
        box(s*1.21,4.166,s*.612,.121,1.134,.084,tar)
        box(s*1.21,4.167,0,.127,.417,1.379,timber)
        spar(s*2.571,4.132,s*.85,6.505,-.12,.09,.094,dust)
        spar(s*1.264,5.948,s*.72,6.682,-.12,.28,.101,oxide)
    box(0,4.494,0,3.31,.109,.687,tar)
    box(0,4.699,0,.161,.444,1.318,timber)
    box(-2.804,5.291,0,.067,1.558,.068,ink)
    shape([(-2.776,6.816),(-3.703,6.593),(-4.162,6.658),(-3.774,6.279),
           (-4.092,6.128),(-3.377,6.117),(-2.776,6.324)],.013,wine)
    stripe(-2.8,6.67,-3.74,6.414,.02,.092,cream)
    # Boards follow the existing deck and meet it at the low-water step.
    planks(8,3.168,4.944,.677,.119,[worn,oak,timber])
    for s in both:
        box(s*2.428,.1,-.655,.127,.107,3.19,tar)
    end("reed-punt",[[s*2.804,0,.419,.481,5.45] for s in both]+
        [[0,0,5.302,.395,.454,3.807]],(2.804,5.645,0))


def culvert():
    start()
    # Half-buried concrete headwall. The curved approach is wide in
    # both directions. There is no invisible wall inside the tunnel.
    for s in both:
        x=2.762*s
        box(x,-.116,0,.684,1.547,3.232,iron)
        box(x*1.31,-.116,.315,1.153,2.701,2.342,"555366",iron)
        box(x*1.31,2.543,.315,1.262,.278,2.473,lip)
        for f in both:
            box(x,0,1.551*f,.714,1.427,.362,grey)
            box(x*.909,.123,1.79*f,.11,1.216,.127,oxide)
    ring(0,1.408,0,3.087,.652,3.216,dock,12,0,pi)
    for s in both:
        ring(0,1.408,1.509*s,3.183,.741,.439,[grey,"57525e","878080","57525e"],12,0,pi)
        for j in range(12):
            a,b=pi*j/12,pi*(j+1)/12
            stripe(2.547*cos(a),1.408+2.547*sin(a),2.547*cos(b),1.408+2.547*sin(b),1.754*s,.151,oxide)
        box(0,3.894,1.791*s,.447,.636,.124,ink)
        panel(0,4.166,1.866*s,.247,.114,bone)
    # The high-water ladder and a submerged depth gauge read in profile.
    for side in both:
        box(3.616+.32*side,-.1,1.657,.083,3.491,.095,oxide)
        box(3.616+.32*side,2.851,1.467,.077,.129,.446,oxide)
    for i in range(8):
        box(3.616,.24+i*.378,1.661,.708,.076,.108,dust)
    box(-3.671,.087,1.508,.499,2.305,.066,cream)
    for j in range(12):
        panel(-3.522-j%2*.073,.149+j*.186,1.561,.173+j%2*.149,.088,red if j%3==0 else ink)
    for i in range(3):
        box(0,.012,-.587+i*.401,4.743,.039,.087,iron2)
    end("east-sluice",[[s*2.79,0,.697,3.267,2.748] for s in both]+
        [[s*3.638,.31,1.18,2.471,2.78] for s in both]+
        [[0,0,3.153,3.21,.603,3.837]],(-3.616,3.054,.9))


def pyre():
    start()
    # A breach in a burnt palisade, fragments of a votive wheel and
    # charred stakes. Lean the broken staves away from the usable gap.
    for s in both:
        x=1.959*s
        box(x,-.128,0,.429,2.99,.476,tar)
        for j in range(3):
            spar(s*1.94,.473+j*.68,s*6.25,.312+j*.72,-.227,.158,.12,timber)
        for j in range(7):
            h=(1.437+.67*abs(sin(j*1.443+.91*s))+.354*j%1)
            x=s*(2.217+j*.637)
            u=x+s*(.095+.192*cos(j*9.28))
            p=[(x-.281,-.17),(x+.278,-.173),(u+.267,h-.267),(u+.035,h),(u-.254,h-.392)]
            # The leaning staves overlap. Seat alternate boards forward
            # and keep the painted grain just above its own stave.
            d=.012*(j%2)
            prism(p,d,.158,[soot,timber,tar,iron2][j%4])
            stripe(x,.31,u,h*.784,d+.087,.045,oak)
        spar(1.965*s,1.436,s*2.39,4.98 if s>0 else 3.728,0,.17,.186,soot)
    # A blackened wheel with long bound limbs, recognisable against the sky.
    ring(2.367,4.741,.176,1.432,.172,.223,[tar,soot,oak],11,-.397,5.168)
    for i in range(9):
        a=i*.628-.121
        x,y=2.367+cos(a)*(1.662+.285*sin(i)),4.741+sin(a)*(1.662+.285*sin(i))
        spar(2.367,4.741,x,y,.247,.09,.115,soot)
        stripe(2.367+.74*cos(a),4.741+.74*sin(a),2.367+1.173*cos(a),4.741+1.173*sin(a),
               .312,.046,ember if i%2 else red)
    disc(2.367,4.741,.321,.294,oxide,1,9)
    disc(2.367,4.741,.336,.136,ember,1,8)
    for x in (-2.434,2.194):
        for j in range(3):
            y=.361+j*.174
            spar(x-.46,y,x+.484,y+.058,.21,.112,.225,timber)
            stripe(x-.287,y-.023,x+.377,y+.037,.345,.043,ember)
    cable(-2.223,3.556,2.274,4.145,0,.741,.043)
    for x,y in [(-1.611,3.312),(-1.181,3.16),(1.659,3.718)]:
        box(x,y-.875,0,.03,.94,.044,ink)
        shape([(x-.091,y-.884),(x,y-1.078),(x+.091,y-.884),(x,y-.707)],.033,wine)
        stripe(x,y-.798,x,y-.933,.044,.032,flame)
    end("pyre-gap",[[s*3.99,0,4.479,.531,2.443] for s in both],(-1.948,3.101,.053))



def rail_bed():
    start()
    # A buried branch line beyond the signal. It disappears under a slide.
    for j in range(10):
        top=.043+.004*j
        box(0,.002,-4.193-j*.643,2.506,top,.213,timber if j%2 else tar)
    for s in both:
        box(.764*s,.028,-6.64,.117,.082,6.207,lip)
        box(.764*s,.105,-6.632,.135,.019,6.188,grey)
        # Terminate the rail on a rotten bumper in the cut.
        box(.764*s,.06,-8.74,.193,1.034,.34,iron)
        box(.764*s,.83,-8.41,.402,.278,.462,ink)
    box(0,.638,-8.76,2.251,.436,.311,oxide)
    for s in both:
        panel(.615*s,.682,-8.589,.474,.253,cream)
    end("rail-bed",[[0,-8.68,2.23,.76,1.091]])


def crumbling(x,side,length,h,d,depth,colour,n=4):
    # Staggered pour lines. Bottom keys disappear below the soil.
    w=length/n
    for j in range(n):
        u=x+side*(j+.5)*w
        H=h*(1-.171*j)
        # Meet at the underside of the cap without overlapping the ends.
        cap=H-.054
        box(u,-.21,d,w,cap+.21,depth,colour,iron)
        box(u,cap,d,w,.124,depth+.086,lip)
        for f in both:
            face=d+f*(depth*.5+.015)
            panel(u-.322*w,.04,face,.085,H*.873,ink)
            if j!=n-1:
                stripe(u-w*.366,H*.697,u+w*.353,H*.646,face+f*.006,.039,tar)
        if j==n-1:
            spar(u-.311,H-.016,u-.238,H+.277,d,.037,.042,oxide)
            spar(u+.073,H-.016,u+.063,H+.21,d,.043,.034,iron)


def sluice_banks():
    start()
    for side in both:
        crumbling(4.217*side,side,3.542,2.41,.42,1.045,"4b494e",3)
        # Black service tubes across the headwall, cut off short in the earth.
        for h,c in ((.626,patina),(.975,oxide)):
            box(5.994*side,h,1.029,3.766,.259,.277,c)
            for x in (4.33,5.11,6.87,7.701):
                box(x*side,h-.053,1.038,.119,.349,.339,iron)
        # Both pipes terminate in one riser.
        box(7.804*side,-.165,1.052,.289,1.352,.291,tar)
    end("sluice-banks",[[5.977*s,.547,3.66,1.25,1.991] for s in both])


def flood_sills():
    start()
    for side in both:
        # A missing bay on the east side keeps the old towpath clear.
        crumbling(3.893*side,side,4.178 if side>0 else 1.56,3.742,0,1.695,"514551",4 if side>0 else 2)
        span=2.179 if side>0 else 1.429
        for k in range(3):
            box((3.955+k*span*.5)*side,2.476,.778,.084,1.928,.096,oxide)
        for h in (3.933,4.333):
            box((3.955+span*.5)*side,h,.778,span+.081,.083,.111,brass if h>4 else iron)
        box(1.282*side,-.12,-1.721,.213,.253,5.518,iron)
    end("flood-sills",[[-4.666,0,1.559,1.772,3.487],[4.934,0,2.082,1.772,3.487],
                       [7.018,0,2.087,1.772,2.194]])


def ballast():
    start()
    for j in range(3):
        box(-3.163,-.104+j*.354,0,2.017,.345,2.255,iron if j==1 else tar)
        for i in range(4):
            box(-4.195,.011+j*.349,.789-i*.542,.12,.166,.205,soot)
    for f in both:
        box(-3.186,.046,f*1.115,2.209,.36,.292,dock)
        for j in range(7):
            panel(-4.101+j*.294,.068,1.269*f,.234,.293,ink)
            disc(-4.101+j*.294,.213,1.284*f,.076,lip,1,6)
        box(-4.161,.125,.493*f,.084,1.746,.108,brass)
    for j in range(5):
        box(-4.181,.301+j*.289,0,.094,.103,1.045,brass)
    end("dredge-base",[[-3.137,0,2.138,2.486,1.04]])


def mooring():
    start()
    # Match the angle and spacing of the deck that runs toward the far bank.
    for s in both:
        for i in range(2):
            d=-3.337-i*1.848
            box(s*1.39,-.17,d,.273,1.305,.293,timber)
            box(s*1.39,.896,d,.327,.109,.353,chalk)
            box(s*1.39,.136,d,.302,.255,.336,soot)
        for j in range(6):
            d=-3.337-j*.308
            h=.765-.293*sin(j*pi/6)
            y=.765-.293*sin((j+1)*pi/6)
            polygon([(s*1.39,h,d),(s*1.39,y,d-.308),
                     (s*1.39,y+.053,d-.308),(s*1.39,h+.053,d)],worn)
    planks(11,3.366,2.623,-2.489,.109,[tar,worn,timber,oak])
    end("reed-mooring",[[s*1.39,-3.337-j*1.848,.32,.329,1.14] for s in both for j in range(2)])


def landing():
    start()
    # The pad is the playable part. It sits below the rollers and between
    # the chevrons. Everything vertical is against the back wall of the works.
    box(0,-.04,-.131,2.709,.087,2.643,iron,ink)
    for j in range(11):
        box(-1.119+j*.225,.039,-.011,.217,.026,2.267,[dock,iron,iron,iron2][j%4])
    for s in both:
        box(s*1.256,.054,0,.116,.037,2.365,brass)
        box(s*1.348,.028,-1.52,.249,3.526,.198,iron2)
        box(s*1.345,.062,-1.405,.141,3.393,.074,lip)
        box(s*1.356,.074,-1.373,.061,3.371,.046,soot)
        box(s*1.342,.01,-1.394,.322,.524,.233,patina)
        for j in range(5):
            stripe(s*1.268,.747+j*.364,s*1.422,.589+j*.364,-1.335,.106,straw)
        box(s*1.431,1.373,-1.369,.063,.333,.053,oxide)
    box(0,.051,-1.584,2.47,2.992,.087,"11141e")
    # Inner lattice. The shutter in front travels in simulation time.
    for i in range(9):
        x=-1.133+i*.288
        stripe(x,.096,x,2.968,-1.513,.064,iron)
    for y in (.371,1.639):
        stripe(-1.21,y,1.22,y,-1.52,.125,iron2)
        for s in both:
            stripe(0,y,s*1.22,y+1.294,-1.477,.064,dock)
    box(0,2.839,-1.476,3.126,.676,.268,patina)
    box(0,3.491,-1.422,3.184,.146,.342,tar)
    box(0,2.896,-1.31,2.905,.112,.129,iron2)
    # Old bell housing and a dark oval glass with a vertical seam.
    for j in range(8):
        panel(-1.292+j*.132,3.067,-1.329,.067,.307,ink)
    box(.859,3.063,-1.296,.647,.318,.136,ink)
    panel(.858,3.117,-1.212,.546,.217,teal)
    box(-.065,3.058,-1.288,.421,.375,.173,iron)
    disc(-.065,3.25,-1.189,.147,brass,1,12)
    disc(-.065,3.25,-1.179,.073,ink,1,9)
    for j in range(8):
        u=-1.142+j*.303
        polygon([(u,.072,.984),(u+.141,.072,.984),(u+.241,.072,1.135),(u+.10,.072,1.135)],dust)
    end("night-cage")


def floor_seal():
    start()
    def edge(i):
        i%=39
        a=tau*i/39
        def pt(r):
            return (r*cos(a),.013,r*sin(a))
        return pt(.879),pt(.912 if i%2 else .921)
    # A wax outline and seven circles, like the holes on the spool.
    for i in range(39):
        if i in (4,12,13,31):continue
        inner,outer=edge(i)
        next_inner,next_outer=edge(i+1)
        polygon([inner,outer,next_outer,next_inner],worn if i%4 else dust)
    for i in range(7):
        a=-pi/2+i*tau/7
        x,d=.665*cos(a),.665*sin(a)
        for k,r in enumerate((.126,.079)):
            polygon([(x+r*cos(j*pi/5),.014+k*.006,d+r*sin(j*pi/5)) for j in range(9,-1,-1)],
                    [oxide,ink][k])
        box(x,.001,d,.092,.039+(i%3)*.016,.093,tar)
        box(x,.026+(i%3)*.016,d,.056,.042,.05,dust)
    for side in both:
        box(side*.179,.003,0,.208,.037,.385,ink)
        box(side*.176,.039,0,.144,.022,.284,oxide)
    box(0,.031,0,.411,.041,.129,soot)
    end("wax-circle")


def shrine():
    start()
    # A wall-mounted tape transport under the relay screen.
    box(0,.052,0,1.561,1.468,.165,iron)
    box(0,.087,.071,1.474,1.362,.173,iron2)
    for s in both:
        box(s*.341,.787,.159,.654,.633,.066,tar)
        disc(s*.341,1.095,.201,.275,grey,1,14)
        disc(s*.341,1.095,.212,.231,ink,1,14)
        disc(s*.341,1.095,.222,.149,oxide,1,14)
        for i in range(7):
            a=tau*i/7
            disc(s*.341+.088*cos(a),1.095+.088*sin(a),.236,.033,ink,1,6)
    for i in range(6):
        box(-.539+i*.219,.516,.194,.187,.166,.079,dust if i<5 else red)
    for i in range(12):
        panel(-.61+i*.108,.177,.171,.062,.215,ink)
    stripe(-.602,.968,-.106,.757,.242,.015,red)
    stripe(.601,.968,.111,.757,.242,.015,red)
    end("tape-offering")


def create():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for recipe in (rail,flood,ferry,road,dredge,skiff,culvert,pyre,
                   rail_bed,flood_sills,sluice_banks,ballast,mooring,landing,floor_seal,shrine):
        recipe()
    scene=bpy.context.scene
    scene.name="Crossings"
    arrange([[obj] for obj in scene.objects],gap=1,direction=(-.24,1,-.43),wall=True)
    save_library(library)


if __name__=="__main__":
    if "--create" in args:
        if library.exists() and "--replace" not in args: raise FileExistsError(library)
        create()
    if "--export" in args:
        if not bpy.data.filepath: raise ValueError("Open the crossing kit to export")
        save_data(export,lambda obj:json.loads(obj["dc_details"]))
