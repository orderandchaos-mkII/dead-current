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
assert.equal(assets.length,791)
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
assert.equal(new Set(Object.values(briefs).flat().map(p=>p.name)).size,10)
const counts={
  H:{views:109,bases:131,halls:0,stock:905,freight:26,upper:128,ammo:11,stairs:49,shelves:216,props:304},
  P:{views:126,bases:0,halls:15,stock:747,freight:38,upper:38,ammo:8,stairs:18,shelves:168,props:680}
}
for(const key of keys){
  const count=counts[key],{name,slug,scale}=districts[key]
  const d=load(folder,'data-'+key)
  assert.equal(d.key,key)
  assert.equal(d.source,proof[key].source)
  assert.equal(d.name,name)
  assert.equal(d.slug,slug)
  assert.equal(d.footprints.length,proof[key].roofs+count.bases+count.halls)
  assert.equal(d.footprints.filter(p=>p.access==='sealed').length,count.bases)
  assert.equal(d.footprints.filter(p=>p.sector).length,count.halls)
  assert.equal(new Set(d.footprints.map(p=>p.id)).size,d.buildings)
  assert.equal(d.sites.length,7)
  assert.equal(d.views.filter(v=>!v.occupied).length,count.views)
  assert.equal(d.views.filter(v=>v.occupied).length,48)
  assert.equal(d.heat.runs,96)
  assert.equal(d.heat.militiaStart,10)
  assert(d.heat.observations>300000)
  assert.deepEqual(d.bounds,[-144,-208,144,208].map(n=>n*scale))
  const layer=id=>d.markers.filter(p=>p.layer===id)
  const ids=new Set([...d.markers,...d.footprints].map(p=>p.id))
  assert.equal(ids.size,d.markers.length+d.buildings)
  for(const [id,n] of Object.entries({place:d.sites.length,start:6,exit:4,job:5,gate:14,phone:3,switch:3,span:6,patrol:20,rival:4,nest:12,haunt:12}))
    assert.equal(layer(id).length,n,key+' '+id)
  const gates=layer('gate')
  assert.deepEqual(d.footprints.flatMap(h=>h.doors.map(q=>q[5])).filter(i=>i>=0).sort((a,b)=>a-b),Array.from({length:12},(_,i)=>i))
  for(const p of d.footprints){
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
  assert.equal(layer('job').filter(p=>p.level===1).length,1)
  assert.deepEqual(briefs[key],layer('job').sort((a,b)=>a.address.localeCompare(b.address))
    .map(({id,name,address,building,trader,level})=>({id,name,address,building,trader,...(level?{level}:{})})))
  for(const p of layer('job')){
    const site=d.sites.find(s=>s.id===p.landmark),b=d.footprints.find(h=>h.pin===p.landmark)
    assert(site&&site.job===p.id&&site.name===p.building&&p.shot&&p.container&&p.item&&p.trader,p.id)
    assert.equal(p.address,b.address)
    assert.equal(p.room,b.rooms[p.level||0])
    assert.equal(p.near,p.landmark)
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
  assert(stock.every(m=>Array.isArray(m.approach)&&m.approach.length===2))
  assert.equal(stock.filter(p=>p.name==='Freight case').length,count.freight)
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
    assert.deepEqual(p.supplies,stock.filter(q=>q.stair===p.id).map(q=>q.id))
    for(let level=1;level<p.levels;level++)assert(stock.some(q=>q.stair===p.id&&q.level===level),p.id)
  }
  if(native){
    const r=require('./plates.cjs').index(key)
    for(const [pins,coords] of [[layer('start'),r.spawns],[layer('exit'),r.exits],[layer('span'),r.crossings],[layer('stair'),r.stairs],
      [layer('phone'),r.phones],[layer('switch'),[...r.breakers,r.lift]],[gates,r.doors],[stock,r.stock],
      [layer('prop'),r.props],[layer('rival'),r.rivals],[layer('haunt'),r.visits],[layer('nest'),r.nests]]){
      assert.equal(pins.length,coords.length)
      pins.forEach((pin,i)=>same(pin,coords[i]))
    }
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
      same(p,[h.x,h.z])
      assert(close(p.w,h.w)&&close(p.d,h.d)&&close(p.angle,h.theta*180/Math.PI),p.id)
      assert.equal(h.doors.length,p.doors.length)
      h.doors.forEach(([x,z,w,g,a,b],j)=>assert([x,z,-a,-b,w,g].every((v,t)=>close(p.doors[j][t],v)),p.id))
    }
  }
  for(const p of layer('start'))assert.deepEqual(p.exits,layer('exit').filter(q=>q.z*p.z<0).map(q=>q.name))
  for(const p of layer('patrol'))assert(p.at===10&&p.trials>0&&p.trials<=96,p.id)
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
    assert.equal(row.began,markers[id].layer==='patrol'?10:0)
    assert.equal(v.track.length,(v.seconds-row.began)/2+1)
    assert.deepEqual(v.track,row.path)
    assert(close(v.subject[0],row.atX)&&close(v.subject[1],row.atZ))
    assert.equal(hash('views/'+file),row.digest,id)
  }
}
assert.equal(views.length,566)
assert.equal(occupied.length,96)
assert.equal(photos.length,235)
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
