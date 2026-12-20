// Urban Context WFC Solver for Dead Current Modular World Studio
// Populates the spaces BETWEEN buildings & along streets so districts feel like dense,
// believable British/European urban sprawl (Customs / Streets of Tarkov feel):
//  1. WFC Outdoor Lots: Car Parks (painted bays + wheel-stops + parked 80s cars + dwarf walls),
//     Industrial Yards (precast fences + yard gates + skips/trucks/crates),
//     Common Plazas (stone walls + iron gates + park benches + trees + retro kiosks),
//     Residential Gardens (timber fences + garden gates + trees/benches/grills).
//  2. Street-Lining Boundary Walls along vacant roadside frontages with occasional old gates!
//  3. Curbside Street-Parked Cars (saloons & vans parallel to kerbs clear of doors & junctions).
//  4. Tactical Road Blocks & Militia Barricades (Jersey-barrier chicanes, sawhorses & amber beacons).
import { CELL_SIZE } from './catalogue.js'
import { sampleStroke, worldToLocal, localToWorld } from './wfc-solver.js'

function hash2(x, z, salt = 0) {
  let h = (Math.round(x * 3) * 374761393 + Math.round(z * 3) * 668265263 + salt * 1442695041) | 0
  h = Math.imul(h ^ (h >>> 13), 1274126177)
  return ((h ^ (h >>> 16)) >>> 0)
}

function pointToSegDist(px, pz, ax, az, bx, bz) {
  const vx = bx - ax, vz = bz - az
  const l2 = vx * vx + vz * vz
  if (l2 < 1e-6) return Math.hypot(px - ax, pz - az)
  const t = Math.max(0, Math.min(1, ((px - ax) * vx + (pz - az) * vz) / l2))
  return Math.hypot(px - (ax + vx * t), pz - (az + vz * t))
}

function pointInPoly(px, pz, pts) {
  let inside = false
  for (let i = 0, j = pts.length - 1; i < pts.length; j = i++) {
    const xi = pts[i][0], zi = pts[i][1], xj = pts[j][0], zj = pts[j][1]
    if (((zi > pz) !== (zj > pz)) && (px < (xj - xi) * (pz - zi) / ((zj - zi) || 1e-9) + xi)) {
      inside = !inside
    }
  }
  return inside
}

function polyArea(pts) {
  let a = 0
  for (let i = 0; i < pts.length; i++) {
    const p = pts[i], q = pts[(i + 1) % pts.length]
    a += p[0] * q[1] - q[0] * p[1]
  }
  return Math.abs(a) * 0.5
}

