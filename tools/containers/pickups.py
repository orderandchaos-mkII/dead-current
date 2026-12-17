"""Near and distant pickup meshes for raids.

Use continuous sections for windings, caps and printed details that
break apart during decimation. The original Blender object supplies the
footprint, orientation and scale, and is unchanged in the icon studio.
"""
from math import pi, sin, cos, asin
from functools import partial
import numpy as np
from forms import Shape, arc, outline, ink, night, slate, brass, cream, steel, snow, tan, red, rose


def settle(points):
    """Rest the torch or loose spool on two supports along its length."""
    # Find the ground tangent from the low end to the opposite edge.
    # Work in metres so the rotation stays rigid for any aspect ratio.
    x,y=points[:,:2].T
    i=y.argmin()
    side=np.sign(x[i])
    run=(x[i]-x)*side
    valid=run>1.e-6
    if not valid.any():return
    slope=side*((y[valid]-y[i])/run[valid]).min()
    points[:,:2]=points[:,:2] @ np.array([[1,slope],[-slope,1]])/(1+slope*slope)**.5
    x-=(x.max()+x.min())/2
    y-=y.min()


def anchor(key,points,faces,unit):
    """Seat small appliqués on the evaluated, scaled Blender mesh."""
    if key not in {'Water','Amber','Motor','Idol','LumenShard','VesperLace'}:
        return
    from mathutils import Vector
    from mathutils.bvhtree import BVHTree

    # Use the same lattice as the raid so a subpixel contact survives
    # packing. Only surfaces without any existing contact need adjusting.
    grid=np.rint(points*unit)
    tris=np.asarray(faces)
    a,b,c=grid[tris].transpose(1,0,2)
    tris=tris[np.any(np.cross(b-a,c-a),axis=1)]
    if not len(tris):return
    def tree(t):
        return BVHTree.FromPolygons(grid.tolist(),t.tolist(),all_triangles=True)
    parent=list(range(len(points)))
    def root(i):
        while parent[i]!=i:
            parent[i]=parent[parent[i]]
            i=parent[i]
        return i
    for a,b,c in tris:
        parent[root(a)]=root(b)
        parent[root(c)]=root(b)
    all_faces=tree(tris)
    for i,j in all_faces.overlap(all_faces):
        parent[root(tris[i,0])]=root(tris[j,0])
    islands={}
    for i,f in enumerate(tris):
        islands.setdefault(root(f[0]),[]).append(i)
    body=max(islands.values(),key=len)
    del islands[root(tris[body[0],0])]
    # Work outwards from the body so an eye is seated before its glint.
    # A shallow lip avoids coplanar faces on printed details.
    while islands:
        shell=tree(tris[body])
        best=None
        for group,indices in islands.items():
            for v in np.unique(tris[indices]):
                p,_,_,d=shell.find_nearest(grid[v])
                if best is None or d<best[0]:best=d,group,v,p
        d,group,v,p=best
        piece=islands.pop(group)
        if d:
            ids=np.unique(tris[piece])
            axis=(p-Vector(grid[v])).normalized()
            move=np.asarray(axis)
            points[ids]+=move*(max(0,d-2)/unit)
            points[v]=(np.asarray(p)+move*2)/unit
            grid[ids]=np.rint(points[ids]*unit)
        body.extend(piece)


def turn(m, x, z, sides, profile, hole=False, aspect=1, axis='y', glow=()):
    """Rows are height, diameter and the colour leading to the next row."""
    def edge(y, diameter):
        points=arc(x,y,z,diameter,aspect*diameter,sides)
        if axis=='z':return [(a,c,b) for a,b,c in points]
        if axis=='x':return [(b,a,c) for a,b,c in points]
        return points
    first=previous=edge(*profile[0][:2])
    for (_,_,colour),(y,d,_) in zip(profile,profile[1:]):
        row=edge(y,d)
        if colour in glow:
            for i in range(sides):
                m.face([previous[i-1],previous[i],row[i],row[i-1]],colour,1)
        else:m.join(previous,row,colour)
        previous=row
    if hole:
        m.join(previous,first,profile[-1][2])
    else:
        m.face(first[::-1],profile[0][2],1 if profile[0][2] in glow else 13)
        m.face(previous,profile[-1][2],1 if profile[-1][2] in glow else 13)


def tape(m,detail):
    # Outer winding, black adhesive and a raspberry cardboard tube.
    profile=[(0,.83,steel),(.09,.91,'97a4b5')]
    if detail:
        for i in range(1,4):
            y=i*.23
            profile.extend([(y-.03,.91,steel),(y,.894,steel),(y+.03,.91,'97a4b5')])
    profile.extend([(.92,.91,steel),(1,.83,'a6b0bd'),(1,.60,slate),
                    (.932,.5,'ba2949'),(.90,.396,'9c203f'),(.046,.396,steel)])
    turn(m,-.038,-.028,16 if detail else 8,profile,True)
    # Keep a loose tab attached to the leading edge of the outer roll.
    tab=[(.058,.76,.413),(.319,.76,.387),(.50,.587,.5),(.412,.225,.456),(.07,.287,.413)]
    m.face(tab,'b0baca')
    m.face([tab[0],tab[1],(.226,.795,.30),(.053,.801,.391)],steel)
    # The folded crease shares an edge with the tab.
    m.face([tab[1],(.349,.732,.414),(.415,.254,.462),tab[3]],snow)


