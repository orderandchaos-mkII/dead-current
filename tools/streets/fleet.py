"""Three yard vehicles. Positive local Z is the rear of the vehicle."""
from math import ceil
from form import Form
from works import tyre


def wheels(m,r,w,track,zs,missing=False):
    for s in (-1,1):
        for z in zs:
            if z<0 and missing and s<0:
                m.box(-track,0,z,.302,.261,.502,'cast')
                m.hull(-track,z,.302,.502,.261)
                m.rod((-track+.222,r,z),(-track-.078,r,z),r*.484,'rust',8)
                m.rod((-track-.083,r,z),(-track-.153,r,z),r*.275,'steel',6)
                continue
            tyre(m,lambda a,u,v:(s*(track+a),r+u,z+s*v),r,w,10,True)
            m.hull(s*track,z,w,r*1.66,r*1.87)


def stickers(m,z,y,w,cols):
    for i,c in enumerate(cols):
        m.plate((i-(len(cols)-1)*.5)*w,y,z,w-.019,.162,c)


def shell(m,a,b,w,t,w2,h,start,end,c,window='glass',side_x=None,pillar=None):
    # Creased pillars and roof. Keep the sills straight on all three vehicles.
    for s in (-1,1):
        m.face([(w*s,t,a),(w*s,t,b),(w2*s,h,end),(w2*s,h,start)],c,(s,0,0))
    m.face([(-w,t,a),(w,t,a),(w2,h,start),(-w2,h,start)],c,(0,1,-1))
    m.face([(-w,t,b),(w,t,b),(w2,h,end),(-w2,h,end)],c,(0,1,1))
    m.box(0,h-.015,(start+end)*.5,w2*2+.056,.061,end-start+.064,c,edge=c)
    # Match the rake of each pane without filling the air inside the cab
    # or above the bonnet. The flatter side windows need fewer strips.
    m.info['cover']=True
    def bands(n):
        rise=(h-t)/n
        for i in range(n):
            yield (i+.5)/n,t+rise*i,rise
    # Track the side window's taper and the movement of its leading edge.
    side_bands=max(1,ceil(abs(start-a)/.19),ceil(abs(w2-w)/.068) if side_x is None else 1)
    for f,y,rise in bands(side_bands):
        front=a+(start-a)*f
        rear=b+(end-b)*f
        x=side_x or w+(w2-w)*f
        for s in (-1,1):
            m.hull(s*x,(front+rear)/2,.068,rear-front,rise,y,1)
            if pillar:
                left,right=pillar
                m.hull(s*x,(left+right)/2,.068,right-left,rise,y)
    # Glass is opaque tinted glass with an ink gasket and angled shine.
    for s,z0,z1 in [(-1,a,start),(1,b,end)]:
        if s==1 and not window:continue
        # Adjacent strips meet even for a shot dropping onto the glass.
        n=max(1,ceil(abs(z1-z0)/.115))
        for f,y,rise in bands(n):
            z=z0+(z1-z0)*f+s*.035
            m.hull(0,z,2*(w+(w2-w)*f),max(.052,abs(z1-z0)/n+.006),rise,y,1)
        for rise,low,up,edge,col in [(.017,.04,.953,.04,'ink'),(.035,.115,.866,.097,window or 'glass')]:
            def corner(sign,portion):
                return (sign*(w+(w2-w)*portion-edge),t+(h-t)*portion,z0+(z1-z0)*portion+s*rise)
            m.face([corner(-1,low),corner(1,low),corner(1,up),corner(-1,up)],col,(0,.612,s))
        if s<0:
            with m.part('trim'):
                for x in (-.33,.33):
                    m.rail((x-.199,t+.024,z0-.039),(x+.223,t+.121,z0+.175*(z1-z0)-.049),.024,'ink')


def mirror(m,s,x,y,z):
    m.box(s*x,y,z,.286,.037,.065,'steel')
    m.box(s*(x+.139),y-.017,z,.127,.174,.076,'tyre')
    m.plate(s*(x+.139),y,z+.049,.092,.123,'light')


def side(m,sign,x,pts,c):
    m.face([(sign*x,y,z) for z,y in pts],c,(sign,0,0))


