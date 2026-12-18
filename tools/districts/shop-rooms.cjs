// All operations here are in the entrance frame. Split the floor first,
// preserving the door landings at both ends of each new opening. Try the
// furniture in the usable rectangles, then bake just the accepted layout.
'use strict'
const {C,PI,floor,pair,slate,zinc,oxide,tint,panel,flat,dial,shade,pendant,tube,
       scraps,spill,runner,slats,strip,drain}=require('./room-kit.cjs')
const {tenants,fixture,furnish}=require('./shop-fittings.cjs')
const television=require('./television-shop.cjs')
const details=require('./shop-details.cjs')
const {notices}=require('./shop-notices.cjs')
const half=PI/2,wall=.29,thick=.185
const overlap=(a,b,p=0)=>Math.abs(a.x-b.x)<(a.w+b.w)*.5+p&&Math.abs(a.z-b.z)<(a.d+b.d)*.5+p
const contains=(a,b,p=0)=>Math.abs(a.x-b.x)<=a.w*.5-p&&Math.abs(a.z-b.z)<=a.d*.5-p
const dims=(face,w,d)=>face%2?{w:d,d:w}:{w,d}
// The face's positive normal points outside. A shelf stands against its
// back wall looking inward. u runs parallel to the exterior elevation.
function along(box,face,u,v){
  const r=(face%2?box.w:box.d)*.5-v
  const c=face===0?1:face===2?-1:0,s=face%2
  return {x:box.x+c*u-s*r,z:box.z+s*u+c*r}
}
function divide(shop,plate){
  const {doors,industrial,i,shutters,form}=shop
  const cells=[],walls=[],keep=[],ports=[]
  for(const {face,pos,width} of doors){
    keep.push({...along(plate,face,pos,.86),...dims(face,width+.28,1.72)})
    ports.push(along(plate,face,pos,1.02))
  }
  // Do not put a tall cabinet in the serving window or run a partition
  // across a goods shutter. Leave a working apron on the inside too.
  if(form==='fuel')keep.push({...along(plate,-1,0,.46),w:.92,d:plate.d-2.7})
  for(const {face,u,bay} of shutters)
    keep.push({...along(plate,face,u,.41),...dims(face,bay+.08,.82)})
  function split(box){
    const {x,z,w,d}=box,across=w>d,L=Math.max(w,d),W=Math.min(w,d)
    const target=industrial?10.2:form==='chapel'||shop.h.id==='K-031'?14:7.64
    if(L>=Math.max(10.3,target*1.34)){
      const n=Math.max(2,Math.round(L/target))
      for(const shift of [0,.62,-.62,1.24,-1.24,1.86,-1.86,2.48,-2.48]){
        const cut=L/n+shift
        if(cut<4.88||L-cut<4.88)continue
        const centre=across?x:z,start=centre-L*.5,end=start+L,t=start+cut
        const slice=(a,b)=>across?{x:(a+b)/2,z,w:b-a,d}:{x,z:(a+b)/2,w,d:b-a}
        const cross=slice(t-thick*.5,t+thick*.5)
        if(keep.some(k=>overlap(cross,k,.14)))continue
        const offset=(walls.length+i)%2===1?-1:1
        const width=industrial?2.94:2.29
        const gaps=W>9.15?[-W*.266,W*.266]:[offset*Math.min(1.15,(W-width)*.24)]
        const piece=(u,v,breadth)=>across?{x:t,z:z+u,w:breadth,d:v}:{x:x+u,z:t,w:v,d:breadth}
        for(const u of gaps){
          keep.push(piece(u,width+.14,3.28))
          for(const s of pair)ports.push(across?{x:t+s*1.13,z:z+u}:{x:x+u,z:t+s*1.13})
        }
        walls.push({...cross,across,gaps,width,W})
        split(slice(start,t-thick*.5))
        split(slice(t+thick*.5,end))
        return
      }
    }
    cells.push({...box,landings:ports.filter(p=>contains(box,p)),items:[]})
  }
  split(plate)
  // Furnish the chamber with the public entrance first so the searchable
  // counter stays on the public side of each business.
  cells.sort((a,b)=>Number(contains(b,ports[0]))-Number(contains(a,ports[0])))
  return {cells,walls,keep,ports}
}

