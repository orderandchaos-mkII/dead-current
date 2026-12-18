// Commercial ribbons in Seals Yard, the station approach and High Street.
// The ironwork is fixed to the building's own street elevation. A blade
// faces both ways along the pavement. The larger boards face across it.
'use strict'
const {C,PI,slate,zinc,tint,pair,dial,hoop}=require('./room-kit.cjs')
const pink=[1,.119,.467],mint=[.18,1,.819],ice=[.29,.681,1],ivory=[1,.87,.617]
const cobalt=[.091,.146,.499],wine=[.396,.054,.211],jade=[.046,.294,.302]
const palette=[[ice,cobalt,mint],[pink,wine,ice],[mint,jade,pink],[ivory,wine,mint]]
// Wording, colour circuit, side of facade, letter pitch, optional product.
// The less populated streets have long unlit stretches between these runs.
const shops={
  'K-021':['PLAY',1,1,1.19],
  'K-023':['IMPORT',0,1,.852],
  'K-027':['STORE',2,1,1.05],
  'K-029':['TEA',1,-1,1.174,'cup'],
  'K-031':['VENN',2,1,1.263,'radio'],
  'K-033':['HOTEL',0,-1,1.476],
  'K-041':['NEWS',3,-1,.924],
  'K-066':['OIL',1,-1,1.21],
  'K-068':['GRILL',3,1,.926],
  'K-070':['MART',2,1,1.15,'can'],
  'K-093':['ROOMS',1,1,1.327],
  'K-097':['CAFE',2,1,1.073],
  'K-101':['HOTEL',0,1,1.442],
  'K-105':['VACANCY',1,-1,1.344],
  'K-109':['ARCADE',1,1,1.168],
  'K-110':['BAGS',0,1,.791],
  'K-111':['BOOKS',3,-1,1.06,'tape'],
  'K-112':['VIDEO',2,1,1.17],
  'K-114':['BUFFET',1,1,1.099,'cup'],
  'K-115':['KIOSK',0,-1,.914],
  'K-117':['TIME',3,1,.834],
  'K-120':['MED',2,1,1.203],
  'K-E05':['CAFE',0,1,1.176],
  'K-E07':['PLAY',1,-1,1.212],
  'K-E33':['CLUB',1,-1,1.25,'can'],
  'K-E39':['PRINT',2,1,1.031],
  'K-E42':['VINYL',1,1,1.062,'disc'],
  'K-E44':['STORE',2,-1,.88],
  'K-E48':['MED',0,1,1.054],
  'S-041':['TEA',3,-1,.869],
  'S-070':['KIOSK',0,1,.831],
  'S-087':['HOTEL',1,1,1.328],
  'S-093':['CAFE',0,1,.948],
  'S-094':['POST',3,-1,.992],
  'S-096':['ROOMS',2,1,1.117],
  'S-101':['FISH',2,-1,.92],
  'S-104':['MART',1,1,.957,'can'],
  'S-E39':['SUPPLY',0,-1,.855,'radio']
}

// Camera offsets along the street, looking diagonally at both faces.
const views={
  'K-021':-7,'K-023':17,'K-027':-5,'K-029':1,'K-033':-19,'K-041':-13,
  'K-066':5,'K-068':9,'K-070':-3,'K-093':-5,'K-097':13,'K-101':17,
  'K-105':-3,'K-109':-6,'K-110':-5,'K-111':-3,'K-112':13,'K-114':19,
  'K-115':5,'K-117':11,'K-120':1,'K-E05':-5,'K-E07':-17,'K-E33':-1,
  'K-E39':15,'K-E42':15,'K-E44':5,'K-E48':-6,'S-041':-15,'S-070':-5,
  'S-087':13,'S-093':-7,'S-094':-3,'S-096':-5,'S-101':5,'S-104':15,'S-E39':-15
}

