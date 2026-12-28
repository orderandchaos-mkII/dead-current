// No network requests for footage until a visitor asks for a film.
'use strict'
;(()=>{
  const {movies,photos,weather,release,mode}=window.dcLibrary
  const byId=id=>document.getElementById(id)
  const web=mode==='site', packed=mode==='press'
  const all=[...movies,...photos]
  const lookup=new Map(all.map(i=>[i.id,i]))
  const icon=id=>`<svg aria-hidden="true"><use href="#${id}"/></svg>`
  if(web)byId('movies').insertAdjacentHTML('afterend',
    `<a class="inline" href="../storm-raids/index.html">${icon('play')}Storm Raids <small>90s highlights and four full raids</small></a>`)
  const two=n=>String(n).padStart(2,'0')
  const seconds=Math.round(movies.reduce((sum,m)=>sum+m.frames,0)/30)
  byId('total-time').textContent=two(Math.floor(seconds/60))+':'+two(seconds%60)
  const megabytes=bytes=>(bytes/1e6).toFixed(bytes>=100e6?0:1)+' MB'
  const link=(file,label,size)=>`<a class="asset-link" href="${file}" download>${label}<span>${size}</span>${icon('save')}</a>`
  byId('bundles').innerHTML=web?
    link(release+'Dead-Current-Press-Kit.zip','Press kit','493 MB')+link(release+'Dead-Current-Films.zip','All films','1.09 GB'):
    link('Guide/Shot-List.csv','Shot list',(all.length+2*weather.length)+' files')+link('README.md','Pack guide','MD')
  const filmLabels={Promos:'Trailers',Vertical:'Vertical',Playthroughs:'Full raids',Districts:'Districts',Textures:'Textures',Clips:'Clips'}
  const stillLabels={All:'All',Places:'Places',Raids:'Raids',Horrors:'Horrors',Skirmishes:'Skirmishes',Raider:'Raider'}
  const intro={
    Vertical:'Three 15-second cuts framed for portrait screens.',
    Playthroughs:'Two uninterrupted solo runs from deployment to extraction. Automated controls, prepared loadouts and live game AI. Jump to events in the player.',
    Districts:'Eight camera moves through each district, from tower blocks to the forest.',
    Clips:'Raid excerpts, a character fitting and directed encounters. Clear Sight shows the fight without the HUD.',
    Textures:'Follow rain across the streets, inspect the game’s texture plates and walk beneath Blackpine’s canopy.'
  }
  const picks=['S52','S20','S35','S70','S29','S01','S67','S17','S62','S41','S43','S08']
  const ranked=[...picks.map(i=>lookup.get(i)),...photos.filter(p=>!picks.includes(p.id))]
  const state={reel:'Promos',subject:'All',area:'',expanded:false,scene:0}
  const filmRows=()=>movies.filter(i=>i.section===state.reel)
  const photoRows=()=>((state.subject==='All'&&!state.area)?ranked:photos).filter(p=>
      (!state.area||p.area===state.area) && (state.subject==='All'||p.section===state.subject))
  const visibleCount=()=>state.expanded?Infinity:12
  function filterButtons(id,labels,items,key,change){
    const parent=byId(id)
    for(const [value,label] of Object.entries(labels)){
      const button=document.createElement('button')
      const count=items.filter(i=>value==='All'||i.section===value).length
      button.dataset.section=value
      button.innerHTML=label+' <small>'+two(count)+'</small>'
      button.setAttribute('aria-pressed',String(value===state[key]))
      button.onclick=()=>{
        if(state[key]===value)return
        state[key]=value
        for(const other of parent.children)other.setAttribute('aria-pressed',String(other===button))
        change()
      }
      parent.append(button)
    }
  }
  function movieCards(){
    const items=filmRows(), holder=byId('movies')
    holder.className='grid roll'+(state.reel==='Vertical'?' tall':items.length===2?' pair':items.length>=4?' many':'')
    byId('film-intro').textContent=intro[state.reel]||''
    holder.innerHTML=items.map(v=>`<button class="card" data-open="${v.id}" aria-label="Play ${v.title}, ${v.category}, ${v.duration}">
      <span class="poster"><img loading="lazy" src="${v.thumb}" alt=""><span class="play">${icon('play')}</span>
      <span class="stamp">${v.duration}</span></span><strong>${v.title}</strong>
      <span class="by">${v.category}</span></button>`).join('')
  }
  function photoCards(){
    const list=photoRows(), visible=list.slice(0,visibleCount())
    const inArea=photos.filter(p=>!state.area||p.area===state.area)
    for(const b of byId('subjects').children){
      const section=b.dataset.section
      b.querySelector('small').textContent=two(section==='All'?inArea.length:inArea.filter(p=>p.section===section).length)
    }
    byId('photos').innerHTML=visible.map(p=>`<button class="card" data-open="${p.id}">
      <span class="poster"><img loading="lazy" src="${p.thumb}" alt=""><span class="thumb-id">${p.id}</span></span>
      <span class="row"><strong>${p.title}</strong><span class="by">${p.area}</span></span></button>`).join('')
    byId('found').textContent=list.length?`${visible.length} of ${list.length} images`:'No images for this district'
    byId('show').hidden=list.length>0 && list.length<=12
    byId('show').textContent=!list.length?'Clear filters':state.expanded?'Show fewer':'Show all '+list.length
  }
  const resetPhotos=()=>{state.expanded=false;photoCards()}
  filterButtons('reels',filmLabels,movies,'reel',movieCards)
  filterButtons('subjects',stillLabels,photos,'subject',resetPhotos)
  const area=byId('area')
  for(const district of new Set(photos.map(i=>i.area)))area.add(new Option(district,district))
  area.onchange=()=>{state.area=area.value;resetPhotos()}
  byId('show').onclick=()=>{
    if(!photoRows().length){
      area.value=state.area=''
      byId('subjects').firstElementChild.click()
      resetPhotos()
    }else{
      state.expanded=!state.expanded
      photoCards()
    }
    byId('screenshots').scrollIntoView()
    byId('photos').firstElementChild?.focus({preventScroll:true})
  }
  movieCards()
  photoCards()

  const wipe=byId('wipe')
  wipe.oninput=()=>{
    byId('pair').style.setProperty('--pos',wipe.value+'%')
    wipe.setAttribute('aria-valuetext',wipe.value+'% dry, '+(100-Number(wipe.value))+'% rain')
  }
  wipe.oninput()
  const locationList=byId('locations')
  function compare(index){
    const p=weather[index]
    state.scene=index
    for(const [i,b] of [...locationList.children].entries())b.setAttribute('aria-pressed',String(i===index))
    byId('scene').textContent=p.area+' / '+p.title
    for(const key of ['dry','wet']){
      const img=byId(key), save=byId(key==='dry'?'dlDry':'dlWet')
      img.alt=p.title+' in '+(key==='dry'?'dry weather':'the rain')
      img.src=save.href=p[key]
      save.setAttribute('aria-label','Save '+img.alt)
    }
  }
  weather.forEach((p,i)=>{
    const b=document.createElement('button')
    b.onclick=()=>compare(i)
    b.innerHTML=`<small>${two(i+1)}</small>${p.title}${icon('arrow')}`
    locationList.append(b)
  })
  compare(0)
  byId('weather-film').onclick=()=>open('V11',weather[state.scene].frame/30)

  const modal=byId('view'),stage=byId('stage'),details=byId('details')
  const chapterBox=byId('marks'),download=byId('download'),notice=byId('notice')
  let playlist=[], selected=0, back='', lastFocus=null
  function stop(){
    const old=stage.querySelector('video')
    if(old){
      old.pause()
      old.onerror=null
      old.removeAttribute('src')
      old.load()
    }
    stage.replaceChildren()
    chapterBox.replaceChildren()
    notice.replaceChildren()
  }
  function open(id,seconds=0,autoplay=true){
    const item=lookup.get(id)
    if(!item)return
    if(!modal.open){
      lastFocus=document.activeElement
      back=location.hash.match(/^#[SV]\d+$/)?'':location.hash
      playlist=item.frames?movies.filter(m=>m.section===item.section):photoRows()
      if(!playlist.includes(item))playlist=ranked
      modal.showModal()
    }
    stop()
    selected=playlist.indexOf(item)
    const video=!!item.frames
    const title=video?filmLabels[item.section]:item.area
    byId('plate').textContent=item.id+' / '+title
    byId('position').textContent=two(selected+1)+' / '+two(playlist.length)
    byId('name').textContent=item.title
    byId('previous').hidden=byId('next').hidden=playlist.length<2
    modal.classList.toggle('chapters',!!item.chapters?.length)
    modal.classList.toggle('portrait',item.section==='Vertical')
    if(video){
      const remote=release+item.download
      const src=web?(item.stream||remote):(packed?'Films/':'')+item.file
      const player=document.createElement('video')
      player.setAttribute('aria-label',item.title)
      player.preload=autoplay?'metadata':'none'
      player.controls=true
      player.playsInline=true
      player.poster=item.thumb
      download.href=web?remote:src
      download.type="video/mp4"
      download.innerHTML='MP4 · '+megabytes(item.bytes)+' '+icon('save')
      details.textContent=item.text
      if(item.chapters.length){
        for(const mark of item.chapters){
          const button=document.createElement('button')
          button.innerHTML=`<b>${mark.at}</b>${mark.text}`
          button.onclick=()=>{player.currentTime=mark.frame/30;player.play().catch(()=>{})}
          chapterBox.append(button)
        }
        const current=()=>{
          if(!stage.contains(player))return
          const spot=item.chapters.filter(m=>m.frame<=(player.currentTime+.001)*30).length-1
          Array.from(chapterBox.children).forEach((b,i)=>b.setAttribute('aria-current',String(i===spot)))
        }
        player.ontimeupdate=current
        player.onloadedmetadata=current
      }
      player.onerror=()=>{
        if(!stage.contains(player))return
        download.href=remote
        notice.innerHTML=(web?'This browser could not play the video here.':'For offline playback, place the Films folder inside the unpacked press kit.')+
          ` <a href="${remote}">Download the MP4</a>`
      }
      player.src=src
      stage.append(player)
      if(seconds)player.currentTime=seconds
      if(autoplay)player.play().catch(()=>{})
    }else{
      const pic=new Image()
      pic.alt=item.title+', '+item.area
      pic.src=item.file
      stage.append(pic)
      download.href=item.file
      download.type=web?'image/webp':'image/png'
      download.innerHTML=(web?'WebP · 1600 × 900':'PNG · '+megabytes(item.bytes))+' '+icon('save')
      details.textContent=item.mode+' · '+item.area+(web?' · Full-resolution PNG in the press kit.':' · 2560 × 1440')
    }
    modal.scrollTop=0
    if(document.activeElement===document.body||!modal.contains(document.activeElement))byId('close').focus()
    setHash('#'+id)
  }
  function setHash(hash){
    try{history.replaceState(null,'',location.href.split('#')[0]+hash)}catch{}
  }
  const move=d=>open(playlist[(selected+d+playlist.length)%playlist.length].id)
  byId('previous').onclick=()=>move(-1)
  byId('next').onclick=()=>move(1)
  byId('close').onclick=()=>modal.close()
  modal.addEventListener('click',e=>{if(e.target===modal)modal.close()})
  modal.addEventListener('keydown',event=>{
    if(event.target.tagName==='VIDEO'||event.altKey||event.ctrlKey||event.metaKey)return
    if(event.key==='ArrowLeft'||event.key==='ArrowRight'){
      event.preventDefault()
      move(event.key==='ArrowLeft'?-1:1)
    }
  })
  modal.addEventListener('close',()=>{
    stop()
    setHash(back)
    lastFocus?.focus?.({preventScroll:true})
  })
  document.addEventListener('click',e=>{
    const trigger=e.target.closest('[data-open]')
    if(trigger)open(trigger.dataset.open)
  })
  if(lookup.has(location.hash.slice(1)))open(location.hash.slice(1),0,false)
})()
