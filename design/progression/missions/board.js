(() => {
  'use strict';
  const $=s=>document.querySelector(s);
  const all=s=>Array.from(document.querySelectorAll(s));
  const {jobs,families,forms,labels,gates,traders,notes,shortlist,districts,chance,median,risk}=window.Fieldwork;
  const census=window.Census;
  const base='../../../docs/';
  const pct=p=>p>0&&p<.00005?'<0.01%':p<1&&p>.99995?'>99.99%':Number((100*p).toFixed(2))+'%';
  const picture=(group,key)=>base+'media/'+group+'/'+key.toLowerCase()+'.webp';
  function tag(name,text,classes){
    const el=document.createElement(name);
    if(text!=null)el.textContent=text;
    if(classes)el.className=classes;
    return el;
  }
  const box=c=>tag('div',null,c);
  const label=t=>tag('span',t,'eyebrow');
  function image(dir,key){
    const img=tag('img');
    img.src=picture(dir,key);
    img.alt='';
    return img;
  }
  function atlas(d,id,text){
    const a=tag('a',text+' ↗');
    a.href=base+'atlas/index.html#map?district='+d+(id?'&pin='+id:'');
    return a;
  }
  function article(head,copy){
    const el=box('rule');
    el.append(label(head),tag('p',copy));
    return el;
  }
  function activate(button,yes){button.setAttribute('aria-pressed',String(yes));}
  function choose(select,table){
    for(const [key,name] of Object.entries(table))$(select).add(new Option(name,key));
  }
  const mobile=()=>matchMedia('(max-width:760px)').matches;
  function focusResult(id){
    const el=$(id);
    el.focus({preventScroll:true});
    if(mobile())el.scrollIntoView({block:'start'});
  }
  let current='F1',species=10,pilot=false;
  function remember(which){
    const link=which==='lab'?'odds':which==='hunts'?'book':(pilot?'pilot-':'')+current;
    if(location.hash!=='#'+link)history.replaceState(null,'','#'+link);
  }
  function page(which){
    for(const tab of all('nav button'))activate(tab,tab.dataset.page===which);
    for(const section of all('main>section'))section.hidden=section.id!==which;
    if(which==='lab')calculate();
    else if(which==='briefs')filter();
    else pickForm(species);
    remember(which);
  }
  for(const tab of all('nav button'))tab.onclick=()=>page(tab.dataset.page);
  function pickJob(id){
    const j=jobs.find(row=>row.id===id);
    const el=$('#brief');
    el.replaceChildren();
    for(const b of all('#jobs button'))activate(b,b.dataset.key===id);
    if(!j){
      el.append(label('No match'),tag('h2','Try a wider search'),tag('p','Clear a filter, or search by room or creature.'));
      return;
    }
    current=id;
    remember('briefs');
    const gate=gates[j.gate];
    const intro=box('introRow');
    intro.append(label(j.familyInfo.title+'  /  '+j.id),tag('span',(j.trade?'+':'')+j.pay+' CR','price'));
    const ribbon=box('ribbon');
    ribbon.append(tag('strong',j.giver,'by '+j.trader),tag('span',j.scope),tag('span',labels[j.proof]));
    el.append(intro,tag('h2',j.name),ribbon,tag('p',j.why,'reason'),tag('p',j.task,'goal'));
    if(j.trade){
      const range=(j.trade.low+j.pay)+'–'+(j.trade.high+j.pay);
      el.append(article('Sample payment','Each hand-in pays the best current trader offer. Finish the tray for another '+j.pay+' CR. At opening prices the total is '+range+' CR.'));
    }
    const route=box('route');
    route.append(label(j.stops.length?'Site references  /  open atlas':'Free route'));
    const links=box('links');
    for(const s of j.stops)links.append(atlas(s.d,s.id,s.d+' '+(s.addr||'')+'  '+s.name));
    if(!j.stops.length)for(const d of Object.keys(districts))links.append(atlas(d,'',districts[d].name));
    route.append(links);
    const split=box('split');
    split.append(article('Player choice',j.familyInfo.decision),article('What carries over',j.retry));
    const foot=box('note');
    foot.append(label('Proposed unlock'),atlas(gate.id[0],gate.id,gate.trader+'  /  '+j.gate+'  '+gate.name));
    if(j.after){
      const prev=tag('a',j.after.giver+'  /  '+j.after.id+'  '+j.after.name+' ↗');
      prev.href='#'+j.after.id;foot.append(label('and'),prev);
    }
    el.append(route,split,foot,tag('p',notes[j.familyInfo.work],'muted'));
  }
  function filter(){
    const term=$('#query').value.toLowerCase().trim(),d=$('#district').value;
    const rows=jobs.filter(j=>(!pilot||j.test)&&(!term||j.search.includes(term))
      &&(!$('#trader').value||$('#trader').value===j.trader)
      &&(!$('#family').value||$('#family').value===j.family)
      &&(!$('#proof').value||$('#proof').value===j.proof)
      &&(!d||(d==='both'?j.maps.length===2:!j.maps.length||j.maps.includes(d))));
    if(pilot)rows.sort((a,b)=>shortlist.indexOf(a.id)-shortlist.indexOf(b.id));
    const rail=$('#jobs');
    rail.replaceChildren();
    for(const j of rows){
      const b=tag('button',null,'row');
      b.dataset.key=j.id;
      const name=box('column');
      name.append(tag('strong',j.name),tag('span',j.familyInfo.title+' / '+j.giver));
      b.append(tag('span',j.id,'by '+j.trader),name,tag('small',(j.trade?'+':'')+j.pay+' CR'));
      b.onclick=()=>{pickJob(j.id);focusResult('#brief');};
      rail.append(b);
    }
    $('#matches').textContent=rows.length+' of '+jobs.length+' briefs';
    activate($('#first'),pilot);
    pickJob(rows.some(j=>j.id===current)?current:rows[0]?.id);
    const active=rail.querySelector('[aria-pressed=true]');
    rail.scrollTop=active?Math.max(0,active.offsetTop-active.offsetHeight):0;
  }
  choose('#trader',traders);
  choose('#family',Object.fromEntries(families.map(f=>[f.code,f.title])));
  choose('#proof',labels);
  $('#filters').onsubmit=e=>e.preventDefault();
  $('#filters').oninput=filter;
  $('#filters').onreset=e=>{
    e.preventDefault();
    pilot=false;current='F1';
    for(const input of all('#filters input,#filters select'))input.value='';
    filter();
  };
  $('#first').onclick=()=>{pilot=!pilot;filter();};
  const leads=[
    'Match the jaw gouges on a shutter. A new charge and a scar left by an earlier fight both count.',
    'Recover an intact dart from cover or log venom on a casualty. Keep the safer option open.',
    'Compare the crown’s charge to a fresh strike mark. Intervening cover makes a clean recording possible.',
    'Tag the edge of a bile pool while it is live. A scan from outside the burn is enough.',
    'Record the pressure sequence. Offer separate recognition for killing or quieting the Choir. Only a lethal outcome fills the kill column.',
    'Finish a qualifying call and listen for the second sound. Credit the recording even when there is no space for an arrival.',
    'Make two noises from different sides of a room and record the pressure front from behind cover.',
    'Record the first call and watch which way the nearby Hollows turn. If none answer, keep the call itself.',
    'Open a bag in earshot. Back out through a different door and note where the porter stops.',
    'Log both shocks. Keep a single peak and finish the pair on a later encounter if needed.',
    'Move a Moth away from its lamp by lighting another source. Record the turn before it dives.',
    'Pass without a shot. A paid crossing and slipping past unnoticed are both valid.',
    'Light a decoy, then record where the exposure lands. Do not require anyone to stand inside it.',
    'Scan a hoof print at one end of a yard and a fresh strike at the other. Never require self-injury.'
  ];
  function pickForm(i){
    species=i;
    const f=forms[i],panel=$('#target'),head=box('portrait');
    for(const [n,b] of all('#forms button').entries())activate(b,n===i);
    const selected=$('#forms button[aria-pressed=true]');
    if(selected&&selected.offsetParent&&
       (selected.offsetTop<$('#forms').scrollTop||selected.offsetTop+selected.offsetHeight>$('#forms').scrollTop+$('#forms').clientHeight))
      $('#forms').scrollTop=Math.max(0,selected.offsetTop-selected.offsetHeight);
    const text=box('heading');
    text.append(label(i<4?'Hollow':i===4?'Ritual':i===5?'Telephone':'Roaming Horror'),tag('h2',f.name));
    head.append(text,image('heads',f.plate));
    panel.replaceChildren(head);
    const strip=box('salvage');
    for(const [n,k] of f.loot.entries()){
      const card=box('part');
      card.append(image('items',k.key),label((n===2?'Shared · ':'')+f.chance[n]+'%'),tag('h3',k.name),
        tag('strong',k.effect+' · '+k.seconds+'s'),tag('p',k.use));
      strip.append(card);
    }
    const stats=box('stats');
    for(const [name,value] of [['Either exclusive',f.unique],['Both together',f.both],['Nothing',f.empty]]) {
      const col=box('column');
      col.append(label(name),tag('strong',pct(value)));
      stats.append(col);
    }
    const p=tag('p','Opening presence  ·  Highcross '+f.pH.present+' / 1,024    ·    Blackpine '+f.pP.present+' / 1,024','muted');
    if(i===4)p.textContent='Choir eligibility only  ·  Highcross '+census.H.choirEligible+' / 1,024    ·    Blackpine '+census.P.choirEligible+' / 1,024';
    if(i===5)p.textContent='No opening spawns. A completed qualifying call and a safe arrival space are needed.';
    const link=tag('button','Test a sample request →','action');
    link.onclick=()=>{
      $('#species').value=String(i);page('lab');
      if(mobile())$('nav').scrollIntoView({block:'start'});
    };
    panel.append(strip,stats,article('Proposed field lead',leads[i]),p,link);
  }
  for(const f of forms){
    const b=tag('button',null,'row');
    const name=box('column');
    name.append(tag('strong',f.name),tag('span',f.loot[0].name+' / '+f.loot[1].name));
    b.append(image('heads',f.plate),name);
    b.onclick=()=>{pickForm(f.i);focusResult('#target');};
    $('#forms').append(b);
    $('#species').add(new Option(f.name,f.i));
  }
  function slider(id,unit='%'){
    const n=Number($(id).value);
    $(id+'Val').value=n+unit;
    return n;
  }
  function calculate(){
    const i=Number($('#species').value),f=forms[i],d=$('#area').value;
    const n=slider('#raids',''),needed=slider('#needed',''),kill=slider('#hunt')/100,escape=slider('#survive')/100;
    const ritual=i===4,call=i===5,conditional=ritual||call;
    const trigger=slider('#trigger')/100;
    $('#triggerRow').hidden=!conditional;
    const avail=ritual?census[d].choirEligible/census.runs:call?1:census[d].population[i].present/census.runs;
    const encounter=conditional?avail*trigger:avail;
    const unit=encounter*kill*escape;
    const panel=$('#probability');
    const intro=call?'Operator arrival is an assumption. Set a per-raid chance for a valid call and placement.':
      ritual?pct(avail)+' of sampled starts allowed the ritual. The trigger slider estimates how often an eligible raid produces the fight.':
      pct(avail)+' of the '+census.runs.toLocaleString('en-GB')+' sampled openings in '+districts[d].name+' included this type.';
    panel.replaceChildren(label('One target opportunity per raid'),tag('h2',f.name),tag('p',intro,'muted'),
      tag('h3','Chance of reaching '+needed+' in '+n+(n===1?' raid':' raids')));
    for(const [name,p,double] of [['Personal kills',encounter*kill],['Mixed parts brought home',unit*f.unique,unit*f.both],
      [f.loot[0].name+' brought home',unit*f.chance[0]/100],[f.loot[1].name+' brought home',unit*f.chance[1]/100]]){
      const v=chance(p,n,needed,double),row=box('curve'),bar=box('bar'),fill=box('fill');
      fill.style.width=(100*v)+'%';bar.append(fill);
      row.append(tag('span',name),tag('strong',pct(v)),bar);panel.append(row);
    }
    const one=unit*f.chance[1]/100;
    const med=median(one,needed),flex=median(unit*f.unique,needed,unit*f.both);
    const duration=m=>m.toLocaleString('en-GB')+(m===1?' raid':' raids');
    const estimate=med?'Requiring '+f.loot[1].name.toLowerCase()+' takes '+duration(med)+'. Accepting either species part takes '+duration(flex)+'. Mixed totals include duplicates and both parts from one body.':'With these assumptions, nobody can extract the requested item.';
    panel.append(article('Median time to fill the request',estimate),
      tag('p','Assumes independent raids and one personal kill attempt per raid. Multiple kills, looting another hunter’s body and mid-raid arrivals can change the result.','muted'));
  }
  $('#assumptions').oninput=calculate;
  $('#assumptions').onreset=e=>{
    e.preventDefault();
    for(const slider of all('#assumptions input'))slider.value=slider.defaultValue;
    $('#area').selectedIndex=0;
    $('#species').selectedIndex=10;
    calculate();
  };
  $('#assumptions').onsubmit=e=>e.preventDefault();
  function tolerance(){
    $('#riskLabel').textContent=risk(slider('#attempts',''))+'% rejection';
  }
  $('#attempts').oninput=tolerance;
  $('#species').options[10].defaultSelected=true;
  function openLink(){
    const link=location.hash.slice(1);
    if(link==='book')return page('hunts');
    if(link==='odds')return page('lab');
    pilot=link==='pilot'||link.startsWith('pilot-');
    current=link==='pilot'?shortlist[0]:link.replace(/^pilot-/,'')||'F1';
    for(const el of all('#filters input,#filters select'))el.value='';
    page('briefs');
  }
  tolerance();
  window.addEventListener('hashchange',openLink);
  openLink();
})();
