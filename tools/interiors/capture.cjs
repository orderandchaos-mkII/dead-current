// Run the desktop renderer against the current district pack. Save the WebP
// roll alongside any older comparison views, never in the public gallery.
'use strict'
const fs = require('node:fs')
const path = require('node:path')
const {execFile, execFileSync} = require('node:child_process')
const {promisify} = require('node:util')
const assert = require('node:assert/strict')
const execute = promisify(execFile)
const build = path.resolve(process.argv[2] || 'build/raids')
const out = path.resolve(process.argv[3] || 'captures/local/room-guide')
const views = path.join(__dirname, 'views.tsv')

async function encode(raw) {
  const log = path.join(raw, 'survey.tsv')
  const tags = fs.readFileSync(log, 'utf8').trim().split('\n').map(s => s.split('\t')[0])
  const queue = [], files = new Set()
  function image(key, dir, q) {
    const file = path.join(dir, key + '.webp')
    assert(!files.has(file), 'Repeated camera ' + key)
    files.add(file)
    queue.push([key, file, q])
  }
  let n = 0
  for (const row of fs.readFileSync(views, 'utf8').trim().split('\n')) {
    const [key, , , , , , pane] = row.split('\t')
    assert.match(key, /^[YBM]\d+-\d+b?$/)
    if (pane === '-1') {
      assert.equal(tags[n++], key)
      image(key, 'now', 89)
      if (!key.endsWith('b')) image(key, 'thumb', 82)
    } else {
      assert.match(pane, /^\d+$/)
      for (const p of 'abcd') image('pane-' + pane + '-' + key + '-' + p, 'glass', 89)
    }
  }
  assert.equal(tags.length, n)
  for (const dir of ['now', 'thumb', 'glass']) fs.mkdirSync(path.join(raw, dir), {recursive:true})
  await Promise.all(Array.from({length:4}, async () => {
    while (queue.length) {
      const [key, file, q] = queue.shift()
      const size = q === 82 ? ['-resize', '288', '162'] : ['-sharp_yuv']
      await execute('cwebp', ['-quiet','-noalpha','-q',String(q), ...size,
        path.join(raw, key + '.png'),'-o',path.join(raw, file)])
    }
  }))
  // Check the readings, walking grid and entire set before replacing any view.
  const walks = path.join(raw, 'walks.tsv')
  fs.writeFileSync(walks, execFileSync(path.join(build, 'field-clearance-tests'), ['--walks'], {maxBuffer:32 << 20}))
  const guide = folder => execFileSync(process.execPath, [path.join(__dirname, 'guide.cjs'),
    build, folder, walks, '--photos'], {stdio:'inherit'})
  guide(raw)
  for (const dir of ['now', 'thumb', 'glass']) fs.mkdirSync(path.join(out, dir), {recursive:true})
  for (const file of files) fs.copyFileSync(path.join(raw,file), path.join(out,file))
  fs.copyFileSync(log, path.join(out,'survey.tsv'))
  guide(out)
}

async function capture() {
  const raw = fs.mkdtempSync(path.join(build, 'room-stills-'))
  try {
    execFileSync(path.join(build, 'district-survey'), [path.join(build,'assets') + path.sep,
      raw + path.sep, '--survey', 'floor-book', views], {stdio:'inherit'})
    await encode(raw)
  } finally {
    fs.rmSync(raw, {recursive:true, force:true})
  }
}
if (require.main === module) capture().catch(e => { console.error(e); process.exitCode = 1 })
module.exports = {encode}
