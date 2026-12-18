// These points are exported with the geometry. Keep the static housing,
// hand-held part, lamp, voice and hit tests on one transform.
'use strict'
const {install,asset}=require('./catalogue.cjs')
const {C,convert}=require('./mesh.cjs')
const assert=require('node:assert/strict')
function register(ctx,f,key,x,y,z){
  const [a,h,b]=f.pt(x,y,z)
  const row=[convert(a,b),[Math.cos(f.theta),Math.sin(f.theta)],h]
  ;(ctx.rows[key]??=[]).push(row)
  return row
}
function live(ctx,f,id){
  const m=asset(id).m
  install(ctx,f,id)
  switch(id){
    case 'call-post':case 'dispatch':{
      const line=id==='call-post'?0:ctx.key==='S'?1:2
      const [x,y,z]=m.jack
      const entry=register(ctx,f,'mounts',x,y,z)
      const call=register(ctx,f,'phones',x,y,id==='dispatch'?.604:z)
      const pilot=m.pilot&&register(ctx,f,'pilots',...m.pilot)
      ;(ctx.phones??=[])[line]=[entry,call,pilot]
      break
    }
    case 'trip-post':
      register(ctx,f,'breakers',0,1.374,0)
      break
    case 'hoist':
      assert.ok(Math.abs(Math.sin(f.theta)+(ctx.key==='K'?1:-1))<.001)
      register(ctx,f,'lifts',0,0,0)
      ctx.rows.cover.push([...ctx.world(f,0,0),3.42,2.96,Math.sin(f.theta),Math.cos(f.theta)])
      break
    case 'oilskins':
      for(const h of m.hems)register(ctx,f,'drips',...h)
      break
    case 'parlour':{
      const [x,y,z,w,h]=m.screen
      register(ctx,f,'screens',x,y,z)
      for(const [u,v,p,q] of [[.123,0,0,.144],[0,.144,0,.856],[0,.856,.123,1]]){
        const uv=[[u,v],[1-u,v],[1-p,q],[p,q]]
        const points=uv.map(([a,b])=>[x+(a-.5)*w,y+(b-.5)*h,z+.008])
        f.rect(...points,C.ink,44,[0,0,1],uv.map(([a,b])=>[255*a,255*b,0]))
      }
      break
    }
  }
}
function booth(ctx,f){
  // The Scale Row kiosk has an open front and two narrow glazed sides.
  ctx.hull(f,0,-.386,1.121,.283,2.304)
  for(const s of [-1,1])ctx.hull(f,s*.503,0,.091,1.054,2.241)
  ctx.hull(f,0,0,1.203,1.187,.291,2.091)
  const entry=register(ctx,f,'mounts',-.197,1.439,-.133)
  const call=register(ctx,f,'phones',0,1.66,.167)
  const pilot=register(ctx,f,'pilots',.056,1.707,-.171)
  ;(ctx.phones??=[])[1]=[entry,call,pilot]
}
function complete(ctx){
  const {rows,key}=ctx
  const count=key==='K'?3:2
  assert.equal(ctx.phones.length,count)
  rows.phones=ctx.phones.map(([entry,call])=>call)
  rows.mounts=ctx.phones.map(([entry])=>entry)
  // The final (rotary) receiver has no pilot. Index by line, not plot order.
  rows.pilots=ctx.phones.slice(0,-1).map(([, ,pilot])=>{assert.ok(pilot);return pilot})
  assert.equal(rows.pilots.length,count-1)
  assert.equal(rows.breakers.length,2)
  assert.equal(rows.lifts.length,1)
  if(key==='S'){
    assert.equal(rows.drips.length,3)
    assert.equal(rows.screens.length,1)
  }
  for(const [p,v] of [...rows.phones,...rows.breakers])
    assert.ok(ctx.clear(500-p[1]-v[1]*1.33,275+p[0]+v[0]*1.33,.389),'Receiver approach '+[p,v])
  const [x,z,,d]=rows.rooms[0]
  const a=500-z+d/2-3.42,b=x+275
  ctx.mesh.begin(0,'vigil')
  const {relief}=require('../facades.cjs')
  // The wax ring, the seven flares and the simulation share this centre.
  relief(ctx.mesh.tri,'wax-circle',a,.038,b)
}
module.exports={live,booth,complete}
