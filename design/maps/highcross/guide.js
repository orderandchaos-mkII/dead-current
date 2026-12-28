'use strict'
const $=id=>document.getElementById(id)
const {frames,lots,spawns,exits,routes}=survey
const precincts=['North Steps','Infirmary','Civic Offices','Station','Market','Heat Works']
const ink='#090b13',paper='#f6f8ff',rubine='#d10052',pink='#ff42ab',acid='#b1fc1a',electric='#008fff'
const tabs=[pink,acid,rubine,electric,acid,rubine]
const tabFor=address=>tabs[address.charCodeAt(0)-65]
const alternatives=survey.entryNames
const num=n=>String(n).padStart(2,'0')
const title=s=>s.replace(/-/g,' ').replace(/^\w/,c=>c.toUpperCase())
const el=(parent,type,txt,fn)=>{
  const item=document.createElement(type)
  if(txt)item.textContent=txt
  if(fn)item.onclick=fn
  parent.append(item)
  return item
}
const on=(id,fn)=>$(id).onclick=fn
const press=(b,yes)=>b.setAttribute('aria-pressed',String(yes))
const pick=code=>lots.find(l=>l.address===code)
let active=0,building=pick('C01'),floor=0,route=-1,mode='',pin=false
const rooms=lots.flatMap(b=>b.floors.map((f,n)=>({b,f,n,id:b.address+'-'+n})))
let interior=-1
const thumbs=[]
let chapter
for(const [i,[id,section,key,name]] of frames.entries()){
  if(section!==chapter){
    chapter=section
    el($('roll'),'h3',section)
  }
  const b=el($('roll'),'button','',()=>{
    showShot(i)
    if(matchMedia('(max-width:800px)').matches)$('enlarge').scrollIntoView({block:'start'})
  })
  b.style.setProperty('--tab',tabFor(key))
  const img=el(b,'img')
  img.alt='';img.loading='lazy';img.src=survey.photos[id]
  const line=el(b,'span')
  el(line,'small',num(i+1))
  line.append(name)
  thumbs.push(b)
}
$('total').textContent=frames.length+' views'
function showShot(i){
  active=(i+frames.length)%frames.length
  const [id,section,key,name,note]=frames[active]
  const [address,level]=key.split('.')
  const where=id==='below'?'Subway':level===undefined?'Street':address+' · '+(level==='0'?'Ground':'Floor '+level)
  $('position').style.setProperty('--tab',tabFor(address))
  $('position').textContent=[num(active+1)+' / '+num(frames.length),section,where].join('   /   ')
  $('scene').alt=name
  $('scene').src=survey.photos[id]
  $('title').textContent=name
  $('caption').textContent=note
  thumbs.forEach((b,j)=>b.setAttribute('aria-current',String(j===active)))
  const b=thumbs[active],roll=$('roll')
  if(b.offsetTop<roll.scrollTop+45 || b.offsetTop+b.offsetHeight>roll.scrollTop+roll.clientHeight)
    roll.scrollTop=b.offsetTop-45
  if($('lightbox').open){
    $('large').alt=name
    $('large').src=survey.photos[id]
    $('info').textContent=num(active+1)+'   /   '+name
  }
  bookmark()
}
function switchTo(m){
  mode=m
  for(const id of ['photos','plan']){
    $(id).hidden=id!==mode
    press($(id==='photos'?'openPhotos':'openPlan'),id===mode)
  }
  if(mode==='plan'){floorPlan();paint()}
  else showShot(active)
}
function locate(){
  const [key,n]=frames[active][2].split('.')
  building=pick(key)
  floor=Number(n||0)
  pin=true
  route=-1
  $('routes').value='-1'
  switchTo('plan')
  const [x,z]=frames[active][5]
  const cx=building.x,cz=building.z
  zoomTo((cx+x)/2,(cz+z)/2,Math.min(5,380/(Math.max(Math.abs(x-cx),Math.abs(z-cz))+40)))
  if(matchMedia('(max-width:800px)').matches)$('map').scrollIntoView({block:'center'})
}
on('openPhotos',()=>switchTo('photos'))
on('openPlan',()=>switchTo('plan'))
on('locate',locate)
function showRoom(index){
  interior=(index+rooms.length)%rooms.length
  const {b,n,id,f}=rooms[interior]
  $('large').alt=b.address+' · '+f.title
  $('large').src=survey.photos[id]
  $('info').textContent=[(interior+1)+' / '+rooms.length,b.address,n?'Floor '+n:'Ground',f.title].join('   /   ')
  if(!$('lightbox').open)$('lightbox').showModal()
  bookmark()
}
function nextImage(by){
  if(interior>=0)showRoom(interior+by)
  else showShot(active+by)
}
on('inside',()=>showRoom(rooms.findIndex(r=>r.b===building&&r.n===floor)))
$('lightbox').addEventListener('close',()=>{
  if(interior<0||$('lightbox').open)return
  const {b,n}=rooms[interior]
  interior=-1
  const moved=b!==building
  building=b
  floor=n
  pin=false
  floorPlan()
  if(moved)centre()
  else paint()
})
for(const id of ['prev','left'])on(id,()=>nextImage(-1))
for(const id of ['next','right'])on(id,()=>nextImage(1))
on('enlarge',()=>{$('lightbox').showModal();showShot(active)})
on('close',()=>$('lightbox').close())
$('large').onclick=()=>$('lightbox').close()
document.addEventListener('keydown',e=>{
  if((mode!=='photos'&&interior<0)||e.altKey||e.ctrlKey||e.metaKey)return
  if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
    nextImage(e.key==='ArrowLeft'?-1:1)
    e.preventDefault()
  }
})
let startX=0
for(const id of ['scene','large']){
  $(id).addEventListener('touchstart',e=>{startX=e.touches[0].clientX},{passive:true})
  $(id).addEventListener('touchend',e=>{
    const drag=startX-e.changedTouches[0].clientX
    if(Math.abs(drag)>65)nextImage(Math.sign(drag))
  },{passive:true})
}

