// Incremental 3D Mesh Builder for Dead Current Modular World Studio
// Converts solved WFC buildings, rooms, composite furniture, real GLB/StreetKit
// assets, painted walls/fences, and vector roads/zones into compact WebGL2 VBOs.
import {
  CELL_SIZE, PALETTE, CLADDINGS, PAINT_SWATCHES, FLOOR_TYPES,
  WALL_TYPES, GROUND_TYPES, MARKER_TYPES, tint
} from './catalogue.js'
import { sampleStroke, keyOf } from './wfc-solver.js'
import { solveRoadNetwork } from './road-solver.js'
import { buildWorldVista } from './vista-builder.js'

const PI = Math.PI

// Fast dynamic interleaved vertex writer: [x, y, z, nx, ny, nz, r, g, b, matId, layerId] (11 floats/vert)
// layerId: 0 = ground/roads, 1 = walls/interiors/props, 2 = roofs/rooftop (toggled by Roof Cutaway!), 3 = markers
export class MeshStream {
  constructor(initialVerts = 8192) {
    this.stride = 11
    this.data = new Float32Array(initialVerts * this.stride)
    this.count = 0
  }
  ensure(extra) {
    const need = (this.count + extra) * this.stride
    if (need <= this.data.length) return
    let size = this.data.length
    while (size < need) size *= 2
    const next = new Float32Array(size)
    next.set(this.data)
    this.data = next
  }
  vert(x, y, z, nx, ny, nz, r, g, b, mat, layer) {
    const o = this.count * this.stride
    this.data[o] = x; this.data[o + 1] = y; this.data[o + 2] = z
    this.data[o + 3] = nx; this.data[o + 4] = ny; this.data[o + 5] = nz
    this.data[o + 6] = r; this.data[o + 7] = g; this.data[o + 8] = b
    this.data[o + 9] = mat; this.data[o + 10] = layer
    this.count++
  }
  tri(a, b, c, rgb, mat = 13, layer = 1, customNormal = null) {
    this.ensure(3)
    let nx, ny, nz
    if (customNormal) {
      [nx, ny, nz] = customNormal
    } else {
      const e1x = b[0] - a[0], e1y = b[1] - a[1], e1z = b[2] - a[2]
      const e2x = c[0] - a[0], e2y = c[1] - a[1], e2z = c[2] - a[2]
      nx = e1y * e2z - e1z * e2y
      ny = e1z * e2x - e1x * e2z
      nz = e1x * e2y - e1y * e2x
      const l = Math.hypot(nx, ny, nz) || 1
      nx /= l; ny /= l; nz /= l
    }
    const [r, g, bl] = rgb
    this.vert(a[0], a[1], a[2], nx, ny, nz, r, g, bl, mat, layer)
    this.vert(b[0], b[1], b[2], nx, ny, nz, r, g, bl, mat, layer)
    this.vert(c[0], c[1], c[2], nx, ny, nz, r, g, bl, mat, layer)
  }
  quad(a, b, c, d, rgb, mat = 13, layer = 1, n = null) {
    this.tri(a, b, c, rgb, mat, layer, n)
    this.tri(c, d, a, rgb, mat, layer, n)
  }
  // Local rotated transform frame (u=right, y=up, v=forward, theta=yaw around +Y)
  frame(x, y, z, theta = 0, layer = 1) {
    const cs = Math.cos(theta), sn = Math.sin(theta)
    const pt = (u, h, v) => [x + u * cs + v * sn, y + h, z - u * sn + v * cs]
    const nrm = (u, h, v) => [u * cs + v * sn, h, -u * sn + v * cs]
    const self = this
    const box = (u, h0, v, w, H, d, rgb, mat = 13, lay = layer) => {
      const a = u - w * 0.5, b = u + w * 0.5, c = v - d * 0.5, e = v + d * 0.5, h1 = h0 + H
      const A = pt(a, h0, c), B = pt(b, h0, c), D = pt(a, h0, e), E = pt(b, h0, e)
      const F = pt(a, h1, c), G = pt(b, h1, c), H2 = pt(a, h1, e), I = pt(b, h1, e)
      self.quad(A, F, G, B, tint(rgb, 0.86), mat, lay, nrm(0, 0, -1))
      self.quad(D, E, I, H2, tint(rgb, 0.98), mat, lay, nrm(0, 0, 1))
      self.quad(A, D, H2, F, tint(rgb, 0.78), mat, lay, nrm(-1, 0, 0))
      self.quad(B, G, I, E, tint(rgb, 0.90), mat, lay, nrm(1, 0, 0))
      self.quad(F, H2, I, G, tint(rgb, 1.07), mat, lay, [0, 1, 0])
      if (h0 > 0.05) self.quad(A, B, E, D, tint(rgb, 0.65), mat, lay, [0, -1, 0])
    }
    const cyl = (u, h0, v, r, H, rgb, mat = 13, sides = 8, rTop = r, lay = layer) => {
      for (let i = 0; i < sides; i++) {
        const a0 = (i / sides) * PI * 2, a1 = ((i + 1) / sides) * PI * 2
        const c0 = Math.cos(a0), s0 = Math.sin(a0), c1 = Math.cos(a1), s1 = Math.sin(a1)
        const p0 = pt(u + c0 * r, h0, v + s0 * r)
        const p1 = pt(u + c1 * r, h0, v + s1 * r)
        const q1 = pt(u + c1 * rTop, h0 + H, v + s1 * rTop)
        const q0 = pt(u + c0 * rTop, h0 + H, v + s0 * rTop)
        const mn = nrm(Math.cos((a0 + a1) * 0.5), 0, Math.sin((a0 + a1) * 0.5))
        self.quad(p0, p1, q1, q0, rgb, mat, lay, mn)
        self.tri(pt(u, h0 + H, v), q0, q1, tint(rgb, 1.08), mat, lay, [0, 1, 0])
      }
    }
    const local = (u, h, v, dTheta = 0, lay = layer) => {
      const p = pt(u, h, v)
      return self.frame(p[0], p[1], p[2], theta + dTheta, lay)
    }
    return { pt, nrm, box, cyl, local, stream: self, x, y, z, theta, layer }
  }
  // Bake an external loaded mesh (prop/street/container) into this stream
  addExternalMesh(mesh, x, y, z, yaw = 0, scale = 1, layer = 1, tintCol = null) {
    if (!mesh || !mesh.pos) return
    const nVerts = mesh.pos.length / 3
    this.ensure(nVerts)
    const cs = Math.cos(yaw), sn = Math.sin(yaw)
    const pos = mesh.pos, norm = mesh.norm, col = mesh.col, mat = mesh.mat
    for (let i = 0; i < nVerts; i++) {
      const px = pos[i * 3] * scale, py = pos[i * 3 + 1] * scale, pz = pos[i * 3 + 2] * scale
      const wx = x + px * cs + pz * sn
      const wy = y + py
      const wz = z - px * sn + pz * cs
      const nx0 = norm[i * 3], ny0 = norm[i * 3 + 1], nz0 = norm[i * 3 + 2]
      const wnx = nx0 * cs + nz0 * sn
      const wnz = -nx0 * sn + nz0 * cs
      let r = col[i * 3], g = col[i * 3 + 1], b = col[i * 3 + 2]
      if (tintCol) { r *= tintCol[0]; g *= tintCol[1]; b *= tintCol[2] }
      this.vert(wx, wy, wz, wnx, ny0, wnz, r, g, b, mat[i], layer)
    }
  }
  trim() {
    return this.data.subarray(0, this.count * this.stride)
  }
}

// ---------------------------------------------------------------------------
// COMPOSITE FURNITURE & PROP RENDERER
// ---------------------------------------------------------------------------
function drawCompositeFurniture(stream, item, assetCache, trimRgb) {
  const { name, cx, cz, angle, localW: w, localD: d, h } = item
  // 1. Direct GLB prop?
  if (name.startsWith('prop:')) {
    const id = name.slice(5)
    const ext = assetCache.get('prop:' + id)
    if (ext && ext.pos) {
      stream.addExternalMesh(ext, cx, 0.06, cz, angle, 1.0, 1)
      return
    }
    // Lightweight fallback while GLB streams
    const f = stream.frame(cx, 0.06, cz, angle, 1)
    f.box(0, 0, 0, w * 0.9, h * 0.9, d * 0.9, PALETTE.slate, 13)
    return
  }

  const f = stream.frame(cx, 0.06, cz, angle, 1)
  const addProp = (id, u, y, v, yaw = 0, scale = 1) => {
    const ext = assetCache.get('prop:' + id)
    if (ext && ext.pos) {
      const p = f.pt(u, y, v)
      stream.addExternalMesh(ext, p[0], p[1], p[2], angle + yaw, scale, 1)
    }
  }

  switch (name) {
    case 'counter':
    case 'tillstand': {
      f.box(0, 0, 0, w, 0.84, d, PALETTE.wood, 13)
      f.box(0, 0.84, 0, w + 0.06, 0.08, d + 0.06, PALETTE.cream, 13)
      f.box(0, 0.14, d * 0.48, w - 0.12, 0.62, 0.06, trimRgb, 13)
      addProp('till', -w * 0.24, 0.92, 0, 0, 0.95)
      addProp('receipt-roll', w * 0.1, 0.92, 0.1, 0.2, 1.0)
      break
    }
    case 'tapes':
    case 'tape_gondola': {
      const dbl = name === 'tape_gondola'
      f.box(0, 0, 0, w, h, dbl ? 0.14 : 0.12, PALETTE.tar, 13)
      for (const s of [-1, 1]) f.box(s * (w * 0.48), 0, 0, 0.08, h, d, PALETTE.slate, 13)
      const shelves = dbl ? 4 : 5
      for (let j = 0; j < shelves; j++) {
        const sy = 0.2 + j * ((h - 0.32) / shelves)
        f.box(0, sy, 0, w - 0.08, 0.05, d, PALETTE.slate, 13)
        // Colorful VHS tape spines!
        const cols = [PALETTE.rose, PALETTE.blue, PALETTE.gold, PALETTE.mint, PALETTE.cream, PALETTE.oxide]
        const n = 9
        for (let k = 0; k < n; k++) {
          const tx = (k / (n - 1) - 0.5) * (w - 0.34)
          f.box(tx, sy + 0.05, dbl ? 0 : d * 0.18, 0.15, 0.22, dbl ? d * 0.78 : d * 0.45, cols[(k + j * 3) % cols.length], 13)
        }
      }
      // Glowing video header sign
      f.box(0, h - 0.14, dbl ? 0 : d * 0.42, w * 0.75, 0.11, 0.08, PALETTE.rose, 74)
      break
    }
    case 'retail_gondola': {
      f.box(0, 0, 0, w, h, 0.12, PALETTE.chalk, 13)
      f.box(0, 0, 0, w, 0.16, d, PALETTE.slate, 13)
      for (let j = 0; j < 4; j++) {
        const sy = 0.24 + j * 0.34
        f.box(0, sy, 0, w - 0.06, 0.04, d - 0.04, PALETTE.cream, 13)
        for (let k = -3; k <= 3; k++) {
          const c = [PALETTE.oxide, PALETTE.brine, PALETTE.ochre, PALETTE.cream][(Math.abs(k) + j) % 4]
          f.box(k * 0.26, sy + 0.04, 0, 0.2, 0.22, d * 0.72, c, 13)
        }
      }
      break
    }
    case 'screens': {
      f.box(0, 0, 0, w, 0.68, d, PALETTE.wood, 13)
      f.box(0, 0.68, 0, w + 0.04, 0.06, d + 0.04, PALETTE.slate, 13)
      if (assetCache.has('prop:television')) {
        addProp('television', -0.42, 0.74, 0, 0.12, 0.95)
        addProp('cassette-deck', 0.42, 0.74, 0, -0.08, 1.0)
      } else {
        for (const s of [-0.45, 0.42]) {
          f.box(s, 0.74, 0, 0.66, 0.56, 0.52, PALETTE.slate, 13)
          f.box(s, 0.82, 0.27, 0.52, 0.40, 0.04, PALETTE.mint, 74)
        }
      }
      break
    }
    case 'washers': {
      for (const s of [-0.48, 0.48]) {
        f.box(s, 0, 0, 0.88, 1.14, 0.78, PALETTE.chalk, 13)
        f.box(s, 0.92, 0.36, 0.84, 0.22, 0.08, PALETTE.slate, 13)
        f.box(s - 0.2, 0.98, 0.41, 0.24, 0.08, 0.03, PALETTE.mint, 74)
        f.box(s, 0.30, 0.40, 0.52, 0.52, 0.06, PALETTE.zinc, 13)
        f.box(s, 0.36, 0.43, 0.38, 0.38, 0.04, PALETTE.glass, 59)
      }
      break
    }
    case 'linen': {
      f.box(0, 0.82, 0, w, 0.08, d, PALETTE.wood, 13)
      for (const sx of [-w * 0.42, w * 0.42]) for (const sz of [-d * 0.38, d * 0.38])
        f.box(sx, 0, sz, 0.08, 0.82, 0.08, PALETTE.iron, 13)
      f.box(-0.4, 0.90, 0, 0.65, 0.18, 0.48, PALETTE.chalk, 13)
      f.box(0.4, 0.90, 0, 0.58, 0.14, 0.46, PALETTE.brine, 13)
      break
    }
    case 'diner_booth': {
      // Classic upholstered red/teal diner booth with central Formica table!
      for (const s of [-1, 1]) {
        const bx = s * (w * 0.34)
        f.box(bx, 0, 0, 0.52, 0.45, d * 0.94, PALETTE.dinerRed, 13)
        f.box(bx + s * 0.20, 0.45, 0, 0.14, 0.60, d * 0.94, PALETTE.dinerRed, 13)
        f.box(bx + s * 0.16, 0.92, 0, 0.16, 0.10, d * 0.96, PALETTE.cream, 13)
      }
      f.box(0, 0.74, 0, w * 0.42, 0.06, d * 0.86, PALETTE.cream, 13)
      f.box(0, 0, 0, 0.12, 0.74, 0.12, PALETTE.zinc, 13)
      f.box(0, 0.80, -0.22, 0.08, 0.18, 0.08, PALETTE.oxide, 13)
      f.box(0.11, 0.80, -0.22, 0.07, 0.15, 0.07, PALETTE.gold, 13)
      break
    }
    case 'diner_counter': {
      f.box(0, 0, -0.18, w, 0.96, 0.62, PALETTE.teal, 13)
      f.box(0, 0.96, -0.18, w + 0.08, 0.07, 0.72, PALETTE.cream, 13)
      f.box(0, 0.42, 0.15, w, 0.06, 0.04, PALETTE.zinc, 13)
      for (let i = -2; i <= 2; i++) {
        const sx = i * (w * 0.19)
        f.cyl(sx, 0, 0.36, 0.04, 0.64, PALETTE.zinc, 13, 6)
        f.cyl(sx, 0.64, 0.36, 0.18, 0.09, PALETTE.dinerRed, 13, 10)
      }
      f.box(-0.55, 1.03, -0.2, 0.46, 0.28, 0.34, PALETTE.glass, 59)
      addProp('till', 0.6, 1.03, -0.18, 0, 0.88)
      break
    }
    case 'supper': {
      f.box(0, 0.74, 0, w * 0.74, 0.07, d * 0.74, PALETTE.wood, 13)
      for (const sx of [-w * 0.3, w * 0.3]) for (const sz of [-d * 0.3, d * 0.3])
        f.box(sx, 0, sz, 0.07, 0.74, 0.07, PALETTE.iron, 13)
      for (const s of [-1, 1]) {
        f.box(s * (w * 0.42), 0, 0, 0.36, 0.44, 0.38, PALETTE.ochre, 13)
        f.box(s * (w * 0.56), 0.44, 0, 0.07, 0.42, 0.38, PALETTE.wood, 13)
      }
      break
    }
    case 'range': {
      f.box(0, 0, 0, w, 0.88, d, PALETTE.chalk, 13)
      f.box(-w * 0.22, 0.88, 0, w * 0.46, 0.06, d * 0.84, PALETTE.slate, 13)
      for (const sx of [-0.45, -0.12]) for (const sz of [-0.15, 0.15])
        f.cyl(sx, 0.94, sz, 0.11, 0.03, PALETTE.ink, 13, 8)
      f.box(w * 0.24, 0.88, 0, w * 0.38, 0.04, d * 0.76, PALETTE.zinc, 13)
      f.box(0, 0.14, d * 0.46, w * 0.86, 0.56, 0.06, PALETTE.brine, 13)
      addProp('kettle', -0.45, 0.97, 0.12, 0, 1.0)
      break
    }
    case 'books':
    case 'double_stacks': {
      const dbl = name === 'double_stacks'
      f.box(0, 0, dbl ? 0 : -d * 0.4, w, h, 0.08, PALETTE.wood, 13)
      for (const s of [-1, 1]) f.box(s * (w * 0.47), 0, 0, 0.08, h, d, PALETTE.wood, 13)
      const cols = [PALETTE.oxide, PALETTE.brine, PALETTE.ochre, PALETTE.plum, PALETTE.slate, PALETTE.clay]
      for (let j = 0; j < 5; j++) {
        const sy = 0.14 + j * ((h - 0.24) / 5)
        f.box(0, sy, 0, w - 0.06, 0.05, d, PALETTE.wood, 13)
        for (let k = -4; k <= 4; k++) {
          const bh = 0.22 + ((Math.abs(k * 3 + j)) % 3) * 0.04
          f.box(k * ((w - 0.26) / 9), sy + 0.05, dbl ? 0 : 0.04, 0.14, bh, dbl ? d * 0.78 : d * 0.65, cols[(Math.abs(k) + j) % cols.length], 13)
        }
      }
      break
    }
    case 'reading_table': {
      f.box(0, 0.74, 0, w, 0.08, d, PALETTE.wood, 13)
      for (const sx of [-w * 0.42, w * 0.42]) for (const sz of [-d * 0.38, d * 0.38])
        f.box(sx, 0, sz, 0.09, 0.74, 0.09, PALETTE.wood, 13)
      // Twin green banker's lamps!
      for (const sx of [-w * 0.26, w * 0.26]) {
        f.cyl(sx, 0.82, 0, 0.08, 0.05, PALETTE.ochre, 13, 8)
        f.cyl(sx, 0.87, 0, 0.02, 0.26, PALETTE.ochre, 13, 6)
        f.box(sx, 1.10, 0, 0.26, 0.10, 0.14, PALETTE.mint, 74)
      }
      break
    }
    case 'card_catalogue': {
      f.box(0, 0, 0, w, h, d, PALETTE.wood, 13)
      for (let r = 0; r < 5; r++) for (let c = -2; c <= 2; c++) {
        f.box(c * 0.28, 0.22 + r * 0.22, d * 0.49, 0.23, 0.17, 0.05, PALETTE.ochre, 13)
        f.box(c * 0.28, 0.28 + r * 0.22, d * 0.52, 0.08, 0.04, 0.03, PALETTE.gold, 13)
      }
      break
    }
    case 'cabinets': {
      for (const s of [-0.44, 0.44]) {
        const hue = s < 0 ? PALETTE.oxide : PALETTE.brine
        f.box(s, 0, 0, 0.82, 1.0, 0.84, PALETTE.ink, 13)
        f.box(s, 1.0, -0.14, 0.82, 1.04, 0.58, hue, 13)
        f.box(s, 1.16, 0.16, 0.66, 0.54, 0.04, s < 0 ? PALETTE.mint : PALETTE.blue, 74)
        f.box(s, 1.84, 0.18, 0.72, 0.14, 0.06, s < 0 ? PALETTE.rose : PALETTE.gold, 74)
      }
      break
    }
    case 'pharmacy': {
      f.box(0, 0, 0, w, h, d, PALETTE.chalk, 13)
      for (let j = 0; j < 4; j++) {
        const sy = 0.24 + j * 0.42
        f.box(0, sy, 0.06, w - 0.12, 0.05, d * 0.8, PALETTE.cream, 13)
        for (let k = -2; k <= 2; k++)
          f.box(k * 0.3, sy + 0.05, 0.1, 0.16, 0.24, 0.16, k % 2 ? PALETTE.brine : PALETTE.cream, 13)
      }
      // Red cross sign above apothecary shelf
      f.box(0, h + 0.12, 0, 0.44, 0.13, 0.08, PALETTE.rose, 74)
      f.box(0, h - 0.03, 0, 0.13, 0.44, 0.08, PALETTE.rose, 74)
      break
    }
    case 'car_lift': {
      // Two-post hydraulic lift + raised vehicle!
      for (const s of [-1, 1]) {
        f.box(s * 1.15, 0, 0, 0.26, 2.65, 0.34, PALETTE.oxide, 13)
        f.box(s * 0.82, 1.18, 0, 0.65, 0.14, 2.2, PALETTE.gold, 13)
      }
      f.box(0, 2.55, 0, 2.56, 0.14, 0.26, PALETTE.oxide, 13)
      if (assetCache.has('prop:saloon')) {
        addProp('saloon', 0, 1.24, 0, 0, 0.85)
      } else {
        f.box(0, 1.28, 0, 1.65, 0.62, 3.6, PALETTE.brine, 13)
        f.box(0, 1.90, -0.1, 1.42, 0.46, 1.8, PALETTE.glass, 59)
      }
      break
    }
    case 'sawbench': {
      f.box(0, 0, 0, w, 0.88, d, PALETTE.brine, 13)
      f.box(0, 0.88, 0, w + 0.06, 0.08, d + 0.06, PALETTE.zinc, 13)
      f.box(-0.2, 0.96, -0.15, w * 0.85, 0.14, 0.34, PALETTE.wood, 13)
      f.cyl(0.25, 0.96, 0.05, 0.42, 0.05, PALETTE.chalk, 13, 12)
      break
    }
    case 'planks':
    case 'firewood': {
      for (let j = 0; j < 5; j++) {
        f.box(0, j * 0.22, 0, w * 0.95, 0.18, d * 0.9, j % 2 ? PALETTE.wood : PALETTE.ochre, 13)
      }
      break
    }
    case 'bed': {
      f.box(0, 0, 0, w, 0.32, d, PALETTE.wood, 13)
      f.box(-w * 0.46, 0, 0, 0.10, 0.86, d, PALETTE.wood, 13)
      f.box(0, 0.32, 0, w - 0.12, 0.22, d - 0.10, PALETTE.chalk, 13)
      f.box(0.22, 0.52, 0, w * 0.65, 0.10, d - 0.04, trimRgb, 13)
      f.box(-w * 0.30, 0.54, 0, 0.42, 0.12, d * 0.64, PALETTE.cream, 13)
      break
    }
    case 'couch': {
      if (assetCache.has('prop:sofa')) {
        addProp('sofa', 0, 0, 0, 0, 1.0)
      } else {
        f.box(0, 0, 0, w, 0.44, d, trimRgb, 13)
        f.box(0, 0.44, -d * 0.36, w, 0.48, d * 0.26, trimRgb, 13)
        for (const s of [-1, 1]) f.box(s * (w * 0.44), 0.36, 0, 0.18, 0.32, d, tint(trimRgb, 0.85), 13)
      }
      break
    }
    case 'armchair': {
      f.box(0, 0, 0, w, 0.42, d, trimRgb, 13)
      f.box(0, 0.42, -d * 0.34, w, 0.46, 0.22, trimRgb, 13)
      for (const s of [-1, 1]) f.box(s * (w * 0.42), 0.32, 0, 0.16, 0.34, d, tint(trimRgb, 0.85), 13)
      break
    }
    case 'tea': {
      f.box(0, 0.42, 0, w, 0.07, d, PALETTE.wood, 13)
      for (const sx of [-w * 0.4, w * 0.4]) for (const sz of [-d * 0.38, d * 0.38])
        f.box(sx, 0, sz, 0.07, 0.42, 0.07, PALETTE.wood, 13)
      break
    }
    case 'bath_tub': {
      f.box(0, 0, 0, w, 0.62, d, PALETTE.chalk, 13)
      f.box(0, 0.56, 0, w - 0.18, 0.08, d - 0.18, PALETTE.ocean, 59)
      f.cyl(-w * 0.4, 0.62, 0, 0.04, 0.18, PALETTE.zinc, 13, 6)
      break
    }
    case 'vanity_sink': {
      f.box(0, 0, 0, w, 0.84, d, PALETTE.chalk, 13)
      f.box(0, 0.84, 0, w + 0.04, 0.08, d + 0.04, PALETTE.cream, 13)
      f.box(0, 1.05, -d * 0.42, w * 0.82, 0.55, 0.06, PALETTE.glass, 59)
      break
    }
    case 'produce': {
      f.box(0, 0, 0, w, 0.68, d, PALETTE.wood, 13)
      f.box(0, 0.68, 0.15, w - 0.1, 0.28, d * 0.42, PALETTE.leaf, 13)
      f.box(0, 0.86, -0.18, w - 0.1, 0.26, d * 0.42, PALETTE.ochre, 13)
      break
    }
    case 'drums': {
      for (let k = -1; k <= 1; k++) {
        f.cyl(k * 0.68, 0, 0, 0.31, 0.94, k === 0 ? PALETTE.oxide : PALETTE.slate, 13, 10)
      }
      break
    }
    case 'writing': {
      if (assetCache.has('prop:desk')) {
        addProp('desk', 0, 0, -0.22, 0, 1.0)
        addProp('office-chair', 0.1, 0, 0.42, PI, 0.95)
      } else {
        f.box(0, 0, -0.2, w, 0.78, 0.76, PALETTE.wood, 13)
        f.box(0, 0, 0.42, 0.5, 0.46, 0.5, PALETTE.slate, 13)
      }
      break
    }
    case 'files': {
      for (let k = -1; k <= 1; k++) {
        f.box(k * 0.6, 0, 0, 0.56, 1.4, 0.54, PALETTE.slate, 13)
        for (let r = 0; r < 4; r++)
          f.box(k * 0.6, 0.12 + r * 0.32, 0.28, 0.48, 0.26, 0.04, r === 2 ? trimRgb : PALETTE.zinc, 13)
      }
      break
    }
    case 'concierge': {
      f.box(0, 0, 0, w, 0.92, d, PALETTE.wood, 13)
      f.box(0, 0.92, -d * 0.35, w, 1.12, 0.22, PALETTE.ink, 13)
      for (let c = -2; c <= 2; c++) for (let r = 0; r < 3; r++)
        f.box(c * 0.38, 1.04 + r * 0.30, -d * 0.22, 0.30, 0.22, 0.06, PALETTE.cream, 13)
      break
    }
    case 'weldbay': {
      f.box(0, 0, -d * 0.38, w, 2.2, 0.14, PALETTE.oxide, 13)
      addProp('welder', -0.45, 0, 0.1, 0, 1.0)
      addProp('gas-bottle', 0.55, 0, 0.12, 0, 1.0)
      break
    }
    case 'mainsboard': {
      f.box(0, 0, -0.1, w, 2.3, 0.38, PALETTE.slate, 56)
      f.box(0, 2.15, 0.12, w * 0.5, 0.12, 0.06, PALETTE.mint, 74)
      addProp('fuse-box', -0.42, 1.15, 0.18, 0, 0.95)
      addProp('fuse-box', 0.42, 1.15, 0.18, 0, 0.95)
      break
    }
    default: {
      // Generic crisp industrial/retail fixture fallback (bench, stack, trolley, ward, icebox, etc.)
      f.box(0, 0, 0, w * 0.94, h * 0.88, d * 0.92, trimRgb, 13)
      f.box(0, h * 0.88, 0, w * 0.98, Math.min(0.1, h * 0.12), d * 0.96, PALETTE.cream, 13)
      break
    }
  }
}

