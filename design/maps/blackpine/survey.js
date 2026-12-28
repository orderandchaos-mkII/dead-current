// Department key on the plan, or a photograph or floor within the survey.
const {rooms,frames,photos}=survey
let mode='',stop=0
const pad=n=>String(n).padStart(2,'0')
const names=Object.fromEntries(plan.sectors.map(([id,name])=>[id,name]))
const viewer=$('viewer')
const slideZone=()=>mode==='floor'?rooms[stop].zone:frames[stop][1]
function inspect(id,zone){
  const i=rooms.findIndex(r=>r.id===id||r.doors&&r.title===id)
  if(i<0)choose(zone)
  else show('floor',i)
}
function level(n){return n?'Floor '+n:'Ground'}
function show(which,i){
  const inside=which==='floor'
  const list=inside?rooms:frames
  if(!list.length)return
  const pick=$('find')
  if(mode!==which){
    pick.replaceChildren()
    let group
    for(const [n,row] of list.entries()){
      const area=inside?row.zone:row[1]
      if(!group||group.label[0]!==area){
        group=document.createElement('optgroup')
        group.label=area+'  /  '+names[area]
        pick.append(group)
      }
      const title=inside?(row.address?row.address+' · '+level(row.floor):area+' · Hall')+' / '+row.title:pad(n+1)+'  /  '+row[3]
      group.append(new Option(title,n))
    }
  }
  mode=which
  stop=(i+list.length)%list.length
  pick.value=String(stop)
  const row=list[stop]
  const area=slideZone()
  const img=inside?(row.doors?'stops/':'interiors/')+row.photo:'stops/'+row[0]
  const title=inside?row.title:row[3]
  const photo=photos[img]
  const tag=inside?(row.address?row.address+'  /  '+level(row.floor):'Factory floor'):row[2]
  $('strip').classList.remove('enlarged')
  $('still').hidden=!photo
  $('survey').classList.toggle('withPlan',inside&&!!photo)
  $('survey').classList.toggle('drawOnly',!photo)
  $('details').hidden=!inside
  $('levels').replaceChildren()
  $('film').setAttribute('aria-pressed',String(!inside))
  $('floors').setAttribute('aria-pressed',String(inside))
  $('count').textContent=pad(stop+1)+' / '+pad(list.length)
  livery($('location'),area)
  $('location').textContent=area+'  /  '+names[area]
  $('subject').textContent=title
  $('data').textContent=inside?tag:(row[5][6]?'Blackout':'Dusk')+' · '+['Clear','Overcast','Rain','Storm','Glass','Aurora'][row[5][5]]
  $('caption').textContent=inside?(row.doors?frames.find(f=>f[0]===row.photo)[4]:''):row[4]
  $('caption').hidden=!$('caption').textContent
  if(photo){
    $('shot').alt=title+' in Blackpine Works'
    $('shot').src=photo
  }
  if(inside){
    floorPlan(row)
    const levels=row.address?rooms.filter(f=>f.address===row.address):[]
    if(levels.length>1)for(const f of levels){
      const b=document.createElement('button')
      b.textContent=level(f.floor)
      b.setAttribute('aria-pressed',String(f===row))
      b.onclick=()=>{show('floor',rooms.indexOf(f));$('levels').children[f.floor].focus({preventScroll:true})}
      $('levels').append(b)
    }
  }
  $('levels').hidden=!$('levels').children.length
  const slug=which+'/'+(inside?row.id:row[0])
  try{history.replaceState(null,'','#'+slug)}catch{}
  if(!viewer.open)viewer.showModal()
  viewer.scrollTop=0
}
function floorPlan(f){
  const [w,d]=f.size
  const root=$('drawing')
  const scale=Math.max(.85,Math.max(w,d)/25)
  const dim=m=>Math.round(m*10)/10
  $('room').textContent=f.title
  $('address').textContent=f.address?f.address+' / '+level(f.floor):f.zone+' / '+Math.round(f.eave)+' m eaves'
  $('area').textContent=dim(w)+' × '+dim(d)+' m'
  root.replaceChildren()
  root.setAttribute('viewBox',[-scale,-scale,w+2*scale,d+2*scale].join(' '))
  root.setAttribute('aria-label',f.title+' floor plan in building coordinates')
  const wall='#161d2d'
  const group=(x,y,angle)=>make('g',{transform:'translate('+x+' '+y+') rotate('+angle+')'},root)
  const line=(a,b,tone,thick,parent=root)=>path([a,b],tone,thick,{},parent)
  function fixture([x,y,width,depth,a],name,colour){
    const g=group(x,y,-a*180/Math.PI)
    if(name)make('title',{},g).textContent=name.replaceAll('-',' ')
    rect(-width/2,-depth/2,width,depth,colour,{stroke:wall,'stroke-width':.045*scale},g)
    return g
  }
  function panel([x,y],[nx,ny],kind,gap,width=3){
    const door=kind==='door'
    const g=group(x,y,Math.atan2(nx,-ny)*180/Math.PI)
    if(kind==='print')gap=0
    for(const side of [-1,1])line([side*gap/2,0],[side*(width/2+.01),0],wall,.23*scale,g)
    if(!gap||kind==='inside')return
    const tint=door?'#21733b':kind==='glass'?'#008fff':'#794137'
    line([-gap/2,0],[gap/2,0],tint,.22*scale,g)
    if(door)make('path',{d:'M-.4 -.82H.4L0 -.22Z',transform:'scale('+scale+')',fill:tint},g)
  }
  if(f.doors){
    rect(0,0,w,d,'#ffffff',{},root)
    for(const [x,y,nx,ny,len] of [[0,0,0,-1,w],[0,d,0,1,w],[0,0,-1,0,d],[w,0,1,0,d]]){
      const cut=f.doors.filter(a=>a[3]===nx&&a[4]===ny)
      line([x,y],nx?[x,d]:[w,y],wall,.25*scale)
      for(const [at,z,gap] of cut)panel([at,z],[nx,ny],'door',gap,gap)
    }
  }else{
    for(const [x,y,back] of f.cells)
      rect(x-1.5,y-1.5,3,3,back?'#ebeff8':'#ffffff',{stroke:'#d7dce7','stroke-width':.03},root)
  }
  f.kit.forEach((part,i)=>{
    const name=f.models?.[i]
    fixture(part,name,name==='partition'||name==='door-return'?wall:!name||i===f.kit.length-1?'#546687':'#afbccc')
  })
  if(!f.doors){
    f.equipment.forEach(p=>fixture(p,'Equipment','#546687'))
    f.leaves.forEach(p=>fixture(p,'Door',wall))
    if(f.circulation)drawCirculation(root,f.circulation,f.floor,f.stories)
    else if(f.stair){
      const g=fixture(f.stair,'Stairs','#d0d9eb')
      const [, ,sw,sd]=f.stair
      for(let i=1;i<9;i++)line([-sw/2,sd*(i/9-.5)],[sw/2,sd*(i/9-.5)],'#536280',.049,g)
    }
    for(const [pt,axis,gap] of f.walls)panel(pt,axis,'inside',gap)
    f.edges.forEach(item=>panel(...item))
  }
  for(const [label,[x,y],[a,b]] of f.stock){
    line([x,y],[a,b],'#841238',.069*scale)
    make('circle',{cx:a,cy:b,r:.13*scale,stroke:'#841238',fill:'white','stroke-width':.062*scale},root)
    const dot=make('circle',{cx:x,cy:y,r:.3*scale,fill:'#d10052',stroke:'white','stroke-width':.073*scale},root)
    make('title',{},dot).textContent=label
  }
  const [x,y,tx,ty]=f.camera
  const g=group(x,y,Math.atan2(tx-x,y-ty)*180/Math.PI)
  make('path',{d:'M-.54 .46L0 -.76L.54 .46L0 .24Z',transform:'scale('+scale+')',fill:'#090b13',stroke:'#fff','stroke-width':.09},g)
  const count=new Map()
  for(const [name] of f.stock)count.set(name,(count.get(name)||0)+1)
  $('contents').textContent=[f.doors?.length?f.doors.length+' entrances':'',f.stair?'Stairs':'',
    ...Array.from(count,([name,k])=>name+(k>1?' × '+k:''))].filter(Boolean).join('  ·  ')
  $('contents').hidden=!$('contents').textContent
}
function closeBook(pin=false){
  const area=slideZone()
  choose(area)
  viewer.close()
  if(!pin)return
  const [x,y]=mode==='floor'?rooms[stop].at:frames[stop][5]
  const g=make('g',{id:'pointer','pointer-events':'none'})
  make('circle',{cx:x,cy:y,r:19,fill:'none',stroke:'#090b13','stroke-width':7},g)
  make('circle',{cx:x,cy:y,r:19,fill:'none',stroke:'#ff42ab','stroke-width':4},g)
  make('circle',{cx:x,cy:y,r:4,fill:'#f6f8ff',stroke:'#090b13','stroke-width':1.5},g)
  $('plan').scrollIntoView({block:'center'})
}
function selectMode(which){
  const region=viewer.open?slideZone():Object.keys(tags).find(k=>$('choose'+k).getAttribute('aria-pressed')==='true')
  let index=-1
  if(which==='floor'){
    if(viewer.open&&mode==='photo'){
      const shot=frames[stop]
      index=rooms.findIndex(r=>r.photo===shot[0])
      if(index<0){
        const [x,y]=shot[5]
        const nearest=rooms.filter(r=>r.zone===region).sort((a,b)=>
          Math.hypot(x-a.at[0],y-a.at[1])-Math.hypot(x-b.at[0],y-b.at[1]))[0]
        index=rooms.indexOf(nearest)
      }
    }
    if(index<0)index=rooms.findIndex(r=>r.zone===region)
  }else{
    if(viewer.open&&mode==='floor')index=frames.findIndex(r=>r[0]===rooms[stop].photo)
    if(index<0)index=frames.findIndex(r=>r[1]===region)
  }
  if(!viewer.open||mode!==which)show(which,index)
}
$('access').hidden=!rooms.length
$('tour').textContent=frames.length+' photographs'
$('book').textContent=rooms.length+' floor plans'
$('film').hidden=$('tour').hidden=!frames.length
$('tour').onclick=$('film').onclick=()=>selectMode('photo')
$('book').onclick=$('floors').onclick=()=>selectMode('floor')
$('find').onchange=()=>show(mode,+$('find').value)
$('back').onclick=()=>closeBook()
$('trace').onclick=()=>closeBook(true)
$('prev').onclick=()=>show(mode,stop-1)
$('next').onclick=()=>show(mode,stop+1)
$('zoom').onclick=()=>{
  const zoom=$('strip').classList.toggle('enlarged')
  $('zoom').setAttribute('aria-label',zoom?'Return to survey':'Enlarge photograph')
}
viewer.oncancel=e=>{
  e.preventDefault()
  if($('strip').classList.contains('enlarged'))$('zoom').click()
  else closeBook()
}
viewer.addEventListener('keydown',e=>{
  if(e.target.tagName==='SELECT'||!['ArrowRight','ArrowLeft'].includes(e.key))return
  e.preventDefault()
  show(mode,stop+(e.key==='ArrowRight'?1:-1))
})
function openFragment(){
  const [part,name]=location.hash.slice(1).split('/')
  if(Object.hasOwn(tags,part)){choose(part,false);return}
  const index=part==='floor'?rooms.findIndex(r=>r.id===name):part==='photo'?frames.findIndex(r=>r[0]===name):-1
  if(index>=0)show(part,index)
}
window.addEventListener('hashchange',openFragment)
openFragment()
