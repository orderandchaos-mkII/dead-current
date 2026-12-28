// One native photograph per playable indoor stair, using the same lens,
// standing checks and renderer as the district floor guides.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const root=path.resolve(__dirname,'../../..')
const build=path.resolve(root,process.env.DC_ATLAS_BUILD||'build/raids')
const folder=path.join(build,'circulation')
const target=path.join(__dirname,'views')
const book=require('./floors.cjs').current()
const rows=fs.readFileSync(path.join(__dirname,'views.txt'),'utf8').trim().split('\n')
assert.deepEqual(rows.map(r=>r.split(' ')[0]).sort(),Object.keys(book).sort())
for(const row of rows)assert.equal(row.trim().split(' ').length,11,row)
const check=process.argv.includes('--check')
if(!check){
  for(const where of [folder,target])fs.mkdirSync(where,{recursive:true})
  for(const [key,district] of [['H','highcross'],['P','blackpine']]){
    const file=path.join(folder,district+'.txt')
    fs.writeFileSync(file,rows.filter(row=>row.startsWith(key)).join('\n')+'\n')
    execFileSync(path.join(build,'district-survey'),[path.join(build,'assets')+path.sep,
      folder+path.sep,'--survey',district+'-rooms',file],{cwd:build,stdio:'inherit'})
  }
}
for(const id of Object.keys(book)){
  const file=path.join(target,id+'.webp')
  if(!check)execFileSync('cwebp',['-quiet','-noalpha','-sharp_yuv','-q','86',path.join(folder,id+'.png'),'-o',file])
  const data=fs.readFileSync(file)
  assert(data.length>4096&&data.toString('ascii',0,4)==='RIFF'&&data.toString('ascii',8,12)==='WEBP',id)
}
console.log(rows.length,'stair views')
if(process.argv.includes('--standalone')){
  // Inline the current districts, shared drawing helpers and compressed photos.
  // The review copy can travel alone and stays outside the playable download.
  const imageBook={}
  for(const id of Object.keys(book)){
    imageBook[id]='data:image/webp;base64,'+fs.readFileSync(path.join(target,id+'.webp'),'base64')
  }
  const read=file=>fs.readFileSync(path.join(__dirname,file),'utf8')
  const page=read('index.html').replace(/<script src="([^"]+)\.js"><\/script>/g,
    (_,name)=>'<script>\n'+(name==='floors'?'const nativeShots='+JSON.stringify(imageBook)+'\n':'')+
      read(name+'.js')+'\n</script>')
  assert(!page.includes('<script src='))
  fs.writeFileSync(path.join(build,'Stairs.html'),page)
  console.log('Offline copy at',path.join(build,'Stairs.html'))
}
