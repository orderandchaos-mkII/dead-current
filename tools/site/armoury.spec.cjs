const {test,expect,base,serve,shot}=require('./serve-pages.cjs');
serve();

test('a fitted coil converts magazine energy in the sampler, 3D builder and shared link',async({page})=>{
  await page.goto(base+'index.html#gear');
  await page.locator('#frames button').first().click();
  await page.locator('#sockets [data-part="108"]').click();
  await expect(page.locator('#stats')).toContainText('Shots18 / 12 E');
  await expect(page.locator('#constraint')).toContainText('Workbench');
  await page.locator('#sockets [data-part="104"]').click();
  await expect(page.locator('#stats')).toContainText('Shots27 / 18 E');
  await page.locator('#sockets [data-part="109"]').click();
  await expect(page.locator('#stats')).toContainText('Shots12 / 18 E');
  await page.locator('#sockets [data-part="104"]').locator('..').locator('[data-part="-1"]').click();
  await page.locator('#sockets [data-part="108"]').click();
  await expect(page.locator('#build-3d')).toHaveAttribute('href',/\.108$/);
  await page.click('#build-3d');
  await expect(page.locator('#stage')).toHaveAttribute('data-source','mesh');
  const rounds=page.locator('#rounds'),coil=page.locator('#sockets [data-slot="10"]');
  await expect(coil).toContainText('Dusk');
  await expect(rounds).toHaveText('18 / 18');
  await coil.click();
  await expect(page.locator('#slotName')).toHaveText('Coil · Bench');
  await page.click('#parts [data-part="109"]');
  await expect(rounds).toHaveText('08 / 08');
  const report=page.waitForResponse(r=>r.url().endsWith('lumen-redlinecoil.mp3')&&r.ok());
  await page.click('#fire');
  await report;
  await expect(rounds).toHaveText('07 / 08');
  await page.click('#sockets [data-slot="9"]');
  await page.click('#parts [data-part="104"]');
  await expect(rounds).toHaveText('12 / 12');
  await expect(page).toHaveURL(/\.104\.109$/);
  await page.reload();
  await expect(coil).toContainText('Redline');
  await expect(rounds).toHaveText('12 / 12');
  await coil.click();
  await page.click('#parts [data-part="108"]');
  await expect(rounds).toHaveText('27 / 27');
  await shot(page,'armoury-coil');
  await page.click('#sockets [data-slot="0"]');
  await expect(page.locator('#slotName')).toHaveText('Sight · Field');
  await page.click('#parts [data-part="13"]');
  await page.click('#sockets [data-slot="3"]');
  await page.click('#parts [data-part="20"]');
  await page.click('#sockets [data-slot="0"]');
  await expect(page.locator('#slotName')).toHaveText('Sight · Bench');
});

test('a legacy link still opens the same weapon and the flash film plays only on request',async({page})=>{
  const filmRequests=[];
  page.on('request',r=>{if(r.url().endsWith('lumen-fittings.mp4'))filmRequests.push(r.url());});
  await page.goto(base+'armoury/index.html#v1.39.50.0.0.0.0.0.0.0.0.0.104');
  await expect(page.locator('#stage')).toHaveAttribute('data-source','mesh');
  await expect(page.locator('#rounds')).toHaveText('18 / 18');
  await expect(page.locator('#stats')).toContainText('ADS time');
  await expect(page.locator('#stats')).toContainText('Aim sway');
  await expect(page.locator('#stats')).toContainText('Flash');
  await page.locator('#distance').evaluate(el=>{el.value='10';el.dispatchEvent(new Event('input'));});
  await expect(page.locator('#hip-pattern strong')).toHaveText('52 cm');
  await page.click('#pin');
  await page.click('#sockets [data-slot="4"]');
  await page.click('#parts [data-part="86"]');
  await expect(page.locator('#hip-pattern strong')).toHaveText('34.3 cm');
  await expect(page.locator('#hip-pattern .reference')).toContainText('52 cm');
  const url=page.url();
  await page.setViewportSize({width:375,height:720});
  expect(filmRequests).toEqual([]);
  await page.getByRole('button',{name:/Compare muzzle flash/}).click();
  const video=page.locator('#modal video');
  await expect.poll(()=>video.evaluate(el=>el.currentTime),{timeout:15000}).toBeGreaterThan(.04);
  const data=await video.evaluate(el=>[el.duration,el.textTracks[0].cues.length,el.getBoundingClientRect().right]);
  expect(data.slice(0,2)).toEqual([15,6]);
  expect(data[2]).toBeLessThanOrEqual(375);
  await page.keyboard.press('Escape');
  await expect(video).toHaveCount(0);
  await expect(page).toHaveURL(url);
  await expect(page.locator('#rounds')).toHaveText('18 / 18');
});

