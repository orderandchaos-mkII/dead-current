"""Bonded freight and loose loads. Only the separate gameplay cases open."""
from math import sin
from form import Form, Mount
from fleet import side


def pallet(m,x,z):
    for u in (-.509,0,.509):
        m.box(x+u,.01,z,.121,.112,.934,'wood',edge='cut')
    for j in range(6):
        m.box(x,.122,z-.396+.158*j,1.187,.049,.132,'cut',edge='wood')


def carton(m,x,y,z,w,h,d,c,mark):
    # Backing board, folded seam, tape and different dispatch slips.
    m.box(x,y,z,w,h,d,c,edge='metal' if c=='cut' else 'enamel')
    m.box(x,y+h-.008,z,.069,.017,d+.019,'base')
    for s in (-1,1):
        m.plate(x,y+h-.132,z+s*(d*.5+.014),.069,.132,'base')
        m.plate(x+.168*w,y+.189*h,z+s*(d*.5+.017),.196,.115,'tyrechalk')
        m.plate(x+.148*w,y+.229*h,z+s*(d*.5+.032),.106,.023,mark)
    for s in (-1,1):
        side(m,s,.5*w+s*x,[(z-.091,y+h*.591),(z-.091,y+h*.691),
                            (z+.089,y+h*.691),(z+.089,y+h*.591)],'raw')


def boxes():
    m=Form('carton-load','Strapped cartons','freight',
           'Greaseboard boxes for an electrical shop. The thin stack conceals movement.',31,22)
    m.info['cover']=True
    pallet(m,0,0)
    for k in range(3):
        for i in range(2):
            for j in range(2):
                x=(-.276,.276)[i]+.009*sin(k+j)
                z=(-.217,.217)[j]
                carton(m,x,.171+.374*k,z,.529,.376,.414,['cut','base','metal'][(k*7+i+j)%3],
                       'red' if k%2 else 'fuel')
    for s in (-1,1):
        for t in (-1,1):
            m.box(s*.284,.112,t*.467,.039,1.207,.025,'marine')
        m.box(s*.284,1.295,0,.042,.026,.944,'blue')
    # Two thin skins stand in for folded card. A solid box the depth of
    # a pallet would stop a shot just as effectively as a concrete barrier.
    for s in (-1,1):
        m.hull(0,s*.411,1.099,.074,1.274,0,1)
        m.hull(s*.514,0,.07,.774,1.274,0,1)
    m.hull(0,0,.992,.907,.152)

    m=Form('machine-crate','Long machine crate','freight',
           'An oily transmission in a timber shell. Paddle battens and a stencil distinguish it from searchable cases.',-34,21)
    m.info['cover']=True
    for x in (-.932,0,.932):m.box(x,0,0,.153,.145,1.116,'wood',edge='cut')
    m.box(0,.145,0,2.439,1.029,.998,'bark')
    for s in (-1,1):
        for j in range(6):
            m.box(0,.159+.168*j,s*.514,2.408,.159,.074,'cut' if j%3 else 'wood',edge='wood')
        for x in (-1.127,.021,1.122):m.box(x,.144,s*.583,.122,1.072,.083,'wood',edge='cut')
        for j in (0,1):
            x=-1.127+j*1.131
            m.rail((x,.21,s*.579),(x+1.103,1.168,s*.579),.124,'wood')
        for z in (-.419,.419):m.box(s*1.238,.146,z,.075,1.048,.118,'wood',edge='cut')
        m.plate(-.622,.899,s*.651,.496,.231,'enamel')
        for j in range(4):m.plate(-.798+j*.081,.937,s*.673,.047,.131,'raw')
        m.flat([(.572,.363),(.768,.368),(.768,.436),(.846,.436),(.663,.601),
                (.49,.436),(.571,.436)],s*.648,'tyre')
    for j in range(5):
        m.box(0,1.172,-.421+.211*j,2.498,.066,.198,'cut',edge='wood')
    for s in (-1,1):
        for t in (-1,1):m.box(s*.998,.138,t*.623,.068,1.116,.027,'steel')
        m.box(s*.998,1.243,0,.072,.035,1.271,'zinc')
    m.hull(0,0,2.469,1.151,1.23)


