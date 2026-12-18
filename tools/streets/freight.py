"""Siding, dock and motor pool pieces. The carrier is modular along X."""
from math import sin, cos, tau
from form import Form


def hoop(m,x,y,z,r,n,fraction=1):
    for j in range(round(n*fraction)):
        def p(k):return x+r*sin(k*tau/n),y,z+r*cos(k*tau/n)
        m.rod(p(j),p(j+1),.047,'steel',5,cap=False)


def freight():
    m=Form('freight-box','Bonded container','freight',
        'Riveted corner blocks and two locking bars per leaf. The pale band marks the west line.',-56,13)
    m.box(0,.028,0,2.28,2.486,5.996,'rust')
    for s in (-1,1):
        for z in (-2.957,2.957):
            m.box(s*1.128,.046,z,.163,2.462,.141,'red')
            for y in (0,2.407):
                m.box(s*1.121,y,z,.215,.184,.168,'salmon')
                m.plate(s*1.126,y+.061,z+.101,.116,.054,'raw')
        for y in (.057,2.383):
            m.box(s*1.151,y,0,.123,.157,5.781,'cab')
        for j in range(24):
            z=(j-11.5)*.238
            m.box(1.16*s,.213,z,.083,2.172,.157,'cab' if j%5 else 'brick')
            def p(t,h):return (s*1.217,1.029-.237*t+h,t)
            m.face([p(z-.085,0),p(z+.085,0),p(z+.085,.524),p(z-.085,.524)],'frost',(s,0,0))
        x=.556*s
        m.box(x,.126,3.015,1.046,2.315,.081,'cab')
        for j in range(4):
            m.plate(x,.199+j*.569,3.064,.965,.476,'brick')
        for u in (s*.285,s*.827):
            m.rod((u,.174,3.117),(u,2.423,3.117),.036,'zinc',6)
            for y in (.218,.953,1.693,2.338):
                m.box(u,y,3.123,.162,.071,.115,'steel')
            m.box(u-.132,.953,3.202,.338,.051,.079,'lip')
    for i in range(12):
        m.box(0,2.489,(i-5.5)*.466,2.252,.076,.259,'brick')
    m.hull(0,0,2.409,6.1,2.579)

    m=Form('weigh-office','Weighbridge cabin','freight',
        'Open at the back. The counter faces the scales so a clerk could see the driver and the dial.',-29,12)
    m.box(0,0,0,2.841,.117,2.506,'cast')
    for x in (-1.281,1.281):
        m.box(x,.115,0,.114,1.102,2.343,'fuel')
        m.hull(x,0,.132,2.314,1.238)
        for z in (-1.116,1.116):
            m.box(x,.116,z,.144,2.427,.134,'wood')
            m.hull(x,z,.141,.138,1.258,1.208)
        m.box(x,1.159,0,.281,.117,2.369,'enamel')
        m.box(x,1.263,0,.065,1.272,.071,'teal')
    m.box(0,.113,1.117,2.403,1.116,.148,'teal')
    m.box(0,1.167,1.064,2.882,.108,.548,'cut')
    for i in range(12):
        m.box((i-5.5)*.189,.202,1.195,.154,.936,.057,'tide' if i%4 else 'fuel')
    for x in (-.446,.446):
        m.box(x,1.269,1.116,.076,1.257,.074,'steel')
    m.box(.739,.407,1.252,.407,.344,.086,'red')
    m.plate(.736,.519,1.321,.185,.114,'enamel')
    for s in (-1,1):
        m.box(0,2.461,s*1.121,2.629,.149,.193,'shadow')
        m.cut([(0,2.932),(s*1.496,2.373),(s*1.496,2.532),(0,3.1)],-1.567,1.567,'metal',axis=0,edge='bleached')
        for i in range(12):
            x=(i-5.5)*.268
            m.rail((x,3.092,0),(x,2.553,1.491*s),.068,'enamel')
    m.box(0,2.423,.04,1.008,.079,.143,'glow')
    m.hull(0,1.141,2.469,.166,1.266)
    m.hull(0,0,2.791,2.446,.379,2.478)
    m.info['light']=[0,2.283,0,2]

    m=Form('beam-stand','Sweep light','freight',
        'A portable light tower with its lower rungs cut away. The beam points towards the loading road.',27,13)
    for s in (-1,1):
        for t in (-1,1):
            x,z=s*1.151,t*.993
            m.box(x,0,z,.547,.352,.564,'stone')
            m.box(x,.332,z,.214,3.01,.223,'teal')
            m.hull(x,z,.302,.312,3.315)
            m.box(x,3.332,z,.088,1.159,.083,'zinc')
            m.rail((x,.552,z),(-x,3.155,z+.063*s),.129,'steel')
        m.hull(0,s*.994,2.231,.113,2.823,.411)
        for y in (3.426,3.909,4.446):
            m.box(0,y,s*.994,2.394,.075,.079,'zinc')
            if s==-1:m.box(s*1.153,y,0,.082,.075,1.988,'zinc')
    m.box(0,3.121,0,2.776,.32,2.453,'marine')
    m.hull(0,0,2.719,2.443,.327,3.11)
    for s in (-1,1):
        m.box(1.438,.526,s*.378,.102,3.934,.103,'steel')
    for j in range(8):
        m.box(1.439,.739+j*.367,0,.074,.064,.763,'zinc')
    for y in (1.591,2.41,3.247,4.105):
        hoop(m,1.442,y,0,.39,12,.5)
    m.box(1.813,1.585,0,.071,2.579,.06,'steel')
    m.hull(1.503,0,.231,.784,3.875,.55)
    m.rod((0,3.419,0),(0,4.648,0),.184,'teal',7)
    for z,t,r,c in ((-.497,.693,.587,'steel'),(.696,.842,.624,'marine'),(.843,.899,.498,'glow')):
        m.rod((0,4.987,z),(0,4.987,t),r,c,14)
    m.info['light']=[0,4.971,1.113,2]

    m=Form('hopper','Lime silo','freight',
        'A short cone drops to the mixer valve. The faded tide band identifies the lime works.',-25,11)
    for x in (-1.159,1.159):
        for z in (-1.163,1.163):
            m.box(x,0,z,.596,.269,.607,'stone')
            m.rail((x,.215,z),(x*.861,2.75,z*.861),.306,'steel')
            m.hull(x,z,.364,.369,2.497)
    m.rod((0,1.209,0),(0,2.559,0),.351,'base',16,1.693)
    m.rod((0,2.559,0),(0,6.432,0),1.693,'enamel',16)
    for y,h,r,c in ((2.473,.164,1.755,'zinc'),(4.264,.579,1.734,'jade'),(6.377,.14,1.766,'metal')):
        m.rod((0,y,0),(0,y+h,0),r,c,16)
    m.rod((0,6.471,0),(0,6.918,0),1.69,'bleached',16,.372)
    m.rod((0,6.919,0),(0,7.152,0),.363,'steel',8)
    for i in range(8):
        a=i*tau/8
        m.rod((1.55*sin(a),6.467,1.55*cos(a)),(1.55*sin(a),7.236,1.55*cos(a)),.047,'steel',5)
    hoop(m,0,7.212,0,1.552,16)
    m.rod((0,.469,0),(0,1.221,0),.273,'steel',10)
    m.rod((0,.934,0),(0,.934,.487),.119,'zinc',8)
    m.rod((0,.934,.464),(0,.934,.617),.211,'red',8)
    for x in (.087,.713):
        m.box(x,0,1.847,.091,7.171,.102,'steel')
        for y in (2.494,6.432):m.box(x,y,1.641,.105,.107,.542,'zinc')
    for j in range(17):
        m.box(.398,.307+.406*j,1.843,.647,.069,.082,'zinc')
    m.hull(0,0,2.989,2.987,4.258,2.426)
    m.hull(0,0,.877,.929,2.073,.485)
    m.hull(.392,1.841,.712,.091,6.832)

    m=Form('steam-rack','Main steam rack','freight',
        'Lagged steam, return and brine pipes at three heights. The feet keep a clear service aisle below.',-28,11)
    for x in (-1.995,1.995):
        m.box(x,0,0,.862,.417,1.229,'stone')
        m.box(x,.398,0,.268,3.311,.493,'teal')
        m.box(x,3.447,0,.639,.26,1.074,'steel')
        for s in (-1,1):
            m.rail((x,2.691,0),(x,3.488,s*.51),.168,'zinc')
            m.box(x,.493,s*.219,.354,2.924,.099,'marine')
        m.hull(x,0,.48,.64,3.707)
        m.box(x,3.668,.283,.192,1.55,.134,'steel')
    for j,c in enumerate(('red','tide','bleached')):
        y=3.954+j*.482
        m.rod((-3.51,y,0),(3.51,y,0),.228,c,10)
        for s in (-1,1):
            m.port(('left' if s<0 else 'right')+str(j),(3.51*s,y,0),(s,0,0))
            x=1.998*s
            m.rod((x-.132,y,0),(x+.132,y,0),.288,'steel',10)
            m.rod((x,y,.31),(x,y,.426),.085,'metal',6)
    m.hull(0,0,7.018,.469,1.435,3.726)

    m=Form('shell','Strip mill frame','freight',
        'The roof and infill have gone. Broken ties and short lengths of reinforcing steel catch the light.',-25,13)
    for i,x in enumerate((-4.22,0,4.22)):
        m.box(x,0,0,1.114,.587,1.281,'base')
        m.box(x,.583,0,.756,4.118,.832,'cast')
        m.box(x,1.577,0,.783,.511,.863,'pine')
        m.box(x,4.44,0,1.019,1.219,1.124,'dust')
        for s in (-1,1):
            if abs(x+1.09*s)<5:
                m.cut([(x,3.72),(x+s*1.35,4.854),(x,4.854)],-.371,.36,'cast')
        m.flat([(x-.333,.604),(x+.119,.604),(x-.283,1.391)],.441,'stone')
        for j in range(3):
            a=(j-1)*.301
            m.chain([(x+a,5.573,.097),(x+a,6.113-.104*j,.098),
                     (x+a+.412*sin(j*3.1-1+i),6.338-.086*j,.24)],.041,'rust',5)
        m.hull(x,0,.822,.872,5.607)
    m.cut([(-4.842,4.671),(4.776,4.671),(4.811,5.225),(3.33,5.318),(3.114,5.244),
           (2.987,5.416),(-.933,5.416),(-1.241,5.186),(-1.431,5.297),(-1.728,5.141),
           (-2.313,5.379),(-4.843,5.292)],-.477,.477,'cast',edge='stone')
    m.hull(0,0,9.534,.954,.742,4.671)
