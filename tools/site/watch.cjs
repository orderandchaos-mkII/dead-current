// Dwell maps are measurements of local runs. Discard all the raw
// observations after export. Pages only gets rounded cell counts.
'use strict'
const path=require('node:path')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const execute=require('node:util').promisify(require('node:child_process').execFile)
const dir=path.resolve(__dirname,'../../build/streets')
const runs=96,duration=120,chunk=12
const groups=['patrol','nest','haunt','rival']
const prefix=(area,start)=>path.join(dir,'watch',area+'-'+start+'.txt')
async function survey(){
  const jobs=[]
  fs.mkdirSync(path.join(dir,'watch'),{recursive:true})
  for(let i=0;i<runs;i+=chunk)for(const area of [0,1])jobs.push([area,i])
  await Promise.all(Array.from({length:4},async()=>{
    while(jobs.length){
      const [k,i]=jobs.shift()
      const {stdout}=await execute(path.join(dir,'district-watch'),[k,i,chunk,duration],{maxBuffer:1<<24})
      fs.writeFileSync(prefix(k,i),stdout)
      console.log(k?'Silt Marsh':'Kestrel',i+1,i+chunk)
    }
  }))
}
function samples(key){
  const rows=[]
  for(let i=0;i<runs;i+=chunk){
    const raw=fs.readFileSync(prefix(key==='K'?0:1,i),'utf8')
    for(const line of raw.trim().split('\n')){
      const v=line.split(' ').map(Number)
      assert.equal(v.length,8)
      const [raid,t,id,family,form,post,x,z]=v
      assert(raid>=i&&raid<i+chunk&&t>=0&&t<=duration&&groups[family]&&x>=120&&x<=880&&z>=66&&z<=484,line)
      rows.push({raid,t,id,kind:groups[family],form,post,x,z})
    }
  }
  assert.equal(new Set(rows.map(r=>r.raid)).size,runs)
  return rows
}
if(require.main===module)survey().catch(err=>{console.error(err);process.exitCode=1})
module.exports={samples,runs,duration}
