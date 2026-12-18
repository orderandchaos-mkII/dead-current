// A shop's first piece describes the trade. The rest of its inventory
// carries the job through to the back room, the staff break and the yard.
'use strict'
const {C,PI,pair,floor,ochre,red,zinc,oxide,slate,brine,tint,flat,panel,
       dial,hoop,gauge,mug,cord,drips}=require('./room-kit.cjs')
const {stack,sacks,tapeBank,cot,seats}=require('./room-furniture.cjs')
const {mesh}=require('../prop-kit.cjs')
const {surfaces}=require('../furnishings.cjs')
const cream=tint(C.cream,.71),lime=[.516,.576,.453],dust=[.443,.38,.375],ocean=[.285,.402,.472]
const use=(paint,trim,light,desk,inventory)=>({paint,trim,light,desk,stock:inventory.split(' ')})
const tenants={
  cold:use(ocean,brine,0,'market-scale','icebox chest-freezer drums warehouse-rack hand-truck register locker-bank'),
  net:use(dust,brine,3,'radio','rigging cable-reel baskets crate workbench changing-bench hand-truck'),
  smoke:use(dust,oxide,1,'pressure-gauge','kiln firewood drums trolley warehouse-rack locker-bank toolbox'),
  fish:use(lime,brine,2,'market-scale','catch chest-freezer baskets tillstand icebox hand-truck'),
  repair:use(ocean,oxide,3,'toolbox','workbench drill-press parts-rack stool rolling-cabinet fanbench locker'),
  stores:use(dust,slate,3,'till','warehouse-rack trolley tillstand shelves stack hand-truck locker'),
  motor:use(ocean,oxide,0,'toolbox','motorbike motorstand rolling-cabinet drill-press drums locker-bank workbench'),
  arcade:use(C.plum,oxide,1,'till','cabinets vending-machine couch cabinets cigarette-machine television fanbench'),
  weld:use(dust,slate,0,'welding-mask','weldbay gas-bottle rolling-cabinet workbench locker-bank motorstand drums'),
  parcel:use(cream,oxide,3,'receipt-roll','sorter post writing trolley bench locker-bank stack'),
  grocer:use(lime,oxide,2,'till','produce shop-shelves tillstand baskets chest-freezer shelfcart produce'),
  canteen:use(cream,brine,3,'till','supper range cupboard tillstand supper chest-freezer stool'),
  video:use(C.plum,brine,1,'cassette-deck','screens tapes couch tillstand tapes cupboard'),
  lounge:use(cream,C.plum,3,'radio','couch screens tea cupboard armchair books'),
  reception:use(cream,oxide,3,'rotary-phone','concierge luggage bench couch cupboard post'),
  laundry:use(lime,brine,2,'receipt-roll','washers laundry-rack linen bench basket washers locker'),
  kitchen:use(cream,brine,3,'kettle','range supper cupboard tea chest-freezer produce stool'),
  family:use(cream,C.plum,3,'cassette-deck','cot couch supper screens range cupboard books'),
  bunk:use(dust,brine,0,'radio','berth locker-bank bed changing-bench suitcase berth tea'),
  radio:use(ocean,C.plum,2,'sentry-radio','receiver tapeBank fanbench books bed locker'),
  books:use(cream,C.wood,3,'returned-mail','books writing books trolley couch cupboard'),
  records:use(lime,slate,0,'terminal','writing files sorter fanbench files bench'),
  relay:use(ocean,brine,2,'terminal','tapeBank receiver generator mainsboard trolley locker-bank'),
  boiler:use(dust,oxide,1,'toolbox','boiler generator drums mainsboard toolbox locker-bank compressor'),
  watch:use(dust,slate,3,'sentry-radio','dispatch files locker-bank bed kettlebench bench'),
  pump:use(ocean,brine,2,'pressure-gauge','pumphouse manifold motorstand mainsboard workbench drums locker'),
  lathe:use(ocean,oxide,0,'gearbox','lathe drill-press trolley workbench locker-bank motorstand'),
  timber:use(dust,C.wood,3,'toolbox','sawbench planks firewood workbench hand-truck planks locker'),
  fuel:use(cream,oxide,2,'till','tillstand vending-machine shop-shelves oilrack chest-freezer'),
  dairy:use(lime,brine,0,'market-scale','milk icebox chest-freezer baskets trolley writing'),
  grain:use(dust,C.wood,3,'market-scale','grain weigh sacks trolley hand-truck locker grain'),
  farm:use(lime,C.wood,3,'market-scale','weigh produce sacks hand-truck grain crate cupboard'),
  waiting:use(ocean,oxide,0,'rotary-phone','bench luggage cigarette-machine bench writing vending-machine'),
  care:use(lime,brine,2,'rotary-phone','ward medical-cart pharmacy bench ward locker-bank'),
  pharmacy:use(lime,brine,0,'till','pharmacy tillstand medical-cart files bench'),
  chapel:use(cream,C.wood,3,'hymnal','altar pew lectern pew font books'),
  press:use(dust,oxide,1,'receipt-roll','press writing books trolley files hand-truck')
}

