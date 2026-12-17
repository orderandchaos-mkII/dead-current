/* Design experiment, not gameplay code. Zero third-party dependencies.
   Fixed seeds, real room sockets, forward-only station schedule. */
'use strict'
const {P,C,items,rooms,full,bill,rareKeys,add,sum}=require('./sources.cjs')
const {ledger,habits}=require('./market.cjs')
const {tripTime}=require('./journey.cjs')
const styles={
  regular:{label:'Regular',survive:.56,pair:.64,pace:1,covered:.83,kit:2,range:[6,8],spare:12,focus:.73,hunt:.19},
  veteran:{label:'Veteran',survive:.70,pair:.68,pace:.93,covered:.92,kit:1.7,range:[5.8,7.8],spare:14,focus:.91,hunt:.28},
  careful:{label:'Learning',survive:.45,pair:.57,pace:1.08,covered:.76,kit:2.3,range:[6.2,8],spare:11,focus:.60,hunt:.14}
}
const defaults={rewards:true,protection:true,parallel:true,timed:true,seekJob:.46,
  joint:P.joint,session:120,weekly:8,bag:true,proof:.86,deposits:true,fees:.25,plan:true,
  packs:'budget',selling:'first',purse:.40}
function stream(seed){
  let state=seed|0
  return function(){
    state=(state+0x9e3779b9)|0
    let x=state
    x=Math.imul(x^(x>>>16),0x7feb352d)
    x=Math.imul(x^(x>>>15),0x846ca68b)
    return ((x^(x>>>16))>>>0)/4294967296
  }
}
// Averages for eligible actions per live raid minute after validation.
// Fractional actions are stochastically rounded. Shared stream held apart
// from loot and survival so a skills change cannot reroll the map.
const rate={endurance:18,stride:68,hauling:13,vault:.20,search:2.45,aim:.61}
const skills=Object.fromEntries(P.skills.map(s=>[s.id,s]))
function practice(xp,minutes,rng,keys,speed=1){
  for(const id of keys){
    const s=skills[id]
    const gain=Math.floor(minutes*rate[id]*speed*(.5+rng())+rng())
    xp[id]=Math.min(s.mastery,(xp[id]||0)+Math.min(s.limit,gain))
  }
}
const skillIds=Object.keys(skills)
const need=(step,state)=>
  (!step.loyalty||C.level(state.levels[step.loyalty[0]])>=+step.loyalty[1])&&
  (!step.skill||state.xp[step.skill]>=P.threshold(skills[step.skill],step.min))&&
  state.cash>=step.fee

