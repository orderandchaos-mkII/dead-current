// A pin always selects a surveyed viewpoint. No interpolated or invented
// camera images between pins. Keep the current district in copied links.
'use strict'
const Atlas=(()=>{
  const $=id=>document.getElementById(id)
  const root=document.getElementById('wide')
  const query=new URLSearchParams(location.search)
  let memory={},active=null
  const numbers=n=>String(n).padStart(2,'0')
  const current=k=>memory[k]??={i:k==='K'?6:5,inside:false,pictures:true}
  const {name,artwork,nodes,point}=Frames
  // Keep the photos on the trailing side of each cone. The sightline
  // starts on the street even where a paper tag falls over another lot.
  const offsets={
    K:[[87,9],[-80,-18],[90,-5],[-80,-46],[-87,-18],[89,-27],[-19,81],[-78,-35],[-92,-7],[15,86],[22,-86],[51,-82]],
    S:[[68,-62],[-80,2],[89,-14],[-24,70],[-80,-26],[-24,82],[23,86],[88,-6],[-48,-78],[-80,14],[80,-22],[-80,6]]
  }
  function cone(p,inside,walk){
    const eye=inside?p.inRoom:p
    const {x,y,direction}=eye
    const radius=inside?32:Math.max(62,Math.min(126,Routes.gap(p,p.target)+10))
    const w=radius*Math.sin(Cameras.fov*Math.PI/360),h=radius*Math.cos(Cameras.fov*Math.PI/360)
    const b=p.building
    const route=inside?`<polyline points="${walk.join(' ')} ${x},${y}" fill="none" stroke="#171322" stroke-width="4.5"/>
      <polyline points="${walk.join(' ')} ${x},${y}" fill="none" stroke="#fff0cd" stroke-width="2.1" stroke-dasharray="4 3"/>`:''
    return `<defs><linearGradient id="field-cone" x1="0" x2="0" y1="1" y2="0"><stop stop-color="#a6ffd3" stop-opacity=".87"/><stop offset="1" stop-color="#a6ffd3" stop-opacity=".08"/></linearGradient></defs>
      ${route}<g transform="translate(${x} ${y}) rotate(${direction})">
      <path d="M0 0L${-w} ${-h}A${radius} ${radius} 0 0 1 ${w} ${-h}Z" fill="url(#field-cone)" stroke="#7cffc9" stroke-width="1.3"/>
      <path d="M0 0V${-radius}" stroke="#d3ffea" stroke-width="1.1" stroke-dasharray="4 3"/></g>
      <rect transform="translate(${b.x} ${b.y}) rotate(${b.angle})" x="${-b.w*.5-2}" y="${-b.h*.5-2}" width="${b.w+4}" height="${b.h+4}" fill="#ff669a60" stroke="#fff9d6" stroke-width="1.8"/>
      ${inside?`<circle cx="${x}" cy="${y}" r="4" fill="#9effd3" stroke="#160f21" stroke-width="2"/>`:''}`
  }
  function scene(g,b){
    const d=g.d,k=d.key,m=current(k),pins=nodes(g,b)
    if(!memory.first){
      const q=pins.find(p=>p.id===query.get('pin'))
      if(q)m.i=q.i
      m.inside=query.get('look')==='in'
      memory.first=true
    }
    active={m,pins,g,b}
    const align=offsets[k]
    const paper=pins.map(Paper.pin)
    const gallery=paper.map(p=>{
      const [u,v]=align[p.i]
      return `<button data-pick="${p.i}" class="atlas-tag" style="left:${(p.x+u)*.1}%;top:${(p.y+v)/5.5}%" aria-label="View ${p.name}">${artwork(p,m.inside)}<span>${p.name}</span></button>`
    }).join('')
    const leader=paper.map((p,i)=>`<path data-lead="${i}" d="M${p.x} ${p.y}l${align[i].join(' ')}" stroke="#f5dfb2" stroke-width="1.3"/>`).join('')
    const buttons=paper.map(p=>`<button data-pick="${p.i}" aria-label="${p.id} · ${p.name}" class="pin" style="left:${p.x*.1}%;top:${p.y/5.5}%;--heading:${p.direction}deg"><b>${numbers(p.i+1)}</b><span>${p.name}</span></button>`).join('')
    root.innerHTML=`<div id="atlas">
      <div class="atlas-map panel">
        <div class="split atlas-toolbar"><span class="cap"><b class="mint">12 pins</b> / Select or drag to a view</span>
        <div class="line"><a class="cap mint" href="field.html#map?district=${k}">Field atlas ↗</a><a class="cap mint" id="whole" href="sheets.html?district=${k}">Overview ↗</a><button id="photos">Art pins</button></div></div>
        <div id="ground">
          <canvas width="3000" height="1650" id="town" aria-label="${d.name}. North at top. Every numbered pin is a street view."></canvas>
          <svg viewBox="0 0 1000 550" aria-hidden="true" class="over-base" id="cone"></svg>
          <svg viewBox="0 0 1000 550" aria-hidden="true" class="over-base" id="leads">${leader}</svg>
          ${gallery}${buttons}<span id="drop" hidden></span>
        </div>
        <div class="atlas-key"><span><i>◉</i> Standing position</span><span><i>◢</i> View</span><span><i>▣</i> Room</span><span><i>┄</i> Footpath</span><span><i>━</i> Road</span></div>
      </div>
      <section id="pin-view" class="panel">
        <div class="atlas-toolbar split">
          <div class="group"><button data-look="street">Street</button><button data-look="inside">Inside</button></div>
          <div class="group step"><button data-step="-1" aria-label="Previous pin">←</button><button data-step="1" aria-label="Next pin">→</button></div>
        </div>
        <button id="enlarge" aria-label="Enlarge artwork"></button>
        <div class="look-copy" id="pin-copy" aria-live="polite"></div>
      </section>
    </div>
    <section id="local-plan"></section>
    <section id="strips"><div class="split"><div class="cap">${d.name} / Camera roll</div><a href="../../art/districts/${k==='K'?'kestrel':'silt-marsh'}-overview.png">Original aerial painting ↗</a></div>
      <div id="strip-grid"></div>
    </section>
    <dialog id="cinema" aria-label="Large concept art">
      <div class="split controls"><div class="mono" id="cinema-name"></div><button data-close-view="true" aria-label="Close large artwork">Close ×</button></div>
      <div id="cinema-frame"></div>
      <div class="split controls"><button data-step="-1" aria-label="Previous pin">←</button><div class="group"><button data-look="street">Street</button><button data-look="inside">Inside</button></div><button data-step="1" aria-label="Next pin">→</button></div>
    </dialog>`
    Ground.draw($('town'),g,b)
    document.fonts.ready.then(()=>{if($('town')&&g===active.g)Ground.draw($('town'),g,b)})
    drag($('ground'),paper)
    refresh()
  }
  function refresh(){
    const {m,pins,g,b}=active,p=pins[m.i]
    const inside=m.inside,cam=inside?point(p):p
    $('cone').innerHTML=cone(Paper.pin(p),inside,Paper.path(b.access.arrivals[p.id].path))
    $('whole').href='sheets.html?district='+g.d.key+'&side='+(inside?'inside':'street')
    $('photos').setAttribute('aria-pressed',m.pictures)
    $('ground').classList.toggle('photographic',m.pictures)
    const frame=artwork(p,inside)
    $('enlarge').innerHTML=frame+'<i>⤢</i>'
    const aim=p.site
    const link=aim&&g.nodes[aim].type==='place'?`<button data-room="${aim}" class="inline">Plan a run ↗</button>`:''
    $('pin-copy').innerHTML=`<div class="split"><span class="cap mint">${p.id} &nbsp;/&nbsp; ${inside?p.name:p.position}</span><span class="mono">${Cameras.bearing(cam.direction)}</span></div>
      <h2>${name(p,inside)}</h2>
      <a class="cap mint" href="field.html#map?district=${g.d.key}&pin=${p.id}-${inside?'inside':'street'}">View in game ↗</a>
      <p>${inside?p.insideSignal:p.signal}</p><p>${inside?p.insideDecision:p.decision}</p>
      <div class="split"><span class="cap">${Math.round(cam.x-b.field.bounds[0])} E &nbsp; ${Math.round(cam.y-b.field.bounds[1])} S &nbsp;·&nbsp; ${inside?p.entry:Cameras.height+' m eye'}</span>${link}</div>`
    if($('local-plan').dataset.pin!==p.id){
      Floor.render($('local-plan'),p)
      $('local-plan').dataset.pin=p.id
    }
    if($('cinema').open){
      $('cinema-name').textContent=p.id+' / '+name(p,inside)
      $('cinema-frame').innerHTML=frame
    }
    if($('strip-grid').dataset.side!==String(inside)){
      $('strip-grid').innerHTML=pins.map(q=>`<button data-pick="${q.i}" class="still">${artwork(q,inside)}<span><b>${q.id}</b> ${name(q,inside)}</span></button>`).join('')
      $('strip-grid').dataset.side=inside
      for(const tag of root.querySelectorAll('.atlas-tag')){
        const q=pins[+tag.dataset.pick]
        tag.innerHTML=artwork(q,inside)+'<span>'+q.name+'</span>'
        tag.setAttribute('aria-label','View '+name(q,inside))
      }
    }
    for(const btn of root.querySelectorAll('[data-pick]'))btn.setAttribute('aria-pressed',+btn.dataset.pick===p.i)
    for(const btn of root.querySelectorAll('[data-look]'))btn.setAttribute('aria-pressed',inside===(btn.dataset.look==='inside'))
    for(const lead of root.querySelectorAll('[data-lead]'))lead.setAttribute('stroke',+lead.dataset.lead===p.i?'#97ffd1':'#f5dfb2')
    const url=new URL(location.href)
    url.searchParams.set('district',g.d.key)
    url.searchParams.set('pin',p.id)
    if(inside)url.searchParams.set('look','in')
    else url.searchParams.delete('look')
    url.searchParams.delete('room')
    url.searchParams.delete('job')
    if(url.href!==location.href)history.replaceState(null,'',url)
  }
  function advance(delta){
    active.m.i=(active.m.i+delta+active.pins.length)%active.pins.length
    refresh()
  }
  function drag(el,pins){
    let start,closest
    const move=e=>{
      if(!start)return
      const r=el.getBoundingClientRect()
      const x=e.clientX-r.left,y=e.clientY-r.top
      if(Math.hypot(e.clientX-start.x,e.clientY-start.y)>5)start.moved=true
      if(!start.moved)return
      const mark=$('drop')
      mark.style.left=x+'px';mark.style.top=y+'px';mark.hidden=false
      const pt={x:x*1000/r.width,y:y*550/r.height}
      closest=pins.reduce((a,b)=>Routes.gap(a,pt)<Routes.gap(b,pt)?a:b)
      for(const btn of el.querySelectorAll('.pin'))btn.classList.toggle('nearest',+btn.dataset.pick===closest.i)
    }
    function finish(e){
      if(!start)return
      const {x,y,moved,btn}=start
      start=null
      $('drop').hidden=true
      el.querySelector('.nearest')?.classList.remove('nearest')
      if(e.type==='pointercancel')return
      if(moved||!btn){
        const r=el.getBoundingClientRect()
        const pt={x:(x-r.left)*1000/r.width,y:(y-r.top)*550/r.height}
        if(!moved)closest=pins.reduce((a,b)=>Routes.gap(a,pt)<Routes.gap(b,pt)?a:b)
        active.m.i=closest.i
        refresh()
      }else{
        active.m.i=+btn.dataset.pick;refresh()
      }
    }
    el.onpointerdown=e=>{
      if(e.button!==0||!e.isPrimary)return
      start={x:e.clientX,y:e.clientY,btn:e.target.closest('[data-pick]')}
      el.setPointerCapture(e.pointerId)
    }
    el.onpointermove=move
    el.onpointerup=el.onpointercancel=finish
  }
  root.addEventListener('click',e=>{
    if(!$('atlas'))return
    const b=e.target.closest('button')
    if(!b)return
    const row=b.dataset
    if(row.pick!==undefined){
      active.m.i=+row.pick;refresh()
      if(b.classList.contains('still'))$('atlas').scrollIntoView({block:'start'})
    }else if(row.look){active.m.inside=row.look==='inside';refresh()}
    else if(row.step)advance(+row.step)
    else if(b.id==='enlarge'){$('cinema').showModal();refresh()}
    else if(row.closeView)$('cinema').close()
    else if(b.id==='photos'){active.m.pictures=!active.m.pictures;refresh()}
  })
  document.addEventListener('keydown',e=>{
    if(!$('atlas')||e.ctrlKey||e.metaKey||e.altKey)return
    if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
      e.preventDefault();advance(e.key==='ArrowLeft'?-1:1)
    }
  })
  return {scene,nodes,point,artwork,cone}
})()
