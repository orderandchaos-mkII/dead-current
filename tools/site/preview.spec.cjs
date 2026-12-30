const {test,expect,path,fs,root,results,base,serve,shot}=require('./serve-pages.cjs');
serve();
test('weather films load on demand and play with the correct captions and download',async({page})=>{
  const requested=new Set();
  page.on('request',r=>{if(r.url().endsWith('.mp4'))requested.add(r.url());});
  await page.goto(base+'index.html#weather-films');
  const links=page.locator('#weather-films a'),dialog=page.locator('#weather-player');
  await expect(links).toHaveCount(2);
  await links.first().scrollIntoViewIfNeeded();
  await links.locator('img').evaluateAll(images=>Promise.all(images.map(i=>i.decode())));
  expect([...requested]).toEqual([]);
  for(const [i,name,title,duration] of [[0,'dead-current-atmosphere','Air in Motion',24.5],
                                      [1,'field-weather','Field Weather',19.5]]){
    if(i)await page.setViewportSize({width:390,height:844});
    const link=links.nth(i),movie='media/'+name+'.mp4';
    await expect(link).toHaveAttribute('href',movie);
    await link.click();
    await expect(dialog).toBeVisible();
    await expect(dialog).toHaveAccessibleName(title);
    await expect(dialog.locator('[download]')).toHaveJSProperty('href',base+movie);
    const player=dialog.locator('video');
    await expect.poll(()=>player.evaluate(v=>v.currentTime)).toBeGreaterThan(0);
    expect([...requested].at(-1)).toEqual(base+movie);
    expect(requested.size).toEqual(i+1);
    expect(await player.evaluate(v=>v.duration)).toBeCloseTo(duration,1);
    await expect(player).toBeInViewport({ratio:.99});
    await expect(player.locator('track')).toHaveAttribute('src','media/'+name+'.vtt');
    await player.evaluate(v=>{v.textTracks[0].mode='showing';v.currentTime=v.duration-1;});
    await expect.poll(()=>player.evaluate(v=>!v.seeking&&v.textTracks[0].activeCues?.length===1)).toBe(true);
    await page.keyboard.press('Escape');
    await expect(dialog).not.toBeVisible();
    await expect(player).toHaveJSProperty('paused',true);
    await expect(player).not.toHaveAttribute('src',/.+/);
    expect(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth)).toBe(true);
  }
});
test('gallery and district photographs open at native resolution',async({page})=>{
  await page.goto(base+'index.html#media');
  const gallery=page.locator('#gallery img');
  await expect(gallery).toHaveCount(22);
  for(const phase of ['charging','portal','facilities']) {
    await expect(page.locator('#gallery [data-shot="'+phase+'"] img')).toHaveAttribute('src','media/stills/'+phase+'.webp');
  }
  const check=async images=>images.evaluateAll(async list=>{
    for(const image of list){
      image.loading='eager';
      await image.decode();
      if(image.naturalWidth!==1920 || image.naturalHeight!==1080 || !image.alt)
        throw new Error('Invalid gameplay image '+image.src);
    }
  });
  await check(gallery);
  const feature=page.locator('[data-shot="street"] img');
  await expect(feature).toHaveAttribute('src','atlas/views/H-feature27.webp');
  await check(feature);
  for(const [i,tag] of ['H-feature3','P-feature8'].entries()){
    const dir='atlas/views/';
    await page.locator('#district-tabs button').nth(i).click();
    await expect(page.locator('#district-image')).toHaveAttribute('src',dir+tag+'.webp');
    await check(page.locator('#district-image'));
    const slug=i?'blackpine':'highcross';
    await expect(page.locator('#raid-link')).toHaveAttribute('href','play/index.html?map='+slug);
    await expect(page.locator('#watch-post')).toHaveAttribute('href','atlas/index.html#map?district='+tag[0]+'&pin='+tag[0]+'N001');
    await expect(page.locator('#contracts a')).toHaveCount(i?8:7);
    await page.locator('#briefing').click();
    await expect(page.locator('#large-shot')).toHaveAttribute('src',dir+tag+'-night.webp');
    await check(page.locator('#large-shot'));
    await page.keyboard.press('Escape');
  }
});
test('campaign site, characters and equipment',async({page})=>{
  await page.goto(base+'index.html');
  await expect(page.locator('#person h3')).toHaveText('Ion');
  await shot(page,'desktop');
  await page.locator('[data-cover="1"]').click();
  await expect(page.locator('#location')).toHaveText('Highcross');
  await page.locator('[data-cover="-1"]').click();
  await page.locator('[data-trailer]').first().click();
  await expect(page.locator('#trailer')).toBeVisible();
  const trailer=page.locator('#trailer video');
  await trailer.evaluate(v=>{v.textTracks[0].mode='showing'});
  await page.waitForFunction(()=>document.querySelector('#trailer video').textTracks[0].cues?.length>0);
  const cut=await trailer.evaluate(v=>({duration:v.duration,end:Array.from(v.textTracks[0].cues).at(-1).endTime}));
  expect(cut.duration).toBeCloseTo(54.4,1);
  expect(cut.end).toBeLessThanOrEqual(cut.duration);
  await page.keyboard.press('Escape');
  await page.locator('#district-tabs button').nth(1).click();
  await page.locator('#briefing').click();
  await expect(page.locator('#large-shot')).toHaveAttribute('src','atlas/views/P-feature8-night.webp');
  await page.keyboard.press('ArrowLeft');
  await expect(page.locator('#large-shot')).toHaveAttribute('src','atlas/views/H-feature3-night.webp');
  await page.keyboard.press('Escape');
  await page.locator('#read-log').click();
  await expect(page.locator('#book-copy h3')).toHaveText('Solar collapse');
  await expect(page.locator('#book-copy .field-label')).toContainText('22 NOV 1980');
  await page.keyboard.press('ArrowLeft');
  await expect(page.locator('#book-copy h3')).toHaveText('The raiders');
  await expect(page.locator('#book-copy .field-label')).toContainText('26 NOV 1991');
  await page.keyboard.press('Escape');
  await page.locator('#factions').click();
  await page.locator('[data-leaf="1"]').click();
  await expect(page.locator('#book-copy h3')).toHaveText('The Dry Floors');
  await page.keyboard.press('Escape');
  await page.locator('#groups button').last().click();
  await expect(page.locator('#roster button')).toHaveCount(5);
  await expect(page.locator('#person .soon')).toContainText('Coming soon');
  await page.locator('#views button').nth(1).click();
  await expect(page.locator('#plate')).toHaveClass('head');
  await page.locator('#groups button').nth(1).click();
  await page.locator('#toModel').click();
  await expect(page.locator('#model')).toBeVisible({timeout:10000});
  await page.locator('[data-turn="1"]').click();
  await page.locator('.portrait-panel').evaluate(el=>el.scrollIntoView({block:'center',behavior:'instant'}));
  await page.waitForTimeout(350);
  await page.waitForFunction(()=>document.getElementById('model').width!==300);
  await page.locator('.portrait-panel').screenshot({path:path.join(results,'figure.png')});
  await expect(page.locator('#model')).toBeVisible();
  await page.locator('#groups button').nth(2).click();
  await expect(page.locator('#model')).toBeVisible();
  await page.locator('#roster button').nth(3).click();
  await expect(page.locator('#toModel')).toBeHidden();
  await page.locator('#groups button').nth(1).click();
  for(let i=0;i<5;i++) {
    await page.locator('#roster button').nth(i).click();
    await expect(page.locator('.say button')).toHaveCount(3);
    await expect(page.locator('.say button').first()).toHaveAttribute('title','I heard something.');
    await page.locator('.say button').nth(i%3).click();
    await expect(page.locator('.say button').nth(i%3)).toHaveAttribute('aria-pressed','true');
  }
  const forms=['hollow','venin','halo','canker','choir','undertide',
    'caller','listener','hart','porter','bell','moth','toll','negative','kiln'];
  await expect(page.locator('#reports button')).toHaveCount(forms.length);
  for(const [i,slug] of forms.entries()) {
    const form=page.locator('#reports button').nth(i);
    await form.click();
    await expect(form.locator('img')).toHaveAttribute('src','media/heads/'+slug+'.webp');
    await expect.poll(()=>form.locator('img').evaluate(el=>el.complete&&el.naturalWidth)).toBeGreaterThan(200);
    await expect(page.locator('#calls button')).toHaveCount(2);
    await expect(page.locator('#drawing img')).toHaveAttribute('src','media/figures/'+slug+'.webp');
    await expect(page.locator('#creature img')).toHaveAttribute('src','media/stills/'+(i<4?'live'+i:i<6?slug:'live-'+slug)+'.webp');
    await expect.poll(()=>page.locator('#creature img').evaluate(el=>el.complete && el.naturalWidth)).toBeGreaterThan(500);
  }
  await page.locator('#reports button').nth(1).click();
  await page.locator('#drawing').click();
  await expect(page.locator('#large-shot')).toHaveAttribute('src','media/figures/venin.webp');
  await page.keyboard.press('Escape');
  await page.locator('#reports').evaluate(el=>el.scrollIntoView({block:'start'}));
  await shot(page,'guide');
  await page.locator('#calls button').last().click();
  await page.locator('#reports button').last().click();
  await expect(page.locator('#calls button')).toHaveCount(2);
  await page.locator('#creature').click();
  await expect(page.locator('#large-shot')).toHaveAttribute('src','media/stills/live-kiln.webp');
  await page.keyboard.press('Escape');
  await expect(page.locator('#stats')).toContainText('108 m');
  await expect(page.locator('#reading')).toHaveText('30.9 power / 24 cm drop');
  await page.locator('#sockets [data-part="14"]').click();
  await page.locator('#sockets [data-part="20"]').click();
  await expect(page.locator('#layers img')).toHaveCount(2);
  await expect(page.locator('#stats')).toContainText('8×');
  await expect(page.locator('#reading')).toHaveText('30.9 power / 24 cm drop');
  await page.locator('#sockets [data-part="53"]').click();
  await expect(page.locator('#stats')).toContainText('80 m');
  await expect(page.locator('#stats')).toContainText('8×');
  await expect(page.locator('#reading')).toContainText('61 cm drop');
  await page.locator('#distance').press('Home');
  await expect(page.locator('#reading')).toHaveText('42.0 power / 0 cm drop');
  await page.locator('#distance').press('End');
  await expect(page.locator('#reading')).toContainText('156 cm drop');
  await page.locator('#sockets [data-part="18"]').click();
  await expect(page.locator('#stats')).toContainText('91 m');
  await expect(page.locator('#build-3d')).toHaveAttribute('href','armoury/index.html#v1.39.53.14.0.18.20.0.0.0.0.0.0.0');
  await expect(page.locator('#sockets [data-part="53"]')).toHaveAttribute('aria-pressed','true');
  await expect(page.locator('#reading')).toContainText('120 cm drop');
  await page.locator('#gear').evaluate(async el=>{
    el.scrollIntoView({behavior:'instant'});
    await Promise.all([...el.querySelectorAll('img')].map(img=>img.decode()));
  });
  await page.locator('#gear .inner').screenshot({path:path.join(results,'bench.png'),animations:'disabled',
    style:'header,.skip{visibility:hidden}'});
  await page.locator('#frames button').last().click();
  await expect(page.locator('.socket')).toHaveCount(4);
  await page.locator('#open-loot').click();
  await expect(page.locator('#items button')).toHaveCount(173);
  expect(await page.evaluate(()=>DCData.items.some(item=>
    ['price','value','tier','rarity','offer'].some(key=>key in item) ||
    /\brare\b/i.test(item.description)))).toBe(false);
  await expect(page.locator('#detail')).not.toContainText('CR');
  await page.locator('#category').selectOption('KEYS');
  await expect(page.locator('#items button')).toHaveCount(6);
  await page.locator('#query').fill('Medical stores');
  await expect(page.locator('#detail h3')).toHaveText('Rescue key');
  await expect(page.locator('#detail a').first()).toHaveAttribute('href','atlas/index.html#map?district=H&pin=HKS4');
  await expect(page.locator('#detail a').nth(1)).toHaveAttribute('href','atlas/index.html#map?district=P&pin=PRK4');
  await expect(page.locator('#detail a').last()).toHaveAttribute('href','atlas/index.html#topology?id=stash-rescuekey');
  await page.locator('#category').selectOption('');
  await page.locator('#query').fill('Bandage');
  await expect(page.locator('#detail')).toContainText('1 × Sailcloth');
  await expect(page.locator('#detail')).toContainText('Make 2 · 3 min · No power');
  await page.locator('#query').fill('');
  await page.locator('#category').selectOption('SPECIMENS');
  await expect(page.locator('#items button')).toHaveCount(29);
  await page.locator('#category').selectOption('WEAPONS + AMMO');
  await expect(page.locator('#items button')).toHaveCount(24);
  await page.locator('#query').fill('Furnace');
  await expect(page.locator('#detail h3')).toHaveText('Furnace');
  await page.locator('#category').selectOption('');
  await page.locator('#query').fill('flare bulb');
  await expect(page.locator('#detail h3')).toHaveText('Flare bulb');
  await page.locator('#query').fill('Keel');
  await expect(page.locator('#detail a')).toHaveText('Vale · Level 5 / Pump house ↗');
  await expect(page.locator('#detail a')).toHaveAttribute('href','atlas/index.html#map?district=H&pin=HL586');
  await page.locator('#query').fill('Shell press');
  await expect(page.locator('#detail h3')).toHaveText('Slug');
  await expect(page.locator('#detail')).toContainText('4 × Buck + 1 × Tape → 2 × Slug');
  for(const query of ['CR','cash boxes','till']) {
    await page.locator('#query').fill(query);
    await expect(page.locator('#items button')).toHaveCount(1);
    await expect(page.locator('#detail h3')).toHaveText('Credits');
  }
  await expect(page.locator('#detail')).toContainText('0.2 g');
  await expect(page.locator('#detail')).toContainText('Stack 500');
  await expect(page.locator('#detail')).toContainText('Traders spend CR directly from your stash');
  for(const [key,name] of [['H','Highcross'],['P','Blackpine Works']]){
    await expect(page.getByRole('link',{name:'Find cash in '+name}))
      .toHaveAttribute('href','atlas/index.html#map?district='+key+'&cash=1');
  }
  await page.locator('#loot [data-close]').click();
  await page.locator('#gallery button').first().click();
  await page.keyboard.press('ArrowRight');
  await expect(page.locator('#shot-caption')).toHaveText('Flood Authority');
  await page.keyboard.press('Escape');
});
test('workbench sampler carries eight frames and all four loads into the 3D armoury',async({page})=>{
  await page.goto(base+'index.html#gear');
  await expect(page.locator('#nav .to-armoury')).toHaveAttribute('href','armoury/index.html');
  const catalogue=await page.evaluate(()=>{
    const {items,fits,traces,partCount}=DCData;
    const ammo=1+partCount;
    return {
      items:items.length,partCount,
      combinations:new Set(fits.map(row=>row.slice(0,ammo+1).join('/'))).size,
      fits:fits.length, charges:new Set(fits.map(row=>row[ammo])).size,
      valid:fits.every(row=>{
        const trace=traces[row.at(-1)];
        return row.slice(1,ammo).every((part,i)=>part===-1||items[part].slot===i) &&
          trace.length===34 && trace[0]===Math.round(row[ammo+1]*10) && trace[1]===0 &&
          trace.slice(2).every((n,i)=>i%2 ? n>=trace[i] : n<=trace[i]);
      })
    };
  });
  expect(catalogue).toEqual({items:173,partCount:11,combinations:2880,fits:2880,charges:16,valid:true});
  const select=page.locator('#frames button');
  await expect(select).toHaveCount(8);
  for(let i=0;i<8;i++) {
    await select.nth(i).click();
    const buttons=page.locator('[data-slot="12"]');
    await expect(buttons).toHaveCount(4);
    const first=await page.locator('#reading').textContent();
    await buttons.last().click();
    await expect(page.locator('#reading')).not.toHaveText(first);
    await page.locator('#reset').click();
    await expect(page.locator('#reading')).toHaveText(first);
  }
  await select.nth(6).click();
  for(const part of [82,90,93,102])await page.locator('#sockets [data-part="'+part+'"]').click();
  await expect(page.locator('#layers img').last()).toHaveAttribute('src','media/items/breaker--post.webp');
  await expect(page.locator('#layers img').nth(2)).toHaveAttribute('src','media/items/breaker--choke--lance.webp');
  await expect(page.locator('#build-3d')).toHaveAttribute('href','armoury/index.html#v1.74.102.0.0.82.0.0.0.90.0.93.0.0');
  for(const [i,frame,ammo,mag,capacity] of [[2,41,52,106,12],[3,71,50,104,12],[4,72,51,105,34],[4,72,51,103,22]]) {
    await select.nth(i).click();
    await page.locator('#sockets [data-part="'+mag+'"]').click();
    await expect(page.locator('#stats')).toContainText('Shots'+capacity);
    await expect(page.locator('#build-3d')).toHaveAttribute('href',
      'armoury/index.html#v1.'+frame+'.'+ammo+'.0.0.0.0.0.0.0.0.0.'+mag+'.0');
    await expect(page.locator('#layers img')).toHaveCount(2);
    await page.locator('#layers img').last().evaluate(img=>img.decode());
  }
  await select.first().click();
  await page.locator('[data-part="53"]').click();
  await page.locator('#distance').press('ArrowLeft');
  await expect(page.locator('#metres')).toHaveText('90 m');
  await expect(page.locator('#distance')).toHaveAttribute('aria-valuetext',/90 metres/);
  for(const [width,height] of [[1440,1000],[980,930],[390,844],[320,660]]) {
    await page.setViewportSize({width,height});
    const section=page.locator('#gear');
    await section.evaluate(async el=>{
      el.scrollIntoView({behavior:'instant'});
      await new Promise(done=>requestAnimationFrame(()=>requestAnimationFrame(done)));
      await Promise.all([...el.querySelectorAll('img')].map(img=>img.decode()));
    });
    expect(await page.evaluate(()=>document.documentElement.scrollWidth)).toBeLessThanOrEqual(width);
    expect(await page.locator('.assembly').evaluate(el=>el.scrollWidth<=el.clientWidth+1)).toBeTruthy();
    expect(await page.locator('#frames button').evaluateAll(buttons=>buttons.every(b=>b.scrollWidth<=b.clientWidth+1))).toBeTruthy();
    await page.locator('.workbench').screenshot({path:path.join(results,'workbench-'+width+'.png'),animations:'disabled',
      style:'header,.skip{visibility:hidden}'});
  }
});
test('field guide connects each killable form to its edible salvage and the current tolerance curve',async({page})=>{
  await page.goto(base+'index.html#horrors');
  const cards=page.locator('#transcript .finds button');
  const seen=new Set();
  for(let i=0;i<15;i++){
    await page.locator('#reports button').nth(i).click();
    if(i===5){
      await expect(cards).toHaveCount(0);
      await expect(page.locator('#transcript .finds')).toContainText('No salvage');
      continue;
    }
    await expect(cards).toHaveCount(2);
    for(const name of await cards.locator('strong').allTextContents())seen.add(name);
  }
  expect(seen.size).toBe(28);
  await page.locator('#reports button').nth(9).click();
  await cards.first().click();
  await expect(page.locator('#detail h3')).toContainText('Porter tendon');
  await expect(page.locator('#detail .ingest')).toContainText('STRENGTH  ·  180s');
  await expect(page.locator('#detail .ingest')).toContainText('120 kg');
  await expect(page.locator('#detail .ingest')).toContainText('from 25% to 3%');
  await expect(page.locator('#detail .ingest')).toContainText('20 seconds');
  await expect(page.locator('#query')).toHaveValue('Lost Property Man');
  await expect(page.locator('#items button').first()).toBeFocused();
  await expect(page.locator('#items button')).toHaveCount(2);
  await page.locator('#query').fill('echo');
  await expect(page.locator('#items button')).toHaveCount(3);
  await page.locator('#query').fill('Nerve whorl');
  await expect(page.locator('#detail .ingest')).toContainText('Shared salvage');
  await page.locator('#loot [data-close]').click();
  await expect(page.locator('#loot')).not.toBeVisible();
  await page.setViewportSize({width:360,height:720});
  await page.locator('#reports button').nth(13).click();
  await cards.last().click();
  await expect(page.locator('#detail .ingest')).toContainText('HEAT');
  expect(await page.locator('#loot').evaluate(el=>el.scrollWidth<=el.clientWidth+1)).toBeTruthy();
  expect(await page.locator('#detail').evaluate(el=>el.scrollWidth<=el.clientWidth+1)).toBeTruthy();
  await page.locator('#detail img').evaluate(el=>el.decode());
  await page.locator('#loot').screenshot({path:path.join(results,'specimen-mobile.png')});
});

