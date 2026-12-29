// Dead Current · public, offline-capable equipment editor.
(()=>{
'use strict';
const B=window.bench, {db,item,host,name,space,sockets,code,coilSlot,ammoSlot}=B;
const $=id=>document.getElementById(id);
const plural=n=>n.toLocaleString('en-GB');
const total=db.frames.reduce((n,f)=>n+f.count,0);
const two=n=>String(n).padStart(2,'0');
const short=(n,d=1)=>String(+n.toFixed(d));
const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[c]);
const img=id=>`<img alt="" src="../media/items/${item(id).key.toLowerCase()}.webp">`;
const paths={
  open:'M6 18 18 6M6 6H18V18',
  undo:'M9 4 3 10 9 16M3 10H14Q21 10 21 17V19',
  redo:'M15 4 21 10 15 16M21 10H10Q3 10 3 17V19',
  reset:'M3 3V9H9M3 9A9 9 0 1 1 4 17',
  shuffle:'M3 6H6C11 6 13 18 18 18H22L19 15M22 18 19 21M3 18H6Q8 18 10 15M14 9Q16 6 18 6H22L19 3M22 6 19 9',
  tune:'M4 5H9M13 5H20M4 12H14M18 12H20M4 19H6M10 19H20M9 3V7H13V3ZM14 10V14H18V10ZM6 17V21H10V17Z',
  link:'M10 9 13 6A5 5 0 1 1 20 13L17 16M14 15 11 18A5 5 0 1 1 4 11L7 8M8 16 16 8',
  save:'M5 3H19V21L12 16 5 21Z',
  fire:'M3 12H9M15 12H21M12 3V9M12 15V21M20 12A8 8 0 1 1 4 12A8 8 0 1 1 20 12Z',
  reload:'M4 4V10H10M20 20V14H14M4 10A8 8 0 0 1 19 7M20 14A8 8 0 0 1 5 17',
  hand:'M5 11V6a1.7 1.7 0 0 1 3.4 0v5-7a1.7 1.7 0 0 1 3.4 0v7-6a1.7 1.7 0 0 1 3.4 0v7-4a1.7 1.7 0 0 1 3.4 0v6c0 5-2.6 8-7 8-3 0-4.6-1.4-6.1-3.6L2 13a1.6 1.6 0 0 1 2.5-2l2.5 3',
  layers:'M2 7 12 2 22 7 12 12ZM2 12 12 17 22 12M2 17 12 22 22 17',
  tag:'M3 3H12L22 13 13 22 3 12ZM8 8H8.5',
  plus:'M5 12H19M12 5V19',minus:'M5 12H19',
  focus:'M3 8V3H8M16 3H21V8M21 16V21H16M8 21H3V16M8 12A4 4 0 1 1 16 12A4 4 0 1 1 8 12Z',
  expand:'M9 3H3V9M3 3 9 9M21 9V3H15M15 9 21 3M3 15V21H9M9 15 3 21M21 15V21H15M15 15 21 21',
  graph:'M9 3H15V8H9ZM2 16H8V21H2ZM16 16H22V21H16ZM5 16V12H19V16M12 8V12',
  art:'M3 3H21V21H3ZM3 17 9 11 14 16 18 12 21 15M15 8H16',
  pin:'M7 3H17L16 11 20 15H4L8 11ZM12 15V22',
  clear:'M5 5 19 19M19 5 5 19',
  check:'M4 12 9 17 20 6',
  lock:'M5 10H19V21H5ZM8 10V7A4 4 0 0 1 16 7V10M12 14V17',
  unlock:'M5 10H19V21H5ZM8 10V7A4 4 0 0 1 16 7M12 14V17',
  next:'M3 12H21L14 5M21 12 14 19',
  back:'M21 12H3L10 5M3 12 10 19',
  trash:'M3 6H21M9 6V3H15V6M6 6 7 21H17L18 6M10 10V17M14 10V17',
  write:'M4 16 16 4 20 8 8 20 3 21ZM13 7 17 11'
};
function icon(k){return `<svg aria-hidden="true" viewBox="0 0 24 24" class="ico"><path d="${paths[k]}"/></svg>`;}
for(const el of document.querySelectorAll('[data-icon]'))el.outerHTML=icon(el.dataset.icon);
const type={
  39:['Pulse rifle','Steady pulses, visible charge and enough reach to hold a street.'],
  40:['Ribbon carbine','The patrol line’s fast carbine. A short recovery makes it easy to follow moving targets.'],
  41:['Pulse pistol','Small enough to carry with both shoulder slots full. The first thing a new runner gets.'],
  71:['Precision rifle','One heavy shard, then the long sound of a bolt coming back.'],
  72:['Compact SMG','It drains the spool in a heartbeat. Built for stairwells and the backs of shops.'],
  73:['Longslide pistol','One press, one spark. Enough weight in the slide to make you think twice about the next one.'],
  74:['Pump shotgun','Five shells under the barrel. The fore-end comes all the way back after every shot.'],
  75:['Twin shotgun','Two short barrels and a broken hinge stop. Get both shots right.']
};
const starters=[
  ['Afterimage','v1.39.53.14.15.18.20.86.88.90.91.93'],
  ['Dead air','v1.40.54.13.81.83.84.86.87.89.92.94.0.108'],
  ['Exit wound','v1.41.101.78.0.17.84.86.87.0.0.0'],
  ['Lightkeeper','v1.71.99.79.16.18.19.27.88.90.91.93.104.109'],
  ['Feedback','v1.72.51.78.80.0.85.86.87.89.92.94'],
  ['Red shift','v1.73.55.78.0.18.84.27.88.0.0.0'],
  ['Sweeper','v1.74.76.13.0.82.20.27.88.90.91.93'],
  ['Last orders','v1.75.102.78.0.18.85.86.87.89.92.94']
].map(([title,row])=>({title,build:B.parse(row).build}));
const store='dc.armoury.v1.saved';
let shelf=[],messageTimer,reference=null,undo=[],redo=[],temporary=null,page='bench',slot=0;
let selected=0,ticket=null;
const initial=B.parse(location.hash);
let state={...(initial||starters[0]),locked:{}};
const model=window.DCModel($('stage'),s=>{if(!expanded())choose(s);});
function notice(t){
  clearTimeout(messageTimer);
  $('notice').textContent=t;$('notice').hidden=false;
  messageTimer=setTimeout(()=>$('notice').hidden=true,3700);
}
function titleOf(v){return v.title||name(v.build.frame);}
function address(b,title){
  return new URL('#'+code(b,title),location.protocol==='file:'?'https://orderandchaos-mkii.github.io/dead-current/armoury/':location.href).href;
}
function reflect(){
  const canonical='#'+code(state.build,state.title);
  if(location.hash!==canonical){
    try{history.replaceState(null,'',canonical);}catch{}
  }
}
function apply(next,tell=''){
  if(!B.valid(next.build))return notice('Those parts cannot share a frame.');
  if(JSON.stringify(next)!==JSON.stringify(state)){
    undo.push(state);if(undo.length>100)undo.shift();redo=[];
    state=next;
  }
  temporary=null;reflect();refresh();
  if(tell)notice(tell);
}
function change(build,msg){
  apply({...state,build,title:'',locked:state.locked},msg);
}
function toggle(el,v){el.setAttribute('aria-pressed',v);}
function updateList(el,html){
  const old=el.contains(document.activeElement)?document.activeElement.dataset:null;
  el.innerHTML=html;
  if(old){
    for(const key of ['slot','frame','part','load','host','pin','filter','node','target']){
      if(old[key]===undefined)continue;
      const button=Array.from(el.querySelectorAll('button')).find(e=>e.dataset[key]===old[key]);
      if(button){button.focus({preventScroll:true});break;}
    }
  }
}
function previous(take,put){
  if(!take.length)return;put.push(state);state=take.pop();
  temporary=null;reflect();refresh();
}
window.addEventListener('hashchange',()=>{
  const shared=B.parse(location.hash);
  if(!shared){notice('Unrecognised design. Your current build is unchanged.');return;}
  apply({...shared,locked:{}});visit('bench');
});
const expanded=()=>$('solo').getAttribute('aria-pressed')==='true';
$('undo').onclick=()=>previous(undo,redo);
$('redo').onclick=()=>previous(redo,undo);
document.addEventListener('keydown',e=>{
  if($('modal').open||$('overdrive')?.open)return;
  if(e.key==='Escape'){
    if(expanded())$('solo').click();
    else if(temporary)refresh();
    return;
  }
  if(page!=='bench'||!(e.ctrlKey||e.metaKey)||e.key.toLowerCase()!=='z')return;
  e.preventDefault();if(e.shiftKey)previous(redo,undo);else previous(undo,redo);
});


const stockLabel=['Irons','Integral','Bare','None','Clear','Factory','Bare','None','Standard','Standard','Standard'];
const seat=(frame,parts,s)=>s===ammoSlot?(B.supported(frame,9)?'Energy pack':'Shells'):s===3&&parts[3]===20?'Optic lens':host(frame).seats[s];
// Use the native catalogue for costs and benefits. Keeping local shorthand
// here used to hide disadvantages when handling or compatibility changed.
const partName=(id,s)=>id?name(id):db.standard[s];
const smallName=id=>name(id).replace(/^(Lumen|Vesper|Kite) /,'');
function info(id){return esc(item(id).description);}
function listFrames(){
  updateList($('frames'),db.frames.map(f=>{
    const legal=space(f.id,state.locked).size;
    return `<button data-frame="${f.id}" aria-pressed="${f.id===state.build.frame}" ${legal?'':'disabled'}
      title="${legal?type[f.id][0]+' · '+plural(legal)+' builds':'Unlock incompatible parts before changing frame'}">${img(f.id)} <span>${name(f.id)}</span></button>`;
  }).join(''));
}
$('frames').onclick=event=>{
  const el=event.target.closest('[data-frame]');if(!el||el.disabled)return;
  switchFrame(+el.dataset.frame);
};
function delta(a,b,exclude=-1){
  return a.parts.flatMap((id,s)=>s===exclude||id===b.parts[s]?[]:[(s===ammoSlot?'Load '+name(b.parts[s]):!b.parts[s]?'Remove '+name(id):id?name(id)+' → '+name(b.parts[s]):'Add '+name(b.parts[s]))]);
}
function switchFrame(frame){
  if(frame===state.build.frame)return;
  const next=space(frame,state.locked).best(state.build);
  if(!next)return notice('Unlock incompatible parts before changing frame.');
  const edits=delta(state.build,next);
  change(next,edits.length?edits.join(' · '):'All fitted parts carried over.');
}
const locked=s=>state.locked[s]!==undefined;
const upper=[8,coilSlot,4,0,3,7];
function mounts(){
  const {frame,parts}=state.build;
  const button=s=>!B.supported(frame,s)?'':`<button data-slot="${s}" title="${seat(frame,parts,s)} · ${partName(parts[s],s)}" class="${parts[s]?'has':''}" aria-pressed="${s===slot}"><small>${sockets[s]}</small><span>${parts[s]?name(parts[s]):stockLabel[s]}</span>${locked(s)?icon('lock'):''}</button>`;
  updateList($('sockets'),`<div class="upper">${upper.map(button).join('')}</div><div class="lowered">${host(frame).lower.map(button).join('')}</div>`);
  updateList($('mobileMounts'),db.standard.map((_,s)=>button(s)).join(''));
  updateList($('loads'),host(frame).slots[ammoSlot].map(k=>
    `<button data-load="${k}" title="${esc(item(k).description)}" aria-pressed="${parts[ammoSlot]===k}">${img(k)}<span><small>${k===parts[ammoSlot]?(locked(ammoSlot)?'Locked':'Loaded'):B.supported(frame,9)?'Energy pack':'Shell'}</small>${smallName(k)}</span></button>`).join(''));
}
function choose(s){
  if(!B.supported(state.build.frame,s))return;
  slot=s;temporary=null;mounts();options();preview();
  if(innerWidth<811&&$('parts').getBoundingClientRect().top>innerHeight*.87)
    $('slotNo').scrollIntoView({block:'center'});
}
for(const id of ['sockets','mobileMounts'])$(id).onclick=e=>{
  const target=e.target.closest('[data-slot]');if(target)choose(+target.dataset.slot);
};
function options(){
  const {frame,parts}=state.build;
  const benchOnly=(slot===0&&item(parts[3])?.key==='Glass')||host(frame).slots[slot].some(id=>item(id)?.bench);
  $('slotName').textContent=sockets[slot]+(slot===ammoSlot?'':benchOnly?' · Bench':' · Field');
  $('lock').innerHTML=locked(slot)?icon('lock')+' Locked':icon('unlock')+' Lock';
  $('lock').title=locked(slot)?'Allow edits':'Keep this choice during tuning and rolls';
  toggle($('lock'),locked(slot));
  const candidates=host(frame).slots[slot];
  updateList($('parts'),candidates.map(id=>{
    const active=parts[slot]===id;
    const draft=B.edit(state.build,slot,id,state.locked);
    const extras=draft?delta(state.build,draft,slot):[];
    const label=!draft?'Blocked by a locked choice':extras.length?extras.join(' · '):id?info(id):slot===coilSlot?'Teal · 1 shot per 1 E':'Frame as issued';
    const mark=!draft?'lock':active?'check':extras.length?'layers':'plus';
    return `<button data-part="${id}" aria-pressed="${active}" ${!draft?'disabled':''}>
      ${id?img(id):'<span class="empty">'+icon('minus')+'</span>'}
      <span><strong>${partName(id,slot)}</strong><small>${label}</small></span>${icon(mark)}</button>`;
  }).join(''));
}
function choosePart(id){
  const proposal=B.edit(state.build,slot,id,state.locked);
  if(!proposal)return notice('A locked mount blocks this choice.');
  if(id===state.build.parts[slot])return preview();
  const extras=delta(state.build,proposal,slot);
  if(!extras.length){change(proposal);return;}
  temporary=proposal;preview(proposal);
}
$('parts').onclick=e=>{const el=e.target.closest('[data-part]');if(el)choosePart(+el.dataset.part);};
$('loads').onclick=e=>{
  const el=e.target.closest('[data-load]');if(!el)return;
  const id=+el.dataset.load;choose(ammoSlot);choosePart(id);
};
function tryPart(e){
  const el=e.target.closest('[data-part]');
  if(!el||el.disabled||temporary||e.pointerType==='touch')return;
  const b=B.edit(state.build,slot,+el.dataset.part,state.locked);
  if(b)preview(b);
}
$('parts').addEventListener('pointerover',tryPart);
$('parts').onpointerleave=()=>{if(!temporary)preview();};
$('accept').onclick=()=>{if(temporary)change(temporary);};
$('explain').onclick=e=>{if(e.target.closest('[data-cancel]'))refresh();};
$('lock').onclick=()=>{
  const pins={...state.locked};
  if(locked(slot))delete pins[slot];else pins[slot]=state.build.parts[slot];
  apply({...state,locked:pins},(locked(slot)?'Unlocked ':'Locked ')+sockets[slot].toLowerCase());
};
function preview(candidate=state.build){
  const active=code(candidate)===code(state.build);
  const {frame,parts}=candidate,r=B.read(candidate);
  $('modelName').textContent=name(frame);
  const film=$('night-clip');
  film.dataset.film=name(frame).toLowerCase();
  film.href='live-fire/'+film.dataset.film+'.mp4';
  film.setAttribute('aria-label','Watch '+name(frame)+' at night, 4.8 seconds. Contains flashing lights and blood.');
  const idx=db.frames.indexOf(host(frame));
  $('kind').textContent=(active?'DC '+two(idx+1):'Preview')+'   /   '+type[frame][0];
  if(active&&state.title){
    const label=document.createElement('i');label.textContent='“'+state.title+'”';$('modelName').append(label);
  }
  $('totals').innerHTML=[['Power',short(r.power),''],['Range',Math.round(r.range),'m'],['Shots',r.capacity,B.supported(frame,9)?' / '+r.units+' E':''],['Loaded',r.kg.toFixed(2),'kg']].map(([tag,n,u])=>
    `<span class="metric"><label>${tag}</label><strong>${n}</strong><small>${u}</small></span>`).join('');
  const picked=parts[slot];
  $('slotNo').textContent=two(slot+1)+' / '+seat(frame,parts,slot);
  const count=space(frame,{...state.locked,[slot]:picked}).size;
  const side=delta(state.build,candidate,slot);
  $('accept').hidden=!temporary;
  $('accept').textContent='Fit '+partName(picked,slot);
  $('explain').innerHTML=active?
    `<strong>${plural(count)} ${count===1?'build':'builds'}</strong> with this choice.${locked(slot)?' Unlock to change.':' Lock it to keep it when tuning.'}`:
    `<strong>${partName(picked,slot)}</strong> · ${picked?info(picked):'Remove the current module'}${side.length?'<br><b>'+side.join(' · ')+'</b>':''}${temporary?'<br><button data-cancel>Cancel preview</button>':''}`;
  for(const btn of $('parts').children)btn.classList.toggle('pending',!active&&+btn.dataset.part===picked);
  model.display(candidate,slot);performancePanel(candidate,active?reference?.build:state.build);
}
function refresh(){
  temporary=null;
  if(!B.supported(state.build.frame,slot))slot=0;
  $('undo').disabled=!undo.length;$('redo').disabled=!redo.length;
  $('roll').disabled=space(state.build.frame,state.locked).size<2;
  $('reset').title='Strip unlocked parts and load the standard round';
  listFrames();mounts();options();preview();resetTest();savedCount();
}
$('reset').onclick=()=>{
  const next=space(state.build.frame,state.locked).best(B.stock(state.build.frame));
  change(next,'Unlocked parts returned to factory settings.');
};
$('roll').onclick=()=>{
  const f=host(state.build.frame),lens={...state.locked};
  // Bias towards visibly overbuilt silhouettes. Favour a populated mount
  // only when a legal completion is still possible under all current locks.
  for(let s=0;s<ammoSlot;s++){
    if(locked(s)||Math.random()<.12)continue;
    const choices=f.slots[s].filter(id=>id&&space(f.id,{...lens,[s]:id}).size>0);
    if(choices.length)lens[s]=choices[Math.floor(Math.random()*choices.length)];
  }
  let all=space(f.id,lens),next=all.get(Math.floor(Math.random()*all.size));
  if(code(next)===code(state.build)){
    all=space(f.id,state.locked);next=all.get(0);
    if(code(next)===code(state.build))next=all.get(1);
  }
  change(next,'Cursed roll · '+plural(space(f.id,state.locked).size)+' legal choices');
};


const metrics=[
  ['power','Power','',108,1],['range','90% range','m',320,1],['kick','Kick','°',13,-1],
  ['rpm','Cycle rate','rpm',1100,1],['reload','Reload','s',4,-1],['capacity','Shots','',72,1],
  ['zoom','Max zoom','×',8,1],['sound','Report','%',125,-1],['kg','Loaded','kg',15,-1],
  ['aim','ADS time','ms',480,-1],['sway','Aim sway','mrad',1.6,-1],['flash','Flash','%',180,-1],
  ['hip','Hip radius at 10 m','cm',45,-1],['bloom','Bloom per shot','mrad',17,-1],['reset','First shot reset','ms',920,-1]
];
function metric(x,key){return (key==='sound'||key==='flash')?100*x[key]:key==='zoom'?x[key]||1:x[key];}
function diff(current,ref,sign,d){
  if(ref===undefined)return '';
  const v=+(current-ref).toFixed(d);
  if(!v)return '';
  return `<em class="${v*sign<0?'minus':''}">${v>0?'+':''}${v}</em>`;
}
function hipPattern(r,other,distance){
  // Orthographic target, in metres. The same scale applies to every
  // weapon at this distance so a smaller cone really does look smaller.
  const scale=120/Math.max(.68,.096*distance);
  const radius=s=>s.hip*distance/1000;
  const width=s=>radius(s)<.5?short(200*radius(s),1)+' cm':short(2*radius(s),2)+' m';
  const circle=(rad,style)=>'<circle r="'+(rad*scale).toFixed(3)+'" '+style+'/>';
  $('hip-pattern').innerHTML=`
    <svg viewBox="-60 -60 120 120" aria-hidden="true" fill="none">
      <path stroke="#24313a" d="M-60 -30h120M-60 0h120M-60 30h120M-30 -60v120M0 -60v120M30 -60v120"/>
      ${circle(.225,'stroke="#f1eedf" fill="#f1eedf18"')}
      ${circle(radius(r),'stroke="#78f8cc" stroke-width="1.7" fill="#78f8cc28"')}
      ${other?circle(radius(other),'stroke="#ff729f" stroke-width="1.6" stroke-dasharray="4 3"'):''}
      <path stroke="#f1eedf" d="M-2 0h4M0 -2v4"/>
    </svg>
    <div><div class="term">Hip fire · ${distance} m</div>
      <strong>${width(r)}</strong> across
      ${other?'<p class="reference">Reference · '+width(other)+'</p>':''}
      <p>Standing first shot${r.radius?' before pellet scatter':''}.<br>White ring · 45 cm target.</p>
    </div>`;
}
function performancePanel(candidate,compare){
  const r=B.read(candidate),other=compare&&B.read(compare);
  $('stats').innerHTML=metrics.map(([key,title,unit,max,sign])=>{
    if(key==='capacity'&&!B.supported(candidate.frame,9))title='Shells';
    const n=metric(r,key),ref=other&&metric(other,key);
    const d=['rpm','aim','reset','capacity'].includes(key)?0:2;
    if(key==='capacity'&&B.supported(candidate.frame,9))unit='/ '+r.units+' E';
    return `<div class="stat"><label>${title}</label><div class="reading"><b>${short(n,d)}</b><small>${unit}</small>${diff(n,ref,sign,d)}</div>
      <div class="bar"><span style="width:${Math.min(100,n/max*100)}%"></span>${other?'<i style="left:'+Math.min(100,ref/max*100)+'%"></i>':''}</div></div>`;
  }).join('');
  const distance=+$('distance').value;
  $('meters').textContent=distance+' m';
  hipPattern(r,other,distance);
  const row=B.at(r,distance),ref=other&&B.at(other,distance);
  const drain=Math.max(1,r.power,other?.power||0),fall=Math.max(1,B.at(r,200).drop);
  const line=(stat,k='power')=>Array.from({length:101},(_,i)=>{
    const x=i*2,p=B.at(stat,x);
    const y=k==='power'?98-90*p.power/drain:7+86*p.drop/fall;
    return (i?'L':'M')+x*2+' '+short(y,2);
  }).join('');
  const readings=[['Power',row.power,ref?.power,'',1],['Drop',row.drop*100,ref&&ref.drop*100,'cm',-1]];
  if(row.radius||ref?.radius)readings.push(['Pellets Ø',row.radius*2,ref&&ref.radius*2,'m',-1]);
  else readings.push(['Retained',row.factor*100,ref&&ref.factor*100,'%',1]);
  $('loadKey').textContent=smallName(candidate.parts[ammoSlot])+' / '+(r.radius?'8 traces':['Standard','Low impact','Piercing'][r.impact]||'Standard');
  $('flight').innerHTML=`<svg class="trace" aria-hidden="true" viewBox="0 0 400 100" preserveAspectRatio="none">
    <path class="drop" d="${line(r,'drop')}"/>
    ${other?'<path class="ghost" d="'+line(other)+'"/>':''}<path d="${line(r)}"/>
    <path class="aim" d="M${2*distance} 0v100"/>
    <ellipse class="dot" cx="${2*distance}" cy="${98-90*row.power/drain}" rx="2.8" ry="3"/>
    </svg><div class="row"><span class="term">0 m</span><span class="term">Power · ${other?'Reference · ':''}Drop</span><span class="term">200 m</span></div>
    <div class="results">${readings.map(([title,x,y,u,s])=>`<div class="stat"><label>${title}</label><div class="reading"><b>${short(x)}</b><small>${u}</small>${diff(x,y,s,1)}</div></div>`).join('')}</div>`;
  const previewing=code(state.build)!==code(candidate);
  $('pin').innerHTML=icon('pin')+(reference?'Unpin':'Pin to compare');
  toggle($('pin'),!!reference);
  const tag=previewing?'Current build':reference?'Pinned':'';
  const custom=reference&&!previewing&&reference.title&&reference.title!==name(reference.build.frame);
  $('compare').innerHTML=other?`<div class="compare-bar"><div class="mini"></div><span>${tag} ${custom?esc(reference.title)+' · ':''}${name(compare.frame)}</span>
    ${!previewing?'<button id="swap">Swap</button>':''}</div>`:'';
  if(other)$('compare').querySelector('.mini').append(DCPlate(compare));
  if($('swap'))$('swap').onclick=()=>{
    const load=reference;reference=state;apply({...load,locked:load.locked||{}});
  };
}
$('pin').onclick=()=>{
  reference=reference?null:state;
  refresh();notice(reference?'Pinned. Change a part to compare.':'Comparison cleared.');
};
$('distance').oninput=()=>preview(temporary||state.build);
for(const id of ['hands','explode'])$(id).onclick=()=>{
  const active=$(id).getAttribute('aria-pressed')!=='true';
  toggle($('hands'),active&&id==='hands');
  toggle($('explode'),active&&id==='explode');
  model.view(!active?'assembled':id==='hands'?'hands':'exploded');
};
$('hints').onclick=()=>{
  const off=$('stage').classList.toggle('clean');toggle($('hints'),!off);model.request();
};
$('near').onclick=()=>model.scale(1.22);
$('away').onclick=()=>model.scale(1/1.22);
$('home').onclick=()=>model.home();
$('solo').onclick=()=>{
  const v=!expanded();
  toggle($('solo'),v);
  $('solo').setAttribute('aria-label',v?'Leave full screen':'Inspect full screen');
  $('solo').closest('.console').classList.toggle('expanded',v);
  $('stage').classList.toggle('clean',v||$('hints').getAttribute('aria-pressed')==='false');
  document.querySelector('header').inert=v;
  for(const el of document.querySelectorAll('.drawer,.lower,.toolbar,#frames,#notes,footer'))el.inert=v;
  model.request();
};


const modal=$('modal');
function popup(title,html,kind=''){
  modal.className=kind;
  modal.innerHTML=`<div class="rail"><h2 id="dialogTitle">${esc(title)}</h2><button data-close aria-label="Close">${icon('clear')}</button></div>${html}`;
  modal.querySelector('[data-close]').onclick=()=>modal.close();
  if(!modal.open)modal.showModal();
}
modal.addEventListener('click',e=>{
  if(e.target===modal){
    const r=modal.getBoundingClientRect();
    if(e.clientX<r.left||e.clientY<r.top||e.clientX>r.right||e.clientY>r.bottom)modal.close();
  }
});
$('flash-film').onclick=()=>{
  hush();
  popup('Highcross',`<p>One Lumen, six fittings. Watch the wall to the left of the window. The shot count uses a full 12 E magazine. Contains flashes and gunfire.</p>
    <video controls playsinline aria-label="Muzzle and coil comparison" src="lumen-fittings.mp4"></video>`,'firing');
  const film=modal.querySelector('video');
  // Native cues also work in the offline file bundle.
  if(window.VTTCue){
    const track=film.addTextTrack('captions','English','en');
    track.mode='hidden';
    ['Standard · sharp electric crack','Hush · muted shot','Veil · soft mechanical click',
      'Surge · heavy blast','Dusk · quiet blue pulse','Redline · heavy red pulse'].forEach((label,i)=>{
      track.addCue(new VTTCue(2*i+.34,2*i+1.65,'['+label+']'));
    });
  }
  modal.addEventListener('close',()=>{film.pause();film.remove();},{once:true});
  film.play().catch(()=>{}); // Native controls remain available if autoplay is blocked.
};
const tuneGoals=[
  ['power','Highest single hit','Power before distance or protection'],
  ['reach','Longest reach','Furthest point with 90% of power left'],
  ['control','Least kick','Smallest angular rise per shot'],
  ['quiet','Quietest','Lowest report, then recoil'],
  ['burst','Peak output','Power per second without reloading'],
  ['sustained','Long fight','Includes an empty reload after each magazine']
];
$('tune').onclick=()=>{
  const domain=space(state.build.frame,state.locked);
  popup('Tune '+name(state.build.frame),`<p>${plural(domain.size)} legal builds with the current locks. Equal results favour the fewest swaps.</p>
    <form id="tuner"><label for="goal">Find a build for</label>
    <select id="goal">${tuneGoals.map(([k,v])=>`<option value="${k}">${v}</option>`).join('')}</select>
    <div id="goalResult"></div><button class="mint">Apply build ${icon('next')}</button></form>`);
  let result;
  function calculate(){
    const k=$('goal').value;
    result=domain.best(state.build,k);
    const changes=delta(state.build,result);
    const val=x=>{
      const s=B.read(x),cycle=60/s.rpm;
      return ({power:short(s.power),reach:short(s.range)+' m',control:short(s.kick,2)+'°',quiet:short(s.sound*100)+'%',
        burst:short(s.power/cycle)+'/s',sustained:short(s.power*s.capacity/((s.capacity-1)*cycle+s.reload))+'/s'})[k];
    };
    $('goalResult').innerHTML=`<div class="plot"></div><strong class="term">${val(state.build)} → ${val(result)}</strong>
      <p>${tuneGoals.find(r=>r[0]===k)[2]}.</p><p>${changes.join(' · ')||'Already the best fit.'}</p>`;
    $('goalResult').firstChild.append(DCPlate(result));
    $('tuner').querySelector('button').disabled=!changes.length;
  }
  calculate();$('goal').onchange=calculate;
  $('tuner').onsubmit=e=>{
    e.preventDefault();modal.close();
    if(!reference)reference=state;
    change(result,'Tuning applied. Your previous design is available in Undo.');
  };
};
function savedCount(){$('savedCount').textContent=shelf.length;}
function loadShelf(){
  try{
    const data=JSON.parse(localStorage.getItem(store)||'[]');
    if(!Array.isArray(data))throw Error('shelf');
    shelf=data.slice(0,500).map(B.parse).filter(v=>v?.title);
  }catch{notice('Local saves unavailable. Share a link to keep this build.');}
  savedCount();
}
function persist(next){
  if(next.length>500){notice('The shelf holds 500 designs. Export a backup before clearing room.');return false;}
  try{
    localStorage.setItem(store,JSON.stringify(next.map(r=>code(r.build,r.title))));
    shelf=next;savedCount();
    if(page==='vault')showShelf();
    return true;
  }catch{notice('Couldn’t save in this browser. Copy a share link instead.');return false;}
}
window.addEventListener('storage',e=>{if(e.key===store||!e.key){loadShelf();if(page==='vault')showShelf();}});
function saveEntry(index){
  const old=shelf[index],current=old||state;
  const suggestion=current.title||name(current.build.frame)+' / '+two(shelf.length+1);
  popup(old?'Rename build':'Save build',`<div id="drawing" class="plot"></div>
    <p>Saved on this browser. A share link or exported collection gives you a portable copy.</p>
    <form id="titleForm">
      <label for="title">Build name</label><input id="title" maxlength="48" autocomplete="off" required value="${esc(suggestion)}">
      <span id="problem" role="alert" class="warning"></span><button class="mint">${old?'Rename':'Save to collection'}</button>
    </form>`);
  $('drawing').append(DCPlate(current.build));
  $('title').select();
  $('titleForm').onsubmit=e=>{
    e.preventDefault();
    const title=B.limitTitle($('title').value);
    if(!title){$('problem').textContent='Give your design a name.';return;}
    const next={build:current.build,title};
    if(shelf.some(v=>v!==old&&v.title.toLowerCase()===title.toLowerCase())){
      $('problem').textContent='Name already in use. Choose another to keep both.';return;
    }
    if(old&&!shelf.includes(old)){$('problem').textContent='Your collection changed in another window. Open the design again.';return;}
    if(!persist(old?shelf.map(v=>v===old?next:v):[next,...shelf])){
      $('problem').textContent='Unable to save. Check storage or copy a link instead.';return;
    }
    modal.close();
    if(!old||code(old.build,old.title)===code(state.build,state.title)){state={...state,title};reflect();refresh();}
    notice('Saved “'+title+'”');
  };
}
function share(v){
  const url=address(v.build,v.title);
  popup('Share build',`<div id="drawing" class="plot"></div><p>${esc(titleOf(v))} · The link contains the frame, ammunition and all eleven mounts. Anyone can open and edit a copy.</p>
    <label for="shareLink">Link to this design</label>
    <input id="shareLink" readonly value="${esc(url)}">
    <div id="copied" role="status"></div><div class="buttons">
    ${navigator.share?'<button id="systemShare">Share…</button>':''}
    <button id="copy" class="mint">${icon('link')} Copy link</button></div>`);
  $('drawing').append(DCPlate(v.build));
  $('shareLink').onclick=()=>$('shareLink').select();
  $('copy').onclick=async()=>{
    $('shareLink').select();
    try{
      await navigator.clipboard.writeText(url);
      $('copied').textContent='Link copied.';
    }catch{
      let ok=false;try{ok=document.execCommand('copy');}catch{}
      $('copied').textContent=ok?'Link copied.':'Select and copy the link above.';
    }
  };
  if($('systemShare'))$('systemShare').onclick=()=>navigator.share({title:'Dead Current · '+titleOf(v),url}).catch(()=>{});
}
function importEntry(){
  popup('Open a design',`<form id="importForm">
    <label for="shareCode">Armoury link or design code</label>
    <input id="shareCode" required autocomplete="off" maxlength="1800" placeholder="Paste a build link">
    <div id="error" class="warning" role="alert"></div><button class="mint">Open on bench</button>
    <p>Or merge an exported collection into your local saves. Existing designs stay put.</p>
    <label for="importFile">Collection file</label>
    <input type="file" accept=".json,application/json" id="importFile">
    </form>`);
  $('importForm').onsubmit=e=>{
    e.preventDefault();const v=B.parse($('shareCode').value);
    if(!v){$('error').textContent='Unknown or incompatible design. Check the whole link.';return;}
    modal.close();apply({...v,locked:{}});visit('bench');
  };
  $('importFile').onchange=async e=>{
    const file=e.target.files[0];if(!file)return;
    try{
      if(file.size>1000000)throw Error();
      const data=JSON.parse(await file.text());
      if(data?.format!=='dc-armoury-v1'||!Array.isArray(data.builds)||data.builds.length>500)throw Error();
      const next=shelf.slice();
      for(const row of data.builds){
        const v=B.parse(row);if(!v?.title)throw Error();
        if(next.some(r=>code(r.build,r.title)===code(v.build,v.title)))continue;
        const base=Array.from(v.title).slice(0,41).join('');
        for(let i=2;next.some(r=>r.title.toLowerCase()===v.title.toLowerCase());i++)v.title=base+' ('+i+')';
        next.push(v);
        if(next.length>500)throw Error();
      }
      const n=next.length-shelf.length;
      if(!persist(next))throw Error();
      modal.close();notice('Imported '+n+' designs.');
    }catch{
      if($('error'))$('error').textContent='Unable to import that file. Check the format and the 500 design limit.';
    }
  };
}
function exportShelf(){
  const json=JSON.stringify({format:'dc-armoury-v1',builds:shelf.map(r=>code(r.build,r.title))},null,2);
  const url=URL.createObjectURL(new Blob([json],{type:'application/json'}));
  const a=document.createElement('a');a.download='dead-current-designs.json';a.href=url;a.click();
  setTimeout(()=>URL.revokeObjectURL(url),15000);
}
$('save').onclick=()=>saveEntry(-1);
$('share').onclick=()=>share(state);


function pageTitle(title,action=''){
  return `<div class="toolbar"><h1><b class="slash">///</b> ${title}</h1><div class="tools">${action}<button data-back>${icon('back')} Bench</button></div></div>`;
}
function showShelf(){
  function card(v,i,demo=false){
    const r=B.read(v.build);
    return `<article data-index="${i}" class="buildcard" data-set="${demo?'presets':'local'}">
      <button aria-label="Load ${esc(titleOf(v))}" class="cover" data-cmd="open"></button>
      <p class="term">${name(v.build.frame)} / ${smallName(v.build.parts[ammoSlot])}</p>
      <h3>${esc(titleOf(v))}</h3>
      <p>${short(r.power)} power · ${Math.round(r.range)} m · ${r.kg.toFixed(2)} kg</p>
      <div class="buttons">
        <button data-cmd="open" class="mint">Load</button>
        <button data-cmd="pin">Compare</button><button data-cmd="share" aria-label="Share ${esc(titleOf(v))}">${icon('link')}</button>
        ${demo?'':'<button data-cmd="rename" aria-label="Rename">'+icon('write')+'</button><button data-cmd="delete" aria-label="Delete">'+icon('trash')+'</button>'}
      </div></article>`;
  }
  $('vault').innerHTML=pageTitle('Saved designs','<button id="openLink">'+icon('link')+' Import</button><button id="download" '+(shelf.length?'':'disabled')+'>Export</button>')+
    `<p class="dek">Saved in this browser. Export the collection to move it to another device.</p>
    <div class="grid-cards">${shelf.map((v,i)=>card(v,i)).join('')}</div>
    ${shelf.length?'':'<div class="no-saves"><h3>Your shelf is empty</h3><button id="saveHere" class="mint">'+icon('save')+' Save current build</button></div>'}
    <h2 class="small-head">Workshop builds</h2>
    <div class="grid-cards">${starters.map((v,i)=>card(v,i,true)).join('')}</div>`;
  const row=el=>(el.dataset.set==='local'?shelf:starters)[+el.dataset.index];
  for(const el of $('vault').querySelectorAll('[data-set]'))el.querySelector('.cover').append(DCPlate(row(el).build));
  if($('saveHere'))$('saveHere').onclick=()=>saveEntry(-1);
  $('openLink').onclick=importEntry;$('download').onclick=exportShelf;
  $('vault').onclick=e=>{
    const el=e.target.closest('[data-set]'),action=e.target.closest('[data-cmd]')?.dataset.cmd;
    if(!el||!action)return;
    const v=row(el);
    if(action==='open'){apply({...v,locked:{}});visit('bench');}
    if(action==='pin'){reference=v;visit('bench');$('compare').scrollIntoView({block:'center'});}
    if(action==='share')share(v);
    if(action==='rename')saveEntry(+el.dataset.index);
    if(action==='delete'){
      popup('Remove design?',`<p>Delete “${esc(v.title)}” from this browser?</p>
        <div class="buttons"><button id="cancel">Keep</button><button class="hot" id="erase">Delete</button></div>`);
      $('cancel').onclick=()=>modal.close();
      $('erase').onclick=()=>{if(persist(shelf.filter(value=>value!==v)))modal.close();};
    }
  };
}
const inPrint=[
  [13,15,18,20,89],[13,16,19,27,92],[78,17,84,86,87],[79,81,84,91,93],
  [78,80,85,90,94],[78,83,84,27,88],[13,82,27,89,91],[78,18,86,87,92]
].map((ids,i)=>{
  const build=B.stock(db.frames[i].id);
  for(const id of ids)build.parts[item(id).slot]=id;
  if(!B.valid(build))throw Error('Invalid field sheet');
  return {build,title:'Plate '+two(i+1)};
});
const plates=db.frames.map(f=>f.id).concat(0);
function print(id){
  const i=plates.indexOf(id);
  const src='sheets/'+(id?item(id).key.toLowerCase():'modules')+'.webp';
  const title=two(i+1)+' / '+(id?name(id):'Modules');
  popup(title,`<img src="${src}" alt="${title} illustrated hardware plate"><div class="buttons">
    <button id="prevPlate" aria-label="Previous sheet">${icon('back')}</button>
    <a class="button" href="${src}" download>Download</a>
    ${id?'<button id="try" class="mint">Load build</button>':'<button id="trace">All parts</button>'}
    <button id="nextPlate" aria-label="Next sheet">${icon('next')}</button></div>`,'art');
  $('nextPlate').onclick=()=>print(plates[(i+1)%plates.length]);
  $('prevPlate').onclick=()=>print(plates[(i+plates.length-1)%plates.length]);
  if($('try'))$('try').onclick=()=>{modal.close();apply({...inPrint[i],locked:{}});visit('bench');};
  if($('trace'))$('trace').onclick=()=>{modal.close();visit('wiring');};
}
function showPrints(){
  $('sheets').innerHTML=pageTitle('Field sheets')+`<p class="dek">District issue, private alterations and the complete rack of loose modules. Select a plate for a closer look.</p>
      <div class="prints">${plates.map((id,i)=>`<button data-sheet="${id}">
      <img width="1600" height="2000" loading="lazy" src="sheets/${id?item(id).key.toLowerCase():'modules'}.webp" alt="${id?name(id):'Modules'} illustrated sheet">
      <span>${id?type[id][1]:'Which parts need a workbench? Compare 20 bench mods and 12 field swaps.'}</span></button>`).join('')}</div>`;
  $('sheets').onclick=e=>{
    const el=e.target.closest('[data-sheet]');if(el)print(+el.dataset.sheet);
  };
}
$('art').onclick=()=>print(state.build.frame);


// Layout by socket. Each cable ends on an actual button. Counts include
// all valid dependencies, including the two optical chain requirements.
const families=[39,40,41,74].map(frame=>host(frame).slots[ammoSlot]);
const modules=s=>Array.from(new Set(db.frames.flatMap(f=>f.slots[s].filter(Boolean))));
let inspect=0,inspectFrame=0,traceLocks=true;
const rules={
  13:'Takes the Glass chip.',14:'Takes the Glass chip.',16:'Feeds Echo. Hush and Veil block it.',
  17:'Cannot share the frame with Flux.',19:'Needs the Flux core.',20:'Needs a Prism or Oracle sight.',
  78:'Fixed glass. No chip extension.',79:'Cannot take the Glass chip.',82:'No pattern change with single slugs.',
  83:'Cannot share the frame with Flux.',85:'More pulses, less power in each.'
};
const inlet=id=>item(id).slot<0?ammoSlot:item(id).slot;
function possible(frame,id){
  if(!id)return space(frame,traceLocks?state.locked:{}).size;
  const s=inlet(id);
  if(traceLocks&&locked(s)&&state.locked[s]!==id)return 0;
  return space(frame,{...(traceLocks?state.locked:{}),[s]:id}).size;
}
function wire(){
  const sel=inspectFrame||state.build.frame;
  const f=host(sel);
  const inputs=inspect?inlet(inspect):-1;
  const choices=db.frames.map(f=>[f.id,possible(f.id,inspect)]);
  const all=choices.reduce((n,r)=>n+r[1],0);
  const here=possible(sel,inspect);
  const follow=space(sel,traceLocks?state.locked:{}).best(state.build);
  const use=inspect&&follow?B.edit(follow,inputs,inspect,traceLocks?state.locked:{}):follow;
  const head=inspect?name(inspect):name(sel);
  const locks=Object.keys(state.locked).length;
  const browse=(id,s)=>{
    const fits=possible(sel,id);
    const current=follow?.parts[s]===id;
    return `<button class="node ${fits?'fits':'other'} ${current?'installed':''}" aria-pressed="${id===inspect}"
      title="${name(id)} · ${fits?plural(fits)+' builds on '+name(sel):'See other frames'}" data-node="${id}">${img(id)} <span>${s===ammoSlot?smallName(id):name(id)}</span></button>`;
  };
  const branches=[...sockets.slice(0,ammoSlot).map((s,i)=>[i,s,modules(i)]),
    ...families.map((ids,i)=>[ammoSlot,['Shard packs','Ribbon packs','Spark packs','Shells'][i],ids])];
  const html=pageTitle('Connections',`<button id="useLocks" aria-pressed="${traceLocks}" ${locks?'':'disabled'}>${icon('lock')} Respect locks · ${locks}</button>`)+
    `<p class="dek">${plural(total)} legal builds. Pick a part to trace its frames, or a frame to light up its options.</p>
    <div class="wiring-grid">
      <div class="matrix">
        <svg id="harness" aria-hidden="true"></svg>
        <div class="hosts">${choices.map(([id,c])=>
        `<button data-host="${id}" class="${c?'accepts':'other'}" aria-pressed="${sel===id}">
          ${img(id)}<span>${name(id)}<small>${c?plural(c):'No fit'}</small></span></button>`).join('')}</div>
        <div class="branches">${branches.map(([s,label,list])=>
          `<div class="branch ${list.includes(inspect)?'chosen':''}" data-inlet="${s}">
             <span class="outlet">${label}</span>${list.map(id=>browse(id,s)).join('')}</div>`).join('')}
        </div>
      </div>
      <aside class="readout">
        <div class="rail"><p class="term">${inspect?sockets[inputs]+' / '+String(inspect).padStart(3,'0'):'Frame / '+String(sel).padStart(3,'0')}</p>
          ${inspect?'<button id="dismiss" aria-label="Clear part">'+icon('clear')+'</button>':''}</div>
        <div class="cut">${img(inspect||sel)}</div>
        <h2>${head}</h2>
        <p>${inspect?info(inspect)+'. '+(rules[inspect]||''):type[sel][1]}</p>
        ${inspect&&item(inspect).slot>=0?'<p class="term">'+(item(inspect).bench?'Safehouse workbench':'Field fit')+'</p>':''}
        <div class="bigstat"><strong>${plural(here)}</strong><small>builds on ${name(sel)}</small></div>
        <div class="bigstat"><strong>${plural(all)}</strong><small>across ${choices.filter(r=>r[1]).length} frames</small></div>
        ${here?`<div id="result"></div><p>${delta(state.build,use).join(' · ')||'Keep all fitted parts.'}</p>
          <button class="mint" id="wireFit">Open ${name(sel)} on bench ${icon('next')}</button>`:
          '<p>Choose a lit frame'+(locks&&traceLocks?' or turn off the lock filter':'')+'.</p>'}
        ${locks&&!traceLocks?'<p>Opening this design clears bench locks.</p>':''}
      </aside>
    </div>`;
  updateList($('wiring'),html);
  if($('result'))$('result').append(DCPlate(use));
  if($('wireFit'))$('wireFit').onclick=()=>{
    if(inspect)slot=inputs;
    apply({build:use,locked:traceLocks?state.locked:{},title:''});visit('bench');
  };
  $('useLocks').onclick=()=>{traceLocks=!traceLocks;wire();};
  if($('dismiss'))$('dismiss').onclick=()=>{inspect=0;wire();};
  requestAnimationFrame(drawLinks);
}
function drawLinks(){
  if(page!=='wiring'||!$('harness'))return;
  const root=$('harness'),base=root.getBoundingClientRect();
  const frame=inspectFrame||state.build.frame;
  const lines=[];
  for(const source of $('wiring').querySelectorAll('[data-host]')){
    const id=+source.dataset.host;
    const a=source.getBoundingClientRect();
    for(const branch of $('wiring').querySelectorAll('.branch')){
      const row=Array.from(branch.querySelectorAll('button'),x=>+x.dataset.node);
      if(inspect?!row.includes(inspect)||!possible(id,inspect):id!==frame||!row.some(k=>possible(id,k)))continue;
      const b=branch.getBoundingClientRect();
      const x=a.right-base.x,y=a.top-base.y+a.height/2,u=b.left-base.x,v=b.top-base.y+b.height/2,g=(u-x)*.67;
      lines.push(`<path class="${id===frame?'live':''}" d="M${x} ${y} C${x+g} ${y} ${u-g} ${v} ${u} ${v}"/>`);
    }
  }
  root.innerHTML=lines.join('');
}
$('wiring').onclick=e=>{
  const el=e.target.closest('[data-host],[data-node]');if(!el)return;
  if(el.dataset.host)inspectFrame=+el.dataset.host;
  else{
    inspect=+el.dataset.node===inspect?0:+el.dataset.node;
    if(inspect&&!possible(inspectFrame,inspect)){
      const other=db.frames.find(f=>possible(f.id,inspect));
      if(other)inspectFrame=other.id;
    }
  }
  wire();
};
window.addEventListener('resize',drawLinks);
document.fonts.ready.then(drawLinks);
$('catalogue').onclick=()=>visit('wiring',state.build.parts[slot]);
function visit(key,part=0){
  if(expanded())$('solo').click();
  page=key;temporary=null;
  for(const el of document.querySelectorAll('.page'))el.hidden=el.id!==key;
  for(const el of document.querySelectorAll('[data-page]')){
    if(el.dataset.page===key)el.setAttribute('aria-current','page');else el.removeAttribute('aria-current');
  }
  if(key==='bench')refresh();
  if(key==='sheets')showPrints();
  if(key==='vault')showShelf();
  if(key==='wiring'){inspect=part;inspectFrame=state.build.frame;traceLocks=true;wire();}
  window.scrollTo(0,0);
}
document.addEventListener('click',event=>{
  const el=event.target.closest('[data-page],[data-back]');if(el)visit(el.dataset.page||'bench');
});


// The test box is separate from the build state. It has no connection to a
// game profile and only plays on a user gesture.
let charge=0,lastBuild='',waiting=false,timer=0,cycle=0;
const sounds=new Set();
function cue(key,gain,rate=1){
  if(document.hidden)return;
  const player=new Audio('audio/'+key+'.mp3');
  player.volume=Math.min(1,gain*.66);
  player.playbackRate=rate;player.preservesPitch=false;
  sounds.add(player);player.onended=()=>sounds.delete(player);
  player.play().catch(()=>{sounds.delete(player);});
}
document.addEventListener('overdrive-toggle',e=>{
  if(e.detail)hush();
});
function hush(){
  for(const player of sounds)player.pause();
  sounds.clear();
}
function status(){
  const r=B.read(state.build);
  $('rounds').textContent=waiting?'Reload…':two(charge)+' / '+two(r.capacity);
  $('fire').disabled=waiting||!charge;
  $('reload').disabled=waiting||charge===r.capacity;
}
function resetTest(){
  if(lastBuild===code(state.build))return;
  hush();clearTimeout(timer);clearTimeout(cycle);cycle=0;waiting=false;
  lastBuild=code(state.build);charge=B.read(state.build).capacity;status();
}
function trigger(){
  const b=state.build,r=B.read(b);
  if(temporary)return notice('Confirm or cancel the preview first.');
  if(waiting||!charge||cycle)return;
  charge--;status();model.fire(r);
  const key=[b.frame,b.parts[coilSlot],b.parts[2]].filter(Boolean).map(id=>item(id).key.toLowerCase()).join('-');
  cue(key,1);
  cycle=setTimeout(()=>cycle=0,60000/r.rpm);
}
$('fire').onclick=trigger;
$('reload').onclick=()=>{
  if(waiting)return;
  waiting=true;status();
  const b=state.build,r=B.read(b);
  const span=r.reload*1000;
  cue('reload-'+name(b.frame).toLowerCase(),.8,B.read(B.stock(b.frame)).reload/r.reload);
  timer=setTimeout(()=>{waiting=false;charge=r.capacity;status();},span);
};
loadShelf();
// Take over from the startup handler once all four views are ready.
const tabs=$('bench-tabs'),opening=$('opening-tab');
if(tabs)tabs.onclick=null;
if(opening&&!opening.hidden){
  opening.hidden=true;
  visit(tabs.querySelector('[aria-current]').dataset.page);
}else refresh();
if(!initial&&location.hash)notice('That design is invalid. Loaded a workshop build instead.');
else if(!location.hash)reflect();
})();
