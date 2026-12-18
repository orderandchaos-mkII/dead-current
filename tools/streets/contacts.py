"""Working phones and service equipment. 'Live' geometry appears on
the inspection shelf only. The native renderer replaces it from the same
mount points as the moving shutter, handset, bulbs or television feed."""
from math import tau,cos,sin
from form import Form
from grid import pot


def coin():
    m=Form('call-post','Call post','signal','An enamel hood throws the ring out across the road. The lamp above the keypad follows the exchange.',-32,15)
    m.box(0,0,0,.861,.148,.702,'cast')
    m.box(0,.136,-.088,.584,1.168,.313,'tide')
    for s in [-1,1]:
        for t in [-1,1]:
            m.rod((s*.336,.147,t*.256),(s*.336,.216,t*.256),.048,'steel',5)
        m.box(s*.178,.186,.071,.029,.889,.039,'marine')
        m.cut([(-.293,1.696),(-.293,2.075),(-.132,2.24),(.613,2.063),(.605,1.976),(-.124,1.629)],
              s*.471-.036,s*.471+.036,'metal',axis=0,edge='enamel')
    m.box(0,.994,-.109,.878,1.139,.332,'teal')
    m.box(0,1.042,.023,.759,1.035,.167,'shadow')
    m.box(.068,1.143,.131,.394,.728,.139,'enamel')
    for i in range(3):
        for j in range(4):
            m.box(.071+.095*(i-1),1.344+j*.085,.217,.076,.057,.046,'tyre' if j else 'metal')
    m.box(.074,1.73,.212,.293,.072,.042,'tyre')
    m.box(.074,1.209,.212,.268,.062,.042,'steel')
    m.rod((0,.114,.117),(0,1,.117),.041,'steel',6)
    m.box(0,.432,.112,.23,.231,.132,'zinc')
    m.cut([(-.312,2.049),(-.141,2.262),(.63,2.083),(.64,2.014),(-.132,2.183)],
          -.517,.517,'cut',axis=0,edge='bleached')
    m.rod((0,2.042,.376),(0,2.147,.376),.129,'red',9,.179)
    with m.part('live'):
        m.rod((0,2.018,.376),(0,2.047,.376),.096,'led',8)
        m.rod((-.249,1.306,.226),(-.249,1.752,.226),.049,'cab',6)
        for h in [1.304,1.752]:
            m.rod((-.249,h,.112),(-.249,h,.264),.101,'red',8,.081)
        m.chain([(-.249,1.247,.177),(-.213,1.118,.242),(-.046,1.111,.239),(.041,1.16,.156)],.014,'tyre')
    m.info.update(jack=[-.249,1.528,.238],pilot=[0,2.019,.376],light=[0,2.036,.732,1])
    m.hull(0,0,.671,.418,1.088)
    m.hull(0,0,.854,.53,1.05,1.087)


def desk():
    m=Form('dispatch','Night despatch','signal','A covered desk for reporting cargo numbers. Operator notes and a dial telephone sit underneath a caged bulb.',29,14)
    for x in [-1,1]:
        for z in [-1,1]:
            a=x*1.113
            v=z*.59
            m.box(a,0,v,.239,.141,.231,'base')
            m.box(a,.116,v,.147,2.084,.151,'tide')
            m.rail((a*.986,1.722,v),(x*.697,2.1,v),.107,'spruce')
        m.box(x*1.096,.172,0,.104,.889,1.201,'metal')
        m.box(x*1.096,1.027,0,.189,.074,1.226,'spruce')
        m.box(0,2.047,x*.591,2.44,.131,.177,'teal')
        for j in range(12):
            u=(j-5.5)*.219
            m.cut([(0,2.667),(x*.868,2.02),(x*.868,2.106),(0,2.747)],u-.1095,u+.1095,
                  'rust',axis=0,edge='steel' if j%4 else 'base')
            m.rail((u-.099,2.747,0),(u-.099,2.106,x*.868),.054,'rust')
        m.hull(x*1.114,0,.147,1.321,2.104)
    m.rod((-1.397,2.741,0),(1.397,2.741,0),.082,'cab',8)
    m.box(0,.114,-.596,2.064,1.973,.103,'wood')
    m.box(0,.878,0,2.162,.123,1.18,'cut')
    m.box(.672,.645,.189,.628,.23,.714,'metal')
    m.box(.672,.746,.583,.238,.061,.121,'steel')
    m.box(-.043,1,.077,.471,.039,.61,'bleached')
    for j in range(4):
        m.box(-.942+j*.113,1,-.148,.099,.51-.028*j,.43,['red','marine','metal','teal'][j])
    for j in [-1,1]:
        m.rail((-.365+j*.086,1.024,-.184),(-.391+j*.178,1.455,-.22),.034,'red')
    m.rod((-.376,1,-.224),(-.376,1.236,-.224),.119,'steel',7)
    m.rod((-.256,1.667,.112),(-.256,1.972,.112),.129,'glow',8)
    m.rod((-.256,1.925,.112),(-.256,2.15,.112),.166,'bronze',7,.063)
    for j in range(5):
        u=-.256+.149*cos(j*tau/5)
        v=.112+.149*sin(j*tau/5)
        m.rail((u,1.636,v),(u,1.94,v),.027,'tyre')
    m.box(.568,1,.119,.487,.102,.428,'tyre')
    m.cut([(-.109,1.057),(.308,1.057),(.31,1.149),(.024,1.287),(-.109,1.287)],.332,.806,'metal',axis=0,edge='enamel')
    m.rod((.573,1.194,.163),(.573,1.226,.183),.134,'raw',12)
    m.rod((.573,1.223,.182),(.573,1.253,.202),.089,'bleached',12)
    with m.part('live'):
        m.rod((.387,1.362,-.037),(.746,1.362,-.037),.043,'raw',6)
        for x in [.386,.748]:m.rod((x,1.289,-.037),(x,1.381,-.037),.107,'raw',8,.088)
    m.hull(0,0,2.092,1.149,.986)
    m.hull(0,-.603,2.079,.111,1.036,.99)
    m.info.update(jack=[.568,1.367,-.037],light=[-.256,1.707,.524,3])


