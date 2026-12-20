'use strict'
Field.topology=function(params){
  const {$,$$,stage,icon,pad,clamp,store}=Field
  const {libraries,assets}=Field.topologyIndex
  const {load,draw,columns,painter}=Field.topologyRenderer
  const renderer=painter()
  const format=new Intl.NumberFormat('en-GB').format
  const text=s=>s.replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;')
  const slug=s=>s.toLowerCase().replaceAll(' ','-')
  const normal=s=>s.toLowerCase().replace(/[^a-z0-9]+/g,' ').trim()
  const entries=assets.map((asset,index)=>({...asset,index,
    label:[asset.title,asset.variant].filter(Boolean).join(' · '),
    search:normal([asset.id,asset.name,asset.title,asset.variant,asset.library].join(' '))}))
  const byId=new Map(entries.map(a=>[a.id,a]))
  const labels=['Surface','Before','After']
  const colours=['surface','before','after']
  const views=new Map()
  const controller=new AbortController()
  const listen=(element,type,fn)=>element.addEventListener(type,fn,{signal:controller.signal})
  const fields=['inputFaces','faces','quads']
  const measures=['Input faces','Editable faces','Quads']
  const orders={
    featured:['Featured',null],
    name:['Name A–Z',(a,b)=>a.label.localeCompare(b.label,'en',{numeric:true})],
    largest:['Most input faces',(a,b)=>b.inputFaces-a.inputFaces],
    fewer:['Most faces removed',(a,b)=>(b.inputFaces-b.faces)-(a.inputFaces-a.faces)]
  }
  let library=libraries.find(l=>slug(l)===params.get('library'))||''
  let query=(params.get('q')||'').slice(0,96)
  let sort=Object.hasOwn(orders,params.get('sort'))?params.get('sort'):'featured'
  let mode=Object.hasOwn(columns,params.get('view'))?params.get('view'):'all'
  let selected=byId.get(params.get('id')),filtered=[],pushed=false
  let drag=null,active=true,frame=0
  const paramsForList=()=>({library:slug(library),q:query,sort:sort==='featured'?null:sort})
  const fresh=item=>({view:[...item.view],zoom:1,x:0,y:0})
  function state(item){
    if(!views.has(item))views.set(item,fresh(item))
    return views.get(item)
  }

  function saveView(){
    const data=paramsForList()
    if(selected){
      const {view,zoom,x,y}=state(selected)
      data.id=selected.id
      if(mode!=='all')data.view=mode
      if(view[0]!==selected.view[0]||view[1]!==selected.view[1])
        data.angle=view.slice(0,2).map(v=>Math.round(v*10)/10).join(',')
      if(zoom!==1)data.zoom=+zoom.toFixed(3)
      if(x||y)data.pan=[x,y].map(v=>+v.toFixed(3)).join(',')
    }
    store(data)
  }
  if(selected){
    const s=state(selected)
    const read=(key,apply)=>{
      if(!params.has(key))return
      const numbers=params.get(key).split(',').map(Number)
      if(numbers.length===2&&numbers.every(Number.isFinite))apply(...numbers)
    }
    read('angle',(a,b)=>{s.view[0]=a%360;s.view[1]=clamp(b,-89,89)})
    if(Number.isFinite(Number(params.get('zoom'))))s.zoom=clamp(Number(params.get('zoom')),1,5)
    if(s.zoom>1)read('pan',(x,y)=>{s.x=x;s.y=y;constrain(s)})
  }

  // The catalogue can be searched before any geometry arrives. Only retain
  // full-resolution canvases around the visible part of the scroll area.
  const visible=new Set(),pending=new Set()
  const itemOf=canvas=>entries[Number(canvas.dataset.mesh)]
  const resize=new ResizeObserver(records=>{
    for(const {target} of records)if(visible.has(target))schedule(target)
  })
  let observer
  function watchViewport(root){
    observer=new IntersectionObserver(onVisibility,{root,rootMargin:'310px 0px'})
    for(const canvas of $$('canvas',root))observer.observe(canvas)
  }
  function onVisibility(records){
    for(const {target,isIntersecting} of records){
      if(!target.isConnected)continue
      if(isIntersecting){
        visible.add(target)
        resize.observe(target)
        schedule(target)
      }else if(visible.has(target))release(target)
    }
  }
  function release(canvas){
    visible.delete(canvas)
    pending.delete(canvas)
    resize.unobserve(canvas)
    renderer.cancel(canvas)
    canvas.parentElement.setAttribute('aria-busy','true')
    canvas.nextElementSibling.hidden=true
    canvas.width=canvas.height=1
    delete canvas.dataset.ready
    delete canvas.mesh
  }
  function releaseAll(){
    observer?.disconnect()
    resize.disconnect()
    for(const canvas of visible)release(canvas)
    pending.clear()
    drag=null
  }
  function schedule(canvas){
    if(!active||!visible.has(canvas))return
    if(!canvas.mesh){
      if(canvas.loading)return
      canvas.loading=true
      const item=itemOf(canvas)
      load(item.index).then(mesh=>{
        canvas.loading=false
        if(!visible.has(canvas))return
        canvas.mesh=mesh
        schedule(canvas)
      }).catch(()=>{
        canvas.loading=false
        if(!visible.has(canvas))return
        const retry=canvas.nextElementSibling
        retry.hidden=false
        retry.onclick=()=>{retry.hidden=true;schedule(canvas)}
      })
      return
    }
    pending.add(canvas)
    if(!frame)frame=requestAnimationFrame(paint)
  }
  function paint(){
    frame=0
    if(!active||!pending.size)return
    const canvas=drag&&pending.has(drag.canvas)?drag.canvas:pending.values().next().value
    pending.delete(canvas)
    const s=state(itemOf(canvas)),moving=drag?.canvas===canvas&&drag.moved
    delete canvas.dataset.ready
    renderer.update(canvas,canvas.mesh,selected?s:{view:s.view},selected?mode:'all',moving,
      ()=>{canvas.dataset.ready='true'})
    canvas.parentElement.setAttribute('aria-busy','false')
    if(selected)$('[data-do=save]',stage).disabled=false
    if(pending.size)frame=requestAnimationFrame(paint)
  }

  const button=(action,code,label)=>`<button type="button" class="square" data-do="${action}"
    aria-label="${label}" title="${label}">${icon(code)}</button>`
  const canvasFor=item=>`<div class="mesh-picture" aria-busy="true">
    <canvas width="1" height="1" tabindex="0" data-mesh="${item.index}"
      aria-label="${text(item.label)}. Drag or press arrow keys to rotate. R resets the view.${selected?'':' Enter opens the comparison.'}"></canvas>
    <button class="mesh-retry" hidden>Couldn’t load mesh · Retry</button></div>`
  const kicker=(item,i)=>`<div class="mesh-kicker">${pad(i+1)} <i>/</i> ${item.library}</div>`
  const nameOf=item=>`<strong>${text(item.title)}</strong>${item.variant?`<small>${text(item.variant)}</small>`:''}`
  function row(item,i){
    return `<article class="mesh-row" data-id="${item.id}">
      <div class="mesh-info">
        ${kicker(item,i)}
        <h2><button data-open="${item.index}" aria-label="Inspect ${text(item.label)}">
          <span>${nameOf(item)}</span>${icon('expand')}</button></h2>
        <dl>${fields.map((key,k)=>`<div><dt>${measures[k]}</dt><dd>${format(item[key])}</dd></div>`).join('')}</dl>
      </div>
      ${canvasFor(item)}
    </article>`
  }

  function filter(){
    const tokens=normal(query).split(' ')
    filtered=entries.filter(a=>(!library||a.library===library)&&tokens.every(q=>a.search.includes(q)))
    const compare=orders[sort][1]
    if(compare)filtered.sort(compare)
  }
  function results(at){
    releaseAll()
    filter()
    const root=$('#mesh-list')
    const total=key=>format(filtered.reduce((n,a)=>n+a[key],0))
    $('#mesh-total').textContent=format(filtered.length)
    $('#mesh-vertices').textContent=total('vertices')
    $('#mesh-quads').textContent=total('quads')
    $('#mesh-count').textContent=filtered.length+' of '+entries.length
    $('#mesh-clear').hidden=!query
    $('#mesh-empty').hidden=!!filtered.length
    $('#mesh-guide').hidden=!filtered.length
    root.innerHTML=filtered.map(row).join('')
    const focus=at&&byId.get(at)
    const match=focus&&root.querySelector('[data-id="'+focus.id+'"]')
    const list=$('.mesh-scroll')
    if(match&&focus!==filtered[0]){
      list.scrollTop=Math.max(0,match.offsetTop-$('.mesh-tools').offsetHeight)
    }else list.scrollTop=0
    if(match)$('h2 button',match).focus({preventScroll:true})
    watchViewport(list)
    saveView()
  }

  function catalogue(at){
    selected=null
    document.title='Editable topology — Dead Current'
    stage.innerHTML=`<section class="topology mesh-scroll" aria-label="Model comparisons">
      <div class="mesh-page">
        <div class="mesh-head">
          <div><div class="mesh-kicker mast-label"><i></i> Dead Current <b>/</b> Model library</div>
            <h1>Editable topology</h1></div>
          <dl class="mesh-totals">${['Meshes','Vertices','Quads'].map((v,i)=>`<div>
            <dt>${v}</dt><dd id="mesh-${['total','vertices','quads'][i]}"></dd></div>`).join('')}</dl>
        </div>
        <div class="mesh-tools">
          <div class="mesh-controls">
            <div class="lookup">${icon('search')}<input type="search" id="mesh-search" maxlength="96"
              aria-label="Search meshes" placeholder="Search meshes…" autocomplete="off">
              <button id="mesh-clear" aria-label="Clear search">${icon('x')}</button>
            </div>
            <label class="mesh-select">${icon('layers')}<select id="mesh-library" aria-label="Library">
              <option value="">All libraries</option>${libraries.map(name=>`<option>${name}</option>`).join('')}
            </select>${icon('down')}</label>
            <label class="mesh-select">${icon('lines')}<select id="mesh-sort" aria-label="Sort by">
              ${Object.entries(orders).map(([value,[label]])=>`<option value="${value}">${label}</option>`).join('')}
            </select>${icon('down')}</label>
            <span class="mesh-help">${icon('repeat')} Drag to rotate <i></i> Click to inspect</span>
          </div>
          <div class="mesh-legend">
            <div><span role="status" id="mesh-count"></span><button id="mesh-top" hidden>Top ↑</button></div>
            <span>Surface</span><span class="before">Before<b> · Input faces</b></span><span class="after">After<b> · Rebuilt faces</b></span>
          </div>
        </div>
        <div id="mesh-list"></div>
        <div id="mesh-empty" hidden><h2>No matching meshes</h2>
          <p>Try a different name or library.</p><button>Show all meshes</button></div>
        <footer id="mesh-guide"><p>Each row shows one pose. The wires follow the original and rebuilt face boundaries. The game renders triangles.</p>
        <span>Blender &nbsp; / &nbsp; 5.3.1</span></footer>
      </div>
    </section>`
    const search=$('#mesh-search'),group=$('#mesh-library'),order=$('#mesh-sort')
    search.value=query
    group.value=library
    order.value=sort
    search.oninput=()=>{query=search.value;results()}
    group.onchange=()=>{library=group.value;results()}
    order.onchange=()=>{sort=order.value;results()}
    $('#mesh-clear').onclick=()=>{query=search.value='';results();search.focus()}
    $('#mesh-empty button').onclick=()=>{library=group.value=query=search.value='';results();search.focus()}
    const list=$('.mesh-scroll'),top=$('#mesh-top')
    top.onclick=()=>{list.scrollTop=0;search.focus({preventScroll:true})}
    list.onscroll=()=>{top.hidden=list.scrollTop<130}
    results(at)
  }

  function openItem(item){
    // Keep the filtered scroll position reachable with the browser Back key.
    store({...paramsForList(),at:item.id})
    history.pushState(null,'',location.href)
    pushed=true
    mode='all'
    detail(item)
  }
  function back(){
    if(pushed)history.back()
    else catalogue(selected.id)
  }
  function detail(item,focus=true){
    releaseAll()
    selected=item
    const i=filtered.indexOf(item)
    document.title=item.label+' · Topology — Dead Current'
    const stat=(name,before,after)=>`<div><dt>${name}</dt><dd>
      <span class="before">${format(before)}</span>${icon('arrow')}<span class="after">${format(after)}</span></dd></div>`
    stage.innerHTML=`<section class="topology mesh-focus" aria-label="Inspect mesh">
      <div class="mesh-page">
        <div class="mesh-actions">
          <button data-do="back">${icon('prev')} <span>Library</span></button>
          <div>${button('prev','prev','Previous mesh')}
            <span>${i+1} / ${filtered.length}</span>${button('next','next','Next mesh')}</div>
          <button data-do="save" disabled>${icon('download')} <span>Save PNG</span></button>
        </div>
        <div class="mesh-head">
          <div>${kicker(item,i)}<h1>${nameOf(item)}</h1></div>
          <dl class="mesh-totals">${stat('Vertices',item.inputVertices,item.vertices)}
            ${stat('Faces',item.inputFaces,item.faces)}${stat('Quads',item.inputQuads,item.quads)}</dl>
        </div>
        <div class="mesh-legend"></div>
        ${canvasFor(item)}
        <div class="mesh-orbit">
          <div class="tabs" aria-label="Comparison views">
            ${Object.keys(columns).map((key,k)=>`<button data-mode="${key}">${['All','Compare',...labels][k]}</button>`).join('')}
          </div>
          <div class="actions">
            ${button('left','prev','Turn left')}${button('right','next','Turn right')}<i></i>
            ${button('out','minus','Zoom out')}<output></output>${button('in','plus','Zoom in')}<i></i>
            ${button('reset','undo','Reset view')}
          </div>
        </div>
        <footer><p></p><span>${format(item.faces+item.quads)} render triangles</span></footer>
      </div>
    </section>`
    $('[data-do=prev]').disabled=i===0
    $('[data-do=next]').disabled=i===filtered.length-1
    const canvas=$('canvas',stage)
    watchViewport($('.mesh-focus'))
    if(focus)canvas.focus({preventScroll:true})
    setMode(mode)
  }
  function setMode(value){
    mode=value
    const [first,total]=columns[mode]
    $('.mesh-focus .mesh-legend').innerHTML=labels.slice(first,first+total)
      .map((label,i)=>`<span class="${colours[first+i]}">${label}</span>`).join('')
    for(const button of $$('[data-mode]'))button.setAttribute('aria-pressed',button.dataset.mode===mode)
    updateDetail()
    schedule($('canvas',stage))
  }
  function updateDetail(){
    const s=state(selected)
    $('[data-do=out]').disabled=s.zoom<=1
    $('[data-do=in]').disabled=s.zoom>=5
    $('.mesh-orbit output').textContent=Math.round(100*s.zoom)+'%'
    $('.mesh-focus footer p').textContent=s.zoom>1?
      'Drag to pan. Use the arrows to rotate.':'Drag or use the arrow keys to rotate. Press R to reset.'
    saveView()
  }
  function change(canvas,action){
    const item=itemOf(canvas),s=state(item)
    if(action==='reset')views.set(item,fresh(item))
    else if(action==='in'||action==='out'){
      s.zoom=clamp(s.zoom*(action==='in'?1.25:.8),1,5)
      constrain(s)
    }else{
      s.view[0]=(s.view[0]+(action==='left'?-22.5:action==='right'?22.5:0))%360
      s.view[1]=clamp(s.view[1]+(action==='up'?12:action==='down'?-12:0),-89,89)
    }
    if(selected)updateDetail()
    schedule(canvas)
  }
  function constrain(s){
    const limit=(s.zoom-1)*.5
    s.x=clamp(s.x,-limit,limit)
    s.y=clamp(s.y,-limit,limit)
  }
  function step(delta){
    const target=filtered[filtered.indexOf(selected)+delta]
    if(target)detail(target)
  }

  listen(stage,'click',e=>{
    const target=e.target.closest('button')
    if(!target)return
    const {open,do:action,mode}=target.dataset
    if(open!==undefined)return openItem(entries[open])
    if(!selected)return
    if(mode)return setMode(mode)
    if(action==='back')return back()
    if(action==='prev'||action==='next')return step(action==='prev'?-1:1)
    const canvas=$('canvas',stage)
    if(action==='save')return exportPlate(target,selected,canvas.mesh,state(selected))
    if(action)change(canvas,action)
  })
  listen(stage,'pointerdown',e=>{
    if(!e.target.matches('canvas[data-mesh]')||e.button!==0||drag)return
    const canvas=e.target
    canvas.setPointerCapture(e.pointerId)
    const s=state(itemOf(canvas))
    drag={canvas,id:e.pointerId,x:e.clientX,y:e.clientY,fromX:s.x,fromY:s.y,start:[...s.view],moved:false}
  })
  listen(stage,'pointermove',e=>{
    if(!drag||e.pointerId!==drag.id)return
    const dx=e.clientX-drag.x,dy=e.clientY-drag.y
    if(!drag.moved&&Math.hypot(dx,dy)<4)return
    drag.moved=true
    const canvas=drag.canvas,s=state(itemOf(canvas))
    if(selected&&s.zoom>1&&!e.shiftKey){
      s.x=drag.fromX+dx*columns[mode][1]/canvas.clientWidth
      s.y=drag.fromY+dy/canvas.clientHeight
      constrain(s)
    }else{
      s.view[0]=(drag.start[0]-dx*.63)%360
      s.view[1]=clamp(drag.start[1]+dy*.5,-89,89)
    }
    schedule(canvas)
  })
  function releaseDrag(e){
    if(!drag||e.pointerId!==drag.id)return
    const {canvas,moved}=drag
    drag=null
    if(!moved&&!selected&&e.type==='pointerup')return openItem(itemOf(canvas))
    if(selected)saveView()
    schedule(canvas)
  }
  listen(stage,'pointercancel',releaseDrag)
  listen(stage,'pointerup',releaseDrag)
  listen(stage,'lostpointercapture',releaseDrag)

  listen(window,'keydown',e=>{
    if(e.altKey||e.metaKey||e.ctrlKey||!(e.target instanceof Element)||e.target.closest('input,select,dialog')||$('dialog[open]'))return
    if(!selected&&e.key==='/'){e.preventDefault();$('#mesh-search').focus();return}
    if(selected&&e.key==='Escape'){e.preventDefault();back();return}
    if(selected&&['[',']'].includes(e.key)){step(e.key==='['?-1:1);return}
    const canvas=selected?$('canvas',stage):e.target.closest('canvas[data-mesh]')
    if(!canvas)return
    if(!selected&&e.key==='Enter')return openItem(itemOf(canvas))
    const action={ArrowLeft:'left',ArrowRight:'right',ArrowDown:'down',ArrowUp:'up',r:'reset',R:'reset',
      '+':'in','=':'in','-':'out','0':'reset'}[e.key]
    if(!action||(!selected&&['in','out'].includes(action)))return
    e.preventDefault()
    change(canvas,action)
  })

  // Draw a standalone plate at print resolution using the current camera,
  // including all three columns even when one has been selected for inspection.
  async function exportPlate(button,item,mesh,s){
    if(!mesh)return
    button.disabled=true
    try{
      await document.fonts.ready
      const out=document.createElement('canvas'),render=document.createElement('canvas')
      out.width=2400;out.height=1080
      const ctx=out.getContext('2d'),paper='#edf0ea',muted='#a3b6be',mint='#71efc9',coral='#ff9269'
      function label(value,x,y,font,colour=paper,align='left',max=2256){
        ctx.font=font;ctx.fillStyle=colour;ctx.textAlign=align
        ctx.fillText(value,x,y,max)
      }
      ctx.fillStyle='#0e171e';ctx.fillRect(0,0,out.width,out.height)
      for(let i=0;i<3;i++){ctx.fillStyle=i===2?coral:mint;ctx.fillRect(72+13*i,64,7,28)}
      label('DEAD CURRENT    /    MODEL LIBRARY',130,88,'700 26px Mono',mint)
      label('Editable topology',70,180,'700 82px Plate')
      label(item.library.toUpperCase(),2328,93,'700 26px Mono',muted,'right')
      label(item.label,2328,178,'700 59px Plate',paper,'right',1340)
      ctx.fillStyle='#30414b'
      for(const y of [225,945])ctx.fillRect(72,y,2256,2)
      const colours=[paper,coral,mint],left=444,cell=628
      for(let i=0;i<3;i++){
        label(['SURFACE','BEFORE   /   INPUT FACES','AFTER   /   REBUILT FACES'][i],left+cell*(i+.5),290,
          '700 24px Mono',colours[i],'center')
      }
      draw(render,mesh,s,{width:cell*6,height:1176})
      ctx.imageSmoothingQuality='high'
      ctx.drawImage(render,left,321,cell*3,588)
      label('FACES',72,450,'700 25px Mono',muted)
      for(let i=0;i<3;i++){
        label(measures[i],72,525+66*i,'700 28px Plate',muted)
        label(format(item[fields[i]]),409,525+66*i,'700 30px Mono',[coral,mint,paper][i],'right')
      }
      label('Vertices     '+format(item.inputVertices)+'  →  '+format(item.vertices),72,1022,'700 30px Plate',muted)
      label('BLENDER   /   5.3.1',2328,1022,'700 23px Mono',muted,'right')
      const blob=await new Promise(resolve=>out.toBlob(resolve))
      const link=document.createElement('a')
      link.href=URL.createObjectURL(blob)
      link.download=item.id+'-topology.png'
      link.click()
      setTimeout(()=>URL.revokeObjectURL(link.href),15000)
    }finally{button.disabled=false}
  }

  if(selected){
    filter()
    if(!filtered.includes(selected)){query=library='';filter()}
    detail(selected,false)
  }else catalogue(params.get('at'))
  return {stop(){
    active=false
    controller.abort()
    releaseAll()
    renderer.stop()
    cancelAnimationFrame(frame)
  }}
}
