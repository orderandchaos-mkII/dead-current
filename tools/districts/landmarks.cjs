// Details belonging to a particular address. The plan points toward -Z
// on entry. Dimensions and pivots are in that building's measured frame.
'use strict'
const {C,tint,unit,sub,cross}=require('./mesh.cjs')
const {beam,wire}=require('./spans.cjs')
const {pitch,fitting,slate,brine,zinc,oxide}=require('./elevations.cjs')
const PI=Math.PI,TAU=PI*2
const church=id=>id==='S03'||id==='S07'
const yard=id=>['K01','K02','K04','K06','K08','K12','S01','S05','S08','S09','S12'].includes(id)
const farm=id=>['K05','S02','S04','S11'].includes(id)
const store=id=>['K03','K07','K09','K10','S10'].includes(id)
function ring(g,x,y,z,r,width,tint,mat=13,n=24){
  const at=j=>[x+Math.cos(j*TAU/n)*r,y+Math.sin(j*TAU/n)*r,z]
  for(let j=0;j<n;j++)g.pipe(at(j),at(j+1),width,tint,mat,6)
}
function pointArch(g,x,y,z,w,h,c,glass){
  const h1=h-w*.63
  g.box(x,y,z,w,h1,.112,c,3)
  g.box(x,y+.117,z+.072,w-.23,h1-.117,.078,glass,1)
  for(const s of [-1,1]){
    g.pipe([x+s*w*.5,y,z+.113],[x+s*w*.5,y+h1,z+.113],.096,C.tar,3,5)
    g.pipe([x+s*w*.5,y+h1,z+.113],[x,y+h,z+.113],.104,C.tar,3,5)
  }
  g.rect([x-w*.47,y+h1,z+.094],[x+w*.47,y+h1,z+.094],[x+.021,y+h,z+.094],[x-.021,y+h,z+.094],glass,1,[0,0,1])
  g.box(x,y,z+.151,.084,h-.06,.066,C.tar)
  g.box(x,y+.366*h,z+.157,w,.071,.078,C.tar)
  g.box(x,y+h1-.158,z+.148,w,.072,.093,C.tar)
  g.box(x,y-.136,z,w+.46,.143,.633,c,13)
}
function rose(ctx,g,y,r){
  const at=(a,d,z)=>[Math.cos(a)*r*d,y+Math.sin(a)*r*d,z]
  const n=12
  g.pipe([0,y,.083],[0,y,.299],r*1.06,C.ink,13,36,r*1.06,true)
  ring(g,0,y,.361,r*1.049,.114,zinc,13,36)
  ring(g,0,y,.422,r*.91,.096,C.ink,13,36)
  for(let j=0;j<n;j++){
    const t=j*TAU/n,a=PI/n
    const p=at(t,.169,.337),q=at(t-a*.864,.632,.338)
    const u=at(t,.929,.338),v=at(t+a*.864,.632,.338)
    g.rect(p,q,u,v,j%2?C.mint:[.475,.928,.801],1,[0,0,1])
    g.pipe(at(t+a,.15,.383),at(t+a,1,.383),.042,C.tar,13,5)
    const tip=at(t+a,.969,.336)
    ctx.mesh.tri(g.point(v),g.point(tip),g.point(at(t+a*1.184,.659,.341)),C.rose,g.normal([0,0,1]),1)
  }
  g.pipe([0,y,.377],[0,y,.46],r*.214,C.mint,1,12,r*.214,true)
  ring(g,0,y,.443,r*.237,.077,C.tar,13,16)
}
function chapel(ctx,f,w,d,H,parish){
  const height=parish?7.72:5.65
  const a=f.local(0,0,0,H+.316)
  pitch(ctx,a,w,d,height,slate,parish?C.chalk:C.wood,57,.738)
  const front=f.local(0,d/2)
  const roseY=H+(parish?2:.984),r=parish?2.372:1.72
  rose(ctx,front,roseY,r)
  ctx.lamp(front,0,1.111,roseY,2)
  // Stepped timber doorway. The rose stays visible over the little porch.
  for(const s of [-1,1]){
    front.box(s*1.727,0,.466,.399,3.316,.813,C.wood,57)
    front.box(s*1.727,0,.481,.478,.528,.902,C.smoke,13)
    beam(front,[s*2.311,2.947,.138],[0,4.722,.138],.342,.29,C.wood)
    beam(front,[s*2.256,3.009,1.35],[0,4.693,1.35],.279,.232,C.tar)
    beam(front,[s*2.016,2.931,1.489],[0,4.46,1.489],.067,.076,C.rose,1)
    front.rect([0,4.69,.14],[s*2.311,2.954,.14],[s*2.311,2.954,1.358],[0,4.69,1.358],slate,13,unit([s*.723,1,0]))
    for(let j=0;j<(parish?4:2);j++){
      const u=s*((parish?4.287:3.49)+j*(parish?3.26:2.67))
      pointArch(front,u,1.29,.265,1.322,3.13,C.iron,j===0?C.rose:[.749,.099,.328])
      if(j===0)ctx.lamp(front,u,1.16,2.43,1)
    }
  }
  const tower=a.local(0,d/2-2.583,0,height-1.179)
  tower.box(0,0,0,2.357,1.707,2.333,C.wood,57)
  for(const x of [-1,1])for(const z of [-1,1])tower.box(x,1.571,z,.229,2.822,.229,C.wood,13)
  tower.box(0,1.564,0,2.594,.233,2.582,C.iron,3)
  tower.box(0,4.164,0,2.604,.254,2.616,C.tar,3)
  tower.pipe([0,4.123,0],[0,2.402,0],.211,C.iron,13,7)
  tower.pipe([0,3.727,0],[0,2.639,0],.416,C.gold,13,12,.834,true)
  tower.pipe([0,4.336,0],[0,parish?12.66:8.53,0],2.064,C.tar,3,4,.054,true)
  tower.box(0,parish?12.6:8.5,0,.145,.358,.142,C.rose,1)
  for(const s of [-1,1])for(const sign of [-1,1]){
    f.box(s*(w/2-.245),0,sign*(d/2-.244),.93,H+.14,.954,C.wood,57)
    f.box(s*(w/2-.245),.039,sign*(d/2-.244),1.074,.861,1.074,C.iron,13)
  }
}
function relay(ctx,g,w,d){
  // A shallow paraboloid with a joint ring and three feed stays.
  const a=g.local(-w*.137,d*.072,-.654)
  const R=5.86
  const at=(j,v)=>{
    const s=TAU*j/32,x=Math.cos(s)*R*v,y=Math.sin(s)*R*v,z=2.121*v*v
    return [x,7.218+y*.875+z*.483,-y*.483+z*.875]
  }
  a.box(0,0,-1.15,3.89,1.21,3.404,slate,13)
  a.pipe([0,.911,-1.25],[0,7.217,-1.25],.914,C.rust,3,10,.455,true)
  a.pipe([0,7.21,-1.84],[0,7.21,.151],.773,C.tar,3,10,.659,true)
  for(let j=0;j<32;j++){
    for(let k=0;k<3;k++){
      const p=at(j,k/3),q=at(j+1,k/3),u=at(j+1,(k+1)/3),v=at(j,(k+1)/3)
      const n=unit(cross(sub(v,p),sub(u,p)))
      a.rect(p,q,u,v,j%4?tint(C.chalk,.877+.072*k):zinc,13,n)
    }
    a.pipe(at(j,1),at(j+1,1),.117,j%8===1?C.rose:slate,j%8===1?1:13,6)
    if(!(j%4))for(let k=0;k<3;k++)a.pipe(at(j,k/3),at(j,(k+1)/3),.081,slate,13,4)
    if([2,14,24].includes(j))a.pipe(at(j,.932),[0,9.775,4.363],.082,C.iron,13,6)
  }
  a.pipe([0,9.552,4.051],[0,9.944,4.839],.348,C.rose,1,8,.209,true)
  for(const sign of [-1,1]){
    const b=g.local(w*.361,sign*d*.327)
    const height=sign<0?17.838:10.861
    for(let j=0;j<3;j++){
      const pt=(k,t)=>[Math.cos(k*TAU/3)*(1.16-t/height*.996),t,Math.sin(k*TAU/3)*(1.16-t/height*.996)]
      b.pipe(pt(j,0),pt(j,height),.117,steel(j),3,5,.071)
      for(let i=0;i<10;i++)b.pipe(pt(j,i*height/10),pt(j+1,(i+1)*height/10),.059,i%2?C.rust:C.smoke,13,4)
    }
    b.box(0,height-.121,0,.352,.519,.345,C.rose,1)
  }
  wire(g,[w*.361,15.4,-d*.327],[w*.361,10.2,d*.327],1.633,.049)
  function steel(j){return j===2?C.rust:C.tar}
}
function mast(g,x,z,t){
  for(const sign of [-1,1])g.pipe([x+sign*1.12,0,z],[x,t,z],.15,C.tar,3,6,.08)
  for(let i=1;i<t;i+=1.48)g.box(x,i,z,2.2*(1-i/t)+.06,.098,.11,C.rust)
  g.box(x,t,z,.28,.55,.28,C.rose,1)
}
function stack(g,x,z,t,r){
  g.pipe([x,0,z],[x,t,z],r,C.clay,3,14,r*.553,true)
  for(let j=1;j<5;j++){
    const y=t-j*.968
    g.pipe([x,y,z],[x,y+.488,z],r*(1-.447*y/t)+.047,j===1?C.tar:C.cream,3,14)
  }
  g.box(x,t,z,.27,.42,.27,C.rose,1)
}
function truss(g,W,y,v,c){
  const n=Math.max(3,Math.round(W/2.251))
  const at=j=>[(j/n-.5)*W,y+(j%2?.797:0),v]
  for(const h of [y,y+.797])g.box(0,h-.067,v,W,.136,.201,c,13)
  for(let i=0;i<n;i++)beam(g,at(i),at(i+1),.105,.117,c)
}
function hoist(g,w,d,h,c){
  const q=w*.308
  for(const x of [-q,q]){
    for(const s of [-1,1]){
      g.box(x,0,s*1.052,.437,h,.443,c,13)
      beam(g,[x,0,s*1.054],[x,h,-s*1.054],.185,.197,C.iron)
      beam(g,[x,h*.59,s*1.045],[x-Math.sign(x)*2,h,-s*1.045],.217,.205,c)
    }
  }
  for(const s of [-1,1])truss(g,w*.911,h,s*1.052,c)
  g.box(0,h,.0,w*.864,.273,2.117,slate,13)
  g.box(0,h-.055,1.22,w*.731,.164,.11,C.rose,1)
  const v=w*.139
  for(const x of [-.44,.44])g.pipe([v+x,h,0],[v+x,h-3.51,0],.059,C.ink,3,4)
  g.box(v,h-3.72,0,1.149,.493,.639,C.gold,13)
  g.prop('chain-hoist',v,h-5.33,0)
}

