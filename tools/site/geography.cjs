// The renderer, HUD and map all use X east and Z south in metres.
// Generate features directly from the shipped layout and the real lenses.
'use strict'
const assert=require('node:assert/strict')
const {index,build}=require('./plates.cjs')
const {districts}=require('./districts.cjs')
const {lenses}=require('./lenses.cjs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const photograph=require('../../design/maps/archive/photographs.json')
// Identify the road by the first point of its surveyed centre line. A
// building or a longer road added elsewhere must never move its label.
const routes={
  H:[['Station Avenue',0,-402],['North Loop',-273,-380],['Factory Street',-283,-156],
    ['Goods Lane',-190,-51],['Market Road',-273,192],['South Terminus',-251,384]],
  P:[['Timber Road',-226,-344],['Charge Road',-249,-209],['East Loop',49,-125],
    ['Toolroom Road',-240,-101],['Rail Road',-33,440],['Barracks Road',-236,194]]
}
function contracts(d,places) {
  const rows=execFileSync(path.join(build,'district-watch'),['--contracts',districts[d.key].id],
    {encoding:'utf8'}).trim().split('\n')
  assert.equal(rows.length,5)
  const jobs={}
  for(const row of rows){
    const [s,b,l,name,item,trader,building,container]=row.split('\t')
    const site=Number(s),room=Number(b),level=Number(l),lot=places[room],floor=lot.floors[level]
    assert.equal(lot.name,building)
    assert.equal(d.stock[site][3],container)
    assert.equal(d.stock[site][7],level)
    assert(floor.stock.some(([i])=>i===site)&&!jobs[site],name+' container')
    jobs[site]={site,room,level,name,item,trader,building,container,address:lot.address,title:floor.title}
  }
  return jobs
}
const num=i=>String(i+1).padStart(2,'0')
const id3=i=>String(i+1).padStart(3,'0')
function contains(p,b){
  const c=Math.cos(b.theta),s=Math.sin(b.theta)
  return b.solids.some(([x,z,w,d])=>Math.abs((p.x-x)*c+(p.z-z)*s)<=w/2+.01 &&
    Math.abs((p.z-z)*c-(p.x-x)*s)<=d/2+.01)
}
function streets(d){
  return routes[d.key].map(([name,x,z])=>{
    const road=d.ground.find(r=>r.groundType==='road_tarmac'&&!r.closed&&r.points[0].x===x&&r.points[0].z===z)
    assert(road,name)
    const {a,b}=road.points.slice(1).map((b,i)=>{
      const a=road.points[i]
      return {a,b,len:Math.hypot(b.x-a.x,b.z-a.z)}
    }).sort((a,b)=>b.len-a.len)[0]
    return [name,a.x,a.z,b.x,b.z]
  })
}
function geography(key){
  const d=index(key)
  const tags=photograph.filter(p=>p.tag[0]===key)
  const features=new Map(lenses(key,d).map(v=>[v.tag,v]))
  const places=d.lots.filter(b=>b.room!=null).sort((a,b)=>a.room-b.room)
  assert.equal(places.length,7)
  const jobs=contracts(d,places)
  const pins=new Map(places.map((b,i)=>[b.id,key+num(i)]))
  const footprints=d.lots.map((b,i)=>({
    id:key+'-'+id3(i),x:b.x,z:b.z,w:b.w,d:b.d,angle:b.theta*180/Math.PI,
    access:b.access,floors:b.stories,use:b.name,kind:b.kind,
    solids:b.solids,pin:pins.get(b.id),address:b.address,rooms:b.floors.map(f=>f.title),
    doors:b.doors.map(([x,z,width,gate,ox,oz])=>[x,z,-ox,-oz,width,gate])
  }))
  // The civic tower cores have no ground-floor entrances. Factory bays,
  // conversely, have multiple large public doorways in the live layout.
  for(const [,,,,x,z,w,depth,height] of d.podiums||[])footprints.push({
    id:key+'-'+id3(footprints.length),x,z,w,d:depth,angle:0,access:'sealed',height,
    use:'Tower base',kind:'podium',solids:[[x,z,w,depth]],doors:[]
  })
  for(const [i,[sector,use,x,z,w,depth,kind]] of (d.works?.halls||[]).entries())footprints.push({
    id:key+'-'+id3(footprints.length),x,z,w,d:depth,angle:0,access:'interior',floors:1,
    use,kind,sector,rooms:[use],solids:[[x,z,w,depth]],
    doors:d.works.layouts[i].doors.map(([x,z,w,ox,oz])=>[x,z,-ox,-oz,w,-1])
  })
  const sites=places.map((b,i)=>{
    assert.equal(b.room,i)
    const job=Object.values(jobs).find(j=>j.room===i),count=b.doors.length
    const signal=job?job.name+' · '+job.item+' in '+job.container+(job.level?' · '+job.title+', one floor up.':' · ground floor.'):
      count+' entrances. '+(b.doors.some(p=>p[3]>=0)?'Gold arrows mark the sliding shutters.':'Follow the arrows into the building.')
    return {id:key+num(i),name:b.name,x:b.x,z:b.z,signal,job:job&&key+'L'+id3(job.site)}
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
      case 'job':return camera(jobs[i].name+' / '+jobs[i].building,'loot',key+'L'+id3(i))
      case 'rack':case 'freight':case 'aid':
        assert(d.stock[i]&&(type!=='rack'||d.stock[i][8])&&(type!=='aid'||d.stock[i][7]))
        return camera(d.stock[i][3],type==='aid'?'floor':'loot',key+'L'+id3(i))
      case 'stairs':return camera('Stairs '+num(i),'hall',key+'S'+id3(i))
      case 'ammo':return camera('Ammunition tin','loot',key+'L'+id3(d.stock.findIndex(p=>p[2]==='AmmoBox')))
      case 'screen':return camera('Television receiver','detail')
      case 'feature':case 'hall':{
        const feature=features.get(tag)
        assert(feature&&Math.hypot(feature.eye[0]-x,feature.eye[1]-z)<.02,tag)
        const b=footprints.find(p=>p.access==='interior'&&contains({x,z},{...p,theta:p.angle*Math.PI/180}))
        if(type==='hall')assert.equal(b?.use,feature.name)
        const kind=b?(feature.eye[7]?'floor':'hall'):key==='P'?'yard':'line'
        return camera(feature.name,kind,b?.pin||b?.id)
      }
      default:assert.fail('Unregistered survey camera '+tag)
    }
  })
  return {d,sites,views,footprints,posts,roads:streets(d),jobs}
}
module.exports={geography,num,id3}
