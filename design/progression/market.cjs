// Internal balance inputs only. Never imported by the game or the public site.
// The first 71 prices and all live buyback rules come straight from C++.
'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs')
const {P,items}=require('./sources.cjs')
const src=fs.readFileSync(__dirname+'/../../src/gear.hpp','utf8')
const offers={},shelves={}
const list=src.split('constexpr int stockist(int k) {')[1].split('default:')[0]
for(const [,names,v] of list.matchAll(/((?:case \w+:\s*)+)return (\d+);/g)){
  for(const [,k] of names.matchAll(/case (\w+):/g))shelves[k]='MVI'[v]
}
const pct=src.split('constexpr PurchaseRates purchaseRates(int k) {')[1].split('default:')[0]
for(const [,set,m,v,i] of pct.matchAll(/((?:case \w+:\s*)+)return \{(\d+),(\d+),(\d+)\};/g)){
  for(const [,k] of set.matchAll(/case (\w+):/g))offers[k]=[+m,+v,+i]
}
// Proposed new materials. High demand does not imply generous treatment.
// Nobody buys a spent ticket or a specimen jar of live workshop current.
Object.assign(offers,{
  Plate:[13,43,29], Cloth:[32,54,9], Filter:[47,15,22], Brine:[37,34,8],
  Vice:[9,60,19], Tile:[12,57,24], Blank:[18,27,54], Shuttle:[29,56,8],
  Rotor:[8,61,32], Die:[8,52,15], Quartz:[14,21,58], Lamp:[53,9,37],
  Braid:[34,60,11], Slide:[11,49,25], Flask:[51,8,32],
  Loom:[17,44,58], Seal:[29,46,15], Sterile:[58,16,23], Bush:[14,52,28],
  Driver:[11,24,61], Panel:[17,59,22], Kelp:[50,27,8],
  Snips:[12,44,51], Meter:[9,29,57], Forceps:[62,24,8], Scale:[59,14,21],
  Gauge:[12,54,31], Shears:[26,49,11], Awl:[22,56,12], OpticKey:[19,27,58],
  Spigot:[9,64,21], Rivet:[11,57,36],
  LastFare:[16,24,11], StampKey:[9,33,28]
})
const bands={S:400,A:165,B:100,C:70,D:45,E:24,F:0}
const index={}
for(const [key,v] of Object.entries(items)){
  if(!v.value){assert(!offers[key],key);continue}
  assert.equal(new Set(offers[key]).size,3,'Missing or duplicate rate for '+key)
  assert(offers[key].every(n=>Number.isInteger(n)&&n>0&&n<=64))
  const unit=v.value/(v.w*v.h), loaded=unit*v.stack
  index[key]={unit,loaded,band:Object.keys(bands).find(k=>unit>=bands[k]),
    rates:offers[key],planned:!!P.items[key]}
}
// Same integer rounding and wear order as Game::traderOffer. Stack prices
// round once per physical lot. Single loose rounds can receive no bid.
function offer(key,buyer,n=1,price=1,loss=0){
  const rates=offers[key]
  if(!rates||!rates[buyer]||n<=0||n>255||loss<0||loss>100)return 0
  return Math.floor(Math.round(items[key].value*price)*rates[buyer]*(1000-9*loss)*n/100000)
}
// Alternative selling habits share the exact same surplus lots. No sales
// fund installations. Surplus income can replace bags. Compare the cost of
// accepting an offer without checking another counter. No NPC restocking
// or player demand assumed. Each sale reduces demand toward the game floor.
const habits=['low','first','compare']
function ledger(rand){
  const prices={low:{},first:{},compare:{}}, credit={low:0,first:0,compare:0}
  let lots=0
  function sell(key,qty){
    while(qty>0){
      const lot=Math.min(qty,items[key].stack)
      qty-=lot
      lots++
      const first=Math.floor(3*rand())
      for(const habit of habits){
        const book=prices[habit], market=book[key]||1
        const a=offer(key,0,lot,market), b=offer(key,1,lot,market), c=offer(key,2,lot,market)
        const accepted=habit==='low'?Math.min(a,b,c):habit==='compare'?Math.max(a,b,c):[a,b,c][first]
        if(accepted){
          credit[habit]+=accepted
          book[key]=Math.max(.55,market*.95)
        }
      }
    }
  }
  return {sell,total:()=>({...credit,lots})}
}
module.exports={offer,ledger,offers,index,bands,habits,shelves}
