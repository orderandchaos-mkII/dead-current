// The renderer, HUD and map all use X east and Z south in metres.
// Generate features directly from the shipped layout and the real lenses.
'use strict'
const assert=require('node:assert/strict')
const {index}=require('./plates.cjs')
const photograph=require('../../design/maps/archive/photographs.json')
const labels={
  Y:{track:'West container siding',works:'Weighbridge / Lorry deck',yard:'Goods yard',
    viaduct:'Freight viaduct',orchard:'Mile 9 orchard',kiln:'Charcoal kiln'},
  B:{quay:'Red Sluice / Tidal gates',pier:'Outer pier',cold:'Cold store apron',
    harbour:'Outer harbour',cranes:'Container cranes'},
  M:{arcade:'Exchange tape deck',reverse:'Operator’s desk',nightbus:'Far Star taxi rank',
    clock:'Rooftop clock',skyline:'Northern skyline',pines:'Southern treeline',luna:'Luna service road'}
}
// Match the extra frontage lenses in raid-survey.hpp. Sorting by lot ID
// would change saved links every time a block was regenerated.
const extraFronts={Y:['weighbridge'],B:['drain_works','red_sluice'],M:[]}
const missions={
  Y:[['Night shift','Black box'],['Salt hymn','Idol']],
  B:[['Milk teeth','Sample'],['Undercurrent','Coil']],
  M:[['Dead air','Recording'],['Early edition','Cassette']]
}
const roadNames={
  Y:['Canal Road','Freight Road','Depot Approach','Spur Lane'],
  B:['Ice Road','Harbour Way','Net Lane','Fish Market Road'],
  M:['Exchange Row','Parade Road','Press Lane','Arcade Approach']
}
const num=i=>String(i+1).padStart(2,'0')
const id3=i=>String(i+1).padStart(3,'0')
function contains(p,b){
  const c=Math.cos(b.theta),s=Math.sin(b.theta)
  return b.solids.some(([x,z,w,d])=>Math.abs((p.x-x)*c+(p.z-z)*s)<=w/2+.01 &&
    Math.abs((p.z-z)*c-(p.x-x)*s)<=d/2+.01)
}
function streets(d){
  // Give the longest continuous segment on each of four different roads
  // a navigation label. Skip parallel labels at the same junction.
  const list=d.ground.filter(r=>r.groundType==='road_tarmac'&&!r.closed&&r.points.length>1)
    .map(r=>r.points.slice(1).map((b,i)=>{
      const a=r.points[i]
      return {a,b,x:(a.x+b.x)/2,z:(a.z+b.z)/2,len:Math.hypot(b.x-a.x,b.z-a.z)}
    }).sort((a,b)=>b.len-a.len)[0]).sort((a,b)=>b.len-a.len)
  const chosen=[]
  for(const r of list)if(chosen.length<4 && r.len>35 && chosen.every(q=>Math.hypot(q.x-r.x,q.z-r.z)>55))chosen.push(r)
  return chosen.map(({a,b},i)=>[roadNames[d.key][i],a.x,a.z,b.x,b.z])
}
function geography(key){
  const d=index(key)
  const tags=photograph.filter(p=>p.tag[0]===key)
  const rooms=d.lots.filter(b=>b.room!=null).sort((a,b)=>a.room-b.room)
  assert.equal(rooms.length,7)
  const extra=d.lots.filter(b=>b.room==null&&b.landmark)
  assert.deepEqual(extra.map(b=>b.landmark).sort(),[...extraFronts[key]].sort(),key+' landmark cameras')
  const places=[...rooms,...extraFronts[key].map(id=>extra.find(b=>b.landmark===id))]
  const pins=new Map(places.map((b,i)=>[b.id,key+num(i)]))
  const footprints=d.lots.map((b,i)=>({
    id:key+'-'+id3(i),x:b.x,z:b.z,w:b.w,d:b.d,angle:b.theta*180/Math.PI,
    access:b.access,floors:b.stories,use:b.name,kind:b.kind,
    solids:b.solids,pin:pins.get(b.id),
    doors:b.doors.map(([x,z,width,gate,ox,oz])=>[x,z,-ox,-oz,width,gate])
  }))
  const sites=places.map((b,i)=>{
    if(i<rooms.length)assert.equal(b.room,i)
    const job=missions[key][i],count=b.doors.length
    const signal=job?'Contract · '+job[0]+' — recover the '+job[1].toLowerCase()+' from the '+d.stock[i][3].toLowerCase()+'.':
      count+' entrances. '+(b.doors.some(p=>p[3]>=0)?'Gold arrows mark the sliding shutters.':'Follow the arrows into the building.')
    return {id:key+num(i),name:b.name,x:b.x,z:b.z,signal,inside:signal}
  })
  const posts=[d.doors[0],[sites[1].x,sites[1].z],d.doors[4],[sites[3].x,sites[3].z],
    ...d.nests,...d.rivals,...d.visits,...d.posts.map(([x,z,u,v],i)=>i<10?[x,z]:[(x+u)/2,(z+v)/2])]
  assert.equal(posts.length,48)
  const views=tags.map(({tag,x,z,yaw,pitch})=>{
    const [,type,numText]=tag.match(/-([a-z]+)(\d*)$/),i=Number(numText)
    const camera=(name,kind,group=tag)=>({tag,x,z,yaw,pitch,name,kind,group,night:true})
    switch(type){
      case 'front':return camera(sites[i].name,'front',sites[i].id)
      case 'inside':
        assert(contains({x,z},places[i]),tag+' outside '+sites[i].name)
        return camera(sites[i].name,'hall',sites[i].id)
      case 'spawn':return camera((z<0?'North':'South')+' entry '+(i%3+1),'start',key+'P'+num(i))
      case 'exit':return camera(d.exits[i][2],'exit',key+'X'+num(i))
      case 'cross':return camera('Crossing '+num(i),'span',key+'B'+num(i))
      case 'gate':case 'back':return camera('Checkpoint '+num(i),type==='gate'?'check':'return',key+'G'+num(12+i))
      case 'room':case 'street':{
        const room=tags.find(p=>p.tag===key+'-room'+i)
        const j=d.lots.findIndex(b=>contains(room,b))
        assert(j>=0,tag+' outside the shop')
        const b=footprints[j]
        return camera(b.use+' / '+(type==='room'?'Inside':'Street'),type==='room'?'hall':'line',b.pin||b.id)
      }
      case 'phone':return camera('Telephone '+num(i),'detail',key+'T'+num(i))
      case 'power':return camera('Breaker '+num(i),'detail',key+'F'+num(i))
      case 'lift':return camera('Freight lift','detail',key+'F03')
      case 'job':return camera(missions[key][i][0]+' / '+d.stock[i][3],'loot',key+'L'+id3(i))
      case 'rack':case 'freight':case 'aid':
        assert(d.stock[i]&&(type!=='rack'||d.stock[i][8])&&(type!=='aid'||d.stock[i][7]))
        return camera(d.stock[i][3],type==='aid'?'floor':'loot',key+'L'+id3(i))
      case 'stairs':return camera('Stairs '+num(i),'hall',key+'S'+id3(i))
      case 'ammo':return camera('Ammunition tin','loot',key+'L'+id3(d.stock.findIndex(p=>p[2]==='AmmoBox')))
      case 'screen':return camera('Television receiver','detail')
      case 'arcade':case 'reverse':return camera(labels[key][type],'hall',sites[0].id)
      case 'works':return camera(labels[key][type],'yard',sites[7].id)
      case 'viaduct':case 'clock':case 'skyline':return camera(labels[key][type],'skyline')
      case 'pines':case 'luna':case 'orchard':return camera(labels[key][type],'line')
      default:assert(labels[key][type],tag)
        return camera(labels[key][type],key==='B'?'quay':type==='nightbus'?'transit':'yard')
    }
  })
  return {d,sites,views,footprints,posts,roads:streets(d),jobs:missions[key]}
}
module.exports={geography,num,id3}
