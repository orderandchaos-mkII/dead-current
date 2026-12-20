// Dead Current Modular 2D Vector + Live 3D Flyover World Studio Controller
import {
  BUILDING_TYPES, ROOM_TYPES, WALL_TYPES, GROUND_TYPES, MARKER_TYPES,
  CLADDINGS, PAINT_SWATCHES, ROOF_TYPES, FLOOR_TYPES, rgbToHex
} from './catalogue.js'
import { solveScene, findNearestRoadAngle, contourSnapToRoad } from './wfc-solver.js'
import { LAYOUT_PATTERNS, getPatternForRoom } from './floorplan-rules.js'
import { buildWorldStaticChunk, buildBuildingChunks } from './mesh-builder.js'
import { Viewport3D } from './viewport-3d.js'
import { Canvas2D } from './canvas-2d.js'
import { createStarterTown } from './starter-town.js'
import { createWherryQuayMap } from './map-wherry-quay.js'
import { createTowerRampartsMap } from './map-tower-ramparts.js'
import { CommandHistory } from './history.js'

const $ = id => document.getElementById(id)

const state = {
  tool: 'select', // select | building | room | wall | pen | freehand | asset | erase
  activeBuildingType: 'video_store',
  activeRoomType: 'showroom',
  activeWallType: 'brick_wall',
  activeGroundType: 'road_tarmac',
  penTarget: 'ground', // ground | wall
  freehandClosed: false,
  brushWidth: 8.5,
  mergeAdjacent: true,
  snapGrid: false,
  showPathways: true,
  showDistricts: true,
  stampAsset: null,
  stampAngle: 0,
  selection: null,
  scene: createStarterTown(),
  solved: null,
  solveCache: null,
  catalogue: { props: [], streets: [], reviews: [], loot: [] },
  assetCache: new Map(),
  pendingAssets: new Set(),
  showHistory: true
}

const history = new CommandHistory(state.scene, 'Initial · Demo Town', 100)

let view3d = null
let canvas2d = null
let rebuildScheduled = false

// Fetch real GLB / StreetKit / Container meshes on demand and immediately refresh 3D!
async function ensureAssetsLoaded(scene, solved) {
  const needed = []
  const want = (source, id) => {
    const k = `${source}:${id}`
    if (!state.assetCache.has(k) && !state.pendingAssets.has(k)) {
      state.pendingAssets.add(k)
      needed.push({ source, id })
    }
  }
  for (const p of scene.props || []) want(p.source, p.assetId)
  for (const ap of solved?.urban?.autoProps || []) want(ap.source, ap.assetId)
  for (const b of solved.buildings || []) {
    if (b.type.hasForecourt || b.style.roof === 'canopy') want('prop', 'fuel-pump')
    for (const r of b.rooms || []) {
      for (const it of r.items || []) {
        if (it.name.startsWith('prop:')) want('prop', it.name.slice(5))
        if (it.name === 'counter' || it.name === 'tillstand' || it.name === 'diner_counter') want('prop', 'till')
        if (it.name === 'screens') { want('prop', 'television'); want('prop', 'cassette-deck') }
        if (it.name === 'car_lift') want('prop', 'saloon')
        if (it.name === 'couch') want('prop', 'sofa')
        if (it.name === 'writing') { want('prop', 'desk'); want('prop', 'office-chair') }
        if (it.name === 'range') want('prop', 'kettle')
        if (it.name === 'weldbay') { want('prop', 'welder'); want('prop', 'gas-bottle') }
        if (it.name === 'mainsboard') want('prop', 'fuse-box')
      }
      for (const site of r.lootSites || []) want('container', site.pool)
    }
  }
  if (!needed.length) return
  try {
    const res = await fetch('/api/assets/batch', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(needed)
    })
    const map = await res.json()
    for (const [k, mesh] of Object.entries(map)) {
      state.pendingAssets.delete(k)
      if (!mesh.error) state.assetCache.set(k, mesh)
    }
    rebuild3DOnly()
  } catch (err) {
    console.warn('Asset stream error:', err)
  }
}

function rebuild3DOnly(forceAll = true) {
  if (!state.solved || !view3d) return
  const t0 = performance.now()
  const worldData = buildWorldStaticChunk(state.scene, state.assetCache, state.solved.roadNetwork, state.solved.urban)
  const { totalTris } = view3d.syncChunks(worldData, state.solved.buildings, b => buildBuildingChunks(b, state.assetCache), forceAll)
  const dt = (performance.now() - t0).toFixed(1)
  updateStatusBar(dt, totalTris)
}

function rebuildAll(forceAllChunks = false) {
  if (rebuildScheduled) return
  rebuildScheduled = true
  requestAnimationFrame(() => {
    rebuildScheduled = false
    const t0 = performance.now()
    state.solved = solveScene(state.scene, forceAllChunks ? null : state.solveCache)
    state.solveCache = state.solved.cache
    const worldData = buildWorldStaticChunk(state.scene, state.assetCache, state.solved.roadNetwork, state.solved.urban)
    let totalTris = 0
    if (view3d) {
      const res = view3d.syncChunks(worldData, state.solved.buildings, b => buildBuildingChunks(b, state.assetCache), forceAllChunks)
      totalTris = res.totalTris
    }
    const dt = (performance.now() - t0).toFixed(1)
    updateStatusBar(dt, totalTris)
    renderInspector()
    ensureAssetsLoaded(state.scene, state.solved)
  })
}

function centreTarget() {
  const sel = state.selection
  if (sel?.kind === 'building') {
    const b = state.solved?.buildings?.find(x => x.baseId === sel.buildingId || x.id === sel.buildingId)
    if (b) {
      const wb = b.worldBounds || b.bounds
      return { x: wb.cx, z: wb.cz, span: Math.max(16, Math.hypot(wb.w, wb.d) * 1.4) }
    }
  }
  if (sel?.kind === 'prop') {
    const p = state.scene.props.find(x => x.uid === sel.uid)
    if (p) return { x: p.x, z: p.z, span: 16 }
  }
  if (state.solved?.buildings?.length) {
    let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity
    for (const b of state.solved.buildings) {
      const wb = b.worldBounds || b.bounds
      x0 = Math.min(x0, wb.x0); x1 = Math.max(x1, wb.x1)
      z0 = Math.min(z0, wb.z0); z1 = Math.max(z1, wb.z1)
    }
    return { x: (x0 + x1) * 0.5, z: (z0 + z1) * 0.5, span: Math.max(36, Math.hypot(x1 - x0, z1 - z0) * 0.65) }
  }
  return { x: 0, z: 0, span: 38 }
}

function centreView2D() {
  const t = centreTarget()
  if (!state.selection) {
    canvas2d?.fitToScene()
  } else if (canvas2d) {
    canvas2d.panX = t.x
    canvas2d.panZ = t.z
    canvas2d.zoom = Math.max(12, Math.min(26, 260 / t.span))
  }
}

function centreView3D(topDown = false) {
  const t = centreTarget()
  if (!view3d) return
  if (topDown) view3d.topDownAt(t.x, t.z, Math.max(30, t.span * 1.15))
  else view3d.focusPoint(t.x, t.z, Math.min(72, Math.max(18, t.span * 0.85)), Math.min(48, Math.max(14, t.span * 0.52)))
}

