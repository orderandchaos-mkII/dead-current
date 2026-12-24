"""Road accidents, stripped saloons and the impound yard barricade."""
from math import sin
from form import Form, Mount
from fleet import side
from motorpool import panel, wheelset, skirt


def stripped(m,c,roof,torn):
    # Jacked on bare rims. The windows are empty right through all three shells.
    m.box(0,.108,.038,1.394,.419,3.824,'raw',edge='tyre')
    m.box(0,.51,.023,1.734,.234,3.819,c)
    m.box(0,.742,.063,1.61,.061,2.033,'shadow')
    m.box(0,1.131,.147,1.432,.094,1.415,roof,edge='rust')
    for s in (-1,1):
        x=s*.815
        for z in (-1.263,1.299):
            m.rod((x*.78,.245,z),(x,.245,z),.263,'tyre',8)
            m.rod((x,.245,z),(x*1.03,.245,z),.177,'rust',6)
            m.rod((x*1.03,.245,z),(x*1.07,.245,z),.084,'ink',5)
        m.cut([(-1.87,.541),(-1.514,.423),(-.981,.432),(-.824,.153),(.862,.123),
               (1.054,.414),(1.516,.46),(1.824,.399),(1.902,.614)],*sorted([.733*s,.862*s]),c,0,'raw')
        m.rail((x,.682,-.997),(s*.688,1.157,-.522),.073,roof)
        m.rail((x,.721,1.172),(s*.678,1.162,.771),.121,roof)
        m.rail((x,.714,.124),(s*.679,1.171,.08),.069,'raw')
        for z in (-.858,.12,.883):panel(m,s,.881,z,.298,.021,.41,'tyre')
        for z in (-.152,.692):panel(m,s,.888,z,.548,.147,.042,'metal')
        side(m,s,.889,[(-.801,.258),(-.422,.352),(-.367,.459),(.024,.263),
                       (.234,.292),(.619,.208),(-.593,.193)],'rust')
        m.plate(s*.584,.491,1.951,.432,.146,'red')
        m.plate(s*.62,.491,-1.932,.382,.167,'ink')
        m.hull(s*.733,.096,.116,.079,.409,.749,1)
    m.plate(0,.446,-1.938,.68,.216,'tyre')
    for y in (.479,.532,.585):m.plate(.028,y,-1.961,.532,.022,'rust')
    m.box(.038,.233,1.931,1.735,.132,.118,'steel')
    if torn:
        m.rail((-.897,.13,-2.07),(.782,.418,-1.92),.154,'rust')
        m.rail((.762,.418,-1.929),(.842,.348,-1.74),.121,'steel')
        m.cut([(-1.919,.718),(-1.776,.902),(-1.436,.754),(-1.221,.828),(-1.021,.716)],
              -.746,.47,'cab',0,'rust')
    m.hull(0,0,1.71,3.833,.758)
    m.hull(0,.147,1.433,1.437,.104,1.13,1)


def burnt():
    m=Form('burnt-shell','Stripped saloon','fleet',
           'A scavenged shell dropped onto seized rims. Both window lines have burnt out.',-132,13)
    m.info['cover']=True
    stripped(Mount(m,0,0,0,0),'steel','tyre',True)
    for s in (-1,1):
        m.box(.376*s,.428,-.145,.514,.545,.132,'tread',edge='tyre')
        m.box(.376*s,.939,-.132,.303,.095,.116,'shadow')
        m.hull(.376*s,-.145,.512,.13,.251,.752,1)
        side(m,s,.907,[(-1.165,.664),(-.798,.704),(-.461,.587),(-.241,.671),
                       (.118,.598),(.271,.699),(.507,.704),(.932,.686),(.552,.792),
                       (-.12,.765),(-.599,.784)],'tyre')
        for j in range(4):
            z=-1.453+.637*j+s*.145
            side(m,s,.909,[(z,.397),(z+.137,.421),(z+.202,.331),(z+.43,.397),
                           (z+.277,.475),(z+.04,.47)],'raw')
        m.rail((s*.717,.743,.123),(s*.422,.907,.12),.044,'rust')
        m.box(.389*s,.791,1.586,.561,.046,.419,'tyre')
    m.plate(-.238,.457,1.977,.42,.143,'ink')
    m.rail((-.854,.187,2.129),(.166,.244,1.993),.109,'rust')
    m.box(-.532,0,.904,.268,.171,.349,'basalt')