test('all field recordings decode and each new Throughborn uses its own turntable',async({page})=>{
  await page.goto(base+'index.html#archive');
  const monsters=await page.evaluate(async()=>{
    const ctx=new AudioContext();
    try {
      const seen=new Set();
      for(const name of Object.keys(DCData.peaks)) {
        const response=await fetch('media/audio/'+name+'.wav');
        const data=await response.arrayBuffer();
        const digest=await crypto.subtle.digest('SHA-256',data);
        seen.add(Array.from(new Uint8Array(digest)).join('.'));
        const sound=await ctx.decodeAudioData(data);
        if(sound.duration<.29 || sound.duration>9 || sound.numberOfChannels!==1)throw Error(name);
      }
      if(seen.size!==30)throw Error('Missing or repeated recording');
      return DCData.reports.filter(r=>r[8]>=0).map(r=>r[7]);
    } finally { await ctx.close(); }
  });
  expect(monsters).toHaveLength(9);
  await page.locator('#groups button').nth(3).click();
  await expect(page.locator('#roster button')).toHaveCount(12);
  for(const [i,slug] of monsters.entries()) {
    await page.locator('#roster button').nth(3+i).click();
    await expect(page.locator('#person .soon')).toHaveCount(0);
    await page.locator('#views button').nth(1).click();
    await expect(page.locator('#plate')).toHaveAttribute('src','media/heads/'+slug+'.webp');
    await page.locator('#toModel').click();
    await expect(page.locator('#model')).toBeVisible({timeout:10000});
    await page.locator('#model').focus();
    await page.keyboard.press('ArrowLeft');
    await page.waitForFunction(id=>Boolean(DCMeshes[id]) && document.getElementById('model').width>300,slug);
    await page.locator('.portrait-panel').screenshot({path:path.join(results,'live-'+slug+'.png')});
  }
});

