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


def larynx(m):
    # The fused throat opens into seven asymmetric organ pipes.
    for j,height in enumerate((.74,.92,1.03,1.23,1.15,.86,.68)):
        x=(j-3)*.164
        z=.34-.037*abs(j-3)
        m.oval('brick',(.65*x,.02,z),(.141,.14,.205))
        v=(x*.43,-.17,.98)
        m.lathe([(0,.095,'brick'),(.27,.10,'blood'),(height-.39,.065,'plum'),
                 (height-.274,.092,'orchid'),(height-.24,.092,'pink'),
                 (height-.242,.059,'linen'),(height-.31,.043,'brick'),
                 (height-.39,.012,'ink')],(x*.69,.1,z-.045),v,9)
    m.oval('plum',(0,-.066,.29),(.378,.21,.283))
    for j in range(3):
        z=.444-j*.115
        w=.464-j*.088
        m.brush('salmon' if j==0 else 'ruby',[(-w,-.086,z+.082),(-.51*w,-.241,z),
            (0,-.29,z-.072),(.55*w,-.24,z),(.97*w,-.09,z+.118)],.041)
    m.brush('blood',[(-.065,.03,.11),(.08,-.06,-.018),(.034,-.065,-.139)],.069)
    m.disk('spark',(0,-.335,.367),.041,.022,Y,8)
    return m.done((-.13,-1,.49),.15)


def cord(m):
    # An exposed auditory nerve in a coiled exchange lead.
    m.disk('blood',(-.19,.04,.868),.276,.259,Y,12)
    m.disk('poppy',(-.19,-.11,.868),.286,.083,Y,12)
    m.disk('pitch',(-.19,-.167,.868),.222,.065,Y,12)
    m.oval('pink',(-.188,-.192,.873),(.152,.087,.154))
    m.oval('grape',(-.165,-.249,.862),(.077,.052,.103))
    m.oval('spark',(-.232,-.286,.936),(.035,.024,.04))
    m.brush('brick',[(-.194,.05,.71),(-.332,.04,.525),(-.312,0,.365),
                     (-.162,0,.251),(-.049,0,.261)],.094)
    # The tight turns are visible against the empty centre at stash scale.
    coil=[]
    for i in range(67):
        t=i/66
        a=t*5.5*tau
        coil.append((-.06+.61*t,.112*sin(a),.138+.116*cos(a)+.135*t*t))
    m.brush('salmon',coil,.041)
    m.brush('blood',[coil[-1],(.62,-.03,.237),(.61,-.032,.485),(.42,-.04,.633)],.062)
    m.tilted('rubber',(.396,-.043,.667),(.202,.187,.224),-.66,.02)
    for j in range(3):
        x=.237+.054*j
        m.brush('gold' if j==1 else 'ruby',[(x+.093,-.05,.674+.043*j),
            (x,-.068,.782+.047*j),(x-.009*j,-.071,.906+.028*j)],.022)
    for i in (0,1):
        m.tilted('copper',(-.26+.057*i,-.011,.345-.04*i),(.04,.231,.215),.63,.009)
    return m.done((.09,-1,.18),.19)


def horn(m):
    m.brush('mud',[(-.29,0,.716),(-.446,.013,.491),(-.374,.03,.23),
                 (-.07,.041,.053),(.227,-.021,.164),(.232,-.016,.281)],.097)
    m.brush('brass',[(-.414,-.07,.476),(-.314,-.071,.248),(-.033,-.047,.12),
                 (.119,-.063,.176)],.039)
    m.lathe([(0,.085,'tan'),(.154,.135,'brass'),(.197,.131,'jade'),
             (.413,.352,'sand'),(.472,.416,'pewter'),(.525,.416,'bone'),
             (.521,.349,'gold'),(.428,.298,'copper'),(.262,.125,'blood'),
             (.26,.088,'pitch')],(-.381,.164,.513),(.573,-.684,.468),15)
    m.oval('ruby',(-.16,-.057,.668),(.081,.083,.079))
    m.oval('glass',(.246,-.031,.226),(.109,.093,.158))
    m.brush('turquoise',[(.245,-.005,.242),(.382,.025,.301),(.432,-.014,.452)],.039)
    return m.done((.39,-1,.254),-.13)


