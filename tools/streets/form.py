"""Street prop drawing tools. All model dimensions are in metres.
Local authoring axes are right, up and front. In Blender the front faces -Y.
"""
import math
from contextlib import contextmanager
from mathutils import Vector
from math import sin, cos, tau

# sRGB albedo like the original district props. Only lamp tubes emit light.
inks = dict(
    ink='101427', shadow='1b2434', tyre='252738', tread='333648', steel='435367',
    zinc='738294', lip='abacaa', glass='223745', pane='375462', light='547481',
    leafglass='477971', fuel='176160', tide='228783', marine='335977', teal='153b49',
    red='94374b', salmon='da655d', cab='b54049', plum='712745', pink='f52e72',
    orange='cd642c', amber='f7ae42', yellow='e3a441', bleached='f3daba', enamel='ddbb97',
    metal='b99b7f', base='82746d', tyrechalk='ebe1bd', jade='61c79b', glow='7fffc3',
    led='ff417c', rust='874733', raw='553632', bark='473639', wood='92543d',
    cut='c48554', brick='b85d3b', basalt='52535a', stone='87878b', cast='b4a494',
    dust='cfbda5', cavity='383844', moss='36605a', sage='699873', fir='1c4148',
    spruce='2c5964', pine='47786f', reed='b09051', grass='728558', bud='b2c573',
    blue='396687', river='6c9090', gold='ffce69', bronze='976239', frost='99aba5')
sections=['body','trim','boot','lid','leaf','shoot','live']
registry={}


class Form:
    """Assemble editable coloured faces with a footprint and optional hinge."""
    def __init__(self, ident, title, group, note, yaw=30, pitch=16):
        if ident in registry:
            raise ValueError('Repeated street prop id '+ident)
        self.ident=ident
        self.info=dict(title=title,group=group,note=note,view=[yaw,pitch],boxes=[])
        self.points=[]
        self.lookup={}
        self.polys=[]
        self.band='body'
        registry[ident]=self

    @contextmanager
    def part(self, part):
        old=self.band
        self.band=part
        yield
        self.band=old

    def hull(self, x, z, w, d, h, y=0, sheet=0):
        self.info['boxes'].append([x,z,w,d,h,y,sheet])

    def port(self,name,pos,direction):
        self.info.setdefault('ports',[]).append(dict(name=name,position=pos,direction=direction))

    def bay(self,span,post=None):
        self.info.update(span=span,post=post)
        for sign in (-1,1):
            self.port('left' if sign<0 else 'right',(sign*span/2,0,0),(sign,0,0))

    def drain(self,start,end,rise=1.173,suffix=''):
        self.port('in'+suffix,(0,rise,start),(0,0,-1))
        self.port('out'+suffix,(0,rise,end),(0,0,1))

    def put(self, p):
        pt=tuple(round(v,5) for v in p)
        if pt not in self.lookup:
            self.lookup[pt]=len(self.points)
            self.points.append(pt)
        return self.lookup[pt]

    def face(self, points, color, outward=None):
        if color is None:
            return
        if color not in inks:
            raise ValueError(color)
        poly=list(dict.fromkeys(self.put(p) for p in points))
        if len(poly)<3:
            return
        if outward is not None:
            a,b,c=[Vector(self.points[j]) for j in poly[:3]]
            if (b-a).cross(c-a).dot(Vector(outward))<0:
                poly.reverse()
        self.polys.append((poly,color,sections.index(self.band)))

    def cut(self, pts, back, front, c, axis=2, edge=None, rear=None):
        """Extrude a profile. Axis X uses (z,y), Y uses (x,z), Z uses (x,y)."""
        assert back<front
        def xyz(v):
            if axis==0:return [(v,y,x) for x,y in pts]
            if axis==1:return [(x,v,y) for x,y in pts]
            return [(x,y,v) for x,y in pts]
        a,b=xyz(back),xyz(front)
        normal=[0,0,1] if axis==2 else [int(axis==0),int(axis==1),0]
        # Polygon may have a reflex first corner. Compute orientation by area.
        area=sum(p[0]*q[1]-q[0]*p[1] for p,q in zip(pts,pts[1:]+pts[:1]))
        if (area<0)==(axis==2):
            a.reverse()
            b.reverse()
        self.face(b,c)
        self.face(a[::-1],rear or c)
        for i,p in enumerate(a):
            self.face([a[i-1],p,b[i],b[i-1]],edge or c)

    def box(self,x,y,z,w,h,d,c,edge=None):
        self.cut([(x-w/2,y),(x+w/2,y),(x+w/2,y+h),(x-w/2,y+h)],z-d/2,z+d/2,c,edge=edge)

    def plate(self,x,y,z,w,h,c):
        self.face([(x-w/2,y,z),(x+w/2,y,z),(x+w/2,y+h,z),(x-w/2,y+h,z)],c)

    def flat(self,pts,z,c):
        self.face([(x,y,z) for x,y in pts],c,(0,0,1))

    def rod(self,a,b,r,c,n=5,r2=None,cap=True):
        a,b=Vector(a),Vector(b)
        axis=(b-a).normalized()
        side=axis.cross(Vector((0,1,0) if abs(axis.y)<.97 else (1,0,0))).normalized()
        up=axis.cross(side)
        ring=[side*cos((i+.5)*tau/n)+up*sin((i+.5)*tau/n) for i in range(n)]
        p=[a+v*r for v in ring]
        q=[b+v*(r if r2 is None else r2) for v in ring]
        if cap:
            self.face(p[::-1],c)
            self.face(q,c)
        for i in range(n):
            self.face([p[i-1],p[i],q[i],q[i-1]],c)

    def rail(self,a,b,w,c):
        self.rod(a,b,w*.707107,c,4)

    def chain(self,pts,r,c,n=5):
        for k in range(1,len(pts)):
            self.rod(pts[k-1],pts[k],r,c,n,cap=False)

    def sleeve(self,profile,n,transform,inner=False):
        """Surface of revolution. Each ring is (axial position, radius, colour)."""
        def ring(v,r):
            return [transform(v,r*cos(tau*j/n),r*sin(tau*j/n)) for j in range(n)]
        a=ring(*profile[0][:2])
        for i in range(1,len(profile)):
            v,r,c=profile[i]
            b=ring(v,r)
            for j in range(n):
                q=[a[j-1],a[j],b[j],b[j-1]]
                self.face(q[::-1] if inner else q,c)
            a=b


class Mount(Form):
    """A translated quarter-turn for both visible geometry and collision."""
    def __init__(self,parent,x,y,z,quarter):
        self.parent=parent
        self.origin=(x,y,z)
        self.c,self.s=[(1,0),(0,1),(-1,0),(0,-1)][quarter]

    def turn(self,p):
        x,y,z=p
        return (self.c*x+self.s*z,y,-self.s*x+self.c*z)

    def point(self,p):
        return tuple(a+b for a,b in zip(self.turn(p),self.origin))

    def face(self,points,color,outward=None):
        self.parent.face([self.point(p) for p in points],color,self.turn(outward) if outward else None)

    def hull(self,x,z,w,d,h,y=0,sheet=0):
        x,y,z=self.point((x,y,z))
        if self.s:w,d=d,w
        self.parent.hull(x,z,w,d,h,y,sheet)
