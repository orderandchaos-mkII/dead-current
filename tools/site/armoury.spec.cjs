const {test,expect,base,serve,shot}=require('./serve-pages.cjs');
serve();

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

test.describe('Armoury on a phone',()=>{
  test.use({hasTouch:true,isMobile:true,viewport:{width:393,height:852},deviceScaleFactor:3});
  test('a cold-load tap opens the requested tab and preserves the linked weapon',async({page})=>{
    const build='#v1.41.101.78.0.17.84.86.87.0.0.0';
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
  });
});
