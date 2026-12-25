pub const CELL_SIZE: f32 = 3.0;

pub mod palette {
    pub const INK: [f32; 3] = [0.053, 0.058, 0.102];
    pub const TAR: [f32; 3] = [0.077, 0.077, 0.139];
    pub const IRON: [f32; 3] = [0.230, 0.244, 0.332];
    pub const SLATE: [f32; 3] = [0.160, 0.223, 0.285];
    pub const ZINC: [f32; 3] = [0.407, 0.450, 0.470];
    pub const SMOKE: [f32; 3] = [0.352, 0.357, 0.423];
    pub const CHALK: [f32; 3] = [0.645, 0.635, 0.574];
    pub const CREAM: [f32; 3] = [0.820, 0.750, 0.575];
    pub const CLAY: [f32; 3] = [0.495, 0.285, 0.249];
    pub const OXIDE: [f32; 3] = [0.510, 0.185, 0.180];
    pub const RUST: [f32; 3] = [0.385, 0.155, 0.115];
    pub const WOOD: [f32; 3] = [0.400, 0.260, 0.195];
    pub const OCHRE: [f32; 3] = [0.680, 0.450, 0.220];
    pub const BRINE: [f32; 3] = [0.175, 0.375, 0.355];
    pub const OCEAN: [f32; 3] = [0.285, 0.402, 0.472];
    pub const MOSS: [f32; 3] = [0.165, 0.280, 0.215];
    pub const LEAF: [f32; 3] = [0.240, 0.420, 0.280];
    pub const PLUM: [f32; 3] = [0.275, 0.205, 0.295];
    pub const GLASS: [f32; 3] = [0.110, 0.220, 0.285];
    pub const WATER: [f32; 3] = [0.075, 0.145, 0.195];
    pub const MINT: [f32; 3] = [0.190, 0.980, 0.620];
    pub const ROSE: [f32; 3] = [1.000, 0.160, 0.450];
    pub const GOLD: [f32; 3] = [1.000, 0.560, 0.150];
    pub const BLUE: [f32; 3] = [0.200, 0.720, 1.000];
    pub const DUST: [f32; 3] = [0.443, 0.380, 0.375];
    pub const DINER_RED: [f32; 3] = [0.690, 0.165, 0.205];
    pub const TEAL: [f32; 3] = [0.180, 0.520, 0.500];
}

pub fn tint(c: [f32; 3], m: f32) -> [f32; 3] {
    [(c[0] * m).min(1.0), (c[1] * m).min(1.0), (c[2] * m).min(1.0)]
}

pub fn paint_rgb(name: &str) -> [f32; 3] {
    match name {
        "chalk" => palette::CHALK,
        "cream" => palette::CREAM,
        "clay" => palette::CLAY,
        "oxide" => palette::OXIDE,
        "rust" => palette::RUST,
        "brine" => palette::BRINE,
        "ocean" => palette::OCEAN,
        "smoke" => palette::SMOKE,
        "slate" => palette::SLATE,
        "wood" => palette::WOOD,
        "ochre" => palette::OCHRE,
        "plum" => palette::PLUM,
        "moss" => palette::MOSS,
        "zinc" => palette::ZINC,
        "tar" => palette::TAR,
        "iron" => palette::IRON,
        "dust" => palette::DUST,
        "mint" => palette::MINT,
        "rose" => palette::ROSE,
        "gold" => palette::GOLD,
        "blue" => palette::BLUE,
        "teal" => palette::TEAL,
        "dinerRed" => palette::DINER_RED,
        _ => palette::CHALK,
    }
}

pub fn cladding_mat(name: &str) -> f32 {
    match name {
        "brick" => 58.0,
        "concrete" | "stone" => 55.0,
        "corrugated" => 56.0,
        "timber" => 57.0,
        "tile" => 54.0,
        _ => 58.0,
    }
}

pub fn parse_hex_color(hex: &str) -> [u8; 3] {
    let s = hex.trim_start_matches('#');
    if s.len() >= 6 {
        let r = u8::from_str_radix(&s[0..2], 16).unwrap_or(140);
        let g = u8::from_str_radix(&s[2..4], 16).unwrap_or(160);
        let b = u8::from_str_radix(&s[4..6], 16).unwrap_or(180);
        [r, g, b]
    } else {
        [140, 160, 180]
    }
}

