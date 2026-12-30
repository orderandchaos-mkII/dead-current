"""Locker parts, hand tools and warded district keys for the ink-lit shelf."""
from math import pi, tau, sin, cos
from primitives import Ink, X, Y, Z

# Brass and blue nickel key blanks share a shoulder, with a different cut
# and a hand-stamped enamel tag for every lock. Location stays legible in UI.
def access(m, key):
    index = ['RadioKey','LabKey','PayKey','RescueKey','TestKey','GuardKey'].index(key)
    colour = ['aqua','ruby','gold','poppy','orchid','lime'][index]
    metal = 'brass' if index < 3 else 'chrome'
    m.ring(metal,-.31,0,.0,.162,.061)
    m.box(metal,(.20,0,0),(.82,.092,.139),.022)
    m.box('pitch',(.26,-.049,.012),(.66,.01,.021))
    m.box(metal,(-.068,0,.0),(.064,.118,.28),.016)
    for i in range(5):
        d=.061+.024*((index*3+i*7+index*i)%5)
        m.box(metal,(.095+i*.107,0,-.053-d/2),(.083,.078,d),.01)
    m.arc('steel',(-.443,.017,.14),.15,.17,.022,axis='X')
    m.tilted('pitch',(-.27,.138,.196),(.49,.092,.31),-.16,.045)
    m.tilted(colour,(-.27,.084,.196),(.442,.031,.264),-.16,.01)
    m.pin(-.405,.045,.182,.031)
    for j in range(index%3+1):
        m.tilted('ink',(-.26+.063*j,.063,.19+.01*j),(.031,.022,.143),-.16)
    if key=='RescueKey':
        m.cross(-.189,.043,.194,.155)
    return m.done((-.14,-1,.47),-.32+index*.077)

def wrap(m,k):
    if k=='Cloth':
        for i in range(3):
            m.box(['canvas','olive','khaki'][i],(-.04*i,.07*i,.117*i),(1,.56,.17),.05)
            m.stitch(-.38,.32,-.281+i*.07,.011+.114*i,11)
        for x in (-.302,.229):
            m.box('pine',(x,.058,.114),(.119,.754,.444),.032)
            m.clasp(x,-.33,.148,.93)
        m.ring('brass',.345,-.101,.33,.05,.016,'Z')
    elif k=='Filter':
        for i in range(7):
            m.box('paper',(.012*i,0,.047*i),(.71,.53,.045),.006,i*.038)
        m.box('teal',(.02,0,.134),(.295,.67,.39),.015,.16)
        m.box('mint',(.02,0,.339),(.224,.41,.024),0,.16)
        for i in range(3):
            m.box('navy',(.029-.014*i,-.07+.084*i,.354),(.133,.028,.012),0,.16)
    elif k=='Brine':
        m.disk('steel',(0,0,0),.374,.23,Z,8)
        m.disk('chalk',(0,0,.056),.388,.157,Z,8)
        m.disk('ice',(.0,0,.14),.356,.054,Z,8)
        m.box('blue',(0,0,.178),(.197,.59,.05),.012,.24)
        for x,y in [(-.19,-.036),(.188,.04),(.027,.019)]:
            m.box('foam',(x,y,.206),(.065,.065,.065),.01,.47)
    elif k=='Sterile':
        m.pouch(0,0,0,.72,.54,'linen','chalk','teal')
        m.cross(.12,-.125,.142,.176,'teal')
        m.box('aqua',(-.263,-.038,0),(.072,.227,.575),.012)
    elif k=='Kelp':
        for i in range(5):
            m.box(['pine','moss','jade'][i%3],(.015*i,.017*i,.05*i),(.715,.52,.078),.024,.042*i)
        m.box('linen',(.123,.034,.104),(.24,.641,.324),.02,.086)
        m.disk('cherry',(.123,.034,.275),.089,.016)
        for x in [-.24,-.19,-.13]:
            m.box('khaki',(x,.015,.246),(.021,.4,.016),0,.11)
    elif k=='Braid':
        for i in range(6):
            m.ring('mud' if i%2 else 'sand',.007*i,0,i*.058,.285,.083,'Z')
        for x in [-.27,.29]:
            m.box('charcoal',(x,0,.14),(.224,.115,.48),.02)
        m.box('orange',(.01,-.279,.14),(.24,.214,.474),.02)
        m.clasp(0,-.388,.195)
    else:
        for i in range(3):
            m.ring(['iron','teal','pitch'][i],-.25+.254*i,-.027*i,.06*i,.235,.076)
        for x in [-.216,.215]:
            m.box('sand',(x,0,.068),(.087,.244,.719),.023)
            m.pin(x,-.13,.027,.02)
    return m.done((-.38,-1,.84),-.15)