const ids=Object.keys(rooms)
const traders=Object.keys(C.traders)
const routes=Object.fromEntries(ids.map(id=>[id,Object.entries(rooms[id].expected)]))
const build=P.steps
// A player working on one tier at a time doesn't use today's sailcloth
// on next month's gaskets. This is an ordering policy, not a build gate.
const plans=[null,...[1,2,3].map(tier=>bill(build.filter(s=>s.tier<=tier)))]
const stageLists=Object.fromEntries(traders.map(t=>[t,C.jobs.filter(j=>j.trader===t)]))
const boms=Object.fromEntries(Object.entries(P.parts).map(([k,v])=>[k,{...v,qty:full.parts[k]}]))
const lines=Object.keys(boms)
const goods=Object.keys(P.stations)
const urgent={Vice:3,Tape:1.15,Plate:1.5,Brine:1.5,Tile:1.3,Cloth:1.45,Shuttle:1.3}
// The native contents remain exclusive of each bonus shelf roll. Two pools
// can independently put copies of the same material into a searched case.
const sampled={}
for(const [id,r] of Object.entries(rooms)){
  sampled[id]=r.modes.map(mode=>mode.rolls.map(roll=>Object.entries(roll.probs).map(([tag,p])=>{
    const extra=tag.startsWith('+'),key=extra?tag.slice(1):tag
    return {key,p,stack:roll.live?1:roll.surface&&!extra?(items[key].stack>1?0:1):P.bundle[key]||1}
  })))
}
function search(id,risk,rng,finds) {
  for(const roll of sampled[id][risk?risk-1:0]){
    let draw=rng()
    for(const {key,p,stack} of roll) {
      draw-=p
      if(draw<0){
        finds[key]=(finds[key]||0)+(stack||(rng()<.22?2:1))
        break
      }
    }
  }
}
// Six-wide bag. Leave the last two squares for medicine. Mission objects
// go in first. Check rotations, stack fill and remaining mass per object.
function carrier(rows,spare,limited){
  let used=3<<(6*rows-2), kg=spare
  const stacks={}
  function place(w,h) {
    let mask=(1<<w)-1
    for(let i=1;i<h;i++)mask|=((1<<w)-1)<<(6*i)
    for(let y=0;y<=rows-h;y++) for(let x=0;x<=6-w;x++){
      const cells=mask<<(6*y+x)
      if(!(cells & used)){used|=cells;return true}
    }
    return false
  }
  return key=>{
    if(!limited)return true
    const {w,h,kg:weight,stack}=items[key]
    if(weight>kg+1e-8)return false
    if(!stacks[key]&&!place(w,h)&&!(w!==h&&place(h,w)))return false
    stacks[key]=((stacks[key]||0)+1)%stack
    kg-=weight
    return true
  }
}
const enough=(inventory,cost,qty=1)=>{
  for(const key in cost) if((inventory[key]||0)<cost[key]*qty)return false
  return true
}
// Only an install crew and the seven relevant assembly recipes are simulated.
// At each return, resolve finished jobs, then start affordable work. Each bench
// can run one batch. Existing fixtures keep working during a refit.
function workshop(opts) {
  const state={levels:{M:0,V:0,I:0},cash:0,xp:{}}
  const installed=Object.fromEntries(P.initial.map(k=>[k,true])),bins={},waiting={...full.parts},queue=[],busy={}
  let energy=0,capacity=0,slots=0,powered=0,used=0,starts=0
  state.tier=opts.plan?1:3
  let tierLeft=build.filter(s=>s.tier===state.tier).length
  function checkIn(now,record) {
    function canPay(price){
      if(!price)return true
      return powered<slots && price<=capacity && energy+(bins.Marrow||0)*P.perCell>=price
    }
    function start(recipe,lane,kind,qty=1){
      const price=recipe.charge*qty
      while(energy<price){bins.Marrow--;energy+=P.perCell}
      if(energy>capacity)throw Error('Charge overflow')
      energy-=price
      used+=price
      if(lane==='fit'){
        state.cash-=recipe.fee
        add(bins,recipe.cost,-1)
      }else add(bins,recipe.cost,-qty)
      if(price)powered++
      starts++
      busy[lane]=true
      queue.push({lane,kind,qty,price,due:now+(opts.timed?recipe.minutes*qty:0)})
    }
    do{
      for(let i=queue.length-1;i>=0;i--){
        const task=queue[i]
        if(task.due>now)continue
        const {lane,kind,qty,price}=task
        if(price)powered--
        busy[lane]=false
        queue.splice(i,1)
        if(lane==='fit'){
          installed[kind]=true
          if(!--tierLeft&&state.tier<3){
            state.tier++
            tierLeft=build.filter(s=>s.tier===state.tier).length
          }
          record(kind)
          if(kind[0]==='G'){
            const tier=+kind[1]
            capacity=P.capacity[tier]
            slots=opts.parallel?P.power[tier]:1
          }
        }else bins[kind]=(bins[kind]||0)+qty
      }
      if(!busy.fit){
        for(const step of build){
          if(step.tier>state.tier||installed[step.id]||!step.pre.every(k=>installed[k])||!canPay(step.charge)||!need(step,state)||!enough(bins,step.cost))continue
          start(step,'fit',step.id)
          break
        }
      }
      for(const key of lines){
        const r=boms[key], lane=r.at[0]
        if(!waiting[key]||!installed[r.at]||busy[lane])continue
        const next=(plans[state.tier].parts[key]||0)-(full.parts[key]-waiting[key])
        let n=Math.min(3,next)
        if(n<=0)continue
        while(n&&(!enough(bins,r.cost,n)||!canPay(n*r.charge)))--n
        if(!n)continue
        waiting[key]-=n
        start(r,lane,key,n)
      }
    }while(!opts.timed&&queue.length)
  }
  function verify(){
    if(state.cash<0||queue.length||sum(waiting)||used!==full.charge||energy!==full.remaining||
       Object.values(bins).some(x=>x!==0)) throw Error('Unbalanced install bill')
    return starts
  }
  return {installed,bins,state,checkIn,verify}
}