// ---------------------------------------------------------------------------
// ARCHITECTURAL SUPPORTS, PILLARS, DIAGONAL BRACES, RAILINGS & STAIRS
// ---------------------------------------------------------------------------
function drawDiagonalBrace(stream, x0, y0, z0, x1, y1, z1, thickness, rgb, mat = 3, layer = 1) {
  const dx = x1 - x0, dy = y1 - y0, dz = z1 - z0
  const len = Math.hypot(dx, dy, dz)
  if (len < 0.05) return
  const tx = dx / len, ty = dy / len, tz = dz / len
  // Build stable orthonormal basis (U, V) perpendicular to beam axis T
  let ux, uy, uz
  if (Math.abs(ty) < 0.92) {
    // cross(T, (0, 1, 0)) = (-tz, 0, tx)
    const ul = Math.hypot(tz, tx) || 1
    ux = -tz / ul; uy = 0; uz = tx / ul
  } else {
    ux = 1; uy = 0; uz = 0
  }
  const vx = ty * uz - tz * uy
  const vy = tz * ux - tx * uz
  const vz = tx * uy - ty * ux
  const r = thickness * 0.5
  const pt = (bx, by, bz, su, sv) => [
    bx + ux * su * r + vx * sv * r,
    by + uy * su * r + vy * sv * r,
    bz + uz * su * r + vz * sv * r
  ]
  const a0 = pt(x0, y0, z0, -1, -1), a1 = pt(x0, y0, z0, 1, -1)
  const a2 = pt(x0, y0, z0, 1, 1),   a3 = pt(x0, y0, z0, -1, 1)
  const b0 = pt(x1, y1, z1, -1, -1), b1 = pt(x1, y1, z1, 1, -1)
  const b2 = pt(x1, y1, z1, 1, 1),   b3 = pt(x1, y1, z1, -1, 1)
  stream.quad(a0, a1, b1, b0, tint(rgb, 0.85), mat, layer)
  stream.quad(a1, a2, b2, b1, tint(rgb, 0.98), mat, layer)
  stream.quad(a2, a3, b3, b2, tint(rgb, 1.06), mat, layer)
  stream.quad(a3, a0, b0, b3, tint(rgb, 0.78), mat, layer)
}

function drawPillar(stream, wx, y0, y1, wz, style, wallRgb, trimRgb, wallMat = 55, layer = 1) {
  const h = y1 - y0
  if (h < 0.15) return
  const f = stream.frame(wx, y0, wz, 0, layer)
  if (style === 'timber') {
    const plinthH = Math.min(0.28, h * 0.25)
    f.box(0, 0, 0, 0.30, plinthH, 0.30, PALETTE.smoke, 55, layer)
    f.box(0, plinthH, 0, 0.24, 0.05, 0.24, PALETTE.chalk, 13, layer)
    const shaftH = Math.max(0.1, h - plinthH - 0.15)
    f.box(0, plinthH + 0.05, 0, 0.17, shaftH, 0.17, PALETTE.chalk, 57, layer)
    f.box(0, h - 0.14, 0, 0.22, 0.05, 0.22, trimRgb, 13, layer)
    f.box(0, h - 0.09, 0, 0.28, 0.09, 0.28, PALETTE.wood, 13, layer)
  } else if (style === 'column') {
    const plinthH = Math.min(0.42, h * 0.22)
    f.box(0, 0, 0, 0.44, plinthH, 0.44, PALETTE.smoke, 55, layer)
    f.box(0, plinthH, 0, 0.38, 0.06, 0.38, PALETTE.tar, 3, layer)
    const shaftH = Math.max(0.1, h - plinthH - 0.20)
    f.box(0, plinthH + 0.06, 0, 0.30, shaftH, 0.30, wallRgb, wallMat, layer)
    f.box(0, h - 0.16, 0, 0.38, 0.06, 0.38, PALETTE.iron, 3, layer)
    f.box(0, h - 0.10, 0, 0.44, 0.10, 0.44, PALETTE.slate, 13, layer)
  } else {
    // 'trestle' steel H-column with concrete footing pad, bolted baseplate & top saddle
    const footH = Math.min(0.24, h * 0.18)
    f.box(0, 0, 0, 0.44, footH, 0.44, PALETTE.smoke, 55, layer)
    f.box(0, footH, 0, 0.34, 0.05, 0.34, PALETTE.iron, 3, layer)
    const shaftH = Math.max(0.1, h - footH - 0.15)
    // H-beam profile (flanges + web)
    f.box(0, footH + 0.05, -0.08, 0.22, shaftH, 0.05, PALETTE.slate, 3, layer)
    f.box(0, footH + 0.05, 0.08, 0.22, shaftH, 0.05, PALETTE.slate, 3, layer)
    f.box(0, footH + 0.05, 0, 0.06, shaftH, 0.16, PALETTE.iron, 3, layer)
    f.box(0, h - 0.10, 0, 0.34, 0.10, 0.34, PALETTE.iron, 3, layer)
  }
}

// Draw a railing run along local +X from u0 to u1 at local offset v, seated at baseY
function drawRailingSpan(f, u0, u1, v, baseY, style, trimRgb, layer = 1) {
  const len = Math.abs(u1 - u0)
  if (len < 0.12) return
  const um = (u0 + u1) * 0.5
  const uMin = Math.min(u0, u1)

  if (style === 'industrial') {
    const H = 1.08
    // Safety toe-board kick-plate + yellow hazard top stripe
    f.box(um, baseY + 0.02, v, len, 0.14, 0.04, PALETTE.slate, 3, layer)
    f.box(um, baseY + 0.12, v, len, 0.045, 0.048, PALETTE.gold, 13, layer)
    // Mid rail & top handrail
    f.box(um, baseY + 0.56, v, len, 0.045, 0.045, PALETTE.zinc, 3, layer)
    f.box(um, baseY + H - 0.05, v, len, 0.055, 0.06, PALETTE.gold, 13, layer)
    // Stanchions every ~1.0m
    const nPosts = Math.max(2, Math.round(len / 1.0) + 1)
    for (let i = 0; i < nPosts; i++) {
      const pu = uMin + (i / (nPosts - 1)) * len
      f.box(pu, baseY, v, 0.055, H, 0.055, PALETTE.slate, 3, layer)
    }
  } else if (style === 'balustrade') {
    const H = 0.98
    // Bottom shoe rail & molded top handrail
    f.box(um, baseY + 0.10, v, len, 0.06, 0.07, PALETTE.chalk, 57, layer)
    f.box(um, baseY + H - 0.06, v, len, 0.065, 0.10, PALETTE.wood, 13, layer)
    // Newel end posts with cap finials
    for (const pu of [uMin + 0.05, uMin + len - 0.05]) {
      f.box(pu, baseY, v, 0.11, H + 0.04, 0.11, PALETTE.chalk, 57, layer)
      f.box(pu, baseY + H + 0.04, v, 0.15, 0.045, 0.15, PALETTE.wood, 13, layer)
    }
    // Spaced vertical balusters / pickets
    const nPickets = Math.max(2, Math.floor((len - 0.24) / 0.24))
    for (let i = 1; i <= nPickets; i++) {
      const pu = uMin + 0.10 + (i / (nPickets + 1)) * Math.max(0.05, len - 0.20)
      f.box(pu, baseY + 0.16, v, 0.038, H - 0.22, 0.038, PALETTE.chalk, 13, layer)
    }
  } else {
    // 'iron' wrought-iron balcony & roof terrace railing
    const H = 1.04
    f.box(um, baseY + 0.09, v, len, 0.045, 0.05, PALETTE.tar, 3, layer)
    f.box(um, baseY + H - 0.05, v, len, 0.055, 0.07, PALETTE.tar, 3, layer)
    const nPosts = Math.max(2, Math.round(len / 1.45) + 1)
    for (let i = 0; i < nPosts; i++) {
      const pu = uMin + (i / (nPosts - 1)) * len
      f.box(pu, baseY, v, 0.06, H, 0.06, PALETTE.tar, 3, layer)
    }
    const nBars = Math.max(2, Math.floor((len - 0.16) / 0.22))
    for (let i = 1; i <= nBars; i++) {
      const pu = uMin + 0.08 + (i / (nBars + 1)) * Math.max(0.05, len - 0.16)
      f.box(pu, baseY + 0.12, v, 0.028, H - 0.17, 0.028, PALETTE.iron, 3, layer)
    }
  }
}

// Draw a real geometric stair flight descending from (wx, elevY, wz) outward along theta (+Z) down to y = 0
function drawStairFlight(stream, wx, wz, theta, width, elevY, style = 'industrial', layer = 1) {
  if (elevY < 0.08) return
  const f = stream.frame(wx, 0, wz, theta, layer)
  if (elevY <= 0.55) {
    // Porch steps (low wide timber/stone entry steps with side newel posts)
    const steps = Math.max(1, Math.round(elevY / 0.16))
    const run = steps * 0.34
    const stepH = elevY / steps
    const stepD = run / steps
    const treadCol = style === 'stone' ? PALETTE.smoke : PALETTE.wood
    const treadMat = style === 'stone' ? 55 : 57
    for (let i = 0; i < steps; i++) {
      const sy = elevY - (i + 1) * stepH
      const sz = (i + 0.5) * stepD
      f.box(0, 0, sz, width, sy + stepH, stepD + 0.03, treadCol, treadMat, layer)
    }
    // Flanking step cheek curbs & low newel posts
    for (const s of [-1, 1]) {
      f.box(s * (width * 0.5 + 0.06), 0, run * 0.5, 0.12, elevY * 0.85, run + 0.08, PALETTE.chalk, 57, layer)
      f.box(s * (width * 0.5 + 0.06), 0, run - 0.02, 0.13, elevY + 0.82, 0.13, PALETTE.chalk, 57, layer)
      f.box(s * (width * 0.5 + 0.06), elevY + 0.82, run - 0.02, 0.17, 0.05, 0.17, PALETTE.wood, 13, layer)
    }
    return
  }

  // Full industrial steel access staircase (with inclined stringers, individual treads & dual sloped handrails!)
  const run = Math.max(1.8, elevY * 1.15)
  const steps = Math.max(5, Math.round(elevY / 0.22))
  const stepH = elevY / steps
  const stepD = run / steps

  // Bottom concrete landing pad
  f.box(0, 0, run + 0.35, width + 0.32, 0.08, 0.82, PALETTE.smoke, 55, layer)

  // Individual non-slip grated steel treads
  for (let i = 0; i < steps; i++) {
    const sy = elevY - (i + 1) * stepH
    const sz = (i + 0.5) * stepD
    f.box(0, sy + stepH - 0.05, sz, width - 0.06, 0.055, stepD + 0.04, PALETTE.iron, 72, layer)
    // Subtle yellow nosing strip on every step!
    f.box(0, sy + stepH - 0.035, sz + stepD * 0.45, width - 0.10, 0.025, 0.04, PALETTE.gold, 13, layer)
  }

  // Twin inclined steel channel stringers + sloped top & mid handrails on both sides
  for (const s of [-1, 1]) {
    const u = s * (width * 0.5)
    const pTop = f.pt(u, elevY - 0.08, 0.02)
    const pBot = f.pt(u, 0.06, run)
    drawDiagonalBrace(stream, pTop[0], pTop[1], pTop[2], pBot[0], pBot[1], pBot[2], 0.14, PALETTE.slate, 3, layer)
    // Sloped top handrail & mid safety rail
    const hTop = f.pt(u, elevY + 1.02, 0.02)
    const hBot = f.pt(u, 1.02, run)
    drawDiagonalBrace(stream, hTop[0], hTop[1], hTop[2], hBot[0], hBot[1], hBot[2], 0.055, PALETTE.gold, 13, layer)
    const mTop = f.pt(u, elevY + 0.54, 0.02)
    const mBot = f.pt(u, 0.54, run)
    drawDiagonalBrace(stream, mTop[0], mTop[1], mTop[2], mBot[0], mBot[1], mBot[2], 0.04, PALETTE.zinc, 3, layer)
    // Vertical handrail stanchions rising from the stringer
    const nStan = Math.max(3, Math.ceil(run / 1.15) + 1)
    for (let k = 0; k < nStan; k++) {
      const t = k / (nStan - 1)
      const sy = elevY * (1 - t) + 0.04 * t
      const sz = run * t
      f.box(u, sy, sz, 0.055, 1.04, 0.055, PALETTE.slate, 3, layer)
    }
  }
}