// Bent neon. Each pair of digits gives a point on a 4 by 6 bending jig,
// starting at the top left. A space starts a separate length of glass.
const paths={
  A:'060210304246 0444',B:'06003041423303 3344453606',C:'401001051646',
  D:'06002041452606',E:'40000646 0333',F:'400006 0333',
  G:'401001051636454323',H:'0006 4046 0343',I:'0040 2026 0646',
  J:'004045361605',K:'0006 400346',L:'000646',M:'0600234046',
  N:'06004640',O:'011030414536160501',P:'06003041423303',
  Q:'011030414536160501 2346',R:'06003041423303 2346',S:'40100102133344453606',
  T:'0040 2026',U:'000516364540',V:'002640',W:'0006234640',
  X:'0046 4006',Y:'002340 2326',Z:'00400646',
  0:'011030414536160501 1432',1:'022026 0646',2:'01103041420646',
  3:'00402334453606',4:'030443 3036',5:'4000033344453606',
  6:'40100105163645443303',7:'004016',8:'011030414233444536160504130201 1333',
  9:'062645411001021343'
}
function letter(g,ch,x,y,z,h,c){
  const point=(a,b)=>[x+(a-2)*h*.172,y+h*(1-b/6),z]
  for(const line of paths[ch].split(' ')){
    for(let j=2;j<line.length;j+=2){
      const p=point(line[j-2],line[j-1]),q=point(line[j],line[j+1])
      g.pipe(p,q,h*.065,c,74,5)
    }
  }
}
function word(g,str,x,y,z,size,c){
  for(let j=0;j<str.length;j++)if(str[j]!==' ')
    letter(g,str[j],x+size*(j-(str.length-1)/2),y,z,size,c)
}
function print(g,x,y,z,w,h,c){
  const l=x-w*.5,r=x+w*.5
  g.rect([l,y+h,z],[r,y+h,z],[r,y,z],[l,y,z],c,75,[0,0,1],
    [[0,0],[255,0],[255,255],[0,255]])
}
function symbol(g,type,y,accent,c){
  const z=.158
  if(type==='MED'){
    print(g,0,y-.143,z,.859,.286,accent)
    print(g,0,y-.429,z+.025,.292,.858,accent)
  }else if(type==='VENN'){
    print(g,0,y-.33,z,.992,.666,C.ink)
    print(g,-.097,y-.269,z+.028,.641,.52,c)
    for(const s of pair){
      dial(g,.341,y+.132*s,z+.034,.069,accent,74,8)
      g.pipe([0,y+.327,z],[.312*s,y+.507,z],.026,accent,74,5)
    }
  }else{
    hoop(g,0,y,z,.441,.057,accent,16,74)
    if(type==='TIME'){
      for(const [x,v] of [[.067,.317],[-.238,-.093]])g.pipe([0,y,z],[x,y+v,z],.032,c,74,5)
    }else for(let j=0;j<3;j++){
      const v=y+.17-j*.15
      for(const s of pair)g.pipe([0,v-.087,z],[s*.23,v+.069,z],.032,c,74,5)
    }
  }
}
function blade(ctx,front,x,H,type,colour,pitch){
  const [light,field,accent]=palette[colour]
  const bottom=3.057,height=type.length*pitch+1.77,top=bottom+height
  const width=1.574
  // Socket plates fastened below the parapet, with a pair of triangular
  // gussets if a single-storey shop needs to carry a taller blade.
  const upper=Math.min(H-.312,top-.436)
  for(const y of [bottom+.135,upper]){
    front.box(x,y-.166,.106,.548,.332,.283,C.iron,13)
    front.box(x,y-.076,.526,.173,.156,1.102,C.ink,3)
  }
  if(H<top){
    front.box(x,H+.335,-1.693,.464,.163,.463,C.iron,13)
    front.pipe([x,H+.41,-1.693],[x,top-.23,.764],.066,zinc,13,5)
  }
  front.box(x,bottom+.033,.711,.191,height-.045,.193,slate,13)
  front.box(x,bottom,1.51,.349,height,width,C.ink,13)
  front.box(x,bottom+.113,2.309,.113,height-.226,.047,tint(light,.628),74)
  for(const s of pair){
    const g=front.local(x-s*.181,1.51,s*PI/2,bottom)
    print(g,0,.129,.018,width-.196,height-1.548,field)
    print(g,0,height-1.283,.032,width-.181,1.174,tint(field,.65))
    for(const dir of pair)g.box(dir*.719,.064,.047,.062,height-.128,.048,zinc,13)
    for(let j=0;j<type.length;j++)letter(g,type[j],0,.32+pitch*(type.length-1-j),.112,pitch*.724,light)
    symbol(g,type,height-.704,accent,light)
    g.box(0,.091,.054,1.329,.072,.079,accent,74)
  }
  ctx.lamp(front,x,1.64,bottom-.194,colour)
}

