// Declarative Architectural Floorplan & Interior Layout Rule Engine
// Synthesizes Project Zomboid BuildingEd roomdefs, Neufert Architects' Data,
// Open-Plan FOH/BOH ratios, and Pairwise / Split-Grammar furniture rules.
import { CELL_SIZE, FURNITURE_SPECS } from './catalogue.js'

const PI = Math.PI

// Pattern Registry — inspectable in UI and selectable per room!
export const LAYOUT_PATTERNS = {
  axial_pews: {
    id: 'axial_pews', label: 'Axial Procession & Pew Rows',
    summary: 'Focal Altar centered on rear axis flanked by Lectern & Organ; symmetrical pew rows facing Altar with >=2.0m central aisle.'
  },
  retail_grid: {
    id: 'retail_grid', label: 'Retail Grid & Cash-Wrap',
    summary: 'Open decompression zone inside entry; flush perimeter shelving; checkout counter on entry sightline; parallel double-sided aisles.'
  },
  hospitality_dining: {
    id: 'hospitality_dining', label: 'Hospitality Dining & Booths',
    summary: 'Window-hugging booths along glazed streetfront; service bar/counter facing kitchen pass; aligned center dining tables.'
  },
  laundry_banks: {
    id: 'laundry_banks', label: 'Laundromat Utility Banks',
    summary: 'Continuous flush washer banks along plumbing walls; central folding-table island with >=1.65m cart aisles.'
  },
  pairwise_living: {
    id: 'pairwise_living', label: 'Pairwise Living Group',
    summary: 'TV media console anchored on primary solid wall; sofa placed directly facing TV with centered coffee table.'
  },
  studio_compact: {
    id: 'studio_compact', label: 'Studio Multi-Zone Living',
    summary: 'Bed tucked in deepest corner out of entry sightline; kitchenette wall; pairwise sofa+TV front zone; bookcase visual screen.'
  },
  kitchen_line: {
    id: 'kitchen_line', label: 'Kitchen Work Triangle',
    summary: 'Range, cold storage, and cupboards flushed along perimeter walls with optional center prep counter.'
  },
  workshop_bay: {
    id: 'workshop_bay', label: 'Linear Workshop & Safety Ring',
    summary: 'Hero floor equipment (car lift / sawbench / lathe) centered in open bay with 360-degree clearance; tool chests & benches on solid walls.'
  },
  warehouse_racks: {
    id: 'warehouse_racks', label: 'Industrial Racking & Forklift Aisles',
    summary: 'Flush perimeter heavy racking/boilers + aligned central rack islands with wide forklift lanes.'
  },
  bedroom_private: {
    id: 'bedroom_private', label: 'Private Bedroom Layout',
    summary: 'Bed headboard flush on quiet rear solid wall clear of doors; wardrobe & desk on adjacent wall.'
  },
  office_service: {
    id: 'office_service', label: 'Service Counter / Office / Clinic',
    summary: 'Desk, concierge, dispensary, arcade bank, or wet fixtures aligned to room function and entry sightline.'
  }
}

// Default roomType -> layout pattern mapping
export const ROOM_TO_PATTERN = {
  nave: 'axial_pews',
  chancel: 'axial_pews',
  showroom: 'retail_grid',
  shopfront: 'retail_grid',
  retail_aisles: 'retail_grid',
  reading_room: 'retail_grid',
  forecourt: 'retail_grid',
  counter_bay: 'office_service',
  dining_floor: 'hospitality_dining',
  bar_floor: 'hospitality_dining',
  laundry_hall: 'laundry_banks',
  living_room: 'pairwise_living',
  studio_living: 'studio_compact',
  kitchen: 'kitchen_line',
  vehicle_bay: 'workshop_bay',
  saw_hall: 'workshop_bay',
  machine_shop: 'workshop_bay',
  home_garage_room: 'workshop_bay',
  garden_shed_room: 'workshop_bay',
  warehouse_bay: 'warehouse_racks',
  storeroom: 'warehouse_racks',
  cold_store: 'warehouse_racks',
  boiler_room: 'warehouse_racks',
  bedroom: 'bedroom_private',
  bathroom: 'office_service',
  back_office: 'office_service',
  entry_hall: 'office_service',
  waiting_room: 'office_service',
  dispensary: 'office_service',
  arcade_floor: 'office_service',
  vestry: 'office_service'
}

