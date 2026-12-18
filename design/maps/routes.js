/* The diagram and stress test share one routing implementation. Deliberately
   consumes only proposed geometry and declared hazards, never a live raid. */
'use strict'
const Routes=(()=>{
  const modes={
    quiet:{name:'Slip through',speed:2.86,detour:5.2,start:21,colour:'#89f5c8',
      aim:'Get out with a small bag. Look for water or tape on the approach. Use the muffled side of the crossing.',
      turn:'At the last bend, listen for a second set of boots. A still patrol is easier to read than a player in the reeds.'},
    stock:{name:'Loot run',speed:3.34,detour:1.14,start:28,colour:'#ffd770',
      aim:'Strip two complementary work sites. Leave space for one awkward part and some water.',
      turn:'If the first box is open, move on to the other family. Leave with the first missing fitting if it is the one you came for.'},
    mission:{name:'Contract',speed:3.12,detour:2.6,start:36,colour:'#85ceff',
      aim:'Get the proof home. Approach the objective from the quiet door and keep a different exit behind you.',
      turn:'If the counter is held, wait outside the sightline. A second visit beats losing the proof on a detour.'},
    rare:{name:'Rare find',speed:3.99,detour:.49,start:9,colour:'#ff7198',
      aim:'Race the first fixture. If it is empty, one fallback is worth the risk. No runner knows the roll before getting there.',
      turn:'Once a part is in hand, the second room stops mattering. Cut the sightline and reconsider both exits.'},
    hunt:{name:'Horror hunt',speed:2.64,detour:.4,start:64,colour:'#ec9dff',
      aim:'Track the nest from cover. Take an organ and leave before the sound brings a second party.',
      turn:'If the beast rushes, double back to a door. Never chase a retreating target across open water.'},
    late:{name:'Late salvage',speed:2.62,detour:2.15,start:540,colour:'#c9ff6e',
      aim:'After nine minutes elsewhere, work back along the last firing line. Check a cache, a stripped room and a second room.',
      turn:'Leave the corpse if the same angle still covers it. Listen for wounded runners heading out.'}
  }
  const gap=(p,q)=>Math.hypot(p.x-q.x,p.y-q.y)
  const round=n=>Math.round(n*10)/10
  const point=(x,y)=>({x,y})
  const xy=(p)=>[p.x,p.y]
  const lane=(r,c)=>'r'+r+c
  const lineGap=(q,a,b)=>{
    const dx=b.x-a.x,dy=b.y-a.y
    const u=Math.min(1,Math.max(0,((q.x-a.x)*dx+(q.y-a.y)*dy)/(dx*dx+dy*dy||1)))
    return gap(q,point(a.x+u*dx,a.y+u*dy))
  }
  const risk={quiet:0,drift:14,nest:38,post:32,surge:46}
  // Centreline, natural channel and wet edge. Keep both sides of the cut
  // explicit so a low crossing cannot end in the water on a bend.
  function banks(d,y){
    const j=Math.max(1,d.cut.findIndex(p=>p[1]>=y))
    const [x0,y0]=d.cut[j-1],[x1,y1]=d.cut[j]
    const u=(y-y0)/(y1-y0),x=x0+(x1-x0)*u
    const w=.5*(d.cut[j-1][2]*(1-u)+d.cut[j][2]*u)
    return [x-w,x+w]
  }
  function map(d){
    const nodes={},edges=[],lookup={},forks=[]
    const add=(id,x,y,type,meta={})=>{
      if(nodes[id])throw Error('Duplicate '+id)
      return nodes[id]={id,x,y,type,edges:[],...meta}
    }
    const join=(a,b,way=[],extra={})=>{
      const p=nodes[a],q=nodes[b],path=[p,...way.map(([x,y])=>point(x,y)),q]
      const distance=path.slice(1).reduce((s,o,i)=>s+gap(o,path[i]),0)
      let heat=0
      for(const place of d.places){
        if(place.id===a||place.id===b)continue
        const close=Math.min(...path.slice(1).map((o,i)=>lineGap(place,path[i],o)))
        heat+=risk[place.danger]*Math.max(0,1-close/85)
      }
      const id=edges.length
      const edge={id,a,b,path:path.map(xy),m:distance,risk:heat,...extra}
      edge.risk+=(extra.watch||0)
      edges.push(edge)
      p.edges.push(id)
      q.edges.push(id)
      lookup[a+':'+b]=lookup[b+':'+a]=edge
    }
    for(const p of d.network.points)add(p.id,p.x,p.y,p.type,{name:p.name,bank:p.bank})
    for(const {a,b,path,...extra} of d.network.edges){
      const place=nodes[a].type==='place'?a:nodes[b].type==='place'?b:''
      if(place)extra.watch=risk[d.places.find(q=>q.id===place).danger]
      join(a,b,path,extra)
    }
    forks.push(...d.network.forks)
    const cache=d.network.cache.map(id=>nodes[id])
    return {d,nodes,edges,lookup,forks,cache}
  }
  // Dijkstra over deliberate decision points. High-traffic playstyles
  // reconsider after a find. No route search has access to loot rolls.
  function leg(g,from,to,{aversion=0,closed=-1,via=-1,avoid=[],watch=-1,edgeCost=null}={}){
    if(!g.nodes[from]||!g.nodes[to])throw Error('Bad leg '+from+' '+to)
    const best={[from]:0},last={},todo=[from]
    while(todo.length){
      let idx=0
      for(let i=1;i<todo.length;i++)if(best[todo[i]]<best[todo[idx]])idx=i
      const v=todo[idx]
      todo.splice(idx,1)
      if(v===to)break
      for(const ei of g.nodes[v].edges){
        const e=g.edges[ei],n=e.a===v?e.b:e.a
        if(n!==to&&(!['bank','bend','rest'].includes(g.nodes[n].type)||avoid.includes(n)))continue
        if(e.gate!=null&&(e.gate===closed||via>=0&&e.gate!==via))continue
        const cost=best[v]+e.m+(e.delay||0)*3+aversion*(e.risk+(e.gate===watch?52:0))+(edgeCost?.[ei]||0)
        if(cost>=(best[n]??Infinity))continue
        if(best[n]===undefined)todo.push(n)
        best[n]=cost
        last[n]=v
      }
    }
    if(best[to]===undefined)throw Error('Disconnected '+from+' to '+to)
    const path=[to]
    while(path[0]!==from)path.unshift(last[path[0]])
    let dist=0,risk=0,delay=0
    const edges=path.slice(1).map((v,i)=>{
      const e=g.lookup[path[i]+':'+v]
      dist+=e.m;delay+=e.delay||0;risk+=e.risk+(e.gate===watch?52:0)
      return e.id
    })
    return {from,to,edges,path,dist,risk,delay,cost:best[to]}
  }
  const exits=spawn=>+spawn[1]<3?['X2','X3']:['X0','X1']
  const leave=(g,start,from,opt={})=>exits(start).map(to=>leg(g,from,to,opt)).sort((a,b)=>a.cost-b.cost)
  const gate=(g,t)=>t.edges.map(i=>g.edges[i]).find(e=>e.gate!=null)
  const length=t=>t.reduce((s,a)=>s+a.dist,0)
  const time=(leg,pace)=>leg.dist/pace+leg.delay
  function alternate(g,l,opt={}){
    const mid=gate(g,l)
    const block={...opt,closed:mid?mid.gate:-1}
    if(!mid)block.edgeCost=Object.fromEntries(l.edges.map(i=>[i,g.edges[i].m*1.7]))
    return leg(g,l.from,l.to,block)
  }
  function divert(g,spawn,primary,watch=-1,closed=-1) {
    // Leave by a different door and take the other guaranteed exit.
    // If still on the entry bank, change crossings before commitment.
    const span=gate(g,primary)
    const costs=Object.fromEntries(primary.edges.map((j,i)=>
      [j,g.d.frame||i===0||g.edges[j].gate===span?.gate&&span?10000:g.edges[j].m*2.3]))
    if(span)for(const e of g.edges)if(e.gate===span.gate)costs[e.id]=10000
    const target=exits(spawn).find(x=>x!==primary.to)
    return leg(g,primary.from,target,{aversion:3.6,watch,edgeCost:costs,closed})
  }
  return {modes,map,banks,leg,leave,gate,length,time,alternate,divert,gap,lineGap,exits,round,lane}
})()
if(typeof module!=='undefined')module.exports=Routes
