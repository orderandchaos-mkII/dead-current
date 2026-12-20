// Modular Taxonomy: Building Types -> Room Types -> Wall/Roof/Floor/Ceiling Kits -> Decorations & Furniture
// Grounded directly in Dead Current's real shaders, 151 GLB props, 115 StreetKit models, and 20 loot containers.

export const CELL_SIZE = 3.0 // 3.0 m Townscaper modular cell grid

// Game-authentic palette matching tools/districts/mesh.cjs & room-kit.cjs
export const PALETTE = {
  ink:     [0.053, 0.058, 0.102],
  tar:     [0.077, 0.077, 0.139],
  iron:    [0.230, 0.244, 0.332],
  slate:   [0.160, 0.223, 0.285],
  zinc:    [0.407, 0.450, 0.470],
  smoke:   [0.352, 0.357, 0.423],
  chalk:   [0.645, 0.635, 0.574],
  cream:   [0.820, 0.750, 0.575],
  clay:    [0.495, 0.285, 0.249],
  oxide:   [0.510, 0.185, 0.180],
  rust:    [0.385, 0.155, 0.115],
  wood:    [0.400, 0.260, 0.195],
  ochre:   [0.680, 0.450, 0.220],
  brine:   [0.175, 0.375, 0.355],
  ocean:   [0.285, 0.402, 0.472],
  moss:    [0.165, 0.280, 0.215],
  leaf:    [0.240, 0.420, 0.280],
  plum:    [0.275, 0.205, 0.295],
  glass:   [0.110, 0.220, 0.285],
  water:   [0.075, 0.145, 0.195],
  mint:    [0.190, 0.980, 0.620],
  rose:    [1.000, 0.160, 0.450],
  gold:    [1.000, 0.560, 0.150],
  blue:    [0.200, 0.720, 1.000],
  lime:    [0.516, 0.576, 0.453],
  dust:    [0.443, 0.380, 0.375],
  dinerRed:[0.690, 0.165, 0.205],
  teal:    [0.180, 0.520, 0.500]
}

export function rgbToHex(c) {
  return '#' + c.map(v => Math.max(0, Math.min(255, Math.round(v * 255))).toString(16).padStart(2, '0')).join('')
}

export function tint(c, m) {
  return [Math.min(1, c[0] * m), Math.min(1, c[1] * m), Math.min(1, c[2] * m)]
}

export const CLADDINGS = {
  brick:      { id: 'brick',      label: 'Kiln Brick',       matId: 58, swatch: '#8b4d3f' },
  concrete:   { id: 'concrete',   label: 'Cast Concrete',    matId: 55, swatch: '#7c818c' },
  corrugated: { id: 'corrugated', label: 'Corrugated Steel', matId: 56, swatch: '#4a5a68' },
  timber:     { id: 'timber',     label: 'Timber Plank',     matId: 57, swatch: '#734f38' },
  tile:       { id: 'tile',       label: 'Glazed Tile',      matId: 54, swatch: '#3d716c' },
  stone:      { id: 'stone',      label: 'Field Stone',      matId: 55, swatch: '#6d6b66' }
}

export const PAINT_SWATCHES = {
  chalk:   { id: 'chalk',   label: 'Chalk Render', rgb: PALETTE.chalk },
  cream:   { id: 'cream',   label: 'Warm Cream',   rgb: PALETTE.cream },
  clay:    { id: 'clay',    label: 'Kiln Clay',    rgb: PALETTE.clay },
  oxide:   { id: 'oxide',   label: 'Oxide Red',    rgb: PALETTE.oxide },
  brine:   { id: 'brine',   label: 'Brine Teal',   rgb: PALETTE.brine },
  ocean:   { id: 'ocean',   label: 'Harbour Blue', rgb: PALETTE.ocean },
  smoke:   { id: 'smoke',   label: 'Concrete Grey',rgb: PALETTE.smoke },
  slate:   { id: 'slate',   label: 'Dark Slate',   rgb: PALETTE.slate },
  wood:    { id: 'wood',    label: 'Tarred Wood',  rgb: PALETTE.wood },
  plum:    { id: 'plum',    label: 'Mulberry',     rgb: PALETTE.plum },
  moss:    { id: 'moss',    label: 'Olive Moss',   rgb: PALETTE.moss },
  zinc:    { id: 'zinc',    label: 'Galvanised',   rgb: PALETTE.zinc }
}

export const ROOF_TYPES = {
  flat:     { id: 'flat',     label: 'Flat Parapet + Plant' },
  gable:    { id: 'gable',    label: 'Pitched Gable' },
  hip:      { id: 'hip',      label: 'Hipped Roof (L/T Auto)' },
  sawtooth: { id: 'sawtooth', label: 'Sawtooth Northlight' },
  aframe:   { id: 'aframe',   label: 'Steep A-Frame Lodge' },
  steeple:  { id: 'steeple',  label: 'Gable + Bell Spire' },
  canopy:   { id: 'canopy',   label: 'Flat + Forecourt Canopy' }
}

export const FLOOR_TYPES = {
  concrete:       { id: 'concrete',       label: 'Concrete Slab',    matId: 11, color: PALETTE.smoke },
  timber:         { id: 'timber',         label: 'Timber Planks',    matId: 71, color: PALETTE.wood },
  checker_tile:   { id: 'checker_tile',   label: 'Checker Tile',     matId: 11, color: PALETTE.cream },
  iron_deck:      { id: 'iron_deck',      label: 'Iron Decking',     matId: 72, color: PALETTE.iron },
  workshop_stripe:{ id: 'workshop_stripe',label: 'Workshop Striped', matId: 72, color: PALETTE.slate },
  carpet_runner:  { id: 'carpet_runner',  label: 'Carpet & Runner',  matId: 13, color: PALETTE.plum },
  stone_flag:     { id: 'stone_flag',     label: 'Flagstone',        matId: 11, color: PALETTE.zinc },
  flooded:        { id: 'flooded',        label: 'Flooded Floor',    matId: 6,  color: PALETTE.water }
}

export const CEILING_TYPES = {
  plaster:        { id: 'plaster',        label: 'Flat Plaster' },
  timber_joists:  { id: 'timber_joists',  label: 'Timber Joists' },
  steel_truss:    { id: 'steel_truss',    label: 'Steel Trusses + Pipes' },
  gantry_hoist:   { id: 'gantry_hoist',   label: 'Industrial Gantry Hoist' },
  vaulted:        { id: 'vaulted',        label: 'Vaulted Rafters' },
  suspended_grid: { id: 'suspended_grid', label: 'Suspended Fluorescent Grid' }
}

