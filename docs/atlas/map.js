'use strict'
Field.map=function(params){
  const {$,$$,stage,icon,square,pad,clamp,store,go,still,mobile}=Field
  const names=Field.districts,zones=Object.keys(names)
  const K=zones.includes(params.get('district'))?params.get('district'):zones[0]
  const d=window['Plates'+K]
  const {heat,views,sites,bounds}=d
  const [x0,z0,x1,z1]=bounds,w=x1-x0,h=z1-z0
  const hot='#ff507e',mint='#7bffda',gold='#ffd283',blue='#80ccff',pale='#fff6de'
  const types={
    building:['Buildings','building','#ff937d'],place:['Landmarks','pin',pale],camera:['Street photos','camera',mint],room:['Interior photos','photo','#bba4ff'],
    exit:['Extractions','exit','#beff73'],start:['Shared starts','start',blue],span:['Crossings','span','#8cdbef'],
    job:['Contracts','pin',mint],gate:['Gates & shutters','door',blue],stair:['Staircases','stair','#bba4ff'],
    lock:['Locked rooms','lock','#ffae70'],keys:['Key searches','key','#edff89'],
    ammo:['Ammo boxes','case','#ffbe63'],rounds:['Loose ammo','loose','#ffdf83'],
    weapons:['Weapons','case',gold],stores:['Containers','chest',gold],bags:['Bags','bag',gold],boot:['Car boots','car',gold],
    medicine:['Medical cases','med','#ff9790'],loose:['Loose loot','loose',gold],cache:['Hidden caches','cache','#fcc579'],
    patrol:['Militia posts','patrol',hot],nest:['Hollow nests','nest','#ff896b'],haunt:['Horror haunts','haunt','#eaa0ff'],
    rival:['AI raider arrivals','skull','#ffbd76'],dwell:['Hangouts','heat','#ff657e'],
    phone:['Telephones','phone',mint],switch:['Power & lifts','switch',mint],prop:['Street props','cube','#8fd6fe']
  }
  const photos=['camera','room']
  const pinNames={camera:'Street photo',room:'Interior photo',building:'Building'}
  const loot=['lock','keys','weapons','ammo','rounds','stores','bags','boot','medicine','loose','cache']
  const threats=['patrol','nest','haunt','rival','dwell']
  const sections=[['Explore',['place','building','stair','gate','span','start','exit','job']],
    ['Photo locations',photos],['Loot',loot],['Enemies',threats],['Street details',['phone','switch','prop']]]
  const variants={lamplighter:'Lamplighter','mire-runner':'Mire Runner',switchback:'Switchback',linekeeper:'Linekeeper',caller:'Night Operator',rasp:'Rasp',venin:'Venin',halo:'Halo',canker:'Canker',hart:'Relay Hart',bell:'Night Bell',
    porter:'Lost Property Man',toll:'Toll Collector',listener:'The Listener',kiln:'Kiln Ox',negative:'The Negative',moth:'Transformer Moth',
    warden:'Warden',constable:'Constable','marsh-patrol':'Marsh Patrol'}
  const aliases={camera:'street views outdoor exterior',room:'interiors indoor views',building:'entrances floors',
    lock:'key security entrances door',keys:'keycard search area pass',
    stair:'staircase steps upstairs floors',job:'missions stash',gate:'door checkpoint shutter',ammo:'ammunition tins rounds box',rounds:'ammunition cartridges bullets',boot:'vehicle trunk sedan',medicine:'health first aid meds',weapons:'guns arms boxes',haunt:'throughborn monster',
    nest:'horror monster throughborn',patrol:'flood authority guards',rival:'scav npc rival start raider spawn',start:'player raider spawn entry',dwell:'patrol activity hotspot',exit:'extract gate'}
  const kinds={site:'Approach',front:'Frontage',skyline:'Roofline',return:'Looking back',hall:'Ground floor',floor:'Upstairs',
    line:'Street view',span:'Crossing',start:'Shared start',exit:'Extraction',yard:'Courtyard',contact:'Detail',check:'Checkpoint',
    quay:'Waterside',detail:'Street detail',transit:'Bus stop',petrol:'Forecourt',camp:'Territory',loot:'Loot site',object:'Street prop'}
  const defaults=['place','exit','start','gate','job']
  const landmarks=Object.fromEntries(sites.map(p=>[p.id,p]))
  const blocks=Field.blocks(d,landmarks), markers=[...d.markers,...blocks.plots]
  const images=Object.fromEntries(views.map(p=>[p.tag,p])),points=Object.fromEntries(markers.map(p=>[p.id,p]))
  const tiers=['','bottom','middle','top']
  const supplies=markers.filter(p=>p.layer!=='job'&&p.shot&&(p.shelf||p.stair||p.layer==='stair'||p.layer==='ammo'||p.layer==='stores')).map(p=>p.id)
  const sets={},counts={},paths={}
  for(const [layer,[,glyph]] of Object.entries(types))paths[layer]=new Path2D(Field.codes[glyph])
  for(const v of views)(sets[v.group]??=[]).push(v)
  // Open the same interior from a roof or its landmark's set of angles.
  for(const p of blocks.plots)p.shot=sets[p.pin||p.id]?.find(v=>v.kind==='hall'||v.kind==='floor')?.tag
  for(const p of markers){
    counts[p.layer]=(counts[p.layer]||0)+1
    const v=images[p.shot]
    if(p.layer==='rival')p.name=points[p.entry].name+' / AI raider'
    if(p.layer==='nest')p.name=p.roaming?landmarks[p.near].name+' / roaming Hollow':p.cast.length>1?landmarks[p.near].name+' nest':variants[p.cast[0]]+' nest'
    if(p.layer==='haunt')p.name=variants[p.portrait||p.cast[0]]
    if(p.layer==='patrol')p.name=landmarks[p.near].name+(p.stops?' patrol':' watch')
    if(p.layer==='camera'&&v.name===landmarks[p.near].name)p.name=v.name+' / '+kinds[v.kind]
    const hints=p.cash?'credits tills cash boxes cash register cashbox money':p.shelf?tiers[p.shelf]+' shelf shelves warehouse':p.name==='Freight case'?'crate box pink straps':''
    const ground=p.layer==='building'?['plot',d.land.parcels[p.parcel].name,...p.courts.map(i=>d.land.shared[i].name)]:[]
    p.query=[p.name,p.id,...ground,p.code,p.reward,p.item,p.type,p.address,p.room,p.trader,p.container,p.building,p.keyName,p.area,p.destination,...(p.rooms||[]),hints,types[p.layer][0],landmarks[p.near].name,kinds[v?.kind],aliases[p.layer],...(p.cast||[]).map(c=>variants[c])].join(' ').toLowerCase().replace(/[’']/g,'')
  }
  const home={
    H:[3,27,13,7,36,42,2,18,40,44],P:[8,0,11,24,38,28,18,46,19,1]
  }
  const publicMap=!window.FieldHistory
  const hero={H:'H-feature3',P:'P-feature8'}
  const presets={survey:['place',...photos,'span','start','exit','gate'],loot,threats}
  const enabled=new Set((params.has('layers')?params.get('layers').split(','):defaults).filter(k=>counts[k]))
  const seen=new Set()
  try{for(const p of JSON.parse(localStorage.getItem('dc-atlas-marks-'+K)||'[]'))if(points[p])seen.add(p)}catch{}
  const framing=zones.map(k=>`<button data-zone="${k}" aria-label="${names[k]}" aria-pressed="${k===K}">${names[k]}</button>`).join('')
  for(const section of sections)section[1]=section[1].filter(t=>counts[t])
  function filterRow(t){
    const [name,glyph,colour]=types[t],building=t==='building'
    const label=building?blocks.label:name
    const summary=building&&blocks.summary?'<small id="building-summary">'+blocks.summary+'</small>':''
    return `<button data-filter="${t}" style="--c:${colour}" aria-label="${label}, ${counts[t]}"${summary?' aria-describedby="building-summary"':''}>
      ${icon(glyph)}<span>${label}</span><b>${counts[t]}</b><i>${icon('check')}</i>${summary}</button>${building?blocks.key:''}`
  }
  const rows=sections.map(([name,items],i)=>`<section class="bucket" aria-label="${name}"><div class="bucket-label">
    <button class="tag collapse" aria-expanded="true" aria-controls="layers-${i}">${icon('down')}${name}</button>
    <button class="mini" data-bucket="${i}"></button></div>
    <div class="rows" id="layers-${i}">${items.map(filterRow).join('')}</div></section>`).join('')
  const heading=`<div class="district" style="--photo:url(${still(hero[K])})">
    <div><span class="tag">District &nbsp; ${pad(zones.indexOf(K)+1,2)} / ${pad(zones.length,2)}</span><h1>${d.name}</h1></div>
    <div class="tabs" aria-label="District">${framing}</div></div>`
  stage.innerHTML=`<div class="map-work">
    <button class="shade" aria-label="Close layers" hidden></button>
    <aside class="filters" aria-label="District filters">
      ${heading}${square('hide-panel','x','Close layers')}
      <div class="finder">
        <label class="lookup">${icon('search')}<input type="search" id="look" autocomplete="off" aria-label="Search map" placeholder="Search ${d.name}"><kbd>/</kbd></label>
        <div class="simple"><button id="all">Show all</button><button id="none">Hide all</button><button id="default">Reset ${icon('undo')}</button></div>
      </div>
      <div id="buckets">${rows}<button class="saved" id="saved">${icon('save')} Saved places <b>${seen.size}</b></button></div>
      <div id="answers" hidden></div>
    </aside>
    <div class="map-area">
      <div class="map-clip">
        <canvas id="district" tabindex="0" aria-label="${d.name} map. Drag or use arrow keys to move, plus and minus to zoom. Use search to open any marker."></canvas>
        <div class="map-tools left-tools">
          <button id="layers" class="raised" aria-label="Map layers and search" aria-expanded="false">${icon('lines')}<span>${d.name}</span></button>
          <div class="tabs skin raised" aria-label="Map style"><button data-skin="plan">${icon('map')}Plan</button><button data-skin="air">${icon('air')}Aerial</button><button data-skin="compare" aria-label="Compare map styles" title="Compare map styles">${icon('split')}<span>Compare</span></button></div>
          <div class="tabs shortcuts raised" aria-label="Isolate layers">
            <button data-only="survey" title="Show street and interior photos with landmarks, crossings, gates, spawns and exits" aria-label="Photo tour">${icon('camera')}<span>Photo tour</span></button>
            <button data-only="loot" title="Show loot only" aria-label="Loot only">${icon('chest')}<span>Loot</span></button>
            <button data-only="threats" title="Show enemy spawns and hangouts" aria-label="Enemies only">${icon('patrol')}<span>Enemies</span></button>
          </div>
          <button id="activity" class="raised" aria-label="Enemy activity" aria-controls="heat-info">${icon('heat')}<span>Activity</span></button>
        </div>
        <section id="mixture" class="raised" aria-label="Plan and aerial comparison" hidden>
          <div class="ligne"><div class="tabs"><button data-blend="blend">Blend</button><button data-blend="cut">Split</button></div><button id="mix-pins" class="quiet">${icon('pin')} Markers</button></div>
          <label for="mixture-amount" class="ligne caption"><span>Plan</span><output></output><span>Aerial</span></label>
          <input id="mixture-amount" type="range" min="0" max="100" step="1" aria-label="Aerial percentage">
        </section>
        <section id="heat-info" class="raised" hidden>
          <div class="ligne"><h2>Enemy activity</h2><div class="actions"><button id="heat-off" class="mini">Turn off</button>${square('heat-fold','x','Close activity controls')}</div></div>
          <div class="tabs" aria-label="Enemy type">${['All','Militia','Raiders','Horrors'].map((v,i)=>`<button data-band="${i}">${v}</button>`).join('')}</div>
          <div class="gradient"><span>Less time</span><i></i><span>More time</span></div>
          <p>First two minutes of ${heat.runs} simulated raids with a stationary player. Sampled every two seconds. Militia arrive out of sight from ${heat.militiaStart} to ${heat.militiaReady} seconds. Watched approaches can delay them. Brighter areas show more time spent here.</p>
        </section>
        <div class="north" aria-hidden="true"><b>N</b><svg viewBox="0 0 28 36"><path d="M14 1L2 32l12-7z" fill="#fff3de"/><path d="M14 1l12 31-12-7z" fill="#ff4276"/></svg></div>
        <div class="map-buttons raised">${square('more','plus','Zoom in')}${square('less','minus','Zoom out')}${square('fit','focus','Fit district')}${square('widen','expand','Expand map')}</div>
        <div id="scale"><span></span><i></i></div>
        <div class="map-source"><span>${d.limits[2]*2} × ${d.limits[3]*2} m</span><a href="../play/index.html?map=${d.slug}">Play ${d.name} ↗</a></div>
        <div id="tip" hidden></div>
        <aside id="readout" class="raised" hidden aria-label="Selected place"></aside>
      </div>
      <div id="rail">
        <div class="flag"><div class="tag">${icon('camera')} Photos</div>
          <label><select id="film-type" aria-label="Photo collection"><option value="places">Locations</option>
            ${photos.map(t=>`<option value="${t}">${types[t][0]}</option>`).join('')}
            <option value="jobs">Contracts</option><option value="supplies">Supplies</option><option value="starts">Shared starts</option><option value="occupied">Enemy spawns</option></select>${icon('down')}</label></div>
        ${square('prev-rail','prev','Previous places')}
        <div id="reel" aria-label="Featured photos"></div>
        ${square('next-rail','next','More places')}
      </div>
    </div>
  </div><dialog id="walk" aria-label="Photo viewer"></dialog>`
  const root=$('.map-work'),clip=$('.map-clip'),canvas=$('#district'),t=canvas.getContext('2d')
  const readout=$('#readout'),walk=$('#walk'),tip=$('#tip'),search=$('#look'),answers=$('#answers')
  // Share the cash layer without putting arbitrary search text into a link.
  let cashOnly=params.get('cash')==='1'
  if(cashOnly)search.value='CR'
  const stop=new AbortController(),listener=(el,name,fn,o={})=>el.addEventListener(name,fn,{...o,signal:stop.signal})
  const has=q=>Object.hasOwn(points,q)
  let last=has(params.get('pin'))?points[params.get('pin')]:null
  let shot=last?images[last.shot]:null,mode='game',isSaved=false
  let layer=['air','compare'].includes(params.get('base'))?params.get('base'):'plan'
  let mix=clamp(Math.round(Number(params.get('blend')??50)),0,100)
  if(!Number.isFinite(mix))mix=50
  let curtain=params.has('split'),withPins=params.has('markers')||!!last
  const slider=$('#mixture-amount'),mixture=$('#mixture')
  let heatVisible=params.has('activity'),heatType=clamp(Math.trunc(Number(params.get('activity'))||0),0,3)
  let heatFolded=heatVisible,restoreLayers=null
  let cx=(x0+x1)/2,cz=(z0+z1)/2,zoom=1,sw=0,sh=0,fit=1,ratio=1,px=1,frame=0
  let compareWalks=!!last?.walk&&params.get('routes')==='1',showStarts=false,motion=false,targets=[],visible=[],filtered=null,hovered=null,timer
  const imageStore=new Map(),density=new Map()
  const world=([x,z])=>[cx+(x-sw/2)/px,cz+(z-sh/2)/px]
  const sx=x=>(x-cx)*px+sw/2,sy=z=>(z-cz)*px+sh/2
  const bearing=a=>(Math.round(a*180/Math.PI)+450)%360
  const direction=a=>['N','NE','E','SE','S','SW','W','NW'][Math.round(bearing(a)/45)%8]
  function keep(){
    const normal=enabled.size===defaults.length&&defaults.every(v=>enabled.has(v))
    store({district:K,cash:cashOnly?1:null,light:mode==='night'?'night':null,pin:last?.id,shot:shot&&last?.shot!==shot.tag?shot.tag:null,
      base:layer==='plan'?null:layer,blend:layer==='compare'?mix:null,
      split:layer==='compare'&&curtain?1:null,markers:layer==='compare'&&withPins?1:null,activity:heatVisible?heatType:null,layers:normal?null:[...enabled].join(',')||'off',
      routes:compareWalks?1:null,view:zoom!==1||Math.abs(cx)>.5||Math.abs(cz)>.5?[cx,cz,zoom].map(q=>q.toFixed(2)).join(','):null})
  }
  function render(){if(!frame&&!stop.signal.aborted)frame=requestAnimationFrame(draw)}
  function sync(){
    ratio=Math.min(devicePixelRatio||1,2)
    sw=clip.clientWidth;sh=clip.clientHeight
    canvas.width=Math.round(sw*ratio);canvas.height=Math.round(sh*ratio)
    fit=Math.max(.1,Math.min((sw-(mobile()?28:64))/w,(sh-(mobile()?84:80))/h))
    constrain()
    render()
  }
  // A full-width card sits below the map on phones. The narrower card
  // also appears on the right when a phone rotates to landscape.
  function freeMap(){
    if(readout.hidden)return [sw,sh]
    return readout.offsetWidth>=sw-1?[sw,readout.offsetTop]:[readout.offsetLeft,sh]
  }
  function constrain(){
    zoom=clamp(zoom,1,Math.max(6,24/fit))
    px=zoom*fit
    const [width,height]=freeMap()
    // Constrain the centre of the visible area, so the card cannot
    // hide a selected location near the east or south edge.
    const padX=Math.min(w/2,width*.25/px),padZ=Math.min(h/2,height*.25/px)
    const dx=(sw-width)*.5/px,dz=(sh-height)*.5/px
    cx=clamp(cx,x0+padX+dx,x1-padX+dx)
    cz=clamp(cz,z0+padZ+dz,z1-padZ+dz)
    if(zoom===1){cx=(x0+x1)/2;cz=(z0+z1)/2}
  }
  function zoomAt(x,z,k){
    const a=world([x,z])
    zoom*=k;constrain()
    cx=a[0]-(x-sw/2)/px;cz=a[1]-(z-sh/2)/px
    constrain();moved()
  }
  function moved(){
    hideTip()
    clearTimeout(timer)
    timer=setTimeout(()=>{motion=false;keep();render()},125)
    motion=true;render()
  }
  const activeTile=src=>{
    if(imageStore.has(src))return imageStore.get(src)
    const tile=new Image()
    tile.onload=()=>render()
    tile.src=src+'?v=4'
    imageStore.set(src,tile)
    return tile
  }
  function paintLayer(key,a,b,width,height){
    const mapname='tiles/'+K+'-'+key,base=activeTile(mapname+'.webp')
    if(px*ratio<=2.08){
      if(base.naturalWidth)t.drawImage(base,a,b,width,height)
      return
    }
    // Composite exactly once per visible tile. Blending an aerial tile
    // over its own preview would bias the mix as zoom levels change.
    for(let i=0;i<4;i++)for(let j=0;j<4;j++){
      const x=a+i*width/4,z=b+j*height/4
      if(x>sw||z>sh||x+width/4<0||z+height/4<0)continue
      const src=mapname+'-'+i+j+'.webp'
      const tile=motion&&!imageStore.has(src)?null:activeTile(src)
      const u=Math.round(x*ratio)/ratio,v=Math.round(z*ratio)/ratio
      const dw=Math.round((x+width/4)*ratio)/ratio-u,dh=Math.round((z+height/4)*ratio)/ratio-v
      if(tile?.naturalWidth)t.drawImage(tile,u,v,dw,dh)
      else if(base.naturalWidth){
        const tw=base.naturalWidth/4,th=base.naturalHeight/4
        t.drawImage(base,i*tw,j*th,tw,th,u,v,dw,dh)
      }
    }
  }
  const clearPlate=()=>layer==='compare'&&!withPins
  function background(){
    const a=sx(x0),b=sy(z0),width=w*px,height=h*px
    t.fillStyle='#101c20';t.fillRect(a,b,width,height)
    if(layer!=='compare')paintLayer(layer,a,b,width,height)
    else {
      paintLayer('plan',a,b,width,height)
      t.save()
      const left=Math.max(a,0),right=Math.min(sw,a+width),split=left+(right-left)*(1-mix/100)
      if(curtain){
        t.beginPath();t.rect(split,b,right-split,height);t.clip()
      }else t.globalAlpha=mix/100
      paintLayer('air',a,b,width,height)
      t.restore()
      if(curtain&&mix>0&&mix<100){
        t.save()
        t.strokeStyle='#021012';t.lineWidth=3
        t.beginPath();t.moveTo(split,b);t.lineTo(split,b+height);t.stroke()
        t.strokeStyle=mint;t.lineWidth=1.4;t.stroke()
        t.restore()
      }
      if(clearPlate())return
    }
    t.fillStyle=heatVisible?'rgba(4,9,18,.46)':layer==='plan'?'rgba(6,16,24,.25)':'rgba(4,12,18,.12)'
    t.fillRect(a,b,width,height)
    // The sheet bounds are a printing margin. Follow the actual fence,
    // including the cut at the tracks, on both projections and activity.
    t.save()
    t.beginPath()
    for(const [x,z] of d.perimeter)t.lineTo(sx(x),sy(z))
    t.closePath()
    t.strokeStyle='#bccbc785';t.lineWidth=1.25;t.stroke()
    t.clip()
    if(heatVisible)t.drawImage(field(heatType),a,b,width,height)
    t.restore()
    const step=px<2.8?100:px<7?50:25
    t.lineWidth=.75;t.strokeStyle='#e1ecde27';t.setLineDash([3,5])
    t.beginPath()
    for(let k=step;k<w;k+=step){t.moveTo(a+px*k,b);t.lineTo(a+px*k,b+height)}
    for(let k=step;k<h;k+=step){t.moveTo(a,b+px*k);t.lineTo(a+width,b+px*k)}
    t.stroke();t.setLineDash([])
    const size=[100,50,25,10,5,2,1].find(n=>n*px<141)||1
    $('#scale span').textContent=size+' m';$('#scale i').style.width=(px*size)+'px'
  }
  function field(band){
    if(density.has(band))return density.get(band)
    const surface=document.createElement('canvas')
    surface.width=w;surface.height=h
    const paint=surface.getContext('2d')
    const img=paint.createImageData(w,h),a=img.data
    const weight=new Float32Array(w*h)
    let top=0
    for(const row of heat.grid){
      const count=band?row[band+1]:row[2]+row[3]+row[4]
      if(!count)continue
      const x=Math.round(row[0]-x0),y=Math.round(row[1]-z0)
      for(let j=Math.max(0,y-16);j<Math.min(h,y+17);j++)for(let i=Math.max(0,x-16);i<Math.min(w,x+17);i++){
        const index=j*w+i
        weight[index]+=count*Math.exp(-((x-i)**2+(y-j)**2)/77)
        top=Math.max(top,weight[index])
      }
    }
    const colours=[[21,116,198],[51,222,215],[248,36,127],[255,147,40],[255,246,163]]
    for(let i=0;i<weight.length;i++){
      const p=Math.log1p(weight[i]/6)/Math.log1p(top/6)
      const s=Math.min(3.999,p*4),k=Math.floor(s)
      for(let j=0;j<3;j++)a[i*4+j]=colours[k][j]+(colours[k+1][j]-colours[k][j])*(s-k)
      a[i*4+3]=Math.min(227,367*p)
    }
    paint.putImageData(img,0,0)
    density.set(band,surface)
    return surface
  }

  // Keep every point anchored to its world coordinate. At low zoom use
  // one photo dot for nearby angles and expose the stack in the inspector.
  const rank={place:0,exit:1,start:2,job:2,gate:6,ammo:1,rounds:6,patrol:3,nest:4,haunt:4,rival:5,dwell:5,room:7,prop:8,camera:9}
  function rankOf(p){
    if(p===last)return -2
    if(seen.has(p.id))return -1
    if(p.layer==='camera'&&['site','front','transit','petrol'].includes(images[p.shot].kind))return 8
    return rank[p.layer]??6
  }
  const distance=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)
  function arrange(){
    const map=new Map(),cell=32
    const near=(x,y,r)=>{
      // The centre of a touching symbol can be in the next cell even if
      // this symbol lies entirely in its own cell.
      for(let u=Math.floor((x-r-15)/cell);u<=Math.floor((x+r+15)/cell);u++)
        for(let v=Math.floor((y-r-15)/cell);v<=Math.floor((y+r+15)/cell);v++)
          for(const a of map.get(u+v*10000)||[])if((x-a.x)**2+(y-a.y)**2<(r+a.r)**2)return a
    }
    const labels=[]
    targets=[]
    const ordered=filtered||visible
    for(const p of (last?[last,...ordered.filter(q=>q!==last)]:ordered)){
      if(p.layer==='building')continue
      // One icon when the two views of a shared entrance are both on.
      if(p.entry&&p!==last&&!filtered&&enabled.has('start'))continue
      if(publicMap&&p!==last&&photos.includes(p.layer)&&!filtered){
        const owner=points[images[p.shot].group]
        if(owner!==p&&owner&&enabled.has(owner.layer)&&['start','exit','span','detail','loot'].includes(images[p.shot].kind))continue
      }
      const x=sx(p.x),y=sy(p.z)
      if(x<-20||x>sw+20||y<-20||y>sh+20)continue
      const dot=!publicMap&&p.layer==='camera'&&p!==last&&px<4.5&&!seen.has(p.id)&&ordered.length>80
      const r=dot?clamp(px*.85+1.9,2.5,5):p===last?15:p.layer==='place'?8:
        clamp((p.layer==='camera'?7.7:8.6)+px*1.5,9,15)
      const conflict=near(x,y,r+(dot?(px<1?3:2):.25))
      if(conflict){
        if(conflict.p.layer==='place'&&p.layer!=='camera'&&conflict.p!==last&&!seen.has(conflict.p.id)){
          // A guard or lid can be at the exact centre of a landmark.
          // Its symbol gets the dot. The place name stays a separate target.
          conflict.place=conflict.p
          Object.assign(conflict,{p,x,y,r,dot})
        }else conflict.others.push(p)
        continue
      }
      const key=Math.floor(x/cell)+Math.floor(y/cell)*10000
      const a={x,y,r,p,dot,others:[]}
      if(!map.has(key))map.set(key,[])
      map.get(key).push(a)
      targets.push(a)
    }
    const font=clamp(10+px*1.5,10,mobile()?13:16)
    t.font='700 '+font+'px Space, sans-serif'
    for(const a of targets){
      const p=a.place||a.p
      if(p.layer!=='place'&&!(px>2.3&&p.layer==='exit'))continue
      const text=p.name.toUpperCase(),width=t.measureText(text).width
      const dy=a.r+font/2+4
      const pos=[0,-.28,.28].flatMap(f=>[[a.x+f*width,a.y-dy],[a.x+f*width,a.y+dy]])
      pos.push([a.x+width/2+a.r+5,a.y],[a.x-width/2-a.r-5,a.y])
      for(const [u,y] of pos){
        if(y<10||y>sh-12)continue
        const x=clamp(u,6+width/2,sw-6-width/2)
        if(y===a.y&&Math.abs(x-u)>1)continue
        if(labels.some(l=>Math.abs(l.x-x)<(width+l.width)/2+6&&Math.abs(l.y-y)<font+2))continue
        if(targets.some(b=>a!==b&&!b.dot&&Math.abs(b.x-x)<width/2+b.r&&Math.abs(b.y-y)<font/2+b.r))continue
        a.label={x,y,text,width,font,p}
        labels.push(a.label)
        break
      }
    }
    for(const a of targets)if(a.dot&&labels.some(l=>Math.abs(l.x-a.x)<l.width/2+3&&Math.abs(l.y-a.y)<font/2+4))a.mask=true
  }
  function ring(x,y,r,fill,stroke,width=1){
    t.beginPath();t.arc(x,y,r,0,Math.PI*2)
    if(fill){t.fillStyle=fill;t.fill()}
    if(stroke){t.lineWidth=width;t.strokeStyle=stroke;t.stroke()}
  }
  function mark(a){
    if(a.mask)return
    const {x,y,r,p}=a,colour=types[p.layer][2],on=p===last,over=hovered===p
    // With an active photograph, keep the post anchored at its recorded
    // centre. Hollow out the glyph so the subject and lens stay visible.
    if(on&&shot?.occupied&&px>=4){
      ring(x,y,r+4,null,'#091119',4)
      ring(x,y,r+4,null,colour,2)
      return
    }
    if(on||over)ring(x,y,r+4,null,colour,2)
    if(a.dot){
      ring(x,y,r,over?'white':mint,'#031417',1.5)
      return
    }
    if(p.layer==='place'&&!on&&!seen.has(p.id)){
      ring(x,y,6,pale,'#0a1016',2);ring(x,y,2.5,'#0a1016')
      return
    }
    ring(x,y,r,on||over?colour:'#071219','#05090f',3)
    ring(x,y,r-.2,null,colour,1.4)
    const s=r*.063
    t.save();t.translate(x-12*s,y-12*s);t.scale(s,s)
    t.strokeStyle=on||over?'#061519':colour;t.lineWidth=2.3
    t.stroke(paths[p.layer]);t.restore()
    if(seen.has(p.id))ring(x+r*.72,y-r*.72,4,gold,'#04171b',1.3)
    const extra=a.others.filter(q=>q.layer!=='camera').length
    if(extra&&p.layer!=='place'){
      ring(x+r*.83,y+r*.69,6.6,colour,'#061519',1)
      t.font='700 9px Space, sans-serif';t.fillStyle='#061519';t.fillText(extra+1,x+r*.83,y+r*.69)
    }
  }
  function cone(v){
    const x=sx(v.x),y=sy(v.z),len=clamp(32*px,52,152)
    const grad=t.createRadialGradient(x,y,0,x,y,len)
    grad.addColorStop(0,'#79ffdad9');grad.addColorStop(.74,'#66ffdc51');grad.addColorStop(1,'#66ffdc00')
    t.beginPath();t.moveTo(x,y);t.arc(x,y,len,v.yaw-.52,v.yaw+.52);t.closePath()
    t.fillStyle=grad;t.fill()
    t.beginPath();t.moveTo(x,y);t.lineTo(x+Math.cos(v.yaw)*len*.72,y+Math.sin(v.yaw)*len*.72)
    t.strokeStyle='#b2ffeb';t.lineWidth=1.5;t.stroke()
    ring(x,y,5,mint,'#06171a',2)
  }
  // Show both journeys only on request. Keep the photo, filters and
  // selected pin intact while the user compares the first part of the walk.
  function walkControl(p){
    const end=points[p.walk.to]
    const [street,side]=p.walk.paths
    return `<button class="compare-walks" aria-pressed="${compareWalks}">
      <span>${compareWalks?'Hide routes':'Compare routes'} to ${end.name}</span>
      <span><b>Main · ${street.length} m</b><b>Service · ${side.length} m</b></span>
    </button>`
  }
  function walkLines(){
    const trip=last.walk
    t.save()
    for(const [i,path] of trip.paths.entries()){
      t.beginPath()
      for(const [x,z] of path.points)t.lineTo(sx(x),sy(z))
      t.setLineDash(i?[8,8]:[])
      t.lineWidth=6;t.strokeStyle='#081218de';t.stroke()
      t.lineWidth=3;t.strokeStyle=i?'#ffe07d':'#76ffdc';t.stroke()
    }
    t.restore()
    const to=points[trip.to]
    ring(sx(to.x),sy(to.z),16,'#0d151b88','#fff6de',2)
  }
  function comparePaths(button){
    if(!last?.walk)return
    compareWalks=!compareWalks
    button.setAttribute('aria-pressed',compareWalks)
    button.firstElementChild.textContent=(compareWalks?'Hide routes':'Compare routes')+' to '+points[last.walk.to].name
    if(compareWalks){
      if(layer==='compare'&&!withPins){withPins=true;setVisible()}
      const [width,height]=freeMap()
      const xs=[],zs=[]
      // Frame both early choices on a phone as well as a wide map. The
      // complete walks continue beyond this view and stay visible on zoom.
      for(const {points:path} of last.walk.paths){
        let left=180
        for(const [i,[x,z]] of path.entries()){
          if(i){
            const [u,v]=path[i-1],span=Math.hypot(x-u,z-v)
            if(span>left){
              xs.push(u+(x-u)*left/span);zs.push(v+(z-v)*left/span)
              break
            }
            left-=span
          }
          xs.push(x);zs.push(z)
        }
      }
      const x=Math.min(...xs),z=Math.min(...zs),right=Math.max(...xs),bottom=Math.max(...zs)
      zoom=Math.max(1.01,Math.min(width/(right-x+44),height/(bottom-z+60))/fit)
      centre({x:(x+right)/2,z:(z+bottom)/2},false)
    }else centre(last,true)
    moved()
  }
  function roads(){
    if(px<2||!enabled.has('place'))return
    t.font='700 11px Mono, monospace';t.lineWidth=3.5
    t.strokeStyle='rgba(11,20,22,.9)';t.fillStyle='#e6dcc7'
    for(const [text,x,z,u,v] of d.roads){
      const a=sx((x+u)/2),b=sy((z+v)/2)
      if(a<-50||a>sw+50||b<-50||b>sh+50)continue
      if(Math.hypot(x-u,z-v)*px<t.measureText(text).width+24)continue
      if(targets.some(i=>!i.dot&&Math.abs(i.x-a)<55&&Math.abs(i.y-b)<22))continue
      let rad=Math.atan2(v-z,u-x)
      if(Math.abs(rad)>Math.PI/2)rad+=Math.PI
      t.save();t.translate(a,b);t.rotate(rad)
      t.strokeText(text.toUpperCase(),0,0);t.fillText(text.toUpperCase(),0,0);t.restore()
    }
  }
  function draw(){
    frame=0
    t.setTransform(ratio,0,0,ratio,0,0);t.clearRect(0,0,sw,sh)
    t.lineJoin=t.lineCap='round'
    t.textAlign='center';t.textBaseline='middle'
    background()
    $('#less').disabled=zoom<=1
    $('#more').disabled=zoom>=Math.max(6,24/fit)
    if(clearPlate()){targets=[];return}
    arrange()
    blocks.draw(t,sx,sy,px,sw,sh,enabled.has('building'),filtered,last,hovered)
    roads()
    if(compareWalks&&last?.walk)walkLines()
    if(last?.stops)for(const [x,z] of last.stops)ring(sx(x),sy(z),6,'#210c10a0',hot,2)
    if(last?.scatter&&(showStarts||!shot?.occupied))for(const [x,z] of last.scatter)ring(sx(x),sy(z),2.7,types[last.layer][2]+'a0','#22070abe',.8)
    if(last?.radius)ring(sx(last.x),sy(last.z),last.radius*px,'#ffd28312',gold,1.5)
    if(last?.layer==='lock')for(const [x,z] of d.footprints.find(h=>h.id===last.inside).doors)
      ring(sx(x),sy(z),Math.max(11,1.7*px),'#ffae7026',types.lock[2],2)
    if(last?.layer==='dwell')ring(sx(last.x),sy(last.z),7*px,'#fe307847',hot,1.5)
    if(shot){
      if(!shot.occupied){
        t.beginPath();t.moveTo(sx(last.x),sy(last.z));t.lineTo(sx(shot.x),sy(shot.z))
        t.strokeStyle=mint;t.lineWidth=1.5;t.setLineDash([4,3]);t.stroke();t.setLineDash([])
      }
      cone(shot)
    }
    if(hovered?.shot&&hovered!==last)cone(images[hovered.shot])
    for(let i=targets.length-1;i>=0;i--)mark(targets[i])
    if(shot?.occupied&&px>=4){
      const [x,z]=shot.subject
      // These are discrete two-second samples. A straight line between
      // samples could incorrectly imply that an actor crossed a wall.
      for(const [u,v] of shot.track.slice(0,-1))ring(sx(u),sy(v),3.4,pale,'#151b1e',1.4)
      ring(sx(shot.x),sy(shot.z),5,mint,'#06171a',2)
      ring(sx(x),sy(z),7,hot,'#130e16',2)
      ring(sx(x),sy(z),3,'#261220',pale,1)
    }
    for(const {label:l} of targets)if(l){
      const {p}=l
      t.font='700 '+l.font+'px Space, sans-serif';t.lineWidth=4
      t.fillStyle=hovered===p?mint:types[p.layer][2];t.strokeStyle='#050d13'
      t.strokeText(l.text,l.x,l.y);t.fillText(l.text,l.x,l.y)
    }
  }
  function hit(x,y,pad){
    if(clearPlate())return
    let result,closest=Infinity
    for(const a of targets){
      if(a.mask)continue
      const l=a.label
      if(l&&Math.abs(l.x-x)<l.width/2&&Math.abs(l.y-y)<l.font/2+2)return a.place?{...a,p:a.place,others:[a.p,...a.others]}:a
      const dist=Math.hypot(a.x-x,a.y-y)
      if(dist>Math.max(a.r+3,pad))continue
      const score=Math.max(0,dist-a.r)+dist*.08
      if(score<closest){result=a;closest=score}
    }
    if(result)return result
    const p=blocks.at(...world([x,y]),filtered)
    if(p)return {p,x:sx(p.x),y:sy(p.z),others:[]}
  }
  function hideTip(){
    if(!hovered)return
    hovered=null;tip.hidden=true;canvas.style.cursor=''
    render()
  }
  function rollover(x,y){
    const a=hit(x,y,8)
    if(!a)return hideTip()
    if(a.p===hovered)return
    const p=hovered=a.p
    canvas.style.cursor='pointer'
    tip.innerHTML=`${p.shot?`<img src="${still(p.shot)}" alt="">`:icon(types[p.layer][1])}<div><small class="tag" style="color:${types[p.layer][2]}">${pinNames[p.layer]||types[p.layer][0]}</small>
        <b>${p.name}</b>${p.layer==='building'?blocks.pop(p):''}${a.others.length?`<span>+ ${a.others.length} nearby</span>`:''}</div>`
    tip.hidden=false
    const tw=tip.offsetWidth,th=tip.offsetHeight
    tip.style.left=clamp(a.x-tw/2,6,sw-tw-6)+'px'
    tip.style.top=(a.y>th+30?a.y-24-th:a.y+24)+'px'
    render()
  }

  const local=window.FieldHistory
  const nearName=p=>p.building||landmarks[p.near].name
  const isRoom=v=>points[v.tag]?.layer==='room'
  const viewName=v=>v.kind==='camp'?points[v.tag].name:v.kind==='start'?points[v.group].name:v.name
  const cameraData=v=>`${direction(v.yaw)} ${pad(bearing(v.yaw),3)}°`
  function viewTypes(v){
    const options={game:[v.night?'Dusk':'In game',still(v.tag)]}
    if(v.night)options.night=['Blackout',still(v.tag+'-night')]
    if(local)Object.assign(options,local.frames(v.tag))
    return options
  }
  function switches(v){
    const options=viewTypes(v)
    if(!options[mode]&&mode!=='compare')mode='game'
    return Object.keys(options).length<2?'':`<div class="tabs versions" aria-label="Image source">${Object.entries(options).map(([id,[label]])=>
      `<button data-mode="${id}" aria-pressed="${id===mode}">${label}</button>`).join('')}</div>`
  }
  function imageFor(v){
    const [label,src]=viewTypes(v)[mode==='compare'?'game':mode]
    return `<img class="plate" src="${src}" alt="${label} · ${viewName(v)} · ${cameraData(v)}" width="1280" height="720">`
  }
  function keyRoute(p){
    return `<span>${p.keyName} · search area</span>
      <a href="#map?district=${p.search[0]}&amp;pin=${p.search}">${names[p.search[0]]} · ${p.area}</a>`
  }
  const extras=p=>{
    if(shot&&p.id===shot.tag&&(supplies.includes(shot.group)||points[shot.group]?.layer==='job'))p=points[shot.group]
    if(p.layer==='dwell')return `<p>In <strong>${p.trials} of ${heat.runs} raids</strong> the same enemy appeared at least four times within 7 m here during the first two minutes. ${shot?`Nearest street view ${p.distance} m away.`:''}</p>`
    if(p.trials){
      const [low,high]=p.strength||p.size||[]
      const group=low===high?(low===1?'1 guard':low+' guards'):low+'–'+high+' guards'
      const route=p.stops?'<p>Patrols visit the three marked stops. Watch the side streets too. If a stop is exposed they can walk in from cover.</p>':''
      const shared=p.entry?'<p>Players and AI raiders can arrive here. The entrance view shows the way in and both exits.</p>'+resultButton(points[p.entry]):''
      return `${shot?.occupied?`<div class="field-key">
        <span>Camera</span><span>Enemy</span><span>Earlier positions</span></div>`:''}<p>${p.size?`<strong>${group}</strong> ${p.stops?'on patrol':'on watch'}. `:''}${p.layer==='patrol'?'On duty by 15 seconds in':'Present at the start of'} <strong>${p.trials} of ${heat.runs} simulated raids</strong>. ${p.scatter.length>1&&!shot?.occupied?'Dots show starting positions.':''}</p>${p.scatter.length>1&&shot?.occupied?`<button class="scatter" aria-pressed="${showStarts}">${icon('heat')} All starting positions ${icon('check')}</button>`:''}`
        +route+shared
    }
    if(p.layer==='start')return '<p>Players and AI raiders draw from the same entrances. Occupied or exposed starts are ruled out.</p>'+resultButton(points[p.rival])+'<p>Both routes end at the same shared start. Your two guaranteed extractions are on the opposite side of the district. Step onto the outer lights at either exit. Avoid the red ring for four seconds. Jump through the turquoise portal with Space.</p>'+p.exits.map(n=>resultButton(markers.find(q=>q.layer==='exit'&&q.name===n))).join('')
    if(p.layer==='lock')return `<div class="contract-links">
      <p>Carry the <strong>${p.keyName}</strong> and press F at either reader. Both doors stay open to everyone for the rest of this raid. Extract to keep your key.</p>
      ${keyRoute(p)}</div>`+resultButton(points[p.cache])
    if(p.layer==='keys')return `<div class="contract-links">
      <p>Search containers around <strong>${p.area}</strong> and check nearby militia. At most one copy spawns here per raid. The area can come up empty.</p>
      <p>${p.quest?'Extract with the key. Bring it to the other district and carry it to the reader.':'Use it here or extract to save it for another raid.'}</p>
      <span>Locked room</span><a href="#map?district=${p.lock[0]}&amp;pin=${p.lock}">${p.destination}</a></div>`
    if(p.layer==='job')return contractLinks(p)+(p.stair?resultButton(points[p.stair]):'')+(p.landmark?resultButton(points[p.landmark]):'')
    if(p.lock)return '<p>Inside a locked room. Check both entrances before unlocking.</p>'+resultButton(points[p.lock])
    if(p.layer==='gate')return `<p>${p.width.toFixed(1)} m opening. Check both sides before operating the door.</p>`
    if(p.model==='watchtower')return '<p>Enter under the platform. Both stairs reach the same deck. You can climb one side and leave by the other.</p>'+p.access.map(id=>resultButton(points[id])).join('')
    if(p.tower)return '<p>Start beneath the deck and turn at the landing. Cross the platform for a second way down.</p>'+resultButton(points[p.tower])
    if(p.layer==='stair'){
      const route={Single:'One straight flight.',Line:'Follow the straight flights across the level landings.',
        Angle:'Turn 90° on the landing.',Return:'Double back at the landing for the next flight.',
        Well:'Follow the stairs around the lightwell.',Wrap:'Follow three flights around the central opening.',
        Branch:'Take the middle flight up, then either side to the gallery.'}
      const book=p.book?'<div id="stair-plan"></div>':''
      const sites=p.book?p.book.levels.flatMap(l=>l.stock.map(s=>s[4])):p.supplies||[]
      return '<p><strong>'+p.levels+' floors</strong> connected. '+(route[p.form]||'Walk up the stairs.')+'</p>'+book+
        sites.map(id=>resultButton(points[id])).join('')
    }
    const cashTip='Press F to search for CR. Ctrl-click a stack to take it. Extract to move your cash to the stash.'
    if(p.stair){
      const where=(p.level===1?'One floor up':p.level===2?'Two floors up':p.level+' floors up')+' · '+p.room
      const find=p.cash?cashTip:p.layer==='medicine'?'Look for the first aid trolley. The kit starts with two bandages or a trauma kit.':
        p.layer==='loose'?'Look on the work surface. The spot can be empty.':'Search the container with F.'
      return '<p><strong>'+where+'</strong></p><p>'+find+'</p>'+resultButton(points[p.stair])
    }
    if(p.shelf){
      const side=direction(Math.atan2(p.approach[1]-p.z,p.approach[0]-p.x))
      return '<p>Check the <strong>'+tiers[p.shelf]+' shelf</strong> of the red rack from the '+side+' aisle. Aim at the item and press F. The shelf can be empty.</p>'
    }
    if(p.cash)return '<p>'+cashTip+'</p>'
    if(p.name==='Freight case')return '<p>Look for two pink straps. Aim at the case and press F to search.</p>'
    if(p.layer==='ammo')return '<p>Search the ammunition tin. These boxes contain cartridges only.</p>'
    if(p.layer==='rounds')return '<p>Loose cartridges on a work surface. Check the calibre before packing.</p>'
    if(p.openGun)return '<p>Possible loose weapon. Look for matching cartridges nearby.</p>'
    const landmark=landmarks[shot?.group]||landmarks[p.pin]
    if(landmark)return '<p>'+landmark.signal+'</p>'+(landmark.job?resultButton(points[landmark.job]):'')
    if(p.layer==='building'&&p.doors.length)return '<p>Arrows show the way in. Gold marks a sliding door.</p>'
    if(p.layer==='loose')return '<p>Possible loose item. Check the surface when you pass through.</p>'
    if(p.layer==='cache')return '<p>A buried dead drop. Its contents change each raid.</p>'
    if(p.layer==='boot')return '<p>Search the boot from the rear of the vehicle.</p>'
    if(p.layer==='bags'||p.layer==='medicine'||p.layer==='stores'||p.layer==='weapons')return '<p>Search this container in the field. Contents vary by raid.</p>'
    if(p.layer==='exit')return `<p>Guaranteed from the ${p.z>0?'north':'south'} entries. Enter the lit pad. The centre burns while the portal charges. Stay on the outer band for four seconds, then jump through with Space. Leaving resets the charge.${p.service?' The breakers can also open this route for 90 seconds. Press F at the pad to call it.':''}</p>`
    if(p.layer==='switch')return p.id.endsWith('03')?'<p>Some telephone calls open the freight lift for 82 seconds. Amber means standby. The lamp flashes in the final six seconds. Wait inside the car, clear of the red ring, for four seconds. Jump through the turquoise portal with Space before the lift closes.</p>':'<p>Read the pulses. Operate both breakers in order to open the service exit for 90 seconds.</p>'
    if(p.layer==='phone')return '<p>When it rings, press F and listen to the end. Some calls activate the freight lift.</p>'+resultButton(points[K+'F03'])
    return ''
  }
  const related=p=>p.mesh?`<button class="go-detail" data-mesh="${p.mesh}">${icon('mesh')} Inspect mesh ${icon('arrow')}</button>`:p.model?`<button class="go-detail" data-model="${p.model}">${icon('cube')} Inspect 3D model ${icon('arrow')}</button>`:
    (p.cast||[]).map(id=>`<button class="go-detail" data-actor="${id}">${icon('turn')} ${variants[id]} ${icon('arrow')}</button>`).join('')
  function angleName(v){
    const end=v.tag.split('-').at(-1)
    if(points[v.group]?.layer==='building')return v.name.split(' / ').at(-1)
    if(end.startsWith('feature'))return v.name
    if(v.kind==='floor')return 'Upstairs'
    if(v.kind==='hall')return 'Inside'
    if(sets[v.group].length===2&&!landmarks[v.group])return cameraData(v)
    return kinds[v.kind]||v.name
  }
  function angles(v,thumbs=false){
    const list=sets[v.group]
    if(list.length===1&&!thumbs)return ''
    const next=thumbs?nearby(v):[]
    const here=list.length===1?'':list.map(e=>
      `<button data-angle="${e.tag}" aria-pressed="${e===v}">${thumbs?`<img loading="lazy" alt="" src="${still(e.tag)}">`:''}<span>${angleName(e)}</span></button>`).join('')
    return `<div class="angles${thumbs?' large':''}" aria-label="${thumbs?'Angles and nearby views':'Angles'}">${here}
      ${next.length?`<b class="mini">Nearby</b>${next.map(q=>{
        const id=['start','span','exit'].includes(q.kind)?q.group:q.tag
        return `<button data-move="${id}" title="${viewName(q)} · ${cameraData(q)}"><img src="${still(q.tag)}" alt="">
          <em>${q.occupied?icon('heat'):icon('camera')}${Math.round(distance(v,q))} m</em><span>${viewName(q)}</span></button>`
      }).join('')}`:''}</div>`
  }
  // The compass is line-of-sight navigation. This strip is for jumping
  // between locations, including a neighbouring encounter behind cover.
  function nearby(v){
    const groups=new Set([v.group])
    const choices=views.filter(q=>['camp','site','front','skyline','span','exit','petrol','start'].includes(q.kind)
      &&q.group!==v.group&&points[q.tag]&&distance(v,q)>2&&distance(v,q)<190)
      .sort((a,b)=>distance(a,v)-distance(b,v))
    const found=[]
    for(const q of choices)if(!groups.has(q.group)){
      groups.add(q.group);found.push(q)
    }
    const list=found.slice(0,4)
    if(!list.some(q=>q.occupied)&&found.some(q=>q.occupied))list[list.length-1]=found.find(q=>q.occupied)
    if(list.length>=3&&list.every(q=>q.occupied)&&found.some(q=>!q.occupied))list[list.length-1]=found.find(q=>!q.occupied)
    return list
  }
  function links(v){
    if(!v.links)return ''
    return `<div class="compass" aria-label="Photos from nearby positions">${[3,0,1,2].map(i=>{
      const q=images[v.links[i]]
      if(!q)return ''
      const a=['Ahead','Right','Behind','Left'][i]
      return `<button data-move="${q.tag}" data-axis="${i}" title="${viewName(q)} · ${Math.round(distance(q,v))} m">${icon('arrow')} ${a} <small>${Math.round(distance(q,v))} m</small></button>`
    }).join('')}</div>`
  }
  function resultButton(p){
    return `<button data-pin="${p.id}" class="result" style="--c:${types[p.layer][2]}">${icon(types[p.layer][1])}
      <span>${p.name}<small>${nearName(p)} · ${p.id}</small></span>${icon('next')}</button>`
  }
  function contractLinks(p){
    if(!p.code)return ''
    const jobs=Object.values(window.AtlasContracts).flat()
    const link=q=>`<a href="#map?district=${q.id[0]}&amp;pin=${q.id}">${q.trader} · ${q.name}</a>`
    const group=(label,list)=>list.length?'<span>'+label+'</span>'+list.map(link).join('<br>'):''
    return `<div class="contract-links"><p>${p.brief}</p>
      <b>${p.pay} CR</b>${p.reward==='Cash only'?'':' · '+p.reward}
      ${p.search?keyRoute(p)+'<p>Extract with the key, then bring it on this job.</p>'+resultButton(points[p.lock]):''}
      ${group('Requires',jobs.filter(j=>p.needs.includes(j.code)))}
      ${group('Opens',jobs.filter(j=>j.needs.includes(p.code)))}
      ${p.cash?'<p>Search for CR here. Extract to move your cash to the stash.</p>':''}</div>`
  }
  function objective(p){
    const floor=p.level?'Upstairs · '+p.room:'Ground floor'
    const container=p.level?p.container.replace(/\s*\/\s*upstairs$/i,''):p.container
    const place=p.radius?p.building:floor+' · '+container
    const what=p.goal==='leave'?'Search, then choose '+p.item:p.item
    return `<div class="objective"><strong>${p.code} · ${p.optional?'Optional':'Story'} · ${p.trader}</strong>
      <p>${place}<br><b>${what}.</b> Extract and hand in at Traders (T).</p></div>`
  }
  let neighbours=[],fromSearch=null
  function floorCard(stair){
    const host=points[stair.inside],book=stair.book,box=$('#stair-plan',readout)
    const tabs=document.createElement('div')
    tabs.className='tabs'
    tabs.setAttribute('role','group')
    tabs.setAttribute('aria-label','Select floor')
    const title=document.createElement('strong'),notes=document.createElement('small')
    title.setAttribute('aria-live','polite')
    box.append(tabs,title)
    const [w,h]=book.size
    const paper=floorElement(box,'svg',{viewBox:[-1.3,-1.3,w+2.6,h+2.6].join(' '),role:'group'})
    const north=floorElement(paper,'title',{},'Floor plan')
    const group=floorElement(paper,'g',{})
    box.append(notes)
    function floor(i) {
      const here=book.levels[i]
      for(const [j,tab] of [...tabs.children].entries())tab.setAttribute('aria-pressed',i===j)
      title.textContent=host.rooms[i]
      north.textContent=stair.building+' · '+title.textContent
      paper.setAttribute('aria-label',north.textContent)
      group.replaceChildren()
      drawFurnishedFloor(group,book,i,points,fromSearch?.id)
      for(const button of $$('.under > .result[data-pin]',readout)){
        button.hidden=(points[button.dataset.pin].level||0)!==i
      }
      const count=here.stock.length,lift=book.route.lift
      const shaft=lift?(lift.kind==='Dumbwaiter'?' · Hoist closed':' · Lift closed'):''
      notes.textContent='● '+count+(count===1?' search':' searches')+'   ○ Stand here'+shaft
    }
    for(const [i,label] of host.rooms.entries()){
      const tab=document.createElement('button')
      tab.type='button'
      tab.textContent=i?'L'+i:'Ground'
      tab.setAttribute('aria-label',tab.textContent+' · '+label)
      tab.onclick=()=>floor(i)
      tabs.append(tab)
    }
    const open=e=>{
      const hit=e.target.closest('[data-search]')
      if(hit){e.preventDefault();choose(points[hit.dataset.search])}
    }
    paper.onclick=open
    paper.onkeydown=e=>{if(e.key==='Enter'||e.key===' ')open(e)}
    floor(fromSearch?.level||0)
  }
  function inspect(){
    if(!last){readout.hidden=true;readout.innerHTML='';return}
    const p=last,[category,glyph,c]=types[p.layer],building=p.layer==='building'
    const extrasList=[...new Set(neighbours)].filter(x=>x!==p&&(!photos.includes(x.layer)||images[x.shot].group!==shot?.group))
    readout.style.setProperty('--c',c)
    readout.hidden=false
    readout.innerHTML=`<div class="ligne card-top">
        <div class="tag">${icon(glyph)} ${pinNames[p.layer]||category}</div><div class="actions">
        ${square('bookmark','save',seen.has(p.id)?'Remove from saved places':'Save place')}${square('dismiss','x','Close place')}</div></div>
      <div class="card-copy">
        ${p.keyIcon?`<a class="key-model" href="#topology?id=stash-${p.keyIcon}" aria-label="Inspect ${p.keyName||p.name} in 3D">
          <img width="60" height="60" src="../media/items/${p.keyIcon}.webp" alt=""></a>`:''}
        <h2>${p.name}</h2><small>${p.address?p.address+' · ':''}${p.layer==='place'||building?d.name:(p.room&&!p.level?p.room:nearName(p))} &nbsp;/&nbsp; ${p.id}</small>
        ${building?blocks.details(p):p.layer==='job'?objective(p):p.walk?walkControl(p):''}</div>
      ${shot?`${switches(shot)}
      <button class="open-shot" aria-label="Open photo">${imageFor(shot)}<span>${icon('full')} Open photo</span></button>`:''}
      <div class="under">${shot?`<div class="ligne caption"><b>${shot.occupied?'In motion · +'+shot.seconds+'s':kinds[shot.kind]||shot.name}</b><span>${cameraData(shot)}</span></div>
      ${angles(shot)}${links(shot)}`:''}${building?'':blocks.details(p)}${extras(p)}${related(p)}
      ${p.inside?`<button class="go-detail" data-pin="${p.inside}">${icon('building')} Entrances · ${p.building} ${icon('arrow')}</button>`:
        !shot?`<button class="go-detail" data-pin="${p.near}">${icon('camera')} Nearby photo · ${nearName(p)} ${icon('arrow')}</button>`:''}
      ${extrasList.length?`<details class="also"><summary>Nearby markers (${extrasList.length})</summary>${extrasList.map(resultButton).join('')}</details>`:''}
      </div>`
    if(p.book)floorCard(p)
    $('#bookmark').setAttribute('aria-pressed',seen.has(p.id))
    readout.scrollTop=0
    if(walk.open)showWalk()
  }
  function mini(v){
    const a=clamp((v.x-x0)/w,0,1)*100,b=clamp((v.z-z0)/h,0,1)*100
    return `<button class="locator" aria-label="Return to the map" style="background-image:url(tiles/${K}-plan.webp?v=4)">
      <i style="left:${a}%;top:${b}%;transform:rotate(${v.yaw}rad)"></i></button>`
  }
  function showWalk(){
    if(!shot)return
    const v=shot
    const extra=local?.compare(v.tag)
    const compare=mode==='compare'&&extra
    const buttons=switches(v)
    walk.innerHTML=`<div class="walk-header">
       <button class="quiet" id="to-map">${icon('prev')} <span>${d.name}</span></button>
       <div><h2>${viewName(v)}</h2><small>${v.tag} &nbsp; / &nbsp; ${cameraData(v)}${v.occupied?' &nbsp; / &nbsp; +'+v.seconds+'s':''}</small></div>
       ${square('close-walk','x','Close photo')}</div>
       <div class="sources">${buttons}${extra?'<button class="quiet" id="compare">Compare</button>':''}</div>
       <div class="panorama${compare?' split':''}">${compare?extra:imageFor(v)}${mini(v)}
       ${sets[v.group].length>1?`${square('angle-prev','prev','Previous angle')}${square('angle-next','next','Next angle')}`:''}</div>
       <div class="walk-links">${links(v)}${angles(v,true)}</div>`
    if(!walk.open)walk.showModal()
    const chosen=$('.angles [aria-pressed=true]',walk)
    if(chosen)chosen.scrollIntoView({block:'nearest',inline:'nearest'})
  }
  function closePlace(){
    if(walk.open)walk.close()
    compareWalks=false;last=shot=fromSearch=null;neighbours=[]
    inspect();constrain();setVisible();keep()
  }
  function centre(p,focus){
    const [width,height]=freeMap()
    if(focus){
      const detail=p.layer==='building'?Math.min(11,Math.min(width*.85,height*.8)/(2*p.reach)):
        shot?.occupied?clamp(Math.min(width,height)/43,5,12):p.layer==='job'||p.layer==='lock'||p.stair||p.book?8:3.5
      zoom=p.radius?Math.max(1,Math.min(width,height)*.42/(p.radius*fit)):Math.max(zoom,Math.min(24/fit,detail/fit))
    }
    constrain()
    cx=p.x+(sw-width)*.5/px
    cz=p.z+(sh-height)*.5/px
    constrain()
  }
  function choose(p,stack=[],focus=true,v=images[p?.shot]){
    if(!p)return
    panel(false);hideTip();heatFolded=true
    fromSearch=p.book&&last?.inside===p.inside&&last.approach?last:null
    compareWalks=false;last=p;shot=v;if(!v?.night||mode!=='night')mode='game'
    if(layer==='compare')withPins=true
    neighbours=stack
    setVisible()
    inspect()
    if(focus){
      if(mobile())sync()
      centre(v===images[p.shot]?p:v,true)
    }
    keep()
  }
  function angle(v){
    if(!v||!last)return
    if(photos.includes(last.layer))last=points[v.tag]
    shot=v;if(!v.night||mode!=='night')mode='game'
    inspect()
    const [width,height]=freeMap()
    if(sx(v.x)<28||sy(v.z)<28||sx(v.x)>width-28||sy(v.z)>height-28)centre(v,false)
    setVisible();keep()
  }
  function step(j){
    if(!shot)return
    const list=sets[shot.group]
    angle(list[(list.indexOf(shot)+j+list.length)%list.length])
  }
  function forward(axis){
    const tag=shot?.links?.[axis]
    if(tag&&points[tag])choose(points[tag])
  }
  function showGround({rings}){
    let left=Infinity,top=Infinity,right=-Infinity,bottom=-Infinity
    for(const polygon of rings)for(const ring of polygon)for(let i=0;i<ring.length;i+=2){
      left=Math.min(left,ring[i]);right=Math.max(right,ring[i])
      top=Math.min(top,ring[i+1]);bottom=Math.max(bottom,ring[i+1])
    }
    const [width,height]=freeMap()
    // Fit the extent in the visible part of the map, clear of the overlay controls.
    zoom=Math.min(width*.78/(right-left),height*.6/(bottom-top))/fit
    centre({x:(left+right)/2,z:(top+bottom)/2},false)
    hideTip();render();keep()
  }
  function action(e){
    const button=e.target.closest('button')
    if(!button)return
    const {mode:m,move:moved,angle:a,pin,model,mesh,actor}=button.dataset
    if('plot' in button.dataset)showGround(d.land.parcels[button.dataset.plot])
    else if('court' in button.dataset)showGround(d.land.shared[button.dataset.court])
    else if(m){mode=m;inspect();keep()}
    else if(moved)choose(points[moved])
    else if(a)angle(images[a])
    else if(pin)choose(points[pin],neighbours.includes(points[pin])?[...neighbours,last]:[])
    else if(actor)go('turntables',{id:actor})
    else if(mesh)go('topology',{id:mesh})
    else if(model)go('props',{id:model})
    else if(button.classList.contains('open-shot'))showWalk()
    else if(['close-walk','to-map'].includes(button.id)||button.classList.contains('locator'))walk.close()
    else if(button.id==='angle-prev')step(-1)
    else if(button.id==='angle-next')step(1)
    else if(button.id==='compare'){mode='compare';showWalk()}
    else if(button.id==='dismiss'){closePlace();canvas.focus()}
    else if(button.classList.contains('compare-walks'))comparePaths(button)
    else if(button.classList.contains('scatter')){
      showStarts=!showStarts;button.setAttribute('aria-pressed',showStarts);render()
    }
    else if(button.id==='bookmark'){
      const id=last.id
      if(seen.has(id))seen.delete(id);else seen.add(id)
      try{localStorage.setItem('dc-atlas-marks-'+K,JSON.stringify([...seen]))}catch{}
      $('#saved b').textContent=seen.size
      inspect();setVisible()
      $('#bookmark').focus()
    }
  }
  readout.onclick=action;walk.onclick=action
  walk.onclose=()=>{if(mode==='compare'){mode='game';inspect()}$('.open-shot')?.focus({preventScroll:true})}

  function panel(open){
    const show=mobile()&&open
    root.classList.toggle('show-layers',show)
    $('.shade').hidden=!show
    $('#layers').setAttribute('aria-expanded',show)
    $('.filters').inert=mobile()&&!show
    $('.map-area').inert=show
    if(show)$('#hide-panel').focus()
  }
  const searchOrder=p=>{
    const q=search.value.trim().toLowerCase()
    if(p.id.toLowerCase()===q)return -20
    if(p.name.toLowerCase()===q)return -10+rankOf(p)
    return rankOf(p)
  }
  function setVisible(){
    const q=search.value.trim().toLowerCase().replace(/[’']/g,'').split(/\s+/).filter(Boolean)
    const cash=q.length===1&&q[0]==='cr'
    if(cash!==cashOnly){cashOnly=cash;keep()}
    visible=markers.filter(p=>enabled.has(p.layer)||p===last).sort((a,b)=>rankOf(a)-rankOf(b))
    filtered=q.length||isSaved?markers.filter(p=>(!isSaved||seen.has(p.id))&&q.every(k=>k==='cr'?p.cash:p.query.includes(k)))
      .sort((a,b)=>searchOrder(a)-searchOrder(b)):null
    answers.hidden=!filtered
    $('#buckets').hidden=!!filtered
    $('.simple').hidden=!!filtered
    if(filtered){
      answers.innerHTML=`<div class="bucket-label"><span class="tag">${filtered.length} ${isSaved?'saved':filtered.length===1?'result':'results'}</span><button class="mini" id="clear">Clear ${icon('x')}</button></div>
          ${filtered.length?'':`<p>${isSaved?'No saved places here. Bookmark a marker to keep it in this browser.':'No matching markers. Try a building code, trader or contract.'}</p>`}
          <div id="matches"></div>`
      let limit=0
      function more(){
        $('#next-match')?.remove()
        $('#matches').insertAdjacentHTML('beforeend',filtered.slice(limit,limit+50).map(resultButton).join(''))
        limit+=50
        if(limit<filtered.length){
          answers.insertAdjacentHTML('beforeend',`<button id="next-match" class="go-detail">More results ${icon('down')}</button>`)
          $('#next-match').onclick=more
        }
      }
      more()
      $('#clear').onclick=()=>{isSaved=false;search.value='';setVisible();search.focus()}
    }
    for(const b of $$('[data-filter]'))b.setAttribute('aria-pressed',enabled.has(b.dataset.filter))
    for(const b of $$('[data-bucket]')){
      const [name,items]=sections[b.dataset.bucket]
      b.textContent=items.every(k=>enabled.has(k))?'Hide':'Show all'
      b.setAttribute('aria-label',b.textContent+' '+name.toLowerCase())
    }
    for(const b of $$('[data-skin]'))b.setAttribute('aria-pressed',b.dataset.skin===layer)
    for(const b of $$('[data-band]'))b.setAttribute('aria-pressed',Number(b.dataset.band)===heatType)
    for(const b of $$('[data-only]')){
      const layers=presets[b.dataset.only].filter(k=>counts[k])
      b.setAttribute('aria-pressed',!filtered&&layers.length===enabled.size&&layers.every(k=>enabled.has(k)))
    }
    mixture.hidden=layer!=='compare'
    $('#scale').hidden=!mixture.hidden
    slider.value=mix
    updateMix()
    for(const b of $$('[data-blend]'))b.setAttribute('aria-pressed',(b.dataset.blend==='cut')===curtain)
    $('#mix-pins').setAttribute('aria-pressed',withPins)
    $('#activity').setAttribute('aria-pressed',heatVisible)
    $('#activity').setAttribute('aria-expanded',heatVisible&&!heatFolded)
    $('#heat-info').hidden=!heatVisible||heatFolded
    for(const b of $$('#reel button'))b.setAttribute('aria-pressed',b.dataset.pin===last?.id||b.dataset.pin===shot?.tag)
    render()
  }
  function filter(groups,on){
    if(on&&layer==='compare')withPins=true
    restoreLayers=null
    for(const a of groups)if(on)enabled.add(a);else enabled.delete(a)
    const current=$('#film-type').value
    if(on&&groups.length===1&&photos.includes(groups[0]))filmstrip(groups[0])
    else if(!on&&photos.includes(current)&&groups.includes(current))filmstrip(photoCollection())
    if(!on&&last&&groups.includes(last.layer))closePlace()
    else {setVisible();keep()}
  }
  answers.onclick=action
  search.oninput=()=>{isSaved=false;setVisible();answers.scrollTop=0}
  search.onkeydown=e=>{
    if(e.key==='Enter'&&filtered?.length){choose(filtered[0]);search.blur()}
    if(e.key==='ArrowDown'){$('.result',answers)?.focus();e.preventDefault()}
  }
  $('#layers').onclick=()=>panel(true)
  $('.shade').onclick=$('#hide-panel').onclick=()=>{panel(false);$('#layers').focus()}
  $('#saved').onclick=()=>{isSaved=true;search.value='';setVisible()}
  for(const b of $$('[data-filter]'))b.onclick=()=>filter([b.dataset.filter],!enabled.has(b.dataset.filter))
  for(const b of $$('[data-bucket]'))b.onclick=()=>{
    const group=sections[b.dataset.bucket][1]
    filter(group,!group.every(k=>enabled.has(k)))
  }
  for(const b of $$('.collapse'))b.onclick=()=>{
    const list=$('.rows',b.closest('.bucket'))
    list.hidden=!list.hidden;b.setAttribute('aria-expanded',!list.hidden)
  }
  for(const b of $$('[data-zone]'))b.onclick=()=>{
    if(b.dataset.zone!==K)go('map',{district:b.dataset.zone,base:layer,blend:layer==='compare'?mix:null,split:curtain?1:null,markers:withPins?1:null,activity:heatVisible?heatType:null,layers:[...enabled].join(',')||'off'})
  }
  for(const b of $$('[data-only]'))b.onclick=()=>{
    const group=b.dataset.only,back=b.getAttribute('aria-pressed')==='true'
    if(layer==='compare')withPins=true
    if(!restoreLayers&& !back)restoreLayers=[...enabled]
    const show=back?(restoreLayers??defaults):presets[group]
    if(back)restoreLayers=null
    enabled.clear()
    show.filter(k=>counts[k]).forEach(k=>enabled.add(k))
    isSaved=false;search.value=''
    heatFolded=true
    closePlace()
    filmstrip(back?photoCollection():group==='threats'?'occupied':group==='loot'?'supplies':'places')
  }
  $('#all').onclick=()=>filter(Object.keys(counts),true)
  $('#none').onclick=()=>filter(Object.keys(types),false)
  $('#default').onclick=()=>{
    enabled.clear();defaults.forEach(k=>enabled.add(k));heatVisible=false;restoreLayers=null
    filmstrip('places')
    layer='plan';zoom=1;constrain()
    closePlace()
  }
  function updateMix(){
    $('output',mixture).textContent=(100-mix)+'%  /  '+mix+'%'
    slider.setAttribute('aria-valuetext',mix+' percent aerial')
  }
  slider.oninput=()=>{mix=Number(slider.value);updateMix();render()}
  slider.onchange=keep
  for(const b of $$('[data-blend]'))b.onclick=()=>{curtain=b.dataset.blend==='cut';setVisible();keep()}
  $('#mix-pins').onclick=()=>{
    withPins=!withPins
    if(!withPins){heatVisible=false;closePlace()}
    else {setVisible();keep()}
  }
  for(const b of $$('[data-skin]'))b.onclick=()=>{
    layer=b.dataset.skin
    if(layer==='compare'){
      heatVisible=false
      withPins=!!last
      if(!last)hideTip()
    }
    setVisible();keep()
  }
  for(const b of $$('[data-band]'))b.onclick=()=>{heatType=Number(b.dataset.band);setVisible();keep()}
  function heatPanel(show,fold=false){
    if(show&&layer==='compare')withPins=true
    heatVisible=show;heatFolded=fold
    setVisible();keep()
  }
  $('#activity').onclick=()=>heatPanel(!heatVisible||heatFolded)
  $('#heat-off').onclick=()=>heatPanel(false)
  $('#heat-fold').onclick=()=>heatPanel(true,true)
  $('#more').onclick=()=>zoomAt(sw/2,sh/2,1.5)
  $('#less').onclick=()=>zoomAt(sw/2,sh/2,1/1.5)
  $('#fit').onclick=()=>{zoom=1;constrain();moved()}
  $('#widen').onclick=()=>{
    const full=root.classList.toggle('wide')
    $('#widen').setAttribute('aria-pressed',full)
    $('#widen').title=full?'Restore map':'Expand map'
    $('#widen').setAttribute('aria-label',$('#widen').title)
    sync()
  }
  const strip=$('#reel')
  const collections={
    supplies,
    jobs:markers.filter(p=>p.layer==='job').map(p=>p.id),
    camera:markers.filter(p=>p.layer==='camera').map(p=>p.id),
    room:markers.filter(p=>p.layer==='room').map(p=>p.id),
    places:[...new Set([...home[K].map(i=>K+'-feature'+i),...sites.map(s=>points[s.id].shot),
      ...views.filter(v=>['span','exit','hall'].includes(v.kind)).map(v=>v.tag)])],
    starts:markers.filter(p=>p.layer==='start').map(p=>p.id),
    occupied:markers.filter(p=>p.portrait).map(p=>p.id)
  }
  function photoCollection(){
    const active=photos.filter(t=>enabled.has(t))
    return active.length===1?active[0]:'places'
  }
  function filmstrip(key){
    $('#film-type').value=key
    strip.innerHTML=collections[key].map((id,i)=>{
      const p=points[id],v=images[p.shot],name=key==='places'?v.name.split(' / ')[0]:p.name
      return `<button data-pin="${id}" aria-pressed="${id===last?.id||id===shot?.tag}" title="${name} · ${cameraData(v)}">
        <img ${i>3?'loading="lazy"':''} src="${still(v.tag)}" alt=""><span>${name}</span>${icon(key==='places'?'camera':types[p.layer][1])}</button>`
    }).join('')
    strip.scrollLeft=0
  }
  function initialCollection(){
    if(last?.portrait)return 'occupied'
    if(last?.layer==='start')return 'starts'
    if(last?.layer==='job'||points[shot?.group]?.layer==='job')return 'jobs'
    // A photographed supply and the supply itself have separate pins.
    if(photos.includes(last?.layer))return last.layer
    if(supplies.includes(last?.id)||supplies.includes(shot?.group))return 'supplies'
    return photoCollection()
  }
  filmstrip(initialCollection())
  $('#film-type').onchange=e=>filmstrip(e.target.value)
  strip.onclick=action
  const slide=n=>strip.scrollBy({left:n*Math.max(154,strip.clientWidth*.78),behavior:matchMedia('(prefers-reduced-motion: reduce)').matches?'instant':'smooth'})
  $('#prev-rail').onclick=()=>slide(-1)
  $('#next-rail').onclick=()=>slide(1)
  const cursor=e=>{
    const r=canvas.getBoundingClientRect()
    return [e.clientX-r.left,e.clientY-r.top]
  }
  const pointers=new Map()
  let movedBy=0
  const midpoint=([a,b])=>[(a[0]+b[0])/2,(a[1]+b[1])/2,Math.hypot(a[0]-b[0],a[1]-b[1])]
  canvas.onpointerdown=e=>{
    if(e.button!==0||pointers.size>1)return
    e.preventDefault();hideTip()
    if(heatVisible&&!heatFolded)heatPanel(true,true)
    canvas.focus({preventScroll:true});canvas.setPointerCapture(e.pointerId)
    canvas.style.cursor='grabbing'
    movedBy=pointers.size?100:0
    pointers.set(e.pointerId,cursor(e))
  }
  canvas.onpointermove=e=>{
    const current=cursor(e),was=pointers.get(e.pointerId)
    if(!was){
      if(!pointers.size&&e.pointerType==='mouse'&&!motion)rollover(...current)
      return
    }
    const before=pointers.size>1?midpoint([...pointers.values()]):was
    pointers.set(e.pointerId,current)
    const after=pointers.size>1?midpoint([...pointers.values()]):current
    movedBy+=Math.hypot(current[0]-was[0],current[1]-was[1])
    if(before[2]&&after[2])zoomAt(before[0],before[1],after[2]/before[2])
    cx+=(before[0]-after[0])/px;cz+=(before[1]-after[1])/px
    constrain();moved()
  }
  canvas.onpointerleave=hideTip
  canvas.onpointercancel=canvas.onlostpointercapture=e=>{pointers.delete(e.pointerId);canvas.style.cursor=''}
  canvas.onpointerup=e=>{
    if(!pointers.delete(e.pointerId))return
    canvas.style.cursor=''
    if(movedBy>6||pointers.size)return
    const [x,y]=cursor(e)
    const a=hit(x,y,e.pointerType==='mouse'?8:16)
    if(!a){closePlace();return}
    if(a.p===last&&shot)showWalk()
    else choose(a.p,a.others,true)
  }
  listener(canvas,'wheel',e=>{
    e.preventDefault()
    const delta=clamp(e.deltaY*(e.deltaMode===1?17:1),-240,240)
    zoomAt(...cursor(e),Math.exp(-delta*(e.ctrlKey?.009:.0027)))
  },{passive:false})
  listener(document,'keydown',e=>{
    if(e.altKey||e.ctrlKey||e.metaKey||$('#lightbox').open||$('#address').open)return
    const key=e.key.toLowerCase()
    if(walk.open){
      if(key==='arrowleft'||key==='arrowright')step(key==='arrowleft'?-1:1)
      else if(['w','d','s','a'].includes(key))forward(['w','d','s','a'].indexOf(key))
      return
    }
    if(key==='escape'){
      if(heatVisible&&!heatFolded){heatPanel(true,true);$('#activity').focus()}
      else if(filtered){isSaved=false;search.value='';setVisible();search.blur()}
      else if(root.classList.contains('show-layers'))panel(false)
      else if(last)closePlace()
      else if(root.classList.contains('wide'))$('#widen').click()
      return
    }
    if(e.target.nodeName==='INPUT')return
    if(e.key==='/'){
      e.preventDefault();if(mobile())panel(true)
      if(!mobile()&&root.classList.contains('wide'))$('#widen').click()
      search.focus();search.select();return
    }
    if(e.target!==canvas)return
    if(['+','='].includes(key))$('#more').click()
    else if(key==='-')$('#less').click()
    else if(key==='0')$('#fit').click()
    else if(key==='enter'&&last)showWalk()
    else if(key.startsWith('arrow')){
      e.preventDefault()
      const advance=(e.shiftKey?160:70)/px
      if(key==='arrowup'||key==='arrowdown')cz+=key==='arrowup'?-advance:advance
      else cx+=key==='arrowleft'?-advance:advance
      constrain();moved()
    }
  })
  const observer=new ResizeObserver(sync)
  observer.observe(clip)
  listener(window,'resize',()=>{if(!mobile()||!root.classList.contains('show-layers'))panel(false)})
  sync()
  panel(false)
  if(last){
    const candidate=images[params.get('shot')]
    if(shot&&sets[shot.group].includes(candidate))shot=candidate
    if(shot?.night&&params.get('light')==='night')mode='night'
    inspect()
    if(mobile())sync()
  }
  const view=params.get('view')?.split(',').map(Number)
  if(view?.length===3&&view.every(Number.isFinite)){
    ;[cx,cz,zoom]=view
    constrain()
  }else if(last)centre(last,true)
  else if(mobile()&&sh>sw&&sw<600){
    zoom=Math.min(2.55,(sh-122)/(fit*h))
    constrain()
  }
  setVisible();keep()
  document.fonts.ready.then(render)
  return {stop(){
    if(walk.open)walk.close()
    observer.disconnect();stop.abort();clearTimeout(timer);cancelAnimationFrame(frame)
    imageStore.clear()
  }}
}
