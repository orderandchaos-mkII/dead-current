// Venn Television & Radio. The surveyed shop opens on the long side.
// Turn through the door to face the trade-in consoles on the left and
// the demonstration rack on the right. The service door is beyond it.
'use strict'
const {C,PI,pair,oxide,tint,panel,flat,dial,mug,scraps}=require('./room-kit.cjs')
const {ivy}=require('./shop-details.cjs')
const half=PI/2
const coal=[.046,.054,.064],plastic=[.098,.113,.124],felt=[.106,.144,.138]
const nickel=[.359,.406,.397],teak=[.287,.167,.096],green=[.215,.98,.598]
const signals=[[.26,.796,1],[.194,1,.621],[.694,.98,1],[1,.223,.477],[.419,.532,1],[.584,1,.789]]
const dark=[3,8,19,25,28,32,41,48,57,64,68]
// centre along the aisle, width, overall height, cabinet front
const consoles=[
  [1.837,1.64,1.721,-1.21],[.265,1.393,1.32,-1.422],[-1.122,1.302,1.392,-1.423],
  [-2.419,1.188,1.083,-1.611],[-3.806,1.484,1.53,-1.348],[-5.116,1.018,1.147,-1.596]
]
function plan(){
  // Return to the entrance frame for the same clearance test as the
  // neighbouring shops. A truss of shelves is one continuous obstacle.
  function fit(name,x,z,w,d,height,u,v){
    return {name,x:z,z:-x,w:d,d:w,height,stand:{x:v,z:-u}}
  }
  return [
    fit('screens',2.063,1.433,1.814,10.684,2.998,.176,.873),
    ...consoles.map(([z,w,h,x])=>fit('screens',(x-2.96)/2,z,2.96+x+.113,w,h,x+1.173,z)),
    fit('screens',1.129,-6.694,2.692,1.092,2.993,.267,-5.138),
    fit('writing',-1.609,-6.694,2.672,1.092,.943,-.469,-5.161),
    fit('screens',-.268,6.66,2.633,1.163,2.993,.115,5.05),
    fit('tapes',-2.277,6.688,1.174,1.016,2.21,-1.916,5.049)
  ]
}

// The recessed glass gets an unbroken picture. The full 8-bit UV square
// is top-left first. The third byte is the receiver's own tuning number.
function television(g,crts,serial,w,h,depth,body){
  const large=serial<6,knobs=large||serial%3===0
  const lip=large?.102:.082,sw=Math.min(w*(knobs?.761:.861),(h-.145)*1.333)
  const sh=sw*.75,x=knobs?-w*.066:0,y=(h-sh)*.57
  g.box(0,0,-depth/2,w,h,depth,body,76)
  g.box(0,.017,-.024,w-.044,h-.039,.094,plastic,76)
  g.box(x,y-.035,.037,sw+.068,sh+.072,.043,coal,13)
  const lit=!dark.includes(serial),signal=signals[(serial*13+Math.floor(serial/8))%signals.length]
  const uv=[[0,0,serial],[255,0,serial],[255,255,serial],[0,255,serial]]
  const l=x-sw/2,r=x+sw/2,t=y+sh
  g.rect([l,t,lip],[r,t,lip],[r,y,lip],[l,y,lip],lit?signal:[.072,.113,.128],lit?73:59,[0,0,1],uv)
  const [u,b,v]=g.pt(x,y+sh/2,lip),[nx,,nz]=g.normal([0,0,1])
  crts.push([serial,v-275,b,500-u,nz,-nx,sw,sh,+lit])
  for(const s of pair){
    g.box(x+s*(sw/2+.018),y-.018,lip+.008,.036,sh+.038,.044,coal,13)
    g.box(x,y+(s===1?sh:-.025),lip+.007,sw,.025,.041,coal,13)
  }
  if(knobs){
    const u=.418*w,a=large?.059:.036
    for(let j=0;j<2;j++){
      const v=h*(.79-.191*j)
      dial(g,u,v,.052,a,nickel,13,8)
      dial(g,u,v,.075,a*.728,coal,13,8)
      panel(g,u,v,.098,.018,a*.71,C.chalk)
    }
    for(let j=0;j<(large?8:5);j++)panel(g,u,h*.218+j*.031,.054,w*.091,.016,coal)
  }
  const led=large?.038:.026
  panel(g,w*.393,.055,.059,led,led,lit?serial%3?green:C.gold:C.rose,1)
  panel(g,-w*.366,.052,.059,.072,.023,nickel)
  if(serial%4===2||serial===0||serial===25){
    const a=-w*.374
    panel(g,a,h-.149,lip+.04,.143,.139,C.cream)
    panel(g,a,h-.061,lip+.063,.117,.026,oxide)
    for(let k=0;k<2;k++)panel(g,a-.007,h-.113+k*.022,lip+.066,.087-.019*k,.013,coal)
  }
  if(serial===33){
    // A dealer's rosette is still pinned to the year's prize floor model.
    const u=w*.386,v=h-.081
    for(const s of pair)g.rect([u,v,.116],[u+.068*s,v,.116],[u+.113*s,v-.356,.116],
      [u+.024*s,v-.305,.116],oxide,13,[0,0,1])
    dial(g,u,v,.145,.111,oxide,13,16)
    dial(g,u,v,.163,.081,C.clay)
    dial(g,u,v,.188,.054,C.gold)
  }
}

