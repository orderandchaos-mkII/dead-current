'use strict'
Field.turntables=function(params){
  const {$,$$,icon,square,clamp,pad}=Field
  const groups={Horrors:'Throughborn',Militia:'Militia',Raiders:'Raiders'}
  const hollow={
    rasp:'The first one they caught wore through two sets of leg irons in a night. The rasping sound came from its teeth.',
    venin:'A green slick trails the low sacs. A drop on a torn glove cost the dredge foreman three fingers.',
    canker:'The thing opened like a sea anemone. By the time the men on the landing saw the spray, it was already eating the paint.',
    halo:'Each eye picks up the charge from the one beside it. By the time the light gets all the way round, move.'
  }
  const content=`<div class="film">
    <div id="cinema">
      <div class="frame"><video id="turn" muted playsinline preload="metadata" aria-label="Character rotating on the left, animated on the right"></video>
        <button id="watch" aria-label="Play turntable">${icon('play')}</button>
        <div id="unavailable" hidden><p>Unable to play this film here.</p><a>Open the MP4 ${icon('out')}</a></div>
      </div>
      <div class="transport">
        <div id="clock"><div id="cuts"></div><input id="scrub" type="range" min="0" value="0" step="1" aria-label="Scrub animation"></div>
        <div class="toolbox">
          ${square('playback','play','Play')}
          ${square('sound','mute','Play score')}
          <span id="time"></span>
          <button id="speed" title="Playback speed" aria-label="Playback speed">1×</button>
          <button id="repeat" title="Repeat this action" aria-label="Repeat this action">${icon('repeat')}<span>Action</span></button>
          ${square('enlarge','full','Full screen')}
        </div>
      </div>
    </div>
    <div class="film-info"><div><div class="tag green" id="role"></div><h2></h2></div>
      <div class="score"><small class="tag">Original score</small><span></span></div>
      <p id="bio"></p>
    </div>
    <div class="station-set"><h3 class="tag"></h3><div class="stations" id="habitats"></div></div>
    </div>
    <aside class="support">
      <button class="go-detail" id="cast-topology">${icon('mesh')} Compare topology ${icon('next')}</button>
      <section><div class="ligne"><h3 class="tag">${icon('turn')} Animations</h3><span id="fps" class="tag"></span></div>
        <div id="sequences"></div>
      </section>
    </aside>`
  const deck=Field.shelf({type:'turntables',name:'Turntables',groups,items:CastTable,first:'moth',content,params,selected,
    thumb:m=>`<img src="../media/heads/${m.portrait}.webp" loading="lazy" alt="">`})
  const video=$('#turn'),scrub=$('#scrub'),watch=$('#watch'),cinema=$('#cinema')
  const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches
  let current,playing=!reduced,at=-1,repeat=false,token=0,frame=0,speed=1,initial=true,cues=[]
  const rateOptions=[1,.5,.25]
  const seconds=t=>pad(Math.floor(t/60))+':'+pad(Math.floor(t%60))
  const clock=(n,rate)=>seconds(n/rate)+'.'+pad(n%rate)
  const index=n=>Math.max(0,current.cues.findLastIndex(row=>row[0]<=n))
  const currentFrame=()=>Math.min(current.frames-1,Math.floor(video.currentTime*current.fps+.0001))
  function label(selector,key,title){
    const b=$(selector)
    b.title=title;b.setAttribute('aria-label',title);b.innerHTML=icon(key)
  }
  function remember(){deck.save({cue:repeat?at+1:null})}
  function active(i){
    if(i===at)return
    at=i
    cues.forEach((b,j)=>b.setAttribute('aria-pressed',j===at))
    const low=current.cues[i][0],high=current.cues[i+1]?.[0]||current.frames
    $('#clock').style.setProperty('--in',low/current.frames*100+'%')
    $('#clock').style.setProperty('--out',high/current.frames*100+'%')
  }
  function loop(value){
    repeat=value
    $('#repeat').setAttribute('aria-pressed',repeat)
    $('#clock').classList.toggle('one',repeat)
    video.loop=!repeat
    remember()
  }
  function bar(n){
    scrub.value=n
    scrub.setAttribute('aria-valuetext',current.cues[at][1]+', '+seconds(n/current.fps))
    $('#time').textContent=seconds(n/current.fps)+' / '+seconds(current.frames/current.fps)
    $('#clock').style.setProperty('--progress',100*n/(current.frames-1)+'%')
  }
  function tick(){
    frame=0
    let n=currentFrame()
    if(repeat){
      const [start]=current.cues[at],end=current.cues[at+1]?.[0]??current.frames
      if(!video.seeking&&(n>=end||n<start)){
        video.currentTime=(start+.1)/current.fps;n=start
      }
    }else active(index(n))
    bar(n)
    if(!video.paused)frame=requestAnimationFrame(tick)
  }
  function playState(){
    const play=video.paused
    label('#playback',play?'play':'pause',play?'Play':'Pause')
    watch.hidden=!play||!!video.error
    if(!play&&!frame)frame=requestAnimationFrame(tick)
  }
  function play(){
    playing=true
    const opened=token
    video.play().catch(()=>{
      if(opened===token&&video.paused)playState()
    })
  }
  function toggle(){
    if(video.paused)play()
    else {playing=false;video.pause()}
  }
  function jump(i,run=true){
    active(i);loop(true)
    const n=current.cues[i][0]
    video.currentTime=(n+.1)/current.fps
    bar(n)
    if(run)play()
  }
  function selected(item,id){
    current=item;token++
    const n=token
    video.pause()
    cancelAnimationFrame(frame);frame=0
    $('#unavailable').hidden=true
    $('#role').textContent=hollow[id]?'Throughborn / Hollow':groups[item.group]
    $('.film-info h2').textContent=item.name
    const alias={courier:'wire-runner',warden:'flood-warden',constable:'canal-constable'}
    const mesh=item.group==='Horrors'?'creatures-'+id+'-lod0':'characters-'+(alias[id]||id)+'-fitted'
    $('#cast-topology').onclick=()=>Field.go('topology',{id:mesh})
    $('#bio').textContent=hollow[id]||DCArchive.files[id]?.[2]||''
    $('.score span').textContent=item.song
    $('#fps').textContent=item.fps+' FPS'
    const starts=item.group==='Raiders'
    const keys=Placements.cast[id]
    $('.station-set').hidden=!keys?.length
    $('.station-set h3').innerHTML=icon('map')+(starts?'Raider entry points':item.group==='Militia'?'Militia posts':'Known territory')
    $('#habitats').innerHTML=deck.stations(keys)
    $('#sequences').innerHTML=item.cues.map(([start,name],i)=>`<button data-cue="${i}">
      ${icon('play')}<span>${name}</span><small>${clock(start,item.fps)}</small></button>`).join('')
    cues=$$('[data-cue]')
    $('#cuts').innerHTML=item.cues.slice(1).map(([f])=>`<i style="left:${100*f/item.frames}%"></i>`).join('')
    video.poster='turns/'+id+'.webp'
    video.src='turns/'+id+'.mp4'
    $('#unavailable a').href=video.src
    video.setAttribute('aria-label',item.name+'. Turntable on the left, animation on the right. Music only.')
    video.playbackRate=speed
    scrub.max=item.frames-1
    const cue=initial?Math.trunc(Number(params.get('cue')))-1:-1
    initial=false
    const chapter=cue>=0&&cue<cues.length
    at=-1;active(chapter?cue:0);bar(item.cues[at][0])
    loop(chapter)
    video.onloadedmetadata=()=>{
      if(n!==token)return
      video.playbackRate=speed
      if(chapter)jump(cue,false)
    }
    playState()
    if(playing)play()
  }
  $('#sequences').onclick=e=>{
    const b=e.target.closest('button')
    if(b)jump(Number(b.dataset.cue))
  }
  scrub.oninput=()=>{
    const n=Number(scrub.value)
    active(index(n));bar(n)
    video.currentTime=(n+.1)/current.fps
    if(repeat)remember()
  }
  video.onplay=video.onpause=playState
  video.onended=()=>{if(repeat)jump(at)}
  video.onerror=()=>{watch.hidden=true;$('#unavailable').hidden=false}
  $('#playback').onclick=watch.onclick=video.onclick=toggle
  $('#speed').onclick=()=>{
    speed=rateOptions[(rateOptions.indexOf(speed)+1)%rateOptions.length]
    video.playbackRate=speed
    $('#speed').textContent=speed+'×'
  }
  $('#repeat').onclick=()=>loop(!repeat)
  $('#sound').onclick=()=>{
    video.muted=!video.muted
    label('#sound',video.muted?'mute':'audio',video.muted?'Play score':'Mute score')
    if(!video.muted&&video.paused)play()
  }
  $('#enlarge').onclick=async()=>{
    try{
      if(document.fullscreenElement)await document.exitFullscreen()
      else if(cinema.requestFullscreen)await cinema.requestFullscreen()
      else video.webkitEnterFullscreen?.()
    }catch{video.webkitEnterFullscreen?.()}
  }
  deck.on(document,'keydown',e=>{
    if(e.code==='Space'&&e.target.nodeName==='BODY'&&!$('dialog[open]')){
      e.preventDefault();toggle()
    }
  })
  deck.start()
  return {stop(){
    token++;deck.stop();cancelAnimationFrame(frame)
    video.onpause=video.onplay=video.onerror=video.onloadedmetadata=video.onended=null
    video.pause();video.removeAttribute('src');video.load()
  }}
}
