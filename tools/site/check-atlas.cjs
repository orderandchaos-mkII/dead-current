// Release validation must work on a fresh checkout without private captures.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const photos=require('../../design/maps/archive/photographs.json')
const native=process.argv.includes('--native')
const proof=require('./plates.cjs').check(native)
const shots=require('../../design/maps/archive/occupied.json')
const folder=path.resolve(__dirname,'../../docs/atlas')
const bytes=name=>fs.readFileSync(path.join(folder,name))
function load(root,name){
  const text=fs.readFileSync(path.join(root,name+'.js'),'utf8')
  return JSON.parse(text.slice(text.indexOf('{')))
}
function verify(dir,names){
  const files=fs.readdirSync(path.join(folder,dir)).filter(f=>!f.startsWith('.')).sort()
  assert.deepEqual(files,[...names].sort(),dir+' includes missing or unapproved media')
  for(const file of files){
    const part=bytes(dir+'/'+file)
    assert.ok(part.length>1024,file)
    if(dir==='views')require('./still-image.cjs').published(part,file)
    if(file.endsWith('.webp'))assert.equal(part.toString('ascii',8,12),'WEBP',file)
    if(file.endsWith('.mp4'))assert.equal(part.toString('ascii',4,8),'ftyp',file)
  }
}
const models=load(folder,'library').models,cast=load(folder,'cast'),places=load(folder,'placements')
const art=new Set(Object.values(models).map(m=>m.group+'.webp'))
const views=[],occupied=[],markers={}
assert.equal(Object.keys(models).length,156)
assert.equal(art.size,19)
assert.equal(Object.keys(cast).length,23)
// Only street assets placed by the new districts get map links.
const street=path.resolve(__dirname,'../../art/streets')
const reviewFile=bytes('new-props.js').toString()
assert.equal(reviewFile===fs.readFileSync(path.join(street,'new-props.js'),'utf8'),true,'Review shelf differs')
const review=JSON.parse(reviewFile.split('const models = ')[1].split('  root.StreetKitNew = ')[0])
assert.equal(Object.keys(review).length,12)
for(const [id,m] of Object.entries(review))assert.ok(!models[id]&&m.group==='retro_review',id)
assert.deepEqual(bytes('ink/retro_review.svg'),fs.readFileSync(path.join(street,'concepts/retro_review.svg')))
art.add('retro_review.svg')

