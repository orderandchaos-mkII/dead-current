// Load only the selected tab, over HTTPS or from the unzipped archive.
'use strict'
;(()=>{
  const $=(selector,root=document)=>root.querySelector(selector)
  const $$=(selector,root=document)=>[...root.querySelectorAll(selector)]
  const codes={
    mesh:'M3 4h18v16H3zM12 4v16M3 12h18M3 4l9 8-9 8',
    download:'M12 3v12m-5-5 5 5 5-5M4 16v5h16v-5',
    split:'M3 4h18v16H3zM12 2v20M8 8l-3 3m3 2-3 3m3 1-2 2',
    map:'M3 5l6-2 6 2 6-2v16l-6 2-6-2-6 2zm6-2v16m6-14v16',
    cube:'M12 2L3 7v10l9 5 9-5V7zM3 7l9 5 9-5M12 12v10M7 5l9 5',
    turn:'M12 3l6 3v7l-6 3-6-3V6zM6 6l6 3 6-3M12 9v7M3 13c-5 5 5 8 12 7 6-.5 9-4 6-7M4 14H1m3 0-1 3',
    link:'M9 14l6-5m-4-3 1.5-1.5a5 5 0 1 1 7 7L17 14m-4 4-1.5 1.5a5 5 0 1 1-7-7L7 10',
    out:'M5 19 19 5M6 5h13v13',x:'M5 5l14 14M19 5 5 19',arrow:'M3 12h17l-7-7m7 7-7 7',
    next:'m9 5 7 7-7 7',prev:'m15 5-7 7 7 7',down:'m5 9 7 7 7-7',
    focus:'M4 9V4h5m6 0h5v5m0 6v5h-5m-6 0H4v-5M9 12h6m-3-3v6',plus:'M4 12h16M12 4v16',minus:'M4 12h16',
    expand:'M8 3H3v5m13-5h5v5M3 16v5h5m8 0h5v-5',
    full:'M9 3H3v6m12-6h6v6M3 15v6h6m6 0h6v-6M9 9 3.5 3.5M15 9l5.5-5.5M9 15l-5.5 5.5M15 15l5.5 5.5',
    search:'M17 10A7 7 0 1 1 3 10a7 7 0 1 1 14 0m-2 5 6 6',
    lines:'M3 6h5m4 0h9M3 12h10m4 0h4M3 18h4m4 0h10M8 4h4v4H8zm5 6h4v4h-4zm-6 6h4v4H7z',
    camera:'M3 7h4l2-3h6l2 3h4v13H3zM16 13a4 4 0 1 1-8 0 4 4 0 1 1 8 0',
    photo:'M3 4h18v16H3zM3 16l5-5 6 6 3-3 4 4M17 9a1.5 1.5 0 1 1-3 0 1.5 1.5 0 1 1 3 0',
    building:'M2 21h20M4 21V3h11v18m0-12h5v12M8 7h3M8 11h3M8 21v-5h3v5',
    pin:'M12 22C9 19 4 14 4 10a8 8 0 0 1 16 0c0 4-5 9-8 12ZM15 10a3 3 0 1 1-6 0 3 3 0 0 1 6 0',
    door:'M3 21h18M6 21V4l10-1v18m0-16h3v15m-7-7h1',
    lock:'M4 10h16v11H4zM7 10V7a5 5 0 0 1 10 0v3M12 14v3',
    key:'M11 13a6 6 0 1 1 2 2L7 21H3v-4l3-3h3zM17 7h.01',
    exit:'M12 3H4v18h8M9 12h12l-5-5m5 5-5 5',
    start:'M12 3l9 17-9-5-9 5Z',span:'M2 18h20M3 8v13M21 8v13M2 12C6 4 18 4 22 12m-15-4v9m5-11v11m5-9v9',
    bag:'M7 7V5c0-4 10-4 10 0v2M5 21c-2 0-2-15 2-15h10c4 0 4 15 2 15ZM8 20v-6h8v6M9 10h6',
    chest:'M3 20V8l2-4h14l2 4v12ZM3 9h18M8 4v16m8 0V4M8 13h8',
    case:'M2 7h20v12H2zM9 7V4h6v3M6 7v12m12 0V7M9 12h6',
    stair:'M2 20h5v-5h5v-5h5V5h5M3 11l7-7m-6 0h6v6',
    med:'M9 3h6v6h6v6h-6v6H9v-6H3V9h6Z',
    car:'M3 19v-7l3-7h12l3 7v7zM3 11h18M6 15h2m8 0h2M5 19v2m14-2v2',
    cache:'M3 9h18M5 9V5h14v4M4 12l2 8h12l2-8M10 14h4',
    loose:'M12 2l8 10-8 10-8-10zM4 12h16m-8-10v20',
    patrol:'m12 3 9 3c0 8-1 12-9 16-8-4-9-8-9-16zM8 11l4-3 4 3m-8 4 4-3 4 3',
    skull:'M5 16c-6-5-1-14 7-14s13 9 7 14l-3 1v4H8v-4zM8 11v2m8-2v2m-4 6v2',
    nest:'M2 12q10-15 20 0-10 15-20 0ZM15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0M6 3l1 4m11-4-1 4M12 2v3',
    haunt:'M12 2v20M2 12h20M4 4l16 16M4 20 20 4M12 4 4 12l8 8 8-8Z',
    phone:'M6 3H4c-5 5 12 22 17 17v-3l-5-3-2 2-6-6 2-2zM14 3a7 7 0 0 1 7 7m-7-3a3 3 0 0 1 3 3',
    switch:'M14 2 4 14h7l-1 8 10-13h-7Z',
    heat:'M2 13h5l3-9 4 16 3-10 2 3h3',info:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M12 11v6m0-10v.5',
    air:'M3 12 9 4l4 6 3-3 6 9H2zM4 20h16',
    layers:'M2 8l10-5 10 5-10 5zM2 12l10 5 10-5M2 16l10 5 10-5',
    play:'M6 3l14 9-14 9z',pause:'M6 4h3v16H6zm9 0h3v16h-3z',
    mute:'M12 4l-6 5H2v6h4l6 5zM16 9l6 6m0-6-6 6',
    audio:'M12 4l-6 5H2v6h4l6 5zM16 8q4 4 0 8M19 5q7 7 0 14',
    repeat:'M4 11V6h15l-3-3m3 3-3 3M20 13v5H5l3 3m-3-3 3-3',
    undo:'M4 10a8 8 0 1 1 1 7m-1-7V4m0 6 6-1',
    save:'M6 3h12v18l-6-4-6 4z',check:'M4 12l5 5L20 6',flip:'M3 18v-6a6 6 0 0 1 6-6h6a6 6 0 0 1 6 6v7m-5-5 5 5 2-5'
  }
  const icon=id=>`<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${codes[id]}"/></svg>`
  const square=(name,code,title=name)=>`<button class="square" id="${name}" aria-label="${title}" title="${title}">${icon(code)}</button>`
  const pad=(n,w=2)=>String(n).padStart(w,'0')
  const clamp=(v,a,b)=>Math.max(a,Math.min(v,b))
  const stage=$('#stage')
  $$('i[data-icon]').forEach(i=>i.outerHTML=icon(i.dataset.icon))
  const cache=new Map()
  function script(path){
    if(!cache.has(path)){
      const node=document.createElement('script')
      cache.set(path,new Promise((ok,no)=>{
        node.onload=ok
        node.onerror=()=>{cache.delete(path);no(Error('Could not open '+path))}
        node.src=path
        document.head.appendChild(node)
      }))
    }
    return cache.get(path)
  }
  const districts={H:'Highcross',P:'Blackpine Works'}
  const config={
    map:['Maps',['circulation.js?v=1','blocks.js?v=7','contracts.js?v=4','map.js?v=11']],
    props:['Prop viewer',['shelf.js?v=2','placements.js?v=4','library.js?v=2','new-props.js','model.js','props.js']],
    turntables:['Turntables',['shelf.js?v=2','placements.js?v=4','../profiles.js?v=4','cast.js','turntables.js']],
    topology:['Topology',['topology/index.js?v=3','topology-render.js?v=3','topology.js']]
  }
  const url=(tab,values={})=>{
    const param=new URLSearchParams()
    for(const [k,v] of Object.entries(values))if(v!=null&&v!=='')param.set(k,v)
    return '#'+tab+(param.size?'?'+param:'')
  }
  const remembered={}
  let active,instance,revision=0
  function store(values){
    const hash=url(active,values)
    remembered[active]=hash
    if(hash!==location.hash)history.replaceState(null,'',location.href.split('#')[0]+hash)
  }
  function go(tab,values){
    const target=values?url(tab,values):remembered[tab]||url(tab)
    if(location.hash!==target)location.hash=target
  }
  async function open(){
    const [name,query]=location.hash.slice(1).split('?')
    const tab=Object.hasOwn(config,name)?name:'map'
    const id=++revision
    instance?.stop?.()
    instance=null
    active=tab
    document.body.dataset.page=tab
    document.title=config[tab][0]+' — Dead Current'
    $$('a[data-page]').forEach(a=>{
      if(a.dataset.page===tab)a.setAttribute('aria-current','page')
      else a.removeAttribute('aria-current')
    })
    const params=new URLSearchParams(query)
    const sources=config[tab][1].slice()
    if(tab==='map'){
      const k=params.get('district')
      if(k&&!Object.hasOwn(districts,k)){
        for(const field of ['district','pin','shot','view','layers','light'])params.delete(field)
      }
      const data='data-'+(params.get('district')||'H')+'.js'
      sources.push(window.FieldHistory?.data(data)||data+'?v=10')
    }
    stage.innerHTML='<div class="loading">Opening '+config[tab][0].toLowerCase()+'…</div>'
    try{
      for(const src of sources)await script(src)
      if(id!==revision)return
      instance=window.Field[tab](params)
    }catch(err){
      if(id!==revision)return
      console.error(err)
      stage.innerHTML='<div class="loading">Signal lost. <button id="again">Try again ↗</button></div>'
      $('#again').onclick=open
    }
  }
  window.Field={districts,$, $$, icon, square, codes, pad, clamp, stage, script, store, go,
    show(src,title){const img=$('#lightbox img');img.alt=title;img.src=src;$('#lightbox').showModal()},
    still:window.FieldHistory?.still||(tag=>'views/'+tag+'.webp'),
    mobile:()=>matchMedia('(max-width:760px)').matches}
  $$('a[data-page]').forEach(a=>a.onclick=e=>{
    if(e.metaKey||e.ctrlKey||e.altKey||e.shiftKey)return
    e.preventDefault()
    if(a.dataset.page!==active)go(a.dataset.page)
  })
  $$('dialog').forEach(box=>{
    $('[data-close]',box).onclick=()=>box.close()
    box.onclick=e=>{if(e.target===box)box.close()}
  })
  $('#share').onclick=()=>{
    $('#url').value=location.href
    $('#address small').textContent=''
    $('#address').showModal()
    $('#url').select()
  }
  $('#copy').onclick=async()=>{
    const input=$('#url')
    input.select()
    let done=false
    try{await navigator.clipboard.writeText(input.value);done=true}
    catch{try{done=document.execCommand('copy')}catch{}}
    $('#address small').textContent=done?'Link copied':'Select the address and copy it.'
  }
  window.addEventListener('hashchange',open)
  open()
})()