// ---------------------------------------------------------------------------
// DEDICATED STRUCTURE BUILDERS: COVERED PORCH, OVERHANG / ARCADE, GANGWAY
// ---------------------------------------------------------------------------
function buildStructureGeometry(stream, b) {
  const { style, type: bType, cells, cellMap, exterior, structure, bounds } = b
  const clad = CLADDINGS[style.cladding] || CLADDINGS.timber
  const wallRgb = (PAINT_SWATCHES[style.paint] || PAINT_SWATCHES.chalk).rgb
  const trimRgb = (PAINT_SWATCHES[style.trim] || PAINT_SWATCHES.wood).rgb
  const wallMat = clad.matId
  const storyH = style.storyHeight || 3.6
  const maxFl = style.maxFloors || bType.floors || 1
  const kind = structure.kind
  const elevY = structure.elevY

  if (kind === 'porch') {
    // 1. Raised timber/flagstone porch deck & overhead timber beams
    for (const c of cells) {
      const wx = (c.gx + 0.5) * CELL_SIZE, wz = (c.gz + 0.5) * CELL_SIZE
      const flKey = c.floorOverride || 'timber'
      const flSpec = FLOOR_TYPES[flKey] || FLOOR_TYPES.timber
      const f = stream.frame(wx, 0, wz, 0, 1)
      // Skirt plinth & deck planks
      f.box(0, 0, 0, CELL_SIZE, elevY - 0.05, CELL_SIZE, PALETTE.smoke, 55, 1)
      f.box(0, elevY - 0.05, 0, CELL_SIZE + 0.08, 0.07, CELL_SIZE + 0.08, flSpec.color, flSpec.matId, 1)
      // Overhead eaves ceiling soffit + warm porch pendant (layer 2 so Roof Cutaway reveals porch floor!)
      f.box(0, storyH - 0.22, 0, CELL_SIZE + 0.16, 0.16, CELL_SIZE + 0.16, PALETTE.wood, 57, 2)
      f.cyl(0, storyH - 0.52, 0, 0.18, 0.10, PALETTE.iron, 13, 8, 0.08, 2)
      f.cyl(0, storyH - 0.57, 0, 0.11, 0.07, PALETTE.gold, 74, 8, 0.11, 2)
    }

    // 2. Grounded Corner & Span Pillars
    for (const p of structure.pillars) {
      drawPillar(stream, p.wx, 0, storyH - 0.18, p.wz, 'timber', wallRgb, trimRgb, wallMat, 1)
    }

    // 3. Perimeter Fascia Beams, Timber Balustrades & Entry Steps!
    for (const e of exterior.edges) {
      const theta = Math.atan2(e.dir.dx, e.dir.dz)
      const f = stream.frame(e.wx, 0, e.wz, theta, 1)
      if (!e.touchesBuilding) {
        // Horizontal lintel fascia beam tying the pillars together!
        f.box(0, storyH - 0.34, 0, CELL_SIZE + 0.18, 0.22, 0.22, PALETTE.chalk, 57, 1)
        if (e.hasRailing) {
          drawRailingSpan(f, -CELL_SIZE * 0.5 + 0.10, CELL_SIZE * 0.5 - 0.10, -0.06, elevY, 'balustrade', trimRgb, 1)
        } else if (e.hasSteps) {
          // Open central steps with short flanking return balustrades!
          const sw = Math.min(2.05, CELL_SIZE - 0.65)
          const side = (CELL_SIZE - sw) * 0.5
          if (side > 0.26) {
            drawRailingSpan(f, -CELL_SIZE * 0.5 + 0.10, -sw * 0.5, -0.06, elevY, 'balustrade', trimRgb, 1)
            drawRailingSpan(f, sw * 0.5, CELL_SIZE * 0.5 - 0.10, -0.06, elevY, 'balustrade', trimRgb, 1)
          }
          drawStairFlight(stream, e.wx, e.wz, theta, sw, elevY, 'timber', 1)
        }
      }
    }

    // 4. Crisp Pitched / Shed Porch Roof (layer 2!)
    const rw = bounds.w + 0.45, rd = bounds.d + 0.45
    const ridgeAlongX = bounds.w >= bounds.d
    const span = ridgeAlongX ? rd : rw
    const len = ridgeAlongX ? rw : rd
    const rise = Math.min(1.65, span * 0.24)
    const rf = stream.frame(bounds.cx, storyH - 0.06, bounds.cz, ridgeAlongX ? 0 : PI / 2, 2)
    const hw = len * 0.5, hd = span * 0.5
    const L0 = rf.pt(-hw, 0, -hd), L1 = rf.pt(hw, 0, -hd)
    const R0 = rf.pt(-hw, 0, hd),  R1 = rf.pt(hw, 0, hd)
    const T0 = rf.pt(-hw, rise, 0), T1 = rf.pt(hw, rise, 0)
    stream.quad(L0, T0, T1, L1, PALETTE.slate, 13, 2)
    stream.quad(R1, T1, T0, R0, tint(PALETTE.slate, 0.92), 13, 2)
    stream.tri(L0, R0, T0, PALETTE.chalk, 57, 2)
    stream.tri(R1, L1, T1, PALETTE.chalk, 57, 2)
    rf.box(0, rise - 0.04, 0, len + 0.10, 0.14, 0.18, PALETTE.tar, 13, 2)
    return
  }

  if (kind === 'overhang') {
    const effFloors = Math.max(2, maxFl)
    const topY = effFloors * storyH
    const ovRoof = style.roof || 'flat'
    // 1. Open Sheltered Colonnade Ground Floor + Transfer Slab + Upper Floor Slabs
    for (const c of cells) {
      const wx = (c.gx + 0.5) * CELL_SIZE, wz = (c.gz + 0.5) * CELL_SIZE
      const flKey = c.floorOverride || 'stone_flag'
      const flSpec = FLOOR_TYPES[flKey] || FLOOR_TYPES.stone_flag
      const f = stream.frame(wx, 0, wz, 0, 1)
      // Paved colonnade ground deck
      f.box(0, 0, 0, CELL_SIZE, 0.06, CELL_SIZE, flSpec.color, flSpec.matId, 1)
      // Heavy underside structural transfer soffit at y = storyH (supports overhanging 2F!)
      f.box(0, storyH - 0.24, 0, CELL_SIZE + 0.10, 0.26, CELL_SIZE + 0.10, PALETTE.smoke, 55, 1)
      // Recessed soffit downlight illuminating the covered arcade below!
      f.box(0, storyH - 0.28, 0, 0.65, 0.04, 0.65, PALETTE.gold, 74, 1)
      // Intermediate slabs for 3F+
      for (let fl = 2; fl < effFloors; fl++) {
        f.box(0, fl * storyH - 0.14, 0, CELL_SIZE - 0.08, 0.14, CELL_SIZE - 0.08, PALETTE.tar, 3, 2)
      }
      // Roof eaves rim (layer 2)
      const rf = stream.frame(wx, topY, wz, 0, 2)
      rf.box(0, 0, 0, CELL_SIZE + 0.18, 0.22, CELL_SIZE + 0.18, PALETTE.tar, 13, 2)
      if (ovRoof === 'flat' || ovRoof === 'canopy') {
        for (const d of [{ dx: 0, dz: -1 }, { dx: 1, dz: 0 }, { dx: 0, dz: 1 }, { dx: -1, dz: 0 }]) {
          if (!cellMap.has(keyOf(c.gx + d.dx, c.gz + d.dz))) {
            const isH = d.dz !== 0
            rf.box(d.dx * (CELL_SIZE * 0.5 - 0.1), 0.22, d.dz * (CELL_SIZE * 0.5 - 0.1),
              isH ? CELL_SIZE + 0.14 : 0.22, 0.42, isH ? 0.22 : CELL_SIZE + 0.14, PALETTE.iron, 13, 2)
          }
        }
      }
    }
    if (ovRoof === 'gable' || ovRoof === 'hip' || ovRoof === 'aframe') {
      const rw = bounds.w + 0.45, rd = bounds.d + 0.45
      const ridgeAlongX = bounds.w >= bounds.d
      const span = ridgeAlongX ? rd : rw, len = ridgeAlongX ? rw : rd
      const rise = Math.min(4.2, span * (ovRoof === 'aframe' ? 0.6 : 0.36))
      const rf = stream.frame(bounds.cx, topY + 0.22, bounds.cz, ridgeAlongX ? 0 : PI / 2, 2)
      const hw = len * 0.5, hd = span * 0.5
      const L0 = rf.pt(-hw, 0, -hd), L1 = rf.pt(hw, 0, -hd)
      const R0 = rf.pt(-hw, 0, hd),  R1 = rf.pt(hw, 0, hd)
      const T0 = rf.pt(-hw, rise, 0), T1 = rf.pt(hw, rise, 0)
      stream.quad(L0, T0, T1, L1, PALETTE.slate, 13, 2)
      stream.quad(R1, T1, T0, R0, tint(PALETTE.slate, 0.92), 13, 2)
      stream.tri(L0, R0, T0, wallRgb, wallMat, 2)
      stream.tri(R1, L1, T1, wallRgb, wallMat, 2)
      rf.box(0, rise - 0.05, 0, len + 0.10, 0.16, 0.20, PALETTE.tar, 13, 2)
    }

    // 2. Grounded Heavy Colonnade Pillars supporting the overhang!
    for (const p of structure.pillars) {
      drawPillar(stream, p.wx, 0, storyH - 0.22, p.wz, 'column', wallRgb, trimRgb, wallMat, 1)
    }

    // 3. Perimeter Transfer Fascia Beams, Optional Water-Drop Railings & Upper Overhanging Facades!
    const wallT = 0.28
    for (let i = 0; i < exterior.edges.length; i++) {
      const e = exterior.edges[i]
      const theta = Math.atan2(e.dir.dx, e.dir.dz)
      const f = stream.frame(e.wx, 0, e.wz, theta, 1)
      if (!e.touchesBuilding) {
        // Horizontal structural transfer lintel beam between columns + diagonal knee-braces!
        f.box(0, storyH - 0.36, -0.02, CELL_SIZE + 0.14, 0.28, 0.32, PALETTE.iron, 3, 1)
        for (const s of [-1, 1]) {
          const pCol = f.pt(s * (CELL_SIZE * 0.5 - 0.14), storyH - 0.92, -0.02)
          const pBeam = f.pt(s * (CELL_SIZE * 0.5 - 0.68), storyH - 0.34, -0.02)
          drawDiagonalBrace(stream, pCol[0], pCol[1], pCol[2], pBeam[0], pBeam[1], pBeam[2], 0.11, PALETTE.slate, 3, 1)
        }
        if (e.hasRailing) {
          drawRailingSpan(f, -CELL_SIZE * 0.5 + 0.18, CELL_SIZE * 0.5 - 0.18, -0.04, 0.06, 'iron', trimRgb, 1)
        }
      }

      // Upper enclosed storeys (fl = 1 .. effFloors - 1) sitting cleanly atop the colonnade!
      for (let fl = 1; fl < effFloors; fl++) {
        const baseY = fl * storyH
        f.box(0, baseY - 0.08, 0.05, CELL_SIZE, 0.16, 0.16, PALETTE.iron, 3, 1)
        if (e.touchesBuilding && e.neighborFloors >= fl + 1) {
          f.box(0, baseY, -wallT * 0.5, CELL_SIZE, storyH, wallT, tint(wallRgb, 0.86), wallMat, 1)
        } else {
          const ww = 1.56, wh = 1.52, wy = baseY + 1.0
          const side = (CELL_SIZE - ww) * 0.5
          f.box(0, baseY, -wallT * 0.5, CELL_SIZE, 1.0, wallT, wallRgb, wallMat, 1)
          f.box(0, wy + wh, -wallT * 0.5, CELL_SIZE, storyH - (1.0 + wh), wallT, wallRgb, wallMat, 1)
          f.box(-(ww * 0.5 + side * 0.5), wy, -wallT * 0.5, side, wh, wallT, wallRgb, wallMat, 1)
          f.box((ww * 0.5 + side * 0.5), wy, -wallT * 0.5, side, wh, wallT, wallRgb, wallMat, 1)
          const lit = ((e.gx * 7 + e.gz * 13 + fl * 5) % 3) === 0
          f.box(0, wy + 0.05, -0.04, ww - 0.10, wh - 0.10, 0.08, lit ? PALETTE.gold : PALETTE.glass, lit ? 74 : 59, 1)
          f.box(0, wy - 0.05, 0.06, ww + 0.12, 0.08, 0.18, PALETTE.smoke, 13, 1)
          // Iron balcony with corbels on exposed front faces!
          if (!e.touchesBuilding && (i % 2 === 0)) {
            f.box(0, baseY + 0.04, 0.44, CELL_SIZE - 0.34, 0.14, 0.88, PALETTE.slate, 13, 1)
            for (const s of [-1, 1]) {
              const bA = f.pt(s * (CELL_SIZE * 0.34), baseY - 0.54, 0.02)
              const bB = f.pt(s * (CELL_SIZE * 0.34), baseY + 0.05, 0.80)
              drawDiagonalBrace(stream, bA[0], bA[1], bA[2], bB[0], bB[1], bB[2], 0.075, PALETTE.iron, 3, 1)
            }
            const bHalf = (CELL_SIZE - 0.38) * 0.5
            drawRailingSpan(f, -bHalf, bHalf, 0.84, baseY + 0.16, 'iron', trimRgb, 1)
            for (const s of [-1, 1]) {
              const sf = f.local(s * bHalf, 0, 0.44, s * PI * 0.5, 1)
              drawRailingSpan(sf, -0.40, 0.40, 0, baseY + 0.16, 'iron', trimRgb, 1)
            }
          }
        }
      }
    }
    return
  }

  if (kind === 'gangway') {
    // 1. Elevated Steel Grating Walkway Deck & I-Beam Under-Frame!
    for (const c of cells) {
      const wx = (c.gx + 0.5) * CELL_SIZE, wz = (c.gz + 0.5) * CELL_SIZE
      const flKey = c.floorOverride || 'iron_deck'
      const flSpec = FLOOR_TYPES[flKey] || FLOOR_TYPES.iron_deck
      const f = stream.frame(wx, 0, wz, 0, 1)
      // Structural steel sub-frame stringers + anti-slip grated deck plate
      f.box(0, elevY - 0.22, 0, CELL_SIZE + 0.06, 0.16, CELL_SIZE + 0.06, PALETTE.slate, 3, 1)
      f.box(0, elevY - 0.06, 0, CELL_SIZE + 0.04, 0.06, CELL_SIZE + 0.04, flSpec.color, flSpec.matId, 1)
      // Cross floor ribs
      for (const rz of [-1.0, 0, 1.0]) f.box(0, elevY - 0.28, rz, CELL_SIZE, 0.09, 0.11, PALETTE.iron, 3, 1)
    }

    // 2. Grounded Steel Trestle Pillars (skipping active road lanes w/ cantilever braces!)
    for (const p of structure.pillars) {
      if (p.grounded) {
        drawPillar(stream, p.wx, 0, elevY - 0.18, p.wz, 'trestle', wallRgb, trimRgb, 3, 1)
      }
    }

    // 3. Structural Steel Diagonal X-Bracing between tall trestle pillars!
    for (const br of structure.braces || []) {
      const a = br.a, b2 = br.b
      drawDiagonalBrace(stream, a.wx, 0.35, a.wz, b2.wx, elevY - 0.32, b2.wz, 0.075, PALETTE.slate, 3, 1)
      drawDiagonalBrace(stream, b2.wx, 0.35, b2.wz, a.wx, elevY - 0.32, a.wz, 0.075, PALETTE.slate, 3, 1)
      // Horizontal mid-tie strut
      drawDiagonalBrace(stream, a.wx, elevY * 0.5, a.wz, b2.wx, elevY * 0.5, b2.wz, 0.08, PALETTE.iron, 3, 1)
    }

    // 4. Perimeter Safety Railings (w/ Yellow Toe-Boards), Building Door Links & Steel Access Stairs!
    for (const e of exterior.edges) {
      const theta = Math.atan2(e.dir.dx, e.dir.dz)
      const f = stream.frame(e.wx, 0, e.wz, theta, 1)
      // Outer channel fascia edge beam + subtle safety stripe
      f.box(0, elevY - 0.24, 0.03, CELL_SIZE + 0.08, 0.24, 0.10, PALETTE.iron, 3, 1)

      if (e.hasRailing) {
        drawRailingSpan(f, -CELL_SIZE * 0.5 + 0.04, CELL_SIZE * 0.5 - 0.04, 0.02, elevY, 'industrial', trimRgb, 1)
      } else if (e.hasStairs) {
        // Leave clear stair opening & flank with short safety guard returns!
        const sw = 1.65
        const side = (CELL_SIZE - sw) * 0.5
        if (side > 0.18) {
          drawRailingSpan(f, -CELL_SIZE * 0.5 + 0.04, -sw * 0.5, 0.02, elevY, 'industrial', trimRgb, 1)
          drawRailingSpan(f, sw * 0.5, CELL_SIZE * 0.5 - 0.04, 0.02, elevY, 'industrial', trimRgb, 1)
        }
        drawStairFlight(stream, e.wx, e.wz, theta, sw, elevY, 'industrial', 1)
      } else if (e.connectsBuilding) {
        // Flush against the host building wall — no stub side guards needed along the solid wall face!
      }
    }
  }
}