$('count').textContent=lots.length+' buildings  /  '+lots.reduce((a,l)=>a+l.floors.length,0)+' floors'
for(const [i,name] of precincts.entries()){
  const g=el($('places'),'optgroup')
  g.label=num(i+1)+'   '+name
  for(const b of lots.filter(l=>l.address.charCodeAt(0)===65+i))
    el(g,'option',b.address+'   /   '+b.name).value=b.address
}
function selectBuilding(b,focus=true){
  pin=false
  building=b
  floor=0
  floorPlan()
  if(focus)centre()
  else paint()
}
$('places').onchange=()=>selectBuilding(pick($('places').value))
on('find',()=>{
  centre()
  if(matchMedia('(max-width:800px)').matches)$('map').scrollIntoView({block:'center'})
})
function centre(){zoomTo(building.x,building.z,5.2)}
el($('routes'),'option','All '+spawns.length+' starts').value=-1
for(const [i,name] of alternatives.entries())el($('routes'),'option',num(i+1)+'   /   '+name).value=i
function trace(i){
  route=i
  $('routes').value=i
  if(i>=0)pin=false
  zoomTo(0,0,1)
}
$('routes').onchange=()=>trace(Number($('routes').value))
const length=points=>Math.round(points.slice(1).reduce((n,[x,y],i)=>n+Math.hypot(x-points[i][0],y-points[i][1]),0))
function lengths(){
  const box=$('lengths')
  box.replaceChildren()
  if(route<0)return
  for(const [i,name] of ['Direct','Side streets'].entries())
    el(box,'span',name+'  '+length(routes[2*route+i])+' m')
}

