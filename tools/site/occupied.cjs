// In-motion takes from ordinary raids. These choices were checked for visibility,
// framing and the separation between subjects, including the group shots.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const assert=require('node:assert/strict')
const watch=require('./watch.cjs')
const root=path.resolve(__dirname,'../..')
const folder=path.join(root,'captures/local/streets/moving')
const picks={
  K:[2,1,4,2,3,5,2,2,1,4,4,3,1,1,2,3,4,1,2,3,2,1,4,1,1,1,3,1,3,4,2,5,5,2,3,2],
  S:[3,4,3,5,4,3,1,5,2,3,2,3,4,2,1,1,4,2,1,4,2,2,1,1,1,1,1,1,2,1,2,1,2,5,3,1]
}
const check=process.argv.includes('--check')
const data={}
for(const key of ['K','S']){
  assert.equal(picks[key].length,36)
  const cast=watch.samples(key).filter(p=>p.t<=24)
  const lines=fs.readFileSync(path.join(folder,key+'-points.tsv'),'utf8').trim().split('\n')
  for(const [index,pick] of picks[key].entries()){
    const id=key+'N'+String(index+1).padStart(3,'0'),prefix=id+'-'+pick
    const line=lines.find(s=>s.startsWith(prefix+'\t'))
    assert(line,prefix)
    const [raid,actor,x,z,yaw,pitch,atX,atZ,pixels,,seconds,speed,startX,startZ]=line.split('\t').slice(1).map(Number)
    assert(pixels>=3500,prefix)
    assert(seconds>=2 && seconds<=24 && speed>=.28,prefix)
    const travel=Math.hypot(startX-atX,startZ-atZ)
    assert(travel>=.499 && travel<=12.001,prefix)
    const trail=cast.filter(p=>p.raid===raid&&p.id===actor&&p.t<=seconds)
    assert.equal(trail.length,seconds/2+1,prefix)
    const row=trail.at(-1),initial=trail[0]
    assert.equal(row.t,seconds)
    assert.equal(initial.t,0)
    assert.equal(initial.form,row.form)
    assert(Math.hypot(initial.x-startX,initial.z-startZ)<.002,prefix)
    assert(row&&Math.hypot(row.x-atX,row.z-atZ)<.01,prefix)
    assert.equal(row.kind,index<4||index>=22?'patrol':index<10?'nest':index<14?'rival':'haunt')
    if(index<4||index>=22)assert.equal(row.post,index<4?index:index-18)
    const src=path.join(folder,prefix+'.png')
    const shot=path.join(root,'docs/atlas/views',id+'.webp')
    if(!check)execFileSync('cwebp',['-quiet','-m','5','-q','85','-sharp_yuv',src,'-o',shot])
    assert(fs.statSync(shot).size>8000)
    const digest=require('node:crypto').createHash('sha256').update(fs.readFileSync(shot)).digest('hex')
    data[id]={raid,actor,form:row.form,x,z,yaw,pitch,atX,atZ,seconds,speed,startX,startZ,
      path:trail.map(p=>[p.x,p.z]),digest}
  }
}
const record=path.join(root,'design/maps/archive/occupied.json')
const text=JSON.stringify(data,null,2)+'\n'
if(check)assert.equal(fs.readFileSync(record,'utf8'),text)
else fs.writeFileSync(record,text)
console.log(Object.keys(data).length,'moving subjects checked against native patrols')
