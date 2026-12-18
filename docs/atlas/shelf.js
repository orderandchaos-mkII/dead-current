'use strict'
// Shared catalogue controls. Render a small window of thumbnails, and
// discard all handlers and animation work on a tab change.
Field.shelf=function({name,type,items,params,groups,first,thumb,content,selected}){
  const {$,$$,stage,store,go,icon,pad,square,still,mobile}=Field
  const ids=Object.keys(items)
  const abort=new AbortController()
  let id=ids.includes(params.get('id'))?params.get('id'):first
  let shown=ids,active=Object.hasOwn(groups,params.get('group'))?params.get('group'):''
  const hero=type==='props'?'KP03A':'S07-front'
  const label=key=>items[key].name||items[key].title
  const suffix=type==='props'?'models':'characters'
  stage.innerHTML=`<section class="viewer ${type}">
    <button class="shade" aria-label="Close catalogue" hidden></button>
    <aside class="drawer">
      <div class="district" style="--photo:url(${still(hero)})">
        <span class="tag">${ids.length} ${suffix} &nbsp; / &nbsp; ${Object.keys(groups).length} ${type==='props'?'sets':'groups'}</span>
        <h1>${name}</h1></div>
      ${square('shelf-close','x','Close catalogue')}
      <div class="bar">
        <label class="lookup">${icon('search')}<input id="find-model" type="search" autocomplete="off" placeholder="Search ${suffix}" aria-label="Search ${suffix}"><kbd>/</kbd></label>
        <label class="select"><select id="category" aria-label="Collection"><option value="">All ${suffix}</option>
        ${Object.entries(groups).map(([k,g])=>`<option value="${k}">${g}</option>`).join('')}</select>${icon('down')}</label></div>
      <div id="collection">
        ${Object.entries(groups).map(([k,g])=>`<section data-section="${k}">
          <div class="bucket-label"><h2 class="tag">${g}</h2><span class="tag"></span></div><div class="shelf-grid">
          ${ids.filter(j=>items[j].group===k).map(j=>`<button data-id="${j}" aria-label="${label(j)}">
            ${thumb(items[j],j)}<span>${label(j)}</span></button>`).join('')}</div></section>`).join('')}
        <p id="nothing" hidden>No matches. Try another name or collection.</p>
      </div>
    </aside>
    <section class="exhibit">
      <div class="exhibit-bar">
        <button id="browse">${icon('lines')} Browse ${suffix}</button>
        <span class="tag" id="section-title"></span>
        <div class="actions">
          ${square('entry-prev','prev','Previous '+(type==='props'?'model':'character'))}
          <span class="tag" id="entry-index"></span>
          ${square('entry-next','next','Next '+(type==='props'?'model':'character'))}
        </div>
      </div>
      <div id="exhibit-inner">${content}</div>
    </section>
  </section>`
  const box=$('.viewer'),search=$('#find-model'),grid=$('#collection'),category=$('#category')
  const buttons=Object.fromEntries($$('[data-id]',grid).map(b=>[b.dataset.id,b]))
  const on=(el,event,fn,options={})=>el.addEventListener(event,fn,{...options,signal:abort.signal})
  const save=(details={})=>store({id,group:active||null,...details})
  function reveal(){
    const pick=buttons[id]
    if(pick.hidden)return
    const {top,bottom}=pick.getBoundingClientRect(),r=grid.getBoundingClientRect()
    if(top<r.top+38||bottom>r.bottom-6)grid.scrollTop+=top-r.top-45
  }
  function panel(open){
    const show=open&&mobile()
    box.classList.toggle('show-shelf',show)
    $('.shade').hidden=!show
    $('#browse').setAttribute('aria-expanded',show)
    $('.drawer').inert=mobile()&&!show
    $('.exhibit').inert=show
    if(show){$('#shelf-close').focus();reveal()}
  }
  function numbers(){
    const n=shown.indexOf(id),width=type==='props'?3:2
    $('#entry-index').textContent=(n<0?'–':pad(n+1,width))+' / '+pad(shown.length,width)
    $('#entry-next').disabled=$('#entry-prev').disabled=!shown.length||shown.length===1&&n===0
  }
  function choose(next,scroll=true){
    if(!ids.includes(next))return
    id=next
    for(const k of ids)buttons[k].setAttribute('aria-pressed',id===k)
    $('#section-title').innerHTML=`${icon(type==='props'?'cube':'turn')} ${name} <i>/</i> ${groups[items[id].group]}`
    document.title=label(id)+' — '+name+' — Dead Current'
    panel(false);numbers()
    $('#exhibit-inner').scrollTop=0
    if(scroll)reveal()
    selected(items[id],id,save)
  }
  function advance(n){
    const i=shown.indexOf(id)
    choose(shown[i<0?(n<0?shown.length-1:0):(i+n+shown.length)%shown.length])
  }
  function filter(){
    const words=search.value.toLowerCase().trim().split(/\s+/)
    active=category.value
    shown=ids.filter(k=>{
      const m=items[k],what=[label(k),groups[m.group],k].join(' ').toLowerCase()
      return (!active||active===m.group)&&words.every(word=>what.includes(word))
    })
    const counts={}
    for(const key of ids){
      const m=items[key],yes=shown.includes(key)
      buttons[key].hidden=!yes
      if(yes)counts[m.group]=(counts[m.group]||0)+1
    }
    for(const el of $$('[data-section]',grid)){
      const n=counts[el.dataset.section]||0
      el.hidden=!n
      $('span.tag',el).textContent=pad(n)
    }
    $('#nothing').hidden=shown.length>0
    grid.scrollTop=0;numbers()
  }
  category.value=active
  category.onchange=()=>{
    filter()
    if(shown.length&&!shown.includes(id))choose(shown[0])
    else {reveal();save()}
  }
  search.oninput=filter
  search.onkeydown=e=>{
    if(e.key==='Enter'&&shown.length){choose(shown[0]);search.blur()}
    if(e.key==='ArrowDown'&&shown.length){e.preventDefault();buttons[shown[0]].focus()}
  }
  grid.onclick=e=>{const target=e.target.closest('[data-id]');if(target)choose(target.dataset.id,false)}
  box.onclick=e=>{
    const b=e.target.closest('button[data-station]')
    if(b)go('map',{district:b.dataset.station[0],pin:b.dataset.station})
  }
  $('#entry-next').onclick=()=>advance(1)
  $('#entry-prev').onclick=()=>advance(-1)
  $('#browse').onclick=()=>panel(true)
  $('#shelf-close').onclick=$('.shade').onclick=()=>{panel(false);$('#browse').focus()}
  on(window,'resize',()=>{if(!mobile()||!box.classList.contains('show-shelf'))panel(false)})
  on(document,'keydown',e=>{
    if(e.defaultPrevented||e.ctrlKey||e.altKey||e.metaKey||$('dialog[open]'))return
    if(e.key==='Escape'&&mobile()&&box.classList.contains('show-shelf')){panel(false);$('#browse').focus();return}
    if(['INPUT','SELECT','CANVAS','VIDEO'].includes(e.target.nodeName))return
    if(e.key==='/'){e.preventDefault();panel(true);search.focus();search.select()}
    if(['ArrowRight','ArrowLeft'].includes(e.key)){e.preventDefault();advance(e.key==='ArrowRight'?1:-1)}
  })
  function stations(keys){
    if(!keys?.length)return ''
    return keys.map(key=>`<button data-station="${key}" title="Open on map · ${key}">
        ${type==='props'&&!window.FieldHistory?icon('pin'):`<img src="${still(key)}" alt="" loading="lazy">`}
        <span><small class="tag">${key[0]==='K'?'Kestrel':'Silt Marsh'}</small>${Placements.places[key]}</span>${icon('arrow')}</button>`).join('')
  }
  filter()
  return {choose,advance,save,on,stations,get id(){return id},start(){choose(id)},stop(){abort.abort()}}
}
