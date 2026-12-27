"""Blender miniatures for salvage, rations, first aid and recovered evidence."""
import math
from math import pi,tau,cos,sin
from primitives import Ink,X,Y,Z,slots

def bottle(m):
    m.lathe([(0,.19,'navy'),(.036,.24,'steel'),(.096,.232,'iceblue'),(.13,.234,'ice'),
             (.17,.231,'blue'),(.64,.231,'iceblue'),(.68,.237,'chrome'),(.76,.219,'ice'),
             (.835,.142,'ice'),(.87,.137,'steel'),(.894,.16,'brass'),(.93,.174,'navy'),
             (1.025,.171,'denim'),(1.05,.148,'blue')],n=14)
    for i in range(14):
        a=i*tau/14
        m.box('steel',(.167*cos(a),.167*sin(a),.978),(.022,.043,.075),.005,a)
    m.disk('steel',(0,0,1.049),.109,.013,n=12)
    m.disk('sand',(0,0,1.063),.067,.013,n=12)
    for j in range(5):
        m.box('navy',(-.034,-.23,.244+j*.08),(.09 if j%2==0 else .05,.018,.012))
    m.box('foam',(.083,-.212,.47),(.027,.02,.32),.009,.39)
    m.oval('foam',(.095,-.207,.72),(.029,.026,.044),1)
    m.brush('rubber',[(.09,0,.889),(.255,.021,.858),(.363,-.015,.641),(.386,-.028,.305),
        (.34,-.032,.24),(.285,-.018,.315),(.297,-.013,.586),(.208,-.021,.844)],.039)
    m.box('iron',(.252,-.012,.782),(.124,.09,.095),.021)
    return m.done((.26,-1,.22),.055)

def pouch(m,k):
    cloth={'Ration':'khaki','Patch':'teal','Salts':'linen'}[k]
    w,h={'Ration':(.74,.875),'Patch':(.91,.88),'Salts':(.72,.93)}[k]
    a=w*.5
    m.poly(cloth,[(-a,0),(-a+.038,.15),(-a-.016,.41),(-a+.026,h*.71),(-a,h),(a,h),
                  (a-.014,h*.64),(a+.014,h*.53),(a-.028,.19),(a,0)],0,.11)
    m.box(cloth,(0,-.009,h*.5),(w-.064,.235,h-.11),.076)
    for z in (.041,h-.041):
        m.box(cloth,(0,-.004,z),(w+.016,.111,.086),.014)
        m.stitch(-a+.032,a-.032,-.062,z,12)
    fold='mud' if k=='Ration' else 'denim' if k=='Patch' else 'pewter'
    for d in (-1,1):
        for i in range(4):
            z=.134+(h-.25)*i/4
            m.poly(fold,[(d*(a-.049),z),(d*(a-.1),z+.087),(d*(a-.186),z+.112)],-.13)
            m.poly('chalk',[(d*(a-.058),z+.04),(d*(a-.174),z+.127),(d*(a-.088),z+.096)],-.146)
    if k=='Patch':
        m.box('turquoise',(0,-.117,h*.5),(w-.22,.046,h-.23),.014)
        m.cross(0,-.151,h*.5,.433)
    elif k=='Salts':
        m.poly('honey',[(-.296,.107),(.302,.102),(.297,.427),(-.298,.216)],-.148)
        m.tilted('clay',(0,-.16,.273),(.64,.023,.029),-.34)
        m.oval('iceblue',(0,-.155,.551),(.116,.027,.113))
        m.poly('iceblue',[(-.104,.57),(.104,.57),(.011,.783)],-.172)
        m.disk('foam',(-.04,-.194,.55),.03,.01,Y)
    else:
        for side in (-1,1):
            m.poly('olive',[(side*.30,.07),(side*.03,.22),(side*.26,.37),(side*.147,.13)],-.14)
        m.tilted('canvas',(.0,-.14,.48),(.62,.033,.17),-.29,.014)
        m.tilted('linen',(-.03,-.165,.5),(.53,.014,.025),-.29)
        m.tilted('orange',(.274,-.111,.809),(.12,.113,.288),.32,.019)
        m.tilted('paper',(.28,-.18,.826),(.097,.02,.043),.32)
    return m.done((-.22,-1,.16),-.08 if k=='Patch' else -.157)

