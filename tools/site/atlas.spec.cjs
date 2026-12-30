'use strict'
const {test,expect,base,serve,shot}=require('./serve-pages.cjs')
const encounters=require('../../design/maps/archive/occupied.json')
serve()
const atlas=base+'atlas/index.html'
test('a key search links the job, the other district and the two-door room',async({page})=>{
  for(const [width,job,lead,room,name] of [[1390,'HL179','PKS1','HRK1','Radio shop key'],[379,'PL317','HKS4','PRK4','Rescue key']]){
    await page.setViewportSize({width,height:814})
    await page.goto(atlas+'#map?district='+job[0]+'&pin='+job)
    const card=page.locator('#readout')
    await expect(card).toContainText(name)
    await card.locator('.contract-links a[href$="pin='+lead+'"]').click()
    await expect(card.locator('h2')).toHaveText(name)
    await expect(card).toContainText('At most one copy')
    await expect(card.getByRole('link',{name:'Inspect '+name+' in 3D'})).toBeVisible()
    await card.locator('.key-model img').evaluate(img=>img.decode())
    await card.locator('.contract-links a[href$="pin='+room+'"]').click()
    await expect(card).toContainText('Both doors stay open')
    await expect(card.locator('.result[data-pin="'+job+'"]')).toBeVisible()
    await card.locator('.go-detail').first().click()
    await expect(card.locator('.structure')).toContainText('2 entrances · Locked')
    await card.locator('.ground-row[data-pin="'+room+'"]').click()
    await expect(card).toContainText('either reader')
    await card.locator('.key-model').click()
    await expect(page).toHaveURL(/#topology\?id=stash-(radiokey|rescuekey)/)
    await expect(page.locator('.mesh-actions')).toBeVisible()
  }
})
async function plateReady(page){
  // A same-page deep link may finish before the plan image paints.
  // Check a patch on the map itself before keeping the screenshot.
  await page.waitForFunction(()=>{
    const el=document.querySelector('#district')
    const ctx=el.getContext('2d'),x=Math.floor(el.width*.4),y=Math.floor(el.height*.5)
    const pixels=ctx.getImageData(x-80,y-80,160,160).data
    let drawn=0
    for(let i=0;i<pixels.length;i+=4)if(pixels[i]+pixels[i+1]+pixels[i+2]>135)drawn++
    return drawn>2000
  })
}
test('both district links, matching plates and live camera positions',async({page})=>{
  await page.goto(base+'index.html#world')
  await expect(page.locator('#open-district')).toHaveAttribute('href',/district=H/)
  await page.locator('#district-tabs button').nth(1).click()
  await expect(page.locator('#open-district')).toHaveAttribute('href',/district=P/)
  await page.click('#watch-post')
  await expect(page.locator('#readout h2')).toContainText('Furnace Control')
  await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/PN001.webp')
  await page.click('.scatter')
  await expect(page.locator('.scatter')).toHaveAttribute('aria-pressed','true')
  await page.click('.open-shot')
  await expect(page.locator('#walk small').first()).toContainText('+'+encounters.PN001.seconds+'s')
  await page.locator('#walk .angles [data-move]').first().click()
  await expect(page.locator('#walk .plate')).not.toHaveAttribute('src','views/PN001.webp')
  await page.click('#to-map')
  await page.click('#dismiss')
  await page.click('[data-skin="compare"]')
  await expect(page.locator('#mixture-amount')).toHaveValue('50')
  await page.click('[data-blend="cut"]')
  await page.locator('#mixture-amount').press('ArrowRight')
  await expect(page).toHaveURL(/blend=51/)
  await expect(page).toHaveURL(/split=1/)
  await page.click('[data-zone="H"]')
  await expect(page.locator('h1')).toHaveText('Highcross')
  await expect(page.locator('[data-filter="building"] b')).toHaveText('249')
  await plateReady(page)
  await shot(page,'atlas-plates')
  await page.click('[data-skin="plan"]')
  await page.fill('#look','H-001')
  await page.locator('#answers [data-pin="H-001"]').click()
  await expect(page.locator('#readout')).toContainText('2 entrances')
  await page.click('#bookmark')
  await page.reload()
  await expect(page.locator('#bookmark')).toHaveAttribute('aria-pressed','true')
  await page.click('#dismiss')
  await page.click('[data-only="loot"]')
  await expect(page.locator('[data-filter="ammo"]')).toHaveAttribute('aria-pressed','true')
  await page.click('[data-only="threats"]')
  await expect(page.locator('#reel button')).toHaveCount(106)
  await page.click('#activity')
  await page.click('[data-band="1"]')
  await expect(page).toHaveURL(/activity=1/)
})
test('building access and photo locations have independent counts and filters',async({page})=>{
  const buildings=page.locator('[data-filter="building"]')
  const indoor=page.locator('[data-filter="room"]')
  const street=page.locator('[data-filter="camera"]')
  const photos=page.getByRole('region',{name:'Photo locations'})
  for(const [key,buildingsCount,floors,doors,inside,outside] of [
    ['H',249,170,274,54,95],['P',103,118,354,81,84]
  ]){
    await page.goto(atlas+'#map?district='+key+'&layers=building')
    await expect(buildings).toHaveAccessibleName('Buildings, '+buildingsCount)
    await expect(buildings).toHaveAccessibleDescription(floors+' floors · '+doors+' entrances')
    await expect(page.locator('.roof-key')).toHaveCount(1)
    await expect(page.locator('.roof-key span')).toHaveText(key==='H'?['Enterable 105','Sealed 144']:['Enterable 99','Sealed 4'])
    await expect(photos.locator('[data-filter]')).toHaveCount(2)
    await expect(indoor).toHaveAccessibleName('Interior photos, '+inside)
    await expect(street).toHaveAccessibleName('Street photos, '+outside)
    await indoor.click()
    await expect(buildings).toHaveAttribute('aria-pressed','true')
    await expect(street).toHaveAttribute('aria-pressed','false')
    await expect(page.locator('#film-type')).toHaveValue('room')
    await expect(page.locator('#reel button')).toHaveCount(inside)
    await page.locator('#reel button[data-pin$="-ammo"]').click()
    await page.reload()
    await expect(page.locator('#film-type')).toHaveValue('room')
    await expect(page.locator('.card-top .tag')).toHaveText('Interior photo')
    await page.getByRole('button',{name:'Open photo',exact:true}).click()
    await expect(page.getByRole('dialog',{name:'Photo viewer'})).toBeVisible()
    await page.click('#close-walk')
    await page.click('#dismiss')
    await buildings.click()
    await page.reload()
    await expect(buildings).toHaveAttribute('aria-pressed','false')
    await expect(indoor).toHaveAttribute('aria-pressed','true')
    await expect(page.locator('#reel button')).toHaveCount(inside)
    await street.click()
    await expect(page.locator('#reel button')).toHaveCount(outside)
    await photos.getByRole('button',{name:'Hide photo locations'}).click()
    await expect(page.locator('[data-filter][aria-pressed="true"]')).toHaveCount(0)
    await page.fill('#look','interiors')
    if(inside>50)await page.click('#next-match')
    await expect(page.locator('#matches .result')).toHaveCount(inside)
    await expect(page.locator('#next-match')).toHaveCount(0)
  }
})
test('building counts and floor details fit narrow screens',async({page})=>{
  for(const [width,height,key,floors] of [[320,650,'H','2 floors'],[800,890,'P','2 floors']]){
    await page.setViewportSize({width,height})
    await page.goto(atlas+'#map?district='+key)
    if(width===320)await page.click('#layers')
    const buildings=page.locator('[data-filter="building"]')
    await expect(buildings).toBeVisible()
    expect(await buildings.evaluate(el=>el.scrollWidth<=el.clientWidth&&
      ['span','small'].every(tag=>{
        const line=el.querySelector(tag)
        return line.clientHeight<=Math.ceil(parseFloat(getComputedStyle(line).lineHeight))
      }))).toBe(true)
    await buildings.click()
    await page.fill('#look',key+'-001')
    await page.locator('#answers [data-pin="'+key+'-001"]').click()
    const details=page.locator('#readout .structure')
    await expect(details).toHaveCount(1)
    await expect(details).toBeInViewport({ratio:.99})
    await expect(details).toContainText('Enterable')
    await expect(details).toContainText(floors)
    await expect(details.locator('.ground-row.plot')).toContainText(key==='H'?'Union block':'Timber conversion')
    await expect(details.locator('.door-paths')).toBeVisible()
    expect(await details.evaluate(el=>el.scrollWidth<=el.clientWidth)).toBe(true)
  }
})
test('search a shared garden, fit its plot and save a closer view of the common ground',async({page})=>{
  for(const [width,height] of [[1376,850],[390,830]]){
    await page.setViewportSize({width,height})
    await page.goto(atlas+'#map?district=H&layers=building')
    if(width===390)await page.click('#layers')
    await page.fill('#look','Shared drying green')
    await page.locator('#answers [data-pin="H-001"]').click()
    const info=page.locator('#readout')
    await info.getByRole('button',{name:'Show whole plot · Union block'}).click()
    const view=()=>new URLSearchParams(new URL(page.url()).hash.split('?')[1]).get('view')
    const whole=view()
    await info.getByRole('button',{name:'Show shared space · Shared drying green'}).click()
    const garden=view()
    expect(Number(garden.split(',')[2])).toBeGreaterThan(Number(whole.split(',')[2]))
    await page.reload()
    await expect(info.locator('h2')).toHaveText("Tenants' Union")
    expect(view()).toBe(garden)
  }
})
test('the details card leaves eastern and southern pins visible',async({page})=>{
  for(const [width,height] of [[1440,900],[1030,820],[360,720],[840,390]]){
    await page.setViewportSize({width,height})
    for(const id of ['H06','P02','P07']){
      await page.goto(atlas+'#map?district='+id[0]+'&pin='+id)
      await expect(page.locator('#readout')).toBeVisible()
      await page.locator('.open-shot img').evaluate(img=>img.decode())
      await expect(page).toHaveURL(/view=/)
      // Project the saved map view to a screen point. The card must
      // leave enough space to tap the marker and read its label.
      const visible=await page.evaluate(id=>{
        const view=new URLSearchParams(location.hash.split('?')[1]).get('view')
        const [cx,cz,zoom]=view.split(',').map(Number)
        const {markers,bounds:[x0,z0,x1,z1]}=window['Plates'+id[0]]
        const p=markers.find(k=>k.id===id),phone=Field.mobile()
        const map=document.querySelector('#district').getBoundingClientRect()
        const card=document.querySelector('#readout').getBoundingClientRect()
        const scale=zoom*Math.max(.1,Math.min((map.width-(phone?28:64))/(x1-x0),
          (map.height-(phone?84:80))/(z1-z0)))
        const x=map.left+map.width/2+(p.x-cx)*scale,y=map.top+map.height/2+(p.z-cz)*scale
        return x>map.left&&x<map.right&&y>map.top&&y<map.bottom&&Math.max(card.left-x,card.top-y)>48
      },id)
      expect(visible,id+' at '+width+'px').toBe(true)
    }
  }
})
test('secondary landmarks connect the roof, approach and interior in both light settings',async({page})=>{
  for(const [pin,name,front,room] of [
    ['H04','Outpatients','H-front3','H-inside3'],
    ['P07','Barracks One','P-front6','P-inside6'],
    ['P04','Dispatch Scales','P-front3','P-inside3']
  ]){
    const district=atlas+'#map?district='+pin[0]
    await page.goto(district+'&pin='+pin)
    await expect(page.locator('#readout h2')).toHaveText(name)
    await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+front+'.webp')
    await page.click('.open-shot')
    await page.locator('#walk [data-angle="'+room+'"]').click()
    await page.locator('#walk [data-mode="night"]').click()
    await expect(page.locator('#walk .plate')).toHaveAttribute('src','views/'+room+'-night.webp')
    await page.locator('#walk .plate').evaluate(img=>img.decode())
    await page.click('#close-walk')
    const roof=await page.evaluate(id=>window['Plates'+id[0]].footprints.find(b=>b.pin===id).id,pin)
    await page.goto(district+'&pin='+roof)
    await expect(page.locator('#readout h2')).toHaveText(name)
    await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+room+'.webp')
    await page.fill('#look',name)
    await page.locator('#answers [data-pin="'+pin+'"]').click()
    await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+front+'.webp')
  }
})
test('the places reel reaches each district skyline in blackout',async({page})=>{
  for(const [key,tag] of [['H','H-feature3'],['P','P-feature8']]){
    await page.goto(atlas+'#map?district='+key)
    await page.locator('#reel [data-pin="'+tag+'"]').click()
    await page.click('.open-shot')
    await page.locator('#walk [data-mode="night"]').click()
    await expect(page.locator('#walk .plate')).toHaveAttribute('src','views/'+tag+'-night.webp')
    await page.locator('#walk .plate').evaluate(img=>img.decode())
  }
})
test('open every moving shot in its own district with no private media',async({page})=>{
  for(const k of ['H','P']){
    await page.goto(atlas+'#map?district='+k)
    await expect(page.locator('[data-filter="patrol"] b')).toHaveText('40')
    await page.selectOption('#film-type','occupied')
    const entries=page.locator('#reel button')
    await expect(entries).toHaveCount(106)
    for(let i=0;i<106;i++){
      await entries.nth(i).click()
      await page.locator('.open-shot img').evaluate(img=>img.decode())
      const id=await entries.nth(i).getAttribute('data-pin')
      await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+id+'.webp')
      await expect(page.locator('#readout .caption')).toContainText('In motion · +'+encounters[id].seconds+'s')
      await expect(page.locator('.field-key')).toBeVisible()
      await expect(page.locator('[data-actor]').first()).toBeVisible()
    }
    expect(await page.evaluate(()=>performance.getEntriesByType('resource').map(r=>r.name).filter(n=>/archive\/data|captures\/local/.test(n)))).toEqual([])
  }
})
test('every district has an accurate paired roll, shutter pins and conditional extractions',async({page})=>{
  for(const [key,name,tins] of [['H','Control Room',18],['P','Furnace Control',28]]){
    await page.goto(atlas+'#map?district='+key+'&pin='+key+'01')
    await expect(page.locator('#readout h2')).toHaveText(name)
    await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+key+'-front0.webp')
    await page.click('.open-shot')
    await page.locator('#walk [data-angle="'+key+'-inside0"]').click()
    await page.locator('#walk [data-mode="night"]').click()
    await page.locator('#walk .plate').evaluate(img=>img.decode())
    await expect(page.locator('#walk .plate')).toHaveAttribute('src','views/'+key+'-inside0-night.webp')
    await page.click('#close-walk')
    await page.reload()
    await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+key+'-inside0-night.webp')
    await expect(page.locator('[data-filter="gate"] b')).toHaveText('14')
    await expect(page.locator('[data-filter="job"] b')).toHaveText('15')
    await expect(page.locator('[data-filter="ammo"] b')).toHaveText(''+tins)
    await page.fill('#look',key+'P01')
    await page.locator('#answers [data-pin="'+key+'P01"]').click()
    await expect(page.locator('#readout .result')).toHaveCount(3)
    await expect(page.locator('#readout .result').first()).toHaveAttribute('data-pin',key+'N017')
    await page.locator('#readout .result').nth(1).click()
    await expect(page.locator('#readout')).toContainText('Guaranteed from the north')
    await shot(page,'atlas-'+key)
  }
})
test('supply pins lead to the correct entrances in rented rooms and factory halls',async({page})=>{
  for(const [key,width] of [['H',1440],['P',375]]){
    await page.setViewportSize({width,height:825})
    await page.goto(atlas+'#map?district='+key)
    await page.waitForFunction(k=>window['Plates'+k]?.markers.length>0,key)
    const pin=await page.evaluate(k=>{
      const {markers,footprints}=window['Plates'+k]
      const hall=footprints.find(h=>h.sector&&Math.abs(h.angle)>1)
      return markers.find(p=>k==='H'?p.layer==='job'&&p.level:p.inside&&p.inside===hall.id)
    },key)
    await page.goto(atlas+'#map?district='+key+'&pin='+pin.id)
    const link=page.locator('#readout .go-detail[data-pin="'+pin.inside+'"]')
    await expect(link).toContainText(pin.building)
    await link.click()
    const card=page.locator('#readout')
    await expect(card.locator('.card-copy h2')).toHaveText(pin.building)
    await expect(card.locator('.structure')).toContainText('entrances')
    await expect(page).toHaveURL(new RegExp('pin='+pin.inside))
    if(key==='P'){
      const view=await card.locator('.open-shot img').getAttribute('src')
      const camera=await page.evaluate(src=>window.PlatesP.views.find(v=>src==='views/'+v.tag+'.webp'),view)
      expect(camera).toMatchObject({kind:'hall',group:pin.inside})
    }
  }
})
test('paired routes keep the same entry and destination on a shareable map',async({page})=>{
  for(const [key,id,width,height] of [['H','HP07',1440,900],['P','PP16',375,812]]){
    await page.setViewportSize({width,height})
    await page.goto(atlas+'#map?district='+key+'&pin='+id)
    const button=page.locator('#readout .compare-walks')
    await expect(button).toHaveAttribute('aria-pressed','false')
    const pin=await page.evaluate(([k,id])=>{
      const data=window['Plates'+k].markers,p=data.find(q=>q.id===id)
      return {to:data.find(q=>q.id===p.walk.to).name,lengths:p.walk.paths.map(path=>path.length)}
    },[key,id])
    await expect(button.locator('b')).toHaveText(['Main · '+pin.lengths[0]+' m','Service · '+pin.lengths[1]+' m'])
    await button.click()
    await expect(button).toHaveAttribute('aria-pressed','true')
    await expect(button).toContainText('Hide routes to '+pin.to)
    await expect(page).toHaveURL(/routes=1/)
    await plateReady(page)
    await shot(page,'atlas-routes-'+key)
    await page.reload()
    await expect(button).toHaveAttribute('aria-pressed','true')
    await button.click()
    await expect(page).not.toHaveURL(/routes=1/)
    await expect(button).toHaveAttribute('aria-pressed','false')
    await page.locator('#readout .result').first().click()
    await expect(page.locator('#readout')).toContainText('Players and AI raiders can arrive here')
    await expect(button).toHaveCount(0)
  }
})
test('cash searches find eligible drawers on both maps',async({page})=>{
  for(const key of 'HP'){
    await page.goto(atlas+'#map?district='+key+'&cash=1')
    const matches=page.locator('#answers .result')
    await expect(page.locator('#look')).toHaveValue('CR')
    await expect(page.locator('#answers .tag')).toHaveText((key==='H'?79:21)+' results')
    await page.locator('#clear').click()
    await expect(page).not.toHaveURL(/cash=1/)
    await expect(page.locator('#answers')).toBeHidden()
    for(const term of ['tills','cash boxes','CR']){
      await page.fill('#look',term)
      await expect(page.locator('#answers .tag')).toHaveText((key==='H'?79:21)+' results')
      await expect(matches.first()).toBeVisible()
    }
    await matches.first().click()
    await expect(page.locator('#readout .under')).toContainText('Extract to move your cash to the stash')
    await expect(page).toHaveURL(/cash=1/)
    await page.reload()
    await expect(page.locator('#readout .under')).toContainText('Extract to move your cash to the stash')
    await expect(page.locator('#look')).toHaveValue('CR')
  }
})
test('both wings lead from the building directory to the furnished floor and the selected search',async({page})=>{
  for(const [key,stair,width] of [['H','HS025',1250],['P','PS012',390]]){
    await page.setViewportSize({width,height:850})
    await page.goto(atlas+'#map?district='+key+'&pin='+stair)
    const card=page.locator('#readout'),plan=card.locator('#stair-plan')
    await expect(card).toContainText('either side to the gallery')
    const data=await page.evaluate(({key,stair})=>window['Plates'+key].markers.find(p=>p.id===stair),{key,stair})
    expect(data.arrivals).toHaveLength(2)
    await card.locator('.go-detail[data-pin="'+data.inside+'"]').click()
    await card.locator('.steps[data-pin="'+stair+'"]').click()
    await expect(plan.locator('svg [aria-label="Branch stair"]')).toHaveCount(1)
    await expect(plan.locator('.tabs button')).toHaveCount(data.levels)
    for(const [i,floor] of data.book.levels.entries()){
      await plan.locator('.tabs button').nth(i).click()
      await expect(plan.locator('[data-search]')).toHaveCount(floor.stock.length)
      expect(await plan.evaluate(el=>el.scrollWidth<=el.clientWidth+1)).toBe(true)
      expect((await plan.locator('svg').boundingBox()).height).toBeGreaterThan(145)
    }
    const id=data.book.levels.at(-1).stock[0][4]
    const search=plan.locator('[data-search="'+id+'"]')
    await search.scrollIntoViewIfNeeded()
    await shot(page,'stairs-'+key)
    if(width<500)await search.click()
    else await search.press('Enter')
    await expect(page).toHaveURL(new RegExp('pin='+id))
    await card.locator('.under > [data-pin="'+stair+'"]').click()
    await expect(plan.locator('[aria-pressed="true"]')).toHaveText('L'+(data.levels-1))
    await expect(search.locator('circle[fill="none"]')).toHaveCount(1)
  }
})
test('loose rack tiers, case cues and routes to upstairs first aid',async({page})=>{
  for(const key of 'HP'){
    await page.goto(atlas+'#map?district='+key)
    await expect(page.locator('[data-filter="stair"] b')).toHaveText(String({H:50,P:18}[key]))
    const pins=await page.evaluate(k=>window['Plates'+k].markers,key)
    await page.click('[data-only="loot"]')
    await expect(page.locator('#film-type')).toHaveValue('supplies')
    await expect(page.locator('#reel button')).toHaveCount(5)
    const rack=pins.find(p=>p.shelf&&p.shot)
    await page.locator('#reel [data-pin="'+rack.id+'"]').click()
    const shelf=['','bottom','middle','top']
    await expect(page.locator('#readout .under')).toContainText(shelf[rack.shelf]+' shelf')
    await page.fill('#look','top shelf')
    const matches=page.locator('#answers .result')
    await expect(matches.first()).toBeVisible()
    const results=await matches.evaluateAll(rows=>rows.map(row=>row.dataset.pin))
    for(const id of results)expect(pins.find(p=>p.id===id)?.shelf).toBe(3)
    const top=pins.find(p=>p.id===results[0])
    await matches.first().click()
    await expect(page.locator('#readout h2')).toHaveText(top.name)
    await expect(page.locator('#readout .card-copy')).toContainText(top.address)
    await expect(page.locator('#readout')).toContainText(top.room)
    await expect(page.locator('#readout .under')).toContainText('top shelf')
    await page.fill('#look','')
    const inspect=async p=>{
      await page.goto(atlas+'#map?district='+key+'&pin='+p.id)
      await expect(page.locator('#readout h2')).toHaveText(p.name)
    }
    for(const tier of [1,2,3]){
      await inspect(pins.find(p=>p.shelf===tier))
      await expect(page.locator('#readout .under')).toContainText(shelf[tier]+' shelf')
    }
    await inspect(rack)
    await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+rack.shot+'.webp')
    await page.locator('.open-shot img').evaluate(img=>img.decode())
    await plateReady(page)
    await shot(page,'atlas-rack-'+key)
    await inspect(pins.find(p=>p.name==='Freight case'))
    await expect(page.locator('#readout')).toContainText('pink straps')
    const supplies=pins.filter(p=>p.stair&&p.layer!=='job')
    const upper=supplies.find(p=>p.layer!=='medicine')
    await inspect(upper)
    await expect(page.locator('#readout')).toContainText(upper.room)
    await expect(page.locator('#readout')).not.toContainText('two bandages')
    const kit=supplies.find(p=>p.layer==='medicine')
    await inspect(kit)
    await expect(page.locator('#readout')).toContainText('two bandages')
    await page.locator('#readout .under > [data-pin="'+kit.stair+'"]').click()
    const core=pins.find(p=>p.id===kit.stair)
    await expect(page.locator('#readout')).toContainText(core.form==='Return'?'Double back':'three flights')
    await expect(page.locator('#stair-plan .tabs [aria-pressed="true"]')).toHaveText('L'+kit.level)
    await expect(page.locator('#stair-plan [data-search="'+kit.id+'"]')).toBeVisible()
    await page.locator('#readout .under > [data-pin="'+kit.id+'"]').click()
    await expect(page.locator('#readout h2')).toHaveText(kit.name)
    // Reach a factory hall or a second floor from its real points of access.
    for(const p of pins.filter(p=>p.model==='watchtower')){
      await inspect(p)
      expect(p.access).toHaveLength(2)
      for(const id of p.access){
        await page.locator('#readout .under > [data-pin="'+id+'"]').click()
        await expect(page.locator('#readout')).toContainText('second way down')
        await page.locator('#readout .under > [data-pin="'+p.id+'"]').click()
        await expect(page.locator('#readout h2')).toHaveText(p.name)
      }
    }
    await inspect(pins.find(p=>p.layer==='phone'))
    await page.locator('#readout .under > [data-pin="'+key+'F03"]').click()
    await expect(page.locator('#readout')).toContainText('82 seconds')
    await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+key+'-lift.webp')
  }
})
test('a secondary shop selects its own interior and exterior',async({page})=>{
  await page.goto(atlas+'#map?district=H&pin=H-021')
  await expect(page.locator('#readout h2')).toHaveText('Flowers and newspapers')
  await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/H-room4.webp')
  await page.locator('#readout [data-angle="H-street4"]').click()
  await page.reload()
  await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/H-street4.webp')
})
test('inspect models and jump to their placement or animation',async({page})=>{
  await page.goto(atlas+'#props?id=saloon-86')
  await expect(page.locator('#model')).toBeVisible()
  await expect(page.locator('[data-section]:not([data-section="retro_review"]) [data-id]')).toHaveCount(156)
  await expect(page.locator('[data-section="retro_review"] [data-id]')).toHaveCount(12)
  await page.click('#clockwise')
  await page.click('#lid')
  await page.click('[data-id="dustcart-bin"]')
  await page.locator('[data-station]').first().click()
  await expect(page.locator('[data-model="dustcart-bin"]')).toBeVisible()
  await expect(page.locator('.open-shot')).toHaveCount(0)
  await page.click('[data-page="turntables"]')
  await expect(page.locator('[data-id]')).toHaveCount(23)
  await page.click('[data-id="warden"]')
  await expect(page.locator('#turn')).toHaveAttribute('src','turns/warden.mp4')
  await page.waitForFunction(()=>document.querySelector('#turn').readyState>=1)
  await page.click('[data-cue="1"]')
  await page.click('#speed')
  await expect(page.locator('#turn')).toHaveJSProperty('playbackRate',.5)
  await page.locator('#habitats [data-station]').first().click()
  await expect(page.locator('.open-shot img')).toHaveAttribute('src',/views\/[HP]N/)
})
test('small phones can move from patrol to street to district',async({page})=>{
  await page.setViewportSize({width:320,height:650})
  await page.goto(atlas+'#map?district=H&pin=HN025')
  const text=require('node:fs').readFileSync(require.resolve('../../docs/atlas/cast.js'),'utf8')
  const names=JSON.parse(text.slice(text.indexOf('{')))
  const subject=await page.evaluate(()=>window.PlatesH.markers.find(p=>p.id==='HN025').portrait)
  await expect(page.locator('#readout h2')).toHaveText(names[subject].name)
  await page.click('.open-shot')
  await expect(page.locator('.walk-header small')).toContainText('+'+encounters.HN025.seconds+'s')
  await expect(page.locator('#walk .plate')).toBeInViewport({ratio:.99})
  await expect(page.locator('#close-walk')).toBeInViewport({ratio:.99})
  await page.click('#close-walk')
  await page.click('#dismiss')
  await page.click('#layers')
  await page.click('[data-zone="P"]')
  await expect(page.locator('[data-filter="building"] b')).toHaveText('103')
  await page.setViewportSize({width:872,height:393})
  await expect(page.locator('#district')).toBeVisible()
  expect(await page.evaluate(()=>document.body.scrollWidth)).toBe(872)
})

