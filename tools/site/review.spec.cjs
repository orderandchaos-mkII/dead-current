const {test,expect}=require('@playwright/test')
const fs=require('node:fs')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const audio=path.resolve(__dirname,'../../captures/local/audio/field/dialogue')
const index=path.join(audio,'review/index.html')
const url=pathToFileURL(index).href
const still=path.resolve(__dirname,'../../captures/local/site')
const errors=[]
test.beforeEach(async({page:p})=>{
  test.skip(!fs.existsSync(index),'Build the local voice review first')
  errors.length=0
  p.on('pageerror',e=>errors.push(e.message))
  p.on('request',req=>{if (/^https?:/.test(req.url())) errors.push(req.url())})
  await p.emulateMedia({reducedMotion:'reduce'})
  await p.goto(url)
  await p.evaluate(()=>document.fonts.ready)
  await expect(p.locator('#name')).toHaveText('Wire Runner')
})
test.afterEach(()=>{expect(errors).toEqual([])})
const shot=(p,name)=>p.screenshot({path:path.join(still,'review-'+name+'.png'),fullPage:true})
test('voice deck appearance and playback',async({page:p})=>{
  await shot(p,'desktop')
  await p.click('#play')
  await p.waitForFunction(()=>document.querySelector('#seek').value>65,null,{timeout:2500})
  await p.keyboard.press('Space')
  await p.click('#dry')
  await p.setViewportSize({width:390,height:844})
  await shot(p,'mobile')
  await p.click('#castFilter')
  await shot(p,'filter')
})

test('every preview plays locally with a matching duration and a real signal', async ({page:p})=>{
  test.setTimeout(300000)
  const {voiceDeck:deck} = await p.evaluate(()=>({voiceDeck:window.voiceDeck}))
  expect(deck.takes).toHaveLength(411)
  expect(deck.actors).toHaveLength(11)
  expect(Object.keys(deck.scenes)).toHaveLength(28)
  expect(new Set(deck.takes.map(t=>t.hash)).size).toBe(411)
  expect(new Set(deck.takes.map(t=>t.id)).size).toBe(411)
  expect(deck.takes.filter(t=>t.pilot)).toHaveLength(33)
  expect(deck.takes.filter(t=>t.check)).toHaveLength(2)
  for(const [i,a] of deck.actors.entries()){
    const lines=deck.takes.filter(t=>t.role===i)
    expect(lines.length).toBe(i===0?5:i<5?31:47)
    expect(lines[0].words).toBe('I heard something.')
    expect(lines.every(t=>t.words && !/[\[\]]/.test(t.words))).toBeTruthy()
    expect(fs.existsSync(path.join(audio,'review/media/heads/'+a.art+'.webp'))).toBeTruthy()
  }
  const list=deck.takes.flatMap(t=>['dry','gear','room','inside','outside'].flatMap(mode=>{
    if(!['dry','gear'].includes(mode)) return t[mode]?[{file:'audio/'+t[mode]+'.mp3',seconds:t.length+.45,channels:2}]:[]
    return [{file:'audio/'+t.file+'-'+mode+'.mp3',seconds:t.length,channels:1}]
  }))
  const special=deck.takes.filter(t=>t.inside && t.outside)
  if(special.length) {
    expect(special).toHaveLength(22)
    expect(new Set(special.map(t=>t.role)).size).toBe(11)
  }
  expect(list).toHaveLength((deck.takes[0].room?1233:822)+special.length*2)
  const issues=await p.evaluate(async list=>{
    const bad=[]
    async function play(){
      const audio=new Audio()
      while (list.length){
        const {file,seconds}=list.pop()
        await new Promise(resolve=>{
          const timeout=setTimeout(()=>{bad.push('Timed out '+file); resolve()},8000)
          audio.onloadedmetadata=()=>{
            clearTimeout(timeout)
            if(!(Math.abs(audio.duration-seconds)<.12))bad.push('Duration of '+file+' '+audio.duration)
            resolve()
          }
          audio.onerror=()=>{clearTimeout(timeout);bad.push('Load '+file);resolve()}
          audio.src=file
        })
      }
    }
    await Promise.all(Array.from({length:5},play))
    return bad
  },list)
  expect(issues).toEqual([])
  await p.evaluate(()=>{window.dec=new OfflineAudioContext(1,48000,48000)})
  const bad=[]
  for(let i=0; i<list.length; i+=36){
    const bundle=list.slice(i,i+36).map(v=>({...v,data:fs.readFileSync(path.join(audio,'review',v.file)).toString('base64')}))
    const trial=await p.evaluate(async batch=>Promise.all(batch.map(async ({file,seconds,channels,data})=>{
      const bytes=Uint8Array.from(atob(data),c=>c.charCodeAt(0))
      const pcm=await window.dec.decodeAudioData(bytes.buffer)
      const a=pcm.getChannelData(0)
      let peak=0, total=0, overload=0
      for(const x of a) {peak=Math.max(peak,Math.abs(x));total+=x*x;if(Math.abs(x)>=1)overload++}
      let right=0
      if(channels===2)for(const v of pcm.getChannelData(1)){
        right+=v*v
        if(Math.abs(v)>=1)overload++
      }
      // A swallowed player's own scream is centred. The two distant previews
      // place the source on the right, each at a different angle.
      const balance = file.endsWith('-inside.mp3') ? right>.8*total && right<1.15*total :
          file.endsWith('-outside.mp3') ? right>2.5*total && right<4.5*total : right>total*1.2
      if(pcm.numberOfChannels!==channels || (channels===2 && !balance) || Math.abs(pcm.duration-seconds)>.08 ||
         !Number.isFinite(peak) || overload>1 || peak<.018 || total/a.length<1e-5)
        return {file,seconds,actual:pcm.duration,peak,overload,ms:total/a.length,balance:right/total}
      return null
    })),bundle)
    bad.push(...trial.filter(Boolean))
  }
  expect(bad).toEqual([])
})


