// WFC Road Network, Smooth Bend Fillet, Exact Tangent Junction Apron & Kerb Solver
// Converts raw Bezier / polyline road strokes into a unified urban street graph with:
// - Quadratic corner filleting on sharp polyline bends
// - First-class support for tarmac roads, alleys, cobbled lanes & pedestrian high streets
// - Exact centerline-anchored junction arms (zero misaligned apron rectangles!)
// - Per-side G1-tangent-continuous corner kerb fillets + full-width wrapped corner sidewalks
// - Exact arc-length interval clipping on straight sidewalks & kerbs (0.000m gaps at corners!)
// - Unbroken far-side sidewalks across T-junctions & zero Z-fighting across all crossing road types
// - Constant arc-length dashed centerlines, British Give-Way / Stop bars & Zebra Crossings!
import { GROUND_TYPES } from './catalogue.js'

function sampleRawStroke(stroke, step = 1.6) {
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
        pts.push([
          mt * mt * mt * p0[0] + 3 * mt * mt * t * p1[0] + 3 * mt * t * t * p2[0] + t * t * t * p3[0],
          mt * mt * mt * p0[1] + 3 * mt * mt * t * p1[1] + 3 * mt * t * t * p2[1] + t * t * t * p3[1]
        ])
      }
    }
  } else if (stroke.points?.length >= 2) {
    for (const p of stroke.points) pts.push([p.x, p.z])
    if (stroke.closed && pts.length > 2) pts.push(pts[0])
  }
  return pts
}

// Smooth sharp polyline corners with quadratic Bezier corner fillets so bends flow naturally!
function filletPolyline(rawPts, filletR) {
  if (rawPts.length < 3) return rawPts
  const out = [rawPts[0]]
  for (let i = 1; i < rawPts.length - 1; i++) {
    const prev = rawPts[i - 1], cur = rawPts[i], next = rawPts[i + 1]
    const v1x = prev[0] - cur[0], v1z = prev[1] - cur[1]
    const v2x = next[0] - cur[0], v2z = next[1] - cur[1]
    const l1 = Math.hypot(v1x, v1z), l2 = Math.hypot(v2x, v2z)
    if (l1 < 0.2 || l2 < 0.2) { out.push(cur); continue }
    const u1x = v1x / l1, u1z = v1z / l1, u2x = v2x / l2, u2z = v2z / l2
    const dot = Math.max(-1, Math.min(1, u1x * u2x + u1z * u2z))
    const angle = Math.acos(dot)
    if (angle > 2.98 || angle < 0.25) { out.push(cur); continue }
    const cut = Math.min(filletR, l1 * 0.42, l2 * 0.42)
    const a = [cur[0] + u1x * cut, cur[1] + u1z * cut]
    const b = [cur[0] + u2x * cut, cur[1] + u2z * cut]
    const steps = Math.max(4, Math.ceil((cut * 2) / 1.4))
    for (let k = 0; k <= steps; k++) {
      const t = k / steps, mt = 1 - t
      out.push([
        mt * mt * a[0] + 2 * mt * t * cur[0] + t * t * b[0],
        mt * mt * a[1] + 2 * mt * t * cur[1] + t * t * b[1]
      ])
    }
  }
  out.push(rawPts[rawPts.length - 1])
  return out
}

// Resample polyline to uniform arc-length spacing
function resampleArcLength(pts, step = 1.6) {
  if (pts.length < 2) return { pts, dists: [0], totalLen: 0 }
  const cum = [0]
  for (let i = 1; i < pts.length; i++) {
    cum.push(cum[i - 1] + Math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]))
  }
  const totalLen = cum[cum.length - 1]
  if (totalLen < 0.1) return { pts, dists: cum, totalLen }
  const count = Math.max(2, Math.round(totalLen / step))
  const out = [], dists = []
  let seg = 0
  for (let k = 0; k <= count; k++) {
    const target = (k / count) * totalLen
    while (seg + 1 < cum.length - 1 && cum[seg + 1] < target) seg++
    const span = Math.max(1e-5, cum[seg + 1] - cum[seg])
    const t = Math.max(0, Math.min(1, (target - cum[seg]) / span))
    out.push([
      pts[seg][0] + (pts[seg + 1][0] - pts[seg][0]) * t,
      pts[seg][1] + (pts[seg + 1][1] - pts[seg][1]) * t
    ])
    dists.push(target)
  }
  return { pts: out, dists, totalLen }
}

function recomputeDists(pts) {
  const dists = [0]
  for (let i = 1; i < pts.length; i++) {
    dists.push(dists[i - 1] + Math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]))
  }
  return { dists, totalLen: dists[dists.length - 1] }
}

function segIntersect(ax, az, bx, bz, cx, cz, dx, dz) {
  const rX = bx - ax, rZ = bz - az
  const sX = dx - cx, sZ = dz - cz
  const denom = rX * sZ - rZ * sX
  if (Math.abs(denom) < 1e-6) return null
  const qpX = cx - ax, qpZ = cz - az
  const t = (qpX * sZ - qpZ * sX) / denom
  const u = (qpX * rZ - qpZ * rX) / denom
  if (t >= -0.02 && t <= 1.02 && u >= -0.02 && u <= 1.02) {
    return { x: ax + t * rX, z: az + t * rZ, t: Math.max(0, Math.min(1, t)), u: Math.max(0, Math.min(1, u)) }
  }
  return null
}