test('responsive covers and mobile menu',async({page})=>{
  await page.goto(base+'index.html');
  for (const [width,height] of [[1481,780],[1440,745],[1281,800],[1061,790],[1024,768],[921,700],[820,1180],[390,844],[320,630]]) {
    await page.setViewportSize({width,height});
    await page.evaluate(()=>document.fonts.ready);
    expect(await page.evaluate(()=>document.documentElement.scrollWidth)).toBeLessThanOrEqual(width);
    if(width===390||width===1024||width===320) await shot(page,'width-'+width);
  }
  await page.locator('#menu').click();
  await expect(page.locator('#nav .to-armoury')).toBeVisible();
  await page.keyboard.press('Escape');
  await page.locator('#sections').click();
  await page.locator('nav a[href="#archive"]').click();
  await expect(page.locator('#game-links')).toBeHidden();
  await expect(page.locator('#sections span')).toHaveText('Field archive');
  await page.locator('#groups button').last().click();
  await expect(page.locator('#roster button')).toHaveCount(5);
});

test('solo graphics start on Medium and share upper presets through a raid',async({page})=>{
  test.setTimeout(240000);
  page.setDefaultTimeout(45000);
  await page.setViewportSize({width:1220,height:780});
  await page.addInitScript(()=>{
    const gl=WebGL2RenderingContext.prototype;
    const upload=gl.texImage3D, write=gl.texSubImage3D, allocate=gl.texImage2D;
    window.graphicsTest={uploads:0,walls:[],printed:[],scene:0,shadow:0,poles:0};
    gl.texImage3D=function(...args){
      if(args[3]===768 && args[4]===768 && args[5]===2) window.graphicsTest.uploads++;
      if(args[3]===384 && args[4]===384) window.graphicsTest.walls.push(args[5]);
      return upload.apply(this,args);
    };
    gl.texSubImage3D=function(...args){
      if(args[5]===384 && args[6]===384) {
        for(let i=0;i<args[7];i++) window.graphicsTest.printed.push(args[4]+i);
      }
      return write.apply(this,args);
    };
    // The shared depth texture tracks the scene resolution even when
    // the last viewport belongs to a small safehouse preview.
    gl.texImage2D=function(...args){
      if(args[2]===this.DEPTH_COMPONENT24) window.graphicsTest.scene=args[3];
      if(args[2]===this.DEPTH_COMPONENT16) {
        const key=this.getParameter(this.ACTIVE_TEXTURE)===this.TEXTURE12?'poles':'shadow';
        window.graphicsTest[key]=args[3];
      }
      return allocate.apply(this,args);
    };
  });
  const start=async()=>{
    await page.goto(base+'play/index.html');
    await page.locator('#launch').click();
    await page.waitForFunction(()=>!document.getElementById('game').hidden || document.getElementById('error').textContent);
    await expect(page.locator('#error')).toHaveText('');
    await expect(page.locator('#game')).toBeFocused();
  };
  const keys=async(...names)=>{for(const k of names) await page.keyboard.press(k);};
  const setting=()=>page.evaluate(()=>atob(localStorage.getItem('dead-current:solo:preferences.ini')||''));
  const scene=async (level,supersampling=true)=>{
    const w=await page.locator('#game').evaluate(el=>el.width);
    const width=[768,960,1600,1920,2560,3840][level];
    const scale=!supersampling ? 1 : level===5 ? 1.5 : level===4 ? 10/9 : 1;
    await expect.poll(()=>page.evaluate(()=>window.graphicsTest.scene),{timeout:45000}).toBe(
      Math.min(width,Math.floor(w*scale)));
    // Exteriors, interiors, Highcross and Blackpine share a single array.
    // Highcross includes one sheet of shared architectural stencils.
    const layers=8+12+145+91;
    expect(await page.evaluate(()=>window.graphicsTest.walls)).toEqual([layers]);
    expect(await page.evaluate(()=>window.graphicsTest.printed)).toEqual(Array.from({length:layers},(_,i)=>i));
    expect(await page.evaluate(()=>document.getElementById('game').getContext('webgl2').getError())).toBe(0);
  };
  await start();
  await scene(2);
  expect(await page.evaluate(()=>window.graphicsTest.uploads)).toBe(0);
  await keys('o','ArrowRight','Enter');
  await expect.poll(setting).toMatch(/^quality=3$/m);
  await scene(3);
  await keys('o','ArrowRight','ArrowRight','Enter');
  await scene(5);
  await expect.poll(setting).toMatch(/^quality=5$/m);
  await keys('o','ArrowLeft');
  await page.evaluate(()=>new Promise(done=>requestAnimationFrame(()=>requestAnimationFrame(()=>requestAnimationFrame(done)))));
  await shot(page,'ultra-options');
  await keys('Enter');
  await scene(4);
  expect(await setting()).toMatch(/^quality=4$/m);
  await keys('o','ArrowDown','Space','Enter');
  await expect.poll(setting).toMatch(/^supersampling=0$/m);
  await scene(4,false);
  expect(await page.evaluate(()=>window.graphicsTest.uploads)).toBe(1);
  await start();
  await scene(4,false);
  expect(await setting()).toMatch(/^supersampling=0$/m);
  await keys('Enter','Enter');
  await page.waitForTimeout(900);
  await scene(4,false);
  await expect.poll(()=>page.evaluate(()=>window.graphicsTest.shadow),{timeout:45000}).toBe(2304);
  expect(await page.evaluate(()=>window.graphicsTest.poles)).toBe(768);
  await keys('h','o','ArrowDown','Space','Enter','h');
  await scene(4);
  await expect.poll(setting).toMatch(/^supersampling=1$/m);
  expect(await page.evaluate(()=>window.graphicsTest.uploads)).toBe(1);
  expect(await page.evaluate(()=>window.graphicsTest.shadow)).toBe(2304);
  expect(await page.evaluate(()=>window.graphicsTest.poles)).toBe(768);
  await shot(page,'ultra-raid');
  await keys('h','o','r','Enter');
  await scene(2);
  expect(await setting()).toMatch(/^quality=2$/m);
  await expect(page.locator('#error')).toHaveText('');
});

