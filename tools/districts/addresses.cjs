// Resolve each street address against the actual kerb, driveways, landings,
// clearance hulls and cut ground. A failed reservation is a design error for
// a bus or car. Minor stock may instead move to a service bay on that block.
'use strict'
const {bounds,work}=require('./work.cjs')
const {C,convert}=require('./mesh.cjs')
const {transit}=require('./plan.cjs')
const PI=Math.PI
function offsets(n){
  const a=[0]
  for(let i=1;i<=n;i++)a.push(i,-i)
  return a
}
function pavements(ctx,g,w,d){
  const {surveyStrip,rows}=ctx
  const a=g.pt(-w/2+d/2,0,0),b=g.pt(w/2-d/2,0,0)
  const p={x:a[0],y:a[2]},q={x:b[0],y:b[2]}
  if(w<=d)return
  surveyStrip(p,q,d/2,1)
  rows.pathSegments.push([...convert(p.x,p.y),...convert(q.x,q.y),d*.5,1])
}
function schedule(ctx){
  const {mesh,fit,g,program,line}=ctx
  const addresses=ctx.groups=[],services=ctx.stops=[],missed=ctx.missed=[]
  const byEdge=g.edges.map((e,id)=>line.filter(l=>l.id===id))
  const target=(id,fraction)=>{
    const edge=g.edges[id]
    let m=edge.m*fraction
    for(const seg of byEdge[id]){
      if(m<=seg.length)return [seg.a.x+(seg.p.x-seg.a.x)*m/seg.length,seg.a.y+(seg.p.y-seg.a.y)*m/seg.length]
      m-=seg.length
    }
    return edge.path.at(-1)
  }
  function locate(anchor,edges,job,side,strict=false,radius=30){
    const [w,d]=bounds[job]
    // At a turn the pads are tangential to one straight section, never
    // straddling the apex. Keep a metre of verge before the first tyre.
    let best,cost=Infinity
    const stop=job==='stop'||job==='flag'
    for(const id of edges)for(const seg of byEdge[id]){
      const {a,length,theta}=seg
      if(length<w+.45)continue
      const base=mesh.frame(a.x,a.y,theta)
      const x=anchor[0]-a.x,y=anchor[1]-a.y
      const wanted=x*Math.cos(theta)+y*Math.sin(theta)
      const limit=length-w/2-.2
      const centre=Math.min(limit,Math.max(w/2+.2,wanted))
      if(Math.hypot(x-centre*Math.cos(theta),y-centre*Math.sin(theta))>radius+8)continue
      for(const sign of strict?[side]:[side,-side]){
        const extra=sign===side?0:4.5
        for(const gap of [1.25,1.91,2.57,3.55]){
          const dz=seg.w*.5+d*.5+gap
          for(const v of offsets(Math.ceil(Math.min(radius,19)*2))){
            const at=centre+v*.5
            if(at<w/2+.2||at>limit)continue
            const f=base.local(at,sign*dz,sign>0?PI:0)
            const [i,,j]=f.pt(0,0,0)
            const dist=Math.hypot(i-anchor[0],j-anchor[1]),score=dist+extra+gap*(stop?5:1)
            if(score>=cost||dist>radius||!fit(f,w,d))continue
            best={f,id,at,sign,seg,dist,gap,w,d,job}
            cost=score
            if(!v&&score<5)break
          }
        }
      }
    }
    return best
  }
  function place(row,name,index){
    const {f,id,at,sign,seg,gap,w,d,job}=row
    const [x,,z]=f.pt(0,0,0)
    const stop=job==='flag'||job==='stop'
    ctx.claim(f,w,d)
    mesh.begin(0,stop?'bus route':'working verges')
    addresses.push([job,x,z,w,d,f.theta,id,name])
    if(stop){
      const face=f.local(0,.5*gap)
      pavements(ctx,face,w+3.46,d+gap+.43)
      const blocks=Math.ceil(w/1.27)
      // Paving slabs include the drop to the running lane. The kerb
      // stops at the edge of each stand, leaving the crossings open.
      for(let j=0;j<blocks;j++){
        const u=((j+.5)/blocks-.5)*w
        face.box(u,-.06,0,w/blocks-.013,.109,d+gap-.047,C.smoke,11)
        face.box(u,.021,(d+gap)*.5,w/blocks-.034,.062,.247,j%4?C.chalk:C.gold)
      }
      for(let j=-2;j<=2;j++)face.box(j*1.19,.017,(d+gap)*.5+.614,.776,.011,.16,C.gold)
      for(let j=-1;j<=1;j++)face.box(j*.549,.017,(d+gap)*.5+1.1,.152,.011,.572,C.cream)
      services.push({...row,x,z,name,index})
    }else if(['road','service'].includes(seg.type)&&!['lamp','sign','pole'].includes(job)){
      pavements(ctx,f.local(0,.5*gap),Math.max(d+gap+2,w+3.32),d+gap+.68)
      if(job==='car')for(const u of [-1,1])f.box(u*(w*.5-.27),.015,.028,.09,.014,d,C.chalk)
    }
    work(ctx,stop?f.local(0,0,0,.049):f,job,index)
    return row
  }
  require('./forecourt.cjs').forecourt(ctx)
  const bus=transit[ctx.key]
  for(const [i,[name,id,t,side]] of bus.entries()){
    const main=ctx.b.fabric.routes.find(a=>a.sections.includes(id))
    if(!main||main.kind!=='road')throw Error('Off bus route '+id)
    const order=main.sections.filter(k=>Math.abs(k-id)<=1)
    const anchor=target(id,t)
    // Opposite stops are offset along the road to avoid a single shot
    // enfilading two queues and to preserve a safe pedestrian crossing.
    const a=locate(anchor,order,'stop',side,true)||locate(anchor,order,'stop',side)
    if(!a)throw Error('No dry stop '+name)
    place(a,name,i)
    const travel=a.at+a.sign*7.65
    const flag=mesh.frame(a.seg.a.x,a.seg.a.y,a.seg.theta).pt(travel,0,0)
    const b=locate([flag[0],flag[2]],order,'flag',-a.sign,true,26)
    if(!b)throw Error('No return stop '+name)
    place(b,name,i)
  }
  const calls=program.flatMap(p=>p.calls.map(([id,job],i)=>({p,id,job,i})))
  const priority=j=>j==='car'?0:['truck','van','tractor'].includes(j)?1:['sign','lamp'].includes(j)?2:3
  calls.sort((a,b)=>priority(a.job)-priority(b.job))
  for(const {p,id,job,i} of calls){
    const side=Math.sign((p.open[0]-g.edges[id].path[0][0])*(g.edges[id].path[0][1]-g.edges[id].path.at(-1)[1])+
      (p.open[1]-g.edges[id].path[0][1])*(g.edges[id].path.at(-1)[0]-g.edges[id].path[0][0]))||1
    const anchor=target(id,job==='sign'?.163:job==='lamp'?.82:.48)
    const candidate=locate(anchor,[id],job,side,false,19)||
      locate(anchor,p.edges,job,side,false,job==='car'?43:27)
    if(candidate)place(candidate,p.name,id+i)
    else missed.push([p.name,id,job])
  }
}
module.exports={schedule,pavements}
