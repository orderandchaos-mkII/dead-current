"""Waterside joinery and municipal fittings, ordered as on the art sheets."""
from math import sqrt,pi,sin,cos
from form import Form


def post(ident,title,group,note,w,h,colour):
    m=Form(ident,title,group,note,-31,14)
    m.info.update(column=w,rise=h)
    m.hull(0,0,w,w,h)
    for name,x,z in [('left',-1,0),('right',1,0),('back',0,-1),('front',0,1)]:
        m.port(name,(x*w/2,0,z*w/2),(x,0,z))
    # Extend the core to each face where the rails meet it. Recess all
    # trim on the ends. A turn needs exactly the same post as a straight.
    m.box(0,0,0,w,h,w,colour)
    return m


def links():
    p=post('cast-post','Concrete pier','links','The cap is flush so the pier can also turn a corner. The survey stripe faces the street.',.5,2.16,'cast')
    p.box(0,2.16,0,.485,.105,.485,'dust')
    p.box(0,2.265,0,.419,.032,.419,'stone')
    for s in (-1,1):
        p.plate(0,1.941,s*.26,.263,.068,'pink')
        p.plate(0,.222,s*.26,.231,1.377,'steel')
        for j in range(3):
            p.rod((0,.381+j*.53,s*.26),(0,.381+j*.53,s*.29),.034,'lip',5)
    p=post('steel-post','Enamel post','links','The four holes in the sole mark the post position. A band of old mint enamel catches the headlights.',.34375,2.173,'teal')
    p.box(0,2.173,0,.34,.046,.34,'rust')
    for s in (-1,1):
        p.plate(0,1.47,s*.182,.307,.212,'jade')
        p.plate(0,.265,s*.182,.262,.132,'fuel')
        p.plate(0,.001,s*.182,.33,.119,'steel')
        for u in (-.104,.104):p.plate(u,.043,s*.193,.044,.047,'zinc')
    p=post('wood-post','Tarred oak','links','A squared sleeper reclaimed from the siding. The pitch stains the buried foot.',.40625,2.157,'wood')
    for s in (-1,1):
        p.plate(0,1.741,s*.214,.392,.25,'orange')
        p.plate(0,0,s*.214,.396,.385,'bark')
        for x in (-.145,.08,.139):
            p.face([(x,.23,s*.222),(x+.028,.54,s*.222),(x,1.58-.8*x,s*.222)],'raw')
    p.box(0,2.157,0,.386,.036,.384,'cut')

    m=Form('brick','Kiln brick','links','Toothed brick bonds under a weathered coping. Pairs with either the concrete pier or the end wall of a loading bay.',-24,10)
    m.bay(3.5,'cast-post')
    m.box(0,0,0,3.5,2.05,.329,'base')
    for s in (-1,1):
        for row in range(9):
            a=-1.75
            for c in range(7):
                b=min(1.75,a+(.292 if not c and row%2 else 3.5/6))
                if b-a>.04:
                    m.plate((a+b)/2,.079+row*.216,s*.18,b-a-.02,.192,
                            ('rust','brick','brick','wood','brick')[(row*3+c)%5])
                a=b
    m.box(0,2,0,3.5,.13,.425,'dust')
    m.hull(0,0,3.5,.369,2.13)

    m=Form('guard-rail','Crash rail','links','Three separate rails let a player see across the drain. The sunken footing is the start of collision.',-24,13)
    m.bay(3.2,'rail-post')
    m.box(0,0,0,3.2,.13,.131,'zinc')
    for k in range(3):
        y=.13+k*.419
        m.cut([(-.061,y),(-.067,y+.204),(.072,y+.204),(.038,y+.101),(.072,y)],
            -1.6,1.6,'fuel',0,'steel')
        m.plate(0,y+.168,.07,3.2,.034,'tide')
        m.hull(0,0,3.2,.14,.208 if k else .334,y if k else 0)
        for x in (-1.478,1.478):
            m.rod((x,y+.108,.036),(x,y+.108,.096),.033,'lip',6)
    m=Form('log-crib','Roundwood crib','links','Three barked trunks per lift. Stack lifts at the mill or keep one at a low bank.',-25,12)
    m.bay(3.9,'wood-post')
    for j in range(3):
        y=.187+j*.374
        m.rod((-1.95,y,0),(1.95,y,0),.19,['cut','wood','cut'][j],8)
        with m.part('trim'):
            for s in (-1,1):
                for i in range(4):
                    x=-1.93+i*.84+.16*j
                    m.face([(x,y-.01,s*.195),(x+.2,y+.016,s*.195),(x+.631,y-.006,s*.195)],'raw')
    m.hull(0,0,3.9,.359,1.117)