// ---------------------------------------------------------------------------
// BUILDING WFC GEOMETRY BUILDER
// ---------------------------------------------------------------------------
function buildBuildingGeometry(stream, b, assetCache) {
  if (b.structure) {
    buildStructureGeometry(stream, b)
    return
  }
  const { style, type: bType, cells, cellMap, exterior, rooms, partitions, bounds } = b
  const clad = CLADDINGS[style.cladding] || CLADDINGS.brick
  const wallRgb = (PAINT_SWATCHES[style.paint] || PAINT_SWATCHES.chalk).rgb
  const trimRgb = (PAINT_SWATCHES[style.trim] || PAINT_SWATCHES.brine).rgb
  const wallMat = clad.matId
  const storyH = style.storyHeight || 3.6
  const totalH = (c) => (c.floors || bType.floors || 1) * storyH

  // 1. FLOORS & CEILINGS (per cell, using each cell's Room Type finish! Skipped on sealed non-accessible fillers!)
  if (!bType.nonAccessible) for (const c of cells) {
    const wx = (c.gx + 0.5) * CELL_SIZE
    const wz = (c.gz + 0.5) * CELL_SIZE
    const room = rooms.find(r => r.id === c.roomId)
    const rSpec = room ? room.spec : null
    const flKey = c.floorOverride || (rSpec ? rSpec.floor : 'concrete')
    const flSpec = FLOOR_TYPES[flKey] || FLOOR_TYPES.concrete
    const f = stream.frame(wx, 0, wz, 0, 1)

    // Base plinth / floor slab
    f.box(0, 0, 0, CELL_SIZE, 0.06, CELL_SIZE, flSpec.color, flSpec.matId, 1)

    // Checker tiles or carpet runner detail
    if (flKey === 'checker_tile') {
      for (let ix = 0; ix < 2; ix++) for (let iz = 0; iz < 2; iz++) {
        const col = (ix + iz) % 2 === 0 ? PALETTE.cream : tint(trimRgb, 0.72)
        f.box((ix - 0.5) * 1.46, 0.062, (iz - 0.5) * 1.46, 1.42, 0.015, 1.42, col, 13, 1)
      }
    } else if (flKey === 'carpet_runner') {
      f.box(0, 0.062, 0, CELL_SIZE - 0.35, 0.015, CELL_SIZE - 0.35, tint(trimRgb, 0.78), 13, 1)
    } else if (flKey === 'workshop_stripe') {
      f.box(0, 0.062, 0, 0.14, 0.015, CELL_SIZE - 0.2, PALETTE.gold, 13, 1)
    }

    // Ceiling & hanging fluorescent / pendant light (put on layer 2 so Roof Cutaway hides ceiling cleanly!)
    // Seat intermediate floor slabs at fl * storyH on layer 1 (clipped cleanly by uCutY!),
    // and top ceiling + lamps at H - 0.14 on layer 2!
    const H = totalH(c)
    const floors = c.floors || bType.floors || 1
    for (let fl = 1; fl < floors; fl++) {
      f.box(0, fl * storyH - 0.14, 0, CELL_SIZE - 0.08, 0.14, CELL_SIZE - 0.08, PALETTE.tar, 3, 2)
    }
    // Exposed joists / steel truss on ground ceiling (layer 2)
    if (rSpec?.ceiling === 'timber_joists' || rSpec?.ceiling === 'steel_truss' || rSpec?.ceiling === 'gantry_hoist') {
      const bCol = rSpec.ceiling === 'timber_joists' ? PALETTE.wood : PALETTE.slate
      f.box(0, storyH - 0.30, 0, CELL_SIZE, 0.16, 0.16, bCol, 13, 2)
    }
    // Ceiling lamp fixture (glowing!)
    const lightCol = [PALETTE.blue, PALETTE.rose, PALETTE.mint, PALETTE.gold][rSpec?.lightTone ?? 2]
    if (rSpec?.light === 'pendant') {
      f.cyl(0, storyH - 0.62, 0, 0.24, 0.12, PALETTE.iron, 13, 8, 0.08, 2)
      f.cyl(0, storyH - 0.67, 0, 0.14, 0.08, lightCol, 74, 8, 0.14, 2)
    } else {
      f.box(0, storyH - 0.22, 0, 1.5, 0.07, 0.20, PALETTE.tar, 13, 2)
      f.box(0, storyH - 0.26, 0, 1.35, 0.04, 0.10, lightCol, 74, 2)
    }
  }

  // 2. EXTERIOR WFC FACADE WALLS (Doors, Shopfronts, Windows, Shutters, Awnings, Balconies, Neon Signs)
  const wallT = 0.28
  for (const e of exterior.edges) {
    const H = totalH(e.cell)
    const floors = e.cell.floors || bType.floors || 1
    // Local frame: centered on outer edge, +Z points OUTWARD from building, +X runs along facade!
    const theta = Math.atan2(e.dir.dx, e.dir.dz)
    const f = stream.frame(e.wx, 0, e.wz, theta, 1)

    // Helper for solid wall strip
    const solidWall = (u, y0, w, h, col = wallRgb, mat = wallMat) => {
      if (w < 0.04 || h < 0.04) return
      f.box(u, y0, -wallT * 0.5, w, h, wallT, col, mat, 1)
    }

    // Emit corner pilasters ONLY at real exterior building corners (not between collinear 3m segments!)
    // Local +X in world is (cos(theta), -sin(theta)) = (e.dir.dz, -e.dir.dx)
    const tx = e.dir.dz, tz = -e.dir.dx
    const hasLeftSameWall = cellMap.has(keyOf(e.gx - tx, e.gz - tz)) && !cellMap.has(keyOf(e.gx - tx + e.dir.dx, e.gz - tz + e.dir.dz))
    const hasRightSameWall = cellMap.has(keyOf(e.gx + tx, e.gz + tz)) && !cellMap.has(keyOf(e.gx + tx + e.dir.dx, e.gz + tz + e.dir.dz))
    if (!hasLeftSameWall) f.box(-CELL_SIZE * 0.5 + 0.09, 0, 0.02, 0.18, H, 0.12, PALETTE.tar, 3, 1)
    if (!hasRightSameWall) f.box(CELL_SIZE * 0.5 - 0.09, 0, 0.02, 0.18, H, 0.12, PALETTE.tar, 3, 1)

    // Ground floor module (y: 0 -> storyH)
    if (e.module === 'party_wall') {
      solidWall(0, 0, CELL_SIZE, H, tint(wallRgb, 0.85), wallMat)
    } else if (e.hasDoor) {
      const dw = e.doorWidth || 2.1
      const dh = Math.min(2.75, storyH - 0.45)
      const side = (CELL_SIZE - dw) * 0.5
      solidWall(-(dw * 0.5 + side * 0.5), 0, side, storyH)
      solidWall((dw * 0.5 + side * 0.5), 0, side, storyH)
      solidWall(0, dh, dw, storyH - dh)
      // Door jambs, threshold & illuminated lintel
      for (const s of [-1, 1]) f.box(s * (dw * 0.5 + 0.06), 0, 0, 0.12, dh, 0.36, trimRgb, 13, 1)
      f.box(0, dh, 0.12, dw + 0.38, 0.18, 0.55, PALETTE.tar, 13, 1)
      const glow = PALETTE[style.signTone] || PALETTE.mint
      f.box(0, dh + 0.03, 0.39, dw * 0.72, 0.08, 0.06, glow, 74, 1)
      // Entrance canopy / porch (grounded pillars, brackets, steps & balustrades — NEVER floating!)
      if (e.module === 'chapel_porch') {
        const pDepth = 1.48, pWidth = 2.75, deckH = 0.24
        // Raised stone porch deck + front entry steps
        f.box(0, 0, pDepth * 0.5, pWidth, deckH, pDepth, PALETTE.smoke, 55, 1)
        // 2 outer grounded pillars + 2 inner wall-engaged pilasters
        for (const s of [-1, 1]) {
          const pOut = f.pt(s * (pWidth * 0.5 - 0.14), 0, pDepth - 0.14)
          drawPillar(stream, pOut[0], 0, 2.86, pOut[2], 'timber', wallRgb, trimRgb, wallMat, 1)
          f.box(s * (pWidth * 0.5 - 0.14), deckH, 0.10, 0.20, 2.62, 0.20, PALETTE.wood, 57, 1)
          // Side balustrades on left & right of porch!
          const sf = f.local(s * (pWidth * 0.5 - 0.14), 0, pDepth * 0.5, s * PI * 0.5, 1)
          drawRailingSpan(sf, -pDepth * 0.5 + 0.16, pDepth * 0.5 - 0.16, 0, deckH, 'balustrade', trimRgb, 1)
        }
        // Overhead beam & pitched gable portico roof (layer 2!)
        f.box(0, 2.82, pDepth * 0.5, pWidth + 0.12, 0.18, pDepth + 0.10, PALETTE.wood, 13, 1)
        const prf = f.local(0, 2.98, pDepth * 0.5, 0, 2)
        const hw2 = (pWidth + 0.30) * 0.5, hd2 = (pDepth + 0.25) * 0.5, prise = 0.72
        stream.quad(prf.pt(-hw2, 0, -hd2), prf.pt(0, prise, -hd2), prf.pt(0, prise, hd2), prf.pt(-hw2, 0, hd2), PALETTE.slate, 13, 2)
        stream.quad(prf.pt(hw2, 0, hd2), prf.pt(0, prise, hd2), prf.pt(0, prise, -hd2), prf.pt(hw2, 0, -hd2), tint(PALETTE.slate, 0.92), 13, 2)
        stream.tri(prf.pt(-hw2, 0, hd2), prf.pt(hw2, 0, hd2), prf.pt(0, prise, hd2), PALETTE.chalk, 57, 2)
        // Front entry steps!
        const stPt = f.pt(0, 0, pDepth)
        drawStairFlight(stream, stPt[0], stPt[2], theta, 1.85, deckH, 'stone', 1)
      } else if (e.hasAutoPorch) {
        // Automatic grounded residential front porch (raised timber deck, pillars, balustrades, steps & shed roof!)
        const pDepth = 1.38, pWidth = 2.84, deckH = 0.24
        f.box(0, 0, pDepth * 0.5, pWidth, deckH - 0.04, pDepth, PALETTE.smoke, 55, 1)
        f.box(0, deckH - 0.04, pDepth * 0.5, pWidth + 0.06, 0.06, pDepth + 0.06, PALETTE.wood, 57, 1)
        for (const s of [-1, 1]) {
          const pOut = f.pt(s * (pWidth * 0.5 - 0.14), 0, pDepth - 0.14)
          drawPillar(stream, pOut[0], 0, 2.72, pOut[2], 'timber', wallRgb, trimRgb, wallMat, 1)
          f.box(s * (pWidth * 0.5 - 0.14), deckH, 0.08, 0.16, 2.48, 0.16, PALETTE.chalk, 57, 1)
          const sf = f.local(s * (pWidth * 0.5 - 0.14), 0, pDepth * 0.5, s * PI * 0.5, 1)
          drawRailingSpan(sf, -pDepth * 0.5 + 0.14, pDepth * 0.5 - 0.14, 0, deckH, 'balustrade', trimRgb, 1)
        }
        // Short front return railings flanking the steps!
        drawRailingSpan(f, -pWidth * 0.5 + 0.14, -0.82, pDepth - 0.14, deckH, 'balustrade', trimRgb, 1)
        drawRailingSpan(f, 0.82, pWidth * 0.5 - 0.14, pDepth - 0.14, deckH, 'balustrade', trimRgb, 1)
        // Header beam & sloped porch roof (layer 2!)
        f.box(0, 2.66, pDepth - 0.14, pWidth + 0.10, 0.16, 0.18, PALETTE.chalk, 57, 1)
        const prf = f.local(0, 2.80, pDepth * 0.5, 0, 2)
        const hw2 = (pWidth + 0.24) * 0.5, hd2 = (pDepth + 0.22) * 0.5
        stream.quad(prf.pt(-hw2, 0.36, -hd2), prf.pt(hw2, 0.36, -hd2), prf.pt(hw2, 0, hd2), prf.pt(-hw2, 0, hd2), PALETTE.slate, 13, 2)
        prf.box(0, 0.02, 0, pWidth + 0.18, 0.10, pDepth + 0.14, PALETTE.wood, 57, 2)
        // Front wooden entry steps!
        const stPt = f.pt(0, 0, pDepth)
        drawStairFlight(stream, stPt[0], stPt[2], theta, 1.56, deckH, 'timber', 1)
      } else if (e.module === 'shopfront_door') {
        // Paved concrete entrance threshold landing bridging storefront door cleanly to the sidewalk!
        f.box(0, 0, 0.34, CELL_SIZE - 0.14, 0.08, 0.68, [0.44, 0.46, 0.50], 13, 1)
        if (!e.suppressCanopy) {
          const cDepth = bType.verandah ? 1.55 : 1.15
          f.box(0, 2.92, cDepth * 0.5, CELL_SIZE + 0.1, 0.22, cDepth, PALETTE.cream, 13, 1)
          f.box(0, 2.98, cDepth, CELL_SIZE, 0.09, 0.08, glow, 74, 1)
          if (bType.verandah) {
            // Grounded verandah columns supporting deep diner/hotel canopy!
            for (const s of [-1, 1]) {
              const pOut = f.pt(s * (CELL_SIZE * 0.5 - 0.16), 0, cDepth - 0.14)
              drawPillar(stream, pOut[0], 0, 2.92, pOut[2], 'trestle', wallRgb, trimRgb, 3, 1)
            }
          } else {
            // Diagonal steel tension tie-rods + lower corbel struts anchoring canopy to facade!
            for (const s of [-1, 1]) {
              const wTop = f.pt(s * (CELL_SIZE * 0.42), 3.48, 0.02)
              const cOut = f.pt(s * (CELL_SIZE * 0.42), 3.08, cDepth - 0.08)
              drawDiagonalBrace(stream, wTop[0], wTop[1], wTop[2], cOut[0], cOut[1], cOut[2], 0.045, PALETTE.iron, 3, 1)
              const wBot = f.pt(s * (CELL_SIZE * 0.42), 2.48, 0.02)
              const cUnd = f.pt(s * (CELL_SIZE * 0.42), 2.92, cDepth * 0.62)
              drawDiagonalBrace(stream, wBot[0], wBot[1], wBot[2], cUnd[0], cUnd[1], cUnd[2], 0.055, PALETTE.tar, 3, 1)
            }
          }
        }
      }
      // Projecting Neon Blade / Fascia Sign (mounted cleanly above any entrance canopy roof!)
      if (e.hasSign && style.signText) {
        const signCol = PALETTE[style.signTone] || PALETTE.rose
        const canopyClearY = e.hasCanopy ? 3.16 : 2.96
        f.box(0, canopyClearY, 0.24, Math.min(2.7, CELL_SIZE - 0.2), 0.54, 0.22, PALETTE.ink, 13, 1)
        f.box(0, canopyClearY + 0.08, 0.36, Math.min(2.4, CELL_SIZE - 0.45), 0.36, 0.05, signCol, 74, 1)
        // Projecting vertical blade bracket (mounted clear above the canopy slab!)
        const bx = CELL_SIZE * 0.42
        const bladeY = e.hasCanopy ? 3.20 : 2.95
        const bladeH = floors >= 2 ? 1.85 : 1.18
        f.box(bx, bladeY, 0.84, 0.20, bladeH, 0.88, PALETTE.ink, 13, 1)
        f.box(bx, bladeY + 0.10, 0.88, 0.24, bladeH - 0.22, 0.70, signCol, 74, 1)
      }
    } else if (e.module === 'shopfront_window' || e.module === 'shopfront_glazing') {
      // Wide shopfront vitrine glazing!
      solidWall(0, 0, CELL_SIZE, 0.72, tint(trimRgb, 0.8), 54)
      solidWall(0, 2.75, CELL_SIZE, storyH - 2.75)
      solidWall(-CELL_SIZE * 0.45, 0.72, 0.30, 2.03)
      solidWall(CELL_SIZE * 0.45, 0.72, 0.30, 2.03)
      // Glazed pane + mullions
      f.box(0, 0.72, -0.06, CELL_SIZE - 0.56, 2.03, 0.08, PALETTE.glass, 59, 1)
      f.box(0, 0.72, 0.02, 0.09, 2.03, 0.12, PALETTE.tar, 13, 1)
      f.box(0, 0.68, 0.06, CELL_SIZE - 0.45, 0.10, 0.22, PALETTE.zinc, 13, 1)
      // Striped shop awning with real diagonal iron brackets or verandah columns!
      if (e.hasAwning) {
        const awDepth = bType.verandah ? 1.55 : 1.05
        const awF = f.local(0, 2.72, awDepth * 0.5, 0, 1)
        awF.box(0, 0, 0, CELL_SIZE - 0.12, 0.14, awDepth, trimRgb, 13, 1)
        awF.box(0, -0.14, awDepth * 0.48, CELL_SIZE - 0.12, 0.18, 0.06, PALETTE.cream, 13, 1)
        if (bType.verandah) {
          for (const s of [-1, 1]) {
            const pOut = f.pt(s * (CELL_SIZE * 0.5 - 0.16), 0, awDepth - 0.14)
            drawPillar(stream, pOut[0], 0, 2.72, pOut[2], 'trestle', wallRgb, trimRgb, 3, 1)
          }
        } else {
          for (const s of [-1, 1]) {
            const wBot = f.pt(s * (CELL_SIZE * 0.42), 2.18, 0.02)
            const aOut = f.pt(s * (CELL_SIZE * 0.42), 2.72, awDepth * 0.78)
            drawDiagonalBrace(stream, wBot[0], wBot[1], wBot[2], aOut[0], aOut[1], aOut[2], 0.05, PALETTE.tar, 3, 1)
          }
        }
      }
    } else if (e.module === 'roller_shutter') {
      solidWall(-CELL_SIZE * 0.44, 0, 0.36, storyH)
      solidWall(CELL_SIZE * 0.44, 0, 0.36, storyH)
      const hasHighClerestory = bType.industrial && storyH >= 4.4
      if (hasHighClerestory) {
        const ch = 0.92, cy = storyH - ch - 0.24
        solidWall(0, 3.05, CELL_SIZE, Math.max(0.05, cy - 3.05))
        solidWall(0, cy + ch, CELL_SIZE, storyH - (cy + ch))
        // High clerestory ribbon continuing right over the roller shutter bay!
        const litC = ((e.gx * 5 + e.gz * 11) % 3) !== 0
        f.box(0, cy + 0.04, -0.04, CELL_SIZE - 0.14, ch - 0.08, 0.08, litC ? PALETTE.gold : PALETTE.glass, litC ? 74 : 59, 1)
        f.box(0, cy - 0.04, 0.05, CELL_SIZE, 0.08, 0.20, PALETTE.iron, 3, 1)
        f.box(0, cy + ch, 0.05, CELL_SIZE, 0.08, 0.20, PALETTE.tar, 3, 1)
        for (const mx of [-1.10, -0.55, 0, 0.55, 1.10])
          f.box(mx, cy, 0.02, 0.055, ch, 0.10, PALETTE.tar, 3, 1)
        f.box(0, cy + ch * 0.5, 0.02, CELL_SIZE - 0.10, 0.045, 0.09, PALETTE.tar, 3, 1)
      } else {
        solidWall(0, 3.05, CELL_SIZE, storyH - 3.05)
      }
      f.box(0, 0.05, -0.04, CELL_SIZE - 0.68, 3.0, 0.14, trimRgb, 56, 1)
      for (let ry = 0.35; ry < 2.9; ry += 0.32)
        f.box(0, ry, 0.05, CELL_SIZE - 0.72, 0.05, 0.06, PALETTE.ink, 3, 1)
      f.box(0, 2.95, 0.16, CELL_SIZE - 0.52, 0.24, 0.38, PALETTE.slate, 13, 1)
      f.box(0, 3.02, 0.36, 1.1, 0.09, 0.07, PALETTE.gold, 74, 1)
    } else if (e.module === 'chapel_arch') {
      solidWall(0, 0, CELL_SIZE, 1.15)
      solidWall(0, 3.45, CELL_SIZE, storyH - 3.45)
      for (const s of [-1, 1]) solidWall(s * 1.05, 1.15, 0.90, 2.30)
      // Glowing stained glass lancet
      f.box(0, 1.15, -0.05, 1.18, 2.30, 0.08, PALETTE.rose, 74, 1)
      f.box(0, 1.15, 0.03, 0.08, 2.30, 0.12, PALETTE.tar, 13, 1)
      f.box(0, 2.15, 0.03, 1.22, 0.08, 0.12, PALETTE.tar, 13, 1)
    } else if (e.module === 'sealed_shutter') {
      // Non-accessible sealed high-street shopfront with drawn corrugated steel shutters & weathered fascia!
      solidWall(-CELL_SIZE * 0.44, 0, 0.36, storyH)
      solidWall(CELL_SIZE * 0.44, 0, 0.36, storyH)
      solidWall(0, 2.75, CELL_SIZE, storyH - 2.75)
      solidWall(0, 0, CELL_SIZE, 0.20, PALETTE.smoke, 55)
      f.box(0, 0.20, -0.04, CELL_SIZE - 0.68, 2.55, 0.14, tint(PALETTE.slate, 0.92), 56, 1)
      for (let ry = 0.45; ry < 2.65; ry += 0.28)
        f.box(0, ry, 0.04, CELL_SIZE - 0.72, 0.045, 0.06, PALETTE.ink, 3, 1)
      f.box(0, 2.75, 0.14, CELL_SIZE - 0.14, 0.46, 0.24, tint(trimRgb, 0.78), 13, 1)
      f.box(0, 2.72, 0.18, CELL_SIZE - 0.10, 0.07, 0.28, PALETTE.tar, 3, 1)
    } else if (e.module === 'sealed_door') {
      // Non-accessible locked/boarded recessed doorway (solid masonry backing — zero interior!)
      const dw = 1.28, dh = 2.38
      const side = (CELL_SIZE - dw) * 0.5
      solidWall(-(dw * 0.5 + side * 0.5), 0, side, storyH)
      solidWall((dw * 0.5 + side * 0.5), 0, side, storyH)
      solidWall(0, dh, dw, storyH - dh)
      f.box(0, 0, -0.08, dw, dh, 0.16, tint(bType.industrial ? PALETTE.iron : PALETTE.wood, 0.78), bType.industrial ? 3 : 57, 1)
      f.box(0, dh - 0.34, 0.02, dw - 0.14, 0.26, 0.06, PALETTE.glass, 59, 1)
      f.box(0, dh, 0.06, dw + 0.28, 0.16, 0.22, PALETTE.smoke, 55, 1)
      f.box(0, 0, 0.12, dw + 0.14, 0.14, 0.32, PALETTE.smoke, 55, 1)
      f.box(0, 1.15, 0.04, dw + 0.08, 0.14, 0.06, PALETTE.ochre, 57, 1)
    } else if (e.module === 'blank_service') {
      solidWall(0, 0, CELL_SIZE, storyH)
      if (e.hasCondenser) {
        f.box(0, 1.65, 0.22, 0.85, 0.68, 0.40, PALETTE.zinc, 13, 1)
        f.box(0, 1.78, 0.44, 0.42, 0.42, 0.04, PALETTE.ink, 13, 1)
      }
    } else if (e.module === 'factory_window') {
      // Continuous high clerestory factory/workshop ribbon windows running directly below the roof eaves!
      const wh = Math.min(1.16, Math.max(0.86, storyH * 0.24))
      const wy = Math.max(2.15, storyH - wh - 0.24)
      const ww = CELL_SIZE - 0.12
      solidWall(0, 0, CELL_SIZE, wy)
      solidWall(0, wy + wh, CELL_SIZE, storyH - (wy + wh))
      for (const s of [-1, 1]) solidWall(s * (CELL_SIZE * 0.5 - 0.03), wy, 0.06, wh)
      const lit = ((e.gx * 7 + e.gz * 13) % 3) !== 0
      // Wired factory glass / warm overhead workshop glow
      f.box(0, wy + 0.04, -0.04, ww, wh - 0.08, 0.08, lit ? PALETTE.gold : PALETTE.glass, lit ? 74 : 59, 1)
      // Continuous steel drip cill + eaves lintel band
      f.box(0, wy - 0.05, 0.05, CELL_SIZE, 0.09, 0.22, PALETTE.iron, 3, 1)
      f.box(0, wy + wh, 0.05, CELL_SIZE, 0.09, 0.22, PALETTE.tar, 3, 1)
      // Crittall steel industrial glazing mullions (5 vertical bars + horizontal transom)
      for (const mx of [-1.12, -0.56, 0, 0.56, 1.12])
        f.box(mx, wy, 0.02, 0.055, wh, 0.10, PALETTE.tar, 3, 1)
      f.box(0, wy + wh * 0.50, 0.02, ww, 0.048, 0.09, PALETTE.tar, 3, 1)
    } else {
      // Standard sash / bay / louvre window wall
      const wy = 1.05
      const wh = 1.48
      const ww = e.module === 'bay_window' ? 1.95 : 1.55
      const side = (CELL_SIZE - ww) * 0.5
      solidWall(0, 0, CELL_SIZE, wy)
      solidWall(0, wy + wh, CELL_SIZE, storyH - (wy + wh))
      solidWall(-(ww * 0.5 + side * 0.5), wy, side, wh)
      solidWall((ww * 0.5 + side * 0.5), wy, side, wh)
      const proj = e.module === 'bay_window' ? 0.34 : 0.0
      if (proj > 0) {
        f.box(0, wy - 0.12, proj * 0.5, ww + 0.18, wh + 0.24, proj + 0.14, PALETTE.cream, 13, 1)
      }
      const lit = ((e.gx * 7 + e.gz * 13) & 3) === 1
      f.box(0, wy + 0.06, proj - 0.03, ww - 0.12, wh - 0.12, 0.08, lit ? PALETTE.gold : PALETTE.glass, lit ? 74 : 59, 1)
      f.box(0, wy - 0.05, proj + 0.06, ww + 0.14, 0.09, 0.20, PALETTE.smoke, 13, 1)
      f.box(0, wy + wh * 0.52, proj + 0.04, ww - 0.06, 0.06, 0.08, PALETTE.tar, 13, 1)
    }

    // Upper storeys (floors >= 2) — also emit vertical wall face when stepping down to a lower cell!
    for (let fl = 1; fl < floors; fl++) {
      const baseY = fl * storyH
      // Horizontal floor belt course
      f.box(0, baseY - 0.08, 0.05, CELL_SIZE, 0.16, 0.16, PALETTE.iron, 3, 1)
      if (e.module === 'party_wall') {
        solidWall(0, baseY, CELL_SIZE, storyH, tint(wallRgb, 0.85), wallMat)
      } else {
        const ww = 1.48, wh = 1.48, wy = baseY + 1.0
        const side = (CELL_SIZE - ww) * 0.5
        solidWall(0, baseY, CELL_SIZE, 1.0)
        solidWall(0, wy + wh, CELL_SIZE, storyH - (1.0 + wh))
        solidWall(-(ww * 0.5 + side * 0.5), wy, side, wh)
        solidWall((ww * 0.5 + side * 0.5), wy, side, wh)
        const lit = ((e.gx * 11 + e.gz * 17 + fl * 5) % 5) === 0
        f.box(0, wy + 0.05, -0.04, ww - 0.10, wh - 0.10, 0.08, lit ? PALETTE.cream : PALETTE.glass, lit ? 74 : 59, 1)
        f.box(0, wy - 0.05, 0.06, ww + 0.12, 0.08, 0.18, PALETTE.smoke, 13, 1)
        if (e.hasBalcony) {
          // Architectural balcony with steel under-deck corbel brackets & wrought-iron baluster railings!
          f.box(0, baseY + 0.04, 0.48, CELL_SIZE - 0.34, 0.14, 0.94, PALETTE.slate, 13, 1)
          for (const s of [-1, 1]) {
            const cA = f.pt(s * (CELL_SIZE * 0.35), baseY - 0.56, 0.02)
            const cB = f.pt(s * (CELL_SIZE * 0.35), baseY + 0.05, 0.86)
            drawDiagonalBrace(stream, cA[0], cA[1], cA[2], cB[0], cB[1], cB[2], 0.075, PALETTE.iron, 3, 1)
          }
          const bHalf = (CELL_SIZE - 0.38) * 0.5
          drawRailingSpan(f, -bHalf, bHalf, 0.90, baseY + 0.16, 'iron', trimRgb, 1)
          for (const s of [-1, 1]) {
            const sf = f.local(s * bHalf, 0, 0.48, s * PI * 0.5, 1)
            drawRailingSpan(sf, -0.44, 0.44, 0, baseY + 0.16, 'iron', trimRgb, 1)
          }
        }
      }
    }

    // Elevated Steel Access Doorway when a Gangway / Catwalk connects to this building wall!
    if (e.hasGangwayDoor && e.gangwayElev > 0.5 && H >= e.gangwayElev + 1.15) {
      const gy = e.gangwayElev
      const gdh = Math.min(2.25, H - gy - 0.15)
      const gdw = 1.65
      // Industrial steel door frame + recessed dark steel door panel + safety bulkhead light
      f.box(0, gy, 0.03, gdw + 0.22, gdh + 0.12, 0.16, PALETTE.iron, 3, 1)
      f.box(0, gy + 0.04, 0.05, gdw, gdh - 0.04, 0.08, PALETTE.tar, 56, 1)
      f.box(0, gy + gdh * 0.62, 0.10, gdw * 0.55, 0.42, 0.04, PALETTE.glass, 59, 1)
      f.box(0, gy + gdh + 0.16, 0.12, 0.44, 0.10, 0.12, PALETTE.gold, 74, 1)
    }
  }

  // Emit upper-storey stepped walls between cells of DIFFERENT heights inside the same building
  // + balcony access door & automatic guard railings on the lower stepped roof terrace!
  const terraceCells = new Set()
  for (const c of cells) {
    const flA = c.floors || bType.floors || 1
    for (const d of [{ dx: 0, dz: -1 }, { dx: 1, dz: 0 }, { dx: 0, dz: 1 }, { dx: -1, dz: 0 }]) {
      const nb = cellMap.get(keyOf(c.gx + d.dx, c.gz + d.dz))
      if (!nb) continue
      const flB = nb.floors || bType.floors || 1
      if (flA <= flB) continue
      terraceCells.add(nb.key)
      const wx = (c.gx + 0.5 + d.dx * 0.5) * CELL_SIZE
      const wz = (c.gz + 0.5 + d.dz * 0.5) * CELL_SIZE
      const theta = Math.atan2(d.dx, d.dz)
      const sf = stream.frame(wx, flB * storyH, wz, theta, 1)
      sf.box(0, 0, -wallT * 0.5, CELL_SIZE, (flA - flB) * storyH, wallT, wallRgb, wallMat, 1)
      // Terrace glazed access door on the taller wall opening onto the lower flat terrace!
      sf.box(0, 0.16, 0.02, 1.38, 2.25, 0.12, PALETTE.iron, 3, 1)
      sf.box(0, 0.22, 0.04, 1.18, 2.10, 0.08, PALETTE.glass, 59, 1)
    }
  }
  // Emit crisp iron safety railings along exposed outer edges of stepped flat roof terraces!
  if ((style.roof || bType.roof || 'flat') === 'flat' && terraceCells.size) {
    for (const tk of terraceCells) {
      const tc = cellMap.get(tk)
      const tH = totalH(tc)
      for (const d of [{ dx: 0, dz: -1 }, { dx: 1, dz: 0 }, { dx: 0, dz: 1 }, { dx: -1, dz: 0 }]) {
        if (cellMap.has(keyOf(tc.gx + d.dx, tc.gz + d.dz))) continue
        const wx = (tc.gx + 0.5 + d.dx * 0.5) * CELL_SIZE
        const wz = (tc.gz + 0.5 + d.dz * 0.5) * CELL_SIZE
        const theta = Math.atan2(d.dx, d.dz)
        const tf = stream.frame(wx, 0, wz, theta, 1)
        drawRailingSpan(tf, -CELL_SIZE * 0.5 + 0.06, CELL_SIZE * 0.5 - 0.06, -0.06, tH + 0.20, 'iron', trimRgb, 1)
      }
    }
  }

  // 3. INTERIOR ROOM PARTITIONS (with carved 2.0m doorways!)
  for (const p of partitions) {
    const theta = Math.atan2(p.dir.dx, p.dir.dz)
    const f = stream.frame(p.wx, 0, p.wz, theta, 1)
    const ptThick = 0.18
    const pCol = PALETTE.cream
    if (p.hasDoor) {
      const dw = p.doorWidth || 2.0
      const dh = 2.65
      const side = (CELL_SIZE - dw) * 0.5
      if (side > 0.05) {
        f.box(-(dw * 0.5 + side * 0.5), 0.06, 0, side, storyH - 0.2, ptThick, pCol, 55, 1)
        f.box((dw * 0.5 + side * 0.5), 0.06, 0, side, storyH - 0.2, ptThick, pCol, 55, 1)
      }
      f.box(0, dh, 0, dw, storyH - dh - 0.14, ptThick, pCol, 55, 1)
      for (const s of [-1, 1]) f.box(s * (dw * 0.5 + 0.04), 0.06, 0, 0.09, dh, ptThick + 0.06, trimRgb, 13, 1)
    } else {
      f.box(0, 0.06, 0, CELL_SIZE, storyH - 0.2, ptThick, pCol, 55, 1)
      f.box(0, 1.0, 0, CELL_SIZE, 0.12, ptThick + 0.05, trimRgb, 13, 1)
    }
  }

  // 4. ROOFS & ROOFTOP ARCHITECTURE (All placed on layer 2 so Roof Cutaway hides them instantly!)
  const roofType = style.roof || bType.roof || 'flat'
  const roofCol = ['barn', 'farm', 'lumber_mill'].includes(bType.id) ? PALETTE.oxide :
                  bType.id === 'church' ? PALETTE.slate : PALETTE.slate

  // Group cells by roof height so stepped Townscaper towers get crisp roofs at every tier
  const topY = style.maxFloors * storyH
  for (const c of cells) {
    const wx = (c.gx + 0.5) * CELL_SIZE
    const wz = (c.gz + 0.5) * CELL_SIZE
    const H = totalH(c)
    const f = stream.frame(wx, H, wz, 0, 2)

    // Parapet eaves rim on exposed exterior sides
    f.box(0, 0, 0, CELL_SIZE + 0.18, 0.22, CELL_SIZE + 0.18, PALETTE.tar, 13, 2)

    if (roofType === 'sawtooth') {
      // Sawtooth northlight bay per cell!
      const rise = 1.65
      const a = -CELL_SIZE * 0.5, b2 = CELL_SIZE * 0.5
      stream.quad([wx + a, H + 0.22, wz + a], [wx + b2, H + 0.22 + rise, wz + a],
                  [wx + b2, H + 0.22 + rise, wz + b2], [wx + a, H + 0.22, wz + b2], PALETTE.slate, 13, 2)
      stream.quad([wx + b2, H + 0.22, wz + a], [wx + b2, H + 0.22, wz + b2],
                  [wx + b2, H + 0.22 + rise, wz + b2], [wx + b2, H + 0.22 + rise, wz + a], PALETTE.glass, 59, 2)
      for (const sz of [a, b2]) {
        stream.tri([wx + a, H + 0.22, wz + sz], [wx + b2, H + 0.22, wz + sz],
                   [wx + b2, H + 0.22 + rise, wz + sz], wallRgb, wallMat, 2)
      }
    } else if (roofType === 'flat' || roofType === 'canopy') {
      // Parapet wall edges on exterior borders
      for (const d of [{ dx: 0, dz: -1 }, { dx: 1, dz: 0 }, { dx: 0, dz: 1 }, { dx: -1, dz: 0 }]) {
        if (!cellMap.has(keyOf(c.gx + d.dx, c.gz + d.dz))) {
          const isH = d.dz !== 0
          f.box(d.dx * (CELL_SIZE * 0.5 - 0.1), 0.22, d.dz * (CELL_SIZE * 0.5 - 0.1),
            isH ? CELL_SIZE + 0.14 : 0.22, 0.42, isH ? 0.22 : CELL_SIZE + 0.14, PALETTE.iron, 13, 2)
        }
      }
    }
  }

  // Per-height-tier pitched gable / hip / a-frame / steeple roofs decomposed into MAXIMAL DISJOINT RECTANGLES!
  // On L-shaped, T-shaped, and U-shaped buildings (like the Parish Church), each wing gets its own fitted
  // cross-gable roof intersecting cleanly into the main wing — ZERO floating overhang over empty courtyards!
  if (roofType === 'gable' || roofType === 'hip' || roofType === 'aframe' || roofType === 'steeple') {
    const byTier = new Map()
    for (const c of cells) {
      const fl = c.floors || bType.floors || 1
      if (!byTier.has(fl)) byTier.set(fl, [])
      byTier.get(fl).push(c)
    }

    const decomposeTierToRects = (tierCells) => {
      const rem = new Set(tierCells.map(c => keyOf(c.gx, c.gz)))
      const rects = []
      while (rem.size > 0) {
        let best = null
        for (const k of rem) {
          const [gx0, gz0] = k.split(',').map(Number)
          let maxW = 0
          while (rem.has(keyOf(gx0 + maxW, gz0))) maxW++
          let limitW = maxW
          for (let d = 1; ; d++) {
            let rowW = 0
            while (rowW < limitW && rem.has(keyOf(gx0 + rowW, gz0 + d - 1))) rowW++
            if (rowW === 0) break
            limitW = rowW
            const area = limitW * d
            if (!best || area > best.area) {
              best = { gx0, gz0, wCells: limitW, dCells: d, area }
            }
          }
        }
        if (!best) break
        rects.push(best)
        for (let dx = 0; dx < best.wCells; dx++)
          for (let dz = 0; dz < best.dCells; dz++)
            rem.delete(keyOf(best.gx0 + dx, best.gz0 + dz))
      }
      return rects
    }

    for (const [tierFl, tierCells] of byTier.entries()) {
      const tierSet = new Set(tierCells.map(c => keyOf(c.gx, c.gz)))
      const rects = decomposeTierToRects(tierCells)
      const tierY = tierFl * storyH

      for (let ri = 0; ri < rects.length; ri++) {
        const rc = rects[ri]
        const isMainWing = ri === 0
        let x0 = rc.gx0 * CELL_SIZE, x1 = (rc.gx0 + rc.wCells) * CELL_SIZE
        let z0 = rc.gz0 * CELL_SIZE, z1 = (rc.gz0 + rc.dCells) * CELL_SIZE

        // For secondary wings (L/T/U cross-gables), detect which side attaches to the main wing,
        // run the cross-gable ridge perpendicular to that attachment wall, and tuck it into the main roof valley!
        let attachDir = null
        if (!isMainWing) {
          const touches = { W: 0, E: 0, N: 0, S: 0 }
          for (let dz = 0; dz < rc.dCells; dz++) {
            if (tierSet.has(keyOf(rc.gx0 - 1, rc.gz0 + dz))) touches.W++
            if (tierSet.has(keyOf(rc.gx0 + rc.wCells, rc.gz0 + dz))) touches.E++
          }
          for (let dx = 0; dx < rc.wCells; dx++) {
            if (tierSet.has(keyOf(rc.gx0 + dx, rc.gz0 - 1))) touches.N++
            if (tierSet.has(keyOf(rc.gx0 + dx, rc.gz0 + rc.dCells))) touches.S++
          }
          const topSide = Object.entries(touches).sort((a, b) => b[1] - a[1])[0]
          if (topSide && topSide[1] > 0) attachDir = topSide[0]
        }

        const tuck = 1.65 // extend cross-gable into main slope so valley seals flush with zero gap!
        if (attachDir === 'W') x0 -= tuck
        else if (attachDir === 'E') x1 += tuck
        else if (attachDir === 'N') z0 -= tuck
        else if (attachDir === 'S') z1 += tuck

        const tb = { x0, x1, z0, z1, w: x1 - x0, d: z1 - z0, cx: (x0 + x1) * 0.5, cz: (z0 + z1) * 0.5 }
        const rw = tb.w + 0.50, rd = tb.d + 0.50
        const ridgeAlongX = (attachDir === 'W' || attachDir === 'E') ? true
          : (attachDir === 'N' || attachDir === 'S') ? false
          : (tb.w >= tb.d)
        const span = ridgeAlongX ? rd : rw
        const len = ridgeAlongX ? rw : rd
        const rise = Math.min(6.5, span * (roofType === 'aframe' ? 0.65 : roofType === 'steeple' ? 0.52 : 0.34))
        const rf = stream.frame(tb.cx, tierY + 0.22, tb.cz, ridgeAlongX ? 0 : PI / 2, 2)
        const hw = len * 0.5, hd = span * 0.5

        if (roofType === 'hip' && isMainWing) {
          const inset = Math.min(hw * 0.65, hd * 0.72)
          const r0 = -hw + inset, r1 = hw - inset
          const L0 = rf.pt(-hw, 0, -hd), L1 = rf.pt(hw, 0, -hd)
          const R0 = rf.pt(-hw, 0, hd),  R1 = rf.pt(hw, 0, hd)
          const T0 = rf.pt(r0, rise, 0), T1 = rf.pt(r1, rise, 0)
          stream.quad(L0, T0, T1, L1, roofCol, 13, 2)
          stream.quad(R1, T1, T0, R0, tint(roofCol, 0.92), 13, 2)
          stream.tri(L0, R0, T0, tint(roofCol, 0.85), 13, 2)
          stream.tri(R1, L1, T1, tint(roofCol, 0.96), 13, 2)
          rf.box(0, rise - 0.06, 0, Math.max(0.4, r1 - r0 + 0.2), 0.16, 0.22, PALETTE.tar, 13, 2)
        } else {
          const L0 = rf.pt(-hw, 0, -hd), L1 = rf.pt(hw, 0, -hd)
          const R0 = rf.pt(-hw, 0, hd),  R1 = rf.pt(hw, 0, hd)
          const T0 = rf.pt(-hw, rise, 0), T1 = rf.pt(hw, rise, 0)
          stream.quad(L0, T0, T1, L1, roofCol, 13, 2)
          stream.quad(R1, T1, T0, R0, tint(roofCol, 0.92), 13, 2)
          // Omit tucked interior gable triangle where cross-wing enters the main wing
          if (attachDir !== 'W' && attachDir !== 'N') stream.tri(L0, R0, T0, wallRgb, wallMat, 2)
          if (attachDir !== 'E' && attachDir !== 'S') stream.tri(R1, L1, T1, wallRgb, wallMat, 2)
          rf.box(0, rise - 0.06, 0, len + 0.12, 0.18, 0.24, PALETTE.tar, 13, 2)
        }

        if (isMainWing && tierFl === style.maxFloors && bType.hasChimney) {
          rf.box(-hw * 0.35, 0, -hd * 0.28, 0.78, rise + 1.15, 0.86, PALETTE.clay, 58, 2)
          rf.box(-hw * 0.35, rise + 1.12, -hd * 0.28, 0.92, 0.16, 0.98, PALETTE.tar, 13, 2)
        }
        if (isMainWing && tierFl === style.maxFloors && roofType === 'steeple') {
          // Anchor the bell tower strictly inside the real Nave cell directly behind the main
          // church entrance, extending continuously FROM the wall plate (tierY) straight UP through
          // the gable ridge so it is ALWAYS structurally rooted and NEVER detached or floating!
          const anchorCell = exterior.entranceEdge?.cell || tierCells[0]
          const ax = (anchorCell.gx + 0.5) * CELL_SIZE
          const az = (anchorCell.gz + 0.5) * CELL_SIZE
          const towerBase = rise + 1.4
          const bf = stream.frame(ax, tierY, az, 0, 2)
          bf.box(0, 0, 0, 2.55, towerBase, 2.55, wallRgb, wallMat, 2)
          bf.box(0, towerBase - 0.12, 0, 2.78, 0.22, 2.78, PALETTE.iron, 3, 2)
          for (const sx of [-1.05, 1.05]) for (const sz of [-1.05, 1.05])
            bf.box(sx, towerBase + 0.1, sz, 0.24, 2.0, 0.24, PALETTE.wood, 13, 2)
          bf.cyl(0, towerBase + 0.45, 0, 0.58, 0.90, PALETTE.gold, 13, 10, 0.26, 2)
          bf.box(0, towerBase + 2.05, 0, 2.82, 0.24, 2.82, PALETTE.tar, 13, 2)
          bf.cyl(0, towerBase + 2.29, 0, 1.58, 5.8, PALETTE.slate, 13, 4, 0.05, 2)
          bf.box(0, towerBase + 8.05, 0, 0.18, 0.36, 0.18, PALETTE.rose, 74, 2)
        }
      }
    }
  } else if (roofType === 'flat' && cells.length >= 4) {
    // Penthouse mechanical room + header tank or radio aerial
    const rf = stream.frame(bounds.cx, topY + 0.22, bounds.cz, 0, 2)
    rf.box(bounds.w * 0.16, 0, -bounds.d * 0.14, Math.min(4.2, bounds.w * 0.38), 1.9, Math.min(3.4, bounds.d * 0.38), PALETTE.slate, 55, 2)
    rf.box(bounds.w * 0.16, 1.9, -bounds.d * 0.14, Math.min(4.5, bounds.w * 0.41), 0.18, Math.min(3.7, bounds.d * 0.41), PALETTE.tar, 13, 2)
    rf.cyl(-bounds.w * 0.22, 0.5, 0, 0.72, 1.35, PALETTE.zinc, 13, 10, 0.72, 2)
  }

  // Smokestack for lumber mill / industrial
  if (bType.hasSmokestack) {
    const sf = stream.frame(bounds.x0 + 1.2, topY, bounds.z0 + 1.2, 0, 2)
    sf.cyl(0, 0, 0, 0.62, 7.2, PALETTE.clay, 58, 12, 0.42, 2)
    sf.cyl(0, 5.8, 0, 0.50, 0.48, PALETTE.cream, 13, 12, 0.48, 2)
    sf.box(0, 7.2, 0, 0.24, 0.32, 0.24, PALETTE.rose, 74, 2)
  }

  // Gas Station Forecourt Canopy, Paved Apron Slab & Fuel Pump Island projecting toward street!
  if (bType.hasForecourt || roofType === 'canopy') {
    const sd = exterior.streetDir
    const theta = Math.atan2(sd.dx, sd.dz)
    const distOut = (sd.dz !== 0 ? bounds.d * 0.5 : bounds.w * 0.5) + 4.2
    const cf = stream.frame(bounds.cx + sd.dx * distOut, 0, bounds.cz + sd.dz * distOut, theta, 1)
    const cw = Math.max(7.2, (sd.dz !== 0 ? bounds.w : bounds.d) * 0.92), cd = 5.4
    // Crisp concrete forecourt apron slab spanning from kiosk wall cleanly under the canopy & pumps!
    cf.box(0, 0.015, -0.75, cw + 1.2, 0.04, cd + 3.0, [0.34, 0.36, 0.40], 55, 1)
    // Canopy deck (layer 2 so Roof Cutaway hides it too!)
    cf.box(0, 4.15, 0, cw, 0.55, cd, PALETTE.cream, 13, 2)
    cf.box(0, 4.35, cd * 0.50, cw + 0.06, 0.16, 0.08, PALETTE.rose, 74, 2)
    cf.box(0, 4.35, -cd * 0.50, cw + 0.06, 0.16, 0.08, PALETTE.rose, 74, 2)
    // 4 heavy reinforced steel H-columns on concrete wheel-guard plinths + ceiling transfer beams!
    for (const sx of [-cw * 0.36, cw * 0.36]) {
      for (const sz of [-cd * 0.32, cd * 0.32]) {
        const pp = cf.pt(sx, 0, sz)
        drawPillar(stream, pp[0], 0, 4.18, pp[2], 'trestle', wallRgb, trimRgb, 3, 1)
      }
      cf.box(sx, 3.92, 0, 0.24, 0.24, cd * 0.85, PALETTE.iron, 3, 2)
    }
    // Concrete pump island + protective steel bump-rails/bollards + 2 fuel pumps!
    cf.box(0, 0, 0, cw * 0.72, 0.16, 1.35, PALETTE.zinc, 13, 1)
    for (const bx of [-cw * 0.34, cw * 0.34]) {
      for (const bz of [-0.52, 0.52]) cf.cyl(bx, 0.16, bz, 0.07, 0.88, PALETTE.gold, 13, 8, 0.07, 1)
      cf.box(bx, 0.82, 0, 0.08, 0.08, 1.12, PALETTE.gold, 13, 1)
    }
    for (const px of [-1.7, 1.7]) {
      const p = cf.pt(px, 0.16, 0)
      const pumpMesh = assetCache.get('prop:fuel-pump')
      if (pumpMesh && pumpMesh.pos) {
        stream.addExternalMesh(pumpMesh, p[0], p[1], p[2], theta, 1.0, 1)
      } else {
        cf.box(px, 0.16, 0, 0.75, 1.65, 0.56, PALETTE.slate, 13, 1)
        cf.box(px, 1.2, 0.30, 0.54, 0.32, 0.05, PALETTE.mint, 74, 1)
      }
    }
  }

  // 5. SOLVED INTERIOR FURNITURE & AUTO-REGISTERED LOOT CONTAINERS!
  // Emitted into a separate interiorStream when chunked, so distant buildings (>110m)
  // skip interior draw calls just like the native C++ engine!
}

