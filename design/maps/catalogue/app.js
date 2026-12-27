'use strict'
const el = id => document.getElementById(id)
const escapeText = value => String(value ?? '').replace(/[&"'<>]/g, c => ({
  '&':'&amp;', '"':'&quot;', "'":'&#39;', '<':'&lt;', '>':'&gt;'
})[c])
const fmt = n => Number(n).toLocaleString('en-GB')
const metres = n => Number(n).toFixed(2)
const clean = value => String(value).replaceAll('_',' ')
const lower = s => clean(s).toLowerCase().replace(/[^\p{L}\d]+/gu,' ').trim()
const sum = values => values.reduce((n,v)=>n+v,0)
const shortGroup = r => r.group.replace('Street: ', '').replace('New · Retro-Noir Review','Retro-Noir')
const joined = arr => arr.filter(Boolean).join(' · ')
const unitKey = r => r.key.split(':')[1]
const resource = p => '../../../'+p.split('/').map(encodeURIComponent).join('/')
const useTotal = r => sum(r.uses || [])
const pageSize = 48
const shelfName = 'dc-map-catalogue-1'
const stateNames = {small:'Small maps only', large:'Large maps only', shared:'Both scales', unused:'Unplaced'}
const activeMaps = new Set(['highcross','blackpine'])
const popular = ['street:watchtower','street:windthrow','review:retro-payphone-kiosk','street:route-bus',
  'review:type-86','street:trawler','street:wreck-stack','street:weigh-office','review:retro-arcade-twin',
  'street:inspection-bay','prop:generator','street:trough','review:tube-tv','street:freight-through',
  'street:iron-beams','prop:saloon','street:crew-pickup','street:log-crib','street:kiln','street:shore-power',
  'street:condenser','street:chain-winch','street:outcrop','street:beam-stand','street:flood-tripod',
  'building:relay_09','building:spindle_works','building:tide_chapel','building:gas_station','building:bonded_stores',
  'wallInk:0','wallInk:20','wallInk:165','wallInk:184','wallInk:107','wallInk:232','wallInk:68',
  'wallInk:77','wallInk:149','wallInk:135','wallInk:173','wallInk:221']
const priority = new Map(popular.map((k,i)=>[k,i]))
const records = new Map()
const sections = {
  models:['Models', 'The World Studio shelf. Browse by map, placement history or source library.'],
  buildings:['Buildings', 'Building recipes with real district examples and a generated study for each unplaced type.'],
  rooms:['Interiors', 'Browse floor plans, furniture arrangements and loot sites by address.'],
  fitted:['Fittings', 'Furniture and equipment generated for specific Highcross and Blackpine addresses.'],
  brushes:['Walls & ground', 'Wall and gate runs, surfaces and road brushes. Counts refer to resolved segments or authored strokes.'],
  materials:['Materials', 'Wall layers, printed sheets and floor detail. Each card represents one texture layer.'],
  workshop:['Other meshes', 'Older frontage and crossing libraries, plus loose finds from the live pickup bank.'],
  kits:['Kits', 'Suggested combinations with source code and district photographs. Select a kit to see the individual pieces.']
}
const area = r => ({model:'models',ground:'brushes',wall:'brushes',material:'materials',room:'rooms',
  building:'buildings',kit:'kits',pickup:'workshop',workshop:'workshop',fitted:'fitted'})[r.type]
const blank = () => ({scope:'all',q:'',bank:'',family:'',district:'',plan:'',sort:'featured',page:0})
let maps, tab, all, filtered, current = null, f = blank()
let saved = new Map(), toastTimer
const drawer = el('detail')
function notify(text) {
  const msg = el('toast')
  clearTimeout(toastTimer)
  ;(drawer.open ? drawer : document.body).append(msg)
  msg.textContent = text
  msg.hidden = false
  toastTimer = setTimeout(()=>{msg.hidden=true},2100)
}
function storeSaved() {
  try { localStorage.setItem(shelfName,JSON.stringify([...saved])) }
  catch { notify('Storage unavailable. Export your shortlist before closing.') }
  el('savedCount').textContent = saved.size
}
function addEntry(r) {
  if (records.has(r.key)) throw Error('Repeated catalogue key '+r.key)
  r.section = area(r)
  r.words = lower([r.key,r.title,r.group,r.bank,r.note,...(r.slots||[]),...(r.members||[]),
    r.address,r.front,r.rear,r.floorplan,r.cladding,r.paint,r.roof,...(r.features||[]),
    ...(r.rooms||[]),r.cover?'hulls cover stairs'.replace('stairs', r.cover.stairs.length?'stairs':''):'',
    r.ports?'pipe sockets':'',r.surfaces?'stock shelves':'',...(r.stock||[]).map(s=>s[2]+' '+s[3]),
    ...(r.paths||[]),...(r.parts||[]).map(p=>records.get(p[0])?.title)].join(' '))
  records.set(r.key,r)
}
function populate() {
  for (const r of DCEntries) {
    if (r.type==='building') {
      r.slots = maps.flatMap(m=>m.sites.filter(s=>s.key===r.id).map(s=>s.address+' '+s.floors[0].title))
    }
    addEntry(r)
  }
  for (const kit of kits) addEntry(kit)
  for (const [d,m] of maps.entries()) {
    m.locations = new Map()
    const byRoom = new Map()
    const add = (k,v) => {
      if (!m.locations.has(k)) m.locations.set(k,[])
      m.locations.get(k).push(v)
    }
    for (const p of [...m.placements,...m.fitted]) {
      const [key,x,y,z,yaw,scale,i,level,layer] = p
      const site = m.sites[i], label = site ? site.address+' · '+site.floors[level].title : i===-1?'Authored street':'Generated street'
      if (!key.startsWith('container:')) add(key,{x,y,z,yaw,scale,level,label,layer})
      if (site) {
        const id = i+'/'+level
        if (!byRoom.has(id)) byRoom.set(id,[])
        byRoom.get(id).push(p)
      }
    }
    for (const [x,z,pool,label,,,y,level,shelf] of m.stock) {
      if (records.has('container:'+pool)) add('container:'+pool,{x,y,z,level,label,shelf})
    }
    for (const [i,b] of m.sites.entries()) {
      const [x,y,z] = b.point
      add('building:'+b.key,{x,y,z,label:b.address+' · '+b.floors[0].title})
      for (const [level,room] of b.floors.entries()) {
        const parts = byRoom.get(i+'/'+level)||[]
        const r = {key:'room:'+b.address+'/'+level, type:'room',title:room.title, group:room.plan,
          address:b.address, level, bank:m.title, front:room.front, rear:room.rear, size:b.size, layout:room,
          stock:room.stock.map(j=>m.stock[j]),
          floorplan:b.key, site:b, map:d, view:[24,52], parts, scope:activeMaps.has(m.id)?'large':'small',
          uses:maps.map((_,j)=>Number(j===d)), paths:['tools/studio-rs/src/rooms/layout.rs',
            'tools/studio-rs/src/rooms/addresses.rs','tools/studio-rs/src/upper.rs']}
        if (activeMaps.has(m.id)) r.paths.unshift('tools/studio-rs/src/'+m.id+'/'+(m.id==='highcross'?'addresses':'tenants')+'.rs')
        r.triangles=sum(parts.filter(p=>p[8]!==4).map(p=>p[9]??records.get(p[0]).triangles))
        addEntry(r)
      }
    }
  }
  all = [...records.values()]
  try {
    for (const [k,n] of JSON.parse(localStorage.getItem(shelfName)||'[]')) {
      if (records.has(k) && Number.isInteger(n) && n>=1 && n<=9999) saved.set(k,n)
    }
  } catch {}
  el('savedCount').textContent=saved.size
  el('tabs').innerHTML = Object.entries(sections).map(([key,[name]])=>
    '<a href="#'+key+'">'+name+' <small>'+fmt(all.filter(r=>r.section===key).length)+'</small></a>').join('')
  el('sectionPick').innerHTML='<option value="" disabled>Browse catalogue</option>'+
    Object.entries(sections).map(([key,[name]])=>'<option value="'+key+'">'+name+' · '+
      fmt(all.filter(r=>r.section===key).length)+'</option>').join('')
  el('sectionPick').onchange=e=>{location.hash=e.target.value}
}