def electrical(m,k):
    if k=='Loom':
        for i,col in enumerate(('ruby','orange','aqua','indigo')):
            r=.262+i*.039
            m.arc(col,(-.09,0,0),r,r,.022,.65,tau-.59)
            for sign in [-1,1]:
                m.brush(col,[(r*.81-.093,0,sign*r*.585),(.35,0,sign*(.19+.034*i))],.022)
        for sign in [-1,1]:
            m.box('pitch',(.357,0,sign*.24),(.19,.124,.203),.022)
            for j in range(4):
                m.box('gold',(.454,0,sign*(.18+j*.04)),(.132,.061,.023))
        m.box('steel',(-.406,0,0),(.216,.106,.119),.02)
    if k=='Driver':
        m.box('jade',(0,0,0),(.864,.093,.57),.022)
        for x in [-.368,.368]:
            for z in [-.227,.227]:
                m.pin(x,-.057,z,.029,'brass')
        for i in range(7):
            m.box('gold',(-.29+i*.067,-.051,-.244),(.044,.021,.132))
            m.box('sand',(-.29+i*.067,-.051,.073),(.012,.016,.23))
        m.box('charcoal',(-.05,-.11,.037),(.422,.159,.26),.021)
        m.box('turquoise',(-.056,-.194,.08),(.249,.015,.049))
        for z in [-.064,.096]:
            m.disk('copper',(.27,-.113,z),.067,.146,Y)
            m.pin(.27,-.196,z)
    if k=='Marrow':
        m.lathe([(-.42,.189,'pitch'),(-.32,.19,'chrome'),(-.288,.2,'pitch'),(.272,.2,'brick'),
                 (.31,.21,'chrome'),(.39,.21,'pitch'),(.406,.139,'copper'),(.471,.12,'gold')])
        m.box('cherry',(0,-.195,.003),(.216,.07,.51),.015)
        for i in range(3):
            m.tilted('honey',(0,-.236,-.105+i*.117),(.162,.022,.053),-.34)
        for x in [-.18,.18]:
            m.box('steel',(x,-.136,0),(.046,.073,.633))
    if k=='Blank':
        m.disk('rubber',(0,0,0),.364,.156,Y,32)
        m.disk('teal',(0,-.067,0),.331,.128,Y,32)
        m.ring('ice',0,-.129,0,.321,.021)
        m.arc('aqua',(0,-.136,0),.289,.289,.026,.8,2.72)
        for x in [-.059,.052]:
            m.tilted('foam',(x,-.14,.02),(.053,.022,.42),.44)
    if k=='Quartz':
        m.box('navy',(0,0,0),(.77,.24,.497),.079)
        for i in range(6):
            m.box('brass',(-.287+i*.113,0,-.265),(.052,.092,.246))
        m.box('indigo',(0,-.119,0),(.726,.07,.413),.032)
        m.poly('orchid',[(-.248,.021),(-.18,.141),(.166,.141),(.26,-.007),(.16,-.144),(-.15,-.144)],-.19,.068)
        m.poly('foam',[(-.219,.018),(-.162,.122),(.094,.116),(.167,.042)],-.232)
        m.box('pink',(.027,-.232,-.037),(.317,.018,.054))
    if k=='Lamp':
        for i,col in enumerate(('aqua','mint','ice')):
            z=i*.137
            m.disk(col,(0,0,z),.052,1.058,X)
            for sign in [-1,1]:
                m.disk('steel',(sign*.51,0,z),.064,.131,X)
        for x in [-.482,.482]:
            m.box('navy',(x,0,.14),(.141,.174,.501),.02)
            m.box('gold',(x,-.094,.14),(.063,.023,.385))
    return m.done((-.31,-1,.42),.12 if k=='Marrow' else -.22)