export function getPatternForRoom(room) {
  const ov = room.cells[0]?.patternOverride
  if (ov && LAYOUT_PATTERNS[ov]) return ov
  return ROOM_TO_PATTERN[room.type] || 'office_service'
}

function makeCand(name, roomId, cx, cz, angle, isWall = false) {
  const fSpec = FURNITURE_SPECS[name]
  if (!fSpec) return null
  const rot90 = Math.abs(Math.sin(angle)) > 0.5
  const w = rot90 ? fSpec.d : fSpec.w
  const d = rot90 ? fSpec.w : fSpec.d
  return {
    name, roomId,
    cx, cz, w, d, h: fSpec.h,
    localW: fSpec.w, localD: fSpec.d,
    angle,
    standX: cx + Math.sin(angle) * (fSpec.d * 0.5 + 0.65),
    standZ: cz + Math.cos(angle) * (fSpec.d * 0.5 + 0.65),
    loot: fSpec.loot,
    isWall
  }
}

// Helper: place an item flush against a wall slot (testing centered & flush corner-tucked offsets)
function tryOnWallSlot(name, room, slot, tryPlace, offsets = [0, -0.35, 0.35, -0.68, 0.68, -0.95, 0.95], opts = {}) {
  const fSpec = FURNITURE_SPECS[name]
  if (!fSpec) return null
  if (slot.isGlass && !opts.allowGlass && fSpec.h > 1.55) return null
  const inset = slot.wallThick + fSpec.d * 0.5 + 0.03
  for (const off of offsets) {
    const cx = slot.wx + slot.inX * inset + (slot.isH ? off : 0)
    const cz = slot.wz + slot.inZ * inset + (slot.isH ? 0 : off)
    const cand = makeCand(name, room.id, cx, cz, slot.angle, true)
    if (cand && tryPlace(cand, { isWall: true, slot, ...opts })) return cand
  }
  return null
}

// Helper: group collinear adjacent wallSlots into continuous straight wall runs (6m, 9m, 12m...)
// and pack items FLUSH side-by-side (0.04m gap!) just like real shelves, washer banks & booths!
function fillWallBank(itemsList, room, slots, tryPlace, maxCount, opts = {}) {
  if (!slots.length || !itemsList.length) return 0
  // Group collinear wall slots that share the same normal (inX, inZ) and plane line
  const groups = new Map()
  for (const s of slots) {
    const plane = s.isH ? Math.round(s.wz * 10) : Math.round(s.wx * 10)
    const gk = `${s.inX},${s.inZ}:${plane}`
    if (!groups.has(gk)) groups.set(gk, [])
    groups.get(gk).push(s)
  }

  let placed = 0
  for (const list of groups.values()) {
    if (placed >= maxCount) break
    const isH = list[0].isH
    list.sort((a, b) => (isH ? a.wx - b.wx : a.wz - b.wz))

    // Split into contiguous adjacent spans (touching 3.0m slots)
    const runs = []
    let cur = [list[0]]
    for (let i = 1; i < list.length; i++) {
      const prev = cur[cur.length - 1]
      const dist = isH ? Math.abs(list[i].wx - prev.wx) : Math.abs(list[i].wz - prev.wz)
      if (dist <= CELL_SIZE + 0.15) cur.push(list[i])
      else { runs.push(cur); cur = [list[i]] }
    }
    runs.push(cur)

    for (const run of runs) {
      if (placed >= maxCount) break
      const s0 = run[0], sN = run[run.length - 1]
      const uStart = (isH ? s0.wx : s0.wz) - CELL_SIZE * 0.5 + 0.28
      const uEnd = (isH ? sN.wx : sN.wz) + CELL_SIZE * 0.5 - 0.28
      const planePos = isH ? s0.wz : s0.wx
      const anyGlass = run.some(s => s.isGlass)

      let cursor = uStart
      let attempts = 0
      while (cursor < uEnd - 0.45 && placed < maxCount && attempts < 20) {
        attempts++
        const avail = uEnd - cursor + 0.04
        // Auto-downgrade Rule #7: start with next item in itemsList; if too wide or too tall for glass,
        // pick the first fitting smaller item in itemsList!
        let useName = null
        for (let k = 0; k < itemsList.length; k++) {
          const candName = itemsList[(placed + k) % itemsList.length]
          const sp = FURNITURE_SPECS[candName]
          if (!sp) continue
          if (anyGlass && !opts.allowGlass && sp.h > 1.55) continue
          if (sp.w <= avail) { useName = candName; break }
        }
        if (!useName) break
        const sp = FURNITURE_SPECS[useName]

        const uMid = cursor + sp.w * 0.5
        const inset = s0.wallThick + sp.d * 0.5 + 0.03
        const cx = isH ? uMid : planePos + s0.inX * inset
        const cz = isH ? planePos + s0.inZ * inset : uMid
        const cand = makeCand(useName, room.id, cx, cz, s0.angle, true)
        if (cand && tryPlace(cand, { isWall: true, slot: s0, ...opts })) {
          placed++
          cursor += sp.w + 0.05 // Pack next unit FLUSH side-by-side (5cm seam — zero snag gap!)
        } else {
          // Try a smaller fallback item at this same cursor if the large one hit a doorway/spine
          let fallbackPlaced = false
          for (const altName of itemsList) {
            if (altName === useName) continue
            const asp = FURNITURE_SPECS[altName]
            if (!asp || asp.w >= sp.w || asp.w > avail) continue
            if (anyGlass && !opts.allowGlass && asp.h > 1.55) continue
            const aMid = cursor + asp.w * 0.5
            const aInset = s0.wallThick + asp.d * 0.5 + 0.03
            const ax = isH ? aMid : planePos + s0.inX * aInset
            const az = isH ? planePos + s0.inZ * aInset : aMid
            const ac = makeCand(altName, room.id, ax, az, s0.angle, true)
            if (ac && tryPlace(ac, { isWall: true, slot: s0, ...opts })) {
              placed++
              cursor += asp.w + 0.05
              fallbackPlaced = true
              break
            }
          }
          if (!fallbackPlaced) cursor += 0.50
        }
      }
    }
  }
  return placed
}

