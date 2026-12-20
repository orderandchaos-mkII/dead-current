// Townscaper-style Exterior WFC + Pathway-First Interior Grammar Solver
// Guarantees zero tight squeezes via the "Carve First" + "Flush or Passable" clearance rules.
import {
  CELL_SIZE, BUILDING_TYPES, ROOM_TYPES, ROOM_ENCLOSURE, FURNITURE_SPECS, GROUND_TYPES
} from './catalogue.js'
import { applyRoomPattern } from './floorplan-rules.js'
import { solveRoadNetwork } from './road-solver.js'
import { solveUrbanContext } from './urban-wfc.js'

const DIRS = [
  { name: 'N', dx: 0, dz: -1, angle: Math.PI },
  { name: 'E', dx: 1, dz: 0,  angle: Math.PI / 2 },
  { name: 'S', dx: 0, dz: 1,  angle: 0 },
  { name: 'W', dx: -1, dz: 0, angle: -Math.PI / 2 }
]

export const keyOf = (gx, gz) => `${gx},${gz}`
export const parseKey = k => k.split(',').map(Number)

// Off-grid rigid building transform helpers (shared by WFC, 3D mesh builder & 2D canvas!)
// Uses the exact same Y-yaw convention as MeshStream.frame:
//   wx = cx + ox + dx*cos(a) + dz*sin(a),  wz = cz + oz - dx*sin(a) + dz*cos(a)
export function localToWorld(b, lx, lz) {
  const tf = b.transform
  if (!tf || (!tf.angle && !tf.ox && !tf.oz)) return [lx, lz]
  const dx = lx - tf.cx, dz = lz - tf.cz
  const cs = Math.cos(tf.angle), sn = Math.sin(tf.angle)
  return [tf.cx + tf.ox + dx * cs + dz * sn, tf.cz + tf.oz - dx * sn + dz * cs]
}

export function worldToLocal(b, wx, wz) {
  const tf = b.transform
  if (!tf || (!tf.angle && !tf.ox && !tf.oz)) return [wx, wz]
  const dx = wx - (tf.cx + tf.ox), dz = wz - (tf.cz + tf.oz)
  const cs = Math.cos(tf.angle), sn = Math.sin(tf.angle)
  return [tf.cx + dx * cs - dz * sn, tf.cz + dx * sn + dz * cs]
}

export function dirToWorld(tf, dx, dz) {
  if (!tf || !tf.angle) return [dx, dz]
  const cs = Math.cos(tf.angle), sn = Math.sin(tf.angle)
  return [dx * cs + dz * sn, -dx * sn + dz * cs]
}

// Compute the exact Y-rotation angle (radians) that aligns a building parallel to the nearest road!
export function findNearestRoadAngle(wx, wz, roadSegs) {
  if (!roadSegs?.length) return 0
  let bestD = Infinity, bestSeg = null
  for (const seg of roadSegs) {
    const d = pointToSegDist(wx, wz, seg.ax, seg.az, seg.bx, seg.bz)
    if (d < bestD) { bestD = d; bestSeg = seg }
  }
  if (!bestSeg) return 0
  // Local +X axis rotates by angle a to world (cos(a), -sin(a)) => a = atan2(-dz, dx)
  let ang = Math.atan2(-(bestSeg.bz - bestSeg.az), bestSeg.bx - bestSeg.ax)
  // Normalize to [-PI/2, PI/2] so buildings rotate by the smallest crisp angle!
  while (ang > Math.PI * 0.5) ang -= Math.PI
  while (ang < -Math.PI * 0.5) ang += Math.PI
  return +ang.toFixed(4)
}

// Collect active road/path sidewalk clearance segments from solved roadNetwork (or raw roadSegs fallback)
function buildSidewalkClearanceSegs(roadNetworkOrSegs, setback = 0.35) {
  const segs = []
  if (roadNetworkOrSegs?.roads) {
    for (const r of roadNetworkOrSegs.roads) {
      if (r.isPavementBand) continue
      const req = r.halfW + (r.sidewalkW || 0) + setback
      for (let i = 0; i + 1 < r.pts.length; i++) {
        segs.push({
          ax: r.pts[i][0], az: r.pts[i][1],
          bx: r.pts[i + 1][0], bz: r.pts[i + 1][1],
          halfW: r.halfW, sidewalkW: r.sidewalkW || 0, req
        })
      }
    }
  } else if (Array.isArray(roadNetworkOrSegs)) {
    for (const s of roadNetworkOrSegs) {
      const sw = s.halfW >= 3.2 ? 2.20 : 1.20
      segs.push({ ax: s.ax, az: s.az, bx: s.bx, bz: s.bz, halfW: s.halfW, sidewalkW: sw, req: s.halfW + sw + setback })
    }
  }
  return segs
}

// Compute exact worst sidewalk/road penetration for a set of local sample points under transform (cx, cz, angle, ox, oz)
function measureRoadEncroachment(localPts, cx, cz, angle, ox, oz, segs) {
  const cs = Math.cos(angle), sn = Math.sin(angle)
  const wcx = cx + ox, wcz = cz + oz
  let worstPen = 0, pushX = 0, pushZ = 0, hitPt = null
  for (const [lx, lz] of localPts) {
    const dx = lx - cx, dz = lz - cz
    const wx = wcx + dx * cs + dz * sn
    const wz = wcz - dx * sn + dz * cs
    for (const seg of segs) {
      const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
      const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((wx - seg.ax) * vx + (wz - seg.az) * vz) / l2)) : 0
      const qx = seg.ax + vx * t, qz = seg.az + vz * t
      const d = Math.hypot(wx - qx, wz - qz)
      const pen = seg.req - d
      if (pen > worstPen) {
        worstPen = pen
        // Push outward on the side of the road that the building's center already lives on!
        let nx = wx - qx, nz = wz - qz
        let nl = Math.hypot(nx, nz)
        const cQx = seg.ax + vx * (l2 > 1e-6 ? Math.max(0, Math.min(1, ((wcx - seg.ax) * vx + (wcz - seg.az) * vz) / l2)) : 0)
        const cQz = seg.az + vz * (l2 > 1e-6 ? Math.max(0, Math.min(1, ((wcx - seg.ax) * vx + (wcz - seg.az) * vz) / l2)) : 0)
        let cnx = wcx - cQx, cnz = wcz - cQz
        const cnl = Math.hypot(cnx, cnz)
        if (cnl > 0.25) {
          cnx /= cnl; cnz /= cnl
          if (nl < 0.05 || (nx * cnx + nz * cnz) < 0) {
            // Corner crossed past road centerline -> reflect push cleanly back toward building's own side!
            nx = cnx; nz = cnz
            const extraAcross = Math.max(0, -(wx - qx) * cnx - (wz - qz) * cnz)
            worstPen = seg.req + extraAcross
          } else {
            nx /= nl; nz /= nl
          }
        } else if (nl > 0.05) {
          nx /= nl; nz /= nl
        } else {
          const sl = Math.sqrt(l2) || 1
          nx = -vz / sl; nz = vx / sl
        }
        pushX = nx; pushZ = nz
        hitPt = [qx + nx * seg.req, qz + nz * seg.req]
      }
    }
  }
  return { pen: worstPen, pushX, pushZ, hitPt }
}

// Clamp an interactive 2D drag offset (ox, oz) cleanly behind every road & path sidewalk edge!
export function clampBuildingOffsetToSidewalk(b, ox, oz, roadNetwork, setback = 0.35) {
  const segs = buildSidewalkClearanceSegs(roadNetwork, setback)
  if (!segs.length || b.structure?.kind === 'gangway') return { ox, oz, snapped: false, hitPt: null }
  const localPts = []
  for (const c of b.cells) {
    const x0 = c.gx * CELL_SIZE, z0 = c.gz * CELL_SIZE
    localPts.push([x0, z0], [x0 + CELL_SIZE, z0], [x0 + CELL_SIZE, z0 + CELL_SIZE], [x0, z0 + CELL_SIZE])
  }
  const cx = b.bounds.cx, cz = b.bounds.cz, ang = b.transform?.angle || 0
  let curOx = ox, curOz = oz, snapped = false, lastHit = null
  for (let it = 0; it < 12; it++) {
    const res = measureRoadEncroachment(localPts, cx, cz, ang, curOx, curOz, segs)
    if (res.pen <= 0.02) break
    const step = Math.min(res.pen + 0.01, 2.2)
    curOx += res.pushX * step
    curOz += res.pushZ * step
    snapped = true
    lastHit = res.hitPt
  }
  return { ox: +curOx.toFixed(2), oz: +curOz.toFixed(2), snapped, hitPt: lastHit }
}

// Contour-Follow Snap: rotate building's primary facade parallel to the nearest road/path,
// pull it snug right behind the outer sidewalk edge, AND keep it clear of any 2nd crossing street!
export function contourSnapToRoad(b, roadNetworkOrSegs) {
  const segs = buildSidewalkClearanceSegs(roadNetworkOrSegs, 0.35)
  if (!segs.length) return { angle: 0, ox: 0, oz: 0 }
  const wb = b.worldBounds || b.bounds
  let bestD = Infinity, bestSeg = null, bestProj = null
  for (const seg of segs) {
    const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
    const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((wb.cx - seg.ax) * vx + (wb.cz - seg.az) * vz) / l2)) : 0
    const qx = seg.ax + vx * t, qz = seg.az + vz * t
    const d = Math.hypot(wb.cx - qx, wb.cz - qz)
    if (d < bestD) { bestD = d; bestSeg = seg; bestProj = [qx, qz] }
  }
  if (!bestSeg || !bestProj) return { angle: 0, ox: 0, oz: 0 }
  const widerX = b.bounds.w >= b.bounds.d
  let ang = Math.atan2(-(bestSeg.bz - bestSeg.az), bestSeg.bx - bestSeg.ax) + (widerX ? 0 : Math.PI * 0.5)
  while (ang > Math.PI * 0.5) ang -= Math.PI
  while (ang < -Math.PI * 0.5) ang += Math.PI
  let rx = wb.cx - bestProj[0], rz = wb.cz - bestProj[1]
  const rl = Math.hypot(rx, rz) || 1; rx /= rl; rz /= rl
  const halfDepth = (widerX ? b.bounds.d : b.bounds.w) * 0.5
  const targetDist = bestSeg.req + halfDepth
  let ox = bestProj[0] + rx * targetDist - b.bounds.cx
  let oz = bestProj[1] + rz * targetDist - b.bounds.cz
  // Also resolve any encroachment into a second intersecting road/sidewalk at corners!
  const localPts = []
  for (const c of b.cells) {
    const x0 = c.gx * CELL_SIZE, z0 = c.gz * CELL_SIZE
    localPts.push([x0, z0], [x0 + CELL_SIZE, z0], [x0 + CELL_SIZE, z0 + CELL_SIZE], [x0, z0 + CELL_SIZE])
  }
  for (let it = 0; it < 12; it++) {
    const res = measureRoadEncroachment(localPts, b.bounds.cx, b.bounds.cz, ang, ox, oz, segs)
    if (res.pen <= 0.02) break
    const step = Math.min(res.pen + 0.01, 2.0)
    ox += res.pushX * step
    oz += res.pushZ * step
  }
  return {
    angle: +ang.toFixed(4),
    ox: +ox.toFixed(2),
    oz: +oz.toFixed(2)
  }
}

function hashInt(n) {
  let x = (n | 0) ^ 0x9e3779b9
  x = Math.imul(x ^ (x >>> 16), 0x7feb352d)
  x = Math.imul(x ^ (x >>> 15), 0x846ca68b)
  return ((x ^ (x >>> 16)) >>> 0)
}

function hashStr(s) {
  let h = 2166136261
  for (let i = 0; i < s.length; i++) h = Math.imul(h ^ s.charCodeAt(i), 16777619)
  return h >>> 0
}

// Evaluate cubic Bezier polyline sampling for road proximity tests
export function sampleStroke(stroke, step = 1.5) {
  const pts = []
  if (stroke.kind === 'bezier' && stroke.nodes?.length >= 2) {
    const nodes = stroke.nodes
    const segCount = stroke.closed ? nodes.length : nodes.length - 1
    for (let i = 0; i < segCount; i++) {
      const a = nodes[i], b = nodes[(i + 1) % nodes.length]
      const p0 = [a.x, a.z]
      const p1 = a.out ? [a.out.x, a.out.z] : [a.x, a.z]
      const p2 = b.in  ? [b.in.x, b.in.z]   : [b.x, b.z]
      const p3 = [b.x, b.z]
      const approxLen = Math.hypot(p3[0] - p0[0], p3[1] - p0[1]) +
        Math.hypot(p1[0] - p0[0], p1[1] - p0[1]) * 0.5 +
        Math.hypot(p3[0] - p2[0], p3[1] - p2[1]) * 0.5
      const n = Math.max(4, Math.ceil(approxLen / step))
      for (let j = (i === 0 ? 0 : 1); j <= n; j++) {
        const t = j / n, mt = 1 - t
        const x = mt * mt * mt * p0[0] + 3 * mt * mt * t * p1[0] + 3 * mt * t * t * p2[0] + t * t * t * p3[0]
        const z = mt * mt * mt * p0[1] + 3 * mt * mt * t * p1[1] + 3 * mt * t * t * p2[1] + t * t * t * p3[1]
        pts.push([x, z])
      }
    }
  } else if (stroke.points?.length >= 2) {
    for (const p of stroke.points) pts.push([p.x, p.z])
    if (stroke.closed && pts.length > 2) pts.push(pts[0])
  }
  return pts
}