def cable(m,detail):
    profile=[(.05,.84,'921b3a'),(.173,.96,'fd353f')]
    if detail:
        profile.extend([(.30,.96,'bf2634'),(.343,.887,'981932'),(.413,.96,'ef2c45'),
                        (.57,.96,'a3243a'),(.643,.89,'881f3a'),(.70,.96,'ed2849')])
    profile.extend([(.873,.96,'dd2543'),(.96,.853,red),(.96,.574,'bc1541'),
                    (.8,.484,'971938'),(.13,.484,'c32136'),(.05,.573,'971430')])
    turn(m,0,-.09,18 if detail else 8,profile,True,.80)
    if detail:
        for j in range(3):
            a=j*pi*2/3
            def p(r,y,u):
                return (r*cos(a)-u*sin(a),y,-.09+.8*(r*sin(a)+u*cos(a)))
            m.face([p(.226,1,-.041),p(.451,1,-.041),p(.451,1,.041),p(.226,1,.041)],tan)
            m.face([p(.226,.036,-.041),p(.451,.036,-.041),p(.451,.036,.041),p(.226,.036,.041)],ink)
            for r in (.226,.451):
                m.face([p(r,.036,-.041),p(r,1,-.041),p(r,1,.041),p(r,.036,.041)],ink)
    m.pipe((-.221,.47,.20),(.068,.233,.409),.048,'ee243c',5 if detail else 4)
    m.pipe((.068,.251,.366),(.068,.211,.444),.053,ink,5 if detail else 4)
    if detail:
        for j in range(-2,3):
            m.pipe((.068+j*.016,.218,.435),(.068+j*.026,.202,.50),.007,brass,3)


def coil(m,detail):
    profile=[(0,1,'37364d'),(.09,1,'aaaab9'),(.132,.977,'767d93'),(.134,.79,'bb6f39')]
    if detail:
        for j in range(10):
            y=.142+j*.067
            profile.extend([(y,.787,brass if j%3==0 else 'c87743'),(y+.026,.824,'80452d')])
    else:
        profile.extend([(.432,.81,brass),(.519,.81,'b66a3f')])
    profile.extend([(.838,.79,'473340'),(.839,1,night),(.939,1,'c3bfbb'),
                    (.975,.47,brass),(1,.35,ink)])
    turn(m,0,0,10 if detail else 8,profile)
    if detail:
        for x in (-.29,.29):
            m.disc(x,.121,.377,.112,.167,.113,brass,6)


def dressing(m,detail):
    sides=16 if detail else 8
    turn(m,-.166,-.018,sides,
         [(0,.65,'d5b78c'),(.084,.65,cream),(.41,.65,'a42039'),(.48,.65,snow),
          (.926,.65,tan),(.936,.56,snow)],aspect=1.397)
    for i in range(4 if detail else 2):
        d=.523-i*(.119 if detail else .213)
        e=d-(.032 if detail else .055)
        m.join(arc(-.166,.936,-.018,d,d*1.397,sides),
               arc(-.166,.946,-.018,e,e*1.397,sides),'765339')
    m.disc(-.166,.926,-.018,.087,.05,.121,ink,9 if detail else 6)
    tab=[(.5,.234),(.421,.107),(.138,0),(-.117,.263),
         (-.132,.494),(.20,.378),(.446,.39)]
    badge(m,tab,.366,.409,snow)
    m.face([(x,y,.366) for x,y in tab[:1]+tab[:0:-1]],snow)
    m.face([(.085,.32,.415),(.387,.289,.415),(.381,.247,.409),(.084,.275,.409)],'a42039')


def circuit(m,detail):
    m.box(0,0,0,1,.26,1,'235c51',.036)
    m.face([(-.474,.264,.47),(.474,.264,.47),(.474,.264,-.47),(-.474,.264,-.47)],'289262')
    for i in range(8):
        x=-.352+i*.091
        m.face([(x,.264,.339),(x+.061,.264,.339),(x+.061,.278,.50),(x,.278,.50)],brass)
    for x,z,w,d in ((-.165,.081,.36,.47),(.246,-.24,.331,.164),(.225,.15,.187,.235)):
        m.box(x,.254,z,w,.34,d,'181a27',.021 if detail else 0)
        if detail:
            m.box(x,.582,z,w*.73,.10,d*.67,'353449')
            for sign in (-1,1):
                for j in range(4):
                    m.box(x+(j-1.5)*w*.24,.244,z+sign*.52*d,.022,.246,.076,'bad0da')
    for i in range(3):
        m.box(-.25+.093*i,.242,-.268,.071,.517,.104,red if i<2 else '4bced5')
    wire=((-.399,.237,-.083),(-.334,.909,-.136),(-.16,.979,-.219),(.036,.417,-.214))
    for a,b in zip(wire,wire[1:]):
        m.pipe(a,b,.016,red,4 if detail else 3)

def drum(size,opened):
    # Preserve the open mouth and the real hinge even in the last LOD.
    m=Shape(size,opened)
    rows=[(0,.925,night),(.124,.925,'254fa5'),(.419,.95,rose),(.522,.95,'254fa5'),
          (.825,.936,cream),(.886,.976,cream)]
    if opened:rows.extend([(.886,.831,night),(.12,.81,ink)])
    turn(m,0,0,9,rows,opened)
    if opened:m.face(arc(0,.12,0,.81,.81,9),ink)
    start=len(m.faces)
    m.disc(0,.877,0,.984,.11,.984,night,9)
    m.face(arc(0,.989,0,.833,.833,9),slate)
    m.swing(start,(0,.879,-.418),108)
    return m.faces


def badge(m,shape,base,top,colour,material=13):
    # Emboss the printed panel into its support. A detached flat decal
    # otherwise looks like a spike when the pickup turns edge-on.
    u=[(x,y,base) for x,y in shape]
    v=[(x,y,top) for x,y in shape]
    m.join(u,v,colour)
    m.face(v,colour,material)


def panel(m,x,y,w,h,base,top,c,r=0):
    shape=[(a,b) for a,_,b in outline(x,0,y,w,h,r)] if r else [
        (x-w/2,y-h/2),(x+w/2,y-h/2),(x+w/2,y+h/2),(x-w/2,y+h/2)]
    # A full back is only needed on a free-standing shell.
    if r:m.face([(a,b,base) for a,b in shape],c)
    badge(m,shape,base,top,c)


