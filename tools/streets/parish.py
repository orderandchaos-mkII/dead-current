"""Structures from the fen farms and the parish burial ground."""
from math import cos, sin, tau, pi
from form import Form


def kiln():
    """Two charging doors, a separate hearth, and one flue per cylinder.
    Design plate in art/districts/after-dark/ember.png. +Z loads the retort.
    """
    m=Form('kiln','Charcoal kiln','parish','The alder goes in through the round doors. The line on the control screen matches the rhythm on the dead frequency.',-34,13)
    # The transport skid carries the drum chassis and the ash drawer.
    m.box(0,0,.03,5.49,.241,6.318,'shadow')
    for side in [-1,1]:
        x=side*2.643
        m.box(x,.034,.017,.286,.36,6.476,'steel')
        m.plate(x,.082,3.261,.17,.198,'ink')
    m.box(0,.051,3.207,5.115,.223,.128,'zinc')
    m.box(0,.198,-.105,5.146,2.783,5.973,'shadow')
    for j in range(6):
        z=2.814-j*.995
        m.cut([(-2.73,.598),(-2.511,.271),(2.511,.271),(2.73,.598),
               (2.73,2.653),(2.279,3.107),(-2.279,3.107),(-2.73,2.653)],
              z-.977,z,'teal',edge='teal' if j%2==0 else 'glass',rear='teal')
    # Rolled door rings with compression dogs and one hinged locking beam.
    for side in [-1,1]:
        x=side*1.293
        m.sleeve([(2.797,1.188,'ink'),(2.957,1.188,'ink'),(3.019,1.127,'zinc'),
                  (3.019,1.063,'shadow'),(3.113,1.063,'shadow'),(3.143,.966,'zinc')],
                 20,lambda z,a,b:(x+a,1.694+b,z))
        m.flat([(x+.967*cos(tau*i/20),1.694+.967*sin(tau*i/20)) for i in range(20)],3.143,'steel')
        for i in range(8):
            a=i*pi/4
            p,q=x+.899*cos(a),1.694+.899*sin(a)
            m.plate(p,q-.029,3.15,.058,.058,'base')
        for sign in [-1,1]:
            y=1.694+sign*1.044
            m.box(x-.02,y-.173,3.086,.22,.352,.236,'cab')
            m.plate(x-.02,y-.041,3.209,.082,.082,'ink')
        m.box(x,1.544,3.205,2.251,.302,.14,'cab',edge='red')
        for offset in [-.543,.543]:
            m.box(x+offset,1.423,3.237,.169,.544,.181,'metal')
            for y in [1.49,1.908]:
                m.plate(x+offset,y-.029,3.335,.059,.058,'ink')
        m.box(x+side*1.152,1.307,3.081,.174,.826,.389,'red')
        m.rod((x+side*1.147,1.261,3.194),(x+side*1.147,2.172,3.194),.119,'zinc',8)
        m.rail((side*2.268,.236,3.022),(side*2.271,1.517,2.722),.126,'steel')
        # Open flue lips, collars and return pipe over the rear chamber.
        x=side*1.14
        m.box(x,3.061,-1.892,.766,.145,.842,'steel')
        m.sleeve([(3.18,.335,'steel'),(3.439,.335,'shadow'),(3.511,.255,'zinc'),
                  (4.286,.255,'steel'),(4.307,.299,'ink'),(4.391,.299,'zinc'),
                  (4.391,.22,'zinc'),(4.212,.22,'ink')],10,lambda y,a,b:(x+a,y,-1.891-b))
        m.face([(x+.221*cos(tau*i/10),4.211,-1.891-.221*sin(tau*i/10)) for i in range(10)],'ink')
        m.chain([(x,3.201,-1.55),(x,3.291,-1.427),(x,3.291,.89),(x,3.207,1.065),(x,3.,1.065)],.091,'zinc',5)
    # A sight slot into the bed of coals sits BELOW the log chambers.
    m.cut([(-.677,.24),(.677,.24),(.677,.651),(.491,.839),(-.491,.839),(-.677,.651)],2.802,3.285,'steel',edge='shadow')
    m.box(0,.301,3.306,1.126,.309,.063,'ink')
    m.plate(0,.374,3.344,.978,.15,'red')
    for j in range(16):
        x=(j-7.5)*.057
        y=.441+.032*sin(j*3.7)
        m.flat([(x-.038,y),(x-.013,y-.035),(x+.027,y-.034),(x+.032,y+.022),(x-.009,y+.049)],3.357,['led','salmon','amber','led','led'][j%5])
    for x in [-.448,.448]:
        m.plate(x,.673,3.292,.071,.072,'ink')
    # Side access, hinged rain hood, cathode ray pyrometer and service loops.
    for x in [-2.746,2.746]:
        m.box(x,1.196,-1.914,.083,1.064,1.312,'ink')
        for j in range(4):
            m.box(x*1.021,1.263+j*.229,-1.912,.094,.049,1.211,'zinc')
    m.box(2.812,.645,1.174,.185,1.676,1.736,'steel')
    m.box(2.958,1.114,1.174,.314,1.116,1.554,'shadow')
    m.box(3.123,1.492,1.461,.053,.59,.809,'fuel')
    for i in range(25):
        y=1.773+.103*sin(i*.827)*sin(i*4.341)
        u=1.773+.103*sin((i+1)*.827)*sin((i+1)*4.341)
        z=1.1+i*.028
        m.face([(3.162,y-.012,z),(3.162,y+.012,z),(3.162,u+.012,z+.028),(3.162,u-.012,z+.028)],'glow')
    for j in range(3):
        for i in range(2):
            y,z=1.522+j*.226,.593+i*.219
            m.face([(3.13,y-.045,z-.045),(3.13,y+.045,z-.045),(3.13,y+.045,z+.045),(3.13,y-.045,z+.045)],'salmon' if j<2 else 'amber')
    for j in range(5):
        m.box(3.132,1.239,.618+j*.262,.102,.112,.153,'cab' if j<2 else 'cast')
    m.cut([(-.044,2.618),(.0,2.744),(2.342,2.744),(2.402,2.618)],2.691,3.601,'metal',axis=0,edge='steel')
    m.box(3.303,2.547,1.195,.103,.08,1.66,'led')
    for z in [.126,2.24]:
        m.rail((2.697,2.076,z),(3.518,2.654,z),.066,'steel')
    for i in range(3):
        z=.78+.328*i
        m.chain([(3.,1.125,z),(3.084,.591,z),(2.908,.321,z-.081),(2.479,.32,z-.129)],.049,'ink',6)
    m.info['light']=[3.482,2.44,1.191,1]
    m.hull(0,.018,5.467,6.325,3.093)
    m.hull(2.936,1.174,.415,1.72,2.261)
    for side in [-1,1]:
        m.hull(1.14*side,-1.891,.588,.588,1.323,3.061)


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