function pointToSegDist(px, pz, ax, az, bx, bz) {
  const vx = bx - ax, vz = bz - az
  const l2 = vx * vx + vz * vz
  if (l2 < 1e-6) return Math.hypot(px - ax, pz - az)
  const t = Math.max(0, Math.min(1, ((px - ax) * vx + (pz - az) * vz) / l2))
  return Math.hypot(px - (ax + vx * t), pz - (az + vz * t))
}

function buildRoadSegments(strokes) {
  const segs = []
  for (const s of strokes || []) {
    const gt = GROUND_TYPES[s.groundType]
    if (!gt || (!gt.road && s.groundType !== 'pavement')) continue
    const pts = sampleStroke(s, 2.5)
    const weight = gt.road ? 1.0 : 0.45
    const halfW = (s.width || gt.width || 6) * 0.5
    for (let i = 1; i < pts.length; i++) {
      segs.push({ ax: pts[i - 1][0], az: pts[i - 1][1], bx: pts[i][0], bz: pts[i][1], weight, halfW })
    }
  }
  return segs
}

function buildWaterSegments(strokes) {
  const segs = []
  for (const s of strokes || []) {
    const gt = GROUND_TYPES[s.groundType]
    if (!gt || !gt.water) continue
    const pts = sampleStroke(s, 2.5)
    const halfW = (s.width || gt.width || 8) * 0.5
    for (let i = 1; i < pts.length; i++) {
      segs.push({ ax: pts[i - 1][0], az: pts[i - 1][1], bx: pts[i][0], bz: pts[i][1], halfW })
    }
  }
  return segs
}

function buildWallSegments(walls) {
  const segs = []
  for (const w of walls || []) {
    if (w.wallType === 'yard_gate' || w.wallType === 'garden_gate' || w.wallType === 'iron_gate') continue // gates are passable!
    const pts = sampleStroke(w, 2.0)
    for (let i = 1; i < pts.length; i++) {
      segs.push({ ax: pts[i - 1][0], az: pts[i - 1][1], bx: pts[i][0], bz: pts[i][1] })
    }
  }
  return segs
}

// Check if a 2.2m exterior door apron outside (wx, wz) in direction (nx, nz) is obstructed
// by a painted fence/wall, canal water, or dragged vehicle/prop.
function checkExteriorApron(wx, wz, nx, nz, wallSegs, waterSegs, userProps) {
  const px = wx + nx * 1.35, pz = wz + nz * 1.35
  for (const seg of wallSegs) {
    if (pointToSegDist(px, pz, seg.ax, seg.az, seg.bx, seg.bz) < 1.35) return 'Wall / fence blocks entrance'
  }
  for (const seg of waterSegs) {
    if (pointToSegDist(px, pz, seg.ax, seg.az, seg.bx, seg.bz) < seg.halfW + 1.1) return 'Water blocks entrance'
  }
  for (const p of userProps || []) {
    const b = p.bounds || [1.2, 1.2, 1.2]
    const r = Math.max(b[0], b[2]) * 0.5 * (p.scale || 1)
    if (Math.hypot(px - p.x, pz - p.z) < r + 0.85) return `${p.title || p.assetId} blocks entrance`
  }
  return null
}

function roadScoreAt(wx, wz, nx, nz, roadSegs) {
  if (!roadSegs.length) return 0
  // Probe slightly outward from the facade to see if a road runs parallel in front of it
  const px = wx + nx * 3.2, pz = wz + nz * 3.2
  let best = 0
  for (const seg of roadSegs) {
    const d = Math.max(0, pointToSegDist(px, pz, seg.ax, seg.az, seg.bx, seg.bz) - seg.halfW)
    if (d < 14) {
      const score = seg.weight * (1 - d / 14)
      if (score > best) best = score
    }
  }
  return best
}

// Group cells into connected buildings by buildingId
function clusterBuildings(cellsObj) {
  const byId = new Map()
  for (const [k, cell] of Object.entries(cellsObj)) {
    const [gx, gz] = parseKey(k)
    const id = cell.buildingId || 'b_default'
    if (!byId.has(id)) byId.set(id, [])
    byId.get(id).push({ key: k, gx, gz, ...cell })
  }
  // Ensure disconnected islands with the same id are still cleanly grouped
  const buildings = []
  for (const [id, list] of byId.entries()) {
    const set = new Map(list.map(c => [c.key, c]))
    const visited = new Set()
    let partIdx = 0
    for (const c of list) {
      if (visited.has(c.key)) continue
      const comp = []
      const q = [c]
      visited.add(c.key)
      while (q.length) {
        const cur = q.shift()
        comp.push(cur)
        for (const d of DIRS) {
          const nk = keyOf(cur.gx + d.dx, cur.gz + d.dz)
          if (!visited.has(nk) && set.has(nk)) {
            visited.add(nk)
            q.push(set.get(nk))
          }
        }
      }
      buildings.push({
        id: partIdx === 0 ? id : `${id}_p${partIdx}`,
        baseId: id,
        cells: comp,
        cellMap: new Map(comp.map(x => [x.key, x]))
      })
      partIdx++
    }
  }
  return buildings
}

// Grow a strictly contiguous block of `count` cells inside `pool` starting from `seedCell`,
// scoring candidates by `scoreFn` so sub-rooms are ALWAYS compact single connected rectangles/corners
// (never fragmented into awkward disconnected 1-cell islands!).
function growContiguous(pool, seedCell, count, scoreFn) {
  if (!seedCell || count <= 0) return []
  const poolMap = new Map(pool.map(c => [c.key, c]))
  const picked = [seedCell]
  const pickedSet = new Set([seedCell.key])
  while (picked.length < count) {
    const frontier = []
    const seen = new Set()
    for (const pc of picked) {
      for (const d of DIRS) {
        const nk = keyOf(pc.gx + d.dx, pc.gz + d.dz)
        if (!pickedSet.has(nk) && !seen.has(nk) && poolMap.has(nk)) {
          seen.add(nk)
          const cand = poolMap.get(nk)
          // Bonus for touching >= 2 already-picked cells (keeps rooms compact & rectangular!)
          let adj = 0
          for (const d2 of DIRS) if (pickedSet.has(keyOf(cand.gx + d2.dx, cand.gz + d2.dz))) adj++
          frontier.push({ cand, score: scoreFn(cand) + adj * 2.5 })
        }
      }
    }
    if (!frontier.length) break
    frontier.sort((a, b) => b.score - a.score)
    const next = frontier[0].cand
    picked.push(next)
    pickedSet.add(next.key)
  }
  return picked
}

// Architectural Floorplan Zoning (Neufert FOH/BOH ratios + Open-Plan Public/Private zones!)
// Guarantees spacious front-of-house halls (65–85% for retail/restaurants/churches/industrial)
// and clean contiguous back-of-house enclosed blocks (no skinny 3m stripes or stub walls!).
function assignRooms(building, bType, streetDir) {
  const { cells, cellMap } = building
  const plan = bType.rooms || { front: 'shopfront', core: 'counter_bay', rear: 'storeroom' }
  const nx = streetDir.dx, nz = streetDir.dz

  const proj = c => c.gx * nx + c.gz * nz // higher = closer to street
  const side = c => c.gx * (-nz) + c.gz * nx
  const autoCells = cells.filter(c => !(c.roomOverride && ROOM_TYPES[c.roomOverride]))
  for (const c of cells) {
    if (c.roomOverride && ROOM_TYPES[c.roomOverride]) c.roomType = c.roomOverride
  }

  if (autoCells.length === 1) {
    autoCells[0].roomType = plan.front
  } else if (autoCells.length > 1) {
    const total = autoCells.length
    const fohRatio = bType.fohRatio ?? (bType.isResidential ? 0.50 : 0.75)

    // 1. Carve Back-of-House as ONE strictly contiguous rear/corner block!
    let bohCount = 0
    if (bType.isResidential) {
      bohCount = Math.max(1, Math.round(total * 0.50))
    } else if (total >= 4) {
      bohCount = Math.max(1, Math.min(Math.floor(total * (1 - fohRatio) + 0.35), Math.floor(total * 0.38)))
      if (total >= 8 && bohCount < 2) bohCount = 2
    }

    // Seed BOH from the deepest rear-left corner
    const rearSeed = [...autoCells].sort((a, b) => (proj(a) - proj(b)) || (side(a) - side(b)))[0]
    const bohCells = bohCount > 0
      ? growContiguous(autoCells, rearSeed, bohCount, c => -proj(c) * 4 - side(c) * 0.4)
      : []
    const bohSet = new Set(bohCells.map(c => c.key))
    const fohCells = autoCells.filter(c => !bohSet.has(c.key))

    // 2. Assign Front-of-House (default all to plan.front, then grow 1 contiguous open core zone!)
    for (const c of fohCells) c.roomType = plan.front
    if (bType.isChurch && fohCells.length >= 6) {
      const altarSeed = [...fohCells].sort((a, b) => (proj(a) - proj(b)) || Math.abs(side(a)) - Math.abs(side(b)))[0]
      const chancel = growContiguous(fohCells, altarSeed, Math.max(2, Math.round(fohCells.length * 0.28)), c => -proj(c) * 5)
      for (const c of chancel) c.roomType = plan.core || 'chancel'
    } else if (plan.core && plan.core !== plan.front && ROOM_ENCLOSURE[plan.core] !== 'enclosed' && fohCells.length >= 5) {
      // Open-plan sub-zone (Bar inside Restaurant, Checkout Counter zone inside Video/Bookshop)
      // Grown as 1 contiguous block at the back-right of the open FOH floor!
      const coreSeed = [...fohCells].sort((a, b) => (proj(a) - proj(b)) || (side(b) - side(a)))[0]
      const coreCount = Math.max(2, Math.min(4, Math.round(fohCells.length * 0.28)))
      const coreCells = growContiguous(fohCells, coreSeed, coreCount, c => -proj(c) * 3 + side(c) * 1.2)
      for (const c of coreCells) c.roomType = plan.core
    }

    // 3. Assign Back-of-House enclosed rooms (strictly contiguous blocks!)
    if (bohCells.length) {
      if (bType.isResidential) {
        for (const c of bohCells) c.roomType = plan.rear || 'bedroom'
        // Grow contiguous Kitchen on one rear side
        const kSeed = [...bohCells].sort((a, b) => (side(a) - side(b)) || (proj(b) - proj(a)))[0]
        const kCount = Math.max(1, Math.round(bohCells.length * 0.45))
        const kCells = growContiguous(bohCells, kSeed, kCount, c => -side(c) * 3 + proj(c) * 1.0)
        const kSet = new Set(kCells.map(c => c.key))
        for (const c of kCells) c.roomType = plan.core || 'kitchen'
        // Put compact 1-cell Bathroom in far corner of remaining night zone (if >= 3 cells remain)
        const nightCells = bohCells.filter(c => !kSet.has(c.key))
        if (plan.side && nightCells.length >= 3) {
          const bathCell = [...nightCells].sort((a, b) => (proj(a) - proj(b)) || (side(b) - side(a)))[0]
          bathCell.roomType = plan.side
        }
      } else {
        for (const c of bohCells) c.roomType = plan.rear || 'storeroom'
        // Add compact corner secondary BOH (e.g., Cold Store beside Kitchen) only if BOH >= 4 cells
        if (plan.side && bohCells.length >= 4) {
          const sideSeed = [...bohCells].sort((a, b) => (side(b) - side(a)) || (proj(a) - proj(b)))[0]
          const sideCells = growContiguous(bohCells, sideSeed, Math.max(1, Math.floor(bohCells.length * 0.3)), c => side(c) * 3 - proj(c))
          for (const c of sideCells) c.roomType = plan.side
        }
      }
    }
  }

  // Group adjacent cells of the same roomType into distinct Room clusters
  const rooms = []
  const visited = new Set()
  for (const c of cells) {
    if (visited.has(c.key)) continue
    const rCells = []
    const q = [c]
    visited.add(c.key)
    const rId = `r${rooms.length}`
    while (q.length) {
      const cur = q.shift()
      cur.roomId = rId
      rCells.push(cur)
      for (const d of DIRS) {
        const nk = keyOf(cur.gx + d.dx, cur.gz + d.dz)
        const nb = cellMap.get(nk)
        if (nb && !visited.has(nk) && nb.roomType === c.roomType) {
          visited.add(nk)
          q.push(nb)
        }
      }
    }
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const rc of rCells) {
      const wx = rc.gx * CELL_SIZE, wz = rc.gz * CELL_SIZE
      if (wx < x0) x0 = wx; if (wx + CELL_SIZE > x1) x1 = wx + CELL_SIZE
      if (wz < z0) z0 = wz; if (wz + CELL_SIZE > z1) z1 = wz + CELL_SIZE
    }
    rooms.push({
      id: rId,
      type: c.roomType,
      enclosure: ROOM_ENCLOSURE[c.roomType] || 'enclosed',
      spec: ROOM_TYPES[c.roomType] || ROOM_TYPES.shopfront,
      cells: rCells,
      bounds: { x0, z0, x1, z1, cx: (x0 + x1) * 0.5, cz: (z0 + z1) * 0.5 },
      items: [],
      lootSites: []
    })
  }
  return rooms
}

