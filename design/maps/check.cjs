// Validate the compiled atlas and the view pairs without a browser.
'use strict'
const assert=require('node:assert/strict')
const path=require('node:path'),fs=require('node:fs'),{createHash}=require('node:crypto')
const F=require('./frames.js'),C=require('./cameras.js'),R=require('./routes.js')
const O=require('./structures.cjs'),W=require('./walk.js')
const frames=new Set()
const totals={sites:0,levels:0,doors:0,stairs:0,entryDoors:0,searches:0,spare:0}
const data=require('./survey.js')
for(const book of Object.values(data.results)){
  const g=R.map(book.d)
  const pins=F.nodes(g,book)
  assert.equal(pins.length,12)
  assert.equal(book.access.fronts.length,book.plan.houses.length-12)
  totals.spare+=book.access.fronts.length
  for(const p of pins){
    const b=p.building, w=W.trace(p),a=book.access.arrivals[p.id]
    const angle=(C.angle(p,b)-p.direction+540)%360-180
    assert.ok(Math.abs(angle)<C.fov/2,p.id+' room behind camera')
    assert.ok(!book.plan.houses.some(h=>b!==h&&O.obstruct(h,p,b,.05)),p.id+' view interrupted')
    assert.ok(!book.blocks.some(d=>R.lineGap(d,p,b)<d.r),p.id+' cover obscures view')
    assert.equal(a.links.length,w.plans[0].doors.length)
    assert.ok(a.links.every(line=>line.length>=2))
    assert.deepEqual(a.path[0],[p.x,p.y])
    assert.deepEqual(a.path.at(-1),a.doors[0].gate)
    const entry=F.point(p),site=w.plans[0]
    const project=([x,y])=>O.world({...b,angle:b.angle+90*site.turn},x-site.w*.5,y-site.h*.5)
    assert.ok(R.gap(project(w.start),entry)<.001,p.id+' eye differs from doorway')
    for(const [i,q] of w.pickups.entries()){
      assert.ok(q.path[0].length)
      assert.deepEqual(q.path[0].at(-1),q.pt)
      assert.ok(Math.hypot(q.xyz[0]-q.pt[0],q.xyz[1]-q.pt[1])<=1.25,p.id+' out of reach')
      if(p.location){
        const [x,y]=p.location[['caseAt','benchAt','relicAt'][i]]
        assert.ok(R.gap(project(q.xyz),{x,y})<.01,p.id+' shifted fitting')
      }else assert.ok(q.item&&i<2)
    }
    for(const file of [p.image,p.interior]){
      const buffer=fs.readFileSync(path.join(__dirname,file))
      assert.equal(buffer.toString('ascii',1,4),'PNG')
      assert.ok(buffer.readUInt32BE(16)>buffer.readUInt32BE(20))
      const key=createHash('sha256').update(buffer).digest('hex')
      assert.ok(!frames.has(key),file+' duplicate')
      frames.add(key)
    }
    totals.sites++;totals.levels+=w.plans.length;totals.stairs+=w.links.length
    totals.doors+=w.ways.length;totals.entryDoors+=a.links.length;totals.searches+=w.pickups.length
  }
}
assert.equal(frames.size,48)
console.log(frames.size+' original views',totals)