// A conservative square walk inside one chamber. Testing all landings and
// work positions on the same component catches diagonally pinched aisles
// that a rectangle-overlap test alone misses. Each chamber meets the next
// at the two reserved points on either side of its partition.
function connected(box,items,r){
  const n=Math.ceil((box.w-2*r)/.24)+1,m=Math.ceil((box.d-2*r)/.24)+1
  const stepX=(box.w-2*r)/(n-1),stepZ=(box.d-2*r)/(m-1)
  const x0=box.x-box.w*.5+r,z0=box.z-box.d*.5+r
  const map=new Uint8Array(n*m),queue=new Uint32Array(n*m)
  for(const {x,z,w,d} of items){
    const l=Math.max(0,Math.ceil((x-w*.5-r-x0)/stepX)),u=Math.min(n-1,Math.floor((x+w*.5+r-x0)/stepX))
    const a=Math.max(0,Math.ceil((z-d*.5-r-z0)/stepZ)),b=Math.min(m-1,Math.floor((z+d*.5+r-z0)/stepZ))
    for(let j=a;j<=b;j++)map.fill(1,j*n+l,j*n+u+1)
  }
  const checks=[...box.landings,...items.map(q=>q.stand)].map(({x,z})=>{
    if(!contains(box,{x,z},r-.002))return -1
    if(items.some(p=>Math.abs(x-p.x)<p.w*.5+r&&Math.abs(z-p.z)<p.d*.5+r))return -1
    return Math.round((x-x0)/stepX)+n*Math.round((z-z0)/stepZ)
  })
  if(checks.some(i=>map[i]!==0))return false
  if(checks.length<2)return true
  let begin=0,end=0
  function visit(k){
    if(!map[k]){queue[end++]=k;map[k]=2}
  }
  visit(checks[0])
  while(begin<end){
    const k=queue[begin++]
    if(k>=n)visit(k-n)
    if(k+n<map.length)visit(k+n)
    if(k%n)visit(k-1)
    if(k%n!==n-1)visit(k+1)
  }
  return checks.every(k=>map[k]===2)
}

// Two small missions share the same fittings but have different aisles.
// At Carters Court, a pair of pews flanks the processional route. At Tide
// Parish the collecting table and vestry door share the right-hand aisle.
function chapel(shop,cell,keep,r){
  const {items}=cell
  function add(name,x,z,face){
    const {w,d,reach=0}=fixture(name)
    const box={x,z,...dims(face,w,d)}
    const stand=along(box,face,-reach,d+(name==='pew'?.803:.937))
    if(keep.some(k=>overlap(box,k))||items.some(k=>overlap(box,k)))
      throw Error('Obstructed nave in '+shop.h.id+' at '+name)
    items.push({...box,stand,name,face})
  }
  if(shop.h.id==='K-E04'){
    add('altar',0,-5.521,2)
    add('organ',.144,-8.409,2)
    add('lectern',3.27,-6.05,2)
    for(const x of [-2.603,2.603])for(let j=-2;j<=2;j++)add('pew',x,1.421+j*2.321,0)
    add('font',-4.625,8.11,1)
    add('books',-.59,8.687,0)
  }else{
    add('altar',-.536,-4.56,2)
    add('lectern',1.789,-4.236,2)
    if(shop.loot)add('counter',3.46,2.319,-1)
    for(let j=-1;j<=1;j++)add('pew',-.583,.697+j*2.323,0)
    add('font',-3.414,-3.117,2)
  }
  if(!connected(cell,items,r))throw Error('No path to altar in '+shop.h.id)
}

