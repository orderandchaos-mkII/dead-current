// 3-Layer Diegetic Map Boundaries, Unreachable Distant City Skyline & Waterfront Harbour Vista
// (Docks, Moored Boats, Towering Lattice Dock Cranes, Grain Silos, OMEX Tank Farm & Orwell Estuary Bridge!)
import { PALETTE, tint } from './catalogue.js'

const PI = Math.PI

function hashU(n) {
  let x = (n | 0) ^ 0x9e3779b9
  x = Math.imul(x ^ (x >>> 16), 0x7feb352d)
  x = Math.imul(x ^ (x >>> 15), 0x846ca68b)
  return ((x ^ (x >>> 16)) >>> 0)
}

function drawWatchtower(stream, x, z, yaw) {
  const f = stream.frame(x, 0, z, yaw, 1)
  for (const sx of [-1.15, 1.15]) for (const sz of [-1.15, 1.15]) f.box(sx, 0, sz, 0.34, 6.2, 0.34, PALETTE.smoke, 55, 1)
  f.box(0, 2.8, 0, 2.6, 0.24, 2.6, PALETTE.iron, 3, 1)
  f.box(0, 6.0, 0, 3.4, 0.35, 3.4, PALETTE.smoke, 55, 1)
  f.box(0, 6.35, 0, 3.0, 1.15, 3.0, PALETTE.zinc, 55, 1)
  f.box(0, 7.50, 0, 3.08, 0.85, 3.08, PALETTE.glass, 59, 1)
  f.box(0, 8.35, 0, 3.5, 0.32, 3.5, PALETTE.tar, 13, 1)
  f.cyl(0, 8.67, 0, 0.12, 1.8, PALETTE.iron, 3, 6, 0.08, 1)
  f.box(0, 10.45, 0, 0.32, 0.32, 0.32, PALETTE.rose, 74, 1)
  f.box(0, 6.1, 1.75, 0.55, 0.28, 0.22, PALETTE.gold, 74, 1)
}

function drawDistantBlock(stream, x, z, w, d, h, yaw, seed) {
  const f = stream.frame(x, 0, z, yaw, 1)
  const cols = [PALETTE.slate, PALETTE.smoke, PALETTE.clay, PALETTE.dust, PALETTE.brine, PALETTE.iron]
  const col = tint(cols[seed % cols.length], 0.72)
  const mat = seed % 3 === 0 ? 58 : seed % 3 === 1 ? 55 : 56
  f.box(0, 0, 0, w, h, d, col, mat, 1)
  f.box(0, h, 0, w + 0.3, 0.35, d + 0.3, PALETTE.tar, 13, 1)
  const floors = Math.max(1, Math.min(8, Math.floor(h / 3.4)))
  const winW = Math.max(1.2, Math.min(2.4, w * 0.16))
  const nCols = Math.max(2, Math.min(6, Math.floor(w / (winW + 1.4))))
  for (let fl = 1; fl < floors; fl++) {
    const wy = fl * 3.3 + 0.4
    if (wy + 1.2 >= h) break
    for (let ci = 0; ci < nCols; ci++) {
      const wh = hashU(seed + fl * 31 + ci * 17)
      if ((wh % 5) >= 2) continue
      const wx = -w * 0.38 + (ci / Math.max(1, nCols - 1)) * (w * 0.76)
      const wcol = (wh % 7) === 0 ? PALETTE.blue : PALETTE.gold
      f.box(wx, wy, d * 0.5 + 0.06, winW, 1.15, 0.08, tint(wcol, 0.85), 74, 1)
      f.box(wx, wy, -d * 0.5 - 0.06, winW, 1.15, 0.08, tint(wcol, 0.85), 74, 1)
    }
  }
  if ((seed % 4) === 0 && h > 11) {
    f.box(0, h + 0.35, 0, w * 0.38, 2.2, d * 0.38, PALETTE.smoke, 55, 1)
    if (h > 18) {
      f.cyl(w * 0.25, h + 0.35, 0, 0.12, 4.5, PALETTE.iron, 3, 6, 0.06, 1)
      f.box(w * 0.25, h + 4.85, 0, 0.34, 0.34, 0.34, PALETTE.rose, 74, 1)
    }
  }
}

