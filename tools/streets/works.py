"""Flood main, broken works, scuffed rubber and masonry."""
from math import pi, cos, sin, tau
import random
from form import Form


def tyre(m,fn,r=.34,w=.19,n=12,rim=False):
    # Positive axial advance crossed with the angular direction depends
    # on the supplied frame. Keep right-handed frames for all variants.
    rows=[(-.5,.61,None),(-.5,.88,'tyre'),(-.36,1,'tread'),(.36,1,'tyre'),
          (.5,.88,'tread'),(.5,.61,'tyre'),(-.5,.61,'ink')]
    m.sleeve([(z*w,k*r,c) for z,k,c in rows],n,fn)
    if rim:
        m.rod(fn(-w*.479,0,0),fn(w*.479,0,0),r*.63,'metal',n)
        side=fn(w*.58,0,0)
        m.rod(fn(w*.481,0,0),side,r*.389,'steel',n-2,r*.278)
        m.rod(side,fn(w*.649,0,0),r*.197,'lip',6)
        with m.part('trim' if m.band=='body' else m.band):
            for i in range(6):
                t=tau*i/6
                m.face([fn(w*.517,r*.502*cos(t)+u,r*.502*sin(t)+v) for u,v in
                       [(-.021,0),(0,-.026),(.021,0),(0,.026)]],'shadow')


def loose():
    for stacked in [False,True]:
        m=Form('tyre-pile' if stacked else 'tyre','Chalked tyre stack' if stacked else 'Loose tyre','works',
          'The chalked cross marks a rejected casing. Stack beside a stripped axle or a tyre bay.',-28,23)
        count=3 if stacked else 1
        for j in range(count):
            x=.017 if j%2 else 0
            y=.108+.216*j
            tyre(m,lambda a,u,v:(x+u,a+y,-v),.368,.216)
            with m.part('trim'):
                for s in (-1,1):
                    m.flat([(x+t+(.026 if t>0 else -.026),y+v*s) for t,v in
                          [(-.028,-.061),(-.002,-.061),(.028,.061),(.002,.061)]],.369,'dust')
        if stacked:
            def lean(a,u,v):
                return (.564+.927*a-.375*u,.383+.375*a+.927*u,.07+v)
            tyre(m,lean,.368,.216)
        m.hull(.197 if stacked else 0,0,1.09 if stacked else .68,.69,.655 if stacked else .218)


def culverts():
    m=Form('main-bore','Flood main','works',
        'A walk-through pipe with a flat silt bed. The high joint collar and survey paint read above the weeds.',-53,11)
    m.drain(-2.095,2.152)
    # The inside bottom is flush with the local ground plane. Keep the
    # depressed outside of the socket under the fill to bed the pipe.
    m.sleeve([(-2.095,1.165,None),(-2.095,1.323,'cast'),(-2.009,1.379,'dust'),
       (-1.814,1.379,'stone'),(-1.777,1.312,'cast'),(1.772,1.312,'cast'),
       (1.847,1.379,'stone'),(2.107,1.379,'dust'),(2.152,1.326,'cast'),(2.152,1.165,'dust'),
       (2.084,1.146,'stone'),(1.961,1.146,'basalt'),(-2.095,1.165,'cavity')],
       16,lambda a,u,v:(u,1.173+v,a))
    for s in (-1,1):
        m.cut([(-.231,2.436),(-.107,2.641),(.093,2.641),(.234,2.436)],s*1.119-.065,s*1.119+.065,'cast',edge='stone')
        m.rod((0,2.554,s*1.12-.082),(0,2.554,s*1.12+.082),.053,'basalt',7)
        # A paint swipe follows the profile around the barrel.
        with m.part('trim'):
            for j in range(4):
                def arc(i,z):
                    a=i*pi/8
                    return (s*1.334*cos(a),1.173+1.334*sin(a),z-i*.175)
                m.face([arc(j,.474),arc(j,.737),arc(j+1,.737),arc(j+1,.474)],'pink',(s,1,0))
            for z in (-1.36,1.436):
                m.cut([(s*x,y) for x,y in [(.684,.02),(1.127,.02),(1.127,.49),(.965,.463)]],
                    z-.127,z+.127,'wood',edge='cut')
        # Side cheeks and high crown. The centre remains passable.
        m.hull(1.155*s,0,.325,4.225,1.967)
        m.hull(.888*s,0,.27,4.193,.328,1.942)
    m.hull(0,0,1.525,4.24,.405,2.091)
    m=Form('pipe-pair','Chocked drains','works',
        'Two narrow drains secured to timber saddles. The bores are clear for sight and fire.',-51,14)
    for j in range(2):
        y=.628+j*1.209
        m.drain(-1.426,1.422,y,str(j+1))
        m.sleeve([(-1.426,.411,None),(-1.426,.525,'dust'),(-1.363,.571,'cast'),(-1.135,.571,'stone'),
          (-1.118,.529,'stone'),(1.149,.529,'cast'),(1.205,.571,'dust'),(1.398,.571,'cast'),
          (1.422,.536,'stone'),(1.422,.411,'dust'),(1.317,.395,'basalt'),(-1.426,.411,'cavity')],
          12,lambda a,u,v:(u,y+v,a))
        m.hull(0,0,1.099,2.84,.234,0 if not j else y-.628)
        m.hull(0,0,.929,2.84,.178,y+.38)
        for s in (-1,1):
            m.hull(.449*s,0,.165,2.843,.807,y-.395)
            z=s*.898
            m.box(0,y-.625,z,1.24,.108,.241,'wood')
            for t in (-1,1):
                m.cut([(t*x,y+u) for x,u in [(.215,-.525),(.617,-.525),(.617,-.179),(.467,-.179)]],
                     z-.119,z+.119,'cut',edge='wood')


