"""Structures from the fen farms and the parish burial ground."""
from math import cos, sin, tau, pi
from form import Form


def kiln():
    m=Form('kiln','Charcoal kiln','parish','A stack for burning alder. The new bricks are pale and the crown has turned black. Some burns have gone on for years.',-29,14)
    # Stagger the vertical joints and let the upper courses burn away to soot.
    courses=[(0,3.28),(.55,3.20),(.89,3.14),(1.23,3.05),(1.56,2.93),(1.89,2.76),
             (2.18,2.56),(2.47,2.31),(2.74,2.02),(2.99,1.68),(3.21,1.23),(3.34,.67)]
    for i,((h,r),(y,v)) in enumerate(zip(courses,courses[1:])):
        def p(a,height=0,radius=0):
            return (radius*sin(a),height,radius*cos(a))
        m.rod((0,h,0),(0,y,0),r-.044,'bark',28,v-.044,False)
        for j in range(24):
            angle=tau*(j+.5*(i%2))/24
            a=angle-.126
            b=angle+.126
            stones=['stone','cast','base','dust'] if i==0 else ['wood','brick','rust','brick','red'] if i<8 else ['basalt','cavity','bark']
            c=stones[(73*j+3*i+j//5)%len(stones)]
            t=.01 if i else .04
            m.face([p(a,h,r),p(b,h,r),p(b,y-.018,v+t),p(a,y-.018,v+t)],c)
            m.face([p(a,y-.018,v+t),p(b,y-.018,v+t),p(b,y,v-.081),p(a,y,v-.081)],'raw' if i else 'base')
    m.rod((0,3.29,0),(0,3.52,0),.723,'basalt',12)
    m.rod((0,3.517,0),(0,4.056,0),.531,'shadow',12)
    for i in range(6):
        x=.551*sin(tau*i/6)
        z=.551*cos(tau*i/6)
        m.box(x,3.515,z,.15,.52,.15,'cast')
    m.rod((0,4.027,0),(0,4.391,0),.799,'cab',10,.076)
    def arch(j,r):
        return (cos(pi*j/11)*r,.25+sin(pi*j/11)*r)
    for j in range(11):
        m.cut([arch(j+.035,.938),arch(j+.035,1.326),arch(j+.965,1.326),arch(j+.965,.938)],2.56,3.49,'dust' if j%3 else 'stone',edge='base')
    for s in [-1,1]:m.box(s*1.125,0,3.02,.386,.25,.948,'base')
    m.cut([(.96,0)]+[arch(j,.96) for j in range(12)]+[(-.96,0)],3.035,3.378,'tyre')
    m.flat([(-.834,.015),(-.676,.472),(-.541,.325),(-.277,.731),(-.152,.563),(.016,.86),(.129,.409),(.316,.603),(.49,.326),(.651,.458),(.803,.048)],3.394,'cab')
    m.flat([(-.68,.02),(-.425,.308),(-.304,.174),(-.068,.502),(.057,.31),(.212,.437),(.592,.026)],3.409,'led')
    m.info['light']=[0,.524,3.689,1]
    for z,w,d,h in [(0,5.967,2.14,2.515),(0,4.802,4.208,2.888),(0,3.128,5.522,2.626),(.17,2.59,6.439,1.636)]:
        m.hull(0,z,w,d,h)


def windpump():
    m=Form('windpump','Farm windpump','parish','The red vane used to point to the sea. A padlocked flywheel keeps it turned to the road.',-23,6)
    for i in range(4):
        a=i*pi/2
        def beam(x,h,z):
            w=1.458-h*.163
            return (w*(x*cos(a)+z*sin(a)),h,w*(z*cos(a)-x*sin(a)))
        x,_,z=beam(1,0,1)
        m.rod((x,0,z),(x,.653,z),.665,'cast',4,.431)
        m.rail(beam(1,.464,1),beam(1,6.369,1),.228,'teal')
        m.hull(x*.83,z*.83,.746,.746,3.603)
        for lo,hi in [(1.141,3.397),(3.397,5.534)]:
            m.rail(beam(-1,lo,1),beam(1,lo,1),.197,'spruce')
            m.rail(beam(-1,lo,1),beam(1,hi,1),.139,'pine')
            m.rail(beam(1,lo,1),beam(-1,hi,1),.139,'marine')
    m.box(0,5.513,0,1.837,.26,1.837,'dust')
    m.box(0,5.771,0,1.529,1.019,1.529,'teal')
    m.rod((0,6.713,0),(0,7.517,0),1.479,'tide',4,.126)
    m.rod((0,6.42,0),(0,6.42,1.326),.251,'base',8)
    m.hull(0,0,1.618,1.624,4.178,2.623)
    m.rail((0,6.472,-.247),(4.984,6.949,-.247),.157,'steel')
    m.cut([(3.058,6.325),(3.058,7.129),(5.02,7.934),(5.02,5.869)],-.341,-.191,'cab',edge='rust')
    for i in range(15):
        theta=tau*i/15
        def v(r,a,z):return (r*cos(theta+a),6.42+r*sin(theta+a),z)
        m.rail(v(.305,0,1.231),v(2.612,0,1.231),.061,'steel')
        m.rail(v(1.007,0,1.207),v(1.007,tau/15,1.207),.078,'metal')
        l,r=-.173,.173
        m.face([v(1.06,l,1.096),v(2.697,l,.941),v(2.697,r,1.489),v(1.06,r,1.381)],'tide' if i%2 else 'bleached')
        m.rail(v(1.061,r,1.386),v(2.69,r,1.491),.066,'zinc')
        m.rail(v(2.69,r,1.491),v(2.69,l,.94),.081,'base')
    m.rod((0,6.42,1.11),(0,6.42,1.594),.49,'steel',12,.291)
    m.rod((0,6.42,1.588),(0,6.42,1.676),.222,'cab',8)


def wagon():
    m=Form('haycart','Hay cart','parish','A hand-painted cart from the co-operative. The sea has salted the fields all the way up to the back door.',39,19)
    m.box(0,.97,-.685,2.057,.189,3.301,'wood')
    m.box(0,.731,1.737,.265,.249,2.017,'teal')
    m.box(0,0,2.266,.414,.132,.501,'bark')
    m.box(0,.127,2.266,.143,.672,.149,'metal')
    m.rod((0,.844,2.571),(0,.844,2.993),.116,'steel',8)
    m.hull(0,-.68,2.029,3.29,2.19)
    m.hull(0,1.73,.279,1.681,.919)
    m.rod((-1.31,.677,-.858),(1.31,.677,-.858),.106,'steel',6)
    for s in [-1,1]:
        for i in range(3):
            y=1.12+.314*i
            m.box(s*1.019,y,-.682,.102,.298,3.38,'tide' if i else 'marine')
            m.box(0,y,-.682+s*1.644,1.961,.299,.098,'spruce')
        for z in (-2.321,-1.526,.093,.96):
            m.box(s*1.074,.949,z,.15,1.201,.129,'enamel')
            m.box(s*1.153,1.792,z,.098,.169,.11,'cab')
        x=s*1.206
        for start,end,r,c in [(.985,1.384,.688,'tyre'),(1.343,1.398,.516,'cab'),(1.396,1.437,.291,'tyre'),(1.432,1.476,.184,'rust')]:
            m.rod((start*s,.677,-.858),(end*s,.677,-.858),r,c,14)
        m.hull(x,-.858,.409,1.341,1.366)
        for i in range(4):
            def q(j,u):return (u,.72+.804*sin((j+1)*pi/6),-.858+.877*cos((j+1)*pi/6))
            m.face([q(i,x-.275),q(i,x+.275),q(i+1,x+.275),q(i+1,x-.275)],'metal',(0,1,0))
    for j in range(4):
        z=.483-.799*j
        m.rod((-.93,1.92,z),(.93,1.92,z),.585 if j%2 else .546,'reed',8)
        for i in range(6):
            x=-.796+i*.29
            m.rail((x,2.366,z+.32),(x+.231,2.578+(.024*i)% .13,z-.15),.099,'yellow' if i%3 else 'gold')
    m.hull(0,-.692,1.806,3.197,.357,2.17)


def graves():
    m=Form('graves','Family plot','parish','Three graves with the names chiseled off. The same inverted cross is cut into each stone.',-27,22)
    m.box(0,.004,0,3.491,.208,2.146,'moss')
    m.hull(0,0,3.471,2.123,.212)
    for s in [-1,1]:
        for i in range(6):m.box((i-2.5)*.584,0,s*1.115,.564,.239+(i%3)*.023,.281,'base' if i%3 else 'stone')
        for i in range(4):m.box(s*1.656,0,(i-1.5)*.488,.281,.276,.474,'cast')
    for x,h,t in [(-1.045,1.14,-.158),(0,1.528,.076),(1.113,.804,.183)]:
        def p(u,v):
            return (x+u+t*v,.176+v)
        if x:
            slab=[p(-.399,0),p(.399,0)]+[p(.399*cos(pi*j/8),h-.321+.321*sin(pi*j/8)) for j in range(9)]
            m.cut(slab,-.771,-.464,'cast' if x<0 else 'stone',edge='base')
        else:
            m.cut([p(-.423,0),p(.423,0),p(.306,.479),p(-.306,.479)],-.796,-.443,'cast')
            m.cut([p(-.152,.417),p(.152,.417),p(.152,h),p(-.152,h)],-.694,-.498,'dust')
            m.cut([p(-.481,.864),p(.478,.864),p(.478,1.119),p(-.481,1.119)],-.717,-.469,'cast')
        m.flat([p(-.032,h*.437),p(.032,h*.437),p(.032,h*.857),p(-.032,h*.857)],-.43,'basalt')
        m.flat([p(u,h*.584+v) for u,v in [(-.125,-.031),(.125,-.031),(.125,.031),(-.125,.031)]],-.429,'basalt')
        m.hull(x+h*t*.46,-.606,.819,.315,h,.203)
    for j in range(26):
        x=-1.539+j*73%293*.01
        z=-.429+j*53%135*.01
        for i in range(3):
            t=(i-1)*.142+.073
            m.face([(x-.068,.203,z),(x+.068,.203,z),(x+t,.609-.094*i,z+.099*i)],['grass','sage','pine'][i])


def votive():
    m=Form('votive','Wayside shrine','parish','A tiny photograph behind scratched glass, silk flowers and three fresh lights. A militiaman has scraped the faces out.',27,10)
    m.box(0,0,0,1.532,.425,.889,'cast')
    m.box(0,.421,-.272,1.287,1.601,.219,'teal')
    m.cut([(-.657,1.98),(.657,1.98),(0,2.716)],-.374,-.206,'pine')
    for s in [-1,1]:
        m.box(s*.601,.399,.049,.148,1.563,.694,'spruce')
        m.box(s*.604,.414,.416,.101,1.523,.101,'metal')
        for i in range(6):
            z=-.441+.182*i
            m.rail((s*.823,1.846,z),(0,2.731,z),.18,'wood' if i%2 else 'rust')
        m.rail((s*.837,1.833,.571),(0,2.761,.571),.161,'enamel')
    m.box(0,.627,.062,1.233,.147,.709,'cut')
    m.box(0,2.662,0,.101,.493,.095,'metal')
    m.box(0,2.91,0,.391,.102,.103,'metal')
    m.box(-.184,1.159,-.138,.537,.642,.109,'metal')
    m.plate(-.184,1.199,-.078,.453,.563,'shadow')
    for x,y in [(-.284,1.598),(-.084,1.525)]:
        m.rod((x,y,-.083),(x,y,-.05),.081,'base',7)
        m.flat([(x-.088,1.202),(x+.086,1.202),(x+.061,y-.097),(x-.058,y-.097)],-.048,'cast')
    m.rod((.308,.752,.042),(.308,1.137,.042),.091,'tide',7,.13)
    for i in range(5):
        x=.164+i*.07
        y=1.437+i*11%4*.06
        z=.103+.031*i
        m.rod((.303,1.071,.069),(x,y,z),.021,'sage',4)
        m.rod((x,y,z),(x,y+.098,z),.077,'pink' if i%2 else 'salmon',6,.091)
    for i in [-1,0,1]:
        x=i*.231-.086
        m.rod((x,.768,.277),(x,.951,.277),.093,'plum',9,.082)
        m.rod((x,.831,.277),(x,.906,.277),.102,'led',9)
        m.rod((x,.956,.277),(x+.026,1.054,.277),.057,'gold',5,.009)
    m.hull(0,0,1.492,.873,.416)
    m.hull(0,0,1.291,.838,1.88,.415)
    m.info['light']=[-.043,1.064,.641,1]


def trough():
    m=Form('trough','Sheep trough','parish','A pinhole in the rusted return has fed this bloom of duckweed through two winters.',27,22)
    m.box(0,.152,0,3.494,.437,.981,'moss')
    for s in [-1,1]:
        m.box(s*1.692,.379,0,.147,.518,1.103,'cast')
        m.box(0,.379,s*.469,3.261,.518,.164,'dust')
        m.cut([(-.761,0),(.761,0),(.547,.34),(-.547,.34)],s*1.108-.176,s*1.108+.176,'base',0,'cast')
    m.box(0,.582,0,3.324,.201,.801,'pine')
    for j in range(23):
        x=-1.417+(j*73%284)*.01
        z=-.299+(j*67%59)*.01
        m.rod((x,.78,z),(x,.789+j*.0006,z),.096 if j%2 else .056,'sage' if j%3 else 'bud',6)
    m.chain([(1.67,.782,0),(1.67,1.196,0),(1.55,1.329,0),(1.239,1.329,0),(1.111,1.214,0),(1.111,1.076,0)],.069,'marine',8)
    for x,y in [(1.67,.987),(1.111,1.072)]:
        m.rod((x,y,0),(x,y+.099,0),.099,'rust',8)
    m.hull(0,0,3.469,1.054,.892)


def parish():
    kiln()
    windpump()
    wagon()
    graves()
    votive()
    trough()
