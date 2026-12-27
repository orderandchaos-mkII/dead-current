const {pathToFileURL}=require('node:url');
const {test,expect,base,serve,shot,root,path}=require('./serve-pages.cjs');
serve();

async function playing(player,duration){
  await expect.poll(()=>player.evaluate(v=>v.currentTime)).toBeGreaterThan(0);
  await expect.poll(()=>player.evaluate(v=>v.duration)).toBe(duration);
  await expect(player).toHaveJSProperty('controls',true);
  await expect(player).toHaveJSProperty('playsInline',true);
  await expect(player).toHaveJSProperty('paused',false);
}
async function cue(player,time){
  await player.evaluate((v,t)=>{v.pause();v.currentTime=t;},time);
  await expect.poll(()=>player.evaluate(v=>!v.seeking&&v.readyState>=2)).toBe(true);
}
async function fits(page){
  const dialog=page.locator('#overdrive');
  await expect(dialog.locator('.od-close')).toBeInViewport({ratio:0.99});
  await expect(dialog.locator('video')).toBeInViewport({ratio:0.99});
  expect(await dialog.evaluate(d=>[d.scrollWidth-d.clientWidth,document.documentElement.scrollWidth-innerWidth])).toEqual([0,0]);
}
async function filmPosters(page){
  const posters=page.locator('#live-fire img');
  await expect(posters).toHaveCount(2);
  // Fragment navigation can finish before Chromium starts loading the lazy posters.
  await page.locator('#live-fire').scrollIntoViewIfNeeded();
  await expect.poll(()=>posters.evaluateAll(images=>images.map(img=>img.complete&&img.naturalWidth>0))).toEqual([true,true]);
  await posters.evaluateAll(images=>Promise.all(images.map(img=>img.decode())));
}

test('Media plays the night films and all nine clips on demand, sharing a single player',async({page})=>{
  const requests=new Set();
  const videos=base+'armoury/live-fire/';
  page.on('request',r=>{if(r.url().endsWith('.mp4'))requests.add(r.url());});
  await page.goto(base+'index.html#media');
  await filmPosters(page);
  await shot(page,'lf-media');
  expect([...requests]).toEqual([]);
  const dialog=page.locator('#overdrive'),video=dialog.locator('video');
  const poster=page.locator('[data-film="live-fire"]');
  await page.click('#sound');
  await poster.press('Enter');
  await playing(video,38.4);
  expect([...requests]).toEqual([videos+'live-fire.mp4']);
  await expect(page.locator('#music')).toHaveJSProperty('paused',true);
  await dialog.locator('.od-cc').click();
  const cues=async n=>expect.poll(()=>video.evaluate(v=>v.textTracks[0].cues?.length)).toBe(n);
  await cues(15);
  await cue(video,8.5);
  await fits(page);
  await shot(page,'lf-kite');
  await dialog.getByRole('button',{name:/Vertical/}).click();
  await playing(video,38.4);
  await cues(15);
  await expect(dialog.locator('.od-save')).toHaveAttribute('download','Dead-Current-Live-Fire-Vertical.mp4');
  await expect.poll(()=>video.evaluate(v=>[v.videoWidth,v.videoHeight])).toEqual([720,1280]);
  await fits(page);
  await dialog.getByRole('button',{name:/Blackout/}).click();
  await playing(video,33.4);
  await cues(9);
  const clips=dialog.locator('.od-builds a');
  await expect(clips).toHaveCount(9);
  for(const [i,key] of ['vesper','lumen','kite','breaker','keel','morrow','shrike','toll','kiln-ox'].entries()){
    await clips.nth(i).click();
    await playing(video,4.8);
    await cues(1);
    await expect(dialog.locator('.od-save')).toHaveAttribute('href',videos+key+'.mp4');
    await expect(clips.nth(i)).toHaveAttribute('aria-current','true');
    await expect(dialog.locator('[aria-current]')).toHaveCount(1);
  }
  expect(requests.size).toBe(12);
  await page.keyboard.press('Escape');
  await expect(poster).toBeFocused();
  await expect(page.locator('#music')).toHaveJSProperty('paused',false);
  await expect(video).toHaveCount(0);
  await page.click('#media [data-overdrive]');
  await playing(video,40);
  await expect(dialog.locator('.od-builds a')).toHaveCount(8);
});

test('Blackout and vertical Live Fire fit phones, tablets and landscape screens',async({page})=>{
  await page.setViewportSize({width:390,height:844});
  await page.goto(base+'index.html#live-fire');
  await filmPosters(page);
  await shot(page,'lf-media-phone');
  await page.click('[data-film="blackout"]');
  const player=page.locator('#overdrive video');
  for(const vertical of [false,true]){
    if(vertical)await page.getByRole('button',{name:/Vertical/}).click();
    await playing(player,vertical?38.4:33.4);
    await cue(player,8.45);
    for(const [width,height] of [[390,844],[320,600],[680,330],[810,640],[950,700],[1100,625],[1440,900]]){
      await page.setViewportSize({width,height});
      await page.locator('#overdrive').evaluate(d=>d.scrollTop=0);
      await fits(page);
      if(width===390||width===1100)await shot(page,'lf-'+width+(vertical?'-vertical':'-blackout'));
    }
  }
});

