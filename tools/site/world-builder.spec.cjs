const {test,expect,base,path,fs,root,results,serve,shot}=require('./serve-pages.cjs');
const {pathToFileURL}=require('node:url');
serve();
const url=base+'world-builder/index.html';
test('watch both cuts, jump to every chapter and switch with captions enabled',async({page})=>{
  const movies=[];
  page.on('request',r=>{if(r.url().endsWith('.mp4'))movies.push(r.url());});
  await page.goto(url);
  const video=page.locator('video');
  const format=page.locator('#formats button');
  const buttons=page.locator('#chapters button');
  await expect(video).toHaveAttribute('preload','none');
  await format.last().click();
  await format.first().click();
  expect(movies).toEqual([]);
  for(const i of [0,1]){
    await format.nth(i).click();
    await expect(format.nth(i)).toHaveAttribute('aria-pressed','true');
    const stem='world-studio'+(i?'-short':'');
    await expect(page.locator('#save-film')).toHaveAttribute('href',stem+'.mp4');
    await expect(video).toHaveAttribute('poster',stem+'.webp');
    await expect(video.locator('track')).toHaveAttribute('src',stem+'.vtt');
    await expect(page.locator('#start-film')).toBeVisible();
    expect(await video.evaluate(v=>v.paused)).toBe(true);
    if(!i)await page.locator('#start-film').click();
    else await buttons.last().click();
    await expect.poll(()=>video.evaluate(v=>v.readyState)).toBeGreaterThan(1);
    await expect.poll(()=>video.evaluate(v=>v.paused)).toBe(false);
    await expect(page.locator('#start-film')).toBeHidden();
    expect(await video.evaluate(v=>[v.videoWidth,v.videoHeight,v.duration,v.controls])).toEqual(i?[720,1280,24,true]:[1280,720,44,true]);
    if(i)expect(await video.evaluate(v=>v.currentTime)).toBeGreaterThanOrEqual(17);
    else await video.evaluate(v=>v.textTracks[0].mode='showing');
    await expect.poll(()=>video.evaluate(v=>v.textTracks[0].mode)).toBe('showing');
    await expect.poll(()=>video.evaluate(v=>v.textTracks[0].cues?.length)).toBe(i?14:18);
    const starts=i?[0,4.5,8.2,13.5,15,17]:[0,6,12,22,25,30];
    for(const [j,second] of starts.entries()){
      const b=buttons.nth(j);
      await b.click();
      await expect(b).toHaveAttribute('aria-current','time');
      await expect.poll(()=>video.evaluate(v=>v.currentTime)).toBeGreaterThan(second);
      expect(await video.evaluate(v=>v.currentTime)).toBeLessThan(second+1.4);
    }
    await video.evaluate(v=>v.pause());
    await expect.poll(()=>video.evaluate(v=>v.textTracks[0].activeCues?.[0]?.text||'')).toContain(i?'Wind sweeps':'beat falls');
    await shot(page,'builder-caption-'+i);
    await expect(page.locator('#save-film')).toHaveAttribute('download','Dead-Current-World-Studio'+(i?'-Vertical':'')+'.mp4');
  }
  await expect(page.locator('#film-message')).toBeEmpty();
});
test('all three comparisons switch between matching plates with pointer and keyboard',async({page})=>{
  await page.goto(url);
  const buttons=page.locator('#studies button');
  const split=page.locator('#split');
  for(const [i,pair] of [['roads','buildings'],['roof','benches'],['day','night']].entries()){
    await buttons.nth(i).click();
    await expect(buttons.nth(i)).toHaveAttribute('aria-pressed','true');
    for(const [n,id] of ['before','after'].entries()){
      const image=page.locator('#'+id);
      await expect(image).toHaveAttribute('src',pair[n]+'.webp');
      await expect.poll(()=>image.evaluate(el=>el.naturalWidth)).toBe(1440);
    }
    await split.focus();
    await page.keyboard.press('Home');
    await expect(split).toHaveValue('0');
    await page.keyboard.press('End');
    await expect(split).toHaveValue('100');
    const box=await split.boundingBox();
    await page.mouse.move(box.x+box.width-5,box.y+box.height/2);
    await page.mouse.down();
    await page.mouse.move(box.x+box.width*.41,box.y+box.height/2,{steps:4});
    await page.mouse.up();
    expect(Math.abs(Number(await split.inputValue())-41)).toBeLessThan(2);
    await page.locator('#district').evaluate(el=>el.scrollIntoView());
    await shot(page,'builder-study-'+i);
  }
});
test('the local copy plays with captions when disconnected',async({page,context})=>{
  await context.setOffline(true);
  await page.goto(pathToFileURL(path.join(root,'world-builder/index.html')).href);
  for(const i of [0,1]){
    await page.locator('#formats button').nth(i).click();
    await page.locator('#start-film').click();
    const video=page.locator('video');
    await video.evaluate(v=>v.textTracks[0].mode='showing');
    await expect.poll(()=>video.evaluate(v=>v.currentTime)).toBeGreaterThan(.01);
    await expect.poll(()=>video.evaluate(v=>v.textTracks[0].cues?.length)).toBe(i?14:18);
    const stem='world-studio'+(i?'-short':'');
    const link=page.locator('#save-film');
    await expect(link).toHaveAttribute('target','_blank');
    await expect(link).toHaveAttribute('href',stem+'.mp4');
    expect(fs.statSync(path.join(root,'world-builder',stem+'.mp4')).size).toBeGreaterThan(1e6);
  }
});
test('the film and comparisons fit portrait, landscape and desktop displays',async({page})=>{
  await page.goto(url);
  for(const [width,height] of [[1440,900],[1024,768],[921,630],[768,1024],[820,385],[570,840],[390,844],[320,568]]){
    await page.setViewportSize({width,height});
    for(const index of [0,1]){
      await page.locator('#formats button').nth(index).click();
      await page.evaluate(()=>{window.scrollTo(0,0);return document.fonts.ready;});
      const issues=await page.evaluate(()=>[...document.querySelectorAll('main button,main a,main video,main h1,#film,#district,.maps')].filter(el=>{
        const r=el.getBoundingClientRect();
        return r.left<-.5||r.right>innerWidth+.5||el.scrollWidth>el.clientWidth+1;
      }).map(el=>el.id||el.innerText));
      expect(issues,'width '+width+', cut '+index).toEqual([]);
      if([1440,1024,768,390,320].includes(width)){
        await page.screenshot({path:path.join(results,'builder-'+width+'-'+index+'.png'),fullPage:true,animations:'disabled'});
      }
    }
  }
});
