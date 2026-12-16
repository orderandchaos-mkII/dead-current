'use strict'
const assert=require('node:assert/strict')
const parts=require('../tools/prop-kit.cjs')
const pipe=require('../tools/pipe-network.cjs')
const sub=(a,b)=>a.map((x,i)=>x-b[i])
const dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0)
const cross=([a,b,c],[x,y,z])=>[b*z-c*y,c*x-a*z,a*y-b*x]
const key=(p,q)=>p.map(x=>Math.round(x*q)).join(',')
const edge=(a,b)=>a<b?a+'|'+b:b+'|'+a
const close=(a,b)=>Math.hypot(...sub(a,b))<1e-7
function rim({position:p,direction:d,radius:r},q){
  const u=d[1]?[0,0,1]:[0,1,0],v=cross(d,u)
  return Array.from({length:8},(_,i)=>{
    const a=Math.PI*i/4
    return key(p.map((x,k)=>x+r*(u[k]*Math.cos(a)+v[k]*Math.sin(a))),q)
  })
}
function indexFaces(faces,q){
  const edges=new Map(),byFace=[]
  for(const {points,n} of faces){
    const packed=points.map(p=>p.map(x=>Math.round((q===256?Math.fround(x):x)*q)))
    const [a,b,c]=packed
    const normal=cross(sub(b,a),sub(c,a))
    assert(dot(n,normal)>0,'Face collapsed or reversed at '+q+' units/m near '+a)
    const keys=points.map(p=>key(p,q)),loop=[]
    for(let i=0;i<3;i++){
      const u=keys[i],v=keys[(i+1)%3],e=edge(u,v)
      if(!edges.has(e))edges.set(e,[])
      edges.get(e).push({face:byFace.length,sign:u<v?1:-1})
      loop.push(e)
    }
    byFace.push(loop)
  }
  return {edges,byFace}
}
function seams(ports,q){
  return ports.flatMap(p=>{
    const pts=rim(p,q)
    return pts.map((a,i)=>edge(a,pts[(i+1)%8]))
  })
}
function tile(name){
  const faces=parts.mesh(name),ports=pipe.ports(name)
  assert(faces.length&&faces.length<=pipe.limits[name])
  assert(ports.length>=1&&ports.length<=4)
  for(const p of ports){
    assert.equal(p.radius,10/64)
    assert.equal(dot(p.direction,p.direction),1)
    assert(p.position[1]>=0)
    assert(!faces.some(f=>f.points.every(v=>Math.abs(dot(sub(v,p.position),p.direction))<1e-8&&
      Math.hypot(...sub(v,p.position))<=p.radius+1e-7)),'Hidden end cap on '+name)
  }
  // Walk just the connected pipe wall. A handle or a paint mark may have
  // its own edges. The pressure shell can only end at a declared socket.
  for(const q of [1e8,256]){
    const {edges,byFace}=indexFaces(faces,q)
    const boundary=new Set(seams(ports,q)),todo=new Set()
    for(const e of boundary)assert.equal(edges.get(e)?.length,1,name+' rim '+e)
    todo.add(edges.get([...boundary][0])[0].face)
    const found=new Set()
    for(const id of todo)for(const e of byFace[id]){
      if(boundary.has(e)){found.add(e);continue}
      const adj=edges.get(e)
      assert.equal(adj.length,2,name+' wall edge '+e)
      assert.equal(adj[0].sign,-adj[1].sign,name+' reversed edge '+e)
      for(const a of adj)todo.add(a.face)
    }
    assert.deepEqual(found,boundary,name+' must connect all sockets')
  }
}
for(const name of Object.keys(pipe.limits))tile(name)
assert.deepEqual(pipe.ports('terminal'),[])
assert.deepEqual(pipe.ports('pipe-riser').map(p=>p.position),[[0,0,0],[0,2,0]])
assert.deepEqual(pipe.ports('pipe-drop')[1].position,[0,0,0])
const first=pipe.ports('tube-flex')
first[0].position[0]=99
assert.equal(pipe.ports('tube-flex')[0].position[0],-1)

// Any authored socket can be used as the inlet. Check all four rotations
// against the complete rim, including the added collars of another tile.
for(const name of Object.keys(pipe.limits))for(const p of pipe.ports(name)){
  for(let roll=0;roll<4;roll++){
    const faces=[],kit={tri(a,b,c,colour,n){faces.push({points:[a,b,c],n})}}
    const target={position:[3.71,4.85,-1.12],direction:roll%2?[0,-1,0]:[0,0,1],radius:.125}
    const result=pipe.snap(kit,name,target,{socket:p.name,roll})
    const joined=result.pieces[0].ports.find(q=>q.name===p.name)
    assert.equal(dot(joined.direction,target.direction),-1)
    assert(close(joined.position,target.position))
    assert.equal(joined.radius,target.radius)
    assert.equal(result.open.length,pipe.ports(name).length-1)
    const adj=indexFaces(faces,256).edges
    for(const e of seams([target],256))assert.equal(adj.get(e)?.length,1,name+' rolled socket '+e)
  }
}

