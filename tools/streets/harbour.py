"""Vessels, fenders and tide marks. The waterline is zero."""
from math import sin,cos,tau
from form import Form


def plating(m, ribs, levels, floor, deck):
    # Ribs are positions along the keel, half-beams and the rise to the bow.
    rings=[]
    for fraction,w,y,c in levels:
        right=[(a*w,y+s,v*fraction) for v,a,s in ribs]
        ring=right+[(-x,y,z) for x,y,z in reversed(right)]
        if rings:
            last=rings[-1]
            for j,p in enumerate(ring):
                x,_,z=p
                m.face([last[j-1],last[j],p,ring[j-1]],c,(x+ring[j-1][0],0,z+ring[j-1][2]))
        rings.append(ring)
    m.face(rings[0],floor,(0,-1,0))
    m.face(rings[-1],deck,(0,1,0))
    return rings[-1]


def trawler():
    m=Form('trawler','Night trawler','harbour',
        'The net is still wound tight. A port light burns over the wheelhouse. The hull screens one bank from the other.',-50,12)
    ribs=[(-6.31,1.92,0),(-5.87,2.19,0),(-3.62,2.42,0),(2.69,2.43,.04),(4.75,1.93,.32),(6.03,1.12,.64),(6.83,.189,.79)]
    edge=plating(m,ribs,[(.845,.684,-.643,None),(.93,.858,.532,'red'),
                         (.97,.973,1.266,'marine'),(1,1,2.143,'tide'),(1,1,2.231,'metal')],'rust','base')
    m.hull(0,-.611,4.591,11.096,2.167)
    m.hull(0,5.52,2.536,1.29,2.526)
    m.hull(0,6.407,.831,.76,2.788)
    for j,p in enumerate(edge):
        q=edge[j-1]
        a,b=[(x,y+.412,z) for x,y,z in (p,q)]
        m.rod(a,b,.052,'steel',5,cap=False)
        m.rod(p,a,.057,'zinc',5,cap=False)
        if abs(p[2]-q[2])>2:
            m.rod([(u+v)*.5 for u,v in zip(p,q)],[(u+v)*.5 for u,v in zip(a,b)],.05,'steel',4,cap=False)
    m.box(0,2.223,.031,3.416,1.639,6.143,'enamel')
    m.hull(0,.018,3.384,6.098,1.624,2.23)
    m.cut([(-.813,3.841),(3.081,3.841),(3.59,5.202),(-.813,5.202)],-1.79,1.79,'bleached',0,'enamel')
    m.hull(0,1.293,3.491,4.13,1.46,3.834)
    m.box(0,5.197,1.321,3.885,.258,4.785,'cab')
    m.box(0,5.45,1.321,3.926,.064,4.805,'enamel')
    for x in (-1.105,0,1.105):
        m.face([(x+s*.489,y,3.104+(y-3.841)*.374) for s,y in
                [(-1,4.018),(1,4.018),(1,5.078),(-1,5.078)]],'pane',(0,0,1))
        m.plate(x,4.083,-.834,.942,.807,'glass')
    for s in (-1,1):
        for z in (.234,1.521,2.71):
            m.face([(1.811*s,y,z+u) for u,y in [(-.429,4.061),(.429,4.061),(.429,5.02),(-.429,5.02)]],
                   'glass' if z<2 else 'pane',(s,0,0))
        for z in (-2.38,-1.205,-.042):
            m.box(s*1.72,2.846,z,.058,.601,.62,'pane')
        m.box(s*1.741,2.294,2.017,.109,.15,2.02,'cab')
        # Alternating sectors of the life ring, outboard of the saloon.
        for j in range(12):
            def ring(k):
                return (s*1.816,3.24+.464*sin(tau*k/12),1.623+.464*cos(tau*k/12))
            m.rod(ring(j),ring(j+1),.118,'bleached' if j%3 else 'cab',5,cap=False)
        for z,w in [(-4.74,2.27),(-.586,2.416),(3.137,2.34)]:
            m.rod((s*w,2.23,z),(s*(w+.1),1.82,z),.066,'metal',5,cap=False)
            m.sleeve([(-.111,.377,None),(-.13,.563,'ink'),(-.076,.65,'tyre'),(.133,.648,'tyre'),
                      (.21,.556,'tread'),(.21,.379,'tyre'),(-.111,.377,'ink')],9,
                     lambda u,v,w0:(s*(w+.114+u),1.306+v,z+w0),s<0)
        # Aft trawl frame.
        for z in (-5.84,-3.469):
            m.rail((s*1.573,2.171,z),(s*1.342,5.586,-4.658),.226,'steel')
        m.rod((s*1.27,3.929,-4.661),(s*1.119,3.929,-4.661),.726,'rust',9)
        m.rod((0,7.675,.671),(s*1.304,5.531,-4.577),.03,'shadow',4,cap=False)
    m.rail((-1.577,5.547,-4.656),(1.577,5.547,-4.656),.288,'marine')
    m.rod((-1.357,3.929,-4.661),(1.357,3.929,-4.661),.552,'metal',12)
    for x in (-.88,-.63,-.37,-.16,.09,.3,.53,.74,.966):
        m.rod((x-.06,3.929,-4.661),(x+.056,3.929,-4.661),.579,'base',8,cap=False)
    m.chain([(-.753,3.86,-1.76),(-.753,5.83,-1.76),(-.753,6.182,-2.227)],.231,'steel',7)
    m.rod((0,5.481,1.219),(0,8.697,.478),.181,'bleached',6,.099)
    m.rail((-1.66,8.12,.611),(1.66,8.12,.611),.113,'steel')
    for s in (-1,1):
        m.rod((1.389*s,8.091,.611),(1.389*s,8.412,.611),.104,'led' if s<0 else 'glow',6)
    m.rod((0,5.795,2.746),(0,5.795,3.746),.381,'steel',9)
    m.rod((0,5.795,3.745),(0,5.795,3.793),.306,'glow',9)
    m.info['light']=[0,5.795,3.915,2]


