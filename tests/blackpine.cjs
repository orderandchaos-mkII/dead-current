// Feed the real opening positions from the Studio export to the simulation.
'use strict'
const fs=require('node:fs')
const assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const [program,file]=process.argv.slice(2)
const district=JSON.parse(fs.readFileSync(file,'utf8'))
const {halls,layouts}=district.works
assert.equal(layouts.length,halls.length)
const input=[layouts.length]
for(const [i,{doors,plant,sector}] of layouts.entries()){
  const [zone,name,x,z,w,d,,yaw]=halls[i]
  const angle=yaw*Math.PI/180
  assert.equal(sector,zone)
  assert(plant.length>10,name)
  input.push(doors.length)
  for(const gate of doors){
    const [u,v,width,nx,nz]=gate
    assert(Math.abs(Math.hypot(nx,nz)-1)<.0001,name)
    const side=Math.abs(nx*Math.cos(angle)+nz*Math.sin(angle))
    assert(side<.0001||side>.9999,name)
    assert(width>=3 && Math.abs((u-x)*nx+(v-z)*nz-(side>.5?w:d)*.5)<.01,name)
    input.push(gate.join(' '))
  }
}
process.stdout.write(execFileSync(program,[],{input:input.join('\n')+'\n',stdio:['pipe','pipe','inherit']}))