const cue = p=>p.locator('#words')
const ctrl = (p,id)=>p.locator('#'+id)
const filter = async(p,id,text)=>{
  await p.click('#'+id+'Filter')
  await p.locator('#modal button').filter({hasText:text}).first().click()
}
const search = async(p,text)=>{
  await p.click('#search')
  await p.fill('input[type="search"]',text)
  await p.getByRole('searchbox').press('Enter')
}
const drag = async(p,dx,dy=0)=>{
  const b=await p.locator('#portrait').boundingBox()
  await p.mouse.move(b.x+b.width*.6,b.y+b.height*.45)
  await p.mouse.down()
  await p.mouse.move(b.x+b.width*.6+dx,b.y+b.height*.45+dy,{steps:6})
  await p.mouse.up()
}
test('swipe, skip, compare mixes, restore and undo without data loss',async({page:p})=>{
  const words=cue(p)
  await expect(words).toContainText('I heard something.')
  await expect(p.locator('#done')).toHaveText('0')
  await expect(p.locator('#undo')).toBeDisabled()
  await drag(p,32)
  await drag(p,0,160)
  await expect(p.locator('#done')).toHaveText('0')
  await p.keyboard.press('Space')
  await p.waitForFunction(()=>+document.querySelector('#seek').value>100)
  await p.keyboard.press('f')
  await expect(ctrl(p,'dry')).toHaveAttribute('aria-pressed','true')
  await p.waitForFunction(()=>+document.querySelector('#seek').value>220)
  await p.keyboard.press('Space')
  await expect(ctrl(p,'play')).toHaveAttribute('aria-label','Play')
  await p.locator('#seek').fill('700')
  await p.keyboard.press('f')
  await expect.poll(async()=>Number(await ctrl(p,'seek').inputValue())).toBeGreaterThan(660)
  if(await ctrl(p,'room').isVisible()){
    await p.keyboard.press('g')
    await expect(ctrl(p,'room')).toHaveAttribute('aria-pressed','true')
    await expect.poll(async()=>Number(await ctrl(p,'seek').inputValue())).toBeGreaterThan(470)
    await p.keyboard.press('g')
  }
  await p.click('#level',{position:{x:12,y:12}})
  await p.click('#mute')
  await expect(ctrl(p,'mute')).toHaveAttribute('aria-label','Unmute')
  await p.click('#mute')
  await p.keyboard.press('r')
  await expect.poll(async()=>Number(await ctrl(p,'seek').inputValue())).toBeLessThan(550)
  await drag(p,238)
  await expect(ctrl(p,'approvedCount')).toHaveText('1')
  await expect(words).toContainText("I'll fucking kill you!")
  await p.waitForFunction(()=>+document.querySelector('#seek').value>45)
  await p.click('#auto')
  await drag(p,-198)
  await expect(ctrl(p,'ditchedCount')).toHaveText('1')
  await expect(words).toContainText("Oh shit!")
  await expect(ctrl(p,'play')).toHaveAttribute('aria-label','Play')
  await p.click('#skip')
  const selected=await words.textContent()
  await expect(words).toContainText('Get it off me!')
  await p.reload()
  await expect(words).toHaveText(selected)
  await expect(ctrl(p,'auto')).toHaveAttribute('aria-checked','false')
  await expect(ctrl(p,'done')).toHaveText('2')
  await p.keyboard.press('z')
  await expect(words).toContainText("I'll fucking kill you!")
  await expect(ctrl(p,'done')).toHaveText('1')
  await p.click('#undo')
  await expect(ctrl(p,'done')).toHaveText('0')
  await expect(words).toContainText("I heard something.")
  await p.keyboard.press('ArrowLeft')
  await expect(words).toContainText("I'll fucking kill you!")
  await p.keyboard.press('ArrowRight')
  await expect(words).toContainText("Oh shit!")
  await p.keyboard.press('ArrowDown')
  await expect(words).toHaveText(selected)
  await filter(p,'status','Ditched')
  await expect(words).toContainText("I heard something.")
  await p.click('#approve')
  await expect(ctrl(p,'finish')).toBeVisible()
  await expect(ctrl(p,'done')).toHaveText('2')
  await expect(ctrl(p,'approvedCount')).toHaveText('2')
  await p.click('#undo')
  await expect(words).toContainText("I heard something.")
  await expect(ctrl(p,'ditchedCount')).toHaveText('1')
  await p.click('#note')
  await p.click('button:text("Return to queue")')
  await p.click('#resume')
  await expect(words).toContainText("I heard something.")
})
test('filters compare performances in order, distinguish partners and allow notes',async({page:p})=>{
  await filter(p,'scene','Ask a partner')
  await expect(ctrl(p,'position')).toHaveText('60 takes in queue')
  await p.click('#skip')
  await expect(ctrl(p,'name')).toHaveText('Flood Warden')
  await p.click('#bio')
  await expect(ctrl(p,'modalBody')).toContainText('cigarette packet')
  await p.keyboard.press('Escape')
  await filter(p,'cast','Relief shift')
  await expect(ctrl(p,'name')).toHaveText('Flood Warden')
  await expect(ctrl(p,'actor')).toHaveText('Dead Current / Relief')
  await expect(ctrl(p,'position')).toHaveText('10 takes in queue')
  await p.click('#note')
  await ctrl(p,'memo').fill('Keep it low. <em>Try a whisper</em>')
  await p.keyboard.press('Control+Enter')
  await filter(p,'status','With notes')
  await expect(ctrl(p,'position')).toHaveText('1 take in queue')
  await expect(ctrl(p,'skip')).toBeDisabled()
  await p.click('#note')
  await expect(ctrl(p,'memo')).toHaveValue('Keep it low. <em>Try a whisper</em>')
  await p.keyboard.press('Escape')
  await search(p,'boat-venin-01')
  await expect(ctrl(p,'name')).toHaveText('Marsh Patrol')
  await expect(ctrl(p,'castFilter')).toContainText('All voices')
  await expect(ctrl(p,'statusFilter')).toContainText('All takes')
  await filter(p,'status','Listen again')
  await expect(ctrl(p,'position')).toHaveText('2 takes in queue')
  await p.click('#check')
  await expect(ctrl(p,'modalBody')).toContainText('Split up')
  await p.keyboard.press('Escape')
  await p.click('#skip')
  await p.click('#check')
  await expect(ctrl(p,'modalBody')).toContainText('warden-venin-01')
  await p.keyboard.press('Escape')
  await p.click('#approve')
  await expect(ctrl(p,'position')).toHaveText('1 take in queue')
  await p.click('#ditch')
  await expect(ctrl(p,'finishTitle')).toHaveText('Queue complete')
  await p.click('#undo')
  await p.click('#undo')
  await expect(ctrl(p,'position')).toHaveText('2 takes in queue')
  await p.click('#help')
  await expect(ctrl(p,'modalBody')).toContainText('Dry / gear')
  await p.keyboard.press('Escape')
  await filter(p,'scene','Halo charge')
  await expect(ctrl(p,'finishTitle')).toHaveText('No matching takes')
  await p.click('#resume')
  await expect(ctrl(p,'position')).toHaveText('411 takes in queue')
})


