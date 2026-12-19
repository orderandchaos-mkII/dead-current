// Close-range marks of a particular trade. Each wall piece fits a 1.8 m
// clear bay, inside the gap left behind the furniture. The work itself
// remains reachable even in a one-room kiosk.
'use strict'
const {C,PI,pair,slate,zinc,oxide,brine,ochre,red,tint,panel,flat,dial,hoop,
       gauge,mug,drips}=require('./room-kit.cjs')
const {towel,docket,oilskin,hookCoil}=require('./room-dressing.cjs')
const copper=[.638,.328,.165],paper=[.743,.665,.513],blue=[.134,.264,.372]
function ivy(g,hanging=0){
  g.pipe([0,0,0],[0,.254,0],.122,copper,13,8,.177,true)
  g.pipe([0,.211,0],[0,.262,0],.187,C.clay,13,8)
  g.pipe([0,.256,0],[0,.269,0],.152,C.tar,13,8,.151,true)
  function leaf(x,y,z,a,size,c){
    const f=g.local(x,z,a,y)
    const stem=[0,0,0],tip=[.096*size,-.199*size,.166*size],rib=[0,-.091*size,.134*size]
    for(const s of pair){
      const wing=[s*.123*size,-.039*size,.069*size]
      f.rect(stem,wing,tip,rib,tint(c,s===1?1.176:.913),13,[s*.42,.544,.719])
    }
  }
  for(let j=0;j<9;j++){
    const a=2.41*j,x=.194*Math.sin(a),z=.201*Math.cos(a),y=.417+.093*Math.sin(j*4)
    g.pipe([0,.249,0],[x,y,z],.015,C.moss,13,4)
    leaf(x,y,z,-a,.89+.21*(j%3),j%3?C.leaf:brine)
  }
  if(!hanging)return
  for(const s of pair){
    const x=s*.086
    const at=j=>[x+.046*Math.sin(j*3),.265-j*.144,hanging+.039*Math.sin(j*1.225)]
    g.pipe([0,.342,.092],at(0),.019,C.moss,13,4)
    for(let j=1;j<(s===1?7:9);j++){
      g.pipe(at(j-1),at(j),.015,C.moss,13,4)
      leaf(...at(j),(j%2?1:-1)*.619,.746+.131*(j%3),j%3===1?C.moss:C.leaf)
    }
  }
}

function mount(g,w,h,c,frame=C.wood){
  g.box(0,0,.032,w,h,.072,frame,13)
  panel(g,0,.058,.083,w-.119,h-.116,c,13)
}

