// Dwell maps are measurements of local runs. Discard all the raw
// observations after export. Pages only gets rounded cell counts.
'use strict'
const path=require('node:path')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const execute=require('node:util').promisify(require('node:child_process').execFile)
const dir=path.resolve(__dirname,'../..',process.env.DC_ATLAS_BUILD||'build/raids')
const runs=96,duration=120,chunk=12
const {keys,districts}=require('./districts.cjs')
// A district has 14 fixed posts, six inspections and 12 moving patrols.
const fixed=20, circuits=12
// Roamers contribute to horror dwell time, separate from the original
// fixed nests the atlas has a photograph and location pin for.
const groups=['patrol','nest','haunt','rival','roamer']
const prefix=(area,start)=>path.join(dir,'watch',area+'-'+start+'.txt')
async function survey(){
  const jobs=[]
  fs.mkdirSync(path.join(dir,'watch'),{recursive:true})
  for(let i=0;i<runs;i+=chunk)for(const key of keys)jobs.push([key,i])
  await Promise.all(Array.from({length:4},async()=>{
    while(jobs.length){
      const [key,i]=jobs.shift()
      const {id:k,name}=districts[key]
      if(process.argv.includes('--resume')&&fs.existsSync(prefix(k,i)))continue
      const {stdout}=await execute(path.join(dir,'district-watch'),[k,i,chunk,duration],{maxBuffer:1<<24})
      fs.writeFileSync(prefix(k,i),stdout)
      console.log(name,i+1,i+chunk)
    }
  }))
}
function samples(key){
  const rows=[]
  for(let i=0;i<runs;i+=chunk){
    const raw=fs.readFileSync(prefix(districts[key].id,i),'utf8')
    for(const line of raw.trim().split('\n')){
      const v=line.split(' ').map(Number)
      assert.equal(v.length,8)
      const [raid,t,id,family,form,post,x,z]=v
      assert(raid>=i&&raid<i+chunk&&t>=0&&t<=duration&&groups[family]&&Math.abs(x)<144*districts[key].scale&&Math.abs(z)<208*districts[key].scale,line)
      assert(Number.isInteger(id)&&id>=0&&id<100&&t%2===0,line)
      if(family===2 && !t)assert(post>=0 && post<12,line)
      if(family===0)assert(t>=10&&post>=0&&post<fixed+circuits&&form>=0&&form<3,line)
      rows.push({raid,t,id,kind:groups[family],form,post,x,z})
    }
  }
  assert.equal(new Set(rows.map(r=>r.raid)).size,runs)
  const posts=Array.from({length:runs},()=>new Set())
  for(const r of rows)if(r.t===10&&r.kind==='patrol'&&r.post<fixed)posts[r.raid].add(r.post)
  for(const [i,seats] of posts.entries())assert(seats.size>=10&&seats.size<=fixed,`${key} raid ${i} missing a watch post`)
  return rows
}
if(require.main===module)survey().catch(err=>{console.error(err);process.exitCode=1})
module.exports={samples,runs,duration}
