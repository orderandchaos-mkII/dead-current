// Release validation must work on a fresh checkout without private captures.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const {release}=require('./photographs.cjs')
const proof=require('./plates.cjs').check()
const shots=require('../../design/maps/archive/occupied.json')
const folder=path.resolve(__dirname,'../../docs/atlas')
const archive=path.resolve(__dirname,'../../design/maps/archive')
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
    if(file.endsWith('.webp'))assert.equal(part.toString('ascii',8,12),'WEBP',file)
    if(file.endsWith('.mp4'))assert.equal(part.toString('ascii',4,8),'ftyp',file)
  }
}
const models=load(folder,'library').models,cast=load(folder,'cast'),places=load(folder,'placements')
const art=new Set(Object.values(models).map(m=>m.group+'.webp'))
const views=[],occupied=[],markers={}
assert.equal(Object.keys(models).length,115)
assert.equal(art.size,19)
assert.equal(Object.keys(cast).length,23)
for(const key of 'KS'){
  const name='data-'+key,full=load(archive,name),d=load(folder,name)
  assert.equal(JSON.stringify(release(full))===JSON.stringify(d),true,name+' out of sync with survey')
  assert.equal(d.source,proof[key].source)
  assert.equal(d.footprints.length,proof[key].roofs)
  assert.equal(new Set(d.footprints.map(p=>p.id)).size,d.buildings)
  assert.equal(d.sites.length,12)
  assert.equal(d.markers.filter(p=>p.layer==='patrol').length,20)
  assert.equal(d.markers.filter(p=>p.layer==='patrol'&&p.trials===96&&p.size[0]>0).length,14)
  assert.equal(d.views.filter(v=>v.occupied).length,48)
  const open=d.footprints.filter(f=>f.access!=='sealed')
  assert.equal(open.length,key==='K'?188:166)
  assert.ok(open.every(f=>f.doors.length>=2))
  const backs=d.footprints.filter(f=>f.access==='sealed')
  assert.equal(backs.length,require('../districts/street-plan.cjs').schedule[key].flatMap(a=>a[1]).length)
  assert.ok(backs.every(f=>f.doors.length===0))
  if(key==='K'){
    const shop=d.footprints.find(h=>h.id==='K-031')
    const pair=d.views.filter(v=>v.group===shop.id)
    assert.deepEqual(pair.map(v=>v.kind),['front','hall'])
    assert.equal(shop.angle,0)
    assert.ok(Math.abs(pair[1].x-shop.x)<shop.w/2&&Math.abs(pair[1].z-shop.z)<shop.d/2)
    assert.ok(Math.abs(pair[0].x-shop.x)>shop.w/2||Math.abs(pair[0].z-shop.z)>shop.d/2)
  }
  assert.equal(d.heat.runs,96)
  assert.deepEqual(d.bounds,[120,66,880,484])
  for(const p of d.sites){
    const roofs=d.footprints.filter(f=>f.pin===p.id)
    assert.equal(roofs.length,1,p.id)
    assert.ok(roofs[0].doors.length,p.id)
    art.add(p.id+'-out.webp')
  }
  for(const p of d.markers){
    assert.ok(!markers[p.id],p.id)
    markers[p.id]=p
    if(p.model)assert.ok(models[p.model],p.model)
    for(const slug of p.cast||[])assert.ok(cast[slug],slug)
    if(p.shot)assert.ok(d.views.some(f=>f.tag===p.shot),p.shot)
  }
  for(const v of d.views){
    const id=v.tag,file=id+'.webp'
    views.push(file)
    assert.ok(markers[id],id)
    assert.ok((v.links||[]).every(tag=>!tag||d.views.some(f=>f.tag===tag)))
    if(!v.occupied)continue
    occupied.push(id)
    const row=shots[id]
    assert.ok(row&&row.seconds>=2&&row.speed>=.28&&row.seconds===v.seconds,id)
    assert.deepEqual(v.track,row.path)
    assert.equal(v.track.length,v.seconds/2+1)
    for(const [i,j] of [[v.x,row.x],[v.z,row.z],[v.yaw,row.yaw],[v.pitch,row.pitch],
      [v.subject[0],row.atX],[v.subject[1],row.atZ]])assert.ok(Math.abs(i-j)<.000051,id)
    assert.equal(createHash('sha256').update(bytes('views/'+file)).digest('hex'),row.digest,id)
  }
}
assert.equal(views.length,179)
assert.equal(occupied.length,96)
assert.deepEqual(occupied.sort(),Object.keys(shots).sort())
for(const [id,list] of Object.entries(places.props))for(const pin of list)assert.equal(markers[pin]?.model,id)
for(const [id,list] of Object.entries(places.cast))for(const pin of list)assert.ok(markers[pin]?.cast.includes(id))
verify('views',views)
verify('ink',art)
verify('turns',Object.keys(cast).flatMap(id=>[id+'.mp4',id+'.webp']))
console.log('Field atlas verified:',Object.keys(markers).length,'markers,',proof.K.roofs+proof.S.roofs,'roofs,',
  views.length,'photographs,',occupied.length,'moving subjects,',Object.keys(models).length,
  'props and',Object.keys(cast).length,'turntables')
