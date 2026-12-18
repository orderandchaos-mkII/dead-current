// Structural details follow each bend of a surveyed crossing. +u is
// along the span, +v is to the right. Keep the deck's full width clear.
'use strict'
const {C,unit,sub,cross,tint}=require('./mesh.cjs')
const {install}=require('./catalogue.cjs')
const {sample}=require('./cable-clearance.cjs')
const PI=Math.PI
function beam(f,a,b,w,d,paint,mat=13){
  const u=unit(sub(b,a)),v=unit(cross(u,Math.abs(u[2])<.9?[0,0,1]:[1,0,0])),n=cross(u,v)
  const at=(p,i,j)=>p.map((k,axis)=>k+i*v[axis]*w*.5+j*n[axis]*d*.5)
  const ring=p=>[at(p,-1,-1),at(p,-1,1),at(p,1,1),at(p,1,-1)]
  const A=ring(a),B=ring(b)
  for(let i=0;i<4;i++){
    const j=(i+1)%4
    f.rect(A[i],B[i],B[j],A[j],tint(paint,i===3?.7:1),mat)
  }
  f.rect(...A,paint,mat)
  f.rect(...B.reverse(),paint,mat)
}
function wire(f,a,b,sag,r,paint=C.tar,steps=6){
  let prev=a
  for(let i=1;i<=steps;i++){
    const next=sample(a,b,sag,i/steps)
    f.pipe(prev,next,r,paint,13,4)
    prev=next
  }
}
function lamp(ctx,f,u,v,y,tone=2,span=1.11){
  f.box(u,y-.11,v,.47,.151,span+.19,C.tar,13)
  f.box(u,y-.185,v,.381,.08,span,[C.blue,C.rose,C.mint,C.gold][tone],1)
  for(const s of [-1,1])f.box(u,y-.201,v+s*span*.356,.435,.103,.048,C.iron)
  ctx.lamp(f,u,v,y-.29,tone)
}
function weighbridge(ctx,f,len,w){
  const h=4.97,width=w*.5+.317
  for(const sign of [-1,1]){
    const x=(len/2-5.74)*sign
    const z=width*sign
    for(const side of [-1,1]){
      const v=width*side
      const head=[x,h,v*.85]
      beam(f,[x,-.24,v],head,.374,.427,C.cream)
      beam(f,[x,.13,v],[x-sign*4.5,3.43,v],.26,.36,C.rust)
      beam(f,[x,.05,v],[x,1.212,v*.969],.42,.489,C.rust)
      beam(f,[x,h,v*.668],[x,h,v*.88],.503,.48,C.rust)
      for(let i=0;i<3;i++)for(const y of [-.121,.121]){
        const a=[x+sign*.236,h+y,v*(.698+i*.071)]
        f.pipe(a,[a[0]+sign*.042,a[1],a[2]],.046,C.tar,13,6,.042,true)
      }
      ctx.hull(f,x,v,.384,.471,h)
    }
    f.box(x,h-.197,0,.397,.39,width*1.706,C.cream,13)
    ctx.hull(f,x,0,.389,width*1.642,.39,h-.197)
    lamp(ctx,f,x,0,h-.185)
    // The raised arm sits upstream of the lintel, above walking height
    // before it reaches either running lane.
    const motor=f.local(x+.926*sign,z-.364*sign,sign===1?PI:0)
    motor.box(0,.056,.52,.589,1.28,.641,C.rust,13)
    motor.box(0,.091,.56,.578,1.183,.62,C.chalk,13)
    motor.box(0,.026,.52,.72,.163,.72,C.iron)
    for(let n=0;n<4;n++)motor.box(-.294,.61+n*.078,.53,.05,.028,.326,C.ink)
    ctx.hull(motor,0,.5,.617,.663,1.361)
    const point=t=>[0,1.352+4.48*t,.52+3.18*t]
    for(let i=0;i<9;i++)beam(motor,point(i/9),point((i+1)/9),.12,.271,i%2?C.chalk:C.rose)
    motor.pipe([-.232,1.35,.52],[.23,1.35,.52],.181,C.iron,13,8,.16,true)
    for(const side of [-1,1]){
      const v=1.412*side
      f.box(x,.083,v,3.033,.045,2.459,C.tar,13)
      f.box(x,.127,v,2.898,.023,2.326,C.iron,72)
      for(const l of [-1,1])for(const j of [-1,1])
        f.box(x+1.336*l,.148,v+1.067*j,.068,.021,.08,C.smoke)
      for(let j=0;j<16;j++){
        const a=x-3.88+j*.498
        f.rect([a,.092,side*2.76],[a+.182,.092,side*3.16],[a+.474,.092,side*3.16],
          [a+.282,.092,side*2.76],j%4?C.gold:C.rust,13,[0,1,0])
      }
    }
    for(const offset of [-1,1])install(ctx,f.local((len*.5-9.74)*offset,z,sign>0?PI:0,.057),'swan-lamp',{height:.826})
    const W=len-20.48,N=10
    f.box(0,3.318,z,W+.19,.27,.327,C.cream,13)
    f.box(0,.169,z,W,.24,.412,C.iron,13)
    for(let j=0;j<N;j++){
      const u0=W*(j/N-.5),u1=u0+W/N
      beam(f,[u0,j%2?3.4:.247,z],[u1,j%2?.247:3.4,z],.338,.289,C.rust)
    }
    ctx.hull(f,0,z,W,.33,.28,3.31)
  }
}

