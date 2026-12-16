// Offline procedural modelling tools. The game loads the packed mesh directly.
const fs=require('node:fs'),zlib=require('node:zlib'),world=require('./world.cjs')
const silt=process.argv[2]==='silt', W=silt?world.createSilt():world
process.chdir(__dirname+'/..')
function bake(){
  const terrain=require('./terrain.cjs')(W,silt)
  const {height,normal}=terrain
  terrain.write(silt?'src/silt-heights.inc':'src/kestrel-heights.inc')
  // Static ground occlusion. One byte per texel shared by the whole district.
  const shadow=new Uint8Array(512*512).fill(255)
  for(const b of [...W.walls,...W.trees,...W.bushes,...W.caches]){
    if(b.y)continue
    const width=(b.w||1)*.5,depth=(b.d||.64)*.5
    const radius=b.tree?1.7:b.bush?.8:b.kind?.92:.54
    const sx=Math.floor((b.x-width-radius)*512/192+256),ex=Math.ceil((b.x+width+radius)*512/192+256)
    const sz=Math.floor((b.z-depth-radius)*512/192+256),ez=Math.ceil((b.z+depth+radius)*512/192+256)
    for(let j=sz;j<=ez;j++)for(let i=sx;i<=ex;i++){
      const dx=Math.max(0,Math.abs((i-255.5)*192/512-b.x)-width)
      const dz=Math.max(0,Math.abs((j-255.5)*192/512-b.z)-depth)
      const falloff=Math.min(1,Math.hypot(dx,dz)/radius)
      shadow[j*512+i]=Math.min(shadow[j*512+i],65+190*falloff)
    }
  }
  // Project broad, soft silhouettes from the fixed dusk key. Reuse the red
  // channel of the contact mask. Nothing is re-rendered as the camera moves.
  for(const b of [...W.walls,...W.trees,...W.bushes]) {
    if(b.y||b.h<.51)continue
    const length=Math.min(24,b.h*.92),wx=(b.w||.4)*.5,wz=(b.d||.4)*.5
    const x0=Math.max(0,Math.floor((b.x-wx-2)*512/192+256))
    const x1=Math.min(511,Math.ceil((b.x+wx+length+2)*512/192+256))
    const z0=Math.max(0,Math.floor((b.z-wz-length*.61-2)*512/192+256))
    const z1=Math.min(511,Math.ceil((b.z+wz+2)*512/192+256))
    for(let j=z0;j<=z1;j++)for(let i=x0;i<=x1;i++) {
      let x=(i-255.5)*192/512-b.x,z=(j-255.5)*192/512-b.z
      let distance=10
      for(let s=0;s<=10;s++){
        const t=s*.1,r=b.tree&&!b.bare?b.h*.141*(1-t):0
        const dx=Math.max(0,Math.abs(x-length*t)-wx-r)
        const dz=Math.max(0,Math.abs(z+length*t*.61)-wz-r)
        distance=Math.min(distance,(dx*dx+dz*dz)/(.38+t*.93))
      }
      shadow[j*512+i]=Math.min(shadow[j*512+i],Math.min(255,153+distance*114))
    }
  }
  let rand=W.rng(931)
  let data=new Float32Array(1024*1024),used=0
  function push(...values){
    if(used+values.length>data.length){
      const larger=new Float32Array(data.length*2);larger.set(data);data=larger
    }
    data.set(values,used);used+=values.length
  }
  function vertex(p,c,n,m){push(p[0],p[1],p[2],c[0],c[1],c[2],n[0],n[1],n[2],m)}
  // A small fitting can collapse only after its world transform and the
  // Float32 -> signed 1/256 m conversion. Reject these before batching.
  const packedCoord=v=>Math.round(Math.fround(v)*256)
  function tri(a,b,c,col,n=[0,1,0],m=0){
    const x=packedCoord(a[0]),y=packedCoord(a[1]),z=packedCoord(a[2])
    const u=packedCoord(b[0])-x,v=packedCoord(b[1])-y,w=packedCoord(b[2])-z
    const i=packedCoord(c[0])-x,j=packedCoord(c[1])-y,k=packedCoord(c[2])-z
    if(v*k===w*j&&w*i===u*k&&u*j===v*i)return
    vertex(a,col,n,m);vertex(b,col,n,m);vertex(c,col,n,m)
  }
  function quad(a,b,c,d,col,n,m=0){tri(a,b,c,col,n,m);tri(c,d,a,col,n,m)}
  const tint=(c,s)=>[c[0]*s,c[1]*s,c[2]*s]
  const ink=[.043,.056,.067],steel=[.19,.235,.25],rust=[.32,.147,.086],gold=[1,.48,.13],blue=[.15,.95,1],mint=[.2,1,.64],pink=[1,.08,.38],rose=[1,.26,.63],ice=[.11,.68,.98]
  function box(x,y,z,w,h,d,col,m=0){
    const a=x-w/2,b=x+w/2,c=z-d/2,e=z+d/2,t=y+h
    const face=Array.isArray(m)?m:[m,m,m,m,m,m]
    quad([a,y,c],[b,y,c],[b,t,c],[a,t,c],tint(col,.69),[0,0,-1],face[0])
    quad([a,y,e],[b,y,e],[b,t,e],[a,t,e],tint(col,.86),[0,0,1],face[1])
    quad([a,y,c],[a,y,e],[a,t,e],[a,t,c],tint(col,.56),[-1,0,0],face[2])
    quad([b,y,c],[b,y,e],[b,t,e],[b,t,c],tint(col,.74),[1,0,0],face[3])
    quad([a,t,c],[b,t,c],[b,t,e],[a,t,e],tint(col,1.15),[0,1,0],face[4])
    if(y>.05)quad([a,y,c],[b,y,c],[b,y,e],[a,y,e],tint(col,.45),[0,-1,0],face[5])
  }
  function beam(a,b,w,col,m=0){
    for(const v of [[w,0,0],[0,w,w]]){
      const offset=(p,s)=>p.map((x,i)=>x+v[i]*s)
      quad(offset(a,-1),offset(a,1),offset(b,1),offset(b,-1),col,[0,1,0],m)
    }
  }
  function cone(x,y,z,r,R,h,col,n=9,m=0,jag=0){
    for(let i=0;i<n;i++){
      let a=i*Math.PI*2/n,b=(i+1)*Math.PI*2/n
      const point=(theta,rad,dy)=>[x+Math.sin(theta)*rad,dy,z+Math.cos(theta)*rad]
      let c=tint(col,.72+.23*Math.cos(a)+rand()*.08)
      const lo=point(a,r,y+rand()*jag), hi=point(b,r,y+rand()*jag)
      const normal=[Math.sin(a),.4,Math.cos(a)]
      // Close pine boughs to a point. Tiny upper rings only generate slivers.
      if(silt&&R<.03)tri(lo,hi,[x,y+h,z],c,normal,m)
      else quad(lo,hi,point(b,R,y+h),point(a,R,y+h),c,normal,m)
    }
  }

  // End-on boarded gables silhouette against the eclipse. The shrine's
  // asymmetric threshold keeps the long sightline off the back door.
  const cedar=[.17,.117,.114], verdigris=[.15,.28,.24], lichen=[.44,1,.21]
  function ring(x,y,z,r,w,col,m=1){
    const at=(j,R)=>[x+R*Math.cos(j*Math.PI/12),y+R*Math.sin(j*Math.PI/12),z]
    for(let j=0;j<24;j++){
      if(w===r)tri(at(j,r),at(j+1,r),[x,y,z],col,[0,0,1],m)
      else quad(at(j,r),at(j+1,r),at(j+1,r-w),at(j,r-w),col,[0,0,1],m)
    }
  }
  function spokeWindow(x,y,z,r,light,side){
    ring(x,y,z,r+.14,r+.14,ink,0)
    ring(x,y,z+side*.035,r,r,light)
    for(let j=0;j<4;j++){
      const angle=j*Math.PI*.25,dx=Math.cos(angle)*r,dY=Math.sin(angle)*r
      const p=(d,e)=>[x+dx*d-dY*e,y+dY*d+dx*e,z+side*.079]
      quad(p(-1,-.027),p(1,-.027),p(1,.027),p(-1,.027),ink,[0,0,side])
    }
    ring(x,y,z+side*.1,.19*r,.19*r,ink,0)
    ring(x,y,z+side*.12,.116*r,.116*r,light)
  }
  function gable(r,chapel){
    const {x,z,w,d,h}=r, lodge=r===W.rooms[4], peak=h+(chapel?9.7:lodge?10.1:3.54)
    const half=w/2+(lodge?1.1:.72), over=lodge?2.02:.9
    const roof=lodge?[.114,.146,.18]:[.109,.142,.139]
    for(let side of [-1,1]){
      const edge=x+side*half, front=z+side*(d/2+.24)
      const y=lodge?h-1:h
      quad([edge,y,z-d/2-over],[edge,y,z+d/2+over],[x,peak,z+d/2+over],[x,peak,z-d/2-over],
            roof,[side,.6,0],3)
      tri([x-w/2,h-.21,front],[x+w/2,h-.21,front],[x,peak,front],chapel?[.48,.382,.328]:cedar,[0,0,side])
      for(let sign of [-1,1]){
        const p=front+side*(over-.22),a=x+sign*half
        quad([a,y+.15,p],[x,peak+.15,p],[x,peak-.22,p],[a,y-.22,p],ink,[0,0,side])
        if(lodge){
          quad([a,y+.1,p],[x+.04*sign,peak+.1,p],[x+.04*sign,peak+.1,front],[a,y+.1,front],
              roof,[sign,.62,0],3)
          beam([x+sign*half,y,p],[x+sign*4.46,.02,p],.17,ink)
          box(x+sign*6.81,.01,front+side*.11,.17,h,.15,ink)
        }
      }
      if(chapel) {
        const pos=front+side*.12
        spokeWindow(x,h+2.376,pos,2.17,[.46,.86,.63],side)
        // A dark pointed arch over each opening echoes the outline of the spire.
        const mid=W.doors[side>0?1:0].x
        tri([mid-1.79,3.18,pos],[mid,5.04,pos],[mid+1.79,3.18,pos],ink,[0,0,side])
        for(let a of [-1,1]){
          box(mid+a*1.86,0,front,.19,3.35,.61,cedar)
          beam([mid+a*1.86,3.35,pos],[mid,5.18,pos],.108,cedar)
        }
      }else if(lodge){
        const a=x+side*1.1,p=front+side*.17
        box(a,1.01,p,2.68,2.67,.12,ink)
        box(a,1.17,p+side*.082,2.36,2.35,.057,[.43,.806,.538],59)
        box(a,1.12,p+side*.14,.1,2.42,.056,ink)
        box(a,2.23,p+side*.14,2.4,.09,.063,ink)
        box(a,.86,p,2.8,.17,.49,cedar)
      }else{
        // The barn's long painted boards end at the real door jambs.
        for(const b of W.walls.filter(b=>b.kind==='barn'&&b.z===z+side*d/2))
          for(let j=-b.w*.5+.41;j<b.w*.5;j+=.79)
            box(b.x+j,b.y,b.z+side*.22,.052,b.h,.053,ink)
      }
    }
    if(!chapel)return
    // One bell and a tall, open belfry, close to the south gable.
    const b=z+d*.5-1.39
    box(x,peak-1.79,b,3.25,1.96,3.25,ink)
    for(const sx of [-1,1])for(const sz of [-1,1])
      box(x+sx*1.25,peak,b+sz*1.25,.325,3.56,.325,cedar)
    cone(x,peak+.98,b,.96,.335,1.58,verdigris)
    cone(x,peak+.98,b,1,1,.144,ink,12)
    box(x,peak+.53,b,.23,2.9,.23,ink)
    box(x,peak+3.39,b,3.5,.28,3.5,ink)
    cone(x,peak+3.65,b,2.53,.07,3.11,ink,4)
    // A single rose window and a row of narrow, dark lancets inside.
    spokeWindow(x-.55,3.02,z-d/2+.23,1.6,[.94,.198,.456],1)
    for(const side of [-1,1]){
      const wall=x+side*(w/2-.32)
      for(let j=-2;j<=2;j++){
        const p=z+j*3.08
        box(wall,0,p,.19,h,.24,cedar)
        beam([wall,h-2.06,p],[wall-side*2.4,h-.16,p],.14,cedar)
        if(j===2)continue
        const a=wall-side*.08
        box(a,1.28,p+1.54,.17,1.92,.81,ink)
        box(a-side*.096,1.38,p+1.54,.04,1.71,.63,[.174,.191,.293],1)
        tri([a-side*.14,3.09,p+1.225],[a-side*.14,3.64,p+1.54],[a-side*.14,3.09,p+1.855],
            [.174,.191,.293],[-side,0,0],1)
      }
    }
  }
  const relief=require('./facades.cjs').relief
  const roofs=[]
  function marshDistrict(){
    // An outer belt of treetops, grounded beyond the perimeter and cheap
    // enough to keep in the existing edge draw.
    const random=W.rng(8219)
    for(const side of [-1,1])for(let i=0;i<58;i++){
      let a=side*(91+random()*18), b=-97+3.38*i
      for(const [x,z] of [[a,b],[b,a]]){
        const h=8+random()*17
        const ground=height(x,z)-1.05
        cone(x,ground,z,h*.142,.01,h*.586,ink,7,0,h*.078)
        cone(x,ground+h*.283,z,h*.126,.01,h*.531,ink,6,0,h*.086)
        cone(x,ground+h*.559,z,h*.085,.01,h*.469,ink,5,0,h*.095)
      }
    }
    // The last pump on the river, an old balance tank and its feeder lines.
    const pump=W.rooms[1], {x,z,h}=pump
    cone(x+4,h,z-1,3.4,3.3,6,steel,14,3)
    for(let i=0;i<4;i++)cone(x+4,h+.5+i*1.65,z-1,3.52,3.52,.21,i===3?rose:ink,14,i===3?1:0)
    cone(x+4,h+6,z-1,3.7,.44,2.2,ink,14)
    cone(x-6,h,z-4,1.81,1.02,17,rust,12,3)
    for(let i=0;i<3;i++)cone(x-6,h+10+i*2.4,z-4,1.43-i*.09,1.4-i*.09,.62,i?ink:pink,10,i?0:1)
    for(let sign of [-1,1]){
      box(x-3,h+1.25,z+sign*1.65,13,.69,.61,rust)
      box(x-9.2,h,z+sign*1.65,.61,1.5,.61,rust)
    }
    // The water gauge sits above just one bay of the sluice house.
    const gate=W.rooms[3], a=gate.x-3.95,b=gate.z+1.4
    box(a,gate.h+.25,b,8.26,3.34,8.82,[.35,.34,.39],12)
    box(a,gate.h+3.55,b,8.85,.42,9.54,ink)
    box(a,gate.h+1.08,b+4.5,7.57,1.68,.2,ink)
    box(a,gate.h+1.22,b+4.62,7.23,1.42,.086,[.362,.674,.552],1)
    for(const sign of [-1,1])box(a+sign*1.99,gate.h+1.08,b+4.69,.119,1.66,.044,ink)
    // The ferry office still has its corrugated awning and timetable boards.
    const pier=W.rooms[6], pierZ=pier.z+pier.d/2
    for(const side of [-1,1]){
      box(pier.x,3.88,pier.z+side*(pier.d/2+1),pier.w+.85,.2,2.56,steel,3)
      box(pier.x,3.77,pier.z+side*(pier.d/2+2.27),pier.w+.85,.14,.098,ink)
      for(let k=-3;k<=3;k++)
        box(pier.x+k*2,3.79,pier.z+side*(pier.d/2+2.34),.93,.07,.092,tint(mint,.49),1)
    }
    box(pier.x-5.25,1.28,pierZ+.24,1.68,1.72,.18,ink)
    box(pier.x-5.25,1.39,pierZ+.34,1.46,1.49,.056,mint,10)
    // Tangled rebar, flood gauges and a broken elevated aqueduct.
    for(const b of W.walls.filter(b=>b.kind==='ruin')){
      const {x,z,w,d,h}=b
      for(let j=0;j<Math.max(w,d)*1.5;j++){
        const dx=x+(random()-.5)*w*.88,dz=z+(random()-.5)*d*.88
        beam([dx,h,dz],[dx+.39*random(),h+.31+random()*1.45,dz+.18],.039,rust)
      }
      box(x,h-.43,z,w+.035,.21,d+.035,ink)
    }
    for(let x of [56,62]){
      box(x,3.39,28,1.06,1.44,1.06,steel)
      box(x,4.14,28,1.1,.21,1.1,rose,1)
    }
    box(59,4.55,28,7.28,.65,1.27,rust,3)
    for(let i=-4;i<=4;i++)box(59+i*.75,4.53,28,.14,.74,1.34,ink)
    // Salt growths take their bearings directly from the floodwall. Root
    // wraps run from the footing to above the broken coping. The taller
    // bony fork grows on the wide section, the low comb on the short pier.
    for(const [x,z,name,scale,side] of [[-16,-34,'slab-jaw',.91,1],[19,32,'slab-comb',.54,-1],
            [36,28,'slab-comb',1.12,1],[12,-28,'slab-jaw',1.15,-1]]){
      const host=W.walls.find(b=>b.kind==='ruin' && b.x===x && b.z===z)
      if(!host || Math.abs(height(x,z))>.01)throw Error('Missing growth footing')
      const span=Math.max(host.w,host.d),across=host.d>host.w
      relief(tri,'slab-roots',x,0,z,side,Math.min(1.52,span*.338),host.h,1,across)
      relief(tri,name,x,host.h-.048,z,side,scale,scale,Math.max(.83,scale),across)
    }
  }
  const ranges=[]
  function batch(x,z,r,fn,level=0){
    let start=used/10;fn();ranges.push({start,count:used/10-start,x,z,r,level})
  }
  tri([-1,-1,0],[3,-1,0],[-1,3,0],ink)
  batch(0,0,200,()=>{
    // Same NW to SE diagonal as the simulation. Interpolated normals smooth
    // only the lighting. Collision and silhouettes use the actual triangles.
    for(let x=-100;x<100;x+=2)for(let z=-100;z<100;z+=2){
      const pond=x>=30&&z>=0
      for(const [a,b] of [[x,z],[x+2,z],[x+2,z+2],[x+2,z+2],[x,z+2],[x,z]]){
        const n=pond?[0,1,0]:normal(a,b)
        const color=pond?[.066,.122,.136]:tint([.104,.146,.116],.86+n[1]*.14)
        vertex([a,height(a,b),b],color,n,pond?6:2)
      }
    }
    W.roads.draw({quad,tri,box,beam,tint},terrain)
    if(silt)marshDistrict()
    else for(let i=0;i<146;i++){
      const a=rand()*6.283,r=96+rand()*16,h=9+rand()**2*68,w=5+rand()*9
      // The playable perimeter is square. Keep even the near corners of
      // non-colliding towers beyond it, including behind the Farm road gate.
      const dx=Math.sin(a),dz=Math.cos(a)
      const edge=Math.min((87+w*.5)/Math.abs(dx),91.5/Math.abs(dz))
      const radius=Math.max(r,edge+(r-96)*.4) // stagger otherwise coplanar facades
      const x=dx*radius,z=dz*radius
      box(x,0,z,w,h,9,ink)
      if(i%3!==0 && z< -86 && w>=8)roofs.push({x,z,w,h})
      if(i%3===0){box(x,h,z,.28,7,.25,ink);box(x,h+7,z,.5,.65,.5,pink,1)}
    }
    for(const b of W.walls){
      const {x,z,w,d,h,kind:k,y}=b
      if(k==='fixture'||k==='post'||k==='station'||k==='riser'||k==='relay-shell')continue // drawn with the lamps and exit gates
      if(k==='tank'){
        cone(x,0,z,1.7,1.65,h,steel,12,3);cone(x,h,z,1.65,.1,1,rust)
        for(let j=1;j<=4;j++)cone(x,j-.12,z,1.73,1.73,.1,ink,12)
        continue
      }
      const tall=k==='flats', structure=['mill','store','barn','concrete'].includes(k)
      const finish=k==='barn'?(silt&&z>=40?[.489,.393,.358]:[.33,.248,.23])
            :k==='concrete'?[.366,.383,.437]:k==='store'?[.278,.301,.375]:[.417,.371,.401]
      const paint=structure?finish:k==='container'?rust:tall?[.108,.13,.15]:k==='cargo'?[.246,.206,.187]:steel
      if(structure){
        const r=W.rooms.find(r=>r.kind===k && Math.abs(r.x-x)<=r.w/2 && Math.abs(r.z-z)<=r.d/2)
        if(!r)throw Error('Wall has no room at '+x+', '+z)
        // Four vertical sides in -Z, +Z, -X, +X order. Keep tile and
        // plaster off the outside of the wooden or corrugated shell.
        const [outside,inside,colour]=require('./facades.cjs').finish(r)
        const skin=[outside,outside,outside,outside,12,12]
        skin[d>w ? (x<r.x?3:2) : (z<r.z?1:0)]=inside
        box(x,y,z,w,h,d,colour,skin)
      }else box(x,y,z,w,h,d,paint,k==='container'?56:k==='ruin'||k==='partition'?55:0)
      if(!y)box(x,0,z,w+.14,.17,d+.14,ink)
      if(tall){
        for(let s of [-1,1])for(let dy=2;dy<h-1;dy+=2.9){
          box(x,dy,z+s*(d/2+.025),w*.9,1,.07,ink)
          for(let j=-2;j<=2;j++)if(rand()<.29)box(x+j*1.35,dy+.14,z+s*(d/2+.08),1,.62,.06,tint(rand()<.7?rose:blue,.46),1)
        }
        box(x,h,z,w+.6,.27,d+.6,ink)
        box(x+w*.5,2,z+d*.5,.15,h-3,.16,rand()<.5?pink:blue,1)
      }
    }
    for(const r of W.rooms){
      const {x,z,w,d,h,kind}=r
      box(x,0,z,w,.028,d,[.083,.101,.17],11)
      box(x,h,z,w+1,.26,d+1,ink)
      for(let j=-w*.5+.51;j<=w*.5;j+=4.34)
        box(x+j,h-.44,z,.21,.44,d,ink)
      for(let s of [-1,1]){
        box(x,h-.3,z+s*(d/2+.25),w+.4,.2,.24,ink)
        for(let j=-d/2;j<=d/2;j+=d/3)
          box(x+s*w/2,0,z+j,.565,h,.215,ink)
      }
      if(kind==='barn'){
        if(silt)gable(r,r===W.rooms[0])
        else for(let s of [-1,1])quad([x+s*w/2,h,z-d/2],[x+s*w/2,h,z+d/2],[x,h+3,z+d/2],[x,h+3,z-d/2],rust,[s,.6,0],3)
      }
      // Pendants and fittings are baked with each interior.
    }
    require('./facades.cjs').draw({W,silt,box,tri,quad,tint})
    for(const {x,z,side,room} of W.doors){
      for(let s of [-1,1])box(x+s*1.733,0,z,.265,3.18,.419,ink)
      box(x,2.927,z,3.7,.269,.415,ink)
      const color=side<0?[.306,.519,.756]:silt&&room==='Tithe barn'?mint:rose
      box(x,3.058,z+side*.544,2.5,.115,.072,color,1)
    }
    if(!silt)for(let x of [-7.3,7.3]){
      cone(x,10,-7,2,1.36,23,ink,12)
      for(let y=15;y<33;y+=5)cone(x,y,-7,1.96-(y-15)*.024,1.94-(y-15)*.024,1.4,rust)
      box(x,33,-7,.4,.4,.4,pink,1)
    }
    // District utility signs. Seven-segment porcelain enamel numerals.
    function number(x,y,z,text,size,col){
      const seg=[[0,2,1,.13],[.5,1.5,.12,1],[.5,.5,.12,1],[0,0,1,.13],[-.5,.5,.12,1],[-.5,1.5,.12,1],[0,1,1,.13]]
      for(const digit of text){
        for(const j of ['012345','12','01643','01623','5612','05623','056234','012','0123456','012356'][Number(digit)]){
          const [dx,dy,w,h]=seg[j]
          box(x+dx*size,y+(dy-h/2)*size,z,w*size,h*size,.038,col,1)
        }
        x+=size*1.42
      }
    }
    if(!silt){
      const r=W.rooms[0], z=r.z+r.d*.5+.285, x=r.x+5.47
      box(x,1.42,z,2.62,2.28,.15,ink)
      number(x-.54,1.806,z+.093,'09',.759,rose)
    }
    // The loading rail is the only deep structural element below the
    // spindle roof. Site-specific interiors supply the rest of the furniture.
    const mill=W.rooms[1]
    for(let j=-1;j<=1;j++){
      const z=mill.z+j*6.4
      box(mill.x,7.75,z,mill.w,.293,.384,ink)
      for(const s of [-1,1]){
        const x=mill.x+s*(mill.w/2-.28)
        box(x,.04,z,.271,9.96,.42,ink)
        beam([x,5.78,z],[x-s*2.15,7.93,z],.13,ink)
      }
    }
    // Insulators and drooping telephone lines sit above the playable volume.
    // The supports land on building walls or existing poles.
    function bundle(a,b,count){
      for(const p of [a,b])p[1]+=height(p[0],p[2])
      for(let k=0;k<count;k++){
        let gap=(k-(count-1)*.5)*.21
        const at=t=>[a[0]+(b[0]-a[0])*t+gap,
             a[1]+(b[1]-a[1])*t-4*t*(1-t)*(1.1+.44*k)+gap*.38,
             a[2]+(b[2]-a[2])*t+gap*.71]
        for(let j=0;j<12;j++)
          beam(at(j/12),at((j+1)/12),k===0?.024:.011,ink)
      }
    }
    if(silt){
      bundle([-6,5.25,69],[-11.7,5.14,56],2)
      bundle([9,5.25,45],[3.6,5.14,40.5],3)
      bundle([30,5.25,-20],[25.7,10,-21.6],4)
      bundle([54,5.25,29],[56,5.18,28],2)
    }else{
      for(const [x,z,y] of [[-11,68,0],[8.7,56.4,5],[-8.7,43.6,5],[11,39,0],[18,20,0]]){
        const ground=height(x,z)
        box(x,y+ground,z,.19,10-y,.19,ink)
        for(let i=0;i<2;i++){
          box(x,ground+9.7-i*.96,z,2.54,.145,.2,ink)
          for(let j=-2;j<=2;j++)box(x+j*.54,ground+9.82-i*.96,z,.12,.26,.12,steel)
        }
        box(x+.24,ground+7.25,z,.53,1,.51,steel)
        for(let j=0;j<6;j++)box(x+.27,ground+7.33+j*.13,z,.53,.046,.55,ink)
      }
      bundle([-11,10,68],[8.7,9.9,56.4],2)
      bundle([-11,8.7,68],[4,11,50],1)
      bundle([8.7,10,56.4],[11,10,39],2)
      bundle([-8.7,9.6,43.6],[11,9.3,39],1)
      bundle([11,9.4,39],[18,9.6,20],2)
      bundle([8.7,9.2,56.4],[23,16,31],2)
      // Anchor the surviving antennas to actual roofs. All three feet
      // remain within the load-bearing footprint, even on the smallest.
      for(const axis of [-48,5,48]){
        const roof=roofs.filter(p=>Math.abs(p.x-axis)<19).sort((a,b)=>b.h-a.h)[0]
        if(!roof)throw Error('No northern roof for antenna '+axis)
        const width=Math.min(roof.w*.24,2.44)
        relief(tri,'signal-mast',roof.x,roof.h,roof.z,1,width,2.12,width)
      }
    }
    // Suspended conductors land on the fittings in streets.cjs.
    for(let i=1;i<W.props.length;i++){
      const a=W.props[i-1],b=W.props[i]
      if(silt&&i===1)continue // first pole feeds the chapel, leaving the dial clear
      if(W.dist(a,b)>45)continue
      const ay=height(a.x,a.z),by=height(b.x,b.z)
      const at=t=>[a.x+(b.x-a.x)*t,5.27+ay+(by-ay)*t-Math.sin(t*Math.PI)*1.43,a.z+(b.z-a.z)*t]
      for(let j=0;j<9;j++)beam(at(j/9),at((j+1)/9),.018,ink)
    }
    if(!silt)for(let s of [-1,1]){
      beam([4+s*2,5,50],[4+s*.28,19,50],.13,ink)
      for(let i=0;i<7;i++)beam([4+s*(2-i*.24),5+i*2,50],[4-s*(1.76-i*.24),7+i*2,50],.068,ink)
    }
    if(!silt){box(4,19,50,.12,4,.12,ink);box(4,23,50,.3,.35,.3,pink,1)}
    for(const {x,z} of W.exits){
      for(let s of [-1,1]){box(x+s*3,0,z,.23,4,.25,steel);box(x+s*3,1,z,.27,2,.27,ink)}
      box(x,4,z,6.8,.25,.34,steel)
    }
    for(let s of [-87,87]){
      box(s,0,0,.4,3,174,ink);box(0,0,s,174,3,.4,ink)
    }
  })
  // Partition static structures once. Keep the ground and skyline indivisible.
  const original=data.subarray(0,used)
  const chunks=new Map()
  for(let start=30;start<used;start+=30){
    let x=0,z=0
    for(let j=0;j<30;j+=10){x+=original[start+j]/3;z+=original[start+j+2]/3}
    const edge=Math.max(Math.abs(x),Math.abs(z))>84
    const cx=edge?0:Math.round(x/36)*36,cz=edge?0:Math.round(z/36)*36
    let key=edge?'edge':cx+','+cz
    if(!chunks.has(key))chunks.set(key,{x:cx,z:cz,r:0,triangles:[]})
    const chunk=chunks.get(key)
    chunk.triangles.push(start)
    for(let j=0;j<30;j+=10)chunk.r=Math.max(chunk.r,Math.hypot(original[start+j]-cx,original[start+j+2]-cz))
  }
  used=30;data=new Float32Array(original.length);data.set(original.subarray(0,30));ranges.length=0
  for(const c of chunks.values())batch(c.x,c.z,c.r,()=>{
    for(const start of c.triangles){data.set(original.subarray(start,start+30),used);used+=30}
  },3)
  const prop=(...args)=>require('./prop-kit.cjs').place(tri,...args)
  // Explicit UVs survive arbitrary triangle ordering, folded paper and the
  // near-detail pass. Store nothing extra in the runtime vertex format.
  const paperUV=new Map()
  function decal(corners,n,m,uv=[[0,1],[1,1],[1,0],[0,0]],c=[.84,.76,.68]){
    for(const i of [0,1,2,2,3,0]){
      paperUV.set(used,uv[i])
      vertex(corners[i],c,n,m)
    }
  }
  const kit={W,silt,batch,box,beam,cone,quad,tri,ring,tint,prop,decal,terrain}
  require('./streets.cjs')(kit)
  const covers=W.caches.filter(p=>p.kind==='Dead drop')
  for(let x=-80;x<=80;x+=20)for(let z=-80;z<=80;z+=20){
    const inCell=p=>p.x>=x-10&&p.x<x+10&&p.z>=z-10&&p.z<z+10
    const detail=[]
    batch(x,z,16,()=>{
      for(const p of W.trees.filter(inCell)){
        const {x,z,h}=p
        const baseY=height(x,z)
        cone(x,baseY-.14,z,.24,.04,h+.14,[.105,.084,.07],5)
        if(!p.bare){
          // Each crown has a sparse, irregular fringe. The smaller branches
          // share its hue, so a distant tree still reads as one ink shape.
          const rnd=W.rng(Math.round(234*x-723*z))
          for(let j=0;j<5;j++){
            let height=baseY+h*(.21+j*.138),radius=h*(.165-.021*j)
            cone(x,height,z,radius*.74,.025,h*.28,[.053,.116+j*.008,.096],7,4,h*.083)
            for(let k=0;k<9;k++){
              const a=k*.698+j*1.4+rnd()*.31,dx=Math.sin(a),dz=Math.cos(a),r=radius*(.62+rnd()*.69)
              const tip=[x+dx*r,height-rnd()*h*.057,z+dz*r]
              const base=[x+dx*.16,height+h*.15,z+dz*.16]
              const wing=side=>[x+dx*r*.56+dz*side*r*.27,height+h*.035,z+dz*r*.56-dx*side*r*.27]
              const col=tint([.058,.114,.088],.64+rnd()*.46)
              const fleck=[tip[0]+dz*r*.18,tip[1]+h*.048,tip[2]-dx*r*.18]
              const end=[tip[0]+dx*r*.13,tip[1]+h*.008,tip[2]+dz*r*.13]
              if(k%2)detail.push(()=>tri(wing(1),fleck,end,col,[dx,.57,dz],4))
              detail.push(()=>tri(base,wing(-1),tip,col,[dx,.57,dz],4))
              detail.push(()=>tri(base,tip,wing(1),tint(col,.8),[dx,.75,dz],4))
            }
          }
        }
        else for(let j=0;j<6;j++)beam([x,baseY+h*(.32+j*.1),z],[x+rand()*4-2,baseY+h*(.51+j*.1),z+rand()*3-1.5],.055,ink,4)
      }
      for(const p of W.bushes.filter(inCell)){
        if(silt&&p.x>30&&p.z>0){
          // Split clumps let light break through, preserving a dense silhouette
          // at distance. Seed heads and blade tips move with the gust shader.
          const random=W.rng(Math.round(p.x*731+p.z*67))
          for(let i=0;i<28;i++){
            const a=i*2.4,r=.18+random(),dx=Math.sin(a),dz=Math.cos(a)
            const x=p.x+dx*r,z=p.z+dz*r,h=p.h*(1.36-.47*r+random()*.28)
            const width=.073+random()*.078,tip=[x+dx*.32,h,z+dz*.32]
            tri([x-dz*width,0,z+dx*width],[x+dz*width,0,z-dx*width],tip,verdigris,[dx,.93,dz],4)
            if(i%5===0)beam(tip,[tip[0],h+.18,tip[2]],.034,rust,4)
          }
          // At close range, partially submerged leaves and faintly luminous
          // spores pick out the waterline. Keep them in the near foliage pass.
          for(let i=0;i<7;i++){
            const angle=i*2.4, r=.7+random()*.88
            const x=p.x+Math.sin(angle)*r, z=p.z+Math.cos(angle)*r
            const y=.016+random()*.03,w=.1+random()*.16
            detail.push(()=>{
              const at=j=>[x+Math.sin(angle+j)*w,y,z+Math.cos(angle+j)*w]
              for(let j=0;j<5;j++)tri([x,y,z],at(j),at(j+1),verdigris)
              if(i%3===0)beam([x,y,z],[x+.042,y+.052,z],.027,tint(mint,.29),1)
            })
          }
          continue
        }
        // One opaque shaded core and a ring of loose pointed leaves. The old
        // six closed cones read as a group of green rocks around the paths.
        const land=height(p.x,p.z)
        let leaves=W.rng(Math.round(p.x*311+p.z*87))
        const tintA=[.059,.107,.087],tintB=[.115,.173,.113]
        for(let j=0;j<3;j++){
          const a=j*2.094, cx=p.x+Math.cos(a)*.374,cz=p.z+Math.sin(a)*.374
          const h=p.h*(.552+.276*leaves())
          cone(cx,land-.23,cz,.556,.496,h*.69+.23,tintA,6,4,.061)
          cone(cx,land+h*.65,cz,.496,.032,h*.37,tintB,6,4,.036)
        }
        for(let j=0;j<33;j++){
          const a=j*2.4, dx=Math.cos(a),dz=Math.sin(a),r=.32+leaves()*.858
          const h=p.h*(1.123-r*.497+leaves()*.34)
          const w=.068+leaves()*.158
          const base=[p.x+dx*r*.38,land+h*.21,p.z+dz*r*.38]
          const peak=[p.x+dx*r*1.26,land+h,p.z+dz*r*1.26]
          const a0=[p.x+dx*r*.82+dz*w,land+h*.69,p.z+dz*r*.82-dx*w]
          const a1=[p.x+dx*r*.876-dz*w,land+h*.628,p.z+dz*r*.876+dx*w]
          const col=tint(tintB,.68+leaves()*.79)
          const leaf=()=>{
            tri(base,a0,peak,col,[dx,.676,dz],4)
            tri(base,peak,a1,tint(col,.758),[dx,.54,dz],4)
          }
          if(j%3===0)leaf()
          else detail.push(leaf)
        }
      }
    })
    let patches=[]
    for(let i=0;i<98;i++){
      const a=x+rand()*20-10,b=z+rand()*20-10
      if(W.roads.at(a,b,.7)||W.dressing.clear.some(r=>W.inside({x:a,z:b},r,.36))||W.rooms.some(r=>W.inside({x:a,z:b},r,1.32)))continue
      const blade=(.25+rand()*.5)*(silt&&a>30&&b>0?1.65:1)
      if(!silt&&((a>7.6&&a<25.5&&b> -38.9&&b< -20.5)||(Math.abs(a+18)<4.74&&Math.abs(b-51)<3.9)))continue
      patches.push([a,b,blade])
    }
    for(const level of [1,2])batch(x,z,16,()=>{
      if(level===1)for(const fn of detail)fn()
      const rnd=W.rng((x+92)*8192+z+92)
      for(const [a,b,h] of patches)for(let i=0;i<12;i++){
        const dx=a+rnd()*2-1,dz=b+rnd()*2-1,sz=h*(.52+.64*rnd()),w=level===1?.048:.128
        const bend=.43*(rnd()-.5)
        // Skip individual roots after sampling. Surrounding grass stays in
        // place and cannot poke through a flush utility cover.
        if(covers.some(c=>(dx-c.x)**2+(dz-c.z)**2<.49**2))continue
        if(level===2&&i%3)continue
        const y=height(dx,dz)
        tri([dx-w,y-.045,dz-w*.8],[dx+w,y-.045,dz+w*.8],[dx+bend,y+sz,dz],[.14,.197,.104],[0,1,0],4)
      }
    },level)
  }

  require('./interiors.cjs')(kit)
  require('./landmarks.cjs')(kit)
  require('./dress.cjs').draw(kit)

  const parts=[]
  function array(list){parts.push(Buffer.from(new Float32Array(list).buffer))}
  if(ranges.length>512||used/10>19999999)throw Error('District exceeds native batch budget')
  console.log(W.rooms[0].name,ranges.length+' batches, '+used/30+' triangles')
  array([ranges.length,used/10])
  for(const b of ranges)array([b.start,b.count,b.x,b.z,b.r,b.level])
  // 16-byte vertices. Signed position step is 1/256 metre.
  const packed=Buffer.alloc(16*used/10)
  for(let i=0,j=0;i<used;i+=10,j+=16){
    for(let axis=0;axis<3;axis++){
      packed.writeInt16LE(packedCoord(data[i+axis]),j+2*axis)
      packed[j+6+axis]=Math.min(255,Math.round(data[i+3+axis]*255))
      packed.writeInt8(Math.round(data[i+6+axis]*127),j+9+axis)
    }
    packed[j+12]=data[i+9]
    // Three spare bytes give a rectangular wall its own left, right and
    // top edge distances in eighths of a metre. The fragment shader can
    // draw cast ink shadows on the wall without extra trim triangles.
    if(data[i+9]>=20 && data[i+9]<44) {
      const [u,v]=paperUV.get(i)
      packed[j+13]=Math.round(u*255)
      packed[j+14]=Math.round(v*255)
    }else if(data[i+9]===4){
      // Wind weight is relative to the root even below sea level.
      const local=data[i+1]-height(data[i],data[i+2])
      packed[j+13]=Math.max(0,Math.min(255,Math.round(420*local)))
    }
    if((data[i+9]===12 || (data[i+9]>=54 && data[i+9]<=59))&&Math.abs(data[i+7])<.1) {
      const s=i-i%30,a=Math.abs(data[i+6])>.5?2:0
      const lo=Math.min(data[s+a],data[s+a+10],data[s+a+20])
      const hi=Math.max(data[s+a],data[s+a+10],data[s+a+20])
      const top=Math.max(data[s+1],data[s+11],data[s+21])
      const dist=v=>Math.min(255,Math.max(0,Math.round(8*v)))
      packed[j+13]=dist(data[i+a]-lo)
      packed[j+14]=dist(top-data[i+1])
      packed[j+15]=dist(hi-data[i+a])
    }
  }
  // One sample in the ground material gives occlusion and all three surface
  // weights. Supersample only during the offline bake. Boardwalks have their
  // own geometric planks and keep the original water beneath them.
  const surface=Buffer.alloc(512*512*4)
  for(let z=0,i=0;z<512;z++)for(let x=0;x<512;x++,i++){
    surface[i*4]=shadow[i]
    for(const dx of [.25,.75])for(const dz of [.25,.75]){
      const kind=W.roads.at((x+dx)*.375-96,(z+dz)*.375-96)
      if(kind&&kind!==3)surface[i*4+(kind===4?3:kind)]+=63
    }
  }
  parts.push(packed,surface)
  fs.writeFileSync(silt?'assets/silt.bin.gz':'assets/kestrel.bin.gz',zlib.gzipSync(Buffer.concat(parts),{level:9}))
  let out='// Baked with tools/geometry.cjs. Do not hand edit.\n'
  const n=v=>Math.round(v*10000)/10000
  const emit=(type,name,list,fn)=>{out+='inline const std::vector<'+type+'> '+name+'={\n'+list.map((p,i)=>' {'+fn(p,i).join(',')+'}').join(',\n')+'\n};\n'}
  const pos=p=>[n(p.x),n(p.z)]
  emit('Block','blocks',W.walls,p=>[...pos(p),n(p.w),n(p.d),n(p.h),n(p.y),+(p.kind==='barn'||p.kind==='store')])
  emit('Block','trunks',W.trees,p=>[...pos(p),.32,.32,n(p.h)])
  emit('Block','bushes',W.bushes,p=>[...pos(p),2.2,2.2,n(p.h)])
  emit('Room','rooms',W.rooms,p=>[...pos(p),p.w,p.d,p.h,JSON.stringify(p.name)])
  emit('Door','doors',W.doors,(p,i)=>[...pos(p),Math.floor(i/2)])
  emit('Vec','spawns',W.spawns,pos)
  emit('Vec','approaches',W.approaches,pos)
  emit('Vec','homes',W.homes,pos)
  emit('Exit','exits',W.exits,p=>[...pos(p),JSON.stringify(p.name)])
  emit('Light','lamps',W.lamps,p=>[...pos(p),n(p.y+height(p.x,p.z)),p.tint])
  const sites=require('./loot-sites.cjs').measure(W,silt,packed)
  emit('Site','sites',sites,p=>[...pos(p),JSON.stringify(p.kind),
    ...(p.fixture||p.pool?[n(p.sx),p.sy,n(p.sz),p.axis]:[]),
    ...(p.pool?['Pool::'+p.pool]:[])])
  out+='inline constexpr std::array<Vec,6> crossings{{'+W.crossings.map(p=>'{'+pos(p).join(',')+'}').join(',')+'}};\n'
  out+='inline constexpr std::array<float,6> crossingWidths{{'+W.crossings.map(p=>n(p.w)).join(',')+'}};\n'
  emit('RouteSegment','pathSegments',W.roads.segments,p=>[...pos(p),n(p.X),n(p.Z),n(p.r),p.kind])
  if(!silt){
    for(const key of ['kioskArea','canopy','apron']){
      const b=W[key]
      out+='inline constexpr Block '+key+'={{'+pos(b).join(',')+'},'+[b.w,b.d,b.h].join(',')+'};\n'
    }
    out+='inline constexpr Vec kioskOpenings[]={' + W.ports.map(b=>'{'+pos(b).join(',')+'}').join(',')+'};\n'
  }
  const header=silt?'src/silt.inc':'src/world.inc'
  if(!fs.existsSync(header)||fs.readFileSync(header,'utf8')!==out)fs.writeFileSync(header,out)
}
bake()
