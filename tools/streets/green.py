"""Windward woods. Trunk and crown are separate for wind and distance."""
import random
from math import sin, cos, tau
from form import Form


def limb(m,points,radii,n=5):
    for j in range(1,len(points)):
        m.rod(points[j-1],points[j],radii[j-1],'bark' if j%3 else 'raw',n,radii[j],False)


def cluster(m,rng,x,y,z,w,h,d,shades,n=7):
    # Flared crown with a cut edge. Additional shoots can disappear at
    # distance without thinning the body of a hedge or widening its gaps.
    rim=[]
    angle=rng.random()*tau
    for i in range(n):
        a=angle+i*tau/n
        radius=rng.uniform(.82,1.15)
        rim.append((x+w*radius*cos(a),y+h*rng.uniform(-.22,.2),z+d*radius*sin(a)))
    peak=(x+w*.23,y+h*.84,z+d*.13)
    foot=(x-w*.17,y-.84*h,z-d*.11)
    with m.part('leaf'):
        for i,p in enumerate(rim):
            q=rim[i-1]
            m.face([p,q,peak],shades[1+i%2])
            m.face([q,p,foot],shades[0])
    with m.part('shoot'):
        for i,(u,t,v) in enumerate(rim):
            p,q=rim[i],rim[i-1]
            tip=(u+(u-x)*.26,t+h*rng.uniform(-.52,.3),v+(v-z)*.23)
            mid=((u+q[0])*.5,(t+q[1])*.5,(v+q[2])*.5)
            m.face([mid,peak,tip],shades[1+i%2],(0,1,0))
            m.face([foot,tip,mid],shades[0],(0,1,0))
            # A second angled leaf mass breaks up the low-resolution fan.
            a=angle+(i-.38)*tau/n
            u=x+w*.93*cos(a)
            v=z+d*.93*sin(a)
            height=y+h*(.23+.18*sin(i*5.4))
            tip=(x+w*1.29*cos(a+.12),height-h*.026,z+d*1.29*sin(a+.12))
            left=(u-.26*w*sin(a),height-.31*h,v+.26*d*cos(a))
            right=(u+.26*w*sin(a),height-.23*h,v-.26*d*cos(a))
            cap=(u-.19*w*cos(a),height+.38*h,v-.19*d*sin(a))
            m.face([left,cap,tip],shades[2],(0,1,0))
            m.face([right,tip,cap],shades[1],(0,1,0))
            m.face([tip,left,right],shades[0],(0,-1,0))
            m.face([cap,right,peak],shades[1],(0,1,0))
            m.face([cap,peak,left],shades[2],(0,1,0))


def between(a,b,t):
    return tuple(x+(y-x)*t for x,y in zip(a,b))


class Crown:
    """The large folds survive at distance. Short shoots only break up the near silhouette."""
    def __init__(self):
        self.faces=[]

    def tri(self,a,b,c,tone,part='leaf'):
        self.faces.append(((a,b,c),tone,part))

    def fit(self,model,x_span,z_span,top,bottom=None):
        # Studio solves clearance from real vertices. Fit just the crown to the
        # established footprint, leaving the trunk, ground contact and branches alone.
        points=[p for face,_,_ in self.faces for p in face]
        lo=[min(axis) for axis in zip(*points)]
        hi=[max(axis) for axis in zip(*points)]
        bounds=(x_span,(lo[1] if bottom is None else bottom,top),z_span)
        scale=[(b-a)/(hi[i]-lo[i]) for i,(a,b) in enumerate(bounds)]

        def fitted(p):
            return tuple(bounds[i][0]+(p[i]-lo[i])*scale[i] for i in range(3))

        for face,tone,part in self.faces:
            with model.part(part):
                model.face([fitted(p) for p in face],tone)


def conifer():
    m=Form('wind-pine','Salt pine','green',
       'Sparse boughs on the windward side. A long clear trunk leaves sightlines under the canopy.',-9,8)
    m.info['trunk']=[.43,8.7]
    limb(m,[(0,-.153,0),(.039,3,.072),(.381,6.41,-.105),(1.423,9.634,0)],[.292,.19,.136,.056],6)
    for j in range(6):
        t=j*tau*.395
        y=1.86+j*.609
        m.rod((.112,y,0),(.113+cos(t)*.975,y+.377,sin(t)*.975),.079,'bark',4,.031,False)
    return m


