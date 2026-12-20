#!/usr/bin/env node
// Separated 80s Retro / Cyberpunk / Noir 3D Prop Pack Generator for Dead Current
// Matches tools/streets/form.py + StreetKit.inks + StreetKit.models format bit-for-bit,
// while staying 100% separated in art/streets/new-props.js & docs/atlas/new-props.js
// so every new model can be reviewed independently in the Web App Prop Viewer & World Studio!
'use strict'
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')

const ROOT = path.resolve(__dirname, '../..')
const TAU = Math.PI * 2

// Exact 56-color sRGB Dead Current StreetKit ink palette (from tools/streets/form.py)
const INKS = {
  ink:'101427', shadow:'1b2434', tyre:'252738', tread:'333648', steel:'435367',
  zinc:'738294', lip:'abacaa', glass:'223745', pane:'375462', light:'547481',
  leafglass:'477971', fuel:'176160', tide:'228783', marine:'335977', teal:'153b49',
  red:'94374b', salmon:'da655d', cab:'b54049', plum:'712745', pink:'f52e72',
  orange:'cd642c', amber:'f7ae42', yellow:'e3a441', bleached:'f3daba', enamel:'ddbb97',
  metal:'b99b7f', base:'82746d', tyrechalk:'ebe1bd', jade:'61c79b', glow:'7fffc3',
  led:'ff417c', rust:'874733', raw:'553632', bark:'473639', wood:'92543d',
  cut:'c48554', brick:'b85d3b', basalt:'52535a', stone:'87878b', cast:'b4a494',
  dust:'cfbda5', cavity:'383844', moss:'36605a', sage:'699873', fir:'1c4148',
  spruce:'2c5964', pine:'47786f', reed:'b09051', grass:'728558', bud:'b2c573',
  blue:'396687', river:'6c9090', gold:'ffce69', bronze:'976239', frost:'99aba5'
}
const INK_KEYS = Object.keys(INKS)
const inkIndex = name => {
  const i = INK_KEYS.indexOf(name)
  if (i < 0) throw new Error('Unknown Dead Current ink: ' + name)
  return i
}

// 3D Vector math helpers
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]]
const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]]
const mul = (a, s) => [a[0] * s, a[1] * s, a[2] * s]
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
const len = a => Math.hypot(a[0], a[1], a[2])
const norm = a => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l] }

