// Direct game readbacks for the web gallery, README and linked documentation.
// The atlas has its own camera and replay manifests. The sheets here only
// resize and tile complete, ungraded frames from those or the UI studies.
'use strict'
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const {execFileSync}=require('node:child_process')
const {root,out,revision,verifyRoll}=require('./screen-capture.cjs')
const still=require('./still-image.cjs')
const capture=path.join(root,'captures'),gallery=path.join(root,'docs/media/stills')
const words=s=>s.split(' ')
const seq=(n,fn)=>Array.from({length:n},(_,i)=>fn(i))
const districts=['switchyard','breakwater','meridian']
const visitors=words('caller bell hart kiln listener moth negative porter toll')
const singles={},sheets={}
// Stock IDs change when a district is rebaked. Use the verified native
// camera labels (including their current stock numbers).
function example(prefix){
  const matches=require('../../design/maps/archive/photographs.json').filter(p=>p.tag.startsWith(prefix))
  assert.equal(matches.length,1,prefix)
  return 'dusk/'+matches[0].tag
}
function take(group,ids,dir=''){
  for(const id of words(ids))singles[dir+id]=group+'/'+id
}
take('menus','base relay-log settings archive coming-soon operator-motion traders loadout bench bench-preview briefing breakwater-briefing meridian-briefing')
for(const district of districts)take('maps',district+'-plan '+district+'-map','ui/')
take('raid','raid extracts night torch flare choir undertide hollow rival-lights')
take('cast','horror-guide roster voice-wheel')
take('bags','packed-bag nested-bag','ui/')
take('supply','first-raid spare-packs ammo-bag ammo-bandages ammo-copies ammo-drag ammo-exchange ammo-hud ammo-loot ammo-reserve ammo-split ammo-stash ammo-trader','ui/')
take('stow','trader-selection fitted-stash fitted-bag fitted-exchange fitted-raid','ui/')
take('field','armour-health armour-hud armour-kit armour-stash','ui/')
take('health','wounds triage killed extracted post-raid','ui/')
take('recordings','recording-rasp recording-venin recording-halo recording-canker','audio/')
for(const suffix of words('clear dazzle flight inside-smoke lure-pad pack slick smoke splash tangle warning'))
  take('encounters','encounter-'+suffix,'encounters/')
for(const district of districts)for(const subject of words('route cabinet circuit call charging leaving'))
  take('field',district+'-'+subject,'routes/')
