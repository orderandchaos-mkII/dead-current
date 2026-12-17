// Reduce the engine traces to small, reviewable measurements.
'use strict'
const assert=require('node:assert/strict'), path=require('node:path')
const {execFileSync}=require('node:child_process')
const fs=require('node:fs')
const districts=require('./districts.cjs')
const {locations}=require('../progression/balance.js')
const points=d=>[...new Set(d.places.flatMap(p=>[p.socket,locations[p.id].surface]))]
const executable=process.argv.find(v=>/route-study$/.test(v))||path.join(__dirname,'../../build/route-study')
const args=Object.values(districts).flatMap(d=>points(d).map(idx=>d.key+idx))
const traces=JSON.parse(execFileSync(executable,args,{maxBuffer:8<<20}).toString())
const ground=require('../../tools/world.cjs')
const lots=require('../../tools/loot-sites.cjs')
const round=n=>+n.toFixed(2)
function study(d,i){
  const {kg,mask,paths,views,exposed}=traces[i]
  const m=i?ground.createSilt():ground
  const sites=lots.plan(m,!!i)
  const gaps=m.exits.map(e=>Math.min(...sites.filter(s=>s.pool).map(p=>Math.hypot(p.sx-e.x,p.sz-e.z))))
  const arrivals=(to,phase)=>paths.filter(p=>p[0][0]==='P'&&p[1]===to&&p[2]===phase).sort((a,b)=>a[4]-b[4])
  const leave=paths.filter(p=>p[0][0]==='P'&&p[1][0]==='X'&&p[2]==='start')
  assert.equal(leave.length,12)
  assert.equal(paths.filter(p=>p[2]==='outside').length,12)
  const exits=leave.map(([from,to,,m,t,w,way])=>({from,to,m,t,w,outside:paths.find(p=>p[0]===from&&p[1]===to&&p[2]==='outside')[4],way}))
  const seen=exposed.map(([a,b])=>[a,b,round(m.dist(m.spawns[a],m.spawns[b]))])
  const stops=points(d).map(idx=>{
    const key='L'+idx,start=arrivals(key,'start'),open=arrivals(key,'open')
    const ab=paths.filter(p=>p[0]===key&&p[1][0]==='X').sort((a,b)=>a[3]-b[3])
    assert.equal(ab.length,4)
    assert.equal(start.length,6)
    const s=sites[idx]
    const watchers=views[key].map(n=>[n%171-85,Math.floor(n/171)-85])
    return {idx,name:s.kind,at:[s.x,s.z],spawn:start[0][0],
      race:start.slice(0,3).map(p=>p[4]),both:open[0][4],nearest:ab[0].slice(1,5),
      sight:watchers.length,farthest:round(Math.max(...watchers.map(([x,z])=>Math.hypot(x-s.x,z-s.z))))}
  })
  return {key:d.key,kg,mask,count:paths.length,gaps:gaps.map(round),exits,seen,stops}
}
const out=Object.values(districts).map(study)
for(const {key,count,exits,seen} of out) {
  const range=k=>{
    const a=exits.map(p=>p[k]).sort((a,b)=>a-b)
    return [a[0],(a[5]+a[6])/2,a[11]].map(round)
  }
  console.log(key,count,'traces, min / median / max',range('m'),'m',range('t'),'s running',range('w'),'s walking, visible pairs',seen)
}
const filename=path.join(__dirname,'baseline.json')
if(process.argv.includes('--write'))fs.writeFileSync(filename,JSON.stringify(out)+'\n')
else assert.deepEqual(out,require(filename),'Changed scene, movement or setup. Inspect before updating.')