def stud(m,x,y,w,h,base,top,c,n,mat=13):
    badge(m,[(x+w*sin(i*2*pi/n),y+h*cos(i*2*pi/n)) for i in range(n)],base,top,c,mat)


def hazard(m,x,y,w,h,z,n=3):
    # Cast the stripes into one plate with a common, unbroken surface.
    panel(m,x,y,w,h,z-.04,z,'ffac20')
    for i in range(n):
        a=x+w*((i+.065)/n-.5)
        b=a+w*.42/n
        step=w*.44/n
        badge(m,[(a,y-h*.44),(b,y-h*.44),(b+step,y+h*.44),(a+step,y+h*.44)],z-.014,z+.011,ink)


def cassette(m,detail):
    panel(m,0,.5,1,1,-.5,.157,'353449',.064)
    panel(m,0,.591,.864,.609,.14,.217,'ffac20')
    panel(m,0,.59,.561,.317,.206,.271,'4a2944')
    panel(m,0,.59,.149,.217,.26,.318,'eee1c4')
    panel(m,0,.59,.074,.195,.308,.353,'fc2967')
    panel(m,0,.129,.613,.166,.142,.263,'778da0')
    for s in (-1,1):
        x=s*.191
        stud(m,x,.59,.077,.116,.259,.396,ink,10 if detail else 6)
        stud(m,x,.59,.044,.064,.381,.472,'807786',8 if detail else 4)
        if detail:
            stud(m,x,.59,.018,.028,.468,.5,'e5c989',6)
            stud(m,x,.129,.032,.051,.251,.282,ink,8)
            for y in (.082,.891):
                stud(m,s*.441,y,.025,.037,.146,.252,ink,6)
                stud(m,s*.441,y,.015,.024,.244,.279,'bad0da',5)
    hazard(m,.23,.817,.315,.096,.232)


def trauma(m,detail):
    panel(m,0,.423,.93,.821,-.5,-.125,'a42039',.087)
    panel(m,0,.424,.955,.848,-.222,.04,ink,.075)
    panel(m,0,.426,.913,.786,.014,.232,'f7343f',.075)
    if detail:
        panel(m,0,.48,.82,.551,.201,.293,'bc254c',.047)
        for i in range(12):
            x=(i-5.5)*.057
            m.face([(x-.017,.718,.293),(x+.017,.718,.293),
                    (x+.017,.73,.301),(x-.017,.73,.301)],'eee1c4')
        m.box(-.458,.318,.025,.077,.179,.269,'bad0da')
    z=.293 if detail else .232
    panel(m,0,.55,.274,.099,z-.012,z+.021,'fff2d9')
    panel(m,0,.55,.087,.303,z-.012,z+.026,'fff2d9')
    m.box(0,.151,.086,1,.146,.576,'383043')
    panel(m,.205,.22,.142,.128,.342,.427,'807786')
    panel(m,.205,.22,.1,.067,.41,.481,ink)
    if detail:
        panel(m,.205,.22,.071,.028,.464,.5,'eee1c4')
    for s in (-1,1):
        m.box(s*.172,.784,-.201,.067,.211,.117,'a42039')
    m.box(0,.933,-.201,.428,.067,.142,'a42039')


def spark(m,detail):
    panel(m,0,.46,1,.92,-.5,.103,'191224',.091)
    panel(m,0,.46,.951,.899,.073,.17,'bfada0',.09)
    panel(m,0,.46,.885,.816,.161,.248,'29395e',.085)
    if detail:
        for x in (-.34,.34):
            for y in (.149,.771):
                stud(m,x,y,.048,.046,.237,.279,'ffe9bd',7,1)
    for x in (-.25,0,.25):
        m.box(x,.897,-.109,.157,.097,.274,'c37248')
        if detail:
            m.box(x,.946,-.063,.147,.054,.233,'ffac20')
    # Inset lightning on a raised octagonal contact.
    stud(m,0,.458,.369,.345,.147,.36,'ffcd20',8,1)
    stud(m,0,.458,.326,.302,.343,.418,'383043',8)
    badge(m,[(-.16,.41),(.021,.41),(.129,.692),(-.022,.692)],.412,.478,'fff9af',1)
    badge(m,[(-.085,.221),(.159,.497),(-.018,.497)],.414,.492,'ffcd20',1)


