// The release roll is deliberately small. Each spawn has the actual
// initial POV. Each landmark gets the approach and one hand-picked
// street angle. Crossings and exits face down the route. Additional
// survey and object cameras stay on the local board. One additional
// shop pairs the view under the overhead wires with its showroom floor.
'use strict'
const assert=require('node:assert/strict')
const facades={
  K:'front skyline skyline skyline front front skyline skyline front front skyline front',
  S:'skyline front front front skyline skyline front skyline front front front skyline'
}
function photographs(key){
  assert.ok(Object.hasOwn(facades,key))
  const list=[]
  for(const [index,angle] of facades[key].split(' ').entries()){
    const mark=key+String(index+1).padStart(2,'0')
    list.push(mark+'-street',mark+'-'+angle)
  }
  for(const category of ['P','B','X']){
    for(let i=1;i<=(category==='X'?4:6);i++)list.push(key+category+'0'+i+'A')
  }
  if(key==='K')list.push('KF01A','K-031-front','K-031-inside')
  assert.equal(new Set(list).size,key==='K'?43:40)
  return list
}
function release(survey){
  const allowed=new Set(photographs(survey.key))
  for(const v of survey.views)if(v.kind==='camp'&&v.occupied)allowed.add(v.tag)
  assert.equal(allowed.size,survey.key==='K'?79:76)
  const views=survey.views.filter(v=>allowed.has(v.tag)).map(v=>{
    assert(['start','exit','span','site','front','skyline','petrol','camp'].includes(v.kind)||v.tag==='K-031-inside'&&v.kind==='hall')
    const item={...v}
    if(item.links){
      const kept=item.links.map(q=>allowed.has(q)?q:null)
      if(kept.some(Boolean))item.links=kept
      else delete item.links
    }
    return item
  })
  assert.equal(views.length,allowed.size)
  const markers=[]
  for(const p of survey.markers){
    if(['room','camera'].includes(p.layer)&&!allowed.has(p.shot))continue
    const pin={...p}
    if(pin.layer==='place')pin.shot=views.find(v=>v.group===pin.id&&v.kind!=='site').tag
    if(!allowed.has(pin.shot)||pin.layer==='dwell'){
      delete pin.shot
      delete pin.distance
    }
    assert.equal(!!pin.shot,['place','start','exit','camera','room','span','nest','haunt','patrol','rival'].includes(pin.layer))
    markers.push(pin)
  }
  const sites=survey.sites.map(({id,x,z,name,signal})=>({id,x,z,name,signal}))
  return {...survey,views,sites,markers,artwork:[]}
}
module.exports={photographs,release}
