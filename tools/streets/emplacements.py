"""Temporary cover. Dimensions include sag and the overlap between courses."""
from math import sin, cos, tau, copysign
from form import Form


def bag(m,x,y,z,width,seed,turn=False):
    c=['reed','metal','base','cast','metal'][seed%5]
    n=8
    h=.139
    def warp(d,u,v):
        # A settled sack has a broad bearing face and only the folded
        # corners pull in. Preserve the pinched ends at both seams.
        a=width*(.925*u-.383*v)*.555
        v=.383*u+.925*v
        a=copysign(abs(a)**.94,a)
        v=copysign(abs(v)**.75,v)
        b=y+v*h+.014*sin(seed*19)*u
        d+=.026*u*cos(seed)
        return (x+d,b,z-a) if turn else (x+a,b,z+d)
    m.sleeve([(-.264,.792,None),(-.166,1,c),(.181,1,c),(.252,.832,c)],n,warp)
    for s,d,r in [(1,.252,.832),(-1,-.264,.792)]:
        m.face([warp(d,r*cos(j*tau/n),r*sin(j*tau/n)) for j in range(n)],c,
               (s,0,0) if turn else (0,0,s))
    # Gathered ends with a dark running stitch, on alternating courses.
    if seed%2:
        m.face([warp(.265,u,v) for u,v in [(-.601,.143),(-.434,.253),(.58,.106),(.384,.008)]],
               'bronze',(1,0,0) if turn else (0,0,1))
    if seed%7==1:
        m.rod(warp(.258,.42,.09),warp(.323,.522,.207),.049,'wood',4,.019)


def sandbags():
    for code,name,courses,note in [
        ('row','Low sandbag wall',4,'Four low courses leave a view over the parapet from a crouch.'),
        ('high','Flood defence',7,'Seven courses tied into a pair of stakes beside the bridge drains.'),
        ('corner','Sandbag return',6,'A full-height return at the inspection desk.'),
    ]:
        m=Form('sandbag-'+code,name,'check',note,31,16)
        m.info['cover']=True
        corner=code=='corner'
        # Offset the joints. The short return sits on the left looking in.
        for j in range(courses):
            y=.121+j*.196
            n=3+j%2
            w=2.12/n
            for k in range(n):
                x=(k-.5*(n-1))*w
                bag(m,x,y,.027*sin(j*20+k),w,7*j+k)
            if corner:
                for k in range(2):
                    bag(m,-.784+.022*cos(j),y,-.585-.604*k,.626,31+j*3+k,True)
        top=.217+.196*(courses-1)
        m.hull(0,0,2.084,.48,top)
        if corner:m.hull(-.784,-.87,.476,1.262,top)
        if code=='high':
            for s in (-1,1):
                m.box(.69*s,0,-.328,.093,1.443,.078,'wood',edge='cut')
                for y in (.254,1.166):
                    m.box(.69*s,y,-.336,.103,.063,.096,'steel')
            m.box(0,.261,-.413,1.97,.118,.09,'cut')
            m.box(0,1.175,-.413,1.97,.118,.09,'cut')

    m=Form('sandbag','Tied sandbag','check','A single filled bag with the seam facing out.',-38,31)
    bag(m,0,.121,0,.799,1)
    m.hull(0,0,.745,.479,.211)

    m=Form('burst-sack','Burst sandbag','check',
           'The mouth of the upper sack split along the seam and the fill escaped.',-23,22)
    for j,z in enumerate((-.261,.237)):bag(m,0,.121,z,.841,j+2)
    bag(m,-.076,.313,.114,.747,1)
    m.plate(-.146,.241,.396,.294,.121,'raw')
    m.cut([(-.332,0),(-.296,.219),(-.212,.359),(-.052,.311),(.054,.128),(.282,.009)],
          .348,.463,'metal',edge='reed')
    m.rod((-.084,.009,.515),(-.084,.186,.515),.449,'metal',8,.186)
    for i in range(9):
        x=.501*cos(2.37*i)
        m.rod((x,0,.824+.177*sin(i)),(x,.039,.824+.177*sin(i)),.063,'reed',5,.026)
    m.hull(0,0,.807,.943,.387)