export function solveUrbanContext(scene, solvedBuildings, roadNetwork) {
  const autoWalls = []     // { ax, az, bx, bz, wallType, kind: 'lot'|'street'|'courtyard' }
  const autoProps = []     // { source, assetId, title, x, y, z, angle, scale, bounds, kind }
  const bayLines = []      // { ax, az, bx, bz } white parking bay markings
  const wheelStops = []    // { cx, cz, angle } concrete parking curb stops
  const roadblocks = []    // { uid, cx, cz, angle, halfW, label }
  const forecourtCrossovers = [] // { cx, cz, angle, width, depth, isIn } dropped-kerb gas station IN/OUT lanes!

  if (!roadNetwork) return { autoWalls, autoProps, bayLines, wheelStops, roadblocks, forecourtCrossovers }

  // Precompute spatial lookup structures
  const userWallSegs = []
  for (const w of scene.walls || []) {
    const pts = sampleStroke(w, 2.0)
    for (let i = 1; i < pts.length; i++) {
      userWallSegs.push({ ax: pts[i - 1][0], az: pts[i - 1][1], bx: pts[i][0], bz: pts[i][1] })
    }
  }

  const allRoadSegs = []
  for (const r of roadNetwork.roads || []) {
    if (r.isPavementBand) continue
    for (let i = 1; i < r.pts.length; i++) {
      allRoadSegs.push({
        ax: r.pts[i - 1][0], az: r.pts[i - 1][1],
        bx: r.pts[i][0], bz: r.pts[i][1],
        halfW: r.halfW, sidewalkW: r.sidewalkW || 0, isTarmac: r.isTarmac
      })
    }
  }

  const waterPolys = (roadNetwork.closedZones || []).filter(z => z.gt.water).map(z => z.pts)
  const waterOpenSegs = []
  for (const o of roadNetwork.otherOpen || []) {
    if (!o.gt.water) continue
    for (let i = 1; i < o.pts.length; i++) {
      waterOpenSegs.push({ ax: o.pts[i - 1][0], az: o.pts[i - 1][1], bx: o.pts[i][0], bz: o.pts[i][1], halfW: o.halfW })
    }
  }

  // World-space door & shutter locations on every solved building
  const buildingDoors = []
  for (const b of solvedBuildings || []) {
    for (const e of b.exterior?.edges || []) {
      if (e.hasDoor || e.module === 'roller_shutter' || e.hasSteps || e.hasStairs) {
        const [wx, wz] = localToWorld(b, e.wx, e.wz)
        buildingDoors.push({ x: wx, z: wz })
      }
    }
  }

  const nearBuilding = (wx, wz, pad = 1.2, forWall = false) => {
    for (const b of solvedBuildings || []) {
      const wb = b.worldBounds || b.bounds
      const extraPad = (forWall && b.forecourt) ? pad + 6.0 : pad + 1.0
      if (wx < wb.x0 - extraPad || wx > wb.x1 + extraPad || wz < wb.z0 - extraPad || wz > wb.z1 + extraPad) continue
      const [lx, lz] = worldToLocal(b, wx, wz)
      for (const c of b.cells) {
        const cx = (c.gx + 0.5) * CELL_SIZE, cz = (c.gz + 0.5) * CELL_SIZE
        if (Math.abs(lx - cx) <= CELL_SIZE * 0.5 + pad && Math.abs(lz - cz) <= CELL_SIZE * 0.5 + pad) return b
      }
      if (b.forecourt) {
        const fc = b.forecourt
        const sd = b.exterior?.streetDir || { dx: 0, dz: 1 }
        // Keep gas station forecourt AND its street-facing entry/exit driveway apron completely free of walls & fences!
        const exX = forWall ? (Math.abs(sd.dx) * 4.2 + 2.4) : 0
        const exZ = forWall ? (Math.abs(sd.dz) * 4.2 + 2.4) : 0
        const shiftX = forWall ? sd.dx * 1.8 : 0
        const shiftZ = forWall ? sd.dz * 1.8 : 0
        if (Math.abs(lx - (fc.cx + shiftX)) <= fc.cw * 0.5 + pad + exX &&
            Math.abs(lz - (fc.cz + shiftZ)) <= fc.cd * 0.5 + pad + exZ) return b
      }
    }
    return null
  }

  const nearRoad = (wx, wz, extra = 0) => {
    for (const seg of allRoadSegs) {
      if (pointToSegDist(wx, wz, seg.ax, seg.az, seg.bx, seg.bz) < seg.halfW + extra) return seg
    }
    return null
  }

  // Strictly checks road carriageway PLUS full sidewalk width!
  const nearRoadWithSidewalk = (wx, wz, extra = 0.2) => {
    for (const seg of allRoadSegs) {
      if (pointToSegDist(wx, wz, seg.ax, seg.az, seg.bx, seg.bz) < seg.halfW + (seg.sidewalkW || 0) + extra) return seg
    }
    return null
  }

  const distToNearestRoad = (wx, wz) => {
    let bestD = Infinity, bestSeg = null
    for (const seg of allRoadSegs) {
      const d = Math.max(0, pointToSegDist(wx, wz, seg.ax, seg.az, seg.bx, seg.bz) - seg.halfW)
      if (d < bestD) { bestD = d; bestSeg = seg }
    }
    return { dist: bestD, seg: bestSeg }
  }

  const nearWater = (wx, wz, pad = 0.5) => {
    for (const poly of waterPolys) {
      if (pointInPoly(wx, wz, poly)) return true
      for (let i = 0; i < poly.length; i++) {
        const a = poly[i], b = poly[(i + 1) % poly.length]
        if (pointToSegDist(wx, wz, a[0], a[1], b[0], b[1]) < pad) return true
      }
    }
    for (const seg of waterOpenSegs) {
      if (pointToSegDist(wx, wz, seg.ax, seg.az, seg.bx, seg.bz) < seg.halfW + pad) return true
    }
    return false
  }

  const nearAnyWall = (wx, wz, pad = 2.0, extraWalls = []) => {
    for (const s of userWallSegs) {
      if (pointToSegDist(wx, wz, s.ax, s.az, s.bx, s.bz) < pad) return true
    }
    for (const s of extraWalls) {
      if (pointToSegDist(wx, wz, s.ax, s.az, s.bx, s.bz) < pad) return true
    }
    return false
  }

  const nearDoor = (wx, wz, pad = 3.2) => {
    for (const d of buildingDoors) if (Math.hypot(wx - d.x, wz - d.z) < pad) return true
    return false
  }

  const nearPlacedProp = (wx, wz, r = 1.6) => {
    for (const p of scene.props || []) {
      const b = p.bounds || [1.2, 1.2, 1.2]
      const pr = Math.max(b[0], b[2]) * 0.5 * (p.scale || 1)
      if (Math.hypot(wx - p.x, wz - p.z) < pr + r) return true
    }
    for (const p of autoProps) {
      const b = p.bounds || [1.2, 1.2, 1.2]
      const pr = Math.max(b[0], b[2]) * 0.5 * (p.scale || 1)
      if (Math.hypot(wx - p.x, wz - p.z) < pr + r) return true
    }
    return false
  }

  // Helper to emit a wall run with an optional centered gate/gap!
  const emitWallWithOptionalGate = (ax, az, bx, bz, wallType, gateType, gateWidth, kind) => {
    const len = Math.hypot(bx - ax, bz - az)
    if (len < 1.4) return
    if (!gateType || len < gateWidth + 1.6) {
      autoWalls.push({ ax, az, bx, bz, wallType, kind })
      return
    }
    const ux = (bx - ax) / len, uz = (bz - az) / len
    const g0 = (len - gateWidth) * 0.5, g1 = g0 + gateWidth
    if (g0 >= 0.8) autoWalls.push({ ax, az, bx: ax + ux * g0, bz: az + uz * g0, wallType, kind })
    if (gateType !== 'open') {
      autoWalls.push({
        ax: ax + ux * g0, az: az + uz * g0,
        bx: ax + ux * g1, bz: az + uz * g1,
        wallType: gateType, kind
      })
    }
    if (len - g1 >= 0.8) autoWalls.push({ ax: ax + ux * g1, az: az + uz * g1, bx, bz, wallType, kind })
  }

  // =========================================================================
  // 1. TACTICAL ROAD BLOCKS & MILITIA BARRICADES (Snap cleanly across roads!)
  // =========================================================================
  const rbMarkers = [
    ...(scene.markers || []).filter(m => m.kind === 'roadblock'),
    ...(scene.roadblocks || [])
  ]
  for (const rb of rbMarkers) {
    let bestD = Infinity, bestSeg = null, bestPt = [rb.x, rb.z]
    for (const seg of allRoadSegs) {
      const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
      const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((rb.x - seg.ax) * vx + (rb.z - seg.az) * vz) / l2)) : 0
      const qx = seg.ax + vx * t, qz = seg.az + vz * t
      const d = Math.hypot(rb.x - qx, rb.z - qz)
      if (d < bestD) { bestD = d; bestSeg = seg; bestPt = [qx, qz] }
    }
    let cx = rb.x, cz = rb.z, angle = rb.angle || 0, halfW = 4.2
    if (bestSeg && bestD < 12) {
      cx = bestPt[0]; cz = bestPt[1]
      angle = Math.atan2(bestSeg.bx - bestSeg.ax, bestSeg.bz - bestSeg.az)
      halfW = bestSeg.halfW
    }
    roadblocks.push({ uid: rb.uid || ('rb_' + roadblocks.length), cx, cz, angle, halfW, label: rb.label || 'Roadblock' })
  }

  // =========================================================================
  // 1B. GAS STATION FORECOURT ENTRY (IN) & EXIT (OUT) CROSSOVER ROADS + DROPPED KERBS!
  // Cuts twin 4.6m tarmac ramps cleanly through raised sidewalks directly into every forecourt!
  // =========================================================================
  const forecourtWorldCenters = []
  const pointInCrossoverOBB = (co, wx, wz, padX = 0.75, padZ = 1.6) => {
    const dx = wx - co.cx, dz = wz - co.cz
    const c = Math.cos(co.angle), s = Math.sin(co.angle)
    const lx = dx * c - dz * s
    const lz = dx * s + dz * c
    return Math.abs(lx) < co.width * 0.5 + padX && Math.abs(lz) < co.depth * 0.5 + padZ
  }
  const nearForecourtCrossover = (wx, wz, padX = 0.85, padZ = 2.0) =>
    forecourtCrossovers.some(co => pointInCrossoverOBB(co, wx, wz, padX, padZ))

  const clipKerbsForCrossover = (co) => {
    for (const kr of roadNetwork.kerbRuns || []) {
      for (let i = 0; i + 1 < kr.inner.length; i++) {
        if (!kr.flags[i]) continue
        const mx = (kr.inner[i][0] + kr.inner[i + 1][0] + kr.outer[i][0] + kr.outer[i + 1][0]) * 0.25
        const mz = (kr.inner[i][1] + kr.inner[i + 1][1] + kr.outer[i][1] + kr.outer[i + 1][1]) * 0.25
        if (pointInCrossoverOBB(co, mx, mz, 0.55, 1.1) ||
            pointInCrossoverOBB(co, kr.inner[i][0], kr.inner[i][1], 0.35, 0.8) ||
            pointInCrossoverOBB(co, kr.inner[i + 1][0], kr.inner[i + 1][1], 0.35, 0.8)) {
          kr.flags[i] = false
        }
      }
    }
  }
  for (const b of solvedBuildings || []) {
    if (!b.forecourt) continue
    const fc = b.forecourt
    const [fcx, fcz] = localToWorld(b, fc.cx, fc.cz)
    forecourtWorldCenters.push([fcx, fcz])

    // Find closest fronting road segment AND optional perpendicular corner cross-street!
    let bestSeg = null, bestD = Infinity, bestProj = null
    for (const seg of allRoadSegs) {
      if (!seg.isTarmac) continue
      const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
      const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((fcx - seg.ax) * vx + (fcz - seg.az) * vz) / l2)) : 0
      const qx = seg.ax + vx * t, qz = seg.az + vz * t
      const d = Math.hypot(fcx - qx, fcz - qz) - seg.halfW
      if (d < bestD) { bestD = d; bestSeg = seg; bestProj = [qx, qz] }
    }
    if (bestSeg && bestD < 14.0) {
      let tx = bestSeg.bx - bestSeg.ax, tz = bestSeg.bz - bestSeg.az
      const tl = Math.hypot(tx, tz) || 1; tx /= tl; tz /= tl
      let nx = fcx - bestProj[0], nz = fcz - bestProj[1]
      const nl = Math.hypot(nx, nz) || 1; nx /= nl; nz /= nl
      // Twin IN / OUT splayed crossover lanes flanking the pump island!
      const sw = bestSeg.sidewalkW || 2.2
      const crossDepth = sw + Math.max(1.8, bestD - sw + 1.4)
      for (const [uOff, isIn] of [[-4.0, true], [4.0, false]]) {
        const rx = bestProj[0] + tx * uOff + nx * (bestSeg.halfW + crossDepth * 0.5 - 0.15)
        const rz = bestProj[1] + tz * uOff + nz * (bestSeg.halfW + crossDepth * 0.5 - 0.15)
        const co = {
          cx: rx, cz: rz,
          angle: Math.atan2(nx, nz),
          width: 4.5, depth: crossDepth, isIn
        }
        forecourtCrossovers.push(co)
        clipKerbsForCrossover(co)
      }
      // Check for an adjacent perpendicular corner exit street (e.g. Star Lane south of Waterworks Gas!)
      let bestCross = null, bestCrossD = Infinity, bestCrossProj = null
      for (const seg of allRoadSegs) {
        if (!seg.isTarmac) continue
        let sx = seg.bx - seg.ax, sz = seg.bz - seg.az
        const sl = Math.hypot(sx, sz) || 1; sx /= sl; sz /= sl
        if (Math.abs(sx * tx + sz * tz) > 0.45) continue // must be roughly perpendicular!
        const vx = seg.bx - seg.ax, vz = seg.bz - seg.az, l2 = vx * vx + vz * vz
        const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((fcx - seg.ax) * vx + (fcz - seg.az) * vz) / l2)) : 0
        const qx = seg.ax + vx * t, qz = seg.az + vz * t
        const d = Math.hypot(fcx - qx, fcz - qz) - seg.halfW
        if (d < bestCrossD && d < 16.5) { bestCrossD = d; bestCross = seg; bestCrossProj = [qx, qz] }
      }
      if (bestCross && bestCrossProj) {
        let cnx = fcx - bestCrossProj[0], cnz = fcz - bestCrossProj[1]
        const cnl = Math.hypot(cnx, cnz) || 1; cnx /= cnl; cnz /= cnl
        const sw2 = bestCross.sidewalkW || 2.2
        const depth2 = sw2 + Math.min(5.5, Math.max(1.8, bestCrossD - sw2 + 1.2))
        const rx = bestCrossProj[0] + cnx * (bestCross.halfW + depth2 * 0.5 - 0.15)
        const rz = bestCrossProj[1] + cnz * (bestCross.halfW + depth2 * 0.5 - 0.15)
        const co2 = {
          cx: rx, cz: rz,
          angle: Math.atan2(cnx, cnz),
          width: 4.8, depth: depth2, isIn: false
        }
        forecourtCrossovers.push(co2)
        clipKerbsForCrossover(co2)
      }
    }
  }

  // =========================================================================
  // 2. WFC OUTDOOR LOTS: CARPARKS, SERVICE YARDS, COMMON PLAZAS & GARDENS
  // =========================================================================
  const lotZones = (roadNetwork.closedZones || []).filter(z => z.gt.lotKind && z.pts.length >= 3 && !z.stroke.noAutoWfc)
  const lotGateCenters = []
  for (const lz of lotZones) {
    const pts = lz.pts
    const kind = lz.gt.lotKind // 'carpark' | 'yard' | 'plaza' | 'garden'
    const area = polyArea(pts)
    if (area < 24) continue

    // Compute bounding box & centroid
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    let cx = 0, cz = 0
    for (const p of pts) {
      cx += p[0]; cz += p[1]
      if (p[0] < x0) x0 = p[0]; if (p[0] > x1) x1 = p[0]
      if (p[1] < z0) z0 = p[1]; if (p[1] > z1) z1 = p[1]
    }
    cx /= pts.length; cz /= pts.length
    const seed = hash2(cx, cz, 7)

    // 2A. Automatic Perimeter Boundary Walls & Road-Facing Gate / Entry Apron!
    // Grounded in Ipswich aerials & UK NMDC 1m/2m rule:
    //  - Carparks: low brick dwarf walls OR steel knee-rails (never 2.3m prison walls!)
    //  - Industrial yards: steel palisade / precast concrete + rolling security gate
    //  - Plazas: field stone / brick piers + iron railings + wrought-iron gate
    //  - Residential gardens: 2m timber closeboard privacy fence + timber garden gate
    const lotWallType = kind === 'carpark' ? (seed % 3 === 0 ? 'knee_rail' : 'short_wall')
      : kind === 'yard' ? (seed % 3 === 0 ? 'palisade_fence' : seed % 3 === 1 ? 'precast_wall' : 'corrugated_fence')
      : kind === 'plaza' ? (seed % 2 === 0 ? 'brick_pier_railings' : 'stone_wall')
      : 'timber_fence'
    const lotGateType = kind === 'carpark' ? 'open'
      : kind === 'yard' ? 'yard_gate'
      : kind === 'plaza' ? 'iron_gate'
      : 'garden_gate'
    const lotGateW = kind === 'carpark' ? 5.6 : kind === 'yard' ? 5.0 : kind === 'plaza' ? 3.2 : 2.1

    // Collect valid perimeter runs along polygon edges (skipping edges touching buildings, roads, or user walls!)
    const candidateRuns = []
    for (let i = 0; i < pts.length; i++) {
      const a = pts[i], b = pts[(i + 1) % pts.length]
      const segLen = Math.hypot(b[0] - a[0], b[1] - a[1])
      if (segLen < 2.2) continue
      const steps = Math.max(4, Math.round(segLen / 1.1))
      let runStart = null
      const flushRun = (endT) => {
        if (runStart === null) return
        const ra = [a[0] + (b[0] - a[0]) * runStart, a[1] + (b[1] - a[1]) * runStart]
        const rb = [a[0] + (b[0] - a[0]) * endT, a[1] + (b[1] - a[1]) * endT]
        const rl = Math.hypot(rb[0] - ra[0], rb[1] - ra[1])
        if (rl >= 2.0) {
          const rmx = (ra[0] + rb[0]) * 0.5, rmz = (ra[1] + rb[1]) * 0.5
          const { dist: rd } = distToNearestRoad(rmx, rmz)
          candidateRuns.push({ ax: ra[0], az: ra[1], bx: rb[0], bz: rb[1], len: rl, roadDist: rd })
        }
        runStart = null
      }
      for (let k = 0; k < steps; k++) {
        const t0 = k / steps, t1 = (k + 1) / steps, tm = (t0 + t1) * 0.5
        const p0x = a[0] + (b[0] - a[0]) * t0, p0z = a[1] + (b[1] - a[1]) * t0
        const p1x = a[0] + (b[0] - a[0]) * t1, p1z = a[1] + (b[1] - a[1]) * t1
        const mx = a[0] + (b[0] - a[0]) * tm, mz = a[1] + (b[1] - a[1]) * tm
        const blocked = nearBuilding(mx, mz, 0.55, true) ||
                        nearRoadWithSidewalk(mx, mz, 0.18) ||
                        nearRoadWithSidewalk(p0x, p0z, 0.12) ||
                        nearRoadWithSidewalk(p1x, p1z, 0.12) ||
                        nearForecourtCrossover(mx, mz, 0.95, 2.4) ||
                        nearWater(mx, mz, 0.4) ||
                        nearAnyWall(mx, mz, 1.35, autoWalls)
        if (!blocked) {
          if (runStart === null) runStart = t0
        } else {
          flushRun(t0)
        }
      }
      flushRun(1.0)
    }

    // Pick closest road-facing run (>= gateW + 1.5m) for the lot's main Gate / Entrance!
    let gateRunIdx = -1, bestRd = Infinity
    for (let i = 0; i < candidateRuns.length; i++) {
      const cr = candidateRuns[i]
      if (cr.len >= lotGateW + 1.2 && cr.roadDist < bestRd) {
        bestRd = cr.roadDist; gateRunIdx = i
      }
    }
    let gateCenter = null
    for (let i = 0; i < candidateRuns.length; i++) {
      const cr = candidateRuns[i]
      if (i === gateRunIdx) {
        gateCenter = [(cr.ax + cr.bx) * 0.5, (cr.az + cr.bz) * 0.5]
        lotGateCenters.push(gateCenter)
        emitWallWithOptionalGate(cr.ax, cr.az, cr.bx, cr.bz, lotWallType, lotGateType, lotGateW, 'lot')
      } else {
        autoWalls.push({ ax: cr.ax, az: cr.az, bx: cr.bx, bz: cr.bz, wallType: lotWallType, kind: 'lot' })
      }
    }

    // Helper: check if interior lot point is safe for placing a prop/vehicle
    const lotSpotClear = (wx, wz, r = 1.6) => {
      if (!pointInPoly(wx, wz, pts)) return false
      if (nearBuilding(wx, wz, r + 0.6)) return false
      if (nearRoadWithSidewalk(wx, wz, r + 0.25)) return false
      if (nearWater(wx, wz, r + 0.5)) return false
      if (nearAnyWall(wx, wz, r + 0.35, autoWalls)) return false
      if (nearDoor(wx, wz, r + 2.2)) return false
      if (gateCenter && Math.hypot(wx - gateCenter[0], wz - gateCenter[1]) < 4.5) return false
      if (nearPlacedProp(wx, wz, r)) return false
      return true
    }

    // 2B. Lot-Specific WFC Interior Population!
    if (kind === 'carpark') {
      // Arbitrary Non-Rectangular Polygon WFC Car Park Packer!
      // Supports triangles, trapezoids, pentagons, L-shapes & curved-street wedges by packing
      // bays flush perpendicular to EVERY valid perimeter edge (+ interior island rows where wide enough!)
      // with exact OBB SAT collision checks so bays never overlap at acute corners or block drive aisles!
      let poly = pts.map(p => [p[0], p[1]])
      if (poly.length > 2 && Math.hypot(poly[0][0] - poly[poly.length - 1][0], poly[0][1] - poly[poly.length - 1][1]) < 1e-3) {
        poly.pop()
      }
      // Ensure CCW winding (signedArea > 0) so inward normal of every edge a->b is (-uz, +ux)!
      let sArea = 0
      for (let i = 0; i < poly.length; i++) {
        const a = poly[i], b = poly[(i + 1) % poly.length]
        sArea += a[0] * b[1] - b[0] * a[1]
      }
      if (sArea < 0) poly.reverse()

      // Exact 2D Separating Axis Theorem overlap check between two convex quads (with small margin)
      const quadsOverlap = (qA, qB, pad = 0.25) => {
        for (const quad of [qA, qB]) {
          for (let i = 0; i < 4; i++) {
            const p0 = quad[i], p1 = quad[(i + 1) % 4]
            let ax = -(p1[1] - p0[1]), az = p1[0] - p0[0]
            const al = Math.hypot(ax, az) || 1; ax /= al; az /= al
            let minA = Infinity, maxA = -Infinity, minB = Infinity, maxB = -Infinity
            for (const p of qA) { const v = p[0] * ax + p[1] * az; if (v < minA) minA = v; if (v > maxA) maxA = v }
            for (const p of qB) { const v = p[0] * ax + p[1] * az; if (v < minB) minB = v; if (v > maxB) maxB = v }
            if (maxA + pad <= minB || maxB + pad <= minA) return false
          }
        }
        return true
      }

      const bayW = 2.68, bayD = 4.85, AISLE_W = 6.0 // UK BS 8300 / IStructE standard 6.0m two-way driving road between rows!
      const placedBays = [] // { stallQuad, aisleQuad, bx, bz }

      const tryPlaceBay = (bx, bz, tx, tz, inx, inz, tagIdx) => {
        const hw = bayW * 0.46, hd = bayD * 0.48
        const stallQuad = [
          [bx - tx * hw - inx * hd, bz - tz * hw - inz * hd],
          [bx + tx * hw - inx * hd, bz + tz * hw - inz * hd],
          [bx + tx * hw + inx * hd, bz + tz * hw + inz * hd],
          [bx - tx * hw + inx * hd, bz - tz * hw + inz * hd]
        ]
        // Full 6.0m road-width driving aisle directly in front of this bay!
        const aNear = bayD * 0.5 + 0.15
        const aFar  = bayD * 0.5 + AISLE_W - 0.15
        const ahw = bayW * 0.42
        const aisleQuad = [
          [bx - tx * ahw + inx * aNear, bz - tz * ahw + inz * aNear],
          [bx + tx * ahw + inx * aNear, bz + tz * ahw + inz * aNear],
          [bx + tx * ahw + inx * aFar,  bz + tz * ahw + inz * aFar],
          [bx - tx * ahw + inx * aFar,  bz - tz * ahw + inz * aFar]
        ]

        // 1. Stall center & all 4 stall corners must lie strictly inside polygon & clear of obstacles
        if (!pointInPoly(bx, bz, poly)) return false
        for (const [qx, qz] of stallQuad) {
          if (!pointInPoly(qx, qz, poly)) return false
          if (nearBuilding(qx, qz, 0.75) || nearRoadWithSidewalk(qx, qz, 0.25) || nearWater(qx, qz, 0.5)) return false
        }
        if (gateCenter && Math.hypot(bx - gateCenter[0], bz - gateCenter[1]) < 4.8) return false

        // 2. Driving aisle in front of bay (mid + far edge of 6.0m road) must stay open inside the car park!
        for (const dCheck of [bayD * 0.5 + 2.8, bayD * 0.5 + AISLE_W - 0.5]) {
          const ax = bx + inx * dCheck, az = bz + inz * dCheck
          if (!pointInPoly(ax, az, poly) || nearBuilding(ax, az, 0.65) || nearWater(ax, az, 0.4)) return false
        }

        // 3. Exact Two-Quad SAT non-collision:
        //    - New stall must NEVER overlap an existing stall OR an existing bay's 6.0m driving road!
        //    - New bay's 6.0m driving road must NEVER collide with an existing stall!
        //    (Opposing parallel rows cleanly SHARE the same 6.0m road space between them!)
        for (const pb of placedBays) {
          if (quadsOverlap(stallQuad, pb.stallQuad, 0.04)) return false
          if (quadsOverlap(stallQuad, pb.aisleQuad, 0.08)) return false
          if (quadsOverlap(aisleQuad, pb.stallQuad, 0.08)) return false
        }

        placedBays.push({ stallQuad, aisleQuad, bx, bz })

        // Emit crisp white painted stall lines on left & right sides of bay
        for (const side of [-0.5, 0.5]) {
          const lx = bx + tx * (side * bayW), lz = bz + tz * (side * bayW)
          bayLines.push({
            ax: lx - inx * (bayD * 0.48), az: lz - inz * (bayD * 0.48),
            bx: lx + inx * (bayD * 0.48), bz: lz + inz * (bayD * 0.48)
          })
        }
        // Concrete wheel-stop curb tucked near the rear of the bay
        const bayYaw = Math.atan2(inx, inz)
        wheelStops.push({
          cx: bx - inx * (bayD * 0.35),
          cz: bz - inz * (bayD * 0.35),
          angle: bayYaw
        })

        // Populate ~52% of bays with real 80s Saloons & Vans aligned cleanly with this edge!
        const h = hash2(bx, bz, 19 + tagIdx * 11)
        if ((h % 100) < 52 && !nearPlacedProp(bx, bz, 1.85)) {
          const isVan = (h % 5) === 0
          const jitter = ((h % 11) - 5) * 0.012
          const flip = (h & 8) ? Math.PI : 0
          autoProps.push({
            source: 'prop',
            assetId: isVan ? 'van' : 'saloon',
            title: isVan ? 'Parked Van' : 'Parked Saloon',
            x: +bx.toFixed(2), y: 0, z: +bz.toFixed(2),
            angle: +(bayYaw + flip + jitter).toFixed(3),
            scale: 1,
            bounds: isVan ? [2.15, 2.36, 4.9] : [2.0, 1.5, 4.6],
            kind: 'carpark_car'
          })
        }
        return true
      }

      // Pass 1: Choose primary longest edge first, then prioritize opposing parallel edges
      // so spaces follow one clean unified road axis and NEVER collide on oblique/adjacent walls!
      const edges = []
      for (let i = 0; i < poly.length; i++) {
        const a = poly[i], b = poly[(i + 1) % poly.length]
        const len = Math.hypot(b[0] - a[0], b[1] - a[1])
        if (len >= 4.2) edges.push({ a, b, len, idx: i })
      }
      edges.sort((e1, e2) => e2.len - e1.len)
      if (edges.length > 1) {
        const p0 = edges[0]
        const pux = (p0.b[0] - p0.a[0]) / p0.len, puz = (p0.b[1] - p0.a[1]) / p0.len
        const rest = edges.slice(1).sort((e1, e2) => {
          const d1 = Math.abs(((e1.b[0] - e1.a[0]) / e1.len) * pux + ((e1.b[1] - e1.a[1]) / e1.len) * puz)
          const d2 = Math.abs(((e2.b[0] - e2.a[0]) / e2.len) * pux + ((e2.b[1] - e2.a[1]) / e2.len) * puz)
          const par1 = d1 > 0.72 ? 1 : 0, par2 = d2 > 0.72 ? 1 : 0
          if (par1 !== par2) return par2 - par1
          return e2.len - e1.len
        })
        edges.splice(1, rest.length, ...rest)
      }

      const edgeInset = 0.65 + bayD * 0.5
      let bayTag = 0
      for (const e of edges) {
        const tx = (e.b[0] - e.a[0]) / e.len, tz = (e.b[1] - e.a[1]) / e.len
        const inx = -tz, inz = tx // inward normal for CCW polygon!
        const nSlots = Math.floor((e.len - 2.2) / bayW)
        const startU = (e.len - nSlots * bayW) * 0.5
        for (let si = 0; si < nSlots; si++) {
          const u = startU + (si + 0.5) * bayW
          const bx = e.a[0] + tx * u + inx * edgeInset
          const bz = e.a[1] + tz * u + inz * edgeInset
          tryPlaceBay(bx, bz, tx, tz, inx, inz, bayTag++)
        }
      }

      // Pass 2: Interior Double-Sided Island Row ONLY when cross-span >= 31.4m
      // (strict UK BS 8300: 4.85m Row + 6.0m Road + 9.7m Island + 6.0m Road + 4.85m Row!)
      if (edges.length) {
        const prim = edges[0]
        const ux = (prim.b[0] - prim.a[0]) / prim.len, uz = (prim.b[1] - prim.a[1]) / prim.len
        const vx = -uz, vz = ux
        let uMin = Infinity, uMax = -Infinity, vMin = Infinity, vMax = -Infinity
        for (const p of poly) {
          const du = (p[0] - cx) * ux + (p[1] - cz) * uz
          const dv = (p[0] - cx) * vx + (p[1] - cz) * vz
          if (du < uMin) uMin = du; if (du > uMax) uMax = du
          if (dv < vMin) vMin = dv; if (dv > vMax) vMax = dv
        }
        if (vMax - vMin >= 31.4) {
          const midV = (vMin + vMax) * 0.5
          for (const dir of [-1, 1]) {
            const rv = midV + dir * (bayD * 0.5 + 0.30)
            const nSlots = Math.floor((uMax - uMin - 12.0) / bayW)
            for (let si = 0; si < nSlots; si++) {
              const u = uMin + 6.0 + (si + 0.5) * bayW
              const bx = cx + ux * u + vx * rv
              const bz = cz + uz * u + vz * rv
              tryPlaceBay(bx, bz, ux, uz, vx * dir, vz * dir, bayTag++)
            }
          }
        }
      }

      // Pass 3: Tuck corner swan-lamps AND landscaped tree planter beds into clear acute corners
      // (matches real Ipswich carparks: Eagle St, Old Crown Court & New Cardinal St!)
      let lampsPlaced = 0, treesPlaced = 0
      for (let i = 0; i < poly.length; i++) {
        const prev = poly[(i - 1 + poly.length) % poly.length], cur = poly[i], nxt = poly[(i + 1) % poly.length]
        let v1x = prev[0] - cur[0], v1z = prev[1] - cur[1]
        let v2x = nxt[0] - cur[0], v2z = nxt[1] - cur[1]
        const l1 = Math.hypot(v1x, v1z) || 1, l2 = Math.hypot(v2x, v2z) || 1
        let bx = v1x / l1 + v2x / l2, bz = v1z / l1 + v2z / l2
        const bl = Math.hypot(bx, bz) || 1; bx /= bl; bz /= bl
        const lx = cur[0] + bx * 2.2, lz = cur[1] + bz * 2.2
        if (!lotSpotClear(lx, lz, 1.0) || placedBays.some(pb => Math.hypot(lx - pb.bx, lz - pb.bz) < 2.8)) continue
        if (treesPlaced < 2 && ((seed + i) % 2 === 0) && lotSpotClear(lx, lz, 1.8) && !placedBays.some(pb => Math.hypot(lx - pb.bx, lz - pb.bz) < 3.6)) {
          autoProps.push({ source: 'street', assetId: (i % 2 === 0 ? 'ash' : 'wind-pine'), title: 'Car Park Shade Tree', x: +lx.toFixed(2), y: 0, z: +lz.toFixed(2), angle: ((seed + i) % 6), scale: 0.78, bounds: [3.8, 6.8, 3.8], kind: 'lot_tree' })
          treesPlaced++
        } else if (lampsPlaced < 2) {
          autoProps.push({ source: 'street', assetId: 'swan-lamp', title: 'Car Park Lamp', x: +lx.toFixed(2), y: 0, z: +lz.toFixed(2), angle: Math.atan2(bx, bz), scale: 1, bounds: [1.5, 6.0, 1.5], kind: 'lot_lamp' })
          lampsPlaced++
        }
      }
    } else if (kind === 'plaza') {
      // Common Area / Town Square: park benches around central open space + trees + retro street furniture!
      const offsets = [[-3.4, -2.2, 0.3], [3.4, -2.2, -0.3], [-3.4, 2.8, Math.PI - 0.3], [3.4, 2.8, Math.PI + 0.3]]
      for (const [ox, oz, ang] of offsets) {
        if (lotSpotClear(cx + ox, cz + oz, 1.5)) {
          autoProps.push({ source: 'street', assetId: 'park-seat', title: 'Park Bench', x: cx + ox, y: 0, z: cz + oz, angle: ang, scale: 1, bounds: [2.0, 1.0, 0.7], kind: 'plaza' })
        }
      }
      for (const [tx, tz] of [[x0 + 3.2, z0 + 3.2], [x1 - 3.2, z1 - 3.2]]) {
        if (lotSpotClear(tx, tz, 2.4)) {
          const tree = (hash2(tx, tz, 3) % 2 === 0) ? 'ash' : 'wind-pine'
          autoProps.push({ source: 'street', assetId: tree, title: 'Square Tree', x: tx, y: 0, z: tz, angle: (seed % 6), scale: 0.9, bounds: [4.2, 7.2, 4.2], kind: 'plaza' })
        }
      }
      if (lotSpotClear(cx, z0 + 2.4, 1.4)) {
        autoProps.push({ source: 'review', assetId: (seed % 2 ? 'curb-newspaper-boxes' : 'retro-payphone-kiosk'), title: 'Square Kiosk', x: cx, y: 0, z: z0 + 2.4, angle: 0, scale: 1, bounds: [1.5, 2.4, 1.2], kind: 'plaza' })
      }
    } else if (kind === 'yard') {
      // Industrial / Service Yard: skip, pallets/crates, barrels, parked work truck!
      const spots = [
        { x: x0 + 3.2, z: z0 + 3.2, source: 'street', assetId: 'skip', title: 'Yard Skip', bounds: [3.6, 1.6, 2.0], ang: 0.15 },
        { x: x1 - 3.4, z: z0 + 3.6, source: 'prop', assetId: 'pallet', title: 'Pallet Stack', bounds: [1.4, 0.9, 1.4], ang: 0.4 },
        { x: x0 + 3.4, z: z1 - 3.2, source: 'prop', assetId: 'drum', title: 'Oil Drums', bounds: [1.2, 1.1, 1.2], ang: 0.8 },
        { x: x1 - 3.8, z: z1 - 3.6, source: 'prop', assetId: area > 260 ? 'truck' : 'van', title: 'Yard Vehicle', bounds: [2.4, 2.7, 5.4], ang: 1.57 }
      ]
      for (const sp of spots) {
        if (lotSpotClear(sp.x, sp.z, Math.max(sp.bounds[0], sp.bounds[2]) * 0.52)) {
          autoProps.push({ source: sp.source, assetId: sp.assetId, title: sp.title, x: sp.x, y: 0, z: sp.z, angle: sp.ang, scale: 1, bounds: sp.bounds, kind: 'yard' })
        }
      }
    } else if (kind === 'garden') {
      // Residential Garden: shade tree + potting bench or BBQ grill in clear pockets
      if (lotSpotClear(x0 + 3.2, z1 - 3.2, 2.2)) {
        autoProps.push({ source: 'street', assetId: 'ash', title: 'Garden Ash', x: x0 + 3.2, y: 0, z: z1 - 3.2, angle: 0.5, scale: 0.78, bounds: [3.8, 6.5, 3.8], kind: 'garden' })
      }
      if (lotSpotClear(x1 - 2.6, z0 + 2.8, 1.3)) {
        const gardenProp = (seed % 2 === 0) ? 'garden-potting-bench' : 'backyard-barbecue'
        autoProps.push({ source: 'review', assetId: gardenProp, title: 'Garden Fixture', x: x1 - 2.6, y: 0, z: z0 + 2.8, angle: 0, scale: 1, bounds: [1.45, 1.65, 0.7], kind: 'garden' })
      }
    }
  }

  // =========================================================================
  // 3. CONTEXT-AWARE STREET-LINING BOUNDARY WALLS, HEDGES, RAILINGS & COACH ARCHES!
  // Grounded in UK National Model Design Code (1m highway rule) & 14 Ipswich aerial references:
  //  - Residential streets -> clipped privet hedges, Victorian brick piers + railings, dwarf walls
  //  - Industrial/depot edges -> steel palisade fences, tall hawthorn hedgerows, precast concrete
  //  - Historic commercial centres -> brick/retaining walls, brick piers + railings & coach-arch courtyard gates
  // =========================================================================
  const classifyStreetFrontage = (wx, wz) => {
    let indScore = 0, resScore = 0, comScore = 0
    for (const b of solvedBuildings || []) {
      const wb = b.worldBounds || b.bounds
      const d = Math.hypot(wx - wb.cx, wz - wb.cz)
      if (d > 28) continue
      const wt = 1 / (d + 4)
      if (b.type.industrial) indScore += wt
      else if (b.type.isResidential) resScore += wt
      else comScore += wt
    }
    if (indScore > resScore && indScore > comScore) return 'industrial'
    if (resScore > comScore) return 'residential'
    return 'commercial'
  }
  const frontagePools = {
    residential: {
      walls: ['privet_hedge', 'brick_pier_railings', 'short_wall', 'privet_hedge', 'stone_wall'],
      gates: ['garden_gate', 'iron_gate']
    },
    industrial: {
      walls: ['palisade_fence', 'tall_hedgerow', 'precast_wall', 'mesh_fence', 'broken_wall'],
      gates: ['yard_gate', 'iron_gate']
    },
    commercial: {
      walls: ['brick_pier_railings', 'retaining_wall', 'brick_wall', 'short_wall', 'stone_wall', 'broken_wall'],
      gates: ['brick_arch_entry', 'iron_gate', 'garden_gate']
    }
  }
  const allLotPolys = lotZones.map(z => z.pts)
  const nearAnyLot = (wx, wz, pad = 1.85) => allLotPolys.some(poly => {
    if (pointInPoly(wx, wz, poly)) return true
    for (let i = 0; i < poly.length; i++) {
      const a = poly[i], b = poly[(i + 1) % poly.length]
      if (pointToSegDist(wx, wz, a[0], a[1], b[0], b[1]) < pad) return true
    }
    return false
  })
  const nearLotGate = (wx, wz, pad = 4.8) => lotGateCenters.some(g => Math.hypot(wx - g[0], wz - g[1]) < pad)

  // Simplify dense road kerb polylines into clean architectural masonry spans (RDP tolerance 0.28m)
  const simplifyRun = (pts, tol = 0.28) => {
    if (pts.length <= 2) return pts
    const a = pts[0], b = pts[pts.length - 1]
    let maxD = 0, idx = 0
    for (let i = 1; i < pts.length - 1; i++) {
      const d = pointToSegDist(pts[i][0], pts[i][1], a[0], a[1], b[0], b[1])
      if (d > maxD) { maxD = d; idx = i }
    }
    if (maxD > tol) {
      const left = simplifyRun(pts.slice(0, idx + 1), tol)
      const right = simplifyRun(pts.slice(idx), tol)
      return left.slice(0, -1).concat(right)
    }
    return [a, b]
  }

  for (const kr of roadNetwork.kerbRuns || []) {
    if (!kr.isTarmac) continue // line primary streets & avenues cleanly
    const outer = kr.outer
    const inner = kr.inner
    // Offset outer sidewalk points 0.35m further behind the pavement so wall thickness NEVER steps onto the sidewalk!
    const wallPts = outer.map((op, i) => {
      const ip = inner[i] || op
      let ox = op[0] - ip[0], oz = op[1] - ip[1]
      const ol = Math.hypot(ox, oz) || 1
      return [op[0] + (ox / ol) * 0.38, op[1] + (oz / ol) * 0.38]
    })
    const inAnyApron = (wx, wz) => {
      for (const jc of roadNetwork.junctions || []) {
        if (jc.apronPts?.length >= 3 && pointInPoly(wx, wz, jc.apronPts)) return true
      }
      return false
    }
    let run = []
    const flushStreetRun = () => {
      if (run.length >= 2) {
        const clean = simplifyRun(run, 0.28)
        let runLen = 0
        for (let k = 1; k < clean.length; k++) runLen += Math.hypot(clean[k][0] - clean[k - 1][0], clean[k][1] - clean[k - 1][1])
        if (runLen >= 4.2) {
          const mid = clean[Math.floor(clean.length / 2)]
          const h = hash2(mid[0], mid[1], 41)
          const ctx = classifyStreetFrontage(mid[0], mid[1])
          const pool = frontagePools[ctx] || frontagePools.commercial
          const wallType = pool.walls[h % pool.walls.length]
          const gateType = pool.gates[(h >>> 3) % pool.gates.length]
          const gateW = gateType === 'brick_arch_entry' ? 3.4 : gateType === 'yard_gate' ? 3.2 : 2.1
          // Insert an old weathered gate along longer roadside runs (~every 11m+ stretch!)
          let acc = 0
          const gateTarget = runLen >= 10.5 ? (runLen * (0.36 + ((h % 28) / 100))) : -1
          let gatePlaced = false
          for (let k = 0; k + 1 < clean.length; k++) {
            const a = clean[k], b = clean[k + 1]
            const sl = Math.hypot(b[0] - a[0], b[1] - a[1])
            if (sl < 0.8) continue
            if (!gatePlaced && gateTarget > 0 && acc + sl >= gateTarget && sl >= gateW + 1.4) {
              emitWallWithOptionalGate(a[0], a[1], b[0], b[1], wallType, gateType, gateW, 'street')
              gatePlaced = true
            } else {
              autoWalls.push({ ax: a[0], az: a[1], bx: b[0], bz: b[1], wallType, kind: 'street' })
            }
            acc += sl
          }
        }
      }
      run = []
    }

    for (let i = 0; i + 1 < wallPts.length; i++) {
      if (!kr.flags[i]) { flushStreetRun(); continue }
      const a = wallPts[i], b = wallPts[i + 1]
      const mx = (a[0] + b[0]) * 0.5, mz = (a[1] + b[1]) * 0.5
      const inB = nearBuilding(mx, mz, 1.15, true)
      const inW = nearAnyWall(mx, mz, 2.2, autoWalls)
      const inWater = nearWater(mx, mz, 2.6)
      const inRd = nearRoadWithSidewalk(mx, mz, 0.08)
      const inAp = inAnyApron(mx, mz)
      const inLot = nearAnyLot(mx, mz, 1.85) || nearLotGate(mx, mz, 4.8) || nearForecourtCrossover(mx, mz, 0.95, 2.2)
      const nearD = nearDoor(mx, mz, 3.4)
      if (!inB && !inW && !inWater && !inRd && !inAp && !inLot && !nearD) {
        if (!run.length) run.push(a)
        run.push(b)
      } else {
        flushStreetRun()
      }
    }
    flushStreetRun()
  }

  // =========================================================================
  // 3B. JOIN STREET-LINING WALLS AT CORNERS (crisp mitered corner piers hugging curved corner sidewalks!)
  // =========================================================================
  const lineHit2D = (a, b, c, d) => {
    const rX = b[0] - a[0], rZ = b[1] - a[1], sX = d[0] - c[0], sZ = d[1] - c[1]
    const den = rX * sZ - rZ * sX
    if (Math.abs(den) < 1e-3) return null
    const qpX = c[0] - a[0], qpZ = c[1] - a[1]
    const t = (qpX * sZ - qpZ * sX) / den
    return [a[0] + t * rX, a[1] + t * rZ]
  }
  const pushBehindCorner = (inPt, outPt, off = 0.38) => {
    let dx = outPt[0] - inPt[0], dz = outPt[1] - inPt[1]
    const l = Math.hypot(dx, dz) || 1
    return [outPt[0] + (dx / l) * off, outPt[1] + (dz / l) * off]
  }
  const streetWalls = autoWalls.filter(w => w.kind === 'street' && !w.wallType.includes('gate'))
  const findWallEndNear = (pt, maxD = 3.2, exclude = null) => {
    let best = null
    for (const w of streetWalls) {
      if (w === exclude) continue
      const da = Math.hypot(w.ax - pt[0], w.az - pt[1])
      if (da < maxD && (!best || da < best.d)) best = { w, end: 'a', d: da }
      const db = Math.hypot(w.bx - pt[0], w.bz - pt[1])
      if (db < maxD && (!best || db < best.d)) best = { w, end: 'b', d: db }
    }
    return best
  }

  for (const jc of roadNetwork.junctions || []) {
    for (const kf of jc.kerbFillets || []) {
      if (!kf.outerArc || kf.outerArc.length < 2 || !kf.isTarmac) continue
      const c0 = pushBehindCorner(kf.arc[0], kf.outerArc[0], 0.38)
      const c1 = pushBehindCorner(kf.arc[kf.arc.length - 1], kf.outerArc[kf.outerArc.length - 1], 0.38)
      const midIdx = Math.floor(kf.outerArc.length / 2)
      const cMid = pushBehindCorner(kf.arc[midIdx], kf.outerArc[midIdx], 0.38)
      const hitA = findWallEndNear(c0, 3.6)
      const hitB = findWallEndNear(c1, 3.6, hitA?.w || null)
      if (!hitA || !hitB) continue

      // Compute clean corner intersection pier of the two approaching street walls!
      const wA = hitA.w, wB = hitB.w
      const hitPt = lineHit2D([wA.ax, wA.az], [wA.bx, wA.bz], [wB.ax, wB.az], [wB.bx, wB.bz])
      const cornerPt = (hitPt && Math.hypot(hitPt[0] - cMid[0], hitPt[1] - cMid[1]) < 4.5 &&
        !nearRoadWithSidewalk(hitPt[0], hitPt[1], 0.05) && !nearBuilding(hitPt[0], hitPt[1], 1.8) && !nearDoor(hitPt[0], hitPt[1], 2.8))
        ? hitPt : cMid

      if (nearRoadWithSidewalk(cornerPt[0], cornerPt[1], 0.14) || nearBuilding(cornerPt[0], cornerPt[1], 1.6) || nearWater(cornerPt[0], cornerPt[1], 1.5)) {
        continue
      }
      // Verify neither extended wall segment dips onto a crossing sidewalk before committing corner join!
      const oA = hitA.end === 'a' ? [wA.bx, wA.bz] : [wA.ax, wA.az]
      const oB = hitB.end === 'a' ? [wB.bx, wB.bz] : [wB.ax, wB.az]
      if (nearRoadWithSidewalk((oA[0] + cornerPt[0]) * 0.5, (oA[1] + cornerPt[1]) * 0.5, 0.08) ||
          nearRoadWithSidewalk((oB[0] + cornerPt[0]) * 0.5, (oB[1] + cornerPt[1]) * 0.5, 0.08)) {
        continue
      }
      // Extend both walls flush into the exact shared corner pier!
      if (hitA.end === 'a') { wA.ax = cornerPt[0]; wA.az = cornerPt[1] }
      else { wA.bx = cornerPt[0]; wA.bz = cornerPt[1] }
      if (hitB.end === 'a') { wB.ax = cornerPt[0]; wB.az = cornerPt[1] }
      else { wB.bx = cornerPt[0]; wB.bz = cornerPt[1] }
      // Unify corner masonry style so both arms of a corner wall match cleanly!
      if (wB.wallType !== wA.wallType && !wB.wallType.includes('gate')) wB.wallType = wA.wallType
    }
  }

  // =========================================================================
  // 3C. COURTYARD & PROPERTY BOUNDARY LINK WALLS (Connect adjacent same-block buildings w/ rear gates!)
  // =========================================================================
  const solidBldgs = (solvedBuildings || []).filter(b => !b.structure && !b.forecourt && b.cells.length >= 2)
  const bCorners = solidBldgs.map(b => {
    const bd = b.bounds
    return [
      localToWorld(b, bd.x0, bd.z0),
      localToWorld(b, bd.x1, bd.z0),
      localToWorld(b, bd.x1, bd.z1),
      localToWorld(b, bd.x0, bd.z1)
    ]
  })
  const segClearForBoundary = (ax, az, bx, bz, skipA, skipB) => {
    const len = Math.hypot(bx - ax, bz - az)
    if (len < 2.2 || len > 12.5) return false
    const steps = Math.max(4, Math.ceil(len / 1.2))
    for (let k = 1; k < steps; k++) {
      const t = k / steps
      const px = ax + (bx - ax) * t, pz = az + (bz - az) * t
      if (nearRoadWithSidewalk(px, pz, 0.35)) return false
      if (nearWater(px, pz, 0.8)) return false
      if (nearDoor(px, pz, 2.4)) return false
      if (nearLotGate(px, pz, 4.0)) return false
      if (nearForecourtCrossover(px, pz, 0.95, 2.2)) return false
      if (nearAnyWall(px, pz, 1.5, autoWalls)) return false
      const nb = nearBuilding(px, pz, 0.45, false)
      if (nb && nb !== skipA && nb !== skipB) return false
    }
    return true
  }
  for (let i = 0; i < solidBldgs.length; i++) {
    const bA = solidBldgs[i]
    const wA = bA.worldBounds || bA.bounds
    for (let j = i + 1; j < solidBldgs.length; j++) {
      const bB = solidBldgs[j]
      const wB = bB.worldBounds || bB.bounds
      if (Math.hypot(wA.cx - wB.cx, wA.cz - wB.cz) > 26) continue
      // Find closest exterior corner pair between these two buildings on the same block!
      let best = null
      for (const pA of bCorners[i]) {
        for (const pB of bCorners[j]) {
          const d = Math.hypot(pA[0] - pB[0], pA[1] - pB[1])
          if (d >= 2.6 && d <= 11.5 && (!best || d < best.d)) best = { a: pA, b: pB, d }
        }
      }
      if (!best) continue
      if (!segClearForBoundary(best.a[0], best.a[1], best.b[0], best.b[1], bA, bB)) continue
      const isRes = bA.type.isResidential || bB.type.isResidential
      const isInd = bA.type.industrial || bB.type.industrial
      const wt = isInd ? 'palisade_fence' : isRes ? 'timber_fence' : (best.d > 6.5 ? 'retaining_wall' : 'brick_wall')
      const gt = isInd ? 'yard_gate' : isRes ? 'garden_gate' : (best.d >= 6.0 ? 'brick_arch_entry' : 'iron_gate')
      const gw = gt === 'brick_arch_entry' ? 3.4 : isInd ? 3.2 : 2.1
      emitWallWithOptionalGate(best.a[0], best.a[1], best.b[0], best.b[1], wt, best.d >= gw + 2.2 ? gt : null, gw, 'courtyard')
    }
  }

  // Final safety filter: trim any autoWall endpoint that slightly dipped onto a crossing road's sidewalk!
  for (let i = autoWalls.length - 1; i >= 0; i--) {
    const w = autoWalls[i]
    if (nearRoadWithSidewalk(w.ax, w.az, 0.05) || nearRoadWithSidewalk(w.bx, w.bz, 0.05) ||
        nearRoadWithSidewalk((w.ax + w.bx) * 0.5, (w.az + w.bz) * 0.5, 0.05)) {
      autoWalls.splice(i, 1)
    }
  }

  // Snap any remaining adjacent auto-wall corner endpoints within 1.1m to a shared corner pier!
  for (let i = 0; i < autoWalls.length; i++) {
    const a = autoWalls[i]
    if (a.wallType.includes('gate')) continue
    for (let j = i + 1; j < autoWalls.length; j++) {
      const b = autoWalls[j]
      if (b.wallType.includes('gate') || a.kind !== b.kind) continue
      for (const [ea, eb] of [['a', 'a'], ['a', 'b'], ['b', 'a'], ['b', 'b']]) {
        const pax = ea === 'a' ? a.ax : a.bx, paz = ea === 'a' ? a.az : a.bz
        const pbx = eb === 'a' ? b.ax : b.bx, pbz = eb === 'a' ? b.az : b.bz
        const d = Math.hypot(pax - pbx, paz - pbz)
        if (d > 0.04 && d < 1.15) {
          const hit = lineHit2D([a.ax, a.az], [a.bx, a.bz], [b.ax, b.az], [b.bx, b.bz])
          const mx = (hit && Math.hypot(hit[0] - (pax + pbx) * 0.5, hit[1] - (paz + pbz) * 0.5) < 1.6) ? hit[0] : (pax + pbx) * 0.5
          const mz = (hit && Math.hypot(hit[0] - (pax + pbx) * 0.5, hit[1] - (paz + pbz) * 0.5) < 1.6) ? hit[1] : (paz + pbz) * 0.5
          if (!nearRoadWithSidewalk(mx, mz, 0.05)) {
            if (ea === 'a') { a.ax = mx; a.az = mz } else { a.bx = mx; a.bz = mz }
            if (eb === 'a') { b.ax = mx; b.az = mz } else { b.bx = mx; b.bz = mz }
          }
        }
      }
    }
  }

  // =========================================================================
  // 4. CURBSIDE STREET-PARKED CARS (Saloons & Vans parallel to road kerbs!)
  // =========================================================================
  for (const r of roadNetwork.roads || []) {
    if (!r.isTarmac || r.halfW < 3.6 || r.totalLen < 16) continue
    const pts = r.pts, dists = r.dists
    const stepD = 10.5
    for (let d = 7.5; d < r.totalLen - 7.5; d += stepD) {
      let si = 0
      while (si + 1 < dists.length - 1 && dists[si + 1] < d) si++
      if (si <= 0 || si + 2 >= pts.length) continue
      const pPrev = pts[si - 1], p0 = pts[si], p1 = pts[si + 1], pNext = pts[si + 2]
      let dx = p1[0] - p0[0], dz = p1[1] - p0[1]
      const l = Math.hypot(dx, dz) || 1; dx /= l; dz /= l
      // Skip sharp corners
      let dx2 = pNext[0] - pPrev[0], dz2 = pNext[1] - pPrev[1]
      const l2 = Math.hypot(dx2, dz2) || 1; dx2 /= l2; dz2 /= l2
      if (dx * dx2 + dz * dz2 < 0.94) continue

      const h = hash2(p0[0], p0[1], 97)
      if ((h % 100) >= 48) continue // natural ~48% kerbside occupancy so streets feel lived-in, not gridlocked!
      const side = (h & 1) ? 1 : -1
      const nx = -dz * side, nz = dx * side
      const kerbOff = r.halfW - 1.15
      const cx = (p0[0] + p1[0]) * 0.5 + nx * kerbOff
      const cz = (p0[1] + p1[1]) * 0.5 + nz * kerbOff

      // Strictly keep clear of junctions, roadblocks, building doors, other roads & props!
      let blocked = false
      for (const jc of roadNetwork.junctions || []) {
        if (jc.arms.length >= 2 && Math.hypot(cx - jc.x, cz - jc.z) < jc.radius + 5.8) { blocked = true; break }
      }
      if (blocked) continue
      for (const rb of roadblocks) {
        if (Math.hypot(cx - rb.cx, cz - rb.cz) < 7.8) { blocked = true; break }
      }
      for (const fc of forecourtWorldCenters) {
        if (Math.hypot(cx - fc[0], cz - fc[1]) < 14.0) { blocked = true; break }
      }
      for (const co of forecourtCrossovers) {
        if (Math.hypot(cx - co.cx, cz - co.cz) < 7.5) { blocked = true; break }
      }
      if (blocked || nearDoor(cx, cz, 4.6) || nearBuilding(cx, cz, 1.3) || nearPlacedProp(cx, cz, 2.4)) continue

      const isVan = (h % 4) === 0
      const carYaw = Math.atan2(dx, dz) + (side < 0 ? Math.PI : 0) + (((h % 7) - 3) * 0.014)
      autoProps.push({
        source: 'prop',
        assetId: isVan ? 'van' : 'saloon',
        title: isVan ? 'Street-Parked Van' : 'Street-Parked Saloon',
        x: +cx.toFixed(2), y: 0, z: +cz.toFixed(2),
        angle: +carYaw.toFixed(3),
        scale: 1,
        bounds: isVan ? [2.15, 2.36, 4.9] : [2.0, 1.5, 4.6],
        kind: 'street_car'
      })
    }
  }

  return { autoWalls, autoProps, bayLines, wheelStops, roadblocks, forecourtCrossovers }
}