// 14 Paintable Wall & Boundary Types (exterior fences/walls + building wall overrides)
export const WALL_TYPES = {
  brick_wall:      { id: 'brick_wall',      label: 'Kiln Brick Wall',     category: 'Masonry',    height: 2.3, thickness: 0.32, matId: 58, color: PALETTE.clay,   cap: PALETTE.slate, posts: true,  solid: true,  swatch: '#9c5442' },
  broken_wall:     { id: 'broken_wall',     label: 'Broken Brick Wall',   category: 'Masonry',    height: 2.1, thickness: 0.32, matId: 58, color: PALETTE.clay,   cap: PALETTE.smoke, posts: false, solid: true,  broken: true, swatch: '#7a4538' },
  concrete_wall:   { id: 'concrete_wall',   label: 'Concrete Slab Wall',  category: 'Masonry',    height: 2.5, thickness: 0.34, matId: 55, color: PALETTE.smoke,  cap: PALETTE.iron,  posts: true,  solid: true,  swatch: '#7b828e' },
  precast_wall:    { id: 'precast_wall',    label: 'Diamond Precast',     category: 'Masonry',    height: 2.6, thickness: 0.30, matId: 55, color: PALETTE.chalk,  cap: PALETTE.slate, posts: true,  solid: true,  diamond: true, swatch: '#a7a59a' },
  stone_wall:      { id: 'stone_wall',      label: 'Field Stone Wall',    category: 'Masonry',    height: 1.5, thickness: 0.44, matId: 55, color: PALETTE.zinc,   cap: PALETTE.smoke, posts: false, solid: true,  swatch: '#7d807e' },
  short_wall:      { id: 'short_wall',      label: 'Low Dwarf Wall',      category: 'Masonry',    height: 0.95,thickness: 0.32, matId: 58, color: PALETTE.clay,   cap: PALETTE.chalk, posts: true,  solid: true,  swatch: '#b87660' },
  brick_pier_railings:{id:'brick_pier_railings',label:'Brick Piers + Railings',category:'Masonry',height: 1.45,thickness: 0.30, matId: 58, color: PALETTE.clay,   cap: PALETTE.chalk, posts: true,  solid: true,  pierRailings: true, swatch: '#9c5c52' },
  retaining_wall:  { id: 'retaining_wall',  label: 'Brick Retaining Wall',category: 'Masonry',    height: 1.45,thickness: 0.38, matId: 58, color: PALETTE.clay,   cap: PALETTE.smoke, posts: true,  solid: true,  retaining: true, swatch: '#8b5142' },
  privet_hedge:    { id: 'privet_hedge',    label: 'Clipped Privet Hedge',category: 'Hedges',     height: 1.15,thickness: 0.62, matId: 13, color: PALETTE.moss,   cap: PALETTE.leaf,  posts: false, solid: true,  hedge: 'privet', swatch: '#2e5c3a' },
  tall_hedgerow:   { id: 'tall_hedgerow',   label: 'Mature Tree Hedgerow',category: 'Hedges',     height: 2.55,thickness: 1.12, matId: 13, color: PALETTE.moss,   cap: PALETTE.leaf,  posts: false, solid: true,  hedge: 'hawthorn', swatch: '#244a2e' },
  corrugated_fence:{ id: 'corrugated_fence',label: 'Corrugated Tin Fence',category: 'Fencing',    height: 2.4, thickness: 0.16, matId: 56, color: PALETTE.brine,  cap: PALETTE.tar,   posts: true,  solid: true,  swatch: '#3a726d' },
  timber_fence:    { id: 'timber_fence',    label: 'Timber Board Fence',  category: 'Fencing',    height: 2.0, thickness: 0.16, matId: 57, color: PALETTE.wood,   cap: PALETTE.ochre, posts: true,  solid: true,  swatch: '#7a523c' },
  palisade_fence:  { id: 'palisade_fence',  label: 'Steel Palisade Fence',category: 'Fencing',    height: 2.4, thickness: 0.14, matId: 3,  color: PALETTE.slate,  cap: PALETTE.iron,  posts: true,  solid: true,  palisade: true, swatch: '#4a5c6b' },
  mesh_fence:      { id: 'mesh_fence',      label: 'Weldmesh Chain-Link', category: 'Fencing',    height: 2.4, thickness: 0.10, matId: 3,  color: PALETTE.zinc,   cap: PALETTE.iron,  posts: true,  solid: true,  mesh: true, swatch: '#65808f' },
  steel_railing:   { id: 'steel_railing',   label: 'Steel Safety Railing',category: 'Railings',   height: 1.08,thickness: 0.08, matId: 3,  color: PALETTE.slate,  cap: PALETTE.gold,  posts: true,  solid: true,  railingStyle: 'industrial', swatch: '#d6a438' },
  timber_balustrade:{id:'timber_balustrade',label: 'Porch Balustrade',    category: 'Railings',   height: 1.00,thickness: 0.10, matId: 57, color: PALETTE.chalk,  cap: PALETTE.wood,  posts: true,  solid: true,  railingStyle: 'balustrade', swatch: '#cfc5b4' },
  knee_rail:       { id: 'knee_rail',       label: 'Car Park Knee Rail',  category: 'Roadside',   height: 0.68,thickness: 0.14, matId: 3,  color: PALETTE.tar,    cap: PALETTE.gold,  posts: true,  solid: true,  kneeRail: true, swatch: '#3d4554' },
  guard_rail:      { id: 'guard_rail',      label: 'Steel Guard Rail',    category: 'Roadside',   height: 0.9, thickness: 0.14, matId: 3,  color: PALETTE.zinc,   cap: PALETTE.gold,  posts: true,  solid: true,  rail: true, swatch: '#c48d3f' },
  yard_gate:       { id: 'yard_gate',       label: 'Rolling Yard Gate',   category: 'Gates',      height: 2.4, thickness: 0.20, matId: 3,  color: PALETTE.oxide,  cap: PALETTE.gold,  posts: true,  solid: false, gate: true, swatch: '#c94c42' },
  garden_gate:     { id: 'garden_gate',     label: 'Timber Garden Gate',  category: 'Gates',      height: 1.9, thickness: 0.14, matId: 57, color: PALETTE.wood,   cap: PALETTE.ochre, posts: true,  solid: false, gateStyle: 'timber', swatch: '#a36b47' },
  iron_gate:       { id: 'iron_gate',       label: 'Wrought Iron Gate',   category: 'Gates',      height: 1.8, thickness: 0.12, matId: 3,  color: PALETTE.tar,    cap: PALETTE.smoke, posts: true,  solid: false, gateStyle: 'iron',   swatch: '#4c5666' },
  brick_arch_entry:{ id: 'brick_arch_entry',label: 'Courtyard Coach Arch',category: 'Gates',      height: 2.85,thickness: 0.44, matId: 58, color: PALETTE.clay,   cap: PALETTE.chalk, posts: true,  solid: false, gateStyle: 'coach_arch', swatch: '#b5634d' },
  interior_partition:{id:'interior_partition',label:'Interior Partition', category: 'Building',   height: 3.4, thickness: 0.18, matId: 55, color: PALETTE.cream,  cap: PALETTE.tar,   posts: false, solid: true,  swatch: '#d2c299' },
  shopfront_glazing:{id:'shopfront_glazing',label: 'Shopfront Glazing',   category: 'Building',   height: 3.4, thickness: 0.24, matId: 59, color: PALETTE.glass,  cap: PALETTE.brine, posts: true,  solid: true,  glazed: true, swatch: '#39849e' },
  roller_shutter:  { id: 'roller_shutter',  label: 'Roller Shutter Bay',  category: 'Building',   height: 3.4, thickness: 0.26, matId: 56, color: PALETTE.oxide,  cap: PALETTE.tar,   posts: true,  solid: true,  shutter: true, swatch: '#993b3b' }
}