test('the sampler keeps the magazine through 3D inspection, saving, sharing and reload',async({page})=>{
  await page.goto(base+'index.html#gear');
  await page.locator('#frames button').nth(2).click();
  await page.locator('#sockets [data-part="106"]').click();
  await page.click('#build-3d');
  await expect(page.locator('#frames [data-frame="41"]')).toHaveAttribute('aria-pressed','true');
  await expect(page.locator('#sockets [data-slot="9"]')).toContainText('Heel');
  await expect(page.locator('#loads [data-load="52"]')).toHaveAttribute('aria-pressed','true');
  await expect(page.locator('#stage canvas')).toBeVisible();
  await expect(page.locator('#stage')).toHaveAttribute('data-source','mesh');
  await page.click('#save');
  await page.locator('#title').fill('Night shift');
  await page.click('#titleForm button');
  await expect(page.locator('#savedCount')).toHaveText('1');
  const shared=page.url();
  expect(shared).toContain('.106');
  await page.reload();
  await expect(page.locator('#sockets [data-slot="9"]')).toContainText('Heel');
  await expect(page.locator('#savedCount')).toHaveText('1');
  await page.click('#fire');
  const loaded=page.waitForResponse(r=>r.url().endsWith('reload-kite.mp3')&&r.ok());
  await page.click('#reload');
  await loaded;
  await expect(page.locator('#rounds')).toHaveText('12 / 12');
  await shot(page,'armoury-transfer');
  await page.click('[data-page="wiring"]');
  await expect(page.locator('[data-node="106"]').first()).toBeVisible();
});

test('the rear-feed Shrike separates the spool and returns the fitting pins to the fitted view',async({page})=>{
  const url=base+'armoury/index.html#v1.72.96.0.80.0.0.0.0.89.0.0.103.0';
  await page.goto(url);
  await expect(page.locator('#stage')).toHaveAttribute('data-source','mesh');
  await expect(page.locator('#sockets [data-slot="6"]')).toContainText('Rake');
  await expect(page.locator('#sockets [data-slot="9"]')).toContainText('Pull tab');
  const pins=()=>page.locator('#stage').evaluate(el=>{
    const buttons=el.querySelectorAll('.sockets button[data-slot]');
    const ends=el.querySelectorAll('.leads circle');
    return Object.fromEntries([...ends].map((c,i)=>[buttons[i].dataset.slot,
      ['cx','cy'].map(k=>Math.round(Number(c.getAttribute(k))))]));
  });
  await expect(page.locator('#stage .leads circle')).toHaveCount(11);
  const fitted=await pins();
  expect(await page.locator('#sockets .lowered button').evaluateAll(els=>els.map(e=>Number(e.dataset.slot)))).toEqual([2,6,5,1,9]);
  await page.click('#sockets [data-slot="9"]');
  await expect(page.locator('#slotNo')).toContainText('Rear well');
  expect(fitted[6][0]).toBeLessThan(fitted[5][0]);
  expect(fitted[5][0]).toBeLessThan(fitted[9][0]);
  await page.click('#explode');
  await expect.poll(async()=> (await pins())[9][1]).toBeGreaterThan(fitted[9][1]);
  await page.click('#explode');
  await expect.poll(pins).toEqual(fitted);
  await expect(page).toHaveURL(url);
});