function rails(ctx,f,l,gate){
  const len=l.length,wood=l.type==='board',L=len/2
  const tone=ctx.key==='S'?C.wood:C.rust
  const low=!l.deck||gate===4&&ctx.key==='S'
  for(const side of [-1,1]){
    const v=(l.w*.5+.086)*side
    const drop=low&&side<0
    let a=-L+l.head*v,b=L-l.tail*v
    if(l.type==='board'){
      if(!l.planks.length)continue
      const x=l.planks[0][0],y=l.planks.at(-1)[1]
      if(x>0)a=x-L
      if(y<len)b=y-L
    }
    if(l.first)a+=.62
    if(l.last)b-=.62
    if(b<a+.36)continue
    const n=Math.ceil((b-a)/(wood?3.41:3.96)),lift=drop?.26:1.12
    for(let j=l.first?0:1;j<=n;j++){
      const x=a+j*(b-a)/n
      const H=drop?.37:lift+.077
      f.box(x,-.37,v,.146,H+.37,.146,wood?C.wood:C.tar,13)
      if(j%2===0)f.box(x,.104,v,.197,.22,.178,C.iron,13)
      if(j===0||j===n&&l.last){
        f.box(x,H-.151,v,.168,.104,.179,C.chalk,13)
        if(j===0?l.first:l.last)f.box(x,H,v,.14,.116,.14,l.deck?C.gold:C.chalk,l.deck?1:3)
      }
      if(!drop&&wood&&j>0)
        wire(f,[a+(j-1)*(b-a)/n,.73,v],[x,.73,v],.218,.027,C.tar,4)
    }
    // Raised kickboards belong to the rail. Subdivide the collision
    // with the same mitres as the deck at changes of direction.
    f.box((a+b)/2,.07,v,b-a,.16,.146,C.tar,3)
    f.box((a+b)/2,lift-.062,v,b-a,.111,.138,!wood&&gate===3?C.gold:tone,13)
    if(!drop&&!wood)f.box((a+b)/2,.52,v,b-a,.053,.081,C.iron)
    ctx.hull(f,(a+b)*.5,v,b-a,.144,lift+.057)
  }
}
function culvert(ctx,f,len,w){
  const r=w*.5,span=len-.32
  for(let i=0;i<=5;i++){
    const x=(i/5-.5)*(span-.4)
    for(let j=0;j<8;j++){
      const pt=(q,rad)=>[x,1.04+Math.sin(q*PI/8)*rad,Math.cos(q*PI/8)*rad]
      beam(f,pt(j,r+.07),pt(j+1,r+.07),.204,.24,i===0||i===5?C.rust:C.smoke)
      const a=pt(j,r+.185),b=pt(j+1,r+.185)
      if(i<5)f.rect(a,[x+(span-.4)*.2,a[1],a[2]],[x+(span-.4)*.2,b[1],b[2]],b,
        j%2?C.iron:C.smoke,3,[0,-Math.sin((j+.5)*PI/8),-Math.cos((j+.5)*PI/8)])
    }
  }
  for(const s of [-1,1]){
    f.box(0,-.164,s*(r+.183),span,1.21,.239,C.smoke,3)
    f.pipe([-span/2,1.624,s*(r-.163)],[span/2,1.624,s*(r-.163)],.076,C.iron,13)
  }
  ctx.hull(f,0,0,span,w+.081,.222,r+.985)
  lamp(ctx,f,-1.98,0,r+.916,2,.671)
  if(len>11)for(let i=0;i<9;i++)f.box(len*.23+i*.143,.053,0,.089,.031,w-.24,C.tar)
}
function conveyor(ctx,f,len,w,glass){
  const r=w*.5+.16,Y=glass?2.81:4.11
  const n=Math.ceil((len-1)/3.64),step=(len-1)/n
  for(const sign of [-1,1]){
    const v=sign*r
    for(const y of [Y-.31,Y+.47])f.box(0,y,v,len,.172,.243,C.rust,13)
    for(let j=0;j<=n;j++){
      const x=-len/2+.5+j*step
      f.box(x,-.26,v,.18,Y+.88,.189,C.iron,13)
      if(j===n)break
      beam(f,[x,Y+(j%2?.56:-.21),v],[x+step,Y+(j%2?-.21:.56),v],.162,.132,C.smoke)
      if(glass){
        const start=j*2>=n
        if(start===(sign===1)||j%4===1){
          const top=j%3===2?1.71:Y-.34
          f.box(x+step*.5,.052,v,step-.113,top-.046,.138,j%3===2?C.iron:C.glass,13)
          f.box(x+step*.5,top-.435,v,step-.193,.108,.167,j%3?C.smoke:C.mint,j%3?13:1)
          ctx.hull(f,x+step*.5,v,step,.143,top)
        }
      }
    }
  }
  f.box(0,Y-.2,0,len+.062,.191,w+.29,C.tar,3)
  f.box(0,Y+.55,0,len+.291,.172,w+.63,C.iron,3)
  ctx.hull(f,0,0,len,w+.35,.876,Y-.209)
  for(let x=3;x<len;x+=9)lamp(ctx,f,x-len/2,0,Y-.2,glass?2:3,.961)
}
function carriage(ctx,f,len,w){
  // Two stranded goods wagons. One wheelset hangs over the abutment.
  for(const sign of [-1,1]){
    const car=f.local(sign*6.03,sign*(w*.5+1.481),sign===1?PI:0)
    car.box(0,-.25,0,11.74,.436,2.81,C.tar,13)
    car.box(0,.24,0,10.9,.386,2.59,C.iron,13)
    car.box(0,.64,0,10.87,2.757,2.409,sign===1?C.rust:C.moss,3)
    car.box(0,3.4,0,11.078,.187,2.581,C.iron,13)
    for(const x of [-4.18,-3.29,3.29,4.18])car.pipe([x,.282,1.24],[x,.282,1.338],.298,C.ink,13,9,.298,true)
    for(const v of [-1,1])for(let j=-5;j<=5;j++){
      car.box(j*1.057,.65,v*1.227,.055,2.673,.093,C.iron)
      if(Math.abs(j)===4)car.box(j*1.057,.678,v*1.28,.607,.087,.025,C.gold)
    }
    car.box(0,.66,1.266,2.247,2.612,.104,C.tar,13)
    car.box(1.527,.684,1.33,2.18,2.583,.093,C.iron,3)
    for(const i of [-1,1])beam(car,[1.53+i,.72,1.411],[1.53-i,3.201,1.411],.082,.064,C.rust)
    ctx.hull(car,0,0,11.13,2.63,3.543)
  }
}
function siphon(ctx,f,len,w){
  const r=w/2+.48
  for(const s of [-1,1]){
    const v=r*s
    f.pipe([-len*.499,1.54,v],[len*.499,1.54,v],.493,C.iron,13,12,.493,true)
    f.pipe([-len*.499,2.23,v],[len*.499,2.23,v],.128,C.rust,13,8,.128,true)
    ctx.hull(f,0,v,len,.993,1.02,1.032)
    const n=Math.ceil(len/4)
    for(let j=0;j<=n;j++){
      const x=(j/n-.5)*(len-.6)
      f.pipe([x-.093,1.54,v],[x+.093,1.54,v],.598,j%3?C.rust:C.gold,13,12,.598,true)
      f.box(x,-.26,v,.367,1.493,.73,C.iron)
    }
  }
  for(const s of [-1,1]){
    const x=len*.376*s
    f.pipe([x,1.58,-r],[x,3.76,-r],.368,C.rust,13,10)
    f.pipe([x,1.58,r],[x,3.76,r],.368,C.rust,13,10)
    f.pipe([x,3.76,-r-.163],[x,3.76,r+.163],.374,C.rust,13,10,.374,true)
    ctx.hull(f,x,0,.68,w,.71,3.39)
    lamp(ctx,f,x,0,3.37,3)
  }
}