// Ground & Terrain Vector Paint Brushes
export const GROUND_TYPES = {
  road_tarmac:   { id: 'road_tarmac',   label: 'Tarmac Road',     color: '#262b38', rgb: [0.14, 0.16, 0.21], width: 8.5, road: true,  markings: true },
  alley_lane:    { id: 'alley_lane',    label: 'Alley / Service', color: '#323641', rgb: [0.19, 0.21, 0.25], width: 4.5, road: true,  markings: false },
  pavement:      { id: 'pavement',      label: 'Pavement / Walk', color: '#585c66', rgb: [0.35, 0.37, 0.41], width: 3.2, road: false, markings: false },
  cobble:        { id: 'cobble',        label: 'Cobble Square',   color: '#635d58', rgb: [0.39, 0.36, 0.34], width: 6.0, road: false, markings: false, lotKind: 'plaza' },
  common_plaza:  { id: 'common_plaza',  label: 'Common Plaza',    color: '#6c665d', rgb: [0.42, 0.39, 0.35], width: 8.0, road: false, markings: false, lotKind: 'plaza' },
  carpark:       { id: 'carpark',       label: 'Car Park / Lot',  color: '#2e3442', rgb: [0.18, 0.20, 0.26], width: 10.0, road: false, markings: false, lotKind: 'carpark' },
  concrete_yard: { id: 'concrete_yard', label: 'Concrete Yard',   color: '#4e545e', rgb: [0.30, 0.32, 0.36], width: 8.0, road: false, markings: false, lotKind: 'yard' },
  gravel_dirt:   { id: 'gravel_dirt',   label: 'Gravel / Dirt',   color: '#5a4a3c', rgb: [0.35, 0.29, 0.23], width: 5.0, road: false, markings: false },
  grass_garden:  { id: 'grass_garden',  label: 'Garden / Grass',  color: '#2e4d37', rgb: [0.18, 0.30, 0.22], width: 6.0, road: false, markings: false, lotKind: 'garden' },
  water_canal:   { id: 'water_canal',   label: 'Canal / Water',   color: '#193748', rgb: [0.09, 0.20, 0.27], width: 9.0, road: false, water: true }
}

// Open-plan zone classification (grounded in Neufert Architects' Data & FOH/BOH ratios):
// Rooms sharing the same openGroup dissolve interior walls between them (open-plan shopfloors,
// dining+bar halls, nave+chancel, living+entry), while 'enclosed' rooms always get solid walls & doors!
export const ROOM_ENCLOSURE = {
  shopfront:     'public_open',
  showroom:      'public_open',
  retail_aisles: 'public_open',
  counter_bay:   'public_open',
  laundry_hall:  'public_open',
  dining_floor:  'public_open',
  bar_floor:     'public_open',
  reading_room:  'public_open',
  arcade_floor:  'public_open',
  dispensary:    'public_open',
  nave:          'public_open',
  chancel:       'public_open',
  forecourt:     'public_open',
  entry_hall:    'public_open',
  waiting_room:  'public_open',
  living_room:   'public_open',
  studio_living: 'public_open',
  vehicle_bay:   'industrial_open',
  saw_hall:      'industrial_open',
  machine_shop:  'industrial_open',
  warehouse_bay: 'industrial_open',
  porch_deck:    'public_open',
  colonnade_bay: 'public_open',
  catwalk_deck:  'industrial_open',
  garden_shed_room: 'industrial_open',
  home_garage_room: 'industrial_open',
  // Always enclosed rooms (acoustic / hygiene / security / utility):
  storeroom:     'enclosed',
  cold_store:    'enclosed',
  kitchen:       'enclosed',
  back_office:   'enclosed',
  boiler_room:   'enclosed',
  vestry:        'enclosed',
  bedroom:       'enclosed',
  bathroom:      'enclosed'
}

