const {test, expect, base, serve, shot} = require('./serve-pages.cjs');
serve();

test('solo wardrobe saves owned styles per raider and keeps previews out of the save', async ({page}) => {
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
    const tag = data.indexOf('WR01');
    if (!data.startsWith('DC17') || tag < 0) return [];
    // Sixteen 16-bit ownership masks and the most recent discovery
    // precede five outfits of ten slots each.
    const at = tag + 4 + 16*2 + 2;
    return Array.from(data.slice(at, at+50), value => value.charCodeAt(0));
  });
  const saved = Array(50).fill(0);
  saved.fill(1,0,10);
  saved[4] = 0x11;
  await start();
  await press('w', 'ArrowRight', 'f', 'c', 'Tab', 'z', 'd');
  await page.waitForTimeout(350);
  await shot(page,'wardrobe-close');
  await press('z', 'Tab');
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
  await press('r', 'ArrowRight', 'w', 'ArrowRight', 'ArrowRight', 'f', 'Enter');
  saved.fill(2,10,20);
  await expect.poll(looks).toEqual(saved);
  await press('Enter', 'Enter', 'Enter');
  await page.waitForTimeout(700);
  await shot(page,'wardrobe-raid');
  // A browser can defer pointer lock until the next click in the raid.
  const inRaid = () => document.pointerLockElement === document.getElementById('game') ||
                       !document.getElementById('lock-hint').hidden;
  await page.waitForFunction(inRaid);
  await press('w');
  expect(await page.evaluate(inRaid)).toBeTruthy();
  await expect(page.locator('#game')).toBeFocused();
  expect(await looks()).toEqual(saved);
  expect(await page.evaluate(() => document.getElementById('game').getContext('webgl2').getError())).toBe(0);
});