def cell(m):
    m.lathe([(0,.25,'iron'),(.065,.29,'pewter'),(.14,.286,'denim'),(.19,.259,'rubber'),
             (.226,.221,'brass'),(.745,.217,'honey'),(.80,.246,'copper'),(.84,.285,'ink'),
             (.93,.285,'steel'),(1,.241,'chrome'),(1,.164,'rubber'),(1.04,.139,'copper')],n=10)
    for j in range(6):
        a=j*tau/6
        m.box('iron',(.248*cos(a),.248*sin(a),.484),(.055,.061,.584),.012,a)
        m.box('spark',(.217*cos(a+.52),.217*sin(a+.52),.48),(.024,.057,.381),.009,a+.52)
        m.box('ink',(.279*cos(a),.279*sin(a),.895),(.028,.082,.075),.008,a)
    m.hazard(0,-.291,.112,.282,.106)
    return m.done((-.39,-1,.34),-.064)

def cable(m):
    for z in (.057,.153,.248):
        m.ring('poppy',0,0,z,.398,.064,'Z',32)
    m.ring('blood',0,0,.23,.283,.052,'Z',28)
    for j in range(3):
        a=j*tau/3
        m.box('rubber',(.357*cos(a),.357*sin(a),.156),(.275,.097,.367),.039,a)
        m.box('tan',(.357*cos(a),.357*sin(a),.337),(.247,.064,.026),.012,a)
    m.brush('poppy',[(-.32,-.22,.216),(-.21,-.337,.19),(-.069,-.42,.126),(.056,-.508,.079),(.079,-.595,.053)],.062,Z)
    m.disk('rubber',(.08,-.587,.053),.071,.056,Y)
    for i in range(5):
        x=.03+i*.023
        m.brush('copper',[(x,-.62,.05),(x,-.688,.05),(x+i*.01,-.75,.025+.02*(i%3))],.012,X)
    return m.done((-.35,-1,.99),-.29)

def motor(m):
    m.lathe([(-.584,.113,'iron'),(-.53,.121,'chrome'),(-.512,.188,'clay'),(-.448,.211,'clay'),
             (-.389,.235,'steel'),(-.34,.325,'iron'),(-.298,.343,'copper'),
             (.277,.327,'denim'),(.326,.366,'steel'),(.414,.318,'indigo'),(.5,.227,'chrome')],axis=X,n=16)
    for i in range(14):
        a=tau*i/14
        m.tilted('steel' if i%3 else 'copper',(-.014,.329*cos(a),.329*sin(a)),(.564,.076,.041),a,.013,'X')
    for x in (-.256,.247):
        m.box('denim',(x,0,-.292),(.145,.592,.16),.031)
        m.box('iron',(x,0,-.39),(.191,.776,.085),.023)
        m.disk('brass',(x,-.335,-.338),.048,.045,Z,6)
    m.box('steel',(-.016,0,.372),(.327,.345,.149),.028)
    m.box('iron',(-.016,0,.462),(.356,.375,.057),.013)
    m.hazard(-.026,-.187,.384,.241,.081)
    m.disk('pitch',(-.594,0,0),.085,.015,X)
    return m.done((-.86,-1,.454),-.035)

def tape(m):
    for r,col,t in ((.39,'steel',.093),(.299,'rubber',.06),(.256,'cherry',.047)):
        for i in range(5):
            m.ring(col,0,0,.049+i*.077,r,t,'Z',32)
    m.brush('chrome',[(.122,-.477,.368),(.324,-.445,.366),(.469,-.461,.316),(.544,-.55,.266)],.023,Z)
    m.poly('pewter',[(.104,.359),(.389,.363),(.568,.254),(.468,.073),(.387,.142),(.341,.119),(.13,.107)],-.478,.033)
    m.tilted('chalk',(.398,-.504,.248),(.046,.018,.221),.34)
    return m.done((.358,-1,1.04),.06)

