"""Parametric props in a one-unit design box. X right, Y up, +Z front.
The assembler expands to metres *before* a lid swings about its real hinge.
"""
from math import cos, sin, pi, radians
from mathutils import Vector, Matrix

ink='111427'
night='21233f'
slate='384665'
steel='69819c'
cream='f4ddaf'
snow='ffefce'
tan='b78756'
brass='eeab36'
rose='f82c76'
mint='7af9bf'
teal='166779'
blue='23465d'
rust='d45c30'
red='fa5449'
felt='39324e'
black='0b0d1c'

def colour(c):
    return tuple(bytes.fromhex(c)) if isinstance(c,str) else c

def tint(c,f):
    return tuple(max(0,min(255,round(v*f))) for v in colour(c))

def outline(x,y,z,w,d,r):
    a,b=w/2,d/2
    r=min(a*.96,b*.96,r)
    return [(x+s,y,z+t) for s,t in
        ((-a+r,b),(a-r,b),(a,b-r),(a,-b+r),(a-r,-b),(-a+r,-b),(-a,-b+r),(-a,b-r))]

def arc(x,y,z,w,d,n):
    return [(x+sin(2*pi*i/n)*w/2,y,z+cos(2*pi*i/n)*d/2) for i in range(n)]

class Shape:
    def __init__(self,size,opened):
        self.size=Vector(size)
        self.opened=opened
        self.faces=[]
    def point(self,v):
        return Vector((v[0]*self.size.x,v[1]*self.size.y,v[2]*self.size.z))
    def face(self,points,c,mat=13,uv=None):
        a=[self.point(p) for p in points]
        for i in range(1,len(a)-1):
            if (a[i]-a[0]).cross(a[i+1]-a[0]).length_squared>1e-17:
                self.faces.append(([a[0],a[i],a[i+1]],colour(c),mat,
                                   (uv[0],uv[i],uv[i+1]) if uv else ((0,0),)*3))
    def join(self,bottom,top,c):
        for i in range(len(bottom)):
            self.face((bottom[i-1],bottom[i],top[i],top[i-1]),c)
    def stack(self,rows,c,end=True):
        if end:self.face(rows[0][::-1],c)
        for i,(a,b) in enumerate(zip(rows,rows[1:])):
            self.join(a,b,tint(c,.68 if i==0 and len(rows)>2 else 1.11 if i+2==len(rows) and i else 1))
        if end:self.face(rows[-1],c)
    def box(self,x,y,z,w,h,d,c,r=0,b=0):
        def row(Y,s):
            return outline(x,Y,z,w-s*2,d-s*2,r)
        b=min(b,h*.46,d*.35,w*.35)
        self.stack([row(y,b),row(y+b,0),row(y+h-b,0),row(y+h,b)] if b else [row(y,0),row(y+h,0)],c)
    def disc(self,x,y,z,w,h,d,c,n=12):
        self.stack([arc(x,y,z,w,d,n),arc(x,y+h,z,w,d,n)],c)
    def pipe(self,a,b,r,c,n=6):
        # Tiny hinges and switches fit in a handful of pixels in a raid.
        n=min(n,5 if r<.033 else 8 if r<.097 else 12)
        a,b=self.point(a),self.point(b)
        axis=(b-a).normalized()
        u=axis.orthogonal().normalized()*r*self.size.x
        v=axis.cross(u)
        offsets=[u*cos(2*pi*i/n)+v*sin(2*pi*i/n) for i in range(n)]
        def at(p):
            return [tuple((p[k]+q[k])/self.size[k] for k in range(3)) for q in offsets]
        self.stack([at(a),at(b)],c)
    def swing(self,start,pivot,angle=98,axis='X'):
        if not self.opened:return
        p=self.point(pivot)
        xf=Matrix.Rotation(radians(-angle),3,axis)
        for vertices,_,_,_ in self.faces[start:]:
            for i,v in enumerate(vertices):
                vertices[i]=p+xf@(v-p)
    def tray(self,y,lip,c,w=1,d=1,r=.046,wall=.041,z=0):
        outer=outline(0,lip,z,w,d,r)
        inner=outline(0,lip,z,w-2*wall,d-2*wall,r*.86)
        bottom=outline(0,y,z,w-.015,d-.015,r*.9)
        self.face(bottom[::-1],ink)
        self.join(bottom,outer,c)
        self.join(outer,inner,tint(c,1.17))
        if self.opened:
            base=outline(0,y+.049,z,w-2*wall-.025,d-2*wall-.025,r)
            self.join(inner,base,tint(c,.36))
            self.face(base,night)
    def seal(self,y,w=1,d=1,r=.047,c=ink,h=.032):
        # A searched case needs an open gasket. A capped box here hides
        # the lined tray and dividers even when the lid is fully raised.
        if not self.opened:
            self.box(0,y-.014,0,w,h,d,c,r)
            return
        base=outline(0,y-.014,0,w,d,r)
        top=outline(0,y-.014+h,0,w,d,r)
        inner=outline(0,y-.014+h,0,w-.134,d-.134,r*.79)
        self.join(base,top,c)
        self.join(top,inner,c)
        self.join(inner,outline(0,y-.021,0,w-.134,d-.134,r*.79),c)
    def clasp(self,x,y,c=brass,z=.506,w=.095,h=.203):
        b=self.box
        b(x,y-h*.54,z,w*1.15,h*1.08,.048,ink)
        b(x,y-h*.46,z+.014,w,h*.92,.047,c,.009)
        b(x,y+.004,z+.041,w*.65,h*.14,.009,night)
        if self.opened:
            b(x,y-.094,z+.07,w*.77,.044,.076,brass)
    def handle(self,y,z=.0,c=ink,rise=.125,w=.34):
        b=self.box
        for s in [-1,1]:
            x=s*w/2
            b(x,y,z,.089,.039,.169,ink,.023)
            b(x,y+.018,z,.044,rise,.084,c)
        b(0,y+rise,z,w+.045,.045,.086,c,.021)
    def bail(self,y,z,c=cream,w=.31,r=.017):
        for x in [-w/2,w/2]:
            self.pipe((x,y,z),(x,y,z+.078),r,c)
        self.pipe((-w/2,y,z+.078),(w/2,y,z+.078),r,c)
    def feet(self,y=.081):
        for x in [-.374,.374]:
            for z in [-.34,.34]:self.box(x,0,z,.128,y,.145,night)
    def stripe(self,x,y,w,z,h,dx,c):
        self.face([(x,y,z),(x+w,y,z),(x+w+dx,y+h,z),(x+dx,y+h,z)],c)
    def emblem(self,y,x=0,w=.25):
        self.face([(x-w/2,y,.235),(x+w/2,y,.235),(x,y,-.175)],mint)
        self.face([(x-w*.313,y+.003,.184),(x+w*.313,y+.003,.184),(x,y+.003,-.075)],night)
    def label(self,x,y,z=.503,w=.245,h=.112,c=cream):
        self.box(x,y,z,w,h,.014,ink)
        self.box(x,y+h*.13,z+.008,w*.91,h*.74,.012,c,.004)
        for i in range(3):
            self.box(x-w*(.295-i*.126),y+h*.27,z+.018,.009,h*.44,.004,slate)
    def scuff(self,x,y,z=.503,dx=.062,dy=.098,c=night):
        for i,k in enumerate((.6,1,.8,.37)):
            a=x+i*.021
            self.face(((a,y,z),(a+.007,y,z),(a+dx*k,y+dy*k,z)),c)

