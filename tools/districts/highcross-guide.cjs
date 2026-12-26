// Offline review copy. Both the linework and the image positions come from
// the playable build. No browser server, scene files or network dependencies.
'use strict'
const fs=require('node:fs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const {gunzipSync,deflateSync,crc32}=require('node:zlib')
const assert=require('node:assert/strict')
const district=process.argv.includes('--blackpine')?'blackpine':'highcross'
const source=path.resolve(__dirname,'../../design/maps',district)
const fonts=path.resolve(__dirname,'../../assets/fonts')
const build=path.resolve(process.argv[2]||'build/'+district)
const folder=path.join(build,'review')
const files=path.join(build,'districts')
const stills=path.join(folder,'stills')
const read=file=>fs.readFileSync(file,'utf8')
const design=name=>read(path.join(source,name))
const frames=require(path.join(source,'frames.cjs'))
const {join}=path
if(process.argv.includes('--tour')){
  // The free walk keeps live light and weather. Skip the second exposure
  // when two plates use the same view in different lighting.
  const f=x=>x.toFixed(6)+'f'
  const used=new Set(),lines=[]
  for(const [id,,address,title,,[x,z,u,v,p,,,,height]] of frames){
    const camera=[x,z,u,v,p,height].join(',')
    if(used.has(camera))continue
    used.add(camera)
    const name=JSON.stringify(title.replaceAll('’',"'"))
    const tag=JSON.stringify(address.split('.')[0]+' / '+String(lines.length+1).padStart(2,'0'))
    assert(/^[a-z0-9-]+$/.test(id)&&Number.isFinite(height)&&height>=0,id)
    lines.push('{{'+f(x)+','+f(z)+'},'+f(Math.atan2(u-x,z-v))+','+f(p)+','+tag+','+name+','+f(height)+'},')
  }
  fs.mkdirSync(files,{recursive:true})
  fs.writeFileSync(join(files,district+'-tour.inc'),lines.join('\n')+'\n')
  return
}
const routeFile=join(files,'H-survey.json')
const run=(name,args)=>execFileSync(join(build,name),args,{cwd:build,stdio:'inherit'})
fs.mkdirSync(stills,{recursive:true})
run('highcross-tests',[routeFile])
function render(set,name,lines){
  const cameras=join(folder,name+'.txt')
  const shots=lines.map(cam=>cam.join(' ')).join('\n')+'\n'
  if(process.argv.includes('--reuse')){
    assert.equal(read(cameras),shots,'Camera list changed. Rebuild without --reuse.')
    return
  }
  fs.writeFileSync(cameras,shots)
  run('district-survey',[join(build,'assets')+path.sep,stills+path.sep,'--survey',set,cameras])
}
const data=JSON.parse(read(join(files,'H.json')))
const {routes,doors:sills}=JSON.parse(read(routeFile))
assert.equal(routes.length,2*data.spawns.length)
assert.equal(data.key,'H')
assert.equal(data.lots.length,105)
assert.equal(data.lots.flatMap(l=>l.floors).length,169)
const usedSills=new Set()
const lots=data.lots.map(({address,name,doors,plan,floors,room})=>{
  const [[x,z],[e,n],[r,b]]=plan
  // The floor book is in metres from the NW corner. Don't silently
  // misregister a rotated plan if a parcel changes in the Studio.
  assert(Math.abs(n-z)<.01 && Math.abs(e-r)<.01 && r>x && b>z,address)
  for(const f of floors){
    assert.equal(f.kit.length,f.models.length)
    assert(Math.abs(f.size[0]-r+x)<.01 && Math.abs(f.size[1]-b+z)<.01)
    for(const [i,[u,v]] of f.stock){
      const [wx,wz]=data.stock[i]
      assert(Math.hypot(x+u-wx,z+v-wz)<.02,address+' · '+i)
    }
  }
  const access=doors.map(([x,z,width])=>{
    const row=sills.find(([a,b])=>Math.hypot(x-a,z-b)<.01)
    assert(row && !usedSills.has(row) && Math.abs(width-row[2])<.003,address)
    usedSills.add(row)
    return row[3]
  })
  return {address,name,doors,access,x,z,w:r-x,d:b-z,floors,room}
}).sort((a,b)=>a.address.localeCompare(b.address))
assert.equal(usedSills.size,sills.length)
const unique=new Set()
for(const [id,,key,,,[x,z]] of frames){
  assert(/^[a-z0-9-]+$/.test(id) && !unique.has(id))
  unique.add(id)
  const [address,level]=key.split('.')
  const b=lots.find(l=>l.address===address)
  assert(b,id)
  if(level!=null){
    assert(b.floors[level] && x>=b.x && x<=b.x+b.w && z>=b.z && z<=b.z+b.d,id)
  }
}

// Give each floor one reproducible view from a supported standing point.
// Plan, full-size image and next/previous controls use the same address.
const rooms=design('floors.txt').trim().split(/\r?\n/).map(line=>{
  const [id,...numbers]=line.trim().split(/\s+/)
  const values=numbers.map(Number)
  assert(/^[A-F]\d\d-\d$/.test(id)&&!unique.has(id)&&values.length===6&&values.every(Number.isFinite),line)
  unique.add(id)
  const [key,n]=id.split('-')
  const b=lots.find(l=>l.address===key)
  const floor=b?.floors[n]
  const [x,z,u,v,pitch,deck]=values
  assert(floor&&x>b.x&&x<b.x+b.w&&z>b.z&&z<b.z+b.d&&Math.hypot(x-u,z-v)>1,id)
  assert(+n===0?deck===0:deck>0,id)
  floor.camera=[x-b.x,z-b.z,u-b.x,v-b.z]
  return [id,x,z,u,v,pitch,2,0,1686,deck,0]
})
for(const lot of lots)for(const floor of lot.floors)assert(floor.camera,lot.address+' / '+floor.title)
render('highcross','cameras',frames.map(([id,,,,,cam])=>[id,...cam]))
render('highcross-rooms','interior-cameras',rooms)

// Indexed PNG, same survey samples and north as the in-game raid map.
// Only the inks change for the dark print, leaving vermilion for the key.
function chart(){
  const raw=gunzipSync(fs.readFileSync(join(files,'highcross-map.bin.gz')))
  const width=1152,height=1664
  assert.equal(raw.length,768+width*height)
  const inks=['14212e','1c283f','153650','345d53','e2e9fc','4d5e7b','8291a8','526382','303c57','90baff']
  const word=n=>{const b=Buffer.alloc(4);b.writeUInt32BE(n);return b}
  const chunk=(name,bytes=[])=>{
    const b=Buffer.concat([Buffer.from(name),Buffer.from(bytes)])
    return Buffer.concat([word(bytes.length),b,word(crc32(b))])
  }
  for(let k=0;k<inks.length;k++)for(let v=0;v<16;v++){
    for(let ch=0;ch<3;ch++){
      const value=parseInt(inks[k].slice(2*ch,2*ch+2),16)
      raw[(k*16+v)*3+ch]=Math.round(10+(value-10)*v/15)
    }
  }
  const body=Buffer.alloc((width+1)*height)
  for(let y=0;y<height;y++)raw.copy(body,y*(width+1)+1,768+y*width,768+(y+1)*width)
  const png=Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
    chunk('IHDR',[...word(width),...word(height),8,3,0,0,0]),
    chunk('PLTE',raw.subarray(0,768)),chunk('IDAT',deflateSync(body)),chunk('IEND')])
  return 'data:image/png;base64,'+png.toString('base64')
}