// Width, depth, height, suitable as a free island, and (for a loot site)
// the lateral reach along the counter. Unlisted props use measured bounds.
const sizes={
  counter:[2.94,1.09,.890625,true,.713],sideboard:[2.28,1.04,.890625,true,.516],
  catch:[2.31,1.06,1,true],icebox:[2.47,1.16,1.31,true],drums:[2.31,.84,1.07,true],
  rigging:[2.63,.81,2.423],baskets:[1.49,.821,.854,true],kiln:[1.94,1.27,2.846],
  firewood:[2.49,1.211,1.466,true],trolley:[1.9,1.02,1.47,true],register:[1.97,1.03,.89,true],
  stool:[.48,.48,.574,true],fanbench:[1.81,.91,.816,true],tillstand:[1.843,.917,.918,true],
  stack:[2.14,1.15,1.36,true],motorstand:[2.06,1.27,1.469,true],cabinets:[1.77,1.023,2.05],
  couch:[2.087,.94,.931],weldbay:[2.267,1.29,2.371],sorter:[2.21,.864,2.04],
  post:[1.602,.599,1.94],writing:[1.877,1.673,.89,true],bench:[2.713,.868,1.044,true],
  produce:[1.73,.959,1.321,true],shelfcart:[1.21,.866,1.414,true],supper:[2.447,1.498,.908,true],
  range:[2.316,.832,.942],screens:[1.905,.901,1.44],tapes:[1.993,.607,1.918],
  tea:[1.326,.704,.516,true],armchair:[1.03,.886,.914],concierge:[2.304,.947,2.14],
  luggage:[1.858,.702,1.047,true],washers:[1.858,.901,1.23],linen:[1.92,.866,1.091,true],
  basket:[.904,.679,.576,true],cot:[1.63,.852,1.041],bed:[2.147,1.096,.853],
  berth:[2.186,1.116,2.094],receiver:[2.306,.946,1.579],tapeBank:[2.303,1.051,2.484],
  books:[2.045,.556,2.054],files:[1.874,.724,1.443],mainsboard:[2.144,.769,2.496],
  dispatch:[1.96,1.056,1.094,true],kettlebench:[1.71,.82,.833,true],
  pumphouse:[2.064,1.186,1.94,true],sawbench:[2.862,1.362,1.522,true],
  planks:[2.941,1.122,1.268,true],oilrack:[1.625,.662,1.836],milk:[2.188,1.057,1.069,true],
  grain:[2.046,1.181,1.728,true],weigh:[2.195,1.028,.927,true],sacks:[2.413,1.112,1.073,true],
  ward:[2.39,1.447,1.134,true],pharmacy:[1.96,.557,2.092],press:[2.315,1.019,1.782,true]
}
const parts=new Map()
function fixture(name){
  if(parts.has(name))return parts.get(name)
  let [w,d,height,island=false,reach]=sizes[name]||[],x=0,z=0
  if(!w){
    const points=mesh(name).flatMap(t=>t.points)
    const [xs,ys,zs]=[0,1,2].map(n=>points.map(p=>p[n]))
    w=Math.max(...xs)-Math.min(...xs)
    d=Math.max(...zs)-Math.min(...zs)
    x=-(Math.max(...xs)+Math.min(...xs))/2
    z=-(Math.max(...zs)+Math.min(...zs))/2
    height=Math.max(...ys)+floor
    island=['lathe','motorbike','saloon','reservoir','crate','medical-cart','chest-freezer','hand-truck'].includes(name)
  }
  const value={w,d,height,island,reach,x,z}
  parts.set(name,value)
  return value
}

function table(g,w,d,t,c,closed=false){
  g.box(0,t-.086,0,w,.086,d,c,13)
  for(const s of pair){
    for(const v of pair)g.box(s*(w-.207)*.5,floor,v*(d-.164)*.5,.103,t-.107,.105,C.iron,13)
    g.box(0,t-.197,s*(d/2-.081),w-.217,.116,.089,C.wood,13)
  }
  if(!closed)return
  g.box(0,.129,0,w-.13,t-.213,d-.188,slate,3)
  g.box(0,.033,0,w-.196,.111,d-.291,C.tar,13)
  for(const s of pair){
    const x=w*.229*s
    g.box(x,.192,d/2-.076,w*.435,t-.321,.076,closed,13)
    g.box(x,t-.246,d/2-.027,.25,.049,.062,zinc,13)
  }
}
function ledger(g,x,y,z,seed){
  for(let j=0;j<3;j++){
    const f=g.local(x+.034*j,z-.029*j,Math.sin(seed+j*7)*.17)
    const h=y+.016*j+.016
    flat(f,0,0,.244,.299,tint(C.cream,.76+.074*j),h,13)
    if(j===2){
      for(let i=0;i<5;i++)flat(f,-.022,.038*i-.103,.159,.015,slate,h+.016)
      flat(f,.029,.098,.125,.032,C.clay,h+.016)
    }
  }
}