function buildBuildingInterior(stream, b, assetCache) {
  for (const room of b.rooms) {
    const rTrim = (PAINT_SWATCHES[room.spec.trim] || PAINT_SWATCHES.brine).rgb
    for (const item of room.items) {
      drawCompositeFurniture(stream, item, assetCache, rTrim)
    }
    for (const site of room.lootSites) {
      const cMesh = assetCache.get('container:' + site.pool)
      if (cMesh && cMesh.pos) {
        stream.addExternalMesh(cMesh, site.x, site.y + 0.06, site.z, 0, 1.0, 1)
      }
    }
  }
}

// ---------------------------------------------------------------------------
// PAINTED WALLS & FENCES BUILDER (All 14 Wall Types!)
// ---------------------------------------------------------------------------
function buildWallSegment(stream, ax, az, bx, bz, wallType, panelWidth = null) {
  const spec = WALL_TYPES[wallType] || WALL_TYPES.brick_wall
  const len = Math.hypot(bx - ax, bz - az)
  if (len < 0.15) return
  const mx = (ax + bx) * 0.5, mz = (az + bz) * 0.5
  const theta = Math.atan2(bx - ax, bz - az) // local +Z runs from A to B
  const f = stream.frame(mx, 0, mz, theta, 1)
  const H = spec.height, T = spec.thickness
  const targetBay = panelWidth && panelWidth > 0.4 ? panelWidth : null

  if (spec.hedge) {
    // Living British Hedge / Tall Hedgerow (privet box hedge w/ low brick edging OR dense hawthorn/tree hedgerow!)
    if (spec.hedge === 'privet') {
      f.box(0, 0, 0, T + 0.14, 0.18, len, PALETTE.clay, 58, 1) // neat brick kerb bed
      const chunks = Math.max(2, Math.ceil(len / 1.4))
      const step = len / chunks
      for (let i = 0; i < chunks; i++) {
        const z = (i + 0.5 - chunks * 0.5) * step
        const hVar = H * (0.94 + ((i * 7) % 3) * 0.04)
        const wVar = T * (0.95 + ((i * 5) % 3) * 0.05)
        f.box(0, 0.16, z, wVar, hVar - 0.22, step + 0.04, i % 2 === 0 ? PALETTE.moss : tint(PALETTE.leaf, 0.72), 13, 1)
        f.box(0, hVar - 0.14, z, wVar * 0.88, 0.16, step * 0.94, tint(PALETTE.leaf, 0.84), 13, 1)
      }
    } else {
      // Mature roadside/industrial hawthorn & tree hedgerow screen (organic staggered clusters + woody stems!)
      const chunks = Math.max(2, Math.ceil(len / 1.8))
      const step = len / chunks
      for (let i = 0; i < chunks; i++) {
        const z = (i + 0.5 - chunks * 0.5) * step
        const hVar = H * (0.82 + ((i * 11) % 5) * 0.09)
        const xOff = (((i * 3) % 3) - 1) * 0.12
        f.cyl(xOff, 0, z, 0.12, 0.72, PALETTE.wood, 57, 6, 0.09, 1)
        f.box(xOff, 0.42, z, T * (0.92 + (i % 2) * 0.16), hVar - 0.65, step + 0.25, i % 2 === 0 ? PALETTE.moss : tint(PALETTE.leaf, 0.66), 13, 1)
        f.box(xOff * 0.6, hVar - 0.45, z, T * 0.78, 0.52, step * 0.82, tint(PALETTE.leaf, 0.80), 13, 1)
      }
    }
    return
  }

  if (spec.pierRailings) {
    // Classic UK NMDC Victorian Brick Plinth (0.65m) + Capped Brick Piers + Wrought-Iron Spear Railings!
    const plinthH = 0.65
    f.box(0, 0, 0, T, plinthH, len, spec.color, spec.matId, 1)
    f.box(0, plinthH, 0, T + 0.07, 0.08, len, spec.cap || PALETTE.chalk, 13, 1)
    const bay = targetBay || 3.2
    const nPanels = Math.max(1, Math.ceil(len / bay))
    const nPosts = nPanels + 1
    for (let i = 0; i < nPosts; i++) {
      const z = (i / (nPosts - 1) - 0.5) * len
      f.box(0, 0, z, T + 0.14, H + 0.12, 0.36, spec.color, spec.matId, 1)
      f.box(0, H + 0.12, z, T + 0.22, 0.09, 0.44, spec.cap || PALETTE.chalk, 13, 1)
    }
    // Iron rails & vertical spears between piers (preserves visual sightlines & gunplay permeability!)
    f.box(0, plinthH + 0.16, 0, 0.05, 0.05, len, PALETTE.tar, 3, 1)
    f.box(0, H - 0.12, 0, 0.06, 0.05, len, PALETTE.tar, 3, 1)
    const nBars = Math.max(4, Math.floor(len / 0.24))
    for (let i = 1; i < nBars; i++) {
      const z = (i / nBars - 0.5) * len
      f.box(0, plinthH + 0.08, z, 0.032, H - plinthH - 0.04, 0.032, PALETTE.iron, 3, 1)
    }
    return
  }

  if (spec.kneeRail) {
    // Car Park & Landscaped Verge Low Steel Knee-Rail Barrier (0.68m) w/ concrete curb footings!
    const bay = targetBay || 2.2
    const nPosts = Math.max(2, Math.ceil(len / bay) + 1)
    f.box(0, 0, 0, 0.22, 0.10, len, PALETTE.smoke, 55, 1)
    for (let i = 0; i < nPosts; i++) {
      const z = (i / (nPosts - 1) - 0.5) * Math.max(0.05, len - 0.14)
      const isEnd = i === 0 || i === nPosts - 1
      f.box(0, 0.08, z, 0.11, H - 0.08, 0.11, PALETTE.tar, 3, 1)
      if (isEnd) f.box(0, H - 0.18, z, 0.13, 0.10, 0.13, PALETTE.gold, 74, 1)
    }
    f.box(0, H - 0.10, 0, 0.09, 0.09, len, PALETTE.slate, 3, 1)
    return
  }

  if (spec.palisade) {
    // Heavy British Industrial Triple-Point Steel Security Palisade Fence (2.4m, shoot-through!)
    const bay = targetBay || 2.75
    const nPosts = Math.max(2, Math.ceil(len / bay) + 1)
    for (let i = 0; i < nPosts; i++) {
      const z = (i / (nPosts - 1) - 0.5) * Math.max(0.05, len - 0.12)
      f.box(0, 0, z, 0.14, H - 0.08, 0.12, PALETTE.iron, 3, 1)
    }
    f.box(0, 0.34, 0, 0.08, 0.07, len, PALETTE.iron, 3, 1)
    f.box(0, H - 0.36, 0, 0.08, 0.07, len, PALETTE.iron, 3, 1)
    const nPales = Math.max(4, Math.floor(len / 0.22))
    for (let i = 0; i <= nPales; i++) {
      const z = (i / nPales - 0.5) * Math.max(0.05, len - 0.08)
      f.box(0.04, 0.04, z, 0.035, H, 0.065, spec.color, 3, 1)
    }
    return
  }

  if (spec.retaining) {
    // Stepped Brick Retaining Wall w/ heavy precast concrete coping, buttress piers & drainage weep slots!
    f.box(0, 0, 0, T + 0.10, 0.36, len, PALETTE.smoke, 55, 1)
    f.box(0, 0.36, 0, T, H - 0.36, len, spec.color, spec.matId, 1)
    f.box(0, H, 0, T + 0.14, 0.14, len, PALETTE.chalk, 55, 1)
    const bay = targetBay || 3.4
    const nPosts = Math.max(2, Math.ceil(len / bay) + 1)
    for (let i = 0; i < nPosts; i++) {
      const z = (i / (nPosts - 1) - 0.5) * len
      f.box(0, 0, z, T + 0.22, H + 0.06, 0.38, spec.color, spec.matId, 1)
      f.box(0, H + 0.06, z, T + 0.28, 0.12, 0.44, PALETTE.chalk, 55, 1)
    }
    return
  }

  if (spec.gateStyle === 'coach_arch') {
    // Historic British Town-Centre Courtyard Coach Arch: heavy brick piers + overhead stone lintel + hanging lantern + ajar iron gates!
    for (const s of [-0.5, 0.5]) {
      f.box(0, 0, s * len, 0.54, H, 0.54, PALETTE.clay, 58, 1)
      f.box(0, H, s * len, 0.62, 0.14, 0.62, PALETTE.chalk, 55, 1)
    }
    // Overhead brick & stone archway header beam spanning clear above the 2.5m carriageway!
    f.box(0, H - 0.34, 0, 0.48, 0.38, len + 0.42, PALETTE.clay, 58, 1)
    f.box(0, H - 0.40, 0, 0.56, 0.12, len + 0.50, PALETTE.chalk, 55, 1)
    f.box(0, H + 0.04, 0, 0.56, 0.12, len + 0.50, PALETTE.slate, 13, 1)
    // Warm wrought-iron courtyard lantern centered under the lintel!
    f.box(0, H - 0.58, 0, 0.18, 0.22, 0.18, PALETTE.gold, 74, 1)
    // Twin ajar wrought-iron carriage gates swung open into the courtyard!
    const halfSpan = Math.max(0.45, (len - 0.62) * 0.5)
    for (const s of [-1, 1]) {
      const lf = f.local(0, 0, s * (len * 0.5 - 0.30), s * 0.48, 1)
      const dir = -s
      lf.box(0, 0.18, dir * halfSpan * 0.5, 0.06, 0.06, halfSpan, PALETTE.tar, 3, 1)
      lf.box(0, H - 0.72, dir * halfSpan * 0.5, 0.06, 0.06, halfSpan, PALETTE.tar, 3, 1)
      const bars = Math.max(3, Math.round(halfSpan / 0.22))
      for (let i = 0; i <= bars; i++) {
        lf.box(0, 0.14, dir * (i / bars) * halfSpan, 0.036, H - 0.78, 0.036, PALETTE.iron, 3, 1)
      }
    }
    return
  }

  if (spec.mesh) {
    // Chain-link / weldmesh fence: exact-fit bays (supports shortened panels!) + flush end posts
    const bay = targetBay || 2.4
    const nPosts = Math.max(2, Math.ceil(len / bay) + 1)
    for (let i = 0; i < nPosts; i++) {
      const z = (i / (nPosts - 1) - 0.5) * Math.max(0.05, len - 0.12)
      f.box(0, 0, z, 0.12, H, 0.12, PALETTE.iron, 13, 1)
    }
    f.box(0, H - 0.08, 0, 0.08, 0.08, len, PALETTE.zinc, 13, 1)
    f.box(0, H * 0.5, 0, 0.06, 0.06, len, PALETTE.zinc, 13, 1)
    f.box(0, 0.08, 0, 0.08, 0.08, len, PALETTE.zinc, 13, 1)
    const nBars = Math.max(3, Math.floor(len / 0.45))
    for (let i = 1; i < nBars; i++) {
      const z = (i / nBars - 0.5) * len
      f.box(0, 0.1, z, 0.03, H - 0.18, 0.03, PALETTE.zinc, 13, 1)
    }
    return
  }

  if (spec.railingStyle) {
    // Dedicated paintable architectural railings (Steel Safety Railing / Porch Balustrade)
    const rf = stream.frame(mx, 0, mz, theta + PI * 0.5, 1)
    drawRailingSpan(rf, -len * 0.5, len * 0.5, 0, 0, spec.railingStyle, spec.cap || PALETTE.gold, 1)
    return
  }

  if (spec.rail) {
    const bay = targetBay || 2.0
    const nPosts = Math.max(2, Math.ceil(len / bay) + 1)
    for (let i = 0; i < nPosts; i++) {
      const z = (i / (nPosts - 1) - 0.5) * Math.max(0.05, len - 0.12)
      f.box(0, 0, z, 0.12, H, 0.12, PALETTE.slate, 13, 1)
    }
    f.box(0, H * 0.62, 0, 0.16, 0.28, len, spec.color, 3, 1)
    f.box(0, H * 0.72, 0, 0.19, 0.07, len, spec.cap, 13, 1)
    return
  }

  if (spec.gateStyle === 'timber') {
    // Timber Garden Gate: sturdy wooden gate posts w/ pyramid caps + hinged plank leaf (ajar ~18 deg!) + iron strap hinges!
    for (const s of [-0.5, 0.5]) {
      f.box(0, 0, s * len, 0.20, H + 0.14, 0.20, PALETTE.wood, 57, 1)
      f.box(0, H + 0.14, s * len, 0.25, 0.06, 0.25, PALETTE.ochre, 13, 1)
    }
    const leafLen = Math.max(0.5, len - 0.24)
    const lf = f.local(0, 0, -len * 0.5 + 0.12, 0.32, 1) // slightly swung open so players see it's passable!
    const planks = Math.max(4, Math.round(leafLen / 0.18))
    const pw = leafLen / planks
    for (let i = 0; i < planks; i++) {
      lf.box(0, 0.08, (i + 0.5) * pw, 0.06, H - 0.16, pw - 0.02, i % 2 ? PALETTE.wood : tint(PALETTE.wood, 0.92), 57, 1)
    }
    // Cross rails & black iron strap hinges + ring latch
    lf.box(0.04, 0.36, leafLen * 0.5, 0.05, 0.12, leafLen - 0.04, PALETTE.ochre, 57, 1)
    lf.box(0.04, H - 0.42, leafLen * 0.5, 0.05, 0.12, leafLen - 0.04, PALETTE.ochre, 57, 1)
    lf.box(0.055, 0.36, 0.26, 0.03, 0.06, 0.50, PALETTE.tar, 3, 1)
    lf.box(0.055, H - 0.42, 0.26, 0.03, 0.06, 0.50, PALETTE.tar, 3, 1)
    lf.box(0, H * 0.52, leafLen - 0.12, 0.12, 0.12, 0.08, PALETTE.iron, 3, 1)
    return
  }

  if (spec.gateStyle === 'iron') {
    // Wrought Iron Gate: stone gate piers + twin iron picket leaves slightly ajar!
    for (const s of [-0.5, 0.5]) {
      f.box(0, 0, s * len, 0.44, H + 0.22, 0.44, PALETTE.smoke, 55, 1)
      f.box(0, H + 0.22, s * len, 0.52, 0.10, 0.52, PALETTE.zinc, 13, 1)
    }
    const halfSpan = Math.max(0.4, (len - 0.52) * 0.5)
    for (const s of [-1, 1]) {
      const lf = f.local(0, 0, s * (len * 0.5 - 0.26), s * 0.22, 1)
      const dir = -s
      lf.box(0, 0.16, dir * halfSpan * 0.5, 0.06, 0.06, halfSpan, PALETTE.tar, 3, 1)
      lf.box(0, H - 0.22, dir * halfSpan * 0.5, 0.06, 0.06, halfSpan, PALETTE.tar, 3, 1)
      const bars = Math.max(3, Math.round(halfSpan / 0.18))
      for (let i = 0; i <= bars; i++) {
        const bz = dir * (i / bars) * halfSpan
        const spearH = H - 0.10 + Math.sin((i / bars) * PI) * 0.16
        lf.box(0, 0.12, bz, 0.035, spearH, 0.035, PALETTE.iron, 3, 1)
      }
    }
    return
  }

  if (spec.gate) {
    // Rolling steel yard gate with yellow-black hazard bar
    for (const s of [-0.5, 0.5]) f.box(0, 0, s * len, 0.28, H + 0.18, 0.28, PALETTE.slate, 13, 1)
    f.box(0, 0.12, 0, T, H - 0.22, len - 0.2, spec.color, 3, 1)
    f.box(0, H * 0.52, 0, T + 0.04, 0.18, len - 0.24, spec.cap, 13, 1)
    return
  }

  if (spec.broken) {
    // Stepped ruined brick wall with breach gap in the middle
    const segs = Math.max(3, Math.round(len / 1.4))
    const step = len / segs
    for (let i = 0; i < segs; i++) {
      const z = (i + 0.5 - segs * 0.5) * step
      const hFrac = i === Math.floor(segs / 2) ? 0.38 : (i % 2 === 0 ? 0.92 : 0.68)
      f.box(0, 0, z, T, H * hFrac, step - 0.02, spec.color, spec.matId, 1)
    }
    return
  }

  // Standard masonry / concrete / precast / corrugated / timber / shopfront / shutter wall
  // Strictly bounded inside [-len/2 .. +len/2] with exact-fit shorter panels (ZERO end overshoot!)
  if (spec.glazed) {
    f.box(0, 0, 0, T, 0.72, len, PALETTE.brine, 54, 1)
    f.box(0, 0.72, 0, 0.08, H - 1.1, len, PALETTE.glass, 59, 1)
    f.box(0, H - 0.38, 0, T + 0.06, 0.38, len, PALETTE.tar, 13, 1)
  } else {
    f.box(0, 0, 0, T, H, len, spec.color, spec.matId, 1)
    if (spec.cap) f.box(0, H, 0, T + 0.08, 0.10, len, spec.cap, 13, 1)
  }
  if (spec.posts) {
    const bay = targetBay || (wallType === 'timber_fence' || wallType === 'corrugated_fence' ? 2.2 : 3.0)
    const postW = wallType === 'timber_fence' ? 0.16 : 0.26
    const nPanels = Math.max(1, Math.ceil(len / bay))
    const nPosts = nPanels + 1
    // Place terminal posts flush at exact endpoints (so corner piers meet cleanly!) and distribute panels evenly
    for (let i = 0; i < nPosts; i++) {
      const z = (i / (nPosts - 1) - 0.5) * len
      f.box(0, 0, z, T + 0.12, H + 0.14, postW, spec.cap || PALETTE.slate, 13, 1)
    }
  }
}

