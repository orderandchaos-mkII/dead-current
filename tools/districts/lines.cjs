// Street lines follow the alleys that maintenance crews could use. The
// insulator positions in the Blender file are also the cable endpoints.
// Keep poles off carriageways and do not string wire across a roof.
'use strict'
const {C}=require('./mesh.cjs')
const {install,asset}=require('./catalogue.cjs')
const {wire}=require('./spans.cjs')
const O=require('../../design/maps/structures.cjs')
const PI=Math.PI
const feeders={
  K:{'Ice docks loop':1,'Bonded lane':1,'Seals road':-1,'Lorry road':-1,
    'Signal road':-1,'Foundry yard':-1,'Shop row':1,'Stock road':-1,
    'Siding fan':1,'East bank road':1,'Pier loop':1,'Exchange road':-1,
    'Pressure road':1,'Ward drive':1,'Shipyard':-1,'Laundry':1},
  S:{'Charcoal road':-1,'Ash row':1,'Drain works':-1,'Orchard drive':-1,
    'Wagon track':-1,'Parish road':1,'High road':1,'Timber road':1,
    'Mill ring':-1,'South causeway':1,'Landing road':-1,'Market':-1}
}
const gap=(p,q)=>Math.hypot(p.x-q.x,p.y-q.y)
const toSite=f=>{const [x,,y]=f.pt(0,0,0);return {f,x,y,n:0}}
function circuit(ctx){
  const {mesh,b}=ctx
  const boxes=b.plan.houses.slice()
  for(const {id,x,z,w,d,theta} of ctx.pads)
    if(['tower','steam','gantry','shell','factory','mill','silo','grain','windpump','hoist','inspection-post','lit-bay'].includes(id))
      boxes.push({x,y:z,w,h:d,angle:theta*180/PI})
  const feed=ctx.installations.filter(v=>v.id==='line-pole').map(v=>toSite(v.f))
  const trunk=[],bill=ctx.power=[],posts=[],graph=[]
  const end=asset('line-pole').m.ports.filter(p=>p.name.startsWith('feed'))
  const at=(pole,phase)=>pole.f.point(end[phase].position)
  function clear(p,q,m=1.1,skip){
    for(const h of boxes){
      if(h===skip)continue
      const extent=(h.w+h.h)*.5+m
      if(h.x+extent<Math.min(p.x,q.x)||h.x-extent>Math.max(p.x,q.x)||
         h.y+extent<Math.min(p.y,q.y)||h.y-extent>Math.max(p.y,q.y))continue
      if(O.obstruct(h,p,q,m))return false
    }
    return true
  }
  function connect(p,q,name,phases=3){
    // The crossarm may reverse sign around a hairpin. Match by the
    // shorter pair of outside conductors to avoid crossing the phases.
    const left=at(p,0),dist=j=>Math.hypot(...at(q,j).map((n,i)=>n-left[i]))
    const flip=dist(2)<dist(0)
    const d=gap(p,q)
    for(let j=phases===1?1:0;j<(phases===1?2:3);j++){
      const sag=Math.min(1.89,d*(.051-.003*j))
      graph.push([at(p,j),at(q,flip?2-j:j),sag,.034])
    }
    p.n++;q.n++
    bill.push([p.x,p.y,q.x,q.y,name,phases])
  }
  const extra=ctx.key==='K'?{name:'Laundry',sections:[98,99]}:{name:'Market',sections:[152,153]}
  for(const {name,sections} of [...b.fabric.routes,extra]){
    const sign=feeders[ctx.key][name]
    if(!sign)continue
    const runs=sections.flatMap(id=>ctx.line.filter(t=>t.id===id))
    const total=runs.reduce((n,l)=>n+l.length,0)
    const count=Math.max(1,Math.floor(total/24)),pitch=total/count
    let prev,base=0,j=0
    for(let i=0;i<=count;i++){
      const v=pitch*i
      while(j+1<runs.length&&base+runs[j].length<v)base+=runs[j++].length
      const seg=runs[j]
      const {theta,a,w}=seg
      const axis=mesh.frame(a.x,a.y,theta)
      let point,best=Infinity
      for(const delta of [0,2,-2,4,-4,6,-6,8,-8]){
        const along=Math.max(.73,Math.min(seg.length-.73,v-base+delta))
        for(const extra of [1.51,2.46,3.28]){
          const cost=Math.abs(along-v+base)+extra
          if(cost>=best)continue
          const f=axis.local(along,(w/2+extra)*sign,-PI/2)
          if(!ctx.footprint(f,1.27,1.24))continue
          const p=toSite(f)
          if(posts.some(t=>gap(p,t)<7)||feed.some(t=>gap(p,t)<6))continue
          // A clear route to the previous insulator is preferable to
          // moving to the other side of the carriageway around a wall.
          const link=prev&&gap(prev,p)<41&&gap(prev,p)>8&&clear(prev,p)
          const score=cost+(prev&&!link?14:0)
          if(score>=best)continue
          point=p;point.f=f.local(0,0,0,ctx.height(p.x,p.y))
          point.link=link
          best=score
        }
      }
      if(!point)continue
      if(point.link)connect(prev,point,name)
      posts.push(point)
      prev=point
    }
  }
  for(const p of posts)if(p.n)trunk.push(p)
  // Join the pressure yards to a visible trunk or a neighbouring bank.
  // A buried approach is left buried where an overhead feed would clip.
  for(const p of feed){
    const best=trunk.filter(q=>q.n<4&&gap(p,q)<49&&clear(p,q,.67)).sort((a,b)=>gap(a,p)-gap(b,p))[0]
    if(best)connect(p,best,'Substation',1)
  }
  for(const p of trunk){
    mesh.begin(0,'line poles')
    install(ctx,p.f,'line-pole')
    ctx.claim(p.f,.57,.62)
  }
  for(const v of ctx.installations.filter(v=>v.id==='switch-hut')){
    const p=toSite(v.f)
    const t=asset('switch-hut').m.ports[0]
    const head=v.f.point(t.position)
    const q=feed.concat(trunk).filter(m=>m.n<4&&gap(p,m)<31&&clear(p,m,.39))
      .sort((a,b)=>gap(a,p)-gap(b,p))[0]
    if(!q)continue
    graph.push([head,at(q,1),Math.min(.86,gap(p,q)*.041),.04])
    q.n++
    bill.push([p.x,p.y,q.x,q.y,'Feeder house',1])
  }
  // Service drops meet the real face on the first or second storey.
  // Only masonry fronts on the same street qualify.
  const wired=new Set()
  for(const p of trunk){
    if(p.n>2)continue
    const options=[]
    for(const h of b.plan.houses){
      if(gap(p,h)>39||h.camera||wired.has(h)||!['flats','plant','shed','store','civic'].includes(h.kind))continue
      const x=O.local(h,p),a=Math.abs(x.x)-h.w*.5,c=Math.abs(x.y)-h.h*.5
      const onX=a>=c
      const W=onX?h.h:h.w,D=onX?h.w:h.h
      const turn=onX?(x.x>0?-PI/2:PI/2):x.y>0?0:PI
      const f=mesh.frame(h.x,h.y,h.angle*PI/180+turn).local(-W*.346,D*.5)
      const q=toSite(f)
      if(gap(p,q)<6||gap(p,q)>26||!clear(p,q,.52,h))continue
      const y=h.kind==='flats'?6.1:h.kind==='plant'||h.kind==='shed'?4.154:3.641
      if(ctx.height(p.x,p.y)>y-1.34)continue
      options.push({h,q,f,y,score:gap(p,q)+(y<4?5:0)})
    }
    if(!options.length)continue
    const {h,q,f,y}=options.sort((a,b)=>a.score-b.score)[0]
    wired.add(h)
    mesh.begin(0,'feeder brackets')
    f.box(0,y-.73,.103,.168,1.15,.298,C.tar,13)
    f.box(0,y-.229,.328,.182,.147,.581,C.iron)
    f.pipe([0,y-.175,.547],[0,y+.141,.547],.089,C.cream,13,6,.082,true)
    graph.push([at(p,1),f.pt(0,y,.547),.604,.031])
    bill.push([p.x,p.y,q.x,q.y,'Service drop',1])
  }
  const local=mesh.frame(0,0),spans=new Map()
  for(const args of graph){
    const [a,b]=args,id=Math.floor((a[0]+b[0])/58)*100+Math.floor((a[2]+b[2])/58)
    if(!spans.has(id))spans.set(id,[])
    spans.get(id).push(args)
  }
  for(const lines of spans.values()){
    mesh.begin(0,'overhead lines')
    for(const spec of lines)wire(local,...spec)
  }
}
module.exports={circuit}