function fishChart(g){
  mount(g,1.794,1.187,paper)
  for(let j=0;j<5;j++){
    const q=g.local(j===4?0:(j%2?1:-1)*.381,.107,0,.923-.319*Math.floor(j/2))
    const c=j%2?C.ink:blue
    q.rect([-.348,.012,0],[-.114,.107,0],[.071,.083,0],[.204,0,0],c,13,[0,0,1])
    q.rect([-.348,.012,0],[-.116,-.062,0],[.092,-.039,0],[.204,0,0],c,13,[0,0,1])
    q.rect([.125,.022,0],[.289,.101,0],[.241,0,0],[.296,-.084,0],c,13,[0,0,1])
    panel(q,-.231,.027,.021,.031,.026,C.cream)
    panel(q,-.036,-.115,0,.182+.043*(j%3),.021,C.iron)
  }
  for(const x of [-.616,.623])g.pipe([x,1.15,.019],[0,1.444,.03],.014,C.iron,13,4)
}
function smoking(g){
  for(let j=0;j<2;j++){
    const y=1.438-.687*j
    g.box(0,y,.078,1.747,.069,.122,C.wood,13)
    for(let k=-3;k<=3;k++){
      if(k===-2&&j)continue
      const x=k*.243,body=(k+j)%2?copper:C.clay,z=.146
      panel(g,x,y-.158,z,.028,.205,C.iron,13)
      g.pipe([x,y-.129,z],[x,y-.274,z],.047,body,13,5,.089)
      g.pipe([x,y-.274,z],[x,y-.585,z],.089,body,13,5,.023)
      g.rect([x-.026,y-.524,z],[x-.083,y-.652,z],[x+.089,y-.626,z],[x+.031,y-.528,z],ochre,13,[0,0,1])
      panel(g,x-.014,y-.178,.206,.029,.028,C.ink)
    }
  }
}
function tackle(g){
  mount(g,1.728,1.219,slate)
  for(let j=-3;j<=3;j++){
    const x=j*.213,t=1.018-.051*(j%3),c=j%2?C.gold:oxide
    panel(g,x,t-.742,.105,.024,.801,zinc)
    panel(g,x,t-.481,.132,.115,.326,c)
    panel(g,x,t-.361,.156,.121,.123,C.cream)
    hoop(g,x,t-.72,.133,.061,.024,zinc,8)
    panel(g,x,t+.033,.134,.086,.032,C.ink)
  }
}
function tools(g,seed){
  mount(g,1.794,1.256,seed%2?C.wood:slate,C.iron)
  for(let j=0;j<6;j++){
    const x=-.683+j*.264,y=1.015,h=.492+j*.057
    const c=j===3?ochre:zinc
    panel(g,x,y-h,.115,.067,h,c,13)
    hoop(g,x,y,.129,.086,.041,c,8)
    const tip=y-h
    for(const s of pair){
      g.pipe([x,tip+.064,.118],[x+.072*s,tip,.118],.029,c,13,4)
      panel(g,x+s*.071,tip-.076,.122,.057,.092,c,13)
    }
    panel(g,x,y-.042,.128,.034,.076,C.ink)
  }
}
function pots(g){
  g.box(0,1.235,.061,1.711,.074,.132,slate,13)
  for(let j=-1;j<=1;j++){
    const x=j*.523,r=.219-.038*j,y=.548+.119*j
    panel(g,x,y,.109,.061,1.249-y,C.iron,13)
    hoop(g,x,1.219,.146,.067,.024,zinc,8)
    g.pipe([x,y,.047],[x,y,.139],r,j?slate:C.wood,13,12)
    dial(g,x,y,.146,r,zinc)
    dial(g,x,y,.169,r-.034,j?C.ink:copper)
    dial(g,x,y,.191,r-.072,j?C.iron:C.wood)
  }
}
function switchboard(g,seed){
  mount(g,1.701,1.34,C.tar,brine)
  for(let j=-4;j<=4;j++){
    const x=j*.158
    panel(g,x,1.064,.115,.111,.11,(seed+j)%4?C.gold:C.rose,1)
    for(let k=0;k<3;k++)panel(g,x,.349+.251*k,.115,.079,.073,zinc,13)
  }
  for(let i=0;i<4;i++){
    const u=.158*(i*2-4),c=i%2?oxide:ochre
    const a=t=>[u+t*.158,.849-.461*t-.359*4*t*(1-t),.135+.046*Math.sin(t*PI)]
    for(let k=0;k<5;k++)g.pipe(a(k/5),a((k+1)/5),.025,c,13,4)
  }
}
function schedule(g,seed){
  mount(g,1.753,1.144,C.ink,slate)
  for(let j=0;j<5;j++){
    const y=.19+j*.147
    panel(g,0,y-.052,.108,1.598,.016,slate)
    for(let k=0;k<4;k++){
      const c=(j+seed)%3===2?C.rose:j%2?C.chalk:C.gold
      panel(g,-.681+.079*k,y,.13,.042,.069,c,1)
    }
    panel(g,-.217+.043*(j%3),y,.128,.269+.084*(j%3),.05,C.chalk)
    panel(g,.481,y,.124,.253,.047,seed%2?C.cream:C.mint)
  }
  for(let i=-4;i<=4;i++)panel(g,.146*i,.923,.121,.083,.087,i===2?C.ink:C.rose,1)
}
function cards(g,seed){
  mount(g,1.724,1.232,C.wood,brine)
  for(let i=-2;i<=2;i++){
    const u=.293*i
    for(let j=0;j<2;j++){
      const v=.162+j*.492
      panel(g,u,v,.117,.246,.361,(i+j+seed)%3?paper:C.chalk)
      panel(g,u,v+.326,.146,.134,.051,C.iron)
      panel(g,u,v+.234,.141,.207,.039,j?red:blue)
      for(let k=0;k<3;k++)panel(g,u-.016,v+.067+.042*k,.152,k===2?.133:.184,.02,slate)
    }
  }
}
function laundry(g){
  for(let j=0;j<3;j++)g.box(0,.362+j*.381,.052,1.698,.092,.111,C.wood,13)
  for(const s of pair){
    const u=.387*s,y=s===1?.193:.282
    panel(g,u,y,.125,.583,1.231-y,s===1?C.chalk:brine)
    for(let j=0;j<3;j++)panel(g,u,y+.061+j*.063,.152,.589,.031,s===1?oxide:C.cream)
    for(let j=-2;j<=2;j++)panel(g,u+j*.102,y+.229,.153,.021,.659,s===1?paper:slate)
    for(const k of pair)g.box(u+.171*k,1.14,.169,.043,.144,.059,ochre,13)
  }
}

