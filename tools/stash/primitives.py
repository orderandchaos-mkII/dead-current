"""Small enamel, cloth and metal details shared across the Blender stash shelf."""
from math import sin,cos,tau,pi
import bmesh
from mathutils import Matrix,Vector
from supplies import COLORS,slots,Model,X,Y,Z

COLORS.update({
    'charcoal':'353449','aubergine':'4a2944','clay':'a85736','tan':'c89662','sand':'e5c989',
    'linen':'eee1c4','olive':'747143','moss':'505635','canvas':'a38f55','khaki':'c3ac69',
    'orange':'f86b1b','fire':'ffb327','poppy':'f7343f','blood':'a42039','brick':'701f33',
    'indigo':'323952','denim':'435977','steel':'778da0','chrome':'bad0da','iceblue':'48bafd',
    'pine':'235c51','jade':'289262','turquoise':'1fbead','cobalt':'4056ac','plum':'6e3a78',
    'orchid':'c36cd4','aqua':'39eee7','ruby':'fc2967','brass':'bf8737','patina':'5b997d',
    'mud':'655034','chalk':'fff2d9','pitch':'181a27'
})
slots[:]=list(COLORS)

class Ink(Model):
    def done(self,eye=(-.46,-1,.37),roll=.0):
        return self.finish(),eye,roll

    def poly(self,key,points,y,depth=.016):
        # Extrude an irregular front silhouette in a plane parallel to XZ.
        rings=[]
        for delta in (-depth/2,depth/2):
            ring=[self.bm.verts.new((x,y+delta,z)) for x,z in points]
            self.bm.faces.new(ring).material_index=slots.index(key)
            rings.append(ring)
        a,b=rings
        for i in range(len(a)):
            self.bm.faces.new((a[i-1],a[i],b[i],b[i-1])).material_index=slots.index(key)

    def tilted(self,key,pos,size,angle=0,edge=0,axis='Y'):
        old=set(self.bm.verts)
        self.box(key,(0,0,0),size,edge)
        xf=Matrix.Translation(pos) @ Matrix.Rotation(angle,4,axis)
        for v in self.bm.verts:
            if v not in old:
                v.co=xf@v.co

    def oval(self,key,pos,radius,level=2):
        xf=Matrix.Translation(pos) @ Matrix.Diagonal((*radius,1))
        verts=bmesh.ops.create_icosphere(self.bm,subdivisions=level,radius=1,matrix=xf)['verts']
        for v in verts:
            for f in v.link_faces:
                f.material_index=slots.index(key)

    def arc(self,key,pos,rx,rz,thick,start=0,stop=tau,n=24,axis='Y'):
        # A pinched cord. Also used for rolls, loops and halo rings.
        a,b,guide=(X,Z,Y) if axis=='Y' else (X,Y,Z) if axis=='Z' else (Y,Z,X)
        pts=[Vector(pos)+a*(rx*cos(start+i*(stop-start)/n))+b*(rz*sin(start+i*(stop-start)/n)) for i in range(n+1)]
        self.brush(key,pts,thick,guide)

    def ring(self,key,x,y,z,r,thick,axis='Y',n=18):
        self.arc(key,(x,y,z),r,r,thick,n=n,axis=axis)

    def pin(self,x,y,z,r=.022,key='chrome'):
        self.disk('pitch',(x,y,z),r*1.28,.015,Y,8)
        self.disk(key,(x,y-.01,z),r,.012,Y,8)

    def cross(self,x,y,z,size,key='chalk'):
        self.box(key,(x,y,z),(size,.018,size*.36),.005)
        self.box(key,(x,y,z),(size*.36,.018,size),.005)

    def stitch(self,x1,x2,y,z,count):
        step=(x2-x1)/count
        for i in range(count):
            self.box('linen',(x1+(i+.5)*step,y,z),(step*.56,.012,.011))

    def clasp(self,x,y,z,scale=1,colour='brass'):
        self.box('pitch',(x,y,z),(.133*scale,.056,.113*scale),.012)
        self.box(colour,(x,y-.022,z),(.116*scale,.032,.091*scale),.011)
        self.box('mud',(x,y-.041,z),(.073*scale,.014,.049*scale))
        self.box('linen',(x,y-.043,z),(.102*scale,.014,.012*scale))

    def pouch(self,x,y,z,w,h,cloth='olive',flap='canvas',strap='mud'):
        self.box('ink',(x,y+.026,z),(w+.022,.168,h+.024),.04)
        self.box(cloth,(x,y,z),(w,.156,h),.036)
        self.box(flap,(x,y-.039,z+h*.26),(w*.99,.116,h*.46),.026)
        self.stitch(x-w*.36,x+w*.36,y-.099,z+.07*h,5)
        self.box(strap,(x,y-.099,z+.11*h),(.055,.026,.62*h),.006)
        self.pin(x,y-.118,z-.034*h,.017,'gold')
        self.tilted('mud',(x+w*.26,y-.08,z-h*.29),(.065,.01,.012),.44)

    def hazard(self,x,y,z,width,h,n=3):
        self.box('gold',(x,y,z),(width,.019,h),.005)
        step=width/(n+.25)
        for i in range(n):
            a=x-.5*width+step*i
            self.poly('pitch',[(a,z-h*.5),(a+.44*step,z-h*.5),
                 (a+step,z+h*.5),(a+.56*step,z+h*.5)],y-.012,.01)

