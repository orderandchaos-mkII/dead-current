'use strict'
;(()=>{
  const request=new URLSearchParams(location.search)
  const key=request.get('district')==='S'?'S':'K'
  const book=Survey.results[key],g=Routes.map(book.d),d=g.d
  const panes={street:'Street approaches',inside:'Through the door',plans:'Floor plans'}
  const side=Object.hasOwn(panes,request.get('side'))?request.get('side'):'street'
  const inside=side==='inside',plans=side==='plans',district=key==='S'?'02':'01'
  const pins=Frames.nodes(g,book)
  const $=id=>document.getElementById(id)
  const link=(q,look=false)=>`index.html?district=${key}&pin=${q.id}${look?'&look=in':''}#atlas`
  const tag=key==='K'?'Kestrel / freight canal':'Silt Marsh / drowned valley'
  const plate=String(Object.keys(panes).indexOf(side)+1)
  const colour=inside?'#ff8ca6':'#94fbd0'
  document.title=d.name+' · '+panes[side]+' · Dead Current'
  $('back').href=`index.html?district=${key}${inside?'&look=in':''}#atlas`
  for(const a of document.querySelectorAll('[data-side]')){
    a.href=`?district=${key}&side=${a.dataset.side}`
    if(a.dataset.side===side)a.setAttribute('aria-current','page')
  }
  const swap=key==='K'?'S':'K'
  $('swap').href=`?district=${swap}&side=${side}`
  $('swap').textContent=Survey.results[swap].d.name+' ↗'
  const banner=`<header class="split">
    <div><div class="cap red">${district} &nbsp;/&nbsp; ${d.terrain}</div><h1>${d.name} <span> / ${panes[side]}</span></h1></div>
    <div class="line imprint"><img src="../../docs/media/mark.svg" alt=""><img src="../../docs/media/wordmark.svg" alt="Dead Current"><b class="mono">FIELD STUDIES <br>${key} &nbsp;/&nbsp; 0${plate}</b></div>
  </header>`
  const bottom=`<footer class="split"><b class="cap">${tag} &nbsp; / &nbsp; Design study</b><span class="cap">${plans?'Dimensions in metres &nbsp; · &nbsp; Each section uses its own scale':'760 × 418 m &nbsp; · &nbsp; North up &nbsp; · &nbsp; 1.64 m eye'}</span></footer>`
  const seq=key==='K'?[0,3,5,7,9,8,1,2,4,6,10,11]:[0,3,4,5,7,9,2,1,6,10,8,11]
  const eye=q=>inside?q.inRoom:q
  const picture=q=>{
    const a=inside?Frames.point(q):q
    return `<a class="stop" href="${link(q,inside)}">
      ${Frames.artwork(q,inside)}
      <div class="title"><span class="mono stamp">${q.id}</span><b>${Frames.name(q,inside)}</b></div>
      <div class="split mono"><span>${inside?q.name:q.position}</span><span>${Cameras.bearing(a.direction)}</span></div>
    </a>`
  }
  const cards=start=>`<div class="row">${seq.slice(start,start+6).map(i=>picture(pins[i])).join('')}</div>`
  function marker(q){
    const a=eye(q),r=inside?24:Math.max(42,Math.min(Routes.gap(q,q.target)+6,91))
    const u=Math.sin(Cameras.fov*Math.PI/360)*r,v=Math.cos(Cameras.fov*Math.PI/360)*r
    const b=q.building
    return `<g>
      <rect transform="translate(${b.x} ${b.y}) rotate(${b.angle})" width="${b.w+3}" height="${b.h+3}" x="${-b.w/2-1.5}" y="${-b.h/2-1.5}" fill="#ff65955e" stroke="#ffe4e5" stroke-width="1.4"/>
      <g transform="translate(${a.x} ${a.y}) rotate(${a.direction})">
      <path d="M0 0L${-u} ${-v}A${r} ${r} 0 0 1 ${u} ${-v}Z" fill="url(#cone)" stroke="${colour}" stroke-width=".85"/>
      <path d="M0 0V${-r}" stroke="#fffbf0" stroke-width="1" stroke-dasharray="4 3"/>
      <path d="M0 -22L4 -13L0 -15L-4 -13Z" fill="${colour}" stroke="#151221" stroke-width=".7"/></g></g>`
  }
  function label(q){
    const {x,y,direction}=eye(q)
    const pointUp=direction>90&&direction<270
    const high=inside&&key==='S'&&q.i===4?true:pointUp
    const vertical=(!inside&&q.id==='K03')? -21 : (y>452||high&&y>63?-27:28)
    const name=q.name,size=name.length*2.85+9
    let h=Math.max(size+4-x,Math.min(996-x-size,0))
    if(key==='S'&&q.i===2&&inside)h=25
    if(!inside&&q.id==='K03')h=-58
    if(!inside&&q.id==='K02')h=9
    if(!inside&&q.id==='K07')h=-11
    if(!inside&&q.id==='S06')h=-49
    if(!inside&&q.id==='S05')h=36
    return `<a href="${link(q,inside)}" class="spot" transform="translate(${x} ${y})">
      <circle r="12" fill="${colour}" stroke="#151221" stroke-width="1.55"/>
      <text y="3.86" font-family="Led,monospace" font-size="11.2" text-anchor="middle" fill="#151221">${q.id.slice(1)}</text>
      <g transform="translate(${h} ${vertical})">
        <rect x="${-size}" y="-9" height="18" width="${size*2}" fill="#100e19e3"/>
        <text y="3.5" font-size="10" font-weight="bold" font-family="Space,sans-serif" text-anchor="middle" fill="#fff1da">${name}</text>
      </g></a>`
  }
  function districtMap(){
    return `<div id="base">
      <canvas id="plan" width="4000" height="2200"></canvas>
      <svg viewBox="0 0 1000 550" aria-label="District plan and viewing directions">
        <defs><linearGradient id="cone" x1="0" x2="0" y1="1" y2="0"><stop stop-color="${colour}" stop-opacity=".82"/><stop offset="1" stop-color="${colour}" stop-opacity=".08"/></linearGradient></defs>
        ${pins.map(Paper.pin).map(marker).join('')}${pins.map(Paper.pin).map(label).join('')}
      </svg></div>`
  }
  function room(q){
    const info=Floor.survey(q)
    return `<a class="rooms" href="${link(q,true)}">
      <div class="title"><span class="mono stamp">${q.id}</span> <b>${q.name}</b><span class="mono">${info.plans[0].w} × ${info.plans[0].h} m</span>${Floor.north(q,info.plans[0])}</div>
      <div class="room-row">${info.plans.map((p,i)=>`<div><span class="mono">${p.level} &nbsp;/&nbsp; ${p.name}</span>
        ${Floor.graphic(q,i,info.ways.at(-1),true)}</div>`).join('')}</div>
      <div class="letters">${info.ways.map(w=>`<span><b class="mono">${w.letter}</b>&nbsp; ${w.label}</span>`).join('')}</div></a>`
  }
  function gallery(){
    return `<div class="split info"><span class="cap">${inside?'Interior camera · Entry A':'Approach camera · Street level'} &nbsp; / &nbsp; 90° field of view</span>
      <span class="cap">■ Building &nbsp; &nbsp; ◉ Position &nbsp; &nbsp; ◢ Bearing</span></div>
      ${cards(0)}${districtMap()}${cards(6)}`
  }
  const interiors=()=>`<div class="split info">${Floor.key}<span class="cap">Stand at A &nbsp; / &nbsp; Follow matching stair numbers</span></div>
     <div class="rooms-grid">${pins.map(room).join('')}</div>`
  const sheet=$('sheet')
  sheet.dataset.side=side
  sheet.innerHTML=banner+(plans?interiors():gallery())+bottom
  document.fonts.ready.then(()=>{if(!plans)Ground.draw($('plan'),g,book)})
  let fit=true
  function zoom(){
    const wide=window.innerWidth
    sheet.style.zoom=fit?Math.min(1,wide/1800):1
    $('zoom-sheet').textContent=fit?'Enlarge':'Fit'
  }
  $('zoom-sheet').onclick=()=>{fit=!fit;zoom()}
  window.addEventListener('resize',zoom)
  zoom()
})()
