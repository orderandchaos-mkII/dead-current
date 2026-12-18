// Offline checks only. Close passes on the same crossing are opportunities
// for contact. They are not hit rates, PvP kills, or live player telemetry.
'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const R=require('./routes.js'), F=require('./flows.js'), districts=require('./districts.cjs')
const {specials,screen}=require('./cover.cjs')
const baseline=require('./baseline.json')
const sizes=require('./dimensions.json')
const P=require('../progression/balance.js')
const arc=[['Stella Montis',401,279,.112],['Buried City',849,829,.550],['Riven Tides',1046,701,.577],
  ['The Blue Gate',1078,990,.756],['Pendola Pass',1294,1124,.891],['Dam Battlegrounds',1292,1270,1.331],['Spaceport',1631,1175,1.473]]
const N=1200,seed=21886
const pct=(n,total)=>R.round(100*n/total)
const median=list=>{const sorted=[...list].sort((a,b)=>a-b);return [.1,.5,.9].map(q=>R.round(sorted[Math.ceil(sorted.length*q)-1]))}
const spawns=Array.from({length:6},(_,i)=>'P'+i)
const min=x=>Math.min(...x)
const clocks=[20,30,35]
function audit(g){
  const {d}=g
  const fabric=require('./fabric.cjs').build(g)
  const {blocks,left,rays,margin}=screen(g,fabric)
  assert.deepEqual(left,[])
  const clearances=require('./fabric.cjs').clearances(g,[...fabric.parcels,...d.exits,...fabric.yards],blocks)
  const sight=require('./eyes.cjs').audit(g,fabric,blocks)
  assert.deepEqual(sight.overlaps,[])
  assert.ok(sight.far<25)
  assert.ok(margin>=2.5)
  const rooms=F.missions(d.key)
  const all=specials(g)
  let nearest=Infinity,minWalk=Infinity,minStart=Infinity,diversions=0,missing=0
  assert.equal(g.cache.length,d.key==='K'?10:12)
  for(const a of all){
    const bias=R.gap(g.nodes[a.id],a)
    for(const [j,x] of d.exits.entries()){
      nearest=Math.min(nearest,R.gap(x,a))
      const via=R.leg(g,a.id,'X'+j)
      minWalk=Math.min(minWalk,via.dist-bias)
    }
    for(const p of spawns)minStart=Math.min(minStart,R.leg(g,p,a.id).dist-bias)
  }
  // All six crossings and all exit pairs must be independently usable.
  let forced=0,closed=0,missions=0
  const dash=[]
  for(const p of spawns){
    const exits=R.exits(p)
    assert.equal(exits.length,2)
    for(const to of exits){
      dash.push(R.leg(g,p,to).dist)
      for(let via=0;via<6;via++){
        const a=R.leg(g,p,to,{via,aversion:5.2})
        assert.equal(R.gate(g,a).gate,via)
        assert.ok(!R.gate(g,a).deck,'Quiet route forced onto exposed deck')
        assert.ok(a.path.slice(1,-1).every(id=>!['place','exit','spawn'].includes(g.nodes[id].type)))
        forced++
        const b=R.leg(g,p,to,{closed:via})
        assert.notEqual(R.gate(g,b).gate,via)
        closed++
      }
    }
    for(const a of d.places){
      const primary=R.leave(g,p,a.id,{aversion:3.6})[0],other=R.divert(g,p,primary)
      assert.notEqual(primary.to,other.to)
      assert.equal(other.edges.filter(j=>primary.edges.includes(j)).length,0)
      const cross=R.gate(g,primary)
      if(cross)assert.notEqual(cross.gate,R.gate(g,other)?.gate)
      if(a.danger==='surge'&&R.time(primary,2.9)+4>120)missing++
      diversions++
    }
    for(const stage of rooms){
      const t=F.route(g,{mode:'mission',spawn:p,room:stage.room})
      assert.ok(t.stops[0].id===stage.room&&t.time<28*60)
      missions++
    }
  }
  assert.ok(nearest>=275&&minWalk>=300&&minStart>=250)
  // A thin connector represents reserved local geometry. Do not draw any
  // separate through-road across the 18 m core of a searchable building.
  let road=Infinity
  for(const a of d.places){
    for(const e of g.edges){
      if([e.a,e.b].includes(a.id))continue
      const path=e.path.map(([x,y])=>({x,y}))
      path.slice(1).forEach((v,i)=>{road=Math.min(road,R.lineGap(a,v,path[i]))})
    }
  }
  assert.ok(road>=18)
  const quick=d.places.map(a=>{
    const chase=spawns.map(p=>R.leg(g,p,a.id).dist/4.65).sort((a,b)=>a-b)
    const haul=spawns.map(p=>R.leave(g,p,a.id,{aversion:3.6})[0].dist)
    return {id:a.id,first:R.round(chase[0]),second:R.round(chase[1]),haul:median(haul)}
  })
  const result={nearest:R.round(nearest),minWalk:R.round(minWalk),minStart:R.round(minStart),
    rays,sight,...clearances,margin:Math.floor(margin*100)/100,road:R.round(road),diversions,forced,closed,missions,dash:median(dash),missing,quick}
  console.log(d.name,JSON.stringify({...result,quick:undefined}))
  const plan=require('./structures.cjs').survey(g,fabric,blocks)
  const access=require('./access.cjs').audit(g,{d,plan,fabric,blocks})
  return {blocks,result,fabric,plan,access}
}
function simulate(g){
  let state=seed+g.d.key.charCodeAt(0)
  function roll(){state=(Math.imul(1664525,state)+1013904223)>>>0;return state/4294967296}
  const pick=v=>v[Math.floor(roll()*v.length)]
  const missions=F.missions(g.d.key)
  const modes=['quiet','stock','mission','rare','hunt','late']
  const playerMix=[22,24,23,16,8,7],rivalMix=[25,35,0,15,5,20]
  const edgeUse=g.edges.map(()=>0),edgeVisits=g.edges.map(()=>0)
  const choose=mix=>{
    let slot=roll()*100
    return modes.find((k,i)=>(slot-=mix[i])<0)
  }
  const report=Object.fromEntries(modes.map(k=>[k,{t:[],dist:[],meet:0,versus:0,exits:[0,0,0,0],spans:[0,0,0,0,0,0]}]))
  const visits=modes.map(()=>0),passes=modes.map(()=>0),buckets=Array(30).fill(0)
  const stakes=g.d.places.map(p=>p.id)
  const travel=[]
  for(let run=0;run<N;run++){
    const seen=new Set(), schedule=visits.map(()=>[])
    // Four rival origin proxies staggered behind the six runner corridors.
    // Their final physical insertion points need a separate playable test.
    const watch=Math.floor(roll()*6)
    for(let i=0;i<10;i++){
      const npc=i>=6,spawn=spawns[(npc?i+run:i)%6]
      const mode=choose(npc?rivalMix:playerMix)
      const room=mode==='mission'?pick(missions).room:mode==='hunt'?F.placeFor(g,mode,spawn):
        mode==='rare'?pick([...stakes,...stakes.filter(k=>P.locations[k].guarded)]):
        roll()<.43?pick(stakes):F.placeFor(g,mode,spawn)
      const choice=roll()<.5?1:0
      const scale=.82+.32*roll(),delay=.63+1.02*roll()
      const candidate=F.route(g,{mode,spawn,room,choice,watch,scale,delay,found:false})
      // A separate stop decision after arrival. These are design rates
      // for leaving early with something worth keeping, not shelf odds.
      const cut=(mode==='rare'&&roll()<.14)||(mode==='stock'&&roll()<.24)
      const t=cut?F.route(g,{mode,spawn,room,choice,watch,scale,delay,found:true}):candidate
      const lag=npc?45+165*roll():0
      const stats=report[mode]
      if(!npc){
        stats.t.push(t.time);stats.dist.push(t.m);stats.exits[+t.stops.at(-1).id[1]]++
        travel.push(t.time)
        for(let j=0;j<30&&j*60<t.time;j++)buckets[j]++
      }
      for(const z of t.gates){
        schedule[z.id].push({at:z.at+lag,index:i,mode})
        visits[z.id]++
        if(!npc)stats.spans[z.id]++
      }
      for(const ei of new Set(t.trace.map(t=>t.edge))) {edgeVisits[ei]++;seen.add(ei)}
    }
    for(const ei of seen)edgeUse[ei]++
    const near=new Set(),rivals=new Set()
    schedule.forEach((rows,i)=>{
      for(const a of rows){
        const others=rows.filter(b=>a.index!==b.index&&Math.abs(a.at-b.at)<=18)
        if(!others.length)continue
        passes[i]++
        if(a.index>=6||near.has(a.index))continue
        near.add(a.index);report[a.mode].meet++
      }
      for(const a of rows)if(a.index<6&&!rivals.has(a.index)&&rows.some(b=>b.index>=6&&Math.abs(a.at-b.at)<=18)){
        rivals.add(a.index);report[a.mode].versus++
      }
    })
  }
  const outcomes=a=>clocks.map(m=>[pct(a.filter(t=>t<=(m-2)*60).length,a.length),
                                   pct(a.filter(t=>t>m*60).length,a.length)])
  const series={}
  for(const [k,row] of Object.entries(report)){
    const n=row.t.length
    series[k]={n,dist:median(row.dist),t:median(row.t),meet:pct(row.meet,n),rival:pct(row.versus,n),
      exits:row.exits.map(v=>pct(v,n)),spans:row.spans,outcomes:outcomes(row.t)}
  }
  const volume=visits.reduce((a,b)=>a+b)
  const spans=visits.map((n,i)=>({traffic:pct(n,volume),contact:pct(passes[i],n),passes:n}))
  assert.ok(spans.every(s=>s.passes>0))
  console.log('n',travel.length,'seconds',median(travel),'clock',outcomes(travel),'share',spans.map(a=>a.traffic))
  return {series,spans,visit:edgeVisits.map(n=>pct(n,10*N)),use:edgeUse.map(n=>pct(n,N)),
    curve:buckets.map(n=>pct(n,N*6)),t:median(travel),outcomes:outcomes(travel)}
}
module.exports={simulate,median}
if(require.main===module){
const results={}
for(const d of Object.values(districts)){
  const g=R.map(d)
  results[d.key]={d,...audit(g),traffic:simulate(g)}
}
const data={seed,N,clocks,results,baseline,sizes,arc,density:require('./density.json'),profiles:require('./edges.cjs').profiles}
const report='// Offline design only. Generated by study.cjs.\nconst Survey = '+JSON.stringify(data)+'\nif(typeof module!=="undefined")module.exports=Survey\n'
const out=path.join(__dirname,'survey.js')
if(process.argv.includes('--write'))fs.writeFileSync(out,report)
else assert.ok(report===fs.readFileSync(out,'utf8'),'Run the generator with --write after a layout change')
}
