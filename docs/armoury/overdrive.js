(() => {
  'use strict';
  // Film data from tools/reel/overdrive/web.py
  const cuts=[
    {"file": "overdrive", "duration": 40, "start": 8.0, "hold": 3.2, "closing": 35.2, "captions": "WEBVTT\n\n00:00:00.000 --> 00:00:04.000 line:90%\n[Synth hum. A sight clicks onto a Lumen.]\n\n00:00:04.000 --> 00:00:08.000 line:90%\n[The clicks accelerate. Ten parts lock in.]\n\n00:00:08.000 --> 00:00:11.200 line:90%\n[Lumen fires]  High Beam\n\n00:00:11.200 --> 00:00:14.400 line:90%\n[Kite fires]  Loose Change\n\n00:00:14.400 --> 00:00:17.600 line:90%\n[Shrike fires]  Hot Wire\n\n00:00:17.600 --> 00:00:20.800 line:90%\n[Keel fires]  Dead Air\n\n00:00:20.800 --> 00:00:24.000 line:90%\n[Breaker fires]  Door Prize\n\n00:00:24.000 --> 00:00:27.200 line:90%\n[Vesper fires]  Night Shift\n\n00:00:27.200 --> 00:00:30.400 line:90%\n[Morrow fires]  Last Call\n\n00:00:30.400 --> 00:00:33.600 line:90%\n[Toll fires]  Double Take\n\n00:00:33.600 --> 00:00:35.200 line:90%\n[Drum fill]  Eight frames. Over three million loadouts.\n\n00:00:35.200 --> 00:00:40.000 line:90%\n[Synth chord fades]  Dead Current\nPlay in your browser\n"},
    {"file": "overdrive-short", "duration": 24, "start": 4.0, "hold": 2.0, "closing": 20.0, "captions": "WEBVTT\n\n00:00:00.000 --> 00:00:02.000 line:90%\n[Synth hum. A sight clicks onto a Lumen.]\n\n00:00:02.000 --> 00:00:04.000 line:90%\n[The clicks accelerate. Ten parts lock in.]\n\n00:00:04.000 --> 00:00:06.000 line:90%\n[Lumen fires]  High Beam\n\n00:00:06.000 --> 00:00:08.000 line:90%\n[Kite fires]  Loose Change\n\n00:00:08.000 --> 00:00:10.000 line:90%\n[Shrike fires]  Hot Wire\n\n00:00:10.000 --> 00:00:12.000 line:90%\n[Keel fires]  Dead Air\n\n00:00:12.000 --> 00:00:14.000 line:90%\n[Breaker fires]  Door Prize\n\n00:00:14.000 --> 00:00:16.000 line:90%\n[Vesper fires]  Night Shift\n\n00:00:16.000 --> 00:00:18.000 line:90%\n[Morrow fires]  Last Call\n\n00:00:18.000 --> 00:00:20.000 line:90%\n[Toll fires]  Double Take\n\n00:00:20.000 --> 00:00:24.000 line:90%\n[Synth chord fades]  Dead Current\nPlay in your browser\n"}
  ];
  const builds=[
    {"frame": "Lumen", "title": "High Beam", "hash": "#v1.39.50.14.15.18.84.86.88.90.91.93.104.0?name=High%20Beam"},
    {"frame": "Kite", "title": "Loose Change", "hash": "#v1.41.101.78.0.17.84.86.88.0.0.0.106.0?name=Loose%20Change"},
    {"frame": "Shrike", "title": "Hot Wire", "hash": "#v1.72.100.78.16.18.19.86.87.89.92.94.105.0?name=Hot%20Wire"},
    {"frame": "Keel", "title": "Dead Air", "hash": "#v1.71.53.79.80.83.84.27.87.90.91.93.104.0?name=Dead%20Air"},
    {"frame": "Breaker", "title": "Door Prize", "hash": "#v1.74.102.13.0.82.84.27.88.90.91.93.0.0?name=Door%20Prize"},
    {"frame": "Vesper", "title": "Night Shift", "hash": "#v1.40.54.13.81.18.85.86.87.89.92.94.105.0?name=Night%20Shift"},
    {"frame": "Morrow", "title": "Last Call", "hash": "#v1.73.55.78.0.18.85.27.87.0.0.0.106.0?name=Last%20Call"},
    {"frame": "Toll", "title": "Double Take", "hash": "#v1.75.77.78.0.18.84.86.88.89.92.94.0.0?name=Double%20Take"}
  ];
  // End film data

  if(!window.HTMLDialogElement?.prototype.showModal)return;
  // Both collections use one player so a new film never plays over the last one.
  const films=window.weaponFilms||[];
  const featured=films.filter(cut=>!cut.site);
  const clips=films.filter(cut=>cut.site);
  const base=new URL('.',document.currentScript.src);
  const asset=path=>new URL(path,base).href;
  const inArmoury=!!document.getElementById('bench-tabs');
  const dialog=document.createElement('dialog');
  dialog.id='overdrive';
  dialog.setAttribute('aria-labelledby','od-title');
  dialog.innerHTML=`
    <div class="od-bar">
      <h2 id="od-title">Overdrive</h2>
      <div class="od-cuts" role="group" aria-label="Film format"></div>
      <button class="od-close" aria-label="Close film" autofocus>
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 5l14 14M19 5 5 19"/></svg>
      </button>
    </div>
    <div class="od-body">
      <div class="od-screen">
        <div class="od-player"></div>
        <div class="od-info">
          <button class="od-cc" aria-label="English captions" title="English captions" aria-pressed="false">CC</button>
          <span class="od-flashes">Flashing lights</span>
          <a class="od-demo" hidden title="Play the solo demo with a keyboard and mouse">Play demo ↗</a>
          <a class="od-save" download>Download MP4 ↓</a>
        </div>
        <p role="status"></p>
      </div>
      <div class="od-lineup">
        <h3>Open in the Armoury</h3>
        <div class="od-builds"></div>
      </div>
    </div>`;
  const find=s=>dialog.querySelector(s);
  const holder=find('.od-player'), cc=find('.od-cc'), save=find('.od-save'), message=find('[role=status]');
  const demo=find('.od-demo'), flashes=find('.od-flashes');
  demo.href=asset('../play/index.html');
  let movie, selected, current;
  const press=(button,on)=>button.setAttribute('aria-pressed',String(on));
  function notify(){
    document.dispatchEvent(new CustomEvent('overdrive-toggle',{detail:dialog.open}));
  }
  function mark(){
    if(!movie)return;
    const closing=Number.isFinite(selected.closing)&&movie.currentTime>=selected.closing;
    if(flashes.hidden!==closing){
      demo.hidden=!closing;
      flashes.hidden=closing;
    }
    if(!cuts.includes(selected))return;
    const elapsed=movie.currentTime-selected.start;
    // Compare in milliseconds so exact frame boundaries survive floating point subtraction.
    const link=links[Math.floor(Math.round(elapsed*1000)/(selected.hold*1000))];
    if(current===link)return;
    current?.removeAttribute('aria-current');
    current=link;
    current?.setAttribute('aria-current','time');
  }
  function release(){
    if(!movie)return;
    movie.pause();
    movie.removeEventListener('timeupdate',mark);
    movie.remove();
    movie.removeAttribute('src');
    movie.load();
    movie=null;
    current?.removeAttribute('aria-current');
    current=null;
  }
  function choose(cut){
    dialog.scrollTop=0;
    if(movie && cut===selected){
      movie.currentTime=0;
      movie.play().catch(()=>{ /* Native controls remain available. */ });
      return;
    }
    const previous=movie;
    const captions=previous?.textTracks[0]?.mode==='showing';
    release();
    selected=cut;
    const combat=films.includes(cut);
    const vertical=cut===cuts[1]||!!cut.vertical;
    const title=cut.title||'Overdrive';
    find('#od-title').textContent=title;
    dialog.classList.toggle('od-vertical',vertical);
    buttons.forEach((b,i)=>press(b,cuts[i]===cut));
    filmButtons.forEach((b,i)=>press(b,featured[i]===cut));
    clipLinks.forEach((link,i)=>{
      if(clips[i]===cut)link.setAttribute('aria-current','true');
      else link.removeAttribute('aria-current');
    });
    message.textContent='';
    const video=movie=document.createElement('video');
    video.controls=true;
    video.playsInline=true;
    video.preload='none';
    video.setAttribute('aria-label',title+(cut.site?' · '+cut.site:'')+(combat?'':' · Weapon mods')+(vertical?' · Vertical':''));
    video.poster=asset(cut.file+'.webp');
    video.src=asset(cut.file+'.mp4');
    save.href=video.src;
    save.download='Dead-Current-'+title.replaceAll(' ','-')+(cut.site?'-Night':'')+(vertical?'-Vertical':'')+'.mp4';
    const track=document.createElement('track');
    track.kind='captions';
    track.srclang='en';
    track.label='English';
    // An offline copy cannot always load a sibling WebVTT file.
    track.src=location.protocol==='file:'?'data:text/vtt;charset=utf-8,'+encodeURIComponent(cut.captions):asset(cut.file+'.vtt');
    video.append(track);
    holder.append(video);
    if(previous){
      video.volume=previous.volume;
      video.muted=previous.muted;
      video.playbackRate=previous.playbackRate;
      track.track.mode=captions?'showing':'disabled';
    }
    const update=()=>{if(video===movie)press(cc,track.track.mode==='showing');};
    video.textTracks.addEventListener('change',update);
    update();
    mark();
    video.addEventListener('timeupdate',mark);
    track.addEventListener('cuechange',()=>{if(video===movie)mark();});
    video.play().catch(error=>{
      if(video!==movie||error.name==='AbortError')return;
      message.textContent='Press play in the video controls or download the MP4.';
    });
  }
  function cutButton(cut,label,seconds){
    const button=document.createElement('button');
    button.innerHTML=label+' <span>00:'+seconds+'</span>';
    button.onclick=()=>choose(cut);
    return button;
  }
  const buttons=cuts.map((cut,i)=>cutButton(cut,i?'Vertical':'Full film',cut.duration));
  const filmButtons=featured.map(cut=>cutButton(cut,cut.vertical?'Vertical':cut.title,cut.duration));
  const clipLinks=clips.map(cut=>{
    const link=document.createElement('a');
    link.href=asset(cut.file+'.mp4');
    link.setAttribute('aria-label','Watch '+cut.title+' at '+cut.site);
    const img=document.createElement('img');
    img.alt='';
    img.dataset.src=asset(cut.file+'.webp');
    const text=document.createElement('span'),label=document.createElement('b');
    label.textContent=cut.title;
    text.append(label,cut.site);
    link.append(img,text);
    link.onclick=e=>{
      if(e.metaKey||e.ctrlKey||e.shiftKey||e.altKey)return;
      e.preventDefault();
      choose(cut);
    };
    return link;
  });
  const links=builds.map(({frame,title,hash})=>{
    const a=document.createElement('a');
    a.href=asset('index.html'+hash);
    a.setAttribute('aria-label',frame+' · '+title+' in the Armoury');
    const img=document.createElement('img');
    img.alt='';
    img.dataset.src=asset('../media/items/'+frame.toLowerCase()+'.webp');
    const label=document.createElement('span'), name=document.createElement('b');
    name.textContent=frame;
    label.append(name,title);
    a.append(img,label);
    return a;
  });
  for(const link of [demo,...links]){
    if(inArmoury){
      link.target='_blank';
      link.rel='noopener';
      link.setAttribute('aria-label',(link.getAttribute('aria-label')||'Play demo')+' (new tab)');
    }
    link.addEventListener('click',()=>movie?.pause());
  }
  cc.onclick=()=>{
    const track=movie.textTracks[0];
    track.mode=track.mode==='showing'?'disabled':'showing';
  };
  find('.od-close').onclick=()=>dialog.close();
  dialog.addEventListener('click',e=>{
    if(e.target!==dialog)return;
    const r=dialog.getBoundingClientRect();
    if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)dialog.close();
  });
  dialog.addEventListener('close',()=>{
    if(dialog.open)return;
    release();
    notify();
  });
  document.addEventListener('visibilitychange',()=>{if(document.hidden)movie?.pause();});
  window.addEventListener('pagehide',()=>movie?.pause());
  for(const link of document.querySelectorAll('[data-overdrive],[data-film]')){
    link.setAttribute('aria-haspopup','dialog');
    link.addEventListener('click',e=>{
      if(e.metaKey||e.ctrlKey||e.shiftKey||e.altKey)return;
      const combat=link.hasAttribute('data-film');
      const cut=combat?films.find(f=>f.file==='live-fire/'+link.dataset.film):cuts[0];
      if(!cut)return; // The anchor is also a direct MP4 fallback.
      e.preventDefault();
      if(!dialog.isConnected)document.body.append(dialog);
      dialog.classList.toggle('od-combat',combat);
      find('.od-cuts').replaceChildren(...(combat?filmButtons:buttons));
      find('.od-lineup h3').textContent=combat?'Night clips · 4.8 s':'Open in the Armoury';
      find('.od-builds').replaceChildren(...(combat?clipLinks:links));
      for(const img of dialog.querySelectorAll('img:not([src])')){
        img.src=img.dataset.src;
      }
      find('#od-title').textContent=cut.title||'Overdrive';
      find('.od-cuts').setAttribute('aria-label',combat?'Weapon films':'Film format');
      dialog.showModal();
      notify();
      choose(cut);
    });
  }
})();