function mattress(g,y,w,d,cloth){
  g.box(0,y,0,w,.114,d,C.wood,13)
  g.box(0,y+.114,0,w-.089,.212,d-.071,C.chalk,13)
  g.box(w*.14,y+.316,0,w*.668,.079,d-.034,cloth,13)
  g.box(-w*.119,y+.389,0,w*.157,.051,d+.019,tint(cloth,1.287),13)
  g.local(-w*.337,.069,.076).box(0,y+.316,0,.422,.149,d*.667,C.cream,13)
  // One corner of the top blanket has slid off the mattress.
  g.box(w*.227,y+.014,d*.488,w*.392,.369,.042,cloth,13)
  g.box(w*.227,y+.062,d*.511,w*.393,.053,.031,cream,13)
}
function home(g,name,paint,seed){
  const {w,d,height:t}=fixture(name)
  const cloth=seed%2?paint:oxide
  if(['bed','berth','cot'].includes(name)){
    const bunks=name==='berth',crib=name==='cot'
    const h=bunks?2.087:crib?1.038:.849
    for(const s of pair)for(const k of pair)g.box((w-.089)*s/2,floor,(d-.087)*k/2,.085,h-floor,.084,C.wood,13)
    mattress(g,.316,w-.073,d-.066,cloth)
    if(bunks){
      mattress(g,1.49,w-.073,d-.066,brine)
      g.box(0,1.983,-d*.448,w,.086,.076,slate,13)
      for(const u of [.456,.924])g.box(u,floor,d*.487,.065,1.88,.059,zinc,13)
      for(let j=0;j<5;j++)g.box(.69,.316+j*.324,d*.487,.512,.069,.061,zinc,13)
    }else if(crib){
      g.box(0,.967,-d*.454,w,.071,.064,C.wood)
      for(let j=-5;j<=5;j++)g.box(j*.133,.436,-d*.456,.046,.574,.045,ochre)
      g.prop('stitched-rabbit',-.294,.718,0,.785,.319)
    }else g.prop('hymnal',.473,.711,.118,.854,.311)
    return
  }
  if(name==='couch'){
    g.prop('sofa',0,floor,0)
    g.box(.461,.578,-.386,.55,.333,.169,cloth,13)
    g.box(.461,.911,-.346,.55,.036,.214,cloth)
    for(const u of [.274,.378])g.box(u,.584,-.29,.033,.342,.031,cream)
    return
  }
  if(name==='armchair'){
    g.box(0,floor,0,w-.115,.378,d-.105,C.wood,13)
    g.box(0,.408,0,w-.119,.103,d-.07,cloth,13)
    g.box(0,.427,-d*.39,w-.033,.478,.178,cloth,13)
    for(const s of pair)g.box(s*(w-.157)*.5,.266,0,.157,.424,d-.036,cloth,13)
    return
  }
  if(name==='stool'){
    for(const s of pair)for(const k of pair)g.box(s*.157,floor,k*.157,.043,.48,.053,slate)
    g.pipe([0,.483,0],[0,t,0],.235,C.wood,13,9,.235,true)
    return
  }
  if(name==='tea'){
    table(g,w,d,t,C.wood)
    g.prop(seed%2?'ashtray':'vhs',.292,t,-.061)
    g.prop('returned-mail',-.174,t,.036,.982,.285)
    mug(g,-.453,t,-.167,cloth)
    return
  }
  if(name==='supper'){
    const y=.791
    table(g,1.47,1.045,y,C.wood)
    for(const s of pair){
      const x=s*.346
      g.pipe([x,y,0],[x,y+.046,0],.12,C.cream,13,10,.162,true)
      g.pipe([x,y+.046,0],[x,y+.073,0],.096,C.wood,13,10,.092,true)
      flat(g,x,y*.25,.261,.047,zinc,y+.028)
      mug(g,x,-.003+y,-.279,s===1?C.cream:cloth)
      g.prop('canteen-chair',s*.939,floor,s>0?.418:-.371,.945,s>0?-1.671:1.359)
    }
    g.prop('ration-tin',0,y,.133,.899,.22)
    return
  }
  if(name==='range'){
    table(g,w,d,t,C.chalk,brine)
    flat(g,-.606,0,.898,.584,slate,t+.017)
    for(const s of pair)for(const k of pair)
      g.pipe([-.606+s*.211,t+.019,.147*k],[-.606+s*.211,t+.043,.147*k],.122,C.ink,13,9,.124,true)
    g.prop('kettle',-.812,t+.043,.141,.981,-.223)
    flat(g,.551,0,.746,.573,zinc,t+.018)
    flat(g,.551,0,.667,.496,C.iron,t+.035)
    g.pipe([.55,t,-.312],[.55,t+.279,-.312],.027,slate,13,6)
    g.pipe([.55,t+.279,-.344],[.55,t+.279,-.083],.027,slate,13,6)
    g.box(.68,.367,.379,.243,.471,.064,ochre,13)
    g.box(.68,.412,.411,.246,.046,.03,C.cream)
    mug(g,.973,t,.219,oxide)
    return
  }
  if(name==='screens'){
    table(g,w,d,.669,C.wood,paint)
    g.prop('television',-.383,.669,0,1,.109)
    g.prop('cassette-deck',.461,.669,.01)
    g.prop('vhs',.507,.855,.04,1,-.153)
    return
  }
  if(name==='washers'){
    for(const sign of pair){
      const x=sign*.462
      g.box(x,floor,0,.91,1.134,.784,C.chalk,13)
      g.box(x,.899,.389,.89,.249,.05,slate,13)
      panel(g,x-.24,.978,.421,.238,.067,sign===1?C.mint:C.glass,sign===1?1:13)
      for(let i=0;i<2;i++)dial(g,x+.139+i*.152,1.021,.421,.055,zinc)
      dial(g,x,.517,.401,.344,C.ink)
      hoop(g,x,.517,.421,.333,.062,zinc)
      dial(g,x,.517,.443,.242,sign<0?C.glass:brine,59)
    }
    g.box(.456,1.162,0,.41,.067,.576,cloth,13)
    return
  }
  if(name==='linen'||name==='basket'){
    const base=name==='linen'?.873:floor
    if(name==='linen')table(g,w,d,base,C.wood)
    for(const s of pair){
      if(name==='basket'&&s===1)continue
      const x=name==='linen'?s*.445:0
      for(let i=0;i<3;i++){
        const h=name==='linen'?.071:.133
        g.local(x,.026,i*.052-.071).box(0,base+i*h,0,.697,h,.51,i%2?cloth:C.chalk,13)
      }
    }
    if(name==='basket'){
      for(const s of pair){
        g.box(0,floor,.307*s,.867,.461,.048,ochre,13)
        g.box(.409*s,floor,0,.058,.469,.567,ochre,13)
      }
      for(let j=0;j<3;j++)g.box(0,.115+.113*j,.334,.774,.041,.032,C.wood)
    }
    return
  }
  throw Error('Undrawn home fitting '+name)
}