def pouch(m,detail,key):
    cloth,fold,front={
        'Ration':('c3ac69','655034',.304),
        'Patch':('118b88','435977',.386),
        'Salts':('eee1c4','bfada0',.302)
    }[key]
    h=.916 if key=='Ration' else 1
    # Crimp both ends of one gusseted bag, leaving a flat printable face.
    def row(y,w,z,back,r):
        return outline(0,y*h,(z+back)*.5,w,z-back,r)
    waist=row(.49,.982,front,-.5,.071)
    body=[row(.14,.944,front,-.5,.064),row(.86,.944,front,-.5,.064)]
    if detail:
        body.insert(1,waist)
    bottom,top=row(0,1,.079,-.282,.026),row(1,1,.079,-.282,.026)
    if detail:
        body=[row(.089,1,.079,-.282,.026),*body,row(.911,1,.079,-.282,.026)]
    m.stack([bottom,*body,top],cloth)
    if detail:
        for y in (.041,.959):
            for x in range(-6,6):
                a=x*.073+.011
                m.face([(a,h*y,.079),(a+.048,h*y,.079),
                        (a+.048,h*y+.013,.088),(a,h*y+.013,.088)],'eee1c4')
    for side in (-1,1):
        for i in range(4 if detail else 3):
            y=.165+(.177 if detail else .253)*i
            # Two sides of a shallow fold share a ridge and return to the
            # front surface. The tips never project beyond the packet.
            p=(side*.402,y*h,front)
            q=(side*.314,(y+.093)*h,front+.022)
            r=(side*.386,(y+.066)*h,front)
            m.face([p,q,r],fold)
            if detail:
                m.face([r,q,(side*.296,(y+.128)*h,front)],'fff2d9')
    def mark(shape,z,c,base=front,mat=13):
        badge(m,shape,base-.01,z,c,mat)
    if key=='Patch':
        mark([(-.358,.145),(.358,.145),(.358,.855),(-.358,.855)],.417,'1fbead')
        for w,h in ((.49,.151),(.151,.49)):
            mark([(-w/2,.5-h/2),(w/2,.5-h/2),(w/2,.5+h/2),(-w/2,.5+h/2)],
                 .47 if w>h else .48,'eee1c4',.417)
    elif key=='Salts':
        mark([(-.39,.14),(.39,.14),(.39,.444),(-.39,.23)],.336,'ffcd20',mat=1)
        mark([(-.372,.187),(.372,.382),(.372,.416),(-.372,.221)],.355,'a85736',.336)
        drop=[(0,.824),(.142,.593),(.099,.513),(0,.474),(-.099,.513),(-.142,.593)]
        mark(drop,.433,'48bafd')
        if detail:
            mark([(-.05+.037*cos(i*pi/4),.579+.029*sin(i*pi/4)) for i in range(8)],
                 .469,'deffff',.433,1)
    else:
        for s in (-1,1):
            mark([(s*.38,.132),(s*.031,.222),(s*.332,.369)],.326,'747143')
        mark([(-.37,.338),(.377,.499),(.377,.657),(-.37,.496)],.361,'a38f55')
        mark([(-.35,.429),(.318,.573),(.318,.61),(-.35,.466)],.381,'eee1c4',.361)
        tab=[(.237,.733),(.376,.694),(.473,.96),(.335,1)]
        mark(tab,.422,'f86b1b',.045)
        m.face([(x,y,.035) for x,y in tab],'f86b1b')
        if detail:
            mark([(.293,.843),(.419,.808),(.436,.854),(.31,.889)],.456,'ffe9bd',.422,1)


def cell(m,detail):
    # Six emissive windows and six rails tile the same shell. A strip
    # tangent to an unrelated low-sided cylinder is visibly detached.
    def point(a,y,r):
        return (r*sin(a),y,r*cos(a)-.014)
    def ring(y,r,half):
        return [point(i*pi/3+d*half*pi/180,y,r) for i in range(6) for d in (-1,1)]
    base=ring(.216,.408,24)
    crown=ring(.716,.406,24)
    for i in range(0,12,2):
        j=(i+2)%12
        frame=[base[i],base[i+1],crown[i+1],crown[i]]
        inner=[point(i*pi/6+d*.116,y,.376) for y,ds in
               ((.281,(-1,1)),(.646,(1,-1))) for d in ds]
        for n in range(4):
            m.face([frame[n-1],frame[n],inner[n],inner[n-1]],'ffcd20',1)
        m.face(inner,'fff9af',1)
        rail=[base[i+1],base[j],crown[j],crown[i+1]]
        if detail:
            edge=[point((i+1)*pi/6+d*.099,y,.454) for y,ds in
                  ((.198,(-1,1)),(.748,(1,-1))) for d in ds]
            m.join(rail,edge,'675e72')
            rail=edge
        m.face(rail,'807786')
    if not detail:
        def rim(y,r):
            return [(x*1.117,y,z) for x,_,z in (point((2*i-1)*pi/6,y,r) for i in range(6))]
        def shoulder(inner,outer,c):
            for i in range(6):
                a,b=outer[i],outer[(i+1)%6]
                m.face([a,b,inner[2*i+1],inner[2*i]],c)
                m.face([inner[2*i-1],a,inner[2*i]],c)
        foot,lower=rim(0,.473),rim(.15,.493)
        upper,cap=rim(.808,.488),rim(.947,.474)
        tip=rim(1,.273)
        m.face(foot,'807786')
        m.join(foot,lower,'435977')
        shoulder(base,lower,'383043')
        shoulder(crown,upper,'383043')
        m.join(upper,cap,'778da0')
        m.join(cap,tip,'bad0da')
        m.face(tip,'c37248')
        return
    def rim(y,r):
        return ring(y,r,15)
    foot=rim(0,.443)
    m.face(foot,'807786')
    belt=rim(.051,.496)
    m.join(foot,belt,'bfada0')
    lower=rim(.148,.496)
    for i in range(12):
        if i not in (0,1,11):
            m.face([belt[i],belt[i-1],lower[i-1],lower[i]],'435977')
            continue
        # Follow all three facets of the collar with the warning tape.
        def p(row,u):
            return tuple(a+(b-a)*u for a,b in zip(row[i-1],row[i]))
        for a,b,x,y,c in ((0,.18,0,.41,'ffac20'),(.18,.58,.41,.81,'181a27'),
                          (.58,1,.81,1,'ffac20')):
            m.face([p(belt,a),p(belt,b),p(lower,y),p(lower,x)],c)
    m.join(lower,rim(.177,.45),'383043')
    m.join(rim(.177,.45),base,'bf8737')
    collar=rim(.769,.433)
    m.join(crown,collar,'c37248')
    band=rim(.808,.49)
    m.join(collar,band,'191224')
    upper=rim(.894,.49)
    for i in range(12):
        border=[band[i-1],band[i],upper[i],upper[i-1]]
        if not i%2:
            centre=[point((i-1)*pi/6+s*.081,y,.48) for y,ds in
                    ((.817,(-1,1)),(.88,(1,-1))) for s in ds]
            m.join(border,centre,'778da0')
            m.face(centre,'191224')
        else:
            m.face(border,'778da0')
    cap=rim(.962,.417)
    seat=rim(.962,.282)
    tip=rim(1,.239)
    m.join(upper,cap,'bad0da')
    m.join(cap,seat,'383043')
    m.join(seat,tip,'c37248')
    m.face(tip,'c37248')