function assembly(runs,expectedOpen,required=[]){
  const faces=[],pieces=[],open=[]
  const kit={tri(a,b,c,colour,n,m){
    assert(colour.every(Number.isFinite)&&[1,13].includes(m))
    faces.push({points:[a,b,c],n})
  }}
  for(const {path,paths,options} of runs){
    const before=faces.length
    const result=path?pipe.route(kit,path,options):pipe.network(kit,paths,options)
    assert.equal(result.triangles,faces.length-before)
    pieces.push(...result.pieces)
    open.push(...result.open)
  }
  for(const name of required)assert(pieces.some(p=>p.name===name),'Missing '+name)
  const sockets=new Map()
  for(const p of pieces.flatMap(s=>s.ports)){
    const k=key(p.position,1e8)
    if(!sockets.has(k))sockets.set(k,[])
    sockets.get(k).push(p)
  }
  assert.equal([...sockets.values()].filter(pair=>pair.length===1).length,expectedOpen)
  for(const q of [1e8,256]){
    const {edges}=indexFaces(faces,q)
    for(const pair of sockets.values()){
      const [a,b]=pair
      if(b){
        assert.equal(pair.length,2)
        assert.equal(dot(a.direction,b.direction),-1)
        assert.equal(a.radius,b.radius)
      }else assert(open.some(p=>close(p.position,a.position)&&close(p.direction,a.direction)))
      for(const e of seams([a],q)){
        const adj=edges.get(e)
        assert.equal(adj?.length,pair.length,'Open seam '+e)
        if(b)assert.equal(adj[0].sign,-adj[1].sign,'Flipped seam '+e)
      }
    }
  }
}
assembly([{path:[[1,2,3],[15.25,2,3],[15.25,2,8.5],[15.25,5,8.5],[24,5,8.5]],
  options:{valve:0,gauge:1,loop:3,caps:true}}],0,
  ['pipe-long','pipe-bend','pipe-valve','pipe-gauge','pipe-drop','pipe-riser','tube-loop','pipe-cap'])
assembly([{paths:[
  [[-6,3,0],[6,3,0]],[[0,3,-4],[0,3,4]],[[4,3,0],[4,0,0]],
  [[0,4,2],[0,4,-2]]],options:{scale:.8,caps:[true,false]}}],4,['pipe-cross','pipe-tee'])
// Distinct calls can meet without a plug, overlap or extra connector.
assembly([{path:[[0,3,0],[0,3,-2]],options:{flex:0}},
          {path:[[0,3,-2],[0,3,-3.25],[-.5,3,-3.25]]}],2,['tube-flex'])
assembly([{path:[[0,0,0],[0,1,0],[0,1,1],[1,1,1]]}],2,['pipe-drop','pipe-bend'])
assembly([{path:[[0,2,0],[.1,2,0],[3.21,2,0]],options:{caps:true}}],0)
// A small gauge tilted down the negative Z axis previously lost a sliver
// of its pivot when the baker rounded the route to the district grid.
assembly([{path:[[14.83,4.218,1.583],[22.9634,4.218,1.583],[22.9634,4.218,-7.417],
  [22.9634,1.038,-7.417]],options:{scale:.61,gauge:1}}],2,['pipe-gauge'])
for(const x of [-1,1])for(const y of [-1,1])for(const z of [-1,1]){
  assembly([{path:[[x*6,0,0],[0,0,0],[0,y*5,0],[0,y*5,z*4]],
    options:{scale:.725,valve:[0,2],caps:true}}],0)
}
function invalid(paths,options,pattern){
  let n=0
  assert.throws(()=>pipe.network({tri(){n++}},paths,options),pattern)
  assert.equal(n,0,'Invalid route leaked triangles into batch')
}
invalid([[[0,0,0],[0,0,0]]],{},/axis-aligned/)
invalid([[[0,0,0],[1,0,1]]],{},/axis-aligned/)
invalid([[[0,0,0],[1,0,0],[1,.25,0],[2,.25,0]]],{},/too short/)
invalid([[[0,0,0],[1,0,0]]],{flex:0},/length/)
invalid([[[0,0,0],[1,0,0]]],{scale:0},/scale/)
invalid([[[0,0,0],[1,0,0]]],{gauge:2},/leg/)
invalid([[[0,0,0],[3,0,0]],[[2,0,0],[4,0,0]]],{},/Overlapping/)
invalid([[[0,0,0],[2,0,0]],[[0,0,0],[0,2,0]],[[0,0,0],[0,0,2]]],{},/planar/)
console.log('Validated '+Object.keys(pipe.limits).length+' modular pipe meshes, sockets and assembled routes.')