def breaker():
    m=Form('trip-post','Section cut-out','signal','A galvanised return bends back into the porcelain cap. When the red handle goes down, the pilot stays lit.',-22,13)
    m.box(0,0,0,1.031,.305,.692,'cast')
    m.box(0,.287,0,.814,.066,.567,'steel')
    for x in [-.454,-.218,.018,.254]:
        m.flat([(x,.023),(x+.112,.023),(x+.287,.28),(x+.179,.28)],.362,'tyre')
        m.flat([(x+.112,.023),(x+.227,.023),(x+.405,.28),(x+.287,.28)],.362,'yellow')
    m.box(0,.347,0,.55,1.347,.456,'cab',edge='red')
    m.box(0,1.662,0,.634,.091,.501,'rust')
    m.box(0,.649,.236,.369,.572,.061,'enamel')
    m.box(0,1.276,.235,.397,.201,.062,'tyre')
    m.rod((-.116,.798,.339),(.116,.798,.339),.081,'bronze',8)
    for s in [-1,1]:
        m.rail((s*.093,.798,.34),(s*.093,1.048,.541),.041,'steel')
        for v in [-.21,.21]:m.rod((s*.343,.348,v),(s*.343,.409,v),.048,'tyre',6)
    m.rod((-.159,1.048,.541),(.159,1.048,.541),.051,'red',8)
    pot(m,0,0,1.738,.794)
    m.chain([(-.228,.568,0),(-.48,.568,0),(-.576,.682,0),(-.576,1.834,0),(-.467,1.977,0),(-.102,1.977,0)],.057,'zinc',7)
    for h in [.712,1.501]:m.rod((-.576,h,0),(-.576,h+.088,0),.082,'steel',7)
    m.hull(0,0,.867,.528,.36)
    m.hull(0,0,.559,.454,1.397,.356)
    with m.part('live'):m.plate(0,1.332,.284,.344,.087,'glow')


def lift():
    m=Form('hoist','Service lift','signal','A self-contained winding cage. Rain has washed the two columns clean down to the level of the counterweight.',-28,13)
    m.box(0,0,0,3.439,.074,3.029,'steel')
    m.box(0,.068,-1.326,3.278,2.897,.23,'teal',edge='steel')
    m.hull(0,-1.325,3.211,.233,3.01)
    for s in [-1,1]:
        x=s*1.524
        m.box(x,.066,0,.43,3.076,2.87,'cast',edge='base')
        m.box(x,.03,1.242,.563,.359,.615,'base')
        m.box(x,2.93,1.242,.557,.474,.649,'cast')
        m.box(s*1.29,.069,1.374,.083,2.934,.199,'steel')
        m.hull(x,0,.441,2.887,3.099)
        for j in range(6):m.box(s*1.779,.387,(j-2.5)*.439,.073,2.432,.087,'zinc')
        m.rail((x,3.997,-1.252),(x,3.997,1.201),.057,'rust')
        for z in [-1.252,1.201]:m.rail((x,3.263,z),(x,4.036,z),.069,'red')
        m.rod((s*.733,3.889,0),(s*.886,3.889,0),.581,'red',14)
        m.rod((s*.88,3.889,0),(s*1.064,3.889,0),.191,'steel',9)
        m.cut([(-.583,3.292),(-.22,3.992),(.22,3.992),(.583,3.292)],x*.649-.074,x*.649+.074,'cab',0,'rust')
    m.box(0,2.891,.017,3.469,.475,2.984,'steel')
    m.box(0,3.014,1.286,2.391,.294,.492,'base')
    m.hull(0,0,3.452,2.972,.48,2.899)
    m.rod((-1.032,3.861,0),(1.229,3.861,0),.351,'tyre',12)
    for j in range(12):
        x=(j-6)*.121
        m.rod((x,3.864,0),(x+.094,3.864,0),.409,'metal' if j%4 else 'base',10)
    m.rod((1.55,.291,1.511),(1.55,4.072,1.511),.051,'steel',6)
    m.box(1.546,1.166,1.513,.284,.522,.168,'teal')
    for y,c in [(1.31,'cab'),(1.547,'jade')]:
        m.rod((1.546,y,1.533),(1.546,y,1.639),.084,c,8)
    m.rod((1.55,3.971,1.511),(1.55,4.239,1.511),.161,'led',8,.112)
    with m.part('live'):
        for i in range(12):
            m.box(0,.074+i*.236,1.427,2.48,.222,.067,'basalt' if i else 'rust')
        m.plate(-.858,3.053,1.549,.551,.157,'glow')
    m.info.update(light=[1.55,4.156,1.787,1])