function drawSmokestack(stream, x, z, h) {
  const f = stream.frame(x, 0, z, 0, 1)
  f.box(0, 0, 0, 5.2, 4.5, 5.2, PALETTE.clay, 58, 1)
  f.cyl(0, 4.5, 0, 1.85, h, PALETTE.clay, 58, 10, 0.95, 1)
  f.cyl(0, 4.5 + h - 2.2, 0, 1.12, 1.1, PALETTE.chalk, 13, 10, 1.08, 1)
  f.cyl(0, 4.5 + h - 0.6, 0, 1.05, 0.65, PALETTE.rose, 74, 10, 1.05, 1)
}

function drawTankFarm(stream, cx, cz, seed) {
  const f = stream.frame(cx, 0, cz, 0, 1)
  f.box(0, 0, 0, 52, 0.12, 36, [0.24, 0.26, 0.30], 55, 1)
  f.box(0, 0, -18, 52, 1.6, 0.5, PALETTE.smoke, 55, 1)
  f.box(0, 0, 18, 52, 1.6, 0.5, PALETTE.smoke, 55, 1)
  f.box(-26, 0, 0, 0.5, 1.6, 36, PALETTE.smoke, 55, 1)
  f.box(26, 0, 0, 0.5, 1.6, 36, PALETTE.smoke, 55, 1)
  const tanks = [[-16, -8.5, 6.8, 10.5], [0, -8.5, 7.6, 12], [16, -8.5, 6.2, 9.8], [-14, 8, 5.8, 9.5], [2, 8.5, 6.6, 11.2], [16.5, 8, 5.2, 8.8]]
  tanks.forEach(([tx, tz, r, h], i) => {
    const col = ((i + seed) % 2 === 0) ? PALETTE.chalk : PALETTE.zinc
    f.cyl(tx, 0.12, tz, r, h, tint(col, 0.86), 55, 14, r, 1)
    f.cyl(tx, 0.12 + h, tz, r * 0.96, 1.1, tint(PALETTE.smoke, 0.9), 13, 14, r * 0.22, 1)
    f.cyl(tx, 0.12 + h - 0.85, tz, r + 0.08, 0.45, PALETTE.oxide, 13, 14, r + 0.08, 1)
  })
}

function drawPowerPylon(stream, x, z, yaw) {
  const f = stream.frame(x, 0, z, yaw, 1)
  for (const sx of [-1, 1]) for (const sz of [-1, 1]) {
    f.box(sx * 2.2, 0, sz * 2.2, 0.32, 12, 0.32, PALETTE.slate, 3, 1)
    f.box(sx * 1.4, 12, sz * 1.4, 0.26, 12, 0.26, PALETTE.slate, 3, 1)
    f.box(sx * 0.75, 24, sz * 0.75, 0.22, 10, 0.22, PALETTE.slate, 3, 1)
  }
  for (const [y, span] of [[16, 13.5], [24, 15], [31, 11.5]]) {
    f.box(0, y, 0, span, 0.55, 0.7, PALETTE.iron, 3, 1)
    for (const sx of [-span * 0.48, span * 0.48]) f.cyl(sx, y - 1.1, 0, 0.16, 1.1, PALETTE.chalk, 13, 6, 0.16, 1)
  }
  f.box(0, 34.2, 0, 0.38, 0.38, 0.38, PALETTE.rose, 74, 1)
}

