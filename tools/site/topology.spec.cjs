'use strict'
const {test,expect,base,serve,shot,root,path,fs,results}=require('./serve-pages.cjs')
const {pathToFileURL}=require('node:url')
serve()
const atlas=base+'atlas/index.html'
const library=atlas+'#topology'
const first='characters-lamplighter-fitted'

test('all 750 comparison plates have the reported face boundaries and matching silhouettes',async({page})=>{
  await page.goto(library)
  await page.waitForSelector('canvas[data-ready]')
  const {rows,issues,sheets,smallest}=await page.evaluate(async()=>{
    const {assets}=Field.topologyIndex,{load,draw}=Field.topologyRenderer
    const size=125,canvas=document.createElement('canvas')
    const ctx=canvas.getContext('2d',{willReadFrequently:true})
    const sheet=document.createElement('canvas'),g=sheet.getContext('2d')
    sheet.width=size*10;sheet.height=(size+18)*10
    const rows=[],issues=[],sheets=[],smallest=[]
    const bits=[0,1,1,2,1,2,2,3]
    for(const [i,row] of assets.entries()){
      const mesh=await load(i)
      const {masks}=mesh
      let before=0,after=0
      for(const mask of masks){
        before+=bits[mask&7]
        after+=bits[mask>>3]
      }
      const oldFaces=(before-masks.length)/2,newFaces=(after-masks.length)/2
      rows.push([row.library,row.name,row.inputVertices,mesh.xyz.length/3,oldFaces,newFaces,
        row.inputQuads,masks.length-newFaces,2*newFaces-masks.length,masks.length].join(','))
      if(oldFaces!==row.inputFaces||newFaces!==row.faces||masks.length-newFaces!==row.quads)issues.push(row.id+' counts')
      draw(canvas,mesh,{view:row.view},{width:size*3,height:size})
      const data=ctx.getImageData(0,0,size*3,size).data
      let visible=0,misaligned=0,orange=0,mint=0
      for(let y=0;y<size;y++)for(let x=0;x<size;x++){
        const p=(y*size*3+x)*4,b=p+4*size,a=b+4*size
        if(data[p+3]!==data[b+3]||data[p+3]!==data[a+3])misaligned++
        if(!data[p+3])continue
        visible++
        if(data[b]>data[b+1])orange++
        if(data[a]<data[a+1])mint++
      }
      if(!visible||!orange||!mint||misaligned)issues.push({id:row.id,visible,orange,mint,misaligned})
      smallest.push([visible,row.id])
      if(i%100===0){
        g.fillStyle='#0e171e';g.fillRect(0,0,sheet.width,sheet.height)
        g.font='12px Mono';g.fillStyle='#cfd7db'
      }
      const left=i%10*size,top=Math.floor(i%100/10)*(size+18)
      g.drawImage(canvas,0,0,size,size,left,top,size,size)
      g.fillText(i+1+' '+row.title,left+2,top+size+10,size-4)
      if(i%100===99||i===assets.length-1)sheets.push(sheet.toDataURL('image/webp',.92).split(',')[1])
    }
    return {rows,issues,sheets,smallest:smallest.sort((a,b)=>a[0]-b[0]).slice(0,5)}
  })
  fs.mkdirSync(results,{recursive:true})
  for(const [i,data] of sheets.entries())fs.writeFileSync(path.join(results,'meshes-'+i+'.webp'),Buffer.from(data,'base64'))
  console.log('Smallest silhouettes',smallest)
  const csv=fs.readFileSync(path.join(root,'../art/models/topology.csv'),'utf8').trim().split(/\r?\n/).slice(1)
  expect(issues).toEqual([])
  expect(rows).toHaveLength(750)
  expect(rows.sort()).toEqual(csv.sort())
})

