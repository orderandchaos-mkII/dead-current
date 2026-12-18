// A three-phase line for the works, with a separate earth wire at the
// peak. Coordinates are on the civil plan, metres east and south.
// The narrow receiving gantry shares a pad with the existing switch hut.
'use strict'
const assert=require('node:assert/strict')
const {C,tint}=require('./mesh.cjs')
const {asset}=require('./catalogue.cjs')
const {beam,wire}=require('./spans.cjs')

const routes={
  K:[
    ['Relay 09',[360,76],[341,-22]],
    ['Spindle Works',[467,189],[501,95],[535,1]]
  ],
  S:[
    ['Saw mill',[648,87],[648,-13]],
    // Keep the lower bank of the intake open. The line passes over the
    // water to the two board sites, without a footing in the channel.
    ['High Street',[767,225],[693,209],[582,184],[518,132],'Drain works']
  ]
}
const pair=[-1,1],steel=[.195,.229,.283],paint=[.46,.19,.17],ceramic=[.29,.582,.528]
const span=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)
const phase=[-1,0,1]
function bush(f,x,y,z,height){
  f.pipe([x,y,z],[x,y+height,z],.063,C.iron,13,5)
  for(let j=1;j<=6;j++){
    const k=y+height*j/7
    f.pipe([x,k-.039,z],[x,k+.036,z],.158,j===1?C.chalk:ceramic,13,6,.092)
  }
  f.box(x,Math.max(y,y+height)-.067,z,.196,.135,.196,C.iron,13)
}

// Build a pressure terminal over the back of the switch room. Incoming
// phases are isolated on three arms. The centre one plugs into the port
// in the authored asset and the others land on two new porcelain pots.
function terminal(ctx,p){
  const f=ctx.mesh.frame(p.x,p.z,p.theta).local(-2.57,-3.32)
  const t=10.1
  for(const sign of pair){
    const x=sign*1.853
    f.box(x,-.13,0,.426,.66,.486,C.smoke)
    f.box(x,.49,0,.232,t-.49,.229,steel,13)
    f.box(x,.91,0,.257,.258,.262,paint,13)
    beam(f,[x,t-1.9,0],[x*.43,t,0],.119,.152,C.iron)
  }
  f.box(0,t-.16,0,4.38,.22,.34,C.iron,13)
  f.box(0,t,-.18,1.71,.16,.09,paint,13)
  for(let j=-4;j<=4;j++)f.box(j*.183,t+.03,-.241,.089,.056,.044,C.chalk,13)
  const roof=asset('switch-hut').m.ports.find(p=>p.name==='feed').position
  const points=phase.map(j=>{
    const u=1.395*j,x=.917*j,z=roof[2]+3.32-.927
    const socket=j?3.25:roof[1]
    bush(f,u,t,0,1.09)
    bush(f,x,socket,z,.86)
    wire(f,[u,t+1.09,0],[u,t+1.23,.733],.083,.055,C.tar,3)
    wire(f,[u,t+1.23,.733],[x,socket+.86,z],.295,.058,C.tar,4)
    return f.pt(u,t+1.09,0)
  })
  f.pipe([0,t,0],[0,t+2.6,0],.084,C.iron,13,6,.068,true)
  points.push(f.pt(0,t+2.6,0))
  return points
}

