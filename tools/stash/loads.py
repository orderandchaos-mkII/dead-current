"""Salvaged and premium pulse loads, plus the shotgun family."""
from math import cos,sin,tau
from primitives import Ink,Y


def shells(m,key):
    # Match the silhouette across tiers. Occupied slots, the cap and the
    # bold side stamp also distinguish these at a one-cell resolution.
    body,heel,stamp,cap,count={
        'SaltShot':('linen','copper','navy','chalk',3),
        'Buck':('poppy','brass','chalk','blood',3),
        'Slug':('teal','chrome','foam','navy',2),
        'Furnace':('pitch','copper','fire','cherry',2),
    }[key]
    for i in range(count):
        x=(i-(count-1)/2)*.361
        y=.052 if i==1 and count==3 else 0
        z=.054*(i%2)
        m.lathe([(0,.175,'ink'),(.034,.178,heel),(.053,.153,'clay'),(.188,.158,heel),
                 (.203,.154,'pitch'),(.218,.154,heel),(.238,.15,'rubber'),
                 (.641,.15,body),(.676,.153,stamp),(.74,.15,body),(.757,.137,body),
                 (.753,.118,'ink'),(.76,.097,cap)],(x,y,z),n=18)
        m.disk('steel',(x,y,z-.006),.052,.02)
        if count==3:
            for n in range(6):
                a=tau*n/6
                m.box(body,(x+.064*cos(a),y+.064*sin(a),z+.764),(.11,.021,.016),0,a)
            for dx,dz in ((-.057,.485),(.057,.485),(0,.39)):
                m.disk(stamp,(x+dx,y-.149,z+dz),.045,.024,Y,8)
        else:
            m.lathe([(0,.087,heel),(.045,.089,cap),(.087,.066,stamp),(.097,.048,cap)],(x,y,z+.752),n=12)
            points=[(-.063,.35),(.063,.35),(.063,.489),(0,.575),(-.063,.489)]
            m.poly(stamp,[(x+dx,z+dz) for dx,dz in points],y-.15)
            if key=='Furnace':
                for h in (.278,.598):
                    m.disk('orange',(x,y,z+h),.153,.03)
                for side in (-1,1):
                    m.tilted('orange',(x+side*.086,y-.124,z+.381),(.026,.015,.126),side*.212)
    return m.done((.29,-1,.51),.197 if count==3 else -.225)


def shards(m,premium):
    # Fractured recycled tips compared with faceted storm crystals.
    case='navy' if premium else 'mud'
    m.box(case,(0,0,.196),(.99,.407,.348),.046)
    m.box('chrome' if premium else 'iron',(0,0,.346),(1.046,.459,.069),.017)
    for i in range(4):
        x=(i-1.5)*.241
        m.disk('ink',(x,0,.391),.112,.06,n=8)
        m.disk('brass',(x,0,.438),.101,.068,n=8)
        if premium:
            height=(.421,.649,.574,.473)[i]
            m.lathe([(0,.094,'glass'),(.112,.114,'turquoise'),(height*.62,.101,'aqua'),
                     (height,.014,'mint')],(x,0,.461),(x*.31,.087,1),n=5)
            m.box('glass',(x,-.211,.166),(.063,.028,.153),.01)
        else:
            height=(.251,.383,.216,.309)[i]
            m.lathe([(0,.101,'brick'),(.094,.093,'copper'),(height*.67,.089,'clay'),
                     (height,.057,'orange')],(x,0,.457),(.072*(i%2),0,1),n=6)
            m.disk('iron',(x,0,.591),.091,.036,n=8)
    if premium:
        m.tilted('brass',(0,-.236,.198),(.247,.029,.247),.785,.014)
        m.tilted('pitch',(0,-.256,.198),(.183,.02,.183),.785)
        m.tilted('mint',(0,-.276,.198),(.103,.02,.103),.785)
    else:
        m.tilted('canvas',(-.183,-.218,.188),(.287,.048,.393),.183,.019)
        m.tilted('mud',(-.182,-.246,.188),(.294,.019,.043),.183)
        m.hazard(.231,-.219,.195,.361,.128,3)
    return m.done((-.49,-1,.351),-.174)


def ribbon(m,premium):
    # Twin-spool cassettes. The tape is visible outside both housings.
    case='aubergine' if premium else 'moss'
    tape='pink' if premium else 'tan'
    m.box(case,(0,0,.362),(1.15,.325,.689),.067)
    m.box('pitch',(0,-.158,.371),(1.018,.052,.435),.036)
    for x in (-.288,.288):
        m.disk(tape,(x,-.182,.391),.189,.041,Y)
        m.disk('pitch',(x,-.213,.391),.127,.043,Y)
        m.disk('chrome' if premium else 'brass',(x,-.236,.391),.076,.028,Y,6)
        m.disk('ink',(x,-.257,.391),.036,.022,Y,6)
    if premium:
        for i in range(2):
            m.brush('pink' if i else 'aqua',[(j*.059-.466,-.077+i*.118,
                .688+.167*sin(j*tau/16)**2+.055*cos(j*tau/8+i*3.14159)) for j in range(17)],.033)
        for x in (-.451,.451):
            m.tilted('ruby',(x,-.192,.101),(.215,.032,.067),-.22,.01)
        m.hazard(0,-.181,.105,.44,.093,4)
    else:
        m.tilted('linen',(-.198,-.185,.643),(.541,.032,.127),-.047,.009)
        m.brush(tape,[(-.369,0,.675),(-.315,0,.911),(-.071,0,.887),(.197,0,.732),
                      (.398,0,.825),(.583,0,.736),(.684,0,.54),(.624,0,.351)],.042)
        m.tilted('copper',(.105,-.012,.791),(.126,.114,.109),.541,.017)
    return m.done((.39,-1,.362),-.146 if premium else .184)


def spark(m,premium):
    for i,x in enumerate((-.164,.164)):
        m.lathe([(0,.129,'ink'),(.064,.146,'chrome'),(.097,.127,'pitch'),
                 (.406,.131,'indigo' if premium else 'patina'),(.455,.141,'steel'),
                 (.52,.116,'brass')],(x,0,0),n=12)
        if premium:
            m.lathe([(0,.109,'navy'),(.111,.087,'iceblue'),(.416,.018,'ice'),
                     (.48,.008,'foam')],(x,0,.511),n=6)
            m.box('iceblue',(x,-.135,.24),(.069,.025,.209),.01)
        else:
            m.disk('copper',(x,0,.55),.104,.089,n=10)
            m.brush('mud',[(x-.058,0,.569),(x-.092,0,.68),(x-.022,0,.765-i*.058),
                           (x+.088,0,.706-i*.079),(x+.071,0,.56)],.029)
            for j in range(3):
                m.tilted('moss',(x,-.126,.173+j*.077),(.172,.03,.041),.153)
    m.box('cobalt' if premium else 'canvas',(0,0,.366),(.653,.321,.107),.022)
    m.disk('foam' if premium else 'navy',(0,-.171,.366),.062,.039,Y,8)
    return m.done((-.42,-1,.322),.213)


def build(key):
    m=Ink(key)
    if key in ('Dross','Aurora'):return shards(m,key=='Aurora')
    if key in ('Fray','Razor'):return ribbon(m,key=='Razor')
    if key in ('Damp','Needle'):return spark(m,key=='Needle')
    return shells(m,key)