// The product plates are drawn on the opal panel in metres. A skew in
// the local print coordinates gives the merchandise a slight tilt without
// sampling a texture atlas. Keep the colour separations on distinct planes.
function product(g,type,k){
  const midnight=[.026,.033,.112],silver=[.583,.737,.89]
  const printAt=(x,y,z,w,h,c)=>{
    const at=(u,v)=>[k*(u+.172*v),k*(v-.172*u),z]
    const a=x-w*.5,b=x+w*.5,l=y-h*.5,t=y+h*.5
    g.rect(at(a,t),at(b,t),at(b,l),at(a,l),c,75,[0,0,1],[[0,0],[255,0],[255,255],[0,255]])
  }
  const circle=(x,y,z,r,c)=>dial(g,k*(x+.172*y),k*(y-.172*x),z,k*r,c,75,24)
  if(type==='radio'){
    printAt(-.51,1.652,.037,.078,1.217,midnight)
    printAt(-.51,2.225,.064,.172,.183,midnight)
    printAt(.419,1.433,.044,.251,.331,midnight)
    printAt(.122,-.167,.031,1.835,3.206,cobalt)
    printAt(0,0,.067,1.783,3.187,silver)
    printAt(0,0,.102,1.617,3.018,midnight)
    printAt(0,.876,.13,1.266,.851,mint)
    printAt(0,.876,.159,1.063,.654,jade)
    for(let j=0;j<8;j++)printAt(-.427+j*.124,.984,.181,.047,j%2?.184:.116,mint)
    printAt(.148,.886,.208,.072,.576,pink)
    printAt(0,.264,.147,1.242,.146,pink)
    for(let j=0;j<5;j++)for(let t=0;t<4;t++)
      printAt(-.481+j*.233,-.058-.189*t,.139,.156,.111,j===4?pink:silver)
    for(let j=0;j<4;j++)printAt(0,-.91-.107*j,.135,1.13,.044,silver)
  }else if(type==='tape'){
    printAt(0,0,.047,3.707,2.408,midnight)
    printAt(0,.201,.085,3.337,1.621,ivory)
    printAt(0,.744,.117,3.197,.321,pink)
    printAt(0,-.073,.127,2.685,.725,midnight)
    for(const s of pair){
      circle(s*.917,-.072,.157,.328,mint)
      circle(s*.917,-.072,.188,.196,midnight)
      printAt(s*1.196,-.921,.111,.249,.155,silver)
    }
    printAt(0,-.097,.181,.931,.246,silver)
  }else if(type==='can'){
    printAt(.094,-.112,.031,1.813,3.184,wine)
    printAt(0,0,.061,1.831,3.177,ivory)
    printAt(0,0,.094,1.814,2.914,pink)
    printAt(-.682,0,.124,.147,2.904,ivory)
    printAt(0,0,.134,1.796,1.866,cobalt)
    circle(0,0,.159,.8,ivory)
    printAt(.07,.286,.195,1.157,.196,cobalt)
    printAt(-.048,-.036,.196,.937,.217,cobalt)
    printAt(-.126,-.339,.197,.631,.154,cobalt)
  }else if(type==='cup'){
    circle(1.081,-.174,.033,.746,ivory)
    circle(1.081,-.174,.065,.461,wine)
    printAt(0,-.343,.096,2.138,1.94,ivory)
    printAt(0,.515,.123,1.957,.172,midnight)
    printAt(0,-.429,.125,2.123,.862,pink)
    for(let j=-1;j<=1;j++){
      printAt(j*.458,.991,.126,.141,.457,mint)
      printAt(j*.458-.112,1.353,.126,.166,.261,mint)
    }
  }else{
    circle(0,0,.041,1.816,midnight)
    for(let j=0;j<6;j++)hoop(g,0,0,.091,k*(.884+.149*j),.037,cobalt,24,75)
    circle(0,0,.139,.731,pink)
    circle(0,0,.189,.112,mint)
    printAt(0,.365,.17,.787,.144,ivory)
    printAt(1.255,.791,.148,.129,1.657,ivory)
    printAt(1.196,-.103,.177,.363,.338,mint)
  }
}

