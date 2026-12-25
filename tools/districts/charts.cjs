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
  const input=projection.input(slabs)+projection.input(crowns)+podiums
  const report=JSON.parse(execFileSync(program,[mesh,tmp,key],{input,encoding:'utf8'}))
  assert.equal(report.roofs,slabs.length)
  fs.renameSync(tmp,chart)
  console.log(info.name,info.lots.length,'roofs,',report.samples,'checks,',fs.statSync(chart).size,'bytes')
}