test('the campaign opens the three-column catalogue and only loads nearby geometry',async({page})=>{
  await page.goto(base+'index.html#world')
  const links=page.locator('#field-links')
  await links.scrollIntoViewIfNeeded()
  await links.locator('img').evaluateAll(images=>Promise.all(images.map(img=>img.decode())))
  await links.screenshot({path:path.join(results,'topology-links.png'),animations:'disabled'})
  await links.getByText('Topology').click()
  await expect(page).toHaveURL(library)
  await expect(page.locator('a[data-page="topology"]')).toHaveAttribute('aria-current','page')
  await expect(page.locator('.mesh-row')).toHaveCount(750)
  await expect(page.locator('#mesh-total')).toHaveText('750')
  await expect(page.locator('#mesh-vertices')).toHaveText('382,411')
  await expect(page.locator('#mesh-quads')).toHaveText('234,168')
  await expect(page.locator('.mesh-info strong').first()).toHaveText('Lamplighter')
  await expect(page.locator('.mesh-info dd').first()).toHaveText('3,402')
  await page.waitForSelector('canvas[data-mesh="1"][data-ready]')
  expect(await page.evaluate(()=>Field.topologyBlocks.filter(Boolean).length)).toBe(1)
  await page.setViewportSize({width:1240,height:1183})
  await page.waitForFunction(()=>[0,1,2].every(i=>document.querySelector('canvas[data-mesh="'+i+'"][data-ready]')))
  await shot(page,'topology')
  const last=page.locator('.mesh-row').last()
  await last.scrollIntoViewIfNeeded()
  await expect(last.locator('canvas')).toHaveAttribute('data-ready','true')
  await expect(page.locator('canvas').first()).toHaveJSProperty('width',1)
  expect(await page.locator('canvas[data-ready]').count()).toBeLessThan(10)
  await last.locator('h2 button').click()
  await expect(page.locator('[data-do=next]')).toBeDisabled()
  await page.keyboard.press('Escape')
  await expect(last).toBeInViewport()
  await page.click('#mesh-top')
  await expect(page.locator('h1')).toBeInViewport()
  await page.keyboard.press('/')
  await expect(page.locator('#mesh-search')).toBeFocused()
  await page.fill('#mesh-search','boiler')
  await expect(page.locator('#mesh-count')).toHaveText('1 of 750')
  await expect(page.locator('#mesh-quads')).toHaveText('618')
  await page.selectOption('#mesh-library','Finds')
  await expect(page.locator('#mesh-empty')).toBeVisible()
  await page.click('#mesh-empty button')
  await expect(page.locator('.mesh-row')).toHaveCount(750)
  await page.selectOption('#mesh-library','Street Works')
  await expect(page.locator('#mesh-total')).toHaveText('127')
  await page.fill('#mesh-search','review')
  await expect(page.locator('.mesh-row')).toHaveCount(12)
  await page.selectOption('#mesh-sort','name')
  await expect(page).toHaveURL(/library=street-works&q=review&sort=name/)
  await page.locator('.mesh-info h2 button').nth(4).click()
  await expect(page.locator('.mesh-actions div span')).toHaveText('5 / 12')
  await page.click('[data-do=next]')
  await expect(page.locator('.mesh-actions div span')).toHaveText('6 / 12')
  await page.keyboard.press('[')
  await page.click('[data-do=back]')
  await expect(page.locator('#mesh-search')).toHaveValue('review')
  await expect(page.locator('.mesh-info h2 button').nth(4)).toBeFocused()
  await expect(page.locator('.mesh-row').nth(4)).toBeInViewport({ratio:.95})
  await page.click('#mesh-clear')
  await page.selectOption('#mesh-sort','largest')
  await page.reload()
  await expect(page.locator('.mesh-row')).toHaveCount(127)
  const values=await page.locator('.mesh-info dl div:first-child dd').allTextContents()
  const counts=values.map(v=>Number(v.replaceAll(',','')))
  expect(counts).toHaveLength(127)
  expect(counts).toEqual([...counts].sort((a,b)=>b-a))
})

test('rotate, isolate a wire view, zoom, share, reload and save a full comparison',async({page})=>{
  await page.goto(library)
  const preview=page.locator('canvas[data-mesh="0"][data-ready]')
  await preview.waitFor()
  const {x,y,width,height}=await preview.boundingBox()
  async function drag(cx,cy,dx,dy){
    await page.mouse.move(cx,cy)
    await page.mouse.down()
    await page.mouse.move(cx+dx,cy+dy,{steps:5})
    await page.mouse.up()
  }
  await drag(x+width/2,y+height/2,100,32)
  await expect(page.locator('.mesh-scroll')).toBeVisible()
  await preview.click()
  await expect(page).toHaveURL(/id=characters-lamplighter-fitted&angle=-22%2C26/)
  await expect(page.locator('[data-do=prev]')).toBeDisabled()
  await expect(page.locator('.mesh-focus .mesh-legend span')).toHaveText(['Surface','Before','After'])
  const plate=page.locator('.mesh-focus canvas[data-ready]')
  await plate.waitFor()
  await page.keyboard.press('r')
  await expect(page).toHaveURL(library+'?id='+first)
  await page.keyboard.press('ArrowLeft')
  await expect(page).toHaveURL(/angle=18.5%2C10/)
  await page.click('[data-mode=pair]')
  await expect(page.locator('.mesh-focus .mesh-legend span')).toHaveText(['Before','After'])
  await page.click('[data-do=in]')
  const box=await plate.boundingBox()
  await drag(box.x+box.width/3,box.y+box.height/2,48,20)
  await expect(page).toHaveURL(/zoom=1.25&pan=/)
  const saved=page.url()
  await page.click('#share')
  await expect(page.locator('#url')).toHaveValue(saved)
  await page.keyboard.press('Escape')
  await expect(page.locator('#address')).toBeHidden()
  await page.reload()
  await plate.waitFor()
  await expect(page.locator('[data-mode=pair]')).toHaveAttribute('aria-pressed','true')
  await expect(page.locator('.mesh-orbit output')).toHaveText('125%')
  await expect(page).toHaveURL(saved)
  await page.click('[data-do=reset]')
  await page.click('[data-mode=after]')
  await expect(page.locator('.mesh-focus .mesh-legend span')).toHaveText(['After'])
  const event=page.waitForEvent('download')
  await page.click('[data-do=save]')
  const file=await event
  expect(file.suggestedFilename()).toBe(first+'-topology.png')
  const png=fs.readFileSync(await file.path())
  expect([png.toString('ascii',1,4),png.readUInt32BE(16),png.readUInt32BE(20)]).toEqual(['PNG',2400,1080])
  await file.saveAs(path.join(results,'topology-export.png'))
  await page.click('[data-mode=all]')
  await shot(page,'topology-detail')
  await page.click('[data-do=back]')
  await expect(page.locator('.mesh-row')).toHaveCount(750)
})