function harbour(g,seed){
  mount(g,1.741,1.171,blue)
  dial(g,.431,.827,.112,.177,seed%2?C.clay:C.gold,13,12)
  for(let j=0;j<4;j++)panel(g,0,.266+j*.069,.13,1.61,.051,[brine,C.iron,slate,zinc][j])
  const hill=[[-.801,.789],[-.566,.697],[-.472,.597],[-.26,.571],[.067,.475],[.473,.438],[.799,.524]]
  for(let j=1;j<hill.length;j++){
    const [x,y]=hill[j-1],[u,v]=hill[j]
    g.rect([x,.133,.147],[u,.133,.147],[u,v,.147],[x,y,.147],C.ink,13,[0,0,1])
  }
  panel(g,-.361,.486,.172,.149,.316,C.chalk)
  panel(g,-.361,.781,.181,.211,.047,oxide)
  panel(g,-.361,.836,.179,.156,.086,C.gold,1)
  panel(g,-.361,.939,.18,.197,.048,C.tar)
  for(let j=0;j<3;j++)panel(g,.339+.116*j,.49+.058*j,.166,.278-.069*j,.023,C.chalk)
}
function medicine(g){
  mount(g,1.279,1.214,C.chalk,brine)
  panel(g,0,.543,.109,.661,.193,brine)
  panel(g,0,.318,.13,.198,.657,brine)
  for(const s of pair)g.box(.477*s,.378,.146,.063,.419,.069,zinc,13)
  for(const s of pair)panel(g,.351*s,.141,.117,.268,.056,C.iron)
}
function poster(g,seed){
  mount(g,1.742,1.204,C.plum)
  for(let j=0;j<7;j++){
    const y=.257+j*.104,r=Math.sqrt(1-(j-3)*(j-3)*.083)
    panel(g,0,y,.117,r*1.212,.079,tint(seed%2?C.rose:C.blue,.674+.047*j),1)
  }
  for(const s of pair){
    g.rect([0,.436,.156],[.333*s,.699,.156],[.762*s,.283,.156],[0,.283,.156],C.ink,13,[0,0,1])
    panel(g,s*.653,.973,.162,.093,.078,C.cream)
  }
  for(let j=0;j<3;j++)panel(g,0,.131+.086*j,.181,1.514-.118*j,.041,brine)
}
function cabinet(g,seed){
  mount(g,1.655,1.24,C.iron)
  for(let j=0;j<2;j++){
    const y=.102+j*.537
    g.box(0,y,.077,1.58,.069,.204,C.wood,13)
    for(let k=-3;k<=3;k++){
      if((seed+7*k+3*j)%6===0)continue
      const x=k*.206,h=.263+.054*((k+3)%3)
      const c=[brine,oxide,C.cream,ochre][(seed+j+k+4)%4]
      panel(g,x,y+.071,.134,.163,h,c,13)
      panel(g,x,y+h+.071,.134,.089,.047,zinc)
      panel(g,x,y+.139,.157,.144,.093,c===C.cream?oxide:C.cream)
    }
  }
}
function dials(g,seed){
  mount(g,1.603,1.284,slate,brine)
  for(const s of pair){
    const x=.367*s
    gauge(g,x,.848,.119,.274,seed*.141+s)
    panel(g,x,.441,.147,.337,.071,paper)
    for(let n=-1;n<=1;n++)panel(g,x+.168*n,.216,.154,.094,.112,n===1?C.rose:n?zinc:C.mint,n===0?1:13)
  }
}
const murals={
  cold:fishChart,fish:fishChart,net:tackle,smoke:smoking,stores:cabinet,repair:tools,
  motor:tools,weld:tools,lathe:tools,timber:tools,farm:tools,grocer:cabinet,dairy:cabinet,
  laundry,care:medicine,pharmacy:medicine,kitchen:pots,canteen:pots,books:harbour,
  lounge:harbour,family:harbour,bunk:harbour,reception:cards,radio:switchboard,
  relay:switchboard,boiler:dials,pump:dials,grain:dials,fuel:dials,waiting:schedule,
  watch:schedule,video:poster,arcade:poster,parcel:cards,press:cards,records:cards
}
function station(g,shop){
  const effect=murals[shop.role]
  effect(g.local(0,0,0,1.311),shop.i)
}