def transport(m,pool):
    b=m.box
    pod=pool=='Pod'
    long=pool=='WeaponCrate'
    split=.5 if pod else .62
    base=cream if pod else '1b304e' if long else blue
    r=.097 if pod else .059
    m.feet(.097)
    b(0,.055,0,.975,.067,.98,ink,r)
    m.tray(.105,split,base,w=.961,d=.963,r=r)
    m.seal(split,.998,1,r)
    start=len(m.faces)
    b(0,split+.006,0,1,.966-split,.993,base,r,.036)
    if long:
        for x in (-.27,0,.27):
            b(x,.951,0,.056,.049,.869,slate,.019,.006)
        b(0,.961,0,.227,.043,.564,night,.039)
    if pod:
        for x in [-.412,.412]:
            b(x,.868,0,.084,.125,.84,snow,.036,.024)
    stripes=[(-.166,.318)] if pod else [(.286,.041),(.358,.041)] if long else [(-.42,.126)]
    for x,w in stripes:
        dx=.132 if not long else .061
        m.face([(x,.974,.449),(x+w,.974,.449),(x+w+dx,.974,-.446),(x+dx,.974,-.446)],rose)
        m.stripe(x-.019,split,.998*w,.5,.43 if pod else .324,.019,rose)
    m.emblem(1.008 if long else .978,w=.137 if long else .26)
    if m.opened:
        b(0,split-.007,0,.908,.032,.902,ink,r)
        b(0,split-.013,0,.826,.027,.776,slate,r)
        for x in (-.29,.29):
            b(x,split-.02,0,.039,.042,.812,night,.014)
        m.emblem(split-.027,w=.128 if long else .193)
    m.swing(start,(0,split,-.469),101)
    if not pod:
        for x in [-.431,.431]:
            b(x,.082,0,.096,.125,.962,night,.037)
    for x,w in stripes:m.stripe(x-.019,.122,w,.489,split-.132,.002,rose)
    if pod:
        for x in [.164,.233,.302,.371]:
            m.stripe(x-.046,.173,.039,.488,.182,.053,ink)
    if m.opened:
        for x in (-.227,.168):
            b(x,.146,0,.022,.211,.80,slate,.004)
    for x in ((-.35,-.119,.119,.35) if long else (-.295,.295)):
        m.clasp(x,split-.14 if m.opened else split-.013,cream,w=.046 if long else .097)
    if not long:m.bail(.39 if not pod else .311,.49)

