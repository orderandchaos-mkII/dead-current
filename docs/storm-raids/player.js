'use strict'
;(()=>{
const data=window.dcStormRaids
const release='https://github.com/orderandchaos-mkII/dead-current/releases/download/storm-raids-2026-12-28/'
const $=selector=>document.querySelector(selector)
const video=$('video'), cover=$('#cover'), stage=$('#screen'), moments=$('#moments'), where=$('#where'), canvas=$('canvas'), rail=$('#rail')
const keys=Object.keys(data).filter(k=>k!=='Best'),pad=v=>('0'+v).slice(-2),time=sec=>Math.floor(sec/60)+':'+pad(Math.floor(sec%60))
const duration=sec=>time(Math.round(sec))
const on=(el,v)=>el.setAttribute('aria-pressed',String(v))
const text=(selector,s)=>{$(selector).textContent=s}
function element(tag,parent,cls,caption){const el=document.createElement(tag);if(cls)el.className=cls;if(caption!==undefined)el.textContent=caption;parent.appendChild(el);return el}
const maps={}
function plan(id){
 if(maps[id])return maps[id]
 const image=maps[id]=new Image()
 image.onload=()=>{baseKey='';if(!where.hidden)paint()}
 image.src='../atlas/tiles/'+id+'-plan.webp'
 return image
}
const poster=k=>data[k].image+'.webp'
const total=keys.reduce((t,k)=>t+data[k].seconds,0)
text('#total',keys.length+' uncut  /  '+duration(total))
const cards={}
let key='',record,active=-1,origin,srcIndex=-1,raf=0,baseKey='',startTime=0
for(const id of keys) {
 const item=data[id],card=cards[id]=element('button',rail,'card')
 const photo=element('span',card,'photo')
 const pic=element('img',photo);pic.src=poster(id);pic.alt=''
 element('span',photo,'badge',duration(item.seconds))
 element('span',card,'cap',pad(item.order)+'  /  '+item.district+'  /  '+item.clock)
 element('strong',card,'',item.title)
 element('span',card,'info',item.weather+' · '+item.arm)
 card.onclick=()=>openRun(id,0,true)
}
const updateCover=show=>{cover.hidden=!show;video.controls=!show}
function play(){
 // A poster or deep link alone must not start a video request.
 if(!video.hasAttribute('src')){
  video.src=key==='Best'?'storm-raids.mp4':release+record.file
 }
 updateCover(false)
 video.play().catch(err=>{if(err.name!=='AbortError'&&!video.error)updateCover(video.paused)})
}
cover.onclick=play
video.addEventListener('play',()=>{updateCover(false);tick()})
video.addEventListener('error',()=>{if(video.error){$('#message').hidden=false;updateCover(false)}})
video.addEventListener('loadedmetadata',()=>{if(startTime>0){video.currentTime=startTime;startTime=0}refresh()})
for(const e of ['seeked','pause','timeupdate','ended'])video.addEventListener(e,()=>refresh())
function tick(){cancelAnimationFrame(raf);if(!video.paused&&!video.ended){refresh();raf=requestAnimationFrame(tick)}}
function showMap(state){
 $('#pickups').hidden=true;on($('#showLoot'),false)
 where.hidden=!state;moments.hidden=state
 on($('#showChapters'),!state);on($('#showMap'),state)
 if(state)paint()
 else scrollChapter()
 srcIndex=-1;refresh()
}
$('#showLoot').onclick=()=>{
 where.hidden=moments.hidden=true
 $('#pickups').hidden=false
 on($('#showLoot'),true);on($('#showMap'),false);on($('#showChapters'),false)
 refresh()
}
$('#showMap').onclick=()=>showMap(true)
$('#showChapters').onclick=()=>showMap(false)
$('#best').onclick=()=>openRun('Best',0,true)
function seek(t){
 const pos=Math.max(0,Math.min(t,record.seconds-.02))
 if(video.readyState)video.currentTime=pos
 else startTime=pos
 play()
 refresh()
 if(window.innerWidth<=870&&stage.getBoundingClientRect().bottom<60)stage.scrollIntoView({block:'start'})
}
function openRun(id,offset,autoplay){
 if(!Object.hasOwn(data,id))return
 key=id;record=data[id];startTime=offset;active=-1;srcIndex=-1
 const best=id==='Best'
 video.pause()
 $('#message').hidden=true
 video.removeAttribute('src')
 video.poster=poster(key)
 if(autoplay)history.replaceState(null,'',best?'#highlights':'#'+record.order)
 video.setAttribute('aria-label','Dead Current · '+record.title)
 cover.setAttribute('aria-label','Play '+record.title)
 video.load()
 updateCover(!autoplay)
 if(autoplay)play()
 on($('#best'),best)
 for(const name of keys)cards[name].setAttribute('aria-current',String(name===key))
 document.title=record.title+' · Dead Current'
 text('#title',record.title)
 text('#source',best?'Highlights  /  Both districts':'Raid '+pad(record.order)+'  /  '+record.district+'  /  '+record.clock)
 text('#description',record.desc)
 const link=$('#download');link.href=release+record.file;link.download=record.file
 link.setAttribute('aria-label','Download '+record.title+' in 1080p, '+record.size+' MB')
 $('#fallback').href=link.href
 text('#size','· '+record.size+' MB')
 const facts=$('#facts');facts.replaceChildren()
 const info=best?[duration(record.seconds),'Dusk + night','In-game audio','4 weapons']:[record.weather,record.arm,record.militia+' militia',record.horrors+' horrors',...(record.raiders?[record.raiders+' rival raider']:[]),record.finds+' pickups']
 for(const [j,val] of info.entries()){
  if(!best&&j===2)element('i',facts,'mobileRow')
  element('span',facts,'',val)
 }
 const loot=$('#pickups')
 if(!loot.hidden){loot.hidden=true;moments.hidden=false;on($('#showLoot'),false);on($('#showChapters'),true)}
 loot.replaceChildren()
 $('#showLoot').hidden=best
 for(const [first,last,place,found] of record.pickups||[]){
  const b=element('button',loot,'stamp')
  element('time',b,'',time(first/60))
  const content=element('span',b)
  element('b',content,'',place);element('em',content,'',found)
  b.onclick=()=>seek(first/60)
 }
 loot.scrollTop=0
 moments.replaceChildren()
 for(const [f,title,desc] of record.chapters){
  let b=element('button',moments,'stamp')
  element('time',b,'',time(f/60));const content=element('span',b)
  element('b',content,'',title);element('em',content,'',desc)
  b.onclick=()=>seek(f/60)
 }
 moments.scrollTop=0
 refresh()
 if(autoplay&&(stage.getBoundingClientRect().top<0||window.innerWidth<=870))stage.scrollIntoView({block:'start'})
}
function scrollChapter(){
 const node=moments.children[active];if(!node||moments.hidden)return
 const r=node.getBoundingClientRect(),p=moments.getBoundingClientRect()
 if(r.bottom>p.bottom+1||r.top<p.top-1)moments.scrollTop+=r.top-p.top-p.height*.25
}
function refresh(){
 if(!record)return
 const secs=startTime||video.currentTime||0,frame=secs*60
 let i=0
 while(i+1<record.chapters.length&&frame+.0001>=record.chapters[i+1][0])i++
 if(active!==i){
  if(active>=0)moments.children[active].removeAttribute('aria-current')
  active=i
  moments.children[i].setAttribute('aria-current','true')
  scrollChapter()
 }
 const begin=record.chapters[i][0],end=record.chapters[i+1]?.[0]??record.seconds*60
 moments.children[i].style.setProperty('--done',Math.max(0,Math.min(100,(frame-begin)*100/(end-begin))).toFixed(1)+'%')
 if(key==='Best'){
  const [t,source,from,to]=record.cuts[i]
  origin={id:source,sec:Math.min(to,Math.max(from,frame-t+from))/60}
 }else origin={id:key,sec:secs}
 if(key==='Best'){
  const position=data[origin.id].title+' · '+time(origin.sec)
  if($('#place').textContent!==position)text('#place',position)
 }
 if(srcIndex!==i){
  srcIndex=i
  const item=data[origin.id],best=key==='Best'
  if(!best)text('#place',record.chapters[i][1])
  text('#jump',best?'Watch full raid ↗':(i===record.chapters.length-1?'Replay ↺':'Next chapter →'))
  text('#district',item.district)
  text('#metres',item.metres+' m')
  text('#hint',best?'Select the route to open that moment in the full raid.':'Select a point on the route to jump there.')
 }
 if(!$('#pickups').hidden){
  const loot=$('#pickups')
  const upNext=record.pickups.find(row=>row[0]>frame+1)
  const jumpLabel=upNext?'Next pickup →':'First pickup ↺'
  if($('#jump').textContent!==jumpLabel)text('#jump',jumpLabel)
  for(let j=0;j<record.pickups.length;j++){
   const [begin,end]=record.pickups[j]
   const match=frame>=begin&&frame<=end
   const node=loot.children[j]
   if(match){
    if(!node.hasAttribute('aria-current')){
     node.setAttribute('aria-current','true')
     const area=loot.getBoundingClientRect(),rect=node.getBoundingClientRect()
     if(rect.top<area.top||rect.bottom>area.bottom)loot.scrollTop+=rect.top-area.top-area.height*.28
    }
    node.style.setProperty('--done',((frame-begin)*100/(end-begin)).toFixed(1)+'%')
   } else if(node.hasAttribute('aria-current'))node.removeAttribute('aria-current')
  }
 }
 if(!where.hidden)paint()
}
$('#jump').onclick=()=>{
 if(!$('#pickups').hidden){
  const next=record.pickups.find(row=>row[0]>video.currentTime*60+1)||record.pickups[0]
  seek(next[0]/60);return
 }
 if(key==='Best')openRun(origin.id,origin.sec,true)
 else seek((record.chapters[active+1]?.[0]||0)/60)
}
const mapCtx=canvas.getContext('2d'),still=document.createElement('canvas')
let dots=[],markerDots=[],ratio=1,visPos=null
function artLayer(id,w,h){
 const entry=data[id],points=entry.path,[left,top,right,bottom]=entry.bounds
 const img=plan(id[0]),xs=points.map(p=>p[0]/10),zs=points.map(p=>p[1]/10)
 const minX=Math.min(...xs),maxX=Math.max(...xs),minZ=Math.min(...zs),maxZ=Math.max(...zs)
 const scale=Math.min((w-44)/(maxX-minX+66),(h-35)/(maxZ-minZ+66))
 const x=v=>(v-(minX+maxX)*.5)*scale+w*.5,z=v=>(v-(minZ+maxZ)*.5)*scale+h*.5
 ratio=Math.min(devicePixelRatio||1,2)
 canvas.width=still.width=Math.round(w*ratio);canvas.height=still.height=Math.round(h*ratio)
 const ctx=still.getContext('2d')
 ctx.scale(ratio,ratio);ctx.fillStyle='#0e191f';ctx.fillRect(0,0,w,h)
 if(img.complete&&img.naturalWidth)ctx.drawImage(img,x(left),z(top),(right-left)*scale,(bottom-top)*scale)
 ctx.fillStyle='rgba(3,14,19,.48)';ctx.fillRect(0,0,w,h)
 dots=points.map(([u,v,r])=>[x(u/10),z(v/10),r])
 ctx.lineCap='round';ctx.lineJoin='round'
 ctx.beginPath()
 for(const [i,p] of dots.entries()){
   if(i===0)ctx.moveTo(p[0],p[1])
   else ctx.lineTo(p[0],p[1])
 }
 ctx.strokeStyle='#0b1c21';ctx.lineWidth=5;ctx.stroke()
 ctx.strokeStyle='#f9f3da';ctx.lineWidth=2.05;ctx.stroke()
 markerDots=entry.chapters.map(([f,label],i)=>{
  const [u,v]=dots[Math.min(dots.length-1,Math.round(f/6))]
  if(i>0){
    ctx.fillStyle='#08161c';ctx.fillRect(u-5,v-5,10,10)
    ctx.fillStyle='#ff497f';ctx.fillRect(u-3.5,v-3.5,7,7)
  }
  return [u,v,f/60,label]
 })
 const [sx,sy]=dots[0],[ex,ey]=dots.at(-1)
 ctx.lineWidth=2;ctx.strokeStyle='#08161c';ctx.fillStyle='#fffcee'
 ctx.beginPath();ctx.arc(sx,sy,6,0,Math.PI*2);ctx.fill();ctx.stroke()
 ctx.save();ctx.translate(ex,ey);ctx.rotate(Math.PI/4);ctx.fillStyle='#79f5db';ctx.fillRect(-5,-5,10,10);ctx.strokeRect(-5,-5,10,10);ctx.restore()
 ctx.fillStyle='#07151bdc';ctx.fillRect(w-36,8,28,42)
 ctx.fillStyle='#fffcee';ctx.textAlign='center';ctx.font='bold 11px monospace';ctx.fillText('N',w-22,22)
 ctx.beginPath();ctx.moveTo(w-22,26);ctx.lineTo(w-16,44);ctx.lineTo(w-22,40);ctx.lineTo(w-28,44);ctx.closePath();ctx.fill()
 visPos=null
}
function paint(){
 if(!origin||where.hidden)return
 const {id,sec}=origin,w=canvas.clientWidth,h=canvas.clientHeight
 if(!w||!h)return
 const bg=id+'-'+w+'-'+h+'-'+window.devicePixelRatio
 if(bg!==baseKey){baseKey=bg;artLayer(id,w,h)}
 const sample=Math.min(sec*10,dots.length-1.001),i=Math.floor(sample),a=dots[i],b=dots[i+1],s=sample-i
 const angle=a[2]+s*((b[2]-a[2]+540)%360-180)
 const cx=a[0]+s*(b[0]-a[0]),cy=a[1]+s*(b[1]-a[1])
 if(visPos&&Math.abs(visPos[0]-cx)<.1&&Math.abs(visPos[1]-cy)<.1&&Math.abs(visPos[2]-angle)<.3)return
 visPos=[cx,cy,angle]
 const ctx=mapCtx;ctx.setTransform(1,0,0,1,0,0);ctx.drawImage(still,0,0)
 ctx.setTransform(ratio,0,0,ratio,0,0);ctx.lineJoin='round';ctx.lineCap='round'
 ctx.beginPath();ctx.moveTo(dots[0][0],dots[0][1])
 for(let j=2;j<=i;j+=2)ctx.lineTo(dots[j][0],dots[j][1])
 ctx.lineTo(cx,cy);ctx.lineWidth=2;ctx.strokeStyle='#71ffdc';ctx.stroke()
 for(const [x,y] of markerDots.slice(1)){ctx.fillStyle='#ff497f';ctx.fillRect(x-3.5,y-3.5,7,7)}
 ctx.save();ctx.translate(cx,cy);ctx.rotate(angle*Math.PI/180)
 ctx.beginPath();ctx.arc(0,0,13,0,2*Math.PI);ctx.fillStyle='#001e26ce';ctx.fill()
 ctx.lineWidth=1;ctx.strokeStyle='#79f5db';ctx.stroke()
 ctx.fillStyle='#90ffe4';ctx.beginPath();ctx.moveTo(0,-10);ctx.lineTo(-7,7);ctx.lineTo(0,3);ctx.lineTo(7,7);ctx.closePath();ctx.fill();ctx.restore()
}
function nearest(e){
 let x=e.offsetX,y=e.offsetY,nearest=.0,dist2=1e9
 let match=null
 for(const [u,v,t,title] of markerDots){
  const d=(u-x)**2+(v-y)**2
  if(d<86&&d<dist2){match=[t,title];dist2=d}
 }
 if(match)return match
 for(let i=0;i<dots.length;i++){
  const [u,v]=dots[i],d=(u-x)**2+(v-y)**2
  if(d<dist2){nearest=i/10;dist2=d}
 }
 return dist2<19*19?[nearest,'']:null
}
canvas.addEventListener('pointermove',e=>{
 const pos=nearest(e)
 canvas.title=pos?time(pos[0])+' '+pos[1]:''
 canvas.style.cursor=pos?'pointer':'default'
})
canvas.onclick=e=>{
 const pos=nearest(e);if(!pos)return
 if(key==='Best')openRun(origin.id,pos[0],true)
 else seek(pos[0])
}
new ResizeObserver(()=>{if(!where.hidden)paint()}).observe(canvas)
function readLocation(){
 const requested=keys.find(id=>location.hash==='#'+data[id].order)
 openRun(requested||'Best',0,false)
}
window.addEventListener('hashchange',readLocation)
readLocation()
})()