def antler(m):
    # Copper runs up the brow beam and breaks through the tips.
    beam=[(-.37,.02,.03),(-.27,0,.322),(.063,.025,.508),(.25,.085,.692),(.42,.043,1.09)]
    m.brush('tan',beam,.074)
    m.brush('copper',[(x-.008,y-.061,z+.012) for x,y,z in beam],.033)
    for i,(x,y,z,dx,dz) in enumerate([(-.29,.03,.213,-.216,.437),(-.184,0,.394,-.083,.671),
                 (.053,0,.53,.004,.692),(.227,.06,.683,.435,.273),(.359,.04,.95,.215,.316)]):
        p1=(x+.54*dx-.084,y-.009,z+.448*dz)
        p2=(x+dx-.047,y-.025,z+dz-.074)
        m.brush('bone',[(x,y,z),p1,p2],.046)
        m.lathe([(0,.052,'copper'),(.07,.044,'gold'),(.102,.025,'chalk'),(.197,.004,'honey')],
                p2,(dx+.08,0,dz),6)
        if i%2==0:
            m.ring('turquoise',*p1,.061,.018,axis='Z',n=9)
    m.lathe([(-.023,.132,'blood'),(.074,.144,'brick'),(.111,.14,'sand'),
            (.19,.114,'brass'),(.215,.089,'bone')],beam[0],(.281,0,.96),9)
    return m.done((-.17,-1,.219),-.08)


def tendon(m):
    # Three ropes of sinew part at the torn end of a load-bearing buckle.
    m.box('mud',(0,.077,.67),(.386,.192,.745),.068)
    for i in range(3):
        path=[]
        for j in range(23):
            t=j/22
            a=t*1.53*tau+i*tau/3
            path.append((.16*cos(a)+.077*sin(t*pi),.129*sin(a)-.112,.12+t*.958))
        m.brush(('salmon','gold','sand')[i],path,.074)
        x,y,z=path[0]
        m.brush('blood',[(x,y,z),(x*1.64,y+.03,.013),(x*1.86+.06,y-.038,-.112)],.046)
    for z in (.274,.846):
        m.box('charcoal',(.042,-.075,z),(.555,.535,.127),.025)
        m.box('honey',(.042,-.351,z),(.503,.036,.075),.006)
        m.hazard(.042,-.375,z,.42,.074,3)
    m.brush('brass',[(-.179,-.025,.863),(-.282,0,1.195),(-.213,0,1.312),(.204,0,1.312),
                     (.282,0,1.197),(.182,0,.86)],.063)
    m.box('steel',(.001,-.014,1.307),(.247,.142,.151),.021)
    return m.done((.358,-1,.155),-.4)


def clapper(m):
    m.lathe([(.04,.122,'patina'),(.092,.229,'brass'),(.292,.32,'copper'),
             (.367,.314,'gold'),(.503,.21,'brass'),(.555,.086,'copper'),
             (.846,.076,'mud'),(.904,.125,'brass'),(.958,.126,'honey')],n=10)
    m.ring('patina',0,0,1.065,.171,.057)
    for side in (-1,1):
        s=side
        m.brush('indigo',[(0,-.092,.893),(s*.202,-.079,.695),(s*.318,-.118,.593),
            (s*.373,-.107,.31),(s*.284,-.043,.135)],.068)
        m.brush('iceblue',[(s*.082,-.122,.799),(s*.242,-.162,.629),
            (s*.302,-.176,.476)],.022)
        m.oval('orchid',(s*.311,-.131,.189),(.092,.091,.14))
    m.brush('patina',[(0,-.241,.44),(-.073,-.329,.336),(.014,-.332,.272),(-.038,-.252,.129)],.028)
    return m.done((-.135,-1,.263),.224)


