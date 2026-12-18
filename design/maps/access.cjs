// Offline street clearance. The route graph describes decisions over a
// kilometre. This second, metric survey deals with the last few metres from
// a kerb to a doorway. It never asks the game to allocate a district grid.
'use strict'
const assert=require('node:assert/strict')
const Frames=require('./frames.js'),R=require('./routes.js')
const O=require('./structures.cjs'),Walk=require('./walk.js')
const width=2000,height=1100,count=width*height,half=.5
const x=i=>(i%width+.5)*half,y=i=>(Math.floor(i/width)+.5)*half
const pos=([u,v])=>Math.floor(v/half)*width+Math.floor(u/half)
const at=i=>[x(i),y(i)]
const asPoint=([x,y])=>({x,y})
const angle=Math.PI/180
function ground(g,book){
  const walk=new Uint8Array(count).fill(1),road=new Uint8Array(count)
  const {d}=g
  for(let row=0;row<height;row++){
    const [left,right]=R.banks(d,(row+.5)*half)
    walk.fill(0,row*width+Math.floor((left-.3)/half),row*width+Math.ceil((right+.3)/half))
  }
  function box(x0,y0,x1,y1,visit){
    const ua=Math.max(1,Math.floor(x0/half)),va=Math.max(1,Math.floor(y0/half))
    const ub=Math.min(width-1,Math.ceil(x1/half)),vb=Math.min(height-1,Math.ceil(y1/half))
    for(let v=va;v<vb;v++)for(let u=ua;u<ub;u++){
      const i=v*width+u
      visit(i,x(i),y(i))
    }
  }
  function band(a,b,r,action){
    const u=Math.min(a.x,b.x)-r,v=Math.min(a.y,b.y)-r
    const dx=b.x-a.x,dy=b.y-a.y,length=dx*dx+dy*dy
    box(u,v,Math.max(a.x,b.x)+r,Math.max(a.y,b.y)+r,(i,px,py)=>{
      const s=px-a.x,t=py-a.y
      const k=length?Math.max(0,Math.min(1,(s*dx+t*dy)/length)):0
      if((s-dx*k)**2+(t-dy*k)**2<=r*r)action(i)
    })
  }
  const block=i=>{walk[i]=0}
  for(const [name,w,p] of d.water){
    if(name==='Steam main')continue
    for(let j=1;j<p.length;j++)band(asPoint(p[j-1]),asPoint(p[j]),w/2+.3,block)
  }
  // Road embankments, raised boardwalks and culverts are dry. A low
  // timber deck surrounds the ferry shed and the drowned nave is wadeable.
  for(const h of book.plan.houses){
    if(['S07','S11','S06'].includes(h.camera)){
      const r=h.camera==='S07'?6:3
      box(h.x-h.w/2-r,h.y-h.h/2-r,h.x+h.w/2+r,h.y+h.h/2+r,i=>{walk[i]=1})
    }
  }
  for(const a of d.aprons||[])
    box(a.x-a.w/2,a.y-a.h/2,a.x+a.w/2,a.y+a.h/2,i=>{walk[i]=1})
  const lanes=O.lanes(g,book.fabric)
  for(const {a,b,id} of lanes){
    const type=g.edges[id].kind
    const r=book.fabric.widths[type]*.5
    band(a,b,Math.max(.48,r-.35),i=>{walk[i]=1;road[i]=type==='rail'?0:1})
  }
  // Erode each side by at least the same envelope used indoors.
  const margin=.35+Math.SQRT2*half*.5
  for(const lot of [...d.exits,...book.fabric.parcels,...book.fabric.yards])
    for(const [x,y,u,v] of lot.walls)band({x,y},{x:u,y:v},margin+.21,block)
  for(const s of book.blocks)band(s,s,s.r+margin,block)
  for(const h of book.plan.houses){
    const r=Math.hypot(h.w,h.h)/2+margin
    box(h.x-r,h.y-r,h.x+r,h.y+r,(i,x,y)=>{
      if(O.boxGap(h,{x,y})<margin)block(i)
    })
  }
  for(let i=0;i<height;i++)walk[i*width]=walk[(i+1)*width-1]=0
  walk.fill(0,0,width);walk.fill(0,count-width)
  return {walk,road}
}
// Check a swept segment. On diagonal steps both side neighbours must
// be clear. A clipped corner on a 0.5 metre grid can hide a whole post.
function open(walk,a,b){
  const n=Math.ceil(Math.max(Math.abs(x(a)-x(b)),Math.abs(y(a)-y(b)))*6)
  let prev=a
  for(let t=1;t<=n;t++){
    const i=pos([x(a)+(x(b)-x(a))*t/n,y(a)+(y(b)-y(a))*t/n])
    if(!walk[i])return false
    const step=i%width-prev%width
    if(step&&i-prev!==step&&(!walk[prev+step]||!walk[i-step]))return false
    prev=i
  }
  return true
}
function route(parent,walk,goal){
  if(!parent[goal])return
  const raw=[goal]
  while(parent[raw.at(-1)]!==raw.at(-1))raw.push(parent[raw.at(-1)])
  const line=[]
  for(let i=0;i<raw.length;){
    line.push(at(raw[i]))
    let n=i+1
    while(n+1<raw.length&&open(walk,raw[i],raw[n+1]))n++
    i=n
  }
  return line
}
function localProof({walk,road}){
  const q=new Uint32Array(count),parent=new Uint32Array(count)
  let read,tail
  const insert=(v,p)=>{q[tail++]=v;parent[v]=p}
  const begin=()=>{read=tail=0;parent.fill(0)}
  function flood(goal){
    while(read<tail){
      const i=q[read++]
      if(i===goal)break
      for(const k of [i+1,i-1,i+width,i-width])
        if(!parent[k]&&walk[k])insert(k,i)
    }
  }
  function nearest(){
    begin()
    for(let i=0;i<count;i++)if(road[i]&&walk[i])insert(i,i)
    flood(-1)
    return p=>route(parent,walk,pos(p))
  }
  function approach(start,door){
    begin()
    const from=pos(start),to=pos(door)
    if(!walk[from])return
    insert(from,from);flood(to)
    return route(parent,walk,to)?.reverse()
  }
  return {approach,nearest}
}
function wayOut(h,p,door){
  const [u,v]=Walk.doorPoint(p,door)
  const a=h.angle+p.turn*90
  const pt=([x,y])=>{
    const q=O.world({...h,angle:a},x-p.w/2,y-p.h/2)
    return [q.x,q.y].map(t=>+t.toFixed(2))
  }
  return {gate:pt([u,v]),outside:pt(Walk.doorPoint(p,door,-1.25))}
}
const length=p=>p.slice(1).reduce((m,[u,v],i)=>m+Math.hypot(u-p[i][0],v-p[i][1]),0)
function audit(g,book,report=false){
  const frames=Frames.nodes(g,book)
  const {approach,nearest}=localProof(ground(g,book))
  const lane=nearest()
  const fronts=[],arrivals={},errors=[]
  for(const h of book.plan.houses){
    if(h.camera)continue
    // One working entrance along the frontage nearest the street.
    const options=[]
    for(const sign of [-1,1])for(const u of [-.27,0,.27])for(const long of [true,false]){
      const q=O.world(h,long?u*h.w:sign*(h.w*.5+1.25),long?sign*(h.h*.5+1.25):u*h.h)
      const deck=O.world(h,long?u*h.w:sign*h.w*.5,long?sign*h.h*.5:u*h.h)
      const attempt=lane([q.x,q.y])
      if(attempt)options.push([[+deck.x.toFixed(2),+deck.y.toFixed(2)],...attempt])
    }
    options.sort((a,b)=>length(a)-length(b))
    if(options.length)fronts.push(options[0])
    else errors.push('No frontage '+h.id)
  }
  for(const pin of frames){
    const h=pin.building,inside=Walk.trace(pin)
    const [base]=inside.plans
    const doors=base.doors.map(d=>wayOut(h,base,d))
    const links=doors.map(({gate,outside},i)=>{
      const span=lane(outside)
      if(!span)errors.push(pin.id+' blocked outside '+base.doors[i].label+' at '+outside.join(','))
      return span?[gate,...span]:[]
    })
    arrivals[pin.id]={links,doors}
  }
  for(const pin of frames){
    const data=arrivals[pin.id],{gate,outside}=data.doors[0]
    const start=[pin.x,pin.y]
    const path=approach(start,outside)
    if(!path){errors.push(pin.id+' no entry');continue}
    path[0]=start
    data.path=[...path,gate]
    if(report)console.log(pin.id,'approach',Math.round(length(data.path))+'m',path.length,'bends')
  }
  if(report)console.log(g.d.name,fronts.length,'fronts',errors)
  else assert.deepEqual(errors,[])
  return {fronts,arrivals}
}
module.exports={audit,wayOut}
if(require.main===module){
  for(const book of Object.values(require('./survey').results))
    audit(R.map(book.d),book,true)
}
