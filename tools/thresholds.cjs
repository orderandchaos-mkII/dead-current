// Anchor each threshold to the road end. Same local frame for the
// imported mesh, physical footings and individual live signal lens.
'use strict'
const {crossings}=require('./facades.cjs')
const kits=[
  ['pine-rail','flood-wheel','east-davit','farm-crossing'],
  ['dredge','reed-punt','east-sluice','pyre-gap']
]
const approaches={
  'pine-rail':'rail-bed','flood-wheel':'flood-sills','east-sluice':'sluice-banks',
  'dredge':'dredge-base','reed-punt':'reed-mooring'
}
function place(exits,trees,bushes,inside,block,silt){
  if(exits.length!==4)throw Error('Incomplete crossing kit')
  for(const [i,e] of exits.entries()){
    const cross=!silt&&i===2,side=i===0?1:-1,mesh=kits[+silt][i]
    const kit=crossings[mesh]
    if(!kit||!kit.floor.length||kit.lamp.length!==3)throw Error('Invalid threshold '+mesh)
    const at=(u,d)=>cross?{x:e.x+side*d,z:e.z-side*u}:{x:e.x+side*u,z:e.z+side*d}
    const [a,h,b]=kit.lamp,globe=at(a,b)
    Object.assign(e,{mesh,cross,side,lamp:[globe.x,h,globe.z]})
    const timber=[]
    const extra=approaches[mesh]
    const footings=extra?kit.floor.concat(crossings[extra].floor):kit.floor
    for(const [u,d,w,t,height,y=0] of footings){
      const {x,z}=at(u,d)
      if(![x,z,w,t,height,y].every(Number.isFinite)||Math.min(w,t,height)<=0||y<0)
        throw Error('Bad footprint for '+mesh)
      const span=cross?t:w,depth=cross?w:t
      const rect={x,z,w:span,d:depth}
      if(!y)timber.push(rect)
      block(x,z,span,depth,height,'crossing',y)
    }
    // Trim only the footings and the narrow sightline at the bend in
    // the logging trail. Do not reroll trees in the rest of the district.
    if(mesh==='dredge')timber.push({x:e.x+5.2,z:e.z+.36,w:3.14,d:1.36})
    if(mesh==='east-davit')timber.push({x:e.x+3.92,z:e.z,w:2.41,d:2.81})
    if(mesh==='pine-rail')timber.push({x:e.x,z:e.z-6.698,w:2.616,d:5.844})
    if(mesh==='pyre-gap')timber.push({x:e.x-1.91,z:e.z-6.74,w:.53,d:1.15})
    for(const stand of [trees,bushes]){
      for(let j=stand.length-1;j>=0;--j){
        if(timber.some(rect=>inside(stand[j],rect,.66)))stand.splice(j,1)
      }
    }
  }
}
function draw(world,silt,relief,tri){
  for(const e of world.exits){
    relief(tri,e.mesh,e.x,0,e.z,e.side,1,1,1,e.cross)
    if(approaches[e.mesh])relief(tri,approaches[e.mesh],e.x,0,e.z,e.side,1,1,1,e.cross)
  }
  // Machinery is mounted directly on the inner wall. Floor contact is
  // defined by the landing and circle origins in the simulation.
  relief(tri,'night-cage',silt?18:0,0,silt?-3.82:-11.18,silt?-1:1)
  if(!silt)relief(tri,'tape-offering',0,.011,43.292)
  const r=world.rooms[0]
  relief(tri,'wax-circle',r.x,.027,r.z-r.d*.5+3.42)
}
module.exports={place,draw}