function drawTreelineBelt(stream, ax, az, bx, bz, seed) {
  const len = Math.hypot(bx - ax, bz - az)
  const count = Math.max(2, Math.floor(len / 6.5))
  for (let i = 0; i <= count; i++) {
    const t = i / count
    const h = hashU(seed + i * 29)
    const x = ax + (bx - ax) * t + ((h % 11) - 5) * 0.45
    const z = az + (bz - az) * t + (((h >>> 4) % 11) - 5) * 0.45
    const th = 6.5 + (h % 6) * 1.1
    const f = stream.frame(x, 0, z, 0, 1)
    f.cyl(0, 0, 0, 0.28, th * 0.42, PALETTE.wood, 57, 6, 0.18, 1)
    const c1 = (h % 2 === 0) ? PALETTE.moss : tint(PALETTE.leaf, 0.65)
    f.cyl(0, th * 0.32, 0, 2.7 + (h % 3) * 0.5, th * 0.55, c1, 13, 7, 1.2, 1)
    f.cyl(0, th * 0.72, 0, 1.8, th * 0.36, tint(PALETTE.leaf, 0.78), 13, 7, 0.3, 1)
  }
}

function drawDockCrane(stream, x, z, yaw, tone) {
  const f = stream.frame(x, 0, z, yaw, 1)
  for (const sx of [-4.5, 4.5]) {
    f.box(sx, 0, 0, 1.4, 1.4, 12.5, PALETTE.tar, 3, 1)
    for (const sz of [-4.8, 4.8]) f.box(sx, 1.4, sz, 0.85, 16, 0.85, tone, 3, 1)
  }
  f.box(0, 14.5, -4.8, 10.2, 1.4, 1.1, tone, 3, 1)
  f.box(0, 14.5, 4.8, 10.2, 1.4, 1.1, tone, 3, 1)
  f.box(-4.5, 14.5, 0, 1.1, 1.4, 10.8, tone, 3, 1)
  f.box(4.5, 14.5, 0, 1.1, 1.4, 10.8, tone, 3, 1)
  f.box(0, 16.0, 0, 9.2, 1.2, 9.2, PALETTE.slate, 3, 1)
  for (const sx of [-2.6, 2.6]) for (const sz of [-2.6, 2.6]) f.box(sx, 17.2, sz, 0.62, 19.5, 0.62, tone, 3, 1)
  for (const y of [22, 28, 34]) {
    f.box(0, y, -2.6, 5.8, 0.45, 0.45, tone, 3, 1)
    f.box(0, y, 2.6, 5.8, 0.45, 0.45, tone, 3, 1)
    f.box(-2.6, y, 0, 0.45, 0.45, 5.8, tone, 3, 1)
    f.box(2.6, y, 0, 0.45, 0.45, 5.8, tone, 3, 1)
  }
  f.box(0, 21.5, -4.2, 3.4, 2.8, 3.0, PALETTE.chalk, 13, 1)
  f.box(0, 22.1, -5.75, 2.8, 1.5, 0.12, PALETTE.gold, 74, 1)
  f.box(0, 28.5, -8.5, 2.6, 1.6, 44.0, tone, 3, 1)
  f.box(0, 27.6, -24.0, 2.2, 0.9, 3.2, PALETTE.gold, 13, 1)
  f.box(0, 14.0, -24.0, 0.12, 13.6, 0.12, PALETTE.tar, 3, 1)
  f.box(0, 13.2, -24.0, 2.6, 0.7, 5.5, PALETTE.gold, 13, 1)
  f.box(0, 27.0, 12.0, 4.6, 3.2, 4.4, PALETTE.smoke, 55, 1)
  f.box(0, 36.5, 0, 4.8, 1.2, 4.8, tone, 3, 1)
  f.box(0, 37.8, 0, 0.55, 0.65, 0.55, PALETTE.rose, 74, 1)
}

