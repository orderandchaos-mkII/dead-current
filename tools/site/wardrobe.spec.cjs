const {test, expect, base, serve, shot} = require('./serve-pages.cjs');
serve();

test('solo character saves one outfit independently of voice, drops old layers and rejects locked styles', async ({page}) => {
  test.setTimeout(180000);
  page.setDefaultTimeout(45000);
  const start = async () => {
    await page.goto(base+'play/index.html');
    await page.locator('#launch').click();
    await page.waitForFunction(() => !document.getElementById('game').hidden || document.getElementById('error').textContent);
    await expect(page.locator('#error')).toHaveText('');
    await expect(page.locator('#game')).toBeFocused();
  };
  const press = async (...keys) => {
    for (const key of keys) await page.keyboard.press(key);
  };
  const looks = () => page.evaluate(() => {
    const data = atob(localStorage.getItem('dead-current:solo:profile.bin') || '');
    const tag = data.indexOf('WR02');
    if (!data.startsWith('DC17') || tag < 0) return [];
    // Sixteen 16-bit ownership masks and the most recent discovery
    // precede a single outfit of seven clothing and six appearance slots.
    const at = tag + 4 + 16*2 + 2;
    return Array.from(data.slice(at, at+13), value => value.charCodeAt(0));
  });
  const profile = () => page.evaluate(() => localStorage.getItem('dead-current:solo:profile.bin'));
  const saved = [1,1,1,0,0x11,1,1,0,0,0,0,0,0];
  await start();
  await press('w', 'ArrowRight', 'ArrowRight', 'f', 'c', 'z', 'd');
  await page.waitForTimeout(350);
  await shot(page,'wardrobe-close');
  await press('z', 'Tab', 'Tab');
  await page.setViewportSize({width:920,height:600});
  await page.waitForTimeout(350);
  await shot(page,'wardrobe-clothes');
  await press('Enter');
  await expect.poll(looks).toEqual(saved);

  // Try on an unowned collection, attempt to save, then cancel.
  await press('w', 'ArrowRight', 'ArrowRight', 'f', 'Enter');
  await page.waitForTimeout(350);
  await shot(page,'wardrobe-locked');
  expect(await looks()).toEqual(saved);
  await press('Escape');
  await start();
  await press('w', 'c', 'Enter');
  saved[4] = 0x21;
  await expect.poll(looks).toEqual(saved);
  const before = await profile();
  await press('r', 'ArrowRight', 'Enter');
  await expect.poll(profile).not.toBe(before);
  expect(await looks()).toEqual(saved);
  await start();

  // Two rows up from voice, try an uncovered face. Full view keeps
  // that row active and shows the coverings until U takes them off.
  await press('r','ArrowUp','ArrowUp','ArrowRight','z','ArrowRight','z','u');
  await page.waitForTimeout(350);
  await shot(page,'character-face');
  await press('ArrowDown','ArrowRight','Enter');
  saved.fill(15,0,3);
  saved[7] = 2;
  saved[8] = 1;
  await expect.poll(looks).toEqual(saved);

  // Switch to a float jacket, dye it and deploy after a complete reload.
  await press('w','Tab',...Array(5).fill('ArrowRight'),'c','c','c');
  await press('ArrowDown','ArrowRight', 'ArrowDown','ArrowRight','ArrowDown','ArrowLeft');
  await page.waitForTimeout(350);
  await shot(page,'character-back');
  await press('Enter');
  saved[10] = 1; // Radio
  saved[11] = 4; // Net
  saved[12] = 1; // Armband
  saved[3] = 0x32;
  saved[4] = 0;
  await expect.poll(looks).toEqual(saved);
  await start();
  await press('Enter', 'Enter');
  await page.waitForTimeout(700);
  await shot(page,'wardrobe-raid');
  // A browser can defer pointer lock until the next click in the raid.
  const inRaid = () => document.pointerLockElement === document.getElementById('game') ||
                       !document.getElementById('lock-hint').hidden;
  await page.waitForFunction(inRaid);
  // Inspect the composited image. Saving the right dye is insufficient
  // if the raid draws the old issue sleeve or hides it below the camera.
  const raid = await page.locator('#game').screenshot();
  const oxblood = await page.evaluate(async png => {
    const image = new Image();
    image.src = 'data:image/png;base64,'+png;
    await image.decode();
    const ctx = new OffscreenCanvas(160,90).getContext('2d');
    ctx.drawImage(image,0,0,160,90);
    // Support arm below the handguard, clear of the mouse hint and HUD.
    const pixels = ctx.getImageData(48,76,40,14).data;
    let count = 0;
    for(let i=0; i<pixels.length; i+=4) {
      const red=pixels[i];
      if(red>42 && red>pixels[i+1]*2 && red>pixels[i+2]*1.4) count++;
    }
    return count;
  }, raid.toString('base64'));
  expect(oxblood, 'Oxblood jacket visible with starting rifle').toBeGreaterThan(40);
  await press('w');
  expect(await page.evaluate(inRaid)).toBeTruthy();
  await expect(page.locator('#game')).toBeFocused();
  expect(await looks()).toEqual(saved);
  expect(await page.evaluate(() => document.getElementById('game').getContext('webgl2').getError())).toBe(0);
});
