// Channel, dry decks and undulations. One base for footsteps, nav and mesh.
// A metre square tag field is temporary and belongs to the baker only.
'use strict'
const {C,tint,unit,cross,sub,convert}=require('./mesh.cjs')
const R=require('../../design/maps/routes.js')
const O=require('../../design/maps/structures.cjs')
const clamp=(v,a,b)=>Math.min(b,Math.max(v,a))
const coord=(x,z)=>clamp(Math.floor(z),0,549)*1000+clamp(Math.floor(x),0,999)
function land(ctx){
  const {g,b,d,pins,mesh,block}=ctx
  const side=2048,heights=new Int16Array(513*513),surface=Buffer.alloc(side*side*4)
  for(let i=0;i<surface.length;i+=4)surface[i]=255
  const wet=new Uint8Array(550000)
  const special=new Uint8Array(wet.length),deck=new Uint8Array(wet.length)
  const clear=new Float32Array(wet.length).fill(1)
  const clearAround=(i,t)=>{clear[i]=Math.min(clear[i],clamp(t,0,1))}
  const laneKind={road:1,service:1,track:2,rail:4,path:2,board:3}
  const lanes=O.lanes(g,b.fabric)
  const corridors=ctx.corridors=require('./junctions.cjs').junctions(g,b,lanes)
  // Rasterise paint at native 50 cm texel centres. Distinct channels
  // keep asphalt on top even when a footpath arrives after the road.
  function surveyStrip(a,b,r,channel){
    const u=Math.max(0,Math.floor(2*(Math.min(a.y,b.y)+237-r-1)))
    const v=Math.min(side,Math.ceil(2*(Math.max(a.y,b.y)+237+r+1)))
    const s=Math.max(0,Math.floor(2*(1012-Math.max(a.x,b.x)-r-1)))
    const t=Math.min(side,Math.ceil(2*(1012-Math.min(a.x,b.x)+r+1)))
    const dx=b.x-a.x,dy=b.y-a.y,n=dx*dx+dy*dy
    if(n<1e-8)return
    for(let j=s;j<t;++j)for(let i=u;i<v;++i){
      const x=1012-(j+.5)*.5-a.x,y=(i+.5)*.5-237-a.y
      const p=clamp((x*dx+y*dy)/n,0,1)
      const w=clamp((r+.32-Math.hypot(x-p*dx,y-p*dy))/.55,0,1)
      const k=(i+j*side)*4+channel
      surface[k]=Math.max(surface[k],Math.round(w*255))
    }
  }
  ctx.surveyStrip=surveyStrip
  function band(a,b,r,action){
    const x0=Math.max(0,Math.floor(Math.min(a.x,b.x)-r)),z0=Math.max(0,Math.floor(Math.min(a.y,b.y)-r))
    const x1=Math.min(999,Math.ceil(Math.max(a.x,b.x)+r)),z1=Math.min(549,Math.ceil(Math.max(a.y,b.y)+r))
    const dx=b.x-a.x,dz=b.y-a.y,n=dx*dx+dz*dz
    for(let z=z0;z<=z1;z++)for(let x=x0;x<=x1;x++){
      const xx=x+.5-a.x,zz=z+.5-a.y
      const t=n?clamp((xx*dx+zz*dz)/n,0,1):0
      const l=Math.hypot(xx-dx*t,zz-dz*t)
      if(l<=r)action(z*1000+x,l,x,z)
    }
  }
  for(let z=0;z<550;z++){
    const [x0,x1]=R.banks(d,z+.5)
    wet.fill(1,z*1000+Math.floor(x0),z*1000+Math.ceil(x1))
    clear.fill(0,z*1000+Math.floor(x0)-4,z*1000+Math.ceil(x1)+4)
    for(let x=0;x<35;x++){
      clearAround(z*1000+Math.floor(x0)-4-x,x/30)
      clearAround(z*1000+Math.ceil(x1)+4+x,x/30)
    }
  }
  for(const [name,width,pts] of d.water)if(name!=='Steam main'){
    for(let i=1;i<pts.length;i++){
      const [x,y]=pts[i-1],[u,v]=pts[i]
      band({x,y},{x:u,y:v},width/2+24,(j,t)=>{
        if(t<=width/2)wet[j]=1
        clearAround(j,(t-width/2-4)/20)
      })
    }
  }
  for(const p of pins){
    const {x,y,w,h}=p.building
    const r=p.id==='S07'?6:3
    if(['S06','S07','S11'].includes(p.id))
      for(let z=Math.floor(y-h/2-r);z<y+h/2+r;z++)for(let u=Math.floor(x-w/2-r);u<x+w/2+r;u++)
        deck[coord(u,z)]=3
  }
  for(const a of d.aprons){
    for(let z=Math.floor(a.y-a.h/2);z<a.y+a.h/2;z++)
      for(let x=Math.floor(a.x-a.w/2);x<a.x+a.w/2;x++)deck[coord(x,z)]=3
  }
  require('./waterfront.cjs').deck(ctx,wet,deck)
  require('./waterfront.cjs').grade(ctx,band,clearAround)
  function flatten(p,r){
    band(p,p,r+19,(i,t)=>clearAround(i,(t-r)/19))
  }
  // Keep a flat shoulder under service doors without levelling an entire
  // city block beside the long side of a narrow warehouse.
  for(const h of b.plan.houses){
    const a=h.angle*Math.PI/180,c=Math.cos(a),s=Math.sin(a)
    band(h,h,Math.hypot(h.w,h.h)/2+8,(i,t,x,z)=>{
      const u=x+.5-h.x,v=z+.5-h.y
      const edge=Math.max(Math.abs(u*c+v*s)-h.w*.5,Math.abs(v*c-u*s)-h.h*.5)
      clearAround(i,(edge-(h.camera?5:2.7))/6)
    })
  }
  require('./streetscape.cjs').grade(ctx,band,clearAround)
  // Only level the plot itself and the two-metre terrain vertices
  // touching its footprint. Retain slopes between neighbours.
  for(const {x,z:v,w,d,theta} of ctx.pads){
    const c=Math.cos(theta),s=Math.sin(theta),p={x,y:v}
    band(p,p,Math.hypot(w,d)/2+9,(k,t,u,j)=>{
      const a=u-x,b=j-v
      const gap=Math.hypot(Math.max(0,Math.abs(a*c+b*s)-w*.5),Math.max(0,Math.abs(b*c-a*s)-d*.5))
      clearAround(k,(gap-2.84)/6)
    })
  }
  for(const {x,z} of ctx.piers)flatten({x,y:z},3.6)
  for(const {open:[x,y,w,d]} of ctx.program)flatten({x,y},Math.hypot(w,d)/2+1)
  // The maintenance ramp cuts through the orchard bank. Leave a shoulder
  // to see the threshold and the lower edge of the dish on the approach.
  if(ctx.key==='K')band({x:355,y:157},{x:403,y:117},16,(i,t)=>clearAround(i,(t-4.2)/11))
  for(const [x,y] of d.starts)flatten({x,y},6)
  for(const a of [...b.fabric.parcels,...b.fabric.yards,...d.exits])
    for(const [x,y,u,v] of a.walls)band({x,y},{x:u,y:v},20,(i,t)=>clearAround(i,(t-3)/17))
  for(const h of [...g.cache,...b.blocks,...pins,...d.exits])flatten(h,(h.r||1)+4)
  if(ctx.key==='K')flatten({x:388,y:329},11)
  const waterMask=i=>!!wet[i]
  const centreLine=(a,b,kind,r,real=true)=>{
    if(Math.hypot(b.x-a.x,b.y-a.y)<.001)return
    if(kind!==3){
      surveyStrip(a,b,r+(kind===1?.15:0),kind===4?3:kind)
      if(real)ctx.rows.pathSegments.push([...convert(a.x,a.y),...convert(b.x,b.y),r,kind])
    }
    band(a,b,r+23,(i,t,x,z)=>{
      // Paved kerbs carry level stops and lay-bys. Dirt footpaths can
      // climb the crests if the ground is dry and clear of structures.
      if(kind!==2||waterMask(i))clearAround(i,(t-r-(kind===1?5.7:2.75))/17)
      if(t<r+(wet[i]?.58:.42)){
        if(real)deck[i]=Math.max(deck[i],kind)
        if(kind===1||!special[i]||special[i]===2)special[i]=kind
      }
    })
  }
  for(const l of corridors){
    const {a,b:p,type,w}=l
    centreLine(a,p,laneKind[type],w*.5)
    if(l.planks){
      // Timber sound follows the clipped deck. The dirt under the short
      // end ramps continues to the tarmac and cannot overwrite it.
      surveyStrip(a,p,w*.49,2)
      for(const [start,end] of l.planks){
        const gap=Math.min(w*.5,(end-start)/3)
        const u=l.at(start+gap),v=l.at(end-gap)
        ctx.rows.pathSegments.push([...convert(u.x,u.y),...convert(v.x,v.y),w*.5,3])
      }
    }
  }
  // Work clearings cut into the rural verge only where the plan calls
  // for a delivery. The rest of the track can still roll over the fell.
  for(const p of ctx.program)for(const [id,job] of p.calls){
    const e=g.edges[id]
    if(e.kind!=='track'&&e.kind!=='board'&&job!=='ruin')continue
    let dist=e.m*(job==='sign'?.163:job==='lamp'?.82:.48)
    for(let i=1;i<e.path.length;i++){
      const [x,y]=e.path[i-1],[u,v]=e.path[i],len=Math.hypot(x-u,y-v)
      if(dist<len){
        flatten({x:x+(u-x)*dist/len,y:y+(v-y)*dist/len},job==='sign'||job==='lamp'?8:11.2)
        break
      }
      dist-=len
    }
  }
  // Service footpaths, including the route to every non-hero frontage.
  const foot=line=>{
    for(let j=1;j<line.length;j++)centreLine({x:line[j-1][0],y:line[j-1][1]},
      {x:line[j][0],y:line[j][1]},2,.52,false)
  }
  b.access.fronts.forEach(foot)
  for(const row of Object.values(b.access.arrivals)){
    row.links.forEach(foot)
    foot(row.path)
  }
  const tarmac=(x,z)=>special[coord(x,z)]
  const water=(x,z)=>wet[coord(x,z)]
  const deep=(x,z)=>water(x,z)&&!deck[coord(x,z)]
  // A channel is low enough for gunfire and sound to cross freely. Only
  // the ankle-deep edge is wadeable. Merge equal runs to keep nav sparse.
  let runs=new Map()
  for(let z=0;z<=550;z++){
    const next=new Map()
    if(z<550)for(let x=0;x<1000;){
      if(!deep(x,z)){x++;continue}
      const a=x
      while(x<1000&&deep(x,z))x++
      const id=a+'/'+x
      next.set(id,runs.get(id)||{a,b:x,start:z})
    }
    for(const [id,p] of runs)if(!next.has(id))block((p.a+p.b)/2,(p.start+z)/2,p.b-p.a,z-p.start,.02,0,-1)
    runs=next
  }
  // Exact 2 m lattice. Match the native triangle split at the NW-SE
  // diagonal in the rotated coordinate system. Quantise to mesh units.
  const bed=require("./relief.cjs").relief(ctx,clear,band)
  const index=(x,z)=>(1012-x)/2*513+(z+237)/2
  for(let z=-237;z<=787;z+=2)for(let x=-12;x<=1012;x+=2){
    const k=coord(x,z)
    heights[index(x,z)]=z>565?0:4*Math.round(64*bed[k])
  }
  function h(x,z){return heights[index(x,z)]/256}
  function height(x,z){
    if(z>565)return 0
    const i=Math.ceil(x*.5)*2,j=Math.floor((z+1)*.5)*2-1
    const u=(z-j)/2,v=(i-x)/2
    const a=h(i,j),d=h(i-2,j+2)
    return u>=v?a+(h(i,j+2)-a)*u+(d-h(i,j+2))*v:a+(d-h(i-2,j))*u+(h(i-2,j)-a)*v
  }
  const shadow=(x,z,w,d,r=1.65,level=.39)=>{
    const x0=Math.max(0,Math.floor((z+237-d/2-r)*2)),x1=Math.min(side-1,Math.ceil((z+237+d/2+r)*2))
    const z0=Math.max(0,Math.floor((1012-x-w/2-r)*2)),z1=Math.min(side-1,Math.ceil((1012-x+w/2+r)*2))
    for(let j=z0;j<=z1;j++)for(let i=x0;i<=x1;i++){
      const dx=Math.max(0,Math.abs((i+.5)*.5-237-z)-d*.5),dz=Math.max(0,Math.abs((j+.5)*.5-1012+x)-w*.5)
      const k=(j*side+i)*4
      surface[k]=Math.min(surface[k],Math.round(255*(level+(1-level)*Math.hypot(dx,dz)/r)))
    }
  }
  for(let z=-49;z<597;z+=40)for(let x=-10;x<1010;x+=40){
    mesh.begin(0,'relief')
    for(let v=z;v<z+40;v+=2)for(let u=x;u<Math.min(x+40,1010);u+=2){
      const waterHere=deep(u+1,v+1)||water(u+1,v+1)&&deck[coord(u+1,v+1)]===5
      const a=[u,h(u,v),v],b=[u+2,h(u+2,v),v],c=[u+2,h(u+2,v+2),v+2],e=[u,h(u,v+2),v+2]
      const col=waterHere?C.water:[.122,.164,.142],material=waterHere?6:2
      mesh.tri(a,e,b,col,unit(cross(sub(e,a),sub(b,a))),material)
      mesh.tri(b,e,c,col,unit(cross(sub(e,b),sub(c,b))),material)
    }
  }
  Object.assign(ctx,{surface,heights,height,shadow,lanes,band,tarmac,water,deep,deck})
}
module.exports={land,coord}
