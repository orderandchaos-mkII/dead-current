// Project the final C++ layout into the coordinates of the game plates.
// A mismatch in a design document or a stale camera index must stop export.
'use strict'
const assert=require('node:assert/strict')
const {index}=require('./plates.cjs')
const hud=s=>s.replaceAll('’',"'").replaceAll('–','-')
const project=([x,z])=>[500-z,275+x]
function same(label,a,b,tolerance=.00021){
  assert(a.length===b.length&&a.every((v,i)=>Number.isFinite(v)&&Math.abs(v-b[i])<=tolerance),
    label+' differs from the game ('+a.join(', ')+') vs ('+b.join(', ')+')')
}
function geography(key,b){
  const m=index(key),{field,plan,d}=b
  const drawings=new Map(plan.houses.map(h=>[h.id,h]))
  assert.equal(drawings.size,m.plots.length)
  assert.deepEqual(field.bounds,m.bounds)
  const gates=new Set()
  const footprints=m.plots.map(({id,x,z,w,d,kind,access,floors,pin,angle,doors,use})=>{
    const h=drawings.get(id)
    same(id,[x,z,w,d,angle],[h.x,h.y,h.w,h.h,h.angle])
    assert.equal(h.camera||undefined,pin)
    assert.ok(doors.length>=2,id+' has no alternative exit')
    const r=angle*Math.PI/180,c=Math.cos(r),s=Math.sin(r)
    for(const [u,v,nx,nz,width,gate] of doors){
      const X=(u-x)*c+(v-z)*s,Z=-(u-x)*s+(v-z)*c
      const a=nx*c+nz*s,l=-nx*s+nz*c
      assert(Math.abs(Math.hypot(nx,nz)-1)<.00018)
      const along=Math.abs(a)>.5
      const normal=along?X*a:Z*l
      same('Door on '+id,[normal],[(along?w:d)/2],.003)
      assert(width>0 && (along?Math.abs(Z):Math.abs(X))+width/2<=(along?d:w)/2+.01,id)
      if(gate>=0){
        assert(!gates.has(gate))
        gates.add(gate)
        const q=m.doors[gate]
        same('Gate '+gate,[...project(q),q[4]],[u,v,width])
      }
    }
    return {id,x,z,w,d,kind,access,floors,pin,angle,doors,use}
  })
  // Back rows have solid collision, no landings, and no in-game loot.
  // Check their registration independently of the accessible properties.
  const sealed=require('../districts/street-plan.cjs').schedule[key].flatMap(a=>a[1])
  assert.equal(m.frontages.length,sealed.length)
  for(const [i,{id,x,z,w,d,kind,access,floors,angle,doors,use,form}] of m.frontages.entries()){
    assert.equal(form,sealed[i][0])
    same(id,[x,z,w,d,angle],sealed[i].slice(1,6))
    assert.equal(access,'sealed')
    assert.deepEqual(doors,[])
    footprints.push({id,x,z,w,d,kind,access,floors,angle,doors,use})
  }
  assert.equal(gates.size,m.doors.length)
  assert.equal(field.views.length,m.views.length)
  const views=field.views.map(({n,...v},i)=>{
    const [camera,yaw,pitch,tag,title]=m.views[i]
    assert.equal(JSON.parse(tag),v.tag)
    assert.equal(JSON.parse(title),hud(v.name))
    same(v.tag+' orientation',[yaw,pitch],[v.yaw,v.pitch])
    // A separate cellar/upper landing is physically staged off the field.
    // Its matching ground-floor point remains the public geographic anchor.
    if(v.kind==='floor')return v
    const [x,z]=project(camera)
    same(v.tag+' lens',[x,z],[v.x,v.z])
    return {...v,x,z,yaw,pitch}
  })
  for(const [i,p] of m.spawns.entries()){
    same('Entry '+i,project(p),d.starts[i])
    const v=views.find(v=>v.tag===key+'P0'+(i+1)+'A')
    same('Start '+i,project(p),[v.x,v.z])
    const [u,t]=project(m.approaches[i])
    same('Orientation '+i,[v.yaw],[Math.atan2(t-v.z,u-v.x)])
  }
  for(const [i,p] of m.exits.entries()){
    const v=d.exits[i]
    same('Exit '+i,project(p),[v.x,v.y])
    assert.equal(JSON.parse(p[5]),hud(v.name))
  }
  const controls={}
  for(const group of ['phones','breakers','lifts']){
    controls[group]=m[group].map(([p],i)=>{
      const pt=project(p)
      same(group+i,pt,field.controls[group][i])
      return pt
    })
  }
  assert.equal(m.sites.length,field.sites.length)
  const sites=m.sites.map(([a,t,label,u,,v,,pool],i)=>{
    const name=JSON.parse(label),kind=pool.slice(6),pt=project([u,v])
    const [title,type,...coords]=field.sites[i]
    assert.deepEqual([title,type],[name,kind])
    same(name,[...pt,...project([a,t])],coords)
    return [name,kind,...pt]
  })
  // src/routes.cpp assigns sentries to two shutters and two yards.
  const posts=[m.doors[0],m.rooms[1],m.doors[4],m.rooms[3],...m.nests,...m.rivals,...m.visits,...m.watches.map(([p])=>p)].map(project)
  const camps=views.filter(v=>v.kind==='camp')
  assert.equal(camps.length,posts.length)
  for(const [i,v] of camps.entries()){
    // The artist's focus reference is rounded to a centimetre.
    same(v.tag+' camp',v.focus,posts[i],.0051)
    v.focus=posts[i]
  }
  return {footprints,views,sites,controls,posts,source:m.sha256,
    starts:m.spawns.map(project),exits:m.exits.map(project),crossings:m.crossings.map(project)}
}
module.exports={geography}
