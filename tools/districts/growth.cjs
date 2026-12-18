// Rooted cover. Plant communities follow the survey, not a uniform world
// scatter. The active wind pass adds the tips of branches and the smaller
// blades. All trunks and the bulk of concealing brush survive at range.
'use strict'
const {asset,install,draw}=require('./catalogue.cjs')
const {convert,tint,C}=require('./mesh.cjs')
const {coord}=require('./land.cjs')
const pi=Math.PI
const palettes=[
  {},
  {fir:[.097,.173,.142],pine:[.27,.39,.247],moss:[.199,.24,.183],bud:[.723,.713,.263],pink:C.rust},
  {fir:[.088,.136,.184],pine:[.213,.432,.414],moss:[.129,.311,.261],grass:[.234,.394,.318],bud:C.chalk},
  {fir:[.168,.145,.168],pine:[.339,.269,.242],moss:[.352,.304,.203],grass:C.clay,pink:C.gold}
]
const lee=[.14,.232,.183],lime=[.335,.476,.251],straw=[.447,.373,.191]
// A mature ash can reach well beyond the cut strip. Use the evaluated
// crown, the actual conductor endpoints and clearance for wind at both
// detail levels. Keep the same roots and spacing when a younger tree fits.
function trimCrowns(ctx){
  const wires=[],sizes=new Map()
  const span=(x,z,u,v,low,pad)=>{
    const dx=u-x,dz=v-z
    wires.push({x,z,dx,dz,len:dx*dx+dz*dz,low:low-.25,pad:pad+.26})
  }
  for(const {p,q,sag,r} of ctx.distribution.spans)
    span(p[0],p[2],q[0],q[2],Math.min(p[1],q[1])-sag-r,r)
  // Allow for the service tap, porcelain and short links over the fuse.
  for(const {x,y,kind} of ctx.distribution.nodes)if(kind==='pole')
    span(x,y,x,y,ctx.height(x,y)+4.4,1.41)
  for(const [x,z,u,v,,count] of ctx.telegraph.links)
    span(x,z,u,v,count===1?4.95:Math.min(ctx.height(x,z),ctx.height(u,v))+7.65,.59)
  for(const [x,z,u,v] of ctx.transmission.links)
    span(x,z,u,v,9.5,4.1)
  return (id,x,z,r,h)=>{
    if(!sizes.has(id)){
      const {points}=asset(id)
      sizes.set(id,[Math.max(...points.map(([x,,z])=>Math.hypot(x,z))),Math.max(...points.map(p=>p[1]))])
    }
    const [width,top]=sizes.get(id),radius=width*r,H=top*r*h,y=ctx.height(x,z)
    let scale=1
    for(const w of wires){
      if(w.low>=y+H*scale)continue
      const u=x-w.x,v=z-w.z,t=w.len?Math.max(0,Math.min(1,(u*w.dx+v*w.dz)/w.len)):0
      const d=(u-t*w.dx)**2+(v-t*w.dz)**2
      if(d<(radius*scale+w.pad)**2)
        scale=Math.max((w.low-y)/H,(Math.sqrt(d)-w.pad)/radius)
    }
    return r*scale
  }
}
function growth(ctx){
  const {mesh,roll,height,rows,bank,forest,yard,crop,inBounds,footprint,claim,paving}=ctx
  const salt=ctx.key==='S',tiles=new Map()
  const bin=(x,z)=>{
    const k=Math.floor(x/29)+Math.floor(z/29)*100
    if(!tiles.has(k))tiles.set(k,{plants:[],tufts:[]})
    return tiles.get(k)
  }
  const clipped=new Uint8Array(550000)
  // Labourers keep the line under the three feeds cut back. Briars
  // can still get established beneath the wires.
  for(const [x,y,u,v] of ctx.power)
    ctx.band({x,y},{x:u,y:v},3.2,i=>{clipped[i]=1})
  for(const [x,y,u,v] of ctx.transmission.links)
    ctx.band({x,y},{x:u,y:v},5.75,i=>{clipped[i]=1})
  for(const [x,y,u,v] of ctx.telegraph.links)
    ctx.band({x,y},{x:u,y:v},2.28,i=>{clipped[i]=1})
  const reserved=ctx.occupied.slice(),trim=trimCrowns(ctx)
  function plant(id,x,z,r=1,tall=1,angle=roll()*pi*2){
    if(!inBounds(x,z,1)||paving(x,z))return false
    const tree=id!=='rushes'&&id!=='thorn'
    if(tree&&clipped[coord(x,z)])return false
    const d=({'wind-pine':2.21,ash:3.5,pollard:3.52,snag:1.46,thorn:1.518,rushes:.52,apple:3.41})[id]*r
    const f=mesh.frame(x,z,angle,height(x,z))
    if(!footprint(f,d,d))return false
    if(tree)r=trim(id,x,z,r,tall)
    const colour=roll(),tone=colour<.48?0:colour<.71?1:colour<(tree?.945:.907)?2:3
    const style={width:r,height:r*tall,depth:r,value:.623+roll()*.391,paint:palettes[tone],defer:true,root:true}
    install(ctx,f,id,style)
    if(id==='rushes'&&style.height>.865){
      // Only the lower continuous mass hides someone. The separate seed
      // heads above the belt are visible but do not block a guard's eyes.
      rows.bushes.push([...convert(x,z),.982*r,.948*r,.869*style.height])
    }
    bin(x,z).plants.push({f,id,style})
    claim(f,d*.87,d*.87)
    return true
  }
  // Rows run with the plough. Missing trees leave short funnels and
  // windfalls at the ends. Retain a strip round the field for the cart.
  for(const [i,[x,z,w,d,a]] of ctx.field.entries()){
    const root=mesh.frame(x,z,a)
    const orchard=salt?[1,2,4,8].includes(i):[0,3,5,6,8,9].includes(i)
    if(!orchard)continue
    for(let u=3.2;u<w-1.2;u+=6.67)for(let v=2.85;v<d-1;v+=6.11){
      const [a,,b]=root.pt(u-w/2+.51*roll(),0,v-d/2+.59*roll())
      if(roll()>.162&&crop(a,b))plant('apple',a,b,.818+.201*roll(),.89+.165*roll())
    }
  }
  // Conifer clumps follow the dry ridges. A small number of dead snags
  // mark the transition to the water and the sunlit part of a clearing.
  for(const [x,z,w,h] of ctx.groves){
    for(let n=Math.ceil(w*h*.216);n>0;n--){
      const r=Math.sqrt(roll()),theta=roll()*pi*2
      const a=x+w*r*Math.cos(theta),b=z+h*r*Math.sin(theta)
      if(!inBounds(a,b)||!forest(a,b)||crop(a,b))continue
      const t=roll(),id=bank(a,b)?'pollard':t<(salt?.79:.65)?'wind-pine':t<.946?'ash':'snag'
      plant(id,a,b,.741+.584*roll(),.934+.237*roll())
    }
  }
  // Clusters on village greens, in cuts and along former field drains.
  // Keep the yards largely open. In gardens the ash follows the road.
  for(const lane of ctx.line){
    if(lane.type!=='road'&&lane.type!=='service')continue
    const f=mesh.frame(lane.a.x,lane.a.y,lane.theta)
    for(const s of [-1,1]){
      const interval=10+roll()*4
      if(roll()>.53)continue
      for(let j=4.8;j<lane.length-3;j+=interval){
        const [x,,z]=f.pt(j,0,s*(lane.w*.5+4.39))
        if(!yard(x,z)||bank(x,z))continue
        plant('ash',x,z,.829+roll()*.23,1.19)
      }
    }
  }
  for(let j=0;j<(salt?1093:817);j++){
    const x=120+roll()*760,z=66+roll()*418
    if(crop(x,z)||forest(x,z))continue
    const shore=bank(x,z),estate=yard(x,z)
    if(estate&&roll()<.57)continue
    const species=shore?'pollard':estate?'ash':roll()>.49?'wind-pine':'ash'
    const n=estate?1:2+Math.floor(roll()*4)
    for(let k=0;k<n;k++){
      const v=k?roll()*6.283:0,m=k?3.98+roll()*5.712:0
      const a=x+Math.cos(v)*m,b=z+Math.sin(v)*m
      if(crop(a,b))continue
      const kind=k&&roll()<.103?'snag':species
      plant(kind,a,b,.702+roll()*.51,1+roll()*.184)
    }
  }
  // Reed beds have scalloped edges, never a continuous visual wall.
  // Thorns prefer the broken margins of the yards and the shape of the wood.
  for(let j=0;j<(salt?2170:1670);j++){
    const x=120+roll()*760,z=66+roll()*418
    const damp=bank(x,z)
    if(damp||(!crop(x,z)&&(!yard(x,z)||roll()<.49))){
      const count=damp?11:5
      const a=roll()*pi
      for(let i=0;i<count;i++){
        const t=i-count*.5
        const u=x+t*Math.cos(a)*1.237+roll()*1.892,v=z+t*Math.sin(a)*1.237+roll()*1.75
        if(damp!==bank(u,v))continue
        plant(damp?'rushes':'thorn',u,v,.69+roll()*.528,.806+roll()*.378)
      }
    }
  }
  // A movable sightline must stay the same in low detail. Short ground
  // cover can therefore be culled early. It never counts as concealment.
  let grass=0
  for(let j=0;j<16891;j++){
    const x=120+roll()*760,z=66+roll()*418
    const dry=yard(x,z),farm=crop(x,z),shore=bank(x,z)
    const paint=shore?lee:farm?straw:roll()<.46?lime:lee
    const patch=(dry?.25:.36)+roll()*(shore?.37:.18)
    const n=dry?6:10
    for(let k=0;k<n;k++){
      const u=x+(roll()-.5)*6.45,v=z+(roll()-.5)*5.194
      if(!inBounds(u,v)||paving(u,v)||reserved[Math.floor(v*2)*2000+Math.floor(u*2)])continue
      bin(u,v).tufts.push([u,v,patch*(roll()*.78+.44),tint(paint,.61+roll()*.69)])
      ++grass
    }
  }
  const tuft=(x,z,h,col)=>{
    const a=roll()*pi,direction=Math.cos(a)
    for(let j=0;j<6;j++){
      const t=a+j*2.4,u=Math.cos(t),v=Math.sin(t)
      const r=.066+.267*roll(),w=.038+.043*roll()
      const X=x+u*r,Z=z+v*r,Y=height(X,Z)
      const top=h*(.738+roll()*.436)
      // Pin both lower corners at the local soil height.
      mesh.tri([X+v*w,Y-.027,Z-u*w],[X-v*w,Y-.027,Z+u*w],
        [X+u*top*.272+direction*.024,Y+top,Z+v*top*.384],
        col,[u*.43,.897,v*.43],4,[[0],[0],[187]])
    }
  }
  for(const {plants,tufts} of tiles.values()){
    mesh.begin(0,'canopies')
    for(const {f,id,style} of plants)draw(ctx,f,id,['body','leaf'],style)
    mesh.begin(1,'grass and fronds')
    for(const {f,id,style} of plants)draw(ctx,f,id,['shoot'],style)
    for(const row of tufts)tuft(...row)
  }
  ctx.grass=grass
}
module.exports={growth}