def oilskins():
    m=Form('oilskins','Ferry oilskins','signal','A dented rail and three coats from the night shift. Water collects at a different seam on each hem.',-26,15)
    for s in [-1,1]:
        x=s*1.602
        m.box(x,0,0,.339,.114,.779,'steel')
        m.rod((x,.095,0),(x,2.586,0),.068,'spruce',7)
        for y in [.144,2.39]:m.rod((x,y,0),(x,y+.132,0),.105,'zinc',8)
        m.rail((x,.096,0),(x,.096,0.236),.124,'base')
        m.hull(x,0,.214,.269,2.529)
    m.rod((-1.644,2.552,0),(1.644,2.552,0),.076,'teal',9)
    for j in range(14):m.box((j-6.5)*.216,0,-.07,.199,.049,.666,'wood' if j%3 else 'cut')
    hem=[]
    for i,(outer,lining) in enumerate([('yellow','bronze'),('tide','spruce'),('cab','plum')]):
        x=(i-1)*.994
        y=.314+.032*i
        m.chain([(x-.06,2.226,0),(x-.099,2.612,-.092),(x+.055,2.664,.029),(x+.094,2.479,.101)],.026,'zinc')
        m.rod((x,y,0),(x,1.955,0),.431,outer,9,.339)
        m.rod((x,y,0),(x,y+.107,0),.449,lining,9,.44)
        m.rod((x,1.894,0),(x,2.217,0),.367,outer,8,.214)
        m.rod((x,2.176,0),(x,2.431,-.038),.302,outer,8,.086)
        m.flat([(x-.236,1.996),(x-.043,2.278),(x+.222,2.026),(x+.036,1.867)],.347,lining)
        m.rail((x,y+.058,.427),(x,1.957,.344),.037,lining)
        for s in [-1,1]:
            m.rod((x+s*.27,1.885,-.017),(x+s*.39,.891,.357),.163,outer,7,.137)
            m.rod((x+s*.395,.896,.354),(x+s*.39,.945,.329),.141,lining,7)
            m.plate(x+s*.176,y+.192,.398,.197,.292,lining)
            m.plate(x+s*.176,y+.219,.421,.155,.236,outer)
        for h in [.188,.483,.742]:
            m.rod((x,1.86-h,.331),(x,1.86-h,.412),.033,'bleached',5)
        hem.append([x+.061*(i-1),round(y,3),.423])
    m.hull(0,.051,2.882,.627,2.371)
    m.info.update(hems=hem)


def television():
    m=Form('parlour','Lodge set','signal','Both channels are the same. Stand close to the glass and raise a hand.',23,12)
    for s in [-1,1]:
        for z in [-.21,.21]:
            m.rail((s*.57,0,z),(s*.53,.302,z),.102,'bark')
        m.box(s*.312,.138,0,.611,.601,.613,'wood',edge='raw')
        m.box(s*.081,.356,.338,.045,.171,.057,'bronze')
        m.rod((s*.023,1.534,0),(s*.454,1.998,0),.017,'zinc')
        m.rod((s*.454,1.981,0),(s*.454,2.01,0),.038,'steel')
    m.box(0,.739,0,1.424,.084,.737,'cut')
    m.box(0,.822,0,1.233,.764,.622,'spruce')
    m.box(0,.865,.31,1.136,.668,.067,'enamel')
    m.box(-.102,.883,.342,.832,.628,.072,'tyre')
    for y in [1.136,1.373]:
        m.rod((.434,y,.338),(.434,y,.444),.094,'steel',10)
        m.plate(.434,y-.051,.459,.023,.118,'metal')
    for j in range(4):m.plate(.432,.939+j*.032,.368,.182,.016,'raw')
    m.hull(0,0,1.325,.677,1.576)
    m.info.update(screen=[-.102,1.198,.387,.752,.556])
    with m.part('live'):m.plate(-.102,.92,.389,.752,.556,'glow')


def contacts():
    coin()
    desk()
    breaker()
    lift()
    oilskins()
    television()
