#!/usr/bin/env node
'use strict'
// Dead Current — Modular 2D Vector + Live 3D Flyover World Studio Server
// Zero external dependencies. Serves the browser studio and streams real
// 3D prop meshes (151 GLBs via tools/prop-kit.cjs), StreetKit models (115
// Blender models from art/streets/library.js), and 20 loot containers.
const http = require('node:http')
const fs = require('node:fs')
const path = require('node:path')
const url = require('node:url')

const ROOT = path.resolve(__dirname, '../..')
const PUBLIC = path.join(__dirname, 'public')
const SAVES = path.join(__dirname, 'saves')
fs.mkdirSync(SAVES, { recursive: true })

const propKit = require(path.join(ROOT, 'tools/prop-kit.cjs'))
const containers = JSON.parse(fs.readFileSync(path.join(ROOT, 'art/containers/catalogue.json'), 'utf8'))

// Load StreetKit (115 Blender street & elevation models) + SEPARATED New Retro-Noir Review Props!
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

// Categorize the 151 props cleanly for the asset browser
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

// Cache converted triangle meshes for instant serving
const meshCache = new Map()
const boundsCache = new Map()

function getPropMesh(id) {
  const key = 'prop:' + id
  if (meshCache.has(key)) return meshCache.get(key)
  const faces = propKit.mesh(id)
  const pos = []
  const norm = []
  const col = []
  const mat = []
  let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity, z0 = Infinity, z1 = -Infinity
  for (const f of faces) {
    if (f.receiver) continue
    const rgb = propKit.palette[f.key] || [0.5, 0.5, 0.5]
    const m = propKit.emit(f.key) ? 1 : 13
    const n = f.n
    for (const p of f.points) {
      pos.push(p[0], p[1], p[2])
      norm.push(n[0], n[1], n[2])
      col.push(rgb[0], rgb[1], rgb[2])
      mat.push(m)
      if (p[0] < x0) x0 = p[0]; if (p[0] > x1) x1 = p[0]
      if (p[1] < y0) y0 = p[1]; if (p[1] > y1) y1 = p[1]
      if (p[2] < z0) z0 = p[2]; if (p[2] > z1) z1 = p[2]
    }
  }
  const cx = (x0 + x1) * 0.5, cz = (z0 + z1) * 0.5
  const data = {
    id, source: 'prop',
    bounds: [+(x1 - x0).toFixed(3), +(y1 - y0).toFixed(3), +(z1 - z0).toFixed(3)],
    center: [+cx.toFixed(3), +((y0 + y1) * 0.5).toFixed(3), +cz.toFixed(3)],
    pos, norm, col, mat
  }
  meshCache.set(key, data)
  boundsCache.set(key, data.bounds)
  return data
}

function convertStreetModel(id, m, source) {
  const key = source + ':' + id
  if (meshCache.has(key)) return meshCache.get(key)
  if (!m) throw new Error('Unknown ' + source + ' model ' + id)
  const verts = []
  let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity, z0 = Infinity, z1 = -Infinity
  for (let i = 0; i < m.verts.length; i += 3) {
    const vx = m.verts[i] / 1000, vy = m.verts[i + 1] / 1000, vz = m.verts[i + 2] / 1000
    verts.push([vx, vy, vz])
    if (vx < x0) x0 = vx; if (vx > x1) x1 = vx
    if (vy < y0) y0 = vy; if (vy > y1) y1 = vy
    if (vz < z0) z0 = vz; if (vz > z1) z1 = vz
  }
  const pos = [], norm = [], col = [], mat = []
  const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]]
  const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
  const unit = v => { const l = Math.hypot(v[0], v[1], v[2]) || 1; return [v[0] / l, v[1] / l, v[2] / l] }
  for (const values of Object.values(m.parts)) {
    for (let k = 0; k + 3 < values.length; k += 4) {
      const p0 = verts[values[k]], p1 = verts[values[k + 1]], p2 = verts[values[k + 2]]
      const ci = values[k + 3]
      if (!p0 || !p1 || !p2) continue
      const rgb = streetPalette[ci] || [0.5, 0.5, 0.5]
      const matId = streetLitIdx.has(ci) ? 1 : 13
      const n = unit(cross(sub(p1, p0), sub(p2, p0)))
      for (const p of [p0, p1, p2]) {
        pos.push(p[0], p[1] - y0, p[2])
        norm.push(n[0], n[1], n[2])
        col.push(rgb[0], rgb[1], rgb[2])
        mat.push(matId)
      }
    }
  }
  const data = {
    id, source,
    bounds: [+(x1 - x0).toFixed(3), +(y1 - y0).toFixed(3), +(z1 - z0).toFixed(3)],
    center: [+((x0 + x1) * 0.5).toFixed(3), +((y1 - y0) * 0.5).toFixed(3), +((z0 + z1) * 0.5).toFixed(3)],
    pos, norm, col, mat
  }
  meshCache.set(key, data)
  boundsCache.set(key, data.bounds)
  return data
}

