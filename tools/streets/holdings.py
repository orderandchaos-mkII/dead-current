"""Farm outbuildings, orchard stock, dry stone boundary and split gate."""
from math import sin, cos, tau
import random
from form import Form
from green import limb, cluster
from links import post


def holdings():
    m=Form('implement-shed','Implement shed','holdings',
        'A bay for a tractor and a dry stack of straw. The open side faces the yard.',-24,11)
    for s in (-1,1):
        for z in (-1.93,1.93):
            m.box(3.064*s,0,z,.453,.415,.417,'base')
            m.box(3.064*s,.373,z,.21,2.764,.232,'cut')
            m.hull(3.064*s,z,.262,.268,3.207)
            m.rail((3.065*s,2.161,z),(s*2.026,3.17,z),.161,'cut')
            m.rail((3.065*s,2.254,z),(s*3.065,3.132,z*.493),.132,'wood')
        m.cut([(-1.995,3.146),(-1.995,3.268),(0,4.241),(1.995,3.268),
               (1.995,3.146)],3.062*s-.09,3.062*s+.09,'wood',axis=0)
        for i in range(12):
            m.box(3.041*s,.079,-1.704+.311*i,.126,3.128,.296,'fuel' if i%4 else 'pine')
        m.box(0,3.056,1.949*s,6.438,.192,.209,'wood')
        m.hull(3.062*s,0,.224,3.838,3.184)
        m.cut([(0,4.243),(0,4.398),(s*2.377,3.214),(s*2.377,3.031)],-3.427,3.427,'red',axis=0,edge='cab')
        for i in range(17):
            x=(i-8)*.419
            m.rail((x,4.396,0),(x,3.196,s*2.398),.087,'salmon' if i%5 else 'metal')
    for i in range(8):
        m.box(0,i*.382,-1.937,5.958,.367,.141,'bark' if i%3 else 'wood')
    for i in range(3):
        x,z=2.111,-1.064+.781*i
        h=3 if i!=1 else 2
        for j in range(h):
            m.box(x,j*.511,z,1.419,.507,.764,'reed' if (i+j)%3 else 'cut')
            for u in (-.437,.437):m.box(x+u,j*.511,z,.031,.515,.795,'raw')
        m.hull(x,z,1.428,.774,h*.511)
    m.hull(0,-1.943,6.126,.183,3.114)
    m.hull(0,0,6.481,4.471,.754,3.126)
    m.info['awning']=[6.34,4.17]

    m=Form('rolls','Straw rolls','holdings',
        'Cut ends to the wind. Twine holds the last bales together at the edge of the field.',-28,12)
    for x,z in ((-.866,.38),(.862,-.438)):
        def roll(a,b,r,c):
            m.rod((x,.824,z+a),(x,.824,z+b),r,c,14)
        roll(-.824,.824,.847,'reed')
        for s in (-1,1):
            roll(s*.416-.027,s*.416+.021,.871,'raw')
            for j,(r,c) in enumerate(((.724,'cut'),(.577,'reed'),(.392,'cut'),(.223,'reed'),(.094,'wood'))):
                a=.809+j*.017
                roll(a*s,(a+.039)*s,r,c)
        for j in range(7):
            a=(j+.5)*tau/14
            def at(t,r,z0):return x+r*cos(t),.824+sin(t)*r,z+z0
            m.face([at(a,.846,-.756),at(a+.037,.855,.23),at(a-.073,.849,-.109)],'metal')
        m.hull(x,z,1.571,1.646,1.578)

    m=Form('windfalls','Apple pallet','holdings',
        'The picking trays are full. Half of the bottom row has already turned.',-22,16)
    for x in (-.506,0,.506):
        m.box(x,0,0,.121,.121,.832,'wood')
    for i in range(4):m.box(0,.121,(i-1.5)*.207,1.249,.078,.198,'cut')
    rng=random.Random(307)
    for i in range(2):
        y=.199+.386*i
        for j in (-1,1):
            x=.309*j
            c='enamel' if i+j==1 or i+j==0 else 'tide'
            m.box(x,y,0,.52,.062,.728,'wood')
            for s in (-1,1):
                for k in range(3):
                    m.box(x,y+.121*k,.356*s,.579,.107,.051,c)
                    m.box(x+s*.257,y+.121*k,0,.051,.107,.659,c)
                for a in (-1,1):m.box(x+s*.222,y,.299*a,.064,.379,.066,'wood')
            m.plate(x+.179,y+.029,.399,.091,.207,'salmon')
            m.plate(x,y+.279,.399,.184,.049,'raw')
            if i==0:
                m.box(x,y+.21,0,.483,.112,.585,'grass')
                continue
            for u in range(3):
                for v in range(4):
                    a=x+(u-1)*.137
                    b=(v-1.5)*.156
                    h=y+rng.uniform(.317,.376)
                    m.rod((a,h-.079,b),(a,h,b),.039,'sage',5,.081,False)
                    m.rod((a,h,b),(a,h+.066,b),.081,rng.choice(['bud','bud','amber']),5,.038)
    m.hull(0,0,1.223,.839,1.034)

    m=Form('coop','Poultry house','holdings',
        'An empty run with a slatted ramp. A thin patch of wire remains over the inspection hatch.',-27,10)
    for x in (-.858,.858):
        for z in (-.656,.656):
            m.box(x,0,z,.334,.16,.329,'cast')
            m.box(x,.16,z,.178,.622,.178,'wood')
    m.cut([(-.949,.694),(.949,.694),(.949,1.991),(0,2.724),(-.949,1.991)],
          -.769,.769,'enamel',edge='metal')
    m.box(0,.687,0,1.931,.304,1.579,'tide')
    for j in range(8):
        x=(j-3.5)*.235
        m.plate(x,.885,.818,.027,1.66-.731*abs(x),'wood')
    for s in (-1,1):
        m.cut([(0,2.711),(s*1.171,1.825),(s*1.171,1.992),(0,2.929)],
              -.983,.993,'fuel',edge='pine')
        for j in range(4):
            x=s*(j+.5)*.289
            m.box(x,2.931-.793*abs(x),0,.144,.065,2.012,'sage')
    m.plate(-.509,1.311,.84,.568,.56,'ink')
    for i in range(4):
        m.plate(-.692+.122*i,1.311,.861,.038,.564,'zinc')
        m.plate(-.509,1.414+.125*i,.861,.568,.034,'zinc')
    m.box(.39,.746,.844,.694,.897,.082,'wood')
    m.plate(.393,.783,.903,.566,.747,'shadow')
    m.cut([(.872,.779),(.872,.662),(2.31,.004),(2.402,.063)],.058,.727,'cut',axis=0)
    for j in range(5):
        m.box(.392,.678-.131*j,1.099+.279*j,.672,.069,.087,'wood')
    m.hull(0,0,1.879,1.568,2.199)
    m.hull(.393,1.421,.649,1.301,.484)

    m=Form('field-stone','Field stone','holdings',
        'Long flat stones on top. The footing follows the line between field piers.',-22,16)
    m.bay(3.48,'field-pier')
    for row in range(4):
        a=-1.74
        y=row*.321
        for j in range(6):
            if a>=1.74:break
            b=min(1.74,a+rng.uniform(.688,1.128))
            if b>1.347:b=1.74
            z=rng.uniform(.251,.298)
            m.cut([(a,y+.063),(a+.046,y),(b-.119,y),(b,y+.067),(b,y+.231),
                   (b-.139,y+.316),(a+.068,y+.318),(a,y+.253)],-z,z,
                  rng.choice(['cast','stone','base','stone']),edge='basalt')
            if row==3 or (j+row*2)%5==0:
                m.cut([(a+.088,y+.311),(b-.108,y+.305),(b-.207,y+.372),(a+.22,y+.399)],
                      -z+.086,z+.016,'grass',edge='sage')
            a=b
    m.hull(0,0,3.479,.552,1.308)
    m=post('field-pier','Stone gatepost','holdings',
           'A single square stone carries the strap hinges. The hinge and bolt sit on the field face.',
           .640625,1.58,'cast')
    m.box(0,1.521,0,.633,.158,.633,'stone')
    for y in (.358,1.23):
        m.box(0,y,.351,.385,.143,.091,'rust')
        m.box(.189,y-.064,.347,.094,.245,.116,'cab')
    m=Form('field-gate','Stock gate','holdings',
        'A diagonal brace takes the weight off the catch. The old iron straps are painted red.',-22,13)
    m.bay(3.369,'field-pier')
    for s in (-1,1):m.box(s*1.522,.099,0,.196,1.398,.213,'wood')
    for i in range(4):m.box(0,.189+i*.361,.099,3.314,.189,.142,'pine')
    m.rail((-1.504,.315,.191),(1.477,1.376,.191),.143,'cut')
    for y in (.337,1.186):m.box(-1.429,y,.198,.513,.129,.07,'red')
    m.hull(0,0,3.248,.279,1.472)

    m=Form('apple','Crooked apple','holdings',
        'Two trunks have grafted together above the roots. Only the ends of the boughs still blossom.',-29,9)
    m.info['trunk']=[.564,1.91]
    limb(m,[(0,-.113,0),(-.062,.61,.086),(-.521,1.241,.084),(-.358,1.85,0),
            (.478,2.586,.06),(.526,3.048,.091),(1.319,3.498,.148)],[.459,.313,.256,.231,.181,.112,.055],7)
    for j in range(6):
        a=j*tau/6+.079
        limb(m,[(0,.26,0),(.421*cos(a),.159,.427*sin(a)),(.99*cos(a),-.025,.943*sin(a))],[.211,.136,.051])
        x,z=.405+cos(a)*1.886,sin(a)*1.467
        y=3.174+.586*cos(2.49*j)
        limb(m,[(.122,2.258,0),(.372+.613*cos(a),2.456,.683*sin(a)),
                (x-.176,y-.272,z),(x,y,z)],[.125,.107,.072,.036])
        cluster(m,rng,x,y+.24,z,1.127,.932,.949,['fir','moss','pine'])
        with m.part('shoot'):
            for k in range(6):
                t=k*tau/6+a
                u=x+1.027*cos(t)
                v=z+.829*sin(t)
                m.rod((u,y+.147,v),(u+.037,y+.289,v+.083),.091,'salmon' if k%3 else 'bleached',4,.054)
    cluster(m,rng,.419,4.248,.044,1.487,.896,1.287,['fir','pine','sage'])
