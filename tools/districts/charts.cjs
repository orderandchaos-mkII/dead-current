// Run the rasterizer once per district to bound peak memory. Keep these
// files alongside the matching meshes for the app bundle and web pack.
'use strict'
const fs=require('node:fs'),path=require('node:path')
const {execFileSync}=require('node:child_process')
const assert=require('node:assert/strict')
const projection=require('./overhead.cjs')
const [, , program, directory, keys='YBM']=process.argv
for(const key of keys){
  const info=projection.index(directory,key)
  const slabs=projection.slabs(info)
  const mesh=path.join(directory,projection.mesh(key))
  const chart=mesh.replace(/\.bin\.gz$/,'-map.bin.gz')
  const tmp=chart+'.tmp'
  // The street batch includes both wooden props and leaves in material 13.
  const crowns=info.props.filter(p=>['wind-pine','ash','pollard','apple'].includes(p[3]))
    .map(([x,z,,type,s])=>[x,z,s*(type==='wind-pine'?2.25:3.55)].join(' '))
  const podiums=key==='H'?projection.input(info.podiums.map(p=>p.join(' '))):''
  let works=''
  if(key==='P'){
    // The saw-tooth, barrel and monitor roofs are separate from the
    // normal three-metre tar slabs. Include their eave audit and the
    // actual openings in the structure, including side loading bays.
    const {halls,layouts}=info.works
    assert.equal(layouts.length,halls.length)
    const bays=halls.map(([area,,x,z,w,d],i)=>{
      const {sector,eave,doors}=layouts[i]
      assert.equal(area,sector)
      assert(doors.length>=4)
      return [x,z,w,d,eave].join(' ')
    })
    const access=info.lots.flatMap(p=>p.doors.map(([x,z,w,,u,v])=>[x,z,w,u,v]))
    for(const l of layouts)access.push(...l.doors)
    works=projection.input(bays)+projection.input(access.map(a=>a.join(' ')))
  }
  const input=projection.input(slabs)+projection.input(crowns)+podiums+works
  const report=JSON.parse(execFileSync(program,[mesh,tmp,key],{input,encoding:'utf8'}))
  assert.equal(report.roofs,slabs.length)
  fs.renameSync(tmp,chart)
  console.log(info.name,info.lots.length+(info.works?.halls.length||0),'roofs,',report.samples,'checks,',fs.statSync(chart).size,'bytes')
}