const largeStock={
  motor:['saloon','motorstand','drums'],boiler:['reservoir','steam-pipes','generator','drums'],
  lathe:['lathe','warehouse-rack','rolling-cabinet'],weld:['weldbay','lathe','drums'],
  timber:['planks','sawbench','planks','firewood'],grain:['sacks','grain','sacks','trolley'],
  repair:['workbench','rolling-cabinet','parts-rack'],net:['rigging','crate','cable-reel'],
  smoke:['kiln','firewood','warehouse-rack'],pump:['reservoir','pumphouse','manifold']
}
function stock(shop,cell,keep,index,first){
  const {role,i,loot,f}=shop,{items}=cell
  const {stock}=tenants[role]
  const seed=i+index*31
  const r=Math.abs(Math.sin(f.theta)*Math.cos(f.theta))<.001?.649:
    .595*(Math.abs(Math.sin(f.theta))+Math.abs(Math.cos(f.theta)))+.084
  if(role==='chapel')return chapel(shop,cell,keep,r)
  if(shop.h.id==='K-031'){
    items.push(...television.plan())
    if(!connected(cell,items,r))throw Error('Blocked showroom aisle in '+shop.h.id)
    return
  }
  const count=Math.max(3,Math.min(12,2+Math.round(cell.w*cell.d/22)))
  function place(name,j){
    const part=fixture(name),{w,d}=part
    const spots=[]
    for(const face of [2,1,-1,0]){
      const span=face%2?cell.d:cell.w,depth=face%2?cell.w:cell.d
      // Leave space to turn between the icebox and the outer wall
      // in the angled packing room. Both faces cut into the aisle.
      const setback=shop.h.id==='S-031'&&!index&&name==='icebox'?.94:.211
      const edge=(span-w)/2-setback
      if(edge<0)continue
      const wall=d/2+.22
      const island=part.island&&depth>=d+4.01
      const positions=island?[wall,depth*.5,depth*.36]:[wall]
      for(const inset of positions){
        const middle=inset!==wall
        for(const k of [0,-1,1,.52,-.52,.27,-.27,.77,-.77]){
          const u=edge*k
          const box={...along(cell,face,u,inset),...dims(face,w,d)}
          if(keep.some(q=>overlap(box,q,.05))||items.some(q=>overlap(box,q,.18)))continue
          const stand=along(cell,face,u-(part.reach||0),inset+d/2+1.02)
          if(!contains(cell,stand,r))continue
          // Face the first scene towards the entrance. Vary handedness
          // and move freestanding stock out from the walls in larger bays.
          const entry=cell.landings[0]
          const facing=((entry.x-box.x)*(stand.x-box.x)+(entry.z-box.z)*(stand.z-box.z))/
            Math.max(1,Math.hypot(entry.x-box.x,entry.z-box.z))
          const score=facing*(j<2?1.17:.36)+Math.sin(seed*31+face*5+j*14+k*19)*.57+
            (middle&&j<3?1.64:0)-Math.abs(k)*.12
          spots.push({...box,face,name,stand,score,middle})
        }
      }
    }
    spots.sort((a,b)=>b.score-a.score)
    const item=spots.find(s=>connected(cell,[...items,s],r))
    if(!item)return false
    items.push(item)
    return true
  }
  function counter(){return place('counter',0)||place('sideboard',0)}
  if(first)place(stock[0],0)
  if(loot&&!index&&!counter()){
    items.length=0
    if(!counter())throw Error('No clear counter in '+shop.h.id)
  }
  // The principal work station belongs in the first room. Rear bays have
  // complementary jobs, with the same materials and inventory out back.
  const start=index%stock.length
  const order=index?[...stock.slice(start),...stock.slice(0,start)]:
    items.some(p=>p.name===stock[0])?stock.slice(1):stock
  for(let j=0;j<order.length&&items.length<count;j++)place(order[j],j)
  // A long production floor needs a run of machines or materials. Keep
  // the extra bays away from the shutter apron and every reserved route.
  const area=cell.w*cell.d,series=largeStock[role]
  const coverage=()=>items.reduce((n,p)=>n+p.w*p.d,0)/area
  if(series&&area>88&&coverage()<.089){
    for(let j=0;j<10&&coverage()<.111;j++)place(series[j%series.length],1)
  }
  if(!items.length)throw Error('No furniture in '+shop.h.id)
}

function floorPlan(shop){
  const plate={x:0,z:0,w:shop.w-2*wall,d:shop.d-2*wall}
  const plan=divide(shop,plate)
  const lead=tenants[shop.role].stock[0]
  let first=true
  plan.cells.forEach((cell,index)=>{
    stock(shop,cell,plan.keep,index,first)
    if(cell.items.some(p=>p.name===lead))first=false
  })
  if(first)throw Error('No '+lead+' in '+shop.h.id)
  return {...plan,plate}
}

