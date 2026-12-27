// Dwell maps are measurements of local runs. Discard all the raw
// observations after export. Pages only gets rounded cell counts.
'use strict'
const path=require('node:path')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const execute=require('node:util').promisify(require('node:child_process').execFile)
const dir=path.resolve(__dirname,'../..',process.env.DC_ATLAS_BUILD||'build/raids')
const runs=96,duration=120,chunk=12,first=8,ready=15
const {keys,districts}=require('./districts.cjs')
// Order matches the native camera rolls. Keep the published numbers for
// the first 48 subjects stable when appending entries to each roster.
const fixed=20, circuits=20, roamers=12, visitors=15, nests=15, rivals=24
const slots=[]
function add(kind,first,n,number){
  for(let i=0;i<n;i++)slots.push({kind,index:first+i,number:number+i})
}
add('patrol',0,4,1)
add('nest',0,12,5)
add('nest',12,nests-12,49)
add('rival',0,4,17)
add('rival',4,3,52)
add('rival',7,rivals-7,81)
add('haunt',0,12,21)
add('haunt',12,visitors-12,98)
add('patrol',4,fixed-4,33)
add('patrol',fixed,14,55)
add('patrol',fixed+14,circuits-14,101)
add('roamer',0,roamers,69)
assert.equal(new Set(slots.map(s=>s.number)).size,slots.length)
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
      const {stdout}=await execute(path.join(dir,'district-watch'),[k,i,chunk,duration],{cwd:dir,maxBuffer:1<<24})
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
      assert.equal(v.length,9)
      const [raid,t,id,family,form,post,x,z,arrival]=v
      assert(raid>=i&&raid<i+chunk&&t>=0&&t<=duration&&groups[family]&&Math.abs(x)<200*districts[key].scale&&Math.abs(z)<208*districts[key].scale,line)
      assert(Number.isInteger(id)&&id>=0&&id<128,line)
      if(arrival)assert(arrival===1&&family===0&&t>=first&&t<=ready,line)
      else assert(t%2===0&&(family!==0||t>=first),line)
      if(family===2 && !t)assert(post>=0 && post<visitors,line)
      if(family===0)assert(post>=0&&post<fixed+circuits&&form>=0&&form<3,line)
      rows.push({raid,t,id,kind:groups[family],form,post,x,z,arrival})
    }
  }
  assert.equal(new Set(rows.map(r=>r.raid)).size,runs)
  const posts=Array.from({length:runs},()=>new Set())
  for(const r of rows)if(r.arrival&&r.post<fixed)posts[r.raid].add(r.post)
  for(const [i,seats] of posts.entries())assert(seats.size>=10&&seats.size<=fixed,`${key} raid ${i} missing a watch post`)
  return rows
}
if(require.main===module)survey().catch(err=>{console.error(err);process.exitCode=1})
module.exports={samples,runs,duration,first,ready,slots,circuits,roamers,fixed}