def harbour():
    trawler()
    m=Form('dinghy','Unclaimed tender','harbour','One thwart bears a second coat of paint. Both oars are gone.',-41,24)
    ribs=[(-1.861,.409,.029),(-1.351,.702,0),(-.59,.822,0),(.577,.799,0),(1.381,.546,.083),(1.931,.118,.136)]
    plating(m,ribs,[(.8,.57,-.093,None),(.97,.926,.403,'tide'),(1,1,.536,'bleached'),(1,1,.639,'cab'),
                    (.96,.883,.639,'salmon'),(.85,.66,.127,'marine')],'bark','wood')
    for z in [-.739,.629]:
        m.box(0,.403,z,1.314,.074,.339,'enamel')
    m.hull(0,-.048,1.38,3.017,.613)
    m=Form('pile','Rope-bound dolphin','harbour','Three greenheart piles bound above the tide line. One split cap stands clear of the others.',31,18)
    for x,z,h in [(-.381,.211,2.127),(.394,.206,2.386),(0,-.414,2.823)]:
        m.rod((x,-.439,z),(x,h,z),.382,'teal',8,.367)
        m.rod((x,h-.029,z),(x,h+.025,z),.365,'cut',8)
        m.rod((x,-.11,z),(x,.451,z),.392,'fir',8,cap=False)
        m.hull(x,z,.658,.664,h)
    for i in range(4):
        y=.882+.106*i
        for j in range(7):
            def p(t):return (.821*cos(t*tau/7),y+.049*sin(t*tau/7+i),.811*sin(t*tau/7))
            m.rod(p(j),p(j+1),.074,'metal' if i%2 else 'enamel',5,cap=False)
    m=Form('bitt','Double mooring bitt','harbour','The white crown is for night landings. The harbour side has worn down to bare iron.',-31,19)
    m.box(0,0,0,1.337,.195,.72,'marine')
    for s in [-1,1]:
        x=s*.334
        m.rod((x,.181,0),(x,.671,0),.162,'steel',8)
        m.rod((x,.669,0),(x,.768,0),.217,'bleached',8,.184)
        for t in [-1,1]:
            m.rod((s*.531,.194,t*.246),(s*.531,.263,t*.246),.061,'zinc',6)
    m.box(0,.221,0,.66,.151,.154,'marine')
    m.hull(0,0,1.143,.559,.671)
    m=Form('channel-light','Lead buoy','harbour','A green navigation lamp in a battery cage. The white stripe faces the deep channel.',-29,13)
    for a,b,r,t,c in [(-.219,.295,.57,.748,'red'),(.296,.62,.747,.747,'cab'),(.619,.91,.747,.469,'salmon'),
                      (.899,.979,.52,.52,'rust'),(.97,1.554,.084,.084,'steel'),(1.512,1.597,.34,.34,'red'),
                      (1.59,2.057,.197,.197,'glow'),(2.051,2.149,.286,.274,'cab')]:
        m.rod((0,a,0),(0,b,0),r,c,10,t)
    for x in [-1,1]:
        for z in [-1,1]:
            m.rail((x*.332,.949,z*.332),(x*.21,1.517,z*.21),.057,'metal')
            m.rail((x*.21,1.528,z*.21),(x*.17,2.111,z*.17),.038,'steel')
    m.plate(0,.29,.726,.187,.332,'bleached')
    m.info['light']=[0,1.84,0,2]
    m.hull(0,0,1.25,1.27,.909)
    m=Form('landing','Pier bay','harbour','A closed landing stage. The far posts belong to the next bay, so the deck can be extended in either direction.',-35,19)
    # One pair per centre line. Add matching end piles only at the shores.
    m.bay(4.82)
    for s in [-1,1]:
        m.box(0,-.29,s*.9,4.82,.207,.251,'teal')
        m.rod((0,-1.28,s*1.167),(0,.429,s*1.167),.158,'teal',7)
        m.rod((0,.409,s*1.167),(0,.506,s*1.167),.158,'bleached',7)
        m.hull(0,1.167*s,.29,.312,.453)
        for i in [-1,1]:
            m.rail((0,-.971,s*.942),(1.193*i,-.204,s*.942),.124,'wood')
    for j in range(16):
        m.box((j-7.5)*4.82/16,-.102,0,.279,.162,2.073,'cut' if j%4==1 else 'base')