function charcoal(ctx,f,len,w,first){
  const x=len*.167*(first?-1:1),v=(w/2+2.63)*(first?1:-1)
  const kiln=f.local(x,v,first?PI:0)
  kiln.pipe([0,-.27,0],[0,1.63,0],2.22,C.tar,3,12,2.184,true)
  kiln.pipe([0,1.64,0],[0,2.599,0],2.192,C.iron,3,12,.859,true)
  kiln.pipe([0,2.6,0],[0,3.21,0],.462,C.tar,3,8,.419,true)
  for(const y of [.31,1.482])kiln.pipe([0,y,0],[0,y+.128,0],2.24,C.rust,13,12,2.24,true)
  kiln.box(0,.082,2.122,1.377,1.38,.352,C.ink)
  for(let j=0;j<6;j++)kiln.box(-.545+j*.211,.177,2.304,.094,.917,.036,j%2?C.rust:C.gold,j%2?3:1)
  ctx.hull(kiln,0,0,3.86,4.17,2.32)
  ctx.lamp(kiln,0,2.526,.72,3)
}
function logs(ctx,f,len,w){
  for(const sign of [-1,1]){
    const z=sign*(w/2+1.173)
    const length=Math.min(9.8,len*.73)
    const h=sign===1?3:1
    for(let j=0;j<h;j++)for(let k=0;k<h-j;k++){
      const y=j*.596+.19,v=z+(k-(h-j-1)*.5)*.652
      const r=length/2-.338*((k+j)%3)
      f.pipe([-r,y,v],[r,y,v],.319,C.wood,3,8,.323,true)
      for(const s of [-1,1])f.pipe([s*r,y,v],[s*(r+.036),y,v],.273,C.clay,13,8,.267,true)
    }
    ctx.hull(f,0,z,length,h*.657,h*.565)
    for(const s of [-1,1]){
      const x=s*length*.33
      for(const y of [-1,1])f.box(x,-.193,z+y*h*.317,.128,h*.62,.13,C.iron)
      beam(f,[x,h*.625,z],[x,.39,z+h*.344],.102,.087,C.tar)
      beam(f,[x,h*.625,z],[x,.39,z-h*.344],.102,.087,C.tar)
    }
  }
}
function intake(ctx,f,len,w){
  const r=w/2+1.845
  for(const sign of [-1,1]){
    const x=sign*len*.221
    const pump=f.local(x,r*sign,sign>0?PI:0)
    pump.box(0,-.22,0,4.93,.787,3.274,C.smoke,3)
    pump.pipe([0,.566,0],[0,3.78,0],1.212,C.moss,3,12,1.212,true)
    pump.pipe([0,3.717,0],[0,4.236,0],1.247,C.iron,3,12,.683,true)
    pump.pipe([0,4.234,0],[0,4.539,0],.68,C.rust,13,12,.61,true)
    for(const y of [1,3.45])pump.pipe([0,y,0],[0,y+.112,0],1.253,C.gold,13,12,1.266,true)
    for(let j=0;j<7;j++)pump.box(-.694+j*.227,1.63,1.119,.117,1.172,.216,C.iron)
    pump.pipe([0,2.46,0],[3.62,2.46,0],.494,C.iron,13,10,.494,true)
    pump.pipe([3.62,2.595,0],[3.62,-.32,0],.492,C.iron,13,10)
    ctx.hull(pump,0,0,4.913,3.24,.578)
    ctx.hull(pump,0,0,2.341,2.38,4.525)
    ctx.hull(pump,3.62,0,.947,.947,2.831)
    lamp(ctx,pump,0,1.329,3.366,3,.614)
  }
}
function bell(ctx,f,len,w){
  const span=len-.98
  for(const s of [-1,1]){
    const v=s*(w*.5+.259)
    for(const end of [-1,1]){
      const x=span*.5*end
      f.box(x,-.26,v,.322,5.61,.358,C.wood,3)
      for(const y of [2.78,4.56,5.16])f.box(x,y,v,.363,.135,.39,C.iron)
    }
    wire(f,[-span/2,4.78,v],[span/2,4.78,v],1.739,.047,C.ink,10)
    for(let i=1;i<7;i++){
      const u=span*(i/7-.5),y=4.78-i/7*(1-i/7)*6.956
      f.pipe([u,y,v],[u,.853,v],.034,C.iron)
      if(i%3===0){
        f.pipe([u,2.03,v],[u,1.59,v],.095,C.gold,13,8,.294,true)
        f.pipe([u,1.59,v],[u,1.52,v],.34,C.rust,13,8,.353,true)
      }
    }
  }
}
function sunken(ctx,f,len,w){
  const bus=f.local(0,-w*.5-1.714,.067)
  bus.box(0,-.568,0,9.18,1.552,2.394,C.iron,3)
  bus.box(0,.238,0,9.237,.531,2.431,C.clay,13)
  bus.box(0,.747,0,9.259,.096,2.453,C.cream)
  bus.box(0,2.136,0,9.23,.248,2.458,C.smoke,3)
  bus.box(-.57,2.357,0,4.32,.231,1.62,C.tar,3)
  for(const s of [-1,1]){
    for(let j=-4;j<=4;j++){
      bus.box(j*1.133,.961,s*1.106,.087,1.196,.142,C.chalk,13)
      if((j+2*s)%3===1)bus.box((j-.5)*1.133,.945,s*1.107,1.072,1.214,.083,C.glass)
      if(Math.abs(j)<4&&j!==2)bus.box(j*1.13,.773,s*.723,.184,.625,.594,C.tar)
    }
    bus.box(4.612,.406,s*.79,.064,.212,.376,C.gold)
    bus.box(-4.625,.281,s*.86,.061,.327,.235,C.rose)
    bus.pipe([3.91,1.778,s*1.109],[4.344,1.863,s*1.58],.03,C.iron)
    bus.box(4.343,1.671,s*1.58,.09,.354,.217,C.ink)
  }
  bus.box(4.635,.966,0,.061,1.168,.07,C.iron)
  bus.box(4.651,1.877,0,.052,.281,1.672,C.tar)
  bus.box(4.685,1.951,0,.044,.135,.992,C.gold,1)
  ctx.hull(bus,0,0,9.196,2.409,.951)
  ctx.hull(bus,0,0,9.22,2.457,.24,2.139)
}
function stakes(ctx,f,len,w){
  for(const s of [-1,1]){
    const n=Math.ceil((len-1.78)/2.55)
    for(let i=0;i<n;i++){
      const x=(i/n-.5)*(len-1.78),a=2.04+.57*Math.cos(i*1.52)
      const z=s*(w*.5+.263)
      const end=[x+.092*Math.cos(i*3),a,z+s*.163]
      f.pipe([x,-.37,z],end,.11,C.wood,3,6,.098,true)
      f.pipe([end[0],a-.359,end[2]-s*.023],end,.113,C.cream,13,6,.108,true)
      if(i%3===0)f.pipe(end,[end[0],a+.102,end[2]],.088,C.mint,1,6,.081,true)
    }
  }
}
function crossing(ctx,l){
  const {deck,a,theta,length,w,id}=l
  const gate=ctx.g.edges[id].gate
  if(gate==null)return
  const mid=l.at(length*.5),f=ctx.mesh.frame(mid.x,mid.y,theta)
  rails(ctx,f,l,gate)
  if(!deck)return
  if(ctx.key==='K'){
    if(gate===0)culvert(ctx,f,length,w)
    if(gate===1||gate===5)conveyor(ctx,f,length,w,gate===1)
    if(gate===2)carriage(ctx,f,length,w)
    if(gate===3)weighbridge(ctx,f,length,w)
    if(gate===4)siphon(ctx,f,length,w)
  }else{
    if(gate===0&&(l.first||l.last))charcoal(ctx,f,length,w,l.first)
    if(gate===1&&l.first)logs(ctx,f,length,w)
    if(gate===2)intake(ctx,f,length,w)
    if(gate===3)bell(ctx,f,length,w)
    if(gate===4&&!l.first&&!l.last)sunken(ctx,f,length,w)
    if(gate===5)stakes(ctx,f,length,w)
  }
}
module.exports={beam,wire,lamp,crossing}
