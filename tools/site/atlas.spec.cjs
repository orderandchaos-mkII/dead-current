'use strict'
const {test,expect,base,serve,shot}=require('./serve-pages.cjs')
const encounters=require('../../design/maps/archive/occupied.json')
serve()
const atlas=base+'atlas/index.html'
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
test('all three district links, matching plates and live camera positions',async({page})=>{
  await page.goto(base+'index.html#world')
  await expect(page.locator('#open-district')).toHaveAttribute('href',/district=Y/)
  await page.locator('#district-tabs button').nth(1).click()
  await expect(page.locator('#open-district')).toHaveAttribute('href',/district=B/)
  await page.locator('#district-tabs button').last().click()
  await expect(page.locator('#open-district')).toHaveAttribute('href',/district=M/)
  await page.click('#watch-post')
  await expect(page.locator('#readout h2')).toContainText('Meridian Exchange')
  await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/MN001.webp')
  await page.click('.scatter')
  await expect(page.locator('.scatter')).toHaveAttribute('aria-pressed','true')
  await page.click('.open-shot')
  await expect(page.locator('#walk small').first()).toContainText('+'+encounters.MN001.seconds+'s')
  await page.locator('#walk .angles [data-move]').first().click()
  await expect(page.locator('#walk .plate')).not.toHaveAttribute('src','views/MN001.webp')
  await page.click('#to-map')
  await page.click('#dismiss')
  await page.click('[data-skin="compare"]')
  await expect(page.locator('#mixture-amount')).toHaveValue('50')
  await page.click('[data-blend="cut"]')
  await page.locator('#mixture-amount').press('ArrowRight')
  await expect(page).toHaveURL(/blend=51/)
  await expect(page).toHaveURL(/split=1/)
  await page.click('[data-zone="Y"]')
  await expect(page.locator('h1')).toHaveText('Switchyard')
  await expect(page.locator('[data-filter="building"] b')).toHaveText('72')
  await plateReady(page)
  await shot(page,'atlas-plates')
  await page.click('[data-skin="plan"]')
  await page.fill('#look','Y-001')
  await page.locator('#answers [data-pin="Y-001"]').click()
  await expect(page.locator('#readout')).toContainText('2 entrances')
  await page.click('#bookmark')
  await page.reload()
  await expect(page.locator('#bookmark')).toHaveAttribute('aria-pressed','true')
  await page.click('#dismiss')
  await page.click('[data-only="loot"]')
  await expect(page.locator('[data-filter="ammo"]')).toHaveAttribute('aria-pressed','true')
  await page.click('[data-only="threats"]')
  await expect(page.locator('#reel button')).toHaveCount(48)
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
    ['Y',72,99,218,19,46],['B',60,79,185,21,48],['M',82,138,174,21,44]
  ]){
    await page.goto(atlas+'#map?district='+key+'&layers=building')
    await expect(buildings).toHaveAccessibleName('Enterable buildings, '+buildingsCount)
    await expect(buildings).toHaveAccessibleDescription(floors+' floors · '+doors+' entrances')
    await expect(page.locator('.roof-key')).toHaveCount(0)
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
    await expect(page.locator('#matches .result')).toHaveCount(inside)
  }
})
test('building counts and floor details fit narrow screens',async({page})=>{
  for(const [width,height,key,floors] of [[320,650,'Y','2 floors'],[800,890,'B','1 floor']]){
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
  }
})
test('the details card leaves eastern and southern pins visible',async({page})=>{
  for(const [width,height] of [[1440,900],[1030,820],[360,720],[840,390]]){
    await page.setViewportSize({width,height})
    for(const id of ['Y08','B09','M06']){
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
    ['Y08','Weighbridge','Y-front7','Y-room4'],
    ['B08','Drain Works','B-front7','B-room8'],
    ['B09','Red Sluice','B-front8','B-room10']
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
  for(const [key,tag] of [['Y','Y-viaduct'],['B','B-harbour'],['M','M-clock']]){
    await page.goto(atlas+'#map?district='+key)
    await page.locator('#reel [data-pin="'+tag+'"]').click()
    await page.click('.open-shot')
    await page.locator('#walk [data-mode="night"]').click()
    await expect(page.locator('#walk .plate')).toHaveAttribute('src','views/'+tag+'-night.webp')
    await page.locator('#walk .plate').evaluate(img=>img.decode())
  }
})
test('open every moving shot in its own district with no private media',async({page})=>{
  for(const k of ['Y','B','M']){
    await page.goto(atlas+'#map?district='+k)
    await expect(page.locator('[data-filter="patrol"] b')).toHaveText('20')
    await page.selectOption('#film-type','occupied')
    const entries=page.locator('#reel button')
    await expect(entries).toHaveCount(48)
    for(let i=0;i<48;i++){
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
  for(const [key,name,tins] of [['Y','Switch House',8],['B','Cold Store 7',12],['M','Meridian Exchange',3]]){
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
    await expect(page.locator('[data-filter="job"] b')).toHaveText('2')
    await expect(page.locator('[data-filter="ammo"] b')).toHaveText(''+tins)
    await page.fill('#look',key+'P01')
    await page.locator('#answers [data-pin="'+key+'P01"]').click()
    await expect(page.locator('#readout .result')).toHaveCount(2)
    await page.locator('#readout .result').first().click()
    await expect(page.locator('#readout')).toContainText('Guaranteed from the north')
    await shot(page,'atlas-'+key)
  }
})
test('loose rack tiers, case cues and routes to upstairs first aid',async({page})=>{
  for(const key of 'YBM'){
    await page.goto(atlas+'#map?district='+key)
    await expect(page.locator('[data-filter="stair"] b')).toHaveText(String({Y:26,B:19,M:47}[key]))
    const pins=await page.evaluate(k=>window['Plates'+k].markers,key)
    await page.click('[data-only="loot"]')
    await expect(page.locator('#film-type')).toHaveValue('supplies')
    await expect(page.locator('#reel button')).toHaveCount(5)
    const rack=pins.find(p=>p.shelf&&p.shot)
    await page.locator('#reel [data-pin="'+rack.id+'"]').click()
    const shelf=['','bottom','middle','top']
    await expect(page.locator('#readout .under')).toContainText(shelf[rack.shelf]+' shelf')
    await page.fill('#look','top shelf')
    await expect(page.locator('#answers .result').first()).toContainText('Rack')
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
    const supplies=pins.filter(p=>p.stair)
    const upper=supplies.find(p=>p.layer!=='medicine')
    await inspect(upper)
    await expect(page.locator('#readout')).toContainText(upper.room)
    await expect(page.locator('#readout')).not.toContainText('two bandages')
    const kit=supplies.find(p=>p.layer==='medicine')
    await inspect(kit)
    await expect(page.locator('#readout')).toContainText('two bandages')
    await page.locator('#readout .under > [data-pin="'+kit.stair+'"]').click()
    await expect(page.locator('#readout')).toContainText('turn at the landing')
    await page.locator('#readout .under > [data-pin="'+kit.id+'"]').click()
    await expect(page.locator('#readout h2')).toHaveText(kit.name)
    const tower=pins.find(p=>p.model==='watchtower')
    await inspect(tower)
    expect(tower.access).toHaveLength(2)
    for(const id of tower.access){
      await page.locator('#readout .under > [data-pin="'+id+'"]').click()
      await expect(page.locator('#readout')).toContainText('second way down')
      await page.locator('#readout .under > [data-pin="'+tower.id+'"]').click()
      await expect(page.locator('#readout h2')).toHaveText(tower.name)
    }
    await inspect(pins.find(p=>p.layer==='phone'))
    await page.locator('#readout .under > [data-pin="'+key+'F03"]').click()
    await expect(page.locator('#readout')).toContainText('82 seconds')
    await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/'+key+'-lift.webp')
  }
})
test('a secondary shop selects its own interior and exterior',async({page})=>{
  await page.goto(atlas+'#map?district=Y&pin=Y-001')
  await expect(page.locator('#readout h2')).toHaveText('MOSS')
  await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/Y-room0.webp')
  await page.locator('#readout [data-angle="Y-street0"]').click()
  await page.reload()
  await expect(page.locator('.open-shot img')).toHaveAttribute('src','views/Y-street0.webp')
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
  await expect(page.locator('.open-shot img')).toHaveAttribute('src',/views\/[YBM]N/)
})
test('small phones can move from patrol to street to district',async({page})=>{
  await page.setViewportSize({width:320,height:650})
  await page.goto(atlas+'#map?district=Y&pin=YN025')
  await expect(page.locator('#readout h2')).toHaveText('Kiln Ox')
  await page.click('.open-shot')
  await expect(page.locator('.walk-header small')).toContainText('+'+encounters.YN025.seconds+'s')
  await expect(page.locator('#walk .plate')).toBeInViewport({ratio:.99})
  await expect(page.locator('#close-walk')).toBeInViewport({ratio:.99})
  await page.click('#close-walk')
  await page.click('#dismiss')
  await page.click('#layers')
  await page.click('[data-zone="B"]')
  await expect(page.locator('[data-filter="building"] b')).toHaveText('60')
  await page.setViewportSize({width:872,height:393})
  await expect(page.locator('#district')).toBeVisible()
  expect(await page.evaluate(()=>document.body.scrollWidth)).toBe(872)
})
