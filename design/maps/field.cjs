// Rebuild the offline atlas from the same parcels, graph, height grid,
// installation transforms and player cameras as the standalone application.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {layout}=require('../../tools/districts/bake.cjs')
const {plan,transit}=require('../../tools/districts/plan.cjs')
const R=require('./routes.js'),{simulate,median}=require('./study.cjs')
const base=require('./survey.js')
const starts=['P0','P1','P2','P3','P4','P5']
function report(ctx){
  const {g,b,d}=ctx
  const dash=[]
  let nearest=Infinity,minWalk=Infinity,minStart=Infinity
  const quick=d.places.map(p=>{
    const chase=starts.map(a=>R.leg(g,a,p.id).dist/4.65).sort((a,b)=>a-b)
    const haul=starts.map(a=>R.leave(g,a,p.id,{aversion:3.6})[0].dist)
    for(const [x,y] of [p.caseAt,p.relicAt,p.benchAt]){
      const delta=Math.hypot(p.x-x,p.y-y)
      for(const [i,q] of d.exits.entries()){
        nearest=Math.min(nearest,Math.hypot(q.x-x,q.y-y))
        minWalk=Math.min(minWalk,R.leg(g,p.id,'X'+i).dist-delta)
      }
      minStart=Math.min(minStart,chase[0]*4.65-delta)
    }
    return {id:p.id,first:R.round(chase[0]),second:R.round(chase[1]),haul:median(haul)}
  })
  let diversions=0
  for(const p of starts){
    for(const x of R.exits(p)){
      dash.push(R.leg(g,p,x).dist)
      for(let via=0;via<6;via++){
        assert.equal(R.gate(g,R.leg(g,p,x,{via})).gate,via)
        assert.notEqual(R.gate(g,R.leg(g,p,x,{closed:via})).gate,via)
      }
    }
    for(const t of d.places){
      const a=R.leave(g,p,t.id,{aversion:3.6})[0],alt=R.divert(g,p,a)
      assert.notEqual(a.to,alt.to)
      assert.ok(alt.edges.every(e=>!a.edges.includes(e)))
      diversions++
    }
  }
  const sight=require('./eyes.cjs').audit(g,b.fabric,[])
  return {dash:median(dash),quick,nearest:R.round(nearest),minWalk:R.round(minWalk),minStart:R.round(minStart),diversions,sight}
}
function relief(ctx){
  const [x0,z0,x1,z1]=ctx.bounds
  // Store one height byte for each 2 m vertex in the compact study.
  // The game keeps its full 1/64 m precision.
  const samples=[]
  for(let z=z0-1;z<=z1+1;z+=2)for(let x=x0;x<=x1;x+=2)
    samples.push(Math.min(255,Math.max(0,Math.round(ctx.height(x,z)*16))))
  return Buffer.from(samples).toString('base64')
}
function book(key,simulateTraffic=true){
  const ctx=layout(key),{b,d,g,rows}=ctx
  b.plan.area=R.round(b.plan.houses.reduce((sum,h)=>sum+h.w*h.h,0))
  b.plan.bands=Array.from({length:10},(_,j)=>b.plan.houses.filter(h=>Math.floor((h.x-120)/76)===j).length)
  b.fabric.counts={}
  for(const section of [...d.exits,...b.fabric.parcels,...b.fabric.yards]){
    const item=b.fabric.counts[section.material]??={metres:0,bays:0}
    for(const [x,y,u,v] of section.walls){
      const len=Math.hypot(u-x,v-y)
      item.metres+=len
      item.bays+=Math.max(1,Math.round(len/3.6))
    }
  }
  for(const t of Object.values(b.fabric.counts))t.metres=R.round(t.metres)
  b.result=report(ctx)
  b.traffic=simulateTraffic?simulate(g):require('./field.js').results[key].traffic
  const at=([x,z,w,h,t])=>[500-z,275+x,h,w,t]
  // Keep a small symbol table derived from the finished meshes. Coordinates
  // refer to the artist's origin which can sit on a hinge, a pier or a nose.
  const shapes={}
  for(const {id,style} of ctx.installations){
    if(style.root||style.join||shapes[id])continue
    const {m,points}=require('../../tools/districts/catalogue.cjs').asset(id)
    const span=i=>{const a=points.map(p=>p[i]);return [Math.min(...a),Math.max(...a)]}
    const [x,u]=span(0),[z,v]=span(2)
    shapes[id]=[u-x,v-z,(x+u)*.5,(z+v)*.5,m.group,m.title]
  }
  // Keep the photographic reference separate from the pin. A raider
  // stands beside a boot or counter. The find is on the surface itself.
  const sites=rows.sites.map(([a,b,label,x,y,z,,type])=>[JSON.parse(label),type.slice(6),500-z,275+x,500-b,275+a])
  const controls=Object.fromEntries(['phones','breakers','lifts'].map(k=>
    [k,rows[k].map(([[u,v]])=>[500-v,275+u])]))
  b.field={sites,controls,shapes,bounds:ctx.bounds,relief:relief(ctx),ridges:ctx.ridges,program:plan(key),transit:transit[key],
    trunks:rows.trunks.map(at),bushes:rows.bushes.map(at),
    items:ctx.installations.filter(r=>!r.style.join&&!r.style.root).map(r=>[r.id,r.x,r.z,r.f.theta,r.style.width||1,r.style.depth||1]),
    crosswalks:ctx.crosswalks,power:ctx.power,spurs:ctx.spurs.map(a=>a.pts.map(p=>[p.x,p.y])),
    fences:ctx.joins.slice(1).flatMap(row=>row.bays.map(a=>[a.id,a.a.x,a.a.z,a.b.x,a.b.z])),
    edges:ctx.boundary||[],groups:ctx.groups,stock:ctx.stock,views:ctx.views,sight:ctx.sight}
  console.log(key,b.plan.area,b.result.dash,b.result.nearest,b.result.minWalk,b.result.minStart,b.result.sight.far,b.result.sight.overlaps.length)
  return b
}
if(require.main===module){
  const data={...base,results:{}}
  for(const k of ['K','S'])data.results[k]=book(k,!process.argv.includes('--art-only'))
  const pretty=(k,v)=>typeof v==='number'?Math.round(v*10000)/10000:v
  const out='// Generated offline by design/maps/field.cjs from the native district compiler.\nconst Survey = '+JSON.stringify(data,pretty)+'\nif(typeof module!=="undefined")module.exports=Survey\n'
  const name=path.join(__dirname,'field.js')
  if(process.argv.includes('--write'))fs.writeFileSync(name,out)
  else assert.ok(fs.readFileSync(name,'utf8')===out,'Refresh field.js after changing the playable districts')
}
module.exports={book}