def passage(unload):
    m=Form('freight-unload' if unload else 'freight-through',
           'Half-unloaded container' if unload else 'Through container','freight',
           'A pallet of relay boxes left in the doorway.' if unload else
           'Both sets of doors stripped off. The two corner posts frame a clear route to the other end.',-36,14)
    m.info['cover']=True
    paint='orange' if unload else 'fuel'
    lip='rust' if unload else 'tide'
    # A sunk sill and a flush steel floor. No waist-high collision slab
    # across the opening. The first crossbeam starts above a player's head.
    m.box(0,.014,0,2.401,.028,6.063,'steel',edge='rust')
    m.box(0,2.448,0,2.408,.132,6.092,lip,edge=paint)
    m.hull(0,0,2.406,6.081,.128,2.443)
    for j in range(10):
        m.box(0,2.581,-2.611+.584*j,2.178,.032,.097,paint)
        m.box(0,2.392,-2.614+.584*j,2.178,.061,.074,'steel')
    for s in (-1,1):
        m.box(1.129*s,.051,0,.079,2.366,5.862,paint)
        for y in (.038,2.339):
            m.box(s*1.149,y,0,.146,.122,5.88,lip)
        for t in (-1,1):
            z=t*2.961
            m.box(1.151*s,0,z,.129,2.546,.169,lip)
            for y in (0,2.404):
                m.box(1.132*s,y,z,.184,.178,.191,'steel')
                m.plate(1.132*s,y+.049,t*3.074,.091,.076,'ink')
            m.hull(s*1.151,z,.13,.175,2.553)
        # Corrugations and the diagonal bonded freight stripe follow
        # each change of plane, including the returns in the metal.
        for j in range(22):
            z=-2.872+.261*j
            line=[(1.169,z),(1.215,z+.032),(1.215,z+.185),(1.169,z+.222)]
            for k in range(3):
                x,a=line[k]
                u,b=line[k+1]
                m.face([(s*x,.167,a),(s*u,.167,b),(s*u,2.349,b),(s*x,2.349,a)],
                       [lip,paint,'steel'][k],(s,0,0))
                m.face([(s*(q+.017),1.085-.205*v+h,v) for q,v,h in
                        [(x,a,0),(u,b,0),(u,b,.346),(x,a,.346)]],'enamel',(s,0,0))
            if j%3==1:m.box(1.092*s,.159,z,.077,2.189,.076,'teal' if not unload else 'red')
        m.hull(s*1.136,0,.119,5.857,2.398,0,1)
        m.box(0,2.299,s*2.991,2.187,.163,.136,paint)
        m.hull(0,s*2.991,2.191,.169,.165,2.292)
        for u in (-.932,.934):m.plate(u,2.323,s*3.073,.218,.113,'yellow')
        for j in range(4):m.plate(-.747+.111*j,2.35,s*3.075,.058,.063,'tyrechalk')
    if unload:
        m.box(0,.042,-2.977,2.219,2.312,.127,paint,edge='steel')
        m.hull(0,-2.977,2.222,.127,2.344,0,1)
        m.box(-.546,.042,3.021,1.06,2.239,.099,'rust')
        for y in (.171,.728,1.286,1.838):m.plate(-.546,y,3.089,.965,.41,'orange')
        for x in (-.892,-.196):
            m.rod((x,.127,3.148),(x,2.228,3.148),.035,'zinc',6)
            m.box(x-.081,.946,3.194,.289,.056,.083,'steel')
        m.hull(-.546,3.021,1.077,.109,2.261,0,1)
        pallet(m,.336,3.717)
        for i in (-1,1):
            carton(m,.336+i*.277,.181,3.791,.535,.503,.641,'metal','fuel')
        carton(m,.201,.703,3.789,.564,.366,.542,'cut','cab')
        m.hull(.336,3.709,1.141,.83,.68,0,1)
        m.hull(.201,3.791,.564,.542,.373,.68,1)
        for x in (.128,.596):
            m.cut([(2.822,.039),(2.807,.086),(3.316,.203),(3.372,.135)],x-.161,x+.161,'wood',0,'cut')


def bonded_stack():
    m=Form('freight-stack','Customs cut-through','freight',
           'Two ground loads carry a third across the gap. The centre passage opens onto both service lanes.',24,12)
    m.info['cover']=True
    # Broad faces and painted ribs keep the entire assembly under one prop budget.
    def closed(q,tone,frame):
        q.box(0,.021,0,2.334,2.495,5.929,frame,edge=tone)
        for s in (-1,1):
            for z in (-2.948,2.948):
                q.box(1.127*s,0,z,.169,2.542,.178,frame)
                for y in (.014,2.376):
                    q.box(1.128*s,y,z,.191,.153,.195,'steel')
            for y in (.054,2.335):
                q.box(1.17*s,y,0,.083,.133,5.813,frame)
            for j in range(21):
                z=-2.856+j*.272
                side(q,s,1.186,[(z,.206),(z,2.338),(z+.053,2.338),(z+.053,.206)],frame)
                side(q,s,1.201,[(z+.065,1.86-.174*j*.272),(z+.265,1.824-.174*j*.272),
                                (z+.265,1.486-.174*j*.272),(z+.065,1.522-.174*j*.272)],'frost')
            q.box(0,2.386,2.961*s,2.159,.138,.104,tone)
            for x in (-.536,.536):
                q.plate(x,.152,2.982*s,1.017,2.135,tone)
                for k in range(4):q.plate(x,.251+k*.473,3.002*s,.917,.331,frame)
                q.box(x,.161,3.027*s,.052,2.211,.052,'zinc')
                q.box(x+.103,.933,3.071*s,.248,.069,.069,'steel')
            q.plate(.691,2.394,3.035*s,.418,.117,'amber')
        q.hull(0,0,2.384,6.014,2.532)
    closed(Mount(m,-2.452,0,-.121,0),'fuel','teal')
    closed(Mount(m,2.452,0,.274,2),'cab','rust')
    for x in (-2.89,2.943):m.box(x,2.51,.264,.242,.049,2.407,'wood')
    closed(Mount(m,.037,2.541,.264,1),'marine','steel')


def cargo():
    boxes()
    passage(False)
    passage(True)
    bonded_stack()