function partitions(ctx,shop,walls){
  const {f,top,industrial,i}=shop
  const {paint,trim}=tenants[shop.role]
  for(const [j,{x,z,across,gaps,width,W}] of walls.entries()){
    const g=f.local(x,z,across?half:0)
    const high=industrial?Math.min(3.03,top-.6):top
    const partition=(a,b)=>{
      const u=(a+b)*.5,L=b-a
      g.box(u,.03,0,L,high-.03,thick,paint,industrial?56:55)
      ctx.hull(g,u,0,L,thick,high)
      g.box(u,.039,0,L,.213,thick+.056,slate,3)
      g.box(u,1.013,0,L,.147,thick+.059,trim,13)
      g.box(u,high-.154,0,L,.15,thick+.107,C.tar,3)
      if(L>1.7){
        const m=i+4*j+(a<0?3:10),leaf=g.local(u,0,m%2?0:PI)
        if(m%3)leaf.poster(0,1.31,.121,1.023,1.335,m%24)
        else wallBoard(leaf,0,.108,m,trim)
      }
    }
    let end=-W/2
    for(const u of gaps){
      partition(end,u-width/2)
      end=u+width/2
      const y=industrial?high-.183:2.69
      g.box(u,y,0,width,high-y,thick,C.iron,3)
      ctx.hull(g,u,0,width,thick,high-y,y)
      for(const sign of pair){
        const v=u+sign*(width/2+.041)
        g.box(v,floor,0,.107,y,thick+.11,trim,13)
        if(industrial)for(let k=0;k<3;k++)g.box(v,.343+k*.25,0,.128,.111,thick+.124,C.gold,13)
      }
    }
    partition(end,W/2)
  }
}

// Different businesses share the parish clock and the local noticeboard.
// Keep the whole assembly shallower than the gap behind the cabinets.
function wallBoard(f,x,z,m,trim){
  const g=f.local(x,z)
  if(m%2){
    const y=2.251
    g.pipe([0,y,0],[0,y,.069],.424,trim,13,16)
    dial(g,0,y,.086,.388,C.ink,13,16)
    dial(g,0,y,.104,.338,C.cream,13,16)
    for(let i=0;i<12;i++){
      const a=i*PI/6
      panel(g,.282*Math.sin(a),y+.282*Math.cos(a)-.021,.13,.037,.046,C.ink)
    }
    for(const [a,r] of [[.63*m,.204],[.95*m,.32]])
      g.pipe([0,y,.154],[Math.sin(a)*r,y+Math.cos(a)*r,.154],.019,C.ink,13,4)
    dial(g,0,y,.178,.04,oxide,13,6)
  }else{
    g.box(0,1.462,.031,1.364,.884,.091,C.tar,13)
    panel(g,0,1.511,.094,1.278,.786,C.wood)
    for(let j=0;j<4;j++){
      const u=(j-1.5)*.304,y=1.72+.107*Math.sin(j*24+m)
      panel(g,u,y,.114,.264,.423,j===m%3?zinc:C.cream)
      panel(g,u,y+.319,.139,.205,.047,j%2?oxide:C.iron)
      for(let k=0;k<3;k++)panel(g,u-.016,y+.12+.044*k,.14,.159+.025*(k%2),.02,slate)
      panel(g,u,y+.399,.16,.04,.051,trim)
    }
  }
}