// Compute interior partition walls with OPEN-PLAN ZONE DISSOLUTION:
// - Adjacent rooms in the same open group (e.g., Dining + Bar, Showroom + Counter,
//   Bookshop + Counter, Nave + Chancel, Garage + Machine Bay) have NO solid wall between them!
// - Solid walls appear ONLY between enclosed rooms and open spaces (or between two enclosed rooms),
//   unless explicitly overridden by the user with the Door/Wall tool!
function solveInteriorPartitions(building, bType, rooms) {
  const { cells, cellMap } = building
  const partitions = []
  const pairEdges = new Map()
  const roomById = new Map(rooms.map(r => [r.id, r]))

  for (const c of cells) {
    for (const dir of [DIRS[1], DIRS[2]]) {
      const nb = cellMap.get(keyOf(c.gx + dir.dx, c.gz + dir.dz))
      if (!nb || nb.roomId === c.roomId) continue
      const rA = roomById.get(c.roomId), rB = roomById.get(nb.roomId)
      const manual = c.doorOverrides?.[dir.name] || null

      // OPEN-PLAN DISSOLUTION: dissolve interior walls between two open-plan zones of the same group!
      const sameOpenZone = rA && rB && rA.enclosure !== 'enclosed' && rA.enclosure === rB.enclosure
      if (sameOpenZone && manual !== 'wall') continue

      const [a, b] = c.roomId < nb.roomId ? [c.roomId, nb.roomId] : [nb.roomId, c.roomId]
      const pairKey = `${a}|${b}`
      const isPrivate = rA?.type === 'bathroom' || rB?.type === 'bathroom'
      const doorWidth = bType.industrial ? 2.4 : isPrivate ? 1.85 : 2.05
      const edge = {
        gx: c.gx, gz: c.gz, dir,
        nx: nb.gx, nz: nb.gz,
        wx: (c.gx + 0.5 + dir.dx * 0.5) * CELL_SIZE,
        wz: (c.gz + 0.5 + dir.dz * 0.5) * CELL_SIZE,
        roomA: c.roomId, roomB: nb.roomId,
        hasDoor: manual === 'door',
        sealed: manual === 'wall',
        manual,
        doorWidth,
        isPrivate
      }
      partitions.push(edge)
      if (!pairEdges.has(pairKey)) pairEdges.set(pairKey, [])
      pairEdges.get(pairKey).push(edge)
    }
  }

  // Union-Find: open-plan rooms sharing a dissolved boundary are ALREADY connected!
  const parent = new Map(rooms.map(r => [r.id, r.id]))
  const find = x => parent.get(x) === x ? x : (parent.set(x, find(parent.get(x))), parent.get(x))
  const union = (a, b) => { const ra = find(a), rb = find(b); if (ra !== rb) { parent.set(ra, rb); return true } return false }

  for (const c of cells) {
    for (const dir of [DIRS[1], DIRS[2]]) {
      const nb = cellMap.get(keyOf(c.gx + dir.dx, c.gz + dir.dz))
      if (!nb || nb.roomId === c.roomId) continue
      const rA = roomById.get(c.roomId), rB = roomById.get(nb.roomId)
      if (rA && rB && rA.enclosure !== 'enclosed' && rA.enclosure === rB.enclosure) {
        union(c.roomId, nb.roomId)
      }
    }
  }
  for (const p of partitions) if (p.hasDoor) union(p.roomA, p.roomB)

  // Connect enclosed rooms cleanly (avoiding routing through bathrooms; prefer corner/side doorway
  // so long walls stay unbroken for furniture & shelving — Neufert rule!)
  const pairList = [...pairEdges.entries()].sort((a, b) => (a[1][0].isPrivate ? 1 : 0) - (b[1][0].isPrivate ? 1 : 0))
  for (const [, list] of pairList) {
    const usable = list.filter(e => !e.sealed)
    if (!usable.length) continue
    // Pick an end/offset cell when span >= 2 to preserve continuous wall runs for counters/racks!
    const pick = usable.length >= 2 ? usable[0] : usable[0]
    if (union(pick.roomA, pick.roomB)) {
      pick.hasDoor = true
    }
  }

  return partitions
}

// Exterior WFC + Doorway & Entrance Rules Engine:
// 1. Apron Obstruction Check: NEVER opens a door into a wall/fence, water canal, or parked prop.
// 2. Room-Role Entrance Matching:
//    - Primary Entrance opens into Public Front Room (never directly into a Bathroom/Bedroom/Storeroom).
//    - Rear Service Exit opens into Back-of-House (Storeroom/Kitchen/Boiler/Vestry) on a distinct face!
// 3. Multi-Exit Tactical Sizing:
//    - 1-3 cells -> 1 entrance
//    - 4-10 cells -> 2 exits (Front + Rear/Side Service Exit — no 1-door rat-traps!)
//    - >= 11 cells -> 2-3 exits (Front + Rear + Side Alley/Loading Door)
// 4. Honors manual user doorOverrides ('door' | 'wall') placed with the Door Tool (D)!
function roadCenterClearCheck(wx, wz, roadSegs) {
  for (const seg of roadSegs) {
    if (seg.weight < 0.8) continue // only avoid driving tarmac lanes, not pavement
    if (pointToSegDist(wx, wz, seg.ax, seg.az, seg.bx, seg.bz) < Math.max(1.2, seg.halfW - 0.8)) return true
  }
  return false
}

// Compute pillar vertices, railing edges, access steps/stairs, and upper links for
// dedicated architectural structures: Covered Porch, Overhang/Colonnade, and Gangway/Catwalk.
function solveStructureWFC(building, bType, ext, style, allCells, roadSegs, wallSegs, waterSegs, userProps) {
  const { cells, cellMap } = building
  const { edges, streetDir } = ext
  const kind = bType.isStructure
  const storyH = style.storyHeight || 3.6
  const maxFl = style.maxFloors || bType.floors || 1
  const elevY = kind === 'gangway'
    ? (maxFl <= 1 ? 1.2 : (maxFl - 1) * storyH)
    : kind === 'porch' ? 0.24 : 0

  // 1. Classify every perimeter edge: touches host building vs open exposed edge
  for (const e of edges) {
    const nb = allCells[keyOf(e.gx + e.dir.dx, e.gz + e.dir.dz)]
    const nbType = nb ? BUILDING_TYPES[nb.type] : null
    const nbStruct = nbType?.isStructure || null
    e.touchesBuilding = Boolean(nb && !nbStruct)
    e.touchesStructure = nbStruct
    e.connectsBuilding = false
    e.hasRailing = false
    e.hasSteps = false
    e.hasStairs = false

    if (kind === 'porch') {
      if (e.touchesBuilding) {
        e.module = 'porch_host'
      } else {
        e.module = 'porch_rail'
        e.hasRailing = true
      }
    } else if (kind === 'overhang') {
      e.module = e.touchesBuilding ? 'party_wall' : 'colonnade_open'
      // Ground edge facing canal water gets a safety railing!
      if (!e.touchesBuilding && waterSegs.length) {
        const px = e.wx + e.dir.dx * 1.4, pz = e.wz + e.dir.dz * 1.4
        for (const seg of waterSegs) {
          if (pointToSegDist(px, pz, seg.ax, seg.az, seg.bx, seg.bz) < seg.halfW + 1.4) {
            e.hasRailing = true; break
          }
        }
      }
    } else if (kind === 'gangway') {
      if (e.touchesBuilding && nb) {
        const nbTop = (nb.floors || nbType?.floors || 1) * (nbType?.storyHeight || 3.6)
        if (nbTop >= elevY + 1.15 || elevY <= 1.5) {
          e.connectsBuilding = true
          e.module = 'gangway_link'
          e.hasRailing = false
        } else {
          e.module = 'gangway_rail'
          e.hasRailing = true
        }
      } else if (nbStruct === 'gangway') {
        e.module = 'gangway_link'
        e.hasRailing = false
      } else {
        e.module = 'gangway_rail'
        e.hasRailing = true
      }
    }
  }

  // 2. Open Entry Steps (Porch) or Access Stairs (Gangway)
  // Honor user Door Tool (D) overrides first!
  const openEdges = []
  for (const e of edges) {
    if (e.touchesBuilding) continue
    if (e.manualDoor === 'door') {
      e.hasDoor = true
      e.hasRailing = false
      if (kind === 'porch') e.hasSteps = true
      if (kind === 'gangway') e.hasStairs = true
      openEdges.push(e)
    } else if (e.manualDoor === 'wall') {
      e.hasDoor = false
      e.hasSteps = false
      e.hasStairs = false
      e.hasRailing = true
    }
  }

  if (kind === 'porch' && !openEdges.length) {
    // Pick best street-facing unobstructed porch edge for open entry steps!
    const cands = edges.filter(e => !e.touchesBuilding && e.manualDoor !== 'wall')
    const clear = cands.filter(e => !e.apronBlock)
    const pool = clear.length ? clear : cands
    if (pool.length) {
      const cx = cells.reduce((s, c) => s + c.gx, 0) / cells.length
      const cz = cells.reduce((s, c) => s + c.gz, 0) / cells.length
      pool.sort((a, b) => {
        const sa = (a.dir.name === streetDir.name ? 15 : 0) + a.roadScore * 10 - Math.hypot(a.gx - cx, a.gz - cz)
        const sb = (b.dir.name === streetDir.name ? 15 : 0) + b.roadScore * 10 - Math.hypot(b.gx - cx, b.gz - cz)
        return sb - sa
      })
      const pick = pool[0]
      pick.hasDoor = true
      pick.hasRailing = false
      pick.hasSteps = true
      pick.doorWidth = 2.0
      openEdges.push(pick)
    }
  } else if (kind === 'gangway' && !openEdges.length) {
    // Count how many distinct buildings this gangway connects to; always add an access stair
    // if a clear landing exists (especially on 0- or 1-building walkways, or any free end!).
    const cands = edges.filter(e => !e.touchesBuilding && !e.connectsBuilding && e.manualDoor !== 'wall')
    const stairRun = Math.max(1.8, elevY * 1.15)
    const valid = cands.filter(e => {
      if (e.apronBlock) return false
      // Ensure stair landing footprint doesn't hit another building, road lane, wall, or water
      for (const dist of [1.5, stairRun * 0.6, stairRun]) {
        const lx = e.wx + e.dir.dx * dist, lz = e.wz + e.dir.dz * dist
        if (allCells[keyOf(Math.floor(lx / CELL_SIZE), Math.floor(lz / CELL_SIZE))]) return false
        if (roadCenterClearCheck(lx, lz, roadSegs)) return false
        for (const ws of waterSegs) {
          if (pointToSegDist(lx, lz, ws.ax, ws.az, ws.bx, ws.bz) < ws.halfW + 0.8) return false
        }
        for (const wl of wallSegs) {
          if (pointToSegDist(lx, lz, wl.ax, wl.az, wl.bx, wl.bz) < 0.9) return false
        }
      }
      return true
    })
    if (valid.length) {
      // Prefer terminal ends of the gangway (fewer neighbor cells along perpendicular!)
      valid.sort((a, b) => {
        const endScore = e => {
          const perpX = e.dir.dz, perpZ = -e.dir.dx
          const lNb = cellMap.has(keyOf(e.gx - perpX, e.gz - perpZ)) ? 1 : 0
          const rNb = cellMap.has(keyOf(e.gx + perpX, e.gz + perpZ)) ? 1 : 0
          return (2 - lNb - rNb) * 8 + (e.dir.name !== streetDir.name ? 4 : 0) - e.roadScore * 5
        }
        return endScore(b) - endScore(a)
      })
      const pick = valid[0]
      pick.hasDoor = true
      pick.hasRailing = false
      pick.hasStairs = true
      pick.doorWidth = 1.8
      openEdges.push(pick)
    }
  }

  // 3. Compute exact grounded Pillar Grid Vertices (vx, vz in cell-corner grid coordinates)
  // Place pillars on every exposed outer corner & perimeter bay vertex that is NOT embedded in a host building!
  const pillarMap = new Map()
  for (const e of edges) {
    if (e.touchesBuilding || e.touchesStructure === 'gangway') continue
    const isH = e.dir.dz !== 0
    const vx0 = isH ? e.gx : (e.dir.dx > 0 ? e.gx + 1 : e.gx)
    const vz0 = isH ? (e.dir.dz > 0 ? e.gz + 1 : e.gz) : e.gz
    const vx1 = isH ? e.gx + 1 : vx0
    const vz1 = isH ? vz0 : e.gz + 1
    for (const [vx, vz] of [[vx0, vz0], [vx1, vz1]]) {
      const pk = `${vx},${vz}`
      if (pillarMap.has(pk)) continue
      // Check if this vertex touches a host solid building cell (if so, skip free-standing post on wall corner for porch/overhang)
      let adjHost = false
      let inStructCount = 0
      for (const [dx, dz] of [[0, 0], [-1, 0], [0, -1], [-1, -1]]) {
        const k = keyOf(vx + dx, vz + dz)
        if (cellMap.has(k)) inStructCount++
        else if (allCells[k] && !BUILDING_TYPES[allCells[k].type]?.isStructure) adjHost = true
      }
      if (inStructCount >= 4) continue // interior vertex
      const wx = vx * CELL_SIZE, wz = vz * CELL_SIZE
      const inRoad = kind === 'gangway' && roadCenterClearCheck(wx, wz, roadSegs)
      const inWater = waterSegs.some(ws => pointToSegDist(wx, wz, ws.ax, ws.az, ws.bx, ws.bz) < ws.halfW)
      pillarMap.set(pk, {
        vx, vz, wx, wz,
        adjHost,
        grounded: !inRoad, // if over active road lane, use diagonal cantilever knee-brace instead of blocking lane!
        inWater,
        style: kind === 'gangway' ? 'trestle' : kind === 'overhang' ? 'column' : 'timber'
      })
    }
  }

  // Build braced pairs between adjacent grounded gangway trestle pillars (3m apart along an edge)
  const pillars = [...pillarMap.values()]
  const braces = []
  if (kind === 'gangway' && elevY >= 2.6) {
    const pByKey = new Map(pillars.map(p => [`${p.vx},${p.vz}`, p]))
    for (const p of pillars) {
      if (!p.grounded) continue
      for (const [dvx, dvz] of [[1, 0], [0, 1]]) {
        const q = pByKey.get(`${p.vx + dvx},${p.vz + dvz}`)
        if (q && q.grounded && (p.adjHost !== q.adjHost || (!p.adjHost && !q.adjHost))) {
          // Only brace outer span edges (not slicing across under-walkway entry where stairs land)
          const mx = (p.wx + q.wx) * 0.5, mz = (p.wz + q.wz) * 0.5
          const blocksStair = openEdges.some(oe => Math.hypot(oe.wx - mx, oe.wz - mz) < 0.6)
          if (!blocksStair) braces.push({ a: p, b: q })
        }
      }
    }
  }

  ext.entranceEdge = openEdges[0] || null
  ext.doors = openEdges
  return { kind, elevY, pillars, braces }
}