// North stays up when changing floor. Coordinates are measured from the
// NW corner of the occupied portion, including the open door leaves.
function svg(parent,type,attributes={},text=''){
  const n=document.createElementNS('http://www.w3.org/2000/svg',type)
  for(const [k,v] of Object.entries(attributes))n.setAttribute(k,v)
  if(text)n.textContent=text
  parent.append(n)
  return n
}
const shape=(p,d,fill,stroke='none',width=.05)=>svg(p,'path',{d,fill,stroke,'stroke-width':width})
const textAt=(p,x,y,text,fill='#384565',size=.58)=>svg(p,'text',{x,y,fill,'font-size':size,'font-family':'Overpass,monospace'},text)
function floorPoint(b,x,z){
  const c=Math.cos(b.theta),s=Math.sin(b.theta),u=x-b.x,v=z-b.z
  return [b.w/2+u*c+v*s,b.d/2+v*c-u*s]
}
function entrances(root,scale){
  $('passage').hidden=floor!==0
  const list=$('sills')
  list.replaceChildren()
  if(floor)return
  const followers=['No Horror','Night Operator','Night Operator and Toll Collector']
  const marks=svg(root,'g',{class:'markers'})
  for(const [i,[x,z,width,gate,nx,nz]] of building.doors.entries()){
    const letter=String.fromCharCode(65+i)
    const side=['North','North-east','East','South-east','South','South-west','West','North-west'][(8+Math.round(Math.atan2(nx,-nz)*4/Math.PI))%8]
    const [u,v]=floorPoint(building,x+nx*1.53,z+nz*1.53)
    const badge=svg(marks,'g',{transform:'translate('+u+' '+v+')'})
    svg(badge,'circle',{r:.75*scale,fill:'#17552c'})
    textAt(badge,0,.38*scale,letter,'white',scale*1.11).setAttribute('text-anchor','middle')
    const row=el(list,'button')
    el(row,'b',letter)
    const label=el(row,'span',side+(gate>=0?' shutter':' door'))
    el(label,'small',width.toFixed(2)+' m')
    el(row,'span',followers[building.access[i]])
    const mark=()=>{
      for(const r of list.children)press(r,row===r)
      for(const g of marks.children)g.classList.toggle('selected',g===badge)
    }
    row.onclick=mark
    row.onpointerenter=mark
    row.onfocus=mark
    badge.onclick=mark
    badge.onpointerenter=mark
    if(!i)mark()
    else press(row,false)
  }
}
function floorPlan(){
  $('places').style.setProperty('--tab',tabFor(building.address))
  $('places').value=building.address
  $('levels').replaceChildren()
  for(const [i] of building.floors.entries()){
    const b=el($('levels'),'button',i?'Floor '+i:'Ground',()=>{
      floor=i
      floorPlan()
      $('levels').children[i].focus({preventScroll:true})
      paint()
    })
    press(b,floor===i)
  }
  const f=building.floors[floor]
  const [w,d]=f.size
  $('room').textContent=f.title
  $('preview').src=survey.photos[building.address+'-'+floor]
  $('inside').setAttribute('aria-label','See inside '+building.address+' · '+f.title)
  $('details').textContent=f.front+' + '+f.back+'   /   '+(f.cells.length*9)+' m²   /   '+f.stock.length+(f.stock.length===1?' search site':' search sites')
  const dest=$('drawing')
  dest.replaceChildren()
  const root=svg(dest,'svg',{viewBox:[-2.8,-2.8,w+5.6,d+6.8].join(' '),role:'img','aria-label':f.title+' floor plan in building coordinates'})
  for(const [x,y,rear] of f.cells)
    svg(root,'rect',{x:x-1.5,y:y-1.5,width:3,height:3,fill:rear?'#ebeff8':'#ffffff',stroke:'#d7dce7','stroke-width':.025})
  function fixture([x,y,width,depth,a],name,fill='#afbece',stroke='#5d6c82'){
    const g=svg(root,'g',{transform:'translate('+x+' '+y+') rotate('+(-a*180/Math.PI)+')'})
    svg(g,'title',{},title(name))
    svg(g,'rect',{x:-width/2,y:-depth/2,width,height:depth,stroke,fill,'stroke-width':.065})
    return g
  }
  f.kit.forEach((r,i)=>{
    const name=f.models[i]
    const wall=name==='partition'||name==='door-return'
    fixture(r,name,wall?'#1b2233':'#afbece',wall?'#1b2233':'#5d6c82')
  })
  f.equipment.forEach(r=>fixture(r,'Equipment','#546687'))
  f.leaves.forEach(r=>fixture(r,'Inside door','#334569'))
  if(f.circulation)drawCirculation(root,f.circulation,floor,building.floors.length)
  else if(f.stair){
    const g=fixture(f.stair,'Stairs','#d0d9eb','#425571')
    const [, ,width,depth]=f.stair
    for(let j=1;j<9;j++)shape(g,'M'+(-width/2)+' '+(depth*(j/9-.5))+'h'+width,'none','#536280',.046)
    shape(g,'M0 .84v-1.68 M-.22 -.48L0 -.84L.22 -.48','none','#24344e',.09)
  }
  function edge([x,y],[nx,ny],kind,gap){
    const g=svg(root,'g',{transform:'translate('+x+' '+y+') rotate('+Math.atan2(nx,-ny)*180/Math.PI+')'})
    const side=1.5-gap/2
    if(gap===0 || kind==='print')shape(g,'M-1.51 0H1.51','none','#161d2d',.22)
    else shape(g,'M-1.51 0h'+(side+.01)+' M1.51 0h-'+(side+.01),'none','#161d2d',.22)
    if(kind==='door'){
      shape(g,'M-.33 -.81H.33L0 -.28Z','#21733b')
      shape(g,'M'+(-gap/2)+' 0h'+gap,'none','#21733b',.105)
    }else if(kind==='glass'||kind==='boards'){
      const path=shape(g,'M'+(-gap/2)+' 0h'+gap,'none',kind==='glass'?'#008fff':'#794137',.2)
      if(kind==='boards')path.setAttribute('stroke-dasharray','.19 .065')
    }
  }
  f.walls.forEach(([at,axis,gap])=>edge(at,axis,'inside',gap))
  f.edges.forEach(row=>edge(...row))
  for(const [i,[x,y],[u,v]] of f.stock){
    const g=svg(root,'g',{})
    svg(g,'title',{},survey.stock[i])
    shape(g,'M'+u+' '+v+'L'+x+' '+y,'none','#841238',.054)
    svg(g,'circle',{cx:u,cy:v,r:.105,fill:'#f6f8ff',stroke:'#841238','stroke-width':.052})
    svg(g,'circle',{cx:x,cy:y,r:.235,fill:'#d10052',stroke:'#f6f8ff','stroke-width':.064})
  }
  const scale=Math.max(.88,Math.max(w,d)/26)
  shape(root,'M0 '+(d+3)+'h3','none','#090b13',.12)
  for(const x of [0,3])shape(root,'M'+x+' '+(d+2.79)+'v.42','none','#090b13',.12)
  textAt(root,3.38,d+3.25,'3 m','#141e31',.85*scale)
  const arrowAt=w-1.65*scale
  const north=textAt(root,arrowAt,d+3.25,'N ↑','#141e31',.85*scale)
  north.setAttribute('transform','rotate('+(-building.theta*180/Math.PI)+' '+arrowAt+' '+(d+3.25)+')')
  entrances(root,scale)
  // The exact standing point and eye direction in the room photograph.
  // When tracing a gallery shot, show the photographer's position instead.
  const [,,key,,,[x,z,tx,tz]]=frames[active]
  const gallery=pin&&key===building.address+'.'+floor
  const [a,b,c,e]=gallery?[...floorPoint(building,x,z),...floorPoint(building,tx,tz)]:f.camera
  const arrow=svg(root,'g',{class:'camera',transform:'translate('+a+' '+b+') rotate('+Math.atan2(c-a,b-e)*180/Math.PI+') scale('+scale+')'})
  svg(arrow,'title',{},gallery?'Return to photograph':'See inside '+f.title)
  shape(arrow,'M-.54 .47L0 -.78L.54 .47L0 .24Z','#090b13','#fff',.105)
  arrow.onclick=()=>gallery?switchTo('photos'):$('inside').click()
  const list=$('finds')
  list.hidden=!f.stock.length
  list.querySelector('summary').textContent='Search sites ('+f.stock.length+')'
  const counts=new Map()
  for(const [i] of f.stock){
    const name=survey.stock[i]
    counts.set(name,(counts.get(name)||0)+1)
  }
  const ul=list.querySelector('ul')
  ul.replaceChildren()
  for(const [name,n] of counts)el(ul,'li',n===1?name:name+' × '+n)
  const related=frames.map((p,i)=>[p[2],i]).filter(([k])=>k===building.address+'.'+floor||(!floor&&k===building.address))
  $('related').hidden=!related.length
  if(related.length)on('related',()=>{
    active=(related.find(([,i])=>i>active)||related[0])[1]
    switchTo('photos')
    if(matchMedia('(max-width:800px)').matches)$('photos').scrollIntoView()
  })
  bookmark()
}