def cargo(m):
    b=m.box
    m.feet(.102)
    m.tray(.08,.826,'296975',w=.959,d=.96,r=.029)
    for x in [-.444,.444]:
        b(x,.088,0,.058,.098,1,ink,.012)
    for x in [-.241,.241]:
        b(x,.087,0,.089,.739,.981,brass,.006)
        b(x,.556,.495,.112,.115,.039,night,.013)
        b(x,.586,.52,.098,.062,.023,tan,.008)
    b(-.076,.41,.488,.219,.103,.01,rose)
    m.pipe((.103,.469,.483),(.103,.469,.496),.046,mint,14)
    m.seal(.816)
    start=len(m.faces)
    b(0,.817,0,1,.134,1,cream,.035,.006)
    b(0,.949,0,.904,.033,.916,teal,.041)
    for x in [-.24,.24]:b(x,.82,0,.087,.176,1.004,brass,.007)
    for x in [-.439,.439]:
        for z in [-.425,.425]:
            b(x,.772,z,.129,.228,.168,night,.028,.015)
    if m.opened:
        b(0,.812,0,.889,.059,.902,ink,.021)
        for z in [-.3,0,.3]:b(0,.79,z,.893,.047,.057,steel)
    m.swing(start,(0,.818,-.46),99)
    if m.opened:b(.097,.18,0,.019,.39,.814,slate)

case_styles={
        'Utility':(.599,'d4632c',cream),
        'Medic':(.64,snow,snow),
        'Cooler':(.705,red,snow),
        'Tackle':(.46,'373563','a2dea4'),
        'Suitcase':(.624,'f0a525','ffbd39'),
        'Cash':(.594,'1f6086','38779a'),
        'Produce':(.845,tan,'638e42')
    }