function bulkhead(g,r,gold){
  g.box(0,r-.233,.058,.288,.492,.122,C.tar,13)
  g.pipe([0,r-.151,.164],[0,r+.154,.164],.127,gold?C.gold:C.rose,1,8,.128,true)
  for(const s of pair){
    g.box(0,r+s*.153-.034,.142,.317,.069,.328,C.iron,13)
    g.box(s*.087,r-.147,.269,.024,.287,.036,C.tar,13)
    g.box(0,r+s*.051,.287,.237,.024,.026,C.tar,13)
  }
}

function hooks(g,shop,wide){
  const {role,i}=shop
  if(wide&&['cold','fish','net','stores','motor','farm','smoke','repair','weld'].includes(role)){
    g.box(0,2.343,.066,1.761,.109,.114,slate,13)
    for(let j=-2;j<=2;j++)g.box(j*.36,2.267,.122,.061,.142,.188,zinc,13)
    oilskin(g,-.352,2.364,0,role==='smoke'?C.chalk:ochre)
    if(i%2)hookCoil(g,.457,1.966,0,role==='cold'?brine:oxide)
    return
  }
  if(wide&&['family','lounge','kitchen','reception','books','canteen','bunk'].includes(role)){
    harbour(g.local(0,0,0,1.304),i+1)
    return
  }
  if(wide&&['lathe','boiler','timber','pump','relay'].includes(role)){
    hookCoil(g,0,1.98,0,i%2?ochre:oxide)
    return
  }
  bulkhead(g,2.336,i%3===1)
}

// A personal throw, a frayed carpet or the flags in the arcade continue
// to identify the rooms from the back door and at crouch height.
function textile(g,w,d,role,base){
  if(!['lounge','family','reception','books','chapel','bunk'].includes(role))return
  const colour=role==='lounge'?ochre:role==='family'?oxide:brine
  const diamond=(u,v,x,z,y,c)=>g.rect([u-x,y,v],[u,y,v+z],[u+x,y,v],[u,y,v-z],c,13,[0,1,0])
  for(const s of pair){
    const x=s*(w/2-.24)
    flat(g,x,0,.024,d-.465,copper,base,13)
    for(let k=0;k<6;k++)diamond(x,(k-2.5)*(d-.81)/6,.063,.077,base+.017,paper)
  }
  const n=role==='chapel'?Math.floor(d/2):3
  for(let j=0;j<n;j++){
    const z=(j-(n-1)/2)*(d-.872)/n
    diamond(0,z,.237*w,.286*(d-.872)/n,base,colour)
    diamond(0,z,.135*w,.154*(d-.872)/n,base+.018,C.clay)
  }
}
function bunting(g,w,top){
  const n=Math.ceil(w/.614)
  const at=i=>[w*(i/n-.5),top-.167-.254*Math.sin(PI*i/n),.115]
  for(let i=0;i<n;i++){
    const a=at(i),b=at(i+1),c=at(i+.434)
    g.pipe(a,b,.016,slate,13,4)
    const p=at(i+.077),q=at(i+.818)
    const colour=[oxide,ochre,C.rose,brine][i%4]
    g.rect(p,q,[c[0]+.015,c[1]-.303,.097],[c[0]-.015,c[1]-.303,.087],colour,13,[0,0,1])
  }
}

