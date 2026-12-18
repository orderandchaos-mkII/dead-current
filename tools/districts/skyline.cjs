'use strict'
const {C,tint}=require('./mesh.cjs')
const {panel,hoop,dial,pair,PI}=require('./room-kit.cjs')
const {letter}=require('./shop-signs.cjs')

// Existing flat roofs only. The three groups overlook Seals Yard, the
// Exchange and the station. Floors above the lift plant, side, circuit,
// and the illuminated device on the building's long elevation.
const roofs={
  'K-032':[5,-1,0,'lens'],'K-033':[7,1,1,'tape'],
  'K-034':[3,1,2],'K-036':[6,-1,1],'K-037':[3,1,0,'clock'],

  'K-092':[3,1,2],'K-093':[6,-1,1],'K-094':[4,-1,0],
  'K-096':[3,-1,1],'K-097':[5,1,0,'clock'],'K-098':[7,-1,2],
  'K-101':[4,-1,0],'K-102':[2,1,2],'K-104':[5,-1,1],
  'K-E37':[4,1,0],'K-E40':[6,1,0,'tape'],'K-E43':[4,-1,1,'lens'],

  'K-118':[3,-1,2],'K-119':[4,1,1],'K-120':[3,-1,0],
  'K-121':[6,1,2,'clock'],'K-125':[5,1,0],'K-E47':[3,1,1],'K-E49':[6,-1,2]
}
const tenants={
  'K-032':'PHOTO','K-033':'STEREO','K-036':'RADIO','K-037':'TIME',
  'K-097':'GALA','K-102':'FM','K-104':'VOLT','K-E37':'TV',
  'K-E40':'HIFI','K-E43':'FLASH','K-121':'NOVA','K-125':'LAB'
}
const glass=[.051,.083,.151],enamel=[.16,.185,.271],steel=[.233,.287,.389]
const rose=[1,.111,.401],cyan=[.169,.849,1],warm=[1,.607,.282]
const circuits=[
  {light:cyan,other:rose,wall:[.136,.169,.277]},
  {light:rose,other:cyan,wall:[.203,.117,.199]},
  {light:[.326,.99,.804],other:warm,wall:[.144,.20,.234]}
]
function acrylic(g,x,y,z,w,h,colour){
  const a=x-w/2,b=x+w/2
  g.rect([a,y+h,z],[b,y+h,z],[b,y,z],[a,y,z],colour,75,[0,0,1],
    [[0,0],[255,0],[255,255],[0,255]])
}

// Backlit advertising on the lift plant. All colour separations are cut
// from geometry, with a metal enclosure and a distinct layer for the tubes.
function marque(g,type,light,other){
  const dark=C.ink,white=[.79,.88,1]
  g.box(0,.313,.128,6.08,6.12,.24,dark,13)
  acrylic(g,0,.474,.269,5.748,5.79,tint(light,type==='clock'?.19:.78))
  if(type==='clock'){
    hoop(g,0,3.379,.313,2.478,.092,light,40,74)
    for(let i=0;i<12;i++){
      const dx=Math.sin(i*PI/6),dy=Math.cos(i*PI/6)
      g.pipe([dx*1.91,3.379+dy*1.91,.38],[dx*2.26,3.379+dy*2.26,.38],i%3?.047:.083,white,74,4)
    }
    g.pipe([0,3.379,.412],[-1.093,4.222,.412],.124,other,74,4)
    g.pipe([0,3.379,.412],[.861,4.976,.412],.079,white,74,4)
    dial(g,0,3.379,.546,.192,light,74)
    return
  }
  // Three colour process stripes behind an analogue camera or cassette.
  for(let i=0;i<3;i++)panel(g,0,1.12+i*.33,.312,5.736,.27,[white,other,dark][i],74)
  panel(g,0,2.119,.367,4.833,2.931,dark,13)
  if(type==='lens'){
    panel(g,-.157,4.69,.402,1.994,1.045,dark,13)
    panel(g,-1.709,4.116,.437,.868,.468,other,74)
    panel(g,1.865,4.274,.437,.54,.22,white,74)
    for(const [i,colour] of [steel,light,dark,white,glass].entries())
      dial(g,.201,3.48,.46+i*.042,1.714-.204*i,colour,i===1||i===3?74:13,28)
    dial(g,.61,3.812,.709,.218,white,74,10)
  }else{
    panel(g,0,3.054,.417,4.298,1.646,other,74)
    panel(g,0,3.308,.452,3.816,.859,dark,13)
    for(const s of pair){
      hoop(g,s*1.312,3.747,.512,.596,.263,white,20,74)
      panel(g,s*1.865,2.406,.506,.189,.182,steel,13)
    }
    panel(g,0,3.601,.502,.803,.282,light,74)
  }
}

