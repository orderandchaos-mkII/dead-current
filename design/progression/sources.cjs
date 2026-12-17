// Analysis only. Rebuild from the same item, site and surface sources used by the game.
'use strict'
const assert = require('node:assert/strict')
const fs = require('node:fs')
const path = require('node:path')
const P = require('./balance.js'), C = require('./campaign.js')
const world = require('../../tools/world.cjs')
const loot = require('../../tools/loot-sites.cjs')
const atlas = require('../../art/icons/catalogue.json')
const read = file=>fs.readFileSync(path.resolve(__dirname,'../../src',file),'utf8')
const gear = read('gear.hpp'), finds = read('finds.cpp')
const defs = [...gear.split('Definition items[] = {')[1].split('};')[0]
  .matchAll(/\{"([^"]+)",\s*([\d.]+)f?,\s*(\d+),/g)]
const cap = Object.fromEntries([...gear.split('constexpr int maxStack(')[1].split('default:')[0]
  .matchAll(/((?:case \w+:\s*)+)return (\d+);/g)].flatMap(m=>
    [...m[1].matchAll(/case (\w+):/g)].map(pair=>[pair[1],+m[2]])))
assert.equal(defs.length,atlas.length,'One gear definition per icon required')
const items = {}
for(const {key,id,name,width,height,group} of atlas){
  const [,label,kg,price]=defs[id]
  assert.equal(label,name)
  items[key]={name,group,size:width+'×'+height,kg:+kg,value:+price,stack:cap[key]||1}
}
Object.assign(items,P.items)
items.Tissue={name:'Common Hollow organ',group:'One of four',use:P.tissue.map(k=>items[k].name).join(', ')}
for(const [key,item] of Object.entries(items)) {
  if(!item.size) continue
  const [w,h]=item.size.split('×').map(Number)
  // Do not modify the shared proposal when calculating bag geometry.
  items[key]={...item,w,h}
}
function add(dest,dict,n=1){
  for(const [k,v] of Object.entries(dict)) dest[k]=(dest[k]||0)+v*n
  return dest
}
const sum=obj=>Object.values(obj).reduce((a,b)=>a+b,0)
const grants=C.jobs.reduce((out,j)=>add(out,j.grant),{})
function bill(steps){
  const raw={},parts={}
  let charge=0,minutes=0,fitMinutes=0
  function debit(order,qty=1){
    charge+=order.charge*qty
    minutes+=order.minutes*qty
    for (const [k,n] of Object.entries(order.cost)) {
      const build=P.parts[k]
      if(build){
        assert.equal(build.qty,1,'Mandatory subassemblies have a single output')
        parts[k]=(parts[k]||0)+n*qty
        debit(build,n*qty)
      } else raw[k]=(raw[k]||0)+n*qty
    }
  }
  for (const s of steps){debit(s);fitMinutes+=s.minutes}
  const cells=Math.ceil(charge/P.perCell)
  parts.Marrow=cells
  debit(P.parts.Marrow,cells)
  return {raw,parts,charge,minutes,fitMinutes,cells,units:sum(raw),remaining:cells*P.perCell-charge}
}
const full=bill(P.steps)
const rawKeys=Object.keys(full.raw)
const rareKeys=Object.values(P.rare)
// Marginal salvage rolls already present in stockContainer. The items we do
// not count (e.g. medical supplies, guns) take up the remainder of each roll.
const general={Cable:1/6,Motor:1/6,Tape:1/6,Circuit:1/6,Coil:1/6}
const freight=[general,{Bandage:1/7}]
const relevant=[...rawKeys,'Bandage']
const existing={
  Freight:freight, Vault:freight, Medic:[{Bandage:1/3},{Bandage:1/5}], Duffel:[{Bandage:1/4}],
  Service:[general,{Tape:.2,Cable:.2,Motor:.2,Circuit:.2},{Bandage:.48/7}],
  Produce:[{Tape:.47/3,Bandage:.47/3}], Suitcase:[{Tape:.67/4,Bandage:.67/4}],
  Drum:[{Cable:1/3},{Motor:.71/4,Tape:.71/4,Coil:.71/4}]
}
const lists={}
for (const [,key,n,entries] of finds.matchAll(/\{Pool::(\w+),(\d+),\{(.+?)\}\}/g)){
  assert.equal(+n,P.occupancy[key],key+' occupancy changed')
  const table={}
  for(const [,what,f] of (entries+'}').matchAll(/\{(\w+),(\d+)\}/g))
    if(relevant.includes(what)) table[what]=+f/100
  lists[key]=table
}
// One exclusive category per draw. Only the selected room's two sockets
// count. Relics move to a third dedicated fixture, outside the bench draw.
function roomTable(a,box,site,risk){
  assert.ok(existing[box.pool] && lists[site.pool],a.name)
  const rolls=existing[box.pool].map(probs=>({probs,live:true}))
  const passes=Object.keys(P.passes).filter(k=>P.passes[k].rooms.includes(a.id))
  if(passes.length)rolls.push({probs:Object.fromEntries(passes.map(k=>[k,P.passes[k].pct/100]))})
  const tools=Object.keys(P.tools).filter(k=>P.tools[k].family===a.family)
  rolls.push({probs:Object.fromEntries(tools.map(k=>[k,P.toolOdds/100]))})
  if(risk)rolls.push({probs:{Circuit:.42/7},live:true})
  const family={...P.pools[a.family]}
  if(risk) family[P.rare[a.family]]+=P.premium[risk]
  const frac=(data,mult=1)=>Object.fromEntries(Object.entries(data).map(([k,v])=>[k,v*mult]))
  const specialist=frac(family,.01)
  rolls.push({probs:specialist},{probs:frac(P.commons,.01)})
  const occ=(P.occupancy[site.pool]+[0,8,15][risk])/100
  // Combine the mutually exclusive native and new shelf outcomes, retaining
  // stack sizes for the native 22% second unit and the proposed bundles.
  const shelf=frac(lists[site.pool],occ)
  rolls.push({probs:{...shelf,...Object.fromEntries(Object.entries(specialist).map(([k,p])=>['+'+k,(1-occ)*p]))},surface:true})
  const odds={},expected={}
  for (const k of [...relevant,'Kelp',...tools,...passes]) {
    let miss=1,units=0
    for(const {probs,live,surface} of rolls){
      assert.ok(sum(probs)<=1.000001)
      const base=probs[k]||0,added=probs['+'+k]||0
      miss*=1-base-added
      units+=base*(live?1:surface?(items[k].stack>1?1.22:1):P.bundle[k]||1)+added*(P.bundle[k]||1)
    }
    if(miss<1) {odds[k]=1-miss;expected[k]=units}
  }
  return {risk,occ,rolls,odds,expected}
}
const R=require('../maps/routes.js'),districts=require('../maps/districts.cjs')
const rooms={}
for(const [i,d] of [world,world.createSilt()].entries()){
  const g=R.map(districts[i?'S':'K'])
  const sites=loot.plan(d,!!i)
  for(const [j,r] of d.rooms.entries()){
    const id=(i?'S':'K')+j,a=P.locations[id]
    assert.equal(a.name,r.name)
    const box=sites[a.container],site=sites[a.surface]
    const fits=(x,z)=>Math.abs(x-r.x)<=r.w*.5+3&&Math.abs(z-r.z)<=r.d*.5+3
    assert.ok(fits(box.x,box.z)&&fits(site.sx,site.sz)&&site.fixture,id+' needs supported local sockets')
    const links=a.adjacent.map(dest=>{
      const m=R.leg(g,id,dest).dist
      assert.ok(dest[0]===id[0]&&m<=410&&m>0,id+' adjacent check')
      return Math.round(m)
    })
    const modes=(a.guarded?[1,2]:[0]).map(risk=>roomTable(a,box,site,risk))
    const mean=attr=>modes.reduce((t,w)=>add(t,w[attr],1/modes.length),{})
    rooms[id]={...a,box:box.kind,bench:site.kind,links,odds:mean('odds'),expected:mean('expected'),modes}
  }
}
module.exports={P,C,items,rooms,full,bill,rawKeys,rareKeys,grants,add,sum}