#[derive(Debug, Clone, Copy)]
pub struct BuildingSpec {
    /// The solver uses id for room layouts, doors, stock and furniture.
    /// Landmark brushes keep that floor plan and have their own saved key.
    pub landmark: Option<&'static str>,
    pub id: &'static str,
    pub label: &'static str,
    pub group: &'static str,
    pub color: [u8; 3],
    pub cladding: &'static str,
    pub paint: &'static str,
    pub trim: &'static str,
    pub roof: &'static str,
    pub floors: u32,
    pub story_height: f32,
    pub shopfront: bool,
    pub industrial: bool,
    pub is_residential: bool,
    pub is_church: bool,
    pub has_forecourt: bool,
    pub has_shutters: bool,
    pub has_balcony: bool,
    pub has_smokestack: bool,
    pub verandah: bool,
    pub is_structure: Option<&'static str>, // "porch" | "overhang" | "gangway"
    pub non_accessible: bool,
    pub sign_tone: &'static str,
    pub room_front: &'static str,
    pub room_rear: &'static str,
}

const fn bspec(
    id: &'static str,
    label: &'static str,
    group: &'static str,
    color: [u8; 3],
    cladding: &'static str,
    paint: &'static str,
    trim: &'static str,
    roof: &'static str,
    floors: u32,
    story_height: f32,
) -> BuildingSpec {
    BuildingSpec {
        landmark: None,
        id,
        label,
        group,
        color,
        cladding,
        paint,
        trim,
        roof,
        floors,
        story_height,
        shopfront: false,
        industrial: false,
        is_residential: false,
        is_church: false,
        has_forecourt: false,
        has_shutters: false,
        has_balcony: false,
        has_smokestack: false,
        verandah: false,
        is_structure: None,
        non_accessible: false,
        sign_tone: "mint",
        room_front: "shopfront",
        room_rear: "storeroom",
    }
}

impl BuildingSpec {
    pub const fn key(&self) -> &'static str {
        match self.landmark {
            Some(key) => key,
            None => self.id,
        }
    }
}

const WORKSHOP: BuildingSpec = BuildingSpec { industrial: true, has_shutters: true, sign_tone: "gold", room_front: "machine_shop", ..bspec("workshop", "Craft Workshop", "Industrial", [91, 130, 153], "brick", "smoke", "oxide", "sawtooth", 1, 4.6) };
const WAREHOUSE: BuildingSpec = BuildingSpec { industrial: true, has_shutters: true, room_front: "warehouse_bay", ..bspec("warehouse", "Warehouse / Cold", "Industrial", [97, 112, 128], "corrugated", "smoke", "slate", "sawtooth", 1, 5.5) };
const PHARMACY: BuildingSpec = BuildingSpec { shopfront: true, sign_tone: "mint", room_front: "waiting_room", ..bspec("pharmacy", "Pharmacy / Clinic", "Civic", [63, 191, 140], "concrete", "cream", "brine", "flat", 2, 3.6) };
const CHURCH: BuildingSpec = BuildingSpec { is_church: true, sign_tone: "rose", room_front: "nave", room_rear: "vestry", ..bspec("church", "Parish Church", "Civic", [158, 122, 179], "stone", "chalk", "slate", "steeple", 1, 4.6) };
const HOUSE: BuildingSpec = BuildingSpec { is_residential: true, room_front: "living_room", room_rear: "kitchen", ..bspec("house", "Detached House", "Residential", [176, 128, 92], "brick", "clay", "wood", "gable", 2, 3.2) };
const LUMBER_MILL: BuildingSpec = BuildingSpec { industrial: true, has_shutters: true, has_smokestack: true, room_front: "saw_hall", ..bspec("lumber_mill", "Lumber Mill", "Industrial", [158, 104, 53], "timber", "wood", "oxide", "sawtooth", 1, 5.4) };
const GARAGE: BuildingSpec = BuildingSpec { industrial: true, has_shutters: true, sign_tone: "blue", room_front: "vehicle_bay", ..bspec("garage", "Mechanic's Garage", "Industrial", [75, 132, 176], "corrugated", "slate", "oxide", "sawtooth", 1, 4.8) };
const POST_OFFICE: BuildingSpec = BuildingSpec { shopfront: true, sign_tone: "gold", room_front: "entry_hall", ..bspec("post_office", "Post / Print Office", "Civic", [121, 145, 107], "brick", "cream", "oxide", "gable", 2, 3.6) };
const GAS_STATION: BuildingSpec = BuildingSpec { shopfront: true, has_forecourt: true, sign_tone: "rose", room_front: "forecourt", ..bspec("gas_station", "Gas Station", "Roadside", [224, 136, 56], "concrete", "cream", "oxide", "canopy", 1, 3.6) };