def pine_crown(m,rng):
    # Match the five overlapping tiers beyond the wall. Alternate long and
    # short boughs, then close the undersides for views from below.
    crown=Crown()
    tiers=[(3.37,2.08,3.14),(4.71,1.97,2.85),(6.08,1.56,2.56),
           (7.26,1.35,2.23),(8.57,.92,1.775)]

    def lean(h):
        return .075+.031*max(0,h-3.)**1.92

    for j,(h,r,rise) in enumerate(tiers):
        x,z=lean(h),-.04
        peak=(lean(h+rise)+.11,h+rise,z+.046)
        foot=(x,h-.48,z)
        t=rng.random()*2.6
        rim=[]
        for i in range(14):
            a=t+i*tau/14+rng.uniform(-.065,.065)
            radius=r*rng.uniform(.83,1.11)*(1.18 if i%2==0 else .787)*(1+.126*cos(a))
            y=h+.42-radius*.382+rng.uniform(-.305,.292)
            rim.append((x+cos(a)*radius,y,z+sin(a)*radius))
        for i,p in enumerate(rim):
            q=rim[(i+1)%len(rim)]
            shade='spruce' if (i//2+j)%3==0 else 'moss'
            crown.tri(p,peak,q,shade if i%5!=3 else 'fir')
            crown.tri(p,q,foot,'fir')
            if j==len(tiers)-1 or i%2:
                continue
            if (i//2+j)%2==0:
                tip=(x+(p[0]-x)*1.135,p[1]-.14,z+(p[2]-z)*1.12)
                left=between(rim[i-1],p,.603)
                right=between(p,q,.578)
                spine=between(peak,p,.57)
                crown.tri(left,spine,tip,'moss','shoot')
                crown.tri(tip,spine,right,'spruce','shoot')
                crown.tri(tip,right,left,'fir','shoot')
            tip=(p[0]+.091,p[1]-.177,p[2]+.051)
            left=between(rim[i-1],p,.48)
            right=between(p,q,.52)
            lip=(p[0]+.096,p[1]+.034,p[2]-.145)
            spine=between(peak,p,.44)
            crown.tri(left,lip,tip,'fir','shoot')
            crown.tri(tip,lip,right,'fir','shoot')
            crown.tri(lip,left,spine,'moss','shoot')
            crown.tri(lip,spine,right,'spruce','shoot')
    crown.fit(m,(-1.532,2.794),(-2.146,2.212),10.181)


def tuft(crown,rng,x,y,z,w,h,d,t,shade,part='leaf'):
    top=(x+.17*w,y+h,z-.052*d)
    foot=(x+.04*w,y-h*.64,z)
    rim=[]
    for i in range(10):
        a=t+i*tau/10+rng.uniform(-.096,.095)
        r=rng.uniform(.76,1.12)*(1.19 if i%2 else .90)
        rim.append((x+w*r*cos(a),y+h*(rng.uniform(-.29,.23)-r*.113),z+d*r*sin(a)))
    for i,p in enumerate(rim):
        q=rim[(i+1)%len(rim)]
        crown.tri(p,top,q,shade if i%4!=1 else 'moss',part)
        crown.tri(p,q,foot,'fir',part)


def broadleaf(crown,rng,x,y,z,r,h,j,angle):
    tuft(crown,rng,x,y,z,r,h,r*.93,angle,'moss')
    tuft(crown,rng,x+.39,y+.22,z-.13,r*.78,h*.83,r*.81,angle+.7,
         'pine' if j%4==2 else 'moss','shoot')


def sweep(m,points,radii,sides=5,foot=False):
    """Carry one ring through each bend so forks have no gaps or end caps."""
    from mathutils import Vector
    path=[Vector(p) for p in points]
    prev=[]
    right=Vector((1.,0.,0.))
    for i,(p,r) in enumerate(zip(path,radii)):
        axis=(path[min(i+1,len(path)-1)]-path[max(0,i-1)]).normalized()
        if foot and not i:
            axis=Vector((0.,1.,0.))
        right-=axis*right.dot(axis)
        if right.length<.12:
            right=axis.orthogonal()
        right.normalize()
        across=right.cross(axis)
        ring=[]
        for j in range(sides):
            a=tau*j/sides
            # A broad buttress at the street end, tapering into bark ridges.
            f=1.+(.28 if foot and i==0 else .077)*sin(j*8.51+.113*i)
            ring.append(p+(right*cos(a)+across*sin(a))*(r*f))
        if prev:
            for j in range(sides):
                pigment='raw' if j%4==1 else 'bark'
                m.face([prev[j-1],ring[j-1],ring[j]],pigment)
                m.face([prev[j-1],ring[j],prev[j]],pigment)
        prev=ring
    if radii[-1]>.049:
        m.face(prev[::-1],'cut')


def spray(crown,rng,centre,radii,a,part='leaf',n=5,sun=False):
    """A low, uneven mass of leaves. Two offset rims avoid the radial
    facets of a single umbrella and give the underside a broken contour."""
    x,y,z=centre
    w,h,d=radii
    def at(u,v,t):
        return (x+w*(u*cos(a)-t*sin(a)),y+h*(v+.17*u),z+d*(t*cos(a)+u*sin(a)))
    low,high=[],[]
    for i in range(n):
        t=(i+rng.uniform(-.111,.111))*tau/n
        r=rng.uniform(.78,1.13)
        low.append(at(r*cos(t),rng.uniform(-.61,-.18),r*sin(t)))
        t+=tau*(.45+rng.uniform(-.13,.13))/n
        r=rng.uniform(.61,1.03)
        high.append(at(r*cos(t)-.12,rng.uniform(.24,.69),r*sin(t)))
    base=at(.14,-.85,.04)
    peak=at(-.26,.95,-.077)
    for i in range(n):
        j=(i+1)%n
        # Keep the dark side of the bough continuous. Use a second ink
        # only on the tips which would catch sky light.
        shadow='fir' if i%4 or not sun else 'moss'
        mid='pine' if sun else 'moss'
        top='sage' if sun or i%4==2 else 'pine'
        crown.tri(low[i],low[j],base,shadow,part)
        crown.tri(low[i],high[i],low[j],mid if i%3 else shadow,part)
        crown.tri(high[i],high[j],low[j],mid if i%2 else top,part)
        crown.tri(high[j],high[i],peak,top,part)


def ash(rng):
    m=Form('ash','Wayside ash','green',
      'Forked above shoulder height. A broken crown leaves a readable road edge without closing off the sky.',-32,8)
    m.info['trunk']=[.624,3.56]
    sweep(m,[(0,-.198,0),(.059,.459,.023),(.176,1.912,-.049),(.511,3.194,-.104),
             (.464,4.264,.031),(.819,5.915,-.18)],[.602,.404,.327,.24,.143,.044],6,True)
    crown=Crown()
    forks=[(3.06,5.09,.23),(1.82,5.34,1.87),(-.64,4.73,1.75),
           (-1.26,5.74,-.12),(-.65,4.69,-1.79),(1.63,5.97,-1.65)]
    for j,(x,y,z) in enumerate(forks):
        a=tau*j/6+.12
        dx,dz=cos(a),sin(a)
        root= (.18,1.94,0) if j%2==0 else (.503,3.117,-.104)
        elbow=(.238+.44*x,y-1.415,.398*z)
        fork=(.091+x*.836,y-.628,z*.817)
        sweep(m,[root,elbow,fork,(x,y,z)],[.171,.121,.074,.026],4)
        side=(x-.728*dz-.307*dx,y-.09,z+.706*dx-.306*dz)
        sweep(m,[elbow,side],[.077,.018],3)
        spray(crown,rng,(x,y+.12,z),(1.46,1.016,1.31),a,n=5,sun=j in (1,5))
        spray(crown,rng,side,(1.17,.788,.962),a+.53,'shoot')
        spray(crown,rng,(x+.78*dx+.374*dz,y-.14,z+.79*dz-.325*dx),
              (.914,.588,.815),a-.398,'shoot',4,j%2==0)
    spray(crown,rng,(.65,6.073,-.16),(1.77,1.194,1.61),1.93,n=7,sun=True)
    crown.fit(m,(-3.107,5.294),(-3.585,3.58),7.217,4.007)


def willow(rng):
    m=Form('pollard','Pollard willow','green',
      'A cut crown hangs over the bank. Long fronds move independently from the twisted core.',-21,11)
    m.info['trunk']=[.91,3.81]
    sweep(m,[(0,-.176,0),(-.166,.442,.01),(-.122,1.541,-.132),(.137,2.236,.071),
             (.339,2.937,.152),(.064,3.52,.112)],[.965,.617,.497,.423,.523,.336],7,True)
    crown=Crown()
    for j,y in enumerate([4.274,3.967,4.418,4.66,4.133]):
        a=j*tau/5+.056
        dx,dz=cos(a),sin(a)
        x,z=1.87*dx+.132,1.79*dz
        knuckle=(.19+1.102*dx,3.325+.204*sin(j*4.47),1.014*dz)
        sweep(m,[(.204,2.356,.062),knuckle,(x,y,z)],[.289,.166,.052],5)
        sweep(m,[knuckle,(.72*x-.41*dz,y+.33,.71*z+.43*dx)],[.121,.019],3)
        spray(crown,rng,(x,y+.18,z),(1.558,.891,1.419),a,n=6)
        spray(crown,rng,(x*.58,y+.428,z*.574),(1.21,.729,1.117),a+.7,'shoot',5,True)
        # Unequal cascades grow from the crown, curl out, then hang under
        # their own weight. Leave a gap between neighbouring sprays.
        for i in range(6):
            b=a+(i-2.5)*.397
            w=rng.uniform(.269,.503)
            fall=rng.uniform(1.022,2.122)
            reach=rng.uniform(1.123,1.799)
            def pt(r,h,t):
                return (x+r*cos(b)-t*w*sin(b)+.17*h,y+.34-h,z+r*sin(b)+t*w*cos(b))
            root=pt(.34,-.13,0)
            left,right=pt(reach*.783,.168,-1),pt(reach*.747,.137,1)
            arc=pt(reach,.424,0)
            tail=pt(reach*.94,fall*.82,.662)
            tip=pt(reach*.88,fall,-.481)
            notch=pt(reach*.965,fall*.544,.014)
            shade='pine' if (j+i)%3==1 else 'moss'
            part='leaf' if i%2==0 else 'shoot'
            for tri,col in [((root,left,arc),shade),((root,arc,right),'pine'),
                            ((arc,left,notch),shade),((arc,notch,right),'moss'),
                            ((notch,left,tip),'fir'),((right,notch,tail),shade)]:
                crown.tri(*tri,col,part)
    spray(crown,rng,(.146,4.94,.05),(1.64,.83,1.29),2.1,n=5,sun=True)
    crown.fit(m,(-3.690,4.079),(-3.749,3.712),5.688,2.462)


def orchard(rng):
    m=Form('apple','Crooked apple','holdings',
        'Two trunks have grafted together above the roots. Only the ends of the boughs still blossom.',-29,9)
    m.info['trunk']=[.564,1.91]
    sweep(m,[(0,-.177,0),(-.045,.33,.028),(-.267,.964,.122),(-.265,1.421,.041),
             (.082,2.027,.096),(.477,2.628,.133),(.386,3.174,.164),
             (.65,4.037,.201)],[.604,.383,.289,.247,.214,.149,.098,.047],7,True)
    # A second, lower fork cuts across the side of the tree. The pairs
    # of lateral branches leave windows into the crown from the street.
    sweep(m,[(-.211,1.02,.075),(-.66,1.738,-.031),(-.913,2.184,-.222),
             (-.853,2.717,-.556)],[.212,.172,.127,.064])
    crown=Crown()
    for j,(x,y,z) in enumerate([(2.305,3.134,.345),(1.031,3.656,1.327),
                    (-.44,3.068,1.434),(-1.459,2.877,.323),(-.918,3.358,-1.315),
                    (.958,3.032,-1.154),(1.622,3.86,-.665)]):
        a=tau*j/6.53+.097
        dx,dz=cos(a),sin(a)
        root=(-.892,2.163,-.205) if j in (3,4) else (.079,2.013,.087) if j in (2,5) else (.474,2.614,.142)
        elbow=(root[0]*.46+x*.54,root[1]+.336,.562*z)
        fork=(.887*x-.105*dz,y-.491,.84*z+.143*dx)
        sweep(m,[root,elbow,fork,(x,y+.224,z)],[.124,.094,.061,.018])
        side=(x*.796-.68*dz,y+.074,z*.81+.71*dx)
        small=(.526*(side[0]+elbow[0]),y-.267,.547*(side[2]+elbow[2]))
        sweep(m,[elbow,small,side],[.063,.039,.014],4)
        spray(crown,rng,(x,y+.149,z),(1.094,.838,.894),a,n=7)
        spray(crown,rng,side,(.859,.643,.728),a+.81,'shoot',5,j%2==0)
        spray(crown,rng,(x+.527*dx+.19*dz,y-.059,z+.536*dz-.216*dx),
              (.755,.547,.612),a-.41,'shoot',5,True)
        spray(crown,rng,(x*.817+.49*dz,y+.488,z*.817-.606*dx),
              (.786,.637,.608),a-.23,'shoot',5,True)
    spray(crown,rng,(.401,4.094,.071),(1.32,.929,1.23),.971,n=7,sun=True)
    spray(crown,rng,(-.217,3.739,-.153),(.969,.876,.963),2.043,n=6)
    # Small groups of petals on actual peripheral faces. No fruit boxes
    # hanging in mid-air when this crown is fitted to its original plot.
    for face,colour,_ in list(crown.faces):
        p,q,r=face
        if colour not in ('sage','pine') or rng.random()>.083:
            continue
        mid=between(between(p,q,.5),r,.34)
        for j in range(3):
            a=tau*j/3
            tip=(mid[0]+.082*cos(a),mid[1]+.058,mid[2]+.078*sin(a))
            wing=(mid[0]-.048*sin(a),mid[1]+.038,mid[2]+.048*cos(a))
            crown.tri(mid,tip,wing,'salmon' if j else 'bleached','shoot')
    crown.fit(m,(-2.924,3.758),(-2.613,2.583),5.001,2.127)



def snag():
    m=Form('snag','Ribbon snag','green',
      'A faded strip caught on a lightning strike. Place sparingly where a path leaves hard ground.',-22,11)
    m.info['trunk']=[.558,4.24]
    limb(m,[(0,-.117,0),(.171,1.734,0),(-.137,3.848,.112),(.24,4.874,0)],[.431,.317,.278,.166],6)
    for j in range(4):
        x=.173*(j-2)
        m.rod((x+.171,4.22,0),(x+.312,5.033+(j%2)*.413,x),.135,'wood',4,.019)
    for j in range(4):
        a=j*tau*.394
        x,z=cos(a),sin(a)
        h=1.17+j*.65
        limb(m,[(.071,h,0),(x*.7,h+.472,z*.7),(x*1.458,h+.634,z*1.458),(x*1.974,h+1.033,z*1.939)],
             [.154,.115,.056,.022],4)
        m.rod((x*1.047,h+.543,z*1.07),(x*.964,h+1.307,z*.97),.063,'raw',4,.018)
    m.rod((.116,2.286,0),(.105,2.497,.013),.36,'pink',7,.371,False)
    with m.part('leaf'):
        m.face([(.136,2.305,.19),(.189,2.472,.207),(.679,2.343,.439),(.663,2.172,.466)],'pink',(0,.6,1))
        m.face([(.663,2.172,.466),(.679,2.343,.439),(1.189,2.386,.423),(1.584,2.115,.668)],'cab',(0,.8,1))


def undergrowth(rng):
    m=Form('thorn','Briar thicket','green',
      'Dense summer growth screens a crouched raider. Branches give away movement through the thicket.',-27,13)
    m.info['brush']=[1.865,1.438,1.307]
    for j in range(4):
        t=j*tau/4
        x,z=.591*cos(t),.523*sin(t)
        m.rod((0,-.037,0),(x,.91,z),.06,'raw',4,.028,False)
        cluster(m,rng,x,.567+.312*(j%2),z,.799,.78,.719,['fir','moss','pine'],5)
        with m.part('shoot'):
            a,v=x*1.933,z*1.845
            m.rod((x,.28,z),(a,1.146,v),.041,'raw',4,.014,False)
            m.rod((a*.83,.794,v*.84),(a*1.225,1.031,v*1.243),.024,'raw',4,.009,False)
            for k in range(4):
                u=a+.127*cos(k*1.48)
                b=1.11+.111*sin(k*2.49)
                w=v+.078*sin(k*.98)
                m.face([(u-.068,b,w),(u,b+.091,w+.026),(u+.086,b,w),(u,b-.092,w+.02)],'cab' if k%2 else 'pink',(0,1,.56))
    m=Form('rushes','Reed margin','green',
      'Old seed heads bend inland, breaking the silhouette of a player beside a culvert.',-32,14)
    for j in range(20):
        t=j*tau*.382
        x=cos(t)*rng.uniform(.04,.621)
        z=sin(t)*rng.uniform(.058,.591)
        h=rng.uniform(.546,1.27)
        with m.part('leaf' if j%2 else 'shoot'):
            m.face([(x-.067,-.056,z),(x+.062,-.056,z+.09),(x*1.542,h,z*1.673)],
                   ['grass','reed','cut','sage','bud'][j%5],(0,1,0))
    for j in range(3):
        x,z,h=[(-.369,.224,1.134),(.277,-.171,1.399),(.471,.021,1.063)][j]
        with m.part('shoot'):
            m.face([(x-.154,0,z),(x-.124,0,z+.034),(x+.024,h,z),(x-.018,h,z-.023)],'reed',(0,1,.5))
            m.rod((x,h,z),(x+.044,h+.25,z),.046,'raw',4,.03,False)


def green():
    crowns=random.Random(2173)
    pine=conifer()
    ash(random.Random(268))
    willow(random.Random(252))
    # Retain the original salt pine stream after the former ash and willow.
    for _ in range(970):
        crowns.random()
    pine_crown(pine,crowns)
    snag()
    # Preserve the 1979 stream at the first thicket, after the original
    # pine, ash and pollard. New crown edits must not move brush or reeds.
    brush=random.Random(1979)
    for _ in range(385):
        brush.random()
    undergrowth(brush)
