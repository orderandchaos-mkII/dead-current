// 2D Illustrator-Style Vector + Townscaper Grid Painting Canvas
// Supports:
//  - Select / Transform / Bezier Handle Editing (V)
//  - Townscaper Building Cell Paint Brush (B) — left-drag paint, right-drag erase, Shift+click raise floor
//  - Room Type Paint Brush (R) — paint/override specific room types inside any building
//  - Wall & Fence Paint Brush (W) — paint any of 14 wall types (straight/snap/polyline)
//  - Illustrator Cubic Bezier Pen Tool (P) — drag tangent handles for organic roads, canals, zones, curved walls
//  - Freehand Vector Brush (F) — sketch winding paths, yards, gardens with smooth simplification
//  - Drag-and-Drop Asset Stamp & Move (A) — all 151 GLBs + 115 StreetKit + 20 Loot Containers + Raid Markers
//  - Live Pathways & Clearance Heatmap Overlay (Cyan safe lanes, Red snag warnings) + Draggable 3D Camera Frustum!
import {
  CELL_SIZE, BUILDING_TYPES, ROOM_TYPES, WALL_TYPES, GROUND_TYPES, MARKER_TYPES
} from './catalogue.js'
import { keyOf, sampleStroke, localToWorld, worldToLocal, clampBuildingOffsetToSidewalk } from './wfc-solver.js'

function distPointToSeg(px, pz, ax, az, bx, bz) {
  const vx = bx - ax, vz = bz - az
  const l2 = vx * vx + vz * vz
  if (l2 < 1e-6) return Math.hypot(px - ax, pz - az)
  const t = Math.max(0, Math.min(1, ((px - ax) * vx + (pz - az) * vz) / l2))
  return Math.hypot(px - (ax + vx * t), pz - (az + vz * t))
}

function simplifyPath(pts, tol = 0.7) {
  if (pts.length <= 2) return pts
  const out = [pts[0]]
  for (let i = 1; i < pts.length - 1; i++) {
    const prev = out[out.length - 1]
    if (Math.hypot(pts[i].x - prev.x, pts[i].z - prev.z) >= tol) out.push(pts[i])
  }
  out.push(pts[pts.length - 1])
  return out
}

export class Canvas2D {
  constructor(canvas, state, callbacks) {
    this.canvas = canvas
    this.ctx = canvas.getContext('2d')
    this.state = state
    this.cb = callbacks

    // View transform (world metres -> screen pixels)
    this.panX = 6 // world x at screen center
    this.panZ = 5 // world z at screen center
    this.zoom = 13 // pixels per metre

    this.pointer = { sx: 0, sy: 0, wx: 0, wz: 0, gx: 0, gz: 0, inside: false }
    this.snapInfo = null // { x, z, label } live magnetic snap indicator
    this.hoverEdge = null // live Door Tool edge highlight
    this.dragging = null // { kind, ... }
    this.activePen = null // in-progress Bezier stroke
    this.activeWall = null // in-progress polyline wall
    this.activeFreehand = null // in-progress freehand stroke
    this.spaceDown = false
    this.cam3d = { x: 26, y: 22, z: 42, yaw: -2.4, pitch: -0.45 }

    this._bindEvents()
    this._startLoop()
  }

  worldToScreen(wx, wz) {
    const w = this.canvas.clientWidth, h = this.canvas.clientHeight
    return [w * 0.5 + (wx - this.panX) * this.zoom, h * 0.5 + (wz - this.panZ) * this.zoom]
  }

  screenToWorld(sx, sy) {
    const w = this.canvas.clientWidth, h = this.canvas.clientHeight
    return [this.panX + (sx - w * 0.5) / this.zoom, this.panZ + (sy - h * 0.5) / this.zoom]
  }