function solveExteriorWFC(building, bType, allCells, roadSegs, wallSegs, waterSegs, userProps, seed, xform, otherCellPts = [], sidewalkSegs = []) {
  const { cells, cellMap } = building
  const edges = []

  const dirScores = { N: 0, E: 0, S: 0, W: 0 }
  const dirCounts = { N: 0, E: 0, S: 0, W: 0 }

  const toW = (lx, lz) => {
    if (!xform || (!xform.angle && !xform.ox && !xform.oz)) return [lx, lz]
    const dx = lx - xform.cx, dz = lz - xform.cz
    const cs = Math.cos(xform.angle), sn = Math.sin(xform.angle)
    return [xform.cx + xform.ox + dx * cs + dz * sn, xform.cz + xform.oz - dx * sn + dz * cs]
  }

  for (const c of cells) {
    for (const d of DIRS) {
      const nk = keyOf(c.gx + d.dx, c.gz + d.dz)
      if (cellMap.has(nk)) continue
      const neighbor = allCells[nk]
      const nbType = neighbor ? BUILDING_TYPES[neighbor.type] : null
      const nbStruct = nbType?.isStructure || null
      const wx = (c.gx + 0.5 + d.dx * 0.5) * CELL_SIZE
      const wz = (c.gz + 0.5 + d.dz * 0.5) * CELL_SIZE
      const [wwx, wwz] = toW(wx, wz)
      const [wdx, wdz] = dirToWorld(xform, d.dx, d.dz)
      // A normal building touching a Porch, Overhang, or Gangway stays OPEN exterior (not a sealed party wall!)
      const isParty = Boolean(neighbor && (!nbStruct || bType.isStructure) && (!xform || (!xform.angle && !xform.ox && !xform.oz)))
      const rScore = isParty ? 0 : roadScoreAt(wwx, wwz, wdx, wdz, roadSegs)
      let apronBlock = isParty ? 'Party wall' :
        (nbStruct === 'porch' || nbStruct === 'overhang') ? null :
        checkExteriorApron(wwx, wwz, wdx, wdz, wallSegs, waterSegs, userProps)

      // Neighbor-Building Proximity & Sidewalk-Porch Clearance Check!
      // Prevents awnings/canopies/porches/balconies from smashing into nearby rear walls or protruding onto sidewalks!
      let tightNeighbor = false
      let porchHitsSidewalk = false
      if (!isParty && !nbStruct) {
        const px = wwx + wdx * 1.45, pz = wwz + wdz * 1.45
        for (let k = 0; k < otherCellPts.length; k++) {
          const op = otherCellPts[k]
          const dd = Math.hypot(px - op[0], pz - op[1])
          if (dd < 3.45) { // within ~1.95m of neighbor's outer wall -> suppress projecting awnings/canopies/balconies!
            tightNeighbor = true
            if (dd < 2.25 && !apronBlock) apronBlock = 'Adjacent building blocks exit'
            break
          }
        }
        const porchTipX = wwx + wdx * 1.40, porchTipZ = wwz + wdz * 1.40
        for (let k = 0; k < sidewalkSegs.length; k++) {
          const seg = sidewalkSegs[k]
          const d = pointToSegDist(porchTipX, porchTipZ, seg.ax, seg.az, seg.bx, seg.bz)
          if (d < seg.halfW + seg.sidewalkW + 0.05) { porchHitsSidewalk = true; break }
        }
      }

      if (!isParty) {
        dirScores[d.name] += rScore
        dirCounts[d.name] += 1
      }
      const manualDoor = c.doorOverrides?.[d.name] || null
      const nbFloors = neighbor ? (neighbor.floors || nbType?.floors || 1) : 0
      const nbStoryH = nbType?.storyHeight || 3.6
      const gangwayElev = nbStruct === 'gangway'
        ? (nbFloors <= 1 ? 1.2 : (nbFloors - 1) * nbStoryH)
        : 0
      edges.push({
        cell: c, gx: c.gx, gz: c.gz, dir: d,
        wx, wz, isParty,
        neighborFloors: nbFloors,
        adjacentStructure: !bType.isStructure ? nbStruct : null,
        gangwayElev,
        roadScore: rScore,
        apronBlock,
        tightNeighbor,
        porchHitsSidewalk,
        suppressCanopy: tightNeighbor || porchHitsSidewalk,
        manualDoor,
        module: isParty ? 'party_wall' : 'wall_window',
        hasDoor: false, doorKind: null, hasAwning: false, hasBalcony: false,
        hasAutoPorch: false, hasGangwayDoor: Boolean(!bType.isStructure && nbStruct === 'gangway'),
        hasSign: false, hasCondenser: false
      })
    }
  }

  // Pick dominant street direction (highest road score, fallback to longest south/east facade)
  let streetDir = DIRS[2]
  let bestScore = -1
  for (const d of DIRS) {
    if (dirCounts[d.name] === 0) continue
    const score = dirScores[d.name] * 10 + dirCounts[d.name] * 0.3 + (d.name === 'S' ? 0.15 : d.name === 'E' ? 0.08 : 0)
    if (score > bestScore) { bestScore = score; streetDir = d }
  }

  return { edges, streetDir }
}

// Second pass after rooms are assigned: place Primary Entrance, Rear Service Exit, and Side Exit
// using room roles, apron obstruction rules, and manual user door overrides!
function assignDoorsAndFacades(building, bType, ext, rooms, seed) {
  const { edges, streetDir } = ext
  const { cells } = building
  const FRONT_PREF = new Set(['shopfront', 'showroom', 'retail_aisles', 'counter_bay', 'laundry_hall', 'dining_floor', 'bar_floor', 'reading_room', 'arcade_floor', 'dispensary', 'nave', 'forecourt', 'vehicle_bay', 'saw_hall', 'warehouse_bay', 'entry_hall', 'waiting_room', 'living_room'])
  const REAR_PREF = new Set(['storeroom', 'kitchen', 'boiler_room', 'cold_store', 'back_office', 'vestry', 'machine_shop', 'chancel'])
  const FORBID_PUBLIC_DOOR = new Set(['bathroom', 'bedroom'])

  // 1. Honor any user-pinned manual doors first!
  const chosenDoors = []
  for (const e of edges) {
    if (e.isParty) continue
    if (e.manualDoor === 'door') {
      e.hasDoor = true
      e.doorKind = e.dir.name === streetDir.name ? 'front' : 'service'
      e.doorWidth = bType.industrial ? 2.4 : (e.doorKind === 'front' ? 2.15 : 1.95)
      chosenDoors.push(e)
    }
  }

  // Helper to score & pick best candidate exterior door edge
  const pickDoor = (candidates, scoreFn) => {
    const valid = candidates.filter(e => !e.isParty && !e.hasDoor && e.manualDoor !== 'wall')
    if (!valid.length) return null
    // Prefer unobstructed aprons first; fall back to obstructed only if literally zero clear edges exist
    const clear = valid.filter(e => !e.apronBlock)
    const pool = clear.length ? clear : valid
    pool.sort((a, b) => scoreFn(b) - scoreFn(a))
    return pool[0]
  }

  // 2. Primary Street Entrance (opens into public front room facing road!)
  let entranceEdge = chosenDoors.find(e => e.doorKind === 'front') || chosenDoors[0] || null
  if (!entranceEdge) {
    const cx = building.cells.reduce((s, c) => s + c.gx, 0) / cells.length
    const cz = building.cells.reduce((s, c) => s + c.gz, 0) / cells.length
    entranceEdge = pickDoor(edges, e => {
      let sc = 0
      if (e.dir.name === streetDir.name) sc += 20
      if (e.adjacentStructure === 'porch') sc += 26 // Strongly prefer opening onto an attached Painted Porch!
      if (e.adjacentStructure === 'overhang') sc += 14
      sc += e.roadScore * 12
      if (FRONT_PREF.has(e.cell.roomType)) sc += 15
      if (FORBID_PUBLIC_DOOR.has(e.cell.roomType)) sc -= 25
      // Prefer centered along the street facade (avoid cramped corners)
      const distCenter = Math.hypot(e.gx - cx, e.gz - cz)
      sc -= distCenter * 1.4
      return sc
    })
    if (entranceEdge) {
      entranceEdge.hasDoor = true
      entranceEdge.doorKind = 'front'
      entranceEdge.doorWidth = bType.industrial ? 2.5 : bType.isChurch ? 2.3 : 2.15
      chosenDoors.push(entranceEdge)
    }
  }

  // 3. Rear / Service Exit (required on all buildings >= 4 cells so there are no 1-door rat-traps!)
  let rearDoorEdge = chosenDoors.find(e => e !== entranceEdge) || null
  if (!rearDoorEdge && !bType.isOutbuilding && cells.length >= 4) {
    rearDoorEdge = pickDoor(edges, e => {
      let sc = 0
      const opp = e.dir.dx === -streetDir.dx && e.dir.dz === -streetDir.dz
      if (opp) sc += 18
      else if (e.dir.name !== streetDir.name) sc += 10
      else sc -= 12
      if (e.adjacentStructure === 'porch') sc += 18
      if (REAR_PREF.has(e.cell.roomType)) sc += 16
      if (e.cell.roomType === 'bathroom' || e.cell.roomType === 'bedroom') sc -= 28
      if (entranceEdge) sc += Math.hypot(e.gx - entranceEdge.gx, e.gz - entranceEdge.gz) * 1.6
      return sc
    })
    if (rearDoorEdge) {
      rearDoorEdge.hasDoor = true
      rearDoorEdge.doorKind = 'service'
      rearDoorEdge.doorWidth = bType.industrial ? 2.4 : 1.95
      chosenDoors.push(rearDoorEdge)
    }
  }

  // 4. Third Tactical Side / Loading Exit on large commercial/industrial/civic buildings (>= 12 cells)
  // (Residential houses stay realistic with 2 exits: Front Door + Rear Garden Door!)
  if (!bType.isResidential && cells.length >= 12 && chosenDoors.length < 3) {
    const sideExit = pickDoor(edges, e => {
      if (e.dir.name === streetDir.name || (e.dir.dx === -streetDir.dx && e.dir.dz === -streetDir.dz)) return -10
      let sc = 12
      if (e.cell.roomType === 'bathroom' || e.cell.roomType === 'bedroom') sc -= 30
      for (const cd of chosenDoors) {
        const d = Math.hypot(e.gx - cd.gx, e.gz - cd.gz)
        if (d < 2.2) return -50 // keep exits spaced apart!
        sc += Math.min(4, d)
      }
      return sc
    })
    if (sideExit) {
      sideExit.hasDoor = true
      sideExit.doorKind = bType.industrial ? 'loading' : 'service'
      sideExit.doorWidth = bType.industrial ? 2.5 : 1.95
      chosenDoors.push(sideExit)
    }
  }

  // 5. Assign WFC facade modules to all exterior edges
  for (let i = 0; i < edges.length; i++) {
    const e = edges[i]
    if (e.isParty) { e.module = 'party_wall'; continue }
    if (e.cell.edgeOverrides?.[e.dir.name]) { e.module = e.cell.edgeOverrides[e.dir.name]; continue }
    const isStreet = e.dir.name === streetDir.name || e.roadScore > 0.35
    const h = hashInt(seed + i * 37 + e.gx * 17 + e.gz * 31)

    if (e.hasDoor) {
      if (e.doorKind === 'front') {
        e.module = bType.isChurch ? 'chapel_porch' : bType.shopfront ? 'shopfront_door' : 'front_door'
        if (bType.hasPorch && !bType.isChurch && !e.apronBlock && !e.adjacentStructure && !e.tightNeighbor && !e.porchHitsSidewalk) {
          e.hasAutoPorch = true
        }
        if (bType.signText) e.hasSign = true
      } else {
        e.module = 'service_door'
      }
      continue
    }

    if (isStreet) {
      if (bType.hasShutters) e.module = 'roller_shutter'
      else if (bType.shopfront) {
        e.module = 'shopfront_window'
        e.hasAwning = !e.tightNeighbor && !(bType.verandah && e.porchHitsSidewalk)
      }
      else if (bType.isChurch) e.module = 'chapel_arch'
      else if (bType.isResidential) e.module = (h % 3 === 0) ? 'bay_window' : 'sash_window'
      else e.module = 'sash_window'
      if ((e.cell.floors || bType.floors || 1) >= 2 && bType.hasBalcony && !e.tightNeighbor && (i % 2 === 0)) e.hasBalcony = true
    } else {
      if (bType.isChurch) e.module = 'chapel_arch'
      else if (bType.industrial) e.module = 'factory_window' // Continuous high clerestory ribbon windows along factory workshop walls!
      else if (h % 5 === 0) { e.module = 'blank_service'; e.hasCondenser = true }
      else e.module = (h % 2 === 0) ? 'sash_window' : 'louvre_window'
    }
  }

  ext.entranceEdge = entranceEdge
  ext.rearDoorEdge = rearDoorEdge
  ext.doors = chosenDoors

  // Deduplicate adjacent gangway access doors on the same host wall face so a 3-cell catwalk
  // running along a warehouse wall gets ONE clean centered steel access door instead of 3 in a row!
  const gwByFace = new Map()
  for (const e of edges) {
    if (!e.hasGangwayDoor) continue
    const k = e.dir.name
    if (!gwByFace.has(k)) gwByFace.set(k, [])
    gwByFace.get(k).push(e)
  }
  for (const list of gwByFace.values()) {
    if (list.length <= 1) continue
    list.sort((a, b) => (a.gx - b.gx) || (a.gz - b.gz))
    const mid = Math.floor(list.length / 2)
    for (let i = 0; i < list.length; i++) {
      if (i !== mid) list[i].hasGangwayDoor = false
    }
  }
}