const fn landmark(
    plan: BuildingSpec,
    key: &'static str,
    name: &'static str,
    paint: &'static str,
    trim: &'static str,
    roof: &'static str,
    sign_tone: &'static str,
) -> BuildingSpec {
    BuildingSpec {
        landmark: Some(key),
        label: name,
        group: "Landmarks",
        paint,
        trim,
        roof,
        sign_tone,
        ..plan
    }
}

pub fn all_building_specs() -> &'static [BuildingSpec] {
    static SPECS: &[BuildingSpec] = &[
        BuildingSpec { sign_tone:"mint", room_front:"concourse", room_rear:"concourse", ..bspec("relay_hall","Telephone exchange","Civic",[58,162,181],"tile","brine","ocean","flat",1,3.9) },
        BuildingSpec { shopfront: true, sign_tone: "rose", room_front: "showroom", ..bspec("video_store", "Video Store", "Commercial", [217, 75, 134], "brick", "clay", "brine", "flat", 1, 3.6) },
        BuildingSpec { shopfront: true, sign_tone: "mint", room_front: "laundry_hall", ..bspec("launderette", "Launderette", "Commercial", [61, 184, 168], "tile", "chalk", "brine", "flat", 1, 3.6) },
        BuildingSpec { shopfront: true, sign_tone: "gold", room_front: "dining_floor", room_rear: "kitchen", ..bspec("diner", "Roadside Diner", "Hospitality", [217, 108, 59], "tile", "cream", "oxide", "flat", 1, 3.5) },
        BuildingSpec { shopfront: true, sign_tone: "rose", room_front: "dining_floor", room_rear: "kitchen", ..bspec("restaurant", "Restaurant / Pub", "Hospitality", [191, 90, 62], "brick", "clay", "wood", "gable", 2, 3.6) },
        BuildingSpec { shopfront: true, sign_tone: "mint", room_front: "reading_room", ..bspec("bookshop", "Book Shop", "Commercial", [145, 102, 74], "brick", "clay", "wood", "gable", 2, 3.5) },
        BuildingSpec { shopfront: true, sign_tone: "blue", room_front: "reading_room", ..bspec("library", "Public Library", "Civic", [95, 132, 168], "stone", "chalk", "slate", "hip", 2, 3.9) },
        CHURCH,
        GAS_STATION,
        HOUSE,
        BuildingSpec { is_residential: true, has_balcony: true, room_front: "living_room", room_rear: "bedroom", ..bspec("terrace", "Terrace / Flats", "Residential", [163, 107, 89], "brick", "clay", "slate", "gable", 3, 3.2) },
        BuildingSpec { is_residential: true, has_balcony: true, room_front: "living_room", room_rear: "kitchen", ..bspec("studio_apartment", "Studio Apartment", "Residential", [138, 146, 179], "concrete", "smoke", "brine", "flat", 2, 3.3) },
        BuildingSpec { is_residential: true, room_front: "storeroom", ..bspec("garden_shed", "Garden Shed", "Residential", [143, 108, 72], "timber", "wood", "ochre", "gable", 1, 2.7) },
        BuildingSpec { is_residential: true, has_shutters: true, room_front: "vehicle_bay", ..bspec("home_garage", "Home Garage", "Residential", [122, 134, 145], "brick", "smoke", "slate", "flat", 1, 3.0) },
        GARAGE,
        WORKSHOP,
        LUMBER_MILL,
        BuildingSpec { shopfront: true, sign_tone: "mint", room_front: "retail_aisles", ..bspec("grocer", "Corner Grocer", "Commercial", [76, 168, 108], "tile", "cream", "oxide", "flat", 1, 3.6) },
        PHARMACY,
        BuildingSpec { shopfront: true, sign_tone: "rose", room_front: "arcade_floor", ..bspec("arcade", "Arcade / Bar", "Hospitality", [224, 66, 138], "tile", "plum", "oxide", "flat", 1, 3.7) },
        BuildingSpec { shopfront: true, verandah: true, has_balcony: true, sign_tone: "blue", room_front: "entry_hall", ..bspec("hotel", "Hotel / Motel", "Hospitality", [88, 130, 166], "concrete", "chalk", "brine", "flat", 3, 3.4) },
        WAREHOUSE,
        POST_OFFICE,
        // Structures
        BuildingSpec { is_structure: Some("porch"), ..bspec("porch", "Covered Porch", "Structures", [201, 155, 102], "timber", "chalk", "wood", "gable", 1, 3.3) },
        BuildingSpec { is_structure: Some("overhang"), has_balcony: true, ..bspec("overhang", "Overhang / Arcade", "Structures", [127, 163, 191], "brick", "clay", "slate", "flat", 2, 3.6) },
        BuildingSpec { is_structure: Some("gangway"), industrial: true, ..bspec("gangway", "Gangway / Catwalk", "Structures", [230, 184, 76], "corrugated", "slate", "gold", "flat", 2, 3.6) },
        // Non-Accessible Sealed Filler Buildings
        BuildingSpec { non_accessible: true, is_residential: true, ..bspec("filler_terrace", "Filler · Brick Terrace", "Sealed Filler Infill", [122, 82, 72], "brick", "clay", "slate", "gable", 2, 3.3) },
        BuildingSpec { non_accessible: true, shopfront: true, ..bspec("filler_shop", "Filler · Shuttered Shop", "Sealed Filler Infill", [92, 102, 117], "brick", "smoke", "brine", "flat", 2, 3.5) },
        BuildingSpec { non_accessible: true, industrial: true, ..bspec("filler_annex", "Filler · Lockup Annex", "Sealed Filler Infill", [99, 93, 82], "concrete", "dust", "tar", "flat", 1, 3.2) },
        // Original Kestrel and Silt Marsh sights, on editable floor plans.
        BuildingSpec { cladding:"concrete", floors:1, ..landmark(POST_OFFICE,"relay_09","Relay 09","smoke","brine","flat","rose") },
        landmark(WORKSHOP,"spindle_works","Spindle Works","clay","slate","flat","gold"),
        landmark(WAREHOUSE,"bonded_stores","Bonded Stores","brine","slate","flat","gold"),
        BuildingSpec { cladding:"corrugated", floors:1, ..landmark(PHARMACY,"cold_bunker","Cold Bunker","slate","iron","flat","mint") },
        BuildingSpec { cladding:"timber", ..landmark(WAREHOUSE,"tithe_barn","Tithe Barn","oxide","wood","gable","gold") },
        landmark(WORKSHOP,"pump_house","Pump House","brine","ocean","flat","mint"),
        BuildingSpec { id:"weighbridge", floors:1, has_forecourt:true,
            ..landmark(POST_OFFICE,"weighbridge","Weighbridge","clay","oxide","flat","gold") },
        BuildingSpec { cladding:"concrete", story_height:3.68, ..landmark(CHURCH,"tide_chapel","Tide Chapel","iron","slate","flat","mint") },
        BuildingSpec { cladding:"concrete", ..landmark(WAREHOUSE,"drain_works","Drain Works","zinc","brine","flat","blue") },
        landmark(WORKSHOP,"red_sluice","Red Sluice","smoke","oxide","flat","rose"),
        BuildingSpec { cladding:"concrete", ..landmark(HOUSE,"pine_lodge","Pine Lodge","slate","iron","flat","gold") },
        landmark(LUMBER_MILL,"saw_mill","Saw Mill","wood","oxide","sawtooth","gold"),
        landmark(GARAGE,"ferry_shed","Ferry Shed","ocean","cream","gable","rose"),
    ];
    SPECS
}

