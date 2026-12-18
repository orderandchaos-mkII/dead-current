// The telephone distribution is independent of the three-phase feeders.
'use strict'
const {C,PI,pair,tint,flat,panel,slate,zinc,oxide}=require('./room-kit.cjs')
const {wire}=require('./spans.cjs')
const {sample,separated,audit}=require('./cable-clearance.cjs')
const O=require('../../design/maps/structures.cjs')
const tar=[.044,.043,.065],creosote=[.186,.125,.124],copper=[.657,.301,.122]
// Pole centres in surveyed street coordinates. Branches share a pole at
// the corner. Longer approaches from the exchange run in buried ducts.
const routes={
  K:{
    'Seals Yard':[[175.5,284],[196,289.5],[220,290],[241,290],[262,289]],
    'Scale Row':[[220,290],[221,302.5],[222,329],[204,332.5],[180.5,330.5]],
    'Exchange':[[687.5,211],[699,222],[717,222],[734,207],[733,192]],
    'Exchange corner':[[799.5,257.5],[817,245.5],[821.5,231],[834,211]],
    'Relay':[[403,122.5],[403,137],[386.5,147],[367,148.5]],
    'Station':[[600.5,323],[625,320.5],[643,320.5],[663,308.5],[678.5,308]],
    'Clinic':[[597.5,393],[615,397],[636,396]]
  },
  S:{
    'Charcoal':[[206,139],[226,146],[244,154],[262.5,139.5],[275.5,162]],
    'Quay':[[176,359],[191.5,361],[214,368],[236,366.5]],
    'Tide':[[214,368],[200,379.5],[199,399],[181.5,404]],
    'Market':[[740,260],[752,261],[774,264],[792.5,266],[816,273],[837,279]],
    'High Street':[[816,273],[819,291.5],[800,289.5],[776.5,297],[767,303.5],[743,307]],
    'Ferry':[[546,402],[567,402.5],[585,405],[606,406]]
  }
}
const service={
  K:['K-024','K-029','K-031','K-032','K-099','K-102','K-E40','K-105',
    'K-047','K-049','K-E42','K-112','K-E48'],
  S:['S-014','S-017','S-021','S-046','S-E17','S-035','S-087','S-092',
    'S-094','S-095','S-100','S-104']
}
const gap=(p,q)=>Math.hypot(p.x-q.x,p.y-q.y)
function lid(g,x,z){
  flat(g,x,z,.614,.528,C.ink,.041,13)
  flat(g,x,z,.554,.461,slate,.068,13)
  for(let j=0;j<5;j++)flat(g,x,z+(j-2)*.075,.458,.032,C.tar,.089,13)
  for(const s of pair)flat(g,x+.146*s,z,.042,.084,zinc,.106,13)
}
function tail(f){
  // One old spur still hangs from the distribution box. The two loose
  // cores finish well above the footpath, nowhere near the power feed.
  const cable=[[.184,8.034,.289],[.742,7.839,.498],[1.175,7.223,.624],
    [1.138,6.14,.759],[.874,4.83,.827],[.913,3.914,.829]]
  for(let j=1;j<cable.length;j++)f.pipe(cable[j-1],cable[j],.043,tar,13,5)
  f.box(.913,3.787,.829,.102,.243,.108,oxide,13)
  for(const s of pair)f.pipe([.913,3.799,.829],[.913+.127*s,3.566,.878],.026,copper,13,5)
  return f.pt(.913,3.566,.878)
}
function bearer(f){
  f.box(0,8.633,0,1.349,.164,.14,tar,13)
  for(const s of pair){
    f.pipe([0,8.182,0],[s*.549,8.662,0],.041,zinc,13,4)
    f.pipe([s*.51,8.741,0],[s*.51,9.153,0],.054,slate,13,6,.062,true)
    for(const y of [8.854,9.09])f.pipe([s*.51,y,0],[s*.51,y+.061,0],.096,zinc,13,6)
  }
}
// Bisect the turn. The cables stay on their respective sides of the
// pole instead of running through it when a road turns a right angle.
function bearing(points,i){
  let dx=0,dz=0
  for(const s of pair){
    if(!points[i+s])continue
    const x=points[i+s][0]-points[i][0],z=points[i+s][1]-points[i][1]
    const scale=s/Math.hypot(x,z)
    dx+=scale*x;dz+=scale*z
  }
  return Math.atan2(dz,dx)-PI/2
}
function timber(f,n,feed){
  f.pipe([0,-.22,0],[0,9.452,0],.194,creosote,13,8,.126,true)
  f.pipe([0,9.392,0],[0,9.51,0],.168,tar,13,8,.149,true)
  for(const y of [.416,1.224,2.324,6.944,8.614,9.268])
    f.pipe([0,y,0],[0,y+.093,0],.216-y*.006,C.iron,13,8)
  if(feed){
    // Ribbed galvanised riser from a joint box in the pavement.
    lid(f,.304,.601)
    f.box(.169,-.032,.072,.168,2.465,.182,slate,13)
    f.pipe([.182,2.402,.081],[.151,7.429,.1],.052,tar,13,5)
    for(const y of [.165,1.286,2.232,3.742,5.701,6.981])f.box(.143,y,.066,.261,.069,.244,zinc,13)
  }
  bearer(f)
  f.box(0,1.641,.187,.258,.376,.055,tar,13)
  panel(f,0,1.677,.234,.211,.308,C.gold)
  for(let j=0;j<4;j++)panel(f,-.06+j*.036,1.742,.251,.019,j===n%4?.171:.108,tar)
  // Insulated terminal block. A loop of slack is left for re-jointing
  // the drop wires without splicing up the pole.
  f.box(0,7.335,.237,.46,.956,.289,tar,13)
  f.box(0,8.282,.241,.562,.092,.385,slate,13)
  for(let j=-2;j<=2;j++)f.box(.083*j,7.445,.404,.052,.692,.084,C.iron,13)
  for(const s of pair)f.pipe([.224*s,8.081,.21],[.326*s,8.438,.21],.047,tar,13,5)
  if(feed||n%3===1){
    const at=j=>[.453+.377*Math.sin(j*PI/6),7.622+.483*Math.cos(j*PI/6),.229+j*.008]
    for(let j=1;j<=12;j++)f.pipe(at(j-1),at(j),.046,tar,13,5)
    f.pipe([.189,8.148,.24],at(0),.042,tar,13,5)
    f.pipe(at(12),[.194,7.517,.274],.042,tar,13,5)
    f.box(.467,7.093,.304,.104,.147,.136,oxide,13)
  }
}