def wing(m):
    outline=[(-.423,-.09),(-.506,.467),(-.281,1.112),(.232,1.385),(.673,1.254),
             (.533,.842),(.335,.631),(.316,.513),(.131,.463),(.171,.281),(-.114,.273),(-.201,.014)]
    m.poly('navy',outline,0,.097)
    m.poly('teal',[(-.389,.337),(-.206,1.04),(.249,1.278),(.576,1.203),(.429,.874),
                  (.055,.56),(-.331,.203)],-.069,.043)
    root=(-.384,-.121,.071)
    for x,z,mid in ((-.277,1.101,-.37),(.236,1.35,-.174),(.668,1.254,.156),(.317,.565,-.114),(.114,.321,-.154)):
        m.brush('turquoise',[root,(mid,-.117,z*.492),(x,-.077,z)],.028)
    for x,z,r in ((.012,1.002,.146),(.308,1.142,.078),(-.195,.732,.051),(.117,.654,.071)):
        m.disk('pitch',(x,-.123,z),r*1.22,.065,Y,10)
        m.disk('ruby',(x,-.162,z),r,.041,Y,10)
        m.oval('pink',(x-.021,-.187,z+.012),(.67*r,.17*r,.59*r))
        m.oval('spark',(x-.029,-.201,z+.023),(.29*r,.106*r,.25*r))
    m.brush('patina',[(-.442,-.138,-.129),root,(-.428,-.11,.412),(-.36,-.113,.692)],.059)
    return m.done((.243,-1,.056),-.141)


def thumb(m):
    # A serrated green punch with a bore all the way through the nail.
    m.oval('brick',(-.17,.017,.21),(.258,.23,.225))
    m.oval('pine',(-.224,0,.41),(.263,.227,.237))
    m.poly('jade',[(-.453,.298),(-.456,.642),(-.242,.89),(-.066,.719),
                  (.092,.392),(-.103,.213)],-.015,.294)
    m.ring('pine',.069,.014,.832,.289,.127,n=13)
    m.ring('linen',.069,-.109,.832,.263,.077,n=13)
    m.ring('lime',.069,-.169,.832,.204,.033,n=13)
    for j in range(5):
        a=.656*j-.833
        m.lathe([(0,.058,'brass'),(.127,.007,'bone')],
               (.068+.333*cos(a),.01,.831+.333*sin(a)),(cos(a-.2),0,sin(a-.2)),6)
    for i in range(3):
        m.tilted('glass',(-.24,-.194,.317+.1*i),(.386,.06,.052),.253,.012)
    m.brush('ruby',[(-.188,-.05,.189),(-.097,-.096,-.005),(-.203,-.136,-.127)],.055)
    return m.done((.23,-1,.22),-.14)


def lens(m):
    # Each aperture blade carries a thin, reflected edge.
    m.disk('rubber',(0,.052,.52),.455,.204,Y,16)
    for i in range(7):
        a=tau*i/7
        def fan(r,da):
            return (r*cos(a+da),.52+r*sin(a+da))
        m.poly('denim' if i%2 else 'indigo',[fan(.237,-.09),fan(.518,.041),fan(.601,.477),
            fan(.377,.962),fan(.244,.87)],-.103,.136)
        m.poly('steel',[fan(.32,.006),fan(.519,.047),fan(.591,.46),fan(.472,.218)],-.179,.024)
        x,z=fan(.448,.42)
        m.disk('ruby',(x,-.19,z),.032,.028,Y,6)
    m.ring('pitch',0,-.157,.52,.277,.101)
    m.ring('brick',0,-.226,.52,.246,.051)
    m.oval('blood',(0,-.216,.52),(.217,.119,.217),3)
    m.disk('poppy',(0,-.324,.52),.147,.035,Y,13)
    m.oval('pitch',(0,-.34,.52),(.084,.031,.087))
    m.oval('foam',(-.083,-.346,.619),(.041,.021,.044))
    m.arc('pink',(.012,-.352,.522),.163,.128,.016,-1.48,-.286,n=7)
    return m.done((.282,-1,.217),-.09)


def rib(m):
    # The orange marrow shows through gaps in overlapping ceramic plates.
    path=[(-.372,0,.032),(-.497,.007,.377),(-.411,0,.729),(-.111,.017,.953),(.325,0,.884),(.509,0,.675)]
    m.brush('orange',path,.118)
    for i,((x,_,z),(u,_,v)) in enumerate(zip(path,path[1:])):
        dx,dz=u-x,v-z
        length=(dx*dx+dz*dz)**.5
        m.lathe([(.013,.149,'fire'),(length*.206,.213,'ink'),(length*.623,.21,'charcoal'),
                 (length*.93,.173,'rubber'),(length,.159,'salmon')],(x,0,z),(dx,0,dz),7)
        m.brush('fire',[(x+.039,-.154,z),(x+dx*.433,-.216,z+dz*.27),
                        (x+dx*.353-.031,-.219,z+dz*.642),(u-.012,-.172,v)],.029)
    m.lathe([(0,.145,'brick'),(.166,.131,'copper'),(.417,.008,'gold')],path[-1],(-.152,0,-1),8)
    m.oval('salmon',(-.377,0,.023),(.135,.139,.137))
    return m.done((.204,-1,.397),.2)