test('hands follow the foregrip, stay out of the exploded view and leave the build alone',async({page})=>{
  const url=base+'armoury/index.html#v1.72.96.0.80.0.0.0.0.89.0.0.103.0';
  await page.goto(url);
  const stage=page.locator('#stage'),canvas=stage.locator('canvas');
  await expect(stage).toHaveAttribute('data-view','assembled');
  await page.click('#sockets [data-slot="6"]');
  await expect(page.locator('#slotNo')).toContainText('Lower rail');
  const bare=await canvas.screenshot();
  await page.click('#hands');
  await expect(stage).toHaveAttribute('data-view','hands');
  const held=await canvas.screenshot();
  expect(held.equals(bare)).toBe(false);
  await expect(page).toHaveURL(url);
  await expect(page.locator('#undo')).toBeDisabled();
  await page.hover('#parts [data-part="90"]');
  await expect(page.locator('#kind')).toContainText('Preview');
  await expect(stage).toHaveAttribute('data-view','hands');
  await expect(page).toHaveURL(url);
  await page.click('#parts [data-part="90"]');
  await expect(page.locator('#sockets [data-slot="6"]')).toContainText('Post');
  await page.click('#solo');
  await page.click('#explode');
  await expect(stage).toHaveAttribute('data-view','exploded');
  await expect(page.locator('#hands')).toHaveAttribute('aria-pressed','false');
  await page.click('#hands');
  await expect(stage).toHaveAttribute('data-view','hands');
  await expect(page.locator('#explode')).toHaveAttribute('aria-pressed','false');
  await page.click('#solo');
  await page.click('#undo');
  await expect(page).toHaveURL(url);
  await expect(page.locator('#sockets [data-slot="6"]')).toContainText('Rake');
});

test('an interrupted separation completes on the next frame after a stall',async({page})=>{
  await page.clock.install();
  await page.emulateMedia({reducedMotion:'no-preference'});
  await page.goto(base+'armoury/index.html#v1.72.96.0.80.0.0.0.0.89.0.0.103.0');
  const stage=page.locator('#stage');
  await expect(stage).toHaveAttribute('data-view','assembled');
  await page.clock.pauseAt(new Date(await page.evaluate(()=>Date.now())+500));
  await page.locator('#explode').evaluate(el=>el.click());
  await page.clock.runFor(96);
  await expect(stage).toHaveAttribute('data-view','exploded');
  await page.locator('#hands').evaluate(el=>el.click());
  await page.clock.fastForward(500);
  await expect(stage).toHaveAttribute('data-view','hands');
  await expect(page.locator('#undo')).toBeDisabled();
});

test('a missing 3D pack leaves usable fittings and no dead view controls',async({page})=>{
  await page.route('**/armoury/rig/**',r=>r.fulfill({contentType:'application/javascript',body:'// no rig registered'}));
  await page.goto(base+'armoury/index.html#v1.72.96.0.80.0.0.0.0.89.0.0.103.0');
  await expect(page.locator('#stage .still svg')).toBeVisible();
  await expect(page.locator('#hands')).toBeHidden();
  await expect(page.locator('#explode')).toBeHidden();
  await page.click('#sockets [data-slot="6"]');
  await page.click('#parts [data-part="90"]');
  await expect(page.locator('#stage .still image[href$="shrike--post.webp"]')).toHaveCount(1);
});

