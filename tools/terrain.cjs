// Bake once, in metres. The renderer and the simulation sample these same
// quantized triangle planes, including where a room cuts into a hillside.
'use strict'
const fs=require('node:fs')
const edge=100,step=2,last=2*edge/step,stride=last+1
const clamp=(n,lo,hi)=>Math.min(hi,Math.max(n,lo))
const grid=n=>clamp((n+edge)/step,0,last)

// (centre x, centre z, x/z radii, height). Anchor the large forms by
// hand so each district has a different skyline and different covered routes.
const kestrel=[
  [-76,25,17,24,8.1],[-62,53,14,10,4.9],[-35,63,12,21,6.7],
  [-72,-47,12,24,7.2],[-40,-74,15,10,6.3],[-26,-43,11,16,4.9],
  [-55,-23,17,7,-1.8],[-22,20,14,10,3.6],[16,44,10,19,3.8],
  [24,79,15,17,5.8],[44,-73,14,22,6.2],[76,-39,15,30,8.6],
  [55,-20,12,16,-1.9],[13,-14,12,11,2.9]
]
const marsh=[
  [-77,52,22,15,7.8],[-72,7,12,25,5.2],[-51,12,16,10,-2.1],
  [-34,52,25,9,5.4],[-40,-11,17,12,5.9],[-76,-37,14,24,8.7],
  [-30,-65,19,19,8.4],[-9,-78,12,9,4.4],[21,74,15,20,5.9],
  [48,-71,25,16,7.5],[67,-44,15,24,7.7],[35,-24,16,16,3.1],
  [59,-17,12,10,-1.6],[17,15,13,11,3.6]
]
module.exports=function terrain(W,silt) {
  // Lock every corner of every cell touched by a foundation, not just
  // vertices inside it. This also levels non-grid-aligned door thresholds.
  const flat=new Uint8Array(stride*stride)
  function level({x,z,w,d},margin) {
    const x0=Math.floor(grid(x-w/2-margin)),x1=Math.ceil(grid(x+w/2+margin))
    const z0=Math.floor(grid(z-d/2-margin)),z1=Math.ceil(grid(z+d/2+margin))
    for(let j=z0;j<=z1;j++)flat.fill(1,j*stride+x0,j*stride+x1+1)
  }
  for(const room of W.rooms)level(room,1)
  for(const door of W.doors)level(door,1.8)
  if(!silt)level(W.apron,.5)
  // Ground caches are rigid. A case standing just beyond its container
  // needs the same level base on both sides of its hinge.
  for(const cache of W.caches)if(!cache.fixture)
    level({...cache,w:cache.kind==='Body'?2.16:1,d:.68},.04)
  for(const wall of W.walls){
    if(wall.y||wall.kind==='post')continue
    if(wall.asset==='phone-booth'||wall.asset==='bus-shelter'||wall.asset==='cellar-doors'){
      level(wall,.34)
      continue
    }
    if(wall.kind==='fixture'&&Math.max(wall.w,wall.d)<3)continue
    if(wall.kind==='ruin'||wall.w*wall.d>=2||Math.max(wall.w,wall.d)>=3)level(wall,.15)
  }
  for(const e of W.exits)level({...e,w:8,d:6},.5)
  const heights=new Float64Array(flat.length),ridges=silt?marsh:kestrel
  for(let j=0;j<=last;j++)for(let i=0;i<=last;i++){
    const x=i*step-edge,z=j*step-edge,k=j*stride+i
    const radius=Math.max(Math.abs(x),Math.abs(z))
    // The last lane marking is centred at z=78 and extends nearly 3 m.
    if((x>=30&&z>=0)||(radius<=82&&Math.min(Math.abs(x),Math.abs(z))<=4))
      flat[k]=1
    if(flat[k])continue
    const u=x+2.5*Math.sin(.139*z),v=z+2.1*Math.cos(.173*x)
    let y=.62+.68*Math.sin(.177*u+.108*v)+.44*Math.cos(.239*v-.084*u)
    for(const [cx,cz,rx,rz,h] of ridges){
      const a=(u-cx)/rx,b=(v-cz)/rz
      y+=h*Math.exp(-a*a-b*b)
    }
    // Weathered banks under the west flood barrier. Leave the cuts at
    // their natural grade and feather the shoulders into the two trails.
    for(const bank of W.banks||[]){
      const strength=clamp(Math.min(x-bank.x,bank.X-x)/3.6,0,1)
      const shoulder=clamp(1-Math.abs(z-bank.z)/5.8,0,1)
      y+=1.58*strength*shoulder*shoulder*(3-2*shoulder)
    }
    // A broken skyline surrounds the woods, with a gap over open water.
    const rim=clamp((radius-76)/17,0,1)
    heights[k]=y+rim*rim*(3-2*rim)*(7.5+2.1*Math.sin(.123*u+.171*v))
  }
  // Paved approaches cut shallow terraces into the underlying hills. Start
  // blending past the kerb. Trekking paths can climb the natural grades.
  // The cap is the allowed vertical rise per two-metre grid edge.
  const rise=new Float64Array(flat.length).fill(1)
  for(const {x,z,X,Z,r,kind} of W.roads.segments){
    if(kind!==1&&kind!==4)continue
    const reach=r+4,dx=X-x,dz=Z-z
    const x0=Math.floor(grid(Math.min(x,X)-reach)),x1=Math.ceil(grid(Math.max(x,X)+reach))
    const z0=Math.floor(grid(Math.min(z,Z)-reach)),z1=Math.ceil(grid(Math.max(z,Z)+reach))
    for(let j=z0;j<=z1;j++)for(let i=x0;i<=x1;i++){
      const u=i*step-edge-x,v=j*step-edge-z,k=j*stride+i
      const t=clamp((u*dx+v*dz)/(dx*dx+dz*dz),0,1)
      const beyond=Math.hypot(u-t*dx,v-t*dz)-r
      const blend=clamp((beyond-1.1)/2.9,0,1)
      const slope=kind===1 ? .215 : .28
      rise[k]=Math.min(rise[k],slope+(1-slope)*blend*blend*(3-2*blend))
    }
  }
  // Limit the grade towards each terrace before rounding its crest.
  function grade(){
    function limit(k,l,reach=1) {
      const range=reach*Math.min(rise[k],rise[l])
      const cap=heights[k]*heights[l]<0?Math.max(0,range-Math.abs(heights[l])):Math.abs(heights[l])+range
      heights[k]=clamp(heights[k],-cap,cap)
    }
    for(let j=0;j<=last;j++)for(let i=0;i<=last;i++){
      const k=j*stride+i
      if(i)limit(k,k-1)
      if(j)limit(k,k-stride)
      if(j&&i)limit(k,k-stride-1,Math.SQRT2)
      if(j&&i<last)limit(k,k-stride+1,Math.SQRT2)
    }
    for(let j=last;j>=0;j--)for(let i=last;i>=0;i--){
      const k=j*stride+i
      if(i<last)limit(k,k+1)
      if(j<last)limit(k,k+stride)
      if(j<last&&i<last)limit(k,k+stride+1,Math.SQRT2)
      if(j<last&&i)limit(k,k+stride-1,Math.SQRT2)
    }
  }
  // Repeated directional sweeps let the cap propagate around bends.
  for(let sweep=0;sweep<3;sweep++)grade()
  for(let pass=0;pass<3;pass++){
    const prev=heights.slice()
    for(let j=1;j<last;j++)for(let i=1;i<last;i++){
      const k=j*stride+i
      if(!flat[k])heights[k]=.5*prev[k]+.125*(prev[k-1]+prev[k+1]+prev[k-stride]+prev[k+stride])
    }
  }
  for(let sweep=0;sweep<3;sweep++)grade()
  const samples=Int16Array.from(heights,h=>Math.round(h*256))
  function height(x,z) {
    const u=grid(x),v=grid(z),i=Math.min(last-1,Math.floor(u)),j=Math.min(last-1,Math.floor(v))
    const dx=u-i,dz=v-j,k=j*stride+i,a=samples[k],d=samples[k+stride+1]
    // The diagonal runs from (lo,lo) to (hi,hi). Match src/terrain.hpp.
    if(dx>=dz){
      const b=samples[k+1]
      return (a+(b-a)*dx+(d-b)*dz)/256
    }
    const c=samples[k+stride]
    return (a+(d-c)*dx+(c-a)*dz)/256
  }
  function normal(x,z){
    // Smooth only the lighting normals. The surface remains piecewise planar.
    const a=height(x-step,z)-height(x+step,z),b=height(x,z-step)-height(x,z+step)
    const inv=1/Math.hypot(a,2*step,b)
    return [a*inv,2*step*inv,b*inv]
  }
  function write(path) {
    const rows=['// Baked by tools/terrain.cjs. 101 rows north to south, 1/256 metre units.']
    for(let j=0;j<=last;j++)rows.push(samples.subarray(j*stride,(j+1)*stride).join(',')+',')
    const next=rows.join('\n')+'\n'
    if(!fs.existsSync(path)||fs.readFileSync(path,'utf8')!==next)fs.writeFileSync(path,next)
  }
  return {height,normal,write}
}
