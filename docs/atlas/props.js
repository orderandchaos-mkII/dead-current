'use strict'
Field.props=function(params){
  const {$,$$,icon,square,clamp,show}=Field
  const models=StreetKit.models
  const groups={retro_review:'New · Retro-Noir Review',transit:'Transit',boundaries:'Boundaries',fleet:'Motor pool',works:'Civil works',
    green:'Vegetation',links:'Wall & fence fittings',utilities:'Utilities',grid:'Power grid',
    flood:'Flood control',alley:'High Street',freight:'Freight',holdings:'Smallholdings',elevation:'Façades',
    harbour:'Harbour',siding:'Railway',parish:'Parish',signal:'Signal',kerb:'Street cleaning',check:'Curfew'}
  const content=`<div class="object-stage">
    <div class="projection">
      <canvas id="model" tabindex="0" aria-label="3D model. Drag or use the arrow keys to rotate. R resets the view."></canvas>
      <div class="cross top"></div><div class="cross bottom"></div>
      <div class="print-no tag"></div><div class="print-angle tag"></div>
      <button class="opener" id="lid" hidden></button>
      <div class="orbits">
        ${square('anticlockwise','prev','Turn left')}
        <button id="rotate" aria-pressed="false">${icon('repeat')} Spin</button>
        ${square('clockwise','next','Turn right')}
        <i></i>
        ${square('smaller','minus','Zoom out')}${square('larger','plus','Zoom in')}
        ${square('neutral','undo','Reset model')}
      </div>
    </div>
    <div class="object-copy">
      <div><div class="tag green" id="family"></div><h2></h2>
      <p id="prop-note"></p></div>
      <div class="measure"><span class="tag">Width × depth × height</span><b id="size"></b><small></small></div>
    </div>
    </div>
    <aside class="support">
      <button class="go-detail" id="prop-topology">${icon('mesh')} Compare topology ${icon('next')}</button>
      <section><h3 class="tag">${icon('map')} In the districts</h3><div id="prop-places" class="stations"></div></section>
      <section class="concept"><h3 class="tag">${icon('layers')} Concept sheet</h3>
        <button id="sheet"><img alt=""><span>${icon('full')}</span></button>
      </section>
    </aside>`
  let frame=0,yaw,pitch,m,spin=false,scale=1,lift=0,goal=0,pointer=null,fast=false,then=0,again
  const deck=Field.shelf({type:'props',name:'Prop viewer',items:models,groups,params,first:'saloon-86',content,
    thumb:()=>'<canvas width="232" height="154" aria-hidden="true"></canvas>',selected})
  const canvas=$('#model'),boot=$('#lid')
  const thumbs=new IntersectionObserver(rows=>{
    for(const row of rows){
      if(!row.isIntersecting)continue
      const el=row.target,item=models[el.parentElement.dataset.id]
      Model.paint(el,item,...item.view,0,true)
      thumbs.unobserve(el)
    }
  },{root:$('#collection'),rootMargin:'100px 0px'})
  for(const item of $$('#collection canvas'))thumbs.observe(item)
  function paint(time){
    frame=0
    const dt=clamp(time-then,0,60)
    then=time
    if(spin)yaw=(yaw-dt*.031+360)%360
    if(lift!==goal)lift+=clamp(goal-lift,-dt/360,dt/360)
    const moving=spin||lift!==goal||pointer||fast
    const w=canvas.clientWidth,h=canvas.clientHeight
    if(!w||!h)return
    const ratio=Math.min(moving?1:2,(moving?710:1680)/Math.max(w,h))
    const width=Math.round(w*ratio),height=Math.round(h*ratio)
    if(width!==canvas.width||height!==canvas.height){canvas.width=width;canvas.height=height}
    Model.paint(canvas,m,yaw,pitch,lift,false,scale)
    $('.print-angle').textContent=Field.pad(Math.round((yaw%360+360)%360)%360,3)+'° / '+Math.round(pitch)+'°'
    if(spin||goal!==lift)update()
  }
  function update(){if(!frame)frame=requestAnimationFrame(paint)}
  function animate(value){
    spin=value
    $('#rotate').setAttribute('aria-pressed',spin)
    $('#rotate').innerHTML=spin?icon('pause')+' Pause':icon('repeat')+' Spin'
    update()
  }
  function reset(){
    ;[yaw,pitch]=m.view
    pointer=null;scale=1
    fast=false;animate(false)
    $('#smaller').disabled=$('#larger').disabled=false
  }
  function selected(item,id,save){
    m=item
    $('.object-copy h2').textContent=m.title
    $('#family').textContent=groups[m.group]
    $('#prop-note').textContent=m.note
    $('#prop-topology').onclick=()=>Field.go('topology',{id:'street-works-'+id})
    $('.print-no').textContent='SW / '+Field.pad(Object.keys(models).indexOf(id)+1,3)
    canvas.setAttribute('aria-label',m.title+' in 3D. Drag or use the arrow keys to rotate. R resets the view.')
    const {dims,faces}=Model.model(m)
    $('#size').textContent=[dims[0],dims[2],dims[1]].map(n=>n.toFixed(2)).join(' × ')+' m'
    $('.measure small').textContent=faces.length.toLocaleString('en-GB')+' triangles'
    const plate=$('#sheet img')
    plate.src=m.group==='retro_review'?'ink/retro_review.svg':'ink/'+m.group+'.webp'
    plate.alt=groups[m.group]+' concept sheet'
    $('#prop-places').innerHTML=deck.stations(Placements.props[id])
    $('#prop-places').closest('section').hidden=!Placements.props[id]?.length
    boot.hidden=!m.hinge
    lift=goal=0
    boot.setAttribute('aria-pressed','false')
    boot.textContent='Open boot'
    save();reset()
  }
  function turn(delta,rise=0){
    if(spin)animate(false)
    yaw+=delta;pitch=clamp(pitch+rise,-13,79)
    update()
  }
  function focus(factor){
    scale=clamp(scale*factor,.55,3)
    $('#smaller').disabled=scale===.55;$('#larger').disabled=scale===3
    fast=true;clearTimeout(again);again=setTimeout(()=>{fast=false;update()},150);update()
  }
  $('#anticlockwise').onclick=()=>turn(-45)
  $('#clockwise').onclick=()=>turn(45)
  $('#larger').onclick=()=>focus(1.2)
  $('#smaller').onclick=()=>focus(1/1.2)
  $('#rotate').onclick=()=>animate(!spin)
  $('#neutral').onclick=reset
  $('#sheet').onclick=()=>{const img=$('#sheet img');show(img.src,img.alt)}
  boot.onclick=()=>{
    goal=1-goal
    if(matchMedia('(prefers-reduced-motion:reduce)').matches)lift=goal
    boot.setAttribute('aria-pressed',!!goal)
    boot.textContent=goal?'Close boot':'Open boot'
    update()
  }
  canvas.onpointerdown=e=>{
    if(e.button!==0||pointer)return
    canvas.setPointerCapture(e.pointerId)
    pointer=e;animate(false)
  }
  canvas.onpointermove=e=>{
    if(!pointer||pointer.pointerId!==e.pointerId)return
    turn((pointer.clientX-e.clientX)*.58,(e.clientY-pointer.clientY)*.36)
    pointer=e
  }
  canvas.onlostpointercapture=()=>{pointer=null;update()}
  canvas.onkeydown=e=>{
    if(e.key.toLowerCase()==='r')reset()
    if(e.key==='+'||e.key==='=')focus(1.2)
    if(e.key==='-')focus(1/1.2)
    if(e.key.startsWith('Arrow')){
      e.preventDefault()
      turn(e.key==='ArrowLeft'?-15:e.key==='ArrowRight'?15:0,e.key==='ArrowUp'?7:e.key==='ArrowDown'?-7:0)
    }
  }
  deck.on(canvas,'wheel',e=>{
    if(e.ctrlKey||matchMedia('(max-width:760px)').matches)return
    e.preventDefault();focus(Math.exp(-clamp(e.deltaY,-125,125)*.002))
  },{passive:false})
  const watch=new ResizeObserver(update)
  watch.observe(canvas)
  deck.start()
  return {stop(){deck.stop();thumbs.disconnect();watch.disconnect();clearTimeout(again);cancelAnimationFrame(frame)}}
}
