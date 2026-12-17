// Run after `node tools/geometry.cjs silt`. No engine or graphics context needed.
const assert=require('node:assert/strict')
const fs=require('node:fs'), zlib=require('node:zlib')
const kestrel=require('./world.cjs'), world=kestrel.createSilt()
const {rooms,doors,caches,spawns,homes,exits,trees,walls,inside,dist}=world
for(const [key,n] of Object.entries({rooms:7,doors:14,spawns:6,homes:16,exits:4}))
  assert.equal(world[key].length,n,key)
// Both maps retain their original shared order. The Kestrel roadside
// service kiosk has the additional, district-specific toolbox.
assert.deepEqual([...caches.slice(0,33).map(p=>p.kind),'Toolbox'],kestrel.caches.slice(0,34).map(p=>p.kind))
// Dead drops stay after the original indexed sites and before new loose finds.
const buried=p=>p.kind==='Dead drop'
assert(caches.slice(33,61).every(p=>p.fixture && p.sy>0))
assert.deepEqual(kestrel.caches[33],{x:18.02,z:-35.72,kind:'Toolbox'})
assert.equal(kestrel.walls.filter(b=>b.kind==='station').length,20)
for(const p of [...kestrel.caches,...kestrel.spawns,...kestrel.exits,...kestrel.doors])
  assert(!kestrel.walls.some(w=>w.kind==='station'&&!w.y&&inside(p,w,.38)))
// Search positions must stay in front of their hatches even with the doors
// shut. Check the same collision margin and interaction radius as the raid.
for(const area of [kestrel,world]){
  const ground=require('./terrain.cjs')(area,area===world).height
  const solids=[...area.walls.filter(b=>!b.y),...area.trees,...area.doors]
  const first=area===world?61:59
  const hidden=area.caches.slice(first)
  assert(!area.caches.slice(0,first).some(buried))
  assert.equal(hidden.length,area===world?12:10)
  for(const p of hidden){
    assert(buried(p)&&p.sy===0&&p.sx===p.x&&p.sz===p.z,'bad dead drop')
    assert(!solids.some(b=>area.inside(p,b,.48)),'blocked dead drop')
    assert(!area.bushes.some(b=>area.inside(p,b,.3)),'drop inside a bush')
    assert(area.caches.every(q=>q===p||area.dist(p,q)>6),'overlapping search radii')
    assert(!area.roads.at(p.x,p.z,.5),'cover collides with road or decking')
  }
  const hatches=area.dressing.props.filter(p=>p.name==='cellar-doors')
  const drops=area.caches.filter(p=>p.fixture==='cellar-doors')
  assert.equal(hatches.length,area===world?3:2)
  assert.equal(drops.length,hatches.length)
  for(const hatch of hatches){
    const drop=drops.find(p=>inside({x:p.sx,z:p.sz},hatch))
    assert(drop&&drop.sy>0&&drop.z>hatch.z+hatch.d/2)
    assert(dist(drop,{x:drop.sx,z:drop.sz})<3.3)
    assert(!solids.some(b=>inside(drop,b,.48)),'cellar approach blocked')
  }
  for(const p of area.props)
    assert(area.walls.some(b=>b.kind==='post'&&inside(p,b)),'lamp missing a post')
  const pads=area.walls.filter(b=>b.kind==='crossing'&&!b.y)
  for(const e of area.exits){
    assert(e.lamp.every(Number.isFinite)&&e.lamp[1]>1,'unmounted gate lens')
    assert(pads.some(b=>inside({x:e.lamp[0],z:e.lamp[2]},b,.08)),'unsupported signal '+e.name)
    for(const side of [-1,1]){
      const lateral=p=>(e.cross?p.z-e.z:p.x-e.x)*side
      assert(pads.some(b=>lateral(b)>1.6&&dist(b,e)<4.5),'unsupported opening '+e.name)
    }
    for(let i=-12;i<=12;i++){
      const p={x:e.x+(e.cross?i*.25:0),z:e.z+(e.cross?0:i*.25)}
      assert(!solids.some(b=>inside(p,b,.45)),'impassable gate at '+e.name)
    }
    assert(pads.every(b=>dist(b,e)>6||ground(b.x,b.z)===0),'unlevel footing at '+e.name)
  }
  for(const cache of area.caches)if(!cache.fixture){
    for(const a of [-1,1])for(const b of [-1,1])
      assert.equal(ground(cache.x+.49*a,cache.z+.33*b),ground(cache.x,cache.z),'cache on a slope')
  }
}
assert.equal(rooms[0].name,'Tide chapel')
assert.equal(rooms[1].name,'Drain works')
assert(inside(caches[0],rooms[0])&&inside(caches[30],rooms[1]))
assert.equal(doors[1].x,spawns[0].x)
// Do not let a stale simulation include silently pass checks on the generator.
const planner=require('./loot-sites.cjs')
const stock=planner.plan(world,true)
const header=fs.readFileSync(__dirname+'/../src/silt.inc','utf8')
for(const [key,entries] of Object.entries({blocks:walls,trunks:trees,bushes:world.bushes,
  rooms,doors,spawns,homes,exits,lamps:world.lamps,sites:stock})){
  const rows=header.split(' '+key+'={\n')[1]?.split('\n};')[0].split(',\n')
  assert.equal(rows?.length,entries.length,'stale '+key)
  entries.forEach((p,i)=>{
    const values=JSON.parse(rows[i].trim().replace('{','[').replace('}',']').replace(/Pool::(\w+)/,'"$1"'))
    assert(Math.abs(values[0]-p.x)<.0001&&Math.abs(values[1]-p.z)<.0001,'stale '+key+'['+i+']')
    if(key==='sites'){
      assert.equal(values[2],p.kind)
      assert.equal(values[7],p.pool??'Search')
      if(p.kind==='Dead drop'){
        assert(Number.isInteger(values[8])&&values[8]>0)
        assert(values[9]>=3&&values[9]%3===0)
      }
    }
    if(key==='rooms'||key==='exits')assert.equal(values.at(-1),p.name)
    if(key==='exits')assert(p.lamp.every((n,k)=>Math.abs(n-values[k+2])<.0001))
  })
}
for(const p of spawns){
  assert(spawns.every(q=>q===p||dist(p,q)>45),'spawns too close')
  assert(homes.every(q=>dist(p,q)>30),'spawn near threat')
  assert(exits.filter(q=>dist(p,q)>80).length>=2,'missing distant exits')
}

