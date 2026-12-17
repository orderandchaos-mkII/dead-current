"""Small induction packs and sealed Throughborn trophies for the Blender shelf."""
from math import pi,tau,sin,cos
from primitives import Ink,Y


def cinder(m):
    # A heat-stained ceramic comb with four red wedges.
    m.box('brick',(0,0,.23),(.97,.45,.39),.048)
    m.box('charcoal',(0,-.025,.34),(.995,.492,.22),.036)
    for x in (-.364,-.122,.122,.364):
        m.box('copper',(x,0,.48),(.214,.325,.46),.036)
        m.lathe([(0,.126,'fire'),(.119,.107,'orange'),(.233,.032,'salmon')],(x,0,.694),n=5)
        m.box('honey',(x,-.171,.557),(.075,.019,.139),.008)
        m.box('ink',(x,-.242,.183),(.087,.018,.227),.004)
    m.box('orange',(0,-.286,.33),(.53,.03,.157),.016)
    m.hazard(0,-.305,.33,.448,.101,4)
    return m.done((.5,-1,.41),-.12)


def lace(m):
    # Blue induction tape loops back through the exposed sockets.
    m.box('navy',(0,0,.32),(1.08,.33,.56),.062)
    m.box('steel',(0,0,.56),(1.13,.37,.094),.018)
    m.box('iceblue',(0,-.176,.29),(.943,.034,.384),.021)
    for x in (-.295,.295):
        m.disk('pitch',(x,-.212,.30),.169,.045,Y)
        m.disk('chrome',(x,-.232,.30),.084,.052,Y)
        m.disk('ink',(x,-.262,.30),.048,.021,Y,6)
    m.hazard(0,-.202,.155,.20,.058,2)
    for j in range(4):
        x=-.373+.244*j
        m.box('brass',(x,0,.661),(.137,.157,.122),.012)
        m.brush('aqua' if j%2 else 'blue',[(x,0,.69),(x,.01,.935),
            (x+.081,-.088,1.036),(x+.148,-.166,.981),(x+.15,-.161,.526)],.041)
    return m.done((-.39,-1,.32),.19)


def wisp(m):
    for i,x in enumerate((-.208,.193)):
        m.lathe([(.02,.144,'charcoal'),(.10,.173,'iron'),(.143,.165,'chrome'),
                 (.195,.165,'ink'),(.586,.164,'grape'),(.625,.171,'orchid'),
                 (.689,.171,'ruby'),(.76,.124,'rubber')],(x,0,0),n=10)
        m.arc('pink',(x,-.03,.819),.091,.149,.033)
        m.disk('spark',(x,-.022,.863),.047,.07,Y)
        for k in range(3):
            m.tilted('pink',(x,-.16,.25+k*.094),(.166,.02,.045),-.17)
    m.box('steel',(0,0,.53),(.827,.361,.126),.021)
    m.box('linen',(0,-.191,.53),(.266,.034,.088),.008)
    return m.done((.57,-1,.31),.175)


def jaw(m):
    for side in (-1,1):
        teeth=[]
        for j in range(9):
            u=j/8
            x=side*(.13+.236*sin(u*pi*.89))
            z=1.38-1.17*u
            teeth.append((x,-.053*sin(u*tau),z))
            length=(.19+.081*sin(j*2.4)) if 0<j<8 else .135
            m.lathe([(0,.063,'tan'),(.053,.061,'bone'),(length,.004,'chalk')],
                    (x,-.034,z),(-side,.09,.58),n=7)
        m.brush('brick',teeth,.097)
        m.brush('sand',[(x+.061*side,y-.074,z+.026) for x,y,z in teeth],.055)
        m.oval('blood',(side*.189,0,.185),(.153,.17,.17))
        m.brush('ruby',[(side*.17,-.07,.195),(side*.243,-.104,.041),
                        (side*.172,-.122,-.079),(side*.242,-.162,-.16)],.029)
    m.oval('brick',(0,.03,.14),(.219,.138,.163))
    m.oval('honey',(0,-.08,.141),(.127,.096,.127))
    m.disk('ink',(0,-.18,.138),.059,.019,Y)
    return m.done((-.223,-1,.104),.12)


