'use strict'
const byId = id => document.getElementById(id)
const film = byId('film'), pair = byId('pair'), stage = byId('stage')
const split = byId('split'), scrub = byId('scrub'), toggle = byId('toggle')
const screenCanvas = byId('screen'), ctx = screenCanvas.getContext('2d', {alpha:false})
const {width:w, height:h} = screenCanvas
const scenes = document.querySelectorAll('[data-time]')
const clips = document.querySelectorAll('[data-clip]')
const positions = document.querySelectorAll('[data-x]')
const reduced = window.matchMedia('(prefers-reduced-motion: reduce)')
const examples = {
  wake: {
    labels:['Drifting fog','With wake'], focus:'The passing Hollow',
    cue:'Watch the paint on the road behind the legs. The Hollow pushes mist aside. A low ridge lifts at its edges, drifts and settles.', start:109
  },
  barrel: {
    labels:['Short vent','With smoke'], focus:'After the burst',
    cue:'Look just above the muzzle. The first cloud slows down. Finer strands rise off the hot barrel after the last shot.', start:91
  },
  wind: {
    labels:['Light air','Street gust'], focus:'The first movement',
    cue:'Follow the can across the lower part of the frame. A few scraps break loose. Damp paper tends to slide while dry leaves turn over in the air.', start:113
  },
  paper: {
    labels:['At rest','Lifting'], focus:'Two scraps, one sheet',
    cue:'Use the paving joints for scale. The larger piece rolls over as it lifts. The same bit of printed artwork stays on the folded paper throughout the turn.', start:66
  },
  leaves: {
    labels:['Light air','Gust'], focus:'Under the pines',
    cue:'Look just beneath the trunk. Loose leaves skim over the darker bed of bark and needles that stays caught around the roots.', start:102
  },
  dust: {
    labels:['Light air','Gust'], focus:'Across the apron',
    cue:'Follow the leading edge along the ground. Dry patches release dust at different times. The shallow clouds spread before settling.', start:98
  },
  fogbank: {
    labels:['Open air','Heavy fog'], focus:'The end of the road',
    cue:'Look past the road markings towards the tree line. The denser bank cuts the range at which a patrol can recognise a target. Close targets still stand out.', start:41
  },
  glass: {
    labels:['Bare lens','Wet visor'], focus:'A clear sightline',
    cue:'Watch the drops against the wall above the truck. A few run down the glass. The view of the van stays clear. The drops dry by themselves under cover.', start:94
  }
}

function markScene(){
  let selected = scenes[0]
  for(const scene of scenes) if(film.currentTime >= Number(scene.dataset.time))selected=scene
  for(const scene of scenes)scene.setAttribute('aria-current',String(scene===selected))
}
for(const scene of scenes)scene.onclick=()=>{
  pair.pause()
  film.currentTime=Number(scene.dataset.time)
  markScene()
  const bounds=film.getBoundingClientRect()
  if(bounds.top<0 || bounds.bottom>window.innerHeight)film.scrollIntoView({block:'nearest'})
  film.play().catch(()=>{})
}
film.ontimeupdate=film.onseeked=markScene
film.onplay=()=>pair.pause()

function draw(time=pair.currentTime){
  if(pair.readyState<2)return
  const cut=Math.round(w*Number(split.value)/100)
  // A above B in one source. Draw both from this one decoded frame.
  if(cut>0)ctx.drawImage(pair,0,0,cut,h,0,0,cut,h)
  if(cut<w)ctx.drawImage(pair,cut,h,w-cut,h,cut,0,w-cut,h)
  const frame=Math.min(Number(scrub.max),Math.floor(time*30+.001))
  if(!seeking)scrub.value=frame
  byId('frame').value=String(frame+1).padStart(3,'0')+' / '+(Number(scrub.max)+1)
}
function divide(x) {
  split.value=x
  const pos=Number(split.value)
  stage.style.setProperty('--pos',pos+'%')
  byId('handle').hidden=pos===0 || pos===100
  byId('before').hidden=pos<28
  byId('after').hidden=pos>72
  for(const btn of positions)btn.setAttribute('aria-pressed',String(Number(btn.dataset.x)===pos))
  split.setAttribute('aria-valuetext',pos+'% original, '+(100-pos)+'% effect')
  draw()
}
split.oninput=()=>divide(split.value)
for(const btn of positions)btn.onclick=()=>divide(btn.dataset.x)

let seeking=false, active='', visible=false, intended=!reduced.matches
function setIcon(){
  const paused=pair.paused
  byId('icon').setAttribute('d',paused?'M6 3L21 12L6 21Z':'M5 3H10V21H5ZM14 3H19V21H14Z')
  toggle.setAttribute('aria-label',paused?'Play comparison':'Pause comparison')
}
function play(){
  if(!intended || !visible || !film.paused || pair.readyState<2)return
  pair.play().catch(setIcon)
}
toggle.onclick=()=>{
  intended=pair.paused
  if(intended){film.pause();play()}
  else pair.pause()
}
pair.onplay=pair.onpause=setIcon
scrub.oninput=()=>{
  intended=false
  pair.pause()
  seeking=true
  pair.currentTime=(Number(scrub.value)+.2)/30
}
pair.onseeked=()=>{seeking=false;draw();play()}
if(pair.requestVideoFrameCallback) {
  const present=(_,frame)=>{
    draw(frame.mediaTime)
    pair.requestVideoFrameCallback(present)
  }
  pair.requestVideoFrameCallback(present)
} else {
  const refresh=()=>{
    if(!pair.paused)draw()
    requestAnimationFrame(refresh)
  }
  requestAnimationFrame(refresh)
}
function select(name,clicked=false){
  if(name===active)return
  active=name
  const ex=examples[name]
  if(clicked){
    film.pause()
    intended=!reduced.matches
  }
  pair.pause()
  seeking=false
  byId('error').hidden=true
  byId('focus').textContent=ex.focus
  byId('cue').textContent=ex.cue
  byId('before').textContent=ex.labels[0]
  byId('after').textContent=ex.labels[1]
  screenCanvas.setAttribute('aria-label',ex.labels.join(' compared with '))
  for(const btn of clips)btn.setAttribute('aria-pressed',String(btn.dataset.clip===name))
  divide(45)
  pair.onloadedmetadata=()=>{scrub.max=Math.round(pair.duration*30)-1}
  pair.onloadeddata=()=>{
    pair.currentTime=((intended && visible?0:ex.start)+.2)/30
    draw()
  }
  pair.onerror=()=>{
    byId('error').textContent='Load '+name+'.mp4 alongside this page to compare both views.'
    byId('error').hidden=false
  }
  pair.src=name+'.mp4'
  pair.load()
}
for(const btn of clips)btn.onclick=()=>select(btn.dataset.clip,true)
new IntersectionObserver(([entry])=>{
  visible=entry.isIntersecting
  if(!visible)pair.pause()
  else{
    if(intended && film.paused)pair.currentTime=0
    play()
  }
},{threshold:.15}).observe(stage)
select('wake')
