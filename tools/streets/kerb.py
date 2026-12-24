"""Things carried down the gutter. The road pieces share its ground plane."""
from math import cos, sin, tau
from form import Form


def disk(m,x,z,h,r,c,n=9):
    m.face([(x+cos(tau*j/n)*r,h,z-sin(tau*j/n)*r) for j in range(n)],c)


def sack(m,x,z,y,r,h,lean):
    # Folded film, asymmetric shoulders and a neck pulled towards the tie.
    last=None
    for i,(rise,size) in enumerate([(0,.71),(.137,.97),(.51,1),(.83,.58),(.92,.15),(1,.32)]):
        ring=[]
        for j in range(8):
            a=tau*(j+i*.081)/8
            v=r*size*(1.02 if j%3 else .86)
            u=y+rise*h
            if i in (2,3,5):u+=.041*h*((j*5+i)%3-1)
            ring.append((x+lean*rise+cos(a)*v,u,z-sin(a)*v*.93))
        if not i:m.face(ring[::-1],'ink')
        if last:
            for j in range(8):
                c=['tyre','tread','shadow','tyre','tread','shadow','tyre','ink'][(i+j)%8]
                m.face([last[j-1],last[j],ring[j],ring[j-1]],c)
        last=ring
    m.face(ring,'shadow')
    a=x+lean*.91
    m.rod((a,y+.881*h,z),(a,y+.943*h,z),r*.237,'orange',5)
    with m.part('trim'):
        m.rail((a,y+.91*h,z+.036),(a+.13,y+.786*h,z+r*.5),.023,'amber')
        m.rail((a,y+.912*h,z+.029),(a+.09,y+.768*h,z+r*.55),.019,'orange')


