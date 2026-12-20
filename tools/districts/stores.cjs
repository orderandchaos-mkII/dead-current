// Quartermaster's register. The weapons manifest is by property, never a
// global container roll. Keep the long cases behind patrols or at nest edges.
// Extra gear goes on existing counters first. Narrow stockrooms can use a
// wall bracket. All points are appended *after* jobs, caches and boot hinges.
'use strict'
const assert=require('node:assert/strict')
const {C}=require('./mesh.cjs')
const {survey}=require('./shelves.cjs')
const {pair,slate,zinc,ochre}=require('./room-kit.cjs')
const manifest={
  K:{
    WeaponCrate:'K02 K04 018 E19 E41 113 126',
    Pod:'013 037 096 E50',
    WeaponCase:'020 023 028 040 051 056 060 064 074 078 085 103 116 118 127 134 E12 E21 E22 E28 E46',
    RackGun:'019 050 059 067 084 129 E31 047 081',
    WallGun:'024 049 052 057 061 065 117 079 E10 E14 K03 E17',
    BenchGun:'016 012 058 076 089 133 E20 082 086 102 130 E06 K08 K10 K12 E29 K06 K11'
  },
  S:{
    WeaponCrate:'S02 S07 016 032 E04 076 E29 E31',
    Pod:'027 106 E02 E35',
    WeaponCase:'014 029 043 052 060 063 066 067 072 081 085 090 098 105 112 E12 E20 E25 E36 E42 E46',
    RackGun:'025 061 065 086 054 E16 E39 S06 084',
    WallGun:'015 030 049 056 075 083 107 E06 E26 035 E44 E27',
    BenchGun:'017 E34 042 062 064 068 082 S08 E21 E23 S09 E30 E32 E38 E45 E52 S05 S12 E33'
  }
}
const stock={
  stores:'Works Watch Effects',watch:'Watch Clinic Rations',bunk:'Effects Watch Rations',
  motor:'Works Watch Works',repair:'Works Signal Effects',weld:'Works Watch Works',
  radio:'Signal Works Signal',relay:'Signal Watch Works',video:'Signal Effects Signal',
  arcade:'Effects Signal Rations',records:'Effects Signal Watch',press:'Signal Works Effects',
  clinic:'Clinic Effects Clinic',care:'Clinic Clinic Rations',pharmacy:'Clinic Clinic Effects',
  grocer:'Rations Rations Works',fish:'Rations Works Rations',smoke:'Works Rations Effects',
  family:'Rations Effects Clinic',kitchen:'Rations Clinic Rations',dairy:'Rations Works Effects',
  canteen:'Rations Rations Effects',chapel:'Votive Effects Votive',lounge:'Effects Rations Signal',
  farm:'Works Rations Watch',net:'Works Rations Effects',grain:'Rations Works Effects',
  office:'Effects Signal Clinic',books:'Effects Signal Votive',parcel:'Signal Effects Works',
  waiting:'Effects Rations Clinic',reception:'Signal Clinic Effects',laundry:'Works Clinic Effects',
  boiler:'Works Watch Signal',lathe:'Works Signal Watch',pump:'Works Signal Works',
  cold:'Rations Works Watch',timber:'Works Rations Watch',fuel:'Works Signal Effects'
}
const trade={
  K:['cold','stores','grocer','relay','farm','lathe','pump','pump','stores','radio','watch','motor'],
  S:['timber','farm','chapel','reception','pump','boiler','chapel','timber','watch','care','stores','cold']
}
const small={
  Clinic:'Medic',Rations:'Cooler',Watch:'Utility',Works:'Service',Signal:'Utility',
  Votive:'Tackle',Effects:'Cash'
}
const labels={Clinic:'Medical supplies',Rations:'Provisions',Works:'Workshop supplies',
  Signal:'Electronics',Watch:'Patrol supplies',Effects:'Personal effects',Votive:'Offering',
  BenchGun:'Weapon bench',RackGun:'Weapon rack',WallGun:'Loose weapon',Rounds:'Spare rounds'}