function nav() {
  const [name,params=''] = location.hash.slice(1).split('?')
  tab = Object.hasOwn(sections,name)||['budget','saved'].includes(name)?name:'models'
  const config = new URLSearchParams(params)
  f=blank()
  for (const key of ['scope','q','bank','family','district','plan','sort']) {
    if (config.get(key)) f[key]=config.get(key)
  }
  const page = Number(config.get('page'))
  if (Number.isSafeInteger(page) && page>0) f.page=page-1
  if (drawer.open) drawer.close()
  document.querySelectorAll('nav a').forEach(a=>{
    if (a.hash==='#'+tab) {
      a.setAttribute('aria-current','page')
      a.scrollIntoView({block:'nearest',inline:'nearest'})
    }
    else a.removeAttribute('aria-current')
  })
  el('savedLink').classList.toggle('active',tab==='saved')
  el('budgetLink').classList.toggle('active',tab==='budget')
  el('sectionPick').value=Object.hasOwn(sections,tab)?tab:''
  document.querySelector('h1').textContent=tab==='saved'?'Shortlist':tab==='budget'?'Graphics budget':'Map asset catalogue'
  el('deck').textContent=tab==='saved'?'Set the quantity for each piece and export a working list for a new district.':
    tab==='budget'?'Highcross and Blackpine Works against the current renderer and export limits.':sections[tab][1]
  el('tools').hidden=tab==='budget'
  el('csv').hidden=tab==='budget'
  el('intro').innerHTML=''
  el('query').value=f.q
  el('query').placeholder = tab==='models'?'Search models, IDs, sockets or cover…':
    tab==='rooms'?'Search addresses, activities or furniture…':'Search '+(sections[tab]?.[0].toLowerCase()||'shortlist')+'…'
  render()
  if (config.has('item') && records.has(config.get('item'))) inspect(config.get('item'))
  window.scrollTo(0,0)
}
function saveRoute(item) {
  const params = new URLSearchParams()
  const defaults = blank()
  for (const [name,v] of Object.entries(f)) if (name!=='page' && v!==defaults[name]) params.set(name,v)
  if (f.page) params.set('page',f.page+1)
  if (item) params.set('item',item)
  const hash='#'+tab+(params.size?'?'+params:'')
  if (location.hash!==hash) history.replaceState(null,'',hash)
}
function options(key, title, values, show=true) {
  const select = el(key)
  select.hidden=!show
  if (!show) {f[key]='';return}
  if (!values.some(([v])=>v===f[key])) f[key]=key==='sort'?'featured':''
  select.innerHTML=(title?'<option value="">'+title+'</option>':'')+values.map(([val,label])=>
    '<option value="'+escapeText(val)+'">'+escapeText(label)+'</option>').join('')
  select.value=f[key]
}
const unique = (rows,fn) => [...new Set(rows.map(fn))].sort().map(v=>[v,v])
function matches(r,scope) {
  if (scope==='all') return true
  if (scope==='ground') return r.level===0||r.type==='ground'
  if (scope==='up') return r.level>0
  if (scope==='cover') return !!r.cover
  if (scope==='ports') return !!r.ports
  if (scope==='shelves') return !!r.surfaces
  if (scope==='mask') return r.mask
  if (scope==='print') return !r.mask
  if (scope==='wall') return r.type==='wall'
  if (scope==='pickup'||scope==='workshop') return r.type===scope
  return r.scope===scope
}
function filters(rows) {
  const banks = unique(rows,r=>r.bank)
  options('bank',tab==='rooms'?'All districts':'All libraries',banks,banks.length>1)
  const groups = unique(rows.filter(r=>!f.bank||r.bank===f.bank),shortGroup)
  options('family',tab==='rooms'?'All plans':'All groups',groups,groups.length>1)
  options('district','All districts',maps.map(d=>[d.id,d.title]),['models','buildings','brushes'].includes(tab))
  const order=[['featured','Featured'],['name','A to Z']]
  if (['models','buildings','brushes','fitted'].includes(tab)) order.push(['uses','Most used'],['rare','Least used'])
  if (!['materials','kits'].includes(tab)) order.push(['cost','Most triangles'],['cheap','Fewest triangles'])
  if (tab==='rooms') order.push(['count','Most furniture'])
  if (tab==='models') order.push(['width','Widest first'],['height','Tallest first'])
  if (tab==='materials') order.push(['layer','Layer order'])
  options('sort','',order)
  const words = lower(f.q).split(/\s+/)
  const idx = maps.findIndex(d=>d.id===f.district)
  const subset = rows.filter(r=>(!f.plan||r.floorplan===f.plan) && (!f.bank||r.bank===f.bank) && (!f.family||shortGroup(r)===f.family)
    && (idx===-1||r.uses?.[idx]) && (!f.q||words.every(q=>r.words.includes(q))))
  let choices = [['all','All']]
  if (['models','buildings','brushes'].includes(tab)) choices.push(...Object.entries(stateNames))
  if (tab==='models') choices.push(['cover','Cover hulls'],['ports','Pipe sockets'],['shelves','Stock surfaces'])
  if (tab==='rooms') choices.push(['ground','Ground floor'],['up','Upper floors'])
  if (tab==='brushes') choices.push(['ground','Ground'],['wall','Walls & gates'])
  if (tab==='materials') choices.push(['mask','Channel masks'],['print','Artwork & colour'])
  if (tab==='workshop') choices.push(['workshop','Blender libraries'],['pickup','Loose finds'])
  if (!choices.some(([scope])=>scope===f.scope)) f.scope='all'
  el('scopes').innerHTML=(choices.length<2?'':choices.map(([key,label])=>{
    const count = subset.filter(r=>matches(r,key)).length
    return '<button data-scope="'+key+'" aria-pressed="'+(f.scope===key)+'">'+label+' <small>'+fmt(count)+'</small></button>'
  }).join(''))+(Object.keys(f).some(k=>k!=='page'&&f[k]!==blank()[k])?'<button class="clear" data-reset>Clear filters ×</button>':'')
  return subset.filter(r=>matches(r,f.scope))
}
function orderRows(a,b) {
  const cost = r=>r.triangles??r.sample??0
  switch(f.sort) {
    case 'name': return a.title.localeCompare(b.title,'en')
    case 'cost': return cost(b)-cost(a)
    case 'cheap': return cost(a)-cost(b)
    case 'width': return b.bounds[0]-a.bounds[0]
    case 'height': return b.bounds[1]-a.bounds[1]
    case 'count': return b.parts.length-a.parts.length
    case 'rare': return useTotal(a)-useTotal(b)
    case 'uses': return useTotal(b)-useTotal(a)
    case 'layer': return 0
    default:
      if (tab==='saved') return 0
      return (priority.get(a.key)??999)-(priority.get(b.key)??999)
  }
}
function saveButton(r,main=false) {
  const on = saved.has(r.key)
  const title = on?'Remove from shortlist':'Add to shortlist'
  return '<button class="'+(main?'primary':'add')+(on?' marked':'')+'" data-save="'+escapeText(r.key)+
    '" title="'+title+'" aria-label="'+title+' · '+escapeText(r.title)+'" aria-pressed="'+on+'">'+
    (main?(on?'✓ Shortlisted':'+ Shortlist'):(on?'✓':'+'))+'</button>'
}
function caption(r) {
  if (r.type==='kit') return r.members.length+' parts'
  if (r.type==='room') return r.parts.length+(r.parts.length===1?' piece':' pieces')
  if (r.type==='material') return r.side+'²'
  if (r.type==='ground') return fmt(useTotal(r))+' strokes'
  if (r.type==='wall') return metres(r.height)+' m tall'
  if (r.type==='building') return fmt(useTotal(r))+(useTotal(r)===1?' site':' sites')
  return fmt(r.triangles)+' tris'
}
function tag(r) {
  if (r.type==='kit') return r.group
  if (r.type==='room') return r.address+' / '+(r.level?'L'+r.level:'G')
  if (r.type==='material') return r.sampler+' '+r.layer
  if (r.type==='workshop'||r.type==='pickup') return r.bank
  if (r.type==='fitted') return r.group
  if (r.scope==='small') return 'Small maps'
  if (r.scope==='large') return 'Large maps'
  if (r.scope==='unused') return 'Unplaced'
  return ''
}
function swatch(r) {
  const hex = '#'+r.color.map(n=>n.toString(16).padStart(2,'0')).join('')
  return '<span class="swatch" style="background:'+hex+'"><small>'+hex.toUpperCase()+'</small></span>'
}
function tile(r) {
  let image
  const key=escapeText(r.key)
  if (r.photo) image='<img loading="lazy" alt="" src="'+r.photo+'">'
  else if (r.type==='ground') image=swatch(r)
  else image='<canvas width="426" height="'+(r.type==='room'?230:296)+'" data-key="'+key+
    '" style="--w:'+Math.min(83,53*(r.ratio||1))+'%"></canvas>'
  const marker=tag(r)
  const group = r.type==='room'?r.bank:r.type==='kit'?'Suggested kit':shortGroup(r)
  const quantity = tab==='saved'?'<label class="pick-row">Quantity<input aria-label="Quantity for '+escapeText(r.title)+
    '" type="number" min="1" max="9999" value="'+saved.get(r.key)+'" data-count="'+key+'"></label>':''
  return '<article class="tile"><button class="face" data-open="'+key+'"><span class="plate '+r.type+'">'+image+
    (marker?'<span class="tag '+(r.type==='kit'?'kit':r.scope||'')+'">'+escapeText(marker)+'</span>':'')+
    '</span><span class="label"><strong>'+escapeText(r.title)+'</strong><span class="card-title"><span>'+
    escapeText(group)+'</span><small>'+caption(r)+'</small></span></span></button>'+saveButton(r)+quantity+'</article>'
}
function streetDetails() {
  // Counts belong to a generator, independently of the brushes that seed it.
  const groups = [
    ['urban_wfc', {
      street_lamps:'Swan-neck lamps', telegraph_poles:'Telegraph poles', wall_terminals:'Wall terminals',
      overhead_wires:'Wire spans', door_paths:'Entrance paths', wheel_stops:'Wheel stops',
      roadblocks:'Roadblocks', bay_lines:'Parking lines', forecourt_crossovers:'Forecourt entrances'
    }],
    ['road_solver', {
      alley_mouths:'Alley mouths', driveways:'Driveway crossings', path_joins:'Path intersections',
      end_caps:'Road ends', junctions:'Junctions', crossings:'Crosswalks'
    }],
    ['bridges', {
      bridge_parapets:'Parapet spans', bridge_piers:'Piers', bridge_rails:'Rail spans',
      bridge_posts:'Railing posts', bridge_beams:'Beams'
    }]
  ]
  const rows=groups.flatMap(([code,items])=>Object.entries(items).map(([key,label])=>
    [key,label,'tools/studio-rs/src/'+code+'.rs',...maps.map(m=>m.details[key])]))
  const wasOpen=el('systems')?.open
  el('intro').innerHTML='<details id="systems" '+(wasOpen?'open':'')+'><summary>Generated street details · '+rows.length+
    ' types across all maps</summary><p>Each row counts one type of feature in the solved street network. A bridge contains multiple spans, posts and beams. '+
    'The <a href="'+resource('tools/studio-rs/src/mesh_builder.rs')+'">mesh builder</a> reads these features separately from the brushes below.</p>'+
    '<div class="table-wrap"><table><thead><tr><th>Feature</th><th>Generator</th>'+
    maps.map(m=>'<th>'+escapeText(m.title)+'</th>').join('')+'</tr></thead><tbody>'+
    rows.map(([,label,src,...counts])=>'<tr><td>'+label+'</td><td><a href="'+resource(src)+'">'+src.split('/').pop()+
      '</a></td>'+counts.map(v=>'<td>'+fmt(v)+'</td>').join('')+'</tr>').join('')+
    '</tbody></table></div><button id="exportSystems" class="text-btn">Export street details ↓</button></details>'
  el('exportSystems').onclick=()=>download('dead-current-street-details.csv',csvText([
    ['id','feature','source',...maps.map(m=>m.title)],...rows]))
}
function estimate() {
  if (tab==='brushes') return streetDetails()
  if (tab!=='saved'||!saved.size) {el('intro').innerHTML='';return}
  let triangles=0, copies=0, other=0
  for (const [k,n] of saved) {
    const r=records.get(k)
    if (r.type==='model'&&!r.lod&&k!=='prop:crate') {triangles+=r.triangles*n;copies+=n}
    else other+=n
  }
  const free = maps.filter(m=>activeMaps.has(m.id)).map(d=>{
    const remaining = Budget.cap-d.triangles-triangles
    return d.title+' '+fmt(Math.abs(remaining))+' '+(remaining<0?'over':'left')
  })
  el('intro').innerHTML='<strong>'+fmt(copies)+' static copies · '+fmt(triangles)+' source triangles · '+
    (triangles*48/1048576).toFixed(2)+' MiB at 48 bytes per triangle</strong><p>'+
    (copies?'If baked separately, '+free.join(' and ')+'. Matching copies can share a mesh. ':'')+
    (other?fmt(other)+' other selections excluded. ':'')+
    'This estimate covers individual static props before packing. It excludes assemblies, live pickups, generated meshes and materials.</p>'
}
function paging() {
  const count=Math.ceil(filtered.length/pageSize)
  const navButton=(page,text,disabled='')=>'<button data-page="'+page+'" '+disabled+'>'+text+'</button>'
  let html=''
  if (count>1) {
    html=navButton(f.page-1,'← Back',!f.page?'disabled':'')
    for (let n=Math.max(0,Math.min(count-4,f.page-1));n<Math.min(count,Math.max(4,f.page+3));n++) {
      html+=navButton(n,n+1,n===f.page?'aria-current="page"':'')
    }
    html+=navButton(f.page+1,'Next →',f.page===count-1?'disabled':'')
  }
  el('pages').innerHTML=html?'<div class="page-controls">'+html+'</div>':''
}
function render() {
  const shelf = el('results')
  if (tab==='budget') {
    filtered=[]
    el('scopes').innerHTML=el('summary').innerHTML=el('pages').innerHTML=''
    shelf.className=''
    shelf.innerHTML=Budget.view(maps,records)
    StudioPreview.thumbnails(shelf,records)
  } else {
    const rows=tab==='saved'?[...saved.keys()].map(k=>records.get(k)):all.filter(r=>r.section===tab)
    filtered=filters(rows).sort(orderRows)
    f.page=Math.max(0,Math.min(f.page,Math.ceil(filtered.length/pageSize)-1))
    const start=f.page*pageSize, visible=filtered.slice(start,start+pageSize)
    const info=tab==='models'?'Small maps include Switchyard, Breakwater and Meridian Ward.':
      tab==='rooms'?((f.plan?clean(f.plan)+' · ':'')+'G is ground level · Low walls mark the floor plan'):tab==='materials'?'Mask previews show the red channel.':''
    el('summary').innerHTML='<b>'+(visible.length?fmt(start+1)+'–'+fmt(start+visible.length)+' of ':'')+
      fmt(filtered.length)+'</b> '+(tab==='saved'?'selected':sections[tab][0].toLowerCase())+'<span>'+info+'</span>'
    shelf.className=visible.length?'grid'+(['rooms','kits'].includes(tab)?' wide':''):''
    shelf.innerHTML=visible.map(tile).join('')||(tab==='saved'&&!saved.size?
      '<div class="empty"><h2>Start a shortlist</h2><p>Use the + on a card to save it for a future map.</p><a href="#models" class="text-btn">Browse models →</a></div>':
      '<div class="empty"><h2>No matches in this section</h2><button data-reset class="outline">Clear filters</button></div>')
    el('csv').disabled=!filtered.length
    StudioPreview.thumbnails(shelf,records)
    estimate()
    paging()
  }
  shelf.setAttribute('aria-busy','false')
}

