// Additional player-height views, all in the district's own coordinate
// system. The native camera still checks the footing and support plane.
'use strict'
const path=require('node:path')
const {districts,keys}=require('./districts.cjs')
const {index}=require('./plates.cjs')
function lenses(key,d=index(key)){
  const route=require(path.join(__dirname,'../../design/maps',districts[key].slug,'frames.cjs'))
  const list=route.map(([id,,address,name,,lens],i)=>{
    const [x,z,u,v,pitch,sky,,time,deck]=lens
    return {tag:key+'-feature'+i,name,id,address,eye:[x,z,u,v,pitch,sky,time,deck]}
  })
  for(const [i,[,name,x,z]] of (d.works?.halls||[]).entries()){
    // Wide bays put a legible piece of sky behind the machinery. Pick a
    // door in the actual wall rather than the centre of the bounding box.
    const [u,v]=[...d.works.layouts[i].doors].sort((a,b)=>b[2]-a[2])[0]
    const length=Math.hypot(x-u,z-v)
    const eye=[u+2.6*(x-u)/length,v+2.6*(z-v)/length,x,z,.083,1,1700,0]
    list.push({tag:key+'-hall'+i,name,eye})
  }
  return list
}
function table(){
  return keys.flatMap(key=>lenses(key)).map(r=>[r.tag,...r.eye].join(' ')).join('\n')+'\n'
}
module.exports={lenses,table}