test('the Armoury night clip follows the selected frame and keeps the build',async({page})=>{
  await page.goto(pathToFileURL(path.join(root,'armoury/index.html')).href);
  const link=page.locator('#night-clip');
  await expect(link).toHaveAttribute('href','live-fire/lumen.mp4');
  await page.locator('#frames [data-frame="41"]').click();
  const saved=page.url();
  await expect(link).toHaveAttribute('href','live-fire/kite.mp4');
  await shot(page,'lf-armoury');
  await link.click();
  const dialog=page.getByRole('dialog',{name:'Kite'});
  await playing(dialog.locator('video'),4.8);
  await expect(dialog.locator('[aria-current]')).toContainText('Station Avenue');
  await dialog.locator('.od-cc').click();
  await expect.poll(()=>dialog.locator('video').evaluate(v=>v.textTracks[0].cues?.[0]?.text)).toContain('pistol');
  await dialog.locator('.od-close').click();
  await expect(link).toBeFocused();
  await expect(page).toHaveURL(saved);
  await expect(page.locator('#undo')).toBeEnabled();
});

test('Overdrive is on demand, follows the cut, switches captions and hands audio back',async({page})=>{
  const movies=new Set();
  page.on('request',r=>{if(r.url().endsWith('.mp4'))movies.add(r.url());});
  await page.goto(base+'index.html#gear');
  await page.locator('#gear').evaluate(el=>el.scrollIntoView());
  const poster=page.locator('.od-poster');
  await poster.locator('img').evaluate(img=>img.decode());
  await shot(page,'overdrive-equipment');
  expect([...movies]).toEqual([]);
  const sound=page.locator('#music');
  await page.click('#sound');
  await expect(sound).toHaveJSProperty('paused',false);
  await poster.press('Enter');
  const dialog=page.getByRole('dialog',{name:'Overdrive'});
  const player=dialog.locator('video');
  await playing(player,40);
  await expect(sound).toHaveJSProperty('paused',true);
  expect([...movies]).toEqual([base+'armoury/overdrive.mp4']);
  await fits(page);
  await expect(dialog.locator('.od-builds a')).toHaveCount(8);
  await expect(dialog.locator('.od-save')).toHaveAttribute('download','Dead-Current-Overdrive.mp4');
  await dialog.locator('.od-cc').click();
  await expect.poll(()=>player.evaluate(v=>v.textTracks[0].cues?.length)).toBe(12);
  await cue(player,9.2);
  await expect(dialog.locator('[aria-current=time]')).toContainText('High Beam');
  await shot(page,'overdrive-full');
  await cue(player,33.8);
  await expect(dialog.locator('[aria-current=time]')).toHaveCount(0);
  await expect(dialog.locator('.od-demo')).toBeHidden();
  await cue(player,37);
  await expect(dialog.locator('.od-demo')).toBeVisible();
  await expect(dialog.locator('.od-demo')).toHaveAttribute('href',base+'play/index.html');
  await player.evaluate(v=>{v.muted=true;v.volume=0.35;});
  await dialog.getByRole('button',{name:/Vertical/}).click();
  await playing(player,24);
  await expect(dialog.locator('.od-demo')).toBeHidden();
  await fits(page);
  await expect(player).toHaveJSProperty('muted',true);
  await expect(player).toHaveJSProperty('volume',0.35);
  await expect(dialog.locator('.od-cc')).toHaveAttribute('aria-pressed','true');
  await expect.poll(()=>player.evaluate(v=>v.textTracks[0].cues?.length)).toBe(11);
  await expect(dialog.locator('.od-save')).toHaveAttribute('href',base+'armoury/overdrive-short.mp4');
  await cue(player,18.9);
  await expect(dialog.locator('[aria-current=time]')).toContainText('Double Take');
  await shot(page,'overdrive-vertical');
  await cue(player,22);
  await expect(dialog.locator('.od-demo')).toBeVisible();
  await page.keyboard.press('Escape');
  await expect(poster).toBeFocused();
  await expect(sound).toHaveJSProperty('paused',false);
  await expect(page.locator('#overdrive video')).toHaveCount(0);
  await page.click('#sound');
  await page.click('#media [data-overdrive]');
  await playing(player,40);
  await page.mouse.click(2,2);
  await expect(dialog).toBeHidden();
  await expect(sound).toHaveJSProperty('paused',true);
  await page.click('#media [data-trailer]');
  await expect(page.locator('#trailer')).toBeVisible();
  await page.keyboard.press('Escape');
});