function updateStatusBar(ms, tris) {
  const bCount = state.solved?.buildings?.length || 0
  const rCount = (state.solved?.buildings || []).reduce((n, b) => n + b.rooms.length, 0)
  const fCount = (state.solved?.buildings || []).reduce((n, b) => n + b.items.length, 0)
  const snags = (state.solved?.buildings || []).reduce((n, b) => n + (b.diagnostics?.snagViolations?.length || 0), 0)
  const urb = state.solved?.urban
  const wfcWalls = urb?.autoWalls?.length || 0
  const parked = (urb?.autoProps || []).filter(p => p.kind === 'street_car' || p.kind === 'carpark_car').length
  const rbs = urb?.roadblocks?.length || 0
  $('stat-summary').innerHTML =
    `<span><b>${bCount}</b> bldgs</span>` +
    `<span><b>${rCount}</b> rooms</span>` +
    `<span><b>${fCount}</b> furn</span>` +
    `<span><b>${state.scene.walls.length + wfcWalls}</b> walls</span>` +
    (parked ? `<span><b>${parked}</b> parked</span>` : '') +
    (rbs ? `<span><b>${rbs}</b> roadblocks</span>` : '') +
    `<span class="${snags ? 'warn' : 'ok'}">${snags ? `⚠ ${snags} snag${snags > 1 ? 's' : ''}` : '✓ All pathways clear'}</span>` +
    `<span>${tris.toLocaleString()} tris · ${ms} ms</span>`
}

function syncMapPresetUI() {
  const n = state.scene?.name || ''
  const key = n.includes('wherry') ? 'wherry' : n.includes('ramparts') ? 'ramparts' : n.includes('demo') ? 'demo' : 'blank'
  if ($('sel-preset')) $('sel-preset').value = key
  document.querySelectorAll('#map-picker .mp-btn').forEach(btn => {
    btn.classList.toggle('active', btn.dataset.map === key)
  })
}

function renderHistory() {
  const undoBtn = $('btn-undo')
  const redoBtn = $('btn-redo')
  const badge = $('hist-badge')
  const meta = $('history-meta')
  const list = $('history-list')
  if (undoBtn) {
    undoBtn.disabled = !history.canUndo()
    undoBtn.title = history.canUndo() ? `Undo: ${history.undoLabel()} (Cmd+Z)` : 'Nothing to undo (Cmd+Z)'
  }
  if (redoBtn) {
    redoBtn.disabled = !history.canRedo()
    redoBtn.title = history.canRedo() ? `Redo: ${history.redoLabel()} (Cmd+Shift+Z / Cmd+Y)` : 'Nothing to redo (Cmd+Shift+Z)'
  }
  const total = history.entries.length
  const step = history.index + 1
  if (badge) badge.textContent = String(total)
  if (meta) meta.textContent = `${step} / ${total}`
  if (!list) return

  let html = ''
  for (let i = 0; i < total; i++) {
    const e = history.entries[i]
    const cls = i === history.index ? 'current' : i > history.index ? 'future' : 'past'
    const num = String(i + 1).padStart(2, '0')
    html += `<button class="hist-row ${cls}" data-hidx="${i}" title="${i === history.index ? 'Current state' : (i < history.index ? 'Jump back to: ' : 'Redo forward to: ') + e.label}">
      <span class="hist-idx">${num}</span>
      <span class="hist-ico">${e.icon || '✎'}</span>
      <span class="hist-lbl">${e.label}</span>
      ${i === history.index ? '<span class="hist-dot"></span>' : ''}
    </button>`
  }
  list.innerHTML = html
  list.querySelectorAll('.hist-row').forEach(btn => {
    btn.onclick = () => jumpHistory(Number(btn.dataset.hidx))
  })
  const curEl = list.querySelector('.hist-row.current')
  if (curEl) curEl.scrollIntoView({ block: 'nearest' })
}

function applyHistoryState(res) {
  if (!res) return
  state.scene = res.scene
  state.selection = res.selection
  state.solveCache = null
  syncMapPresetUI()
  rebuildAll(true)
}

function commitAction(label, icon = '✎') {
  history.commit(label, icon, state.scene, state.selection)
}

function undo() {
  applyHistoryState(history.undo())
}

function redo() {
  applyHistoryState(history.redo())
}

function jumpHistory(idx) {
  applyHistoryState(history.jumpTo(idx))
}

function setTool(tool) {
  canvas2d?.finishDrafts()
  state.tool = tool
  document.querySelectorAll('.tool-btn').forEach(b => b.classList.toggle('active', b.dataset.tool === tool))
  renderPalette()
}

function dropAssetAt(asset, wx, wz) {
  if (asset.source === 'marker') {
    const lbl = MARKER_TYPES[asset.id]?.label || asset.id
    const item = {
      uid: 'm_' + Date.now().toString(36) + Math.random().toString(36).slice(2, 5),
      kind: asset.id, x: +wx.toFixed(2), z: +wz.toFixed(2),
      label: lbl
    }
    state.scene.markers.push(item)
    state.selection = { kind: 'marker', uid: item.uid }
    commitAction(`Place ${lbl}`, '⚑')
  } else {
    const item = {
      uid: 'p_' + Date.now().toString(36) + Math.random().toString(36).slice(2, 5),
      source: asset.source, assetId: asset.id, title: asset.title,
      x: +wx.toFixed(2), y: 0, z: +wz.toFixed(2),
      angle: state.stampAngle || 0, scale: 1.0,
      bounds: asset.bounds || [1.2, 1.2, 1.2]
    }
    state.scene.props.push(item)
    state.selection = { kind: 'prop', uid: item.uid }
    commitAction(`Place ${asset.title || asset.id}`, '⬡')
  }
  rebuildAll()
}