// Use a wider footprint than the player, a 0.5 m grid and no diagonal corner
// cutting. Every edge clears the solid bounds even between adjacent nodes.
const radius=.48, extent=85.5, size=extent*4+1
const fixed=walls.filter(b=>!b.y).concat(trees)
const index=(x,z)=>Math.round(2*(x+extent))+Math.round(2*(z+extent))*size
const assets=[...spawns,...stock,...homes,...exits]
for(const p of assets){
  assert(![...fixed,...doors].some(b=>inside(p,b,radius)),JSON.stringify(p)+' intersects solid')
  assert(!world.bushes.some(b=>inside(p,b,.3)),JSON.stringify(p)+' hidden in brush')
}
function flood(closed,solids=fixed,startAt=spawns[0]){
  const blocked=new Uint8Array(size*size)
  for(const b of [...solids,...closed]){
    const start=(x,w)=>Math.max(0,Math.ceil(2*(x-w/2-radius+extent)))
    const end=(x,w)=>Math.min(size-1,Math.floor(2*(x+w/2+radius+extent)))
    for(let j=start(b.z,b.d);j<=end(b.z,b.d);j++)
      blocked.fill(1,j*size+start(b.x,b.w),j*size+end(b.x,b.w)+1)
  }
  const first=index(startAt.x,startAt.z), seen=new Uint8Array(size*size), queue=[first]
  seen[first]=1
  function add(n){
    if(!blocked[n]&&!seen[n]){seen[n]=1;queue.push(n)}
  }
  for(let i=0;i<queue.length;i++){
    const n=queue[i]
    if(n%size)add(n-1)
    if(n%size<size-1)add(n+1)
    if(n>=size)add(n-size)
    if(n<size*(size-1))add(n+size)
  }
  return p=>assert(seen[index(p.x,p.z)], 'unreachable '+JSON.stringify(p))
}
// All spawns and both approaches to every door are in the same component.
// With every door closed the external handle must still be accessible.
const sealed=flood(doors)
const fromFreight=flood(kestrel.doors,kestrel.walls.filter(b=>!b.y).concat(kestrel.trees),kestrel.spawns[0])
for(const p of caches.filter(buried))sealed(p)
for(const p of kestrel.caches.filter(buried))fromFreight(p)
for(const p of [...spawns,...exits,...caches.slice(14,30)])sealed(p)
for(const d of doors)sealed({x:d.x,z:d.z+d.side})
const reachable=flood([doors[1],doors[6]]) // Game::reset closes these two
for(const p of assets)reachable(p)
const north=flood([kestrel.doors[1],kestrel.doors[6]],kestrel.walls.filter(b=>!b.y).concat(kestrel.trees),kestrel.spawns[0])
for(const p of planner.plan(kestrel,false))north(p)
for(const d of doors)for(const s of [-1,1])reachable({x:d.x,z:d.z+s})
const data=zlib.gunzipSync(fs.readFileSync(__dirname+'/../assets/silt.bin.gz'))
const ranges=data.readFloatLE(0), vertices=data.readFloatLE(4)
assert.equal(data.length,8+ranges*24+vertices*16+512*512*4)
let next=3 // initial full-screen triangle
for(let i=0;i<ranges;i++){
  const at=8+i*24
  assert.equal(data.readFloatLE(at),next)
  const count=data.readFloatLE(at+4)
  assert.equal(count%3,0)
  next+=count
}
assert.equal(vertices,next)
// Check packed positions. The order of the local mesh before placement
// cannot catch a collapsed facet at a translated or rotated location.
for(let i=8+ranges*24+3*16;i<8+ranges*24+vertices*16;i+=3*16){
  const diff=(byte,axis)=>data.readInt16LE(i+byte+axis)-data.readInt16LE(i+axis)
  const x=diff(16,0),y=diff(16,2),z=diff(16,4)
  const u=diff(32,0),v=diff(32,2),w=diff(32,4)
  assert(x*v!==y*u||y*w!==z*v||z*u!==x*w,'collapsed packed triangle')
}
console.log('Silt Marsh passed. 6 starts, 4 exits, 16 homes, '+caches.filter(buried).length+' hidden caches, '+stock.filter(p=>!buried(p)).length+' other loot sites, 14 doors. '+vertices+' vertices, '+ranges+' draw ranges.')