def pile():
    m=Form('wreck-stack','Three-car barricade','fleet',
           'Impound yard shells loaded crossways. Two salvage straps run down to the axles.',-48,17)
    m.info['cover']=True
    stripped(Mount(m,-.919,0,-.152,0),'fuel','steel',True)
    stripped(Mount(m,.918,0,.178,2),'enamel','rust',False)
    stripped(Mount(m,.032,1.123,.056,1),'cab','red',True)
    for s in (-1,1):
        x=1.001*s
        for t in (-1,1):
            # Level under the top car's jacking points and lash to the underframes.
            m.box(x,1.204,.061+t*.543,.342,.062,.229,'wood')
            m.rail((x,.391,2.013*t+s*.169),(x,1.942,.942*t+.053),.048,'yellow')
        m.rail((x,1.942,-.885),(x,1.942,.997),.051,'yellow')
        m.box(s*1.841,0,.333,.109,1.418,.111,'rust')
        m.box(s*1.841,1.354,.333,.14,.132,.147,'orange')
    m.rail((-1.734,.532,1.932),(1.681,.636,2.298),.158,'wood')
    for j in range(5):m.plate(-1.362+j*.657,.472+j*.02,1.998+j*.071,.195,.135,'metal')


def collision():
    m=Form('front-impact','Concertina bonnet','fleet',
           'The radiator has folded into the axle. Shards cling to the passenger door.',-138,16)
    m.info['cover']=True
    axles=(-1.092,1.273)
    wheelset(m,axles,.329,.749,.21,4)
    skirt(m,axles,.846,1.829,.326,.914,.329,'marine')
    m.box(0,.291,.067,1.292,.456,3.667,'tyre')
    m.box(0,.725,.482,1.612,.248,2.749,'marine')
    m.box(0,.887,.102,1.584,.084,1.929,'tyre')
    m.box(.025,1.422,.193,1.388,.074,1.359,'marine',edge='blue')
    # Crushed radiator and asymmetric folds. Leave a dark strip of engine visible.
    for x,off,w in [(-.421,-.116,.756),(.322,.077,.71)]:
        m.cut([(-1.785,.844),(-1.708,1.037+off),(-1.46,.942),(-1.207,1.23-off),
               (-.826,.974),(-.832,.916),(-1.197,1.134-off),(-1.47,.861),(-1.759,.789)],
              x-w/2,x+w/2,'steel',0,'blue')
    for i in range(7):
        x=-.33+.11*i
        m.rail((x,.529,-1.743),(x+.036,.835,-1.63+.072*sin(i)),.059,'steel')
    m.rail((-.779,.447,-1.886),(.271,.311,-1.922),.172,'steel')
    m.rail((.271,.311,-1.922),(.878,.143,-2.213),.155,'rust')
    m.plate(-.646,.513,-1.849,.299,.192,'tyrechalk')
    m.plate(.644,.537,-1.852,.31,.136,'ink')
    m.plate(-.456,.366,-1.994,.31,.086,'metal')
    for s in (-1,1):
        m.rail((.825*s,.951,-.873),(.654*s,1.453,-.435),.079,'blue')
        m.rail((.829*s,.951,1.189),(.657*s,1.46,.767),.124,'marine')
        m.rail((.816*s,.947,.146),(.661*s,1.445,.121),.081,'tyre')
        for z in (-.737,.147,.872):panel(m,s,.86,z,.402,.021,.492,'teal')
        for z in (-.057,.747):panel(m,s,.88,z,.759,.162,.058,'metal')
        side(m,s,.869,[(-.804,.594),(-.378,.773),(-.322,.714),(.021,.776),(.281,.615),
                       (.719,.62),(.46,.517),(.144,.56),(-.046,.512),(-.467,.61)],'steel')
        panel(m,s,.865,0,.846,3.644,.042,'frost')
        m.plate(s*.604,.62,1.88,.391,.18,'cab')
        m.plate(s*.76,.625,1.898,.082,.172,'orange')
        m.box(s*.361,.79,-.137,.489,.417,.16,'tread',edge='shadow')
        m.box(s*.361,1.201,-.113,.274,.143,.119,'tyre')
        m.hull(.361*s,-.137,.46,.174,.298,.977,1)
        m.hull(s*.752,.129,.146,.078,.474,.956,1)
    m.box(0,.369,1.86,1.738,.209,.166,'tyre')
    m.plate(0,.634,1.892,.413,.13,'yellow')
    m.face([(-.793,.971,1.193),(.793,.971,1.193),(.65,1.429,.821),(-.65,1.429,.821)],
           'glass',(0,1,1))
    m.face([(-.792,.981,-.842),(-.42,.967,-.837),(-.546,1.114,-.71),
            (-.501,1.239,-.59),(-.644,1.403,-.428)],'river',(0,1,-1))
    for j in range(9):
        x,z=.366+.351*sin(j*7.48),-2.24+.271*sin(8.156*j)
        m.cut([(x-.062,.004),(x+.06,.01),(x+.013,.034)],z,z+.063,'river' if j%2 else 'glass')
    m.hull(0,.024,1.679,3.68,.961)
    m.hull(0,-1.239,1.502,.423,.184,.961,1)
    m.hull(0,.193,1.388,1.364,.079,1.42,1)
    m.hull(0,1.05,1.439,.111,.44,.968,1)


