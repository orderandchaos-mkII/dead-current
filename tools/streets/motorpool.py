"""Kestrel motor pool. Vehicles face -Z and share a hub, arch and lamp kit."""
from math import sin, cos, tau
from form import Form
from fleet import side, mirror


def wheelset(m, axles, r, track, w, nuts=6):
    """Rolled steel rim, inset dish and a dark tyre with a bevelled shoulder."""
    for s in (-1,1):
        for z in axles:
            def axle(a,u,v):
                return (s*(track+a*w), r+u*r, z+s*v*r)
            m.sleeve([(-.5,.85,None),(-.33,1,'tread'),(.32,1,'tyre'),(.5,.85,'tread'),
                      (.5,.61,'tyre'),(.52,.55,'lip'),(.44,.22,'zinc'),
                      (.55,.18,'steel')], 12, axle)
            for a,rad,c in [(-.5,.85,'ink'),(.55,.18,'metal')]:
                m.face([axle(a,rad*cos(j*tau/12),rad*sin(j*tau/12)) for j in range(12)],c,
                       (s if a>0 else -s,0,0))
            with m.part('trim'):
                for j in range(nuts):
                    u,v=.35*cos(j*tau/nuts),.35*sin(j*tau/nuts)
                    m.face([axle(.48,u+du,v+dv) for du,dv in
                            [(-.07,0),(0,.075),(.07,0),(0,-.075)]],'ink',(s,0,0))


def panel(m,s,x,z,y,w,h,c):
    side(m,s,x,[(z-w/2,y),(z-w/2,y+h),(z+w/2,y+h),(z+w/2,y)],c)


def skirt(m, axles, width, length, bottom, belt, r, colour):
    """Continuous pressed side panels with cutouts over the tyres."""
    pts=[(-length,belt),(-length,bottom)]
    for z in axles:
        pts.extend([(z-r-.066,bottom),(z-r-.045,1.26*r),(z-.68*r,1.91*r),
                    (z,2*r+.083),(z+.68*r,1.91*r),(z+r+.045,1.26*r),(z+r+.066,bottom)])
    pts.extend([(length,bottom),(length,belt)])
    for s in (-1,1):
        m.cut(pts,*sorted([s*width,s*(width-.137)]),colour,0,'teal' if colour=='fuel' else 'raw')


def lamps(m,w,z,y):
    """Recessed twin headlamps and amber repeaters. All the engines are cold."""
    for s in (-1,1):
        x=s*(w-.263)
        m.box(x,y,z,.483,.235,.069,'ink')
        for off in (-.132,.034):
            m.plate(x+off*s,y+.037,z-.049,.144,.151,'tyrechalk')
        m.plate(x+.166*s,y+.037,z-.049,.076,.151,'orange')
        m.box(x,y,-z,.424,.177,.065,'shadow')
        m.plate(x-.052*s,y+.025,-z+.05,.241,.122,'cab')
        m.plate(x+.131*s,y+.025,-z+.05,.077,.122,'amber')
    for t in (-1,1):
        m.box(0,y-.232,z*t,w*2+.1,.209,.187,'tyre',edge='steel')
        m.plate(0,y-.197,(z-.108)*t,.452,.135,'yellow' if t<0 else 'enamel')


def route(m,x,y,z,scale):
    """A mechanical roller blind for the same 07 that appears on the stop flags."""
    for j,bars in enumerate(((0,1,2,3,4,5),(0,1,2))):
        for i in bars:
            dx,dy,w,h=[(0,.22,.146,.032),(.117,.126,.032,.117),(.117,0,.032,.126),
                        (0,0,.146,.032),(0,0,.032,.126),(0,.126,.032,.117)][i]
            m.plate(x+(.213*j+dx+w/2)*scale*(-1 if z<0 else 1),y+dy*scale,z,w*scale,h*scale,'gold')