def idol(m):
    # Keep a level plinth. Collapsing the sculpt pinched it into a point
    # and left the five eyes hovering away from the stone.
    sand='e5c989'
    clay='c89662'
    rows=[(0,.916,'655034'),(.064,.983,sand),(.136,.983,sand),(.136,.421,clay),
          (.34,.65,clay),(.492,.563,sand),(.692,.885,sand),(.881,.794,sand),(1,.322,sand)]
    for i,(y,w,c) in enumerate(rows):
        row=arc(0,y,0 if i<3 else -.049,w*1.056,w,6)
        if i:m.join(previous,row,rows[i-1][2])
        else:m.face(row[::-1],c)
        previous=row
    m.face(previous,sand)
    def eye(x,y,w,h,z):
        front=[(x-w,y,z),(x,y-h,z),(x+w,y,z),(x,y+h,z)]
        for i in range(4):
            m.face([front[i-1],front[i],(x,y,z-.31)],'655034')
        m.face(front,'191224')
        m.face([(x-w*.32,y,z+.013),(x+w*.17,y,z+.013),(x,y+h*.45,z-.007)],'eee1c4')
    eye(0,.842,.071,.048,.402)
    for side in (-1,1):
        eye(side*.294,.807,.048,.034,.28)
        eye(side*.155,.739,.103,.071,.432)
    # Offset the folded arms in depth to keep a zigzag in profile.
    for i in (-2,-1,0,1,2):
        path=[(.643,.105,.127),(.47,.164,.325),(.36,.131,.27),
              (.27,.217,.321),(.166,.18,.268)]
        for j,(y,w,z) in enumerate(path):
            x=i*w+(.045*(-1)**j if not i else 0)
            r=.055 if j<len(path)-1 else .041
            edge=[(x-r,y,z),(x,y,z+.096),(x+r,y,z)]
            if j:
                for k in range(1,len(edge)):
                    m.face([previous[k],previous[k-1],edge[k-1],edge[k]],'f4dfbf')
            previous=edge


def antiserum(m):
    turn(m,0,0,8,[(0,.898,'bfada0'),(.083,.968,'25d69c'),(.25,1,'118b88'),
         (.558,1,'25d69c'),(.666,.961,'9bffcb'),(.792,.631,ink),(.831,.812,'807786'),
         (.943,.812,'118b88'),(.99,.509,ink),(1,.331,'25d69c')],glow=('25d69c','9bffcb'))
    for w,h in ((.445,.081),(.151,.257)):
        badge(m,[(-w/2,.404-h/2),(w/2,.404-h/2),(w/2,.404+h/2),(-w/2,.404+h/2)],
              .383,.511 if w>h else .52,'ffe9bd',1)
    panel(m,.209,.855,.098,.223,.237,.384,'ff435b')


def depth(x,radius,sides):
    """Front surface of a regular polygon at a given horizontal offset."""
    step=2*pi/sides
    normal=(int(asin(abs(x)/radius)/step)+.5)*step
    return (radius*cos(step*.5)-abs(x)*sin(normal))/cos(normal)


def stim(m,detail):
    sides=12 if detail else 7
    rows=[(0,.574,'383043'),(.052,.812,'48bafd'),(.417,.731,'435977'),(.472,.861,'bad0da'),
          (.515,.894,'778da0'),(.66,.812,'bfada0'),(.705,.472,'383043'),(.783,.508,'f86b1b'),
          (.815,.828,'ffcd20'),(.968,.68,'fff9af'),(1,.569,'fff9af')]
    turn(m,-.054,0,sides,rows,aspect=1.12,glow=('ffcd20','fff9af'))
    m.box(.392,.526,0,.195,.339,.208,'f86b1b',.026 if detail else 0)
    # Wrap the graduation marks onto the tapered barrel.
    def mark(x,y,w,h,c,mat):
        strip=[]
        for u,v in ((x,y),(x+w,y),(x+w,y+h),(x,y+h)):
            radius=.406-(v-.052)*.0405/.365
            z=1.12*depth(u+.054,radius,sides)
            strip.append((u,v,z+.013))
        m.face(strip,c,mat)
        m.face([strip[0],strip[1],(x,y,strip[0][2]-.036)],c,mat)
    for i in range(4):mark(-.039,.128+.061*i,.139,.013,'29395e',13)
    mark(-.235,.133,.072,.246,'deffff',1)


def shard(m):
    # Give the lower gold stripe an uninterrupted course under the clips.
    turn(m,0,0,8,[(0,.604,'807786'),(.084,.81,'ffac20'),(.152,.851,'29395e'),
         (.246,.91,'bfada0'),(.287,1,'c37248'),(.332,1,'ffac20'),(.364,.92,'191224')])
    foot=[(-.382,.298,.167),(-.107,.296,.337),(.216,.298,.252),
          (.379,.302,-.068),(.152,.298,-.288),(-.235,.298,-.25)]
    upper=[(-.336,.69,.146),(-.071,.793,.276),(.187,.771,.198),
           (.299,.648,-.083),(.102,.641,-.271),(-.19,.74,-.212)]
    walls=['118b88','25d69c','92defc','118b88','4989ca','9bffcb']
    facets=['25d69c','9bffcb','deffff','25d69c','92defc','9bffcb']
    for i,(wall,facet) in enumerate(zip(walls,facets)):
        m.face([foot[i-1],foot[i],upper[i],upper[i-1]],wall,1 if wall in ('25d69c','9bffcb') else 13)
        m.face([upper[i-1],upper[i],(.121,1,-.064)],facet,13 if facet=='92defc' else 1)
    for x in (-.39,.39):
        m.box(x,.197,.176,.079,.306,.093,'29395e')
        m.box(x,.423,.176,.119,.069,.134,'ffac20')
    panel(m,0,.218,.386,.102,.345,.476,'191224')
    m.face([(-.133,.205,.466),(.133,.205,.466),(.133,.24,.5),(-.133,.24,.5)],'9bffcb',1)