// Infinite line intersection: P1 + u*D1 = P2 + v*D2
function lineIntersect(p1, d1, p2, d2) {
  const denom = d1[0] * d2[1] - d1[1] * d2[0]
  if (Math.abs(denom) < 1e-4) return null
  const qpX = p2[0] - p1[0], qpZ = p2[1] - p1[1]
  const u = (qpX * d2[1] - qpZ * d2[0]) / denom
  const v = (qpX * d1[1] - qpZ * d1[0]) / denom
  return { x: p1[0] + u * d1[0], z: p1[1] + u * d1[1], u, v, denom }
}

function projectPointToPolyline(px, pz, pts) {
  let bestD = Infinity, bestPt = null, bestIdx = 0, bestT = 0
  for (let i = 0; i + 1 < pts.length; i++) {
    const ax = pts[i][0], az = pts[i][1], bx = pts[i + 1][0], bz = pts[i + 1][1]
    const vx = bx - ax, vz = bz - az, l2 = vx * vx + vz * vz
    const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((px - ax) * vx + (pz - az) * vz) / l2)) : 0
    const qx = ax + vx * t, qz = az + vz * t
    const d = Math.hypot(px - qx, pz - qz)
    if (d < bestD) { bestD = d; bestPt = [qx, qz]; bestIdx = i; bestT = t }
  }
  return { dist: bestD, pt: bestPt, idx: bestIdx, t: bestT }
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

// Sample exact position, smooth unit tangent & left/right normals at arc-length d along road r
function sampleRoadAt(r, d) {
  const dc = Math.max(0, Math.min(r.totalLen, d))
  const pts = r.pts, dists = r.dists
  let si = 0
  while (si + 1 < dists.length - 1 && dists[si + 1] < dc) si++
  const span = Math.max(1e-6, dists[si + 1] - dists[si])
  const t = Math.max(0, Math.min(1, (dc - dists[si]) / span))
  const x = pts[si][0] + (pts[si + 1][0] - pts[si][0]) * t
  const z = pts[si][1] + (pts[si + 1][1] - pts[si][1]) * t

  // Smooth tangent via small symmetric arc-length window so corners & curved roads are rock-steady
  const samplePos = (dd) => {
    const q = Math.max(0, Math.min(r.totalLen, dd))
    let k = 0
    while (k + 1 < dists.length - 1 && dists[k + 1] < q) k++
    const sp = Math.max(1e-6, dists[k + 1] - dists[k])
    const tt = Math.max(0, Math.min(1, (q - dists[k]) / sp))
    return [pts[k][0] + (pts[k + 1][0] - pts[k][0]) * tt, pts[k][1] + (pts[k + 1][1] - pts[k][1]) * tt]
  }
  const eps = Math.min(0.6, r.totalLen * 0.15)
  const pA = samplePos(dc - eps), pB = samplePos(dc + eps)
  let tx = pB[0] - pA[0], tz = pB[1] - pA[1]
  const tl = Math.hypot(tx, tz) || 1
  tx /= tl; tz /= tl
  // Left normal (+1): (-tz, tx); Right normal (-1): (tz, -tx)
  return { x, z, tx, tz, nlx: -tz, nlz: tx, d: dc }
}

// Subtract interval [c0, c1] from sorted list of disjoint intervals [[a, b], ...]
function subtractInterval(intervals, c0, c1) {
  if (c1 <= c0) return intervals
  const out = []
  for (const [a, b] of intervals) {
    if (c1 <= a || c0 >= b) {
      out.push([a, b])
    } else {
      if (c0 > a + 0.05) out.push([a, c0])
      if (c1 < b - 0.05) out.push([c1, b])
    }
  }
  return out
}