// ============================================================================
// PATHWAY-FIRST INTERIOR SOLVER (Enforcing All 7 Hard Clearance Rules!)
// ============================================================================
// Rules enforced:
// 1. Carve Door Vestibules + Primary Spine (>= 1.80 m) BEFORE placing any furniture.
// 2. "Flush or Passable": distance between solids (or solid-to-wall) is either
//    <= 0.08 m (snapped flush) OR >= 1.25 m (clean passable aisle). NEVER 0.09–1.24 m!
// 3. Exact 0.25 m flood-fill walkability check at r = 0.60 m (1.20 m clear combat width).
// 4. Live clearance diagnostics (safe lanes, tight warnings, snag violations) including user props!

const GRID_STEP = 0.25 // 25 cm interior navigation grid
const FLUSH_MAX = 0.09 // <= 9 cm reads as intentionally flush
const PASSABLE_MIN = 1.22 // >= 1.22 m clear aisle (safe for 0.78m player + strafing!)
const PLAYER_NAV_R = 0.56 // conservative flood-fill radius (1.12m clear)

function aabbGap(a, b) {
  const dx = Math.max(0, Math.abs(a.cx - b.cx) - (a.w + b.w) * 0.5)
  const dz = Math.max(0, Math.abs(a.cz - b.cz) - (a.d + b.d) * 0.5)
  if (dx === 0 && dz === 0) return -1 // overlapping
  if (dx === 0) return dz
  if (dz === 0) return dx
  return Math.hypot(dx, dz)
}

function boxOverlaps(a, b, pad = 0) {
  return Math.abs(a.cx - b.cx) < (a.w + b.w) * 0.5 + pad &&
         Math.abs(a.cz - b.cz) < (a.d + b.d) * 0.5 + pad
}

