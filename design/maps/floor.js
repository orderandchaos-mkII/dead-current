// A plate is oriented like the painting, looking into the door from A.
// North varies with the parcel. All lengths are in plan metres.
'use strict'
const Floor=(()=>{
  const memo=new Map()
  function survey(pin){
    if(!memo.has(pin.id)){
      const record=Walk.trace(pin)
      record.cone=Walk.visible(record.plans[0])
      memo.set(pin.id,record)
    }
    return memo.get(pin.id)
  }
  const colours={work:'#d3ac73',wall:'#251f2b',rack:'#775669',water:'#1e3545',drum:'#7f586c',stair:'#d2bbd4'}
  const hull='#1a1823', paper='#f5efdc', rose='#ff779f', acid='#83f4c9'
  const rect=(x,y,w,h,fill,ink,width)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${fill}" stroke="${ink}" stroke-width="${width}"/>`
  const line=(x,y,u,v,c,z)=>`<path d="M${x},${y}L${u},${v}" stroke="${c}" stroke-width="${z}"/>`
  const orient=(pin,p)=>(pin.building.angle+p.turn*90+360)%360
  const level=p=>({G:'Entry',1:'Upper',B1:'Lower'})[p.level]
  const badge=(x,y,r,label,bg=paper)=>`<g transform="translate(${x} ${y})">
    <circle r="${r}" fill="${bg}" stroke="${hull}" stroke-width="${r*.13}"/>
    <text y="${r*.39}" fill="${hull}" text-anchor="middle" font-family="Led,monospace" font-size="${r*1.22}">${label}</text></g>`
  function symbol(o,z,id){
    const [kind,x,y,w,h]=o
    const paint=colours[kind]
    if(kind==='water')return rect(x,y,w,h,`url(#void-${id})`,'#45768a',z*.9)
    if(kind==='drum'){
      const cx=x+w/2,cy=y+h/2
      return rect(x,y,w,h,'#836479',hull,z)+
        `<ellipse cx="${cx}" cy="${cy}" rx="${w*.42}" ry="${h*.42}" fill="${paint}" stroke="#f1c6ac" stroke-width="${z*.73}"/>`+
        line(cx-w*.23,cy,cx+w*.23,cy,'#ffcfae',z)
    }
    let mark=rect(x,y,w,h,paint,hull,z)
    const k=Math.min(z*2,Math.min(w,h)*.18)
    if(kind==='stair'){
      const length=Math.max(w,h)
      const steps=Math.min(14,Math.ceil(length/.38))
      for(let s=1;s<steps;s++){
        const u=x+w*s/steps,v=y+h*s/steps
        mark+=w>h?line(u,y,u,y+h,hull,z*.72):line(x,v,x+w,v,hull,z*.72)
      }
    }
    if(kind==='rack')mark+=line(x+k,y+k,x+w-k,y+h-k,'#f1c6ac',z*.53)+line(x+k,y+h-k,x+w-k,y+k,'#f1c6ac',z*.53)
    if(kind==='work')mark+=line(x+k,y+k,x+w-k,y+k,'#f5d492',z*.73)
    return mark
  }
  function graphic(pin,index=0,route,small=false){
    const data=survey(pin),p=data.plans[index],id=(small?'tiny':'large')+pin.id+p.level
    const {w,h}=p
    const z=Math.max(w/31,h/19),r=z*(small?1.15:.8)
    const wOuter=w+6.8*z,hOuter=h+6.8*z
    const grid=`<defs>
       <pattern id="grid-${id}" x="0" y="0" patternUnits="userSpaceOnUse" width="2" height="2">
        <path d="M0 2V0H2" fill="none" stroke="#b5a697" stroke-width="${.064*z}" opacity=".37"/>
       </pattern>
       <pattern id="void-${id}" x="0" y="0" patternUnits="userSpaceOnUse" width="${z}" height="${z}" patternTransform="rotate(45)">
        <rect width="${z}" height="${z}" fill="#233647"/>
        <path d="M0 0V${z}" stroke="#4d7786" stroke-width="${.34*z}"/>
       </pattern>
      </defs>`
    let art=rect(0,0,w,h,'#6b6560',hull,.74*z)+rect(0,0,w,h,`url(#grid-${id})`,paper,z*.27)
    if(index===0)art+=`<polygon points="${data.cone.join(' ')}" fill="#65edbe" opacity=".32"/>`
    art+=p.objects.map(o=>symbol(o,.105*z,id)).join('')
    const here=route?.path[index]||[]
    if(here.length){
      art+=`<polyline points="${here.join(' ')}" stroke-width="${z*.42}" fill="none" stroke="#20142a" stroke-linejoin="round"/>
        <polyline points="${here.join(' ')}" stroke-width="${z*.22}" stroke-dasharray="${z*.52} ${z*.32}" fill="none" stroke="#ff97b4" stroke-linecap="round" stroke-linejoin="round"/>`
    }
    if(index===0&&route?.xyz){
      const [px,py]=route.xyz,[x,y]=route.pt
      // Keep the feet and what the player reaches for distinct on small plans.
      const size=Math.min(.33*z,Math.hypot(px-x,py-y)*.38)
      art+=`<g class="reach-mark">
        ${line(x,y,px,py,hull,z*.25)}${line(x,y,px,py,'#ffe188',z*.11)}
        <circle cx="${x}" cy="${y}" r="${size*.86}" stroke="${paper}" stroke-width="${size*.34}" fill="${hull}"/>
        <path transform="translate(${px} ${py}) scale(${size*1.42})" d="M0 -1L1 0L0 1L-1 0Z" fill="#ffe188" stroke="#1a1823" stroke-width=".26"/>
      </g>`
    }
    const faces={N:0,E:90,S:180,W:-90}
    for(const way of data.ways.filter(q=>q.floor===index)){
      const d=p.doors[way.index], [x,y]=way.pt,t=d.width/2
      const c=route===way?rose:way.letter==='A'?acid:paper
      const [u,v]=Walk.doorPoint(p,d,-(r+z*.85))
      art+=`<g transform="translate(${x} ${y}) rotate(${faces[d.side]})">
        ${rect(-t,-.38*z,d.width,.77*z,hull,hull,.06*z)}
        ${line(-t,0,t,0,c,z*.26)}
        ${line(-t,.25*z,-t,-.31*z,c,.16*z)}
        ${line(t,.25*z,t,-.31*z,c,.16*z)}
      </g>`+badge(u,v,r,way.letter,c)
    }
    for(const link of data.links){
      const xy=link.pt
      const chosen=route===link||here.some(pt=>Math.hypot(pt[0]-xy[0],pt[1]-xy[1])<.17)
      art+=badge(...xy,r*.9,link.s+1,chosen?rose:'#e4bef7')
    }
    if(index===0){
      const [x,y]=data.start
      art+=`<path transform="translate(${x} ${y}) scale(${z})" d="M0 -1.12L.59 .48L0 .21L-.59 .48Z" stroke="${hull}" stroke-width=".18" fill="${acid}"/>`
    }
    return `<svg class="plan-fig" role="img" aria-label="${pin.name}. ${p.name}, ${w} by ${h} metres, ${level(p)} floor" viewBox="${-3.4*z} ${-3.4*z} ${wOuter} ${hOuter}">${grid}${art}</svg>`
  }
  function north(pin,p){
    return `<svg width="30" height="30" viewBox="-16 -16 32 32" role="img" aria-label="North">
      <circle r="14" fill="#15131d" stroke="#4a415a"/>
      <g transform="rotate(${-orient(pin,p)})"><path d="M0 -11L5 7L0 3L-5 7Z" fill="${paper}"/><path fill="${rose}" d="M0 -11L5 7L0 3Z"/></g></svg>`
  }

  const key=`<div class="plan-key small">
    <span style="--swatch:#88ceac">Visible from A</span>
    <span style="--swatch:#d3ac73">Low cover</span>
    <span style="--swatch:#a97a94">Tall cover</span>
    <span style="--swatch:#48748b">Void or water</span>
    <span style="--swatch:#dfbff8">Paired stairs</span>
    <span style="--swatch:#ff88a8">Walk line</span>
  </div>`
  function render(el,pin){
    const surveyData=survey(pin)
    const {plans,ways,links,pickups}=surveyData
    const [base,other]=plans
    const location=Cameras.bearing(orient(pin,base))
    const option=(id,label,way,colour='')=>`<button data-line="${id}" class="${colour}" aria-pressed="false">
      <span class="mono">${label}</span>${way}
    </button>`
    const choices=plans.map((p,i)=>`<section><div class="cap">${p.level} &nbsp; / &nbsp; ${p.name}</div>
      ${ways.filter(w=>w.floor===i).map(w=>option(w.letter,w.letter,w.label,w.letter==='A'?'origin':'')).join('')}
      ${i?'':links.map(k=>option(k.s+1,k.s+1,other.name,'stair')).join('')}</section>`).join('')
    const searches=pickups.map((q,i)=>{
      const id=q.item||(q.kind==='Relic'?pin.location.relic:Plan.rare[pin.location.family])
      return `<button data-line="find-${i}" aria-pressed="false" class="fixture">
        <b>${q.label}</b><small class="mono">${Math.round(q.xyz[2]*100)} cm</small>
        <small>${q.kind} &nbsp; / &nbsp; ${Report.items[id].name}</small>
      </button>`
    }).join('')
    el.innerHTML=`<div class="split plan-title">
        <h2>${pin.name} <span>/ ${pin.room}</span></h2>
        <span class="cap">${pin.id} &nbsp;·&nbsp; Facing ${location} &nbsp;·&nbsp; Grid 2 m &nbsp; / &nbsp; <a href="sheets.html?district=${pin.id[0]}&side=plans">All floor plans ↗</a></span>
      </div>
      <div class="plan-layout ${other?'paired':''}">
        ${plans.map((p,i)=>`<figure class="panel">
          <div class="split"><span class="mono"><b class="mint">${p.level} &nbsp; ${p.name}</b> &nbsp; ${p.w} × ${p.h} m</span>${north(pin,p)}</div>
          <div class="plan-drawing" data-drawing="${i}"></div></figure>`).join('')}
        <div class="plan-list">
          <div class="group" aria-label="Trace from entrance A">
            <button data-trace="ways" aria-pressed="true">Exits</button>
            <button data-trace="find" aria-pressed="false">Search spots</button>
          </div>
          <div data-finding="ways">${choices}
            <p class="small">${other?'Match the stair numbers across floors. ':''}Choose A to clear the line.</p>
          </div>
          <div data-finding="find" hidden>
            <section><div class="cap">G &nbsp; / &nbsp; Possible finds</div>${searches}</section>
            <p class="small">Walk from A to the white circle. The diamond marks the support. Heights are measured from the floor.</p>
          </div>
        </div>
      </div>
      ${key}`
    function draw(label){
      const route=label.startsWith('find-')?pickups[Number(label.slice(5))]:
        ways.find(w=>w.letter===label)??links.find(k=>k.s+1===Number(label))
      el.querySelectorAll('[data-drawing]').forEach(e=>{
        e.innerHTML=graphic(pin,Number(e.dataset.drawing),label==='A'?null:route)
      })
      el.querySelectorAll('[data-line]').forEach(e=>e.setAttribute('aria-pressed',e.dataset.line===label))
    }
    el.onclick=event=>{
      const trace=event.target.closest('[data-trace]')?.dataset.trace
      if(trace){
        el.querySelectorAll('[data-trace]').forEach(e=>e.setAttribute('aria-pressed',e.dataset.trace===trace))
        el.querySelectorAll('[data-finding]').forEach(e=>e.hidden=e.dataset.finding!==trace)
        draw(trace==='find'?'find-0':ways.at(-1).letter)
      }
      const button=event.target.closest('[data-line]')
      if(button)draw(button.dataset.line)
    }
    draw(ways.at(-1).letter)
  }
  return {render,survey,graphic,key,north,orient}
})()