test('solo WebAssembly boots, resizes and deploys in WebGL 2', async ({page})=>{
  // Allow for initial shader compilation on the software GPU.
  page.setDefaultTimeout(40000);
  test.setTimeout(360000);
  await page.setViewportSize({width:1088,height:670});
  const messages=[];
  page.on('console',m=>{ if(/webgl|error|warning/i.test(m.text()))messages.push(m.text()); });
  await page.goto(base+'play/index.html');
  // Wait for a painted, actionable launch button before the first capture.
  // The displayed download includes the stereo weather bank.
  const manifest=JSON.parse(fs.readFileSync(path.join(root,'play/manifest.json'),'utf8'));
  const megabytes=Math.round(manifest.reduce((sum,file)=>sum+file.bytes,0)/1e6);
  await expect(page.locator('#launch span')).toHaveText(megabytes+' MB');
  await page.locator('#launch').click({trial:true});
  await shot(page,'start');
  await page.locator('#launch').click();
  await page.waitForFunction(()=>!document.getElementById('game').hidden || document.getElementById('error').textContent.length>0);
  expect(await page.locator('#error').textContent(),messages.slice(0,5).join('\n')).toEqual('');
  await expect(page.locator('#game')).toBeVisible();
  await page.waitForTimeout(700);
  await expect(page.locator('#nav')).toBeVisible();
  await expect(page.locator('#nav .to-atlas')).toHaveAttribute('target','_blank');
  // SwiftShader can spend over 40 seconds compiling the first safehouse
  // frame before Playwright gets two stable frames for this click.
  await page.locator('.to-play').click({timeout:90000});
  await expect(page.locator('#game')).toBeFocused();
  await shot(page,'safehouse');
  const shape=async(w,h)=>{
    await page.setViewportSize({width:w,height:h});
    await page.waitForFunction(()=>{
      const canvas=document.getElementById('game'),stage=document.getElementById('stage');
      const size=window.DeadCurrent.fit(stage.clientWidth,stage.clientHeight,devicePixelRatio);
      const box=canvas.getBoundingClientRect();
      return canvas.width===size.width && canvas.height===size.height &&
        Math.abs(box.width-size.cssW)<.1 && Math.abs(box.height-size.cssH)<.1;
    });
    await expect(page.locator('#game')).toBeVisible();
  };
  await page.keyboard.press('r');
  await page.keyboard.press('ArrowRight');
  await page.keyboard.press('2');
  await page.waitForTimeout(400);
  await shot(page,'raiders');
  await page.keyboard.press('Enter');
  await shape(760,880);
  await page.keyboard.press('Tab');
  await page.waitForTimeout(420);
  await shot(page,'resized-pack');
  await page.keyboard.press('Escape');
  await shape(1280,778);
  await page.keyboard.press('Enter');
  await page.keyboard.press('ArrowRight');
  await page.waitForTimeout(420);
  await shot(page,'blackpine-briefing');
  await shape(922,580);
  await page.keyboard.press('Enter');
  await page.waitForTimeout(750);
  await expect(page.locator('#game')).toBeVisible();
  await shot(page,'blackpine-raid');
  await page.keyboard.press('m');
  await page.waitForFunction(()=>!document.pointerLockElement);
  await shot(page,'blackpine-map');
  await page.keyboard.press('f');
  await shot(page,'blackpine-location');
  await page.keyboard.press('m');
  await page.keyboard.press('o');
  await shot(page,'timer');
  await page.waitForTimeout(520);
  await page.keyboard.press('o');
  await page.keyboard.press('o');
  await page.waitForTimeout(180);
  await shot(page,'watch');
  await page.keyboard.press('j');
  await page.waitForTimeout(460);
  await shot(page,'empty-hands');
  await page.keyboard.press('y');
  await page.waitForTimeout(720);
  await page.keyboard.press('j');
  await page.waitForTimeout(440);
  await page.mouse.click(420,310,{button:'middle'});
  await page.waitForTimeout(920);
  await expect(page.locator('#error')).toHaveText('');
  await page.keyboard.down('t');
  await page.keyboard.press('2');
  await page.waitForTimeout(400);
  await shot(page,'speak');
  await page.keyboard.up('t');
  await shape(1220,565);
  await page.keyboard.down('w');
  await page.waitForTimeout(540);
  await page.keyboard.up('w');
  await shot(page,'raid-wide');
  await shape(940,675);
  await page.keyboard.press('Tab');
  await page.waitForTimeout(500);
  await shot(page,'raid-kit');
  expect(await page.evaluate(()=>localStorage.getItem('dead-current:solo:profile.bin')?.length)).toBeGreaterThan(100);
  expect(await page.evaluate(()=>document.getElementById('game').getContext('webgl2').getError())).toEqual(0);
});


