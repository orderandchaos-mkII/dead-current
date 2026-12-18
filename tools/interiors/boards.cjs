// Arrange native frames in a poster grid, in the exact order of the paintovers.
// Originals stay in the private captures roll. No models or frame contents change.
'use strict'
const path=require('node:path'),fs=require('node:fs'),assert=require('node:assert/strict')
const root=path.resolve(__dirname,'../..')
const sources=path.join(root,'captures/local/interiors')
const dir=path.join(root,'art/districts/interiors')
const file=path.join(dir,'boards.json')
const get=f=>JSON.parse(fs.readFileSync(f,'utf8'))
function contact(board,roll='studies'){
  const {PNG}=require(require.resolve('playwright-core/lib/utilsBundle',{paths:[path.resolve(__dirname,'../site')]}))
  const {cols,rows,ids,name}=board
  const width=cols<=2?640:448,height=width*9/16
  const sheet=new PNG({width:cols*width,height:rows*height})
  assert.equal(cols*rows,ids.length,name)
  const images=ids.map((id,i)=>{
    let stem=board.shots?.[i]|| (id.endsWith('-upper')?id:id+'-inside')
    let src=path.join(sources,roll,stem+'.png')
    const p=PNG.sync.read(fs.readFileSync(src))
    const a=i%cols*width,b=Math.floor(i/cols)*height
    for(let j=0;j<height;j++)for(let k=0;k<width;k++){
      const from=(Math.floor((j+.5)*p.height/height)*p.width+Math.floor((k+.5)*p.width/width))*4
      sheet.data.writeUInt32LE(p.data.readUInt32LE(from),((j+b)*sheet.width+k+a)*4)
    }
    return stem
  })
  const folder=path.join(sources,'boards',roll)
  fs.mkdirSync(folder,{recursive:true})
  const output=path.join(folder,name+'.png')
  fs.writeFileSync(output,PNG.sync.write(sheet))
  return {output,images}
}
function index(boards,check){
  const entries={}
  for(const {name,ids,cols,rows,layer,forRoles,purpose} of boards){
    const file=name+'.webp'
    assert.equal(ids.length,rows*cols,name)
    assert.ok(['concept','paintover'].includes(layer))
    if(!check&&!fs.existsSync(path.join(dir,file)))continue
    assert.ok(fs.statSync(path.join(dir,file)).size>10000,file)
    ids.forEach((tag,index)=>{
      for(const key of forRoles?.[tag]||[tag]){
        const row=entries[key]||={}
        if(purpose)row.purpose=purpose[index]
        assert(!row[layer],key+' '+layer)
        row[layer]={file,cols,rows,index}
      }
    })
  }
  const data=JSON.stringify(Object.fromEntries(Object.entries(entries).sort(([a],[b])=>a.localeCompare(b))),null,2)+'\n'
  if(check){
    assert.equal(fs.readFileSync(path.join(dir,'index.json'),'utf8'),data)
    for(const [id,row] of Object.entries(entries))assert(row.concept&&row.paintover,id)
  }else fs.writeFileSync(path.join(dir,'index.json'),data)
  console.log(Object.keys(entries).length,'interior records')
}
if(require.main===module){
  const boards=get(file)
  const [action,roll,...query]=process.argv.slice(2)
  if(action==='--index'||action==='--check')index(boards,action==='--check')
  else if(action==='--contact'){
    const subset=boards.filter(b=>b.layer==='paintover'&&(!query.length||query.includes(b.name)))
    assert(subset.length)
    for(const plate of subset)console.log(contact(plate,roll).output)
  }else throw new Error('Run --index, --check, or --contact studies [plate names]')
}
module.exports={contact,index}