def saloon():
    m=Form('saloon-86','Works saloon','fleet',
      'Search at the rear lip. The lid pivots at the base of the window and stays up after the first search.',-35,19)
    # Rear window ends at 1.174. The lid hinge clears the glass,
    # and the separate sill gives an accessible target even when empty.
    m.info['hinge']=[0,1.024,1.209]
    m.info['search']=[0,.741,2.072]
    m.info['stand']=[0,0,3.204]
    wheels(m,.342,.218,.765,[-1.344,1.346])
    m.box(0,.339,-.047,1.366,.312,3.923,'shadow')
    m.box(0,.649,-.436,1.697,.243,3.274,'enamel')
    m.box(0,.881,-.386,1.7,.139,3.152,'bleached')
    # Single profile around both wheel arches, extended into the boot cheeks.
    profile=[(-2.142,.364),(-2.131,.823),(-2.021,.958),(-.977,1.023),(1.199,1.024),
             (1.984,1.005),(2.121,.947),(2.121,.355),(1.733,.355),(1.712,.499),
             (1.559,.682),(1.355,.744),(1.14,.693),(.976,.513),(.96,.336),
             (-.953,.336),(-.976,.505),(-1.131,.694),(-1.338,.744),
             (-1.558,.689),(-1.704,.514),(-1.732,.358)]
    pillar=(-.027,.079)
    for s in (-1,1):
        m.cut(profile,.635 if s>0 else -.879,.879 if s>0 else -.635,'bleached',0,'enamel')
        m.box(s*.884,.813,-.016,.025,.042,4.094,'pink')
        m.box(s*.883,.329,.002,.031,.074,1.923,'steel')
        m.box(s*.891,.726,-.093,.048,.065,.16,'shadow')
        m.box(s*.891,.726,.822,.048,.065,.16,'shadow')
        for z in (-.844,.072,.934):
            m.box(s*.893,.414,z,.019,.565,.022,'metal')
        mirror(m,s,.941,1.118,-.796)
        # Split the side windows at the B pillar rather than painting it on.
        for pts in [[(-.921,1.049),(-.398,1.478),(pillar[0],1.478),(pillar[0],1.049)],
                    [(pillar[1],1.049),(pillar[1],1.478),(.623,1.478),(1.041,1.049)]]:
            m.face([(s*(.875-.384*(y-1.024)),y,z) for z,y in pts],'glass',(s,.383,0))
        with m.part('trim'):
            m.face([(s*(.899-.384*(y-1.024)),y,z) for z,y in [(.15,1.088),(.469,1.445),(.554,1.445),(.235,1.088)]],'pane',(s,.383,0))
            side(m,s,.902,[(-.89,.433),(-.652,.475),(-.721,.382),(-.878,.386)],'rust')
            side(m,s,.902,[(1.548,.733),(1.844,.704),(1.678,.568)],'rust')
        m.box(s*.766,.528,2.065,.206,.201,.124,'red')
        m.plate(s*.799,.581,2.147,.11,.105,'orange')
        m.box(s*.779,.707,2.066,.182,.084,.113,'cab')
        m.box(s*.69,.635,-2.126,.363,.182,.071,'metal')
        m.plate(s*.69,.661,-2.177,.312,.126,'bleached')
        m.box(0,.322,s*2.119,1.828,.187,.163,'tyre')
        m.box(0,.479,s*2.124,1.781,.051,.168,'zinc')
    shell(m,-1.097,1.204,.854,1.024,.66,1.532,-.466,.672,'enamel',pillar=pillar)
    m.box(0,.566,-2.118,1.062,.275,.098,'shadow')
    for y in (.606,.684,.766):m.plate(0,y,-2.183,.952,.032,'zinc')
    m.plate(0,.355,-2.223,.473,.114,'enamel')
    m.rod((.561,.249,1.638),(.561,.249,2.158),.063,'steel',7)
    m.hull(0,-.01,1.758,4.23,.688,.336)
    m.hull(0,.103,1.376,1.202,.061,1.517)
    for s in (-1,1):
        m.hull(0,s*2.119,1.828,.163,.187,.322)
    with m.part('boot'):
        m.box(0,.597,1.643,1.285,.068,.908,'shadow')
        m.box(0,.647,1.188,1.277,.369,.079,'ink')
        m.box(0,.526,2.072,1.327,.177,.095,'steel')
        m.box(0,.684,2.079,1.391,.036,.105,'tyre')
        for s in (-1,1):
            m.box(s*.628,.642,1.646,.061,.375,.885,'tyre')
            m.box(s*.607,.658,1.407,.149,.188,.353,'shadow')
            m.box(s*.589,.912,1.234,.113,.076,.085,'metal')
        tyre(m,lambda a,u,v:(u-.109,a+.743,1.643-v),.319,.151,10,True)
    with m.part('lid'):
        m.cut([(1.196,.964),(1.219,1.055),(2.069,1.038),(2.114,.938),(2.113,.716),
               (2.03,.716),(2.029,.94)],-.669,.669,'bleached',0,'enamel')
        m.box(0,.733,2.105,1.333,.147,.067,'shadow')
        m.box(0,.74,2.153,.473,.132,.04,'yellow')
        m.box(0,.869,2.141,.184,.043,.042,'tyre')
        m.box(0,.753,2.018,.356,.075,.049,'ink')
        for s in (-1,1):
            m.box(s*.537,.886,1.305,.049,.122,.117,'steel')
            m.rail((s*.526,.938,1.366),(-s*.436,.905,1.969),.052,'metal')
            m.rail((s*.542,.943,1.26),(s*.542,.918,2.006),.044,'metal')