test('shelf links go directly to the selected prop, fitted skin and creature',async({page})=>{
  for(const [start,id] of [
    ['props?id=saloon-86','street-works-saloon-86'],
    ['props?id=retro-payphone-kiosk','street-works-retro-payphone-kiosk'],
    ['turntables?id=warden','characters-flood-warden-fitted'],
    ['turntables?id=choir','creatures-choir-lod0']
  ]){
    await page.goto(atlas+'#'+start)
    const button=page.getByRole('button',{name:'Compare topology'})
    await expect(button).toBeVisible()
    await button.click()
    await expect(page).toHaveURL(library+'?id='+id)
    await page.waitForSelector('.mesh-focus canvas[data-ready]')
    await page.click('[data-do=back]')
    await expect(page.locator('[data-id="'+id+'"]')).toBeInViewport({ratio:.95})
  }
})

test('fast changes of mesh and mode cannot leave the preceding image on screen',async({page})=>{
  await page.goto(library+'?id='+first)
  await page.waitForSelector('canvas[data-ready]')
  await page.evaluate(()=>{
    for(let i=0;i<12;i++)document.querySelector('[data-do=next]').click()
    for(let i=0;i<11;i++)document.querySelector('[data-do=prev]').click()
    for(const key of ['pair','surface','all','before','after'])document.querySelector('[data-mode="'+key+'"]').click()
  })
  await expect(page).toHaveURL(library+'?id=district-props-boiler&view=after')
  await page.waitForSelector('canvas[data-mesh="1"][data-ready]')
  const same=await page.evaluate(async()=>{
    const shown=document.querySelector('canvas'),expected=document.createElement('canvas')
    expected.style.cssText='position:absolute;width:'+shown.clientWidth+'px;height:'+shown.clientHeight+'px'
    document.body.appendChild(expected)
    const {draw,load}=Field.topologyRenderer
    draw(expected,await load(1),{view:Field.topologyIndex.assets[1].view},{mode:'after'})
    expected.remove()
    return expected.toDataURL()===shown.toDataURL()
  })
  expect(same).toBe(true)
})

test('the gallery and detail work offline on narrow and landscape screens',async({page})=>{
  await page.setViewportSize({width:390,height:844})
  await page.goto(pathToFileURL(path.join(root,'atlas/index.html')).href+'#topology')
  await page.waitForSelector('canvas[data-mesh="1"][data-ready]')
  await shot(page,'topology-phone')
  await page.fill('#mesh-search','tackle box open near')
  await expect(page.locator('.mesh-row')).toHaveCount(1)
  await page.locator('canvas[data-ready]').press('Enter')
  await page.waitForSelector('.mesh-focus canvas[data-ready]')
  await page.click('[data-mode=pair]')
  await shot(page,'topology-phone-detail')
  await page.click('[data-mode=surface]')
  await page.click('[data-do=right]')
  await expect(page).toHaveURL(/view=surface&angle=52.5%2C27/)
  await page.click('[data-do=back]')
  await expect(page.locator('#mesh-search')).toHaveValue('tackle box open near')
  await page.click('#mesh-clear')
  for(const width of [320,355,375,390,460,570,571,650,720,721,760,761,820,950,991,1024,1152,1440]){
    await page.setViewportSize({width,height:740})
    await expect(page.locator('#mast nav')).toBeInViewport({ratio:.99})
    await expect(page.locator('#mesh-sort')).toBeInViewport({ratio:.99})
    const overflow=await page.evaluate(()=>['#mast','.mesh-scroll','.mesh-controls','.mesh-legend'].filter(s=>{
      const el=document.querySelector(s)
      return el.scrollWidth>el.clientWidth+1
    }))
    expect(overflow,'layout at '+width+'px').toEqual([])
  }
  await page.setViewportSize({width:320,height:650})
  await page.locator('.mesh-info h2 button').first().click()
  await expect(page.locator('[data-do=save]')).toBeInViewport({ratio:.99})
  await expect(page.locator('[data-mode=after]')).toBeInViewport({ratio:.99})
  await expect(page.locator('.mesh-actions')).toBeInViewport({ratio:.99})
  await expect(page.locator('.mesh-focus canvas[data-ready]')).toBeInViewport({ratio:.99})
  for(const [width,height] of [[667,375],[844,390]]){
    await page.setViewportSize({width,height})
    await expect(page.locator('.mesh-orbit')).toBeInViewport({ratio:.99})
    await expect(page.locator('.mesh-focus canvas[data-ready]')).toBeInViewport({ratio:.99})
  }
})
