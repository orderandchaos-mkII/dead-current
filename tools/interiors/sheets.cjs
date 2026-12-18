// Render only the comparison layout here. The game screenshots are already
// complete, unmodified PNGs from the native walk. Use the site's Playwright.
'use strict'
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const playwright=require.resolve('@playwright/test',{paths:[path.resolve(__dirname,'../site')]})
const {chromium}=require(playwright)
const {dest:dir,writeGallery}=require('./gallery.cjs')
const {rooms,counts,complete}=writeGallery()
const folder=path.join(dir,complete?'sheets':'before-sheets')
fs.mkdirSync(folder,{recursive:true})
function catalogue(sheets){
  const links=sheets.map(({file,title,rooms})=>{
    const ids=[...new Set(rooms)].map(id=>`<a href="../index.html#${id}">${id}</a>`).join(' ')
    return `<article><a href="${file}"><img loading="lazy" alt="${title}" src="${file}">${file.slice(0,-4)}</a><p>${ids}</p></article>`
  })
  const html=`<!doctype html><html lang="en"><meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Contact sheets · Dead Current</title>
  <style>
    body{font:16px system-ui,sans-serif;color:#f4f3e6;background:#0c121a;margin:30px 3vw}
    main{display:grid;gap:24px 16px;grid-template-columns:repeat(auto-fill,minmax(min(100%,295px),1fr))}
    a{color:#91efd7;text-decoration:none}a:hover{text-decoration:underline}
    img{width:100%;aspect-ratio:1;display:block;object-fit:contain;margin-bottom:12px;background:#131e28}
    article{font:15px monospace;text-transform:uppercase}p a{font-size:14px;color:#f4f3e6}
    h1{letter-spacing:-.045em}p{color:#9aadb9;margin:6px 0 18px;line-height:1.6}
  </style><a href="../index.html">← All interiors</a><h1>Contact sheets</h1>
  <p>Open a sheet for the full image or select a room ID to compare its views.</p>
  <main>${links.join('\n')}</main></html>`
  fs.writeFileSync(path.join(folder,'index.html'),html)
}
async function render(){
  const browser=await chromium.launch()
  try{
    const page=await browser.newPage({viewport:{width:1440,height:900}})
    const errors=[]
    page.on('pageerror',e=>errors.push(e.message))
    page.on('requestfailed',r=>{if(!r.failure().errorText.includes('ABORTED'))errors.push(r.url())})
    await page.goto(pathToFileURL(path.join(dir,'index.html')).href)
    const items=page.locator('article')
    assert.equal(await items.count(),Math.min(rooms.length,12))
    await page.locator('figure button').first().click()
    await page.keyboard.press('ArrowRight')
    const first=rooms[0]
    assert.equal(await page.locator('dialog a').getAttribute('href'),
      [first.concept,first.then[0],...first.now].filter(Boolean)[1].src)
    await page.keyboard.press('Escape')
    await page.locator('#search').fill(rooms.at(-1).anchor)
    assert.ok(await items.count())
    await page.locator('#search').fill('')
    await page.locator('#scope').selectOption('sealed')
    assert.equal(await items.count(),Math.min(counts.sealed,12))
    await page.locator('#scope').selectOption('fronts')
    assert.equal(await items.count(),Math.min(counts.fronts,12))
    await page.locator('#scope').selectOption('')
    const last=rooms.at(-1).anchor
    await page.goto(pathToFileURL(path.join(dir,'index.html')).href+'#'+last)
    await page.locator('#'+last).waitFor()
    await page.locator('#mode').selectOption('compare')
    const record=rooms.at(-1)
    assert.equal(await page.locator('#'+last+' figure').count(),record.then.length+record.now.length+Number(!!record.front))
    await page.locator('#mode').selectOption('')
    for(const w of [390,1440]){
      await page.setViewportSize({width:w,height:900})
      assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    }
    assert.deepEqual(errors,[])
    // Compact rows with labels outside the photographs. Give very large
    // buildings continuation rows and keep each image on one sheet.
    await page.setViewportSize({width:1760,height:1050})
    await page.addStyleTag({content:`
      body{padding:18px 22px 21px}
      body>nav,body>footer,header div{display:none}
      header{padding:4px 0 8px;border-bottom:1px solid #3e5667}
      header p{max-width:none;color:#91efd7;font:19px Mono;text-transform:uppercase}
      article{padding:13px 0 10px}
      .name{margin-bottom:7px}
      h2{font-size:18px}
      .roll{gap:10px;grid-template-columns:repeat(var(--cols),minmax(0,1fr))}
      .photo{aspect-ratio:16/9;height:auto}
      figcaption{padding-top:5px;font-size:14px}
    `})
    const sheets=[]
    for(const key of ['K','S'])for(const group of ['landmarks','levels','streets','frontages','studies']){
      const list=rooms.filter(r=>r.key===key&&
        (group==='studies'?r.paintover:group==='frontages'?r.front:
          (r.level!=='G'?'levels':r.access==='foyer'?'streets':'landmarks')===group))
      const rows=[]
      for(const r of list){
        const title=r.name!==r.purpose&&r.id!==r.plot?r.name+' / '+r.purpose:r.purpose
        if(group==='frontages'){
          const views=r.sealed?[r.then[0],r.front,r.now[0]]:[r.front,r.now[0],r.now[1]]
          rows.push({id:r.anchor,title,views})
          continue
        }
        const views=(group==='studies'?[r.concept,r.study,r.paintover,r.now[0]]:
          [r.concept,r.then[0],r.now[0],r.now[1]]).filter(Boolean)
        rows.push({id:r.anchor,title,views})
        if(group==='studies')continue
        for(let j=2;j<r.now.length;j+=4)
          rows.push({id:r.anchor,title,views:r.now.slice(j,j+4)})
      }
      const cols=Math.max(3,...rows.map(r=>r.views.length)),size=cols>3?6:5
      const name=key==='K'?'Kestrel':'Silt Marsh'
      for(let i=0;i<rows.length;i+=size){
        const batch=rows.slice(i,i+size),n=i/size+1,file=key+'-'+group+'-'+String(n).padStart(2,'0')+'.jpg'
        const title='Dead Current   /   '+name+'   /   '+group+'    ·    '+n+' of '+Math.ceil(rows.length/size)
        await page.evaluate(async({batch,cols,title})=>{
          main.replaceChildren()
          el('#totals').textContent=title
          main.style.setProperty('--cols',cols)
          await document.fonts.ready
          await Promise.all(batch.flatMap(row=>row.views.map(v=>{
            const img=new Image()
            img.src=v.src
            return img.decode()
          })))
          for(const {id,title,views} of batch){
            const row=make('article'),head=make('div'),roll=make('div'),pin=make('span',id)
            pin.className='pin';head.className='name';roll.className='roll'
            head.append(pin,make('h2',title))
            for(const v of views){
              const fig=make('figure'),img=photo(v)
              if(img.tagName==='IMG')img.loading='eager'
              fig.append(img,make('figcaption',v.label));roll.append(fig)
            }
            row.append(head,roll);main.append(row)
          }
          await Promise.all(Array.from(main.querySelectorAll('img'),img=>img.decode()))
          for(const caption of main.querySelectorAll('figcaption')){
            if(caption.getBoundingClientRect().bottom>caption.closest('article').getBoundingClientRect().bottom)
              throw Error('Caption crosses row at '+caption.textContent)
          }
        },{batch,cols,title})
        await page.screenshot({path:path.join(folder,file),type:'jpeg',quality:92,fullPage:true})
        sheets.push({file,title,rooms:batch.map(r=>r.id)})
      }
    }
    assert.deepEqual(errors,[])
    fs.writeFileSync(path.join(folder,'index.json'),JSON.stringify(sheets,null,2)+'\n')
    catalogue(sheets)
    writeGallery()
    await page.goto(pathToFileURL(path.join(folder,'index.html')).href)
    assert.equal(await page.locator('article img').count(),sheets.length)
    await page.locator('article p a').first().click()
    await page.locator('#'+sheets[0].rooms[0]).waitFor()
    assert.deepEqual(errors,[])
    console.log(sheets.length,'sheets for',counts.views,'views in',folder)
  }finally{await browser.close()}
}
render().catch(e=>{console.error(e);process.exitCode=1})
