#!/usr/bin/env node
'use strict'
// Exports the Prop Kit, Street Works, Retro-Noir Review and loot containers
// into a compact binary pack (tools/studio-rs/assets/asset-pack.bin) and exports the 3 preset maps as JSON
// for instant zero-Node startup inside the Native Rust World Studio!
const fs = require('node:fs')
const path = require('node:path')
const { pathToFileURL } = require('node:url')

const ROOT = path.resolve(__dirname, '../..')
const OUT_DIR = path.join(ROOT, 'tools/studio-rs/assets')
const MAPS_DIR = path.join(OUT_DIR, 'maps')
fs.mkdirSync(MAPS_DIR, { recursive: true })

const propKit = require(path.join(ROOT, 'tools/prop-kit.cjs'))
const propCover = require('./street-cover.cjs')
const containers = JSON.parse(fs.readFileSync(path.join(ROOT, 'art/containers/catalogue.json'), 'utf8'))
const streetKitSrc = fs.readFileSync(path.join(ROOT, 'art/streets/library.js'), 'utf8')
const StreetKit = new Function(streetKitSrc + '\nreturn StreetKit;')()
const newPropsPath = path.join(ROOT, 'art/streets/new-props.js')
const NewReviewKit = fs.existsSync(newPropsPath) ? require(newPropsPath) : { models: {} }

const streetInkList = Object.keys(StreetKit.inks)
const streetPalette = Object.values(StreetKit.inks).map(hex => [
  parseInt(hex.slice(0, 2), 16) / 255,
  parseInt(hex.slice(2, 4), 16) / 255,
  parseInt(hex.slice(4, 6), 16) / 255
])
const streetLitIdx = new Set(['glow', 'led'].map(k => streetInkList.indexOf(k)))

const PROP_GROUPS = [
  ['Seating & Living', /^(chair|sofa|office-chair|canteen-chair|folding-chair|park-bench|changing-bench|desk|cupboard|shelves|wall-shelf|wheelchair)$/],
  ['Retail & Office', /^(shop-shelves|till|receipt-roll|market-scale|shopping-basket|chest-freezer|vending-machine|cigarette-machine|terminal|rotary-phone|payphone|punch-clock|timecards|letterboxes|returned-mail|neon-sign|watch-log|circuit-badge)$/],
  ['Electronics & Home', /^(television|cassette-deck|vhs|radio|boombox|sentry-radio|desk-fan|kettle|ashtray|bottle|soda-can|ration-tin|suitcase|umbrella|laundry-rack|lost-pram|stitched-rabbit|toy-tug)$/],
  ['Church & Chapel', /^(altar|pew|lectern|candles|hymnal|font|organ)$/],
  ['Medical & Storage', /^(medical-cart|locker|locker-bank|open-locker|warehouse-rack|parts-rack|rolling-cabinet|crate|carton|pallet|milk-crate|bottle-crate|hand-truck|pallet-jack)$/],
  ['Workshop & Industrial', /^(workbench|lathe|drill-press|compressor|motor|gearbox|flywheel|welder|welding-curtain|welding-mask|gas-bottle|gas-canister|oil-pan|toolbox|chain-hoist|boiler|steam-pipes|manifold|reservoir|water-pump|generator|fuel-pump|fuel-can|drum)$/],
  ['Vehicles', /^(saloon|van|truck|garbage-truck|tractor|motorbike)$/],
  ['Walls & Fences', /^(brick-wall|broken-wall|concrete-wall|short-wall|corner-post|mesh-fence|sheet-fence|timber-fence|gate|cellar-doors|hatch|relay-shell)$/],
  ['Street & Utilities', /^(bus-shelter|phone-booth|newsstand|parking-meter|bin|trash|authority-flag|courier-knot|mains|fuse-box|service-panel|conduit|wire-bundle|cable-reel|vent-box|pressure-gauge|service-lamp|floodlight|road-lantern|shutter-chain|drain-grate|service-cover|silt-grate)$/],
  ['Pipework Kit', /^(pipe-|tube-)/]
]

function propGroup(id) {
  for (const [label, re] of PROP_GROUPS) if (re.test(id)) return label
  return 'Other Props'
}
function titleize(id) {
  return id.split('-').map(w => w[0].toUpperCase() + w.slice(1)).join(' ')
}