pub fn building_spec(id: &str) -> &'static BuildingSpec {
    all_building_specs()
        .iter()
        .find(|s| s.key() == id)
        .unwrap_or(&all_building_specs()[0])
}

#[derive(Debug, Clone, Copy)]
pub struct GroundSpec {
    pub id: &'static str,
    pub label: &'static str,
    pub color: [u8; 3],
    pub rgb: [f32; 3],
    pub width: f32,
    pub road: bool,
    pub markings: bool,
    pub water: bool,
    pub lot_kind: Option<&'static str>,
}

pub fn all_ground_specs() -> &'static [GroundSpec] {
    static SPECS: &[GroundSpec] = &[
        GroundSpec { id: "road_tarmac", label: "Tarmac Road", color: [38, 43, 56], rgb: [0.14, 0.16, 0.21], width: crate::streets::STREET, road: true, markings: true, water: false, lot_kind: None },
        GroundSpec { id: "alley_lane", label: "Alley / Service", color: [50, 54, 65], rgb: [0.19, 0.21, 0.25], width: crate::streets::LANE, road: true, markings: false, water: false, lot_kind: None },
        GroundSpec { id: "pavement", label: "Pavement / Walk", color: [88, 92, 102], rgb: [0.35, 0.37, 0.41], width: crate::streets::WALK, road: false, markings: false, water: false, lot_kind: None },
        GroundSpec { id: "cobble", label: "Cobble Square", color: [99, 93, 88], rgb: [0.39, 0.36, 0.34], width: 6.0, road: false, markings: false, water: false, lot_kind: Some("plaza") },
        GroundSpec { id: "common_plaza", label: "Common Plaza", color: [108, 102, 93], rgb: [0.42, 0.39, 0.35], width: 8.0, road: false, markings: false, water: false, lot_kind: Some("plaza") },
        GroundSpec { id: "carpark", label: "Car Park / Lot", color: [46, 52, 66], rgb: [0.18, 0.20, 0.26], width: 10.0, road: false, markings: false, water: false, lot_kind: Some("carpark") },
        GroundSpec { id: "concrete_yard", label: "Concrete Yard", color: [78, 84, 94], rgb: [0.30, 0.32, 0.36], width: 8.0, road: false, markings: false, water: false, lot_kind: Some("yard") },
        GroundSpec { id: "dock_apron", label: "Dock / Quay Apron", color: [72, 168, 178], rgb: [0.34, 0.38, 0.42], width: 9.0, road: false, markings: false, water: false, lot_kind: Some("yard") },
        GroundSpec { id: "gravel_dirt", label: "Gravel / Dirt", color: [90, 74, 60], rgb: [0.35, 0.29, 0.23], width: 5.0, road: false, markings: false, water: false, lot_kind: None },
        GroundSpec { id: "grass_garden", label: "Garden / Grass", color: [46, 77, 55], rgb: [0.18, 0.30, 0.22], width: 6.0, road: false, markings: false, water: false, lot_kind: Some("garden") },
        GroundSpec { id: "water_canal", label: "Canal / Water", color: [25, 55, 72], rgb: [0.09, 0.20, 0.27], width: 9.0, road: false, markings: false, water: true, lot_kind: None },
    ];
    SPECS
}

