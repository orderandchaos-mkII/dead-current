"""Shop shutters and the service side of High Street."""
from math import cos, sin, tau
from form import Form
from flood import band


def disc(m,x,y,z,r,c,n=16):
    m.rod((x,y,z-.04),(x,y,z),r,c,n)


def alley():
    m=Form('news','Late edition','alley',
        'Evening papers on the rack behind the storm glass. The lamp burns after the last shutter comes down.',-27,9)
    m.box(0,0,0,2.335,.153,1.641,'stone')
    m.box(0,.153,0,2.239,2.533,1.529,'teal',edge='fuel')
    m.box(0,2.659,0,2.422,.215,1.717,'bleached',edge='enamel')
    for x in (-1.071,1.071):
        m.box(x,.154,.781,.11,2.524,.18,'marine')
        m.rail((x,1.841,.805),(x,2.182,1.472),.056,'enamel')
    m.box(0,1.095,.781,2.008,1.445,.099,'ink')
    for i in range(11):
        m.box(0,1.162+.121*i,.855,1.909,.094,.071,'zinc' if i<7 else 'steel')
    m.cut([(.799,2.681),(.799,2.574),(1.64,2.089),(1.64,2.208)],-1.146,1.146,'fuel',axis=0,edge='tide')
    m.box(0,2.049,1.627,2.366,.134,.083,'enamel')
    m.cut([(.753,.28),(.753,1.141),(1.137,.515),(1.137,.28)],-.988,.988,'steel',axis=0)
    for i,c in enumerate(('bronze','plum','teal')):
        x=(i-1)*.603
        def card(x,y,w,h,c,z):
            def p(u,t):return x+u,t,1.146+z-(t-.515)*.616
            m.face([p(-w/2,y),p(w/2,y),p(w/2,y+h),p(-w/2,y+h)],c,(0,.6,1))
        card(x,.54,.574,.516,'bleached',.02)
        card(x,.585,.493,.327,c,.039)
        card(x,.968,.503,.056,'ink',.039)
        card(x-.086,.614,.239,.076,'salmon',.064)
        card(x+.098,.646,.119,.211,'ink',.088)
    m.box(0,.439,1.146,2.073,.121,.106,'fuel')
    m.box(-1.009,1.397,.917,.156,.951,.146,'plum')
    m.box(-1.009,1.448,1.006,.077,.839,.055,'led')
    m.hull(0,0,2.232,1.63,2.82)
    m.hull(0,.966,1.981,.424,1.048)
    m.info['light']=[-1.012,1.882,1.268,1]

    m=Form('redemption','Bottle exchange','alley',
        'A glass return box and its last crate of empties. The machine is still counting.',-29,12)
    m.box(0,0,0,1.024,.117,1.169,'shadow')
    m.box(0,.116,0,1.092,1.955,1.123,'fuel')
    m.box(0,.991,0,1.135,1.064,1.162,'enamel')
    m.box(0,2.051,0,1.113,.083,1.133,'zinc')
    for j in range(4):
        m.box(-.558,.5+j*.071,.107,.036,.036,.454,'shadow')
    for z,r,c in ((.613,.262,'zinc'),(.635,.219,'ink')):
        disc(m,-.209,1.653,z,r,c)
    m.box(.297,1.509,.601,.337,.238,.067,'shadow')
    m.plate(.297,1.546,.66,.255,.161,'glow')
    m.box(0,.931,.621,.774,.334,.131,'steel')
    m.plate(0,.973,.706,.623,.238,'ink')
    m.box(0,.906,.756,.764,.064,.264,'zinc')
    m.box(.518,0,.985,.645,.302,.435,'red',edge='cab')
    m.box(.518,.287,.985,.559,.036,.351,'raw')
    for x in (.308,.517,.722):
        m.plate(x,.187,1.221,.112,.074,'ink')
        for z in (.887,1.091):
            m.rod((x,.299,z),(x,.514,z),.08,'fir',7)
            m.rod((x,.514,z),(x,.59,z),.08,'leafglass',7,.033)
            m.rod((x,.585,z),(x,.674,z),.032,'moss',7)
            m.rod((x,.673,z),(x,.702,z),.043,'sage',7)
    m.hull(0,0,1.118,1.18,2.11)
    m.hull(.518,.978,.633,.455,.469)

    m=Form('roll-cage','Bakery trolley','alley',
        'Casters, webbing belt and an open side for stacking trays. The brakes are on.',-29,9)
    m.box(0,.166,0,1.026,.103,.778,'steel')
    for x in (-.457,.457):
        for z in (-.319,.319):
            m.rod((x-.047,.096,z),(x+.047,.096,z),.092,'tyre',9)
            m.box(x,.109,z,.125,.094,.082,'zinc')
            m.box(x,.259,z,.049,1.534,.052,'steel')
        m.box(x,1.778,0,.049,.048,.686,'steel')
        for i in range(3):
            m.box(x,.26,(i-1)*.157,.024,1.522,.023,'zinc')
        for i in range(7):
            m.box(x,.403+i*.204,0,.022,.021,.646,'zinc')
    m.box(0,1.778,-.322,.92,.048,.053,'steel')
    for i in range(5):
        m.box((i-2)*.148,.233,-.322,.027,1.545,.023,'zinc')
    for i in range(7):
        m.box(0,.403+i*.204,-.32,.926,.023,.021,'zinc')
    m.box(-.139,.266,0,.537,.497,.567,'metal')
    m.box(.259,.267,-.061,.235,.848,.462,'cut')
    m.box(-.103,.762,-.031,.456,.551,.477,'enamel')
    m.plate(-.139,1.037,.226,.216,.127,'bleached')
    for s in (-1,1):
        m.box(0,.817,s*.367,1.026,.132,.056,'cab')
        m.box(s*.488,.817,0,.051,.132,.681,'cab')
    m.box(.157,.797,.422,.146,.171,.074,'steel')
    m.plate(.158,.836,.481,.07,.087,'amber')
    m.hull(0,0,1,.764,1.134)

    m=Form('service-gate','Padlocked yard','alley',
        'A chained pair of steel leaves. The lower rail runs just above the cobbles.',-22,10)
    m.bay(3.717,'cast-post')
    for s in (-1,1):
        x=.932*s
        m.box(x,.139,0,1.789,2.069,.14,'marine')
        for j in range(6):
            m.plate(x+(j-2.5)*.283,.248,.087,.256,1.887,'steel' if j%4 else 'light')
        for y in (.116,2.164):
            m.box(x,y,.072,1.781,.113,.115,'zinc')
        for u in (.083,1.786):
            m.box(u*s,.117,.058,.107,2.15,.158,'zinc')
        m.rail((s*.089,.656,.155),(s*1.747,2.192,.155),.097,'zinc')
        for y in (.379,1.942):
            m.box(1.745*s,y,.134,.209,.186,.138,'metal')
        m.box(s*.174,1.189,.144,.137,.224,.163,'ink')
    for j in range(7):
        band(m,(j-3)*.067,1.105+.021*(j-3)**2,.231,.062,.026,.019,['metal','steel'],7)
    m.box(.067,.893,.265,.186,.212,.084,'yellow')
    m.plate(.067,.948,.323,.043,.075,'raw')
    m.hull(0,0,3.666,.2,2.26)

    m=Form('condenser','Cooling fan','alley',
        'Roof brackets and a removable wire guard. Often the only sign of a cold store from the street.',-28,13)
    for x in (-.455,.455):
        m.box(x,0,-.175,.087,.417,.094,'teal')
        m.box(x,.313,.022,.087,.082,.493,'teal')
        m.rail((x,.022,-.168),(x,.343,.247),.056,'steel')
    m.box(0,.394,0,1.184,.974,.476,'enamel',edge='cast')
    for i in range(6):
        m.box(-.599,.496+i*.134,-.012,.045,.091,.344,'steel')
    disc(m,.017,.879,.271,.431,'steel')
    disc(m,.017,.879,.29,.368,'ink')
    for k in range(5):
        a=tau*k/5
        def p(r,t):return .017+r*cos(a+t),.879+r*sin(a+t)
        m.flat([p(.053,0),p(.311,-.14),p(.337,.472),p(.135,.713)],.309,'pane')
    for r in (.257,.38):
        band(m,.017,.879,.338,r,.022,.013,['zinc'],16)
    for k in range(4):
        x,y=.387*cos(k*tau/8),.387*sin(k*tau/8)
        m.rail((.017-x,.879-y,.355),(.017+x,.879+y,.355),.025,'lip')
    disc(m,.017,.879,.398,.11,'enamel',10)

    m=Form('clock','Last collection','alley',
        'Double-sided street clock. A second hand was never fitted.',-32,10)
    m.box(-.652,0,.015,.154,1.335,.151,'teal')
    m.box(-.116,1.237,.017,1.157,.093,.104,'steel')
    m.rail((-.659,.314,0),(-.116,1.273,0),.079,'steel')
    m.box(.383,.995,0,.091,.264,.118,'zinc')
    x=.388
    # Wall foot is level with the bottom of the dial.
    for p,r,c in ((.119,.509,'plum'),(.139,.477,'cab'),(.157,.429,'bleached')):
        m.rod((x,.512,-p),(x,.512,p),r,c,24)
    for s in (-1,1):
        for n in range(12):
            a=tau*n/12
            m.rail((x+.343*cos(a),.512+.343*sin(a),s*.175),
                   (x+.414*cos(a),.512+.414*sin(a),s*.175),.026,'ink')
        for u,v in ((s*.237,.216),(-s*.164,.174)):
            m.rail((x,.512,s*.2),(x+u,.512+v,s*.2),.042,'shadow')
        m.rod((x,.512,s*.202),(x,.512,s*.237),.053,'bronze',7)

    m=Form('washers','Night wash','alley',
        'Two coin machines. One drum is still full of the same black water that came in under the door.',-24,13)
    for i in (-1,1):
        x=i*.461
        m.box(x,0,0,.878,.137,.774,'red')
        m.box(x,.131,0,.909,1.154,.817,'enamel',edge='metal')
        m.box(x,.107,0,.912,.278,.854,'tide')
        m.box(x,1.044,.422,.895,.218,.071,'bleached')
        for z,r,c in ((.467,.376,'zinc'),(.487,.314,'ink'),(.517,.272,'teal'),(.548,.211,'glass')):
            disc(m,x,.684,z,r,c)
        m.flat([(x-.151,.73),(x-.031,.869),(x+.047,.866),(x-.148,.683)],.568,'river')
        m.box(x-.111,1.084,.481,.354,.148,.069,'teal')
        m.plate(x-.102,1.121,.537,.258,.069,'glow')
        m.plate(x+.312,1.076,.48,.093,.123,'cab')
        m.plate(x+.312,1.123,.505,.058,.038,'ink')
    m.hull(0,0,1.826,.909,1.284)


