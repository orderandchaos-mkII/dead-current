// District routing, clearance and geometry. Run with node tests/roads.cjs.
'use strict'
const assert=require('node:assert/strict')
const routes=require('../tools/roads.cjs')
const terrain=require('../tools/terrain.cjs')
const city=require('../tools/world.cjs')

function connected(W,silt,roads,land){
  const adj=new Map(),key=(x,z)=>x+','+z
  function link(a,b){
    if(!adj.has(a))adj.set(a,new Set())
    adj.get(a).add(b)
  }
  const length=[0,0,0,0,0]
  const rooms=silt?W.rooms:[...W.rooms,W.kioskArea]
  const walls=W.walls.filter(w=>!w.y)
  let ascent=0
  for(const {x,z,X,Z,r,kind} of roads.segments){
    const a=key(x,z),b=key(X,Z),span=Math.hypot(X-x,Z-z)
    assert.notEqual(a,b,'empty section')
    assert(r>.5&&kind>=1&&kind<=4)
    assert(!adj.get(a)?.has(b),'duplicate segment '+a+' to '+b)
    link(a,b);link(b,a)
    length[kind]+=span
    if(kind===2)ascent+=Math.abs(land.height(x,z)-land.height(X,Z))
    // Check the actual graph in small steps, including open thresholds.
    const n=Math.ceil(span/.125)
    let previous=land.height(x,z)
    for(let i=0;i<=n;i++){
      const p={x:x+(X-x)*i/n,z:z+(Z-z)*i/n}
      assert(roads.at(p.x,p.z),'gap at '+JSON.stringify(p))
      const hit=walls.find(w=>W.inside(p,w,.38))
      assert(!hit,'route enters '+JSON.stringify(hit)+' at '+JSON.stringify(p))
      const h=land.height(p.x,p.z)
      if(kind===3)assert(Math.abs(h)<.02,'boardwalk outside floodplain')
      if(kind===1)assert(Math.abs(h-previous)*n/span<.16,'steep road at '+JSON.stringify(p))
      previous=h
    }
  }
  assert(length.slice(1).every(n=>n>20),'missing surface family')
  assert(ascent>20,'all trekking paths are flat')
  const visited=new Set([key(W.spawns[0].x,W.spawns[0].z)])
  for(const node of visited)for(const next of adj.get(node))visited.add(next)
  assert.equal(visited.size,adj.size,'isolated branch')
  for(const p of [...W.spawns,...W.exits,...W.doors,...(silt?[]:W.ports.slice(0,2))])
    assert(visited.has(key(p.x,p.z)),'missing endpoint '+JSON.stringify(p))
  for(const r of rooms){
    for(const a of [-.47,0,.47])for(const b of [-.47,0,.47])
      assert.equal(roads.at(r.x+a*r.w,r.z+b*r.d),0,'road inside '+r.name)
  }
  if(!silt){
    assert.equal(roads.at(15.8,-27.56),1,'driveway between pumps')
    assert.equal(roads.at(-5.15,35),4,'shelter pavement')
  }
  return visited.size
}

function mesh(roads,land){
  let faces=0,kerbs=0,boards=0
  const pack=p=>p.map(x=>Math.round(x*256)/256)
  function tri(a,b,c,dye,normal){
    assert([...a,...b,...c,...normal,...dye].every(Number.isFinite))
    ;[a,b,c]=[a,b,c].map(pack)
    const [x,y,z]=b.map((t,i)=>t-a[i]),[u,v,w]=c.map((t,i)=>t-a[i])
    const cross=[y*w-z*v,z*u-x*w,x*v-y*u]
    assert(cross.reduce((dot,t,i)=>dot+t*normal[i],0)>0,'collapsed or inverted triangle')
    const [X,Y,Z]=a.map((t,i)=>(t+b[i]+c[i])/3)
    const clearance=Y-land.height(X,Z)
    if(normal[1]>.55){
      assert(clearance>-.012&&clearance<.16,'paint or kerb detached from slope')
      if(clearance>.047){
        kerbs++
        assert(!roads.at(X,Z,-.43),'kerb inside a crossing at '+X+','+Z)
      }
      if(roads.at(X,Z)===3&&clearance<.01)boards++
    }
    faces++
  }
  roads.draw({tri,quad(a,b,c,d,dye,n){tri(a,b,c,dye,n);tri(a,c,d,dye,n)}},land)
  assert(kerbs>50&&boards>100,'missing kerbs or timber crossings')
  assert(faces<10000,'road detail budget exceeded')
  return faces
}

for(const silt of [false,true]){
  const W=silt?city.createSilt():city
  const old=[...W.trees,...W.bushes]
  const roads=routes(W,silt),land=terrain(W,silt)
  const preserved=new Set([...W.trees,...W.bushes])
  for(const p of old)
    assert.equal(!preserved.has(p),!!roads.at(p.x,p.z,p.w/2),'vegetation outside clearance moved')
  const nodes=connected(W,silt,roads,land)
  const count=mesh(roads,land)
  assert.deepEqual(routes(W,silt).segments,roads.segments,'non-repeatable route bake')
  assert.equal(W.trees.length+W.bushes.length,preserved.size)
  console.log((silt?'Silt Marsh':'Kestrel')+' roads, '+nodes+' connected nodes, '+count+' triangles')
}
