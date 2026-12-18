// The survey remains a full-sized drawing. Contract the distances BETWEEN
// centres, then rebuild the streets at the original lane widths. Shop bays
// lose floor area, while every surveyed interior, vehicle, stair and door
// retains its measured dimensions.
'use strict'
const Survey=require('../../design/maps/survey.js')
const R=require('../../design/maps/routes.js'),F=require('../../design/maps/frames.js')
const O=require('../../design/maps/structures.cjs')
const scale=.76
const X=x=>500+(x-500)*scale,Y=y=>275+(y-275)*scale
const point=([x,y])=>[X(x),Y(y)]
const move=p=>({...p,x:X(p.x),y:Y(p.y)})
const bounds=[X(0),Y(0),X(1000),Y(550)]
const trace=line=>line.map(point)
function wall(section){
  const walls=section.walls.map(([x,y,u,v])=>[X(x),Y(y),X(u),Y(v)])
  return {...section,walls,openings:section.openings?.map(p=>({...move(p),r:p.r*scale}))}
}
// Keep the original room sizes and elbow room for two shoulders. The
// shortcuts by the tannery, salt wharf and chapel have to take the long
// side of the wall now that the land between them has contracted.
function bends(key,network){
  const changes=key==='K'?{
    'P2-h2':[[181.7,368.4],[186.12,371.2]],
    'P5-tire':[[794.4,356.4],[791.8,370.8]]
  }:{
    'scuttle-cinders':[[139,171.64],[148.4,186.1],[154,191.4]],
    'vicar-yew':[[165.6,405.72],[141.8,403.33]],
    'yew-turn':[[130.21,365.87],[132.92,356.32]],
    'peel-cinders':[[191.6,189.8],[184.7,192.4]],
    'HS-bell':[[771.32,292.18],[792.04,293.45]],
    'net-keel':[[782.4,395.8],[782.2,419.5]],
    'salt-keel':[[737.8,420.15]],
    'boat-c5':[[439.1,273.86],[454.21,269.85]],
    'c8-W4':[[371.33,360.93]],
    'c8-B4':[[368.4,367.01],[368.12,376.42]]
  }
  for(const e of network.edges){
    const way=changes[e.a+'-'+e.b]
    if(way)e.path=way
  }
}
function doors(g,book,network){
  const {wayOut}=require('../../design/maps/access.cjs'),Walk=require('../../design/maps/walk.js')
  const sites=new Map()
  for(const pin of F.nodes(g,book)){
    const h=pin.building
    if(!g.nodes[h.id])continue
    const plan=Walk.trace(pin).plans[0]
    sites.set(h.id,plan.doors.map(d=>wayOut(h,plan,d)))
  }
  for(const [i,e] of network.edges.entries()){
    const loop=sites.has(e.b)
    const options=sites.get(loop?e.b:e.a)
    if(!options)continue
    const n=g.nodes[loop?e.a:e.b]
    const [a,b]=(loop?e.path.at(-1):e.path[0])||[n.x,n.y]
    const gap=p=>Math.hypot(p.outside[0]-a,p.outside[1]-b)
    const {gate}=options.reduce((p,q)=>gap(p)<gap(q)?p:q)
    // The three old wickets were centred on the original floor plate.
    // Slide each complete opening to its actual door and resize its two
    // neighbouring wall runs. Nothing is left across the pressure path.
    const lot=book.fabric.parcels.find(v=>v.id===(loop?e.b:e.a))
    const gapAt=lot.openings.find(q=>q.edge===i)
    const {x,y,r,side}=gapAt
    const axis=side%2===0?0:1,mid=gate[axis],old=[x,y][axis]
    const radius=Math.max(r,book.fabric.widths[book.fabric.kind[i]]/2+.39)
    for(const wall of lot.walls)for(const j of [0,2]){
      if(Math.abs(Math.hypot(wall[j]-x,wall[j+1]-y)-r)<.001)
        wall[j+axis]=mid+Math.sign(wall[j+axis]-old)*radius
    }
    gapAt[axis===0?'x':'y']=mid
    gapAt.r=radius
    const direction=[gate,[gapAt.x,gapAt.y]]
    e.threshold=loop?'end':'start'
    if(loop)e.path.push(...direction.reverse())
    else e.path.unshift(...direction)
  }
}
function compact(key){
  const a=Survey.results[key],d0=a.d
  const places=d0.places.map(t=>{
    const p=move(t)
    for(const k of ['caseAt','benchAt','relicAt'])p[k]=[p.x+t[k][0]-t.x,p.y+t[k][1]-t.y]
    return p
  })
  const cut=d0.cut.map(([x,y,w])=>[X(x),Y(y),w*scale])
  cut.unshift([cut[0][0],-100,cut[0][2]])
  cut.push([cut.at(-1)[0],650,cut.at(-1)[2]])
  const network={...d0.network,points:d0.network.points.map(move),
    edges:d0.network.edges.map(e=>({...e,path:trace(e.path)})),forks:d0.network.forks.map(move)}
  const d={...d0,network,frame:[bounds[0],bounds[1],scale],places,cut,starts:trace(d0.starts),
    boat:[...point(d0.boat),d0.boat[2]],
    exits:d0.exits.map(p=>({...wall(move(p)),apron:point(p.apron)})),
    water:d0.water.map(([n,w,line])=>[n,w*scale,trace(line)])}
  if(key==='S'){
    // The funeral path now forks east of the full-length parish nave.
    const n=network.points.find(p=>p.id==='P2')
    n.x+=4
    d.starts[2]=[n.x,n.y]
  }
  bends(key,network)
  let g=R.map(d)
  const fabric={...a.fabric,parcels:a.fabric.parcels.map(wall),yards:a.fabric.yards.map(wall)}
  const houses=a.plan.houses.map(h=>h.camera?move(h):{...move(h),w:h.w*scale,h:h.h*scale})
  // The full-width ice house takes the east bay of its adjacent shed.
  // Keep the pedestrian entrance fixed at the west end.
  const shed=houses.find(h=>h.id==='K-015')
  if(shed){shed.w-=3.2;shed.x-=1.6}
  const wharf=houses.find(h=>h.id==='K-016')
  if(wharf){wharf.w-=1.7;wharf.x+=.85}
  houses.push(...require('./estates.cjs').estates(key))
  const b={...a,d,plan:{...a.plan,houses},fabric,blocks:a.blocks.map(k=>({...move(k),r:k.r*scale}))}
  // Quays carry full-width loading landings where the surveyed basin
  // now reaches the door. The porch must have a dry way off either end.
  d.aprons=houses.filter(h=>['K09','K12'].includes(h.camera))
    .map(h=>({x:h.x,y:h.y,w:h.w+7,h:h.h+7}))
  // The toll arch loses its east footing. Leave the cold-chain shutter
  // enough room for a hand truck to turn on the cannery apron.
  b.blocks[key==='K'?16:55].r=key==='K'?4.8:3.21
  for(let i=0;i<houses.length;i++)for(let j=0;j<i;j++){
    if(O.overlaps(houses[i],houses[j],.45))throw Error('Overlapping buildings '+houses[i].id+' and '+houses[j].id)
  }
  doors(g,b,network)
  g=R.map(d)
  const pins=F.nodes(g,b)
  b.access=require('../../design/maps/access.cjs').audit(g,b)
  return {d,b,g,pins,bounds,point}
}
module.exports={compact,scale,X,Y,point,bounds}
