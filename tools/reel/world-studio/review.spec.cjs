const {test,expect} = require('../../site/node_modules/@playwright/test');
const {pathToFileURL} = require('node:url');
const fs=require('node:fs');
const path=require('node:path');
const root=path.resolve(__dirname,'../../..');
const work=path.join(root,'build/world-studio-reel');
const folder=path.join(root,'captures/local/world-studio');
test('both films play offline with chapters, captions and local downloads',async({page,context})=>{
  const errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  page.on('requestfailed',request=>{if(!request.url().endsWith('.mp4'))errors.push(request.url())});
  await context.setOffline(true);
  await page.goto(pathToFileURL(path.join(folder,'index.html')).href);
  await page.evaluate(()=>document.fonts.ready);
  const video=page.locator('video');
  for(let i=0;i<2;i++){
    const button=page.locator('.choice button').nth(i);
    await button.click();
    await expect(button).toHaveAttribute('aria-pressed','true');
    await expect.poll(()=>video.evaluate(v=>v.textTracks[0]?.cues?.length||0)).toBe(i?14:18);
    await expect.poll(()=>video.evaluate(v=>v.duration)).toBe(i?24:44);
    await expect.poll(()=>video.evaluate(v=>v.readyState)).toBeGreaterThan(1);
    expect(await video.evaluate(v=>v.paused&&v.currentTime===0&&v.textTracks[0].mode==='hidden')).toBe(true);
    expect(await video.evaluate(v=>[v.videoWidth,v.videoHeight])).toEqual(i?[1080,1920]:[1920,1080]);
    for(const [width,height] of [[1460,936],[1024,768],[846,690],[768,1024],[390,844],[320,640]]){
      await page.setViewportSize({width,height});
      expect(await page.evaluate(()=>document.documentElement.scrollWidth)).toBeLessThanOrEqual(width);
      if(width===1460||width===390)await page.screenshot({path:path.join(work,'screen-'+i+'-'+width+'.png'),fullPage:true});
    }
    expect(await page.locator('.links a').count()).toEqual(5);
    for(const link of await page.locator('a[download]').all()){
      const url=new URL(await link.evaluate(a=>a.href));
      expect(url.protocol).toBe('file:');
      expect(fs.statSync(url).size).toBeGreaterThan(100);
    }
    await page.setViewportSize({width:1460,height:936});
    await video.evaluate((v,ix)=>{v.muted=true;if(!ix)v.textTracks[0].mode='showing'},i);
    for(const active of await page.locator('.cue').all()){
      const second=parseFloat((await active.locator('time').getAttribute('datetime')).slice(2,-1));
      await active.click();
      await expect(active).toHaveAttribute('aria-current','true');
      await expect.poll(()=>video.evaluate(v=>v.currentTime)).toBeGreaterThan(second+.015);
      expect(await video.evaluate(v=>v.currentTime)).toBeLessThan(second+1.7);
    }
    expect(await video.evaluate(v=>v.textTracks[0].mode)).toBe('showing');
    await video.evaluate(v=>v.pause());
    await expect.poll(()=>video.evaluate(v=>v.textTracks[0].activeCues?.length||0)).toBeGreaterThan(0);
    expect(await video.evaluate(v=>v.textTracks[0].activeCues[0].text)).toContain(i?'Wind sweeps':'beat falls');
    await page.screenshot({path:path.join(work,'caption-'+i+'.png')});
  }
  expect(errors).toEqual([]);
});
