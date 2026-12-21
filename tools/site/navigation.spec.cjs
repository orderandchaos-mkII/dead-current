const {test,expect,base,serve,shot,path,results}=require('./serve-pages.cjs');
serve();
const pages=['','world-builder/','atlas/','armoury/','play/'];
for(const folder of pages){
  const name=folder.split('/')[0]||'home';
  test(name+' keeps local controls and all destinations in view',async({page})=>{
    await page.goto(base+folder+'index.html');
    await page.evaluate(()=>document.fonts.ready);
    const header=page.locator(folder==='play/'?'.playbar':'body > header');
    const menu=page.locator('#menu');
    const nav=page.locator('#nav');
    const problems=[];
    for(const width of [2560,1920,1600,1440,1280,1200,1199,1161,1160,1111,1060,1024,991,940,921,920,841,811,810,768,741,690,571,570,460,430,390,375,360,320]){
      const height=width<700?812:width<1024?590:900;
      await page.setViewportSize({width,height});
      const failures=await header.evaluate(h=>{
        const controls=[...h.querySelectorAll('a,button')].map(el=>({
          name:el.getAttribute('aria-label')||el.textContent.trim(),rect:el.getBoundingClientRect()
        })).filter(o=>o.rect.width>0);
        const r=h.getBoundingClientRect(),bad=[];
        if(h.scrollWidth>h.clientWidth+1||document.documentElement.scrollWidth>innerWidth+1)bad.push('page overflow');
        for(const [i,{name,rect}] of controls.entries()){
          if(rect.left<-.5||rect.right>innerWidth+.5||rect.bottom>r.bottom+.5)bad.push('clipped '+name);
          for(const other of controls.slice(i+1)){
            const b=other.rect;
            if(rect.left<b.right-.5&&b.left<rect.right-.5&&rect.top<b.bottom-.5&&b.top<rect.bottom-.5)
              bad.push(name+' overlaps '+other.name);
          }
        }
        return bad;
      });
      if(failures.length){
        const bounds=await page.evaluate(()=>[...document.body.querySelectorAll('*')].filter(el=>el.getBoundingClientRect().right>innerWidth+.5).slice(0,6).map(el=>[el.localName,el.className,el.id,el.getBoundingClientRect().right]));
        await shot(page,'nav-overflow-'+name+'-'+width);
        problems.push({width,failures,bounds});
      }
      if([1161,1200,768,570,320].includes(width))await header.screenshot({path:path.join(results,'header-'+name+'-'+width+'.png')});
      if([1440,390].includes(width)){
        await shot(page,'nav-'+name+'-'+width);
        if(await menu.isVisible()){
          await expect(nav).toBeHidden();
          await menu.click();
          await expect(nav).toBeInViewport({ratio:.99});
          await expect(nav.getByRole('link')).toHaveCount(10);
          await expect(nav.locator('.to-world-builder')).toBeInViewport({ratio:.99});
          await shot(page,'nav-open-'+name+'-'+width);
          await page.keyboard.press('Tab');
          await expect(nav.locator('a.to-home')).toBeFocused();
          await page.keyboard.press('Escape');
          await expect(menu).toBeFocused();
          await expect(nav).toBeHidden();
        }else{
          await expect(nav.locator('.to-world-builder')).toBeVisible();
          const game=page.locator('#game-menu');
          await game.click();
          await page.keyboard.press('Tab');
          await expect(nav.locator('a.to-home')).toBeFocused();
          await shot(page,'nav-open-'+name+'-'+width);
          await page.keyboard.press('Escape');
          await expect(game).toBeFocused();
          await expect(page.locator('#game-links')).toBeHidden();
        }
      }
    }
    expect(problems).toEqual([]);
  });
}