function csvText(rows) {
  return rows.map(row=>row.map(value=>{
    const s=String(value??'')
    // Titles can look like spreadsheet formulas. Preserve signed coordinates.
    return '"'+(typeof value==='string' && /^[=+@-]/.test(s)?"'":'')+s.replaceAll('"','""')+'"'
  }).join(',')).join('\r\n')+'\r\n'
}
function download(name, data, mime='text/csv;charset=utf-8') {
  const a=document.createElement('a')
  a.href=URL.createObjectURL(new Blob([data],{type:mime}))
  a.download=name
  a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),3000)
}
function exportShelf() {
  const header=['key','name','type','library','group','quantity','width_m','height_m','depth_m','source_triangles',
    'example_triangles','scope','unit',...maps.map(m=>m.title),'address','level','parts','source_paths']
  const entries=filtered.map(r=>[r.key,r.title,r.type,r.bank,r.group,saved.get(r.key)||1,...(r.bounds||['','','']),
    r.triangles,r.sample,r.scope,measure(r),...(r.uses||maps.map(()=>'')),r.address,r.level,
    (r.parts?.map(p=>p[0])||r.members||[]).join(' | '),r.paths.join(' | ')])
  download('dead-current-'+tab+'.csv',csvText([header,...entries]))
}
function exportLocations(r) {
  const header=['key','district','context','x_m','y_m','z_m','yaw_radians','scale','floor','shelf','studio_layer']
  const rows=maps.flatMap(m=>(m.locations.get(r.key)||[]).map(p=>
    [r.key,m.title,p.label,p.x,p.y,p.z,p.yaw,p.scale,p.level,p.shelf,p.layer]))
  download(r.key.replace(':','-')+'-locations.csv',csvText([header,...rows]))
}
function arrangement(r) {
  const [ox,oy,oz]=r.site.point
  const coords = r.parts.map(([key,x,y,z,angle,scale,,,layer])=>({key,x:+(x-ox).toFixed(4),
    y:+(y-oy).toFixed(4),z:+(z-oz).toFixed(4),angle,scale,layer}))
  return JSON.stringify({district:r.bank,address:r.address,level:r.level,name:r.title,units:'metres',yaw:'radians',
    origin:'Building centre at ground-floor elevation. World axes.',site:[ox,oy,oz],parts:coords,
    plan:{origin:'NW slab corner, local XZ axes',corner:r.site.corner,yaw:r.site.angle,storeyHeight:r.site.height,
      cells:r.layout.cells,walls:r.layout.walls,edges:r.layout.edges,dividers:r.layout.dividers,stair:r.layout.stair},
    stock:r.stock.map(([x,z,pool,label,ax,az,y,level,shelf])=>({label,pool,world:[x,y,z],approach:[ax,az],level,shelf}))},null,2)
}
async function copy(value) {
  try { await navigator.clipboard.writeText(value) }
  catch {
    const textbox=document.createElement('textarea')
    textbox.value=value
    ;(drawer.open?drawer:document.body).append(textbox)
    textbox.select()
    const success=document.execCommand('copy')
    textbox.remove()
    if (!success) { window.prompt('Copy the value',value);return }
  }
  notify('Copied')
}
function measure(r) {
  if (r.bank==='Containers') return 'Loot sites'
  return ({building:'Buildings',ground:'Strokes',wall:'Segments',model:'Studio placements',fitted:'Built-in placements',
    material:r.uses?'Direct print triangles':'Layer',room:'Floor',pickup:'Runtime find',
    kit:'Suggested kit',workshop:'Blender mesh'})[r.type]
}
function props(r) {
  const facts=[]
  if (r.type==='room') {
    facts.push(['District',r.bank],['Address',r.address+' · '+(r.level?'Level '+r.level:'Ground')],
      ['Plan',r.group],['Placed pieces',r.parts.length],['Front',clean(r.front)],['Rear',clean(r.rear)],
      ['Building footprint',r.size.map(metres).join(' × ')+' m'],['Loot sites',r.stock.length])
  } else if (r.type==='building') {
    facts.push(['Floor plan',clean(r.plan)],['Default levels',r.floors],['Storey height',metres(r.height)+' m'],
      ['Roof',clean(r.roof)],['Cladding',r.cladding],['Finish',r.paint+' / '+r.trim],
      ['Front room',clean(r.rooms[0])],['Rear room',clean(r.rooms[1])])
    if (r.range) facts.push(['Shell cost across sites',r.range.map(fmt).join('–')+' tris'])
    facts.push(['Preview shell',fmt(r.sample)+' tris'])
  } else if (r.type==='ground') {
    facts.push(['Default width',metres(r.width)+' m'],['Markings',r.markings?'Yes':'No'],
               ['Road',r.road?'Yes':'No'],['Lot',clean(r.lot||'None')])
  } else if (r.type==='wall') {
    facts.push(['Height',metres(r.height)+' m'],['Thickness',metres(r.thickness)+' m'],
      ['Material',r.material],['4 m example',fmt(r.sample)+' tris'])
  } else if (r.type==='material') {
    facts.push(['Sampler',r.sampler],['Array layer',r.layer],['Source plate',r.local],
      ['Resolution',r.side+' × '+r.side],['Stored as',r.mask?'Channel data':'RGB colour'],['Library',r.bank])
  } else if (r.type==='kit') {
    facts.push(['Reference',r.group],['Suggested pieces',r.members.length])
  } else {
    facts.push(['Width · height · depth',r.bounds.map(metres).join(' × ')+' m'],
      [r.lod?'Near mesh':'Source mesh',fmt(r.triangles)+' triangles'])
    if (r.lod) {
      facts.push(['Far mesh',fmt(r.lod.closedFar)+' triangles'])
      if (r.lod.openNear) facts.push(['Open · near / far',fmt(r.lod.openNear)+' / '+fmt(r.lod.openFar)+' tris'])
    } else if (r.type==='model'&&r.key!=='prop:crate') {
      facts.push(['Raw V16 per copy',(r.triangles*48/1024).toFixed(1)+' KiB'])
      if (r.limit) facts.push(['Art target ceiling',fmt(r.limit)+' tris'])
      else facts.push(['Library',r.bank])
    }
    if (r.costs) facts.push(['Built cost',r.costs[0]===r.costs[1]?fmt(r.costs[0])+' tris':r.costs.map(fmt).join('–')+' tris'])
    if (r.cover) facts.push(['Authored cover boxes',r.cover.boxes.length],['Stair runs',r.cover.stairs.length])
    if (r.ports) facts.push(['Pipe sockets',r.ports.length])
    if (r.surfaces) facts.push(['Stock surfaces',r.surfaces.length])
  }
  return '<div class="specs">'+facts.map(([k,v])=>'<div><span>'+k+'</span><strong>'+escapeText(v)+'</strong></div>').join('')+'</div>'
}
function usage(r) {
  if (!r.uses || r.type==='room') return ''
  let html='<h3>'+measure(r)+' · '+fmt(useTotal(r))+'</h3>'
  if (!useTotal(r)) return html+'<p>'+(r.type==='material'?'No direct printed faces in the packed district meshes.':
    'No uses recorded in the five surveyed districts.')+'</p>'
  const locations=maps.some(m=>m.locations.has(r.key))
  for (const [d,count] of r.uses.entries()) {
    const spots=maps[d].locations.get(r.key)
    const where=spots?.[0]
    const usageLabel = where && count ? ' <small>'+escapeText(where.label.split(' · ')[0])+'</small>':''
    const name = '<span>'+maps[d].title+usageLabel+'</span>'
    html+='<div class="row">'+name+'<strong>'+(count?fmt(count):'–')+'</strong></div>'
  }
  if (locations) {
    html+='<details><summary>Example locations</summary>'
    for (const m of maps) {
      const list=m.locations.get(r.key)
      if (!list) continue
      for (const p of list.slice(0,2)) {
        html+='<p>'+m.title+' · '+escapeText(p.label)+'<br><small>XYZ '+[p.x,p.y,p.z].map(metres).join(', ')+' m'+
          (p.scale?' · ×'+metres(p.scale):'')+'</small></p>'
      }
    }
    html+='</details><div class="pair"><button class="text-btn" data-locations>Download every location ↓</button></div>'
  }
  return html
}
function note(r) {
  const t=r.type
  if (t==='kit') return r.note
  if (t==='room') return 'Cutaway from the floor plan. Green thresholds mark external doors, blue edges mark glass and brown edges mark boards. Stairs are shown in amber. The export includes item pivots, floor geometry and loot coordinates.'
  if (t==='fitted') return 'This fitting comes from a district recipe. Reuse its drawing code and footprint together. The preview shows one built example, including its original pivot.'
  if (t==='building') return (r.features.length?r.features.join(' · ')+'. ':'')+(r.range?
    'The preview is a smaller built example. Costs cover the generated shell pass before loose furniture and final packing.':
    'Generated study on a test lot. The footprint and roof adapt to the painted cells.')
  if (t==='wall') return 'A level four-metre specimen. Slopes, bends, posts and gates can change the triangle count.'
  if (t==='ground') return 'This swatch is the brush colour. Geometry and weather are applied by the street and terrain passes.'
  if (t==='material') {
    if (r.mask) return 'Channel-packed texture. Switch between the red channel and the stored RGB to inspect the underlying artwork. The shader supplies the final finish.'
    if (r.bank==='Ultra') return 'Additional floor detail for Ultra. The base material remains available on other settings.'
    return 'The proof shows the packed sheet at its design aspect. Usage counts are triangles with a direct print reference. Indirect shader sampling is excluded.'
  }
  if (t==='pickup') return 'Loose find from the game bank. Contents are rolled at runtime, so a fixed district count would be misleading.'
  if (t==='workshop') return 'Editable architectural part from the earlier Blender library. Adapt its mounting plane, register it in Studio and review collision before placement.'
  if (r.key==='prop:crate') return 'Studio freight placeholder. The game replaces the crate with a searchable freight assembly. Do not add this count to the Freight loot-site count.'
  if (r.bank==='Containers') return (r.key==='container:Freight'?
    'The find bank includes this version. The full district renderer assembles freight separately in placeFreight. ':
    'Studio uses a simplified placeholder. ')+'The figures below count searchable sites. The preview shows the pickup bank with flat colours.'
  if (r.key==='prop:pipe-elbow') return 'Decorative elbow. The sixteen socketed pipe pieces use a different diameter.'
  if (r.cover) return 'This piece has authored Street Works cover volumes. Review sightlines and traversal in its new placement.'
  if (r.surfaces) return 'Shelf centres are local to the floor pivot. Keep the working side clear for looting.'
  if (r.ports) return 'Align the socket centres with directions opposed and use equal uniform scales. Quarter turns keep the rims aligned.'
  return 'Dimensions are measured from the source mesh. Preview colours exclude the district’s weather, surface inks and local tints.'
}
function links(r) {
  return '<h3>Source files</h3><div class="links">'+r.paths.map(p=>'<a href="'+resource(p)+'" target="_blank" rel="noopener">'+
    escapeText(p)+'</a>').join('')+'</div>'
}
function partList(r) {
  const keys=r.members || r.parts?.map(p=>p[0]) || []
  const counts=new Map()
  for (const k of keys) counts.set(k,(counts.get(k)||0)+1)
  let html=''
  if (r.type==='room') {
    html='<h3>Base building recipe</h3><button class="row" data-open="building:'+r.floorplan+'">'+
      escapeText(records.get('building:'+r.floorplan).title)+'<small>View recipe ↗</small></button>'
    if (r.stock.length) html+='<details id="loot"><summary>Loot sites · '+r.stock.length+'</summary><p>The numbered pin marks the item. The pink dot marks its approach.</p>'+r.stock.map(
      ([x,z,pool,label,,,y],i)=>'<div class="row"><span>'+(i+1)+' · '+escapeText(label)+'<br><small>'+escapeText(pool)+'</small></span><small>XYZ '+
        [x,y,z].map(metres).join(', ')+' m</small></div>').join('')+'</details>'
  }
  if (r.type==='building'&&r.slots.length) {
    const example=records.get('room:'+r.example+'/0')
    if (example) html+='<h3>Shown in preview</h3><button class="row" data-open="'+example.key+'">'+
      escapeText(r.example+' · '+example.title)+'<small>Visit floor ↗</small></button>'
    html+='<div class="pair"><button class="text-btn" data-floors>Browse its floors →</button></div>'
  }
  if (!counts.size) return html
  return html+'<h3>'+(r.type==='kit'?'Suggested parts':'Furniture')+'</h3><div class="parts">'+
    [...counts].map(([k,n])=>'<button class="row" data-open="'+escapeText(k)+'"><span>'+escapeText(records.get(k).title)+
      '</span><small>× '+n+' ↗</small></button>').join('')+'</div>'+
    '<div class="pair"><button class="text-btn" data-parts>+ Add these parts to shortlist</button></div>'
}
function fittings(r) {
  let html=''
  if (r.surfaces) html+='<h3>Shelf centres · local XYZ</h3>'+r.surfaces.map((p,i)=>
    '<div class="row">Shelf '+(i+1)+'<code>'+p.map(metres).join(', ')+' m</code></div>').join('')+
    '<p>Clearance · '+r.clearance.map(metres).join(' × ')+' m</p>'
  if (r.ports) html+='<h3>Pipe sockets · local XYZ</h3>'+r.ports.map(p=>'<div class="row"><b>'+escapeText(p.name)+
    '</b><small>'+p.position.join(', ')+' m<br>Direction '+p.direction.join(', ')+' · r '+p.radius+' m</small></div>').join('')
  if (r.type==='material'&&r.slots.length) html+='<h3>On this sheet</h3>'+r.slots.map((s,i)=>
    '<div class="row">'+escapeText(s)+'<small>'+(i+1)+'</small></div>').join('')
  return html
}
let rotation = null, session = 0, stack = []
function resetScroll() {
  document.querySelector('.info').scrollTop=0
  document.querySelector('.drawer').scrollTop=0
}
function inspect(key,history=false) {
  const r=records.get(key)
  if (!r) return
  if (!drawer.open) stack=[]
  else if (!history && current && current!==r) stack.push(current)
  current=r
  const index=filtered.indexOf(r)
  el('prev').disabled=index<1
  el('next').disabled=index<0 || index===filtered.length-1
  el('crumb').innerHTML=stack.length?'<button data-back class="text-btn">← Back</button>':escapeText(joined([r.bank,shortGroup(r)]))
  let actions=saveButton(r,true)
  if (r.type==='model') actions+='<button class="outline" data-prop>Copy Studio JSON</button>'
  if (r.type==='room') actions+='<button class="outline" data-room>Export arrangement ↓</button>'
  el('spec').innerHTML='<h2 id="itemName">'+escapeText(r.title)+'</h2><div class="item-key"><code>'+escapeText(r.key)+
    '</code><button class="text-btn" data-key-copy>Copy ID</button></div><p>'+escapeText(note(r))+'</p>'+
    '<div class="item-actions">'+actions+'</div>'+props(r)+fittings(r)+partList(r)+usage(r)+links(r)
  if (!drawer.open) drawer.showModal()
  saveRoute(r.key)
  resetScroll()
  display(r)
}
function move(step) {
  const index=filtered.indexOf(current)
  if (index>=0&&filtered[index+step]) {stack=[];inspect(filtered[index+step].key,true)}
}
async function display(r) {
  const token=++session
  rotation=null
  const stage=el('viewer'), bar=el('camera')
  stage.className=r.type
  bar.innerHTML=''
  if (r.photo) {
    stage.innerHTML='<img src="'+r.photo+'" alt="'+escapeText(r.group)+' district reference">'
    bar.textContent=r.group+' · Location reference for a suggested kit'
    return
  }
  if (r.type==='ground') {
    stage.innerHTML=swatch(r)
    bar.textContent='Studio brush colour'
    return
  }
  const canvas=document.createElement('canvas')
  stage.replaceChildren(canvas)
  if (r.type==='material') {
    canvas.style.setProperty('--w',Math.min(92,70*r.ratio)+'%')
    const print=raw=>StudioPreview.print(canvas,r,raw)
    bar.innerHTML='<span>'+r.sampler+' · '+r.layer+' / '+r.side+' px</span>'
    if (r.mask) {
      const btn=document.createElement('button')
      btn.textContent='Show RGB'
      let raw=false
      btn.onclick=()=>{raw=!raw;btn.textContent=raw?'Show red channel':'Show RGB';print(raw)}
      bar.append(btn)
    }
    await print(false)
    return
  }
  canvas.className='interactive'
  canvas.tabIndex=0
  canvas.setAttribute('aria-label','Drag to rotate. Use arrow keys to turn and plus or minus to zoom.')
  const pose=StudioPreview.camera(r)
  let drawing=false, mesh, start, active='closedNear', generation=0
  function refresh() {
    if (drawing||token!==session||!mesh) return
    drawing=true
    requestAnimationFrame(()=>{
      drawing=false
      if (token!==session) return
      const ratio=Math.min(1.5,window.devicePixelRatio)
      const w=Math.round(stage.clientWidth*ratio),h=Math.round(stage.clientHeight*ratio)
      if (canvas.width!==w||canvas.height!==h) {canvas.width=w;canvas.height=h}
      StudioPreview.draw(canvas,mesh,pose)
    })
  }
  rotation=refresh
  async function variant(name) {
    active=name
    const gen=++generation
    const v=await StudioPreview.assemble(r,name==='closedNear'?null:r.key+'/'+name)
    if (gen!==generation || token!==session) return
    mesh=v
    refresh()
    for (const b of bar.querySelectorAll('[data-lod]')) b.setAttribute('aria-pressed',String(b.dataset.lod===active))
  }
  bar.innerHTML='<span>Drag to rotate</span><button data-camera="less" aria-label="Zoom out">−</button>'+
    '<button data-camera="more" aria-label="Zoom in">+</button><button data-camera="top">Top</button>'+
    '<button data-camera="front">Front</button><button data-camera="reset">Reset</button>'
  const overlay=r.cover?'Cover boxes':r.ports?'Sockets':r.surfaces?'Shelf centres':r.stock?.length?'Loot sites':''
  if (overlay) bar.insertAdjacentHTML('beforeend','<button data-camera="guides" aria-pressed="false">'+overlay+'</button>')
  if (r.lod) {
    const labels={closedNear:'Near',closedFar:'Far',openNear:'Open · near',openFar:'Open · far'}
    bar.insertAdjacentHTML('beforeend','<div class="choice">'+Object.keys(r.lod).map(k=>
      '<button data-lod="'+k+'">'+labels[k]+'</button>').join('')+'</div>')
  }
  function zoom(v) {pose.zoom=Math.min(5,Math.max(.38,v));refresh()}
  bar.onclick=e=>{
    const a=e.target.dataset
    if (a.lod) {variant(a.lod);return}
    if (a.camera==='less') zoom(pose.zoom/1.2)
    if (a.camera==='more') zoom(pose.zoom*1.2)
    if (a.camera==='top') Object.assign(pose,{yaw:0,pitch:90,zoom:1})
    if (a.camera==='front') Object.assign(pose,{yaw:0,pitch:0,zoom:1})
    if (a.camera==='guides') {
      pose.overlay=pose.overlay?null:r
      e.target.setAttribute('aria-pressed',String(!!pose.overlay))
      if (el('loot')) el('loot').open=!!pose.overlay
    }
    if (a.camera==='reset') Object.assign(pose,StudioPreview.camera(r))
    refresh()
  }
  canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);start=[e.clientX,e.clientY,pose.yaw,pose.pitch]}
  canvas.onpointermove=e=>{
    if (!start) return
    pose.yaw=start[2]-(e.clientX-start[0])*.5
    pose.pitch=Math.max(-80,Math.min(90,start[3]+(e.clientY-start[1])*.45))
    refresh()
  }
  canvas.onlostpointercapture=()=>{start=null}
  canvas.onwheel=e=>{e.preventDefault();zoom(pose.zoom*Math.exp(-.0012*e.deltaY))}
  canvas.ondblclick=()=>{Object.assign(pose,StudioPreview.camera(r)); refresh()}
  canvas.onkeydown=e=>{
    if (!['ArrowRight','ArrowLeft','ArrowUp','ArrowDown','+','-','='].includes(e.key)) return
    e.preventDefault()
    e.stopPropagation()
    if (e.key==='ArrowRight'||e.key==='ArrowLeft') pose.yaw+=e.key==='ArrowRight'?10:-10
    else if (e.key==='ArrowUp'||e.key==='ArrowDown') pose.pitch=Math.min(90,Math.max(-80,pose.pitch+(e.key==='ArrowUp'?8:-8)))
    else zoom(pose.zoom*(e.key==='-'?1/1.2:1.2))
    refresh()
  }
  await variant(active)
}

