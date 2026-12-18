// Roads, service paths, rail and water follow the authored graph. Keep
// cover inside its surveyed radius. A bridge must not seal a side path.
'use strict'
const {C,tint,convert}=require('./mesh.cjs')
const PI=Math.PI
function streets(ctx){
  const {mesh,g,d,b,rows,hull,lanes,water}=ctx
  for(const {x,y,w,h} of d.aprons){
    mesh.begin(0,'quays')
    const f=mesh.frame(x,y),s=x>800?1:-1
    f.box(0,-.6,0,w,.616,h,C.smoke,3)
    f.box(s*(w/2-.15),.03,0,.3,.09,h,C.iron,3)
    for(let i=1;i<h;i+=3){
      f.box(s*(w/2-.14),.117,i-h/2,.23,.015,.75,C.gold)
      f.box(s*(w/2+.07),-.51,i-h/2,.19,.6,.54,C.ink)
    }
  }
  let serial=-1
  for(const lane of ctx.corridors){
    if(serial!==lane.id){mesh.begin(0,'roads');serial=lane.id}
    require('./paving.cjs').pavement(ctx,lane)
    if(lane.deck||lane.type==='board'&&g.edges[lane.id].gate!=null)
      require('./spans.cjs').crossing(ctx,lane)
  }
  for(const e of g.edges.filter(e=>e.deck)){
    const arms=ctx.corridors.filter(l=>l.id===e.id)
    const l=arms[Math.floor(arms.length/2)]
    const p=l.at(l.length*.5)
    rows.crossings[e.gate]=convert(p.x,p.y)
    rows.crossingWidths[e.gate]=l.w
    const f=mesh.frame(p.x,p.y,l.theta)
    mesh.begin(0,'alarm posts')
    for(const side of [-1,1]){
      const v=side*(l.w/2+.086)
      rows.crossingPosts[2*e.gate+(side>0?1:0)]=ctx.world(f,0,v)
      f.box(0,-.21,v,.127,2.936,.165,C.iron)
      f.box(0,2.642,v,.292,.092,.29,C.ink)
      f.box(0,2.49,v,.166,.077,.196,C.rust,13)
      f.box(0,.16,v,.171,.66,.18,C.tar)
      hull(f,0,v,.144,.17,2.712)
    }
  }
  require('./boundaries.cjs').boundaries(ctx)
  for(const [i,e] of d.exits.entries()){
    const f=mesh.frame(e.x,e.y,e.apron[1]>e.y?0:PI).local(0,-1.28)
    mesh.begin(0,'extracts')
    const col=[C.iron,C.wood,C.blue,C.rust][i]
    for(const s of [-1,1]){
      f.box(s*2.24,0,0,.38,3.78,.39,col,3)
      hull(f,s*2.24,0,.38,.39,3.78)
      for(const y of [.24,1.08,1.99,2.86])f.box(s*2.24,y,0,.4,.24,.42,C.chalk,3)
    }
    f.box(0,3.65,0,4.97,.32,.35,C.tar)
    f.box(0,3.21,.084,2.62,.66,.29,col,3)
    f.box(0,3.43,.263,2.42,.12,.035,C.mint,1)
    if(i===0&&ctx.key==='K'){
      for(const sign of [-1,1])f.box(sign*.85,.03,0,.1,.13,7.14,C.smoke,3)
      f.pipe([-2.3,1,.33],[-.4,2.45,.33],.091,C.rust)
    }else if(i===1&&ctx.key==='S'){
      for(let j=0;j<4;j++)for(const s of [-1,1]){
        f.box(s*1.98,.02,1.5*j,.18,1.31,.18,C.wood,3)
        f.box(s*1.98,1.33,1.5*j,.32,.37,.32,C.gold,1)
      }
    }else if((i===3)===(ctx.key==='S')&&i>=2){
      for(let j=-6;j<7;j++)f.box(0,.014,j*.42,3.76,.054,.39,C.wood,3)
      f.pipe([-2.29,3.66,0],[-2.29,8,0],.09,C.iron)
      f.rect([-2.23,8,.07],[1.9,5,.07],[2.11,4.27,.07],[-2.23,4.27,.07],C.gold,13,[0,0,1])
    }else for(const s of [-1,1]){
      const door=f.local(s*2.2,.12,s*.92)
      for(const y of [.33,.98,1.73])door.box(-s*.81,y,0,1.64,.23,.16,col,3)
    }
    const [x,h,z]=f.pt(1.9,2.78,.43)
    rows.exits.push([...convert(e.x,e.y),z-275,h,500-x,ctx.quote(e.name)])
    ctx.lamp(f,0,.85,3.1,2)
  }
}
module.exports={streets}