function player(g,x,y,n){
  g.box(x,y,-.292,.684,.171,.58,plastic,13)
  g.box(x,y+.014,.011,.66,.135,.044,coal,13)
  panel(g,x-.083,y+.046,.048,.329,.052,nickel,13)
  panel(g,x-.084,y+.068,.069,.295,.03,coal)
  if(n%3)for(let j=0;j<3;j++)panel(g,x+.149+j*.046,y+.062,.068,.027,.042,green,1)
  if(n%4===1)g.prop('vhs',x-.102,y+.172,-.187,1.18,.21)
}

function rack(g,crts,w,n,base,depth){
  const pitch=w/n
  g.box(0,.029,-depth*.5,w,2.97,depth-.34,coal,76)
  for(let row=0;row<=3;row++){
    const y=.404+row*.827
    g.box(0,y,-depth*.5,w,.063,depth,plastic,76)
    g.box(0,y+.039,.016,w,.024,.034,nickel,13)
  }
  g.box(0,.046,-depth*.5,w,.127,depth,plastic,13)
  for(let k=0;k<n;k++){
    const u=pitch*((k+.5)-n/2)
    player(g,u,.173,k)
    for(let row=0;row<3;row++){
      const sn=base+row*n+k,y=.467+row*.827
      const width=Math.min(.972,pitch-.054)-.031*(sn%3)
      const skin=sn%7===2?nickel:sn%9===1?teak:plastic
      const a=g.local(u,-.073+.017*(sn%3),0,y)
      television(a,crts,sn,width,.729-.031*(sn%3),.71,skin)
      if(pitch>1.15&&sn%2){
        for(let j=0;j<5;j++)g.prop('vhs',u+.542,y+.049*j,-.153,.98,half)
      }
    }
  }
  for(let j=0;j<=n;j++)if(!(j%3)||j===n)
    g.box((pitch*j-w/2)*.995,.04,-.036,.035,2.914,.076,plastic,13)
}

