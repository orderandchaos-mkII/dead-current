const {test,expect,base,serve}=require('./serve-pages.cjs')
serve()

test('Media opens Field Notes without requesting a movie or game assets',async({page})=>{
  const requests=[]
  page.on('request',r=>requests.push(r.url()))
  await page.goto(base+'index.html#media')
  const link=page.locator('#media .field-link')
  await link.scrollIntoViewIfNeeded()
  await link.locator('img').evaluate(i=>i.decode())
  for(const width of [360,1440]){
    await page.setViewportSize({width,height:840})
    expect(await link.evaluate(a=>a.scrollWidth<=a.clientWidth+1)).toBe(true)
  }
  await link.click()
  await expect(page).toHaveURL(base+'field-notes/index.html')
  await expect(page.locator('a[href="../storm-raids/index.html"]')).toBeVisible()
  await expect(page.locator('#movies .card')).toHaveCount(3)
  for(const [i,n] of [3,3,2,2,4,10].entries()){
    await page.locator('#reels button').nth(i).click()
    await expect(page.locator('#movies .card')).toHaveCount(n)
  }
  for(const [i,stem] of ['Press-Kit','Films'].entries()){
    await expect(page.locator('#bundles a').nth(i)).toHaveAttribute('href',
      new RegExp('^https://github.com/orderandchaos-mkII/dead-current/releases/download/field-notes-[\\d-]+/Dead-Current-'+stem+'\\.zip$'))
  }
  await page.locator('.frame-id').click()
  await page.locator('#stage img').evaluate(i=>i.decode())
  await expect(page.locator('#stage img')).toHaveJSProperty('naturalWidth',1600)
  await page.keyboard.press('ArrowRight')
  await expect(page.locator('#plate')).toContainText('S20')
  await page.keyboard.press('Escape')
  await expect(page.locator('.frame-id')).toBeFocused()
  expect(requests.filter(u=>u.endsWith('.mp4')||u.includes('/play/data/'))).toEqual([])
})

test('Storm Raids opens without streaming, then plays and seeks into the fog',async({page})=>{
  const requests=[]
  page.on('request',r=>{if(r.url().endsWith('.mp4'))requests.push(r.url())})
  await page.goto(base+'index.html#media')
  const link=page.locator('#media .raid-link')
  await link.scrollIntoViewIfNeeded()
  await link.locator('img').evaluate(i=>i.decode())
  await link.click()
  await expect(page).toHaveURL(base+'storm-raids/index.html')
  await expect(page.locator('#rail .card')).toHaveCount(4)
  await expect(page.locator('#moments .stamp')).toHaveCount(17)
  await expect(page.locator('#download')).toHaveAttribute('href',
    'https://github.com/orderandchaos-mkII/dead-current/releases/download/storm-raids-2026-12-28/00-Storm-Raids-Highlights.mp4')
  await expect(page.locator('#showLoot')).toBeHidden()
  await page.locator('#showMap').click()
  await expect(page.locator('#district')).toHaveText('Highcross')
  await expect(page.locator('canvas')).toBeVisible()
  expect(requests).toEqual([])
  await page.locator('#showChapters').click()
  await page.locator('#cover').click()
  const movie=page.locator('video')
  await expect(movie).toHaveJSProperty('duration',90)
  await expect(movie).toHaveJSProperty('videoWidth',1600)
  await page.locator('#moments .stamp').nth(8).click()
  await page.waitForFunction(()=>document.querySelector('video').currentTime>=44.64)
  await movie.evaluate(v=>v.pause())
  await expect(page.locator('#moments [aria-current]')).toContainText('Rasp on the road')
  await expect(page.locator('#place')).toContainText('Wheel Forge')
  await page.locator('#showMap').click()
  await expect(page.locator('#district')).toHaveText('Blackpine Works')
  expect([...new Set(requests)]).toEqual([base+'storm-raids/storm-raids.mp4'])
})

test('Direct links show four raid routes and all the loot stops on mobile before playback',async({page})=>{
  await page.setViewportSize({width:360,height:780})
  const requests=[]
  page.on('request',r=>{if(r.url().endsWith('.mp4'))requests.push(r.url())})
  for(const [n,name,stops] of [[1,'Parcel Exchange',7],[2,'Wheel Forge',6],[3,'Flume Steps',8],[4,'Boiler Steps',7]]){
    await page.goto(base+'storm-raids/index.html#'+n)
    await expect(page.locator('#title')).toHaveText(name)
    await expect(page.locator('#download')).toHaveAttribute('download',new RegExp('^0'+n+'-.*\\.mp4$'))
    await page.locator('#showLoot').click()
    await expect(page.locator('#pickups .stamp')).toHaveCount(stops)
    await page.locator('#showMap').click()
    await expect(page.locator('canvas')).toBeVisible()
    expect(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth)).toBe(true)
  }
  expect(requests).toEqual([])
})

test('The gallery compares weather and filters shots on narrow screens',async({page})=>{
  await page.setViewportSize({width:360,height:780})
  await page.goto(base+'field-notes/index.html#screenshots')
  await page.selectOption('#area','Blackpine Works')
  await page.locator('#subjects button').nth(1).click()
  await expect(page.locator('#found')).toContainText('12 of 15 images')
  await page.locator('#show').click()
  await expect(page.locator('#photos button')).toHaveCount(15)
  await page.locator('#subjects button').nth(3).click()
  await expect(page.locator('#found')).toContainText('9 of 9 images')
  await expect(page.locator('#subjects button').nth(3).locator('small')).toHaveText('09')
  await page.selectOption('#area','')
  await page.locator('#subjects button').first().click()
  await expect(page.locator('#photos button')).toHaveCount(12)
  await page.locator('#show').click()
  await expect(page.locator('#photos button')).toHaveCount(80)
  await page.locator('#locations button').last().click()
  await expect(page.locator('#scene')).toContainText('Blackpine Works')
  await page.locator('#pair').scrollIntoViewIfNeeded()
  for(const key of ['dry','wet']){
    const img=page.locator('#'+key)
    await img.evaluate(i=>i.decode())
    await expect(img).toHaveJSProperty('naturalWidth',1920)
  }
  await page.locator('#wipe').press('End')
  await expect(page.locator('#wipe')).toHaveAttribute('aria-valuetext','100% dry, 0% rain')
  expect(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth)).toBe(true)
})