function kiosk(ctx,pad,posts,bill){
  const {id,x,z,theta}=pad
  const [u,v]=id==='call-post'?[0,-.229]:id==='dispatch'?[.676,-.63]:[-.526,-.526]
  const f=ctx.mesh.frame(x,z,theta,ctx.height(x,z)).local(u,v,PI)
  const [a,,b]=f.pt(0,0,.094)
  const [pole]=posts.slice().sort((l,r)=>gap(l,{x:a,y:b})-gap(r,{x:a,y:b}))
  pole.feed=true
  bill.ducts.push([pole.x,pole.y,a,b,id,pad.area])
  ctx.mesh.begin(0,'telephone ducts')
  // The service enters below ground, on the back of the cabinet. Keep
  // the receiver, pilot light and clear approach on the original face.
  lid(f,.201,.393)
  f.pipe([0,-.087,.083],[0,.964,.083],.057,slate,13,6)
  f.box(0,.746,.063,.244,.369,.155,tar,13)
  panel(f,0,.879,.164,.117,.056,C.cream)
  for(const y of [.134,.584])f.box(0,y,.083,.156,.044,.165,zinc,13)
}

function bracket(f){
  // Wall plate and bracket project just beyond the eave. The drip loop
  // leads back into a protected cable head fixed to the masonry.
  f.box(0,3.008,.063,.288,.815,.163,slate,13)
  f.box(0,3.681,.557,.097,.105,1.134,tar,13)
  f.pipe([0,3.114,.096],[0,3.746,1.096],.051,zinc,13,4)
  f.pipe([0,3.728,1.076],[0,5.949,1.076],.059,C.iron,13,6,.053,true)
  f.pipe([0,5.706,1.076],[0,5.871,1.076],.097,C.cream,13,6,.099,true)
  f.box(0,3.123,.134,.359,.408,.191,tar,13)
  wire(f,[0,5.806,1.076],[.137,3.464,.14],1.01,.029,tar,7)
}

