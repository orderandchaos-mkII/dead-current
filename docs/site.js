(() => {
  'use strict';
  const data=window.DCData, archive=window.DCArchive;
  const $=selector=>document.querySelector(selector);
  const all=selector=>Array.from(document.querySelectorAll(selector));
  const num=n=>String(n).padStart(2,'0');
  const wrap=(index,n)=>(index+n)%n;
  const node=(tag,content,cls)=>{
    const el=document.createElement(tag);
    if (content!=null) el.textContent=content;
    if (cls) el.className=cls;
    return el;
  };
  function picture(path,alt='') {
    const img=new Image();
    img.alt=alt;
    img.src='media/'+path+'.webp';
    return img;
  }
  function control(label,run) {
    const button=node('button',label);
    button.type='button';
    button.addEventListener('click',run);
    return button;
  }
  function icon(name) {
    const ns='http://www.w3.org/2000/svg';
    const svg=document.createElementNS(ns,'svg'), use=document.createElementNS(ns,'use');
    use.setAttribute('href','#'+name);
    svg.setAttribute('aria-hidden','true');
    svg.append(use);
    return svg;
  }
  const press=(el,val)=>el.setAttribute('aria-pressed',String(val));
  function select(group,n) {
    all(group+' button').forEach((button,i)=>press(button,n===i));
  }
  function tabs(group,handler) {
    all(group+' button').forEach((button,i)=>button.addEventListener('click',()=>{
      select(group,i);
      handler(i);
    }));
  }
  function paging(key,fn) {
    all('[data-'+key+']').forEach(button=>{
      button.addEventListener('click',()=>fn(Number(button.dataset[key])));
    });
  }
  let timeout;
  function notice(text) {
    clearTimeout(timeout);
    $('#notice').textContent=text;
    timeout=setTimeout(()=>$('#notice').textContent='',5000);
  }

  document.addEventListener('keydown',e=>{
    if (!['ArrowLeft','ArrowRight'].includes(e.key)) return;
    const step=e.key==='ArrowLeft'?-1:1;
    if ($('#book').open) leaf(step);
    else if ($('#viewer').open) slide(step);
    else if (e.target.closest('.slides')) cover(step);
    else return;
    e.preventDefault();
  });
  const covers=[
    ['Blackpine Works','19:40','Scavenge the floodplain. Outrun the Horrors.','Get out before the second siren.'],
    ['Highcross','19:40','The phone is ringing across the street.','So is every other phone on the block.'],
    ['Kestrel','02:10','The lights are out. Your torch still works.','So does the one across the water.']
  ];
  let coverIndex=0;
  function cover(dir){
    const images=all('.cover');
    coverIndex=wrap(coverIndex+dir,covers.length);
    const next=images[coverIndex];
    if (!next.src) next.src=next.dataset.src;
    images.forEach(img=>img.classList.toggle('active',img===next));
    const [place,time,line1,line2]=covers[coverIndex];
    $('#location').textContent=place;
    $('#hour').textContent=time;
    $('#pitch-line').replaceChildren(line1,node('br'),line2);
    $('#cover-no').textContent=num(coverIndex+1);
    $('.meter i').style.transform='translateX('+coverIndex*100+'%)';
  }
  paging('cover',cover);
  // Manual cover changes. Rain stops offscreen, while reading overlays and for reduced motion.
  const rain=$('#weather'), reduced=matchMedia('(prefers-reduced-motion: reduce)');
  let visible=true, rainFrame=0, last=0;
  const ctx=rain.getContext('2d');
  const drops=Array.from({length:126},()=>[Math.random(),Math.random(),0.46+Math.random()*0.78]);
  function weather(t) {
    rainFrame=0;
    if (!ctx || !visible || document.hidden || reduced.matches || $('dialog[open]')) return;
    rainFrame=requestAnimationFrame(weather);
    if (t-last<40) return;
    const step=Math.min(0.1,(t-last)/1000);
    last=t;
    const ratio=Math.min(1,1280/Math.max(1,rain.clientWidth));
    const w=Math.round(rain.clientWidth*ratio), h=Math.round(rain.clientHeight*ratio);
    if (w!==rain.width || h!==rain.height) { rain.width=w; rain.height=h; }
    ctx.clearRect(0,0,w,h);
    ctx.beginPath();
    for (const d of drops) {
      d[0]=wrap(d[0]-step*.123*d[2],1);
      d[1]=wrap(d[1]+step*.76*d[2],1);
      const x=d[0]*w,y=d[1]*h,length=d[2]*18;
      ctx.moveTo(x,y);
      ctx.lineTo(x-length*.32,y+length);
    }
    ctx.strokeStyle='rgba(200,249,231,.37)';
    ctx.lineWidth=.72;
    ctx.stroke();
  }
  function wake() { rainFrame ||= requestAnimationFrame(weather); }
  if ('IntersectionObserver' in window) new IntersectionObserver(entries=>{
    visible=entries[0].isIntersecting;
    wake();
  }).observe(rain);
  reduced.addEventListener?.('change',wake);
  wake();

  function show(dialog) {
    dialog.showModal();
    document.documentElement.classList.add('lock');
  }
  all('dialog:not(#overdrive)').forEach(dialog=>{
    dialog.querySelector('[data-close]').onclick=()=>dialog.close();
    dialog.addEventListener('click',e=>{
      if (e.target!==dialog) return;
      const r=dialog.getBoundingClientRect();
      if(e.clientX<r.left || e.clientX>r.right || e.clientY<r.top || e.clientY>r.bottom) dialog.close();
    });
    dialog.addEventListener('close',()=>{
      document.documentElement.classList.toggle('lock',!!$('dialog[open]'));
      wake();
    });
  });

  const music=$('#music'), sample=$('#sample'), weatherPlayer=$('#weather-player');
  const filmDialogs=[$('#trailer'),weatherPlayer];
  let soundtrack=false, track=null, traceFrame=0;
  music.volume=.34;
  sample.volume=.73;
  function setSound(on) {
    soundtrack=on;
    press($('#sound'),on);
    const label=on?'Mute soundtrack':'Play the soundtrack';
    $('#sound').setAttribute('aria-label',label);
    $('#sound').title=label;
    $('.sound-label').textContent=on?'Sound on':'Sound off';
    syncSound();
  }
  function syncSound() {
    if (!soundtrack || track || filmDialogs.some(dialog=>dialog.open) || $('#overdrive[open]') || document.hidden) { music.pause(); return; }
    music.play().catch(e=>{
      if (e.name==='AbortError') return;
      setSound(false);
      notice('Soundtrack unavailable. Check your browser audio settings.');
    });
  }
  function stopClip() {
    cancelAnimationFrame(traceFrame);
    sample.pause();
    if (track) {
      press(track,false);
      track.querySelectorAll('i').forEach(i=>i.classList.remove('played'));
    }
    track=null;
  }
  function progress() {
    if (!track) return;
    const bars=track.querySelectorAll('i');
    const cursor=Math.ceil((sample.currentTime/sample.duration||0)*bars.length);
    bars.forEach((bar,i)=>bar.classList.toggle('played',i<cursor));
    traceFrame=requestAnimationFrame(progress);
  }
  function listen(button,key,extension='.wav') {
    const repeat=button===track;
    stopClip();
    if (repeat) { syncSound(); return; }
    track=button;
    press(track,true);
    syncSound();
    sample.src='media/audio/'+key+extension;
    sample.play().then(()=>{
      if (button===track) progress();
    }).catch(e=>{
      if(e.name==='AbortError' || button!==track) return;
      stopClip(); syncSound(); notice('This recording could not be played.');
    });
  }
  document.addEventListener('overdrive-toggle',e=>{
    if(e.detail)stopClip();
    else wake();
    syncSound();
  });
  sample.addEventListener('ended',()=>{stopClip(); syncSound();});
  $('#sound').onclick=()=>{ stopClip(); setSound(!soundtrack); };
  function playFilm(dialog){
    stopClip();
    show(dialog);
    syncSound();
    dialog.querySelector('video').play().catch(()=>{ /* Native controls remain available. */ });
  }
  all('[data-trailer]').forEach(button=>button.onclick=()=>playFilm($('#trailer')));
  all('#weather-films a').forEach(link=>link.onclick=e=>{
    if(e.button || e.metaKey || e.ctrlKey || e.shiftKey || e.altKey)return;
    e.preventDefault();
    const video=weatherPlayer.querySelector('video');
    const captions=node('track');
    captions.kind='captions';
    captions.srclang='en';
    captions.label='English';
    captions.src=link.dataset.captions;
    video.replaceChildren(captions);
    video.poster=link.querySelector('img').src;
    video.src=link.href;
    weatherPlayer.querySelector('[download]').href=link.href;
    $('#weather-title').textContent=link.querySelector('.lf-title').textContent;
    playFilm(weatherPlayer);
  });
  for(const dialog of filmDialogs)dialog.addEventListener('close',()=>{
    const video=dialog.querySelector('video');
    video.pause();
    if(dialog===weatherPlayer){
      video.removeAttribute('src');
      video.replaceChildren();
      video.load();
    }else video.currentTime=0;
    syncSound();
  });
  document.addEventListener('visibilitychange',()=>{
    if (document.hidden) {
      for(const dialog of filmDialogs)dialog.querySelector('video').pause();
      stopClip();
    }
    syncSound();
    wake();
  });

  const districtInfo=[
    ['H-feature3',$('#district-image').alt,'Highcross',$('#district-note').textContent,'avenue-night','highcross'],
    ['P-feature8','A pipe bridge crosses the yard below two furnace stacks in the pines','Blackpine Works',
      'Follow the timber road from the pine forest to the mill. Check the survey office over Dispatch Scales or slip past the army fence to reach Sight Assembly.','works-night','blackpine']
  ];
  const districtShot=tag=>'atlas/views/'+tag+'.webp';
  let activeDistrict=0,jobList=0;
  function showDistrict(i){
    activeDistrict=i;
    const [art,alt,title,description,briefing,raid]=districtInfo[i],district=art[0];
    const atlas='atlas/index.html#map?district='+district;
    $('#district-image').src=districtShot(art);
    $('#district-plan').src='atlas/tiles/'+district+'-plan.webp';
    $('#open-district').href=atlas;
    $('#plan-title').textContent=title+'  /  Street views';
    $('#raid-link').href='play/index.html?map='+raid;
    $('#watch-post').href=atlas+'&pin='+district+'N001';
    $('#district-image').alt=alt;
    $('#district-name').textContent=title;
    $('#district-note').textContent=description;
    $('#briefing').dataset.shot=briefing;
    const board=$('#contracts');
    const jobs=window.AtlasContracts[district].filter(job=>job.optional===Boolean(jobList));
    board.setAttribute('aria-label',title+(jobList?' optional':' story')+' contracts');
    $('#job-hint').textContent=jobList?'Earn extra CR, stock or tools. Every optional job can be skipped.':'Follow all three traders to open the final Relay entry.';
    board.replaceChildren(...jobs.map(job=>{
      const link=node('a');
      link.href=atlas+'&pin='+job.id;
      link.append(node('small',job.trader+' / '+job.address+' / '+job.pay+' CR'),node('strong',job.name),
        node('span',job.building+(job.level?' · upstairs':'')),icon('up-right'));
      return link;
    }));
  }
  tabs('#district-tabs',showDistrict);
  tabs('#job-tabs',i=>{jobList=i;showDistrict(activeDistrict);});
  showDistrict(0);

  let volume=[],page=0;
  function leaf(dir){
    page=wrap(page+dir,volume.length);
    const [slug,title,source,...paragraphs]=volume[page];
    $('#book-copy').replaceChildren(picture('heads/'+slug),node('div',source,'field-label'),
        node('h3',title),...paragraphs.map(line=>node('p',line)));
    $('#page-no').textContent=num(page+1)+' / '+num(volume.length);
    $('#book').scrollTop=0;
  }
  function openBook(title,chapters) {
    $('#book-title').textContent=title;
    volume=chapters;
    page=0;
    leaf(0);
    show($('#book'));
  }
  $('#read-log').onclick=()=>openBook('Relay log  /  Event timeline',data.records);
  $('#factions').onclick=()=>openBook('District 09  /  Faction histories',archive.factions);
  paging('leaf',leaf);

  const studio=window.DCFigure.turntable($('#model'));
  let current='', viewIndex=0, revision=0;
  const status=$('#model-status');
  async function view(i) {
    const generation=++revision;
    const slug=current, title=archive.files[slug][0];
    const canTurn=data.models.includes(slug);
    if (!canTurn && i===2) i=0;
    $('#toModel').hidden=!canTurn;
    select('#views',i);
    viewIndex=i;
    studio.hide();
    status.hidden=true;
    $('.model-buttons').hidden=true;
    const plate=$('#plate');
    plate.hidden=false;
    plate.classList.toggle('head',i===1);
    plate.src='media/'+(i===1?'heads':'figures')+'/'+slug+'.webp';
    plate.alt=title+(i===1?', portrait':', full-body illustration');
    if (i!==2) return;
    status.hidden=false;
    status.textContent='Loading model…';
    try {
      if (await studio.show(slug) && generation===revision) {
        plate.hidden=true;
        status.hidden=true;
        $('.model-buttons').hidden=false;
      }
    } catch {
      if (generation!==revision) return;
      select('#views',0);
      viewIndex=0;
      status.textContent='3D view unavailable. Showing the illustration.';
    }
  }
  function turntable(where,id) {
    if (id==='hollow') id='rasp';
    if (!Object.hasOwn(window.CastTable,id)) return;
    const link=node('a','Watch the turntable','text-link cast-link');
    link.href='atlas/index.html#turntables?id='+id;
    link.append(icon('up-right'));
    $(where).append(link);
  }
  function showPerson(group,index) {
    select('#roster',index);
    current=archive.groups[group][index];
    const [title,role,...story]=archive.files[current];
    const soon=data.coming.includes(current);
    $('#person').replaceChildren(node('span',(soon?'Coming soon  /  ':'')+role,soon?'tag soon':'tag'),
      node('h3',title),...story.map(p=>node('p',p)));
    if(track && !track.isConnected) {stopClip();syncSound();}
    const lines=data.say[current];
    if (lines) {
      const row=node('div',null,'say');
      lines.forEach(([cue,text],i)=>{
        const button=control('',()=>listen(button,current+'-'+i,'.mp3?v=2'));
        button.append(icon('play'),node('span',cue));
        button.title=text;
        button.setAttribute('aria-label',title+' / '+text);
        press(button,false);
        row.append(button);
      });
      $('#person').append(row,node('p','Press W at the safehouse to edit your character or R to choose a voice. Hold T to speak during a raid.','fine'));
    }
    turntable('#person',current);
    view(viewIndex);
  }
  function roster(group) {
    const buttons=archive.groups[group].map((slug,i)=>{
      const button=control('',()=>showPerson(group,i));
      button.title=archive.files[slug][0];
      button.append(picture('heads/'+slug,button.title));
      return button;
    });
    $('#roster').replaceChildren(...buttons);
    showPerson(group,0);
  }
  tabs('#groups',roster);
  tabs('#views',view);
  paging('turn',studio.turn);
  roster(0);

  const plates=data.reports.map(row=>row[7]);
  const encounters=plates.map((slug,i)=>i<4?'live'+i:data.reports[i][8]>=0?'live-'+slug:slug);
  function account(i) {
    const [subject,title,source,first,second,third,hint]=data.reports[i];
    $('#transcript').replaceChildren(node('span',source,'field-label'),node('h3',title),
      node('p',first),node('p',second),node('p',third),node('div',hint,'note'));
    const finds=node('div',null,'finds');
    const parts=data.items.filter(it=>data.harvest.parts[it.id]?.report===i);
    if(parts.length){
      finds.append(node('span','Possible salvage  /  May be empty','field-label'));
      for(const part of parts){
        const button=control('',()=>openCatalogue(part));
        const info=data.harvest.parts[part.id];
        button.append(picture('items/'+part.key.toLowerCase()),node('strong',part.name),
          node('small',info.effect+' · '+info.seconds+'s'),icon('arrow'));
        finds.append(button);
      }
    }else finds.append(node('span','Retreats underwater  /  No salvage','field-label'));
    $('#transcript').append(finds);
    turntable('#transcript',plates[i]);
    $('#drawing').dataset.shot='art'+i;
    $('#drawing img').src='media/figures/'+plates[i]+'.webp';
    $('#drawing img').alt=subject+' concept art';
    $('#drawing').setAttribute('aria-label','Enlarge '+subject+' concept art');
    $('#creature').dataset.shot=encounters[i];
    $('#creature img').src='media/stills/'+encounters[i]+'.webp';
    $('#creature img').alt=subject+' in the native build';
    $('#creature').setAttribute('aria-label','Enlarge '+subject);
    if (track) { stopClip(); syncSound(); }
    const calls=$('#calls');
    calls.replaceChildren();
    for(const label of ['Presence','Warning']){
      const key=((i===0?'rasp':plates[i])+'-'+label).toLowerCase();
      if (!data.peaks[key]) continue;
      const button=control('',()=>listen(button,key));
      button.setAttribute('aria-label',subject+' '+label.toLowerCase()+' recording');
      press(button,false);
      const wave=node('div',null,'trace');
      wave.setAttribute('aria-hidden','true');
      data.peaks[key].forEach(h=>{
        const bar=node('i');
        bar.style.height=h+'%';
        wave.append(bar);
      });
      button.append(icon('play'),node('span',label),wave);
      calls.append(button);
    }
  }
  data.reports.forEach(([name],i)=>{
    const button=node('button',name);
    const face=picture('heads/'+plates[i]);
    face.loading='lazy';
    button.prepend(face);
    $('#reports').append(button);
  });
  tabs('#reports',account);
  select('#reports',0);
  account(0);

  const gallery=[
    ['H-feature13','Highcross','Infirmary approach under the towers at sunset'],
    ['HN001','Flood Authority','Militia on watch in Highcross'],
    ['P-feature24','Transfer yard','Armoured vehicle on a rail wagon at Blackpine Works'],
    ['choir','The Choir','Seven pale masks rise over the raider'],
    ['H-feature27-night','Station blackout','The Central Line ticket barriers after dark'],
    ['fitted-stash','Gear and stash','Equipment, rig and backpack alongside a stash of illustrated items'],
    ['P-feature11','Melt shop','The steelworks furnace stands cold below a bridge crane'],
    ['undertide','The Undertide','The Undertide breaks through the road'],
    ['P-feature38','East Sluice','An extraction gate at the edge of the forest'],
    ['H-feature36','Market Hall','Green fruit stalls and a shuttered counter'],
    ['H-feature42','The pianist’s flat','A piano against the wall of a furnished flat'],
    ['P-feature46','Barracks One','Rows of bunks in a Blackpine dormitory'],
    ['H-feature18','Control Room','The illuminated entry to the station control room'],
    ['roster','Character editor','An uncovered face and clothing choices in the safehouse'],
    ['voice-wheel','Speak in a raid','An unmasked character selecting Challenge on the voice wheel'],
    ['horror-guide','Field guide','The Rasp field entry and illustration'],
    ['bench','Workbench','Device, fitted modules and performance readouts'],
    ['facilities','Facilities','Safehouse stations, craft orders and materials for a first batch of bandages'],
    ['triage','Field medicine','The condition of each limb and the injuries in need of treatment'],
    ['charging','Portal charging','Stay outside the red ring as the field forms'],
    ['portal','Portal open','At full charge a turquoise tunnel opens between the coils. Jump through to leave'],
    ['extracted','End of raid','The debrief after getting out alive']
  ];
  const shots=gallery.concat([
    ['street','Highcross','Highcross ticket concourse at dusk','H-feature27'],
    ...districtInfo.map(([art,alt,name,,id])=>[id,name+'  /  Blackout',name+' after dark',art+'-night']),
    ...encounters.map((slug,i)=>[slug,data.reports[i][0],data.reports[i][0]+' in the native build'])
      .filter(([slug])=>!gallery.some(row=>row[0]===slug)),
    ...plates.map((slug,i)=>['art'+i,data.reports[i][0]+'  /  Concept art',data.reports[i][0]+' illustration','figures/'+slug])
  ]);
  const shotURL=slug=>/^[HP](?:-|N\d)/.test(slug)?districtShot(slug):'media/stills/'+slug+'.webp';
  for(const [slug,title,alt] of gallery) {
    const frame=node('figure'), button=node('button',null,'enlarge'), img=node('img');
    img.alt=alt;
    img.src=shotURL(slug);
    button.dataset.shot=slug;
    button.setAttribute('aria-label','Enlarge '+title);
    img.loading='lazy';
    button.append(img,icon('expand'));
    frame.append(button,node('figcaption',title));
    $('#gallery').append(frame);
  }
  let shotIndex=0;
  function slide(dir) {
    shotIndex=wrap(shotIndex+dir,shots.length);
    const [slug,title,alt,art]=shots[shotIndex];
    $('#large-shot').src=art?.startsWith('figures/')?'media/'+art+'.webp':shotURL(art||slug);
    $('#large-shot').alt=alt;
    $('#shot-caption').textContent=title;
    $('#shot-no').textContent=num(shotIndex+1)+' / '+num(shots.length);
  }
  paging('slide',slide);
  all('[data-shot]').forEach(button=>button.onclick=()=>{
    shotIndex=shots.findIndex(([slug])=>slug===button.dataset.shot);
    slide(0);
    show($('#viewer'));
  });

  // Compose the same tight atlas rectangles in the same order as IconAtlas::stack.
  const {items,fits,sprites}=data;
  const sprite=(key,lazy=true)=>{
    const img=node('img');
    if(lazy)img.loading='lazy';
    img.alt='';
    img.src='media/items/'+key.toLowerCase().replaceAll('.','--')+'.webp';
    return img;
  };
  const frames=Array.from(new Set(fits.map(row=>row[0])));
  const slots=['Sight','Core','Muzzle','Chip','Side rail','Grip','Foregrip','Stock','Barrel','Mag mod','Coil','Ammo'];
  const issued=['Irons','Integral','Bare','None','Clear','Factory','Bare','None','Standard','Standard','Standard'];
  // The native rows start with a frame ID, all sockets and the current load.
  const ammo=data.partCount+1, fields=ammo+1;
  all('[data-count]').forEach(el=>el.textContent=items.length);
  let kit;
  const dial=$('#distance');
  function readTrace(){
    const row=data.traces[kit.at(-1)], value=Number(dial.value), tick=value/10;
    const power=row[2*tick]/10, drop=row[2*tick+1];
    const left=(100*power/kit[fields]).toFixed(0);
    $('#metres').textContent=value+' m';
    $('#reading').textContent=power.toFixed(1)+' power  /  '+drop+' cm drop';
    dial.setAttribute('aria-valuetext',value+' metres, '+left+' percent power remaining');
    $('#probe').setAttribute('d','M'+(32*tick)+' 0V54');
  }
  dial.oninput=readTrace;
  function drawKit() {
    const frame=kit[0], parts=kit.slice(1,ammo);
    const [charge,power,capacity,zoom,mass,range,units,trace]=kit.slice(ammo);
    const base=items[frame].key, glass=items[parts[3]]?.key==='Glass',lance=items[parts[8]]?.key==='Lance';
    const keys=[base+(parts[0]<0?'':'.body')];
    for(const socket of [7,8,10,2,5,6,9,1,0,3,4]){
      const mod=items[parts[socket]]?.key;
      if(mod && mod!=='Glass')
        keys.push(base+'.'+mod+(socket===0&&glass?'.Glass':socket===2&&lance?'.Lance':''));
    }
    const payload=['v1',frame,charge,...parts.map(id=>Math.max(0,id))];
    $('#build-3d').href='armoury/index.html#'+payload.join('.');
    const cuts=keys.map(k=>sprites[k]);
    const left=Math.min(...cuts.map(c=>c[0])), top=Math.min(...cuts.map(c=>c[1]));
    const width=Math.max(...cuts.map(c=>c[0]+c[2]))-left;
    const height=Math.max(...cuts.map(c=>c[1]+c[3]))-top;
    const stack=node('div');
    stack.style.aspectRatio=width+' / '+height;
    stack.style.width='min(85%, '+width*2.65+'px, '+(width/height*76)+'cqh)';
    keys.forEach((key,i)=>{
      const [x,y,w,h]=cuts[i], layer=sprite(key,false);
      layer.style.left=(x-left)*100/width+'%';
      layer.style.top=(y-top)*100/height+'%';
      layer.style.width=w*100/width+'%';
      layer.style.height=h*100/height+'%';
      layer.draggable=false;
      stack.append(layer);
    });
    $('#layers').replaceChildren(stack);
    $('#layers').setAttribute('aria-label',kit.slice(0,fields).filter(x=>x>=0).map(id=>items[id].name).join(', '));
    $('#retained').setAttribute('d',data.traces[trace].filter((_,i)=>i%2===0)
      .map((sample,i)=>(i?'L':'M')+(32*i)+' '+(4+88*(1-sample/(10*power))).toFixed(2)).join(' '));
    readTrace();
    $('#stats').replaceChildren(...[['Power',power],['Shots',units?capacity+' / '+units+' E':capacity],['Zoom',zoom?zoom+'×':'1×'],
      ['Loaded',mass.toFixed(2)+' kg'],['90% range',range+' m']].map(([label,value])=>{
      const field=node('div');
      field.append(node('span',label),String(value));
      return field;
    }));
  }
  function candidate(slot,id) {
    return fits.find(row=>row.slice(0,fields).every((part,i)=>part===(i===slot?id:kit[i])));
  }
  function reason(slot,id) {
    const option=items[id]?.key;
    if (option==='Glass' || (slot===1 && items[kit[4]]?.key==='Glass')) return 'Glass requires an optic. Remove Glass before clearing the optic slot.';
    if (option==='Echo' || (slot===2 && items[kit[4]]?.key==='Echo')) return 'Echo requires Flux. Remove Echo before changing the core.';
    return 'This combination is unavailable.';
  }
  function refresh(message) {
    drawKit();
    all('#sockets button').forEach(button=>{
      const i=+button.dataset.slot, id=+button.dataset.part;
      const ok=!!candidate(i,id);
      press(button,kit[i]===id);
      button.setAttribute('aria-disabled',String(!ok));
      button.title=ok?(items[id]?.description||'Restore factory fitting · '+slots[i-1]):reason(i,id);
    });
    $('#constraint').textContent=message;
  }
  function chooseFrame(i) {
    const rows=fits.filter(row=>row[0]===frames[i]);
    kit=rows.find(row=>row.slice(1,ammo).every(id=>id===-1));
    $('#sockets').replaceChildren();
    slots.forEach((label,index)=>{
      const slot=index+1;
      const charge=slot===ammo;
      const parts=items.filter(part=>(charge || part.slot===index) && rows.some(row=>row[slot]===part.id));
      if (!parts.length) return;
      const socket=node('div',null,'socket');
      socket.append(node('strong',label));
      const options=parts.map(part=>part.id);
      if (!charge) options.unshift(-1);
      for (const id of options) {
        const name=items[id]?.name||issued[index];
        const button=control(charge?name.replace(/^(Lumen|Vesper|Kite) /,''):name,()=>{
          const match=candidate(slot,id);
          if (!match) { $('#constraint').textContent=reason(slot,id); return; }
          kit=match;
          refresh(id<0 ? label+' restored to the factory fitting.' : charge ? items[id].description : items[id].name+'  /  '+items[id].description+(items[id].bench?' · Workbench':' · Field fit'));
        });
        button.dataset.part=id;
        button.dataset.slot=slot;
        button.setAttribute('aria-label',label+' · '+button.textContent);
        socket.append(button);
      }
      $('#sockets').append(socket);
    });
    refresh('The range mark shows where the shot keeps 90% of its power. Move the slider to test a different distance.');
  }
  frames.forEach(id=>{
    const frame=node('button');
    frame.append(sprite(items[id].key),items[id].name);
    $('#frames').append(frame);
  });
  tabs('#frames',chooseFrame);
  select('#frames',0);
  chooseFrame(0);
  $('#reset').onclick=()=>{dial.value=dial.defaultValue; chooseFrame(frames.indexOf(kit[0]));};

  const colours={PROVISIONS:'#ffd84e',MEDICAL:'#38ffb8',TECH:'#47ceff',SALVAGE:'#abb9c5',
    CONTRACTS:'#ff53bd',LIGHTING:'#b8ff59',ARMOUR:'#b18fff',PACKS:'#ff9144',
    'WEAPONS + AMMO':'#ff4e56',SPECIMENS:'#c4f52e',PAPERS:'#fac79e',KEYS:'#edff89'};
  const groups=Array.from(new Set(items.map(item=>item.group)));
  groups.forEach(g=>$('#category').append(new Option(g,g)));
  const jobsByCode=new Map(Object.values(window.AtlasContracts).flat().map(job=>[job.code,job]));
  const districtName=pin=>pin[0]==='H'?'Highcross':'Blackpine Works';
  function mapLink(label,pin){
    const link=node('a',label+' ↗');
    link.href='atlas/index.html#map?district='+pin[0]+'&pin='+pin;
    return link;
  }
  function productionNotes(detail,item){
    const material=data.materials[item.id],key=data.keys[item.id];
    function modelLink(){
      const link=node('a','Inspect in 3D ↗');
      link.href='atlas/index.html#topology?id=stash-'+item.key.toLowerCase();
      return link;
    }
    if(key){
      const cross=key.search[0]!==key.lock[0],links=node('div',null,'cash-links');
      detail.append(node('p','Search '+key.area+' in '+districtName(key.search)+'. Up to one copy spawns per raid. '+
        (cross?'Extract with it, then pack it for the next district.':'Both doors open with the same key.')));
      links.append(mapLink('Search area',key.search),mapLink('Locked room · '+key.door,key.lock),modelLink());
      detail.append(links);
      return;
    }
    if(material){
      const panel=node('div',null,'ingest'),loan=jobsByCode.get(material.loan);
      panel.append(node('div','Facilities  /  '+(loan?'Reusable tool':'Material'),'tag'),node('p',material.source));
      const links=node('div',null,'cash-links');
      if(loan)links.append(mapLink('Tool loan · '+loan.name,loan.id));
      links.append(modelLink());
      panel.append(links);
      const used=new Set(data.production.filter(q=>q.tools.includes(item.id)||q.input.some(([id])=>id===item.id))
        .map(q=>q.station));
      if(used.size)panel.append(node('p','Used at '+[...used].join(', ')));
      detail.append(panel);
    }
    for(const q of data.production.filter(q=>q.item===item.id)){
      const panel=node('div',null,'ingest'),job=jobsByCode.get(q.job);
      const charge=q.power?q.power+' charge':'No power';
      const output=q.restore?'Repair +'+q.restore+'% up to '+q.ceiling+'%':'Make '+q.count;
      panel.append(node('div',q.station+'  /  '+(q.level?'T'+q.level:'Hand assembly'),'tag'),
        node('p',output+' · '+q.minutes+' min · '+charge),
        node('p',q.input.map(([id,n,found])=>n+' × '+(id<0?'common Hollow organ':items[id].name)+
          (found?' ('+found+' extracted)':'')).join(' + ')));
      if(q.tools.length)panel.append(node('p','Tools · '+q.tools.map(id=>items[id].name).join(', ')));
      if(job){
        const links=node('div',null,'cash-links');
        links.append(mapLink('Requires '+job.name,job.id));panel.append(links);
      }
      detail.append(panel);
    }
  }
  function details(item,index) {
    select('#items',index);
    const detail=$('#detail');
    if(!item){detail.replaceChildren();return;}
    const weight=item.kg>0 && item.kg<0.01 ? item.kg*1000+' g' : item.kg+' kg';
    const info=item.key==='Credits'
      ? 'Search tills, cash boxes and fallen militia or raiders. Extract with your stacks to stash them. Traders spend CR directly from your stash.'
      : item.description+(item.bench?' · Safehouse workbench':item.slot>=0?' · Field fit':'');
    detail.replaceChildren(sprite(item.key),node('div',item.group,'tag'),node('h3',item.name),
      node('p',info),node('div',item.width+' × '+item.height+'   /   '+weight+'   /   Stack '+item.stack,'micro'));
    const dose=data.harvest.parts[item.id];
    if(dose){
      const {start,floor,delay,interval}=data.harvest;
      const use=node('div',null,'ingest');
      const origin=data.reports[dose.report]?.[0]||'Shared salvage or hidden cache';
      use.append(node('div',origin+'  /  '+dose.effect+'  ·  '+dose.seconds+'s','tag'),
        node('p',dose.use+'.'),
        node('p','Eat in raid. Rejection costs the part and cancels its effect. Risk drops one point every '+interval+' attempts, from '+start+'% to '+floor+'%.'),
        node('p','Kept doses draw Horrors by scent after about '+delay+' seconds. The trace can last into later raids.'));
      detail.append(use);
    }
    for(const source of [item.shop,item.recipe])if(source){
      const extra=node('div',null,'cash-links');
      const label=source.vendor?source.vendor+' · Level '+source.level:source.tool;
      const job=jobsByCode.get(source.job);
      if(job) {
        const link=node('a',label+' / '+job.name+' ↗');
        link.href='atlas/index.html#map?district='+job.id[0]+'&pin='+job.id;
        extra.append(link);
      }else extra.append(node('span',label,'micro'));
      detail.append(extra);
      if(source.tool)detail.append(node('p',source.units+' × '+source.first+' + 1 × '+source.second+' → '+source.count+' × '+item.name));
    }
    productionNotes(detail,item);
    if(item.key==='Credits'){
      const links=node('div',null,'cash-links');
      for(const [key,name] of [['H','Highcross'],['P','Blackpine Works']]){
        const link=node('a',name+' ↗');
        link.href='atlas/index.html#map?district='+key+'&cash=1';
        link.setAttribute('aria-label','Find cash in '+name);
        links.append(link);
      }
      detail.append(links);
    }
    detail.scrollTop=0;
  }
  function specimenTerms(it) {
    const dose=data.harvest.parts[it.id];
    return dose?[data.reports[dose.report]?.[0],dose.effect,dose.use]:[];
  }
  function catalogue(selected) {
    const group=$('#category').value, term=$('#query').value.trim().toLowerCase();
    const cash=/^(cr|cash|tills?|cash box(?:es)?)$/.test(term);
    const results=items.filter(it=>(!group || group===it.group) &&
       (cash ? it.key==='Credits' : [it.group,it.description,it.name,...specimenTerms(it),it.shop?.vendor,it.recipe?.tool,
         data.keys[it.id]?.area,data.materials[it.id]?.source,...data.production.filter(q=>q.item===it.id).map(q=>q.station),
         jobsByCode.get(it.shop?.job)?.name,jobsByCode.get(it.recipe?.job)?.name].join(' ').toLowerCase().includes(term)));
    if(group==='SPECIMENS'){
      const rank=it=>{const n=data.harvest.parts[it.id].report;return n<0?Infinity:n;};
      results.sort((a,b)=>rank(a)-rank(b));
    }
    // A weapon's full name should open its own card before compatible parts.
    if(term)results.sort((a,b)=>Number(b.name.toLowerCase()===term)-Number(a.name.toLowerCase()===term));
    const cards=results.map((item,i)=>{
      const button=control('',()=>details(item,i));
      button.style.setProperty('--colour',colours[item.group]);
      button.append(sprite(item.key),item.name);
      return button;
    });
    $('#items').replaceChildren(...cards);
    $('#items').scrollTop=0;
    if(!cards.length) $('#items').append(node('p','No matches. Try another item or category.'));
    const index=Math.max(0,results.indexOf(selected));
    details(results[index],index);
  }
  function openCatalogue(part) {
    $('#query').value=part?data.reports[data.harvest.parts[part.id].report][0]:'';
    $('#category').value=part?'SPECIMENS':'';
    catalogue(part);
    show($('#loot'));
    const target=part?$('#items button[aria-pressed="true"]'):$('#query');
    target.focus({preventScroll:true});
  }
  $('#open-loot').onclick=()=>openCatalogue();
  $('#query').oninput=$('#category').onchange=()=>catalogue();
})();