async function getDownload(p,text){
  const [d]=await Promise.all([
    p.waitForEvent('download'), p.locator('#modalBody button').filter({hasText:text}).click()
  ])
  return fs.readFileSync(await d.path(),'utf8')
}
async function upload(p,obj){
  await p.locator('input[type=file]').setInputFiles({
    name:'Saved decisions.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(obj))
  })
}
test('restores a portable backup, skips stale recordings and exports retakes safely',async({page:p})=>{
  await p.keyboard.press('ArrowRight')
  await p.keyboard.press('n')
  await p.fill('#memo','=1+2\nTry a quieter "please".')
  await p.click('button:text("Save note")')
  await p.keyboard.press('ArrowLeft')
  const next=await cue(p).innerText()
  await p.click('#export')
  const file=JSON.parse(await getDownload(p,'Save complete'))
  expect(file.summary).toEqual({approved:1,ditched:1,pending:409,done:2,notes:1})
  expect(file.decisions).toHaveLength(411)
  expect(file.decisions[0].hash).toHaveLength(64)
  const csv=await getDownload(p,'Export retakes')
  expect(csv).toContain('wire-contact-00')
  expect(csv).not.toContain('wire-heard-00')
  expect(csv).toContain("\"'=1+2")
  expect(csv).toContain('""please""')
  await p.evaluate(()=>localStorage.clear())
  await p.reload()
  await expect(ctrl(p,'done')).toHaveText('0')
  await p.click('#export')
  const corrupted=structuredClone(file)
  corrupted.decisions[1].note=null
  await upload(p,corrupted)
  await expect(ctrl(p,'modalTitle')).toHaveText('Could not restore')
  await expect(ctrl(p,'done')).toHaveText('0')
  await p.keyboard.press('Escape')
  await p.click('#export')
  const stale=structuredClone(file)
  stale.decisions[0].hash='0'.repeat(64)
  await upload(p,stale)
  await expect(ctrl(p,'modalBody')).toContainText('1 unknown or changed')
  await p.getByText('Restore matching decisions').click()
  await expect(ctrl(p,'done')).toHaveText('1')
  await p.click('#export')
  await upload(p,file)
  await p.getByText('Restore matching decisions').click()
  await expect(ctrl(p,'done')).toHaveText('2')
  await expect(cue(p)).toHaveText(next)
  await p.reload()
  await expect(ctrl(p,'ditchedCount')).toHaveText('1')
  await filter(p,'status','With notes')
  await p.click('#note')
  await expect(ctrl(p,'memo')).toHaveValue('=1+2\nTry a quieter "please".')
  await p.keyboard.press('Escape')
  await p.click('#approve')
  await p.click('#export')
  await upload(p,file)
  await expect(ctrl(p,'modalBody')).toContainText('0 newer')
  await p.keyboard.press('Escape')
  await expect(ctrl(p,'approvedCount')).toHaveText('2')
})
test('one decision per gesture, real touch and animation, resuming mid-swipe',async({page:p})=>{
  await p.emulateMedia({reducedMotion:'no-preference'})
  await p.setViewportSize({width:390,height:844})
  const session=await p.context().newCDPSession(p)
  await session.send('Emulation.setTouchEmulationEnabled',{enabled:true})
  const touch=async(type,x,y)=>session.send('Input.dispatchTouchEvent',{
    type,touchPoints:type==='touchEnd'||type==='touchCancel'?[]:[{x,y}],modifiers:0
  })
  await touch('touchStart',100,250)
  await touch('touchMove',145,252)
  await touch('touchEnd')
  await expect(ctrl(p,'done')).toHaveText('0')
  await touch('touchStart',150,250)
  await touch('touchMove',290,252)
  await expect(ctrl(p,'stamp')).toHaveText('Approve')
  await shot(p,'swipe')
  await touch('touchCancel')
  await expect(ctrl(p,'done')).toHaveText('0')
  await touch('touchStart',150,250)
  await touch('touchMove',285,251)
  await touch('touchEnd')
  await expect(ctrl(p,'approvedCount')).toHaveText('1')
  await expect(cue(p)).toContainText("I'll fucking kill you!")
  await touch('touchStart',250,250)
  await touch('touchMove',88,252)
  await touch('touchEnd')
  await p.reload()
  await expect(ctrl(p,'done')).toHaveText('2')
  await expect(ctrl(p,'ditchedCount')).toHaveText('1')
  await expect(cue(p)).toContainText("Oh shit!")
  await p.click('#undo')
  await expect(ctrl(p,'done')).toHaveText('1')
  await p.click('#undo')
  await expect(ctrl(p,'done')).toHaveText('0')
})
test('completion, undo the last vote and navigate approved and pending takes',async({page:p})=>{
  await p.evaluate(()=>{
    const all=window.voiceDeck.takes
    for(const {id,hash} of all.slice(0,-1)){
      localStorage.setItem('dc.voice.v1.'+id,JSON.stringify({hash,verdict:'approved',note:'',at:Date.now()}))
    }
  })
  await p.reload()
  await expect(ctrl(p,'done')).toHaveText('410')
  await expect(ctrl(p,'skip')).toBeDisabled()
  await p.click('#ditch')
  await expect(ctrl(p,'finishTitle')).toHaveText('Every take reviewed')
  await p.reload()
  await expect(ctrl(p,'finishTitle')).toHaveText('Every take reviewed')
  await p.click('#resume')
  await expect(ctrl(p,'modalBody')).toContainText('410 approved')
  const file=JSON.parse(await getDownload(p,'Save complete'))
  expect(file.summary.done).toBe(411)
  expect(file.decisions.at(-1).verdict).toBe('ditched')
  await p.keyboard.press('Escape')
  await p.click('#undo')
  await expect(ctrl(p,'position')).toHaveText('1 take in queue')
  await expect(cue(p)).toContainText('Get it off him!')
  await p.click('#approve')
  await filter(p,'status','Approved')
  await expect(ctrl(p,'position')).toHaveText('411 takes in queue')
})
test('failed preview and disabled browser storage have visible recovery paths',async({page:p})=>{
  await p.addInitScript(()=>{
    Object.defineProperty(window,'localStorage',{get:()=>{throw Error('No storage')}})
  })
  await p.route('**/*-gear.mp3',r=>r.abort())
  await p.reload()
  await expect(p.locator('#saved')).toHaveText('Export to save')
  await expect(ctrl(p,'audioError')).toBeVisible()
  await expect(ctrl(p,'approve')).toBeDisabled()
  await p.keyboard.press('ArrowRight')
  await expect(ctrl(p,'done')).toHaveText('0')
  await p.click('#dry')
  await expect(ctrl(p,'audioError')).toBeHidden()
  await p.click('#approve')
  await expect(ctrl(p,'done')).toHaveText('1')
  await p.click('#export')
  expect(JSON.parse(await getDownload(p,'Save complete')).summary.done).toBe(1)
})


