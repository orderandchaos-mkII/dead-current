const {test}=require('@playwright/test'), {strict:assert}=require('node:assert')
const path=require('node:path'), {pathToFileURL}=require('node:url')
test('local casting reel, dry and worn, every role and dry captions',async({page:p})=>{
 const errors=[];p.on('pageerror',e=>errors.push(e.message))
 const root=path.resolve(__dirname,'../../captures/local/audio/field/dialogue')+'/'
 test.skip(!require('node:fs').existsSync(root+'index.html'),'Generate the local voice proofs first')
 await p.goto(pathToFileURL(root+'index.html').href)
 await p.setViewportSize({width:1350,height:894})
 assert.equal(await p.locator('.person').count(),11)
 await p.locator('.person').nth(1).click();
 assert.doesNotMatch(await p.locator('#clips').innerText(),/\[|\]/)
 await p.locator('#three').click()
 await p.waitForFunction(()=>!player.paused&&player.currentTime>.15,null,{timeout:2800})
 await p.locator('#dry').click();await p.waitForFunction(()=>channel==='dry'&&!player.paused&&player.currentTime>.3)
 await p.locator('#gear').click()
 await p.screenshot({path:root+'desktop.png'})
 await p.locator('#all').click()
 assert.equal(await p.evaluate(()=>index),0)
 for (let j=0;j<33;j++) {
  await p.waitForFunction(j=>index*3+clip===j&&!player.paused&&player.duration>0,j,{timeout:4800})
  await p.evaluate(()=>{player.currentTime=player.duration-.025})
 }
 await p.waitForFunction(()=>clip<0,null,{timeout:1200})
 await p.setViewportSize({width:390,height:820})
 for(const item of await p.locator('.person').all()){
  await item.click()
  assert.equal(await p.evaluate(()=>document.documentElement.scrollWidth),390)
 }
 await p.screenshot({path:root+'mobile.png',fullPage:true})
 assert.deepEqual(errors,[])
})
