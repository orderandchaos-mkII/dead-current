// At neutral prices, compare an order with selling its ingredients and
// buying the equivalent goods. Costing a fraction of a cell spreads its
// expense over the next jobs. A cold start still needs whole cells.
'use strict'
const {P,C,items,add,sum}=require('./sources.cjs')
const stocked=new Set(Object.values(C.traders).flatMap(t=>t.stock.flat()))
const cash=(dict,rate=1)=>sum(Object.fromEntries(Object.entries(dict).map(([k,v])=>
  [k,v*rate*(k==='Tissue'?items.SumpMucus.value:items[k].value)])))
function expand(r){
  const raw={}
  let charge=0,minutes=0
  function order(recipe,n){
    charge+=recipe.charge*n
    minutes+=recipe.minutes*n
    for(const [k,count] of Object.entries(recipe.cost)){
      if(!P.parts[k])raw[k]=(raw[k]||0)+count*n
      else order(P.parts[k],count*n)
    }
  }
  order(r,1)
  // Deliberately price every ingredient at the upper bound on all
  // counters, using the least expensive valid organ. Actual quotes vary.
  const cost=.64*(cash(raw)+cash(P.parts.Marrow.cost)*charge/P.perCell)
  return {raw,charge,minutes,cost}
}
// Keep emergency and standard consumable prices. Reprice specialist offers
// only, leaving NPC buyback and the player market independent of this floor.
const standard=new Set(['Ration','Water','Bandage','Patch','Salts','Antiserum','Trauma','Stim','KiteSpark','LumenShard','VesperRibbon','Torch','Shell','Weave','Webbing','Courier','EchoLure','FogCapsule','TanglePad'])
const economy=P.recipes.map(r=>{
  const {raw,charge,minutes,cost}=expand(r)
  const value=items[r.out].value, unit=cost/r.qty, sold=stocked.has(r.out)
  const base=P.recipes.find(pr=>pr.out===r.out&&!pr.repair)
  const floor=sold&&!standard.has(r.out)?Math.ceil(expand(base).cost/base.qty*1.15/5)*5:0
  const ask=sold?Math.max(value,floor):null
  return {raw,charge,minutes,cost,unit,floor,ask}
})
module.exports={economy,cash,expand,stocked,standard}
