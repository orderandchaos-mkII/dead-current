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
const districts=['highcross','blackpine']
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
take('menus','base relay-log settings archive coming-soon operator-motion traders loadout bench bench-preview briefing blackpine-briefing')
take('menus','trader-gates fabricate facilities','ui/')
for(const district of districts)take('maps',district+'-plan '+district+'-map','ui/')
take('raid','raid extracts night torch flare choir undertide hollow rival-lights')
take('cast','horror-guide roster voice-wheel')
take('bags','packed-bag nested-bag','ui/')
take('supply','first-raid spare-packs ammo-bag ammo-bandages ammo-copies ammo-drag ammo-exchange ammo-hud ammo-loot ammo-reserve ammo-split ammo-stash ammo-trader','ui/')
take('credits','credits','ui/')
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
  'ui/lift-active':'fixtures/highcross-lift-on','ui/stair-turn':'fixtures/blackpine-stair-turn',
  'ui/freight':example('P-freight'),'ui/rack':example('H-rack'),
  'clean-television':'dusk/H-screen','night-television':'night/H-screen',
  'raid/raid-television':'dusk/P-screen','raid/raid-parts-rack':example('P-rack'),
  'raid/raid-concourse':'dusk/H-feature27','raid/raid-infirmary':'dusk/H-feature15',
  'raid/east-sluice':'dusk/P-feature38','districts/east-sluice':'night/P-feature38',
  factory:'dusk/P-feature11',market:'dusk/H-feature36',forest:'dusk/P-feature1'
})
// Each of these is a verified live sighting, indexed by territory in the atlas.
const patrols=words('HN001 HN002 HN003 PN001 PN002 PN003')
for(const id of patrols)singles['squads/'+id]='moving/'+id+'-1'
function sheet(id,cols,frames,width=640){
  assert.equal(frames.length%cols,0,id)
  sheets[id]={cols,frames,width}
}
const each=fn=>[...'HP'].flatMap(fn)
sheet('First-Steps',6,[3,4].flatMap(k=>seq(24,i=>'starts/start-'+k+'-'+i)),480)
sheet('Thresholds',4,each(k=>seq(4,i=>'dusk/'+k+'-exit'+i)))
sheet('gates',3,districts.flatMap(d=>seq(3,i=>'fixtures/'+d+'-gate-'+i)))
sheet('districts',4,each(k=>seq(7,i=>['dusk/'+k+'-front'+i,'dusk/'+k+'-inside'+i]).flat()),512)
const fields=[
  'H-feature3 H-feature6 H-feature8 H-feature11 H-feature13 H-feature16 H-feature27 H-feature29 H-feature35 H-feature37 H-feature42 H-feature44',
  'P-feature0 P-feature3 P-feature8 P-feature11 P-feature13 P-feature15 P-feature19 P-feature23 P-feature28 P-feature35 P-feature44 P-feature46',
  'H-feature18 H-feature22 H-feature25 H-feature36 H-feature39 H-feature43 P-hall0 P-hall8 P-feature20 P-feature31 P-feature36 P-feature41',
  'H-cross1 H-gate0 H-power0 H-phone1 H-lift H-stairs4 P-cross2 P-gate1 P-lift P-phone2 P-power0 P-stairs3',
  'H-feature1 H-feature5 H-feature7 H-feature19 H-feature26 H-feature40 P-feature1 P-feature10 P-feature24 P-feature29 P-feature38 P-feature43'
]
fields.forEach((tags,i)=>sheet('field-'+(i+1),3,words(tags).map(tag=>(i===4?'night/':'dusk/')+tag)))
sheet('squads/squads',3,patrols.map(id=>'moving/'+id+'-1'))
// The camera records in roster order. Published IDs stay stable when
// territory slots are added to the middle of a roster.
function subject(k,number){
  const slot=require('./watch.cjs').slots.findIndex(s=>s.number===number)
  assert(slot>=0)
  return 'moving/'+k+'N'+String(slot+1).padStart(3,'0')+'-1'
}
sheet('squads/squad-patrol',3,each(k=>[33,55,101].map(n=>subject(k,n))))
sheet('squads/squad-interiors',2,words('HN001 PN003 HN003 PN004').map(id=>'moving/'+id+'-1'))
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

// Web stills come from the same active districts as the atlas.
const web={
  highcross:'dusk/H-feature3',blackpine:'dusk/P-feature8',street:'dusk/H-feature6',receiver:'dusk/H-phone0',
  charging:'field/highcross-charging',portal:'field/highcross-leaving',
  watch:'raid/watch',chase:'encounters/encounter-flight',pack:'menus/loadout',
  'blackpine-briefing':singles['blackpine-briefing'],'east-sluice':singles['raid/east-sluice'],
  'raid-infirmary':singles['raid/raid-infirmary']
}
for(const id of words('base bench briefing choir flare health horror-guide raid raid/raid-concourse raid/raid-television relay-log roster traders ui/extracted ui/fitted-stash ui/packed-bag ui/triage ui/facilities undertide voice-wheel hollows/live0 hollows/live1 hollows/live2 hollows/live3'))
  web[path.basename(id)]=singles[id]