function ice(g){
  // Chips of ice dislodged from the rim of the bin.
  for(let j=0;j<16;j++){
    const x=.987*Math.sin(j*28),z=.543+.094*Math.sin(j*127),u=.038+.017*(j%3)
    const ridgeA=[x-u*.7,.086+.02*(j%2),z-.01],ridgeB=[x+u*.7,.082+.018*(j%2),z+.005]
    g.rect([x-u,.064,z+.045],[x+u,.064,z+.052],ridgeB,ridgeA,
      j%3?C.chalk:zinc,13,[0,.781,.624])
    g.rect(ridgeA,ridgeB,[x+u*.9,.064,z-.052],[x-u*.9,.064,z-.048],brine,13,[0,.72,-.694])
  }
}

function candles(g){
  g.box(0,0,0,1.259,.083,.297,C.ink,13)
  for(let j=-3;j<=3;j++){
    const x=.156*j
    g.pipe([x,.083,0],[x,.227,0],.059,oxide,13,7,.063,true)
    g.pipe([x,.246,0],[x,.391+.038*Math.cos(j),0],.047,C.gold,1,5,.009,true)
  }
}

function chapelWindow(g,ww,hh){
  const h=hh-.267,w=ww-.239
  for(let j=-2;j<=2;j++){
    const x=j*w/5,colour=[C.plum,oxide,brine,oxide,C.plum][j+2]
    panel(g,x,.119,.217,w*.193,h,tint(colour,1.72),1)
    const v=.119+h/2,a=.075*w,d=.206*h
    g.rect([x-a,v,.244],[x,v+d,.244],[x+a,v,.244],[x,v-d,.244],
      j===0?C.gold:j%2?C.rose:C.blue,1,[0,0,1])
  }
  for(const x of [-w*.5,0,w*.5])g.box(x,.083,.263,.044,h+.092,.059,C.tar,13)
  for(const t of [.12,.842])g.box(0,.105+h*t,.264,w,.052,.063,C.tar,13)
}

