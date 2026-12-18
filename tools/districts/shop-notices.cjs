// Fit small, shallow displays into wall returns between existing fittings.
// Every interval is measured in the same local coordinates as the lining.
'use strict'
const {fixture}=require('./shop-fittings.cjs')
const {C,pair,PI,tint,oxide,brine,zinc,slate,red,ochre,panel,dial}=require('./room-kit.cjs')

function gaps(shop,sides,items){
  const slots=[]
  for(const {g,face,L,ends,intervals,reserved} of sides){
    const keep=[...ends,...reserved]
    for(const p of shop.doors)if(p.face===face)keep.push([-p.pos-p.width/2-.2,-p.pos+p.width/2+.2])
    for(const p of shop.shutters)if(p.face===face)keep.push([-p.u-p.bay/2-.25,-p.u+p.bay/2+.25])
    // Try eye level, above a counter or file cabinet, then the transom.
    for(const [y,h] of [[1.431,1.036],[1.986,.841],[2.343,.632],[2.811,.331]]){
      const taken=[...keep,...intervals(items.filter(p=>fixture(p.name).height>y-.192),1.04)]
      for(const p of shop.windows)if(p.face===face&&y+h>p.y-.18&&y<p.y+p.hh+.18)
        taken.push([-p.u-p.ww/2-.046,-p.u+p.ww/2+.046])
      let a=-L+.238
      const end=L-.238
      for(const [b,c] of [...taken,[end,end]].sort((p,q)=>p[0]-q[0])){
        const right=Math.min(b,end),w=right-a-.174
        if(w>.45){
          const u=(a+right)/2
          slots.push({g,face,u,y,w:Math.min(1.717,w),h,score:Math.min(w,1.578)+h*1.73+(face===2?.473:face?.235:0)})
        }
        a=Math.max(a,c)
      }
    }
  }
  return slots
}

const paper=[.881,.754,.503],sage=[.455,.576,.414],cobalt=[.126,.313,.436]