function drawBoat(stream, x, z, yaw, kind) {
  const f = stream.frame(x, 0, z, yaw, 1)
  if (kind === 0) {
    // Fishing Trawler / Harbour Workboat
    f.box(0, 0.05, 0, 4.2, 1.45, 13.2, PALETTE.ocean, 13, 1)
    f.box(0, 0.05, 7.2, 2.8, 1.55, 2.6, PALETTE.ocean, 13, 1)
    f.box(0, 1.48, 0, 3.8, 0.14, 12.8, PALETTE.wood, 57, 1)
    f.box(0, 1.62, -2.4, 2.9, 2.35, 3.8, PALETTE.chalk, 13, 1)
    f.box(0, 2.75, -0.45, 2.4, 0.85, 0.10, PALETTE.gold, 74, 1)
    f.box(0, 3.97, -2.4, 3.1, 0.18, 4.0, PALETTE.oxide, 13, 1)
    f.cyl(0, 4.15, -1.8, 0.10, 4.8, PALETTE.zinc, 3, 6, 0.06, 1)
    f.box(0, 8.95, -1.8, 0.22, 0.22, 0.22, PALETTE.gold, 74, 1)
    f.box(-1.55, 3.2, -2.2, 0.18, 0.18, 0.18, PALETTE.rose, 74, 1)
    f.box(1.55, 3.2, -2.2, 0.18, 0.18, 0.18, PALETTE.mint, 74, 1)
  } else if (kind === 1) {
    // Coastal Cargo Freighter / Container Barge
    f.box(0, 0.05, 0, 9.2, 2.8, 34.0, PALETTE.oxide, 56, 1)
    f.box(0, 0.05, 18.8, 6.2, 3.0, 5.2, PALETTE.oxide, 56, 1)
    f.box(0, 2.85, 0, 8.6, 0.20, 33.2, PALETTE.slate, 3, 1)
    const ccols = [PALETTE.brine, PALETTE.gold, PALETTE.ocean, PALETTE.clay]
    ;[-3.5, 4.0, 11.2].forEach((cz, ci) => {
      f.box(-1.9, 3.05, cz, 2.8, 2.6, 6.2, ccols[ci % ccols.length], 56, 1)
      f.box(1.9, 3.05, cz, 2.8, 2.6, 6.2, ccols[(ci + 2) % ccols.length], 56, 1)
      if (ci < 2) f.box(0, 5.65, cz, 2.8, 2.6, 6.2, ccols[(ci + 1) % ccols.length], 56, 1)
    })
    f.box(0, 3.05, -12.8, 7.6, 6.8, 6.4, PALETTE.chalk, 13, 1)
    f.box(0, 8.2, -9.55, 6.4, 1.1, 0.14, PALETTE.gold, 74, 1)
    f.cyl(0, 9.85, -14.0, 1.15, 3.8, PALETTE.oxide, 13, 10, 0.95, 1)
    f.box(0, 13.8, -12.5, 0.35, 0.35, 0.35, PALETTE.rose, 74, 1)
  } else {
    // Marina Cruiser / Sailboat
    f.box(0, 0.05, 0, 2.7, 0.95, 8.6, PALETTE.chalk, 13, 1)
    f.box(0, 0.05, 5.0, 1.6, 1.02, 2.0, PALETTE.chalk, 13, 1)
    f.box(0, 1.0, -0.8, 2.1, 1.05, 3.6, PALETTE.cream, 13, 1)
    f.box(0, 1.4, 1.05, 1.6, 0.45, 0.08, PALETTE.blue, 74, 1)
    f.cyl(0, 2.05, 0.6, 0.07, 7.8, PALETTE.zinc, 3, 6, 0.04, 1)
  }
}

function drawContainerStack(stream, cx, cz, yaw, seed) {
  const f = stream.frame(cx, 0, cz, yaw, 1)
  const cols = [PALETTE.oxide, PALETTE.brine, PALETTE.gold, PALETTE.ocean, PALETTE.clay]
  for (let row = 0; row < 3; row++) {
    const rx = (row - 1) * 3.1
    const stackH = 1 + (hashU(seed + row * 13) % 3)
    for (let lv = 0; lv < stackH; lv++) {
      f.box(rx, lv * 2.62, 0, 2.6, 2.58, 12.2, cols[(seed + row * 3 + lv) % cols.length], 56, 1)
    }
  }
}

