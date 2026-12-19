#!/usr/bin/env node
// Local, opt-in replacement meshes. Build recipes remain the fallback.
// Validate on import and again when reading a manually edited override.
'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {spawnSync}=require('node:child_process')
const {parseArgs}=require('node:util')
const {ports}=require('./pipe-network.cjs')
const {surfaces,clearance}=require('./furnishings.cjs')
const folder=path.resolve(__dirname,'../art/overrides/props')
const sub=(a,b)=>a.map((v,i)=>v-b[i])
const cross=([x,y,z],[a,b,c])=>[y*c-z*b,z*a-x*c,x*b-y*a]
const dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0)
const vector=p=>Array.isArray(p)&&p.length===3&&p.every(Number.isFinite)
const near=(a,b)=>vector(a)&&Math.hypot(...sub(a,b))<1e-5
function propName(name){
  if(typeof name!=='string'||!(/^[a-z0-9][a-z0-9-]*$/).test(name))throw Error('Invalid prop name')
  return name
}

// Preserve exact ring coordinates through Blender's single-precision storage.
// Only restore round-off on an existing rim, never repair a moved socket.
function rim({position,direction:d,radius}){
  const u=d[1]?[0,0,1]:[0,1,0],v=cross(d,u)
  return Array.from({length:8},(_,j)=>position.map((x,k)=>
    x+radius*(u[k]*Math.cos(j*Math.PI/4)+v[k]*Math.sin(j*Math.PI/4))))
}
function supports(faces,[x,y,z]){
  return faces.some(({points:p,n})=>{
    if(Math.abs(n[1])<.995||p.some(v=>Math.abs(v[1]-y)>.006))return false
    const sides=p.map(([a,,b],i)=>{
      const [u,,v]=p[(i+1)%3]
      return (x-a)*(v-b)-(z-b)*(u-a)
    })
    return sides.every(s=>s>=-1e-6)||sides.every(s=>s<=1e-6)
  })
}
function validate(name,data,palette){
  propName(name)
  const fail=what=>{throw Error(name+': '+what)}
  const limit=require('./prop-kit.cjs').limits[name]
  if(!Number.isInteger(limit))fail('unknown district mesh')
  if(!data||data.version!==1||data.name!==name)fail('wrong override version or object name')
  const {vertices,triangles,anchors}=data
  if(!Array.isArray(triangles)||!triangles.length||triangles.length>limit)
    fail('expected 1–'+limit+' triangles, received '+triangles?.length)
  if(!Array.isArray(vertices)||vertices.length>triangles.length*3||!vertices.every(vector))
    fail('invalid local coordinates')
  const sockets=ports(name),decks=surfaces[name]||[]
  const positions=vertices.map(p=>p.map(v=>Math.abs(v)<1e-7?0:v))
  const loops=[]
  for(const socket of sockets){
    const key='port_'+socket.name,anchor=anchors?.[key]
    if(!near(anchor?.position,socket.position)||!near(anchor?.direction,socket.direction)||
       anchor?.radius!==socket.radius)fail('missing or moved '+key)
    const loop=rim(socket)
    for(const target of loop){
      let matched=false
      for(let j=0;j<positions.length;j++)if(near(positions[j],target)){
        positions[j]=target
        matched=true
      }
      if(!matched)fail('edited rim on '+key)
    }
    loops.push(loop)
  }
  const used=new Set()
  const faces=triangles.map((t,index)=>{
    const bad=what=>fail('triangle '+(index+1)+' '+what)
    if(!Array.isArray(t)||t.length!==4)bad('has invalid data')
    const key=t[3]
    if(typeof key!=='string'||!Object.hasOwn(palette,key))bad('uses unknown pigment '+key)
    const points=t.slice(0,3).map(i=>{
      if(!Number.isInteger(i)||!positions[i])bad('has an invalid vertex index')
      used.add(i)
      return positions[i]
    })
    const normal=([a,b,c])=>cross(sub(b,a),sub(c,a))
    const raw=normal(points),len=Math.hypot(...raw)
    if(!(len>1e-9&&Number.isFinite(len)))bad('is degenerate')
    const n=raw.map(v=>v/len)
    const packed=points.map(p=>p.map(x=>Math.round(x*512)))
    if(packed.some(p=>p.some(x=>x< -32768||x>32767)))bad('is outside the world grid')
    if(dot(n,normal(packed))<=0)bad('collapses or reverses on the packed world grid')
    return {points,n,key}
  })
  if(used.size!==vertices.length)fail('unused mesh vertices')
  if(Math.abs(Math.min(...positions.map(p=>p[1])))>1e-5)fail('the bottom of the prop must touch local Z=0 in Blender')
  for(const loop of loops){
    for(let j=0;j<8;j++){
      const a=loop[j],b=loop[(j+1)%8]
      const count=faces.filter(f=>f.points.includes(a)&&f.points.includes(b)).length
      if(count!==1)fail('socket must retain eight open edges')
    }
  }
  if(decks.length&&!near(data.clearance,clearance[name]))fail('changed loot clearance')
  for(const [j,p] of decks.entries()){
    const key='surface_'+String(j+1).padStart(2,'0')
    if(!near(anchors?.[key]?.position,p)||!supports(faces,p))fail('missing or moved loot surface '+key)
  }
  return faces
}
function load(name,palette,dir=folder){
  const file=path.join(dir,propName(name)+'.json')
  let text
  try{text=fs.readFileSync(file,'utf8')}
  catch(e){if(e.code==='ENOENT')return null;throw e}
  return validate(name,JSON.parse(text),palette)
}