// North-up survey, 400 × 416 cells at 2.125 metres per cell.
const sheetWidth=850,sheetHeight=884
const sheet=new Image()
const map=$('map'),pen=map.getContext('2d')
let X=0,Z=0,zoom=1,W=0,H=0,scale=1
let marks=[]
const view=(x,z)=>[(x-X)*scale+W/2,(z-Z)*scale+H/2]
const world=(x,y)=>[(x-W/2)/scale+X,(y-H/2)/scale+Z]
const limit=(v,edge)=>Math.min(edge,Math.max(-edge,v))
function zoomTo(x,z,k){
  zoom=Math.min(12,Math.max(1,k))
  X=limit(x,sheetWidth*.5*(1-1/zoom))
  Z=limit(z,sheetHeight*.5*(1-1/zoom))
  paint()
}
function zoomAt(k,x=W/2,y=H/2){
  const [u,v]=world(x,y)
  const factor=Math.min(12,Math.max(1,k*zoom))/zoom
  zoomTo(u+(X-u)/factor,v+(Z-v)/factor,zoom*factor)
}
function text(x,y,name,col=paper,bg=ink,align='center',font='bold 12px Overpass,monospace'){
  pen.font=font
  const w=pen.measureText(name).width
  const left=align==='center'?x-w/2:align==='left'?x:x-w
  if(bg){
    pen.fillStyle=bg
    pen.fillRect(left-5,y-10,w+10,20)
  }
  pen.fillStyle=col
  pen.textAlign=align
  pen.textBaseline='middle'
  pen.fillText(name,x,y+1)
}
function path(points,color,width=1,dash=[]){
  pen.strokeStyle=color
  pen.lineWidth=width
  pen.setLineDash(dash)
  pen.beginPath()
  for(const [x,y] of points)pen.lineTo(x,y)
  pen.stroke()
  pen.setLineDash([])
}
function dot(x,y,r,fill,stroke){
  pen.beginPath();pen.arc(x,y,r,0,Math.PI*2)
  pen.fillStyle=fill;pen.fill()
  if(stroke){pen.strokeStyle=stroke;pen.lineWidth=2;pen.stroke()}
}
function paint(){
  if(mode!=='plan')return
  lengths()
  $('here').hidden=!pin
  W=map.clientWidth;H=map.clientHeight
  if(!W||!H)return
  const res=Math.min(3,window.devicePixelRatio||1)
  if(map.width!==Math.round(W*res)||map.height!==Math.round(H*res)){
    map.width=Math.round(W*res);map.height=Math.round(H*res)
  }
  pen.setTransform(res,0,0,res,0,0)
  scale=Math.min((W-24)/sheetWidth,(H-42)/sheetHeight)*zoom
  pen.fillStyle=ink;pen.fillRect(0,0,W,H)
  const [left,top]=view(-sheetWidth/2,-sheetHeight/2)
  if(sheet.naturalWidth)pen.drawImage(sheet,left,top,sheetWidth*scale,sheetHeight*scale)
  const [west,north]=view(-416,-420)
  const [east,south]=view(416,420)
  path([...survey.perimeter,survey.perimeter[0]].map(p=>view(...p)),'#91a2bfba',1.2)
  const cell=scale<2?100:25
  const [x0,z0]=world(0,0),[x1,z1]=world(W,H)
  for(let i=Math.floor(x0/cell);i<Math.ceil(x1/cell);i++){
    const [x]=view(cell*i,0)
    path([[x,0],[x,H]],'#9cb4ff19',.8)
  }
  for(let i=Math.floor(z0/cell);i<Math.ceil(z1/cell);i++){
    const y=view(0,cell*i)[1]
    path([[0,y],[W,y]],'#9cb4ff19',.8)
  }
  marks=[]
  const wide=west>140 && east<W-140 && zoom<1.35
  for(const b of lots){
    const [cx,cy]=view(b.x,b.z)
    const w=b.w*scale,d=b.d*scale,x=-w/2,y=-d/2
    const selected=b===building,tab=tabFor(b.address)
    pen.save()
    pen.translate(cx,cy)
    pen.rotate(b.theta)
    if(selected){
      pen.fillStyle=tab;pen.fillRect(x,y,w,d)
      pen.lineWidth=2;pen.strokeStyle=ink;pen.strokeRect(x,y,w,d)
      pen.strokeStyle=paper;pen.lineWidth=1.4;pen.strokeRect(x-2,y-2,w+4,d+4)
    }else if(scale>1.6){
      pen.strokeStyle='#c5cde3';pen.lineWidth=1;pen.strokeRect(x,y,w,d)
    }
    pen.restore()
    if(scale>2){
      for(const [dx,dz,, ,nx,nz] of b.doors){
        const ends=[-1,1].map(dir=>view(dx+dir*nz,dz-dir*nx))
        path(ends,ink,6)
        path(ends,acid,3)
      }
    }
    if(scale>2.8 && w>33)text(cx,cy,b.address,selected&&tab===rubine?paper:ink,selected?tab:'#d7dfed')
    else if(b.room!==null&&route<0){
      if(wide){
        const side=b.x<0?-1:1
        const end=side<0?west-8:east+8
        const y2=cy+(b.address==='C03'?20:0)
        const line=[[cx,cy],[end-side*20,cy],[end,y2]]
        path(line,ink,3);path(line,selected?tab:paper)
        text(end+side*4,y2,b.name,selected&&tab!==rubine?ink:paper,selected?tab:ink,side<0?'right':'left','12px Inter,Arial')
      }
      if(!selected)dot(cx,cy,3.5,ink,paper)
    }
  }
  if(route>=0){
    for(const n of [0,1]){
      const points=routes[route*2+n].map(p=>view(...p))
      pen.lineJoin='round'
      if(!n)path(points,ink,5.3)
      path(points,n?'#008fff':pink,3,n?[6,5]:[])
    }
  }
  for(const [i,[x,z]] of spawns.entries()){
    const [cx,cy]=view(x,z),picked=route===i
    dot(cx,cy,10,picked?pink:ink,picked?ink:paper)
    text(cx,cy,String(i+1),picked?ink:paper,null)
    marks.push([cx,cy,'Start '+(i+1)+' / '+alternatives[i],i])
  }
  for(const [x,z,name] of exits){
    const [cx,cy]=view(x,z)
    text(cx,cy,'↗',ink,acid,'center','bold 15px Arial')
    marks.push([cx,cy,name,-1])
    if(wide||zoom>1.7){
      const leftOf=cx>W/2
      const upper=Math.abs(z)>380 && wide
      const offset=upper?(z<0?24:-24):0
      if(upper)path([[cx,cy],[cx,cy+offset],[cx+(leftOf?-11:11),cy+offset]],acid,1)
      text(cx+(leftOf?-17:17),cy+offset,name,acid,ink,leftOf?'right':'left','12px Inter,Arial')
    }
  }
  if(pin){
    const [x,z,u,v]=frames[active][5]
    const [cx,cy]=view(x,z)
    pen.save()
    pen.translate(cx,cy);pen.rotate(Math.atan2(u-x,z-v))
    pen.beginPath();pen.moveTo(0,-13);pen.lineTo(9,9);pen.lineTo(0,5);pen.lineTo(-9,9);pen.closePath()
    pen.fillStyle=pink;pen.fill();pen.strokeStyle=ink;pen.lineWidth=3;pen.stroke()
    pen.strokeStyle=paper;pen.lineWidth=1;pen.stroke()
    pen.restore()
    marks.push([cx,cy,frames[active][3],-2])
  }
  const metre=scale<1.7?50:scale<4.5?20:10
  const right=16+metre*scale
  path([[16,H-21],[16,H-16],[right,H-16],[right,H-21]],ink,5)
  path([[16,H-21],[16,H-16],[right,H-16],[right,H-21]],paper,2)
  text(16,H-33,metre+' m',paper,ink,'left')
  text(17,20,'N ↑',paper,ink,'left')
}
sheet.onload=paint
sheet.src=survey.sheet
new ResizeObserver(paint).observe(map)
document.fonts.ready.then(paint)
on('plus',()=>zoomAt(1.6))
on('minus',()=>zoomAt(1/1.6))
on('fit',()=>zoomTo(0,0,1))
function relative(e){
  const r=map.getBoundingClientRect()
  return [e.clientX-r.left,e.clientY-r.top]
}
map.addEventListener('wheel',e=>{
  e.preventDefault()
  zoomAt(Math.exp(limit(-.002*e.deltaY,.55)),...relative(e))
},{passive:false})
map.onkeydown=e=>{
  const v=65/scale
  if(e.key==='Home')zoomTo(0,0,1)
  else if(['+','='].includes(e.key))zoomAt(1.5)
  else if(e.key==='-')zoomAt(1/1.5)
  else if(e.key==='ArrowUp')zoomTo(X,Z-v,zoom)
  else if(e.key==='ArrowDown')zoomTo(X,Z+v,zoom)
  else if(e.key==='ArrowLeft')zoomTo(X-v,Z,zoom)
  else if(e.key==='ArrowRight')zoomTo(X+v,Z,zoom)
  else return
  e.preventDefault()
}
function hit(x,y){
  const [u,v]=world(x,y)
  const mark=marks.find(([a,b])=>Math.hypot(a-x,b-y)<12)
  const b=lots.find(b=>{
    const [x,z]=floorPoint(b,u,v)
    return x>=-1&&x<=b.w+1&&z>=-1&&z<=b.d+1
  })
  return {mark,b,label:mark?.[2]|| (b?b.address+' / '+b.name:'')}
}
let drag=null
const tip=$('pointer')
map.onpointerdown=e=>{
  if(e.button!==0)return
  if(!e.isPrimary)return
  map.setPointerCapture(e.pointerId)
  tip.hidden=true
  drag={id:e.pointerId,at:relative(e),x:X,z:Z,moved:false}
}
map.onpointermove=e=>{
  const [x,y]=relative(e)
  if(drag){
    if(e.pointerId!==drag.id)return
    const dx=x-drag.at[0],dy=y-drag.at[1]
    if(!drag.moved && Math.hypot(dx,dy)<4)return
    drag.moved=true
    map.style.cursor='grabbing'
    zoomTo(drag.x-dx/scale,drag.z-dy/scale,zoom)
  }else{
    const {label}=hit(x,y)
    map.style.cursor=label?'pointer':zoom>1?'grab':'crosshair'
    tip.hidden=!label
    if(label){
      tip.textContent=label
      tip.style.left=Math.max(4,Math.min(W-tip.offsetWidth-7,x+13))+'px'
      tip.style.top=(y<50?y+20:y-39)+'px'
    }
  }
}
map.onpointerleave=()=>{tip.hidden=true}
map.onpointercancel=()=>{drag=null;map.style.cursor='grab'}
map.onpointerup=e=>{
  if(!drag||drag.id!==e.pointerId)return
  const moved=drag.moved
  drag=null
  map.style.cursor='grab'
  if(moved)return
  const {mark,b}=hit(...relative(e))
  if(mark && mark[3]>=0)return trace(route!==mark[3]?mark[3]:-1)
  if(mark && mark[3]===-2)return switchTo('photos')
  if(mark){
    tip.textContent=mark[2];tip.hidden=false
    tip.style.left=Math.max(4,Math.min(W-tip.offsetWidth-6,mark[0]))+'px'
    tip.style.top=Math.max(4,mark[1]-39)+'px'
  }else if(b){
    selectBuilding(b,false)
    if(matchMedia('(max-width:800px)').matches)$('address').scrollIntoView({block:'start'})
  }else zoomAt(1.7,...relative(e))
}
function bookmark(){
  const shown=rooms[interior]
  const hash=shown?'room/'+shown.b.address+'/'+shown.n:mode==='plan'?'plan/'+building.address+'/'+floor:'photo/'+frames[active][0]
  try{history.replaceState(null,'','#'+hash)}catch{}
}
function openBookmark(){
  const [part,id,n]=location.hash.slice(1).split('/')
  interior=-1
  if($('lightbox').open)$('lightbox').close()
  if((part==='plan'||part==='room')&&pick(id)){
    pin=false
    building=pick(id)
    floor=Number.isInteger(+n)&&building.floors[+n]?+n:0
    switchTo('plan')
    if(part==='room')$('inside').click()
    return
  }
  active=Math.max(0,frames.findIndex(f=>f[0]===id))
  switchTo('photos')
}
window.addEventListener('hashchange',openBookmark)
openBookmark()
