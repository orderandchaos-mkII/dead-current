// Offline interaction proof for the generated self-contained reader.
const assert=require('node:assert/strict')
const { chromium }=require('../../site/node_modules/playwright')
const path=require('node:path')
const { pathToFileURL }=require('node:url')
const root=path.resolve(__dirname,'../../..')
async function run(){
 const browser=await chromium.launch({headless:true})
 try {
  const tab=await browser.newPage({viewport:{width:390,height:844},hasTouch:true})
  const errors=[]
  tab.on('pageerror',e=>errors.push(String(e)))
  tab.on('request',r=>{if (/^https?:/.test(r.url())) errors.push(r.url())})
  await tab.context().setOffline(true)
  await tab.goto(pathToFileURL(path.join(root,'output/zine/First-Light.html')).href)
  const dims=await tab.locator('img').evaluateAll(list=>Promise.all(list.map(async i=>{await i.decode();return [i.naturalWidth,i.naturalHeight,!!i.alt]})))
  assert.equal(dims.length,20)
  dims.forEach(d=>assert.deepEqual(d,[1086,1448,true]))
  const step=async n=>{
    await tab.waitForFunction(n=>document.getElementById('count').textContent===String(n+1).padStart(2,'0')+' / 20',n,{timeout:3000})
    const d=await tab.evaluate(n=>{
      const b=document.images[n].getBoundingClientRect(), panel=document.getElementById('frames').getBoundingClientRect()
      return [Math.abs(b.x-panel.x)<1.1,b.top>=0,b.bottom<=innerHeight,Math.abs(b.width/b.height-.75)<.003,document.body.scrollWidth<=innerWidth,document.querySelector('footer').getBoundingClientRect().bottom<=innerHeight+.5]
    },n)
    assert(d.every(Boolean),n+' invalid layout '+d)
  }
  const save=async key=>tab.screenshot({path:path.join(root,'build/first-light/portrait-check',key+'.jpg'),quality:88})
  await step(0)
  await save('phone')
  assert(await tab.locator('#prev').isDisabled())
  for(let n=1;n<20;n++){await tab.locator('#next').click();await step(n)}
  await save('last')
  assert(await tab.locator('#next').isDisabled())
  await tab.keyboard.press('ArrowLeft');await step(18)
  await tab.keyboard.press('Home');await step(0)
  const client=await tab.context().newCDPSession(tab)
  const touch=async (type,x)=>client.send('Input.dispatchTouchEvent',{type,touchPoints:type==='touchEnd'?[]:[{x,y:385}]})
  await touch('touchStart',330)
  for(let x=310;x>=50;x-=20)await touch('touchMove',x)
  await touch('touchEnd')
  await tab.waitForFunction(()=>Math.abs(document.getElementById('frames').scrollLeft-390)<1)
  await step(1)
  for(const [width,height] of [[1440,900],[320,568],[844,390],[412,915]]){
   await tab.setViewportSize({width,height})
   await tab.keyboard.press('Home');await step(0)
   await tab.keyboard.press('End');await step(19)
   if(width===1440)await save('desktop')
  }
  assert.deepEqual(errors,[])
  console.log('PASS · 20 cells decoded offline · tap, swipe, keyboard and edges · five viewport sizes · no remote requests')
 } finally {await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
