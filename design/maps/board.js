// Local design instrument. Works over file://, with no CDN, storage or live data.
'use strict'
;(()=>{
  const $=id=>document.getElementById(id)
  const query=new URLSearchParams(window.location.search)
  const state={key:query.get('district')==='S'?'S':'K',mode:'rare',spawn:'P1',choice:0,
    room:'',stage:'',found:true,watch:-1,via:-1,closed:-1,leaveBy:'',minutes:30,special:false,diverge:true}
  const activeModes=Object.entries(Routes.modes)
  const select=(id,name,rows,current)=>`<label>${name}<select id="${id}">${rows.map(([v,n])=>`<option value="${v}"${v===current?' selected':''}>${n}</option>`).join('')}</select></label>`
  const buttons=(id,rows,current,cl='group')=>`<div class="${cl}">${rows.map(([v,n])=>`<button data-${id}="${v}" aria-pressed="${current===v}">${n}</button>`).join('')}</div>`
  const table=(head,body)=>`<div class="scroll"><table><thead><tr>${head.map(n=>`<th>${n}</th>`).join('')}</tr></thead><tbody>${body}</tbody></table></div>`
  const metre=n=>Math.round(n).toLocaleString('en-GB')+' m'
  const pad=n=>String(n).padStart(2,'0')
  const time=n=>{const a=Math.round(Math.abs(n));return (n<-.5?'−':'')+pad(Math.floor(a/60))+':'+pad(a%60)}
  const span=a=>a+'%'
  const metric=(tag,value,cl='')=>`<div><span class="cap">${tag}</span><b class="${cl}">${value}</b></div>`
  const guide=v=>v.map(([icon,label,colour])=>`<span><i style="color:${colour}">${icon}</i>${label}</span>`).join('')
  const tag=(v,cl='mint')=>`<span class="cap ${cl}">${v}</span>`
  const dial=(value,max,col='var(--mint)')=>`<div class="ruler"><b style="width:${value/max*100}%;background:${col}"></b></div>`
  let book,g,d,stage,goals,run,other,mode,tab,raf=0,zoom=0,chosen=3,sec=0
  const maps={},canvas=$('plot'),playhead=$('playhead')
  const hazard={post:'Guard post',surge:'Hot zone',quiet:'Back street',drift:'Patrol route',nest:'Horror nest'}
  const info=id=>book.fabric.yards[+id[1]]
  const title=id=>id[0]==='P'?g.nodes[id].name+' · '+info(id).name:g.nodes[id].name
  const marks=()=>d.rows.map((r,i)=>[i,(i+1)+' · '+r[0]])
  function district(key,first=false){
    state.key=key
    book=Survey.results[key]
    d=book.d
    g=maps[key]??=Routes.map(d)
    goals=Flow.missions(key)
    stage=first&&goals.find(s=>s.id===query.get('job'))||goals[0]
    state.stage=stage.id
    if(first&&query.get('job')===state.stage)state.mode='mission'
    reset()
    const picked=first&&d.places.find(a=>a.id===query.get('room'))
    if(picked)state.room=picked.id
  }
  function reset(){
    state.room=state.mode==='mission'?stage.room:Flow.placeFor(g,state.mode,state.spawn)
    state.leaveBy='';state.choice=0;state.via=-1
  }
  const location=(id,label='Study the site')=>`<button class="inline" data-show="${id}">${label} ↗</button>`
  function controls(){
    const {spawn,choice,room,via,leaveBy,minutes,mode:k,found,watch,closed,special}=state
    const canPair=['rare','stock'].includes(k),visits=['rare','stock','late'].includes(k)
    const alternatives=Flow.pair(g,room).map((id,i)=>[i,title(id)])
    const all=d.places.map(a=>[a.id,a.name+' · '+hazard[a.danger]])
    const exit=run.stops.at(-1).id
    const shifts=marks()
    const open=$('uncertainty')?.open||state.closed>=0||state.watch>=0||state.via>=0
    $('aside').innerHTML=`<section class="panel stack">
      <div class="split"><span class="cap">Run type</span>${tag(mode.speed.toFixed(2)+' m/s','blue')}</div>
      ${buttons('mode',activeModes.map(([id,m])=>[id,m.name]),k,'two')}
      <p>${mode.aim}</p>
      ${select('spawn','Starting approach',d.starts.map((_,i)=>['P'+i,title('P'+i)]),spawn)}
      ${k==='mission'?select('stage','Contract · '+goals.length+' local legs',goals.map(a=>[a.id,a.id+' · '+a.title+' / '+title(a.room)]),stage.id):
        visits?select('room','First compound',all,room):k==='quiet'?buttons('choice',[[0,'North branch'],[1,'South branch']],choice):''}
      ${canPair?buttons('found',[[true,'Leave with find'],[false,'Check both']],found):''}
      ${canPair&&!found||k==='late'?select('choice','Second stop',alternatives,choice):''}
      <details id="uncertainty" ${open?'open':''}><summary>Crossings and patrols</summary><div class="stack">
        ${select('via','First crossing',[[-1,'Use route judgement'],...shifts.filter(([i])=>i!==closed)],via)}
        ${select('watch','Patrol reported',[[-1,'No report'],...shifts.filter(([i])=>i!==closed)],watch)}
        ${select('closed','Passage blocked',[[-1,'All open'],...shifts],closed)}
        <p>Closing a passage blocks both levels. A sighting adds risk. A forced crossing takes priority over a sighting.</p>
      </div></details>
      <label class="check"><input id="special" type="checkbox" ${special?'checked':''}> Show ${g.cache.length} hidden caches</label>
    </section>
    <section class="panel stack">
      <div class="split"><span class="cap">Choose an exit</span><span class="cap mint">${pad(minutes)}:00 close</span></div>
      ${buttons('leave',run.exits.map(l=>[l.to,`<b>${title(l.to)}</b><small>${metre(l.dist)} · ${time(Routes.time(l,run.exitPace)+4)}</small>`]),exit,'two')}
      <p class="tiny">Time from the final stop, including a four-second hold. ${via>=0?'Both options honour the crossing where applicable.':'The second exit favours a different door and crossing.'}</p>
      ${buttons('minutes',Survey.clocks.map(m=>[m,m+' min']),minutes)}
      <p class="tiny">The 30-minute limit is the design. Try shorter or longer clocks to test the warning.</p>
    </section>`
  }
  function itinerary(){
    const x=run.stops.at(-1),r=run.decision
    const spot=g.nodes[r.after]
    const a=d.places.find(v=>v.id===r.after)
    const log=[]
    function step(at,head,text){log.push([at,head,text])}
    step(run.start,title(run.spawn),info(run.spawn).detail)
    for(const z of run.gates)step(z.at,(z.id+1)+' · '+d.rows[z.id][0]+' / '+(z.high?'exposed':'low route'),d.rows[z.id][2])
    for(const l of run.stops){
      const a=d.places.find(v=>v.id===l.id)
      const dest=l.id[0]==='X'
      const desc=dest?d.exits[+l.id[1]].sign:a?(state.mode==='mission'?stage.action:a.decision):
        l.id[0]==='C'?'Inspect the cache from the screened side. The lid must be visible to interact.':Flow.signals.quiet
      step(l.at,title(l.id)+' · '+(dest?'hold ':'stop ')+time(l.dwell),desc)
    }
    log.sort((a,b)=>a[0]-b[0])
    $('under').innerHTML=`<div class="metrics" aria-live="polite">
      ${metric('Travel',metre(run.m))}${metric('At exit',time(x.at))}${metric('Remaining',time(run.slack),run.slack<0?'red':run.slack<120?'amber':'mint')}
      ${metric('Crossings',run.gates.map(m=>m.id+1).join(' · '))}
    </div>
    ${run.slack<120?`<p class="state">${run.slack<0?'Gate closes before the hold finishes.':'The two-minute warning sounds before extraction.'}</p>`:''}
    <ol class="routeLine">${log.map(([t,h,p])=>`<li><button class="jump" data-at="${Math.floor(t)}" title="See this point">${time(t)}</button><div><b>${h}</b><span class="small">${p}</span></div></li>`).join('')}</ol>
    <div class="section">
      <h2>${a?a.landmark:spot.name}</h2><p>${mode.turn} ${a?a.retreat:''}</p>
      ${a?`<p class="note">${location(a.id)} · ${a.box} and ${a.surface.toLowerCase()} · ${hazard[a.danger]}</p>`:''}
      <p class="small">Tap a time to jump ahead. Select a triangle, a crossing, an eligible exit or a compound on the plan to reroute. Elapsed times include search and approach allowances. Combat and player error can add minutes.</p>
    </div>`
  }
  function roomTable(){
    const {result}=book
    const rows=d.places.map((a,i)=>{
      const details=Report.rooms[a.id],part=Plan.rare[a.family]
      const chance=details.modes.map(m=>(100*m.odds[part]).toFixed(1)+'%').join(' / ')
      const times=result.quick[i]
      return `<tr class="${run?.stops.some(s=>s.id===a.id)?'selected':''}"><td><button data-room="${a.id}">${a.name}</button><br><small>${hazard[a.danger]}</small></td>
        <td><b>${Plan.items[part].name}</b> · ${chance}<br><small>${a.box} + ${a.surface.toLowerCase()}</small></td>
        <td><b>${Report.items[a.relic].name}</b> · ${a.chance}%<br><small>${a.holder}</small></td>
        <td>${time(times.first)} / ${time(times.second)}</td><td>${times.haul.map(metre).join(' · ')}</td></tr>`
    }).join('')
    return `<section class="section"><h2>Where a rush can pay off</h2>
    <p>Locations stay fixed. Each percentage is an internal design roll per untouched room. Fittings include the container and the supported surface. Paired rates mean a guarded room and its more dangerous state. The separate relic can appear only on its named fixture in that compound.</p>
    ${table(['Compound','Fitting · room chance','Relic · fixed socket','First / second¹','Carry · P10 / median / P90²'],rows)}
    <p class="small foot">¹ Two fastest start corridors at a fixed 4.65 m/s, for comparison only. ² Across six starts, following the preferred loaded route to an eligible gate. Click a compound to force a rush. All prices, odds and diagrams stay in the design study.</p></section>`
  }
  function gates(busy){
    return `<section class="section"><h2>Six ways across</h2><p>${d.notes[0]} ${d.notes[1]}</p>
      <div class="gates">${d.rows.map(([name,sound,behaviour],i)=>{
        const m=book.traffic.spans[i],hot=busy?chosen===i:run.gates.some(z=>z.id===i)
        const bank=g.forks[i],a=g.nodes[bank.left],b=g.nodes[bank.right]
        const low=g.lookup[bank.u+':'+bank.v]
        return `<section class="${hot?'hit':''}"><span class="cap">0${i+1} · ${sound}</span><h3>${name}</h3>
          <div class="split tiny"><span>${span(m.traffic)} of crossings</span><span>${span(m.contact)} near passes</span></div>
          ${dial(m.traffic,35,hot?'var(--pink)':'var(--mint)')}
          <p>${behaviour}</p>
          <p class="small">The routes split ${metre(Math.min(Routes.gap(a,bank),Routes.gap(b,bank)))} from the centre on the nearer bank. Allow ${low.delay} s extra below.</p>
          <div class="line"><button data-gate="${i}" class="inline">${busy?'Inspect':'Route through'} ↗</button>${location('pass'+Math.floor(i/2),'Art')}</div></section>`
      }).join('')}</div></section>`
  }
  function traffic(){
    const {traffic:t}=book
    const m=t.spans[chosen],row=d.rows[chosen],clock=Survey.clocks.indexOf(state.minutes)
    const [before,late]=t.outcomes[clock]
    $('aside').innerHTML=`<section class="panel stack">
      ${select('inspect','Watch a crossing',marks(),chosen)}
      <h2>${row[0]}</h2><p>${row[2]}</p>
      <div class="two"><div>${tag('Share of traffic')}<h2>${m.traffic}%</h2></div><div>${tag('Near passes','amber')}<h2>${m.contact}%</h2></div></div>
      <div>${activeModes.map(([k,v])=>{
        const a=t.series[k],sum=a.spans.reduce((x,y)=>x+y,0),n=Routes.round(100*a.spans[chosen]/sum)
        return `<div class="share"><div class="split small"><span>${v.name}</span> <b>${n}%</b></div>${dial(n,100,v.colour)}</div>`
      }).join('')}</div>
      <p class="small">Share of each play style’s crossings using this passage. Choose another number on the plan to compare.</p></section>
      <section class="panel stack"><span class="cap">Raid limit</span>
      ${buttons('minutes',Survey.clocks.map(m=>[m,m+' min']),state.minutes)}
      <p>${span(before)} leave before the warning, ${span(Routes.round(100-before-late))} in the final two minutes and ${span(late)} miss the gate.</p>
      </section>`
    const keep=t.curve.map((n,i)=>`<div title="Minute ${i} · ${n}% still in"><i style="height:${n}%;background:var(--${i>=state.minutes?'pink':i>=state.minutes-2?'amber':'mint'})"></i></div>`).join('')
    $('under').innerHTML=`<div class="metrics">${metric('Earlier exits',time(t.t[0]))}${metric('Median',time(t.t[1]),'mint')}${metric('Later exits',time(t.t[2]))}${metric('At 20 min',t.curve[20]+'%','amber')}</div>
      <div class="section"><h2>How long people stay</h2><div class="hist" role="img" aria-label="Estimated share in raid each minute. Median exit after ${time(t.t[1])}.">${keep}</div>
      <div class="split cap"><span>0 min</span><span>10</span><span>20</span><span>30 min</span></div>
      <p class="small foot">First tenth, median and ninth tenth of exit times. The bars count planned trips still in progress each minute, even when a shorter clock would interrupt them. Amber flags the two-minute warning. Pink means over time.</p>
    </div>`
    $('wide').innerHTML=`<section class="section"><h2>Who crosses paths</h2><p>${Survey.N.toLocaleString('en-GB')} simulated raids. Six runners and four later rival routes per raid. A near pass means reaching the same crossing within 18 seconds of someone else, even on separate levels. A gunfight requires more than a near pass.</p>
    ${table(['Run type','Trips','Median travel','Median exit','Near anyone','Near rival AI','Over '+state.minutes+' min'],activeModes.map(([k,v])=>{
      const s=t.series[k]
      return `<tr><td><button data-test="${k}">${v.name}</button></td><td>${s.n}</td><td>${metre(s.dist[1])}</td><td>${time(s.t[1])}</td><td>${s.meet}%</td><td>${s.rival}%</td><td>${s.outcomes[clock][1]}%</td></tr>`
    }).join(''))}
    <p class="small foot">No deaths, loot depletion, line-of-sight combat or player telemetry in this rehearsal. The drawing counts the share of all routes using each section. The numbers on the river divide all crossing events between the six passages.</p></section>${gates(true)}`
  }
  function scales(){
    $('tag').textContent='Approximate spans   /   shared scale'
    Plot.scale(Survey)
    $('legend').innerHTML=guide([['■','Dead Current · trial','#76f2c3'],['■','Start and exit coordinates · Tarkov','#ff618c'],['■','Oriented boundary · ARC Raiders','#91cfff'],['+','Grid step 100 m','#fff']])
    const agg=(a,k)=>a.map(q=>q[k]).sort((p,q)=>p-q)
    const middle=a=>time(.5*(a[5]+a[6]))
    $('under').innerHTML=`<section class="section"><h2>What changes on foot</h2>
    <p>The districts occupy a 760 × 418 m window. The survey keeps the original lane widths and room dimensions. The shorter walk between sites gives each crossing a larger share of the journey.</p>
    <div class="two">${Survey.baseline.map(t=>{
      const b=Survey.results[t.key],s=b.result
      return `<section class="panel pad stack"><h3>${b.d.name}</h3><p>On the existing map a ${t.kg} kg starter load reaches the nearest guaranteed exit in ${time(agg(t.exits,'t')[0])} at a sprint. Across all 12 routes the medians are ${middle(agg(t.exits,'t'))} sprinting and ${middle(agg(t.exits,'w'))} walking.</p>
      <p>${t.seen.length} of 15 spawn pairs have a clear standing sightline in the baseline. The closest loose-loot socket is ${metre(Math.min(...t.gaps))} from a regular exit.</p>
      <p class="note">The district trial has a median direct route of ${metre(s.dash[1])}. Every premium fixture is at least ${metre(s.nearest)} straight from any regular gate. The shortest planned carry is at least ${metre(Math.floor(s.minWalk))}.</p></section>`
    }).join('')}</div></section>`
    $('wide').innerHTML=`<div class="section"><h2>Distance evidence</h2>
    <p>Coordinates from <a href="https://json.tarkov.dev/regular/maps">Tarkov.dev’s regular maps feed</a> and Dead Current’s native district definitions. Bounds cover the starts and the exits together. Rotation, outliers, multiple floors and inaccessible ground all matter.</p>
    ${table(['District','Raid','Starts · exits','East–west','North–south','Farthest pair'],Survey.sizes.map(([name,,limit,[p,e],[x,y,far]])=>`<tr class="${name==='customs'?'selected':''}"><td>${name.replaceAll('-',' ')}</td><td>${limit} min</td><td>${p} · ${e}</td><td>${metre(x)}</td><td>${metre(y)}</td><td>${metre(far)}</td></tr>`).join(''))}</div>
    <div class="section"><h2>ARC Raiders</h2><p><a href="https://raider-tools.app/map-sizes/">Raider Tools</a> estimates oriented spans and polygon area. This community measure describes a boundary. The playable shape can be smaller. Treat the two games as separate comparisons.</p>
    ${table(['District','Long span','Short span','Reported area'],Survey.arc.map(([name,w,h,m])=>`<tr><td>${name}</td><td>${metre(w)}</td><td>${metre(h)}</td><td>${m.toFixed(3)} km²</td></tr>`).join(''))}</div>`
  }
  function draw(){
    if(tab==='art'||tab==='atlas')return
    if(tab==='scale'){Plot.scale(Survey);return}
    Plot.draw({g,book,busy:tab==='pressure',chosen,route:run,alternate:other,
      minute:sec,colour:mode.colour,closed:state.closed,watch:state.watch,special:tab==='routes'&&state.special})
    if(tab==='routes'){
      $('point').textContent=time(sec)+' / '+time(run.time)
      playhead.value=Math.min(Math.floor(sec),playhead.max)
    }
  }
  function zoomBy(n=0,reset=false){
    zoom=reset?0:Math.max(0,Math.min(4,zoom+n))
    const el=$('clip'),w=el.clientWidth,h=el.clientHeight
    const x=(el.scrollLeft+w/2)/el.scrollWidth,y=(el.scrollTop+h/2)/el.scrollHeight
    canvas.style.width=zoom?Math.max(850,w)*Math.pow(1.4,zoom-1)+'px':'100%'
    el.scrollLeft=x*el.scrollWidth-w/2;el.scrollTop=y*el.scrollHeight-h/2
    $('minus').disabled=!zoom;$('plus').disabled=zoom===4
  }
  function stop(){
    cancelAnimationFrame(raf);raf=0
    $('play').textContent='▶';$('play').setAttribute('aria-label','Play route')
  }
  function at(n){stop();sec=Math.min(run.time,n);draw()}
  function play(){
    if(raf){stop();return}
    if(sec>=run.time)sec=0
    const now=performance.now(),base=sec
    $('play').textContent='Ⅱ';$('play').setAttribute('aria-label','Pause route')
    function frame(t){
      sec=Math.min(run.time,base+(t-now)*.035)
      draw()
      if(sec>=run.time)stop()
      else raf=requestAnimationFrame(frame)
    }
    raf=requestAnimationFrame(frame)
  }
  let pending=''
  function render(){
    const focus=document.activeElement
    const inside=$('aside').contains(focus)||$('wide').contains(focus)
    const dataset=Object.keys(focus?.dataset||{})[0]
    stop();sec=0
    tab=['atlas','art','pressure','scale','routes'].includes(window.location.hash.slice(1))?window.location.hash.slice(1):query.has('job')||query.has('room')?'routes':'atlas'
    const scale=tab==='scale',art=tab==='art',busy=tab==='pressure',atlas=tab==='atlas'
    document.body.className=tab
    $('study').hidden=art||atlas;$('toggle').hidden=scale;$('replay').hidden=tab!=='routes'
    $('sector').textContent=scale?'Scale study   /   metres':(d.key==='K'?'01':'02')+'   /   '+d.terrain+'   /   760 × 418 m'
    $('title').textContent=(scale?'How far is far enough?':d.name+(busy?' · Traffic':art?' · Locations':''))
    for(const item of document.querySelectorAll('nav a')){
      if(item.hash==='#'+tab)item.setAttribute('aria-current','page')
      else item.removeAttribute('aria-current')
    }
    for(const btn of document.querySelectorAll('[data-key]'))btn.setAttribute('aria-pressed',btn.dataset.key===state.key)
    if(atlas)Atlas.scene(g,book)
    else if(art){
      $('wide').innerHTML=Locations.render(g,book)
      if(pending)$(pending)?.scrollIntoView({block:'start'})
      pending=''
    }else if(scale)scales()
    else{
      mode=Routes.modes[state.mode]
      run=Flow.route(g,state)
      const end=run.stops.at(-1).id
      other=run.exits.find(l=>l.to!==end)
      playhead.max=Math.ceil(run.time)
      $('tag').textContent=busy?'Traffic · plan share':mode.name+'   /   '+(state.spawn[1]<3?'W':'E')+(+state.spawn[1]%3+1)+' → '+title(end)
      const notes=busy?[['━','1–5%','#86dcff'],['━','5–10%','#ffdf90'],['━','10–18%','#ffa058'],['━','over 18%','#ff497d']]:
        [['━','Approach','#fff2da'],['━','Onward',mode.colour],['┄','Other exit','#98d9ff'],['□','Eligible exit','#83ffcc'],['⊖','Last boat','#98d9ff']]
      notes.push(['◯','Hot zone','#ff6389'],['◯','Guard post','#ffdb85'],['◯','Nest','#e499ff'])
      if(!busy&&state.special)notes.push(['◆','Cache','#ffd26a'])
      $('legend').innerHTML=guide(notes)
      if(busy)traffic()
      else{
        controls();itinerary()
        $('wide').innerHTML=roomTable()+gates(false)
      }
      draw()
    }
    if(!art&&!atlas)zoomBy()
    if(inside){
      const replacement=focus.id?$(focus.id):dataset&&document.querySelector('[data-'+dataset+'="'+focus.dataset[dataset]+'"]')
      replacement?.focus({preventScroll:true})
    }
  }
  function view(next){
    window.scrollTo(0,0)
    if(tab===next)render()
    else window.location.hash=next
  }
  function chooseRoom(room){
    state.mode='rare';reset();state.room=room;state.found=true;view('routes')
  }
  function chooseSpan(i){
    if(tab==='pressure')chosen=i
    else if(state.closed!==i){
      state.via=state.via===i?-1:i
      state.leaveBy=''
    }
    render()
  }
  function selectStart(id){state.spawn=id;state.leaveBy='';if(state.mode==='late'||state.mode==='stock')reset()}
  document.addEventListener('click',e=>{
    const a=e.target.closest('button')
    if(!a)return
    const data=a.dataset
    if(data.at)return at(+data.at)
    if(data.room)return chooseRoom(data.room)
    if(data.show){pending='plate-'+data.show;return view('art')}
    if(data.test){state.mode=data.test;reset();return view('routes')}
    if(data.gate){chooseSpan(+data.gate);return window.scrollTo(0,0)}
    if(data.key){district(data.key);zoom=0}
    else if(data.mode){state.mode=data.mode;reset();state.found=state.mode==='rare'}
    else if(data.found){state.found=data.found==='true';state.leaveBy=''}
    else if(data.minutes)state.minutes=+data.minutes
    else if(data.leave)state.leaveBy=data.leave
    else if(data.choice){state.choice=+data.choice;state.via=-1;state.leaveBy=''}
    else return
    render()
  })
  $('aside').addEventListener('change',e=>{
    const {id,value,checked}=e.target
    if(id==='spawn')selectStart(value)
    if(id==='stage'){stage=goals.find(v=>v.id===value);state.room=stage.room}
    if(id==='room')state.room=value
    if(id==='inspect')chosen=+value
    if(id==='special')state.special=checked
    if(['via','closed','watch','choice'].includes(id))state[id]=+value
    if(state.via===state.closed)state.via=-1
    if(state.watch===state.closed)state.watch=-1
    if(id!=='special')state.leaveBy=''
    render()
  })
  canvas.addEventListener('click',evt=>{
    if(tab==='scale')return
    const r=canvas.getBoundingClientRect(),p=Paper.metres({x:1000*(evt.clientX-r.left)/r.width,y:550*(evt.clientY-r.top)/r.height})
    const i=g.forks.findIndex(f=>Routes.gap(p,f)<19*Paper.s)
    if(i>=0)return chooseSpan(i)
    if(tab==='pressure')return
    const a=d.places.find(a=>Routes.gap(p,a)<21*Paper.s||Math.abs(p.x-a.x)<52*Paper.s&&Math.abs(p.y-a.y-(Paper.y(a.y)>472||a.id==='K2'?-29:29)*Paper.s)<11*Paper.s)
    if(a)return chooseRoom(a.id)
    const start=d.starts.findIndex(([x,y])=>Routes.gap(p,{x,y})<22*Paper.s)
    if(start>=0)selectStart('P'+start)
    const exit=d.exits.findIndex(a=>Math.abs(a.y-p.y)<14*Paper.s&&Math.abs(a.x-p.x)<110*Paper.s)
    if(exit>=0&&Routes.exits(state.spawn).includes('X'+exit))state.leaveBy='X'+exit
    if(exit!==-1||start!==-1)render()
  })
  $('play').addEventListener('click',play)
  playhead.addEventListener('input',()=>at(+playhead.value))
  $('fit').onclick=()=>zoomBy(0,true)
  $('minus').onclick=()=>zoomBy(-1)
  $('plus').onclick=()=>zoomBy(1)
  window.addEventListener('hashchange',()=>{zoom=0;render()})
  window.addEventListener('resize',()=>{if(!['art','atlas'].includes(tab)&&zoom>0)zoomBy()})
  district(state.key,true)
  render()
  document.addEventListener('district-loaded',draw)
  document.fonts.ready.then(draw)
})()