function buildPropAsset(id) {
  const faces = propKit.mesh(id)
  const verts = []
  let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity, z0 = Infinity, z1 = -Infinity
  for (const f of faces) {
    if (f.receiver) continue
    const rgb = propKit.palette[f.key] || [0.5, 0.5, 0.5]
    const m = propKit.emit(f.key) ? 1.0 : 13.0
    const n = f.n
    for (const p of f.points) {
      verts.push(p[0], p[1], p[2], n[0], n[1], n[2], rgb[0], rgb[1], rgb[2], m)
      if (p[0] < x0) x0 = p[0]; if (p[0] > x1) x1 = p[0]
      if (p[1] < y0) y0 = p[1]; if (p[1] > y1) y1 = p[1]
      if (p[2] < z0) z0 = p[2]; if (p[2] > z1) z1 = p[2]
    }
  }
  if (!Number.isFinite(x0)) { x0 = y0 = z0 = 0; x1 = y1 = z1 = 1 }
  return {
    id, source: 'prop', title: titleize(id), group: propGroup(id),
    cover: propCover(id),
    bounds: [x1 - x0, y1 - y0, z1 - z0],
    center: [(x0 + x1) * 0.5, (y0 + y1) * 0.5, (z0 + z1) * 0.5],
    verts: new Float32Array(verts)
  }
}

function buildStreetAsset(id, m, source, groupPrefix) {
  const pts = []
  let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity, z0 = Infinity, z1 = -Infinity
  for (let i = 0; i < m.verts.length; i += 3) {
    const vx = m.verts[i] / 1000, vy = m.verts[i + 1] / 1000, vz = m.verts[i + 2] / 1000
    pts.push([vx, vy, vz])
    if (vx < x0) x0 = vx; if (vx > x1) x1 = vx
    if (vy < y0) y0 = vy; if (vy > y1) y1 = vy
    if (vz < z0) z0 = vz; if (vz > z1) z1 = vz
  }
  const verts = []
  const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]]
  const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
  const unit = v => { const l = Math.hypot(v[0], v[1], v[2]) || 1; return [v[0] / l, v[1] / l, v[2] / l] }
  for (const values of Object.values(m.parts)) {
    for (let k = 0; k + 3 < values.length; k += 4) {
      const p0 = pts[values[k]], p1 = pts[values[k + 1]], p2 = pts[values[k + 2]]
      const ci = values[k + 3]
      if (!p0 || !p1 || !p2) continue
      const rgb = streetPalette[ci] || [0.5, 0.5, 0.5]
      const matId = streetLitIdx.has(ci) ? 1.0 : 13.0
      const n = unit(cross(sub(p1, p0), sub(p2, p0)))
      for (const p of [p0, p1, p2]) {
        verts.push(p[0], p[1] - y0, p[2], n[0], n[1], n[2], rgb[0], rgb[1], rgb[2], matId)
      }
    }
  }
  return {
    id, source,
    title: m.title || titleize(id),
    group: groupPrefix || ('Street: ' + titleize(m.group || 'misc')),
    // Normalise collision and vertices to the same ground, preserving the
    // original horizontal pivot (including asymmetric mirrors and doorways).
    cover: m.cover && {
      boxes: m.boxes.map(([x,z,w,d,h,y,sheet]) => [x,z,w,d,h,Math.max(0,y-y0),sheet]),
      stairs: m.stairs
    },
    bounds: [x1 - x0, y1 - y0, z1 - z0],
    center: [(x0 + x1) * 0.5, (y1 - y0) * 0.5, (z0 + z1) * 0.5],
    verts: new Float32Array(verts)
  }
}

function buildContainerAsset(item) {
  const [w, h, d] = item.size
  const verts = []
  const addBox = (cx, cy, cz, bw, bh, bd, rgb, m = 13.0) => {
    const x0 = cx - bw / 2, x1 = cx + bw / 2, y0 = cy, y1 = cy + bh, z0 = cz - bd / 2, z1 = cz + bd / 2
    const quad = (a, b, c, e, n) => {
      for (const p of [a, b, c, c, e, a]) {
        verts.push(p[0], p[1], p[2], n[0], n[1], n[2], rgb[0], rgb[1], rgb[2], m)
      }
    }
    quad([x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1], [0, 0, 1])
    quad([x1, y0, z0], [x0, y0, z0], [x0, y1, z0], [x1, y1, z0], [0, 0, -1])
    quad([x0, y0, z0], [x0, y0, z1], [x0, y1, z1], [x0, y1, z0], [-1, 0, 0])
    quad([x1, y0, z1], [x1, y0, z0], [x1, y1, z0], [x1, y1, z1], [1, 0, 0])
    quad([x0, y1, z1], [x1, y1, z1], [x1, y1, z0], [x0, y1, z0], [0, 1, 0])
  }
  const paletteMap = {
    WeaponCase: [0.22, 0.27, 0.23], WeaponCrate: [0.28, 0.31, 0.22], Vault: [0.24, 0.29, 0.36],
    Medic: [0.85, 0.84, 0.8], Cooler: [0.18, 0.45, 0.56], Cash: [0.2, 0.25, 0.29],
    Duffel: [0.46, 0.21, 0.22], Reliquary: [0.58, 0.42, 0.2], Pod: [0.19, 0.34, 0.34]
  }
  const baseCol = paletteMap[item.pool] || [0.36, 0.3, 0.23]
  addBox(0, 0, 0, w, h * 0.72, d, baseCol, 13.0)
  addBox(0, h * 0.72, 0, w * 1.03, h * 0.28, d * 1.03, baseCol.map(v => Math.min(1, v * 1.15)), 13.0)
  addBox(0, h * 0.66, d * 0.51, w * 0.26, h * 0.14, 0.04, [0.95, 0.62, 0.16], 1.0)
  return {
    id: item.pool, source: 'container', title: item.name, group: 'Loot Containers',
    bounds: [w, h, d], center: [0, h * 0.5, 0],
    verts: new Float32Array(verts)
  }
}