test('story and optional contracts link to their actual floors and combat zones',async({page})=>{
  const names=new Set()
  for(const [i,key] of ['H','P'].entries()){
    await page.goto(base+'index.html#world')
    await page.locator('#district-tabs button').nth(i).click()
    const jobs=[]
    for(let tab=0;tab<2;tab++){
      await page.locator('#job-tabs button').nth(tab).click()
      const part=await page.locator('#contracts a').evaluateAll(links=>links.map(a=>({
        url:a.href,title:a.querySelector('strong').textContent,where:a.querySelector('span').textContent
      })))
      jobs.push(...part.map(j=>({...j,optional:!!tab})))
    }
    expect(jobs).toHaveLength(15)
    let upstairs=0
    for(const job of jobs){
      names.add(job.title)
      await page.goto(job.url)
      await expect(page.locator('#readout h2')).toHaveText(job.title)
      const pin=await page.evaluate(k=>{
        const id=new URLSearchParams(location.hash.split('?')[1]).get('pin')
        return window['Plates'+k].markers.find(m=>m.id===id)
      },key)
      expect(pin.layer).toEqual('job')
      expect(job.where).toBe(pin.building+(pin.level?' · upstairs':''))
      const card=page.locator('#readout')
      const objective=card.locator('.objective')
      await expect(objective).toBeInViewport({ratio:1})
      expect(pin.optional).toBe(job.optional)
      await expect(objective).toContainText(job.optional?'Optional':'Story')
      await expect(objective).toContainText('Extract and hand in at Traders (T).')
      await expect(card.locator('.contract-links')).toContainText(pin.pay+' CR')
      if(pin.needs.length)await expect(card.locator('.contract-links')).toContainText('Requires')
      expect((await objective.innerText()).match(/upstairs/gi)||[]).toHaveLength(pin.level?1:0)
      const container=pin.container==='First aid / upstairs'?'First aid':pin.container
      for(const text of [pin.address,pin.trader,pin.radius?pin.building:container,pin.item])await expect(card).toContainText(text)
      await expect(card.locator('.open-shot img')).toHaveAttribute('src','views/'+pin.shot+'.webp')
      await card.locator('.open-shot img').evaluate(img=>img.decode())
      if(pin.level){
        upstairs++
        await expect(card).toContainText(pin.room)
        await card.locator('.under > [data-pin="'+pin.stair+'"]').click()
        await expect(card.locator('h2')).toHaveText(pin.building+' stairs')
        await expect(card.locator('#stair-plan strong')).toHaveText(pin.room)
        await expect(card.locator('[data-search="'+pin.id+'"]')).toHaveAccessibleName(pin.name+' · '+pin.id)
        await card.locator('.under > [data-pin="'+pin.id+'"]').click()
        await expect(card.locator('h2')).toHaveText(pin.name)
      }else if(!pin.radius)await expect(card).toContainText('Ground floor')
      await card.locator('.under > [data-pin="'+(pin.landmark||pin.inside)+'"]').click()
      await expect(card.locator('h2')).toContainText(pin.building)
    }
    expect(upstairs).toBe(i?1:3)
    await page.selectOption('#film-type','jobs')
    await expect(page.locator('#reel button')).toHaveCount(15)
  }
  expect(names.size).toBe(30)
})
test('trader prerequisites cross district boundaries in both directions',async({page})=>{
  await page.goto(atlas+'#map?district=P&pin=PL300')
  await expect(page.locator('#readout h2')).toHaveText('Misfire')
  await page.locator('.contract-links a').filter({hasText:'Ion · Paper trail'}).click()
  await expect(page.locator('#readout h2')).toHaveText('Paper trail')
  await page.locator('.contract-links a').filter({hasText:'Vale · Misfire'}).click()
  await expect(page.locator('#readout h2')).toHaveText('Misfire')
})
test('phone mission cards put the objective and trader above the photograph',async({page})=>{
  for(const [width,height,id,trader] of [[320,650,'HL003','Ion'],[320,650,'HL004','Mara'],[390,844,'HL004','Mara'],[360,740,'PL003','Ion'],[375,812,'PL004','Mara']]){
    await page.setViewportSize({width,height})
    await page.goto(atlas+'#map?district='+id[0]+'&pin='+id)
    const objective=page.locator('#readout .objective')
    await expect(objective).toContainText('· '+trader)
    await page.evaluate(()=>document.fonts.ready)
    await expect(objective).toBeInViewport({ratio:1})
    expect(await page.locator('#readout').evaluate(el=>el.scrollTop)).toBe(0)
    const box=await objective.boundingBox(),photo=await page.locator('#readout .open-shot').boundingBox()
    expect(box.y+box.height).toBeLessThanOrEqual(photo.y)
    expect(await page.evaluate(()=>document.body.scrollWidth)).toBe(width)
  }
})

test('retired district links land safely on Highcross without stale filters or missing files',async({page})=>{
  const requests=[]
  page.on('request',r=>requests.push(r.url()))
  for(const old of ['Y','M','B','unknown','constructor','__proto__']){
    await page.goto(atlas+'#map?district='+old+'&pin=MN001&layers=room&light=night&view=3,2,1')
    await expect(page.locator('h1')).toHaveText('Highcross')
    await expect(page.locator('[data-zone]')).toHaveCount(2)
    await expect(page.locator('[data-zone="H"]')).toHaveAttribute('aria-pressed','true')
    await expect(page.locator('[data-filter="room"]')).toHaveAttribute('aria-pressed','false')
    await expect(page.locator('#readout')).toBeHidden()
    await plateReady(page)
  }
  expect(requests.filter(s=>s.includes('/data-')&&!s.includes('/data-H.js'))).toEqual([])
})
