// District infrastructure. Only the placement data is shared with simulation.
// Service equipment is recessed into solids. Keep the foreground walkable.
module.exports = function streets({W,silt,batch,box,beam,quad,tri,tint,terrain}){
  let yOffset=0
  const _box=box,_beam=beam,_quad=quad,_tri=tri
  const shift=([x,y,z])=>[x,y+yOffset,z]
  box=(x,y,...args)=>_box(x,y+yOffset,...args)
  beam=(a,b,...args)=>_beam(shift(a),shift(b),...args)
  quad=(a,b,c,d,...args)=>_quad(shift(a),shift(b),shift(c),shift(d),...args)
  tri=(a,b,c,...args)=>_tri(shift(a),shift(b),shift(c),...args)
  const tar=[.033,.044,.059], iron=[.107,.145,.166], zinc=[.29,.355,.347]
  const paint=[.65,.56,.39], rust=[.391,.163,.096], teal=[.095,.263,.223]
  const sodium=[1,.482,.108], rose=[1,.159,.428], tube=[.986,.488,.665], mint=[.13,1,.686]
  const cold=[.116,.686,.987], red=[1,.07,.045], stripe=[.775,.428,.089]
  const rnd=W.rng(silt?17033:6217)
  // Combine all neighbouring street furniture into cullable cells. Only
  // silhouette geometry and the lamps themselves need to persist at range.
  const cells=new Map()
  function place(x,z,r,draw,level=0){
    const a=Math.round(x/36)*36,b=Math.round(z/36)*36,key=[a,b,level].join(',')
    if(!cells.has(key))cells.set(key,{a,b,r:0,level,parts:[]})
    const cell=cells.get(key)
    cell.r=Math.max(cell.r,Math.hypot(a-x,b-z)+r)
    const ground=terrain.height(x,z)
    cell.parts.push(()=>{
      yOffset=ground
      draw()
      yOffset=0
    })
  }
  // Local U runs along a vertical surface. V is the depth toward a viewer.
  function face(x,z,nx,nz){
    const at=(u,y,v)=>[x+u*nz+v*nx,y,z-u*nx+v*nz], n=[nx,0,nz]
    function shell(u,y,v,w,h,d,c,m=0){
      const p=at(u,y,v)
      box(...p,nz?w:d,h,nz?d:w,c,m)
    }
    function panel(u,y,v,w,h,c,m=0){
      const p=(i,j)=>at(u+i*w/2,y+j*h/2,v)
      quad(p(-1,-1),p(1,-1),p(1,1),p(-1,1),c,n,m)
    }
    function slash(u,y,v,w,h,lean,c,m=0){
      const p=(i,j)=>at(u+(i*w+j*lean)/2,y+j*h/2,v)
      quad(p(-1,-1),p(1,-1),p(1,1),p(-1,1),c,n,m)
    }
    return {at,n,panel,shell,slash}
  }
  // Use local facets here so adding a lamp never advances the vegetation RNG.
  function collar(x,y,z,r,R,h,c,m=0){
    const at=(i,r,dy)=>[x+r*Math.cos(i*Math.PI/4),y+dy,z+r*Math.sin(i*Math.PI/4)]
    for(let j=0;j<8;j++){
      const a=(j+.5)*Math.PI/4
      quad(at(j,r,0),at(j+1,r,0),at(j+1,R,h),at(j,R,h),tint(c,.85+.15*Math.cos(a)),
           [Math.cos(a),Math.sign(r-R)*.53,Math.sin(a)],m)
    }
  }
  // Street heads sit on the point lights. Each crossbar picks up both runs
  // of suspended wire at +/- 0.57 m. Three city masts continue up to 10 m.
  W.props.forEach(({x,z},i)=>{
    const {y}=W.lamps.find(l=>l.x===x&&l.z===z)
    const shared=!silt&&[[-11,68],[11,39],[18,20]].some(p=>p[0]===x&&p[1]===z)
    const type=(i+(silt?1:0))%4
    place(x,z,2,()=>{
      if(!shared)box(x,0,z,.17,y+.34,.17,type===1?rust:iron)
      box(x,y+.21,z,1.56,.12,.16,tar)
      if(type===0){
        // A twin-tube fluorescent batten in a projecting steel hood.
        box(x,y+.087,z,2.41,.18,.52,iron)
        box(x,y-.113,z,2.12,.20,.39,rose,1)
        for(const a of [-1,1])box(x+a*1.13,y-.14,z,.13,.29,.47,tar)
      }else if(type===1){
        // Caged harbour lantern with a flared shade and lower retaining ring.
        collar(x,y+.28,z,.66,.17,.32,iron)
        collar(x,y-.29,z,.32,.44,.58,tube,1)
        collar(x,y-.365,z,.37,.37,.089,tar)
        box(x,y-.311,z,.466,.048,.466,tube,1)
        for(const a of [-1,1])for(const b of [-1,1])
          beam([x+a*.25,y-.33,z+b*.25],[x+a*.36,y+.29,z+b*.36],.032,tar)
      }else if(type===2){
        // A forked double floodlight above the road. Angle braces land low.
        for(const a of [-1,1]){
          box(x+a*.74,y-.035,z,1.05,.54,.36,iron)
          box(x+a*.74,y-.129,z,.89,.42,.416,a===1?tube:rose,1)
          beam([x,y-1.19,z],[x+a*.88,y-.02,z],.063,tar)
        }
      }else{
        // The narrow beacon is recognisable end-on in the fog.
        box(x,y-.89,z,.41,1.52,.41,tar)
        box(x,y-.69,z,.435,1.16,.435,rose,1)
        box(x,y-.205,z,.57,.084,.57,tar)
        box(x,y+.58,z,.18,.24,.18,sodium,1)
      }
    })
    place(x,z,2,()=>{
      // A capped service pedestal wraps the bottom of the cable riser.
      box(x,0,z,.351,.756,.306,iron)
      box(x,.744,z,.387,.083,.333,stripe)
      for(const a of [-1,1]){
        box(x+a*.57,y+.29,z,.09,.19,.11,zinc)
        const {panel}=face(x,z,0,a)
        panel(0,.393,.164,.297,.602,tar)
        panel(0,.395,.175,.268,.573,zinc)
        for(let j=0;j<3;j++)panel(0,.197+j*.058,.185,.216,.024,tar)
        panel(.068,.582,.185,.059,.041,tar)
        if(type===0)panel(0,y-.01,.204,2.12,.034,tar)
        if(type===2)for(const k of [-1,1])
          for(let j=-1;j<=1;j++)panel(k*.74+j*.218,y+.074,.217,.027,.41,tar)
      }
      if(i%3===0){
        box(x,1.88,z,.32,.46,.275,tar)
        box(x,2.26,z,.341,.048,.283,tint(sodium,.69),1)
      }
    },1)
  })

  // Shallow enamel switch boxes, hazard plates and banked louvres.
  function louvres(f,u,y,v,w,h,rows){
    f.panel(u,y,v,w,h,tar)
    for(let j=0;j<rows;j++)f.panel(u,y+h*((j+.5)/rows-.5),v+.011,w*.93,h*.41/rows,zinc)
  }
  function hazard(f,u,y,v,w){
    const shape=(d,s,c)=>tri(f.at(u-w*s,y-w*.61*s,v+d),f.at(u+w*s,y-w*.61*s,v+d),
                            f.at(u,y+w*s,v+d),c,f.n)
    shape(0,1,tar);shape(.009,.82,stripe)
    const p=(a,b)=>f.at(u+a*w,y+b*w,v+.018)
    tri(p(.096,.452),p(-.227,-.044),p(.091,-.044),tar,f.n)
    tri(p(-.116,-.424),p(.248,.052),p(-.091,.052),tar,f.n)
  }
  function cabinet(f,u,y,colour){
    f.shell(u,y,.091,1.13,1.72,.211,iron)
    f.shell(u,y+1.69,.113,1.22,.09,.251,tar)
    f.panel(u,y+.94,.21,1.05,1.43,colour)
    f.panel(u+.395,y+1,.222,.061,.37,tar)
    hazard(f,u-.14,y+1.19,.222,.247)
    louvres(f,u,y+.435,.222,.84,.26,4)
    for(let i=0;i<3;i++)f.panel(u-.359+i*.115,y+1.546,.225,.056,.055,i===1?mint:tar,i===1?1:0)
    for(let i=0;i<2;i++)f.shell(u+.28-i*.42,0,.10,.079,y+.02,.092,rust)
  }
  // A recessed 4:3 television with a clipped glass face, two tuning knobs,
  // bright power key and an old phosphor raster. No new texture or shader.
  function television(f,u,y,phosphor){
    f.shell(u,y,.084,1.31,.93,.225,rust)
    f.shell(u,y-.061,.102,1.47,.071,.274,tar)
    f.panel(u,y+.47,.209,1.23,.831,tar)
    const screen=(i,j)=>f.at(u-.126+i,y+.47+j,.224)
    quad(screen(-.388,-.315),screen(.388,-.315),screen(.388,.315),screen(-.388,.315),phosphor,f.n,10)
    for(const side of [-1,1]){
      quad(screen(.388*side,-.315),screen(.456*side,-.238),screen(.456*side,.238),
           screen(.388*side,.315),phosphor,f.n,10)
      const a=u+.456,b=y+.595+side*.114
      const dial=j=>f.at(a+.087*Math.cos(j*Math.PI/3),b+.087*Math.sin(j*Math.PI/3),.223)
      for(let j=1;j<=4;j++)tri(dial(0),dial(j),dial(j+1),zinc,f.n)
      f.slash(a,b,.232,.024,.108,.056*side,tar)
    }
    louvres(f,u+.448,y+.294,.222,.21,.137,3)
    f.panel(u+.52,y+.13,.225,.049,.041,red,1)
    f.panel(u-.311,y+.082,.225,.336,.029,paint)
  }
  function generator(f,u){
    f.shell(u,.11,.106,2.17,1.29,.239,iron)
    f.shell(u,1.4,.113,2.23,.111,.264,rust)
    f.panel(u,.81,.236,1.97,1.03,teal)
    louvres(f,u-.399,.81,.247,1.04,.816,8)
    f.panel(u+.546,1.04,.248,.54,.289,tar)
    f.panel(u+.459,1.041,.257,.226,.164,mint,10)
    f.panel(u+.741,1.055,.26,.082,.091,sodium,1)
    hazard(f,u+.51,.582,.247,.189)
    for(let k=-3;k<=3;k++)f.slash(u+k*.25,.192,.244,.133,.114,.098,stripe)
    f.shell(u-.71,1.48,.122,.188,.852,.19,tar)
    f.shell(u-.71,2.28,.122,.246,.082,.24,iron)
  }

  const sign=v=>v<0?1:-1
  // Orient the long face of each box toward the road. Locks, seams and
  // lashing points on the narrow ends stay clear of the cases at +Z.
  W.walls.filter(b=>b.kind==='container').forEach(({x,z,w,d,h},i)=>{
    const nx=w<d?sign(x):0,nz=w<d?0:i===0?1:sign(z)
    const f=face(x+nx*w/2,z+nz*d/2,nx,nz), length=Math.max(w,d)
    const type=i%4, colour=[rust,teal,iron,zinc][type]
    place(x,z,5,()=>{
      for(const a of [-1,1]){
        const edge=length/2-.095
        f.panel(a*edge,h*.5,.021,.156,h-.13,tar)
        f.panel(0,a>0?h-.12:.183,.028,length-.38,.125,iron)
      }
      if(type===0){
        f.shell(-.72,.18,.066,1.91,2.34,.158,iron)
        f.panel(-.72,2.33,.158,1.91,.072,cold,1)
      }
      if(type===2)f.shell(1.68,h+.029,-.34,.31,.157,.31,rose,1)
    })
    place(x,z,5,()=>{
      if(type===0){
        television(f,-.72,1.011,silt?mint:cold)
        louvres(f,-.72,.663,.16,1.28,.31,5)
        cabinet(f,1.157,.49,zinc)
        for(let j=0;j<2;j++)
          beam(f.at(-.72,1.951,.183),f.at(-.72+(j?1:-1)*.532,2.51+j*.187,.217),.014,zinc)
      }else if(type===1){
        generator(f,-.72)
        cabinet(f,1.21,.268,tint(zinc,.73))
      }else if(type===2){
        f.shell(-.21,1.326,.061,3.02,.831,.169,teal)
        louvres(f,-.21,1.731,.161,2.81,.613,7)
        f.shell(1.68,1,.09,.12,1.8,.145,iron)
        f.shell(1.68,2.74,-.32,.491,.115,.49,tar)
        for(let j=-2;j<=2;j++)f.slash(-.21+j*.41,.79,.012,.162,.39,.25,stripe)
      }else{
        cabinet(f,-1.456,.4,teal)
        f.shell(.89,.24,.063,2.211,2.015,.166,tar)
        for(const a of [-1,1])f.panel(.89+a*.531,1.24,.152,1.01,1.87,iron)
        for(let j=0;j<8;j++)f.panel(.89,1.15+j*.121,.166,1.81,.036,zinc)
        f.panel(.89,.711,.164,1.883,.072,sodium,1)
      }
      for(const a of [-1,1]){
        if(!silt&&x===4&&z===-34&&a===1)continue // forecourt boundary
        const end=w<d?face(x,z+a*d/2,0,a):face(x+a*w/2,z,a,0)
        end.panel(0,1.44,.018,2.8,2.46,tar)
        end.panel(a*.686,1.44,.033,1.301,2.31,colour)
        end.panel(-a*.686,1.44,.033,1.301,2.31,iron)
        for(const k of [-1,1]){
          end.panel(k*.32,1.43,.052,.061,2.492,zinc)
          end.panel(k*.51,1.336,.059,.411,.084,tar)
        }
        if(a<0)hazard(end,-.87,1.84,.043,.226)
      }
    },1)
  })

  // Feed pipes, level strips, maintenance ladders and a red cap on the
  // already-modelled cylindrical tanks. Follow the circumference closely.
  W.walls.filter(b=>b.kind==='tank').forEach(({x,z,h},i)=>{
    // Aim outward where a neighbouring building sits tight to the tank.
    const [nx,nz]=[[sign(x),0],[0,-sign(z)],[0,sign(z)],[-sign(x),0]].find(([a,b])=>
      !W.walls.some(w=>W.inside({x:x+a*2.73,z:z+b*2.73},w,.97)))||[sign(x),0]
    const f=face(x+nx*1.68,z+nz*1.68,nx,nz)
    place(x,z,3,()=>{
      box(x,h+.954,z,.32,.48,.32,iron)
      box(x,h+1.433,z,.261,.223,.261,i%3?red:sodium,1)
      for(const a of [-1,1])f.shell(a*.295,.11,.117,.059,h+.388,.07,rust)
      f.shell(0,h+.33,.112,.61,.137,.07,iron)
    })
    place(x,z,3,()=>{
      for(let j=0;j<12;j++)f.panel(0,.389+j*.326,.131,.61,.056,zinc)
      const a=.791,b=1.536,gauge=face(x+nx*b-nz*a,z+nz*b+nx*a,nx,nz)
      gauge.shell(0,.191,0,.143,3.552,.141,tar)
      gauge.panel(0,1.417,.085,.056,2.018,i%2?mint:sodium,1)
      for(let j=0;j<7;j++)gauge.panel(.071,.679+j*.389,.095,j%2?.08:.135,.033,paint)
      for(const a of [-1,1])f.shell(a*.298,3.79,-.13,.087,.097,.65,iron)
    },1)
  })

  // Stacked air-conditioning coils and roof relay huts break up blank
  // gables. Keep the existing ribbons of lit windows visible on +/-Z.
  W.walls.filter(b=>b.kind==='flats').forEach(({x,z,w,d,h},i)=>{
    const nx=sign(x), f=face(x+nx*w/2,z,nx,0), a=d*.29
    const band=i%3===0?teal:i%3===1?rust:iron
    place(x,z,9,()=>{
      box(x,h+.213,z,w*.57,1.94,d*.52,iron,3)
      box(x,h+2.15,z,w*.58,.212,d*.55,tar)
      box(x,h+2.35,z,.12,3.2,.12,tar)
      box(x,h+5.51,z,.24,.232,.24,red,1)
      f.shell(a,.12,.07,.57,h-.24,.238,band)
      f.panel(-a,h*.51,.025,.484,h-.731,band)
      for(let y=3;y<h-1;y+=3.39){
        f.shell(-.31,y,.19,2.614,1.574,.52,tar)
        f.panel(-.31,y+1.041,.462,2.39,.596,band)
        f.panel(-.51,y+.90,.475,1.926,.052,i%2?rose:cold,1)
      }
    })
    place(x,z,9,()=>{
      cabinet(f,-a,.233,zinc)
      for(let y=3;y<h-1;y+=3.39){
        louvres(f,-.31,y+.47,.466,2.21,.417,4)
        f.panel(-.31,y+1.521,.466,2.604,.063,zinc)
      }
      if(i%2===0)television(f,.176,1.081,mint)
      else generator(f,.176)
      f.panel(a,1.49,.205,.478,.796,tar)
      for(let j=0;j<5;j++)f.slash(a,1.24+j*.115,.216,.372,.045,.071,stripe)
    },1)
  })
  W.walls.filter(b=>b.kind==='ruin'&&Math.max(b.w,b.d)>2).forEach(({x,z,w,d,h},i)=>{
    const nx=w<d?sign(x):0,nz=w<d?0:sign(z), f=face(x+nx*w/2,z+nz*d/2,nx,nz)
    const length=Math.max(w,d)
    place(x,z,6,()=>{
      f.panel(-length*.343,h*.433,.017,.344,h*.822,paint)
      for(let j=0;j<Math.floor(h*3);j++)
        f.panel(-length*.343,.203+j*.229,.027,j%3?.147:.284,.073,tar)
      if(h>2.2){
        if(i%2)cabinet(f,.19,.177,teal)
        else television(f,.19,.931,mint)
      }else if(length>4){
        for(let j=0;j<4;j++)f.slash(.319+j*.407,.471,.019,.188,.464,.234,stripe)
      }
    },1)
  })

  for(const c of cells.values())batch(c.a,c.b,c.r,()=>{for(const draw of c.parts)draw()},c.level)
}