def hock(m):
    # The spring is trapped between a bony pivot and a broken claw.
    m.brush('brick',[(-.265,.011,1.14),(-.013,0,.981),(.189,.013,.838),
                     (-.142,.02,.291),(-.198,0,.106)],.123)
    m.brush('sand',[(-.322,-.094,1.164),(-.051,-.087,.939),(.167,-.108,.824)],.059)
    for i in range(5):
        m.tilted('salmon' if i%2 else 'copper',(.158-.079*i,-.081,.711-.111*i),
                 (.421,.189,.077),.509,.026)
    for x,z,r in ((.202,.862,.208),(-.186,.213,.162)):
        m.disk('brick',(x,-.123,z),r,.226,Y,10)
        m.disk('bone',(x,-.225,z),r*.82,.092,Y,10)
        m.oval('blood',(x,-.261,z),(r*.51,.072,r*.48))
        m.pin(x,-.337,z,.039,'honey')
    m.lathe([(0,.093,'brick'),(.155,.083,'pewter'),(.392,.008,'chalk')],
             (-.191,.002,.158),(.82,-.18,-.42),7)
    return m.done((.318,-1,.117),.156)


def fang(m):
    m.oval('pine',(-.095,.047,.936),(.266,.236,.192))
    m.oval('jade',(-.251,-.058,.952),(.197,.187,.165))
    for i in range(3):
        x=-.282+i*.164
        m.brush('glass',[(x,.033,.858),(x-.023,.008,1.073),
                  (x+.071,-.061,1.182+.062*(i%2))],.047)
    m.poly('bone',[(-.337,.873),(-.342,.587),(-.143,.244),(.132,.069),
                    (.396,.023),(.178,.237),(.064,.476),(.074,.854)],0,.261)
    m.poly('sand',[(-.337,.817),(-.221,.55),(-.079,.288),(.257,.07),
                   (.132,.069),(-.143,.244),(-.342,.587)],-.14,.019)
    m.brush('teal',[(-.157,-.144,.889),(-.156,-.145,.604),(-.047,-.137,.378),
                    (.096,-.14,.215),(.277,-.143,.095)],.04)
    m.brush('lime',[(-.172,-.184,.859),(-.17,-.181,.596),(-.059,-.178,.371)],.022)
    m.oval('glass',(.389,-.01,-.058),(.068,.071,.128))
    return m.done((.301,-1,.073),-.244)


def filament(m):
    # A live pair of arcs trapped inside a torn ocular root.
    m.lathe([(.022,.13,'brick'),(.161,.216,'blood'),(.258,.265,'plum'),
             (.332,.255,'pewter'),(.381,.178,'grape')],n=11)
    for j in range(3):
        m.arc(('grape','orchid','iceblue')[j],(.038*j,-.043*j,.748),
               .452-.129*j,.46-.047*j,.041,-.341*pi,1.354*pi,22)
    m.tilted('ruby',(-.022,-.171,.875),(.129,.173,.241),-.59,.024)
    m.brush('foam',[(-.04,-.237,.959),(-.152,-.227,.731),(.063,-.212,.74),
                   (-.057,-.216,.514)],.025)
    for j in range(3):
        x=(j-1)*.132
        m.brush('salmon',[(x,-.104,.252),(x*.64,-.126,.064),(x*1.71,-.123,-.084-j*.023)],.039)
    return m.done((-.117,-1,.169),-.229)