// 28 Modular Room Types — every room has explicit Pathway Rules, surface finishes, lighting, and furniture grammar!
// Furniture names prefixed with "prop:" use real GLB props from /api/assets/mesh; others use procedural composite assemblies.
export const ROOM_TYPES = {
  shopfront: {
    id: 'shopfront', label: 'Shopfront', badge: 'SF', color: '#4db8ff',
    floor: 'checker_tile', wallPaint: 'cream', trim: 'brine', ceiling: 'suspended_grid', light: 'tube', lightTone: 2,
    minSpine: 1.8, minAisle: 1.4, lootPool: 'Cash',
    wallItems: ['screens', 'tapes', 'prop:shop-shelves', 'prop:vending-machine'],
    islandItems: ['counter', 'tillstand']
  },
  showroom: {
    id: 'showroom', label: 'Showroom / Video', badge: 'SR', color: '#c45bff',
    floor: 'carpet_runner', wallPaint: 'plum', trim: 'brine', ceiling: 'suspended_grid', light: 'tube', lightTone: 1,
    minSpine: 1.8, minAisle: 1.45, loopPreferred: true, lootPool: 'Recorder',
    wallItems: ['tapes', 'screens', 'tapes', 'prop:television', 'prop:cupboard'],
    islandItems: ['tape_gondola', 'counter', 'couch']
  },
  retail_aisles: {
    id: 'retail_aisles', label: 'Retail Aisles', badge: 'RT', color: '#53c68c',
    floor: 'checker_tile', wallPaint: 'lime', trim: 'oxide', ceiling: 'suspended_grid', light: 'tube', lightTone: 2,
    minSpine: 1.8, minAisle: 1.45, loopPreferred: true, lootPool: 'Produce',
    wallItems: ['prop:shop-shelves', 'prop:chest-freezer', 'produce', 'prop:vending-machine'],
    islandItems: ['retail_gondola', 'produce', 'counter']
  },
  counter_bay: {
    id: 'counter_bay', label: 'Counter / Till', badge: 'CT', color: '#f2a649',
    floor: 'checker_tile', wallPaint: 'cream', trim: 'oxide', ceiling: 'plaster', light: 'pendant', lightTone: 3,
    minSpine: 1.8, minAisle: 1.35, lootPool: 'Cash',
    wallItems: ['prop:cupboard', 'prop:cigarette-machine', 'prop:shop-shelves', 'files'],
    islandItems: ['counter', 'tillstand']
  },
  laundry_hall: {
    id: 'laundry_hall', label: 'Launderette Hall', badge: 'LN', color: '#45d1c6',
    floor: 'checker_tile', wallPaint: 'chalk', trim: 'brine', ceiling: 'suspended_grid', light: 'tube', lightTone: 2,
    minSpine: 1.9, minAisle: 1.6, loopPreferred: true, lootPool: 'Duffel',
    wallItems: ['washers', 'washers', 'prop:vending-machine', 'prop:laundry-rack', 'prop:locker-bank'],
    islandItems: ['linen', 'bench']
  },
  dining_floor: {
    id: 'dining_floor', label: 'Diner / Dining', badge: 'DN', color: '#f0625d',
    floor: 'checker_tile', wallPaint: 'cream', trim: 'dinerRed', ceiling: 'suspended_grid', light: 'pendant', lightTone: 3,
    minSpine: 1.85, minAisle: 1.3, loopPreferred: true, lootPool: 'Cooler',
    wallItems: ['diner_booth', 'diner_booth', 'diner_booth', 'prop:vending-machine', 'prop:cupboard'],
    islandItems: ['diner_counter', 'supper']
  },
  bar_floor: {
    id: 'bar_floor', label: 'Bar / Lounge', badge: 'BR', color: '#d45f8c',
    floor: 'timber', wallPaint: 'plum', trim: 'wood', ceiling: 'timber_joists', light: 'pendant', lightTone: 1,
    minSpine: 1.8, minAisle: 1.35, lootPool: 'Cash',
    wallItems: ['diner_booth', 'couch', 'prop:cigarette-machine', 'prop:television'],
    islandItems: ['diner_counter', 'supper']
  },
  reading_room: {
    id: 'reading_room', label: 'Library / Books', badge: 'LB', color: '#c48f47',
    floor: 'timber', wallPaint: 'cream', trim: 'wood', ceiling: 'timber_joists', light: 'pendant', lightTone: 3,
    minSpine: 1.8, minAisle: 1.45, loopPreferred: true, lootPool: 'Files',
    wallItems: ['books', 'books', 'books', 'card_catalogue', 'prop:cupboard'],
    islandItems: ['reading_table', 'double_stacks', 'writing']
  },
  arcade_floor: {
    id: 'arcade_floor', label: 'Arcade Floor', badge: 'AR', color: '#ff4da6',
    floor: 'carpet_runner', wallPaint: 'plum', trim: 'oxide', ceiling: 'suspended_grid', light: 'tube', lightTone: 1,
    minSpine: 1.85, minAisle: 1.45, loopPreferred: true, lootPool: 'Cash',
    wallItems: ['cabinets', 'cabinets', 'prop:vending-machine', 'prop:cigarette-machine', 'screens'],
    islandItems: ['cabinets', 'couch']
  },
  dispensary: {
    id: 'dispensary', label: 'Pharmacy / Clinic', badge: 'RX', color: '#5be3a1',
    floor: 'checker_tile', wallPaint: 'chalk', trim: 'brine', ceiling: 'suspended_grid', light: 'tube', lightTone: 2,
    minSpine: 1.8, minAisle: 1.4, lootPool: 'Medic',
    wallItems: ['pharmacy', 'pharmacy', 'files', 'prop:locker-bank'],
    islandItems: ['counter', 'prop:medical-cart', 'ward']
  },
  nave: {
    id: 'nave', label: 'Church Nave', badge: 'NV', color: '#9c86e8',
    floor: 'stone_flag', wallPaint: 'chalk', trim: 'wood', ceiling: 'vaulted', light: 'pendant', lightTone: 3,
    minSpine: 2.2, minAisle: 1.3, lootPool: 'Reliquary',
    wallItems: ['prop:font', 'books', 'prop:organ'],
    islandItems: ['prop:pew', 'prop:pew', 'prop:pew']
  },
  chancel: {
    id: 'chancel', label: 'Altar / Chancel', badge: 'AL', color: '#e6c15c',
    floor: 'carpet_runner', wallPaint: 'cream', trim: 'wood', ceiling: 'vaulted', light: 'pendant', lightTone: 3,
    minSpine: 2.0, minAisle: 1.5, lootPool: 'Reliquary',
    wallItems: ['prop:altar', 'prop:organ', 'prop:lectern'],
    islandItems: ['prop:lectern']
  },
  vestry: {
    id: 'vestry', label: 'Vestry / Sacristy', badge: 'VS', color: '#8f7eb5',
    floor: 'timber', wallPaint: 'cream', trim: 'wood', ceiling: 'timber_joists', light: 'pendant', lightTone: 3,
    minSpine: 1.5, minAisle: 1.25, lootPool: 'Reliquary',
    wallItems: ['books', 'prop:cupboard', 'writing'],
    islandItems: []
  },
  forecourt: {
    id: 'forecourt', label: 'Gas Forecourt', badge: 'GS', color: '#f79b34',
    floor: 'concrete', wallPaint: 'cream', trim: 'oxide', ceiling: 'plaster', light: 'tube', lightTone: 2,
    minSpine: 2.2, minAisle: 1.6, lootPool: 'Utility',
    wallItems: ['oilrack', 'prop:vending-machine', 'prop:shop-shelves', 'prop:chest-freezer'],
    islandItems: ['counter', 'tillstand']
  },
  vehicle_bay: {
    id: 'vehicle_bay', label: 'Mechanic Bay', badge: 'MC', color: '#5c91c9',
    floor: 'workshop_stripe', wallPaint: 'ocean', trim: 'oxide', ceiling: 'gantry_hoist', light: 'tube', lightTone: 0,
    minSpine: 2.0, minAisle: 1.4, loopPreferred: true, lootPool: 'Service',
    wallItems: ['prop:rolling-cabinet', 'prop:workbench', 'prop:parts-rack', 'prop:drill-press', 'drums', 'prop:locker-bank'],
    islandItems: ['car_lift', 'prop:motorbike', 'motorstand']
  },
  saw_hall: {
    id: 'saw_hall', label: 'Saw Hall / Mill', badge: 'LM', color: '#b57b42',
    floor: 'workshop_stripe', wallPaint: 'dust', trim: 'wood', ceiling: 'gantry_hoist', light: 'tube', lightTone: 3,
    minSpine: 2.0, minAisle: 1.45, loopPreferred: true, lootPool: 'Freight',
    wallItems: ['planks', 'firewood', 'prop:workbench', 'prop:warehouse-rack', 'prop:locker-bank'],
    islandItems: ['sawbench', 'planks', 'prop:hand-truck']
  },
  machine_shop: {
    id: 'machine_shop', label: 'Machine / Weld', badge: 'MS', color: '#6b7e94',
    floor: 'workshop_stripe', wallPaint: 'ocean', trim: 'slate', ceiling: 'steel_truss', light: 'tube', lightTone: 0,
    minSpine: 1.85, minAisle: 1.35, loopPreferred: true, lootPool: 'Service',
    wallItems: ['weldbay', 'prop:workbench', 'prop:drill-press', 'prop:compressor', 'prop:rolling-cabinet'],
    islandItems: ['prop:lathe', 'drums']
  },
  warehouse_bay: {
    id: 'warehouse_bay', label: 'Warehouse Bay', badge: 'WH', color: '#788494',
    floor: 'iron_deck', wallPaint: 'dust', trim: 'slate', ceiling: 'steel_truss', light: 'tube', lightTone: 3,
    minSpine: 2.0, minAisle: 1.5, loopPreferred: true, lootPool: 'Freight',
    wallItems: ['prop:warehouse-rack', 'prop:warehouse-rack', 'stack', 'drums', 'prop:locker-bank'],
    islandItems: ['prop:warehouse-rack', 'trolley', 'prop:pallet-jack']
  },
  storeroom: {
    id: 'storeroom', label: 'Storeroom', badge: 'ST', color: '#8f8472',
    floor: 'concrete', wallPaint: 'dust', trim: 'slate', ceiling: 'plaster', light: 'tube', lightTone: 3,
    minSpine: 1.5, minAisle: 1.25, lootPool: 'Utility',
    wallItems: ['prop:warehouse-rack', 'prop:shelves', 'stack', 'prop:locker-bank', 'prop:crate'],
    islandItems: ['trolley', 'prop:hand-truck']
  },
  cold_store: {
    id: 'cold_store', label: 'Cold Store', badge: 'CS', color: '#58b4cc',
    floor: 'iron_deck', wallPaint: 'ocean', trim: 'brine', ceiling: 'steel_truss', light: 'tube', lightTone: 0,
    minSpine: 1.6, minAisle: 1.3, lootPool: 'Cooler',
    wallItems: ['icebox', 'prop:chest-freezer', 'prop:warehouse-rack', 'drums'],
    islandItems: ['trolley']
  },
  back_office: {
    id: 'back_office', label: 'Back Office', badge: 'OF', color: '#8ea67c',
    floor: 'timber', wallPaint: 'lime', trim: 'slate', ceiling: 'plaster', light: 'pendant', lightTone: 0,
    minSpine: 1.5, minAisle: 1.25, lootPool: 'Files',
    wallItems: ['files', 'books', 'prop:cupboard', 'prop:locker'],
    islandItems: ['writing']
  },
  kitchen: {
    id: 'kitchen', label: 'Kitchen', badge: 'KT', color: '#e6b85c',
    floor: 'checker_tile', wallPaint: 'cream', trim: 'brine', ceiling: 'plaster', light: 'tube', lightTone: 3,
    minSpine: 1.6, minAisle: 1.3, lootPool: 'Cooler',
    wallItems: ['range', 'prop:chest-freezer', 'prop:cupboard', 'produce'],
    islandItems: ['supper', 'counter']
  },
  living_room: {
    id: 'living_room', label: 'Living Room', badge: 'LV', color: '#d48d59',
    floor: 'timber', wallPaint: 'cream', trim: 'plum', ceiling: 'timber_joists', light: 'pendant', lightTone: 3,
    minSpine: 1.55, minAisle: 1.3, lootPool: 'Suitcase', pattern: 'pairwise_living',
    wallItems: ['screens', 'books', 'prop:cupboard', 'couch'],
    islandItems: ['tea', 'armchair']
  },
  studio_living: {
    id: 'studio_living', label: 'Studio Living / Bed', badge: 'SA', color: '#db9c58',
    floor: 'timber', wallPaint: 'cream', trim: 'brine', ceiling: 'timber_joists', light: 'pendant', lightTone: 3,
    minSpine: 1.45, minAisle: 1.25, lootPool: 'Suitcase', pattern: 'studio_compact',
    wallItems: ['bed', 'range', 'screens', 'books', 'prop:cupboard'],
    islandItems: ['couch', 'tea']
  },
  bedroom: {
    id: 'bedroom', label: 'Bedroom / Bunk', badge: 'BD', color: '#8c76a8',
    floor: 'timber', wallPaint: 'cream', trim: 'plum', ceiling: 'plaster', light: 'pendant', lightTone: 3,
    minSpine: 1.45, minAisle: 1.25, lootPool: 'Suitcase',
    wallItems: ['bed', 'prop:cupboard', 'prop:locker', 'writing'],
    islandItems: []
  },
  bathroom: {
    id: 'bathroom', label: 'Bathroom / WC', badge: 'WC', color: '#6cbcd4',
    floor: 'checker_tile', wallPaint: 'chalk', trim: 'brine', ceiling: 'plaster', light: 'tube', lightTone: 2,
    minSpine: 1.35, minAisle: 1.25, lootPool: 'Medic',
    wallItems: ['bath_tub', 'vanity_sink', 'prop:laundry-rack'],
    islandItems: []
  },
  entry_hall: {
    id: 'entry_hall', label: 'Entry / Reception', badge: 'EN', color: '#d4b46a',
    floor: 'timber', wallPaint: 'cream', trim: 'oxide', ceiling: 'plaster', light: 'pendant', lightTone: 3,
    minSpine: 1.8, minAisle: 1.35, lootPool: 'Suitcase',
    wallItems: ['concierge', 'luggage', 'prop:cupboard', 'post'],
    islandItems: ['bench']
  },
  waiting_room: {
    id: 'waiting_room', label: 'Waiting Room', badge: 'WT', color: '#6b9ec2',
    floor: 'concrete', wallPaint: 'ocean', trim: 'oxide', ceiling: 'suspended_grid', light: 'tube', lightTone: 0,
    minSpine: 1.8, minAisle: 1.35, lootPool: 'Duffel',
    wallItems: ['bench', 'prop:vending-machine', 'prop:cigarette-machine', 'luggage'],
    islandItems: ['bench']
  },
  boiler_room: {
    id: 'boiler_room', label: 'Boiler / Utility', badge: 'BL', color: '#a85a47',
    floor: 'iron_deck', wallPaint: 'dust', trim: 'oxide', ceiling: 'steel_truss', light: 'tube', lightTone: 1,
    minSpine: 1.6, minAisle: 1.3, lootPool: 'Utility',
    wallItems: ['prop:boiler', 'mainsboard', 'prop:generator', 'prop:compressor', 'drums'],
    islandItems: []
  },
  porch_deck: {
    id: 'porch_deck', label: 'Covered Porch / Deck', badge: 'PR', color: '#c99b66',
    floor: 'timber', wallPaint: 'chalk', trim: 'wood', ceiling: 'timber_joists', light: 'pendant', lightTone: 3,
    minSpine: 2.0, minAisle: 1.5, lootPool: 'Suitcase',
    wallItems: [], islandItems: []
  },
  colonnade_bay: {
    id: 'colonnade_bay', label: 'Overhang / Colonnade', badge: 'OV', color: '#7fa3bf',
    floor: 'stone_flag', wallPaint: 'chalk', trim: 'slate', ceiling: 'plaster', light: 'pendant', lightTone: 2,
    minSpine: 2.2, minAisle: 1.8, lootPool: 'Duffel',
    wallItems: [], islandItems: []
  },
  catwalk_deck: {
    id: 'catwalk_deck', label: 'Gangway / Catwalk', badge: 'GW', color: '#e6b84c',
    floor: 'iron_deck', wallPaint: 'slate', trim: 'gold', ceiling: 'steel_truss', light: 'tube', lightTone: 3,
    minSpine: 2.0, minAisle: 1.6, lootPool: 'Utility',
    wallItems: [], islandItems: []
  },
  garden_shed_room: {
    id: 'garden_shed_room', label: 'Garden Shed', badge: 'SH', color: '#8f6743',
    floor: 'timber', wallPaint: 'wood', trim: 'ochre', ceiling: 'timber_joists', light: 'pendant', lightTone: 3,
    minSpine: 1.4, minAisle: 1.25, lootPool: 'Utility',
    wallItems: ['prop:workbench', 'prop:cupboard', 'prop:shelves', 'drums'],
    islandItems: []
  },
  home_garage_room: {
    id: 'home_garage_room', label: 'Domestic Garage', badge: 'DG', color: '#6b7e91',
    floor: 'concrete', wallPaint: 'cream', trim: 'slate', ceiling: 'timber_joists', light: 'tube', lightTone: 2,
    minSpine: 1.9, minAisle: 1.4, lootPool: 'Service',
    wallItems: ['prop:workbench', 'prop:rolling-cabinet', 'prop:parts-rack', 'prop:locker', 'oilrack'],
    islandItems: ['prop:motorbike']
  }
}

