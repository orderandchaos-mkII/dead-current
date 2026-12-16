// Offline north/south connectivity checks. Test closures are synthetic.
// The district bake contains no switch, lock or invisible gate volume.
'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs')
const path=require('node:path')
const city=require('../tools/world.cjs')
const shots=fs.readFileSync(path.join(__dirname,'tour.hpp'),'utf8')
const extent=85.5,step=.25,n=2*extent/step+1
const index=({x,z})=>Math.round((x+extent)/step)+n*Math.round((z+extent)/step)
function flood(W,closed,sealMill=false,radius=.48){
  const occupied=new Uint8Array(n*n)
  const walls=W.walls.filter(b=>!b.y).concat(W.trees,W.doors[1],W.doors[6])
  if(sealMill)walls.push(W.doors[2])
  for(const p of closed)walls.push({x:p.x,z:p.z,w:p.w,d:.42})
  // Every cardinal move is shorter than the margin on either side of
  // even the thinnest obstacle. No diagonals or skipped corner cells.
  for(const {x,z,w,d} of walls){
    const lo=(a,s)=>Math.max(0,Math.ceil((a-s/2-radius+extent)/step))
    const hi=(a,s)=>Math.min(n-1,Math.floor((a+s/2+radius+extent)/step))
    const a=lo(x,w),b=hi(x,w)
    if(a>b)continue
    for(let j=lo(z,d);j<=hi(z,d);j++)occupied.fill(1,j*n+a,j*n+b+1)
  }
  const start=index(W.spawns[0]),queue=new Int32Array(n*n)
  let count=0
  const visit=i=>{if(!occupied[i]){queue[count++]=i;occupied[i]=2}}
  visit(start)
  for(let j=0;j<count;j++){
    const i=queue[j]
    if(i%n)visit(i-1)
    if(i%n<n-1)visit(i+1)
    if(i>=n)visit(i-n)
    if(i<n*(n-1))visit(i+n)
  }
  return p=>{
    const i=index(p)
    for(let z=-1;z<=1;z++)for(let x=-1;x<=1;x++)
      if(occupied[i+z*n+x]===2)return true
    return false
  }
}

for(const silt of [false,true]){
  const W=silt?city.createSilt():city
  const {crossings,spawns,exits,caches,homes,doors}=W
  const fixed=W.walls.filter(b=>!b.y).concat(W.trees)
  assert.equal(crossings.length,6)
  const approaches=doors.flatMap(p=>[{x:p.x,z:p.z+1},{x:p.x,z:p.z-1}])
  const required=spawns.concat(exits,caches,homes,approaches)
  const name=silt?'Silt Marsh':'Kestrel'
  function verify(closed,sealMill=false){
    const reached=flood(W,closed,sealMill)
    for(const p of required)
      assert(reached(p),name+' unreachable '+JSON.stringify(p)+' with '+closed.length+' closures')
  }
  verify([])
  for(const cut of crossings){
    assert(W.roads.at(cut.x,cut.z),'unmarked crossing')
    for(let dz=-1.25;dz<=1.25;dz+=.125)
      for(const dx of [-.43,0,.43]){
        const p={x:cut.x+dx,z:cut.z+dz}
        assert(!fixed.some(b=>W.inside(p,b,.48)),'narrow cut '+JSON.stringify(p))
      }
    verify([cut])
    // Each outdoor crossing alone must still connect all protected points.
    verify(crossings.filter(a=>a!==cut),!silt)
  }
  if(!silt)verify(crossings) // The interior route through Spindle.
  const sealed=flood(W,crossings,!silt,.36)
  assert(!sealed(spawns[2]),name+' perimeter bypass')
  // Three arrivals on each bank. Both guaranteed exits are on the far side.
  assert.deepEqual(spawns.map(sealed),[true,false,false,false,true,true])
  for(const start of spawns) {
    const across=exits.filter(e=>sealed(start)!==sealed(e))
    assert.equal(across.length,2)
    for (const e of across) assert(Math.hypot(e.x-start.x,e.z-start.z)>80)
  }
  assert.deepEqual(exits.map(sealed),[false,true,false,true])
  let cameras=0
  const barrier=W.walls.filter(b=>b.boundary&&!b.y)
  for(const group of shots.split(/shoot\((?=[01],\{)/)){
    if(group[0]!==String(+silt))continue
    for(const shot of group.matchAll(/\{"([^"]+)",\{([0-9.\-]+)f?,([0-9.\-]+)f?\},\{([0-9.\-]+)f?,([0-9.\-]+)f?\}/g)){
      const [x,z,X,Z]=shot.slice(2).map(Number)
      assert(!fixed.some(b=>W.inside({x,z},b,.36)),'obstructed camera '+shot[1])
      const samples=Math.ceil(Math.hypot(X-x,Z-z)/.075)
      for(let i=0;i<=samples;i++){
        const p={x:x+(X-x)*i/samples,z:z+(Z-z)*i/samples}
        assert(!barrier.some(b=>W.inside(p,b,.06)),'obstructed view '+shot[1])
      }
      cameras++
    }
  }
  assert(cameras>=(silt?20:40),'missing camera data')
  console.log(name+', '+required.length+' reachable locations, '+cameras+' clear views and six independent crossings')
}
