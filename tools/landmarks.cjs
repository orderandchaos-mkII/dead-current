// Landmark meshes. Their silhouettes carry through the mist. All structural
// contacts use world.cjs, and all small paint and trim stay inside that envelope.
module.exports=function landmarks({W,silt,batch,box,quad,tri,ring,tint,prop}){
  const tar=[.05,.045,.088],steel=[.18,.22,.287],cream=[.72,.617,.522],
    shadow=[.106,.113,.165],rose=[1,.14,.456],green=[.39,.933,.675],
    glass=[.086,.167,.238],rust=[.34,.16,.139],faded=[.388,.325,.39]
  const tau=2*Math.PI, plus=(u,v)=>u.map((p,i)=>p+v[i]), sub=(u,v)=>u.map((p,i)=>p-v[i]),
    mul=(u,k)=>u.map(p=>p*k), unit=v=>mul(v,1/Math.hypot(...v)),
    cross=([a,b,c],[d,e,f])=>[b*f-c*e,c*d-a*f,a*e-b*d]
  function pipe(points,r,c,n=8,m=0){
    let old,side
    // Transport each cross section round a bend so its facets line up.
    points.forEach((p,j)=>{
      const dir=unit(sub(points[Math.min(points.length-1,j+1)],points[Math.max(0,j-1)]))
      if(!side)side=Math.abs(dir[1])>.85?[1,0,0]:[0,1,0]
      const v=unit(cross(dir,side)); side=unit(cross(v,dir))
      const normal=[],here=[]
      for(let i=0;i<=n;i++){
        const a=i/n*tau
        const N=plus(mul(v,Math.cos(a)),mul(side,Math.sin(a)))
        here.push(plus(p,mul(N,r)));normal.push(N)
        if(i&&old)quad(old[i-1],old[i],here[i],here[i-1],tint(c,.9+N[1]*.12),unit(plus(N,normal[i-1])),m)
        if(i&&(!j||j===points.length-1))
          tri(p,here[i],here[i-1],tint(c,.65),mul(dir,j?1:-1),m)
      }
      old=here
    })
  }
  // Chamfered box with a dark top edge. The unimportant corners stay cheap.
  function shell(x,y,z,w,h,d,c,ch=.088,m=0){
    const a=w/2,b=d/2,k=Math.min(a*.61,b*.61,ch)
    const corners=[[-a+k,-b],[a-k,-b],[a,-b+k],[a,b-k],[a-k,b],[-a+k,b],[-a,b-k],[-a,-b+k]]
    for(let i=0;i<8;++i){
      const [u,v]=corners[i],[s,t]=corners[(i+1)%8]
      const p=[x+u,y,z+v],q=[x+s,y,z+t],top=[x+u,y+h,z+v],next=[x+s,y+h,z+t]
      const normal=unit([t-v,0,u-s])
      quad(p,q,next,top,tint(c,1-normal[0]*.14+normal[2]*.09),normal,m)
      tri([x,y+h,z],top,next,tint(c,1.04),[0,1,0],m)
      if(y>.09)tri([x,y,z],p,q,tint(c,.42),[0,-1,0],m)
    }
  }
  function screen(x,y,z,w,h,sign=1,strength=.6){
    box(x,y,z,w,h,.105,tar)
    box(x,y+.082,z+sign*.063,w-.164,h-.164,.036,tint(green,strength),59)
    if(w>2.5)box(x,y,z+sign*.096,.069,h,.048,tar)
    box(x,y-.08,z+sign*.04,w+.22,.1,.24,shadow)
  }
  function endWall(x,y,z,w,h,m,c=steel){
    const a=[x-w*.5,y,z], b=[x+w*.5,y,z],p=[x,y+h,z]
    tri(a,p,b,c,[0,0,m])
    for(const side of [-1,1]){
      const u=[x+side*(w*.5+.16),y-.05,z+m*.13],v=[x,y+h+.18,z+m*.13]
      quad(u,v,plus(v,[0,-.29,0]),plus(u,[0,-.29,0]),tar,[0,0,m])
    }
  }
  function dish(x,y,z,r){
    box(x,y,z,.65,r*1.28,.76,shadow)
    const v=[0,.83,-.56],u=[1,0,0],N=[0,.56,.83], hub=[x,y+r*1.17,z]
    const at=(i,d)=>plus(plus(hub,mul(N,r*d*d*.257)),plus(mul(u,Math.cos(i*tau/18)*r*d),mul(v,Math.sin(i*tau/18)*r*d)))
    for(let i=0;i<18;i++){
      const a=at(i,.52),b=at(i+1,.52),p=at(i,1),q=at(i+1,1)
      tri(hub,a,b,shadow,N)
      quad(a,b,q,p,i%6===0?shadow:steel,N)
      quad(p,q,plus(q,mul(N,.064)),plus(p,mul(N,.064)),tar,N)
    }
    const centre=plus(hub,mul(N,r*.772))
    for(let i=0;i<18;i+=6)pipe([at(i,.84),centre],.038,tar,4)
    pipe([hub,centre],.066,shadow,5)
    pipe([centre,plus(centre,mul(N,.25))],.19,tar,7)
  }
  function duct(x,y,z,side,r,width){
    const points=[]
    const ox=x+side*width
    for(let j=0;j<=5;++j) {
      const a=j*.1*Math.PI
      points.push([ox+side*r*1.75*Math.cos(a),y+r*1.75*Math.sin(a),z])
    }
    points.push([x,y+r*1.75,z])
    pipe(points,r,steel,10)
    pipe([[ox+side*r*1.75,y-.13,z],[ox+side*r*1.75,y+.09,z]],r*1.11,shadow,10)
    pipe([[x,y+r*1.75,z],[x+side*.16,y+r*1.75,z]],r*1.1,tar,10)
  }
  function riser(b,front,r){
    const {x,z,w,d,h}=b,y=h-.48,rail=r*1.49
    // The tube sweeps backwards into the front facade. End the bend before
    // the entry to keep its section round and its collar flush to the wall.
    const path=[[x,.4,z],[x,y-.18,z]]
    for(let j=0;j<=5;j++){
      const a=j*Math.PI*.1
      path.push([x,y+Math.sin(a)*rail,z-(1-Math.cos(a))*rail])
    }
    path.push([x,y+rail,front+.07])
    pipe(path,r,[.436,.43,.44],12)
    shell(x,0,z,w,.45,d,faded,.128)
    for(const v of [.445,y-.23]){
      pipe([[x,v,z],[x,v+.156,z]],r*1.184,tar,12)
      pipe([[x,v+.119,z],[x,v+.206,z]],r*1.212,steel,12)
    }
    pipe([[x,y+rail,front+.202],[x,y+rail,front+.461]],r*1.126,shadow,12)
    for(let j=0;j<8;j++){
      const a=j*tau/8
      box(x+r*1.1*Math.cos(a),y-.091,z+r*1.1*Math.sin(a),.102,.172,.107,steel)
    }
  }
  function cloudGlass(x,y,z,w,h,side){
    box(x,y,z,w,h,.12,tar)
    box(x,y+.12,z+side*.072,w-.28,h-.23,.044,tint(green,.68),59)
    for(const s of [-1,1])box(x+s*w*.154,y,z+side*.105,.067,h,.06,shadow)
    box(x,y+h*.5,z+side*.1,w,.081,.06,inkBlue)
  }
  const inkBlue=[.115,.127,.18]
  function factory({x,z,w,d,h}){
    // Five roof teeth, readable against both approaches.
    const step=w/5,left=x-w/2
    for(let i=0;i<5;i++){
      const a=left+i*step,b=a+step,y=h+.27,H=y+2.07
      quad([a,y,z-d/2],[b,H,z-d/2],[b,H,z+d/2],[a,y,z+d/2],steel,[-.37,.92,0],3)
      quad([b,y,z-d/2],[b,H,z-d/2],[b,H,z+d/2],[b,y,z+d/2],shadow,[1,0,0])
      for(let side of [-1,1]){
        const f=z+side*d/2
        tri([a,y,f],[b,H,f],[b,y,f],faded,[0,0,side])
        quad([a,y,f+side*.1],[b,H,f+side*.1],[b,H-.24,f+side*.1],[a,y-.24,f+side*.1],tar,[0,0,side])
        cloudGlass(a+step*.5,h-4.2,f+side*.274,3.34,2.91,side)
        // The black silhouette of a matching frame on the inner wall.
        cloudGlass(a+step*.5,h-4.2,f-side*.274,3.34,2.91,-side)
      }
    }
  }
  function station(){
    const parts=W.walls.filter(b=>b.kind==='station')
    if(parts.length!==20)throw Error('Station contact layout changed')
    for (const b of parts.slice(0,14)) {
      const cabinet=b===parts[13], top=b===parts[10]
      box(b.x,b.y,b.z,b.w,b.h,b.d,cabinet?shadow:top?inkBlue:cream,cabinet||top?0:54)
      if(!b.y&&b.h>.99)box(b.x,0,b.z,b.w+.04,.27,b.d+.04,tar)
    }
    for(const s of [-1,1]){
      const x=15.8+s*4.66
      box(x,0,-28.57,.43,4.25,.43,cream)
      box(x,0,-28.57,.51,.51,.51,tar)
      box(x,1.1,-28.57,.466,.244,.466,rose)
    }
    // Painted canopy built to the collision envelope. Under-canopy
    // lighting reuses the nearest point light and the same fog shader.
    shell(15.8,4.25,-27.6,13,.55,7.9,cream,.43)
    shell(15.8,4.455,-27.6,13.041,.165,7.941,rose,.43,1)
    shell(15.8,4.178,-27.6,12.964,.072,7.84,inkBlue,.43)
    box(15.8,4.103,-26.8,2.34,.084,1.36,green,1)
    // Top coating catches the rain and darkens the concrete forecourt.
    quad([8.6,.004,-38],[24.6,.004,-38],[24.6,.004,-21.8],[8.6,.004,-21.8],shadow,[0,1,0],11)
    box(15.8,.012,-27.56,7.23,.043,1.44,faded)
    box(15.8,.016,-26.825,7.29,.041,.05,rose)
    for(const b of [parts[15],parts[17]])prop('fuel-pump',b.x,.055,b.z,.961)
    prop('saloon',22.7,.008,-25.73,.97,Math.PI)
    // Shopfront with a real sightline through the opening. Nothing
    // floating over the window blocks interaction with the counter.
    box(20.41,.878,-32.25,6.22,.099,.345,shadow)
    box(20.4,2.33,-32.25,6.24,.14,.351,tar)
    for(const sign of [-1,1])
      box(16.05+sign*1.19,.04,-32.25,.13,2.76,.336,shadow)
    box(16.05,2.82,-32.04,2.31,.119,.26,rose,1)
    box(18.5,3.25,-32.13,10.2,.084,.22,rose)
    box(19.89,2.98,-34.6,1.52,.087,.445,green,1)
    box(19.89,3.04,-34.6,.035,.31,.04,shadow)
    // A single green till, dark metal shelves and a wall-mounted vent.
    box(20.45,.89,-33.05,4.83,.14,.88,tar)
    prop('terminal',19.18,1.032,-33.047,.935,Math.PI)
    for(let j=0;j<3;j++){
      box(14.465,.39+j*.48,-35.96,.037,.38,1.8,tar)
      box(14.51,.33+j*.48,-35.96,.048,.061,1.88,faded)
    }
    prop('vent-box',17,1.74,-36.893,.974)
    prop('mains',15.143,.925,-36.942,.875)
    for(let j=-1;j<=1;j++){
      const z=-27.24+2.49*j
      box(10.05,.015,z,1.92,.02,.08,faded)
    }
  }
  if(!silt){
    batch(16,-30,13,station)
    batch(-18,51,5.14,()=>prop('relay-shell',-18,0,51))
  }
  for(const b of W.walls.filter(q=>q.kind==='riser'))
    batch(b.x,b.z,4.5,()=>riser(b,silt?-2:34.5,silt?.985:.718))
  for(const [i,r] of W.rooms.entries()){
    const {x,z,w,h,d}=r
    batch(x,z,Math.hypot(w,d)/2+2,()=>{
      const front=z+d/2
      if(!silt&&i===0){
        dish(x-4.7,h+.55,z+1.9,3.079)
        screen(x+.19,1.422,front+.272,3.021,1.846,1,.784)
        screen(x+.19,1.422,front-.272,3.021,1.846,-1,.639)
        prop('mains',x-6.844,.941,front+.426,.949)
        box(x-4.7,h+.247,z+1.9,2.5,.32,2.5,tar)
        box(x+1.6,h+.25,z+3,2,.94,1.27,faded)
        for(let j=0;j<3;j++)box(x+1.6,h+.43+j*.22,z+3.65,1.713,.118,.037,shadow)
      }
      if(!silt&&i===1)factory(r)
      if((!silt&&i===2)||(silt&&i===6)){
        const a=W.doors[i*2+1].x
        box(a,3.3,front+.52,5.9,.38,1.8,steel)
        box(a,3.05,front+1.356,4.03,.123,.137,silt?green:rose,1)
        for(let k=0;k<4;k++)box(a,3.85+.44*k,front+.248,4.89,.395,.068,shadow)
        if(silt){
          ring(x+4.4,1.45,front+.33,.72,.285,tar,0)
          ring(x+4.4,1.45,front+.326,.46,.155,steel,0)
          screen(x+3.18,2.245,front+.257,3.69,1.62)
        }
      }
      if(!silt&&i===2){
        const a=W.doors[i*2+1].x
        box(a,2.94,front+.735,5.53,.117,.62,tint(green,.83),1)
        for(const b of [-1,1])box(a+b*2.025,0,front+.289,.234,6.32,.233,inkBlue)
        box(a-7.7,.32,front+.242,5.896,5.426,.071,shadow)
      }
      if(!silt&&i===3){
        const a=W.doors[i*2+1].x
        box(a,3.26,front+.87,5.9,.634,1.86,faded)
        box(a-1.723,.04,front+.346,.139,2.95,.11,green,1)
        box(a+1.76,.04,front+.346,.12,3.01,.11,shadow)
        prop('service-lamp',a+2.307,1.312,front+.341,.78)
        // Ragged leaf masses spill over one corner, framed by the lintel.
        const rng=W.rng(412), moss=[.058,.177,.142]
        // A large, continuous mat with a few pen-shaped leaves at the edge.
        for(let k=0;k<16;k++){
          const u=a+1.36+.766*k, v=front+(k<3?1.82:.371)
          const y=h+.43+.62*rng(), fall=.264+rng()*1.83
          const stem=[u,y,v], tip=[u+.408,y-fall,v+.173]
          quad([u-.357,h+.252,front-3],[u+.89,h+.251,front-3],[u+.91,y,v],stem,moss,[0,1,0],4)
          tri([u-.47,y-.11,v],[u+.93,y,v],tip,tint(moss,.75),[0,.24,.93],4)
          for(let j=0;j<10;j++){
            const p=rng(),dx=.35*(rng()-.43),dy=.16+.39*rng(),C=k<3&&j%3===0?tint(rose,.69):tint(moss,.74+.71*rng())
            const S=[u+.51*p+dx,y-p*fall,v+.38+.09*rng()]
            tri(S,plus(S,[dx*2,-dy*.312,.104]),plus(S,[dx*1.267,-dy,.15]),C,[dx,.28,.96],4)
          }
        }
      }
      if(!silt&&i===4){
        for(const s of [-1,1]) endWall(x,h,z+s*d*.5,w,3,s,rust)
        box(x,h+2.9,z,.41,.274,d+.44,tar)
      }
      if(!silt&&i===5){
        screen(x+4.19,1.463,front+.271,6.59,2.48,1,.787)
        screen(x+4.19,1.463,front-.271,6.59,2.48,-1,.481)
        // Seat the lightbox on the awning. Leave the pavement and the
        // noticeboard below it clear at player height.
        box(x-6.6,3.58,front+.48,.973,3.38,.83,shadow)
        box(x-6.6,3.81,front+.93,.724,2.92,.108,rose,1)
        box(x-4,3.37,front+.41,8.41,.21,1.61,faded)
        box(x-4,3.19,front+1.14,4.11,.15,.174,rose,1)
      }
      if(!silt&&i===6){
        prop('service-lamp',x+4.39,1.443,front+.341,.78)
        box(x,h+.21,z,w+1.46,.37,d+1.5,faded)
        for(const j of [-1,1])box(x-.884+j*.823,2.13,front+.286,1.142,1.176,.193,tar)
        duct(x+2,h+.54,z+1,1,.873,2.2)
        box(x+1.65,h+.27,z+1,1.56,2.86,3.291,steel)
        for(let k=0;k<3;k++)box(x+1.65,h+1.34+.39*k,z+2.68,.95,.173,.116,tar)
      }
      if(silt&&i===1){
        for(const s of [-1,1]){
          const a=x+6.55*s
          duct(x+3.3*s,h+.336,z+6,s,.79,3.71)
          box(a,h+.21,z+6,3.4,.27,2.24,tar)
          box(x+2.71*s,h+.21,z+6,1.46,2.67,2.31,inkBlue)
        }
      }
      if(silt&&i===2){
        // Retired farm windmill supported by the roof ridge. Broad broken vanes.
        const a=x+5.32, b=z+.6, H=h+11
        for(const sign of [-1,1]){
          pipe([[a+sign*2.266,h+.2,b],[a+sign*.22,H,b]],.138,tar,5)
          pipe([[a+sign*1.458,h+3.55,b],[a-sign*.404,H-.97,b]],.082,steel,5)
        }
        for(let j=0;j<12;j++){
          const at=(r,t)=>[a+Math.cos(t+j*tau/12)*r,H+Math.sin(t+j*tau/12)*r,b+.26]
          pipe([at(0,0),at(3.764,0)],.061,shadow,4)
          if(j!==3&&j!==8&&j!==11)quad(at(1.296,-.08),at(4.086,-.164),at(4.12,.202),at(1.296,.119),j%3?tar:steel,[0,0,1],3)
        }
        pipe([[a,H,b],[a,H,b+.499]],.466,shadow,8)
      }
      if(silt&&i===3){
        ring(x-3.8,2.47,front+.37,1.73,.182,tint(rose,.73),0)
        box(x-3.8,2.42,front+.37,3.144,.092,.077,rust)
        box(x-3.8,.9,front+.37,.092,3.144,.077,rust)
        box(x-3.8,2.23,front+.37,.44,.44,.374,rose,1)
      }
      if(silt&&i===5){
        screen(x-3.1,3.472,front+.301,8.64,1.375,1,.728)
        screen(x-3.1,3.472,front-.301,8.64,1.375,-1,.611)
        const a=x-5.58
        pipe([[a,h,z-3],[a,h+4,z-3]],1.437,shadow,9)
        pipe([[a,h+3.76,z-3],[a,h+9.05,z-3]],2.182,faded,10)
        pipe([[a,h+8.88,z-3],[a,h+9.31,z-3]],2.254,tar,10)
        duct(a-.79,h+.43,z-3,-1,.64,4.15)
      }
    })
  }
}
