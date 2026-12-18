// The street register lives outside the raid RNG and the UI. Verify every
// authored socket, including combinations which only occur in one district.
'use strict'
const assert=require('node:assert/strict')
const {kit,sockets,tenants}=require('../tools/districts/street-kit.cjs')
const {schedule}=require('../tools/districts/street-plan.cjs')
const {paths}=require('../tools/districts/shop-signs.cjs')
const {signs}=require('../tools/districts/neon.cjs')
const {mesh}=require('../tools/districts/mesh.cjs')
const {landmark}=require('../tools/districts/landmarks.cjs')
const {sample,separated,audit}=require('../tools/districts/cable-clearance.cjs')
const {models}=require('../art/streets/library.js')
const set=new Map(),shops=new Set()
for(const [key,groups] of Object.entries(schedule)) {
  for(const [,lots] of groups)for(const [form,x,z,,,,sign,options] of lots) {
    const p={id:key+'B'+Math.round(x)+'-'+Math.round(z),form,sign}
    assert(!set.has(p.id),p.id)
    const fitted=kit(p,options)
    assert.deepEqual(kit({...p},options),fitted)
    set.set(p.id,fitted)
    if(sign) {
      shops.add(sign)
      for(const ch of sign)assert(ch===' '||paths[ch],p.id+' has no glyph for '+ch)
      const refreshed=kit({...p,sign:sign==='ICE'?'VIDEO':'ICE'})
      const original=kit(p)
      for(const socket of ['windows','cabinet','feed','paint','hand','gate'])
        assert.equal(refreshed[socket],original[socket],p.id+' changed '+socket+' with tenant')
    }
  }
}
for(const [key,values] of Object.entries(sockets)) {
  const installed=new Set([...set.values()].map(p=>p[key]))
  for(const value of values)assert(installed.has(value),'Unexercised '+key+' '+value)
}
assert.deepEqual(shops,new Set(Object.keys(tenants)))
assert.deepEqual(new Set(sockets.mark),new Set(Object.keys(signs)))
for(const [main,accent,rings=[]] of Object.values(signs)){
  for(const tube of [main,accent])if(tube)for(const run of tube.split(' '))
    assert.match(run,/^(?:[0-8][0-8]){2,}$/)
  for(const [x,y,r] of rings)assert(x>=0&&x<=8&&y>=0&&y<=8&&r>0)
}
const lot={id:'trial',form:'parade',sign:'BAIT'}
assert.deepEqual(kit(lot,{gate:'fold'}),{...kit(lot),gate:'fold'})
assert.throws(()=>kit(lot,{feed:'missing'}))
assert.throws(()=>kit(lot,{tube:'blue',trim:'blue'}))
assert.throws(()=>kit({...lot,form:'freight',sign:null},{mark:'fish'}))

// The first eight vertices are the actual wall plate in the prop library.
// Check the plate, the outward arm and the face on oblique and axial walls.
const plate=models.clock.verts.slice(0,24).filter((_,i)=>i%3===0)
const foot=Math.min(...plate)/1000
for(const id of ['K10','S10'])for(const angle of [0,1.08,-Math.PI/2,Math.PI]){
  const ctx={mesh:mesh(),lamp(){}},w=16,h=12
  const f=ctx.mesh.frame(414,233,angle),normal=f.normal([0,0,1])
  ctx.mesh.begin(0,'clock mount')
  landmark(ctx,{id},f,{w,h},5,1)
  const clock=ctx.installations.find(m=>m.id==='clock')
  const wall=f.pt(0,0,id==='K10'?h*(.5+.4235):h+.321)
  const depth=x=>clock.f.pt(x*clock.style.width,0,0)
    .reduce((sum,v,i)=>sum+(v-wall[i])*normal[i],0)
  assert(depth(foot)>=0 && depth(foot)<.09,'Foot must meet mounting plate')
  assert(depth(0)-depth(foot)>1.2,'Arm must project away from the wall')
}

// Two streets can cross in plan while their conductors clear in elevation.
// A sloping wire or one shared endpoint can still conceal a collision.
const line=(p,q,sag=0)=>({p,q,sag,r:.03,n:8})
const a=line([0,10,0],[16,10,0],1)
assert.deepEqual(sample(a.p,a.q,a.sag,.5),[8,9,0])
const cut=line([8,9,-4],[8,9,4])
assert(!separated(a,cut)&&!separated(cut,a))
assert(separated(a,line([8,11,-4],[8,11,4])))
assert(!separated(a,line([0,10,.06],[16,10,.06],1)))
assert(!separated(a,line(a.p,[14,10,.21],1)))
assert(separated(a,line(a.q,[16,10,8],.2)))
assert.throws(()=>audit([a,cut],[]),/Cable contact/)
assert.throws(()=>audit([a],[line([6,0,0],[6,12,0])]),/through post/)
console.log(set.size+' frontages, '+shops.size+' trades, '+sockets.mark.length+' signs, clock mounts and overhead clearance')
