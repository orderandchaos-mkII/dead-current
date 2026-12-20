// Pass a generated workshop .blend as the first argument for a real Blender
// round trip. Without it the test needs only Node and the mesh recipes.
'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const assert=require('node:assert/strict')
const {spawnSync}=require('node:child_process')
const parts=require('../tools/prop-kit.cjs')
const pipes=require('../tools/pipe-network.cjs')
const {surfaces,clearance}=require('../tools/furnishings.cjs')
const {load,validate}=require('../tools/blender-props.cjs')
const {palette}=parts
function source(name){
  const faces=parts.mesh(name),vertices=faces.flatMap(f=>f.points.map(p=>[...p]))
  const triangles=faces.map(({key},j)=>[3*j,3*j+1,3*j+2,key])
  const anchors={}
  for(const p of pipes.ports(name))anchors['port_'+p.name]=p
  for(const [j,p] of (surfaces[name]||[]).entries())anchors['surface_'+String(j+1).padStart(2,'0')]={position:p}
  return {version:1,name,vertices,triangles,anchors,clearance:clearance[name]}
}
function check(){
  const part='pipe-tee'
  const mesh=source(part)
  assert.equal(validate(part,mesh,palette).length,mesh.triangles.length)
  assert.throws(()=>validate(part,{...mesh,name:'saloon'},palette),/name/)
  assert.throws(()=>validate(part,{...mesh,anchors:{}},palette),/port_A/)
  const {position:p,radius:r}=mesh.anchors.port_A
  for(const v of mesh.vertices){
    if(Math.abs(v[0]-p[0])+Math.abs(v[1]-p[1]-r)+Math.abs(v[2]-p[2])<1e-6)v[0]+=.011
  }
  assert.throws(()=>validate(part,mesh,palette),/rim/)
  const deck=source('workbench')
  validate('workbench',deck,palette)
  assert.throws(()=>validate('workbench',{...deck,clearance:[0,0,0]},palette),/clearance/)
  for(const v of deck.vertices)if(v[1]>.03)v[1]+=.03
  assert.throws(()=>validate('workbench',deck,palette),/surface_01/)
  const simple={version:1,name:'terminal',vertices:[[0,0,0],[.1,0,0],[0,.1,0]],triangles:[[0,1,2,'mint']]}
  const test=data=>validate('terminal',{...simple,...data},palette)
  assert.deepEqual(test({})[0].n,[0,0,1])
  assert.throws(()=>test({vertices:[[0,.2,0],[.1,.2,0],[0,.1,0]]}),/bottom/)
  assert.throws(()=>test({triangles:[[0,1,3,'mint']]}),/index/)
  assert.throws(()=>test({triangles:[[0,1,2,'neon']]}),/pigment/)
  assert.throws(()=>test({vertices:[[0,0,0],[1,0,0],[0,0,0]]}),/degenerate/)
  // The local district grid rounds to 1/512 m. Straddle the half-step.
  assert.throws(()=>test({vertices:[[0,0,0],[.0009,0,0],[0,1,0]]}),/packed/)
  assert.equal(test({vertices:[[0,0,0],[.001,0,0],[0,1,0]]}).length,1)
  assert.throws(()=>test({triangles:Array(parts.limits.terminal+1).fill(simple.triangles[0])}),/triangles/)
  assert.throws(()=>load('../terminal',palette),/name/)
  assert.equal(load('terminal',palette,dir),null)
  const file=path.join(dir,'terminal.json')
  fs.writeFileSync(file,JSON.stringify(simple))
  assert.equal(load('terminal',palette,dir)[0].key,'mint')
  fs.unlinkSync(file)
}
function roundTrip(input){
  const cmd=path.resolve(__dirname,'../tools/blender-props.cjs')
  function run(expected,...args){
    const r=spawnSync(process.execPath,[cmd,'--out',dir,...args],{encoding:'utf8'})
    assert.equal(r.status,expected,r.stdout+r.stderr)
    return r.stdout+r.stderr
  }
  const names=Object.keys(parts.limits)
  run(0,input,...names)
  run(0,'--check')
  for(const name of names){
    const original=parts.mesh(name),edited=load(name,palette,dir)
    assert.equal(edited.length,original.length,name)
    const colours=f=>f.map(t=>t.key).sort()
    assert.deepEqual(colours(edited),colours(original),name)
    for(let i=0;i<3;i++){
      const coords=f=>f.flatMap(t=>t.points.map(v=>v[i])).sort((a,b)=>a-b)
      const before=coords(original),after=coords(edited)
      assert(before.every((v,j)=>Math.abs(v-after[j])<1e-5),'Coordinate mismatch on '+name)
    }
  }
  // Exercise overwrite protection in a disposable directory.
  const file=path.join(dir,'terminal.json')
  const original=fs.readFileSync(file,'utf8')
  fs.writeFileSync(file,original+' ')
  assert.match(run(1,input,'terminal'),/--replace/)
  assert.equal(fs.readFileSync(file,'utf8'),original+' ')
  run(0,'--replace',input,'terminal')
  assert.equal(fs.readFileSync(file,'utf8'),original)
  const backup=fs.readdirSync(dir).find(name=>name.startsWith('backup-'))
  assert.equal(fs.readFileSync(path.join(dir,backup,'terminal.json'),'utf8'),original+' ')
  console.log('Round-tripped '+names.length+' district meshes through Blender')
}
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'dc-props-test-'))
try{
  check()
  if(process.argv[2])roundTrip(process.argv[2])
  console.log('Blender override checks passed')
}finally{fs.rmSync(dir,{recursive:true,force:true})}