function rack(g,name,trim,seed){
  const {w,d,height:t}=fixture(name)
  const books=name==='books',tapes=name==='tapes',pharmacy=name==='pharmacy'
  const board=books?C.wood:slate,N=books?5:tapes?6:4
  g.box(0,floor,-d*.426,w,t-floor,.092,C.tar,13)
  for(const sign of pair)g.box(sign*(w-.073)*.5,floor,0,.073,t-floor,d,board,13)
  for(let j=0;j<=N;j++){
    const y=.141+(t-.15)*j/N
    g.box(0,y-.072,0,w,.072,d,board,13)
    if(j===N)continue
    if(books||tapes){
      const n=tapes?15:11
      for(let k=0;k<n;k++){
        if((seed+k*7+j*11)%8===2)continue
        const x=(w-.22)*((k+.5)/n-.5),h=(t-.157)/N-.097-(tapes?0:(k+j)%3*.042)
        const z=.055+((seed+j+k)%5)*.011
        const c=tapes?C.ink:[C.wood,oxide,brine,slate,C.clay][(k*3+seed+j)%5]
        g.box(x,y,z,(w-.22)/n-.018,h,.263,c,13)
        panel(g,x,y+h*.21,z+.144,.075,.053,tapes&&(k+j*2)%4===2?red:C.chalk,13)
      }
    }else for(let k=0;k<6;k++){
      if((seed+j*3+k*7)%5===1)continue
      const x=(w-.236)*((k+.5)/6-.5),h=.233+(k+j)%3*.036
      const c=pharmacy?C.cream:(k+j)%2?oxide:brine
      g.box(x,y,.052,.191,h,.214,c,13)
      panel(g,x,y+.073,.174,.153,.079,pharmacy?(k%2?red:brine):cream,13)
      if(!pharmacy||k%2)g.box(x,y+h,.052,.131,.063,.158,zinc,13)
    }
  }
  if(pharmacy){
    panel(g,0,t+.071,-.059,.466,.131,red,13)
    panel(g,0,t-.086,-.043,.131,.453,red,13)
    g.box(0,t-.127,-.139,.562,.557,.107,cream,13)
  }
}
function shopfront(g,name,trim,seed,address){
  const {w,d,height:t}=fixture(name)
  if(['books','tapes','oilrack','pharmacy'].includes(name))return rack(g,name,trim,seed)
  if(name==='cabinets'){
    for(const s of pair){
      const x=.439*s,c=s===1?oxide:brine
      g.box(x,floor,0,.827,1.005,.837,C.ink,13)
      g.box(x,.864,.224,.835,.14,.554,c,13)
      g.box(x,1.004,-.18,.819,1.046,.625,c,13)
      panel(g,x,1.11,.144,.68,.635,C.ink)
      panel(g,x,1.163,.166,.565,.531,C.glass,59)
      g.box(x,1.812,.016,.86,.222,.534,C.tar,13)
      panel(g,x,1.856,.301,.711,.117,s<0?C.rose:C.chalk,s<0?1:0)
      if(s<0){
        for(const sign of pair)panel(g,x+sign*.227,1.336+sign*.038,.194,.031,.13,C.mint,1)
        for(let j=0;j<5;j++)panel(g,x,1.191+j*.104,.194,.024,.051,cream,1)
        panel(g,x+.093,1.433,.196,.051,.051,C.rose,1)
      }
      g.pipe([x-.163,1.014,.347],[x-.163,1.153,.347],.026,zinc,13,6)
      g.box(x-.163,1.13,.347,.097,.081,.091,red,13)
      for(let k=0;k<3;k++)g.box(x+.097+k*.074,1.004,.322+.04*(k%2),.059,.034,.066,k?ochre:red)
      g.box(x,.489,.429,.141,.192,.052,zinc)
      panel(g,x,.617,.472,.096,.032,C.tar)
    }
    return
  }
  if(name==='files'){
    for(let k=-1;k<=1;k++){
      const x=.613*k
      g.box(x,floor,-.091,.606,1.397,.487,slate,13)
      for(let j=0;j<4;j++){
        const z=j===2&&!k?.156:.09,y=.099+j*.331
        g.box(x,y,z,.542,.296,.263,j===2?trim:zinc,13)
        panel(g,x,y+.121,z+.147,.228,.081,C.chalk)
        g.box(x,y+.068,z+.168,.189,.046,.076,C.tar,13)
      }
    }
    ledger(g,-.521,1.429,.021,seed)
    return
  }
  if(name==='writing'){
    g.prop('desk',0,floor,-.409)
    g.prop('folding-chair',.226,floor,.466,1,PI-.349)
    if(address==='S-035'){
      g.prop('candles',-.496,.812,-.61)
      g.prop('hymnal',-.428,.812,-.251,1.188,.174)
      g.prop('returned-mail',.221,.812,-.604)
    }else if(address==='S-074'){
      g.prop('till',-.496,.812,-.469,.956,-.059)
      for(let j=0;j<3;j++)g.prop('receipt-roll',-.061+.108*j,.812,-.562)
    }else{
      const tool=['radio','returned-mail','desk-fan','rotary-phone'][seed%4]
      g.prop(tool,-.516,.812,-.473,1,-.19)
    }
    ledger(g,.124,.812,-.293,seed)
    mug(g,.571,.812,-.575,trim)
    return
  }
  if(name==='post'){
    g.box(0,floor,-.203,w,t-.039,.127,C.iron,13)
    for(let j=0;j<2;j++)g.prop('letterboxes',0,.134+.907*j,-.161,.892)
    g.prop('returned-mail',-.456,floor,.147,1,.145)
    return
  }
  if(name==='sorter'||name==='concierge'){
    const concierge=name==='concierge'
    table(g,w,d,.863,C.wood,trim)
    g.box(0,.849,-.329,w,t-.856,.161,C.ink,13)
    const rows=concierge?3:4,cols=concierge?6:5
    for(let i=0;i<rows;i++)for(let j=0;j<cols;j++){
      const pitch=(w-.112)/cols,h=(t-.981)/rows
      const x=(j+.5-cols/2)*pitch,y=.955+h*i
      g.box(x,y,-.221,pitch-.024,h-.032,.119,concierge?C.wood:slate,13)
      if(concierge){
        panel(g,x,y+.197,-.148,.131,.057,C.cream)
        if((j+i*3+seed)%4===2){
          hoop(g,x,y+.151,-.124,.046,.015,zinc,8)
          g.box(x,y+.041,-.113,.063,.079,.034,ochre,13)
        }
      }else if((i+j*3+seed)%3===0){
        g.box(x,y,-.111,pitch*.717,.092,.221,C.chalk,13)
        panel(g,x,y+.042,.021,.173,.032,red)
      }
    }
    if(concierge)g.prop('rotary-phone',-.629,.863,.104,1,-.186)
    else g.prop('returned-mail',-.623,.863,.175,.928,.171)
    ledger(g,.217,.863,.211,seed)
    return
  }
  if(name==='luggage'){
    table(g,w,d,.451,C.wood)
    g.prop('suitcase',-.457,.451,0,1,.112)
    g.prop('suitcase',.337,.451,.062,.783,-.267)
    return
  }
  throw Error('Undrawn shop fitting '+name)
}

