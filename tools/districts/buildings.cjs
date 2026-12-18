// Generate all appointed buildings from the same plans as the pin viewer.
// Coordinates of each plan start at the upper left. The entry camera faces -v.
'use strict'
const {C,convert,tint}=require('./mesh.cjs')
const W=require('../../design/maps/walk.js')
const {frontage}=require('./frontage.cjs')
const {church:chapel,yard,farm,store,landmark}=require('./landmarks.cjs')
const {fitting}=require('./elevations.cjs')
const {press,wallPanel,fittings}=require('./fittings.cjs')
const {fixture,deck,shelves}=require('./room-furniture.cjs')
const {kestrel}=require('./kestrel-rooms.cjs')
const {silt}=require('./silt-rooms.cjs')
const PI=Math.PI,rad=PI/180
const pools={K01:'Cooler',K02:'Duffel',K03:'Utility',K04:'Freight',K05:'Service',K06:'Vault',
  K07:'Cash',K08:'Drum',K09:'Duffel',K10:'Suitcase',K11:'Medic',K12:'Utility',
  S01:'Utility',S02:'Produce',S03:'Duffel',S04:'Suitcase',S05:'Vault',S06:'Service',
  S07:'Duffel',S08:'Service',S09:'Medic',S10:'Duffel',S11:'Freight',S12:'Cooler'}
const supplies=['Works','Works','Effects','Signal','Works','Works','Signal','Works','Signal','Rations','Clinic','Works',
                'Works','Works','Votive','Effects','Works','Works','Effects','Works','Clinic','Effects','Signal','Rations']
