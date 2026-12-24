"""Storm debris at the edge of the carriageway."""
import random
from math import sin,cos,tau
from form import Form
from green import limb,Crown,broadleaf


def rock(m,rng,x,z,w,h,d,tones=('basalt','stone','cast')):
    """Three worn rings with the same cut across one face of the stone."""
    n=rng.randint(6,9)
    phase=rng.random()
    outline=[]
    for i in range(n):
        a=phase+tau*i/n
        outline.append((min(.41,cos(a)*.5)*w,sin(a)*.5*d))
    slope=rng.uniform(-.38,.39)
    def ring(radius,base,shift):
        return [(x+dx*radius+shift*w,h*(base+(.084 if base<0 else slope)*dx/w+.066*rng.random()),
                 z+dz*radius+.144*d*shift) for dx,dz in outline]
    a,b,c=ring(1,-.061,0),ring(rng.uniform(.79,1.06),rng.uniform(.427,.657),-.023),ring(
          rng.uniform(.391,.773),.901,rng.uniform(-.194,.177))
    for i in range(n):
        for low,high,tone in [(a,b,0),(b,c,1)]:
            p,q,r,s=low[i-1],low[i],high[i],high[i-1]
            m.face([q,p,r],tones[tone])
            m.face([p,s,r],tones[tone+(1 if i%4==2 else 0)])
        m.face([c[i],c[i-1],(x,h*1.009,z)],tones[2])
    m.face(a,tones[0],(0,-1,0))


def cutting():
    for long in [False,True]:
        m=Form('outcrop' if long else 'split-rock',
               'Old road cutting' if long else 'Split erratic','works',
               'One exposed face, the rest sinking into the verge. Broken scree steps down to ankle height.',33,17)
        m.info['cover']=True
        rng=random.Random(273 if long else 22)
        stones=[(-.36,0,1.95,1.568,1.612),(.81,.061,1.076,.975,1.19),(-.825,.562,.986,.747,.912)]
        if long:
            stones=[(-1.704,-.131,1.778,1.204,1.352),(-.59,-.046,1.46,1.953,1.691),
                    (.768,.104,2.056,1.675,1.825),(1.978,-.259,1.285,1.064,1.417),
                    (.136,.714,1.197,.742,.831),(-1.133,.673,1.196,.848,.818)]
        for i,(x,z,w,h,d) in enumerate(stones):
            rock(m,rng,x,z,w,h,d,('basalt','stone','cast') if i%2 else ('cavity','basalt','stone'))
            m.hull(x-.024*w,z,.756*w,.73*d,.685*h)
            m.hull(x+.024*w,z,.552*w,.52*d,.248*h,.685*h)
        r=2.4 if long else 1.256
        for k in range(14):
            x,z=[(-r,.33),(r*.65,.814),(-r*.28,-.616)][k%3]
            scale=rng.uniform(.114,.689)
            rock(m,rng,x+rng.uniform(-.51,.33),z+rng.uniform(-.34,.412),
                 scale,scale*rng.uniform(.27,.876),scale*.75)
        # Moss pockets in the lee of the large faces.
        for x,z in [(-.472,.931),(.837,-.749),(.873,.727)]:
            for j in range(7):
                a=tau*j/7
                h=rng.uniform(.076,.368)
                m.face([(x-.071,.001,z),(x+.085,.004,z+.019),(x+h*cos(a),h,z+h*sin(a))],
                       'grass' if j%2 else 'moss')