// ---------------------------------------------------------------------------
// WFC ROAD NETWORK, JUNCTION APRONS, RAISED KERBS & MARKINGS BUILDER
// ---------------------------------------------------------------------------
function transformInterleavedVerts(arr, tf) {
  if (!tf || (!tf.angle && !tf.ox && !tf.oz)) return arr
  const cs = Math.cos(tf.angle), sn = Math.sin(tf.angle)
  const { cx, cz, ox, oz } = tf
  for (let i = 0; i < arr.length; i += 11) {
    const dx = arr[i] - cx, dz = arr[i + 2] - cz
    arr[i]     = cx + ox + dx * cs + dz * sn
    arr[i + 2] = cz + oz - dx * sn + dz * cs
    const nx = arr[i + 3], nz = arr[i + 5]
    arr[i + 3] = nx * cs + nz * sn
    arr[i + 5] = -nx * sn + nz * cs
  }
  return arr
}

// Robust 2D Ear-Clipping Triangulator for ANY simple polygon (convex, concave, L-shaped, triangular, trapezoidal!)
function triangulatePoly2D(rawPts) {
  // Remove closing duplicate vertex if present
  let pts = rawPts.map(p => [p[0], p[1]])
  if (pts.length > 2 && Math.hypot(pts[0][0] - pts[pts.length - 1][0], pts[0][1] - pts[pts.length - 1][1]) < 1e-4) {
    pts.pop()
  }
  if (pts.length < 3) return []
  // Ensure CCW winding (signedArea > 0 in (x, z))
  let area2 = 0
  for (let i = 0; i < pts.length; i++) {
    const a = pts[i], b = pts[(i + 1) % pts.length]
    area2 += a[0] * b[1] - b[0] * a[1]
  }
  if (area2 < 0) pts.reverse()

  const cross = (a, b, c) => (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
  const ptInTri = (p, a, b, c) => {
    const c1 = cross(a, b, p), c2 = cross(b, c, p), c3 = cross(c, a, p)
    return c1 >= -1e-6 && c2 >= -1e-6 && c3 >= -1e-6
  }
  const idx = pts.map((_, i) => i)
  const tris = []
  let guard = idx.length * idx.length + 16
  while (idx.length > 3 && guard-- > 0) {
    let earFound = false
    for (let i = 0; i < idx.length; i++) {
      const iPrev = idx[(i - 1 + idx.length) % idx.length]
      const iCur = idx[i]
      const iNext = idx[(i + 1) % idx.length]
      const a = pts[iPrev], b = pts[iCur], c = pts[iNext]
      if (cross(a, b, c) <= 1e-6) continue // reflex or collinear
      let hasInside = false
      for (let j = 0; j < idx.length; j++) {
        const k = idx[j]
        if (k === iPrev || k === iCur || k === iNext) continue
        if (ptInTri(pts[k], a, b, c)) { hasInside = true; break }
      }
      if (!hasInside) {
        tris.push([a, b, c])
        idx.splice(i, 1)
        earFound = true
        break
      }
    }
    if (!earFound) break
  }
  if (idx.length === 3) tris.push([pts[idx[0]], pts[idx[1]], pts[idx[2]]])
  return tris
}

function buildGroundStrokes(stream, strokes, roadNet = null) {
  // Full Dead Current district canvas: 1000m x 600m terrain with subtle 760m x 418m playable frame
  const SX = 520, SZ = 320
  stream.quad([-SX, 0, -SZ], [-SX, 0, SZ], [SX, 0, SZ], [SX, 0, -SZ], [0.16, 0.20, 0.17], 2, 0, [0, 1, 0])
  // Subtle playable district boundary markers (760m x 418m = Kestrel / Silt Marsh exact scale)
  const bx = 380, bz = 209, t = 0.65
  const borderCol = [0.24, 0.36, 0.34]
  stream.quad([-bx, 0.03, -bz], [bx, 0.03, -bz], [bx, 0.03, -bz + t], [-bx, 0.03, -bz + t], borderCol, 13, 0, [0, 1, 0])
  stream.quad([-bx, 0.03, bz - t], [bx, 0.03, bz - t], [bx, 0.03, bz], [-bx, 0.03, bz], borderCol, 13, 0, [0, 1, 0])
  stream.quad([-bx, 0.03, -bz], [-bx + t, 0.03, -bz], [-bx + t, 0.03, bz], [-bx, 0.03, bz], borderCol, 13, 0, [0, 1, 0])
  stream.quad([bx - t, 0.03, -bz], [bx, 0.03, -bz], [bx, 0.03, bz], [bx - t, 0.03, bz], borderCol, 13, 0, [0, 1, 0])

  const net = roadNet || solveRoadNetwork(strokes || [])

  // 1. Closed zones (arbitrary convex/concave triangles, trapezoids, L-shapes, carparks, yards, gardens, plazas!)
  let zoneLift = 0.011
  for (const cz of net.closedZones) {
    const pts = cz.pts
    if (pts.length < 3) continue
    const y = cz.gt.water ? 0.008 : zoneLift
    const mat = cz.gt.water ? 6 : 2
    if (!cz.gt.water) zoneLift += 0.002
    const tris = triangulatePoly2D(pts)
    for (const [a, b, c] of tris) {
      stream.tri([a[0], y, a[1]], [b[0], y, b[1]], [c[0], y, c[1]], cz.gt.rgb, mat, 0, [0, 1, 0])
    }
  }

  // 2. Non-road open strokes (open water canals / dirt tracks)
  for (const os of net.otherOpen) {
    const pts = os.pts
    if (pts.length < 2) continue
    const y = os.gt.water ? 0.009 : 0.015
    const mat = os.gt.water ? 6 : 2
    const left = [], right = []
    for (let i = 0; i < pts.length; i++) {
      const prev = pts[Math.max(0, i - 1)], next = pts[Math.min(pts.length - 1, i + 1)]
      let dx = next[0] - prev[0], dz = next[1] - prev[1]
      const l = Math.hypot(dx, dz) || 1; dx /= l; dz /= l
      left.push([pts[i][0] - dz * os.halfW, y, pts[i][1] + dx * os.halfW])
      right.push([pts[i][0] + dz * os.halfW, y, pts[i][1] - dx * os.halfW])
    }
    for (let i = 0; i + 1 < pts.length; i++) {
      stream.quad(left[i], left[i + 1], right[i + 1], right[i], os.gt.rgb, mat, 0, [0, 1, 0])
    }
  }

  // 3. Raised Two-Tone Sidewalks & Granite Kerbstones along ALL roads & paths (exact interval-clipped!)
  const flagstoneCol = [0.43, 0.45, 0.49]
  const pathStoneCol = [0.46, 0.45, 0.43]
  const graniteKerb  = [0.58, 0.60, 0.64]
  const kerbFaceCol  = [0.44, 0.46, 0.50]
  for (const kr of net.kerbRuns) {
    const h = kr.height
    const kh = h + 0.008 // crisp 8mm granite kerbstone lip along street edge!
    const topCol = kr.isTarmac ? flagstoneCol : pathStoneCol
    for (let i = 0; i + 1 < kr.inner.length; i++) {
      if (!kr.flags[i]) continue
      const aIn = kr.inner[i], bIn = kr.inner[i + 1]
      const aOut = kr.outer[i], bOut = kr.outer[i + 1]
      const aK = kr.kerb ? kr.kerb[i] : aIn
      const bK = kr.kerb ? kr.kerb[i + 1] : bIn
      // Granite kerbstone band along carriageway edge
      if (kr.kerb) {
        stream.quad(
          [aIn[0], kh, aIn[1]], [bIn[0], kh, bIn[1]],
          [bK[0], kh, bK[1]], [aK[0], kh, aK[1]],
          graniteKerb, 13, 0, [0, 1, 0]
        )
      }
      // Main raised flagstone sidewalk deck
      stream.quad(
        [aK[0], h, aK[1]], [bK[0], h, bK[1]],
        [bOut[0], h, bOut[1]], [aOut[0], h, aOut[1]],
        topCol, 13, 0, [0, 1, 0]
      )
      // Vertical kerb step riser facing carriageway & clean outer edge skirt
      stream.quad(
        [aIn[0], 0.015, aIn[1]], [bIn[0], 0.015, bIn[1]],
        [bIn[0], kh, bIn[1]], [aIn[0], kh, aIn[1]],
        kerbFaceCol, 13, 0
      )
      stream.quad(
        [aOut[0], 0.0, aOut[1]], [bOut[0], 0.0, bOut[1]],
        [bOut[0], h, bOut[1]], [aOut[0], h, aOut[1]],
        kerbFaceCol, 13, 0
      )
    }
  }

  // 4. Smooth Filleted Road Ribbons (micro-layered heights strictly below junction aprons -> ZERO Z-fighting!)
  for (const r of net.roads) {
    const y = r.y ?? (r.isPavementBand ? 0.017 : r.isTarmac ? 0.0252 : r.groundType === 'cobble' ? 0.0224 : 0.0210)
    for (let i = 0; i + 1 < r.pts.length; i++) {
      const aL = r.leftPts[i], bL = r.leftPts[i + 1], aR = r.rightPts[i], bR = r.rightPts[i + 1]
      stream.quad([aL[0], y, aL[1]], [bL[0], y, bL[1]], [bR[0], y, bR[1]], [aR[0], y, aR[1]], r.gt.rgb, 2, 0, [0, 1, 0])
    }
  }

  // 5. Unified WFC Junction Aprons + Full-Width Wrapped Two-Tone Corner Sidewalks + Stop Bars + Zebra Crossings!
  for (const jc of net.junctions) {
    if (jc.apronPts.length >= 3) {
      const y = jc.y ?? (jc.hasTarmac ? 0.0305 : 0.0278)
      // Compute true polygon centroid for fan triangulation so offset clusters never invert triangles!
      let cx = 0, cz = 0
      for (const p of jc.apronPts) { cx += p[0]; cz += p[1] }
      cx /= jc.apronPts.length; cz /= jc.apronPts.length
      for (let i = 0; i < jc.apronPts.length; i++) {
        const a = jc.apronPts[i], b = jc.apronPts[(i + 1) % jc.apronPts.length]
        stream.tri([cx, y, cz], [a[0], y, a[1]], [b[0], y, b[1]], jc.rgb, 2, 0, [0, 1, 0])
      }
      // Full-width curved raised two-tone sidewalks & granite kerbstones wrapping seamlessly around every street corner!
      for (const kf of jc.kerbFillets) {
        const arc = kf.arc
        const outArc = kf.outerArc
        if (!arc || arc.length < 2) continue
        const topCol = kf.isTarmac ? flagstoneCol : pathStoneCol
        const h0 = kf.hStart ?? kf.height ?? (jc.hasTarmac ? 0.12 : 0.08)
        const h1 = kf.hEnd   ?? kf.height ?? (jc.hasTarmac ? 0.12 : 0.08)
        const kw = kf.kerbW || 0.24
        const nSeg = arc.length - 1
        const lerpKerb = (inPt, outPt) => {
          const dx = outPt[0] - inPt[0], dz = outPt[1] - inPt[1]
          const dist = Math.hypot(dx, dz)
          if (dist < 1e-4) return inPt
          const f = Math.min(0.65, kw / dist)
          return [inPt[0] + dx * f, inPt[1] + dz * f]
        }
        for (let i = 0; i < nSeg; i++) {
          const a = arc[i], b = arc[i + 1]
          const ha = h0 + (h1 - h0) * (i / nSeg)
          const hb = h0 + (h1 - h0) * ((i + 1) / nSeg)
          const kha = ha + 0.008, khb = hb + 0.008
          let ao, bo
          if (outArc && outArc.length === arc.length) {
            ao = outArc[i]; bo = outArc[i + 1]
          } else {
            let dx = b[0] - a[0], dz = b[1] - a[1]
            const l = Math.hypot(dx, dz) || 1; dx /= l; dz /= l
            const ox = dz, oz = -dx
            ao = [a[0] + ox * 0.65, a[1] + oz * 0.65]
            bo = [b[0] + ox * 0.65, b[1] + oz * 0.65]
          }
          const aK = lerpKerb(a, ao), bK = lerpKerb(b, bo)
          // Granite kerbstone band hugging the rounded street corner
          stream.quad(
            [a[0], kha, a[1]], [b[0], khb, b[1]],
            [bK[0], khb, bK[1]], [aK[0], kha, aK[1]],
            graniteKerb, 13, 0, [0, 1, 0]
          )
          // Curved flagstone sidewalk slab behind the kerbstone (meets straight sidewalks vertex-for-vertex!)
          stream.quad(
            [aK[0], ha, aK[1]], [bK[0], hb, bK[1]],
            [bo[0], hb, bo[1]], [ao[0], ha, ao[1]],
            topCol, 13, 0, [0, 1, 0]
          )
          // Inner curved stone kerb step riser facing carriageway
          stream.quad(
            [a[0], 0.015, a[1]], [b[0], 0.015, b[1]],
            [b[0], khb, b[1]], [a[0], kha, a[1]],
            kerbFaceCol, 13, 0
          )
          // Outer back edge skirt
          stream.quad(
            [ao[0], 0.0, ao[1]], [bo[0], 0.0, bo[1]],
            [bo[0], hb, bo[1]], [ao[0], ha, ao[1]],
            kerbFaceCol, 13, 0
          )
        }
      }
    }

    // British Give-Way / Stop Bar markings right at junction entrances!
    const my = 0.040
    for (const sb of jc.stopBars) {
      const nx = -sb.dz, nz = sb.dx // perpendicular across carriageway
      if (sb.dashed) {
        // Double dashed Give-Way markings across minor road!
        const nSeg = Math.max(3, Math.floor((sb.halfW * 2) / 0.9))
        for (const rowOff of [-0.18, 0.18]) {
          for (let k = 0; k < nSeg; k++) {
            const u0 = -sb.halfW + (k / nSeg) * sb.halfW * 2 + 0.08
            const u1 = -sb.halfW + ((k + 0.65) / nSeg) * sb.halfW * 2
            const bx2 = sb.cx + sb.dx * rowOff, bz2 = sb.cz + sb.dz * rowOff
            stream.quad(
              [bx2 + nx * u0 - sb.dx * 0.09, my, bz2 + nz * u0 - sb.dz * 0.09],
              [bx2 + nx * u1 - sb.dx * 0.09, my, bz2 + nz * u1 - sb.dz * 0.09],
              [bx2 + nx * u1 + sb.dx * 0.09, my, bz2 + nz * u1 + sb.dz * 0.09],
              [bx2 + nx * u0 + sb.dx * 0.09, my, bz2 + nz * u0 + sb.dz * 0.09],
              PALETTE.chalk, 13, 0, [0, 1, 0]
            )
          }
        }
      } else {
        // Crisp solid Stop Line across crossroad arm
        stream.quad(
          [sb.cx - nx * sb.halfW - sb.dx * 0.16, my, sb.cz - nz * sb.halfW - sb.dz * 0.16],
          [sb.cx + nx * sb.halfW - sb.dx * 0.16, my, sb.cz + nz * sb.halfW - sb.dz * 0.16],
          [sb.cx + nx * sb.halfW + sb.dx * 0.16, my, sb.cz + nz * sb.halfW + sb.dz * 0.16],
          [sb.cx - nx * sb.halfW + sb.dx * 0.16, my, sb.cz - nz * sb.halfW + sb.dz * 0.16],
          PALETTE.chalk, 13, 0, [0, 1, 0]
        )
      }
    }

    // Pedestrian Zebra Crossings!
    for (const zc of jc.crossings) {
      const nx = -zc.dz, nz = zc.dx
      const stripeCount = Math.max(4, Math.floor((zc.halfW * 2) / 0.85))
      const step = (zc.halfW * 2) / stripeCount
      for (let k = 0; k < stripeCount; k++) {
        const u = -zc.halfW + (k + 0.5) * step
        const sw2 = 0.21, sl2 = 0.82
        const sx = zc.cx + nx * u, sz = zc.cz + nz * u
        stream.quad(
          [sx - nx * sw2 - zc.dx * sl2, my, sz - nz * sw2 - zc.dz * sl2],
          [sx + nx * sw2 - zc.dx * sl2, my, sz + nz * sw2 - zc.dz * sl2],
          [sx + nx * sw2 + zc.dx * sl2, my, sz + nz * sw2 + zc.dz * sl2],
          [sx - nx * sw2 + zc.dx * sl2, my, sz - nz * sw2 + zc.dz * sl2],
          PALETTE.chalk, 13, 0, [0, 1, 0]
        )
      }
    }
  }

  // 6. Constant Arc-Length Dashed Centerlines (strictly stopping before every junction apron!)
  const my = 0.040
  for (const mk of net.markings) {
    let dx = mk.bx - mk.ax, dz = mk.bz - mk.az
    const l = Math.hypot(dx, dz) || 1; dx /= l; dz /= l
    const nx = -dz * mk.halfW, nz = dx * mk.halfW
    stream.quad(
      [mk.ax + nx, my, mk.az + nz], [mk.bx + nx, my, mk.bz + nz],
      [mk.bx - nx, my, mk.bz - nz], [mk.ax - nx, my, mk.az - nz],
      PALETTE.chalk, 13, 0, [0, 1, 0]
    )
  }
}

// ---------------------------------------------------------------------------
// TACTICAL ROADBLOCK / MILITIA BARRICADE & URBAN WFC RENDERER
// ---------------------------------------------------------------------------
function drawRoadblock3D(stream, rb) {
  const f = stream.frame(rb.cx, 0.03, rb.cz, rb.angle, 1)
  const hw = Math.max(2.6, rb.halfW - 0.35)
  const drawJersey = (u, v, yaw = 0) => {
    const jf = f.local(u, 0, v, yaw, 1)
    // Heavy trapezoidal concrete New Jersey barrier (flared base + tapered upper wall + hazard reflectors!)
    jf.box(0, 0, 0, 2.05, 0.24, 0.62, PALETTE.smoke, 55, 1)
    jf.box(0, 0.24, 0, 2.00, 0.36, 0.44, PALETTE.zinc, 55, 1)
    jf.box(0, 0.60, 0, 1.96, 0.34, 0.26, PALETTE.chalk, 55, 1)
    // High-vis diagonal orange/white reflectors on top edge
    jf.box(-0.62, 0.72, 0.14, 0.36, 0.14, 0.04, PALETTE.oxide, 13, 1)
    jf.box(0.62,  0.72, 0.14, 0.36, 0.14, 0.04, PALETTE.gold, 74, 1)
    jf.box(-0.62, 0.72, -0.14, 0.36, 0.14, 0.04, PALETTE.gold, 74, 1)
    jf.box(0.62,  0.72, -0.14, 0.36, 0.14, 0.04, PALETTE.oxide, 13, 1)
  }
  const drawSawhorse = (u, v, yaw = 0) => {
    const sf = f.local(u, 0, v, yaw, 1)
    for (const sx of [-0.72, 0.72]) {
      sf.box(sx, 0, -0.22, 0.07, 0.96, 0.07, PALETTE.iron, 3, 1)
      sf.box(sx, 0,  0.22, 0.07, 0.96, 0.07, PALETTE.iron, 3, 1)
    }
    sf.box(0, 0.68, 0, 1.72, 0.24, 0.10, PALETTE.chalk, 13, 1)
    for (const sx of [-0.54, 0, 0.54]) sf.box(sx, 0.68, 0, 0.28, 0.25, 0.12, PALETTE.oxide, 13, 1)
    // Flashing amber warning lamp clipped to sawhorse top!
    sf.box(0, 0.92, 0, 0.16, 0.14, 0.14, PALETTE.gold, 74, 1)
  }

  // Staggered chicane: left bank at v = -1.55, right bank at v = +1.65 (leaves 1.8m infantry S-weave!)
  drawJersey(-hw + 1.05, -1.55, 0.08)
  if (hw > 3.1) drawJersey(-hw + 3.25, -1.35, -0.06)
  drawJersey(hw - 1.05,  1.65, -0.08)
  if (hw > 3.1) drawJersey(hw - 3.25,  1.45, 0.06)

  // Red-and-white striped sawhorse barricades framing the checkpoint weave
  drawSawhorse(hw - 1.1, -1.55, -0.22)
  drawSawhorse(-hw + 1.1, 1.65,  0.22)

  // Stacked tyre / sandbag cover behind the right chicane bank
  for (let k = 0; k < 3; k++) {
    f.cyl(hw - 0.65, k * 0.24, 2.35, 0.34, 0.22, PALETTE.tar, 13, 10)
  }
  f.box(-hw + 0.85, 0, -2.25, 1.35, 0.42, 0.52, PALETTE.ochre, 13, 1)
  f.box(-hw + 0.85, 0.42, -2.25, 1.15, 0.34, 0.46, PALETTE.cream, 13, 1)

  // Militia floodlight & crimson/amber strobe tripod mast!
  const mx = hw - 0.55, mz = -2.35
  f.cyl(mx, 0, mz, 0.055, 2.55, PALETTE.slate, 3, 6)
  f.box(mx, 2.45, mz, 0.46, 0.26, 0.22, PALETTE.iron, 3, 1)
  f.box(mx, 2.50, mz + 0.12, 0.36, 0.16, 0.05, PALETTE.gold, 74, 1)
  f.box(mx, 2.74, mz, 0.14, 0.16, 0.14, PALETTE.rose, 74, 1)
}

function buildUrbanOverlayGeometry(stream, urban, assetCache) {
  if (!urban) return
  // 0. Gas Station Forecourt IN / OUT Dropped-Kerb Crossover Lanes (tarmac ramp + granite splay cheeks + arrows!)
  for (const co of urban.forecourtCrossovers || []) {
    const f = stream.frame(co.cx, 0, co.cz, co.angle, 0)
    // Flush dark tarmac driveway crossing the sidewalk from road (y=0.03) straight onto forecourt apron (y=0.055)!
    f.box(0, 0.028, 0, co.width, 0.030, co.depth, [0.15, 0.17, 0.22], 2, 0)
    // Beveled granite dropped-kerb cheek strips framing both edges of the driveway!
    for (const s of [-1, 1]) {
      f.box(s * (co.width * 0.5 + 0.15), 0.015, 0, 0.30, 0.075, co.depth - 0.12, [0.56, 0.58, 0.62], 13, 0)
    }
    // Yellow roadside keep-clear band along the road lip + crisp white directional IN/OUT chevron arrow!
    f.box(0, 0.060, -co.depth * 0.5 + 0.24, co.width - 0.25, 0.006, 0.16, PALETTE.gold, 13, 0)
    const dir = co.isIn ? 1 : -1
    f.box(0, 0.061, 0, 0.24, 0.006, 1.45, PALETTE.chalk, 13, 0)
    for (const s of [-1, 1]) {
      const af = f.local(s * 0.32, 0.061, dir * 0.44, s * dir * 0.68, 0)
      af.box(0, 0, 0, 0.20, 0.006, 0.78, PALETTE.chalk, 13, 0)
    }
  }

  // 1. White painted Car Park bay lines & concrete wheel-stop curbs
  const my = 0.038
  for (const bl of urban.bayLines || []) {
    let dx = bl.bx - bl.ax, dz = bl.bz - bl.az
    const l = Math.hypot(dx, dz) || 1; dx /= l; dz /= l
    const nx = -dz * 0.06, nz = dx * 0.06
    stream.quad(
      [bl.ax + nx, my, bl.az + nz], [bl.bx + nx, my, bl.bz + nz],
      [bl.bx - nx, my, bl.bz - nz], [bl.ax - nx, my, bl.az - nz],
      PALETTE.chalk, 13, 0, [0, 1, 0]
    )
  }
  for (const ws of urban.wheelStops || []) {
    const f = stream.frame(ws.cx, 0.02, ws.cz, ws.angle, 1)
    f.box(0, 0, 0, 1.65, 0.14, 0.18, PALETTE.smoke, 55, 1)
    f.box(0, 0.12, 0, 0.38, 0.03, 0.19, PALETTE.gold, 13, 1)
  }

  // 2. WFC Lot Perimeter Walls, Street-Lining Boundary Walls & Occasional Old Gates!
  for (const w of urban.autoWalls || []) {
    buildWallSegment(stream, w.ax, w.az, w.bx, w.bz, w.wallType)
  }

  // 3. Tactical Road Blocks & Militia Barricades!
  for (const rb of urban.roadblocks || []) {
    drawRoadblock3D(stream, rb)
  }

  // 4. Auto-Placed Street-Parked Cars, Car Park Cars, Yard Skips/Trucks & Plaza Benches/Trees!
  for (const p of urban.autoProps || []) {
    const key = `${p.source}:${p.assetId}`
    const ext = assetCache.get(key)
    const sc = p.scale || 1
    if (ext && ext.pos) {
      stream.addExternalMesh(ext, p.x, p.y || 0, p.z, p.angle || 0, sc, 1)
    } else if (p.assetId === 'saloon' || p.assetId === 'van') {
      // Crisp 80s wedge vehicle silhouette while GLB streams!
      const f = stream.frame(p.x, 0.03, p.z, p.angle || 0, 1)
      const isVan = p.assetId === 'van'
      const bodyCol = isVan ? PALETTE.cream : ((Math.abs(Math.round(p.x * 7)) % 3) === 0 ? PALETTE.oxide : (Math.abs(Math.round(p.z * 5)) % 2 ? PALETTE.brine : PALETTE.slate))
      f.box(0, 0.24, 0, isVan ? 2.0 : 1.85, isVan ? 1.75 : 0.72, isVan ? 4.6 : 4.35, bodyCol, 13, 1)
      if (!isVan) f.box(0, 0.96, -0.15, 1.62, 0.52, 2.05, PALETTE.glass, 59, 1)
      for (const sx of [-0.9, 0.9]) for (const sz of [-1.4, 1.4]) f.cyl(sx, 0.02, sz, 0.32, 0.22, PALETTE.tar, 13, 8)
    } else {
      const b = p.bounds || [1, 1, 1]
      const f = stream.frame(p.x, p.y || 0, p.z, p.angle || 0, 1)
      f.box(0, 0, 0, b[0] * sc, b[1] * sc, b[2] * sc, PALETTE.brine, 13, 1)
    }
  }
}

// ---------------------------------------------------------------------------
// INCREMENTAL CHUNKED SCENE BUILDER (Handles 300+ building full districts in <5ms!)
// ---------------------------------------------------------------------------
export function buildWorldStaticChunk(scene, assetCache, roadNetwork = null, urban = null) {
  const stream = new MeshStream(16384)
  buildGroundStrokes(stream, scene.strokes, roadNetwork)
  buildUrbanOverlayGeometry(stream, urban, assetCache)
  buildWorldVista(stream, scene, roadNetwork)
  for (const w of scene.walls || []) {
    const pts = sampleStroke(w, 2.0)
    for (let i = 0; i + 1 < pts.length; i++) {
      buildWallSegment(stream, pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], w.wallType, w.panelWidth || null)
    }
  }
  for (const p of scene.props || []) {
    const key = `${p.source}:${p.assetId}`
    const ext = assetCache.get(key)
    const sc = p.scale || 1
    if (ext && ext.pos) {
      stream.addExternalMesh(ext, p.x, p.y || 0, p.z, p.angle || 0, sc, 1)
    } else {
      const b = p.bounds || [1, 1, 1]
      const f = stream.frame(p.x, p.y || 0, p.z, p.angle || 0, 1)
      f.box(0, 0, 0, b[0] * sc, b[1] * sc, b[2] * sc, PALETTE.brine, 13, 1)
    }
  }
  for (const m of scene.markers || []) {
    if (m.kind === 'roadblock') continue // rendered as real 3D concrete barricade!
    const mt = MARKER_TYPES[m.kind] || MARKER_TYPES.player_spawn
    const hex = mt.color
    const rgb = [
      parseInt(hex.slice(1, 3), 16) / 255,
      parseInt(hex.slice(3, 5), 16) / 255,
      parseInt(hex.slice(5, 7), 16) / 255
    ]
    const f = stream.frame(m.x, 0.08, m.z, 0, 3)
    f.cyl(0, 0, 0, 0.45, 2.8, rgb, 74, 8, 0.08, 3)
  }
  return stream.trim()
}