pub fn ground_spec(id: &str) -> &'static GroundSpec {
    all_ground_specs()
        .iter()
        .find(|s| s.id == id)
        .unwrap_or(&all_ground_specs()[0])
}

#[derive(Debug, Clone, Copy)]
pub struct WallSpec {
    pub id: &'static str,
    pub label: &'static str,
    pub category: &'static str,
    pub height: f32,
    pub thickness: f32,
    pub mat_id: f32,
    pub color: [f32; 3],
    pub cap: [f32; 3],
    pub swatch: [u8; 3],
    pub posts: bool,
    pub is_gate: bool,
}

pub fn all_wall_specs() -> &'static [WallSpec] {
    static SPECS: &[WallSpec] = &[
        WallSpec { id: "brick_wall", label: "Kiln Brick Wall", category: "Masonry", height: 2.3, thickness: 0.32, mat_id: 58.0, color: palette::CLAY, cap: palette::SLATE, swatch: [156, 84, 66], posts: true, is_gate: false },
        WallSpec { id: "broken_wall", label: "Broken Brick Wall", category: "Masonry", height: 2.1, thickness: 0.32, mat_id: 58.0, color: palette::CLAY, cap: palette::SMOKE, swatch: [122, 69, 56], posts: false, is_gate: false },
        WallSpec { id: "brick_pier_railings", label: "Brick Piers + Railings", category: "Masonry", height: 1.45, thickness: 0.30, mat_id: 58.0, color: palette::CLAY, cap: palette::CHALK, swatch: [156, 92, 82], posts: true, is_gate: false },
        WallSpec { id: "retaining_wall", label: "Brick Retaining Wall", category: "Masonry", height: 1.45, thickness: 0.38, mat_id: 58.0, color: palette::CLAY, cap: palette::SMOKE, swatch: [139, 81, 66], posts: true, is_gate: false },
        WallSpec { id: "short_wall", label: "Low Dwarf Wall", category: "Masonry", height: 0.95, thickness: 0.32, mat_id: 58.0, color: palette::CLAY, cap: palette::CHALK, swatch: [184, 118, 96], posts: true, is_gate: false },
        WallSpec { id: "stone_wall", label: "Field Stone Wall", category: "Masonry", height: 1.5, thickness: 0.44, mat_id: 55.0, color: palette::ZINC, cap: palette::SMOKE, swatch: [125, 128, 126], posts: false, is_gate: false },
        WallSpec { id: "concrete_wall", label: "Concrete Slab Wall", category: "Masonry", height: 2.5, thickness: 0.34, mat_id: 55.0, color: palette::SMOKE, cap: palette::IRON, swatch: [123, 130, 142], posts: true, is_gate: false },
        WallSpec { id: "precast_wall", label: "Diamond Precast", category: "Masonry", height: 2.6, thickness: 0.30, mat_id: 55.0, color: palette::CHALK, cap: palette::SLATE, swatch: [167, 165, 154], posts: true, is_gate: false },
        WallSpec { id: "privet_hedge", label: "Clipped Privet Hedge", category: "Hedges", height: 1.15, thickness: 0.62, mat_id: 13.0, color: palette::MOSS, cap: palette::LEAF, swatch: [46, 92, 58], posts: false, is_gate: false },
        WallSpec { id: "tall_hedgerow", label: "Mature Tree Hedgerow", category: "Hedges", height: 2.55, thickness: 1.12, mat_id: 13.0, color: palette::MOSS, cap: palette::LEAF, swatch: [36, 74, 46], posts: false, is_gate: false },
        WallSpec { id: "timber_fence", label: "Timber Board Fence", category: "Fencing", height: 2.0, thickness: 0.16, mat_id: 57.0, color: palette::WOOD, cap: palette::OCHRE, swatch: [122, 82, 60], posts: true, is_gate: false },
        WallSpec { id: "palisade_fence", label: "Steel Palisade Fence", category: "Fencing", height: 2.4, thickness: 0.14, mat_id: 3.0, color: palette::SLATE, cap: palette::IRON, swatch: [74, 92, 107], posts: true, is_gate: false },
        WallSpec { id: "corrugated_fence", label: "Corrugated Tin Fence", category: "Fencing", height: 2.4, thickness: 0.16, mat_id: 56.0, color: palette::BRINE, cap: palette::TAR, swatch: [58, 114, 109], posts: true, is_gate: false },
        WallSpec { id: "mesh_fence", label: "Weldmesh Chain-Link", category: "Fencing", height: 2.4, thickness: 0.10, mat_id: 3.0, color: palette::ZINC, cap: palette::IRON, swatch: [101, 128, 143], posts: true, is_gate: false },
        WallSpec { id: "yard_fence", label: "Low Yard Fence", category: "Fencing", height: 1.04, thickness: 0.10, mat_id: 3.0, color: palette::ZINC, cap: palette::OCHRE, swatch: [173, 137, 73], posts: true, is_gate: false },
        WallSpec { id: "knee_rail", label: "Car Park Knee Rail", category: "Roadside", height: 0.68, thickness: 0.14, mat_id: 3.0, color: palette::TAR, cap: palette::GOLD, swatch: [61, 69, 84], posts: true, is_gate: false },
        WallSpec { id: "steel_railing", label: "Steel Safety Railing", category: "Railings", height: 1.08, thickness: 0.08, mat_id: 3.0, color: palette::SLATE, cap: palette::GOLD, swatch: [214, 164, 56], posts: true, is_gate: false },
        WallSpec { id: "timber_balustrade", label: "Porch Balustrade", category: "Railings", height: 1.00, thickness: 0.10, mat_id: 57.0, color: palette::CHALK, cap: palette::WOOD, swatch: [207, 197, 180], posts: true, is_gate: false },
        WallSpec { id: "guard_rail", label: "Steel Guard Rail", category: "Roadside", height: 0.9, thickness: 0.14, mat_id: 3.0, color: palette::ZINC, cap: palette::GOLD, swatch: [196, 141, 63], posts: true, is_gate: false },
        WallSpec { id: "brick_arch_entry", label: "Courtyard Coach Arch", category: "Gates", height: 2.85, thickness: 0.44, mat_id: 58.0, color: palette::CLAY, cap: palette::CHALK, swatch: [181, 99, 77], posts: true, is_gate: true },
        WallSpec { id: "iron_gate", label: "Wrought Iron Gate", category: "Gates", height: 1.8, thickness: 0.12, mat_id: 3.0, color: palette::TAR, cap: palette::SMOKE, swatch: [76, 86, 102], posts: true, is_gate: true },
        WallSpec { id: "garden_gate", label: "Timber Garden Gate", category: "Gates", height: 1.9, thickness: 0.14, mat_id: 57.0, color: palette::WOOD, cap: palette::OCHRE, swatch: [163, 107, 71], posts: true, is_gate: true },
        WallSpec { id: "checkpoint", label: "Powered Checkpoint", category: "Gates", height: 3.0, thickness: 0.32, mat_id: 3.0, color: palette::SLATE, cap: palette::GOLD, swatch: [245, 164, 54], posts: true, is_gate: true },
        WallSpec { id: "yard_gate", label: "Rolling Yard Gate", category: "Gates", height: 2.4, thickness: 0.20, mat_id: 3.0, color: palette::OXIDE, cap: palette::GOLD, swatch: [201, 76, 66], posts: true, is_gate: true },
    ];
    SPECS
}