// ---------------------------------------------------------------------------
// LEFT PALETTE PANEL (Context-sensitive for Buildings, Rooms, Walls, Vector, Assets)
// ---------------------------------------------------------------------------
function renderPalette() {
  const el = $('palette-body')
  const title = $('palette-title')
  const tool = state.tool

  if (tool === 'building') {
    title.textContent = 'Building Brush (Townscaper WFC)'
    const groups = {}
    for (const bt of Object.values(BUILDING_TYPES)) (groups[bt.group] ||= []).push(bt)
    let html = `
      <div class="hint">Left-drag to paint 3m cells · Right-drag to erase · <b>Shift+Click</b> to add a storey</div>
      <label class="toggle-row"><input type="checkbox" id="chk-merge" ${state.mergeAdjacent ? 'checked' : ''}> Merge touching same-type cells</label>
    `
    for (const [grp, list] of Object.entries(groups)) {
      html += `<div class="sec-label">${grp}</div><div class="chip-grid">`
      for (const bt of list) {
        const act = state.activeBuildingType === bt.id ? 'active' : ''
        html += `<button class="chip ${act}" data-btype="${bt.id}">
          <span class="dot" style="background:${bt.color}"></span><span>${bt.label}</span>
        </button>`
      }
      html += `</div>`
    }
    el.innerHTML = html
    $('chk-merge').onchange = e => { state.mergeAdjacent = e.target.checked }
    el.querySelectorAll('[data-btype]').forEach(btn => {
      btn.onclick = () => { state.activeBuildingType = btn.dataset.btype; renderPalette() }
    })
    return
  }

  if (tool === 'room') {
    title.textContent = 'Room Type Brush'
    let html = `<div class="hint">Paint directly over any building cell to override its room type & furniture rules · Right-click resets to auto</div><div class="chip-grid">`
    for (const rt of Object.values(ROOM_TYPES)) {
      const act = state.activeRoomType === rt.id ? 'active' : ''
      html += `<button class="chip ${act}" data-rtype="${rt.id}">
        <span class="dot" style="background:${rt.color}"></span><span>${rt.label}</span>
      </button>`
    }
    html += `</div>`
    el.innerHTML = html
    el.querySelectorAll('[data-rtype]').forEach(btn => {
      btn.onclick = () => { state.activeRoomType = btn.dataset.rtype; renderPalette() }
    })
    return
  }

  if (tool === 'door') {
    title.textContent = 'Doorway & Entrance Tool (D)'
    el.innerHTML = `
      <div class="hint"><b>Click</b> any exterior wall or interior partition edge to place or seal a doorway.<br><b>Right-click</b> resets an edge back to Auto WFC rules.</div>
      <div class="sec-label">Active Entrance &amp; Doorway Rules</div>
      <div class="hint">
        • <b>Exterior Apron Guard:</b> Auto-doors never open into walls, fences, water canals, or parked vehicles.<br>
        • <b>FOH / BOH Routing:</b> Main entrance opens into the public room facing the road; rear/side service exits open into back-of-house.<br>
        • <b>Multi-Exit Scaling:</b> 4–10 cells get 2 exits; 12+ cells get 3 spaced exits.<br>
        • <b>Open-Plan Flow:</b> Dining+Bar, Showroom+Counter, and Nave+Chancel dissolve walls automatically; enclosed rooms (Kitchen, Storeroom, Bathroom) get single corner-safe doors.
      </div>
    `
    return
  }

  if (tool === 'wall') {
    title.textContent = 'Wall & Fence Brush (14 Types)'
    const groups = {}
    for (const wt of Object.values(WALL_TYPES)) (groups[wt.category] ||= []).push(wt)
    let html = `<div class="hint"><b>Magnetic Edge Snap ON:</b> Hover near building corners, exterior walls, or wall endpoints to snap flush · Double-click / Right-click / Enter finishes chain</div>`
    for (const [grp, list] of Object.entries(groups)) {
      html += `<div class="sec-label">${grp}</div><div class="chip-grid">`
      for (const wt of list) {
        const act = state.activeWallType === wt.id ? 'active' : ''
        html += `<button class="chip ${act}" data-wtype="${wt.id}">
          <span class="dot" style="background:${wt.swatch}"></span><span>${wt.label}</span>
        </button>`
      }
      html += `</div>`
    }
    el.innerHTML = html
    el.querySelectorAll('[data-wtype]').forEach(btn => {
      btn.onclick = () => { state.activeWallType = btn.dataset.wtype; renderPalette() }
    })
    return
  }

  if (tool === 'pen' || tool === 'freehand') {
    title.textContent = tool === 'pen' ? 'Illustrator Bezier Pen' : 'Freehand Vector Brush'
    let html = `
      <div class="hint">${tool === 'pen'
        ? 'Click for corner · <b>Click & drag</b> for smooth Bezier handles · Click start node to close zone · Enter/Right-click to finish'
        : 'Click & drag to sketch winding roads, yards, gardens or canals'}</div>
      <div class="sec-label">Draw Mode</div>
      <div class="seg-row">
        <button class="seg ${state.penTarget === 'ground' ? 'active' : ''}" data-pt="ground">Road / Ground Zone</button>
        <button class="seg ${state.penTarget === 'wall' ? 'active' : ''}" data-pt="wall">Curved Wall</button>
      </div>
    `
    if (state.penTarget === 'ground') {
      html += `
        <label class="range-row"><span>Width: <b id="lbl-bw">${state.brushWidth}m</b></span>
          <input type="range" id="rng-bw" min="2" max="20" step="0.5" value="${state.brushWidth}">
        </label>
        ${tool === 'freehand' ? `<label class="toggle-row"><input type="checkbox" id="chk-closed" ${state.freehandClosed ? 'checked' : ''}> Closed Polygon Zone</label>` : ''}
        <div class="sec-label">Ground / Road Type</div>
        <div class="chip-grid">
      `
      for (const gt of Object.values(GROUND_TYPES)) {
        const act = state.activeGroundType === gt.id ? 'active' : ''
        html += `<button class="chip ${act}" data-gtype="${gt.id}">
          <span class="dot" style="background:${gt.color}"></span><span>${gt.label}</span>
        </button>`
      }
      html += `</div>`
    } else {
      html += `<div class="sec-label">Curved Wall Type</div><div class="chip-grid">`
      for (const wt of Object.values(WALL_TYPES)) {
        const act = state.activeWallType === wt.id ? 'active' : ''
        html += `<button class="chip ${act}" data-wtype="${wt.id}">
          <span class="dot" style="background:${wt.swatch}"></span><span>${wt.label}</span>
        </button>`
      }
      html += `</div>`
    }
    el.innerHTML = html
    el.querySelectorAll('[data-pt]').forEach(b => {
      b.onclick = () => { state.penTarget = b.dataset.pt; renderPalette() }
    })
    if ($('rng-bw')) $('rng-bw').oninput = e => {
      state.brushWidth = Number(e.target.value); $('lbl-bw').textContent = state.brushWidth + 'm'
    }
    if ($('chk-closed')) $('chk-closed').onchange = e => { state.freehandClosed = e.target.checked }
    el.querySelectorAll('[data-gtype]').forEach(btn => {
      btn.onclick = () => {
        state.activeGroundType = btn.dataset.gtype
        const gt = GROUND_TYPES[btn.dataset.gtype]
        state.brushWidth = gt.width
        if (gt.lotKind) state.freehandClosed = true
        renderPalette()
      }
    })
    el.querySelectorAll('[data-wtype]').forEach(btn => {
      btn.onclick = () => { state.activeWallType = btn.dataset.wtype; renderPalette() }
    })
    return
  }

  // Asset Browser (for Asset tool, Select tool, or Erase tool)
  const reviewArr = state.catalogue.reviews || []
  const totalAssets = state.catalogue.props.length + state.catalogue.streets.length + reviewArr.length + state.catalogue.loot.length
  title.textContent = `Asset Library (${totalAssets} Real 3D Assets)`
  const prevQuery = $('asset-search')?.value || ''
  const prevTab = state.assetTab || 'all'
  el.innerHTML = `
    <div class="hint"><b>Drag & drop</b> any asset onto the 2D canvas, or click to stamp (press <b>R</b> to rotate)</div>
    <input type="search" id="asset-search" class="search-box" placeholder="Search ${totalAssets} props, vehicles, trees, loot..." value="${prevQuery}">
    <div class="seg-row">
      <button class="seg ${prevTab === 'all' ? 'active' : ''}" data-atab="all">All</button>
      <button class="seg ${prevTab === 'review' ? 'active' : ''}" data-atab="review">New (${reviewArr.length})</button>
      <button class="seg ${prevTab === 'prop' ? 'active' : ''}" data-atab="prop">Props</button>
      <button class="seg ${prevTab === 'street' ? 'active' : ''}" data-atab="street">Kit</button>
      <button class="seg ${prevTab === 'loot' ? 'active' : ''}" data-atab="loot">Loot</button>
    </div>
    <div id="asset-list" class="asset-list"></div>
  `
  const renderAssetList = () => {
    const q = ($('asset-search')?.value || '').trim().toLowerCase()
    const tab = state.assetTab || 'all'
    const items = []
    if (tab === 'all' || tab === 'review') for (const rv of reviewArr) items.push(rv)
    if (tab === 'all' || tab === 'loot') {
      for (const m of Object.values(MARKER_TYPES)) {
        items.push({ id: m.id, source: 'marker', title: m.label, group: 'Raid Markers', bounds: [2, 2.8, 2], color: m.color })
      }
      for (const l of state.catalogue.loot) items.push(l)
    }
    if (tab === 'all' || tab === 'prop') for (const p of state.catalogue.props) items.push(p)
    if (tab === 'all' || tab === 'street') for (const s of state.catalogue.streets) items.push(s)

    const filtered = q ? items.filter(it =>
      it.title.toLowerCase().includes(q) || it.id.toLowerCase().includes(q) || (it.group || '').toLowerCase().includes(q)
    ) : items

    const listEl = $('asset-list')
    const byGroup = {}
    for (const it of filtered.slice(0, 180)) (byGroup[it.group || 'Assets'] ||= []).push(it)
    let html = ''
    for (const [grp, arr] of Object.entries(byGroup)) {
      html += `<div class="sec-label">${grp} (${arr.length})</div>`
      for (const it of arr) {
        const active = state.stampAsset?.id === it.id && state.stampAsset?.source === it.source ? 'active' : ''
        const badge = it.source === 'review' ? 'NEW' : it.source === 'prop' ? 'GLB' : it.source === 'street' ? 'KIT' : it.source === 'container' ? 'LOOT' : 'RAID'
        const dims = it.bounds ? `${it.bounds[0].toFixed(1)}×${it.bounds[2].toFixed(1)}m` : ''
        html += `<div class="asset-row ${active}" draggable="true" data-src="${it.source}" data-id="${it.id}">
          <span class="badge badge-${it.source}">${badge}</span>
          <span class="asset-name">${it.title}</span>
          <span class="asset-dim">${dims}</span>
        </div>`
      }
    }
    listEl.innerHTML = html || '<div class="hint">No matching assets</div>'
    const lookup = new Map(filtered.map(it => [`${it.source}:${it.id}`, it]))
    listEl.querySelectorAll('.asset-row').forEach(row => {
      const item = lookup.get(`${row.dataset.src}:${row.dataset.id}`)
      row.ondragstart = e => {
        e.dataTransfer.setData('application/x-dc-asset', JSON.stringify(item))
        e.dataTransfer.effectAllowed = 'copy'
      }
      row.onclick = () => {
        state.stampAsset = item
        state.tool = 'asset'
        document.querySelectorAll('.tool-btn').forEach(b => b.classList.toggle('active', b.dataset.tool === 'asset'))
        renderAssetList()
      }
    })
  }
  $('asset-search').oninput = renderAssetList
  el.querySelectorAll('[data-atab]').forEach(b => {
    b.onclick = () => { state.assetTab = b.dataset.atab; renderPalette() }
  })
  renderAssetList()
}