// A desk lamp has a bent steel arm and a conical hood. The bulb itself
// glows, while the room's existing task light provides the pool on the desk.
function lamp(g,x,y,z,colour){
  const a=g.local(x,z,0,y)
  a.pipe([0,0,0],[0,.046,0],.112,C.tar,13,7,.082,true)
  a.pipe([0,.035,0],[.117,.379,0],.017,slate,13,5)
  a.pipe([.117,.379,0],[-.098,.594,0],.019,slate,13,5)
  a.pipe([-.098,.606,0],[-.098,.463,0],.061,colour,13,9,.193,true)
  a.pipe([-.098,.448,0],[-.098,.47,0],.156,C.gold,1,9,.151,true)
}
function bell(g,x,y,z){
  const a=g.local(x,z,0,y)
  a.pipe([0,0,0],[0,.046,0],.116,C.tar,13,8,.116,true)
  a.pipe([0,.044,0],[0,.134,0],.114,ochre,13,9,.066,true)
  a.pipe([0,.137,0],[0,.185,0],.019,zinc,13,5,.034,true)
}
function cloth(g){
  const r=7
  for(let i=-r;i<=r;i++){
    flat(g,i*.093,-.023,.041,.934,C.clay,.803,13)
    if(Math.abs(i)<5)flat(g,0,i*.093-.023,1.396,.037,oxide,.821,13)
  }
  towel(g,.342,.794,.516,.504,.458,C.chalk)
}
function tableLife(g,shop,name,seed){
  const {role}=shop
  if(name==='writing'){
    lamp(g,.733,.812,-.267,role==='records'?brine:C.iron)
  }else if(name==='concierge'){
    bell(g,.729,.863,.172)
    lamp(g,.923,.863,-.143,slate)
  }else if(name==='washers'){
    towel(g,.491,1.232,.385,.384,.437,seed%2?C.cream:brine)
  }else if(name==='berth'){
    towel(g,-.31,1.876,.538,.315,.764,seed%2?C.cream:oxide)
  }else if(name==='range'){
    towel(g,.062,.943,.417,.247,.518,C.cream)
    for(const s of pair){
      const a=g.local(.05+s*.091,-.199)
      a.pipe([0,.942,0],[0,1.158,0],.056,s===1?C.clay:C.cream,13,6)
      a.pipe([0,1.158,0],[0,1.193,0],.051,oxide,13,6,.043,true)
    }
  }else if(name==='supper'&&role==='family'){
    cloth(g)
  }else if(name==='supper'){
    for(const s of pair){
      const x=s*.068,c=s===1?C.cream:oxide
      g.pipe([x,.79,-.341],[x,.986,-.341],.051,c,13,6,.062,true)
      g.pipe([x,.986,-.341],[x,1.074,-.341],.049,c,13,6,.025,true)
    }
  }else if(name==='icebox'){
    docket(g,.257,1.019,-.024)
    towel(g,.907,1.019,.538,.323,.386,C.cream)
    ice(g)
  }else if(name==='catch'){
    ice(g)
  }else if(name==='chest-freezer'&&role==='cold'){
    ice(g)
  }else if(name==='dispatch'){
    lamp(g,.681,1.094,.298,slate)
  }else if(name==='receiver'){
    mug(g,-.975,.819,.296,C.cream)
  }else if(name==='files'){
    for(let j=0;j<5;j++){
      const h=.336+.026*(j%3)
      g.box(.06+j*.136,1.429,-.091,.117,h,.292,j===3?brine:C.wood,13)
      panel(g,.06+j*.136,1.514,.074,.084,.141,paper)
    }
  }else if(name==='workbench'){
    lamp(g,.759,.952,-.186,oxide)
  }else if(name==='ward'){
    g.pipe([-.761,1.93,-.579],[-.438,.838,-.184],.016,brine,13,4)
    g.box(-.761,2.258,-.579,.057,.093,.061,C.iron,13)
    docket(g,.467,.92,-.221)
  }else if(name==='bench'&&role==='waiting'){
    docket(g,.688,.497,.057)
  }else if(name==='motorstand'){
    towel(g,-.526,.819,.639,.291,.387,C.chalk)
  }else if(name==='tillstand'){
    docket(g,.647,.918,.104)
    mug(g,.617,.918,-.241,oxide)
  }else if(name==='books'&&role==='books'){
    ivy(g.local(-.572,.003,0,2.045))
  }else if(name==='sorter'){
    for(let j=0;j<3;j++){
      const x=-.632+j*.537
      g.box(x,2.041,-.226,.487,.293+j*.035,.391,j===1?C.wood:C.clay,13)
      panel(g,x,2.121,-.013,.278,.131,C.cream)
    }
    mug(g,.783,.864,.132,C.chalk)
  }else if(name==='counter'||name==='sideboard'){
    const wide=name==='counter'
    // The live pickup occupies the right half, including a possible
    // quarter turn. Only dress the employee's side of the counter.
    if(wide){
      mug(g,-1.307,.891,.301,seed%2?C.chalk:brine)
      if(['smoke','fish','cold','motor','repair','lathe','weld'].includes(role))
        towel(g,-.927,.891,.552,.34,.482,C.cream)
    }
  }else if(name==='kiln'){
    drips(g,0,2.488,.565,1.408,9,C.wood)
  }
}
module.exports={ivy,station,tableLife,hooks,bulkhead,textile,bunting,candles,chapelWindow}
