"""Abandoned vehicle inspection posts on the approaches to the crossings."""
from math import sin, cos, tau
from form import Form


def curfew():
    m=Form('sandbank','Pallet breastwork','check','Four courses of sacking on a forklift pallet. The open end has spilled into the road.',-28,14)
    m.info['cover']=True
    for x in (-.903,0,.903):m.box(x,0,0,.162,.121,.797,'raw')
    m.box(0,.121,0,2.119,.07,.854,'wood','cut')
    for k in range(4):
        n=3+k%2
        w=2.06/n
        for j in range(n):
            x=(j+.5-.5*n)*w
            h=.284+k*.214
            z=.031*sin(j*5+k)
            W=w*.5
            c=['reed','metal','base','metal','cast'][(j*2+k)%5]
            # The upper corners pull in to make the filled bag bulge.
            m.sleeve([(-.392,.73,''),(-.311,1,c),(.287,1,c),(.376,.78,c),(.387,0,c)],7,
                     lambda t,u,v:(x+W*u*.983,h+v*.146+.021*u*cos(x*9+k),z+t))
            m.face([(x+W*.73*cos(j*tau/7)*.983,h+.146*.73*sin(j*tau/7)+.021*.73*cos(j*tau/7)*cos(x*9+k),z-.392)
                    for j in range(7)],'bronze',(0,0,-1))
            if (k+j)%3==1:
                m.rod((x-W*.51,h-.025,z+.351),(x-W*.73,h-.091,z+.403),.051,'reed',4,.026)
    m.hull(0,0,2.059,.774,1.05)
    m=Form('danger-post','Live cable sign','check','Both arrows point to the coast now. The north road went under with the last load of poles.',17,9)
    m.rod((0,0,0),(0,.151,0),.309,'cast',7,.272)
    m.rod((0,.151,0),(0,2.37,0),.067,'fuel',6)
    m.rod((0,.31,0),(0,.372,0),.081,'bronze',6)
    m.cut([(-.521,1.723),(.521,1.723),(.044,2.586),(-.044,2.586)],.067,.12,'red',edge='shadow',rear='stone')
    m.flat([(-.458,1.766),(.458,1.766),(0,2.542)],.137,'yellow')
    m.flat([(-.036,1.828),(.139,2.17),(-.015,2.127),(.052,2.399),(-.169,2.041),(-.031,2.073)],.153,'ink')
    for k in range(2):
        y=.933+.372*k
        m.cut([(-.57,y),(.409,y),(.575,y+.136),(.409,y+.269),(-.57,y+.269)],.067,.106,'enamel' if k else 'tide',edge='raw',rear='metal')
        for j in (-1,0,1):m.rod((j*.412,y+.132,.091),(j*.412,y+.132,.122),.024,'tyre',5)
    m.hull(0,0,.16,.16,2.411)
    m.hull(0,.082,1.061,.073,1.242,.941)
    m=Form('boom','Quarantine arm','check','Chained open on the last night of the evacuation. The warning lens still has power.',-21,8)
    m.info['cover']=True
    m.cut([(-.431,0),(.431,0),(.373,.29),(-.373,.29)],-.346,.346,'cast',edge='stone')
    m.box(0,.29,0,.493,.744,.371,'red','cab')
    m.box(0,1.031,0,.51,.059,.392,'raw')
    m.box(-.463,.353,0,.381,.341,.317,'cab','rust')
    m.rail((-.486,.535,.207),(0,.811,.207),.084,'metal')
    m.rod((0,.812,-.26),(0,.812,.318),.156,'raw',8)
    m.rod((0,.812,.318),(0,.812,.359),.131,'cab',8)
    m.rod((0,.812,.359),(0,.812,.383),.054,'metal',6)
    def arm(t):return (.526*t,.808+.851*t,.232)
    for k in range(9):m.rail(arm(.087+k*.379),arm(.087+(k+1)*.379),.153,'cab' if k%2==0 else 'bleached')
    m.rod((-.126,1.077,0),(-.126,1.228,0),.049,'tyre',6)
    m.rod((-.126,1.213,0),(-.126,1.271,0),.119,'ink',6)
    m.rod((-.126,1.271,0),(-.126,1.466,0),.104,'led',8,.077)
    for t in (-1,1):
        m.rail((-.126+.073*t,1.263,.056),(-.126+.073*t,1.459,.052),.019,'raw')
    m.hull(-.13,0,.85,.617,1.105)
    for j in range(12):
        x,h,z=arm(.235+j*.278)
        m.hull(x,z,.184,.151,.284,h-.142)
    m.info.update(light=[-.127,1.451,.124,1])
    m=Form('gen-trailer','Lorry generator','check','Diesel for the night shift. White paint hides a civilian rescue service badge.',-35,15)
    for x in (-.67,.013):m.rod((x,.339,-.588),(x,.339,.588),.097,'ink',6)
    for z in (-1,1):
        for x in (-.67,.013):
            for q,r,c in [(.82,.342,'tyre'),(.849,.198,'metal'),(.878,.112,'steel')]:
                m.rod((x,.339,z*(q-.23 if q==.82 else q-.031)),(x,.339,z*q),r,c,10)
        m.cut([(-1.17,.41),(-1.023,.717),(.349,.717),(.512,.41),(.438,.405),(.309,.656),(-.99,.656),(-1.084,.407)],
              .709*z-.161,.709*z+.161,'shadow',edge='steel')
        m.rail((1.207,.443,z*.406),(1.989,.473,0),.091,'rust')
    m.box(0,.391,0,2.986,.117,1.222,'steel')
    m.box(0,.509,0,2.738,1.21,1.141,'enamel','metal')
    m.box(0,1.717,0,2.783,.109,1.181,'dust','enamel')
    m.box(-.773,1.824,0,.424,.076,.391,'steel')
    m.rod((-.773,1.89,0),(-.773,2.221,0),.127,'raw',7)
    m.chain([(-.773,2.189,0),(-.773,2.379,0),(-.928,2.455,0),(-1.101,2.455,0)],.065,'tyre',7)
    m.flat([(-.71,.528),(-.159,.528),(1.099,1.716),(.55,1.716)],.588,'cab')
    with m.part('trim'):
        for x in (-1.271,.114,1.252):m.plate(x,.728,.604,.025,.941,'raw')
        for x in (-.028,.261):m.box(x,1.06,.611,.065,.127,.053,'steel')
    for s in (-1,1):
        m.box(s*1.382,.771,0,.038,.751,.847,'ink')
        for k in range(6):m.box(s*1.42,.798+k*.12,0,.073,.059,.792,'metal')
    m.rod((1.485,0,0),(1.485,.633,0),.045,'steel',6)
    m.rod((1.485,0,0),(1.485,.056,0),.103,'rust',6)
    m.hull(0,0,2.79,1.196,1.82)
    m.hull(-.312,0,1.614,1.706,.684)
    m=Form('flood-tripod','Search lamps','check','Two red lamps trained on the inspection lane. The lenses carry the greasy prints of gloved fingers.',-32,9)
    m.info['cover']=True
    for k in range(3):
        a=tau*k/3+.43
        def arm(r,h):return (cos(a)*r,h,sin(a)*r)
        m.rail(arm(.646,.056),arm(0,1.096),.074,'yellow')
        m.rail(arm(.441,.386),arm(0,.489),.035,'bronze')
        m.rod(arm(.641,0),arm(.616,.141),.079,'tyre',5)
    m.rod((0,.357,0),(0,1.764,0),.052,'amber',6)
    for y in (.388,1.049,1.487):m.rod((0,y,0),(0,y+.066,0),.083,'raw',6)
    m.rail((-.455,1.771,0),(.455,1.771,0),.066,'yellow')
    for s in (-1,1):
        x=.337*s
        m.rail((x,1.766,0),(x,1.948,0),.059,'metal')
        m.box(x,1.886,-.031,.579,.379,.201,'steel','raw')
        m.plate(x,1.923,.089,.499,.299,'led')
        for y in (1.966,2.163):m.rail((x-.286,y,.106),(x+.286,y,.106),.018,'ink')
    m.chain([(.311,1.785,-.031),(.293,1.347,.057),(.554,.616,.144),(.436,.036,.214)],.012,'tyre',4)
    m.hull(0,0,.167,.16,1.869)
    m.hull(0,0,1.221,.247,.411,1.876)
    m.info.update(light=[0,2.049,.35,1])
    m=Form('inspection-bay','Inspection roof','check','Light leaks through the screw holes. The last pair of auditors left a coat behind for the next shift.',-29,8)
    m.info['cover']=True
    for s in (-1,1):
        for k in (-1,1):
            x,z=s*2.006,k*1.356
            m.box(x,0,z,.342,.116,.342,'stone')
            m.box(x,.109,z,.181,2.816,.181,'fuel')
            m.box(x,.144,z,.201,.614,.201,'yellow')
            m.rail((x,2.173,z),(x-.651*s,2.839,z),.114,'pine')
            m.hull(x,z,.224,.224,2.926)
        m.rail((2.159,2.832,s*1.356),(-2.159,2.832,s*1.356),.154,'spruce')
        m.rail((2.006*s,2.832,-1.43),(2.006*s,2.832,1.43),.149,'fir')
        m.cut([(0,3.434),(s*1.706,2.823),(s*1.706,2.938),(0,3.552)],-2.341,2.341,'raw',0,edge='tide')
        for j in range(-5,6):
            x=j*.453
            m.rail((x,3.554,0),(x,2.944,s*1.694),.05,'rust' if j%3==1 else 'pine')
        m.rod((s*.76,3.318,.157),(s*.76,2.794,.157),.019,'bronze',5)
    m.box(0,2.686,.143,1.934,.163,.279,'teal')
    m.box(0,2.616,.156,1.789,.076,.227,'glow')
    m.hull(0,0,4.693,3.401,.322,2.787)
    m.info.update(light=[0,2.48,.169,2])
