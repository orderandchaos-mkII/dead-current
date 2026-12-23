// Run with the site's local Playwright installation and a Chrome build with AAC/H.264.
'use strict'
const path = require('node:path')
const fs = require('node:fs')
const { pathToFileURL, fileURLToPath } = require('node:url')
const assert = require('node:assert/strict')
const { chromium } = require('../../site/node_modules/playwright')
const base = path.resolve(__dirname, '../../..')
const file = pathToFileURL(path.join(base, 'captures/local/weapon-promo/Night-Shift/index.html')).href
const scratch = path.join(base, 'build/weapon-promo')
async function test() {
  const browser = await chromium.launch({ channel: 'chrome', headless: true })
  try {
    const page = await browser.newPage({ viewport: { width: 1400, height: 840 } })
    page.setDefaultTimeout(12000)
    const problems = []
    page.on('pageerror', err => problems.push(err.message))
    page.on('request', req => {
      if (/^https?:/.test(req.url())) problems.push(req.url())
    })
    await page.goto(file)
    const ready = () => page.waitForFunction(() => {
      const video = document.querySelector('video')
      return video.readyState >= 1 && !video.seeking && !video.error && video.duration > 38
    })
    const screen = name => page.screenshot({path: path.join(scratch, 'review-'+name+'.png'), fullPage: true})
    const state = () => page.locator('video').evaluate(v => [v.currentTime, v.paused, v.videoWidth, v.currentSrc])
    const fit = () => page.evaluate(() => document.body.scrollWidth <= window.innerWidth)
    await ready()
    assert.equal(await page.locator('.chapter').count(), 9)
    assert.equal(await fit(), true)
    await screen('wide')
    for (const x of await page.locator('a').evaluateAll(items => items.map(i => i.href))) {
      assert(fs.existsSync(fileURLToPath(x)), x)
    }
    await page.getByRole('button', {name: /Keel/}).click()
    await page.waitForFunction(() => document.querySelector('video').currentTime > 16.1)
    await page.locator('video').evaluate(v => v.pause())
    const [at] = await state()
    assert(at >= 16 && at < 20)
    await page.locator('video').evaluate(v => { v.textTracks[0].mode = 'showing' })
    await page.getByText('FX only').click()
    await ready()
    const [changed, paused, w, src] = await state()
    assert( Math.abs(changed-at) < .05 && paused && w === 1920 && src.endsWith('-Effects.mp4') )
    await page.waitForFunction(() => Array.from(document.querySelector('video').textTracks)
      .some(t => t.mode === 'showing' && t.cues?.length === 15 && !Array.from(t.cues).some(c => /synth/i.test(c.text))))
    await page.getByRole('button',{name:/Portrait/}).click()
    await ready()
    const [time, still, width, mobile] = await state()
    assert(Math.abs(time-at) < .05 && still && width === 1080 && mobile.endsWith('-Vertical-Effects.mp4'))
    await page.setViewportSize({width:390,height:844})
    assert(await fit())
    await page.getByRole('button', {name:/Shrike/}).click()
    await page.waitForFunction(() => document.querySelector('video').currentTime > 23.35)
    await page.getByText('Full mix').click()
    await ready()
    await page.waitForFunction(() => !document.querySelector('video').paused)
    assert.match((await state())[3], /Vertical\.mp4$/)
    await page.locator('video').evaluate(v => {v.pause();v.currentTime = 24.97})
    await ready()
    await screen('tall')
    await page.waitForFunction(() => Array.from(document.querySelector('video').textTracks).some(t => t.cues?.length===15))
    await page.waitForFunction(() => Array.from(document.querySelector('video').textTracks)
      .some(t => t.mode === 'showing' && Array.from(t.cues || []).some(c => /synth/i.test(c.text))))
    await page.getByRole('button', {name:'Loop chapter'}).click()
    const starts = [0, 4.8, 8, 11.2, 16, 20, 23.2, 26.4, 30.4, 35.2]
    const weapons = ['Vesper', 'Lumen', 'Kite', 'Breaker', 'Keel', 'Morrow', 'Shrike', 'Toll', 'Kiln Ox']
    for (const [i,name] of weapons.entries()) {
      const button = page.locator('.chapter').nth(i)
      assert.equal(await button.locator('strong').textContent(), name)
      await button.click()
      const start = starts[i]
      const playing = () => page.waitForFunction(t => {
        const f = document.querySelector('video')
        return !f.paused && !f.seeking && f.currentTime >= t && f.currentTime < t + 1
      }, start)
      await playing()
      assert.equal(await button.getAttribute('aria-current'), 'true', name)
      await page.locator('video').evaluate((v,end) => {v.currentTime=end-.17}, starts[i+1])
      await playing()
      assert.equal(await button.getAttribute('aria-current'), 'true', name)
    }
    await page.getByRole('button', {name:'Loop chapter'}).click()
    await page.getByRole('button', {name:/Kiln Ox/}).click()
    await page.waitForFunction(() => document.querySelector('video').currentTime >= 30.4)
    await page.locator('video').evaluate(v => v.pause())
    assert.match(await page.locator('button[aria-current]').innerText(), /Kiln Ox/)
    for (const width of [320, 375, 600, 768, 1024, 1260, 1920]) {
      await page.setViewportSize({width, height:780})
      assert(await fit(), width+'px overflow')
    }
    assert.equal(await page.locator('#problem').isVisible(), false)
    assert.deepEqual(problems, [])
    console.log('Verified local playback, chapters, mix changes, orientation, loop, captions, downloads and layout.')
  } finally {
    await browser.close()
  }
}
test().catch(e => {console.error(e);process.exitCode=1})