// Require exactly the geometry chunks linked by the comparison index.
function payload(file,target){
  const src=bytes('topology/'+file).toString(),prefix='Field.'+target+'='
  assert.ok(src.startsWith(prefix),file)
  return JSON.parse(src.slice(prefix.length))
}
const {libraries,assets,blockSize}=payload('index.js','topologyIndex')
const meshIds=new Set(assets.map(m=>m.id))
assert.equal(assets.length,857)
assert.equal(meshIds.size,assets.length)
assert.equal(libraries.length,8)
assert.ok(assets.every(m=>libraries.includes(m.library)&&/^[a-z0-9-]+$/.test(m.id)))
for(const id of Object.keys({...models,...review}))assert.ok(meshIds.has('street-works-'+id),id)
const blocks=['index.js','paint.js']
assert.equal(blockSize,16)
assert.equal(payload('paint.js','topologyPaint').length,5)
for(let i=0;i<assets.length;i+=blockSize){
  const n=i/blockSize,file=String(n).padStart(2,'0')+'.js'
  blocks.push(file)
  const data=payload(file,'topologyBlocks['+n+']')
  assert.equal(data.length,Math.min(blockSize,assets.length-i))
  for(const [j,entry] of data.entries()){
    const raw=require('node:zlib').gunzipSync(Buffer.from(entry,'base64')),row=assets[i+j]
    assert.equal(raw.readUInt16LE(0),row.vertices,row.id)
    assert.equal(raw.readUInt16LE(2),row.faces+row.quads,row.id)
  }
}
verify('topology',blocks)
const close=(x,y)=>Math.abs(x-y)<.000051
const same=(p,[x,z])=>assert(close(p.x,x)&&close(p.z,z),p.id+' coordinate mismatch')
const hash=file=>createHash('sha256').update(bytes(file)).digest('hex')
const {keys,districts}=require('./districts.cjs')
const briefs=load(folder,'contracts')
assert.deepEqual(Object.keys(briefs),keys)
assert.equal(new Set(Object.values(briefs).flat().map(p=>p.name)).size,30)
const chain=new Map(Object.values(briefs).flat().map(m=>[m.code,m]))
assert.equal(chain.size,30)
for(const m of chain.values()){
  assert.equal(m.optional,m.code.includes('+'))
  for(const dep of m.needs)assert(chain.has(dep)&&!chain.get(dep).optional,m.name+' prerequisite')
}
const counts={
  H:{views:149,bases:144,halls:0,stock:923,freight:26,upper:130,ammo:18,stairs:50,shelves:212,props:529},
  P:{views:165,bases:4,halls:15,stock:764,freight:40,upper:38,ammo:28,stairs:18,shelves:166,props:712}
}
for(const key of keys){
  const count=counts[key],{name,slug,scale}=districts[key]
  const d=load(folder,'data-'+key)
  assert.equal(d.key,key)
  assert.equal(d.source,proof[key].source)
  const drawers=d.markers.filter(p=>p.cash)
  assert.equal(drawers.length,key==='H'?79:21)
  assert.ok(drawers.every(p=>['stores','job'].includes(p.layer) && p.approach))
  assert.equal(d.name,name)
  assert.equal(d.slug,slug)
  assert.equal(d.footprints.length,proof[key].roofs+count.bases+count.halls)
  assert.equal(d.footprints.filter(p=>p.access==='sealed').length,count.bases)
  assert.equal(d.footprints.filter(p=>p.sector).length,count.halls)
  assert.equal(new Set(d.footprints.map(p=>p.id)).size,d.buildings)
  assert.equal(d.sites.length,7)
  assert.equal(d.views.filter(v=>!v.occupied).length,count.views)
  assert.equal(d.views.filter(v=>v.occupied).length,106)
  assert.equal(d.heat.runs,96)
  assert.equal(d.heat.militiaStart,8)
  assert.equal(d.heat.militiaReady,15)
  assert(d.perimeter.length>30)
  assert(d.perimeter.every(([x,z])=>Number.isFinite(x)&&Number.isFinite(z)))
  assert(d.heat.observations>300000)
  assert.deepEqual(d.bounds,[-200,-208,200,208].map(n=>n*scale))
  const layer=id=>d.markers.filter(p=>p.layer===id)
  assert.equal(layer('lock').length,3)
  assert.equal(layer('keys').length,3)
  assert.equal(layer('job').filter(p=>p.lock).length,2)
  for(const room of layer('lock')){
    const door=d.footprints.find(h=>h.id===room.inside)
    assert.equal(door.doors.length,2)
    assert.deepEqual(door.doors[0].slice(0,2),[room.x,room.z])
    const cache=d.markers.find(p=>p.id===room.cache)
    // Plant security also anchors a hunt in the surrounding area. Its
    // bonus supply case is behind the lock, the hunt itself is outdoors.
    if(cache.goal==='hunt')assert(!cache.lock && !room.quest && cache.inside===room.inside)
    else assert.equal(cache.lock,room.id)
    assert.equal(cache.layer==='job'&&cache.goal!=='hunt',room.quest)
    const lead=load(folder,'data-'+room.search[0]).markers.find(p=>p.id===room.search)
    assert.equal(lead.layer,'keys')
    assert.equal(lead.name,room.keyName)
    assert.equal(lead.keyIcon,room.keyIcon)
    assert(meshIds.has('stash-'+room.keyIcon))
    assert(bytes('../media/items/'+room.keyIcon+'.webp').length>1024)
    if(room.quest)assert.equal(cache.keyIcon,room.keyIcon)
    assert.equal(lead.area,room.area)
    assert.equal(lead.lock,room.id)
    assert.equal(key!==room.search[0],room.quest)
    assert(lead.radius>0 && lead.radius<60,lead.area)
    if(room.quest)assert.equal(cache.search,room.search)
  }
  const ids=new Set([...d.markers,...d.footprints].map(p=>p.id))
  assert.equal(ids.size,d.markers.length+d.buildings)
  for(const [id,n] of Object.entries({place:d.sites.length,start:24,exit:4,job:15,gate:14,phone:3,switch:3,span:6,patrol:40,rival:24,nest:27,haunt:15}))
    assert.equal(layer(id).length,n,key+' '+id)
  const gates=layer('gate')
  assert.deepEqual(d.footprints.flatMap(h=>h.doors.map(q=>q[5])).filter(i=>i>=0).sort((a,b)=>a-b),Array.from({length:12},(_,i)=>i))
  const {parcels,shared,edges}=d.land
  assert.equal(new Set(d.footprints.map(b=>b.parcel)).size,parcels.length)
  assert.equal(new Set(d.footprints.flatMap(b=>b.courts)).size,shared.length)
  for(const area of [...parcels,...shared]){
    assert(area.name&&area.rings.length)
    for(const polygon of area.rings)for(const ring of polygon)
      assert(ring.length>=6&&ring.length%2===0&&ring.every(Number.isFinite),area.name)
  }
  assert(edges.some(([type])=>type==='gate'))
  assert(edges.some(([type])=>type==='break'||type==='torn'))
  for(const p of d.footprints){
    assert(parcels[p.parcel]&&p.courts.every(i=>shared[i]),p.id)
    assert.equal(p.paths.length,p.doors.length,p.id)
    for(const [j,xy] of p.paths.entries()){
      const [x,z]=p.doors[j]
      assert(xy.length>=4&&xy.length%2===0&&xy.every(Number.isFinite),p.id)
      assert(Math.hypot(xy[0]-x,xy[1]-z)<1.5,p.id)
    }
    assert(p.solids.length>0)
    assert(p.access==='sealed'?p.doors.length===0:p.doors.length>=2,p.id)
    for(const [x,z,nx,nz,w,g] of p.doors){
      assert(Math.abs(Math.hypot(nx,nz)-1)<.0002&&w>0,p.id)
      if(g>=0)same(gates[g],[x,z])
    }
  }
  for(const p of d.sites){
    const roofs=d.footprints.filter(f=>f.pin===p.id)
    assert.equal(roofs.length,1,p.id)
    assert.ok(roofs[0].doors.length,p.id)
    assert.equal(roofs[0].use,p.name,p.id)
    const pin=layer('place').find(m=>m.id===p.id)
    assert.ok(pin&&d.views.some(v=>v.tag===pin.shot&&v.kind==='front'&&v.group===pin.id&&v.name===p.name),p.id)
    assert.ok(d.views.some(v=>v.group===p.id&&v.kind==='hall'&&v.name.split(' / ')[0]===p.name),p.id+' interior')
    same(p,[roofs[0].x,roofs[0].z])
  }
  assert.equal(layer('job').filter(p=>p.level===1).length,key==='H'?3:1)
  assert.equal(layer('job').filter(p=>p.landmark).length,5)
  assert.equal(layer('job').filter(p=>p.optional).length,key==='H'?8:7)
  for(const p of layer('job')){
    const {id,name,address,building,trader,level,code,optional,needs,pay,reward}=p
    assert.deepEqual(chain.get(code),{id,name,address,building,trader,...(level?{level}:{}),code,optional,needs,pay,reward})
    assert(briefs[key].some(q=>q.id===id))
    assert(p.shot&&p.container&&p.item&&p.trader&&p.brief&&pay>0&&reward&&p.inside,p.id)
    assert(d.views.some(v=>v.tag===p.shot&&v.group===id))
    assert.equal(p.radius,p.goal==='hunt'?110:undefined)
    if(p.landmark){
      const site=d.sites.find(s=>s.id===p.landmark)
      assert(site&&site.job===p.id&&site.name===p.building,p.id)
      assert.equal(p.near,p.landmark)
    }
  }
  for(const p of d.footprints.filter(h=>h.access==='interior')){
    assert.equal(p.rooms.length,p.floors,p.id)
    if(p.sector)assert(d.views.some(v=>v.group===p.id&&v.tag.startsWith(key+'-hall')),p.id)
  }
  const stock=d.markers.filter(p=>p.approach)
  // Each searchable case has an approach pin. With --native, the
  // comparison below also checks the exact count and every coordinate.
  // Includes the extra instrument benches, workshop pads and escorts
  // placed by the contested loot pass in Studio's stock.rs.
  assert.equal(stock.length,count.stock)
  const interiors=new Map(d.footprints.filter(b=>b.access==='interior').map(b=>[b.id,b]))
  for(const pin of stock.filter(p=>p.inside)){
    const host=interiors.get(pin.inside)
    assert(host&&host.use===pin.building&&host.address===pin.address,pin.id+' building')
    assert.equal(host.rooms[pin.level||0],pin.room,pin.id+' room')
  }
  const hallStock=stock.filter(p=>interiors.get(p.inside)?.sector)
  assert.equal(hallStock.length,key==='P'?45:0)
  for(const h of interiors.values())if(h.sector){
    const supplies=hallStock.filter(p=>p.inside===h.id)
    assert(supplies.length>=2,h.id)
    const a=h.angle*Math.PI/180
    for(const p of supplies){
      const x=p.x-h.x,z=p.z-h.z
      assert(Math.abs(x*Math.cos(a)+z*Math.sin(a))<=h.w/2+.001&&
             Math.abs(z*Math.cos(a)-x*Math.sin(a))<=h.d/2+.001,p.id+' outside its hall')
    }
  }
  assert(stock.every(m=>Array.isArray(m.approach)&&m.approach.length===2))
  assert.equal(stock.filter(p=>(p.container||p.name)==='Freight case').length,count.freight)
  assert.equal(stock.filter(p=>p.level).length,count.upper)
  assert.equal(layer('ammo').length,count.ammo)
  assert.equal(layer('stair').length,count.stairs)
  const towers=layer('prop').filter(p=>p.model==='watchtower')
  assert.equal(layer('prop').length,count.props)
  for(const tower of towers){
    const ways=layer('stair').filter(p=>p.tower===tower.id)
    assert.equal(ways.length,2)
    assert.deepEqual(ways.map(p=>p.id).sort(),[...tower.access].sort())
    assert.ok(ways.every(p=>p.levels===2&&!p.supplies))
    assert.ok(Math.hypot(ways[0].x+ways[1].x-2*tower.x,ways[0].z+ways[1].z-2*tower.z)<.001)
  }
  assert.equal(stock.filter(p=>p.shelf).length,count.shelves)
  for(const pin of stock.filter(p=>p.level)) {
    const stair=layer('stair').find(p=>p.id===pin.stair)
    assert(stair&&stair.supplies.includes(pin.id)&&pin.level<stair.levels&&pin.room,pin.id)
  }
  for(const p of layer('stair').filter(p=>!p.tower)){
    assert(['Single','Line','Angle','Return','Well','Wrap','Branch'].includes(p.form),p.id)
    assert.equal(p.arrivals.length,p.form==='Branch'?2:1,p.id)
    const host=interiors.get(p.inside)
    assert.equal(host.staircase,p.id)
    assert.equal(host.address,p.address)
    assert.equal(p.book.levels.length,p.levels,p.id)
    assert.equal(p.book.route.form,p.form,p.id)
    assert.equal(p.book.entrances.length,host.doors.length,p.id)
    for(const [floor,room] of p.book.levels.entries()){
      const expected=stock.filter(q=>q.inside===host.id&&(q.level||0)===floor)
      assert.deepEqual(room.stock.map(q=>q[4]).sort(),expected.map(q=>q.id).sort(),p.id)
    }
    for(const point of [p.foot,...p.arrivals])assert(point.length===2&&point.every(Number.isFinite),p.id)
    assert.deepEqual(p.supplies,stock.filter(q=>q.stair===p.id).map(q=>q.id))
    for(let level=1;level<p.levels;level++)assert(stock.some(q=>q.stair===p.id&&q.level===level),p.id)
  }
  if(native){
    const r=require('./plates.cjs').index(key)
    for(const [pins,coords] of [[layer('start'),r.spawns],[layer('exit'),r.exits],[layer('span'),r.crossings],[layer('stair'),r.stairs],
      [layer('phone'),r.phones],[layer('switch'),[...r.breakers,r.lift]],[gates,r.doors],[stock,r.stock],
      [layer('prop'),r.props],[layer('rival'),r.rivals],[layer('haunt'),r.visits],[layer('nest').filter(p=>!p.roaming),r.nests]]){
      assert.equal(pins.length,coords.length)
      pins.forEach((pin,i)=>same(pin,coords[i]))
    }
    assert.deepEqual(d.limits,r.bounds)
    assert.equal(d.perimeter.length,r.perimeter.length)
    d.perimeter.forEach(([x,z],i)=>same({x,z},r.perimeter[i]))
    // Atlas files use four decimal places for positions and directions.
    const published=x=>Math.round(x*10000)/10000||0
    layer('stair').forEach((pin,i)=>{
      assert.equal(pin.levels,r.stairs[i][2])
      assert.deepEqual(pin.axis,r.stairs[i][3].map(published),pin.id)
    })
    stock.forEach((pin,i)=>{
      assert.deepEqual(pin.approach,r.stock[i].slice(4,6).map(published),pin.id)
      assert.equal(pin.level||0,r.stock[i][7]||0)
      assert.equal(pin.shelf||0,r.stock[i][8]||0)
    })
    layer('exit').forEach((pin,i)=>assert.equal(pin.name,r.exits[i][2]))
    for(const [i,h] of r.lots.entries()){
      const p=d.footprints[i]
      if(h.floors.length>1){
        const plan=h.floors[0].circulation
        const marker=layer('stair').find(s=>s.id===stock[h.floors[1].stock[0][0]].stair)
        assert.equal(marker.form,plan.form,h.id)
        const {size,entrances,levels,route}=require('../districts/stair-plans.cjs').furnished(h,i=>stock[i].id)
        const live=JSON.parse(JSON.stringify({size,entrances,levels,route},(_,x)=>typeof x==='number'?published(x):x))
        assert.deepEqual(marker.book,live,h.id+' furnished floors')
        const [a,b,,c]=h.plan
        const world=([x,z])=>a.map((o,j)=>published(o+(b[j]-o)*x/h.w+(c[j]-o)*z/h.d))
        assert.deepEqual(marker.foot,world(plan.departure),h.id)
        assert.deepEqual(marker.arrivals,plan.arrivals.map(world),h.id)
      }
      for(const [level,floor] of h.floors.entries())for(const [site] of floor.stock){
        const q=stock[site]
        assert(q.inside===p.id&&q.room===floor.title&&q.building===h.name&&q.address===h.address,q.id)
        assert.equal(q.level||0,level)
      }
      same(p,[h.x,h.z])
      assert(close(p.w,h.w)&&close(p.d,h.d)&&close(p.angle,h.theta*180/Math.PI),p.id)
      assert.equal(h.doors.length,p.doors.length)
      h.doors.forEach(([x,z,w,g,a,b],j)=>assert([x,z,-a,-b,w,g].every((v,t)=>close(p.doors[j][t],v)),p.id))
    }
  }
  assert.equal(layer('nest').filter(p=>p.roaming).length,12)
  assert.equal(layer('patrol').filter(p=>p.stops).length,20)
  for(const p of layer('start')){
    assert.deepEqual(p.exits,layer('exit').filter(q=>q.z*p.z<0).map(q=>q.name))
    const rival=layer('rival').find(q=>q.id===p.rival)
    assert(rival&&rival.entry===p.id&&rival.x===p.x&&rival.z===p.z,p.id)
    const end=layer('start').find(q=>q.id===p.walk.to)
    assert(end&&end!==p&&p.walk.paths.length===2,p.id)
    const [street,side]=p.walk.paths
    assert.notDeepEqual(street.points,side.points,p.id)
    for(const path of p.walk.paths){
      same(p,path.points[0])
      same(end,path.points.at(-1))
      let length=0
      for(let j=1;j<path.points.length;j++){
        const [x,z]=path.points[j],[u,v]=path.points[j-1]
        length+=Math.hypot(x-u,z-v)
      }
      assert(Math.abs(path.length-length)<.52,p.id)
    }
  }
  for(const p of layer('patrol')){
    assert(p.at===8&&p.trials>0&&p.trials<=96,p.id)
    assert(p.size[0]>=1&&p.size[1]<=6&&p.size[1]>=p.size[0],p.id)
    if(p.stops)assert(p.stops.length===3&&p.size[1]<=p.strength[1],p.id)
  }
  for(const p of d.markers){
    assert.ok(!markers[p.id]&&p.id[0]===key&&Math.abs(p.x)<d.bounds[2]&&Math.abs(p.z)<d.bounds[3],p.id)
    markers[p.id]=p
    assert.ok(d.sites.some(s=>s.id===p.near))
    if(p.mesh)assert(meshIds.has(p.mesh),p.mesh)
    if(p.model)assert.ok(models[p.model]||review[p.model],p.model)
    for(const slug of p.cast||[])assert.ok(cast[slug],slug)
    if(p.shot)assert.ok(d.views.some(f=>f.tag===p.shot),p.shot)
  }
  for(const v of d.views){
    const id=v.tag,file=id+'.webp'
    views.push(file)
    assert.ok(markers[id]&&ids.has(v.group),id)
    assert.ok((v.links||[]).every(tag=>!tag||d.views.some(f=>f.tag===tag)))
    if(/-(rack|freight|aid|stairs)\d+$/.test(id)){
      const owner=markers[v.group]
      assert(owner&&owner.shot===id)
      // Native layout literals are rounded to whole millimetres. Pins retain
      // the original Studio floats. Bound each camera axis to half a step.
      if(owner.approach)assert([v.x,v.z].every((x,j)=>Math.abs(x-owner.approach[j])<.00052),id)
      if(id.includes('-aid'))assert(owner.stair)
      if(id.includes('-rack'))assert(owner.shelf)
    }
    const row=v.occupied?shots[id]:photos.find(f=>f.tag===id)
    assert.ok(row,id)
    for(const axis of ['x','z','yaw','pitch'])assert(close(v[axis],row[axis]),id)
    if(!v.occupied){
      same(markers[id],[v.x,v.z])
      assert(v.night)
      views.push(id+'-night.webp')
      assert.equal(hash('views/'+file),row.digests[0],id)
      assert.equal(hash('views/'+id+'-night.webp'),row.digests[1],id)
      continue
    }
    occupied.push(id)
    assert.ok(row.seconds>row.began&&row.speed>=.28&&row.seconds===v.seconds,id)
    assert(close(row.began,v.began))
    if(markers[id].layer==='patrol')assert(row.began>=8&&row.began<=15,id)
    else assert.equal(row.began,0)
    assert.equal(v.track.length,1+v.seconds/2-Math.floor(row.began/2))
    assert.deepEqual(v.track,row.path)
    assert(close(v.subject[0],row.atX)&&close(v.subject[1],row.atZ))
    assert.equal(hash('views/'+file),row.digest,id)
  }
}
assert.equal(views.length,840)
assert.equal(occupied.length,212)
assert.equal(photos.length,314)
assert.deepEqual(occupied.sort(),Object.keys(shots).sort())
for(const [id,list] of Object.entries(places.props))for(const pin of list)assert.equal(markers[pin]?.model,id)
for(const [id,list] of Object.entries(places.cast))for(const pin of list)assert.ok(markers[pin]?.cast.includes(id))
verify('views',views)
verify('ink',art)
verify('turns',Object.keys(cast).flatMap(id=>[id+'.mp4',id+'.webp']))
console.log('Field atlas verified:',Object.keys(markers).length,'markers,',keys.reduce((n,key)=>n+proof[key].roofs+counts[key].halls,0),'roofs,',
  views.length,'photographs,',occupied.length,'moving subjects,',Object.keys(models).length,
  'street props,',Object.keys(review).length,'review props,',Object.keys(cast).length,
  'turntables and',assets.length,'topology comparisons')