def circuit(m):
    m.box('pine',(0,0,.04),(1.02,.702,.081),.029)
    m.box('jade',(0,0,.084),(.982,.662,.023))
    for j in range(8):
        x=-.35+.094*j
        m.box('brass',(x,-.308,.115),(.064,.131,.024))
        m.box('tan',(x,-.164,.105),(.012,.258,.012))
    for x,y,w,h in ((-.168,-.04,.375,.338),(.252,.194,.339,.116),(.231,-.096,.194,.166)):
        m.box('pitch',(x,y,.16),(w,h,.111),.016)
        m.box('charcoal',(x,y,.223),(w*.72,h*.67,.029),.009)
        for d in (-1,1):
            for i in range(4):
                m.box('chrome',(x+w*(i/4-.37),y+d*h*.51,.158),(.025,.061,.046))
    for x in (-.431,.406):
        for y in (-.231,.247):
            m.disk('brass',(x,y,.122),.04,.042)
            m.disk('pitch',(x,y,.148),.019,.026)
    for j in range(3):
        m.disk('poppy' if j<2 else 'glass',(-.253+.096*j,.218,.185),.038,.175)
    m.brush('poppy',[(-.407,.07,.08),(-.341,.103,.286),(-.168,.178,.321),(.046,.186,.149)],.018,Y)
    return m.done((-.51,-1,1.34),.088)

def mineral(m,k):
    if k=='Pearl':
        m.oval('plum',(0,0,.472),(.48,.48,.48),4)
        for face in m.bm.faces:
            x,y,z=face.calc_center_median()
            wave=(z-.47)*1.12+.152*sin(x*6+z*3)+.116*sin(x*3-y*7+z*4)
            colours=('plum','orchid','cobalt','blue','iceblue','aqua','mint','orchid','grape','pink','linen')
            face.material_index=slots.index(colours[max(0,min(10,int(wave*8+5.1)))])
        for a,b,r in ((-.218,.727,.104),(-.116,.80,.044),(-.36,.60,.036),(.282,.266,.05)):
            m.oval('foam',(a,-math.sqrt(max(.01,.24-a*a-(b-.47)**2)),b),(r,r*.53,r),2)
        return m.done((-.242,-1,.415),.558)
    for x,y,h,r,a in ((-.245,.0,.74,.165,-.44),(.166,.133,1.09,.21,.24),(-.099,-.087,.78,.196,.078),
                       (.167,-.169,.58,.17,.765),(-.115,-.209,.384,.132,-.74),(.042,-.262,.314,.158,.116)):
        m.lathe([(0,r*.74,'brick'),(.073*h,r,'blood'),(.66*h,r*.95,'orange'),
                 (.81*h,r*.886,'fire'),(h,.008,'honey')],(x,y,0),(sin(a),0,cos(a)),n=6)
    m.oval('spark',(.126,-.316,.348),(.064,.038,.071),1)
    return m.done((.124,-1,.39),-.12)