def rebar(m,x,y,z,s,length):
    m.chain([(x,y-.121,z),(x+.06*s,y+length*.79,z+.079),(x+s*length*.36,y+length,z+.08),
        (x+s*length*.7,y+length-.023,z+.13)],.027,'rust',5)


def fragment(m,seed,x,y,z,size,high,c):
    # Convex, irregular chip. Each end tapers independently.
    n=5
    a=seed.random()*tau
    bottom=[]
    top=[]
    for i in range(n):
        t=a+i*tau/n
        u,v=cos(t)*size,sin(t)*size*.79
        bottom.append((x+u,y,z+v))
        top.append((x+u*.71,y+high*(1-.31*seed.random()),z+v*.66+.03))
    for i in range(1,n-1):
        m.face([top[0],top[i+1],top[i]],c)
    for i in range(n):
        m.face([bottom[i],bottom[i-1],top[i-1],top[i]],c)


def collapse():
    seed=random.Random(1986)
    m=Form('viaduct','Viaduct remnant','works',
       'Twin footings outline the old approach. The suspended slab is a landmark and the open bay remains traversable.',-33,12)
    for s in (-1,1):
        x=2.36*s
        h=4.39 if s<0 else 4.05
        m.box(x,0,0,1.076,.365,1.198,'stone')
        m.hull(x,0,1.069,1.187,.38)
        m.cut([(x-.397,.249),(x+.417,.25),(x+.417,h-.194),(x+.149,h+.072),(x-.129,h-.083),
               (x-.392,h+.047)],-.402,.413,'cast',edge='stone')
        m.hull(x,0,.806,.809,h)
        m.box(x,2.971,0,.978,.29,.981,'dust')
        m.hull(x,0,.97,.97,.29,2.971)
        for j in range(3):
            rebar(m,x-.266+.237*j,h-.059,-.273+.152*j,(-1)**j,.41+.59*seed.random())
        for j in range(6):
            fragment(m,seed,x+seed.uniform(-.53,.53),0,.636*seed.choice((-1,1)),.27,.31,seed.choice(('cast','stone','basalt')))
    m.box(0,3.253,0,4.121,.674,.819,'cast',edge='stone')
    m.hull(0,0,4.099,.817,.674,3.253)
    for face in (-1,1):
        m.plate(-2.351,.986,face*.436,.771,.86,'shadow')
        for j in range(3):
            x=-2.736+j*.252
            m.flat([(x,.996),(x+.143,.996),(x+.266,1.819),(x+.126,1.819)],face*.46,'amber')
    m.cut([(-.294,-.516),(.067,-1.413),(.509,-1.303),(.851,-1.766),(2.609,-1.559),
        (3.119,-1.411),(2.912,-.823),(3.496,-.318),(3.157,.141),(3.223,1.165),(2.144,1.601),
        (1.702,1.234),(.904,1.423),(.277,.931),(.629,.614),(-.332,.381)],3.928,4.292,'stone',1,'dust')
    m.hull(1.626,0,3.286,2.448,.34,3.938)
    for j in range(5):
        v=-.914+.442*j
        m.chain([(2.719,4.131,v),(3.391,4.182,v),(3.657,4.093,v+.051),(3.717,3.879-j*.068,v+.093)],.03,'rust')

    m=Form('spall','Fractured wall','works',
       'The surviving mint datum is at chest height. The shoulder falls away to a low end for peeking.',-32,15)
    m.info['cover']=True
    heights=[.368,.651,.924,.895,1.161,1.36,1.641,1.964,1.834,2.031]
    edge=[]
    for j in range(len(heights)-1):
        x=-2.025+.45*j
        a,b=heights[j:j+2]
        edge.extend([(x,a),(x+.152,a+.018),(x+.279,(a+b)*.5-.096)])
        m.hull(x+.225,0,.45,.504,(a+b)/2)
        if j>3:
            for side in (-1,1):m.plate(x+.225,.935,.282*side,.45,.186,'jade')
        if j in (2,4,6,7,8):rebar(m,x+.116,a,.085,(-1)**j,.318+j*.039)
        fragment(m,seed,x,0,.298+seed.random()*.186,.246,.312,'stone' if j%2 else 'cast')
    m.cut([(-2.025,0),*edge,(2.025,heights[-1]),(2.025,0)],-.248,.261,'cast',edge='stone')
    m=Form('rubble','Brick and clinker','works',
       'A broken footing smothered in red brick and snapped steel. Keep the lee side low.',-26,17)
    m.info['cover']=True
    for ring,n in [(1,12),(.55,6),(0,2)]:
        for j in range(n):
            t=j*tau/n
            x=ring*cos(t)*1.07
            z=ring*sin(t)*.769
            fragment(m,seed,x,0,z,seed.uniform(.298,.624),1.267-ring*seed.uniform(.529,1.147),seed.choice(('dust','cast','stone','basalt','brick')))
    for j in range(8):
        a=j*tau/8
        x=1.352*cos(a)
        z=1.021*sin(a)
        m.box(x,0,z,.292,.138,.153,'brick')
    for x,z,s in [(-.928,.019,1),(.303,.166,-1),(.848,-.043,-1)]:rebar(m,x,.476,z,s,.781)
    m.hull(0,0,1.532,1.359,.814)
    m.hull(0,0,2.518,1.359,.252)


def works():
    culverts()
    collapse()
    loose()
