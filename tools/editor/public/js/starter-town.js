// Starter Town Preset — showcases the modular WFC + Pathway-First Room Grammar
// with a winding Bezier high street, Video Store, Launderette, Diner, Book Shop,
// Church, Gas Station, Residential House, Mechanic's Garage, Lumber Mill, fenced yards, and real GLB props!
import { keyOf } from './wfc-solver.js'

export function createStarterTown() {
  const cells = {}
  const paintRect = (buildingId, type, x0, z0, w, d, extra = {}) => {
    for (let gx = x0; gx < x0 + w; gx++) {
      for (let gz = z0; gz < z0 + d; gz++) {
        cells[keyOf(gx, gz)] = { buildingId, type, ...extra }
      }
    }
  }

  // North side of winding High Street (z = -6..-2)
  // 1. Video Store (L-shaped corner shop!)
  paintRect('b_video', 'video_store', -9, -5, 4, 3, { floors: 1, signText: 'VIDEO', signTone: 'rose' })
  paintRect('b_video', 'video_store', -9, -7, 2, 2, { floors: 1, roomOverride: 'storeroom' })

  // 2. Launderette (shares crisp party wall with Video Store!)
  paintRect('b_laundry', 'launderette', -5, -5, 3, 3, { floors: 2, signText: 'WASH', signTone: 'mint' })

  // 3. Diner (glorious retro corner diner with kitchen + booths)
  paintRect('b_diner', 'diner', -1, -5, 4, 3, { floors: 1, signText: 'DINER', signTone: 'gold' })

  // 4. Book Shop (2-storey brick + pitched gable) + attached 2F Overhang Colonnade Arcade!
  paintRect('b_books', 'bookshop', 4, -5, 3, 3, { floors: 2, signText: 'BOOKS', signTone: 'mint' })
  paintRect('b_arcade_wing', 'overhang', 7, -5, 1, 3, { floors: 2, cladding: 'brick', paint: 'clay', trim: 'wood' })

  // 5. Gas Station (with projecting forecourt canopy & fuel pumps facing the street!)
  paintRect('b_gas', 'gas_station', 9, -6, 3, 2, { floors: 1, signText: 'FUEL', signTone: 'rose' })

  // South side of High Street (z = 2..7)
  // 6. Parish Church (tall nave + chancel + bell tower spire + portico porch!)
  paintRect('b_church', 'church', -9, 2, 4, 5, { floors: 1 })
  paintRect('b_church', 'church', -5, 5, 2, 2, { floors: 1, roomOverride: 'vestry' })

  // 7. Residential House (multi-room living + kitchen + bedroom + bathroom + front porch + rear verandah + garden shed!)
  paintRect('b_house', 'house', -2, 2, 4, 3, { floors: 2 })
  paintRect('b_garden_porch', 'porch', -2, 5, 3, 1, { floors: 1 })
  paintRect('b_garden_shed', 'garden_shed', 1, 6, 1, 1, { floors: 1 })

  // 8. Mechanic's Garage (roller shutter vehicle bays + car lift + machine shop)
  paintRect('b_garage', 'garage', 4, 2, 4, 4, { floors: 1, signText: 'MOTORS', signTone: 'blue' })

  // 9. Elevated 2F Steel Gangway / Skybridge linking Mechanic's Garage & Lumber Mill (+ trestle pillars, railings & access stairs!)
  paintRect('b_skybridge', 'gangway', 8, 3, 2, 1, { floors: 2 })
  paintRect('b_skybridge', 'gangway', 9, 4, 1, 2, { floors: 2 })

  // 10. Lumber Mill (sawtooth roof + smokestack + timber yard!)
  paintRect('b_mill', 'lumber_mill', 10, 2, 5, 4, { floors: 1 })

  // Winding Illustrator Bezier High Street + side lane + WFC Car Park + Common Plaza + yards + residential garden + canal
  const strokes = [
    {
      uid: 'st_carpark', kind: 'poly', closed: true, groundType: 'carpark', width: 12,
      points: [{ x: -43, z: -20 }, { x: -29, z: -20 }, { x: -29, z: -9.5 }, { x: -43, z: -10.3 }]
    },
    {
      uid: 'st_plaza', kind: 'poly', closed: true, groundType: 'common_plaza', width: 8,
      points: [{ x: -14.5, z: 7 }, { x: -7, z: 7 }, { x: -7, z: 16.5 }, { x: -14.5, z: 16.5 }]
    },
    {
      uid: 'st_garden', kind: 'poly', closed: true, groundType: 'grass_garden', width: 4,
      points: [{ x: -6, z: 15 }, { x: 6, z: 15 }, { x: 6, z: 24 }, { x: -6, z: 24 }]
    },
    {
      uid: 'st_mill_yard', kind: 'poly', closed: true, groundType: 'concrete_yard', width: 6,
      points: [{ x: 11, z: 18 }, { x: 48, z: 18 }, { x: 48, z: 30 }, { x: 11, z: 30 }]
    },
    {
      uid: 'st_gas_apron', kind: 'poly', closed: true, groundType: 'concrete_yard', width: 6,
      points: [{ x: 25, z: -20 }, { x: 42, z: -20 }, { x: 42, z: -7.8 }, { x: 25, z: -7.8 }]
    },
    {
      uid: 'st_canal', kind: 'bezier', closed: false, groundType: 'water_canal', width: 10.5,
      nodes: [
        { x: -45, z: 34, in: { x: -55, z: 36 }, out: { x: -28, z: 31 } },
        { x: 4,   z: 35, in: { x: -12, z: 39 }, out: { x: 20,  z: 31 } },
        { x: 56,  z: 34, in: { x: 38,  z: 37 }, out: { x: 66,  z: 32 } }
      ]
    },
    {
      uid: 'st_highstreet', kind: 'bezier', closed: false, groundType: 'road_tarmac', width: 9.0,
      nodes: [
        { x: -44, z: -3.0, in: { x: -54, z: -4 }, out: { x: -28, z: -2.0 } },
        { x: 2,   z: -0.5, in: { x: -14, z: -1.5 }, out: { x: 18, z: 0.5 } },
        { x: 54,  z: -2.5, in: { x: 36, z: -0.5 }, out: { x: 64, z: -4.0 } }
      ]
    },
    {
      uid: 'st_alley', kind: 'poly', closed: false, groundType: 'alley_lane', width: 4.8,
      points: [{ x: 9.5, z: 0 }, { x: 9.5, z: 26 }, { x: 28, z: 26 }]
    }
  ]

  // Painted Walls, Fences & Passable Gates (garden timber fence + garden gate, churchyard iron gate, yard fences & rolling gate)
  const walls = [
    {
      uid: 'w_garden_w', kind: 'poly', wallType: 'timber_fence',
      points: [{ x: -6, z: 15 }, { x: -6, z: 24 }, { x: -3.5, z: 24 }]
    },
    {
      uid: 'w_garden_gate', kind: 'poly', wallType: 'garden_gate',
      points: [{ x: -3.5, z: 24 }, { x: -1.5, z: 24 }]
    },
    {
      uid: 'w_garden_e', kind: 'poly', wallType: 'timber_fence',
      points: [{ x: -1.5, z: 24 }, { x: 6, z: 24 }, { x: 6, z: 15 }]
    },
    {
      uid: 'w_church_wall', kind: 'poly', wallType: 'stone_wall',
      points: [{ x: -29, z: 6 }, { x: -29, z: 24 }, { x: -22, z: 24 }]
    },
    {
      uid: 'w_church_gate', kind: 'poly', wallType: 'iron_gate',
      points: [{ x: -22, z: 24 }, { x: -19, z: 24 }]
    },
    {
      uid: 'w_church_wall_e', kind: 'poly', wallType: 'stone_wall',
      points: [{ x: -19, z: 24 }, { x: -14, z: 24 }]
    },
    {
      uid: 'w_mill_fence', kind: 'poly', wallType: 'corrugated_fence',
      points: [{ x: 13.6, z: 29.9 }, { x: 32, z: 29.9 }]
    },
    {
      uid: 'w_mill_gate', kind: 'poly', wallType: 'yard_gate',
      points: [{ x: 32, z: 29.9 }, { x: 38, z: 29.9 }]
    },
    {
      uid: 'w_mill_mesh', kind: 'poly', wallType: 'mesh_fence',
      points: [{ x: 38, z: 29.9 }, { x: 47, z: 29.9 }, { x: 47, z: 12 }]
    },
    {
      uid: 'w_canal_rail', kind: 'poly', wallType: 'guard_rail',
      points: [{ x: -32, z: 28.5 }, { x: -8, z: 28.5 }]
    }
  ]

  // Real GLB Props, StreetKit Models & Separated 80s Retro-Noir Review Props placed cleanly on sidewalks/yards!
  const props = [
    { uid: 'p_bus',    source: 'street', assetId: 'shelter',    title: 'Night shift shelter', x: -33.5, y: 0, z: -7.6, angle: 0, scale: 1, bounds: [4.4, 2.6, 2.0] },
    { uid: 'p_saloon', source: 'prop',   assetId: 'saloon',     title: 'Saloon',              x: 17.5,  y: 0, z: 4.5,  angle: 1.57, scale: 1, bounds: [2.0, 1.5, 4.6] },
    { uid: 'p_van',    source: 'prop',   assetId: 'van',        title: 'Van',                 x: -20.5, y: 0, z: -4.2, angle: 1.52, scale: 1, bounds: [2.15, 2.36, 4.9] },
    { uid: 'p_truck',  source: 'prop',   assetId: 'truck',      title: 'Truck',               x: 37.5,  y: 0, z: 22.5, angle: 0.2,  scale: 1, bounds: [2.48, 2.9, 6.02] },
    { uid: 'p_booth',  source: 'prop',   assetId: 'phone-booth',title: 'Phone Booth',         x: -3.8,  y: 0, z: -6.8, angle: 0,    scale: 1, bounds: [1.2, 2.4, 1.23] },
    { uid: 'p_pine1',  source: 'street', assetId: 'wind-pine',  title: 'Salt pine',           x: -32,   y: 0, z: 16,   angle: 0.4,  scale: 1.1, bounds: [5.5, 9.0, 5.5] },
    { uid: 'p_pine2',  source: 'street', assetId: 'ash',        title: 'Wayside ash',         x: -2.2,  y: 0, z: 20.6, angle: 1.2,  scale: 0.85, bounds: [4.6, 7.6, 4.6] },
    { uid: 'p_lamp1',  source: 'street', assetId: 'swan-lamp',  title: 'Knee lamp',           x: -28.0, y: 0, z: -7.4, angle: 0,    scale: 1, bounds: [1.5, 6.0, 1.5] },
    { uid: 'p_lamp2',  source: 'street', assetId: 'swan-lamp',  title: 'Knee lamp',           x: 10.6,  y: 0, z: -6.6, angle: 0,    scale: 1, bounds: [1.5, 6.0, 1.5] },
    { uid: 'p_lamp3',  source: 'street', assetId: 'swan-lamp',  title: 'Knee lamp',           x: 24,    y: 0, z: 4.5,  angle: Math.PI, scale: 1, bounds: [1.5, 6.0, 1.5] },
    { uid: 'p_graves', source: 'street', assetId: 'graves',     title: 'Family plot',         x: -24,   y: 0, z: 21,   angle: 0,    scale: 1, bounds: [3.2, 1.4, 2.4] },
    { uid: 'p_skip',   source: 'street', assetId: 'skip',       title: 'Demolition skip',     x: 26,    y: 0, z: 22.2, angle: 0.3,  scale: 1, bounds: [3.6, 1.6, 2.0] },
    { uid: 'p_loot1',  source: 'container', assetId: 'WeaponCrate', title: 'Large weapon crate', x: 19, y: 0, z: 22.0, angle: 0.2,  scale: 1, bounds: [1.3, 0.37, 0.51] },
    // Separated New 80s Retro-Noir Review Props (see art/streets/new-props.js & Prop Viewer!)
    { uid: 'p_new_vhs',   source: 'review', assetId: 'vhs-drop-box',        title: 'Night VHS Return Bin',    x: -27.8, y: 0, z: -10.5,angle: -1.57, scale: 1, bounds: [0.82, 1.38, 0.88] },
    { uid: 'p_new_phone', source: 'review', assetId: 'retro-payphone-kiosk',title: 'CRT Video-Payphone Booth',x: -5.2,  y: 0, z: -7.5, angle: 0,     scale: 1, bounds: [1.32, 2.60, 1.36] },
    { uid: 'p_new_sign',  source: 'review', assetId: 'diner-neon-signpost', title: 'Arrowhead Diner Pylon',   x: 10.1,  y: 0, z: -7.5, angle: 0,     scale: 1, bounds: [2.38, 4.12, 0.68] },
    { uid: 'p_new_totem', source: 'review', assetId: 'neon-totem-sign',     title: 'Forecourt Neon Totem',    x: 38.2,  y: 0, z: -6.2, angle: -0.25, scale: 1, bounds: [1.62, 4.64, 0.72] },
    { uid: 'p_new_term',  source: 'review', assetId: 'cyber-terminal-kiosk',title: 'Dead-Drop Data Terminal', x: 12.6,  y: 0, z: 4.5,  angle: Math.PI, scale: 1, bounds: [0.92, 2.78, 0.89] },
    { uid: 'p_new_press', source: 'review', assetId: 'curb-newspaper-boxes',title: 'Noir Street Press Rack',  x: 4.4,   y: 0, z: 4.9,  angle: Math.PI, scale: 1, bounds: [1.88, 1.37, 0.55] },
    { uid: 'p_new_grill', source: 'review', assetId: 'backyard-barbecue',   title: 'Suburban Oil-Drum Grill', x: -4.5,  y: 0, z: 19.6, angle: 0.9,   scale: 1, bounds: [1.44, 1.67, 0.54] }
  ]

  const markers = [
    { uid: 'm_spawn1', kind: 'player_spawn', x: -36, z: -3, label: 'West Road Spawn' },
    { uid: 'm_mil1',   kind: 'militia_zone', x: 34,  z: 22, label: 'Mill Yard Patrol' },
    { uid: 'm_hor1',   kind: 'horror_zone',  x: -22, z: 16, label: 'Parish Haunt' },
    { uid: 'm_ext1',   kind: 'extract',      x: 49,  z: -2, label: 'East Highway Extract' },
    { uid: 'm_rb1',    kind: 'roadblock',    x: 41,  z: -1.8, label: 'East High St Roadblock' }
  ]

  return {
    name: 'high-street-demo',
    cells,
    strokes,
    walls,
    props,
    markers
  }
}