def kerb():
    m=Form('hydrant','Brine hydrant','kerb','The fire service switched to tidal water. Salt has locked the brass caps solid.',-34,11)
    m.sleeve([(0,.292,''),(.113,.275,'stone'),(.113,.213,'dust'),(.183,.213,'raw'),
              (.183,.145,'cab'),(.824,.145,'cab'),(.824,.203,'raw'),(.889,.203,'red'),
              (.889,.149,'salmon'),(.984,.149,'red'),(1.023,.076,'cab'),
              (1.023,.063,'rust'),(1.069,.063,'cab')],10,lambda y,a,b:(a,y,-b))
    disk(m,0,0,1.069,.063,'plum',10)
    for s in (-1,1):
        p=lambda u:(s*u,.602,u*.58)
        m.rod(p(.078),p(.19),.107,'red',8)
        m.rod(p(.19),p(.261),.098,'bronze',8,.087)
        m.rod(p(.261),p(.298),.043,'amber',6)
        with m.part('trim'):
            m.chain([p(.28),(s*.24,.421,.198),(s*.19,.407,.144),(s*.171,.522,.094)],.012,'raw',4)
            for k in (-1,1):
                m.rod((s*.125,.889,k*.12),(s*.125,.922,k*.12),.026,'metal',5)
    m.hull(0,0,.41,.345,1.045)
    m=Form('gully','Iron scupper','kerb','Only the old roads had a drain on both sides. The rest empty into the warehouses.',23,49)
    m.box(0,-.063,0,1.188,.079,.478,'cast','stone')
    m.face([(-.512,.032,-.173),(-.512,.032,.173),(.512,.032,.173),(.512,.032,-.173)],'steel')
    for i in range(11):
        x=(i-5)*.089
        m.face([(x+a,.048,b) for a,b in [(-.029,-.12),(-.029,.12),(.029,.12),(.029,-.12)]],'ink')
    m=Form('access-plate','Isolation cover','kerb','Paint dots mark the dead sections of the line. Someone has filled in the last one.',-33,53)
    m.sleeve([(-.061,.523,''),(.017,.496,'cast'),(.017,.434,'stone'),(.032,.428,'shadow')],
             16,lambda y,a,b:(a,y,-b))
    disk(m,0,0,.032,.428,'tread',16)
    for i in range(14):
        a=i*tau/14
        disk(m,.338*cos(a),-.338*sin(a),.048,.032,'pink' if i%7 else 'metal',6)
    m.box(0,.032,0,.617,.032,.126,'dust','bronze')
    for j in range(-2,3):
        x=j*.114
        m.face([(x+a,.08,b) for a,b in [(-.063,-.059),(.006,.059),(.063,.059),(-.006,-.059)]],'shadow')
    m=Form('dustcart-bin','Split lid bin','kerb','A municipal bin with one jammed lid. Rain has left a dark tide mark on the paint.',-32,14)
    for s in (-1,1):
        for t in (-1,1):
            m.rod((s*.654,.116,t*.326),(s*.752,.116,t*.326),.119,'tyre',7)
            m.box(s*.692,.123,t*.326,.069,.166,.067,'stone')
    m.cut([(-.824,.242),(.824,.242),(.936,1.259),(-.936,1.259)],-.487,.487,'fuel',edge='teal')
    m.box(0,1.234,0,1.911,.099,1.046,'tide','marine')
    m.box(0,1.325,0,1.827,.041,.934,'ink')
    m.box(0,.353,.49,1.603,.077,.044,'teal')
    m.box(0,.851,.493,1.814,.051,.053,'river')
    # Split lids. One door is wedged up on a swollen bag.
    for s in (-1,1):
        lift=.432 if s==1 else -.061
        m.cut([(-.488,1.449),(.513,1.449+lift),(.513,1.502+lift),(-.488,1.502)],
              s*.469-.457,s*.469+.457,'rust',0,edge='raw')
        for i in (-1,0,1):
            x=.47*s+i*.301
            m.rail((x,1.494,-.469),(x,1.494+lift,.497),.044,'cut')
        m.rod((s*.982,1.41,-.45),(s*.808,1.41,-.45),.074,'steel',6)
        m.rail((s*.941,1.098,-.271),(s*.941,1.098,.306),.059,'metal')
        m.plate(s*.793,1.249,.527,.169,.066,'salmon')
    sack(m,.485,.302,1.305,.298,.431,-.051)
    with m.part('trim'):
        for i in range(6):
            x=-.694+i*.238
            m.flat([(x,1.228),(x+.043,1.228),(x+.019,1.202-i%3*.083)],.492,'rust')
    m.info['cover']=True
    m.hull(0,0,1.808,.978,1.456)
    m=Form('sacks','Thursday collection','kerb','The lorry still does a round on Thursdays. Nobody remembers seeing a driver.',22,16)
    m.info['cover']=True
    sack(m,0,-.236,0,.408,.921,.09)
    sack(m,-.311,.227,0,.341,.604,-.038)
    sack(m,.311,.254,0,.312,.521,.09)
    m.hull(0,-.237,.657,.527,.811,0,1)
    m.hull(0,.261,1.044,.366,.484,0,1)
    m=Form('handbills','Cancelled show','kerb','Tickets for a benefit gig on the quay. A small print of the cranes has bled through the final notice.',-24,49)
    def sheet(x,z,a,y,w,h,col,design):
        def pt(u,v,r=0):return (x+u*cos(a)-v*sin(a),y+r,z+v*cos(a)+u*sin(a))
        def square(u,v,r,b,c):
            m.face([pt(u+i,v+j,.016) for i,j in [(0,0),(0,b),(r,b),(r,0)]],c)
        m.face([pt(-w,-h),pt(-w,h),pt(w-.047,h),pt(w,h-.063),pt(w,-h)],col)
        if design:
            for j in range(-2,3):
                square(j*.049-.022,0,.042,.031+.017*((j*9+5)%4),'shadow')
            square(-w+.044,-.139,.195,.051,'shadow')
            square(-w+.044,-.072,.097,.023,'red')
    sheet(-.301,-.134,.17,.016,.174,.212,'pink',True)
    sheet(.329,-.035,.53,.016,.161,.222,'river',True)
    sheet(-.039,.002,-.27,.048,.164,.223,'dust',True)
    sheet(-.442,.188,.21,.016,.071,.038,'cast',False)
    sheet(.083,-.322,.491,.016,.093,.058,'enamel',False)
    sheet(.521,-.209,-.93,.016,.058,.092,'base',False)
    m.rod((-.35,.052,.391),(-.264,.052,.261),.057,'cab',6,.044)
    m.rod((-.27,.052,.273),(-.295,.052,.311),.058,'dust',6)
    m.box(.287,.001,.304,.105,.052,.132,'enamel')
    m.box(.287,.044,.326,.105,.023,.094,'red')