def bladders(m):
    m.brush('mud',[(-.412,0,.765),(-.269,0,.523),(.014,.028,.356),(.36,0,.471),
                    (.537,0,.768),(.445,.015,.899)],.065)
    for j,(x,z,r) in enumerate([(-.41,.788,.16),(-.32,.428,.2),(-.058,.207,.221),
                                (.248,.292,.176),(.448,.533,.145),(.542,.778,.103)]):
        m.oval('sand',(x,-.023,z),(r,.87*r,1.21*r))
        m.oval('linen',(x-.022,-.052,z+.039),(.937*r,.875*r,1.106*r))
        m.oval('khaki',(x,-.91*r,z-.01),(.429*r,.33*r,.72*r))
        m.oval('lime',(x+.01,-1.09*r,z),(.247*r,.29*r,.501*r))
        if j%2:
            m.brush('jade',[(x+.01,-.096,z-.116),(x-.059,-.086,z-.244),(x+.025,-.102,z-.266)],.024)
    m.brush('pine',[(-.43,0,.86),(-.388,.01,1.092),(-.093,-.018,1.013),(.133,.028,.748)],.059)
    m.oval('glass',(.142,.015,.668),(.101,.099,.155))
    return m.done((.178,-1,.29),-.108)


def reed(m):
    m.oval('blood',(0,0,.273),(.259,.216,.242))
    for side in (-1,1):
        x=.17*side
        m.poly('orchid',[(x*.16,.197),(x*1.28,.583),(x*1.938,1.187),(x,1.133),
                         (x*.347,.765)],-.058,.116)
        m.brush('pink',[(x*.666,-.04,.26),(x*1.14,-.128,.594),(x*1.86,-.093,1.166)],.043)
        m.brush('bone',[(x*.23,-.104,.227),(x*.54,-.131,.827),(x*1.18,-.124,1.153)],.029)
        m.oval('grape',(x*1.71,-.037,1.136),(.093,.084,.128))
    m.brush('ruby',[(0,0,.006),(-.132,-.081,.19),(0,-.236,.236),(.135,-.097,.177)],.068)
    m.ring('brass',0,-.068,.366,.212,.038,axis='Z',n=9)
    m.oval('spark',(0,-.205,.419),(.062,.079,.104))
    return m.done((-.266,-1,.255),-.329)


def node(m):
    m.oval('brick',(0,0,.579),(.457,.317,.36))
    for i in (-1,1):
        x=.201*i
        m.box('rubber',(x,0,.835),(.232,.231,.393),.053)
        m.box('gold',(x,-.015,1.087),(.162,.085,.227),.022)
        m.oval('salmon',(x,-.149,.593),(.259,.214,.272))
        m.disk('ink',(x,-.343,.59),.15,.082,Y,8)
        m.arc('ruby',(x,-.39,.593),.094,.097,.029,n=11)
        m.disk('ice',(x,-.396,.593),.049,.041,Y,8)
        m.brush('blood',[(x,.013,.449),(x*1.22,-.02,.236),(-x*.21,-.105,.189),
            (-x*.82,-.104,-.051),(-x*.53,-.061,-.168)],.064)
    m.tilted('pewter',(-.093,-.124,.166),(.1,.184,.152),.722,.015)
    return m.done((-.173,-1,.295),.184)


def drum(m):
    m.disk('patina',(0,.013,.617),.471,.187,Y,13)
    m.ring('gold',0,-.068,.617,.447,.049,n=13)
    m.disk('sand',(0,-.081,.617),.401,.08,Y,13)
    for i in range(9):
        a=.321+tau*i/9
        m.brush('brick' if i%2 else 'copper',[(0,-.162,.617),(.202*cos(a-.336),-.156,.617+.22*sin(a-.336)),
            (.401*cos(a),-.11,.617+.401*sin(a))],.025)
    m.ring('blood',0,-.157,.617,.2,.026,n=11)
    m.oval('teal',(0,-.147,.617),(.166,.097,.161))
    m.oval('mint',(-.016,-.196,.632),(.089,.073,.09))
    m.brush('copper',[(-.102,.021,.217),(-.148,-.005,-.022),(.118,-.022,-.118),(.231,-.084,.066)],.079)
    m.oval('ruby',(.263,-.118,.072),(.11,.083,.105))
    return m.done((.417,-1,.181),-.179)


