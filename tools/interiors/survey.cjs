// Generate a roll for tests/interior-survey.hpp without re-running the bake.
// The SHA check prevents a stale mesh from being paired with a newer plan.
'use strict'
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const {data}=require('../../design/maps/interiors.js')
const [action,build,folder,...args]=process.argv.slice(2)
const exteriors=args.includes('--sealed'),architecture=args.includes('--skyline')
const filter=args.filter(v=>!['--sealed','--skyline'].includes(v))
// These wider views turn from a surveyed shop camera towards the roofline.
// Yaw in degrees. Keep the entrance shots in their own roll.
const roofs={'K-031':52.5,'K-033':-172.5,'K-041':-75,'K-093':-172.5,'K-097':75,
  'K-101':150,'K-112':-112.5,'K-114':-60,'K-120':-37.5,'K-E07':150,'K-E33':97.5}
const unmatched=new Set(filter)
if(!['plan','verify'].includes(action)||!build||!folder)
  throw Error('Usage: node tools/interiors/survey.cjs plan|verify BUILD ROLL [--sealed|--skyline] [ID ...]')
const sha=file=>createHash('sha256').update(fs.readFileSync(file)).digest('hex')
const out=file=>path.join(folder,file)
const index={width:960,height:540,meshes:{},rooms:[],sealed:[],fronts:[]}
const unfocused=[]
// Old indices have no thresholds on sealed addresses. Reproject the road
// survey onto the measured wall, as the original closed frontage did.
function frontDoors(key){
  const {b}=require('../districts/compact.cjs').compact(key)
  const {local,world}=require('../../design/maps/structures.cjs')
  return new Map(b.plan.houses.filter(h=>!h.camera).map((h,i)=>{
    const [x,y]=b.access.fronts[i][0],p=local(h,{x,y})
    const south=Math.abs(Math.abs(p.y)-h.h/2)<.03
    const clamp=(v,w)=>Math.max(1.63-w/2,Math.min(w/2-1.63,v))
    const u=south?0:Math.sign(p.x),v=south?Math.sign(p.y):0
    const at=world(h,u?u*h.w/2:clamp(p.x,h.w),v?v*h.h/2:clamp(p.y,h.h))
    const n=world(h,u,v)
    return [h.id,[at.x,at.y,n.x-h.x,n.y-h.y]]
  }))
}
fs.mkdirSync(folder,{recursive:true})
for(const key of ['K','S']){
  const map=JSON.parse(fs.readFileSync(path.join(build,'districts',key+'.json')))
  const mesh=path.join(build,'assets',key==='K'?'kestrel.bin.gz':'silt.bin.gz')
  assert.equal(sha(mesh),map.sha256,'Staged mesh and '+key+'.json disagree')
  index.meshes[key]=map.sha256
  const views=new Map(map.views.map(([,,,tag,name])=>[JSON.parse(tag),JSON.parse(name)]))
  const survey=[],shots=new Map()
  const doors=exteriors&&frontDoors(key)
  for(const p of map.plots){
    const sealed=p.access==='sealed'
    if(sealed&&!exteriors)continue
    const id=p.pin||p.id
    if(architecture&&!(id in roofs))continue
    if(filter.length&&!filter.includes(key)&&!filter.includes(id)&&!filter.includes(p.id))continue
    for(const code of [key,id,p.id])unmatched.delete(code)
    const door=sealed?doors.get(id):p.doors[0]
    assert.ok(door,id+' has no threshold')
    const [x,z,nx,nz]=door
    const length=Math.hypot(nx,nz)
    const depth=2*((x-p.x)*nx+(z-p.z)*nz)/length
    const [w,d]=Math.abs(p.w-depth)<Math.abs(p.d-depth)?[p.d,p.w]:[p.w,p.d]
    assert.ok(Math.abs(depth-d)<.02,id+' has an off-plan front door')
    // Plan east/south to native x/z. Directions rotate, positions also translate.
    const frame=[p.z-275,500-p.x,-nz/length,nx/length,w,d,z-275,500-x]
    function pose(look){
      if(!look)return []
      assert.ok(look.length===5&&look.every(Number.isFinite),id+' needs x, z, aim x, aim z and pitch')
      return ['@',...look]
    }
    if(sealed){
      const frontage={id,key,tag:id+'-sealed',shots:[]}
      index.sealed.push(frontage)
      shots.set(frontage.tag,frontage)
      survey.push([id,-1,...frame].join('\t')+'\n')
      continue
    }
    if(p.streetLook||architecture){
      let look=p.streetLook
      if(architecture){
        const [x,z]=look,yaw=roofs[id]*Math.PI/180
        look=[x,z,x+30*Math.sin(yaw),z-30*Math.cos(yaw),id==='K-031'?.279:.326]
      }
      const front={id,key,tag:id+'-front',look,shots:[]}
      index.fronts.push(front)
      shots.set(front.tag,front)
      survey.push([id,-2,...frame,...pose(front.look)].join('\t')+'\n')
      if(architecture)continue
    }
    // Previously open foyers had floors=0 in the index. The threshold and
    // access flag identify their playable floor in a pre-change build.
    const count=p.floors||1
    assert.ok(count===1||count===2,id+' needs an additional camera pair')
    for(let floor=0;floor<count;floor++){
      const tag=floor?id+'-upper':id+'-inside'
      const room={id,plot:p.id,key,tag,level:floor?data[id][floor].level:'G',
        name:views.get(id+'-street')||p.use||p.kind,
        purpose:floor?views.get(tag):p.use||views.get(tag)||p.kind,
        form:p.form||p.kind,role:p.role,access:p.access,doors:p.doors.length,cells:p.cells||[],shots:[]}
      index.rooms.push(room)
      room.targets=p.targets||[]
      assert.equal(room.targets.length,room.cells.length,id+' needs one fixture per street room')
      const cells=room.cells.flatMap((c,i)=>[...c,...room.targets[i]])
      if(p.look&&!floor)room.look=p.look
      survey.push([id,floor,...frame,...pose(room.look),...cells].join('\t')+'\n')
      shots.set(tag,room)
      shots.set(id+(floor?'-upperback':'-reverse'),room)
      for(let c=2;c<room.cells.length;c++)shots.set(id+'-room-'+(c+1),room)
    }
  }
  const plans=out(key+'-floors.tsv')
  if(action==='plan'){
    fs.writeFileSync(out(key+'-mesh.sha256'),map.sha256+'\n')
    fs.writeFileSync(plans,survey.join(''))
  }
  else{
    assert.equal(fs.readFileSync(out(key+'-mesh.sha256'),'utf8').trim(),map.sha256,'Mesh changed since plan')
    assert.equal(fs.readFileSync(plans,'utf8'),survey.join(''),'Stale camera plan')
    const cameras=fs.readFileSync(out(key+'-cameras.tsv'),'utf8').split('\n').filter(Boolean)
    for(const line of cameras){
      const [tag,...values]=line.split('\t')
      const [x,z,yaw,pitch,eye]=values.map(Number),room=shots.get(tag)
      assert.ok(room,'Unexpected or duplicate camera '+tag)
      assert.ok([x,z,yaw,pitch,eye].every(Number.isFinite),'Bad camera '+tag)
      const file=tag+'.png',image=fs.readFileSync(out(file))
      assert.equal(image.toString('ascii',1,4),'PNG')
      assert.equal(image.readUInt32BE(16),index.width)
      assert.equal(image.readUInt32BE(20),index.height)
      assert.equal(image.toString('ascii',image.length-8,image.length-4),'IEND')
      if(room.look&&tag===room.tag){
        const [px,pz,tx,tz,tilt]=room.look
        assert.ok(Math.hypot(px-x,pz-z)<.001&&Math.abs(tilt-pitch)<.001&&
          Math.cos(yaw-Math.atan2(tx-px,pz-tz))>.9999,tag+' missed the chosen shot')
      }
      if(room.cells?.length){
        const chamber=Math.min(room.shots.length,room.cells.length-1)
        const [a,b,width,depth]=room.cells[chamber]
        const [,,u,v]=map.plots.find(p=>p.id===room.plot).doors[0]
        assert.ok(Math.abs((x-a)*v-(z-b)*u)<depth/2,tag+' misses its cell')
        assert.ok(Math.abs((x-a)*u+(z-b)*v)<width/2,tag+' misses its cell')
        const [tx,tz]=room.targets[chamber]
        const facing=((tx-x)*Math.sin(yaw)-(tz-z)*Math.cos(yaw))/Math.hypot(tx-x,tz-z)
        if(room.shots.length===chamber&&!(facing>.7))unfocused.push(tag)
      }
      room.shots.push({tag,file,x,z,yaw,pitch,eye})
      shots.delete(tag)
    }
    assert.equal(shots.size,0,'Missing shots '+[...shots.keys()].join(' '))
  }
}
assert.ok(index.rooms.length||index.sealed.length||index.fronts.length,'No addresses matched')
assert.equal(unmatched.size,0,'Unknown IDs '+[...unmatched].join(', '))
if(action==='verify'){
  for(const room of index.rooms){
    const [a,b]=room.shots
    assert.equal(a.tag,room.tag)
    assert.ok(Math.hypot(a.x-b.x,a.z-b.z)>2,room.id+' cameras too close')
  }
  fs.writeFileSync(out('index.json'),JSON.stringify(index,null,2)+'\n')
  if(unfocused.length)console.warn('Check primary fixture framing:',unfocused.join(', '))
}
console.log(action,new Set((architecture?index.fronts:index.rooms).map(r=>r.id)).size,'plots,',index.rooms.length,'floors,',
  index.rooms.reduce((n,r)=>n+Math.max(2,r.cells.length),0),'interior views,',
  index.sealed.length,'sealed exteriors,',index.fronts.length,'street views')
