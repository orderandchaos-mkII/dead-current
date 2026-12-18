// All positions and collision dimensions are in world metres. Each post
// belongs to a vertex of the fence graph, never to either of its panels.
'use strict'
const assert=require('node:assert/strict')
const {asset,install}=require('./catalogue.cjs')
const {q}=require('./mesh.cjs')
const rightAngle=Math.PI/2
const depth=new Map()
function reach(id){
  if(!depth.has(id))depth.set(id,Math.max(...asset(id).points.map(p=>Math.abs(p[2]))))
  return depth.get(id)
}
function joinery(ctx){
  const nodes=new Map(),bays=[],runs=[]
  const node=(x,z)=>{
    const key=q(x)+'/'+q(z)
    if(!nodes.has(key))nodes.set(key,{x,z,attached:[]})
    return nodes.get(key)
  }
  function run([x,z,u,v],choose,bay=3.6){
    const n=Math.max(1,Math.round(Math.hypot(u-x,v-z)/bay))
    let last=node(x,z)
    for(let i=0;i<n;i++){
      const next=node(x+(u-x)*(i+1)/n,z+(v-z)*(i+1)/n)
      const {id,style={},post=asset(id).m.post}=choose(i,n)
      const theta=Math.atan2(next.z-last.z,next.x-last.x)
      const row={id,style,post,a:last,b:next,theta}
      next.attached.push(row)
      last.attached.push(row)
      bays.push(row)
      last=next
    }
    runs.push([x,z,u,v])
  }
  function end(post,theta){
    const a=theta-post.angle
    const delta=a-rightAngle*Math.round(a/rightAngle)
    const c=Math.cos(delta),s=Math.sin(delta)
    return {trim:post.r/c,shear:s/c,c,s}
  }
  function commit(){
    const {mesh}=ctx
    let batch=''
    const open=(x,z)=>{
      const key=Math.floor(x/32)+'.'+Math.floor(z/32)
      if(batch!==key){mesh.begin(0,'fence runs');batch=key}
    }
    for(const p of nodes.values()){
      // Average modulo a quarter turn. A slightly oblique return meets
      // the real pier face at its angle, never a bounding rectangle.
      let c=0,s=0
      for(const {theta} of p.attached){c+=Math.cos(4*theta);s+=Math.sin(4*theta)}
      const ref=p.attached[0].theta
      const mean=Math.atan2(s,c)*.25
      p.angle=mean+Math.round((ref-mean)/rightAngle)*rightAngle
      p.post=p.attached.map(a=>a.post).sort((a,b)=>asset(b).m.column-asset(a).m.column)[0]
      const m=asset(p.post).m
      p.r=m.column*.5
      for(const {theta,id} of p.attached){
        const {s,c}=end(p,theta)
        assert.ok(c>Math.abs(s)+.25,'Return angle too acute')
        p.r=Math.max(p.r,(reach(id)+.005)/(c-Math.abs(s)))
      }
      p.r=Math.ceil(p.r*128)/128
      p.height=Math.max(...p.attached.map(t=>t.style.postHeight||t.style.height||1))
    }
    const tiles=new Map()
    const add=(p,fn)=>{
      const k=Math.floor(p.x/32)+'.'+Math.floor(p.z/32)
      if(!tiles.has(k))tiles.set(k,[])
      tiles.get(k).push(fn)
    }
    for(const p of nodes.values())add(p,()=>{
      open(p.x,p.z)
      const m=asset(p.post).m,w=p.r*2/m.column
      // Bolts and paint only show on faces free of approaching panels.
      const blocked=new Set()
      for(const bay of p.attached){
        const direction=bay.theta+(bay.a===p?0:Math.PI)
        const side=(Math.round((direction-p.angle)/rightAngle)+4)%4
        blocked.add(side)
      }
      const reject=(a,b,c)=>[1,3].some(side=>blocked.has(side)
        &&[a,b,c].every(pt=>pt[2]*(side===1?1:-1)>m.column/2+.001))
      install(ctx,mesh.frame(p.x,p.z,p.angle),p.post,{width:w,depth:w,height:p.height,join:true,reject})
    })
    for(const b of bays)add(b.a,()=>{
      const {theta,a,id,style}=b
      open(a.x,a.z)
      const A=end(a,theta),B=end(b.b,theta)
      const L=Math.hypot(b.b.x-a.x,b.b.z-a.z)
      const space=L-A.trim-B.trim
      const {span}=asset(id).m
      assert.ok(space>.6&&space/span<1.8,'Impractical bay '+id+' '+space)
      const f=mesh.frame(a.x,a.z,theta).local(A.trim+space*.5,0)
      const fitEnd=(x,z)=>z*(A.shear+(.5+x/span)*(B.shear-A.shear))
      const reject=(p,r,s)=>Math.abs(p[0])===span*.5&&r[0]===p[0]&&s[0]===p[0]
      install(ctx,f,id,{...style,width:space/span,fitEnd,join:true,reject})
      Object.assign(b,{space,A,B,L})
    })
    for(const commands of tiles.values())for(const fn of commands)fn()
    ;(ctx.joins??=[]).push({nodes,bays,runs})
  }
  return {run,commit}
}
// Align drain and barrier sockets explicitly. Only omit a closing face
// on an actual join. End faces on free-standing pieces remain visible.
function chain(ctx,start,ids,side='out',opposite='in',style={}){
  let prev
  for(const [n,id] of ids.entries()){
    const m=asset(id).m
    const socket=which=>m.ports.find(p=>p.name===which).position
    const [x,y,z]=socket(opposite),[u,h,v]=socket(side)
    const f=start.local(-x,-z,0,-y)
    const axis=side.startsWith('right')?0:2
    const reject=(a,b,c)=>a[axis]===b[axis]&&a[axis]===c[axis]&&
      ((n>0&&a[axis]===socket(opposite)[axis])||(n+1<ids.length&&a[axis]===socket(side)[axis]))
    if(prev)assert.deepEqual(f.pt(x,y,z).map(q),prev.map(q))
    install(ctx,f,id,{...style,reject})
    prev=f.pt(u,h,v)
    start=f.local(u,v,0,h)
  }
  return start
}
module.exports={joinery,chain}