def watchtower():
    m=Form('watchtower','Double stair observation post','check',
           'Climb either end from beneath the platform. Knee walls on the road side leave a standing firing slit.',55,13)
    m.info['cover']=True
    # Dimensions of the shared trial::Stair switchback. The middle bay is
    # open below. No ladder teleport, door or extra pathfinding floor.
    deck=3.04
    center=2.78
    m.info['stairs']=[]
    def solid(x,y,z,w,h,d,c,tag=0,edge=None):
        m.box(x,y,z,w,h,d,c,edge)
        m.hull(x,z,w,d,h,y,tag)
    solid(0,deck-.166,0,2.755,.166,3.20,'steel',-3,'zinc')
    for sign in (-1,1):
        origin=sign*center
        m.info['stairs'].append([0,origin,sign,deck])
        def well(x,y,z,w,h,d,c,edge=None):
            solid(sign*x,y,origin+sign*z,w,h,d,c,-2,edge)
        # Side sheets and the back of each well. Keep the inner faces at
        # 1.08 and 1.18 to leave headroom above both half-landings.
        for side in (-1,1):
            x=side*1.12
            well(x,0,0,.08,deck+.24,2.36,'fuel','teal')
            well(x,deck+.24,0,.096,.074,2.36,'yellow')
            for t in (-1,1):
                m.box(1.216*side,0,origin+t*1.096,.126,deck+.504,.141,'steel')
                m.box(1.214*side,.142,origin+t*1.096,.159,.27,.183,'rust')
                m.box(1.213*side,0,origin+t*1.096,.313,.151,.334,'stone')
                m.rail((side*1.213,.399,origin+t*1.08),(side*1.213,2.781,origin-t*1.083),.089,'zinc')
            m.box(1.214*side,1.403,origin,.153,.133,2.319,'steel')
            m.box(1.225*side,1.391,origin,.169,.177,.192,'rust')
        well(0,0,1.216,2.318,deck+.18,.072,'teal')
        well(0,deck+.18,1.216,2.401,.077,.103,'yellow')
        # Lap the closing sheet 30 mm over the top riser. Keep the
        # inside of the well at -1.10 and the deck opening unchanged.
        well(-.547,.012,-1.155,1.066,deck-.171,.11,'teal')
        well(.547,deck,-1.137,1.066,.782,.08,'fuel')
        well(.547,deck+.782,-1.137,1.088,.097,.102,'yellow')
        well(0,1.391,.74,2.151,.159,.88,'steel')
        # The plate and the narrow contrasting nosings are individually visible.
        depth=1.48/8
        rise=(deck-.06)/16
        for lane in (1,-1):
            base=.06 if lane>0 else (deck+.06)/2
            for step in range(8):
                z=-.44+lane*(step-3.5)*depth
                high=base+(step+1)*rise
                well(.548*lane,high-rise-.053,z,1.028,rise+.053,depth,'steel','zinc')
                x=sign*.548*lane
                v=origin+sign*(z-lane*.098)
                tone='yellow' if step%4==0 else 'lip'
                m.plate(x,high-.022,v,1.031,.034,tone)
                m.face([(x+u,high+.012,v+sign*lane*w) for u,w in
                        [(-.515,0),(.515,0),(.515,.048),(-.515,.048)]],tone,(0,1,0))
        well(0,.071,-.44,.062,deck+.604,1.479,'teal')
        for x in (-.529,.529):
            m.box(x,1.793,origin+sign*1.271,.763,.373,.052,'rust')
            m.plate(x,1.845,origin+sign*1.314,.628,.258,'enamel')
            for j in range(3):
                u=x-.296+j*.187
                m.flat([(u,1.85),(u+.076,1.85),(u+.187,2.101),(u+.116,2.101)],
                       origin+sign*1.341,'cab')
        for x in (-.944,.944):
            m.box(x,1.111,origin+sign*1.289,.092,2.871,.104,'zinc')
            m.box(x,3.821,origin+sign*1.297,.129,.206,.128,'orange')
    # Road-facing parapets and an unglazed view all the way through.
    for s in (-1,1):
        x=s*1.329
        solid(x,deck,0,.119,1.068,3.215,'fuel',0,'tide')
        solid(x,deck+1.068,0,.159,.076,3.267,'yellow')
        m.box(x,deck+.237,0,.131,.161,3.228,'teal')
        for j in range(6):
            z=-1.35+.54*j
            m.box(x,deck+.267,z,.161,.532,.051,'steel')
        for t in (-1,1):
            solid(x,0,t*1.493,.141,5.336,.145,'steel')
            m.box(x,.276,t*1.482,.193,.658,.186,'tide')
            m.box(x,.011,t*1.487,.312,.265,.316,'cast')
        m.box(x,5.211,0,.181,.195,3.397,'teal')
        m.box(x,5.147,0,.223,.072,1.658,'bleached')
    solid(0,5.368,0,3.32,.156,3.932,'fuel',0,'teal')
    for s in (-1,1):
        m.box(1.665*s,5.413,0,.078,.197,3.971,'rust')
        m.box(0,5.412,1.988*s,3.395,.181,.081,'tide')
    for j in range(5):m.box(-1.414+.707*j,5.524,0,.077,.052,3.916,'zinc')
    # Period relay whip and aircraft warning light.
    m.box(-1.229,5.538,-1.144,.234,.197,.201,'tyre')
    m.rod((-1.229,5.735,-1.144),(-1.181,7.244,-1.161),.033,'zinc',5,.013)
    m.rod((1.139,5.526,1.241),(1.139,5.792,1.241),.101,'steel',7)
    m.rod((1.139,5.792,1.241),(1.139,5.991,1.241),.084,'led',7,.061)