// Faithful JS port of tools/streets/form.py Form class (+Y up, +Z front, +X right)
const registry = {}
class Form {
  constructor(ident, title, note, yaw = -30, pitch = 14) {
    if (registry[ident]) throw new Error('Duplicate prop id: ' + ident)
    this.ident = ident
    this.info = { title, group: 'retro_review', note, view: [yaw, pitch], boxes: [] }
    this.points = []
    this.lookup = new Map()
    this.tris = { body: [], trim: [] }
    this.band = 'body'
    registry[ident] = this
  }
  part(band, fn) {
    const prev = this.band
    this.band = band
    fn()
    this.band = prev
  }
  hull(x, z, w, d, h, y = 0) {
    this.info.boxes.push([+x.toFixed(3), +z.toFixed(3), +w.toFixed(3), +d.toFixed(3), +h.toFixed(3), +y.toFixed(3), 0])
  }
  put(p) {
    const x = Math.round(p[0] * 1000), y = Math.round(p[1] * 1000), z = Math.round(p[2] * 1000)
    const k = `${x},${y},${z}`
    let idx = this.lookup.get(k)
    if (idx === undefined) {
      idx = this.points.length
      this.points.push([x, y, z])
      this.lookup.set(k, idx)
    }
    return idx
  }
  face(pts, color, outward = null) {
    if (!color) return
    const ci = inkIndex(color)
    const ids = []
    for (const p of pts) {
      const id = this.put(p)
      if (!ids.includes(id)) ids.push(id)
    }
    if (ids.length < 3) return
    if (outward) {
      const a = this.points[ids[0]], b = this.points[ids[1]], c = this.points[ids[2]]
      const n = cross(sub(b, a), sub(c, a))
      if (dot(n, outward) < 0) ids.reverse()
    }
    const target = this.tris[this.band]
    // Fan triangulate convex/star polygon
    for (let i = 1; i + 1 < ids.length; i++) {
      const i0 = ids[0], i1 = ids[i], i2 = ids[i + 1]
      const a = this.points[i0], b = this.points[i1], c = this.points[i2]
      if (len(cross(sub(b, a), sub(c, a))) < 1.0) continue
      target.push(i0, i1, i2, ci)
    }
  }
  // Axis-aligned or oriented box: x,y,z bottom-center (y = base, height h upwards!)
  box(x, y, z, w, h, d, c, edge = null, top = null) {
    const x0 = x - w / 2, x1 = x + w / 2
    const y0 = y, y1 = y + h
    const z0 = z - d / 2, z1 = z + d / 2
    const sideC = edge || c
    const topC = top || c
    // Front (+Z), Back (-Z), Left (-X), Right (+X), Top (+Y), Bottom (-Y)
    this.face([[x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1]], c, [0, 0, 1])
    this.face([[x1, y0, z0], [x0, y0, z0], [x0, y1, z0], [x1, y1, z0]], c, [0, 0, -1])
    this.face([[x0, y0, z0], [x0, y0, z1], [x0, y1, z1], [x0, y1, z0]], sideC, [-1, 0, 0])
    this.face([[x1, y0, z1], [x1, y0, z0], [x1, y1, z0], [x1, y1, z1]], sideC, [1, 0, 0])
    this.face([[x0, y1, z1], [x1, y1, z1], [x1, y1, z0], [x0, y1, z0]], topC, [0, 1, 0])
    this.face([[x0, y0, z0], [x1, y0, z0], [x1, y0, z1], [x0, y0, z1]], sideC, [0, -1, 0])
  }
  // Extrude 2D profile along axis: axis 0 => profile in (z,y) extruded across x; axis 2 => (x,y) across z
  cut(pts, back, front, c, axis = 2, edge = null) {
    assert(back < front)
    const to3 = (v) => axis === 0 ? pts.map(([pz, py]) => [v, py, pz])
      : axis === 1 ? pts.map(([px, pz]) => [px, v, pz])
      : pts.map(([px, py]) => [px, py, v])
    const a = to3(back), b = to3(front)
    const nFront = axis === 0 ? [1, 0, 0] : axis === 1 ? [0, 1, 0] : [0, 0, 1]
    const nBack = mul(nFront, -1)
    this.face(b, c, nFront)
    this.face([...a].reverse(), c, nBack)
    const sideC = edge || c
    const n = a.length
    for (let i = 0; i < n; i++) {
      const j = (i + 1) % n
      const p0 = a[i], p1 = a[j], q1 = b[j], q0 = b[i]
      // Compute approximate outward normal from centroid of loop
      const mid = mul(add(add(p0, p1), add(q0, q1)), 0.25)
      const cen = [0, 0, 0]
      for (const p of a) { cen[0] += p[0]; cen[1] += p[1]; cen[2] += p[2] }
      for (const p of b) { cen[0] += p[0]; cen[1] += p[1]; cen[2] += p[2] }
      cen[0] /= 2 * n; cen[1] /= 2 * n; cen[2] /= 2 * n
      this.face([p0, p1, q1, q0], sideC, sub(mid, cen))
    }
  }
  plate(x, y, z, w, h, c, normalZ = 1) {
    const x0 = x - w / 2, x1 = x + w / 2
    this.face([[x0, y, z], [x1, y, z], [x1, y + h, z], [x0, y + h, z]], c, [0, 0, normalZ])
  }
  rod(a, b, r, c, n = 8, r2 = null, cap = true) {
    const axis = norm(sub(b, a))
    const ref = Math.abs(axis[1]) < 0.96 ? [0, 1, 0] : [1, 0, 0]
    const side = norm(cross(axis, ref))
    const up = cross(axis, side)
    const rr2 = r2 === null ? r : r2
    const p = [], q = []
    for (let i = 0; i < n; i++) {
      const ang = ((i + 0.5) * TAU) / n
      const dir = add(mul(side, Math.cos(ang)), mul(up, Math.sin(ang)))
      p.push(add(a, mul(dir, r)))
      q.push(add(b, mul(dir, rr2)))
    }
    if (cap) {
      this.face([...p].reverse(), c, mul(axis, -1))
      this.face(q, c, axis)
    }
    for (let i = 0; i < n; i++) {
      const j = (i + 1) % n
      const mid = mul(add(add(p[i], p[j]), add(q[i], q[j])), 0.25)
      const axMid = mul(add(a, b), 0.5)
      this.face([p[i], p[j], q[j], q[i]], c, sub(mid, axMid))
    }
  }
  rail(a, b, w, c) {
    this.rod(a, b, w * 0.7071, c, 4)
  }
  // Surface of revolution around arbitrary axis origin + dir
  sleeve(origin, axisDir, profile, n = 14) {
    const ax = norm(axisDir)
    const ref = Math.abs(ax[1]) < 0.96 ? [0, 1, 0] : [1, 0, 0]
    const side = norm(cross(ax, ref))
    const up = cross(ax, side)
    const ring = (t, r) => {
      const cen = add(origin, mul(ax, t))
      const out = []
      for (let i = 0; i < n; i++) {
        const ang = (i * TAU) / n
        out.push(add(cen, add(mul(side, Math.cos(ang) * r), mul(up, Math.sin(ang) * r))))
      }
      return out
    }
    let prev = ring(profile[0][0], profile[0][1])
    for (let k = 1; k < profile.length; k++) {
      const [t, r, c] = profile[k]
      const cur = ring(t, r)
      const cenMid = add(origin, mul(ax, (profile[k - 1][0] + t) * 0.5))
      for (let i = 0; i < n; i++) {
        const j = (i + 1) % n
        const mid = mul(add(add(prev[i], prev[j]), add(cur[i], cur[j])), 0.25)
        this.face([prev[i], prev[j], cur[j], cur[i]], c, sub(mid, cenMid))
      }
      prev = cur
    }
  }
  pack() {
    assert(this.points.length > 0, this.ident + ' empty')
    const parts = {}
    let tris = 0
    for (const [k, arr] of Object.entries(this.tris)) {
      if (arr.length) { parts[k] = arr; tris += arr.length / 4 }
    }
    assert(tris > 0 && tris <= 2100, `${this.ident} tri count ${tris} out of bounds`)
    const verts = []
    let minY = Infinity
    for (const p of this.points) {
      verts.push(p[0], p[1], p[2])
      if (p[1] < minY) minY = p[1]
    }
    assert(minY >= -220 && minY <= 60, `${this.ident} ground level ${minY}mm out of range`)
    return { ...this.info, verts, parts, _tris: tris }
  }
}