function updateButtons() {
  storeSaved()
  if (tab==='saved') render()
  for (const b of document.querySelectorAll('[data-save]')) {
    const r=records.get(b.dataset.save)
    const on=saved.has(r.key),main=b.classList.contains('primary')
    b.classList.toggle('marked',on)
    b.setAttribute('aria-pressed',String(on))
    b.title=on?'Remove from shortlist':'Add to shortlist'
    b.setAttribute('aria-label',b.title+' · '+r.title)
    b.textContent=main?(on?'✓ Shortlisted':'+ Shortlist'):(on?'✓':'+')
  }
}
function applyFilters() {
  f.page=0
  render()
  saveRoute()
}
function handleClick(e) {
  const button=e.target.closest('button')
  if (!button) return
  const d=button.dataset
  if (d.scope) {f.scope=d.scope;applyFilters()}
  if ('reset' in d) {f=blank();el('query').value='';applyFilters()}
  if ('page' in d) {f.page=Number(d.page);render();saveRoute();el('tools').scrollIntoView({block:'start'})}
  if (d.open) inspect(d.open)
  if ('back' in d&&stack.length) inspect(stack.pop().key,true)
  if (d.save) {
    if (saved.has(d.save)) saved.delete(d.save)
    else saved.set(d.save,1)
    updateButtons()
  }
  if (!current) return
  if ('keyCopy' in d) copy(current.key)
  if ('prop' in d) {
    const [source,assetId]=current.key.split(':')
    const uid=crypto.randomUUID?.()||'placement-'+Date.now()
    copy(JSON.stringify({uid,source,assetId,title:current.title,x:0,y:0,z:0,angle:0,scale:1,bounds:current.placementBounds},null,2))
  }
  if ('locations' in d) exportLocations(current)
  if ('room' in d) download(current.address+'-'+current.level+'.json',arrangement(current),'application/json')
  if ('floors' in d) {
    location.hash='rooms?plan='+encodeURIComponent(current.id)
    drawer.close()
  }
  if ('parts' in d) {
    for (const k of current.members||current.parts.map(p=>p[0])) saved.set(k,Math.min(9999,(saved.get(k)||0)+1))
    updateButtons()
    notify('Parts added to shortlist')
  }
}
async function start() {
  maps=await Promise.all(DCMaps.map(async b64=>JSON.parse(new TextDecoder().decode(await StudioPreview.inflate(b64)))))
  populate()
  document.addEventListener('click',handleClick)
  el('query').addEventListener('input',e=>{f.q=e.target.value;applyFilters()})
  for (const k of ['bank','family','district','sort']) {
    el(k).addEventListener('change',e=>{f[k]=e.target.value;if(k==='bank') f.family='';applyFilters()})
  }
  el('csv').onclick=exportShelf
  el('results').addEventListener('change',e=>{
    const input=e.target
    if (!input.dataset.count) return
    const n=Math.min(9999,Math.max(1,Math.round(Number(input.value)||1)))
    input.value=n
    saved.set(input.dataset.count,n)
    storeSaved()
    estimate()
  })
  el('close').onclick=()=>drawer.close()
  el('prev').onclick=()=>move(-1)
  el('next').onclick=()=>move(1)
  drawer.addEventListener('click',e=>{if (e.target===drawer) drawer.close()})
  drawer.addEventListener('close',()=>{
    // A new deep link may have reopened the dialog before this queued
    // event arrives. Never discard the new subject in that case.
    if (drawer.open) return
    session++
    rotation=null
    current=null
    if (location.hash.startsWith('#'+tab+'?') && /[?&]item=/.test(location.hash)) saveRoute()
    el('camera').onclick=null
    el('viewer').replaceChildren()
    if (el('toast').parentElement===drawer) document.body.append(el('toast'))
  })
  window.addEventListener('keydown',e=>{
    if (e.metaKey||e.ctrlKey||e.altKey) return
    if (drawer.open) {
      if (e.key==='ArrowLeft') move(-1)
      if (e.key==='ArrowRight') move(1)
    } else if (e.key==='/'&&e.target.tagName!=='INPUT'&&tab!=='budget') {
      e.preventDefault()
      el('query').focus()
    }
  })
  window.addEventListener('resize',()=>rotation?.())
  window.addEventListener('hashchange',nav)
  nav()
}
start().catch(error=>{
  el('deck').textContent='The catalogue could not open. Use the model CSV below or open this file in a recent browser.'
  el('results').textContent=error.message
  console.error(error)
})
