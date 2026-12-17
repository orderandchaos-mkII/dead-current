// Clearance and direct lines on the proposed ground plane. Route widths and
// opaque screens are real dimensions for blockout, not a visibility bake.
'use strict'
const {gap,lineGap}=require('./routes.js')
const point=([x,y])=>({x,y})
const opaque=(p,q,a)=>lineGap(a,p,q)<=a.r
function specials(g){
  return [...g.d.places.flatMap(a=>[a.relicAt,a.benchAt,a.caseAt,[a.x,a.y]].map(v=>({...point(v),id:a.id}))),...g.cache]
}
function screen(g,fabric){
  const shots=[],paths=[]
  const pass=(a,b,reason)=>shots.push({a,b,reason,dist:gap(a,b)})
  const exits=g.d.exits,loot=specials(g),starts=g.d.starts.map(point)
  exits.forEach(e=>{
    loot.forEach(q=>pass(e,q,'exit'))
    starts.forEach(s=>pass(e,s,'arrival'))
  })
  starts.forEach((s,i)=>{
    starts.slice(i+1).forEach(b=>pass(s,b,'crossfire'))
    loot.forEach(b=>pass(s,b,'race'))
  })
  // The two exits in each pair and the six approaches must be screened
  // independently. Background props, foliage and fog are never counted.
  g.forks.forEach((f,i)=>{
    for(const q of g.forks.slice(i+1)){
      for(const p of [f,g.nodes[f.u],g.nodes[f.v]])
        for(const b of [q,g.nodes[q.u],g.nodes[q.v]])pass(p,b,'span')
    }
  })
  for(const e of g.edges)for(let i=1;i<e.path.length;i++)paths.push([point(e.path[i-1]),point(e.path[i]),Math.max(0,(e.width||0)/2-1.95)])
  const {clear,hard}=require('./eyes.cjs')
  const parcels=[...exits,...fabric.parcels,...fabric.yards]
  const walls=parcels.filter(a=>hard(a.material)).flatMap(a=>a.walls)
  const fences=parcels.flatMap(a=>a.walls.map(([x,y,u,v])=>[{x,y},{x:u,y:v}]))
  // Stage a solid screen only where the actual property lines do not
  // already break this sightline. Never assume a woven fence is opaque.
  const open=shots.filter(({a,b})=>clear(a,b,walls))
  const blocks=[]
  const plots=require('./buildings.cjs')[g.d.key].flatMap(group=>group[2])
    .filter(row=>row[5]).map(([x,y,w,h,angle])=>({x,y,w,h,angle}))
  const views=require('./cameras.js').list(g)
  const {boxGap}=require('./structures.cjs')
  const clearance=c=>Math.min(14,...paths.map(([a,b,w])=>lineGap(c,a,b)-w))
  // Greedily share cover between several rays. Place solid cores
  // clear of the actual lines of travel. Wrap them as wood cuts, rolling
  // stock or bunds in the art pass. Recheck rays at eye height after grading.
  for(const s of open.sort((p,q)=>p.dist-q.dist)){
    if(blocks.some(b=>opaque(s.a,s.b,b)))continue
    let best=null,score=0
    for(let m=10;m<s.dist-9;m+=3){
      const x=Math.round(s.a.x+(s.b.x-s.a.x)*m/s.dist)
      const y=Math.round(s.a.y+(s.b.y-s.a.y)*m/s.dist)
      const p={x,y}
      if(x<9||x>991||y<9||y>541||blocks.some(b=>gap(p,b)<b.r+3))continue
      const boundary=g.d.cut
      const j=boundary.findIndex(([_,z])=>z>=y)
      const [x0,y0]=boundary[j-1],[x1,y1]=boundary[j]
      const water=Math.abs(x-(x0+(x1-x0)*(y-y0)/(y1-y0)))<34
      if(water && s.reason!=='span')continue
      if(g.d.places.some(a=>gap(a,p)<27))continue
      const margin=Math.min(10,...blocks.map(b=>gap(b,p)-b.r),...fences.map(([a,b])=>lineGap(p,a,b)))
      const reserved=Math.min(...plots.map(b=>boxGap(b,p)-1.25),...views.map(v=>lineGap(p,v,v.target)-.9))
      const r=Math.min(9,Math.floor(clearance(p)-2.5),Math.floor(margin-.65),Math.floor(reserved))
      if(r<2)continue
      const share=open.reduce((a,t)=>a+(t.reason===s.reason&&lineGap(p,t.a,t.b)<=r?1:0),0)
      const value=r*1.25-0.017*Math.min(m,s.dist-m)+(m<95?3:0)+.53*share
      if(value>score){best={x,y,r,water};score=value}
    }
    if(best)blocks.push(best)
  }
  const left=open.filter(s=>!blocks.some(b=>opaque(s.a,s.b,b)))
  const m=Math.min(...blocks.map(b=>clearance(b)-b.r))
  return {blocks,left,rays:shots.length,margin:m}
}
module.exports={screen,specials,opaque}