for(let j=0;j<4;++j){
  singles['hollows/live'+j]='raid/live'+j
  singles['hollows/dead'+j]='falls/fall-'+(2*j+1)+'-3'
}
Object.assign(singles,{
  'guide-operator':'cast/guide-6','ui/venin':'cast/guide-1',health:'field/armour-health',
  aftermath:'falls/fall-0-3','hollows/pack':'encounters/encounter-pack',
  'ui/lift-active':'fixtures/switchyard-lift-on','ui/stair-turn':'fixtures/meridian-stair-turn',
  'ui/freight':example('B-freight'),'ui/rack':example('Y-rack'),
  'clean-television':'dusk/Y-screen','night-television':'night/Y-screen',
  'raid/raid-television':'dusk/M-screen','raid/raid-parts-rack':example('B-rack'),
  'raid/raid-ferry':'dusk/B-front6','raid/raid-chapel':'dusk/M-inside4',
  'raid/weighbridge':'dusk/Y-works','districts/weighbridge':'night/Y-works',
  factory:'dusk/Y-front3',chapel:'dusk/M-front4',forest:'dusk/M-front6'
})
// Each of these is a verified live sighting, indexed by territory in the atlas.
const patrols=words('YN001 YN002 YN003 BN001 BN002 BN003 MN001 MN002 MN003')
for(const id of patrols)singles['squads/'+id]='moving/'+id+'-1'
function sheet(id,cols,frames,width=640){
  assert.equal(frames.length%cols,0,id)
  sheets[id]={cols,frames,width}
}
const each=fn=>[...'YBM'].flatMap(fn)
sheet('First-Steps',3,seq(3,k=>seq(6,i=>'starts/start-'+k+'-'+i)).flat())
sheet('Thresholds',4,each(k=>seq(4,i=>'dusk/'+k+'-exit'+i)))
sheet('gates',3,districts.flatMap(d=>seq(3,i=>'fixtures/'+d+'-gate-'+i)))
// Seven main buildings per district, then the fitted shops with their own pins.
const extraRooms={Y:[4],B:[8,10],M:[]}
sheet('districts',4,each(k=>{
  const inside=seq(7,i=>'inside'+i).concat(extraRooms[k].map(i=>'room'+i))
  return inside.flatMap((tag,i)=>['dusk/'+k+'-front'+i,'dusk/'+k+'-'+tag])
}),512)
const fields=[
  'Y-track Y-front0 Y-front1 Y-inside1 Y-front2 Y-inside2 Y-front3 Y-inside3 Y-front4 Y-inside4 Y-front5 Y-screen',
  'B-front2 B-inside2 B-quay B-front0 B-inside0 B-cold B-front3 B-inside3 B-front5 B-inside5 B-front6 B-pier',
  'M-reverse M-arcade M-nightbus M-front1 M-inside1 M-front2 M-inside2 M-front4 M-inside4 M-front5 M-inside5 M-front6',
  'Y-cross1 Y-gate0 Y-power0 Y-phone1 B-cross2 B-gate1 B-lift B-phone2 M-cross0 M-lift M-power0 M-gate1',
  'Y-track Y-front0 Y-cross1 Y-screen B-front2 B-pier B-lift B-cold M-reverse M-arcade M-nightbus M-front1'
]
fields.forEach((tags,i)=>sheet('field-'+(i+1),3,words(tags).map(tag=>(i===4?'night/':'dusk/')+tag)))
sheet('squads/squads',3,patrols.map(id=>'moving/'+id+'-1'))
sheet('squads/squad-patrol',3,each(k=>[33,36,41].map(i=>'moving/'+k+'N0'+i+'-1')))
sheet('squads/squad-interiors',3,words('YN004 BN003 MN004').map(id=>'moving/'+id+'-1'))
sheet('Raid-Clock',2,words('normal exits warning counting').map(tag=>'clock/clock-'+tag),960)
sheet('Papers',2,seq(8,i=>'raid/paper'+i),960)
sheet('Throughborn',3,visitors.map(name=>'visitors/field-'+name),800)
sheet('crew-preview',1,['raid/crew','raid/rival-lights'],1280)
sheet('legs',2,['raid/crew',...seq(3,j=>'raid/stance'+j)],960)
sheet('Melee',3,words('fist grip stock').flatMap(k=>['2','hit','side-2'].map(j=>'melee/strike-'+k+'-'+j)))
sheet('Impacts',4,seq(8,i=>seq(4,j=>'falls/fall-'+i+'-'+j)).flat(),480)
sheet('hollows/fall',4,seq(4,i=>seq(4,j=>'falls/fall-'+(2*i+1)+'-'+j)).flat(),512)
sheet('hollows/rest',2,seq(4,i=>'falls/fall-'+(2*i+1)+'-3'),960)
sheet('Print-Room',3,seq(15,i=>'materials/print-'+i))
sheet('Floodwall',2,seq(6,i=>'materials/salt-0-'+i),832)

// Preserve existing public image URLs, even for links into earlier editions.
const web={
  kestrel:'dusk/Y-track',silt:'dusk/B-front2',street:'dusk/M-reverse',receiver:'dusk/M-phone0',
  charging:'field/switchyard-charging',portal:'field/switchyard-leaving',
  watch:'raid/watch',chase:'encounters/encounter-flight',pack:'menus/loadout',
  'silt-briefing':singles['breakwater-briefing'],forecourt:singles['raid/weighbridge'],
  'raid-rose-window':singles['raid/raid-chapel']
}
for(const id of words('base bench briefing choir flare health horror-guide raid raid/raid-ferry raid/raid-television relay-log roster traders ui/extracted ui/fitted-stash ui/packed-bag ui/triage undertide voice-wheel hollows/live0 hollows/live1 hollows/live2 hollows/live3'))
  web[path.basename(id)]=singles[id]