def fog(m,detail):
    sides=16 if detail else 8
    rows=[(0,.719,'bfada0'),(.139,.812,'29395e'),(.214,1,'4989ca'),
          (.631,1,'92defc'),(.812,.801,'bfada0'),(.902,.768,'29395e'),
          (.941,.652,'25d69c'),(.964,.462,'92defc'),(1,.239,'29395e')]
    if detail:
        rows[:1]=[(0,.561,'191224'),(.038,.719,'bfada0')]
        rows.insert(5,(.771,.858,'4989ca'))
    turn(m,0,-.022,sides,rows,aspect=.956,glow=('25d69c',))
    # Follow each front facet so the ends of all three waves stay flush.
    for row in range(3):
        last=None
        for j in range(9 if detail else 5):
            i=j*(.5 if detail else 1)-2
            x=i*(.172 if row==1 else .139)
            if detail and abs(i)==1:x=i*.5*sin(pi/8)
            y=.256+.121*row+.045*sin(i*pi/2-.42)
            z=.956*depth(x,.5,sides)-.022
            edge=[(x,y,z-.003),(x,y+.033,z+.014),(x,y+.067,z-.003)]
            if not last or i==2:m.face(edge,'deffff',1)
            if last:
                for k in (0,1):
                    m.face([last[k],last[k+1],edge[k+1],edge[k]],'deffff',1)
            last=edge
    for s in (-1,1):
        if not detail:
            m.box(.417*s,.217,.152,.057,.488,.076,'29395e')
            continue
        # Bend the reinforcement over both shoulders of the canister.
        corners=[(-.029,-.02),(.029,-.02),(.029,.027),(-.029,.027)]
        a=s*3*pi/8
        def point(y,r,u):
            return (r*sin(a)+u*cos(a),y,.956*(r*cos(a)-u*sin(a))-.022)
        m.stack([[point(y,r+d,u) for u,d in corners]
                 for y,r in ((.141,.41),(.216,.5),(.631,.5),(.797,.41))],'29395e')
    for i in range(8 if detail else 1):
        a=i*pi/4
        m.box(.379*sin(a),.811,.367*cos(a)-.022,.083,.084,.083,'29395e' if i%4 else 'ffac20')


def echo(m):
    panel(m,0,.369,.973,.738,-.5,.188,'383043',.069)
    panel(m,0,.377,.962,.711,.161,.274,'ffac20',.054)
    for x in (-.312,.271):
        m.box(x,.709,-.18,.072,.275,.123,ink)
    m.box(-.021,.932,-.18,.668,.068,.155,ink)
    m.box(.342,.704,.044,.156,.101,.193,'bc254c')
    stud(m,-.15,.375,.334,.313,.245,.399,ink,9)
    stud(m,-.15,.375,.212,.196,.384,.473,'883b94',8)
    stud(m,-.15,.375,.126,.114,.464,.5,'ff435b',6)
    panel(m,.307,.384,.242,.553,.254,.33,'29395e')
    for j in range(4):
        y=.189+.099*j
        c='9bffcb' if j<3 else 'ff435b'
        m.face([(.235,y,.32),(.37,y,.32),(.37,y+.069,.352),(.235,y+.069,.352)],c,1 if j<3 else 13)


def tangle(m):
    m.box(0,0,-.012,1,.361,.949,'383043',.061)
    m.box(0,.342,-.012,.995,.414,.963,'883b94',.062)
    m.box(0,.734,-.012,.889,.116,.865,ink)
    m.box(0,.822,-.012,.796,.053,.779,'bc254c')
    for x in (-.405,.405):
        for z in (-.403,.379):
            m.box(x,.463,z,.176,.376,.167,'bfada0')
            m.face([(x-.037,.834,z),(x,.867,z-.037),(x+.037,.834,z),(x,.867,z+.037)],ink)
    for x in (-.194,0,.194):
        panel(m,x,.37,.097,.124,.438,.495,'9bffcb')
    for i in range(25):
        u=i/24
        a=u*3.84*pi+.31
        r=.039+u*.31
        edge=[((r+s)*cos(a),y,(r+s)*sin(a)-.012) for s,y in ((-.039,.867),(.039,.984))]
        if i:m.face([*previous,*edge[::-1]],'c2ff47',1)
        previous=edge


def ribbon(m,detail):
    # The spool faces the viewer. Carry the paint down the tape to the
    # square brass clasp and fold one margin so it is visible edge-on.
    if detail:
        rows=[(-.5,.712,'bfada0'),(-.427,.717,'191224'),(-.402,.645,'ff4997'),
              (-.046,.641,'383043'),(.005,.745,'ffac20'),(.095,.74,'c37248'),
              (.131,.689,'383043'),(.19,.636,'bc254c'),(.23,.594,'ff4997'),
              (.255,.527,'883b94'),(.276,.429,'ff4997'),(.298,.375,'29395e'),
              (.336,.294,'bfada0'),(.376,.21,'191224'),(.413,.098,'191224')]
    else:
        rows=[(-.5,.721,'bfada0'),(-.404,.721,'ff4997'),(-.058,.666,'191224'),
              (.068,.742,'ffac20'),(.147,.742,'383043'),(.19,.637,'bc254c'),
              (.242,.49,'883b94'),(.283,.338,'bfada0'),(.362,.122,'191224')]
    turn(m,-.128,.536,18 if detail else 10,rows,aspect=1.249,axis='z')
    if detail:
        for i in range(3):
            a=i*2*pi/3+.16
            stud(m,-.128+.231*cos(a),.536+.287*sin(a),.051,.064,.188,.298,'383043',8)
    path=[(.103,.835),(.213,.755),(.278,.584),(.278,.375),(.229,.256),
          (.12,.132),(.159,.033),(.292,0),(.414,.069),(.452,.157)]
    for i,(x,y) in enumerate(path):
        a,b=path[max(0,i-1)],path[min(i+1,len(path)-1)]
        u,v=b[1]-a[1],a[0]-b[0]
        z=-.097+.034*i
        r=.025/(u*u+v*v)**.5
        edge=[(x,y,z-.246),(x+r*u,y+r*v,z+.128),(x,y,z+.246)]
        if i:
            for n,c in enumerate(('ff4997','ffe9bd')):
                m.face([previous[n],previous[n+1],edge[n+1],edge[n]],c)
        previous=edge
    m.box(.455,.124,.208,.081,.098,.555,'191224',.016 if detail else 0)
    m.box(.455,.19,.208,.09,.057,.568,'ffac20',.012 if detail else 0)