function food(g,name,trim,seed){
  const {w,d,height:t}=fixture(name)
  if(name==='icebox'){
    table(g,w,d,.928,zinc,brine)
    for(const s of pair){
      const x=s*.581
      g.box(x,.926,0,1.139,.091,d-.078,C.chalk,13)
      for(let j=0;j<4;j++)g.box(x,.313+j*.107,.519,.643,.046,.074,slate,13)
      g.box(x,1.022,.358,.282,.065,.068,slate,13)
    }
    g.prop('market-scale',-.599,1.019,-.073,.844)
    panel(g,.501,.762,.568,.291,.061,C.mint,1)
    return
  }
  if(name==='catch'){
    table(g,w,d,.806,zinc,trim)
    for(const s of pair){
      g.box(0,.796,s*.468,w,.193,.098,C.chalk,13)
      g.box(s*(w-.071)*.5,.796,0,.071,.193,d-.077,C.chalk,13)
    }
    // Ice chips under the catch, offset tails and brass scale at the end.
    g.box(0,.821,0,w-.172,.099,d-.173,ocean,13)
    for(let j=0;j<23;j++){
      const x=Math.cos(j*14)*.987,z=Math.sin(j*17)*.395
      g.local(x,z,j*.725).box(0,.899,0,.156,.054,.079,zinc,13)
    }
    for(let j=0;j<5;j++){
      const f=g.local(-.889+j*.323,0,j%2?.243:PI-.126)
      f.pipe([0,.969,-.324],[0,.969,.071],.038,brine,13,7,.121)
      f.pipe([0,.969,.071],[0,.969,.307],.121,zinc,13,7,.037,true)
      f.pipe([0,.969,-.324],[0,.969,-.388],.034,slate,13,5,.101,true)
    }
    g.prop('market-scale',.787,.924,0,.819)
    drips(g,.576,.962,.541,.68,4,oxide)
    return
  }
  if(name==='baskets'||name==='shelfcart'){
    const cart=name==='shelfcart'
    for(let j=0;j<(cart?3:2);j++){
      const y=.082+j*.432
      g.box(0,y,0,w,.069,d,cart?slate:C.wood,13)
      for(const sign of pair){
        g.box(sign*(w-.066)*.5,y+.062,0,.064,.301,d-.03,cart?trim:ochre,13)
        for(let i=0;i<2;i++)g.box(0,y+.101+.156*i,sign*(d-.061)*.5,w,.102,.056,cart?zinc:ochre,13)
      }
    }
    for(const s of pair)for(const v of pair)g.box(s*(w*.5-.093),floor,v*(d*.5-.104),.098,t-.039,.097,slate,13)
    return
  }
  if(name==='produce'){
    table(g,w,d,.631,C.wood)
    for(let j=0;j<2;j++){
      const y=.631+j*.214,z=.233-j*.455
      g.box(0,.607,z,w-.034,y-.536,.447,C.wood,13)
      for(let k=0;k<8;k++){
        const x=(k-3.5)*.193,h=y+.146+.059*Math.sin(seed+k)
        g.pipe([x,y+.061,z],[x,h,z],.094,j?ochre:k%3?C.leaf:oxide,13,6,.084,true)
      }
      g.box(0,y+.046,z+.176,w-.031,.125,.053,ochre,13)
      g.box(-.347,y+.081,z+.218,.216,.116,.039,C.cream)
    }
    return
  }
  if(name==='milk'){
    g.box(0,floor,0,w,.079,d,C.wood,13)
    for(let i=-1;i<=1;i++){
      const x=.691*i
      g.pipe([x,.109,0],[x,.767,0],.298,zinc,13,11,.308,true)
      g.pipe([x,.766,0],[x,.897,0],.308,zinc,13,11,.169)
      g.pipe([x,.893,0],[x,.957,0],.168,zinc,13,11,.179,true)
      g.pipe([x,.953,0],[x,1.003,0],.206,brine,13,11,.206,true)
      g.pipe([x,.412,0],[x,.547,0],.314,i?slate:brine,13,11)
      g.box(x,1.003,0,.137,.06,.043,zinc,13)
    }
    return
  }
  if(name==='grain'){
    g.box(0,floor,0,w,.433,d,C.wood,13)
    for(const s of pair){
      g.box(s*(w-.119)/2,.414,0,.119,1.298,d,slate,13)
      g.box(0,.413,s*.535,w,1.153,.101,C.wood,13)
      for(let j=0;j<3;j++)g.box(0,.542+.43*j,s*.589,w,.057,.023,zinc,13)
    }
    g.pipe([0,1.369,0],[0,1.603,0],.564,ochre,13,9,.272,true)
    g.box(0,.361,.576,.546,.521,.062,slate,13)
    panel(g,0,.398,.624,.403,.285,C.tar,13)
    return
  }
  throw Error('Undrawn produce fitting '+name)
}