const gap=(p,q)=>Math.hypot(p.x-q.x,p.z-q.z)
const spots=rows=>rows.map(([a,b])=>({x:500-b,z:275+a}))
function sentries(rows){
  return spots([rows.doors[0],rows.rooms[1],rows.doors[4],rows.rooms[3],
    ...rows.nests,...rows.watches.map(([post])=>post)])
}
function reach(rows){
  // Use the footprint hulls, including furniture. A top may be visible
  // behind glass or on the far side of a grille without being reachable.
  const cells=new Map()
  const bucket=(x,z)=>(Math.floor(z/4)*2048+Math.floor(x/4))
  for(const [a,b,w,d,,base] of rows.blocks){
    if(base)continue
    const x=500-b,z=275+a
    const lo=Math.floor((x-d/2-.51)/4),hi=Math.floor((x+d/2+.51)/4)
    for(let j=Math.floor((z-w/2-.51)/4);j<=Math.floor((z+w/2+.51)/4);j++)
      for(let i=lo;i<=hi;i++){
        const k=j*2048+i
        if(!cells.has(k))cells.set(k,[])
        cells.get(k).push({x,z,w:d/2,d:w/2})
      }
  }
  return (x,z,r)=>!(cells.get(bucket(x,z))||[]).some(b=>Math.abs(b.x-x)<b.w+r&&Math.abs(b.z-z)<b.d+r)
}

function bracket(g,h,back){
  // A small folded steel shelf, two angle irons and fixing plates.
  const d=back+.18
  g.box(0,h-.041,(.18-back)/2,.55,.041,d,slate,13)
  g.box(0,h-.069,.157,.55,.069,.049,zinc,13)
  for(const s of pair){
    const a=s*.202
    g.box(a,h-.29,-back,.064,.27,.072,C.iron,13)
    g.pipe([a,h-.268,-back],[a,h-.049,.113],.026,slate,13,4)
  }
}
function rack(g,h,back){
  // Deep drip tray, open column for the frame, rubber rest and two pegs.
  g.box(0,h,-back+.016,.833,1.438,.086,slate,13)
  g.box(0,h+.094,-back+.087,.726,1.277,.061,C.tar,13)
  for(let i=0;i<10;i++)g.box(0,h+.182+i*.12,-back+.127,.632,.026,.021,C.iron)
  // A continuous rubber lining joins the two rails. Its front face
  // stops even narrow receivers exactly 12.5 cm behind the socket.
  g.box(0,h+.168,-.143,.336,1.17,.036,C.tar,13)
  for(const s of pair){
    g.box(s*.115,h+.186,-(back+.017)/2,.048,1.15,back-.273,slate,13)
    g.box(s*.376,h,-back*.5,.058,1.433,back+.127,zinc,13)
    g.box(s*.196,h+.531,-back*.5,.046,.053,back+.106,ochre,13)
  }
  g.box(0,h+.025,-back*.5,.844,.098,back+.317,C.iron,13)
  g.box(0,h+.123,-back*.5,.748,.049,back+.241,C.ink,13)
  g.box(0,h+1.394,-back*.5,.868,.091,back+.29,C.iron,13)
  g.box(0,h+1.369,-.02,.501,.024,.058,C.mint,1)
  // Yellow release catches and an inventory strip on the hood.
  for(const s of pair)g.box(s*.376,h+.493,.077,.077,.179,.059,ochre,13)
  g.box(-.223,h+1.407,.155,.302,.066,.034,C.cream,13)
  for(let i=0;i<5;i++)g.box(-.333+.047*i,h+1.415,.18,.023,.052,.019,C.ink,13)
  return h+.172
}

function backboard(g,h,back){
  // A scuffed kick plate fixed to the wall. The leaning barrel kisses
  // its front face at -3/16m. No unsupported rifle when the trim changes.
  const depth=back-.1875+.032
  g.box(0,h,-.1875-depth/2,.403,.953,depth,slate,13)
  for(const s of pair){
    g.box(.181*s,h+.044,-.188,.036,.865,.033,C.iron,13)
    for(const y of [.104,.857])
      g.pipe([.181*s,h+y,-.185],[.181*s,h+y,-.146],.025,zinc,13,6,.025,true)
  }
  g.box(0,h+.889,-.179,.313,.042,.032,C.tar,13)
  for(let j=-1;j<=1;j++)g.box(.076*j,h+.894,-.152,.058,.034,.029,ochre,13)
}

