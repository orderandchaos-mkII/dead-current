"""Deterministic orthographic ink lighting from evaluated Blender triangle meshes.
Projection, key, bounce and contour metrics are shared by every mounted piece.
"""
import math
import numpy as np
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

import retopology

def srgb(value):
    return 12.92*value if value<.0031308 else 1.055*value**(1/2.4)-.055

def pigment(name,rgb,lit=False):
    mat=bpy.data.materials.get(name)
    if mat is None:
        mat=bpy.data.materials.new(name)
    mat.diffuse_color=(*[c/3294.6 if c<=10 else ((c/255+.055)/1.055)**2.4 for c in rgb],1)
    mat['dc_glow']=bool(lit)
    return mat

def shift(a,dx,dy):
    return np.roll(a,(dy,dx),axis=(0,1))

def shifted_depth(a,dx,dy):
    z=shift(a,dx,dy)
    if dx>0: z[:,:dx]=-8
    if dx<0: z[:,dx:]=-8
    if dy>0: z[:dy,:]=-8
    if dy<0: z[dy:,:]=-8
    return z

def grow(a,radius):
    out=a.copy()
    for y in range(-radius,radius+1):
        for x in range(-radius,radius+1):
            if (x or y) and x*x+y*y<=radius*radius+1:
                np.maximum(out,shift(a,x,y),out=out)
    return out

def geometry(obj):
    """Read the same evaluated geometry for rendering and incremental edit checks."""
    evaluated=obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh=evaluated.to_mesh()
    try:
        mesh.calc_loop_triangles()
        xf=evaluated.matrix_world
        points=[xf@v.co for v in mesh.vertices]
        faces,slots=[],[]
        for tri,turn in retopology.draw_order(mesh):
            ids=tri.vertices[:]
            faces.append(ids[turn:]+ids[:turn])
            slots.append(tri.material_index)
        if not faces or not mesh.materials or any(m is None for m in mesh.materials) or max(slots)>=len(mesh.materials):
            raise ValueError('Missing faces or materials on '+obj.name)
        inks=[[srgb(max(0,v))*255 for v in m.diffuse_color[:3]] for m in mesh.materials]
        lit=[float(m.get('dc_glow',False)) for m in mesh.materials]
        return points,faces,slots,inks,lit
    finally:
        evaluated.to_mesh_clear()

def signature(geometry,view,roll):
    import hashlib
    points,faces,slots,inks,lit=geometry
    used=sorted(set(slots))
    # Changes to unused palette entries must not invalidate other items.
    h=hashlib.sha256()
    # Hash the triangle stream rather than storage indices or unreferenced points.
    for buffer,fmt in ((np.asarray(points,dtype='<f4')[faces],'<f4'),(slots,'<i4'),
                       ([inks[i] for i in used],'<f4'),([lit[i] for i in used],'<f4'),
                       ([*view,roll],'<f4')):
        h.update(np.asarray(buffer,dtype=fmt).tobytes())
    return h.hexdigest()

def project(sources,view,roll,frame=None):
    eye=Vector(view).normalized()
    up=Vector((0,0,1))-eye*eye.z
    up.normalize()
    right=up.cross(eye)
    c,s=math.cos(roll),math.sin(roll)
    right,up=right*c-up*s,right*s+up*c
    def project_vertex(co):
        return (co.dot(right),co.dot(up),co.dot(eye))
    points,faces,slots,inks,lit=[],[],[],[],[]
    for (verts,tris,indices,palette,glow),offset in sources:
        delta=Vector(offset)
        start,material=len(points),len(inks)
        points.extend(project_vertex(v+delta) for v in verts)
        faces.extend(tuple(start+i for i in t) for t in tris)
        slots.extend(material+i for i in indices)
        inks.extend(palette)
        lit.extend(glow)
    inks,lit=np.array(inks,np.float32),np.array(lit,np.float32)
    if frame is None:
        extent=np.array(points)
        x,y,z=(extent.min(axis=0)+extent.max(axis=0))/2
        span=np.ptp(extent,axis=0)[:2].max()/.921
    else:
        pos,span=frame
        x,y,z=project_vertex(Vector(pos))
    if not (span>0 and math.isfinite(span)):
        raise ValueError('Bad camera span')
    local=[((p[0]-x)/span,(p[1]-y)/span,(p[2]-z)/span) for p in points]
    return BVHTree.FromPolygons(local,faces,all_triangles=True),slots,inks,lit,np.array(local)

