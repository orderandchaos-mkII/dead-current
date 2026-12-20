// MAP 1: WHERRY QUAY (Ipswich Waterfront — Star Lane / Fore St / Wherry Quay / Rope Walk)
// Faithfully districted into 7 asymmetric extraction-shooter zones with winding streets,
// clerestory factory workshops, St Clements Parish Church, Quayside & Salthouse Hotels,
// backyard gardens w/ gates & sheds, 12 player spawns, militia patrols, horror lairs & extracts!
import { keyOf } from './wfc-solver.js'

export function createWherryQuayMap() {
  const cells = {}
  const paintRect = (buildingId, type, x0, z0, w, d, extra = {}) => {
    for (let gx = x0; gx < x0 + w; gx++) {
      for (let gz = z0; gz < z0 + d; gz++) {
        cells[keyOf(gx, gz)] = { buildingId, type, ...extra }
      }
    }
  }

  // =========================================================================
  // 01 · ORWELL QUARTER & FOUNDATION YARDS (NW: Tacket St, Foundation St, Smart St)
  // =========================================================================
  paintRect('wq_video',    'video_store', -32, -26, 4, 3, { floors: 1, signText: 'VIDEO', signTone: 'rose' })
  paintRect('wq_laundry',  'launderette', -27, -26, 3, 3, { floors: 2, signText: 'WASH',  signTone: 'mint' })
  paintRect('wq_grocer',   'grocer',      -21, -26, 4, 3, { floors: 2, signText: 'ORWELL',signTone: 'mint' })
  paintRect('wq_terrace1', 'terrace',     -16, -26, 4, 3, { floors: 3 })
  // Foundation St Residential Houses with fenced garden, gate, backyard shed & home garage!
  paintRect('wq_house1',   'house',       -33, -16, 4, 3, { floors: 2 })
  paintRect('wq_porch1',   'porch',       -33, -13, 3, 1, { floors: 1 })
  paintRect('wq_shed1',    'garden_shed', -31, -11, 1, 1, { floors: 1 })
  paintRect('wq_hgarage1', 'home_garage', -27, -16, 2, 3, { floors: 1 })
  // Bear's Pool & Snooker Hall -> Anchor Snooker & Arcade!
  paintRect('wq_snooker',  'arcade',      -22, -7,  5, 4, { floors: 1, signText: 'SNOOKER', signTone: 'rose' })
  paintRect('wq_smart_h',  'house',       -33, -4,  4, 3, { floors: 2 })
  paintRect('wq_smart_s',  'studio_apartment', -33, 3, 4, 3, { floors: 2 })

  // =========================================================================
  // 02 · ROPE WALK INDUSTRIAL & AUTO WORKS (NE: Waterworks St, Eagle St, Rope Walk, VioTech)
  // =========================================================================
  // High-bay industrial workshops with continuous clerestory roof-ribbon windows!
  paintRect('wq_viotech',  'garage',       11, -12, 5, 4, { floors: 1, signText: 'VIOTECH', signTone: 'blue' })
  paintRect('wq_works',    'workshop',     18, -12, 5, 4, { floors: 1, signText: 'WORKS',   signTone: 'gold' })
  // Elevated 2F Steel Skybridge linking VioTech Auto & Rope Walk Craft Works!
  paintRect('wq_sky1',     'gangway',      16, -11, 2, 1, { floors: 2 })
  paintRect('wq_sky1',     'gangway',      17, -10, 1, 2, { floors: 2 })
  // Eagle St Lumber & Timber Yard + Rope Walk Cold Storage Warehouse
  paintRect('wq_mill',     'lumber_mill',   8, -22, 5, 4, { floors: 1 })
  paintRect('wq_cold',     'warehouse',    16, -22, 5, 4, { floors: 1 })
  paintRect('wq_rope_ws',  'workshop',     22, -22, 4, 3, { floors: 1 })
  // Star Lane / Waterworks Junction Gas Station (Customs "New Gas" choke — 2x3 kiosk facing Waterworks St, canopy strictly behind sidewalk!)
  paintRect('wq_gas',      'gas_station',   8, -13, 2, 3, { floors: 1, signText: 'STARFUEL', signTone: 'rose' })
  paintRect('wq_office_n', 'post_office',  -6, -21, 4, 3, { floors: 2, signText: 'WATER',   signTone: 'blue' })
  // Non-Accessible Sealed Filler Infill along Waterworks St west frontage (closes empty walled block!)
  paintRect('wq_fill_ww1', 'filler_shop',  -2, -15, 2, 4, { floors: 2 })
  paintRect('wq_fill_ww2', 'filler_annex', -1, -22, 2, 2, { floors: 1 })

  // =========================================================================
  // 03 · FORE STREET HIGH STREET (Central-West: Lower Orwell St -> Fore St)
  // =========================================================================
  paintRect('wq_books',    'bookshop',    -13, -15, 3, 3, { floors: 2, signText: 'BOOKS',  signTone: 'mint' })
  paintRect('wq_arcade_c', 'overhang',    -10, -15, 1, 3, { floors: 2, cladding: 'brick', paint: 'clay', trim: 'wood' })
  paintRect('wq_diner',    'diner',       -15, -7,  4, 3, { floors: 1, signText: 'STAR',   signTone: 'gold' })
  paintRect('wq_pharm',    'pharmacy',     -7, -12, 4, 3, { floors: 2, signText: 'CLINIC', signTone: 'mint' })
  paintRect('wq_fore_fl',   'studio_apartment', -6, 1, 4, 3, { floors: 2 })
  paintRect('wq_fill_fore1','filler_shop',      -3, 5, 3, 2, { floors: 2 })
  paintRect('wq_fore_sh',   'grocer',            0, 7, 4, 3, { floors: 2, signText: 'FORE',   signTone: 'gold' })
  paintRect('wq_fill_star1','filler_terrace',  -11, 6, 4, 2, { floors: 2 })
  paintRect('wq_fore_bar',  'restaurant',      -13, 1, 4, 3, { floors: 2, signText: 'TAVERN', signTone: 'rose' })

  // =========================================================================
  // 04 · ST CLEMENTS PARISH & CHURCHYARD (Central-East: St Clements Church Ln)
  // =========================================================================
  paintRect('wq_church',   'church',       13, -1,  4, 5, { floors: 1 })
  paintRect('wq_church',   'church',       17,  2,  2, 2, { floors: 1, roomOverride: 'vestry' })
  paintRect('wq_vicarage', 'house',        21,  0,  4, 3, { floors: 2 })
  paintRect('wq_v_porch',  'porch',        21,  3,  3, 1, { floors: 1 })
  paintRect('wq_parish_t', 'terrace',      13,  8,  4, 3, { floors: 2 })
  paintRect('wq_parish_s', 'bookshop',     19,  8,  4, 3, { floors: 2, signText: 'RELICS', signTone: 'gold' })

  // =========================================================================
  // 05 · KEY STREET & QUAYSIDE HOTEL (SW: Premier Inn Quayside & PizzaExpress)
  // =========================================================================
  paintRect('wq_hotel_q',  'hotel',       -19, 10,  6, 3, { floors: 3, signText: 'QUAYSIDE', signTone: 'blue' })
  paintRect('wq_hotel_q',  'hotel',       -15, 13,  3, 1, { floors: 3 })
  paintRect('wq_pizza',    'restaurant',  -30, 19,  5, 3, { floors: 2, signText: 'PIZZA',    signTone: 'gold' })
  paintRect('wq_key_fl',   'terrace',     -34, 11,  4, 3, { floors: 3 })

  // =========================================================================
  // 06 · WHERRY QUAY & OLD MALTINGS (South-Central: Salthouse St & Isaacs)
  // =========================================================================
  paintRect('wq_isaacs',   'restaurant',    1, 16,  5, 3, { floors: 2, signText: 'ISAACS', signTone: 'gold' })
  paintRect('wq_isaac_p',  'porch',         1, 19,  4, 1, { floors: 1 })
  paintRect('wq_maltings', 'warehouse',    -7, 17,  4, 3, { floors: 1 })
  paintRect('wq_quay_gw',  'gangway',      -3, 18,  2, 1, { floors: 2 })

  // =========================================================================
  // 07 · NEPTUNE HARBOUR & SALTHOUSE (SE: Salthouse Hotel & Grimwade Docks)
  // =========================================================================
  paintRect('wq_salthouse','hotel',        14, 16,  6, 4, { floors: 3, signText: 'HARBOUR', signTone: 'rose' })
  paintRect('wq_dock_wh',  'warehouse',    22, 16,  5, 4, { floors: 1 })
  paintRect('wq_boatworks','workshop',     30,  2,  4, 5, { floors: 1, signText: 'DOCKS',   signTone: 'blue' })
  paintRect('wq_grim_h',   'terrace',      30, -10, 4, 4, { floors: 3 })

  // =========================================================================
  // ROADS, QUAY PROMENADE, YARDS, GARDENS & NEPTUNE MARINA WATERFRONT
  // =========================================================================
  const strokes = [
    // Neptune Marina (Natural Curved Waterfront Southern Boundary!)
    {
      uid: 'wq_marina', kind: 'poly', closed: true, groundType: 'water_canal', width: 20,
      points: [
        { x: -118, z: 98 }, { x: -75, z: 83 }, { x: -20, z: 77 },
        { x: 35, z: 78 }, { x: 85, z: 86 }, { x: 118, z: 102 },
        { x: 118, z: 126 }, { x: -118, z: 126 }
      ]
    },
    // Wherry Quay & Neptune Quay Cobble Promenade
    {
      uid: 'wq_quay_prom', kind: 'bezier', closed: false, groundType: 'cobble', width: 8.2,
      nodes: [
        { x: -102, z: 84, in: { x: -112, z: 88 }, out: { x: -65, z: 76 } },
        { x: -5,   z: 72, in: { x: -35, z: 72 },  out: { x: 32, z: 72 } },
        { x: 105,  z: 88, in: { x: 75, z: 78 },   out: { x: 116, z: 94 } }
      ]
    },
    // Concrete Industrial Yards (Rope Walk Works + Neptune Dockyard — clipped cleanly behind sidewalks!)
    {
      uid: 'wq_yard_ne', kind: 'poly', closed: true, groundType: 'concrete_yard', width: 8,
      points: [{ x: 18, z: -72 }, { x: 76.8, z: -72 }, { x: 76.8, z: -23.6 }, { x: 18, z: -23.6 }]
    },
    {
      uid: 'wq_yard_se', kind: 'poly', closed: true, groundType: 'concrete_yard', width: 8,
      points: [{ x: 64, z: 45 }, { x: 96, z: 45 }, { x: 96, z: 70 }, { x: 64, z: 70 }]
    },
    // WFC Surface Car Parks (Orwell Quarter + Star Ln Wedge + Fore St Courtyard + Waterworks Courtyard!)
    {
      uid: 'wq_carpark_orwell', kind: 'poly', closed: true, groundType: 'carpark', width: 14,
      points: [{ x: -66, z: -64 }, { x: -42, z: -64 }, { x: -42, z: -46 }, { x: -66, z: -46 }]
    },
    {
      uid: 'wq_carpark_star', kind: 'poly', closed: true, groundType: 'carpark', width: 14,
      points: [
        { x: 0.4,  z: -3.2 },
        { x: 11.2, z: -8.1 },
        { x: 35.4, z: -8.4 },
        { x: 35.4, z: 16.5 },
        { x: 17.6, z: 17.5 }
      ]
    },
    {
      uid: 'wq_carpark_water', kind: 'poly', closed: true, groundType: 'carpark', width: 12,
      points: [{ x: -19.0, z: -52.0 }, { x: -7.5, z: -52.0 }, { x: -7.5, z: -40.5 }, { x: -19.0, z: -40.5 }]
    },
    {
      uid: 'wq_court_fore', kind: 'poly', closed: true, groundType: 'carpark', width: 12,
      points: [
        { x: -31.5, z: 27.5 },
        { x: -16.0, z: 21.5 },
        { x: -6.5,  z: 33.5 },
        { x: -15.5, z: 42.0 },
        { x: -31.5, z: 42.0 }
      ]
    },
    // WFC Common Plazas & Walled Courtyards (Wherry Quay Harbourside + Key St + Waterworks Rear Courtyard!)
    {
      uid: 'wq_plaza_quay', kind: 'poly', closed: true, groundType: 'common_plaza', width: 12,
      points: [{ x: 20, z: 45 }, { x: 38, z: 45 }, { x: 38, z: 61 }, { x: 20, z: 61 }]
    },
    {
      uid: 'wq_plaza_key', kind: 'poly', closed: true, groundType: 'common_plaza', width: 10,
      points: [{ x: -68, z: 55 }, { x: -44, z: 55 }, { x: -44, z: 64 }, { x: -68, z: 64 }]
    },
    {
      uid: 'wq_plaza_water', kind: 'poly', closed: true, groundType: 'common_plaza', width: 8,
      points: [{ x: -18.5, z: -72.0 }, { x: 2.5, z: -72.0 }, { x: 2.5, z: -65.0 }, { x: -18.5, z: -65.0 }]
    },
    // Residential Gardens & St Clements Churchyard Grass (strictly clipped behind street sidewalks!)
    {
      uid: 'wq_garden_nw', kind: 'poly', closed: true, groundType: 'grass_garden', width: 6,
      points: [{ x: -101, z: -39 }, { x: -88.4, z: -39 }, { x: -92.2, z: -27 }, { x: -101, z: -27 }]
    },
    {
      uid: 'wq_garden_fore', kind: 'poly', closed: true, groundType: 'grass_garden', width: 6,
      points: [{ x: -24.0, z: 12.0 }, { x: -16.5, z: 12.0 }, { x: -16.5, z: 19.5 }, { x: -24.0, z: 19.5 }]
    },
    {
      uid: 'wq_garden_pharm', kind: 'poly', closed: true, groundType: 'grass_garden', width: 6,
      points: [{ x: -5.5, z: -53.0 }, { x: 2.5, z: -53.0 }, { x: 2.5, z: -46.0 }, { x: -5.5, z: -46.0 }]
    },
    {
      uid: 'wq_garden_vic', kind: 'poly', closed: true, groundType: 'grass_garden', width: 6,
      points: [{ x: 63, z: 10 }, { x: 75.5, z: 10 }, { x: 75.5, z: 16.2 }, { x: 63, z: 16.2 }]
    },
    {
      uid: 'wq_churchyard', kind: 'poly', closed: true, groundType: 'grass_garden', width: 6,
      points: [{ x: 36, z: -6 }, { x: 59, z: -6 }, { x: 59, z: 16.8 }, { x: 36, z: 16.8 }]
    },
    // Key Street (SW East-West Arterial)
    {
      uid: 'wq_key_st', kind: 'bezier', closed: false, groundType: 'road_tarmac', width: 9.0,
      nodes: [
        { x: -115, z: 64, in: { x: -120, z: 66 }, out: { x: -85, z: 54 } },
        { x: -30,  z: 50, in: { x: -58, z: 50 },  out: { x: -8, z: 50 } },
        { x: 2,    z: 46, in: { x: -4, z: 49 },   out: { x: 14, z: 36 } }
      ]
    },
    // Star Lane (Diagonal SW -> Waterworks Junction -> East Highway Spine!)
    {
      uid: 'wq_star_ln', kind: 'bezier', closed: false, groundType: 'road_tarmac', width: 9.5,
      nodes: [
        { x: -112, z: 48, in: { x: -120, z: 50 }, out: { x: -72, z: 44 } },
        { x: -42,  z: 18, in: { x: -56, z: 30 },  out: { x: -26, z: 4 } },
        { x: 10,   z: -16, in: { x: -6, z: -12 }, out: { x: 36, z: -16 } },
        { x: 86,   z: -16, in: { x: 64, z: -16 }, out: { x: 112, z: -16 } }
      ]
    },
    // Tacket St -> Orwell Pl -> Eagle St -> Rope Walk (North Arterial)
    {
      uid: 'wq_north_st', kind: 'bezier', closed: false, groundType: 'road_tarmac', width: 7.5,
      nodes: [
        { x: -112, z: -90, in: { x: -118, z: -92 }, out: { x: -78, z: -82 } },
        { x: -24,  z: -80, in: { x: -50, z: -80 },  out: { x: -2, z: -79 } },
        { x: 10,   z: -78, in: { x: 4, z: -78 },    out: { x: 36, z: -78 } },
        { x: 86,   z: -82, in: { x: 62, z: -80 },   out: { x: 112, z: -84 } }
      ]
    },
    // Foundation Street (West Diagonal Spine)
    {
      uid: 'wq_foundation', kind: 'poly', closed: false, groundType: 'road_tarmac', width: 6.5,
      points: [{ x: -62, z: -94 }, { x: -78, z: -50 }, { x: -96, z: 6 }, { x: -108, z: 52 }]
    },
    // Upper Orwell St -> Lower Orwell St -> Diagonal Fore Street (High Street!)
    {
      uid: 'wq_orwell_fore', kind: 'bezier', closed: false, groundType: 'road_tarmac', width: 6.8,
      nodes: [
        { x: -24, z: -96, in: { x: -24, z: -100 }, out: { x: -25, z: -60 } },
        { x: -26, z: -36, in: { x: -25, z: -48 },  out: { x: -20, z: -20 } },
        { x: -4,  z: 2,   in: { x: -12, z: -8 },   out: { x: 8, z: 16 } },
        { x: 24,  z: 34,  in: { x: 16, z: 26 },    out: { x: 46, z: 42 } },
        { x: 86,  z: 48,  in: { x: 66, z: 45 },    out: { x: 108, z: 52 } }
      ]
    },
    {
      uid: 'wq_lower_orwell', kind: 'poly', closed: false, groundType: 'alley_lane', width: 5.5,
      points: [{ x: -26, z: -36 }, { x: -44, z: -8 }, { x: -58, z: 28 }]
    },
    // Waterworks St (Central-North Spine)
    {
      uid: 'wq_waterworks', kind: 'poly', closed: false, groundType: 'road_tarmac', width: 8.5,
      points: [{ x: 10, z: -96 }, { x: 10, z: -16 }]
    },
    // Salthouse St (Quay-to-Fore St Choke!)
    {
      uid: 'wq_salthouse_st', kind: 'poly', closed: false, groundType: 'road_tarmac', width: 7.0,
      points: [{ x: 2, z: 48 }, { x: 20, z: 32 }]
    },
    // St Clements Church Lane (Horror Shortcut!)
    {
      uid: 'wq_church_ln', kind: 'poly', closed: false, groundType: 'alley_lane', width: 4.4,
      points: [{ x: 16, z: 22 }, { x: 46, z: 20 }, { x: 84, z: 24 }]
    },
    // Grimwade St (East N-S Arterial)
    {
      uid: 'wq_grimwade', kind: 'poly', closed: false, groundType: 'road_tarmac', width: 8.5,
      points: [{ x: 84, z: -96 }, { x: 84, z: 50 }, { x: 96, z: 76 }]
    }
  ]

  // =========================================================================
  // FENCES, GARDEN GATES, CHURCHYARD IRON GATE, INDUSTRIAL YARDS & QUAY RAILS
  // =========================================================================
  const walls = [
    // NW Residential Garden Fence + Passable Timber Garden Gate (angled flush behind Foundation St sidewalk!)
    { uid: 'wqw_g1', kind: 'poly', wallType: 'timber_fence', points: [{ x: -101, z: -39 }, { x: -101, z: -27 }, { x: -97.6, z: -27 }] },
    { uid: 'wqw_gg', kind: 'poly', wallType: 'garden_gate',  points: [{ x: -97.6, z: -27 }, { x: -95.5, z: -27 }] },
    { uid: 'wqw_g2', kind: 'poly', wallType: 'timber_fence', points: [{ x: -95.5, z: -27 }, { x: -92.2, z: -27 }, { x: -88.4, z: -39 }] },
    // St Clements Stone Churchyard Wall + Wide Wrought Iron Gate (centered on portico x=46.5 with 2.6m open path!)
    { uid: 'wqw_ch1', kind: 'poly', wallType: 'stone_wall', points: [{ x: 36, z: -5 }, { x: 36, z: 16.8 }, { x: 44.2, z: 16.8 }] },
    { uid: 'wqw_chg', kind: 'poly', wallType: 'iron_gate',  points: [{ x: 44.2, z: 16.8 }, { x: 48.8, z: 16.8 }] },
    { uid: 'wqw_ch2', kind: 'poly', wallType: 'stone_wall', points: [{ x: 48.8, z: 16.8 }, { x: 58.5, z: 16.8 }] },
    // Rope Walk Industrial Compound Precast Wall + Rolling Yard Gate!
    { uid: 'wqw_ind1', kind: 'poly', wallType: 'precast_wall', points: [{ x: 24, z: -70 }, { x: 64, z: -70 }] },
    { uid: 'wqw_indg', kind: 'poly', wallType: 'yard_gate',    points: [{ x: 64, z: -70 }, { x: 70, z: -70 }] },
    { uid: 'wqw_ind2', kind: 'poly', wallType: 'mesh_fence',   points: [{ x: 70, z: -70 }, { x: 77.2, z: -70 }, { x: 77.2, z: -23 }] },
    // Neptune Marina Quay Safety Railings!
    { uid: 'wqw_quay1', kind: 'poly', wallType: 'steel_railing', points: [{ x: -75, z: 72 }, { x: -24, z: 68 }] },
    { uid: 'wqw_quay2', kind: 'poly', wallType: 'steel_railing', points: [{ x: -12, z: 68 }, { x: 38, z: 69 }] },
    { uid: 'wqw_quay3', kind: 'poly', wallType: 'steel_railing', points: [{ x: 52, z: 71 }, { x: 86, z: 78 }] }
  ]

  // =========================================================================
  // 80s RETRO-NOIR PROPS, VEHICLES, TREES & LOOT CONTAINERS
  // =========================================================================
  const props = [
    // New Separated Retro-Noir Hero Props!
    { uid: 'wqp_totem',  source: 'review', assetId: 'neon-totem-sign',     title: 'Forecourt Neon Totem',    x: 19.6,y: 0, z: -24.4,angle: 0.35, scale: 1, bounds: [1.62, 4.64, 0.72] },
    { uid: 'wqp_vhs',    source: 'review', assetId: 'vhs-drop-box',        title: 'Night VHS Return Bin',    x: -95, y: 0, z: -67, angle: 0,    scale: 1, bounds: [0.82, 1.38, 0.88] },
    { uid: 'wqp_phone',  source: 'review', assetId: 'retro-payphone-kiosk',title: 'CRT Video-Payphone Booth',x: -30, y: 0, z: -12, angle: 0.5,  scale: 1, bounds: [1.32, 2.60, 1.36] },
    { uid: 'wqp_diner',  source: 'review', assetId: 'diner-neon-signpost', title: 'Arrowhead Diner Pylon',   x: -44, y: 0, z: -15, angle: 0.4,  scale: 1, bounds: [2.38, 4.12, 0.68] },
    { uid: 'wqp_term',   source: 'review', assetId: 'cyber-terminal-kiosk',title: 'Dead-Drop Data Terminal', x: 6,   y: 0, z: 38,  angle: 2.5,  scale: 1, bounds: [0.92, 2.78, 0.89] },
    { uid: 'wqp_dish',   source: 'review', assetId: 'rooftop-dish-array',  title: 'Microwave Relay Dish',    x: 74,  y: 0, z: -48, angle: -0.8, scale: 1, bounds: [1.56, 2.82, 1.40] },
    { uid: 'wqp_press',  source: 'review', assetId: 'curb-newspaper-boxes',title: 'Noir Street Press Rack',  x: -44, y: 0, z: 45.6,angle: 0,    scale: 1, bounds: [1.88, 1.37, 0.55] },
    { uid: 'wqp_grill',  source: 'review', assetId: 'backyard-barbecue',   title: 'Suburban Oil-Drum Grill', x: -96, y: 0, z: -32, angle: 0.6,  scale: 1, bounds: [1.44, 1.67, 0.54] },
    // Vehicles, Shelters, Graves & Containers
    { uid: 'wqp_bus1',   source: 'street', assetId: 'shelter',  title: 'Night shift shelter', x: -30, y: 0, z: -50, angle: 1.57, scale: 1, bounds: [4.4, 2.6, 2.0] },
    { uid: 'wqp_bus2',   source: 'street', assetId: 'shelter',  title: 'Night shift shelter', x: 78.6,y: 0, z: -50, angle: -1.57,scale: 1, bounds: [4.4, 2.6, 2.0] },
    { uid: 'wqp_truck1', source: 'prop',   assetId: 'truck',    title: 'Truck',               x: 56,  y: 0, z: -50, angle: 0.3,  scale: 1, bounds: [2.48, 2.9, 6.02] },
    { uid: 'wqp_van1',   source: 'prop',   assetId: 'van',      title: 'Van',                 x: -24, y: 0, z: 45,  angle: 1.5,  scale: 1, bounds: [2.15, 2.36, 4.9] },
    { uid: 'wqp_saloon', source: 'prop',   assetId: 'saloon',   title: 'Saloon',              x: 42,  y: 0, z: -22, angle: 1.57, scale: 1, bounds: [2.0, 1.5, 4.6] },
    { uid: 'wqp_graves', source: 'street', assetId: 'graves',   title: 'Family plot',         x: 39.2,y: 0, z: 14.2,angle: 0,    scale: 1, bounds: [3.2, 1.4, 2.4] },
    { uid: 'wqp_pine1',  source: 'street', assetId: 'wind-pine',title: 'Salt pine',           x: 55.5,y: 0, z: 13.8,angle: 0.4,  scale: 0.85, bounds: [5.5, 9.0, 5.5] },
    { uid: 'wqp_ash1',   source: 'street', assetId: 'ash',      title: 'Wayside ash',         x: -96, y: 0, z: -29, angle: 1.1,  scale: 0.8, bounds: [4.5, 7.2, 4.5] },
    { uid: 'wqp_skip',   source: 'street', assetId: 'skip',     title: 'Demolition skip',     x: 72,  y: 0, z: -32, angle: 0.2,  scale: 1, bounds: [3.6, 1.6, 2.0] },
    { uid: 'wqp_wc1',    source: 'container', assetId: 'WeaponCrate', title: 'Large weapon crate', x: 46, y: 0, z: -48, angle: 0, scale: 1, bounds: [1.3, 0.37, 0.51] },
    { uid: 'wqp_wc2',    source: 'container', assetId: 'Vault',       title: 'Authority vault',    x: 82, y: 0, z: 65,  angle: 0, scale: 1, bounds: [0.8, 0.6, 0.6] }
  ]

  // =========================================================================
  // 12 PLAYER SPAWNS, 5 MILITIA PATROLS, 3 HORROR LAIRS & 5 ASYMMETRIC EXTRACTS
  // =========================================================================
  const markers = [
    // 12 Perimeter Player Spawns
    { uid: 'wqm_p1',  kind: 'player_spawn', x: -104, z: -84, label: 'Spawn 01 · Tacket St' },
    { uid: 'wqm_p2',  kind: 'player_spawn', x: -96,  z: -16, label: 'Spawn 02 · Foundation St' },
    { uid: 'wqm_p3',  kind: 'player_spawn', x: -102, z: 42,  label: 'Spawn 03 · Smart St Cut' },
    { uid: 'wqm_p4',  kind: 'player_spawn', x: -98,  z: 66,  label: 'Spawn 04 · Key St West' },
    { uid: 'wqm_p5',  kind: 'player_spawn', x: -24,  z: -88, label: 'Spawn 05 · Upper Orwell' },
    { uid: 'wqm_p6',  kind: 'player_spawn', x: 10,   z: -88, label: 'Spawn 06 · Waterworks N' },
    { uid: 'wqm_p7',  kind: 'player_spawn', x: 76,   z: -80, label: 'Spawn 07 · Rope Walk E' },
    { uid: 'wqm_p8',  kind: 'player_spawn', x: 96,   z: -48, label: 'Spawn 08 · Grimwade N' },
    { uid: 'wqm_p9',  kind: 'player_spawn', x: 96,   z: -6,  label: 'Spawn 09 · Star Ln East' },
    { uid: 'wqm_p10', kind: 'player_spawn', x: 96,   z: 46,  label: 'Spawn 10 · Fore St East' },
    { uid: 'wqm_p11', kind: 'player_spawn', x: 86,   z: 70,  label: 'Spawn 11 · Neptune Pier' },
    { uid: 'wqm_p12', kind: 'player_spawn', x: -34,  z: 64,  label: 'Spawn 12 · Wherry West' },
    // 5 Militia Patrol Zones
    { uid: 'wqm_m1',  kind: 'militia_zone', x: 20,   z: -24, label: 'Waterworks Gas Patrol (3-4)' },
    { uid: 'wqm_m2',  kind: 'militia_zone', x: 56,   z: -42, label: 'VioTech Auto Yard (3-4)' },
    { uid: 'wqm_m3',  kind: 'militia_zone', x: -48,  z: 46,  label: 'Quayside Hotel Guard (2-3)' },
    { uid: 'wqm_m4',  kind: 'militia_zone', x: 10,   z: 58,  label: 'Wherry Quay Watch (2-3)' },
    { uid: 'wqm_m5',  kind: 'militia_zone', x: -16,  z: -6,  label: 'Fore St Crossing (1-2)' },
    // 3 Horror Lairs / Haunts
    { uid: 'wqm_h1',  kind: 'horror_zone',  x: 45,   z: 3,   label: 'St Clements Parish Haunt' },
    { uid: 'wqm_h2',  kind: 'horror_zone',  x: -80,  z: -16, label: 'Foundation St Stalker' },
    { uid: 'wqm_h3',  kind: 'horror_zone',  x: 72,   z: 56,  label: 'Neptune Cold-Store Lair' },
    // 5 Asymmetric Extracts
    { uid: 'wqm_e1',  kind: 'extract',      x: -108, z: -88, label: 'Extract · Tacket Barricade' },
    { uid: 'wqm_e2',  kind: 'extract',      x: -104, z: 72,  label: 'Extract · Key St Ferry Slip' },
    { uid: 'wqm_e3',  kind: 'extract',      x: 10,   z: -94, label: 'Extract · Waterworks Sluice' },
    { uid: 'wqm_e4',  kind: 'extract',      x: 96,   z: -78, label: 'Extract · Rope Walk Gate' },
    { uid: 'wqm_e5',  kind: 'extract',      x: 98,   z: 76,  label: 'Extract · Neptune Marina Pier' },
    // 4 Tactical Roadblocks & Militia Checkpoints (Snap perpendicular across streets!)
    { uid: 'wqm_rb1', kind: 'roadblock',    x: 56,   z: -16, label: 'Star Ln Checkpoint' },
    { uid: 'wqm_rb2', kind: 'roadblock',    x: -64,  z: 53,  label: 'Key St Barricade' },
    { uid: 'wqm_rb3', kind: 'roadblock',    x: 54,   z: 41,  label: 'Fore St Barricade' },
    { uid: 'wqm_rb4', kind: 'roadblock',    x: 10,   z: -58, label: 'Waterworks Checkpoint' }
  ]

  // =========================================================================
  // 7 NAMED DISTRICT OVERLAY ZONES (Displayed on 2D CAD Map!)
  // =========================================================================
  const districts = [
    {
      id: 'd1', code: '01', name: 'ORWELL QUARTER', sub: 'Retail · Gardens · Snooker Hall', color: '#9c64f0',
      points: [{ x: -106, z: -84 }, { x: -34, z: -84 }, { x: -34, z: -26 }, { x: -46, z: 22 }, { x: -106, z: 22 }]
    },
    {
      id: 'd2', code: '02', name: 'ROPE WALK WORKS', sub: 'Clerestory Workshops · Auto · Gas', color: '#f08b46',
      points: [{ x: 14, z: -76 }, { x: 82, z: -76 }, { x: 82, z: -18 }, { x: 14, z: -18 }]
    },
    {
      id: 'd3', code: '03', name: 'FORE ST HIGH ST', sub: 'Shops · Diner · Colonnades', color: '#45d1c6',
      points: [{ x: -45, z: -50 }, { x: 8, z: -50 }, { x: 16, z: 24 }, { x: -45, z: 24 }]
    },
    {
      id: 'd4', code: '04', name: 'ST CLEMENTS PARISH', sub: 'Churchyard · Horror Shortcut', color: '#b47aff',
      points: [{ x: 34, z: -8 }, { x: 80, z: -8 }, { x: 80, z: 38 }, { x: 34, z: 38 }]
    },
    {
      id: 'd5', code: '05', name: 'KEY ST & QUAYSIDE', sub: '3F Hotel · Corner Restaurant', color: '#589cf0',
      points: [{ x: -106, z: 26 }, { x: -34, z: 26 }, { x: -34, z: 72 }, { x: -106, z: 72 }]
    },
    {
      id: 'd6', code: '06', name: 'WHERRY QUAY', sub: 'Old Maltings · Isaacs Courtyard', color: '#e6b84c',
      points: [{ x: -26, z: 42 }, { x: 26, z: 42 }, { x: 26, z: 68 }, { x: -26, z: 68 }]
    },
    {
      id: 'd7', code: '07', name: 'NEPTUNE HARBOUR', sub: 'Salthouse Hotel · Dock Yards', color: '#ff5d8f',
      points: [{ x: 38, z: 42 }, { x: 108, z: 42 }, { x: 108, z: 78 }, { x: 38, z: 78 }]
    }
  ]

  // =========================================================================
  // OFF-GRID CONTOUR-FOLLOWING STREET ORIENTATIONS (Buildings hug Fore St, Star Ln, Tacket St, Foundation St & Quay!)
  // =========================================================================
  const deg = d => +(d * Math.PI / 180).toFixed(4)
  const transforms = {
    wq_video:      { angle: deg(-11), ox: 0.4,  oz: -1.8 },
    wq_laundry:    { angle: deg(-9),  ox: 0.2,  oz: -0.6 },
    wq_grocer:     { angle: deg(-5),  ox: 0,    oz: -0.4 },
    wq_diner:      { angle: deg(-25), ox: -1.2, oz: 0.4 },
    wq_pharm:      { angle: deg(-55), ox: -0.4, oz: 0.2 },
    wq_fore_fl:    { angle: deg(-51), ox: -2.0, oz: 1.6 },
    wq_fill_fore1: { angle: deg(-50), ox: -1.4, oz: 1.6 },
    wq_fore_sh:    { angle: deg(-50), ox: -2.6, oz: 1.2 },
    wq_fill_star1: { angle: deg(38),  ox: 0.4,  oz: 0.6 },
    wq_fore_bar:   { angle: deg(-25), ox: -2.0, oz: -1.4 },
    wq_snooker:    { angle: deg(-25), ox: 0.6,  oz: 0.4 },
    wq_smart_h:    { angle: deg(-17), ox: 1.2,  oz: 0 },
    wq_smart_s:    { angle: deg(-17), ox: -1.2, oz: 0 },
    wq_key_fl:     { angle: deg(15),  ox: 0.8,  oz: 0.6 },
    wq_pizza:      { angle: deg(15),  ox: 0,    oz: 0.8 },
    wq_parish_t:   { angle: deg(-4),  ox: 0,    oz: 0.6 },
    wq_parish_s:   { angle: deg(-6),  ox: 0,    oz: 0.6 },
    wq_salthouse:  { angle: deg(-11), ox: 0,    oz: 0.4 },
    wq_dock_wh:    { angle: deg(-10), ox: 0.4,  oz: 0.6 }
  }

  return {
    name: 'map-1-wherry-quay',
    cells,
    strokes,
    walls,
    props,
    markers,
    districts,
    transforms
  }
}
