"""Fit approved Fal shells, preserve the paint and cut operable lids locally."""
from math import sin
from pathlib import Path

import bpy
from mathutils import Vector

from forms import Shape, ink, slate, cream, mint, night, tan, black, limp_straps
from models import audit_glb

def source(root,entry,originals=None):
    path=root/'art/models/fal'/(entry['source']+'.glb')
    audit_glb(path.read_bytes())
    bpy.ops.import_scene.gltf(filepath=str(path))
    obj,=[o for o in bpy.context.selected_objects if o.type=='MESH']
    mesh=obj.data
    mesh.calc_loop_triangles()
    uv=mesh.uv_layers.active.data
    coords=[obj.matrix_world@v.co for v in mesh.vertices]
    points=[Vector((x,z,-y)) for x,y,z in coords]
    low=[min(v[k] for v in points) for k in range(3)]
    high=[max(v[k] for v in points) for k in range(3)]
    for v in points:
        for k in range(3):
            v[k]=(v[k]-low[k])/(high[k]-low[k])-(0 if k==1 else .5)
        # Plane the underside. The four feet should bear the load, not
        # one stray vertex of a slightly warped reconstruction.
        v.y=max(0.,(v.y-.026)/.974)
    faces=[[(points[i],tuple(uv[j].uv)) for i,j in zip(t.vertices,t.loops)] for t in mesh.loop_triangles]
    material=mesh.materials[0]
    material.name='Print / '+entry['name']
    material['dc_layer']=entry['id']-1
    img,=[n.image for n in material.node_tree.nodes if n.type=='TEX_IMAGE']
    img.name=entry['pool']+'.basecolour'
    if originals is None:
        bpy.data.objects.remove(obj,do_unlink=True)
        bpy.data.meshes.remove(mesh)
    else:
        for col in list(obj.users_collection):
            col.objects.unlink(obj)
        originals.objects.link(obj)
        obj.name=mesh.name=path.stem
        obj['Source']=path.name
        obj.location=((entry['id']-3)*2.5,-9,0)
    return faces,material,img

def clip(face,cut,upper):
    keep=[]
    for i,(p,uv) in enumerate(face):
        q,qv=face[i-1]
        if (p.y>=cut)!=(q.y>=cut):
            t=(cut-q.y)/(p.y-q.y)
            hit=q.lerp(p,t)
            hit.y=cut
            keep.append((hit,tuple(a+(b-a)*t for a,b in zip(qv,uv))))
        if (p.y>=cut)==upper:keep.append((p,uv))
    return keep

def rebuild(entry,source,opened,trim=True):
    bag=entry['pool']=='Duffel'
    cut=entry['split']
    m=Shape(entry['size'],opened)
    def emit(poly):
        if len(poly)<3:return
        coords,uv=zip(*poly)
        m.face(coords,'ffffff',44+entry['id'],uv)
    if not opened:
        for face in source:emit(face)
        return m.faces
    for face in source:
        lower=clip(face,cut,False)
        if len(lower)<3:continue
        if bag:
            def slack(p):
                x,y,z=p
                # The bag slouches as its handles fold out of the way.
                f=(y/cut)**2
                return Vector((x,y*(1-f*(.12+.029*sin(13*x+4*z))),z*(1+.05*f)))
            adjusted=[(slack(p),uv) for p,uv in lower]
        else:adjusted=lower
        emit(adjusted)
        for i,(v,_) in enumerate(lower):
            if abs(v.y-cut)>.00001 or abs(lower[i-1][0].y-cut)>.00001:continue
            a,b=adjusted[i-1][0],adjusted[i][0]
            def inset(p,scale,y):return (p.x*scale,y,p.z*scale)
            ra,rb=inset(a,.909,a.y+.009),inset(b,.909,b.y+.009)
            ba,bb=inset(a,.842,.161),inset(b,.842,.161)
            m.face([b,a,ra,rb],cream if bag else slate)
            m.face([rb,ra,ba,bb],night)
            m.face([bb,ba,(0,.161,0)],black)
    if bag:
        if trim:limp_straps(m,.624)
        return m.faces
    # Keep the original UVs on both sides of the seam. Line the new
    # underside all the way to the cut contour, including clipped corners.
    pivot=len(m.faces)
    for face in source:
        upper=clip(face,cut,True)
        if len(upper)<3:continue
        emit(upper)
        for i,(a,_) in enumerate(upper):
            b=upper[i-1][0]
            if abs(a.y-cut)<.00001 and abs(b.y-cut)<.00001:
                m.face([a,b,(0,cut,0)],night)
    freight=entry['pool']=='Freight'
    long=entry['pool']=='WeaponCrate'
    if not trim:
        m.swing(pivot,(0,cut,-.461),100 if not freight else 97)
        return m.faces
    m.box(0,cut-.021,0,.782,.041,.733,slate,.049)
    m.box(0,cut-.037,0,.713,.029,.623,ink,.047)
    if entry['pool'].startswith('Weapon'):
        m.emblem(cut-.045,w=.134 if long else .222)
    for x in (-.275,.275):
        m.box(x,cut-.048,0,.033,.04,.671,tan if freight else slate,.007)
    m.swing(pivot,(0,cut,-.461),100 if not freight else 97)
    # Trays remain fixed in the shell.
    if not freight:
        for x in ([-.22,.06,.216] if long else [-.106]):
            m.box(x,.158,0,.018,.231,.706,slate,.007)
    if entry['pool']=='Utility':m.box(0,.16,-.087,.7,.19,.022,slate)
    return m.faces