function marine(g,name,seed){
  const {w,d,height:t}=fixture(name)
  if(name==='rigging'){
    for(const s of pair){
      g.box(s*1.206,floor,0,.134,2.311,.126,C.wood,13)
      g.box(s*1.206,floor,0,.172,.119,.796,C.wood,13)
    }
    g.box(0,2.207,0,w,.15,.144,C.wood,13)
    const at=(x,i)=>[x,2.233-i*.242-.311*(1-x*x/1.447),.05+.092*Math.sin(i*.611)]
    for(let i=0;i<6;++i)for(let j=-5;j<5;++j)for(const s of pair){
      const k=(s-1)*.5
      g.pipe(at((j-k)*.225,i),at((j+k+1)*.225,i+1),.0185,j%3?brine:C.iron,13,4)
    }
    for(let i=-4;i<=4;i+=2){
      const [x,y,z]=at(i*.225,0)
      g.pipe([x,y-.102,z],[x,y+.126,z],.076,(i+seed)%4?oxide:ochre,13,7,.091,true)
    }
    for(let k=0;k<4;k++)hoop(g,.499,.426,.136+.062*k,.341-k*.008,.041,ochre,11)
    return
  }
  if(name==='kiln'){
    g.box(0,floor,0,w,.318,d,slate,13)
    g.box(0,.346,-.042,w-.103,2.199,d-.113,C.clay,58)
    g.box(0,2.517,0,w,.238,d,slate,13)
    for(const sign of pair){
      const x=sign*.427
      g.box(x,.592,.551,.753,1.579,.108,C.tar,13)
      g.box(x,.701,.602,.637,.843,.046,oxide,13)
      for(let j=0;j<4;j++)panel(g,x,1.669+j*.098,.621,.544,.051,j===1?C.gold:C.iron,j===1?1:13)
      g.box(x+sign*.188,.991,.64,.056,.307,.044,zinc,13)
      gauge(g,x,2.359,.591,.124,seed)
    }
    g.pipe([0,2.756,0],[0,t,0],.237,C.tar,13,8)
  }
}