// ============================================================================
// 12 NEW 80s RETRO / CYBERPUNK / NOIR 3D MODELS (SEPARATED FOR REVIEW)
// ============================================================================
function buildAllNewProps() {
  // 1. CRT Video-Payphone Kiosk (Noir corner booth with glowing mint/pink fascia & videophone CRT)
  {
    const m = new Form('retro-payphone-kiosk', 'CRT Video-Payphone Booth',
      'Rain-hooded steel & wired-glass corner videophone kiosk. Mint phosphor header and dead-line pink status bar.', -32, 11)
    m.box(0, 0, 0, 1.18, 0.12, 1.18, 'basalt', 'stone')
    // 4 corner structural steel stanchions + rear solid acoustic panel
    for (const sx of [-0.50, 0.50]) for (const sz of [-0.50, 0.50])
      m.box(sx, 0.12, sz, 0.09, 2.26, 0.09, 'teal', 'steel')
    m.box(0, 0.12, -0.50, 0.94, 2.26, 0.08, 'marine', 'steel')
    // Lower kick panels & wired-glass side walls
    for (const sx of [-0.50, 0.50]) {
      m.box(sx, 0.12, 0, 0.06, 0.68, 0.92, 'fuel')
      m.box(sx, 0.80, 0, 0.04, 1.48, 0.90, 'glass')
      m.box(sx, 1.48, 0, 0.07, 0.06, 0.94, 'steel')
    }
    // Backlit crown hood + mint neon sign + pink rain visor stripe
    m.box(0, 2.32, 0.06, 1.28, 0.28, 1.32, 'ink', 'shadow', 'steel')
    m.part('trim', () => {
      m.box(0, 2.38, 0.72, 1.06, 0.15, 0.04, 'glow')
      m.box(0, 2.38, -0.59, 1.06, 0.15, 0.04, 'glow')
      m.box(-0.64, 2.38, 0.06, 0.04, 0.15, 1.04, 'glow')
      m.box(0.64, 2.38, 0.06, 0.04, 0.15, 1.04, 'glow')
      m.box(0, 2.30, 0.73, 1.18, 0.04, 0.04, 'led')
    })
    // Internal slanted stainless shelf + CRT videophone + keypad + handset
    m.box(0, 1.02, -0.26, 0.84, 0.07, 0.42, 'zinc', 'steel')
    m.box(-0.12, 1.09, -0.34, 0.42, 0.46, 0.28, 'steel', 'shadow')
    m.part('trim', () => {
      m.plate(-0.12, 1.17, -0.19, 0.32, 0.28, 'glow')
      m.plate(-0.12, 1.48, -0.19, 0.14, 0.04, 'led')
    })
    // Coin box & handset cradle on right
    m.box(0.24, 1.09, -0.37, 0.22, 0.48, 0.18, 'ink', 'steel')
    m.box(0.24, 1.16, -0.27, 0.14, 0.12, 0.05, 'enamel')
    m.rod([0.28, 1.24, -0.25], [0.28, 1.50, -0.25], 0.032, 'cab', 8)
    m.rod([0.28, 1.08, -0.25], [0.24, 0.90, -0.20], 0.016, 'tyre', 6)
    m.info.light = [0, 2.35, 0.45, 2]
    m.hull(0, 0, 1.22, 1.22, 2.60)
  }

  // 2. Neon 1984 Jukebox (Diner / Arcade / Bar centerpiece)
  {
    const m = new Form('synth-jukebox', 'Neon 1984 Jukebox',
      'Arched chrome-and-mulberry 45rpm jukebox with twin hot-pink & mint neon tubes and glowing turntable bay.', -26, 12)
    m.box(0, 0, 0, 0.96, 0.14, 0.70, 'ink', 'steel')
    m.box(0, 0.14, -0.02, 0.92, 1.06, 0.64, 'plum', 'wood')
    // Arched top dome via extruded profile
    const archPts = []
    for (let i = 0; i <= 10; i++) {
      const a = Math.PI * (i / 10)
      archPts.push([Math.cos(a) * 0.46, 1.20 + Math.sin(a) * 0.42])
    }
    m.cut(archPts, -0.34, 0.30, 'plum', 2, 'steel')
    // Lower chrome speaker grille + vertical ribs
    m.box(0, 0.22, 0.30, 0.64, 0.46, 0.06, 'shadow', 'zinc')
    for (let i = -3; i <= 3; i++) m.box(i * 0.08, 0.24, 0.33, 0.025, 0.42, 0.03, 'lip')
    // Backlit song title selector deck
    m.box(0, 0.74, 0.31, 0.72, 0.22, 0.08, 'steel', 'zinc')
    m.part('trim', () => {
      m.plate(-0.18, 0.78, 0.36, 0.26, 0.13, 'bleached')
      m.plate(0.18, 0.78, 0.36, 0.26, 0.13, 'bleached')
      // Glowing record window + amber platter
      m.plate(0, 1.02, 0.31, 0.60, 0.40, 'glass')
      m.rod([0, 1.18, 0.31], [0, 1.18, 0.33], 0.14, 'amber', 14)
      m.rod([0, 1.18, 0.33], [0, 1.18, 0.34], 0.04, 'ink', 10)
      // Twin side neon arch tubes (pink outer + mint inner!)
      for (const s of [-1, 1]) {
        m.box(s * 0.45, 0.18, 0.31, 0.055, 1.04, 0.055, 'led')
        m.box(s * 0.38, 0.22, 0.32, 0.035, 0.96, 0.04, 'glow')
      }
      // Glowing neon crown rim across arch!
      for (let i = 0; i < 8; i++) {
        const a0 = Math.PI * (i / 8), a1 = Math.PI * ((i + 1) / 8)
        m.rail([Math.cos(a0) * 0.44, 1.20 + Math.sin(a0) * 0.40, 0.31],
               [Math.cos(a1) * 0.44, 1.20 + Math.sin(a1) * 0.40, 0.31], 0.048, i % 2 === 0 ? 'led' : 'glow')
      }
    })
    m.info.light = [0, 1.25, 0.55, 1]
    m.hull(0, 0, 0.98, 0.74, 1.64)
  }

  // 3. Cyber-Soda & Tape Dispenser (Backlit 80s vending bank)
  {
    const m = new Form('crt-vending-bank', 'Cyber-Soda Dispenser',
      'Hum-buzzing 1986 backlit drink & cassette dispenser. Glowing mint display window and neon pink marquee.', -28, 10)
    m.box(0, 0, 0, 1.06, 0.10, 0.84, 'ink')
    m.box(0, 0.10, 0, 1.10, 1.88, 0.82, 'teal', 'fuel', 'steel')
    m.box(0, 1.98, 0.02, 1.12, 0.08, 0.86, 'steel')
    // Glowing front marquee header
    m.box(0, 1.66, 0.41, 0.98, 0.26, 0.06, 'ink')
    m.part('trim', () => {
      m.plate(0, 1.70, 0.45, 0.88, 0.18, 'led')
      // Backlit display showcase (left 65%)
      m.box(-0.14, 0.62, 0.40, 0.66, 0.96, 0.05, 'shadow')
      m.plate(-0.14, 0.66, 0.43, 0.58, 0.88, 'glow')
      // Colorful drink cans / tape boxes visible inside 4 shelves
      const cans = ['cab', 'amber', 'pink', 'tide', 'yellow']
      for (let r = 0; r < 4; r++) {
        const sy = 0.72 + r * 0.21
        m.box(-0.14, sy - 0.02, 0.43, 0.56, 0.025, 0.03, 'steel')
        for (let k = 0; k < 5; k++) {
          m.box(-0.34 + k * 0.10, sy, 0.44, 0.065, 0.13, 0.03, cans[(k + r * 2) % cans.length])
        }
      }
    })
    // Right coin/selector keypad column
    m.box(0.36, 0.68, 0.42, 0.24, 0.84, 0.06, 'zinc', 'steel')
    m.part('trim', () => {
      m.plate(0.36, 1.32, 0.46, 0.16, 0.10, 'ink')
      m.plate(0.36, 1.35, 0.465, 0.10, 0.04, 'led')
      for (let b = 0; b < 5; b++) m.box(0.36, 0.82 + b * 0.09, 0.46, 0.14, 0.05, 0.025, b % 2 ? 'amber' : 'glow')
    })
    // Lower recessed drop-chute bin
    m.box(-0.08, 0.20, 0.41, 0.72, 0.28, 0.08, 'ink', 'steel')
    m.box(-0.08, 0.24, 0.44, 0.62, 0.16, 0.05, 'tyre')
    m.info.light = [0, 1.25, 0.65, 2]
    m.hull(0, 0, 1.12, 0.88, 2.06)
  }

  // 4. Forecourt Neon Price Totem (Gas Station / Motel Roadside Pylon)
  {
    const m = new Form('neon-totem-sign', 'Forecourt Neon Totem',
      'Twin-post roadside fuel & vacancy pylon. Backlit mint digital price tiles crowned with a pink neon chevron.', -28, 8)
    m.box(0, 0, 0, 1.54, 0.26, 0.72, 'cast', 'stone')
    // Twin steel H-legs
    for (const sx of [-0.54, 0.54]) m.box(sx, 0.26, 0, 0.14, 4.35, 0.18, 'steel', 'shadow')
    // Main illuminated lightbox cabinet
    m.box(0, 1.55, 0, 1.48, 2.95, 0.34, 'ink', 'marine')
    m.box(0, 4.46, 0, 1.62, 0.18, 0.42, 'enamel', 'steel')
    // Upper brand fascia + 3 price rows on BOTH front and back faces!
    m.part('trim', () => {
      for (const s of [-1, 1]) {
        const zf = s * 0.18
        m.plate(0, 3.82, zf, 1.28, 0.52, 'led', s)
        m.plate(0, 3.96, zf + s * 0.01, 0.92, 0.16, 'bleached', s)
        for (let r = 0; r < 3; r++) {
          const ry = 1.82 + r * 0.62
          m.box(0, ry, s * 0.17, 1.26, 0.46, 0.04, 'shadow')
          m.plate(-0.28, ry + 0.08, zf + s * 0.02, 0.52, 0.28, r === 0 ? 'amber' : 'glow', s)
          m.plate(0.32, ry + 0.08, zf + s * 0.02, 0.44, 0.28, 'glow', s)
        }
      }
      // Side neon edge bars
      for (const sx of [-0.75, 0.75]) m.box(sx, 1.60, 0, 0.05, 2.84, 0.08, 'led')
    })
    m.info.light = [0, 3.4, 0.45, 1]
    m.hull(0, 0, 1.56, 0.74, 4.66)
  }

  // 5. Dead-Drop Data Terminal (Cyberpunk Noir Street Info & Relay Kiosk)
  {
    const m = new Form('cyber-terminal-kiosk', 'Dead-Drop Data Terminal',
      'Armoured street-corner relay terminal with hooded green-phosphor CRT, mechanical keyboard and whip aerial.', -34, 15)
    // Heavy bolted concrete pedestal & armoured chassis
    m.box(0, 0, 0, 0.92, 0.16, 0.86, 'basalt', 'stone')
    m.box(0, 0.16, -0.04, 0.76, 1.02, 0.64, 'steel', 'shadow')
    // Slanted keyboard console shelf projecting forward
    m.cut([[-0.38, 1.02], [0.38, 1.02], [0.38, 1.18], [-0.38, 1.18]], 0.20, 0.46, 'zinc', 2, 'steel')
    m.box(0, 1.16, 0.30, 0.62, 0.05, 0.22, 'ink')
    for (let r = 0; r < 3; r++) m.box(-0.06, 1.21, 0.24 + r * 0.06, 0.44, 0.025, 0.04, 'bleached')
    // Magnetic card slot + red status LED on right side of console
    m.box(0.26, 1.17, 0.30, 0.09, 0.07, 0.18, 'tyre')
    m.part('trim', () => { m.box(0.26, 1.24, 0.24, 0.04, 0.03, 0.04, 'led') })
    // Upper rain-hooded CRT cowl
    m.cut([[-0.36, 1.18], [0.36, 1.18], [0.36, 1.88], [-0.36, 1.88]], -0.34, 0.22, 'marine', 2, 'teal')
    m.box(0, 1.84, 0.16, 0.80, 0.08, 0.52, 'steel') // overhanging rain hood!
    for (const sx of [-0.38, 0.38]) m.box(sx, 1.24, 0.22, 0.05, 0.62, 0.34, 'steel')
    // Glowing phosphor CRT screen + scanline data bars
    m.part('trim', () => {
      m.box(0, 1.28, 0.20, 0.60, 0.48, 0.05, 'ink')
      m.plate(0, 1.33, 0.23, 0.50, 0.38, 'glow')
      m.plate(-0.08, 1.56, 0.236, 0.28, 0.04, 'teal')
      m.plate(-0.04, 1.47, 0.236, 0.36, 0.04, 'teal')
      m.plate(-0.12, 1.38, 0.236, 0.20, 0.04, 'teal')
    })
    // Roof comms whip aerial + beacon tip
    m.rod([0.24, 1.92, -0.18], [0.24, 2.72, -0.18], 0.018, 'zinc', 6, 0.008)
    m.part('trim', () => { m.rod([0.24, 2.70, -0.18], [0.24, 2.78, -0.18], 0.032, 'led', 8) })
    m.info.light = [0, 1.52, 0.45, 2]
    m.hull(0, 0, 0.94, 0.88, 2.00)
  }

  // 6. Microwave Relay Dish (Cyberpunk Noir Rooftop / Yard Comms Array)
  {
    const m = new Form('rooftop-dish-array', 'Microwave Relay Dish',
      'Tripod steel mast carrying a parabolic microwave transceiver dish, armored junction cabinet and crimson beacon.', -35, 16)
    m.box(0, 0, 0, 1.24, 0.14, 1.24, 'basalt', 'stone')
    // Tripod steel legs converging to central mast
    for (let k = 0; k < 3; k++) {
      const a = (k * TAU) / 3 + 0.3
      const bx = Math.cos(a) * 0.52, bz = Math.sin(a) * 0.52
      m.rail([bx, 0.14, bz], [0, 1.65, 0], 0.075, 'steel')
      m.rail([bx * 0.55, 0.85, bz * 0.55], [0, 0.85, 0], 0.045, 'zinc')
    }
    // Central tubular mast + telemetry junction box
    m.rod([0, 0.14, 0], [0, 2.65, 0], 0.065, 'zinc', 10)
    m.box(0, 0.42, 0.16, 0.42, 0.54, 0.30, 'teal', 'steel')
    m.part('trim', () => {
      m.plate(0, 0.72, 0.32, 0.24, 0.12, 'glow')
      m.plate(0.12, 0.55, 0.32, 0.05, 0.05, 'led')
    })
    // Parabolic dish tilted slightly upward toward +Z via sleeve revolution!
    const dishOrigin = [0, 1.98, 0.18]
    const dishDir = norm([0, 0.32, 0.95])
    m.sleeve(dishOrigin, dishDir, [
      [-0.08, 0.14, 'steel'],
      [0.00, 0.36, 'enamel'],
      [0.10, 0.62, 'bleached'],
      [0.24, 0.78, 'enamel'],
      [0.26, 0.76, 'steel'],
      [0.12, 0.58, 'zinc'],
      [0.03, 0.28, 'steel'],
      [0.02, 0.06, 'ink']
    ], 14)
    // Feedhorn tripod struts + emitter horn
    const hornPos = add(dishOrigin, mul(dishDir, 0.62))
    m.rod(dishOrigin, hornPos, 0.028, 'steel', 6)
    m.rod(add(dishOrigin, mul(dishDir, 0.52)), hornPos, 0.09, 'cab', 8, 0.04)
    // Top blinking aviation warning beacon!
    m.part('trim', () => {
      m.rod([0, 2.65, 0], [0, 2.82, 0], 0.065, 'led', 10)
    })
    m.info.light = [0, 2.75, 0, 1]
    m.hull(0, 0, 1.32, 1.32, 2.82)
  }

  // 7. Twin-Stick Vector Arcade Cabinet (1983 Neon Arcade / Bar centerpiece)
  {
    const m = new Form('retro-arcade-twin', 'Twin-Stick Vector Arcade',
      'Slanted dual-player vector CRT arcade cabinet with hot-pink neon marquee, glowing cyan monitor and joystick deck.', -30, 14)
    // Side silhouette profile extruded along X (-0.42 .. +0.42)!
    const sideProfile = [
      [-0.42, 0.0], [0.40, 0.0], [0.40, 0.80], [0.54, 0.88], [0.54, 0.98],
      [0.28, 1.06], [0.18, 1.56], [0.46, 1.66], [0.46, 1.90], [0.22, 1.98], [-0.42, 1.92]
    ]
    m.cut(sideProfile, -0.44, 0.44, 'ink', 0, 'plum')
    // Bright neon T-molding side stripe
    m.part('trim', () => {
      for (const sx of [-0.445, 0.445]) {
        m.box(sx, 0.14, 0.02, 0.02, 0.62, 0.58, 'marine')
        m.box(sx, 1.14, -0.08, 0.02, 0.56, 0.44, 'pink')
      }
      // Illuminated marquee box
      m.box(0, 1.66, 0.45, 0.82, 0.22, 0.04, 'led')
      m.plate(0, 1.71, 0.475, 0.66, 0.11, 'gold')
      // Recessed angled vector CRT screen!
      m.face([[-0.34, 1.08, 0.29], [0.34, 1.08, 0.29], [0.34, 1.52, 0.20], [-0.34, 1.52, 0.20]], 'glow', [0, 0.2, 1])
      // Vector grid lines on CRT
      m.face([[-0.22, 1.24, 0.26], [0.22, 1.24, 0.26], [0.22, 1.28, 0.25], [-0.22, 1.28, 0.25]], 'teal', [0, 0.2, 1])
    })
    // Twin joysticks & arcade buttons on control deck
    for (const px of [-0.22, 0.14]) {
      m.rod([px, 0.98, 0.42], [px, 1.08, 0.42], 0.015, 'lip', 6)
      m.rod([px, 1.08, 0.42], [px, 1.12, 0.42], 0.032, 'led', 8)
      m.box(px + 0.12, 0.98, 0.44, 0.04, 0.025, 0.04, 'amber')
      m.box(px + 0.18, 0.98, 0.41, 0.04, 0.025, 0.04, 'glow')
    }
    // Steel coin door on lower front panel
    m.box(0, 0.26, 0.41, 0.40, 0.42, 0.04, 'steel', 'zinc')
    m.part('trim', () => {
      for (const sx of [-0.08, 0.08]) m.box(sx, 0.46, 0.435, 0.05, 0.08, 0.02, 'amber')
    })
    m.info.light = [0, 1.45, 0.65, 1]
    m.hull(0, 0.06, 0.92, 0.98, 1.98)
  }

  // 8. Night VHS Return Bin (80s Video Store Kerbside Drop Box)
  {
    const m = new Form('vhs-drop-box', 'Night VHS Return Bin',
      'Kerbside after-hours videotape return box in mulberry enamel. Be Kind Rewind neon bar above the storm chute.', -28, 14)
    m.box(0, 0, 0, 0.82, 0.12, 0.74, 'stone', 'basalt')
    m.box(0, 0.12, 0, 0.76, 1.06, 0.68, 'plum', 'marine')
    // Slanted rain top lid
    m.cut([[-0.39, 1.18], [0.39, 1.18], [0.39, 1.26], [-0.39, 1.38]], -0.36, 0.38, 'steel', 0, 'zinc')
    // Projecting anti-theft deposit chute hood
    m.box(0, 0.86, 0.39, 0.58, 0.24, 0.16, 'teal', 'steel')
    m.box(0, 0.92, 0.46, 0.46, 0.09, 0.05, 'lip') // brushed chrome deposit flap!
    // Front label plaque & neon stripe
    m.part('trim', () => {
      m.box(0, 1.12, 0.35, 0.64, 0.06, 0.04, 'led')
      m.plate(0, 0.46, 0.35, 0.56, 0.28, 'bleached')
      m.plate(0, 0.60, 0.356, 0.44, 0.08, 'pink')
      m.plate(0, 0.50, 0.356, 0.38, 0.05, 'teal')
    })
    // Padlocked collection door on lower side
    m.box(0.39, 0.22, 0, 0.04, 0.56, 0.44, 'shadow', 'zinc')
    m.hull(0, 0.04, 0.84, 0.82, 1.40)
  }

  // 9. Arrowhead Diner Pylon (80s Googie / Retro Diner Road Signpost)
  {
    const m = new Form('diner-neon-signpost', 'Arrowhead Diner Pylon',
      'Canted steel signpost carrying a turquoise starburst diamond and double-sided pink & mint neon arrow.', -26, 9)
    m.box(0, 0, 0, 0.92, 0.28, 0.68, 'cast', 'stone')
    // Main canted structural mast + secondary diagonal strut
    m.rail([-0.14, 0.28, 0], [0.06, 3.85, 0], 0.13, 'steel')
    m.rail([0.24, 0.28, 0], [0.02, 2.55, 0], 0.08, 'zinc')
    // Wide retro arrowhead signboard (extruded along Z!)
    const arrowPts = [
      [-1.12, 2.68], [0.64, 2.68], [0.64, 2.48], [1.26, 2.98],
      [0.64, 3.48], [0.64, 3.28], [-1.12, 3.28]
    ]
    m.cut(arrowPts, -0.14, 0.14, 'teal', 2, 'enamel')
    // Starburst diamond crown panel above
    const diamPts = [[0, 3.36], [0.58, 3.74], [0, 4.12], [-0.58, 3.74]]
    m.cut(diamPts, -0.10, 0.10, 'cab', 2, 'bleached')
    m.part('trim', () => {
      for (const s of [-1, 1]) {
        const zf = s * 0.155
        m.plate(-0.18, 2.82, zf, 1.46, 0.30, 'glow', s)
        m.plate(0.84, 2.90, zf, 0.28, 0.16, 'led', s)
        m.plate(0, 3.64, s * 0.115, 0.54, 0.20, 'gold', s)
      }
      // Upper/lower hot-pink neon border rails along arrow
      m.box(-0.22, 3.28, 0, 1.72, 0.055, 0.34, 'led')
      m.box(-0.22, 2.64, 0, 1.72, 0.055, 0.34, 'led')
    })
    m.info.light = [0, 3.10, 0.45, 1]
    m.hull(0, 0, 2.38, 0.72, 4.14)
  }

  // 10. Backyard Potting & Tool Bench (Residential Garden & Shed Prop)
  {
    const m = new Form('garden-potting-bench', 'Backyard Potting Bench',
      'Weathered timber potting bench with slatted shelf, galvanized watering can, clay plant pots and tool backboard.', -30, 18)
    // 4 timber legs + lower slatted shelf + worktop slab
    for (const sx of [-0.66, 0.66]) for (const sz of [-0.28, 0.28])
      m.box(sx, 0, sz, 0.08, 0.88, 0.08, 'wood', 'bark')
    for (let i = -2; i <= 2; i++) m.box(0, 0.22, i * 0.11, 1.30, 0.04, 0.08, 'cut')
    m.box(0, 0.86, 0, 1.48, 0.06, 0.70, 'cut', 'wood')
    // Vertical tool pegboard backboard + top narrow lip shelf
    m.box(0, 0.92, -0.31, 1.44, 0.68, 0.05, 'wood', 'bark')
    m.box(0, 1.54, -0.22, 1.46, 0.05, 0.22, 'cut', 'wood')
    // Terracotta plant pots + green shoots!
    for (const [px, pz, r] of [[-0.44, 0.06, 0.11], [-0.20, -0.06, 0.09], [0.44, -0.20, 0.08]]) {
      const py = px > 0.3 ? 1.59 : 0.92
      m.rod([px, py, pz], [px, py + 0.18, pz], r * 0.72, 'brick', 8, r)
      m.rod([px, py + 0.18, pz], [px, py + 0.30, pz], r * 0.55, 'sage', 6, r * 0.15)
    }
    // Galvanized steel watering can (body + spout + handle)
    m.rod([0.36, 0.92, 0.08], [0.36, 1.24, 0.08], 0.12, 'zinc', 10, 0.10)
    m.rod([0.46, 1.00, 0.08], [0.68, 1.22, 0.14], 0.028, 'zinc', 6, 0.018)
    m.rod([0.68, 1.22, 0.14], [0.72, 1.26, 0.16], 0.055, 'lip', 8)
    m.rail([0.24, 1.02, 0.08], [0.24, 1.26, 0.08], 0.03, 'steel')
    // Hanging garden trowel & shears on backboard
    m.box(-0.18, 1.14, -0.27, 0.05, 0.26, 0.03, 'steel')
    m.box(0.08, 1.16, -0.27, 0.04, 0.28, 0.03, 'orange')
    m.hull(0, 0, 1.50, 0.72, 1.62)
  }

  // 11. Suburban Oil-Drum Grill & Propane Tank (Residential Backyard Prop)
  {
    const m = new Form('backyard-barbecue', 'Suburban Oil-Drum Grill',
      'Welded oil-drum backyard smoker with side timber prep shelf, red gas cylinder and glowing amber ember grate.', -32, 18)
    // Angle-iron legs + cross brace
    for (const sx of [-0.48, 0.48]) for (const sz of [-0.24, 0.24])
      m.box(sx, 0, sz, 0.05, 0.78, 0.05, 'ink')
    m.box(0, 0.26, 0, 0.96, 0.04, 0.48, 'steel')
    // Horizontal halved steel oil drum firebox
    m.rod([-0.50, 0.88, 0], [0.50, 0.88, 0], 0.28, 'tyre', 12)
    // Open tilted smoker lid resting back + chimney stack!
    m.box(0, 1.10, -0.20, 0.96, 0.34, 0.12, 'tread', 'steel')
    m.rod([0.36, 1.12, -0.14], [0.36, 1.62, -0.14], 0.055, 'steel', 8)
    m.rod([0.36, 1.62, -0.14], [0.36, 1.67, -0.14], 0.085, 'ink', 8)
    // Glowing ember grate visible inside firebox
    m.part('trim', () => {
      m.box(0, 0.92, 0.04, 0.86, 0.06, 0.36, 'orange')
      m.box(0, 0.98, 0.04, 0.82, 0.03, 0.32, 'amber')
      for (let k = -4; k <= 4; k++) m.box(k * 0.09, 1.01, 0.04, 0.02, 0.02, 0.34, 'zinc')
    })
    // Timber side prep shelf on right
    m.box(0.72, 0.84, 0, 0.42, 0.05, 0.44, 'cut', 'wood')
    m.rail([0.50, 0.56, 0], [0.88, 0.84, 0], 0.035, 'steel')
    // Red propane bottle tucked underneath!
    m.rod([-0.18, 0.28, 0], [-0.18, 0.68, 0], 0.14, 'cab', 10)
    m.rod([-0.18, 0.68, 0], [-0.18, 0.76, 0], 0.05, 'brass' in INKS ? 'bronze' : 'gold', 8)
    m.hull(0.10, 0, 1.44, 0.68, 1.68)
  }

  // 12. Noir Street Press Rack (Trio of 80s Coin-Op Newspaper & Zine Boxes)
  {
    const m = new Form('curb-newspaper-boxes', 'Noir Street Press Rack',
      'Three chained coin-op news & zine dispensers in plum, teal and ochre with rain hoods and glazed headline doors.', -26, 14)
    // Bolted steel pavement base rail linking all 3 boxes
    m.box(0, 0, 0, 1.88, 0.08, 0.54, 'basalt', 'steel')
    const specs = [
      { x: -0.58, body: 'plum',   trim: 'pink',   paper: 'bleached', h: 1.08 },
      { x:  0.00, body: 'teal',   trim: 'glow',   paper: 'enamel',   h: 1.14 },
      { x:  0.58, body: 'orange', trim: 'yellow', paper: 'bleached', h: 1.06 }
    ]
    for (const s of specs) {
      // Pedestal post & dispenser cabinet
      m.box(s.x, 0.08, 0, 0.18, 0.26, 0.18, 'shadow')
      m.box(s.x, 0.34, 0, 0.50, s.h - 0.34, 0.44, s.body, 'steel')
      // Slanted rain hood cap
      m.box(s.x, s.h, 0.03, 0.54, 0.07, 0.50, 'ink', 'steel')
      // Coin mechanism turret on top-right
      m.box(s.x + 0.15, s.h + 0.07, 0.06, 0.15, 0.16, 0.16, 'zinc', 'steel')
      // Front glazed display window showing folded newspaper stack + masthead banner!
      m.box(s.x, 0.48, 0.22, 0.38, 0.42, 0.04, 'glass')
      m.plate(s.x, 0.53, 0.245, 0.30, 0.32, s.paper)
      m.plate(s.x, 0.77, 0.25, 0.28, 0.06, 'ink')
      m.part('trim', () => {
        m.plate(s.x, s.h - 0.14, 0.23, 0.42, 0.09, s.trim)
        // Chrome pull handle
        m.box(s.x, 0.40, 0.25, 0.20, 0.035, 0.04, 'lip')
      })
    }
    m.hull(0, 0, 1.90, 0.58, 1.38)
  }
}

