// Join two independently verified native rolls by address and floor. The
// local reviewer is usable from file://, including the contact sheets.
'use strict'
const assert=require('node:assert/strict')
const path=require('node:path'),fs=require('node:fs')
const root=path.resolve(__dirname,'../..')
const dest=path.resolve(process.argv[2]||path.join(root,'captures/local/interiors'))
const read=file=>JSON.parse(fs.readFileSync(file,'utf8'))
const optional=file=>fs.existsSync(file)?read(file):null
const art=path.join(root,'art/districts/interiors')
const originals=path.join(root,'art/districts/street')
const studies=optional(path.join(art,'index.json'))||{}
const sources=new Map()
for(const board of optional(path.join(art,'boards.json'))||[]){
  if(board.layer==='paintover'&&board.shots)board.ids.forEach((id,i)=>sources.set(id,board.shots[i]))
}
const before=optional(path.join(dest,'before/index.json')),after=optional(path.join(dest,'after/index.json'))
assert.ok(after||before,'Verify at least one camera roll first')
const current=after||before
const prior=new Map((before?.rooms||[]).map(r=>[r.tag,r]))
const closed=new Map((before?.sealed||[]).map(r=>[r.id,r]))
const fronts=new Map((after?.fronts||[]).map(r=>[r.id,r]))
const originalsById=new Map((fs.existsSync(originals)?fs.readdirSync(originals):[])
  .filter(p=>p.endsWith('-in.png')).map(p=>[p.slice(0,3).toUpperCase(),p]))
const local=file=>path.relative(dest,file).split(path.sep).join('/')
function reference(source,label){
  if(!source)return null
  const {file,cols=1,rows=1,index=0}=source
  const asset=path.join(art,file)
  assert.ok(asset.startsWith(art+path.sep)&&fs.statSync(asset).isFile(),file)
  assert.ok([cols,rows,index].every(Number.isInteger)&&cols>0&&rows>0&&index>=0&&index<cols*rows,file)
  return {src:local(asset),label,cols,rows,index}
}
const samePose=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)<.02&&
  Math.abs(a.yaw-b.yaw)<.001&&Math.abs(a.pitch-b.pitch)<.001
const all=new Set()
const rooms=current.rooms.map(room=>{
  const {id,tag,key,plot,level,access,name,form,doors}=room
  const anchor=level==='G'?id:id+'-upper'
  assert.ok(!all.has(anchor),'Duplicate '+anchor)
  all.add(anchor)
  const old=after&&(prior.get(tag)||closed.get(id))
  const sealed=old&&old.tag.endsWith('-sealed')
  const entry=studies[anchor]||{}
  const original=level==='G'&&originalsById.get(id)
  const concept=reference(entry.concept,'Concept')||(original?
    {src:local(path.join(originals,original)),label:'Original concept',cols:1,rows:1,index:0}:null)
  const paintover=reference(entry.paintover,'Paintover')
  const source='studies/'+(sources.get(anchor)||tag)+'.png'
  const study=paintover&&fs.existsSync(path.join(dest,source))?{src:source,label:'Source frame'}:null
  function native(room,roll,labels){
    return room.shots.map((shot,i)=>{
      const src=roll+'/'+shot.file
      assert.ok(fs.existsSync(path.join(dest,src)),src)
      const label=room.cells?.length>1?'Room '+(i+1)+' of '+room.cells.length:labels[i]
      return {src,label,tag:shot.tag}
    })
  }
  const now=native(room,after?'after':'before',after?['In game','Second angle']:['Original build','Second angle'])
  const front=level==='G'&&fronts.has(id)?native(fronts.get(id),'after',['Street view'])[0]:null
  const then=old?native(old,'before',sealed?['Before · sealed exterior']:
      [samePose(room.shots[0],old.shots[0])?'Before · same camera':'Before · original angle','Before · second angle']):[]
  return {anchor,id,plot,key,level,access,form,doors,name,role:room.role,purpose:entry.purpose||room.purpose,
    concept,paintover,study,now,then,front,sealed:!!sealed}
})
const counts={plots:new Set(rooms.map(r=>r.id)).size,floors:rooms.length,
  views:rooms.reduce((n,r)=>n+r.now.length,0),
  fronts:rooms.filter(r=>r.front).length,
  concepts:rooms.filter(r=>r.concept).length,paintovers:rooms.filter(r=>r.paintover).length,
  sealed:rooms.filter(r=>r.sealed).length}
const template=fs.readFileSync(path.join(__dirname,'review.html'),'utf8')
function writeGallery(){
  const gallery={counts,rooms,complete:!!after,links:{}}
  const sheets=(after?'sheets':'before-sheets')+'/index.html'
  if(fs.existsSync(path.join(dest,sheets)))gallery.links.sheets=sheets
  if(after&&fs.existsSync(path.join(dest,'after/trades.jpg')))gallery.links.trades='after/trades.jpg'
  if(after&&fs.existsSync(path.join(dest,'skyline/overview.jpg')))gallery.links.skyline='skyline/overview.jpg'
  const html=template.replace('/*GALLERY*/',()=>JSON.stringify(gallery).replace(/</g,'\\u003c'))
    .replaceAll('ASSET_ROOT/',local(path.join(root,'assets'))+'/')
  fs.writeFileSync(path.join(dest,'index.html'),html)
  fs.writeFileSync(path.join(dest,'gallery.json'),JSON.stringify(gallery,null,2)+'\n')
  return gallery
}
if(require.main===module)console.log(dest,writeGallery().counts)
module.exports={dest,writeGallery}
