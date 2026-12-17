/* Offline balance report. From the project root run
   node design/progression/project.cjs --write
   With no arguments, rebuild and compare. --quick only prints a smoke run. */
'use strict'
const {simulate,styles,stream,defaults,practice,rate}=require('./simulate.cjs')
const {P,C,items,rooms,grants,full,bill,rawKeys,add}=require('./sources.cjs')
const {index,bands,shelves}=require('./market.cjs')
const {economy}=require('./economy.cjs')
const {practiceTrip}=require('./journey.cjs')
const reference=require('./benchmark.json')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const quick=process.argv.includes('--quick')
const seed=14836
const cohortN=quick?18:2000, sensitivityN=quick?10:750
const experiments=[
  ['baseline','Same seeds, unchanged',{}],
  ['rewards','No material payouts on story jobs',{rewards:false}],
  ['protection','No recovery jobs',{protection:false}],
  ['joint','Contacts never share inspection records',{joint:P.preferred}],
  ['hunt','Avoid all organ hunts',{style:{hunt:0}}],
  ['rush','Enter with 32% base survival',{style:{survive:.32}}],
  ['wandering','Pick rooms without targeting parts',{style:{focus:0}}],
  ['empty','Only 58% of target rooms searched',{style:{covered:.58}}],
  ['field','Find bags or claim a Satchel',{packs:'field'}],
  ['fixed','Guaranteed Courier, later Survey',{packs:'fixed'}],
  ['compare','Always ask all three buyers',{selling:'compare'}],
  ['low','Always take the worst offer',{selling:'low'}],
  ['bag','Unlimited cargo and mass',{bag:false}],
  ['noDeposit','Skip mission deposits',{deposits:false}],
  ['plan','Pursue every tier from day one',{plan:false}],
  ['parallel','One powered line at all levels',{parallel:false}],
  ['instant','Zero production time',{timed:false}],
  ['compact','Eight-minute rooms and 39% second stops',{style:{compact:true,pair:.39}}],
  ['linger','Stay six more minutes before extracting',{style:{linger:6}}],
  ['single','Only ever check one compound',{style:{pair:0}}],
  ['short','Half-hour sessions',{session:30}]
]
function trim(x){return Number(x.toFixed(2))}
function percent(a,b){return trim(100*a/b)}
function summarize(values){
  const xs=[...values].sort((a,b)=>a-b)
  const at=p=>trim(xs[Math.ceil(p*xs.length)-1])
  return [at(.1),at(.5),at(.9)]
}
function report(runs,short=false) {
  const n=runs.length
  const cols=short?['stocked','stockDays','finished','days','G1','tier1','tier2','raids','tail','campaign','freePacks','recovered']:Object.keys(runs[0].milestone)
  const stats=Object.fromEntries(cols.map(k=>[k,summarize(runs.map(r=>{
    const x=r.milestone[k]
    assert.ok(Number.isFinite(x),k+' needs a measurement')
    return x
  }))]))
  const xs=runs.map(r=>r.milestone.stocked)
  const range=[xs.filter(x=>x<40).length,xs.filter(x=>x>=40&&x<=100).length,xs.filter(x=>x>100).length].map(v=>percent(v,n))
  const out={n,stats,range}
  if(!short){
    out.cdf=Array.from({length:81},(_,i)=>percent(xs.filter(x=>x<=2*i).length,n))
    const last={},rescued={}
    for(const r of runs){
      add(last,{[r.last]:1})
      add(rescued,r.rescued)
    }
    out.recoveries=Object.fromEntries(Object.entries(rescued).map(([k,num])=>[k,trim(num/n)]))
    out.late=rawKeys.map(k=>[k,percent(last[k]||0,n)]).filter(a=>a[1]).sort((a,b)=>b[1]-a[1])
  }
  return out
}
// Independent practice runs allow the same skill curve to extend past the
// last upgrade. Use each cohort's measured survival rate, including risk.
function progress(who,observed){
  const style=styles[who],ids=P.skills.map(s=>s.id)
  const marks=Object.fromEntries(ids.map(k=>[k,Array.from({length:21},()=>[])]))
  for(let n=0;n<(quick?12:500);n++){
    const rand=stream((seed+n)^0x128c673),work=stream((seed+n)^0x97cb6821),xp={}
    const ranks=Object.fromEntries(ids.map(k=>[k,0]))
    let active=0
    for(const k of ids)marks[k][0].push(0)
    while(ids.some(k=>ranks[k]<20)){
      const length=rand()*100<observed?practiceTrip(style,rand):2+4.5*rand()
      active+=length+style.kit
      practice(xp,length,work,ids)
      for(const s of P.skills){
        while(ranks[s.id]<20&&xp[s.id]>=P.threshold(s,ranks[s.id]+1)){
          marks[s.id][++ranks[s.id]].push(active/60)
        }
      }
      if(active>240*60)throw Error('Mastery did not converge')
    }
  }
  return Object.fromEntries(ids.map(k=>[k,marks[k].map(summarize)]))
}
const series={}
const run=(n,who,opt={})=>Array.from({length:n},(_,i)=>simulate(seed+i,who,opt))
let base
for(const who of Object.keys(styles)) {
  const runs=run(cohortN,who)
  if(who==='regular')base=runs.slice(0,sensitivityN)
  const data=series[who]=report(runs)
  data.curves=progress(who,data.stats.survival[1])
  console.log(who,'hours',data.stats.stocked,'days',data.stats.stockDays,'within target',data.range,'last',data.late[0])
}
const scenarios=experiments.map(([id,label,opt])=>{
  const list=id==='baseline'?base:run(sensitivityN,'regular',opt)
  const data=report(list,true)
  const delta=Object.fromEntries(['stocked','finished','G1','days','campaign'].map(k=>[k,summarize(list.map(({milestone:m},i)=>m[k]-base[i].milestone[k]))]))
  console.log(id,data.stats.stocked.join(' / '),'finished',data.stats.finished[1], 'median paired change',delta.stocked[1])
  return {id,label,opt,...data,delta}
})
const showRooms=Object.fromEntries(Object.entries(rooms).map(([k,r])=>[k,{...r,modes:r.modes.map(({risk,occ,odds})=>({risk,occ,odds}))}]))
const tiers=[1,2,3].map(t=>bill(P.steps.filter(x=>x.tier<=t)))
const fees=P.steps.reduce((s,row)=>s+row.fee,0)
const income=C.jobs.reduce((s,row)=>s+row.credits,0)
const data={seed,styles,defaults,rate,series,scenarios,items,rooms:showRooms,full,tiers,grants,fees,income,index,bands,shelves,economy,reference}
const source='// Generated by project.cjs. No downloads or runtime dependencies.\nconst Report = '+JSON.stringify(data,(k,x)=>typeof x==='number'?Number(x.toFixed(7)):x)+'\nif(typeof module!=="undefined")module.exports=Report\n'
const output=__dirname+'/results.js'
if(!quick){
  if(process.argv.includes('--write'))fs.writeFileSync(output,source)
  else assert.equal(fs.readFileSync(output,'utf8')===source,true,'Stale results. Re-run project.cjs --write')
}
