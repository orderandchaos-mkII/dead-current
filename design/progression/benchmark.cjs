// Optional, offline research audit. Takes public community JSON snapshots.
// Only the numeric comparison belongs with the game. No third party assets.
'use strict'
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict')
const input=path.resolve(process.argv[2]||path.join(__dirname,'../../build/economy-source'))
const dest=path.resolve(__dirname,'../../references/progression')
const read=key=>JSON.parse(fs.readFileSync(path.join(input,'regular-'+key+'.json'))).data
const recipes=read('crafts'),stations=read('hideout'),{items}=read('items')
const {tasks,questItems}=read('tasks'), contacts=read('traders')
const rows=Object.values(stations).flatMap(st=>st.levels.map(l=>({...l,station:st.id})))
const ordered=a=>a.toSorted((x,y)=>x-y)
const median=list=>{const a=ordered(list);return (a[Math.floor(a.length/2)]+a[Math.floor((a.length-1)/2)])/2}
const distinct=a=>new Set(a).size
const tools=r=>r.requiredItems.filter(i=>i.attributes.tool)
function metrics(rr){
  const input=rr.flatMap(r=>r.requiredItems)
  return {
    records:rr.length,products:distinct(rr.map(r=>r.productItem.item)),
    tools:rr.filter(r=>tools(r).length).length,toolTypes:distinct(rr.flatMap(tools).map(i=>i.item)),
    unlocked:rr.filter(r=>r.taskUnlock).length,questParts:rr.filter(r=>r.requiredQuestItems.length).length,
    restricted:rr.filter(r=>r.gameEditions.length).length,
    ingredients:input.length,toolLines:input.filter(i=>i.attributes.tool).length,
    medianSec:median(rr.map(r=>r.duration))
  }
}
const group={}
for (const s of Object.values(stations)){
  const active=recipes.filter(r=>r.station===s.id)
  if(active.length)group[s.normalizedName]={...metrics(active),levels:s.levels.map(l=>active.filter(r=>r.level===l.level).length)}
}
const inputs=rows.flatMap(r=>r.itemRequirements)
const material=inputs.filter(i=>!['roubles','dollars','euros'].includes(items[i.item].normalizedName))
const report={
  mode:'regular',stations:Object.keys(stations).length,stages:rows.length,
  construction:inputs.length,partTypes:distinct(material.map(x=>x.item)),
  physicalUnits:material.reduce((n,x)=>n+x.count,0),markedLines:material.filter(i=>i.attributes.foundInRaid).length,
  traderGates:rows.filter(l=>l.traderRequirements.length).length,skillGates:rows.filter(l=>l.skillRequirements.length).length,
  all:metrics(recipes),group
}
assert.equal(distinct(recipes.map(c=>c.id)),recipes.length)
assert.equal(distinct(rows.map(c=>c.id)),rows.length)
const nice=key=>key.replaceAll('-',' ').replace(/^./,x=>x.toUpperCase())
function title(object){
  if(!object)throw Error('Missing definition')
  if(!object.wikiLink)return nice(object.normalizedName)
  return decodeURIComponent(object.wikiLink.split('/').at(-1)).replaceAll('_',' ')
}
const name=id=>nice(stations[id].normalizedName)
const label=x=>x.count+' × '+title(items[x.item])+(x.attributes.foundInRaid?' [extracted]':'')+(x.attributes.functional?' [working]':'')
const join=arr=>arr.join('  ·  ')
const out=[]
for(const s of rows){
  const guards=s.stationLevelRequirements.map(t=>name(t.station)+' '+t.level)
  guards.push(...s.traderRequirements.map(t=>title(contacts[t.trader])+' '+t.requirementType+' '+t.compareMethod+' '+t.value),
    ...s.skillRequirements.map(t=>t.skill+' '+t.level))
  out.push(['Build',name(s.station),s.level,s.constructionTime,join(s.itemRequirements.map(label)),'',join(guards),'',s.id])
}
let missing=0
for(const r of recipes){
  assert.ok(stations[r.station].levels.find(l=>l.level===r.level))
  const gates=r.taskUnlock?['Complete '+title(tasks[r.taskUnlock])]:[]
  if(r.gameEditions.length)gates.push('Edition '+r.gameEditions.join(' or '))
  for(const q of r.requiredQuestItems){
    const object=questItems[q.item]||items[q.item]
    if(!object)missing++
    gates.push('Quest item '+(object?title(object):'ID '+q.item)+(q.count?' × '+q.count:'')+
      (q.consumed===true?' (consumed)':q.consumed===false?' (returned)':' (disposition unspecified)'))
  }
  out.push(['Craft',name(r.station),r.level,r.duration,join(r.requiredItems.filter(i=>!i.attributes.tool).map(label)),
    join(tools(r).map(label)),join(gates),label(r.productItem),r.id])
}
report.unresolvedQuestNames=missing
const heading=['Action','Facility','Level','Seconds','Inputs','Tools','Other requirements','Output','Record']
out.sort((a,b)=>a[1].localeCompare(b[1])||a[2]-b[2]||a[0].localeCompare(b[0])||a[7].localeCompare(b[7]))
const csv=[heading,...out].map(row=>row.map(v=>'"'+String(v).replaceAll('"','""')+'"').join(',')).join('\r\n')
fs.mkdirSync(dest,{recursive:true})
fs.writeFileSync(path.join(dest,'requirements.csv'),'\uFEFF'+csv+'\r\n')
const esc=v=>String(v).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;')
const page=`<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Station and recipe index · research copy</title>
<style>body{background:#13151e;color:#f4ede1;margin:4vw;font:16px/1.45 system-ui}h1{letter-spacing:-.04em}a,b{color:#7ef6d5}table{border-collapse:collapse;font-size:14px;min-width:840px}td,th{text-align:left;border-bottom:1px solid #414451;padding:12px;vertical-align:top}th,nav{background:#212536}td:first-child{color:#ffa6c3}nav{position:sticky;top:0;padding:12px;display:flex;flex-wrap:wrap;gap:10px;align-items:baseline}input,select{background:#13151e;color:white;border:1px solid #616476;padding:9px;font:inherit}label{display:flex;flex-direction:column;font-size:14px}div{overflow:auto}p{max-width:80ch}</style>
<h1>Hideout requirement index</h1>
<p>Local research copy from <a href="https://json.tarkov.dev/regular/hideout">Tarkov.dev facilities</a> and <a href="https://json.tarkov.dev/regular/crafts">crafts</a> · regular mode · ${rows.length} stages · ${recipes.length} records. <a href="requirements.csv">Open CSV with IDs</a></p>
<p>Tool flags and quest items are separate. A missing quantity remains unspecified. ${missing} quest input name(s) were absent from the companion tables. These records retain their source IDs. The published data may lag the game.</p>
<nav><label>Search<input type="search" placeholder="Ingredient, tool, task…" id="q"></label><label>Facility<select id="place"><option value="">All facilities</option>${[...new Set(out.map(d=>d[1]))].map(x=>'<option>'+esc(x)+'</option>').join('')}</select></label><label>Action<select id="kind"><option value="">All</option><option>Build</option><option>Craft</option></select></label><b role="status" id="how"></b></nav>
<div><table><thead><tr>${heading.slice(0,-1).map(k=>'<th>'+k+'</th>').join('')}</tr></thead><tbody>
${out.map(row=>'<tr>'+row.slice(0,-1).map(v=>'<td>'+esc(v)+'</td>').join('')+'</tr>').join('\n')}
</tbody></table></div><script>
const by=id=>document.getElementById(id), rows=[...document.querySelectorAll('tbody tr')]
function filter(){let shown=0
for(const row of rows){
  row.hidden=!!((by('kind').value&&row.cells[0].textContent!==by('kind').value)||(by('place').value&&row.cells[1].textContent!==by('place').value)||!row.textContent.toLowerCase().includes(by('q').value.toLowerCase()))
  if(!row.hidden)shown++
}
by('how').textContent=shown+' of '+rows.length
}
document.addEventListener('input',filter); filter()
</script></html>`
fs.writeFileSync(path.join(dest,'index.html'),page+'\n')
const data=JSON.stringify(report,null,2)+'\n'
if(process.argv.includes('--write'))fs.writeFileSync(path.join(__dirname,'benchmark.json'),data)
console.log(report.stations,'stations,',report.stages,'stages,',report.all.records,'recipes. Missing quest input names',missing)