// 18 Standard Common Building Types — paint cells with any type and the WFC + Room Grammar handles the rest!
export const BUILDING_TYPES = {
  video_store: {
    id: 'video_store', label: 'Video Store', group: 'Commercial', color: '#9c4ce6',
    cladding: 'tile', paint: 'plum', trim: 'brine', roof: 'flat', floors: 1, storyHeight: 3.6,
    shopfront: true, signText: 'VIDEO', signTone: 'rose', signMount: 'blade', canopy: 'step',
    fohRatio: 0.78, // 78% open showroom+counter / 22% enclosed storeroom
    rooms: { front: 'showroom', core: 'counter_bay', rear: 'storeroom', upper: 'back_office' }
  },
  launderette: {
    id: 'launderette', label: 'Launderette', group: 'Commercial', color: '#39b8ad',
    cladding: 'tile', paint: 'chalk', trim: 'brine', roof: 'flat', floors: 1, storyHeight: 3.6,
    shopfront: true, signText: 'WASH', signTone: 'mint', signMount: 'box', canopy: 'rail',
    fohRatio: 0.78,
    rooms: { front: 'laundry_hall', core: 'laundry_hall', rear: 'boiler_room', upper: 'living_room' }
  },
  diner: {
    id: 'diner', label: 'Diner', group: 'Hospitality', color: '#e3564f',
    cladding: 'tile', paint: 'cream', trim: 'oxide', roof: 'flat', floors: 1, storyHeight: 3.6,
    shopfront: true, verandah: true, signText: 'DINER', signTone: 'gold', signMount: 'wing', canopy: 'scallop',
    fohRatio: 0.65, // 65% open dining+counter / 35% kitchen+cold store
    rooms: { front: 'dining_floor', core: 'dining_floor', rear: 'kitchen', side: 'cold_store', upper: 'bedroom' }
  },
  restaurant: {
    id: 'restaurant', label: 'Restaurant', group: 'Hospitality', color: '#c44b6d',
    cladding: 'brick', paint: 'clay', trim: 'wood', roof: 'gable', floors: 2, storyHeight: 3.6,
    shopfront: true, signText: 'CAFE', signTone: 'gold', signMount: 'drum', canopy: 'scallop',
    fohRatio: 0.65, // Open-plan Dining + Bar (no wall between!) + enclosed Kitchen + Cold Store
    rooms: { front: 'dining_floor', core: 'bar_floor', rear: 'kitchen', side: 'cold_store', upper: 'living_room' }
  },
  bookshop: {
    id: 'bookshop', label: 'Book Shop', group: 'Commercial', color: '#bf873d',
    cladding: 'brick', paint: 'clay', trim: 'wood', roof: 'gable', floors: 2, storyHeight: 3.5,
    shopfront: true, signText: 'BOOKS', signTone: 'mint', signMount: 'box', canopy: 'scallop', hasDormer: true,
    fohRatio: 0.78, // Huge open bookshop + open checkout counter + compact enclosed back storeroom
    rooms: { front: 'reading_room', core: 'counter_bay', rear: 'storeroom', upper: 'living_room' }
  },
  library: {
    id: 'library', label: 'Library', group: 'Civic', color: '#8f6f3b',
    cladding: 'stone', paint: 'chalk', trim: 'slate', roof: 'hip', floors: 2, storyHeight: 4.0,
    shopfront: false, signText: 'LIBRARY', signTone: 'blue', signMount: 'box',
    fohRatio: 0.78,
    rooms: { front: 'reading_room', core: 'reading_room', rear: 'back_office', side: 'storeroom', upper: 'reading_room' }
  },
  church: {
    id: 'church', label: 'Church / Chapel', group: 'Civic', color: '#7e6bc4',
    cladding: 'timber', paint: 'chalk', trim: 'wood', roof: 'steeple', floors: 1, storyHeight: 5.4,
    shopfront: false, isChurch: true, hasChimney: false,
    fohRatio: 0.85, // Open Nave + Open Chancel/Altar + compact enclosed side Vestry
    rooms: { front: 'nave', core: 'chancel', rear: 'chancel', side: 'vestry', upper: 'vestry' }
  },
  gas_station: {
    id: 'gas_station', label: 'Gas Station', group: 'Commercial', color: '#e68c2e',
    cladding: 'concrete', paint: 'cream', trim: 'oxide', roof: 'canopy', floors: 1, storyHeight: 3.7,
    shopfront: true, hasForecourt: true, signText: 'FUEL', signTone: 'rose', signMount: 'wing', canopy: 'rail',
    fohRatio: 0.72,
    rooms: { front: 'forecourt', core: 'counter_bay', rear: 'storeroom', side: 'vehicle_bay' }
  },
  house: {
    id: 'house', label: 'Residential House', group: 'Residential', color: '#cf7d4a',
    cladding: 'timber', paint: 'chalk', trim: 'brine', roof: 'hip', floors: 2, storyHeight: 3.3,
    shopfront: false, isResidential: true, hasPorch: true, hasDormer: true, hasChimney: true,
    fohRatio: 0.50, // Public Day Zone (Living+Entry) + Service (Kitchen) + Private Night Zone (Bedroom+Bathroom)
    rooms: { front: 'living_room', core: 'kitchen', rear: 'bedroom', side: 'bathroom', upper: 'bedroom' }
  },
  studio_apartment: {
    id: 'studio_apartment', label: 'Studio Apartment', group: 'Residential', color: '#d99552',
    cladding: 'brick', paint: 'cream', trim: 'brine', roof: 'flat', floors: 2, storyHeight: 3.3,
    shopfront: false, isResidential: true, hasBalcony: true, hasChimney: false,
    fohRatio: 0.82, // PZ / urban micro-studio: 82% open living+kitchenette+screened bed / 18% corner bathroom
    rooms: { front: 'studio_living', core: 'studio_living', rear: 'bathroom', upper: 'studio_living' }
  },
  terrace: {
    id: 'terrace', label: 'Terrace / Flats', group: 'Residential', color: '#b55f4a',
    cladding: 'brick', paint: 'clay', trim: 'slate', roof: 'gable', floors: 3, storyHeight: 3.3,
    shopfront: false, isResidential: true, hasPorch: true, hasBalcony: true, hasDormer: true, hasChimney: true,
    fohRatio: 0.50,
    rooms: { front: 'living_room', core: 'kitchen', rear: 'bedroom', side: 'bathroom', upper: 'bedroom' }
  },
  garden_shed: {
    id: 'garden_shed', label: 'Garden Shed', group: 'Residential', color: '#8f6743',
    cladding: 'timber', paint: 'wood', trim: 'ochre', roof: 'gable', floors: 1, storyHeight: 2.7,
    shopfront: false, isResidential: true, isOutbuilding: true, hasPorch: false,
    fohRatio: 1.0,
    rooms: { front: 'garden_shed_room', core: 'garden_shed_room', rear: 'garden_shed_room' }
  },
  home_garage: {
    id: 'home_garage', label: 'Home Garage', group: 'Residential', color: '#6b7e91',
    cladding: 'brick', paint: 'cream', trim: 'slate', roof: 'gable', floors: 1, storyHeight: 3.1,
    shopfront: false, isResidential: true, isOutbuilding: true, hasShutters: true, hasPorch: false,
    fohRatio: 1.0,
    rooms: { front: 'home_garage_room', core: 'home_garage_room', rear: 'home_garage_room' }
  },
  garage: {
    id: 'garage', label: "Mechanic's Garage", group: 'Industrial', color: '#4c7fb5',
    cladding: 'corrugated', paint: 'ocean', trim: 'oxide', roof: 'flat', floors: 1, storyHeight: 4.8,
    industrial: true, hasShutters: true, signText: 'MOTORS', signTone: 'blue', signMount: 'wing',
    fohRatio: 0.80,
    rooms: { front: 'vehicle_bay', core: 'machine_shop', rear: 'back_office', side: 'storeroom' }
  },
  workshop: {
    id: 'workshop', label: 'Craft Workshop', group: 'Industrial', color: '#5b8299',
    cladding: 'brick', paint: 'smoke', trim: 'oxide', roof: 'sawtooth', floors: 1, storyHeight: 4.6,
    industrial: true, hasShutters: true, signText: 'WORKS', signTone: 'gold', signMount: 'box',
    fohRatio: 0.78, // Linear workflow: raw material entry -> central machines (4ft clearance) -> tool walls -> rear office/crib
    rooms: { front: 'machine_shop', core: 'machine_shop', rear: 'storeroom', side: 'back_office' }
  },
  lumber_mill: {
    id: 'lumber_mill', label: 'Lumber Mill', group: 'Industrial', color: '#9e6835',
    cladding: 'timber', paint: 'wood', trim: 'oxide', roof: 'sawtooth', floors: 1, storyHeight: 5.4,
    industrial: true, hasShutters: true, hasSmokestack: true,
    fohRatio: 0.80,
    rooms: { front: 'saw_hall', core: 'saw_hall', rear: 'storeroom', side: 'boiler_room' }
  },
  grocer: {
    id: 'grocer', label: 'Corner Grocer', group: 'Commercial', color: '#4ca86c',
    cladding: 'tile', paint: 'cream', trim: 'oxide', roof: 'flat', floors: 1, storyHeight: 3.6,
    shopfront: true, signText: 'MART', signTone: 'mint', signMount: 'wing', canopy: 'scallop',
    fohRatio: 0.78,
    rooms: { front: 'retail_aisles', core: 'counter_bay', rear: 'storeroom', side: 'cold_store' }
  },
  pharmacy: {
    id: 'pharmacy', label: 'Pharmacy / Clinic', group: 'Civic', color: '#3fbf8c',
    cladding: 'concrete', paint: 'cream', trim: 'brine', roof: 'flat', floors: 2, storyHeight: 3.6,
    shopfront: true, signText: 'MED', signTone: 'mint', signMount: 'drum', canopy: 'rail',
    fohRatio: 0.72,
    rooms: { front: 'waiting_room', core: 'dispensary', rear: 'storeroom', side: 'back_office', upper: 'dispensary' }
  },
  arcade: {
    id: 'arcade', label: 'Arcade / Bar', group: 'Hospitality', color: '#e0428a',
    cladding: 'tile', paint: 'plum', trim: 'oxide', roof: 'flat', floors: 1, storyHeight: 3.7,
    shopfront: true, signText: 'ARCADE', signTone: 'rose', signMount: 'blade', canopy: 'step',
    fohRatio: 0.80,
    rooms: { front: 'arcade_floor', core: 'bar_floor', rear: 'back_office', side: 'storeroom' }
  },
  hotel: {
    id: 'hotel', label: 'Hotel / Motel', group: 'Hospitality', color: '#5882a6',
    cladding: 'concrete', paint: 'chalk', trim: 'brine', roof: 'flat', floors: 3, storyHeight: 3.4,
    shopfront: true, verandah: true, hasBalcony: true, signText: 'HOTEL', signTone: 'blue', signMount: 'blade', canopy: 'step',
    fohRatio: 0.55,
    rooms: { front: 'entry_hall', core: 'living_room', rear: 'kitchen', side: 'bedroom', upper: 'bedroom' }
  },
  warehouse: {
    id: 'warehouse', label: 'Warehouse / Cold', group: 'Industrial', color: '#617080',
    cladding: 'corrugated', paint: 'smoke', trim: 'slate', roof: 'sawtooth', floors: 1, storyHeight: 5.5,
    industrial: true, hasShutters: true,
    fohRatio: 0.80,
    rooms: { front: 'warehouse_bay', core: 'warehouse_bay', rear: 'cold_store', side: 'back_office' }
  },
  post_office: {
    id: 'post_office', label: 'Post / Print Office', group: 'Civic', color: '#79916b',
    cladding: 'brick', paint: 'cream', trim: 'oxide', roof: 'gable', floors: 2, storyHeight: 3.6,
    shopfront: true, signText: 'POST', signTone: 'gold', signMount: 'box', canopy: 'rail',
    fohRatio: 0.65,
    rooms: { front: 'entry_hall', core: 'counter_bay', rear: 'back_office', side: 'storeroom', upper: 'back_office' }
  },
  // Walkways & Structural Architectural Attachments (auto-pillars, balustrades, railings & access stairs!)
  porch: {
    id: 'porch', label: 'Covered Porch', group: 'Walkways & Structures', color: '#c99b66',
    cladding: 'timber', paint: 'chalk', trim: 'wood', roof: 'gable', floors: 1, storyHeight: 3.3,
    isStructure: 'porch', fohRatio: 1.0,
    rooms: { front: 'porch_deck', core: 'porch_deck', rear: 'porch_deck' }
  },
  overhang: {
    id: 'overhang', label: 'Overhang / Arcade', group: 'Walkways & Structures', color: '#7fa3bf',
    cladding: 'brick', paint: 'clay', trim: 'slate', roof: 'flat', floors: 2, storyHeight: 3.6,
    isStructure: 'overhang', hasBalcony: true, fohRatio: 1.0,
    rooms: { front: 'colonnade_bay', core: 'colonnade_bay', rear: 'colonnade_bay', upper: 'living_room' }
  },
  gangway: {
    id: 'gangway', label: 'Gangway / Catwalk', group: 'Walkways & Structures', color: '#e6b84c',
    cladding: 'corrugated', paint: 'slate', trim: 'gold', roof: 'flat', floors: 2, storyHeight: 3.6,
    isStructure: 'gangway', industrial: true, fohRatio: 1.0,
    rooms: { front: 'catwalk_deck', core: 'catwalk_deck', rear: 'catwalk_deck' }
  },
  // Non-Accessible Sealed Filler Buildings (lightweight urban massing infill between playable buildings!)
  filler_terrace: {
    id: 'filler_terrace', label: 'Filler · Brick Terrace', group: 'Sealed Filler Infill', color: '#7a5248',
    cladding: 'brick', paint: 'clay', trim: 'slate', roof: 'gable', floors: 2, storyHeight: 3.3,
    nonAccessible: true, isResidential: true, fohRatio: 1.0,
    rooms: { front: 'storeroom', core: 'storeroom', rear: 'storeroom' }
  },
  filler_shop: {
    id: 'filler_shop', label: 'Filler · Shuttered Shop', group: 'Sealed Filler Infill', color: '#5c6675',
    cladding: 'brick', paint: 'smoke', trim: 'brine', roof: 'flat', floors: 2, storyHeight: 3.5,
    nonAccessible: true, shopfront: true, fohRatio: 1.0,
    rooms: { front: 'storeroom', core: 'storeroom', rear: 'storeroom' }
  },
  filler_annex: {
    id: 'filler_annex', label: 'Filler · Lockup Annex', group: 'Sealed Filler Infill', color: '#635d52',
    cladding: 'concrete', paint: 'dust', trim: 'tar', roof: 'flat', floors: 1, storyHeight: 3.2,
    nonAccessible: true, industrial: true, fohRatio: 1.0,
    rooms: { front: 'storeroom', core: 'storeroom', rear: 'storeroom' }
  }
}

