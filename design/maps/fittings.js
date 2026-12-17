// World sockets are derived from room placements. Each row is [x, y,
// height] in metres in the same doorway-facing frame as interiors.js.
// The case, the loose workshop pick and the separate relic are different
// searches. Side rooms offer mundane alternatives to the contested rooms.
'use strict'
const Fittings=(()=>{
  const anchors={
    K02:[[3.4,17.4,.84],[3.75,5.3,1.08],[10.6,17.7,.68]],
    K04:[[1.6,2.7,.75],[12.35,9.2,.89],[15.22,4.75,1.16]],
    K05:[[8.7,7.5,.54],[12.8,14.3,.9],[2.7,3.5,1.01]],
    K06:[[17.3,14.9,.69],[19.5,21.35,.93],[7.7,8.6,1.06]],
    K08:[[10.8,8.63,.85],[2.35,9.36,.94],[8.32,2.8,.98]],
    K10:[[7.5,1.8,.7],[11.3,11.6,1.14],[8.8,15.1,.91]],
    K11:[[18.1,12.1,.88],[14.7,3.1,.86],[18.6,3.1,.86]],
    S02:[[3.65,8.7,.47],[6.4,11,.9],[7.3,5.7,1.13]],
    S04:[[13.3,10.3,.52],[10.6,2.3,.79],[5.4,2,1.1]],
    S05:[[6.6,13,.64],[15.8,10.9,1.06],[20.4,10.9,1.06]],
    S07:[[9.9,13.4,.47],[5.95,13.4,.47],[6.3,2.07,1.09]],
    S08:[[2.18,14,.62],[7.7,2.1,.89],[12.3,12.4,1.16]],
    S09:[[12.45,7.65,.78],[12.85,12.35,.88],[15.45,12.35,.88]],
    S11:[[5.65,2.4,.59],[10.32,10.65,.92],[11.1,2.7,1.01]]
  }
  // Each unguarded frontage has two ordinary prop candidates. High-end
  // parts, body parts, special ammunition and relics cannot roll here.
  const streets={
    K01:[['Insulated lunch bag','Ration',10.35,18.35,.87],['Compressor bench','Tape',28.9,6.68,.94]],
    K03:[['Laundry basket','Bandage',7.4,12.1,.52],['Boiler shelf','Water',9.72,5.5,.97]],
    K07:[['Till drawer','Tape',3.18,2.1,.73],['Fuse cabinet','Cell',1.08,1.5,1.18]],
    K09:[['Holdall','Patch',21.6,16.9,.53],['Ticket counter','Water',40.6,12.1,.95]],
    K12:[['Tool tin','Tape',19.7,7.5,.81],['Control desk','Cable',13.7,3.28,.94]],
    S01:[['Weigh box','Ration',4.5,16.6,.83],['Wood store','Flare',11.4,6.7,1.1]],
    S03:[['Choir satchel','Bandage',22.5,13.38,.46],['Vestry table','Water',10.3,2.05,.86]],
    S06:[['Maintenance bag','Ration',7.32,7.83,.65],['Gauge case','Cable',7.3,2.15,1.11]],
    S10:[['Cooper’s pouch','Patch',3.76,5.1,.82],['Drawing bench','Tape',2.76,3.5,.94]],
    S12:[['Cold box','Water',11.5,14.6,.84],['Packing table','Ration',15.4,8.42,.84]]
  }
  function list(pin){
    const site=pin.location
    const ids=['Case','Surface','Relic']
    if(site)return anchors[pin.id].map((xyz,i)=>({
      mark:'CFR'[i],kind:ids[i],label:[site.box,site.surface,site.holder][i],xyz
    }))
    return streets[pin.id].map(([label,item,...xyz],i)=>({mark:'CF'[i],kind:ids[i],label,item,xyz}))
  }
  function attach(g){
    const Cameras=require('./cameras.js'),Interiors=require('./interiors.js'),O=require('./structures.cjs')
    for(const pin of Cameras.list(g)){
      const site=g.d.places.find(a=>a.id===pin.aim)
      if(!site)continue
      pin.location=site
      const [w,h]=site.size
      const parcel=pin.building={x:site.x,y:site.y,w,h,angle:0}
      const p=Interiors.plan(pin)
      for(const [i,spot] of list(pin).entries()){
        const [x,y]=spot.xyz,axis={...parcel,angle:parcel.angle+90*p.turn}
        const pt=O.world(axis,x-p.w/2,y-p.h/2)
        pin.location[['caseAt','benchAt','relicAt'][i]]=[pt.x,pt.y].map(v=>+v.toFixed(2))
      }
    }
  }
  return {list,attach}
})()
if(typeof module!=='undefined')module.exports=Fittings
