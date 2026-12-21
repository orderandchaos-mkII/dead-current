const {test, expect} = require('../../site/node_modules/@playwright/test');
const {pathToFileURL} = require('node:url');
const path = require('node:path');
const root = path.resolve(__dirname, '../../..');
const work = path.resolve(root, 'build/overdrive');
const output = path.resolve(root, 'captures/local/overdrive');
const {builds, play} = require(path.join(work, 'lineup.json'));
const gallery = pathToFileURL(path.join(output, 'index.html')).href;

test('public Armoury resolves the 32 screen builds and the ten individual fittings', async ({page}) => {
  const errors = [];
  page.on('pageerror', e => errors.push(e.message));
  const visit = async (gun, config) => {
    await page.goto(config.url, { waitUntil: 'domcontentloaded' });
    await expect(page.locator('#frames [aria-pressed=true]')).toHaveAttribute('data-frame', String(gun.frame));
    const mag = String(config.stats.capacity).padStart(2, '0');
    await expect(page.locator('#rounds')).toHaveText(mag + ' / ' + mag);
    await expect(page.locator('#modelName')).toContainText(gun.name);
    if (config.id === 0) await expect(page.locator('#modelName')).toContainText(gun.title);
    await expect(page.locator('#loads [aria-pressed=true]')).toHaveAttribute('data-load', String(config.parts[10]));
    for (const {socket,part,id} of config.list) {
      if (socket === 'Rounds') continue;
      const mount = page.locator('#sockets [data-slot="'+config.parts.indexOf(id)+'"]');
      await expect(mount.locator('small')).toHaveText(socket);
      await expect(mount).toContainText(part);
    }
    await expect(page.locator('#stage')).toHaveAttribute('data-source','mesh');
    await expect.poll(() => page.url()).toBe(config.url);
  };
  for (const gun of builds) for (const look of gun.looks) await visit(gun, look);
  for (const step of builds[0].mounting) await visit(builds[0], step);
  await page.setViewportSize({width: 390, height: 844});
  await visit(builds[0], builds[0].looks[0]);
  await expect(page.locator('#stage canvas')).toBeVisible();
  await page.screenshot({path: path.join(work, 'phone-build.png')});
  await page.goto(play, {waitUntil: 'domcontentloaded'});
  await expect(page).toHaveTitle(/Dead Current/);
  await expect(page.locator('#start')).toBeVisible();
  expect(errors).toEqual([]);
});

test('offline screening room plays all four cuts, captions and loops', async ({page}) => {
  const errors = [];
  page.on('pageerror', e=>errors.push(e.message));
  await page.goto(gallery);
  await expect(page.locator('#cuts button')).toHaveCount(4);
  await expect(page.locator('.stack a')).toHaveCount(32);
  const links = await page.locator('.stack a').evaluateAll(a=>a.map(n=>n.href));
  expect(links).toEqual(builds.flatMap(g=>g.looks.map(l=>l.url)));
  await page.evaluate(()=>document.fonts.ready);
  await page.screenshot({path: path.join(work,'gallery-wide.png')});
  const sizes=[[1920,1080,40],[1080,1920,24],[1920,1080,15],[1080,1920,15]];
  for (let i=0;i<4;++i){
    await page.locator('.take').nth(i).click();
    const m=page.locator('#movie');
    const dim=await m.evaluate(async v=>{
      v.muted=true;
      await v.play(); v.textTracks[0].mode='hidden';
      const data=[v.videoWidth,v.videoHeight,v.duration];
      v.pause();return data;
    });
    expect(dim).toEqual(sizes[i]);
    await expect.poll(()=>m.evaluate(v=>v.textTracks[0].cues?.length||0)).toBeGreaterThanOrEqual(9);
  }
  for (const [w,h] of [[390,844],[320,640],[1024,768],[772,1024],[1440,900]]){
    await page.setViewportSize({width:w,height:h});
    expect(await page.evaluate(()=>document.documentElement.scrollWidth)).toBeLessThanOrEqual(w);
    if(w===390)await page.screenshot({path:path.join(work,'gallery-phone.png')});
  }
  for (const b of await page.locator('.figure').all()){
    await b.click();
    await expect(b).toHaveAttribute('aria-pressed','true');
    await expect.poll(()=>b.locator('video').evaluate(e=>e.currentTime)).toBeGreaterThan(0);
  }
  expect(await page.evaluate(()=>Array.from(document.querySelectorAll('video')).filter(v=>!v.paused).length)).toEqual(1);
  expect(errors).toEqual([]);
});