def hinged(m,pool):
    b=m.box
    cut,c,cap=case_styles[pool]
    b(0,0,0,.953,.083,.95,night,.047)
    m.tray(.04,cut,c,w=.966,d=.969,r=.067)
    m.seal(cut)
    if pool=='Medic':
        b(0,.204,.49,.236,.088,.019,teal)
        b(0,.095,.50,.074,.306,.022,teal)
        m.scuff(-.385,.076,.494,.062,.09)
    if pool=='Cooler':
        m.pipe((0,.15,.48),(0,.15,.532),.04,cream,11)
        for x in [-.48,.48]:
            dx=.064 if x>0 else -.064
            for z in [-.273,.273]:
                m.pipe((x,.59,z),(x+dx,.40,z),.022,cream)
            m.pipe((x+dx,.4,-.273),(x+dx,.4,.273),.024,cream)
    if pool=='Suitcase':
        m.bail(.323,.49,tan,.317,.019)
        for x in [-.435,.435]:
            b(x,.011,0,.092,.16,.991,blue,.023,.015)
    if pool=='Cash':
        for x,col in ((.13,rose),(.226,'c8e53b')):m.stripe(x,.062,.096,.496,.514,.13,col)
        m.pipe((0,.315,.487),(0,.315,.54),.071,brass,12)
        m.pipe((0,.336,.541),(0,.336,.557),.018,ink)
        b(0,.241,.559,.026,.101,.007,ink)
    if pool=='Utility':
        b(0,.018,0,.977,.124,.99,blue,.048,.01)
        m.pipe((.218,.431,.49),(.218,.431,.512),.05,night,12)
        m.pipe((.218,.431,.513),(.218,.431,.529),.037,mint,12)
        m.scuff(-.381,.152,.49,.072,.115)
    if pool=='Produce':
        # These are three courses of boards around a hollow crate. Solid
        # slabs seal off the interior even when the lid is raised.
        for y in [.047,.33,.617]:
            m.join(outline(0,y,0,1,.992,.021),outline(0,y+.215,0,1,.992,.021),cream)
            m.scuff(-.426,y+.046,.505,.051,.04,tan)
        m.stripe(-.454,.015,.156,.51,.811,.72,brass)
        m.label(-.194,.396,.524,.301,.169)
        for x in [-.456,.456]:
            for z in [-.458,.458]:b(x,0,z,.084,.826,.094,tan,.008)
    if m.opened:
        if pool in ('Tackle','Medic','Cash'):
            for x in [-.2,.123]:b(x,.089,0,.02,cut-.138,.83,steel)
            b(0,.09,-.09,.861,cut-.14,.023,steel)
        if pool=='Suitcase':
            for x in [-.256,.256]:b(x,.088,0,.039,.046,.86,tan)
    start=len(m.faces)
    top={'Medic':.835,'Tackle':.819,'Cash':.841,'Utility':.9,'Cooler':.873}.get(pool,.995)
    if pool=='Produce':
        for i in range(5):b(0,cut+.006,-.4+i*.2,.991,.144,.193,cap,.01,.009)
    else:
        b(0,cut+.005,0,1,top-cut,.998,cap,.061,.025)
    if pool=='Cooler':
        b(0,.857,0,.88,.072,.87,snow,.062,.021)
        b(0,.926,0,.672,.074,.661,cream,.056,.013)
    if pool=='Tackle':
        for x in (-.261,0,.261):b(x,top,0,.053,.048,.746,'c3f9bb',.023,.012)
        m.handle(top,0,brass,.14)
    if pool=='Medic':
        b(0,cut+.008,0,1.004,.063,1.015,'139588',.044)
        m.handle(top,0,cream)
    if pool=='Utility':
        m.handle(top,0,blue,.065,.47)
        m.stripe(.228,.636,.081,.508,.201,.078,rose)
    if pool=='Suitcase':
        for x in (-.435,.435):b(x,top-.166,0,.101,.188,1.013,blue,.042,.02)
        b(-.106,1.001,-.056,.21,.022,.142,rose,.008)
        m.disc(.154,1.002,.034,.142,.024,.216,mint)
    if pool=='Cash':
        b(0,top-.009,0,.49,.046,.266,night,.032)
        m.handle(top,0,cream,.109)
    if m.opened:
        b(0,cut-.016,0,.846,.045,.826,tint(cap,.62),.047)
        b(0,cut-.022,0,.791,.023,.717,tint(cap,.42),.034)
    m.swing(start,(0,cut,-.464))
    if pool in ('Medic','Suitcase','Utility','Tackle'):
        for x in ((-.303,.303) if pool in ('Medic','Suitcase') else (0,)):
            m.clasp(x,cut-.123 if m.opened else cut,red if pool=='Medic' else rose if pool=='Tackle' else brass,w=.129)