test('all captions, directions and cast labels fit across compact and wide windows',async({page:p})=>{
  const overflow=[]
  for (const [width,height] of [[320,568],[360,640],[375,667],[390,844],[430,932],[768,1024],[801,680],[1024,768],[1152,781],[1280,720],[1366,768],[1440,900],[1920,1080]]){
    await p.setViewportSize({width,height})
    const bad=await p.evaluate(()=>{
      const d=window.voiceDeck,$=id=>document.getElementById(id)
      const hidden=el=>el.scrollWidth>el.clientWidth+2
      const measure=id=>$(id).getBoundingClientRect()
      const stats={text:[],heads:[],labels:[],offscreen:0}
      $('approvedCount').textContent='410'
      $('ditchedCount').textContent='1'
      $('done').textContent='411'
      if (document.documentElement.scrollWidth>innerWidth || measure('summary').right>innerWidth || hidden($('summary'))) stats.labels.push('summary')
      for (const a of d.actors) {
        $('name').textContent=a.name
        $('name').classList.toggle('long',a.name.length>13)
        $('role').textContent=a.role
        $('actor').textContent=a.voice
        $('gear').textContent=a.filter==='Pressure mask'?'Pressure':a.filter
        if ([document.querySelector('.byline'),$('name'),$('monitor')].some(hidden)) stats.heads.push(a.name+' '+a.role)
      }
      for (const t of d.takes){
        $('words').textContent='“'+t.words+'”'
        $('words').classList.toggle('long',t.words.length>43)
        $('direction').textContent=t.direction
        $('scene').textContent=d.scenes[t.scene]
        $('verdict').textContent='Approved'
        $('check').hidden=!t.check
        if(measure('words').top<measure('scene').bottom-1 || measure('direction').bottom>measure('player').top-1 || hidden($('words')) || hidden($('direction'))) stats.text.push(t.id)
        if(measure('note').right > document.querySelector('.panel').getBoundingClientRect().right ||
          measure('scene').right > measure('verdict').left || measure('verdict').right > measure('note').left ||
          hidden($('scene')) || measure('scene').height > 24)stats.labels.push(t.id)
        stats.offscreen=Math.max(stats.offscreen,Math.ceil(measure('approve').bottom-innerHeight))
      }
      return {text:stats.text.slice(0,4),count:stats.text.length,heads:stats.heads,labels:stats.labels.slice(0,3),below:stats.offscreen}
    })
    if(bad.count||bad.heads.length||bad.labels.length||bad.below>0)overflow.push({width,height,...bad})
  }
  expect(overflow).toEqual([])
})