def van():
    m=Form('line-van','Stripped line van','fleet',
      'The front wheel is gone. A block supports the hub and a roof rack survives above the service panels.',-142,14)
    wheels(m,.383,.244,.823,[-1.54,1.576],True)
    m.box(0,.366,0,1.497,.374,4.497,'shadow')
    m.box(0,.769,-.007,1.948,.416,4.48,'tide')
    m.box(0,1.18,.782,1.91,1.053,2.907,'tide')
    m.box(0,2.211,.321,1.973,.136,4.041,'bleached')
    shell(m,-2.224,-.517,.96,1.152,.905,2.18,-1.628,-.526,'tide',None,side_x=.969)
    for s in (-1,1):
        m.cut([(-2.269,.429),(-2.269,.905),(-2.206,1.195),(.022,1.199),(2.298,1.147),(2.292,.362),
           (2.007,.369),(1.945,.601),(1.768,.779),(1.57,.812),(1.323,.767),(1.163,.64),(1.126,.375),
           (-1.091,.375),(-1.145,.612),(-1.319,.76),(-1.542,.823),(-1.784,.746),(-1.94,.532),
           (-1.979,.421)],.709 if s>0 else -.988,.988 if s>0 else -.709,'tide',0,'fuel')
        m.box(s*.984,1.107,.031,.038,.056,4.362,'metal')
        m.box(s*.969,1.168,-.573,.047,.954,.061,'fuel')
        m.box(s*.99,.971,-.762,.045,.055,.199,'teal')
        m.box(s*.976,.376,-.077,.041,.134,1.942,'fuel')
        side(m,s,.989,[(-2.078,1.244),(-1.626,2.119),(-.746,2.119),(-.752,1.244)],'glass')
        side(m,s,.991,[(-.209,1.22),(.738,2.075),(1.094,2.075),(.594,1.729),(1.211,1.729),
            (.167,1.19),(.546,1.601),(.152,1.601)],'bleached')
        mirror(m,s,1.081,1.421,-1.876)
        for z in (-1.26,.39,1.979):
            m.box(s*.769,2.335,z,.077,.256,.079,'steel')
            if s==1:m.box(0,2.508,z,1.622,.075,.081,'steel')
        m.box(s*.765,2.589,.34,.071,.072,3.623,'zinc')
        m.box(s*.656,.64,-2.257,.381,.275,.121,'metal')
        m.plate(s*.626,.663,-2.337,.261,.212,'bleached')
        m.plate(s*.804,.66,-2.338,.059,.204,'amber')
        m.box(s*.454,1.177,2.233,.877,.911,.065,'fuel')
        m.plate(s*.454,1.28,2.285,.731,.698,'glass')
        m.box(s*.875,.619,2.283,.129,.389,.072,'cab')
        m.box(0,.377,s*2.256,2.063,.217,.226,'tyre')
    m.box(0,.602,-2.251,.927,.39,.111,'shadow')
    for j in range(4):m.plate(0,.659+.08*j,-2.323,.889,.034,'zinc')
    for j in range(2):m.plate(0,.414,(-1 if j else 1)*2.383,.49,.136,'enamel')
    m.hull(0,0,1.966,4.532,.819,.366)
    m.hull(0,.79,1.91,2.92,1.167,1.18)
    m.hull(0,-1.185,1.973,1.03,.182,2.165)
    for s in (-1,1):
        m.hull(0,s*2.256,2.063,.226,.217,.377)


