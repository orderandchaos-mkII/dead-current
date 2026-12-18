// Sidings use the gauge and top-of-rail height of the through line.
// Quay staging uses the same survey for wet ground, footfall and the
// timber deck. No solid object is placed on an unverified stretch of water.
'use strict'
const assert=require('node:assert/strict')
const {C,convert}=require('./mesh.cjs')
const {install}=require('./catalogue.cjs')
const {chain}=require('./series.cjs')
const pi=Math.PI
const landings={
  K:[['Slip 2',813,406,180,1],['Slip 3',820,393,0,2],['Ice wharf',141,140,-90,1]],
  S:[['Timber jetty',603,141,-90,2],['Tide parish',194,458,90,2],['Salt berth',767,441,180,2]]
}
function deck(ctx,wet,mask){
  ctx.piers=[]
  for(const [name,x,z,heading,n] of landings[ctx.key]){
    const theta=heading*pi/180
    const f=ctx.mesh.frame(x,z,theta)
    const length=n*4.82
    let shore=false,water=false
    for(let j=0;j<length;j++)for(const v of [-.5,.5]){
      const [a,,b]=f.pt(j+.5,0,v)
      const i=Math.floor(a)+Math.floor(b)*1000
      if(j===0&&!wet[i])shore=true
      if(wet[i]&&!mask[i])water=true
      if(mask[i])throw Error('Landing crosses an existing deck at '+name)
      mask[i]=5
    }
    assert.ok(shore&&water,'Check landfall at '+name)
    ctx.piers.push({name,x,z,theta,f,length,n})
    const [a,,b]=f.pt(length-.654,0,0)
    ctx.rows.pathSegments.push([...convert(x,z),...convert(a,b),1.029,3])
  }
}
function track(f,id){
  const dock=id==='quay-spur'
  const gap=dock?5.9:6.83
  const points=[]
  // Use a continuous tangent at each end of the turnout. The return
  // touches the existing line before splitting into the freight yard.
  const start=dock?-32.5:-30.75
  const end=dock?-11.5:-8.75
  for(let i=0;i<=32;i++){
    const t=i/32
    points.push([start+(end-start)*t,gap*(1-t*t*(3-2*t))])
  }
  points.push([dock?13.31:10.32,0])
  return points.map(([x,z])=>{
    const [u,,v]=f.pt(x,0,z)
    return {x:u,y:v,offset:gap-z}
  })
}
function grade(ctx,band,clearAround){
  ctx.spurs=[]
  for(const {id,x,z,theta} of ctx.pads){
    if(!id.endsWith('-spur'))continue
    const pts=track(ctx.mesh.frame(x,z,theta),id)
    ctx.spurs.push({id,pts})
    const lead=pts[0]
    const rail=ctx.corridors.find(l=>l.id===(id==='quay-spur'?20:183))
    const [s,h]=rail.toLocal(lead)
    assert.ok(s>0&&s<rail.length&&Math.abs(h)<.004,'Shunting lead off the running line')
    for(let i=1;i<pts.length;i++){
      const p=pts[i-1],q=pts[i]
      band(p,q,10,(j,t)=>clearAround(j,(t-4.03)/5.87))
      if(i%4===0||i===pts.length-1){
        const a=pts[i-(i%4||4)]
        ctx.rows.pathSegments.push([...convert(a.x,a.y),...convert(q.x,q.y),1.41,4])
      }
    }
  }
}
function siding(ctx,f,id){
  const dock=id==='quay-spur'
  const pts=ctx.spurs.find(l=>l.id===id).pts
  let next=.164
  for(let i=1;i<pts.length;i++){
    const a=pts[i-1],b=pts[i],len=Math.hypot(a.x-b.x,a.y-b.y)
    const g=ctx.mesh.frame(a.x,a.y,Math.atan2(b.y-a.y,b.x-a.x))
    ctx.claim(g.local(len*.5,0),len,2.86)
    for(;next<len;next+=.864){
      const gap=a.offset+(b.offset-a.offset)*next/len
      const [x,,z]=g.pt(next,0,0)
      if(gap<.44||ctx.tarmac(x,z)===1)continue
      const w=Math.min(2.73,gap)
      g.box(next,0,(w-2.73)/2,.215,.046,w,C.wood,3)
    }
    next-=len
    for(const s of [-1,1]){
      const r=len+.018
      g.box(len*.5,.002,s*.81,r,.052,.116,C.tar,13)
      g.box(len*.5,.054,s*.81,r,.044,.071,C.smoke,13)
    }
  }
  const engine=dock?'shunter':'boxcar'
  install(ctx,f.local(dock?4.615:-.838,0,-pi/2,.099),engine)
  if(dock)install(ctx,f.local(-6.196,0,-pi/2,.099),'boxcar')
  install(ctx,f.local(dock?11.81:8.566,0,pi/2,.096),'rail-stop')
}
const K=[
  ['trawler',804.1,406,-6],['trawler',833.6,394,178],['dinghy',824.8,390,-99],
  ['channel-light',833,425],['pile',829,399],['pile',827,383],['channel-light',805,422],['pile',808,402],
  ['dinghy',733.9,103,-6],['channel-light',731,85],['pile',733,101],['dinghy',133,132,3],['pile',144,131],
  ['pile',488,330],['channel-light',501,301],['pile',464,418],['channel-light',484,363],['pile',489,184],['channel-light',457,448]
],S=[
  ['trawler',603,127,-89],['dinghy',606,134,24],['pile',597,131],['channel-light',581,126],
  ['trawler',753.4,446,-5],['pile',757,448],['channel-light',748,454],['dinghy',777,451,-91],
  ['dinghy',193,469.6,87],['channel-light',182,469],['dinghy',197,464,11],['pile',190,468],
  ['dinghy',366,364,91],['pile',373,372],['channel-light',389,370],
  ['channel-light',399,340],['pile',368,408],['channel-light',626,307],['dinghy',610,311,167],
  ['trawler',727,343,-91],['channel-light',738,338],['pile',736,342],['channel-light',667,323],['pile',793,340],
  ['dinghy',591,369,5],['pile',618,196]
]