class Rolled(Mount):
    def __init__(self,parent):
        self.parent=parent
        self.origin=(-1.159,.966,0)

    def turn(self,p):
        x,y,z=p
        return (y,-x,z)

    def part(self,part):
        return self.parent.part(part)

    def hull(self,x,z,w,d,h,y=0,sheet=0):
        x,base,z=self.point((x+w/2,y+h/2,z))
        self.parent.hull(x,z,h,d,w,base,sheet)


def overturned():
    van=Form('rolled-van','Overturned parcel van','fleet',
             'The gearbox and two rear springs face the carriageway. One back door has torn away.',-51,19)
    van.info['cover']=True
    m=Rolled(van)
    wheelset(m,[-1.332,1.352],.337,.782,.214,5)
    skirt(m,[-1.332,1.352],.941,2.148,.366,.823,.337,'fuel')
    m.box(0,.428,0,1.319,.338,4.163,'tyre')
    m.box(0,.714,0,1.826,.43,4.291,'tide')
    m.box(0,1.107,-.512,1.871,1.171,.171,'fuel')
    m.box(0,2.179,.257,1.89,.131,3.847,'frost',edge='tide')
    for x in (-.805,-.539,-.273,0,.273,.539,.805):
        m.box(x,2.31,.317,.112,.036,3.221,'frost',edge='river')
    m.box(.067,2.347,-.793,1.095,.051,.701,'steel')
    m.box(.067,2.398,-.793,.866,.038,.595,'tide')
    for i in range(5):
        m.box(.067,2.436,-.958+i*.085,.754,.024,.049,'zinc')
    for j in range(9):
        x=.306+.041*j
        z=.128+.172*sin(j*43)
        m.face([(x,2.355,z),(x+.026,2.355,z-.072),(x+.101,2.355,z+.512),
                (x+.233,2.355,1.875-.211*(j%3)),(x+.087,2.355,z+.551)],
               'steel' if j%2 else 'rust',(0,1,0))
    # The visible underside carries drive shaft, fuel tank, exhaust and sprung axles.
    for z in (-1.332,1.352):m.rod((-.794,.335,z),(.794,.335,z),.085,'steel',6)
    m.box(.089,.21,-1.242,.647,.264,.877,'steel')
    m.box(-.251,.224,.522,.587,.211,.787,'raw')
    m.rod((0,.278,-.92),(0,.278,1.433),.067,'lip',6)
    m.chain([(.553,.309,-.84),(.579,.276,.622),(.419,.277,.909),(.421,.271,2.259)],.043,'rust',6)
    m.rod((.579,.276,-.271),(.579,.276,.458),.107,'zinc',7)
    for s in (-1,1):
        m.box(s*.527,.331,.17,.097,.126,3.819,'shadow')
        m.box(s*.881,1.132,.86,.154,1.081,2.606,'tide')
        for z in (-.348,1.008,2.063):
            m.box(.758*s,1.128,z,.082,1.018,.125,'steel')
        m.rail((s*.907,1.139,-2.096),(s*.897,2.19,-1.623),.114,'tide')
        m.rail((s*.916,1.104,-.718),(s*.88,2.189,-.719),.113,'teal')
        m.box(s*.918,1.069,-1.329,.086,.083,1.501,'teal')
        for k in range(3):
            z=-.381+.255*k
            side(m,s,.978,[(z,1.321),(z+.64,2.054),(z+.801,2.054),(z+.16,1.321)],'enamel')
        panel(m,s,.973,.843,1.166,2.544,.065,'orange')
        panel(m,s,.975,1.667,1.711,.71,.184,'fuel')
        m.plate(.76*s,.794,-2.166,.297,.211,'ink')
        m.plate(.76*s,.819,-2.193,.223,.152,'metal')
        m.box(.869*s,.841,2.187,.132,.238,.114,'red')
        m.hull(s*.876,.865,.171,2.634,1.082,1.104,1)
        m.hull(s*.899,-1.325,.121,1.284,1.081,1.108,1)
    m.box(.389,1.102,2.131,.805,1.089,.099,'fuel')
    m.box(.319,1.18,2.216,.047,.946,.063,'zinc')
    m.box(.279,1.443,2.263,.224,.061,.04,'metal')
    for z in (.894,1.622):
        m.box(-.418,1.206,z,.503,.514,.571,'enamel',edge='metal')
        m.plate(-.418,1.213,z+.306,.103,.475,'cut')
    m.box(0,.446,-2.156,1.902,.216,.165,'steel')
    m.plate(0,.796,-2.166,1.106,.305,'shadow')
    for i in range(3):m.plate(0,.843+i*.102,-2.191,1.01,.041,'zinc')
    m.plate(.427,1.632,2.199,.491,.342,'glass')
    m.hull(0,0,1.84,4.25,.822,.317)
    m.hull(0,.241,1.881,3.809,.124,2.179,1)
    m.hull(0,-.531,1.848,.156,1.068,1.128)
    m.hull(.39,2.131,.81,.107,1.079,1.116,1)


def salvage():
    burnt()
    collision()
    pile()
    overturned()