def mechanical(m,k):
    if k in ('Bush','Rotor','Flask','Spigot','Shuttle'):
        shape={
            'Bush':[(0,.364,'brass'),(.074,.364,'brass'),(.098,.304,'copper'),(.418,.304,'gold'),
                    (.448,.333,'brass'),(.501,.333,'brass'),(.501,.179,'sand'),(.469,.148,'copper'),(.16,.148,'pitch')],
            'Rotor':[(0,.132,'iron'),(.133,.132,'chrome'),(.15,.346,'steel'),(.212,.345,'iron'),
                     (.24,.305,'charcoal'),(.659,.305,'copper'),(.695,.37,'steel'),(.804,.37,'pitch'),
                     (.864,.167,'chrome'),(1.05,.103,'steel'),(1.062,.07,'chrome')],
            'Flask':[(0,.198,'ink'),(.105,.201,'steel'),(.136,.196,'chrome'),(.682,.196,'teal'),
                     (.739,.196,'steel'),(.801,.134,'chrome'),(.931,.13,'pitch'),(.984,.13,'turquoise')],
            'Spigot':[(0,.115,'steel'),(.181,.115,'chrome'),(.181,.168,'brass'),(.244,.168,'brass'),
                      (.274,.138,'pitch'),(.889,.138,'steel'),(.916,.118,'chrome'),(.954,.118,'pitch'),
                      (.965,.069,'brass'),(1.301,.069,'gold')],
            'Shuttle':[(0,.141,'chrome'),(.093,.211,'steel'),(.162,.211,'pitch'),(.206,.179,'honey'),
                       (.416,.179,'copper'),(.478,.188,'ink'),(.507,.209,'steel'),(.612,.167,'chrome'),(.772,.018,'steel')]
        }[k]
        axis=Z if k in ('Flask','Bush') else X
        m.lathe(shape,axis=axis)
        if k=='Rotor':
            for j in range(12):
                a=tau*j/12
                m.tilted('steel',(.45,.30*cos(a),.30*sin(a)),(.43,.039,.043),a,axis='X')
            m.disk('gold',(.84,0,0),.211,.063,X)
        elif k=='Flask':
            m.box('linen',(0,-.187,.526),(.235,.046,.204),.015)
            m.box('orange',(0,-.214,.557),(.135,.013,.046))
            m.arc('pitch',(.19,0,.486),.158,.275,.035,-pi*.55,pi*.55)
        elif k=='Shuttle':
            for i in range(4):
                m.ring('sand',.221+i*.054,0,0,.178,.019,'X')
        elif k=='Spigot':
            for i in range(5):
                m.ring('indigo',.367+i*.063,0,0,.138,.013,'X')
        return m.done((.58,-1,.95 if k=='Bush' else .39),.13 if k=='Flask' else -.28)
    if k=='Slide':
        m.box('indigo',(0,0,0),(1.5,.32,.167),.028)
        for y in [-.12,.12]:
            m.box('chrome',(0,y,.089),(1.48,.091,.116),.01)
        m.box('steel',(-.19,0,.122),(.495,.472,.225),.036)
        for x in [-.35,-.02]:
            for y in [-.137,.137]:
                m.disk('pitch',(x,y,.237),.042,.03)
        m.hazard(-.19,-.244,.126,.38,.096)
    elif k=='Vice':
        m.box('teal',(0,0,-.14),(.933,.535,.114),.027)
        m.disk('pitch',(-.27,0,.015),.128,.68,X)
        for x in [-.211,.28]:
            m.box('jade',(x,0,.115),(.292,.471,.396),.05)
            m.box('chrome',(x,0,.321),(.277,.519,.103),.012)
            m.pin(x,-.254,.15,.054)
        m.disk('chrome',(-.622,0,.046),.038,.56,Z)
        for z in [-.202,.326]:
            m.disk('steel',(-.62,0,z),.073,.083)
    elif k=='Die':
        for x in (-.28,.28):
            m.box('iron',(x,0,0),(.47,.421,.316),.03)
            m.box('chrome',(x,0,.163),(.446,.383,.055),.011)
            m.disk('pitch',(x,0,.191),.134,.019)
            m.ring('copper',x,0,.205,.149,.014,'Z')
            for y in [-.142,.142]:
                m.pin(x+y,-.221,.014,.03,'gold')
    else:
        w,h={'Tile':(.611,.89),'Plate':(.864,.323),'Panel':(1.02,.62)}[k]
        for i in range(3 if k=='Plate' else 2):
            pigment={'Tile':'clay','Plate':'steel','Panel':'indigo'}[k]
            m.box(pigment,(-.034*i,-.091*i,.067*i),(w,.102,h),.017)
        if k=='Plate':
            for i in range(4):
                m.pin(-.376+i*.202,-.24,.14,.063,'pitch')
            m.box('orange',(-.07,-.238,.14),(.054,.02,.31))
        else:
            m.box('sand' if k=='Tile' else 'steel',(-.035,-.145,.067),(w-.09,.038,h-.101),.012)
            if k=='Tile':
                for i in range(3):
                    m.box('brick',(-.226+i*.182,-.173,.04),(.039,.028,.63))
            else:
                m.hazard(-.12,-.177,.146,.484,.125)
                for x in [-.413,.341]:
                    for z in [-.107,.238]:
                        m.pin(x,-.18,z,.039)
    return m.done((-.38,-1,.81 if k in ('Die','Slide','Vice') else .42),-.16)

