// The district exporter writes walls as stepped, rotated slabs. Both map
// renderers must audit each slab against the same triangles and orientation.
'use strict'
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const mesh=k=>({Y:'switchyard',B:'breakwater',M:'meridian',H:'highcross',P:'blackpine'})[k]+'.bin.gz'
function index(source,k){
  const meta=JSON.parse(fs.readFileSync(path.join(source,k+'.json')))
  assert.equal(meta.key,k)
  meta.sha256=createHash('sha256').update(fs.readFileSync(path.join(source,mesh(k)))).digest('hex')
  assert(meta.lots.length>48)
  assert.equal(new Set(meta.lots.map(p=>p.id)).size,meta.lots.length)
  for(const p of meta.lots){
    const [a,b,c]=p.plan
    p.theta=Math.atan2(b[1]-a[1],b[0]-a[0])
    p.w=Math.hypot(a[0]-b[0],a[1]-b[1])
    p.d=Math.hypot(b[0]-c[0],b[1]-c[1])
    p.access=p.doors.length?'interior':'sealed'
    const extent=k==='P'?2.25:k==='H'?2.125:1
    assert(p.plan.every(([x,z])=>Math.abs(x)<200*extent&&Math.abs(z)<208*extent))
    // A shop awning can skew the visual bounding box. Roofs, doors
    // and room picking use the centre of the actual wall rectangle.
    p.x=(c[0]+a[0])/2
    p.z=(c[1]+a[1])/2
  }
  return meta
}
function slabs(info){
  // Validate each component of a stepped footprint. A courtyard or
  // recess can expose a street even when all four outside corners fit.
  return info.lots.flatMap((p,group)=>p.solids.map(([x,z,w,d],i)=>
    [group,p.id+'_'+i,x,z,w,d,p.theta,p.access].join(' ')))
}
const input=lots=>[lots.length,...lots].join('\n')+'\n'
function survey(info){
  const key=info.key
  // The street batch includes both wooden props and leaves in material 13.
  const crowns=info.props.filter(p=>['wind-pine','ash','pollard','apple'].includes(p[3]))
    .map(([x,z,,type,s])=>[x,z,s*(type==='wind-pine'?2.25:3.55)].join(' '))
  const podiums=key==='H'?input(info.podiums.map(p=>p.join(' '))):''
  let works=''
  if(key==='P'){
    // The saw-tooth, barrel and monitor roofs are separate from the
    // normal three-metre tar slabs. Include their eave audit and the
    // actual openings in the structure, including side loading bays.
    const {halls,layouts}=info.works
    assert.equal(layouts.length,halls.length)
    const bays=halls.map(([area,,x,z,w,d,,bearing],i)=>{
      const {sector,eave,doors}=layouts[i]
      assert.equal(area,sector)
      assert(doors.length>=4)
      return [x,z,w,d,eave,bearing*Math.PI/180].join(' ')
    })
    const access=info.lots.flatMap(p=>p.doors.map(([x,z,w,,u,v])=>[x,z,w,u,v]))
    for(const l of layouts)access.push(...l.doors)
    works=input(bays)+input(access.map(a=>a.join(' ')))
  }
  const plants=key==='H'||key==='P'?input(info.compounds.map(([, [x,z,w,d,theta]])=>
    [x,z,w,d,theta*Math.PI/180].join(' '))):''
  const cordon=key==='H'||key==='P'?input(info.perimeter.map(point=>point.join(' '))):''
  return input(slabs(info))+input(crowns)+podiums+works+plants+cordon
}
module.exports={index,mesh,slabs,input,survey}