function workshop(g,name,seed){
  const {w,d,height:t}=fixture(name)
  if(name==='firewood'){
    for(let j=0;j<5;j++){
      const n=8-j%2
      for(let i=0;i<n;i++){
        const x=(i+.5-n*.5)*.301,y=.187+j*.266,z=.492+.068*Math.sin(i*4+j)
        g.pipe([x,y,-.48],[x,y,z],.151,C.wood,13,7,.146,true)
        dial(g,x,y,z+.011,.107,(i+j)%2?ochre:dust,13,6)
      }
    }
    for(const s of pair)g.box(1.206*s,floor,0,.086,1.283,.111,slate,13)
    return
  }
  if(name==='planks'){
    for(const s of pair)g.box(.959*s,floor,0,.193,.201,d-.018,C.wood,13)
    for(let i=0;i<7;i++)for(let k=-1;k<=1;k++){
      const x=.042*Math.cos(i+k)
      g.box(x,.231+i*.144,.341*k,w-.131,.132,.331,(i+k)%3?C.wood:ochre,13)
    }
    for(const s of pair){
      const x=.741*s
      g.box(x,1.231,0,.064,.021,d-.022,C.ink,13)
      for(const k of pair)g.box(x,.183,.517*k,.064,1.052,.025,C.ink,13)
    }
    return
  }
  if(name==='sawbench'){
    table(g,w,d,.894,zinc,brine)
    for(let s of pair)g.box(s*.821,.891,-.479,.993,.178,.079,oxide,13)
    g.box(-.297,.894,-.198,2.121,.134,.347,C.wood,13)
    g.pipe([.287,.971,.023],[.287,.971,.074],.491,slate,13,21,.491,true)
    for(let j=0;j<15;j++){
      const at=(k,r)=>[.287+Math.cos(k*PI/15)*r,.971+Math.sin(k*PI/15)*r,.068]
      g.rect(at(j,.442),at(j+.51,.441),at(j+.965,.545),at(j+.45,.513),j%3?zinc:cream,13,[0,0,1])
    }
    g.pipe([.287,.973,.068],[.287,.973,.199],.113,oxide,13,8,.107,true)
    g.box(.592,.903,.338,1.329,.085,.162,C.wood,13)
    return
  }
  if(name==='weldbay'){
    g.prop('welding-curtain',0,floor,-.511)
    g.prop('welder',-.483,floor,.128)
    g.prop('gas-bottle',.643,floor,.153)
    g.prop('welding-mask',.176,floor,.305,.864,.658)
    cord(g,[[-.417,.328],[-.277,.551],[.057,.587],[.299,.478],[.423,.199]])
    return
  }
  if(name==='pumphouse'){
    g.box(0,floor,0,w,.257,d,slate,13)
    g.prop('water-pump',-.128,.289,.071,1.069)
    g.pipe([.619,.237,-.297],[.619,1.843,-.297],.141,C.rust,13,8)
    g.pipe([-.197,1.811,-.297],[.771,1.811,-.297],.153,C.rust,13,8,.153,true)
    for(const s of pair)g.pipe([.619,1.268+.299*s,-.297],[.619,1.359+.299*s,-.297],.194,zinc,13,9)
    gauge(g,.619,1.546,-.084,.217,seed)
    return
  }
  if(name==='mainsboard'){
    g.box(0,floor,-.196,w,t-.093,.339,slate,56)
    for(const s of pair){
      g.prop('fuse-box',s*.484,1.259,.152,.961)
      for(let j=0;j<3;j++){
        const x=s*(.281+j*.213)
        g.pipe([x,floor,.126],[x,1.363,.126],.055,j?zinc:oxide,13,6)
      }
    }
    g.box(0,2.311,-.109,w,.147,.531,C.tar,13)
    panel(g,0,2.341,.175,.819,.078,C.mint,1)
    return
  }
  if(name==='press'){
    table(g,w,d,.871,slate,oxide)
    for(const s of pair){
      g.box(s*.833,.859,-.114,.124,.849,.651,zinc,13)
      for(const y of [1.136,1.513])g.pipe([-.818,y,-.068],[.818,y,-.068],.18,y>1.3?C.tar:oxide,13,13)
    }
    g.box(0,1.71,-.107,1.852,.079,.73,oxide,13)
    g.box(0,.891,.216,.85,.129,.466,cream,13)
    for(let j=0;j<6;j++)flat(g,-.121,.156+j*.044,.473,.016,C.ink,1.036)
    g.prop('receipt-roll',.632,.872,.34,1.129,-.13)
    return
  }
  throw Error('Undrawn workshop fitting '+name)
}
// Use the prop kit's actual deck heights. A few missing parcels or bare
// hooks break up the stock without leaving an entire workplace empty.
function dress(g,name,seed,role){
  if(name==='warehouse-rack'){
    const cold=role==='cold'
    for(const [j,[,y]] of surfaces[name].entries())for(let k=-1;k<=1;k++){
      if((seed+k+2*j)%5===1)continue
      const f=g.local(k*.686,.013,(seed+k+j)%3===0?.061:0)
      stack(f,0,floor+y,0,.612,.566,.319+.052*((seed+j+k+3)%3),cold?cream:k?C.wood:slate,cold?brine:oxide)
    }
  }
  if(name==='shop-shelves'){
    for(const [j,[,y]] of surfaces[name].entries())for(let k=-2;k<=2;k++){
      if((seed+7*k+j)%5===2)continue
      const x=.256*k,h=.237+.057*((j+k+3)%3)
      g.box(x,y+floor,.035,.204,h,.298,[cream,oxide,brine,ochre][(j+seed+4)%4],13)
      panel(g,x,y+.121,.201,.167,.086,k===1?oxide:C.chalk)
    }
  }
  if(name==='workbench'){
    g.prop(seed%2?'toolbox':'welding-mask',-.547,.951,.068,.814,-.137)
    ledger(g,.245,.951,.124,seed)
  }
  if(name==='changing-bench'){
    const x=(seed%3-1)*.384
    g.box(x,.702,.016,.332,.779,.085,seed%2?oxide:ochre,13)
    g.box(x,1.189,.057,.454,.244,.067,C.wood,13)
    g.box(x,.848,.061,.315,.073,.041,C.chalk,13)
    g.prop('returned-mail',-.591,.491,.074,.927,.113)
  }
  if(name==='hand-truck'&&seed%3){
    for(let i=0;i<2;i++)g.prop('carton',0,.112+i*.303,.121,.645,.034)
  }
  if(name==='cupboard'){
    if(seed%2)g.prop('radio',-.277,1.511,0,.887,-.111)
    else ledger(g,-.356,1.511,.013,seed)
    mug(g,.311,1.511,.082,oxide)
  }
}
function furnish(g,shop,name,seed){
  const {x,z,w,d,height:t,reach}=fixture(name)
  const {desk,trim}=tenants[shop.role]
  const warm=seed%2?C.wood:ochre
  if(reach){
    table(g,w,d,t,shop.industrial?zinc:warm,trim)
    // Keep the complete right half clear even when an oblique building
    // has a world-aligned searchable case on the counter.
    g.prop(desk,-w*.294,t,-.06,.87,.094)
    if(w>2.5)ledger(g,-.359,t,.22,seed)
    return
  }
  if(!sizes[name]){
    g.prop(name,x,floor,z)
    dress(g,name,seed,shop.role)
    if(name==='altar'){
      g.prop('candles',-.987,1.047,0)
      g.prop('candles',.987,1.047,0,.761)
      g.prop('hymnal',.214,1.047,.074,1,.11)
    }
    if(name==='pew'&&seed%3)g.prop('hymnal',seed%2?.841:-1.124,.508,.094,1,seed*.43)
    return
  }
  if(name==='bench'){seats(g,w,.481);return}
  if(name==='ward'){cot(g,2.187);return}
  if(name==='tapeBank'){tapeBank(g,0,-.062,w,t);return}
  if(['bed','berth','cot','couch','armchair','stool','tea','supper','range','screens',
      'washers','linen','basket'].includes(name))return home(g,name,trim,seed)
  if(['books','tapes','oilrack','pharmacy','files','writing','post','sorter','concierge',
      'luggage','cabinets'].includes(name))return shopfront(g,name,trim,seed,shop.h.id)
  if(['icebox','catch','baskets','shelfcart','produce','milk','grain'].includes(name))return food(g,name,trim,seed)
  if(['kiln','rigging'].includes(name))return marine(g,name,seed)
  if(name==='stack'){
    stack(g,-.517,floor,0,1.002,d-.06,.642,C.clay)
    stack(g,-.517,.673,0,.916,.929,.604,C.wood)
    stack(g,.524,floor,.015,.941,d-.105,.754,slate)
    return
  }
  if(name==='sacks'){
    for(const sign of pair)sacks(g,sign*.59,floor,0,1.118,.969,sign===1?2:3,C.wood)
    return
  }
  if(name==='drums'){
    for(let j=-1;j<=1;j++){
      const x=.752*j,r=.344,h=j===1?.846:.958
      g.pipe([x,floor,0],[x,h,0],r,j===0?oxide:slate,13,9,r,true)
      for(const y of [.213,.651])g.pipe([x,y,0],[x,y+.054,0],r+.016,C.tar,13,9)
      g.pipe([x+.165,h,0],[x+.165,h+.054,0],.062,zinc,13,6,.062,true)
    }
    return
  }
  if(name==='trolley'){
    g.box(0,.13,0,w,.129,d,slate,13)
    for(const s of pair){
      for(const v of pair)g.box(s*w*.36,floor,v*d*.38,.143,.123,.079,C.tar)
      g.box(.862,.231,s*.391,.061,.876,.068,zinc,13)
    }
    g.box(.862,1.054,0,.069,.068,.864,oxide,13)
    stack(g,-.432,.259,0,.828,.859,.547,C.wood)
    stack(g,-.432,.806,0,.817,.83,.524,slate)
    g.prop('carton',.395,.259,0,1.23,.08)
    return
  }
  const prop={tillstand:shop.loot&&desk==='till'?'shopping-basket':'till',fanbench:'desk-fan',register:'terminal',kettlebench:'kettle',weigh:'market-scale',
              motorstand:'motor',receiver:'sentry-radio',dispatch:'sentry-radio'}[name]
  if(prop){
    const y=['motorstand','receiver'].includes(name)?.819:t
    table(g,w,d,y,name==='motorstand'?zinc:warm,['tillstand','receiver','dispatch'].includes(name)&&trim)
    g.prop(prop,-w*.212,y,0,.932,-.111)
    if(name==='motorstand')g.prop('toolbox',.553,y,.1,.847)
    else if(name==='receiver'){
      g.prop('terminal',.52,y,-.011,.893,.123)
      g.prop('vhs',.133,y,.274,1.3,.237)
    }else if(name==='tillstand')g.prop('receipt-roll',.365,y,.108)
    else if(name==='weigh')g.prop('carton',.518,y,0)
    else {
      ledger(g,w*.125,y,.059,seed)
      mug(g,w*.365,y,-.117,trim)
    }
    return
  }
  workshop(g,name,seed)
}
module.exports={tenants,fixture,furnish}