def bus():
    m=Form('route-bus','Route 07 single-decker','fleet',
      'Fleet cream and petrol. The two missing panes at the engine end leave a line across the saloon.',-139,14)
    m.info['cover']=True
    axles=(-2.451,2.332)
    wheelset(m,axles,.443,1.001,.269,8)
    skirt(m,axles,1.14,4.097,.356,1.274,.443,'fuel')
    m.box(0,.33,0,1.693,.637,8.19,'teal')
    m.box(0,.97,0,2.188,.372,8.2,'fuel')
    m.box(0,1.29,0,2.306,.158,8.244,'bleached')
    m.box(0,1.448,0,2.147,.023,8.024,'shadow')
    m.box(0,2.523,0,2.292,.233,8.226,'enamel')
    m.cut([(-1.176,2.755),(-1.13,2.873),(-.881,2.956),(.881,2.956),
           (1.13,2.873),(1.176,2.755)],-4.083,4.083,'bleached',edge='bleached')
    # A roof vent, two escape hatches and the joint at the cant rail.
    for z in (-1.84,.71):
        m.box(0,2.956,z,.831,.057,.82,'frost',edge='zinc')
        m.box(0,3.013,z,.655,.026,.638,'enamel')
    m.box(0,2.956,2.905,1.365,.122,1.003,'steel',edge='zinc')
    for j in range(7):m.box(0,3.078,2.544+.121*j,1.241,.032,.059,'lip')
    # Stepped emergency windows, top lights and shatter left at two frames.
    posts=[-4.038,-2.987,-1.82,-.646,.528,1.702,2.876,4.038]
    for s in (-1,1):
        x=1.134*s
        m.box(x,2.507,0,.064,.076,8.201,'ink')
        m.box(x,1.424,0,.069,.077,8.21,'teal')
        for z in posts:m.box(1.103*s,1.448,z,.102,1.075,.096,'bleached')
        for j,(a,b) in enumerate(zip(posts,posts[1:])):
            if j==0 and s==-1:continue
            a+=.048
            b-=.048
            panel(m,s,1.136,(a+b)/2,2.209,b-a,.046,'teal')
            side(m,s,1.119,[(a,2.254),(a,2.52),(b,2.52),(b,2.254)],'pane')
            if j==5:
                side(m,s,1.119,[(a,2.206),(a+.204,2.206),(a+.081,2.04),(a+.039,2.114),(a,1.867)],'river')
                side(m,s,1.119,[(b,1.496),(b,1.984),(b-.063,1.732),(b-.13,1.817),(b-.231,1.496)],'pane')
            else:
                side(m,s,1.119,[(a,1.487),(a,2.209),(b,2.209),(b,1.487)],'glass')
                with m.part('trim'):
                    for d,w,c in [(.038,.181,'pane'),(.293,.059,'light')]:
                        side(m,s,1.136,[(a+d,1.5),(a+d+.464,2.196),(a+d+.464+w,2.196),
                                        (a+d+w,1.5)],c)
        # The waist stripe kicks up at the rear, below the broken window.
        for y,h,c in [(1.164,.116,'cab'),(1.089,.043,'amber')]:
            side(m,s,1.157,[(-4.087,y),(-4.087,y+h),(2.87,y+h),(3.15,y+h+.137),
                             (4.084,y+h+.137),(4.084,y+.137),(3.079,y+.137),(2.799,y)],c)
        for z in (-3.76,-1.74,1.52,3.844):
            side(m,s,1.158,[(z,.599),(z,.684),(z+.159,.684),(z+.159,.599)],'amber')
        for z in (-1.291,-.13,1.031):
            panel(m,s,1.157,z,.405,1.13,.562,'teal')
            panel(m,s,1.175,z,.423,1.098,.518,'fuel')
            panel(m,s,1.193,z,.835,.148,.046,'steel')
        for j in range(6):
            side(m,s,1.16,[(3.134,.517+j*.088),(3.098,.563+j*.088),
                           (3.858,.563+j*.088),(3.894,.517+j*.088)],'ink')
        m.rail((s*1.083,2.41,-3.842),(s*1.287,2.39,-4.198),.047,'steel')
        m.box(s*1.287,2.042,-4.198,.128,.359,.091,'shadow')
        m.plate(s*1.287,2.068,-4.137,.101,.296,'light')
        # Front pillar, open-window pillars and waist panels.
        m.hull(s*1.113,2.29,.115,1.122,.344,2.196,1)
        for z in (1.702,2.876):m.hull(s*1.112,z,.107,.093,.761,1.448)
        for a,b in [(-4.092,1.664),(2.912,4.092)]:m.hull(s*1.117,(a+b)/2,.105,b-a,1.09,1.445,1)
    # Recessed two-leaf entrance on the nearside.
    for z in (-3.776,-3.288):
        m.box(-1.149,.37,z,.066,2.129,.471,'teal')
        for y,h in [(.544,.709),(1.441,.974)]:
            side(m,-1,1.197,[(z-.183,y),(z-.183,y+h),(z+.183,y+h),(z+.183,y)],'glass')
        m.box(-1.195,.391,z,.037,.072,.445,'yellow')
    m.box(-1.165,.303,-3.532,.174,.064,1.032,'steel')
    # Dark front mask, asymmetric destination blind, wipers and engine hatch.
    m.box(0,1.446,-4.068,2.195,1.09,.085,'ink')
    m.box(0,1.446,4.052,2.166,1.095,.093,'fuel')
    for s in (-1,1):
        m.plate(s*.522,1.507,-4.127,.991,.964,'glass')
        m.plate(s*.508,1.561,4.113,.954,.793,'pane')
        m.rail((s*.605,1.52,-4.16),(s*.605+.272,1.912,-4.16),.025,'tyre')
        m.rail((s*.605+.046,1.699,-4.175),(s*.605+.462,2.181,-4.175),.022,'ink')
        m.plate(s*.934,2.63,-4.128,.151,.082,'orange')
        m.plate(s*.934,2.63,4.128,.151,.082,'red')
    m.plate(0,2.446,-4.145,1.552,.365,'ink')
    route(m,-.354,2.506,-4.164,.97)
    m.plate(.191,2.529,-4.167,.904,.083,'metal')
    m.plate(.058,2.642,-4.167,.639,.043,'enamel')
    m.plate(-.675,2.382,4.123,.53,.319,'ink')
    route(m,-.854,2.42,4.139,.94)
    for s in (-1,1):
        m.plate(0,.764,s*4.12,1.115,.408,'shadow')
        for j in range(5):m.plate(0,.801+j*.074,s*4.144,1.04,.035,'steel')
    lamps(m,1.127,-4.105,.666)
    m.hull(0,0,2.256,8.194,1.451)
    m.hull(0,0,2.27,8.194,.412,2.523)
    for z in (-4.043,4.043):m.hull(0,z,2.166,.099,1.09,1.446,1)