function lining(shop,plate,cells,walls){
  const {f,form,doors,windows,shutters,top,industrial}=shop
  const {paint,trim}=tenants[shop.role]
  const backdrops=[],plants=[],sides=[]
  const furnishings=cells.flatMap(c=>c.items)
  for(const face of [0,2,1,-1]){
    if(form==='fuel'&&face===-1)continue
    const L=(face%2?plate.d:plate.w)*.5
    const {x,z}=along(plate,face,0,0),g=f.local(x,z,face*half+PI)
    const cs=-Math.cos(face*half),sn=-Math.sin(face*half)
    const intervals=(list,depth)=>list.flatMap(p=>{
      const u=(p.x-x)*cs+(p.z-z)*sn,v=(p.z-z)*cs-(p.x-x)*sn
      const w=(face%2?p.d:p.w)*.5,d=(face%2?p.w:p.d)*.5
      return v-d<depth?[[u-w,u+w]]:[]
    })
    const ends=intervals(walls,.468)
    const segment=(l,r)=>{
      const n=r-l,u=(r+l)*.5
      if(n<=.012)return
      panel(g,u,.032,.023,n,top-.04,paint,industrial?56:55)
      panel(g,u,.033,.048,n,1.031,tint(trim,.742),3)
      g.box(u,.88,.067,n,.121,.091,trim,13)
      g.box(u,.032,.059,n,.119,.11,C.tar,3)
      g.box(u,top-.157,.061,n,.155,.123,slate,13)
    }
    const door=doors.find(q=>q.face===face)
    if(!door)segment(-L,L)
    else{
      const u=-door.pos
      segment(-L,u-door.width*.5)
      segment(u+door.width*.5,L)
      for(const sign of pair)g.box(u+sign*(door.width*.5+.088),.03,.064,.132,2.873,.158,C.iron,13)
      for(const v of [.25,.426,.602])flat(g,u,v,door.width-.15,.098,C.tar,.055,13)
    }
    for(const p of windows)if(p.face===face){
      const {u,y,ww,hh,base,live,boarded}=p
      g.box(-u,y,.074,ww,hh,.062,C.tar,13)
      panel(g,-u,y+.08,.126,ww-.15,hh-.16,live?tint(base,.79):C.glass,live?1:59)
      g.box(-u,y,.142,.074,hh,.041,trim,13)
      g.box(-u,y+hh*.738,.142,ww,.063,.042,trim,13)
      g.box(-u,y-.038,.103,ww+.08,.087,.193,zinc,3)
      if(!boarded&&['family','lounge','reception','records','bunk','laundry','kitchen','grocer','books','parcel'].includes(shop.role)){
        const plant=-u+(shop.i%2?1:-1)*ww*.183
        if(![...ends,...intervals(furnishings,.576)].some(([a,b])=>plant>a-.398&&plant<b+.398))
          plants.push(g.local(plant,.206,0,y+.053))
      }
      if(shop.role==='chapel'&&face%2){
        details.chapelWindow(g.local(-u,0,0,y),ww,hh)
      }else if(boarded){
        for(let k=0;k<3;k++)g.box(-u,y+.102+k*.412,.177,ww+.09,.279,.044,C.wood,13)
      }else if(!industrial&&['house','flats'].includes(shop.h.kind)){
        for(const sign of pair){
          const width=ww*(sign===1?.19:.12)
          const a=-u+sign*(ww-width)*.5
          g.box(a,y-.124,.153,width,hh+.24,.089,trim,13)
          if(['lounge','family','bunk','kitchen'].includes(shop.role))
            for(let j=-1;j<=1;j++)panel(g,a+j*width*.251,y-.095,.214,.032,hh+.169,tint(trim,j===0?.694:1.284),13)
        }
      }
    }
    for(const {face:side,u,bay} of shutters)if(side===face){
      const h=Math.min(3.44,top-.36)
      g.box(-u,.032,.141,bay,h,.119,C.tar,13)
      g.box(-u,.16,.221,bay-.32,h-.36,.082,slate,56)
      for(let y=.38;y<h-.19;y+=.254)g.box(-u,y,.267,bay-.34,.053,.039,C.iron)
      g.box(-u,h-.17,.204,bay+.21,.283,.392,trim,13)
      for(const sign of pair)g.box(-u+sign*(bay/2-.066),.06,.229,.153,h-.09,.201,oxide,13)
    }
    // Find a working stretch of wall in view of the trade. Respect the
    // partition returns, sill heights, cabinet backs and delivery doors.
    if(shop.role==='chapel')continue
    const reserved=[]
    sides.push({g,face,L,ends,intervals,reserved})
    const occupied=[...ends,...intervals(furnishings.filter(p=>fixture(p.name).height>1.381),1.144)]
    for(const p of windows)if(p.face===face&&p.y<2.946)occupied.push([-p.u-p.ww/2,-p.u+p.ww/2])
    for(const p of shutters)if(p.face===face)occupied.push([-p.u-p.bay/2,-p.u+p.bay/2])
    if(door)occupied.push([-door.pos-door.width/2,-door.pos+door.width/2])
    let a=-L
    for(const [b,c] of [...occupied,[L,L]].sort((p,q)=>p[0]-q[0])){
      if(b-a>1.963){
        const u=(a+b)/2,point=along(plate,face,-u,.562)
        const front=contains(cells[0],point)
        const score=(front?4:0)+(face===2?1.28:face?.53:0)+Math.min(3.92,b-a)
        backdrops.push({g,face,u,score,door,length:b-a,reserved})
      }
      a=Math.max(a,c)
    }
  }
  if(plants.length){
    const g=plants[shop.i%plants.length]
    g.box(0,-.071,0,.711,.077,.39,C.wood,13)
    details.ivy(g)
  }
  backdrops.sort((a,b)=>b.score-a.score)
  const used=new Set()
  for(const [index,{g,face,u,door,length,reserved}] of backdrops.entries()){
    if(!index){
      details.station(g.local(u,0),shop)
      if(length>2.759)details.bulkhead(g.local(1.128+u,0),2.304,shop.i%2===1)
    }else if(index===1)details.hooks(g.local(u,0),shop,length>2.232)
    else if(used.has(face)||!door&&face!==2)continue
    else if(length>2.12&&industrial&&door&&face!==0){
      g.prop('timecards',u+.32,1.453,.105,.979)
      g.prop('punch-clock',u-.456,1.577,.137,.592)
    }else wallBoard(g,u,.032,shop.i+face+2,trim)
    reserved.push([u-1.03,u+(!index&&length>2.759?1.37:1.03)])
    used.add(face)
  }
  if(sides.length)notices(shop,sides,furnishings)
}

