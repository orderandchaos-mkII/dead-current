// Offline reference statistics only. Do not save the supplied map or positions.
// Pass the public regular maps response to the script. X follows the long
// axis on Customs. Reversing the compass has no effect on share or gaps.
'use strict'
const fs=require('node:fs'),assert=require('node:assert/strict')
const path=__dirname+'/density.json'
const m=Object.values(JSON.parse(fs.readFileSync(process.argv[2]||__dirname+'/../../build/scale-study/tarkov.json')).data.maps).find(m=>m.normalizedName==='customs')
const all=[...m.lootContainers,...m.lootLoose].map(p=>p.position)
const xs=all.map(p=>p.x),low=Math.min(...xs),high=Math.max(...xs)
const idx=(x,n)=>Math.min(n-1,Math.floor(n*(x-low)/(high-low)))
function bins(n){
  const counts=Array(n).fill(0)
  for(const p of all)counts[idx(p.x,n)]++
  return counts
}
const distance=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)
// Occupied 50m cells in a box around known loot, independent of terrain.
// Multiple items in the same locker are not multiple geographical anchors.
const origin=Math.min(...all.map(p=>p.z))
const cells=w=>new Set(all.map(p=>[Math.floor((p.x-low)/w),Math.floor((p.z-origin)/w)].join(','))).size
const start=m.spawns.filter(s=>s.categories.includes('player')&&s.sides.some(side=>['all','pmc'].includes(side)))
const near=start.map(a=>Math.min(...all.map(p=>distance(p,a.position)))).sort((a,b)=>a-b)
const round=v=>Math.round(v*10)/10
const out={
  containers:m.lootContainers.length,loose:m.lootLoose.length,records:all.length,
  span:round(high-low),occupied:[25,50,100].map(w=>[w,cells(w)]),
  tenths:bins(10),thirds:bins(3),toAnyLoot:[.1,.5,.9].map(q=>round(near[Math.ceil(q*near.length)-1]))
}
const source=JSON.stringify(out,null,2)+'\n'
if(process.argv.includes('--write'))fs.writeFileSync(path,source)
else assert.equal(source,fs.readFileSync(path,'utf8'))
console.log(out)
