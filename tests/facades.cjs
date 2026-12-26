// Assertions run on the shipped reliefs and packed district geometry.
'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs'),zlib=require('node:zlib')
const read=file=>zlib.gunzipSync(fs.readFileSync(file))
const ink=require('../tools/wall-ink.cjs')
const {finish,relief}=require('../tools/facades.cjs')
const blocks=JSON.parse(read('art/models/native/frontages.json.gz'))
const atlas=read('assets/walls.bin.gz')
assert.equal(ink.layers,8)
assert.equal(atlas.length,ink.layers*3*ink.size**2)
assert(atlas.equals(ink.bake()),'stale ink plates, run node tools/wall-ink.cjs')
const unique=new Set()
for(let k=0;k<ink.layers;k++) {
  const stride=ink.size**2*3,plane=atlas.subarray(stride*k,stride*(k+1))
  unique.add(require('node:crypto').createHash('sha256').update(plane).digest('hex'))
  for(let c=0;c<3;c++) {
    const values=new Set()
    for(let i=c;i<stride;i+=3) values.add(plane[i])
    assert(values.size>1,'empty ink channel '+c+' in '+k)
  }
}
assert.equal(unique.size,ink.layers)

// A spot of wear must agree across all channels. Test against a neutral
// substrate so the rest of the print can't hide a broken bake.
const finishPlate=require('../tools/surface-finish.cjs')
const blank=()=>Buffer.alloc(ink.size**2*3,128)
const sample=(mode,seed=7857)=>{
  const plate=blank()
  finishPlate.finish(plate,mode,seed)
  return plate
}
const road=sample('aggregate'),steel=sample('steel')
assert(road.equals(sample('aggregate')))
assert(!road.equals(sample('aggregate',7858)))
let wet=0,dry=0,oxide=0,bevel=0
for(let i=0;i<road.length;i+=3){
  if(road[i]<100 && road[i+2]>150)wet++
  if(road[i]>151 && road[i+2]<128)dry++
  if(steel[i]<100 && steel[i+1]>180 && steel[i+2]<40)oxide++
  if(steel[i]>140 && steel[i+2]>180)bevel++
}
assert(wet>1000 && dry>1000,'missing dark wet pockets or dry raised chips')
assert(oxide>1000 && bevel>1000,'missing matte oxide or bright bevel')
for(const plate of [road,steel,sample('soil'),sample('bark')]){
  for(const step of [1,ink.size]){
    let boundary=0,inside=0
    for(let p=0;p<ink.size**2;p++){
      const edge=Math.floor(p/step)%ink.size===0
      const d=Math.abs(plate[3*p]-plate[3*(p+(edge?ink.size-1:-1)*step)])
      if(edge)boundary+=d
      else inside+=d
    }
    assert(boundary*(ink.size-1)<inside*2,'visible join in the repeat')
  }
}
assert.throws(()=>finishPlate.apply('blackpine',blank()),/damaged atlas/)
assert.equal(finishPlate.modes.walls[5],undefined) // glass
assert.equal(finishPlate.modes.highcross[52],undefined) // tactile indicators
assert.equal(finishPlate.modes.blackpine[23],undefined) // wired glass

for(const [key,m] of Object.entries(blocks)) {
  let count=0
  relief((a,b,c,color,n,lit)=>{
    assert([...a,...b,...c,...color,lit].every(Number.isFinite))
    assert(Math.abs(Math.hypot(...n)-1)<1.e-6)
    count++
  },key,0,0,0)
  assert(count>0 && count<=800 && count===m.t.length,key+' contains degenerate or excessive geometry')
  if(!key.startsWith('slab-') && key!=='signal-mast') continue
  // The base has to occupy real space along both horizontal axes.
  // The older crossed strips passed a bounding-box-only test.
  const feet=m.v.filter(v=>v[1]<.05)
  const width=k=>Math.max(...feet.map(v=>v[k]))-Math.min(...feet.map(v=>v[k]))
  assert(feet.length>=12 && width(0)>1.7 && width(2)>.9,key+' lacks bearing surfaces')
  if(key==='signal-mast') {
    for(const [x,,z] of feet) assert(Math.abs(x)*.24<.5 && Math.abs(z)*2.44<4.5)
  } else assert(Math.max(...m.v.map(v=>v[1]))<5)
}
const kestrel=require('../tools/world.cjs')
for(const [id,area] of [['kestrel',kestrel],['silt',kestrel.createSilt()]]) {
  for(const room of area.rooms) {
    const [outside,inside]=finish(room)
    assert([outside,inside].every(m=>m>=54 && m<=59))
  }
  for(const {x,z,w,h,d,room} of area.doors) {
    const row=area.walls.filter(b=>b.z===z && b.d>=.4)
    assert(w===3.2 && d===.26 && h===2.9)
    assert(row.some(b=>b.y===h && b.x===x && b.w===w),room+' missing lintel')
    for(const side of [-1,1])
      assert(row.some(b=>!b.y && b.w>=w/2 && Math.abs(b.x-x-side*(w+b.w)/2)<1.e-5),room+' missing pocket')
  }
  const data=read('assets/'+id+'.bin.gz'),cells=data.readFloatLE(),n=data.readFloatLE(4)
  assert(n%3===0 && n<1200000 && cells<400)
  assert.equal(data.length,8+24*cells+16*n+512*512*4)
  const used=Array(6).fill(0)
  const start=8+24*cells
  for(let i=start;i<start+16*n;i+=48) {
    const material=data[i+12]
    if(material>=54 && material<=59) used[material-54]++
    const diff=(byte,axis)=>data.readInt16LE(i+byte+axis)-data.readInt16LE(i+axis)
    const x=diff(16,0),y=diff(16,2),z=diff(16,4)
    const u=diff(32,0),v=diff(32,2),w=diff(32,4)
    assert(x*v!==y*u||y*w!==z*v||z*u!==x*w,id+' collapsed packed triangle '+(i-start)/48)
  }
  assert(used.every(n=>n>0),id+' has missing finishes')
  console.log(id,n/3,'triangles /',cells,'ranges / inked triangles',used.join(' '))
}
