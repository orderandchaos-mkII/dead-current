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
// Keep matched visits to a few readable secondary shop locations. Other
// interiors are included as floor plans but do not get a camera pin.
// Y4, B8 and B10 also supply the Weighbridge, Drain Works and Red Sluice interiors.
const shops={Y:[0,4,6,7,11],B:[0,1,2,3,6,8,10],M:[0,2,6,8,10]}
function parse(folder){
  return fs.readFileSync(path.join(folder,'cameras.tsv'),'utf8').trim().split('\n').map(row=>{
    const [tag,...coords]=row.split('\t')
    assert(/^[YBM]-[a-z]+\d*$/.test(tag),tag)
    const [x,z,yaw,pitch]=coords.map(Number)
    assert(coords.length===4&&[x,z,yaw,pitch].every(Number.isFinite))
    return {tag,x,z,yaw:yaw-Math.PI/2,pitch}
  }).filter(({tag})=>{
    const shop=tag.match(/-(room|street)(\d+)$/)
    return !shop||shops[tag[0]].includes(+shop[2])
  })
}
async function encode(){
  const inputs=process.argv.slice(2)
  assert.equal(inputs.length,2,'Supply the folders from --survey raids and --survey night')
  const capture=require('./screen-capture.cjs'),revision=capture.revision()
  for(const dir of inputs)capture.verifyRoll(dir,revision)
  const frames=parse(inputs[0])
  assert.deepEqual(frames,parse(inputs[1]),'Incompatible camera rolls')
  assert.equal(frames.length,new Set(frames.map(f=>f.tag)).size)
  for(const key of 'YBM')assert.equal(frames.filter(f=>f.tag[0]===key).length,55+2*shops[key].length,key+' camera roll')
  // A new stock layout or shop selection can retire numbered views.
  // Only move files from the old manifest, and only if still unmodified.
  const retired=[],live=new Set(frames.map(f=>f.tag))
  if(fs.existsSync(record))for(const {tag,digests} of JSON.parse(fs.readFileSync(record,'utf8'))){
    if(live.has(tag))continue
    assert(/^[YBM]-(?:aid|stairs|freight|rack|room|street)\d+$/.test(tag),tag)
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
  // Use the exact same exposures for the deployment screen's six prints.
  const prints=path.join(root,'art/districts/raids')
  for(const tag of ['Y-track','B-front2','M-reverse'])for(const n of [0,1])
    fs.copyFileSync(path.join(inputs[n],tag+'.png'),path.join(prints,tag+(n?'-night':'')+'.png'))
  if(retired.length){
    const backup=fs.mkdtempSync(path.join(inputs[0],'retired-'))
    for(const {file,name} of retired)fs.renameSync(file,path.join(backup,name))
    console.log('Previous views saved under',backup)
  }
  fs.writeFileSync(record,JSON.stringify(frames,null,2)+'\n')
  console.log(frames.length,'paired in-game locations')
}
if(require.main===module)encode().catch(e=>{console.error(e);process.exitCode=1})
module.exports={shops}
