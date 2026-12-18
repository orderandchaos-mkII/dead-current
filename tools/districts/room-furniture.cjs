// The plan supplies a rectangle and a search height, not a particular prop.
// Keep the deck exactly under each find. The same rectangle might hold a
// bilge pump, a stack of oak staves, or a row of moulded ferry seats.
'use strict'
const {C,PI,TAU,floor,pair,slate,brine,zinc,ochre,oxide,red,tint,flat,panel,dial,hoop,
       gauge,lever,beam}=require('./room-kit.cjs')
const {church,farm}=require('./landmarks.cjs')
function stack(f,x,y,z,w,d,h,pigment,strap=C.iron){
  const a=f.local(x,z,0,y)
  a.box(0,0,0,w,h,d,pigment,3,true)
  for(const s of pair){
    flat(a,w*.32*s,0,.067,d,strap,h+.016)
    for(const face of pair)
      panel(a,w*.32*s,0,face*(d/2+.018),.067,h,strap)
  }
  panel(a,-w*.09,h*.523,d/2+.027,.279,.134,C.chalk,13)
}
function sacks(f,x,y,z,w,d,n,c){
  for(let j=0;j<n;j++){
    const a=f.local(x+.024*(j%3),z,j%2?.061:-.026,y+.349*j)
    a.box(0,0,0,w*.93,.317,d*.928,tint(c,1-j%3*.08),3,true)
    a.box(0,.069,0,w,.192,d,c,3)
    a.box(0,.29,0,w*.89,.058,d*.77,C.wood,3)
    flat(a,0,0,.116,d*.714,C.tar,.359)
  }
}
function barrel(f,x,y,z,r,h){
  const a=f.local(x,z,.124,y)
  const ring=[[0,.78],[.18,.922],[.481,1],[.786,.95],[1,.81]]
  for(let j=1;j<ring.length;j++){
    const [a0,b0]=ring[j-1],[a1,b1]=ring[j]
    const p=(i,t,s)=>[Math.cos(i*TAU/16)*s*r,h*t,Math.sin(i*TAU/16)*s*r]
    for(let i=0;i<16;i++)a.rect(p(i,a0,b0),p(i,a1,b1),p(i+1,a1,b1),p(i+1,a0,b0),
      tint(C.wood,.91+.13*(i%4)),3)
  }
  a.pipe([0,h-.1,0],[0,h-.029,0],r*.802,C.wood,3,16,r*.802,true)
  for(const [t,s] of [[.067,.87],[.255,.992],[.72,1.004],[.949,.887]])
    a.pipe([0,t*h-.047,0],[0,t*h+.047,0],s*r,C.tar,13,16)
}
function brineBox(g,x,y,z,cold=true){
  const a=g.local(x,z,0,y)
  const dye=[.156,.282,.456]
  a.box(0,0,0,1.032,.468,.717,dye,13,true)
  a.box(0,.421,0,1.102,.099,.776,slate,13)
  for(const s of pair){
    for(const t of pair)a.box(s*.428,.044,t*.353,.043,.368,.062,zinc,13)
    panel(a,0,.34,s*.371,.21,.052,C.ink)
  }
  flat(a,0,0,.959,.62,cold?C.chalk:C.ink,.531)
  if(!cold)return
  for(let j=0;j<3;j++){
    const b=a.local(0,.182*(j-1),.096*Math.sin(j))
    b.pipe([-.36,.571,0],[.221,.588,0],.027,slate,13,5,.093,true)
    b.pipe([.22,.588,0],[.344,.582,0],.092,zinc,13,5,.049,true)
    flat(b,-.381,0,.109,.151,slate,.579)
    flat(b,.261,.046,.038,.028,C.ink,.655)
  }
}
function reel(f,x,y,z,r=.3){
  const a=f.local(x,z,0,y)
  dial(a,0,0,.024,r,C.ink)
  hoop(a,0,0,.045,r,.09*r,zinc,12)
  for(let i=0;i<3;i++){
    const t=i*TAU/3+.417
    a.pipe([0,0,.046],[r*.93*Math.cos(t),r*.93*Math.sin(t),.046],.101*r,zinc,13,4)
  }
  dial(a,0,0,.078,.19*r,C.cream,13,8)
}
// Flat front panel stock is much cheaper than duplicating a hero terminal
// tens of times down a wall. All tape wheels have a separate hub and rim.
function tapeBank(f,x,z,w,h){
  const a=f.local(x,z)
  a.box(0,floor,0,w,h,.892,C.tar,13)
  const n=Math.max(1,Math.floor(w/1.012)),pitch=w/n
  for(let i=0;i<n;i++){
    const u=pitch*(i+.5-.5*n),r=Math.min(.25,pitch*.217)
    a.box(u,.137,.462,pitch-.083,h-.29,.063,i%2?C.iron:slate,3)
    for(const s of pair)reel(a,u+s*r*1.147,h-.638,.51,r)
    for(let j=0;j<5;j++){
      const y=.238+j*(h-1.429)/4
      panel(a,u,y,.522,pitch-.148,.182,C.ink)
      panel(a,u-.171,y+.046,.541,pitch*.22,.074,j===4?C.mint:C.glass,j===4?1:0)
      panel(a,u+.221,y+.051,.543,.075,.063,(i+j)%3?oxide:C.rose,(i+j)%3?0:1)
    }
  }
}
function deadSets(f,x,z,w,h){
  const a=f.local(x,z)
  a.box(0,.049,0,w,h,.952,C.tar,3)
  const n=Math.max(1,Math.floor(w/.965)),pitch=w/n
  for(let i=0;i<n;i++)for(let j=0;j<3;j++){
    const u=(i+.5-.5*n)*pitch,y=.23+.798*j
    if(i===0&&j===2)continue
    a.box(u,y,.39,pitch*.955,.702,.639,(j+i)%3?slate:C.smoke,13)
    panel(a,u-.059,y+.061,.726,pitch*.739,.554,C.ink)
    panel(a,u-.059,y+.106,.748,pitch*.647,.471,C.glass,59)
    for(const b of [0,1])dial(a,u+pitch*.376,y+.411+b*.145,.745,.061,zinc,13,8)
    a.box(u,y-.07,.447,pitch,.063,.76,C.ink,13)
  }
}
function seats(f,L,t,list){
  f.box(0,.206,0,L-.157,.15,.32,C.tar,13)
  const count=Math.floor(L/.841),pitch=L/count
  for(let i=0;i<count;i++){
    const x=pitch*(i+.5-count*.5)
    if(i%3===0||i===count-1)f.box(x,.032,0,.089,.234,.746,zinc,13)
    const c=i%5===3?brine:i%3?oxide:ochre
    f.box(x,t-.126,0,pitch-.074,.126,.794,c,13)
    if(list==null||Math.abs(x-list)>.86){
      f.box(x,t,-.356,pitch-.09,.578,.14,c,13)
      panel(f,x,t+.421,-.257,.237,.048,C.ink)
      f.box(x-pitch*.466,t+.157,-.015,.053,.054,.629,C.iron,13)
    }
  }
}
function turnstile(g,i){
  g.box(0,floor,0,.736,1.074,1.368,brine,13)
  g.box(0,1.103,0,.787,.081,1.391,zinc,13)
  panel(g,0,.774,.705,.451,.193,C.ink)
  panel(g,0,.846,.725,.314,.059,i%3===1?C.rose:C.mint,1)
  g.pipe([-.461,.69,0],[.461,.69,0],.19,C.tar,13,9,.19,true)
  for(let j=0;j<3;j++){
    const theta=j*TAU/3+.39*i
    g.pipe([-.441,.69,0],[-.697,.69+.578*Math.sin(theta),.578*Math.cos(theta)],.043,zinc,13,6)
  }
}
function cot(g,L){
  const x=(L-.13)*.5
  for(const i of pair)for(const j of pair){
    const z=.592*j
    g.pipe([i*x,.105,z],[i*x,1.048,z],.051,C.iron,13,6)
    g.pipe([i*x,.123,z-.048],[i*x,.123,z+.048],.094,C.ink,13,7,.094,true)
  }
  g.box(0,.493,0,x*2+.13,.106,1.356,C.iron,13)
  g.box(0,.604,0,x*2-.067,.225,1.263,C.chalk,13)
  g.box(.317,.818,0,x*2-1.102,.097,1.291,brine,13)
  g.box(-x+.403,.824,0,.523,.153,.909,C.cream,13)
  g.box(x,1.041,0,.092,.061,1.203,zinc,13)
  g.pipe([-x,.49,-.579],[-x,2.357,-.579],.028,zinc,13,5)
  g.box(-x+.18,2.34,-.579,.46,.039,.04,zinc)
  g.box(-x+.267,1.93,-.579,.178,.334,.097,C.chalk,13)
  panel(g,-x+.267,1.946,-.514,.153,.126,red)
}
function saw(f){
  // Two lines of rubber feed rollers running under a stopped circular blade.
  const g=f.local(6.37,9.5)
  for(const s of pair){
    g.box(s*1.36,.553,0,.192,.389,8.913,brine,13)
    for(const z of [-4,-1.34,1.34,4])g.box(s*1.36,floor,z,.236,.566,.237,C.iron,13)
  }
  for(let i=-6;i<=6;i++){
    const z=i*.669
    g.pipe([-1.519,.897,z],[1.519,.897,z],.181,C.tar,13,9,.181,true)
    for(const s of pair)g.pipe([1.077*s,.897,z],[1.238*s,.897,z],.19,zinc,13,9)
  }
  g.pipe([-.379,1.49,3.974],[-.379,1.49,-.161],.438,C.wood,3,11,.405,true)
  dial(g,-.379,1.49,3.992,.334,ochre)
  hoop(g,-.379,1.49,4.01,.246,.022,C.wood)
  const a=g.local(.5,-1.677,.889)
  a.pipe([0,1.62,-.131],[0,1.62,.015],1.29,zinc,13,24,1.29,true)
  hoop(a,0,1.62,.044,1.167,.053,slate,24)
  a.pipe([0,1.62,-.76],[0,1.62,.34],.331,C.iron,13,12,.272,true)
  dial(a,0,1.62,.363,.143,red)
  for(let j=0;j<32;j++){
    const p=(k,r)=>[Math.cos(k*TAU/32)*r,1.62+Math.sin(k*TAU/32)*r,.019]
    a.rect(p(j,1.243),p(j+.552,1.247),p(j+.918,1.478),p(j+.734,1.451),j%5?C.chalk:oxide,13,[0,0,1])
  }
}
function winch(g,r,w){
  const y=r+.337
  for(const s of pair){
    const u=w*s*.424
    g.box(u,floor,0,.293,y,1.259,C.iron,13)
    g.pipe([u-.105,y,0],[u+.105,y,0],r,C.rust,13,16,r,true)
    g.pipe([u-.15,y,0],[u+.15,y,0],r*.28,zinc,13,9,r*.282,true)
  }
  g.pipe([-w*.396,y,0],[w*.396,y,0],r*.73,C.tar,13,14)
  for(let j=-7;j<=7;j++){
    const x=w*j*.051
    g.pipe([x-.047,y,0],[x+.047,y,0],r*.757,j%4===0?C.iron:slate,13,14)
  }
}
function bell(g){
  const stages=[[.521,1.517],[.675,1.549],[.823,1.414],[1.36,1.111],[2.535,.815],[2.776,.61],[2.911,.067]]
  for(let j=1;j<stages.length;j++){
    const [y,r]=stages[j-1],[h,q]=stages[j]
    g.pipe([0,y,0],[0,h,0],r,j===1||j===5?ochre:brine,13,14,q)
  }
  g.pipe([0,.21,0],[0,1.49,0],.146,C.ink,13,9,.109,true)
  for(const s of pair){
    g.box(s*1.777,floor,0,.193,3.742,.198,C.wood,13)
    beam(g,[s*1.777,.063,1.756*s],[s*1.777,3.142,0],.177,.159,C.wood)
  }
  g.box(0,2.881,0,3.711,.331,.487,C.wood,13)
}
function drum(ctx,id,f,X,Z,w,d,upper,i,peak){
  const g=f.local(X,Z),r=Math.min(w,d)*.48
  let h=1.4
  if(id==='K09'){
    turnstile(g,i)
    ctx.hull(g,-.164,0,1.134,1.384,1.19)
    return
  }else if(id==='S02'||id==='S10'){
    h=id==='S10'?1.626:1.435
    barrel(g,0,floor,0,r,h)
    if(id==='S10'){
      // A square around the barrel pinches off the turn behind the
      // cooper's bench. Follow the widest hoop with world-aligned strips.
      const axis=g.local(0,0,-g.theta),outer=r*1.004,step=2*outer/11
      for(let i=-5;i<=5;i++){
        const edge=Math.max(0,Math.abs(i)-.5)*step
        ctx.hull(axis,0,i*step,2*Math.sqrt(outer*outer-edge*edge),step,h)
      }
      return
    }
  }else if(id==='S11'&&!upper||id==='K12'&&!upper){
    winch(g,r*.748,w)
    h=r*1.5+.32
  }else if(id==='S11'||id==='S01'){
    h=upper?1.17:.83
    g.pipe([0,floor,0],[0,h,0],r,C.wood,3,10,r*.92,true)
    g.pipe([0,h-.09,0],[0,h+.018,0],r*.82,upper?C.tar:ochre,13,10,r*.826,true)
    if(upper)g.pipe([0,h*.69,0],[0,h*.91,0],r*1.054,zinc,13,10)
    else{
      g.box(0,h,-.04,.443,.258,.151,C.iron,13)
      beam(g,[.03,h+.131,-.03],[.64,h+.73,-.03],.076,.093,C.wood)
    }
  }else if(id==='S03'){
    bell(g)
    ctx.hull(g,0,0,3.732,3.211,3.17)
    return
  }else if(id==='K10'){
    g.box(0,floor,0,1.344,1.097,1.473,C.tar,13)
    g.box(0,1.099,0,1.211,1.149,.972,brine,13)
    g.pipe([0,1.586,.48],[0,1.586,.894],.243,C.iron,13,11,.281,true)
    dial(g,0,1.586,.916,.184,C.mint,1)
    for(const s of pair)reel(g,.508*s,2.451,.539,.485)
    h=2.51
  }else if(id==='S06'){
    g.box(0,floor,0,.898,1.322,1.813,brine,13)
    gauge(g,0,.941,1,.267)
    lever(g,0,1.341,.46,.239)
  }else if(id==='K08'||id==='S05'||id==='K12'||id==='S09'||id==='K06'){
    // Cast flanged pump. The rotor presents towards the entrance. A
    // darkness between each fin is visible from the service aisle.
    const y=r*.802+.45
    g.box(0,floor,0,r*1.864,.537,r*1.723,C.iron,55)
    g.pipe([0,y,-r*.886],[0,y,r*.794],r*.742,brine,13,14,r*.742,true)
    for(let j=-3;j<=3;j++){
      const z=j*r*.216
      g.pipe([0,y,z-.056],[0,y,z+.056],r*.798,j===-3?oxide:slate,13,14)
    }
    g.pipe([0,y,r*.758],[0,y,r*.913],r*.676,zinc,13,14,r*.609,true)
    g.pipe([0,y,r*.897],[0,y,r*.982],r*.467,C.iron,13,12,r*.472,true)
    for(let j=-3;j<=3;j++)panel(g,0,y+r*.096*j,r,Math.sqrt(1-j*j*.077)*r*.729,r*.05,C.tar)
    g.box(0,y+r*.712,0,r*.644,r*.262,r*.823,slate,13)
    h=y+r*.861
  }else{
    h=Math.min(peak-.63,r*2.93)
    g.pipe([0,floor,0],[0,h,0],r,id==='K01'?zinc:slate,13,14,r,true)
    for(const y of [.09,.756,.964])g.pipe([0,y*h,0],[0,y*h+.119,0],r+.036,y>.9?brine:C.tar,13,14)
    g.pipe([0,h,0],[0,h+.383,0],r*.613,C.iron,13,12,.204,true)
    g.pipe([0,h+.373,0],[0,peak-.08,0],.169,C.rust,13,8)
    if(id==='S12')gauge(g,0,1.72,r+.123,.291)
  }
  ctx.hull(f,X,Z,w,d,h)
}
function fixture(ctx,id,upper,f,obj,i,list,t,peak){
  const [k,x,z,w,d]=obj,X=x+w*.5,Z=z+d*.5,flat=w>=d,L=Math.max(w,d),D=Math.min(w,d)
  const g=f.local(X,Z,flat?0:PI/2)
  const cover=(h)=>ctx.hull(f,X,Z,w,d,h)
  const free=!list.length
  if(k==='drum'){
    drum(ctx,id,f,X,Z,w,d,upper,i,peak)
  }else if(k==='work'&&id==='K09'&&(upper||x<25)){
    seats(g,L,free?.484:t,free?null:list[0].xyz[0]-X)
    cover(1.074)
  }else if(id==='S08'&&k==='work'&&free){
    saw(f)
    ctx.hull(f,6.37,9.5,3.036,8.963,1.084)
    ctx.hull(f,6,11.31,.821,4.122,.828,1.079)
    ctx.hull(f.local(6.87,7.823,.889),0,0,2.78,.28,1.89,1.062)
  }else if(k==='work'&&id==='K11'&&upper){
    cot(g,2.53)
    ctx.hull(g,0,0,2.531,1.341,.89)
  }else if(k==='rack'&&free&&(id==='K04'||id==='K10')){
    const a=f.local(X,Z,id==='K10'&&upper?-PI/2:PI/2)
    if(id==='K04')tapeBank(a,0,0,d-.083,3.014)
    else deadSets(a,0,0,d-.035,2.682)
    ctx.hull(a,0,id==='K10'?.166:0,d,id==='K10'?1.217:.927,id==='K10'?2.682:3.014)
  }else if(k==='rack'&&free&&id==='S10'){
    g.box(0,floor,0,L-.218,.143,D-.151,C.ink,13)
    for(let j=0;j<15;j++){
      const x=(j-7)*.304,h=2.864+.348*Math.sin(j*3.564)
      g.box(x,.166,.816,.274,h,.121,j%2?C.wood:ochre,57)
      if(j!==4)g.box(x,.166,-.816,.244,h+.322,.128,j%3?C.wood:ochre,57)
    }
    for(const y of [.512,2.247])g.box(0,y,0,L-.17,.127,D-.333,slate,13)
    cover(3.123)
  }else if(k==='rack'&&free&&id==='S01'){
    // Split firewood. Vary the sawn ends and stagger alternate courses.
    for(let j=0;j<6;j++)for(let b=0;b<Math.floor(L/.529)-(j%2);b++){
      const u=(b-(Math.floor(L/.529)-1-j%2)*.5)*.521
      g.pipe([u,.28+.411*j,-D*.45],[u,.28+.411*j,D*(.433+.031*Math.sin(j+b))],
        .241,C.wood,3,7,.256,true)
    }
    cover(2.599)
  }else return false
  return true
}
function deck(g,id,L,D,t,k,upper){
  // Open trestles for tools and packing work. Deep stock is enclosed in a
  // low plinth with kick space. Small punched catches break up long sides.
  const wood=church(id)||farm(id)||['S01','S08','S10'].includes(id)
  const c=wood?C.wood:brine,top=wood?ochre:['K11','K03','S12'].includes(id)?C.chalk:zinc
  const trestle=k==='work'&&['K01','K05','K06','S02','S08','S10','S12'].includes(id)
  g.box(0,t-.094,0,L,.094,D,top,13)
  const n=Math.ceil(L/2.4)
  if(trestle){
    for(const s of pair){
      g.box(0,t-.183,s*(D/2-.118),L-.183,.094,.101,c,13)
      g.box(0,.187,s*(D/2-.118),L-.201,.074,.091,c,3)
    }
  }else{
    g.box(0,.033,0,L-.194,.149,D-.19,C.ink,3)
    g.box(0,.166,0,L-.158,t-.259,D-.129,tint(c,.66),3)
    for(let i=0;i<n;i++)for(const s of pair){
      const a=g.local(((i+.5)/n-.5)*L,s*(D/2-.056),s<0?PI:0)
      panel(a,0,.21,.019,L/n-.239,t-.356,c,3)
      if(t>.59)panel(a,0,t-.246,.035,.345,.044,zinc)
    }
  }
  for(let i=0;i<=n;i++)for(const s of pair){
    const u=(i/n-.5)*(L-.159)
    g.box(u,floor,s*(D/2-.091),.097,t-.103,.113,wood?C.wood:slate,13)
  }
  if(k==='rack'&&!wood||id==='K10'&&!upper)
    g.box(0,t-.119,0,L-.077,.049,D+.012,id==='K10'?C.rose:oxide,id==='K10'?1:13)
}
function shelves(g,id,L,D,t,top,i){
  const h=Math.min(3.268,top-.529),n=Math.max(1,Math.floor(L/1.245))
  for(const s of pair){
    for(let j=0;j<=Math.ceil(L/2.83);j++)
      g.box((j/Math.ceil(L/2.83)-.5)*(L-.133),t,s*(D/2-.076),.093,h-t,.096,C.rust,13)
  }
  for(const y of [(t+h)/2,h])g.box(0,y-.104,0,L,.104,D,C.iron,13)
  for(let j=0;j<n;j++){
    const u=L*((j+.5)/n-.5)
    const kind=(j+3*i)%7
    for(let b=0;b<2;b++){
      const y=b?(t+h)/2:t
      if((kind+b)%5===3)continue
      if(id==='K02'&&!b&&kind===2)g.prop('motor',u,y,0,.81)
      else if(id==='K02'&&b&&kind===0)g.prop('cable-reel',u,y,0,.731)
      else if(id==='S02'||id==='K05')sacks(g,u,y,0,L/n*.807,D*.719,2,C.wood)
      else stack(g,u,y,0,L/n*.825,D*.771,.448+.147*((j+i+b)%3),
          id==='K11'||id==='K01'||id==='S12'?C.chalk:kind%2?C.wood:slate,kind%3?C.iron:ochre)
    }
  }
  return h
}
module.exports={fixture,deck,shelves,tapeBank,stack,sacks,barrel,reel,winch,cot,seats,brineBox}
