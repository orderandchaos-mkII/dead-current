// One clean game profile per group. The native survey owns all camera,
// graphics and simulation settings. Nothing from the video edit enters here.
'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto')
const {execFileSync}=require('node:child_process')
const root=path.resolve(__dirname,'../..')
const build=path.resolve(root,process.env.DC_ATLAS_BUILD||'build/raids')
const out=path.resolve(root,process.env.DC_STILLS_ROOT||'captures/local/streets')
const rolls={dusk:['raids'],night:['night'],moving:['occupied'],fixtures:['fixtures',path.join(build,'districts')+path.sep]}
const groups=['menus','maps','raid','materials','starts','falls','melee','bags','supply','credits','stow','field','health','clock','cast','recordings','encounters','visitors']
const all=[...Object.keys(rolls),...groups]
// A contract change only needs the two mission rolls, including newly
// assigned containers. Full dusk and night surveys already include these.
const pickups={'jobs-dusk':['raids','H-job','P-job'],'jobs-night':['night','H-job','P-job']}

// A roll may take minutes. Refuse to mix its frames with a newer build,
// even when the cameras and the filenames are unchanged.
function revision() {
  const hash=createHash('sha256')
  for(const {slug:key} of Object.values(require('./districts.cjs').districts)) {
    const file=key+'.bin.gz',mesh=fs.readFileSync(path.join(build,'districts',file))
    assert(mesh.equals(fs.readFileSync(path.join(build,'assets',file))),
      file+' is stale. Build district-survey before capturing.')
    hash.update(mesh).update(fs.readFileSync(path.join(build,'districts',key+'.layout.bin')))
  }
  // Projection, post-processing and surface inks change every camera too.
  for (const file of ['scene.vert','scene.frag','tape.frag','walls.bin.gz','interiors.bin.gz']) {
    const asset=fs.readFileSync(path.join(build,'assets',file))
    assert(asset.equals(fs.readFileSync(path.join(root,'assets',file))),file+' is stale. Rebuild the game before capture.')
    hash.update(asset)
  }
  return hash.digest('hex')
}
function verifyRoll(dir,expected=revision()) {
  const file=path.join(dir,'revision.txt')
  assert(fs.existsSync(file)&&fs.readFileSync(file,'utf8').trim()===expected,
    dir+' was not completed with the current districts. Recapture it before publishing.')
}
function capture(list) {
  for(const name of list)assert(all.includes(name)||Object.hasOwn(pickups,name),'Unknown group '+name)
  const wanted=list.length?list:all
  const digest=wanted.some(name=>name!=='materials')?revision():null
  for(const name of wanted) {
    const dir=(rolls[name]||pickups[name])?path.join(out,name):path.join(out,'stills',name)
    fs.mkdirSync(dir,{recursive:true})
    const log=path.join(out,name+'.log'),fd=fs.openSync(log,'w')
    const materials=name==='materials'
    const args=materials?['materials']:rolls[name]||pickups[name]||['publication',name]
    const app=path.join(build,materials?'material-survey':'district-survey')
    const assets=path.join(materials?root:build,'assets')
    console.log('Capturing',name)
    try {
      const stamp=path.join(dir,'revision.txt')
      if(!materials)fs.writeFileSync(stamp,'incomplete\n')
      if(name==='dusk'||name==='night'||pickups[name])fs.writeFileSync(path.join(dir,'lenses.tsv'),require('./lenses.cjs').table())
      execFileSync(app,[assets+path.sep,dir+path.sep,'--survey',...args],
        {cwd:root,stdio:['ignore',fd,fd]})
      if(!materials) {
        assert.equal(revision(),digest,'Districts changed during capture')
        fs.writeFileSync(stamp,digest+'\n')
      }
    } catch(e) {
      console.error(name,e.message,fs.readFileSync(log,'utf8').trim().split('\n').slice(-5).join('\n'))
      process.exitCode=1
    } finally {fs.closeSync(fd)}
  }
}
if(require.main===module) {
  assert.equal(process.argv[2],'--capture','Usage: node tools/site/screen-capture.cjs --capture [group ...]')
  capture(process.argv.slice(3))
}
module.exports={root,out,revision,verifyRoll}
