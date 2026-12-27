// Exercise a published or offline gallery without loading a game profile.
'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs')
const {pathToFileURL}=require('node:url')
const path=require('node:path')
const {chromium}=require('../../site/node_modules/playwright')
const root=path.resolve(__dirname,'../../..')
const base=process.argv[2]||'captures/local/Dead-Current-Media-Pack/index.html'
const web=base.startsWith('https://')
const url=web?base:pathToFileURL(path.resolve(root,base)).href
const full=process.argv.includes('--all')
async function check(){
  const browser=await chromium.launch({headless:true})
  try{
    const page=await browser.newPage({viewport:{width:1376,height:860},reducedMotion:'reduce'})
    const errors=[],requests=[]
    page.on('pageerror',e=>errors.push(e.message))
    page.on('request',r=>requests.push(r.url()))
    page.on('response',r=>{if(r.status()>=400)errors.push(r.status()+' '+r.url().split('?')[0])})
    page.setDefaultTimeout(web?65000:14000)
    await page.goto(url)
    const list=await page.evaluate(()=>window.dcLibrary)
    assert.equal(list.movies.length,24)
    assert.equal(list.photos.length,80)
    assert.equal(list.weather.length,6)
    assert.equal(requests.filter(r=>r.includes('.mp4')).length,0)
    const local=list.mode!=='site'
    const click=selector=>page.locator(selector).first().click()
    const close=async()=>{
      await page.keyboard.press('Escape')
      await page.waitForFunction(()=>!document.querySelector('dialog').open&&!document.querySelector('#stage>*'))
    }
    const fits=async()=>{
      const bad=await page.evaluate(()=>[document.documentElement,...document.querySelectorAll('dialog[open],.hero,.grid,.info')].filter(t=>t.scrollWidth>t.clientWidth+2).map(el=>[el.nodeName,el.className,el.scrollWidth,el.clientWidth]))
      assert.deepEqual(bad,[])
    }
    const dimensions=async(width,height)=>{await page.setViewportSize({width,height});await fits()}
    const mapped=await page.evaluate(()=>[...document.querySelectorAll('a[href],img[src],link[rel=stylesheet],script[src]')].map(i=>i.href||i.src))
    for(const f of mapped){
      const u=new URL(f)
      if(u.protocol==='file:')assert(fs.statSync(decodeURIComponent(u.pathname)).isFile(),u.pathname)
    }
    await click('.frame-id')
    await page.locator('#stage img').evaluate(i=>i.decode())
    assert.match(await page.locator('#name').innerText(),/rasp on station avenue/i)
    await page.keyboard.press('ArrowRight')
    assert.match(await page.locator('#plate').innerText(),/S20/)
    await page.keyboard.press('ArrowLeft')
    await close()
    await page.selectOption('#area','Blackpine Works')
    await page.getByRole('button',{name:/^Places/i}).click()
    assert.equal(await page.locator('#found').textContent(),'12 of 15 images')
    await click('#show')
    assert.equal(await page.locator('#photos button').count(),15)
    await page.selectOption('#area','')
    await page.locator('#subjects button').first().click()
    await click('#show')
    assert.equal(await page.locator('#photos button').count(),80)
    await page.locator('#photos img').evaluateAll(photos=>Promise.all(photos.map(p=>{p.loading='eager';return p.decode()})))
    for(let i=0;i<6;i++){
      await page.locator('#locations button').nth(i).click()
      const sizes=await page.locator('#pair img').evaluateAll(rows=>Promise.all(rows.map(async el=>{await el.decode();return [el.naturalWidth,el.naturalHeight]})))
      assert.deepEqual(sizes,[[1920,1080],[1920,1080]])
      await page.locator('#wipe').focus()
      await page.keyboard.press(i%2?'ArrowLeft':'ArrowRight')
      assert.equal(await page.locator('#pair').evaluate(p=>p.style.getPropertyValue('--pos')),i%2?'48%':'49%')
    }
    await click('#show')
    for(const w of [320,360,375,430,568,700,735,890,1056,1181,1440,1920]){
      await dimensions(w,w>900?869:812)
    }
    const load=async i=>{
      const q=page.locator('#stage video')
      await q.evaluate(async el=>{
        if(el.paused)await el.play().catch(()=>{})
      })
      await page.waitForFunction(()=>{const player=document.querySelector('video');return player?.error||player?.readyState>=2&&player?.currentTime>0})
      const data=await q.evaluate(el=>({error:el.error?.message||'',duration:el.duration,width:el.videoWidth,height:el.videoHeight}))
      assert.equal(data.error,'',i.id+' '+data.error)
      assert(Math.abs(data.duration-i.frames/30)<.07,i.id+' duration '+data.duration)
      assert.equal(data.width,i.stream?i.streamWidth:i.width)
      assert.equal(data.height,i.stream?i.streamHeight:i.height)
      await q.evaluate(el=>el.pause())
      if(i.chapters.length){
        const marks=page.locator('#marks button')
        assert.equal(await marks.count(),i.chapters.length)
        for(const f of (full&&!web?i.chapters:[i.chapters.at(-1)])){
          await marks.nth(i.chapters.indexOf(f)).click()
          await page.waitForFunction(t=>{
            const v=document.querySelector('#stage video')
            return !v.seeking&&v.readyState>=2&&Math.abs(v.currentTime-t)<2
          },f.frame/30)
          await q.evaluate(el=>el.pause())
        }
      }
      await dimensions(375,812)
      await dimensions(1376,861)
      await close()
      console.log(i.id,i.title,'ok')
    }
    let seen=0
    for(const [pos,name] of ['Promos','Vertical','Playthroughs','Districts','Textures','Clips'].entries()){
      await page.locator('#reels button').nth(pos).click()
      const items=list.movies.filter(i=>i.section===name)
      const group=page.locator('#movies button')
      assert.equal(await group.count(),items.length)
      await group.locator('img').evaluateAll(images=>Promise.all(images.map(i=>{i.loading='eager';return i.decode()})))
      for(const [index,i] of items.entries()){
        if(!full&&!['V01','V06','V10','V11','V23'].includes(i.id))continue
        await group.nth(index).click()
        await load(i)
        seen++
      }
    }
    assert.equal(seen,full?24:5)
    if(local)assert.equal(requests.filter(u=>u.startsWith('http')).length,0,'Offline guide made a network request')
    assert.deepEqual(errors,[])
    console.log(list.mode,seen,'films passed. Stills, filters, slider, keyboard, video, seeks and screen sizes passed.')
  }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1})