test('reset requires confirmation and only removes this browser profile',async({page})=>{
  await page.setViewportSize({width:1056,height:704});
  await page.goto(base+'play/index.html');
  const key='dead-current:solo:profile.bin', settings='dead-current:solo:preferences.ini';
  const reset=page.locator('#reset'), dialog=page.locator('#reset-dialog');
  await expect(reset).toBeHidden();
  // An isolated test origin and disposable storage. No player save is used.
  await page.evaluate(([k,s])=>{
    localStorage.setItem(k,'old-save');
    localStorage.setItem(s,'settings');
    localStorage.setItem('unrelated','untouched');
  },[key,settings]);
  await page.reload();
  await expect(reset).toBeVisible();
  await expect(reset).toBeInViewport({ratio:.99});
  await reset.click();
  await expect(dialog).toBeVisible();
  await expect(page.locator('#cancel-reset')).toBeFocused();
  await expect(dialog).toHaveAccessibleName('Reset progress?');
  await expect(dialog).toHaveAccessibleDescription(/settings and desktop saves stay intact/);
  await expect(page.locator('#confirm-reset')).toBeInViewport({ratio:.99});
  await page.keyboard.press('Escape');
  await expect(dialog).toBeHidden();
  await reset.click();
  await page.locator('#cancel-reset').click();
  await expect(dialog).toBeHidden();
  expect(await page.evaluate(k=>localStorage.getItem(k),key)).toBe('old-save');
  await reset.click();
  await page.evaluate(k=>localStorage.setItem(k,'new-save'),key);
  await page.locator('#confirm-reset').click();
  await expect(page.locator('#save-note')).toContainText('changed');
  expect(await page.evaluate(k=>localStorage.getItem(k),key)).toBe('new-save');
  await page.setViewportSize({width:375,height:650});
  await reset.click();
  await expect(dialog).toBeInViewport({ratio:.99});
  await expect(page.locator('#cancel-reset')).toBeInViewport({ratio:.99});
  await expect(page.locator('#confirm-reset')).toBeInViewport({ratio:.99});
  await page.locator('#confirm-reset').click();
  await expect(dialog).toBeHidden();
  await expect(reset).toBeHidden();
  await expect(page.locator('#save-note')).toContainText('Progress reset');
  await expect(page.locator('#launch')).toBeFocused();
  expect(await page.evaluate(()=>({...localStorage}))).toEqual({[settings]:'settings',unrelated:'untouched'});
  await page.reload();
  await expect(reset).toBeHidden();
});

