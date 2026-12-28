// The linework and player-height photographs share the playable survey.
// Without a compiled district this still produces the route and factory plan.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const assert=require('node:assert/strict')
const root=path.resolve(__dirname,'../..')
const build=path.resolve(process.argv.slice(2).find(s=>!s.startsWith('--'))||'build/blackpine')
const source=path.join(root,'design/maps/blackpine')
const plan=require(path.join(source,'works.json'))
const read=p=>fs.readFileSync(path.join(source,p),'utf8')
const file=path.join(build,'districts/P.json')
const game=fs.existsSync(file)?JSON.parse(fs.readFileSync(file,'utf8')):null
const encode=s=>JSON.stringify(s).replace(/</g,'\\u003c')
const font=f=>'data:font/ttf;base64,'+fs.readFileSync(path.join(root,'assets/fonts/'+f+'.ttf')).toString('base64')
const gallery=process.argv.includes('--guide')
const reuse=process.argv.includes('--reuse')
const frames=require(path.join(source,'frames.cjs'))
const floors=read('floors.txt').trim().split('\n').map(line=>{
  const [id,...numbers]=line.split(' ')
  const [x,z,ax,az,pitch,deck]=numbers.map(Number)
  return [id,x,z,ax,az,pitch,2,0,1749,deck,0]
})
const rooms=[],photos={}
const hallViews=['saw','cases','charge','slab','press','stator','weld','lift','dock','rack','refit','glass','range','baths','drill']
const {space,lot}=require('./floor-space.cjs')
if(game) {
  assert.equal(game.key,'P')
  Object.assign(plan,{perimeter:game.perimeter,compounds:game.compounds,arrivals:game.spawns,exits:game.exits})
  const ids=new Set()
  for(const [i,[zone,name,x,z,w,d,,turn=0]] of game.works.halls.entries()){
    const {sector,eave,plant,doors}=game.works.layouts[i]
    const photo=hallViews[i],frame=frames.find(row=>row[0]===photo)
    assert.equal(sector,zone)
    assert.equal(frame[1],zone)
    const {local,inside,vector,theta,camera:project}=space(x,z,w,d,turn*Math.PI/180)
    const stock=[]
    for(const [n,[px,pz,,title,sx,sz]] of game.stock.entries())
      if(inside([px,pz]))stock.push([title,local([px,pz]),local([sx,sz])])
    assert(stock.length>=2,name)
    const camera=project(frame[5])
    assert(camera[0]>0&&camera[0]<w&&camera[1]>0&&camera[1]<d,name)
    rooms.push({zone,id:'hall-'+photo,photo,title:name,size:[w,d],eave,stock,camera,
      theta,at:[x,z],
      doors:doors.map(([u,v,gap,nx,nz])=>[...local([u,v]),gap,...vector(nx,nz).map(Math.round)]),
      kit:plant.map(([u,v,w,d,a])=>[...local([u,v]),w,d,a+theta])})
  }
  assert.equal(rooms.flatMap(r=>r.stock).length,45)
  for(const {address,plan:shape,floors:levels} of game.lots){
    const fSpace=lot(shape)
    for(const [n,f] of levels.entries()){
      const {title,kit,size,models,leaves,stair,edges,walls,cells,equipment}=f
      const id=address.toLowerCase()+'-'+n
      const row=floors.find(line=>line[0]===id)
      assert(row&&!ids.has(id),id)
      ids.add(id)
      const camera=fSpace.camera(row.slice(1))
      assert(camera[0]>0&&camera[0]<size[0]&&camera[1]>0&&camera[1]<size[1],id)
      assert.equal(kit.length,models.length)
      const stock=f.stock.map(([i,[px,pz],access])=>{
        const [wx,wz,,label]=fSpace.local(game.stock[i])
        assert(Math.hypot(px-wx,pz-wz)<.025,id)
        return [label,[px,pz],access]
      })
      rooms.push({zone:address[0],address,floor:n,id,photo:id,title,size,at:[fSpace.x,fSpace.z],theta:fSpace.theta,
        camera,kit,models,leaves,stair,circulation:f.circulation,stories:levels.length,edges,walls,cells,equipment,stock})
    }
  }
  assert.equal(ids.size,floors.length)
  rooms.sort((a,b)=>a.zone.localeCompare(b.zone)||Number(!a.doors)-Number(!b.doors)||a.id.localeCompare(b.id))
}
function capture(dir,shots,mode,quality){
  const destination=path.join(build,dir)
  fs.mkdirSync(destination,{recursive:true})
  const list=path.join(build,dir+'-views.txt')
  const spec=shots.map(line=>line.join(' ')).join('\n')+'\n'
  if(reuse){
    assert.equal(fs.readFileSync(list,'utf8').trim(),spec.trim(),'Camera changes require fresh captures')
  }else{
    fs.writeFileSync(list,spec)
    execFileSync(path.join(build,'district-survey'),[
      path.join(build,'assets')+path.sep,destination+path.sep,'--survey',mode,list
    ],{cwd:build,stdio:'inherit'})
  }
  for(const [name] of shots){
    const src=path.join(destination,name+'.png')
    const cache=path.join(destination,name+'-'+quality+'.webp')
    if(!reuse||!fs.existsSync(cache)||(fs.existsSync(src)&&fs.statSync(cache).mtimeMs<fs.statSync(src).mtimeMs))
      execFileSync('cwebp',['-quiet','-noalpha','-sharp_yuv','-q',String(quality),src,'-o',cache])
    const webp=fs.readFileSync(cache)
    photos[dir+'/'+name]='data:image/webp;base64,'+webp.toString('base64')
  }
}
fs.mkdirSync(build,{recursive:true})
if(gallery){
  assert(game,'Build district-survey and the Blackpine district first')
  capture('stops',frames.map(([id,,,,,pose])=>[id,...pose]),'blackpine',88)
  capture('interiors',floors,'blackpine-rooms',83)
}
const lots=game?game.lots.map(l=>[l.address,l.plan,l.floors.map(f=>f.title)]):[]
const content=read('plan.html')
  .replace('@INTER@',font('Inter-SemiBold')).replace('@MONO@',font('OverpassMono-Bold'))
  .replace('@SURVEY_STYLE@',()=>read('survey.css'))
  .replace('@PLAN@',()=>encode(plan))
  .replace('@LOTS@',()=>encode(lots))
  .replace('@INSIDE@',()=>encode({rooms,frames:gallery?frames:[],photos}))
  .replace('@SCRIPT@',()=>read('plan.js')+'\n'+read('../../../docs/atlas/circulation.js')+'\n'+read('survey.js'))
fs.writeFileSync(path.join(build,'Blackpine.html'),content)
console.log('Blackpine Works',plan.halls.length,'halls,',lots.length,'addresses,',rooms.length,'plans,',Object.keys(photos).length,'views')