for(const id of visitors)web['live-'+id]='visitors/field-'+id

function raw(key){
  const dir=/^(?:dusk|night|moving|fixtures)\//.test(key)?out:path.join(out,'stills')
  return path.join(dir,key+'.png')
}
const dest=id=>path.join(capture,id+'.png')
function publish(){
  const keys=new Set([...Object.values(singles),...Object.values(web),...Object.values(sheets).flatMap(s=>s.frames)])
  const digest=revision(),dirs=new Set()
  for(const id of keys) {
    const file=still.source(raw(id))
    // The archived material studies use their own fixed test maps.
    if(!id.startsWith('materials/'))dirs.add(path.dirname(file))
  }
  for(const dir of dirs)verifyRoll(dir,digest)
  const ffmpeg=process.env.FFMPEG||'ffmpeg'
  execFileSync(ffmpeg,['-version'])
  // Finish decoding every sheet and encoding every WebP before changing
  // the gallery. A half-written source must never turn into an empty tile.
  const pending=[]
  const output=target=>{
    const source=path.join(out,'publish-'+pending.length+path.extname(target))
    pending.push({source,target})
    return source
  }
  // GL supplies the composited screen colour plus the last draw's alpha.
  // Preserve the screen RGB exactly, including translucent HUD panels.
  for(const [id,source] of Object.entries(singles)){
    const file=output(dest(id))
    execFileSync(ffmpeg,['-v','error','-xerror','-y','-i',raw(source),
      '-frames:v','1','-pix_fmt','rgb24','-pred','mixed',file])
    still.source(file,true)
  }
  for(const [id,{cols,frames,width}] of Object.entries(sheets)){
    const tile='scale='+width+':-1:flags=lanczos,tile='+cols+'x'+frames.length/cols+':padding=4:color=0x080d12'
    const file=output(dest(id))
    // Pass a list beside the roll. A synchronous pipe can stall when the
    // PNG decoder waits for EOF, and a large sheet used to buffer every
    // input twice. Keep the default safe relative paths in concat.
    const list=file+'.ffconcat'
    const paths=frames.map(key=>path.relative(out,raw(key)).split(path.sep).join('/'))
    fs.writeFileSync(list,paths.map(p=>'file '+p+'\n').join(''))
    try{
      execFileSync(ffmpeg,[
        '-v','error','-xerror','-nostdin','-y','-f','concat','-i',list,
        '-vf',tile,'-frames:v','1','-pix_fmt','rgb24',file
      ])
    }finally{fs.unlinkSync(list)}
    checkSheet(file,sheets[id])
  }
  for(const [id,source] of Object.entries(web)){
    const file=output(path.join(gallery,id+'.webp'))
    execFileSync('cwebp',['-quiet','-noalpha','-sharp_yuv','-q','89',raw(source),'-o',file])
    still.published(fs.readFileSync(file),file)
  }
  for(const {source,target} of pending){
    fs.mkdirSync(path.dirname(target),{recursive:true})
    fs.copyFileSync(source,target)
  }
}
function checkSheet(file,{cols,frames,width}){
  const data=fs.readFileSync(file),rows=frames.length/cols
  assert.equal(data[25],2,file+' must be an opaque contact sheet')
  assert.equal(data.readUInt32BE(16),width*cols+4*(cols-1),file)
  assert.equal(data.readUInt32BE(20),width*9/16*rows+4*(rows-1),file)
}
function check(){
  for(const id of Object.keys(singles))still.source(dest(id),true)
  for(const [id,layout] of Object.entries(sheets))checkSheet(dest(id),layout)
  const files=Object.keys(web).map(id=>id+'.webp').sort()
  assert.deepEqual(fs.readdirSync(gallery).filter(f=>!f.startsWith('.')).sort(),files)
  for(const f of files)still.published(fs.readFileSync(path.join(gallery,f)),f)
  console.log(files.length,'web stills,',Object.keys(singles).length,'native views and',Object.keys(sheets).length,'contact sheets')
}
if(require.main===module) {
  assert(['--check','--publish'].includes(process.argv[2]),'Use --publish or --check')
  if(process.argv[2]==='--publish')publish()
  check()
}
module.exports={check}