def pickup(load):
    loaded=load=='crew'
    if load=='service':
        m=Form('service-pickup','Field service pickup','fleet',
               'Tool drawers in a locked steel canopy. The door has jammed partway down.',-32,16)
    else:
        m=Form('crew-pickup' if loaded else 'pickup',
               'Permanent way pickup' if loaded else 'Harbour pickup','fleet',
               'Creosoted sleepers tied to the headboard.' if loaded else
               'A short two-seater with a ribbed open bed. The rear glass has fallen in.',-37,17)
    m.info['cover']=True
    paint={'crew':'orange','service':'fuel','open':'cab'}[load]
    axles=(-1.406,1.429)
    wheelset(m,axles,.366,.801,.228,5)
    skirt(m,axles,.922,2.317,.374,1.074,.366,paint)
    m.box(0,.346,0,1.36,.375,4.548,'tyre')
    m.box(0,.714,-1.021,1.755,.342,2.584,paint)
    m.box(0,1.056,-1.697,1.782,.069,1.222,paint)
    m.box(0,1.124,-1.763,1.325,.029,.928,'red' if not loaded else 'brick')
    # Slanted A posts and a full width crash rail at the rear.
    m.box(0,1.752,-.236,1.64,.079,1.286,paint,edge='metal')
    m.box(0,1.828,-.236,1.432,.024,1.071,paint)
    for s in (-1,1):
        m.rail((s*.85,1.074,-1.196),(s*.77,1.774,-.758),.091,paint)
        m.rail((s*.85,1.071,.336),(s*.767,1.765,.319),.122,paint)
        m.box(s*.873,1.073,-.418,.096,.063,1.498,'ink')
        def pane(z,y):
            return (s*(.848-.119*(y-1.083)), y,z)
        for pts,c in [([(-1.11,1.122),(-.717,1.754),(.265,1.754),(.265,1.122)],'glass'),
                      ([(-.893,1.151),(-.523,1.729),(-.246,1.729),(-.633,1.151)],'pane')]:
            m.face([(x+s*(.017 if c=='pane' else 0),y,z) for x,y,z in
                    [pane(z,y) for z,y in pts]],c,(s,.14,0))
        m.box(s*.928,1.004,.112,.046,.062,.202,'tyre')
        mirror(m,s,.946,1.177,-.814)
        m.box(s*.935,.334,.004,.149,.071,1.857,'steel')
        for z in (-.905,.29,.381):
            panel(m,s,.938,z,.461,.025,.601,'raw')
        for y,h,c in [(.881,.098,'enamel'),(.815,.041,'yellow')]:
            side(m,s,.946,[(-2.306,y),(-2.306,y+h),(.337,y+h),(.853,y+h+.208),
                          (2.303,y+h+.208),(2.303,y+.208),(.959,y+.208),(.39,y)],c)
        panel(m,s,.955,-2.118,.713,.154,.058,'amber')
        # Wheel tubs, bed walls and tie hooks.
        m.box(s*.724,.796,1.428,.216,.173,.72,'red')
        m.box(s*.851,1.074,1.354,.141,.177,1.928,paint)
        m.box(s*.853,1.251,1.355,.164,.066,1.94,'tyre')
        for z in (.516,1.21,2.132):
            m.box(s*.931,1.171,z,.066,.083,.089,'steel')
    m.face([(-.812,1.123,-1.188),(.812,1.123,-1.188),(.748,1.753,-.8),
            (-.748,1.753,-.8)],'glass',(0,1,-1))
    m.rail((-.493,1.142,-1.213),(.046,1.224,-1.163),.023,'ink')
    m.box(0,.706,1.32,1.59,.114,1.994,'raw')
    for j in range(8):m.box(-.647+.185*j,.82,1.321,.136,.027,1.779,'rust')
    for z in (.333,2.264):m.box(0,.746,z,1.606,.521,.112,paint)
    m.box(0,1.242,.335,1.586,.067,.154,'tyre')
    m.plate(0,.88,2.338,1.384,.12,'enamel')
    m.box(0,1.082,2.344,.284,.087,.062,'shadow')
    for k in range(4):m.plate(0,.736+k*.078,-2.329,.853,.044,'steel')
    lamps(m,.918,-2.325,.673)
    m.hull(0,-1.007,1.819,2.659,1.104)
    for s in (-1,1):
        m.hull(s*.797,-.39,.075,1.366,.654,1.104,1)
    m.hull(0,-.981,1.569,.082,.656,1.104,1)
    m.hull(0,-.236,1.64,1.287,.091,1.751)
    m.hull(0,1.319,1.835,2.019,.831)
    m.hull(0,2.268,1.83,.119,.44,.831,1)
    for s in (-1,1):m.hull(s*.85,1.315,.153,1.943,.476,.831,1)
    if loaded:
        for row in range(3):
            for col in range(4-row//2):
                x=(col-1.5)*.284+(.112 if row==2 else 0)
                m.box(x,.851+row*.182,1.315+.04*sin(7*col+row),.276,.176,1.732,
                      'cut',edge=['bark','wood','raw'][(row+col)%3])
        for z in (.675,1.936):
            m.rail((-.946,1.235,z),(-.372,1.425,z),.049,'gold')
            m.rail((-.372,1.425,z),(.418,1.425,z),.049,'gold')
            m.rail((.418,1.425,z),(.946,1.235,z),.049,'gold')
        m.hull(0,1.313,1.107,1.709,.558,.831)
    if load=='service':
        m.cut([(-.832,1.234),(.832,1.234),(.832,1.841),(.69,2.027),
               (-.69,2.027),(-.832,1.841)],.416,2.279,'steel',edge='bleached')
        for s in (-1,1):
            panel(m,s,.837,1.339,1.355,1.657,.405,'fuel')
            for j in range(6):
                panel(m,s,.842,.681+j*.061,1.443,.028,.221,'shadow')
            for z in (1.15,1.796):
                panel(m,s,.848,z,1.343,.027,.409,'shadow')
                panel(m,s,.856,z-.113,1.521,.122,.038,'lip')
            for z in (.63,2.064):
                m.box(s*.609,2.018,z,.084,.114,.09,'tread')
        for z in (.63,2.064):
            m.box(0,2.132,z,1.784,.046,.092,'steel')
        for x in (-.506,-.354,-.202):
            m.rod((x,2.237,-.294),(x,2.237,2.368),.065,'zinc',7)
            m.plate(x,2.204,2.373,.073,.071,'tyre')
        m.plate(0,1.279,2.287,1.503,.609,'shadow')
        for y in (1.341,1.439,1.536):
            m.plate(0,y,2.296,1.28,.081,'cab')
            m.plate(0,y+.043,2.304,.481,.019,'zinc')
        for j in range(4):
            m.plate(0,1.643+.063*j,2.314,1.517,.055,'frost')
        m.hull(0,1.337,1.641,1.836,1.152,.83)


def mini_truck(load):
    cable=load=='line'
    if load=='courier':
        m=Form('courier','Parcel service','fleet',
               'A compact box van for narrow delivery streets. The rear shutter is clamped shut.',-143,13)
    elif cable:
        m=Form('line-truck','Linesman’s mini truck','fleet',
               'A cable reel on timber chocks, a tool chest and a single amber beacon.',136,16)
    else:
        m=Form('dock-truck','Fish market mini truck','fleet',
               'A narrow cab-over for the landing stages. Six insulated fish boxes sit behind the drop sides.',151,16)
    m.info['cover']=True
    axles=(-1.046,1.012)
    wheelset(m,axles,.273,.543,.163,4)
    m.box(0,.268,0,.829,.343,3.069,'tyre')
    m.box(0,.601,0,1.305,.089,3.161,'teal')
    m.box(0,.677,-.967,1.337,.411,1.265,'orange' if cable else 'bleached')
    m.box(0,1.069,-.417,1.308,.719,.127,'bleached')
    m.plate(0,1.186,-.339,1.074,.483,'glass')
    m.box(0,1.776,-.914,1.334,.091,1.215,'enamel')
    for s in (-1,1):
        m.rail((s*.634,1.052,-1.57),(s*.61,1.803,-1.454),.071,'bleached')
        m.rail((s*.633,1.044,-.567),(s*.61,1.806,-.567),.055,'fuel')
        side(m,s,.614,[(-1.516,1.078),(-1.416,1.787),(-.544,1.787),(-.544,1.078)],'pane')
        side(m,s,.632,[(-1.154,1.115),(-.91,1.741),(-.77,1.741),(-1.014,1.115)],'river')
        m.box(.679*s,1.174,-1.379,.073,.187,.09,'tyre')
        m.box(.657*s,.692,.626,.061,.361,1.894,'fuel')
        for z in (-.247,.477,1.493):
            m.box(.682*s,.676,z,.039,.406,.055,'tide')
        m.box(.676*s,1.056,.617,.062,.055,1.92,'teal')
        panel(m,s,.679,-.616,.909,.134,.046,'ink')
        panel(m,s,.676,-.956,.741,1.22,.065,'fuel')
        m.plate(s*.47,.651,-1.641,.266,.14,'tyrechalk')
        m.plate(s*.493,.45,1.549,.224,.126,'cab')
        m.plate(s*.523,1.008,-1.618,.145,.058,'orange')
        m.box(s*.499,.653,-1.621,.283,.179,.03,'ink')
        m.box(s*.499,.111,1.352,.243,.509,.042,'shadow')
        for z in axles:
            m.cut([(z-.4,.33),(z-.24,.626),(z+.232,.626),(z+.406,.33),(z+.346,.33),
                   (z+.207,.568),(z-.208,.568),(z-.34,.33)],*sorted([.483*s,.663*s]),'frost',0,'zinc')
    m.face([(-.614,1.081,-1.563),(.614,1.081,-1.563),(.607,1.783,-1.453),
            (-.607,1.783,-1.453)],'glass',(0,1,-1))
    m.rail((-.38,1.092,-1.606),(.287,1.236,-1.586),.021,'tyre')
    m.box(0,.353,-1.543,1.361,.193,.225,'steel')
    m.box(0,.673,1.562,1.339,.415,.063,'fuel')
    m.plate(0,.413,-1.674,.389,.101,'gold')
    m.plate(0,.712,1.612,.381,.114,'yellow')
    m.plate(0,.69,-1.613,.586,.247,'ink')
    for j in range(3):m.plate(0,.737+j*.064,-1.63,.557,.025,'zinc')
    m.hull(0,-.972,1.315,1.279,1.071)
    for s in (-1,1):
        m.hull(s*.605,-1.012,.053,.962,.714,1.071,1)
    m.hull(0,-1.514,1.212,.072,.717,1.071,1)
    m.hull(0,-.416,1.281,.116,.719,1.071)
    m.hull(0,-.914,1.326,1.218,.09,1.776)
    m.hull(0,.631,1.32,1.889,1.095)
    if load=='courier':
        m.box(0,1.087,.615,1.382,1.245,1.863,'frost',edge='bleached')
        m.box(0,2.331,.615,1.425,.081,1.914,'marine')
        for s in (-1,1):
            # Torn red and navy wing decal pressed up on the two side panels.
            for z in (-.292,1.51):
                m.box(s*.692,1.088,z,.031,1.241,.063,'zinc')
            panel(m,s,.696,.604,1.224,1.788,.131,'marine')
            for j in range(3):
                y=1.531+.151*j
                d=.177-j*.112
                side(m,s,.703,[(d,y),(d+.12,y+.113),(.919,y+.113),(.811,y)],'cab')
            side(m,s,.703,[(.976,1.526),(1.05,1.936),(1.391,1.726)],'marine')
        m.plate(0,1.099,1.572,1.272,1.116,'steel')
        for j in range(9):
            m.plate(0,1.141+j*.112,1.583,1.18,.103,'zinc' if j else 'fuel')
        m.box(0,1.085,1.609,.116,.291,.062,'gold')
        m.hull(0,.615,1.381,1.863,1.315,1.095)
        return
    if cable:
        m.rod((-.39,1.861,-.926),(-.39,1.91,-.926),.136,'steel',8)
        m.rod((-.39,1.91,-.926),(-.39,2.052,-.926),.1,'amber',8,.084)
        m.box(0,.706,-.076,1.127,.512,.414,'marine',edge='fuel')
        m.box(0,1.218,-.076,1.151,.064,.45,'zinc')
        for s in (-1,1):
            x=.46*s
            m.rod((x-.041,1.284,.819),(x+.041,1.284,.819),.562,'cut',12)
            m.rod((x-.054,1.284,.819),(x+.054,1.284,.819),.191,'shadow',8)
            m.rod((x-.067,1.284,.819),(x+.067,1.284,.819),.099,'steel',8)
            m.box(0,.706,.819+.368*s,1.213,.162,.145,'wood')
        for j in range(9):
            x=-.422+.094*j
            m.rod((x,1.284,.819),(x+.097,1.284,.819),.448 if j%2 else .465,
                  'tyre' if j%2 else 'tread',12,cap=False)
        for x in (-.27,.27):
            for sign in (-1,1):
                m.rail((x,1.821,.819),(x,.713,.819+sign*.676),.043,'orange')
        m.hull(0,-.075,1.122,.425,.18,1.095)
        m.hull(0,.819,1.011,.853,.62,1.095)
        return
    for x in (-.288,.285):
        for k,z in enumerate((.106,.869)):
            for row in range(1+k):
                y=.71+row*.363
                m.box(x,y,z,.54,.293,.714,'frost',edge='lip')
                m.box(x,y+.293,z,.562,.069,.737,'bleached',edge='frost')
                m.plate(x,y+.13,z+.372,.246,.062,'steel')
                m.box(x,y+.362,z,.048,.012,.688,'red')
    m.hull(0,.872,1.13,.717,.337,1.095,1)


def hardtop():
    m=Form('hardtop','Short-wheelbase 4×4','fleet',
           'Raised sills, a two-tone removable top and a spare on the tailgate. The back seats are folded.',-52,17)
    m.info['cover']=True
    axles=(-1.143,1.178)
    wheelset(m,axles,.384,.75,.249,5)
    skirt(m,axles,.856,1.871,.424,1.158,.384,'bleached')
    m.box(0,.363,0,1.412,.616,3.736,'tyre')
    m.box(0,.964,0,1.706,.231,3.723,'bleached')
    m.box(0,1.185,-1.424,1.574,.067,.883,'bleached')
    # A flat bonnet and shallow intake. A steel hoop carries two fog lamps.
    m.box(0,1.245,-1.319,.677,.056,.312,'teal')
    m.plate(0,1.26,-1.481,.586,.032,'ink')
    m.box(0,.589,-1.791,1.656,.552,.143,'bleached')
    m.box(0,.74,-1.882,.694,.349,.057,'shadow')
    for j in range(6):m.plate((j-2.5)*.112,.763,-1.917,.041,.304,'steel')
    lamps(m,.842,-1.884,.861)
    m.rail((-.512,.972,-2.026),(.512,.972,-2.026),.054,'steel')
    for s in (-1,1):
        m.rail((.501*s,.577,-1.968),(.501*s,.987,-2.026),.059,'steel')
        m.rod((s*.315,.844,-1.961),(s*.315,.844,-2.046),.12,'ink',10)
        m.rod((s*.315,.844,-2.041),(s*.315,.844,-2.056),.092,'yellow',10)
        m.box(s*.87,.384,.024,.15,.083,1.244,'zinc')
        m.box(s*.879,.873,.142,.04,.077,.19,'ink')
        mirror(m,s,.823,1.248,-.823)
        # Separate painted flares over the wheels. The doors stop at the arch.
        for z in axles:
            pts=[(z-.509,.441),(z-.455,.667),(z-.237,.852),(z+.212,.852),
                 (z+.433,.67),(z+.496,.441)]
            m.cut(pts+[(u*.887+z*.113,.421+(y-.421)*.854) for u,y in pts[::-1]],
                  *sorted([s*.779,s*.921]),'tread',0,'tyre')
        for z in (-.811,.332):panel(m,s,.863,z,.605,.017,.578,'shadow')
        # Alpine stripe wraps up at the back pillar.
        side(m,s,.875,[(-1.861,.961),(-1.861,1.077),(.274,1.077),(.655,1.183),
                       (1.858,1.183),(1.858,1.071),(.672,1.071),(.297,.961)],'teal')
        panel(m,s,.878,.988,1.109,.677,.043,'amber')
        panel(m,s,.879,-1.68,.806,.143,.089,'orange')
        # Full-height cabin. Both rows of side glass can be shot through.
        m.rail((s*.797,1.161,-1.091),(s*.736,1.861,-.782),.094,'bleached')
        m.box(s*.768,1.19,.338,.108,.694,.144,'ink')
        m.box(s*.763,1.191,1.671,.119,.698,.292,'teal')
        side(m,s,.769,[(-1.024,1.197),(-.746,1.838),(.286,1.838),(.286,1.197)],'pane')
        panel(m,s,.777,.979,1.197,1.128,.641,'glass')
        for z in (-.531,.751):
            side(m,s,.785,[(z-.167,1.225),(z+.187,1.791),(z+.317,1.791),(z-.043,1.225)],'river')
        m.box(s*.766,1.819,.519,.157,.086,2.702,'teal')
        m.box(s*.603,1.96,.772,.043,.062,1.862,'steel')
    m.face([(-.783,1.195,-1.077),(.783,1.195,-1.077),(.747,1.866,-.765),
            (-.747,1.866,-.765)],'glass',(0,1,-1))
    for x in (-.317,.317):m.rail((x-.198,1.219,-1.108),(x+.264,1.318,-1.071),.029,'ink')
    m.plate(0,1.183,1.77,1.51,.706,'glass')
    m.box(0,1.877,.511,1.667,.096,2.719,'teal',edge='fuel')
    m.box(0,.62,1.779,1.644,.567,.176,'bleached')
    for z in (.017,1.579):m.box(0,2.022,z,1.488,.061,.079,'steel')
    m.rod((-.142,1.138,1.857),(-.142,1.138,2.141),.393,'tread',14)
    for r,z,c in [(.33,2.159,'tyre'),(.226,2.172,'zinc'),(.154,2.182,'steel'),(.082,2.194,'shadow')]:
        m.rod((-.142,1.138,z-.02),(-.142,1.138,z),r,c,14)
    m.hull(0,0,1.713,3.744,.792,.394)
    for z in axles:m.hull(0,z,1.743,.563,.412)
    for s in (-1,1):
        m.hull(.771*s,-.336,.064,1.21,.681,1.186,1)
        m.hull(.771*s,.989,.064,1.124,.681,1.186,1)
        m.hull(.771*s,.341,.103,.148,.681,1.186)
        m.hull(.771*s,1.68,.115,.251,.681,1.186)
    for z in (-.918,1.762):m.hull(0,z,1.534,.071,.674,1.186,1)
    m.hull(0,.515,1.637,2.671,.119,1.854)
    m.hull(-.142,2.002,.601,.291,.682,.794)


def motorpool():
    bus()
    hardtop()
    for load in ('open','crew','service'):pickup(load)
    for load in ('fish','line','courier'):mini_truck(load)