for(const id of visitors)web['live-'+id]='visitors/field-'+id

function raw(key){
  const dir=/^(?:dusk|night|moving|fixtures)\//.test(key)?out:path.join(out,'stills')
  return path.join(dir,key+'.png')
}
const dest=id=>path.join(capture,id+'.webp')
function publish(jobsOnly=false){
  // Contract revisions need the interactive screens, but no new world shots.
  const pick=entries=>Object.entries(entries).filter(([,key])=>!jobsOnly ||
    /^(?:menus\/(?:base|relay-log|traders|trader-gates|loadout|bench|bench-preview|fabricate|facilities|briefing|blackpine-briefing)|maps\/.*|supply\/ammo-trader)$/.test(key))
  const screens=pick(singles),galleryFrames=pick(web),grids=jobsOnly?[]:Object.entries(sheets)
  const keys=new Set([...screens,...galleryFrames].map(([,key])=>key).concat(grids.flatMap(([,s])=>s.frames)))
  const digest=revision(),dirs=new Set()
  for(const id of keys) {
    const file=still.source(raw(id))
    // The archived material studies use their own fixed test maps.
    if(!id.startsWith('materials/'))dirs.add(path.dirname(file))
  }
  for(const dir of dirs)verifyRoll(dir,digest)
  const ffmpeg=process.env.FFMPEG||'ffmpeg'
  if(grids.length)execFileSync(ffmpeg,['-version'])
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
  const encoded=new Map()
  function picture(source,target){
    if(encoded.has(source))return fs.copyFileSync(encoded.get(source),target)
    execFileSync('cwebp',['-quiet','-noalpha','-sharp_yuv','-q','91',raw(source),'-o',target])
    still.published(fs.readFileSync(target),target)
    encoded.set(source,target)
  }
  for(const [id,source] of screens)picture(source,output(dest(id)))
  for(const [id,{cols,frames,width}] of grids){
    const tile='scale='+width+':-1:flags=lanczos,tile='+cols+'x'+frames.length/cols+':padding=4:color=0x080d12'
    const file=output(dest(id))
    // Pass a list beside the roll. A synchronous pipe can stall when the
    // PNG decoder waits for EOF, and a large sheet used to buffer every
    // input twice. Keep the default safe relative paths in concat.
    const list=file+'.ffconcat'
    const paths=frames.map(key=>path.relative(out,raw(key)).split(path.sep).join('/'))
    fs.writeFileSync(list,paths.map(p=>'file '+p+'\n').join(''))
    const png=file+'.png'
    try{
      execFileSync(ffmpeg,[
        '-v','error','-xerror','-nostdin','-y','-f','concat','-i',list,
        '-vf',tile,'-frames:v','1','-pix_fmt','rgb24',png
      ])
      execFileSync('cwebp',['-quiet','-noalpha','-sharp_yuv','-q','92',png,'-o',file])
    }finally{
      fs.unlinkSync(list)
      if(fs.existsSync(png))fs.unlinkSync(png)
    }
    checkSheet(file,sheets[id])
  }
  for(const [id,source] of galleryFrames){
    const file=output(path.join(gallery,id+'.webp'))
    picture(source,file)
  }
  for(const {source,target} of pending){
    fs.mkdirSync(path.dirname(target),{recursive:true})
    fs.copyFileSync(source,target)
  }
}
function checkSheet(file,{cols,frames,width}){
  const data=fs.readFileSync(file),rows=frames.length/cols
  still.published(data,file,width*cols+4*(cols-1),width*9/16*rows+4*(rows-1))
}
function check(){
  for(const id of Object.keys(singles))still.published(fs.readFileSync(dest(id)),dest(id))
  for(const [id,layout] of Object.entries(sheets))checkSheet(dest(id),layout)
  const files=Object.keys(web).map(id=>id+'.webp').sort()
  assert.deepEqual(fs.readdirSync(gallery).filter(f=>!f.startsWith('.')).sort(),files)
  for(const f of files)still.published(fs.readFileSync(path.join(gallery,f)),f)
  console.log(files.length,'web stills,',Object.keys(singles).length,'native views and',Object.keys(sheets).length,'contact sheets')
}
if(require.main===module) {
  const mode=process.argv[2]
  assert(['--check','--publish','--jobs'].includes(mode),'Use --publish, --jobs or --check')
  if(mode!=='--check')publish(mode==='--jobs')
  check()
}
module.exports={check}