// Workshops have half-height partitions. Span from bearing wall to
// bearing wall, including the pipes in the void above the partitions.
function ceiling(shop,plate){
  const {f,industrial,top,role}=shop,{w,d}=plate
  const g=f.local(0,0,w>d?half:0),L=Math.max(w,d),W=Math.min(w,d)
  const n=Math.ceil(L/3.47)
  for(let j=1;j<n;j++){
    const v=L*(j/n-.5)
    g.box(0,top-.212,v,W,.218,.183,industrial?slate:C.wood,13)
    if(industrial)for(const s of pair){
      const x=s*W*.34
      g.box(x,top-.383,v,.075,.201,.113,zinc,13)
      g.pipe([x,top-.32,v-.076],[x,top-.32,v+.076],.124,zinc,13,6)
    }
  }
  if(!industrial)return
  for(const s of pair)g.pipe([s*W*.34,top-.32,-L/2],[s*W*.34,top-.32,L/2],.092,s<0?oxide:slate,13,6)
  if(W*L>130&&top>4.82&&['motor','lathe','weld','timber','pump','repair'].includes(role)){
    const v=L*(1/n-.5)
    for(const s of pair)g.box(s*W*.431,top-.516,v,.27,.345,.278,C.tar,13)
    g.box(0,top-.763,v,W,.29,.369,oxide,13)
    g.box(0,top-.736,v,W,.064,.393,C.gold,13)
    g.prop('chain-hoist',W*.208,top-.713-2.39*.648,v,.648)
  }
}

function tiles(g,W,L,trim){
  const n=Math.ceil(W/.884),m=Math.ceil(L/.884),w=(W-.14)/n,d=(L-.14)/m
  for(let j=0;j<n;j++)for(let k=0;k<m;k++){
    const edge=j===0||k===0||j===n-1||k===m-1
    flat(g,(j-(n-1)/2)*w,(k-(m-1)/2)*d,w-.021,d-.021,
      edge?tint(trim,.74):tint(zinc,(j+k)%2?.713:.923),3/64,13)
  }
}