test('district maps load on demand, follow the selector and resume a live raid',async({page})=>{
  test.setTimeout(240000);
  page.setDefaultTimeout(45000);
  await page.setViewportSize({width:1064,height:808});
  // A link from the campaign page preselects a district. It still opens
  // the safehouse and the user can return to any other district.
  await page.goto(base+'index.html#world');
  await page.getByRole('button',{name:'Blackpine Works',exact:true}).click();
  await page.locator('#raid-link').click();
  await expect(page.locator('#destination')).toContainText('Blackpine Works');
  await page.evaluate(()=>{
    const create=window.DeadCurrent.create;
    window.DeadCurrent.create=async(...args)=>{
      const api=await create(...args);
      window.currentPage=()=>api.dcPage();
      return api;
    };
    window.prints=[];
    const gl=WebGL2RenderingContext.prototype,upload=gl.texImage2D;
    gl.texImage2D=function(...args){
      if(args[3]===1600 && args[4]===1664) {
        const data=args[8];
        window.prints.push(Array.from({length:32},(_,i)=>data[(i+1)*55931*4]));
      }
      return upload.apply(this,args);
    };
  });
  const at=async n=>{
    await page.waitForFunction(k=>window.currentPage?.()===k || document.getElementById('error').textContent,n);
    await expect(page.locator('#error')).toHaveText('');
  };
  const key=async(code,n)=>{await page.keyboard.press(code);await at(n);};
  await page.locator('#launch').click();
  await at(0);
  expect(await page.evaluate(()=>window.prints)).toEqual([]);
  // Sample the RGB upload against the real indexed sheet, independent of
  // gamma, interpolation, scene quality and the runner's starting point.
  const expected=[];
  for(const area of ['blackpine','highcross','blackpine','highcross','blackpine']){
    await key(expected.length?'ArrowRight':'m',16);
    const image=require('node:zlib').gunzipSync(fs.readFileSync(path.join(root,'play/data/'+area+'-map.bin.gz')));
    expected.push(Array.from({length:32},(_,i)=>image[image[768+(i+1)*55931]*3]));
    await page.waitForFunction(n=>window.prints.length>=n || document.getElementById('error').textContent,expected.length);
    expect(await page.evaluate(()=>window.prints)).toEqual(expected);
  }
  await key('Escape',0);
  await key('Enter',2);
  await key('m',16);
  await key('m',2);
  await key('Enter',1);
  await key('m',16);
  await page.waitForFunction(()=>!document.pointerLockElement);
  await key('f',16);
  const box=await page.locator('#game').boundingBox();
  const move=(x,y)=>page.mouse.move(box.x+x*box.height/720,box.y+y*box.height/720);
  await move(426,330);await page.mouse.wheel(0,-100);
  await page.mouse.down();await move(350,210);await page.mouse.up();
  await shot(page,'blackpine-map-detail');
  await key('Home',16);
  await move(833,206);await page.mouse.down();await page.mouse.up();
  await shot(page,'blackpine-exit');
  await move(853,670);await page.mouse.down();await page.mouse.up();
  await at(1);
  expect(await page.evaluate(()=>window.prints)).toEqual(expected);
  expect(await page.evaluate(()=>document.getElementById('game').getContext('webgl2').getError())).toBe(0);
});