def market_cart():
    m=Form('market-cart','Soup cart','alley',
           'A striped oilcloth and an enamel bowl. The iron range is solid. There is a clear view over the till.',32,13)
    m.info['cover']=True
    # Heavy cooker and water tank over two fixed wheels and a front stand.
    m.box(0,.266,0,2.145,.155,1.07,'steel')
    m.box(0,.421,0,2.046,.698,.987,'marine',edge='teal')
    m.box(0,1.119,0,2.268,.092,1.106,'enamel',edge='zinc')
    m.box(0,.967,.567,2.113,.136,.265,'wood',edge='cut')
    m.hull(0,0,2.064,1.019,.931,.274)
    for s in (-1,1):
        x=.817*s
        m.rod((x-.099,.312,-.343),(x+.099,.312,-.343),.319,'tyre',12)
        m.rod((x-.11,.312,-.343),(x+.11,.312,-.343),.226,'lip',10)
        m.rod((x-.125,.312,-.343),(x+.125,.312,-.343),.086,'tread',8)
        m.box(x,0,.385,.152,.311,.163,'fuel')
        m.box(x,0,.385,.214,.033,.226,'tread')
        m.rail((1.017*s,.951,0),(1.349*s,1.12,0),.087,'steel')
        m.rail((1.349*s,1.12,-.344),(1.349*s,1.12,.344),.068,'tyre')
        for z in (-.432,.433):
            m.box(s*.985,1.211,z,.072,1.069,.075,'wood',edge='cut')
            m.hull(s*.985,z,.071,.076,1.06,1.203)
        m.plate(.745*s,.479,.503,.337,.391,'fuel')
        for j in range(4):
            m.plate(.745*s,.519+j*.083,.513,.24,.036,'shadow')
    # Enamel bowl painted over the front doors. No type or light box.
    m.plate(0,.446,.508,.835,.497,'bleached')
    m.flat([(-.248,.729),(-.116,.54),(.117,.54),(.246,.729)],.518,'cab')
    m.plate(0,.495,.518,.231,.038,'cab')
    for j in (-1,0,1):
        x=.116*j
        m.flat([(x-.033,.755),(x-.006,.88),(x+.048,.88),(x+.021,.755)],.518,'red')
    # Lidded stock pots on a steel hotplate. Leave the middle open.
    m.box(-.526,1.212,0,.76,.066,.719,'tread')
    for x,z,r,h in [(-.658,-.042,.225,.354),(-.323,.228,.118,.192)]:
        m.rod((x,1.275,z),(x,1.275+h,z),r,'zinc',10,r*1.06)
        m.rod((x,1.276+h,z),(x,1.347+h,z),r*1.13,'frost',10,r*.44)
        m.rod((x,1.34+h,z),(x,1.398+h,z),r*.216,'tyre',6)
    m.hull(-.658,-.042,.432,.437,.426,1.276)
    m.cut([(-.215,1.216),(.201,1.216),(.201,1.501),(.109,1.501),(-.215,1.328)],
          .471,.884,'shadow',0,'steel')
    m.plate(.682,1.372,.212,.317,.101,'jade')
    # Two bowed ribs. The hem hangs over the dry side, facing the queue.
    m.box(0,2.301,-.127,1.537,.057,.088,'tyrechalk')
    def rib(j):
        x=(j-4.5)*.279
        y=.043*sin(j*.96)
        return [(x,h,z) for z,h in [(-.699,2.201),(-.681,2.286),(-.164,2.542),(.138,2.52),
                (.871,2.239+y),(.858,2.175+y),(.134,2.442),(-.152,2.461)]]
    for j in range(9):
        a=(j-4.5)*.279
        drop=.043*sin(j*.96)
        c='bleached' if j%2 else 'cab'
        v,w=rib(j),rib(j+1)
        if j==0:m.face(v,c,(-1,0,0))
        if j==8:m.face(w,c,(1,0,0))
        for i in range(len(v)):m.face([v[i-1],v[i],w[i],w[i-1]],c)
        m.cut([(a,2.2+drop),(a+.279,2.2+drop),(a+.275,2.032+drop),
               (a+.146,1.986+drop),(a+.018,2.025+drop)],.852,.884,c)
    m.hull(0,0,2.46,1.311,.077,2.261,1)
