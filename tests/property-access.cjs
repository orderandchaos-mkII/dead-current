// Exercise the shipping collision hulls, with no design-time obstacle overrides.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const [program,dir]=process.argv.slice(2)
const rows=[]
let approaches=0,openings=0,streets=0
for(const [k,slug] of [['H','highcross'],['P','blackpine']]){
  const book=require('../design/maps/'+slug+'/plots.json')
  const district=JSON.parse(fs.readFileSync(path.join(dir,k+'.json')))
  const doors=new Map(district.lots.map(b=>[b.address,b.doors]))
  district.works?.layouts.forEach(({doors:d},i)=>doors.set('M'+String(i+1).padStart(2,'0'),d))
  const holdings=new Set()
  for(const lot of book.units)for(const id of lot.ids){
    assert(!holdings.has(id),id)
    assert.equal(book.buildings[id].unit,lot.id)
    holdings.add(id)
  }
  assert.equal(holdings.size,Object.keys(book.buildings).length)
  for(const [address,entrances] of doors){
    const {paths}=book.buildings[address]
    assert.equal(paths.length,entrances.length)
    for(const [i,[,coords]] of paths.entries()){
      const [x,z]=entrances[i]
      assert(Math.hypot(x-coords[0],z-coords[1])<1.5,address)
      assert(coords.length>=4&&coords.length%2===0)
      rows.push([k,'walk',address+'-'+(i+1),coords.length/2,...coords])
      approaches++
    }
  }
  for(const [i,site] of district.grounds.entries()){
    for(const [j,[role,,points]] of site.routes.entries()){
      if(role==='vehicle')continue
      rows.push([k,'walk','route'+i+'-'+j,points.length/2,...points])
      streets++
    }
    for(const [j,{kind,xy}] of site.fences.entries()){
      if(['brick','concrete','mesh','rail'].includes(kind)){
        assert.equal(xy.length,4)
        rows.push([k,kind,'barrier'+i+'-'+j,...xy])
        continue
      }
      if(!['gate','slide','torn','break'].includes(kind))continue
      assert.equal(xy.length,4)
      rows.push([k,kind,'gap'+i+'-'+j,...xy])
      openings++
    }
  }
}
assert(approaches>=628&&openings>=11&&streets>=26)
console.log(approaches,'approaches,',streets,'footways,',openings,'gates and breaches')
process.stdout.write(execFileSync(program,[],{
  input:rows.map(row=>row.join(' ')).join('\n')+'\n',stdio:['pipe','pipe','inherit']
}))