test('ending a raid renders the report and allows another deployment',async({page})=>{
  // Repeat each mesh upload in the same WebGL context.
  page.setDefaultTimeout(40000);
  test.setTimeout(420000);
  await page.setViewportSize({width:1024,height:680});
  await page.goto(base+'play/index.html');
  // Observe the real page enum without adding any test hooks to the game.
  await page.evaluate(()=>{
    const create=window.DeadCurrent.create;
    window.DeadCurrent.create=async(...args)=>{
      const api=await create(...args);
      window.currentPage=()=>api.dcPage();
      return api;
    };
  });
  const at=async expected=>{
    await page.waitForFunction(n=>window.currentPage?.()===n || document.getElementById('error').textContent,expected);
    await expect(page.locator('#error')).toHaveText('');
    await expect(page.locator('#game')).toBeVisible();
  };
  const click=async(x,y)=>{
    const box=await page.locator('#game').boundingBox();
    await page.mouse.click(box.x+x*box.height/720,box.y+y*box.height/720);
  };
  const binary=page.waitForRequest(r=>new URL(r.url()).pathname.endsWith('/dead-current.wasm'));
  const reaction=page.waitForRequest(r=>new URL(r.url()).pathname.endsWith('/data/retch.dca'));
  await page.locator('#launch').click(); await at(0);
  const manifest=JSON.parse(fs.readFileSync(path.join(root,'play/manifest.json'),'utf8'));
  expect(new URL((await binary).url()).searchParams.get('v')).toBe(manifest.find(f=>f.path==='dead-current.wasm').sha256);
  expect(new URL((await reaction).url()).searchParams.get('v')).toBe(manifest.find(f=>f.path==='data/retch.dca').sha256);
  await page.keyboard.press('Enter'); await at(2);
  await page.keyboard.press('Enter'); await at(1);
  await page.keyboard.press('h'); await at(3);
  await page.waitForFunction(()=>!document.pointerLockElement);
  await click(145,605); await at(8);
  await click(145,309); await at(15);
  await page.setViewportSize({width:1152,height:725});
  await page.evaluate(()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve()))));
  await at(15);
  await shot(page,'raid-report');
  await page.keyboard.press('Enter'); await at(0);
  await page.keyboard.press('Enter'); await at(2);
  await page.keyboard.press('Enter'); await at(1);
  await page.evaluate(()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve()))));
  await shot(page,'redeployed');
  // Cycle back and forth between districts, checking
  // the actual briefing and first-person draw at each mesh change.
  for(const district of ['blackpine','highcross','blackpine','highcross']){
    await page.keyboard.press('h'); await at(3);
    await page.waitForFunction(()=>!document.pointerLockElement);
    await click(145,605); await at(8);
    await click(145,309); await at(15);
    await page.keyboard.press('Enter'); await at(0);
    await page.keyboard.press('Enter'); await at(2);
    await page.keyboard.press('ArrowRight'); await at(2);
    await page.waitForTimeout(600);
    await shot(page,'selector-'+district);
    await page.keyboard.press('Enter'); await at(1);
    await page.waitForTimeout(800);
    await shot(page,'raid-'+district);
    expect(await page.evaluate(()=>document.getElementById('game').getContext('webgl2').getError())).toEqual(0);
  }
});

