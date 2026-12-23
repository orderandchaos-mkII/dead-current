// Builds a reversible comic lettering proof, with one illustration per image.
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const { execFileSync } = require('node:child_process')
const { pathToFileURL } = require('node:url')
const { chromium } = require('../../site/node_modules/playwright')
const root = path.resolve(__dirname,'../../..')
const draft = path.join(root,'design/first-light/zine')
const art = path.join(root,'art/first-light/neon-noir')
const work = path.join(root,'build/first-light/letter')
const out = path.join(root,'output/zine')
const files = fs.readFileSync(path.join(draft,'ALT.txt'),'utf8').trim().split(/\n\n/).map(item=>item.split('\n'))
const read = f=>fs.readFileSync(f,'utf8')
const write = (file,data)=>fs.writeFileSync(file,data)
const fileURL = p=>pathToFileURL(p).href
const W=1086,H=1448
for (const folder of [work, out]) fs.mkdirSync(folder,{recursive:true})
assert.equal(files.length,20)
const jpg = png=>png.replace(/\.png$/,'.jpg')
const loadImage = f=>'data:image/'+(f.endsWith('.png')?'png':'jpeg')+';base64,'+fs.readFileSync(f).toString('base64')
const sheets = async(tab,folder,label,width)=>{
  const columns=3, height=width*4/3
  for(const [start,end] of [[0,6],[6,12],[12,18],[18,20]]){
    const src=files.slice(start,end).map(([name])=>loadImage(path.join(folder,jpg(name))))
    const across=Math.min(columns,end-start)
    await tab.setViewportSize({width:(width+6)*across-6, height:(height+6)*Math.ceil(src.length/across)-6})
    await tab.setContent('<style>body{margin:0;background:#0d1119;display:grid;gap:6px;grid-template-columns:repeat('+across+','+width+'px)}img{width:100%}</style>'+src.map(s=>'<img src="'+s+'">').join(''))
    await tab.evaluate(()=>Promise.all(Array.from(document.images).map(i=>i.decode())))
    await tab.screenshot({path:path.join(work,label+'-'+(start+1)+'.jpg'),quality:91})
  }
}
async function main(){
  const browser=await chromium.launch({headless:true})
  try{
    const tab=await browser.newPage({viewport:{width:W,height:H}})
    const errors=[]
    tab.on('pageerror',e=>errors.push(String(e)))
    tab.on('request',r=>{if(/^https?:/.test(r.url()))errors.push(r.url())})
    await tab.context().setOffline(true)
    if(process.argv.includes('--layout')) await sheets(tab,path.join(work,'../tall'),'layout',246)
    else await render(tab)
    assert.deepEqual(errors,[])
  } finally {await browser.close()}
}
main().catch(e=>{console.error(e);process.exitCode=1})