async function main() {
  const assets = []
  for (const id of Object.keys(propKit.limits).sort()) assets.push(buildPropAsset(id))
  for (const id of Object.keys(StreetKit.models).sort()) assets.push(buildStreetAsset(id, StreetKit.models[id], 'street', null))
  for (const id of Object.keys(NewReviewKit.models || {})) assets.push(buildStreetAsset(id, NewReviewKit.models[id], 'review', 'New · Retro-Noir Review'))
  for (const c of containers) assets.push(buildContainerAsset(c))

  // Serialize compact binary pack: DCA1 + count + entries
  const chunks = []
  const hdr = Buffer.alloc(8)
  hdr.write('DCA1', 0, 4, 'ascii')
  hdr.writeUInt32LE(assets.length, 4)
  chunks.push(hdr)

  const pushStr = (s) => {
    const b = Buffer.from(s, 'utf8')
    const l = Buffer.alloc(2)
    l.writeUInt16LE(b.length, 0)
    chunks.push(l, b)
  }

  let totalVerts = 0
  for (const a of assets) {
    pushStr(a.id)
    pushStr(a.source)
    pushStr(a.title)
    pushStr(a.group)
    const meta = Buffer.alloc(28)
    meta.writeFloatLE(a.bounds[0], 0)
    meta.writeFloatLE(a.bounds[1], 4)
    meta.writeFloatLE(a.bounds[2], 8)
    meta.writeFloatLE(a.center[0], 12)
    meta.writeFloatLE(a.center[1], 16)
    meta.writeFloatLE(a.center[2], 20)
    const vCount = (a.verts.length / 10) | 0
    meta.writeUInt32LE(vCount, 24)
    chunks.push(meta)
    chunks.push(Buffer.from(a.verts.buffer, a.verts.byteOffset, a.verts.byteLength))
    totalVerts += vCount
  }

  // Optional trailer. Existing DCA1 readers consume exactly `count` meshes.
  // Keep the small set of multi-part silhouettes with their source meshes.
  const cover = Object.fromEntries(assets.filter(a => a.cover).map(a => [a.source+':'+a.id, a.cover]))
  chunks.push(Buffer.from('COV1' + JSON.stringify(cover)))
  const outBin = path.join(OUT_DIR, 'asset-pack.bin')
  const full = Buffer.concat(chunks)
  fs.writeFileSync(outBin, full)
  console.log(`Exported ${assets.length} 3D assets (${totalVerts} verts, ${(full.length / 1024 / 1024).toFixed(2)} MB) -> ${outBin}`)

  if (process.argv.includes("--assets-only")) return

  // Export the 3 preset maps directly from ES modules as clean JSON
  const { createWherryQuayMap } = await import(pathToFileURL(path.join(__dirname, 'public/js/map-wherry-quay.js')).href)
  const { createTowerRampartsMap } = await import(pathToFileURL(path.join(__dirname, 'public/js/map-tower-ramparts.js')).href)
  const { createStarterTown } = await import(pathToFileURL(path.join(__dirname, 'public/js/starter-town.js')).href)

  for (const [fname, fn] of [
    ['wherry-quay.json', createWherryQuayMap],
    ['tower-ramparts.json', createTowerRampartsMap],
    ['demo-town.json', createStarterTown]
  ]) {
    const data = fn()
    const p = path.join(MAPS_DIR, fname)
    fs.writeFileSync(p, JSON.stringify(data, null, 2))
    console.log(`Exported map preset -> ${p} (${Object.keys(data.cells).length} cells, ${data.strokes.length} strokes)`)
  }
}

main().catch(err => { console.error(err); process.exit(1) })