  fitToScene() {
    const { solved } = this.state
    if (!solved?.buildings?.length) {
      this.panX = 0; this.panZ = 0; this.zoom = 14
      return
    }
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const b of solved.buildings) {
      x0 = Math.min(x0, b.bounds.x0); x1 = Math.max(x1, b.bounds.x1)
      z0 = Math.min(z0, b.bounds.z0); z1 = Math.max(z1, b.bounds.z1)
    }
    this.panX = (x0 + x1) * 0.5
    this.panZ = (z0 + z1) * 0.5
    const w = Math.max(300, this.canvas.clientWidth), h = Math.max(300, this.canvas.clientHeight)
    const spanX = Math.max(24, x1 - x0 + 22), spanZ = Math.max(24, z1 - z0 + 22)
    this.zoom = Math.max(1.8, Math.min(24, Math.min(w / spanX, h / spanZ)))
  }

  finishDrafts() {
    if (this.activePen && this.activePen.nodes.length >= 2) {
      this._commitStroke(this.activePen)
    }
    if (this.activeWall && this.activeWall.points.length >= 2) {
      this._commitWall(this.activeWall)
    }
    this.activePen = null
    this.activeWall = null
    this.activeFreehand = null
  }

  _commitStroke(st) {
    if (st.target === 'wall') {
      const wt = WALL_TYPES[this.state.activeWallType]
      this.state.scene.walls.push({
        uid: 'w_' + Date.now().toString(36) + Math.random().toString(36).slice(2, 5),
        kind: 'bezier',
        wallType: this.state.activeWallType,
        nodes: st.nodes,
        closed: Boolean(st.closed)
      })
      this.cb.commitCommand(`Draw ${wt?.label || 'Curved Wall'}`, '╬')
    } else {
      const gt = GROUND_TYPES[this.state.activeGroundType]
      this.state.scene.strokes.push({
        uid: 'st_' + Date.now().toString(36) + Math.random().toString(36).slice(2, 5),
        kind: st.kind,
        groundType: this.state.activeGroundType,
        width: this.state.brushWidth || gt?.width || 6,
        nodes: st.nodes,
        points: st.points,
        closed: Boolean(st.closed)
      })
      this.cb.commitCommand(`Draw ${gt?.label || 'Road'}`, '✒')
    }
    this.cb.onSceneChange()
  }

  _commitWall(w) {
    const wt = WALL_TYPES[this.state.activeWallType]
    const item = {
      uid: 'w_' + Date.now().toString(36) + Math.random().toString(36).slice(2, 5),
      kind: 'poly',
      wallType: this.state.activeWallType,
      points: w.points
    }
    this.state.scene.walls.push(item)
    this.cb.onSelect({ kind: 'wall', uid: item.uid })
    this.cb.commitCommand(`Draw ${wt?.label || 'Wall'}`, '╬')
    this.cb.onSceneChange()
  }

  // Magnetic Edge & Corner Snapping for Walls/Fences (and wall node editing!)
  // Snaps within ~1.4m (or 16 screen px) to building corners, building exterior edges,
  // existing wall endpoints, and existing wall segments so walls butt flush with zero gaps!
  _magneticSnap(wx, wz, shiftKey, excludeWall = null) {
    const snapR = Math.min(1.65, Math.max(0.75, 16 / this.zoom))
    let best = null
    const consider = (x, z, dist, priority, label) => {
      const score = dist - priority * 0.28 // corners & endpoints win over mid-edges!
      if (dist <= snapR && (!best || score < best.score)) {
        best = { x, z, dist, score, label }
      }
    }

    // 1. Building exterior corners & exterior wall edges (supports rotated off-grid buildings!)
    for (const b of this.state.solved?.buildings || []) {
      const wb = b.worldBounds || b.bounds
      if (wx < wb.x0 - snapR - 1 || wx > wb.x1 + snapR + 1 ||
          wz < wb.z0 - snapR - 1 || wz > wb.z1 + snapR + 1) continue
      for (const e of b.exterior.edges) {
        if (e.isParty) continue
        const isH = e.dir.dz !== 0
        const [ax, az] = localToWorld(b, e.wx - (isH ? CELL_SIZE * 0.5 : 0), e.wz - (isH ? 0 : CELL_SIZE * 0.5))
        const [bx, bz] = localToWorld(b, e.wx + (isH ? CELL_SIZE * 0.5 : 0), e.wz + (isH ? 0 : CELL_SIZE * 0.5))
        consider(ax, az, Math.hypot(wx - ax, wz - az), 2, 'Building Corner')
        consider(bx, bz, Math.hypot(wx - bx, wz - bz), 2, 'Building Corner')
        const vx = bx - ax, vz = bz - az, l2 = vx * vx + vz * vz
        const t = Math.max(0, Math.min(1, ((wx - ax) * vx + (wz - az) * vz) / l2))
        const px = ax + vx * t, pz = az + vz * t
        consider(px, pz, Math.hypot(wx - px, wz - pz), 1, 'Building Edge')
      }
    }

    // 2. Existing painted wall endpoints & segments
    for (const w of this.state.scene.walls || []) {
      if (w === excludeWall) continue
      const pts = sampleStroke(w, 2.0)
      for (let i = 0; i < pts.length; i++) {
        const [px, pz] = pts[i]
        consider(px, pz, Math.hypot(wx - px, wz - pz), 2, 'Wall End')
        if (i > 0) {
          const [ax, az] = pts[i - 1], [bx, bz] = pts[i]
          const vx = bx - ax, vz = bz - az, l2 = vx * vx + vz * vz
          if (l2 > 1e-4) {
            const t = Math.max(0, Math.min(1, ((wx - ax) * vx + (wz - az) * vz) / l2))
            const qx = ax + vx * t, qz = az + vz * t
            consider(qx, qz, Math.hypot(wx - qx, wz - qz), 1, 'Wall Edge')
          }
        }
      }
    }

    // 3. Active wall chain start point (to close a fenced yard cleanly!)
    if (this.activeWall?.points?.length >= 3) {
      const p0 = this.activeWall.points[0]
      consider(p0.x, p0.z, Math.hypot(wx - p0.x, wz - p0.z), 3, 'Close Wall')
    }

    if (best) return best
    if (this.state.snapGrid || shiftKey) {
      const step = this.state.snapGrid ? 1.5 : 0.5
      return { x: Math.round(wx / step) * step, z: Math.round(wz / step) * step, label: 'Grid' }
    }
    return { x: wx, z: wz, label: null }
  }

  _snapPoint(wx, wz, shiftKey) {
    const s = this._magneticSnap(wx, wz, shiftKey)
    return [s.x, s.z]
  }

  _getRotateHandleWorld(b) {
    const stem = Math.max(2.2, 22 / this.zoom)
    return localToWorld(b, b.bounds.cx, b.bounds.z0 - stem)
  }

  // Find closest exterior or interior partition edge for the interactive Door Tool (D)
  _findClosestBuildingEdge(wx, wz) {
    const maxD = Math.max(0.9, 14 / this.zoom)
    let best = null
    for (const b of this.state.solved?.buildings || []) {
      const wb = b.worldBounds || b.bounds
      if (wx < wb.x0 - 2 || wx > wb.x1 + 2 || wz < wb.z0 - 2 || wz > wb.z1 + 2) continue
      const [lx, lz] = worldToLocal(b, wx, wz)
      for (const e of b.exterior.edges) {
        if (e.isParty) continue
        const d = Math.hypot(lx - e.wx, lz - e.wz)
        if (d < maxD && (!best || d < best.d)) best = { d, kind: 'ext', edge: e, building: b }
      }
      for (const p of b.partitions || []) {
        const d = Math.hypot(lx - p.wx, lz - p.wz)
        if (d < maxD && (!best || d < best.d)) best = { d, kind: 'int', edge: p, building: b }
      }
    }
    return best
  }

  _hitTest(wx, wz) {
    const tol = Math.max(0.7, 10 / this.zoom)

    // 0. Rotation handle knob of currently selected building (highest priority!)
    const sel = this.state.selection
    if (sel?.kind === 'building') {
      const sb = this.state.solved?.buildings?.find(x => x.baseId === sel.buildingId || x.id === sel.buildingId)
      if (sb) {
        const [hx, hz] = this._getRotateHandleWorld(sb)
        if (Math.hypot(wx - hx, wz - hz) < Math.max(1.2, 14 / this.zoom)) {
          return { kind: 'rotate_building', building: sb }
        }
      }
    }

    // 1. 3D camera icon handle
    if (Math.hypot(wx - this.cam3d.x, wz - this.cam3d.z) < tol * 1.4) {
      return { kind: 'cam3d' }
    }

    // 2. Bezier anchor / control handles of currently selected stroke or wall
    if (sel && (sel.kind === 'stroke' || sel.kind === 'wall')) {
      const arr = sel.kind === 'stroke' ? this.state.scene.strokes : this.state.scene.walls
      const obj = arr.find(o => o.uid === sel.uid)
      if (obj?.kind === 'bezier' && obj.nodes) {
        for (let i = 0; i < obj.nodes.length; i++) {
          const n = obj.nodes[i]
          if (n.in && Math.hypot(wx - n.in.x, wz - n.in.z) < tol) return { kind: 'bezier_handle', obj, nodeIdx: i, side: 'in' }
          if (n.out && Math.hypot(wx - n.out.x, wz - n.out.z) < tol) return { kind: 'bezier_handle', obj, nodeIdx: i, side: 'out' }
          if (Math.hypot(wx - n.x, wz - n.z) < tol) return { kind: 'bezier_node', obj, nodeIdx: i }
        }
      } else if (obj?.points) {
        for (let i = 0; i < obj.points.length; i++) {
          if (Math.hypot(wx - obj.points[i].x, wz - obj.points[i].z) < tol) return { kind: 'poly_node', obj, nodeIdx: i }
        }
        // Edge-midpoint '+' add-vertex handles on closed polygon zones (allows sculpting arbitrary non-rectangular carparks/lots!)
        if (sel.kind === 'stroke' && obj.closed && obj.points.length >= 3) {
          for (let i = 0; i < obj.points.length; i++) {
            const a = obj.points[i], b = obj.points[(i + 1) % obj.points.length]
            const mx = (a.x + b.x) * 0.5, mz = (a.z + b.z) * 0.5
            if (Math.hypot(wx - mx, wz - mz) < tol * 0.9) {
              return { kind: 'poly_add_node', obj, insertIdx: i + 1, x: mx, z: mz }
            }
          }
        }
      }
    }

    // 3. Raid Markers
    for (let i = (this.state.scene.markers || []).length - 1; i >= 0; i--) {
      const m = this.state.scene.markers[i]
      if (Math.hypot(wx - m.x, wz - m.z) < Math.max(1.2, tol)) return { kind: 'marker', uid: m.uid }
    }

    // 4. Dragged Props
    for (let i = (this.state.scene.props || []).length - 1; i >= 0; i--) {
      const p = this.state.scene.props[i]
      const b = p.bounds || [1.2, 1, 1.2]
      const r = Math.max(0.85, Math.hypot(b[0], b[2]) * 0.5 * (p.scale || 1))
      if (Math.hypot(wx - p.x, wz - p.z) < r) return { kind: 'prop', uid: p.uid }
    }

    // 5. Painted Walls
    for (let i = (this.state.scene.walls || []).length - 1; i >= 0; i--) {
      const w = this.state.scene.walls[i]
      const pts = sampleStroke(w, 2.0)
      for (let k = 1; k < pts.length; k++) {
        if (distPointToSeg(wx, wz, pts[k - 1][0], pts[k - 1][1], pts[k][0], pts[k][1]) < Math.max(0.7, tol)) {
          return { kind: 'wall', uid: w.uid }
        }
      }
    }

    // 6. Building Cell (supports arbitrary off-grid rotated & translated buildings!)
    for (let i = (this.state.solved?.buildings || []).length - 1; i >= 0; i--) {
      const b = this.state.solved.buildings[i]
      const wb = b.worldBounds || b.bounds
      if (wx < wb.x0 - 0.5 || wx > wb.x1 + 0.5 || wz < wb.z0 - 0.5 || wz > wb.z1 + 0.5) continue
      const [lx, lz] = worldToLocal(b, wx, wz)
      const lgx = Math.floor(lx / CELL_SIZE), lgz = Math.floor(lz / CELL_SIZE)
      const lk = keyOf(lgx, lgz)
      if (b.cellMap.has(lk)) {
        return { kind: 'building', buildingId: b.baseId, cellKey: lk, gx: lgx, gz: lgz }
      }
    }

    // 7. Vector Ground / Road Strokes (edges + click-inside for closed non-rectangular polygons!)
    for (let i = (this.state.scene.strokes || []).length - 1; i >= 0; i--) {
      const s = this.state.scene.strokes[i]
      const pts = sampleStroke(s, 2.0)
      if (s.closed && pts.length >= 3) {
        let inside = false
        for (let a = 0, b = pts.length - 1; a < pts.length; b = a++) {
          const xi = pts[a][0], zi = pts[a][1], xj = pts[b][0], zj = pts[b][1]
          if (((zi > wz) !== (zj > wz)) && (wx < (xj - xi) * (wz - zi) / ((zj - zi) || 1e-9) + xi)) inside = !inside
        }
        if (inside) return { kind: 'stroke', uid: s.uid }
      }
      const hw = (s.width || GROUND_TYPES[s.groundType]?.width || 5) * 0.5
      for (let k = 1; k < pts.length; k++) {
        if (distPointToSeg(wx, wz, pts[k - 1][0], pts[k - 1][1], pts[k][0], pts[k][1]) < Math.max(hw, tol)) {
          return { kind: 'stroke', uid: s.uid }
        }
      }
    }
    return null
  }

  _paintBuildingCell(gx, gz, erase = false, shiftRaise = false) {
    const k = keyOf(gx, gz)
    const cells = this.state.scene.cells
    if (erase) {
      if (!cells[k]) return false
      if (shiftRaise && (cells[k].floors || 1) > 1) {
        cells[k].floors = (cells[k].floors || 1) - 1
      } else {
        delete cells[k]
      }
      return true
    }

    if (cells[k] && shiftRaise) {
      cells[k].floors = Math.min(6, (cells[k].floors || BUILDING_TYPES[cells[k].type]?.floors || 1) + 1)
      return true
    }

    const type = this.state.activeBuildingType
    const bSpec = BUILDING_TYPES[type] || BUILDING_TYPES.video_store
    // Decide buildingId: merge with adjacent cell of same type unless "New Building per Stroke" is on
    let buildingId = this.dragging?.paintBuildingId
    if (!buildingId) {
      if (this.state.mergeAdjacent) {
        for (const [dx, dz] of [[0, 0], [1, 0], [-1, 0], [0, 1], [0, -1]]) {
          const nb = cells[keyOf(gx + dx, gz + dz)]
          if (nb && nb.type === type) { buildingId = nb.buildingId; break }
        }
      }
      if (!buildingId) {
        buildingId = 'b_' + Date.now().toString(36) + Math.random().toString(36).slice(2, 5)
      }
      if (this.dragging) this.dragging.paintBuildingId = buildingId
    }

    const prev = cells[k]
    if (prev && prev.buildingId === buildingId && prev.type === type) return false
    cells[k] = {
      buildingId,
      type,
      floors: bSpec.floors || 1
    }
    this.cb.onSelect({ kind: 'building', buildingId, cellKey: k, gx, gz })
    return true
  }

  _paintRoomCell(gx, gz) {
    const k = keyOf(gx, gz)
    const c = this.state.scene.cells[k]
    if (!c) return false
    const roomType = this.state.activeRoomType
    if (c.roomOverride === roomType) return false
    c.roomOverride = roomType
    this.cb.onSelect({ kind: 'building', buildingId: c.buildingId, cellKey: k, gx, gz })
    return true
  }

  _bindEvents() {
    const c = this.canvas
    c.addEventListener('contextmenu', e => e.preventDefault())

    // Drag-and-Drop directly from Asset Browser sidebar!
    c.addEventListener('dragover', e => { e.preventDefault(); e.dataTransfer.dropEffect = 'copy' })
    c.addEventListener('drop', e => {
      e.preventDefault()
      const raw = e.dataTransfer.getData('application/x-dc-asset')
      if (!raw) return
      const rect = c.getBoundingClientRect()
      const [wx, wz] = this.screenToWorld(e.clientX - rect.left, e.clientY - rect.top)
      const asset = JSON.parse(raw)
      this.cb.dropAssetAt(asset, wx, wz)
    })

    c.addEventListener('pointerdown', e => {
      c.setPointerCapture(e.pointerId)
      const rect = c.getBoundingClientRect()
      const sx = e.clientX - rect.left, sy = e.clientY - rect.top
      const [wx, wz] = this.screenToWorld(sx, sy)
      const gx = Math.floor(wx / CELL_SIZE), gz = Math.floor(wz / CELL_SIZE)
      this.pointer = { sx, sy, wx, wz, gx, gz, inside: true }

      // Pan with Middle-click or Space+drag
      if (e.button === 1 || this.spaceDown) {
        this.dragging = { kind: 'pan', sx, sy, panX: this.panX, panZ: this.panZ }
        return
      }

      const tool = this.state.tool
      const rightClick = e.button === 2

      if (tool === 'building') {
        const bLbl = BUILDING_TYPES[this.state.activeBuildingType]?.label || 'Building'
        this.cb.beginCommand(rightClick ? 'Erase Building Cells' : (e.shiftKey ? `Raise Floor · ${bLbl}` : `Paint ${bLbl}`), rightClick ? '⌫' : '▦')
        this.dragging = { kind: 'paint_building', erase: rightClick, shift: e.shiftKey, paintBuildingId: null }
        if (this._paintBuildingCell(gx, gz, rightClick, e.shiftKey)) this.cb.onSceneChange()
        return
      }

      if (tool === 'room') {
        const rLbl = ROOM_TYPES[this.state.activeRoomType]?.label || 'Room'
        this.cb.beginCommand(rightClick ? 'Reset Room Override' : `Paint Room · ${rLbl}`, '◫')
        this.dragging = { kind: 'paint_room', erase: rightClick }
        if (rightClick) {
          const cell = this.state.scene.cells[keyOf(gx, gz)]
          if (cell && cell.roomOverride) { delete cell.roomOverride; this.cb.onSceneChange() }
        } else if (this._paintRoomCell(gx, gz)) {
          this.cb.onSceneChange()
        }
        return
      }

      if (tool === 'door') {
        const hitE = this._findClosestBuildingEdge(wx, wz)
        if (!hitE) return
        const { edge } = hitE
        const cellKey = keyOf(edge.gx, edge.gz)
        const cell = this.state.scene.cells[cellKey]
        if (!cell) return
        cell.doorOverrides ||= {}
        const cur = cell.doorOverrides[edge.dir.name] || null
        let cmdLbl = 'Toggle Doorway'
        if (rightClick) {
          delete cell.doorOverrides[edge.dir.name]
          cmdLbl = 'Reset Auto Doorway'
        } else {
          // Cycle: Auto -> Pinned Door -> Sealed Wall -> Auto
          const next = cur === null ? (edge.hasDoor ? 'wall' : 'door') :
                       cur === 'door' ? 'wall' : null
          if (next) cell.doorOverrides[edge.dir.name] = next
          else delete cell.doorOverrides[edge.dir.name]
          cmdLbl = next === 'door' ? 'Add Doorway' : next === 'wall' ? 'Seal Wall' : 'Reset Auto Doorway'
        }
        this.cb.commitCommand(cmdLbl, '🚪')
        this.cb.onSceneChange()
        return
      }

      if (tool === 'wall') {
        if (rightClick) {
          this.finishDrafts()
          return
        }
        const sn = this._magneticSnap(wx, wz, e.shiftKey)
        const px = sn.x, pz = sn.z
        if (!this.activeWall) {
          this.activeWall = { points: [{ x: px, z: pz }] }
        } else {
          const last = this.activeWall.points[this.activeWall.points.length - 1]
          if (Math.hypot(px - last.x, pz - last.z) < 0.35) {
            this.finishDrafts()
          } else {
            this.activeWall.points.push({ x: px, z: pz })
            if (sn.label === 'Close Wall') this.finishDrafts()
          }
        }
        return
      }

      if (tool === 'pen') {
        if (rightClick) {
          this.finishDrafts()
          return
        }
        const [px, pz] = this._snapPoint(wx, wz, e.shiftKey)
        if (!this.activePen) {
          this.activePen = {
            kind: 'bezier',
            target: this.state.penTarget || 'ground',
            nodes: [{ x: px, z: pz, in: { x: px, z: pz }, out: { x: px, z: pz } }],
            closed: false
          }
          this.dragging = { kind: 'pen_handle', nodeIdx: 0 }
        } else {
          // Close polygon if clicking near first anchor
          const first = this.activePen.nodes[0]
          if (this.activePen.nodes.length >= 3 && Math.hypot(px - first.x, pz - first.z) < Math.max(1.0, 12 / this.zoom)) {
            this.activePen.closed = true
            this.finishDrafts()
            return
          }
          const idx = this.activePen.nodes.length
          this.activePen.nodes.push({ x: px, z: pz, in: { x: px, z: pz }, out: { x: px, z: pz } })
          this.dragging = { kind: 'pen_handle', nodeIdx: idx }
        }
        return
      }

      if (tool === 'freehand') {
        if (rightClick) return
        this.activeFreehand = {
          kind: 'poly',
          target: this.state.penTarget || 'ground',
          points: [{ x: wx, z: wz }],
          closed: Boolean(this.state.freehandClosed)
        }
        this.dragging = { kind: 'freehand' }
        return
      }

      if (tool === 'asset') {
        if (rightClick) {
          this.state.stampAsset = null
          this.cb.setTool('select')
          return
        }
        if (this.state.stampAsset) {
          const [px, pz] = this._snapPoint(wx, wz, e.shiftKey)
          this.cb.dropAssetAt(this.state.stampAsset, px, pz)
        }
        return
      }

      if (tool === 'erase') {
        this.cb.beginCommand('Erase Element', '⌫')
        this.dragging = { kind: 'erase' }
        this._eraseAt(wx, wz)
        return
      }

      // SELECT TOOL (V)
      if (rightClick) {
        this.dragging = { kind: 'pan', sx, sy, panX: this.panX, panZ: this.panZ }
        return
      }
      const hit = this._hitTest(wx, wz)
      if (!hit) {
        this.cb.onSelect(null)
        this.dragging = { kind: 'pan', sx, sy, panX: this.panX, panZ: this.panZ }
        return
      }
      if (hit.kind === 'rotate_building') {
        const b = hit.building
        this.cb.beginCommand(`Rotate ${b.type.label}`, '↻')
        this.state.scene.transforms ||= {}
        const tf = this.state.scene.transforms[b.baseId] ||= { angle: b.transform?.angle || 0, ox: b.transform?.ox || 0, oz: b.transform?.oz || 0 }
        this.dragging = { kind: 'rotate_building', building: b, tf, pivX: b.bounds.cx + tf.ox, pivZ: b.bounds.cz + tf.oz }
        return
      }
      if (hit.kind === 'cam3d') {
        this.dragging = { kind: 'drag_cam3d' }
        return
      }
      if (hit.kind === 'poly_add_node') {
        this.cb.beginCommand('Add Zone Corner', '+')
        hit.obj.points.splice(hit.insertIdx, 0, { x: +hit.x.toFixed(2), z: +hit.z.toFixed(2) })
        this.dragging = { kind: 'poly_node', obj: hit.obj, nodeIdx: hit.insertIdx }
        this.cb.onSceneChange()
        return
      }
      if (hit.kind === 'bezier_node' || hit.kind === 'bezier_handle' || hit.kind === 'poly_node') {
        if (hit.kind === 'poly_node' && e.shiftKey && hit.obj.closed && hit.obj.points.length > 3) {
          this.cb.beginCommand('Remove Zone Corner', '−')
          hit.obj.points.splice(hit.nodeIdx, 1)
          this.cb.onSceneChange()
          this.cb.endCommand()
          return
        }
        this.cb.beginCommand(hit.kind === 'poly_node' ? (hit.obj.closed ? 'Reshape Zone' : 'Reshape Wall') : 'Reshape Road Curve', '✒')
        this.dragging = hit
        return
      }
      this.cb.onSelect(hit)
      if (hit.kind === 'building') {
        const b = this.state.solved?.buildings?.find(x => x.baseId === hit.buildingId || x.id === hit.buildingId)
        if (b) {
          this.cb.beginCommand(`Move ${b.type.label}`, '✥')
          this.dragging = {
            kind: 'move_building_pending', building: b, startWx: wx, startWz: wz,
            origOx: this.state.scene.transforms?.[b.baseId]?.ox || 0,
            origOz: this.state.scene.transforms?.[b.baseId]?.oz || 0
          }
        }
      } else if (hit.kind === 'prop') {
        const p = this.state.scene.props.find(x => x.uid === hit.uid)
        if (p) {
          this.cb.beginCommand(`Move ${p.title || p.assetId}`, '✥')
          this.dragging = { kind: 'drag_prop', prop: p, offX: p.x - wx, offZ: p.z - wz }
        }
      } else if (hit.kind === 'marker') {
        const m = this.state.scene.markers.find(x => x.uid === hit.uid)
        if (m) {
          this.cb.beginCommand(`Move ${m.label || m.kind}`, '✥')
          this.dragging = { kind: 'drag_marker', marker: m, offX: m.x - wx, offZ: m.z - wz }
        }
      }
    })

    c.addEventListener('dblclick', () => {
      if (this.state.tool === 'wall' || this.state.tool === 'pen') {
        this.finishDrafts()
      }
    })

    c.addEventListener('pointermove', e => {
      const rect = c.getBoundingClientRect()
      const sx = e.clientX - rect.left, sy = e.clientY - rect.top
      const [wx, wz] = this.screenToWorld(sx, sy)
      const gx = Math.floor(wx / CELL_SIZE), gz = Math.floor(wz / CELL_SIZE)
      this.pointer = { sx, sy, wx, wz, gx, gz, inside: true }
      this.cb.onPointerCoords?.(wx, wz, gx, gz)
      // Update live magnetic snap preview (walls & editing wall points) and Door Tool edge hover
      if (this.state.tool === 'wall' || (this.dragging?.kind === 'poly_node' && this.state.selection?.kind === 'wall')) {
        const sn = this._magneticSnap(wx, wz, e.shiftKey, this.dragging?.obj || null)
        this.snapInfo = sn.label ? sn : null
      } else {
        this.snapInfo = null
      }
      this.hoverEdge = this.state.tool === 'door' ? this._findClosestBuildingEdge(wx, wz) : null

      if (!this.dragging) return
      const d = this.dragging
      if (d.kind === 'pan') {
        this.panX = d.panX - (sx - d.sx) / this.zoom
        this.panZ = d.panZ - (sy - d.sy) / this.zoom
      } else if (d.kind === 'drag_cam3d') {
        this.cb.moveCam3D?.(wx, wz)
      } else if (d.kind === 'paint_building') {
        if (this._paintBuildingCell(gx, gz, d.erase, false)) this.cb.onSceneChange()
      } else if (d.kind === 'paint_room') {
        if (d.erase) {
          const cell = this.state.scene.cells[keyOf(gx, gz)]
          if (cell && cell.roomOverride) { delete cell.roomOverride; this.cb.onSceneChange() }
        } else if (this._paintRoomCell(gx, gz)) {
          this.cb.onSceneChange()
        }
      } else if (d.kind === 'pen_handle' && this.activePen) {
        const n = this.activePen.nodes[d.nodeIdx]
        n.out = { x: wx, z: wz }
        n.in = { x: n.x * 2 - wx, z: n.z * 2 - wz }
      } else if (d.kind === 'freehand' && this.activeFreehand) {
        const last = this.activeFreehand.points[this.activeFreehand.points.length - 1]
        if (Math.hypot(wx - last.x, wz - last.z) >= 0.65) {
          this.activeFreehand.points.push({ x: wx, z: wz })
        }
      } else if (d.kind === 'rotate_building') {
        // Angle from pivot to mouse cursor relative to north (-Z) stem!
        let ang = Math.atan2(-(wx - d.pivX), -(wz - d.pivZ))
        if (e.shiftKey) {
          const step = Math.PI / 12 // 15-degree snap when Shift held!
          ang = Math.round(ang / step) * step
        }
        d.tf.angle = +ang.toFixed(4)
        this.cb.onSceneChange()
      } else if (d.kind === 'move_building_pending') {
        if (Math.hypot(wx - d.startWx, wz - d.startWz) > 0.35) {
          this.state.scene.transforms ||= {}
          const tf = this.state.scene.transforms[d.building.baseId] ||= { angle: d.building.transform?.angle || 0, ox: d.origOx, oz: d.origOz }
          let nx = d.origOx + (wx - d.startWx)
          let nz = d.origOz + (wz - d.startWz)
          if (e.shiftKey) { nx = Math.round(nx * 2) / 2; nz = Math.round(nz * 2) / 2 }
          if (!e.altKey) {
            const cl = clampBuildingOffsetToSidewalk(d.building, nx, nz, this.state.solved?.roadNetwork)
            nx = cl.ox; nz = cl.oz
            this.snapInfo = cl.snapped && cl.hitPt ? { x: cl.hitPt[0], z: cl.hitPt[1], label: 'Sidewalk Edge' } : null
          }
          tf.ox = +nx.toFixed(2); tf.oz = +nz.toFixed(2)
          this.cb.onSceneChange()
        }
      } else if (d.kind === 'drag_prop') {
        const [px, pz] = this._snapPoint(wx + d.offX, wz + d.offZ, e.shiftKey)
        d.prop.x = px; d.prop.z = pz
        this.cb.onSceneChange()
      } else if (d.kind === 'drag_marker') {
        d.marker.x = wx + d.offX; d.marker.z = wz + d.offZ
        this.cb.onSceneChange()
      } else if (d.kind === 'bezier_node') {
        const n = d.obj.nodes[d.nodeIdx]
        const dx = wx - n.x, dz = wz - n.z
        n.x = wx; n.z = wz
        if (n.in) { n.in.x += dx; n.in.z += dz }
        if (n.out) { n.out.x += dx; n.out.z += dz }
        this.cb.onSceneChange()
      } else if (d.kind === 'bezier_handle') {
        const n = d.obj.nodes[d.nodeIdx]
        n[d.side] = { x: wx, z: wz }
        if (!e.altKey) {
          const opp = d.side === 'in' ? 'out' : 'in'
          n[opp] = { x: n.x * 2 - wx, z: n.z * 2 - wz }
        }
        this.cb.onSceneChange()
      } else if (d.kind === 'poly_node') {
        const sn = this.state.selection?.kind === 'wall' ? this._magneticSnap(wx, wz, e.shiftKey, d.obj) : { x: wx, z: wz }
        d.obj.points[d.nodeIdx].x = sn.x
        d.obj.points[d.nodeIdx].z = sn.z
        this.cb.onSceneChange()
      } else if (d.kind === 'erase') {
        this._eraseAt(wx, wz)
      }
    })

    c.addEventListener('pointerup', () => {
      const d = this.dragging
      if (d?.kind === 'freehand' && this.activeFreehand) {
        const pts = simplifyPath(this.activeFreehand.points, 0.9)
        if (pts.length >= 2) {
          this.activeFreehand.points = pts
          this._commitStroke(this.activeFreehand)
        }
        this.activeFreehand = null
      } else if (d?.kind === 'rotate_building') {
        const deg = Math.round(((d.tf.angle || 0) * 180) / Math.PI)
        this.cb.commitPending(`Rotate ${d.building.type.label} (${deg}°)`)
      } else if (d && d.kind !== 'pan' && d.kind !== 'drag_cam3d' && d.kind !== 'pen_handle') {
        this.cb.commitPending()
      }
      this.dragging = null
    })

    c.addEventListener('pointerleave', () => { this.pointer.inside = false })

    c.addEventListener('wheel', e => {
      e.preventDefault()
      const rect = c.getBoundingClientRect()
      const sx = e.clientX - rect.left, sy = e.clientY - rect.top
      const [wx0, wz0] = this.screenToWorld(sx, sy)
      // Smooth damped macOS trackpad & mouse wheel zoom (proportional to deltaY, never runaway!)
      const raw = e.deltaMode === 1 ? e.deltaY * 16 : e.deltaY
      const clamped = Math.max(-60, Math.min(60, raw))
      const factor = Math.exp(-clamped * 0.0020)
      this.zoom = Math.max(0.9, Math.min(72, this.zoom * factor))
      const [wx1, wz1] = this.screenToWorld(sx, sy)
      this.panX += wx0 - wx1
      this.panZ += wz0 - wz1
    }, { passive: false })

    window.addEventListener('keydown', e => {
      if (e.code === 'Space' && e.target.tagName !== 'INPUT') { this.spaceDown = true }
      if (e.key === 'Enter' || e.key === 'Escape') { this.finishDrafts() }
    })
    window.addEventListener('keyup', e => {
      if (e.code === 'Space') this.spaceDown = false
    })
  }

  _eraseAt(wx, wz) {
    const hit = this._hitTest(wx, wz)
    if (!hit || hit.kind === 'cam3d') return
    if (hit.kind === 'building') {
      delete this.state.scene.cells[hit.cellKey]
      this.cb.onSceneChange()
    } else if (hit.kind === 'prop') {
      this.state.scene.props = this.state.scene.props.filter(p => p.uid !== hit.uid)
      this.cb.onSceneChange()
    } else if (hit.kind === 'marker') {
      this.state.scene.markers = this.state.scene.markers.filter(m => m.uid !== hit.uid)
      this.cb.onSceneChange()
    } else if (hit.kind === 'wall') {
      this.state.scene.walls = this.state.scene.walls.filter(w => w.uid !== hit.uid)
      this.cb.onSceneChange()
    } else if (hit.kind === 'stroke') {
      this.state.scene.strokes = this.state.scene.strokes.filter(s => s.uid !== hit.uid)
      this.cb.onSceneChange()
    }
  }

  _startLoop() {
    const tick = () => {
      this._render()
      requestAnimationFrame(tick)
    }
    requestAnimationFrame(tick)
  }

  _render() {
    const c = this.canvas
    const dpr = Math.min(2, window.devicePixelRatio || 1)
    const w = Math.max(1, c.clientWidth), h = Math.max(1, c.clientHeight)
    if (c.width !== Math.floor(w * dpr) || c.height !== Math.floor(h * dpr)) {
      c.width = Math.floor(w * dpr)
      c.height = Math.floor(h * dpr)
    }
    const ctx = this.ctx
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0)

    // Crisp CAD dark slate background
    ctx.fillStyle = '#141821'
    ctx.fillRect(0, 0, w, h)

    const [wxMin, wzMin] = this.screenToWorld(0, 0)
    const [wxMax, wzMax] = this.screenToWorld(w, h)

    // 1. 3m Townscaper modular cell grid + 15m major lines
    if (this.zoom >= 3.5) {
      const gx0 = Math.floor(wxMin / CELL_SIZE), gx1 = Math.ceil(wxMax / CELL_SIZE)
      const gz0 = Math.floor(wzMin / CELL_SIZE), gz1 = Math.ceil(wzMax / CELL_SIZE)
      ctx.lineWidth = 1
      for (let gx = gx0; gx <= gx1; gx++) {
        const [sx] = this.worldToScreen(gx * CELL_SIZE, 0)
        ctx.strokeStyle = gx % 5 === 0 ? 'rgba(130, 165, 200, 0.16)' : 'rgba(130, 165, 200, 0.06)'
        ctx.beginPath(); ctx.moveTo(sx, 0); ctx.lineTo(sx, h); ctx.stroke()
      }
      for (let gz = gz0; gz <= gz1; gz++) {
        const [, sy] = this.worldToScreen(0, gz * CELL_SIZE)
        ctx.strokeStyle = gz % 5 === 0 ? 'rgba(130, 165, 200, 0.16)' : 'rgba(130, 165, 200, 0.06)'
        ctx.beginPath(); ctx.moveTo(0, sy); ctx.lineTo(w, sy); ctx.stroke()
      }
    }

    // Subtle 760m x 418m Dead Current playable district boundary frame (Kestrel / Silt Marsh scale!)
    {
      const [bx0, bz0] = this.worldToScreen(-380, -209)
      const [bx1, bz1] = this.worldToScreen(380, 209)
      ctx.save()
      ctx.strokeStyle = 'rgba(56, 232, 158, 0.22)'
      ctx.lineWidth = 1.5
      ctx.setLineDash([8, 6])
      ctx.strokeRect(bx0, bz0, bx1 - bx0, bz1 - bz0)
      ctx.setLineDash([])
      ctx.font = '600 10px ui-monospace, monospace'
      ctx.fillStyle = 'rgba(56, 232, 158, 0.45)'
      ctx.fillText('PLAYABLE DISTRICT BOUNDS · 760m × 418m (KESTREL / CUSTOMS SCALE)', bx0 + 8, bz0 - 6)
      ctx.restore()
    }

    const { scene, solved, selection } = this.state

    // 2. WFC Road Network, Raised Sidewalks, Smooth Junction Aprons, Stop Lines & Zebra Crossings!
    const roadNet = solved?.roadNetwork
    if (roadNet) {
      // Closed ground zones (water, yards, gardens, cobble squares)
      for (const cz of roadNet.closedZones) {
        if (cz.pts.length < 3) continue
        const isSel = selection?.kind === 'stroke' && selection.uid === cz.stroke.uid
        ctx.save()
        ctx.beginPath()
        cz.pts.forEach(([px, pz], i) => {
          const [sx, sy] = this.worldToScreen(px, pz)
          if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
        })
        ctx.closePath()
        ctx.fillStyle = cz.gt.color
        ctx.fill()
        ctx.strokeStyle = isSel ? '#38e89e' : 'rgba(255,255,255,0.12)'
        ctx.lineWidth = isSel ? 2.5 : 1
        ctx.stroke()
        ctx.restore()
      }
      // Open non-road strokes (open water canals)
      for (const os of roadNet.otherOpen) {
        if (os.pts.length < 2) continue
        ctx.save()
        ctx.beginPath()
        os.pts.forEach(([px, pz], i) => {
          const [sx, sy] = this.worldToScreen(px, pz)
          if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
        })
        ctx.lineCap = 'round'; ctx.lineJoin = 'round'
        ctx.strokeStyle = os.gt.color
        ctx.lineWidth = Math.max(2, os.halfW * 2 * this.zoom)
        ctx.stroke()
        ctx.restore()
      }
      // Raised sidewalks & crisp granite kerbstone rims along ALL roads & paths!
      for (const kr of roadNet.kerbRuns) {
        ctx.fillStyle = kr.isTarmac ? '#515766' : '#585c66'
        ctx.strokeStyle = 'rgba(182, 192, 206, 0.58)'
        ctx.lineWidth = Math.max(1, 0.20 * this.zoom)
        for (let i = 0; i + 1 < kr.inner.length; i++) {
          if (!kr.flags[i]) continue
          const [x0, y0] = this.worldToScreen(kr.inner[i][0], kr.inner[i][1])
          const [x1, y1] = this.worldToScreen(kr.inner[i + 1][0], kr.inner[i + 1][1])
          const [x2, y2] = this.worldToScreen(kr.outer[i + 1][0], kr.outer[i + 1][1])
          const [x3, y3] = this.worldToScreen(kr.outer[i][0], kr.outer[i][1])
          ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x1, y1); ctx.lineTo(x2, y2); ctx.lineTo(x3, y3); ctx.closePath(); ctx.fill()
          // Crisp kerbstone edge highlight
          ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x1, y1); ctx.stroke()
        }
      }
      // Filleted road carriageways
      for (const r of roadNet.roads) {
        const isSel = selection?.kind === 'stroke' && selection.uid === r.stroke.uid
        ctx.save()
        ctx.beginPath()
        r.pts.forEach(([px, pz], i) => {
          const [sx, sy] = this.worldToScreen(px, pz)
          if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
        })
        ctx.lineCap = 'round'; ctx.lineJoin = 'round'
        ctx.strokeStyle = r.gt.color
        ctx.lineWidth = Math.max(2, r.halfW * 2 * this.zoom)
        ctx.stroke()
        if (isSel) {
          ctx.strokeStyle = '#38e89e'; ctx.lineWidth = 2; ctx.stroke()
        }
        ctx.restore()
      }
      // Unified Junction Aprons + Rounded Kerb Fillets + Stop Bars + Zebra Crossings!
      for (const jc of roadNet.junctions) {
        if (jc.apronPts.length >= 3) {
          ctx.save()
          ctx.beginPath()
          jc.apronPts.forEach(([px, pz], i) => {
            const [sx, sy] = this.worldToScreen(px, pz)
            if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
          })
          ctx.closePath()
          const jcRgb = jc.rgb
          ctx.fillStyle = jcRgb
            ? `rgb(${Math.round(jcRgb[0] * 255)}, ${Math.round(jcRgb[1] * 255)}, ${Math.round(jcRgb[2] * 255)})`
            : (jc.hasTarmac ? GROUND_TYPES.road_tarmac.color : GROUND_TYPES.alley_lane.color)
          ctx.fill()
          // Full-width wrapped corner sidewalks + crisp corner kerb fillet arcs!
          for (const kf of jc.kerbFillets) {
            if (kf.outerArc && kf.outerArc.length === kf.arc.length) {
              ctx.fillStyle = kf.isTarmac ? '#4b505c' : '#565a63'
              ctx.beginPath()
              kf.arc.forEach(([px, pz], i) => {
                const [sx, sy] = this.worldToScreen(px, pz)
                if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
              })
              for (let i = kf.outerArc.length - 1; i >= 0; i--) {
                const [sx, sy] = this.worldToScreen(kf.outerArc[i][0], kf.outerArc[i][1])
                ctx.lineTo(sx, sy)
              }
              ctx.closePath()
              ctx.fill()
            }
            ctx.strokeStyle = 'rgba(155, 165, 180, 0.62)'
            ctx.lineWidth = Math.max(1.2, 0.22 * this.zoom)
            ctx.beginPath()
            kf.arc.forEach(([px, pz], i) => {
              const [sx, sy] = this.worldToScreen(px, pz)
              if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
            })
            ctx.stroke()
          }
          // Stop / Give-way bars
          ctx.strokeStyle = 'rgba(235, 232, 210, 0.72)'
          ctx.lineWidth = Math.max(1.2, 0.24 * this.zoom)
          for (const sb of jc.stopBars) {
            const nx = -sb.dz, nz = sb.dx
            const [ax, ay] = this.worldToScreen(sb.cx - nx * sb.halfW, sb.cz - nz * sb.halfW)
            const [bx, by] = this.worldToScreen(sb.cx + nx * sb.halfW, sb.cz + nz * sb.halfW)
            if (sb.dashed) ctx.setLineDash([3, 3])
            ctx.beginPath(); ctx.moveTo(ax, ay); ctx.lineTo(bx, by); ctx.stroke()
            ctx.setLineDash([])
          }
          // Zebra crossings
          if (this.zoom >= 3.2) {
            ctx.strokeStyle = 'rgba(235, 232, 210, 0.65)'
            ctx.lineWidth = Math.max(1, 0.34 * this.zoom)
            for (const zc of jc.crossings) {
              const nx = -zc.dz, nz = zc.dx
              const n = Math.max(4, Math.floor((zc.halfW * 2) / 0.9))
              for (let k = 0; k < n; k++) {
                const u = -zc.halfW + ((k + 0.5) / n) * zc.halfW * 2
                const [ax, ay] = this.worldToScreen(zc.cx + nx * u - zc.dx * 0.75, zc.cz + nz * u - zc.dz * 0.75)
                const [bx, by] = this.worldToScreen(zc.cx + nx * u + zc.dx * 0.75, zc.cz + nz * u + zc.dz * 0.75)
                ctx.beginPath(); ctx.moveTo(ax, ay); ctx.lineTo(bx, by); ctx.stroke()
              }
            }
          }
          ctx.restore()
        }
      }
      // Constant Arc-Length Dashed Centerlines (strictly stopping before junctions!)
      ctx.save()
      ctx.strokeStyle = 'rgba(235, 232, 210, 0.50)'
      ctx.lineWidth = Math.max(1, 0.16 * this.zoom)
      for (const mk of roadNet.markings) {
        const [ax, ay] = this.worldToScreen(mk.ax, mk.az)
        const [bx, by] = this.worldToScreen(mk.bx, mk.bz)
        ctx.beginPath(); ctx.moveTo(ax, ay); ctx.lineTo(bx, by); ctx.stroke()
      }
      ctx.restore()
    }

    // 2B. Urban Context WFC Ground Markings (Car Park Bays & Wheel Stops!)
    const urban = solved?.urban
    if (urban?.bayLines?.length && this.zoom >= 2.2) {
      ctx.save()
      ctx.strokeStyle = 'rgba(232, 236, 244, 0.72)'
      ctx.lineWidth = Math.max(1, 0.13 * this.zoom)
      for (const bl of urban.bayLines) {
        const [ax, ay] = this.worldToScreen(bl.ax, bl.az)
        const [bx, by] = this.worldToScreen(bl.bx, bl.bz)
        ctx.beginPath(); ctx.moveTo(ax, ay); ctx.lineTo(bx, by); ctx.stroke()
      }
      ctx.restore()
    }

    // 2E. Gas Station Forecourt IN / OUT Dropped-Kerb Crossover Lanes on 2D Plan!
    if (urban?.forecourtCrossovers?.length) {
      for (const co of urban.forecourtCrossovers) {
        const [sx, sy] = this.worldToScreen(co.cx, co.cz)
        ctx.save()
        ctx.translate(sx, sy)
        ctx.rotate(-co.angle)
        const wPx = co.width * this.zoom, dPx = co.depth * this.zoom
        ctx.fillStyle = '#252933'
        ctx.fillRect(-wPx * 0.5, -dPx * 0.5, wPx, dPx)
        // Granite dropped-kerb side cheeks
        ctx.strokeStyle = '#9aa2b2'
        ctx.lineWidth = Math.max(1.5, 0.22 * this.zoom)
        ctx.beginPath()
        ctx.moveTo(-wPx * 0.5, -dPx * 0.5); ctx.lineTo(-wPx * 0.5, dPx * 0.5)
        ctx.moveTo(wPx * 0.5, -dPx * 0.5); ctx.lineTo(wPx * 0.5, dPx * 0.5)
        ctx.stroke()
        // Yellow threshold keep-clear strip on road lip
        ctx.strokeStyle = '#ffd166'
        ctx.lineWidth = Math.max(1.4, 0.16 * this.zoom)
        ctx.beginPath(); ctx.moveTo(-wPx * 0.45, -dPx * 0.46); ctx.lineTo(wPx * 0.45, -dPx * 0.46); ctx.stroke()
        // White IN/OUT directional chevron arrow
        if (this.zoom >= 3.5) {
          const dir = co.isIn ? 1 : -1
          const aLen = Math.min(dPx * 0.34, 1.1 * this.zoom)
          ctx.strokeStyle = '#eef4fc'
          ctx.lineWidth = Math.max(1.4, 0.16 * this.zoom)
          ctx.beginPath()
          ctx.moveTo(0, -dir * aLen); ctx.lineTo(0, dir * aLen)
          ctx.moveTo(-aLen * 0.55, dir * aLen * 0.32); ctx.lineTo(0, dir * aLen); ctx.lineTo(aLen * 0.55, dir * aLen * 0.32)
          ctx.stroke()
        }
        ctx.restore()
      }
    }

    // 3. Solved Buildings: Rooms, Pathways Heatmap, Furniture, Walls & Doors! (Supports Off-Grid Rotation!)
    for (const b of solved?.buildings || []) {
      const wb = b.worldBounds || b.bounds
      if (wb.x1 < wxMin - 8 || wb.x0 > wxMax + 8 ||
          wb.z1 < wzMin - 8 || wb.z0 > wzMax + 8) continue
      const isSelB = selection?.kind === 'building' && selection.buildingId === b.baseId
      const tf = b.transform

      ctx.save()
      if (tf && (tf.angle || tf.ox || tf.oz)) {
        const [pivSx, pivSy] = this.worldToScreen(tf.cx + tf.ox, tf.cz + tf.oz)
        const [locSx, locSy] = this.worldToScreen(tf.cx, tf.cz)
        ctx.translate(pivSx, pivSy)
        ctx.rotate(-tf.angle)
        ctx.translate(-locSx, -locSy)
      }

      // Draw each cell tinted by its Room Type (in Interior/Pathway view) or Building Type
      for (const c of b.cells) {
        const [sx, sy] = this.worldToScreen(c.gx * CELL_SIZE, c.gz * CELL_SIZE)
        const pxSize = CELL_SIZE * this.zoom
        if (b.type.nonAccessible) {
          // Sealed non-accessible filler: muted solid fill + crisp architectural diagonal cross-hatch!
          ctx.fillStyle = 'rgba(72, 78, 92, 0.58)'
          ctx.fillRect(sx, sy, pxSize, pxSize)
          ctx.strokeStyle = 'rgba(175, 185, 202, 0.28)'
          ctx.lineWidth = 1
          ctx.beginPath()
          ctx.moveTo(sx, sy + pxSize); ctx.lineTo(sx + pxSize, sy)
          ctx.moveTo(sx, sy + pxSize * 0.5); ctx.lineTo(sx + pxSize * 0.5, sy)
          ctx.moveTo(sx + pxSize * 0.5, sy + pxSize); ctx.lineTo(sx + pxSize, sy + pxSize * 0.5)
          ctx.stroke()
        } else {
          const roomSpec = ROOM_TYPES[c.roomType] || ROOM_TYPES.shopfront
          ctx.fillStyle = this.state.showPathways ? roomSpec.color + '33' : b.type.color + '4d'
          ctx.fillRect(sx, sy, pxSize, pxSize)
        }
        if (selection?.cellKey === c.key) {
          ctx.strokeStyle = '#ffffff'
          ctx.lineWidth = 2
          ctx.strokeRect(sx + 1, sy + 1, pxSize - 2, pxSize - 2)
        }
      }

      // LIVE PATHWAYS & CLEARANCE OVERLAY!
      if (this.state.showPathways && b.diagnostics) {
        const diag = b.diagnostics
        const stepPx = diag.step * this.zoom
        if (stepPx >= 1.2) {
          ctx.fillStyle = 'rgba(46, 224, 212, 0.28)'
          for (let rz = 0; rz < diag.rows; rz++) {
            for (let rx = 0; rx < diag.cols; rx++) {
              if (diag.nav[rz * diag.cols + rx] === 3) {
                const [sx, sy] = this.worldToScreen(diag.ox + rx * diag.step, diag.oz + rz * diag.step)
                ctx.fillRect(sx, sy, stepPx + 0.5, stepPx + 0.5)
              }
            }
          }
        }
        // Spine centerlines
        ctx.strokeStyle = '#32f0e3'
        ctx.lineWidth = Math.max(1.5, 0.14 * this.zoom)
        ctx.setLineDash([4, 3])
        for (const path of diag.spinePaths || []) {
          ctx.beginPath()
          path.forEach(([px, pz], i) => {
            const [sx, sy] = this.worldToScreen(px, pz)
            if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
          })
          ctx.stroke()
        }
        ctx.setLineDash([])
      }

      // Solved Interior Furniture Footprints
      if (this.zoom >= 5) {
        for (const item of b.items || []) {
          const [sx, sy] = this.worldToScreen(item.cx, item.cz)
          ctx.save()
          ctx.translate(sx, sy)
          ctx.rotate(-item.angle)
          const rw = item.localW * this.zoom, rd = item.localD * this.zoom
          ctx.fillStyle = item.loot ? 'rgba(247, 178, 66, 0.72)' : 'rgba(195, 212, 232, 0.55)'
          ctx.strokeStyle = 'rgba(15, 20, 30, 0.85)'
          ctx.lineWidth = 1
          ctx.fillRect(-rw * 0.5, -rd * 0.5, rw, rd)
          ctx.strokeRect(-rw * 0.5, -rd * 0.5, rw, rd)
          ctx.restore()
        }
      }

      // Interior Partition Walls & Carved Doorways
      for (const p of b.partitions || []) {
        const isH = p.dir.dz !== 0
        const hw = isH ? CELL_SIZE * 0.5 : 0, hd = isH ? 0 : CELL_SIZE * 0.5
        const [x0, y0] = this.worldToScreen(p.wx - hw, p.wz - hd)
        const [x1, y1] = this.worldToScreen(p.wx + hw, p.wz + hd)
        ctx.strokeStyle = 'rgba(230, 224, 200, 0.75)'
        ctx.lineWidth = Math.max(1.5, 0.16 * this.zoom)
        if (p.hasDoor) {
          const frac = (CELL_SIZE - p.doorWidth) * 0.5 / CELL_SIZE
          ctx.beginPath()
          ctx.moveTo(x0, y0); ctx.lineTo(x0 + (x1 - x0) * frac, y0 + (y1 - y0) * frac)
          ctx.moveTo(x1, y1); ctx.lineTo(x1 - (x1 - x0) * frac, y1 - (y1 - y0) * frac)
          ctx.stroke()
        } else {
          ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x1, y1); ctx.stroke()
        }
      }

      // Exterior WFC Perimeter Walls, Doors, Shopfronts, Railings & Stairs
      for (const e of b.exterior.edges) {
        const isH = e.dir.dz !== 0
        const hw = isH ? CELL_SIZE * 0.5 : 0, hd = isH ? 0 : CELL_SIZE * 0.5
        const [x0, y0] = this.worldToScreen(e.wx - hw, e.wz - hd)
        const [x1, y1] = this.worldToScreen(e.wx + hw, e.wz + hd)

        if (b.structure) {
          if (e.touchesBuilding && !e.connectsBuilding) continue
          if (e.hasRailing) {
            // Crisp architectural railing line (gold industrial / cream timber balustrade / cyan iron)
            ctx.save()
            ctx.lineWidth = Math.max(2, 0.18 * this.zoom)
            ctx.strokeStyle = isSelB ? '#42f5a7' :
              b.structure.kind === 'gangway' ? '#f5c443' :
              b.structure.kind === 'porch' ? '#e8dcc8' : '#7fd1ff'
            ctx.setLineDash([4, 2])
            ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x1, y1); ctx.stroke()
            ctx.setLineDash([])
            ctx.restore()
          } else if (e.hasSteps || e.hasStairs) {
            // Draw crisp architectural stair tread symbol extending outward!
            const runM = e.hasStairs ? Math.max(1.8, b.structure.elevY * 1.15) : 0.72
            const sw = (e.hasStairs ? 1.65 : 1.9) * 0.5
            const tx = e.dir.dz, tz = -e.dir.dx
            const steps = e.hasStairs ? 6 : 3
            ctx.save()
            ctx.strokeStyle = b.structure.kind === 'gangway' ? '#f5c443' : '#e8dcc8'
            ctx.lineWidth = Math.max(1.2, 0.10 * this.zoom)
            for (let si = 0; si <= steps; si++) {
              const d = (si / steps) * runM
              const [sa, sb] = this.worldToScreen(e.wx + e.dir.dx * d - tx * sw, e.wz + e.dir.dz * d - tz * sw)
              const [sc, sd] = this.worldToScreen(e.wx + e.dir.dx * d + tx * sw, e.wz + e.dir.dz * d + tz * sw)
              ctx.beginPath(); ctx.moveTo(sa, sb); ctx.lineTo(sc, sd); ctx.stroke()
            }
            // Stair side stringers
            for (const sgn of [-1, 1]) {
              const [sa, sb] = this.worldToScreen(e.wx + sgn * tx * sw, e.wz + sgn * tz * sw)
              const [sc, sd] = this.worldToScreen(e.wx + e.dir.dx * runM + sgn * tx * sw, e.wz + e.dir.dz * runM + sgn * tz * sw)
              ctx.beginPath(); ctx.moveTo(sa, sb); ctx.lineTo(sc, sd); ctx.stroke()
            }
            ctx.restore()
          } else if (b.structure.kind === 'overhang') {
            // Dashed overhang roofline footprint
            ctx.save()
            ctx.lineWidth = Math.max(1.8, 0.16 * this.zoom)
            ctx.strokeStyle = isSelB ? '#42f5a7' : '#8ec5ed'
            ctx.setLineDash([6, 4])
            ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x1, y1); ctx.stroke()
            ctx.setLineDash([])
            ctx.restore()
          } else if (e.connectsBuilding) {
            const [mx, my] = this.worldToScreen(e.wx, e.wz)
            ctx.fillStyle = '#f5c443'
            ctx.beginPath(); ctx.arc(mx, my, Math.max(2.5, 0.22 * this.zoom), 0, Math.PI * 2); ctx.fill()
          }
          continue
        }

        ctx.lineWidth = Math.max(2, 0.28 * this.zoom)
        ctx.strokeStyle = isSelB ? '#42f5a7' :
          e.module === 'party_wall' ? '#99a3b3' :
          e.module === 'shopfront_window' ? '#54d0ff' :
          e.module === 'roller_shutter' ? '#f08b46' : b.type.color
        if (e.hasDoor) {
          const frac = (CELL_SIZE - (e.doorWidth || 2.1)) * 0.5 / CELL_SIZE
          ctx.beginPath()
          ctx.moveTo(x0, y0); ctx.lineTo(x0 + (x1 - x0) * frac, y0 + (y1 - y0) * frac)
          ctx.moveTo(x1, y1); ctx.lineTo(x1 - (x1 - x0) * frac, y1 - (y1 - y0) * frac)
          ctx.stroke()
          // Bright doorway threshold tick
          const [mx, my] = this.worldToScreen(e.wx, e.wz)
          ctx.fillStyle = '#38e89e'
          ctx.beginPath(); ctx.arc(mx, my, Math.max(2.5, 0.22 * this.zoom), 0, Math.PI * 2); ctx.fill()
          // Draw automatic porch projection outline + 2 outer pillars!
          if (e.hasAutoPorch || e.module === 'chapel_porch') {
            const pD = e.module === 'chapel_porch' ? 1.48 : 1.38
            const pHalf = 1.38
            const tx = e.dir.dz, tz = -e.dir.dx
            const [pa, pb] = this.worldToScreen(e.wx - tx * pHalf, e.wz - tz * pHalf)
            const [pc, pd] = this.worldToScreen(e.wx - tx * pHalf + e.dir.dx * pD, e.wz - tz * pHalf + e.dir.dz * pD)
            const [pe, pf] = this.worldToScreen(e.wx + tx * pHalf + e.dir.dx * pD, e.wz + tz * pHalf + e.dir.dz * pD)
            const [pg, ph] = this.worldToScreen(e.wx + tx * pHalf, e.wz + tz * pHalf)
            ctx.save()
            ctx.strokeStyle = '#e8dcc8'
            ctx.lineWidth = Math.max(1.2, 0.12 * this.zoom)
            ctx.beginPath(); ctx.moveTo(pa, pb); ctx.lineTo(pc, pd); ctx.lineTo(pe, pf); ctx.lineTo(pg, ph); ctx.stroke()
            ctx.fillStyle = '#ffffff'
            const pr = Math.max(2, 0.18 * this.zoom)
            ctx.fillRect(pc - pr, pd - pr, pr * 2, pr * 2)
            ctx.fillRect(pe - pr, pf - pr, pr * 2, pr * 2)
            ctx.restore()
          }
        } else {
          ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x1, y1); ctx.stroke()
        }
      }

      // Draw Gas Station Forecourt Canopy, 4 Columns, Concrete Pump Island & Fuel Pumps on 2D Plan!
      if (b.forecourt) {
        const fc = b.forecourt
        const [fcx, fcy] = this.worldToScreen(fc.cx, fc.cz)
        ctx.save()
        ctx.translate(fcx, fcy)
        ctx.rotate(-fc.theta)
        const cwPx = fc.cw * this.zoom, cdPx = fc.cd * this.zoom
        // Translucent canopy footprint + neon rose fascia outline
        ctx.fillStyle = 'rgba(240, 210, 175, 0.14)'
        ctx.strokeStyle = isSelB ? '#42f5a7' : '#ff6b9d'
        ctx.lineWidth = Math.max(1.8, 0.18 * this.zoom)
        ctx.setLineDash([6, 4])
        ctx.fillRect(-cwPx * 0.5, -cdPx * 0.5, cwPx, cdPx)
        ctx.strokeRect(-cwPx * 0.5, -cdPx * 0.5, cwPx, cdPx)
        ctx.setLineDash([])
        // Concrete pump island
        const iwPx = fc.islandW * this.zoom, idPx = fc.islandD * this.zoom
        ctx.fillStyle = 'rgba(130, 146, 165, 0.45)'
        ctx.strokeStyle = '#ffd166'
        ctx.lineWidth = 1.2
        ctx.fillRect(-iwPx * 0.5, -idPx * 0.5, iwPx, idPx)
        ctx.strokeRect(-iwPx * 0.5, -idPx * 0.5, iwPx, idPx)
        ctx.restore()
        // 4 grounded H-column footings
        const cr = Math.max(2.5, 0.22 * this.zoom)
        for (const [cx2, cz2] of fc.columns) {
          const [sx, sy] = this.worldToScreen(cx2, cz2)
          ctx.fillStyle = '#e8eef5'
          ctx.strokeStyle = '#0f141e'
          ctx.lineWidth = 1
          ctx.fillRect(sx - cr, sy - cr, cr * 2, cr * 2)
          ctx.strokeRect(sx - cr, sy - cr, cr * 2, cr * 2)
        }
        // Fuel pumps
        const pr = Math.max(3, 0.34 * this.zoom)
        for (const [px2, pz2] of fc.pumps) {
          const [sx, sy] = this.worldToScreen(px2, pz2)
          ctx.fillStyle = '#38e89e'
          ctx.strokeStyle = '#0f141e'
          ctx.lineWidth = 1.2
          ctx.fillRect(sx - pr, sy - pr * 0.7, pr * 2, pr * 1.4)
          ctx.strokeRect(sx - pr, sy - pr * 0.7, pr * 2, pr * 1.4)
        }
        if (this.zoom >= 6) {
          ctx.font = '600 9px ui-monospace, monospace'
          ctx.textAlign = 'center'
          ctx.fillStyle = 'rgba(255, 190, 160, 0.85)'
          ctx.fillText('FORECOURT CANOPY', fcx, fcy - cdPx * 0.5 - 4)
        }
      }

      // Draw grounded structural pillar squares on Porches, Overhangs & Gangways!
      if (b.structure?.pillars?.length && this.zoom >= 4.5) {
        const pr = Math.max(2.5, 0.22 * this.zoom)
        for (const p of b.structure.pillars) {
          const [px, py] = this.worldToScreen(p.wx, p.wz)
          ctx.fillStyle = p.grounded
            ? (b.structure.kind === 'gangway' ? '#f5c443' : b.structure.kind === 'overhang' ? '#ffffff' : '#e8dcc8')
            : '#ff7096'
          ctx.strokeStyle = '#0e131c'
          ctx.lineWidth = 1
          ctx.fillRect(px - pr, py - pr, pr * 2, pr * 2)
          ctx.strokeRect(px - pr, py - pr, pr * 2, pr * 2)
        }
      }

      // Building + Room labels
      if (this.zoom >= 5) {
        const labelZ = (b.structure && b.bounds.w <= CELL_SIZE * 1.1) ? b.bounds.cz : (b.bounds.z0 - 0.65)
        const [bx, by] = this.worldToScreen(b.bounds.cx, labelZ)
        const extra = b.structure?.kind === 'gangway'
          ? ` · +${b.structure.elevY.toFixed(1)}m`
          : b.type.nonAccessible ? ` · SEALED ${b.style.maxFloors}F`
          : b.style.maxFloors > 1 ? ` · ${b.style.maxFloors}F` : ''
        const label = `${b.type.label}${extra}`
        ctx.font = '600 10px system-ui, -apple-system, sans-serif'
        ctx.textAlign = 'center'
        const tw = ctx.measureText(label).width + 10
        ctx.fillStyle = isSelB ? 'rgba(20, 48, 38, 0.9)' : 'rgba(13, 17, 26, 0.82)'
        ctx.fillRect(bx - tw * 0.5, by - 10, tw, 14)
        ctx.fillStyle = isSelB ? '#42f5a7' : '#e6eef7'
        ctx.fillText(label, bx, by + 1)
      }
      if (this.zoom >= 9) {
        ctx.font = '600 10px ui-monospace, monospace'
        ctx.textAlign = 'center'
        for (const r of b.rooms) {
          const [rx, ry] = this.worldToScreen(r.bounds.cx, r.bounds.cz)
          ctx.fillStyle = 'rgba(15, 19, 28, 0.72)'
          const tw = ctx.measureText(r.spec.label).width + 8
          ctx.fillRect(rx - tw * 0.5, ry - 7, tw, 14)
          ctx.fillStyle = r.spec.color
          ctx.fillText(r.spec.label, rx, ry + 3)
        }
      }

      // RED SNAG / CLEARANCE VIOLATION WARNINGS!
      if (b.diagnostics?.snagViolations?.length) {
        for (const v of b.diagnostics.snagViolations) {
          const [ax, ay] = this.worldToScreen(v.ax, v.az)
          const [bx, by] = this.worldToScreen(v.bx, v.bz)
          ctx.strokeStyle = '#ff3860'
          ctx.lineWidth = 2.5
          ctx.beginPath(); ctx.moveTo(ax, ay); ctx.lineTo(bx, by); ctx.stroke()
          ctx.fillStyle = '#ff3860'
          ctx.beginPath(); ctx.arc(ax, ay, 5, 0, Math.PI * 2); ctx.fill()
          ctx.font = '700 10px system-ui, sans-serif'
          ctx.fillText(v.reason, ax, ay - 9)
        }
      }

      ctx.restore() // End off-grid building rotation transform!

      // Draw upright Rotation Handle Gizmo & Angle Badge when building is selected!
      if (isSelB && this.state.tool === 'select') {
        const [ox, oz] = localToWorld(b, b.bounds.cx, b.bounds.z0)
        const [hx, hz] = this._getRotateHandleWorld(b)
        const [osx, osy] = this.worldToScreen(ox, oz)
        const [hsx, hsy] = this.worldToScreen(hx, hz)
        ctx.save()
        ctx.strokeStyle = '#38e89e'
        ctx.lineWidth = 2
        ctx.beginPath(); ctx.moveTo(osx, osy); ctx.lineTo(hsx, hsy); ctx.stroke()
        ctx.fillStyle = '#0e1621'
        ctx.strokeStyle = '#38e89e'
        ctx.lineWidth = 2.2
        ctx.beginPath(); ctx.arc(hsx, hsy, 7, 0, Math.PI * 2); ctx.fill(); ctx.stroke()
        ctx.fillStyle = '#38e89e'
        ctx.beginPath(); ctx.arc(hsx, hsy, 2.5, 0, Math.PI * 2); ctx.fill()
        const deg = Math.round(((b.transform?.angle || 0) * 180) / Math.PI)
        ctx.font = '700 10px ui-monospace, monospace'
        ctx.textAlign = 'center'
        ctx.fillStyle = '#38e89e'
        ctx.fillText(`↻ ${deg >= 0 ? '+' : ''}${deg}°`, hsx, hsy - 12)
        ctx.restore()
      }
    }

    // 4. Painted Custom Walls & Fences
    for (const wall of scene.walls || []) {
      const spec = WALL_TYPES[wall.wallType] || WALL_TYPES.brick_wall
      const pts = sampleStroke(wall, 1.5)
      if (pts.length < 2) continue
      const isSel = selection?.kind === 'wall' && selection.uid === wall.uid
      ctx.save()
      ctx.beginPath()
      pts.forEach(([px, pz], i) => {
        const [sx, sy] = this.worldToScreen(px, pz)
        if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
      })
      ctx.lineCap = 'round'; ctx.lineJoin = 'round'
      ctx.strokeStyle = isSel ? '#42f5a7' : spec.swatch
      ctx.lineWidth = Math.max(3, (spec.thickness + 0.12) * this.zoom)
      if (spec.mesh || spec.railingStyle) ctx.setLineDash([4, 3])
      if (spec.gate || spec.gateStyle) ctx.setLineDash([7, 4])
      ctx.stroke()
      ctx.setLineDash([])
      ctx.restore()
    }

    // 4B. Urban Context WFC Auto-Walls (Street-Lining Walls w/ Old Gates + Carpark/Yard/Plaza/Garden Fences!)
    if (urban?.autoWalls?.length) {
      for (const aw of urban.autoWalls) {
        const spec = WALL_TYPES[aw.wallType] || WALL_TYPES.brick_wall
        const [ax, ay] = this.worldToScreen(aw.ax, aw.az)
        const [bx, by] = this.worldToScreen(aw.bx, aw.bz)
        ctx.save()
        ctx.lineCap = 'round'
        ctx.strokeStyle = spec.swatch
        ctx.lineWidth = Math.max(2.2, (spec.thickness + 0.12) * this.zoom)
        if (spec.mesh || spec.railingStyle) ctx.setLineDash([4, 3])
        if (spec.gate || spec.gateStyle) {
          ctx.strokeStyle = '#ffce5c'
          ctx.setLineDash([6, 3])
        }
        ctx.beginPath(); ctx.moveTo(ax, ay); ctx.lineTo(bx, by); ctx.stroke()
        ctx.setLineDash([])
        ctx.restore()
      }
    }

    // 4C. Urban Context WFC Auto-Props (Street-Parked Cars, Car Park Cars, Plaza Trees/Benches, Yard Skips!)
    if (urban?.autoProps?.length) {
      for (const ap of urban.autoProps) {
        const [sx, sy] = this.worldToScreen(ap.x, ap.z)
        const b = ap.bounds || [1.8, 1.5, 4.2]
        const sc = ap.scale || 1
        ctx.save()
        ctx.translate(sx, sy)
        ctx.rotate(-(ap.angle || 0))
        const isCar = ap.kind === 'street_car' || ap.kind === 'carpark_car' || ap.assetId === 'truck' || ap.assetId === 'van'
        const isTree = ap.assetId === 'ash' || ap.assetId === 'wind-pine'
        if (isTree) {
          const r = Math.max(4, Math.max(b[0], b[2]) * 0.42 * sc * this.zoom)
          ctx.fillStyle = 'rgba(72, 168, 118, 0.55)'
          ctx.strokeStyle = 'rgba(30, 62, 46, 0.9)'
          ctx.lineWidth = 1
          ctx.beginPath(); ctx.arc(0, 0, r, 0, Math.PI * 2); ctx.fill(); ctx.stroke()
        } else {
          const rw = Math.max(5, b[0] * sc * this.zoom), rd = Math.max(5, b[2] * sc * this.zoom)
          ctx.fillStyle = isCar ? 'rgba(130, 186, 245, 0.68)' : 'rgba(105, 198, 168, 0.65)'
          ctx.strokeStyle = 'rgba(14, 18, 26, 0.9)'
          ctx.lineWidth = 1
          ctx.fillRect(-rw * 0.5, -rd * 0.5, rw, rd)
          ctx.strokeRect(-rw * 0.5, -rd * 0.5, rw, rd)
          if (isCar && rw >= 6) {
            // Crisp windshield notch so parked cars read instantaneously on the 2D tactical plan!
            ctx.fillStyle = 'rgba(20, 32, 48, 0.72)'
            ctx.fillRect(-rw * 0.36, -rd * 0.24, rw * 0.72, rd * 0.22)
          }
        }
        ctx.restore()
      }
    }

    // 4D. Urban Context WFC Roadblocks & Militia Barricades (Orange-and-White Hazard Chevron Span!)
    if (urban?.roadblocks?.length) {
      for (const rb of urban.roadblocks) {
        const [sx, sy] = this.worldToScreen(rb.cx, rb.cz)
        const spanPx = Math.max(16, (rb.halfW * 2 + 0.6) * this.zoom)
        const depthPx = Math.max(6, 2.2 * this.zoom)
        const isSel = selection?.kind === 'marker' && selection.uid === rb.uid
        ctx.save()
        ctx.translate(sx, sy)
        ctx.rotate(-rb.angle)
        // Staggered chicane jersey barrier bars
        ctx.fillStyle = '#ff8a3d'
        ctx.strokeStyle = isSel ? '#ffffff' : '#181c24'
        ctx.lineWidth = isSel ? 2.2 : 1.3
        ctx.fillRect(-spanPx * 0.5, -depthPx * 0.5, spanPx * 0.62, depthPx * 0.42)
        ctx.strokeRect(-spanPx * 0.5, -depthPx * 0.5, spanPx * 0.62, depthPx * 0.42)
        ctx.fillStyle = '#e8ecf4'
        ctx.fillRect(-spanPx * 0.12, depthPx * 0.08, spanPx * 0.62, depthPx * 0.42)
        ctx.strokeRect(-spanPx * 0.12, depthPx * 0.08, spanPx * 0.62, depthPx * 0.42)
        // Amber beacon pips
        ctx.fillStyle = '#ffd166'
        ctx.beginPath(); ctx.arc(-spanPx * 0.44, -depthPx * 0.3, 2.8, 0, Math.PI * 2); ctx.fill()
        ctx.beginPath(); ctx.arc(spanPx * 0.44, depthPx * 0.3, 2.8, 0, Math.PI * 2); ctx.fill()
        ctx.restore()
      }
    }

    // 5. Dragged & Dropped Assets (Props, StreetKit, Loot Containers)
    for (const p of scene.props || []) {
      const [sx, sy] = this.worldToScreen(p.x, p.z)
      const b = p.bounds || [1.2, 1.2, 1.2]
      const sc = p.scale || 1
      const isSel = selection?.kind === 'prop' && selection.uid === p.uid
      ctx.save()
      ctx.translate(sx, sy)
      ctx.rotate(-(p.angle || 0))
      const rw = Math.max(8, b[0] * sc * this.zoom), rd = Math.max(8, b[2] * sc * this.zoom)
      ctx.fillStyle = p.source === 'review' ? 'rgba(255, 93, 162, 0.88)' :
                      p.source === 'container' ? 'rgba(247, 178, 66, 0.8)' :
                      p.source === 'street' ? 'rgba(84, 199, 155, 0.72)' : 'rgba(116, 178, 245, 0.78)'
      ctx.strokeStyle = isSel ? '#ffffff' : '#0f131c'
      ctx.lineWidth = isSel ? 2.5 : 1.2
      ctx.fillRect(-rw * 0.5, -rd * 0.5, rw, rd)
      ctx.strokeRect(-rw * 0.5, -rd * 0.5, rw, rd)
      // Forward direction arrow
      ctx.fillStyle = '#ffffff'
      ctx.beginPath(); ctx.moveTo(0, rd * 0.5 + 3); ctx.lineTo(-3, rd * 0.5 - 2); ctx.lineTo(3, rd * 0.5 - 2); ctx.fill()
      ctx.restore()
      if (this.zoom >= 10 || isSel) {
        ctx.font = '500 10px system-ui, sans-serif'
        ctx.textAlign = 'center'
        ctx.fillStyle = isSel ? '#ffffff' : '#c6d4e5'
        ctx.fillText(p.title || p.assetId, sx, sy - Math.max(7, b[2] * sc * this.zoom * 0.5) - 4)
      }
    }

    // 6. Raid Markers (Player Spawns, Militia, Horrors, Extracts, Roadblock drag handles)
    for (const m of scene.markers || []) {
      const mt = MARKER_TYPES[m.kind] || MARKER_TYPES.player_spawn
      const [sx, sy] = this.worldToScreen(m.x, m.z)
      const isSel = selection?.kind === 'marker' && selection.uid === m.uid
      if (m.kind === 'roadblock') {
        // Compact draggable handle + label (the barricade chevron itself is drawn in 4D snapped to the street!)
        ctx.beginPath(); ctx.arc(sx, sy, isSel ? 6 : 4, 0, Math.PI * 2)
        ctx.fillStyle = mt.color; ctx.fill()
        ctx.strokeStyle = isSel ? '#ffffff' : '#111520'; ctx.lineWidth = 1.6; ctx.stroke()
        ctx.font = '700 9px ui-monospace, monospace'
        ctx.textAlign = 'center'
        ctx.fillStyle = '#ffb06b'
        ctx.fillText(m.label || 'ROADBLOCK', sx, sy - 9)
        continue
      }
      ctx.beginPath()
      ctx.arc(sx, sy, Math.max(7, mt.radius * this.zoom * 0.45), 0, Math.PI * 2)
      ctx.fillStyle = mt.color + '33'
      ctx.fill()
      ctx.strokeStyle = isSel ? '#ffffff' : mt.color
      ctx.lineWidth = isSel ? 2.5 : 1.8
      ctx.stroke()
      ctx.beginPath(); ctx.arc(sx, sy, 4, 0, Math.PI * 2); ctx.fillStyle = mt.color; ctx.fill()
      ctx.font = '600 10px system-ui, sans-serif'
      ctx.textAlign = 'center'
      ctx.fillStyle = mt.color
      ctx.fillText(m.label || mt.label, sx, sy - 10)
    }

    // 7. Named District Boundary Zones Overlay (toggleable via 'Districts' button!)
    if (this.state.showDistricts && scene.districts?.length) {
      for (const d of scene.districts) {
        if (!d.points || d.points.length < 3) continue
        ctx.save()
        ctx.beginPath()
        let cx = 0, cz = 0, zMin = Infinity
        d.points.forEach((p, i) => {
          cx += p.x; cz += p.z
          if (p.z < zMin) zMin = p.z
          const [sx, sy] = this.worldToScreen(p.x, p.z)
          if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
        })
        ctx.closePath()
        ctx.fillStyle = d.color + '16'
        ctx.fill()
        ctx.strokeStyle = d.color + 'aa'
        ctx.lineWidth = 2
        ctx.setLineDash([10, 6])
        ctx.stroke()
        ctx.setLineDash([])
        // Crisp district header badge
        cx /= d.points.length; cz /= d.points.length
        const [lx, ly] = this.worldToScreen(cx, zMin + 3.0)
        const title = `${d.code} · ${d.name}`
        ctx.font = '700 11px ui-monospace, monospace'
        ctx.textAlign = 'center'
        const tw = Math.max(ctx.measureText(title).width + 18, 120)
        const bh = d.sub ? 30 : 18
        ctx.fillStyle = 'rgba(11, 15, 24, 0.88)'
        ctx.strokeStyle = d.color
        ctx.lineWidth = 1.4
        ctx.fillRect(lx - tw * 0.5, ly - 12, tw, bh)
        ctx.strokeRect(lx - tw * 0.5, ly - 12, tw, bh)
        ctx.fillStyle = d.color
        ctx.fillText(title, lx, ly)
        if (d.sub) {
          ctx.font = '500 9px system-ui, -apple-system, sans-serif'
          ctx.fillStyle = '#c8d6e5'
          ctx.fillText(d.sub, lx, ly + 12)
        }
        ctx.restore()
      }
    }

    // 7. Bezier / Polyline Edit Handles for Selected Vector Object
    if (selection && (selection.kind === 'stroke' || selection.kind === 'wall')) {
      const arr = selection.kind === 'stroke' ? scene.strokes : scene.walls
      const obj = arr.find(o => o.uid === selection.uid)
      if (obj?.kind === 'bezier' && obj.nodes) this._drawBezierHandles(ctx, obj.nodes)
      else if (obj?.points) {
        if (selection.kind === 'stroke' && obj.closed && obj.points.length >= 3) {
          // Edge midpoint '+' handles for inserting extra polygon corners (Shift+Click a corner to remove)
          for (let i = 0; i < obj.points.length; i++) {
            const a = obj.points[i], b = obj.points[(i + 1) % obj.points.length]
            const [msx, msy] = this.worldToScreen((a.x + b.x) * 0.5, (a.z + b.z) * 0.5)
            ctx.fillStyle = 'rgba(56, 232, 158, 0.28)'
            ctx.strokeStyle = '#38e89e'; ctx.lineWidth = 1.2
            ctx.beginPath(); ctx.arc(msx, msy, 5, 0, Math.PI * 2); ctx.fill(); ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(msx - 2.6, msy); ctx.lineTo(msx + 2.6, msy)
            ctx.moveTo(msx, msy - 2.6); ctx.lineTo(msx, msy + 2.6)
            ctx.stroke()
          }
        }
        for (const pt of obj.points) {
          const [sx, sy] = this.worldToScreen(pt.x, pt.z)
          ctx.fillStyle = '#38e89e'; ctx.strokeStyle = '#0f131c'; ctx.lineWidth = 1.5
          ctx.fillRect(sx - 4, sy - 4, 8, 8); ctx.strokeRect(sx - 4, sy - 4, 8, 8)
        }
      }
    }

    // 8. In-progress Drafts (Illustrator Pen / Wall Polyline / Freehand / Tool Hover Ghost)
    if (this.activePen) {
      const pts = sampleStroke(this.activePen, 1.0)
      ctx.strokeStyle = '#38e89e'; ctx.lineWidth = 2.2
      ctx.beginPath()
      pts.forEach(([px, pz], i) => {
        const [sx, sy] = this.worldToScreen(px, pz)
        if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
      })
      if (this.pointer.inside) {
        const [sx, sy] = this.worldToScreen(this.pointer.wx, this.pointer.wz)
        ctx.lineTo(sx, sy)
      }
      ctx.stroke()
      this._drawBezierHandles(ctx, this.activePen.nodes)
    }

    if (this.activeWall && this.activeWall.points.length) {
      const spec = WALL_TYPES[this.state.activeWallType] || WALL_TYPES.brick_wall
      ctx.strokeStyle = spec.swatch; ctx.lineWidth = Math.max(3, 0.35 * this.zoom)
      ctx.beginPath()
      this.activeWall.points.forEach((p, i) => {
        const [sx, sy] = this.worldToScreen(p.x, p.z)
        if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
      })
      if (this.pointer.inside) {
        const sn = this.snapInfo || { x: this.pointer.wx, z: this.pointer.wz }
        const [sx, sy] = this.worldToScreen(sn.x, sn.z)
        ctx.lineTo(sx, sy)
      }
      ctx.stroke()
    }

    // Live Magnetic Snap Reticle (Wall Paint & Wall Node Editing!)
    if (this.snapInfo) {
      const [sx, sy] = this.worldToScreen(this.snapInfo.x, this.snapInfo.z)
      ctx.save()
      ctx.strokeStyle = '#38e89e'
      ctx.lineWidth = 2
      ctx.beginPath(); ctx.arc(sx, sy, 7, 0, Math.PI * 2); ctx.stroke()
      ctx.fillStyle = '#38e89e'
      ctx.beginPath(); ctx.arc(sx, sy, 2.5, 0, Math.PI * 2); ctx.fill()
      ctx.font = '600 10px system-ui, sans-serif'
      const tw = ctx.measureText(this.snapInfo.label).width + 10
      ctx.fillStyle = 'rgba(13, 22, 28, 0.9)'
      ctx.fillRect(sx + 10, sy - 9, tw, 16)
      ctx.fillStyle = '#38e89e'
      ctx.textAlign = 'left'
      ctx.fillText(this.snapInfo.label, sx + 15, sy + 3)
      ctx.restore()
    }

    // Live Door Tool (D) Edge Highlight! (Supports rotated off-grid buildings!)
    if (this.hoverEdge) {
      const e = this.hoverEdge.edge
      const hb = this.hoverEdge.building
      const isH = e.dir.dz !== 0
      const hw = isH ? CELL_SIZE * 0.5 : 0, hd = isH ? 0 : CELL_SIZE * 0.5
      const [wx0, wz0] = localToWorld(hb, e.wx - hw, e.wz - hd)
      const [wx1, wz1] = localToWorld(hb, e.wx + hw, e.wz + hd)
      const [wmx, wmz] = localToWorld(hb, e.wx, e.wz)
      const [x0, y0] = this.worldToScreen(wx0, wz0)
      const [x1, y1] = this.worldToScreen(wx1, wz1)
      const [mx, my] = this.worldToScreen(wmx, wmz)
      ctx.save()
      ctx.strokeStyle = e.hasDoor ? '#ffce5c' : '#38e89e'
      ctx.lineWidth = 5
      ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x1, y1); ctx.stroke()
      const tag = e.hasDoor ? 'Click: Seal Wall · Right-click: Auto' : 'Click: Add Doorway · Right-click: Auto'
      ctx.font = '600 10px system-ui, sans-serif'
      const tw = ctx.measureText(tag).width + 12
      ctx.fillStyle = 'rgba(12, 18, 26, 0.92)'
      ctx.fillRect(mx - tw * 0.5, my - 24, tw, 16)
      ctx.fillStyle = '#38e89e'
      ctx.textAlign = 'center'
      ctx.fillText(tag, mx, my - 13)
      ctx.restore()
    }

    if (this.activeFreehand && this.activeFreehand.points.length > 1) {
      ctx.strokeStyle = '#38e89e'; ctx.lineWidth = 2.5
      ctx.beginPath()
      this.activeFreehand.points.forEach((p, i) => {
        const [sx, sy] = this.worldToScreen(p.x, p.z)
        if (i === 0) ctx.moveTo(sx, sy); else ctx.lineTo(sx, sy)
      })
      ctx.stroke()
    }

    // Hover Ghost Preview for Building / Room / Asset Stamp Brush!
    if (this.pointer.inside) {
      if (this.state.tool === 'building' || this.state.tool === 'room') {
        const [sx, sy] = this.worldToScreen(this.pointer.gx * CELL_SIZE, this.pointer.gz * CELL_SIZE)
        const ps = CELL_SIZE * this.zoom
        const col = this.state.tool === 'building'
          ? (BUILDING_TYPES[this.state.activeBuildingType]?.color || '#38e89e')
          : (ROOM_TYPES[this.state.activeRoomType]?.color || '#4db8ff')
        ctx.fillStyle = col + '55'
        ctx.strokeStyle = '#ffffff'
        ctx.lineWidth = 2
        ctx.fillRect(sx, sy, ps, ps)
        ctx.strokeRect(sx, sy, ps, ps)
      } else if (this.state.tool === 'asset' && this.state.stampAsset) {
        const [sx, sy] = this.worldToScreen(this.pointer.wx, this.pointer.wz)
        const b = this.state.stampAsset.bounds || [1.5, 1.5, 1.5]
        ctx.save()
        ctx.translate(sx, sy)
        ctx.rotate(-(this.state.stampAngle || 0))
        const rw = Math.max(10, b[0] * this.zoom), rd = Math.max(10, b[2] * this.zoom)
        ctx.strokeStyle = '#38e89e'; ctx.fillStyle = 'rgba(56, 232, 158, 0.25)'; ctx.lineWidth = 2
        ctx.fillRect(-rw * 0.5, -rd * 0.5, rw, rd); ctx.strokeRect(-rw * 0.5, -rd * 0.5, rw, rd)
        ctx.restore()
      }
    }

    // 9. Live 3D Flyover Camera Frustum Cone (draggable!)
    {
      const [cx, cy] = this.worldToScreen(this.cam3d.x, this.cam3d.z)
      const fx = Math.sin(this.cam3d.yaw), fz = Math.cos(this.cam3d.yaw)
      const ang = Math.atan2(fz, fx)
      const coneLen = 28
      ctx.save()
      ctx.translate(cx, cy)
      ctx.beginPath()
      ctx.moveTo(0, 0)
      ctx.arc(0, 0, coneLen, ang - 0.45, ang + 0.45)
      ctx.closePath()
      ctx.fillStyle = 'rgba(255, 206, 92, 0.22)'
      ctx.fill()
      ctx.strokeStyle = '#ffce5c'
      ctx.lineWidth = 1.5
      ctx.stroke()
      ctx.beginPath(); ctx.arc(0, 0, 5.5, 0, Math.PI * 2)
      ctx.fillStyle = '#ffce5c'; ctx.fill()
      ctx.strokeStyle = '#111520'; ctx.lineWidth = 1.5; ctx.stroke()
      ctx.restore()
    }
  }

  _drawBezierHandles(ctx, nodes) {
    for (const n of nodes) {
      const [ax, ay] = this.worldToScreen(n.x, n.z)
      for (const h of [n.in, n.out]) {
        if (!h || Math.hypot(h.x - n.x, h.z - n.z) < 0.05) continue
        const [hx, hy] = this.worldToScreen(h.x, h.z)
        ctx.strokeStyle = '#54d0ff'; ctx.lineWidth = 1.2
        ctx.beginPath(); ctx.moveTo(ax, ay); ctx.lineTo(hx, hy); ctx.stroke()
        ctx.beginPath(); ctx.arc(hx, hy, 4, 0, Math.PI * 2)
        ctx.fillStyle = '#54d0ff'; ctx.fill()
      }
      ctx.fillStyle = '#ffffff'; ctx.strokeStyle = '#111520'; ctx.lineWidth = 1.6
      ctx.fillRect(ax - 4.5, ay - 4.5, 9, 9); ctx.strokeRect(ax - 4.5, ay - 4.5, 9, 9)
    }
  }
}