test('every title card lines up with a valid, named 3D build in the Armoury',async({page})=>{
  await page.goto(base+'index.html#media');
  await page.click('#media [data-overdrive]');
  const player=page.locator('#overdrive video'),links=page.locator('.od-builds a');
  await playing(player,40);
  await player.evaluate(v=>{v.textTracks[0].mode='hidden';});
  await expect.poll(()=>player.evaluate(v=>v.textTracks[0].cues?.length)).toBe(12);
  for(let i=0;i<8;i++){
    await cue(player,8.7+3.2*i);
    await expect(links.nth(i)).toHaveAttribute('aria-current','time');
    const cueText=await player.evaluate(v=>v.textTracks[0].activeCues[0].text);
    const [frame,title]=await links.nth(i).evaluate(a=>[a.querySelector('b').textContent,a.querySelector('span').lastChild.textContent]);
    expect(cueText).toBe('['+frame+' fires]  '+title);
  }
  const cards=await links.evaluateAll(anchors=>anchors.map(a=>[a.href,a.querySelector('b').textContent,a.querySelector('span').lastChild.textContent]));
  await links.first().click();
  await expect(page).toHaveURL(cards[0][0]);
  await expect(page.locator('#modelName')).toContainText('High Beam');
  await expect(page.locator('#stage')).toHaveAttribute('data-source','mesh');
  expect(await page.evaluate(rows=>rows.map(([url])=>{
    const {build,title}=bench.parse(new URL(url).hash);
    return [new URL('#'+bench.code(build,title),location.href).href,bench.name(build.frame),title];
  }),cards)).toEqual(cards);
});

test('both edits and their controls fit narrow, tall and landscape windows',async({page})=>{
  await page.goto(base+'index.html#gear');
  await page.setViewportSize({width:390,height:844});
  await page.locator('#gear').evaluate(el=>el.scrollIntoView());
  await page.locator('.od-poster img').evaluate(img=>img.decode());
  await shot(page,'overdrive-gear-phone');
  await page.click('.od-poster');
  const player=page.locator('#overdrive video');
  for(const i of [0,1]){
    await page.locator('.od-cuts button').nth(i).click();
    await playing(player,i?24:40);
    await cue(player,i?6.9:12.7);
    for(const [width,height] of [[390,844],[320,600],[680,330],[810,640],[950,700],[1100,625],[1440,900]]){
      await page.setViewportSize({width,height});
      await page.locator('#overdrive').evaluate(d=>d.scrollTop=0);
      await fits(page);
      if(width<=680)await shot(page,'overdrive-'+width+'-'+i);
    }
  }
  await page.setViewportSize({width:320,height:600});
  await cue(player,22.2);
  await fits(page);
  await expect(page.locator('.od-demo')).toBeInViewport({ratio:.99});
  await page.click('.od-demo');
  await expect(page).toHaveURL(base+'play/index.html');
  await expect(page.locator('#launch')).toBeVisible();
});

test('the Armoury quiets a running reload without cancelling it or changing the build',async({page})=>{
  await page.addInitScript(()=>{
    const Player=window.Audio;
    window.Audio=class extends Player{
      constructor(url){super(url);window.lastCue=this;}
    };
  });
  await page.goto(base+'armoury/index.html');
  const before=page.url(),rounds=page.locator('#rounds'),full=await rounds.textContent();
  await page.click('#fire');
  await expect(rounds).not.toHaveText(full);
  await page.click('#reload');
  await expect(rounds).toHaveText('Reload…');
  await page.click('.subbar [data-overdrive]');
  await playing(page.locator('#overdrive video'),40);
  expect(await page.evaluate(()=>[lastCue.src.endsWith('reload-lumen.mp3'),lastCue.paused])).toEqual([true,true]);
  await expect(rounds).toHaveText(full);
  await page.click('.od-close');
  await expect(page).toHaveURL(before);
  await expect(page.locator('#fire')).toBeEnabled();
});

test.describe('Armoury on a phone',()=>{
  test.use({hasTouch:true,isMobile:true,viewport:{width:390,height:844}});
  test('watch offline, inspect a card and keep the unfinished build',async({page,context})=>{
    await page.goto(pathToFileURL(path.join(root,'armoury/index.html')).href);
    await page.locator('#frames [data-frame="41"]').tap();
    const saved=page.url();
    await expect(page.locator('#undo')).toBeEnabled();
    await page.locator('.toolbar [data-overdrive]').tap();
    const player=page.locator('#overdrive video');
    await playing(player,40);
    await page.locator('.od-cc').tap();
    await expect.poll(()=>player.evaluate(v=>v.textTracks[0].cues?.length)).toBe(12);
    await page.keyboard.press('Control+z');
    await expect(page).toHaveURL(saved);
    const opened=context.waitForEvent('page');
    await page.locator('.od-builds a').nth(4).tap();
    const build=await opened;
    await expect(build.locator('#modelName')).toContainText('Door Prize');
    await expect(build.locator('#stage')).toHaveAttribute('data-source','mesh');
    await build.close();
    await expect(player).toHaveJSProperty('paused',true);
    await page.locator('.od-close').tap();
    await expect(page).toHaveURL(saved);
    await expect(page.locator('#undo')).toBeEnabled();
    await expect(page.locator('#frames [data-frame="41"]')).toHaveAttribute('aria-pressed','true');
  });
});
