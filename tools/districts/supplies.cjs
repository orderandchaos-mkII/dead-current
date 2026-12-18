// Route the local distribution circuits. Each station and outdoor bank is
// a supply. Streets which cannot share an unobstructed overhead tie have
// armoured underground links, with cable heads at both ends.
'use strict'
const assert=require('node:assert/strict')
const {asset}=require('./catalogue.cjs')
const {C}=require('./mesh.cjs')
const {wire}=require('./spans.cjs')
const gear=require('./pole-gear.cjs')
const {separated}=require('./cable-clearance.cjs')
const PI=Math.PI
const gap=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y)
const plan=([x,,y])=>({x,y})
const ports=id=>asset(id).m.ports
const heads=ports('line-pole').filter(p=>p.name.startsWith('feed')).map(p=>p.position)
const pots=ports('distribution').map(p=>p.position)
const head=(p,j)=>p.f.point(heads[j])
const sign=(a,b)=>{
  const c=Math.cos(a.f.theta),s=Math.sin(a.f.theta)
  return ((b.y-a.y)*c-(b.x-a.x)*s)/gap(a,b)
}
// The pole to the right of a bend can face the opposite way. Project
// both sets of insulators on the normal to the line before matching them.
function phases(a,b){
  const reverse=sign(a,b)*sign(b,a)>0
  return heads.map((h,i)=>i===1 ? [a.f.point(gear.crown(h)),b.f.point(gear.crown(h))] :
    [a.f.point(h),head(b,reverse?2-i:i)])
}
function crosses(a,b,p,q){
  const side=(u,v,w)=>(w.x-u.x)*(v.y-u.y)-(w.y-u.y)*(v.x-u.x)
  return side(a,b,p)*side(a,b,q)<0&&side(p,q,a)*side(p,q,b)<0
}
function serviceFaces(ctx){
  // Conduit runs down a solid return just inboard of the corner column.
  // Measure sills using the same door normals as the circulation tests.
  const faces=[]
  for(const h of ctx.b.plan.houses){
    if(h.camera)continue
    const plot=ctx.plots.find(p=>p.id===h.id)
    const high=h.kind==='flats'&&plot.form!=='shop'
    const y=high?6.29:['plant','shed','farm'].includes(h.kind)?3.838:3.627
    for(let side=0;side<4;side++){
      const W=side%2?h.h:h.w,D=side%2?h.w:h.h
      const wall=ctx.mesh.frame(h.x,h.y,h.angle*PI/180+side*PI/2)
      for(const s of [-1,1]){
        const f=wall.local(s*(W/2-.781),D/2)
        const q=plan(f.pt(0,0,0)),n=plan(f.normal([0,0,1]))
        if(plot.doors.some(([x,z,,,w])=>gap(q,{x,y:z})<w/2+1.092))continue
        if(h.id==='K-066'&&Math.abs(n.x)>.9)continue
        faces.push({h,f,y,q,n})
      }
    }
  }
  return faces
}
function groups(points){
  const parent=new Map(points.map(p=>[p,p]))
  const root=p=>{
    while(p!==parent.get(p))p=parent.get(p)
    return p
  }
  return {
    together:(a,b)=>root(a)===root(b),
    join:(a,b)=>parent.set(root(b),root(a)),
    roots:()=>new Set(points.map(root))
  }
}
function supplies(ctx,trunk,yards,main,clear){
  const {mesh,installations,key}=ctx
  const poles=trunk.concat(yards),nodes=[],links=[],spans=[],aerial=ctx.power=[]
  const runs=groups(poles)
  const node=(p,kind,label)=>{
    const id=nodes.length
    nodes.push({kind,x:p.x,y:p.y,label})
    p.index=id
    return p
  }
  for(const p of poles){
    node(p,'pole')
    p.neighbours=[]
    p.branches=[]
  }
  const join=(a,b,kind,name,conductors=[],sag=0,r=.034)=>{
    const entry={a:a.index,b:b.index,kind,name,wires:[]}
    links.push(entry)
    if(conductors.length){
      aerial.push([a.x,a.y,b.x,b.y,name,conductors.length])
      for(const [i,[p,q]] of conductors.entries()){
        const d=Array.isArray(sag)?sag[i]:sag
        entry.wires.push(spans.length)
        spans.push({p,q,sag:d,r})
      }
    }
    if(a.neighbours&&b.neighbours){
      a.neighbours.push(b);b.neighbours.push(a)
      runs.join(a,b)
    }else{
      if(a.branches)a.branches.push(kind)
      if(b.branches)b.branches.push(kind)
    }
  }
  // Insulated bundled runs on a lower arm can turn off a main or
  // skirt the corner of a tall steam installation on South Causeway.
  const bundleSag=(a,b)=>Math.min(1.71,gap(a,b)*.041)
  // A shorter tie can still catch a jumper on the way down to the
  // transformer. Try the next pole, then the existing trench fallback.
  const uprights=poles.map(({f})=>({p:f.pt(0,0,0),q:f.pt(0,7.193,0),r:.139,n:1,sag:0}))
  function freeSpan(p,q,sag,r){
    const span={p,q,sag,r}
    return spans.every(s=>separated(s,span))&&uprights.every(post=>separated(post,span,.031))
  }
  const freeTie=(a,b)=>freeSpan(gear.stationEnd(a,b),gear.stationEnd(b,a),bundleSag(a,b),.059)
  const bundle=(a,b,name)=>{
    mesh.begin(0,'line equipment')
    const from=gear.stationTap(a,b,heads),to=gear.stationTap(b,a,heads)
    join(a,b,'bundle',name,[[from,to]],bundleSag(a,b),.059)
  }
  const buried=(p,q)=>{
    join(p,q,'duct','Buried feeder')
    p.riser=q.riser=true
  }
  const primary=(a,b,name)=>{
    if(!clear(a,b,.098))return buried(a,b)
    const cables=phases(a,b),sag=[.051,.048,.045].map(m=>Math.min(1.89,gap(a,b)*m))
    if(!cables.every(([p,q],i)=>clear(plan(p),plan(q),.757)&&freeSpan(p,q,sag[i],.034)))
      return freeTie(a,b)?bundle(a,b,name):buried(a,b)
    a.raised=b.raised=true
    join(a,b,'line',name,cables,sag)
  }
  const unobstructed=(a,b,m=.43)=>clear(a,b,m)&&
    phases(a,b).every(([p,q])=>clear(plan(p),plan(q),.101))
  const crossesLine=(a,b)=>links.some(e=>(e.kind==='line'||e.kind==='bundle')&&crosses(a,b,nodes[e.a],nodes[e.b]))
  for(const {p,q,name} of main)primary(p,q,name)

  // Use the evaluated Blender ports for both rows of porcelain. These
  // short three-core leads used to be emitted separately with the yards.
  const banks=installations.filter(v=>v.id==='distribution')
  const huts=installations.filter(v=>v.id==='switch-hut')
  const matches=(p,v)=>gap(p,{x:v.x,y:v.z})
  const wiredBanks=new Set()
  for(const p of yards){
    const bank=banks.find(v=>matches(p,v)<2.34&&Math.abs(v.f.theta-p.f.theta)<.01)
    assert.ok(bank&&!wiredBanks.has(bank),'Missing or shared transformer bank')
    wiredBanks.add(bank)
    const b=node({x:bank.x,y:bank.z},'transformer')
    for(const pad of ctx.pads)if(['sub','circuit','line'].includes(pad.id)&&gap(p,{x:pad.x,y:pad.z})<4.12){
      nodes[b.index].label=pad.area;break
    }
    mesh.begin(0,'line equipment')
    const middle=gear.standOff(p.f,heads[1])
    join(p,b,'bank','Transformer',pots.map((t,j)=>[j===1?middle:head(p,j),bank.f.point(t)]),.44,.028)
    // The incoming high line owns the rear port of a substation house.
    // A cable trench already joins that yard to its low-side switchgear.
    const hut=huts.find(v=>matches(p,v)<5.35)
    if(hut){
      huts.splice(huts.indexOf(hut),1)
      join(b,node({x:hut.x,y:hut.z},'hut'),'duct','Station trench')
    }
    const q=trunk.filter(t=>t.neighbours.length<4&&gap(t,p)<49&&unobstructed(t,p,.67)&&!crossesLine(t,p)&&freeTie(p,t))
      .sort((a,b)=>gap(a,p)-gap(b,p))[0]
    if(q)bundle(p,q,'Substation')
  }
  assert.equal(wiredBanks.size,banks.length,'Untraced transformer yard')

  // Close gaps between neighbouring runs only where their free ends
  // point out along the street. Avoid roofs, other phases and hairpins.
  const ties=[]
  for(const [i,p] of trunk.entries()){
    if(p.neighbours.length!==1)continue
    for(const q of trunk.slice(i+1)){
      if(q.neighbours.length!==1||runs.together(p,q)||gap(p,q)>37.5)continue
      const straight=(p,q)=>{
        const a=p.neighbours[0]
        return ((p.x-a.x)*(q.x-p.x)+(p.y-a.y)*(q.y-p.y))/(gap(p,q)*gap(p,a))
      }
      const turn=Math.min(straight(p,q),straight(q,p))
      if(turn<-.19||Math.min(Math.abs(sign(p,q)),Math.abs(sign(q,p)))<.239)continue
      if(unobstructed(p,q,1.06))ties.push({p,q,cost:gap(p,q)-turn*6})
    }
  }
  const fed=p=>yards.some(y=>runs.together(p,y))
  for(const {p,q} of ties.sort((a,b)=>a.cost-b.cost)){
    if(p.neighbours.length!==1||q.neighbours.length!==1||runs.together(p,q)||crossesLine(p,q))continue
    if(fed(p)&&fed(q))continue
    primary(p,q,'Street tie')
  }
  // A remote yard may have no possible overhead approach. Give it a
  // buried connection as well, even when its neighbours are already fed.
  for(const p of yards)if(!p.neighbours.length){
    const q=trunk.filter(q=>!runs.together(p,q)).sort((a,b)=>gap(a,p)-gap(b,p))[0]
    buried(p,q)
  }
  const islands=[...runs.roots()].filter(q=>!fed(q)).length
  // Pick the shortest available linked pair, with preference for a
  // street end. Both cable heads are visible even in a long rural run.
  for(let i=0;i<islands;i++){
    const connected=poles.filter(fed)
    let best=Infinity,left,right
    for(const p of poles){
      if(fed(p))continue
      for(const q of connected){
        const cost=gap(p,q)+12*(p.neighbours.length-1)+9*(q.neighbours.length-1)
        if(cost<best){best=cost;left=p;right=q}
      }
    }
    buried(left,right)
  }
  for(const v of huts){
    const b=node({x:v.x,y:v.z},'hut')
    const choices=poles.filter(p=>!p.hut&&p.neighbours.length<4).sort((a,c)=>gap(a,b)-gap(c,b))
    const port=ports('switch-hut')[0].position
    const socket=v.f.pt(port[0],port[1]+1.033,port[2])
    const p=choices.find(q=>gap(b,q)<34&&clear(q,b,.543)&&
      freeSpan(q.f.pt(0,5.574,.524),socket,Math.min(.73,.041*gap(q,b)),.043))
    if(p){
      p.hut={f:v.f,b}
    }else{
      const q=choices[0]
      join(q,b,'duct','Feeder house')
      q.riser=true
    }
  }

  // A single storm-damaged service per district, always at an existing
  // line end. The surviving upstream feeder still has a normal supply.
  const damageAt=key==='K'?{x:748,y:337}:{x:692,y:411}
  const fault=trunk.filter(p=>p.neighbours.length===1&&!p.riser&&!p.hut)
    .sort((a,b)=>gap(a,damageAt)-gap(b,damageAt))[0]
  const faces=serviceFaces(ctx),used=new Set()
  function overGround(a,b,sag){
    for(let j=0;j<=24;j++){
      const t=j/24,p=i=>a[i]+t*(b[i]-a[i])
      const limit=ctx.tarmac(p(0),p(2))?3.878:3.194
      if(p(1)-sag*4*t*(1-t)-ctx.height(p(0),p(2))<limit)return false
    }
    return true
  }
  const address=(p,buried)=>{
    let choice,best=Infinity
    for(const v of faces){
      if(used.has(v.h))continue
      const d=gap(p,v.q)
      if(d<(buried?2.5:5.97)||d>(buried?47:26.5))continue
      const facing=((p.x-v.q.x)*v.n.x+(p.y-v.q.y)*v.n.y)/d
      if(facing<.241)continue
      const score=d-facing*4+(v.y<4?2:0)+(['house','farm'].includes(v.h.kind)?3:0)
      if(score>=best)continue
      if(!buried&&(!clear(p,v.q,.57,v.h)||crossesLine(p,v.q)))continue
      if(!buried){
        const a=p.f.pt(0,5.574,.524),b=v.f.pt(0,v.y,.516),sag=Math.min(.496,.031*d)
        if(!overGround(a,b,sag)||!freeSpan(a,b,sag,.036))continue
      }
      choice=v;best=score
    }
    if(choice)used.add(choice.h)
    return choice
  }
  const poleEnds=trunk.slice().sort((a,b)=>a.neighbours.length-b.neighbours.length)
  for(const p of poleEnds){
    if(p===fault||p.hut||p.neighbours.length>2)continue
    p.service=address(p,false)
    if(!p.service&&p.neighbours.length===1){
      p.service=address(p,true)
      p.below=true
    }
  }
  const local=mesh.frame(0,0),tiles=new Map()
  const workLights=ctx.workLights=[]
  let damage
  const tile=(x,y)=>{
    const k=Math.floor(x/29)+100*Math.floor(y/29)
    if(!tiles.has(k))tiles.set(k,[])
    return tiles.get(k)
  }
  for(const p of poles)tile(p.x,p.y).push(()=>{
    const end=p.neighbours.length===1&&!p.branches.includes('bank')
    const terminal=end&&!p.hut&&p!==fault
    const down=p.riser||terminal||p.below
    nodes[p.index].can=terminal
    nodes[p.index].cabinet=terminal||p===fault
    if(p.raised)gear.raisedCup(p.f,heads[1])
    if(down)gear.riser(p.f,heads,terminal)
    if(terminal&&!workLights.some(([x,,z])=>Math.hypot(x-p.x,z-p.y)<34)){
      const [x,,z]=p.f.pt(0,0,1.481)
      if(ctx.clear(x,z,.52)&&!ctx.water(x,z))workLights.push(gear.workLight(p.f))
    }
    if(terminal&&p.service)gear.serviceFoot(p.f)
    if(p===fault){
      const side=Math.sign(sign(p,p.neighbours[0]))||1
      damage=gear.severed(p.f,heads,-side)
      join(p,node(plan(p.f.pt(0,0,-side*.624)),'fault'),'break','Storm damage')
    }else if(p.service){
      const {q,h,f,y}=p.service,b=node(q,'building',h.id)
      const point=gear.building(f,y,!p.below)
      if(p.below){
        join(p,b,'duct','Service main')
      }else{
        const branch=gear.tap(p.f,heads[1],down)
        join(p,b,'service','Service drop',[[branch,point]],Math.min(.496,.031*gap(p,q)),.036)
      }
    }else if(p.hut){
      const {f,b}=p.hut
      const point=gear.feederHouse(f,ports('switch-hut')[0].position)
      const branch=gear.tap(p.f,heads[1],down)
      join(p,b,'service','Feeder house',[[branch,point]],Math.min(.73,.041*gap(p,b)),.043)
    }else if(terminal){
      gear.serviceFoot(p.f)
      join(p,node(plan(p.f.pt(0,0,.241)),'cabinet'),'tail','Pole cabinet')
    }
  })
  for(const jobs of tiles.values()){
    mesh.begin(0,'line equipment')
    for(const run of jobs)run()
  }
  tiles.clear()
  for(const {p,q,sag,r} of spans)tile((p[0]+q[0])*.5,(p[2]+q[2])*.5).push([p,q,sag,r])
  for(const bin of tiles.values()){
    mesh.begin(0,'overhead lines')
    for(const [a,b,sag,r] of bin)wire(local,a,b,sag,r,C.tar)
  }
  ctx.distribution={nodes,links,spans,damage,poles:uprights}
  require('./check-supplies.cjs').audit(ctx,clear)
}
module.exports={supplies}
