(() => {
  'use strict';
  const $ = selector => document.querySelector(selector);
  const canvas = $('canvas'), enter = $('#enter'), load = $('#load'), target = $('#target');
  const night = $('#night'), muzzle = $('#muzzle'), volume = $('#volume'), reduced = $('#reduced');
  const frames = [
    ['Lumen',   'Pulse rifle',      '#62f9aa', 0, 1],
    ['Vesper',  'Pulse carbine',    '#82f5d8', 1, 0],
    ['Kite',    'Pulse pistol',     '#7cbaff', 2, 2],
    ['Keel',    'Precision rifle',  '#a3acff', 0, 6],
    ['Shrike',  'Compact SMG',      '#ff78b4', 1, 7],
    ['Morrow',  'Longslide pistol', '#ff8863', 2, 3],
    ['Breaker', 'Pump shotgun',     '#ffbb6e', 3, 4],
    ['Toll',    'Twin shotgun',     '#ff796e', 3, 5]
  ];
  const ammo = [
    ['Dross pack', 'Shard pack', 'Cinder pack', 'Aurora pack'],
    ['Fray pack', 'Ribbon pack', 'Lace pack', 'Razor pack'],
    ['Damp pack', 'Spark pack', 'Wisp pack', 'Needle pack'],
    ['Salt shot', 'Buck', 'Slug', 'Furnace']
  ];
  const icons = @@icons@@;
  const coil = $('#coil');
  const host = window.DeadCurrent;
  let api, audio, gain, nextSound = 0, savedVolume = 72;
  let weapon = 1, playing = false, last = 0, manualLight = false, side = false;
  const station = () => +target.value < 0 ? frames[weapon][4] : +target.value;
  function error(e) {
    playing = false;
    release();
    document.body.classList.remove('playing');
    enter.disabled = true;
    $('#enter span').textContent = 'Range unavailable';
    $('#notice').textContent = e.message;
    console.error(e);
  }

  async function prepare() {
    const gl = canvas.getContext('webgl2', { alpha:false, antialias:false, depth:true });
    if (!gl) throw Error('Open this file in a browser with WebGL 2 enabled.');
    const source = $('#assets');
    const files = JSON.parse(source.textContent);
    source.remove();
    const assets = new Map();
    for (const name of Object.keys(files)) {
      let bytes;
      if (Uint8Array.fromBase64) bytes = Uint8Array.fromBase64(files[name]);
      else {
        const raw = atob(files[name]);
        bytes = new Uint8Array(raw.length);
        for (let i = 0; i < raw.length; ++i) bytes[i] = raw.charCodeAt(i);
      }
      delete files[name];
      assets.set(name, bytes);
    }
    api = await host.create(assets.get('dead-current.wasm'), assets, null, gl);
    assets.delete('dead-current.wasm');
    resize();
    api.dcInit(1986, canvas.width, canvas.height, 1);
    enter.disabled = false;
    $('#enter span').textContent = 'Enter range';
  }

  function resize() {
    const w = Math.min(1280, Math.round(canvas.clientWidth * (window.devicePixelRatio || 1)));
    const h = Math.round(w * 9 / 16);
    if (!w || !h || (canvas.width === w && canvas.height === h)) return;
    canvas.width = w;
    canvas.height = h;
    api?.dcResize(w, h);
  }
  function volumeChanged() {
    const n = +volume.value;
    if (gain) gain.gain.setTargetAtTime(n / 100, audio.currentTime, .009);
    const name = n ? 'Mute sound' : 'Unmute sound';
    $('#mute').setAttribute('aria-label', name);
    $('#mute').title = name;
    $('#mute').classList.toggle('muted', !n);
    if (n) savedVolume = n;
  }
  $('#mute').onclick = () => {
    volume.value = +volume.value ? 0 : savedVolume;
    volumeChanged();
  };
  volume.oninput = volumeChanged;
  function startAudio() {
    try {
      audio = new (window.AudioContext || window.webkitAudioContext)({latencyHint:'interactive'});
      gain = audio.createGain();
      gain.connect(audio.destination);
      volumeChanged();
      audio.resume().catch(() => {});
    } catch {
      $('#mute').disabled = volume.disabled = true;
      $('#mute').title = 'Web Audio unavailable';
    }
  }
  // Keep the C++ mixer running at its own 48 kHz, even on 44.1 kHz devices.
  function scheduleAudio() {
    if (!playing || !audio || audio.state !== 'running' || document.hidden) return;
    const frames = 1024, now = audio.currentTime;
    if (nextSound < now) nextSound = now + .004;
    while (nextSound < now + .045) {
      const ptr = api.dcMix(frames);
      const pcm = new Float32Array(api.memory.buffer, ptr, frames * 2);
      const buffer = audio.createBuffer(2, frames, 48000);
      const l = buffer.getChannelData(0), r = buffer.getChannelData(1);
      for (let i = 0; i < frames; ++i) {
        l[i] = pcm[2*i];
        r[i] = pcm[2*i+1];
      }
      const node = audio.createBufferSource();
      node.buffer = buffer;
      node.connect(gain);
      node.start(nextSound);
      nextSound += frames / 48000;
    }
  }

  const pressed = new Set();
  const keys = {KeyW:26, KeyS:22, KeyA:4, KeyD:7, ArrowRight:79, ArrowLeft:80, ArrowDown:81, ArrowUp:82};
  const pointer = (button, down, x = 0, y = 0) => api.dcPointer(.5,.5,x,y,button,+down,0,1);
  function hold(name, down) {
    if (!playing || pressed.has(name) === down) return;
    if (down) pressed.add(name);
    else pressed.delete(name);
    if (keys[name]) api.dcKey(keys[name], +down, 0, 0);
    else pointer(name === 'aim' ? 3 : 1, down);
  }
  function release() {
    for (const name of pressed) hold(name, false);
    pressed.clear();
  }
  function tap(code) {
    api.dcKey(code,1,0,0);
    api.dcKey(code,0,0,0);
  }
  function reset() {
    if (!playing) return;
    release();
    if (!api.dcRange(weapon, station(), +load.value, +muzzle.value, +coil.value)) {
      error(Error('Cannot start this lane. Check the Highcross layout and selected loadout.'));
      return;
    }
    $('#again').hidden = true;
    canvas.focus({preventScroll:true});
    last = 0;
  }
  function choose(i) {
    const [name, category, tone, family, lane] = frames[i];
    const index = load.value || '1';
    weapon = i;
    coil.value = '0';
    document.body.style.setProperty('--tone', tone);
    $('#weapon').textContent = name;
    $('#category').textContent = category;
    target.options[0].textContent = 'Auto · ' + target.options[lane+1].textContent;
    if (!manualLight) night.checked = i === 3 || i === 4;
    load.replaceChildren(...ammo[family].map((item, n) => new Option(item, n)));
    load.value = index;
    muzzle.options[4].disabled = family !== 3;
    if (muzzle.selectedOptions[0].disabled) muzzle.value = '0';
    coil.disabled = family > 1;
    coil.options[0].textContent = family > 1 ? 'Fixed' : 'Standard';
    $('label[for="load"]').textContent = family === 3 ? 'Shells' : 'Energy pack';
    buttons.forEach((b,k) => b.setAttribute('aria-pressed', String(k === i)));
    reset();
  }
  const buttons = frames.map(([name,,tone], i) => {
    const button = document.createElement('button');
    button.setAttribute('aria-label', name);
    button.style.setProperty('--tone', tone);
    button.innerHTML = '<span>' + (i+1) + '</span><img alt="" src="data:image/webp;base64,' + icons[i] + '">' + name;
    button.onclick = () => choose(i);
    $('nav').appendChild(button);
    return button;
  });
  function updateHud([count, capacity, units, reload, ads, hit, plate, venin]) {
    const meter = $('#meter');
    const changed = meter.childElementCount !== capacity;
    if (changed) {
      meter.innerHTML = '<i></i>'.repeat(capacity);
    }
    const limit = '/ ' + capacity + (units ? ' · ' + units + ' E' : '');
    if ($('#capacity').textContent !== limit) $('#capacity').textContent = limit;
    const label = String(count).padStart(2,'0');
    if (changed || $('#ammo').textContent !== label) {
      $('#ammo').textContent = label;
      for (let i = 0; i < capacity; ++i) meter.children[i].classList.toggle('on', i < count);
    }
    const status = reload > 0 ? 'Reloading' : count ? '' : 'R · Reload';
    if ($('#condition').textContent !== status) $('#condition').textContent = status;
    $('#dot').hidden = ads > .55 || hit > .01;
    $('#hit').style.opacity = Math.min(1, hit * 12);
    $('#again').hidden = !((station() === 4 && plate <= 0) || (station() === 5 && venin <= 0));
  }
  function render(now) {
    if (!playing) return;
    if (!document.hidden) {
      const dt = last ? Math.min(.1, (now - last) * .001) : 1/60;
      last = now;
      try {
        const ptr = api.dcRangeStep(dt, +night.checked, +reduced.checked, 1, +side);
        updateHud(new Float32Array(api.memory.buffer, ptr, 8));
        scheduleAudio();
      } catch (e) { error(e); return; }
    }
    requestAnimationFrame(render);
  }

  enter.onclick = () => {
    playing = true;
    $('#reload').disabled = false;
    startAudio();
    document.body.classList.add('playing');
    reset();
    requestAnimationFrame(render);
    setInterval(scheduleAudio, 12);
  };
  $('#again').onclick = reset;
  $('#reset').onclick = () => {
    if (playing) return reset();
    manualLight = false;
    muzzle.value = '0';
    target.value = '-1';
    load.value = '1';
    choose(1);
  };
  $('#camera').onclick = () => {
    side = !side;
    $('#camera').setAttribute('aria-pressed', String(side));
    $('#camera span').textContent = side ? 'First person' : 'Side view';
    canvas.focus({preventScroll:true});
  };
  coil.onchange = load.onchange = target.onchange = muzzle.onchange = reset;
  night.onchange = () => { manualLight = true; };
  for (const control of [volume,night,reduced,coil,muzzle,$('#reload'),$('#mute')]) {
    control.addEventListener('change', () => { if (playing) canvas.focus({preventScroll:true}); });
    if (control.tagName === 'BUTTON') control.addEventListener('click', () => {
      if (playing) canvas.focus({preventScroll:true});
    });
  }
  $('#reload').onclick = () => { if (playing) tap(21); };
  $('#full').hidden = !document.fullscreenEnabled;
  $('#full').onclick = () => document.fullscreenElement ? document.exitFullscreen() : document.documentElement.requestFullscreen();
  canvas.oncontextmenu = e => e.preventDefault();
  function mouse(e) {
    hold('fire', !!(e.buttons & 1));
    hold('aim', !!(e.buttons & 2));
  }
  canvas.onpointerdown = e => {
    canvas.setPointerCapture(e.pointerId);
    if (audio?.state === 'suspended') audio.resume();
    mouse(e);
  };
  canvas.onpointermove = e => {
    if (!canvas.hasPointerCapture(e.pointerId)) return;
    mouse(e);
    pointer(0, false, e.movementX, e.movementY);
  };
  canvas.onpointerup = canvas.onpointercancel = () => {
    hold('fire', false);
    hold('aim', false);
  };
  for (const name of ['fire','aim']) {
    const button = $('#' + name);
    button.onpointerdown = e => {
      if (!playing && !enter.disabled) enter.click();
      button.setPointerCapture(e.pointerId);
      hold(name,true);
    };
    button.onpointerup = button.onpointercancel = () => hold(name,false);
    button.onclick = e => {
      if (!e.detail) { hold(name,true); hold(name,false); }
      if (playing) canvas.focus({preventScroll:true});
    };
  }
  window.addEventListener('keydown', e => {
    if (e.metaKey || e.ctrlKey || e.altKey || e.target.matches('select,input[type=range]')) return;
    if (/^Digit[1-8]$/.test(e.code)) {
      if (!e.repeat) choose(+e.code.slice(-1) - 1);
      return;
    }
    if (!playing && e.code === 'Space' && e.target === document.body && !enter.disabled) enter.click();
    if (!playing) return;
    const code = e.code;
    if (code === 'Space' && e.target.matches('button,input')) return;
    if (keys[code] || code === 'Space') {
      e.preventDefault();
      hold(code === 'Space' ? 'fire' : code, true);
      return;
    }
    if (e.repeat) return;
    if (code === 'KeyH') {
      muzzle.selectedIndex = (muzzle.selectedIndex + 1) % (muzzle.options[4].disabled ? 4 : 5);
      reset();
      return;
    }
    const control = {KeyR:'reload', KeyX:'reset', KeyN:'night', KeyV:'camera'}[code];
    if (control) $('#'+control).click();
  });
  window.addEventListener('keyup', e => {
    if (keys[e.code] || e.code === 'Space') hold(e.code === 'Space' ? 'fire' : e.code, false);
  });
  window.addEventListener('resize', resize);
  window.addEventListener('blur', release);
  document.addEventListener('visibilitychange', () => {
    last = 0;
    if (document.hidden) release();
  });
  canvas.addEventListener('webglcontextlost', () => error(Error('Graphics context lost. Reload this local file to restart.')));
  $('#reload').disabled = true;
  choose(1);
  prepare().catch(error);
})();