def heart(m):
    m.oval('blood',(.035,0,.476),(.364,.324,.434),3)
    m.oval('brick',(-.204,.012,.606),(.223,.26,.316))
    m.oval('ruby',(.147,-.128,.61),(.239,.172,.246))
    m.oval('salmon',(-.114,-.184,.388),(.192,.147,.312))
    m.arc('copper',(.042,-.05,.793),.183,.298,.099,-.184*pi,1.041*pi)
    m.brush('brass',[(-.104,-.181,1.029),(-.258,-.268,.842),(-.346,-.257,.579),
                    (-.15,-.354,.427),(.084,-.362,.485),(.237,-.258,.679),(.332,-.087,.603)],.041)
    m.brush('brick',[(-.148,-.335,.673),(-.074,-.354,.455),(-.121,-.338,.316),(-.036,-.216,.144)],.034)
    for i in range(2):
        x=-.329+.153*i
        m.lathe([(0,.082,'mud'),(.214,.083,'patina'),(.242,.087,'bone'),(.238,.051,'teal'),
                 (.156,.044,'ink')],(x,0,.763),(-.351,-.208,.817),9)
    m.oval('honey',(.06,-.336,.477),(.084,.067,.092))
    return m.done((.358,-1,.291),.26)


def disc(m):
    # A worn vertebral spacer with two offset, split bearing surfaces.
    for s in (-1,1):
        m.brush('sand',[(s*.342,.023,.76),(s*.549,-.022,.827),(s*.669,.007,.686)],.109)
        m.brush('bone',[(s*.299,.043,.352),(s*.567,0,.292),(s*.536,.012,.142)],.101)
        m.oval('brick',(s*.551,-.005,.243),(.142,.121,.12))
    m.lathe([(.102,.297,'bone'),(.203,.411,'tan'),(.289,.408,'linen'),
             (.333,.297,'rubber'),(.487,.345,'blood'),(.571,.301,'salmon'),
             (.647,.299,'rubber'),(.701,.441,'sand'),(.839,.438,'bone'),
             (.902,.329,'pewter'),(.922,.256,'brick'),(.87,.163,'ink')],n=11)
    m.ring('gold',0,0,.43,.33,.036,axis='Z',n=12)
    m.disk('blood',(0,0,.931),.148,.065,n=10)
    m.disk('ink',(0,0,.974),.082,.029,n=8)
    return m.done((.181,-1,.531),-.197)


def yoke(m):
    for s in (1,-1):
        x=s*.436
        m.brush('copper',[(x,0,.075),(x,.018,.416),(s*.272,.026,.721),(s*.075,0,.956)],.112)
        m.brush('bone',[(x,-.092,.12),(x,-.081,.397),(s*.248,-.124,.707),(s*.067,-.097,.908)],.054)
        m.disk('brass',(x,-.063,.138),.153,.238,Y,10)
        m.ring('gold',x,-.194,.142,.091,.031,n=10)
        m.disk('pitch',(x,-.201,.137),.064,.055,Y,9)
    m.box('patina',(0,0,.982),(.355,.222,.268),.058)
    m.box('brass',(0,0,1.148),(.456,.237,.105),.019)
    m.pin(0,-.136,.953,.087,'honey')
    m.arc('plum',(0,-.15,.562),.336,.292,.051,pi,tau,12)
    m.oval('orchid',(0,-.138,.225),(.11,.113,.15))
    return m.done((-.398,-1,.23),-.181)


def antenna(m):
    def curve(t):
        return (-.395+.386*t+.487*t*t,.039*sin(pi*t),-.092+1.612*t-.383*t*t)
    for j in range(8):
        t=j/10+.234
        x,y,z=curve(t)
        w=.106+.263*sin(t*pi)
        for s in (1,-1):
            dx=w*s
            m.brush('turquoise' if s<0 else 'orchid',[(x,y,z),(x+dx*.371,y-.028,z-dx*.232+.042),
                    (x+dx*.759+.044,y-.012,z-dx*.482+.132)],.027)
    m.brush('navy',[curve(i/12) for i in range(13)],.058)
    m.brush('mint',[(x,y-.052,z) for x,y,z in (curve(i/12) for i in range(13))],.017)
    m.oval('ruby',curve(1),(.087,.091,.094))
    m.oval('pink',curve(.05),(.148,.141,.16))
    m.ring('patina',-.363,0,.118,.109,.044,axis='Z',n=8)
    return m.done((.216,-1,.168),.079)


