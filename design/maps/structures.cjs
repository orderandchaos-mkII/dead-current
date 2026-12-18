// Lot survey. Keep the large working clearances behind a shutter or
// around a loose rail wagon. Shift within a plot or omit an outbuilding
// if it would seal a pedestrian route. Does not stamp into the game.
'use strict'
const assert=require('node:assert/strict')
const C=require('./cameras.js')
const R=require('./routes.js')
const degrees=Math.PI/180
const xy=([x,y])=>({x,y})
const vertex=({x,y})=>[x,y]
const local=(box,p)=>{
  const a=degrees*box.angle,c=Math.cos(a),s=Math.sin(a)
  const x=p.x-box.x,y=p.y-box.y
  return {x:c*x+s*y,y:c*y-s*x}
}
function world(box,x,y){
  const a=degrees*box.angle,c=Math.cos(a),s=Math.sin(a)
  return {x:box.x+c*x-s*y,y:box.y+s*x+c*y}
}
function corners(b){
  return [[-1,-1],[1,-1],[1,1],[-1,1]].map(([u,v])=>world(b,b.w*u/2,b.h*v/2))
}
function boxGap(b,p){
  const v=local(b,p)
  return Math.hypot(Math.max(0,Math.abs(v.x)-b.w/2),Math.max(0,Math.abs(v.y)-b.h/2))
}
function overlaps(b,c,margin=0){
  if(R.gap(b,c)>.5*(b.w+b.h+c.w+c.h)+margin)return false
  // Separating axes for two oriented buildings.
  const free=(u,v)=>{
    const a=(v.angle-u.angle)*degrees,c=Math.abs(Math.cos(a)),s=Math.abs(Math.sin(a))
    const p=local(u,v)
    return Math.abs(p.x)>(u.w+c*v.w+s*v.h)/2+margin||Math.abs(p.y)>(u.h+c*v.h+s*v.w)/2+margin
  }
  return !free(b,c)&&!free(c,b)
}
function obstruct(b,p,q,m){
  // Liang-Barsky clipping with the clearance already included in the box.
  const {x,y}=local(b,p),t=local(b,q)
  let start=0,end=1
  for(const [u,v,r] of [[x,t.x-x,b.w*.5+m],[y,t.y-y,b.h*.5+m]]){
    if(Math.abs(v)<1e-7){
      if(Math.abs(u)>r)return false
      continue
    }
    const lo=(-r-u)/v,hi=(r-u)/v
    start=Math.max(start,Math.min(lo,hi));end=Math.min(end,Math.max(lo,hi))
    if(start>end)return false
  }
  return true
}
function lanes(g,f){
  const segments=[]
  for(const e of g.edges){
    for(let i=1;i<e.path.length;i++){
      // Traffic costs continue to the room. Kerbs and tracks stop at
      // the actual door, leaving the interior to its own floor plan.
      if(e.threshold==='start'&&i===1||e.threshold==='end'&&i===e.path.length-1)continue
      const a=xy(e.path[i-1]),b=xy(e.path[i])
      const k=f.kind[e.id]
      segments.push({a,b,r:f.widths[k]/2+(k==='path'||k==='board'?.85:k==='rail'?3:1.7),id:e.id})
    }
  }
  return segments
}
function survey(g,f,blocks,report=false){
  const {d}=g,pins=C.list(g),roads=lanes(g,f)
  const rooms=d.places.map(({x,y,id,name,size:[w,h]})=>({
    x,y,w,h,id,group:name,kind:'room',angle:0,
    camera:pins.find(p=>p.aim===id)?.id
  }))
  const barriers=[...f.yards,...f.parcels,...d.exits].flatMap(p=>p.walls.map(([x,y,u,v])=>({a:{x,y},b:{x:u,y:v},r:.8})))
  const rivers=d.water.flatMap(([name,w,points])=>name==='Steam main'?[]:points.slice(1).map((p,i)=>({channel:name,a:xy(p),b:xy(points[i]),r:w*.5+1.2})))
  const noGo=[...roads,...rivers,...barriers].map(l=>({...l,x0:Math.min(l.a.x,l.b.x)-l.r,x1:Math.max(l.a.x,l.b.x)+l.r,
    y0:Math.min(l.a.y,l.b.y)-l.r,y1:Math.max(l.a.y,l.b.y)+l.r}))
  const kept=[...rooms],omitted=[]
  function dry(b){
    const p=corners(b)
    if(p.some(a=>a.x<2||a.y<2||a.x>998||a.y>548))return false
    // The primary river is a width by northing. Check vertices and
    // intersections with every piecewise-linear bend.
    const outside=({x,y})=>{const [l,h]=R.banks(d,y);return x<l-1?-1:x>h+1?1:0}
    const side=outside(p[0])
    if(!side||p.some(q=>outside(q)!==side))return false
    for(const [i,v] of p.entries()){
      const q=p[(i+1)%4]
      for(const [,y] of d.cut){
        if(y<=Math.min(q.y,v.y)||y>=Math.max(q.y,v.y))continue
        const x=v.x+(q.x-v.x)*(y-v.y)/(q.y-v.y)
        if(outside({x,y})!==side)return false
      }
    }
    return true
  }
  const exclusion=[...blocks,...d.exits.map(e=>({...e,r:11})),...g.cache.map(e=>({...e,r:2}))]
  const views=pins.filter(p=>!['K07','S06'].includes(p.id))
  const valid=b=>{
    if(!b.camera&&views.some(p=>obstruct(b,p,p.target,1.8)))return false
    const r=Math.hypot(b.w,b.h)*.5
    for(const l of noGo){
      // The chain house is cantilevered over its own intake.
      if(b.camera==='S06'&&l.channel==='Cutwater')continue
      if(l.x0>b.x+r||l.x1<b.x-r||l.y0>b.y+r||l.y1<b.y-r)continue
      if(obstruct(b,l.a,l.b,l.r))return false
    }
    if(kept.some(c=>overlaps(b,c,c.kind==='room'?6:3)))return false
    if(exclusion.some(e=>boxGap(b,e)<e.r+.6))return false
    return dry(b)
  }
  const pitch=[0,3,6,9,12,16,21,25].flatMap(r=>r===0?[[0,0]]:
    Array.from({length:12},(_,i)=>[Math.round(r*Math.cos(Math.PI*i/6)),Math.round(r*Math.sin(Math.PI*i/6))]))
  const plots=require('./buildings.cjs')[d.key].flatMap(([group,kind,lots])=>lots.map(([x,y,w,h,angle=0,pin])=>
    ({group,kind,x,y,w,h,angle,camera:pin?pins[pin-1].id:''})))
  function seat(p){
    // Camera footprints carry metric room plans. Never silently shrink one.
    if(p.camera){assert.ok(valid(p),p.camera+' parcel conflict');return {...p}}
    for(const size of [1,.85,.7])for(const [dx,dy] of pitch){
      if(Math.hypot(dx,dy)>10)break
      const b={...p,x:p.x+dx,y:p.y+dy,w:Math.max(7,Math.round(p.w*size)),h:Math.max(7,Math.round(p.h*size))}
      if(valid(b))return b
    }
    return null
  }
  const byCamera=(a,b)=>Number(!!b.camera)-Number(!!a.camera)
  for(const p of plots.sort(byCamera)){
    const b=seat(p)
    if(!b){omitted.push(p);continue}
    b.id=d.key+'-'+String(kept.length).padStart(3,'0')
    kept.push(b)
  }
  const bands=Array(10).fill(0)
  for(const b of kept)bands[Math.floor(b.x/100)]++
  const area=kept.reduce((a,b)=>a+b.w*b.h,0)
  if(report){
    console.log(d.key,kept.length,Math.round(area/5500)+'% roofs',bands.join(' '),'missed',omitted.length)
    for(const p of pins){
      const b=kept.find(b=>b.camera===p.id)
      if(!b){console.log('MISSING '+p.id);continue}
      const path=kept.filter(v=>v!==b&&obstruct(v,p,b,.05))
      const a=C.angle(p,b)-p.direction
      console.log(p.id,[b.x,b.y],b.w+'x'+b.h,Math.round(R.gap(p,b))+'m',Math.round((a+540)%360-180)+'°',
        path.map(v=>v.group+' @'+v.x+','+v.y).join(', '))
    }
  }
  assert.equal(kept.filter(b=>b.camera).length,pins.length)
  assert.ok(bands.every(t=>t>=1))
  return {houses:kept,bands,area}
}
module.exports={survey,local,world,corners,boxGap,obstruct,overlaps,lanes}