def cinder(m,detail):
    # Keep the warning plate clear of the dark housing, even after
    # quantization. Both shells share the same four contact positions.
    def block(x,y,z,w,h,d,c):
        m.box(x,y,z,w,h,d,c,.038 if detail else 0,.026 if detail else 0)
    block(0,0,-.07,.962,.404,.838,'701f33')
    block(0,.222,-.042,1,.237,.891,'353449')
    for x in (-.36,-.12,.12,.36):
        block(x,.415,-.071,.212,.339,.583,'c37248')
        if detail:
            panel(m,x,.157,.084,.226,.321,.369,'191224')
            turn(m,x,-.071,5,[(.741,.253,'f86b1b'),(.872,.222,'ff435b'),
                              (1,.061,'ff435b')],aspect=1.68)
            badge(m,[(x-.04,.507),(x+.04,.507),(x+.04,.663),(x-.04,.663)],
                  .206,.247,'ffcd20',1)
            continue
        m.face([(x-.045,.036,.337),(x+.045,.036,.337),
                (x+.045,.235,.366),(x-.045,.235,.366)],'191224')
        root=arc(x,.741,-.071,.291,.45,4)
        ridge=arc(x,.867,-.071,.241,.398,4)
        m.join(root,ridge,'f86b1b')
        for j in range(4):m.face([ridge[j-1],ridge[j],(x,1,-.071)],'ff435b')
        m.face([(x-.04,.511,.21),(x+.04,.511,.21),
                (x+.04,.659,.246),(x-.04,.659,.246)],'ffcd20',1)
    if detail:panel(m,0,.341,.539,.172,.38,.457,'f86b1b')
    hazard(m,0,.341,.465,.112,.482 if detail else .431,4 if detail else 3)


def water(m):
    turn(m,-.139,0,8,[(0,.642,'435977'),(.064,.713,'48bafd'),(.606,.713,'92defc'),
         (.746,.623,'9bffcb'),(.807,.421,'bf8737'),(.854,.519,'435977'),
         (.961,.519,'778da0'),(1,.209,'e5c989')],aspect=1.388)
    strap=[(.054,.858),(.258,.784),(.393,.602),(.467,.298),(.365,.236),(.301,.34),
           (.283,.662),(.129,.829)]
    for i,(x,y) in enumerate(strap):
        a,b=strap[max(0,i-1)],strap[min(i+1,len(strap)-1)]
        u,v=b[1]-a[1],a[0]-b[0]
        r=.035/(u*u+v*v)**.5
        z=.095+.026*sin(i*pi/4)
        section=[(x,y,z-.19),(x+r*u,y+r*v,z),(x-r*u,y-r*v,z)]
        if i:m.join(previous,section,'383043')
        previous=section
    m.face([(-.031,.286,.435),(.014,.286,.396),(.014,.59,.438),(-.031,.59,.494)],'deffff',1)


def flare(m):
    turn(m,-.131,0,8,[(0,.617,'807786'),(.066,.661,'bc254c'),(.154,.577,'f7343f'),
         (.418,.509,'eee1c4'),(.568,.504,'f7343f'),(.748,.514,'a42039'),
         (.797,.72,'bf8737'),(.823,.708,'807786'),(.947,.673,'383043'),(1,.433,'bad0da')],
         aspect=1.36)
    for w,h in ((.201,.034),(.062,.112)):
        panel(m,-.131,.49,w,h,.274,.36 if w>h else .373,'a42039')
    p=[(.111,.872),(.336,.819),(.5,.544),(.352,.498),(.287,.742),(.136,.794)]
    for (x,y),(u,v) in zip(p,p[1:]):
        m.face([(x-.059,y,-.041),(u-.059,v,-.041),(u,v,.192),(x,y,.192)],'383043')


def bulb(m,detail):
    # Make the star a shallow curved inlay. A central rib connects it to
    # the glass without clipping its narrow points into the surface.
    rows=[(0,.473,'c37248'),(.073,.59,ink),(.104,.676,'bfada0'),(.187,.676,'383043'),
          (.271,.584,'ffac20'),(.365,.602,'c37248'),(.502,.878,'ffcd20'),
          (.676,1,'ffcd20'),(.813,.942,'ffcd20'),(.956,.527,'ffcd20'),(1,.251,'fff9af')]
    if not detail:del rows[1]
    turn(m,0,0,16 if detail else 8,rows,glow=('ffcd20','fff9af'))
    if detail:
        for i in range(10):
            a=i*pi/5
            m.box(.312*sin(a),.087,.312*cos(a),.072,.116,.071,'383043')
    corners=16 if detail else 8
    step=2*pi/corners
    def project(x,y):
        for (lo,d,_),(hi,e,_) in zip(rows,rows[1:]):
            if lo<=y<=hi:
                radius=(d+(e-d)*(y-lo)/(hi-lo))*.5
                break
        z=depth(x,radius,corners)
        return (x,y,z+.016)
    def point(i,r):
        return project(r*1.46*cos(i*step),.71+r*sin(i*step))
    centre=(0,.71,.522)
    for i in range(0,corners,2):
        r=.201 if i%4==0 or not detail else .143
        tip,mid=point(i,r),point(i,r*.57)
        for s in (-1,1):
            side=point(i+s,.061)
            bend=project((side[0]+tip[0])*.5,(side[1]+tip[1])*.5)
            m.face([mid,tip,bend,side,centre],'fff9af',1)
    m.face([point(0,.201*.57),centre,(0,.71,.434)],'fff9af',1)