function consolesForSale(g,crts){
  for(const [j,[z,w,h,x]] of consoles.entries()){
    const a=g.local(x,z,-half),foot=j===0?.43:j%2?.343:.474,d=2.938+x
    const finish=j%2?plastic:teak
    a.box(0,.035,-d*.5,w-.14,.141,d-.152,coal,13)
    a.box(0,.17,-d*.5,w,foot-.17,d,finish,76)
    a.box(0,foot-.069,-d*.5,w+.037,.072,d+.052,coal,13)
    for(let k=0;k<6;k++)panel(a,0,.181+k*(foot-.24)/6,.029,w-.101,.018,coal)
    television(a.local(0,0,0,foot),crts,j,w,h-foot,d,finish)
    a.box(0,h,-d/2,w+.036,.054,d+.054,finish,13)
    if(!j){
      const cloth=a.local(-.537,-.464,half,h+.054)
      flat(cloth,0,0,.812,.619,C.chalk,.018,13)
      for(let k=-4;k<=4;k++){
        const x=k*.089,v=.302-Math.abs(k)*.043
        panel(cloth,x,-v,.344,.088,v+.026,k%2?C.cream:C.chalk,13)
        panel(cloth,x,-v+.038,.37,.063,.036,teak)
      }
      ivy(cloth.local(.106,0,0,.022),.393)
      a.prop('radio',.116,h+.054,-.81,.984,.18)
    }
    if(!j||j===consoles.length-1){
      // The first surface encountered from either door is the side of
      // the cabinet. A louvred air return and the repair ticket live here.
      const side=a.local((j?1:-1)*w/2,-d/2,j?-half:half)
      side.box(0,foot+.046,.014,d-.139,h-foot-.092,.034,tint(teak,.734),76)
      for(let k=0;k<8;k++)panel(side,-.27,h-.149-.049*k,.055,.688,.026,coal)
      side.box(-.29,foot+.132,.047,.54,.293,.042,plastic,13)
      panel(side,-.337,foot+.192,.087,.307,.126,nickel,13)
      for(let k=0;k<4;k++)panel(side,-.36,foot+.212+.026*k,.108,.21+.014*(k%2),.011,coal)
      for(const s of pair)dial(side,-.103,foot+.266+.071*s,.097,.037,s===1?oxide:C.ink,13,8)
      panel(side,.466,h-.695,.056,.394,.495,C.chalk,13)
      panel(side,.466,h-.329,.086,.377,.097,oxide,13)
      panel(side,.472,h-.231,.115,.129,.105,C.cream)
      for(let k=0;k<6;k++)panel(side,.445,h-.604+.042*k,.089,.186+.069*(k%3),.018,plastic)
    }
    if(j===1||j===3||j===5){
      const small=a.local(-.09,-.19,0,h+.054)
      television(small,crts,j===1?6:j===3?7:8,.893,.664,.721,plastic)
      if(j===3){
        for(const s of pair)small.pipe([0,.66,-.43],[s*.415,1.07,-.485],.016,nickel,13,4)
      }
    }else if(j===2)player(a.local(0,-.126),0,h+.054,j)
    else{
      for(let k=0;k<3;k++)a.prop('vhs',.347,h+.054+.054*k,-.295,1.23,k*.06)
      a.box(-.415,h+.054,-.363,.09,.039,.238,coal,13)
      for(let k=0;k<4;k++)flat(a,-.415,-.413+.045*k,.056,.025,k===0?oxide:nickel,h+.115)
    }
  }
}

function badge(f){
  // Original fascia lettering, picked out on the back of the repair bench.
  f.box(0,0,0,1.848,.578,.104,coal,13)
  const v=[[0,1],[.5,0],[1,1]],e=[[1,1],[0,1],[0,0],[1,0]]
  const n=[[0,0],[0,1],[1,0],[1,1]]
  for(const [j,path] of [v,e,n,n].entries()){
    const at=([x,y])=>[(j-1.5)*.429+(x-.5)*.283,.099+y*.378,.086]
    for(let t=1;t<path.length;t++)f.pipe(at(path[t-1]),at(path[t]),.031,j?green:C.gold,1,5)
    if(j===1)f.pipe(at([0,.5]),at([.761,.5]),.031,green,1,5)
  }
}

function repair(g,crts){
  g.box(0,.032,-.59,2.616,.825,.895,plastic,13)
  g.box(0,.85,-.541,2.67,.093,1.086,teak,13)
  for(const x of [-.901,.901])for(let k=0;k<3;k++){
    g.box(x,.114+k*.226,-.119,.743,.197,.051,felt,13)
    panel(g,x,.196+k*.226,-.078,.174,.034,nickel)
  }
  g.box(0,.958,-1.024,2.494,1.229,.065,felt,13)
  g.box(0,2.112,-.849,2.548,.072,.501,plastic,13)
  g.box(0,2.059,-.749,1.62,.057,.091,green,1)
  badge(g.local(-.039,-1.018,0,2.555))
  g.prop('radio',-.476,2.19,-.858,1.13)
  g.prop('toolbox',.689,2.19,-.856,.937)
  television(g.local(-.675,-.168,0,.943),crts,62,.962,.766,.738,plastic)
  g.prop('desk-fan',.998,.943,-.805,1.236,.28)
  g.prop('cassette-deck',.155,.943,-.774,1.226)
  mug(g,.971,.943,-.319,C.cream)
  flat(g,.344,-.313,.618,.369,C.moss,.962)
  // The green mat is reserved for a loose repair part.
  for(let j=0;j<5;j++)g.box(-.565+.311*j,1.809,-.948,.064,.219,.063,j%2?nickel:oxide,13)
}

