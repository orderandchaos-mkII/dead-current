"""Flood control. Standalone working silhouettes at both tide levels."""
from form import Form
from math import sin, cos, tau


def band(m,x,y,z,r,w,d,paints,n=16):
    # A ring remains open in the centre, including at a low camera angle.
    def rim(j,radius,edge):
        return x+radius*cos(j*tau/n),y+radius*sin(j*tau/n),z+edge
    for j in range(n):
        c=paints[j*len(paints)//n]
        loop=[rim(j,r,d),rim(j,r-w,d),rim(j,r-w,-d),rim(j,r,-d)]
        other=[rim(j+1,r,d),rim(j+1,r-w,d),rim(j+1,r-w,-d),rim(j+1,r,-d)]
        for a in range(4):
            b=(a+1)%4
            m.face([loop[b],loop[a],other[a],other[b]],c)


def flood():
    m=Form('tide-house','Outfall pump shed','flood',
        'The pump is bolted down under the gable. Follow the short curved spout to the edge of the bank.',-31,12)
    m.box(0,0,0,3.75,.265,3.57,'stone')
    m.cut([(-1.72,.265),(1.72,.265),(1.72,2.952),(0,4.331),(-1.72,2.952)],-1.664,1.664,'fuel',edge='teal')
    for i in range(16):
        x=(i-7.5)*.212
        m.plate(x,.294,1.682,.181,3.943-.804*abs(x),'tide' if i%4 else 'marine')
    for s in (-1,1):
        m.cut([(0,4.325),(s*1.93,2.778),(s*2.019,2.91),(0,4.551)],-1.944,1.944,'rust',edge='enamel')
        for i in range(9):
            z=-1.919+i*.48
            m.rail((0,4.555,z),(s*2.044,2.92,z),.077,'red' if i%3==1 else 'metal')
        for j in range(10):
            m.box(s*1.742,.328,(j-4.5)*.323,.054,2.599,.248,'fuel')
    m.box(0,4.456,0,.215,.164,4.061,'cab')
    m.box(-.393,.267,1.735,1.722,2.513,.161,'wood')
    for j in range(6):
        m.box(-1.04+j*.257,.312,1.812,.235,2.33,.065,'enamel')
    for y in (.769,2.2):
        m.box(-.902,y,1.862,.649,.098,.086,'shadow')
    m.box(.151,1.39,1.876,.153,.273,.093,'steel')
    for i in range(4):
        m.box(-.373,3.091+i*.13,1.714,.563,.065,.075,'shadow')
    for z,r,c in ((1.776,.409,'steel'),(1.823,.306,'metal'),(1.844,.274,'glow')):
        m.rod((1.073,2.118,1.69),(1.073,2.118,z),r,c,12)
    m.info['light']=[1.073,2.094,2.141,2]
    m.box(1.839,1,-.383,.21,1.188,1.219,'steel')
    m.rod((1.891,1.601,-.383),(2.104,1.601,-.383),.534,'shadow',10)
    m.chain([(2,1.601,-.383),(2.63,1.601,-.383),(3.134,1.369,-.383),
             (3.437,.883,-.383),(3.44,.472,-.383)],.396,'enamel',10)
    for x,y,u,v in ((2.61,1.603,.061,-.012),(3.117,1.391,.046,-.046),(3.431,.924,.019,-.052)):
        m.rod((x,y,-.38),(x+u,y+v,-.38),.416,'metal',9)
    m.rod((3.443,.612,-.383),(3.443,.397,-.383),.424,'steel',10)
    m.rod((3.443,.411,-.383),(3.443,.376,-.383),.346,'shadow',10)
    m.hull(0,0,3.55,3.447,3.221)
    m.hull(2.692,-.383,1.893,.786,1.624,.354)

    m=Form('tide-gauge','Sounding staff','flood',
        'The bands start at the old low tide mark. A fresh coat on the head shows the new one.',-28,10)
    m.box(0,-.067,0,.55,.223,.46,'steel')
    m.box(0,.158,0,.338,2.801,.273,'rust')
    m.box(0,2.911,0,.433,.128,.398,'red')
    m.box(0,.341,.137,.313,2.383,.091,'bleached')
    for i in range(15):
        w=.299 if i%5==0 else .166 if i%2==0 else .115
        m.plate(-.151+w*.5,.517+i*.142,.202,w,.069,'shadow')
    for y in (.399,2.637):
        m.rod((0,y,.169),(0,y,.215),.035,'steel',6)
    m.hull(0,0,.361,.309,3)

    m=Form('chain-winch','Hand winch','flood',
        'Both drums turn together. The handwheel sits clear of the walking side of the sluice.',-37,14)
    for s in (-1,1):
        for z in (-.5,.5):
            m.box(s*.739,0,z,.451,.141,.424,'steel')
            m.rail((s*.739,.113,z),(s*.739,1.043,0),.153,'marine')
        m.box(0,.389,s*.372,1.53,.124,.147,'steel')
    for x in (-.647,.05,.582):
        m.rod((x,1.067,0),(x+.067,1.067,0),.429,'red',12)
    for x in (-.57,.145):
        m.rod((x,1.067,0),(x+.642,1.067,0),.341,'base',12)
        for i in range(6):
            u=x+.099*i
            m.rod((u,1.067,0),(u+.046,1.067,0),.354,'metal',10)
    m.rod((-.96,1.067,0),(1.19,1.067,0),.124,'shadow',8)
    n=20
    for i in range(n):
        def at(t):return 1.054,1.067+.724*sin(t*tau/n),.724*cos(t*tau/n)
        m.rail(at(i),at(i+1),.086,'enamel')
        if i%4==0:m.rail((1.054,1.067,0),at(i),.075,'teal')
    m.rod((1.054,1.067,.716),(1.484,1.067,.716),.073,'red',6)
    m.hull(0,0,1.72,1.25,1.42)
    m.hull(1.059,0,.137,1.454,1.5,.312)

    m=Form('flood-rack','Stop logs','flood',
        'The long boards drop into sluice grooves, one at a time. The bottom slots are clear of the mud.',-30,13)
    for x in (-1.173,1.173):
        for s in (-1,1):
            m.box(x,0,s*.466,.317,.133,.324,'steel')
            m.rail((x,.071,s*.459),(x,1.887,0),.104,'teal')
        m.box(x,.24,0,.12,.113,.909,'steel')
    for i in range(5):
        y=.341+i*.296
        z=.436-i*.079
        m.box(0,y,z,2.284,.26,.189,'enamel',edge='fuel')
        for s in (-1,1):m.plate(.962*s,y+.083,z+.109,.207,.104,'ink')
    for x in (-.696,.696):
        m.rail((x,.234,.573),(x,1.815,.168),.105,'moss')
        m.box(x,.936,.346,.163,.197,.141,'metal')
    m.hull(0,0,2.44,1.046,1.82)

    m=Form('tow-pump','Diesel dewatering set','flood',
        'A two-wheel pump on a jack. The hose and tow bar have been taken.',-29,14)
    m.box(0,.449,.013,1.241,.187,1.788,'steel')
    for x in (-.716,.716):
        for r,d,c in ((.439,.258,'tyre'),(.281,.315,'enamel'),(.145,.36,'zinc')):
            m.rod((x-d/2,.424,-.212),(x+d/2,.424,-.212),r,c,12)
        m.box(x,.884,-.212,.366,.078,.928,'zinc')
    m.box(0,.632,-.233,1.157,.765,1.244,'tide')
    m.box(0,1.397,-.244,1.193,.137,1.324,'enamel')
    m.box(0,.612,.473,.976,.858,.254,'teal')
    for s in (-1,1):
        for i in range(5):m.box(s*.59,1.012+i*.078,.084,.041,.032,.367,'shadow')
        m.face([(s*.596,.684,-.541),(s*.596,.684,-.271),(s*.596,1.38,-.704),(s*.596,1.38,-.831)],'pink')
    m.rod((0,1.038,.57),(0,1.038,1.095),.363,'steel',12)
    m.rod((0,1.038,.969),(0,1.038,1.139),.398,'metal',12)
    m.rod((0,1.038,1.127),(0,1.038,1.156),.269,'shadow',12)
    m.rod((.367,1.511,-.484),(.367,1.977,-.484),.077,'steel',7)
    m.box(0,.408,.983,.122,.104,.526,'base')
    m.box(0,0,1.131,.346,.076,.312,'steel')
    m.box(0,.074,1.131,.127,.463,.125,'zinc')
    m.hull(0,0,1.633,1.591,1.483)

    m=Form('shore-power','Shore supply','flood',
           'A rain hood over the power sockets and a rescue ring on the pier side. The steel base is bolted into the deck.',32,15)
    m.info['cover']=True
    m.box(0,0,0,1.476,.17,.894,'cast',edge='stone')
    m.box(0,.155,-.038,1.321,1.195,.794,'teal',edge='fuel')
    m.box(0,1.35,-.041,1.433,.084,.806,'ink',edge='zinc')
    m.box(-.204,.231,.368,.799,1.044,.022,'tide')
    band(m,-.201,.822,.432,.381,.136,.044,['orange','bleached']*4)
    for x in (-.496,-.196,.106):
        m.box(x,.345,.406,.055,.161,.107,'steel')
    m.box(.447,.568,.389,.327,.623,.049,'shadow')
    m.box(.447,1.18,.401,.41,.063,.144,'yellow')
    for j in range(2):
        y=.723+.296*j
        m.rod((.447,y,.396),(.447,y,.446),.111,'cab' if j else 'blue',10)
        m.rod((.447,y,.439),(.447,y,.469),.083,'ink',10)
        for dx,dy in ((-.027,-.023),(.027,-.023),(0,.029)):
            m.plate(.447+dx,y+dy,.471,.018,.017,'metal')
    for s in (-1,1):
        m.plate(s*.309,.241,-.448,.589,1.054,'teal')
        for y in (.391,.478,.565,.652):
            m.box(s*.309,y,-.457,.394,.035,.023,'ink')
        for j in range(4):m.box(s*.665,1.009+j*.057,-.059,.033,.026,.475,'tyre')
    m.hull(0,-.04,1.324,.794,1.392)

    m=Form('ring-stand','Life ring rack','flood',
        'Three worn rings hang over the water. The red quadrants have faded furthest on the seaward side.',-29,13)
    for x in (-1.57,1.57):
        m.rail((x,0,.174),(x,2.274,-.126),.197,'wood')
        m.hull(x,0,.183,.37,2.22)
    m.box(0,1.869,-.013,3.331,.228,.153,'wood')
    for x in (-.972,0,.972):
        for dx in (-.142,.142):
            m.rail((x,1.86,.123),(x+dx,1.435,.199),.037,'metal')
        band(m,x,1.224,.214,.433,.155,.081,['red','bleached']*4)
    m.hull(0,.159,2.79,.18,.977,.753)