def tools(m,k):
    if k in ('Shears','Forceps','Snips'):
        long=k!='Snips'
        for i in (-1,1):
            m.poly('chrome' if i==1 else 'steel',[(-.341,.079*i),(-.314,.16*i),
                   (.016,.055*i),(.564 if long else .261,-.093*i),
                   (.494 if long else .184,-.145*i),(0,-.042*i)],i*.038,.059)
            if long:
                m.arc('orange' if k=='Shears' else 'steel',(-.389,0,.151*i),
                      .174 if k=='Shears' else .119,.119,.044)
            else:
                m.tilted('ruby',(-.276,0,.137*i),(.396,.146,.125),.294*i,.038)
                m.tilted('brick',(-.433,0,.182*i),(.073,.161,.139),.299*i,.022)
        m.pin(.0,-.079,0,.058,'brass')
    if k=='Rivet':
        m.poly('navy',[(-.09,.046),(.104,.066),(.298,-.58),(.164,-.64)],0,.19)
        m.poly('poppy',[(-.163,-.14),(-.103,-.13),(-.054,-.61),(-.18,-.61)],0,.107)
        m.box('steel',(-.083,0,.055),(.571,.22,.254),.036)
        m.disk('brass',(-.42,0,.064),.069,.226,X)
        m.pin(.043,-.117,.055,.059)
        m.box('gold',(-.205,-.125,.047),(.156,.027,.083))
    if k=='Awl':
        m.lathe([(-.51,.04,'mud'),(-.466,.111,'clay'),(-.347,.126,'copper'),(-.15,.086,'clay'),
                 (-.118,.076,'pitch'),(.0,.064,'gold')],axis=X)
        m.brush('chrome',[(0,0,0),(.265,0,0),(.349,0,.064),(.409,0,.145),(.444,0,.267)],.035)
        m.disk('brass',(-.294,0,0),.125,.034,X)
    if k in ('Gauge','OpticKey'):
        m.box('chrome',(0,0,0),(.91,.101,.116),.014)
        for i in range(12):
            m.box('pitch',(-.174+i*.049,-.062,.019),(.011,.02,.068 if i%3==0 else .03))
        for x in [-.342,.131]:
            m.box('steel',(x,0,-.056),(.145,.15,.273),.015)
            m.box('brass' if k=='OpticKey' else 'chrome',(x,0,-.205),(.062,.072,.22))
            if k=='OpticKey':
                m.disk('navy',(x,0,.118),.061,.144)
            else:
                m.pin(x,-.086,-.062,.041)
                m.box('chrome',(x,0,.129),(.064,.084,.205))
        if k=='Gauge':
            m.box('indigo',(.125,-.092,-.026),(.248,.057,.167),.017)
            m.box('aqua',(.124,-.126,0),(.17,.016,.069))
    if k in ('Meter','Scale'):
        w,h=(.489,.786) if k=='Meter' else (.921,.333)
        m.box('pitch',(0,0,0),(w,.349,h),.039)
        m.box('orange' if k=='Meter' else 'teal',(0,-.18,0),(w-.025,.085,h-.019),.025)
        if k=='Meter':
            m.box('linen',(0,-.224,.174),(.364,.022,.211))
            m.tilted('ruby',(.025,-.246,.179),(.019,.014,.176),.49)
            m.disk('indigo',(0,-.239,-.108),.129,.082,Y)
            m.tilted('ice',(.014,-.292,-.106),(.041,.021,.172),-.37)
            for x in [-.114,.114]:
                m.pin(x,-.243,-.295,.033,'pitch')
        else:
            m.disk('steel',(-.17,0,.212),.26,.085,Z)
            m.disk('chrome',(-.17,0,.272),.318,.052,Z)
            m.box('navy',(-.102,-.226,.012),(.42,.041,.164))
            for i in range(4):
                m.box('aqua',(-.21+.077*i,-.25,.012),(.029,.014,.073))
            m.pin(.313,-.224,0,.048,'poppy')
    return m.done((-.21,-1,.39),-.29 if k not in ('Meter','Rivet') else .15)

def build(key):
    m=Ink(key)
    if key in ('RadioKey','LabKey','PayKey','RescueKey','TestKey','GuardKey'):
        return access(m,key)
    k=key[3:]
    if k in ('Cloth','Filter','Brine','Sterile','Kelp','Braid','Seal'):
        return wrap(m,k)
    if k in ('Loom','Driver','Marrow','Blank','Quartz','Lamp'):
        return electrical(m,k)
    if k in ('Bush','Rotor','Flask','Spigot','Shuttle','Slide','Vice','Die','Tile','Plate','Panel'):
        return mechanical(m,k)
    return tools(m,k)
