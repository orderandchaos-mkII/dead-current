"""Temporary roadworks and improvised cover. Full drums wear a pale band."""
from math import cos, sin, tau
from form import Form
from kerb import disk


def drum(m,x,z,full,paint='marine',n=12):
    # Crimped lips and two rolled hoops. Buckle one side below the label.
    rings=[(0,.281,'steel'),(.036,.3,'steel'),(.056,.285,paint),
           (.246,.286,paint),(.274,.302,'rust'),(.304,.286,paint),
           (.448,.281,paint),(.534,.286,'enamel' if full else paint),
           (.581,.302,'steel'),(.619,.286,'zinc'),(.844,.286,paint),
           (.865,.302,'steel'),(.902,.302,'rust'),(.902,.273,'lip')]
    last=None
    for i,(y,r,c) in enumerate(rings):
        rim=[]
        for j in range(n):
            a=tau*j/n
            dent=.061 if not full and i in (6,7,10) and j in (n-1,n-2) else 0
            rim.append((x+(r-dent)*cos(a),y-.011*dent,z-(r-dent)*sin(a)))
        if last:
            for j in range(n):
                tone='rust' if i in (3,7,10) and j==n-3 else c
                m.face([last[j-1],last[j],rim[j],rim[j-1]],tone)
        else:m.face(rim[::-1],'tyre')
        last=rim
    m.face(last,'cast' if full else 'steel')
    if full:
        for s in (-1,1):
            m.rod((x+s*.119,.893,z-.064),(x+s*.104,1.121+s*.039,z-.066),.023,'rust',5)
            m.rail((x+s*.119,.988,z-.053),(x+s*.111,1.013,z+.026),.019,'steel')
        for k in range(7):
            a=k*tau/7
            disk(m,x+.191*cos(a),z+.194*sin(a),.917,.03,'stone',5)
        m.hull(x,z,.548,.548,.898)
    else:
        m.rod((x-.144,.901,z),(x-.144,.936,z),.054,'rust',8)
        disk(m,x-.144,z,.948,.04,'tyre',8)
        for s in (-1,1):
            m.hull(x,z+.259*s,.536,.044,.894,0,1)
            m.hull(x+s*.259,z,.044,.484,.894,0,1)


def drums():
    for full in (False,True):
        m=Form('filled-drum' if full else 'tin-drum',
               'Concrete bollard drum' if full else 'Dented steel drum','works',
               'A concrete core with two short bars left proud.' if full else
               'A rusted thin-walled drum with its plug removed. Shots can pass through.',42,24)
        m.info['cover']=True
        drum(m,0,0,full,'orange' if full else 'marine')


def iron_screen():
    m=Form('drum-screen','Drum and tin screen','boundaries',
           'A sheet torn off a shutter between two filled drums. Hard at either end, thin in the middle.',27,16)
    m.info['cover']=True
    for s in (-1,1):
        drum(m,.987*s,-.151,True,'fuel' if s<0 else 'red',10)
        m.box(.974*s,.063,.166,.102,1.194,.103,'wood')
        m.rail((.987*s,.136,-.423),(.973*s,1.079,.154),.067,'rust')
    for y in (.293,.883):
        m.box(0,y,.171,2.452,.101,.091,'wood',edge='cut')
    # Fold the metal instead of drawing vertical lines on a board.
    for i in range(16):
        x=-1.136+i*.142
        h=1.124+.057*sin(i*8)+(.083 if i>10 else 0)
        low=.143+.046*sin(i*3)
        line=[(x,.246),(x+.038,.29),(x+.101,.29),(x+.142,.246)]
        for j in range(3):
            a,z=line[j]
            b,w=line[j+1]
            m.face([(a,low,z),(b,low,w),(b,h,w),(a,h,z)],'rust' if (i+j)%8==0 else
                   ['steel','zinc','light'][j],(0,0,1))
            if j==1:
                for y in (.342,.914):m.plate((a+b)*.5,y,.31,.03,.032,'metal')
    m.hull(0,.249,2.277,.089,1.046,.139,1)
    for s in (-1,1):
        m.hull(.974*s,.166,.101,.103,1.184,.061)
        m.box(1.172*s,.512,.195,.139,.188,.149,'rust')
    m.rail((-.855,.119,.354),(.829,1.129,.354),.109,'wood')
    m.plate(-.367,.729,.344,.571,.191,'enamel')
    for j in range(3):
        x=-.654+.161*j
        m.flat([(x,.74),(x+.086,.74),(x+.182,.912),(x+.095,.912)],.367,'cab')


