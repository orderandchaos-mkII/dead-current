// Extract just the room plan. The public atlas labels a search by its pin
// and the offline comparison by the container name. Both share one drawing.
'use strict'
const assert=require('node:assert/strict')
function furnished(l, label){
  const id=l.address
  const {stair,circulation:stairs}=l.floors[0]
  assert.ok(stairs&&stairs.runs.length,id)
  const [x,z,w,d]=stair
  const [[a,b],[u,v],width]=stairs.runs[0]
  const q=(Math.round(Math.atan2(u-a,b-v)*2/Math.PI)+4)%4
  const [sx,sz]=l.floors[0].size
  const {runs,holes,guards,risers,landing,departure,arrivals,form,lift}=stairs
  const entrances=l.floors[0].edges.filter(e=>e[2]==='door').map(([p,n])=>[...p,...n])
  const levels=l.floors.map(f=>{
    assert.deepEqual(f.circulation.runs,runs,id)
    const kit=[],solid=[...f.leaves]
    f.kit.forEach((r,i)=>{
      if(['partition','door-return'].includes(f.models[i]))solid.push(r)
      else kit.push(r)
    })
    const walls=[]
    const edges=f.edges.map(([p,n,kind,w])=>[p,n,kind==='door'?w:0])
    for(const [[x,y],[nx,ny],gap] of [...f.walls,...edges]){
      const [tx,ty]=[ny,-nx]
      const len=gap>0?gap/2:0
      if(len===0)walls.push([x-tx*1.5,y-ty*1.5,x+tx*1.5,y+ty*1.5])
      else for(const s of [-1,1])walls.push([x+tx*1.5*s,y+ty*1.5*s,x+tx*len*s,y+ty*len*s])
    }
    const stock=f.stock.map(([i,p,approach])=>[...p,...approach,label(i)])
    return {kit,solid,walls,equipment:f.equipment,stock}
  })
  return {spec:[form.toLowerCase(),stairs.use.toLowerCase(),width-.2,x-sx/2,z-sz/2,q],
    size:[sx,sz],entrances,bounds:[w,d],route:{form,runs,holes,guards,risers,landing,departure,arrivals,lift},levels}
}
module.exports={furnished}
