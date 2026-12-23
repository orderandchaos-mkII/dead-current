// One full portrait per swipe, one independent PNG per archive entry.
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const {execFileSync} = require('node:child_process')
const root = path.resolve(__dirname, '../../..')
const dir = path.join(root, 'art/first-light/neon-noir/tall')
const out = path.join(root, 'output/zine')
const tmp = path.join(root, 'build/first-light/tall')
const descriptions = fs.readFileSync(path.join(root,'design/first-light/zine/ALT.txt'),'utf8')
const entries = descriptions.trim().split(/\n\n/).map(s => s.split('\n'))
const sourceNames = entries.map(([name]) => name)
assert.equal(entries.length, 20)
for (const folder of [tmp, path.join(out, 'portraits')]) fs.mkdirSync(folder,{recursive:true})
const pages = entries.map(([name,alt],i) => {
  assert.equal(name.slice(0,3), String(i+1).padStart(2,'0')+'-')
  assert(/^\d\d-[a-z-]+\.png$/.test(name) && alt && alt.length < 1000)
  const src = path.join(dir,name)
  const img = fs.readFileSync(src)
  assert.equal(img.readUInt32BE(0),0x89504e47)
  assert.equal(img.readUInt32BE(16),1086,name)
  assert.equal(img.readUInt32BE(20),1448,name)
  assert(img.length < 5e6)
  const dest = path.join(out, 'portraits', name)
  if (!fs.existsSync(dest) || !img.equals(fs.readFileSync(dest))) fs.copyFileSync(src,dest)
  // The inline reader uses full dimension JPEGs. The original files are untouched.
  const jpg = path.join(tmp,name.replace('.png','.jpg'))
  if (process.platform === 'darwin') {
    execFileSync('sips',['-s','format','jpeg','-s','formatOptions','90',src,'--out',jpg])
  } else {
    execFileSync(process.env.FFMPEG || 'ffmpeg', ['-nostdin','-loglevel','error','-y','-i',src,'-q:v','2',jpg])
  }
  return {alt, src:'data:image/jpeg;base64,'+fs.readFileSync(jpg).toString('base64')}
})
const zipPath = path.join(out,'First-Light-20-Cells.zip')
const members = execFileSync('zip',['-q','-X','-0','-',...sourceNames],{cwd:dir,maxBuffer:110e6})
fs.writeFileSync(zipPath,members)
execFileSync('unzip',['-tq',zipPath])
assert.deepEqual(execFileSync('unzip',['-Z1',zipPath],{encoding:'utf8'}).trim().split('\n'),sourceNames)
for (const name of sourceNames) {
  const original = fs.readFileSync(path.join(dir,name))
  assert(original.equals(execFileSync('unzip',['-p',zipPath,name],{maxBuffer:5e6})))
}
const tpl = fs.readFileSync(path.join(__dirname,'reader.html'),'utf8')
const reader = tpl.replace('/*IMAGES*/[]',()=>JSON.stringify(pages).replaceAll('<','\\u003c'))
assert(!reader.includes('/*IMAGES*/'))
fs.writeFileSync(path.join(out,'First-Light.html'),reader)
fs.writeFileSync(path.join(out,'First-Light-Alt.txt'),descriptions)
console.log(pages.length+' ordered original PNGs checked, '+Math.round(members.length/10000)/100+' MB in ZIP, '+Math.round(reader.length/10000)/100+' MB in standalone HTML.')
