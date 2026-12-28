// Both passes come from the native raid cameras. Never substitute a
// concept painting or an old district when a camera is missing.
'use strict'
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const execute=require('node:util').promisify(require('node:child_process').execFile)
const root=path.resolve(__dirname,'../..'),dir=path.join(root,'docs/atlas/views')
const record=path.join(root,'design/maps/archive/photographs.json')
const sha=p=>createHash('sha256').update(fs.readFileSync(p)).digest('hex')
const {keys}=require('./districts.cjs')
function parse(folder){
  return fs.readFileSync(path.join(folder,'cameras.tsv'),'utf8').trim().split('\n').map(row=>{
    const [tag,...coords]=row.split('\t')
    assert(/^[HP]-[a-z]+\d*$/.test(tag),tag)
    const [x,z,yaw,pitch]=coords.map(Number)
    assert(coords.length===4&&[x,z,yaw,pitch].every(Number.isFinite))
    return {tag,x,z,yaw:yaw-Math.PI/2,pitch}
  })
}
async function encode(){
  const jobsOnly=process.argv[2]==='--jobs'
  const inputs=process.argv.slice(jobsOnly?3:2)
  assert.equal(inputs.length,2,'Supply the folders from --survey raids and --survey night')
  const capture=require('./screen-capture.cjs'),revision=capture.revision()
  for(const dir of inputs)capture.verifyRoll(dir,revision)
  const frames=parse(inputs[0])
  assert.deepEqual(frames,parse(inputs[1]),'Incompatible camera rolls')
  assert.equal(frames.length,new Set(frames.map(f=>f.tag)).size)
  for(const k of keys){
    const local=frames.filter(f=>f.tag.startsWith(k+'-'))
    assert.equal(local.filter(f=>/-job/.test(f.tag)).length,15,k+' mission cameras')
    if(jobsOnly) {assert.equal(local.length,15);continue}
    assert.equal(local.filter(f=>/-inside/.test(f.tag)).length,7,k+' landmark interiors')
    for(const v of require('./lenses.cjs').lenses(k))assert(local.some(f=>f.tag===v.tag),v.tag)
  }
  // A new stock layout or shop selection can retire numbered views.
  // Only move files from the old manifest, and only if still unmodified.
  const kept=jobsOnly?JSON.parse(fs.readFileSync(record,'utf8')).filter(f=>!/-job/.test(f.tag)):[]
  const retired=[],live=new Set([...frames,...kept].map(f=>f.tag))
  if(fs.existsSync(record))for(const {tag,digests} of JSON.parse(fs.readFileSync(record,'utf8'))){
    if(live.has(tag))continue
    assert(/^[HP]-(?:aid|stairs|freight|rack|room|street|job)\d+$/.test(tag),tag)
    for(const [i,suffix] of ['','-night'].entries()){
      const name=tag+suffix+'.webp',file=path.join(dir,name)
      if(!fs.existsSync(file))continue
      assert.equal(sha(file),digests[i],'Edited image at '+file)
      retired.push({file,name})
    }
  }
  const queue=frames.flatMap(f=>[0,1].map(n=>({f,n})))
  for(const {f,n} of queue)require('./still-image.cjs').source(path.join(inputs[n],f.tag+'.png'))
  fs.mkdirSync(dir,{recursive:true})
  await Promise.all(Array.from({length:4},async()=>{
    while(queue.length){
      const {f,n}=queue.shift()
      const dest=path.join(dir,f.tag+(n?'-night':'')+'.webp')
      await execute('cwebp',['-quiet','-noalpha','-m','4','-q','84','-sharp_yuv',path.join(inputs[n],f.tag+'.png'),'-o',dest])
      assert(fs.statSync(dest).size>2500,dest)
    }
  }))
  for(const f of frames)f.digests=['','-night'].map(t=>sha(path.join(dir,f.tag+t+'.webp')))
  if(retired.length){
    const backup=fs.mkdtempSync(path.join(inputs[0],'retired-'))
    for(const {file,name} of retired)fs.renameSync(file,path.join(backup,name))
    console.log('Previous views saved under',backup)
  }
  // Keep an identical ordering for both a full pass and a pickup.
  const published=kept.length?kept:frames.filter(f=>!/-job/.test(f.tag))
  for(const k of keys) {
    const after=published.findIndex(f=>f.tag===k+'-ammo')
    assert(after>=0,'Missing ammo camera')
    published.splice(after,0,...frames.filter(f=>f.tag.startsWith(k+'-job')))
  }
  fs.writeFileSync(record,JSON.stringify(published,null,2)+'\n')
  console.log(frames.length,'paired in-game locations')
}
// The safehouse crops these four native photographs to the centre
// square. Keep their uncompressed game inputs independent of WebP.
function briefings(inputs){
  assert.equal(inputs.length,2)
  const capture=require('./screen-capture.cjs'),revision=capture.revision()
  for(const folder of inputs)capture.verifyRoll(folder,revision)
  const selections=[
    ['H-avenue',0,'H-feature3'],['P-works',0,'P-feature8'],
    ['H-avenue-night',1,'H-feature4'],['P-works-night',1,'P-feature30']
  ]
  const sources=selections.map(([file,i,tag])=>{
    assert(parse(inputs[i]).some(v=>v.tag===tag),tag)
    return [file,require('./still-image.cjs').source(path.join(inputs[i],tag+'.png'))]
  })
  for(const [file,source] of sources){
    const out=path.join(root,'art/districts/raids',file+'.png')
    require('node:child_process').execFileSync(process.env.FFMPEG||'ffmpeg',
      ['-v','error','-xerror','-y','-i',source,'-frames:v','1','-pix_fmt','rgb24','-pred','mixed',out])
    require('./still-image.cjs').source(out,true)
  }
}
if(require.main===module){
  if(process.argv[2]==='--briefings')briefings(process.argv.slice(3))
  else encode().catch(e=>{console.error(e);process.exitCode=1})
}
module.exports={parse}
