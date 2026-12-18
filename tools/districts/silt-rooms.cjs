// Silt Marsh. The rural workrooms use timber, hooked canvas and old
// painted iron. The two churches have deliberately different light sources.
'use strict'
const {C,PI,TAU,floor,pair,slate,brine,zinc,ochre,oxide,red,tint,flat,panel,dial,
       hoop,monitor,wheel,gauge,lever,windowBand,spill,cord,scraps,slats,drain,runner,
       hands,beam,wire,mug,strip}=require('./room-kit.cjs')
const {stack,sacks,barrel,brineBox}=require('./room-furniture.cjs')
const {grille,boots,oilskin,towel,docket,footfalls,hookCoil,serviceChart,hoist}=require('./room-dressing.cjs')
function straw(g,x,z,w,d){
  for(let i=0;i<41;i++){
    const a=g.local(x+Math.cos(i*2.4)*w*.5,z+Math.sin(i*4.79)*d*.5,i*.859)
    flat(a,0,0,.029,.251+.124*Math.cos(i),i%2?ochre:C.wood,.065)
  }
}
function charcoal(ctx,g,h){
  const {place,hang}=hands(ctx,g,h)
  slats(g,8,14,15.638,27.64,C.wood,floor)
  // The arm shares the roof beam. Dark sacks by the open kiln mouth
  // and neatly sawn logs give the near corner a human scale.
  for(const z of [3.014,7.127,11.171,15.048,18.578,23.353,26.149]){
    g.box(8,4.284,z,15.731,.312,.328,C.wood,57)
    for(const s of pair)beam(g,[8+s*7.781,2.383,z],[8+s*5.764,4.462,z],.169,.198,C.wood)
  }
  windowBand(g.local(15.727,17.745,PI/2),0,1.336,0,5.962,1.892,[.394,.306,.327],4,3)
  for(const x of [11.327,12.517,13.732]){
    const height=x<12?2:4
    sacks(g,x,floor,20.128,1.077,1.379,height,C.wood)
    ctx.hull(g,x,20.128,1.081,1.379,.354*height)
  }
  for(let j=0;j<4;j++)for(let i=0;i<4-j;i++){
    const x=2.117+i*.508+j*.253,y=.291+.439*j
    g.pipe([x,y,21.192],[x,y,23.233+.109*Math.cos(i)],.266,C.wood,3,8,.256,true)
    dial(g,x,y,23.254+.109*Math.cos(i),.191,ochre,13,8)
  }
  ctx.hull(g,2.879,22.269,2.043,2.252,1.862)
  // Two scorched cart ruts bend away from the kiln opening.
  for(const s of pair){
    const p=(k,u)=>[7.639+s*.791+.019*k*k+u,.046875,18.239+.527*k]
    for(let i=0;i<17;i++)g.rect(p(i,-.081),p(i,.081),p(i+1,.081),p(i+1,-.081),
      tint(C.tar,1+.112*(i%3)),72,[0,1,0])
  }
  footfalls(g,[11.314,26.147],[7.29,14.481],17,C.ink)
  const pegs=g.local(15.814,21.861,PI/2)
  pegs.box(-.771,2.221,0,2.717,.137,.083,C.wood,57)
  oilskin(pegs,-1.489,2.266,0,C.moss)
  oilskin(pegs,-.634,2.266,0,slate)
  hookCoil(pegs,.181,1.887,0)
  boots(g,15.442,20.808,-PI/2)
  g.prop('watch-log',3.831,1.368,11.31)
  g.prop('fuel-can',2.577,.828,19.172)
  docket(g,3.675,.831,16.467)
  towel(g,2.448,.831,20.006,.574,.497,C.clay)
  const pan=g.local(3.739,18.578)
  pan.box(0,4.154,0,.669,.176,.425,C.iron,13)
  pan.pipe([0,4.381,0],[0,2.433,0],.061,C.tar,13,5)
  gauge(pan,0,3.018,.119,.492,1.63)
  for(let j=0;j<3;j++){
    const p=[Math.cos(TAU*j/3)*.788,1.511,Math.sin(TAU*j/3)*.788]
    pan.pipe([0,2.582,0],p,.029,C.iron,13,4)
  }
  pan.pipe([0,1.104,0],[0,1.535,0],.558,C.tar,13,12,.824,true)
  for(let i=0;i<16;i++)pan.box(Math.sin(i*2.83)*.527,1.525,Math.cos(i*7.41)*.39,.199,.118+i%3*.11,.19,C.ink,3)
  g.prop('returned-mail',2.359,.828,16.226)
  mug(g,2.751,.828,16.115)
  g.prop('ration-tin',2.351,.828,17.218)
  for(let j=0;j<3;j++)sacks(g,13.821,1.093,3.973+j*1.547,1.931,1.387,3+j%2,C.moss)
  ctx.hull(g,13.821,5.519,1.983,4.562,1.243,1.093)
  place('chair',4.723,20.655,-2.731)
  for(const x of [9.771,12.432]){
    const a=g.local(x,16.248)
    sacks(a,0,.034,0,2.182,1.213,4,C.wood)
    sacks(a,0,.034,1.38,2.027,1.27,3,C.moss)
    ctx.hull(g,x,16.957,2.161,2.648,1.437)
  }
  for(let j=0;j<7;j++)panel(g,8.614+j*.597,1.491+.3*(j%2),.244,.067,2.687,C.mint,1)
  g.box(10.283,2.696,.328,4.436,.161,.111,C.wood,57)
  for(let i=0;i<8;i++){
    const x=3.263+Math.cos(i)*.409,z=16.312+Math.sin(i)*.442
    g.box(x,.829,z,.184,.187+.121*Math.sin(4*i),.19,C.tar,3)
  }
  g.prop('oil-pan',4.231,.831,19.549)
  place('hand-truck',10.779,19.112,-1.053)
  g.prop('timecards',3.175,1.361,11.399)
  straw(g,3.784,23.761,3.611,3.413)
  hang(5.436,19.786,3.031,3)
  hang(6.516,7.343,3.289,2)
}
function thresh(ctx,g,h){
  const {place,hang}=hands(ctx,g,h)
  slats(g,9,8,17.641,15.629,C.wood,floor)
  windowBand(g,9.305,1.831,.264,3.261,2.387,[.321,.442,.468],3)
  for(const x of [4.237,14.316]){
    for(const z of [2.692,7.894,13.279]){
      g.box(x,4.691,z,.261,1.928,.289,C.wood,57)
      beam(g,[x,4.979,z],[x+(x<9?2:-2),6.49,z],.223,.193,C.wood)
    }
  }
  const machine=g.local(2.247,11.914,-PI/2)
  machine.box(0,.461,0,3.646,1.775,2.054,oxide,56)
  machine.box(0,2.181,0,3.912,.807,1.472,C.rust,56)
  machine.prop('flywheel',-.31,.211,1.056,1.247)
  machine.box(0,2.892,0,4.092,.169,1.854,C.wood,57)
  ctx.hull(machine,0,0,3.901,2.346,2.643,.467)
  const left=g.local(6.473,10.313)
  left.prop('toolbox',.219,.906,1.537)
  left.prop('fuel-can',.194,.906,-.776)
  sacks(g,7.009,1.124,3.949,3.39,1.337,3,C.wood)
  ctx.hull(g,7.009,3.949,3.351,1.337,1.066,1.124)
  for(const x of [2.491,14.935]){
    g.box(x,4.876,9.231,.267,.338,11.989,C.wood,57)
    for(let i=0;i<4;i++){
      const z=5.107+i*2.447,y=1.848+.472*Math.cos(i+x)
      const c=i%2?ochre:C.wood
      g.pipe([x,4.959,z],[x,y+1.379,z],.034,C.tar,13,5)
      g.pipe([x,y,z],[x,y+.64,z],.324,c,3,8,.53,true)
      g.pipe([x,y+.633,z],[x,y+1.487,z],.526,c,3,8,.108,true)
      g.pipe([x,y+.767,z],[x,y+.89,z],.509,C.moss,13,8,.47)
    }
  }
  // The wire round the waist holds the sheaf above the spill.
  for(const x of [15.573,16.864]){
    const a=g.local(x,1.49)
    for(let j=0;j<31;j++){
      const t=TAU*j/31,r=.33+.317*Math.abs(Math.cos(j))
      const mid=[.181*Math.cos(t),1.172,.188*Math.sin(t)],c=j%3?ochre:C.cream
      a.pipe([r*Math.cos(t),floor,r*Math.sin(t)],mid,.037,c,13,4)
      a.pipe(mid,[r*Math.cos(t),2.267+.338*Math.cos(j),r*Math.sin(t)],.029,c,13,4,.013)
    }
    a.pipe([0,1.051,0],[0,1.288,0],.282,C.wood,13,9,.271)
    ctx.hull(g,x,1.49,1.077,1.077,2.416)
  }
  const spillX=13.542,spillZ=7.574
  g.pipe([spillX,.039,spillZ],[spillX,.482,spillZ],.891,ochre,3,11,.121,true)
  for(let i=0;i<68;i++){
    const x=spillX+1.299*Math.sin(3.147*i),z=spillZ+1.124*Math.cos(1.432*i)
    flat(g,x,z,.052,.061,i%3?ochre:C.cream,.063)
  }
  oilskin(g.local(.193,2.961,-PI/2),0,2.421,0,brine)
  g.prop('ration-tin',6.891,.907,10.316)
  mug(g,7.296,.907,12.187)
  towel(g,6.472,.909,13.009,.719,.572)
  place('chair',6.258,15.079,-.716)
  straw(g,4.633,12.83,5.355,4.923)
  straw(g,12.759,10.863,2.608,6.628)
  hang(9.336,9.212,3.126,2,.522)
  hang(13.461,7.041,3.319,3,.33)
}
function parish(ctx,g,h,upper){
  const {place,hang}=hands(ctx,g,h)
  if(upper){
    for(const x of [3,9,15,21]){
      g.box(x,.187,9,.322,.339,15.723,C.wood,57)
      wire(g,[x,3.732,1.471],[x,.517,15.921],.497,.065,C.wood)
    }
    for(const z of [3.39,8.86,14.224])g.box(12.431,.545,z,22.637,.196,.24,C.wood,57)
    // The bell ropes disappear into the joists, not the opening to the
    // repaired roof. A trestle and book of changes occupy the south wall.
    for(const x of [26.049,28.947,31.274]){
      g.box(x,3.472,12.927,.209,.383,9.763,C.wood,57)
      g.box(x,.122,17.534,.221,3.603,.232,C.wood,57)
      beam(g,[x,1.573,17.514],[x,3.461,15.234],.173,.224,C.wood)
    }
    for(const z of [9.913,16.219])g.box(27.964,3.229,z,7.764,.239,.253,C.wood,57)
    const ropes=g.local(26.344,17.761,PI)
    for(const x of [-.474,.474])hookCoil(ropes,x,2.341,.038)
    place('desk',26.26,16.812,PI)
    g.prop('hymnal',26.218,.816,16.741)
    g.prop('candles',26.791,.816,16.946)
    mug(g,25.682,.811,16.764,oxide)
    place('folding-chair',25.776,15.824,.317)
    oilskin(ropes,-3.628,2.231,.012,C.moss)
    oilskin(ropes,-4.577,2.231,.012,ochre)
    boots(g,30.363,17.417,PI)
    for(const z of [3,5,7]){
      const a=g.local(31.759,z,PI/2)
      windowBand(a,0,1.01,0,1.569,2.46,[.127,.317,.468],2)
      for(let j=0;j<5;j++)a.box(0,1.133+.467*j,.164,1.375,.109,.145,C.wood,57)
    }
    for(const x of [8,15,21.11]){
      g.box(x,3.382,9,.354,.386,17.626,C.wood,57)
      for(const z of [1.42,16.56])g.box(x,.096,z,.244,3.442,.238,C.wood,57)
    }
    hang(25.901,6.29,2.858,3)
    hang(26.667,15.585,2.88,3)
    return
  }
  for(const x of [6.63,25.536]){
    for(let j=0;j<5;j++){
      const z=2.921+3.191*j
      g.box(x,floor,z,.31,h,.31,C.wood,57)
      beam(g,[x,2.648,z],[x+(x>16?-2:2),4.393,z],.159,.173,C.wood)
      ctx.hull(g,x,z,.314,.314,h)
    }
  }
  for(const x of [11.779,20.247]){
    wire(g,[x-5.267,4.291,7.113],[x+5.267,4.291,7.113],.683,.029,C.wood)
    for(let j=0;j<13;j++){
      const u=x+(j-6)*.769,y=4.291-.683*(1-((u-x)/5.267)**2)
      g.rect([u-.21,y,7.132],[u+.21,y,7.132],[u+.013,y-.51,7.161],[u-.021,y-.469,7.156],
        [red,C.cream,brine][j%3],13,[0,0,1])
    }
  }
  place('lectern',20.459,4.032,-.181)
  place('font',9.157,4.129)
  place('desk',2.189,13.275)
  place('folding-chair',2.684,14.414,PI)
  place('folding-chair',1.277,12.313,.334)
  g.prop('kettle',1.734,.811,13.289)
  mug(g,2.617,.811,13.269)
  g.prop('boombox',19.369,.51,8.167)
  g.prop('hymnal',19.239,.507,12.985,1.133,.046)
  g.prop('returned-mail',10.36,.511,12.78,.933,.183)
  const board=g.local(5.531,4.761,-PI/2)
  board.box(0,1.213,0,2.936,1.763,.143,C.wood,13)
  for(let j=0;j<8;j++){
    const x=(j%4-1.5)*.665,y=1.366+Math.floor(j/4)*.763
    panel(board,x,y,.094,.556,.624,j%3?C.chalk:oxide,13)
    panel(board,x,y+.417,.118,.349,.051,C.iron)
  }
  g.prop('candles',13.04,.511,12.777,.881)
  g.prop('suitcase',19.351,.511,10.843,.726)
  g.prop('hymnal',12.332,.859,1.679)
  g.prop('candles',10.145,.861,1.731)
  // Quilts carried in from the rain and drying over the aisle seats.
  towel(g,12.733,1.089,13.702,.782,.714,C.plum)
  towel(g,19.714,1.069,13.791,.956,.794,oxide)
  g.prop('suitcase',13.398,floor,14.046,.944,-.193)
  g.prop('hymnal',19.117,.46,13.429)
  g.prop('hymnal',19.133,.532,13.41,.971,.121)
  g.prop('candles',18.562,.46,13.357,.898)
  ctx.lamp(g,18.644,13.478,1.212,3)
  const rail=g.local(25.952,9.761,PI/2)
  rail.box(0,2.647,0,3.779,.124,.117,C.wood,57)
  for(const s of [-1,0,1])oilskin(rail,s,2.699,.092,[C.iron,brine,ochre][s+1])
  // A closed umbrella with a crook handle beside the front pew.
  const parasol=g.local(17.934,13.414)
  parasol.pipe([-.228,.059,.281],[.094,1.039,0],.032,slate,13,5,.12,true)
  parasol.pipe([.088,1.039,0],[.191,1.359,0],.029,C.wood,13,6)
  hoop(parasol,.264,1.369,0,.106,.033,ochre,12)
  spill(g,17.759,13.778,.991,.786)
  g.box(11.712,.357,2.318,1.447,.504,.041,red,13)
  for(let i=0;i<3;i++){
    const x=23.038+i*.488
    g.pipe([x,4.54,3.153],[x,1.731,3.153],.046,C.wood,13,5)
    hoop(g,x,1.615,3.154,.117,.039,ochre,10)
  }
  hang(16,10.837,3.587,3)
  hang(2.131,13.448,2.782,2)
}
function orchard(g,x,y,z,c){
  const a=g.local(x,z,0,y)
  a.box(0,0,0,1.076,.261,.782,C.wood,57,true)
  for(let i=0;i<8;i++){
    const u=(i%4-1.5)*.227,v=i<4?.17:-.17
    a.pipe([u,.241,v],[u,.359+.039*Math.sin(i),v],.115,i%4?c:ochre,13,6,.076,true)
  }
  for(const s of pair)a.box(0,.232,s*.38,1.092,.081,.057,ochre,13)
}
function lodge(ctx,g,h,upper){
  const {place,hang,lamp}=hands(ctx,g,h)
  if(upper){
    for(let j=0;j<6;j++)orchard(g,2.142+j*1.361,.861,5.738,j%2?C.leaf:oxide)
    g.prop('market-scale',10.329,.861,5.856,1.123)
    place('chest-freezer',13.548,5.766)
    place('chest-freezer',13.548,6.738,PI)
    place('hand-truck',5.231,11.617,-.396)
    g.prop('conduit',15.713,.432,4.358,1,-PI/2)
    // A batch of preserves cooling beside the newly weighed fruit.
    g.box(2.334,1.699,13.507,3.617,.107,.586,C.wood,57)
    for(let i=0;i<8;i++){
      const x=1.093+i*.359
      g.pipe([x,1.809,13.414],[x,2.137,13.414],.141,i%3?oxide:C.leaf,13,8,.143,true)
      g.pipe([x,2.119,13.414],[x,2.201,13.414],.128,zinc,13,8,.128,true)
      panel(g.local(x,13.254,PI),0,1.917,0,.199,.119,C.cream)
    }
    for(const x of [1.133,3.377])g.box(x,1.448,13.771,.173,.466,.178,C.iron)
    towel(g,2.28,.866,6.607,.692,.583,brine)
    mug(g,9.664,.866,6.321)
    docket(g,10.392,.865,6.227)
    place('bottle-crate',13.641,7.748,-.153)
    place('milk-crate',14.781,7.721)
    place('folding-chair',11.83,6.452,-1.194)
    oilskin(g.local(.192,10.26,-PI/2),0,2.238,.056)
    straw(g,10.719,7.343,3.641,1.109)
    lamp(8.493,6.621,2.815,2,3.383)
    return
  }
  slats(g,8,7,15.619,13.626,C.wood,floor)
  windowBand(g,8,1.421,.239,3.671,2.683,[.309,.677,.585],2)
  for(const s of pair){
    for(let j=0;j<4;j++)g.box(8+s*(1.776+.127*j),1.137,.411,.136,3.318,.173,j%2?oxide:C.wood,57)
    for(let i=0;i<3;i++){
      const z=2.936+i*4.49
      beam(g,[8+s*7.437,1.766,z],[8+s*2.789,4.846,z],.289,.349,C.wood)
    }
  }
  g.prop('radio',9.447,.796,1.984,1.471)
  g.prop('cassette-deck',6.547,.796,2.077)
  mug(g,6.211,.796,2.097)
  g.prop('vhs',6.419,.796,1.678)
  g.prop('suitcase',14.321,.517,9.076)
  g.prop('stitched-rabbit',14.137,.517,11.134,.92,-1.18)
  place('chair',6.192,4.511,2.837)
  place('sofa',11.421,7.751,-1.984)
  place('desk',12.923,2.124)
  place('folding-chair',13.361,3.247,2.381)
  g.prop('kettle',12.342,.813,2.128)
  g.prop('returned-mail',13.342,.813,2.181)
  mug(g,12.691,.813,2.131)
  runner(g,8.544,7.784,3.312,4.674,oxide)
  g.box(13.61,1.94,.26,2.817,.137,.378,C.wood,57)
  for(let i=0;i<2;i++)orchard(g,12.903+i*1.276,2.091,.559,i?oxide:C.leaf)
  g.box(13.61,2.024,.486,2.806,.091,.839,C.wood,57)
  g.prop('cupboard',2.126,.031,.533,1.277)
  ctx.hull(g,2.126,.533,1.649,.724,1.924)
  windowBand(g,2.315,2.14,.224,3.512,1.442,brine,2)
  // Fallen leaves and a striped blanket from the orchard. The television
  // remains the only live screen and the outline of its aerial stays clear.
  for(let i=0;i<8;i++){
    const z=6.156+i*.449
    for(const s of pair)flat(g,8.544+s*1.327,z,.197,.246,i%2?C.clay:C.wood,.066,13)
  }
  for(const x of [7.983,9.126])for(let j=0;j<3;j++){
    const a=g.local(x,6.69+j*1.113,PI/4)
    flat(a,0,0,.716,.716,C.wood,.063,13)
    flat(a,0,0,.438,.438,C.clay,.081,13)
    flat(a,0,0,.173,.173,ochre,.098,13)
  }
  const throwBack=g.local(11.421,7.751,1.984)
  towel(throwBack,.279,.964,-.253,.782,.486,C.clay)
  flat(throwBack,.284,0,.776,.763,C.clay,.501,13)
  towel(throwBack,.283,.49,.441,.787,.386,C.clay)
  for(const s of pair)flat(throwBack,.278+.193*s,0,.047,.746,brine,.527,13)
  towel(g,13.996,.524,12.006,.669,.413)
  g.prop('kettle',14.469,.52,11.639)
  mug(g,14.142,.521,11.761)
  g.prop('hymnal',7.273,.795,1.961)
  g.prop('hymnal',7.264,.859,1.973,.979,.221)
  oilskin(g.local(15.813,6.899,PI/2),0,2.184,.051,brine)
  const stove=g.local(5.394,10.719,-PI/2)
  stove.box(0,floor,0,1.453,.231,1.211,C.clay,58)
  stove.box(0,.223,0,1.093,1.061,.881,C.iron,13)
  stove.box(0,1.231,0,1.249,.123,1.009,C.tar,13)
  panel(stove,0,.427,.463,.819,.551,C.ink)
  for(let j=0;j<5;j++)panel(stove,(j-2)*.125,.531,.481,.063,.329,j%2?red:C.gold,1)
  stove.pipe([0,1.314,0],[0,4.871,0],.183,C.ink,13,10)
  ctx.hull(stove,0,0,1.45,1.213,1.36)
  ctx.lamp(stove,0,.729,.862,3)
  for(let j=0;j<4;j++)for(let i=0;i<4-j;i++){
    const x=4.904+.224*i+.113*j,y=.141+.196*j
    g.pipe([x,y,9.176],[x,y,9.936],.122,C.wood,3,8,.121,true)
    dial(g,x,y,9.954,.089,ochre,13,8)
  }
  ctx.hull(g,5.243,9.556,.917,.791,.865)
  hang(9.229,5.029,2.836,2,.384)
}
// Tangent quarter bend from a vertical riser into the wall main. A shared
// radius keeps the rings watertight after vertex quantisation.
function elbow(g,x,z,r,y,end){
  const s=Math.sign(end-x),R=r*1.58,c=[.131,.378,.395]
  g.pipe([x,.08,z],[x,y-R,z],r,c,13,10)
  const edge=(i,j)=>{
    const a=PI*i/12,b=TAU*j/10,d=R+r*Math.cos(b)
    return [x+s*(R-d*Math.cos(a)),y-R+d*Math.sin(a),z+r*Math.sin(b)]
  }
  for(let i=0;i<6;i++)for(let j=0;j<10;j++){
    const a=PI*(i+.5)/12,b=TAU*(j+.5)/10
    g.rect(edge(i,j),edge(i+1,j),edge(i+1,j+1),edge(i,j+1),c,13,
        [-s*Math.cos(a)*Math.cos(b),Math.sin(a)*Math.cos(b),Math.sin(b)])
  }
  g.pipe([x+s*R,y,z],[end,y,z],r,c,13,10)
  for(const t of [.29,y-R-.19]){
    g.pipe([x,t,z],[x,t+.17,z],r*1.197,slate,13,10)
    for(let j=0;j<9;j++){
      const a=j*TAU/9
      g.box(x+Math.cos(a)*r*1.11,t-.033,z+Math.sin(a)*r*1.11,.077,.234,.073,zinc,13)
    }
  }
  for(let u=x+s*R;s*(end-u)>.22;u+=s*2.669)
    g.pipe([u,y,z],[u+s*.185,y,z],1.124*r,zinc,13,10)
}
function chevrons(g,x,z,y,w){
  const a=g.local(x,z,0,y)
  const n=Math.floor(w/.52),d=w/n
  panel(a,0,0,0,w,.254,C.tar,13)
  for(let i=0;i<n;i++){
    const u=(i-.5*n)*d
    a.rect([u,0,.017],[u+d*.568,0,.017],[u+d,.254,.017],[u+d*.432,.254,.017],ochre,13,[0,0,1])
  }
}
// Water entering along the lower rail feeds a few small colonies of ferns.
function fern(g,x,z,k=1){
  const a=g.local(x,z,0,floor)
  for(let j=0;j<9;j++){
    const b=a.local(0,0,j*2.39)
    const h=k*(.421+.342*Math.sin(j*2.941))
    const tip=t=>[0,h*(1.829*t-.911*t*t),t*t*.49*k]
    for(let i=0;i<5;i++){
      const [u,y,v]=tip((i+.172)/5),r=.181*k*(1-i*.167)
      for(const s of pair)b.rect([u,y,v],[s*r,y+r*.613,v+r*.446],
        [s*r*.878,y+r*.877,v+r*.713],tip((i+.934)/5),tint(i%2?C.leaf:C.moss,1+j%3*.215),13,[0,.873,.49])
    }
  }
}
function intake(ctx,g,h,upper){
  const {place,hang}=hands(ctx,g,h)
  if(upper){
    flat(g,11,6.5,19.91,10.891,C.water,.109,6)
    for(const z of [2.511,6.078,9.644]){
      elbow(g,6.271,z,.708,2.884,.101)
      elbow(g,14.673,z,.708,2.884,21.879)
    }
    g.prop('toolbox',11.64,.861,13.611)
    g.prop('pressure-gauge',10.615,.861,13.518)
    serviceChart(g.local(9.416,14.389,-PI/2),0,1.253,0)
    hookCoil(g.local(9.461,16.318,-PI/2),0,2.087,0,C.tar)
    place('gas-bottle',10.121,14.916)
    place('gas-bottle',10.472,14.931)
    oilskin(g.local(15.651,19.827,PI),0,2.278,.04)
    oilskin(g.local(16.551,19.827,PI),0,2.278,.04,brine)
    boots(g,16.062,19.251,PI)
    g.prop('vent-box',3.264,1.641,19.536,1.374,PI)
    g.prop('conduit',5.212,1.417,19.731,1.247,PI)
    g.prop('fuse-box',5.212,1.107,19.487,.934,PI)
    wheel(g,5,1.977,16.997,.921,red,6)
    towel(g,11.151,.865,14.406,.414,.582)
    fern(g,13.231,12.285,.941)
    spill(g,13.36,16.676,.997,2.111)
    footfalls(g,[15.017,17.382],[4.418,18.039],15)
    hang(10.835,10.13,2.871,3)
    return
  }
  elbow(g,3.214,11.636,.86,3.35,.117)
  elbow(g,5.214,9.211,.813,3.485,.117)
  elbow(g,15.114,8.152,.677,3.691,21.841)
  ctx.hull(g,3.214,11.636,1.773,1.773,2.456,.634)
  ctx.hull(g,5.214,9.211,1.709,1.709,2.429,.634)
  flat(g,3.988,11.487,5.853,8.751,C.water,.671,6)
  // The trough has a broken rail on the vault side.
  for(const x of [1.181,6.762])for(const z of [8.062,10.061,14.176,15.829])
    g.box(x,.632,z,.083,1.092,.086,C.iron,13)
  for(const z of [8.951,14.972])g.box(6.742,1.698,z,.087,.091,2.036,ochre,13)
  for(const x of [10.342,11.176,12.014])g.pipe([x,3.192,.138],[x,3.192,19.88],.217,brine,13,9)
  for(const z of [2.443,7.119,12.336,17.224]){
    g.box(11.176,2.889,z,2.412,.117,.136,zinc,13)
    for(const s of pair)g.box(11.176+s*1.146,2.946,z,.088,1.913,.094,slate,13)
  }
  g.prop('gearbox',17.685,1.063,10.565)
  g.prop('pressure-gauge',19.216,1.063,10.543)
  g.prop('toolbox',16.921,1.063,10.797)
  mug(g,18.583,1.063,10.944)
  place('gas-bottle',20.729,9.291)
  place('locker-bank',11.483,.705)
  windowBand(g,11,2.376,.282,5.31,1.572,[.224,.435,.507],4)
  // Instrument panel beneath the task light. Its side and hanging
  // log sheets leave the two ends of the counter clear for pickups.
  const box=g.local(16.591,10.174)
  box.box(0,1.062,0,1.167,1.415,.342,slate,13)
  for(let i=0;i<4;i++)panel(box,0,1.963+.093*i,.186,.888,.054,C.tar)
  for(const s of [-1,0,1]){
    dial(box,s*.287,1.721,.207,.092,C.ink,13,8)
    dial(box,s*.287,1.721,.224,.049,s?C.gold:C.rose,1,8)
    panel(box,s*.287,1.293,.213,.129,.189,oxide,13)
  }
  for(let j=0;j<2;j++){
    const x=17.672+j*.51
    g.box(x,1.061,10.13,.047,1.443,.098,C.iron)
    g.prop('watch-log',x,1.831,10.173,1.249)
  }
  docket(g,18.076,1.069,10.993)
  towel(g,16.412,1.069,11.306,.519,.622)
  const ledge=g.local(7.036,11.441,-PI/2)
  for(const u of [-2.438,1.346])chevrons(ledge,u,0,.237,3.217)
  chevrons(g,4.163,16.029,.214,5.592)
  fern(g,14.319,9.458,1.431)
  fern(g,5.634,16.27)
  g.prop('bin',14.41,floor,10.967,.691)
  hookCoil(g,14.604,1.164,8.939)
  spill(g,13.364,10.411,2.044,1.838)
  spill(g,8.032,15.238,1.112,3.231)
  drain(g,10.047,10.127,17.317,1.743)
  strip(g,10.047,10.137,2.117,17.319)
  hang(9.638,12.921,3.083,1)
  hang(15.886,10.561,2.981,2)
}
function chain(ctx,g,h){
  const {hang}=hands(ctx,g,h)
  windowBand(g,2.446,1.134,.283,3.693,1.921,[.247,.441,.501],3)
  const a=g.local(1.563,4.339)
  wheel(a,0,2.069,.213,.979,red,6)
  a.pipe([0,2.069,-.64],[0,2.069,.176],.726,C.iron,13,12,.742,true)
  a.box(0,2.173,-.432,.419,1.635,.438,slate,13)
  for(const s of pair)for(let i=0;i<9;i++){
    const x=s*1.04,y=.124+.253*i
    if(i%2)a.box(x,y-.139,.191,.094,.281,.164,slate,13)
    else hoop(a,x,y,.318,.166,.067,C.iron,8)
  }
  g.prop('pressure-gauge',8.178,1.109,1.551,1.27,-PI/2)
  g.prop('toolbox',8.039,.656,8.147)
  g.prop('wire-bundle',8.719,1.623,2.342,.854,-PI/2)
  towel(g,7.553,1.118,4.013,.573,.669)
  mug(g,8.422,1.119,3.808)
  docket(g,7.838,1.116,3.527)
  g.prop('bottle',7.761,1.119,1.558,1.208)
  g.prop('watch-log',8.71,1.546,4.496,1.228,-PI/2)
  hoist(g,7.779,2.716,1.389,h,.971)
  chevrons(g,7.828,4.024,.272,1.589)
  g.box(1.411,.083,6.436,2.153,.269,3.732,C.tar,13)
  for(let j=0;j<6;j++){
    const y=.361+.151*j
    a.pipe([.137,y,1.928],[.137,y+.133,1.928],.696,j%2?C.rust:C.wood,13,14,.711,true)
    for(let k=0;k<11;k++){
      const t=TAU*(k+.5*(j%2))/11
      hoop(a,.141+.691*Math.cos(t),y+.034,1.939+.701*Math.sin(t),.161,.058,oxide,8)
    }
  }
  // The hanging chain runs continuously over the wall sheave.
  for(let j=0;j<10;j++){
    const t=PI*j/9
    hoop(a,1.067*Math.cos(t),2.071+1.067*Math.sin(t),.309,.157,.064,j%2?oxide:C.iron,8)
  }
  g.prop('service-lamp',8.708,1.431,7.683,.813,-PI/2)
  spill(g,6.089,4.216,1.269,2.086)
  fern(g,6.714,1.099,.734)
  lever(g,8.312,1.109,3.213,.153)
  drain(g,4.77,4.489,6.336,.457)
  hang(4.629,5.298,2.823,3,.271)
}
function pileOfBooks(g,x,y,z){
  for(let j=0;j<4;j++)g.prop('hymnal',x+.013*j,y+.071*j,z,.926,.086*Math.sin(j*2.139))
}
function chapel(ctx,g,h,upper){
  const {place,hang}=hands(ctx,g,h)
  if(upper){
    flat(g,7.5,7.5,8.887,8.887,C.water,.114,6)
    for(const x of [4.321,7.578,10.891])g.box(x,.138,7.513,.177,.24,8.957,C.wood,57)
    for(let i=0;i<3;i++)g.prop('hymnal',5.317+.267*i,.032,13.712,1,.137*i)
    // Echo the rose and pipes up in the organ loft without obscuring
    // the bell stair connection on the right.
    for(const s of pair)for(let j=0;j<8;j++){
      const x=8+s*(1.711+.252*j),y=3.486-j*.211
      g.pipe([x,.622,15.654],[x,y,15.654],.111,zinc,13,7,.112,true)
      g.pipe([x,y-.119,15.654],[x,y-.047,15.654],.129,ochre,13,7)
    }
    for(const x of [3.151,8.078,12.896]){
      g.box(x,3.438,7.894,.361,.269,15.672,C.wood,57)
      for(const z of [.367,15.747])beam(g,[x,1.783,z],[x,3.483,z+(z<8?1.941:-1.941)],.139,.164,C.wood)
    }
    const rose=g.local(7.858,.229)
    dial(rose,0,2.006,.021,1.453,C.tar,13,24)
    hoop(rose,0,2.006,.042,1.319,.081,C.rose,24,1)
    for(let j=0;j<8;j++){
      const t=j*PI/4
      dial(rose,.807*Math.cos(t),2.006+.807*Math.sin(t),.063,.288,j%2?brine:C.rose,1,8)
    }
    dial(rose,0,2.006,.061,.383,C.mint,1)
    for(const u of [-3.127,3.127]){
      windowBand(rose,u,.756,0,1.324,2.515,brine,2)
      for(let j=0;j<3;j++)panel(rose,u,.839+.738*j,.166,1.231,.112,C.plum)
    }
    g.box(8.018,.126,13.636,1.233,.327,.461,C.wood,57)
    ctx.hull(g,8.018,13.636,1.233,.461,.453)
    g.prop('hymnal',8.297,.455,13.625)
    g.prop('candles',7.621,.455,13.681)
    place('lectern',10.789,13.848,PI)
    g.prop('candles',3.367,floor,1.273)
    pileOfBooks(g,10.956,.036,14.657)
    pileOfBooks(g,6.883,.036,13.631)
    scraps(g,10.664,13.342,.531,6)
    hang(8,12.931,2.915,3)
    ctx.lamp(g,7.845,1.548,2.381,1)
    return
  }
  // Very shallow water, below the existing wax ring and the pew knees.
  // The dry walk by the east wall leads to the broken side entrance.
  slats(g,14.481,7.921,2.568,15.374,C.wood,.078)
  const a=g.local(8,.449)
  dial(a,0,2.891,.018,1.757,C.ink,13,28)
  hoop(a,0,2.891,.053,1.664,.134,zinc,24)
  hoop(a,0,2.891,.082,1.475,.083,C.rose,24,1)
  for(let i=0;i<8;i++){
    const p=(j,d)=>[Math.cos((i+j)*PI/4)*d,2.891+Math.sin((i+j)*PI/4)*d,.091]
    a.rect(p(0,.31),p(.369,1.36),p(.809,1.167),p(.795,.489),i%2?C.rose:tint(C.rose,.682),1,[0,0,1])
    a.pipe(p(.919,.213),p(.919,1.435),.034,C.iron,13,5)
  }
  dial(a,0,2.891,.149,.284,C.mint,1,12)
  hoop(a,0,2.891,.116,1.111,.051,C.wood,24)
  hoop(a,0,2.891,.141,.541,.069,slate,16)
  for(let j=0;j<8;j++){
    const t=PI*(j+.461)/4
    hoop(a,Math.cos(t)*.885,2.891+Math.sin(t)*.885,.137,.277,.029,C.tar,12)
  }
  for(let j=0;j<19;j++){
    const z=2.618+j*.599,x=8+.656*Math.cos(3.78*j)
    flat(g,x,z,.097+.368*Math.abs(Math.sin(j)),.027+j%4*.023,tint(C.rose,.429),.063,72)
    flat(g,x+.651,z+.099,.187,.042,brine,.063,72)
  }
  for(const s of pair)for(let j=0;j<8;j++){
    const x=8+s*(2.082+.162*j),y=3.352-.651*Math.sin(j*7.118)
    g.pipe([x,4.397,.381],[x-.097*s,y,.478],.061,C.moss,13,4,.022)
  }
  monitor(g,'television',8.151,1.094,1.944,1.082)
  for(const [x,z] of [[7.159,8.817],[8.711,10.956],[8.325,6.063],[7.411,12.342]]){
    g.pipe([x,.044,z],[x,.106,z],.143,ochre,13,7,.154,true)
    g.pipe([x,.096,z],[x,.211,z],.067,C.cream,13,6,.067,true)
    g.pipe([x,.199,z],[x+.02,.317,z],.04,C.gold,1,5,.011)
    for(let i=0;i<4;i++)flat(g,x+.137*Math.sin(i),z+.271+i*.187,.191,.049,ochre,.062,72)
  }
  for(let j=0;j<7;j++){
    const z=3.26+j*1.721
    flat(g,7.732+.418*Math.sin(j),z,.607+.581*Math.sin(j*3.759),.069,tint(C.rose,.319),.065,72)
  }
  for(const x of [3.451,12.729])for(const z of [2.224,7.814,12.684]){
    g.box(x,floor,z,.181,4.33,.187,C.wood,57)
    beam(g,[x,2.569,z],[x+(x<8?2:-2),4.414,z],.128,.14,C.wood)
    ctx.hull(g,x,z,.183,.187,4.33)
  }
  // Votive papers follow the same sag as their line. Leave a clear
  // sightline between the two groups to the glass rose at the far end.
  const lineY=t=>4.021-.827*(1-t*t)
  wire(g,[3.451,4.021,7.814],[12.729,4.021,7.814],.827,.026,ochre,16)
  for(let j=-8;j<=8;j++){
    if(Math.abs(j)<2)continue
    const x=8.09+j*.521,y=lineY(j*.521/4.639),length=.295+.178*Math.abs(Math.sin(j))
    panel(g,x,y-length,7.841,.211,length,j%3?C.cream:red,13)
    panel(g,x,y-.118,7.872,.031,.191,slate)
    for(let k=0;k<3;k++)panel(g,x,y-.149-.047*k,7.871,.126,.019,C.wood)
  }
  towel(g,11.278,1.084,11.37,.704,.786,C.plum)
  fern(g,11.875,11.621,.741)
  fern(g,13.758,7.981,1.479)
  fern(g,3.967,14.238,.571)
  fern(g,6.052,9.343,.618)
  const flowers=g.local(9.704,1.905)
  flowers.pipe([0,1.094,0],[0,1.428,0],.149,brine,13,7,.071,true)
  for(let j=0;j<8;j++){
    const p=[.218*Math.sin(j*2.534),1.68+.173*Math.cos(j),.14*Math.cos(j*4)]
    flowers.pipe([0,1.334,0],p,.019,C.leaf,13,4)
    dial(flowers,...p,.081,j%3?C.cream:ochre,13,6)
  }
  ctx.lamp(g,8,2.051,2.733,1)
  ctx.lamp(g,8,10.186,1.694,2)
}
function sawmill(ctx,g,h){
  const {place,lamp}=hands(ctx,g,h)
  windowBand(g,5.987,2.167,.223,9.943,1.749,[.182,.43,.477],6)
  g.box(10.341,.033,6.491,2.345,2.062,2.434,brine,56)
  const rail=g.local(8.276,8.366,PI/2)
  for(const u of [-2.113,0,2.113])rail.box(u,.031,0,.094,1.179,.107,ochre,13)
  for(const y of [.603,1.187])rail.box(0,y,0,4.323,.094,.094,ochre,13)
  ctx.hull(rail,0,0,4.334,.111,1.239)
  g.prop('wire-bundle',10.539,2.064,.247)
  g.prop('punch-clock',13.411,1.287,.341)
  wheel(g,10.341,1.109,7.885,.844,oxide)
  grille(g,10.368,.031,8.181,2.125,2.043,ochre)
  for(const s of pair){
    g.box(10.369+s*1.058,1.012,8.19,.107,.126,.746,ochre,13)
    g.box(10.369+s*1.058,.053,8.197,.126,.146,.749,C.iron,13)
  }
  ctx.hull(g,10.342,8.177,2.229,.123,2.131)
  g.box(11.509,.067,6.921,.546,2.114,.724,slate,13)
  ctx.hull(g,11.509,6.921,.546,.724,2.181)
  for(let j=0;j<3;j++)for(const s of pair){
    const x=11.509+.114*s,y=1.036+.361*j
    dial(g,x,y,7.304,.093,C.ink,13,8)
    dial(g,x,y,7.328,.048,j===0?oxide:C.gold,j?1:13,8)
  }
  mug(g,12.374,1.158,15.598)
  docket(g,12.354,1.164,14.904)
  towel(g,12.409,1.164,16.02,.549,.694)
  fern(g,2.293,10.184)
  fern(g,13.772,8.444,.709)
  hookCoil(g.local(.18,4.943,-PI/2),0,2.198,0,C.tar)
  g.prop('watch-log',6.934,1.238,.169,1.531)
  g.prop('timecards',7.643,1.294,.239)
  for(let j=0;j<27;j++){
    const x=11.023+.481*Math.cos(j*1.617),z=8.99+.413*Math.sin(j*3.121)
    g.box(x,.037,z,.151,.111+.122*Math.cos(j)*Math.cos(j),.097,j%2?ochre:C.wood,3)
  }
  elbow(g,10.329,6.248,.623,3.427,15.887)
  ctx.hull(g,10.341,6.491,2.345,2.462,2.122)
  for(const [x,z,w,d,y] of [[1.352,13.214,1.261,4.017,.624],[13.697,13.235,1.947,5.257,1.154]]){
    for(let i=0;i<5;i++)stack(g,x,y+.296*i,z,w,d-.094*(i%2),.251,i%2?C.wood:ochre)
    ctx.hull(g,x,z,w,d,1.427,y)
  }
  g.prop('toolbox',4.537,.894,1.644)
  g.prop('welding-mask',5.719,.894,1.827)
  g.prop('fuel-can',2.847,.894,1.753)
  place('drill-press',11.898,1.995,.164)
  straw(g,6.011,14.741,4.987,2.117)
  straw(g,9.592,10.493,1.918,4.184)
  lamp(6.441,11.82,3.294,2,3.19)
  lamp(9.852,4.347,3.078,1)
}
// Ticker paper running down the cabinet and curling over the floor.
// The result follows the same continuous path at both printers.
function feedPaper(g,x,z,y,w=.358){
  const a=g.local(x,z)
  const points=[[y+.021,-.58],[y+.022,-.307],[y+.026,.025],[y-.117,.089],[.406,.119],[.156,.178],[.069,.342],[.064,.489],[.091,.683],[.052,.782]]
  for(let i=1;i<points.length;i++){
    const p=(t,s,d=0)=>{
      const [u,v]=points[i-1],[U,V]=points[i]
      return [s*w+.031*Math.cos((i+t)*.945),u+(U-u)*t+d,v+(V-v)*t+d]
    }
    a.rect(p(0,-.5),p(0,.5),p(1,.5),p(1,-.5),C.cream,13,[0,.552,.834])
    for(let j=0;j<3;j++)a.rect(p(j/3,-.362,.016),p(j/3,.255-.122*(j%2),.016),p((j+.146)/3,.255-.122*(j%2),.016),
       p((j+.146)/3,-.362,.016),j%2?C.clay:C.iron,13,[0,.552,.834])
  }
}
function sluice(ctx,g,h,upper){
  const {place,hang,lamp}=hands(ctx,g,h)
  if(upper){
    wheel(g,9,2.033,8.063,1.593,red,8)
    g.prop('motor',16.219,.86,7.127)
    g.prop('gearbox',16.217,.86,10.393)
    g.prop('toolbox',16.178,.86,5.692)
    flat(g,2.5,4.5,4.94,6.912,C.water,.113,6)
    g.box(8.942,3.421,5.011,6.161,.329,.293,slate,13)
    for(const x of [6.137,11.837])g.box(x,.092,4.992,.251,3.512,.289,C.iron,13)
    for(const x of [3.184,4.038,4.916]){
      g.pipe([x,.118,5.014],[x,3.411,5.014],.262,brine,13,8)
      g.pipe([x,3.411,.209],[x,3.411,5.139],.257,oxide,13,8)
      for(const y of [.326,1.77,2.627])g.pipe([x,y,5.014],[x,y+.121,5.014],.323,slate,13,8)
    }
    g.pipe([1.762,1.922,4.963],[9.077,1.922,4.963],.494,C.iron,13,10,.503,true)
    serviceChart(g.local(17.792,8.446,PI/2),0,1.579,.037)
    hookCoil(g.local(17.791,10.892,PI/2),0,2.318,0,C.tar)
    g.prop('fuel-can',16.471,.86,9.214)
    mug(g,15.462,.86,11.589)
    towel(g,16.421,.866,12.028,.548,.627)
    docket(g,15.431,.868,9.012)
    place('rolling-cabinet',11.418,13.427,PI)
    place('gas-bottle',16.848,4.286)
    place('gas-bottle',17.264,4.296)
    oilskin(g.local(12.697,13.817,PI),0,2.239,.031)
    fern(g,5.219,7.389,.843)
    spill(g,7.913,9.342,2.883,1.486)
    footfalls(g,[12.716,11.623],[15.23,3.756],11)
    lamp(11.81,8.841,3.065,3)
    return
  }
  windowBand(g,7.379,1.184,.247,12.324,2.798,[.256,.479,.527],7)
  g.box(5.561,.874,2.76,5.491,1.542,.788,brine,13)
  for(let j=0;j<5;j++){
    const x=3.616+j*.975
    gauge(g,x,1.877,3.279,.392,.514+j*.489)
    lever(g,x,.866,4.032,.187*Math.cos(j))
    for(let i=0;i<3;i++)panel(g,x+(i-1)*.221,1.163,3.182,.159,.112,(j+i)%4?oxide:C.gold,(j+i)%4?0:1)
  }
  ctx.hull(g,5.561,2.76,5.491,.788,1.542,.874)
  // Duplicate chart recorders still spooling out the water level.
  for(const x of [2.613,8.386]){
    g.box(x,.861,4.138,.712,.211,.497,C.iron,13)
    g.box(x,1.063,4.021,.679,.196,.337,brine,13)
    g.pipe([x-.316,1.328,4.019],[x+.317,1.328,4.019],.129,C.cream,13,9,.127,true)
    for(const s of pair)g.box(x+s*.343,.893,4.136,.083,.514,.498,slate,13)
    panel(g,x,.937,4.413,.501,.067,C.ink)
    feedPaper(g,x,5.018,.86)
  }
  const level=g.local(17.791,6.362,PI/2)
  level.box(0,1.418,0,4.411,1.921,.127,slate,13)
  panel(level,0,1.519,.092,4.256,1.729,C.tar)
  for(let j=0;j<4;j++)panel(level,0,1.681+.482*j,.118,3.869,.017,slate)
  for(let j=0;j<10;j++)panel(level,(j-4.5)*.417,1.672,.116,.017,1.441,slate)
  for(let j=0;j<32;j++){
    const p=k=>[(k-16)*.118,2.182+.114*Math.cos(k*.503)+.718*Math.exp(-Math.pow((k-21)*.373,2)),.146]
    level.pipe(p(j),p(j+1),.021,C.cream,13,4)
  }
  level.box(0,3.398,0,3.541,.109,.182,C.iron,13)
  panel(level,0,3.381,.093,3.337,.081,C.gold,1)
  fern(g,1.663,4.673)
  fern(g,12.467,8.12,.569)
  spill(g,6.346,7.437,2.818,1.035)
  docket(g,5.173,.865,4.596)
  mug(g,12.846,.784,7.171)
  docket(g,14.182,.785,7.524)
  g.prop('gas-canister',15.792,.783,6.524,.637)
  g.prop('returned-mail',3.056,.861,4.456)
  mug(g,3.371,.861,4.387)
  place('chair',6.263,5.787,PI)
  place('medical-cart',16.362,12.741)
  g.prop('pressure-gauge',13.104,.786,6.518)
  g.box(14.243,.779,5.067,2.887,2.321,1.795,slate,56)
  g.box(14.243,3.057,5.067,3.011,.234,1.943,zinc,13)
  wheel(g,14.243,1.989,6.31,.936,red)
  ctx.hull(g,14.243,5.067,2.887,1.794,2.537,.779)
  for(const x of [13.344,14.146,15.016]){
    g.pipe([x,2.984,5.171],[x,4.784,5.171],.186,oxide,13,8)
    g.pipe([x,4.641,.264],[x,4.641,5.403],.186,slate,13,8)
  }
  g.prop('medical-cart',15.379,.781,7.093,1,-1.426)
  g.prop('conduit',15.284,.617,.257,1.373)
  g.prop('gas-canister',14.494,.874,12.486)
  g.box(14.437,1.374,13.656,1.081,1.239,.388,C.chalk,13)
  const cross=g.local(14.437,13.441,PI)
  panel(cross,0,1.635,0,.222,.69,red)
  panel(cross,0,1.859,.017,.716,.221,red)
  scraps(g,7.163,6.792,.872,6)
  hang(7.485,4.72,3.106,2)
  hang(14.838,11.674,2.891,1)
}
function cooper(ctx,g,h){
  const {place,hang}=hands(ctx,g,h)
  slats(g,5.5,8,10.624,15.627,C.wood,floor)
  for(const x of [1.684,2.132,2.599]){
    hoop(g,x,2.189,.331+(x-1.689)*.091,.863,.078,C.tar)
    g.box(x,3.024,.263,.073,.269,.193,C.iron,13)
  }
  for(const z of [2.29,5.362,8.311,11.61,14.237]){
    g.box(5.5,4.227,z,10.793,.274,.289,C.wood,57)
    for(const s of pair)beam(g,[5.5+s*5.267,2.451,z],[5.5+s*3.625,4.339,z],.137,.16,C.wood)
  }
  windowBand(g,4.381,1.579,.231,2.581,2.026,brine,2)
  windowBand(g.local(10.783,4.553,PI/2),0,1.372,0,4.572,2.061,[.23,.379,.499],3)
  const board=g.local(.239,4.223,-PI/2)
  board.box(0,1.214,.047,4.514,1.375,.121,C.wood,57)
  for(let j=0;j<6;j++){
    const x=(j-2.5)*.633
    board.box(x,1.437,.159,.081,.857, .09,ochre,13)
    board.box(x,2.187,.227,.396,.186,.174,j%2?slate:C.iron,13)
  }
  g.prop('till',4.873,.813,4.692,.966)
  g.prop('toolbox',1.911,.936,2.431)
  g.prop('receipt-roll',4.551,.816,5.038)
  barrel(g,1.903,.945,5.573,.629,.814)
  place('chair',8.837,6.371,-1.391)
  place('shop-shelves',9.431,.711)
  for(let i=0;i<3;i++)for(let j=0;j<3;j++){
    const x=9.028+.409*i,y=.261+.51*j
    g.pipe([x,y,.766],[x,y+.339,.766],.161,ochre,3,8,.163,true)
    for(let t=0;t<3;t++)g.pipe([x,y+.067+t*.101,.766],[x,y+.091+t*.101,.766],.174,C.wood,13,8)
  }
  barrel(g,9.249,floor,5.113,.663,.859)
  ctx.hull(g,9.249,5.113,1.318,1.318,.891)
  straw(g,8.713,5.479,1.649,1.357)
  straw(g,3.765,8.084,2.164,2.836)
  // A short steam press, two unfinished staves and the adze left on
  // its bench. The shaving trail stops at the street door.
  const press=g.local(1.948,4.261,-PI/2)
  press.box(0,.949,0,1.419,.136,.862,slate,13)
  for(const s of pair)press.box(s*.59,1.073,0,.147,1.133,.273,C.iron,13)
  press.box(0,2.162,0,1.427,.173,.427,slate,13)
  press.pipe([0,1.392,0],[0,2.627,0],.091,C.tar,13,7)
  press.box(0,1.328,0,.792,.136,.648,slate,13)
  press.pipe([-.476,2.551,0],[.478,2.551,0],.034,zinc,13,6)
  for(const s of pair)press.box(s*.449,2.476,0,.148,.138,.143,C.wood,13)
  g.box(8.999,.926,15.251,2.377,.152,1.079,ochre,13)
  for(const s of pair)for(const t of pair)g.box(8.999+s*1.036,floor,15.251+t*.422,.116,.916,.117,C.wood,57)
  ctx.hull(g,8.999,15.251,2.377,1.064,1.078)
  for(const z of [15.058,15.398])for(let j=0;j<4;j++){
    const p=i=>[8.046+.334*i,1.119+.242*Math.sin(i*PI/4),z]
    beam(g,p(j),p(j+1),.077,.269,C.wood)
  }
  towel(g,9.226,1.085,15.792,.51,.569)
  mug(g,9.885,1.085,15.451)
  g.box(7.938,1.037,15.517,.412,.186,.384,C.iron,13)
  g.pipe([7.778,.721,15.796],[7.778,1.218,15.796],.041,zinc,13,6)
  straw(g,7.438,14.887,1.879,1.226)
  hookCoil(g.local(.193,7.224,-PI/2),0,2.326,0)
  for(const z of [9.107,11.889])hoop(g.local(.196,z,-PI/2),0,2.47,.064,.845,.085,C.tar)
  g.prop('watch-log',8.668,1.461,.153,1.33)
  g.prop('ration-tin',1.291,.941,6.668)
  mug(g,2.819,.943,6.539)
  docket(g,3.987,.817,4.764)
  hang(3.86,5.834,2.954,2)
  hang(7.948,10.614,3.196,3)
}
function winchRoom(ctx,g,h,upper){
  const {place,hang}=hands(ctx,g,h)
  if(upper){
    for(const [x,z,w,d] of [[3.35,9.65,6.682,8.699],[7,1.25,13.972,2.482],[12.35,9.65,3.293,8.68]])
      flat(g,x,z,w,d,C.water,.106,6)
    for(const x of [1.19,5.911,12.644])for(const z of [1.194,7.237,12.841]){
      g.pipe([x,.121,z],[x,3.936,z],.302,C.wood,3,8)
      g.pipe([x,1.141,z],[x,1.448,z],.361,C.tar,13,8)
    }
    slats(g,8.694,9.547,3.852,8.637)
    windowBand(g,7,1.162,.251,13.24,2.301,[.142,.311,.411],6)
    for(const x of [1.196,5.922,12.663]){
      g.box(x,3.299,7,.467,.331,13.599,C.wood,57)
      for(const z of [1.223,7.227,12.781]){
        const s=z<8?1:-1
        beam(g,[x,1.507,z],[x,3.359,z+s*1.822],.217,.188,C.wood)
      }
    }
    for(const z of [1.194,7.237,12.841]){
      g.box(7,3.511,z,13.871,.258,.311,C.wood,57)
      wire(g,[6.129,3.285,z],[12.541,3.283,z],.703,.043,C.tar)
    }
    for(const x of [1.188,5.911,12.644])for(let i=0;i<3;i++)hoop(g,x,1.689+.127*i,7.596,.441,.063,C.ink)
    wire(g,[5.963,1.423,7.246],[1.195,1.396,7.396],.513,.041,ochre)
    wire(g,[1.186,1.423,7.411],[1.186,1.396,12.813],.721,.046,ochre)
    hookCoil(g,12.578,2.142,7.533)
    g.prop('service-lamp',5.924,1.736,1.529,.807)
    g.prop('service-lamp',12.696,1.736,1.491,.807)
    oilskin(g.local(8.127,13.787,PI),0,2.494,.067)
    boots(g,8.233,13.328,PI)
    place('milk-crate',9.294,13.303)
    place('toolbox',9.891,13.441)
    fern(g,7.145,5.646,.697)
    hang(4.264,4.168,2.711,3)
    return
  }
  slats(g,7,7,13.649,13.645,C.wood,floor)
  windowBand(g,3.879,1.281,.236,5.532,2.277,[.175,.369,.459],4)
  for(const x of [5.766,7.241]){
    hoop(g,x,2.079,.694,.696,.194,j=>j%4===0?C.cream:oxide)
    g.box(x,2.769,.44,.061,.197,.607,C.iron,13)
  }
  monitor(g,'television',10.771,.923,8.893,.929,-.964)
  mug(g,11.226,.923,10.033)
  const drum=g.local(4.879,8.499,-PI/2)
  hoop(drum,0,1.773,.018,1.374,.092,ochre,18)
  for(let j=0;j<9;j++){
    const x=1.184*Math.cos(j*TAU/9),y=1.773+1.184*Math.sin(j*TAU/9)
    dial(drum,x,y,.047,.084,C.tar,13,6)
  }
  g.prop('cable-reel',1.686,.594,1.876,1.324,.394)
  g.prop('returned-mail',10.642,.923,9.864)
  g.prop('radio',12.298,1.016,2.472)
  g.prop('watch-log',11.766,1.521,.164,1.469)
  g.prop('timecards',12.712,1.329,.243)
  g.prop('payphone',13.623,1.234,3.112,1.162,-PI/2)
  mug(g,11.716,1.023,2.707,oxide)
  docket(g,10.786,.927,11.672)
  g.prop('sentry-radio',11.128,.927,11.327,.786,-1.142)
  towel(g,10.696,.929,12.003,.434,.56)
  fern(g,4.092,11.075,1.011)
  fern(g,1.351,5.683,.761)
  spill(g,6.391,6.923,1.637,2.241,C.water,.048)
  footfalls(g,[7.248,13.311],[6.495,5.394],12)
  for(const z of [6.815,10.188])g.box(3.182,.046,z,3.911,.239,.276,C.iron,13)
  for(let j=0;j<13;j++){
    const u=1.612+.236*j
    g.pipe([u,1.773,8.5],[u+.097,1.773,8.5],1.076,j%2?ochre:C.wood,13,16)
  }
  hookCoil(g,7.119,1.032,.231)
  for(let j=0;j<4;j++)g.pipe([9.702,.053+j*.121,11.765],[9.702,.137+j*.121,11.765],.394,ochre,13,10,.386,true)
  g.prop('crate',2.916,.594,2.599)
  g.prop('toolbox',4.187,.594,3.146)
  place('chair',12.263,8.651,-PI/2)
  cord(g,[[2.019,9.563],[2.231,10.875],[3.532,11.019],[4.002,10.329],[3.261,10.019],[2.714,10.58]])
  hang(5.994,8.866,2.982,3)
  hang(10.449,4.219,3.137,2)
}
function cannery(ctx,g,h){
  const {place,lamp,hang}=hands(ctx,g,h)
  windowBand(g,13.998,3.894,.236,22.172,2.176,[.151,.367,.411],12)
  for(let i=0;i<3;i++){
    const z=4+i*5
    g.prop('market-scale',6.813,i===0?.861:.844,z,1.371)
    brineBox(g,10.072,.862,z)
    brineBox(g,13.653,.862,z,false)
    if(i===0)g.prop('receipt-roll',7.481,.861,z)
    spill(g,12.371,z,1.171,.561,C.rust,.893,13)
    lamp(11.673,z,3.413,2,5.174)
  }
  g.box(25.334,3.999,10,.233,.231,19.83,C.iron,13)
  for(let j=0;j<15;j++){
    const z=1.236+j*1.256,y=2.321+.397*Math.sin(j)
    g.pipe([25.334,4.113,z],[25.334,y+.041,z],.04,C.tar,13,5)
    g.box(25.334,3.861,z,.437,.368,.176,zinc,13)
    for(const s of pair)for(let i=0;i<5;i++){
      const p=k=>[25.334+s*.179*(1-Math.cos(k*PI/5)),y-.272*Math.sin(k*PI/5),z]
      g.pipe(p(i),p(i+1),.029,C.iron,13,5,i===4?.011:.029)
    }
  }
  flat(g,25.3,10,2.186,15.967,slate,.873,72)
  for(let j=0;j<23;j++){
    const z=2.359+j*.681
    g.pipe([24.146,.86,z],[26.452,.86,z],.086,C.tar,13,7)
  }
  for(const [x,z,count] of [[15.486,15.641,2],[16.634,15.641,3],[16.639,16.437,1],[30.866,17.318,2],[32.019,17.319,2]]){
    for(let j=0;j<count;j++)brineBox(g,x,.034+.535*j,z,j===count-1)
    ctx.hull(g,x,z,1.109,.779,.539*count)
  }
  place('hand-truck',17.689,15.11,.457)
  place('chest-freezer',20.276,1.147)
  place('pallet-jack',14.531,10.873,.077)
  g.prop('steam-pipes',17.136,.034,.566,1.233)
  g.prop('steam-pipes',23.371,.034,.583,1.233)
  g.prop('conduit',20.31,1.169,.268,1.177)
  for(let i=0;i<2;i++){
    const x=19.638+i*1.218
    g.box(x,4.611,9.713,.186,.216,18.715,slate,13)
    for(const z of [3.041,8.17,13.081,17.923])g.box(x,4.733,z,.081,2.117,.084,C.iron,13)
  }
  g.prop('motor',25.233,.946,2.894)
  // Packed cartons advance from the brining tubs to the rear shutter.
  // A loose length of label stock unspools onto the wet floor.
  for(const z of [4.103,7.814,10.026,13.671,16.743]){
    stack(g,25.332,.947,z,1.118,.757,.531,ochre,C.wood)
    if(z===7.814||z===16.743)stack(g,25.296,1.48,z,.918,.665,.399,C.wood,slate)
  }
  feedPaper(g.local(23.976,15.643,PI/2),0,0,.947,.419)
  for(const z of [4,9,14]){
    towel(g,8.779,z===4?.861:.845,z+1.012,.523,.593)
    g.prop('ration-tin',15.116,.862,z-.196)
    docket(g,15.669,.858,z+.246)
    mug(g,16.051,.855,z+.496)
  }
  for(const x of [1.991,2.862,3.737,4.589]){
    oilskin(g,x,2.484,.181,x>3.22?ochre:brine)
    boots(g,x,.636)
  }
  for(const x of [16.928,23.342])g.box(x,3.579,.41,.271,1.219,.233,slate,13)
  footfalls(g,[19.653,19.531],[20.723,7.384],19)
  spill(g,19.748,11.489,2.267,4.218)
  spill(g,20.014,6.922,1.989,1.322)
  g.prop('market-scale',16.248,.846,13.818,1.632)
  hang(17.247,14.152,3.042,2,.467)
  drain(g,22.942,10.404,17.423,.32)
  strip(g,20.484,10.847,3.717,16.627)
  place('hand-truck',34.358,17.347,-1.46)
  place('changing-bench',3.349,2.539)
  place('pallet-jack',35.661,6.015,.27)
  place('chest-freezer',3.029,6.411)
  hang(21.113,13.392,3.986,1,.553)
  hang(24.573,5.921,3.626,3)
}
const rooms={S01:charcoal,S02:thresh,S03:parish,S04:lodge,S05:intake,S06:chain,
             S07:chapel,S08:sawmill,S09:sluice,S10:cooper,S11:winchRoom,S12:cannery}
function silt(ctx,id,g,h,upper){rooms[id](ctx,g,h,upper)}
module.exports={silt}
