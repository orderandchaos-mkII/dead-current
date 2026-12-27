// Generate both styles of atlas tiles from the same game draw calls.
// --check needs no compiler, GPU or authoring files outside the checkout.
'use strict'
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const root=path.resolve(__dirname,'../..')
const build=path.resolve(root,process.env.DC_ATLAS_BUILD||'build/raids')
const source=path.join(build,'districts')
const program=path.join(build,'dc-plates')
const folder=path.join(root,'docs/atlas/tiles')
const record=path.join(root,'design/maps/archive/plates.json')
const impl=path.join(__dirname,'aerial.cpp')
const schema=path.join(__dirname,'plates.cjs')
const sha=p=>createHash('sha256').update(fs.readFileSync(p)).digest('hex')
const projection=require('../districts/overhead.cjs')
const {mesh}=projection
const {keys}=require('./districts.cjs')
const shared=ext=>path.join(__dirname,'../districts/overhead.'+ext)
const drawingHash=()=>createHash('sha256').update(fs.readFileSync(impl)).update(fs.readFileSync(shared('hpp'))).update(fs.readFileSync(path.join(root,'src/map-sheet.hpp'))).digest('hex')
const exportHash=()=>createHash('sha256').update(fs.readFileSync(schema)).update(fs.readFileSync(shared('cjs'))).digest('hex')
const runtime=(k,folder='docs/play/data')=>path.join(root,folder,mesh(k))
const index=k=>projection.index(source,k)
function names(k){
  const names=[]
  for(const type of ['plan','air']){
    const stem=k+'-'+type
    names.push(stem+'.webp')
    for(let i=0;i<4;i++)for(let j=0;j<4;j++)names.push(stem+'-'+i+j+'.webp')
  }
  return names
}
function bake(k){
  const info=index(k)
  const lots=projection.slabs(info)
  const res=execFileSync(program,[path.join(source,mesh(k)),folder,k],
    {input:projection.survey(info),encoding:'utf8'})
  const {roofs:slabs,samples,cornerErrorMm}=JSON.parse(res)
  assert.equal(slabs,lots.length)
  const roofs=info.lots.length
  console.log(k,roofs,'roofs /',samples,'samples /',cornerErrorMm,'mm maximum eave error')
  return {source:info.sha256,roofs,slabs,samples,cornerErrorMm,
    files:Object.fromEntries(names(k).map(n=>[n,sha(path.join(folder,n))]))}
}
function check(native=false){
  const proof=JSON.parse(fs.readFileSync(record))
  assert.equal(proof.renderer,drawingHash(),'Rebuild the plates after editing the renderer')
  assert.equal(proof.exporter,exportHash(),'Rebuild the plates after editing the exporter')
  for(const k of keys){
    const stats=proof[k]
    assert.equal(stats.source,sha(runtime(k)),'Browser pack and plate differ in '+k)
    if(native){
      const meta=index(k)
      assert.equal(meta.sha256,stats.source,'Compiled pack and plate differ in '+k)
      assert.equal(stats.source,sha(path.join(build,'assets',mesh(k))),'Native pack and plate differ in '+k)
      assert.equal(stats.roofs,meta.lots.length)
    }
    assert.equal(stats.samples,289*stats.slabs)
    assert(stats.slabs>=stats.roofs)
    assert.ok(stats.cornerErrorMm<=11.2)
    assert.deepEqual(Object.keys(stats.files),names(k))
    for(const name of names(k))assert.equal(sha(path.join(folder,name)),stats.files[name],name)
  }
  assert.deepEqual(fs.readdirSync(folder).filter(f=>!f.startsWith('.')).sort(),keys.flatMap(names).sort())
  return proof
}
if(require.main===module){
  if(process.argv.includes('--check')){
    const stats=check(process.argv.includes('--native'))
    console.log('Verified',keys.flatMap(names).length,'plates and',keys.reduce((n,k)=>n+stats[k].roofs,0),'buildings')
  }else{
    fs.mkdirSync(folder,{recursive:true})
    fs.mkdirSync(path.dirname(record),{recursive:true})
    const flags=execFileSync('pkg-config',['--cflags','--libs','libwebp'],{encoding:'utf8'}).trim().split(/\s+/)
    execFileSync(process.env.CXX||'c++',['-O3','-std=c++17','-Wall','-Wextra',impl,...flags,'-lz','-o',program],
      {stdio:'inherit'})
    const out={renderer:drawingHash(),exporter:exportHash(),...Object.fromEntries(keys.map(k=>[k,bake(k)]))}
    fs.writeFileSync(record,JSON.stringify(out,null,2)+'\n')
  }
}
module.exports={index,check,names,mesh,build}
