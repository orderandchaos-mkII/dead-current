// Kestrel, looking in from the south edge of each measured plan.
'use strict'
const {C,PI,TAU,floor,paint,pair,slate,brine,zinc,ochre,oxide,red,tint,flat,panel,dial,
       hoop,monitor,wheel,gauge,lever,windowBand,drips,spill,cord,scraps,slats,drain,runner,
       hands,beam,wire,mug,strip}=require('./room-kit.cjs')
const {stack,tapeBank,reel,brineBox}=require('./room-furniture.cjs')
const {grille,footfalls,boots,oilskin,towel,docket,serviceChart,hoist,hookCoil}=require('./room-dressing.cjs')
function pileOfTools(g,x,z,y,turn){
  const a=g.local(x,z,turn,y)
  a.box(0,0,0,2.109,1.291,.137,brine,13,true)
  for(let j=0;j<6;j++){
    const u=(j-2.5)*.311,v=.657+.178*Math.sin(j)
    a.box(u,v-.396,.136,.073,.484,.059,zinc,13)
    hoop(a,u,v+.142,.154,.099,.038,C.chalk,8)
    a.box(u,v-.426,.164,.111,.194,.089,j%2?red:slate,13)
  }
}
// A short hanging rail with doubled cloth at the fold. Keep hems
// inside the bench footprint so neither approach passes through fabric.
function laundry(g,x,z,y){
  const a=g.local(x,z,0,y)
  a.pipe([-1.336,0,0],[1.336,0,0],.042,C.iron,13,6)
  for(const x of pair)a.box(x*1.286,0,0,.052,1.94,.054,C.iron,13)
  for(let j=0;j<4;j++){
    const c=[C.cream,red,brine,C.chalk][j],x=(j-1.5)*.635,h=.86+.151*(j%3)
    for(let i=0;i<6;i++){
      const p=(k,v)=>[x+(k-3)*(.09+.008*v),.04-h*v,.061*Math.cos(2.8*k)-v*.063]
      a.rect(p(i,0),p(i+1,0),p(i+1,1),p(i,1),tint(c,.742+.22*(i%2)),13,[0,0,1])
      const end=(k,v)=>{const [u,y,z]=p(k,v);return [u,y,z+.022]}
      a.rect(end(i,.819),end(i+1,.819),end(i+1,.878),end(i,.878),j%2?C.cream:oxide,13,[0,0,1])
    }
    for(const s of pair)a.box(x+s*.179,-.087,.032,.051,.219,.097,ochre,13)
  }
}
// A mending frame lies along the weighing bench. The diamonds hang slack
// in the centre but remain taut at the weighted corners.
function fishingNet(g,x,z,h){
  const a=g.local(x,z,-PI/2)
  for(const s of pair)a.box(s*1.57,3.208,0,.067,h-3.205,.069,C.iron,13)
  a.pipe([-1.666,3.217,0],[1.666,3.217,0],.048,slate,13,6)
  const at=(j,k)=>{
    const d=j/15,t=k/8,sag=.357*Math.sin(PI*d)
    return [(d-.5)*3.136,3.182-t*1.365-sag*(t+.21),.227*t*Math.sin(d*PI*2)]
  }
  const line=(p,q,c,w)=>a.rect([p[0]-w,p[1],p[2]],[p[0]+w,p[1],p[2]],
    [q[0]+w,q[1],q[2]],[q[0]-w,q[1],q[2]],c,13,[0,0,1])
  for(let j=0;j<15;j++){
    if(!(j%2))a.box(at(j,0)[0],3.061,0,.127,.197,.158,j%4?ochre:C.chalk,13)
    for(let k=0;k<8;k++){
      const parity=(j+k)%2
      line(at(j,k+parity),at(j+1,k+1-parity),C.water,.021)
    }
    a.pipe(at(j,8),at(j+1,8),.034,C.tar,13,4)
  }
}
function ice(ctx,g,h,upper){
  const {place,lamp,hang}=hands(ctx,g,h)
  if(upper){
    windowBand(g,30.28,1.31,.242,6.262,1.739,brine,5,1)
    monitor(g,'terminal',27,.859,14.352,1.023,PI/2)
    g.prop('rotary-phone',27.184,.859,13.46,1,1.251)
    g.prop('desk-fan',27.03,.859,17.693,1.2,1.211)
    g.prop('returned-mail',27.282,.859,15.173)
    place('office-chair',28.927,14.94,-1.76)
    place('locker-bank',28.836,25.381,PI)
    place('vending-machine',26.431,25.238,PI)
    place('sofa',18.34,25.471,PI,.853)
    g.prop('punch-clock',30.582,1.238,9.409)
    g.prop('timecards',29.776,1.151,9.341)
    mug(g,27.679,.861,16.941,oxide)
    docket(g,27.219,.86,18.228)
    g.prop('radio',26.762,.86,12.481)
    g.prop('ashtray',27.414,.86,14.963)
    g.prop('watch-log',29.626,1.618,8.968,1.126,PI)
    g.prop('authority-flag',26.714,1.639,8.939,.913,PI)
    const station=g.local(29.971,9.232,PI)
    station.box(0,1.103,0,1.251,1.421,.111,brine,13)
    station.box(.076,1.165,.012,1.035,.918,.129,C.cream,13)
    oilskin(g.local(31.99,25.826,PI),0,2.302,0)
    boots(g,31.99,25.409,PI)
    place('bin',27.477,19.758)
    scraps(g,28.318,19.442,.659,5)
    runner(g,29.134,15.668,1.863,4.834,C.iron)
    lamp(28.16,15.82,2.953,2)
    hang(27.121,23.792,2.927,3)
    // The upper floor is a separate render cell. Put the cold store's
    // evaporator heads inside its fenced void, below the eye line.
    for(const x of [5,12,19])for(const z of [5,12,19]){
      g.box(x,.101,z,4.232,.296,3.41,slate,56)
      for(let j=0;j<6;j++)g.box(x,.41,z+(j-2.5)*.462,3.847,.107,.213,C.iron,13)
      flat(g,x+1.618,z,.064,2.87,C.mint,.529,1)
    }
    for(const x of [8.573,16.014,22.642])g.pipe([x,.421,1],[x,.421,25],.252,brine,13,10)
    return
  }
  fishingNet(g,10.237,14.831,h)
  footfalls(g,[14.831,24.514],[16.625,18.172],11)
  footfalls(g,[16.598,17.851],[20.963,9.405],15)
  footfalls(g,[20.931,8.837],[21.008,.96],12)
  g.box(17,3.18,25.611,4.716,.213,.272,slate,13)
  for(const s of pair)g.box(17+s*2.188,3.356,25.61,.108,h-3.346,.119,C.iron)
  strip(g,17.3,17.3,4.581,16.371)
  drain(g,14.313,17.611,14.416)
  for(const s of pair){
    const x=17+s*1.57
    for(let i=0;i<3;i++){
      const y=.13+i*.319
      g.box(x+.216*i*s,y,25.639,.212,3.111-y,.084,i%2?brine:[.257,.599,.541],59)
    }
  }
  const fan=g.local(12.45,.61)
  ;(ctx.coolers??=[]).push(fan.pt(0,3.492,.564))
  fan.box(0,2.584,0,10.331,1.868,.823,zinc,56)
  for(const x of [-3.2,0,3.2]){
    dial(fan,x,3.492,.451,.803,C.ink,13,16)
    for(let j=0;j<6;j++){
      const p=(v,r)=>[x+r*Math.cos(v+j*PI/3),3.492+r*Math.sin(v+j*PI/3),.473]
      fan.rect(p(0,.114),p(.225,.663),p(.613,.681),p(.492,.156),slate,13,[0,0,1])
    }
    for(let j=1;j<=3;j++)hoop(fan,x,3.492,.509,.236*j,.027,zinc)
    dial(fan,x,3.492,.564,.127,C.iron)
    for(let i=0;i<13;i++){
      const u=x+i*.202-1.22
      fan.pipe([u,2.64,.372],[u,2.281+.249*Math.sin(i*7.184+x),.402],.083,C.chalk,13,4,.01)
    }
  }
  windowBand(g.local(25,5.056,PI/2),0,1.47,.251,2.842,1.553,brine,3)
  windowBand(g,29.14,1.416,11.521,5.753,2.202,brine,4,2)
  g.prop('compressor',31.734,.938,6.456)
  g.prop('toolbox',30.138,.938,6.527)
  place('hand-truck',23.837,22.219,-.42)
  place('pallet-jack',21.155,19.729,.052)
  place('chest-freezer',31.89,12.039)
  place('changing-bench',28.272,25.36,PI)
  g.prop('market-scale',11.141,.875,15.887,1.461,1.098)
  g.prop('ration-tin',11.257,.875,17.231)
  mug(g,10.85,.875,17.051)
  brineBox(g,11.14,.875,14.014)
  for(const [x,z,n] of [[13.031,19.461,2],[12.934,20.313,1],[22.437,17.123,3],[22.437,16.291,2]]){
    for(let j=0;j<n;j++)brineBox(g,x,.036+j*.524,z,j===n-1)
    ctx.hull(g,x,z,1.108,.781,n*.524)
  }
  boots(g,11.542,20.461)
  oilskin(g.local(28.827,25.827,PI),0,2.551,0)
  oilskin(g.local(27.952,25.827,PI),0,2.469,0,brine)
  towel(g,11.184,.875,20.018,.549,.567)
  docket(g,11.38,.876,18.838)
  g.prop('wall-shelf',25.612,2.209,3.476,1.174,PI/2)
  spill(g,13.996,21.876,2.466,1.437)
  lamp(13.434,17.373,3.191,0,3.8)
  hang(21,2.547,3.33,1)
  g.box(21,2.97,.348,2.331,.117,.146,C.rose,1)
  g.box(21,3.446,.451,4.437,1.127,.681,zinc,56)
  for(let j=0;j<6;j++)g.box(21,3.573+.151*j,.851,4.089,.096,.181,C.iron,13)
  for(let j=0;j<22;j++){
    const u=19.079+.186*j
    g.pipe([u,3.471,.841],[u,3.234+.13*Math.cos(j*7),.871],.073,C.chalk,13,4,.006)
  }
  for(let i=0;i<3;i++)brineBox(g,19.489+i*1.114,.033,22.804)
  ctx.hull(g,20.603,22.804,3.352,.791,.643)
  for(let j=0;j<3;j++)fan.box((j-1)*3.2,2.751,.477,2.759,.057,.111,C.mint,1)
  for(let j=0;j<2;j++)g.pipe([22.039+.271*j,3.71,5.466],[22.039+.271*j,3.71,24.89],.118,slate,13,7)
  g.prop('punch-clock',25.641,1.322,11.547,1.092)
  g.prop('timecards',26.438,1.218,11.447)
  hang(20.697,18.777,3.117,1,.273)
}
function customs(ctx,g,h){
  const {place,hang}=hands(ctx,g,h)
  strip(g,8.841,7.929,3.832,12.53)
  const wall=g.local(7.364,14.114,-PI/2)
  for(const [z,w] of [[0,5.637],[-7.48,4.536]]){
    panel(wall,z,.744,0,w,2.443,C.ink)
    grille(wall,z,.791,.037,w,2.424)
    wall.box(z,1.227,.12,w,.137,.089,oxide,13)
  }
  grille(g,3.941,1.247,11.368,5.554,1.861)
  monitor(g,'terminal',5.071,.844,17.818,1.034,PI)
  g.prop('returned-mail',4.182,.844,17.681,1.18)
  g.prop('ashtray',2.466,.844,17.37)
  mug(g,4.592,.844,18.309)
  for(let i=0;i<4;i++){
    const x=3.243+.231*i
    g.box(x,.858,18.199,.151,.04,.124,C.iron,13)
    g.pipe([x,.881,18.195],[x,1.029,18.195],.031,C.wood,13,6,.069,true)
  }
  docket(g,2.807,.845,18.244)
  g.prop('watch-log',4.334,1.691,10.977,1.582,PI)
  g.prop('timecards',3.462,1.341,10.926,1.221,PI)
  g.prop('shutter-chain',6.722,.879,10.934,1.328,PI)
  hookCoil(g.local(1.549,10.91,PI),0,2.408,0,C.tar)
  stack(g,2.692,1.078,6.641,1.043,.804,.516,ochre)
  stack(g,2.629,1.596,6.677,.981,.756,.342,oxide)
  g.prop('till',2.458,.858,20.329,1,PI/2)
  g.prop('receipt-roll',2.691,.858,20.831)
  g.prop('timecards',4.245,1.262,11.499)
  g.prop('authority-flag',7.446,1.245,12.452,1.017,PI/2)
  g.prop('punch-clock',7.529,1.285,16.467,.789,PI/2)
  place('office-chair',4.772,19.309,2.955)
  place('pallet-jack',10.787,5.131,-.091)
  place('hand-truck',12.192,19.927,-.517)
  place('warehouse-rack',4.415,.714)
  g.prop('cable-reel',2.991,1.078,7.864,.982,PI/2)
  g.prop('crate',2.991,1.078,3.543,1.056)
  stack(g,11.425,.688,15.84,1.773,1.394,.78,C.wood)
  stack(g,11.31,1.488,15.86,1.541,1.221,.68,slate)
  ctx.hull(g,11.425,15.84,1.773,1.394,1.494,.6875)
  scraps(g,8.434,19.82,.719,6)
  hang(4.831,16.516,2.739,3)
  hang(10.848,17.227,3.126,1)
  windowBand(g,14.336,2.902,.239,6.659,1.442,[.29,.6,.5],5,2)
}
function wash(ctx,g,h){
  const {place,hang}=hands(ctx,g,h)
  for(let x=1;x<10;x++)for(let z=1;z<16;z++)if((x+z)%2)
    flat(g,x+.5,z+.5,.97,.97,[.127,.253,.247],paint,11)
  const side=g.local(10.738,11.376,PI/2)
  windowBand(side,0,1.691,.01,8.917,2.033,[.247,.459,.521],6,4)
  for(let i=0;i<3;i++)g.box(2.092,2.634,6.056+i*2.8,1.13,.539,1.163,C.iron,56)
  g.prop('till',2.236,.862,1.58)
  windowBand(g,2.517,1.311,.237,3.913,1.721,[.184,.319,.486],3)
  for(let i=0;i<4;i++){
    const x=9.97,z=6.123+i*.393
    g.box(x,.969,z,.359,.693,.298,i%2?C.chalk:oxide,13)
    g.box(x,.976,z,.372,.211,.316,brine,13)
    g.box(x,1.667,z,.181,.094,.174,C.iron,13)
  }
  g.prop('rotary-phone',1.456,.858,1.939)
  g.prop('receipt-roll',2.732,.862,1.78)
  g.prop('bottle',10.121,.969,6.828)
  g.prop('shopping-basket',9.271,.515,11.878,1.283)
  g.prop('laundry-rack',8.709,.519,11.358,.837)
  laundry(g,8.538,11.244,2.929)
  place('vending-machine',10.193,9.101,-PI/2)
  place('changing-bench',.684,3.626,PI/2)
  place('folding-chair',7.955,10.127,-1.892)
  // Somebody pushed the loose waiting seats into a camp bed.
  for(let j=0;j<4;j++)place('canteen-chair',1.517+.579*j,16.394,PI)
  const a=g.local(2.433,16.381)
  a.box(-.772,.494,0,.459,.179,.412,C.cream,13)
  a.box(-.063,.501,-.03,.927,.202,.552,C.moss,13)
  a.box(.406,.498,-.03,.459,.166,.547,C.wood,13)
  a.box(.157,.174,-.302,.706,.492,.053,C.wood,13)
  a.box(.284,.173,-.339,.08,.487,.021,red,13)
  mug(a,.843,.504,-.051)
  g.prop('suitcase',1.476,floor,15.861,.781)
  g.prop('stitched-rabbit',2.684,.701,16.376,.819,PI)
  towel(g,9.567,.519,12.622,.547,.327,brine)
  g.prop('radio',2.918,.861,1.357)
  for(const t of [0,1,2])g.box(9.969,1.019+.117*t,7.776,.682,.1,.324,t===2?brine:C.chalk,13)
  place('shopping-basket',3.178,11.507,0,1.431)
  spill(g,3.675,11.248,2.4,1.3,C.glass,.0625)
  drips(g.local(3.056,11.52,-PI/2),0,.609,0,1.063,4,slate)
  hang(7.421,13.953,2.958,1,.284)
}
function relay(ctx,g,h,upper){
  const {place,lamp}=hands(ctx,g,h)
  if(upper){
    for(const x of [1.037,3.44,7.143]){
      place('cable-reel',x,1.14,.372,1.482)
      g.prop('wire-bundle',x+.11,1.937,.244,x<2?.498:.71)
    }
    for(const z of [2,8.789,11.732]){
      g.prop('wire-bundle',.29,1.441,z,.92,PI/2)
      g.prop('fuse-box',.45,1.081,z,.787,PI/2)
    }
    for(let j=0;j<3;j++){
      const x=11+j*1.845
      monitor(g,'terminal',x,.858,10.679)
      wire(g,[x,1.127,10.291],[x+.192,.099,9.718],.184,.038,C.tar)
      cord(g,[[x+.192,9.718],[x-.039,9.291],[x+.421,8.417]],j?C.ink:oxide)
      g.box(x+.42,.123,8.458,.371,.429,.191,slate,13)
      g.pipe([x+.417,.061,8.443],[x+.417,3.797,8.443],.057,C.tar,13,6)
      g.prop('wire-bundle',x+.392,1.697,8.502,.448)
    }
    for(const k of [0,1,2]){
      const z=10.194+k*.191
      g.pipe([5.292,3.183,z],[17.781,3.183,z],.07,slate,13,6)
      wire(g,[5.526,3.183,z],[8.419,3.183,z],.421+.116*k,.041,k===1?oxide:C.tar)
      g.box(5.294,3.114,z,.091,.793,.123,C.tar)
      g.box(17.781,3.114,z,.091,.793,.123,C.tar)
    }
    g.prop('rotary-phone',11.899,.859,10.737,.919)
    g.prop('boombox',15.532,.86,10.521,.84)
    g.prop('soda-can',13.718,.862,10.744)
    docket(g,13.523,.863,11.172)
    mug(g,10.334,.861,10.974)
    place('office-chair',12.528,12.328,-2.639)
    place('folding-chair',16.124,12.328,2.617)
    place('rolling-cabinet',9.201,10.333,0,.959)
    place('locker-bank',16.802,.629)
    cord(g,[[1.31,1.362],[1.947,2.176],[2.269,2.553],[1.913,3.177],[2.497,3.736],[3.655,3.699],[5.149,4.837]])
    scraps(g,14.236,12.819,.603,4)
    lamp(12.542,10.934,2.915,2,3.644)
    g.prop('cassette-deck',16.264,.858,10.623)
    g.prop('vhs',16.112,.858,11.149)
    for(const x of [8.682,10.611,13.532,15.203]){
      wire(g,[x,3.907,.31],[x,3.907,8.017],.931,.047,C.ink)
      wire(g,[x+.102,3.907,.31],[x+.102,3.907,8.017],1.132,.034,oxide)
    }
    lamp(11.95,5.412,3.348,0)
    return
  }
  const side=g.local(12.723,6.97,PI/2)
  for(const u of [-3.834,-2.653,-1.21,3.855]){
    monitor(side,'terminal',u,.891,0,1.1,u>0?.373:.193)
    side.box(u,.895,-.557,1.043,1.63,.201,slate,13)
    for(const s of pair){
      gauge(side,u+s*.239,2.076,-.331,.167,.979+s*.572)
      for(let j=0;j<2;j++)panel(side,u+s*.219,1.72+j*.097,-.43,.236,.054,j?C.gold:C.rose,1)
    }
  }
  side.prop('cassette-deck',.073,.891,-.192,1.189)
  side.prop('vhs',-.31,.891,.337)
  side.prop('returned-mail',3.033,.891,.12,1.25,.17)
  mug(side,.781,.891,.144)
  hoop(side,.379,1.154,.431,.224,.041,C.ink)
  for(const s of pair)side.box(.379+s*.218,.923,.45,.101,.212,.149,C.tar,13)
  place('office-chair',10.883,7.182,1.242)
  place('locker-bank',4.978,13.275,PI)
  g.prop('conduit',5.489,.554,3.637,1.12,PI/2)
  const patch=g.local(5.487,1.518,-PI/2)
  patch.box(0,1.02,0,1.916,1.919,.197,slate,13)
  for(let j=0;j<5;j++)for(const t of pair){
    panel(patch,t*.466,1.334+.31*j,.123,.781,.193,C.ink)
    for(let k=0;k<3;k++)dial(patch,t*.466+(k-1)*.241,1.422+.31*j,.148,.049,
        j===1&&k?C.mint:j===3?red:ochre,j===1?1:13,6)
  }
  for(const x of [7,7.671,8.342]){
    wire(g,[x,3.652,.159],[x+.173,2.873,1.138],.463,.04,C.ink)
    g.pipe([x,3.665,.189],[x,4.824,.189],.056,C.iron,13,6)
  }
  g.prop('timecards',17.79,1.483,8.879,.843,-PI/2)
  g.prop('toolbox',3.046,.75,2.213,1.159)
  g.prop('sentry-radio',15.945,1.157,4.077,1.103,-PI/2)
  tapeBank(g,7.414,.711,3.082,3.123)
  ctx.hull(g,7.414,.711,3.082,.892,3.159)
  windowBand(g,10.684,1.463,.234,2.913,1.819,[.221,.632,.427],3)
  for(let i=0;i<3;i++){
    const x=5.721+i*.193
    g.pipe([x,3.574,.21],[x,3.574,13.612],.074,slate,13,6)
    wire(g,[x,3.551,3.881],[x,3.576,8.061],.858+i*.255,.049,i===2?oxide:C.tar)
  }
  cord(g,[[12.535,11.597],[11.96,11.772],[10.614,11.369],[10.055,10.815],[9.043,10.781],
    [7.066,11.373],[6.452,11.123],[6.349,10.085],[5.192,9.426]])
  scraps(g,11.16,6.574,.513,4)
  drain(g,8.687,7.121,7.993,.511)
  lamp(10.873,8.333,3.012,2,2.57)
  lamp(7.963,2.517,3.381,2,3.383)
}
function winchOnWall(g){
  const a=g.local(9.436,1.053)
  for(let j=-4;j<=4;j++)a.pipe([j*.131-.062,3.287,0],[j*.131+.062,3.287,0],.427,ochre,13,10)
  for(const s of pair){
    a.pipe([s*.612,3.287,0],[s*.732,3.287,0],.609,C.iron,13,12,.616,true)
    a.box(s*.735,3.134,-.172,.159,.368,.641,slate,13)
  }
  a.pipe([0,3.287,.396],[0,6.874,.396],.051,ochre,13,6)
}
function barn(ctx,g,h,upper){
  const {place,hang}=hands(ctx,g,h)
  slats(g,8,9.5,15.625,18.622,C.wood,floor)
  if(upper){
    for(let i=0;i<3;i++){
      const x=2.83+2.67*i
      g.box(x,3.483,11.058,.226,.336,12.748,C.wood,57)
      for(const z of [6.814,16.893]){
        g.box(x,.062,z,.254,3.455,.259,C.wood,57)
        beam(g,[x,1.136,z],[x,3.638,z+(z<12?3.192:-3.192)],.179,.177,ochre)
      }
      for(let j=0;j<3;j++){
        const z=8.682+2.985*j
        stack(g,x,.126,z,2.393,2.68,.674,ochre)
        if((i+j)%3===1)stack(g,x,.81,z,2.121,2.34,.741,C.wood)
      }
    }
    for(const z of [6.814,16.893])g.box(5.491,3.362,z,8.731,.294,.331,C.wood,57)
    g.box(8.139,3.437,3.463,.291,.323,6.469,C.wood,57)
    hookCoil(g,6.738,2.161,.177)
    hookCoil(g,7.764,2.149,.177,C.wood)
    g.prop('welding-mask',7.456,.862,2.543)
    g.prop('fuel-can',5.339,.863,1.484)
    oilskin(g.local(15.814,10.071,PI/2),0,2.119,0,brine)
    towel(g,5.992,.862,3.007,.601,.489,oxide)
    place('hand-truck',10.928,17.946,-.621)
    for(let i=0;i<34;i++)flat(g.local(10.746+.511*Math.cos(i),6.891+.293*i,i),0,0,.041,.259,ochre,.054)
    g.prop('cable-reel',6.085,.859,2.061)
    g.prop('toolbox',8.226,.859,1.93)
    hoist(g,8.139,4.616,1.128,3.491,.947)
    place('rolling-cabinet',15.291,8.42,-PI/2)
    hang(6.351,3.43,2.802,3)
    return
  }
  for(const [x,z] of [[1.313,8.95],[4.794,8.95],[1.313,17.353],[4.794,17.353]]){
    g.box(x,floor,z,.251,h,.26,C.wood,57)
    ctx.hull(g,x,z,.258,.26,h)
  }
  g.box(3.082,3.593,13.199,4.167,.26,8.63,C.wood,57)
  for(let j=0;j<4;j++){
    const z=10+j*2.081
    stack(g,3.195,3.853,z,3.071,1.807,1.351,ochre)
    g.box(5.046,3.751,z,.09,1.558,.081,C.wood,13)
  }
  for(const y of [4.364,5.226])g.box(5.061,y,13.16,.108,.105,8.579,C.wood,13)
  g.box(11.411,5.587,11.127,.376,.441,10.684,C.wood,57)
  hoist(g,11.38,13.291,2.611,5.587,1.298)
  const right=g.local(15.808,9.859,PI/2)
  hookCoil(right,.272,3.435,0)
  oilskin(right,.622,2.219,0)
  boots(g,15.458,10.474,-PI/2)
  g.prop('wall-shelf',15.552,2.328,7.338,1.194,-PI/2)
  // A patched canvas slung over the stored hay, open at the aisle end.
  for(const z of [10.961,15.139]){
    for(let i=0;i<10;i++){
      const p=(k,t)=>[1.514+.271*k+.048*Math.cos(k)*t,
        1.727-.088*Math.abs(k-5)/5-.711*t+.067*Math.sin(k),
        z+1.261+.048*Math.cos(k)+.078*t]
      const q=(k,v)=>[p(k,0)[0],1.742+.073*Math.sin(k),v]
      g.rect(q(i,z-.822),q(i+1,z-.822),p(i+1,0),p(i,0),tint(C.moss,1+.151*(i%2)),13,[0,1,0])
      g.rect(p(i,0),p(i+1,0),p(i+1,1),p(i,1),tint(brine,.691+.213*(i%2)),13,[0,0,1])
    }
  }
  for(let j=0;j<3;j++)g.pipe([1.29+.231*j,1.016,4.721],[1.29+.231*j,1.684,4.721],.097,slate,13,7,.083,true)
  g.prop('toolbox',2.072,1.016,2.672)
  g.prop('ashtray',13.43,.906,15.336)
  mug(g,13.921,.906,15.497)
  g.prop('market-scale',14.173,.906,14.932,1.135)
  g.prop('toolbox',11.759,.906,15.048,1.127)
  g.prop('fuel-can',1.871,1.016,4.259)
  stack(g,6.062,.548,7.136,3.079,1.84,1.25,ochre)
  ctx.hull(g,6.062,7.136,3.079,1.84,1.25,.547)
  place('workbench',14.97,8.334,-PI/2)
  for(let i=0;i<97;i++){
    const x=5.754+1.212*Math.sin(4.31*i)+1.23*Math.cos(i*.741),z=8.811+.092*i
    flat(g.local(x,z,i),0,0,.046,.247+.12*Math.sin(i),ochre,.071)
  }
  for(let i=0;i<13;i++){
    const u=7.143+.351*i
    panel(g,u,1.712+.523*Math.sin(i),.237,.056,3.787,[.388,.228,.329],1)
    panel(g,u,4.889+.315*Math.cos(i),.254,.046,.812,C.rose,1)
  }
  for(const y of [2.087,4.371,5.217])g.box(9.322,y,.297,5.318,.176,.19,C.wood,57)
  beam(g,[6.764,2.106,.411],[11.783,4.386,.411],.126,.14,C.wood)
  g.box(9.534,1.763,.743,2.277,2.839,.347,C.wood,57)
  winchOnWall(g)
  g.prop('shutter-chain',10.39,1.026,1.292,1.467)
  ctx.hull(g,9.541,.739,2.27,.347,2.839,1.763)
  for(let i=0;i<3;i++)g.box(3.067,1.857+i*.633,9.019,3.491,.197,.168,C.wood,57)
  place('cable-reel',5.476,16.146,.457,.696)
  pileOfTools(g,15.79,9.209,1.711,PI/2)
  hang(7.21,11.43,3.252,2,.46)
  hang(13.666,15.359,2.807,3)
}
function mill(ctx,g,h,upper){
  const {place,hang,lamp}=hands(ctx,g,h)
  if(upper){
    for(const u of [3,8,13]){
      g.pipe([u,.673,.189],[u,.673,18.31],.474,brine,13,10)
      for(let z=2;z<18;z+=3.4)g.pipe([u,.673,z],[u,.673,z+.239],.597,slate,13,10)
    }
    for(const [j,id] of ['motor','gearbox','welder'].entries()){
      const x=3.667+j*4
      g.prop(id,x,.858,23.72)
      g.prop(['toolbox','oil-pan','welding-mask'][j],x+.951,.858,23.372)
      g.box(x,3.078,21.622,.214,.29,8.229,slate,56)
      for(const z of [19.633,24.84])g.box(x,3.371,z,.124,.536,.131,C.iron)
      g.pipe([x,.65,18.231],[x,.65,18.439],.593,slate,13,10,.593,true)
    }
    g.box(8,3.374,21.82,15.881,.271,.302,ochre,56)
    for(const j of [0,1,2]){
      const v=j*.614+22.953
      g.pipe([.214,2.947,v],[17.171,2.947,v],.143,j===1?oxide:brine,13,8)
      for(const x of [2,7,12,16.913])g.box(x,2.726,v,.097,1.146,.387,C.iron,13)
    }
    for(const x of [3,8,13]){
      for(const z of [2.146,6.226,10.357,14.433]){
        g.box(x,.129,z,1.362,.518,.591,slate,56)
        g.box(x+.569,.321,z,.072,.373,.238,ochre)
      }
      wheel(g,x,.769,18.614,.478,oxide,4)
    }
    g.prop('gas-bottle',12.747,.033,24.838)
    g.prop('gas-bottle',13.164,.033,24.781)
    ctx.hull(g,12.947,24.813,.783,.409,1.56)
    docket(g,3.243,.866,23.277)
    towel(g,8.397,.866,24.407,.546,.478)
    mug(g,7.002,.86,23.512,oxide)
    for(const x of [8.628,4.242,11.707])pileOfTools(g,x,25.776,1.39,PI)
    serviceChart(g,19.27,1.124,13.473)
    g.prop('wire-bundle',19.671,2.55,13.521,.867)
    oilskin(g,21.118,2.191,13.414)
    g.pipe([19.586,2.821,16.591],[19.586,3.343,16.591],.451,slate,13,10)
    g.pipe([19.586,3.343,16.591],[25.841,3.343,16.591],.357,brine,13,10)
    for(const x of [20.291,22.267,25.313])g.pipe([x,3.343,16.591],[x+.172,3.343,16.591],.414,slate,13,10)
    place('drill-press',17.283,24.718,PI)
    place('rolling-cabinet',21.492,17.219,-PI/2)
    g.prop('fuel-can',21.52,1.003,17.419,.822)
    place('compressor',24.182,24.348,PI)
    place('workbench',20.483,1.453)
    drain(g.local(12.983,20.396,PI/2),0,0,20.673,.427)
    strip(g,23.011,15.487,2.286,10.692)
    cord(g,[[10.897,23.383],[10.717,22.471],[12.672,22.074],[13.746,22.791],[13.187,24.822]])
    spill(g,18.622,18.793,3.547,1.067)
    lamp(7.609,22.549,2.745,2,4.404)
    lamp(20.08,2.533,2.837,3,3.096)
    place('locker-bank',25.369,5.283,-PI/2)
    windowBand(g,21.936,1.126,.239,6.757,1.362,brine,4)
    hang(19.37,14.273,2.821,1)
    return
  }
  strip(g,13.688,14.549,2.819,20.839)
  drain(g,15.974,15.183,8.206,.51)
  spill(g,12.356,19.741,3.223,1.184)
  for(const [x,z,w,d,y] of [[5.071,9.63,3.056,5.385,1.0625],[19.449,15.624,2.362,5.762,.6875]]){
    for(let j=0;j<5;j++)
      g.box(x,y+.215*j,z,w-.039*j,.152,d-.015*j,j%2?slate:zinc,56)
    ctx.hull(g,x,z,w,d,1.058,y)
  }
  place('lathe',10.187,2.167)
  place('drill-press',19.337,24.932,PI)
  place('welder',24.377,19.426,-.501)
  place('gas-bottle',24.286,18.958)
  g.prop('motor',17.271,.938,21.834)
  g.prop('welding-mask',18.338,.938,22.019)
  g.prop('oil-pan',20.934,.938,21.769)
  g.prop('toolbox',21.442,.938,22.262,.788)
  hoist(g,13.427,17.938,2.864,6.333,1.49)
  towel(g,18.918,.938,22.505,.731,.612)
  mug(g,19.522,.938,22.275,oxide)
  g.prop('fuel-can',21.643,.938,21.218,.749)
  g.prop('gas-bottle',1.212,.032,8.218,1.234)
  ctx.hull(g,1.212,8.218,.451,.451,1.931)
  serviceChart(g.local(25.739,13.221,PI/2),0,1.129,0)
  spill(g,14.884,12.989,1.813,2.139)
  footfalls(g,[14.058,22.48],[13.327,16.221],10)
  g.prop('lathe',5.012,2.077,9.707,1.43,PI/2)
  pileOfTools(g,23.776,4.469,1.174,0)
  g.prop('steam-pipes',6.82,.032,.491,1.31)
  for(let i=0;i<4;i++)g.pipe([10.567+.297*i,4.747,.208],[10.567+.297*i,4.747,6.843],.119,C.iron,13,7)
  g.box(12.83,6.333,17.938,10.791,.304,.37,ochre,56)
  g.prop('punch-clock',20.126,1.283,4.533)
  g.prop('timecards',21.041,1.29,4.463)
  grille(g,5.223,1.063,12.853,3.657,1.919,ochre)
  lamp(18.052,20.885,3.592,3,3.32)
  hang(11.19,18.86,4.217,1,.479)
}
function toll(ctx,g,h){
  const {place,hang}=hands(ctx,g,h)
  const east=g.local(6.736,3.954,PI/2)
  windowBand(east,0,1.365,0,4.477,1.573,[.169,.465,.536],4)
  windowBand(g,1.568,1.509,.231,2.34,1.534,brine,2)
  monitor(g,'terminal',5.594,.735,2,1.013,-.258)
  g.prop('rotary-phone',4.621,.735,2.11)
  g.prop('receipt-roll',4.067,.735,2.193)
  g.prop('returned-mail',6.013,.861,3.77)
  g.prop('kettle',3.888,.735,1.989,1.257)
  mug(g,5.795,.861,4.851)
  mug(g,4.264,.736,1.746,oxide)
  docket(g,4.186,.734,2.119)
  g.prop('returned-mail',.849,1.183,2.484,1.177,.308)
  g.prop('soda-can',1.171,1.183,2.798,1.073)
  g.prop('watch-log',.184,1.524,2.582,1.311,PI/2)
  g.prop('timecards',.248,1.598,1.437,1.149,PI/2)
  g.pipe([.902,1.174,1.117],[.902,1.781,.743],.049,slate,13,6)
  wire(g,[.218,1.813,.607],[.878,1.762,.741],.395,.041,C.ink)
  wire(g,[1.157,1.647,.661],[1.441,.231,.674],.231,.039,C.ink)
  cord(g,[[1.362,.682],[2.163,1.069],[2.517,1.213],[2.971,1.847]])
  g.box(6.677,2.103,3.036,.157,.081,1.811,slate,13)
  const rail=g.local(6.518,3.031,PI/2)
  for(let j=0;j<6;j++){
    const u=(j-2.5)*.261,y=1.619+.064*(j%3)
    panel(rail,u,y,0,.232,2.136-y,j%3?C.cream:oxide,13)
    rail.box(u,2.019,-.061,.041,.177,.221,C.tar,13)
    for(let k=0;k<3;k++)panel(rail,u,y+.094+.059*k,.022,.148,.017,C.iron)
  }
  g.prop('punch-clock',5.437,1.388,.344)
  g.prop('timecards',6.168,1.256,.272,.841)
  g.box(.855,1.166,.616,.548,.691,.43,brine,13)
  gauge(g,.921,1.891,.937,.667,1.041)
  place('office-chair',4.743,3.687,2.649)
  towel(g.local(4.743,3.687,.493),.041,1.127,.334,.42,.481,C.plum)
  place('locker',.651,6.282,PI/2)
  scraps(g,4.951,4.92,.631,5)
  hang(4.333,2.352,2.612,3,.264)
}
function pressure(ctx,g,h){
  const {place,hang}=hands(ctx,g,h)
  g.pipe([10,3.334,6],[10,4.04,6],.469,brine,13,10)
  g.pipe([10,4.019,6],[13.899,4.019,6],.478,brine,13,10,.478,true)
  for(const x of [10.477,11.014,13.543])g.pipe([x,4.019,6],[x+.149,4.019,6],.567,zinc,13,10)
  const left=g.local(4.399,3.045,-PI/2)
  left.box(0,.111,0,1.534,2.729,.129,slate,56)
  wheel(left,0,1.612,.401,.811)
  g.prop('pressure-gauge',9.32,.859,8.352,1.177)
  g.prop('manifold',10.177,.977,2.998,.98,PI)
  serviceChart(g.local(.206,4.347,-PI/2),0,1.126,0)
  g.prop('toolbox',1.363,.938,9.86)
  g.prop('fuel-can',1.185,.938,10.213,.733)
  g.prop('welding-mask',11.696,.861,8.537,.793)
  mug(g,10.112,.861,8.742,oxide)
  g.prop('oil-pan',11.692,.983,2.53)
  hookCoil(g.local(3.937,3.614,PI/2),0,2.136,0,C.tar)
  oilskin(g.local(3.951,2.441,PI/2),0,2.168,0)
  footfalls(g,[6.969,12.336],[6.274,6.718],10)
  g.prop('oil-pan',2.587,.938,10.094)
  place('generator',2.548,1.069,.045)
  place('gas-bottle',.651,7.923)
  g.prop('steam-pipes',6.648,.043,.473)
  drain(g,7.415,9.983,4.541)
  spill(g,6.342,6.878,3.172,1.962)
  cord(g,[[9.746,9],[9.763,9.721],[9.285,10.114],[8.655,10.043],[8.367,9.59],[8.836,9.15],[9.415,9.562]])
  for(let i=0;i<10;i++){
    const a=i*TAU/10
    g.pipe([10+Math.cos(a),1.99+Math.sin(a),7.71],[10+Math.cos(a),1.99+Math.sin(a),7.789],.071,C.tar,13,6,.071,true)
  }
  windowBand(g,10.968,1.707,.285,4.926,1.689,[.176,.449,.543],4)
  hang(8.224,8.448,2.98,2)
  hang(3.078,8.92,2.746,3)
}
// A two-ink shipping line advert above the ticket windows. The second
// one is a night crossing. Both use the same low-slung car ferry profile.
function passage(g,x,y,z,night){
  const a=g.local(x,z,0,y),paper=night?C.glass:ochre,ink=night?C.ink:slate
  a.box(0,-.082,0,3.884,2.022,.121,C.iron,13,true)
  panel(a,0,0,.073,3.759,1.863,paper,13)
  dial(a,1.024,1.226,.096,.486,night?C.rose:C.cream,13,20)
  panel(a,0,0,.113,3.736,.381,night?brine:C.clay,13)
  a.rect([-1.349,.271,.136],[1.248,.271,.136],[1.617,.834,.136],[-1.511,.733,.136],ink,13,[0,0,1])
  panel(a,-.09,.714,.117,2.083,.387,ink)
  for(const s of pair)panel(a,-.146+.55*s,1.026,.141,.343,.427,ink)
  for(let i=0;i<11;i++)panel(a,(i-5)*.179,.882,.161,.126,.108,night?C.cream:ochre,night?1:13)
  for(let j=0;j<5;j++)panel(a,-1.043+.414*j,.106+.051*(j%3),.181,.353,.021,C.cream)
}
function ferry(ctx,g,h,upper){
  const {place,hang,lamp}=hands(ctx,g,h)
  for(const x of [7,20,33])
    windowBand(g,x,upper?1.261:1.587,.267,11.221,upper?2.04:3.247,[.195,.38,.471],6,2)
  if(upper)windowBand(g,46,1.261,.267,11.221,2.04,[.195,.38,.471],6,2)
  else windowBand(g,44.284,1.587,.267,7.814,3.247,[.195,.38,.471],4,1)
  if(upper){
    for(const x of [19,29,39,47]){
      g.box(x,.125,15.71,.21,3.76,.231,C.iron,3)
      g.box(x,2.984,15.71,.294,.168,13.14,slate,13)
    }
    for(const x of [16,25,34,43]){
      g.box(x,.196,15.43,7.784,.132,.317,C.iron,13)
      flat(g,x,15.43,7.166,.154,C.mint,.342,1)
    }
    place('vending-machine',53.065,12.967)
    g.prop('payphone',54.241,1.117,12.471)
    place('newsstand',50.671,9.673,1.173)
    place('cigarette-machine',54.642,11.417,PI)
    place('bin',51.89,11.321)
    place('suitcase',44.314,3.676,-.306,1.163)
    place('suitcase',44.957,4.129,-.661,.887)
    place('suitcase',30.427,4.931,.377)
    place('lost-pram',20.219,4.113,1.067)
    place('bin',11.36,4.572)
    g.prop('suitcase',31.643,.488,4.75,.944)
    g.prop('boombox',40.472,.488,4.746)
    g.prop('returned-mail',41.36,.488,4.671)
    g.prop('toy-tug',17.349,.488,4.778,.879)
    scraps(g,42.741,3.743,1.141,6)
    scraps(g,50.163,7.892,.913,4)
    footfalls(g,[55.787,6.614],[45.593,6.784],15)
    strip(g.local(32.221,6.861,PI/2),0,0,2.951,41.261)
    // Suspended departure boards perpendicular to the long view.
    for(const x of [12,22,32,42]){
      const board=g.local(x,6.78,-PI/2)
      for(const t of pair)board.box(t*1.317,3.094,0,.067,.88,.066,C.iron,13)
      board.box(0,2.396,0,3.334,.913,.197,C.ink,13)
      for(const a of [board,board.local(0,0,PI)]){
        for(let j=0;j<3;j++){
          for(let k=0;k<6;k++)panel(a,.326*k-.336,2.521+j*.247,.111,.291,.188,slate)
          panel(a,-1.089,2.551+j*.248,.116,.629,.121,j===1?C.rose:C.mint,1)
          for(let k=0;k<5;k++)panel(a,-.311+.317*k,2.556+j*.248,.139,.073+.067*((j+k)%3),.072,C.chalk)
        }
      }
    }
    passage(g,53.273,1.143,12.344,false)
    passage(g,57.521,1.143,12.344,true)
    for(const x of [13.724,25.879,36.226,45.467])hang(x,4.008,2.793,x<30?3:1,.411)
    lamp(51.388,8.527,3.084,3)
    return
  }
  // No frame across the live opening. The shutter is stopped overhead.
  for(let i=0;i<7;i++)g.box(31.514,3.143+i*.41,7.237,3.25,.387,.277,slate,56)
  g.box(31.514,3.077,7.229,3.379,.103,.429,C.rose,1)
  const booth=g.local(36.866,14.767,PI/2)
  for(let j=0;j<3;j++){
    const u=3.274*(j-1)
    windowBand(booth,u,1.141,.06,3.013,1.763,brine,2,0)
    booth.box(u,1.009,.263,2.521,.124,.48,zinc,13)
    grille(booth,u,1.425,.237,2.831,1.477)
  }
  passage(booth,-2.613,3.563,.117,false)
  passage(booth,2.483,3.563,.117,true)
  docket(booth,.645,1.139,.273)
  mug(booth,2.611,1.139,.316,oxide)
  towel(booth,3.661,1.148,.513,.419,.513)
  g.prop('till',42.318,.953,11.83)
  for(const u of [-3.274,0,3.274]){
    const slot=booth.local(u,.314)
    slot.box(0,2.939,0,1.898,.104,.307,C.tar,13)
    slot.box(0,2.871,.054,1.653,.084,.216,C.mint,1)
    slot.box(0,1.122,0,.754,.212,.229,C.ink,13)
  }
  for(const x of [24.414,29.814,33.626]){
    g.box(x,1.238,7.461,.101,h-1.265,.167,C.iron,3)
    g.box(x,.062,7.536,.236,1.318,.227,ochre,13)
  }
  place('suitcase',25.679,14.791,-.937,1.049)
  g.prop('returned-mail',25.181,floor,15.039,1.111)
  place('newsstand',34.58,8.887)
  g.prop('rotary-phone',43.838,.953,11.861)
  g.prop('suitcase',18.892,.486,10.561)
  g.prop('returned-mail',20.243,.529,16.686)
  place('folding-chair',29.498,8.006,-.531)
  place('vending-machine',36.261,21.681,-PI/2)
  place('cigarette-machine',36.491,20.441,-PI/2)
  place('lost-pram',16.874,14.032,.381)
  place('bin',24.015,13.994)
  place('office-chair',43.349,10.133,.37)
  place('suitcase',6.964,16.941)
  g.prop('suitcase',22.437,.531,16.589)
  g.prop('soda-can',19.298,.531,16.721)
  g.prop('returned-mail',15.143,.487,10.639)
  g.prop('stitched-rabbit',14.173,.488,10.702,.929)
  g.prop('radio',44.342,.953,12.258)
  mug(g,43.169,.953,12.289)
  docket(g,41.521,.953,12.225)
  footfalls(g,[28.181,22.122],[29.797,11.113],17)
  footfalls(g,[29.79,10.414],[31.468,6.68],7)
  place('suitcase',24.421,16.22,-1.262,1.267)
  place('bin',39.839,10.582)
  place('locker-bank',41.631,7.594)
  place('locker-bank',43.255,7.594)
  place('rolling-cabinet',38.624,10.427)
  g.prop('payphone',46.582,1.241,15.314,1,PI/2)
  g.prop('timecards',53.491,1.341,7.625,1.188,PI/2)
  windowBand(g.local(.253,13.794,-PI/2),0,1.334,0,11.903,2.216,[.193,.38,.513],6,3)
  for(const x of [9.723,14.274])hang(x,9.148,3.491,0,.467)
  const clock=g.local(27.463,7.505)
  dial(clock,0,4.235,0,1.413,C.ink,13,24)
  dial(clock,0,4.235,.038,1.251,C.cream,13,24)
  for(let i=0;i<12;i++){
    const a=TAU*i/12
    clock.pipe([Math.cos(a),4.235+Math.sin(a),.072],[1.17*Math.cos(a),4.235+1.17*Math.sin(a),.072],.036,C.ink,13,4)
  }
  clock.pipe([0,4.235,.089],[.727,5.025,.089],.052,C.tar,13,4)
  clock.pipe([0,4.235,.089],[-.484,4.732,.089],.063,C.tar,13,4)
  strip(g,27.523,16.195,4.418,8.628)
  scraps(g,24.927,16.842,1.177,8)
  lamp(27.65,10.691,5.198,2,6.471)
  lamp(35.87,15.737,3.339,1,1.57)
  hang(23.608,14.449,2.936,3,.417)
}
function filmTins(g,x,y,z,n){
  for(let j=0;j<n;j++){
    const u=x+.012*(j%3),t=y+.104*j
    g.pipe([u,t,z],[u,t+.093,z],.307,j%2?slate:zinc,13,10,.307,true)
    g.pipe([u,t+.077,z],[u,t+.107,z],.319,C.iron,13,10,.319,true)
  }
  flat(g,x,z,.212,.101,C.cream,y+n*.104+.021)
}
function exchange(ctx,g,h,upper){
  const {place,hang,lamp}=hands(ctx,g,h)
  if(upper){
    windowBand(g,9.68,1.325,.251,6.792,2.097,[.195,.36,.519],3)
    g.prop('cassette-deck',10.062,.861,12.263)
    g.prop('radio',7.847,.861,11.472)
    for(let i=0;i<4;i++)g.prop('vhs',8.393,.861+.046*i,11.836)
    filmTins(g,9.415,.861,11.873,5)
    filmTins(g,10.428,.861,11.518,2)
    docket(g,8.541,.861,12.617)
    g.prop('ashtray',8.976,.861,12.478)
    g.prop('soda-can',9.867,.861,11.636)
    cord(g,[[9.383,6.654],[9.201,7.181],[9.617,8.472],[9.411,8.967],[8.735,9.182],[8.715,10.279],[8.192,11.306]])
    g.prop('wall-shelf',13.653,1.411,10.213,1.317,-PI/2)
    place('shelves',13.076,13.179,-PI/2)
    place('sofa',1.854,18.873,PI)
    place('bin',11.425,12.875)
    place('folding-chair',5.075,14.648,.741)
    scraps(g,11.941,12.885,.733,5)
    // Leader frozen on the third frame of a countdown. The matte and
    // registration marks continue behind the numeral.
    const screen=g.local(9.273,19.641,PI)
    screen.box(0,.647,0,5.026,2.981,.136,C.ink,13)
    panel(screen,0,.749,.076,4.782,2.775,tint(brine,1.271),1)
    for(let j=0;j<7;j++)panel(screen,0,.992+.357*j,.097,4.782,.026,brine,1)
    panel(screen,0,.75,.117,.028,2.742,C.water)
    panel(screen,0,2.119,.117,4.782,.029,C.water)
    for(const r of [1.172,1.262])hoop(screen,0,2.135,.141,r,.041,C.water,32)
    for(const y of [1.463,2.051,2.643])panel(screen,0,y,.171,.751,.145,C.ink)
    for(const y of [1.518,2.114])panel(screen,.337,y,.171,.162,.592,C.ink)
    for(const s of pair)screen.box(s*2.114,2.878,-.091,.107,1.077,.119,slate,13)
    ctx.lamp(g,9.283,18.441,2.371,0)
    for(const u of [1.563,3.144,4.718])screen.poster(u+2.201,1.259,-.169,1.259,1.674,10+2*Math.round(u))
    g.prop('television',4.783,floor,18.602,1.111,PI)
    ctx.hull(g,4.783,18.592,.846,.711,.875)
    g.prop('wire-bundle',4.472,1.877,12.615,1,PI/2)
    place('office-chair',9.356,13.721,PI)
    hang(9.375,11.238,3.063,3)
    return
  }
  monitor(g,'television',9.213,.906,13.941,1.218,-1.104)
  g.prop('till',9.118,.906,11.376,1.074,-PI/2)
  g.prop('receipt-roll',8.753,.906,10.802)
  g.prop('soda-can',8.983,.906,14.719)
  g.prop('vhs',8.849,.906,12.008)
  filmTins(g,9.132,.906,15.642,2)
  filmTins(g,9.199,.906,8.865,4)
  docket(g,8.801,.906,15.572)
  // A rewinder with its film still threaded and a strip of unclaimed
  // ticket stubs feeding over the edge of the counter.
  const rewind=g.local(9.178,12.66,PI/2)
  rewind.box(0,.923,0,.96,.474,.521,C.iron,13)
  rewind.box(0,1.311,0,.722,.247,.289,slate,13)
  for(const s of pair)reel(rewind,s*.271,1.622,.179,.256)
  rewind.pipe([-.263,1.866,.246],[.266,1.866,.246],.017,C.ink,13,4)
  for(const x of [8.779,8.914]){
    flat(g,x,15.881,.114,.258,oxide,.936)
    panel(g,x,.258,16.027,.113,.683,oxide,13)
    for(let i=0;i<7;i++){
      panel(g,x,.29+.094*i,16.049,.058,.039,C.chalk)
      panel(g,x,.349+.094*i,16.049,.111,.017,C.ink)
    }
  }
  g.prop('rotary-phone',9.046,.906,8.127,1,-PI/2)
  g.prop('television',10.915,.705,1.673)
  g.prop('cassette-deck',9.382,.705,1.735)
  g.prop('toolbox',12.451,1.142,11.217)
  for(let i=0;i<16;i++)g.box(9.217,.906,5.315+.131*i,.334,.246,.102,i%4?C.tar:oxide,13)
  const left=g.local(4.424,10.363,-PI/2)
  left.prop('wire-bundle',0,2.159,.164,1.448)
  for(let i=0;i<4;i++)left.poster((i-1.5)*1.683,1.286,.035,1.11,1.481,16+i)
  windowBand(g,9.627,1.425,.237,4.442,1.711,brine)
  place('shop-shelves',1.935,4.918)
  place('vending-machine',13.221,18.648,PI)
  scraps(g,7.638,16.763,.817,7,oxide)
  for(let i=0;i<4;i++)g.prop('vhs',11.926,1.143+.049*i,11.289)
  filmTins(g,12.462,1.143,10.662,4)
  filmTins(g,12.449,1.143,11.734,2)
  filmTins(g,8.164,.708,1.616,3)
  g.prop('desk-fan',10.048,.709,1.601)
  mug(g,8.653,.708,1.236)

  const clips=g.local(9.562,10.948,PI/2)
  clips.box(0,2.317,0,3.175,.063,.054,zinc,13)
  for(const s of pair)clips.box(s*1.56,.873,0,.052,1.529,.064,C.iron,13)
  for(let j=0;j<10;j++){
    const y=1.933-.084*Math.cos(j),x=(j-4.5)*.251
    panel(clips,x,y,0,.214,2.357-y,j%3?C.chalk:oxide,13)
    panel(clips,x,2.142,.024,.163,.038,C.iron,13)
  }
  lamp(8.542,13.313,2.988,1,2.178)
  hang(8.262,7.791,2.781,2)
}
function washstand(g,x,z){
  const a=g.local(x,z)
  for(const s of pair){
    a.box(.879*s,floor,.311,.079,.938,.091,slate,13)
    a.box(.879*s,floor,-.286,.076,1.421,.09,slate,13)
    a.pipe([.321*s,1.246,-.287],[.321*s,1.246,.067],.035,zinc,13,6)
    a.pipe([.321*s,1.246,.067],[.321*s,1.173,.067],.044,zinc,13,6,.048,true)
    a.pipe([.321*s,1.023,-.287],[.321*s,1.246,-.287],.037,zinc,13,6)
    a.pipe([.321*s,1.07,-.287],[.455*s,1.07,-.287],.048,s<0?oxide:brine,13,6,.043,true)
    a.box(.351*s,1.433,-.452,.072,2.17,.091,C.iron)
  }
  a.box(0,.731,0,1.871,.199,.664,C.iron,13)
  a.box(0,.899,0,2.075,.134,.793,zinc,13)
  a.box(0,1.021,-.382,1.89,.417,.097,zinc,13)
  flat(a,0,0,1.621,.573,C.iron,1.049)
  flat(a,0,0,1.482,.423,C.water,1.066)
  a.pipe([0,.739,0],[0,.219,0],.096,zinc,13,7)
  a.pipe([0,.217,.079],[0,.217,-.538],.078,C.iron,13,7)
  a.prop('bottle',-.904,1.036,.027)
}
function clinic(ctx,g,h,upper){
  const {place,lamp}=hands(ctx,g,h)
  if(upper){
    for(let j=0;j<3;j++){
      const z=8.872+j*2.65
      place('gas-bottle',16.415,z)
      g.prop('service-lamp',5.904,1.263,2.012+j*3.367,.737,-PI/2)
      wire(g,[15.615,1.133,z-.296],[16.406,1.376,z],.507,.026,brine)
      g.pipe([12.431,3.227,z-1.086],[17.477,3.227,z-1.086],.049,C.iron,13,6)
      for(const s of pair)g.box(14.957+2.519*s,3.222,z-1.086,.071,.712,.069,C.iron)
      for(let k=0;k<7;k++){
        const x=12.731+.203*k,y=.493+Math.cos(k)*.042
        g.box(x,y,z-1.087+.136*(k%2),.247,3.21-y,.175,k%2?slate:brine,13)
        g.box(x,2.749,z-1.087+.136*(k%2),.249,.171,.191,C.chalk,13)
      }
    }
    // A triage station at the blind end of the tunnel. The stair and
    // opposing garden passage stay clear of beds and privacy curtains.
    place('medical-cart',4.122,14.596,PI)
    place('wheelchair',2.134,10.941,.584)
    place('locker-bank',.757,7.843,PI/2)
    place('changing-bench',.653,4.759,PI/2)
    place('bin',5.361,15.289)
    place('cupboard',11.344,15.477,PI)
    place('medical-cart',19.211,3.42)
    place('folding-chair',12.286,12.557,-1.784)
    const mark=g.local(3.327,15.774,PI)
    mark.box(0,1.237,0,1.893,1.881,.128,C.chalk,13)
    panel(mark,0,1.489,.083,.436,1.379,red)
    panel(mark,0,1.961,.097,1.377,.429,red)
    oilskin(mark,1.613,2.449,.014,brine)
    g.prop('watch-log',4.87,1.513,15.781,1.367,PI)
    g.prop('timecards',12.048,1.139,6.462)
    g.prop('wall-shelf',20.672,1.37,11.463,1.336,-PI/2)
    strip(g,3.378,8.868,2.417,8.219)
    scraps(g,3.326,13.313,.698,6)
    lamp(3.786,13.949,2.862,1,2.611)
    g.prop('timecards',14.152,1.321,6.52)
    place('medical-cart',18.325,11.931,-PI/2)
    place('folding-chair',1.419,14.877,.163)
    lamp(13.079,11.354,3.22,2,3.416)
    return
  }
  const door=g.local(7.396,8.501)
  door.box(0,.092,0,2.873,2.981,.214,slate,13)
  door.box(0,.31,.125,2.511,2.573,.136,brine,13)
  wheel(door,0,1.628,.427,.781)
  for(const s of pair)for(const y of [.421,1.51,2.537])door.box(s*1.249,y,.239,.265,.23,.243,C.iron,13)
  ctx.hull(g,7.396,8.568,2.901,.407,3.053)
  for(const s of pair){
    const x=10.5+s*1.629
    g.box(x,0,8.266,.221,3.24,.89,C.iron,55)
    for(let i=0;i<4;i++)g.box(x+s*(i*.21+.422),.167,8.948,.198,2.849,.101,i%2?slate:brine,59)
  }
  g.box(10.494,3.172,8.248,4.858,.486,.94,slate,56)
  g.box(10.494,3.118,8.706,2.812,.081,.093,C.rose,1)
  for(const x of [18.486,19.233])g.pipe([x,3.427,.21],[x,3.427,15.826],.321,zinc,13,9)
  g.prop('medical-cart',18.647,.874,10.518,.876,-PI/2)
  place('gas-bottle',12.579,9.126,0,.819)
  washstand(g,15.693,8.969)
  ctx.hull(g,15.693,8.969,2.077,.814,1.447)
  const rail=g.local(13.719,8.519)
  rail.box(0,2.693,0,1.958,.119,.157,C.iron,13)
  for(const s of pair)oilskin(rail,s*.457,2.737,.076,s<0?ochre:C.gold)
  boots(g,15.072,9.279,0,slate)
  boots(g,16.137,9.219,0,C.moss)
  towel(g,16.167,1.038,9.364,.337,.533)
  footfalls(g,[11.275,14.723],[11.068,5.774],14)
  g.prop('watch-log',17.473,1.484,.159,1.405)
  g.prop('returned-mail',15.47,.862,3.038)
  g.prop('rotary-phone',17.287,.862,2.713)
  docket(g,18.381,.86,2.399)
  mug(g,19.47,.86,2.373)
  place('folding-chair',16.428,4.108,2.728)
  g.prop('vent-box',5.123,2.243,8.699)
  g.prop('wire-bundle',12.544,3.222,8.629,1.432)
  g.prop('sentry-radio',16.067,.859,2.474)
  g.prop('timecards',16.571,1.329,.267)
  place('wheelchair',5.783,11.837,.631)
  place('changing-bench',1.063,12.67,PI/2)
  place('medical-cart',13.44,9.243)
  place('chest-freezer',14.319,15.302,PI)
  place('locker-bank',1.13,9.104)
  drain(g,10.439,7.502,10.562,.427)
  strip(g,10.543,11.741,2.633,5.411)
  lamp(10.571,7.338,2.874,1)
  lamp(14.583,12.338,3.037,2)
}
// Through the rain-streaked glass, silhouettes of ships, dock sheds and
// the two distant derricks. These sit inside each pane, behind its bars.
function dockView(g){
  for(let j=0;j<8;j++){
    const u=17.526+(j-3.5)*(19.163-.136)/8
    const a=g.local(u,.391)
    panel(a,0,1.457,0,2.274,.136,C.water,13)
    for(let i=0;i<4;i++){
      const x=(i-1.5)*.561,y=.116+.249*Math.pow(Math.cos(j+i*.57),2)
      panel(a,x,1.583,0,.563,y,C.iron,13)
      if(y>.207)for(const s of pair)panel(a,x+.107*s,1.667,.018,.107,.064,ochre,1)
    }
    if(j===2||j===6){
      const p=[-.213,2.716,.034]
      for(const s of pair)beam(a,[s*.292,1.612,.034],p,.076,.051,C.ink)
      beam(a,[-.948,2.395,.034],[1.028,3.186,.034],.091,.066,C.ink)
      beam(a,[.958,3.166,.034],[.958,2.226,.034],.029,.027,C.ink)
      panel(a,-.096,2.411,.061,.413,.341,C.tar)
    }
  }
}
function crane(ctx,g,h,upper){
  const {place,hang,lamp}=hands(ctx,g,h)
  if(upper){
    for(let i=0;i<5;i++){
      const x=4.75+i*4.5
      g.box(x,3.113,5.451,.84,.31,3.687,slate,13)
      g.prop('fuse-box',x,1.643,.274)
      g.pipe([x,3.121,4.521],[x,2.611,4.521],.223,C.iron,13,8)
      for(const s of pair)g.box(x,3.389,5.415+s*1.633,.124,.543,.124,C.iron)
      g.box(x,2.844,6.996,.693,.417,.121,slate,13)
      panel(g,x,2.927,7.071,.439,.248,[C.mint,C.rose,C.gold][i%3],1)
      g.box(x,.617,4.36,.173,.353,.181,[oxide,brine,C.iron][i%3],13)
      g.pipe([x-.492,2.441,2.631],[x-.492,3.361,2.631],.107,slate,13,7)
      g.pipe([x-.492,3.366,.181],[x-.492,3.366,2.713],.112,slate,13,7)
    }
    place('lathe',16.742,11.181,PI)
    hoist(g,18.249,6.138,1.832,3.151,.587)
    place('rolling-cabinet',14.791,11.234,PI)
    place('workbench',5.231,11.117,PI)
    place('hand-truck',20.274,10.73,-.353)
    place('cable-reel',1.292,9.978)
    place('gas-bottle',1.989,11.221)
    place('gas-bottle',2.424,11.226)
    serviceChart(g.local(15.498,11.728,PI),0,1.618,0)
    hookCoil(g.local(7.193,11.798,PI),0,2.381,0,C.tar)
    for(const x of [6.493,10.992,15.479,19.981,24.462])flat(g,x,5.233,2.187,.076,ochre)
    spill(g,18.249,6.157,2.122,1.331)
    footfalls(g,[28.328,6.529],[19.417,6.159],13)
    lamp(6.652,9.854,3.113,2,3.946)
    drain(g,12.716,6.39,2.713)
    hang(15.057,6.871,3.034,3)
    return
  }
  windowBand(g,17.526,1.37,.235,19.163,2.623,[.188,.393,.506],8,2)
  dockView(g)
  for(const x of [9.864,15.741,19.713,24.107]){
    g.box(x,.936,2.289,2.135,.586,.422,brine,13)
    for(let j=-1;j<=1;j++){
      gauge(g,x+j*.539,1.271,2.588,.209,1.387+j*.581)
      lever(g,x+j*.368,.935,3.061,j*.182,j?red:C.iron)
    }
  }
  monitor(g,'terminal',12.232,.936,2.791)
  g.prop('rotary-phone',17.641,.936,2.852)
  g.prop('oil-pan',21.389,.813,7.599)
  g.prop('motor',22.554,.813,7.976)
  g.prop('gearbox',24.052,.813,8.011)
  g.prop('welding-mask',25.283,.813,8.357)
  g.prop('toolbox',26.186,.813,7.672)
  place('office-chair',16.492,4.754,-2.787)
  place('drill-press',27.961,9.132,-PI/2)
  place('rolling-cabinet',1.443,1.173)
  g.prop('wire-bundle',6.556,1.389,2.169,.972,PI/2)
  scraps(g,16.823,5.261,.819,5)
  for(const x of [11.376,18.574,22.353])g.prop('wire-bundle',x,.241,.247,.91)
  g.prop('desk-fan',18.492,.939,2.913)
  towel(g.local(16.492,4.754,-.354),-.032,1.126,.293,.407,.677,C.plum)
  g.prop('kettle',20.893,.814,8.438,1.233)
  mug(g,20.429,.814,8.653)
  docket(g,19.796,.813,8.653)
  g.prop('watch-log',6.401,1.244,1.721,1.226,PI/2)
  docket(g,14.221,.938,3.118)
  mug(g,14.531,.938,3.159,oxide)
  g.prop('ashtray',16.986,.939,2.859)
  cord(g,[[16.469,3.329],[16.018,3.982],[15.131,4.569],[14.623,4.451],[14.429,3.413]])
  place('cable-reel',11.161,1.097)
  g.prop('sentry-radio',21.687,.938,2.812)
  place('changing-bench',7.519,.649,.021)
  pileOfTools(g,28.794,7.148,1.221,PI/2)
  lamp(14.839,3.659,3.137,2,4.381)
  hang(21.162,7.618,2.928,3)
}
const rooms={K01:ice,K02:customs,K03:wash,K04:relay,K05:barn,K06:mill,K07:toll,K08:pressure,
             K09:ferry,K10:exchange,K11:clinic,K12:crane}
function kestrel(ctx,id,g,h,upper){
  rooms[id](ctx,g,h,upper)
}
module.exports={kestrel}