// ---------------------------------------------------------------------------
// RIGHT INSPECTOR PANEL (Edit Selected Building, Room, Wall, Road, or Prop Live!)
// ---------------------------------------------------------------------------
function renderInspector() {
  const el = $('inspector-body')
  const sel = state.selection
  if (!sel) {
    const urb = state.solved?.urban
    const streetWalls = (urb?.autoWalls || []).filter(w => w.kind === 'street').length
    const lotWalls = (urb?.autoWalls || []).filter(w => w.kind === 'lot').length
    const parkedCars = (urb?.autoProps || []).filter(p => p.kind === 'street_car' || p.kind === 'carpark_car').length
    const rbs = urb?.roadblocks?.length || 0
    el.innerHTML = `
      <div class="hint">Select any <b>Building</b>, <b>Room Cell</b>, <b>Wall</b>, <b>Road</b>, or <b>Prop</b> on the 2D canvas to customize its type, materials, roof, floors, and signage live in 3D.</div>
      <div class="sec-label">Urban Context WFC</div>
      <div class="hint">
        • <b>${streetWalls}</b> roadside walls &amp; old gates<br>
        • <b>${lotWalls}</b> carpark / yard / garden walls<br>
        • <b>${parkedCars}</b> street &amp; carpark vehicles<br>
        • <b>${rbs}</b> tactical roadblocks
      </div>
      <div class="btn-row">
        <button class="action-btn" id="btn-stamp-rb" title="Click on any road in 2D to drop a jersey-barrier roadblock">Place Roadblock</button>
        <button class="action-btn" id="btn-draw-cp" title="Draw a closed WFC Car Park lot with bays, walls & parked cars">Draw Car Park</button>
      </div>
      <div class="btn-row">
        <button class="action-btn" id="btn-contour-all" title="Rotate & hug all buildings near streets flush to their road contour">Contour-Snap Buildings</button>
      </div>
    `
    $('btn-stamp-rb').onclick = () => {
      state.stampAsset = { id: 'roadblock', source: 'marker', title: MARKER_TYPES.roadblock.label, group: 'Raid Markers', bounds: [2, 2.8, 2], color: MARKER_TYPES.roadblock.color }
      setTool('asset')
    }
    $('btn-draw-cp').onclick = () => {
      state.penTarget = 'ground'
      state.activeGroundType = 'carpark'
      state.freehandClosed = true
      setTool('pen')
    }
    $('btn-contour-all').onclick = () => {
      state.scene.transforms ||= {}
      for (const b of state.solved?.buildings || []) {
        if (b.structure) continue
        const snap = contourSnapToRoad(b, state.solved?.roadNetwork || state.solved?.roadSegs || [])
        state.scene.transforms[b.baseId] = snap
      }
      commitAction('Contour-Snap All Buildings', '↻')
      rebuildAll()
    }
    return
  }

  if (sel.kind === 'building') {
    const b = state.solved?.buildings?.find(x => x.baseId === sel.buildingId || x.id === sel.buildingId)
    if (!b) { el.innerHTML = ''; return }
    const cell = b.cells.find(c => c.key === sel.cellKey) || b.cells[0]
    const rawCell = state.scene.cells[cell.key] || {}
    const cellRoom = b.rooms.find(r => r.id === cell.roomId) || b.rooms[0]
    const autoPatternId = cellRoom ? getPatternForRoom({ ...cellRoom, patternOverride: undefined }) : 'office_service'
    const activePatternId = cellRoom ? getPatternForRoom(cellRoom) : autoPatternId
    const updateBuilding = (patch, label = `Edit ${b.type.label}`, icon = '▦') => {
      for (const bc of b.cells) Object.assign(state.scene.cells[bc.key], patch)
      commitAction(label, icon)
      rebuildAll()
    }
    const updateCell = (patch, label = `Edit Cell · ${b.type.label}`, icon = '◫') => {
      Object.assign(state.scene.cells[cell.key], patch)
      commitAction(label, icon)
      rebuildAll()
    }
    const options = (obj, cur) => Object.values(obj).map(o =>
      `<option value="${o.id}" ${o.id === cur ? 'selected' : ''}>${o.label}</option>`).join('')

    el.innerHTML = `
      <div class="insp-head">
        <span class="dot" style="background:${b.type.color}"></span>
        <b>${b.type.label}</b>
        <button class="mini-btn" id="btn-fly-b" title="Fly 3D Camera here">Fly To</button>
      </div>
      <div class="field"><label>Building Type</label>
        <select id="inp-btype">${options(BUILDING_TYPES, b.type.id)}</select>
      </div>
      <div class="field"><label>Storeys (${b.style.maxFloors}F)</label>
        <div class="seg-row">
          ${[1, 2, 3, 4, 5].map(n => `<button class="seg ${b.style.maxFloors === n ? 'active' : ''}" data-fl="${n}">${n}F</button>`).join('')}
        </div>
      </div>
      <div class="field"><label>Wall Cladding</label>
        <select id="inp-clad">${options(CLADDINGS, b.style.cladding)}</select>
      </div>
      <div class="field"><label>Wall Paint</label>
        <div class="swatch-row">
          ${Object.values(PAINT_SWATCHES).map(p =>
            `<button class="swatch ${b.style.paint === p.id ? 'active' : ''}" data-paint="${p.id}" title="${p.label}" style="background:${rgbToHex(p.rgb)}"></button>`
          ).join('')}
        </div>
      </div>
      <div class="field"><label>Trim & Accent</label>
        <div class="swatch-row">
          ${Object.values(PAINT_SWATCHES).map(p =>
            `<button class="swatch ${b.style.trim === p.id ? 'active' : ''}" data-trim="${p.id}" title="${p.label}" style="background:${rgbToHex(p.rgb)}"></button>`
          ).join('')}
        </div>
      </div>
      <div class="field"><label>Roof Type</label>
        <select id="inp-roof">${options(ROOF_TYPES, b.style.roof)}</select>
      </div>
      <div class="field"><label>Neon Sign Text</label>
        <input type="text" id="inp-sign" maxlength="10" value="${b.style.signText || ''}" placeholder="(none)">
      </div>
      <div class="sec-label">Off-Grid Orientation &amp; Position</div>
      <label class="range-row"><span>Rotation: <b id="lbl-bang">${Math.round(((b.transform?.angle || 0) * 180) / Math.PI)}°</b></span>
        <input type="range" id="inp-bang" min="-180" max="180" step="1" value="${Math.round(((b.transform?.angle || 0) * 180) / Math.PI)}">
      </label>
      <div class="btn-row">
        <button class="action-btn" id="btn-rot-l" title="Rotate -15°">-15°</button>
        <button class="action-btn" id="btn-rot-r" title="Rotate +15°">+15°</button>
        <button class="action-btn" id="btn-align-rd" title="Rotate building parallel to nearest street">Align Road</button>
      </div>
      <div class="btn-row">
        <button class="action-btn" id="btn-contour-rd" title="Rotate AND pull building snug along the nearest road contour">Contour Snap</button>
        <button class="action-btn" id="btn-reset-tf" title="Snap back to 0° grid">Reset</button>
      </div>
      <div class="hint">In <b>Select (V)</b>, drag the cyan <b>↻ knob</b> in 2D to rotate freely (Shift = 15° snap), or drag the building off-grid.</div>
      ${b.structure ? `
        <div class="sec-label">Structure Support &amp; Railings</div>
        <div class="hint">
          <b>${b.structure.pillars.filter(p => p.grounded).length}</b> grounded pillars ·
          <b>${b.exterior.edges.filter(e => e.hasRailing).length}</b> railing spans ·
          <b>${b.exterior.edges.filter(e => e.hasSteps || e.hasStairs).length}</b> stair/step access${b.structure.kind === 'gangway' ? ` · deck <b>+${b.structure.elevY.toFixed(1)}m</b>` : ''}.<br>
          Use the <b>Doors Tool (D)</b> on any exposed edge to toggle Steps / Stairs ↔ Railings.
        </div>
      ` : `
        <div class="sec-label">Selected Cell Room (${cell.gx}, ${cell.gz})</div>
        <div class="field"><label>Room Type</label>
          <select id="inp-room">
            <option value="">Auto (${ROOM_TYPES[cell.roomType]?.label || cell.roomType})</option>
            ${options(ROOM_TYPES, rawCell.roomOverride || '')}
          </select>
        </div>
        <div class="field"><label>Layout Rule Pattern</label>
          <select id="inp-pattern">
            <option value="">Auto (${LAYOUT_PATTERNS[autoPatternId]?.label || 'Default'})</option>
            ${options(LAYOUT_PATTERNS, rawCell.patternOverride || '')}
          </select>
        </div>
        <div class="hint">${LAYOUT_PATTERNS[activePatternId]?.summary || ''}</div>
      `}
      <div class="field"><label>Floor Finish</label>
        <select id="inp-floor">
          <option value="">Auto (Room Default)</option>
          ${options(FLOOR_TYPES, rawCell.floorOverride || '')}
        </select>
      </div>
      <div class="btn-row">
        <button class="action-btn" id="btn-reroll">Re-Roll Interior</button>
        <button class="action-btn danger" id="btn-del-b">Delete Building</button>
      </div>
    `
    $('btn-fly-b').onclick = () => {
      const wb = b.worldBounds || b.bounds
      view3d?.focusPoint(wb.cx, wb.cz, Math.max(18, wb.w * 1.4), 16)
    }
    const setTransform = (patch, label = `Transform ${b.type.label}`) => {
      state.scene.transforms ||= {}
      const cur = state.scene.transforms[b.baseId] || { angle: b.transform?.angle || 0, ox: b.transform?.ox || 0, oz: b.transform?.oz || 0 }
      state.scene.transforms[b.baseId] = { ...cur, ...patch }
      commitAction(label, '↻')
      rebuildAll()
    }
    $('inp-bang').onpointerdown = () => history.begin(`Rotate ${b.type.label}`, '↻')
    $('inp-bang').oninput = e => {
      const deg = Number(e.target.value)
      $('lbl-bang').textContent = deg + '°'
      state.scene.transforms ||= {}
      const cur = state.scene.transforms[b.baseId] || { angle: 0, ox: 0, oz: 0 }
      state.scene.transforms[b.baseId] = { ...cur, angle: +(deg * Math.PI / 180).toFixed(4) }
      rebuildAll()
    }
    $('inp-bang').onchange = e => {
      if (!history.pending) history.begin(`Rotate ${b.type.label}`, '↻')
      history.commitPending(state.scene, state.selection, `Rotate ${b.type.label} (${e.target.value}°)`)
    }
    $('btn-rot-l').onclick = () => {
      const ang = +((b.transform?.angle || 0) - Math.PI / 12).toFixed(4)
      setTransform({ angle: ang }, `Rotate ${b.type.label} (${Math.round(ang * 180 / Math.PI)}°)`)
    }
    $('btn-rot-r').onclick = () => {
      const ang = +((b.transform?.angle || 0) + Math.PI / 12).toFixed(4)
      setTransform({ angle: ang }, `Rotate ${b.type.label} (${Math.round(ang * 180 / Math.PI)}°)`)
    }
    $('btn-align-rd').onclick = () => {
      const wb = b.worldBounds || b.bounds
      const ang = findNearestRoadAngle(wb.cx, wb.cz, state.solved?.roadSegs || [])
      setTransform({ angle: ang }, `Align ${b.type.label} to Road`)
    }
    $('btn-contour-rd').onclick = () => {
      const snap = contourSnapToRoad(b, state.solved?.roadNetwork || state.solved?.roadSegs || [])
      setTransform(snap, `Contour Snap · ${b.type.label}`)
    }
    $('btn-reset-tf').onclick = () => {
      if (state.scene.transforms) delete state.scene.transforms[b.baseId]
      commitAction(`Reset ${b.type.label} Grid`, '↻')
      rebuildAll()
    }
    $('inp-btype').onchange = e => {
      const nt = BUILDING_TYPES[e.target.value]
      updateBuilding({
        type: nt.id, cladding: nt.cladding, paint: nt.paint, trim: nt.trim,
        roof: nt.roof, floors: nt.floors, signText: nt.signText || '', signTone: nt.signTone || 'mint',
        roomOverride: undefined, patternOverride: undefined
      }, `Type → ${nt.label}`)
    }
    el.querySelectorAll('[data-fl]').forEach(btn => {
      btn.onclick = () => updateBuilding({ floors: Number(btn.dataset.fl) }, `${b.type.label} → ${btn.dataset.fl}F`)
    })
    $('inp-clad').onchange = e => updateBuilding({ cladding: e.target.value }, `Cladding → ${CLADDINGS[e.target.value]?.label || e.target.value}`)
    el.querySelectorAll('[data-paint]').forEach(btn => {
      btn.onclick = () => updateBuilding({ paint: btn.dataset.paint }, `Paint → ${PAINT_SWATCHES[btn.dataset.paint]?.label || btn.dataset.paint}`)
    })
    el.querySelectorAll('[data-trim]').forEach(btn => {
      btn.onclick = () => updateBuilding({ trim: btn.dataset.trim }, `Trim → ${PAINT_SWATCHES[btn.dataset.trim]?.label || btn.dataset.trim}`)
    })
    $('inp-roof').onchange = e => updateBuilding({ roof: e.target.value }, `Roof → ${ROOF_TYPES[e.target.value]?.label || e.target.value}`)
    $('inp-sign').onchange = e => updateBuilding({ signText: e.target.value.toUpperCase() }, `Sign → "${e.target.value.toUpperCase()}"`)
    if ($('inp-room')) $('inp-room').onchange = e => updateCell({ roomOverride: e.target.value || undefined }, `Room → ${ROOM_TYPES[e.target.value]?.label || 'Auto'}`)
    if ($('inp-pattern')) $('inp-pattern').onchange = e => {
      const room = b.rooms.find(r => r.id === cell.roomId)
      const val = e.target.value || undefined
      for (const rc of (room ? room.cells : [cell])) {
        state.scene.cells[rc.key].patternOverride = val
      }
      commitAction(`Pattern → ${LAYOUT_PATTERNS[val]?.label || 'Auto'}`, '◫')
      rebuildAll()
    }
    $('inp-floor').onchange = e => updateCell({ floorOverride: e.target.value || undefined }, `Floor → ${FLOOR_TYPES[e.target.value]?.label || 'Auto'}`)
    $('btn-reroll').onclick = () => updateBuilding({ seed: ((b.cells[0].seed || 0) + 1) }, `Re-Roll ${b.type.label}`, '🎲')
    $('btn-del-b').onclick = () => {
      for (const bc of b.cells) delete state.scene.cells[bc.key]
      if (state.scene.transforms) delete state.scene.transforms[b.baseId]
      state.selection = null
      commitAction(`Delete ${b.type.label}`, '⌫')
      rebuildAll()
    }
    return
  }

  if (sel.kind === 'wall') {
    const w = state.scene.walls.find(x => x.uid === sel.uid)
    if (!w) { el.innerHTML = ''; return }
    const spec = WALL_TYPES[w.wallType] || WALL_TYPES.brick_wall
    const pts = w.points || (w.nodes || []).map(n => ({ x: n.x, z: n.z }))
    let totalLen = 0
    for (let i = 1; i < pts.length; i++) totalLen += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z)
    const defBay = w.wallType === 'timber_fence' || w.wallType === 'corrugated_fence' ? 2.2 : 3.0
    const curBay = w.panelWidth || defBay
    const panelCount = Math.max(1, Math.ceil(totalLen / curBay))
    el.innerHTML = `
      <div class="insp-head">
        <span class="dot" style="background:${spec.swatch}"></span>
        <b>Wall / Fence</b>
      </div>
      <div class="field"><label>Wall Type</label>
        <select id="inp-wtype">
          ${Object.values(WALL_TYPES).map(wt => `<option value="${wt.id}" ${wt.id === w.wallType ? 'selected' : ''}>${wt.label}</option>`).join('')}
        </select>
      </div>
      <label class="range-row"><span>Panel Width: <b id="lbl-wpan">${w.panelWidth ? w.panelWidth.toFixed(1) + 'm' : 'Auto (' + defBay.toFixed(1) + 'm)'}</b> · ${totalLen.toFixed(1)}m (${panelCount} bays)</span>
        <input type="range" id="inp-wpan" min="0.8" max="3.6" step="0.1" value="${curBay.toFixed(1)}">
      </label>
      ${w.points?.length >= 2 ? `
        <div class="sec-label">Shorten, Clip &amp; Join Corners</div>
        <div class="btn-row">
          <button class="action-btn" id="btn-trim-s" title="Shorten start end by 0.5m">−0.5m Start</button>
          <button class="action-btn" id="btn-trim-e" title="Shorten far end by 0.5m">−0.5m End</button>
        </div>
        <div class="btn-row">
          <button class="action-btn" id="btn-clip-w" title="Clip wall ends cleanly behind any road & sidewalk">Clip to Sidewalk</button>
          <button class="action-btn" id="btn-join-w" title="Snap wall endpoints to nearest wall or building corner">Join Corners</button>
        </div>
      ` : ''}
      <div class="hint">Drag square handles on the 2D canvas to reshape this wall live.</div>
      <button class="action-btn danger" id="btn-del-w">Delete Wall</button>
    `
    $('inp-wtype').onchange = e => {
      w.wallType = e.target.value
      commitAction(`Wall → ${WALL_TYPES[e.target.value]?.label || e.target.value}`, '╬')
      rebuildAll()
    }
    $('inp-wpan').onpointerdown = () => history.begin(`Resize ${spec.label} Panels`, '╬')
    $('inp-wpan').oninput = e => {
      w.panelWidth = Number(e.target.value)
      $('lbl-wpan').textContent = w.panelWidth.toFixed(1) + 'm'
      rebuildAll()
    }
    $('inp-wpan').onchange = e => {
      if (!history.pending) history.begin(`Resize ${spec.label} Panels`, '╬')
      history.commitPending(state.scene, state.selection, `Panel Width → ${Number(e.target.value).toFixed(1)}m`)
    }
    const trimEnd = (fromStart) => {
      if (!w.points || w.points.length < 2) return
      const i0 = fromStart ? 0 : w.points.length - 1
      const i1 = fromStart ? 1 : w.points.length - 2
      const a = w.points[i0], b = w.points[i1]
      const d = Math.hypot(b.x - a.x, b.z - a.z)
      if (d <= 0.65 && w.points.length > 2) {
        w.points.splice(i0, 1)
      } else if (d > 0.65) {
        const t = 0.5 / d
        a.x = +(a.x + (b.x - a.x) * t).toFixed(2)
        a.z = +(a.z + (b.z - a.z) * t).toFixed(2)
      }
      commitAction(`Trim ${spec.label} (${fromStart ? 'Start' : 'End'} −0.5m)`, '╬')
      rebuildAll()
    }
    if ($('btn-trim-s')) $('btn-trim-s').onclick = () => trimEnd(true)
    if ($('btn-trim-e')) $('btn-trim-e').onclick = () => trimEnd(false)
    if ($('btn-clip-w')) $('btn-clip-w').onclick = () => {
      const roads = (state.solved?.roadNetwork?.roads || []).filter(r => !r.isPavementBand)
      const ptHitsSidewalk = (px, pz) => {
        for (const r of roads) {
          const req = r.halfW + (r.sidewalkW || 0) + 0.35
          for (let i = 0; i + 1 < r.pts.length; i++) {
            const ax = r.pts[i][0], az = r.pts[i][1], bx = r.pts[i + 1][0], bz = r.pts[i + 1][1]
            const vx = bx - ax, vz = bz - az, l2 = vx * vx + vz * vz
            const t = l2 > 1e-6 ? Math.max(0, Math.min(1, ((px - ax) * vx + (pz - az) * vz) / l2)) : 0
            if (Math.hypot(px - (ax + vx * t), pz - (az + vz * t)) < req) return true
          }
        }
        return false
      }
      // Pull each protruding end back in 0.25m increments until cleanly behind the sidewalk!
      for (const fromStart of [true, false]) {
        for (let step = 0; step < 60 && w.points.length >= 2; step++) {
          const i0 = fromStart ? 0 : w.points.length - 1
          const i1 = fromStart ? 1 : w.points.length - 2
          const a = w.points[i0], b = w.points[i1]
          if (!ptHitsSidewalk(a.x, a.z)) break
          const d = Math.hypot(b.x - a.x, b.z - a.z)
          if (d <= 0.35 && w.points.length > 2) w.points.splice(i0, 1)
          else if (d > 0.35) {
            const t = 0.25 / d
            a.x = +(a.x + (b.x - a.x) * t).toFixed(2)
            a.z = +(a.z + (b.z - a.z) * t).toFixed(2)
          } else break
        }
      }
      commitAction(`Clip ${spec.label} to Sidewalk`, '╬')
      rebuildAll()
    }
    if ($('btn-join-w')) $('btn-join-w').onclick = () => {
      const targets = []
      for (const oth of state.scene.walls || []) {
        if (oth === w) continue
        const opts = oth.points || oth.nodes || []
        if (opts.length) { targets.push(opts[0]); targets.push(opts[opts.length - 1]) }
      }
      for (const aw of state.solved?.urban?.autoWalls || []) {
        targets.push({ x: aw.ax, z: aw.az }, { x: aw.bx, z: aw.bz })
      }
      for (const endIdx of [0, w.points.length - 1]) {
        const pt = w.points[endIdx]
        let best = null, bestD = 3.2
        for (const t of targets) {
          const d = Math.hypot(pt.x - t.x, pt.z - t.z)
          if (d > 0.05 && d < bestD) { bestD = d; best = t }
        }
        if (best) { pt.x = +best.x.toFixed(2); pt.z = +best.z.toFixed(2) }
      }
      commitAction(`Join ${spec.label} Corners`, '╬')
      rebuildAll()
    }
    $('btn-del-w').onclick = () => {
      state.scene.walls = state.scene.walls.filter(x => x.uid !== w.uid)
      state.selection = null
      commitAction(`Delete ${spec.label}`, '⌫')
      rebuildAll()
    }
    return
  }

  if (sel.kind === 'stroke') {
    const s = state.scene.strokes.find(x => x.uid === sel.uid)
    if (!s) { el.innerHTML = ''; return }
    const gt = GROUND_TYPES[s.groundType] || GROUND_TYPES.road_tarmac
    el.innerHTML = `
      <div class="insp-head"><span class="dot" style="background:${gt.color}"></span><b>Vector Road / Zone</b></div>
      <div class="field"><label>Surface Type</label>
        <select id="inp-gtype">
          ${Object.values(GROUND_TYPES).map(g => `<option value="${g.id}" ${g.id === s.groundType ? 'selected' : ''}>${g.label}</option>`).join('')}
        </select>
      </div>
      <label class="range-row"><span>Width: <b id="lbl-sw">${s.width || gt.width}m</b></span>
        <input type="range" id="inp-sw" min="2" max="24" step="0.5" value="${s.width || gt.width}">
      </label>
      <div class="hint">Drag white anchors or cyan Bezier handles in 2D to reshape smoothly (Alt-drag breaks symmetry).</div>
      <button class="action-btn danger" id="btn-del-s">Delete Stroke</button>
    `
    $('inp-gtype').onchange = e => {
      s.groundType = e.target.value
      commitAction(`Surface → ${GROUND_TYPES[e.target.value]?.label || e.target.value}`, '✒')
      rebuildAll()
    }
    $('inp-sw').onpointerdown = () => history.begin(`Resize ${gt.label}`, '✒')
    $('inp-sw').oninput = e => { s.width = Number(e.target.value); $('lbl-sw').textContent = s.width + 'm'; rebuildAll() }
    $('inp-sw').onchange = e => {
      if (!history.pending) history.begin(`Resize ${gt.label}`, '✒')
      history.commitPending(state.scene, state.selection, `Resize ${gt.label} (${e.target.value}m)`)
    }
    $('btn-del-s').onclick = () => {
      state.scene.strokes = state.scene.strokes.filter(x => x.uid !== s.uid)
      state.selection = null
      commitAction(`Delete ${gt.label}`, '⌫')
      rebuildAll()
    }
    return
  }

  if (sel.kind === 'prop') {
    const p = state.scene.props.find(x => x.uid === sel.uid)
    if (!p) { el.innerHTML = ''; return }
    const deg = Math.round(((p.angle || 0) * 180 / Math.PI) % 360)
    el.innerHTML = `
      <div class="insp-head"><b>${p.title || p.assetId}</b>
        <button class="mini-btn" id="btn-fly-p">Fly To</button>
      </div>
      <label class="range-row"><span>Rotation: <b id="lbl-rot">${deg}°</b></span>
        <input type="range" id="inp-rot" min="0" max="359" step="5" value="${(deg + 360) % 360}">
      </label>
      <label class="range-row"><span>Scale: <b id="lbl-sc">${(p.scale || 1).toFixed(2)}×</b></span>
        <input type="range" id="inp-sc" min="0.5" max="2.5" step="0.05" value="${p.scale || 1}">
      </label>
      <div class="btn-row">
        <button class="action-btn" id="btn-dup-p">Duplicate</button>
        <button class="action-btn danger" id="btn-del-p">Delete</button>
      </div>
    `
    $('btn-fly-p').onclick = () => view3d?.focusPoint(p.x, p.z, 12, 8)
    $('inp-rot').onpointerdown = () => history.begin(`Rotate ${p.title || p.assetId}`, '↻')
    $('inp-rot').oninput = e => { p.angle = Number(e.target.value) * Math.PI / 180; $('lbl-rot').textContent = e.target.value + '°'; rebuildAll() }
    $('inp-rot').onchange = e => {
      if (!history.pending) history.begin(`Rotate ${p.title || p.assetId}`, '↻')
      history.commitPending(state.scene, state.selection, `Rotate ${p.title || p.assetId} (${e.target.value}°)`)
    }
    $('inp-sc').onpointerdown = () => history.begin(`Scale ${p.title || p.assetId}`, '⤢')
    $('inp-sc').oninput = e => { p.scale = Number(e.target.value); $('lbl-sc').textContent = p.scale.toFixed(2) + '×'; rebuildAll() }
    $('inp-sc').onchange = e => {
      if (!history.pending) history.begin(`Scale ${p.title || p.assetId}`, '⤢')
      history.commitPending(state.scene, state.selection, `Scale ${p.title || p.assetId} (${Number(e.target.value).toFixed(2)}×)`)
    }
    $('btn-dup-p').onclick = () => {
      const copy = { ...p, uid: 'p_' + Date.now().toString(36), x: p.x + 1.5, z: p.z + 1.5 }
      state.scene.props.push(copy)
      state.selection = { kind: 'prop', uid: copy.uid }
      commitAction(`Duplicate ${p.title || p.assetId}`, '⬡')
      rebuildAll()
    }
    $('btn-del-p').onclick = () => {
      state.scene.props = state.scene.props.filter(x => x.uid !== p.uid)
      state.selection = null
      commitAction(`Delete ${p.title || p.assetId}`, '⌫')
      rebuildAll()
    }
    return
  }

  if (sel.kind === 'marker') {
    const m = state.scene.markers.find(x => x.uid === sel.uid)
    if (!m) { el.innerHTML = ''; return }
    el.innerHTML = `
      <div class="insp-head"><b>Raid Marker</b></div>
      <div class="field"><label>Marker Kind</label>
        <select id="inp-mkind">
          ${Object.values(MARKER_TYPES).map(mt => `<option value="${mt.id}" ${mt.id === m.kind ? 'selected' : ''}>${mt.label}</option>`).join('')}
        </select>
      </div>
      <div class="field"><label>Label</label><input type="text" id="inp-mlabel" value="${m.label || ''}"></div>
      <button class="action-btn danger" id="btn-del-m">Delete Marker</button>
    `
    $('inp-mkind').onchange = e => {
      m.kind = e.target.value
      commitAction(`Marker → ${MARKER_TYPES[e.target.value]?.label || e.target.value}`, '⚑')
      rebuildAll()
    }
    $('inp-mlabel').onchange = e => {
      m.label = e.target.value
      commitAction(`Rename Marker "${m.label}"`, '⚑')
      rebuildAll()
    }
    $('btn-del-m').onclick = () => {
      state.scene.markers = state.scene.markers.filter(x => x.uid !== m.uid)
      state.selection = null
      commitAction(`Delete ${m.label || 'Marker'}`, '⌫')
      rebuildAll()
    }
  }
}