function tower(ctx,p,angle){
  const {x,z,inside}=p,foot=1.989
  const y=inside?ctx.height(x,z):0
  const f=ctx.mesh.frame(x,z,angle,y)
  if(inside){
    const lot=ctx.mesh.frame(x,z)
    assert.ok(ctx.footprint(lot,6.4,6.4),'Pylon footing occupied at '+[x,z])
    ctx.claim(lot,6.4,6.4)
  }
  const legs=[]
  for(const a of pair)for(const b of pair){
    const [u,,v]=f.pt(a*foot,0,b*foot)
    const base=inside?ctx.height(u,v)-y:0
    const h=Math.max(.574,base+.61)
    f.box(a*foot,base-.39,b*foot,.816,h+.39-base,.816,C.smoke,13)
    f.box(a*foot,h,b*foot,.634,.136,.634,C.tar,13)
    f.box(a*foot,h+.13,b*foot,.429,.238,.429,paint,13)
    legs.push([a*foot,h+.12,b*foot])
    // People can pass between the shoes. Only the legs are solid at
    // chest height. The lower crossed braces start above head height.
    if(inside)ctx.block(u,v,.823,.823,2.48)
  }
  const level=(y,w)=>pair.flatMap(a=>pair.map(b=>[a*w,y,b*w]))
  const sections=[legs,level(3.18,1.79),level(6.52,1.40),level(9.11,1.105),
    level(11.73,.846),level(14.114,.642),level(16.62,.536),level(18.63,.48),
    level(20.78,.43),level(22.96,.371),level(24.48,.141)]
  for(let i=1;i<sections.length;i++){
    const a=sections[i-1],b=sections[i]
    for(let j=0;j<4;j++){
      const k=j^(j===0||j===3?1:2)
      const upper=i>=8,post=upper?.111:.152
      beam(f,a[j],b[j],post,post,i===8?paint:steel,13)
      if(i<10)beam(f,b[j],b[k],.112,.116,i===7?C.chalk:C.iron)
      if(i===1)continue
      for(const [l,r] of [[j,k],[k,j]])
        beam(f,a[l],b[r],.081,.083,upper&&i===9?paint:C.iron)
    }
  }
  // Two longer arms and one high arm form the stepped skyline. Vertical
  // suspension strings terminate at the actual conductor coordinates.
  const points=[]
  for(const [x,h] of [[-3.851,18.63],[-2.673,22.96],[3.851,20.78]]){
    const s=Math.sign(x)
    for(const j of pair){
      const tip=[x,h,.134*j]
      beam(f,[0,h,.392*j],tip,.131,.137,steel)
      beam(f,[s*.43,h+1.29,.381*j],tip,.114,.118,C.iron)
      beam(f,[s*.375,h,.401*j],[x*.61,h+.59,.194*j],.094,.098,paint)
    }
    f.box(x,h-.138,0,.284,.198,.441,C.smoke,13)
    bush(f,x,h-1.36,0,1.31)
    points.push(f.pt(x,h-1.36,0))
  }
  f.box(0,24.41,0,.537,.22,.537,C.iron,13)
  f.box(0,24.61,0,.238,.219,.238,C.rose,74)
  points.push(f.pt(0,24.53,0))
  // Enamel voltage notice, wired to the first horizontal rail.
  f.box(0,2.69,1.805,.96,.58,.047,C.tar,13)
  f.box(0,2.754,1.841,.83,.46,.037,C.gold,13)
  for(let i=0;i<4;i++)f.box(.063*i-.284,2.82,1.866,.033,.331,.026,C.ink,13)
  return points
}
function transmission(ctx){
  const {mesh}=ctx
  const plant=ctx.pads.filter(v=>v.id==='sub')
  const top=mesh.overhead()
  const f=mesh.frame(0,0),report=ctx.transmission={towers:[],yards:[],links:[],spans:[]}
  for(const route of routes[ctx.key]){
    const path=route.map(loc=>{
      if(typeof loc==='string'){
        const p=plant.find(o=>o.area===loc)
        assert.ok(p,'Missing receiving station '+loc)
        const [x,,z]=mesh.frame(p.x,p.z,p.theta).pt(-2.57,0,-3.32)
        return {x,z,p}
      }
      const [x,z]=loc
      return {x,z,inside:ctx.inBounds(x,z)}
    })
    for(let i=0;i<path.length;++i){
      const n=path[i],a=path[Math.max(i-1,0)],b=path[Math.min(i+1,path.length-1)]
      const angle=Math.atan2(b.x-a.x,a.z-b.z)
      mesh.begin(0,n.p?'receiving gantries':'lattice towers')
      if(n.p){
        report.yards.push([n.p.area,n.x,n.z])
        n.points=terminal(ctx,n.p)
        if(i)n.points=[n.points[2],n.points[1],n.points[0],n.points[3]]
      }else{
        report.towers.push([n.x,n.z,angle,n.inside])
        n.points=tower(ctx,n,angle)
      }
    }
    for(let i=1;i<path.length;i++){
      const a=path[i-1],b=path[i],d=span(a,b)
      assert.ok(d>=20&&d<=135)
      mesh.begin(0,'transmission spans')
      let closest=50
      for(let j=0;j<4;j++){
        const from=a.points[j],to=b.points[j],sag=d*(j===3?.025:.036)
        for(let m=1;m<d/.25;m++){
          const t=m*.25/d,x=from[0]+(to[0]-from[0])*t,z=from[2]+(to[2]-from[2])*t
          if(!ctx.inBounds(x,z))continue
          const y=from[1]+(to[1]-from[1])*t-sag*4*t*(1-t)
          const free=y-Math.max(ctx.height(x,z),top(x,z))
          closest=Math.min(closest,free)
          assert.ok(free>1.13,'Transmission clash '+[route[0],i,j,x,z,y,free])
        }
        const r=j===3?.043:.064,n=Math.ceil(d/6)
        report.spans.push({p:from,q:to,sag,r,n})
        wire(f,from,to,sag,r,C.tar,n)
      }
      report.links.push([a.x,a.z,b.x,b.z,route[0],closest])
    }
  }
}
module.exports={transmission}