// Suspended slab edges, smoked window strips and intermittent late shifts.
// Group lamps into banks. The unlit gaps carry the scale at street level.
const rise=3.432
function tier(f,w,d,floors,{light,other,wall},seed,sign){
  const h=floors*rise
  f.box(0,-.067,0,w,h+.067,d,wall,55,false)
  f.box(0,h-.204,0,w+.292,.312,d+.292,C.tar,13)
  for(let face=0;face<4;face++){
    const W=face%2?d:w,D=face%2?w:d
    const g=f.local(0,0,face*PI/2).local(0,D*.5)
    const n=Math.max(2,Math.floor((W-.68)/1.64)),stride=(W-.96)/n
    const artwork=sign&&face%2===0
    const offset=(seed%2?1:-1)*(W*.5-3.896)
    for(let j=0;j<floors;j++){
      const y=j*rise
      panel(g,0,y+.722,.037,W-.49,1.918,glass,13)
      g.box(0,y+.516,.036,W-.136,.193,.266,enamel,13)
      for(let i=0;i<n;i++){
        const x=(i+.5-n*.5)*stride
        if(artwork&&Math.abs(x-offset)<3.21+stride*.5)continue
        const state=(Math.floor(i/2)*3+j*47+face*13+seed*11)%17
        const lit=state<4&&((i+j+seed)%5)
        const c=state===0?warm:state===1?other:light
        if(lit)acrylic(g,x,y+.855,.08,stride-.118,1.428,tint(c,.657))
        else panel(g,x,y+.86,.078,stride-.146,1.538,tint(steel,.44+state/62),59)
        if((i+j*3+seed)%7===0)panel(g,x,y+2.327,.127,stride-.161,.14,c,74)
      }
    }
    for(const s of pair)g.box(s*(W/2-.319),.009,.052,.317,h-.256,.304,enamel,13)
    if((seed+face)%3!==0)panel(g,0,h-.519,.117,W-.998,.194,light,74)
    if(artwork)marque(g.local(offset,0),sign,light,other)
  }
  return h
}

function aerial(f,h,seed){
  // Red masthead, insulators, a pair of Yagis and diagonal stays.
  f.pipe([0,0,0],[0,h,0],.147,C.iron,13,6,.064)
  for(let i=0;i<2;i++){
    const g=f.local(0,0,(seed*.792+i*1.184)%PI,h*(.53+i*.238))
    g.box(0,0,0,.082,.086,2.64,steel,13)
    for(let j=-2;j<=2;j++)g.box(0,.056,j*.543,1.298-j*.174,.047,.055,C.smoke,13)
  }
  for(const s of pair)f.pipe([0,h*.517,0],[s*.874,0,s*.851],.036,C.iron,13,4)
  f.box(0,h-.12,0,.323,.212,.323,C.tar,13)
  f.box(0,h+.086,0,.247,.278,.247,rose,74)
}

// Shallow C-band dish on the lower roof. The horn points back toward the
// centre of the bowl. Three struts transfer its load into the rim.
function dish(g){
  const r=1.514,n=16
  const at=(j,t=1)=>{
    const a=2*PI*j/n,v=r*t*Math.sin(a),depth=.483*t*t
    return [r*t*Math.cos(a),1.864+.866*v+.5*depth,-.5*v+.866*depth]
  }
  g.box(0,.023,0,1.547,.296,1.36,C.tar,13)
  for(const s of pair)g.pipe([s*.657,.297,0],[0,1.968,.016],.102,steel,13,5)
  for(let j=0;j<n;j++){
    g.rect(at(j,0),at(j,.54),at(j+1,.54),at(j+1,0),C.iron,13)
    g.rect(at(j,.54),at(j),at(j+1),at(j+1,.54),j%2?steel:C.smoke,13)
    g.pipe(at(j),at(j+1),.036,C.tar,13,4)
  }
  for(let j=0;j<3;j++)g.pipe(at(n*j/3),[0,2.478,1.065],.041,C.ink,13,4)
  g.pipe([0,2.349,.84],[0,2.547,1.183],.124,C.tar,13,6,.096,true)
}

function fascia(g,word,height,light,other){
  const pitch=Math.min(2.526,(height-.94)/word.length)
  const h=pitch*word.length+.976
  g.box(0,.135,.257,2.58,h,.486,C.ink,13)
  acrylic(g,0,.242,.544,2.281,h-.218,tint(other,.248))
  for(let j=0;j<word.length;j++)
    letter(g,word[j],0,.653+pitch*(word.length-j-1),.72,pitch*.735,light)
  for(const x of [-1.16,1.16])panel(g,x,.457,.603,.078,h-.674,other,74)
  for(let i=0;i<3;i++)panel(g,0,h-.751+i*.264,.623,1.717-i*.417,.123,other,74)
}

