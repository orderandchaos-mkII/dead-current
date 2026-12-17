// Horizontal visibility screen at standing chest height. Test the final
// hold, not the floodlight or the silhouette meant to be seen over it.
// We do not assume that a hedge, a chain-link fence or rain hides anyone.
'use strict'
const {gap,lineGap}=require('./routes.js')
const {specials}=require('./cover.cjs')
function clear(p,q,walls){
  const dx=q.x-p.x,dy=q.y-p.y
  for(const wall of walls){
    const ux=wall[0]-p.x,uy=wall[1]-p.y,vx=wall[2]-wall[0],vy=wall[3]-wall[1]
    const den=dx*vy-dy*vx
    if(Math.abs(den)<1e-7)continue
    const a=(ux*vy-uy*vx)/den,b=(ux*dy-uy*dx)/den
    if(a>=0&&a<=1&&b>=0&&b<=1)return false
  }
  return true
}
function audit(g,fabric,blocks){
  const {d}=g,loot=specials(g)
  const walls=[...d.exits,...[...fabric.parcels,...fabric.yards].filter(a=>hard(a.material))].flatMap(a=>a.walls)
  const visible=(p,q)=>clear(p,q,walls)&&!blocks.some(b=>lineGap(b,p,q)<=b.r)
  const overlaps=[],thresholds=[]
  let samples=0,open=0,far=0
  for(const [i,e] of d.exits.entries()){
    const ids=new Set()
    // Ground, including impassable areas, plus a finer sweep close to the
    // railings. Corner samples make the 1.8 m square trigger non-pointlike.
    const triggers=[e,...[[-.9,-.9],[.9,-.9],[.9,.9],[-.9,.9]].map(([x,y])=>({x:e.x+x,y:e.y+y}))]
    const scan=(x,y)=>{
      samples++
      const p={x,y}
      if(!triggers.some(t=>clear(p,t,e.walls)))return
      open++
      far=Math.max(far,gap(p,e))
      for(const q of loot)if(!ids.has(q.id)&&visible(p,q)){
        ids.add(q.id)
        overlaps.push({exit:i,x,y,item:q.id})
      }
    }
    for(let x=0;x<=1000;x+=2)for(let y=0;y<=550;y+=2)scan(x,y)
    for(let x=Math.max(0,e.x-34);x<=Math.min(1000,e.x+34);x+=.25){
      for(let y=Math.max(0,e.y-34);y<=Math.min(550,e.y+34);y+=.25)scan(x,y)
    }
    thresholds.push(ids.size)
  }
  return {samples,open,far:Math.ceil(far*10)/10,overlaps,thresholds}
}
function hard(name){
  return ['Brick','Block','Flood wall','Earth','Log crib','Concrete'].includes(name)
}
module.exports={clear,hard,audit}