def audio(m,k):
    walkman=k=='Recording'
    m.box('rubber',(0,.01,.352),(1.047,.48 if walkman else .17,.697),.053)
    m.box('canvas' if walkman else 'charcoal',(0,-.125 if walkman else -.043,.356),
          (1.051,.34 if walkman else .119,.659),.034)
    y=-.304 if walkman else -.11
    m.box('ink' if walkman else 'gold',(0,y,.41),(.915,.026,.439),.007)
    m.box('pewter' if walkman else 'aubergine',(0,y-.019,.416),(.848 if walkman else .591,.026,.368 if walkman else .219),.009)
    for x in (-.201,.201):
        m.disk('pitch',(x,y-.034,.418),.16 if walkman else .079,.04,Y,14)
        m.disk('iron',(x,y-.067,.418),.076 if walkman else .044,.044,Y,8)
        m.disk('sand',(x,y-.09,.418),.034 if walkman else .019,.01,Y,6)
        if walkman:
            for j in range(3):
                a=j*tau/3
                m.disk('steel',(x+.116*sin(a),y-.063,.418+.116*cos(a)),.034,.021,Y,8)
    for x in (-.451,.451):
        for z in (.067,.626):
            m.pin(x,y-.025,z)
    if walkman:
        m.box('ink',(0,y-.008,.109),(.742,.045,.131),.016)
        for i in range(5):
            m.box('salmon' if i==4 else 'linen',(-.27+i*.133,y-.057,.109),(.103,.099,.098),.01)
        m.brush('mud',[(-.472,.031,.137),(-.616,.158,.27),(-.557,.181,.551),(-.492,.14,.602)],.055)
        m.hazard(.236,-.065,.699,.375,.079)
    else:
        m.box('linen',(0,y-.046,.421),(.152,.012,.143))
        m.box('ruby',(0,y-.062,.421),(.068,.016,.143))
        m.hazard(.222,y-.03,.575,.374,.078)
        m.box('steel',(0,y-.015,.094),(.638,.038,.116),.02)
        for x in (-.23,.23):
            m.disk('pitch',(x,y-.045,.092),.037,.019,Y)
    return m.done((-.46,-1,.62 if walkman else .35),.068)

def sample(m):
    m.lathe([(0,.19,'pitch'),(.05,.229,'steel'),(.124,.228,'iron'),(.16,.215,'brass'),
             (.19,.188,'rubber'),(.82,.19,'pine'),(.853,.223,'brass'),(.959,.234,'denim'),
             (.99,.225,'iron'),(1.016,.172,'chrome')],n=14)
    m.disk('rubber',(0,0,1.019),.13,.011)
    m.disk('lime',(0,0,1.032),.08,.02)
    points=[(.056*sin(i*.37),-.192,.217+i*.018) for i in range(32)]
    m.brush('lime',points,.027)
    m.oval('lime',(.006,-.193,.745),(.083,.033,.079))
    m.disk('ink',(.028,-.231,.759),.031,.02,Y)
    for j in range(3):
        m.oval('lime',(-.08+.126*(j%2),-.174,.3+.115*j),(.021,.045,.021),1)
    for d in (-1,1):
        m.box('iron',(d*.198,0,.513),(.037,.067,.69),.011)
    return m.done((-.218,-1,.222),.096)

def recorder(m):
    m.box('charcoal',(0,0,.357),(1.25,.51,.689),.071)
    m.box('orange',(0,-.042,.371),(1.185,.488,.54),.036)
    m.box('clay',(0,-.276,.353),(1.138,.047,.381),.023)
    m.box('orange',(0,-.306,.359),(1.072,.032,.332),.014)
    m.brush('pitch',[(-.307,0,.678),(-.309,0,.857),(-.241,0,.918),
        (.232,0,.918),(.309,0,.859),(.309,0,.679)],.052)
    m.disk('iron',(0,0,.918),.075,.456,X,12)
    for d in (-1,1):
        m.box('iron',(d*.489,.012,.362),(.107,.581,.731),.018)
        m.box('chrome',(d*.489,-.296,.57),(.144,.081,.148),.02)
        m.clasp(d*.486,-.293,.574,.89)
        m.pin(d*.49,-.313,.116,.028)
    m.hazard(.015,-.332,.338,.697,.142,5)
    m.box('ink',(-.21,-.336,.484),(.243,.016,.047))
    m.disk('mint',(.304,-.34,.475),.034,.02,Y)
    return m.done((-.58,-1,.45),.032)

def bandage(m):
    m.disk('tan',(-.104,0,.311),.337,.546,Z,28)
    m.disk('linen',(-.104,0,.342),.346,.502,Z,28)
    m.disk('blood',(-.104,0,.318),.354,.051,Z,32)
    for i in range(5):
        m.ring('mud',-.104,0,.604,.055+i*.065,.013,'Z',28)
    m.disk('ink',(-.104,0,.607),.046,.021)
    m.poly('linen',[(.08,.331),(.293,.274),(.427,.178),(.574,.184),(.622,.092),(.546,-.04),
                     (.236,-.11),(.119,.014),(.014,.164)],-.337,.05)
    m.tilted('cherry',(.361,-.373,.094),(.353,.012,.028),-.076)
    m.brush('tan',[(.191,-.372,.18),(.276,-.382,.096),(.288,-.386,.019),(.388,-.379,-.062)],.02)
    return m.done((-.35,-1,.729),-.136)

