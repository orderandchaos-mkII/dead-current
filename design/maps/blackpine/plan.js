'use strict'
const $=id=>document.getElementById(id)
const ns='http://www.w3.org/2000/svg'
function make(name,attributes,parent=$('plan')){
  const node=document.createElementNS(ns,name)
  for(const [k,v] of Object.entries(attributes))node.setAttribute(k,v)
  parent.append(node)
  return node
}
const points=rows=>rows.map(p=>p.join(',')).join(' ')
const rect=(x,y,width,height,fill,attrs={},parent)=>make('rect',{x,y,width,height,fill,...attrs},parent)
const path=(a,stroke,w,attrs={},parent)=>make('polyline',{points:points(a),stroke,'stroke-width':w,fill:'none','stroke-linejoin':'round',...attrs},parent)
function text(x,y,words,size,fill='#f6f8ff',anchor='middle',parent){
  const t=make('text',{x,y,'font-size':size,fill,'text-anchor':anchor},parent)
  t.textContent=words
  return t
}
const dark='#090b13',fog='#d6dfed'
const defs=make('defs',{})
const closed=make('pattern',{id:'restricted',width:8,height:8,patternUnits:'userSpaceOnUse',patternTransform:'rotate(40)'},defs)
rect(0,0,2,8,'#d10052',{},closed)
let seed=573
function roll(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
const [west,north,east,south]=plan.bounds
rect(west,north,east-west,south-north,'#1a3037')
const canopy=make('g',{opacity:.47})
for(let i=0;i<1800;i++){
  const x=west+roll()*(east-west),y=north+roll()*(south-north)
  if(Math.abs(x)<189&&Math.abs(y)<320)continue
  const s=2+roll()*9
  make('path',{d:'M'+x+' '+(y-s)+'l'+s+' '+(1.7*s)+'h-'+(2*s)+'z',fill:roll()<.5?'#122329':'#29434a'},canopy)
}
for(let x=-400;x<=400;x+=50)path([[x,north],[x,south]],'#748999',.42,{opacity:.4})
for(let y=-400;y<=400;y+=50)path([[west,y],[east,y]],'#748999',.42,{opacity:.4})
for(let [x,y,r,b] of plan.aprons)rect(x,y,r-x,b-y,'#37495e')
make('polygon',{points:points(plan.military),fill:'#59354e',opacity:.66})
make('polygon',{points:points(plan.military),fill:'url(#restricted)',opacity:.55})
for(const [w,...p] of plan.roads)path(p,'#142231',w+4)
for(const [w,...p] of plan.roads)path(p,'#8490a4',w)
for(const [w,...p] of plan.roads)if(w>=10)path(p,'#d6dbea',.95,{'stroke-dasharray':'6 6'})
for(const p of plan.tracks){
  path(p,'#111728',5.6)
  path(p,'#8893a3',7,{'stroke-dasharray':'1 5'})
  path(p,'#dbe1f0',3.5)
  path(p,'#090b13',2.2)
}
for(const points of plan.cordon)path(points,'#ff42ab',2.6,{'stroke-dasharray':'5 2'})
for(const [x,z] of plan.towers){
  rect(x-5,z-5,10,10,'#090b13',{stroke:'#ff42ab','stroke-width':1.5})
  path([[x-4,z+4],[x+4,z-4]],'#ff42ab',1.5)
  path([[x+4,z+4],[x-4,z-4]],'#ff42ab',1.5)
}
for(const [x,z,a,b] of plan.gates){
  path([[a,z],[b,z]],'#ff42ab',2.6)
  rect(x-10,z-7,20,14,'#ff42ab')
  text(x,z,'⊥',14,'#090b13')
}
for(const [id,shape,names] of lots){
  const t=make('polygon',{points:points(shape),fill:'#7d90a2',stroke:'#111827','stroke-width':1.25})
  make('title',{},t).textContent=id+' / '+names.join(' · ')
  t.setAttribute('class','address')
  t.onclick=()=>inspect(id.toLowerCase()+'-0',id[0])
}
const tabs=Object.fromEntries(plan.sectors.map(([key,,,,colour])=>[key,colour]))
function livery(node,key){
  node.style.setProperty('--col',tabs[key])
  node.style.setProperty('--type',tabs[key]==='#d10052'?'var(--paper)':'var(--ink)')
}
const buildings=[]
for(const [title,[x,z,w,d,a]] of plan.compounds||[]){
  const g=make('g',{transform:'rotate('+a+' '+x+' '+z+')'})
  rect(x-w/2,z-d/2,w,d,'#172030',{stroke:'#89a3af','stroke-width':.8},g)
  make('title',{},g).textContent=title+' · closed'
  for(let i=3;i<w-1;i+=5)path([[x-w/2+i,z-d/2+1],[x-w/2+i,z+d/2-1]],'#486069',.9,{},g)
}
for(const [sector,name,x,y,w,d,type,a=0] of plan.halls){
  const g=make('g',{class:'area',transform:'rotate('+a+' '+x+' '+y+')'})
  rect(x-w/2+4,y-d/2+4,w,d,'#101825',{},g)
  livery(g,sector)
  rect(x-w/2,y-d/2,w,d,'none',{class:'hall'},g)
  let horizontal=w>=d
  for(let i=4;i<(horizontal?w:d);i+=9){
    let a=x-w/2,b=y-d/2
    path(horizontal?[[a+i,b+2],[a+i,b+d-2]]:[[a+2,b+i],[a+w-2,b+i]],'#495269',.7,{opacity:.38},g)
  }
  make('title',{},g).textContent=sector+'  /  '+name
  const label=text(x,y,name.toUpperCase(),Math.min(11.5,1.48*(horizontal?w:d)/name.length),dark,'middle',g)
  if(!horizontal)label.setAttribute('transform','rotate(-90 '+x+' '+y+')')
  g.onclick=()=>inspect(name,sector)
  buildings.push([sector,g])
}
const overlay=make('g',{'pointer-events':'none'})
for(const [i,[x,y]] of plan.arrivals.entries()){
  make('circle',{cx:x,cy:y,r:11,fill:dark,stroke:'#f6f8ff','stroke-width':1.5})
  text(x,y+1,String(i+1).padStart(2,'0'),11.5,'#f6f8ff')
}
for(const [x,y,label] of plan.exits){
  const sign=x>0?-1:1,anchor=x>0?'end':'start'
  rect(x-9,y-9,18,18,'#b1fc1a')
  text(x,y+1,'↗',14,dark)
  const t=text(x+13*sign,y,label.toUpperCase(),12,'#b1fc1a',anchor)
  t.setAttribute('stroke','#090b13')
  t.setAttribute('stroke-width','4')
  t.setAttribute('paint-order','stroke')
}
const tags={},sectors=make('g',{id:'sectors'})
for(const [key,x,y] of plan.sections){
  const def=plan.sectors.find(r=>r[0]===key)
  const g=make('g',{class:'area',role:'button',tabindex:0,'aria-label':def[1]},sectors)
  livery(g,key)
  rect(x-13,y-13,26,26,'var(--col)',{stroke:dark,'stroke-width':1.8},g)
  text(x,y+1,key,18,'var(--type)','middle',g)
  g.onclick=()=>choose(key)
  g.onkeydown=e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();choose(key)}}
  tags[key]=g
  const b=document.createElement('button')
  const icon=document.createElement('i')
  icon.textContent=key
  livery(b,key)
  b.append(icon,def[1])
  b.id='choose'+key
  b.onclick=()=>choose(key)
  $('choices').append(b)
}
if(plan.perimeter)make('polygon',{points:points(plan.perimeter),fill:'none','pointer-events':'none',stroke:'#aab9cc','stroke-width':1.4})
text(-316,-461,'N ↑',14,fog,'start')
text(317,-461,'P  /  WORKS SURVEY',11.5,fog,'end')
rect(-317,463,50,4,fog)
rect(-267,463,50,4,'none',{stroke:fog,'stroke-width':1})
text(-209,466,'100 M',11,fog,'start')
text(317,466,'01 – 06   INSERTION POINTS',11,fog,'end')
$('size').textContent=(east-west)+' × '+(south-north)+' m'
function choose(key,write=true){
  for(const k of Object.keys(tags)){
    tags[k].classList.toggle('chosen',k===key)
    tags[k].setAttribute('aria-pressed',String(k===key))
    $('choose'+k).setAttribute('aria-pressed',String(k===key))
  }
  for(const [sector,group] of buildings)group.classList.toggle('chosen',sector===key)
  const [,name,title,copy]=plan.sectors.find(s=>s[0]===key)
  $('sector').textContent=key+'   /   '+name
  const n=lots.filter(l=>l[0][0]===key).length
  const count=buildings.filter(x=>x[0]===key).length
  $('index').textContent=count+' hall'+(count===1?'':'s')+(n?' · '+n+' addresses':'')
  $('title').textContent=title
  $('paragraph').textContent=copy
  if(write)$('pointer')?.remove()
  if(write)try{history.replaceState(null,'','#'+key)}catch{}
}
for(const [i,[name]] of plan.networks.entries())$('flow').add(new Option(name,i))
$('flow').onchange=()=>{
  const i=+$('flow').value
  overlay.replaceChildren()
  $('routeNote').textContent=[
    'The case works sends empty crates down the spur to Transfer 04. The freight labels turn up again in the optics lab.',
    'Loads of scrap enter from the north. The finished wheels go back to the line beside the forge.',
    'Haulage traffic skirts the hot end before joining the inspection queue. Southbound vehicles leave by the lower gate.',
    'The last bus serves the timber yard, motor shop, freight shed and baths before returning to the village.'
  ][i]||'Choose a letter to inspect a department. Trace how freight, workers and vehicles move between them.'
  if(i<0)return
  const [,colour,way]=plan.networks[i]
  const casing=colour==='#d10052'?fog:dark
  path(way,colour==='#d10052'?dark:fog,9,{},overlay)
  path(way,casing,7,{},overlay)
  path(way,colour,4,{},overlay)
  for(let j=1;j<way.length;j++){
    const [x,y]=way[j-1],[r,b]=way[j]
    if(Math.hypot(x-r,y-b)<34)continue
    make('path',{transform:'translate('+(x+r)/2+' '+(y+b)/2+') rotate('+Math.atan2(b-y,r-x)*180/Math.PI+')',d:'M-6 -6 L7 0 L-6 6 Z',fill:colour,stroke:casing,'stroke-width':1.3},overlay)
  }
  for(let point of [way[0],way.at(-1)])make('circle',{cx:point[0],cy:point[1],r:6,fill:colour,stroke:casing,'stroke-width':2},overlay)
}
$('flow').onchange()
choose(Object.hasOwn(tags,location.hash.slice(1))?location.hash.slice(1):'B',false)