def cabinet(m,pool):
    b=m.box
    safe=pool=='Vault'
    files=pool=='Files'
    c='8c254d' if safe else 'a2799e' if files else '1a7a87'
    m.feet(.096)
    b(0,.061,0,.98,.058,.962,ink,.017)
    b(0,.086,-.44,1,.906,.113,c,.033,.009)
    b(0,.957,0,1,.043,.999,c,.033)
    b(0,.1,0,.993,.044,.994,c,.017)
    for x in [-.46,.46]:b(x,.125,0,.08,.856,.986,c,.02)
    b(0,.135,-.367,.878,.822,.064,ink)
    if files:
        for i in range(2):
            y=.151+.4*i
            z=.499+(i*.52+.156 if m.opened else 0)
            if m.opened:
                m.tray(y+.015,y+.318,slate,.805,.789,.015,.022,z-.435)
                for k in range(3):
                    b(-.015,y+.07,z-.323-k*.088,.663,.19+.019*k,.024,tan if k!=1 else cream)
            b(0,y,z-.055,.848,.389,.08,ink)
            b(0,y+.016,z-.025,.798,.351,.07,red if i else c,.011,.008)
            m.label(0,y+.225,z+.019,.311,.084)
            m.bail(y+.121,z+.013,cream,.196,.018)
        return
    if m.opened:
        for y in ((.175,.548,.845) if safe else (.193,.677,.843)):
            b(0,y,.031,.845,.03,.808,tint(c,.78))
            b(0,y,.433,.847,.012,.031,brass if safe else steel)
        if not safe:
            m.pipe((-.405,.61,.125),(.412,.61,.125),.023,steel)
    start=len(m.faces)
    b(0,.131,.461,.875,.84,.093,ink,.03,.009)
    b(0,.145,.491,.813,.801,.086,c,.021,.009)
    if safe:
        b(0,.776,.541,.357,.084,.015,night)
        b(0,.791,.557,.318,.053,.022,mint)
        for i in range(3):
            a=i*2*pi/3
            m.pipe((0,.484,.615),(.24*sin(a),.484+.2*cos(a),.615),.029,cream)
        m.pipe((0,.484,.527),(0,.484,.626),.104,night,12)
        m.pipe((0,.484,.622),(0,.484,.651),.077,cream,12)
        m.pipe((0,.484,.651),(0,.484,.665),.052,tan,12)
    else:
        m.stripe(-.393,.184,.168,.54,.413,.618,rose)
        m.stripe(-.393,.285,.078,.541,.413,.659,rose)
        for y in [.762,.819,.876]:b(0,y,.54,.39,.021,.023,ink,.01)
        b(-.29,.456,.561,.092,.147,.078,cream,.013)
        b(-.276,.476,.605,.062,.109,.015,brass)
    m.swing(start,(.418,.5,.498),-101,'Y')
    for y in [.273,.742]:b(.446,y,.507,.067,.085,.114,tint(c,1.42),.012)

def service(m):
    b=m.box
    m.tray(0,.38,'52708a',d=.984,r=.022)
    m.seal(.381)
    for j in [0,1]:
        dy=.015*j if m.opened else 0
        dz=-(j+1)*.29 if m.opened else 0
        y=.393+.219*j+dy
        c=rose if not j else steel
        m.tray(y,y+.21,c,.971,.987,.018,z=dz)
        for x in [-.403,.403]:
            m.pipe((x,y+.1,dz+.497),(x,y+.1,dz+.521),.018,brass,8)
        if m.opened:
            b(0,y+.028,dz,.022,.159,.94,ink)
        else:b(0,y+.202,dz,.981,.014,1.0,ink,.014)
        for side in [-1,1]:
            x=side*.497
            for a in [-.164,.336]:
                start=(x,y-.11,a-j*.29*int(m.opened))
                end=(x,y+.107,a-.104+dz)
                m.pipe(start,end,.019,night)
                m.pipe(end,(x+side*.02,end[1],end[2]),.026,brass,8)
    m.handle(.82,-.57 if m.opened else 0,night,.135,.62)
    m.scuff(-.245,.182,.497,.047,.071)

def reels(m):
    b=m.box
    m.feet(.073)
    m.tray(.052,.733,night,w=.971,r=.016)
    for x in [-.457,.457]:
        for z in [-.454,.454]:b(x,.051,z,.056,.723,.078,cream,.013)
    m.seal(.20,1,1.01,.009,cream,.031)
    b(0,.327,.5,.794,.417,.044,ink)
    for x in [-.191,.191]:
        m.pipe((x,.579,.519),(x,.579,.551),.144,'a19689',16)
        for i in range(3):
            a=i*2*pi/3
            u,v=x+sin(a)*.084,.579+cos(a)*.108
            m.pipe((u,v,.549),(u,v,.557),.04,ink,7)
        m.pipe((x,.579,.545),(x,.579,.568),.035,slate,8)
    for i in range(6):
        b((i-2.5)*.111,.279,.515,.084,.068,.061,mint if i<3 else rose)
    for x in [-.281,.281]:m.clasp(x,.177,cream,w=.078,h=.137)
    m.seal(.751)
    start=len(m.faces)
    b(0,.769,0,1,.199,1,steel,.029,.009)
    b(0,.951,0,.871,.044,.862,'803f94',.024,.008)
    for x in [-.44,.44]:
        for z in [-.434,.434]:b(x,.847,z,.13,.153,.144,cream,.019)
    if m.opened:b(0,.746,0,.883,.045,.875,night,.02)
    m.swing(start,(0,.741,-.491),104)
    if m.opened:
        for x in [-.303,-.136,.093,.3]:b(x,.104,0,.024,.541,.927,slate)

