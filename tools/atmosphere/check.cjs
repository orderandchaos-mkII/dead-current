// The review is intentionally usable from disk, without a local server.
'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs')
const path=require('node:path')
const {pathToFileURL,fileURLToPath}=require('node:url')
const {chromium}=require('../site/node_modules/playwright')
const root=path.resolve(__dirname,'../../design/atmosphere')
const frames={wake:174,barrel:216,wind:225,glass:192,paper:120,leaves:216,dust:198,fogbank:120}

async function review(browser,width,height){
  const page=await browser.newPage({viewport:{width,height},reducedMotion:'reduce'})
  const failures=[]
  page.on('pageerror',e=>failures.push(e.message))
  page.on('requestfailed',r=>{
    // Switching clips cancels outstanding range requests in Chromium.
    if(r.failure().errorText!=='net::ERR_ABORTED')failures.push(r.url())
  })
  await page.goto(pathToFileURL(path.join(root,'index.html')).href)
  await page.evaluate(()=>document.fonts.ready)
  await page.locator('img').evaluateAll(images=>Promise.all(images.map(img=>{
    img.loading='eager'
    return img.decode()
  })))
  const links=await page.locator('[href],img[src],video[src]').evaluateAll(els=>els.map(e=>e.href||e.src))
  for(const url of links)assert.ok(url.startsWith('file:') && fs.existsSync(fileURLToPath(url)),url)
  assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth),width)
  const film=page.locator('#film')
  await page.waitForFunction(()=>document.getElementById('film').readyState>0)
  assert.ok(Math.abs(await film.evaluate(e=>e.duration)-24.5)<.05)
  const shots=process.env.DC_STUDY_SHOTS
  if(shots)await page.screenshot({path:path.join(shots,'review-'+width+'.png'),fullPage:true})
  const chips=await page.locator('[data-clip]').all()
  assert.equal(chips.length,Object.keys(frames).length)
  const pair=page.locator('#pair')
  for(const chip of chips){
    const key=await chip.getAttribute('data-clip')
    await chip.click()
    await page.waitForFunction(name=>{
      const v=document.getElementById('pair')
      if(v.error)throw new Error(name+': '+v.error.message)
      return v.currentSrc.endsWith('/'+name+'.mp4') && !v.seeking && v.readyState>=2 && v.currentTime>0
    },key)
    assert.equal(await chip.getAttribute('aria-pressed'),'true')
    assert.equal(await page.locator('[data-clip][aria-pressed=true]').count(),1)
    assert.equal(await page.locator('#scrub').getAttribute('max'),String(frames[key]-1))
    assert.deepEqual(await pair.evaluate(v=>[v.videoWidth,v.videoHeight,v.paused]),[1152,1296,true])
    await page.locator('#scrub').press('End')
    await page.waitForFunction(n=>{
      const video=document.getElementById('pair')
      return !video.seeking && Math.floor(video.currentTime*30)===n-1
    },frames[key])
    for(const x of [100,0,45]){
      await page.locator('[data-x="'+x+'"]').click()
      assert.equal(await page.locator('#split').inputValue(),String(x))
    }
    assert.equal(await page.locator('#error').isVisible(),false)
    assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth),width)
  }
  await page.locator('#toggle').click()
  await page.waitForFunction(()=>!document.getElementById('pair').paused)
  await page.locator('[data-time="12.5"]').click()
  await page.waitForFunction(()=>{
    const video=document.getElementById('film')
    return !video.paused && !video.seeking && video.currentTime>12.5
  })
  assert.ok(await film.evaluate(e=>{
    const rect=e.getBoundingClientRect()
    return rect.top>=-1 && rect.bottom<=window.innerHeight+1
  }))
  assert.equal(await pair.evaluate(v=>v.paused),true)
  await film.evaluate(e=>e.pause())
  assert.deepEqual(failures,[])
  console.log(width+' × '+height+' · 8 frame-locked pairs, chapters, divider, playback, local assets')
  await page.close()
}

async function main(){
  const browser=await chromium.launch({channel:process.env.DC_CHROME||'chrome',headless:true})
  try{
    await review(browser,1440,960)
    await review(browser,390,844)
  }finally{await browser.close()}
}
main().catch(err=>{console.error(err);process.exitCode=1})
