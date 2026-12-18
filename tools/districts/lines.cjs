// Street lines follow the alleys that maintenance crews could use. The
// insulator positions in the Blender file are also the cable endpoints.
// Keep poles off carriageways and do not string wire across a roof.
'use strict'
const {install}=require('./catalogue.cjs')
const {supplies}=require('./supplies.cjs')
const signs=require('./shop-signs.cjs')
const O=require('../../design/maps/structures.cjs')
const PI=Math.PI
const feeders={
  K:{'Ice docks loop':1,'Bonded lane':1,'Seals road':-1,'Lorry road':-1,
    'Signal road':-1,'Foundry yard':-1,'Shop row':1,'Stock road':-1,
    'Siding fan':1,'East bank road':1,'Pier loop':1,'Exchange road':-1,
    'Pressure road':1,'Ward drive':1,'Shipyard':-1,'Laundry':1},
  S:{'Charcoal road':-1,'Ash row':1,'Drain works':-1,'Orchard drive':-1,
    'Wagon track':-1,'Parish road':1,'High road':1,'Timber road':1,
    'Mill ring':-1,'South causeway':1,'Landing road':-1,'Market':-1}
}
const gap=(p,q)=>Math.hypot(p.x-q.x,p.y-q.y)
const toSite=f=>{const [x,,y]=f.pt(0,0,0);return {f,x,y,n:0}}
function circuit(ctx){
  const {mesh,b}=ctx
  const boxes=b.plan.houses.slice()
  for(const {x,z,w,d,angle} of ctx.frontages)boxes.push({x,y:z,w,h:d,angle})
  for(const {id,x,z,w,d,theta} of ctx.pads)
    if(['tower','steam','gantry','shell','factory','mill','silo','grain','windpump','hoist','inspection-post','lit-bay'].includes(id))
      boxes.push({x,y:z,w,h:d,angle:theta*180/PI})
  const feed=ctx.installations.filter(v=>v.id==='line-pole').map(v=>toSite(v.f))
  const trunk=[],posts=[],main=[]
  function clear(p,q,m=1.1,skip){
    for(const h of boxes){
      if(h===skip)continue
      const extent=(h.w+h.h)*.5+m
      if(h.x+extent<Math.min(p.x,q.x)||h.x-extent>Math.max(p.x,q.x)||
         h.y+extent<Math.min(p.y,q.y)||h.y-extent>Math.max(p.y,q.y))continue
      if(O.obstruct(h,p,q,m))return false
    }
    return true
  }
  const extra=ctx.key==='K'?{name:'Laundry',sections:[98,99]}:{name:'Market',sections:[152,153]}
  for(const {name,sections} of [...b.fabric.routes,extra]){
    const sign=feeders[ctx.key][name]
    if(!sign)continue
    const runs=sections.flatMap(id=>ctx.line.filter(t=>t.id===id))
    const total=runs.reduce((n,l)=>n+l.length,0)
    const count=Math.max(1,Math.floor(total/24)),pitch=total/count
    let prev,base=0,j=0
    for(let i=0;i<=count;i++){
      const v=pitch*i
      while(j+1<runs.length&&base+runs[j].length<v)base+=runs[j++].length
      const seg=runs[j]
      const {theta,a,w}=seg
      const axis=mesh.frame(a.x,a.y,theta)
      let point,best=Infinity
      for(const delta of [0,2,-2,4,-4,6,-6,8,-8]){
        const along=Math.max(.73,Math.min(seg.length-.73,v-base+delta))
        for(const extra of [1.51,2.46,3.28]){
          const cost=Math.abs(along-v+base)+extra
          if(cost>=best)continue
          const f=axis.local(along,(w/2+extra)*sign,-PI/2)
          if(!ctx.footprint(f,1.27,1.24))continue
          const p=toSite(f)
          if(posts.some(t=>gap(p,t)<7)||feed.some(t=>gap(p,t)<6))continue
          // A clear route to the previous insulator is preferable to
          // moving to the other side of the carriageway around a wall.
          const link=prev&&gap(prev,p)<41&&gap(prev,p)>8&&clear(prev,p)
          const score=cost+(prev&&!link?14:0)
          if(score>=best)continue
          point=p;point.f=f.local(0,0,0,ctx.height(p.x,p.y))
          point.link=link
          best=score
        }
      }
      if(!point)continue
      if(point.link){
        main.push({p:prev,q:point,name})
        prev.n++;point.n++
      }
      posts.push(point)
      prev=point
    }
  }
  for(const p of posts)if(p.n)trunk.push(p)
  for(const p of trunk){
    mesh.begin(0,'line poles')
    install(ctx,p.f,'line-pole')
    ctx.claim(p.f,.57,.62)
  }
  // Keep the original streets and posts. Route conductors around the
  // projecting neon blades and the corrugated eaves of the saw sheds.
  for(const [id,{f,w,d,doors}] of ctx.roofs){
    if(!signs.shops[id])continue
    const x=signs.position(w,doors[0].pos,signs.shops[id][2])
    const [u,,v]=f.pt(x,0,d*.5+1.172)
    boxes.push({x:u,y:v,w:.636,h:2.453,angle:f.theta*180/PI})
  }
  supplies(ctx,trunk,feed,main,clear)
}
module.exports={circuit}
