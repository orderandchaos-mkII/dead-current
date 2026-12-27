// In-motion takes from ordinary raids. These choices were checked for visibility,
// framing and the separation between subjects, including the group shots.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const assert=require('node:assert/strict')
const watch=require('./watch.cjs')
const root=path.resolve(__dirname,'../..')
const archive=path.join(root,'design/maps/archive')
const check=process.argv.includes('--check')
// Keep the camera coordinates for verification after retiring the raw PNGs.
const folder=path.resolve(root,process.env.DC_ATLAS_ACTORS||(check?archive:'captures/local/streets/moving'))
const {keys}=require('./districts.cjs')
const picks=Object.fromEntries(keys.map(key=>[key,Array(watch.slots.length).fill(1)]))
if(!check)require('./screen-capture.cjs').verifyRoll(folder)
fs.mkdirSync(path.join(root,'docs/atlas/views'),{recursive:true})
const data={}
const pending=[]
for(const key of keys){
  const cast=watch.samples(key).filter(p=>p.t<=24)
  const lines=fs.readFileSync(path.join(folder,key+'-points.tsv'),'utf8').trim().split('\n')
  for(const [index,pick] of picks[key].entries()){
    const slot=watch.slots[index]
    const id=key+'N'+String(slot.number).padStart(3,'0')
    const prefix=key+'N'+String(index+1).padStart(3,'0')+'-'+pick
    const line=lines.find(s=>s.startsWith(prefix+'\t'))
    assert(line,prefix)
    const [raid,actor,x,z,yaw,pitch,atX,atZ,pixels,,seconds,speed,startX,startZ]=line.split('\t').slice(1).map(Number)
    assert(pixels>=3500,prefix)
    assert(seconds>=2 && seconds<=24 && speed>=.28,prefix)
    const travel=Math.hypot(startX-atX,startZ-atZ)
    assert(travel>=.499 && travel<=12.001,prefix)
    const rows=cast.filter(p=>p.raid===raid&&p.id===actor&&p.t<=seconds)
    const initial=rows[0],began=initial.t
    if(slot.kind==='patrol')assert(initial.arrival&&began>=watch.first&&began<=watch.ready,prefix)
    else assert.equal(began,0)
    // The first regular sample may fall on the exact arrival tick.
    const trail=[initial,...rows.filter(r=>!r.arrival&&r.t>began)]
    assert.equal(trail.length,1+seconds/2-Math.floor(began/2),prefix)
    const row=trail.at(-1)
    assert.equal(row.t,seconds)
    assert.equal(initial.form,row.form)
    assert(Math.hypot(initial.x-startX,initial.z-startZ)<.002,prefix)
    assert(row&&Math.hypot(row.x-atX,row.z-atZ)<.01,prefix)
    assert.equal(row.kind,slot.kind,prefix)
    if(['patrol','roamer','haunt'].includes(row.kind))assert.equal(initial.post,slot.index,prefix)
    const src=path.join(folder,prefix+'.png')
    const shot=path.join(root,'docs/atlas/views',id+'.webp')
    if(!check)require('./still-image.cjs').source(src)
    pending.push({id,src,shot})
    data[id]={raid,actor,form:row.form,territory:row.kind==='haunt'?initial.post:undefined,x,z,yaw:yaw-Math.PI/2,pitch,atX,atZ,began,seconds,speed,startX,startZ,
      path:trail.map(p=>[p.x,p.z])}
  }
}
for(const {id,src,shot} of pending){
    if(!check)execFileSync('cwebp',['-quiet','-noalpha','-m','5','-q','85','-sharp_yuv',src,'-o',shot])
    assert(fs.statSync(shot).size>8000)
    const digest=require('node:crypto').createHash('sha256').update(fs.readFileSync(shot)).digest('hex')
    data[id].digest=digest
}
const record=path.join(archive,'occupied.json')
const text=JSON.stringify(data,null,2)+'\n'
if(check)assert.equal(fs.readFileSync(record,'utf8'),text)
else {
  for(const key of keys)fs.copyFileSync(path.join(folder,key+'-points.tsv'),path.join(archive,key+'-points.tsv'))
  fs.writeFileSync(record,text)
}
console.log(Object.keys(data).length,'moving subjects checked against native patrols')