def raster(sources,camera,roll,frame,width,height,s):
    """Ray-cast in Blender's mesh BVH, retaining depth through the ink pass."""
    tree,slots,colours,lit,vertices=project(sources,camera,roll,frame)
    w,h=width*s,height*s
    normal=np.zeros((h,w,3),np.float32)
    depth=np.full((h,w),-8,np.float32)
    material=np.zeros((h,w),np.int32)
    y,x=np.indices(depth.shape,dtype=np.float32)
    u=((x+.5-w*.5)/s)
    v=((y+.5-h*.5)/s)
    # Match the paper wobble across all layers using the common camera plane.
    px=(u+.22*np.sin(v*.31+u*.13)+.085*np.cos(v*1.63))/width
    py=-(v+.16*np.cos(u*.48-v*.03)+.092*np.sin(u*.91))/width
    low,high=vertices.min(axis=0),vertices.max(axis=0)
    if low[0]<-.5 or high[0]>.5 or low[1]<-h/(2*w) or high[1]>h/(2*w):
        raise ValueError('Outside camera projection')
    for j in range(max(0,int(h*.5-high[1]*w)-4),min(h,int(h*.5-low[1]*w)+5)):
        for i in range(max(0,int(w*(.5+low[0]))-4),min(w,int(w*(.5+high[0]))+5)):
            pt,n,t,_=tree.ray_cast((px[j,i],py[j,i],8),(0,0,-1))
            if t is not None:
                depth[j,i]=pt.z
                normal[j,i]=n if n.z>=0 else -n
                material[j,i]=slots[t]
    mask=depth>-7
    if not np.any(mask):
        raise ValueError('No visible surface')
    if mask[:2*s,:].any() or mask[-2*s:,:].any() or mask[:,:2*s].any() or mask[:,-2*s:].any():
        raise ValueError('Camera clips silhouette')
    return depth,normal,colours[material],lit[material],material