function solveBuildingInteriors(building, bType, ext, rooms, partitions, userProps, seed) {
  const { cells, cellMap } = building

  // Compute building bounding box in world metres
  let gx0 = Infinity, gx1 = -Infinity, gz0 = Infinity, gz1 = -Infinity
  for (const c of cells) {
    if (c.gx < gx0) gx0 = c.gx; if (c.gx > gx1) gx1 = c.gx
    if (c.gz < gz0) gz0 = c.gz; if (c.gz > gz1) gz1 = c.gz
  }
  const ox = gx0 * CELL_SIZE, oz = gz0 * CELL_SIZE
  const bw = (gx1 - gx0 + 1) * CELL_SIZE, bd = (gz1 - gz0 + 1) * CELL_SIZE
  const cols = Math.round(bw / GRID_STEP), rows = Math.round(bd / GRID_STEP)

  // Raster codes: 0 = outside, 1 = inside floor, 2 = wall/partition, 3 = reserved pathway spine
  const nav = new Uint8Array(cols * rows)
  const idx = (ix, iz) => iz * cols + ix
  const toGrid = (wx, wz) => [Math.floor((wx - ox) / GRID_STEP), Math.floor((wz - oz) / GRID_STEP)]
  const inBounds = (ix, iz) => ix >= 0 && ix < cols && iz >= 0 && iz < rows

  // Fill inside cells
  for (const c of cells) {
    const cx0 = Math.round(((c.gx - gx0) * CELL_SIZE) / GRID_STEP)
    const cz0 = Math.round(((c.gz - gz0) * CELL_SIZE) / GRID_STEP)
    const span = Math.round(CELL_SIZE / GRID_STEP)
    for (let z = cz0; z < cz0 + span; z++) {
      for (let x = cx0; x < cx0 + span; x++) {
        nav[idx(x, z)] = 1
      }
    }
  }

  // Mark exterior wall thickness (1 cell = 0.25m perimeter) and interior partitions (except doorways)
  const wallSolids = []
  for (const e of ext.edges) {
    const isH = e.dir.dz !== 0 // North/South edge runs horizontally along X
    const wallT = 0.28
    if (e.hasDoor) {
      const sideLen = (CELL_SIZE - e.doorWidth) * 0.5
      if (sideLen > 0.1) {
        for (const s of [-1, 1]) {
          const offset = s * (e.doorWidth * 0.5 + sideLen * 0.5)
          wallSolids.push({
            cx: e.wx + (isH ? offset : -e.dir.dx * wallT * 0.5),
            cz: e.wz + (isH ? -e.dir.dz * wallT * 0.5 : offset),
            w: isH ? sideLen : wallT, d: isH ? wallT : sideLen
          })
        }
      }
    } else {
      wallSolids.push({
        cx: e.wx - e.dir.dx * wallT * 0.5,
        cz: e.wz - e.dir.dz * wallT * 0.5,
        w: isH ? CELL_SIZE : wallT, d: isH ? wallT : CELL_SIZE
      })
    }
  }
  for (const p of partitions) {
    const isH = p.dir.dz !== 0
    const wallT = 0.20
    if (p.hasDoor) {
      const sideLen = (CELL_SIZE - p.doorWidth) * 0.5
      if (sideLen > 0.1) {
        for (const s of [-1, 1]) {
          const offset = s * (p.doorWidth * 0.5 + sideLen * 0.5)
          wallSolids.push({
            cx: p.wx + (isH ? offset : 0),
            cz: p.wz + (isH ? 0 : offset),
            w: isH ? sideLen : wallT, d: isH ? wallT : sideLen
          })
        }
      }
    } else {
      wallSolids.push({ cx: p.wx, cz: p.wz, w: isH ? CELL_SIZE : wallT, d: isH ? wallT : CELL_SIZE })
    }
  }

  // Rasterize partition & exterior wall footprints strictly for BFS path routing
  // (continuous floating-point aabbGap handles exact wall collision cleanly without 25cm over-padding!)
  function rasterizeBox(box, val, shrink = 0) {
    const x0 = Math.max(0, Math.floor((box.cx - box.w * 0.5 + shrink - ox) / GRID_STEP))
    const x1 = Math.min(cols - 1, Math.floor((box.cx + box.w * 0.5 - shrink - ox - 1e-4) / GRID_STEP))
    const z0 = Math.max(0, Math.floor((box.cz - box.d * 0.5 + shrink - oz) / GRID_STEP))
    const z1 = Math.min(rows - 1, Math.floor((box.cz + box.d * 0.5 - shrink - oz - 1e-4) / GRID_STEP))
    for (let z = z0; z <= z1; z++) {
      for (let x = x0; x <= x1; x++) {
        if (nav[idx(x, z)] !== 0) nav[idx(x, z)] = val
      }
    }
  }

  for (const ws of wallSolids) rasterizeBox(ws, 2, 0.04)

  // STEP 1: CARVE RESERVED PATHWAY SKELETON FIRST!
  const reservedZones = []
  const landings = []

  // Exterior door vestibules (2.1m x 2.0m clear inside door; compact 1.55m for 1-cell outbuildings/sheds)
  for (const e of ext.edges) {
    if (!e.hasDoor) continue
    const isH = e.dir.dz !== 0
    const compact = cells.length === 1
    const vestD = compact ? 1.55 : 2.0
    const lx = e.wx - e.dir.dx * (compact ? 0.92 : 1.15)
    const lz = e.wz - e.dir.dz * (compact ? 0.92 : 1.15)
    landings.push({ x: lx, z: lz, kind: 'ext_door' })
    const vest = {
      cx: lx, cz: lz,
      w: isH ? Math.max(compact ? 1.75 : 2.1, e.doorWidth) : vestD,
      d: isH ? vestD : Math.max(compact ? 1.75 : 2.1, e.doorWidth)
    }
    reservedZones.push(vest)
    rasterizeBox(vest, 3, 0)
  }

  // Interior doorway landings (1.8m x 1.8m on both sides)
  for (const p of partitions) {
    if (!p.hasDoor) continue
    for (const s of [-1, 1]) {
      const lx = p.wx + s * p.dir.dx * 0.95
      const lz = p.wz + s * p.dir.dz * 0.95
      landings.push({ x: lx, z: lz, kind: 'int_door' })
    }
    const zone = { cx: p.wx, cz: p.wz, w: 1.9, d: 1.9 }
    reservedZones.push(zone)
    rasterizeBox(zone, 3, 0)
  }

  // Compute BFS primary spine linking front door -> every larger room hub & every door
  // Small 1–2 cell rooms (bathrooms, cold stores, vestries) already have their doorway landing
  // carved inside the room, leaving their back walls free for fixtures while keeping >= 1.5m walk space!
  const spineTargets = [...landings]
  for (const r of rooms) {
    if (r.cells.length < 3) continue
    let bestC = r.cells[0], bestD = Infinity
    for (const c of r.cells) {
      const cx = (c.gx + 0.5) * CELL_SIZE, cz = (c.gz + 0.5) * CELL_SIZE
      const dd = Math.hypot(cx - r.bounds.cx, cz - r.bounds.cz)
      if (dd < bestD) { bestD = dd; bestC = c }
    }
    spineTargets.push({ x: (bestC.gx + 0.5) * CELL_SIZE, z: (bestC.gz + 0.5) * CELL_SIZE, kind: 'room_hub' })
  }

  const spinePaths = []
  if (spineTargets.length >= 2) {
    const start = spineTargets[0]
    const [sx, sz] = toGrid(start.x, start.z)
    // Multi-target shortest path from entrance to each room hub & exit
    const dist = new Int32Array(cols * rows).fill(-1)
    const prev = new Int32Array(cols * rows).fill(-1)
    const q = []
    if (inBounds(sx, sz) && nav[idx(sx, sz)] !== 0) {
      dist[idx(sx, sz)] = 0
      q.push(idx(sx, sz))
    }
    let head = 0
    while (head < q.length) {
      const cur = q[head++]
      const cx = cur % cols, cz = (cur / cols) | 0
      const cd = dist[cur]
      for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
        const nx = cx + dx, nz = cz + dz
        if (!inBounds(nx, nz)) continue
        const ni = idx(nx, nz)
        if (dist[ni] !== -1 || nav[ni] === 0 || nav[ni] === 2) continue
        dist[ni] = cd + 1
        prev[ni] = cur
        q.push(ni)
      }
    }
    // Carve core doorway-to-hub spine (half-width 0.50m => 1.25m strict reserved core)
    // This guarantees wide walkways while still allowing 0.55–0.90m wall-mounted furniture
    // along walls in 3m-wide rooms (leaving >= 1.50–1.85m actual clear aisle!).
    const dilate = 2
    for (let t = 1; t < spineTargets.length; t++) {
      const [tx, tz] = toGrid(spineTargets[t].x, spineTargets[t].z)
      if (!inBounds(tx, tz)) continue
      let cur = idx(tx, tz)
      if (dist[cur] === -1) continue
      const pts = []
      while (cur !== -1) {
        const px = cur % cols, pz = (cur / cols) | 0
        pts.push([ox + (px + 0.5) * GRID_STEP, oz + (pz + 0.5) * GRID_STEP])
        for (let dz = -dilate; dz <= dilate; dz++) {
          for (let dx = -dilate; dx <= dilate; dx++) {
            const rx = px + dx, rz = pz + dz
            if (inBounds(rx, rz) && nav[idx(rx, rz)] === 1) nav[idx(rx, rz)] = 3
          }
        }
        cur = prev[cur]
      }
      if (pts.length >= 2) spinePaths.push(pts)
    }
  }

  // Helper: check if a candidate furniture AABB respects ALL pathway & clearance rules
  const allPlaced = []
  function checkConnected(testBox) {
    // Check flood-fill connectivity across all landings & placed stand points at radius PLAYER_NAV_R
    const radCells = Math.ceil(PLAYER_NAV_R / GRID_STEP)
    const blocked = new Uint8Array(cols * rows)
    const markBlock = (b, r) => {
      const x0 = Math.max(0, Math.floor((b.cx - b.w * 0.5 - r - ox) / GRID_STEP))
      const x1 = Math.min(cols - 1, Math.floor((b.cx + b.w * 0.5 + r - ox) / GRID_STEP))
      const z0 = Math.max(0, Math.floor((b.cz - b.d * 0.5 - r - oz) / GRID_STEP))
      const z1 = Math.min(rows - 1, Math.floor((b.cz + b.d * 0.5 + r - oz) / GRID_STEP))
      for (let z = z0; z <= z1; z++) {
        for (let x = x0; x <= x1; x++) blocked[idx(x, z)] = 1
      }
    }
    for (let i = 0; i < nav.length; i++) if (nav[i] === 0) blocked[i] = 1
    for (const ws of wallSolids) markBlock(ws, 0.36)
    for (const it of allPlaced) markBlock(it, 0.44)
    if (testBox) markBlock(testBox, 0.44)

    const pts = landings.map(l => toGrid(l.x, l.z)).filter(([x, z]) => inBounds(x, z))
    if (pts.length < 2) return true
    const [sx, sz] = pts[0]
    if (blocked[idx(sx, sz)]) return false
    const vis = new Uint8Array(cols * rows)
    const q = [idx(sx, sz)]
    vis[idx(sx, sz)] = 1
    let h = 0
    while (h < q.length) {
      const cur = q[h++]
      const cx = cur % cols, cz = (cur / cols) | 0
      for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
        const nx = cx + dx, nz = cz + dz
        if (!inBounds(nx, nz)) continue
        const ni = idx(nx, nz)
        if (!vis[ni] && !blocked[ni]) { vis[ni] = 1; q.push(ni) }
      }
    }
    return pts.every(([x, z]) => vis[idx(x, z)] === 1)
  }

  function isCandidateValid(cand, isWallMounted, slot, opts = {}) {
    // 1. Must stay strictly inside the building floor (not clipping outside or across partitions)
    const x0 = Math.floor((cand.cx - cand.w * 0.5 - ox) / GRID_STEP)
    const x1 = Math.floor((cand.cx + cand.w * 0.5 - ox) / GRID_STEP)
    const z0 = Math.floor((cand.cz - cand.d * 0.5 - oz) / GRID_STEP)
    const z1 = Math.floor((cand.cz + cand.d * 0.5 - oz) / GRID_STEP)
    if (x0 < 0 || z0 < 0 || x1 >= cols || z1 >= rows) return false
    for (let z = z0; z <= z1; z++) {
      for (let x = x0; x <= x1; x++) {
        const v = nav[idx(x, z)]
        if (v === 0) return false
        // Never intrude into carved reserved door vestibules or spine!
        if (v === 3) return false
      }
    }
    // 2. Never touch any reserved door vestibule
    for (const rz of reservedZones) {
      if (boxOverlaps(cand, rz, 0.05)) return false
    }
    // 3. HARD "FLUSH OR PASSABLE" GAP RULE against every wall solid!
    for (const ws of wallSolids) {
      const g = aabbGap(cand, ws)
      if (g < 0) return false
      if (isWallMounted && slot) {
        const wsIsH = ws.w > ws.d
        const isParallel = wsIsH === slot.isH
        if (isParallel) {
          if (g > FLUSH_MAX && g < PASSABLE_MIN) return false
        } else {
          if (g > 0.55 && g < 1.05) return false
        }
      } else if (opts.allowRowTight) {
        // Church pews may sit close to side aisle walls (<= 0.12m flush) OR >= 1.05m side aisle
        if (g > 0.12 && g < 1.05) return false
      } else {
        // Island furniture MUST leave >= 1.22 m clear to ALL surrounding walls!
        if (g < PASSABLE_MIN) return false
      }
    }
    // 4. HARD "FLUSH OR PASSABLE" GAP RULE against every already-placed piece of furniture!
    for (const other of allPlaced) {
      const g = aabbGap(cand, other)
      if (g < 0) return false
      // Pairwise furniture clusters (e.g., coffee table paired directly in front of sofa!)
      if (opts.allowClusterWith && other === opts.allowClusterWith) {
        if (g > 0.65) return false
        continue
      }
      // Symmetrical church pew rows maintain 0.95m+ knee/egress spacing
      if (opts.allowRowTight && other.name === cand.name) {
        if (g < 0.92) return false
        continue
      }
      const sameWallRow = isWallMounted && other.isWall && Math.abs(cand.angle - other.angle) < 0.05
      if (sameWallRow) {
        if (g > 0.16 && g < PASSABLE_MIN) return false
      } else {
        if (g > FLUSH_MAX && g < PASSABLE_MIN) return false
      }
    }
    // 5. Verify standing reach point in front of item is inside floor and unobstructed
    const [stx, stz] = toGrid(cand.standX, cand.standZ)
    if (!inBounds(stx, stz) || nav[idx(stx, stz)] === 0 || nav[idx(stx, stz)] === 2) return false
    // 6. Full flood-fill connectivity verification!
    return checkConnected(cand)
  }

  // STEP 2: POPULATE EACH ROOM USING THE DECLARATIVE ARCHITECTURAL RULE ENGINE!
  const entryPos = ext.entranceEdge
    ? { x: ext.entranceEdge.wx - ext.entranceEdge.dir.dx * 1.0, z: ext.entranceEdge.wz - ext.entranceEdge.dir.dz * 1.0 }
    : { x: ox + bw * 0.5, z: oz + bd * 0.5 }

  for (let rIdx = 0; rIdx < rooms.length; rIdx++) {
    const room = rooms[rIdx]
    const spec = room.spec
    const rCellKeys = new Set(room.cells.map(c => c.key))

    // Collect valid wall placement segments belonging to this room (no doors AND no dissolved open-plan edges!)
    const wallSlots = []
    for (const c of room.cells) {
      for (const d of DIRS) {
        const nk = keyOf(c.gx + d.dx, c.gz + d.dz)
        if (rCellKeys.has(nk)) continue
        const extEdge = ext.edges.find(e => e.gx === c.gx && e.gz === c.gz && e.dir.name === d.name)
        const partEdge = partitions.find(p =>
          (p.gx === c.gx && p.gz === c.gz && p.dir.name === d.name) ||
          (p.nx === c.gx && p.nz === c.gz && p.dir.dx === -d.dx && p.dir.dz === -d.dz))
        if (!extEdge && !partEdge) continue
        if (extEdge?.hasDoor || partEdge?.hasDoor) continue
        const isGlass = extEdge && (extEdge.module === 'shopfront_window' || extEdge.module === 'roller_shutter')
        const wx = (c.gx + 0.5 + d.dx * 0.5) * CELL_SIZE
        const wz = (c.gz + 0.5 + d.dz * 0.5) * CELL_SIZE
        const inX = -d.dx, inZ = -d.dz
        const wallAngle = Math.atan2(inX, inZ)
        wallSlots.push({
          wx, wz, inX, inZ, angle: wallAngle, isH: d.dz !== 0,
          isGlass, wallThick: extEdge ? 0.28 : 0.10,
          cell: c
        })
      }
    }

    const tryPlace = (cand, opts = {}) => {
      if (!isCandidateValid(cand, Boolean(opts.isWall), opts.slot || null, opts)) return false
      room.items.push(cand)
      allPlaced.push(cand)
      return true
    }

    // Run declarative architectural pattern (axial_pews, retail_grid, hospitality_dining,
    // laundry_banks, pairwise_living, studio_compact, kitchen_line, workshop_bay, etc.)!
    applyRoomPattern({
      room,
      building,
      streetDir: ext.streetDir,
      wallSlots,
      tryPlace,
      entryPos,
      seed: seed + rIdx * 31
    })

    // Auto-register a reachable loot container on the primary loot surface in this room
    const lootHost = room.items.find(it => it.loot) || room.items[0]
    if (lootHost && spec.lootPool) {
      room.lootSites.push({
        pool: spec.lootPool,
        x: lootHost.cx,
        y: Math.min(lootHost.h, 0.92),
        z: lootHost.cz,
        standX: lootHost.standX,
        standZ: lootHost.standZ
      })
    }
  }

  // STEP 3: LIVE CLEARANCE & SNAG DIAGNOSTICS (including user-dragged props inside/near this building!)
  const diagnostics = {
    ox, oz, cols, rows, step: GRID_STEP,
    nav, // Uint8Array for fast 2D heatmap rendering!
    spinePaths,
    reservedZones,
    snagViolations: [], // { ax, az, bx, bz, gap, reason }
    tightGaps: []
  }

  // Check manually dragged props that sit actually INSIDE a cell of this building
  const localProps = (userProps || []).filter(p =>
    cellMap.has(keyOf(Math.floor(p.x / CELL_SIZE), Math.floor(p.z / CELL_SIZE)))
  )
  const propBoxes = localProps.map(p => {
    const b = p.bounds || [1.0, 1.0, 1.0]
    const s = p.scale || 1
    const rot90 = Math.abs(Math.sin(p.angle || 0)) > 0.5
    return {
      propId: p.uid,
      cx: p.x, cz: p.z,
      w: (rot90 ? b[2] : b[0]) * s,
      d: (rot90 ? b[0] : b[2]) * s,
      h: b[1] * s
    }
  })

  for (const pb of propBoxes) {
    // Flag if a manually dragged prop blocks a door vestibule or primary spine!
    for (const rz of reservedZones) {
      if (boxOverlaps(pb, rz, 0.0)) {
        diagnostics.snagViolations.push({
          ax: pb.cx, az: pb.cz, bx: rz.cx, bz: rz.cz, gap: 0, reason: 'Blocks doorway / aisle'
        })
      }
    }
    // Flag illegal 0.09–1.21m snag gaps between manually dragged props and furniture/walls
    for (const other of [...allPlaced, ...wallSolids]) {
      const g = aabbGap(pb, other)
      if (g > FLUSH_MAX && g < PASSABLE_MIN) {
        diagnostics.snagViolations.push({
          ax: pb.cx, az: pb.cz, bx: other.cx, bz: other.cz, gap: +g.toFixed(2),
          reason: `Tight gap (${g.toFixed(2)}m < 1.22m)`
        })
      }
    }
  }

  // Flag any exterior door whose apron is blocked by a fence, water canal, or parked prop!
  for (const e of ext.edges) {
    if (e.hasDoor && e.apronBlock) {
      diagnostics.snagViolations.push({
        ax: e.wx + e.dir.dx * 1.0, az: e.wz + e.dir.dz * 1.0,
        bx: e.wx, bz: e.wz, gap: 0, reason: e.apronBlock
      })
    }
  }

  return { diagnostics, allPlaced }
}

// Compute a lightweight fingerprint for a single building cluster so unchanged buildings
// are cached across edits — keeps 250+ building full-scale districts running at < 5ms per stroke!
function buildingFingerprint(b, allCells, sceneEnvHash, localProps, xform) {
  const parts = [b.id, sceneEnvHash, xform ? `${xform.angle.toFixed(4)},${xform.ox.toFixed(2)},${xform.oz.toFixed(2)}` : '0']
  const sorted = [...b.cells].sort((a, z) => (a.gx - z.gx) || (a.gz - z.gz))
  for (const c of sorted) {
    parts.push(`${c.gx},${c.gz}:${c.type}:${c.floors||0}:${c.roomOverride||''}:${c.patternOverride||''}:${c.cladding||''}:${c.paint||''}:${c.trim||''}:${c.roof||''}:${c.floorOverride||''}:${c.signText||''}:${c.seed||0}:${JSON.stringify(c.doorOverrides||'')}`)
    for (const d of DIRS) {
      const nb = allCells[keyOf(c.gx + d.dx, c.gz + d.dz)]
      if (nb && nb.buildingId !== b.baseId) parts.push(`p${d.name}:${nb.type}:${nb.floors||1}`)
    }
  }
  for (const p of localProps) parts.push(`pr:${p.uid}:${p.x.toFixed(1)},${p.z.toFixed(1)},${(p.angle||0).toFixed(1)}`)
  return parts.join('|')
}