def gall(m):
    m.oval('teal',(0,0,.38),(.397,.319,.406),3)
    for x,y,z,r in ((-.188,-.11,.36,.232),(.13,-.143,.299,.253),
                    (.055,-.101,.517,.225),(.16,-.054,.64,.122)):
        m.oval('glass',(x,y,z),(r,r*.87,r*.94))
    for side in (-1,1):
        x=.142*side
        m.brush('pine',[(x,-.164,.548),(x*1.35,-.025,.713),(x,.012,.87),
                        (x+.127,.018,.986),(x+.139,.023,1.12)],.068)
        m.oval('ruby',(x+.139,.023,1.122),(.07,.07,.032))
        m.brush('cobalt',[(x,-.146,.675),(x*.68,-.32,.495),
                          (x*1.6,-.352,.308),(x*.56,-.315,.198)],.023)
    for i in range(5):
        m.oval('mint',(-.15+.046*i,-.364,.342+.045*i),(.026,.041,.031),1)
    return m.done((.33,-1,.39),-.255)


def iris(m):
    # The nerve root is still wrapped around its own eye.
    m.oval('linen',(0,0,.49),(.412,.38,.412),3)
    m.arc('blood',(0,-.15,.49),.41,.415,.044,-.86*pi,.8*pi)
    m.oval('plum',(.04,-.272,.51),(.313,.14,.312))
    m.oval('ruby',(.04,-.326,.51),(.254,.145,.254),3)
    m.arc('orange',(.04,-.426,.51),.19,.19,.019)
    m.oval('pitch',(.04,-.445,.51),(.089,.069,.213))
    m.oval('foam',(-.04,-.518,.608),(.04,.023,.042))
    m.brush('brick',[(.22,.103,.31),(.416,.24,.303),(.608,.083,.127),(.56,-.251,.091),
                     (.34,-.45,.109),(.24,-.532,.034)],.057)
    for j in range(4):
        a=2.1+j*1.23
        m.brush('blood',[(cos(a)*.4,-.08,.49+sin(a)*.4),
                          (cos(a+.1)*.35,-.214,.49+sin(a+.1)*.35),
                          (cos(a)*.291,-.293,.49+sin(a)*.291)],.012)
    return m.done((.12,-1,.144),-.151)


def mucus(m):
    # Ragged membrane dripping over the rim of a shallow sample tin.
    m.lathe([(0,.341,'iron'),(.062,.424,'chrome'),(.258,.447,'navy'),
             (.29,.47,'iceblue'),(.349,.47,'chrome'),(.364,.414,'pitch')],n=14)
    for k in range(7):
        a=tau*k/7
        r=.156+.045*sin(3.21*k)
        m.oval('jade',(.268*cos(a),.264*sin(a),.353),(r,r,r*1.1))
    m.oval('glass',(0,0,.446),(.303,.256,.242))
    m.brush('lime',[(-.099,.04,.52),(.081,.047,.638),(.229,.005,.843),(.206,-.05,.983)],.048)
    for x,z in ((-.197,.151),(.036,.083),(.157,.227)):
        m.brush('lime',[(x,-.247,.465),(x,-.432,.411),(x,-.482,.328),(x,-.475,z)],.037)
        m.oval('lime',(x,-.475,z),(.061,.051,.07))
    for x,z in ((-.176,.552),(-.058,.621),(.181,.774)):
        m.oval('mint',(x,-.218,z),(.056,.059,.053))
    return m.done((-.39,-1,.496),-.044)


def whorl(m):
    for side in (-1,1):
        for j in range(4):
            a=.43+.18*j
            line=[(.3*side*sin(a+i*.42),-.105+.127*cos(i*.7+j),.22+.073*i) for i in range(10)]
            m.brush(('blood','orchid','brick','ruby')[j],line,.045)
            x,y,z=line[-1]
            m.oval('pink',(x,y,z),(.05,.05,.068))
        m.brush('sand',[(.075*side,-.03,.408),(.166*side,0,.097),
                        (.293*side,0,.094),(.35*side,0,.015)],.049)
    m.oval('grape',(0,-.075,.58),(.228,.217,.265))
    for i in range(6):
        a=tau*i/6
        x=.283*cos(a)
        z=.574+.311*sin(a)
        m.oval('linen',(x,-.144,z),(.114,.093,.109))
        m.oval('pitch',(x,-.229,z),(.048,.051,.053))
    m.oval('aqua',(0,-.248,.574),(.133,.098,.131))
    m.disk('pitch',(0,-.341,.574),.073,.02,Y,7)
    return m.done((-.257,-1,.305),.306)


