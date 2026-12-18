// Detail cameras belong to the same station list as the ordinary walks.
// Pins use the actual object centre. Photographs use an unobstructed
// standing point, which can be several metres back from the pin.
'use strict'
const {asset}=require('./catalogue.cjs')
const {models}=require('../../art/streets/library.js')
const {cos,sin,atan2,abs,min,max,hypot,PI}=Math
const plot=([a,b])=>[500-b,275+a]
const serial=i=>String(i+1).padStart(3,'0')
function captures(ctx,{add,free,visible,portrait}) {
  const {key,rows:r,height}=ctx
  function take(tag,name,kind,to,options){
    const {point:p,angle,pitch}=options
    add(tag,name,p,angle,kind,tag,pitch,[])
    const row=ctx.views.at(-1)
    row.focus=to.map(n=>Math.round(n*100)/100)
  }
  // Find the best approach to a solid object. Look for two clear
  // shoulders and an open foreground. Do not penalise a shelf, car or
  // post for blocking a ray ending inside its own collision.
  let canopy
  function choose(target,h,angle,range,radius,prioritiseFace,roof=false){
    let best=null
    const [x,z]=target
    for(const t of [1,1.23,.78,1.6,.61,.49])for(let j=0;j<=26;j++){
      const theta=angle+(j%2?1:-1)*Math.ceil(j/2)*.24
      const d=range*t
      if(d<max(radius+.48,.94))continue
      const u=cos(theta),v=sin(theta)
      const point=[x+u*d,z+v*d]
      if(!free(point))continue
      const a=height(...point)+1.62
      if(roof&&canopy(...point)>a+.32)continue
      const pitch=atan2(h-a,d)
      if(abs(pitch)>.976)continue
      const step=min(d*.75,radius+.28)
      const rim=[x+u*step,z+v*step]
      let score=visible(point,rim,h+(a-h)*step/d-height(...rim))?3:0
      for(const side of [-1,1]){
        const w=min(1.95,d*.241)*side
        const end=[rim[0]+v*w,rim[1]-u*w]
        if(visible(point,end,max(.6,h-height(...end))))score+=.64
      }
      if(visible(point,[x+u*(step+.1),z+v*(step+.1)],1.58))score+=1
      if(roof){
        // The upper half of a header tank must clear the parapet. Favour
        // the long view where the street is narrow below a high eave.
        for(let r=.36;r<d-radius-.65;r+=.265){
          if(canopy(point[0]-u*r,point[1]-v*r)>a+(h+.41-a)*r/d){
            score-=9
            break
          }
        }
      }
      score-=abs(t-1)*1.91+abs(theta-angle)*(prioritiseFace?1.83:.447)
      if(!best||best.score<score)best={point,score,angle:atan2(-v,-u),pitch}
      if(score>5.26)return best
    }
    return best
  }
  for(const [i,site] of r.sites.entries()){
    const [a,b,name,u,y,v,,pool]=site
    const focus=plot([u,v]),stand=plot([a,b]),near=hypot(a-u,b-v)
    const bearing=near>.01?atan2(stand[1]-focus[1],stand[0]-focus[0]):PI*.61
    const car=pool==='Pool::Boot',level=y+(car?.06:near?.16:.26)
    // The new floor survey supplies a tested, walkable vantage for
    // each item. A radial camera can easily end up behind a partition.
    const lift=pool==='Pool::WallGun'||pool==='Pool::RackGun'?.48:.092
    const choice=i>=ctx.stockStart ? {
      point:stand,angle:atan2(focus[1]-stand[1],focus[0]-stand[0]),
      pitch:atan2(y+lift-height(...stand)-1.62,near)
    } : choose(focus,level,bearing+(car?.23:0),car?3.18:near?2.19:2.71,car?.2:near?.537:.38,near>.01)
    if(!choice)throw Error('No view of '+key+' loot '+i)
    take(key+'L'+serial(i),JSON.parse(name),'loot',focus,choice)
  }
  const posts=[r.doors[0],r.rooms[1],r.doors[4],r.rooms[3]]
  const camps=[['Guard post',posts],['Hollow nest',r.nests],['Raider arrival',r.rivals],['Haunt',r.visits],['Street patrol',r.watches.map(([p])=>p)]]
  let camp=0
  for(const [title,list] of camps)for(const row of list){
    const p=plot(row)
    const choice=choose(p,height(...p)+1.24,atan2(275-p[1],500-p[0]),11.91,.32,false)
    if(!choice)throw Error('No view of '+key+' camp '+camp)
    take(key+'N'+serial(camp++),title,'camp',p,choice)
  }
  // The street and shop share an address. Use the same floor-level
  // viewpoints as the interior survey, including the authored pitch.
  if(key==='K'){
    const shop=ctx.plots.find(p=>p.id==='K-031')
    for(const [side,kind,name,pose] of [['front','front','Telegraph line',shop.streetLook],
                                       ['inside','hall','CRT showroom',shop.look]]){
      const [x,z,u,v,pitch]=pose
      add(shop.id+'-'+side,shop.use+' / '+name,plot([x,z]),atan2(u-x,z-v),kind,shop.id,pitch,[])
    }
  }
  for(const [i,p] of ctx.pads.filter(p=>p.id==='inspection-post').entries()){
    const id=key+'J'+String(i+1).padStart(2,'0')
    for(const [side,turn] of [['A',.24],['B',-1.03]])
      portrait(id+side,p.area,id,'check',[p.x,p.z],p.theta+PI*.5+turn,2.31,3.92,10.4,12.2)
  }
  // Work in local model space. Joined segments can use a corner origin,
  // a moving lid can be off centre and the balconies start above grade.
  canopy=ctx.mesh.overhead()
  const byId=new Map()
  for(const item of ctx.installations){
    const list=byId.get(item.id)||[]
    list.push(item)
    byId.set(item.id,list)
  }
  for(const [i,id] of Object.keys(models).entries()){
    const list=byId.get(id)
    if(!list)continue
    const {m,points}=asset(id)
    const mid=[],size=[]
    for(let j=0;j<3;j++){
      const axis=points.map(p=>p[j]),low=min(...axis),high=max(...axis)
      mid.push(.5*(low+high))
      size.push(high-low)
    }
    let best
    for(let j=0;j<min(14,list.length);j++){
      const {f,style}=list[Math.floor(j*list.length/min(list.length,14))]
      const {width:w=1,depth:d=1,height:h=1}=style
      const [x,y,z]=f.pt(mid[0]*w,mid[1]*h,mid[2]*d)
      const rise=max(abs(y-height(x,z)),size[1]*h*.71)
      const span=max(w*size[0],d*size[2])
      const radius=min(w*size[0],d*size[2])*.46
      const roof=['northlight','roof-tank','dormer'].includes(id)
      const range=roof?min(43,max(23,rise*3.64)):min(29,max(id==='washers'?4.6:2.46,span*1.27,rise*1.86))
      const choice=choose([x,z],y,f.theta+PI*.5+.429,range,radius,style.scenery&&!roof,roof)
      if(!choice)continue
      if(!best||choice.score>best.choice.score)best={choice,x,z}
      if(choice.score>5.26)break
    }
    if(!best)continue
    const {choice,x,z}=best
    take(key+'U'+serial(i),m.title,'object',[x,z],choice)
    ctx.views.at(-1).model=id
  }
}
module.exports={captures}
