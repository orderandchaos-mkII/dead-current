(() => {
  'use strict';
  const get=id=>document.getElementById(id);
  const film=get('film'), start=get('start-film'), save=get('save-film'), message=get('film-message');
  const formats=[...get('formats').querySelectorAll('button')];
  const chapters=[...get('chapters').querySelectorAll('button')];
  let movie=film.querySelector('video'), cut=-1, times=[];
  const press=(buttons,index)=>buttons.forEach((b,i)=>b.setAttribute('aria-pressed',String(i===index)));

  function markChapter(){
    if(!start.hidden)return;
    const index=times.findLastIndex(second=>movie.currentTime>=second);
    chapters.forEach((button,i)=>{
      if(i===index&&!movie.ended)button.setAttribute('aria-current','time');
      else button.removeAttribute('aria-current');
    });
  }
  function play(second){
    const player=movie;
    message.textContent='';
    if(player.currentTime!==second)player.currentTime=second;
    player.controls=true;
    const focusPlayer=start.contains(document.activeElement);
    start.hidden=true;
    if(focusPlayer)player.focus({preventScroll:true});
    player.play().catch(error=>{
      if(player!==movie||error.name==='AbortError')return;
      message.textContent='Playback unavailable. Try the video controls or download the MP4.';
    });
    // Chapter buttons stack beneath the film on smaller displays.
    const bounds=player.getBoundingClientRect();
    const top=get('top').getBoundingClientRect().bottom;
    if(bounds.top<top||bounds.bottom>innerHeight)player.scrollIntoView({block:'center'});
  }
  function choose(index){
    if(index===cut)return;
    const short=index===1;
    const filename='world-studio'+(short?'-short':'');
    const previous=movie;
    const captions=previous.textTracks[0]?.mode==='showing';
    if(cut!==-1||short){
      // A fresh track avoids painting the previous paused caption onto a new cut.
      previous.pause();
      previous.removeEventListener('timeupdate',markChapter);
      movie=previous.cloneNode(false);
      movie.src=filename+'.mp4';
      movie.poster=filename+'.webp';
      const track=previous.querySelector('track').cloneNode();
      track.src=filename+'.vtt';
      movie.append(track);
      previous.replaceWith(movie);
      movie.volume=previous.volume;
      movie.muted=previous.muted;
      movie.playbackRate=previous.playbackRate;
      previous.removeAttribute('src');
      previous.load();
      if(captions)movie.addEventListener('play',()=>{track.track.mode='showing';},{once:true});
    }
    // file: pages cannot request an adjacent text track in Chromium.
    if(location.protocol==='file:'){
      const text=get('cc-'+filename).textContent;
      movie.querySelector('track').src='data:text/vtt;charset=utf-8,'+encodeURIComponent(text);
    }
    movie.setAttribute('aria-label','World Studio, '+(short?'vertical short':'full film'));
    cut=index;
    movie.controls=false;
    film.classList.toggle('short',short);
    message.textContent='';
    start.hidden=false;
    start.querySelector('span span').textContent=short?'Play short':'Play film';
    save.href=filename+'.mp4';
    if(location.protocol!=='file:')save.download='Dead-Current-World-Studio'+(short?'-Vertical':'')+'.mp4';
    press(formats,index);
    times=chapters.map(b=>Number(b.dataset.start.split(',')[index]));
    chapters.forEach((b,i)=>{
      b.removeAttribute('aria-current');
      const time=b.querySelector('time');
      time.dateTime='PT'+times[i]+'S';
      time.textContent='00:'+String(Math.floor(times[i])).padStart(2,'0');
    });
    movie.addEventListener('timeupdate',markChapter);
    movie.addEventListener('ended',markChapter);
    movie.addEventListener('play',markChapter);
  }
  // On disk the movie already exists beside this page. Browsers can
  // navigate to it but ignore download attributes across opaque origins.
  if(location.protocol==='file:'){
    save.removeAttribute('download');
    save.target='_blank';
    save.rel='noopener';
    save.textContent='Open MP4 ↗';
  }
  start.onclick=()=>play(0);
  formats.forEach((b,i)=>b.onclick=()=>choose(i));
  chapters.forEach((b,i)=>b.onclick=()=>play(times[i]));
  get('formats').hidden=false;
  film.querySelector('.cue-sheet').hidden=false;
  choose(0);

  const studies=[
    [['roads','Roads','Roads meeting on undeveloped land beside the canal.'],
     ['buildings','Buildings','Terraced houses and shops on opposite sides of the road.']],
    [['roof','Roof on','A workshop with a sawtooth roof in the west yard.'],
     ['benches','Roof off','The same workshop with the roof lifted, showing workbenches by the wall.']],
    [['day','Day','The high street in daylight with a neon sign beside the shop entrance.'],
     ['night','Night','Pink and green light from the sign and door reflected across the wet road.']]
  ];
  const split=get('split'), reveal=get('reveal');
  const tabs=[...get('studies').querySelectorAll('button')];
  const labels=reveal.querySelectorAll('span');
  function move(){
    const value=split.valueAsNumber;
    split.closest('.wipe').style.setProperty('--split',value+'%');
    split.setAttribute('aria-valuetext',labels[0].textContent+' '+value+'%, '+labels[1].textContent+' '+(100-value)+'%');
    labels[0].hidden=value<22;
    labels[1].hidden=value>78;
  }
  function compare(index){
    const pair=studies[index];
    press(tabs,index);
    pair.forEach(([file,label,alt],side)=>{
      const image=get(side?'after':'before');
      image.src=file+'.webp';
      image.alt=alt;
      image.hidden=false;
      labels[side].textContent=label;
    });
    split.setAttribute('aria-label','Compare '+pair[0][1]+' and '+pair[1][1]);
    split.value=46;
    move();
  }
  split.addEventListener('input',move);
  tabs.forEach((b,i)=>b.onclick=()=>compare(i));
  get('studies').hidden=reveal.hidden=get('drag-help').hidden=false;
  compare(0);
})();
