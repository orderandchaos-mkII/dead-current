// Backing buildings and party walls. Keep them in their own register so a
// sealed shop never receives a search site, a threshold or an interior.
'use strict'
const assert=require('node:assert/strict')
const {schedule}=require('./street-plan.cjs')
const {kit}=require('./street-kit.cjs')
const {joinery}=require('./series.cjs')
const rad=Math.PI/180

function grade(ctx,band,clearAround){
  for(const [,lots,runs] of schedule[ctx.key]){
    for(const [,x,y,w,d,a] of lots){
      const p={x,y},c=Math.cos(a*rad),s=Math.sin(a*rad)
      band(p,p,Math.hypot(w,d)/2+9,(k,t,u,v)=>{
        const dx=u+.5-x,dz=v+.5-y
        const edge=Math.max(Math.abs(c*dx+s*dz)-w/2,Math.abs(c*dz-s*dx)-d/2)
        clearAround(k,(edge-3.4)/5)
      })
    }
    for(const [,x,y,...points] of runs){
      let p={x,y}
      for(let i=0;i<points.length;i+=2){
        const q={x:points[i],y:points[i+1]}
        band(p,q,9,(k,t)=>clearAround(k,(t-2.9)/6))
        p=q
      }
    }
  }
}

function streetscape(ctx){
  const {mesh,key}=ctx
  ctx.frontages=[]
  const fence=joinery(ctx)
  for(const [district,lots,runs] of schedule[key]){
    for(const [form,x,z,w,d,angle,sign,options] of lots){
      const f=mesh.frame(x,z,angle*rad)
      const id=key+'B'+Math.round(x)+'-'+Math.round(z)
      const start=mesh.offset()
      const index=Math.round(x*3+z*7)
      const p={id,x,z,w,d,angle,form,sign,district,start,access:'sealed',doors:[]}
      p.kit=kit(p,options)
      mesh.begin(0,'closed blocks')
      const H=require('./street-faces.cjs').face(ctx,f,p,index)
      ctx.hull(f,0,0,w,d,H)
      ctx.frontages.push({...p,end:mesh.offset()})
    }
    for(const [material,x,z,...rest] of runs){
      assert.ok(rest.length>=2&&rest.length%2===0,district+' wall must end on a post')
      let u=x,v=z
      for(let j=0;j<rest.length;j+=2){
        const a=rest[j],b=rest[j+1]
        fence.run([u,v,a,b],i=>({id:material,style:{value:.90+.05*(i%4)}}))
        u=a;v=b
      }
    }
  }
  assert.equal(new Set(ctx.frontages.map(p=>p.id)).size,ctx.frontages.length)
  fence.commit()
}
module.exports={streetscape,grade,schedule}