def diver_bell(m):
    # Ship's handbell. Green salt collects under the flared skirt. Loose
    # strands fall away from the knot around a pale, half-hidden clapper.
    m.ring('pitch',0,0,1.044,.142,.053)
    m.ring('brass',0,-.009,1.044,.142,.035)
    m.arc('aqua',(0,-.018,1.044),.136,.136,.014,.41,1.84)
    m.lathe([(.302,.46,'pitch'),(.338,.483,'brass'),(.373,.481,'sand'),
             (.41,.408,'patina'),(.467,.347,'brass'),(.614,.295,'copper'),
             (.776,.278,'brass'),(.816,.266,'patina'),(.883,.205,'tan'),
             (.91,.109,'brass'),(.945,.107,'pitch'),(.982,.071,'sand')],n=18)
    for z,r,c,w in ((.312,.465,'pitch',.019),(.408,.409,'pitch',.011),
                    (.446,.372,'patina',.015),(.75,.284,'brick',.016),
                    (.787,.282,'gold',.015)):
        m.ring(c,0,0,z,r,w,'Z')
    m.disk('pitch',(0,0,.299),.434,.027)
    m.disk('patina',(0,0,.267),.14,.188)
    m.oval('aqua',(0,-.012,.184),(.149,.139,.162),3)
    m.oval('chalk',(.052,-.136,.156),(.043,.021,.034))
    m.disk('pitch',(0,-.308,.607),.139,.047,Y,12)
    m.ring('gold',0,-.333,.607,.125,.012)
    for i in (-1,0,1):
        m.box('aqua',(i*.052,-.344,.607),(.018,.018,.153-.051*abs(i)),.004)
    for i in (-1,1):
        for j in range(3):
            m.pin(.19*i,-.252,.534+j*.064,.014,'linen' if j==2 else 'brass')
    for j in range(5):
        x=(j-2)*.051
        m.brush('charcoal' if j%2 else 'pitch',[(x*.37,-.09,.32),
            (x,-.135,.234),(x+.041,-.143,.138),(x*1.52,-.167,.018),
            (x*1.64-.067,-.172,-.067+.023*j),(x*1.72-.043,-.22,-.142+.016*j)],.016)
    m.ring('blood',0,0,.224,.152,.031,'Z')
    m.ring('pink',0,0,.254,.149,.019,'Z')
    # The eye is below the rim, so the underside and the hair read at 64 px.
    return m.done((.23,-1,-.39),-.34)


def red_reel(m):
    # A cracked seven-spoke bobbin with one loose knot of red oxide tape.
    m.disk('pitch',(0,0,.52),.465,.29,Y,28)
    m.disk('ruby',(0,-.014,.52),.451,.256,Y,32)
    for i in range(7):
        a=tau*i/7+.18
        m.disk('sand',(.283*cos(a),-.159,.52+.283*sin(a)),.104,.035,Y,11)
        m.disk('pitch',(.283*cos(a),-.186,.52+.283*sin(a)),.083,.033,Y,11)
        m.disk('blood',(.284*cos(a),-.204,.52+.284*sin(a)),.059,.017,Y,9)
        m.disk('copper',(.386*cos(a+.44),-.169,.52+.386*sin(a+.44)),.023,.047,Y,6)
    m.disk('charcoal',(0,-.155,.52),.162,.1,Y,16)
    m.disk('pink',(0,-.219,.52),.123,.053,Y,13)
    m.disk('pitch',(0,-.253,.52),.067,.024,Y,6)
    m.brush('ruby',[(.436,.008,.522),(.46,-.072,.238),(.316,-.128,.053),
                    (-.223,-.126,.027),(-.447,-.18,.217),(-.552,-.19,.149)],.039)
    m.brush('pink',[(-.542,-.19,.147),(-.498,-.219,.084),(-.565,-.246,.033)],.021)
    return m.done((.32,-1,.315),.154)


