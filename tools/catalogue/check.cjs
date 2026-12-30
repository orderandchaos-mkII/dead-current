#!/usr/bin/env node
'use strict'
// Exercise the real file:// experience with the browser already used for site QA.
const {chromium} = require(require.resolve('playwright', {paths:[__dirname+'/../site']}))
const {pathToFileURL} = require('node:url')
const {resolve} = require('node:path')
const assert = require('node:assert/strict')
const {existsSync} = require('node:fs')
const {readFile,access} = require('node:fs/promises')
const pageURL = pathToFileURL(resolve(__dirname,'../../design/maps/catalogue/index.html')).href

async function check(browser) {
  const errors = []
  const page = await browser.newPage({viewport:{width:1366,height:900}, acceptDownloads:true})
  page.on('pageerror',err=>errors.push(err.message))
  page.on('console',msg=>{ if (msg.type()==='error') errors.push(msg.text().slice(0,160)) })
  page.on('request',r=>{ if (/^https?:/.test(r.url())) errors.push('External dependency '+r.url()) })
  page.setDefaultTimeout(8000)
  async function go(route) {
    await page.goto(pageURL+'#'+route)
    await page.waitForFunction(t=>typeof tab==='string' && tab===t && document.querySelector('#results').getAttribute('aria-busy')==='false',route.split('?')[0])
  }
  async function download(selector) {
    const [file] = await Promise.all([page.waitForEvent('download'),page.click(selector)])
    const text=await readFile(await file.path(),'utf8')
    await file.delete()
    return text
  }
  const first = key=>page.locator('.face[data-open="'+key+'"]')
  await go('models')
  const sources = await page.evaluate(()=>Array.from(new Set(all.flatMap(r=>r.paths))))
  for (const path of sources) await access(resolve(__dirname,'../..',path))
  const stats=await page.evaluate(async()=>{
    const check=(test,where)=>{if(!test) throw Error('Inconsistent '+where)}
    const result={}
    for (const r of all) {
      result[r.section]=(result[r.section]||0)+1
      for (const k of r.members||[]) check(records.has(k),k)
      if (['model','fitted','building'].includes(r.type)) {
        maps.forEach((m,i)=>check((m.locations.get(r.key)?.length||0)===r.uses[i],r.key+' in '+m.title))
      }
      if (r.type==='building' && r.range) {
        const room=records.get('room:'+r.example+'/0')
        check(room?.floorplan===r.id && room.site.triangles===r.sample,r.key+' example')
      }
      if (r.type==='room') {
        check(r.layout.cells.length && r.stock.every(Boolean),r.key)
        check(r.parts.every(p=>records.has(p[0])),r.key+' furniture')
        const mesh=await StudioPreview.assemble(r)
        check(mesh.length>0 && mesh.every(Number.isFinite),r.key+' plan')
      }
      if (r.type==='kit') {
        const img=new Image()
        img.src=r.photo
        await img.decode()
      }
    }
    const canvas=document.createElement('canvas')
    canvas.width=160
    canvas.height=120
    for (const key of Object.keys(DCGeometry)) {
      const r=records.get(key.split('/')[0])
      const mesh=await StudioPreview.assemble(r,key)
      const count=key.includes('/')?r.lod[key.split('/')[1]]:r.triangles||r.sample
      check(mesh.length===count*12 && mesh.every(Number.isFinite),key+' vertices')
      StudioPreview.draw(canvas,mesh,StudioPreview.camera(r))
      const pixels=canvas.getContext('2d').getImageData(0,0,160,120).data
      check(pixels.some((v,i)=>i%4===3&&v===255),key+' preview')
    }
    for (const key of Object.keys(DCPlates)) {
      const img=new Image()
      img.src='data:image/webp;base64,'+DCPlates[key]
      await img.decode()
    }
    return result
  })
  console.log('Preview and placement checks',stats)
  await page.click('[data-scope="small"]')
  const old=await page.evaluate(()=>filtered.length)
  assert(old>0)
  assert.equal((await download('#csv')).trim().split('\n').length,old+1)
  if (old>48) {
    await page.click('[data-page="1"]')
    await page.reload()
    await page.waitForFunction(()=>typeof f!=='undefined' && f.page===1 && filtered.length>48)
    await page.click('[data-page="0"]')
  }
  await first('street:watchtower').click()
  assert.equal(new URLSearchParams(page.url().split('?')[1]).get('item'),'street:watchtower')
  await page.reload()
  const stage=page.locator('#viewer canvas')
  await page.waitForFunction(()=>document.querySelector('#viewer canvas')?.width>300)
  const before=await stage.evaluate(el=>el.toDataURL())
  await page.click('[data-camera="top"]')
  await page.waitForFunction(prev=>document.querySelector('#viewer canvas').toDataURL()!==prev,before)
  const top=await stage.evaluate(el=>el.toDataURL())
  await page.click('[data-camera="guides"]')
  await page.waitForFunction(prev=>document.querySelector('#viewer canvas').toDataURL()!==prev,top)
  const csv=await download('[data-locations]')
  assert(csv.includes('Switchyard') && csv.includes('Meridian Ward') && !csv.includes('Highcross'))
  await page.click('#spec [data-save]')
  await page.click('#close')
  await page.waitForFunction(()=>!location.hash.includes('item=') && location.hash.includes('scope=small'))
  await go('saved')
  const amount=page.locator('.pick-row input')
  await amount.fill('4')
  await amount.blur()
  assert.match(await page.locator('#intro').textContent(),/8,192 source triangles/)
  await page.reload()
  await amount.waitFor()
  assert.equal(await amount.inputValue(),'4')
  await go('models')
  await page.fill('#query','pipe bend')
  await first('prop:pipe-bend').click()
  assert.match(await page.locator('#spec').textContent(), /Pipe sockets/)
  await page.keyboard.press('Escape')
  await page.click('[data-reset]')
  await page.selectOption('#bank','Containers')
  await page.locator('.face').first().click()
  await page.click('[data-lod="openFar"]')
  await page.waitForSelector('[data-lod="openFar"][aria-pressed="true"]')
  await page.click('#close')
  await go('brushes')
  await page.click('#systems summary')
  const data = (await download('#exportSystems')).trim().split('\n')
  assert.equal(data.length,1+await page.evaluate(()=>Object.keys(maps[0].details).length))
  assert.equal(data.some(line=>line.includes('""')||line.includes('NaN')),false)
  assert(data.some(line=>line.includes('bridge_parapets')))
  await go('buildings')
  await first('building:relay_09').click()
  await page.click('#spec [data-open^="room:"]')
  await page.waitForSelector('[data-room]')
  await page.click('[data-back]')
  await page.click('[data-floors]')
  await page.waitForFunction(()=>tab==='rooms' && filtered.length && filtered.every(r=>r.floorplan==='relay_09'))
  await page.locator('.face').first().click()
  const room=JSON.parse(await download('[data-room]'))
  assert(room.plan.cells.length>0 && room.site.length===3)
  await page.click('#close')
  await go('fitted')
  await page.fill('#query','tubular bunk')
  await first('fitted:tubular-bunk').click()
  assert.match(await page.locator('#spec').textContent(),/Blackpine Works/)
  await page.click('#close')
  await go('materials')
  await page.locator('.face').first().click()
  await page.click('#camera button')
  assert.match(await page.locator('#camera').textContent(),/Show red channel/)
  await page.click('#close')
  await go('kits')
  await page.locator('.face').first().click()
  await page.click('.parts button:first-child')
  await page.click('[data-back]')
  await page.click('[data-parts]')
  await page.click('#close')
  assert(Number(await page.locator('#savedCount').textContent())>1)
  await go('models?item=prop:pipe-bend')
  await go('rooms?item=room:P-G04/1')
  await page.waitForSelector('#viewer canvas.interactive')
  await page.click('[data-camera="guides"]')
  await page.waitForSelector('#loot[open]')
  await page.click('#close')
  await go('budget')
  assert.match(await page.locator('.budget').textContent(),/Highcross/)
  const budgetText=await page.locator('.budget').textContent()
  const {rows,download:bytes}=await page.evaluate(()=>DCHandheld)
  assert.equal(rows.length,12)
  assert.equal(await page.locator('.handheld tbody tr').count(),rows.length)
  assert(budgetText.includes((bytes/1e6).toFixed(1)+' MB'))
  for (const entry of rows) {
    const group=page.locator('.handheld section').filter({hasText:entry.district})
    const row=group.locator('tbody tr').filter({hasText:entry.profile})
    assert((await row.textContent()).includes(Number(entry.p95_ms).toFixed(2)+' ms'))
  }
  const summary=(await download('.budget [href="graphics-presets.csv"]')).trim().split('\n')
  assert(summary[0].startsWith('district,profile,scene,gpu,journey,'))
  assert.equal(summary.length,rows.length+1)
  for (const r of await page.evaluate(()=>DCTimings)) {
    assert(budgetText.includes(r.p95_ms+' ms'))
    if (r.web) {
      assert(budgetText.includes(r.web.original+' ms'))
      assert(budgetText.includes(r.web.opening_peak_ms+' ms'))
    }
  }
  for (const name of ['frame-times.csv','browser-times.csv','graphics-allocations.csv','visibility.csv','webgl-visibility.csv']) {
    const rows=(await download('.budget [href="'+name+'"]')).trim().split('\n')
    assert(rows[0].startsWith('district,profile,resolution,'))
    assert(rows.some(line=>line.startsWith('Highcross,')))
    assert(rows.some(line=>line.startsWith('Blackpine Works,')))
  }
  await access(resolve(__dirname,'../../design/maps/catalogue/BUDGET.md'))
  for (const width of [320,390,768,1024,1600]) {
    await page.setViewportSize({width,height:830})
    for(const route of ['models','rooms','brushes','materials','workshop','saved','budget']) {
      await go(route)
      if (route==='brushes') await page.locator('#systems').evaluate(el=>el.open=true)
      assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),route+' overflows at '+width)
      if (route==='budget') {
        const fits=await page.locator('.handheld .table-wrap,.handheld td').evaluateAll(nodes=>
          nodes.every(n=>n.clientWidth>=n.scrollWidth-1 && n.getBoundingClientRect().right<=innerWidth+1))
        assert(fits,'Handheld results clipped at '+width)
      }
    }
    if (width===390) {
      await page.selectOption('#sectionPick','models')
      await first('street:watchtower').click()
      assert(await page.evaluate(()=>drawer.scrollWidth<=drawer.clientWidth),'Dialog overflows')
      await page.click('#close')
    }
  }
  assert.deepEqual(errors,[])
  await page.close()
}

;(async()=>{
  // Use the site test browser when installed. System Chrome can decline
  // downloads from file:// even with an isolated test profile.
  const channel=process.env.PLAYWRIGHT_CHANNEL||(existsSync(chromium.executablePath())?undefined:'chrome')
  const browser=await chromium.launch({channel,headless:true})
  try {await check(browser)} finally {await browser.close()}
  console.log('Offline file, filters, shortlist, export, viewer and responsive checks passed.')
})().catch(e=>{console.error(e);process.exitCode=1})