buildAllNewProps()

// Pack & verify all models
const packed = {}
let totalTris = 0
for (const [id, form] of Object.entries(registry)) {
  const model = form.pack()
  totalTris += model._tris
  delete model._tris
  packed[id] = model
  const xs = [], ys = [], zs = []
  for (let i = 0; i < model.verts.length; i += 3) {
    xs.push(model.verts[i] / 1000); ys.push(model.verts[i + 1] / 1000); zs.push(model.verts[i + 2] / 1000)
  }
  const dim = [xs, ys, zs].map(a => (Math.max(...a) - Math.min(...a)).toFixed(2)).join(' × ')
  console.log(`${id.padEnd(24)} ${String(Object.values(model.parts).reduce((s, a) => s + a.length / 4, 0)).padStart(4)} tris   ${dim} m`)
}

// Emit separated JS bundle (loads cleanly after library.js in Browser OR via require() in Node!)
const header = `// Separated 80s Retro / Cyberpunk / Noir 3D Prop Pack for Review (12 new models)
// Generated by tools/streets/build-new-props.cjs — kept 100% separate from library.js!
(function(root){
  const models = {\n`
const body = Object.entries(packed).map(([k, v]) => `    ${JSON.stringify(k)}:${JSON.stringify(v)}`).join(',\n')
const footer = `\n  }
  root.StreetKitNew = { group: 'retro_review', label: 'New · Retro-Noir Review', models }
  if (typeof StreetKit !== 'undefined' && StreetKit.models) {
    Object.assign(StreetKit.models, models)
  } else if (root.StreetKit && root.StreetKit.models) {
    Object.assign(root.StreetKit.models, models)
  }
  if (typeof module !== 'undefined' && module.exports) module.exports = root.StreetKitNew
})(typeof globalThis !== 'undefined' ? globalThis : window)
`
const outText = header + body + footer