def slip(key):
    # One folded keepsake per drawing. The same silhouette on the small
    # cover and large print makes it possible to sort them at a glance.
    m=Ink(key)
    seals=('ruby','orange','iceblue','brick','plum','turquoise','jade','cobalt')
    names=('RelaySlip','SpindleSlip','ColdSlip','RailSlip','ChapelSlip','DrainSlip','DredgeSlip','FerrySlip')
    n=names.index(key)
    colour=seals[n]
    height=1 if n not in (3,7) else .77
    m.tilted('tan',(.013,.05,.5),(.735,.051,height),.102)
    m.tilted('sand',(-.041,.006,.501),(.755,.04,height),-.037)
    m.poly('linen',[(-.39,.495-height/2),(.14,.47-height/2),(.32,.61-height/2),
                    (.365,.5+height/2),(-.369,.516+height/2)],-.038,.053)
    m.poly('khaki',[(.14,.47-height/2),(.32,.61-height/2),(.143,.64-height/2)],-.076,.029)
    m.box(colour,(-.009,-.078,.5+.414*height),(.702,.024,.087),.008)
    m.box('pitch',(-.194,-.087,.5-.35*height),(.255,.026,.029),.005)
    m.box('pitch',(-.232,-.087,.5-.26*height),(.181,.026,.025),.005)
    def pen(*path,paint='pitch',radius=.022):
        m.brush(paint,[(x,-.101,.506+y*height) for x,y in path],radius)
    if n==0:
        pen((-.18,-.184),(-.027,.259),(.095,-.191))
        pen((-.202,.252),(-.156,.155),(-.169,.073))
        pen((.116,.118),(.164,.209),(.151,.284))
    elif n==1:
        pen((-.288,-.185),(-.294,.083),(-.064,.003),(-.069,.129),(.148,.022),(.184,.287),(.247,.279),(.255,-.165))
        pen((-.208,-.124),(.124,-.126),paint=colour)
    elif n==2:
        for i in range(3):
            x,y=.224*cos(i*pi/3),.224*sin(i*pi/3)
            pen((x,y),(-x,-y))
        m.disk('iceblue',(0,-.113,.51),.067,.038,Y,8)
    elif n==3:
        pen((-.199,-.219),(-.056,.208));pen((.176,-.219),(.044,.208))
        for j in range(3):
            x=.254-.039*j
            pen((-x,-.182+j*.173),(x,-.182+j*.173),radius=.018)
    elif n==4:
        pen((-.191,-.162),(-.183,.016),(-.019,.193),(.138,.016),(.152,-.162))
        pen((-.018,.116),(-.018,.31));pen((-.099,.241),(.066,.241))
        m.disk('ruby',(-.016,-.106,.499),.074,.036,Y,8)
    elif n==5:
        for i in range(2):
            x=-.254+i*.225
            pen((x,-.131),(x,.128),(x+.083,.209),(x+.193,.205),(x+.201,-.02))
        pen((-.265,-.146),(-.141,-.127),(.04,-.173),(.21,-.123),paint=colour)
    elif n==6:
        pen((-.24,-.137),(-.235,.193),(.228,.21),(.246,.161),(-.213,.124))
        pen((-.151,.16),(-.131,.294),(.189,.201))
        pen((.181,.142),(.182,-.089),(.121,-.121),(.097,-.083))
    else:
        pen((-.283,.019),(-.166,-.16),(.105,-.161),(.251,.025),(-.283,.019))
        pen((-.15,.03),(-.084,.179),(.092,.177),(.116,.027))
        pen((-.088,.185),(-.107,.302),paint=colour)
    m.disk(colour,(.22,-.121,.5-.249*height),.078,.033,Y,10)
    m.disk('chalk',(.22,-.142,.5-.249*height),.033,.029,Y,6)
    if n%2==0:m.tilted('khaki',(-.227,-.108,.5+.464*height),(.226,.041,.094),-.28,.007)
    return m.done((.18,-1,.213),(.123 if n%2 else -.157))


def build(key):
    if key.endswith('Slip'):return slip(key)
    return {'LumenCinder':cinder,'VesperLace':lace,'KiteWisp':wisp,'SplitJaw':jaw,
            'GallBladder':gall,'HaloEye':iris,'SumpMucus':mucus,'NerveWhorl':whorl,'RedReel':red_reel,'DiverBell':diver_bell}[key](Ink(key))