// ============================================================================
// MASTER PATTERN EXECUTOR (Called per room by wfc-solver.js!)
// ============================================================================
export function applyRoomPattern(ctx) {
  const { room, building, streetDir, wallSlots, tryPlace, entryPos, seed } = ctx
  const pattern = getPatternForRoom(room)
  room.pattern = pattern
  const spec = room.spec
  const b = room.bounds
  const nx = streetDir.dx, nz = streetDir.dz // points toward street front
  const rearAngle = Math.atan2(nx, nz) // faces toward street (back against rear wall)
  const frontAngle = Math.atan2(-nx, -nz) // faces toward rear / altar (back to street)

  // Partition wallSlots semantically: street-window walls, rear focal walls, side solid walls
  const windowSlots = wallSlots.filter(s => s.isGlass)
  const solidSlots = wallSlots.filter(s => !s.isGlass)
  const rearSlots = solidSlots.filter(s => s.inX === nx && s.inZ === nz) // back wall facing street
  const sideSlots = solidSlots.filter(s => !(s.inX === nx && s.inZ === nz))
  const farSlots = [...solidSlots].sort((a, z) =>
    Math.hypot(z.wx - entryPos.x, z.wz - entryPos.z) - Math.hypot(a.wx - entryPos.x, a.wz - entryPos.z))
  const nearSlots = [...solidSlots].sort((a, z) =>
    Math.hypot(a.wx - entryPos.x, a.wz - entryPos.z) - Math.hypot(z.wx - entryPos.x, z.wz - entryPos.z))

  // --------------------------------------------------------------------------
  // 1. AXIAL PROCESSION & PEW ROWS (Church Nave & Chancel)
  // --------------------------------------------------------------------------
  if (pattern === 'axial_pews') {
    if (room.type === 'chancel') {
      // Anchor Altar centered on the deepest focal wall facing the Nave!
      const sortedRear = [...rearSlots, ...farSlots].sort((a, z) =>
        Math.hypot(a.wx - b.cx, a.wz - b.cz) - Math.hypot(z.wx - b.cx, z.wz - b.cz))
      for (const s of sortedRear) {
        if (tryOnWallSlot('prop:altar', room, s, tryPlace, [0])) break
      }
      for (const s of sortedRear) {
        if (tryOnWallSlot('prop:organ', room, s, tryPlace, [0, -0.4, 0.4])) break
      }
      // Lectern slightly forward-right of altar
      for (const off of [[1.4, 0], [-1.4, 0], [0, 0]]) {
        const c = makeCand('prop:lectern', room.id, b.cx + off[0], b.cz + off[1], rearAngle, false)
        if (c && tryPlace(c, { isWall: false })) break
      }
      return
    }
    // Nave: Split Grammar placing symmetrical left/right PEW ROWS all facing the Altar (frontAngle)!
    const alongAxis = Math.abs(nz) > 0.5 // Street is N/S -> processional axis runs along Z, rows flank along X
    const aisleHalf = 1.15 // >= 2.3m central processional aisle!
    const pewSpec = FURNITURE_SPECS['prop:pew']
    const rowStep = 2.05 // comfortable knee + combat clearance between pew rows
    const minRow = (alongAxis ? b.z0 : b.x0) + 1.4
    const maxRow = (alongAxis ? b.z1 : b.x1) - 1.4
    const centerCross = alongAxis ? b.cx : b.cz

    for (let pos = minRow; pos <= maxRow; pos += rowStep) {
      for (const sideSign of [-1, 1]) {
        const lateral = centerCross + sideSign * (aisleHalf + pewSpec.w * 0.5 + 0.15)
        const px = alongAxis ? lateral : pos
        const pz = alongAxis ? pos : lateral
        const cand = makeCand('prop:pew', room.id, px, pz, frontAngle, false)
        if (cand) tryPlace(cand, { isWall: false, allowRowTight: true })
      }
    }
    // Font near entry wall
    for (const s of nearSlots) {
      if (tryOnWallSlot('prop:font', room, s, tryPlace, [0, -0.5, 0.5])) break
    }
    return
  }

  // --------------------------------------------------------------------------
  // 2. RETAIL GRID & CASH-WRAP (Video Store, Book Shop, Library, Corner Grocer)
  // --------------------------------------------------------------------------
  if (pattern === 'retail_grid') {
    const isVideo = room.type === 'showroom'
    const isBooks = room.type === 'reading_room'
    const isFuel = room.type === 'forecourt'
    const wallRack = isVideo ? 'tapes' : isBooks ? 'books' : isFuel ? 'oilrack' : 'prop:shop-shelves'
    const wallAlt = isVideo ? 'screens' : isBooks ? 'card_catalogue' : isFuel ? 'prop:chest-freezer' : 'prop:chest-freezer'
    const gondola = isVideo ? 'tape_gondola' : isBooks ? (room.cells.length >= 6 ? 'reading_table' : 'double_stacks') : 'retail_gondola'

    // A) Cash-wrap counter near front-side sightline (past 2.0m decompression zone!)
    if (!isBooks || room.cells.length <= 5) {
      let placedCounter = false
      for (const s of nearSlots) {
        if (tryOnWallSlot('counter', room, s, tryPlace, [0, -0.3, 0.3])) { placedCounter = true; break }
      }
      if (!placedCounter) {
        for (const s of sideSlots) {
          if (tryOnWallSlot('tillstand', room, s, tryPlace, [0, -0.4, 0.4])) break
        }
      }
    }

    // B) Continuous flush perimeter wall shelves!
    const wallPalette = [wallRack, wallRack, wallAlt, wallRack, 'prop:vending-machine']
    fillWallBank(wallPalette, room, [...rearSlots, ...sideSlots], tryPlace, Math.max(4, room.cells.length))
    // Low displays along glazed streetfront (CRTs / produce / low shelves)
    if (windowSlots.length) {
      const winItem = isVideo ? 'screens' : isFuel ? 'prop:chest-freezer' : 'produce'
      fillWallBank([winItem], room, windowSlots, tryPlace, Math.min(2, windowSlots.length), { allowGlass: true })
    }

    // C) Parallel double-sided gondola / reading-table aisles in the wide open center!
    const gSpec = FURNITURE_SPECS[gondola]
    if (gSpec && room.cells.length >= 4) {
      const spanX = b.x1 - b.x0, spanZ = b.z1 - b.z0
      const alongX = spanX >= spanZ
      const ang = alongX ? 0 : PI / 2
      const stepAlong = gSpec.w + 1.55
      const stepAcross = gSpec.d + 1.55
      for (let gx = b.x0 + 2.2; gx <= b.x1 - 2.2; gx += (alongX ? stepAlong : stepAcross)) {
        for (let gz = b.z0 + 2.2; gz <= b.z1 - 2.2; gz += (alongX ? stepAcross : stepAlong)) {
          // Keep 2.2m retail decompression zone clear right inside entrance!
          if (Math.hypot(gx - entryPos.x, gz - entryPos.z) < 2.3) continue
          const c = makeCand(gondola, room.id, gx, gz, ang, false)
          if (c) tryPlace(c, { isWall: false })
        }
      }
    }
    return
  }

  // --------------------------------------------------------------------------
  // 3. HOSPITALITY DINING & BOOTHS (Diner, Restaurant, Bar)
  // --------------------------------------------------------------------------
  if (pattern === 'hospitality_dining') {
    if (room.type === 'bar_floor') {
      // Bar Zone: long bar counter facing the open dining floor + booths/couch on solid wall
      let barPlaced = false
      for (const s of [...rearSlots, ...sideSlots]) {
        if (tryOnWallSlot('diner_counter', room, s, tryPlace, [0])) { barPlaced = true; break }
      }
      if (!barPlaced) {
        for (const ang of [rearAngle, 0, PI / 2]) {
          const c = makeCand('diner_counter', room.id, b.cx, b.cz, ang, false)
          if (c && tryPlace(c, { isWall: false })) break
        }
      }
      fillWallBank(['diner_booth', 'couch', 'prop:cigarette-machine'], room, [...windowSlots, ...sideSlots], tryPlace, 3, { allowGlass: true })
      return
    }

    // Dining Hall:
    // A) Classic red booths lined right along the glazed streetfront windows!
    fillWallBank(['diner_booth'], room, windowSlots, tryPlace, Math.max(2, windowSlots.length), { allowGlass: true })
    // B) Service counter / Formica bar along rear wall (kitchen pass!)
    for (const s of rearSlots) {
      if (tryOnWallSlot('diner_counter', room, s, tryPlace, [0, -0.35, 0.35])) break
    }
    // C) Additional booths along solid side walls
    fillWallBank(['diner_booth', 'prop:vending-machine', 'prop:cupboard'], room, sideSlots, tryPlace, 3)
    // D) Aligned dining tables (`supper`) in the open center floor with >= 1.35m server lanes!
    const tSpec = FURNITURE_SPECS.supper
    if (room.cells.length >= 4) {
      const stepX = tSpec.w + 1.50, stepZ = tSpec.d + 1.50
      for (let gx = b.x0 + 2.1; gx <= b.x1 - 2.1; gx += stepX) {
        for (let gz = b.z0 + 2.1; gz <= b.z1 - 2.1; gz += stepZ) {
          if (Math.hypot(gx - entryPos.x, gz - entryPos.z) < 2.1) continue
          const c = makeCand('supper', room.id, gx, gz, 0, false)
          if (c) tryPlace(c, { isWall: false })
        }
      }
    }
    return
  }

  // --------------------------------------------------------------------------
  // 4. LAUNDROMAT UTILITY BANKS (Launderette)
  // --------------------------------------------------------------------------
  if (pattern === 'laundry_banks') {
    // A) Continuous flush banks of twin washers along all solid plumbing walls!
    fillWallBank(['washers'], room, [...rearSlots, ...sideSlots], tryPlace, Math.max(4, room.cells.length))
    // B) Vending / detergent & laundry rack near entry / window side
    fillWallBank(['prop:vending-machine', 'prop:laundry-rack', 'bench'], room, [...windowSlots, ...nearSlots], tryPlace, 2, { allowGlass: true })
    // C) Central folding table (`linen`) island(s) down the center with wide >= 1.65m cart aisles!
    const step = 3.2
    for (let gx = b.x0 + 2.3; gx <= b.x1 - 2.3; gx += step) {
      for (let gz = b.z0 + 2.3; gz <= b.z1 - 2.3; gz += step) {
        if (Math.hypot(gx - entryPos.x, gz - entryPos.z) < 2.0) continue
        const c = makeCand('linen', room.id, gx, gz, 0, false)
        if (c) tryPlace(c, { isWall: false })
      }
    }
    return
  }

  // --------------------------------------------------------------------------
  // 5. PAIRWISE LIVING GROUP (Living Room: TV + Facing Sofa + Coffee Table!)
  // --------------------------------------------------------------------------
  if (pattern === 'pairwise_living') {
    // A) Anchor TV media console (`screens`) on best solid wall (or along wall run!)
    let tv = null
    for (const s of [...sideSlots, ...rearSlots, ...solidSlots]) {
      tv = tryOnWallSlot('screens', room, s, tryPlace)
      if (tv) break
    }
    // B) Pairwise Facing Sofa directly opposite TV at ~2.2–2.8m viewing distance + Coffee Table!
    let sofa = null
    if (tv) {
      const fx = Math.sin(tv.angle), fz = Math.cos(tv.angle)
      const sofaAngle = (tv.angle + PI) % (PI * 2)
      for (const dist of [2.45, 2.15, 2.75, 3.05]) {
        const cand = makeCand('couch', room.id, tv.cx + fx * dist, tv.cz + fz * dist, sofaAngle, false)
        if (cand && tryPlace(cand, { isWall: false })) { sofa = cand; break }
      }
      // Fallback: place sofa flush on an opposing/adjacent solid wall if center spine blocked mid-room!
      if (!sofa) {
        const oppSlots = solidSlots.filter(s => Math.abs(((s.angle - sofaAngle + PI * 3) % (PI * 2)) - PI) < 0.2)
        for (const s of [...oppSlots, ...solidSlots]) {
          sofa = tryOnWallSlot('couch', room, s, tryPlace)
          if (sofa) break
        }
      }
      if (sofa) {
        const sfx = Math.sin(sofa.angle), sfz = Math.cos(sofa.angle)
        const tea = makeCand('tea', room.id, sofa.cx + sfx * 0.92, sofa.cz + sfz * 0.92, sofa.angle, false)
        if (tea) tryPlace(tea, { isWall: false, allowClusterWith: sofa })
      }
    } else {
      for (const s of solidSlots) if (tryOnWallSlot('couch', room, s, tryPlace)) break
    }
    // C) Bookcase, cupboard & armchair on remaining solid walls
    fillWallBank(['books', 'prop:cupboard', 'armchair'], room, [...farSlots, ...sideSlots], tryPlace, 3)
    return
  }

  // --------------------------------------------------------------------------
  // 6. STUDIO APARTMENT MULTI-ZONE (Bed tucked far + Kitchenette + Living!)
  // --------------------------------------------------------------------------
  if (pattern === 'studio_compact') {
    // A) Sightline-shielded bed in deepest corner farthest from front door!
    let bedOk = false
    for (const s of [...farSlots, ...solidSlots]) {
      if (tryOnWallSlot('bed', room, s, tryPlace)) { bedOk = true; break }
    }
    if (!bedOk) fillWallBank(['bed'], room, [...farSlots, ...solidSlots], tryPlace, 1)
    // B) Compact kitchenette (`range`) along an available solid wall away from bed
    let rangeOk = false
    for (const s of [...sideSlots, ...nearSlots, ...solidSlots]) {
      if (tryOnWallSlot('range', room, s, tryPlace)) { rangeOk = true; break }
    }
    if (!rangeOk) fillWallBank(['range'], room, [...sideSlots, ...solidSlots], tryPlace, 1)
    // C) Media console + bookcase + cupboard + sofa!
    let tv = null
    for (const s of solidSlots) {
      tv = tryOnWallSlot('screens', room, s, tryPlace, [0, -0.4, 0.4])
      if (tv) break
    }
    if (tv) {
      const fx = Math.sin(tv.angle), fz = Math.cos(tv.angle)
      const sofa = makeCand('couch', room.id, tv.cx + fx * 2.35, tv.cz + fz * 2.35, (tv.angle + PI) % (PI * 2), false)
      if (sofa) tryPlace(sofa, { isWall: false })
    }
    fillWallBank(['books', 'prop:cupboard', 'writing'], room, solidSlots, tryPlace, 3)
    return
  }

  // --------------------------------------------------------------------------
  // 7. KITCHEN WORK TRIANGLE (Commercial & Domestic Kitchens)
  // --------------------------------------------------------------------------
  if (pattern === 'kitchen_line') {
    fillWallBank(['range', 'prop:chest-freezer', 'prop:cupboard', 'produce', 'icebox'], room, [...rearSlots, ...sideSlots], tryPlace, Math.max(3, room.cells.length))
    if (room.cells.length >= 3) {
      const c = makeCand('counter', room.id, b.cx, b.cz, 0, false)
      if (c) tryPlace(c, { isWall: false })
    }
    return
  }

  // --------------------------------------------------------------------------
  // 8. LINEAR WORKSHOP & SAFETY RING (Garage, Craft Workshop, Lumber Mill)
  // --------------------------------------------------------------------------
  if (pattern === 'workshop_bay') {
    const isGarage = room.type === 'vehicle_bay'
    const isMill = room.type === 'saw_hall'
    const isHomeGarage = room.type === 'home_garage_room'
    const isShed = room.type === 'garden_shed_room'
    if (isShed) {
      fillWallBank(['prop:cupboard', 'prop:shelves', 'prop:rolling-cabinet', 'prop:workbench'], room, [...rearSlots, ...sideSlots, ...solidSlots], tryPlace, Math.max(2, room.cells.length * 2))
      return
    }
    if (isHomeGarage) {
      if (room.cells.length >= 2) {
        const bike = makeCand('prop:motorbike', room.id, b.cx, b.cz, rearAngle, false)
        if (bike) tryPlace(bike, { isWall: false })
      }
      fillWallBank(['prop:workbench', 'prop:rolling-cabinet', 'prop:parts-rack', 'prop:locker', 'oilrack', 'prop:cupboard'], room, [...rearSlots, ...sideSlots, ...solidSlots], tryPlace, Math.max(3, room.cells.length * 2))
      return
    }
    // A) Center hero floor equipment aligned to drive-in axis with 360° safety clearance!
    const hero = isGarage ? 'car_lift' : isMill ? 'sawbench' : 'prop:lathe'
    const heroAlt = isGarage ? 'prop:motorbike' : isMill ? 'planks' : 'motorstand'
    let heroPlaced = false
    for (const ang of [rearAngle, 0, PI / 2]) {
      const c = makeCand(hero, room.id, b.cx, b.cz, ang, false)
      if (c && tryPlace(c, { isWall: false })) { heroPlaced = true; break }
    }
    if (!heroPlaced) {
      for (const off of [[0, 0], [-1.5, 0], [1.5, 0], [0, -1.5], [0, 1.5]]) {
        const c = makeCand(heroAlt, room.id, b.cx + off[0], b.cz + off[1], rearAngle, false)
        if (c && tryPlace(c, { isWall: false })) break
      }
    }
    // B) Perimeter workbenches, tool chests, drill presses, welders, lumber stacks!
    const wallKit = isGarage
      ? ['prop:rolling-cabinet', 'prop:workbench', 'prop:parts-rack', 'prop:drill-press', 'drums', 'prop:locker-bank']
      : isMill
      ? ['planks', 'firewood', 'prop:workbench', 'prop:warehouse-rack', 'prop:locker-bank']
      : ['prop:rolling-cabinet', 'prop:workbench', 'weldbay', 'prop:drill-press', 'prop:compressor', 'drums']
    fillWallBank(wallKit, room, [...rearSlots, ...sideSlots], tryPlace, Math.max(5, room.cells.length))
    // Low rolling tool cabinets & drums can also sit cleanly beside shutter aprons / factory windows
    if (windowSlots.length) {
      fillWallBank(['prop:rolling-cabinet', 'drums', 'prop:compressor'], room, windowSlots, tryPlace, 2, { allowGlass: true })
    }
    // C) Secondary floor piece on large shop bays (>= 8 cells)
    if (room.cells.length >= 8) {
      for (const [ox, oz] of [[-2.4, -1.5], [2.4, -1.5], [-2.4, 1.5], [2.4, 1.5]]) {
        const c = makeCand(heroAlt, room.id, b.cx + ox, b.cz + oz, 0, false)
        if (c) tryPlace(c, { isWall: false })
      }
    }
    return
  }

  // --------------------------------------------------------------------------
  // 9. INDUSTRIAL RACKING & FORKLIFT AISLES (Warehouse, Storeroom, Cold, Boiler)
  // --------------------------------------------------------------------------
  if (pattern === 'warehouse_racks') {
    const kit = room.type === 'boiler_room'
      ? ['prop:boiler', 'mainsboard', 'prop:generator', 'prop:compressor', 'drums']
      : room.type === 'cold_store'
      ? ['icebox', 'prop:chest-freezer', 'prop:warehouse-rack', 'drums']
      : ['prop:warehouse-rack', 'prop:shelves', 'stack', 'drums', 'prop:locker-bank', 'prop:crate']
    fillWallBank(kit, room, [...rearSlots, ...sideSlots], tryPlace, Math.max(4, room.cells.length))
    if (windowSlots.length) {
      fillWallBank(['stack', 'drums', 'prop:crate', 'prop:chest-freezer'], room, windowSlots, tryPlace, 2, { allowGlass: true })
    }
    if (room.cells.length >= 6) {
      const rack = room.type === 'warehouse_bay' ? 'prop:warehouse-rack' : 'trolley'
      for (let gx = b.x0 + 2.2; gx <= b.x1 - 2.2; gx += 3.2) {
        for (let gz = b.z0 + 2.2; gz <= b.z1 - 2.2; gz += 2.8) {
          const c = makeCand(rack, room.id, gx, gz, 0, false)
          if (c) tryPlace(c, { isWall: false })
        }
      }
    }
    return
  }

  // --------------------------------------------------------------------------
  // 10. PRIVATE BEDROOM LAYOUT (supports both headboard-on-wall AND compact side-against-wall!)
  // --------------------------------------------------------------------------
  if (pattern === 'bedroom_private') {
    let bedPlaced = false
    for (const s of [...farSlots, ...rearSlots, ...sideSlots, ...solidSlots]) {
      if (tryOnWallSlot('bed', room, s, tryPlace)) { bedPlaced = true; break }
    }
    if (!bedPlaced) {
      // Fallback via flush wall bank packer
      fillWallBank(['bed'], room, [...farSlots, ...solidSlots], tryPlace, 1)
    }
    fillWallBank(['prop:cupboard', 'prop:locker', 'writing'], room, solidSlots, tryPlace, 3)
    return
  }

  // --------------------------------------------------------------------------
  // 11. SERVICE COUNTER / OFFICE / PHARMACY / BATHROOM / ARCADE / VESTRY
  // --------------------------------------------------------------------------
  if (room.type === 'bathroom') {
    for (const s of [...farSlots, ...solidSlots]) {
      if (tryOnWallSlot('bath_tub', room, s, tryPlace, [0, -0.3, 0.3])) break
    }
    for (const s of solidSlots) {
      if (tryOnWallSlot('vanity_sink', room, s, tryPlace, [0, -0.4, 0.4])) break
    }
    return
  }
  if (room.type === 'arcade_floor') {
    fillWallBank(['cabinets', 'cabinets', 'prop:vending-machine', 'prop:cigarette-machine', 'screens'],
      room, [...rearSlots, ...sideSlots], tryPlace, Math.max(5, room.cells.length))
    if (room.cells.length >= 4) {
      for (const [ox, oz] of [[0, 0], [-2.5, 0], [2.5, 0]]) {
        const c = makeCand('cabinets', room.id, b.cx + ox, b.cz + oz, rearAngle, false)
        if (c) tryPlace(c, { isWall: false })
      }
    }
    return
  }
  if (room.type === 'dispensary') {
    fillWallBank(['pharmacy', 'pharmacy', 'files', 'prop:locker-bank'], room, [...rearSlots, ...sideSlots], tryPlace, 4)
    const c = makeCand('counter', room.id, b.cx, b.cz, rearAngle, false)
    if (c) tryPlace(c, { isWall: false })
    const cart = makeCand('prop:medical-cart', room.id, b.cx + 1.8, b.cz, 0, false)
    if (cart) tryPlace(cart, { isWall: false })
    return
  }

  // Generic Service / Counter / Back Office / Entry / Waiting / Vestry
  fillWallBank(spec.wallItems || ['files', 'books', 'prop:cupboard'], room, [...rearSlots, ...sideSlots], tryPlace, Math.max(3, room.cells.length))
  for (const name of (spec.islandItems || []).slice(0, 2)) {
    const c = makeCand(name, room.id, b.cx, b.cz, rearAngle, false)
    if (c && tryPlace(c, { isWall: false })) break
  }
}
