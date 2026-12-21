// Browser host for the same game simulation, menus, rendering and stereo mixer.
(() => {
  'use strict';
  const $=id=>document.getElementById(id);
  const stage=$('stage'), canvas=$('game'), controls=$('controls'), host=window.DeadCurrent;
  const start=$('start'), button=$('launch'), full=$('full'), hint=$('lock-hint');
  let api=null, running=false, audio=null, nextSound=0, gl=null, active=true;
  let page=0, lastFrame=0, due=0, dpr=0, loading=false, loadingLock=false, pendingHint=false;
  let storage=null;
  const buttons=new Set(), held=new Set();
  const code={Enter:40,Escape:41,Backspace:42,Tab:43,Space:44,Minus:45,Equal:46,BracketLeft:47,
    BracketRight:48,Backslash:49,Semicolon:51,Quote:52,Backquote:53,Comma:54,Period:55,Slash:56,
    CapsLock:57,F8:65,Home:74,PageUp:75,Delete:76,End:77,PageDown:78,ArrowRight:79,ArrowLeft:80,
    ArrowDown:81,ArrowUp:82,NumpadSubtract:86,NumpadAdd:87,NumpadEnter:88,ControlLeft:224,ShiftLeft:225,
    AltLeft:226,ControlRight:228,ShiftRight:229,AltRight:230};
  for(let i=0;i<26;i++) code['Key'+String.fromCharCode(65+i)]=4+i;
  for(let i=0;i<10;i++) {
    code['Digit'+i]=i===0?39:29+i;
    code['Numpad'+i]=i===0?98:88+i;
  }
  const mods=e=>(e.shiftKey?3:0)|(e.ctrlKey?192:0)|(e.altKey?768:0);
  const locked=()=>document.pointerLockElement===canvas;
  const status=text=>$('signal').textContent=text;
  const nextPaint=()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));

  function resize() {
    dpr=window.devicePixelRatio||1;
    const {width,height,cssW,cssH}=host.fit(stage.clientWidth,stage.clientHeight,dpr);
    canvas.style.width=cssW+'px';
    canvas.style.height=cssH+'px';
    if (width===canvas.width && height===canvas.height) return;
    canvas.width=width;
    canvas.height=height;
    if (running) api.dcResize(width,height);
    due=0;
  }
  if ('ResizeObserver' in window) new ResizeObserver(resize).observe(stage);
  window.addEventListener('resize',resize);
  window.visualViewport?.addEventListener('resize',resize);
  document.addEventListener('fullscreenchange',()=>{
    const title=document.fullscreenElement?'Leave fullscreen':'Enter fullscreen';
    full.title=title;
    full.setAttribute('aria-label',title);
    resize();
  });
  full.hidden=!document.fullscreenEnabled;
  full.onclick=async()=>{
    try {
      if (document.fullscreenElement) await document.exitFullscreen();
      else await $('player').requestFullscreen();
    } catch { status('Fullscreen unavailable'); }
    if (running) canvas.focus({preventScroll:true});
  };

  // A trip to the Atlas or Armoury mustn't unload an active raid. The
  // browser host already suspends the simulation on blur and visibility loss.
  const playLink=document.querySelector('.to-play');
  playLink.addEventListener('click',event=>{
    event.preventDefault();
    if(running)canvas.focus({preventScroll:true});
    else if(!loading)button.focus();
  });
  function protectSession(on){
    for(const link of document.querySelectorAll('.site-bar a:not(.to-play)')){
      if(on){
        link.target='_blank';
        link.rel='noopener';
        link.title='Opens in a new tab to keep your game running';
      }else{
        for(const attr of ['target','rel','title'])link.removeAttribute(attr);
      }
    }
  }

  // Reset only the stored solo profile, before a game instance is running.
  const reset=$('reset'), confirmReset=$('reset-dialog'), note=$('save-note');
  let pendingProfile=null;
  function readProfile() {
    try { return window.localStorage.getItem(host.profileKey); }
    catch { return null; }
  }
  function updateReset() {
    reset.hidden=running || loading || readProfile()===null;
  }
  reset.onclick=()=>{
    if (running || loading) return;
    pendingProfile=readProfile();
    if (pendingProfile===null) return updateReset();
    confirmReset.showModal();
  };
  $('cancel-reset').onclick=()=>confirmReset.close();
  $('confirm-reset').onclick=()=>{
    if (!confirmReset.open || running || loading || pendingProfile===null) return;
    try {
      if (window.localStorage.getItem(host.profileKey)!==pendingProfile)
        note.textContent='The save changed in another tab. Review it before resetting.';
      else {
        window.localStorage.removeItem(host.profileKey);
        note.textContent='Progress reset. Start the game with fresh gear.';
      }
    } catch { note.textContent='Unable to reset the save. Check browser storage permissions.'; }
    confirmReset.close();
    updateReset();
    if (reset.hidden) button.focus();
  };
  confirmReset.onclose=()=>{pendingProfile=null;};
  window.addEventListener('storage',e=>{
    if (e.key===host.profileKey || e.key===null) updateReset();
  });
  window.addEventListener('pageshow',updateReset);
  updateReset();

  // A local copy can use a separately generated, ignored offline archive.
  // Published pages fetch the same checked manifest with bounded concurrency.
  async function offline() {
    await new Promise((resolve,reject)=>{
      const script=document.createElement('script');
      script.src='../../build/web/offline.js';
      script.onload=resolve;
      script.onerror=()=>reject(Error('Open the game over HTTP, or build the local offline package first.'));
      document.head.append(script);
    });
    return window.DCOffline;
  }
  // Revalidate the small manifest on launch. Give each asset a cache key
  // tied to its content so a new build cannot pick up an older game binary.
  async function request(path,hash) {
    const url=hash ? path+'?v='+hash : path;
    const response=await fetch(url,{credentials:'same-origin',cache:hash?'default':'no-cache'});
    if (!response.ok) throw Error('Could not load '+path+' ('+response.status+').');
    return response;
  }
  async function download(){
    const local=location.protocol==='file:'?await offline():null;
    const manifest=local?.files || await (await request('manifest.json')).json();
    if (!Array.isArray(manifest) || manifest.length<2 || !manifest.every(f=>
      /^(dead-current\.wasm|data\/[a-z0-9][a-z0-9_.-]*)$/.test(f.path) && Number.isInteger(f.bytes) &&
      f.bytes>0 && f.bytes<=64000000 && /^[a-f0-9]{64}$/.test(f.sha256))) throw Error('Invalid game manifest.');
    const assets=new Map(), total=manifest.reduce((s,f)=>s+f.bytes,0);
    let loaded=0, cursor=0;
    function advance(size) {
      loaded+=size;
      $('progress').querySelector('progress').value=loaded/total;
      $('phase').textContent='Receiving  /  '+(loaded/1e6).toFixed(1)+' of '+(total/1e6).toFixed(1)+' MB';
    }
    async function worker() {
      while(cursor<manifest.length) {
        const {path,bytes,sha256}=manifest[cursor++];
        let data;
        if (local) {
          const raw=atob(local.content[path]);
          data=new Uint8Array(raw.length);
          for (let i=0;i<raw.length;++i) data[i]=raw.charCodeAt(i);
          advance(data.length);
        } else {
          const response=await request(path,sha256);
          if (response.body?.getReader) {
            const reader=response.body.getReader();
            data=new Uint8Array(bytes);
            let pos=0;
            while(true) {
              const {done,value}=await reader.read();
              if (done) break;
              if (pos+value.length>bytes) throw Error('Unexpected length for '+path);
              data.set(value,pos);
              pos+=value.length;
              advance(value.length);
            }
            if (pos!==bytes) throw Error('Incomplete download of '+path);
          } else {
            data=new Uint8Array(await response.arrayBuffer());
            advance(data.length);
          }
        }
        if (data.length!==bytes) throw Error('Incomplete download of '+path);
        if (window.crypto?.subtle) {
          const digest=new Uint8Array(await crypto.subtle.digest('SHA-256',data));
          const check=Array.from(digest,c=>c.toString(16).padStart(2,'0')).join('');
          if (check!==sha256) throw Error('Version mismatch for '+path+'. Reload the page.');
        }
        assets.set(path.replace(/^data\//,'assets/'),data);
      }
    }
    await Promise.all([worker(),worker(),worker()]);
    if (local) delete window.DCOffline;
    if (!assets.has('dead-current.wasm')) throw Error('Missing WebAssembly client.');
    return assets;
  }

  // Produce short chunks from the C++ mixer. The Web Audio buffer carries the
  // native 48 kHz rate even when the device itself runs at another rate.
  function audioStart() {
    if (!audio) {
      const Context=window.AudioContext||window.webkitAudioContext;
      if (Context) try { audio=new Context({latencyHint:'interactive'}); } catch { return; }
    }
    audio?.resume().catch(()=>{status('Click to enable audio');});
  }
  function scheduleAudio() {
    if (!running || !active || audio?.state!=='running') return;
    const frames=2048;
    const now=audio.currentTime;
    if (nextSound<now) nextSound=now+.006;
    while (nextSound<now+.089) {
      const ptr=api.dcMix(frames);
      if (!ptr) break;
      const samples=new Float32Array(api.memory.buffer,ptr,frames*2);
      const buffer=audio.createBuffer(2,frames,48000);
      const l=buffer.getChannelData(0),r=buffer.getChannelData(1);
      for(let i=0;i<frames;i++) { l[i]=samples[2*i]; r[i]=samples[2*i+1]; }
      const node=audio.createBufferSource();
      node.buffer=buffer;
      node.connect(audio.destination);
      node.start(nextSound);
      nextSound+=frames/48000;
    }
  }

  function showHint() {
    hint.hidden=!(running && active && page===1 && !locked() && !controls.open && !loadingLock);
    hint.textContent=pendingHint?'Mouse capture unavailable. Move the mouse over the game or look with the arrow keys.':
      'Click the view to capture the mouse. Press Esc to release it.';
  }
  function unlock() {
    if (locked()) document.exitPointerLock();
  }
  function lockUnavailable() {
    loadingLock=false;
    pendingHint=true;
    showHint();
  }
  function capture() {
    if (locked() || loadingLock || page!==1 || !running || !active || controls.open) return;
    if (!canvas.requestPointerLock) return lockUnavailable();
    loadingLock=true;
    showHint();
    try { canvas.requestPointerLock()?.catch(lockUnavailable); }
    catch { lockUnavailable(); }
  }
  document.addEventListener('pointerlockerror',lockUnavailable);
  document.addEventListener('pointerlockchange',()=>{
    loadingLock=false;
    canvas.classList.toggle('locked',locked());
    if (locked() && (!running || !active || page!==1)) unlock();
    else if (!locked() && running && active && page===1) {
      // Escape can be consumed entirely by the browser. Open native Help once.
      api.dcFocus(0);
      api.dcFocus(1);
      buttons.clear();
      held.clear();
      syncPage(false);
    }
    showHint();
  });
  function syncPage(gesture) {
    const next=api.dcPage();
    if (next===page) return;
    page=next;
    if(page<0) {
      end(storage?'Session closed. Your safehouse progress was saved locally.':'Session closed. Browser storage was unavailable.');
      return;
    }
    if(page!==1) {
      unlock();
      pendingHint=false;
    } else if(gesture) capture();
    showHint();
  }
  function focus(on) {
    active=on&&!document.hidden&&!controls.open;
    if (!running) return;
    api.dcFocus(active?1:0);
    if(!active) {
      buttons.clear();
      held.clear();
      syncPage(false);
      unlock();
      audio?.suspend().catch(()=>{});
    } else {
      audio?.resume().catch(()=>{});
    }
    lastFrame=due=0;
    showHint();
  }
  $('guide').onclick=()=>{
    controls.showModal();
    focus(false);
  };
  $('close-guide').onclick=$('back').onclick=()=>controls.close();
  controls.addEventListener('close',()=>{
    if (running) canvas.focus({preventScroll:true});
    focus(true);
  });
  document.addEventListener('visibilitychange',()=>focus(!document.hidden));
  window.addEventListener('blur',()=>focus(false));
  window.addEventListener('focus',()=>focus(true));
  window.addEventListener('pagehide',()=>{
    if(running) api.dcSave();
    focus(false);
  });
  window.addEventListener('pageshow',()=>focus(true));

  function keyboard(e) {
    if (!running || !active || controls.open || e.metaKey) return;
    const key=code[e.code], down=e.type==='keydown';
    if (!key || (down && document.activeElement!==canvas && !locked())) return;
    if (down && e.ctrlKey && !['ControlLeft','ControlRight','ShiftLeft','ShiftRight'].includes(e.code)) return;
    if (!down && !held.has(key)) return;
    e.preventDefault();
    if (down) held.add(key); else held.delete(key);
    api.dcKey(key,Number(down),Number(e.repeat),mods(e));
    syncPage(down);
  }
  document.addEventListener('keydown',keyboard);
  document.addEventListener('keyup',keyboard);
  function pointer(e) {
    if (!running || !active || controls.open) return;
    const down=e.type==='mousedown', up=e.type==='mouseup';
    if (up && !buttons.has(e.button)) return;
    if (e.target!==canvas && !locked() && !buttons.size) return;
    if (down) {
      if (e.button>2) return;
      e.preventDefault();
      canvas.focus({preventScroll:true});
      audioStart();
      if (page===1 && !locked() && !pendingHint) { capture(); return; }
      buttons.add(e.button);
    }
    if (up) buttons.delete(e.button);
    const r=canvas.getBoundingClientRect();
    if (!r.width || !r.height) return;
    const u=(e.clientX-r.left)/r.width,v=(e.clientY-r.top)/r.height;
    const look=page!==1 || locked() || pendingHint;
    api.dcPointer(u,v,look?e.movementX||0:0,look?e.movementY||0:0,down||up?e.button+1:0,Number(down),mods(e),e.detail);
    syncPage(down);
  }
  document.addEventListener('mousedown',pointer);
  document.addEventListener('mouseup',pointer);
  document.addEventListener('mousemove',pointer);
  canvas.addEventListener('contextmenu',e=>e.preventDefault());
  canvas.addEventListener('wheel',e=>{
    if (!running || !active || !e.deltaY) return;
    e.preventDefault();
    api.dcWheel(-Math.sign(e.deltaY));
  },{passive:false});
  canvas.addEventListener('webglcontextlost',e=>{
    e.preventDefault();
    if(running) end('Graphics context lost. Reload to restart the preview.');
  });

  function frame(t) {
    if(!running) return;
    try {
      if (dpr!==window.devicePixelRatio) resize();
      if (active) {
        if (t+.5>=due) {
          const dt=lastFrame?Math.min(.2,(t-lastFrame)*.001):1/60;
          lastFrame=t;
          const limit=api.dcLimit();
          const period=limit>0 ? 1000/limit : 0;
          due=period ? (due>t-period ? due+period : t+period) : 0;
          api.dcStep(dt);
          syncPage(false);
        }
        scheduleAudio();
      }
    } catch (e) { end('The preview stopped. '+e.message); }
    if (running) requestAnimationFrame(frame);
  }
  function end(message) {
    if (running) try {api.dcSave();} catch {}
    running=false;
    protectSession(false);
    unlock();
    audio?.close().catch(()=>{});
    audio=null;
    canvas.hidden=hint.hidden=$('progress').hidden=true;
    start.hidden=button.hidden=false;
    button.textContent='Reload game';
    button.onclick=()=>location.reload();
    $('error').textContent=message;
    status('Solo preview');
    updateReset();
  }
  async function launch() {
    if (loading || running || confirmReset.open) return;
    loading=true;
    note.textContent='';
    updateReset();
    button.hidden=true;
    $('progress').hidden=false;
    $('phase').textContent='Tuning in…';
    try {
      if (!window.WebAssembly) throw Error('This browser has no WebAssembly support.');
      gl=canvas.getContext('webgl2',{antialias:false,alpha:false,depth:true,preserveDrawingBuffer:false});
      if (!gl) throw Error('WebGL 2 is unavailable. Check browser graphics acceleration.');
      audioStart();
      try {
        storage=window.localStorage;
        storage.setItem('dead-current:solo:probe','1');
        storage.removeItem('dead-current:solo:probe');
      } catch { storage=null; }
      const assets=await download();
      $('phase').textContent='Opening the safehouse…';
      await nextPaint();
      api=await host.create(assets.get('dead-current.wasm'),assets,storage,gl);
      assets.delete('dead-current.wasm');
      resize();
      const seed=crypto.getRandomValues(new Uint32Array(1))[0];
      api.dcInit(seed,canvas.width,canvas.height,Number(!!audio));
      running=true;
      protectSession(true);
      start.hidden=true;
      canvas.hidden=false;
      if (!controls.open) canvas.focus({preventScroll:true});
      page=api.dcPage();
      status(storage?(audio?'Solo preview':'Audio unavailable'):'Temporary save only');
      focus(!controls.open);
      resize();
      requestAnimationFrame(frame);
    } catch (e) { end(e.message); }
    finally { loading=false; updateReset(); }
  }
  button.onclick=launch;
  resize();
})();