// Footprints & clearance metadata for all composite furniture assemblies + common GLB props
// [width, depth, height, canBeIsland, isLootSurface, isSoftNonBlocking]
export const FURNITURE_SPECS = {
  counter:         { w: 2.50, d: 0.90, h: 0.92, island: true,  loot: true  },
  tillstand:       { w: 1.65, d: 0.85, h: 0.92, island: true,  loot: true  },
  tapes:           { w: 2.00, d: 0.55, h: 1.92, island: false, loot: false },
  tape_gondola:    { w: 2.10, d: 0.90, h: 1.55, island: true,  loot: false },
  retail_gondola:  { w: 2.10, d: 0.92, h: 1.60, island: true,  loot: false },
  screens:         { w: 1.90, d: 0.78, h: 1.45, island: false, loot: false },
  washers:         { w: 1.90, d: 0.84, h: 1.24, island: false, loot: false },
  linen:           { w: 1.80, d: 0.84, h: 0.96, island: true,  loot: false },
  diner_booth:     { w: 1.95, d: 1.25, h: 1.05, island: false, loot: false },
  diner_counter:   { w: 2.20, d: 0.92, h: 1.02, island: true,  loot: true  },
  supper:          { w: 1.65, d: 1.15, h: 0.84, island: true,  loot: false },
  range:           { w: 2.20, d: 0.82, h: 0.96, island: false, loot: false },
  produce:         { w: 1.75, d: 0.88, h: 1.25, island: true,  loot: false },
  books:           { w: 2.05, d: 0.50, h: 2.05, island: false, loot: false },
  double_stacks:   { w: 2.20, d: 0.86, h: 1.95, island: true,  loot: false },
  reading_table:   { w: 2.20, d: 1.15, h: 0.82, island: true,  loot: true  },
  card_catalogue:  { w: 1.65, d: 0.62, h: 1.45, island: false, loot: true  },
  cabinets:        { w: 1.78, d: 0.92, h: 2.05, island: true,  loot: false },
  pharmacy:        { w: 1.96, d: 0.56, h: 2.10, island: false, loot: true  },
  ward:            { w: 2.20, d: 1.10, h: 1.05, island: true,  loot: false },
  car_lift:        { w: 2.15, d: 3.40, h: 2.65, island: true,  loot: false },
  motorstand:      { w: 1.90, d: 0.95, h: 1.20, island: true,  loot: true  },
  sawbench:        { w: 2.50, d: 1.20, h: 1.40, island: true,  loot: false },
  planks:          { w: 2.40, d: 0.96, h: 1.15, island: true,  loot: false },
  firewood:        { w: 2.10, d: 0.95, h: 1.35, island: false, loot: false },
  weldbay:         { w: 2.10, d: 1.05, h: 2.25, island: false, loot: false },
  mainsboard:      { w: 2.00, d: 0.65, h: 2.35, island: false, loot: false },
  oilrack:         { w: 1.65, d: 0.60, h: 1.82, island: false, loot: false },
  icebox:          { w: 2.25, d: 0.98, h: 1.25, island: false, loot: true  },
  drums:           { w: 2.10, d: 0.78, h: 1.02, island: true,  loot: false },
  stack:           { w: 1.95, d: 0.98, h: 1.30, island: true,  loot: false },
  trolley:         { w: 1.65, d: 0.90, h: 1.35, island: true,  loot: true  },
  files:           { w: 1.85, d: 0.65, h: 1.44, island: false, loot: true  },
  writing:         { w: 1.75, d: 1.20, h: 0.84, island: true,  loot: true  },
  concierge:       { w: 2.20, d: 0.88, h: 2.05, island: false, loot: true  },
  luggage:         { w: 1.70, d: 0.68, h: 0.95, island: false, loot: true  },
  post:            { w: 1.60, d: 0.56, h: 1.90, island: false, loot: false },
  bench:           { w: 2.10, d: 0.72, h: 0.95, island: true,  loot: false },
  couch:           { w: 2.08, d: 0.92, h: 0.92, island: true,  loot: false },
  armchair:        { w: 1.00, d: 0.88, h: 0.90, island: true,  loot: false },
  tea:             { w: 1.25, d: 0.68, h: 0.50, island: true,  loot: false },
  bed:             { w: 2.05, d: 1.15, h: 0.85, island: false, loot: false },
  bath_tub:        { w: 1.75, d: 0.82, h: 0.68, island: false, loot: false },
  vanity_sink:     { w: 1.05, d: 0.58, h: 1.55, island: false, loot: false },
  // Common real GLB props referenced directly in rooms
  'prop:shop-shelves':     { w: 1.48, d: 0.57, h: 1.82, island: false, loot: false },
  'prop:warehouse-rack':   { w: 2.44, d: 0.95, h: 2.19, island: true,  loot: false },
  'prop:shelves':          { w: 1.85, d: 0.64, h: 2.08, island: false, loot: false },
  'prop:chest-freezer':    { w: 1.49, d: 0.72, h: 0.89, island: false, loot: true  },
  'prop:vending-machine':  { w: 1.01, d: 0.82, h: 1.89, island: false, loot: false },
  'prop:cigarette-machine':{ w: 0.89, d: 0.56, h: 1.51, island: false, loot: false },
  'prop:cupboard':         { w: 1.29, d: 0.56, h: 1.48, island: false, loot: false },
  'prop:locker-bank':      { w: 1.55, d: 0.66, h: 1.92, island: false, loot: true  },
  'prop:locker':           { w: 0.77, d: 0.59, h: 1.93, island: false, loot: true  },
  'prop:workbench':        { w: 2.20, d: 0.87, h: 1.75, island: false, loot: true  },
  'prop:rolling-cabinet':  { w: 1.18, d: 0.68, h: 0.97, island: false, loot: true  },
  'prop:parts-rack':       { w: 1.26, d: 0.78, h: 1.55, island: false, loot: false },
  'prop:drill-press':      { w: 0.68, d: 0.85, h: 1.98, island: false, loot: false },
  'prop:lathe':            { w: 2.61, d: 0.92, h: 1.51, island: true,  loot: false },
  'prop:compressor':       { w: 1.52, d: 0.73, h: 1.25, island: false, loot: false },
  'prop:boiler':           { w: 2.28, d: 1.71, h: 2.97, island: false, loot: false },
  'prop:generator':        { w: 1.11, d: 0.81, h: 0.98, island: false, loot: false },
  'prop:medical-cart':     { w: 0.91, d: 0.57, h: 1.07, island: true,  loot: true  },
  'prop:laundry-rack':     { w: 1.46, d: 0.63, h: 1.43, island: false, loot: false },
  'prop:hand-truck':       { w: 0.59, d: 0.60, h: 1.27, island: true,  loot: false },
  'prop:pallet-jack':      { w: 0.68, d: 1.77, h: 1.29, island: true,  loot: false },
  'prop:crate':            { w: 1.10, d: 0.71, h: 0.76, island: true,  loot: false },
  'prop:motorbike':        { w: 0.83, d: 2.13, h: 1.30, island: true,  loot: false },
  'prop:television':       { w: 0.77, d: 0.64, h: 0.75, island: false, loot: false },
  'prop:altar':            { w: 3.08, d: 0.92, h: 1.01, island: false, loot: true  },
  'prop:pew':              { w: 2.60, d: 0.72, h: 1.06, island: true,  loot: false },
  'prop:lectern':          { w: 0.72, d: 0.61, h: 1.26, island: true,  loot: false },
  'prop:font':             { w: 0.96, d: 0.91, h: 1.02, island: false, loot: false },
  'prop:organ':            { w: 3.20, d: 1.05, h: 3.60, island: false, loot: false }
}

export const MARKER_TYPES = {
  player_spawn: { id: 'player_spawn', label: 'Player Spawn', color: '#38e89e', radius: 1.1 },
  militia_zone: { id: 'militia_zone', label: 'Militia Spawn', color: '#f5a638', radius: 3.5 },
  horror_zone:  { id: 'horror_zone',  label: 'Horror Lair',   color: '#ff3b6b', radius: 4.5 },
  extract:      { id: 'extract',      label: 'Extraction',    color: '#4dc9ff', radius: 3.0 },
  roadblock:    { id: 'roadblock',    label: 'Roadblock / Barricade', color: '#ff8a3d', radius: 3.2 }
}