def lighting(buffers,rig,seed,under=None):
    """Shade an opaque object or bake just its visible layer and contact shadow."""
    depth,n,albedo,emissive,material=buffers
    s=rig['samples_per_axis']
    height,width=depth.shape
    y,x=np.indices(depth.shape,dtype=np.float32)/s
    ink=np.array(rig['ink_colour'],np.float32)
    rng=np.random.default_rng(seed)
    visible=depth>-7
    if under is not None:
        # The far folds of a piece disappear behind the actual host mesh.
        visible &= depth >= under[0]-.00022
        depth=np.where(visible,depth,under[0])
    if not visible.any():
        raise ValueError('Entirely hidden studio layer')
    edge=np.zeros_like(visible)
    ao=np.zeros_like(depth)
    contact=np.zeros_like(depth)
    span=width/s
    for dx,dy in ((1,0),(0,1)):
        z=shift(depth,dx,dy)
        facing=(shift(n,dx,dy)*n).sum(axis=2)
        near=visible & shift(visible,dx,dy)
        edge |= near & ((np.abs(z-depth)>.015)|(facing<.49)|
                        ((shift(material,dx,dy)!=material)&(np.abs(shift(albedo,dx,dy)-albedo).max(axis=2)>39)))
    # Ambient contact fades with distance. A soft upper-left key casts
    # silhouettes onto the base in the very same ortho projection.
    for dx,dy in ((1,0),(-1,0),(0,1),(0,-1),(1,1),(-1,-1),(1,-1),(-1,1)):
        for step,influence in ((2,.028),(5,.017)):
            d=shifted_depth(depth,s*step*dx,s*step*dy)-depth
            ao+=((d>step*.007)&(d<.42))*influence
    key=np.array(rig['key_direction'],np.float32)
    key/=np.linalg.norm(key)
    for step in (1,2,3,5,8,11):
        dx,dy=-round(step*s*key[0]),round(step*s*key[1])
        d=shifted_depth(depth,dx,dy)-depth
        blocking=(d>(step*key[2]+1.05)/span)&(d<.43)
        ao+=blocking*.044
        if under is not None:
            contact+=.081*(blocking&shift(visible,dx,dy))
    light=np.clip(n@key,-1,1)
    light=np.select([light<-.19,light<.08,light<.43,light<.8],[.025,.225,.49,.77],.995).astype(np.float32)
    nx,ny,nz=n[:,:,0],n[:,:,1],n[:,:,2]
    # Posterised warm enamel, blue-green window reflections and a restrained
    # reflected rose from below. Pigment stays recognisable in the shadows.
    fill=np.array(rig['fill_colour'],np.float32)
    direct=np.array(rig['key_colour'],np.float32)
    levels=fill+(direct-fill)*light[...,None]
    levels+=np.array([.115,.09,.105],np.float32)*np.clip(nz,0,1)[...,None]
    levels*=np.clip(1-rig['contact_strength']*ao,.48,1)[...,None]
    levels=np.maximum(levels,emissive[...,None]*rig['emission'])
    base=ink+(albedo-ink)*levels
    rim=np.clip((nx*.87+ny*.31-nz*.5-.13)*1.62,0,1)*rig['rim_strength']
    bounce=np.clip(-ny-.22*nx,0,1)*rig['bounce_strength']
    base+=(245-base)*np.array(rig['rim_colour'],np.float32)*rim[...,None]
    base+=(230-base)*np.array(rig['bounce_colour'],np.float32)*bounce[...,None]
    shine=n@np.array([-.455,.44,.774],np.float32)
    base+=(252-base)*np.where(shine>.955,.56,np.where(shine>.889,.185,0))[...,None]
    # Fine broken strokes kept below the major spot-black seams.
    speckle=rng.random(depth.shape,dtype=np.float32)
    hatch=np.where((x-y*.71+.28*np.sin(y*.59))%3.8<.77,rig['hatching'],0)
    hatch+=np.where(((x*.62+y)%3.7<.54)&(light<.10),.13,0)
    base+=(ink-base)*(hatch*(light<.53)*(emissive==0)*(speckle>.14))[...,None]
    base+=(speckle[...,None]-.5)*rig['grain']*3
    base=(base*rig['exposure']-115)*rig['contrast']+115
    # Break a line of cool enamel along exposed right edges and gold
    # along key-facing ridges. The breakup stays spatially coherent as
    # higher sampling rates are selected. Preserve the black outer edge.
    breakup=np.sin(x*.34+y*.48)+.76*np.sin(x*.863-y*.151)+.43*np.sin(x*.38-y*.732)
    ridge=visible & (depth-shifted_depth(depth,s,s)>.034)
    worn=(breakup>.12) & (speckle>.18) & ridge
    gold=np.array([255,233,184],np.float32)
    base+=np.maximum(gold-base,0)*rig['wear']*worn[...,None]
    silhouette_edge=visible & (~shift(visible,-s,0) | ~shift(visible,0,s))
    cold=visible & (depth-shifted_depth(depth,-s,0)>.075)
    stripe=(cold|silhouette_edge)&(breakup>-.55)&(speckle>.16)
    base+=np.maximum(np.array([98,243,246],np.float32)-base,0)*rig['rim_strength']*stripe[...,None]
    # Two scales of broken screen tone, most visible on broad dark areas.
    flecks=(np.sin(x*1.82-y*.52)+np.cos(y*2.14+x*.26)>1.61)&(speckle>.24)
    base+=(ink-base)*(rig['hatching']*.66)*(flecks&(light<.8))[...,None]
    outline=max(1,int(round(rig['outline']*s)))
    silhouette=grow(visible,outline)
    # Ink is narrower across folds than around the outside.
    strokes=grow(edge,max(0,round(s*.27)))
    base[strokes]=ink+(base[strokes]-ink)*.26
    base[~visible]=ink
    alpha=silhouette.astype(np.float32)
    if under is not None:
        # Avoid projecting spurious lines around occluded back faces.
        contact*=~silhouette & (under[0]>-7)
        alpha+=np.minimum(contact,.47)
    # Coverage and colour are filtered together, then stored as straight RGBA.
    h,w=height//s,width//s
    total=alpha.reshape(h,s,w,s).sum(axis=(1,3))
    colour=(base*alpha[...,None]).reshape(h,s,w,s,3).sum(axis=(1,3))
    rgba=np.zeros((h,w,4),np.uint8)
    rgba[:,:,:3]=np.clip(np.rint(colour/np.maximum(total[...,None],.00001)),0,255)
    rgba[:,:,3]=np.clip(np.rint(total*(255/(s*s))),0,255)
    yy,xx=np.nonzero(rgba[:,:,3])
    x0,y0=int(xx.min()),int(yy.min())
    return rgba[y0:yy.max()+1,x0:xx.max()+1].copy(),[x0,y0]