const adverts={
  radio:['VENN','FM',ice,mint],tape:['AUDIO','HI FI',jade,ivory],
  disc:['MONO','LP',wine,mint],can:['RUSH','POP',cobalt,pink],cup:['NITE','CAFE',wine,ivory]
}
function billboard(front,x,w,H,type){
  const [name,mark,field,accent]=adverts[type]
  const y=H-.217,h=w*.688,k=w/7.5
  for(const s of pair){
    const u=x+s*w*.373
    front.box(u,H-1.12,.173,.345,.747,.448,slate,13)
    front.box(u,H-.859,.451,.166,h+.489,.272,C.iron,13)
    front.box(u,H+.329,-1.79,.647,.171,.635,slate,13)
    front.pipe([u,H+.44,-1.79],[u,y+h-.578,.467],.081,zinc,13,6)
    front.pipe([u,y+.106,.467],[x-s*w*.373,y+h-.106,.467],.048,slate,13,5)
  }
  const g=front.local(x,.68,0,y)
  g.box(0,0,0,w,h,.267,C.ink,13)
  print(g,0,.129,.167,w-.253,h-.258,field)
  for(let j=0;j<5;j++)print(g,0,k*(.381+j*.213),.211,w-.32,k*(.078+j*.021),tint(accent,.51+.084*j))
  for(const sign of pair)g.box(sign*(w*.5-.083),.094,.162,.052,h-.188,.116,accent,74)
  word(g,name,-w*.238,h*.642,.304,.503*k,ivory)
  word(g,mark,-w*.242,h*.415,.347,.311*k,accent)
  for(let j=0;j<3;j++)g.box(-w*.236,h*(.338-.019*j),.284,k*(1.651-.232*j),.048,.097,C.ink,13)
  product(g.local(w*.169,.242,0,h*.503),type,k)
  // Top return, maintenance lamps and the conduit between them.
  g.box(0,h-.095,.154,w,.136,.298,slate,13)
  for(let j=-1;j<=1;j++){
    g.pipe([w*.373*j,h-.041,.19],[w*.373*j,h+.157,.717],.063,slate,13,5)
    g.box(w*.373*j,h+.079,.718,.532,.138,.246,C.ink,13)
    g.box(w*.373*j,h+.027,.718,.409,.061,.176,accent,74)
  }
}

function position(w,a,direction){
  const u=(w*.5-.858)*direction
  return Math.abs(u-a)>1.886?u:-u
}
function signs(ctx,id,front,w,a,H){
  const [type,colour,side,pitch,product]=shops[id]
  const [light,field,accent]=palette[colour]
  const x=position(w,a,side)
  if(id in views){
    const arm=views[id],distance=({'K-101':12,'K-117':6,'K-029':12.48})[id]||10
    const target=id==='K-029'?-.824:(a+x)*.265
    const pitch=Math.atan2(2.628,Math.hypot(arm-target,distance-.281))
    ctx.plots.at(-1).streetLook=[...ctx.world(front,arm,distance),...ctx.world(front,target,.281),pitch]
  }
  blade(ctx,front,x,H,type,colour,pitch)
  if(product)billboard(front,-side*w*.198,Math.min(8.26,w*.509),H,product)
  const label=id==='K-031'?'VENN TV':type
  const width=Math.min(4.163,w-2*Math.abs(a)-.392,label.length*.413+1.006)
  front.box(a,3.176,.296,width,.636,.228,C.ink,13)
  print(front,a,3.231,.443,width-.11,.525,tint(field,.512))
  word(front,label,a,3.328,.506,Math.min(.341,(width-.427)/label.length),light)
  front.box(a,3.184,.478,width-.067,.04,.036,accent,74)
}

module.exports={shops,position,signs,letter,word,paths}
