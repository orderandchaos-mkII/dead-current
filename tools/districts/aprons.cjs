// The ground under a loading door, kiosk or open flight of steps has
// a reason to be worn. Use the native footstep capsule as the stencil,
// with the traffic lane on top and a reserved verge beyond the kerb.
'use strict'
const {C,tint,convert}=require('./mesh.cjs')
const {coord}=require('./land.cjs')
const hard=new Set('sub line grid circuit pillar end fuse monitor plant rack racks rings winch tow cold stacked freight container inspection office cabin tower bay steam gantry silo foundry burner boxes shed paper shop trolley bikes letter bottles cooler garage live-booth inspection-post lit-bay site-power refuse recycling rest hold oil-store booth pallets repair weld truck'.split(' '))
const stripes={
  K:[[28,.65],[31,.42],[37,.42],[45,.59],[98,.81],[99,.31],[202,.62],[208,.46],[241,.27]],
  S:[[23,.63],[28,.46],[72,.71],[73,.42],[145,.31],[147,.52],[152,.77],[153,.32],[181,.68],[188,.31]]
}
function aprons(ctx){
  const {mesh,b,key}=ctx
  const pavers=new Uint8Array(550000)
  ctx.paving=(x,z)=>pavers[coord(x,z)]
  function strip(a,b,r,firm=true){
    if(Math.hypot(a.x-b.x,a.y-b.y)<.01)return
    ctx.surveyStrip(a,b,r,firm?3:2)
    ctx.band(a,b,r+.11,i=>{pavers[i]=Math.max(pavers[i],firm?2:1)})
    if(firm)ctx.rows.pathSegments.push([...convert(a.x,a.y),...convert(b.x,b.y),r,1])
  }
  // Corners roll back towards the verge. Radius cannot cut across an
  // inlet under the raised floor at the chapel or at the chain ferry.
  function apron(f,w,d,firm){
    const across=w>=d
    const r=Math.min(w,d)*.5
    const end=Math.max(.07,Math.max(w,d)*.5-r)
    const at=s=>{
      const [x,,y]=f.pt(across?s*end:0,0,across?0:s*end)
      return {x,y}
    }
    strip(at(-1),at(1),r,firm)
  }
  for(const l of ctx.corridors){
    const {a,b,w,paved,deck}=l
    if(!paved||deck)continue
    if(!ctx.yard(a.x,a.y)&&!ctx.yard(b.x,b.y)&&l.type!=='road')continue
    // Continuous sidewalks on town streets. Narrow rural service roads
    // have only a gravel lip where the paving drains into the grass.
    const r=l.type==='road'?1.96:1.49
    strip(a,b,w*.5+r)
  }
  for(const {x,z,angle,w,d,form} of ctx.frontages){
    const f=mesh.frame(x,z,angle*Math.PI/180)
    // Pave up to the roller doors. Behind the salting sheds and net
    // lofts the cart track is still beaten earth.
    apron(f.local(0,d*.5+.7),w+1.6,4.2,true)
    apron(f.local(0,-d*.5),w+.8,1.9,!['net','salt','barn'].includes(form))
  }
  for(const h of b.plan.houses){
    if(['S06','S07','S11'].includes(h.camera)||ctx.water(h.x,h.y))continue
    const farm=h.kind==='farm'||h.kind==='house'
    const shoulder=h.camera?4.84:farm?1.11:2.29
    const f=mesh.frame(h.x,h.y,h.angle*Math.PI/180)
    // Separate strips avoid rounding the entire gable off on big halls.
    for(const s of [-1,1]){
      apron(f.local(s*h.w*.5,0),2*shoulder,h.h+shoulder,!farm)
      apron(f.local(0,s*h.h*.5),h.w+shoulder,2*shoulder,!farm)
    }
  }
  for(const {id,x,z,theta,w,d} of ctx.pads){
    if(['low','gate','gatefarm','timber-run','dry-wall','brick-run','verge-rail','mesh-run','screen','short-screen','compound-wall','pasture','bales','wood','spall','rubble','bore','arch','shell','mill','plots','graves','outfall','windpump'].includes(id))continue
    const r=hard.has(id)?1.9:1.05
    apron(mesh.frame(x,z,theta).local(0,.32*r),w+r*1.06,d+r*1.37,hard.has(id))
  }
  for(const {open:[x,z,w,d,a],name} of ctx.program){
    if(ctx.water(x,z)||['Drowned Chapel','Pine Lodge','Tithe Barn','Intake Bridge'].includes(name))continue
    const firm=ctx.yard(x,z)
    apron(mesh.frame(x,z,a*Math.PI/180),w,d,firm)
  }
  // Town entrances, factory cartways and the shoulders at the foot of
  // each stair. Walk paths further out stay dirt.
  for(const {x,y,id} of ctx.pins){
    if(!'K01 K02 K03 K06 K07 K08 K09 K10 K11 K12 S03 S05 S08 S09 S10 S12'.split(' ').includes(id))continue
    const path=b.access.arrivals[id]?.path
    if(!path)continue
    for(let j=1;j<path.length;j++){
      const [a,z]=path[j-1],[u,v]=path[j]
      strip({x:a,y:z},{x:u,y:v},id==='K03'||id==='S10'?3.25:2.13)
    }
  }
  ctx.crosswalks=[]
  for(const [id,t] of stripes[key]){
    const segments=ctx.corridors.filter(l=>l.id===id&&l.paved&&!l.deck).sort((a,b)=>b.length-a.length)
    const l=segments[0]
    if(!l||l.length<10)continue
    const {w,a,theta,length}=l,mid=length*t
    // A crossing needs a kerb on both sides. Leave at least a metre
    // between the outer bands and an adjoining street or bridge seam.
    let x=0,nearest=Infinity
    for(let i=3.1;i<=length-3.1;i+=.1){
      if(!l.verges.every(v=>v.kerb.some(([a,b])=>i>a+2.32&&i<b-2.32)))continue
      if(Math.abs(i-mid)<nearest){x=i;nearest=Math.abs(i-mid)}
    }
    if(nearest>8)continue
    mesh.begin(0,'crossings')
    const f=mesh.frame(a.x,a.y,theta).local(x,0)
    const n=w>6?10:7,step=(w-.89)/n
    for(let j=0;j<n;j++){
      const v=(j+.5-n*.5)*step
      const paint=tint(C.chalk,.91-.071*((j+id)%4))
      const l=3.14-.17*((j+id)%2)
      const u=.56*Math.sin(j*.8)
      // Two edges, split across the wheel tracks. Retain gaps and chips.
      for(const s of [-1,1]){
        const p=u+s*.035,q=s*l*.5
        const z=v+step*.253
        f.rect([q,.03125,z],[q,.03125,v-.195],[p,.03125,v-.164],[p,.03125,z],paint,3,[0,1,0])
      }
    }
    for(const s of [-1,1]){
      const g=f.local(0,s*(w/2+.872))
      for(let i=-4;i<=4;i++)g.box(i*.356,.014,0,.323,.016,.439,C.gold,13)
      apron(g,3.85,2.09,true)
    }
    const [px,,pz]=f.pt(0,0,0)
    ctx.crosswalks.push([px,pz,w,theta,id])
  }
}
module.exports={aprons}
