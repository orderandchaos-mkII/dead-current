// Point sources in plan metres. Export rotates them once, with the lamps.
// The coordinates and phase stay fixed across raids and across draw order.
'use strict'
const assert=require('node:assert/strict')
const {asset}=require('./catalogue.cjs')
const gap=(a,b)=>(a[0]-b[0])**2+(a[2]-b[2])**2
function hash(p,k){
  let n=k+31
  for(const v of p)n=Math.imul(n^Math.round(v*64),0x45d9f3b)
  return (n^(n>>>16))>>>0
}
// A bank of several lights has a single audible choke. The high bit
// identifies a bad starter. In that case both tubes carry the same phase
// in vertex byte 13, so their light, buzz and stutter stay in sync.
function ballast(ctx,p){
  const fixtures=ctx.ballasts??=[]
  if(fixtures.some(q=>gap(q,p)<8*8))return
  const n=hash(p,2),failing=n%5===0&&!fixtures.some(q=>q[4]>=128&&gap(q,p)<16*16)
  const seed=1+((n>>>8)%127)+(failing?128:0)
  fixtures.push([...p,2,seed])
  return failing?seed:undefined
}
// Let air accelerate past a sharp corner into the lane. Prefer narrow
// passages with an actual opposing wall over an open side of the block.
function corners(ctx){
  const buildings=ctx.plots.map(({x,z,w,d,angle})=>{
    const theta=angle*Math.PI/180
    return {x,z,w:w/2,d:d/2,c:Math.cos(theta),s:Math.sin(theta)}
  })
  const points=[]
  for(const b of buildings)for(const i of [-1,1])for(const j of [-1,1]){
    const u=(b.w+.887)*i,v=(b.d+.887)*j
    const x=b.x+u*b.c-v*b.s,z=b.z+u*b.s+v*b.c
    let width=Infinity
    for(const h of buildings)if(h!==b){
      const dx=x-h.x,dz=z-h.z
      if(Math.abs(dx)+Math.abs(dz)>2*(h.w+h.d+7))continue
      const a=Math.abs(dx*h.c+dz*h.s)-h.w,b=Math.abs(dz*h.c-dx*h.s)-h.d
      width=Math.min(width,Math.hypot(Math.max(a,0),Math.max(b,0)))
    }
    if(width<.92||width>7||ctx.water(x,z))continue
    points.push({width,p:[x,ctx.height(x,z)+1.767,z]})
  }
  return points.sort((a,b)=>a.width-b.width).map(q=>q.p)
}
// Use an actual lower branch of each species, including its offset from
// the trunk. The canopy has the same rotation and scale as the root.
const rustle=new Map()
function branch(id){
  if(!rustle.has(id)){
    const {parts,points}=asset(id)
    const centres=parts.leaf.map(({a,b,c})=>points[a].map((v,i)=>(v+points[b][i]+points[c][i])/3))
    centres.sort((a,b)=>a[1]-b[1])
    rustle.set(id,centres[Math.floor(centres.length*.16)])
  }
  return rustle.get(id)
}
function acoustics(ctx){
  const sources=Array.from({length:8},()=>[])
  function add(kind,p,separation=0){
    if(sources[kind].some(q=>gap(q,p)<separation*separation))return
    sources[kind].push([...p,kind,1+hash(p,kind)%255])
  }
  for(const p of ctx.coolers||[])add(0,p)
  for(const p of ctx.mesh.fixtures.fans)add(1,p,4)
  sources[2]=ctx.ballasts
  // Only the severed power spur is live. The loose telecom spur whistles
  // in a gust, without arcing at the spliced pair.
  add(3,ctx.distribution.damage.tails[0])
  for(const p of ctx.telegraph.snapped)add(4,p)
  for(const p of corners(ctx)){
    if(sources[4].some(q=>gap(q,p)<29*29))continue
    if(ctx.clear(p[0],p[2],.51))add(4,p)
  }
  for(const p of ctx.courtLeaves||[])add(5,p,18)
  for(const {id,f,style} of ctx.installations){
    const {width=1,height=1,depth=1}=style
    if(id==='condenser')add(0,f.pt(.017*width,.879*height,.398*depth),10)
    if(['wind-pine','pollard','ash','apple','thorn'].includes(id)){
      const [x,y,z]=branch(id)
      add(5,f.pt(x*width,y*height,z*depth),19)
    }
  }
  for(const p of ctx.workLights)add(6,p)
  // Where a tower has several lights, follow the highest one.
  for(const p of ctx.mesh.fixtures.beacons.slice().sort((a,b)=>b[1]-a[1]))add(7,p,11)
  for(const group of sources)assert.ok(group.length,'Missing ambient source type '+sources.indexOf(group))
  const all=sources.flat()
  for(const p of all){
    const [x,y,z,k,n]=p
    assert.ok(p.length===5&&p.every(Number.isFinite)&&n>0&&n<256&&Number.isInteger(n))
    assert.ok(Math.abs(x-500)<512&&Math.abs(z-275)<512&&Math.abs(y)<512,'Outside vertex range '+p)
    if(k===2)assert.ok(ctx.rows.lamps.some(([a,b,h])=>Math.hypot(a+275-z,500-b-x,h-y)<.31),
                       'Ballast missing lamp '+p)
  }
  assert.equal(sources[3].length,1)
  assert.ok(sources[2].some(p=>p[4]>=128)&&sources[2].some(p=>p[4]<128))
  return all
}
module.exports={ballast,acoustics}
