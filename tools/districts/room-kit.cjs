// All dimensions are metres in the doorway frame. The first 1/64 m above
// the finished floor is reserved for paint. Props sit on the floor itself.
'use strict'
const {C,tint}=require('./mesh.cjs')
const {beam,wire}=require('./spans.cjs')
const {slate,brine,zinc,oxide}=require('./elevations.cjs')
const {mesh}=require('../prop-kit.cjs')
const {ballast}=require('./acoustics.cjs')
const PI=Math.PI,TAU=2*PI,floor=2/64,paint=3/64
const gels=[C.blue,C.rose,C.mint,C.gold]
const pair=[-1,1],ochre=[.68,.43,.215],red=[.724,.103,.186]
const bounds=new Map()
function extents(id){
  if(bounds.has(id))return bounds.get(id)
  const vertices=mesh(id).flatMap(face=>face.points)
  const extent=i=>Math.max(...vertices.map(p=>p[i]))-Math.min(...vertices.map(p=>p[i]))
  const dims=[extent(0),extent(2),extent(1)]
  bounds.set(id,dims)
  return dims
}
function flat(f,x,z,w,d,c,y=paint,mat=0){
  const l=x-w*.5,r=x+w*.5,n=z-d*.5,s=z+d*.5
  f.rect([l,y,n],[r,y,n],[r,y,s],[l,y,s],c,mat,[0,1,0])
}
function panel(f,x,y,z,w,h,c,mat=0){
  const l=x-w*.5,r=x+w*.5
  f.rect([l,y,z],[r,y,z],[r,y+h,z],[l,y+h,z],c,mat,[0,0,1])
}
function dial(f,x,y,z,r,c,mat=13,n=12){
  const b=[x,y,z]
  const at=j=>[x+Math.cos(TAU*j/n)*r,y+Math.sin(TAU*j/n)*r,z]
  for(let j=0;j<n;j+=2)f.rect(b,at(j),at(j+1),at(j+2),c,mat,[0,0,1])
}
function hoop(f,x,y,z,r,band,c,n=16,mat=13){
  const at=(j,a)=>[x+Math.cos(TAU*j/n)*a,y+Math.sin(TAU*j/n)*a,z]
  for(let j=0;j<n;j++)
    f.rect(at(j,r-band),at(j,r),at(j+1,r),at(j+1,r-band),typeof c==='function'?c(j):c,mat,[0,0,1])
}
// The live lodge set is a gameplay surface. These quieter generators
// drive only the unconnected monochrome tubes and analogue scopes.
function monitor(f,type,x,y,z,k=1,turn=0){
  const a=f.local(x,z,-turn,y)
  a.prop(type,0,0,0,k)
  const scope=type==='terminal'
  const X=(scope?0:-.067)*k,Y=(scope?.493:.343)*k,Z=(scope?.242:.368)*k
  const w=(scope?.491:.44)*k,h=(scope?.262:.378)*k
  for(let i=-4;i<=4;i++){
    const t=i*.108,b=Math.abs(i)===4?.791:Math.abs(i)===3?.931:1
    panel(a,X,Y+(t-.05)*h,Z,w*b,h*.103,tint(C.mint,scope?.171:i===2?.937:.472+.058*(i%3)),1)
  }
  if(scope){
    for(let i=0;i<10;i++){
      const at=j=>[X+w*(j/11-.44),Y+h*.314*Math.sin(j*1.8),Z+.028]
      a.pipe(at(i),at(i+1),.011*k,C.lime,1,4)
    }
  }else for(let i=0;i<8;i++)
    panel(a,X+Math.sin(i*3.72)*w*.261,Y+(i-4)*h*.087,Z+.025,w*(.133+.089*(i%3)),.017*k,brine,1)
}
function wheel(f,x,y,z,r,c=red,n=6){
  const a=f.local(x,z,0,y)
  for(let j=0;j<n;j++){
    const u=j*TAU/n
    a.pipe([0,0,-.062],[.927*r*Math.cos(u),.927*r*Math.sin(u),0],.048*r,c,13,4)
    for(let k=0;k<3;k++){
      const rim=b=>[Math.cos(u+b*TAU/(3*n))*r,Math.sin(u+b*TAU/(3*n))*r,0]
      a.pipe(rim(k),rim(k+1),r*.076,j===3?oxide:c,13,5)
    }
  }
  a.pipe([0,0,-.32],[0,0,.11],r*.176,C.iron,13,8,r*.146,true)
  dial(a,0,0,.13,r*.087,C.chalk)
}
function gauge(f,x,y,z,r,angle=1.04){
  f.pipe([x,y,z-.11],[x,y,z],r,C.ink,13,12)
  dial(f,x,y,z,r,C.ink)
  dial(f,x,y,z+.018,.81*r,C.cream)
  for(let j=0;j<7;j++){
    const a=(1-j/6)*PI
    panel(f,x+Math.cos(a)*r*.65,y+Math.sin(a)*r*.64,z+.034,.111*r,.16*r,j?C.ink:red)
  }
  f.pipe([x,y-r*.31,z+.054],[x+Math.cos(angle)*r*.69,y+Math.sin(angle)*r*.61,z+.054],.058*r,C.ink,13,4)
  dial(f,x,y-r*.31,z+.059,.14*r,red,13,8)
}
// A mechanical throttle with a long throw, an enamel handle and a stop.
function lever(f,x,y,z,push,colour=red){
  const g=f.local(x,z,0,y)
  g.box(0,0,0,.25,.084,.53,C.tar,13)
  g.box(0,.082,0,.104,.056,.39,C.ink)
  g.pipe([0,.073,0],[0,.57,push],.039,zinc,13,6)
  g.pipe([-.142,.57,push],[.142,.57,push],.078,colour,13,7,.078,true)
}
function windowBand(f,x,y,z,w,h,shade=brine,n=3,lit=1){
  const a=f.local(x,z,0,y),pitch=(w-.136)/n
  a.box(0,0,0,w,h,.188,C.ink,3)
  for(let i=0;i<n;i++){
    const u=pitch*(i+.5-n/2)
    panel(a,u,.086,.117,pitch-.069,h-.17,i===lit?tint(shade,1.26):tint(shade,.77+.113*(i%3)),59)
    if(i===lit)panel(a,u,h*.74,.145,pitch-.084,h*.14,tint(shade,1.45),1)
  }
  a.box(0,h*.706,.134,w,.054,.125,slate,13)
  a.box(0,-.08,.092,w+.17,.115,.34,zinc,13)
}
function drips(f,x,y,z,w,n,colour){
  for(let j=0;j<n;j++){
    const u=x+Math.sin(j*34.47)*w*.5,h=.11+.678*(Math.cos(12.19*j+x)*.5+.5)
    f.rect([u,y,z],[u+.04+j%3*.023,y,z],[u+.033,y-h*.76,z],[u,y-h,z],colour,3,[0,0,1])
  }
}
function spill(f,x,z,w,d,colour=C.glass,y=paint,mat=72){
  const edge=j=>{
    const t=TAU*j/16,r=.453+.064*Math.sin(t*3)+.075*Math.cos(t*7)
    return [x+Math.cos(t)*r*w,y,z+Math.sin(t)*r*d]
  }
  for(let j=0;j<16;j+=2)f.rect([x,y,z],edge(j),edge(j+1),edge(j+2),colour,mat,[0,1,0])
}
// Curved in plan only. These cables lie flat in the dirt, clear of boots.
function cord(f,path,colour=C.ink,y=.071){
  for(let i=1;i<path.length;i++){
    const [x,z]=path[i-1],[u,v]=path[i]
    f.pipe([x,y,z],[u,y,v],.032,colour,13,4)
  }
}
function scraps(f,x,z,r,n,colour=C.chalk,y=paint){
  for(let i=0;i<n;i++){
    const a=i*2.4+x,d=r*(i+1)/n,q=f.local(x+d*Math.cos(a),z+d*Math.sin(a),a*2)
    flat(q,0,0,.21,.32,tint(colour,.58+.095*(i%5)),y,13)
    if(i%2)flat(q,0,-.09,.17,.041,i%3?C.plum:red,y+.016)
  }
}
function slats(f,x,z,w,d,colour=C.wood,y=paint){
  const n=Math.ceil(w/.286),lane=w/n
  for(let j=0;j<n;j++){
    const a=x-w/2+j*lane,b=a+lane,l=z-d/2,r=z+d/2
    f.rect([a,y,l],[b,y,l],[b,y,r],[a,y,r],tint(colour,.84+.12*Math.sin(j*76.223)),71,
      [0,1,0],[[0,0],[255,0],[255,255],[0,255]])
  }
}
function drain(f,x,z,d,w=.32){
  flat(f,x,z,w,d,C.ink,paint,72)
  for(const s of pair)flat(f,x+s*w*.48,z,.037,d,zinc,.065,72)
  const n=Math.ceil(d/.192)
  for(let i=0;i<n;i++)flat(f,x,z+d*((i+.5)/n-.5),w*.814,.091,slate,.065,72)
}
function runner(f,x,z,w,d,c=C.plum){
  flat(f,x,z,w,d,c,paint,13)
  for(const s of pair){
    flat(f,x+s*(w/2-.125),z,.051,d-.15,C.clay,paint+.004,13)
    flat(f,x,z+s*(d/2-.125),w-.35,.051,C.clay,paint+.004,13)
  }
}
function pendant(ctx,f,x,z,ceiling,y,colour=2,r=.365){
  const g=f.local(x,z,0,y)
  g.pipe([0,ceiling-y,0],[0,.23,0],.035,C.tar,3,5)
  g.pipe([0,.23,0],[0,.41,0],.106,C.iron,13,7,.106,true)
  g.pipe([0,.296,0],[0,0,0],.099,C.ink,13,10,r)
  g.pipe([0,.013,0],[0,-.051,0],r,zinc,13,10,r,true)
  g.pipe([0,-.036,0],[0,-.12,0],r*.65,gels[colour],1,10,r*.46,true)
  ctx.lamp(f,x,z,y-.32,colour)
}
function tube(ctx,f,x,z,ceiling,y,colour=2,w=2.6){
  const seed=ballast(ctx,f.pt(x,y-.028,z))
  for(const s of pair)f.pipe([x+s*w*.38,ceiling,z],[x+s*w*.38,y,z],.023,C.ink,3,4)
  f.box(x,y,z,w,.157,.433,C.tar,13)
  for(const s of pair)f.box(x,y-.067,z+s*.094,w-.21,.079,.097,gels[colour],seed?77:1,true,seed)
  ctx.lamp(f,x,z,y-.29,colour)
}
function shade(f,x,z,w,d,y=paint){
  flat(f,x,z,w,d,C.ink,y,72)
}
function mug(f,x,y,z,c=C.cream){
  f.pipe([x,y,z],[x,y+.132,z],.061,c,13,7,.076,true)
  f.pipe([x,y+.134,z],[x,y+.145,z],.055,C.ink,13,7,.058,true)
  f.box(x+.086,y+.036,z,.068,.067,.041,c,13)
}
function strip(f,x,z,w,d,c=ochre){
  for(const s of pair){
    flat(f,x+s*w/2,z,.078,d,c,paint,72)
    for(let v=z-d/2+.21;v<z+d/2;v+=1.54)
      flat(f,x+s*(w/2+.163),v,.213,.131,c,paint,72)
  }
}
function hands(ctx,f,peak){
  // Same collision and visible extents for every freestanding prop. Shelf
  // stock is placed separately on the already measured furnishing.
  function place(id,x,z,turn=0,scale=1){
    const [w,d,h]=extents(id),g=f.local(x,z,-turn)
    g.prop(id,0,floor,0,scale)
    ctx.hull(g,0,0,w*scale,d*scale,h*scale+floor)
    shade(g,0,0,w*scale*.82,d*scale*.84)
  }
  return {place,hang:(x,z,y,t,r)=>pendant(ctx,f,x,z,peak,y,t,r),
          lamp:(x,z,y,t,w)=>tube(ctx,f,x,z,peak,y,t,w)}
}
module.exports={C,PI,TAU,floor,paint,gels,pair,slate,brine,zinc,oxide,ochre,red,tint,
  flat,panel,dial,hoop,monitor,wheel,gauge,lever,windowBand,drips,spill,cord,scraps,slats,drain,runner,
  pendant,tube,shade,mug,strip,hands,beam,wire}
