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


def conifer(rng):
    m=Form('wind-pine','Salt pine','green',
       'Sparse boughs on the windward side. A long clear trunk leaves sightlines under the canopy.',-9,8)
    m.info['trunk']=[.43,8.7]
    limb(m,[(0,-.153,0),(.039,3,.072),(.381,6.41,-.105),(1.423,9.634,0)],[.292,.19,.136,.056],6)
    for j in range(6):
        t=j*tau*.395
        y=1.86+j*.609
        m.rod((.112,y,0),(.113+cos(t)*.975,y+.377,sin(t)*.975),.079,'bark',4,.031,False)
    with m.part('leaf'):
        for j in range(6):
            y=3.48+j*1.017
            x=.065*max(0,j-1)**2+.113
            r=2.41-j*.307
            top=(x+.312,y+1.616,0)
            bottom=(x,y-.18,0)
            for i in range(7):
                t=i*tau/7+j*1.385
                dx,dz=cos(t),sin(t)
                u=r*(1+.27*dx)*rng.uniform(.85,1.15)
                ty=y-rng.uniform(.16,.89)
                tip=(x+dx*u,ty,dz*u)
                l=(x+u*(dx*.45-dz*.297),y+.267,u*(dz*.45+dx*.297))
                b=(x+u*(dx*.45+dz*.297),y+.267,u*(dz*.45-dx*.297))
                m.face([top,l,tip],('pine','spruce','moss')[i%3],(0,1,0))
                m.face([b,top,tip],'spruce',(0,1,0))
                m.face([l,b,bottom],'fir',(0,-1,0))
                with m.part('shoot'):
                    for s,p in [(1,l),(-1,b)]:
                        end=(x+u*(dx*.843-dz*s*.218),ty-.27,u*(dz*.843+dx*s*.218))
                        m.face([bottom,p,end],'fir' if s==1 else 'spruce',(0,1,0))
                        m.face([tip,p,end],'pine' if s==1 else 'spruce',(0,1,0))


def ash(rng):
    m=Form('ash','Wayside ash','green',
      'Forked above shoulder height. A broken crown leaves a readable road edge without closing off the sky.',-32,8)
    m.info['trunk']=[.624,3.56]
    limb(m,[(0,-.15,0),(.19,1.72,-.061),(.772,3.17,-.015),(.49,4.72,0)],[.473,.324,.207,.118],6)
    for i in range(6):
        a=i*tau/6
        x=.643+cos(a)*rng.uniform(1.637,2.79)
        z=sin(a)*2.09
        y=4.369+rng.uniform(.1,1.796)
        limb(m,[(.216,1.818,0),(x*.46,3.282,z*.492),(x*.851,y-.938,z*.773),(x,y,z)],
             [.189,.143,.087,.036],4)
        cluster(m,rng,x,y,z,1.619,1.199,1.42,['fir','moss','sage'])
    cluster(m,rng,.629,5.991,.132,2.105,1.46,2.107,['fir','pine','sage'])


def willow(rng):
    m=Form('pollard','Pollard willow','green',
      'A cut crown hangs over the bank. Long fronds move independently from the twisted core.',-21,11)
    m.info['trunk']=[.91,3.81]
    limb(m,[(0,-.134,0),(-.097,1.416,0),(.448,2.384,.092),(.016,3.454,-.096)],[.686,.532,.487,.376],7)
    for j in range(5):
        t=j*tau/5
        x,z=1.202*cos(t),1.14*sin(t)
        m.rod((0,1.12,0),(x,.019,z),.339,'bark',5,.071)
        h=rng.uniform(3.812,4.738)
        limb(m,[(.273,2.289,.099),(x*.913,h-.87,z*.899),(x,h,z)],[.318,.201,.181])
        m.rod((x,h-.033,z),(x,h,z),.176,'cut',5)
        bx,bz=x*1.717,z*1.687
        cluster(m,rng,bx,h+.384,bz,1.613,.851,1.489,['fir','pine','sage'],6)
        for i in range(7):
            a=t+(i-3)*.441
            u=bx+cos(a)*1.349
            v=bz+sin(a)*1.362
            y=h+.522
            l=rng.uniform(1.229,3.662)
            with m.part('leaf' if i%2==0 else 'shoot'):
                left=(u-.231*sin(a),y-.613,v+.231*cos(a))
                right=(u+.231*sin(a),y-.823,v-.231*cos(a))
                tip=(u+.203*cos(a),y-l,v+.182*sin(a))
                m.face([(bx,y+.475,bz),left,right],'sage',(0,1,0))
                m.face([left,right,tip],'pine' if i%3 else 'grass',(cos(a),.516,sin(a)))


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
    rng=random.Random(1979)
    conifer(rng)
    ash(rng)
    willow(rng)
    snag()
    undergrowth(rng)
