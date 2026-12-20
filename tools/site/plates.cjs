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
const mesh=k=>({Y:'switchyard',B:'breakwater',M:'meridian'})[k]+'.bin.gz'
const runtime=(k,folder='docs/play/data')=>path.join(root,folder,mesh(k))
function index(k){
  const meta=JSON.parse(fs.readFileSync(path.join(source,k+'.json')))
  assert.equal(meta.key,k)
  meta.sha256=sha(path.join(source,mesh(k)))
  assert(meta.lots.length>48)
  assert.equal(new Set(meta.lots.map(p=>p.id)).size,meta.lots.length)
  for(const p of meta.lots){
    const [a,b,c]=p.plan
    p.theta=Math.atan2(b[1]-a[1],b[0]-a[0])
    p.w=Math.hypot(a[0]-b[0],a[1]-b[1])
    p.d=Math.hypot(b[0]-c[0],b[1]-c[1])
    p.access=p.doors.length?'interior':'sealed'
    assert(p.plan.every(([x,z])=>Math.abs(x)<144&&Math.abs(z)<208))
    // A shop awning can skew the visual bounding box. Roofs, doors
    // and room picking use the centre of the actual wall rectangle.
    p.x=(c[0]+a[0])/2
    p.z=(c[1]+a[1])/2
  }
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
  // Validate each component of a stepped footprint. A courtyard or
  // recess can expose a street even when all four outside corners fit.
  const lots=info.lots.flatMap((p,group)=>p.solids.map(([x,z,w,d],i)=>
    [group,p.id+'_'+i,x,z,w,d,p.theta,p.access].join(' ')))
  const data=[lots.length,...lots]
  const res=execFileSync(program,[path.join(source,mesh(k)),folder,k],
    {input:data.join('\n')+'\n',encoding:'utf8'})
  const {roofs:slabs,samples,cornerErrorMm}=JSON.parse(res)
  assert.equal(slabs,lots.length)
  const roofs=info.lots.length
  console.log(k,roofs,'roofs /',samples,'samples /',cornerErrorMm,'mm maximum eave error')
  return {source:info.sha256,roofs,slabs,samples,cornerErrorMm,
    files:Object.fromEntries(names(k).map(n=>[n,sha(path.join(folder,n))]))}
}
function check(native=false){
  const proof=JSON.parse(fs.readFileSync(record))
  assert.equal(proof.renderer,sha(impl),'Rebuild the plates after editing the renderer')
  assert.equal(proof.exporter,sha(schema),'Rebuild the plates after editing the exporter')
  for(const k of 'YBM'){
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
  assert.deepEqual(fs.readdirSync(folder).filter(f=>!f.startsWith('.')).sort(),[...'YBM'].flatMap(names).sort())
  return proof
}
if(require.main===module){
  if(process.argv.includes('--check')){
    const stats=check(process.argv.includes('--native'))
    console.log('Verified 102 plates and',stats.Y.roofs+stats.B.roofs+stats.M.roofs,'buildings')
  }else{
    fs.mkdirSync(folder,{recursive:true})
    fs.mkdirSync(path.dirname(record),{recursive:true})
    const flags=execFileSync('pkg-config',['--cflags','--libs','libwebp'],{encoding:'utf8'}).trim().split(/\s+/)
    execFileSync(process.env.CXX||'c++',['-O3','-std=c++17','-Wall','-Wextra',impl,...flags,'-lz','-o',program],
      {stdio:'inherit'})
    const out={renderer:sha(impl),exporter:sha(schema),Y:bake('Y'),B:bake('B'),M:bake('M')}
    fs.writeFileSync(record,JSON.stringify(out,null,2)+'\n')
  }
}
module.exports={index,check,names,mesh,build}
