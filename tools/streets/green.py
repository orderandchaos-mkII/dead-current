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

    def fit(self,model,x_span,z_span,top):
        # Studio solves clearance from real vertices. Fit just the crown to the
        # established footprint, leaving the trunk, ground contact and branches alone.
        points=[p for face,_,_ in self.faces for p in face]
        lo=[min(axis) for axis in zip(*points)]
        hi=[max(axis) for axis in zip(*points)]
        bounds=(x_span,(lo[1],top),z_span)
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


def ash(rng):
    m=Form('ash','Wayside ash','green',
      'Forked above shoulder height. A broken crown leaves a readable road edge without closing off the sky.',-32,8)
    m.info['trunk']=[.624,3.56]
    limb(m,[(0,-.15,0),(.19,1.72,-.061),(.772,3.17,-.015),(.49,4.72,0)],[.473,.324,.207,.118],6)
    # Keep the original forks independent of the number of shoots.
    forks=[(3.1958655,5.2549322,0),(1.8914995,4.855465,1.8099931),
           (-.4411844,4.7665674,1.8099931),(-1.1345011,5.5236042,0),
           (-.7073924,4.8605737,-1.8099931),(1.6505437,6.0636876,-1.8099931)]
    for x,y,z in forks:
        limb(m,[(.216,1.818,0),(x*.46,3.282,z*.492),(x*.851,y-.938,z*.773),(x,y,z)],
             [.189,.143,.087,.036],4)
    crown=Crown()
    lobes=[(x+.049,y,z+.0145,1.0275) for x,y,z in forks]
    lobes.append((.692,5.991,.153,1.2505))
    for i,(x,y,z,h) in enumerate(lobes):
        angle=tau*i/len(lobes)
        broadleaf(crown,rng,x,y,z,1.74,h,i,angle)
        a=angle+.4
        point=(x+1.79*cos(a),y+.32,z+1.48*sin(a))
        wing=(x+1.15*cos(a)-.49*sin(a),y+.29,z+1.22*sin(a)+.48*cos(a))
        tail=(x+1.17*cos(a)+.468*sin(a),y+.14,z+sin(a)-.47*cos(a))
        tip=(x+.76*cos(a),y+.87,z+.78*sin(a))
        crown.tri(wing,point,tip,'moss','shoot')
        crown.tri(point,tail,tip,'pine','shoot')
        crown.tri(wing,tail,point,'fir','shoot')
        tuft(crown,rng,x+1.08*cos(a),y-.19,z+.86*sin(a),.97,.89,.93,a+.61,'moss','shoot')
    crown.fit(m,(-3.107,5.294),(-3.585,3.58),7.217)


def willow(rng):
    m=Form('pollard','Pollard willow','green',
      'A cut crown hangs over the bank. Long fronds move independently from the twisted core.',-21,11)
    m.info['trunk']=[.91,3.81]
    limb(m,[(0,-.134,0),(-.097,1.416,0),(.448,2.384,.092),(.016,3.454,-.096)],[.686,.532,.487,.376],7)
    crown=Crown()
    cuts=[4.2385452,3.8174354,4.5893566,4.4979595,3.875628]
    for j,h in enumerate(cuts):
        t=j*tau/len(cuts)
        x,z=1.202*cos(t),1.14*sin(t)
        m.rod((0,1.12,0),(x,.019,z),.339,'bark',5,.071)
        limb(m,[(.273,2.289,.099),(x*.913,h-.87,z*.899),(x,h,z)],[.318,.201,.181])
        m.rod((x,h-.033,z),(x,h,z),.176,'cut',5)
        x,y,z=x*1.717+.048,h+.384,z*1.687+.015
        broadleaf(crown,rng,x,y,z,1.55,.729,j,t)
        # Wide folded curtains leave gaps between the hanging branches.
        for i in range(4):
            a=t+(i-1.5)*.56
            dx,dz=cos(a),sin(a)
            w=rng.uniform(.351,.585)
            drop=rng.uniform(.84,1.98)
            cx,cz=x+1.16*dx,z+1.13*dz
            left=(cx-w*dz,y-.32,cz+w*dx)
            right=(cx+w*dz,y-.21,cz-w*dx)
            tuck=(cx+.357*dx,y-.13,cz+.34*dz)
            root=(x+.46*dx,y+.412,z+.45*dz)
            tip=(cx+.23+.145*dx,y-drop,cz+.19*dz)
            fold=(cx+.38*dx+.23,y-drop*.704,cz+.277*dz)
            part='leaf' if i%2==0 else 'shoot'
            crown.tri(left,tuck,root,'moss',part)
            crown.tri(tuck,right,root,'moss',part)
            crown.tri(left,fold,tuck,'fir',part)
            crown.tri(tuck,fold,right,'moss',part)
            crown.tri(left,tip,fold,'fir',part)
            crown.tri(fold,tip,right,'moss',part)
            crown.tri(left,right,tip,'fir',part)
    crown.fit(m,(-3.690,4.079),(-3.749,3.712),5.688)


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
    ash(crowns)
    willow(crowns)
    pine_crown(pine,crowns)
    snag()
    # Preserve the 1979 stream at the first thicket, after the original
    # pine, ash and pollard. New crown edits must not move brush or reeds.
    brush=random.Random(1979)
    for _ in range(385):
        brush.random()
    undergrowth(brush)
