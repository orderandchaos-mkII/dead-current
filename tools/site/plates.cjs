// Generate both styles of atlas tiles from the same game draw calls.
// --check needs no compiler, GPU or authoring files outside the checkout.
'use strict'
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const root=path.resolve(__dirname,'../..')
const build=path.resolve(root,process.env.DC_ATLAS_BUILD||'build')
const source=path.join(build,'districts')
const program=path.join(build,'dc-plates')
const folder=path.join(root,'docs/atlas/tiles')
const record=path.join(root,'design/maps/archive/plates.json')
const impl=path.join(__dirname,'aerial.cpp')
const schema=path.join(__dirname,'plates.cjs')
const sha=p=>createHash('sha256').update(fs.readFileSync(p)).digest('hex')
const mesh=k=>k==='K'?'kestrel.bin.gz':'silt.bin.gz'
const runtime=(k,folder='docs/play/data')=>path.join(root,folder,mesh(k))
function index(k){
  const meta=JSON.parse(fs.readFileSync(path.join(source,k+'.json')))
  assert.equal(meta.key,k)
  assert.deepEqual(meta.bounds,[120,66,880,484])
  assert.equal(meta.sha256,sha(path.join(source,mesh(k))),'Stale metadata for '+k)
  const roofs=[...meta.plots,...meta.frontages]
  assert.equal(new Set(roofs.map(p=>p.id)).size,roofs.length)
  return meta
}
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
  const lots=[...info.plots,...info.frontages].sort((a,b)=>a.start-b.start)
  const data=[info.groups.length+' '+lots.length,
    ...info.groups.map(g=>g.replaceAll(' ','_')),
    ...lots.map(({id,start,end,x,z,w,d,angle,access})=>[id,start,end,x,z,w,d,angle,access].join(' '))]
  const res=execFileSync(program,[path.join(source,mesh(k)),folder,k],
    {input:data.join('\n')+'\n',encoding:'utf8'})
  const {roofs,samples,cornerErrorMm}=JSON.parse(res)
  assert.equal(roofs,lots.length)
  console.log(k,roofs,'roofs /',samples,'samples /',cornerErrorMm,'mm maximum eave error')
  return {source:info.sha256,roofs,samples,cornerErrorMm,
    files:Object.fromEntries(names(k).map(n=>[n,sha(path.join(folder,n))]))}
}
function check(native=false){
  const proof=JSON.parse(fs.readFileSync(record))
  assert.equal(proof.renderer,sha(impl),'Rebuild the plates after editing the renderer')
  assert.equal(proof.exporter,sha(schema),'Rebuild the plates after editing the exporter')
  for(const k of 'KS'){
    const stats=proof[k]
    assert.equal(stats.source,sha(runtime(k)),'Browser pack and plate differ in '+k)
    if(native){
      const meta=index(k)
      assert.equal(meta.sha256,stats.source,'Compiled pack and plate differ in '+k)
      assert.equal(stats.source,sha(path.join(build,'assets',mesh(k))),'Native pack and plate differ in '+k)
      assert.equal(stats.roofs,meta.plots.length+meta.frontages.length)
    }
    assert.equal(stats.samples,289*stats.roofs)
    assert.ok(stats.cornerErrorMm<=11.2)
    assert.deepEqual(Object.keys(stats.files),names(k))
    for(const name of names(k))assert.equal(sha(path.join(folder,name)),stats.files[name],name)
  }
  assert.deepEqual(fs.readdirSync(folder).filter(f=>!f.startsWith('.')).sort(),[...names('K'),...names('S')].sort())
  return proof
}
if(require.main===module){
  if(process.argv.includes('--check')){
    const stats=check(process.argv.includes('--native'))
    console.log('Verified 68 plates and',stats.K.roofs+stats.S.roofs,'buildings')
  }else{
    fs.mkdirSync(folder,{recursive:true})
    fs.mkdirSync(path.dirname(record),{recursive:true})
    const flags=execFileSync('pkg-config',['--cflags','--libs','libwebp'],{encoding:'utf8'}).trim().split(/\s+/)
    execFileSync(process.env.CXX||'c++',['-O3','-std=c++17','-Wall','-Wextra',impl,...flags,'-lz','-o',program],
      {stdio:'inherit'})
    const out={renderer:sha(impl),exporter:sha(schema),K:bake('K'),S:bake('S')}
    fs.writeFileSync(record,JSON.stringify(out,null,2)+'\n')
  }
}
module.exports={index,check}
