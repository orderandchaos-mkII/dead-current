// Import Blender's evaluated mesh. Only the compiler and the offline shelf
// need this library. The game consumes the normal 16 byte vertex stream.
'use strict'
const assert=require('node:assert/strict')
const {inks,models}=require('../../art/streets/library.js')
const {convert,tint,unit,cross,sub}=require('./mesh.cjs')
const names=Object.keys(inks)
const colours=Object.values(inks).map(hex=>hex.match(/../g).map(n=>parseInt(n,16)/255))
const bright=new Set(['glow','led'])
const assets=new Map()
function asset(id){
  if(assets.has(id))return assets.get(id)
  const m=models[id]
  assert.ok(m,'Missing street mesh '+id)
  const points=[]
  for(let i=0;i<m.verts.length;i+=3)points.push(m.verts.slice(i,i+3).map(n=>n/1000))
  const parts={}
  for(const [key,p] of Object.entries(m.parts)){
    const list=parts[key]=[]
    for(let i=0;i<p.length;i+=4){
      const [a,b,c,index]=p.slice(i,i+4)
      const normal=unit(cross(sub(points[b],points[a]),sub(points[c],points[a])))
      const leaf=key==='leaf'||key==='shoot'
      // The same vertex gets the same wind amplitude across a joined blade.
      const uv=leaf?[a,b,c].map(j=>[Math.min(255,Math.max(0,points[j][1]*248)),0,0]):undefined
      list.push({a,b,c,index,normal,uv,material:leaf?4:bright.has(names[index])?1:m.group==='green'?0:13})
    }
  }
  const entry={m,points,parts}
  assets.set(id,entry)
  return entry
}
function draw(ctx,f,id,which,style={}){
  const {points,parts}=asset(id)
  const {width=1,height=1,depth=1,paint={},value=1}=style
  const verts=[]
  const point=i=>{
    if(!verts[i]){
      const [x,y,z]=points[i]
      const along=x*width+(style.fitEnd?style.fitEnd(x,z*depth):0)
      const v=f.pt(along,y*height,z*depth)
      if(style.root&&y<.65){
        // Lock the open ends of roots and individual reeds to the
        // slope, while the crown retains its original upright axis.
        v[1]+=(ctx.height(v[0],v[2])-f.pt(0,0,0)[1])*Math.min(1,1-y/.65)
      }
      verts[i]=v
    }
    return verts[i]
  }
  for(const key of which)for(const t of parts[key]||[]){
    const {a,b,c,index,uv,material}=t
    if(style.reject&&style.reject(points[a],points[b],points[c]))continue
    const [x,y,z]=t.normal
    const n=style.fitEnd?unit(cross(sub(point(b),point(a)),sub(point(c),point(a)))):f.normal(unit([x/width,y/height,z/depth]))
    const rgb=paint[names[index]]||colours[index]
    const amount=material===1?1:value
    ctx.mesh.tri(point(a),point(b),point(c),amount===1?rgb:tint(rgb,amount),n,material,uv)
  }
}
function install(ctx,f,id,style={}){
  const {m}=asset(id),{width=1,depth=1,height=1}=style
  const [x,y,z]=f.pt(0,0,0)
  const pos=convert(x,z)
  if(!ctx.installations)ctx.installations=[]
  ctx.installations.push({id,f,x,y,z,style})
  if(!style.defer)draw(ctx,f,id,['body','leaf','trim','shoot'],style)
  if(!style.scenery){
    for(const [u,v,w,d,h,b,sheet] of m.boxes)
      ctx.hull(f,u*width,v*depth,w*width,d*depth,h*height,b*height,style.sheet??sheet)
    if(m.trunk){
      const [w,h]=m.trunk
      ctx.rows.trunks.push([...pos,w*width,w*depth,h*height])
      ctx.shadow(x,z,width*.75,depth*.75,1.89,.32)
    }
    if(m.brush){
      const [w,d,h]=m.brush
      ctx.rows.bushes.push([...pos,w*width,d*depth,h*height])
      ctx.shadow(x,z,w*width*.62,d*depth*.62,.99,.54)
    }
    if(m.light){
      const [u,h,v,type]=m.light
      ctx.lamp(f,u*width,v*depth,y+h*height,type)
    }
    if(['shelter','main-bore','drain-straight','implement-shed','inspection-bay'].includes(id)){
      const [w,d]=id==='inspection-bay'?[4.35,3.05]:id==='shelter'?[4.31,1.989]:id==='implement-shed'?[6.48,4.47]:[2.411,id==='drain-straight'?3.56:4.204]
      ctx.rows.cover.push([...pos,w*width,d*depth,Math.sin(f.theta),Math.cos(f.theta)])
    }
  }
  if(m.hinge){
    assert.ok(!style.scenery && width===1 && height===1 && depth===1,'Keep car boot dimensions')
    ctx.cars.push({id,f,style})
  }
}
// Keep the boot lining and moving panel in a separate stream. Static
// bodywork is still opaque and blocks the cursor from the wrong side.
function boots(ctx){
  const {mesh,rows}=ctx
  for(const {id,f,style} of ctx.cars){
    mesh.begin(4,'boot interiors and lids')
    const {m}=asset(id)
    const [a,,b]=m.stand,[u,h,v]=m.search
    const slot=ctx.site(f,[a,b],[u,v,f.pt(0,h,0)[1]],'Boot','Car boot')
    const start=mesh.offset()
    draw(ctx,f,id,['boot'],style)
    const split=mesh.offset()
    draw(ctx,f,id,['lid'],style)
    const [x,y,z]=f.point(m.hinge)
    rows.sites[slot].push(start,mesh.offset()-start,mesh.offset()-split,convert(x,z),y)
  }
}
module.exports={draw,install,asset,boots}