export function buildBuildingChunks(b, assetCache) {
  const shell = new MeshStream(2048)
  const interior = new MeshStream(2048)
  buildBuildingGeometry(shell, b, assetCache)
  buildBuildingInterior(interior, b, assetCache)
  return {
    shell: transformInterleavedVerts(shell.trim(), b.transform),
    interior: transformInterleavedVerts(interior.trim(), b.transform)
  }
}

// Backwards-compatible monolithic builder (used by automated tests / single-buffer export)
export function buildSceneMesh(scene, solved, assetCache) {
  const stream = new MeshStream(24000)
  buildGroundStrokes(stream, scene.strokes, solved.roadNetwork)
  buildUrbanOverlayGeometry(stream, solved.urban, assetCache)
  buildWorldVista(stream, scene, solved.roadNetwork)
  for (const b of solved.buildings) {
    const bStream = new MeshStream(4096)
    buildBuildingGeometry(bStream, b, assetCache)
    buildBuildingInterior(bStream, b, assetCache)
    const verts = transformInterleavedVerts(bStream.trim(), b.transform)
    const nVerts = verts.length / 11
    stream.ensure(nVerts)
    stream.data.set(verts, stream.count * 11)
    stream.count += nVerts
  }
  for (const w of scene.walls || []) {
    const pts = sampleStroke(w, 2.0)
    for (let i = 0; i + 1 < pts.length; i++) {
      buildWallSegment(stream, pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], w.wallType, w.panelWidth || null)
    }
  }
  for (const p of scene.props || []) {
    const key = `${p.source}:${p.assetId}`
    const ext = assetCache.get(key)
    const sc = p.scale || 1
    if (ext && ext.pos) stream.addExternalMesh(ext, p.x, p.y || 0, p.z, p.angle || 0, sc, 1)
  }
  return stream.trim()
}
