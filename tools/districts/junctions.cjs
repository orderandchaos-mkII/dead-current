// All distances in metres. Clipping happens once at bake time. A road
// reserves the full paved width at an oblique junction, including its
// rounded end. A steep merge can need a much longer cut on one kerb.
'use strict'
function segment(a,b,type,w,id,deck=false){
  const dx=b.x-a.x,dz=b.y-a.y,length=Math.hypot(dx,dz)
  if(length<.01)return
  const x=dx/length,z=dz/length
  const at=(u,v=0)=>({x:a.x+u*x-v*z,y:a.y+u*z+v*x})
  const toLocal=p=>[(p.x-a.x)*x+(p.y-a.y)*z,(p.y-a.y)*x-(p.x-a.x)*z]
  const paved=type==='road'||type==='service'
  return {a,b,x,z,length,w,id,type,deck,paved,at,toLocal,theta:Math.atan2(z,x)}
}
// Intersect a line at lateral offset v with a capsule, in road-local
// space. Include both round caps and the two offset straight edges.
function cut([x,z,u,y],v,r){
  if(Math.max(z,y)+r<v||Math.min(z,y)-r>v)return
  let lo=Infinity,hi=-Infinity
  const cap=(a,b)=>{
    const d=r*r-(b-v)*(b-v)
    if(d>=0){
      const e=Math.sqrt(d)
      lo=Math.min(lo,a-e);hi=Math.max(hi,a+e)
    }
  }
  cap(x,z);cap(u,y)
  const dx=u-x,dy=y-z
  if(Math.abs(dy)>1e-8){
    const h=r/Math.hypot(dx,dy)
    for(const side of [-h,h]){
      const t=(v-z-dx*side)/dy
      if(t>=0&&t<=1){
        const b=x-dy*side+dx*t
        lo=Math.min(lo,b);hi=Math.max(hi,b)
      }
    }
  }
  if(hi>lo)return [lo,hi]
}
function runs(lane,offset,padding,accept,margin=0,min=.46){
  const holes=[]
  for(const other of lane.near){
    if(!accept(other.line))continue
    const h=cut(other.coords,offset,other.line.w*.5+padding)
    if(h&&h[0]<lane.length&&h[1]>0)holes.push(h)
  }
  const out=[]
  const end=lane.length-margin
  let pos=margin
  for(const [a,b] of holes.sort((a,b)=>a[0]-b[0])){
    if(a-pos>=min&&end-pos>=min)out.push([pos,Math.min(a,end)])
    pos=Math.max(pos,b)
    if(pos>=end)return out
  }
  if(end-pos>=min)out.push([pos,end])
  return out
}
function junctions(g,b,links){
  const lanes=links.map(({a,b:p,id})=>{
    const type=b.fabric.kind[id]
    return segment(a,p,type,b.fabric.widths[type],id,!!g.edges[id].deck)
  }).filter(Boolean)
  const feeders=[]
  for(const path of [...b.access.fronts,...Object.values(b.access.arrivals).flatMap(row=>[row.path,...row.links])]){
    for(let j=1;j<path.length;j++){
      const [x,y]=path[j-1],[a,c]=path[j]
      const s=segment({x,y},{x:a,y:c},'walk',1.04,-1)
      if(s)feeders.push(s)
    }
  }
  for(const l of lanes){
    if(!l.paved&&l.type!=='board'&&l.type!=='rail'&&!l.deck)continue
    l.near=[]
    for(const t of [...lanes,...feeders]){
      if(t===l)continue
      const [x,y]=l.toLocal(t.a),[u,z]=l.toLocal(t.b)
      const gap=l.w/2+t.w/2+3
      if(Math.min(x,u)>l.length+gap||Math.max(x,u)<-gap||Math.min(y,z)>gap||Math.max(y,z)<-gap)continue
      l.near.push({line:t,coords:[x,y,u,z]})
    }
    if(l.paved){
      const hard=t=>t.paved||t.type==='rail'||t.type==='track'
      l.dashes=runs(l,0,.64,hard,.75,1.72)
      l.verges=[-1,1].map(side=>{
        const v=side*l.w*.5
        // Footpath cuts drop the kerb. They do not interrupt the white
        // line unless the next surface carries vehicles as well.
        return {side,v,kerb:runs(l,v,.38,()=>true,.28,1.19),
          edge:runs(l,v-side*.49,.39,hard,.51,1.17)}
      })
    }
    if(l.type==='rail')l.sleepers=runs(l,0,1.23,t=>t.paved,.23,.5)
    if(l.type==='board'){
      l.planks=runs(l,0,l.w/2+.08,t=>t.paved||t.type==='rail',0,1.23)
    }
    // One mitre plane at each shared polyline point. Interpolate the
    // skew over the run to keep the end planks a consistent thickness.
    const prev=l.near.find(t=>t.line.id===l.id&&Math.hypot(t.coords[2],t.coords[3])<.001)
    const next=l.near.find(t=>t.line.id===l.id&&Math.hypot(t.coords[0]-l.length,t.coords[1])<.001)
    const slope=da=>Math.max(-.85,Math.min(.85,Math.tan(da/2)))
    l.head=prev?slope(l.theta-prev.line.theta):0
    l.tail=next?slope(next.line.theta-l.theta):0
    l.first=!prev;l.last=!next
  }
  const landings=new Map()
  for(const l of lanes)if(l.type==='board')for(const end of ['a','b']){
    if(end==='a'?!l.first:!l.last)continue
    if(!l.planks.some(([a,b])=>end==='a'?a===0:b===l.length))continue
    const node=l[end],id=node.x+'/'+node.y
    if(!landings.has(id))landings.set(id,[])
    landings.get(id).push({l,end,yaw:l.theta+(end==='a'?0:Math.PI)})
  }
  for(const arms of landings.values()){
    if(arms.length<2)continue
    const [a,b]=arms
    const d=Math.tan((b.yaw-a.yaw-Math.PI)*.5)
    if(arms.length===2&&Math.abs(d)<1.35){
      // Describe both pieces from their shared node and reverse the
      // cut for a piece which ends there.
      a.l[a.end==='a'?'head':'tail']=-d*(a.end==='a'?1:-1)
      b.l[b.end==='a'?'head':'tail']=d*(b.end==='a'?1:-1)
    }else{
      for(const {l,end} of arms)l[end==='a'?'startPad':'endPad']=true
      a.l.hub=a.end
    }
  }
  return lanes
}
module.exports={junctions,cut,segment,runs}
