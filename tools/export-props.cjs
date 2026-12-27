#!/usr/bin/env node
// Self-contained glTF 2.0 with named pigments. No texture, vendor API or key.
'use strict'
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {mesh,limits,palette,emit}=require('./prop-kit.cjs')
const {ports}=require('./pipe-network.cjs')
const {surfaces,clearance}=require('./furnishings.cjs')
const root=path.resolve(__dirname,'..')
const dir=path.join(root,'art','models','props')
const check=process.argv.includes('--check'),plates=process.argv.includes('--sheet')
const u32=n=>{let b=Buffer.alloc(4);b.writeUInt32LE(n);return b}
function save(name,contents){
  const target=path.join(dir,name)
  if(check){
    if(!fs.readFileSync(target).equals(contents))throw Error('Stale prop library entry '+name)
  }else fs.writeFileSync(target,contents)
}
function pack(name,faces){
  const materials=[],accessors=[],bufferViews=[],chunks=[],primitives=[]
  let length=0
  function view(data,target){
    const byteOffset=length
    length+=data.length
    chunks.push(data)
    const pad=(-length)&3
    if(pad){chunks.push(Buffer.alloc(pad));length+=pad}
    return bufferViews.push({buffer:0,byteOffset,byteLength:data.length,target})-1
  }
  function attr(values,type){
    const indices=type==='SCALAR'
    const count=indices?values.length:values.length/3
    const binary=indices?new Uint16Array(values):new Float32Array(values)
    const a={bufferView:view(Buffer.from(binary.buffer),indices?34963:34962),
             componentType:indices?5123:5126,count,type}
    if(!indices){
      const column=i=>binary.filter((_,j)=>j%3===i)
      a.min=[0,1,2].map(i=>Math.min(...column(i)))
      a.max=[0,1,2].map(i=>Math.max(...column(i)))
    }
    return accessors.push(a)-1
  }
  for(const [key,colour] of Object.entries(palette)){
    const group=faces.filter(f=>f.key===key)
    if(!group.length)continue
    const rgb=colour.map(a=>+(a**2.2).toFixed(6))
    const material={name:key,doubleSided:true,pbrMetallicRoughness:{
      baseColorFactor:[...rgb,1],metallicFactor:key==='slate'?.19:0,roughnessFactor:key==='glass'?.21:.761}}
    if(emit(key))material.emissiveFactor=rgb
    let position=[],normal=[],indices=[],lookup=new Map()
    for(const f of group){
      for(const p of f.points){
        const id=[...p,...f.n].map(a=>a.toFixed(6)).join(' ')
        if(!lookup.has(id)){
          lookup.set(id,position.length/3)
          position.push(...p)
          normal.push(...f.n)
        }
        indices.push(lookup.get(id))
      }
    }
    assert(position.length/3<65536)
    primitives.push({material:materials.push(material)-1,mode:4,
      attributes:{POSITION:attr(position,'VEC3'),NORMAL:attr(normal,'VEC3')},
      indices:attr(indices,'SCALAR')})
  }
  const doc={asset:{version:'2.0',generator:'Dead Current / prop-kit'},scene:0,scenes:[{nodes:[0]}],
    nodes:[{mesh:0,name,extras:{triangles:faces.length,source:'Local authored mesh',metres:true,
      ports:ports(name).length?ports(name):undefined,surfaces:surfaces[name],clearance:clearance[name]}}],
    meshes:[{name,primitives}],accessors,bufferViews,materials,buffers:[{byteLength:length}]}
  let json=Buffer.from(JSON.stringify(doc))
  json=Buffer.concat([json,Buffer.alloc((-json.length)&3,32)])
  return Buffer.concat([Buffer.from('glTF'),u32(2),u32(28+json.length+length),
    u32(json.length),Buffer.from('JSON'),json,u32(length),Buffer.from('BIN\0'),...chunks])
}
const files=Object.keys(limits),sheet=[Buffer.from('DCP1'),u32(files.length)]
if(!check&&!plates)fs.mkdirSync(dir,{recursive:true})
let total=0
const readme=['# District prop library','',
  'These local meshes share their source with the native district baker. The Blender scene groups the same props by category and keeps their scale in metres. No paid generation service is required.',
  '', 'For pipe sockets see the [pipework guide](../../PIPEWORK.md). Furniture nodes include usable shelf centres and clearance in metres. Named socket positions and directions live in the GLB node extras.', '',
  'Open any GLB in Blender. Each file uses metres, +Y up, +Z forward, a ground-level pivot, indexed triangles, flat normals and named materials. Mint glass and phosphor have emissive material values. The engine adds ink, weather and light at runtime. The relay shell is a closed study for a small utility outbuilding. The walkable Relay 09 uses an authored interior and openable doors.',
  '', '| Prop | Isolated drawing | Triangles | Target ceiling | Width × height × depth, m |',
  '| --- | --- | ---: | ---: | --- |']
for(const name of files) {
  const faces=mesh(name),limit=limits[name]
  assert(faces.length<=limit,name+' exceeds target')
  const points=faces.flatMap(f=>f.points)
  for(const f of faces){
    assert(f.n.every(Number.isFinite)&&Math.abs(Math.hypot(...f.n)-1)<1e-5)
    for(const p of f.points)assert(p.every(Number.isFinite)&&p[1]>=-1e-5)
  }
  const dim=[0,1,2].map(i=>{const all=points.map(p=>p[i]);return (Math.max(...all)-Math.min(...all)).toFixed(2)})
  total+=faces.length
  if(plates){
    const title=Buffer.alloc(24)
    title.write(name)
    const v=faces.flatMap(f=>f.points.flatMap(p=>[...p,...palette[f.key],...f.n,emit(f.key)?1:13]))
    sheet.push(title,u32(faces.length),Buffer.from(new Float32Array(v).buffer))
  }else save(name+'.glb',pack(name,faces))
  const source='../../prop-studies/'+name+'.png'
  const study=fs.existsSync(path.resolve(dir,source))?'[PNG]('+source+')':'—'
  readme.push('| ['+name+']('+name+'.glb) | '+study+' | '+faces.length+' | '+limit+' | '+dim.join(' × ')+' |')
}
readme.push('','Rebuild with `node tools/export-props.cjs` and verify with `node tools/export-props.cjs --check`. The [native lighting study](../../../captures/props.webp) renders the same vertices through the character preview shader.','')
if(plates){
  const tmp=path.resolve(process.argv[process.argv.indexOf('--sheet')+1]||path.join(root,'captures','local','native'))
  fs.mkdirSync(tmp,{recursive:true})
  fs.writeFileSync(path.join(tmp,'props.bin'),Buffer.concat(sheet))
}else save('README.md',Buffer.from(readme.join('\n')))
console.log(files.length+' local district meshes / '+total+' triangles')