test.describe('Armoury on a phone',()=>{
  test.use({hasTouch:true,isMobile:true,viewport:{width:393,height:852},deviceScaleFactor:3});
  test('pinch and slide keep the same point between the fingers without editing the build',async({page})=>{
    const url=base+'armoury/index.html#v1.72.96.0.80.0.0.0.0.89.0.0.103.0';
    await page.goto(url);
    const stage=page.locator('#stage'),canvas=stage.locator('canvas');
    await expect(stage).toHaveAttribute('data-source','mesh');
    await page.locator('#hands').tap();
    await expect(stage).toHaveAttribute('data-view','hands');
    await canvas.scrollIntoViewIfNeeded();
    const box=await canvas.boundingBox();
    const x=box.x+box.width/2+28,y=box.y+box.height/2;
    const session=await page.context().newCDPSession(page);
    const touch=(type,cx,cy,span)=>session.send('Input.dispatchTouchEvent',{
      type,touchPoints:type==='touchEnd'?[]:[{x:cx-span,y:cy,id:1},{x:cx+span,y:cy,id:2}]
    });
    // Recover the projected displacement of the original centre from the
    // active shader. This also catches accidental rotation on a second tap.
    const camera=()=>canvas.evaluate(async el=>{
      await new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)));
      const gl=el.getContext('webgl'),p=gl.getParameter(gl.CURRENT_PROGRAM);
      const u=k=>Array.from(gl.getUniform(p,gl.getUniformLocation(p,k)));
      return {spin:u('spin'),fit:u('fit'),pivot:u('pivot')};
    });
    const start=await camera();
    await touch('touchStart',x,y,32);
    await touch('touchMove',x,y,64);
    await touch('touchMove',x-35,y+22,64);
    await touch('touchEnd');
    const end=await camera();
    expect(end.spin).toEqual(start.spin);
    expect(end.fit[0]/start.fit[0]).toBeCloseTo(2,1);
    const shift=i=>start.pivot.reduce((sum,v,j)=>sum+(v-end.pivot[j])*end.spin[3*j+i],0)*end.fit[i]/2;
    expect(Math.abs(shift(0)*box.width+63)).toBeLessThan(2);
    expect(Math.abs(-shift(1)*box.height-22)).toBeLessThan(2);
    await page.locator('#home').tap();
    expect(await camera()).toEqual(start);
    await expect(page).toHaveURL(url);
  });
  test('a cold-load tap opens the requested tab and preserves the linked weapon',async({page})=>{
    const build='#v1.41.101.78.0.17.84.86.87.0.0.0.0.0';
    let release;
    const blocked=new Promise(resolve=>{release=resolve;});
    await page.route('**/bench.js*',async route=>{await blocked;await route.fallback();});
    const url=base+'armoury/index.html'+build;
    await page.goto(url,{waitUntil:'commit'});
    const tabs=page.locator('#bench-tabs');
    try{
      await tabs.getByText('Saved').tap();
      await tabs.getByText('Compatibility').tap();
      await expect(tabs.locator('[aria-current]')).toHaveText('Compatibility');
      await expect(page.locator('#opening-tab')).toBeVisible();
      await expect(page.locator('#bench')).toBeHidden();
      await expect(page).toHaveURL(url);
    }finally{release();}
    await page.waitForLoadState('domcontentloaded');
    await expect(page.locator('#opening-tab')).toBeHidden();
    await expect(page.locator('#wiring [data-node]').first()).toBeVisible();
    await expect(page).toHaveURL(url);
    await tabs.getByText('Workbench').tap();
    await expect(page.locator('#frames [data-frame="41"]')).toHaveAttribute('aria-pressed','true');
    await expect(page.locator('#stage')).toHaveAttribute('data-source','mesh');
    await page.locator('#hands').tap();
    await expect(page.locator('#stage')).toHaveAttribute('data-view','hands');
    await page.locator('#mobileMounts [data-slot="9"]').tap();
    await expect(page.locator('#slotNo')).toContainText('Grip well');
    await page.locator('#parts [data-part="106"]').tap();
    await expect(page.locator('#mobileMounts [data-slot="9"]')).toContainText('Heel');
    await expect(page.locator('#stage')).toHaveAttribute('data-view','hands');
    await expect(page.locator('#mobileMounts [data-slot="6"]')).toHaveCount(0);
    for(const width of [393,320]){
      await page.setViewportSize({width,height:852});
      expect(await page.locator('.transport').evaluate(e=>e.scrollWidth<=e.clientWidth)).toBe(true);
    }
  });
});