function room(ctx,g){
  // Dull, worn carpet tiles and a suspended acoustic ceiling.
  // Slab, binding and pile must occupy separate packed 1/64 m planes.
  flat(g,0,0,6.26,14.62,[.148,.226,.231],3/64,76)
  for(let j=0;j<10;j++)for(let k=0;k<24;k++){
    const x=(j-4.5)*.626,z=(k-11.5)*.609
    flat(g,x,z,.597,.577,tint(felt,.546+.123*Math.sin(76*j+27*k)),4/64,76)
  }
  for(let j=0;j<6;j++)for(let k=0;k<14;k++){
    const x=(j-2.5)*1.044,z=(k-6.5)*1.045
    g.box(x,3.222,z,1.018,.21,1.019,tint([.133,.215,.179],.89+.09*Math.sin(87*j+32*k)),76)
  }
  for(let k=-2;k<=2;k++){
    const z=k*2.986
    g.box(0,3.113,z,2.133,.118,.567,plastic,13)
    for(const s of pair){
      const colour=s===1&&k===-1?nickel:k===2?C.blue:green
      g.box(0,3.07,z+s*.114,1.917,.064,.103,colour,colour===nickel?13:1)
    }
    if(k===-1||k===2)ctx.lamp(g,0,z,2.687,k===2?0:2)
  }
  for(const s of pair){
    panel(g.local(0,s*7.289,s<0?0:PI),0,.03,.022,6.26,3.22,coal,76)
    const wall=g.local(s*3.13,0,s*half)
    const x=s===1?-5.22:-4.1,r=s===1?1.04:1.1
    for(const [l,h] of [[-7.31,x-r],[x+r,7.31]]){
      const u=(l+h)/2,w=h-l
      panel(wall,u,.03,.036,w,3.216,felt,76)
      wall.box(u,2.784,.06,w,.142,.094,plastic,13)
      wall.box(u,2.797,.114,w,.031,.029,tint(green,.536),1)
    }
  }
  scraps(g,-.93,-5.479,.448,4,C.cream,.084)
}

function showroom(ctx,shop,plot,cell){
  const {f}=shop,g=f.local(0,0,-half)
  const crts=[]
  plot.look=[21.95,293.6,22,283.1,-.078]
  plot.streetLook=[6.18,301.57,24.53,289.562,.093]
  plot.targets=[ctx.world(g,.174,-6.33)]
  for(const p of cell.items)ctx.hull(f,p.x,p.z,p.w,p.d,p.height)
  room(ctx,g)
  consolesForSale(g,crts)
  rack(g.local(1.225,1.433,half),crts,10.684,11,16,1.735)
  rack(g.local(1.129,-6.214),crts,2.692,2,56,1.025)
  rack(g.local(-.268,6.148,PI),crts,2.633,2,64,1.089)
  const service=g.local(-1.609,-6.148)
  repair(service,crts)
  const tapes=g.local(-2.277,6.24,PI)
  tapes.box(0,.037,-.472,1.174,2.171,.94,plastic,13)
  ctx.vennStock=[[service,.344,-.313,.962,'Signal']]
  for(let r=0;r<6;r++){
    const open=r===1||r===3||r===4
    tapes.box(0,.153+r*.316,open?.071:-.036,1.164,.048,open?.39:.156,teak,13)
    if(open)ctx.vennStock.push([tapes,r===3?.24:-.24,.122,.201+r*.316,r===3?'Signal':'Effects'])
    for(let j=0;j<12;j++){
      if(open&&(r===3?j>5:j<6))continue
      const x=(j-5.5)*.086,y=.201+r*.316
      tapes.box(x,y,.014,.068,.209+.023*(j%2),.138,j%3?coal:felt,13)
      panel(tapes,x,y+.089,.098,.051,.097,[nickel,C.cream,oxide][(r+j)%3])
    }
  }
  plot.crts=crts.sort((a,b)=>a[0]-b[0])
}

module.exports={plan,showroom}