function telegraph(ctx){
  const {key,mesh}=ctx,local=mesh.frame(0,0)
  const bill=ctx.telegraph={poles:[],links:[],drops:[],ducts:[],snapped:[]}
  const start=mesh.offset(),posts=[],poles=new Map(),spans=[]
  const buildings=[...ctx.plots,...ctx.frontages].map(h=>({id:h.id,x:h.x,y:h.z,w:h.w,h:h.d,angle:h.angle,doors:h.doors}))
  const roof=mesh.overhead()
  const conductors=[...ctx.distribution.spans,...ctx.transmission.spans]
  const uprights=ctx.distribution.poles.slice()
  function clear(p,q,r,skip){
    return !buildings.some(h=>h.id!==skip&&O.obstruct(h,p,q,r))
  }
  function passage(a,b,sag,r){
    const dx=b[0]-a[0],dy=b[2]-a[2],d=Math.hypot(dx,dy)
    const steps=Math.max(4,Math.ceil(d/.245))
    for(let j=0;j<=steps;j++){
      const t=j/steps,x=a[0]+dx*t,y=a[2]+dy*t
      const h=a[1]+(b[1]-a[1])*t-sag*4*t*(1-t)
      for(const n of [-r,0,r])if(roof(x+n*dy/d,y-n*dx/d)>h-.368)return false
    }
    return true
  }
  for(const [name,points] of Object.entries(routes[key])){
    let previous
    for(const [i,[x,y]] of points.entries()){
      let pole=poles.get(x+','+y)
      if(!pole){
        const theta=bearing(points,i)
        const f=mesh.frame(x,y,theta,ctx.height(x,y))
        if(!ctx.footprint(f,.684,.684)||!ctx.clear(x,y,.556)||roof(x,y)>2.4){
          previous=null
          continue
        }
        pole={x,y,f,feed:!i,n:0,index:posts.length}
        posts.push(pole)
        poles.set(x+','+y,pole)
      }
      if(previous&&clear(previous,pole,.97)){
        const a=previous,b=pole,d=gap(a,b)
        const sag=Math.min(.744,d*.028)
        // At a three-way junction the spur needs a separate crossarm.
        // Order the pins by projection on this span's normal, even if
        // the next pole faces the opposite way.
        const normal=Math.atan2(b.y-a.y,b.x-a.x)-PI/2
        const head=p=>{
          const turn=normal-p.f.theta
          return Math.abs(Math.cos(turn))<.52 || p.n>=2 ?
            p.f.local(0,0,turn,1.094) : p.f
        }
        const left=head(a),right=head(b)
        const eye=(f,x,fall)=>f.pt(Math.sign(Math.cos(f.theta-normal))*x,9.121-fall,0)
        const route=[]
        // The insulated bundle hangs beneath a messenger at the end
        // clamps. An extra circuit on the town trunk uses the other pin.
        for(const [side,fall,diameter] of [[-1,0,.028],[-1,.23,.047],[1,.175,.027]]){
          if(side===1&&['Clinic','Tide','Ferry','Relay','Quay'].includes(name))continue
          const p=eye(left,side*.51,fall),q=eye(right,side*.51,fall)
          const dip=fall===.23?sag:sag*.843
          if(passage(p,q,dip,.18))route.push({p,q,sag:dip,r:diameter,n:8})
        }
        if(route.length>=2&&route[0].r===.028&&route[1].r===.047){
          if(left!==a.f)a.spur=left
          if(right!==b.f)b.spur=right
          conductors.push(...route)
          a.n++;b.n++
          spans.push({a,b,route,name})
          bill.links.push([a.x,a.y,b.x,b.y,name,route.length])
        }else b.feed=true
      }else if(!previous||!pole.n)pole.feed=true
      previous=pole
    }
  }
  const connected=posts.filter(p=>p.n)
  for(const pad of ctx.pads)if(['booth','live-booth','dispatch','call-post'].includes(pad.id))
    kiosk(ctx,pad,connected,bill)
  for(const p of connected){
    const {f,x,y,feed,index}=p
    mesh.begin(0,'telephone poles')
    timber(f,index,feed)
    if(p.spur){
      f.pipe([0,9.388,0],[0,10.463,0],.125,creosote,13,7,.106,true)
      f.pipe([0,9.464,0],[0,9.588,0],.147,slate,13,7)
      bearer(p.spur)
    }
    uprights.push({p:f.pt(0,0,0),q:f.pt(0,p.spur?10.463:9.51,0),r:.156,n:1,sag:0})
    if(p.n===1&&((key==='K'&&x===367)||(key==='S'&&x===200&&y===379.5)))bill.snapped.push(tail(f))
    ctx.block(x,y,.416,.416,9.4+ctx.height(x,y))
    ctx.claim(f,.988,.988)
    bill.poles.push([x,y,f.pt(0,9.452,0)[1],p.n,+feed])
  }
  for(const {route} of spans){
    mesh.begin(0,'telephone cables')
    for(const {p,q,sag,r,n} of route)wire(local,p,q,sag,r,tar,n)
    const [upper,lower]=route
    for(const t of [.25,.5,.75]){
      const pin=w=>sample(w.p,w.q,w.sag,t)
      local.pipe(pin(upper),pin(lower),.034,slate,13,4)
    }
  }

  for(const id of service[key]){
    const h=buildings.find(b=>b.id===id)
    const root=mesh.frame(h.x,h.y,h.angle*PI/180),options=[]
    for(const pole of connected){
      if(gap(h,pole)>36||pole.served>=3)continue
      const p=O.local(h,pole)
      for(const face of [0,1,2,-1]){
        const w=face%2?h.h:h.w,d=face%2?h.w:h.h
        const outward=-Math.sin(face*PI/2)*p.x+Math.cos(face*PI/2)*p.y
        if(outward<d/2+2.92)continue
        const wall=root.local(0,0,face*PI/2).local(0,d/2)
        for(const s of pair)for(const u of [w/2-.881,w/2-1.493,w*.236]){
          const f=wall.local(s*u,0)
          const [x,,y]=f.pt(0,0,1.076),q={x,y}
          const length=gap(pole,q)
          if(length<4.5||length>27.2||!clear(pole,q,.394,id))continue
          if(h.doors.some(([a,b])=>Math.hypot(x-a,y-b)<2.301))continue
          const b=f.pt(0,5.806,1.076),sag=Math.min(.792,length*.035)
          for(const pin of pair){
            const a=pole.f.pt(.326*pin,8.431,.21)
            const drop={p:a,q:b,sag,r:.032,n:8}
            if(!passage(a,b,sag,.237)||!uprights.every(v=>separated(drop,v,.055))||
               !conductors.every(v=>separated(drop,v)))continue
            const score=Math.hypot(x-a[0],y-a[2])+Math.abs(w/2-.881-u)*2.236+2.54*(pole.served||0)
            options.push({score,f,pole,drop,x,y})
          }
        }
      }
    }
    if(!options.length)continue
    const {f,pole,drop,x,y}=options.sort((a,b)=>a.score-b.score)[0]
    mesh.begin(0,'telephone drops')
    bracket(f)
    wire(local,drop.p,drop.q,drop.sag,drop.r,tar,drop.n)
    conductors.push(drop)
    pole.served=1+(pole.served||0)
    bill.drops.push([pole.x,pole.y,x,y,id])
    bill.links.push([pole.x,pole.y,x,y,id,1])
  }
  audit(conductors,uprights)
  bill.triangles=(mesh.offset()-start)/3
}
module.exports={telegraph}
