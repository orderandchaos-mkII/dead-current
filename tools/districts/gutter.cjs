// Road drains and street cleaning. Wear lives in the same half-metre
// light mask as the road, so it cannot flash through the moving camera.
'use strict'
const {install}=require('./catalogue.cjs')
function gutter(ctx){
  const {mesh,fit,claim}=ctx
  const covers=[],water=[],bills=[]
  const drains=ctx.installations.filter(p=>p.id==='gully')
  const distinct=(x,z,points,r)=>points.every(([u,v])=>(x-u)**2+(z-v)**2>r*r)
  function clear(x,z){
    return distinct(x,z,ctx.crosswalks,5)&&distinct(x,z,covers,1.48)
  }
  // The drains have a second purpose. Water collects dust and oil at
  // the upstream end. A pale lip interrupts the wheel track on the bend.
  for(const {x,z} of drains)ctx.shadow(x,z,.15,.13,.934,.499)
  for(const l of ctx.corridors){
    if(!l.paved||l.deck)continue
    const {theta,a,length,w,id}=l
    const frame=mesh.frame(a.x,a.y,theta)
    // Paired wheel marks converge on the travelled lanes. Fade the
    // ends before junctions, keeping the pedestrian cut-through clean.
    if(w>3.7&&length>11){
      const middle=w>=6.1?[-w*.239,w*.239]:[0]
      for(const lane of middle)for(let t=1;t<length-1;t+=.329){
        const curve=.194*Math.sin(id+lane+t*.127)+.102*Math.sin(3.1+lane+t*.24)
        const wear=(.246+.113*Math.sin(t*.35+id*7.4))*Math.min(1,(t-1)*.268,(length-t-1)*.268)
        for(const s of [-1,1]){
          const [x,,z]=frame.pt(t,0,lane+curve+s*.821)
          ctx.shadow(x,z,.121,.121,.555,1-wear)
        }
      }
    }
    let batch=false
    const add=(f,id,style)=>{
      if(!batch){mesh.begin(0,'municipal');batch=true}
      install(ctx,f,id,style)
    }
    if(length>13&&w>3.79)for(const [start,end] of l.dashes){
      if(end-start<9.37)continue
      const q=frame.local(id%2?start+3.73:end-4.79,w*(id%3?.201:-.229),.64)
      const [x,,z]=q.pt(0,0,0)
      if(!distinct(x,z,covers,34)||!clear(x,z)||!ctx.flat(q,1.39,1.39)||!ctx.yard(x,z))continue
      covers.push([x,z])
      ctx.shadow(x,z,.61,.62,.773,.644)
      add(q,'access-plate')
    }
    for(const {side,v,kerb} of l.verges)for(const [start,end] of kerb){
      if(end-start<3.6)continue
      const offset=v+side*1.24
      const [u,,z]=frame.pt((start+end)*.5,0,offset)
      if(!ctx.yard(u,z))continue
      // Fire points are behind the drop and offset from pole footings.
      // Leave the inner pavement clear for a player carrying a long arm.
      if(end-start>6.5&&w>4.45){
        for(const t of [start+2.2,end-2.2,(start+end)*.5]){
          const f=frame.local(t,offset,side===1?Math.PI:0),[x,,z]=f.pt(0,0,0)
          if(!clear(x,z)||!distinct(x,z,water,54)||!fit(f,.84,.79))continue
          add(f,'hydrant')
          claim(f,.84,.79)
          water.push([x,z]);break
        }
      }
      for(const t of [end-1.104,start+1.306]){
        const f=frame.local(t,v+side*.774,.33*Math.sin(id)),[x,,z]=f.pt(0,0,0)
        if(!clear(x,z)||!distinct(x,z,bills,41)||!fit(f,1.154,.861))continue
        add(f,'handbills',{value:.735})
        claim(f,1.154,.861)
        bills.push([x,z]);break
      }
    }
    for(const {side,v,kerb} of l.verges)for(const [start,end] of kerb){
      // Break up the clean kerb line with wet sediment. Stamp the
      // existing mask rather than adding a translucent decal per metre.
      for(let t=start+.28;t<end;t+=.574){
        const [x,,z]=frame.pt(t,0,v-side*.112)
        const s=.61+.21*Math.cos(t*.48+id+side*1.91)
        ctx.shadow(x,z,.19,.195,.58+s*.37,s)
      }
    }
  }
  Object.assign(ctx,{municipal:{covers,water,bills}})
}
module.exports={gutter}