def trestle():
    m=Form('trestle','Trestle and door','boundaries',
           'A salvaged door bolted across a pair of work stands. Leave a clear sightline over the latch.',-32,20)
    m.info['cover']=True
    for s in (-1,1):
        x=.676*s
        for z in (-.346,.346):
            m.rail((x,.017,z),(x,.999,-z*.128),.09,'wood')
        m.box(x,.206,0,.069,.093,.671,'cut')
        m.box(x,.874,0,.21,.178,.123,'orange')
        m.hull(x,0,.111,.588,.858,0,1)
    m.box(0,.175,.326,2.073,.794,.108,'base',edge='wood')
    for x,w in [(-.779,.243),(-.236,.639),(.495,.654)]:
        for y in (.298,.603):
            m.box(x,y,.391,w,.242,.05,'cut',edge='bark')
            m.plate(x,y+.027,.432,w-.069,.181,'wood')
    for s in (-1,1):
        m.box(.674*s,.107,.364,.07,.914,.163,'zinc')
        m.rod((s*.674,.496,.444),(s*.674,.496,.485),.039,'steel',6)
    m.rod((.188,.876,.418),(.188,.876,.527),.042,'metal',6)
    m.rail((.188,.876,.503),(.188,.703,.503),.046,'lip')
    m.hull(0,.336,2.052,.123,.797,.171,1)


def sleeper_wall():
    m=Form('pinned-sleepers','Pinned sleepers','boundaries',
           'Ballast timbers dropped between two pairs of cut rails. The upper timber is missing a corner.',-27,19)
    m.info['cover']=True
    for j in range(5):
        w=2.482-j*.066
        y=.025+j*.212
        m.box(.054*sin(j*11),y,.013*sin(j*7),w,.202,.316,['wood','raw','bark'][j%3],edge='cut')
        for x in (-.45,.389):
            m.plate(x,y+.075,.189,.094,.046,'tyre')
        if j!=2:m.plate(-.19,y+.039,.187,.47-j*.073,.023,'rust')
    for s in (-1,1):
        for t in (-1,1):
            m.box(s*.823,0,.241*t,.097,1.247,.107,'rust',edge='steel')
            m.box(s*.823,1.192,.241*t,.126,.089,.139,'metal')
        m.box(s*.819,0,0,.174,.136,.998,'steel')
        m.rail((s*.815,.065,.483),(s*.823,.732,.236),.06,'steel')
    m.hull(0,0,2.294,.341,1.066)


def barriers():
    iron_screen()
    trestle()
    sleeper_wall()