// Printed marks sit on separate depth planes. Two centimetres between
// layers keeps the ink legible after rotation and 1/64 metre packing.
function rule(g,a,b,size,z,c,material=13){
  const [x,y]=a,[u,v]=b,f=.5*size/(Math.hypot(x-u,y-v)||1)
  const h=(v-y)*f,j=(x-u)*f
  g.rect([x-h,y-j,z],[u-h,v-j,z],[u+h,v+j,z],[x+h,y+j,z],c,material,[0,0,1])
}
function mount(g,w,h,c,rim=C.wood){
  g.box(0,0,.052,w,h,.063,rim,13)
  panel(g,0,.044,.109,w-.086,h-.088,c,13)
}
function ferry(g,w,h){
  mount(g,w,h,paper,brine)
  for(let j=-2;j<=2;j++){
    panel(g,j*w*.143,h*.132,.131,.021,h*.736,ochre)
    panel(g,-w*.118,(.5+j*.138)*h,.132,w*.54,.02,ochre)
  }
  // A canal chart with a folded coastline and a red ferry track.
  const marks=[[-.36,.203],[-.213,.379],[.024,.42],[.109,.598],[.307,.743]]
  const path=marks.map(([x,y])=>[x*w,y*h])
  path.slice(1).forEach((b,j)=>rule(g,path[j],b,.165*h,.154,cobalt))
  rule(g,[-.272*w,.717*h],[.258*w,.254*h],.032,.177,red)
  for(const s of pair)dial(g,s*.259*w,(.491-s*.239)*h,.195,.052,oxide,13,8)
  panel(g,-.241*w,.796*h,.156,.272*w,.058,slate)
}
function bills(g,w,h,i){
  const n=w>1.17?3:w>.647?2:1
  g.box(0,h*.806,.054,w,.085,.066,slate,13)
  for(let j=0;j<n;j++){
    const lane=w/n,u=(j+.5-n*.5)*lane,W=Math.min(.463,lane-.045)
    const y=h*(.116+.069*((j+i)%2))
    panel(g,u,y,.112,W,h*.729,C.chalk,13)
    panel(g,u,y+.042,.134,W-.02,h*.729,paper,13)
    panel(g,u,y+.601*h,.158,W*.776,.054,j===i%n?red:cobalt)
    for(let k=0;k<5;k++)panel(g,u-W*.039,y+(.157+.078*k)*h,.157,(.49+.114*((j+k)%3))*W,.027,slate)
    g.box(u,y+h*.689,.166,.104,.069,.056,brine,13)
  }
}
function cabinet(g,w,h,i){
  const n=Math.max(2,Math.floor(w/.252)),m=Math.max(1,Math.floor(h/.194))
  const W=(w-.056)/n,H=(h-.066)/m
  mount(g,w,h,C.tar,slate)
  for(let k=0;k<n;k++)for(let j=0;j<m;j++){
    const x=W*(k+.5-n/2),y=.033+H*j
    panel(g,x,y+.016,.134,W-.033,H-.027,(k+j+i)%5?C.wood:brine,13)
    panel(g,x,y+.537*H,.157,.51*W,.053,paper)
    panel(g,x,y+.211*H,.159,.291*W,.037,C.ink)
  }
}
function clock(g,w,h){
  const r=Math.min(.431,w*.48,h*.474),y=h*.5
  g.pipe([0,y,.029],[0,y,.092],r,oxide,13,16)
  dial(g,0,y,.093,r,C.tar,13,16)
  dial(g,0,y,.115,r*.889,paper,13,16)
  const ray=(a,s)=>[r*s*Math.sin(a),y+r*s*Math.cos(a)]
  for(let j=0;j<12;j++)rule(g,ray(j*PI/6,.631),ray(j*PI/6,.798),.033,.138,C.ink)
  for(const [a,s] of [[5.33,.474],[.789,.728]])rule(g,ray(a,-.091),ray(a,s),.039,.16,C.ink)
  dial(g,0,y,.187,.045,red,13,8)
}
function fruit(g,w,h){
  const W=Math.min(w,h*.824),r=W*.226
  mount(g,W,h,paper,oxide)
  for(const s of pair)dial(g,.39*s*r,h*.466,.134,r,s<0?red:oxide)
  rule(g,[0,h*.591],[.071,h*.774],.043,.158,C.wood)
  g.rect([.029,.683*h,.177],[-.171*W,.681*h,.177],[-.248*W,.769*h,.177],[-.115*W,.779*h,.177],brine,13,[0,0,1])
  panel(g,0,.141*h,.136,W*.688,.056,red)
  panel(g,0,.843*h,.136,W*.517,.041,C.ink)
  dial(g,-r*.928,h*.557,.168,.037,C.cream,13,8)
}
function instrument(g,w,h){
  const W=Math.min(w,h*1.572),r=Math.min(.217,W*.226),y=h*.521,x=-W*.146
  mount(g,W,h,slate,C.ink)
  panel(g,x,y-r-.029,.136,2*r+.041,2*r+.058,C.tar)
  for(let j=0;j<10;j++){
    const p=n=>[x+r*(n*.18-.9),y+.591*r*Math.sin(n*1.36)]
    rule(g,p(j),p(j+1),.032,.167,C.mint,1)
  }
  for(let k=-1;k<=1;k++)dial(g,W*.266,y+.213*h*k,.143,.061,k?zinc:red,13,8)
  panel(g,x,.817*h,.132,.302*W,.049,paper)
}
function impeller(g,w,h){
  const r=Math.min(w,h)*.321,y=h*.481
  mount(g,w,h,paper)
  for(let j=0;j<10;j++){
    const p=(d,a)=>[Math.cos(j*.2*PI+a)*r*d,y+Math.sin(j*.2*PI+a)*r*d,.134]
    g.rect(p(.3,0),p(.937,.194),p(1,.462),p(.316,.437),j%2?slate:brine,13,[0,0,1])
  }
  dial(g,0,y,.145,r*.312,C.ink)
  dial(g,0,y,.17,r*.139,ochre)
  panel(g,-w*.17,h*.839,.134,w*.404,.052,C.ink)
  panel(g,w*.264,h*.132,.134,w*.235,.041,oxide)
}
function shears(g,w,h,i){
  const n=w>1.19?3:w>.83?2:1
  g.box(0,h*.818,.064,w,.086,.082,C.wood,13)
  for(let j=0;j<n;j++){
    const u=w/n*(j+.5-n/2),y=.55*h
    const c=(j+i)%2?oxide:ochre
    for(const s of pair){
      rule(g,[u+s*.111,.057],[u,y],.043,.133,slate)
      rule(g,[u+s*.106,.073],[u+s*.061,.244],.07,.161,c)
      rule(g,[u,y],[u+s*.103,.821*h],.052,.137,zinc)
      rule(g,[u+s*.103,.816*h],[u+s*.069,.941*h],.039,.14,zinc)
    }
    dial(g,u,y,.171,.048,ochre,13,8)
  }
}
function floats(g,w,h,i){
  const n=Math.max(2,Math.round(w/.293))
  g.box(0,h*.861,.067,w,.079,.093,brine,13)
  for(let j=0;j<n;j++){
    const x=w*(j+.5-n/2)/n,y=h*(.353+.067*((i+j)%3)),r=Math.min(.097,w/n*.385)
    panel(g,x,h*.103,.126,.032,h*.799,paper)
    const c=j%2?ochre:red
    g.pipe([x,y-.164,.101],[x,y,.101],.042,c,13,6,r)
    g.pipe([x,y,.101],[x,y+.077,.101],r,paper,13,6)
    g.pipe([x,y+.077,.101],[x,y+.213,.101],r,c,13,6,.034)
  }
}
function pan(g,w,h){
  const n=w>.911?2:1
  g.box(0,h*.889,.058,w,.06,.075,slate,13)
  for(let j=0;j<n;j++){
    const x=w*(j+.5-n/2)/n,y=h*(.353+.082*j),r=Math.min(.21,w*.417/n,h*.286)
    panel(g,x,y,.117,.062,h*.937-y,C.ink)
    g.pipe([x,y,.044],[x,y,.139],r,C.tar,13,12)
    dial(g,x,y,.14,r,j?C.clay:zinc)
    dial(g,x,y,.165,r*.813,j?C.wood:slate)
    dial(g,x,y,.189,r*.623,C.tar)
  }
}
function linen(g,w,h,i){
  const n=w>1.171?3:w>.756?2:1
  g.box(0,h*.82,.064,w,.073,.106,slate,13)
  for(let j=0;j<n;j++){
    const x=w/n*(j+.5-n/2),y=h*(.042+.047*((i+j)%4)),W=Math.min(.511,w/n-.056)
    const c=j%2?brine:paper
    panel(g,x,y,.129,W,h*.87-y,c,13)
    for(const s of pair){
      panel(g,x+s*W*.296,y+.016,.151,.058,h*.82-y,tint(c,s<0?.744:1.248),13)
      panel(g,x,y+.127+s*.031,.181,W,.028,j%2?paper:oxide,13)
    }
  }
}
function books(g,w,h,i){
  const n=Math.floor(w/.127),H=(h-.115)*.947
  g.box(0,.032,.091,w,.082,.151,C.wood,13)
  for(let j=0;j<n;j++){
    const x=w/n*(j+.5-n/2),c=[oxide,C.wood,brine,cobalt,ochre][(j+i)%5]
    const y=H*(.791+.159*Math.sin(i+j*41)),W=w/n-.011
    g.box(x,.114,.08,W,y,.109,c,13)
    for(const v of [.43,.883])panel(g,x,.108+v*y,.157,W-.026,.042,v>.6?paper:C.ink)
  }
}