test('local preview opens offline and accepts a click after resize',async({page})=>{
  // SwiftShader compiles the complete district shaders on first draw.
  page.setDefaultTimeout(40000);
  test.setTimeout(240000);
  const url=require('node:url').pathToFileURL(path.join(root,'play/index.html')).href;
  test.skip(!fs.existsSync(path.resolve(root,'../build/web/offline.js')),'Create offline archive using tools/site/package.py');
  await page.setViewportSize({width:980,height:613});
  await page.goto(url);
  await page.locator('#launch').click();
  await page.waitForFunction(()=>!document.getElementById('game').hidden||document.getElementById('error').textContent.length>0);
  expect(await page.locator('#error').textContent()).toBe('');
  await page.setViewportSize({width:1072,height:761});
  await page.waitForTimeout(400);
  const rect=await page.locator('#game').boundingBox();
  await page.mouse.click(rect.x+rect.height*(445/720),rect.y+rect.height*(665/720));
  await page.waitForTimeout(580);
  await shot(page,'local-archive');
  await expect(page.locator('#game')).toBeVisible();
  await page.locator('#guide').click();
  await expect(page.locator('#controls')).toBeVisible();
  await expect(page.locator('#controls')).toContainText('Mara / Supplies');
  await expect(page.locator('#controls')).toContainText('Open the district map');
  await expect(page.locator('#controls a',{hasText:'ElevenLabs'})).toHaveAttribute('href','https://elevenlabs.io');
  await page.keyboard.press('Escape');
  await expect(page.locator('#controls')).toBeHidden();
  await expect(page.locator('#game')).toBeFocused();

  // Keep the live canvas when visiting another tool, including from disk.
  const session=await page.locator('#game').elementHandle();
  const tab=page.context().waitForEvent('page');
  await page.click('#nav .to-atlas');
  const atlas=await tab;
  await expect(atlas.locator('#district')).toBeVisible();
  await atlas.close();
  await page.bringToFront();
  await page.click('.to-play');
  await expect(page).toHaveURL(url);
  expect(await session.evaluate(el=>el===document.activeElement)).toBe(true);
  const full=page.locator('#full');
  if(await full.isVisible()){
    // Resizing the software WebGL framebuffer can span several seconds.
    // Observe the browser transition before checking the controls it updates.
    const toggle=async enter=>{
      await page.evaluate(()=>{
        window.fullscreenChanged=new Promise(resolve=>{
          document.addEventListener('fullscreenchange',()=>resolve(document.fullscreenElement?.id??null),{once:true});
        });
      });
      await full.click();
      expect(await page.evaluate(()=>window.fullscreenChanged)).toBe(enter?'player':null);
      await expect(full).toHaveAccessibleName(enter?'Leave fullscreen':'Enter fullscreen');
    };
    await toggle(true);
    await expect(page.locator('.site-bar')).toBeHidden();
    await expect(page.locator('.playbar')).toBeVisible();
    await toggle(false);
    await expect(page.locator('.site-bar')).toBeVisible();
    await expect(page.locator('#game')).toBeFocused();
  }
});

test('Social cards use the site title and original district art', async ({page})=>{
  await page.setViewportSize({width:1200,height:630});
  fs.mkdirSync(results,{recursive:true});
  for (const [play,key,art,ribbon] of [
    [false,'floodplain','floodline','First-person extraction horror'],
    [true,'solo-raid','vespers','Play the solo preview']
  ]) {
    const html=fs.readFileSync(path.join(root,play?'play':'','index.html'),'utf8');
    expect(html).toContain('name="twitter:card" content="summary_large_image"');
    expect(html).toContain('property="og:image" content="https://orderandchaos-mkii.github.io/dead-current/media/'+key+'.jpg"');
    // Rebuild the share artwork with the same CSS fonts and vector lettering
    // as the site. Only the two exported JPEGs ship to Pages.
    await page.setContent(`<!doctype html><html lang="en"><head><base href="${base}">
      <link rel="stylesheet" href="style.css"><style>
      body{margin:0;width:1200px;height:630px;overflow:hidden;background:
        linear-gradient(90deg,#050810f7 0%,#080d17b3 29%,#080d1700 64%),
        url(media/${art}.webp) 50% 45%/cover}
      main{position:absolute;left:68px;top:155px}
      #brand{display:block;width:580px}
      aside{font:700 22px/1 var(--mono);letter-spacing:.09em;display:flex;align-items:center;
        gap:17px;text-transform:uppercase;color:var(--mint);margin:31px 0 0 8px}
      aside:before{content:"";width:44px;height:5px;background:var(--hot)}
      </style></head><body><main><img id="brand" src="media/title.svg" alt="Dead Current">
      <aside>${ribbon}</aside></main></body></html>`);
    await page.evaluate(()=>document.fonts.ready);
    expect(await page.locator('#brand').evaluate(e=>e.naturalWidth)).toBeGreaterThan(0);
    await page.screenshot({path:path.join(results,key+'.jpg'),quality:92});
  }
});

test('archived browser game bookmarks open Highcross and avoid preloading a raid',async({page})=>{
  const requested=[]
  page.on('request',r=>requested.push(r.url()))
  for(const name of ['switchyard','breakwater','meridian','meridian-ward','unknown']){
    await page.goto(base+'play/index.html?map='+name)
    await expect(page.locator('#destination')).toContainText('Highcross')
    await expect(page.locator('#launch')).toBeVisible()
  }
  expect(requested.filter(url=>url.includes('/play/data/')||url.endsWith('.wasm'))).toEqual([])
})
