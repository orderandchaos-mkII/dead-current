// npm ci --prefix tools/site && node design/maps/export.cjs
// Capture the real browser layouts with the same geometry as the atlas.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const {chromium}=require('../../tools/site/node_modules/@playwright/test')
const output=path.resolve(__dirname,'../../captures/local/atlas')
const args=new Set(process.argv.slice(2))
const choose=(group)=>group.filter(k=>args.has(k)||!group.some(v=>args.has(v)))
async function run(){
  fs.mkdirSync(output,{recursive:true})
  const browser=await chromium.launch()
  const errors=[]
  try{
    const page=await browser.newPage({deviceScaleFactor:2,viewport:{width:1800,height:2080}})
    page.on('pageerror',error=>{console.error(error);errors.push(error.message)})
    page.on('requestfailed',req=>errors.push(req.url()))
    for(const district of choose(['K','S'])){
      const name=district==='K'?'Kestrel':'Silt-Marsh'
      for(const side of choose(['street','inside','plans','pins'])){
        const pins=side==='pins'
        const target=pathToFileURL(path.join(__dirname,pins?'index.html':'sheets.html'))
        target.search=new URLSearchParams({district,side})
        await page.goto(target.href)
        await page.evaluate(async()=>{
          await document.fonts.ready
          await Promise.all([...document.images].map(image=>image.decode()))
        })
        const sheet=page.locator(pins?'#ground':'#sheet')
        if(pins){
          // Keep the original numbered pins and callouts at full width.
          await page.addStyleTag({content:'#atlas{display:block}#pin-view{display:none}#ground{width:1618px}'})
        }else if(side==='plans')assert.equal(await page.locator('.rooms').count(),12)
        else{
          assert.equal(await page.locator('.spot').count(),12)
          assert.equal(await page.locator('.stop').count(),12)
          const issues=await page.evaluate(()=>{
            const spots=[...document.querySelectorAll('.spot')]
            const boxes=spots.map(s=>s.getBoundingClientRect())
            const text=[...document.querySelectorAll('.spot g text')].filter(n=>n.getBBox().width>Number(n.previousElementSibling.getAttribute('width'))-4)
            const jammed=boxes.map((r,i)=>boxes.some((t,j)=>i!==j&&Math.min(r.right,t.right)>Math.max(r.left,t.left)&&Math.min(r.bottom,t.bottom)>Math.max(r.top,t.top))?spots[i].textContent.trim():'').filter(Boolean)
            return [...jammed,...text.map(t=>t.textContent)]
          })
          assert.deepEqual(issues,[],name+' '+side+' label spacing')
        }
        const file=path.join(output,name+'-'+side+'.png')
        await sheet.screenshot({path:file,animations:'disabled'})
        console.log(path.basename(file))
      }
    }
    assert.deepEqual(errors,[])
  }finally{
    await browser.close()
  }
}
run().catch(error=>{console.error(error);process.exitCode=1})