function tower({deck,w,d,i},word,steps,side,circuit,sign){
  const f=w<d?deck.local(0,0,side*PI/2):deck
  const W=Math.max(w,d)-1.184,D=Math.min(w,d)-1.672
  const colours=circuits[circuit]
  // The first two storeys enclose the old stair head and roof services.
  // Leave the original parapet in place and stay inside the slab edge.
  const podium=tier(f,W,D,2,colours,i,sign)
  const width=W*(W>16?.59:.77),depth=D*.895
  const shift=side*((W-width)*.5-.318)
  const upper=f.local(shift,0,0,podium+.08)
  const height=tier(upper,width,depth,steps,colours,i+11)
  if(W>16){
    const short=W-width-1.027
    const wing=f.local(-side*((W-short)*.5-.265),-.032*D,0,podium+.08)
    const h=tier(wing,short,D*.736,Math.max(1,steps-3),circuits[(circuit+1)%3],i+7)
    dish(wing.local(0,0,-side*.528,h+.071))
  }
  // A service riser follows one end of the taller wing. Narrow returns
  // and broken tubes keep it legible against the fog from either approach.
  const x=side*(width*.5-(word?1.46:.744))
  for(const s of pair){
    const g=upper.local(x,s*depth*.5,s===1?0:PI)
    if(word){
      fascia(g,word,height,colours.light,colours.other)
      continue
    }
    g.box(0,.116,.247,1.309,height+.906,.552,C.ink,13)
    g.box(.464,.308,.534,.148,height+.516,.112,steel,13)
    for(let j=0;j<steps;j++){
      const y=j*rise+.31
      panel(g,-.274,y,.581,.188,2.939,colours.light,74)
      if((j+i)%3===0)for(let k=0;k<4;k++)
        panel(g,.097,y+.377*k,.609,.341,.139,colours.other,74)
    }
  }
  const plant=upper.local(0,0,0,height+.092)
  const cap=1.91+(i%3)*.858
  plant.box(0,-.053,0,width*.723,cap,depth*.729,enamel,56)
  plant.box(0,cap-.143,0,width*.723+.31,.207,depth*.729+.31,C.ink,13)
  for(const s of pair){
    plant.box(0,cap-.57,s*depth*.369,width*.665,.192,.126,colours.other,74)
    plant.box(s*width*.321,cap+.041,0,.211,.196,.211,rose,74)
  }
  const roof=plant.local(0,0,0,cap+.05)
  if(circuit===2){
    const r=Math.min(width*.265,depth*.255),h=3.358
    roof.pipe([0,0,0],[0,h,0],r,C.iron,13,12,r,true)
    for(const y of [.311,2.786])roof.pipe([0,y,0],[0,y+.226,0],r+.063,colours.light,74,12)
    roof.pipe([0,h-.012,0],[0,h+.581,0],r+.046,C.tar,13,12,.064,true)
    roof.box(0,h+.49,0,.244,.29,.244,rose,74)
  }else{
    aerial(roof.local(width*side*.094,0),4.2+(i%4)*1.207,i)
    if(circuit===1){
      const m=roof.local(-width*side*.221,0)
      m.pipe([0,0,0],[0,4.11,0],.181,steel,13,6,.074)
      for(let j=0;j<3;j++)m.box(0,1.276+j*1.287,0,.315,.232,.315,rose,74)
    }
  }
}
function skyline(ctx){
  if(ctx.key!=='K')return
  const start=ctx.mesh.offset()
  for(const [id,spec] of Object.entries(roofs)){
    const roof=ctx.roofs.get(id)
    if(!roof||!['flats','hotel','clinic'].includes(roof.form))
      throw Error('Missing flat roof at '+id)
    roof.tower=true
    // The renderer expands its horizontal frustum with pitch, up to
    // |sin(pitch)|=.65. Allow for elevated windows and the aerial above
    // the last floor, even at a wide aspect ratio near the screen edge.
    const peak=roof.H+(spec[0]+2)*rise+14
    ctx.mesh.begin(0,'Kestrel skyline',Math.ceil(.6*peak-6))
    tower(roof,tenants[id],...spec)
  }
  if(ctx.mesh.offset()-start>300000)throw Error('Kestrel rooftop triangle budget exceeded')
}
module.exports={skyline}