def gland(m):
    m.oval('jade',(0,0,.5),(.353,.321,.47),3)
    m.oval('glass',(-.072,-.111,.544),(.288,.248,.302))
    m.oval('lime',(-.067,-.205,.54),(.209,.192,.265))
    m.oval('spark',(-.115,-.289,.591),(.123,.14,.159))
    for s in (1,-1):
        m.brush('pine',[(0,-.029,.095),(s*.243,-.209,.24),(s*.339,-.168,.496),
                         (s*.23,-.184,.767),(s*.083,-.064,.947)],.051)
        m.brush('teal',[(s*.264,-.197,.421),(s*.224,-.328,.656),(s*.263,-.138,.858)],.029)
    for j in range(3):
        x=.119*(j-1)
        m.brush('blood' if j!=2 else 'salmon',[(x,0,.815),(x*1.11,-.014,1.016),
                (x+.161,-.04,1.11+.021*j),(x+.197,-.051,1.229-.046*j)],.038)
    m.ring('brass',0,0,.929,.169,.037,axis='Z',n=10)
    return m.done((-.22,-1,.218),.163)


def petal(m):
    outer=[(-.305,-.071),(-.536,.424),(-.436,.796),(-.106,1.206),(.338,1.346),
           (.503,1.047),(.329,.631),(.209,.284),(-.138,.115)]
    m.poly('grape',outer,0,.087)
    m.poly('indigo',[(-.284,.053),(-.46,.443),(-.359,.834),(-.081,1.16),
            (.316,1.28),(.447,1.032),(.274,.724),(-.12,.257)],-.061,.04)
    m.poly('pink',[(-.266,.121),(-.181,.562),(.297,1.277),(.099,.781)],-.097,.03)
    m.brush('ruby',[(x,-.056,z) for x,z in outer[:5]],.046)
    for x,z,r in [(-.238,.821,.103),(-.087,1.044,.061),(-.344,.519,.05),
                  (.19,.665,.07),(.292,.982,.089),(-.074,.364,.053),(.154,.867,.037)]:
        m.disk('orchid',(x,-.109,z),r,.055,Y,8)
        m.disk('ink',(x,-.149,z),.621*r,.046,Y,7)
    m.oval('salmon',(-.273,-.042,.102),(.134,.109,.128))
    return m.done((-.173,-1,.148),-.132)


def lung(m):
    m.lathe([(.489,.151,'blood'),(.967,.132,'brick'),(1.06,.169,'rubber'),
             (1.25,.148,'steel'),(1.261,.089,'orange'),(1.096,.066,'ink')],n=9)
    for j in range(3):
        m.ring('copper',0,0,.972+j*.094,.147,.026,axis='Z',n=9)
    for s in (-1,1):
        x=.27*s
        m.oval('brick',(x,.015,.431),(.285,.251,.447))
        for j in range(4):
            z=j*.164+.104
            w=.499-.023*j
            m.tilted('charcoal',(x,-.078,z),(w,.371,.169),s*.208,.047)
            m.tilted('orange',(x,-.238,z+.046),(.69*w,.098,.068),s*.208,.015)
        m.brush('blood',[(s*.327,.008,.608),(s*.255,.091,.772),(s*.177,.044,.841),
                         (s*.028,-.05,.74)],.117)
        m.oval('gold',(s*.257,-.189,.736),(.098,.098,.113))
        m.brush('salmon',[(0,-.098,.736),(s*.119,-.253,.512),(s*.083,-.248,.227)],.046)
    return m.done((.301,-1,.225),-.165)


def build(key):
    if key.endswith('Slip'):return slip(key)
    return {'LumenCinder':cinder,'VesperLace':lace,'KiteWisp':wisp,'SplitJaw':jaw,
            'GallBladder':gall,'HaloEye':iris,'SumpMucus':mucus,'NerveWhorl':whorl,'RedReel':red_reel,'DiverBell':diver_bell,
            'ChoirLarynx':larynx,'OperatorCord':cord,'ListenerHorn':horn,'HartAntler':antler,
            'PorterTendon':tendon,'BellClapper':clapper,'MothWing':wing,'TollThumb':thumb,
            'NegativeLens':lens,'KilnRib':rib,
            'RaspHock':hock,'VeninFang':fang,'HaloFilament':filament,'CankerBladder':bladders,
            'ChoirReed':reed,'OperatorNode':node,'ListenerDrum':drum,'HartHeart':heart,
            'PorterDisc':disc,'BellYoke':yoke,'MothAntenna':antenna,'TollGland':gland,
            'NegativePetal':petal,'KilnLung':lung}[key](Ink(key))