def trauma(m):
    m.box('blood',(0,0,.383),(.93,.359,.753),.073)
    m.box('pitch',(0,-.068,.383),(.956,.246,.766),.076)
    m.box('poppy',(0,-.143,.382),(.918,.223,.71),.075)
    m.box('cherry',(0,-.251,.428),(.816,.084,.507),.041)
    m.cross(0,-.301,.496,.284)
    m.stitch(-.343,.343,-.302,.645,12)
    m.box('rubber',(0,-.176,.207),(1,.313,.14),.031)
    m.clasp(.204,-.359,.201,1.13,'iron')
    m.tilted('chrome',(-.443,-.121,.384),(.066,.183,.193),.244,.018)
    m.brush('blood',[(-.181,0,.71),(-.15,0,.858),(.175,0,.858),(.2,0,.71)],.047)
    return m.done((-.51,-1,.36),.04)

def medical(m,k):
    if k=='Stim':
        m.lathe([(0,.078,'rubber'),(.055,.11,'chrome'),(.438,.099,'iceblue'),(.497,.117,'denim'),
                 (.541,.121,'chrome'),(.693,.11,'steel'),(.741,.064,'pewter'),(.822,.069,'rubber'),
                 (.857,.112,'orange'),(1.017,.092,'honey'),(1.05,.077,'spark')],n=12)
        m.box('foam',(-.052,-.091,.269),(.024,.03,.26),.006)
        m.box('orange',(.117,0,.731),(.056,.049,.356),.012)
        for j in range(4):
            m.box('navy',(.035,-.098,.141+.064*j),(.061,.017,.014))
        return m.done((-.185,-1,.264),-.22)
    if k=='Flare':
        m.lathe([(0,.106,'pitch'),(.058,.134,'iron'),(.15,.117,'cherry'),(.432,.108,'poppy'),
                 (.59,.113,'linen'),(.77,.111,'poppy'),(.816,.153,'blood'),(.932,.15,'iron'),
                 (1.011,.124,'rubber'),(1.042,.088,'chrome')],n=14)
        m.cross(0,-.115,.51,.092,'blood')
        m.ring('brass',0,0,.833,.151,.017,'Z',16)
        m.brush('rubber',[(.109,-.034,.891),(.211,-.059,.844),(.267,-.046,.604),
                 (.223,-.01,.52),(.189,-.027,.603),(.191,-.036,.75),(.129,-.034,.814)],.022)
        return m.done((.16,-1,.33),-.55)
    m.lathe([(0,.071,'teal'),(.056,.083,'glass'),(.101,.083,'paper'),(.822,.079,'lime'),
             (.86,.088,'glass'),(.936,.076,'jade'),(.963,.056,'mint')],n=10)
    m.box('spark',(-.036,-.071,.471),(.038,.024,.65),.011)
    m.arc('jade',(.024,0,1.001),.073,.086,.026,-pi*.4,pi*1.34,15)
    return m.done((-.132,-1,.153),-.399)

def coil(m):
    m.disk('mud',(0,0,.47),.272,.703)
    for i in range(12):
        m.ring('copper' if i%3 else 'brass',0,0,.146+.051*i,.316,.043,'Z',24)
    for z in (.081,.77):
        m.disk('charcoal',(0,0,z),.441,.094,Z,12)
        m.disk('pewter',(0,0,z+.056),.433,.04,Z,12)
        m.disk('pitch',(0,0,z+.083),.174,.03)
        m.ring('brass',0,0,z+.101,.185,.039,'Z')
    for x in (-.258,.258):
        m.disk('brass',(x,-.331,.17),.055,.166,Z,8)
        m.disk('chrome',(x,-.331,.27),.052,.035,Z,8)
    return m.done((-.202,-1,.43),.062)