function provisions(g,w,h,i){
  const n=Math.max(2,Math.floor(w/.183)),rows=Math.max(1,Math.floor(h/.318))
  const W=w/n,H=h/rows
  for(let j=0;j<rows;j++){
    const y=j*H
    g.box(0,y,.101,w,.049,.145,C.wood,13)
    for(let k=0;k<n;k++){
      const key=k+3*j+i
      if(n>6&&key%7===1)continue
      const x=W*(k+.5-n*.5),top=H*(key%3?.741:.623)
      const c=[oxide,sage,brine,ochre,cobalt][key%5]
      g.box(x,y+.049,.092,W-.029,top,.107,c,13)
      panel(g,x,y+.084,.171,W-.035,.074,paper,13)
      panel(g,x,y+top-.017,.17,W-.039,.037,key%2?C.cream:C.ink)
    }
  }
}

// A second, small object belongs on a different wall. Give the decorated
// addresses first choice of a face. The wall test still decides what fits.
const features={
  'K-038':[[cabinet,2,1.7],[bills,1]],
  'K-046':[[bills,2],[cabinet,1]],
  'K-048':[[ferry,-1,-1.01],[instrument,1],[bills,2]],
  'K-052':[[instrument],[bills]],
  'K-069':[[shears,-1],[bills,1]],
  'K-070':[[provisions,2,3.39],[fruit,-1]],
  'K-075':[[fruit,1],[bills,0]],
  'K-077':[[shears,1],[shears,0],[shears,-1]],
  'K-086':[[impeller,2],[bills,1]],
  'K-117':[[clock,-1],[cabinet,2,-2.03],[instrument,0]],
  'K-124':[[linen,-1],[provisions,2,2.63]],
  'S-013':[[fruit,2],[bills,-1]],
  'S-036':[[ferry,2],[clock,0]],
  'S-042':[[ferry,-1],[instrument,1]],
  'S-052':[[clock,2],[ferry,0]],
  'S-073':[[pan,2],[bills,-1,2.22]],
  'S-104':[[provisions,2,-2.63],[fruit,-1],[provisions,0,-2.63]],
  'S-105':[[floats,-1],[ferry,0]],
  'S-106':[[ferry,2],[clock,0]],
  'S-E17':[[books,2],[ferry,0]],
  'S-E27':[[instrument,0],[cabinet,2]]
}
const trades={
  cold:floats,fish:floats,net:floats,stores:cabinet,repair:instrument,
  motor:impeller,weld:shears,lathe:impeller,timber:shears,farm:fruit,grocer:fruit,
  laundry:linen,care:linen,kitchen:pan,canteen:pan,books,lounge:ferry,
  family:ferry,bunk:linen,reception:cabinet,radio:ferry,relay:instrument,
  boiler:instrument,pump:impeller,grain:fruit,fuel:instrument,waiting:clock,
  watch:ferry,parcel:cabinet,records:books,arcade:clock,dairy:fruit
}
function notices(shop,sides,items){
  const slots=gaps(shop,sides,items),taken=[]
  const specific=features[shop.h.id]
  const plain=!sides.some(p=>p.reserved.length)
  const primary=trades[shop.role]||bills
  const choices=specific||[[primary],...(plain?[[primary===bills?clock:bills]]:[])]
  for(const [art,face,offset] of choices){
    const weight=p=>p.score+(p.face===face?5:0)-(offset==null?0:Math.abs(p.u-offset))
    const p=slots.filter(p=>!taken.some(q=>q.face===p.face)).sort((a,b)=>weight(b)-weight(a))[0]
    if(!p)continue
    const {g,u,y,w,h}=p
    const draw=h<.56&&art!==provisions?cabinet:w<.67&&[instrument,ferry,impeller,books].includes(art)?bills:art
    draw(g.local(u,0,0,y),w,h,shop.i)
    taken.push({...p,name:draw.name})
  }
  return taken
}
module.exports={notices}