// The library clock has its wall foot at -729mm along X. A positive
// quarter-turn takes its dial from local +X out along the facade normal.
// Place the mounting plate on the wall instead of guessing the dial pivot.
function hangingClock(ctx,wall,x,y,size){
  const mount=wall.local(x,0,0,y)
  mount.box(0,0,.037,.224*size,1.335*size,.101,C.tar,13)
  for(const side of [-1,1])for(const h of [.139,1.226])
    mount.pipe([side*.091*size,h*size,.08],[side*.091*size,h*size,.124],.036,zinc,13,6,.035,true)
  fitting(ctx,mount,'clock',0,0,.078+.729*size,PI/2,{width:size,height:size,depth:size})
}

function landmark(ctx,pin,f,plan,H,light){
  const {w,h:d}=plan,{id}=pin,root=f.local(w/2,d/2),g=root.local(0,0,0,H+.316)
  const face=root.local(0,d/2)
  if(church(id)){
    chapel(ctx,root,w,d,H,id==='S03')
  }else if(id==='K04'){
    relay(ctx,g,w,d)
    for(let j=0;j<3;j++){
      const x=(j-1)*2.3
      face.box(x,H-.58,.405,1.81,.323,.229,j===0?C.mint:C.rose,1)
    }
  }else if(farm(id)){
    const red=id==='K05'||id==='S02',rise=id==='S04'?9.824:red?5.43:4.02
    pitch(ctx,g,w,d,rise,red?oxide:slate,C.wood,57,.72)
    for(const s of [-1,1]){
      const a=face.local(0,0,0,H+.303)
      beam(a,[w*.465*s,0,.12],[0,rise-.24,.12],.266,.33,C.tar)
      beam(a,[w*.28*s,0,.151],[0,rise*.672,.15],.243,.231,C.wood)
      a.box(w*.143*s,.093,.136,.196,rise*.639,.215,C.iron,13)
      if(red){
        face.box(w*.195*s,.139,.283,w*.219,3.68,.132,C.rust,56)
        beam(face,[s*1.417,.167,.382],[s*w*.298,3.717,.382],.178,.161,C.cream)
      }
      if(id==='S04'){
        face.box(s*2.053,H+.838,.126,2.717,3.17,.184,C.tar,13)
        for(let j=0;j<2;j++)
          face.box(s*(1.43+j*1.24),H+.967,.246,1.066,2.861,.059,j===0?C.mint:brine,j===0?1:59)
      }
    }
    g.box(0,.038,.15+d/2,.291,rise-.199,.303,C.wood,13)
    if(red){
      face.box(0,3.823,.298,w*.73,.232,.215,C.tar,3)
      g.box(0,rise-.889,-d*.181,2.221,2.276,3.275,C.wood,57)
      g.box(0,rise+1.324,-d*.181,2.646,.229,3.716,C.rust,13)
      for(let i=0;i<4;i++)g.box(0,rise+.447+i*.183,-d*.181+1.663,1.817,.112,.159,C.tar,13)
      for(let s of [-1,1])fitting(ctx,g,'hopper',s*4.727,-.04,-d*.3,PI,{width:.758,height:.956,depth:.758})
    }else if(id==='S04'){
      g.box(-w*.283,.02,-d*.185,1.179,8.41,1.464,C.clay,58)
      g.box(-w*.283,8.374,-d*.185,1.403,.217,1.741,slate,13)
    }else mast(g,w*.366,-d*.326,8.63)
  }else if(id==='K10'){
    mast(g,w*.22,-d*.24,13.5)
    g.box(0,0,d*.203,w*.68,4.14,d*.441,C.smoke,55)
    g.box(0,4.14,d*.203,w*.74,.28,d*.488,C.iron,3)
    for(let j=0;j<4;j++){
      const u=(j-1.5)*w*.151
      g.box(u,1.267,d*.424,w*.135,1.643,.141,C.tar,13)
      g.box(u,1.368,d*.433,w*.121,1.412,.075,j===1?C.mint:C.glass,j===1?1:59)
    }
    hangingClock(ctx,g.local(0,d*.4235),0,.86,2.127)
  }else if(['K01','K06','S12','S08','S01','K08','S05'].includes(id)){
    const n=Math.max(2,Math.floor(w/7)),q=Math.max(1,Math.floor(d/6.6))
    for(let j=0;j<n;j++)for(let k=0;k<q-1;k++)
      fitting(ctx,g,'northlight',((j+.5)/n-.5)*w,0,((k+1)/q-.5)*d,0,
        {width:w/n/6.412,depth:d/q/4.45,height:1.34,paint:j%2?{}:{leafglass:C.mint}})
    if(id==='K01'||id==='K08'||id==='S05'){
      for(const s of [-1,1])fitting(ctx,g,'roof-tank',s*w*.298,0,-d*.294,s*Math.PI/2)
    }else{
      const t=id==='S01'?7.81:14.13
      for(const s of [-1,1])stack(g,s*w*.273,-d*.38,t+(s===1?2.3:0),id==='S01'?1.62:1.321)
    }
    if(id==='K06')hoist(g.local(0,d*.323),w,d,7.67,C.gold)
  }else if(['K12','S06','S09'].includes(id)){
    hoist(g,w,d,id==='K12'?8.915:6.347,id==='S09'?C.rust:C.gold)
    if(id==='S09')for(let x of [-w*.321,w*.321]){
      ring(face,x,H+.43,.731,1.842,.212,oxide,13,18)
      for(let j=0;j<4;j++){
        const a=Math.cos(j*PI/4)*1.732,b=Math.sin(j*PI/4)*1.732
        face.pipe([x-a,H+.43-b,.731],[x+a,H+.43+b,.731],.128,C.iron,13)
      }
      face.pipe([x,H+.43,-.289],[x,H+.43,1.091],.367,C.rust,13,9,.382,true)
    }
  }else if(id==='K09'){
    mast(g,w*.283,-d*.294,10.93)
    g.box(0,.001,-1.446,w*.75,4.27,d*.482,slate,55)
    g.box(0,4.236,-1.446,w*.795,.388,d*.545,C.tar,13)
    g.box(0,.196,5.23,w*.813,.156,.369,C.mint,1)
    for(let j=0;j<14;j++)g.box((j-6.5)*w*.051,1.091,d*.241-1.404,w*.048,2.627,.143,
      j%4===2?C.blue:C.glass,j%4===2?1:59)
  }else if(id==='K11'){
    for(const s of [-1,1]){
      face.box(s*4.263,0,.31,4.742,H,.739,C.iron,55)
      face.box(s*4.196,2.743,.721,4.31,.38,.152,C.gold,3)
      face.box(s*4.196,1.457,.743,3.03,.319,.124,C.ink,3)
      g.box(s*w*.264,0,-.638,3.261,2.047,3.667,C.smoke,55)
      for(let j=0;j<5;j++)g.box(s*w*.264,.44+j*.279,1.193,2.879,.143,.211,slate,13)
      g.box(s*w*.264,2,0,3.673,.319,4.989,C.iron,3)
    }
    g.box(0,.023,0,6.372,.62,2.372,C.iron,55)
    g.box(0,.73,0,4.515,.315,1.437,C.tar,13)
  }else if(id==='K02'){
    fChain(ctx,face,w,H)
    fitting(ctx,g,'roof-tank',w*.274,.03,-d*.229)
    mast(g,-w*.306,d*.31,7.842)
  }else if(id==='K07'){
    g.box(0,0,0,w+.461,.434,d+.461,C.iron,3)
    g.box(0,.187,0,w+.536,.148,d+.539,C.mint,1)
    fitting(ctx,g,'condenser',.381,.399,-.298,PI/6,{width:1.438,height:1.624,depth:1.436})
    mast(g,-w*.31,-1.38,5.82)
  }else if(id==='K03'||id==='S10'){
    const laundrette=id==='K03',glow=laundrette?C.rose:C.mint
    g.box(0,0,0,w+.568,.881,d+.642,slate,13)
    for(const [angle,W,D] of [[0,w,d],[PI,w,d],[PI/2,d,w],[-PI/2,d,w]]){
      const a=root.local(0,0,angle).local(0,D/2)
      a.box(0,3.26,.379,W+.839,1.013,.861,C.tar,13)
      for(let j of [0,1])a.box(0,3.354+j*.683,.815,W+.892,.095,.16,glow,1)
      if(!angle||angle===-PI/2){
        const n=Math.floor(W*.55)
        for(let j=0;j<n;j++){
          const u=(j-(n-1)*.5)*1.159
          a.box(u,3.548,.84,.854,.361,.064,j%4===3?C.iron:brine,3)
        }
        ctx.lamp(a,0,1.326,3.027,laundrette?1:2)
      }
    }
    if(laundrette){
      mast(g,-2.488,-d*.211,5.84)
      fitting(ctx,face,'clock',0,H+.592,1.029,0,{width:2.42,height:2.42,depth:2.42})
      face.box(-1.556,H+.121,1.009,.297,3.228,.351,C.iron,13)
      face.box(-1.556,H+.174,.476,.309,.408,1.311,C.tar,13)
    }else{
      fitting(ctx,g,'roof-tank',0,.863,-d*.219)
      // The plate bridges the parapet and the illuminated cornice.
      const u=-w/2+.712
      face.box(u,H-.452,.139,.522,2.563,.377,C.iron,13)
      hangingClock(ctx,face.local(0,.321),u,H-.423,1.868)
    }
  }
}
function fChain(ctx,g,w,H){
  g.box(0,H-.816,.413,w+.78,.656,.893,C.iron,3)
  g.box(0,H-.447,.882,w+.397,.108,.11,C.rose,1)
  for(let j=0;j<7;j++){
    const u=(j-3)*2.46
    g.box(u,H-.86,.913,.861,.286,.037,C.cream,13)
    beam(g,[u-.21,H-.902,.943],[u-.092,H-.517,.943],.113,.091,C.ink)
  }
}
module.exports={church,yard,farm,store,landmark,ring,pointArch,truss}