pub fn wall_spec(id: &str) -> &'static WallSpec {
    all_wall_specs()
        .iter()
        .find(|s| s.id == id)
        .unwrap_or(&all_wall_specs()[0])
}

pub fn marker_color(kind: &str) -> [u8; 3] {
    match kind {
        "player_spawn" => [56, 232, 158],
        "militia_zone" => [245, 166, 56],
        "horror_zone" => [255, 59, 107],
        "extract" => [77, 201, 255],
        "roadblock" => [255, 138, 61],
        _ => [200, 210, 225],
    }
}

pub fn room_color(room: &str) -> [u8; 3] {
    match room {
        "shopfront" | "showroom" | "retail_aisles" => [84, 208, 255],
        "kitchen" | "dining_floor" => [240, 140, 76],
        "storeroom" | "warehouse_bay" | "cold_store" => [140, 152, 175],
        "living_room" | "bedroom" => [186, 146, 110],
        "vehicle_bay" | "machine_shop" | "saw_hall" => [110, 155, 190],
        "nave" | "vestry" => [180, 130, 220],
        "forecourt" => [240, 175, 85],
        _ => [115, 195, 165],
    }
}

pub fn stair_material(industrial: bool) -> u8 {
    if industrial { 3 } else { 57 }
}

pub fn room_floor_color(room: &str) -> ([f32; 3], f32) {
    match room {
        "concourse" => ([0.077,0.159,0.129], 81.0),
        "dining_floor" | "laundry_hall" | "dispensary" | "waiting_room" => (palette::CREAM, 11.0),
        "living_room" | "bedroom" | "reading_room" | "nave" => (palette::WOOD, 71.0),
        // Give the two floor finishes their own IDs. A wall or a figure
        // can use the same base colour without picking up a floor pattern.
        "machine_shop" => (palette::SLATE, 85.0),
        "arcade_floor" => (palette::PLUM, 86.0),
        "vehicle_bay" | "saw_hall" | "warehouse_bay" => (palette::SLATE, 55.0),
        "entry_hall" => (palette::PLUM, 13.0),
        _ => (palette::SMOKE, 11.0),
    }
}