function furniture(ctx,pin,f,plan,upper,contents,top){
  const {hull}=ctx
  const church=pin.id==='S07'||pin.id==='S03'
  let washLight=false
  for(const [i,[k,x,z,w,d]] of plan.objects.entries()){
    const X=x+w*.5,Z=z+d*.5
    const flat=w>=d,L=Math.max(w,d),D=Math.min(w,d)
    const g=f.local(X,Z,flat?0:PI/2)
    if(!upper&&pin.id==='S04'&&i===1){
      require('./switchboard.cjs').live(ctx,g.local(0,0,0,.03125),'parlour')
      continue
    }
    if(k==='stair'){
      // A stairwell goes to the adjacent storey with the use key.
      g.box(0,.032,0,L,.036,D,C.ink,3)
      const n=Math.max(5,Math.ceil(L/.35))
      for(let j=0;j<n;j++){
        const u=L*((j+.5)/n-.5),step=(upper?1-j/n:j/n)*.21
        g.box(u,.058,0,L/n-.012,step+.033,D-.04,C.iron,3)
        g.box(u-L/n*.5+.045,step+.095,0,.065,.012,D*.98,j===0||j===n-1?C.mint:C.gold,j%3?0:1)
      }
      for(const sign of [-1,1]){
        const v=sign*(D*.5-.05)
        g.pipe([-.45*L,.7,v],[.45*L,1.05,v],.049,C.gold)
        for(let j=-1;j<=1;j++)g.pipe([j*.45*L,0,v],[j*.45*L,.875+j*.175,v],.05,C.iron)
      }
      ctx.lamp(g,0,0,2.381,2)
      continue
    }
    if(k==='wall'){
      g.box(0,0,0,L,top,D,C.smoke,56)
      g.box(0,1.04,0,L,.17,D+.04,i%2?C.rust:C.iron)
      if(L>3)g.poster(.22*L,1.34,D/2+.022,1.02,1.39,(i+pin.i*3)%24)
      hull(f,X,Z,w,d,top)
      continue
    }
    if(k==='water'){
      // Water or a fenced-off void above the hall, as marked in the plan.
      g.box(0,.034,0,L,.054,D,upper?C.ink:C.water,upper?0:6)
      for(const s of [-1,1])for(const far of [false,true]){
        const span=far?D:L,h=g.local(far?s*(L-.13)/2:0,far?0:s*(D-.13)/2,far?PI/2:0)
        for(let j=0;j<=Math.ceil(span/2);j++)
          h.box(-span/2+span*j/Math.ceil(span/2),.04,0,.068,1.12,.068,C.iron)
        for(const y of [.53,1.1])h.box(0,y,0,span,.06,.08,y>1?C.gold:C.iron)
      }
      hull(f,X,Z,w,d,.17)
      continue
    }
    if(k==='drum'&&pin.id==='K06'&&!upper){
      press(ctx,f)
      continue
    }
    if(k==='drum'&&pin.id==='K03'){
      const angle=x<4?-PI/2:PI/2
      const base=f.local(X,Z,angle,.03125)
      for(let j=0;j<2;j++){
        fitting(ctx,base,'washers',0,1.293*j,0,0,{width:1.062})
        base.box(0,1.29*j,-.611,1.812,1.31,.418,C.tar,3)
      }
      hull(f,X,Z,1.53,1.946,2.599)
      // One ceiling tube for the whole row. A lamp in the glass of
      // each machine burned out both the doors and the wet floor.
      if(!washLight){
        ctx.lamp(base,0,1.648,3.027,2)
        washLight=true
      }
      continue
    }
    const list=contents.filter(({xyz:[u,v]})=>u>=x&&v>=z&&u<=x+w&&v<=z+d)
    const level=val=>Math.round(val*64)/64
    const t=list.length?Math.min(...list.map(a=>level(a.xyz[2]))):church&&k==='work'?.47:k==='rack'?1.25:.86
    if(fixture(ctx,pin.id,upper,f,plan.objects[i],i,list,t,top))continue
    if(k==='work'&&church&&pin.id==='S07'&&upper){
      hull(f,X,Z,3.261,1.013,3.79)
      continue
    }
    if(k==='work'&&church&&!upper&&z>=5&&!list.length){
      const n=L>6.733?2:1
      for(let j=0;j<n;j++){
        const u=(j+.5-n*.5)*3.394
        g.prop('pew',u,.03125,0,1,PI)
        if((i+j)%3===1)g.prop('hymnal',u+.35,.505,-.068,1,-.136)
      }
      hull(f,X,Z,w,d,1.061)
      continue
    }
    if(k==='work'&&church&&!upper&&z<5&&!list.length){
      g.prop('altar',0,.031,0)
      g.prop('candles',-1.015,1.046,0)
      g.prop('hymnal',.117,1.042,0)
      hull(f,X,Z,3.102,.941,1.046)
      continue
    }
    if(k==='rack'&&!list.length&&L>3.62&&D>2.817&&pin.id==='K05'){
      fitting(ctx,g,'rolls',0,.031,0)
      hull(f,X,Z,flat?3.39:2.56,flat?2.56:3.39,1.682)
      continue
    }
    // One sill at the height of the lower find. A second high find has a
    // separate plinth. Wall-adjacent slots are reachable from the open side.
    deck(g,pin.id,L,D,t,k,upper)
    for(const {xyz:[u,v,y]} of list)if(level(y)>t+.012)
      f.box(u,t,v,.51,level(y)-t,.52,C.wood,13)
    let high=t
    if(church&&k==='work'&&z<5){
      g.prop('candles',L*.302,t,0)
      g.prop('hymnal',pin.id==='S07'?-.693:0,t,0)
      for(const u of [-.42,.42])g.box(u*L,.059,.5*D-.031,.091,t-.052,.162,C.gold,13)
    }
    if(k==='rack'&&!list.length){
      high=shelves(g,pin.id,L,D,t,top,i)
    }else if(church&&z>=5&&k==='work'){
      // A snapped backrest leaves a clear reach to the bag. The satchel
      // in the parish is halfway along a double pew. The two usher seats
      // in the chapel are missing their aisle ends instead.
      const gap=list[0].xyz[0]-X
      for(const [l,r,s] of [[-L/2,gap-.819,-1],[gap+.819,L/2,1]]){
        if(r-l<.464)continue
        const u=(l+r)/2
        g.box(u,t,D*.44,r-l,.539,.103,C.wood,13)
        g.box(u,t+.524,D*.44,r-l+.067,.075,.128,C.iron,13)
        g.box(s*(L/2-.071),t,0,.135,.398,D,C.wood,13)
        hull(g,u,D*.44,r-l+.067,.128,.596,t)
        hull(g,s*(L/2-.071),0,.135,D,.398,t)
      }
    }
    hull(f,X,Z,w,d,high)
  }
}
function building(ctx,pin,index){
  const {mesh,rows,hull,lamp,site,quote,world}=ctx
  const {building:h,location:loc,id}=pin,num=loc?+loc.id.slice(1):-1
  const walk=W.trace(pin)
  const top=['K05','K06','K09','S02','S12'].includes(id)?6.85:['K07','S06'].includes(id)?3.8:4.85
  const colour=[C.blue,C.rose,C.mint,C.gold]
  const tone=({K03:2,K04:1,K06:1,S07:1,S04:1,S09:1})[id]??(pin.i+(ctx.key==='K'?0:2))%4
  const glow=colour[tone]
  const theta=h.angle*rad+walk.plans[0].turn*PI/2
  const floor=walk.plans.map((p,i)=>mesh.frame(i?110+index*100:h.x,i?675:h.y,theta).local(-p.w/2,-p.h/2))
  ;(ctx.roomsForView??=[]).push({walk,floor})
  const f=floor[0]
  ctx.footprint(h,'interior',walk.plans.length,top,id)
  if(id==='S11'){
    mesh.begin(0,'ferry coats')
    require('./switchboard.cjs').live(ctx,f.local(3.055,13.161,PI,.03125),'oilskins')
  }
  if(num>=0)rows.rooms[num]=[...convert(h.x,h.y),h.h,h.w,top,quote(loc.name)]
  rows.cameras.push([convert(pin.x,pin.y),world(f,...walk.start),(pin.direction-90)*rad,theta-PI/2,quote(pin.name),quote(pin.room)])
  for(const [i,plan] of walk.plans.entries()){
    const {w,h:d,doors}=plan,g=floor[i],peak=i?3.91:top
    mesh.begin(0,i?'upper and cellar':'hall')
    if(i||num<0)rows.cover.push([...world(g,w/2,d/2),w,d,Math.sin(theta),Math.cos(theta)])
    // The narrow return behind the barrels is off the shop's main
    // walk. Keep the turn in room coordinates as the building rotates.
    if(!i&&id==='S10')rows.aisles.push(world(g,.57,7.56),world(g,.8,8.1),
      world(g,.8,11.2),world(g,.8,14.85))
    for(const {pt} of walk.links)rows.aisles.push(world(g,...pt))
    for(const way of [...walk.links,...walk.ways,...walk.pickups]){
      for(const pt of way.path[i])rows.aisles.push(world(g,...pt))
    }
    const flooded=!i&&id==='S07'
    const iron=!i&&['K02','K06','K08','K12','S05','S06','S08','S09','S11','S12'].includes(id)
    const timber=id==='K05'||!i&&['S01','S02','S04','S10','S11'].includes(id)
    g.box(w/2,-.09,d/2,w,timber?.105625:.12125,d,flooded?C.water:iron?[.262,.291,.337]:C.smoke,flooded?6:iron?72:11)
    g.box(w/2,peak,d/2,w+.5,.32,d+.5,C.tar,3)
    for(let u=1;u<w;u+=4.4){
      if(!i&&(chapel(id)||farm(id)||id==='S01'||id==='S10'))continue
      g.box(u,peak-.22,d/2,.15,.25,d,C.iron,3)
      if(u+1.6<w)for(let v=2;v<d;v+=5.6){
        g.box(u+.55,peak-.16,v,.34,.17,2.27,C.tar,13)
        g.box(u+.55,peak-.19,v,.195,.04,2.12,(Math.floor(v+u)%4)?glow:C.smoke,1)
        if(id!=='K07'&&Math.round(u/4.4)%2===0&&Math.floor(v+u)%4)
          lamp(g,u+.55,v,Math.min(peak-.32,3.8),tone)
      }
    }
    const sides={S:[w/2,d,0,w],E:[w,d/2,-PI/2,d],N:[w/2,0,PI,w],W:[0,d/2,PI/2,d]}
    for(const [name,[x,z,turn,L]] of Object.entries(sides)){
      const a=g.local(x,z,turn)
      // E runs backwards along v, N backwards along u.
      const openings=doors.map((door,j)=>({...door,j,u:(door.at-L/2)*('EN'.includes(name)?-1:1)}))
          .filter(b=>b.side===name).sort((a,b)=>a.u-b.u)
      const wall=(start,end)=>{
        if(end-start<.01)return
        const u=(end+start)/2,size=end-start
        a.box(u,0,0,size,peak,.3,i?C.iron:chapel(id)||farm(id)?C.wood:C.smoke,
          chapel(id)||farm(id)?57:yard(id)?56:store(id)?54:55)
        a.box(u,.11,0,size,.37,.336,C.iron,3)
        a.box(u,1.08,0,size,.133,.338,tint(glow,.46))
        hull(a,u,0,size,.30,peak)
        wallPanel(ctx,id,name,a.local(u,0),size,peak,glow,(pin.i+(name==='S'?0:8)+Math.round(start+L/2))%24,!!i)
      }
      let last=-L/2
      for(const o of openings){
        const {u,width,j}=o
        wall(last,u-width/2);last=u+width/2
        if(!i)ctx.threshold(a,u,width,num>=0&&j<2?num*2+j:-1)
        const z0=i?0:2.91
        a.box(u,z0,0,width,peak-z0,.30,i?C.iron:C.smoke,3)
        hull(a,u,0,width,.30,peak-z0,z0)
        if(i){
          a.box(u,.032,-.184,width-.08,2.78,.13,C.tar,3)
          a.box(u,1.55,-.26,width*.48,.45,.03,C.glass,0)
          a.box(u,1.05,-.265,width*.72,.055,.044,C.gold)
          const [e,,s]=f.pt(...[W.doorPoint(plan,o,-1.36)[0],0,W.doorPoint(plan,o,-1.36)[1]])
          const at=world(g,...W.doorPoint(plan,o,.85))
          rows.links.push([at,convert(...ctx.near(e,s,.48,6)),quote(o.label),1.33])
        }else if(j<2&&num>=0){
          rows.doors[num*2+j]=[...world(a,u,0),num,Math.abs(Math.cos(a.theta))>.5,width]
        }
        for(const sign of [-1,1]){
          a.box(u+sign*(width/2+.09),0,0,.16,3.16,.52,C.tar,3)
          a.box(u+sign*(width/2+.09),1.73,0,.089,.81,.539,glow,1)
        }
        a.box(u,2.93,0,width+.52,.32,.6,C.ink,13)
        a.box(u,3,0,width-.08,.105,.63,glow,1)
        if(!i&&j===0&&!chapel(id)&&id!=='K03'&&id!=='S10'){
          a.box(u,3.38,.86,width+2,.16,2.2,C.iron,3)
          a.box(u,3.34,1.9,width+1.93,.081,.18,glow,1)
        }
        lamp(a,u,i?-1:.68,2.69,tone)
      }
      wall(last,L/2)
    }
    furniture(ctx,pin,g,plan,i,i?[]:walk.pickups,peak)
    fittings(ctx,id,g,plan,peak,i)
    if(ctx.key==='K')kestrel(ctx,id,g,peak,i)
    else silt(ctx,id,g,peak,i)
    if(!i)landmark(ctx,pin,f,plan,peak,glow)
  }
  for(const {pt} of walk.links)for(const i of [0,1])
    rows.links.push([world(floor[i],...pt),world(floor[1-i],...pt),quote(walk.plans[1-i].name),1.56])
  for(const {kind,pt,xyz,label} of walk.pickups){
    const container=kind==='Case',rare=kind==='Relic'
    const forced=container?({0:0,1:30,3:31})[num]:undefined
    const pool=container?pools[id]:supplies[pin.i+(ctx.key==='S'?12:0)]
    const slot=site(f,pt,xyz,pool,label,forced)
    if(rare)rows.prizes.push([slot,loc.relic,Math.round(100*loc.chance)])
  }
}
function buildings(ctx){
  // Register a footprint while emitting its geometry. The collision audit,
  // plan tint and entrance overlay all use these exact local frames.
  ctx.plots=[]
  ctx.rows.thresholds=[]
  ctx.footprint=(h,access,floors,ceiling,pin)=>{
    const {x,y:z,w,h:d,angle,id,kind}=h
    ctx.plots.push({id,x,z,w,d,angle,kind,access,floors,ceiling,pin,doors:[],start:ctx.mesh.offset()})
  }
  ctx.threshold=(f,u,width,gate=-1)=>{
    const [x,,z]=f.pt(u,0,0)
    const [nx,,nz]=f.normal([0,0,1])
    const lot=ctx.plots.at(-1)
    lot.doors.push([x,z,nx,nz,width,gate])
    ctx.rows.thresholds.push([convert(x,z),[nz,-nx],width,gate])
  }
  function end(){ctx.plots.at(-1).end=ctx.mesh.offset()}
  let n=0
  for(const p of ctx.pins){
    building(ctx,p,n)
    end()
    if(W.trace(p).plans.length>1)n++
  }
  for(const [i,h] of ctx.b.plan.houses.filter(h=>!h.camera).entries()){
    frontage(ctx,h,i)
    end()
  }
}
module.exports={buildings}
