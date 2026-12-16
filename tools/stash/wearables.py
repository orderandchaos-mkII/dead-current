"""Stitched packs, field harnesses and helmets for the studio's inventory camera."""
from math import sin,cos,tau,pi
from primitives import Ink,X,Y,Z

def harness(m,k):
    simple=k=='Satchel'
    if simple:
        m.box('mud',(0,0,.36),(1.014,.38,.698),.078)
        m.box('khaki',(0,-.019,.34),(.968,.39,.616),.063)
        m.box('canvas',(0,-.074,.541),(1.004,.386,.391),.076)
        m.poly('khaki',[(-.431,.652),(.428,.652),(.446,.47),(.378,.337),(-.362,.323),(-.441,.398)],-.26,.045)
        m.stitch(-.386,.386,-.282,.382,12)
        for d in (-1,1):
            m.tilted('mud',(d*.296,-.275,.347),(.097,.065,.344),-.047*d,.015)
            m.clasp(d*.297,-.316,.314,.841)
            m.pin(d*.303,-.333,.216,.014)
        m.brush('mud',[(-.46,0,.617),(-.514,0,.875),(-.312,.05,1.024),(.234,.047,1.146),
                      (.502,.0,1.014),(.55,-.046,.756),(.471,0,.507)],.052)
        m.tilted('brass',(.377,.016,1.083),(.081,.144,.144),.604,.014)
        m.tilted('tan',(.044,-.236,.194),(.12,.017,.041),-.41)
        m.pin(0,-.308,.484,.042)
        return m.done((.542,-1,.296),-.159)
    for d in (-1,1):
        m.tilted('mud',(d*.267,0,.684),(.116,.105,.716),d*.326,.022)
        m.tilted('canvas',(d*.273,-.027,.704),(.103,.115,.674),d*.326,.019)
        m.tilted('mud',(d*.233,.077,.78),(.104,.13,.67),-d*.772,.023)
        m.clasp(d*.311,-.095,.81,.941)
    m.box('mud',(0,.063,.262),(1.166,.168,.273),.056)
    m.box('canvas',(0,.026,.258),(1.211,.147,.186),.05)
    for i in range(4):m.pouch(-.434+i*.287,-.108,.278,.246,.378,'canvas','khaki')
    return m.done((-.165,-1,.29),.041)

def pack(m,k):
    post=k=='Courier'
    big=k=='Hauler'
    tall=1.103 if post else 1.251 if big else 1.362
    fabric,shadow,strap,trim={
        'Courier':('orange','clay','charcoal','linen'),
        'Survey':('olive','moss','mud','khaki'),
        'Hauler':('denim','indigo','rubber','cherry')
    }[k]
    m.brush(strap,[(-.136,0,tall-.068),(-.129,0,tall+.061),(-.074,0,tall+.123),(.083,0,tall+.123),
                    (.137,0,tall+.061),(.137,0,tall-.068)],.037)
    for d in (-1,1):
        m.brush(strap,[(d*.22,.14,tall-.125),(d*.316,.287,tall-.073),(d*.311,.47,tall*.7),
                       (d*.313,.45,tall*.294),(d*.234,.203,.136)],.071,X)
    m.box(shadow,(0,0,tall*.5),(.801,.544,tall),.141)
    m.box(fabric,(0,-.102,tall*.5),(.796,.513,tall-.084),.116)
    m.box(shadow,(0,-.188,tall-.19),(.851,.397,.381),.09)
    m.box(fabric,(0,-.204,tall-.165),(.821,.411,.295),.091)
    m.box(trim,(0,-.401,tall-.207),(.698,.042,.075),.018)
    m.stitch(-.318,.317,-.419,tall-.109,12)
    for d in (-1,1):
        m.box(strap,(.279*d,-.223,tall-.214),(.071,.436,.401),.026)
        m.clasp(.279*d,-.429,tall-.282,1.0,'iron' if post or big else 'brass')
        m.tilted(strap,(.269*d,-.429,tall-.427),(.068,.042,.233),d*.14,.013)
        m.pouch(.445*d,-.137,.35,.208,.494,shadow,fabric,strap)
    if post:
        m.box('steel',(0,-.316,.33),(.649,.216,.435),.063)
        m.box('denim',(0,-.359,.33),(.568,.194,.35),.042)
        m.box('orange',(0,-.433,.32),(.471,.092,.272),.026)
        m.box('linen',(0,-.478,.343),(.397,.016,.074))
        m.box('rubber',(0,-.313,.52),(.076,.341,.769),.025)
        m.clasp(0,-.487,.56,1.178,'chrome')
        m.box('steel',(-.416,-.124,.59),(.196,.28,.389),.029)
    elif big:
        m.pouch(.064,-.394,.687,.586,.274,'denim','steel',strap)
        m.disk('blood',(.051,-.41,.217),.171,.812,X)
        for d in (-1,1):
            m.disk('rubber',(d*.213,-.41,.217),.187,.067,X)
            m.disk('cherry',(.051+d*.407,-.41,.217),.152,.021,X)
            m.ring('clay',.051+d*.428,-.41,.217,.081,.021,'X')
        m.box('cherry',(-.379,-.339,.687),(.161,.217,.51),.05)
        m.lathe([(0,.097,'pitch'),(.691,.095,'pewter'),(.721,.097,'steel'),(.755,.067,'blood')],(-.47,.012,.359))
        for i in range(2):m.disk('ink',(-.47,.012,.548+.368*i),.115,.063)
        m.brush('brass',[(-.519,-.308,.244),(-.604,-.317,.766),(-.571,-.186,1.197),(-.304,-.102,1.309)],.029)
    else:
        m.disk('linen',(0,.0,tall+.067),.177,.841,X)
        for d in (-1,1):
            m.disk('mud',(d*.227,0,tall+.067),.194,.065,X)
            m.disk('sand',(d*.427,0,tall+.067),.161,.024,X)
            m.ring('mud',d*.448,0,tall+.067,.084,.023,'X',15)
            m.pouch(.161*d,-.378,.351,.273,.532,'olive','canvas',strap)
        m.box('mud',(0,-.334,.813),(.694,.108,.1),.037)
        m.pouch(0,-.398,.847,.352,.267,'canvas','khaki')
        m.brush('pine',[(.354,-.41,.665),(.446,-.446,.411),(.476,-.394,.24)],.026)
    return m.done((-.664,-1,.339) if big else (.519,-1,.29),.047 if post else -.036)