def torch(m,detail):
    # A single lathed body includes the concentric end caps, grip rings
    # and lens. Open sleeves from the icon sculpt have no end seams.
    rows=[(-.5,.774,'ffe699'),(-.5,.923,'383043'),(-.443,1,'807786'),
          (-.287,.951,'383043'),(-.216,.721,'e76d1e'),(-.117,.729,'191224'),
          (.233,.712,'e76d1e'),(.32,.742,'191224'),(.417,.739,'807786'),
          (.487,.694,'191224'),(.5,.356,'48bafd')]
    # Align the bottom two edges of both rims at either resolution.
    ratio=1 if detail else cos(pi/10)/cos(pi/6)
    turn(m,.5,0,10 if detail else 6,[(x,d*ratio,c) for x,d,c in rows],
         axis='x',aspect=1/ratio,glow=('ffe699','48bafd'))


def motor(m):
    # Revolve along the axle, retaining both foot plates and the top housing.
    rows=[(-.5,.113,steel),(-.431,.118,'b45a32'),(-.363,.247,'aa643e'),
          (-.245,.377,'3b4c68'),(.337,.38,'1a2947'),(.433,.328,'a9c2d1'),(.499,.237,'accfdf')]
    def ring(x,r):
        return [(x,.472+r*sin(i*pi/4),1.14*r*cos(i*pi/4)) for i in range(8)]
    for (x,r,c),(u,s,_) in zip(rows,rows[1:]):
        m.join(ring(x,r),ring(u,s),c)
    m.face(ring(-.5,.113)[::-1],ink)
    m.face(ring(.499,.237),'c8e6f2')
    for x in (-.19,.261):
        m.box(x,0,0,.167,.098,.996,'82757d')
        m.box(x,.09,0,.124,.208,.74,slate)
    m.box(.038,.78,0,.31,.22,.45,steel)
    panel(m,.015,.917,.26,.079,.21,.233,brass)


def lace(m):
    m.box(0,0,-.067,.936,.533,.776,'1b2a4f')
    m.box(0,.48,-.047,1,.10,.856,steel)
    panel(m,0,.256,.832,.395,.307,.331,'4fa5d1')
    for x in (-.262,.262):
        def circle(r,z):
            return [(x+r*sin(a*pi/3),.249+r*cos(a*pi/3),z) for a in range(6)]
        socket=circle(.081,.413)
        m.join(circle(.159,.316),socket,ink)
        m.face(socket,snow)
    for j in range(4):
        x=-.34+.215*j
        m.box(x,.562,0,.121,.116,.409,brass)
        points=[(x,.648,-.02),(x,.861,-.034),(x+.072,.967,.196),
                (x+.133,.907,.335),(x+.133,.474,.36)]
        for a,b in zip(points,points[1:]):
            u,v,w=a
            i,k,l=b
            c='2ee0ee' if j%2 else '388de4'
            # Crossed ribbon with a continuous edge, legible edge-on.
            d=.03
            m.face([(u-d,v,w),(u+d,v,w),(i+d,k,l),(i-d,k,l)],c)
            m.face([(u,v,w-.083),(u,v,w+.083),(i,k,l+.083),(i,k,l-.083)],c)


def wisp(m):
    m.box(0,.455,0,1,.154,.88,steel)
    panel(m,0,.531,.276,.086,.432,.45,cream)
    for x in (-.25,.25):
        turn(m,x,0,6,[(0,.411,'8e318d'),(.6,.411,rose),
                      (.682,.411,ink),(.754,.291,night)],aspect=1.96)
        for i in range(7):
            a=i*pi/6
            section=[(x+r*cos(a),.712+2.21*r*sin(a),z)
                     for r,z in ((.078,.115),(.129,.115),(.101,-.061))]
            if i:m.join(previous,section,rose)
            previous=section
        m.face([(x-.055,.813,.105),(x+.055,.813,.105),(x+.055,.914,.105),(x-.055,.914,.105)],snow,1)


distant={'Motor':motor,'VesperLace':lace,'KiteWisp':wisp,'Antiserum':antiserum,
         'LumenShard':shard,'EchoLure':echo,
         'Water':water,'Flare':flare,'TanglePad':tangle,'Idol':idol}
profiles={'Tape':tape,'Cable':cable,'Coil':coil,'Bandage':dressing,'Circuit':circuit,
          'Cassette':cassette,'Trauma':trauma,'KiteSpark':spark,
          'Cell':cell,'Torch':torch,'FlareBulb':bulb,'LumenCinder':cinder,
          'FogCapsule':fog,'Stim':stim,'VesperRibbon':ribbon}
for item in ('Ration','Patch','Salts'):
    profiles[item]=partial(pouch,key=item)


def make(key,size,detail):
    piece=Shape(size,False)
    if not detail and key in distant:distant[key](piece)
    else:profiles[key](piece,detail)
    if key in {'Torch','VesperRibbon'}:
        points=np.array([p for p,*_ in piece.faces])
        settle(points.reshape(-1,3))
        return [(p,*face[1:]) for p,face in zip(points,piece.faces)]
    return piece.faces
