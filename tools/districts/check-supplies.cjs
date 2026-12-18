// Local electrical survey. Run 'node tools/districts/check-supplies.cjs'
// to audit both districts. Add --trace for every pole and its neighbours.
'use strict'
const assert=require('node:assert/strict')
const {asset}=require('./catalogue.cjs')
const O=require('../../design/maps/structures.cjs')
const xy=([x,,y])=>({x,y})
const distance=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y)
const near=(a,b)=>Math.hypot(...a.map((v,i)=>v-b[i]))<1e-5
const pins=id=>asset(id).m.ports.map(p=>p.position)

function height(s,t){
  const sample=i=>s.p[1]+(s.q[1]-s.p[1])*i-s.sag*4*i*(1-i)
  // The visible cable in spans.cjs consists of six straight pieces.
  const i=Math.floor(t*6),u=t*6-i
  return (1-u)*sample(i/6)+u*sample((i+1)/6)
}
function crossing(a,b){
  const side=(p,q,r)=>(q[0]-p[0])*(r[2]-p[2])-(q[2]-p[2])*(r[0]-p[0])
  const c=side(a.p,a.q,b.p),d=side(a.p,a.q,b.q)
  if(c*d>=0)return
  const u=side(b.p,b.q,a.p),v=side(b.p,b.q,a.q)
  if(u*v>=0)return
  return Math.abs(height(a,u/(u-v))-height(b,c/(c-d)))
}
function audit(ctx,clear){
  const {nodes,links,spans,damage}=ctx.distribution
  const installations=id=>ctx.installations.filter(v=>v.id===id)
  const count=k=>nodes.filter(v=>v.kind===k).length
  const neighbours=nodes.map(()=>[]),used=new Set()
  const find=(id,n)=>installations(id).find(p=>distance(n,{x:p.x,y:p.z})<.0001)
  const buildings=new Map(ctx.b.plan.houses.map(h=>[h.id,h]))
  assert.equal(count('pole'),installations('line-pole').length)
  assert.equal(count('transformer'),installations('distribution').length)
  assert.equal(count('hut'),installations('switch-hut').length)
  const mounts=nodes.map(n=>{
    const id={pole:'line-pole',transformer:'distribution',hut:'switch-hut'}[n.kind]
    if(id){
      const obj=find(id,n)
      assert(obj&&!used.has(obj),'Missing or duplicated '+id+' at '+[n.x,n.y])
      used.add(obj)
      return obj.f
    }
    if(n.kind==='building'){
      const h=buildings.get(n.label),r=O.local(h,n)
      assert(Math.abs(Math.max(Math.abs(r.x)-h.w/2,Math.abs(r.y)-h.h/2))<.001,'Unanchored service on '+n.label)
      assert(!used.has(h),'Duplicate customer '+n.label)
      used.add(h)
    }
  })
  const anchored=(i,point,kind)=>{
    const n=nodes[i],f=mounts[i]
    if(n.kind==='transformer')return pins('distribution').some(port=>near(point,f.point(port)))
    if(n.kind==='hut'){
      const [u,y,v]=pins('switch-hut')[0]
      return near(point,f.pt(u,y+1.033,v))
    }
    if(n.kind==='building')return Math.abs(distance(n,xy(point))-.516)<.001
    if(n.kind!=='pole')return false
    if(kind==='bundle')
      return Math.abs(distance(n,xy(point))-.694)<.001&&Math.abs(point[1]-f.pt(0,6.454,0)[1])<.001
    if(kind==='service')return near(point,f.pt(0,5.574,.524))
    return pins('line-pole').some(port=>near(point,f.point(port)))
  }
  const claimed=new Set()
  let minimum=Infinity
  for(const {a,b,kind,name,wires} of links){
    assert(nodes[a]&&nodes[b]&&a!==b&&!neighbours[a].includes(b),'Invalid electrical link '+[a,b,name])
    neighbours[a].push(b)
    neighbours[b].push(a)
    const n=kind==='service'||kind==='bundle'?1:kind==='line'||kind==='bank'?3:0
    assert.equal(wires.length,n,'Incomplete '+name)
    for(const index of wires){
      assert(!claimed.has(index),'Duplicated conductor')
      claimed.add(index)
      const s=spans[index]
      assert(anchored(a,s.p,kind)&&anchored(b,s.q,kind),'Unsupported ends '+[a,b,name])
      assert(clear(xy(s.p),xy(s.q),.023),'Line over a roof '+[a,b,name])
      for(let j=0;j<=12;j++){
        const t=j/12,at=k=>s.p[k]+(s.q[k]-s.p[k])*t
        const room=height(s,t)-ctx.height(at(0),at(2))
        assert(room>2.77,'Wire in a pedestrian route '+[a,b,name,room])
        minimum=Math.min(minimum,room)
      }
    }
  }
  assert.equal(claimed.size,spans.length,'Unassigned conductor')
  for(let i=0;i<spans.length;i++)for(let j=0;j<i;j++){
    const gap=crossing(spans[i],spans[j])
    if(gap!=null)assert(gap>spans[i].r+spans[j].r+.061,'Contact between lines '+[i,j])
  }
  // Follow each circuit from its supply. A two-pole island can have
  // plausible looking end equipment and still lack an incoming feed.
  const seen=new Set()
  let circuits=0
  for(const [i,n] of nodes.entries()){
    assert(neighbours[i].length>=(n.kind==='pole'?2:1),'Loose end at '+[n.x,n.y])
    if(n.kind!=='transformer'||seen.has(i))continue
    const queue=[i]
    seen.add(i)
    let loads=0
    for(const j of queue){
      if(nodes[j].kind==='building')loads++
      for(const k of neighbours[j])if(!seen.has(k)){seen.add(k);queue.push(k)}
    }
    assert(loads,'Circuit with no customers at '+n.label)
    circuits++
  }
  assert.equal(seen.size,nodes.length,'Unfed portion of local grid')
  assert.equal(count('fault'),1)
  assert.equal(damage.tails.length,3)
  for(const [x,h,z] of damage.tails)assert(h-ctx.height(x,z)>2.77,'Low broken wire')
  const fitted=part=>nodes.filter(n=>n[part]).length
  const report={poles:count('pole'),circuits,yardTransformers:count('transformer'),customers:count('building'),
    feederHouses:count('hut'),poleTransformers:fitted('can'),cabinets:fitted('cabinet'),
    aerialLinks:links.filter(e=>e.wires.length).length,wires:spans.length,
    buried:links.filter(e=>e.kind==='duct').length,stormDamage:count('fault'),minimumHeight:+minimum.toFixed(2)}
  ctx.distribution.report=report
  return {report,neighbours}
}
module.exports={audit}
if(require.main===module){
  const {layout}=require('./bake.cjs')
  for(const key of ['K','S']){
    const {distribution:{nodes,links,report}}=layout(key)
    console.log(key,'local distribution',report)
    if(process.argv.includes('--trace'))for(const [i,p] of nodes.entries()){
      if(p.kind!=='pole')continue
      const paths=links.filter(t=>t.a===i||t.b===i).map(t=>{
        const n=t.a===i?t.b:t.a
        return t.name+' > '+(nodes[n].label||nodes[n].kind)+' #'+n
      })
      console.log(key+' #'+i,Math.round(p.x),Math.round(p.y),paths.join(' / '))
    }
  }
}
