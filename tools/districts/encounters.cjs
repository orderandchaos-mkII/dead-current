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
  const at=points=>points.map(([x,z])=>convert(...near(...ctx.point([x,z]),1.2,24)))
  rows.nests=at(ctx.key==='K'?[[181,110],[267,392],[456,204],[563,308],[757,153],[808,411]]:
    [[197,167],[224,348],[404,254],[567,201],[691,359],[786,444]])
  // Kestrel arrivals approach the lower shops, service sheds, freight
  // road and workshops from outside their patrols. Silt has two open
  // mill yards and two starts on the far side of the levee.
  if(ctx.key==='K')
    rows.rivals=[[217,226],[229,403],[736,189],[712,317]].map(p=>convert(...p))
  else{
    const [south,east]=at([[223,466],[768,322]])
    rows.rivals=[convert(234,213),south,east,convert(735,183)]
  }
  rows.visits=at(ctx.key==='K'?[[325,124],[415,312],[639,114],[673,412],[167,242],[292,420],[545,190],[823,320]]:
    [[276,93],[382,318],[642,152],[705,412],[179,190],[346,463],[546,282],[810,356]])
  // Final street coordinates, after district compaction. A pair marks a beat
  // centre and the sightline it guards, from the outlying streets to the cuts.
  const beats=ctx.key==='K'?
    [[223,131,236,137],[247,369,252,354],[717,128,699,136],[747,262,730,263],
     [684,354,700,345],[411,377,425,378],[536,135,542,153],[610,266,629,269]]:
    [[287,137,276,144],[245,385,261,377],[704,126,719,134],[749,249,731,246],
     [670,410,681,397],[465,384,483,380],[542,125,553,140],[365,253,381,257]]
  rows.watches=beats.map(([x,y,u,v])=>[convert(...near(x,y,1.04,18)),convert(u,v)])
  // Street inspections on the outside of each district. The endpoints are
  // surveyed walking positions, in order from the west end to the east end.
  // Keep the path across the approach, leaving the back streets passable.
  const inspections=ctx.key==='K'?[
    [236,162,223,168], // service yard between K-018 and K-017
    [232,262,218,262], // loading side of K-029
    [229,364,238,353], // shops below K-034
    [749,159,762,153], // K-091 freight road
    [755,283,764,272], // forecourt between K-114 and K-113
    [737,339,746,350]  // workshops at K-126
  ]:[
    [229,172,220,183], // alley at the S-016 shops
    [239,284,226,278], // field gate at S-027
    [234,368,231,354], // houses above S-E17
    [749,140,752,154], // gap between the two plants
    [753,268,766,262], // lane behind the S-096 flats
    [744,420,758,420]  // south side of S-011
  ]
  for(const [x,y,u,v] of inspections)rows.watches.push([convert(x,y),convert(u,v)])
  for(let i=0;i<16;i++){
    const t=d.places[i%4]
    rows.homes.push(convert(...near(t.x+i%3*2-3,t.y+Math.floor(i/4)*2,.72,12)))
  }
}
module.exports={encounters}
