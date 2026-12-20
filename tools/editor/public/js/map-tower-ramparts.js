// MAP 2: TOWER RAMPARTS (Ipswich Town Centre — Sailmakers / Buttermarket / Dial Ln / Crown St)
// Ultra-dense Streets-meets-Interchange urban retail labyrinth with perimeter ring roads,
// dual indoor shopping arcades, TSB Bank Vault, Sainsbury's Supermarket & Clerestory Depot,
// Dial Lane pedestrian sniper choke, 12 player spawns, 5 militia zones, 3 horror lairs & extracts!
import { keyOf } from './wfc-solver.js'

export function createTowerRampartsMap() {
  const cells = {}
  const paintRect = (buildingId, type, x0, z0, w, d, extra = {}) => {
    for (let gx = x0; gx < x0 + w; gx++) {
      for (let gz = z0; gz < z0 + d; gz++) {
        cells[keyOf(gx, gz)] = { buildingId, type, ...extra }
      }
    }
  }

  // =========================================================================
  // 01 · TOWER RAMPARTS & WESTGATE EXCHANGE (NW: M&S, Primark, Bus Concourse)
  // =========================================================================
  paintRect('tr_ms',       'grocer',      -25, -21, 7, 4, { floors: 2, signText: 'M&S',     signTone: 'mint' })
  paintRect('tr_ms_arc',   'overhang',    -25, -17, 5, 1, { floors: 2, cladding: 'concrete', paint: 'cream', trim: 'brine' })
  paintRect('tr_primark',  'video_store', -31, -21, 5, 4, { floors: 2, signText: 'WESTGATE',signTone: 'blue' })
  paintRect('tr_lloyds_s', 'bookshop',    -16, -21, 4, 4, { floors: 2, signText: 'LLOYDS',  signTone: 'gold' })
  paintRect('tr_ramp_d',   'diner',       -31, -15, 4, 3, { floors: 1, signText: 'BUS CAFE',signTone: 'rose' })

  // =========================================================================
  // 02 · CROWN & TOWER QUARTER (NE: easyHotel, Tower St, Northgate St)
  // =========================================================================
  paintRect('tr_easyhotel','hotel',        28, -16, 5, 5, { floors: 3, signText: 'HOTEL',   signTone: 'rose' })
  paintRect('tr_crown_t',  'terrace',      18, -23, 5, 3, { floors: 3 })
  paintRect('tr_tower_b',  'bookshop',     17, -17, 4, 3, { floors: 2, signText: 'TOWER',   signTone: 'mint' })
  paintRect('tr_tower_ln', 'launderette',  17, -12, 4, 3, { floors: 2, signText: 'WASH',    signTone: 'mint' })
  paintRect('tr_crown_h',  'house',        28, -24, 4, 3, { floors: 2 })
  paintRect('tr_crown_sh', 'garden_shed',  33, -24, 1, 1, { floors: 1 })
  // Non-Accessible Sealed Filler Terraces & Shops filling streetfront gaps
  paintRect('tr_fill_crown','filler_terrace', 23, -23, 2, 3, { floors: 3 })
  paintRect('tr_fill_north','filler_shop',    28, -10, 3, 2, { floors: 2 })

  // =========================================================================
  // 03 · SAILMAKERS GALLERIA (Central-North: Twin Wings + 2F Steel Catwalk!)
  // =========================================================================
  paintRect('tr_sail_w',   'arcade',       -4, -22, 5, 7, { floors: 2, signText: 'SAILMAKE',signTone: 'rose' })
  paintRect('tr_sail_e',   'video_store',   4, -22, 5, 7, { floors: 2, signText: 'GALLERIA',signTone: 'mint' })
  paintRect('tr_sail_s',   'diner',        -4, -12, 6, 3, { floors: 2, signText: 'FOOD CRT',signTone: 'gold' })
  paintRect('tr_sail_n',   'post_office',   4, -12, 5, 3, { floors: 2, signText: 'EXCHANGE',signTone: 'blue' })
  // 2F Elevated Steel Galleria Skybridge linking West & East Sailmakers Wings!
  paintRect('tr_sail_gw',  'gangway',       1, -19, 3, 1, { floors: 2 })
  paintRect('tr_sail_gw',  'gangway',       2, -18, 1, 3, { floors: 2 })

  // =========================================================================
  // 04 · MUSEUM & ARCADE QUARTER (Central-West: Botanist, Arcade St, King St)
  // =========================================================================
  paintRect('tr_botanist', 'restaurant',  -20, -8,  5, 4, { floors: 2, signText: 'BOTANIST',signTone: 'gold' })
  paintRect('tr_bot_porch','porch',       -20, -4,  4, 1, { floors: 1 })
  paintRect('tr_arcade_w', 'bookshop',    -30, -8,  4, 4, { floors: 2, signText: 'ARCADE',  signTone: 'mint' })
  paintRect('tr_arcade_ov','overhang',    -26, -8,  1, 4, { floors: 2, cladding: 'brick', paint: 'clay', trim: 'wood' })
  paintRect('tr_library',  'library',     -30,  2,  5, 4, { floors: 2, signText: 'MUSEUM',  signTone: 'blue' })
  paintRect('tr_elm_fl',   'studio_apartment', -24, 10, 4, 3, { floors: 2 })
  paintRect('tr_king_ph',  'pharmacy',    -16,  1,  4, 3, { floors: 2, signText: 'APOTHEC', signTone: 'mint' })

  // =========================================================================
  // 05 · BUTTERMARKET VAULTS & DIAL LANE (Central-South: Mall, TSB Bank, Gym)
  // =========================================================================
  paintRect('tr_butter_w', 'arcade',       -9,  1,  7, 5, { floors: 2, signText: 'BUTTERMK',signTone: 'rose' })
  paintRect('tr_tsb_bank', 'post_office',   0,  1,  6, 4, { floors: 2, signText: 'TSB VAULT',signTone: 'blue' })
  paintRect('tr_tkmaxx',   'grocer',       -9,  9,  6, 5, { floors: 2, signText: 'DEPT STR',signTone: 'gold' })
  paintRect('tr_gym',      'workshop',     -1,  9,  6, 5, { floors: 1, signText: 'IRON GYM',signTone: 'rose' })
  paintRect('tr_dial_bar', 'restaurant',   -9, 17,  6, 4, { floors: 2, signText: 'CINEMA',  signTone: 'rose' })
  paintRect('tr_dial_sh',  'video_store',  -1, 17,  5, 4, { floors: 2, signText: 'RECORDS', signTone: 'mint' })

  // =========================================================================
  // 06 · FRIARS & QUEEN STREET ROW (SW: Terraces, Gardens, Mechanics Lockup)
  // =========================================================================
  paintRect('tr_queen_t',  'terrace',     -21, 18,  5, 3, { floors: 3 })
  paintRect('tr_queen_h',  'house',       -30, 18,  4, 3, { floors: 2 })
  paintRect('tr_queen_hg', 'home_garage', -26, 18,  2, 3, { floors: 1 })
  paintRect('tr_friars_g', 'garage',      -34, 11,  4, 4, { floors: 1, signText: 'FRIARS',  signTone: 'blue' })

  // =========================================================================
  // 07 · CARR ST & SAINSBURY'S DEPOT (SE: Supermarket, Clinic, Plough, Baker)
  // =========================================================================
  paintRect('tr_baker',    'bookshop',     14, -5,  5, 3, { floors: 2, signText: 'TH BAKER',signTone: 'gold' })
  paintRect('tr_clinic',   'pharmacy',     28,  1,  5, 4, { floors: 2, signText: 'CLINIC',  signTone: 'mint' })
  paintRect('tr_sainsbury','grocer',       14,  11, 7, 5, { floors: 1, signText: 'MARKET',  signTone: 'gold' })
  paintRect('tr_depot',    'warehouse',    29,  11, 5, 5, { floors: 1 }) // Clerestory Freight Depot east of Northgate St!
  paintRect('tr_plough',   'diner',        14,  19, 5, 3, { floors: 2, signText: 'PLOUGH',  signTone: 'rose' })
  paintRect('tr_plough_p', 'porch',        19,  19, 2, 3, { floors: 1 })
  paintRect('tr_carr_s',   'studio_apartment', 28, -5, 5, 3, { floors: 3 })

  // =========================================================================
  // PERIMETER RING ROADS, CENTRAL HIGH STREETS, DIAL LANE & LOADING YARDS
  // =========================================================================
  const strokes = [
    // Concrete Loading & Transit Aprons (Tower Ramparts Bus Bay + Sainsbury's Yard)
    {
      uid: 'tr_bus_apron', kind: 'poly', closed: true, groundType: 'concrete_yard', width: 10,
      points: [{ x: -102, z: -80 }, { x: -20, z: -80 }, { x: -20, z: -64 }, { x: -102, z: -64 }]
    },
    {
      uid: 'tr_depot_yard', kind: 'poly', closed: true, groundType: 'concrete_yard', width: 8,
      points: [{ x: 64, z: 26 }, { x: 104, z: 26 }, { x: 104, z: 68 }, { x: 64, z: 68 }]
    },
    // WFC Surface Car Parks (Non-Rectangular Trapezoid Sainsbury's / Carr St Car Park + Falcon St South Car Park!)
    {
      uid: 'tr_carpark_sainsbury', kind: 'poly', closed: true, groundType: 'carpark', width: 14,
      points: [
        { x: 37.9, z: -1.4 },
        { x: 70.9, z: 2.95 },
        { x: 70.9, z: 19.25 },
        { x: 37.9, z: 19.25 }
      ]
    },
    {
      uid: 'tr_carpark_falcon', kind: 'poly', closed: true, groundType: 'carpark', width: 12,
      points: [{ x: -2, z: 65 }, { x: 27, z: 65 }, { x: 27, z: 75.5 }, { x: -2, z: 71.8 }]
    },
    // WFC Common Plazas (Sailmakers Galleria Piazza + Museum / Arcade Common Square!)
    {
      uid: 'tr_sail_court', kind: 'poly', closed: true, groundType: 'common_plaza', width: 8,
      points: [{ x: -14, z: -68 }, { x: 32, z: -68 }, { x: 32, z: -26 }, { x: -14, z: -26 }]
    },
    {
      uid: 'tr_plaza_museum', kind: 'poly', closed: true, groundType: 'common_plaza', width: 10,
      points: [{ x: -92, z: 21 }, { x: -75, z: 21 }, { x: -75, z: 32 }, { x: -92, z: 32 }]
    },
    {
      uid: 'tr_court_tower', kind: 'poly', closed: true, groundType: 'common_plaza', width: 8,
      points: [{ x: 64.5, z: -55 }, { x: 71.0, z: -55 }, { x: 71.0, z: -30 }, { x: 64.5, z: -30 }]
    },
    // NE & SW Residential Gardens
    {
      uid: 'tr_garden_ne', kind: 'poly', closed: true, groundType: 'grass_garden', width: 5,
      points: [{ x: 86, z: -72.5 }, { x: 104, z: -72.5 }, { x: 104, z: -62 }, { x: 86, z: -62 }]
    },
    {
      uid: 'tr_garden_sw', kind: 'poly', closed: true, groundType: 'grass_garden', width: 5,
      points: [{ x: -89.5, z: 62 }, { x: -80, z: 62 }, { x: -80, z: 68.8 }, { x: -89.5, z: 68.8 }]
    },
    // NORTH RIM — Crown St & Tower Ramparts
    {
      uid: 'tr_crown_st', kind: 'bezier', closed: false, groundType: 'road_tarmac', width: 9.5,
      nodes: [
        { x: -112, z: -82, in: { x: -118, z: -82 }, out: { x: -60, z: -84 } },
        { x: 10,   z: -84, in: { x: -24, z: -84 },  out: { x: 46, z: -84 } },
        { x: 108,  z: -80, in: { x: 76, z: -82 },   out: { x: 114, z: -78 } }
      ]
    },
    // EAST RIM — Northgate St
    {
      uid: 'tr_northgate', kind: 'poly', closed: false, groundType: 'road_tarmac', width: 8.5,
      points: [{ x: 78, z: -88 }, { x: 78, z: 86 }]
    },
    // SOUTH RIM — Friars St -> Falcon St
    {
      uid: 'tr_falcon_st', kind: 'bezier', closed: false, groundType: 'road_tarmac', width: 9.0,
      nodes: [
        { x: -112, z: 78, in: { x: -118, z: 78 }, out: { x: -70, z: 76 } },
        { x: -34,  z: 76, in: { x: -52, z: 76 },  out: { x: -8, z: 80 } },
        { x: 34,   z: 84, in: { x: 12, z: 84 },   out: { x: 68, z: 84 } },
        { x: 108,  z: 84, in: { x: 86, z: 84 },   out: { x: 114, z: 84 } }
      ]
    },
    // WEST RIM — Museum St
    {
      uid: 'tr_museum_st', kind: 'bezier', closed: false, groundType: 'road_tarmac', width: 8.0,
      nodes: [
        { x: -102, z: -84, in: { x: -102, z: -90 }, out: { x: -102, z: -40 } },
        { x: -102, z: 16,  in: { x: -102, z: -12 }, out: { x: -100, z: 46 } },
        { x: -94,  z: 80,  in: { x: -98, z: 64 },   out: { x: -92, z: 88 } }
      ]
    },
    // CENTRAL HIGH STREET — Westgate St -> Buttermarket -> Carr St
    {
      uid: 'tr_westgate', kind: 'bezier', closed: false, groundType: 'pavement', width: 8.5,
      nodes: [
        { x: -102, z: -32, in: { x: -108, z: -34 }, out: { x: -66, z: -24 } },
        { x: -14,  z: -14, in: { x: -40, z: -18 },  out: { x: 18, z: -10 } },
        { x: 78,   z: -2,  in: { x: 48, z: -6 },    out: { x: 110, z: 2 } }
      ]
    },
    // LOWER-MID SPINE — Arcade St -> King St -> Buttermarket South
    {
      uid: 'tr_king_st', kind: 'poly', closed: false, groundType: 'alley_lane', width: 5.8,
      points: [{ x: -102, z: 14 }, { x: -38, z: 22 }, { x: 34, z: 24 }, { x: 78, z: 24 }]
    },
    // PEDESTRIAN CUT-THROUGHS: Lloyds Ave, Tower St, Princes St, Queen St & DIAL LANE!
    { uid: 'tr_lloyds',  kind: 'poly', closed: false, groundType: 'alley_lane', width: 5.2, points: [{ x: -24, z: -82 }, { x: -36, z: -22 }] },
    { uid: 'tr_tower_st',kind: 'poly', closed: false, groundType: 'alley_lane', width: 5.5, points: [{ x: 46,  z: -82 }, { x: 36,  z: -8 }] },
    { uid: 'tr_princes', kind: 'poly', closed: false, groundType: 'alley_lane', width: 5.5, points: [{ x: -36, z: -22 }, { x: -44, z: 22 }, { x: -78, z: 74 }] },
    { uid: 'tr_queen',   kind: 'poly', closed: false, groundType: 'road_tarmac',width: 6.5, points: [{ x: -38, z: 22 },  { x: -38, z: 76 }] },
    { uid: 'tr_dial_ln', kind: 'poly', closed: false, groundType: 'cobble',     width: 4.5, points: [{ x: 34,  z: -8 },  { x: 34,  z: 84 }] }
  ]

  // =========================================================================
  // FENCES, GATES, LOADING DEPOT BARRIERS & STREET RAILINGS
  // =========================================================================
  const walls = [
    // Sainsbury's Concrete Freight Yard Wall + Rolling Yard Gate!
    { uid: 'trw_dep1', kind: 'poly', wallType: 'precast_wall', points: [{ x: 86, z: 32 }, { x: 102, z: 32 }, { x: 102, z: 54 }] },
    { uid: 'trw_depg', kind: 'poly', wallType: 'yard_gate',    points: [{ x: 102, z: 54 }, { x: 102, z: 60 }] },
    { uid: 'trw_dep2', kind: 'poly', wallType: 'mesh_fence',   points: [{ x: 102, z: 60 }, { x: 102, z: 68 }, { x: 86, z: 68 }] },
    // NE House Backyard Fence + Timber Garden Gate (clear of Crown St south sidewalk!)
    { uid: 'trw_neg1', kind: 'poly', wallType: 'timber_fence', points: [{ x: 96, z: -72.4 }, { x: 104, z: -72.4 }, { x: 104, z: -68.5 }] },
    { uid: 'trw_negg', kind: 'poly', wallType: 'garden_gate',  points: [{ x: 104, z: -68.5 }, { x: 104, z: -66.5 }] },
    { uid: 'trw_neg2', kind: 'poly', wallType: 'timber_fence', points: [{ x: 104, z: -66.5 }, { x: 104, z: -63 }, { x: 96, z: -63 }] },
    // SW Residential Garden Fence + Timber Garden Gate (strictly clear of Falcon St & Princes St sidewalks!)
    { uid: 'trw_swg1', kind: 'poly', wallType: 'timber_fence', points: [{ x: -89, z: 62.5 }, { x: -89, z: 68.6 }, { x: -86, z: 68.6 }] },
    { uid: 'trw_swgg', kind: 'poly', wallType: 'garden_gate',  points: [{ x: -86, z: 68.6 }, { x: -83.8, z: 68.6 }] },
    { uid: 'trw_swg2', kind: 'poly', wallType: 'timber_fence', points: [{ x: -83.8, z: 68.6 }, { x: -80.2, z: 68.6 }, { x: -80.2, z: 62.5 }] },
    // Tower Ramparts Bus Concourse Guard Railings
    { uid: 'trw_bus1', kind: 'poly', wallType: 'steel_railing', points: [{ x: -94, z: -66 }, { x: -58, z: -66 }] },
    { uid: 'trw_bus2', kind: 'poly', wallType: 'steel_railing', points: [{ x: -48, z: -66 }, { x: -28, z: -66 }] }
  ]

  // =========================================================================
  // 80s RETRO-NOIR HERO PROPS, BUS SHELTERS, VEHICLES & LOOT CONTAINERS
  // =========================================================================
  const props = [
    // New Separated 80s Retro-Noir Review Props!
    { uid: 'trp_phone1', source: 'review', assetId: 'retro-payphone-kiosk',title: 'CRT Video-Payphone Booth',x: -54, y: 0, z: -72, angle: 0,    scale: 1, bounds: [1.32, 2.60, 1.36] },
    { uid: 'trp_press1', source: 'review', assetId: 'curb-newspaper-boxes',title: 'Noir Street Press Rack',  x: -34, y: 0, z: -72, angle: 0,    scale: 1, bounds: [1.88, 1.37, 0.55] },
    { uid: 'trp_term1',  source: 'review', assetId: 'cyber-terminal-kiosk',title: 'Dead-Drop Data Terminal', x: 6,   y: 0, z: -32, angle: 0,    scale: 1, bounds: [0.92, 2.78, 0.89] },
    { uid: 'trp_vhs1',   source: 'review', assetId: 'vhs-drop-box',        title: 'Night VHS Return Bin',    x: 24,  y: 0, z: -32, angle: 0,    scale: 1, bounds: [0.82, 1.38, 0.88] },
    { uid: 'trp_vend1',  source: 'review', assetId: 'crt-vending-bank',    title: 'Cyber-Soda Dispenser',    x: 28,  y: 0, z: 18.8,angle: 0,    scale: 1, bounds: [1.12, 2.06, 0.89] },
    { uid: 'trp_diner1', source: 'review', assetId: 'diner-neon-signpost', title: 'Arrowhead Diner Pylon',   x: 56,  y: 0, z: 72,  angle: 0.4,  scale: 1, bounds: [2.38, 4.12, 0.68] },
    { uid: 'trp_dish1',  source: 'review', assetId: 'rooftop-dish-array',  title: 'Microwave Relay Dish',    x: 98,  y: 0, z: 54,  angle: -1.2, scale: 1, bounds: [1.56, 2.82, 1.40] },
    { uid: 'trp_bench1', source: 'review', assetId: 'garden-potting-bench',title: 'Backyard Potting Bench',  x: -84, y: 0, z: 68,  angle: 0,    scale: 1, bounds: [1.50, 1.89, 0.70] },
    // StreetKit Shelters, Vehicles & High-Tier Loot
    { uid: 'trp_bus1',   source: 'street', assetId: 'shelter', title: 'Night shift shelter', x: -76, y: 0, z: -72, angle: 0,    scale: 1, bounds: [4.4, 2.6, 2.0] },
    { uid: 'trp_bus2',   source: 'street', assetId: 'shelter', title: 'Night shift shelter', x: -64, y: 0, z: -72, angle: 0,    scale: 1, bounds: [4.4, 2.6, 2.0] },
    { uid: 'trp_bus3',   source: 'street', assetId: 'shelter', title: 'Night shift shelter', x: -70, y: 0, z: 70,  angle: Math.PI, scale: 1, bounds: [4.4, 2.6, 2.0] },
    { uid: 'trp_truck1', source: 'prop',   assetId: 'truck',   title: 'Truck',               x: 92,  y: 0, z: 54,  angle: 1.57, scale: 1, bounds: [2.48, 2.9, 6.02] },
    { uid: 'trp_van1',   source: 'prop',   assetId: 'van',     title: 'Van',                 x: 72,  y: 0, z: -48, angle: 0,    scale: 1, bounds: [2.15, 2.36, 4.9] },
    { uid: 'trp_saloon', source: 'prop',   assetId: 'saloon',  title: 'Saloon',              x: -44, y: 0, z: 72,  angle: 1.57, scale: 1, bounds: [2.0, 1.5, 4.6] },
    { uid: 'trp_skip',   source: 'street', assetId: 'skip',    title: 'Demolition skip',     x: 94,  y: 0, z: 64,  angle: 0.1,  scale: 1, bounds: [3.6, 1.6, 2.0] },
    { uid: 'trp_vault',  source: 'container', assetId: 'Vault',      title: 'Authority vault',    x: 10, y: 0, z: 18,  angle: 0, scale: 1, bounds: [0.8, 0.6, 0.6] },
    { uid: 'trp_medic',  source: 'container', assetId: 'Medic',      title: 'Medical case',       x: 92, y: 0, z: 18,  angle: 0, scale: 1, bounds: [0.5, 0.3, 0.4] },
    { uid: 'trp_wcrate', source: 'container', assetId: 'WeaponCrate',title: 'Large weapon crate', x: 90, y: 0, z: 58,  angle: 0, scale: 1, bounds: [1.3, 0.37, 0.51] }
  ]

  // =========================================================================
  // 12 PLAYER SPAWNS, 5 MILITIA PATROLS, 3 HORROR LAIRS & 5 ASYMMETRIC EXTRACTS
  // =========================================================================
  const markers = [
    // 12 Perimeter Player Spawns
    { uid: 'trm_p1',  kind: 'player_spawn', x: -102, z: -76, label: 'Spawn 01 · Crown St NW' },
    { uid: 'trm_p2',  kind: 'player_spawn', x: -34,  z: -80, label: 'Spawn 02 · Tower Ramparts' },
    { uid: 'trm_p3',  kind: 'player_spawn', x: 46,   z: -80, label: 'Spawn 03 · Crown St East' },
    { uid: 'trm_p4',  kind: 'player_spawn', x: 82,   z: -74, label: 'Spawn 04 · Northgate NE' },
    { uid: 'trm_p5',  kind: 'player_spawn', x: 96,   z: -2,  label: 'Spawn 05 · Carr St East' },
    { uid: 'trm_p6',  kind: 'player_spawn', x: 98,   z: 58,  label: 'Spawn 06 · Depot Yard Gate' },
    { uid: 'trm_p7',  kind: 'player_spawn', x: 82,   z: 82,  label: 'Spawn 07 · Plough Corner' },
    { uid: 'trm_p8',  kind: 'player_spawn', x: 34,   z: 82,  label: 'Spawn 08 · Dial Ln South' },
    { uid: 'trm_p9',  kind: 'player_spawn', x: -38,  z: 74,  label: 'Spawn 09 · Queen / Falcon' },
    { uid: 'trm_p10', kind: 'player_spawn', x: -94,  z: 74,  label: 'Spawn 10 · Friars Bus Stop' },
    { uid: 'trm_p11', kind: 'player_spawn', x: -100, z: 14,  label: 'Spawn 11 · Arcade St West' },
    { uid: 'trm_p12', kind: 'player_spawn', x: -100, z: -32, label: 'Spawn 12 · Westgate West' },
    // 5 Militia Patrol Zones
    { uid: 'trm_m1',  kind: 'militia_zone', x: -64,  z: -72, label: 'Ramparts Bus Apron (3-4)' },
    { uid: 'trm_m2',  kind: 'militia_zone', x: 8,    z: 22,  label: 'TSB Vault & Buttermarket (4-5)' },
    { uid: 'trm_m3',  kind: 'militia_zone', x: 84,   z: 50,  label: 'Sainsbury Depot Guard (3)' },
    { uid: 'trm_m4',  kind: 'militia_zone', x: 76,   z: -34, label: 'Northgate / Hotel Watch (2-3)' },
    { uid: 'trm_m5',  kind: 'militia_zone', x: -38,  z: 68,  label: 'Friars / Queen Crossroad (2)' },
    // 3 Horror Lairs / Haunts
    { uid: 'trm_h1',  kind: 'horror_zone',  x: 6,    z: -52, label: 'Sailmakers Blackout Stalker' },
    { uid: 'trm_h2',  kind: 'horror_zone',  x: 34,   z: 42,  label: 'Dial Lane Tunnel Lurker' },
    { uid: 'trm_h3',  kind: 'horror_zone',  x: -82,  z: 36,  label: 'Museum Backyards Haunt' },
    // 5 Asymmetric Extracts
    { uid: 'trm_e1',  kind: 'extract',      x: 10,   z: -86, label: 'Extract · Crown Underpass' },
    { uid: 'trm_e2',  kind: 'extract',      x: 102,  z: -78, label: 'Extract · Northgate Alley' },
    { uid: 'trm_e3',  kind: 'extract',      x: 102,  z: 84,  label: 'Extract · Plough / Falcon E' },
    { uid: 'trm_e4',  kind: 'extract',      x: -106, z: 78,  label: 'Extract · Friars Coach Bay' },
    { uid: 'trm_e5',  kind: 'extract',      x: -106, z: -82, label: 'Extract · Museum NW Gate' },
    // 4 Tactical Roadblocks & Militia Checkpoints (Snap perpendicular across ring roads!)
    { uid: 'trm_rb1', kind: 'roadblock',    x: -10,  z: -84, label: 'Crown St Checkpoint' },
    { uid: 'trm_rb2', kind: 'roadblock',    x: 78,   z: -38, label: 'Northgate Barricade' },
    { uid: 'trm_rb3', kind: 'roadblock',    x: 4,    z: 81,  label: 'Falcon St Choke' },
    { uid: 'trm_rb4', kind: 'roadblock',    x: -102, z: -8,  label: 'Museum St Barricade' }
  ]

  // =========================================================================
  // 7 NAMED DISTRICT OVERLAY ZONES (Displayed on 2D CAD Map!)
  // =========================================================================
  const districts = [
    {
      id: 'd1', code: '01', name: 'TOWER RAMPARTS', sub: 'Bus Exchange · M&S · Westgate', color: '#589cf0',
      points: [{ x: -104, z: -80 }, { x: -24, z: -80 }, { x: -34, z: -32 }, { x: -104, z: -32 }]
    },
    {
      id: 'd2', code: '02', name: 'CROWN & TOWER QTR', sub: '3F Hotel · Tower St · Gardens', color: '#ff5d8f',
      points: [{ x: 46, z: -80 }, { x: 106, z: -80 }, { x: 106, z: -18 }, { x: 40, z: -18 }]
    },
    {
      id: 'd3', code: '03', name: 'SAILMAKERS GALLERIA', sub: 'Indoor Mall · 2F Catwalks · CQB', color: '#9c64f0',
      points: [{ x: -20, z: -76 }, { x: 38, z: -76 }, { x: 34, z: -16 }, { x: -24, z: -16 }]
    },
    {
      id: 'd4', code: '04', name: 'MUSEUM & ARCADE', sub: 'Botanist · Colonnades · Stealth', color: '#45d1c6',
      points: [{ x: -104, z: -28 }, { x: -34, z: -28 }, { x: -42, z: 32 }, { x: -104, z: 32 }]
    },
    {
      id: 'd5', code: '05', name: 'BUTTERMARKET & DIAL LN', sub: 'TSB Bank Vault · Mall · Gym', color: '#f08b46',
      points: [{ x: -34, z: -8 }, { x: 32, z: -8 }, { x: 32, z: 74 }, { x: -34, z: 74 }]
    },
    {
      id: 'd6', code: '06', name: 'FRIARS & QUEEN ST', sub: 'Terraces · Garages · Bus Choke', color: '#e6b84c',
      points: [{ x: -104, z: 36 }, { x: -40, z: 36 }, { x: -40, z: 76 }, { x: -104, z: 76 }]
    },
    {
      id: 'd7', code: '07', name: "CARR ST & SAINSBURY'S", sub: 'Supermarket · Depot · Clinic · Plough', color: '#42e09b',
      points: [{ x: 38, z: -16 }, { x: 106, z: -16 }, { x: 106, z: 78 }, { x: 38, z: 78 }]
    }
  ]

  // =========================================================================
  // OFF-GRID CONTOUR-FOLLOWING STREET ORIENTATIONS (Buildings aligned to their true bordering streets!)
  // =========================================================================
  const deg = d => +(d * Math.PI / 180).toFixed(4)
  const transforms = {
    tr_ramp_d:   { angle: deg(-11), ox: 0.4,  oz: 0.4 },
    tr_lloyds_s: { angle: deg(-11), ox: 0.2,  oz: 0 },
    tr_tower_b:  { angle: deg(-8),  ox: 0,    oz: 0 },
    tr_tower_ln: { angle: deg(-8),  ox: 0,    oz: 0 },
    tr_library:  { angle: deg(-7),  ox: 0,    oz: 0 },
    tr_friars_g: { angle: deg(5),   ox: 0,    oz: 0 },
    tr_king_ph:  { angle: deg(-10), ox: 0,    oz: -0.4 },
    tr_butter_w: { angle: deg(-3),  ox: 0,    oz: -0.4 },
    tr_tsb_bank: { angle: deg(-3),  ox: 0,    oz: -0.4 },
    tr_baker:    { angle: deg(-8),  ox: 0,    oz: 0.4 },
    tr_carr_s:   { angle: deg(0),   ox: 0,    oz: 0.4 },
    tr_elm_fl:   { angle: deg(-33), ox: 0.6,  oz: 0 },
    tr_dial_bar: { angle: deg(-6),  ox: 0,    oz: 0.2 },
    tr_dial_sh:  { angle: deg(-6),  ox: 0,    oz: 0.2 }
  }

  return {
    name: 'map-2-tower-ramparts',
    cells,
    strokes,
    walls,
    props,
    markers,
    districts,
    transforms
  }
}