function plate(id,quality){
  const png=join(stills,id+'.png'),out=join(stills,id+'.webp')
  if(!fs.existsSync(out)||fs.statSync(out).mtimeMs<fs.statSync(png).mtimeMs)
    execFileSync('cwebp',['-quiet','-noalpha','-sharp_yuv','-q',quality,png,'-o',out])
  return 'data:image/webp;base64,'+fs.readFileSync(out).toString('base64')
}
const survey={
  lots,stock:data.stock.map(row=>row[3]),routes,exits:data.exits,spawns:data.spawns,frames,
  sheet:chart(),photos:Object.fromEntries([...unique].map(id=>[id,plate(id,/^[A-F]/.test(id)?'88':'91')]))
}
const encode=(_,x)=>typeof x==='number'?Math.round(1000*x)/1000:x
const font=name=>'data:font/ttf;base64,'+fs.readFileSync(join(fonts,name+'.ttf')).toString('base64')
const parts={
  LICENSE:read(join(fonts,'OFL.txt')),CSS:design('print.css')
    .replace('@INTER@',font('Inter-SemiBold')).replace('@MONO@',font('OverpassMono-Bold')),
  SCRIPT:design('guide.js'),
  SURVEY:JSON.stringify(survey,encode).replace(/</g,'\\u003c')
}
const html=design('index.html').replace(/@([A-Z]+)@/g,(_,k)=>parts[k])
const result=join(build,'Highcross.html')
fs.writeFileSync(result,html)
console.log(result,frames.length+' plates,',rooms.length+' interiors,',lots.length+' plans,',routes.length+' walks')
