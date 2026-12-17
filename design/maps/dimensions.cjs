// Run against an optional, ignored public map snapshot. Keep measurements only.
'use strict'
const fs=require('node:fs'), path=require('node:path')
const root=path.join(__dirname,'../..')
const maps=Object.values(JSON.parse(fs.readFileSync(process.argv[2]||path.join(root,'build/scale-study/tarkov.json'))).data.maps)
const world=require('../../tools/world.cjs')
const diff=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)
function size(p){
  const span=key=>{
    const v=p.map(t=>t[key])
    return Math.round(Math.max(...v)-Math.min(...v))
  }
  if(!p.length||p.some(q=>!Number.isFinite(q.x+q.z))) throw Error('Incomplete map positions')
  return [span('x'),span('z'),Math.round(Math.max(...p.map(a=>Math.max(...p.map(b=>diff(a,b))))))]
}
const study=[]
for(const id of ['factory','the-lab','ground-zero','reserve','streets-of-tarkov','interchange','customs','woods','shoreline','lighthouse']){
  const m=maps.find(m=>m.normalizedName===id)
  const start=m.spawns.filter(s=>s.categories.includes('player')&&s.sides.some(side=>['all','pmc'].includes(side))).map(s=>s.position)
  const leave=m.extracts.filter(e=>['shared','pmc'].includes(e.faction)).map(e=>e.position)
  // A far pair of marker centres is independent of map rotation. A
  // rectangular X/Z span need not be aligned to cardinal directions.
  study.push({id,players:m.players,clock:m.raidDuration,n:[start.length,leave.length],
    span:size([...start,...leave]),loot:size([...m.lootLoose,...m.lootContainers].map(s=>s.position))})
}
for(const [i,d] of [world,world.createSilt()].entries()){
  const sites=require('../../tools/loot-sites.cjs').plan(d,i===1)
  study.push({id:i?'Silt Marsh':'Kestrel',players:'1–6',clock:8,n:[d.spawns.length,d.exits.length],
    span:size([...d.spawns,...d.exits]),loot:size(sites.map(s=>({x:s.sx??s.x,z:s.sz??s.z})))})
}
const out=JSON.stringify(study.map(({id,players,clock,n,span,loot})=>[id,players,clock,n,span,loot])).replaceAll('],["','],\n ["').replace('[[','[\n [').replace(']]]',']]\n]')+'\n'
if(process.argv.includes('--write'))fs.writeFileSync(path.join(__dirname,'dimensions.json'),out)
else process.stdout.write(out)
