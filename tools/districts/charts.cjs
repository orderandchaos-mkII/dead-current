// Run the rasterizer once per district to bound peak memory. Keep these
// files alongside the matching meshes for the app bundle and web pack.
'use strict'
const fs=require('node:fs'),path=require('node:path')
const {execFileSync}=require('node:child_process')
const assert=require('node:assert/strict')
const projection=require('./overhead.cjs')
const [, , program, directory, keys='HP']=process.argv
for(const key of keys){
  const info=projection.index(directory,key)
  const slabs=projection.slabs(info)
  const mesh=path.join(directory,projection.mesh(key))
  const chart=mesh.replace(/\.bin\.gz$/,'-map.bin.gz')
  const tmp=chart+'.tmp'
  const input=projection.survey(info)
  const report=JSON.parse(execFileSync(program,[mesh,tmp,key],{input,encoding:'utf8'}))
  assert.equal(report.roofs,slabs.length)
  fs.renameSync(tmp,chart)
  console.log(info.name,info.lots.length+(info.works?.halls.length||0),'roofs,',report.samples,'checks,',fs.statSync(chart).size,'bytes')
}