test('the homepage feature, tool menus and three explicit district links form a round trip',async({page})=>{
  await page.goto(base+'index.html');
  const feature=page.locator('.studio-teaser');
  await feature.scrollIntoViewIfNeeded();
  await expect.poll(()=>feature.locator('img').last().evaluate(el=>el.naturalWidth)).toBeGreaterThan(0);
  await shot(page,'feature-home');
  await feature.click();
  await expect(page).toHaveTitle('World Builder — Dead Current');
  for(const [i,district] of ['Switchyard','Breakwater','Meridian Ward'].entries()){
    await page.locator('.maps a').nth(i).click();
    await expect(page.locator('h1')).toHaveText(district);
    await page.click('#menu');
    await page.click('#nav .to-world-builder');
    await expect(page.locator('#headline')).toHaveText('World Builder');
  }
  await page.click('#game-menu');
  await page.click('main h1');
  await expect(page.locator('#game-menu')).toHaveAttribute('aria-expanded','false');
  await page.click('#game-menu');
  await page.click('#game-links a[href$="#archive"]');
  await expect(page).toHaveURL(base+'index.html#archive');
  await expect(page.locator('#archive h2')).toBeInViewport();
  await page.locator('header a[href="play/index.html"]').click();
  await expect(page.locator('#launch')).toBeVisible();
  await page.click('#menu');
  await page.click('#nav .to-home');
  await expect(page).toHaveURL(base+'index.html#overview');
});
test('return to a specific atlas pin and an unsaved build within this tab',async({page})=>{
  await page.goto(base+'atlas/index.html#map?district=M&pin=MN001');
  await expect(page.locator('#readout h2')).toContainText('Meridian Exchange');
  const pin=page.url();
  await page.click('#menu');
  await page.click('#nav .to-armoury');
  const kite=page.locator('#frames button[data-frame="41"]');
  await kite.click();
  await expect(kite).toHaveAttribute('aria-pressed','true');
  const build=page.url();
  await page.click('#menu');
  await page.click('#nav .to-world-builder');
  await page.click('#nav .to-atlas');
  await expect(page).toHaveURL(pin);
  await expect(page.locator('#readout h2')).toContainText('Meridian Exchange');
  await page.click('#menu');
  await page.click('#nav .to-armoury');
  await expect(page).toHaveURL(build);
  await expect(kite).toHaveAttribute('aria-pressed','true');
});
test('a small landscape screen can reach the last destination and resize an open menu',async({page})=>{
  await page.setViewportSize({width:672,height:320});
  await page.goto(base+'index.html');
  await page.click('#menu');
  await page.click('#nav .to-world-builder');
  await page.click('#menu');
  await page.setViewportSize({width:1140,height:680});
  await expect(page.locator('#menu')).toHaveAttribute('aria-expanded','false');
  await expect(page.locator('#game-links')).toBeHidden();
  await page.click('#game-menu');
  await page.setViewportSize({width:360,height:680});
  await expect(page.locator('#nav')).toBeHidden();
  await page.click('#menu');
  await page.click('#nav .to-atlas');
  await expect(page.locator('#district')).toBeVisible();
});

test('the homepage feature is legible on a narrow touch screen',async({browser})=>{
  const context=await browser.newContext({viewport:{width:360,height:710},hasTouch:true,isMobile:true,reducedMotion:'reduce'});
  // The static site can be used from disk without importing the game payload.
  const file=require('node:url').pathToFileURL(path.join(__dirname,'../../docs/index.html'));
  const mobile=await context.newPage();
  await mobile.goto(file.href);
  await mobile.locator('.studio-teaser').evaluate(el=>el.scrollIntoView({block:'center'}));
  await mobile.locator('.studio-teaser img').evaluateAll(photos=>Promise.all(photos.map(image=>image.decode())));
  await shot(mobile,'feature-touch');
  await mobile.locator('.studio-teaser').tap();
  await expect(mobile.locator('#headline')).toBeInViewport();
  await mobile.locator('#formats button').last().tap();
  await mobile.locator('#start-film').tap();
  await expect.poll(()=>mobile.locator('video').evaluate(v=>v.currentTime)).toBeGreaterThan(0);
  await mobile.locator('#menu').tap();
  await mobile.locator('#nav .to-home').tap();
  await expect(mobile.locator('.hero')).toBeInViewport();
  await context.close();
});