test('a full 411-card run can be staged against the exact source masters',async({page:p})=>{
  const trail=await p.evaluate(async()=>{
    const ids=[]
    const decide = i=>document.getElementById(['approve','ditch','skip'][i%3]).click()
    for(let i=0;i<411;i++){
      ids.push(document.getElementById('scene').title)
      decide(i)
      if(i%100===99)await new Promise(r=>setTimeout(r,0))
    }
    return ids
  })
  expect(new Set(trail).size).toBe(411)
  await expect(ctrl(p,'done')).toHaveText('274')
  await expect(ctrl(p,'position')).toHaveText('137 takes in queue')
  await p.reload()
  await expect(ctrl(p,'done')).toHaveText('274')
  await p.click('#export')
  const json=await getDownload(p,'Save complete')
  const temp=fs.mkdtempSync(path.join(still,'test-selection-'))
  try{
    fs.writeFileSync(path.join(temp,'backup.json'),json)
    fs.copyFileSync(path.join(audio,'catalogue.json'),path.join(temp,'catalogue.json'))
    const root=path.resolve(__dirname,'../..')
    const code=[
      'import sys, json',
      'from pathlib import Path',
      'sys.path.insert(0,"tools")',
      'import voice_selection as select',
      'folder=Path(sys.argv[1])',
      'out,counts=select.stage(folder/"backup.json", folder)',
      'assert counts == dict(approved=137,ditched=137,pending=137)',
      'assert len(list(out.rglob("*.wav")))==137',
      'assert len(json.loads((out/"approved.json").read_bytes())["takes"])==137'
    ].join('\n')
    require('node:child_process').execFileSync('python3',['-B','-c',code,temp],{cwd:root})
  } finally {
    fs.rmSync(temp,{force:true,recursive:true})
  }
})