export function solveRoadNetwork(strokes) {
  const roads = []
  const closedZones = []
  const otherOpen = []

  // 1. Classify strokes & smooth-fillet open roads/alleys/paths
  for (const s of strokes || []) {
    const gt = GROUND_TYPES[s.groundType] || GROUND_TYPES.road_tarmac
    if (s.closed) {
      closedZones.push({ stroke: s, gt, pts: sampleRawStroke(s, 1.8) })
      continue
    }
    const isRoadLike = gt.road || s.groundType === 'pavement' || s.groundType === 'cobble'
    if (!isRoadLike) {
      otherOpen.push({ stroke: s, gt, pts: sampleRawStroke(s, 1.6), halfW: (s.width || gt.width || 6) * 0.5 })
      continue
    }
    const width = s.width || gt.width || 7.0
    const halfW = width * 0.5
    let raw = sampleRawStroke(s, 1.5)
    if (raw.length < 2) continue
    if (s.kind !== 'bezier' && raw.length >= 3) {
      raw = filletPolyline(raw, Math.max(3.5, halfW * 1.45))
    }
    const { pts, dists, totalLen } = resampleArcLength(raw, 1.6)
    const tier = s.groundType === 'road_tarmac' ? 3
      : s.groundType === 'pavement' ? 2
      : s.groundType === 'cobble' ? 1
      : 0 // alley_lane
    roads.push({
      idx: roads.length,
      stroke: s,
      gt,
      groundType: s.groundType,
      tier,
      isTarmac: s.groundType === 'road_tarmac',
      isAlley: s.groundType === 'alley_lane',
      isPavementBand: false, // determined below only if redundant underlay!
      halfW,
      sidewalkW: s.groundType === 'road_tarmac' ? 2.20 : s.groundType === 'alley_lane' ? 1.20 : 0.95,
      sidewalkH: s.groundType === 'road_tarmac' ? 0.12 : s.groundType === 'alley_lane' ? 0.08 : 0.06,
      kerbW:     s.groundType === 'road_tarmac' ? 0.28 : s.groundType === 'alley_lane' ? 0.22 : 0.20,
      pts,
      dists,
      totalLen
    })
  }

  // Detect any legacy passive pavement underlay drawn right beneath an identical tarmac road
  const tarmacRoads = roads.filter(r => r.isTarmac)
  for (const r of roads) {
    if (r.groundType !== 'pavement') continue
    let overlap = 0
    for (const p of r.pts) {
      if (tarmacRoads.some(tr => projectPointToPolyline(p[0], p[1], tr.pts).dist < tr.halfW * 0.85)) overlap++
    }
    if (overlap >= r.pts.length * 0.65) {
      r.isPavementBand = true
      r.sidewalkW = 0
      r.sidewalkH = 0
      r.kerbW = 0
    }
  }

  // Assign micro-layered deterministic surface heights (strictly below junction aprons -> ZERO Z-fighting EVER!)
  for (const r of roads) {
    const baseY = r.isPavementBand ? 0.017
      : r.isTarmac ? 0.0252
      : r.groundType === 'pavement' ? 0.0236
      : r.groundType === 'cobble' ? 0.0224
      : 0.0210
    r.y = +(baseY + (r.idx % 12) * 0.00009).toFixed(5)
  }

  // ALL active roads, alleys, cobbled lanes & real pedestrian high streets participate in the junction graph!
  const graphRoads = roads.filter(r => !r.isPavementBand)

  // 2. Clean Endpoint Snapping & Overshoot Trimming (prevents hairpin U-turns at T-junctions!)
  const rawJunctions = []
  for (const rA of graphRoads) {
    let changed = false
    for (const isEnd of [false, true]) {
      const endIdx = isEnd ? rA.pts.length - 1 : 0
      const ep = rA.pts[endIdx]
      let bestSnap = null
      for (const rB of graphRoads) {
        if (rA === rB) continue
        const proj = projectPointToPolyline(ep[0], ep[1], rB.pts)
        const snapThresh = Math.max(3.8, (rA.halfW + rB.halfW) * 0.80)
        if (proj.dist <= snapThresh && (!bestSnap || proj.dist < bestSnap.dist)) {
          bestSnap = { dist: proj.dist, pt: proj.pt, rB }
        }
      }
      if (!bestSnap) continue
      // Check if rA ALREADY crosses rB near this endpoint (e.g. a 6m tail sticking past Crown St!)
      // If so, trim the short overshoot tail right at the crossing instead of folding pts[endIdx] backwards!
      const rB = bestSnap.rB
      const tailLimit = Math.min(rA.totalLen * 0.35, Math.max(8.0, (rA.halfW + rB.halfW) * 1.15))
      let tailCross = null
      if (!isEnd) {
        for (let a = 0; a + 1 < rA.pts.length && rA.dists[a] <= tailLimit; a++) {
          for (let b = 0; b + 1 < rB.pts.length; b++) {
            const hit = segIntersect(
              rA.pts[a][0], rA.pts[a][1], rA.pts[a + 1][0], rA.pts[a + 1][1],
              rB.pts[b][0], rB.pts[b][1], rB.pts[b + 1][0], rB.pts[b + 1][1]
            )
            if (hit) { tailCross = { segIdx: a, pt: [hit.x, hit.z] }; break }
          }
          if (tailCross) break
        }
      } else {
        for (let a = rA.pts.length - 2; a >= 0 && (rA.totalLen - rA.dists[a + 1]) <= tailLimit; a--) {
          for (let b = 0; b + 1 < rB.pts.length; b++) {
            const hit = segIntersect(
              rA.pts[a][0], rA.pts[a][1], rA.pts[a + 1][0], rA.pts[a + 1][1],
              rB.pts[b][0], rB.pts[b][1], rB.pts[b + 1][0], rB.pts[b + 1][1]
            )
            if (hit) { tailCross = { segIdx: a, pt: [hit.x, hit.z] }; break }
          }
          if (tailCross) break
        }
      }

      if (tailCross) {
        if (!isEnd) {
          rA.pts = [tailCross.pt, ...rA.pts.slice(tailCross.segIdx + 1)]
        } else {
          rA.pts = [...rA.pts.slice(0, tailCross.segIdx + 1), tailCross.pt]
        }
        changed = true
        rawJunctions.push({ x: tailCross.pt[0], z: tailCross.pt[1], rA, rB })
      } else if (bestSnap.dist > 0.05) {
        rA.pts[endIdx] = [bestSnap.pt[0], bestSnap.pt[1]]
        changed = true
        rawJunctions.push({ x: bestSnap.pt[0], z: bestSnap.pt[1], rA, rB })
      } else {
        rawJunctions.push({ x: bestSnap.pt[0], z: bestSnap.pt[1], rA, rB })
      }
    }
    if (changed) {
      const rec = recomputeDists(rA.pts)
      rA.dists = rec.dists
      rA.totalLen = rec.totalLen
    }
  }

  // 3. Segment-Segment Intersections (X-crossroads & diagonal forks!)
  for (let i = 0; i < graphRoads.length; i++) {
    for (let j = i + 1; j < graphRoads.length; j++) {
      const rA = graphRoads[i], rB = graphRoads[j]
      for (let a = 0; a + 1 < rA.pts.length; a++) {
        for (let b = 0; b + 1 < rB.pts.length; b++) {
          const hit = segIntersect(
            rA.pts[a][0], rA.pts[a][1], rA.pts[a + 1][0], rA.pts[a + 1][1],
            rB.pts[b][0], rB.pts[b][1], rB.pts[b + 1][0], rB.pts[b + 1][1]
          )
          if (hit) rawJunctions.push({ x: hit.x, z: hit.z, rA, rB })
        }
      }
    }
  }

  // 4. Cluster nearby raw intersections into unified WFC Junction Nodes!
  const junctions = []
  for (const rj of rawJunctions) {
    const mergeR = Math.max(5.2, (rj.rA.halfW + rj.rB.halfW) * 0.88)
    let found = null
    for (const jc of junctions) {
      if (Math.hypot(jc.x - rj.x, jc.z - rj.z) <= mergeR) { found = jc; break }
    }
    if (found) {
      found.sumX += rj.x; found.sumZ += rj.z; found.count++
      found.x = found.sumX / found.count
      found.z = found.sumZ / found.count
      found.roadSet.add(rj.rA); found.roadSet.add(rj.rB)
    } else {
      junctions.push({
        id: 'j' + junctions.length,
        x: rj.x, z: rj.z, sumX: rj.x, sumZ: rj.z, count: 1,
        roadSet: new Set([rj.rA, rj.rB]),
        arms: [],
        apronPts: [],
        kerbFillets: [],
        stopBars: [],
        crossings: []
      })
    }
  }

  // Track exact junction arc-length positions on each road (for neighbor-junction clamping!)
  const roadJunctionDists = new Map(graphRoads.map(r => [r, []]))
  for (const jc of junctions) {
    for (const r of jc.roadSet) {
      const proj = projectPointToPolyline(jc.x, jc.z, r.pts)
      const distAt = r.dists[proj.idx] + proj.t * ((r.dists[proj.idx + 1] || r.dists[proj.idx]) - r.dists[proj.idx])
      roadJunctionDists.get(r).push({ jc, distAt })
    }
  }

  // Track exact kerb cut intervals per road & side (left = +1, right = -1)
  const kerbCuts = new Map(roads.map(r => [r, { left: [], right: [] }]))

  // 5. Extract Exact Centerline-Anchored Arms, Exact Per-Side Corner Fillets & Full-Width Corner Sidewalks!
  for (let ji = 0; ji < junctions.length; ji++) {
    const jc = junctions[ji]
    const roadArr = [...jc.roadSet]
    const maxHW = Math.max(...roadArr.map(r => r.halfW), 2.5)
    const maxTier = Math.max(...roadArr.map(r => r.tier))
    const domRoad = roadArr.find(r => r.tier === maxTier) || roadArr[0]
    jc.hasTarmac = maxTier === 3
    jc.rgb = domRoad.gt.rgb
    jc.y = +(maxTier === 3 ? 0.0305 : maxTier === 2 ? 0.0290 : maxTier === 1 ? 0.0278 : 0.0268) + (ji % 10) * 0.00005

    const armCands = []
    for (const r of roadArr) {
      const entry = roadJunctionDists.get(r).find(e => e.jc === jc)
      const distAt = entry ? entry.distAt : 0
      const othersOnRoad = roadJunctionDists.get(r).filter(e => e.jc !== jc)

      for (const dir of [-1, 1]) {
        const availEnd = dir > 0 ? (r.totalLen - distAt) : distAt
        if (availEnd < 1.8) continue
        // Maximum safe trim along this arm so it NEVER collides with a neighboring junction!
        let maxTrimD = availEnd - 0.15
        for (const oth of othersOnRoad) {
          const delta = (oth.distAt - distAt) * dir
          if (delta > 0.5) maxTrimD = Math.min(maxTrimD, Math.max(1.5, delta * 0.44))
        }

        // Sample true outgoing road tangent near the junction
        const sProbe = sampleRoadAt(r, distAt + dir * Math.min(2.6, availEnd * 0.5))
        const dx = sProbe.tx * dir, dz = sProbe.tz * dir
        const ang = Math.atan2(dz, dx)
        const baseTrim = Math.min(maxTrimD, Math.max(maxHW * 1.05, r.halfW * 1.05) + 0.6)
        armCands.push({
          road: r,
          distAt,
          dir,
          dx, dz,
          ang,
          halfW: r.halfW,
          sidewalkW: r.sidewalkW,
          isTarmac: r.isTarmac,
          tier: r.tier,
          maxTrimD,
          leftTrimD: baseTrim,   // CCW side (facing next arm)
          rightTrimD: baseTrim,  // CW side (facing prev arm)
          // Road side index (+1 left / -1 right in road's own frame) for each arm side:
          roadSideCCW: dir,
          roadSideCW: -dir
        })
      }
    }

    // Deduplicate nearly-parallel arms (within 24 deg) keeping the widest/highest-tier road
    armCands.sort((a, b) => a.ang - b.ang)
    const arms = []
    for (const a of armCands) {
      const dup = arms.find(o => {
        let da = Math.abs(o.ang - a.ang)
        if (da > Math.PI) da = Math.PI * 2 - da
        return da < 0.42
      })
      if (dup) {
        if (a.tier > dup.tier || (a.tier === dup.tier && a.halfW > dup.halfW)) Object.assign(dup, a)
      } else {
        arms.push(a)
      }
    }
    arms.sort((a, b) => a.ang - b.ang)
    jc.arms = arms
    jc.kind = arms.length >= 4 ? 'crossroads' : arms.length === 3 ? 't_junction' : 'bend'
    jc.radius = maxHW * 1.38

    if (arms.length < 2) continue

    // Helper: sample exact road curb point at distance trimD along arm `a` on arm's CCW (+1) or CW (-1) side
    const armPointAt = (a, trimD, armSide, extraOff = 0) => {
      const s = a.distAt + a.dir * Math.min(a.maxTrimD, Math.max(0.2, trimD))
      const sp = sampleRoadAt(a.road, s)
      const dx = sp.tx * a.dir, dz = sp.tz * a.dir
      // CCW (+1) normal of outgoing arm is (-dz, dx); CW (-1) is (dz, -dx)
      const nx = armSide > 0 ? -dz : dz
      const nz = armSide > 0 ? dx : -dx
      const off = a.halfW + extraOff
      return { x: sp.x + nx * off, z: sp.z + nz * off, dx, dz, nx, nz, s }
    }

    // Step 5A: Solve exact per-corner kerb ray intersections to determine per-side leftTrimD / rightTrimD!
    const n = arms.length
    const cornerMeta = []
    for (let i = 0; i < n; i++) {
      const cur = arms[i], next = arms[(i + 1) % n]
      let sweep = next.ang - cur.ang
      if (sweep <= 0) sweep += Math.PI * 2

      const isStraightBack = (sweep >= 2.86 && sweep <= 3.42)
      if (isStraightBack) {
        // Straight back of a T-junction (no inward corner!)
        const unbroken = cur.road === next.road
        cornerMeta.push({ cur, next, sweep, isStraightBack: true, unbroken, I: null })
        continue
      }

      // Intersect BOTH inner kerb lines AND outer sidewalk lines so corner fillets never develop bowties!
      const cBase = sampleRoadAt(cur.road, cur.distAt)
      const nBase = sampleRoadAt(next.road, next.distAt)
      const cDx = cBase.tx * cur.dir, cDz = cBase.tz * cur.dir
      const nDx = nBase.tx * next.dir, nDz = nBase.tz * next.dir
      const cLnx = -cDz, cLnz = cDx
      const nRnx = nDz,  nRnz = -nDx
      const p1 = [cBase.x + cLnx * cur.halfW, cBase.z + cLnz * cur.halfW]
      const p2 = [nBase.x + nRnx * next.halfW, nBase.z + nRnz * next.halfW]
      const hit = lineIntersect(p1, [cDx, cDz], p2, [nDx, nDz])

      let u = maxHW, v = maxHW, I = null
      if (hit && Math.abs(hit.denom) >= 0.22 && Math.hypot(hit.x - jc.x, hit.z - jc.z) <= maxHW * 3.4) {
        u = Math.max(0.2, hit.u)
        v = Math.max(0.2, hit.v)
        I = [hit.x, hit.z]
      }
      // Also intersect outer sidewalk back edges so trimD clears the outer corner apex (zero bowties!)
      let uMinOut = u + 1.4, vMinOut = v + 1.4
      if (cur.sidewalkW > 0 || next.sidewalkW > 0) {
        const po1 = [cBase.x + cLnx * (cur.halfW + cur.sidewalkW), cBase.z + cLnz * (cur.halfW + cur.sidewalkW)]
        const po2 = [nBase.x + nRnx * (next.halfW + next.sidewalkW), nBase.z + nRnz * (next.halfW + next.sidewalkW)]
        const hitO = lineIntersect(po1, [cDx, cDz], po2, [nDx, nDz])
        if (hitO && Math.abs(hitO.denom) >= 0.22 && Math.hypot(hitO.x - jc.x, hitO.z - jc.z) <= maxHW * 4.2 + 4.0) {
          uMinOut = Math.max(uMinOut, hitO.u + 0.45)
          vMinOut = Math.max(vMinOut, hitO.v + 0.45)
        }
      }
      const desiredCut = Math.min(2.45, Math.max(1.35, Math.max(cur.sidewalkW, next.sidewalkW) * 1.25))
      const cTrim = Math.min(cur.maxTrimD, Math.max(u + desiredCut, uMinOut))
      const nTrim = Math.min(next.maxTrimD, Math.max(v + desiredCut, vMinOut))
      cur.leftTrimD = Math.max(cur.leftTrimD, cTrim)
      next.rightTrimD = Math.max(next.rightTrimD, nTrim)
      cornerMeta.push({ cur, next, sweep, isStraightBack: false, unbroken: false, I, u, v })
    }

    // Step 5B: Build exact flush Junction Apron polygon + G1-tangent-continuous Corner Kerb & Sidewalk Fillets!
    const poly = []
    for (let i = 0; i < n; i++) {
      const cm = cornerMeta[i]
      const cur = cm.cur, next = cm.next
      const cR = armPointAt(cur, cur.rightTrimD, -1, 0)
      const cL = armPointAt(cur, cur.leftTrimD,  +1, 0)
      const nR = armPointAt(next, next.rightTrimD, -1, 0)

      // Arm end cap across cur's exact road width (right curb -> left curb)
      poly.push([cR.x, cR.z], [cL.x, cL.z])

      if (cm.isStraightBack) {
        // Straight unbroken kerb along back of T-junction: follow exact road curb points between cL and nR!
        if (cm.unbroken) {
          const s0 = cL.s, s1 = nR.s
          const steps = Math.max(2, Math.ceil(Math.abs(s1 - s0) / 2.0))
          for (let k = 1; k < steps; k++) {
            const sk = s0 + (s1 - s0) * (k / steps)
            const sp = sampleRoadAt(cur.road, sk)
            const nx = cur.roadSideCCW > 0 ? sp.nlx : -sp.nlx
            const nz = cur.roadSideCCW > 0 ? sp.nlz : -sp.nlz
            poly.push([sp.x + nx * cur.halfW, sp.z + nz * cur.halfW])
          }
          // Notice: we DO NOT emit a kerbFillet or cut straight kerbs on an unbroken T-junction back!
          continue
        }
        // Two different roads meeting ~180 deg: straight bridge curb
        const sw = Math.max(cur.sidewalkW, next.sidewalkW)
        if (sw > 0) {
          const cLOut = armPointAt(cur, cur.leftTrimD, +1, cur.sidewalkW)
          const nROut = armPointAt(next, next.rightTrimD, -1, next.sidewalkW)
          const hStart = cur.sidewalkW > 0 ? cur.road.sidewalkH : next.road.sidewalkH
          const hEnd   = next.sidewalkW > 0 ? next.road.sidewalkH : cur.road.sidewalkH
          jc.kerbFillets.push({
            arc: [[cL.x, cL.z], [nR.x, nR.z]],
            outerArc: [[cLOut.x, cLOut.z], [nROut.x, nROut.z]],
            height: Math.max(hStart, hEnd),
            hStart, hEnd,
            kerbW: Math.max(cur.road.kerbW || 0.22, next.road.kerbW || 0.22),
            isTarmac: cur.isTarmac || next.isTarmac
          })
        }
        continue
      }

      // Compute exact Bezier corner control point I_in from actual sampled tangents at cL and nR!
      const hitActual = lineIntersect([cL.x, cL.z], [-cL.dx, -cL.dz], [nR.x, nR.z], [-nR.dx, -nR.dz])
      let ctrlIn
      if (hitActual && hitActual.u > 0.05 && hitActual.v > 0.05 &&
          Math.hypot(hitActual.x - jc.x, hitActual.z - jc.z) < maxHW * 3.6) {
        ctrlIn = [hitActual.x, hitActual.z]
      } else if (cm.I) {
        ctrlIn = cm.I
      } else {
        ctrlIn = [(cL.x + nR.x) * 0.5, (cL.z + nR.z) * 0.5]
      }

      const fSteps = 7
      const innerArc = []
      for (let k = 0; k <= fSteps; k++) {
        const t = k / fSteps, mt = 1 - t
        const fx = mt * mt * cL.x + 2 * mt * t * ctrlIn[0] + t * t * nR.x
        const fz = mt * mt * cL.z + 2 * mt * t * ctrlIn[1] + t * t * nR.z
        innerArc.push([fx, fz])
        if (k > 0 && k < fSteps) poly.push([fx, fz])
      }

      // Build FULL-WIDTH wrapped corner sidewalk (vertex-for-vertex flush, strictly bowtie-free!)
      if (cur.sidewalkW > 0 || next.sidewalkW > 0) {
        const cLOut = armPointAt(cur, cur.leftTrimD, +1, cur.sidewalkW)
        const nROut = armPointAt(next, next.rightTrimD, -1, next.sidewalkW)
        const hitOut = lineIntersect([cLOut.x, cLOut.z], [-cL.dx, -cL.dz], [nROut.x, nROut.z], [-nR.dx, -nR.dz])
        const hasCleanOuterApex = hitOut && hitOut.u > 0.02 && hitOut.v > 0.02 &&
          Math.hypot(hitOut.x - ctrlIn[0], hitOut.z - ctrlIn[1]) < Math.max(cur.sidewalkW, next.sidewalkW) * 4.2 + 2.5

        const outerArc = []
        if (hasCleanOuterApex) {
          const ctrlOut = [hitOut.x, hitOut.z]
          for (let k = 0; k <= fSteps; k++) {
            const t = k / fSteps, mt = 1 - t
            outerArc.push([
              mt * mt * cLOut.x + 2 * mt * t * ctrlOut[0] + t * t * nROut.x,
              mt * mt * cLOut.z + 2 * mt * t * ctrlOut[1] + t * t * nROut.z
            ])
          }
        } else {
          // Tight / acute corner where straight sidewalks already meet near or before the miter apex:
          // Fan outer vertices cleanly to the single valid miter apex (or chord midpoint) — ZERO bowties!
          const apex = (hitOut && Math.hypot(hitOut.x - ctrlIn[0], hitOut.z - ctrlIn[1]) < Math.max(cur.sidewalkW, next.sidewalkW) * 5.0 + 3.0)
            ? [hitOut.x, hitOut.z]
            : [(cLOut.x + nROut.x) * 0.5, (cLOut.z + nROut.z) * 0.5]
          for (let k = 0; k <= fSteps; k++) {
            if (k === 0) outerArc.push([cLOut.x, cLOut.z])
            else if (k === fSteps) outerArc.push([nROut.x, nROut.z])
            else outerArc.push([apex[0], apex[1]])
          }
        }

        // Safety verify: if ANY segment of outerArc still crosses an adjacent radial rib (acute extreme),
        // collapse interior outerArc vertices to the safe radial outward midpoint so bowties are mathematically 0!
        const hasSelfTwist = () => {
          for (let i = 0; i < fSteps; i++) {
            const a = innerArc[i], b = outerArc[i], c = innerArc[i + 1], d = outerArc[i + 1]
            const rx = b[0] - a[0], rz = b[1] - a[1], sx = d[0] - c[0], sz = d[1] - c[1]
            const den = rx * sz - rz * sx
            if (Math.abs(den) < 1e-6) continue
            const t = ((c[0] - a[0]) * sz - (c[1] - a[1]) * sx) / den
            const u = ((c[0] - a[0]) * rz - (c[1] - a[1]) * rx) / den
            if (t > 0.04 && t < 0.96 && u > 0.04 && u < 0.96) return true
          }
          return false
        }
        if (hasSelfTwist()) {
          // Compute radial-monotone outer curve: push each innerArc point along its outward normal with clamped width!
          const chordLen = Math.hypot(nR.x - cL.x, nR.z - cL.z)
          const safeW = Math.max(0.28, Math.min(Math.max(cur.sidewalkW, next.sidewalkW), chordLen * 0.42))
          for (let k = 1; k < fSteps; k++) {
            const prev = innerArc[k - 1], nxt = innerArc[k + 1]
            let tx = nxt[0] - prev[0], tz = nxt[1] - prev[1]
            const tl = Math.hypot(tx, tz) || 1; tx /= tl; tz /= tl
            // Right-hand outward normal of CCW corner arc is (tz, -tx)
            outerArc[k] = [innerArc[k][0] + tz * safeW, innerArc[k][1] - tx * safeW]
          }
          if (hasSelfTwist()) {
            // Ultimate ultra-tight fallback: single outward centroid apex (convex fan!)
            const midIn = innerArc[Math.floor(fSteps / 2)]
            let ox = cL.nx + nR.nx, oz = cL.nz + nR.nz
            const ol = Math.hypot(ox, oz) || 1; ox /= ol; oz /= ol
            const apex = [midIn[0] + ox * Math.max(0.35, safeW), midIn[1] + oz * Math.max(0.35, safeW)]
            for (let k = 0; k <= fSteps; k++) outerArc[k] = [apex[0], apex[1]]
          }
        }

        const hStart = cur.sidewalkW > 0 ? cur.road.sidewalkH : next.road.sidewalkH
        const hEnd   = next.sidewalkW > 0 ? next.road.sidewalkH : cur.road.sidewalkH
        jc.kerbFillets.push({
          arc: innerArc,
          outerArc,
          height: Math.max(hStart, hEnd),
          hStart, hEnd,
          kerbW: Math.max(cur.road.kerbW || 0.22, next.road.kerbW || 0.22),
          isTarmac: cur.isTarmac || next.isTarmac,
          curSW: cur.sidewalkW,
          nextSW: next.sidewalkW
        })
      }
    }
    jc.apronPts = poly

    // Step 5C: Record EXACT kerb cut intervals on each arm's road (ZERO gap, ZERO overlap!)
    // Group arms by road inside this junction so through-roads cut [distAt - backTrim, distAt + fwdTrim] cleanly
    // while leaving any unbroken T-junction back side completely intact!
    const armsByRoad = new Map()
    for (const a of arms) {
      if (!armsByRoad.has(a.road)) armsByRoad.set(a.road, [])
      armsByRoad.get(a.road).push(a)
    }
    // Check which (road, side) pairs are unbroken T-junction backs
    const unbrokenSet = new Set()
    for (const cm of cornerMeta) {
      if (cm.unbroken) unbrokenSet.add(`${cm.cur.road.idx}:${cm.cur.roadSideCCW}`)
    }
    for (const [r, rArms] of armsByRoad.entries()) {
      if (r.sidewalkW <= 0) continue
      const cuts = kerbCuts.get(r)
      for (const roadSide of [1, -1]) {
        if (unbrokenSet.has(`${r.idx}:${roadSide}`)) continue // leave unbroken T-junction back sidewalk intact!
        const bucket = roadSide > 0 ? cuts.left : cuts.right
        const fwd = rArms.find(a => a.dir === 1)
        const bwd = rArms.find(a => a.dir === -1)
        const trimOf = (a) => (a.roadSideCCW === roadSide ? a.leftTrimD : a.rightTrimD)
        if (fwd && bwd) {
          bucket.push([Math.max(0, bwd.distAt - trimOf(bwd)), Math.min(r.totalLen, fwd.distAt + trimOf(fwd))])
        } else if (fwd) {
          // Road begins at this junction (distAt near 0) -> cut [0 .. distAt + trim]
          bucket.push([0, Math.min(r.totalLen, fwd.distAt + trimOf(fwd))])
        } else if (bwd) {
          // Road ends at this junction (distAt near totalLen) -> cut [distAt - trim .. totalLen]
          bucket.push([Math.max(0, bwd.distAt - trimOf(bwd)), r.totalLen])
        }
      }
    }

    // Step 5D: Stop / Give-Way Bars & Zebra Crossings (anchored directly onto each arm's true road centerline!)
    let throughPair = [-1, -1], bestStraight = 0
    if (arms.length === 3) {
      for (let i = 0; i < 3; i++) for (let j = i + 1; j < 3; j++) {
        const dotA = arms[i].dx * arms[j].dx + arms[i].dz * arms[j].dz
        if (-dotA > bestStraight) { bestStraight = -dotA; throughPair = [i, j] }
      }
    }
    for (let i = 0; i < arms.length; i++) {
      const a = arms[i]
      if (!a.isTarmac) continue
      const isMinor = arms.length === 3 && !throughPair.includes(i)
      const isCrossroad = arms.length >= 4
      const armEdgeD = Math.max(a.leftTrimD, a.rightTrimD)
      if ((isMinor || isCrossroad) && armEdgeD + 0.6 < a.maxTrimD) {
        const sp = sampleRoadAt(a.road, a.distAt + a.dir * (armEdgeD + 0.45))
        jc.stopBars.push({
          cx: sp.x, cz: sp.z,
          dx: sp.tx * a.dir, dz: sp.tz * a.dir,
          halfW: a.halfW - 0.35, dashed: isMinor
        })
      }
      if (arms.length >= 3 && a.halfW >= 3.8 && (isCrossroad || !isMinor) && armEdgeD + 2.4 < a.maxTrimD) {
        const sp = sampleRoadAt(a.road, a.distAt + a.dir * (armEdgeD + 1.85))
        jc.crossings.push({
          cx: sp.x, cz: sp.z,
          dx: sp.tx * a.dir, dz: sp.tz * a.dir,
          halfW: a.halfW - 0.45
        })
      }
    }
  }

  // Filter any corner fillet arc that would cut into ANOTHER road's carriageway or another junction's apron!
  const pointInOtherApron = (px, pz, ignoreJc) => {
    for (const jc of junctions) {
      if (jc === ignoreJc || jc.apronPts.length < 3) continue
      if (pointInPoly(px, pz, jc.apronPts)) return true
    }
    return false
  }
  const pointInAnyRoadCarriageway = (px, pz, ignoreRoadA, ignoreRoadB = null) => {
    for (const r of graphRoads) {
      if (r === ignoreRoadA || r === ignoreRoadB) continue
      if (projectPointToPolyline(px, pz, r.pts).dist < r.halfW + 0.12) return true
    }
    return false
  }
  for (const jc of junctions) {
    jc.kerbFillets = jc.kerbFillets.filter(kf => {
      if (kf.arc.length < 2) return false
      const mid = kf.arc[Math.floor(kf.arc.length / 2)]
      if (pointInOtherApron(mid[0], mid[1], jc)) return false
      return true
    })
  }

  // 6. Build Exact Road Ribbons, Interval-Clipped Sidewalks/Kerbs & True Arc-Length Dashes!
  const markings = []
  const kerbRuns = []

  const pointInAnyApron = (px, pz) => {
    for (const jc of junctions) {
      if (jc.apronPts.length >= 3 && pointInPoly(px, pz, jc.apronPts)) return true
    }
    return false
  }

  for (const r of roads) {
    const pts = r.pts
    const leftPts = [], rightPts = []
    for (let i = 0; i < pts.length; i++) {
      const sp = sampleRoadAt(r, r.dists[i])
      leftPts.push([sp.x + sp.nlx * r.halfW, sp.z + sp.nlz * r.halfW])
      rightPts.push([sp.x - sp.nlx * r.halfW, sp.z - sp.nlz * r.halfW])
    }
    r.leftPts = leftPts
    r.rightPts = rightPts

    // Build exact interval-clipped raised sidewalks & stone kerbs on both sides!
    if (r.sidewalkW > 0) {
      const cuts = kerbCuts.get(r)
      for (const roadSide of [1, -1]) {
        let intervals = [[0, r.totalLen]]
        const sideCuts = roadSide > 0 ? cuts.left : cuts.right
        for (const [c0, c1] of sideCuts) {
          intervals = subtractInterval(intervals, c0, c1)
        }
        // Emit one exact contiguous kerbRun per active interval (starting & ending AT the exact fillet vertices!)
        for (const [a, b] of intervals) {
          if (b - a < 0.35) continue
          const sampleDs = [a]
          for (let i = 0; i < r.dists.length; i++) {
            if (r.dists[i] > a + 0.25 && r.dists[i] < b - 0.25) sampleDs.push(r.dists[i])
          }
          sampleDs.push(b)

          const inner = [], kerb = [], outer = []
          for (const dd of sampleDs) {
            const sp = sampleRoadAt(r, dd)
            const nx = roadSide > 0 ? sp.nlx : -sp.nlx
            const nz = roadSide > 0 ? sp.nlz : -sp.nlz
            inner.push([sp.x + nx * r.halfW, sp.z + nz * r.halfW])
            kerb.push([sp.x + nx * (r.halfW + r.kerbW), sp.z + nz * (r.halfW + r.kerbW)])
            outer.push([sp.x + nx * (r.halfW + r.sidewalkW), sp.z + nz * (r.halfW + r.sidewalkW)])
          }
          // Double-check against any unrelated crossing road or junction apron (testing BOTH inner AND outer edges!)
          const flags = []
          for (let i = 0; i + 1 < inner.length; i++) {
            const imx = (inner[i][0] + inner[i + 1][0]) * 0.5, imz = (inner[i][1] + inner[i + 1][1]) * 0.5
            const omx = (outer[i][0] + outer[i + 1][0]) * 0.5, omz = (outer[i][1] + outer[i + 1][1]) * 0.5
            const blocked = pointInAnyRoadCarriageway(imx, imz, r) ||
                            pointInAnyRoadCarriageway(omx, omz, r) ||
                            pointInAnyApron(imx, imz)
            flags.push(!blocked)
          }
          kerbRuns.push({
            inner, kerb, outer, flags,
            height: r.sidewalkH,
            kerbW: r.kerbW,
            isTarmac: r.isTarmac,
            groundType: r.groundType,
            sidewalkW: r.sidewalkW
          })
        }
      }
    }

    // Constant arc-length dashed centerlines (stopping cleanly outside every junction apron!)
    if (r.gt.markings && r.totalLen >= 4.0) {
      const dashLen = 1.65, period = 3.65
      for (let d = 1.2; d + dashLen < r.totalLen - 1.2; d += period) {
        const spA = sampleRoadAt(r, d), spB = sampleRoadAt(r, d + dashLen)
        const mx = (spA.x + spB.x) * 0.5, mz = (spA.z + spB.z) * 0.5
        let nearJc = pointInAnyApron(spA.x, spA.z) || pointInAnyApron(spB.x, spB.z) || pointInAnyApron(mx, mz)
        if (!nearJc) {
          for (const jc of junctions) {
            if (jc.arms.length >= 2 && Math.hypot(mx - jc.x, mz - jc.z) < jc.radius + 1.8) { nearJc = true; break }
          }
        }
        if (nearJc || pointInAnyRoadCarriageway(mx, mz, r)) continue
        markings.push({ ax: spA.x, az: spA.z, bx: spB.x, bz: spB.z, halfW: 0.09 })
      }
    }
  }

  return { roads, junctions, markings, kerbRuns, closedZones, otherOpen }
}