function finish(ctx,shop,cell,index){
  const {f,i,role,industrial,top}=shop,{x,z,w,d}=cell
  const {trim,light}=tenants[role]
  const g=f.local(x,z,w>d?half:0),L=Math.max(w,d),W=Math.min(w,d)
  const m=i+7*index,lamps=Math.max(1,Math.floor(L/5.46))
  for(let j=0;j<lamps;j++){
    const v=L*((j+.5)/lamps-.5)
    const tone=role==='chapel'&&j===0?1:
      (index||j)&&(m+j)%3!==0?[2,0,3,0][light]:light
    if(industrial||['care','pharmacy','laundry','fuel','records','relay','grocer'].includes(role))
      tube(ctx,g,0,v,top,Math.min(top-.29,3.744),tone,Math.min(W*.419,2.49))
    else pendant(ctx,g,0,v,top,2.919,tone,.273)
  }
  if(industrial){
    strip(g,0,0,Math.min(W*.36,2.34),L-.38)
    spill(g,.267*W,.284*L,1.53,1.24,C.tar,.064)
    if(['cold','fish','smoke','lathe','boiler','dairy','pump'].includes(role))
      drain(g,-.298*W,0,L*.678)
  }else{
    const wood=['family','lounge','bunk','kitchen','reception','chapel','books'].includes(role)
    if(wood)slats(g,0,0,W-.16,L-.13,tint(C.wood,.846))
    const width=Math.min(W*.466,2.76),length=Math.min(L*.611,5.07)
    // Plank, runner, binding and paper must survive the 1/64 m packed
    // vertex grid as separate surfaces, even at a grazing view.
    if(['laundry','care','pharmacy','grocer','fish','fuel','dairy'].includes(role))tiles(g,W,L,trim)
    else if(role==='chapel'){
      const small=shop.h.id==='S-033'
      runner(g.local(0,0,0,1/64),small?-2.416:0,0,small?1.31:1.785,L-1.61,C.plum)
      const u=small?-.536:0,v=-L/2+.078
      g.box(u,2.826,v,.129,1.921,.145,C.gold,13)
      g.box(u,4.026,v,1.024,.117,.097,C.gold,13)
    }else{
      runner(wood?g.local(0,0,0,1/64):g,0,0,width,length,trim)
      details.textile(g,width,length,role,wood?5/64:4/64)
    }
    if(role==='arcade'&&!index)details.bunting(g.local(0,-.284*L),W,top)
    scraps(g,-W*.252,L*.24,.68,3+m%4,C.cream,6/64)
  }
}

function rooms(ctx,shop){
  const {plate,cells,walls,ports}=floorPlan(shop)
  const {f,industrial,i}=shop
  const plot=ctx.plots.at(-1)
  plot.cells=cells.map(({x,z,w,d})=>[...ctx.world(f,x,z),w,d])
  plot.work=cells.map(({items,landings})=>{
    const {x,z}=items.find(p=>p.stand)?.stand||landings[0]
    return ctx.world(f,x,z)
  })
  // Compose photographs around the work itself. A reverse view may look
  // across a different room with a different task at the back of the shop.
  plot.targets=cells.map(({items})=>{
    const lead=tenants[shop.role].stock[0]
    const {x,z}=items.find(p=>p.name===lead)||items[0]
    return ctx.world(f,x,z)
  })
  for(const {x,z} of ports.slice(shop.doors.length))ctx.rows.aisles.push(ctx.world(f,x,z))
  // Keep the partitions in the opaque building batch. Furniture, dressed
  // windows and task lights only need a close-range draw.
  partitions(ctx,shop,walls)
  ctx.mesh.begin(1,'street interiors')
  if(shop.h.id==='K-031')return television.showroom(ctx,shop,plot,cells[0])
  lining(shop,plate,cells,walls)
  ceiling(shop,plate)
  const dressed=new Set()
  for(const [index,cell] of cells.entries()){
    finish(ctx,shop,cell,index)
    for(const [j,item] of cell.items.entries()){
      const {x,z,name,face}=item
      const g=f.local(x,z,face*half+PI)
      const part=fixture(name)
      ctx.hull(g,0,0,part.w,part.d,part.height)
      shade(g,0,0,part.w*.98,part.d*.95,.079)
      furnish(g,shop,name,i+17*index+5*j)
      if(name==='kiln'){
        g.pipe([0,2.833,0],[0,shop.top,0],.229,C.iron,13,9)
        for(const y of [2.834,shop.top-.147])g.pipe([0,y,0],[0,y+.115,0],.284,slate,13,9)
      }
      if(name==='altar')details.candles(g.local(0,-.332,0,1.047))
      if(!dressed.has(name)){
        details.tableLife(g,shop,name,i+17*index+5*j)
        dressed.add(name)
      }
      if(part.reach){
        const selection=industrial?['Service','WeaponCase','Works','Tackle','Freight','Works','Utility']:
          ['Effects','Suitcase','Rations','Signal','Duffel','Cash','Medic']
        ctx.site(g,[part.reach,part.d/2+1.02],[part.reach,.06,.890625],selection[i%selection.length],
          industrial?'Tool counter':'Front counter')
      }
    }
  }
}
module.exports={rooms,floorPlan}