def girder_stack():
    m=Form('iron-beams','Chocked I-beams','works',
           'Two lifts of bridge steel still in the lifting bands. The holes mark the splice end.',42,19)
    m.info['cover']=True
    for s in (-1,1):
        m.box(1.33*s,0,0,.161,.138,1.411,'wood',edge='cut')
        m.box(1.33*s,.534,0,.168,.098,1.342,'wood',edge='cut')
    for k in range(2):
        for j in range(3):
            z=(j-1)*.435
            y=.138+k*.494
            a=-2.011+.201*sin(j*7+k)
            b=2.11+.156*cos(j*5+k)
            c=['rust','steel','marine'][(j+k)%3]
            # One concave profile preserves all four return flanges.
            m.cut([(z+u,y+v) for u,v in [(-.191,0),(.191,0),(.191,.051),(.022,.051),
                   (.022,.348),(.191,.348),(.191,.395),(-.191,.395),(-.191,.348),
                   (-.022,.348),(-.022,.051),(-.191,.051)]],a,b,c,0,'steel' if j%2 else c)
            for end in (a+.172,b-.172):
                for h in (.122,.24):
                    for s in (-1,1):
                        m.plate(end,y+h,z+s*.034,.051,.059,'ink')
    for x in (-1.189,1.162):
        for s in (-1,1):
            m.box(x,.125,.644*s,.077,.931,.03,'orange')
        m.box(x,1.041,0,.083,.022,1.307,'amber')
        m.box(x,.541,.662,.114,.141,.041,'steel')
    m.hull(0,0,4.027,1.18,.397,.138)
    m.hull(0,0,4.084,1.182,.397,.632)

    m=Form('precast-beams','Cracked precast girders','works',
           'Two precast bearers with a third on top. A missing end exposes the reinforcing bars.',-49,17)
    m.info['cover']=True
    for s in (-1,1):m.box(1.014*s,0,0,.198,.129,1.344,'wood',edge='cut')
    for k,(z,y,end) in enumerate([(-.311,.129,1.753),(.311,.129,2.109),(.029,.695,1.303)]):
        start=-2.066+.128*k
        m.cut([(start,y),(end-.102,y),(end,y+.165),(end-.061,y+.309),(end+.133,y+.517),
               (end-.413,y+.564),(start,y+.565)],z-.271,z+.271,'stone',edge='cast')
        for x in (start+.446,end-.564):
            for t in (-1,1):
                m.plate(x,y+.215,z+.289*t,.129,.096,'basalt')
                m.plate(x,y+.231,z+.303*t,.093,.061,'cavity')
        for u,v in [(.091,.151),(.19,.384),(-.117,.168)]:
            m.rod((end-.125,y+v,z+u),(end+.231+v*.36,y+v-.084,z+u),.02,'rust',5)
        m.flat([(end-.569,y+.558),(end-.528,y+.558),(end-.337,y+.401),(end-.488,y+.307),
                (end-.256,y+.102),(end-.543,y+.309),(end-.406,y+.416)],z+.301,'basalt')
        m.plate(start+.185,y+.338,z+.292,.201,.084,'yellow')
        m.hull((start+end)*.5,z,end-start,.54,.562,y)


def gabion():
    m=Form('gabion','Ballast cage','works',
           'A welded cage filled with broken stone, wired shut at the top. For washouts and rail cuttings.',34,17)
    m.info['cover']=True
    # Double-layer rock core. A few larger faces bulge through the grid.
    m.box(0,.035,0,1.496,1.186,.676,'cavity')
    for j in range(5):
        n=6-j%2
        for i in range(n):
            a=1.52/n
            x=-.76+a*(i+.5)
            y=.13+.239*j
            for s in (-1,1):
                k=i*11+j*31+s
                c=['stone','basalt','zinc','cast','base','basalt'][k%6]
                points=[(x+a*r,y+t+.024*sin(k+q)) for q,(r,t) in enumerate([
                    (-.53,-.066),(-.14,-.129),(.495,-.102),(.52,.051),(.093,.126),(-.46,.09)])]
                m.cut(points,*sorted([.321*s,(.382+.02*sin(k*7))*s]),c,edge='basalt')
    for s in (-1,1):
        for x in (-.802,.802):
            m.box(x,0,.404*s,.054,1.299,.05,'tread',edge='steel')
        for i in range(10):
            m.box(-.81+i*.18,.022,.416*s,.018,1.257,.017,'steel')
        for j in range(4):
            m.box(.811*s,.015,-.319+j*.21,.019,1.252,.018,'steel')
        m.rail((-.795*s,0,.426*s),(.795*s,1.277,.426*s),.022,'rust')
    for j in range(8):
        y=.02+.177*j
        w=.045 if j%7==0 else .017
        for s in (-1,1):
            m.box(0,y,.412*s,1.661,w,w,'steel')
            m.box(.819*s,y,0,w,w,.846,'steel')
    for j in range(6):
        m.box(-.68+j*.27,1.221,.061*cos(j),.278,.047+.024*cos(j),.608,'stone' if j%2 else 'basalt')
        m.box(-.69+j*.274,1.298,0,.019,.016,.83,'tread')
    m.hull(0,0,1.617,.811,1.25)
