// Interior design checks only. The campaign and runtime navmesh never
// import this module. Test a clearance envelope including the pack.
'use strict'
const Walk=(()=>{
  const I=typeof module==='undefined'?Interiors:require('./interiors.js')
  const FittingsFor=typeof module==='undefined'?Fittings:require('./fittings.js')
  const step=.125, radius=.35
  function doorPoint(p,d,inset=0){
    const t=d.at
    return d.side==='N'?[t,inset]:d.side==='E'?[p.w-inset,t]:d.side==='S'?[t,p.h-inset]:[inset,t]
  }
  const entrance=plan=>doorPoint(plan,plan.doors[0],1)
  const center=o=>[o[1]+o[3]/2,o[2]+o[4]/2]
  function layer(p){
    const nx=Math.round(p.w/step),ny=Math.round(p.h/step),lo=Math.ceil(radius/step)
    const area=nx*ny,free=new Uint8Array(area)
    for(let y=lo;y<ny-lo;y++)free.fill(1,y*nx+lo,y*nx+nx-lo)
    // The bounding rectangle is a conservative fit for a round tank.
    for(const [kind,x,y,w,h] of p.objects){
      if(kind==='stair')continue
      const x0=Math.max(0,Math.floor((x-radius)/step)),x1=Math.min(nx,Math.ceil((x+w+radius)/step))
      const y0=Math.max(0,Math.floor((y-radius)/step)),y1=Math.min(ny,Math.ceil((y+h+radius)/step))
      for(let j=y0;j<y1;j++)free.fill(0,j*nx+x0,j*nx+x1)
    }
    const toId=([x,y])=>Math.floor(y/step)*nx+Math.floor(x/step)
    const fromId=i=>[(i%nx+.5)*step,(Math.floor(i/nx)+.5)*step]
    return {nx,ny,area,free,toId,fromId}
  }
  // Flood from the camera into paired stairs. Only cardinal movement
  // at the grid scale. String pull the results through open cells.
  function trace(pin){
    const plans=I.data[pin.id].map((_,i)=>I.plan(pin,i))
    const {nx,area,toId,fromId}=layer(plans[0])
    const total=plans.length*area
    const free=new Uint8Array(total),parent=new Int32Array(total).fill(-1),queue=new Int32Array(total)
    const stairs=new Map(),links=[],ways=[]
    const start=entrance(plans[0]),root=toId(start)
    let read=0,end=0,count=0
    const record=(a,b)=>{parent[b]=a;queue[end++]=b}
    const err=str=>{throw Error(pin.id+' '+str)}
    for(const [i,p] of plans.entries()){
      if(p.w*8!==nx||p.w*p.h*64!==area)err('mismatched floor dimensions')
      for(const [k,x,y,w,h] of p.objects)
        if(w<=0||h<=0||x<0||y<0||x+w>p.w||y+h>p.h)err('outside footprint '+k)
      free.set(layer(p).free,i*area)
      const ls=p.objects.filter(o=>o[0]==='stair')
      if(i===0){
        for(const [s,obj] of ls.entries()){
          const pt=center(obj),id=toId(pt)
          if(!plans[1]||!plans[1].objects.some(o=>o.join(',')===obj.join(',')))err('unpaired stair')
          stairs.set(id,id+area);stairs.set(id+area,id)
          links.push({s,pt,obj,id})
        }
      }else if(!ls.length||ls.length!==links.length)err('unpaired floor')
      for(const [j,d] of p.doors.entries()){
        if(d.width<2*radius||d.at-d.width/2<0||d.at+d.width/2>('NS'.includes(d.side)?p.w:p.h))err('bad door '+d.label)
        ways.push({floor:i,index:j,label:d.label,letter:String.fromCharCode(65+count++),pt:doorPoint(p,d),id:toId(doorPoint(p,d,.5))+i*area})
      }
    }
    if(!free[root])err('blocked camera')
    record(root,root)
    while(read<end){
      const src=queue[read++]
      const add=dst=>{if(free[dst]&&parent[dst]===-1)record(src,dst)}
      add(src+1);add(src-1);add(src+nx);add(src-nx)
      if(stairs.has(src))add(stairs.get(src))
    }
    function clear(a,b){
      const [x,y]=fromId(a%area),[u,v]=fromId(b%area)
      const n=Math.ceil(Math.max(Math.abs(x-u),Math.abs(y-v))*2/step)
      const offset=Math.floor(a/area)*area
      let last=a
      for(let i=1;i<=n;i++){
        const j=toId([x+(u-x)*i/n,y+(v-y)*i/n])+offset
        if(!free[j])return false
        if(Math.abs(j-last)>1&&Math.abs(j-last)!==nx){
          if(!free[last+(j%nx-last%nx)]||!free[j-(j%nx-last%nx)])return false
        }
        last=j
      }
      return true
    }
    function path(way){
      if(parent[way.id]===-1)err('blocked '+way.label)
      const raw=[way.id]
      while(raw.at(-1)!==root)raw.push(parent[raw.at(-1)])
      raw.reverse()
      const result=plans.map(()=>[])
      let at=0
      while(at<raw.length){
        const src=raw[at],level=Math.floor(src/area)
        result[level].push(src===root?start:fromId(src%area))
        if(at===raw.length-1)break
        let next=at+1
        if(Math.floor(raw[next]/area)===level){
          while(next+1<raw.length&&Math.floor(raw[next+1]/area)===level&&clear(src,raw[next+1]))next++
        }
        at=next
      }
      result[way.floor].push(way.pt)
      return result
    }
    for(const link of links){
      if(parent[link.id]===-1||parent[link.id+area]===-1)err('unreachable stair '+(link.s+1))
      link.path=path({floor:0,id:link.id,pt:link.pt})
    }
    for(const way of ways)way.path=path(way)
    const pickups=FittingsFor.list(pin)
    for(const spot of pickups){
      const [px,py,height]=spot.xyz
      const holder=plans[0].objects.find(([kind,x,y,w,h])=>
        (kind==='work'||kind==='rack')&&px>x&&px<x+w&&py>y&&py<y+h)
      if(!holder||height<=0||height>1.35)err('unsupported '+spot.label)
      // A surface must have a directly accessible edge. Require a free
      // standing position close to the corresponding face. Never count
      // a neighbour reachable only by leaning through a rack or wall.
      const [,x,y,w,h]=holder
      const candidates=[]
      for(const [dx,dy] of [[1,0],[-1,0],[0,1],[0,-1]]){
        for(let i=1;i<=10;i++){
          const a=px+dx*i*step,b=py+dy*i*step
          if(a<0||b<0||a>=plans[0].w||b>=plans[0].h)break
          if(a>=x&&a<=x+w&&b>=y&&b<=y+h)continue
          if(plans[0].objects.some(([k,u,v,l,m])=>k!=='stair'&&a>u&&a<u+l&&b>v&&b<v+m))break
          const id=toId([a,b])
          if(parent[id]!==-1&&free[id]){
            candidates.push({id,pt:fromId(id),floor:0,label:spot.label,distance:i})
            break
          }
        }
      }
      candidates.sort((a,b)=>a.distance-b.distance)
      if(!candidates.length)err('no search position at '+spot.label)
      spot.pt=candidates[0].pt
      spot.path=path(candidates[0])
    }
    return {plans,start,links,ways,pickups}
  }
  function visible(p){
    const [a,b]=entrance(p)
    const opaque=p.objects.filter(o=>['wall','rack','drum'].includes(o[0]))
    const points=[[a,b]]
    for(let n=-90;n<=90;n++){
      const angle=n*Math.PI/360,sin=Math.sin(angle),cos=Math.cos(angle)
      let x=a,y=b
      for(let t=0;t<Math.hypot(p.w,p.h);t+=.055){
        x=a+t*sin;y=b-t*cos
        if(x<=0||x>=p.w||y<=0||opaque.some(([,u,v,w,h])=>x>=u&&x<=u+w&&y>=v&&y<=v+h))break
      }
      points.push([+x.toFixed(2),+y.toFixed(2)])
    }
    return points
  }
  return {trace,visible,doorPoint,entrance,radius,step}
})()
if(typeof module!=='undefined')module.exports=Walk