def windthrow():
    m=Form('windthrow','Uprooted ash','green',
           'The root plate took two paving flags with it. The split crown offers concealment beyond the solid trunk.',-27,16)
    m.info['cover']=True
    rng=random.Random(71)
    root=[(-1.09,.138),(-.776,.026),(.639,.018),(1.044,.308),(.927,.822),
          (.712,1.532),(.4,1.688),(.059,1.984),(-.61,1.794),(-1.117,.913)]
    rim=[(-2.02-y*.19+rng.uniform(-.122,.066),y,z) for z,y in root]
    for i,p in enumerate(rim):
        a=rim[i-1]
        m.face([a,p,(-1.557,.695,-.012)],'bark' if i%3 else 'raw',(1,0,0))
        m.face([p,a,(-2.537,.78,-.091)],'raw' if i%3 else 'bark',(-1,0,0))
    for i in range(10):
        a=i*tau/10+rng.uniform(-.236,.278)
        u,v=cos(a),sin(a)
        y,z=.893+u*rng.uniform(.88,1.329),v*rng.uniform(.913,1.329)
        tip=(rng.uniform(-2.969,-2.12),max(.073,y),z)
        mid=(-2.446+.239*v,.818+.642*u,.664*v)
        bend=(tip[0]-.077,max(.086,y-.237),.75*z+.179*u)
        limb(m,[(-2.474,.712,.186),mid,bend,tip],[.204,.119,.058,.013],5)
        m.rod(bend,(tip[0]-.193,max(.032,bend[1]-.193),z-.262),.057,'bark',5,.013)
        limb(m,[(-1.048,.748,.019),(-1.755,.697+.434*u,.467*v),
               (-2.254,.771+.651*u,.949*v)],[.177,.127,.031])
    # Pressure side compressed, long bark scar on the upper face.
    limb(m,[(-1.989,.806,.014),(-1.307,.719,-.058),(.264,.509,.036),(1.464,.327,.081),
            (2.706,.223,-.108)],[.531,.433,.355,.297,.196],9)
    m.face([(-1.132,1.096,.104),(-.786,1.059,-.059),(-.332,.964,.045),(.674,.809,.126),
            (.422,.819,.233),(-.572,.969,.277)],'cut',(0,1,0))
    for j in range(9):
        a=tau*j/9
        y,z=.223+.161*cos(a),-.108+.161*sin(a)
        m.rod((2.491,y,z),(2.738+.391*rng.random(),y+.076*cos(a),z+.119*sin(a)),
              .094,'wood' if j%3 else 'cut',4,.007)
    m.rod((2.46,.224,-.097),(2.74,.223,-.108),.157,'cut',8,.118)
    # The crown is deliberately sparse. Leave a sightline over the middle.
    crown=Crown()
    for j,(x,y,z) in enumerate([(1.033,1.113,-.873),(1.733,.671,.761),(2.283,.951,-.313),
                                 (2.713,1.318,.245),(2.558,.576,-.945)]):
        limb(m,[(x-.859,.436,.024),(x-.525,.539+.225*y,z*.72),(x,y,z)],[.121,.071,.016])
        broadleaf(crown,rng,x,y,z,.653 if j%2 else .834,.495,j,j*.971)
    tuft_tones=['pine','moss','sage']
    for j,(face,tone,part) in enumerate(crown.faces):
        with m.part(part):
            m.face(face,tuft_tones[j%3] if tone=='moss' and j%7<3 else tone)
    for j in range(3):
        z=-.793+j*.711
        m.cut([(-1.782,.19),(-1.126,.018),(-.742,.029),(-.662,.136),
               (-1.229,.214),(-1.749,.63-j*.083)],z-.297,z+.241,'basalt',edge='stone')
    for j in range(9):
        rock(m,rng,-1.883+.832*rng.random(),rng.choice([-1,1])*rng.uniform(.673,1.145),
             .351,rng.uniform(.172,.431),.29)
    m.hull(-2.071,0,.617,1.833,1.168)
    m.hull(-2.089,0,.552,1.142,.588,1.168)
    m.hull(-1.558,0,.589,.846,1.192)
    m.hull(-.729,0,1.069,.701,1.017)
    m.hull(.286,.019,.986,.59,.801)
    m.hull(1.264,.044,1.02,.486,.596)
    m.hull(2.246,-.023,.962,.396,.452)


def stump():
    m=Form('split-stump','Lightning split','green',
           'Charred heartwood, bleached splinters and a skirt of exposed roots.',51,13)
    m.info['cover']=True
    rng=random.Random(19)
    m.rod((0,0,0),(-.074,.913,.011),.576,'bark',9,.381)
    for i in range(9):
        a=tau*i/9
        u,v=cos(a),sin(a)
        foot=(.374*u,.558,.354*v)
        h=rng.uniform(.919,1.758)
        m.rod(foot,(u*.355-.154,h,v*.389),.174,'raw' if i%3 else 'tyre',5,.04)
        m.rod((u*.226,.647,v*.246),(u*.194-.151,h-.078,v*.243),.144,'cut',5,.024)
        limb(m,[foot,(u*.516,.193,v*.554),(u*rng.uniform(.818,1.165),.022,v*.899)],[.148,.154,.031])
    m.hull(-.047,0,.907,.891,.94)
    m.hull(-.092,0,.624,.622,.328,.94)
def tree_bed():
    m=Form('tree-bed','Split tree planter','kerb',
           'Four concrete kerbs, one split by roots. A strip of old safety paint survives on the chipped end.',32,22)
    m.info['cover']=True
    m.box(0,0,0,1.356,.393,1.281,'raw')
    for s in (-1,1):
        m.box(s*.739,0,0,.134,.472,1.289,'stone')
        m.box(s*.736,.472,0,.17,.081,1.302,'cast')
        m.box(s*.739,.077,0,.157,.089,1.301,'basalt')
        m.box(s*.469,.457,-.717,.224,.048,.042,'amber')
    m.box(0,0,-.718,1.611,.472,.139,'stone')
    m.box(0,.472,-.718,1.631,.081,.17,'cast')
    for a,b in [(-.806,-.245),(-.199,.806)]:
        m.cut([(a,0),(b,0),(b,.301),(b-.092,.478),(a+.027,.461),(a,.257)],
              .622,.775,'stone',edge='basalt')
        m.box((a+b)/2,.461,.709,b-a-.074,.081,.184,'cast')
    m.plate(.368,.337,.788,.427,.07,'yellow')
    m.plate(.707,.337,.788,.116,.07,'tyrechalk')
    m.rail((-.491,.408,.711),(.217,.305,.731),.032,'rust')
    for i in range(17):
        a=tau*i/17
        x,z=.589*cos(a),.538*sin(a)
        m.face([(x-.122,.39,z),(x+.084,.383,z+.034),(x+.149*cos(a),.55+.162*sin(5*a),z+.143*sin(a))],
               'grass' if i%3 else 'moss')
    m.hull(0,0,1.615,1.526,.544)