function getStreetMesh(id) {
  return convertStreetModel(id, StreetKit.models[id], 'street')
}

function getReviewMesh(id) {
  return convertStreetModel(id, NewReviewKit.models[id], 'review')
}

function getContainerMesh(pool) {
  const key = 'container:' + pool
  if (meshCache.has(key)) return meshCache.get(key)
  const item = containers.find(c => c.pool === pool) || containers[0]
  const [w, h, d] = item.size
  // Clean stylized loot crate mesh with clasp & highlight stripe
  const pos = [], norm = [], col = [], mat = []
  const addBox = (cx, cy, cz, bw, bh, bd, rgb, m = 13) => {
    const x0 = cx - bw / 2, x1 = cx + bw / 2, y0 = cy, y1 = cy + bh, z0 = cz - bd / 2, z1 = cz + bd / 2
    const quad = (a, b, c, e, n) => {
      for (const p of [a, b, c, c, e, a]) {
        pos.push(p[0], p[1], p[2]); norm.push(n[0], n[1], n[2]); col.push(rgb[0], rgb[1], rgb[2]); mat.push(m)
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
  addBox(0, 0, 0, w, h * 0.72, d, baseCol, 13)
  addBox(0, h * 0.72, 0, w * 1.03, h * 0.28, d * 1.03, baseCol.map(v => v * 1.15), 13)
  addBox(0, h * 0.66, d * 0.51, w * 0.26, h * 0.14, 0.04, [0.95, 0.62, 0.16], 1)
  const data = { id: item.pool, source: 'container', bounds: [w, h, d], center: [0, h / 2, 0], pos, norm, col, mat }
  meshCache.set(key, data)
  return data
}

// Build fast metadata catalogue once on startup
let cachedCatalogue = null
function buildCatalogue() {
  if (cachedCatalogue) return cachedCatalogue
  const propIds = Object.keys(propKit.limits).sort()
  const props = propIds.map(id => {
    const m = getPropMesh(id)
    return { id, source: 'prop', title: titleize(id), group: propGroup(id), bounds: m.bounds }
  })
  const streets = Object.keys(StreetKit.models).sort().map(id => {
    const raw = StreetKit.models[id]
    const m = getStreetMesh(id)
    return {
      id, source: 'street', title: raw.title || titleize(id),
      group: 'Street: ' + titleize(raw.group || 'misc'),
      note: raw.note || '', bounds: m.bounds
    }
  })
  const reviews = Object.keys(NewReviewKit.models || {}).map(id => {
    const raw = NewReviewKit.models[id]
    const m = getReviewMesh(id)
    return {
      id, source: 'review', title: raw.title || titleize(id),
      group: 'New · Retro-Noir Review',
      note: raw.note || '', bounds: m.bounds
    }
  })
  const loot = containers.map(c => ({
    id: c.pool, source: 'container', title: c.name, group: 'Loot Containers', bounds: c.size
  }))
  cachedCatalogue = { props, streets, reviews, loot, counts: { props: props.length, streets: streets.length, reviews: reviews.length, loot: loot.length } }
  return cachedCatalogue
}

const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'application/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.webp': 'image/webp'
}

function sendJson(res, obj, code = 200) {
  const body = JSON.stringify(obj)
  res.writeHead(code, { 'Content-Type': 'application/json; charset=utf-8', 'Cache-Control': 'no-cache' })
  res.end(body)
}

function readBody(req) {
  return new Promise((resolve, reject) => {
    const chunks = []
    req.on('data', c => chunks.push(c))
    req.on('end', () => resolve(Buffer.concat(chunks).toString('utf8')))
    req.on('error', reject)
  })
}

// Build compact starter/imported reference from existing Kestrel or Silt Marsh
function importDistrictSummary(key) {
  const D = require(path.join(ROOT, 'design/maps/districts.cjs'))
  const data = D[key]
  if (!data) throw new Error('Unknown district ' + key)
  return {
    key,
    name: data.name,
    water: data.water || [],
    anchors: data.anchors || [],
    starts: data.starts || [],
    exits: data.exits || []
  }
}

const server = http.createServer(async (req, res) => {
  const parsed = url.parse(req.url, true)
  const pathname = parsed.pathname
  try {
    if (pathname === '/api/assets/catalogue') {
      return sendJson(res, buildCatalogue())
    }
    if (pathname === '/api/assets/mesh') {
      const { source, id } = parsed.query
      if (source === 'prop') return sendJson(res, getPropMesh(id))
      if (source === 'street') return sendJson(res, getStreetMesh(id))
      if (source === 'review') return sendJson(res, getReviewMesh(id))
      if (source === 'container') return sendJson(res, getContainerMesh(id))
      return sendJson(res, { error: 'Unknown source' }, 400)
    }
    if (pathname === '/api/assets/batch' && req.method === 'POST') {
      const reqList = JSON.parse(await readBody(req))
      const out = {}
      for (const item of reqList) {
        const k = item.source + ':' + item.id
        if (out[k]) continue
        try {
          if (item.source === 'prop') out[k] = getPropMesh(item.id)
          else if (item.source === 'street') out[k] = getStreetMesh(item.id)
          else if (item.source === 'review') out[k] = getReviewMesh(item.id)
          else if (item.source === 'container') out[k] = getContainerMesh(item.id)
        } catch (err) {
          out[k] = { error: err.message }
        }
      }
      return sendJson(res, out)
    }
    if (pathname === '/api/saves') {
      const files = fs.readdirSync(SAVES).filter(f => f.endsWith('.json')).sort()
      return sendJson(res, { saves: files.map(f => f.replace(/\.json$/, '')) })
    }
    if (pathname === '/api/save' && req.method === 'POST') {
      const payload = JSON.parse(await readBody(req))
      const safe = String(payload.name || 'district').replace(/[^a-zA-Z0-9_-]/g, '_').slice(0, 64)
      const file = path.join(SAVES, safe + '.json')
      fs.writeFileSync(file, JSON.stringify(payload.scene, null, 2))
      return sendJson(res, { ok: true, name: safe, file: path.relative(ROOT, file) })
    }
    if (pathname === '/api/load') {
      const safe = String(parsed.query.name || '').replace(/[^a-zA-Z0-9_-]/g, '_')
      const file = path.join(SAVES, safe + '.json')
      if (!fs.existsSync(file)) return sendJson(res, { error: 'Save not found' }, 404)
      return sendJson(res, JSON.parse(fs.readFileSync(file, 'utf8')))
    }
    if (pathname === '/api/import-district') {
      const key = parsed.query.key === 'S' ? 'S' : 'K'
      return sendJson(res, importDistrictSummary(key))
    }

    // Direct routes to the Web App Prop Viewer (docs/atlas/#props) & Street Works shelf!
    if (pathname === '/atlas' || pathname === '/atlas/') {
      res.writeHead(302, { Location: '/docs/atlas/index.html#props?id=retro-payphone-kiosk' })
      return res.end()
    }
    if (pathname.startsWith('/docs/') || pathname.startsWith('/art/')) {
      const baseRoot = pathname.startsWith('/docs/') ? path.join(ROOT, 'docs') : path.join(ROOT, 'art')
      const subRel = pathname.replace(/^\/(docs|art)\//, '') || 'index.html'
      const absDoc = path.resolve(baseRoot, subRel)
      if (!absDoc.startsWith(baseRoot) || !fs.existsSync(absDoc) || fs.statSync(absDoc).isDirectory()) {
        res.writeHead(404)
        return res.end('Not found')
      }
      const ext = path.extname(absDoc)
      res.writeHead(200, { 'Content-Type': MIME[ext] || 'application/octet-stream', 'Cache-Control': 'no-cache' })
      return fs.createReadStream(absDoc).pipe(res)
    }

    // Static files
    const rel = pathname === '/' ? 'index.html' : pathname.replace(/^\/+/, '')
    const abs = path.resolve(PUBLIC, rel)
    if (!abs.startsWith(PUBLIC) || !fs.existsSync(abs) || fs.statSync(abs).isDirectory()) {
      res.writeHead(404)
      return res.end('Not found')
    }
    const ext = path.extname(abs)
    res.writeHead(200, { 'Content-Type': MIME[ext] || 'application/octet-stream', 'Cache-Control': 'no-cache' })
    fs.createReadStream(abs).pipe(res)
  } catch (err) {
    console.error(err)
    sendJson(res, { error: err.message }, 500)
  }
})

const PORT = Number(process.env.PORT || 4173)
const HOST = process.env.HOST || '127.0.0.1'

// Pre-warm catalogue so first page load is instant
const cat = buildCatalogue()
server.listen(PORT, HOST, () => {
  console.log(`Dead Current Modular World Studio running at http://${HOST}:${PORT}`)
  console.log(`Loaded ${cat.counts.props} props, ${cat.counts.streets} StreetKit models, ${cat.counts.reviews} new review props, ${cat.counts.loot} loot containers`)
})
