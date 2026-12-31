// Check the portable file as a player or checkout sees it, without Blender.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {models,inks}=require('../art/streets/library.js')
const root=path.join(__dirname,'../art/streets/concepts')
const sheets=new Set(fs.readdirSync(root).filter(n=>n.endsWith('.png')).map(n=>n.slice(0,-4)))
const used=new Set()
const palette=Object.values(inks)
// Studio uses the mesh extents (mm) for placement and the trunk (m) for
// cover. Crown edits must preserve both in the existing districts.
const trees={
  'wind-pine':{bounds:[[-1532,2794],[-161,10181],[-2146,2212]],trunk:[.43,8.7],budget:378},
  apple:{bounds:[[-2924,3758],[-177,5001],[-2613,2583]],trunk:[.564,1.91],budget:1257,clearance:2127},
  ash:{bounds:[[-3107,5294],[-198,7217],[-3585,3580]],trunk:[.624,3.56],budget:621,clearance:4007},
  pollard:{bounds:[[-3690,4079],[-176,5688],[-3749,3712]],trunk:[.91,3.81],budget:642,clearance:2462}
}
for(const tone of palette)assert.match(tone,/^[a-f0-9]{6}$/i)
let total=0
for(const [id,m] of Object.entries(models)){
  assert.match(id,/^[a-z0-9-]+$/)
  assert.ok(sheets.has(m.group),id+' needs an illustration')
  used.add(m.group)
  assert.ok(m.title&&m.note&&m.view.length===2&&m.view.every(Number.isFinite),id)
  const size=m.verts.length/3
  assert.ok(Number.isInteger(size)&&size>2&&m.verts.every(v=>Number.isInteger(v)&&Math.abs(v)<=24000),id)
  let triangles=0
  for(const [section,stream] of Object.entries(m.parts)){
    assert.ok(['body','trim','boot','lid','leaf','shoot','live'].includes(section))
    assert.equal(stream.length%4,0)
    for(let i=0;i<stream.length;i+=4){
      const [a,b,c,colour]=stream.slice(i,i+4)
      assert.ok([a,b,c].every(j=>Number.isInteger(j)&&j>=0&&j<size)&&palette[colour],id)
      const delta=j=>[0,1,2].map(k=>m.verts[3*j+k]-m.verts[3*a+k])
      const [x,y,z]=delta(b),[u,v,w]=delta(c)
      assert.ok(x*v-y*u||y*w-z*v||z*u-x*w,id+' collapsed face')
      triangles++
    }
  }
  assert.ok(triangles>0&&triangles<=2100,id+' mesh budget')
  if(Object.hasOwn(trees,id)){
    const {bounds,trunk,budget,clearance}=trees[id]
    assert.deepEqual(m.trunk,trunk,id+' trunk collision')
    assert.ok(m.parts.body?.length&&m.parts.leaf?.length&&m.parts.shoot?.length,id+' crown detail')
    assert.ok(triangles<=budget,id+' tree budget')
    if(clearance)for(const section of ['leaf','shoot']){
      const points=m.parts[section]
      for(let k=0;k<points.length;k++)if(k%4!==3)
        assert.ok(m.verts[points[k]*3+1]>=clearance,id+' foliage over the footpath')
    }
    for(const [axis,span] of bounds.entries()){
      const values=m.verts.filter((_,i)=>i%3===axis)
      assert.deepEqual([Math.min(...values),Math.max(...values)],span,id+' clearance on '+'xyz'[axis])
    }
  }
  if(m.hinge)assert.ok(m.parts.lid?.length&&m.parts.boot?.length,id)
  for(const [x,z,w,d,h,y] of m.boxes)
    assert.ok([x,z,w,d,h,y].every(Number.isFinite)&&Math.min(w,d,h)>0,id+' collision volume')
  // Without this opt-in the exporter silently replaces even authored
  // vehicle hulls with a roof-high block extending out to the mirrors.
  if(m.group==='fleet')assert.equal(m.cover,true,id+' must export its collision shapes')
  if(m.cover){
    assert.ok(m.boxes.length,id+' has no cover')
    const stairs=m.stairs||[]
    const kinds=new Set(m.boxes.map(b=>b[6]))
    assert.ok(m.boxes.every(b=>b.length===7&&b[5]>=0&&[0,1,-2,-3].includes(b[6])),id+' surface tags')
    for(const tag of [-2,-3])assert.equal(kinds.has(tag),stairs.length>0,id+' stair/deck pair')
    for(const flight of stairs){
      assert.ok(flight.length===4&&flight.every(Number.isFinite),id+' stair anchor')
      assert.ok(Math.abs(flight[2])===1&&flight[3]>1.88,id+' stair direction and rise')
      assert.ok(m.boxes.some(b=>b[6]===-3&&Math.abs(b[4]+b[5]-flight[3])<.01),id+' missing landing')
    }
  }else assert.equal(m.stairs,undefined,id+' stairs missing their hulls')
  if(m.post)assert.ok(models[m.post]?.column>0&&m.span>0,id+' missing post')
  for(const p of m.ports||[]){
    assert.ok(p.position.length===3&&p.position.every(Number.isFinite))
    assert.equal(Math.hypot(...p.direction),1,id+' port normal')
  }
  total+=triangles
}
assert.deepEqual(used,sheets)
console.log(Object.keys(models).length+' street models   '+used.size+' concept sheets   '+total+' triangles on the shelf')