export function buildWorldVista(stream, scene, roadNet) {
  if (!roadNet || (!roadNet.roads?.length && !Object.keys(scene?.cells || {}).length)) return
  let px0 = Infinity, pz0 = Infinity, px1 = -Infinity, pz1 = -Infinity
  for (const r of roadNet.roads || []) {
    for (const p of r.pts) {
      if (p[0] < px0) px0 = p[0]; if (p[0] > px1) px1 = p[0]
      if (p[1] < pz0) pz0 = p[1]; if (p[1] > pz1) pz1 = p[1]
    }
  }
  if (!Number.isFinite(px0)) return

  let hasSouthWater = false, waterZ0 = pz1 + 8
  for (const cz of roadNet.closedZones || []) {
    if (!cz.gt.water) continue
    let maxZ = -Infinity, minZ = Infinity
    for (const p of cz.pts) { if (p[1] > maxZ) maxZ = p[1]; if (p[1] < minZ) minZ = p[1] }
    if (maxZ >= pz1 - 15) { hasSouthWater = true; waterZ0 = Math.min(waterZ0, minZ) }
  }
  for (const o of roadNet.otherOpen || []) {
    if (!o.gt.water) continue
    const avgZ = o.pts.reduce((acc, p) => acc + p[1], 0) / Math.max(1, o.pts.length)
    if (avgZ >= pz1 - 20) { hasSouthWater = true; waterZ0 = Math.min(waterZ0, avgZ - o.halfW) }
  }

  const bx0 = px0 - 12, bx1 = px1 + 12, bz0 = pz0 - 12
  const bz1 = hasSouthWater ? waterZ0 : (pz1 + 12)

  // RING 1: Diegetic Perimeter Containment (Blast walls, guard watchtowers, dead-end quarantine barricades & treelines!)
  const drawCordon = (ax, az, bx, bz) => {
    const len = Math.hypot(bx - ax, bz - az)
    if (len < 4) return
    const f = stream.frame((ax + bx) * 0.5, 0, (az + bz) * 0.5, Math.atan2(bx - ax, bz - az), 1)
    f.box(0, 0, 0, 0.45, 3.1, len, PALETTE.smoke, 55, 1)
    f.box(0, 3.1, 0, 0.58, 0.18, len, PALETTE.slate, 13, 1)
    const posts = Math.max(2, Math.floor(len / 12))
    for (let i = 0; i <= posts; i++) {
      f.box(0, 0, (i / posts - 0.5) * len, 0.72, 3.45, 0.72, PALETTE.zinc, 55, 1)
    }
  }
  drawCordon(bx0, bz0, bx1, bz0)
  drawCordon(bx0, bz0, bx0, bz1)
  drawCordon(bx1, bz0, bx1, bz1)
  if (!hasSouthWater) drawCordon(bx0, bz1, bx1, bz1)

  drawWatchtower(stream, bx0 - 4, bz0 - 4, 0.75)
  drawWatchtower(stream, bx1 + 4, bz0 - 4, -0.75)
  drawWatchtower(stream, bx0 - 4, (bz0 + bz1) * 0.5, PI * 0.5)
  drawWatchtower(stream, bx1 + 4, (bz0 + bz1) * 0.5, -PI * 0.5)
  if (!hasSouthWater) {
    drawWatchtower(stream, bx0 - 4, bz1 + 4, 2.35)
    drawWatchtower(stream, bx1 + 4, bz1 + 4, -2.35)
  }

  for (const r of roadNet.roads || []) {
    if (r.pts.length < 2 || !r.isTarmac) continue
    for (const [idx, nbIdx] of [[0, 1], [r.pts.length - 1, r.pts.length - 2]]) {
      const ep = r.pts[idx], nb = r.pts[nbIdx]
      const nearEdge = ep[0] <= px0 + 10 || ep[0] >= px1 - 10 || ep[1] <= pz0 + 10 || (!hasSouthWater && ep[1] >= pz1 - 10)
      if (!nearEdge) continue
      const f = stream.frame(ep[0], 0, ep[1], Math.atan2(ep[0] - nb[0], ep[1] - nb[1]), 1)
      const span = r.halfW * 2.15
      f.box(0, 0, 0, span, 1.15, 0.85, PALETTE.smoke, 55, 1)
      f.box(0, 1.15, 0, span - 0.4, 0.22, 0.90, PALETTE.oxide, 13, 1)
      f.box(0, 0, 2.4, Math.min(7.2, span * 0.85), 2.55, 2.4, PALETTE.brine, 56, 1)
      f.cyl(-span * 0.44, 1.2, -0.4, 0.09, 1.8, PALETTE.iron, 3, 6, 0.07, 1)
      f.box(-span * 0.44, 3.05, -0.4, 0.28, 0.28, 0.28, PALETTE.rose, 74, 1)
    }
  }

  drawTreelineBelt(stream, bx0 - 8, bz0 - 8, bx1 + 8, bz0 - 8, 11)
  drawTreelineBelt(stream, bx0 - 8, bz0 - 4, bx0 - 8, bz1 + 4, 37)
  drawTreelineBelt(stream, bx1 + 8, bz0 - 4, bx1 + 8, bz1 + 4, 73)

  // RING 2: Unreachable Distant City Skyline, Smokestacks, OMEX Tank Farm, Pylons & Ring Viaduct!
  for (let tier = 0; tier < 2; tier++) {
    const zRow = bz0 - 34 - tier * 46
    for (let x = bx0 - 95, i = 0; x < bx1 + 95; i++) {
      const h = hashU(101 + tier * 53 + i * 19)
      const bw = 16 + (h % 18), bd = 12 + ((h >>> 4) % 12), bh = 8.5 + ((h >>> 8) % 18) + tier * 5
      drawDistantBlock(stream, x + bw * 0.5, zRow + ((h % 7) - 3) * 1.4, bw, bd, bh, ((h % 5) - 2) * 0.04, h)
      x += bw + 7.5 + ((h >>> 12) % 9)
    }
  }
  for (const [side, baseX] of [[-1, bx0 - 36], [1, bx1 + 36]]) {
    for (let tier = 0; tier < 2; tier++) {
      const xCol = baseX + side * (tier * 44)
      for (let z = bz0 - 10, i = 0; z < bz1 - 8; i++) {
        const h = hashU(409 + side * 131 + tier * 67 + i * 23)
        const bw = 14 + (h % 14), bd = 16 + ((h >>> 5) % 16), bh = 8 + ((h >>> 9) % 16) + tier * 4.5
        drawDistantBlock(stream, xCol, z + bd * 0.5, bw, bd, bh, 0, h)
        z += bd + 8 + ((h >>> 13) % 8)
      }
    }
  }

  drawSmokestack(stream, bx1 + 52, bz0 - 48, 34)
  drawSmokestack(stream, bx1 + 66, bz0 - 62, 28)
  drawSmokestack(stream, bx0 - 58, bz0 - 52, 32)
  drawTankFarm(stream, bx1 + 68, (bz0 + bz1) * 0.5 + 16, 7)

  // Elevated Concrete Northern Ring-Road Viaduct
  const vy = 9.5, vz = bz0 - 118, vlen = (bx1 - bx0) + 320
  const vf = stream.frame((bx0 + bx1) * 0.5, 0, vz, 0, 1)
  vf.box(0, vy, 0, vlen, 1.6, 13.5, PALETTE.smoke, 55, 1)
  vf.box(0, vy + 1.6, -6.5, vlen, 1.0, 0.45, PALETTE.zinc, 55, 1)
  vf.box(0, vy + 1.6, 6.5, vlen, 1.0, 0.45, PALETTE.zinc, 55, 1)
  for (let i = 0; i <= Math.floor(vlen / 28); i++) {
    const px = -vlen * 0.5 + i * 28
    vf.box(px, 0, -3.5, 1.8, vy, 1.8, PALETTE.smoke, 55, 1)
    vf.box(px, 0, 3.5, 1.8, vy, 1.8, PALETTE.smoke, 55, 1)
    vf.cyl(px, vy + 1.6, 0, 0.12, 6.4, PALETTE.iron, 3, 6, 0.08, 1)
    vf.box(px, vy + 8.0, 0, 1.4, 0.25, 0.55, PALETTE.gold, 74, 1)
  }
  for (let i = 0; i < 5; i++) drawPowerPylon(stream, bx0 - 130 + i * 95, bz0 - 150, 0)

  // RING 3: Waterfront Harbour, Timber Docks, Moored Boats, Opposite Port Cranes & Orwell Estuary Bridge!
  if (hasSouthWater) {
    const wzStart = waterZ0 + 4, oppDockZ = wzStart + 135
    stream.quad(
      [-420, 0.007, wzStart - 4], [420, 0.007, wzStart - 4],
      [420, 0.007, 420], [-420, 0.007, 420],
      [0.085, 0.185, 0.255], 6, 0, [0, 1, 0]
    )
    const piers = [
      [bx0 + 36, wzStart + 8, 36, 4.2],
      [bx0 + 96, wzStart + 4, 44, 4.8],
      [bx1 - 92, wzStart + 4, 40, 4.5],
      [bx1 - 30, wzStart + 12, 34, 4.2]
    ]
    piers.forEach(([px, pz, plen, pw], pi) => {
      const pf = stream.frame(px, 0, pz + plen * 0.5, 0, 1)
      pf.box(0, 0.55, 0, pw, 0.28, plen, PALETTE.wood, 57, 1)
      const nPile = Math.floor(plen / 5.5)
      for (let k = 0; k <= nPile; k++) {
        const zl = -plen * 0.5 + (k / nPile) * plen
        for (const sx of [-pw * 0.45, pw * 0.45]) pf.cyl(sx, 0, zl, 0.20, 1.15, PALETTE.tar, 57, 6, 0.18, 1)
        if (k % 3 === 0) {
          pf.cyl(0, 0.83, zl, 0.10, 0.95, PALETTE.iron, 3, 6, 0.08, 1)
          pf.box(0, 1.78, zl, 0.22, 0.22, 0.22, PALETTE.gold, 74, 1)
        }
      }
      drawBoat(stream, px - pw * 0.5 - 4.2, pz + plen * 0.45, pi % 2 === 0 ? 0.06 : PI - 0.05, pi % 2 === 0 ? 2 : 0)
      drawBoat(stream, px + pw * 0.5 + 4.6, pz + plen * 0.72, pi % 2 === 0 ? PI + 0.04 : -0.05, pi === 1 ? 0 : 2)
    })

    drawBoat(stream, -58, wzStart + 74, 1.48, 0)
    drawBoat(stream, 42, wzStart + 82, -1.62, 0)
    drawBoat(stream, -12, oppDockZ - 12, 1.57, 1)
    drawBoat(stream, 118, oppDockZ - 12, -1.57, 1)

    for (let i = 0; i < 5; i++) {
      const bf = stream.frame(-135 + i * 68, 0, wzStart + 64 + (i % 2) * 24, 0, 1)
      const bcol = i % 2 === 0 ? PALETTE.rose : PALETTE.mint
      bf.cyl(0, 0, 0, 0.85, 1.1, bcol, 13, 8, 0.65, 1)
      bf.cyl(0, 1.1, 0, 0.22, 1.4, PALETTE.iron, 3, 6, 0.14, 1)
      bf.box(0, 2.55, 0, 0.34, 0.34, 0.34, bcol, 74, 1)
    }

    const qf = stream.frame(0, 0, oppDockZ + 55, 0, 1)
    qf.box(0, 0, 0, 760, 2.2, 110, [0.24, 0.26, 0.30], 55, 1)
    qf.box(0, 2.2, -54.5, 760, 0.45, 1.2, PALETTE.zinc, 55, 1)
    for (const [cx, col, yaw] of [[-145, PALETTE.oxide, 0.12], [-78, PALETTE.ochre, -0.08], [-14, PALETTE.oxide, 0.04], [62, PALETTE.ocean, -0.10], [132, PALETTE.ochre, 0.08]]) {
      drawDockCrane(stream, cx, oppDockZ + 10, yaw, col)
    }

    const sf = stream.frame(-115, 2.2, oppDockZ + 44, 0, 1)
    for (let row = 0; row < 2; row++) for (let col = 0; col < 5; col++) {
      sf.cyl(col * 8.4 - 16.8, 0, row * 8.4 - 4.2, 4.0, 28, PALETTE.chalk, 55, 12, 4.0, 1)
    }
    sf.box(0, 28, 0, 42, 3.6, 12, PALETTE.slate, 56, 1)
    sf.box(0, 31.6, 0, 0.5, 0.5, 0.5, PALETTE.rose, 74, 1)

    drawContainerStack(stream, -42, oppDockZ + 36, 0, 3)
    drawContainerStack(stream, 22, oppDockZ + 34, 0, 11)
    drawContainerStack(stream, 94, oppDockZ + 38, 0, 23)
    drawDistantBlock(stream, 24, oppDockZ + 68, 64, 24, 14, 0, 19)
    drawDistantBlock(stream, -68, oppDockZ + 74, 52, 22, 13, 0, 27)
    drawDistantBlock(stream, 124, oppDockZ + 70, 58, 24, 15, 0, 35)
    drawTankFarm(stream, 195, oppDockZ + 52, 13)
    drawSmokestack(stream, -162, oppDockZ + 68, 38)

    // Monumental Distant Orwell Estuary Bridge!
    const brZ = oppDockZ + 140, brY = 26
    const brf = stream.frame(0, 0, brZ, 0, 1)
    brf.box(0, brY, 0, 780, 3.2, 16, PALETTE.smoke, 55, 1)
    brf.box(0, brY + 3.2, -7.6, 780, 1.2, 0.5, PALETTE.zinc, 55, 1)
    for (let i = -5; i <= 5; i++) {
      const px = i * 68
      brf.box(px, 0, -5, 3.2, brY, 3.2, PALETTE.smoke, 55, 1)
      brf.box(px, 0, 5, 3.2, brY, 3.2, PALETTE.smoke, 55, 1)
      brf.box(px, brY - 3, 0, 8.5, 3, 14, PALETTE.smoke, 55, 1)
      brf.cyl(px, brY + 3.2, 0, 0.16, 7.5, PALETTE.iron, 3, 6, 0.10, 1)
      brf.box(px, brY + 10.7, 0, 2.0, 0.35, 0.7, PALETTE.gold, 74, 1)
    }
  } else {
    // Land-locked district (Tower Ramparts): southern distant city blocks + iconic Orwell Dock cranes on far horizon!
    for (let tier = 0; tier < 2; tier++) {
      const zRow = bz1 + 34 + tier * 44
      for (let x = bx0 - 80, i = 0; x < bx1 + 80; i++) {
        const h = hashU(719 + tier * 43 + i * 29)
        const bw = 16 + (h % 16), bd = 13 + ((h >>> 4) % 12), bh = 9 + ((h >>> 8) % 17) + tier * 5
        drawDistantBlock(stream, x + bw * 0.5, zRow, bw, bd, bh, 0, h)
        x += bw + 8 + ((h >>> 12) % 8)
      }
    }
    drawDockCrane(stream, -65, bz1 + 145, 0.15, PALETTE.oxide)
    drawDockCrane(stream, 18, bz1 + 150, -0.10, PALETTE.ochre)
    drawDockCrane(stream, 96, bz1 + 142, 0.08, PALETTE.oxide)
  }
}
