// A compact, local floor book for the comparison page. Keep the old survey
// for the pink drawings. All playable geometry comes from the district bake.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const assert=require('node:assert/strict')
const {furnished}=require('../../../tools/districts/stair-plans.cjs')
const root=path.resolve(__dirname,'../../..')
const build=path.resolve(root,process.env.DC_ATLAS_BUILD||'build/raids')
const source=path.join(build,'districts')
const target=path.join(__dirname,'floors.js')
const trim=n=>Math.round(n*1000)/1000
function load(){
  const sites={}
  for(const key of ['H','P']){
    const map=JSON.parse(fs.readFileSync(path.join(source,key+'.json'),'utf8'))
    for(const l of map.lots){
      if(l.floors.length<2)continue
      const id=key+l.address
      sites[id]=furnished(l,i=>map.stock[i][3])
    }
  }
  return sites
}
function stringify(sites){
  return '// Generated with node design/maps/circulation/floors.cjs after the district bake.\nconst floors={\n'+
    Object.entries(sites).map(([id,v])=>JSON.stringify(id)+':'+JSON.stringify(v,(_,value)=>typeof value==='number'?trim(value):value)).join(',\n')+'\n}\n'
}
function current() {
  const source=fs.readFileSync(target,'utf8')
  return JSON.parse(source.slice(source.indexOf('{')))
}
if(require.main===module){
  const data=load()
  if(process.argv.includes('--check'))assert.equal(fs.readFileSync(target,'utf8')===stringify(data),true,'Regenerate stairs floor book')
  else fs.writeFileSync(target,stringify(data))
  console.log(Object.keys(data).length,'buildings with',Object.values(data).reduce((n,x)=>n+x.levels.length,0),'furnished floors')
}
module.exports={load,stringify,current}
