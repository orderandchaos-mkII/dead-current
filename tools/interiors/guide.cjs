// Offline inspection of the district bake. No browser server or private
// photographs are needed. Supply --photos for the local media check.
'use strict'
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const {execFileSync} = require('node:child_process')
const args = process.argv.slice(2).filter(a => !a.startsWith('--'))
const build = path.resolve(args[0] || 'build/raids')
const out = path.resolve(args[1] || 'captures/local/room-guide')
const required = process.argv.includes('--photos')
const read = p => fs.readFileSync(p, 'utf8')
const exists = p => fs.existsSync(path.join(out, p))
const round = x => Math.round(x * 1000) / 1000
const districts = [...'YBM'].map(k => JSON.parse(read(path.join(build, 'districts', k + '.json'))))
const rows = [], floors = [], locations = [], entrances = []
const labels = {
  'type-86': 'Type 86 twin-floppy PC', 'tube-tv': 'Box TV', 'galley': 'Fitted sink',
  'breakfast': 'Breakfast table', 'range': 'Cooker & hood', 'roller': 'Laundry machines',
  'folding': 'Folding counter', 'chemist': 'Dispensary', 'teller': 'Teller counter',
  'cart': 'Service trolley', 'tools': 'Tool bench', 'valet': 'Luggage stand',
  'rental': 'Video rental rack', 'paperbacks': 'Bookcase', 'coffee': 'Coffee machine',
  'display-wall': 'CRT array', 'index-steel': 'Steel files', 'dispatch': 'Dispatch desk',
  'cash-wrap': 'Checkout', 'typewriter': 'Typewriter', 'shortwave': 'Shortwave radio',
  'triage': 'Treatment bed', 'scope-bench': 'Oscilloscope bench', 'Files': 'Files',
  'bunk-pair': 'Bunk beds', 'hi-fi': 'Hi-fi', 'synth-jukebox': 'Jukebox',
  'crt-vending-bank': 'CRT vending bank', 'cyber-terminal-kiosk': 'Terminal kiosk',
  'fish-ice': 'Fish counter', 'washstand': 'Basin', 'loveseat': 'Sofa',
  'pigeonholes': 'Mail slots', 'copy-room': 'Photocopier', 'vhs-drop-box': 'VHS returns',
  'house': 'House', 'terrace': 'Terraced house', 'grocer': 'Convenience store',
  'launderette': 'Launderette', 'relay_hall': 'Relay hall', 'studio_apartment': 'Studio flat',
  'Bedroom': 'Bedroom', 'Cold': 'Cold store', 'Fish': 'Fish market', 'Print': 'Print shop',
  'Reading': 'Reading room', 'Tapes': 'Video and tapes', 'Sorting': 'Mail sorting',
  'Nets': 'Net repair', 'Lab': 'Laboratory', 'Radio': 'Radio desk', 'Boiler': 'Plant room',
  'Screen': 'Screen', 'Storage': 'Store', 'Records': 'Records', 'Mill': 'Mill floor'
}
function label(name) {
  return labels[name] || name.replace(/[-_]/g, ' ').replace(/^[a-z]/, s => s.toUpperCase())
}
function fixtures(f) {
  const counts = new Map()
  for (const key of f.models) if (!['partition', 'door-return'].includes(key))
    counts.set(key, 1 + (counts.get(key) || 0))
  return [...counts].map(([name, n]) => label(name) + (n === 1 ? '' : ' ×' + n))
}
function dataFile(file) {
  return fs.existsSync(file) ? read(file).trim().split(/\r?\n/).filter(Boolean) : []
}
// The optional walking test emits 15 cm runs in the room's own coordinate frame.
const walks = []
const test = path.join(build, 'field-clearance-tests')
if (!process.argv.includes('--plans-only')) {
  const report = args[2] ? read(args[2]) : execFileSync(test, ['--walks'], {
    encoding: 'utf8', stdio: ['ignore', 'pipe', 'inherit'], maxBuffer: 8 * 1024 * 1024
  })
  for (const line of report.trim().split(/\r?\n/)) {
    const [numbers, ...names] = line.split('\t')
    const [kind, ...v] = numbers.split(' ')
    const a = v.map(Number)
    assert(a.every(Number.isFinite), line)
    if (kind === 'F') {
      const [district, x, z, level, w, d, u, s] = a
      walks.push({district, x, z, level, w, d, start: [u, s], runs: [], bays: [], doors: []})
    } else if (kind === 'R') walks.at(-1).runs.push(a)
    else if (kind === 'B') walks.at(-1).bays.push(a)
    else if (kind === 'D') walks.at(-1).doors.push([...a, names])
    else throw new Error('Unrecognised clearance row ' + line)
  }
  assert(walks.length, 'Empty walking test')
}
const views = new Map(dataFile(path.join(out, 'survey.tsv')).map(line => {
  const [key, ...nums] = line.split('\t')
  return [key, nums.map(Number)]
}))
const glass = new Map()
if (exists('glass')) for (const file of fs.readdirSync(path.join(out, 'glass')).sort()) {
  const match = /^pane-\d+-(\w+-\d+)-a\.webp$/.exec(file)
  if (!match) continue
  const stem = 'glass/' + file.slice(0, -6)
  for (const phase of 'abcd') assert(exists(stem + phase + '.webp'), file + ' is missing a phase')
  if (!glass.has(match[1])) glass.set(match[1], [])
  glass.get(match[1]).push(stem)
}
const keySet = new Set()
for (const [district, map] of districts.entries()) {
  const sites = new Set()
  for (const lot of map.lots) {
    assert(lot.floors?.length === lot.stories, 'Rebuild the districts with floor metadata for ' + lot.address)
    const [o, u, , v] = lot.plan
    const axis = p => {
      const x = p[0] - o[0], z = p[1] - o[1], len = Math.hypot(x, z)
      return (a, b) => (a*x + b*z) / len
    }
    const across = axis(u), along = axis(v)
    function camera(key) {
      if (!views.has(key)) return null
      const [x, z, , yaw] = views.get(key)
      return [across(x-o[0], z-o[1]), along(x-o[0], z-o[1]),
        across(Math.sin(yaw), -Math.cos(yaw)), along(Math.sin(yaw), -Math.cos(yaw))].map(round)
    }
    for (const [level, f] of lot.floors.entries()) {
      const key = lot.address + '-' + (level + 1)
      assert(!keySet.has(key), key)
      keySet.add(key)
      const sweep = walks.find(w => w.district === district && w.level === level &&
        Math.hypot(w.x - lot.x, w.z - lot.z) < .02)
      if (walks.length) {
        assert(sweep && sweep.bays.length && sweep.runs.length, 'Missing walk ' + key)
        assert(Math.abs(sweep.w*.15 - f.size[0]) < .001 && Math.abs(sweep.d*.15 - f.size[1]) < .001, key)
        if (!level) {
          assert(sweep.doors.length >= 2, 'Missing door measurements for ' + key + '. Refresh the walking survey.')
          const edges = f.edges.filter(e => e[2] === 'door')
          f.doors = sweep.doors.map(([x,z,width,gate,walk,pass],i) => {
            const ux = across(x-o[0], z-o[1]), uz = along(x-o[0], z-o[1])
            const index = edges.findIndex(([[px,pz], , , gap]) =>
              Math.hypot(px-ux,pz-uz) < .16 && Math.abs(gap-width) < .002)
            assert(index >= 0, 'Missing door on plan ' + key)
            assert(walk === 1, 'Player blocked on approach ' + key)
            const [at, n] = edges.splice(index, 1)[0]
            const id = String.fromCharCode(65 + i)
            entrances.push([key, id, map.name, lot.name, width, x, z, gate >= 0 ? gate : '', pass.join(' / ')])
            return {id, at, n, width, gate, pass}
          })
        }
        f.start = sweep.start
        f.runs = sweep.runs
        f.bays = sweep.bays.length
        f.width = Math.min(...sweep.bays.map(b => b[2]))
        assert(f.width >= .90, 'Narrow walk ' + key)
      }
      assert.equal(f.models.length, f.kit.length, key)
      assert(f.stock.length > 0, 'No search point on ' + key)
      f.stock = f.stock.map(([i, at, stand], n) => {
        const [x, z, pool, name, sx, sz, y, tier, shelf] = map.stock[i]
        assert.equal(tier, level, key)
        assert(!sites.has(i), 'Duplicate search point ' + key)
        sites.add(i)
        locations.push([key, n+1, name, pool, shelf || '', x, y, z, sx, sz].map(s => typeof s === 'number' ? round(s) : s))
        return [name, at, stand, shelf]
      })
      const items = fixtures(f)
      const earlier = exists('earlier/' + key + '.webp')
      const now = exists('now/' + key + '.webp') && exists('now/' + key + 'b.webp')
      const thumb = exists('thumb/' + key + '.webp')
      if (required) assert(now && thumb, 'Missing photographs for ' + key)
      if (required) assert(views.has(key) && views.has(key + 'b'), 'Missing camera positions for ' + key)
      const shell = label(lot.kind)
      const use = [label(f.front), label(f.back)]
      Object.assign(f, {key, level, district, address: lot.address, name: lot.name,
        levels: lot.stories, place: map.name, use, items, shell, earlier, now, thumb,
        doorTest: key === 'Y18-1' && exists('Doorway.mp4'),
        panes: glass.get(key) || [], cameras: [camera(key), camera(key + 'b')]})
      for (const cam of f.cameras) if (cam) {
        assert(cam[0] > -.01 && cam[1] > -.01 && cam[0] <= f.size[0]+.01 && cam[1] <= f.size[1]+.01,
          'Camera lies outside ' + key + ' ' + cam)
      }
      floors.push(f)
      rows.push([key, map.name, lot.name, shell, level ? 'Upper ' + level : 'Ground', f.title,
        ...use, f.layout, f.cells.length*9, f.width ?? '', f.glass, f.boards, f.prints,
        items.join(' / '), f.stock.map(s => s[0]).join(' / ')])
    }
  }
}
if (walks.length) assert.equal(floors.length, walks.length)
for (const key of glass.keys()) assert(keySet.has(key), key)
fs.mkdirSync(out, {recursive: true})
function csv(name, cols, list) {
  const escape = cell => '"' + String(cell ?? '').replaceAll('"', '""') + '"'
  fs.writeFileSync(path.join(out, name), '\ufeff' + [cols, ...list].map(row => row.map(escape).join(',')).join('\r\n') + '\r\n')
}
csv('rooms.csv', ['Floor ID','District','Building','Type','Level','Purpose','Main use','Second use','Layout',
  'Floor area (m²)','Narrowest sampled route (m)','Glass','Boards','Prints','Fittings','Search points'], rows)
csv('sites.csv', ['Floor ID','Plan marker','Search point','Pool','Shelf','X','Y','Z','Stand X','Stand Z'], locations)
if (entrances.length) csv('doors.csv', ['Floor ID','Door','District','Building','Width (m)','X','Z',
  'Gate index','Straight crossing with door open'], entrances)
const pack = JSON.stringify({floors, labels}, (k, v) => typeof v === 'number' ? round(v) : v)
  .replaceAll('<', '\\u003c')
const template = read(path.join(__dirname, 'guide.html'))
assert(template.includes('/*__DATA__*/'))
fs.writeFileSync(path.join(out, 'index.html'), template.replace('/*__DATA__*/', () => pack))
console.log(rows.length, 'floors,', entrances.length, 'entrances,', locations.length, 'search points,', floors.filter(f => f.now).length,
  'pairs of views,', floors.reduce((n, f) => n + f.panes.length, 0), 'glass sequences in', out)