function extract(input,names,executable){
  const mac='/Applications/Blender.app/Contents/MacOS/Blender'
  const blender=executable||process.env.BLENDER||(fs.existsSync(mac)?mac:'blender')
  const temp=fs.mkdtempSync(path.join(os.tmpdir(),'district-props-'))
  const dump=path.join(temp,'objects.json')
  try{
    const result=spawnSync(blender,['--background','--factory-startup','--disable-autoexec',
      path.resolve(input),'--python-exit-code','1','--python',path.join(__dirname,'blender-props.py'),
      '--','--output',dump,...names],{encoding:'utf8'})
    if(result.error)throw result.error
    if(result.status!==0||!fs.existsSync(dump)){
      const log=result.stdout+result.stderr
      const reason=log.match(/^(?:ValueError|RuntimeError|KeyError): (.+)$/m)
      throw Error(reason?.[1]||'Blender could not read the selection.\n'+log)
    }
    return JSON.parse(fs.readFileSync(dump,'utf8'))
  }finally{fs.rmSync(temp,{recursive:true,force:true})}
}

function main(){
  const {values:args,positionals:[input,...names]}=parseArgs({allowPositionals:true,
    options:{out:{type:'string'},blender:{type:'string'},'dry-run':{type:'boolean'},
      replace:{type:'boolean'},check:{type:'boolean'},help:{type:'boolean'}}})
  const dir=path.resolve(args.out||folder)
  if(args.help){
    console.log('node tools/blender-props.cjs [--dry-run | --replace] [--out DIR] FILE.blend [object ...]\n'+
                'node tools/blender-props.cjs --check [--out DIR]')
    return
  }
  const {palette,limits}=require('./prop-kit.cjs')
  if(args.check){
    if(input||args.replace||args['dry-run'])throw Error('Use --check with only an optional --out directory')
    const files=fs.existsSync(dir)?fs.readdirSync(dir).filter(f=>f.endsWith('.json')):[]
    for(const file of files)load(file.slice(0,-5),palette,dir)
    console.log('Verified '+files.length+' local Blender overrides')
    return
  }
  if(!input||path.extname(input).toLowerCase()!=='.blend'||!fs.statSync(input).isFile())
    throw Error('Pass the edited .blend and optionally one or more prop names. See --help.')
  if(args.replace&&args['dry-run'])throw Error('Choose --dry-run or --replace')
  for(const name of names)if(!Object.hasOwn(limits,propName(name)))throw Error('Unknown prop '+name)
  const objects=extract(input,names,args.blender)
  // Validate the complete selection and check conflicts before any writes.
  const pending=[]
  for(const data of objects){
    const name=propName(data.name),faces=validate(name,data,palette)
    const file=path.join(dir,name+'.json'),text=JSON.stringify(data)+'\n'
    const exists=fs.existsSync(file),same=exists&&fs.readFileSync(file,'utf8')===text
    console.log(name+'  '+faces.length+'/'+limits[name]+' triangles  '+(same?'unchanged':exists?'edited':'new'))
    if(!same)pending.push({name,file,text,exists})
  }
  if(args['dry-run']||!pending.length)return
  const conflicts=pending.filter(p=>p.exists).map(p=>p.name)
  if(conflicts.length&&!args.replace)
    throw Error('Existing edits for '+conflicts.join(', ')+'. Use --replace to keep backups and install the new edits.')
  fs.mkdirSync(dir,{recursive:true})
  const staging=fs.mkdtempSync(path.join(dir,'.import-'))
  try{
    for(const p of pending){
      p.temp=path.join(staging,p.name+'.json')
      fs.writeFileSync(p.temp,p.text,{flag:'wx'})
    }
    if(conflicts.length){
      const backup=fs.mkdtempSync(path.join(dir,'backup-'))
      for(const {name,file,exists} of pending)if(exists)
        fs.copyFileSync(file,path.join(backup,name+'.json'),fs.constants.COPYFILE_EXCL)
      console.log('Backups saved in '+backup)
    }
    for(const {file,temp,exists} of pending){
      if(exists)fs.renameSync(temp,file)
      else fs.linkSync(temp,file)
    }
    console.log('Installed '+pending.length+' overrides in '+dir)
  }finally{fs.rmSync(staging,{recursive:true,force:true})}
}
module.exports={load,validate}
if(require.main===module){
  try{main()}
  catch(error){console.error(error.message);process.exitCode=1}
}
