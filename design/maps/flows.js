/* Intent-driven routes shared between the planning board and ensemble test.
   No bot knows whether a shelf is occupied before reaching it. */
'use strict'
const Flow=(()=>{
  const R=typeof module!=='undefined'?require('./routes.js'):Routes
  const P=typeof module!=='undefined'?require('../progression/balance.js'):Plan
  const C=typeof module!=='undefined'?require('../progression/campaign.js'):Campaign
  const work={stock:88,mission:115,rare:43,quiet:22,hunt:245,late:116}
  const signals={
    quiet:'If another raider is already on the low path, wait behind the bend or change crossings before the water.',
    stock:'The first bag opens on the approach side. The second stop can be dropped without losing what was found.',
    mission:'The quest marks the room in the brief. Take the proof through another door and get off that approach.',
    rare:'Once a fitting turns up, listeners have a reason to cut off the return. Stop chasing the next few credits.',
    hunt:'Use the sound of a closed door to judge distance. A burst on the way out can attract a rival long after the beast is dead.',
    late:'Empty rooms are evidence of travel. Expect other stragglers at the quiet end of the cut.'
  }
  const pair=(g,place)=>{
    const local=P.locations[place].adjacent
    return [...local].sort((a,b)=>R.gap(g.nodes[place],g.nodes[a])-R.gap(g.nodes[place],g.nodes[b]))
  }
  const placeFor=(g,mode,spawn)=>{
    if(mode==='hunt')return g.d.places.find(v=>v.danger==='nest').id
    if(mode==='mission')return g.d.key+'0'
    if(mode==='rare')return g.d.key+'1'
    return g.d.key+(g.d.key==='S'?[4,2,0,5,3,6]:[4,0,2,6,3,5])[+spawn[1]]
  }
  function cached(g,a,b,opt){
    const key=[a,b,opt.aversion,opt.via,opt.closed,opt.watch].join(',')
    const memory=g.memory??=new Map()
    if(memory.size>12000)memory.clear()
    if(!memory.has(key))memory.set(key,R.leg(g,a,b,opt))
    return memory.get(key)
  }
  function route(g,opts={}){
    const {mode='rare',spawn='P1',choice=0,watch=-1,closed=-1,found=true,via=-1,
      leaveBy='',minutes=30,scale=1,delay=1}=opts
    const style=R.modes[mode]
    const room=opts.room||placeFor(g,mode,spawn)
    const lookup=(from,k,base,route={})=>cached(g,from,k,{closed,watch,aversion:base,...route})
    const start=style.start*delay
    const evaluate=(from,base)=>R.exits(spawn).map(t=>lookup(from,t,base)).sort((a,b)=>a.cost-b.cost)
    const second=opts.second||pair(g,room)[choice%2]
    const firstBank=+spawn[1]<3?0:7
    let time=start,m=0
    const stops=[],trace=[]
    let pos=spawn,committed=0
    const legs=[],bound=(a,b)=>g.nodes[a].bank!==g.nodes[b].bank
    let preferred=via===closed?-1:via
    function add(to,hold,pace,preference=style.detour,forced=-1,override=null){
      const l=override||lookup(pos,to,preference,{via:forced})
      const begin=time
      for(let i=0;i<l.edges.length;i++){
        const e=g.edges[l.edges[i]]
        const entered=time
        time+=e.m/(pace*scale)+(e.delay||0)
        if(e.gate!=null)committed++
        trace.push({edge:e.id,via:l.path[i],begin:entered,end:time})
      }
      m+=l.dist
      legs.push(l)
      const dwell=hold*delay
      stops.push({id:to,begin,at:time,dwell,until:time+dwell})
      time+=dwell
      pos=to
    }
    if(mode==='quiet'){
      const local=(+spawn[1]%3)*2+(choice%2)
      // Read the signal on the near bank and swap to the neighbouring
      // cut if the patrol is active. Both cannot be closed at once.
      if(preferred<0)preferred=[local,local^1,...[0,1,2,3,4,5].sort((a,b)=>Math.abs(local-a)-Math.abs(local-b))]
        .find(i=>i!==closed&&i!==watch)
      const k=preferred
      add(firstBank?g.forks[k].right:g.forks[k].left,work.quiet,style.speed)
    }else{
      if(mode==='late'){
        const onSide=g.cache.filter(c=>c.bank===(firstBank?1:0))
        const cache=[...onSide].sort((a,b)=>R.gap(g.nodes[spawn],a)-R.gap(g.nodes[spawn],b))[choice%2]
        add(cache.id,44,style.speed)
      }
      add(room,work[mode],style.speed,style.detour,bound(pos,room)?preferred:-1)
    }
    const decision={after:pos,at:time,dist:m}
    const carry=found&&mode!=='quiet'
    const early=evaluate(pos,carry?3.6:style.detour)
    decision.early=early
    if(((mode==='rare'||mode==='stock')&&!found)||mode==='late'){
      add(second,work[mode]*.83,style.speed*.94,style.detour,!committed&&bound(pos,second)?preferred:-1)
    }
    const exitBias=carry?3.6:style.detour
    const exits=R.exits(spawn).map(to=>lookup(pos,to,exitBias,{via:!committed?preferred:-1})).sort((a,b)=>a.cost-b.cost)
    // An optional switch on the planning board prioritises losing a tail
    // over the fastest second exit. Honour a user's forced crossing.
    if(opts.diverge&&preferred===-1)exits[1]=R.divert(g,spawn,exits[0],watch,closed)
    const leave=exits.find(l=>l.to===leaveBy)||exits[0]
    const exitPace=(mode==='rare'?3.2:style.speed)*(carry?.9:1)
    // Replan both exits after the decision. A forced span applies only once.
    add(leave.to,0,exitPace,exitBias,!committed?preferred:-1,leave)
    const call=4
    const final=stops.at(-1)
    final.dwell=call;final.until+=call
    time+=call
    const slack=minutes*60-time
    const gates=trace.filter(t=>g.edges[t.edge].gate!=null).map(t=>{
      const e=g.edges[t.edge]
      return {id:e.gate,high:e.deck,at:t.begin}
    })
    return {spawn,mode,room,legs,decision,exits,trace,m,time,slack,gates,start,stops,exitPace,carry,
      exposure:legs.reduce((a,l)=>a+l.risk,0)}
  }
  const missions=(key)=>C.jobs.flatMap(({id,title,stages})=>stages.map(({room,action},i)=>({
    id:id+'.'+(i+1),job:id,title,room,action,parts:stages.length
  }))).filter(a=>a.room[0]===key)
  return {route,placeFor,missions,signals,pair,work}
})()
if(typeof module!=='undefined')module.exports=Flow