def barrel(m):
    # The hoop bands are part of the outer skin. Separate capped discs
    # would put three solid floors across a searched drum.
    def ring(h,d):return arc(0,h,0,d,d,16)
    c='254fa5'
    m.disc(0,0,0,.928,.123,.928,night,16)
    last=ring(.155,.935)
    m.join(ring(.084,.869),last,c)
    for y,h,r,tone in ((.216,.036,.975,'1c357b'),(.419,.103,.957,rose),(.661,.036,.975,'1c357b')):
        m.join(last,ring(y,.935),c)
        m.join(ring(y,.935),ring(y,r),tone)
        m.join(ring(y,r),ring(y+h,r),tone)
        last=ring(y+h,.935)
        m.join(ring(y+h,r),last,tone)
    m.join(last,ring(.793,.935),c)
    m.join(ring(.793,.935),ring(.88,.884),c)
    top=ring(.886,.984)
    inner=ring(.886,.839)
    m.join(ring(.825,.984),top,cream)
    m.join(top,inner,cream)
    if m.opened:
        base=ring(.127,.803)
        m.join(inner,base,night)
        m.face(base,black)
    m.clasp(0,.851,brass,.491,.136,.081)
    start=len(m.faces)
    m.disc(0,.877,0,.984,.11,.984,night,16)
    m.disc(0,.983,0,.83,.017,.83,slate,16)
    for j in range(12):
        a=j*pi/6
        m.box(.476*cos(a),.89,.476*sin(a),.069,.082,.069,ink)
    m.swing(start,(0,.879,-.418),108)

def chapel(m):
    b=m.box
    m.feet()
    m.tray(.048,.61,night,.954,.947,.024)
    b(0,.084,0,.993,.071,.995,brass,.02)
    m.seal(.565,.994,.994,.02,brass,.063)
    for x in [-.365,.365]:
        b(x,.117,0,.052,.48,.969,brass,.012)
        for dx in [-.085,.085]:
            m.pipe((x,.344,.492),(x+dx,.544,.492),.014,brass)
    m.face([(-.236,.349,.485),(-.108,.277,.485),(.104,.277,.485),(.236,.349,.485),(.104,.439,.485),(-.108,.439,.485)],cream)
    m.pipe((0,.367,.48),(0,.367,.505),.066,ink,14)
    m.pipe((.011,.39,.504),(.011,.39,.52),.018,mint,7)
    for i in range(-3,4):
        x=i*.061
        y=.457-i*i*.008
        m.face(((x-.011,y,.489),(x+.013,y,.489),(x*1.21,y+.077,.489)),brass)
    start=len(m.faces)
    def arch(x,offset):
        return [(x,.614+(.362+offset)*sin(pi*i/12),(.458+offset)*cos(pi*i/12)) for i in range(13)]
    def bridge(x,w,bump,c):
        a,b=arch(x-w/2,bump),arch(x+w/2,bump)
        m.face(a[::-1],c)
        m.face(b,c)
        for j in range(12):
            m.face((a[j],b[j],b[j+1],a[j+1]),c)
    bridge(0,.943,0,'292338')
    for x in (-.366,0,.366):bridge(x,.064,.019,brass)
    b(0,.597,0,.973,.05,.961,brass,.027)
    if m.opened:b(0,.587,0,.863,.035,.841,night,.015)
    m.swing(start,(0,.607,-.46),97)
    m.clasp(0,.508 if m.opened else .607,brass,w=.088,h=.151)


def satchel(m):
    b=m.box
    c='827943'
    base=outline(0,0,0,.9,.85,.09)
    top=outline(0,.801,0,.887,.727,.071)
    m.face(base[::-1],night)
    middle=outline(0,.281,0,1,.941,.102)
    m.join(base,middle,c)
    m.join(middle,top,c)
    if m.opened:
        inset=outline(0,.782,0,.846,.677,.072)
        m.join(top,inset,tan)
        m.join(inset,base,night)
        m.face(base,ink)
    for x in [-.229,.229]:
        b(x,.077,.433,.398,.431,.177,c,.067,.026)
        b(x,.387,.46,.396,.151,.146,'625637',.032,.023)
        b(x,.045,.532,.081,.459,.042,rose)
        m.clasp(x,.47,brass,.551,w=.104,h=.103)
    start=len(m.faces)
    b(0,.772,-.034,.943,.216,.853,'968650',.071,.041)
    if not m.opened:
        b(0,.53,.395,.923,.373,.169,c,.049,.029)
    for x in [-.229,.229]:
        b(x,.965,-.021,.086,.035,.841,rose,.009)
        if not m.opened:b(x,.486,.479,.087,.411,.028,rose)
    m.swing(start,(0,.798,-.359),103)

