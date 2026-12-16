// District set dressing. All coordinates in metres, +Z is the local front.
// A placement contributes to the solid index, the mesh, and (optionally) the
// fixed raid site list from one record, irrespective of the graphics preset.
'use strict'
const meshes=require('./prop-kit.cjs')
const {surfaces}=require('./furnishings.cjs')
const {cos,sin,PI}=Math
const E=PI/2,W=-E,N=PI,S=0
const cache=new Map()
function bounds(name){
  if(!cache.has(name)){
    const pts=meshes.mesh(name).flatMap(f=>f.points)
    cache.set(name,[0,1,2].map(i=>{
      const v=pts.map(p=>p[i]);return [Math.min(...v),Math.max(...v)]
    }))
  }
  return cache.get(name)
}
function point(p,u,y,d) {
  const a=cos(p.yaw),b=sin(p.yaw)
  return [p.x+(a*u+b*d)*p.scale,p.y+y*p.scale,p.z+(a*d-b*u)*p.scale]
}
function plan(world,silt) {
  const {walls,rooms,inside,bushes,trees,caches,lamps,apron}=world
  const props=[],prints=[],sweep=[],runs=[],local=[],clear=[]
  function clearPatch(x,z,w,d,pad=.4){
    clear.push({x,z,w:w+2*pad,d:d+2*pad})
  }
  function solid(x,z,w,d,h,asset,y=0,kind='fixture'){
    const part={x,z,w,d,h,kind,y,asset}
    walls.push(part)
    if(!y)clearPatch(x,z,w,d)
    return part
  }
  const floor=(x,z)=>rooms.some(b=>inside({x,z},b))?.028:!silt&&inside({x,z},apron)?.004:0
  function put(name,x,z,yaw=0,y=null,scale=1,collision=y===null){
    const base=floor(x,z),p={name,x,y:y??base,z,scale,yaw}
    const [[x0,x1],[,h],[z0,z1]]=bounds(name),a=Math.abs(cos(yaw)),b=Math.abs(sin(yaw))
    const w=(x1-x0)*scale,d=(z1-z0)*scale
    p.w=w*a+d*b;p.d=d*a+w*b;p.h=h*scale
    p.near=Math.max(w,d,p.h)<.86&&!collision
    if(name==='corner-post')p.grade=true
    props.push(p)
    if(collision){
      const [u,,v]=point(p,(x0+x1)*.5,0,(z0+z1)*.5)
      solid(u,v,p.w,p.d,p.h,name,p.y>base+.05?p.y:0)
    }
    return p
  }
  // Lids and papers are separate from upright furniture. A small object can
  // rest on a measured deck without receiving a player-sized collision box.
  const small=(name,x,z,yaw=0,y=null,scale=1)=>put(name,x,z,yaw,y,scale,false)
  function top(p,name,u,d,turn=0,y=p.h,scale=1){
    const [x,h,z]=point(p,u,y,d)
    return small(name,x,z,p.yaw+turn,h+.003,scale)
  }
  function lamp(x,z,y,tint){
    const source={x,z,y,tint}
    lamps.push(source)
    return source
  }
  const print=(tile,x,y,z,w,h,yaw=0,frame=false,angle=0)=>prints.push({tile,x,y,z,w,h,yaw,frame,angle})
  const litter=(x,z,count=7,r=1.7,tile=null)=>sweep.push({x,z,count,r,tile})
  const run=(paths,options={})=>runs.push({paths,options})
  const art=(x,z,r,draw,level=0)=>local.push({x,z,r,draw,level})
  function booth(name,x,z,yaw){
    const bus=name==='bus-shelter',w=bus?3.96:1.09,d=bus?1.46:1.04
    const p=small(name,x,z,yaw)
    const cross=Math.abs(sin(yaw))>.5
    const part=(u,v,w,d,h,y=0)=>{
      const [a,,b]=point(p,u,0,v)
      solid(a,b,cross?d:w,cross?w:d,h,name,y)
    }
    part(0,-d/2,w,.105,2.29)
    for(let sign of [-1,1])part(w*sign/2,0,.11,d,2.29)
    if(bus)part(0,0,4.121,1.72,.244,2.336)
    else part(0,0,1.20,1.192,.32,2.08)
    if(bus)part(-.33,-.344,2.91,.441,.523)
    else part(0,-.37,.54,.21,1.62)
    clearPatch(x,z,p.w,p.d)
  }
  // Visual and interaction positions are deliberately separate. The pickup
  // sits on the exact shelf, while pathfinding aims at clear floor in front.
  // Slots use fixed indices in snapshots, immediately after the mission sites.
  function stock(name,x,z,yaw,kind='Salvage',tier=0,dx=0,y=null){
    const p=put(name,x,z,yaw,y,1,true)
    const [u,v,d]=surfaces[name][tier]
    const [sx,sy,sz]=point(p,u+dx,v,d)
    const [ax,,az]=point(p,dx,0,bounds(name)[2][1]+.98)
    caches.push({x:ax,z:az,kind,sx,sy,sz,fixture:name,axis:Math.round(yaw/(PI/2)+4)%4})
    clearPatch(ax,az,1.22,1.22)
    return p
  }
  function stack(x,z,yaw=0,boxes=2){
    const skid=put('pallet',x,z,yaw)
    const deck=top(skid,'crate',0,0)
    if(boxes===2)top(deck,'carton',.095,0,.09)
    else if(boxes===3){
      top(deck,'fuel-can',-.335,.105,.082)
      top(deck,'toolbox',.205,-.048,-.056)
    }
    walls.at(-1).h=skid.h+deck.h+(boxes===2?.47:boxes===3?.52:0)
  }
  // Fences use a 2.5 m pitch. The low side of a broken bay and mesh above
  // the solid kick plate stay open to light and sound.
  function fence(x,z,yaw,pattern,pitch=2.5,rise=1){
    const styles={m:'mesh-fence',s:'sheet-fence',t:'timber-fence',g:'gate',
      b:'brick-wall',r:'broken-wall',c:'concrete-wall',l:'short-wall'}
    const group={x,z,yaw,y:0,scale:1}
    const cross=Math.abs(sin(yaw))>.5
    for(let i=0;i<pattern.length;i++){
      const ch=pattern[i]
      if(ch===' ')continue
      const [a,,b]=point(group,pitch*i,0,0)
      const p=small(styles[ch],a,b,yaw)
      if(rise!==1){p.rise=rise;p.h*=rise}
      // Match a span between existing structures without stretching its
      // height, repeating a post or leaving a crack in the collision line.
      if(pitch!==2.5){
        p.span=pitch/2.5
        if(cross)p.d*=p.span
        else p.w*=p.span
      }
      if(ch==='r'){
        for(let k=0;k<4;k++){
          let [cx,,cz]=point(p,(k-1.5)*pitch/4,0,0)
          solid(cx,cz,cross?.3:pitch/4,cross?pitch/4:.3,[1.92,1.46,1.13,.7][k],p.name)
        }
      }else solid(a,b,p.w,p.d,ch==='m'||ch==='g'?.39:p.h,p.name)
      p.grade=true
    }
  }
  const helpers={put,small,top,stock,lamp,print,litter,run,art,solid,stack,fence,booth,N,S,E,W}
  if(silt)require('./dress-marsh.cjs')(helpers)
  else require('./dress-kestrel.cjs')(helpers)
  require('./life.cjs').dress(helpers,silt)
  // Register after every shelf so adding a cellar never renumbers older
  // search sites. Two short feet straddle a raised rib of the sloped leaf.
  for(const p of props)if(p.name==='cellar-doors'){
    const [sx,,sz]=point(p,-.581,0,.38)
    const [x,,z]=point(p,-.581,0,1.88)
    const sy=.854
    art(sx,sz,.6,({box,terrain})=>{
      const base=terrain.height(sx,sz)
      const ink=[.035,.045,.07],iron=[.176,.223,.244]
      for(const side of [-1,1]){
        box(sx+side*.183,base+.467,sz+.063,.052,sy-.53,.115,ink)
        box(sx+side*.183,base+.748,sz,.052,.055,.349,iron)
      }
      box(sx,base+sy-.063,sz,.534,.063,.355,iron)
      box(sx,base+sy,sz-.154,.534,.079,.043,ink)
      box(sx,base+sy-.049,sz+.181,.235,.035,.018,[.9,.467,.164])
    })
    caches.push({x,z,kind:'Cellar hatch',sx,sy,sz,fixture:p.name,axis:0})
    clearPatch(x,z,1.22,1.22)
  }
  world.crossings=require('./crossings.cjs')(world,silt,helpers)
  // Ground drops follow the numbered search sites and never move them.
  require('./hides.cjs').plan(world,silt,helpers)
  require('./circuit.cjs').plan(world,silt,helpers)
  require('./watch.cjs').plan(world,silt,helpers)
  require('./arrivals.cjs')(world,silt,helpers)
  for(const list of [trees,bushes])for(let i=list.length-1;i>=0;i--)
    if(clear.some(b=>inside(list[i],b,.32)))list.splice(i,1)
  return {props,prints,sweep,runs,local,clear}
}
function draw(kit) {
  const {W:world,terrain,batch,prop,tri,box,decal}=kit
  const {height}=terrain
  const {props,prints,sweep,runs,local}=world.dressing
  const cells=new Map()
  function add(x,z,r,fn,level=0){
    const size=level?24:32
    const a=Math.round(x/size)*size,b=Math.round(z/size)*size,key=[a,b,level].join(',')
    if(!cells.has(key))cells.set(key,{x:a,z:b,level,r:0,parts:[]})
    const cell=cells.get(key)
    cell.r=Math.max(cell.r,Math.hypot(a-x,b-z)+r)
    cell.parts.push(fn)
  }
  for(const p of props)add(p.x,p.z,Math.hypot(p.w,p.d)*.6+.3,()=>{
    if(!p.grade)prop(p.name,p.x,p.y+height(p.x,p.z),p.z,p.scale,p.yaw)
    else{
      // Fence ends land on the same sample as the adjoining bay.
      // The bottom corners of a long, solid section can straddle a
      // hollow. Extend its backing into the soil without moving the cap.
      const masonry=['brick-wall','broken-wall','concrete-wall'].includes(p.name)
      const tilt=([x,y,z])=>{
        if(p.rise)y*=p.rise
        if(p.span){
          if(p.w>p.d)x=p.x+(x-p.x)*p.span
          else z=p.z+(z-p.z)*p.span
        }
        const base=p.name==='corner-post'&&y>.1?height(p.x,p.z):height(x,z)
        return [x,y+base-(masonry&&y<.01?.27:.04),z]
      }
      meshes.place((a,b,c,...args)=>tri(tilt(a),tilt(b),tilt(c),...args),
        p.name,p.x,p.y,p.z,p.scale,p.yaw)
    }
  },+p.near)
  for(const p of prints)add(p.x,p.z,p.w,()=>wallPrint(kit,p),p.w<.79?1:0)
  for(const group of sweep)add(group.x,group.z,group.r+1,()=>scatter(kit,group),1)
  for(const {x,z,r,draw,level} of local)add(x,z,r,()=>draw(kit),level)
  for(const {paths,options} of runs){
    const v=paths.flat(),xs=v.map(p=>p[0]),zs=v.map(p=>p[2])
    const x=(Math.max(...xs)+Math.min(...xs))*.5,z=(Math.max(...zs)+Math.min(...zs))*.5
    const radius=Math.max(...v.map(([a,,b])=>Math.hypot(x-a,z-b)))+1
    add(x,z,radius,()=>require('./pipe-network.cjs').network(kit,paths,options))
  }
  for(const c of cells.values())batch(c.x,c.z,c.r,()=>{for(const draw of c.parts)draw()},c.level)
}
function wallPrint({decal,terrain,quad},p){
  const {w,h,yaw,frame,angle}=p,n=[sin(yaw),0,cos(yaw)]
  const y=p.y+h/2+terrain.height(p.x,p.z)
  function rect(a,b,push){
    const pos=(u,v)=>{
      const dx=u*cos(angle)-v*sin(angle)
      return [p.x+dx*n[2]+push*n[0],y+u*sin(angle)+v*cos(angle),p.z-dx*n[0]+push*n[2]]
    }
    return [pos(-a,-b),pos(a,-b),pos(a,b),pos(-a,b)]
  }
  if(frame){
    quad(...rect(.5*w+.055,.5*h+.055,-.013),[.037,.026,.048],n,13)
    quad(...rect(.5*w+.027,.5*h+.027,-.006),[.77,.62,.395],n,13)
  }
  decal(rect(w*.5,h*.5,0),n,20+p.tile)
}
// Paper bundles snag on steps and collect along walls. A bent edge gets a
// second face, with UVs continuous across the fold and a short dark underside.
function scatter({W,silt,terrain,decal,tri},p) {
  const rnd=W.rng(Math.round(39143*p.x+14711*p.z))
  const floor=(x,z)=>W.rooms.some(r=>W.inside({x,z},r))?.028:!silt&&W.inside({x,z},W.apron)?.004:0
  for(let i=0;i<p.count;i++){
    const t=rnd()*PI*2,r=Math.sqrt(rnd())*p.r
    const x=p.x+r*cos(t),z=p.z+r*sin(t)
    if(W.walls.some(b=>!b.y&&W.inside({x,z},b,.05)))continue
    const angle=rnd()*6.28,size=.145+.225*rnd()
    const w=size*(rnd()>.35?.78:1.36),h=size*1.12
    const col=rnd(),tile=p.tile??(12+Math.floor(rnd()*6))
    const offset=floor(x,z)+.010+(i%3)*.004
    const at=(u,v,lift=0)=>{
      const a=x+(u-.5)*w*cos(angle)+(v-.5)*h*sin(angle)
      const b=z-(u-.5)*w*sin(angle)+(v-.5)*h*cos(angle)
      return [a,terrain.height(a,b)+offset+lift,b]
    }
    if(col<.22){
      // Small dirty scraps without repeatable printed marks.
      const c=col<.07?[.17,.127,.094]:[.4,.34,.231]
      tri(at(.2,.55),at(.79,.86),at(.54,.21,.048),c,[0,1,0])
      tri(at(.2,.55),at(.54,.21,.048),at(0,.4),c,[0,.75,-.63])
      continue
    }
    const edge=.57+rnd()*.34,fold=.013+rnd()*.059
    const uv=(a,b)=>[[0,b],[1,b],[1,a],[0,a]]
    decal([at(0,edge),at(1,edge),at(1,0),at(0,0)],[0,1,0],20+tile,uv(0,edge))
    decal([at(0,1,fold*.15),at(1,1,fold),at(1,edge),at(0,edge)],
          [-.44*sin(angle),.88,-.44*cos(angle)],20+tile,uv(edge,1))
  }
}
module.exports={plan,draw,bounds}
