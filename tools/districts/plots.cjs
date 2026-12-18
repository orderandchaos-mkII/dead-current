// The survey has safe approach lines, including foot access to each back
// counter. Reserve those before placing anything with a solid footprint.
'use strict'
const {woods,fields,yards}=require('../../design/maps/ground.js')
const {inside}=require('./rim.cjs')
const {scale}=require('./compact.cjs')
const step=.5,across=2000
function plots(ctx){
  const {b,d,g,pins,rows,mesh,bounds,point}=ctx
  const marsh=ctx.key==='S'
  const occupied=new Uint8Array(across*1100)
  const floor=new Uint8Array(550000)
  const inBounds=(x,y,r=0)=>x-r>=bounds[0]&&y-r>=bounds[1]&&x+r<=bounds[2]&&y+r<=bounds[3]
  const bit=(x,y)=>Math.floor(y)*1000+Math.floor(x)
  const has=(x,y,flag)=>!!(floor[bit(x,y)]&flag)
  const yard=(x,z)=>has(x,z,1)
  const forest=(x,z)=>has(x,z,2)&&!yard(x,z)
  const crop=(x,z)=>has(x,z,4)&&!yard(x,z)
  const bank=(x,z)=>has(x,z,8)
  let seed=marsh?89573:35819
  const roll=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
  // Scanline fill the same irregular hardstanding drawn in the atlas.
  for(const text of yards(marsh)){
    const ring=text.split(' ').map(p=>point(p.split(',').map(Number)))
    for(let y=bounds[1];y<=bounds[3];y++){
      const cuts=[]
      ring.forEach(([x,z],j)=>{
        const [u,v]=ring[(j+1)%ring.length]
        if((z>y)===(v>y))return
        cuts.push(x+(u-x)*(y-z)/(v-z))
      })
      cuts.sort((a,b)=>a-b)
      for(let i=0;i<cuts.length;i+=2)floor.fill(1,y*1000+Math.floor(cuts[i]),y*1000+Math.ceil(cuts[i+1]))
    }
  }
  const groves=woods(marsh).map(([x,z,w,h])=>[...point([x,z]),w*scale,h*scale])
  for(const [x,z,w,h] of groves){
    for(let i=Math.floor(z-h);i<=z+h;i++){
      const r=w*Math.sqrt(Math.max(0,1-((i-z)/h)**2))
      for(let j=Math.floor(x-r);j<=x+r;j++)floor[i*1000+j]|=2
    }
  }
  const field=fields(marsh).map(([x,y,w,h,deg])=>[...point([x,y]),w*scale,h*scale,deg*Math.PI/180])
  for(const [x,z,w,d,a] of field){
    const f=mesh.frame(x,z,a)
    for(let j=-w/2;j<w/2;j+=.63)for(let k=-d/2;k<d/2;k+=.63){
      const [u,,v]=f.pt(j,0,k);floor[bit(u,v)]|=4
    }
  }
  // Use .5 m cells to test oriented footprints including their outside
  // edges. A successful test can claim ground independently of drawing it.
  function footprint(f,w,d,mode=0){
    const [x,,z]=f.pt(0,0,0)
    const co=Math.cos(f.theta),si=Math.sin(f.theta)
    const a=w/2+.326,b=d/2+.326
    const u=Math.abs(co)*a+Math.abs(si)*b,v=Math.abs(si)*a+Math.abs(co)*b
    if(!mode&&(x-u<bounds[0]||x+u>bounds[2]||z-v<bounds[1]||z+v>bounds[3]))return false
    for(let j=Math.max(0,Math.floor((z-v)/step));j<Math.min(1100,(z+v)/step);j++)
      for(let i=Math.max(0,Math.floor((x-u)/step));i<Math.min(across,(x+u)/step);i++){
        const dx=(i+.5)*step-x,dz=(j+.5)*step-z
        if(Math.abs(dx*co+dz*si)>a||Math.abs(dz*co-dx*si)>b)continue
        const k=i+j*across
        if(mode)occupied[k]=1
        else if(occupied[k])return false
      }
    return true
  }
  const claim=(f,w,d)=>footprint(f,w,d,1)
  const mark=(x,z,w,d=w,angle=0)=>claim(mesh.frame(x,z,angle),w,d)
  for(let z=0;z<550;z++)for(let x=0;x<1000;x++){
    const water=ctx.water(x,z)
    if(!water&&!ctx.tarmac(x,z)&&(x<119||x>880||z<65||z>484||inside(ctx.boundary,x+.5,z+.5)))continue
    const j=z*2*across+2*x
    occupied[j]=occupied[j+1]=occupied[j+across]=occupied[j+across+1]=1
    if(water&&(!ctx.water(x+1,z)||!ctx.water(x-1,z)||!ctx.water(x,z+1)||!ctx.water(x,z-1))){
      for(let i=Math.max(0,z-6);i<=Math.min(549,z+6);i++)
        for(let k=Math.max(0,x-6);k<=Math.min(999,x+6);k++)floor[i*1000+k]|=8
    }
  }
  for(const {open:[x,z,w,h,angle]} of ctx.program)mark(x,z,w,h,angle*Math.PI/180)
  for(const [a,b,w,h,,base,flag] of rows.blocks)
    if(!base&&flag!==-1&&a<300)mark(500-b,275+a,h+.24,w+.24)
  for(const h of b.plan.houses)mark(h.x,h.y,h.w+1.65,h.h+1.65,h.angle*Math.PI/180)
  for(const {x,y} of [...pins,...g.cache,...d.exits])mark(x,y,3.5)
  for(const [a,b] of [...rows.sites,...rows.homes,...rows.nests,...rows.visits,...rows.rivals])mark(500-b,275+a,2.9)
  for(const [j,[x,z]] of d.starts.entries()){
    const [a,b]=rows.approaches[j],alpha=Math.atan2(a+275-z,500-b-x)
    claim(mesh.frame(x,z,alpha).local(3,0),9.2,3.7)
  }
  for(const [a,b,,,width] of rows.doors)mark(500-b,275+a,width+3.2)
  // Reserve all return positions, including stair exits onto the quay.
  for(const [a,b] of rows.links.flatMap(row=>row.slice(0,2)))if(a<300)mark(500-b,275+a,2.2)
  const flat=(f,w,d)=>{
    for(const i of [-.5,0,.5])for(const j of [-.5,0,.5]){
      const [x,,z]=f.pt(i*w,0,j*d)
      if(Math.abs(ctx.height(x,z))>.022)return false
    }
    return true
  }
  const fit=(f,w,d)=>footprint(f,w,d)&&flat(f,w,d)
  const line=ctx.lanes.map(({id,a,b:p})=>{
    const type=b.fabric.kind[id],w=b.fabric.widths[type]
    const length=Math.hypot(p.x-a.x,p.y-a.y)
    return {type,w,length,id,theta:Math.atan2(p.y-a.y,p.x-a.x),a,p}
  }).filter(t=>t.length>1&&!g.edges[t.id].deck)
  Object.assign(ctx,{occupied,groves,field,mark,claim,fit,flat,roll,line,footprint,forest,crop,bank,yard,inBounds})
}
module.exports={plots}
