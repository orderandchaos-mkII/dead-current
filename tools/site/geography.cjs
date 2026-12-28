// The renderer, HUD and map all use X east and Z south in metres.
// Generate features directly from the shipped layout and the real lenses.
'use strict'
const assert=require('node:assert/strict')
const {index,build}=require('./plates.cjs')
const {districts}=require('./districts.cjs')
const watch=require('./watch.cjs')
const {lenses}=require('./lenses.cjs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const photograph=require('../../design/maps/archive/photographs.json')
// Identify the road by the first point of its surveyed centre line. A
// building or a longer road added elsewhere must never move its label.
const routes={
  H:[['Station Avenue',0,-402],['North Loop',-273,-380],['Factory Street',-283,-156],
    ['Goods Lane',-187,-43],['Market Road',-255,192],['South Terminus',-64,384],
    ['Coach approach',-351,-391],['Ash Siding',311,252]],
  P:[['Timber Road',-226,-344],['Charge Road',-249,-209],['East Loop',49,-125],
    ['Toolroom Road',-240,-101],['Rail Road',-33,440],['Barracks Road',-236,194],
    ['Shift Road',-166,363],['Slag Road',342,-332]]
}
function contracts(d,places) {
  const rows=execFileSync(path.join(build,'district-watch'),['--contracts',districts[d.key].id],
    {cwd:build,encoding:'utf8'}).trim().split('\n')
  assert.equal(rows.length,15)
  const jobs={}
  for(const row of rows){
    const [s,b,l,name,item,trader,building,container,code,pay,reward,address,brief,side,deps,goal,radius]=row.split('\t')
    const site=Number(s),room=Number(b),level=Number(l)
    const lot=room<0?d.lots.find(l=>l.address===address):places[room]
    assert(lot&&lot.address===address,name+' location')
    assert.equal(lot.name.replaceAll('’',"'"),building)
    const floor=lot.floors[level]
    // The client font uses ASCII apostrophes in inventory labels.
    assert.equal(d.stock[site][3].replaceAll('’',"'"),container)
    assert.equal(d.stock[site][7],level)
    assert(floor.stock.some(([i])=>i===site)&&!jobs[site],name+' container')
    jobs[site]={site,room,level,name,item,trader,building:lot.name,container,address,title:floor.title,
      code,pay:Number(pay),reward,brief,optional:side==='1',needs:deps?deps.split(','):[],goal,radius:Number(radius)||undefined}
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
function routesFor(key){
  const lines=execFileSync(path.join(build,'district-watch'),['--routes',districts[key].id],
    {cwd:build,encoding:'utf8'}).trim().split('\n')
  const beats=[],roamers=[]
  for(const line of lines){
    const [type,...fields]=line.split(' ')
    const [low,high,ax,az,bx,bz,cx,cz]=fields.map(Number)
    assert(fields.every(n=>Number.isFinite(Number(n))),line)
    if(type==='beat'){
      assert.equal(fields.length,8)
      assert(low>=1&&high>=low)
      beats.push({stops:[[ax,az],[bx,bz],[cx,cz]],strength:[low,high]})
    }else{
      assert.equal(type,'roamer')
      assert.equal(fields.length,2)
      roamers.push([low,high])
    }
  }
  assert.equal(beats.length,watch.circuits)
  assert.equal(roamers.length,watch.roamers)
  return {beats,roamers}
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
  for(const [,,,,x,z,w,depth,height,theta] of d.podiums||[])footprints.push({
    id:key+'-'+id3(footprints.length),x,z,w,d:depth,angle:theta*180/Math.PI,access:'sealed',height,
    use:'Tower base',kind:'podium',solids:[[x,z,w,depth]],doors:[]
  })
  for(const [i,[sector,use,x,z,w,depth,kind,angle]] of (d.works?.halls||[]).entries())footprints.push({
    id:key+'-'+id3(footprints.length),x,z,w,d:depth,angle,access:'interior',floors:1,
    use,kind,sector,rooms:[use],solids:[[x,z,w,depth]],
    doors:d.works.layouts[i].doors.map(([x,z,w,ox,oz])=>[x,z,-ox,-oz,w,-1])
  })
  for(const [use,[x,z,w,depth,angle],height] of d.compounds)footprints.push({
    id:key+'-'+id3(footprints.length),x,z,w,d:depth,angle,access:'sealed',height,
    use,kind:'plant',solids:[[x,z,w,depth]],doors:[]
  })
  const sites=places.map((b,i)=>{
    assert.equal(b.room,i)
    const job=Object.values(jobs).find(j=>j.room===i),count=b.doors.length
    const signal=job?job.name+' · '+job.item+' · '+job.container+(job.level?' · '+job.title+', one floor up.':' · ground floor.'):
      count+' entrances. '+(b.doors.some(p=>p[3]>=0)?'Gold arrows mark the sliding shutters.':'Follow the arrows into the building.')
    return {id:key+num(i),name:b.name,x:b.x,z:b.z,signal,job:job&&key+'L'+id3(job.site)}
  })
  const {beats,roamers}=routesFor(key)
  const posts=[d.doors[0],[sites[1].x,sites[1].z],d.doors[4],[sites[3].x,sites[3].z],
    ...d.nests,...d.rivals,...d.visits,...d.posts.map(([x,z,u,v],i)=>i<10?[x,z]:[(x+u)/2,(z+v)/2]),
    ...beats.map(b=>b.stops[0]),...roamers]
  assert.equal(posts.length,watch.slots.length)
  assert.deepEqual(d.rivals,d.spawns)
  assert.equal(d.entryNames.length,d.spawns.length)
  const views=tags.map(({tag,x,z,yaw,pitch})=>{
    const [,type,numText]=tag.match(/-([a-z]+)(\d*)$/),i=Number(numText)
    const camera=(name,kind,group=tag)=>({tag,x,z,yaw,pitch,name,kind,group,night:true})
    switch(type){
      case 'front':return camera(sites[i].name,'front',sites[i].id)
      case 'inside':
        assert(contains({x,z},places[i]),tag+' outside '+sites[i].name)
        return camera(sites[i].name,'hall',sites[i].id)
      case 'spawn':return camera(d.entryNames[i],'start',key+'P'+num(i))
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
      case 'job':return camera(jobs[i].name+' / '+jobs[i].building,jobs[i].radius?'line':'loot',key+'L'+id3(i))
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
  return {d,sites,views,footprints,posts,beats,roads:streets(d),jobs}
}
module.exports={geography,num,id3,routesFor}
