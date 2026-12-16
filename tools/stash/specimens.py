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


def build(key):
    return {'LumenCinder':cinder,'VesperLace':lace,'KiteWisp':wisp,'SplitJaw':jaw,
            'GallBladder':gall,'HaloEye':iris,'SumpMucus':mucus,'NerveWhorl':whorl}[key](Ink(key))