function waterfront(ctx){
  const {mesh}=ctx
  const marks=ctx.moorings=[]
  for(const {name,x,z,f,n,length} of ctx.piers){
    mesh.begin(0,'landings')
    ctx.claim(f.local(length*.5,0),length+1.2,3.3)
    chain(ctx,f,Array(n).fill('landing'),'right','left')
    // One cleat at the outside corner. Leave room to pass along the centre.
    install(ctx,f.local(length-.854,.707,0,.062),'bitt')
    for(let s=0;s<length-.85;s+=.23){
      const [u,,v]=f.pt(s,0,0)
      assert.ok(!ctx.tarmac(u,v)&&ctx.clear(u,v,.386)&&ctx.height(u,v)<.038,'Blocked landing at '+[name,s,u,v,ctx.height(u,v)])
    }
    for(const side of [-1,1]){
      f.pipe([length-.087,-.47,side*1.131],[length-.087,.49,side*1.131],.127,C.iron,13,8,.129,true)
      f.pipe([length-.087,.451,side*1.131],[length-.087,.536,side*1.131],.14,C.cream,13,8,.14,true)
      ctx.hull(f,length-.087,side*1.131,.25,.25,.52)
    }
  }
  for(const [id,x,z,a=0] of ctx.key==='K'?K:S){
    const f=mesh.frame(x,z,a*pi/180)
    const [w,d]=({trawler:[5.5,13.68],dinghy:[1.83,3.95],pile:[1.81,1.81],'channel-light':[1.55,1.55]})[id]
    // Test keel, both ends and both rails against the actual wet mask.
    for(let i=0;i<=Math.ceil(w*3);i++)for(let j=0;j<=Math.ceil(d*3);j++){
      const [u,,v]=f.pt(w*(i/Math.ceil(w*3)-.5),0,d*(j/Math.ceil(d*3)-.5))
      assert.ok(ctx.deep(u,v)&&ctx.height(u,v)<.02,'Check the waterline at '+[id,x,z])
    }
    mesh.begin(0,'moorings')
    marks.push([id,x,z,w,d,f.theta])
    const paint=x<730?{tide:C.rust,marine:C.iron,cab:C.moss}:z<400?{tide:C.leaf,marine:C.moss}:{}
    install(ctx,f,id,id==='trawler'?{paint}:{})
  }
}
module.exports={deck,grade,siding,waterfront}