for (const rel of ['art/streets/new-props.js', 'docs/atlas/new-props.js']) {
  const dst = path.join(ROOT, rel)
  fs.mkdirSync(path.dirname(dst), { recursive: true })
  fs.writeFileSync(dst, outText)
}

// Also emit a crisp blueprint SVG concept plate for the 'retro_review' category in both viewers!
const conceptSvg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 900 620">
  <rect width="900" height="620" fill="#0d131c"/>
  <g stroke="#1e2d3f" stroke-width="1">
    ${Array.from({ length: 18 }, (_, i) => `<line x1="${i * 50}" y1="0" x2="${i * 50}" y2="620"/>`).join('')}
    ${Array.from({ length: 13 }, (_, i) => `<line x1="0" y1="${i * 50}" x2="900" y2="${i * 50}"/>`).join('')}
  </g>
  <rect x="24" y="24" width="852" height="572" fill="none" stroke="#7fffc3" stroke-width="2" stroke-opacity="0.5"/>
  <rect x="36" y="36" width="828" height="70" fill="#131e2b" stroke="#ff417c" stroke-width="1.5"/>
  <text x="58" y="72" fill="#7fffc3" font-family="ui-monospace,monospace" font-size="24" font-weight="700">DEAD CURRENT // NEW RETRO-NOIR PROP REVIEW PACK</text>
  <text x="58" y="96" fill="#ddbb97" font-family="ui-monospace,monospace" font-size="13">SEPARATED REVIEW CATALOGUE (art/streets/new-props.js) · 12 PROCEDURAL 80s CYBERPUNK-NOIR MESHES</text>
  <g font-family="ui-monospace,monospace" font-size="14" fill="#f3daba">
    ${Object.entries(packed).map(([id, m], i) => {
      const col = i % 2, row = Math.floor(i / 2)
      const x = 58 + col * 415, y = 148 + row * 72
      return `<rect x="${x - 14}" y="${y - 24}" width="390" height="58" rx="4" fill="#15202e" stroke="#335977"/>
        <circle cx="${x + 4}" cy="${y - 4}" r="5" fill="${i % 2 ? '#ff417c' : '#7fffc3'}"/>
        <text x="${x + 18}" y="${y}" fill="#f3daba" font-weight="700">${String(i + 1).padStart(2, '0')} · ${m.title}</text>
        <text x="${x + 18}" y="${y + 20}" fill="#738294" font-size="11">${id}</text>`
    }).join('\n    ')}
  </g>
</svg>`
for (const rel of ['docs/atlas/ink/retro_review.svg', 'art/streets/concepts/retro_review.svg']) {
  const dst = path.join(ROOT, rel)
  fs.mkdirSync(path.dirname(dst), { recursive: true })
  fs.writeFileSync(dst, conceptSvg)
}

console.log(`\nWrote ${Object.keys(packed).length} separated retro-noir props (${totalTris} total triangles) -> art/streets/new-props.js & docs/atlas/new-props.js`)