test('closing the browser and reopening the same folder restores the exact take and notes',async({playwright})=>{
  const profile=fs.mkdtempSync(path.join(still,'review-profile-'))
  const launch=()=>playwright.chromium.launchPersistentContext(profile,{headless:true,reducedMotion:'reduce'})
  let browser
  try{
    browser=await launch()
    const first=browser.pages()[0]
    await first.goto(url)
    await first.click('#note')
    await first.locator('#memo').fill('Take half a breath before the question.')
    await first.click('button:text("Save note")')
    await first.click('#ditch')
    await expect(ctrl(first,'done')).toHaveText('1')
    await first.click('#skip')
    const quote=await cue(first).innerText()
    await browser.close()
    browser=await launch()
    const second=browser.pages()[0]
    await second.goto(url)
    await expect(ctrl(second,'done')).toHaveText('1')
    await expect(cue(second)).toHaveText(quote)
    await second.click('#undo')
    await second.click('#note')
    await expect(ctrl(second,'memo')).toHaveValue('Take half a breath before the question.')
  }finally{
    await browser?.close()
    fs.rmSync(profile,{force:true,recursive:true})
  }
})


test('cast sampler matches the reel, keeps all voices distinct and leaves the rest pending',async({page:p})=>{
  const cues=fs.readFileSync(path.join(audio,'Relay 09 - Eleven Voices.txt'),'utf8').trim().split('\n')
    .map(line=>line.match(/\(([^)]+)\)$/)[1])
  await filter(p,'status','Pilot lines')
  await expect(ctrl(p,'position')).toHaveText('33 takes in queue')
  await filter(p,'status','New recordings')
  await expect(ctrl(p,'position')).toHaveText('378 takes in queue')
  await filter(p,'status','Cast sampler')
  const order=await p.evaluate(()=>{
    const result=[]
    for(let i=0;i<11;i++){
      result.push([document.getElementById('actor').textContent,document.getElementById('scene').title])
      document.getElementById(i%2?'ditch':'approve').click()
    }
    return result
  })
  expect(order.map(v=>v[1])).toEqual(cues)
  expect(new Set(order.map(v=>v[0])).size).toBe(11)
  await expect(ctrl(p,'finishTitle')).toHaveText('Queue complete')
  await expect(ctrl(p,'done')).toHaveText('11')
  await p.click('#resume')
  await expect(ctrl(p,'position')).toHaveText('400 takes in queue')
  await filter(p,'status','Pilot lines')
  // The sampler includes Wire's "I heard something" wheel take.
  await expect(ctrl(p,'position')).toHaveText('32 takes in queue')
})


test('Undertide compares both perspectives of one recording without deciding it',async({page:p})=>{
  test.skip(!await p.evaluate(()=>voiceDeck.takes.some(t=>t.inside)),'Render stereo perspectives first')
  await filter(p,'status','Undertide screams')
  await expect(ctrl(p,'position')).toContainText('22 takes')
  await expect(ctrl(p,'gear')).toHaveText('Inside')
  await expect(ctrl(p,'room')).toHaveText('Outside')
  const caption=await ctrl(p,'words').textContent()
  await ctrl(p,'play').click()
  for (const id of ['room','dry','gear']) {
    await ctrl(p,id).click()
    await expect(ctrl(p,id)).toHaveAttribute('aria-pressed','true')
    await expect(ctrl(p,'words')).toHaveText(caption)
    await expect(ctrl(p,'audioError')).toHaveText('')
  }
  await expect(ctrl(p,'done')).toHaveText('0')
  await shot(p,'undertide')
  await filter(p,'status','Unreviewed')
  await expect(ctrl(p,'room')).toHaveText('Room')
  await expect(ctrl(p,'gear')).not.toHaveText('Inside')
})
