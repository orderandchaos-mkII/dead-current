// Check the portable file as a player or checkout sees it, without Blender.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {models,inks}=require('../art/streets/library.js')
const root=path.join(__dirname,'../art/streets/concepts')
const sheets=new Set(fs.readdirSync(root).filter(n=>n.endsWith('.png')).map(n=>n.slice(0,-4)))
const used=new Set()
const palette=Object.values(inks)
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
  if(m.hinge)assert.ok(m.parts.lid?.length&&m.parts.boot?.length,id)
  for(const [x,z,w,d,h,y] of m.boxes)
    assert.ok([x,z,w,d,h,y].every(Number.isFinite)&&Math.min(w,d,h)>0,id+' collision volume')
  if(m.post)assert.ok(models[m.post]?.column>0&&m.span>0,id+' missing post')
  for(const p of m.ports||[]){
    assert.ok(p.position.length===3&&p.position.every(Number.isFinite))
    assert.equal(Math.hypot(...p.direction),1,id+' port normal')
  }
  total+=triangles
}
assert.deepEqual(used,sheets)
console.log(Object.keys(models).length+' street models   '+used.size+' concept sheets   '+total+' triangles on the shelf')