def goggles(m):
    m.arc('charcoal',(0,.13,.312),.491,.539,.08,.11,pi-.11,n=22)
    m.arc('mud',(0,.225,.318),.488,.533,.062,.072,pi-.072,n=22)
    m.box('ink',(0,.084,.39),(.811,.289,.251),.073)
    m.tilted('denim',(0,.119,.618),(.19,.164,.55),.206,.034,'X')
    m.box('iron',(0,-.068,.499),(.269,.297,.243),.049)
    m.hazard(.0,-.219,.539,.214,.059)
    for d in (-1,1):
        x=d*.218
        m.lathe([(-.544,.132,'charcoal'),(-.54,.189,'rubber'),(-.44,.205,'iron'),(-.411,.188,'pitch'),
                 (-.198,.153,'indigo'),(-.087,.197,'steel'),(.166,.174,'rubber')],(x,0,.251),Y,n=12)
        m.disk('pine',(x,-.558,.251),.132,.035,Y)
        m.disk('lime',(x,-.576,.251),.102,.023,Y)
        m.oval('foam',(x+.034,-.599,.311),(.034,.015,.032))
        m.ring('mud',x,-.549,.251,.153,.018)
    return m.done((.728,-1,.645),-.125)

def helmet(m,k):
    full=k=='Visor'
    shell='charcoal' if full else 'denim'
    trim='iron' if full else 'steel'
    m.lathe([(.258,.451,'pitch'),(.348,.495,'rubber'),(.4,.5,trim),(.551,.47,shell),
             (.703,.401,shell),(.781,.301,trim),(.847,.16,shell),(.865,.046,shell)],n=18)
    for d in (-1,1):
        x=.446*d
        m.brush('iron' if full else 'orange',[(.128*d,-.473,.397),(.133*d,-.447,.564),
                (.128*d,-.34,.719),(.123*d,-.18,.814),(.116*d,.064,.847),(.129*d,.23,.759)],.039,X)
        m.disk('rubber',(x,0,.306),.232,.128,X,12)
        m.disk('steel',(x*1.124,0,.301),.199,.09,X,12)
        m.disk('pitch',(x*1.217,0,.299),.152,.026,X,12)
        for i in range(4):
            m.box('iron',(d*.563,-.013,.224+.046*i),(.021,.212,.021))
        m.pin(d*.334,-.361,.51,.024)
        m.pin(d*.298,-.365,.604,.018,'brass')
    if full:
        m.box('ink',(0,-.248,.216),(.717,.378,.512),.114)
        m.box('indigo',(0,-.36,.18),(.614,.326,.434),.091)
        m.box('pitch',(0,-.411,.329),(.823,.347,.211),.071)
        m.box('teal',(0,-.436,.318),(.751,.316,.096),.041)
        m.box('aqua',(0,-.463,.331),(.711,.295,.032),.013)
        m.box('mint',(.169,-.612,.333),(.283,.012,.016))
        m.poly('iron',[(-.195,.079),(-.162,.215),(.0,.256),(.161,.215),(.195,.077),(.133,-.052),(-.138,-.052)],-.52,.166)
        for j in range(4):
            m.box('ink',(0,-.611,.016+j*.044),(.237,.027,.022))
        for d in (-1,1):
            m.disk('indigo',(d*.279,-.446,.079),.105,.194,Y,10)
            m.disk('pitch',(d*.279,-.551,.079),.065,.044,Y,10)
            m.ring('brass',d*.279,-.559,.079,.062,.014)
    else:
        m.box('iron',(0,-.286,.349),(.863,.663,.058),.023)
        m.box('pitch',(0,-.261,.313),(.821,.649,.041),.017)
        m.brush('mud',[(-.42,0,.23),(-.319,-.103,.043),(-.178,-.222,-.111),
                       (.106,-.241,-.115),(.282,-.174,-.008),(.42,0,.244)],.039)
        m.clasp(.142,-.234,-.071,.742)
    return m.done((.814,-1,.375),.042)