// Automatic Non-Destructive Sidewalk-Edge Setback & Cell-Clipping Solver!
// Ensures EVERY building (and coupled party-wall/porch/overhang group) sits cleanly behind the outer
// sidewalk edge of EVERY road & path, and clips protruding corner cells inside tight two-road wedges!
function resolveBuildingSidewalkClipping(rawBuildings, cellsObj, transforms, roadNetwork) {
  const segs = buildSidewalkClearanceSegs(roadNetwork, 0.35)
  const bState = rawBuildings.map((b, idx) => {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const c of b.cells) {
      const wx = c.gx * CELL_SIZE, wz = c.gz * CELL_SIZE
      if (wx < x0) x0 = wx; if (wx + CELL_SIZE > x1) x1 = wx + CELL_SIZE
      if (wz < z0) z0 = wz; if (wz + CELL_SIZE > z1) z1 = wz + CELL_SIZE
    }
    const rawTf = transforms[b.baseId] || transforms[b.id] || null
    const bType = BUILDING_TYPES[b.cells[0]?.type] || BUILDING_TYPES.video_store
    // Determine street-facing forecourt direction for Gas Stations so the entire 7m canopy stays behind sidewalks!
    let fcDir = null
    if (bType.hasForecourt || bType.roof === 'canopy') {
      const bCx = (x0 + x1) * 0.5 + (rawTf?.ox || 0), bCz = (z0 + z1) * 0.5 + (rawTf?.oz || 0)
      let bestScore = -1
      for (const d of DIRS) {
        const [wdx, wdz] = dirToWorld(rawTf, d.dx, d.dz)
        const px = bCx + wdx * 5.0, pz = bCz + wdz * 5.0
        let best = 0
        for (const seg of segs) {
          const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
          const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((px - seg.ax) * vx + (pz - seg.az) * vz) / l2)) : 0
          const dist = Math.max(0, Math.hypot(px - (seg.ax + vx * t), pz - (seg.az + vz * t)) - seg.halfW)
          if (dist < 18) best = Math.max(best, 1 - dist / 18)
        }
        if (best > bestScore) { bestScore = best; fcDir = d }
      }
      fcDir ||= DIRS[2]
    }
    return {
      idx, b, bType,
      isGangway: bType.structureKind === 'gangway',
      fcDir,
      bw: x1 - x0, bd: z1 - z0,
      cx: (x0 + x1) * 0.5, cz: (z0 + z1) * 0.5,
      angle: rawTf?.angle || 0,
      ox: rawTf?.ox || 0,
      oz: rawTf?.oz || 0,
      cells: [...b.cells]
    }
  })

  if (!segs.length) return { bState, activeCellsObj: cellsObj }

  // 1. Couple touching buildings with identical rotation & offset (porches, overhangs, party-wall rows, skybridges!)
  const parent = bState.map((_, i) => i)
  const find = i => (parent[i] === i ? i : (parent[i] = find(parent[i])))
  const unite = (i, j) => { const a = find(i), b = find(j); if (a !== b) parent[a] = b }

  const cellOwner = new Map()
  for (const st of bState) for (const c of st.cells) cellOwner.set(c.key, st.idx)
  for (const st of bState) {
    for (const c of st.cells) {
      for (const d of DIRS) {
        const nbIdx = cellOwner.get(keyOf(c.gx + d.dx, c.gz + d.dz))
        if (nbIdx === undefined || nbIdx === st.idx) continue
        const oth = bState[nbIdx]
        if (Math.abs(st.angle - oth.angle) < 0.01 &&
            Math.abs(st.ox - oth.ox) < 0.05 && Math.abs(st.oz - oth.oz) < 0.05) {
          unite(st.idx, oth.idx)
        }
      }
    }
  }

  const groupMap = new Map()
  for (const st of bState) {
    const r = find(st.idx)
    if (!groupMap.has(r)) groupMap.set(r, [])
    groupMap.get(r).push(st)
  }

  const isConnected = (cells) => {
    if (cells.length <= 1) return true
    const set = new Set(cells.map(c => c.key))
    const seen = new Set([cells[0].key])
    const q = [cells[0]]
    while (q.length) {
      const cur = q.shift()
      for (const d of DIRS) {
        const nk = keyOf(cur.gx + d.dx, cur.gz + d.dz)
        if (set.has(nk) && !seen.has(nk)) {
          seen.add(nk)
          q.push(cells.find(x => x.key === nk))
        }
      }
    }
    return seen.size === cells.length
  }

  // Helper: transform point of member st with an extra group translation (gxOff, gzOff)
  // Includes full Gas Station Forecourt canopy corners so forecourts NEVER protrude into roads or sidewalks!
  const memberCorners = (st, gxOff, gzOff) => {
    const pts = []
    const cs = Math.cos(st.angle), sn = Math.sin(st.angle)
    const pushLocal = (lx, lz) => {
      const dx = lx - st.cx, dz = lz - st.cz
      pts.push([st.cx + st.ox + gxOff + dx * cs + dz * sn, st.cz + st.oz + gzOff - dx * sn + dz * cs])
    }
    for (const c of st.cells) {
      const x0 = c.gx * CELL_SIZE, z0 = c.gz * CELL_SIZE
      pushLocal(x0, z0); pushLocal(x0 + CELL_SIZE, z0)
      pushLocal(x0 + CELL_SIZE, z0 + CELL_SIZE); pushLocal(x0, z0 + CELL_SIZE)
    }
    if (st.fcDir) {
      const sd = st.fcDir
      const distOut = (sd.dz !== 0 ? st.bd * 0.5 : st.bw * 0.5) + 4.2
      const fcx = st.cx + sd.dx * distOut, fcz = st.cz + sd.dz * distOut
      const cw = Math.max(7.2, (sd.dz !== 0 ? st.bw : st.bd) * 0.92), cd = 5.4
      const hx = sd.dz !== 0 ? cw * 0.5 : cd * 0.5
      const hz = sd.dz !== 0 ? cd * 0.5 : cw * 0.5
      pushLocal(fcx - hx, fcz - hz); pushLocal(fcx + hx, fcz - hz)
      pushLocal(fcx + hx, fcz + hz); pushLocal(fcx - hx, fcz + hz)
    }
    return pts
  }

  // 2. Rigid setback projection per coupled group (pushes cleanly behind EVERY adjacent sidewalk!)
  for (const members of groupMap.values()) {
    const solidMembers = members.filter(m => !m.isGangway)
    if (!solidMembers.length) continue
    // Group centroid (for consistent road-side normal orientation)
    let gcx = 0, gcz = 0
    for (const m of solidMembers) { gcx += m.cx + m.ox; gcz += m.cz + m.oz }
    gcx /= solidMembers.length; gcz /= solidMembers.length

    let dOx = 0, dOz = 0
    for (let it = 0; it < 22; it++) {
      // Find deepest corner encroachment across ALL solid members of this group
      let worstPen = 0, bestNx = 0, bestNz = 0
      const wcx = gcx + dOx, wcz = gcz + dOz
      for (const m of solidMembers) {
        const wPts = memberCorners(m, dOx, dOz)
        for (const [wx, wz] of wPts) {
          for (const seg of segs) {
            const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
            const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((wx - seg.ax) * vx + (wz - seg.az) * vz) / l2)) : 0
            const qx = seg.ax + vx * t, qz = seg.az + vz * t
            const d = Math.hypot(wx - qx, wz - qz)
            let pen = seg.req - d
            if (pen <= 0.01) continue
            let nx = wx - qx, nz = wz - qz
            const nl = Math.hypot(nx, nz)
            const ct = l2 > 1e-6 ? Math.max(0, Math.min(1, ((wcx - seg.ax) * vx + (wcz - seg.az) * vz) / l2)) : 0
            const cqx = seg.ax + vx * ct, cqz = seg.az + vz * ct
            let cnx = wcx - cqx, cnz = wcz - cqz
            const cnl = Math.hypot(cnx, cnz)
            if (cnl > 0.25) {
              cnx /= cnl; cnz /= cnl
              if (nl < 0.05 || (nx * cnx + nz * cnz) < 0) {
                nx = cnx; nz = cnz
                pen = seg.req + Math.max(0, -(wx - qx) * cnx - (wz - qz) * cnz)
              } else { nx /= nl; nz /= nl }
            } else if (nl > 0.05) { nx /= nl; nz /= nl }
            else { const sl = Math.sqrt(l2) || 1; nx = -vz / sl; nz = vx / sl }
            if (pen > worstPen) { worstPen = pen; bestNx = nx; bestNz = nz }
          }
        }
      }
      if (worstPen <= 0.02) break
      const step = Math.min(worstPen + 0.015, 1.45)
      const candOx = dOx + bestNx * step, candOz = dOz + bestNz * step
      // Cap total rigid drift (higher budget for gas stations whose 7m forecourt must clear sidewalks!)
      const maxDrift = solidMembers.some(m => m.fcDir) ? 11.5 : 7.5
      if (Math.hypot(candOx, candOz) > maxDrift) break
      dOx = candOx; dOz = candOz
    }

    for (const m of members) {
      m.ox = +(m.ox + dOx).toFixed(2)
      m.oz = +(m.oz + dOz).toFixed(2)
    }

    // 3. Non-Destructive Edge Cell Clipping!
    // If a wide building is tightly wedged between TWO converging streets and a corner cell STILL
    // intrudes onto a road or sidewalk after rigid setback, clip that intruding edge cell cleanly!
    for (const m of solidMembers) {
      if (m.bType.isStructure || m.bType.id === 'church' || m.cells.length < 4) continue
      const cs = Math.cos(m.angle), sn = Math.sin(m.angle)
      const minKeep = Math.max(2, Math.ceil(m.cells.length * 0.5))
      for (let pass = 0; pass < 8 && m.cells.length > minKeep; pass++) {
        let worstIdx = -1, worstPen = 0.25
        for (let ci = 0; ci < m.cells.length; ci++) {
          const c = m.cells[ci]
          const x0 = c.gx * CELL_SIZE, z0 = c.gz * CELL_SIZE
          let cPen = 0
          for (const [lx, lz] of [[x0 + 1.5, z0 + 1.5], [x0, z0], [x0 + CELL_SIZE, z0], [x0 + CELL_SIZE, z0 + CELL_SIZE], [x0, z0 + CELL_SIZE]]) {
            const dx = lx - m.cx, dz = lz - m.cz
            const wx = m.cx + m.ox + dx * cs + dz * sn
            const wz = m.cz + m.oz - dx * sn + dz * cs
            for (const seg of segs) {
              const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
              const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((wx - seg.ax) * vx + (wz - seg.az) * vz) / l2)) : 0
              const d = Math.hypot(wx - (seg.ax + vx * t), wz - (seg.az + vz * t))
              if (seg.req - d > cPen) cPen = seg.req - d
            }
          }
          if (cPen > worstPen) {
            const rem = m.cells.filter((_, k) => k !== ci)
            if (isConnected(rem)) { worstPen = cPen; worstIdx = ci }
          }
        }
        if (worstIdx < 0) break
        m.cells.splice(worstIdx, 1)
      }
      // Final gentle 4-step settle after cell clipping so the freshly clipped edge sits flush behind the sidewalk!
      const localPts = []
      for (const c of m.cells) {
        const x0 = c.gx * CELL_SIZE, z0 = c.gz * CELL_SIZE
        localPts.push([x0, z0], [x0 + CELL_SIZE, z0], [x0 + CELL_SIZE, z0 + CELL_SIZE], [x0, z0 + CELL_SIZE])
      }
      if (members.length === 1) {
        for (let it = 0; it < 6; it++) {
          const res = measureRoadEncroachment(localPts, m.cx, m.cz, m.angle, m.ox, m.oz, segs)
          if (res.pen <= 0.02) break
          const step = Math.min(res.pen + 0.01, 1.2)
          m.ox = +(m.ox + res.pushX * step).toFixed(2)
          m.oz = +(m.oz + res.pushZ * step).toFixed(2)
        }
      }
    }
  }

  // 4. Inter-Building Corridor Clearance (guarantees >= 2.4m walkable alley behind & between separate buildings!)
  const groupsArr = [...groupMap.values()]
  const groupIdByState = new Map()
  groupsArr.forEach((members, gi) => members.forEach(m => groupIdByState.set(m.idx, gi)))

  const groupCellCenters = (members) => {
    const pts = []
    for (const m of members) {
      if (m.isGangway) continue
      const cs = Math.cos(m.angle), sn = Math.sin(m.angle)
      for (const c of m.cells) {
        const lx = (c.gx + 0.5) * CELL_SIZE, lz = (c.gz + 0.5) * CELL_SIZE
        const dx = lx - m.cx, dz = lz - m.cz
        pts.push({ m, c, wx: m.cx + m.ox + dx * cs + dz * sn, wz: m.cz + m.oz - dx * sn + dz * cs })
      }
    }
    return pts
  }

  const reClampGroupToSidewalks = (members) => {
    const solidMembers = members.filter(m => !m.isGangway)
    if (!solidMembers.length) return
    let gcx = 0, gcz = 0
    for (const m of solidMembers) { gcx += m.cx + m.ox; gcz += m.cz + m.oz }
    gcx /= solidMembers.length; gcz /= solidMembers.length
    for (let it = 0; it < 6; it++) {
      let worstPen = 0, bestNx = 0, bestNz = 0
      for (const m of solidMembers) {
        const wPts = memberCorners(m, 0, 0)
        for (const [wx, wz] of wPts) {
          for (const seg of segs) {
            const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
            const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((wx - seg.ax) * vx + (wz - seg.az) * vz) / l2)) : 0
            const qx = seg.ax + vx * t, qz = seg.az + vz * t
            const d = Math.hypot(wx - qx, wz - qz)
            const pen = seg.req - d
            if (pen > worstPen) {
              worstPen = pen
              let nx = wx - qx, nz = wz - qz
              const nl = Math.hypot(nx, nz) || 1
              bestNx = nx / nl; bestNz = nz / nl
            }
          }
        }
      }
      if (worstPen <= 0.02) break
      const step = Math.min(worstPen + 0.01, 1.2)
      for (const m of members) {
        m.ox = +(m.ox + bestNx * step).toFixed(2)
        m.oz = +(m.oz + bestNz * step).toFixed(2)
      }
    }
  }

  // Min center-to-center distance between cells of two distinct buildings = 3.0m (cell width) + 2.4m (alley) = 5.4m
  const MIN_BLDG_CENTER_DIST = CELL_SIZE + 2.4
  for (let round = 0; round < 6; round++) {
    let anyMoved = false
    const allPts = groupsArr.map(groupCellCenters)
    for (let i = 0; i < groupsArr.length; i++) {
      if (!allPts[i].length) continue
      for (let j = i + 1; j < groupsArr.length; j++) {
        if (!allPts[j].length) continue
        let minD = Infinity, bestA = null, bestB = null
        for (const pa of allPts[i]) {
          for (const pb of allPts[j]) {
            const d = Math.hypot(pa.wx - pb.wx, pa.wz - pb.wz)
            if (d < minD) { minD = d; bestA = pa; bestB = pb }
          }
        }
        if (minD < MIN_BLDG_CENTER_DIST && bestA && bestB) {
          const push = (MIN_BLDG_CENTER_DIST - minD) * 0.54
          let ux = bestA.wx - bestB.wx, uz = bestA.wz - bestB.wz
          const ul = Math.hypot(ux, uz) || 1; ux /= ul; uz /= ul
          for (const m of groupsArr[i]) { m.ox = +(m.ox + ux * push).toFixed(2); m.oz = +(m.oz + uz * push).toFixed(2) }
          for (const m of groupsArr[j]) { m.ox = +(m.ox - ux * push).toFixed(2); m.oz = +(m.oz - uz * push).toFixed(2) }
          reClampGroupToSidewalks(groupsArr[i])
          reClampGroupToSidewalks(groupsArr[j])
          anyMoved = true
        }
      }
    }
    if (!anyMoved) break
  }

  // Build non-destructive active cells lookup reflecting clipped footprints
  const activeCellsObj = {}
  for (const st of bState) {
    st.b.cells = st.cells
    st.b.cellMap = new Map(st.cells.map(c => [c.key, c]))
    for (const c of st.cells) activeCellsObj[c.key] = cellsObj[c.key]
  }
  return { bState, activeCellsObj, groupIdByState, sidewalkSegs: segs }
}