def utilities():
    for grate in [False,True]:
        m=Form('grate' if grate else 'drain-straight','Trash rack' if grate else 'Plain barrel','utilities',
              'The bars span the dead end of an outfall. Line up the inlet with the last collar.' if grate else
              'Clear through the bore. The chocks sit on the dry side. Each end matches the flood main.',-38,11)
        z=.21 if grate else 1.78
        m.drain(-z,z)
        m.sleeve([(-z,1.165,None),(-z,1.323,'stone'),(-z+.072,1.36,'cast'),(z-.072,1.36,'cast'),
                  (z,1.323,'dust'),(z,1.165,'stone'),(-z,1.165,'cavity')],16,lambda a,u,v:(u,v+1.173,a))
        if grate:
            for j in range(-3,4):
                h=sqrt(1.183**2-(j*.29)**2)
                m.box(j*.29,1.173-h,.108,.084,2*h,.129,'teal')
                m.hull(j*.29,.108,.084,.129,2*h,1.173-h if j else 0)
            m.box(0,.71,.183,2.183,.117,.069,'fuel')
            for j in range(4):
                a=(j+.5)*pi/2
                m.rod((1.242*cos(a),1.173+1.242*sin(a),.202),
                      (1.242*cos(a),1.173+1.242*sin(a),.277),.083,'steel',7)
        else:
            for s in (-1,1):
                for offset in (-1,1):
                    m.cut([(s*x,y) for x,y in [(.668,0),(1.408,0),(1.252,.576),(1.12,.576)]],
                          offset*.913-.173,offset*.913+.173,'stone',edge='cast')
        for s in (-1,1):
            m.hull(1.155*s,0,.349,2*z,1.967)
            m.hull(.888*s,0,.27,2*z,.328,1.942)
        m.hull(0,0,1.525,2*z,.405,2.091)

    m=Form('flood','Flood plank','utilities','Tide marks on the face. The wider foot bears against the wharf. Use the concrete pier at each joint.',-29,13)
    m.bay(4,'cast-post')
    m.cut([(-.224,0),(-.174,.285),(-.125,2.132),(.125,2.132),(.174,.285),(.224,0)],-2,2,'cast',0,'stone')
    m.box(0,2.095,0,4,.084,.316,'dust')
    for s in (-1,1):
        m.plate(0,.054,s*.224,4,.223,'river')
        m.plate(0,.659,s*.18,4,.146,'tide')
        for j in range(11):
            m.plate(j*.366-1.832,.602,s*.191,.12+(j%3)*.074,.097+.1*((j+1)%3),'tide')
        for i in range(6):
            m.plate(-1.58,.74+.166*i,s*.209,.086 if i%2 else .19,.045,'bleached')
    m.hull(0,0,4,.342,2.16)

    p=post('rail-post','Reflector post','utilities','Red enamel shows the outside of a bend. The upper rail meets the cheek, below the reflector.',.28,1.463,'steel')
    for s in (-1,1):
        p.plate(0,1.212,.15*s,.133,.187,'pink')
        p.plate(0,.014,.15*s,.239,.176,'shadow')
    m=Form('line-pole','Line pole','utilities','Three porcelain cups carry the district power. The fuse is high enough to clear a passing lorry.',-36,12)
    m.rod((0,-.112,0),(0,7.193,0),.184,'wood',8,.128)
    m.hull(0,0,.31,.31,7.19)
    for j in range(3):
        m.rod((0,5.073+j*.118,0),(0,5.126+j*.118,0),.178,'steel',7)
    m.box(0,6.865,.127,2.8,.154,.192,'teal')
    for s in (-1,1):m.rail((0,5.91,.14),(s*.94,6.95,.14),.076,'steel')
    for j in (-1,0,1):
        x=1.094*j
        m.rod((x,7,.119),(x,7.367,.119),.061,'teal',6)
        for y in (7.108,7.231):
            m.rod((x,y,.119),(x,y+.079,.119),.119,'bleached',7,.093)
        for s in (-1,1):m.port(('feed' if s<0 else 'return')+str(j),(x,7.366,.119),(0,0,s))
    m.box(0,3.776,.273,.492,.758,.303,'zinc')
    m.box(0,3.814,.442,.407,.661,.056,'steel')
    m.plate(0,4.18,.48,.216,.099,'amber')
    m.chain([(0,3.776,.291),(0,3.342,.268),(-.24,3.262,.29),(-.309,4.217,.244),(-.241,4.25,.188)],.039,'shadow',4)