function simulate(seed,who='regular',overrides={}) {
  const opt={...defaults,...overrides}
  const style={...styles[who],...opt.style}
  const rand=stream(seed), dice=stream(seed^0x2a3036cb), loot=stream(seed^0x34d65fa4)
  const one=list=>list[Math.floor(rand()*list.length)]
  const {installed,bins,state,checkIn,verify}=workshop(opt)
  const {levels}=state, work=stream(seed^0x97cb6821)
  const market=ledger(stream(seed^0x8359ab7)), held={},mission=stream(seed^0xbacc315)
  let deposited=0, lost=0, kitSpend=0
  const remaining={...full.raw}, stamps={}, found={}, done={}, rescued={}
  // A new runner brings a Courier. Keep it on extraction. After a loss
  // the six-cell Satchel is free. Price replacement bags at neutral stock.
  // Separate the installer and other kit budgets. Do not sell the starter set.
  const luggage=stream(seed^0x57a18f91)
  let rows=2, paid=0, repurchased=0, issued=0, upgrades=0, withheld=0, sales=0
  let purse=200
  function prepare(){
    if(opt.packs==='fixed')return levels.V>=5||installed.S2?3:2
    if(rows)return rows
    if(opt.packs==='budget'&&levels.V>=5&&purse>=3*items.Survey.value)rows=3
    else if(opt.packs==='budget'&&purse>=items.Courier.value)rows=2
    else {issued++;return rows=1}
    const price=items[rows===3?'Survey':'Courier'].value
    paid+=price
    purse-=price
    repurchased++
    return rows
  }
  function recoverPack(id,risk){
    // Upgrade on the spot after looting a checked room. For simplicity
    // the extra space is only used on subsequent outings. No resale.
    if(opt.packs==='fixed'||rows===4)return
    const label=rooms[id].box, draw=luggage()
    let found=0
    const p=label==='Sports duffel'?.27/3:label==='Travel suitcase'?.21/3:label==='Freight crate'?.32/6:0
    if(draw<p)found=3
    else if(draw<p*2)found=2
    if(label==='Authority vault'&&luggage()<.2)found=4
    if(risk&&luggage()<.42/7)found=Math.max(3,found)
    if(found>rows){upgrades++;rows=found}
  }
  const milestone={}, wet=new Set(), rareSet=new Set(rareKeys)
  let outstanding=full.units, finished=0, active=0, wall=0, sessionStart=0, sessions=1,
      sessionUsed=0, raids=0, survived=0, hits=0, protectedCount=0, useful=0, wasted=0, grants=0,
      last='',dry=0, jobs=0, fitCount=0, evidence=0, weightLost=0, chosen=0, initial=0
  const record=key=>{milestone[key]??=active/60}
  for(const k of traders)record(k+'L1')
  function built(id){
    record(id)
    if(++fitCount===P.steps.length){
      record('finished')
      milestone.days=wall/1440
      milestone.finRaids=raids
      finished=verify()
    }
    const tier=id[1]
    if(goods.every(k=>installed[k+tier])) record('tier'+tier)
  }
  function credit(key,n,kind){
    // This forecast admits only personally recovered goods and job
    // payments. Every unit already satisfies the origin check. Never set
    // aside the first motor for an optional later upgrade.
    if(!['loot','grant','recovery'].includes(kind))throw Error('Unverified material')
    const amount=Math.min(n,remaining[key])
    if(!amount)return
    remaining[key]-=amount
    outstanding-=amount
    bins[key]=(bins[key]||0)+amount
    if(kind==='grant')grants+=amount
    if(kind==='loot')useful+=amount
    if(kind==='recovery'){
      rescued[key]=(rescued[key]||0)+1
      protectedCount++
    }
    if(!outstanding){
      last=key
      record('stocked')
      milestone.stockDays=wall/1440
      milestone.raids=raids
      milestone.requested=jobs
      milestone.activeKit=kitSpend
      milestone.escapes=survived
      milestone.scavenged=useful
      milestone.earned=grants
      milestone.recovered=protectedCount
      milestone.overflow=wasted
      milestone.unpacked=weightLost
      milestone.inspections=hits
      milestone.fronts=chosen
      milestone.risk=initial
      milestone.sessions=sessions
      Object.assign(milestone,{bagCost:paid,bagsBought:repurchased,freePacks:issued,upgrades,withheld,budget:purse})
      for(const id of skillIds)milestone['xp'+id]=state.xp[id]
    }
  }
  function next(t){
    const chain=stageLists[t],n=levels[t]
    if(n===chain.length)return
    // Mara and Ion have two independent opening jobs in the current game.
    if(n===0&&t!=='V')return chain[+(rand()<.5)]
    if(n===1&&!done[chain[0].id])return chain[0]
    return chain[n]
  }
  const current=j=>j.stages[found[j.id]||0]
  const storyPlace=j=>current(j).room
  const costOf=j=>opt.deposits&&current(j).deposit
  function requested(open){
    const wanted={}
    for(const j of open){
      const deposit=costOf(j)
      if(deposit&&deposit.source!=='issued')add(wanted,deposit.cost)
    }
    for(const k in wanted)wanted[k]=Math.max(0,wanted[k]-(held[k]||0))
    return wanted
  }
  function equipped(j){
    const deposit=costOf(j)
    return !deposit||deposit.source==='issued'||enough(held,deposit.cost)
  }
  function deliver(j,success,pack){
    const deposit=costOf(j)
    if(!deposit)return
    for(const [k,n] of Object.entries(deposit.cost)){
      if(deposit.source==='issued')kitSpend+=n*items[k].value
      else held[k]-=n
      if(success)deposited+=n
      else lost+=n
      // Reserve space on each successful arrival. A late failure to
      // collect evidence can still leave the offered supplies behind.
      if(pack)for(let i=0;i<n;i++)if(!pack(k))throw Error('Cannot carry '+j.id)
    }
  }
  function handIn(job){
    evidence++
    const n=found[job.id]=(found[job.id]||0)+1
    if(n<job.stages.length)return
    done[job.id]=true
    state.cash+=Math.floor(job.credits*opt.fees)
    purse+=Math.floor(job.credits*opt.purse)
    record('job'+job.id)
    if(opt.rewards)for(const k in job.grant)credit(k,job.grant[k],'grant')
    const t=job.trader
    const rank=C.level(++levels[t])
    record(t+'L'+rank)
    jobs++
    if(jobs===C.jobs.length)record('campaign')
    if(C.coda.requires.every(k=>done[k]))record('coda')
  }
  function choose(candidates,wanted){
    if(rand()>style.focus)return one(candidates)
    // Score what a runner could know before entry. Never inspect rolled loot.
    // Early utility needs get precedence. Late play concentrates on missing fittings.
    let high=-1,best
    for(const id of candidates){
      const {family,guarded}=rooms[id]
      let score=.004
      for(const [key,avg] of routes[id]){
        if(wanted[key])score+=4*avg
        if(!remaining[key])continue
        const inTier=plans[state.tier].raw[key]||0
        const due=inTier>full.raw[key]-remaining[key]
        const priority=!installed.U1&&['Vice','Plate','Tape'].includes(key)?6:
                       !installed.G1&&['Motor','Circuit','Cable','Tape','Plate'].includes(key)?1.6:1
        const rarity=rareSet.has(key)?(4+(stamps[family]||0)*.22):urgent[key]||1
        score+=Math.min(1,remaining[key]/full.raw[key]*4+.24)*priority*rarity*avg*(due?1:.28)
      }
      if(remaining.Tissue && family==='clinic' && opt.protection)score+=.1
      score*=(.55+.9*rand())*(guarded?.91:1)
      if(score>high){high=score;best=id}
    }
    return best
  }
  // Simulate whole raids. Calendar time advances through idle periods while
  // active time counts the raid plus recovery, inventory and deployment.
  while(!finished || jobs<C.jobs.length){
    if(sessionUsed>=opt.session){
      sessionStart+=7*1440*sessionUsed/(60*opt.weekly)
      wall=Math.max(wall,sessionStart)
      sessionUsed=0
      sessions++
      if(!finished)checkIn(wall,built)
      if(finished && jobs===C.jobs.length)break
    }
    if(++raids>5000)throw Error('Unresolved campaign seed '+seed+' '+JSON.stringify({remaining,levels,installed,bins}))
    const open=traders.map(next).filter(Boolean)
    const available=open.filter(equipped),wanted=requested(open)
    const seek=available.length&&(!outstanding||rand()<opt.seekJob)
    const job=seek?one(available):undefined
    const first=job?storyPlace(job):choose(ids,wanted)
    const surge=rand()<.5?1:3
    const risk=id=>rooms[id].guarded?(+id[1]===surge?2:1):0
    const trip=[first]
    if(rand()<style.pair)trip.push(choose(rooms[first].adjacent,wanted))
    const target=job||available.find(j=>trip.includes(storyPlace(j)))
    const danger=Math.max(...trip.map(risk))
    const travel=prepare()
    const survivedFight=dice()<style.survive-[0,.04,.08][danger]
    const duration=survivedFight?tripTime(style,first,trip[1],target,dice()):2+4.5*dice()
    const win=survivedFight&&duration<=30
    const runtime=Math.min(30,duration)
    const length=runtime+style.kit
    wall+=length
    sessionUsed+=length
    active+=length
    practice(state.xp,runtime,work,skillIds)
    if(!win){rows=0;if(target)deliver(target,false)}
    if(win){
      survived++
      if(outstanding){
        chosen+=trip.length
        initial+=trip.filter(k=>rooms[k].guarded).length
      }
      const pack=carrier(travel,style.spare,opt.bag)
      const success=target&&dice()<opt.proof && (!target.live||pack(target.live[1]))
      if(target&&target.live&&travel<items[target.live[1]].h&&travel<items[target.live[1]].w)withheld++
      if(target)deliver(target,!!success,pack)
      if(outstanding||sum(wanted)){
        const drops={},checked=[]
        wet.clear()
        for(const id of trip){
          if(loot()>style.covered)continue
          search(id,risk(id),loot,drops)
          recoverPack(id,risk(id))
          checked.push(rooms[id].family)
          hits++
        }
        let organ
        if(loot()<style.hunt){
          organ=P.tissue[Math.floor(loot()*P.tissue.length)]
          drops.Tissue=1
        }
        // Hold separately from the fitters' bins. A deposit found today
        // can go into a mission only on a subsequent deployment.
        for(const k in wanted){
          let n=0
          while(n<wanted[k]&&drops[k]&&pack(k)){
            drops[k]--
            held[k]=(held[k]||0)+1
            n++
          }
        }
        const missing=Object.keys(drops).filter(k=>remaining[k])
        missing.sort((a,b)=>(rareSet.has(b)-rareSet.has(a))||((urgent[b]||1)-(urgent[a]||1)))
        for(const key of missing){
          const n=Math.min(remaining[key],drops[key])
          wasted+=drops[key]-n
          for(let i=0;i<n;i++){
            if(!pack(key==='Tissue'?organ:key)){weightLost++;continue}
            wet.add(key)
            drops[key]--
            credit(key,1,'loot')
          }
        }
        for(const key in drops) if(!missing.includes(key)) wasted+=drops[key]
        // Only surplus physical workshop inputs that still fit count as
        // saleable lots. Keep the first tools and access chits out entirely.
        if(outstanding)for(const key in drops){
          if(!drops[key]||remaining[key]||!(key in full.raw)||key==='Tissue')continue
          let n=0
          while(n<drops[key]&&pack(key))n++
          if(n)market.sell(key,n)
        }
        if(wet.has('Tissue'))dry=0
        // A run of dry returns unlocks a separate local job. A player
        // can complete one per deployment alongside the main story.
        let attempted=false
        if(opt.protection)for(const family of checked){
          const fitting=P.rare[family]
          // After all three stories close the contacts can cross-check
          // records. A real find on the proof run never cancels earned pay.
          const threshold=jobs===C.jobs.length?opt.joint:
            C.level(levels[P.brokers[family]])===5?P.preferred:P.dryVisits
          const count=stamps[family]||0
          let paid=false
          if(remaining[fitting]&&count>=threshold&&!attempted){
            attempted=true
            if(mission()<opt.proof){
              credit(fitting,1,'recovery')
              paid=true
            }
          }
          stamps[family]=paid||wet.has(fitting)?0:count+1
          if(family==='clinic'&&remaining.Tissue&&!wet.has('Tissue')){
            if(dry>=P.clinicVisits&&!attempted){
              attempted=true
              if(mission()<opt.proof){
                dry=0
                credit('Tissue',1,'recovery')
              }
            }else dry++
          }
        }
      }
      if(success)handIn(target)
      const proceeds=market.total()[opt.selling]
      purse+=proceeds-sales
      sales=proceeds
    }
    if(!finished)checkIn(wall,built)
  }
  if(evidence!==C.jobs.reduce((n,j)=>n+j.stages.length,0)||outstanding||grants+useful+protectedCount!==full.units) throw Error('Unaccounted stages or materials')
  const trade=market.total()
  for(const habit of habits)milestone[habit]=trade[habit]
  milestone.lots=trade.lots
  milestone.gap=trade.compare-trade.first
  milestone.deposited=deposited
  milestone.lost=lost
  milestone.kitSpend=kitSpend
  milestone.starts=finished
  milestone.tail=milestone.finished-milestone.stocked
  milestone.survival=100*milestone.escapes/milestone.raids
  milestone.end=Math.max(milestone.finished,milestone.campaign)
  return {milestone,last,rescued}
}
module.exports={simulate,carrier,search,styles,stream,defaults,workshop,practice,rate,need}