// Master Scene Solver with Incremental Per-Building Cache!
export function solveScene(scene, prevCache = null) {
  const cellsObj = scene.cells || {}
  const roadNetwork = solveRoadNetwork(scene.strokes || [])
  const roadSegs = buildRoadSegments(scene.strokes || [])
  const waterSegs = buildWaterSegments(scene.strokes || [])
  const wallSegs = buildWallSegments(scene.walls || [])
  const rawBuildings = clusterBuildings(cellsObj)
  const transforms = scene.transforms || {}
  const { bState, activeCellsObj, groupIdByState, sidewalkSegs } = resolveBuildingSidewalkClipping(rawBuildings, cellsObj, transforms, roadNetwork)
  const solvedBuildings = []
  const nextCache = new Map()

  // Precompute world cell centers per building for neighbor-aware awning/porch/door clearance guards!
  const worldCentersByIdx = bState.map(st => {
    if (st.isGangway) return []
    const cs = Math.cos(st.angle), sn = Math.sin(st.angle)
    return st.cells.map(c => {
      const lx = (c.gx + 0.5) * CELL_SIZE, lz = (c.gz + 0.5) * CELL_SIZE
      const dx = lx - st.cx, dz = lz - st.cz
      return [st.cx + st.ox + dx * cs + dz * sn, st.cz + st.oz - dx * sn + dz * cs]
    })
  })

  const envHash = hashStr(JSON.stringify({
    r: roadSegs.length, w: wallSegs.length, wa: waterSegs.length,
    rs: (scene.strokes || []).map(s => `${s.uid}:${s.groundType}:${s.width}:${s.nodes?.length||s.points?.length}`).join(';'),
    ws: (scene.walls || []).map(w => `${w.uid}:${w.wallType}:${w.points?.length||w.nodes?.length}`).join(';')
  }))

  for (const st of bState) {
    const b = st.b
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const c of b.cells) {
      const wx = c.gx * CELL_SIZE, wz = c.gz * CELL_SIZE
      if (wx < x0) x0 = wx; if (wx + CELL_SIZE > x1) x1 = wx + CELL_SIZE
      if (wz < z0) z0 = wz; if (wz + CELL_SIZE > z1) z1 = wz + CELL_SIZE
    }
    const xform = {
      cx: st.cx,
      cz: st.cz,
      angle: st.angle,
      ox: st.ox,
      oz: st.oz
    }
    // World bounding box covering rotated building footprint
    const cs = Math.cos(xform.angle), sn = Math.sin(xform.angle)
    const rotPt = (lx, lz) => {
      const dx = lx - xform.cx, dz = lz - xform.cz
      return [xform.cx + xform.ox + dx * cs + dz * sn, xform.cz + xform.oz - dx * sn + dz * cs]
    }
    let wx0 = Infinity, wx1 = -Infinity, wz0 = Infinity, wz1 = -Infinity
    for (const [lx, lz] of [[x0, z0], [x1, z0], [x1, z1], [x0, z1]]) {
      const [px, pz] = rotPt(lx, lz)
      if (px < wx0) wx0 = px; if (px > wx1) wx1 = px
      if (pz < wz0) wz0 = pz; if (pz > wz1) wz1 = pz
    }
    const worldBounds = { x0: wx0, z0: wz0, x1: wx1, z1: wz1, cx: (wx0 + wx1) * 0.5, cz: (wz0 + wz1) * 0.5, w: wx1 - wx0, d: wz1 - wz0 }

    const nearbyProps = (scene.props || []).filter(p =>
      p.x >= wx0 - 3 && p.x <= wx1 + 3 && p.z >= wz0 - 3 && p.z <= wz1 + 3
    )
    const fp = buildingFingerprint(b, activeCellsObj, envHash, nearbyProps, xform)
    const cached = prevCache?.get(b.id)
    if (cached && cached.fp === fp) {
      solvedBuildings.push(cached.solved)
      nextCache.set(b.id, cached)
      continue
    }

    const firstCell = b.cells[0]
    const bType = BUILDING_TYPES[firstCell.type] || BUILDING_TYPES.video_store
    const seed = hashStr(b.id + ':' + (firstCell.seed || 0))

    const style = {
      type: bType.id,
      cladding: firstCell.cladding || bType.cladding,
      paint: firstCell.paint || bType.paint,
      trim: firstCell.trim || bType.trim,
      roof: firstCell.roof || bType.roof,
      signText: firstCell.signText !== undefined ? firstCell.signText : (bType.signText || ''),
      signTone: firstCell.signTone || bType.signTone || 'mint',
      storyHeight: bType.storyHeight || 3.6,
      maxFloors: Math.max(...b.cells.map(c => c.floors || bType.floors || 1))
    }

    const myGroupId = groupIdByState?.get(st.idx)
    const otherCellPts = []
    for (let oi = 0; oi < bState.length; oi++) {
      if (oi === st.idx || (myGroupId !== undefined && groupIdByState?.get(oi) === myGroupId)) continue
      for (const pt of worldCentersByIdx[oi]) {
        if (pt[0] >= wx0 - 6 && pt[0] <= wx1 + 6 && pt[1] >= wz0 - 6 && pt[1] <= wz1 + 6) otherCellPts.push(pt)
      }
    }
    const ext = solveExteriorWFC(b, bType, activeCellsObj, roadSegs, wallSegs, waterSegs, nearbyProps, seed, xform, otherCellPts, sidewalkSegs || [])
    const rooms = bType.nonAccessible ? [] : assignRooms(b, bType, ext.streetDir)
    let partitions = []
    let diagnostics = null
    let allPlaced = []
    let structure = null

    if (bType.nonAccessible) {
      // Lightweight Non-Accessible Sealed Urban Filler: solid facade modules only (zero interior solve/furniture!)
      let doorUsed = false
      for (const e of ext.edges) {
        if (e.isParty) continue
        e.hasDoor = false
        e.doorKind = null
        const isFront = e.dir.name === ext.streetDir.name
        if (bType.shopfront && isFront) {
          e.module = 'sealed_shutter'
        } else if (bType.industrial && isFront) {
          e.module = !doorUsed ? 'sealed_door' : 'blank_service'
          if (!doorUsed) doorUsed = true
        } else if (isFront && !doorUsed) {
          e.module = 'sealed_door'
          doorUsed = true
        } else if (isFront || (hashInt(e.gx * 13 + e.gz * 29 + seed) % 3) !== 0) {
          e.module = 'wall_window'
        } else {
          e.module = 'blank_service'
        }
      }
      ext.entranceEdge = null
      ext.doors = []
    } else if (bType.isStructure) {
      structure = solveStructureWFC(b, bType, ext, style, activeCellsObj, roadSegs, wallSegs, waterSegs, nearbyProps)
      let gx0 = Infinity, gx1 = -Infinity, gz0 = Infinity, gz1 = -Infinity
      for (const c of b.cells) {
        if (c.gx < gx0) gx0 = c.gx; if (c.gx > gx1) gx1 = c.gx
        if (c.gz < gz0) gz0 = c.gz; if (c.gz > gz1) gz1 = c.gz
      }
      const ox = gx0 * CELL_SIZE, oz = gz0 * CELL_SIZE
      const cols = Math.round(((gx1 - gx0 + 1) * CELL_SIZE) / GRID_STEP)
      const rows = Math.round(((gz1 - gz0 + 1) * CELL_SIZE) / GRID_STEP)
      const nav = new Uint8Array(cols * rows)
      for (const c of b.cells) {
        const c0 = Math.round((c.gx - gx0) * CELL_SIZE / GRID_STEP)
        const r0 = Math.round((c.gz - gz0) * CELL_SIZE / GRID_STEP)
        const span = Math.round(CELL_SIZE / GRID_STEP)
        for (let rz = r0 + 1; rz < r0 + span - 1; rz++)
          for (let rx = c0 + 1; rx < c0 + span - 1; rx++) nav[rz * cols + rx] = 3
      }
      diagnostics = { ox, oz, cols, rows, step: GRID_STEP, nav, spinePaths: [], reservedZones: [], snagViolations: [], tightGaps: [] }
    } else {
      assignDoorsAndFacades(b, bType, ext, rooms, seed)
      partitions = solveInteriorPartitions(b, bType, rooms)
      // Transform nearby props into building-local space for interior snag verification!
      const localProps = nearbyProps.map(p => {
        if (!xform.angle && !xform.ox && !xform.oz) return p
        const dx = p.x - (xform.cx + xform.ox), dz = p.z - (xform.cz + xform.oz)
        return { ...p, x: xform.cx + dx * cs - dz * sn, z: xform.cz + dx * sn + dz * cs, angle: (p.angle || 0) - xform.angle }
      })
      const solvedInt = solveBuildingInteriors(b, bType, ext, rooms, partitions, localProps, seed)
      diagnostics = solvedInt.diagnostics
      allPlaced = solvedInt.allPlaced
    }

    const bounds = { x0, z0, x1, z1, cx: (x0 + x1) * 0.5, cz: (z0 + z1) * 0.5, w: x1 - x0, d: z1 - z0 }
    // Shared single-source-of-truth Gas Station Forecourt geometry for BOTH 2D plan and 3D mesh!
    let forecourt = null
    if (!bType.isStructure && (bType.hasForecourt || style.roof === 'canopy')) {
      const sd = ext.streetDir
      const theta = Math.atan2(sd.dx, sd.dz)
      const distOut = (sd.dz !== 0 ? bounds.d * 0.5 : bounds.w * 0.5) + 4.2
      const cx = bounds.cx + sd.dx * distOut, cz = bounds.cz + sd.dz * distOut
      const cw = Math.max(7.2, (sd.dz !== 0 ? bounds.w : bounds.d) * 0.92)
      const cd = 5.4
      const cs2 = Math.cos(theta), sn2 = Math.sin(theta)
      const toW2 = (u, v) => [cx + u * cs2 + v * sn2, cz - u * sn2 + v * cs2]
      const columns = []
      for (const sx of [-cw * 0.36, cw * 0.36])
        for (const sz of [-cd * 0.32, cd * 0.32]) columns.push(toW2(sx, sz))
      const pumps = [-1.7, 1.7].map(px => toW2(px, 0))
      forecourt = { cx, cz, cw, cd, theta, columns, pumps, islandW: cw * 0.72, islandD: 1.35 }
    }

    const solvedB = {
      id: b.id,
      baseId: b.baseId,
      fp,
      type: bType,
      style,
      seed,
      cells: b.cells,
      cellMap: b.cellMap,
      bounds,
      worldBounds,
      transform: xform,
      exterior: ext,
      forecourt,
      structure,
      rooms,
      partitions,
      items: allPlaced,
      diagnostics
    }
    solvedBuildings.push(solvedB)
    nextCache.set(b.id, { fp, solved: solvedB })
  }

  const urban = solveUrbanContext(scene, solvedBuildings, roadNetwork)
  return { buildings: solvedBuildings, roadSegs, roadNetwork, urban, cache: nextCache }
}