def limp_straps(m,y):
    for s in (1,-1):
        path=[(-.277,y,s*.31),(-.306,y*.57,s*.518),(-.283,.116,s*.532),
              (-.202,.049,s*.64),(.129,.039,s*.685),(.263,.134,s*.558),
              (.297,y*.58,s*.513),(.284,y,s*.316)]
        for a,b in zip(path,path[1:]):
            def edge(p,side):return (p[0]+side*.032,p[1]+side*.035,p[2])
            m.face([edge(a,-1),edge(a,1),edge(b,1),edge(b,-1)],cream)

def duffel(m):
    op=m.opened
    def band(x,s,r=1):
        row=[]
        for i in range(16):
            a=pi*i/8
            y=.45+cos(a)*.422
            z=sin(a)*.486
            if op and cos(a)>.0:y-=.167*cos(a)
            row.append((x,.023+max(0,y*s*r+.012*cos(x*18)*cos(3*a)),z*s*r))
        return row
    ends=[(-.5,.775),(-.455,.96),(-.416,1),(-.257,.98),(-.08,1),(.196,.959),(.362,.996),(.445,.964),(.5,.823)]
    rows=[band(x,s) for x,s in ends]
    for j,(a,b) in enumerate(zip(rows,rows[1:])):
        for i in range(16):
            if op and i in (0,1,14,15) and 1<=j<=6:continue
            m.face([a[i-1],b[i-1],b[i],a[i]],blue if i<7 or i>10 else night)
    m.face(rows[0],night)
    m.face(rows[-1][::-1],blue)
    for x,s in [(-.459,.967),(.459,.967),(-.269,.999),(.269,.999)]:
        w=.041 if abs(x)<.4 else .012
        a,b=band(x-w,s,1.031),band(x+w,s,1.031)
        for i in range(16):
            if op and i in (0,1,14,15) and w>.02:continue
            m.face([a[i-1],b[i-1],b[i],a[i]],cream)
    for x in [-.137,-.031]:
        for i in (3,4,5,6):
            a,b=band(x+(4-i)*.05,1,1.018),band(x+.066+(4-i)*.05,1,1.018)
            m.face([a[i-1],b[i-1],b[i],a[i]],rose)
    if op:
        rim=[row[1] for row in rows[1:-1]]+[row[13] for row in rows[-2:0:-1]]
        lower=[(x*.88,.204,z*.9) for x,y,z in rim]
        m.join(rim,lower,ink)
        m.face(lower,black)
        for i,p in enumerate(rim):m.pipe(rim[i-1],p,.009,cream,5)
        limp_straps(m,.676)
    else:
        for s in [-1,1]:
            m.pipe((-.268,.767,s*.218),(-.102,.957,s*.132),.022,cream)
            m.pipe((.268,.797,s*.218),(.102,.957,s*.132),.022,cream)
            m.pipe((-.102,.957,s*.132),(.102,.957,s*.132),.022,cream)
        m.pipe((-.394,.884,0),(.422,.884,0),.012,ink)
        m.box(.387,.799,.109,.033,.098,.039,mint)

def design(entry,opened):
    pool=entry['pool']
    m=Shape(entry['size'],opened)
    if pool in ('Vault','Locker','Files'):cabinet(m,pool)
    elif pool in ('WeaponCase','WeaponCrate','Pod'):transport(m,pool)
    elif pool=='Freight':cargo(m)
    elif pool=='Service':service(m)
    elif pool=='Recorder':reels(m)
    elif pool=='Reliquary':chapel(m)
    elif pool=='Drum':barrel(m)
    elif pool=='Field':satchel(m)
    elif pool=='Duffel':duffel(m)
    elif pool in ('Utility','Medic','Cooler','Tackle','Suitcase','Cash','Produce'):hinged(m,pool)
    else:raise ValueError(pool)
    return m.faces