// ---------------------------------------------------------------------------
// BOOTSTRAP
// ---------------------------------------------------------------------------
async function init() {
  history.onChange(renderHistory)

  // 1. Initialize 3D WebGL2 Flyover Viewport
  view3d = new Viewport3D($('canvas-3d'), cam => {
    if (canvas2d) canvas2d.cam3d = { ...cam }
  })

  // 2. Initialize 2D Vector & Townscaper Paint Canvas
  canvas2d = new Canvas2D($('canvas-2d'), state, {
    beginCommand: (label, icon) => history.begin(label, icon),
    commitCommand: (label, icon) => commitAction(label, icon),
    commitPending: (overrideLabel) => history.commitPending(state.scene, state.selection, overrideLabel),
    onSceneChange: rebuildAll,
    onSelect: sel => { state.selection = sel; renderInspector() },
    setTool,
    dropAssetAt,
    moveCam3D: (wx, wz) => view3d.setCameraPos(wx, wz),
    onPointerCoords: (wx, wz, gx, gz) => {
      $('stat-coords').textContent = `X ${wx.toFixed(1)}m · Z ${wz.toFixed(1)}m  (Cell ${gx}, ${gz})`
    }
  })

  // 3. Tool rail buttons & hotkeys
  document.querySelectorAll('.tool-btn').forEach(btn => {
    btn.onclick = () => setTool(btn.dataset.tool)
  })
  window.addEventListener('keydown', e => {
    if (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT' || e.target.tagName === 'TEXTAREA') return
    if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'z') {
      e.preventDefault(); if (e.shiftKey) redo(); else undo(); return
    }
    if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'y') {
      e.preventDefault(); redo(); return
    }
    const k = e.key.toLowerCase()
    if (k === 'v') setTool('select')
    else if (k === 'b') setTool('building')
    else if (k === 'r') {
      if (state.tool === 'asset' && state.stampAsset) {
        state.stampAngle = ((state.stampAngle || 0) + Math.PI / 4) % (Math.PI * 2)
      } else if (state.selection?.kind === 'prop') {
        const p = state.scene.props.find(x => x.uid === state.selection.uid)
        if (p) {
          p.angle = ((p.angle || 0) + Math.PI / 4) % (Math.PI * 2)
          commitAction(`Rotate ${p.title || p.assetId}`, '↻')
          rebuildAll()
        }
      } else setTool('room')
    }
    else if (k === 'w' && !view3d.focused) setTool('wall')
    else if (k === 'd' && !view3d.focused) setTool('door')
    else if (k === 'p') setTool('pen')
    else if (k === 'f') setTool('freehand')
    else if (k === 'a' && !view3d.focused) setTool('asset')
    else if (k === 'h') $('btn-history')?.click()
    else if (k === 'x') $('btn-roofs').click()
    else if (k === 'c') $('btn-pathways').click()
    else if (k === '0' || e.key === 'Home') { centreView2D(); centreView3D(false) }
    else if (k === 'backspace' || k === 'delete') {
      const sel = state.selection
      if (!sel) return
      if (sel.kind === 'building') {
        const b = state.solved?.buildings?.find(x => x.baseId === sel.buildingId || x.id === sel.buildingId)
        if (b) {
          for (const bc of b.cells) delete state.scene.cells[bc.key]
          if (state.scene.transforms) delete state.scene.transforms[b.baseId]
          state.selection = null
          commitAction(`Delete ${b.type.label}`, '⌫')
          rebuildAll()
        }
      } else if (sel.kind === 'prop') {
        const p = state.scene.props.find(x => x.uid === sel.uid)
        state.scene.props = state.scene.props.filter(x => x.uid !== sel.uid)
        state.selection = null
        commitAction(`Delete ${p?.title || 'Prop'}`, '⌫')
        rebuildAll()
      } else if (sel.kind === 'wall') {
        state.scene.walls = state.scene.walls.filter(x => x.uid !== sel.uid)
        state.selection = null
        commitAction('Delete Wall', '⌫')
        rebuildAll()
      } else if (sel.kind === 'stroke') {
        state.scene.strokes = state.scene.strokes.filter(x => x.uid !== sel.uid)
        state.selection = null
        commitAction('Delete Road / Zone', '⌫')
        rebuildAll()
      } else if (sel.kind === 'marker') {
        const m = state.scene.markers.find(x => x.uid === sel.uid)
        state.scene.markers = state.scene.markers.filter(x => x.uid !== sel.uid)
        state.selection = null
        commitAction(`Delete ${m?.label || 'Marker'}`, '⌫')
        rebuildAll()
      }
    }
  })

  // 4. Top Bar Controls (Cutaway, Roofs, Lighting, Pathways, Split Layout, Save/Load/Reset)
  $('btn-pathways').onclick = e => {
    state.showPathways = !state.showPathways
    e.currentTarget.classList.toggle('active', state.showPathways)
  }
  $('btn-roofs').onclick = e => {
    view3d.showRoofs = !view3d.showRoofs
    if (view3d.showRoofs) {
      // Reset slice plane to Full when turning roofs back ON so roofs NEVER float above sliced walls!
      view3d.cutY = 999
      $('rng-cut').value = '16'
      $('lbl-cut').textContent = 'Full'
    }
    e.currentTarget.classList.toggle('active', !view3d.showRoofs)
    e.currentTarget.textContent = view3d.showRoofs ? 'Roofs: ON' : 'Roofs: OFF'
  }
  $('rng-cut').oninput = e => {
    const v = Number(e.target.value)
    view3d.cutY = v >= 16 ? 999 : v
    if (v < 16) {
      view3d.showRoofs = false
      $('btn-roofs').classList.add('active')
      $('btn-roofs').textContent = 'Roofs: OFF'
    }
    $('lbl-cut').textContent = v >= 16 ? 'Full' : v.toFixed(1) + 'm'
  }
  $('sel-light').onchange = e => { view3d.lighting = Number(e.target.value) }
  $('btn-undo').onclick = undo
  $('btn-redo').onclick = redo
  $('btn-history').onclick = e => {
    state.showHistory = !state.showHistory
    e.currentTarget.classList.toggle('active', state.showHistory)
    $('history-drawer')?.classList.toggle('collapsed', !state.showHistory)
  }
  $('btn-hist-clear').onclick = () => history.clearToCurrent()
  $('btn-centre').onclick = () => { centreView2D(); centreView3D(false) }
  $('btn-centre-2d').onclick = () => centreView2D()
  $('btn-centre-3d').onclick = () => centreView3D(false)
  $('btn-topdown-3d').onclick = () => centreView3D(true)
  $('btn-districts').onclick = e => {
    state.showDistricts = !state.showDistricts
    e.currentTarget.classList.toggle('active', state.showDistricts)
  }
  const loadMapPreset = (val) => {
    state.solveCache = null
    let label = 'Blank District'
    if (val === 'wherry') { state.scene = createWherryQuayMap(); label = 'Map 1 · Wherry Quay' }
    else if (val === 'ramparts') { state.scene = createTowerRampartsMap(); label = 'Map 2 · Tower Ramparts' }
    else if (val === 'demo') { state.scene = createStarterTown(); label = 'Demo Town' }
    else state.scene = { name: 'new-district', cells: {}, strokes: [], walls: [], props: [], markers: [], districts: [], transforms: {} }
    state.selection = null
    syncMapPresetUI()
    commitAction(`Load ${label}`, '🗺')
    rebuildAll(true)
    setTimeout(() => {
      canvas2d.fitToScene()
      if (val === 'wherry') view3d.focusPoint(15, -10, 95, 58)
      else if (val === 'ramparts') view3d.focusPoint(0, -10, 95, 58)
      else view3d.focusPoint(4, 2, 34, 24)
    }, 50)
  }
  $('sel-preset').onchange = e => loadMapPreset(e.target.value)
  document.querySelectorAll('#map-picker .mp-btn').forEach(btn => {
    btn.onclick = () => loadMapPreset(btn.dataset.map)
  })
  $('btn-save').onclick = async () => {
    const name = prompt('Save district name:', state.scene.name || 'custom-district')
    if (!name) return
    state.scene.name = name
    const res = await fetch('/api/save', {
      method: 'POST', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ name, scene: state.scene })
    })
    const out = await res.json()
    $('stat-coords').textContent = `Saved → ${out.file}`
  }
  $('btn-load').onclick = async () => {
    const res = await fetch('/api/saves')
    const { saves } = await res.json()
    if (!saves.length) { alert('No saved districts yet in tools/editor/saves/'); return }
    const pick = prompt('Saved districts:\n' + saves.join(', ') + '\n\nEnter name to load:', saves[0])
    if (!pick) return
    const loaded = await fetch('/api/load?name=' + encodeURIComponent(pick))
    if (!loaded.ok) { alert('Save not found'); return }
    state.scene = await loaded.json()
    state.selection = null
    syncMapPresetUI()
    commitAction(`Load Save · ${pick}`, '📂')
    rebuildAll(true)
    setTimeout(() => canvas2d.fitToScene(), 50)
  }

  // Layout switcher (Split / 2D / 3D)
  document.querySelectorAll('[data-layout]').forEach(btn => {
    btn.onclick = () => {
      document.querySelectorAll('[data-layout]').forEach(x => x.classList.remove('active'))
      btn.classList.add('active')
      $('workspace').dataset.layout = btn.dataset.layout
    }
  })

  // 5. Load full Asset Catalogue from Node server
  try {
    const res = await fetch('/api/assets/catalogue')
    state.catalogue = await res.json()
  } catch (err) {
    console.warn('Could not load asset catalogue:', err)
  }

  renderPalette()
  renderHistory()
  rebuildAll()
  window.__studio = { state, view3d, canvas2d, history, rebuildAll, loadMapPreset }
  setTimeout(() => {
    canvas2d.fitToScene()
    view3d.focusPoint(-2, -1, 44, 24)
  }, 60)
}

init()