def armour(m,key):
    heavy=key=='Carapace'
    liner=key=='Liner'
    fabric='indigo' if liner else 'charcoal' if heavy else 'moss'
    trim='iron' if heavy or liner else 'khaki'
    points=[(-.382,0),(-.442,.1),(-.452,.623),(-.333,.714),(-.322,1.079),(-.196,1.126),
            (-.133,1.024),(0,.964),(.133,1.024),(.196,1.126),(.322,1.079),(.333,.714),(.452,.623),
            (.442,.1),(.382,0)]
    m.poly(fabric,points,.0,.162 if liner else .314)
    edge='tan' if liner else 'pitch'
    y=-.086 if liner else -.158
    m.brush(edge,[(x,y,z) for x,z in points+[points[0]]],.019)
    if liner:
        for j in range(6):
            for i in range(5 if j%2==0 else 4):
                x=(i-(2 if j%2==0 else 1.5))*.168
                if abs(x)>.266 and j>=4:continue
                z=.122+j*.161
                m.disk('pitch',(x,y-.023,z),.098,.036,Y,6)
                m.disk('denim' if (i+j)%2 else 'charcoal',(x,y-.048,z),.084,.036,Y,6)
        return m.done((-.289,-1,.224),-.063)
    for d in (-1,1):
        m.box('rubber' if heavy else 'olive',(d*.306,.0,1.038),(.192,.475,.201),.063)
        m.tilted(fabric,(d*.307,-.177,.886),(.158,.177,.378),d*.229,.031)
        m.clasp(d*.278,-.282,.871,1.204,trim)
        for j in range(3):
            m.box('mud' if not heavy else 'pitch',(d*.411,0,.177+.166*j),(.183,.401,.115),.019)
            m.box(trim,(d*.443,-.192,.178+.166*j),(.085,.082,.089),.017)
    if heavy:
        m.ring('iron',0,.04,1.092,.221,.055,'Z')
        m.poly('steel',[(-.342,.758),(-.208,.924),(0,.842),(.207,.924),(.35,.742),(.216,.488),(-.22,.488)],-.229,.143)
        m.poly('charcoal',[(-.239,.678),(0,.789),(.239,.674),(.163,.531),(-.16,.531)],-.314,.044)
        m.hazard(0,-.35,.657,.313,.083)
        for j in range(3):
            z=.09+j*.142
            m.poly('iron' if j%2 else 'denim',[(-.278,z+.082),(0,z+.129),(.28,z+.082),(.247,z-.035),(0,z),(-.252,z-.039)],-.251,.16)
        for d in (-1,1):
            m.tilted('iron',(d*.484,.0,.882),(.248,.492,.368),-.545*d,.054)
            m.tilted('denim',(d*.489,-.213,.889),(.182,.101,.272),-.545*d,.025)
    else:
        m.box('olive',(0,-.162,.585),(.467,.138,.428),.031)
        for j in range(4):
            m.box('canvas',(0,-.247,.463+.074*j),(.422,.039,.043),.008)
        m.box('blood',(-.028,-.266,.698),(.248,.026,.103))
        m.box('linen',(-.036,-.28,.699),(.137,.017,.026))
        for i in range(3):
            m.pouch((i-1)*.237,-.249,.224,.205,.309,'olive','canvas')
    return m.done((.464,-1,.274),-.019)

def build(key):
    m=Ink(key)
    if key in ('Webbing','Satchel'): return harness(m,key)
    if key in ('Courier','Survey','Hauler'): return pack(m,key)
    if key in ('Shell','Visor'): return helmet(m,key)
    if key=='NightGlass':return goggles(m)
    return armour(m,key)

