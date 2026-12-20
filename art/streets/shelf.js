'use strict'
;(()=>{
  const $=id=>document.getElementById(id)
  const groups={retro_review:'New · Retro-Noir Review',transit:'Transit',boundaries:'Boundaries',fleet:'Motor pool',works:'Civil works',green:'Vegetation',links:'Joints',utilities:'Utilities',grid:'Power grid',flood:'Flood control',alley:'High Street',freight:'Freight',holdings:'Smallholdings',elevation:'Façades',harbour:'Harbour',siding:'Railway',parish:'Parish',signal:'Signal',kerb:'Street cleaning',check:'Curfew'}
  const list=Object.keys(StreetKit.models),items=Object.values(StreetKit.models)
  const serial=i=>String(i+1).padStart(2,'0')
  const stage=$('stage'),boot=$('lid')
  const clamp=(v,a,b)=>Math.min(b,Math.max(a,v))
  let id=0,yaw=0,pitch=0,lift=0,goal=0,move,frame=0
  function paint(){
    frame=0
    const scale=Math.min(2,1550/stage.clientWidth)
    const w=Math.round(stage.clientWidth*scale),h=Math.round(stage.clientHeight*scale)
    if(!w||!h)return
    if(stage.width!==w||stage.height!==h){stage.width=w;stage.height=h}
    Model.paint(stage,items[id],yaw,pitch,lift)
  }
  function refresh(){if(!frame)frame=requestAnimationFrame(paint)}
  function reset(){[yaw,pitch]=items[id].view;refresh()}
  function button(parent,label,act){
    const el=document.createElement('button')
    parent.append(el);el.textContent=label;el.onclick=act
    return el
  }
  function select(i,scroll=false){
    id=(i+items.length)%items.length
    const m=items[id],group=m.group
    const {faces,dims}=Model.model(m)
    document.title=m.title+' · Street Works'
    $('title').textContent=m.title
    $('note').textContent=m.note
    $('number').textContent='SW / '+serial(id)
    $('family').textContent=groups[group]
    $('index').textContent=serial(id)+' / '+items.length
    $('numbers').innerHTML=`${faces.length.toLocaleString('en-GB')} triangles<br>${[dims[0],dims[2],dims[1]].map(n=>n.toFixed(2)).join(' × ')} m`
    for(const image of [$('concept'),$('folio')]){
      image.src=group==='retro_review'?'concepts/retro_review.svg':'concepts/'+group+'.png'
      image.alt=groups[group]+' concept sheet'
    }
    $('set').textContent=groups[group]
    $('picks').replaceChildren()
    items.forEach((a,j)=>{
      $('grid').children[j].setAttribute('aria-pressed',j===id)
      if(a.group!==group)return
      const b=button($('picks'),a.title,()=>select(j))
      const n=document.createElement('small');n.textContent=serial(j)
      b.prepend(n)
      b.setAttribute('aria-pressed',j===id)
    })
    for(const el of $('groups').children)el.setAttribute('aria-pressed',el.dataset.group===group)
    $('count').textContent=$('picks').childElementCount+' meshes'
    boot.hidden=!m.hinge
    boot.textContent='Open boot'
    boot.setAttribute('aria-pressed','false')
    lift=goal=0
    if(location.hash!=='#'+list[id])history.replaceState(null,'','#'+list[id])
    if(scroll)window.scrollTo(0,0)
    reset()
  }
  function fromHash(){select(Math.max(0,list.indexOf(location.hash.slice(1))))}
  function turn(a,b=0){yaw+=a;pitch=clamp(pitch+b,-14,69);refresh()}
  boot.onclick=()=>{
    goal=1-goal
    boot.textContent=goal?'Close boot':'Open boot'
    boot.setAttribute('aria-pressed',!!goal)
    if(matchMedia('(prefers-reduced-motion: reduce)').matches){lift=goal;refresh();return}
    const start=performance.now(),from=lift,finish=goal
    function animate(t){
      if(finish!==goal)return
      const u=clamp((t-start)/365,0,1)
      lift=from+(finish-from)*u*u*(3-2*u);refresh()
      if(u<1)requestAnimationFrame(animate)
    }
    requestAnimationFrame(animate)
  }
  for(const [group,title] of Object.entries(groups)){
    const btn=button($('groups'),title,()=>select(items.findIndex(m=>m.group===group)))
    btn.dataset.group=group
  }
  items.forEach((m,j)=>{
    const el=button($('grid'),'',()=>select(j,true))
    const preview=document.createElement('canvas')
    preview.width=420;preview.height=295
    const tag=document.createElement('span')
    tag.textContent=serial(j)+'　'+m.title
    el.append(preview,tag)
    Model.paint(preview,m,m.view[0],m.view[1],0,true)
  })
  $('total').textContent=items.length+' meshes · '+Object.keys(groups).length+' sheets'
  $('prev').onclick=()=>select(id-1)
  $('forward').onclick=()=>select(id+1)
  $('back').onclick=()=>turn(-45)
  $('next').onclick=()=>turn(45)
  $('reset').onclick=reset
  $('enlarge').onclick=$('drawing').onclick=()=>$('zoom').showModal()
  $('zoom').onclick=()=>$('zoom').close()
  stage.onpointerdown=e=>{stage.setPointerCapture(e.pointerId);move=e}
  stage.onpointermove=e=>{
    if(!move||move.pointerId!==e.pointerId)return
    turn((move.clientX-e.clientX)*.61,(e.clientY-move.clientY)*.38);move=e
  }
  stage.onlostpointercapture=()=>{move=undefined}
  window.addEventListener('keydown',e=>{
    if($('zoom').open||e.ctrlKey||e.metaKey||e.altKey)return
    if(e.key.toLowerCase()==='r')reset()
    if(!e.key.startsWith('Arrow'))return
    if(document.activeElement===stage){
      e.preventDefault()
      turn(e.key==='ArrowLeft'?-12:e.key==='ArrowRight'?12:0,e.key==='ArrowUp'?6:e.key==='ArrowDown'?-6:0)
    }else if(['ArrowLeft','ArrowRight'].includes(e.key))select(id+(e.key==='ArrowLeft'?-1:1))
  })
  window.addEventListener('hashchange',fromHash)
  new ResizeObserver(refresh).observe(stage)
  fromHash()
})()
