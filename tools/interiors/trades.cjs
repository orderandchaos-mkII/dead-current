// One representative of each street occupation for the art review. Images
// are native PNGs. Browser layout supplies the type and thumbnail grid.
'use strict'
const fs=require('node:fs'),path=require('node:path'),{pathToFileURL}=require('node:url')
const {chromium}=require(require.resolve('@playwright/test',{paths:[path.resolve(__dirname,'../site')]}))
const folder=path.resolve(process.argv[2]||'captures/local/interiors/after')
const {rooms,fronts=[]}=JSON.parse(fs.readFileSync(path.join(folder,'index.json')))
const skyline=!rooms.length&&fronts.length>0
const groups=new Map()
for(const room of rooms){
  if(!room.role)continue
  const size=room.cells[0][2]*room.cells[0][3]
  const score=Math.abs(Math.log(size/95))+.12*Math.max(0,room.cells.length-2)
  if(!groups.has(room.role)||groups.get(room.role).score>score)groups.set(room.role,{...room,score})
}
const chosen=skyline?fronts:Array.from(groups.values()).sort((a,b)=>a.role.localeCompare(b.role))
if(!chosen.length)throw Error('No street occupations')
async function render(){
  const browser=await chromium.launch()
  try{
    const page=await browser.newPage({viewport:{width:2080,height:600}})
    await page.goto(pathToFileURL(path.join(folder,'index.json')).href)
    await page.setContent(`<!doctype html><html lang="en"><meta charset="utf-8">
      <style>@font-face{font-family:Mono;src:url("${pathToFileURL(path.resolve(__dirname,'../../assets/fonts/OverpassMono-Bold.ttf')).href}")}
      body{font:15px Mono,monospace;background:#0c121a;color:#f4f3e6;margin:0;padding:18px}
      main{display:grid;grid-template-columns:repeat(${skyline?4:6},minmax(0,1fr));gap:15px 9px}
      img{display:block;width:100%;margin-bottom:5px}
      div{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
      h1{font-size:22px;margin:2px 0 14px;color:#91efd7}b{color:#91efd7;margin-right:10px}</style>
      <h1>DEAD CURRENT &nbsp; / &nbsp; ${skyline?'KESTREL SKYLINE':'STREET INTERIORS &nbsp; · &nbsp; '+chosen.length+' TRADES'}</h1><main></main></html>`)
    const panels=chosen.map(({role,id,shots,purpose})=>({id,role,purpose,src:pathToFileURL(path.join(folder,shots[0].file)).href}))
    await page.evaluate(async panels=>{
      const main=document.querySelector('main')
      for(const {id,src,purpose} of panels){
        const cell=document.createElement('div'),img=new Image(),label=document.createElement('b')
        img.src=src
        label.textContent=id
        cell.append(img,label,purpose||'')
        main.append(cell)
      }
      await document.fonts.ready
      await Promise.all(Array.from(document.images,img=>img.decode()))
    },panels)
    const file=path.join(folder,skyline?'overview.jpg':'trades.jpg')
    await page.screenshot({path:file,fullPage:true,type:'jpeg',quality:93})
    if(!skyline)fs.writeFileSync(path.join(folder,'trades.json'),JSON.stringify(Object.fromEntries(chosen.map(r=>[r.role,r.id])),null,2)+'\n')
    console.log(chosen.length,'views in',file)
  }finally{await browser.close()}
}
render().catch(e=>{console.error(e);process.exitCode=1})
