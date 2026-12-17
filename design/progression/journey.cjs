/* Link the parts forecast to the district blockout. Cache the six possible
   starting routes per ordered itinerary before running any profiles. */
'use strict'
const R=require('../maps/routes.js')
const F=require('../maps/flows.js')
const districts=require('../maps/districts.cjs')
const P=require('./balance.js')
const table={},firsts=Object.keys(P.locations)
for(const d of Object.values(districts)){
  const g=R.map(d)
  for(const {id:room} of d.places){
    const r=table[room]={}
    for (const second of ['',...P.locations[room].adjacent]) {
      r[second]=Array.from({length:6},(_,i)=>{
        const t=F.route(g,{mode:'stock',room,spawn:'P'+i,found:!second,second})
        return t.time/60
      })
    }
  }
}
// The single timing variate selects a spawn corridor, then a pace within
// that corridor. The clock keeps running during a stop. Overtime is a loss.
function tripTime(style,first,second,job,roll){
  const pos=6*roll,col=Math.floor(pos),u=pos-col
  if(style.compact)return style.range[0]+roll*(style.range[1]-style.range[0])
  const dwell=job?(F.work.mission-F.work.stock)/60:0
  return (table[first][second||''][col]+dwell)*style.pace*(.82+.36*u)+(style.linger||0)
}
// A separate stream extends the skill forecasts until mastery. It has no
// target preference, using a uniform first room and a 46% job focus.
function practiceTrip(style,random){
  const first=firsts[Math.floor(firsts.length*random())]
  const next=random()<style.pair?P.locations[first].adjacent[+(random()<.5)]:''
  return tripTime(style,first,next,random()<.46,random())
}
module.exports={table,tripTime,practiceTrip}