def idol(m):
    m.disk('mud',(0,0,.059),.331,.119,Z,9)
    m.disk('sand',(0,0,.112),.356,.087,Z,9)
    m.oval('tan',(0,0,.474),(.239,.215,.395))
    m.oval('sand',(0,0,.867),(.316,.254,.314))
    for j in range(7):
        x=(j-3)*.063
        side=1 if j>=3 else -1
        curve=[(x*.89,-.192,.752),(x*1.21,-.25,.613),(x*1.59,-.244,.528),
               (x*1.48-.047*side,-.256,.428),(x*1.85,-.24,.319),(x*1.61+.047,-.206,.227),
               (x*1.13,-.232,.215)]
        m.brush('bone' if j%2==0 else 'sand',curve,.041)
    for x,z,r in ((-.117,.878,.067),(.117,.878,.067),(0,1.002,.046),(-.219,.953,.034),(.219,.953,.034)):
        y=-math.sqrt(max(.001,.071-x*x-.52*(z-.89)**2))
        m.oval('mud',(x,y,z),(r*1.41,r*.66,r*1.46))
        m.disk('ink',(x,y-r*.65,z),r,.031,Y)
        m.disk('linen',(x-.006,y-r*.75-.015,z+.008),r*.3,.015,Y,8)
    return m.done((-.249,-1,.21),.04)

def credits(m):
    # Offset green scrip with a hot-pink paper band. Keep the face value
    # off the illustration; the stack badge shows the actual amount.
    for i,(dx,z,tilt) in enumerate(((-.04,.04,-.14),(.05,.03,.07),(0,0,0))):
        back=.13-i*.103
        m.tilted('pine',(dx,back,z),(1.08,.102,.59),tilt,.018)
        for j in range(3):
            m.tilted(('patina','paper','jade')[j],(dx,back+.03-j*.029,z),
                     (1.083,.02,.593),tilt,.006)
    m.box('mint',(0,-.136,0),(1.016,.019,.525))
    m.box('glass',(0,-.15,0),(.948,.012,.465))
    for x in (-.438,.438):
        for z in (-.19,.19):
            m.disk('honey',(x,-.163,z),.023,.012,Y,8)
    # Broad stencil letters stay legible in a single inventory square.
    for z in (-.128,.128):
        m.box('foam',(-.273,-.17,z),(.209,.021,.061))
    m.box('foam',(-.353,-.17,0),(.067,.02,.26))
    m.box('foam',(-.083,-.17,0),(.065,.02,.314))
    for z in (.003,.128):
        m.box('foam',(.011,-.17,z),(.165,.02,.061))
    m.box('foam',(.082,-.17,.067),(.065,.02,.119))
    m.tilted('foam',(.046,-.17,-.076),(.073,.02,.182),-.55)
    m.box('ruby',(.24,-.024,0),(.153,.339,.62),.012)
    m.box('brick',(.242,-.201,0),(.075,.012,.62))
    for i in range(4):
        m.box('paper',(.24,-.214,.166-i*.052),(.1,.015,.023))
    for i in range(6):
        m.box('mint',(.378,-.17,.116-i*.044),(.084,.022,.016))
    return m.done((-.34,-1,.61),-.44)

def build(key):
    m=Ink(key)
    if key in ('Ration','Patch','Salts'):
        return pouch(m,key)
    if key in ('Flare','Glowstick','Stim'):
        return medical(m,key)
    if key in ('Recording','Cassette'):
        return audio(m,key)
    if key in ('Amber','Pearl'):
        return mineral(m,key)
    return {'Water':bottle,'Cell':cell,'Cable':cable,'Motor':motor,'Tape':tape,'Circuit':circuit,
            'Sample':sample,'BlackBox':recorder,'Bandage':bandage,'Trauma':trauma,'Coil':coil,'Idol':idol,'Credits':credits}[key](m)