function furnish(ctx,p,clear,special,anchors,exits,n){
  const {rows,mesh}=ctx
  const {counters,walls}=survey(mesh,p,clear)
  const y=p.angle*Math.PI/180,c=Math.cos(y),s=Math.sin(y)
  const used=[]
  for(const [,,,u,,v,,pool] of rows.sites){
    const x=500-v,z=275+u,a=x-p.x,b=z-p.z
    if(Math.abs(a*c+b*s)<p.w/2&&Math.abs(b*c-a*s)<p.d/2)
      used.push({x,z,r:pool==='Pool::WeaponCrate'?.97:.68})
  }
  const existing=used.length
  const role=p.pin?trade[ctx.key][Number(p.pin.slice(1))-1]:p.role
  const supplies=(stock[role]||'Effects Works Signal').split(' ')
  const size=p.w*p.d
  const target=p.pin?(size>=270?8:6):size<54?3:size<138?4:size<255?5:6
  let mounted=false
  function fixture(pt){
    if(!mounted)mesh.begin(1,'salvage fittings')
    mounted=true
    return mesh.frame(pt.x,pt.z,pt.yaw)
  }
  function add(pt,pool,r,h=pt.height){
    const f=mesh.frame(pt.x,pt.z,pt.yaw)
    const slot=ctx.site(f,[0,Math.hypot(pt.a-pt.x,pt.b-pt.z)],[0,0,h],pool,labels[pool])
    used.push({...pt,r})
    return slot
  }
  function choose(options,fit,r,spread=5){
    let best=null,score=-1
    for(const t of options){
      if(!fit(t))continue
      let room=spread
      for(const q of used)room=Math.min(room,gap(t,q)-r-q.r)
      if(room<.156)continue
      let rank=room+.156*Math.min(gap(t,p),6)-.074*Math.abs(t.edge-6)
      if(t.back)rank-=Math.abs(t.back-r)*1.7
      else rank+=.5-Math.abs(t.height-.84)
      if(rank>score){best=t;score=rank}
    }
    return best
  }
  if(special){
    const large=special==='WeaponCrate',long=large||special==='Pod'
    const gun=special.endsWith('Gun')
    let kind=special
    let q,r
    if(gun){
      if(kind==='BenchGun'){
        q=choose(counters,t=>t.gun&&t.height>.63,.68)
        if(!q)kind='RackGun'
      }
      if(kind==='RackGun'){
        q=choose(walls,t=>t.rack&&t.back>=.329&&t.back<.59,.529)
        if(!q)kind='WallGun'
      }
      if(kind==='WallGun')q=choose(walls,t=>t.back>=.22&&t.back<.37,.36)
      r=kind==='WallGun'?.36:kind==='BenchGun'?.68:.53
    }else if(long){
      r=.819
      q=choose(walls,t=>(large?t.wide:t.rack)&&t.back>.433&&t.back<.73&&
        (!large||anchors.some(a=>gap(t,a)<31)&&exits.every(a=>gap(t,a)>93)),r)
    }else{
      r=.44
      q=choose(counters,t=>t.case&&t.height<1.097,r)||choose(walls,t=>t.case&&t.back>=.37&&t.back<.64,r)
    }
    assert.ok(q,p.id+' cannot support '+special)
    let h=q.height
    if(kind==='RackGun'){
      const f=fixture(q)
      h=rack(f,q.height,q.back)
      ctx.hull(f,0,-q.back/2,.84,q.back+.119,1.455)
    }else if(kind==='WallGun')backboard(fixture(q),q.height,q.back)
    add(q,kind,r,h)
    if(kind==='BenchGun'){
      const ammo=counters.find(t=>Math.abs(t.height-h)<.001&&gap(t,q)<1.1&&gap(t,q)>.762&&
        Math.abs(Math.sin(q.yaw)*(q.x-t.x)-Math.cos(q.yaw)*(q.z-t.z))<.215&&
        used.every(b=>gap(t,b)>b.r+.245||b===used.at(-1)))
      if(ammo)add(ammo,'Rounds',.132)
    }
  }
  // One real container, then independently rolled finds on different
  // fixtures. A closed shopfront has no survey and never enters this pass.
  let placedBox=!!existing||!!special&&!special.endsWith('Gun')
  let shelfCount=0
  for(let j=0;used.length<target&&j<target;j++){
    const pool=supplies[(j+n)%supplies.length]
    if(!placedBox){
      const model=small[pool],wide=model==='Cooler'
      const q=choose(counters,t=>(wide?t.case:t.box)&&t.height<1.161,.416)||
        choose(walls,t=>(wide?t.case:true)&&t.back>=.36&&t.back<.627,.433)
      if(q){
        add(q,model,.43)
        placedBox=true
        continue
      }
    }
    const t=choose(counters,()=>true,.195)
    if(t)add(t,pool,.195)
    else{
      if(shelfCount===2)break
      const side=choose(walls,t=>t.back>=.22&&t.back<.404,.37)
      if(!side)break
      const h=[.78125,1.046875,.921875][(j+n)%3]
      bracket(fixture(side),h,side.back)
      add(side,pool,.37,h)
      shelfCount++
    }
  }
  return {plot:p.id,existing,total:used.length,brackets:shelfCount}
}
function stockRooms(ctx){
  const {key,rows,plots}=ctx,clear=reach(rows)
  const anchors=sentries(rows),exits=spots(rows.exits)
  const schedule=new Map()
  for(const [pool,list] of Object.entries(manifest[key]))
    for(const suffix of list.split(' ')){
      const id=suffix.startsWith(key)?suffix:key+'-'+suffix
      assert.ok(!schedule.has(id),'Duplicate weapons station '+id)
      schedule.set(id,pool)
    }
  ctx.stock=plots.map((p,n)=>{
    const id=p.pin||p.id
    if(p.id==='K-031'){
      for(const [f,x,z,h,type] of ctx.vennStock)
        ctx.site(f,[x,1.31],[x,z,h],type,labels[type])
      return {plot:p.id,existing:0,total:ctx.vennStock.length,brackets:0}
    }
    const special=schedule.get(id)
    schedule.delete(id)
    return furnish(ctx,p,clear,special,anchors,exits,n)
  })
  assert.equal(schedule.size,0,'Unknown weapons station '+[...schedule.keys()])
  // Register outdoor yard crates, mechanic's boxes, coolers, produce crates
  // and watertight drums at the tail so existing job, luggage and boot slots stay fixed.
  const placed=rows.sites.map(([,,,a,,b])=>({x:500-b,z:275+a}))
  const offsets=[[0,1.05],[0,-1.05],[1.05,0],[-1.05,0],[.85,.85],[-.85,.85],[.85,-.85],[-.85,-.85],[0,1.4],[1.4,0],[-1.4,0],[0,-1.4]]
  const rayClear=(ax,az,ay,bx,bz,by)=>{
    const minX=Math.min(ax,bx)-.05,maxX=Math.max(ax,bx)+.05
    const minZ=Math.min(az,bz)-.05,maxZ=Math.max(az,bz)+.05
    const minY=Math.min(ay,by),maxY=Math.max(ay,by)
    for(const [ra,rb,rw,rd,rh,ry] of rows.blocks){
      const x=500-rb,z=275+ra
      if(x+rd/2<minX||x-rd/2>maxX||z+rw/2<minZ||z-rw/2>maxZ)continue
      if(ry+rh<minY||ry>maxY)continue
      for(let s=1;s<8;s++){
        const t=s/8,px=ax+(bx-ax)*t,pz=az+(bz-az)*t,py=ay+(by-ay)*t
        if(Math.abs(px-x)<=rd/2+.04&&Math.abs(pz-z)<=rw/2+.04&&py>=ry&&py<=ry+rh)return false
      }
    }
    return true
  }
  for(const {f,yOffset,pool} of ctx.yardContainers||[]){
    const [wx,,wz]=f.pt(0,0,0)
    if(!ctx.inBounds(wx,wz,2)||ctx.water(wx,wz))continue
    if(placed.some(p=>Math.hypot(p.x-wx,p.z-wz)<1.4))continue
    const ground=ctx.height(wx,wz)
    let chosen=null
    for(const [u,v] of offsets){
      const [ax,,az]=f.pt(u,0,v)
      if(!ctx.inBounds(ax,az,1.5)||ctx.water(ax,az))continue
      if(!clear(ax,az,.5)||Math.abs(ctx.height(ax,az)-ground)>.22)continue
      if(!clear(wx+(ax-wx)*.5,wz+(az-wz)*.5,.18)||!clear(wx+(ax-wx)*.75,wz+(az-wz)*.75,.28))continue
      if(!rayClear(ax,az,ground+1.52,wx+(ax-wx)*.49,wz+(az-wz)*.49,ground+yOffset+.12))continue
      if(!rayClear(ax,az,ground+1.52,wx,wz,ground+yOffset+.16))continue
      chosen=[u,v]
      break
    }
    if(!chosen)continue
    ctx.site(f,chosen,[0,0,ground+yOffset],pool,labels[pool]||pool)
    placed.push({x:wx,z:wz})
  }
  // Include the original authored armouries as well as the new schedule.
  for(const [,,,a,,b,,type] of rows.sites)if(type==='Pool::WeaponCrate'){
    const q={x:500-b,z:275+a}
    assert.ok(anchors.some(p=>gap(p,q)<31),'Unguarded weapons crate')
    assert.ok(exits.every(p=>gap(p,q)>93),'Weapons crate too near an exit')
  }
}
module.exports={stockRooms,sentries}
