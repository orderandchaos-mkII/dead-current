// One source for the atlas, print sheets and site checks.
'use strict'
const Frames=(()=>{
  const camera=typeof module==='undefined'?Cameras:require('./cameras.js')
  const rooms=typeof module==='undefined'?Rooms:require('./rooms.js')
  const plate=(p,inside)=>inside?p.interior:p.image
  const name=(p,inside)=>inside?p.room:p.name
  function artwork(p,inside,cl=''){
    return `<span class="artframe ${cl}"><img src="${plate(p,inside)}" alt="${name(p,inside)} · ${inside?'Interior':'Street'}" draggable="false"></span>`
  }
  function nodes(g,book){
    return camera.list(g).map((p,i)=>{
      const [room,entry,side,insideSignal,insideDecision]=rooms[g.d.key][i]
      const building=book.plan.houses.find(b=>b.camera===p.id)
      const old=g.d.places.find(a=>a.id===building.id)
      const interior=p.image.replace('.png','-in.png')
      return {...p,i,building,room,entry,side,insideSignal,insideDecision,interior,site:old?.id,location:old}
    })
  }
  function point(p){
    const a=p.side==='E'?1:p.side==='W'?-1:0,b=p.side==='S'?1:p.side==='N'?-1:0
    const z=p.building,rad=z.angle*Math.PI/180
    const u=a*(z.w/2-1),v=b*(z.h/2-1)
    const position={x:z.x+u*Math.cos(rad)-v*Math.sin(rad),y:z.y+u*Math.sin(rad)+v*Math.cos(rad)}
    return {...position,direction:camera.angle(position,z)}
  }
  return {nodes,point,artwork,name,plate}
})()
if(typeof module!=='undefined')module.exports=Frames
