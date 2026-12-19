'use strict'
const {C,convert}=require('./mesh.cjs')
function encounters(ctx){
  const {rows,d,g,mesh,near}=ctx
  for(const [i,p] of d.starts.entries()){
    const n=g.nodes['P'+i],edges=n.edges.map(k=>g.edges[k])
    const line=edges[0],aim=line.a===n.id?line.path[1]:line.path.at(-2)
    rows.spawns.push(convert(...p))
    rows.approaches.push(convert(...aim))
  }
  for(const {x,y} of g.cache){
    mesh.begin(0,'dead drops')
    const start=mesh.offset(),f=mesh.frame(x,y)
    f.box(0,-.08,0,.97,.16,.68,C.tar,3)
    f.box(0,.075,0,.93,.045,.63,C.moss,13)
    for(const s of [-1,1])f.box(s*.27,.12,0,.06,.017,.63,C.iron)
    f.box(0,.12,.17,.19,.06,.06,C.rust)
    ctx.put([...convert(x,y),'"Dead drop"',y-275,0,500-x,0,'Pool::Search',start,mesh.offset()-start])
  }
  // Small military stores near the contested buildings. Set the standing
  // point on the accessible floor. Do not encroach on any doorway.
  const extra=['Recorder','WeaponCrate','Locker','WeaponCase','Pod','Service','Files']
  for(const [i,p] of d.places.entries()){
    // The pump technician's drawers belong at the end of the service
    // bench. Keep the route between both sets of stairs open.
    const [x,z]=p.id==='K6'?near(p.x+3.14,p.y-3.42,.49,1):near(p.x+2.13,p.y-2.7,.88,13)
    const f=mesh.frame(x,z)
    ctx.site(f,[0,0],[0,0,.03125],extra[i])
  }
  const open=(x,y,r=1.2)=>{
    const clearOfPads=(u,v)=>ctx.pads.every(p=>Math.hypot(u-p.x,v-p.z)>=Math.hypot(p.w||6,p.d||6)*.5+3.8)
    for(let i=0;i<=96;i++){
      const m=i===0?1:Math.max(16,Math.ceil(i*4.4))
      for(let j=0;j<m;j++){
        const u=x+i*.25*Math.cos(j*2*Math.PI/m),v=y+i*.25*Math.sin(j*2*Math.PI/m)
        if(ctx.clear(u,v,r)&&clearOfPads(u,v))return [u,v]
      }
    }
    return near(x,y,r,24)
  }
  const at=points=>points.map(([x,z])=>convert(...open(x,z,1.2)))
  // 12 Hollow nests: 3 clustered infestations (2-3) on central/marsh routes
  // plus 5 outer flank stalkers so quieter paths still carry dread.
  rows.nests=at(ctx.key==='K'?[
    [468,240],[482,282],[452,296], // Central canal / rail underpass infestation (3)
    [322,364],[344,344],           // Old Mill / south marsh infestation (2)
    [652,356],[674,384],           // Cold Bunker woods / siding infestation (2)
    [264,152],[460,148],[672,144], // North orchard, central ridge, NE ballast stalkers
    [734,434],[264,424]            // SE floodway & SW tithe hedge stalkers
  ]:[
    [488,284],[520,294],[468,314], // Central marsh islands infestation (3)
    [434,382],[404,356],           // Drowned nave / south reedbeds infestation (2)
    [560,200],[530,174],           // North log pond / cut infestation (2)
    [276,134],[292,326],[484,118], // NW fell woods, W-mid orchard, N ridge stalkers
    [678,376],[762,162]            // SE reed ferry marsh & NE mud flats stalkers
  ])
  // Verified rival arrivals on outer roads that reliably trigger early
  // militia-rival exchanges audible across the district without overlapping props.
  if(ctx.key==='K')
    rows.rivals=[[217,226],[229,403],[736,189],[712,317]].map(p=>convert(...p))
  else{
    const [south,east]=[[223,466],[768,322]].map(p=>convert(...near(...ctx.point(p),1.2,24)))
    rows.rivals=[convert(234,213),south,east,convert(735,183)]
  }
  // 12 Visitor haunts grouped in 3 bands of 4 (West, Center, East) so every
  // raid guarantees 3 resident Throughborn spread end-to-end across the map.
  rows.visits=at(ctx.key==='K'?[
    [286,178],[248,296],[334,396],[366,162], // West band (4)
    [436,304],[534,212],[568,346],[484,178], // Center / canal band (4)
    [624,154],[656,280],[736,312],[712,412]  // East band (4)
  ]:[
    [270,214],[318,134],[312,396],[254,338], // West band (4)
    [414,312],[488,224],[536,280],[506,396], // Center / marsh band (4)
    [616,178],[656,376],[738,336],[692,228]  // East band (4)
  ])
  // 10 fixed compound, landmark and street beats (posts 4..13) covering the
  // remaining major rooms (Tithe Barn, Exchange, Pump House / Pine Lodge,
  // Saw Mill, Ferry Shed) plus named industrial yards and town streets.
  const beats=ctx.key==='K'?[
    [358,404,338,428], // Post 4: Tithe Barn / threshing floor
    [704,249,682,263], // Post 5: Exchange / postal court (East stronghold candidate)
    [558,176,534,198], // Post 6: Pump House / settling tanks
    [225,134,248,152], // Post 7: Ice Docks / north freight yard
    [232,355,255,342], // Post 8: Scale Row / south shops
    [395,368,424,376], // Post 9: Old Mill Lane / south-mid approach
    [614,274,646,298], // Post 10: Siding Fan / freight transfer
    [742,138,712,146], // Post 11: East Ferry / ballast ramp
    [746,356,720,342], // Post 12: Dry Dock / shipyard
    [746,258,718,266]  // Post 13: East Town / Market Street
  ]:[
    [360,128,336,114], // Post 4: Pine Lodge / fell clearing
    [654,176,684,164], // Post 5: Saw Mill / log deck (East stronghold candidate)
    [596,396,622,386], // Post 6: Ferry Shed / pontoon head
    [228,178,252,162], // Post 7: Charcoal Row / kiln yard
    [236,378,264,368], // Post 8: Tide Parish / south lane
    [365,246,392,232], // Post 9: Intake Bridge / weir head
    [486,412,520,414], // Post 10: South Causeway / levee road
    [716,134,744,146], // Post 11: NE Mill Ring / east sluice road
    [744,262,716,274], // Post 12: High Street / shopfronts
    [744,420,716,412]  // Post 13: Cannery / landing road
  ]
  rows.watches=beats.map(([x,y,u,v])=>[convert(...near(x,y,1.04,18)),convert(...near(u,v,.7,14))])
  // 6 long-beat crossing and arterial road patrols (posts 14..19, 18-34 m).
  // Surveyed along open street centerlines; 4 of 6 man at raid start so
  // which bridges and corridors are watched shifts every raid.
  const inspections=ctx.key==='K'?[
    [512.9,140.4,530.4,139.8], // Cut0 north canal crossing
    [530.6,211.9,533.3,238.5], // Mid east bank between Pump House and Siding
    [538.8,329.3,508.3,335.5], // Weighbridge / Cut3 main lorry bridge
    [233.3,259.9,212.7,261.2], // Bonded Store west freight road
    [362.2,98.2,344.5,127.3],  // North Relay / Old Orchard road
    [615.5,312.2,647.5,312.2]  // East Bank Road / Siding Fan corridor
  ]:[
    [548.6,149.1,575.3,154.6], // Cut1 north boom crossing
    [427.8,246.4,455.2,251.2], // Cut2 central road bridge
    [503.5,128.3,529.9,111.6], // North Fell Road / Cut0 approach
    [248.5,249.3,215.0,243.7], // West Kiln / Threshing road
    [296.2,357.1,282.7,388.3], // South Parish / Tide Chapel road
    [699.1,240.0,731.1,251.5]  // East Timber / High Street spur
  ]
  for(const [x,y,u,v] of inspections)rows.watches.push([convert(x,y),convert(u,v)])
  for(let i=0;i<16;i++){
    const t=d.places[i%4]
    rows.homes.push(convert(...near(t.x+i%3*2-3,t.y+Math.floor(i/4)*2,.72,12)))
  }
}
module.exports={encounters}