def lorry():
    m=Form('flatbed','Cut-side flatbed','fleet',
      'Enough deck for a pair of drain sections. The low sides leave the cargo visible along the road.',-138,17)
    wheels(m,.482,.324,1.021,[-2.341,1.917])
    m.box(0,.433,0,1.596,.476,6.364,'tyre')
    m.box(0,.91,.042,2.364,.209,6.611,'steel')
    m.box(0,1.091,-2.333,2.348,.624,2.098,'cab')
    m.box(0,1.689,-1.559,2.311,1.055,.41,'cab')
    shell(m,-3.371,-1.674,1.174,1.69,1.094,2.846,-3.213,-1.61,'cab','pane',side_x=1.16)
    m.box(0,2.851,-2.282,2.393,.115,2.028,'cab')
    m.box(0,1.354,-3.327,.066,1.465,.118,'red')
    m.box(0,.78,-3.368,1.456,.644,.145,'shadow')
    for y in (.867,1.001,1.135,1.273):m.plate(0,y,-3.455,1.385,.045,'zinc')
    m.box(0,.493,-3.404,2.489,.264,.233,'red')
    for j in range(6):
        x=-1.203+.396*j
        m.flat([(x,.512),(x+.179,.512),(x+.322,.743),(x+.141,.743)],-3.537,'enamel')
    m.box(0,1.124,1.089,2.364,.072,4.529,'wood')
    for x in (-1.092,-.897,-.687,-.438,-.208,.04,.247,.446,.679,.901,1.097):
        m.box(x,1.188,1.087,.18,.029,4.461,'cut')
    m.box(0,1.231,3.304,2.469,.443,.111,'steel')
    m.plate(0,.814,3.383,.465,.155,'yellow')
    for s in (-1,1):
        m.cut([(-3.349,.717),(-3.349,1.52),(-1.295,1.52),(-1.295,.416),(-1.718,.416),(-1.893,.929),
             (-2.724,.929),(-2.941,.717)],.877 if s>0 else -1.175,1.175 if s>0 else -.877,'cab',0)
        m.box(s*.943,.799,-3.371,.39,.386,.171,'steel')
        m.plate(s*.919,.846,-3.479,.275,.237,'bleached')
        m.plate(s*1.097,.852,-3.478,.063,.221,'orange')
        for t in (-.092,0,.092):m.plate(s*.919+t,.832,-3.506,.032,.268,'teal')
        side(m,s,1.181,[(-3.186,1.763),(-3.071,2.72),(-1.86,2.72),(-1.86,1.763)],'glass')
        m.box(s*1.179,1.568,-1.866,.063,.083,.222,'shadow')
        m.rail((s*1.15,2.104,-3.172),(s*1.496,2.056,-3.172),.046,'steel')
        m.box(s*1.486,1.834,-3.18,.176,.404,.106,'tyre')
        m.box(s*.939,.466,.064,.399,.464,1.804,'steel')
        m.box(s*1.178,1.203,1.097,.107,.441,4.517,'steel')
        m.box(s*1.183,1.617,1.097,.151,.065,4.567,'lip')
        m.box(s*.823,.824,3.351,.398,.164,.091,'red')
        for z in (-1.094,.429,1.793,3.24):
            m.box(s*1.232,1.04,z,.071,.649,.108,'rust')
            m.box(s*1.268,1.087,z,.076,.122,.157,'metal')
    m.hull(0,0,1.596,6.364,.476,.433)
    m.hull(0,.042,2.364,6.611,.307,.91)
    m.hull(0,-2.333,2.348,2.098,.998,.717)
    m.hull(0,-1.559,2.311,.41,1.055,1.689)
    m.hull(0,-2.282,2.393,2.028,.135,2.831)
    m.hull(0,-3.404,2.489,.233,.264,.493)
    for s in (-1,1):m.hull(s*.939,.064,.399,1.804,.464,.466)
    m.hull(0,3.314,2.427,.137,.468,1.199)
    for s in (-1,1):m.hull(s*1.173,1.08,.131,4.454,.481,1.2)
    m.info['deck']=1.219


def fleet():
    saloon()
    van()
    lorry()
