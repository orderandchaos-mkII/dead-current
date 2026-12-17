// The waterway is older than the factories. Reserve transport corridors,
// then cut the property lines at real entries. No freestanding fence scatter.
'use strict'
const assert=require('node:assert/strict')
const R=require('./routes.js')
const lots={
  K:[
    ['Mesh','The transmitter earth mat follows the mesh perimeter. The van entrance has a sliding gate. A missing bay under the trays lets workers crawl out.'],
    ['Brick','The works owns the boiler yard. Cut the fire door into a brick pier and put the press delivery opening opposite the loading face.'],
    ['Concrete','Bonded freight needs a controlled lorry entrance and wicket. The third opening is a forklift strike with tyre marks through broken concrete.'],
    ['Earth','Retain the high ground with a concrete wing wall. The ambulance ramp gets a clean break. The pipe trench exits under the lip.'],
    ['Wire','A strained paddock fence returns into the tractor gate. The back stile and the collapsed hay chute are on opposite corners.'],
    ['Block','End the pavement at the old bus stop. The rear delivery wall turns down the alley, with a service gate and a low escape past the bins.'],
    ['Flood wall','The wall protects the electrical bay. The pipe runs through a cast collar. A stair leads to each side of the outlet.']
  ],
  S:[
    ['Stone','The old burial boundary sits on the last dry crown. A wicket faces the causeway. A flood has taken two short lengths of stone.'],
    ['Flood wall','The retaining wall follows the motor platform on the high side of the intake. The service ramp and two inspection stairs clear it.'],
    ['Wire','The windpump serves the old pasture. Keep the wire taut between straining posts with a wide loading gate, a stile and a failed corner.'],
    ['Concrete','Separate the clinic yard from the wheel pit. The stair at the far end goes below the chain. The first aid door faces the ramp.'],
    ['Split rail','The hedge and split rails follow a former orchard. The drive bends at the porch, with a garden gate and a rotted rail at the cellar.'],
    ['Log crib','The skidway runs downhill to the boom. Stop the crib wall at the loading ramp and provide steps behind the bark shed.'],
    ['Rail','A timber handrail belongs along the raised edge of the pier. Break it at the winch, landing and short stairs down to the slip.']
  ]
}
const sizes={road:7.2,service:5.2,rail:4.3,track:3.6,board:1.8,path:1.35}
const xy=([x,y])=>({x,y})
const rd=v=>Math.round(v*100)/100
function transport(g){
  const {d,edges}=g
  for(const e of edges)e.width=sizes[e.kind]
  const station=d.key==='K'?{id:'pump',name:'Floodplain service station',image:'../../art/districts/kestrel/forecourt.png'}:null
  return {routes:d.network.routes,station,kind:edges.map(e=>e.kind),widths:sizes}
}
function enclose(g,a,i){
  const [material,detail]=lots[g.d.key][i]
  // Each existing building stays at its original scale. Reserve a
  // forecourt and setback, then cut real fence spans at access points.
  const w=a.size[0]/2+8,h=a.size[1]/2+8
  const corners=[[-w,-h],[w,-h],[w,h],[-w,h],[-w,-h]].map(([x,y])=>[a.x+x,a.y+y])
  const openings=[]
  const parcel=g.nodes[a.id]
  for(const other of parcel.edges){
    const e=g.edges[other],path=e.path.map(xy)
    let found=false
    for(let j=1;!found&&j<path.length;j++){
      const p=path[j-1],q=path[j]
      const dx=q.x-p.x,dy=q.y-p.y
      const tx=dx===0?Infinity:(a.x+Math.sign(dx)*w-p.x)/dx
      const ty=dy===0?Infinity:(a.y+Math.sign(dy)*h-p.y)/dy
      if(Math.min(tx,ty)>1)continue
      const side=tx<ty?(dx>0?1:3):(dy>0?2:0)
      const u=Math.min(tx,ty)
      const x=p.x+u*dx,y=p.y+u*dy
      const role=e.kind==='path'?'foot':'service'
      const r=(e.width/2+(role==='service'?1.1:.75))*Math.hypot(dx,dy)/Math.abs(tx<ty?dx:dy)
      openings.push({side,role,x:rd(x),y:rd(y),r:rd(r),edge:e.id})
      found=true
    }
    assert.ok(found,'Path ends in lot '+a.id)
  }
  const walls=[]
  for(let s=0;s<4;s++){
    const u=xy(corners[s]),v=xy(corners[s+1])
    const length=R.gap(u,v),dx=(v.x-u.x)/length,dy=(v.y-u.y)/length
    const emit=(start,end)=>{
      if(end-start<1.6)return
      walls.push([rd(u.x+start*dx),rd(u.y+start*dy),rd(u.x+end*dx),rd(u.y+end*dy)])
    }
    let cursor=0
    for(const o of openings.filter(o=>o.side===s).sort((p,q)=>R.gap(p,u)-R.gap(q,u))){
      const t=R.gap(o,u)
      emit(cursor,t-o.r);cursor=Math.max(cursor,t+o.r)
    }
    emit(cursor,length)
  }
  // A diagonal driveway can also clip the return of the adjacent wall.
  // Trim the corner back to a complete panel clear of the running lane.
  const trim=[]
  const paths=g.edges.filter(e=>e.path.some(([x,y])=>Math.hypot(x-a.x,y-a.y)<90)).flatMap(e=>
    e.path.slice(1).map((p,j)=>[xy(p),xy(e.path[j]),e.width/2+.62]))
  for(const [x,y,u,v] of walls){
    const l=Math.hypot(u-x,v-y),n=Math.ceil(l*10)
    const p=t=>({x:x+(u-x)*t/n,y:y+(v-y)*t/n})
    let from
    for(let j=0;j<=n+1;j++){
      const b=p(j)
      if(j<=n&&paths.every(([q,r,width])=>R.lineGap(b,q,r)>width)){
        from??=j
        continue
      }
      if(from!==undefined&&(j-1-from)*l/n>=1.6){
        const q=p(from),r=p(j-1)
        trim.push([q.x,q.y,r.x,r.y].map(rd))
      }
      from=undefined
    }
  }
  assert.equal(openings.length,3)
  return {id:a.id,w,h,material,detail,walls:trim,openings}
}
function clearances(g,parcels,blocks){
  const lanes=g.edges.flatMap(e=>e.path.slice(1).map((p,i)=>({a:xy(e.path[i]),b:xy(p),w:e.width/2})))
  let margin=Infinity,wall=Infinity
  for(const b of blocks){
    for(const l of lanes)margin=Math.min(margin,R.lineGap(b,l.a,l.b)-b.r-l.w)
  }
  assert.ok(margin>.5,'Clip at road verge '+margin)
  for(const parcel of parcels){
    assert.ok(parcel.face!==undefined||parcel.walls.length>=4&&(parcel.apron||parcel.openings.some(o=>o.role==='service')))
    for(const [x,y,u,v] of parcel.walls){
      const n=Math.ceil(Math.hypot(x-u,y-v)*8)
      for(const l of lanes){
        if(Math.min(x,u)>Math.max(l.a.x,l.b.x)+6||Math.max(x,u)<Math.min(l.a.x,l.b.x)-6||
           Math.min(y,v)>Math.max(l.a.y,l.b.y)+6||Math.max(y,v)<Math.min(l.a.y,l.b.y)-6)continue
        // Half the sample interval is a conservative distance bound.
        for(let j=0;j<=n;j++){
          const p={x:x+(u-x)*j/n,y:y+(v-y)*j/n}
          wall=Math.min(wall,R.lineGap(p,l.a,l.b)-l.w-.063)
        }
      }
    }
  }
  assert.ok(wall>.35,'Fence clips lane by '+wall)
  return {wall:Math.floor(wall*100)/100,verge:Math.floor(margin*100)/100}
}
function build(g){
  const lines=transport(g)
  const parcels=g.d.places.map((p,i)=>enclose(g,p,i))
  return {...lines,parcels,...require('./edges.cjs').assemble(g,parcels)}
}
module.exports={build,clearances}
