use crate::catalogue::CELL_SIZE;
use crate::model::{
    key_of, BuildingTransform, CellData, DistrictZoneMeta, Pt2, Scene, Stroke,
    WallStroke,
};
use crate::osm_importer::OsmMapData;
use crate::ref_trace::RefImageData;
use crate::road_solver::{point_in_poly, pt_seg_dist};
use std::collections::{HashSet, VecDeque};

// =========================================================================
// PLOT TYPES, LAYOUT STYLES & PER-PLOT OVERRIDES
// =========================================================================

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlotType {
    Auto,
    Commercial,
    ResidentialTerrace,
    ResidentialSemi,
    ResidentialSuburban,
    GatedCommunity,
    Apartments,
    Industrial,
    WaterfrontDock,
    CivicReligious,
    ForecourtTransit,
    CarPark,
    CommonPark,
}

impl PlotType {
    pub const ALL: &'static [PlotType] = &[
        PlotType::Auto,
        PlotType::Commercial,
        PlotType::ResidentialTerrace,
        PlotType::ResidentialSemi,
        PlotType::ResidentialSuburban,
        PlotType::GatedCommunity,
        PlotType::Apartments,
        PlotType::Industrial,
        PlotType::WaterfrontDock,
        PlotType::CivicReligious,
        PlotType::ForecourtTransit,
        PlotType::CarPark,
        PlotType::CommonPark,
    ];

    pub fn label(self) -> &'static str {
        match self {
            PlotType::Auto => "Auto (Guide)",
            PlotType::Commercial => "Commercial / High St",
            PlotType::ResidentialTerrace => "Terraced Rows",
            PlotType::ResidentialSemi => "Semi-Detached Pairs",
            PlotType::ResidentialSuburban => "Detached Houses",
            PlotType::GatedCommunity => "Gated Community",
            PlotType::Apartments => "Apartments / Estate",
            PlotType::Industrial => "Industrial / Works",
            PlotType::WaterfrontDock => "Waterfront / Docks",
            PlotType::CivicReligious => "Civic / Religious",
            PlotType::ForecourtTransit => "Forecourt / Transit",
            PlotType::CarPark => "Car Park / Yard",
            PlotType::CommonPark => "Common / Park",
        }
    }

    pub fn short_tag(self) -> &'static str {
        match self {
            PlotType::Auto => "AUTO",
            PlotType::Commercial => "COMM",
            PlotType::ResidentialTerrace => "TERRACE",
            PlotType::ResidentialSemi => "SEMI",
            PlotType::ResidentialSuburban => "DETACHED",
            PlotType::GatedCommunity => "GATED",
            PlotType::Apartments => "APTS",
            PlotType::Industrial => "INDUS",
            PlotType::WaterfrontDock => "DOCKS",
            PlotType::CivicReligious => "CIVIC",
            PlotType::ForecourtTransit => "TRANSIT",
            PlotType::CarPark => "CARPARK",
            PlotType::CommonPark => "COMMON",
        }
    }

    pub fn color_rgb(self) -> [u8; 3] {
        match self {
            PlotType::Auto => [150, 215, 255],
            PlotType::Commercial => [255, 178, 64],
            PlotType::ResidentialTerrace => [236, 126, 92],
            PlotType::ResidentialSemi => [240, 152, 96],
            PlotType::ResidentialSuburban => [224, 162, 104],
            PlotType::GatedCommunity => [216, 174, 112],
            PlotType::Apartments => [198, 132, 232],
            PlotType::Industrial => [124, 172, 212],
            PlotType::WaterfrontDock => [70, 216, 210],
            PlotType::CivicReligious => [178, 148, 255],
            PlotType::ForecourtTransit => [242, 114, 158],
            PlotType::CarPark => [56, 232, 168],
            PlotType::CommonPark => [82, 226, 136],
        }
    }

    pub fn default_size_range_scale(self) -> (f32, f32) {
        // 1.0x == 12m wide (4 cells of 3m). Calibrated to 1:1 real UK + Dead Current FPS scale!
        match self {
            PlotType::Commercial | PlotType::Auto => (1.00, 1.50),       // 12m .. 18m shops (~5-6 per 100m)
            PlotType::ResidentialTerrace => (0.50, 0.75),                // 6m .. 9m flush terraced rows
            PlotType::ResidentialSemi => (0.50, 0.75),                   // 6m .. 9m per half (12m..18m flush pair)
            PlotType::ResidentialSuburban => (1.00, 1.25),               // 12m .. 15m detached + spacious side yards
            PlotType::GatedCommunity => (0.50, 1.00),                    // 6m .. 12m mixed estate homes inside walled compound
            PlotType::Apartments => (1.25, 1.75),                        // 15m .. 21m apartment blocks (~4 per 100m)
            PlotType::Industrial => (1.25, 2.25),                        // 15m .. 27m warehouses (~3-4 per 100m)
            PlotType::WaterfrontDock => (1.00, 1.75),                    // 12m .. 21m dock warehouses/pubs
            PlotType::CivicReligious => (1.50, 2.00),                    // 18m .. 24m church/civic landmarks
            PlotType::ForecourtTransit => (1.00, 1.50),                  // 12m .. 18m gas station / workshop
            PlotType::CarPark | PlotType::CommonPark => (0.50, 0.75),    // 6m .. 9m kiosk / pavilion
        }
    }

    pub fn default_layout(self) -> PlotLayout {
        match self {
            PlotType::Auto => PlotLayout::Auto,
            PlotType::Commercial => PlotLayout::RoadAdjacent,
            PlotType::ResidentialTerrace => PlotLayout::PerimeterBlock,
            PlotType::ResidentialSemi => PlotLayout::SetBack,
            PlotType::ResidentialSuburban => PlotLayout::SetBack,
            PlotType::GatedCommunity => PlotLayout::CourtyardCluster,
            PlotType::Apartments => PlotLayout::CourtyardCluster,
            PlotType::Industrial => PlotLayout::DeepInterior,
            PlotType::WaterfrontDock => PlotLayout::SetBack,
            PlotType::CivicReligious => PlotLayout::CentralLandmark,
            PlotType::ForecourtTransit => PlotLayout::SetBack,
            PlotType::CarPark => PlotLayout::Scattered,
            PlotType::CommonPark => PlotLayout::Scattered,
        }
    }

    pub fn to_id(self) -> &'static str {
        match self {
            PlotType::Auto => "auto",
            PlotType::Commercial => "commercial",
            PlotType::ResidentialTerrace => "res_terrace",
            PlotType::ResidentialSemi => "res_semi",
            PlotType::ResidentialSuburban => "res_suburban",
            PlotType::GatedCommunity => "gated_community",
            PlotType::Apartments => "apartments",
            PlotType::Industrial => "industrial",
            PlotType::WaterfrontDock => "waterfront_dock",
            PlotType::CivicReligious => "civic",
            PlotType::ForecourtTransit => "forecourt",
            PlotType::CarPark => "carpark",
            PlotType::CommonPark => "common_park",
        }
    }

    pub fn from_id(s: &str) -> Self {
        match s {
            "commercial" => PlotType::Commercial,
            "res_terrace" => PlotType::ResidentialTerrace,
            "res_semi" => PlotType::ResidentialSemi,
            "res_suburban" => PlotType::ResidentialSuburban,
            "gated_community" => PlotType::GatedCommunity,
            "apartments" => PlotType::Apartments,
            "industrial" => PlotType::Industrial,
            "waterfront_dock" => PlotType::WaterfrontDock,
            "civic" => PlotType::CivicReligious,
            "forecourt" => PlotType::ForecourtTransit,
            "carpark" => PlotType::CarPark,
            "common_park" => PlotType::CommonPark,
            _ => PlotType::Commercial,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlotLayout {
    Auto,
    MatchOsm,
    RoadAdjacent,
    PerimeterBlock,
    SetBack,
    DeepInterior,
    CentralLandmark,
    CourtyardCluster,
    Scattered,
}

impl PlotLayout {
    pub fn to_id(self) -> &'static str {
        match self {
            PlotLayout::Auto => "auto",
            PlotLayout::MatchOsm => "match_osm",
            PlotLayout::RoadAdjacent => "road_adjacent",
            PlotLayout::PerimeterBlock => "perimeter",
            PlotLayout::SetBack => "set_back",
            PlotLayout::DeepInterior => "deep_interior",
            PlotLayout::CentralLandmark => "central",
            PlotLayout::CourtyardCluster => "courtyard",
            PlotLayout::Scattered => "scattered",
        }
    }

    pub fn from_id(s: &str) -> Self {
        match s {
            "match_osm" => PlotLayout::MatchOsm,
            "road_adjacent" => PlotLayout::RoadAdjacent,
            "perimeter" => PlotLayout::PerimeterBlock,
            "set_back" => PlotLayout::SetBack,
            "deep_interior" => PlotLayout::DeepInterior,
            "central" => PlotLayout::CentralLandmark,
            "courtyard" => PlotLayout::CourtyardCluster,
            "scattered" => PlotLayout::Scattered,
            _ => PlotLayout::Auto,
        }
    }

    pub const ALL: &'static [PlotLayout] = &[
        PlotLayout::Auto,
        PlotLayout::MatchOsm,
        PlotLayout::RoadAdjacent,
        PlotLayout::PerimeterBlock,
        PlotLayout::SetBack,
        PlotLayout::DeepInterior,
        PlotLayout::CentralLandmark,
        PlotLayout::CourtyardCluster,
        PlotLayout::Scattered,
    ];

    pub fn label(self) -> &'static str {
        match self {
            PlotLayout::Auto => "Auto (Guide Snap/Back)",
            PlotLayout::MatchOsm => "Match OSM Footprints",
            PlotLayout::RoadAdjacent => "Road-Adjacent (Snap)",
            PlotLayout::PerimeterBlock => "Perimeter Block",
            PlotLayout::SetBack => "Set-Back (Front Yard)",
            PlotLayout::DeepInterior => "Deep Interior / Yard",
            PlotLayout::CentralLandmark => "Central Landmark",
            PlotLayout::CourtyardCluster => "Courtyard Cluster",
            PlotLayout::Scattered => "Scattered / Organic",
        }
    }

    pub fn short_tag(self) -> &'static str {
        match self {
            PlotLayout::Auto => "GUIDE",
            PlotLayout::MatchOsm => "OSM-FIT",
            PlotLayout::RoadAdjacent => "ROAD-SNAP",
            PlotLayout::PerimeterBlock => "PERIM",
            PlotLayout::SetBack => "SET-BACK",
            PlotLayout::DeepInterior => "INTERIOR",
            PlotLayout::CentralLandmark => "LANDMARK",
            PlotLayout::CourtyardCluster => "QUAD",
            PlotLayout::Scattered => "SCATTER",
        }
    }
}

/// Per-plot spatial override (anchored by plot centroid so edits persist smoothly across repacks!)
#[derive(Debug, Clone)]
pub struct PlotOverride {
    pub anchor_cx: f32,
    pub anchor_cz: f32,
    pub plot_type: PlotType,
    pub layout: PlotLayout,
    /// Optional per-plot building scale override (`None` = inherit global `building_scale`)
    pub building_scale: Option<f32>,
    /// Optional target building count (`None` = Auto density; `Some(n)` capped by what fits at scale!)
    pub target_count: Option<usize>,
    /// Optional explicit road setback distance in metres (`None` = layout default / guide-driven)
    pub setback_m: Option<f32>,
}

impl PlotOverride {
    pub fn new_at(cx: f32, cz: f32) -> Self {
        Self {
            anchor_cx: cx,
            anchor_cz: cz,
            plot_type: PlotType::Auto,
            layout: PlotLayout::Auto,
            building_scale: None,
            target_count: None,
            setback_m: None,
        }
    }
}

#[derive(Debug, Clone)]
pub struct VectorizeOptions {
    /// Source reference image center in world metres (slides beneath the fixed level boundary!)
    pub cx: f32,
    pub cz: f32,
    /// True 1:1 real-world width & height of the full source reference image in metres
    pub width_m: f32,
    pub height_m: f32,
    /// Source reference rotation in degrees
    pub rot_deg: f32,
    /// Fixed playable map level boundary width & height in metres (centered at world 0, 0!)
    pub level_w: f32,
    pub level_h: f32,
    /// Road spline simplification tolerance in metres (higher = smoother, fewer spline nodes)
    pub leeway_m: f32,
    /// Road spline width multiplier (0.6..=1.6, default 1.0)
    pub road_width_scale: f32,
    /// Global default Building Scale (0.45..=2.2, default 1.0): directly controls building size & how many fit per plot!
    pub building_scale: f32,
    /// Global default Plot Fill density (0.2..=1.0, default 0.74)
    pub plot_fill: f32,
    /// Guide map influence (0.0..=1.0, default 0.72): controls how closely buildings/yards follow the map underlay
    pub guide_influence: f32,
    /// Sidewalk + setback inset between road edge and plot boundary (metres)
    pub sidewalk_m: f32,
    pub extract_roads: bool,
    pub include_minor_roads: bool,
    pub include_footpaths: bool,
    pub extract_water: bool,
    pub extract_parks: bool,
    pub extract_courtyards: bool,
    pub extract_buildings: bool,
    pub snap_buildings_to_roads: bool,
    /// Per-plot overrides (type, layout, scale, target building count, road setback)
    pub plot_overrides: Vec<PlotOverride>,
}

impl Default for VectorizeOptions {
    fn default() -> Self {
        Self {
            cx: 0.0,
            cz: 0.0,
            width_m: 320.0,
            height_m: 220.0,
            rot_deg: 0.0,
            level_w: 195.0,
            level_h: 175.0,
            leeway_m: 3.5,
            road_width_scale: 1.0,
            building_scale: 1.0,
            plot_fill: 0.74,
            guide_influence: 0.72,
            sidewalk_m: 2.0,
            extract_roads: true,
            include_minor_roads: true,
            include_footpaths: false,
            extract_water: true,
            extract_parks: true,
            extract_courtyards: true,
            extract_buildings: true,
            snap_buildings_to_roads: true,
            plot_overrides: Vec::new(),
        }
    }
}

/// Clean road spline with explicit road width (metres). Editable directly on the 2D canvas!
#[derive(Debug, Clone)]
pub struct TraceGuideRoad {
    pub pts: Vec<[f32; 2]>,
    pub width_m: f32,
    pub is_major: bool,
    pub name: String,
}

/// A buildable city-block Plot enclosed by Road Splines (inset back for sidewalks).
#[derive(Debug, Clone)]
pub struct TraceGuidePlot {
    pub id: usize,
    pub pts: Vec<[f32; 2]>,
    pub cx: f32,
    pub cz: f32,
    pub area_m2: f32,
    pub plot_type: PlotType,
    pub layout: PlotLayout,
    pub effective_scale: f32,
    pub target_count: Option<usize>,
    pub packed_count: usize,
    pub max_fit_at_scale: usize,
    pub has_override: bool,
}

/// A road-aligned or interior oriented building packed inside a Plot!
#[derive(Debug, Clone)]
pub struct TraceGuideBuilding {
    pub plot_id: usize,
    pub plot_type: PlotType,
    /// World center of the oriented building footprint
    pub cx: f32,
    pub cz: f32,
    /// Grid dimensions in 3m WFC cells
    pub w_cells: i32,
    pub d_cells: i32,
    /// Rotation angle in radians matching `BuildingTransform.angle` (local +X along street tangent)
    pub angle: f32,
    /// Exact 4 world corners `[front-left, front-right, back-right, back-left]` (front = facing street/courtyard!)
    pub corners: [[f32; 2]; 4],
    pub btype: &'static str,
    pub floors: u32,
}

/// Courtyard, Car Park, Garden, Industrial Yard, Park, or Water polygon nested cleanly in/around Plots.
#[derive(Debug, Clone)]
pub struct TraceGuideZone {
    pub pts: Vec<[f32; 2]>,
    pub kind: &'static str, // "water" | "park" | "courtyard" | "carpark" | "garden" | "industrial_yard" | "dock_apron"
}

/// Rear service alley, haulage lane, or residential back footpath carved between cadastral lots.
#[derive(Debug, Clone)]
pub struct TraceGuideAlley {
    pub p0: [f32; 2],
    pub p1: [f32; 2],
    pub width_m: f32,
    pub ground_type: &'static str,
}

/// Interior property boundary wall, low fence, hedge, or security fence separating cadastral lots.
#[derive(Debug, Clone)]
pub struct TraceGuideWall {
    pub p0: [f32; 2],
    pub p1: [f32; 2],
    pub wall_type: &'static str,
}

#[derive(Debug, Clone, Default)]
pub struct TraceGuidePreview {
    pub roads: Vec<TraceGuideRoad>,
    pub plots: Vec<TraceGuidePlot>,
    pub buildings: Vec<TraceGuideBuilding>,
    pub zones: Vec<TraceGuideZone>,
    pub alleys: Vec<TraceGuideAlley>,
    pub walls: Vec<TraceGuideWall>,
    pub playable_w: f32,
    pub playable_h: f32,
    pub compute_ms: f32,
}

#[derive(Debug, Clone, Default)]
pub struct VectorizeStats {
    pub roads: usize,
    pub plots: usize,
    pub water_zones: usize,
    pub park_zones: usize,
    pub courtyard_zones: usize,
    pub buildings: usize,
    pub bldg_cells: usize,
    pub playable_w: f32,
    pub playable_h: f32,
}

// =========================================================================
// 1. MAP GUIDE FIELD SAMPLING
// =========================================================================

#[derive(Clone, Copy, PartialEq, Eq)]
enum GuidePx {
    Open,
    Water,
    Park,
    MajorRoad,
    StreetRoad,
    Building,
}

struct PaletteProfile {
    has_cool_streets: bool,
    bg_lum: f32,
}

fn analyze_palette(img: &RefImageData) -> PaletteProfile {
    let mut lum_hist = [0u32; 256];
    let mut cool_street_px = 0u32;
    let mut total = 0u32;
    let stride = (((img.width as usize) * (img.height as usize)) / 36_000).max(1);
    for (idx, p) in img.photo_rgba.chunks_exact(4).enumerate() {
        if idx % stride != 0 {
            continue;
        }
        total += 1;
        let (r, g, b) = (p[0] as i32, p[1] as i32, p[2] as i32);
        let lum = ((r * 77 + g * 150 + b * 29) >> 8).clamp(0, 255) as usize;
        let sat = r.max(g).max(b) - r.min(g).min(b);
        if sat <= 18 && lum >= 228 {
            lum_hist[lum] += 1;
        }
        if b - r >= 9 && lum >= 172 && lum <= 228 && b - g >= 2 {
            cool_street_px += 1;
        }
    }
    let mut best_lum = 245usize;
    let mut best_cnt = 0u32;
    for l in 228..=253 {
        if lum_hist[l] > best_cnt {
            best_cnt = lum_hist[l];
            best_lum = l;
        }
    }
    PaletteProfile {
        has_cool_streets: (cool_street_px as f32 / total.max(1) as f32) >= 0.02,
        bg_lum: best_lum as f32,
    }
}

#[inline]
fn classify_guide_px(r: u8, g: u8, b: u8, pal: &PaletteProfile) -> GuidePx {
    let rf = r as f32;
    let gf = g as f32;
    let bf = b as f32;
    let lum = 0.299 * rf + 0.587 * gf + 0.114 * bf;
    let br = bf - rf;
    let gr = gf - rf;
    let bg = bf - gf;
    let rb = rf - bf;

    // 1. Strict Water (distinct cyan-blue rivers/docks)
    if br >= 42.0 && gr >= 22.0 && bf >= 150.0 && lum < 236.0 {
        return GuidePx::Water;
    }

    // 2. Green Parks / Woodland / Commons
    if gf > rf + 10.0 && gf >= bf + 5.0 && gf >= 155.0 && lum < 245.0 {
        return GuidePx::Park;
    }

    // 3. Yellow/Orange Highways
    if rf >= 222.0 && gf >= 175.0 && rb >= 38.0 && lum >= 175.0 {
        return GuidePx::MajorRoad;
    }

    // 4. Google Maps 2024 / Apple Maps Slate-Blue Arterials (rgb(190,206,222) / rgb(197,209,223))
    if br >= 16.0 && gr >= 7.0 && bg >= 5.0 && lum >= 162.0 && lum <= 226.0 {
        return GuidePx::MajorRoad;
    }

    // 5. Google Maps 2024 Cool-Grey Secondary Streets (rgb(218,223,231), b-r ~ 8..20, lum 186..228)
    if pal.has_cool_streets {
        if br >= 8.0 && bg >= 3.0 && lum >= 184.0 && lum <= 228.0 {
            return GuidePx::StreetRoad;
        }
    } else if pal.bg_lum < 238.0 && lum >= 249.0 && (rf - bf).abs() <= 6.0 {
        return GuidePx::StreetRoad;
    }

    // 6. Building footprint tone on Google/Apple light maps: rgb(225..238), neutral
    let bldg_hi = (pal.bg_lum - 6.0).clamp(233.0, 241.0);
    if lum >= 216.0 && lum <= bldg_hi && br.abs() <= 7.5 && gr.abs() <= 6.5 {
        return GuidePx::Building;
    }

    GuidePx::Open
}

fn sample_photo_rgb(img: &RefImageData, wx: f32, wz: f32, opts: &VectorizeOptions) -> Option<(u8, u8, u8)> {
    let rad = opts.rot_deg.to_radians();
    let cs = rad.cos();
    let sn = rad.sin();
    let dx = wx - opts.cx;
    let dz = wz - opts.cz;
    let lx = dx * cs + dz * sn;
    let lz = -dx * sn + dz * cs;
    let u = lx / opts.width_m.max(1.0) + 0.5;
    let v = lz / opts.height_m.max(1.0) + 0.5;
    if !(0.0..=1.0).contains(&u) || !(0.0..=1.0).contains(&v) {
        return None;
    }
    let w = img.width as usize;
    let h = img.height as usize;
    let ix = ((u * (w.saturating_sub(1)) as f32).round() as usize).min(w.saturating_sub(1));
    let iy = ((v * (h.saturating_sub(1)) as f32).round() as usize).min(h.saturating_sub(1));
    let off = (iy * w + ix) * 4;
    if off + 3 >= img.photo_rgba.len() {
        return None;
    }
    Some((img.photo_rgba[off], img.photo_rgba[off + 1], img.photo_rgba[off + 2]))
}

// =========================================================================
// 2. FAST MORPHOLOGY, DISTANCE TRANSFORM & SKELETONIZATION
// =========================================================================

fn dilate(src: &[u8], w: usize, h: usize, r: i32) -> Vec<u8> {
    if r <= 0 {
        return src.to_vec();
    }
    let mut tmp = vec![0u8; w * h];
    for y in 0..h {
        let row = y * w;
        for x in 0..w {
            let x0 = (x as i32 - r).max(0) as usize;
            let x1 = (x as i32 + r).min(w as i32 - 1) as usize;
            let mut v = 0u8;
            for xx in x0..=x1 {
                if src[row + xx] != 0 {
                    v = 1;
                    break;
                }
            }
            tmp[row + x] = v;
        }
    }
    let mut out = vec![0u8; w * h];
    for y in 0..h {
        let y0 = (y as i32 - r).max(0) as usize;
        let y1 = (y as i32 + r).min(h as i32 - 1) as usize;
        for x in 0..w {
            let mut v = 0u8;
            for yy in y0..=y1 {
                if tmp[yy * w + x] != 0 {
                    v = 1;
                    break;
                }
            }
            out[y * w + x] = v;
        }
    }
    out
}


fn erode(src: &[u8], w: usize, h: usize, r: i32) -> Vec<u8> {
    if r <= 0 {
        return src.to_vec();
    }
    let mut tmp = vec![0u8; w * h];
    for y in 0..h {
        let row = y * w;
        for x in 0..w {
            let x0 = (x as i32 - r).max(0) as usize;
            let x1 = (x as i32 + r).min(w as i32 - 1) as usize;
            let mut v = 1u8;
            for xx in x0..=x1 {
                if src[row + xx] == 0 {
                    v = 0;
                    break;
                }
            }
            tmp[row + x] = v;
        }
    }
    let mut out = vec![0u8; w * h];
    for y in 0..h {
        let y0 = (y as i32 - r).max(0) as usize;
        let y1 = (y as i32 + r).min(h as i32 - 1) as usize;
        for x in 0..w {
            let mut v = 1u8;
            for yy in y0..=y1 {
                if tmp[yy * w + x] == 0 {
                    v = 0;
                    break;
                }
            }
            out[y * w + x] = v;
        }
    }
    out
}


fn morph_close(src: &[u8], w: usize, h: usize, r: i32) -> Vec<u8> {
    erode(&dilate(src, w, h, r), w, h, r)
}

fn morph_open(src: &[u8], w: usize, h: usize, r: i32) -> Vec<u8> {
    dilate(&erode(src, w, h, r), w, h, r)
}

fn distance_transform(mask: &[u8], w: usize, h: usize) -> Vec<f32> {
    let mut d = vec![0.0f32; w * h];
    let inf = 1e6f32;
    for y in 0..h {
        for x in 0..w {
            let idx = y * w + x;
            if mask[idx] == 0 {
                continue;
            }
            if x == 0 || y == 0 || x + 1 == w || y + 1 == h {
                d[idx] = 1.0;
                continue;
            }
            let mut m = inf;
            m = m.min(d[idx - 1] + 1.0);
            m = m.min(d[idx - w] + 1.0);
            m = m.min(d[idx - w - 1] + 1.414);
            m = m.min(d[idx - w + 1] + 1.414);
            d[idx] = m;
        }
    }
    for y in (0..h).rev() {
        for x in (0..w).rev() {
            let idx = y * w + x;
            if mask[idx] == 0 {
                continue;
            }
            let mut m = d[idx];
            if x + 1 < w {
                m = m.min(d[idx + 1] + 1.0);
            }
            if y + 1 < h {
                m = m.min(d[idx + w] + 1.0);
                if x > 0 {
                    m = m.min(d[idx + w - 1] + 1.414);
                }
                if x + 1 < w {
                    m = m.min(d[idx + w + 1] + 1.414);
                }
            }
            d[idx] = m;
        }
    }
    d
}

fn zhang_suen_thin(src: &[u8], w: usize, h: usize) -> Vec<u8> {
    let mut img = src.to_vec();
    let mut rem = Vec::with_capacity(1024);
    for _iter in 0..32 {
        let mut changed = false;
        for step in 0..2 {
            rem.clear();
            for y in 1..(h.saturating_sub(1)) {
                let row = y * w;
                for x in 1..(w.saturating_sub(1)) {
                    if img[row + x] == 0 {
                        continue;
                    }
                    let p2 = img[row - w + x];
                    let p3 = img[row - w + x + 1];
                    let p4 = img[row + x + 1];
                    let p5 = img[row + w + x + 1];
                    let p6 = img[row + w + x];
                    let p7 = img[row + w + x - 1];
                    let p8 = img[row + x - 1];
                    let p9 = img[row - w + x - 1];
                    let n = p2 + p3 + p4 + p5 + p6 + p7 + p8 + p9;
                    if !(2..=6).contains(&n) {
                        continue;
                    }
                    let a = (p2 == 0 && p3 == 1) as u8
                        + (p3 == 0 && p4 == 1) as u8
                        + (p4 == 0 && p5 == 1) as u8
                        + (p5 == 0 && p6 == 1) as u8
                        + (p6 == 0 && p7 == 1) as u8
                        + (p7 == 0 && p8 == 1) as u8
                        + (p8 == 0 && p9 == 1) as u8
                        + (p9 == 0 && p2 == 1) as u8;
                    if a != 1 {
                        continue;
                    }
                    let cond = if step == 0 {
                        (p2 * p4 * p6 == 0) && (p4 * p6 * p8 == 0)
                    } else {
                        (p2 * p4 * p8 == 0) && (p2 * p6 * p8 == 0)
                    };
                    if cond {
                        rem.push(row + x);
                    }
                }
            }
            if !rem.is_empty() {
                changed = true;
                for &idx in &rem {
                    img[idx] = 0;
                }
            }
        }
        if !changed {
            break;
        }
    }
    // CRITICAL: Remove redundant 4-connected staircase L-elbows so diagonal roads have strictly deg == 2!
    for y in 1..(h.saturating_sub(1)) {
        let row = y * w;
        for x in 1..(w.saturating_sub(1)) {
            if img[row + x] == 0 {
                continue;
            }
            let p2 = img[row - w + x];
            let p3 = img[row - w + x + 1];
            let p4 = img[row + x + 1];
            let p5 = img[row + w + x + 1];
            let p6 = img[row + w + x];
            let p7 = img[row + w + x - 1];
            let p8 = img[row + x - 1];
            let p9 = img[row - w + x - 1];
            if (p2 != 0 && p4 != 0 && p7 == 0 && p6 == 0 && p8 == 0)
                || (p4 != 0 && p6 != 0 && p9 == 0 && p8 == 0 && p2 == 0)
                || (p6 != 0 && p8 != 0 && p3 == 0 && p2 == 0 && p4 == 0)
                || (p8 != 0 && p2 != 0 && p5 == 0 && p4 == 0 && p6 == 0)
            {
                img[row + x] = 0;
            }
        }
    }
    img
}

// =========================================================================
// 3. POLYGON & SPLINE GEOMETRY HELPERS
// =========================================================================

fn rdp_simplify(pts: &[[f32; 2]], eps: f32) -> Vec<[f32; 2]> {
    if pts.len() <= 2 {
        return pts.to_vec();
    }
    let a = pts[0];
    let b = *pts.last().unwrap();
    let mut best_d = 0.0f32;
    let mut best_i = 0usize;
    for (i, p) in pts.iter().enumerate().skip(1).take(pts.len() - 2) {
        let d = pt_seg_dist(p[0], p[1], a[0], a[1], b[0], b[1]);
        if d > best_d {
            best_d = d;
            best_i = i;
        }
    }
    if best_d > eps {
        let mut left = rdp_simplify(&pts[..=best_i], eps);
        let right = rdp_simplify(&pts[best_i..], eps);
        left.pop();
        left.extend(right);
        left
    } else {
        vec![a, b]
    }
}

fn rdp_simplify_closed(pts: &[[f32; 2]], eps: f32) -> Vec<[f32; 2]> {
    if pts.len() <= 4 {
        return pts.to_vec();
    }
    let mut far_i = 0usize;
    let mut far_d = 0.0f32;
    let p0 = pts[0];
    for (i, p) in pts.iter().enumerate().skip(1) {
        let d = (p[0] - p0[0]).hypot(p[1] - p0[1]);
        if d > far_d {
            far_d = d;
            far_i = i;
        }
    }
    let mut c1 = rdp_simplify(&pts[..=far_i], eps);
    let mut tail = pts[far_i..].to_vec();
    tail.push(pts[0]);
    let c2 = rdp_simplify(&tail, eps);
    c1.pop();
    c1.extend(c2);
    if c1.len() > 3 {
        c1.pop();
    }
    c1
}

fn smooth_open_spline(pts: &[[f32; 2]], passes: usize) -> Vec<[f32; 2]> {
    if pts.len() < 3 {
        return pts.to_vec();
    }
    let mut cur = pts.to_vec();
    for _ in 0..passes {
        let mut nxt = cur.clone();
        for i in 1..(cur.len() - 1) {
            nxt[i][0] = cur[i - 1][0] * 0.22 + cur[i][0] * 0.56 + cur[i + 1][0] * 0.22;
            nxt[i][1] = cur[i - 1][1] * 0.22 + cur[i][1] * 0.56 + cur[i + 1][1] * 0.22;
        }
        cur = nxt;
    }
    cur
}

fn poly_length(pts: &[[f32; 2]]) -> f32 {
    let mut sum = 0.0f32;
    for i in 1..pts.len() {
        sum += (pts[i][0] - pts[i - 1][0]).hypot(pts[i][1] - pts[i - 1][1]);
    }
    sum
}

fn signed_poly_area(pts: &[[f32; 2]]) -> f32 {
    if pts.len() < 3 {
        return 0.0;
    }
    let mut a = 0.0f32;
    for i in 0..pts.len() {
        let p = pts[i];
        let q = pts[(i + 1) % pts.len()];
        a += p[0] * q[1] - q[0] * p[1];
    }
    a * 0.5
}

fn extract_mask_polygons<F>(
    mask: &[u8],
    w: usize,
    h: usize,
    min_cells: usize,
    eps_m: f32,
    px_to_world: &F,
) -> Vec<(Vec<[f32; 2]>, usize)>
where
    F: Fn(f32, f32) -> [f32; 2],
{
    let mut vis = vec![0u8; w * h];
    let mut out = Vec::new();
    let dirs8: [(i32, i32); 8] = [(1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1), (0, -1), (1, -1)];

    for sy in 1..(h.saturating_sub(1)) {
        for sx in 1..(w.saturating_sub(1)) {
            let sidx = sy * w + sx;
            if mask[sidx] == 0 || vis[sidx] != 0 {
                continue;
            }
            let mut q = VecDeque::new();
            let mut comp = Vec::new();
            vis[sidx] = 1;
            q.push_back((sx, sy));
            let (mut top_x, mut top_y) = (sx, sy);
            while let Some((cx, cy)) = q.pop_front() {
                comp.push((cx, cy));
                if cy < top_y || (cy == top_y && cx < top_x) {
                    top_x = cx;
                    top_y = cy;
                }
                for (dx, dy) in [(1i32, 0), (-1, 0), (0, 1), (0, -1)] {
                    let nx = cx as i32 + dx;
                    let ny = cy as i32 + dy;
                    if nx >= 0 && nx < w as i32 && ny >= 0 && ny < h as i32 {
                        let ni = ny as usize * w + nx as usize;
                        if mask[ni] != 0 && vis[ni] == 0 {
                            vis[ni] = 1;
                            q.push_back((nx as usize, ny as usize));
                        }
                    }
                }
            }
            if comp.len() < min_cells {
                continue;
            }

            let mut c_mask = vec![0u8; w * h];
            for &(cx, cy) in &comp {
                c_mask[cy * w + cx] = 1;
            }
            let mut bnd: Vec<[f32; 2]> = Vec::new();
            let (mut cx, mut cy) = (top_x as i32, top_y as i32);
            let mut back_dir = 6usize;
            for step in 0..(comp.len() * 4 + 32).min(6000) {
                bnd.push(px_to_world(cx as f32 + 0.5, cy as f32 + 0.5));
                let mut found = None;
                for k in 0..8 {
                    let d = (back_dir + 1 + k) % 8;
                    let nx = cx + dirs8[d].0;
                    let ny = cy + dirs8[d].1;
                    if nx >= 0 && nx < w as i32 && ny >= 0 && ny < h as i32 {
                        if c_mask[ny as usize * w + nx as usize] != 0 {
                            found = Some((nx, ny, d));
                            break;
                        }
                    }
                }
                let Some((nx, ny, d)) = found else {
                    break;
                };
                if step > 2 && nx == top_x as i32 && ny == top_y as i32 {
                    break;
                }
                cx = nx;
                cy = ny;
                back_dir = (d + 4) % 8;
            }
            if bnd.len() < 4 {
                continue;
            }
            let simp = rdp_simplify_closed(&bnd, eps_m);
            if simp.len() >= 3 {
                out.push((simp, comp.len()));
            }
        }
    }
    out
}


#[derive(Clone, Copy)]
struct Obb2D {
    cx: f32,
    cz: f32,
    hw: f32,
    hd: f32,
    ux: [f32; 2],
    uz: [f32; 2],
}

impl Obb2D {
    fn from_center_axes(cx: f32, cz: f32, w: f32, d: f32, ux: [f32; 2], uz: [f32; 2]) -> Self {
        Self {
            cx,
            cz,
            hw: w * 0.5,
            hd: d * 0.5,
            ux,
            uz,
        }
    }

    fn corners(&self) -> [[f32; 2]; 4] {
        let ex = [self.ux[0] * self.hw, self.ux[1] * self.hw];
        let ez = [self.uz[0] * self.hd, self.uz[1] * self.hd];
        [
            [self.cx - ex[0] - ez[0], self.cz - ex[1] - ez[1]],
            [self.cx + ex[0] - ez[0], self.cz + ex[1] - ez[1]],
            [self.cx + ex[0] + ez[0], self.cz + ex[1] + ez[1]],
            [self.cx - ex[0] + ez[0], self.cz - ex[1] + ez[1]],
        ]
    }

    fn overlaps(&self, other: &Obb2D, pad: f32) -> bool {
        let d = [other.cx - self.cx, other.cz - self.cz];
        let axes = [self.ux, self.uz, other.ux, other.uz];
        for ax in axes {
            let dist = (d[0] * ax[0] + d[1] * ax[1]).abs();
            let r_a = (self.ux[0] * ax[0] + self.ux[1] * ax[1]).abs() * (self.hw + pad * 0.5)
                + (self.uz[0] * ax[0] + self.uz[1] * ax[1]).abs() * (self.hd + pad * 0.5);
            let r_b = (other.ux[0] * ax[0] + other.ux[1] * ax[1]).abs() * (other.hw + pad * 0.5)
                + (other.uz[0] * ax[0] + other.uz[1] * ax[1]).abs() * (other.hd + pad * 0.5);
            if dist > r_a + r_b {
                return false;
            }
        }
        true
    }

    fn contains_padded(&self, px: f32, pz: f32, pad: f32) -> bool {
        let dx = px - self.cx;
        let dz = pz - self.cz;
        let lx = (dx * self.ux[0] + dz * self.ux[1]).abs();
        let lz = (dx * self.uz[0] + dz * self.uz[1]).abs();
        lx <= self.hw + pad && lz <= self.hd + pad
    }
}

// =========================================================================
// 4. CLEAN ROAD SPLINE EXTRACTOR (Thin-Street Safe + Sealed City-Block Junctions!)
// =========================================================================

fn extract_clean_road_splines(
    major_mask: &[u8],
    street_mask: &[u8],
    label_mask: &[u8],
    water_mask: &[u8],
    gw: usize,
    gh: usize,
    cell_m: f32,
    opts: &VectorizeOptions,
    px_to_world: &impl Fn(f32, f32) -> [f32; 2],
) -> Vec<TraceGuideRoad> {
    if !opts.extract_roads {
        return Vec::new();
    }

    // Absorb street-name text, white label halos & one-way arrows sitting INSIDE road corridors (5 passes)!
    let mut major_bridged = major_mask.to_vec();
    let mut combined = major_mask.to_vec();
    if opts.include_minor_roads {
        for i in 0..(gw * gh) {
            if street_mask[i] != 0 {
                combined[i] = 1;
            }
        }
    }
    for _pass in 0..5 {
        let mut nxt = combined.clone();
        let mut nxt_m = major_bridged.clone();
        for y in 2..(gh.saturating_sub(2)) {
            for x in 2..(gw.saturating_sub(2)) {
                let idx = y * gw + x;
                if combined[idx] != 0 || water_mask[idx] != 0 || label_mask[idx] == 0 {
                    continue;
                }
                let mut cnt = 0u8;
                let mut m_cnt = 0u8;
                for dy in -2i32..=2 {
                    let row = (y as i32 + dy) as usize * gw;
                    for dx in -2i32..=2 {
                        let ni = row + (x as i32 + dx) as usize;
                        if combined[ni] != 0 {
                            cnt += 1;
                            if major_bridged[ni] != 0 {
                                m_cnt += 1;
                            }
                        }
                    }
                }
                if cnt >= 4 {
                    nxt[idx] = 1;
                    if m_cnt >= 3 {
                        nxt_m[idx] = 1;
                    }
                }
            }
        }
        combined = nxt;
        major_bridged = nxt_m;
    }

    // Light close (r=1) seals tiny 1px pinholes without merging parallel streets!
    let major_clean = morph_close(&major_bridged, gw, gh, 1);
    combined = morph_close(&combined, gw, gh, 1);

    // Filter stray icons/text dots by spatial span (keeps thin long streets, kills compact speckles!)
    {
        let mut vis = vec![0u8; gw * gh];
        let min_span_px = (14.0 / cell_m).round() as usize;
        for sy in 0..gh {
            for sx in 0..gw {
                let sidx = sy * gw + sx;
                if combined[sidx] == 0 || vis[sidx] != 0 {
                    continue;
                }
                let mut q = VecDeque::new();
                let mut comp = Vec::new();
                vis[sidx] = 1;
                q.push_back((sx, sy));
                let (mut x0, mut x1, mut y0, mut y1) = (sx, sx, sy, sy);
                while let Some((cx, cy)) = q.pop_front() {
                    comp.push((cx, cy));
                    x0 = x0.min(cx);
                    x1 = x1.max(cx);
                    y0 = y0.min(cy);
                    y1 = y1.max(cy);
                    for (dx, dy) in [(1i32, 0), (-1, 0), (0, 1), (0, -1)] {
                        let nx = cx as i32 + dx;
                        let ny = cy as i32 + dy;
                        if nx >= 0 && nx < gw as i32 && ny >= 0 && ny < gh as i32 {
                            let ni = ny as usize * gw + nx as usize;
                            if combined[ni] != 0 && vis[ni] == 0 {
                                vis[ni] = 1;
                                q.push_back((nx as usize, ny as usize));
                            }
                        }
                    }
                }
                let span = (x1 - x0).max(y1 - y0);
                if span < min_span_px && comp.len() < 18 {
                    for (cx, cy) in comp {
                        combined[cy * gw + cx] = 0;
                    }
                }
            }
        }
    }

    let dist = distance_transform(&combined, gw, gh);
    let skel = zhang_suen_thin(&combined, gw, gh);

    let mut deg = vec![0u8; gw * gh];
    let n8: [(i32, i32); 8] = [(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)];
    for y in 1..(gh.saturating_sub(1)) {
        for x in 1..(gw.saturating_sub(1)) {
            let idx = y * gw + x;
            if skel[idx] == 0 {
                continue;
            }
            let mut c = 0u8;
            for (dx, dy) in n8 {
                if skel[(y as i32 + dy) as usize * gw + (x as i32 + dx) as usize] != 0 {
                    c += 1;
                }
            }
            deg[idx] = c;
        }
    }

    let mut visited_edge: HashSet<(usize, usize)> = HashSet::new();
    struct RawChain {
        pts: Vec<[f32; 2]>,
        width_m: f32,
        is_major: bool,
    }
    let mut chains: Vec<RawChain> = Vec::new();

    let mut trace_from = |start: usize, first_next: usize| {
        let ek = if start < first_next { (start, first_next) } else { (first_next, start) };
        if !visited_edge.insert(ek) {
            return;
        }
        let mut nodes = vec![start, first_next];
        let mut prev = start;
        let mut cur = first_next;
        for _ in 0..800 {
            if deg[cur] != 2 {
                break;
            }
            let cx = (cur % gw) as i32;
            let cy = (cur / gw) as i32;
            let mut nxt_opt = None;
            for (dx, dy) in n8 {
                let nx = cx + dx;
                let ny = cy + dy;
                if nx <= 0 || ny <= 0 || nx >= gw as i32 - 1 || ny >= gh as i32 - 1 {
                    continue;
                }
                let ni = ny as usize * gw + nx as usize;
                if skel[ni] != 0 && ni != prev {
                    nxt_opt = Some(ni);
                    break;
                }
            }
            let Some(nxt) = nxt_opt else {
                break;
            };
            let ek2 = if cur < nxt { (cur, nxt) } else { (nxt, cur) };
            if !visited_edge.insert(ek2) {
                break;
            }
            nodes.push(nxt);
            prev = cur;
            cur = nxt;
        }

        if nodes.len() < 4 {
            return;
        }
        let mut w_sum = 0.0f32;
        let mut major_hits = 0usize;
        let mut wpts = Vec::with_capacity(nodes.len());
        for &ni in &nodes {
            w_sum += dist[ni] * 2.0 * cell_m;
            if major_clean[ni] != 0 {
                major_hits += 1;
            }
            wpts.push(px_to_world((ni % gw) as f32 + 0.5, (ni / gw) as f32 + 0.5));
        }
        let len_m = poly_length(&wpts);
        if len_m < 9.0 {
            return;
        }
        let is_major = (major_hits as f32 / nodes.len() as f32) >= 0.42;
        let measured_w = w_sum / nodes.len() as f32;
        let clean_w = if is_major {
            measured_w.clamp(7.0, 10.5)
        } else {
            measured_w.clamp(4.8, 7.0)
        } * opts.road_width_scale.clamp(0.55, 1.75);

        chains.push(RawChain {
            pts: wpts,
            width_m: clean_w.clamp(3.6, 16.0),
            is_major,
        });
    };

    for y in 1..(gh.saturating_sub(1)) {
        for x in 1..(gw.saturating_sub(1)) {
            let idx = y * gw + x;
            if skel[idx] == 0 || deg[idx] == 2 {
                continue;
            }
            for (dx, dy) in n8 {
                let ni = (y as i32 + dy) as usize * gw + (x as i32 + dx) as usize;
                if skel[ni] != 0 {
                    trace_from(idx, ni);
                }
            }
        }
    }
    for y in 1..(gh.saturating_sub(1)) {
        for x in 1..(gw.saturating_sub(1)) {
            let idx = y * gw + x;
            if skel[idx] == 0 || deg[idx] != 2 {
                continue;
            }
            for (dx, dy) in n8 {
                let ni = (y as i32 + dy) as usize * gw + (x as i32 + dx) as usize;
                if skel[ni] != 0 {
                    trace_from(idx, ni);
                }
            }
        }
    }

    let eps = opts.leeway_m.clamp(1.6, 9.0);
    let mut roads: Vec<TraceGuideRoad> = chains
        .into_iter()
        .filter_map(|c| {
            let sm = smooth_open_spline(&c.pts, 2);
            let simp = rdp_simplify(&sm, eps);
            if simp.len() >= 2 && poly_length(&simp) >= 9.0 {
                Some(TraceGuideRoad {
                    pts: simp,
                    width_m: c.width_m,
                    is_major: c.is_major,
                    name: String::new(),
                })
            } else {
                None
            }
        })
        .collect();

    // Topology Pass 1: Seal T/X Junctions (snap within 14.5m OR ray-extend forward up to 24m into a crossing road!)
    // AND seal Level Boundary exits (extend endpoints within 20m of frame border straight out to the border!)
    let hw = opts.level_w * 0.5;
    let hh = opts.level_h * 0.5;
    let snap_r = 14.5f32;
    for i in 0..roads.len() {
        for is_end in [false, true] {
            let end_idx = if is_end { roads[i].pts.len() - 1 } else { 0 };
            let prev_idx = if is_end { roads[i].pts.len() - 2 } else { 1 };
            let p = roads[i].pts[end_idx];
            let prev_p = roads[i].pts[prev_idx];
            let mut rdx = p[0] - prev_p[0];
            let mut rdz = p[1] - prev_p[1];
            let rlen = rdx.hypot(rdz).max(1e-4);
            rdx /= rlen;
            rdz /= rlen;

            let mut best_d = snap_r;
            let mut best_pt = None;
            // 1A. Nearest crossing road segment within 14.5m
            for j in 0..roads.len() {
                if i == j {
                    continue;
                }
                for k in 1..roads[j].pts.len() {
                    let a = roads[j].pts[k - 1];
                    let b = roads[j].pts[k];
                    let vx = b[0] - a[0];
                    let vz = b[1] - a[1];
                    let l2 = vx * vx + vz * vz;
                    let t = if l2 > 1e-5 {
                        (((p[0] - a[0]) * vx + (p[1] - a[1]) * vz) / l2).clamp(0.0, 1.0)
                    } else {
                        0.0
                    };
                    let q = [a[0] + vx * t, a[1] + vz * t];
                    let d = (p[0] - q[0]).hypot(p[1] - q[1]);
                    if d < best_d && d > 0.25 {
                        best_d = d;
                        best_pt = Some(q);
                    }
                }
            }
            // 1B. Forward-ray T-junction closure up to 24m (bridges street-label gaps right before a junction!)
            if best_pt.is_none() && poly_length(&roads[i].pts) >= 14.0 {
                let mut best_ray_t = 24.0f32;
                for j in 0..roads.len() {
                    if i == j {
                        continue;
                    }
                    for k in 1..roads[j].pts.len() {
                        let a = roads[j].pts[k - 1];
                        let b = roads[j].pts[k];
                        let sx = b[0] - a[0];
                        let sz = b[1] - a[1];
                        let den = rdx * sz - rdz * sx;
                        if den.abs() < 1e-4 {
                            continue;
                        }
                        let qpx = a[0] - p[0];
                        let qpz = a[1] - p[1];
                        let rt = (qpx * sz - qpz * sx) / den;
                        let u = (qpx * rdz - qpz * rdx) / den;
                        if rt > 0.3 && rt < best_ray_t && (-0.08..=1.08).contains(&u) {
                            best_ray_t = rt;
                            best_pt = Some([p[0] + rdx * rt, p[1] + rdz * rt]);
                        }
                    }
                }
            }
            if let Some(q) = best_pt {
                roads[i].pts[end_idx] = q;
            } else {
                // 1C. Seal near-border endpoints straight out to the Level Boundary edge so edge blocks split cleanly!
                let d_left = (p[0] + hw).abs();
                let d_right = (hw - p[0]).abs();
                let d_top = (p[1] + hh).abs();
                let d_bot = (hh - p[1]).abs();
                let min_b = d_left.min(d_right).min(d_top).min(d_bot);
                if min_b <= 22.0 && poly_length(&roads[i].pts) >= 14.0 {
                    let mut best_t = 28.0f32;
                    if rdx.abs() > 0.15 {
                        let tx = if rdx > 0.0 { (hw - p[0]) / rdx } else { (-hw - p[0]) / rdx };
                        if tx > 0.0 && tx < best_t {
                            best_t = tx;
                        }
                    }
                    if rdz.abs() > 0.15 {
                        let tz = if rdz > 0.0 { (hh - p[1]) / rdz } else { (-hh - p[1]) / rdz };
                        if tz > 0.0 && tz < best_t {
                            best_t = tz;
                        }
                    }
                    if best_t < 26.0 {
                        roads[i].pts[end_idx] = [
                            (p[0] + rdx * best_t).clamp(-hw, hw),
                            (p[1] + rdz * best_t).clamp(-hh, hh),
                        ];
                    }
                }
            }
        }
    }

    // Topology Pass 2: Merge collinear degree-2 continuations into clean continuous splines
    let mut merged = true;
    while merged {
        merged = false;
        'outer: for i in 0..roads.len() {
            for j in (i + 1)..roads.len() {
                if roads[i].is_major != roads[j].is_major {
                    continue;
                }
                let a0 = roads[i].pts[0];
                let a1 = *roads[i].pts.last().unwrap();
                let b0 = roads[j].pts[0];
                let b1 = *roads[j].pts.last().unwrap();
                let tol = 3.5f32;
                let pair = if (a1[0] - b0[0]).hypot(a1[1] - b0[1]) < tol {
                    Some((false, false, a1))
                } else if (a1[0] - b1[0]).hypot(a1[1] - b1[1]) < tol {
                    Some((false, true, a1))
                } else if (a0[0] - b0[0]).hypot(a0[1] - b0[1]) < tol {
                    Some((true, false, a0))
                } else if (a0[0] - b1[0]).hypot(a0[1] - b1[1]) < tol {
                    Some((true, true, a0))
                } else {
                    None
                };
                let Some((rev_a, rev_b, jpt)) = pair else {
                    continue;
                };
                let mut others = 0usize;
                for (k, rk) in roads.iter().enumerate() {
                    if k == i || k == j {
                        continue;
                    }
                    for s in 1..rk.pts.len() {
                        if pt_seg_dist(jpt[0], jpt[1], rk.pts[s - 1][0], rk.pts[s - 1][1], rk.pts[s][0], rk.pts[s][1]) < 4.5 {
                            others += 1;
                            break;
                        }
                    }
                }
                if others > 0 {
                    continue;
                }
                let mut pa = roads[i].pts.clone();
                if rev_a {
                    pa.reverse();
                }
                let mut pb = roads[j].pts.clone();
                if rev_b {
                    pb.reverse();
                }
                let va = [pa[pa.len() - 1][0] - pa[pa.len() - 2][0], pa[pa.len() - 1][1] - pa[pa.len() - 2][1]];
                let vb = [pb[1][0] - pb[0][0], pb[1][1] - pb[0][1]];
                let la = va[0].hypot(va[1]).max(1e-4);
                let lb = vb[0].hypot(vb[1]).max(1e-4);
                if (va[0] * vb[0] + va[1] * vb[1]) / (la * lb) < 0.35 {
                    continue;
                }
                pa.pop();
                pa.extend(pb);
                roads[i].pts = rdp_simplify(&pa, eps * 0.9);
                roads[i].width_m = (roads[i].width_m + roads[j].width_m) * 0.5;
                roads.remove(j);
                merged = true;
                break 'outer;
            }
        }
    }

    // Topology Pass 3: Prune isolated floating shards & short dead-end stubs
    let n = roads.len();
    let mut adj = vec![Vec::<usize>::new(); n];
    for i in 0..n {
        for j in (i + 1)..n {
            let mut touches = false;
            'chk: for pi in &roads[i].pts {
                for s in 1..roads[j].pts.len() {
                    if pt_seg_dist(pi[0], pi[1], roads[j].pts[s - 1][0], roads[j].pts[s - 1][1], roads[j].pts[s][0], roads[j].pts[s][1]) < 4.8 {
                        touches = true;
                        break 'chk;
                    }
                }
            }
            if !touches {
                'chk2: for pj in &roads[j].pts {
                    for s in 1..roads[i].pts.len() {
                        if pt_seg_dist(pj[0], pj[1], roads[i].pts[s - 1][0], roads[i].pts[s - 1][1], roads[i].pts[s][0], roads[i].pts[s][1]) < 4.8 {
                            touches = true;
                            break 'chk2;
                        }
                    }
                }
            }
            if touches {
                adj[i].push(j);
                adj[j].push(i);
            }
        }
    }

    let mut comp_id = vec![usize::MAX; n];
    let mut comp_len: Vec<f32> = Vec::new();
    for i in 0..n {
        if comp_id[i] != usize::MAX {
            continue;
        }
        let cid = comp_len.len();
        let mut total_l = 0.0f32;
        let mut q = VecDeque::new();
        comp_id[i] = cid;
        q.push_back(i);
        while let Some(u) = q.pop_front() {
            total_l += poly_length(&roads[u].pts);
            for &v in &adj[u] {
                if comp_id[v] == usize::MAX {
                    comp_id[v] = cid;
                    q.push_back(v);
                }
            }
        }
        comp_len.push(total_l);
    }

    let mut clean_roads = Vec::new();
    for (i, r) in roads.into_iter().enumerate() {
        let l = poly_length(&r.pts);
        let c_len = comp_len[comp_id[i]];
        let touches_border = r.pts.iter().any(|p| p[0].abs() >= hw - 5.0 || p[1].abs() >= hh - 5.0);
        if c_len < 30.0 && !r.is_major {
            continue;
        }
        if adj[i].len() <= 1 && l < 16.0 && !touches_border {
            continue;
        }
        if adj[i].is_empty() && l < 24.0 {
            continue;
        }
        clean_roads.push(r);
    }

    clean_roads
}

// =========================================================================
// 5. BUILDING ARCHETYPE PICKER PER PLOT TYPE
// =========================================================================

fn hash_u32(mut x: u32) -> u32 {
    x ^= x >> 16;
    x = x.wrapping_mul(0x7feb_352d);
    x ^= x >> 15;
    x = x.wrapping_mul(0x846c_a68b);
    x ^ (x >> 16)
}

fn pick_building_for_plot(plot_type: PlotType, w_m: f32, d_m: f32, is_central: bool, h: u32) -> (&'static str, u32) {
    let area = w_m * d_m;
    match plot_type {
        PlotType::Commercial => {
            if area >= 220.0 {
                return match h % 4 {
                    0 => ("grocer", 1),
                    1 => ("hotel", 3),
                    2 => ("restaurant", 2),
                    _ => ("arcade", 1),
                };
            }
            match h % 8 {
                0 => ("video_store", 1),
                1 => ("diner", 1),
                2 => ("restaurant", 2),
                3 => ("bookshop", 2),
                4 => ("launderette", 1),
                5 => ("grocer", 1),
                6 => ("arcade", 1),
                _ => ("pharmacy", 2),
            }
        }
        PlotType::ResidentialTerrace => match h % 5 {
            0 | 1 | 2 => ("terrace", 2),
            3 => ("studio_apartment", 2),
            _ => ("terrace", 3),
        },
        PlotType::ResidentialSemi => match h % 4 {
            0 | 1 | 2 => ("house", 2),
            _ => ("terrace", 2),
        },
        PlotType::GatedCommunity => match h % 4 {
            0 | 1 => ("house", 2),
            2 => ("terrace", 2),
            _ => ("studio_apartment", 2),
        },
        PlotType::ResidentialSuburban => {
            if area <= 65.0 {
                return match h % 3 {
                    0 => ("home_garage", 1),
                    _ => ("house", 1),
                };
            }
            match h % 4 {
                0 | 1 | 2 => ("house", 2),
                _ => ("house", 1),
            }
        }
        PlotType::Apartments => match h % 4 {
            0 | 1 => ("studio_apartment", 3),
            2 => ("terrace", 3),
            _ => ("hotel", 3),
        },
        PlotType::Industrial => {
            if area >= 170.0 {
                return match h % 3 {
                    0 => ("warehouse", 1),
                    1 => ("lumber_mill", 1),
                    _ => ("workshop", 1),
                };
            }
            match h % 4 {
                0 => ("garage", 1),
                1 => ("workshop", 1),
                2 => ("warehouse", 1),
                _ => ("lumber_mill", 1),
            }
        }
        PlotType::WaterfrontDock => {
            // M5: Strictly maritime & dockside industrial buildings (ZERO suburban flats or hotels inside dockyards!)
            if area >= 170.0 {
                return match h % 3 {
                    0 => ("warehouse", 1),
                    1 => ("workshop", 1),
                    _ => ("lumber_mill", 1),
                };
            }
            match h % 4 {
                0 => ("warehouse", 1),
                1 => ("workshop", 1),
                2 => ("garage", 1),
                _ => ("restaurant", 2), // Dockside maritime pub / harbour tavern
            }
        }
        PlotType::CivicReligious => {
            if is_central || h % 3 == 0 {
                ("church", 1)
            } else if h % 3 == 1 {
                ("library", 2)
            } else {
                ("post_office", 2)
            }
        }
        PlotType::ForecourtTransit => match h % 3 {
            0 => ("gas_station", 1),
            1 => ("garage", 1),
            _ => ("diner", 1),
        },
        PlotType::CarPark => match h % 2 {
            0 => ("garage", 1),
            _ => ("home_garage", 1),
        },
        PlotType::CommonPark => match h % 3 {
            0 => ("diner", 1),
            1 => ("garden_shed", 1),
            _ => ("house", 1),
        },
        PlotType::Auto => pick_building_for_plot(PlotType::Commercial, w_m, d_m, is_central, h),
    }
}

fn infer_auto_plot_type(
    area_m2: f32,
    park_ratio: f32,
    guide_bldg_ratio: f32,
    touches_major: bool,
    plot_idx: usize,
    extract_parks: bool,
) -> PlotType {
    if extract_parks && park_ratio >= 0.40 {
        return PlotType::CommonPark;
    }
    if guide_bldg_ratio < 0.06 && area_m2 < 1200.0 && touches_major {
        return PlotType::CarPark;
    }
    if touches_major {
        return PlotType::Commercial;
    }
    if plot_idx % 2 == 0 {
        PlotType::ResidentialTerrace
    } else {
        PlotType::ResidentialSuburban
    }
}

fn find_plot_override<'a>(overrides: &'a [PlotOverride], cx: f32, cz: f32, pts: &[[f32; 2]]) -> Option<&'a PlotOverride> {
    // 1. Exact point-in-polygon match (most reliable when plot shifts slightly!)
    let mut best: Option<(&PlotOverride, f32)> = None;
    for ov in overrides {
        let d = (ov.anchor_cx - cx).hypot(ov.anchor_cz - cz);
        if point_in_poly(ov.anchor_cx, ov.anchor_cz, pts) || d < 18.0 {
            if best.map(|(_, bd)| d < bd).unwrap_or(true) {
                best = Some((ov, d));
            }
        }
    }
    best.map(|(ov, _)| ov)
}

// =========================================================================
// 6. CORE LIVE PIPELINE: SPLINES -> PLOTS -> PER-PLOT LAYOUT & SCALE PACKING
// =========================================================================

struct CandidateSlot {
    obb: Obb2D,
    w_cells: i32,
    d_cells: i32,
    angle: f32,
    score: f32,
    is_central: bool,
    hash: u32,
}

pub fn extract_trace_guides_with_roads(
    img: Option<&RefImageData>,
    custom_roads: Option<&[TraceGuideRoad]>,
    opts: &VectorizeOptions,
) -> TraceGuidePreview {
    let t0 = std::time::Instant::now();
    let play_w = opts.level_w.clamp(80.0, 380.0);
    let play_h = opts.level_h.clamp(80.0, 320.0);
    let cell_m = 1.25f32;
    let gw = ((play_w / cell_m).round() as usize).clamp(64, 320);
    let gh = ((play_h / cell_m).round() as usize).clamp(64, 280);
    let _cell_area = (play_w / gw as f32) * (play_h / gh as f32);

    let px_to_world = |px: f32, py: f32| -> [f32; 2] {
        [(px / gw as f32 - 0.5) * play_w, (py / gh as f32 - 0.5) * play_h]
    };
    let _world_to_px = |wx: f32, wz: f32| -> (i32, i32) {
        let gx = ((wx / play_w + 0.5) * gw as f32).floor() as i32;
        let gy = ((wz / play_h + 0.5) * gh as f32).floor() as i32;
        (gx, gy)
    };

    // 1. Sample Source Map Guide Field (incl. street-label & halo mask for clean road bridging!)
    let mut major_mask = vec![0u8; gw * gh];
    let mut street_mask = vec![0u8; gw * gh];
    let mut label_mask = vec![0u8; gw * gh];
    let mut water_mask = vec![0u8; gw * gh];
    let mut park_mask = vec![0u8; gw * gh];
    let mut bldg_raw = vec![0u8; gw * gh];

    if let Some(im) = img {
        let pal = analyze_palette(im);
        for py in 0..gh {
            for px in 0..gw {
                let [wx, wz] = px_to_world(px as f32 + 0.5, py as f32 + 0.5);
                let Some((r, g, b)) = sample_photo_rgb(im, wx, wz, opts) else {
                    continue;
                };
                let idx = py * gw + px;
                let rf = r as f32;
                let gf = g as f32;
                let bf = b as f32;
                let lum = 0.299 * rf + 0.587 * gf + 0.114 * bf;
                if (r >= 250 && g >= 250 && b >= 250)
                    || (lum < 205.0 && (bf - rf) >= -6.0 && (gf - rf) < 22.0)
                {
                    label_mask[idx] = 1;
                }
                match classify_guide_px(r, g, b, &pal) {
                    GuidePx::MajorRoad => major_mask[idx] = 1,
                    GuidePx::StreetRoad => street_mask[idx] = 1,
                    GuidePx::Water => water_mask[idx] = 1,
                    GuidePx::Park => park_mask[idx] = 1,
                    GuidePx::Building => bldg_raw[idx] = 1,
                    GuidePx::Open => {}
                }
            }
        }
    }

    let mut bldg_density = vec![0.0f32; gw * gh];
    if img.is_some() {
        for py in 0..gh {
            let y0 = py.saturating_sub(2);
            let y1 = (py + 2).min(gh - 1);
            for px in 0..gw {
                let x0 = px.saturating_sub(2);
                let x1 = (px + 2).min(gw - 1);
                let mut sum = 0u32;
                let mut cnt = 0u32;
                for yy in y0..=y1 {
                    let row = yy * gw;
                    for xx in x0..=x1 {
                        sum += bldg_raw[row + xx] as u32;
                        cnt += 1;
                    }
                }
                bldg_density[py * gw + px] = sum as f32 / cnt.max(1) as f32;
            }
        }
    } else {
        bldg_density.fill(0.65);
    }

    // 2. Clean Road Splines
    let roads = if let Some(cr) = custom_roads {
        cr.to_vec()
    } else if img.is_some() {
        let mut r = extract_clean_road_splines(&major_mask, &street_mask, &label_mask, &water_mask, gw, gh, cell_m, opts, &px_to_world);
        merge_parallel_doubled_roads(&mut r, (opts.leeway_m * 0.35).clamp(0.7, 3.0));
        r
    } else {
        Vec::new()
    };

    // 3. True Water & Park Masks
    let water_clean = if opts.extract_water && img.is_some() {
        morph_open(&morph_close(&water_mask, gw, gh, 2), gw, gh, 1)
    } else {
        vec![0u8; gw * gh]
    };
    let park_clean = if opts.extract_parks && img.is_some() {
        morph_open(&morph_close(&park_mask, gw, gh, 2), gw, gh, 1)
    } else {
        vec![0u8; gw * gh]
    };
    let carpark_clean = vec![0u8; gw * gh];

    pack_fields_to_preview(
        roads,
        &water_clean,
        &park_clean,
        &carpark_clean,
        &bldg_density,
        img.is_some(),
        None,
        gw,
        gh,
        play_w,
        play_h,
        opts,
        t0,
    )
}

fn clip_seg_rect(a: [f32; 2], b: [f32; 2], hw: f32, hh: f32) -> Option<([f32; 2], [f32; 2])> {
    let dx = b[0] - a[0];
    let dz = b[1] - a[1];
    let mut t0 = 0.0f32;
    let mut t1 = 1.0f32;
    let checks = [
        (-dx, a[0] + hw),
        (dx, hw - a[0]),
        (-dz, a[1] + hh),
        (dz, hh - a[1]),
    ];
    for (p, q) in checks {
        if p.abs() < 1e-6 {
            if q < 0.0 {
                return None;
            }
        } else {
            let r = q / p;
            if p < 0.0 {
                if r > t1 {
                    return None;
                }
                if r > t0 {
                    t0 = r;
                }
            } else {
                if r < t0 {
                    return None;
                }
                if r < t1 {
                    t1 = r;
                }
            }
        }
    }
    if t0 >= t1 {
        return None;
    }
    Some(([a[0] + dx * t0, a[1] + dz * t0], [a[0] + dx * t1, a[1] + dz * t1]))
}

fn rasterize_poly_mask(
    poly: &[[f32; 2]],
    mask: &mut [u8],
    gw: usize,
    gh: usize,
    play_w: f32,
    play_h: f32,
) {
    if poly.len() < 3 {
        return;
    }
    let (mut x0, mut x1, mut z0, mut z1) = (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
    for p in poly {
        x0 = x0.min(p[0]);
        x1 = x1.max(p[0]);
        z0 = z0.min(p[1]);
        z1 = z1.max(p[1]);
    }
    let hw = play_w * 0.5;
    let hh = play_h * 0.5;
    if x1 < -hw || x0 > hw || z1 < -hh || z0 > hh {
        return;
    }
    let gx0 = (((x0 / play_w + 0.5) * gw as f32).floor() as i32).clamp(0, gw as i32 - 1);
    let gx1 = (((x1 / play_w + 0.5) * gw as f32).ceil() as i32).clamp(0, gw as i32 - 1);
    let gy0 = (((z0 / play_h + 0.5) * gh as f32).floor() as i32).clamp(0, gh as i32 - 1);
    let gy1 = (((z1 / play_h + 0.5) * gh as f32).ceil() as i32).clamp(0, gh as i32 - 1);
    for py in gy0..=gy1 {
        let wz = ((py as f32 + 0.5) / gh as f32 - 0.5) * play_h;
        let row = py as usize * gw;
        for px in gx0..=gx1 {
            let wx = ((px as f32 + 0.5) / gw as f32 - 0.5) * play_w;
            if point_in_poly(wx, wz, poly) {
                mask[row + px as usize] = 1;
            }
        }
    }
}

/// Fast 1:1 OpenStreetMap Vector Pipeline (~4-10 ms!):
/// Takes exact OSM roads, buildings, parks, car parks & water, clips cleanly to the fixed Level Boundary,
/// carves exact City-Block Plots between the OSM road splines, auto-classifies each Plot from real OSM tags,
/// and packs every Plot with Buildings & Courtyards controlled by Plot Type, Layout, Building Scale & Target Count!
pub fn extract_osm_guides_with_roads(
    osm: &OsmMapData,
    custom_roads: Option<&[TraceGuideRoad]>,
    opts: &VectorizeOptions,
) -> TraceGuidePreview {
    let t0 = std::time::Instant::now();
    let play_w = opts.level_w.clamp(80.0, 380.0);
    let play_h = opts.level_h.clamp(80.0, 320.0);
    let hw = play_w * 0.5;
    let hh = play_h * 0.5;
    let cell_m = 1.25f32;
    let gw = ((play_w / cell_m).round() as usize).clamp(64, 320);
    let gh = ((play_h / cell_m).round() as usize).clamp(64, 280);

    // 1. Exact Clipped OSM Road Splines With Real Widths & Street Names!
    let roads: Vec<TraceGuideRoad> = if let Some(cr) = custom_roads {
        cr.to_vec()
    } else if opts.extract_roads {
        let mut raw_roads: Vec<TraceGuideRoad> = Vec::new();
        let r_scale = opts.road_width_scale.clamp(0.55, 1.75);
        let simp_eps = (opts.leeway_m * 0.35).clamp(0.7, 3.0);

        for r in &osm.roads {
            if r.is_footpath && !opts.include_footpaths {
                continue;
            }
            if r.is_service && !opts.include_minor_roads {
                continue;
            }
            let mut cur_chain: Vec<[f32; 2]> = Vec::new();
            for i in 1..r.pts.len() {
                let wa = osm.to_world(r.pts[i - 1][0], r.pts[i - 1][1]);
                let wb = osm.to_world(r.pts[i][0], r.pts[i][1]);
                if let Some((ca, cb)) = clip_seg_rect(wa, wb, hw, hh) {
                    if cur_chain.is_empty() {
                        cur_chain.push(ca);
                        cur_chain.push(cb);
                    } else {
                        let last = *cur_chain.last().unwrap();
                        if (last[0] - ca[0]).hypot(last[1] - ca[1]) < 0.25 {
                            cur_chain.push(cb);
                        } else {
                            if poly_length(&cur_chain) >= 5.0 {
                                raw_roads.push(TraceGuideRoad {
                                    pts: rdp_simplify(&cur_chain, simp_eps),
                                    width_m: (r.width_m * r_scale).clamp(2.4, 16.0),
                                    is_major: r.is_major,
                                    name: r.name.clone(),
                                });
                            }
                            cur_chain.clear();
                            cur_chain.push(ca);
                            cur_chain.push(cb);
                        }
                    }
                } else if !cur_chain.is_empty() {
                    if poly_length(&cur_chain) >= 5.0 {
                        raw_roads.push(TraceGuideRoad {
                            pts: rdp_simplify(&cur_chain, simp_eps),
                            width_m: (r.width_m * r_scale).clamp(2.4, 16.0),
                            is_major: r.is_major,
                            name: r.name.clone(),
                        });
                    }
                    cur_chain.clear();
                }
            }
            if cur_chain.len() >= 2 && poly_length(&cur_chain) >= 5.0 {
                raw_roads.push(TraceGuideRoad {
                    pts: rdp_simplify(&cur_chain, simp_eps),
                    width_m: (r.width_m * r_scale).clamp(2.4, 16.0),
                    is_major: r.is_major,
                    name: r.name.clone(),
                });
            }
        }

        // Merge consecutive collinear OSM road chunks at degree-2 nodes, then collapse doubled-up dual carriageways & slip lanes!
        chain_degree2_roads(&mut raw_roads, simp_eps);
        merge_parallel_doubled_roads(&mut raw_roads, simp_eps);
        chain_degree2_roads(&mut raw_roads, simp_eps);
        raw_roads
    } else {
        Vec::new()
    };

    // 2. Rasterize Exact OSM Buildings, Water, Parks & Car Parks onto the 1.25m Guide Grid!
    let mut water_clean = vec![0u8; gw * gh];
    let mut park_clean = vec![0u8; gw * gh];
    let mut carpark_clean = vec![0u8; gw * gh];
    let mut bldg_raw = vec![0u8; gw * gh];

    for z in &osm.zones {
        let wpts: Vec<[f32; 2]> = z.pts.iter().map(|p| osm.to_world(p[0], p[1])).collect();
        match z.kind {
            "water" if opts.extract_water => rasterize_poly_mask(&wpts, &mut water_clean, gw, gh, play_w, play_h),
            "park" if opts.extract_parks => rasterize_poly_mask(&wpts, &mut park_clean, gw, gh, play_w, play_h),
            "carpark" => rasterize_poly_mask(&wpts, &mut carpark_clean, gw, gh, play_w, play_h),
            _ => {}
        }
    }
    for b in &osm.buildings {
        let wpts: Vec<[f32; 2]> = b.pts.iter().map(|p| osm.to_world(p[0], p[1])).collect();
        rasterize_poly_mask(&wpts, &mut bldg_raw, gw, gh, play_w, play_h);
    }

    // Gentle 3x3 smoothing of exact OSM building footprints for smooth OBB guide scoring
    let mut bldg_density = vec![0.0f32; gw * gh];
    for py in 0..gh {
        let y0 = py.saturating_sub(1);
        let y1 = (py + 1).min(gh - 1);
        for px in 0..gw {
            let x0 = px.saturating_sub(1);
            let x1 = (px + 1).min(gw - 1);
            let mut sum = 0u32;
            let mut cnt = 0u32;
            for yy in y0..=y1 {
                let row = yy * gw;
                for xx in x0..=x1 {
                    sum += bldg_raw[row + xx] as u32;
                    cnt += 1;
                }
            }
            bldg_density[py * gw + px] = sum as f32 / cnt.max(1) as f32;
        }
    }

    pack_fields_to_preview(
        roads,
        &water_clean,
        &park_clean,
        &carpark_clean,
        &bldg_density,
        true,
        Some(osm),
        gw,
        gh,
        play_w,
        play_h,
        opts,
        t0,
    )
}

#[allow(clippy::too_many_arguments)]
fn pack_fields_to_preview(
    roads: Vec<TraceGuideRoad>,
    water_clean: &[u8],
    park_clean: &[u8],
    carpark_clean: &[u8],
    bldg_density: &[f32],
    has_guide: bool,
    osm_opt: Option<&OsmMapData>,
    gw: usize,
    gh: usize,
    play_w: f32,
    play_h: f32,
    opts: &VectorizeOptions,
    t0: std::time::Instant,
) -> TraceGuidePreview {
    let cell_area = (play_w / gw as f32) * (play_h / gh as f32);
    let px_to_world = |px: f32, py: f32| -> [f32; 2] {
        [(px / gw as f32 - 0.5) * play_w, (py / gh as f32 - 0.5) * play_h]
    };
    let world_to_px = |wx: f32, wz: f32| -> (i32, i32) {
        let gx = ((wx / play_w + 0.5) * gw as f32).floor() as i32;
        let gy = ((wz / play_h + 0.5) * gh as f32).floor() as i32;
        (gx, gy)
    };
    let sample_guide_bldg = |wx: f32, wz: f32| -> f32 {
        let (gx, gy) = world_to_px(wx, wz);
        if gx < 0 || gy < 0 || gx >= gw as i32 || gy >= gh as i32 {
            return 0.0;
        }
        bldg_density[gy as usize * gw + gx as usize]
    };

    let mut preview = TraceGuidePreview {
        playable_w: play_w,
        playable_h: play_h,
        ..Default::default()
    };

    if opts.extract_water {
        let min_w_px = (95.0 / cell_area).round() as usize;
        for (pts, _) in extract_mask_polygons(water_clean, gw, gh, min_w_px, (opts.leeway_m * 0.7).max(1.8), &px_to_world) {
            preview.zones.push(TraceGuideZone { pts, kind: "water" });
        }
    }

    // 4. Carve City-Block Plots Between Road Splines (Inset For Sidewalks)
    let mut buildable_mask = vec![1u8; gw * gh];
    for py in 0..gh {
        for px in 0..gw {
            if px == 0 || py == 0 || px + 1 == gw || py + 1 == gh || water_clean[py * gw + px] != 0 {
                buildable_mask[py * gw + px] = 0;
            }
        }
    }
    let sw_inset = opts.sidewalk_m.clamp(0.8, 5.0);
    for r in &roads {
        let rad = r.width_m * 0.5 + sw_inset;
        for i in 1..r.pts.len() {
            let a = r.pts[i - 1];
            let b = r.pts[i];
            let (gx0, gy0) = world_to_px(a[0].min(b[0]) - rad, a[1].min(b[1]) - rad);
            let (gx1, gy1) = world_to_px(a[0].max(b[0]) + rad, a[1].max(b[1]) + rad);
            for py in gy0.max(0)..=gy1.min(gh as i32 - 1) {
                for px in gx0.max(0)..=gx1.min(gw as i32 - 1) {
                    let [wx, wz] = px_to_world(px as f32 + 0.5, py as f32 + 0.5);
                    if pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) <= rad {
                        buildable_mask[py as usize * gw + px as usize] = 0;
                    }
                }
            }
        }
    }
    let plot_mask = morph_open(&buildable_mask, gw, gh, 1);

    let edge_road_info = |mx: f32, mz: f32| -> (bool, bool) {
        let mut faces_road = false;
        let mut faces_major = false;
        for r in &roads {
            let max_d = r.width_m * 0.5 + sw_inset + 6.5;
            for k in 1..r.pts.len() {
                if pt_seg_dist(mx, mz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]) <= max_d {
                    faces_road = true;
                    if r.is_major {
                        faces_major = true;
                    }
                }
            }
        }
        (faces_road, faces_major)
    };

    // Flood-fill every sealed City-Block Plot
    struct RawPlot {
        pts: Vec<[f32; 2]>,
        comp: Vec<(usize, usize)>,
        cx: f32,
        cz: f32,
        area_m2: f32,
        park_ratio: f32,
        carpark_ratio: f32,
        guide_bldg_ratio: f32,
        touches_major: bool,
    }
    let mut vis = vec![0u8; gw * gh];
    let min_plot_cells = (110.0 / cell_area).round() as usize;
    let mut raw_plots: Vec<RawPlot> = Vec::new();
    for sy in 1..(gh - 1) {
        for sx in 1..(gw - 1) {
            let sidx = sy * gw + sx;
            if plot_mask[sidx] == 0 || vis[sidx] != 0 {
                continue;
            }
            let mut q = VecDeque::new();
            let mut comp = Vec::new();
            vis[sidx] = 1;
            q.push_back((sx, sy));
            let mut park_hits = 0usize;
            let mut cp_hits = 0usize;
            let mut bldg_sum = 0.0f32;
            let (mut sum_x, mut sum_z) = (0.0f32, 0.0f32);
            while let Some((cx, cy)) = q.pop_front() {
                comp.push((cx, cy));
                let idx = cy * gw + cx;
                let wp = px_to_world(cx as f32 + 0.5, cy as f32 + 0.5);
                sum_x += wp[0];
                sum_z += wp[1];
                if park_clean[idx] != 0 {
                    park_hits += 1;
                }
                if carpark_clean[idx] != 0 {
                    cp_hits += 1;
                }
                bldg_sum += bldg_density[idx];
                for (dx, dy) in [(1i32, 0), (-1, 0), (0, 1), (0, -1)] {
                    let nx = cx as i32 + dx;
                    let ny = cy as i32 + dy;
                    if nx >= 0 && nx < gw as i32 && ny >= 0 && ny < gh as i32 {
                        let ni = ny as usize * gw + nx as usize;
                        if plot_mask[ni] != 0 && vis[ni] == 0 {
                            vis[ni] = 1;
                            q.push_back((nx as usize, ny as usize));
                        }
                    }
                }
            }
            if comp.len() < min_plot_cells {
                continue;
            }
            let area_m2 = comp.len() as f32 * cell_area;
            let pcx = sum_x / comp.len() as f32;
            let pcz = sum_z / comp.len() as f32;

            let mut single_mask = vec![0u8; gw * gh];
            for &(cx, cy) in &comp {
                single_mask[cy * gw + cx] = 1;
            }
            let polys = extract_mask_polygons(&single_mask, gw, gh, min_plot_cells, 1.8, &px_to_world);
            let Some((mut poly, _)) = polys.into_iter().next() else {
                continue;
            };
            if signed_poly_area(&poly) < 0.0 {
                poly.reverse();
            }
            let touches_major = poly.iter().any(|p| edge_road_info(p[0], p[1]).1);
            let comp_n = comp.len() as f32;
            raw_plots.push(RawPlot {
                pts: poly,
                comp,
                cx: pcx,
                cz: pcz,
                area_m2,
                park_ratio: park_hits as f32 / comp_n,
                carpark_ratio: cp_hits as f32 / comp_n,
                guide_bldg_ratio: bldg_sum / comp_n,
                touches_major,
            });
        }
    }

    raw_plots.sort_by(|a, b| {
        let ra = ((a.cz + play_h) / 35.0) as i32;
        let rb = ((b.cz + play_h) / 35.0) as i32;
        ra.cmp(&rb)
            .then_with(|| a.cx.partial_cmp(&b.cx).unwrap_or(std::cmp::Ordering::Equal))
    });

    // 5. PER-PLOT PACKING (Plot Type + Layout Style + Per-Plot Scale + Target Building Count!)
    let guide_inf = if has_guide { opts.guide_influence.clamp(0.0, 1.0) } else { 0.0 };
    let fill = opts.plot_fill.clamp(0.15, 1.0);
    let half_lw = play_w * 0.5;
    let half_lh = play_h * 0.5;

    let mut town_auto_carparks = 0usize;

    for (plot_idx, rp) in raw_plots.iter().enumerate() {
        let plot_id = plot_idx + 1;
        let ov = find_plot_override(&opts.plot_overrides, rp.cx, rp.cz, &rp.pts);

        // Collect any real OSM buildings falling inside this Plot for tag-driven typing & MatchOsm layout!
        let mut osm_bldgs_in_plot: Vec<(Vec<[f32; 2]>, [f32; 2], f32, &str, &str, &str)> = Vec::new();
        let mut osm_has_religious = false;
        let mut osm_has_industrial = false;
        let mut osm_has_commercial = false;
        let mut osm_has_residential = false;
        if let Some(osm) = osm_opt {
            for z in &osm.zones {
                if z.pts.len() >= 3 {
                    let c0 = osm.to_world(z.pts[0][0], z.pts[0][1]);
                    let cm = osm.to_world(z.pts[z.pts.len() / 2][0], z.pts[z.pts.len() / 2][1]);
                    if point_in_poly(c0[0], c0[1], &rp.pts) || point_in_poly(cm[0], cm[1], &rp.pts) {
                        match z.kind {
                            "religious" => osm_has_religious = true,
                            "industrial" => osm_has_industrial = true,
                            "commercial" => osm_has_commercial = true,
                            "residential" => osm_has_residential = true,
                            _ => {}
                        }
                    }
                }
            }
            for b in &osm.buildings {
                let c = osm.to_world(b.cx, b.cz);
                if point_in_poly(c[0], c[1], &rp.pts) {
                    let wpts: Vec<[f32; 2]> = b.pts.iter().map(|p| osm.to_world(p[0], p[1])).collect();
                    osm_bldgs_in_plot.push((wpts, c, b.area_m2, &b.tag_building, &b.tag_shop, &b.tag_amenity));
                }
            }
        }

        // Detect waterfront / quayside plots either directly abutting water OR facing water across a quayside road (<= 15m)
        let water_reach = (15.0f32 / (play_w / gw as f32).max(0.25)).round().clamp(6.0, 22.0) as i32;
        let mut water_edge_hits = 0usize;
        for p in &rp.pts {
            let (gx, gy) = world_to_px(p[0], p[1]);
            let mut hit = false;
            'wscan: for dy in (-water_reach..=water_reach).step_by(2) {
                let ny = gy + dy;
                if ny < 0 || ny >= gh as i32 {
                    continue;
                }
                for dx in (-water_reach..=water_reach).step_by(2) {
                    let nx = gx + dx;
                    if nx >= 0 && nx < gw as i32 && water_clean[ny as usize * gw + nx as usize] != 0 {
                        hit = true;
                        break 'wscan;
                    }
                }
            }
            if hit {
                water_edge_hits += 1;
            }
        }
        let touches_water = water_edge_hits >= 2 || (water_edge_hits >= 1 && rp.pts.len() <= 6);

        let raw_type = ov.map(|o| o.plot_type).unwrap_or(PlotType::Auto);
        let eff_type = if raw_type == PlotType::Auto {
            if osm_opt.is_some() {
                let n_church = osm_bldgs_in_plot
                    .iter()
                    .filter(|x| {
                        matches!(x.3, "church" | "chapel" | "cathedral")
                            || x.5 == "place_of_worship"
                    })
                    .count();
                let is_church_plot = (n_church > 0 && osm_bldgs_in_plot.len() <= 5)
                    || (osm_has_religious && osm_bldgs_in_plot.len() <= 4);
                let has_fuel = osm_bldgs_in_plot.iter().any(|x| x.5 == "fuel") && osm_bldgs_in_plot.len() <= 4;
                let n_ind = osm_bldgs_in_plot
                    .iter()
                    .filter(|x| matches!(x.3, "industrial" | "warehouse" | "factory" | "hangar" | "barn" | "shed"))
                    .count();
                let n_apt = osm_bldgs_in_plot
                    .iter()
                    .filter(|x| matches!(x.3, "apartments" | "flats" | "dormitory"))
                    .count();
                let n_comm = osm_bldgs_in_plot
                    .iter()
                    .filter(|x| {
                        !x.4.is_empty()
                            || matches!(x.3, "commercial" | "retail" | "supermarket" | "office" | "hotel")
                            || matches!(x.5, "pub" | "restaurant" | "cafe" | "fast_food" | "bank" | "pharmacy")
                    })
                    .count();
                let n_terrace = osm_bldgs_in_plot.iter().filter(|x| x.3 == "terrace").count();
                let n_house = osm_bldgs_in_plot
                    .iter()
                    .filter(|x| matches!(x.3, "house" | "detached" | "semidetached_house" | "bungalow" | "residential"))
                    .count();

                // Detect compact traffic roundabouts / median islands (small, surrounded by roads, zero OSM buildings!)
                let road_perim_hits = rp.pts.iter().filter(|p| edge_road_info(p[0], p[1]).0).count();
                let is_roundabout_island = rp.area_m2 < 520.0
                    && osm_bldgs_in_plot.is_empty()
                    && road_perim_hits * 4 >= rp.pts.len() * 3;

                if is_roundabout_island {
                    PlotType::CommonPark
                } else if is_church_plot {
                    PlotType::CivicReligious
                } else if has_fuel {
                    PlotType::ForecourtTransit
                } else if opts.extract_parks && rp.park_ratio >= 0.40 && osm_bldgs_in_plot.len() <= 2 {
                    PlotType::CommonPark
                } else if touches_water && rp.park_ratio < 0.40 {
                    PlotType::WaterfrontDock
                } else if rp.carpark_ratio >= 0.36 && osm_bldgs_in_plot.len() <= 1 {
                    PlotType::CarPark
                } else if osm_has_industrial || (n_ind >= 2 && n_ind * 2 >= osm_bldgs_in_plot.len()) {
                    PlotType::Industrial
                } else if n_apt >= 2 && n_apt * 2 >= osm_bldgs_in_plot.len() {
                    PlotType::Apartments
                } else if osm_has_commercial || n_comm >= 2 || (rp.touches_major && n_house == 0 && n_terrace == 0) {
                    PlotType::Commercial
                } else if n_terrace > 0 {
                    PlotType::ResidentialTerrace
                } else if n_house > 0 || osm_has_residential {
                    PlotType::ResidentialSuburban
                } else {
                    infer_auto_plot_type(rp.area_m2, rp.park_ratio, rp.guide_bldg_ratio, rp.touches_major, plot_idx, opts.extract_parks)
                }
            } else if touches_water && rp.park_ratio < 0.40 {
                PlotType::WaterfrontDock
            } else {
                infer_auto_plot_type(rp.area_m2, rp.park_ratio, rp.guide_bldg_ratio, rp.touches_major, plot_idx, opts.extract_parks)
            }
        } else {
            raw_type
        };

        let raw_layout = ov.map(|o| o.layout).unwrap_or(PlotLayout::Auto);
        let eff_layout = if raw_layout == PlotLayout::Auto {
            if raw_type == PlotType::Auto {
                if eff_type == PlotType::CivicReligious && osm_bldgs_in_plot.len() <= 2 {
                    PlotLayout::CentralLandmark
                } else {
                    PlotLayout::Auto
                }
            } else {
                eff_type.default_layout()
            }
        } else {
            raw_layout
        };

        let eff_scale = ov.and_then(|o| o.building_scale).unwrap_or(opts.building_scale).clamp(0.45, 2.2);
        let target_count = ov.and_then(|o| o.target_count);
        let explicit_setback = ov.and_then(|o| o.setback_m);

        // Build local plot cell mask for crisp zero-overhang fits & courtyard carving
        let mut plot_cell_mask = vec![0u8; gw * gh];
        let (mut min_px, mut max_px, mut min_py, mut max_py) = (gw, 0usize, gh, 0usize);
        for &(cx, cy) in &rp.comp {
            plot_cell_mask[cy * gw + cx] = 1;
            min_px = min_px.min(cx);
            max_px = max_px.max(cx);
            min_py = min_py.min(cy);
            max_py = max_py.max(cy);
        }

        let obb_fits_plot = |obb: &Obb2D| -> bool {
            let c = obb.corners();
            let tests = [
                c[0],
                c[1],
                c[2],
                c[3],
                [(c[0][0] + c[1][0]) * 0.5, (c[0][1] + c[1][1]) * 0.5],
                [(c[1][0] + c[2][0]) * 0.5, (c[1][1] + c[2][1]) * 0.5],
                [(c[2][0] + c[3][0]) * 0.5, (c[2][1] + c[3][1]) * 0.5],
                [(c[3][0] + c[0][0]) * 0.5, (c[3][1] + c[0][1]) * 0.5],
                [obb.cx, obb.cz],
            ];
            for p in tests {
                if !point_in_poly(p[0], p[1], &rp.pts) {
                    return false;
                }
                let (gx, gy) = world_to_px(p[0], p[1]);
                if gx < 0 || gy < 0 || gx >= gw as i32 || gy >= gh as i32 {
                    return false;
                }
                if plot_cell_mask[gy as usize * gw + gx as usize] == 0 {
                    return false;
                }
            }
            true
        };

        let sample_obb_guide = |obb: &Obb2D| -> f32 {
            let c = obb.corners();
            let mut sum = sample_guide_bldg(obb.cx, obb.cz) * 2.0;
            for p in c {
                sum += sample_guide_bldg((p[0] + obb.cx) * 0.5, (p[1] + obb.cz) * 0.5);
            }
            sum / 6.0
        };
        let obb_on_open_park_or_cp = |obb: &Obb2D| -> bool {
            let c = obb.corners();
            let pts = [[obb.cx, obb.cz], c[0], c[1], c[2], c[3]];
            let mut hits = 0usize;
            for p in pts {
                let (gx, gy) = world_to_px(p[0], p[1]);
                if gx >= 0 && gy >= 0 && gx < gw as i32 && gy < gh as i32 {
                    let idx = gy as usize * gw + gx as usize;
                    if park_clean[idx] != 0 || carpark_clean[idx] != 0 {
                        hits += 1;
                    }
                }
            }
            hits >= 3
        };

        // Building footprint dimensions driven strictly by THIS Plot's `eff_scale` + `eff_type` (1:1 real-world meter scale)!
        let type_size_mul = match eff_type {
            PlotType::Industrial => 1.35,
            PlotType::WaterfrontDock => 1.22,
            PlotType::Apartments | PlotType::CivicReligious => 1.25,
            PlotType::ResidentialSuburban | PlotType::GatedCommunity => 1.05,
            PlotType::ResidentialTerrace | PlotType::ResidentialSemi => 0.92,
            PlotType::CarPark | PlotType::CommonPark => 0.68,
            _ => 1.08,
        };
        let eff_s = (eff_scale * type_size_mul).clamp(0.55, 2.35);
        let base_w_cells = (4.0 * eff_s).round().clamp(3.0, 9.0) as i32;
        let base_d_cells = (3.2 * eff_s).round().clamp(3.0, 6.0) as i32;

        let min_gap = match (eff_type, eff_layout) {
            (PlotType::ResidentialSuburban, _) => (5.2 + 1.2 * eff_s).clamp(4.8, 8.5),
            (PlotType::Industrial, _) => (5.5 + 1.2 * eff_s).clamp(5.0, 9.0),
            (_, PlotLayout::PerimeterBlock) => (1.2 + 0.35 * eff_s).clamp(1.2, 2.4),
            (_, PlotLayout::Scattered) => (4.5 + 1.4 * eff_s).clamp(4.0, 8.0),
            (_, PlotLayout::DeepInterior) => (4.2 + 1.0 * eff_s).clamp(3.8, 7.2),
            (_, PlotLayout::CentralLandmark) => (6.0 + 1.5 * eff_s).clamp(5.5, 9.5),
            _ => (2.4 + 0.8 * eff_s).clamp(2.2, 4.5),
        };

        // Collect & sort Plot edges
        struct PlotEdge {
            a: [f32; 2],
            b: [f32; 2],
            len: f32,
            tx: f32,
            tz: f32,
            nx: f32,
            nz: f32,
            ux: [f32; 2],
            uz: [f32; 2],
            angle: f32,
            faces_road: bool,
            faces_major: bool,
            is_frame_edge: bool,
        }
        let mut edges = Vec::new();
        for i in 0..rp.pts.len() {
            let a = rp.pts[i];
            let b = rp.pts[(i + 1) % rp.pts.len()];
            let len = (b[0] - a[0]).hypot(b[1] - a[1]);
            if len < 6.5 {
                continue;
            }
            let tx = (b[0] - a[0]) / len;
            let tz = (b[1] - a[1]) / len;
            let mut nx = -tz;
            let mut nz = tx;
            let mx = (a[0] + b[0]) * 0.5;
            let mz = (a[1] + b[1]) * 0.5;
            if !point_in_poly(mx + nx * 2.2, mz + nz * 2.2, &rp.pts) {
                nx = -nx;
                nz = -nz;
            }
            let (ux, uz) = if (nx * (-tz) + nz * tx) >= 0.0 {
                ([tx, tz], [-tz, tx])
            } else {
                ([-tx, -tz], [tz, -tx])
            };
            let angle = (-ux[1]).atan2(ux[0]);
            let (faces_road, faces_major) = edge_road_info(mx, mz);
            let is_frame_edge = (a[0].abs() >= half_lw - 5.0 && b[0].abs() >= half_lw - 5.0)
                || (a[1].abs() >= half_lh - 5.0 && b[1].abs() >= half_lh - 5.0);
            edges.push(PlotEdge {
                a,
                b,
                len,
                tx,
                tz,
                nx,
                nz,
                ux,
                uz,
                angle,
                faces_road,
                faces_major,
                is_frame_edge,
            });
        }
        edges.sort_by(|x, y| {
            let sx = x.len + if x.faces_major { 45.0 } else if x.faces_road { 25.0 } else { -20.0 };
            let sy = y.len + if y.faces_major { 45.0 } else if y.faces_road { 25.0 } else { -20.0 };
            sy.partial_cmp(&sx).unwrap_or(std::cmp::Ordering::Equal)
        });

        let primary_ux = edges.first().map(|e| e.ux).unwrap_or([1.0, 0.0]);
        let primary_uz = [-primary_ux[1], primary_ux[0]];
        let primary_ang = (-primary_ux[1]).atan2(primary_ux[0]);

        // Helper: generate perimeter/setback edge candidates at a given setback depth
        let mut candidates: Vec<CandidateSlot> = Vec::new();
        let allow_buildings = opts.extract_buildings && target_count != Some(0);

        if allow_buildings {
            // 0) Exact OSM Footprint Fitting (`PlotLayout::MatchOsm`) — aligns clean 3m WFC buildings directly onto real OSM buildings!
            if eff_layout == PlotLayout::MatchOsm && !osm_bldgs_in_plot.is_empty() {
                for (bi, (wpts, c, area, _, _, _)) in osm_bldgs_in_plot.iter().enumerate() {
                    if wpts.len() < 3 || *area < 18.0 {
                        continue;
                    }
                    // Find longest wall of the real OSM polygon for exact architectural alignment!
                    let mut best_l = 0.0f32;
                    let mut ux = primary_ux;
                    for k in 0..wpts.len() {
                        let a = wpts[k];
                        let b = wpts[(k + 1) % wpts.len()];
                        let dx = b[0] - a[0];
                        let dz = b[1] - a[1];
                        let l = dx.hypot(dz);
                        if l > best_l {
                            best_l = l;
                            ux = [dx / l.max(1e-4), dz / l.max(1e-4)];
                        }
                    }
                    let uz = [-ux[1], ux[0]];
                    let (mut u0, mut u1, mut v0, mut v1) = (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
                    for p in wpts {
                        let rx = p[0] - c[0];
                        let rz = p[1] - c[1];
                        let pu = rx * ux[0] + rz * ux[1];
                        let pv = rx * uz[0] + rz * uz[1];
                        u0 = u0.min(pu);
                        u1 = u1.max(pu);
                        v0 = v0.min(pv);
                        v1 = v1.max(pv);
                    }
                    let w_cells = (((u1 - u0) * eff_scale) / CELL_SIZE).round().clamp(2.0, 9.0) as i32;
                    let d_cells = (((v1 - v0) * eff_scale) / CELL_SIZE).round().clamp(2.0, 6.0) as i32;
                    let obb = Obb2D::from_center_axes(
                        c[0],
                        c[1],
                        w_cells as f32 * CELL_SIZE,
                        d_cells as f32 * CELL_SIZE,
                        ux,
                        uz,
                    );
                    if obb_fits_plot(&obb) {
                        let angle = (-ux[1]).atan2(ux[0]);
                        let h = hash_u32((plot_id as u32).wrapping_mul(112233) ^ bi as u32);
                        candidates.push(CandidateSlot {
                            obb,
                            w_cells,
                            d_cells,
                            angle,
                            score: 0.72 + (area.min(400.0) / 1400.0),
                            is_central: false,
                            hash: h,
                        });
                    }
                }
            }

            // A) Edge-Based Layouts (Auto, RoadAdjacent, PerimeterBlock, SetBack, CourtyardCluster)
            if matches!(
                eff_layout,
                PlotLayout::Auto
                    | PlotLayout::RoadAdjacent
                    | PlotLayout::PerimeterBlock
                    | PlotLayout::SetBack
                    | PlotLayout::CourtyardCluster
            ) {
                for (e_idx, edge) in edges.iter().enumerate() {
                    // NEVER pack fake buildings along the artificial green Level Boundary crop frame!
                    if edge.is_frame_edge && !edge.faces_road {
                        continue;
                    }

                    // Determine setback for this edge:
                    // In Auto (Guide-Driven), check if guide map has buildings snapped to the road OR set further back!
                    let base_setback = if let Some(sb) = explicit_setback {
                        sb.clamp(0.4, 22.0)
                    } else {
                        match eff_layout {
                            PlotLayout::RoadAdjacent | PlotLayout::PerimeterBlock => 0.65,
                            PlotLayout::SetBack => (5.8 + 1.2 * eff_s).clamp(4.5, 10.0),
                            PlotLayout::CourtyardCluster => 2.2,
                            PlotLayout::Auto => {
                                // Compare guide building density near road (0..6m) vs further back (7..15m)!
                                let mut near_sum = 0.0f32;
                                let mut deep_sum = 0.0f32;
                                let mut samples = 0usize;
                                let mut t = 4.0f32;
                                while t < edge.len - 4.0 {
                                    let bx = edge.a[0] + edge.tx * t;
                                    let bz = edge.a[1] + edge.tz * t;
                                    near_sum += sample_guide_bldg(bx + edge.nx * 3.5, bz + edge.nz * 3.5);
                                    deep_sum += sample_guide_bldg(bx + edge.nx * 10.5, bz + edge.nz * 10.5);
                                    samples += 1;
                                    t += 6.0;
                                }
                                if samples > 0 && guide_inf > 0.25 && deep_sum > near_sum * 1.45 + 0.12 {
                                    6.5 // Guide shows buildings set further back inside plot!
                                } else {
                                    0.65 // Snap right along the road!
                                }
                            }
                            _ => 0.65,
                        }
                    };

                    let mut s = 1.4f32;
                    let mut slot_idx = 0u32;
                    let mut run_m = 0.0f32;
                    while s + 6.0 <= edge.len - 1.2 {
                        let h = hash_u32(
                            (plot_id as u32).wrapping_mul(374761)
                                ^ (e_idx as u32).wrapping_mul(668265)
                                ^ slot_idx.wrapping_mul(22468225),
                        );
                        slot_idx += 1;

                        let w_var: i32 = match h % 5 {
                            0 => -1,
                            4 => 1,
                            _ => 0,
                        };
                        let mut w_cells = (base_w_cells + w_var).clamp(2, 9);
                        let rem_m = edge.len - 1.2 - s;
                        while w_cells > 2 && (w_cells as f32 * CELL_SIZE) > rem_m {
                            w_cells -= 1;
                        }
                        let w_m = w_cells as f32 * CELL_SIZE;
                        if w_m > rem_m + 0.1 {
                            break;
                        }

                        // Leave driveway access gap on long street runs
                        let drive_every = if eff_layout == PlotLayout::PerimeterBlock { 44.0 } else { 36.0 };
                        if edge.faces_road && rp.area_m2 >= 950.0 && run_m >= drive_every && s + w_m + 8.5 < edge.len {
                            s += (4.8 + eff_s * 1.0).min(7.0);
                            run_m = 0.0;
                            continue;
                        }

                        let d_var: i32 = if (h >> 4) % 4 == 0 { 1 } else { 0 };
                        let max_d_cells = (base_d_cells + d_var).clamp(2, 6);

                        // In Auto mode, test both road-snapped AND slightly set-back depths so buildings can sit back where the map shows them!
                        let try_setbacks: &[f32] = if eff_layout == PlotLayout::Auto && explicit_setback.is_none() && guide_inf > 0.25 {
                            &[base_setback, (base_setback + 6.5).min(13.0)]
                        } else {
                            &[base_setback]
                        };

                        let mut best_for_slot: Option<CandidateSlot> = None;
                        for &sb in try_setbacks {
                            for d_cells in (2..=max_d_cells).rev() {
                                let d_m = d_cells as f32 * CELL_SIZE;
                                let center_along = s + w_m * 0.5;
                                let cx = edge.a[0] + edge.tx * center_along + edge.nx * (sb + d_m * 0.5);
                                let cz = edge.a[1] + edge.tz * center_along + edge.nz * (sb + d_m * 0.5);
                                // Keep CourtyardCluster clear of the central courtyard oasis
                                if eff_layout == PlotLayout::CourtyardCluster {
                                    let oasis_r = (rp.area_m2.sqrt() * 0.20).clamp(5.5, 13.0);
                                    if (cx - rp.cx).hypot(cz - rp.cz) < oasis_r + d_m * 0.35 {
                                        continue;
                                    }
                                }
                                let obb = Obb2D::from_center_axes(cx, cz, w_m, d_m, edge.ux, edge.uz);
                                if !obb_fits_plot(&obb) {
                                    continue;
                                }
                                let g_bldg = sample_obb_guide(&obb);
                                // Don't drop buildings over explicit OSM parks or car parks unless a real building sits there!
                                if eff_layout == PlotLayout::Auto && guide_inf > 0.25 && obb_on_open_park_or_cp(&obb) && g_bldg < 0.22 {
                                    continue;
                                }
                                let road_bonus: f32 = if edge.faces_major { 0.14 } else if edge.faces_road { 0.08 } else { -0.10 };
                                let base_prior = (0.62_f32 + road_bonus).clamp(0.25, 0.90);
                                let g_score = (0.12 + g_bldg * 1.42).min(1.0);
                                let score = base_prior * (1.0 - guide_inf) + g_score * guide_inf;
                                let cand = CandidateSlot {
                                    obb,
                                    w_cells,
                                    d_cells,
                                    angle: edge.angle,
                                    score,
                                    is_central: false,
                                    hash: h,
                                };
                                if best_for_slot.as_ref().map(|b| cand.score > b.score + 0.04).unwrap_or(true) {
                                    best_for_slot = Some(cand);
                                }
                                break; // largest fitting depth for this setback
                            }
                        }

                        if let Some(cand) = best_for_slot {
                            candidates.push(cand);
                            s += w_m + min_gap;
                            run_m += w_m + min_gap;
                        } else {
                            s += 3.0;
                        }
                    }
                }
            }

            // B) Interior / Set-Back / Landmark / Scattered Candidate Sampling!
            // Also runs in `Auto` mode for spacious plots so buildings visibly deeper inside a plot populate too!
            let want_interior = matches!(
                eff_layout,
                PlotLayout::DeepInterior
                    | PlotLayout::CentralLandmark
                    | PlotLayout::Scattered
                    | PlotLayout::Auto
            );
            if want_interior {
                let b_w_m = base_w_cells as f32 * CELL_SIZE;
                let b_d_m = base_d_cells as f32 * CELL_SIZE;
                let min_road_dist = explicit_setback.unwrap_or(match eff_layout {
                    PlotLayout::DeepInterior => 9.0,
                    PlotLayout::CentralLandmark => 5.0,
                    PlotLayout::Scattered => 3.5,
                    _ => 7.5,
                });

                // 1) Hero Center Candidate (always tested for CentralLandmark & large Auto/DeepInterior plots)
                {
                    let h = hash_u32((plot_id as u32).wrapping_mul(918273));
                    let lw = (base_w_cells + if eff_layout == PlotLayout::CentralLandmark { 1 } else { 0 }).clamp(2, 9);
                    let ld = base_d_cells.clamp(2, 6);
                    let obb = Obb2D::from_center_axes(
                        rp.cx,
                        rp.cz,
                        lw as f32 * CELL_SIZE,
                        ld as f32 * CELL_SIZE,
                        primary_ux,
                        primary_uz,
                    );
                    if obb_fits_plot(&obb) {
                        let g_bldg = sample_obb_guide(&obb);
                        if eff_layout == PlotLayout::Auto && guide_inf > 0.25 && (obb_on_open_park_or_cp(&obb) || g_bldg < 0.25) {
                            // Leave open park/courtyard center clear unless CentralLandmark or real guide building mass!
                        } else {
                            let score = if eff_layout == PlotLayout::CentralLandmark {
                                0.95
                            } else {
                                0.30 * (1.0 - guide_inf) + (0.08 + g_bldg * 1.45).min(1.0) * guide_inf
                            };
                            candidates.push(CandidateSlot {
                                obb,
                                w_cells: lw,
                                d_cells: ld,
                                angle: primary_ang,
                                score,
                                is_central: true,
                                hash: h,
                            });
                        }
                    }
                }

                // 2) Interior Candidates:
                // When OSM vector buildings are present in `Auto` layout, align interior buildings DIRECTLY to real
                // interior OSM landmarks/warehouses/churches (scaled cleanly by `eff_scale`) instead of a rigid grid!
                if eff_layout == PlotLayout::Auto && osm_opt.is_some() && !osm_bldgs_in_plot.is_empty() {
                    for (bi, (wpts, c, area, _, _, _)) in osm_bldgs_in_plot.iter().enumerate() {
                        if wpts.len() < 3 || *area < 36.0 {
                            continue;
                        }
                        let mut d_road = f32::INFINITY;
                        for r in &roads {
                            for k in 1..r.pts.len() {
                                let d = pt_seg_dist(c[0], c[1], r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1])
                                    - (r.width_m * 0.5 + sw_inset);
                                if d < d_road {
                                    d_road = d;
                                }
                            }
                        }
                        if d_road < 5.5 {
                            continue; // Road-frontage buildings are already handled smoothly by Phase A!
                        }
                        let mut best_l = 0.0f32;
                        let mut ux = primary_ux;
                        for k in 0..wpts.len() {
                            let a = wpts[k];
                            let b = wpts[(k + 1) % wpts.len()];
                            let dx = b[0] - a[0];
                            let dz = b[1] - a[1];
                            let l = dx.hypot(dz);
                            if l > best_l {
                                best_l = l;
                                ux = [dx / l.max(1e-4), dz / l.max(1e-4)];
                            }
                        }
                        let uz = [-ux[1], ux[0]];
                        let (mut u0, mut u1, mut v0, mut v1) = (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
                        for p in wpts {
                            let rx = p[0] - c[0];
                            let rz = p[1] - c[1];
                            let pu = rx * ux[0] + rz * ux[1];
                            let pv = rx * uz[0] + rz * uz[1];
                            u0 = u0.min(pu);
                            u1 = u1.max(pu);
                            v0 = v0.min(pv);
                            v1 = v1.max(pv);
                        }
                        let w_cells = (((u1 - u0) * eff_scale) / CELL_SIZE).round().clamp(2.0, 9.0) as i32;
                        let d_cells = (((v1 - v0) * eff_scale) / CELL_SIZE).round().clamp(2.0, 6.0) as i32;
                        let obb = Obb2D::from_center_axes(
                            c[0],
                            c[1],
                            w_cells as f32 * CELL_SIZE,
                            d_cells as f32 * CELL_SIZE,
                            ux,
                            uz,
                        );
                        if obb_fits_plot(&obb) {
                            let angle = (-ux[1]).atan2(ux[0]);
                            let h = hash_u32((plot_id as u32).wrapping_mul(551177) ^ bi as u32);
                            candidates.push(CandidateSlot {
                                obb,
                                w_cells,
                                d_cells,
                                angle,
                                score: (0.64 + (area.min(600.0) / 1800.0)).min(0.96),
                                is_central: *area >= 180.0,
                                hash: h,
                            });
                        }
                    }
                } else if eff_layout != PlotLayout::CentralLandmark || target_count.unwrap_or(1) > 1 {
                    let step_x = (b_w_m + min_gap).max(7.5);
                    let step_z = (b_d_m + min_gap).max(7.5);
                    let p0 = px_to_world(min_px as f32, min_py as f32);
                    let p1 = px_to_world(max_px as f32 + 1.0, max_py as f32 + 1.0);
                    let mut iz = 0u32;
                    let mut wz = p0[1] + step_z * 0.5;
                    while wz <= p1[1] - step_z * 0.25 {
                        let mut ix = 0u32;
                        let mut wx = p0[0] + step_x * 0.5;
                        while wx <= p1[0] - step_x * 0.25 {
                            let h = hash_u32(
                                (plot_id as u32).wrapping_mul(19349663)
                                    ^ ix.wrapping_mul(73856093)
                                    ^ iz.wrapping_mul(83492791),
                            );
                            // Gentle organic jitter for Scattered layout
                            let jx = if eff_layout == PlotLayout::Scattered {
                                ((h & 255) as f32 / 255.0 - 0.5) * 4.5
                            } else {
                                0.0
                            };
                            let jz = if eff_layout == PlotLayout::Scattered {
                                (((h >> 8) & 255) as f32 / 255.0 - 0.5) * 4.5
                            } else {
                                0.0
                            };
                            let cx = wx + jx;
                            let cz = wz + jz;

                            // Enforce road setback clearance for DeepInterior / Set-Back interior candidates
                            let mut d_road = f32::INFINITY;
                            for r in &roads {
                                for k in 1..r.pts.len() {
                                    let d = pt_seg_dist(cx, cz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1])
                                        - (r.width_m * 0.5 + sw_inset);
                                    if d < d_road {
                                        d_road = d;
                                    }
                                }
                            }
                            if d_road >= min_road_dist - 1.5 {
                                let rot_jitter = if eff_layout == PlotLayout::Scattered {
                                    (((h >> 16) & 31) as f32 / 31.0 - 0.5) * 0.42
                                } else {
                                    0.0
                                };
                                let ang = primary_ang + rot_jitter;
                                let ux = [ang.cos(), -ang.sin()];
                                let uz = [-ux[1], ux[0]];
                                let obb = Obb2D::from_center_axes(cx, cz, b_w_m, b_d_m, ux, uz);
                                if obb_fits_plot(&obb) {
                                    let g_bldg = sample_obb_guide(&obb);
                                    // In Auto mode, ONLY add interior buildings where the guide map actually shows building mass!
                                    if eff_layout == PlotLayout::Auto && guide_inf > 0.2 && g_bldg < 0.24 {
                                        wx += step_x;
                                        ix += 1;
                                        continue;
                                    }
                                    let prior = match eff_layout {
                                        PlotLayout::DeepInterior => 0.64,
                                        PlotLayout::Scattered => 0.56,
                                        PlotLayout::CentralLandmark => 0.48,
                                        _ => 0.24,
                                    };
                                    let score = prior * (1.0 - guide_inf) + (0.06 + g_bldg * 1.48).min(1.0) * guide_inf;
                                    candidates.push(CandidateSlot {
                                        obb,
                                        w_cells: base_w_cells,
                                        d_cells: base_d_cells,
                                        angle: ang,
                                        score,
                                        is_central: true,
                                        hash: h,
                                    });
                                }
                            }
                            wx += step_x;
                            ix += 1;
                        }
                        wz += step_z;
                        iz += 1;
                    }
                }
            }
        }

        // Rank candidates by priority score (guide mass + road frontage prominence)
        candidates.sort_by(|a, b| b.score.partial_cmp(&a.score).unwrap_or(std::cmp::Ordering::Equal));

        // 1) Compute FULL non-overlapping capacity (`max_fit_at_scale`) — SCALE IS STRICTLY THE LIMITING FACTOR!
        let mut valid_non_overlap: Vec<CandidateSlot> = Vec::new();
        for c in candidates {
            if valid_non_overlap.iter().any(|o| c.obb.overlaps(&o.obb, min_gap)) {
                continue;
            }
            valid_non_overlap.push(c);
        }
        let max_fit_at_scale = valid_non_overlap.len();

        // 2) Decide how many buildings to actually pack inside this Plot:
        //    - If `target_count == Some(k)` -> strictly `min(k, max_fit_at_scale)`!
        //    - If `target_count == None` -> Auto based on `PlotType`, `PlotLayout`, `plot_fill`, and `guide_influence`!
        let selected: Vec<CandidateSlot> = if let Some(target_n) = target_count {
            let want = target_n.min(max_fit_at_scale);
            if want == 0 {
                Vec::new()
            } else if want >= valid_non_overlap.len() {
                valid_non_overlap
            } else {
                // Farthest-point / score-weighted pick so e.g. 3 buildings spread evenly instead of clumping!
                let mut pool = valid_non_overlap;
                let mut chosen = vec![pool.remove(0)];
                while chosen.len() < want && !pool.is_empty() {
                    let mut best_i = 0usize;
                    let mut best_val = f32::NEG_INFINITY;
                    for (i, cand) in pool.iter().enumerate() {
                        let min_d = chosen
                            .iter()
                            .map(|ch| (ch.obb.cx - cand.obb.cx).hypot(ch.obb.cz - cand.obb.cz))
                            .fold(f32::INFINITY, f32::min);
                        let val = cand.score * 1.4 + (min_d / 35.0).min(1.0) * 0.45;
                        if val > best_val {
                            best_val = val;
                            best_i = i;
                        }
                    }
                    chosen.push(pool.remove(best_i));
                }
                chosen
            }
        } else {
            // Auto count per PlotType & Layout!
            let auto_cap = match eff_type {
                PlotType::CommonPark => if rp.area_m2 >= 1800.0 { 1 } else { 0 },
                PlotType::CarPark => if rp.area_m2 >= 1600.0 { 1 } else { 0 },
                PlotType::CivicReligious => if rp.area_m2 >= 2400.0 { 2 } else { 1 },
                PlotType::ForecourtTransit => 2,
                _ => match eff_layout {
                    PlotLayout::CentralLandmark => 1,
                    _ => usize::MAX,
                },
            };
            let thresh = match eff_type {
                PlotType::CommonPark | PlotType::CarPark => 0.48,
                PlotType::CivicReligious => 0.25,
                PlotType::ResidentialTerrace | PlotType::ResidentialSemi | PlotType::Commercial => (1.0 - fill) * 0.68,
                _ => (1.0 - fill) * 0.74,
            };
            valid_non_overlap
                .into_iter()
                .filter(|c| c.score >= thresh || eff_layout == PlotLayout::CentralLandmark)
                .take(auto_cap)
                .collect()
        };

        let packed_count = selected.len();
        let mut placed_obbs = Vec::with_capacity(packed_count);
        for c in selected {
            let (btype, floors) = pick_building_for_plot(
                eff_type,
                c.w_cells as f32 * CELL_SIZE,
                c.d_cells as f32 * CELL_SIZE,
                c.is_central,
                c.hash,
            );
            placed_obbs.push(c.obb);
            preview.buildings.push(TraceGuideBuilding {
                plot_id,
                plot_type: eff_type,
                cx: c.obb.cx,
                cz: c.obb.cz,
                w_cells: c.w_cells,
                d_cells: c.d_cells,
                angle: c.angle,
                corners: c.obb.corners(),
                btype,
                floors,
            });
        }

        // 3) Exact Polygonal Cadastral Subdivision & Zone-Specific Carpark / Yard / Garden / Alley / Wall Generation!
        //    Respects real OSM carparks (`rp.carpark_ratio`) & keeps town centres rich with walled delivery yards,
        //    pedestrian courtyards, rear alleys, private gardens & industrial outdoor storage instead of endless carparks!
        if opts.extract_courtyards {
            if eff_type == PlotType::CommonPark {
                preview.zones.push(TraceGuideZone {
                    pts: rp.pts.clone(),
                    kind: "park",
                });
            } else if eff_type == PlotType::CarPark {
                preview.zones.push(TraceGuideZone {
                    pts: rp.pts.clone(),
                    kind: "carpark",
                });
            } else if placed_obbs.is_empty() {
                let fallback_kind = match eff_type {
                    PlotType::WaterfrontDock => "dock_apron",
                    PlotType::Industrial | PlotType::ForecourtTransit => "industrial_yard",
                    PlotType::Commercial | PlotType::Auto => "courtyard",
                    _ => "garden",
                };
                preview.zones.push(TraceGuideZone {
                    pts: rp.pts.clone(),
                    kind: fallback_kind,
                });
            } else {
                // Determine realistic bounded carpark allowance for THIS plot (prefer real OSM carparks first!)
                let has_osm_cp = rp.carpark_ratio >= 0.14;
                let (allow_cp_count, max_cp_area): (usize, f32) = if has_osm_cp {
                    (1, (rp.area_m2 * 0.30).clamp(180.0, 640.0))
                } else {
                    match eff_type {
                        PlotType::Commercial | PlotType::Auto => {
                            if rp.area_m2 >= 1150.0 && town_auto_carparks < 2 {
                                town_auto_carparks += 1;
                                (1, (rp.area_m2 * 0.20).clamp(170.0, 460.0))
                            } else {
                                (0, 0.0)
                            }
                        }
                        PlotType::Industrial => {
                            if rp.area_m2 >= 950.0 && town_auto_carparks < 3 {
                                town_auto_carparks += 1;
                                (1, (rp.area_m2 * 0.18).clamp(170.0, 420.0))
                            } else {
                                (0, 0.0)
                            }
                        }
                        PlotType::ForecourtTransit => (1, (rp.area_m2 * 0.28).clamp(165.0, 520.0)),
                        PlotType::Apartments => {
                            if rp.area_m2 >= 950.0 && town_auto_carparks < 3 {
                                town_auto_carparks += 1;
                                (1, (rp.area_m2 * 0.20).clamp(165.0, 440.0))
                            } else {
                                (0, 0.0)
                            }
                        }
                        _ => (0, 0.0),
                    }
                };

                let pt_blocked_plot = |wx: f32, wz: f32, pad: f32| -> bool {
                    let (gx, gy) = world_to_px(wx, wz);
                    if gx < 0 || gy < 0 || gx >= gw as i32 || gy >= gh as i32 {
                        return true;
                    }
                    if water_clean[gy as usize * gw + gx as usize] != 0 {
                        return true;
                    }
                    for r in &roads {
                        let hw = r.width_m * 0.5 + sw_inset + pad;
                        for k in 1..r.pts.len() {
                            if pt_seg_dist(wx, wz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]) < hw {
                                return true;
                            }
                        }
                    }
                    false
                };
                let pt_near_road = |wx: f32, wz: f32| -> bool { edge_road_info(wx, wz).0 };

                let subdiv = subdivide_plot_cadastral(
                    &rp.pts,
                    &placed_obbs,
                    eff_type,
                    hash_u32((plot_id as u32).wrapping_mul(7919) ^ (rp.area_m2 as u32)),
                    allow_cp_count,
                    max_cp_area,
                    &pt_blocked_plot,
                    &pt_near_road,
                );

                for (lpts, gt) in subdiv.lots {
                    let kind = match gt {
                        "carpark" => "carpark",
                        "concrete_yard" => "industrial_yard",
                        "dock_apron" => "dock_apron",
                        "grass_garden" => "garden",
                        _ => "courtyard",
                    };
                    preview.zones.push(TraceGuideZone { pts: lpts, kind });
                }
                for (p0, p1, w_m, gt) in subdiv.alleys {
                    preview.alleys.push(TraceGuideAlley { p0, p1, width_m: w_m, ground_type: gt });
                }
                for (p0, p1, wt) in subdiv.walls {
                    preview.walls.push(TraceGuideWall { p0, p1, wall_type: wt });
                }
            }
        }

        preview.plots.push(TraceGuidePlot {
            id: plot_id,
            pts: rp.pts.clone(),
            cx: rp.cx,
            cz: rp.cz,
            area_m2: rp.area_m2,
            plot_type: eff_type,
            layout: eff_layout,
            effective_scale: eff_scale,
            target_count,
            packed_count,
            max_fit_at_scale,
            has_override: ov.is_some(),
        });
    }

    preview.roads = roads;
    preview.compute_ms = t0.elapsed().as_secs_f32() * 1000.0;
    preview
}

pub fn extract_trace_guides(img: &RefImageData, opts: &VectorizeOptions) -> TraceGuidePreview {
    extract_trace_guides_with_roads(Some(img), None, opts)
}

// =========================================================================
// 7. MATERIALIZE AGREED PLOTS & ROAD-ALIGNED BUILDINGS -> EDITABLE 2D / 3D SCENE!
// =========================================================================

pub fn materialize_guides_to_scene(
    preview: &TraceGuidePreview,
    name: &str,
    _snap_buildings_to_roads: bool,
) -> (Scene, VectorizeStats) {
    let mut scene = Scene {
        name: name.to_string(),
        ..Default::default()
    };
    let mut stats = VectorizeStats {
        plots: preview.plots.len(),
        playable_w: preview.playable_w,
        playable_h: preview.playable_h,
        ..Default::default()
    };

    for z in &preview.zones {
        let (gt, uid) = match z.kind {
            "water" => {
                stats.water_zones += 1;
                ("water_canal", format!("tr_water_{}", stats.water_zones))
            }
            "park" | "garden" => {
                stats.park_zones += 1;
                ("grass_garden", format!("tr_park_{}", stats.park_zones))
            }
            "carpark" => {
                stats.courtyard_zones += 1;
                ("carpark", format!("tr_cp_{}", stats.courtyard_zones))
            }
            "dock_apron" => {
                stats.courtyard_zones += 1;
                ("dock_apron", format!("tr_dock_{}", stats.courtyard_zones))
            }
            "industrial_yard" => {
                stats.courtyard_zones += 1;
                ("concrete_yard", format!("tr_yard_{}", stats.courtyard_zones))
            }
            _ => {
                stats.courtyard_zones += 1;
                ("common_plaza", format!("tr_court_{}", stats.courtyard_zones))
            }
        };
        scene.strokes.push(Stroke {
            uid,
            kind: "poly".into(),
            closed: true,
            ground_type: gt.into(),
            width: None,
            points: Some(
                z.pts
                    .iter()
                    .map(|p| Pt2 {
                        x: (p[0] * 10.0).round() / 10.0,
                        z: (p[1] * 10.0).round() / 10.0,
                    })
                    .collect(),
            ),
            nodes: None,
            no_auto_wfc: false,
        });
    }

    for r in &preview.roads {
        stats.roads += 1;
        let gt = if r.is_major || r.width_m >= 5.2 {
            "road_tarmac"
        } else {
            "alley_lane"
        };
        scene.strokes.push(Stroke {
            uid: format!("tr_road_{}", stats.roads),
            kind: "poly".into(),
            closed: false,
            ground_type: gt.into(),
            width: Some((r.width_m * 10.0).round() / 10.0),
            points: Some(
                r.pts
                    .iter()
                    .map(|p| Pt2 {
                        x: (p[0] * 10.0).round() / 10.0,
                        z: (p[1] * 10.0).round() / 10.0,
                    })
                    .collect(),
            ),
            nodes: None,
            no_auto_wfc: false,
        });
    }

    for (ai, al) in preview.alleys.iter().enumerate() {
        scene.strokes.push(Stroke {
            uid: format!("tr_alley_{}", ai + 1),
            kind: "poly".into(),
            closed: false,
            ground_type: al.ground_type.into(),
            width: Some((al.width_m * 10.0).round() / 10.0),
            points: Some(vec![
                Pt2 { x: (al.p0[0] * 10.0).round() / 10.0, z: (al.p0[1] * 10.0).round() / 10.0 },
                Pt2 { x: (al.p1[0] * 10.0).round() / 10.0, z: (al.p1[1] * 10.0).round() / 10.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
    }

    for (wi, wl) in preview.walls.iter().enumerate() {
        scene.walls.push(WallStroke {
            uid: format!("tr_wall_{}", wi + 1),
            kind: "poly".into(),
            wall_type: wl.wall_type.into(),
            points: Some(vec![
                Pt2 { x: (wl.p0[0] * 10.0).round() / 10.0, z: (wl.p0[1] * 10.0).round() / 10.0 },
                Pt2 { x: (wl.p1[0] * 10.0).round() / 10.0, z: (wl.p1[1] * 10.0).round() / 10.0 },
            ]),
            nodes: None,
            panel_width: None,
        });
    }

    let mut used_cells: HashSet<(i32, i32)> = HashSet::new();
    for b in &preview.buildings {
        stats.buildings += 1;
        let bid = format!("tr_b_{}", stats.buildings);
        let ideal_gx0 = ((b.cx / CELL_SIZE) - b.w_cells as f32 * 0.5).round() as i32;
        let ideal_gz0 = ((b.cz / CELL_SIZE) - b.d_cells as f32 * 0.5).round() as i32;

        let mut chosen = None;
        'search: for ring in 0..=40i32 {
            for dz in -ring..=ring {
                for dx in -ring..=ring {
                    if ring > 0 && dx.abs() != ring && dz.abs() != ring {
                        continue;
                    }
                    let gx0 = ideal_gx0 + dx;
                    let gz0 = ideal_gz0 + dz;
                    let mut ok = true;
                    'cells: for lz in 0..b.d_cells {
                        for lx in 0..b.w_cells {
                            if used_cells.contains(&(gx0 + lx, gz0 + lz)) {
                                ok = false;
                                break 'cells;
                            }
                        }
                    }
                    if ok {
                        chosen = Some((gx0, gz0));
                        break 'search;
                    }
                }
            }
        }
        let Some((gx0, gz0)) = chosen else {
            continue;
        };

        for lz in 0..b.d_cells {
            for lx in 0..b.w_cells {
                let gx = gx0 + lx;
                let gz = gz0 + lz;
                used_cells.insert((gx, gz));
                scene.cells.insert(
                    key_of(gx, gz),
                    CellData {
                        btype: b.btype.into(),
                        building_id: bid.clone(),
                        floors: Some(b.floors),
                        room_override: None,
                        floor_override: None,
                        cladding: None,
                        paint: None,
                        trim: None,
                        roof: None,
                        sign_text: None,
                        sign_tone: None,
                        door_overrides: None,
                    },
                );
                stats.bldg_cells += 1;
            }
        }

        let lcx = (gx0 as f32 + b.w_cells as f32 * 0.5) * CELL_SIZE;
        let lcz = (gz0 as f32 + b.d_cells as f32 * 0.5) * CELL_SIZE;
        scene.transforms.insert(
            bid,
            BuildingTransform {
                ox: ((b.cx - lcx) * 100.0).round() / 100.0,
                oy: 0.0,
                oz: ((b.cz - lcz) * 100.0).round() / 100.0,
                angle: (b.angle * 10000.0).round() / 10000.0,
            },
        );
    }

    (scene, stats)
}

pub fn simplify_scene_strokes(scene: &mut Scene, tol_m: f32) -> (usize, usize) {
    let mut before_pts = 0usize;
    let mut after_pts = 0usize;

    // 1. Extract open tarmac/alley road strokes and collapse doubled-up parallel lanes cleanly
    let mut non_road_strokes: Vec<Stroke> = Vec::new();
    let mut guide_roads: Vec<TraceGuideRoad> = Vec::new();
    let mut road_meta: Vec<(String, String)> = Vec::new();

    for st in scene.strokes.drain(..) {
        if let Some(pts) = &st.points {
            before_pts += pts.len();
        }
        let is_mergeable_road = !st.closed
            && (st.ground_type == "road_tarmac" || st.ground_type == "alley_lane")
            && st.points.as_ref().map(|p| p.len() >= 2).unwrap_or(false);
        if is_mergeable_road {
            let raw: Vec<[f32; 2]> = st
                .points
                .as_ref()
                .unwrap()
                .iter()
                .map(|p| [p.x, p.z])
                .collect();
            let w = st.width.unwrap_or(if st.ground_type == "road_tarmac" { 8.0 } else { 4.2 });
            guide_roads.push(TraceGuideRoad {
                pts: rdp_simplify(&raw, tol_m),
                width_m: w,
                is_major: st.ground_type == "road_tarmac",
                name: String::new(),
            });
            road_meta.push((st.uid, st.ground_type));
        } else {
            non_road_strokes.push(st);
        }
    }

    if !guide_roads.is_empty() {
        chain_degree2_roads(&mut guide_roads, tol_m.clamp(0.6, 3.0));
        merge_parallel_doubled_roads(&mut guide_roads, tol_m.clamp(0.6, 3.0));
        chain_degree2_roads(&mut guide_roads, tol_m.clamp(0.6, 3.0));
    }

    for st in &mut non_road_strokes {
        if let Some(pts) = &mut st.points {
            let raw: Vec<[f32; 2]> = pts.iter().map(|p| [p.x, p.z]).collect();
            let simp = if st.closed {
                rdp_simplify_closed(&raw, tol_m)
            } else {
                rdp_simplify(&raw, tol_m)
            };
            let min_keep = if st.closed { 3 } else { 2 };
            if simp.len() >= min_keep {
                *pts = simp
                    .into_iter()
                    .map(|p| Pt2 {
                        x: (p[0] * 10.0).round() / 10.0,
                        z: (p[1] * 10.0).round() / 10.0,
                    })
                    .collect();
            }
            after_pts += pts.len();
        }
    }

    scene.strokes = non_road_strokes;
    for (idx, gr) in guide_roads.into_iter().enumerate() {
        let gt = if gr.is_major { "road_tarmac" } else { "alley_lane" };
        let uid = road_meta
            .get(idx)
            .map(|m| m.0.clone())
            .unwrap_or_else(|| format!("rd_merged_{}", idx));
        let pts: Vec<Pt2> = gr
            .pts
            .into_iter()
            .map(|p| Pt2 {
                x: (p[0] * 10.0).round() / 10.0,
                z: (p[1] * 10.0).round() / 10.0,
            })
            .collect();
        after_pts += pts.len();
        scene.strokes.push(Stroke {
            uid,
            kind: "polyline".to_string(),
            closed: false,
            ground_type: gt.to_string(),
            width: Some((gr.width_m * 10.0).round() / 10.0),
            points: Some(pts),
            nodes: None,
            no_auto_wfc: false,
        });
    }
    (before_pts, after_pts)
}

/// Resample a 2D polyline to uniform `<= step` spacing with unit tangents at each sample.
fn resample_with_tangents(pts: &[[f32; 2]], step: f32) -> Vec<([f32; 2], [f32; 2])> {
    if pts.len() < 2 {
        return Vec::new();
    }
    let mut dense = vec![pts[0]];
    for i in 1..pts.len() {
        let a = pts[i - 1];
        let b = pts[i];
        let seg = (b[0] - a[0]).hypot(b[1] - a[1]);
        if seg < 0.05 {
            continue;
        }
        let n = ((seg / step).ceil() as usize).max(1);
        for k in 1..=n {
            let t = k as f32 / n as f32;
            dense.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
        }
    }
    if dense.len() < 2 {
        return Vec::new();
    }
    let mut out = Vec::with_capacity(dense.len());
    for i in 0..dense.len() {
        let p0 = dense[i.saturating_sub(1)];
        let p1 = dense[(i + 1).min(dense.len() - 1)];
        let dx = p1[0] - p0[0];
        let dz = p1[1] - p0[1];
        let l = dx.hypot(dz).max(1e-5);
        out.push((dense[i], [dx / l, dz / l]));
    }
    out
}


/// Closest point, distance, and unit tangent on polyline `poly` from query point `p`.
fn closest_on_polyline(p: [f32; 2], poly: &[[f32; 2]]) -> (f32, [f32; 2], [f32; 2]) {
    let mut best_d = f32::INFINITY;
    let mut best_q = p;
    let mut best_t = [1.0f32, 0.0];
    for i in 1..poly.len() {
        let a = poly[i - 1];
        let b = poly[i];
        let vx = b[0] - a[0];
        let vz = b[1] - a[1];
        let l2 = vx * vx + vz * vz;
        let l = l2.sqrt();
        if l < 1e-5 {
            continue;
        }
        let u = (((p[0] - a[0]) * vx + (p[1] - a[1]) * vz) / l2).clamp(0.0, 1.0);
        let q = [a[0] + vx * u, a[1] + vz * u];
        let d = (p[0] - q[0]).hypot(p[1] - q[1]);
        if d < best_d {
            best_d = d;
            best_q = q;
            best_t = [vx / l, vz / l];
        }
    }
    (best_d, best_q, best_t)
}

/// Chain consecutive collinear road chunks meeting at degree-2 junctions into single sleek splines.
fn chain_degree2_roads(raw_roads: &mut Vec<TraceGuideRoad>, simp_eps: f32) {
    let mut merged = true;
    while merged {
        merged = false;
        'm_outer: for i in 0..raw_roads.len() {
            for j in (i + 1)..raw_roads.len() {
                if raw_roads[i].is_major != raw_roads[j].is_major
                    || (raw_roads[i].width_m - raw_roads[j].width_m).abs() > 2.2
                {
                    continue;
                }
                let a0 = raw_roads[i].pts[0];
                let a1 = *raw_roads[i].pts.last().unwrap();
                let b0 = raw_roads[j].pts[0];
                let b1 = *raw_roads[j].pts.last().unwrap();
                let tol = 1.2f32;
                let pair = if (a1[0] - b0[0]).hypot(a1[1] - b0[1]) < tol {
                    Some((false, false, a1))
                } else if (a1[0] - b1[0]).hypot(a1[1] - b1[1]) < tol {
                    Some((false, true, a1))
                } else if (a0[0] - b0[0]).hypot(a0[1] - b0[1]) < tol {
                    Some((true, false, a0))
                } else if (a0[0] - b1[0]).hypot(a0[1] - b1[1]) < tol {
                    Some((true, true, a0))
                } else {
                    None
                };
                let Some((rev_a, rev_b, jpt)) = pair else {
                    continue;
                };
                let mut others = 0usize;
                for (k, rk) in raw_roads.iter().enumerate() {
                    if k == i || k == j {
                        continue;
                    }
                    for s in 1..rk.pts.len() {
                        if pt_seg_dist(jpt[0], jpt[1], rk.pts[s - 1][0], rk.pts[s - 1][1], rk.pts[s][0], rk.pts[s][1]) < 2.2 {
                            others += 1;
                            break;
                        }
                    }
                }
                if others > 0 {
                    continue;
                }
                let mut pa = raw_roads[i].pts.clone();
                if rev_a {
                    pa.reverse();
                }
                let mut pb = raw_roads[j].pts.clone();
                if rev_b {
                    pb.reverse();
                }
                // Check continuation angle so sharp hairpins don't fold back on themselves
                if pa.len() >= 2 && pb.len() >= 2 {
                    let da = [pa[pa.len() - 1][0] - pa[pa.len() - 2][0], pa[pa.len() - 1][1] - pa[pa.len() - 2][1]];
                    let db = [pb[1][0] - pb[0][0], pb[1][1] - pb[0][1]];
                    let la = da[0].hypot(da[1]).max(1e-5);
                    let lb = db[0].hypot(db[1]).max(1e-5);
                    let cos_t = (da[0] * db[0] + da[1] * db[1]) / (la * lb);
                    if cos_t < -0.35 {
                        continue;
                    }
                }
                pa.pop();
                pa.extend(pb);
                raw_roads[i].pts = rdp_simplify(&pa, simp_eps);
                raw_roads[i].width_m = raw_roads[i].width_m.max(raw_roads[j].width_m);
                if raw_roads[i].name.is_empty() && !raw_roads[j].name.is_empty() {
                    raw_roads[i].name = raw_roads[j].name.clone();
                }
                raw_roads.remove(j);
                merged = true;
                break 'm_outer;
            }
        }
    }
}

/// Merge doubled-up parallel road splines (OSM dual carriageways, split one-way lanes,
/// flared junction slip-roads, and short triangular turn-chords) into clean single roadways
/// while re-snapping side-street endpoints cleanly onto the merged centerline!
pub fn merge_parallel_doubled_roads(roads: &mut Vec<TraceGuideRoad>, simp_eps: f32) {
    if roads.len() < 2 {
        return;
    }

    // Helper: re-snap any road's endpoints that touched deleted/trimmed road `removed_pts` onto `host_pts`
    let resnap_attached = |roads: &mut [TraceGuideRoad], host_idx: usize, removed_pts: &[[f32; 2]]| {
        let host_pts = roads[host_idx].pts.clone();
        for (k, rk) in roads.iter_mut().enumerate() {
            if k == host_idx || rk.pts.len() < 2 {
                continue;
            }
            for end_is_start in [true, false] {
                let ep = if end_is_start { rk.pts[0] } else { *rk.pts.last().unwrap() };
                let (d_rem, _, _) = closest_on_polyline(ep, removed_pts);
                if d_rem < 5.5 {
                    let (d_host, q_host, _) = closest_on_polyline(ep, &host_pts);
                    if d_host > 0.35 && d_host < 17.0 {
                        if end_is_start {
                            rk.pts.insert(0, q_host);
                        } else {
                            rk.pts.push(q_host);
                        }
                    }
                }
            }
        }
    };

    // Pass 1: Iteratively merge full parallel twins & trim partial parallel forks/slip-lanes
    for _pass in 0..32 {
        let mut changed = false;
        let n = roads.len();

        // Check longer/wider roads as hosts first
        let mut order: Vec<usize> = (0..n).collect();
        order.sort_by(|&a, &b| {
            let sa = (if roads[a].is_major { 1000.0 } else { 0.0 }) + poly_length(&roads[a].pts) + roads[a].width_m * 8.0;
            let sb = (if roads[b].is_major { 1000.0 } else { 0.0 }) + poly_length(&roads[b].pts) + roads[b].width_m * 8.0;
            sb.partial_cmp(&sa).unwrap_or(std::cmp::Ordering::Equal)
        });

        'pair_loop: for oi in 0..order.len() {
            let hi = order[oi];
            if hi >= roads.len() {
                continue;
            }
            let len_a = poly_length(&roads[hi].pts);
            for oj in (oi + 1)..order.len() {
                let di = order[oj];
                if di >= roads.len() || di == hi {
                    continue;
                }
                let len_b = poly_length(&roads[di].pts);
                let same_name = !roads[hi].name.is_empty() && roads[hi].name == roads[di].name;
                // Separation threshold where sidewalks would collide or leave an unusable median sliver
                let extra_sep = if same_name { 8.8 } else { 5.8 };
                let max_sep = ((roads[hi].width_m + roads[di].width_m) * 0.5 + extra_sep).clamp(8.5, 16.5);

                let b_samps = resample_with_tangents(&roads[di].pts, 2.0);
                if b_samps.len() < 2 {
                    continue;
                }

                let mut flags = vec![false; b_samps.len()];
                let mut n_par = 0usize;
                let mut sep_sum = 0.0f32;
                for (k, &(bp, bt)) in b_samps.iter().enumerate() {
                    let (d, _, at) = closest_on_polyline(bp, &roads[hi].pts);
                    let cos_a = (bt[0] * at[0] + bt[1] * at[1]).abs();
                    let tight_sep = (roads[hi].width_m + roads[di].width_m) * 0.5 + 3.5;
                    let ang_ok = if d <= tight_sep { cos_a >= 0.68 } else { cos_a >= 0.76 };
                    if d <= max_sep && ang_ok {
                        flags[k] = true;
                        n_par += 1;
                        sep_sum += d;
                    }
                }
                let overlap_frac = n_par as f32 / b_samps.len() as f32;
                let avg_sep = if n_par > 0 { sep_sum / n_par as f32 } else { 0.0 };

                // Case A: Majority parallel twin (dual carriageway / split lane / parallel service hugger)
                let is_full_twin = overlap_frac >= 0.50
                    || (len_b < 28.0 && overlap_frac >= 0.38)
                    || (same_name && overlap_frac >= 0.32);

                if is_full_twin {
                    let host_w = roads[hi].width_m;
                    let donor_w = roads[di].width_m;
                    let donor_pts = roads[di].pts.clone();

                    // Shift overlapping stretch of host smoothly toward the weighted median centerline
                    let shift_w = (donor_w / (host_w + donor_w).max(1.0)).clamp(0.18, 0.50);
                    let dense_a = resample_with_tangents(&roads[hi].pts, 4.5);
                    let mut new_a: Vec<[f32; 2]> = Vec::with_capacity(dense_a.len());
                    for (ap, at) in dense_a {
                        let (d, q, bt) = closest_on_polyline(ap, &donor_pts);
                        let cos_a = (at[0] * bt[0] + at[1] * bt[1]).abs();
                        if d <= max_sep && cos_a >= 0.68 {
                            new_a.push([ap[0] + (q[0] - ap[0]) * shift_w, ap[1] + (q[1] - ap[1]) * shift_w]);
                        } else {
                            new_a.push(ap);
                        }
                    }
                    // If donor extends cleanly past either end of host (e.g. staggered dual carriageway over a bridge),
                    // preserve that continuation so main arteries NEVER break into gaps!
                    if new_a.len() >= 2 && b_samps.len() >= 2 {
                        let first_par = flags.iter().position(|&v| v).unwrap_or(0);
                        let last_par = flags.iter().rposition(|&v| v).unwrap_or(flags.len() - 1);
                        let a_start = new_a[0];
                        let a_end = *new_a.last().unwrap();
                        if first_par >= 3 {
                            let tail: Vec<[f32; 2]> = b_samps[..first_par].iter().map(|x| x.0).collect();
                            let t_end = *tail.last().unwrap();
                            let d_s = (t_end[0] - a_start[0]).hypot(t_end[1] - a_start[1]);
                            let d_e = (t_end[0] - a_end[0]).hypot(t_end[1] - a_end[1]);
                            if d_s < d_e && d_s < max_sep + 4.0 {
                                let mut prep = tail;
                                prep.extend(new_a);
                                new_a = prep;
                            } else if d_e < max_sep + 4.0 {
                                let mut rev_t = tail;
                                rev_t.reverse();
                                new_a.extend(rev_t);
                            }
                        }
                        if last_par + 3 < b_samps.len() {
                            let tail: Vec<[f32; 2]> = b_samps[(last_par + 1)..].iter().map(|x| x.0).collect();
                            let t_start = tail[0];
                            let a_s = new_a[0];
                            let a_e = *new_a.last().unwrap();
                            let d_s = (t_start[0] - a_s[0]).hypot(t_start[1] - a_s[1]);
                            let d_e = (t_start[0] - a_e[0]).hypot(t_start[1] - a_e[1]);
                            if d_e <= d_s && d_e < max_sep + 4.0 {
                                new_a.extend(tail);
                            } else if d_s < max_sep + 4.0 {
                                let mut rev_t = tail;
                                rev_t.reverse();
                                rev_t.extend(new_a);
                                new_a = rev_t;
                            }
                        }
                    }
                    if new_a.len() >= 2 {
                        roads[hi].pts = rdp_simplify(&new_a, simp_eps);
                    }
                    // Widen slightly when collapsing two distinct carriageways into one boulevard
                    if avg_sep >= 2.2 {
                        let bonus = if roads[hi].is_major && roads[di].is_major {
                            (avg_sep * 0.38).min(3.4)
                        } else {
                            (avg_sep * 0.22).min(1.8)
                        };
                        roads[hi].width_m = (host_w.max(donor_w) + bonus).min(13.2);
                    }
                    if roads[hi].name.is_empty() && !roads[di].name.is_empty() {
                        roads[hi].name = roads[di].name.clone();
                    }

                    // Re-snap any 3rd roads attached to the removed twin onto the merged centerline
                    resnap_attached(roads, hi, &donor_pts);
                    roads.remove(di);
                    changed = true;
                    break 'pair_loop;
                }

                // Case B: Partial parallel fork / flared slip-lane tail near an intersection!
                if n_par >= 3 && overlap_frac >= 0.18 && len_a >= len_b * 0.55 {
                    // Find longest contiguous non-parallel run in `b_samps`
                    let mut best_s = 0usize;
                    let mut best_e = 0usize;
                    let mut cur_s: Option<usize> = None;
                    for (k, &is_p) in flags.iter().enumerate() {
                        if !is_p {
                            if cur_s.is_none() {
                                cur_s = Some(k);
                            }
                            let s = cur_s.unwrap();
                            if (k + 1 - s) > (best_e - best_s) {
                                best_s = s;
                                best_e = k + 1;
                            }
                        } else {
                            cur_s = None;
                        }
                    }

                    let kept_pts: Vec<[f32; 2]> = b_samps[best_s..best_e].iter().map(|x| x.0).collect();
                    let donor_pts = roads[di].pts.clone();
                    if kept_pts.len() < 2 || poly_length(&kept_pts) < 10.5 {
                        // Nothing substantial left after trimming parallel slip -> absorb cleanly
                        resnap_attached(roads, hi, &donor_pts);
                        roads.remove(di);
                        changed = true;
                        break 'pair_loop;
                    } else if best_s > 0 || best_e < b_samps.len() {
                        let mut trimmed = kept_pts;
                        if best_s > 0 {
                            let (_, q, _) = closest_on_polyline(trimmed[0], &roads[hi].pts);
                            if (q[0] - trimmed[0][0]).hypot(q[1] - trimmed[0][1]) > 0.4 {
                                trimmed.insert(0, q);
                            }
                        }
                        if best_e < b_samps.len() {
                            let last = *trimmed.last().unwrap();
                            let (_, q, _) = closest_on_polyline(last, &roads[hi].pts);
                            if (q[0] - last[0]).hypot(q[1] - last[1]) > 0.4 {
                                trimmed.push(q);
                            }
                        }
                        roads[di].pts = rdp_simplify(&trimmed, simp_eps);
                        resnap_attached(roads, hi, &donor_pts);
                        changed = true;
                        break 'pair_loop;
                    }
                }
            }
        }
        if !changed {
            break;
        }
    }

    // Pass 2: Prune tiny redundant triangular slip-chords (< 15m) ONLY when both ends touch the SAME road
    // OR two roads that ALREADY intersect/meet directly (< 3.5m apart) — never break genuine bridge connectors!
    let mut pruned = true;
    while pruned {
        pruned = false;
        for i in 0..roads.len() {
            if poly_length(&roads[i].pts) >= 15.0 {
                continue;
            }
            let p0 = roads[i].pts[0];
            let p1 = *roads[i].pts.last().unwrap();
            let mut near0: Vec<usize> = Vec::new();
            let mut near1: Vec<usize> = Vec::new();
            for (j, rj) in roads.iter().enumerate() {
                if j == i {
                    continue;
                }
                if closest_on_polyline(p0, &rj.pts).0 < 4.0 {
                    near0.push(j);
                }
                if closest_on_polyline(p1, &rj.pts).0 < 4.0 {
                    near1.push(j);
                }
            }
            // Same road tiny loop/layby, OR corner-cutting slip chord across two roads that ALREADY touch (< 3.5m)!
            let same_road = near0.iter().any(|a| near1.contains(a));
            let already_intersect = !near0.is_empty()
                && !near1.is_empty()
                && near0.iter().any(|&a| {
                    near1.iter().any(|&b| {
                        a != b
                            && roads[a]
                                .pts
                                .iter()
                                .any(|&pa| closest_on_polyline(pa, &roads[b].pts).0 < 3.5)
                    })
                });
            if same_road || already_intersect {
                roads.remove(i);
                pruned = true;
                break;
            }
        }
    }
}

pub fn simplify_and_enlarge_scene_plots(scene: &mut Scene, expand_border: bool) -> (usize, usize) {
    use crate::model::parse_key;
    use crate::road_solver::{sample_stroke, solve_road_network};
    use std::collections::BTreeMap;

    let net = solve_road_network(&scene.strokes);
    let cell_hits_road_or_water = |gx: i32, gz: i32| -> bool {
        let cx = (gx as f32 + 0.5) * CELL_SIZE;
        let cz = (gz as f32 + 0.5) * CELL_SIZE;
        for r in &net.roads {
            let pad = r.half_w + r.sidewalk_w + 1.4;
            for k in 1..r.pts.len() {
                if pt_seg_dist(cx, cz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]) < pad {
                    return true;
                }
            }
        }
        for st in &scene.strokes {
            if st.ground_type == "water_canal" && st.closed {
                let pts = sample_stroke(st, 2.0);
                if pts.len() >= 3 && point_in_poly(cx, cz, &pts) {
                    return true;
                }
            }
        }
        false
    };

    let mut by_bid: BTreeMap<String, (CellData, Vec<(i32, i32)>)> = BTreeMap::new();
    for (k, cd) in &scene.cells {
        if let Some((gx, gz)) = parse_key(k) {
            by_bid
                .entry(cd.building_id.clone())
                .or_insert_with(|| (cd.clone(), Vec::new()))
                .1
                .push((gx, gz));
        }
    }
    let before_cells = scene.cells.len();
    let mut new_cells: BTreeMap<String, CellData> = BTreeMap::new();
    let mut occupied: HashSet<(i32, i32)> = HashSet::new();

    let mut groups: Vec<(String, CellData, Vec<(i32, i32)>)> = by_bid
        .into_iter()
        .map(|(bid, (cd, pts))| (bid, cd, pts))
        .collect();
    groups.sort_by(|a, b| b.2.len().cmp(&a.2.len()));

    for (_bid, proto, pts) in groups {
        let mut x0 = pts.iter().map(|p| p.0).min().unwrap();
        let mut x1 = pts.iter().map(|p| p.0).max().unwrap();
        let mut z0 = pts.iter().map(|p| p.1).min().unwrap();
        let mut z1 = pts.iter().map(|p| p.1).max().unwrap();
        if expand_border && (x1 - x0 + 1) <= 6 && (z1 - z0 + 1) <= 6 {
            x0 -= 1;
            z0 -= 1;
            if x1 - x0 < 3 {
                x1 += 1;
            }
            if z1 - z0 < 3 {
                z1 += 1;
            }
        }
        let mut added = Vec::new();
        for gz in z0..=z1 {
            for gx in x0..=x1 {
                if !occupied.contains(&(gx, gz)) && !cell_hits_road_or_water(gx, gz) {
                    added.push((gx, gz));
                }
            }
        }
        let chosen = if added.len() >= pts.len() { added } else { pts };
        for (gx, gz) in chosen {
            if occupied.insert((gx, gz)) {
                new_cells.insert(key_of(gx, gz), proto.clone());
            }
        }
    }

    let after_cells = new_cells.len();
    scene.cells = new_cells;
    (before_cells, after_cells)
}

// =========================================================================
// MANUAL AUTO-ZONE PAINTER (PAINT ANY ZONE -> AUTO-FILL WITH BUILDINGS & YARDS!)
// =========================================================================

#[derive(Debug, Clone)]
pub struct ZoneFillConfig {
    pub plot_type: PlotType,
    pub layout: PlotLayout,
    pub min_scale: f32,
    pub max_scale: f32,
    pub density: f32,
    pub setback_m: Option<f32>,
    pub target_count: usize, // 0 = auto
    pub carve_yards: bool,
    pub inner_walls: bool,
    pub save_district: bool,
    pub seed: u32,
}

impl Default for ZoneFillConfig {
    fn default() -> Self {
        let (min_scale, max_scale) = PlotType::Commercial.default_size_range_scale();
        Self {
            plot_type: PlotType::Commercial,
            layout: PlotLayout::Auto,
            min_scale,
            max_scale,
            density: 0.75,
            setback_m: None,
            target_count: 0,
            carve_yards: true,
            inner_walls: true,
            save_district: true,
            seed: 1,
        }
    }
}

impl ZoneFillConfig {
    pub fn to_district_meta(
        &self,
        generated_bids: Vec<String>,
        generated_stroke_uids: Vec<String>,
        generated_wall_uids: Vec<String>,
    ) -> DistrictZoneMeta {
        DistrictZoneMeta {
            zone_type: self.plot_type.to_id().to_string(),
            layout: self.layout.to_id().to_string(),
            min_scale: self.min_scale,
            max_scale: self.max_scale,
            density: self.density,
            setback_m: self.setback_m,
            target_count: self.target_count,
            carve_yards: self.carve_yards,
            inner_walls: self.inner_walls,
            seed: self.seed,
            generated_bids,
            generated_stroke_uids,
            generated_wall_uids,
        }
    }

    pub fn from_district_meta(m: &DistrictZoneMeta) -> Self {
        Self {
            plot_type: PlotType::from_id(&m.zone_type),
            layout: PlotLayout::from_id(&m.layout),
            min_scale: m.min_scale.clamp(0.45, 2.2),
            max_scale: m.max_scale.clamp(m.min_scale.clamp(0.45, 2.2), 2.4),
            density: m.density.clamp(0.15, 1.0),
            setback_m: m.setback_m,
            target_count: m.target_count,
            carve_yards: m.carve_yards,
            inner_walls: m.inner_walls,
            save_district: true,
            seed: m.seed,
        }
    }
}

#[derive(Debug, Clone, Default)]
pub struct ZoneFillResult {
    pub buildings_added: usize,
    pub cells_added: usize,
    pub yards_added: usize,
    pub walls_added: usize,
    pub paths_added: usize,
    pub area_m2: f32,
    pub lot_areas: Vec<f32>,
    pub district_id: Option<String>,
}

/// Flood-fill an enclosed city block bounded by existing roads & water from a single click point!
/// Returns `None` if the clicked spot is on a road/water or is not enclosed within ±105m.
pub fn flood_block_polygon(
    click_w: [f32; 2],
    solved: &crate::wfc_solver::SolvedScene,
) -> Option<Vec<[f32; 2]>> {
    let span = 210.0f32;
    let step = 1.5f32;
    let gw = (span / step).round() as usize; // 140
    let gh = gw;
    let x0 = click_w[0] - span * 0.5;
    let z0 = click_w[1] - span * 0.5;
    let px_to_world = |px: f32, py: f32| -> [f32; 2] { [x0 + px * step, z0 + py * step] };

    let mut barrier = vec![0u8; gw * gh];
    // 1. Mark all existing roads (+ sidewalks) as block boundaries
    for r in &solved.road_network.roads {
        let excl = r.half_w + r.sidewalk_w + 0.85;
        for i in 1..r.pts.len() {
            let a = r.pts[i - 1];
            let b = r.pts[i];
            let bx0 = ((a[0].min(b[0]) - excl - x0) / step).floor().clamp(0.0, (gw - 1) as f32) as usize;
            let bx1 = ((a[0].max(b[0]) + excl - x0) / step).ceil().clamp(0.0, (gw - 1) as f32) as usize;
            let bz0 = ((a[1].min(b[1]) - excl - z0) / step).floor().clamp(0.0, (gh - 1) as f32) as usize;
            let bz1 = ((a[1].max(b[1]) + excl - z0) / step).ceil().clamp(0.0, (gh - 1) as f32) as usize;
            for py in bz0..=bz1 {
                let wz = z0 + (py as f32 + 0.5) * step;
                for px in bx0..=bx1 {
                    let wx = x0 + (px as f32 + 0.5) * step;
                    if pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) <= excl {
                        barrier[py * gw + px] = 1;
                    }
                }
            }
        }
    }
    // 2. Mark water polygons as barriers
    for cz in &solved.road_network.closed_zones {
        if !cz.gt.water || cz.pts.len() < 3 {
            continue;
        }
        let mut min_x = f32::INFINITY;
        let mut max_x = f32::NEG_INFINITY;
        let mut min_z = f32::INFINITY;
        let mut max_z = f32::NEG_INFINITY;
        for p in &cz.pts {
            min_x = min_x.min(p[0]);
            max_x = max_x.max(p[0]);
            min_z = min_z.min(p[1]);
            max_z = max_z.max(p[1]);
        }
        let bx0 = ((min_x - 1.5 - x0) / step).floor().clamp(0.0, (gw - 1) as f32) as usize;
        let bx1 = ((max_x + 1.5 - x0) / step).ceil().clamp(0.0, (gw - 1) as f32) as usize;
        let bz0 = ((min_z - 1.5 - z0) / step).floor().clamp(0.0, (gh - 1) as f32) as usize;
        let bz1 = ((max_z + 1.5 - z0) / step).ceil().clamp(0.0, (gh - 1) as f32) as usize;
        for py in bz0..=bz1 {
            let wz = z0 + (py as f32 + 0.5) * step;
            for px in bx0..=bx1 {
                let wx = x0 + (px as f32 + 0.5) * step;
                if point_in_poly(wx, wz, &cz.pts) {
                    barrier[py * gw + px] = 1;
                }
            }
        }
    }

    let sx = gw / 2;
    let sy = gh / 2;
    if barrier[sy * gw + sx] != 0 {
        return None;
    }

    // 3. BFS from click center
    let mut visited = vec![0u8; gw * gh];
    let mut q = VecDeque::new();
    visited[sy * gw + sx] = 1;
    q.push_back((sx, sy));
    let mut hits_border = false;
    let mut count = 0usize;
    while let Some((cx, cy)) = q.pop_front() {
        count += 1;
        if cx == 0 || cy == 0 || cx + 1 == gw || cy + 1 == gh {
            hits_border = true;
            break;
        }
        for (nx, ny) in [(cx - 1, cy), (cx + 1, cy), (cx, cy - 1), (cx, cy + 1)] {
            let idx = ny * gw + nx;
            if visited[idx] == 0 && barrier[idx] == 0 {
                visited[idx] = 1;
                q.push_back((nx, ny));
            }
        }
    }
    if hits_border || count < 24 {
        return None;
    }

    let polys = extract_mask_polygons(&visited, gw, gh, 20, 2.2, &px_to_world);
    polys
        .into_iter()
        .max_by_key(|x| x.1)
        .map(|x| simplify_zone_shape(&x.0, 2.3, 4.0))
}

/// Simplify a closed polygon into a clean, bold architectural shape (crisp corners, zero jitter notches!).
pub fn simplify_zone_shape(raw: &[[f32; 2]], rdp_eps: f32, min_edge_m: f32) -> Vec<[f32; 2]> {
    if raw.len() < 3 {
        return raw.to_vec();
    }
    let mut pts = rdp_simplify_closed(raw, rdp_eps);
    if pts.len() < 3 {
        return pts;
    }

    // Pass 1: Collapse near-collinear vertices (< 15 deg bend or < 1.3m deviation)
    for _ in 0..4 {
        if pts.len() <= 3 {
            break;
        }
        let mut removed = false;
        let n = pts.len();
        for i in 0..n {
            let prev = pts[(i + n - 1) % n];
            let cur = pts[i];
            let next = pts[(i + 1) % n];
            let v1 = [cur[0] - prev[0], cur[1] - prev[1]];
            let v2 = [next[0] - cur[0], next[1] - cur[1]];
            let l1 = v1[0].hypot(v1[1]);
            let l2 = v2[0].hypot(v2[1]);
            if l1 < 0.25 || l2 < 0.25 {
                pts.remove(i);
                removed = true;
                break;
            }
            let cos_t = (v1[0] * v2[0] + v1[1] * v2[1]) / (l1 * l2);
            let dev = pt_seg_dist(cur[0], cur[1], prev[0], prev[1], next[0], next[1]);
            if cos_t > 0.962 || dev < (rdp_eps * 0.55).max(1.1) {
                pts.remove(i);
                removed = true;
                break;
            }
        }
        if !removed {
            break;
        }
    }

    // Pass 2: Collapse tiny bevel/notch edges shorter than `min_edge_m`
    for _ in 0..6 {
        if pts.len() <= 4 {
            break;
        }
        let n = pts.len();
        let mut shortest: Option<(usize, f32)> = None;
        for i in 0..n {
            let a = pts[i];
            let b = pts[(i + 1) % n];
            let l = (b[0] - a[0]).hypot(b[1] - a[1]);
            if l < min_edge_m && shortest.map(|x| l < x.1).unwrap_or(true) {
                shortest = Some((i, l));
            }
        }
        if let Some((i, _)) = shortest {
            let j = (i + 1) % n;
            let mid = [(pts[i][0] + pts[j][0]) * 0.5, (pts[i][1] + pts[j][1]) * 0.5];
            pts[i] = mid;
            pts.remove(j);
        } else {
            break;
        }
    }
    pts
}

fn segs_properly_cross(a: [f32; 2], b: [f32; 2], c: [f32; 2], d: [f32; 2]) -> bool {
    let cross = |o: [f32; 2], p: [f32; 2], q: [f32; 2]| (p[0] - o[0]) * (q[1] - o[1]) - (p[1] - o[1]) * (q[0] - o[0]);
    let c1 = cross(a, b, c);
    let c2 = cross(a, b, d);
    let c3 = cross(c, d, a);
    let c4 = cross(c, d, b);
    ((c1 > 1e-4 && c2 < -1e-4) || (c1 < -1e-4 && c2 > 1e-4))
        && ((c3 > 1e-4 && c4 < -1e-4) || (c3 < -1e-4 && c4 > 1e-4))
}

pub fn poly_has_self_intersection(pts: &[[f32; 2]]) -> bool {
    let n = pts.len();
    if n < 4 {
        return false;
    }
    for i in 0..n {
        let a = pts[i];
        let b = pts[(i + 1) % n];
        for j in (i + 2)..n {
            if i == 0 && j == n - 1 {
                continue;
            }
            if segs_properly_cross(a, b, pts[j], pts[(j + 1) % n]) {
                return true;
            }
        }
    }
    false
}

/// Merge any crossed-over / self-intersecting closed freehand stroke (figure-8, double loop, overlap)
/// into ONE single, simple, smoothed OUTER boundary polygon with ZERO inner intersections or holes!
pub fn extract_clean_outer_boundary(raw: &[[f32; 2]]) -> Vec<[f32; 2]> {
    if raw.len() < 3 {
        return raw.to_vec();
    }

    let smooth_closed = |pts: &mut Vec<[f32; 2]>, passes: usize| {
        let n = pts.len();
        if n < 4 {
            return;
        }
        for _ in 0..passes {
            let prev = pts.clone();
            for i in 0..n {
                let p0 = prev[(i + n - 1) % n];
                let p1 = prev[i];
                let p2 = prev[(i + 1) % n];
                pts[i] = [
                    p0[0] * 0.22 + p1[0] * 0.56 + p2[0] * 0.22,
                    p0[1] * 0.22 + p1[1] * 0.56 + p2[1] * 0.22,
                ];
            }
        }
    };

    if !poly_has_self_intersection(raw) {
        let mut out = raw.to_vec();
        if out.len() >= 8 {
            smooth_closed(&mut out, 2);
        }
        return out;
    }

    // Exterior-BFS outer-hull union: flood-fill from strictly outside the bounding box -> !outside is
    // the exact solid union of all crossed loops with ZERO inner crossings or self-intersections!
    let (mut x0, mut z0, mut x1, mut z1) =
        (f32::INFINITY, f32::INFINITY, f32::NEG_INFINITY, f32::NEG_INFINITY);
    for p in raw {
        x0 = x0.min(p[0]);
        z0 = z0.min(p[1]);
        x1 = x1.max(p[0]);
        z1 = z1.max(p[1]);
    }
    let span_x = (x1 - x0).max(6.0);
    let span_z = (z1 - z0).max(6.0);
    let step = (span_x.max(span_z) / 112.0).clamp(0.55, 1.8);
    let pad = 3usize;
    let gw = ((span_x / step).ceil() as usize + pad * 2 + 2).clamp(16, 144);
    let gh = ((span_z / step).ceil() as usize + pad * 2 + 2).clamp(16, 144);
    let ox = x0 - pad as f32 * step;
    let oz = z0 - pad as f32 * step;
    let px_to_world = |px: f32, py: f32| -> [f32; 2] { [ox + px * step, oz + py * step] };

    let mut barrier = vec![0u8; gw * gh];
    let n = raw.len();
    for i in 0..n {
        let a = raw[i];
        let b = raw[(i + 1) % n];
        let dist = (b[0] - a[0]).hypot(b[1] - a[1]);
        let steps = ((dist / (step * 0.45)).ceil() as usize).max(1);
        for k in 0..=steps {
            let t = k as f32 / steps as f32;
            let wx = a[0] + (b[0] - a[0]) * t;
            let wz = a[1] + (b[1] - a[1]) * t;
            let gx = ((wx - ox) / step).floor() as i32;
            let gz = ((wz - oz) / step).floor() as i32;
            for dz in 0..=1 {
                for dx in 0..=1 {
                    let nx = gx + dx;
                    let nz = gz + dz;
                    if nx >= 1 && nz >= 1 && (nx as usize) + 1 < gw && (nz as usize) + 1 < gh {
                        barrier[nz as usize * gw + nx as usize] = 1;
                    }
                }
            }
        }
    }

    // BFS flood-fill from strictly exterior cell (0, 0)
    let mut outside = vec![0u8; gw * gh];
    let mut q = VecDeque::new();
    outside[0] = 1;
    q.push_back((0usize, 0usize));
    while let Some((cx, cy)) = q.pop_front() {
        if cx > 0 {
            let idx = cy * gw + (cx - 1);
            if outside[idx] == 0 && barrier[idx] == 0 {
                outside[idx] = 1;
                q.push_back((cx - 1, cy));
            }
        }
        if cx + 1 < gw {
            let idx = cy * gw + (cx + 1);
            if outside[idx] == 0 && barrier[idx] == 0 {
                outside[idx] = 1;
                q.push_back((cx + 1, cy));
            }
        }
        if cy > 0 {
            let idx = (cy - 1) * gw + cx;
            if outside[idx] == 0 && barrier[idx] == 0 {
                outside[idx] = 1;
                q.push_back((cx, cy - 1));
            }
        }
        if cy + 1 < gh {
            let idx = (cy + 1) * gw + cx;
            if outside[idx] == 0 && barrier[idx] == 0 {
                outside[idx] = 1;
                q.push_back((cx, cy + 1));
            }
        }
    }

    let mut solid = vec![0u8; gw * gh];
    for i in 0..(gw * gh) {
        if outside[i] == 0 {
            solid[i] = 1;
        }
    }
    let closed_solid = morph_close(&solid, gw, gh, 1);
    let polys = extract_mask_polygons(&closed_solid, gw, gh, 8, (step * 1.1).max(1.2), &px_to_world);
    if let Some((mut outer, _)) = polys.into_iter().max_by_key(|x| x.1) {
        smooth_closed(&mut outer, 2);
        return outer;
    }
    raw.to_vec()
}

/// Snap and clip any painted zone polygon cleanly onto nearby road outer sidewalk boundaries
/// (and dry side of water shorelines), merging any crossed-over self-intersections into ONE clean
/// smoothed outer boundary before simplifying into a crisp architectural lot shape!
pub fn snap_and_simplify_zone_polygon(
    raw_poly: &[[f32; 2]],
    solved: &crate::wfc_solver::SolvedScene,
    snap_band_m: f32,
) -> (Vec<[f32; 2]>, usize) {
    if raw_poly.len() < 3 {
        return (raw_poly.to_vec(), 0);
    }

    // 0. Merge any crossed-over self-intersections into ONE clean non-intersecting smoothed outer boundary!
    let clean_outer = extract_clean_outer_boundary(raw_poly);
    if clean_outer.len() < 3 {
        return (clean_outer, 0);
    }

    // 1. Uniformly resample closed perimeter (~2.2m step) so road edges hug curves smoothly before simplifying
    let mut dense: Vec<[f32; 2]> = Vec::new();
    let n = clean_outer.len();
    for i in 0..n {
        let a = clean_outer[i];
        let b = clean_outer[(i + 1) % n];
        let seg = (b[0] - a[0]).hypot(b[1] - a[1]);
        if seg < 0.1 {
            continue;
        }
        let steps = ((seg / 2.2).ceil() as usize).max(1);
        for k in 0..steps {
            let t = k as f32 / steps as f32;
            dense.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
        }
    }
    if dense.len() < 3 {
        return (raw_poly.to_vec(), 0);
    }

    // Interior reference centroid of the painted zone (decides which side of a nearby road the zone belongs to!)
    let cent_x = dense.iter().map(|p| p[0]).sum::<f32>() / dense.len() as f32;
    let cent_z = dense.iter().map(|p| p[1]).sum::<f32>() / dense.len() as f32;

    let water_polys: Vec<&[[f32; 2]]> = solved
        .road_network
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| cz.pts.as_slice())
        .collect();

    // 2. Magnet-snap vertices near roads onto the EXACT outer sidewalk boundary & clip out road carriageways!
    let mut snapped_hits = 0usize;
    let mut snapped: Vec<[f32; 2]> = Vec::with_capacity(dense.len());
    for mut p in dense {
        let mut best_dist_to_edge = f32::INFINITY;
        let mut best_target: Option<[f32; 2]> = None;

        for r in &solved.road_network.roads {
            let edge_r = r.half_w + r.sidewalk_w + 0.35;
            for k in 1..r.pts.len() {
                let a = r.pts[k - 1];
                let b = r.pts[k];
                let vx = b[0] - a[0];
                let vz = b[1] - a[1];
                let l2 = vx * vx + vz * vz;
                if l2 < 1e-5 {
                    continue;
                }
                let u = (((p[0] - a[0]) * vx + (p[1] - a[1]) * vz) / l2).clamp(0.0, 1.0);
                let qx = a[0] + vx * u;
                let qz = a[1] + vz * u;
                let d = (p[0] - qx).hypot(p[1] - qz);
                if d <= edge_r + snap_band_m {
                    // Pick normal pointing toward the zone centroid's side of the road!
                    let l = l2.sqrt();
                    let mut nx = -vz / l;
                    let mut nz = vx / l;
                    let c_side = (cent_x - qx) * nx + (cent_z - qz) * nz;
                    let p_side = (p[0] - qx) * nx + (p[1] - qz) * nz;
                    let use_side = if c_side.abs() > 1.5 { c_side } else { p_side };
                    if use_side < 0.0 {
                        nx = -nx;
                        nz = -nz;
                    }
                    // Signed clearance outside the sidewalk edge (negative means inside road/sidewalk!)
                    let dist_to_edge = (d - edge_r).abs();
                    // Strongly prioritize pushing points OUT of road carriageways first, else snap closest road edge
                    let priority = if d < edge_r { dist_to_edge * 0.25 } else { dist_to_edge };
                    if priority < best_dist_to_edge {
                        best_dist_to_edge = priority;
                        best_target = Some([qx + nx * edge_r, qz + nz * edge_r]);
                    }
                }
            }
        }

        if let Some(t) = best_target {
            p = t;
            snapped_hits += 1;
        }

        // Second safety pass: if snapping onto road A pushed p inside intersecting road B, push cleanly out of road B too!
        for r in &solved.road_network.roads {
            let edge_r = r.half_w + r.sidewalk_w + 0.30;
            for k in 1..r.pts.len() {
                let a = r.pts[k - 1];
                let b = r.pts[k];
                let vx = b[0] - a[0];
                let vz = b[1] - a[1];
                let l2 = vx * vx + vz * vz;
                if l2 < 1e-5 {
                    continue;
                }
                let u = (((p[0] - a[0]) * vx + (p[1] - a[1]) * vz) / l2).clamp(0.0, 1.0);
                let qx = a[0] + vx * u;
                let qz = a[1] + vz * u;
                let d = (p[0] - qx).hypot(p[1] - qz);
                if d < edge_r {
                    let l = l2.sqrt();
                    let mut nx = -vz / l;
                    let mut nz = vx / l;
                    if (cent_x - qx) * nx + (cent_z - qz) * nz < 0.0 {
                        nx = -nx;
                        nz = -nz;
                    }
                    p = [qx + nx * edge_r, qz + nz * edge_r];
                }
            }
        }

        // Keep out of water polygons too (snaps cleanly to quay promenade!)
        for wp in &water_polys {
            if point_in_poly(p[0], p[1], wp) {
                let mut best_d = f32::INFINITY;
                let mut best_q = p;
                for i in 0..wp.len() {
                    let a = wp[i];
                    let b = wp[(i + 1) % wp.len()];
                    let vx = b[0] - a[0];
                    let vz = b[1] - a[1];
                    let l2 = vx * vx + vz * vz;
                    if l2 < 1e-5 {
                        continue;
                    }
                    let u = (((p[0] - a[0]) * vx + (p[1] - a[1]) * vz) / l2).clamp(0.0, 1.0);
                    let q = [a[0] + vx * u, a[1] + vz * u];
                    let d = (p[0] - q[0]).hypot(p[1] - q[1]);
                    if d < best_d {
                        best_d = d;
                        best_q = q;
                    }
                }
                let dx = cent_x - best_q[0];
                let dz = cent_z - best_q[1];
                let dl = dx.hypot(dz).max(1e-4);
                p = [best_q[0] + dx / dl * 1.8, best_q[1] + dz / dl * 1.8];
            }
        }
        snapped.push(p);
    }

    // 3. Remove corner fold-back spikes & any post-snap self-intersections (prevents corner bowties!)
    let prune_spikes = |pts: &mut Vec<[f32; 2]>| {
        for _ in 0..8 {
            let n = pts.len();
            if n <= 3 {
                break;
            }
            let mut removed = false;
            let mut next_pts: Vec<[f32; 2]> = Vec::with_capacity(n);
            for i in 0..n {
                let a = pts[(i + n - 1) % n];
                let b = pts[i];
                let c = pts[(i + 1) % n];
                let v1 = [b[0] - a[0], b[1] - a[1]];
                let v2 = [c[0] - b[0], c[1] - b[1]];
                let l1 = v1[0].hypot(v1[1]);
                let l2 = v2[0].hypot(v2[1]);
                if l1 < 0.45 || l2 < 0.45 {
                    removed = true;
                    continue;
                }
                let dot = (v1[0] * v2[0] + v1[1] * v2[1]) / (l1 * l2);
                // Prune razor-thin hairpin fold-backs (turning > ~132 deg back onto incoming edge!)
                if dot < -0.68 {
                    removed = true;
                    continue;
                }
                next_pts.push(b);
            }
            if !removed || next_pts.len() < 3 {
                break;
            }
            *pts = next_pts;
        }
    };

    prune_spikes(&mut snapped);
    if poly_has_self_intersection(&snapped) {
        snapped = extract_clean_outer_boundary(&snapped);
        prune_spikes(&mut snapped);
    }

    // 4. Simplify into a clean polygon — preserve smooth sweeping road curves (`eps = 1.25m`) whenever vertices snapped to roads,
    //    while keeping bold crisp corners (`eps = 2.2m`) on freehand non-road edges!
    let (simp_eps, simp_min_e) = if snapped_hits >= 3 { (1.25f32, 4.0f32) } else { (2.2f32, 4.0f32) };
    let mut clean = simplify_zone_shape(&snapped, simp_eps, simp_min_e);
    prune_spikes(&mut clean);
    if poly_has_self_intersection(&clean) {
        let fixed = extract_clean_outer_boundary(&clean);
        clean = simplify_zone_shape(&fixed, simp_eps, simp_min_e);
        prune_spikes(&mut clean);
    }
    (clean, snapped_hits)
}

/// Auto-fill any manually painted zone polygon (freehand, box, or flood-filled block) with
/// road-aligned modular WFC buildings + leftover yards/gardens/carparks/dock-aprons + district outline!
pub fn populate_painted_zone(
    scene: &mut Scene,
    solved: &crate::wfc_solver::SolvedScene,
    raw_poly: &[[f32; 2]],
    cfg: &ZoneFillConfig,
) -> ZoneFillResult {
    use crate::model::{parse_key, District};
    use crate::wfc_solver::local_to_world_xf;

    let mut result = ZoneFillResult::default();
    if raw_poly.len() < 3 {
        return result;
    }
    let (zone_poly, _) = snap_and_simplify_zone_polygon(raw_poly, solved, 8.5);
    if zone_poly.len() < 3 {
        return result;
    }

    // Compute signed area & bounding box
    let mut area2 = 0.0f32;
    let (mut zx0, mut zz0, mut zx1, mut zz1) =
        (f32::INFINITY, f32::INFINITY, f32::NEG_INFINITY, f32::NEG_INFINITY);
    for i in 0..zone_poly.len() {
        let a = zone_poly[i];
        let b = zone_poly[(i + 1) % zone_poly.len()];
        area2 += a[0] * b[1] - b[0] * a[1];
        zx0 = zx0.min(a[0]);
        zz0 = zz0.min(a[1]);
        zx1 = zx1.max(a[0]);
        zz1 = zz1.max(a[1]);
    }
    let area_m2 = area2.abs() * 0.5;
    result.area_m2 = area_m2;
    if area_m2 < 45.0 {
        return result;
    }

    // Gather existing water polygons, roads & existing building OBBs so new structures NEVER collide!
    let water_polys: Vec<&[[f32; 2]]> = solved
        .road_network
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| cz.pts.as_slice())
        .collect();

    let mut existing_obbs: Vec<Obb2D> = Vec::with_capacity(solved.buildings.len());
    for b in &solved.buildings {
        let wc = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz);
        let w = (b.bounds.x1 - b.bounds.x0).max(3.0);
        let d = (b.bounds.z1 - b.bounds.z0).max(3.0);
        let ang = b.xform.angle;
        let ux = [ang.cos(), -ang.sin()];
        let uz = [ang.sin(), ang.cos()];
        existing_obbs.push(Obb2D::from_center_axes(wc[0], wc[1], w, d, ux, uz));
    }

    let pt_hits_road_or_water = |x: f32, z: f32, road_pad: f32| -> bool {
        if water_polys.iter().any(|p| point_in_poly(x, z, p)) {
            return true;
        }
        for r in &solved.road_network.roads {
            let thr = r.half_w + r.sidewalk_w + road_pad;
            for i in 1..r.pts.len() {
                if pt_seg_dist(x, z, r.pts[i - 1][0], r.pts[i - 1][1], r.pts[i][0], r.pts[i][1]) < thr {
                    return true;
                }
            }
        }
        false
    };

    // Analyze painted zone edges: find inward normal, road adjacency, and principal alignment axis
    struct ZoneEdge {
        a: [f32; 2],
        tx: f32,
        tz: f32,
        nx: f32,
        nz: f32,
        len: f32,
        faces_road: bool,
    }
    let mut edges: Vec<ZoneEdge> = Vec::with_capacity(zone_poly.len());
    let mut best_axis_score = -1.0f32;
    let mut primary_ux = [1.0f32, 0.0];
    for i in 0..zone_poly.len() {
        let a = zone_poly[i];
        let b = zone_poly[(i + 1) % zone_poly.len()];
        let dx = b[0] - a[0];
        let dz = b[1] - a[1];
        let len = dx.hypot(dz);
        if len < 3.0 {
            continue;
        }
        let tx = dx / len;
        let tz = dz / len;
        let mx = (a[0] + b[0]) * 0.5;
        let mz = (a[1] + b[1]) * 0.5;
        let (mut nx, mut nz) = (-tz, tx);
        if !point_in_poly(mx + nx * 1.1, mz + nz * 1.1, &zone_poly) {
            nx = -nx;
            nz = -nz;
        }
        // Check if an existing road runs right outside this zone edge
        let ox = mx - nx * 4.0;
        let oz = mz - nz * 4.0;
        let faces_road = solved.road_network.roads.iter().any(|r| {
            let thr = r.half_w + r.sidewalk_w + 8.0;
            (1..r.pts.len()).any(|k| pt_seg_dist(ox, oz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]) < thr)
        });
        let ax_score = len + if faces_road { 35.0 } else { 0.0 };
        if ax_score > best_axis_score {
            best_axis_score = ax_score;
            primary_ux = [tx, tz];
        }
        edges.push(ZoneEdge { a, tx, tz, nx, nz, len, faces_road });
    }
    edges.sort_by(|a, b| {
        b.faces_road
            .cmp(&a.faces_road)
            .then_with(|| b.len.partial_cmp(&a.len).unwrap_or(std::cmp::Ordering::Equal))
    });

    let eff_type = if cfg.plot_type == PlotType::Auto {
        PlotType::Commercial
    } else {
        cfg.plot_type
    };

    // Dedicated Coherent Residential Estate Planner for Terraced Rows, Semi-Detached Pairs,
    // Detached Houses, and Walled Gated Communities:
    // - True flush party-wall Terraced Rows & Semi-Detached Pairs (0.0m party seam)
    // - Shared >=3.4m–4.0m (3x+ player width) Back Alleys, Internal Lanes & Cross-Ginnels with multiple exits
    // - Real walkable Front Gates (when set back) & Back Gates leading straight onto shared Back Alleys
    // - Dedicated Residents' Common Park on medium/large estates
    // - Strict >=3.0m (3x player width) anti-tight-corridor rule & zero double-fencing!
    if (cfg.target_count == 0 || cfg.target_count >= 5)
        && matches!(
            eff_type,
            PlotType::ResidentialTerrace
                | PlotType::ResidentialSemi
                | PlotType::ResidentialSuburban
                | PlotType::GatedCommunity
        )
    {
        return populate_residential_estate(
            scene,
            solved,
            &zone_poly,
            area_m2,
            primary_ux,
            eff_type,
            cfg,
        );
    }

    // Dedicated Coherent Industrial / Forecourt / Dock Estate Planner:
    // - Small drivable haulage roads (`alley_lane`, 5.6m–5.8m) branching cleanly off external roads via T-junctions
    // - Dedicated Staff Car Parks with nailed road entrances straight into the 6.0m driving aisle
    // - Wide concrete loading forecourts & outdoor storage yards facing warehouse roller shutters
    // - Rolled-open 6.0m `yard_gate` vehicle entries, 3.4m pedestrian cut-throughs & strict >=3.0m anti-corridor rule!
    if matches!(
        eff_type,
        PlotType::Industrial | PlotType::ForecourtTransit | PlotType::WaterfrontDock
    ) {
        return populate_industrial_estate(
            scene,
            solved,
            &zone_poly,
            area_m2,
            primary_ux,
            eff_type,
            cfg,
        );
    }

    // Dedicated Coherent Commercial / High-Street Planner:
    // - Flush shopfront parades along streets broken by >=3.4m–3.6m paved pedestrian alleys/passages between shops
    // - Small 5.6m–5.8m access roads (`alley_lane`) turning off the main street straight into Customer Car Parks
    // - Rear delivery yards & service lanes behind shops + pocket Market Plazas on larger blocks!
    if eff_type == PlotType::Commercial {
        return populate_commercial_estate(
            scene,
            solved,
            &zone_poly,
            area_m2,
            primary_ux,
            cfg,
        );
    }

    // M5: Dedicated Coherent Public Common / Park Planner:
    // - Full lush park green (`az_park_...`) populated with mature tree groves, benches, lamps & natural tactical cover
    // - Central paved Common Plaza (`common_plaza`) + optional Park Café Pavilion beside the plaza
    // - 4 wide `3.8m` radial pedestrian promenades (`pavement`) merging cleanly into surrounding outer street sidewalks
    // - Perimeter `brick_pier_railings` automatically carved with 4 wide `iron_gate` park entrances by M2!
    if eff_type == PlotType::CommonPark {
        return populate_common_park(
            scene,
            solved,
            &zone_poly,
            area_m2,
            primary_ux,
            cfg,
        );
    }

    let eff_layout = if cfg.layout == PlotLayout::Auto {
        eff_type.default_layout()
    } else {
        cfg.layout
    };
    // Direct 1:1 real-world meter sizing: 1.0x = 12m wide (4 cells) × 9-12m deep (3-4 cells), ZERO hidden shrinkage!
    let min_s_raw = cfg.min_scale.clamp(0.50, 2.25);
    let max_s_raw = cfg.max_scale.clamp(min_s_raw, 2.50);
    let eff_s = (min_s_raw + max_s_raw) * 0.5;
    let min_w_cells = (4.0 * min_s_raw).round().clamp(2.0, 9.0) as i32;
    let max_w_cells = (4.0 * max_s_raw).round().clamp(min_w_cells as f32, 10.0) as i32;
    let min_d_cells = (3.2 * min_s_raw).round().clamp(2.0, 7.0) as i32;
    let max_d_cells = (3.2 * max_s_raw).round().clamp(min_d_cells as f32, 7.0) as i32;
    let base_w_cells = ((min_w_cells + max_w_cells) / 2).clamp(2, 9);
    let base_d_cells = ((min_d_cells + max_d_cells) / 2).clamp(2, 7);
    let pick_cells_in_range = |h: u32| -> (i32, i32) {
        let fw = ((h % 101) as f32) / 100.0;
        let fd = (((h >> 7) % 101) as f32) / 100.0;
        let wc = (min_w_cells as f32 + fw * (max_w_cells - min_w_cells) as f32).round() as i32;
        let dc = (min_d_cells as f32 + fd * (max_d_cells - min_d_cells) as f32).round() as i32;
        (wc.clamp(min_w_cells, max_w_cells), dc.clamp(min_d_cells, max_d_cells))
    };
    // Realistic real-world spacing between buildings per zone type (driveways/gardens for suburban, lorry lanes for industrial!)
    let min_gap = match (eff_type, eff_layout) {
        (PlotType::ResidentialSuburban, _) => (10.5 + 1.5 * eff_s).clamp(10.0, 13.5),
        (PlotType::Industrial, _) => (6.0 + 1.2 * eff_s).clamp(5.5, 9.5),
        (PlotType::Apartments, _) => (5.2 + 1.0 * eff_s).clamp(4.8, 8.5),
        (PlotType::WaterfrontDock, _) => (4.5 + 0.9 * eff_s).clamp(4.2, 7.5),
        (PlotType::CivicReligious, _) => (7.5 + 1.2 * eff_s).clamp(7.0, 11.0),
        (PlotType::ForecourtTransit, _) => (6.5 + 1.0 * eff_s).clamp(6.0, 10.0),
        (_, PlotLayout::PerimeterBlock) => (1.4 + 0.3 * eff_s).clamp(1.2, 2.5),
        (_, PlotLayout::Scattered) => (5.2 + 1.4 * eff_s).clamp(4.8, 9.0),
        (_, PlotLayout::DeepInterior) => (4.8 + 1.0 * eff_s).clamp(4.5, 8.0),
        (_, PlotLayout::CentralLandmark) => (7.0 + 1.4 * eff_s).clamp(6.5, 10.5),
        _ => (2.6 + 0.7 * eff_s).clamp(2.4, 4.8),
    };

    let obb_fits = |obb: &Obb2D| -> bool {
        let c = obb.corners();
        // Center + all 4 corners + 4 edge midpoints strictly inside painted zone & clear of roads/water!
        let checks = [
            [obb.cx, obb.cz],
            c[0],
            c[1],
            c[2],
            c[3],
            [(c[0][0] + c[1][0]) * 0.5, (c[0][1] + c[1][1]) * 0.5],
            [(c[1][0] + c[2][0]) * 0.5, (c[1][1] + c[2][1]) * 0.5],
            [(c[2][0] + c[3][0]) * 0.5, (c[2][1] + c[3][1]) * 0.5],
            [(c[3][0] + c[0][0]) * 0.5, (c[3][1] + c[0][1]) * 0.5],
        ];
        for p in checks {
            if !point_in_poly(p[0], p[1], &zone_poly) {
                return false;
            }
            if pt_hits_road_or_water(p[0], p[1], 0.55) {
                return false;
            }
        }
        // Clear of existing scene buildings
        if existing_obbs.iter().any(|eb| eb.overlaps(obb, 1.4)) {
            return false;
        }
        true
    };

    struct Slot {
        obb: Obb2D,
        w_cells: i32,
        d_cells: i32,
        angle: f32,
        score: f32,
        is_central: bool,
        hash: u32,
    }
    let mut candidates: Vec<Slot> = Vec::new();
    let seed = cfg.seed.wrapping_mul(2654435761) ^ (area_m2 as u32);

    // 1. Central Landmark (Civic / Religious)
    if eff_layout == PlotLayout::CentralLandmark {
        let cx = zone_poly.iter().map(|p| p[0]).sum::<f32>() / zone_poly.len() as f32;
        let cz = zone_poly.iter().map(|p| p[1]).sum::<f32>() / zone_poly.len() as f32;
        let ux = primary_ux;
        let uz = [-ux[1], ux[0]];
        let angle = (-ux[1]).atan2(ux[0]);
        for &(wc_mul, dc_mul) in &[(1.35f32, 1.20f32), (1.05, 1.0), (0.85, 0.85)] {
            let wc = ((base_w_cells as f32 * wc_mul).round() as i32).clamp(2, 9);
            let dc = ((base_d_cells as f32 * dc_mul).round() as i32).clamp(2, 6);
            let obb = Obb2D::from_center_axes(cx, cz, wc as f32 * CELL_SIZE, dc as f32 * CELL_SIZE, ux, uz);
            if obb_fits(&obb) {
                candidates.push(Slot {
                    obb,
                    w_cells: wc,
                    d_cells: dc,
                    angle,
                    score: 1.5,
                    is_central: true,
                    hash: hash_u32(seed ^ 777),
                });
                break;
            }
        }
    }

    // 2. Perimeter / Street-Facing Packing (arc-length curved road marching FIRST, then non-road polygon edges!)
    if !matches!(eff_type, PlotType::CarPark | PlotType::CommonPark)
        && matches!(
            eff_layout,
            PlotLayout::RoadAdjacent
                | PlotLayout::PerimeterBlock
                | PlotLayout::SetBack
                | PlotLayout::CourtyardCluster
                | PlotLayout::CentralLandmark
                | PlotLayout::DeepInterior
        )
    {
        let base_sb_global = if let Some(sb) = cfg.setback_m {
            sb.clamp(0.0, 20.0)
        } else {
            match eff_layout {
                PlotLayout::RoadAdjacent | PlotLayout::PerimeterBlock => 0.2,
                PlotLayout::SetBack => (4.2 + 0.8 * eff_s).clamp(3.2, 7.5),
                PlotLayout::CourtyardCluster => 2.2,
                PlotLayout::DeepInterior => 2.6,
                PlotLayout::CentralLandmark => 3.5,
                _ => 1.5,
            }
        };

        // Pass 2A: True Arc-Length Curved-Road Marching along EVERY bordering vehicular road!
        // Ensures Apartments, Civic, and 1–4 house Residential plots conform smoothly to sweeping curved roads!
        let border_spans = find_bordering_curved_road_spans(&zone_poly, solved);
        for (spi, span) in border_spans.iter().enumerate() {
            let mut s = span.s0 + 1.0;
            let mut step_i = 0u32;
            let mut last_flush_obb: Option<Obb2D> = None;
            let is_flush_span = base_sb_global <= 1.25;
            while s + (min_w_cells as f32 * CELL_SIZE) <= span.s1 - 0.6 {
                let h = hash_u32(seed ^ ((spi as u32) << 11) ^ step_i.wrapping_mul(353));
                step_i += 1;
                let (wc, dc) = pick_cells_in_range(h);
                let sb_jit = if eff_layout == PlotLayout::SetBack {
                    ((h >> 6) % 4) as f32 * 0.40
                } else {
                    0.0
                };
                let target_sb = if is_flush_span { 0.06 } else { base_sb_global + sb_jit };
                let mut placed_here: Option<(Obb2D, i32, i32, f32, f32, f32)> = None;
                for &(twc, tdc, bonus) in &[(wc, dc, 0.0f32), (min_w_cells, min_d_cells, -0.08f32)] {
                    let bw = twc as f32 * CELL_SIZE;
                    let bd = tdc as f32 * CELL_SIZE;
                    if s + bw > span.s1 - 0.3 {
                        continue;
                    }
                    let (sobb, sang, _wedged, eff_s) = snap_building_to_curved_road(
                        span.road_idx,
                        span.side,
                        s + bw * 0.5,
                        bw,
                        bd,
                        target_sb,
                        if is_flush_span { last_flush_obb.as_ref() } else { None },
                        solved,
                    );
                    let r_pad = if is_flush_span { -0.05 } else { 0.35 };
                    let corners = sobb.corners();
                    let in_cnt = corners.iter().filter(|c| point_in_poly(c[0], c[1], &zone_poly)).count();
                    let ok_poly = if is_flush_span { in_cnt >= 2 } else { in_cnt >= 3 };
                    let ok = point_in_poly(sobb.cx, sobb.cz, &zone_poly)
                        && ok_poly
                        && !pt_hits_road_or_water(sobb.cx, sobb.cz, 0.0)
                        && corners.iter().all(|c| !pt_hits_road_or_water(c[0], c[1], r_pad))
                        && !existing_obbs.iter().any(|eb| eb.overlaps(&sobb, 1.4))
                        && !candidates.iter().any(|cs| cs.obb.overlaps(&sobb, if is_flush_span { -0.04 } else { min_gap * 0.5 }));
                    if ok {
                        placed_here = Some((sobb, twc, tdc, bonus + 0.14, sang, eff_s));
                        break;
                    }
                }
                if let Some((obb, twc, tdc, bonus, use_ang, eff_s)) = placed_here {
                    let bw = twc as f32 * CELL_SIZE;
                    if is_flush_span {
                        last_flush_obb = Some(obb);
                    }
                    candidates.push(Slot {
                        obb,
                        w_cells: twc,
                        d_cells: tdc,
                        angle: use_ang,
                        score: 1.24 + bonus,
                        is_central: false,
                        hash: h,
                    });
                    s = (eff_s + bw * 0.5).max(s + bw * 0.85) + if is_flush_span { 0.08 } else { min_gap + 0.15 };
                } else {
                    last_flush_obb = None;
                    s += 3.0;
                }
            }
        }

        // Pass 2B: Polygon edges (for non-road flanks, or zones with no bordering vehicular roads)
        for (ei, edge) in edges.iter().enumerate() {
            if edge.len < 7.5 || (edge.faces_road && !border_spans.is_empty()) {
                continue;
            }
            let base_sb = base_sb_global;
            let ux = [edge.tx, edge.tz];
            let uz = [edge.nx, edge.nz];
            let angle = (-ux[1]).atan2(ux[0]);
            let mut cursor = 1.4f32;
            let mut step_i = 0u32;
            let mut last_flush_obb: Option<Obb2D> = None;
            while cursor < edge.len - 5.5 {
                let h = hash_u32(seed ^ ((ei as u32) << 10) ^ step_i.wrapping_mul(313));
                step_i += 1;
                let (wc, dc) = pick_cells_in_range(h);
                let sb_jit = if eff_layout == PlotLayout::SetBack {
                    ((h >> 6) % 4) as f32 * 0.45
                } else {
                    0.0
                };
                let sb0 = base_sb + sb_jit;
                let mut placed_here: Option<(Obb2D, i32, i32, f32, f32)> = None;
                let is_flush_edge = edge.faces_road && sb0 <= 1.25;
                // Try primary size then smallest allowed size, and allow curved-road flush snapping or +1.6m inward nudge!
                for &(twc, tdc, bonus) in &[
                    (wc, dc, 0.0f32),
                    (min_w_cells, min_d_cells, -0.10f32),
                ] {
                    let bw = twc as f32 * CELL_SIZE;
                    let bd = tdc as f32 * CELL_SIZE;
                    let u_mid = cursor + bw * 0.5;
                    if u_mid + bw * 0.5 > edge.len - 0.6 {
                        continue;
                    }
                    if is_flush_edge {
                        let nom_cx = edge.a[0] + edge.tx * u_mid + edge.nx * (bd * 0.5);
                        let nom_cz = edge.a[1] + edge.tz * u_mid + edge.nz * (bd * 0.5);
                        let front_ang = (-edge.nx).atan2(-edge.nz);
                        let (sobb, sang, _wedged) = snap_flush_building_to_sidewalk(
                            nom_cx,
                            nom_cz,
                            bw,
                            bd,
                            front_ang,
                            last_flush_obb.as_ref(),
                            solved,
                        );
                        if !pt_hits_road_or_water(sobb.cx, sobb.cz, 0.0)
                            && point_in_poly(sobb.cx, sobb.cz, &zone_poly)
                            && sobb.corners().iter().all(|c| !pt_hits_road_or_water(c[0], c[1], -0.05))
                            && !existing_obbs.iter().any(|eb| eb.overlaps(&sobb, 1.5))
                        {
                            placed_here = Some((sobb, twc, tdc, bonus + 0.08, sang));
                            break;
                        }
                    }
                    for &sb_extra in &[0.0f32, 1.6f32] {
                        let sb = sb0 + sb_extra;
                        let cx = edge.a[0] + edge.tx * u_mid + edge.nx * (sb + bd * 0.5);
                        let cz = edge.a[1] + edge.tz * u_mid + edge.nz * (sb + bd * 0.5);
                        let obb = Obb2D::from_center_axes(cx, cz, bw, bd, ux, uz);
                        if obb_fits(&obb) {
                            placed_here = Some((obb, twc, tdc, bonus, angle));
                            break;
                        }
                    }
                    if placed_here.is_some() {
                        break;
                    }
                }
                if let Some((obb, twc, tdc, bonus, use_ang)) = placed_here {
                    let bw = twc as f32 * CELL_SIZE;
                    if is_flush_edge {
                        last_flush_obb = Some(obb);
                    }
                    candidates.push(Slot {
                        obb,
                        w_cells: twc,
                        d_cells: tdc,
                        angle: use_ang,
                        score: (if edge.faces_road { 1.15 } else { 0.82 }) + bonus,
                        is_central: false,
                        hash: h,
                    });
                    cursor += bw + if is_flush_edge { 0.16 } else { min_gap + 0.15 };
                } else {
                    last_flush_obb = None;
                    cursor += 3.0;
                }
            }
        }
    }

    // 3. Interior Grid / Deep Fill Pass (uses a fine candidate lattice so existing Hero buildings NEVER mask off an entire block!)
    let want_interior = match eff_type {
        PlotType::CarPark => area_m2 >= 950.0,
        PlotType::CommonPark => area_m2 >= 1600.0,
        _ => matches!(eff_layout, PlotLayout::DeepInterior | PlotLayout::Scattered) || area_m2 >= 620.0,
    };
    if want_interior {
        let ux = primary_ux;
        let uz = [-ux[1], ux[0]];
        let angle = (-ux[1]).atan2(ux[0]);
        let (mut u0, mut u1, mut v0, mut v1) = (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
        for p in &zone_poly {
            let pu = p[0] * ux[0] + p[1] * ux[1];
            let pv = p[0] * uz[0] + p[1] * uz[1];
            u0 = u0.min(pu);
            u1 = u1.max(pu);
            v0 = v0.min(pv);
            v1 = v1.max(pv);
        }
        let bw_min = min_w_cells as f32 * CELL_SIZE;
        let bd_min = min_d_cells as f32 * CELL_SIZE;
        let step_u = (bw_min * 0.65).clamp(4.5, 8.5);
        let step_v = (bd_min * 0.65).clamp(4.5, 8.5);
        let mut row = 0u32;
        let mut v = v0 + bd_min * 0.5 + 1.5;
        while v <= v1 - bd_min * 0.5 - 1.2 {
            let mut col = 0u32;
            let row_stagger = if row % 2 == 1 { step_u * 0.35 } else { 0.0 };
            let mut u = u0 + bw_min * 0.5 + 1.5 + row_stagger;
            while u <= u1 - bw_min * 0.5 - 1.2 {
                let h = hash_u32(seed ^ (row.wrapping_mul(193)) ^ (col.wrapping_mul(7919)));
                col += 1;
                let (wc, dc) = if matches!(eff_type, PlotType::CarPark | PlotType::CommonPark) {
                    (2, 2)
                } else {
                    pick_cells_in_range(h)
                };
                let cx = ux[0] * u + uz[0] * v;
                let cz = ux[1] * u + uz[1] * v;
                let obb = Obb2D::from_center_axes(cx, cz, wc as f32 * CELL_SIZE, dc as f32 * CELL_SIZE, ux, uz);
                if obb_fits(&obb) {
                    candidates.push(Slot {
                        obb,
                        w_cells: wc,
                        d_cells: dc,
                        angle,
                        score: 0.62 + ((h % 100) as f32) * 0.001,
                        is_central: false,
                        hash: h,
                    });
                } else if wc > min_w_cells || dc > min_d_cells {
                    let obb2 = Obb2D::from_center_axes(cx, cz, bw_min, bd_min, ux, uz);
                    if obb_fits(&obb2) {
                        candidates.push(Slot {
                            obb: obb2,
                            w_cells: min_w_cells,
                            d_cells: min_d_cells,
                            angle,
                            score: 0.58 + ((h % 100) as f32) * 0.001,
                            is_central: false,
                            hash: h ^ 31,
                        });
                    }
                }
                u += step_u;
            }
            v += step_v;
            row += 1;
        }
    }

    // Collect existing buildings whose centers already sit inside this painted zone!
    // That way manually placed houses inside a zone are respected AND receive exact cadastral lot boundaries.
    let existing_in_zone: Vec<Obb2D> = existing_obbs
        .iter()
        .copied()
        .filter(|eb| point_in_poly(eb.cx, eb.cz, &zone_poly))
        .collect();

    // Sort candidates & compute full non-overlapping set (`valid`), then select up to realistic urban budget
    // with balanced street-frontage distribution (so 1 house centers cleanly, 2 split evenly, 3 span the frontage,
    // and 3+1 places the 4th on the opposite side!).
    candidates.sort_by(|a, b| b.score.partial_cmp(&a.score).unwrap_or(std::cmp::Ordering::Equal));
    let nominal_area = (base_w_cells * base_d_cells) as f32 * CELL_SIZE * CELL_SIZE;
    let density = cfg.density.clamp(0.15, 1.0);
    let roof_coverage = match eff_type {
        PlotType::ResidentialSuburban => 0.24,
        PlotType::ResidentialTerrace => 0.34,
        PlotType::Apartments | PlotType::WaterfrontDock => 0.28,
        PlotType::Industrial => 0.30,
        PlotType::ForecourtTransit => 0.20,
        _ => 0.35,
    };
    let auto_cap = match eff_type {
        PlotType::CarPark => 0usize, // Standalone Car Park should stay pure parking + access road (no stray hut!)
        PlotType::CommonPark => 1usize,
        PlotType::CivicReligious => ((area_m2 / 1400.0).ceil() as usize).clamp(1, 3),
        _ => (((area_m2 * roof_coverage * density) / nominal_area.max(72.0)).round() as usize).clamp(1, 32),
    };
    let cap = if cfg.target_count > 0 { cfg.target_count } else { auto_cap };
    let want_new = cap.saturating_sub(existing_in_zone.len());

    let mut valid: Vec<Slot> = Vec::new();
    for c in candidates {
        if valid.iter().any(|p| p.obb.overlaps(&c.obb, min_gap)) {
            continue;
        }
        valid.push(c);
    }

    let zcx = zone_poly.iter().map(|p| p[0]).sum::<f32>() / zone_poly.len() as f32;
    let zcz = zone_poly.iter().map(|p| p[1]).sum::<f32>() / zone_poly.len() as f32;
    let chosen: Vec<Slot> = if want_new == 0 || valid.is_empty() {
        Vec::new()
    } else if want_new >= valid.len() {
        valid
    } else {
        let top_score = valid[0].score;
        let top_n = valid.iter().take_while(|c| c.score >= top_score - 0.14).count();
        if want_new <= top_n {
            // Evenly distribute `want_new` buildings along the primary street frontage (`primary_ux`)!
            let mut pool: Vec<Slot> = valid.into_iter().take(top_n).collect();
            let mut u_min = f32::INFINITY;
            let mut u_max = f32::NEG_INFINITY;
            for p in &zone_poly {
                let u = p[0] * primary_ux[0] + p[1] * primary_ux[1];
                u_min = u_min.min(u);
                u_max = u_max.max(u);
            }
            let mut picked: Vec<Slot> = Vec::with_capacity(want_new);
            for k in 0..want_new {
                let target_u = u_min + (u_max - u_min) * ((k as f32 + 0.5) / want_new as f32);
                let mut best_i = 0usize;
                let mut best_err = f32::INFINITY;
                for (i, c) in pool.iter().enumerate() {
                    let cu = c.obb.cx * primary_ux[0] + c.obb.cz * primary_ux[1];
                    let err = (cu - target_u).abs() - c.score * 2.0;
                    if err < best_err {
                        best_err = err;
                        best_i = i;
                    }
                }
                picked.push(pool.remove(best_i));
            }
            picked
        } else {
            // Take all top-tier street-frontage buildings, then pick remaining via farthest-point balance!
            let mut picked: Vec<Slot> = Vec::with_capacity(want_new);
            let mut rest: Vec<Slot> = Vec::new();
            for (i, c) in valid.into_iter().enumerate() {
                if i < top_n {
                    picked.push(c);
                } else {
                    rest.push(c);
                }
            }
            while picked.len() < want_new && !rest.is_empty() {
                let mut best_i = 0usize;
                let mut best_val = f32::NEG_INFINITY;
                for (i, cand) in rest.iter().enumerate() {
                    let min_d = picked
                        .iter()
                        .map(|ch| (ch.obb.cx - cand.obb.cx).hypot(ch.obb.cz - cand.obb.cz))
                        .fold(f32::INFINITY, f32::min);
                    let d_cent = (cand.obb.cx - zcx).hypot(cand.obb.cz - zcz);
                    let u_off = ((cand.obb.cx - zcx) * primary_ux[0] + (cand.obb.cz - zcz) * primary_ux[1]).abs();
                    let center_bonus = if picked.len() == top_n && want_new == top_n + 1 {
                        -(u_off / 38.0) * 0.45
                    } else {
                        0.0
                    };
                    let val = cand.score * 3.0 + (min_d / 40.0).min(1.2) * 0.75 - (d_cent / 140.0) * 0.18 + center_bonus;
                    if val > best_val {
                        best_val = val;
                        best_i = i;
                    }
                }
                picked.push(rest.remove(best_i));
            }
            picked
        }
    };
    let placed_obbs: Vec<Obb2D> = chosen.iter().map(|c| c.obb).collect();

    // 4. Write new buildings into scene.cells + scene.transforms at guaranteed non-colliding staging grid coords!
    let mut max_gx = 180i32;
    for k in scene.cells.keys() {
        if let Some((gx, _)) = parse_key(k) {
            max_gx = max_gx.max(gx);
        }
    }
    let mut stage_gx = max_gx + 6;
    let stage_gz = -40i32;

    let mut generated_bids: Vec<String> = Vec::with_capacity(chosen.len());
    let mut generated_stroke_uids: Vec<String> = Vec::new();
    let mut generated_wall_uids: Vec<String> = Vec::new();

    for (bi, c) in chosen.iter().enumerate() {
        let bw = c.w_cells as f32 * CELL_SIZE;
        let bd = c.d_cells as f32 * CELL_SIZE;
        let (btype, floors) = pick_building_for_plot(eff_type, bw, bd, c.is_central, c.hash);
        let bid = format!("az_{}_{}", cfg.seed, scene.transforms.len() + bi + 1);
        let gx0 = stage_gx;
        let gz0 = stage_gz;
        stage_gx += c.w_cells + 3;

        for dz in 0..c.d_cells {
            for dx in 0..c.w_cells {
                scene.cells.insert(
                    key_of(gx0 + dx, gz0 + dz),
                    CellData {
                        building_id: bid.clone(),
                        btype: btype.to_string(),
                        floors: Some(floors),
                        room_override: None,
                        floor_override: None,
                        cladding: None,
                        paint: None,
                        trim: None,
                        roof: None,
                        sign_text: None,
                        sign_tone: None,
                        door_overrides: None,
                    },
                );
                result.cells_added += 1;
            }
        }
        let lcx = (gx0 as f32 + c.w_cells as f32 * 0.5) * CELL_SIZE;
        let lcz = (gz0 as f32 + c.d_cells as f32 * 0.5) * CELL_SIZE;
        scene.transforms.insert(
            bid.clone(),
            BuildingTransform {
                ox: ((c.obb.cx - lcx) * 100.0).round() / 100.0,
                oy: 0.0,
                oz: ((c.obb.cz - lcz) * 100.0).round() / 100.0,
                angle: (c.angle * 10000.0).round() / 10000.0,
            },
        );
        generated_bids.push(bid);
        result.buildings_added += 1;
    }

    // 5. Exact Polygonal Cadastral Property-Lot Subdivision & Zone-Specific Carpark / Yard / Garden Allocation!
    //    - 1 building in zone -> owns ENTIRE zone boundary (Commercial/Industrial sub-split cleanly into carpark + yard!).
    //    - 2 buildings -> cleanly divided into 2 balanced parcels.
    //    - 3 road-facing buildings -> 3 full-depth strips extending straight to the back edge of the zone.
    //    - 3 road-facing + 1 opposite-side -> front 3 split front ~1/2, single opposite-side building gets ~1/2 the zone!
    //    - Back-to-back seams carve zone-scaled alleys/footpaths; optional side ginnels stop cleanly at T-junctions!
    if cfg.carve_yards {
        let clip_poly_halfplane = |poly: &[[f32; 2]], orig: [f32; 2], keep_n: [f32; 2]| -> Vec<[f32; 2]> {
            if poly.len() < 3 {
                return Vec::new();
            }
            let sdist = |p: [f32; 2]| -> f32 { (p[0] - orig[0]) * keep_n[0] + (p[1] - orig[1]) * keep_n[1] };
            let mut out: Vec<[f32; 2]> = Vec::with_capacity(poly.len() + 2);
            let n = poly.len();
            for i in 0..n {
                let a = poly[i];
                let b = poly[(i + 1) % n];
                let da = sdist(a);
                let db = sdist(b);
                let ina = da >= -1e-4;
                let inb = db >= -1e-4;
                if ina {
                    out.push(a);
                }
                if ina != inb {
                    let denom = da - db;
                    if denom.abs() > 1e-6 {
                        let t = (da / denom).clamp(0.0, 1.0);
                        out.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
                    }
                }
            }
            let mut clean: Vec<[f32; 2]> = Vec::with_capacity(out.len());
            for p in out {
                if clean.last().map(|l| (l[0] - p[0]).hypot(l[1] - p[1]) > 0.18).unwrap_or(true) {
                    clean.push(p);
                }
            }
            if clean.len() > 2
                && (clean[0][0] - clean.last().unwrap()[0]).hypot(clean[0][1] - clean.last().unwrap()[1]) < 0.18
            {
                clean.pop();
            }
            clean
        };

        let obb_support = |ob: &Obb2D, dir: [f32; 2]| -> f32 {
            ob.hw * (ob.ux[0] * dir[0] + ob.ux[1] * dir[1]).abs()
                + ob.hd * (ob.uz[0] * dir[0] + ob.uz[1] * dir[1]).abs()
        };

        let poly_area_2d = |poly: &[[f32; 2]]| -> f32 {
            if poly.len() < 3 {
                return 0.0;
            }
            let mut a2 = 0.0f32;
            for i in 0..poly.len() {
                let p = poly[i];
                let q = poly[(i + 1) % poly.len()];
                a2 += p[0] * q[1] - q[0] * p[1];
            }
            a2.abs() * 0.5
        };

        let poly_spans_uv = |poly: &[[f32; 2]], ux: [f32; 2], uz: [f32; 2]| -> (f32, f32) {
            let (mut u0, mut u1, mut v0, mut v1) =
                (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
            for p in poly {
                let u = p[0] * ux[0] + p[1] * ux[1];
                let v = p[0] * uz[0] + p[1] * uz[1];
                u0 = u0.min(u);
                u1 = u1.max(u);
                v0 = v0.min(v);
                v1 = v1.max(v);
            }
            ((u1 - u0).max(0.0), (v1 - v0).max(0.0))
        };

        // Axis-aware cadastral bisector between building `bi` and building `bj`:
        // Returns `(origin, keep_normal_for_bi, is_back_to_back)`
        let cadastral_bisector = |bi: &Obb2D, bj: &Obb2D| -> ([f32; 2], [f32; 2], bool) {
            let dv = [bj.cx - bi.cx, bj.cz - bi.cz];
            let par = (bi.ux[0] * bj.ux[0] + bi.ux[1] * bj.ux[1]).abs();
            if par >= 0.84 {
                let du = dv[0] * bi.ux[0] + dv[1] * bi.ux[1];
                let dw = dv[0] * bi.uz[0] + dv[1] * bi.uz[1];
                if dw.abs() >= bi.hd + bj.hd + 2.8 {
                    let s = if dw >= 0.0 { 1.0 } else { -1.0 };
                    let dir = [bi.uz[0] * s, bi.uz[1] * s];
                    let wi = bi.cx * dir[0] + bi.cz * dir[1] + obb_support(bi, dir);
                    let wj = bj.cx * dir[0] + bj.cz * dir[1] - obb_support(bj, dir);
                    let w_mid = (wi + wj) * 0.5;
                    return ([dir[0] * w_mid, dir[1] * w_mid], [-dir[0], -dir[1]], true);
                }
                if du.abs() > dw.abs() * 0.85 {
                    let s = if du >= 0.0 { 1.0 } else { -1.0 };
                    let dir = [bi.ux[0] * s, bi.ux[1] * s];
                    let ui = bi.cx * dir[0] + bi.cz * dir[1] + obb_support(bi, dir);
                    let uj = bj.cx * dir[0] + bj.cz * dir[1] - obb_support(bj, dir);
                    let u_mid = (ui + uj) * 0.5;
                    return ([dir[0] * u_mid, dir[1] * u_mid], [-dir[0], -dir[1]], false);
                }
            }
            let l = dv[0].hypot(dv[1]).max(1e-4);
            let dir = [dv[0] / l, dv[1] / l];
            let ri = obb_support(bi, dir);
            let rj = obb_support(bj, dir);
            let mid_t = ri + ((l - ri - rj) * 0.5).max(0.2);
            let is_btb = (bi.uz[0] * bj.uz[0] + bi.uz[1] * bj.uz[1]) < -0.5;
            ([bi.cx + dir[0] * mid_t, bi.cz + dir[1] * mid_t], [-dir[0], -dir[1]], is_btb)
        };

        let clip_line_to_poly = |orig: [f32; 2], tang: [f32; 2], poly: &[[f32; 2]]| -> Option<([f32; 2], [f32; 2])> {
            let mut ts: Vec<f32> = Vec::new();
            let n = poly.len();
            for i in 0..n {
                let a = poly[i];
                let b = poly[(i + 1) % n];
                let ex = b[0] - a[0];
                let ez = b[1] - a[1];
                let den = tang[0] * ez - tang[1] * ex;
                if den.abs() < 1e-5 {
                    continue;
                }
                let qx = a[0] - orig[0];
                let qz = a[1] - orig[1];
                let t = (qx * ez - qz * ex) / den;
                let u = (qx * tang[1] - qz * tang[0]) / den;
                if u >= -0.005 && u <= 1.005 {
                    ts.push(t);
                }
            }
            if ts.len() < 2 {
                return None;
            }
            ts.sort_by(|a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
            let mut best: Option<(f32, f32)> = None;
            for k in 0..(ts.len() - 1) {
                let tm = (ts[k] + ts[k + 1]) * 0.5;
                let mp = [orig[0] + tang[0] * tm, orig[1] + tang[1] * tm];
                if point_in_poly(mp[0], mp[1], poly) {
                    let span = ts[k + 1] - ts[k];
                    if best.map(|b| span > (b.1 - b.0)).unwrap_or(true) {
                        best = Some((ts[k], ts[k + 1]));
                    }
                }
            }
            best.map(|(t0, t1)| (
                [orig[0] + tang[0] * t0, orig[1] + tang[1] * t0],
                [orig[0] + tang[0] * t1, orig[1] + tang[1] * t1],
            ))
        };

        // Clean in-parcel single-cut carpark splitter: carves a strictly convex, road-accessible multi-row carpark
        // (`min_a..max_a`) strictly clear of building `ob`, returning `(carpark_poly, remaining_yard_poly)`!
        let split_parcel_for_carpark = |parcel: &[[f32; 2]], ob: &Obb2D, min_a: f32, max_a: f32| -> Option<(Vec<[f32; 2]>, Vec<[f32; 2]>)> {
            let ux = ob.ux;
            let uz = ob.uz;
            // Try building-free half-spaces: right side (+u), left side (-u), rear (+v), front (-v)
            // Strongly prefer road-adjacent side flanks first so delivery yards sit behind the building!
            let cands: [([f32; 2], f32, f32); 4] = [
                (ux, ob.hw + 1.8, 1.25),
                ([-ux[0], -ux[1]], ob.hw + 1.8, 1.25),
                (uz, ob.hd + 2.2, 0.95),
                ([-uz[0], -uz[1]], ob.hd + 2.2, 0.90),
            ];
            let mut best: Option<(f32, Vec<[f32; 2]>, Vec<[f32; 2]>)> = None;
            for (n_cp, min_off, pref) in cands {
                let mut max_proj = f32::NEG_INFINITY;
                for p in parcel {
                    let pr = (p[0] - ob.cx) * n_cp[0] + (p[1] - ob.cz) * n_cp[1];
                    max_proj = max_proj.max(pr);
                }
                if max_proj - min_off < 11.8 {
                    continue;
                }
                let orig_full = [ob.cx + n_cp[0] * min_off, ob.cz + n_cp[1] * min_off];
                let full_cp = clip_poly_halfplane(parcel, orig_full, n_cp);
                let full_a = poly_area_2d(&full_cp);
                if full_a < min_a {
                    continue;
                }
                // If candidate exceeds budget `max_a`, binary-search the dividing line outward along `n_cp`!
                let mut chosen_off = min_off;
                if full_a > max_a {
                    let mut lo = min_off;
                    let mut hi = (max_proj - 11.6).max(min_off);
                    for _ in 0..10 {
                        let mid = (lo + hi) * 0.5;
                        let o = [ob.cx + n_cp[0] * mid, ob.cz + n_cp[1] * mid];
                        let a = poly_area_2d(&clip_poly_halfplane(parcel, o, n_cp));
                        if a > max_a {
                            lo = mid;
                        } else {
                            hi = mid;
                        }
                    }
                    chosen_off = hi;
                }
                let split_orig = [ob.cx + n_cp[0] * chosen_off, ob.cz + n_cp[1] * chosen_off];
                let cp_poly = clip_poly_halfplane(parcel, split_orig, n_cp);
                let yd_poly = clip_poly_halfplane(parcel, split_orig, [-n_cp[0], -n_cp[1]]);
                let cp_a = poly_area_2d(&cp_poly);
                let yd_a = poly_area_2d(&yd_poly);
                if cp_poly.len() < 3 || yd_poly.len() < 3 || cp_a < min_a || yd_a < 110.0 {
                    continue;
                }
                if !point_in_poly(ob.cx, ob.cz, &yd_poly) {
                    continue;
                }
                let (su, sv) = poly_spans_uv(&cp_poly, ux, uz);
                if su.min(sv) < 11.2 || su.max(sv) < 12.2 {
                    continue;
                }
                // Bonus if this carpark touches a road edge for natural vehicle access!
                let road_touch = cp_poly
                    .iter()
                    .any(|p| pt_hits_road_or_water(p[0], p[1], 3.5));
                let score = cp_a * pref * if road_touch { 1.22 } else { 1.0 };
                if best.as_ref().map(|b| score > b.0).unwrap_or(true) {
                    best = Some((score, cp_poly, yd_poly));
                }
            }
            best.map(|(_, cp, yd)| (cp, yd))
        };

        // Combine newly placed buildings AND any manually placed buildings already inside `zone_poly`!
        let mut zone_obbs: Vec<Obb2D> = placed_obbs.clone();
        zone_obbs.extend(existing_in_zone.iter().copied());

        if eff_type == PlotType::CarPark {
            let uid = format!("az_cp_{}_{}", cfg.seed, scene.strokes.len() + 1);
            scene.strokes.push(Stroke {
                uid: uid.clone(),
                kind: "poly".into(),
                closed: true,
                ground_type: "carpark".into(),
                width: None,
                points: Some(zone_poly.iter().map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 }).collect()),
                nodes: None,
                no_auto_wfc: false,
            });
            generated_stroke_uids.push(uid);
            result.yards_added += 1;
            result.lot_areas.push(area_m2);
            // Nail the vehicle access road straight from the nearest street into this Car Park's driving aisle!
            if let Some(rd_uid) = emit_carpark_access_road(
                scene,
                solved,
                &zone_poly,
                &existing_obbs,
                &placed_obbs,
                cfg.seed,
            ) {
                generated_stroke_uids.push(rd_uid);
                result.paths_added += 1;
            }
        } else if eff_type == PlotType::CommonPark && zone_obbs.is_empty() {
            let uid = format!("az_pk_{}_{}", cfg.seed, scene.strokes.len() + 1);
            scene.strokes.push(Stroke {
                uid: uid.clone(),
                kind: "poly".into(),
                closed: true,
                ground_type: "grass_garden".into(),
                width: None,
                points: Some(zone_poly.iter().map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 }).collect()),
                nodes: None,
                no_auto_wfc: false,
            });
            generated_stroke_uids.push(uid);
            result.yards_added += 1;
            result.lot_areas.push(area_m2);
        } else if !zone_obbs.is_empty() {
            struct CorridorSpec {
                orig: [f32; 2],
                norm: [f32; 2],
                width: f32,
                half_inset: f32,
                ground_type: &'static str,
                p0: [f32; 2],
                p1: [f32; 2],
                is_btb: bool,
            }
            let mut corridors: Vec<CorridorSpec> = Vec::new();
            let mut btb_corridor_pairs: HashSet<(usize, usize)> = HashSet::new();
            let mut side_path_pairs: HashSet<(usize, usize)> = HashSet::new();

            // A) Discover back-to-back dividing corridors (footpath for Residential, service alley for Commercial, haulage lane for Industrial!)
            if zone_obbs.len() >= 2 && cfg.inner_walls {
                for i in 0..zone_obbs.len() {
                    for j in (i + 1)..zone_obbs.len() {
                        let (orig, keep_n, is_btb) = cadastral_bisector(&zone_obbs[i], &zone_obbs[j]);
                        if !is_btb {
                            continue;
                        }
                        let mut n = keep_n;
                        if n[0] < -1e-4 || (n[0].abs() <= 1e-4 && n[1] < 0.0) {
                            n = [-n[0], -n[1]];
                        }
                        let off = orig[0] * n[0] + orig[1] * n[1];
                        let already = corridors.iter().any(|c| {
                            let dot = (c.norm[0] * n[0] + c.norm[1] * n[1]).abs();
                            let c_off = c.orig[0] * n[0] + c.orig[1] * n[1];
                            dot > 0.96 && (c_off - off).abs() < 4.5
                        });
                        if already {
                            btb_corridor_pairs.insert((i, j));
                            continue;
                        }
                        let tang = [-n[1], n[0]];
                        if let Some((p0, p1)) = clip_line_to_poly(orig, tang, &zone_poly) {
                            let span_len = (p1[0] - p0[0]).hypot(p1[1] - p0[1]);
                            let (c_w, c_gt) = match eff_type {
                                PlotType::Industrial | PlotType::ForecourtTransit => (4.2f32, "pavement"),
                                PlotType::WaterfrontDock => (3.8f32, "pavement"),
                                PlotType::Commercial | PlotType::Auto => (3.6f32, "pavement"),
                                PlotType::ResidentialTerrace
                                | PlotType::ResidentialSemi
                                | PlotType::GatedCommunity
                                | PlotType::Apartments => (3.6f32, "pavement"),
                                _ => (3.4f32, "pavement"),
                            };
                            let w_half = c_w * 0.5;
                            let steps = ((span_len / 2.0).ceil() as usize).max(4);
                            let clear = (1..steps).all(|k| {
                                let t = k as f32 / steps as f32;
                                let wx = p0[0] + (p1[0] - p0[0]) * t;
                                let wz = p0[1] + (p1[1] - p0[1]) * t;
                                !zone_obbs.iter().any(|ob| ob.contains_padded(wx, wz, w_half + 0.5))
                                    && !existing_obbs.iter().any(|eb| eb.contains_padded(wx, wz, w_half + 0.5))
                            });
                            if span_len >= 16.0 && clear {
                                corridors.push(CorridorSpec {
                                    orig,
                                    norm: n,
                                    width: c_w,
                                    half_inset: w_half + 0.28,
                                    ground_type: c_gt,
                                    p0,
                                    p1,
                                    is_btb: true,
                                });
                                btb_corridor_pairs.insert((i, j));
                            }
                        }
                    }
                }

                // B) Optional side pedestrian cut-through ("ginnel") ONLY on Residential/Terrace/Apartments/Commercial blocks (>= 4 bldgs),
                //    strictly clipped to STOP at any back-to-back corridor (clean T-junction, NEVER slicing through the opposite-side house's lot!)
                let allow_ginnel = matches!(
                    eff_type,
                    PlotType::ResidentialSuburban
                        | PlotType::ResidentialTerrace
                        | PlotType::ResidentialSemi
                        | PlotType::GatedCommunity
                        | PlotType::Apartments
                        | PlotType::Commercial
                );
                if allow_ginnel && zone_obbs.len() >= 4 && corridors.len() < 2 {
                    let btb_snapshot: Vec<([f32; 2], [f32; 2])> = corridors
                        .iter()
                        .filter(|c| c.is_btb)
                        .map(|c| (c.orig, c.norm))
                        .collect();
                    let mut side_cands: Vec<(usize, usize, [f32; 2], [f32; 2], [f32; 2], [f32; 2])> = Vec::new();
                    for i in 0..zone_obbs.len() {
                        for j in (i + 1)..zone_obbs.len() {
                            let (orig, keep_n, is_btb) = cadastral_bisector(&zone_obbs[i], &zone_obbs[j]);
                            if is_btb {
                                continue;
                            }
                            let d_ij = (zone_obbs[i].cx - zone_obbs[j].cx).hypot(zone_obbs[i].cz - zone_obbs[j].cz);
                            if d_ij > 28.0 {
                                continue;
                            }
                            // Restrict the ginnel clip polygon strictly to the SAME side of any back-to-back alley as `(i, j)`!
                            let mut clip_domain = zone_poly.clone();
                            let mx = (zone_obbs[i].cx + zone_obbs[j].cx) * 0.5;
                            let mz = (zone_obbs[i].cz + zone_obbs[j].cz) * 0.5;
                            for &(bo, bn) in &btb_snapshot {
                                let sd = (mx - bo[0]) * bn[0] + (mz - bo[1]) * bn[1];
                                let keep = if sd >= 0.0 { bn } else { [-bn[0], -bn[1]] };
                                let clipped = clip_poly_halfplane(&clip_domain, bo, keep);
                                if clipped.len() >= 3 {
                                    clip_domain = clipped;
                                }
                            }
                            let tang = [-keep_n[1], keep_n[0]];
                            if let Some((p0, p1)) = clip_line_to_poly(orig, tang, &clip_domain) {
                                let sl = (p1[0] - p0[0]).hypot(p1[1] - p0[1]);
                                if sl >= 14.0 {
                                    let steps = ((sl / 2.0).ceil() as usize).max(4);
                                    let ok = (1..steps).all(|k| {
                                        let t = k as f32 / steps as f32;
                                        let wx = p0[0] + (p1[0] - p0[0]) * t;
                                        let wz = p0[1] + (p1[1] - p0[1]) * t;
                                        !zone_obbs.iter().any(|ob| ob.contains_padded(wx, wz, 1.5))
                                    });
                                    if ok {
                                        side_cands.push((i, j, orig, keep_n, p0, p1));
                                    }
                                }
                            }
                        }
                    }
                    if let Some(&(si, sj, orig, norm, p0, p1)) = side_cands.get((seed as usize) % side_cands.len().max(1)) {
                        corridors.push(CorridorSpec {
                            orig,
                            norm,
                            width: 3.4,
                            half_inset: 1.95,
                            ground_type: "pavement",
                            p0,
                            p1,
                            is_btb: false,
                        });
                        side_path_pairs.insert((si, sj));
                    }
                }
            }

            // Emit all back-alley / haulage-lane / T-footpath strokes!
            for (ci, cor) in corridors.iter().enumerate() {
                let uid = format!("az_path_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, ci);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: false,
                    ground_type: cor.ground_type.to_string(),
                    width: Some(cor.width),
                    points: Some(vec![
                        Pt2 { x: (cor.p0[0] * 10.0).round() / 10.0, z: (cor.p0[1] * 10.0).round() / 10.0 },
                        Pt2 { x: (cor.p1[0] * 10.0).round() / 10.0, z: (cor.p1[1] * 10.0).round() / 10.0 },
                    ]),
                    nodes: None,
                    no_auto_wfc: false,
                });
                generated_stroke_uids.push(uid);
                result.paths_added += 1;
            }

            // C) Build exact polygonal cadastral parcel `lot_polys[i]` for EACH building `i` in `zone_obbs`!
            let mut lot_polys: Vec<Vec<[f32; 2]>> = Vec::with_capacity(zone_obbs.len());
            for i in 0..zone_obbs.len() {
                let mut lot = zone_poly.clone();
                for j in 0..zone_obbs.len() {
                    if i == j {
                        continue;
                    }
                    let (mut orig, keep_n, is_btb) = cadastral_bisector(&zone_obbs[i], &zone_obbs[j]);
                    let pair_key = (i.min(j), i.max(j));
                    let mut half_inset = 0.0f32;
                    if is_btb && btb_corridor_pairs.contains(&pair_key) {
                        for cor in &corridors {
                            if cor.is_btb && (cor.norm[0] * keep_n[0] + cor.norm[1] * keep_n[1]).abs() > 0.94 {
                                let d_line = ((orig[0] - cor.orig[0]) * cor.norm[0] + (orig[1] - cor.orig[1]) * cor.norm[1]).abs();
                                if d_line < 4.5 {
                                    orig = cor.orig;
                                    half_inset = cor.half_inset;
                                    break;
                                }
                            }
                        }
                    } else if !is_btb && side_path_pairs.contains(&pair_key) {
                        half_inset = 1.95;
                    }
                    if half_inset > 0.0 {
                        orig = [orig[0] + keep_n[0] * half_inset, orig[1] + keep_n[1] * half_inset];
                    }
                    let cand = clip_poly_halfplane(&lot, orig, keep_n);
                    if cand.len() >= 3 && point_in_poly(zone_obbs[i].cx, zone_obbs[i].cz, &cand) {
                        lot = cand;
                    }
                }
                let la = poly_area_2d(&lot);
                result.lot_areas.push(la);
                lot_polys.push(lot);
            }

            // D) Zone-Specific Cadastral Ground Allocation (Carparks + Service/Storage Yards / Gardens / Plazas / Docks!)
            //    Process largest parcels first when allocating bounded multi-row carparks so big parcels
            //    (e.g. 1-building Commercial/Industrial or the ~1/2-zone back parcel!) cleanly split into Carpark + Yard!
            let (max_cp_count, max_cp_total_area, max_cp_single, min_cp_parcel_a, min_cp_lot_a): (usize, f32, f32, f32, f32) = match eff_type {
                PlotType::Commercial | PlotType::Auto => (
                    if zone_obbs.len() >= 2 { 2 } else { 1 },
                    (area_m2 * 0.40).min(1550.0),
                    (area_m2 * 0.36).clamp(320.0, 1200.0),
                    420.0,
                    165.0,
                ),
                PlotType::Industrial => (
                    if area_m2 >= 720.0 { 1 } else { 0 },
                    (area_m2 * 0.22).min(680.0),
                    (area_m2 * 0.22).clamp(200.0, 680.0),
                    680.0,
                    165.0,
                ),
                PlotType::ForecourtTransit => (
                    1,
                    (area_m2 * 0.34).min(900.0),
                    (area_m2 * 0.34).clamp(240.0, 900.0),
                    450.0,
                    160.0,
                ),
                PlotType::Apartments => (
                    1,
                    (area_m2 * 0.26).min(850.0),
                    (area_m2 * 0.26).clamp(220.0, 850.0),
                    560.0,
                    165.0,
                ),
                PlotType::CivicReligious => (
                    if area_m2 >= 1100.0 { 1 } else { 0 },
                    (area_m2 * 0.20).min(620.0),
                    (area_m2 * 0.20).clamp(200.0, 620.0),
                    850.0,
                    165.0,
                ),
                _ => (0, 0.0, 0.0, f32::INFINITY, f32::INFINITY),
            };

            let mut order: Vec<usize> = (0..lot_polys.len()).collect();
            order.sort_by(|&a, &b| {
                result.lot_areas[b]
                    .partial_cmp(&result.lot_areas[a])
                    .unwrap_or(std::cmp::Ordering::Equal)
            });

            let mut cp_count_used = 0usize;
            let mut cp_area_used = 0.0f32;
            let mut emitted_lots: Vec<(Vec<[f32; 2]>, &'static str)> = Vec::with_capacity(lot_polys.len() + 2);

            for li in order {
                let lot = &lot_polys[li];
                let la = poly_area_2d(lot);
                if lot.len() < 3 || la < 32.0 {
                    continue;
                }
                let h = hash_u32(seed ^ (li as u32).wrapping_mul(997));
                let default_gt: &'static str = match eff_type {
                    PlotType::ResidentialSuburban | PlotType::ResidentialSemi | PlotType::GatedCommunity => "grass_garden",
                    PlotType::ResidentialTerrace => if h % 4 == 0 { "common_plaza" } else { "grass_garden" },
                    PlotType::Commercial | PlotType::Auto => if la < 175.0 && h % 2 == 0 { "common_plaza" } else { "concrete_yard" },
                    PlotType::Industrial | PlotType::ForecourtTransit => "concrete_yard",
                    PlotType::WaterfrontDock => "dock_apron",
                    PlotType::Apartments => if h % 3 == 0 { "common_plaza" } else { "grass_garden" },
                    PlotType::CivicReligious => if la < 260.0 { "common_plaza" } else { "grass_garden" },
                    PlotType::CommonPark => "grass_garden",
                    PlotType::CarPark => "carpark",
                };

                let rem_cp_budget = (max_cp_total_area - cp_area_used).min(max_cp_single);
                if cp_count_used < max_cp_count && la >= min_cp_parcel_a && rem_cp_budget >= min_cp_lot_a {
                    if let Some((cp_poly, yd_poly)) =
                        split_parcel_for_carpark(lot, &zone_obbs[li], min_cp_lot_a, rem_cp_budget)
                    {
                        cp_area_used += poly_area_2d(&cp_poly);
                        cp_count_used += 1;
                        emitted_lots.push((cp_poly, "carpark"));
                        emitted_lots.push((yd_poly, default_gt));
                        continue;
                    }
                }
                emitted_lots.push((lot.clone(), default_gt));
            }

            // Emit every parcel & sub-lot ground polygon stroke!
            for (lot, ground_type) in &emitted_lots {
                let uid = format!(
                    "{}_{}_{}",
                    if *ground_type == "carpark" { "az_cp" } else { "az_lot" },
                    cfg.seed,
                    scene.strokes.len() + 1
                );
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: true,
                    ground_type: (*ground_type).to_string(),
                    width: None,
                    points: Some(
                        lot.iter()
                            .map(|p| Pt2 {
                                x: (p[0] * 10.0).round() / 10.0,
                                z: (p[1] * 10.0).round() / 10.0,
                            })
                            .collect(),
                    ),
                    nodes: None,
                    no_auto_wfc: cfg.inner_walls && emitted_lots.len() >= 2,
                });
                generated_stroke_uids.push(uid);
                result.yards_added += 1;
                // Automatically connect Commercial/Apartments/Civic carpark sub-lots straight to the nearest road!
                if *ground_type == "carpark" {
                    if let Some(rd_uid) = emit_carpark_access_road(
                        scene,
                        solved,
                        lot,
                        &existing_obbs,
                        &placed_obbs,
                        cfg.seed,
                    ) {
                        generated_stroke_uids.push(rd_uid);
                        result.paths_added += 1;
                    }
                }
            }

            // 6. Emit crisp inner property boundary fences / low walls / hedges along EVERY interior lot seam!
            //    (Breaks cleanly around building walls & roads, and adds rear gate openings along alleys/footpaths!)
            if cfg.inner_walls && emitted_lots.len() >= 2 {
                let on_outer_zone_edge = |mx: f32, mz: f32| -> bool {
                    for k in 0..zone_poly.len() {
                        let a = zone_poly[k];
                        let b = zone_poly[(k + 1) % zone_poly.len()];
                        if pt_seg_dist(mx, mz, a[0], a[1], b[0], b[1]) < 0.85 {
                            return true;
                        }
                    }
                    false
                };

                let gate_gap_w = match eff_type {
                    PlotType::Industrial | PlotType::WaterfrontDock | PlotType::ForecourtTransit => 4.2f32,
                    PlotType::Commercial | PlotType::Auto => 3.4f32,
                    _ => 2.4f32,
                };

                let mut placed_segs: Vec<([f32; 2], [f32; 2])> = Vec::new();
                let mut emit_fence_run = |a: [f32; 2], b: [f32; 2], wt: &str, add_gate_gap: bool| {
                    let len = (b[0] - a[0]).hypot(b[1] - a[1]);
                    if len < 1.6 {
                        return;
                    }
                    let steps = ((len / 0.9).ceil() as usize).max(3);
                    let mut run_s: Option<f32> = None;
                    let mut spans: Vec<([f32; 2], [f32; 2])> = Vec::new();
                    for k in 0..steps {
                        let t0 = k as f32 / steps as f32;
                        let t1 = (k + 1) as f32 / steps as f32;
                        let tm = (t0 + t1) * 0.5;
                        let wx = a[0] + (b[0] - a[0]) * tm;
                        let wz = a[1] + (b[1] - a[1]) * tm;
                        let blocked = placed_obbs.iter().any(|ob| ob.contains_padded(wx, wz, 0.45))
                            || existing_obbs.iter().any(|eb| eb.contains_padded(wx, wz, 0.45))
                            || pt_hits_road_or_water(wx, wz, 0.35);
                        if !blocked {
                            if run_s.is_none() {
                                run_s = Some(t0);
                            }
                        } else if let Some(st) = run_s.take() {
                            spans.push((
                                [a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st],
                                [a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0],
                            ));
                        }
                    }
                    if let Some(st) = run_s {
                        spans.push(([a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st], b));
                    }

                    for (sa, sb) in spans {
                        let sl = (sb[0] - sa[0]).hypot(sb[1] - sa[1]);
                        if sl < 1.8 {
                            continue;
                        }
                        let ma = [(sa[0] + sb[0]) * 0.5, (sa[1] + sb[1]) * 0.5];
                        let sdir = [(sb[0] - sa[0]) / sl, (sb[1] - sa[1]) / sl];
                        // 3x Player Width (>= 3.0m) anti-tight-corridor rule: never place a fence parallel within <3.0m of another fence!
                        if placed_segs.iter().any(|(pa, pb)| {
                            let pl = (pb[0] - pa[0]).hypot(pb[1] - pa[1]).max(1e-4);
                            let pdir = [(pb[0] - pa[0]) / pl, (pb[1] - pa[1]) / pl];
                            let par = (sdir[0] * pdir[0] + sdir[1] * pdir[1]).abs();
                            let d = pt_seg_dist(ma[0], ma[1], pa[0], pa[1], pb[0], pb[1]);
                            d < 1.2 || (par > 0.68 && d < 3.0)
                        }) {
                            continue;
                        }
                        let push_w = |p0: [f32; 2], p1: [f32; 2], scene: &mut Scene, placed_segs: &mut Vec<([f32; 2], [f32; 2])>, generated_wall_uids: &mut Vec<String>, walls_added: &mut usize| {
                            if (p1[0] - p0[0]).hypot(p1[1] - p0[1]) < 1.4 {
                                return;
                            }
                            let uid = format!("az_w_{}_{}", cfg.seed, scene.walls.len() + 1);
                            scene.walls.push(WallStroke {
                                uid: uid.clone(),
                                kind: "poly".into(),
                                wall_type: wt.to_string(),
                                points: Some(vec![
                                    Pt2 { x: (p0[0] * 10.0).round() / 10.0, z: (p0[1] * 10.0).round() / 10.0 },
                                    Pt2 { x: (p1[0] * 10.0).round() / 10.0, z: (p1[1] * 10.0).round() / 10.0 },
                                ]),
                                nodes: None,
                                panel_width: None,
                            });
                            placed_segs.push((p0, p1));
                            generated_wall_uids.push(uid);
                            *walls_added += 1;
                        };

                        if add_gate_gap && sl >= gate_gap_w + 4.0 {
                            let dx = (sb[0] - sa[0]) / sl;
                            let dz = (sb[1] - sa[1]) / sl;
                            let gh = gate_gap_w * 0.5;
                            let g0 = [sa[0] + dx * (sl * 0.5 - gh), sa[1] + dz * (sl * 0.5 - gh)];
                            let g1 = [sa[0] + dx * (sl * 0.5 + gh), sa[1] + dz * (sl * 0.5 + gh)];
                            push_w(sa, g0, scene, &mut placed_segs, &mut generated_wall_uids, &mut result.walls_added);
                            push_w(g1, sb, scene, &mut placed_segs, &mut generated_wall_uids, &mut result.walls_added);
                        } else {
                            push_w(sa, sb, scene, &mut placed_segs, &mut generated_wall_uids, &mut result.walls_added);
                        }
                    }
                };

                for (li, (lot, gt)) in emitted_lots.iter().enumerate() {
                    // M5/M6: Keep Apartments shared estate plazas & Civic churchyards OPEN (no jagged interior Voronoi walls!)
                    // Only frame vehicular `carpark` edges with low `knee_rail`!
                    if matches!(eff_type, PlotType::Apartments | PlotType::CivicReligious) && *gt != "carpark" {
                        continue;
                    }
                    let n = lot.len();
                    for ei in 0..n {
                        let a = lot[ei];
                        let b = lot[(ei + 1) % n];
                        let mx = (a[0] + b[0]) * 0.5;
                        let mz = (a[1] + b[1]) * 0.5;
                        if on_outer_zone_edge(mx, mz) {
                            continue;
                        }
                        let flanks_corridor = corridors
                            .iter()
                            .any(|c| pt_seg_dist(mx, mz, c.p0[0], c.p0[1], c.p1[0], c.p1[1]) < c.half_inset + 0.8);
                        let h = hash_u32(seed ^ (li as u32).wrapping_mul(311) ^ (ei as u32).wrapping_mul(53));
                        let wt = if *gt == "carpark" && eff_type != PlotType::Industrial {
                            if h % 2 == 0 { "short_wall" } else { "knee_rail" }
                        } else {
                            match eff_type {
                                PlotType::ResidentialSuburban | PlotType::ResidentialSemi => match h % 4 {
                                    0 => "short_wall",
                                    1 => "privet_hedge",
                                    2 => "timber_balustrade",
                                    _ => "timber_fence",
                                },
                                PlotType::ResidentialTerrace | PlotType::GatedCommunity => match h % 3 {
                                    0 => "short_wall",
                                    1 => "timber_fence",
                                    _ => "brick_wall",
                                },
                                PlotType::Industrial | PlotType::ForecourtTransit => match h % 4 {
                                    0 => "palisade_fence",
                                    1 => "corrugated_fence",
                                    2 => "mesh_fence",
                                    _ => "precast_wall",
                                },
                                PlotType::WaterfrontDock => if h % 2 == 0 { "precast_wall" } else { "palisade_fence" },
                                PlotType::CivicReligious | PlotType::Apartments => match h % 2 {
                                    0 => "brick_pier_railings",
                                    _ => "short_wall",
                                },
                                _ => match h % 3 {
                                    0 => "brick_wall",
                                    1 => "short_wall",
                                    _ => "stone_wall",
                                },
                            }
                        };
                        // Put wide vehicle/pedestrian gap on alley edges OR carpark-to-yard boundary seams!
                        emit_fence_run(a, b, wt, flanks_corridor || *gt == "carpark");
                    }
                }
            }
        }
    }

    // 7. Save selectable, live-editable District boundary + parametric metadata!
    if cfg.save_district {
        let [r, g, b] = eff_type.color_rgb();
        let hex = format!("#{:02x}{:02x}{:02x}", r, g, b);
        let idx = scene.districts.len() + 1;
        let did = format!("d_az_{}_{}", cfg.seed, idx);
        let meta = cfg.to_district_meta(generated_bids, generated_stroke_uids, generated_wall_uids);
        scene.districts.push(District {
            id: did.clone(),
            code: format!("Z{}", idx),
            name: eff_type.label().to_string(),
            sub: format!("{} bldgs", result.buildings_added),
            color: hex,
            points: zone_poly
                .into_iter()
                .map(|p| Pt2 {
                    x: (p[0] * 10.0).round() / 10.0,
                    z: (p[1] * 10.0).round() / 10.0,
                })
                .collect(),
            zone_meta: Some(meta),
        });
        result.district_id = Some(did);
    }

    result
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum RowHousingStyle {
    Terraced,
    SemiDetached,
    Detached,
}

/// Dedicated Coherent Residential Estate & Circulation Planner:
/// Handles Terraced Rows (flush party walls), Semi-Detached Pairs (flush pairs + wide side drives),
/// Detached Houses (generous yards), and Walled Gated Communities (compound wall + wide entry/exit gates),
/// with shared >=3.4m–4.0m (3×+ player width) Back Alleys, Cross-Ginnels, Residents' Common Parks,
/// real Front & Back Gates, and a strict >=3.0m anti-tight-corridor guarantee!
fn populate_residential_estate(
    scene: &mut Scene,
    solved: &crate::wfc_solver::SolvedScene,
    zone_poly: &[[f32; 2]],
    area_m2: f32,
    raw_primary_ux: [f32; 2],
    eff_type: PlotType,
    cfg: &ZoneFillConfig,
) -> ZoneFillResult {
    use crate::model::{parse_key, District};
    use crate::wfc_solver::local_to_world_xf;

    const MIN_CORRIDOR_W: f32 = 3.0; // Strictly >= 3x player width for every corridor/gap!
    const BACK_ALLEY_W: f32 = 3.6;
    const LANE_W: f32 = 4.0;
    const GINNEL_W: f32 = 3.4;

    let mut result = ZoneFillResult {
        area_m2,
        ..Default::default()
    };
    let seed = cfg.seed.wrapping_mul(2654435761) ^ (area_m2 as u32);
    let is_gated = eff_type == PlotType::GatedCommunity;

    // 1. Existing water, roads, and buildings
    let water_polys: Vec<&[[f32; 2]]> = solved
        .road_network
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| cz.pts.as_slice())
        .collect();

    let mut existing_obbs: Vec<Obb2D> = Vec::with_capacity(solved.buildings.len());
    for b in &solved.buildings {
        let wc = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz);
        let w = (b.bounds.x1 - b.bounds.x0).max(3.0);
        let d = (b.bounds.z1 - b.bounds.z0).max(3.0);
        let ang = b.xform.angle;
        existing_obbs.push(Obb2D::from_center_axes(
            wc[0],
            wc[1],
            w,
            d,
            [ang.cos(), -ang.sin()],
            [ang.sin(), ang.cos()],
        ));
    }

    let pt_hits_road_or_water = |x: f32, z: f32, road_pad: f32| -> bool {
        if water_polys.iter().any(|p| point_in_poly(x, z, p)) {
            return true;
        }
        for r in &solved.road_network.roads {
            let thr = r.half_w + r.sidewalk_w + road_pad;
            for i in 1..r.pts.len() {
                if pt_seg_dist(x, z, r.pts[i - 1][0], r.pts[i - 1][1], r.pts[i][0], r.pts[i][1]) < thr {
                    return true;
                }
            }
        }
        false
    };

    let edge_faces_road = |a: [f32; 2], b: [f32; 2]| -> bool {
        let dx = b[0] - a[0];
        let dz = b[1] - a[1];
        let l = dx.hypot(dz).max(1e-4);
        let mx = 0.5 * (a[0] + b[0]);
        let mz = 0.5 * (a[1] + b[1]);
        let (mut nx, mut nz) = (-dz / l, dx / l);
        if point_in_poly(mx + nx * 1.2, mz + nz * 1.2, zone_poly) {
            nx = -nx;
            nz = -nz;
        }
        let ox = mx + nx * 4.2;
        let oz = mz + nz * 4.2;
        solved.road_network.roads.iter().any(|r| {
            let thr = r.half_w + r.sidewalk_w + 8.5;
            (1..r.pts.len()).any(|k| {
                pt_seg_dist(ox, oz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]) < thr
            })
        })
    };

    // 2. Establish orthonormal estate frame (ux = along primary street, uz = inward into block!)
    let mut best_front: Option<([f32; 2], [f32; 2], bool, f32)> = None;
    for i in 0..zone_poly.len() {
        let a = zone_poly[i];
        let b = zone_poly[(i + 1) % zone_poly.len()];
        let dx = b[0] - a[0];
        let dz = b[1] - a[1];
        let len = dx.hypot(dz);
        if len < 4.0 {
            continue;
        }
        let tx = dx / len;
        let tz = dz / len;
        let mx = 0.5 * (a[0] + b[0]);
        let mz = 0.5 * (a[1] + b[1]);
        let (mut nx, mut nz) = (-tz, tx);
        if !point_in_poly(mx + nx * 1.1, mz + nz * 1.1, zone_poly) {
            nx = -nx;
            nz = -nz;
        }
        let fr = edge_faces_road(a, b);
        let sc = len + if fr { 45.0 } else { 0.0 };
        if best_front.map(|bf| sc > bf.3).unwrap_or(true) {
            best_front = Some(([tx, tz], [nx, nz], fr, sc));
        }
    }
    let (ux, uz, front_is_road) = if let Some((u, v, fr, _)) = best_front {
        (u, v, fr)
    } else {
        let l = raw_primary_ux[0].hypot(raw_primary_ux[1]).max(1e-4);
        let u = [raw_primary_ux[0] / l, raw_primary_ux[1] / l];
        (u, [-u[1], u[0]], false)
    };

    let to_world = |u: f32, v: f32| -> [f32; 2] { [ux[0] * u + uz[0] * v, ux[1] * u + uz[1] * v] };
    let to_uv = |p: [f32; 2]| -> (f32, f32) { (p[0] * ux[0] + p[1] * ux[1], p[0] * uz[0] + p[1] * uz[1]) };

    let (mut u_min, mut u_max, mut v_min, mut v_max) =
        (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
    for &p in zone_poly {
        let (u, v) = to_uv(p);
        u_min = u_min.min(u);
        u_max = u_max.max(u);
        v_min = v_min.min(v);
        v_max = v_max.max(v);
    }
    let u_span = (u_max - u_min).max(1.0);
    let _v_span = (v_max - v_min).max(1.0);

    // Polygon scanline interval helpers in (u, v)
    let scanline_intervals = |axis_is_v: bool, coord: f32| -> Vec<(f32, f32)> {
        let mut hits: Vec<f32> = Vec::new();
        let n = zone_poly.len();
        for i in 0..n {
            let (au, av) = to_uv(zone_poly[i]);
            let (bu, bv) = to_uv(zone_poly[(i + 1) % n]);
            let (p0, p1, q0, q1) = if axis_is_v {
                (av, bv, au, bu)
            } else {
                (au, bu, av, bv)
            };
            if (p0 <= coord && p1 > coord) || (p1 <= coord && p0 > coord) {
                let t = (coord - p0) / (p1 - p0);
                hits.push(q0 + (q1 - q0) * t);
            }
        }
        hits.sort_by(|a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
        let mut out = Vec::new();
        for pair in hits.chunks_exact(2) {
            if pair[1] > pair[0] + 0.4 {
                out.push((pair[0], pair[1]));
            }
        }
        out
    };

    let intersect_intervals = |a: &[(f32, f32)], b: &[(f32, f32)]| -> Vec<(f32, f32)> {
        let mut out = Vec::new();
        for &(a0, a1) in a {
            for &(b0, b1) in b {
                let s0 = a0.max(b0);
                let s1 = a1.min(b1);
                if s1 > s0 + 0.5 {
                    out.push((s0, s1));
                }
            }
        }
        out
    };

    let subtract_interval = |segs: Vec<(f32, f32)>, cut0: f32, cut1: f32| -> Vec<(f32, f32)> {
        let mut out = Vec::new();
        for (s0, s1) in segs {
            if cut1 <= s0 || cut0 >= s1 {
                out.push((s0, s1));
            } else {
                if cut0 > s0 + 0.5 {
                    out.push((s0, cut0));
                }
                if s1 > cut1 + 0.5 {
                    out.push((cut1, s1));
                }
            }
        }
        out
    };

    let clip_poly_halfplane = |poly: &[[f32; 2]], orig: [f32; 2], keep_n: [f32; 2]| -> Vec<[f32; 2]> {
        if poly.len() < 3 {
            return Vec::new();
        }
        let sdist = |p: [f32; 2]| -> f32 { (p[0] - orig[0]) * keep_n[0] + (p[1] - orig[1]) * keep_n[1] };
        let mut out: Vec<[f32; 2]> = Vec::with_capacity(poly.len() + 2);
        let n = poly.len();
        for i in 0..n {
            let a = poly[i];
            let b = poly[(i + 1) % n];
            let da = sdist(a);
            let db = sdist(b);
            let ina = da >= -1e-4;
            let inb = db >= -1e-4;
            if ina {
                out.push(a);
            }
            if ina != inb {
                let denom = da - db;
                if denom.abs() > 1e-6 {
                    let t = (da / denom).clamp(0.0, 1.0);
                    out.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
                }
            }
        }
        let mut clean: Vec<[f32; 2]> = Vec::with_capacity(out.len());
        for p in out {
            if clean.last().map(|l| (l[0] - p[0]).hypot(l[1] - p[1]) > 0.18).unwrap_or(true) {
                clean.push(p);
            }
        }
        if clean.len() > 2
            && (clean[0][0] - clean.last().unwrap()[0]).hypot(clean[0][1] - clean.last().unwrap()[1]) < 0.18
        {
            clean.pop();
        }
        clean
    };

    let clip_zone_to_uv_box = |u0: f32, u1: f32, v0: f32, v1: f32| -> Vec<[f32; 2]> {
        let mut p = zone_poly.to_vec();
        p = clip_poly_halfplane(&p, to_world(u0, 0.0), ux);
        p = clip_poly_halfplane(&p, to_world(u1, 0.0), [-ux[0], -ux[1]]);
        p = clip_poly_halfplane(&p, to_world(0.0, v0), uz);
        p = clip_poly_halfplane(&p, to_world(0.0, v1), [-uz[0], -uz[1]]);
        p
    };

    let poly_area_2d = |poly: &[[f32; 2]]| -> f32 {
        if poly.len() < 3 {
            return 0.0;
        }
        let mut a2 = 0.0f32;
        for i in 0..poly.len() {
            let p = poly[i];
            let q = poly[(i + 1) % poly.len()];
            a2 += p[0] * q[1] - q[0] * p[1];
        }
        a2.abs() * 0.5
    };

    // 3. House dimensions from user's Width Range sliders (1.0x = 12m = 4 cells)
    let min_s = cfg.min_scale.clamp(0.50, 2.0);
    let max_s = cfg.max_scale.clamp(min_s, 2.25);
    let min_wc = (4.0 * min_s).round().clamp(2.0, 5.0) as i32;
    let max_wc = (4.0 * max_s).round().clamp(min_wc as f32, 6.0) as i32;
    let base_wc = match eff_type {
        PlotType::ResidentialTerrace => ((min_wc + max_wc) / 2).clamp(2, 3), // 6m or 9m terraced frontage
        PlotType::ResidentialSemi => ((min_wc + max_wc) / 2).clamp(2, 3),    // 6m or 9m per half (12m..18m pair)
        PlotType::ResidentialSuburban => ((min_wc + max_wc + 1) / 2).clamp(3, 4), // 9m..12m detached
        PlotType::GatedCommunity => ((min_wc + max_wc) / 2).clamp(2, 4),
        _ => 3,
    };
    let house_dc = match eff_type {
        PlotType::ResidentialSuburban if max_wc >= 4 => 3,
        _ => 3, // 9.0m deep — true UK residential house footprint!
    };
    let bd = house_dc as f32 * CELL_SIZE; // 9.0m

    // Front & Back yard depths (strictly >= 3.2m whenever a fenced garden is used, or 0.0m FLUSH to road sidewalk!)
    // M22/M23: Street-facing Residential Terraces default to 0.0m FLUSH whenever bordering a road or RoadAdjacent (custom setback overrides!)
    let flush_street_terrace = eff_type == PlotType::ResidentialTerrace
        && (cfg.layout == PlotLayout::RoadAdjacent
            || cfg.setback_m.map(|s| s < 2.4).unwrap_or(front_is_road));
    let front_outer_d = if let Some(sb) = cfg.setback_m {
        if sb < 2.4 { sb.clamp(0.0, 1.4) } else { sb.clamp(3.4, 10.0) }
    } else if flush_street_terrace {
        0.0
    } else {
        match eff_type {
            PlotType::ResidentialTerrace => 3.8,
            PlotType::ResidentialSemi => 4.2,
            PlotType::ResidentialSuburban => 4.8,
            PlotType::GatedCommunity => 4.2,
            _ => 4.0,
        }
    };
    let front_inner_d = match eff_type {
        PlotType::ResidentialTerrace => 3.6,
        PlotType::ResidentialSemi => 4.0,
        PlotType::ResidentialSuburban => 4.6,
        PlotType::GatedCommunity => 3.8,
        _ => 3.8,
    };
    let back_yard_d = match eff_type {
        PlotType::ResidentialTerrace => 6.0,
        PlotType::ResidentialSemi => 6.8,
        PlotType::ResidentialSuburban => 7.4,
        PlotType::GatedCommunity => 5.8,
        _ => 6.2,
    };

    // 4. Plan coherent parallel Bands along `v`: House Rows, Shared 3.6m Back Alleys, 4.0m Lanes & Residents' Common Park!
    #[derive(Clone)]
    struct RowBand {
        v_front_edge: f32,
        v_house_near: f32, // smaller v of house footprint
        v_house_far: f32,  // larger v of house footprint
        v_back_edge: f32,
        faces_neg_v: bool, // true = faces -uz (front street), false = faces +uz
        front_depth: f32,
        has_back_alley: bool,
        style: RowHousingStyle,
    }
    struct PathLine {
        p0: [f32; 2],
        p1: [f32; 2],
        width: f32,
    }

    let primary_style = match eff_type {
        PlotType::ResidentialTerrace => RowHousingStyle::Terraced,
        PlotType::ResidentialSemi => RowHousingStyle::SemiDetached,
        PlotType::ResidentialSuburban => RowHousingStyle::Detached,
        PlotType::GatedCommunity => match seed % 2 {
            0 => RowHousingStyle::SemiDetached,
            _ => RowHousingStyle::Terraced,
        },
        _ => RowHousingStyle::Terraced,
    };

    let outer_margin = if is_gated { 1.0 } else { 0.6 };
    let v_start = v_min + outer_margin;
    let v_end = v_max - outer_margin;
    let avail_v = (v_end - v_start).max(1.0);

    let mut rows: Vec<RowBand> = Vec::new();
    let mut h_alleys: Vec<(f32, f32, bool)> = Vec::new(); // (v_center, width, is_back_alley)
    let mut park_box: Option<(f32, f32, f32, f32)> = None; // (u0, u1, v0, v1)

    let row_d_outer = front_outer_d + bd + back_yard_d;
    let row_d_inner = front_inner_d + bd + back_yard_d;
    let pair_depth = row_d_outer + BACK_ALLEY_W + row_d_inner;
    let want_park = (area_m2 >= 2100.0 || (is_gated && area_m2 >= 1450.0)) && u_span >= 34.0;

    if avail_v >= 2.0 * (bd + 4.5) + BACK_ALLEY_W + 12.0 + bd + 8.0 {
        // DEEP NEIGHBOURHOOD BLOCK (e.g. Z2, 55m–110m deep):
        // Automatically balances yard depths so ALL housing typologies (Terraced, Semi, Detached, Gated)
        // fill the entire block cleanly with Front Pair -> Shared Back Alley A -> Central Residents' Park
        // & Boulevard -> Far Row/Pair (+ Back Alley B)!
        let tight_scale = if avail_v < pair_depth + 16.0 + row_d_inner {
            ((avail_v - 3.0 * bd - BACK_ALLEY_W - LANE_W - 12.5)
                / (front_outer_d + 2.0 * front_inner_d + 3.0 * back_yard_d).max(1.0))
            .clamp(0.74, 1.0)
        } else {
            1.0
        };
        let eff_fo = if flush_street_terrace {
            front_outer_d
        } else {
            (front_outer_d * tight_scale).max(3.4)
        };
        let eff_fi = (front_inner_d * tight_scale).max(3.3);
        let eff_by = (back_yard_d * tight_scale).max(4.6);
        let eff_pair_d = eff_fo + bd + eff_by + BACK_ALLEY_W + eff_by + bd + eff_fi;
        let eff_row_outer = eff_fo + bd + eff_by;

        let mut vc = v_start;
        // Row 1 (front street)
        let r1_h0 = vc + eff_fo;
        let r1_h1 = r1_h0 + bd;
        let r1_bk = r1_h1 + eff_by;
        rows.push(RowBand {
            v_front_edge: vc,
            v_house_near: r1_h0,
            v_house_far: r1_h1,
            v_back_edge: r1_bk,
            faces_neg_v: true,
            front_depth: eff_fo,
            has_back_alley: true,
            style: primary_style,
        });
        // Shared Back Alley A (3.6m wide!)
        let alley_a_c = r1_bk + BACK_ALLEY_W * 0.5;
        h_alleys.push((alley_a_c, BACK_ALLEY_W, true));
        vc = r1_bk + BACK_ALLEY_W;

        // Row 2 (backs onto Back Alley A, fronts onto Central Residents' Park / Boulevard!)
        let r2_h0 = vc + eff_by;
        let r2_h1 = r2_h0 + bd;
        let r2_fr = r2_h1 + eff_fi;
        let r2_style = if eff_type == PlotType::GatedCommunity {
            if primary_style == RowHousingStyle::Terraced {
                RowHousingStyle::SemiDetached
            } else {
                RowHousingStyle::Detached
            }
        } else {
            primary_style
        };
        rows.push(RowBand {
            v_front_edge: r2_fr,
            v_house_near: r2_h0,
            v_house_far: r2_h1,
            v_back_edge: vc,
            faces_neg_v: false,
            front_depth: eff_fi,
            has_back_alley: true,
            style: r2_style,
        });
        vc = r2_fr;

        // Check remaining depth for Central Park + Far Wing (1 or 2 rows!)
        let rem_v = v_end - vc;
        let can_fit_two_far = rem_v >= eff_pair_d + LANE_W + 11.0;
        let park_band_h = if want_park {
            if can_fit_two_far {
                (rem_v - eff_pair_d - LANE_W * 2.0).clamp(11.0, 22.0)
            } else {
                (rem_v - eff_row_outer - BACK_ALLEY_W - LANE_W * 2.0).clamp(10.5, 22.0)
            }
        } else {
            0.0
        };

        // Boulevard lane along north edge of Central Park (or central pedestrian lane)
        h_alleys.push((vc + LANE_W * 0.5, LANE_W, false));
        vc += LANE_W;

        if park_band_h >= 10.0 {
            let pv0 = vc;
            let pv1 = vc + park_band_h;
            let p_iv = scanline_intervals(true, 0.5 * (pv0 + pv1));
            if let Some(&(lu, ru)) = p_iv.iter().max_by(|a, b| (a.1 - a.0).partial_cmp(&(b.1 - b.0)).unwrap_or(std::cmp::Ordering::Equal)) {
                let pw = (ru - lu - 6.0).clamp(14.0, (ru - lu - 4.0).min(44.0));
                let pc = 0.5 * (lu + ru);
                park_box = Some((pc - pw * 0.5, pc + pw * 0.5, pv0 + 0.5, pv1 - 0.5));
            }
            vc = pv1;
            // Always place a 4.0m south park promenade separating the park from facing Row 3 fronts!
            h_alleys.push((vc + LANE_W * 0.5, LANE_W, false));
            vc += LANE_W;
        }

        let rem_after = v_end - vc;
        if rem_after >= eff_pair_d - 2.0 {
            // Far Wing Pair: Row 3 (faces Central Park) -> Back Alley B (3.6m) <- Row 4 (faces Far Road)!
            let r3_h0 = vc + eff_fi;
            let r3_h1 = r3_h0 + bd;
            let r3_bk = r3_h1 + eff_by;
            rows.push(RowBand {
                v_front_edge: vc,
                v_house_near: r3_h0,
                v_house_far: r3_h1,
                v_back_edge: r3_bk,
                faces_neg_v: true,
                front_depth: eff_fi,
                has_back_alley: true,
                style: r2_style,
            });
            let alley_b_c = r3_bk + BACK_ALLEY_W * 0.5;
            h_alleys.push((alley_b_c, BACK_ALLEY_W, true));
            let r4_bk = r3_bk + BACK_ALLEY_W;
            let r4_h0 = r4_bk + eff_by;
            let r4_h1 = r4_h0 + bd;
            let r4_fr = (r4_h1 + eff_fo).min(v_end);
            if r4_h1 <= v_end - 0.5 {
                rows.push(RowBand {
                    v_front_edge: r4_fr,
                    v_house_near: r4_h0,
                    v_house_far: r4_h1,
                    v_back_edge: r4_bk,
                    faces_neg_v: false,
                    front_depth: (r4_fr - r4_h1).max(0.5),
                    has_back_alley: true,
                    style: primary_style,
                });
            }
        } else if rem_after >= eff_fi + bd + 4.0 {
            // Single Far Row facing Central Park -> Rear Back Alley along far edge!
            let r3_h0 = vc + eff_fi;
            let r3_h1 = r3_h0 + bd;
            let fit_rear_alley = (v_end - r3_h1) >= 4.4 + BACK_ALLEY_W;
            let r3_bk = if fit_rear_alley {
                (v_end - BACK_ALLEY_W).min(r3_h1 + eff_by)
            } else {
                v_end
            };
            if fit_rear_alley {
                h_alleys.push((r3_bk + BACK_ALLEY_W * 0.5, BACK_ALLEY_W, true));
            }
            rows.push(RowBand {
                v_front_edge: vc,
                v_house_near: r3_h0,
                v_house_far: r3_h1,
                v_back_edge: r3_bk,
                faces_neg_v: true,
                front_depth: eff_fi,
                has_back_alley: fit_rear_alley,
                style: primary_style,
            });
        }
    } else if avail_v >= 2.0 * (bd + 4.5) + BACK_ALLEY_W + 2.0 {
        // MEDIUM BLOCK: Coherent Back-to-Back Double Row sharing ONE central 3.6m Back Alley!
        let f_d = ((avail_v - 2.0 * bd - BACK_ALLEY_W) * 0.22).clamp(0.9, front_outer_d.max(0.9));
        let eff_f = if flush_street_terrace { 0.9 } else if f_d < 3.2 { 0.9 } else { f_d };
        let eff_b = ((avail_v - 2.0 * (eff_f + bd) - BACK_ALLEY_W) * 0.5).clamp(4.2, (back_yard_d + 2.0).max(4.2));
        let r1_h0 = v_start + eff_f;
        let r1_h1 = r1_h0 + bd;
        let r1_bk = r1_h1 + eff_b;
        let alley_c = r1_bk + BACK_ALLEY_W * 0.5;
        let r2_bk = r1_bk + BACK_ALLEY_W;
        let r2_h0 = r2_bk + eff_b;
        let r2_h1 = r2_h0 + bd;
        let r2_fr = (r2_h1 + eff_f).min(v_end);

        rows.push(RowBand {
            v_front_edge: v_start,
            v_house_near: r1_h0,
            v_house_far: r1_h1,
            v_back_edge: r1_bk,
            faces_neg_v: true,
            front_depth: eff_f,
            has_back_alley: true,
            style: primary_style,
        });
        h_alleys.push((alley_c, BACK_ALLEY_W, true));
        rows.push(RowBand {
            v_front_edge: r2_fr,
            v_house_near: r2_h0,
            v_house_far: r2_h1,
            v_back_edge: r2_bk,
            faces_neg_v: false,
            front_depth: (r2_fr - r2_h1).max(0.5),
            has_back_alley: true,
            style: primary_style,
        });

        // Pocket Residents' Park on wide medium blocks or Gated Communities!
        if want_park && u_span >= 44.0 {
            let pc = 0.5 * (u_min + u_max);
            let pw = (u_span * 0.28).clamp(15.0, 24.0);
            park_box = Some((pc - pw * 0.5, pc + pw * 0.5, r2_bk + 0.5, r2_fr - 0.5));
        }
    } else if avail_v >= bd + 1.4 {
        // SHALLOW STRIP: Single Street-Facing Row + Back Gardens + Shared 3.6m Rear Back Alley (if depth allows!)
        let fit_alley = avail_v >= front_outer_d + bd + 4.4 + BACK_ALLEY_W;
        let eff_f = if fit_alley {
            front_outer_d
        } else if avail_v >= 3.4 + bd + 3.8 {
            if flush_street_terrace { 0.0 } else { 3.4 }
        } else {
            0.0
        };
        let r1_h0 = v_start + eff_f;
        let r1_h1 = r1_h0 + bd;
        let r1_bk = if fit_alley { v_end - BACK_ALLEY_W } else { v_end };
        if fit_alley {
            h_alleys.push((r1_bk + BACK_ALLEY_W * 0.5, BACK_ALLEY_W, true));
        }
        rows.push(RowBand {
            v_front_edge: v_start,
            v_house_near: r1_h0,
            v_house_far: r1_h1,
            v_back_edge: r1_bk,
            faces_neg_v: true,
            front_depth: eff_f,
            has_back_alley: fit_alley,
            style: primary_style,
        });
    }

    // 5. Plan Multiple Wide Cross-Alleys / Ginnels (3.4m wide, perpendicular along `uz`) for multiple paths in & out!
    let mut cross_us: Vec<f32> = Vec::new();
    let n_cross = if u_span >= 96.0 {
        3usize
    } else if u_span >= 60.0 {
        2usize
    } else if u_span >= 32.0 {
        1usize
    } else {
        0usize
    };
    for k in 0..n_cross {
        let cu = u_min + u_span * ((k as f32 + 1.0) / (n_cross as f32 + 1.0));
        cross_us.push(cu);
    }

    // Build concrete paved pathway segments clipped cleanly to `zone_poly`!
    let mut all_paths: Vec<PathLine> = Vec::new();
    let ext_pad = if is_gated { 0.2 } else { 1.0 }; // Non-gated alleys extend cleanly to meet outer sidewalks!

    for &(vc, w, _is_ba) in &h_alleys {
        for (u0, u1) in scanline_intervals(true, vc) {
            if u1 - u0 < 10.0 {
                continue;
            }
            let p0 = to_world(u0 - ext_pad, vc);
            let p1 = to_world(u1 + ext_pad, vc);
            all_paths.push(PathLine { p0, p1, width: w });
        }
    }
    for &cu in &cross_us {
        for (v0, v1) in scanline_intervals(false, cu) {
            if v1 - v0 < 10.0 {
                continue;
            }
            let p0 = to_world(cu, v0 - ext_pad);
            let p1 = to_world(cu, v1 + ext_pad);
            all_paths.push(PathLine { p0, p1, width: GINNEL_W });
        }
    }

    // 6. Place Coherent Houses inside every RowBand (Flush Terraces, Flush Semi Pairs, or Wide Detached!)
    struct EstateHouse {
        row_idx: usize,
        u0: f32,
        u1: f32,
        lot_u0: f32,
        lot_u1: f32,
        v_near: f32,
        v_far: f32,
        w_cells: i32,
        d_cells: i32,
        obb: Obb2D,
        angle: f32,
        btype: &'static str,
        floors: u32,
        flush_right: bool,
        curved_street: bool,
    }
    let mut houses: Vec<EstateHouse> = Vec::new();
    let max_houses = if cfg.target_count > 0 { cfg.target_count } else { 44 };
    let u_pad = if is_gated { 3.6 } else { 1.0 };
    let border_spans = find_bordering_curved_road_spans(zone_poly, solved);

    let house_fits = |obb: &Obb2D| -> bool {
        let c = obb.corners();
        for p in [
            [obb.cx, obb.cz],
            c[0],
            c[1],
            c[2],
            c[3],
            [0.5 * (c[0][0] + c[1][0]), 0.5 * (c[0][1] + c[1][1])],
            [0.5 * (c[1][0] + c[2][0]), 0.5 * (c[1][1] + c[2][1])],
            [0.5 * (c[2][0] + c[3][0]), 0.5 * (c[2][1] + c[3][1])],
            [0.5 * (c[3][0] + c[0][0]), 0.5 * (c[3][1] + c[0][1])],
        ] {
            if !point_in_poly(p[0], p[1], zone_poly) {
                return false;
            }
            if pt_hits_road_or_water(p[0], p[1], 0.55) {
                return false;
            }
        }
        if existing_obbs.iter().any(|eb| eb.overlaps(obb, 1.8)) {
            return false;
        }
        true
    };

    let house_fits_curved = |obb: &Obb2D, placed: &[EstateHouse], allow_flush: bool| -> bool {
        let c = obb.corners();
        if !point_in_poly(obb.cx, obb.cz, zone_poly) {
            return false;
        }
        let r_pad = if allow_flush { -0.05 } else { 0.45 };
        for p in [
            [obb.cx, obb.cz],
            c[0],
            c[1],
            c[2],
            c[3],
            [0.5 * (c[0][0] + c[1][0]), 0.5 * (c[0][1] + c[1][1])],
            [0.5 * (c[1][0] + c[2][0]), 0.5 * (c[1][1] + c[2][1])],
            [0.5 * (c[2][0] + c[3][0]), 0.5 * (c[2][1] + c[3][1])],
            [0.5 * (c[3][0] + c[0][0]), 0.5 * (c[3][1] + c[0][1])],
        ] {
            if pt_hits_road_or_water(p[0], p[1], r_pad) {
                return false;
            }
            if !allow_flush && !point_in_poly(p[0], p[1], zone_poly) {
                return false;
            }
        }
        if allow_flush {
            let in_cnt = c.iter().filter(|p| point_in_poly(p[0], p[1], zone_poly)).count();
            if in_cnt < 2 {
                return false;
            }
        }
        if existing_obbs.iter().any(|eb| eb.overlaps(obb, 1.5)) {
            return false;
        }
        if placed.iter().any(|eh| eh.obb.overlaps(obb, -0.04)) {
            return false;
        }
        true
    };

    let n_rows = rows.len();
    for (ri, rb) in rows.iter().enumerate() {
        if houses.len() >= max_houses {
            break;
        }

        // M23: True Arc-Length Curved-Road Frontage Marching for outer street-facing residential rows!
        // Applies to ALL housing styles (Terraced flush/set-back, Semi-Detached pairs, Detached houses)
        // whenever this outer row borders a vehicular road!
        let is_outer_street_row = (ri == 0 && rb.faces_neg_v) || (ri + 1 == n_rows && !rb.faces_neg_v && n_rows >= 2);
        let row_in_dir = if rb.faces_neg_v { uz } else { [-uz[0], -uz[1]] };
        let matching_spans: Vec<&RoadFrontageSpan> = if is_outer_street_row && !is_gated {
            border_spans
                .iter()
                .filter(|sp| sp.avg_in_n[0] * row_in_dir[0] + sp.avg_in_n[1] * row_in_dir[1] > 0.30)
                .collect()
        } else {
            Vec::new()
        };

        if !matching_spans.is_empty() {
            let is_flush_row = flush_street_terrace && rb.style == RowHousingStyle::Terraced && rb.front_depth <= 1.2;
            let target_sb = if is_flush_row { 0.06 } else { rb.front_depth.max(3.4) };
            let hits_cross_or_park = |cx: f32, cz: f32, half_span: f32| -> bool {
                let (hu, hv) = to_uv([cx, cz]);
                if cross_us.iter().any(|&cu| (hu - cu).abs() < GINNEL_W * 0.5 + half_span + 0.35) {
                    return true;
                }
                if let Some((pu0, pu1, pv0, pv1)) = park_box {
                    if hv > pv0 - bd * 0.5 - 1.2 && hv < pv1 + bd * 0.5 + 1.2 && hu > pu0 - half_span - 1.2 && hu < pu1 + half_span + 1.2 {
                        return true;
                    }
                }
                false
            };

            let placed_before = houses.len();
            for (spi, span) in matching_spans.iter().enumerate() {
                match rb.style {
                    RowHousingStyle::Terraced => {
                        let bw = base_wc as f32 * CELL_SIZE;
                        let mut s = span.s0 + 0.8;
                        let mut run_count = 0usize;
                        while s + bw <= span.s1 - 0.3 && houses.len() < max_houses {
                            if run_count >= 5 {
                                // Break long curved terrace run with a wide 3.4m paved ginnel perpendicular to the curved street!
                                let r = &solved.road_network.roads[span.road_idx];
                                let sw_edge = r.half_w + r.sidewalk_w;
                                let (gp, gt) = crate::road_solver::point_at_dist(&r.pts, &r.dists, (s + GINNEL_W * 0.5).clamp(0.0, r.total_len));
                                let gin_n = [-gt[1] * span.side, gt[0] * span.side];
                                let g_start = [gp[0] + gin_n[0] * (sw_edge - 0.5), gp[1] + gin_n[1] * (sw_edge - 0.5)];
                                let g_end = [gp[0] + gin_n[0] * (sw_edge + target_sb + bd + back_yard_d + 1.2), gp[1] + gin_n[1] * (sw_edge + target_sb + bd + back_yard_d + 1.2)];
                                all_paths.push(PathLine { p0: g_start, p1: g_end, width: GINNEL_W });
                                s += GINNEL_W + 0.3;
                                run_count = 0;
                                continue;
                            }
                            let prev_ref = if run_count > 0 && is_flush_row { houses.last().map(|h| &h.obb) } else { None };
                            let (cand_obb, cand_ang, wedged, eff_s) = snap_building_to_curved_road(
                                span.road_idx,
                                span.side,
                                s + bw * 0.5,
                                bw,
                                bd,
                                target_sb,
                                prev_ref,
                                solved,
                            );
                            if !hits_cross_or_park(cand_obb.cx, cand_obb.cz, bw * 0.5)
                                && house_fits_curved(&cand_obb, &houses, is_flush_row)
                            {
                                let h = hash_u32(seed ^ (ri as u32 * 911) ^ (spi as u32 * 131) ^ (houses.len() as u32 * 37));
                                let (btype, floors) = pick_building_for_plot(eff_type, bw, bd, false, h);
                                if run_count > 0 && wedged {
                                    if let Some(prev) = houses.last_mut() {
                                        prev.flush_right = true;
                                    }
                                }
                                let (hu, hv) = to_uv([cand_obb.cx, cand_obb.cz]);
                                houses.push(EstateHouse {
                                    row_idx: ri,
                                    u0: hu - bw * 0.5,
                                    u1: hu + bw * 0.5,
                                    lot_u0: hu - bw * 0.5,
                                    lot_u1: hu + bw * 0.5,
                                    v_near: hv - bd * 0.5,
                                    v_far: hv + bd * 0.5,
                                    w_cells: base_wc,
                                    d_cells: house_dc,
                                    obb: cand_obb,
                                    angle: cand_ang,
                                    btype,
                                    floors,
                                    flush_right: false,
                                    curved_street: true,
                                });
                                s = (eff_s + bw * 0.5).max(s + bw * 0.85) + if is_flush_row { 0.0 } else { 0.16 };
                                run_count += 1;
                            } else {
                                s += 3.0;
                                run_count = 0;
                            }
                        }
                    }
                    RowHousingStyle::SemiDetached => {
                        let bw = base_wc.clamp(2, 3) as f32 * CELL_SIZE;
                        let pair_gap = 4.2f32;
                        let mut s = span.s0 + 1.2;
                        while s + bw * 2.0 <= span.s1 - 0.5 && houses.len() + 1 < max_houses {
                            let (pair_obb, pair_ang, _, eff_s) = snap_building_to_curved_road(
                                span.road_idx,
                                span.side,
                                s + bw,
                                bw * 2.0,
                                bd,
                                target_sb,
                                None,
                                solved,
                            );
                            let obb_a = Obb2D::from_center_axes(
                                pair_obb.cx - pair_obb.ux[0] * (bw * 0.5),
                                pair_obb.cz - pair_obb.ux[1] * (bw * 0.5),
                                bw,
                                bd,
                                pair_obb.ux,
                                pair_obb.uz,
                            );
                            let obb_b = Obb2D::from_center_axes(
                                pair_obb.cx + pair_obb.ux[0] * (bw * 0.5),
                                pair_obb.cz + pair_obb.ux[1] * (bw * 0.5),
                                bw,
                                bd,
                                pair_obb.ux,
                                pair_obb.uz,
                            );
                            if !hits_cross_or_park(pair_obb.cx, pair_obb.cz, bw)
                                && house_fits_curved(&obb_a, &houses, false)
                                && house_fits_curved(&obb_b, &houses, false)
                            {
                                let h = hash_u32(seed ^ (ri as u32 * 577) ^ (spi as u32 * 97) ^ (houses.len() as u32 * 23));
                                let (btype, floors) = pick_building_for_plot(PlotType::ResidentialSemi, bw, bd, false, h);
                                let (hua, hva) = to_uv([obb_a.cx, obb_a.cz]);
                                let (hub, hvb) = to_uv([obb_b.cx, obb_b.cz]);
                                houses.push(EstateHouse {
                                    row_idx: ri,
                                    u0: hua - bw * 0.5,
                                    u1: hua + bw * 0.5,
                                    lot_u0: hua - bw * 0.5 - pair_gap * 0.45,
                                    lot_u1: hua + bw * 0.5,
                                    v_near: hva - bd * 0.5,
                                    v_far: hva + bd * 0.5,
                                    w_cells: base_wc.clamp(2, 3),
                                    d_cells: house_dc,
                                    obb: obb_a,
                                    angle: pair_ang,
                                    btype,
                                    floors,
                                    flush_right: true,
                                    curved_street: true,
                                });
                                houses.push(EstateHouse {
                                    row_idx: ri,
                                    u0: hub - bw * 0.5,
                                    u1: hub + bw * 0.5,
                                    lot_u0: hub - bw * 0.5,
                                    lot_u1: hub + bw * 0.5 + pair_gap * 0.45,
                                    v_near: hvb - bd * 0.5,
                                    v_far: hvb + bd * 0.5,
                                    w_cells: base_wc.clamp(2, 3),
                                    d_cells: house_dc,
                                    obb: obb_b,
                                    angle: pair_ang,
                                    btype,
                                    floors,
                                    flush_right: false,
                                    curved_street: true,
                                });
                                s = (eff_s + bw).max(s + bw * 1.8) + pair_gap;
                            } else {
                                s += 3.0;
                            }
                        }
                    }
                    RowHousingStyle::Detached => {
                        let bw = base_wc.clamp(3, 4) as f32 * CELL_SIZE;
                        let det_gap = 5.4f32;
                        let mut s = span.s0 + 1.5;
                        while s + bw <= span.s1 - 0.8 && houses.len() < max_houses {
                            let (obb, ang, _, eff_s) = snap_building_to_curved_road(
                                span.road_idx,
                                span.side,
                                s + bw * 0.5,
                                bw,
                                bd,
                                target_sb,
                                None,
                                solved,
                            );
                            if !hits_cross_or_park(obb.cx, obb.cz, bw * 0.5)
                                && house_fits_curved(&obb, &houses, false)
                            {
                                let h = hash_u32(seed ^ (ri as u32 * 709) ^ (spi as u32 * 67) ^ (houses.len() as u32 * 41));
                                let (btype, floors) = pick_building_for_plot(PlotType::ResidentialSuburban, bw, bd, false, h);
                                let (hu, hv) = to_uv([obb.cx, obb.cz]);
                                houses.push(EstateHouse {
                                    row_idx: ri,
                                    u0: hu - bw * 0.5,
                                    u1: hu + bw * 0.5,
                                    lot_u0: hu - bw * 0.5 - det_gap * 0.45,
                                    lot_u1: hu + bw * 0.5 + det_gap * 0.45,
                                    v_near: hv - bd * 0.5,
                                    v_far: hv + bd * 0.5,
                                    w_cells: base_wc.clamp(3, 4),
                                    d_cells: house_dc,
                                    obb,
                                    angle: ang,
                                    btype,
                                    floors,
                                    flush_right: false,
                                    curved_street: true,
                                });
                                s = (eff_s + bw * 0.5).max(s + bw * 0.85) + det_gap;
                            } else {
                                s += 3.0;
                            }
                        }
                    }
                }
            }
            if houses.len() > placed_before {
                continue;
            }
        }
        // Intersect valid u-intervals across the house depth so footprints sit strictly inside `zone_poly`!
        let iv0 = scanline_intervals(true, rb.v_house_near + 0.35);
        let ivm = scanline_intervals(true, 0.5 * (rb.v_house_near + rb.v_house_far));
        let iv1 = scanline_intervals(true, rb.v_house_far - 0.35);
        let mut segs = intersect_intervals(&intersect_intervals(&iv0, &ivm), &iv1);
        // Inset from outer zone edge (especially Gated Community compound wall!)
        segs = segs
            .into_iter()
            .filter_map(|(a, b)| {
                let s0 = a + u_pad;
                let s1 = b - u_pad;
                if s1 - s0 >= 6.0 { Some((s0, s1)) } else { None }
            })
            .collect();
        // Cut out all Cross-Alleys (GINNEL_W = 3.4m wide!)
        for &cu in &cross_us {
            segs = subtract_interval(segs, cu - GINNEL_W * 0.5 - 0.25, cu + GINNEL_W * 0.5 + 0.25);
        }
        // Cut out the Residents' Common Park if it overlaps this row!
        if let Some((pu0, pu1, pv0, pv1)) = park_box {
            if rb.v_house_far > pv0 - 1.5 && rb.v_house_near < pv1 + 1.5 {
                segs = subtract_interval(segs, pu0 - 1.8, pu1 + 1.8);
            }
        }

        // Front direction points OUT of the house toward its front street/lane!
        let front_dir = if rb.faces_neg_v { [-uz[0], -uz[1]] } else { uz };
        // `local +Z (DIRS[2] = S)` maps to `(sin(angle), cos(angle))`, so `angle = front_dir.x.atan2(front_dir.z)`!
        let house_angle = front_dir[0].atan2(front_dir[1]);
        let h_ux = [house_angle.cos(), -house_angle.sin()];
        let h_uz = [house_angle.sin(), house_angle.cos()];
        let vc = 0.5 * (rb.v_house_near + rb.v_house_far);

        for (si, (s0, s1)) in segs.into_iter().enumerate() {
            let seg_len = s1 - s0;
            match rb.style {
                RowHousingStyle::Terraced => {
                    // M22: Flush wall-to-wall terrace runs (2–5 houses, 0.0m flush to curved road sidewalk with elastic party-wall wedges!)
                    let is_flush_road_row = flush_street_terrace && rb.faces_neg_v && ri == 0;
                    let bw = base_wc as f32 * CELL_SIZE; // 6m or 9m
                    let mut cur = s0;
                    let mut run_count = 0usize;
                    let mut run_start_idx = houses.len();
                    let mut snapped_any = false;
                    while cur + bw <= s1 + 0.05 && houses.len() < max_houses {
                        if run_count >= 5 {
                            // Break long terrace with a wide 3.4m paved ginnel!
                            let gu = cur + GINNEL_W * 0.5;
                            let v_top = rb.v_front_edge.min(rb.v_back_edge);
                            let v_bot = rb.v_front_edge.max(rb.v_back_edge);
                            all_paths.push(PathLine {
                                p0: to_world(gu, v_top),
                                p1: to_world(gu, v_bot),
                                width: GINNEL_W,
                            });
                            cur += GINNEL_W + 0.2;
                            run_count = 0;
                            run_start_idx = houses.len();
                            continue;
                        }
                        let uc = cur + bw * 0.5;
                        let [wx, wz] = to_world(uc, vc);
                        let (cand_obb, cand_ang, wedged) = if is_flush_road_row {
                            let prev_ref = if run_count > 0 { houses.last().map(|h| &h.obb) } else { None };
                            snap_flush_building_to_sidewalk(wx, wz, bw, bd, house_angle, prev_ref, solved)
                        } else {
                            (Obb2D::from_center_axes(wx, wz, bw, bd, h_ux, h_uz), house_angle, false)
                        };
                        let fits_cur = if is_flush_road_row {
                            point_in_poly(cand_obb.cx, cand_obb.cz, zone_poly)
                                && cand_obb.corners().iter().all(|c| !pt_hits_road_or_water(c[0], c[1], -0.05))
                                && !existing_obbs.iter().any(|eb| eb.overlaps(&cand_obb, 1.5))
                                && !houses.iter().any(|eh| eh.obb.overlaps(&cand_obb, -0.04))
                        } else {
                            house_fits(&cand_obb)
                        };
                        let (use_obb, use_ang) = if fits_cur {
                            if is_flush_road_row && (cand_ang - house_angle).abs() > 0.015 {
                                snapped_any = true;
                            }
                            (Some(cand_obb), cand_ang)
                        } else {
                            let nom_obb = Obb2D::from_center_axes(wx, wz, bw, bd, h_ux, h_uz);
                            if house_fits(&nom_obb) {
                                (Some(nom_obb), house_angle)
                            } else {
                                (None, house_angle)
                            }
                        };
                        if let Some(obb) = use_obb {
                            let h = hash_u32(seed ^ (ri as u32 * 911) ^ (si as u32 * 131) ^ (houses.len() as u32 * 37));
                            let (btype, floors) = pick_building_for_plot(eff_type, bw, bd, false, h);
                            let flush_l = run_count > 0 && (!is_flush_road_row || wedged);
                            if flush_l {
                                if let Some(prev) = houses.last_mut() {
                                    prev.flush_right = true;
                                }
                            }
                            let eff_u0 = obb.cx * ux[0] + obb.cz * ux[1] - bw * 0.5;
                            let eff_u1 = eff_u0 + bw;
                            houses.push(EstateHouse {
                                row_idx: ri,
                                u0: if snapped_any { eff_u0 } else { cur },
                                u1: if snapped_any { eff_u1 } else { cur + bw },
                                lot_u0: if snapped_any { eff_u0 } else { cur },
                                lot_u1: if snapped_any { eff_u1 } else { cur + bw },
                                v_near: rb.v_house_near,
                                v_far: rb.v_house_far,
                                w_cells: base_wc,
                                d_cells: house_dc,
                                obb,
                                angle: use_ang,
                                btype,
                                floors,
                                flush_right: false,
                                curved_street: false,
                            });
                            cur = if snapped_any { eff_u1 } else { cur + bw };
                            run_count += 1;
                        } else {
                            cur += 3.0;
                            run_count = 0;
                            run_start_idx = houses.len();
                        }
                    }
                    // Center straight terrace runs cleanly inside [s0..s1] (skip shifting curve-snapped runs so they stay glued to the road!)
                    if !snapped_any && houses.len() > run_start_idx && run_count > 0 {
                        let first_u0 = houses[run_start_idx].u0;
                        let last_u1 = houses.last().unwrap().u1;
                        let slack = (s1 - s0) - (last_u1 - first_u0);
                        if slack >= 0.4 && slack <= 12.0 {
                            let shift = (s0 + slack * 0.5) - first_u0;
                            let all_ok = houses[run_start_idx..].iter().all(|hh| {
                                let [wx, wz] = to_world(0.5 * (hh.u0 + hh.u1) + shift, vc);
                                house_fits(&Obb2D::from_center_axes(wx, wz, hh.u1 - hh.u0, bd, h_ux, h_uz))
                            });
                            if all_ok {
                                for hh in &mut houses[run_start_idx..] {
                                    hh.u0 += shift;
                                    hh.u1 += shift;
                                    hh.lot_u0 += shift;
                                    hh.lot_u1 += shift;
                                    let [wx, wz] = to_world(0.5 * (hh.u0 + hh.u1), vc);
                                    hh.obb = Obb2D::from_center_axes(wx, wz, hh.u1 - hh.u0, bd, h_ux, h_uz);
                                }
                            }
                        }
                        if houses[run_start_idx].u0 - s0 >= MIN_CORRIDOR_W {
                            houses[run_start_idx].lot_u0 = s0;
                        }
                        if s1 - houses.last().unwrap().u1 >= MIN_CORRIDOR_W {
                            houses.last_mut().unwrap().lot_u1 = s1;
                        }
                    }
                }
                RowHousingStyle::SemiDetached => {
                    // Flush 2-house pairs (0.0m center party wall) + wide >=4.2m open side passage between pairs!
                    let bw = base_wc.clamp(2, 3) as f32 * CELL_SIZE; // 6m or 9m per house -> 12m or 18m pair
                    let pair_gap = 4.2f32; // > 3x player width open side driveway!
                    let mut cur = s0 + 0.5;
                    let seg_start = houses.len();
                    while cur + bw * 2.0 <= s1 - 0.2 && houses.len() + 1 < max_houses {
                        let [wx_a, wz_a] = to_world(cur + bw * 0.5, vc);
                        let [wx_b, wz_b] = to_world(cur + bw * 1.5, vc);
                        let obb_a = Obb2D::from_center_axes(wx_a, wz_a, bw, bd, h_ux, h_uz);
                        let obb_b = Obb2D::from_center_axes(wx_b, wz_b, bw, bd, h_ux, h_uz);
                        if house_fits(&obb_a) && house_fits(&obb_b) {
                            let h = hash_u32(seed ^ (ri as u32 * 577) ^ (si as u32 * 97) ^ (houses.len() as u32 * 23));
                            let (btype, floors) = pick_building_for_plot(PlotType::ResidentialSemi, bw, bd, false, h);
                            houses.push(EstateHouse {
                                row_idx: ri,
                                u0: cur,
                                u1: cur + bw,
                                lot_u0: (cur - pair_gap * 0.5).max(s0),
                                lot_u1: cur + bw,
                                v_near: rb.v_house_near,
                                v_far: rb.v_house_far,
                                w_cells: base_wc.clamp(2, 3),
                                d_cells: house_dc,
                                obb: obb_a,
                                angle: house_angle,
                                btype,
                                floors,
                                flush_right: true,
                                curved_street: false,
                            });
                            houses.push(EstateHouse {
                                row_idx: ri,
                                u0: cur + bw,
                                u1: cur + bw * 2.0,
                                lot_u0: cur + bw,
                                lot_u1: (cur + bw * 2.0 + pair_gap * 0.5).min(s1),
                                v_near: rb.v_house_near,
                                v_far: rb.v_house_far,
                                w_cells: base_wc.clamp(2, 3),
                                d_cells: house_dc,
                                obb: obb_b,
                                angle: house_angle,
                                btype,
                                floors,
                                flush_right: false,
                                curved_street: false,
                            });
                            cur += bw * 2.0 + pair_gap;
                        } else {
                            cur += 3.0;
                        }
                    }
                    // If segment was too narrow for a pair, cleanly fit 1 standalone house!
                    if houses.len() == seg_start && seg_len >= bw + 1.0 && houses.len() < max_houses {
                        let uc = 0.5 * (s0 + s1);
                        let [wx, wz] = to_world(uc, vc);
                        let obb = Obb2D::from_center_axes(wx, wz, bw, bd, h_ux, h_uz);
                        if house_fits(&obb) {
                            let h = hash_u32(seed ^ (ri as u32 * 331) ^ (si as u32 * 19));
                            let (btype, floors) = pick_building_for_plot(PlotType::ResidentialSemi, bw, bd, false, h);
                            houses.push(EstateHouse {
                                row_idx: ri,
                                u0: uc - bw * 0.5,
                                u1: uc + bw * 0.5,
                                lot_u0: s0,
                                lot_u1: s1,
                                v_near: rb.v_house_near,
                                v_far: rb.v_house_far,
                                w_cells: base_wc.clamp(2, 3),
                                d_cells: house_dc,
                                obb,
                                angle: house_angle,
                                btype,
                                floors,
                                flush_right: false,
                                curved_street: false,
                            });
                        }
                    }
                }
                RowHousingStyle::Detached => {
                    // Standalone detached houses with generous >=5.4m open side clearance (6..7 spacious homes per 100m!)
                    let bw = base_wc.clamp(3, 4) as f32 * CELL_SIZE; // 9m or 12m
                    let det_gap = 5.4f32;
                    let pitch = bw + det_gap;
                    let n_fit = (((seg_len + det_gap) / pitch).floor() as usize).max(if seg_len >= bw + 0.8 { 1 } else { 0 });
                    if n_fit > 0 {
                        let used = n_fit as f32 * bw + (n_fit.saturating_sub(1)) as f32 * det_gap;
                        let start_u = s0 + ((seg_len - used) * 0.5).max(0.0);
                        for k in 0..n_fit {
                            if houses.len() >= max_houses {
                                break;
                            }
                            let hu0 = start_u + k as f32 * pitch;
                            let hu1 = hu0 + bw;
                            let uc = 0.5 * (hu0 + hu1);
                            let [wx, wz] = to_world(uc, vc);
                            let obb = Obb2D::from_center_axes(wx, wz, bw, bd, h_ux, h_uz);
                            if house_fits(&obb) {
                                let h = hash_u32(seed ^ (ri as u32 * 709) ^ (si as u32 * 67) ^ (k as u32 * 41));
                                let (btype, floors) = pick_building_for_plot(PlotType::ResidentialSuburban, bw, bd, false, h);
                                let lu0 = if k == 0 { s0 } else { hu0 - det_gap * 0.5 };
                                let lu1 = if k + 1 == n_fit { s1 } else { hu1 + det_gap * 0.5 };
                                houses.push(EstateHouse {
                                    row_idx: ri,
                                    u0: hu0,
                                    u1: hu1,
                                    lot_u0: lu0,
                                    lot_u1: lu1,
                                    v_near: rb.v_house_near,
                                    v_far: rb.v_house_far,
                                    w_cells: base_wc.clamp(3, 4),
                                    d_cells: house_dc,
                                    obb,
                                    angle: house_angle,
                                    btype,
                                    floors,
                                    flush_right: false,
                                    curved_street: false,
                                });
                            }
                        }
                    }
                }
            }
        }
    }

    // 7. Write all placed houses into `scene.cells` + `scene.transforms`
    let mut max_gx = 180i32;
    for k in scene.cells.keys() {
        if let Some((gx, _)) = parse_key(k) {
            max_gx = max_gx.max(gx);
        }
    }
    let mut stage_gx = max_gx + 6;
    let stage_gz = -40i32;

    let mut generated_bids: Vec<String> = Vec::with_capacity(houses.len());
    let mut generated_stroke_uids: Vec<String> = Vec::new();
    let mut generated_wall_uids: Vec<String> = Vec::new();
    let placed_obbs: Vec<Obb2D> = houses.iter().map(|h| h.obb).collect();

    for (hi, hh) in houses.iter().enumerate() {
        let bid = format!("az_{}_{}", cfg.seed, scene.transforms.len() + hi + 1);
        let gx0 = stage_gx;
        let gz0 = stage_gz;
        stage_gx += hh.w_cells + 3;
        for dz in 0..hh.d_cells {
            for dx in 0..hh.w_cells {
                scene.cells.insert(
                    key_of(gx0 + dx, gz0 + dz),
                    CellData {
                        building_id: bid.clone(),
                        btype: hh.btype.to_string(),
                        floors: Some(hh.floors),
                        room_override: None,
                        floor_override: None,
                        cladding: None,
                        paint: None,
                        trim: None,
                        roof: None,
                        sign_text: None,
                        sign_tone: None,
                        door_overrides: None,
                    },
                );
                result.cells_added += 1;
            }
        }
        let lcx = (gx0 as f32 + hh.w_cells as f32 * 0.5) * CELL_SIZE;
        let lcz = (gz0 as f32 + hh.d_cells as f32 * 0.5) * CELL_SIZE;
        scene.transforms.insert(
            bid.clone(),
            BuildingTransform {
                ox: ((hh.obb.cx - lcx) * 100.0).round() / 100.0,
                oy: 0.0,
                oz: ((hh.obb.cz - lcz) * 100.0).round() / 100.0,
                angle: (hh.angle * 10000.0).round() / 10000.0,
            },
        );
        generated_bids.push(bid);
        result.buildings_added += 1;
    }

    // 8. Emit Wide Back Alleys (3.6m), Internal Pedestrian Lanes (4.0m), and Cross-Alleys / Ginnels (3.4m)!
    for (pi, pl) in all_paths.iter().enumerate() {
        let uid = format!("az_alley_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, pi);
        scene.strokes.push(Stroke {
            uid: uid.clone(),
            kind: "poly".into(),
            closed: false,
            ground_type: "pavement".into(),
            width: Some(pl.width),
            points: Some(vec![
                Pt2 { x: (pl.p0[0] * 10.0).round() / 10.0, z: (pl.p0[1] * 10.0).round() / 10.0 },
                Pt2 { x: (pl.p1[0] * 10.0).round() / 10.0, z: (pl.p1[1] * 10.0).round() / 10.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        generated_stroke_uids.push(uid);
        result.paths_added += 1;
    }

    // 9. Emit Dedicated Residents' Common Park (lawn + central paved plaza hub, populated with trees/benches/lamps by urban_wfc!)
    if cfg.carve_yards {
        if let Some((pu0, pu1, pv0, pv1)) = park_box {
            let park_poly = clip_zone_to_uv_box(pu0, pu1, pv0, pv1);
            let pa = poly_area_2d(&park_poly);
            if park_poly.len() >= 3 && pa >= 80.0 {
                let uid = format!("az_park_{}_{}", cfg.seed, scene.strokes.len() + 1);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: true,
                    ground_type: "grass_garden".into(),
                    width: None,
                    points: Some(
                        park_poly
                            .iter()
                            .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                            .collect(),
                    ),
                    nodes: None,
                    no_auto_wfc: true, // Managed park: urban_wfc adds trees/benches/lamps, NO enclosing wall cage!
                });
                generated_stroke_uids.push(uid);
                result.yards_added += 1;
                result.lot_areas.push(pa);

                // Central paved seating plaza inside the park!
                let cu = 0.5 * (pu0 + pu1);
                let cv = 0.5 * (pv0 + pv1);
                let hw = ((pu1 - pu0) * 0.24).clamp(3.0, 6.5);
                let hd = ((pv1 - pv0) * 0.24).clamp(2.8, 5.5);
                let plaza = clip_zone_to_uv_box(cu - hw, cu + hw, cv - hd, cv + hd);
                if plaza.len() >= 3 && poly_area_2d(&plaza) >= 24.0 {
                    let uid2 = format!("az_plaza_{}_{}", cfg.seed, scene.strokes.len() + 1);
                    scene.strokes.push(Stroke {
                        uid: uid2.clone(),
                        kind: "poly".into(),
                        closed: true,
                        ground_type: "common_plaza".into(),
                        width: None,
                        points: Some(
                            plaza
                                .iter()
                                .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                                .collect(),
                        ),
                        nodes: None,
                        no_auto_wfc: true,
                    });
                    generated_stroke_uids.push(uid2);
                }
            }
        }

        // 10. Emit Clean Individual House Garden Parcels (`no_auto_wfc: true` -> ZERO double-fencing, STILL gets sheds & trees!)
        for (hi, hh) in houses.iter().enumerate() {
            let rb = &rows[hh.row_idx];
            let v_lo = rb.v_front_edge.min(rb.v_back_edge);
            let v_hi = rb.v_front_edge.max(rb.v_back_edge);
            let lot = clip_zone_to_uv_box(hh.lot_u0, hh.lot_u1, v_lo, v_hi);
            let la = poly_area_2d(&lot);
            if lot.len() >= 3 && la >= 28.0 {
                let uid = format!("az_lot_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, hi);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: true,
                    ground_type: "grass_garden".into(),
                    width: None,
                    points: Some(
                        lot.iter()
                            .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                            .collect(),
                    ),
                    nodes: None,
                    no_auto_wfc: true,
                });
                generated_stroke_uids.push(uid);
                result.yards_added += 1;
                result.lot_areas.push(la);
            }
            // Note: Exact door-to-sidewalk paved garden walkways are now generated post-solve by
            // M3 (`urban_wfc::generate_door_paths`) directly from each building's true solved door sill!
        }
    }

    // 11. Single-Line Architectural Fences + Real Walkable Front Gates, Back Gates & Gated Community Compound Wall!
    if cfg.inner_walls {
        let mut placed_walls: Vec<([f32; 2], [f32; 2], bool)> = Vec::new();

        let pt_on_internal_alley = |x: f32, z: f32| -> bool {
            all_paths.iter().any(|pl| {
                pt_seg_dist(x, z, pl.p0[0], pl.p0[1], pl.p1[0], pl.p1[1]) < pl.width * 0.5 - 0.12
            })
        };

        let mut push_wall_seg = |a: [f32; 2], b: [f32; 2], wt: &str, is_gate: bool, allow_across_alley: bool| {
            let len = (b[0] - a[0]).hypot(b[1] - a[1]);
            if len < if is_gate { 1.3 } else { 1.1 } {
                return;
            }
            if is_gate {
                // Gates are walkable openings — emit cleanly if clear of buildings & external roads!
                let mx = 0.5 * (a[0] + b[0]);
                let mz = 0.5 * (a[1] + b[1]);
                if placed_obbs.iter().any(|ob| ob.contains_padded(mx, mz, 0.25))
                    || pt_hits_road_or_water(mx, mz, 0.25)
                {
                    return;
                }
                let uid = format!("az_g_{}_{}", cfg.seed, scene.walls.len() + 1);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: wt.to_string(),
                    points: Some(vec![
                        Pt2 { x: (a[0] * 10.0).round() / 10.0, z: (a[1] * 10.0).round() / 10.0 },
                        Pt2 { x: (b[0] * 10.0).round() / 10.0, z: (b[1] * 10.0).round() / 10.0 },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                placed_walls.push((a, b, true));
                generated_wall_uids.push(uid);
                result.walls_added += 1;
                return;
            }

            // Clip solid fence/wall against buildings, road sidewalks (NEVER overlap grey sidewalk!), and internal alleys!
            let steps = ((len / 0.75).ceil() as usize).max(3);
            let mut run_s: Option<f32> = None;
            let mut spans: Vec<([f32; 2], [f32; 2])> = Vec::new();
            for k in 0..steps {
                let t0 = k as f32 / steps as f32;
                let t1 = (k + 1) as f32 / steps as f32;
                let tm = 0.5 * (t0 + t1);
                let wx = a[0] + (b[0] - a[0]) * tm;
                let wz = a[1] + (b[1] - a[1]) * tm;
                let blocked = !point_in_poly(wx, wz, zone_poly)
                    || placed_obbs.iter().any(|ob| ob.contains_padded(wx, wz, 0.30))
                    || existing_obbs.iter().any(|eb| eb.contains_padded(wx, wz, 0.35))
                    || pt_hits_road_or_water(wx, wz, 0.38)
                    || (!allow_across_alley && pt_on_internal_alley(wx, wz));
                if !blocked {
                    if run_s.is_none() {
                        run_s = Some(t0);
                    }
                } else if let Some(st) = run_s.take() {
                    spans.push((
                        [a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st],
                        [a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0],
                    ));
                }
            }
            if let Some(st) = run_s {
                spans.push(([a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st], b));
            }

            for (sa, sb) in spans {
                let sl = (sb[0] - sa[0]).hypot(sb[1] - sa[1]);
                if sl < 1.15 {
                    continue;
                }
                let ma = [0.5 * (sa[0] + sb[0]), 0.5 * (sa[1] + sb[1])];
                let sdir = [(sb[0] - sa[0]) / sl, (sb[1] - sa[1]) / sl];

                // STRICT 3× PLAYER WIDTH (>= 3.0m) ANTI-TIGHT-CORRIDOR CHECK:
                // 1) Never place a solid fence parallel within <3.0m of another solid fence!
                let tight_wall = placed_walls.iter().any(|&(pa, pb, pgate)| {
                    if pgate {
                        return pt_seg_dist(ma[0], ma[1], pa[0], pa[1], pb[0], pb[1]) < 0.75;
                    }
                    let pl = (pb[0] - pa[0]).hypot(pb[1] - pa[1]).max(1e-4);
                    let pdir = [(pb[0] - pa[0]) / pl, (pb[1] - pa[1]) / pl];
                    let par = (sdir[0] * pdir[0] + sdir[1] * pdir[1]).abs();
                    let d = pt_seg_dist(ma[0], ma[1], pa[0], pa[1], pb[0], pb[1]);
                    // Consecutive frontage panels share a post. Only overlapping
                    // projections can form a parallel slot.
                    let t = (ma[0]-pa[0])*pdir[0] + (ma[1]-pa[1])*pdir[1];
                    let overlap = t+0.5*sl*par > 0.1 && t-0.5*sl*par < pl-0.1;
                    overlap && (d < 0.85 || (par > 0.65 && d < MIN_CORRIDOR_W - 0.05))
                });
                if tight_wall {
                    continue;
                }

                // 2) Never place a solid fence running parallel within <3.0m of a house facade/side wall!
                let tight_house = placed_obbs.iter().any(|ob| {
                    let c = ob.corners();
                    for ei in 0..4 {
                        let ea = c[ei];
                        let eb = c[(ei + 1) % 4];
                        let el = (eb[0] - ea[0]).hypot(eb[1] - ea[1]).max(1e-4);
                        let edir = [(eb[0] - ea[0]) / el, (eb[1] - ea[1]) / el];
                        let par = (sdir[0] * edir[0] + sdir[1] * edir[1]).abs();
                        if par > 0.72 {
                            let d = pt_seg_dist(ma[0], ma[1], ea[0], ea[1], eb[0], eb[1]);
                            if d < MIN_CORRIDOR_W - 0.15 {
                                return true;
                            }
                        }
                    }
                    false
                });
                if tight_house {
                    continue;
                }

                let uid = format!("az_w_{}_{}", cfg.seed, scene.walls.len() + 1);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: wt.to_string(),
                    points: Some(vec![
                        Pt2 { x: (sa[0] * 10.0).round() / 10.0, z: (sa[1] * 10.0).round() / 10.0 },
                        Pt2 { x: (sb[0] * 10.0).round() / 10.0, z: (sb[1] * 10.0).round() / 10.0 },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                placed_walls.push((sa, sb, false));
                generated_wall_uids.push(uid);
                result.walls_added += 1;
            }
        };

        let emit_with_gate = |push_fn: &mut dyn FnMut([f32; 2], [f32; 2], &str, bool, bool),
                              a: [f32; 2],
                              b: [f32; 2],
                              wall_wt: &str,
                              gate_wt: &str,
                              gate_w: f32,
                              gate_frac: f32| {
            let len = (b[0] - a[0]).hypot(b[1] - a[1]);
            if len < gate_w + 1.2 {
                // Narrow lot frontage -> emit wide open gate directly (never seal it shut!)
                if len >= 1.5 {
                    let dx = (b[0] - a[0]) / len;
                    let dz = (b[1] - a[1]) / len;
                    let gw = gate_w.min(len - 0.2);
                    let c = len * 0.5;
                    push_fn(
                        [a[0] + dx * (c - gw * 0.5), a[1] + dz * (c - gw * 0.5)],
                        [a[0] + dx * (c + gw * 0.5), a[1] + dz * (c + gw * 0.5)],
                        gate_wt,
                        true,
                        false,
                    );
                }
                return;
            }
            let dx = (b[0] - a[0]) / len;
            let dz = (b[1] - a[1]) / len;
            let center_d = (len * gate_frac).clamp(gate_w * 0.5 + 0.6, len - gate_w * 0.5 - 0.6);
            let g0 = [a[0] + dx * (center_d - gate_w * 0.5), a[1] + dz * (center_d - gate_w * 0.5)];
            let g1 = [a[0] + dx * (center_d + gate_w * 0.5), a[1] + dz * (center_d + gate_w * 0.5)];
            push_fn(a, g0, wall_wt, false, false);
            push_fn(g0, g1, gate_wt, true, false);
            push_fn(g1, b, wall_wt, false, false);
        };

        // Pick consistent neighbourhood wall styles for visual coherence!
        let rear_wt = match eff_type {
            PlotType::ResidentialTerrace => if seed % 2 == 0 { "brick_wall" } else { "timber_fence" },
            PlotType::ResidentialSemi | PlotType::ResidentialSuburban => "timber_fence",
            PlotType::GatedCommunity => "timber_fence",
            _ => "timber_fence",
        };
        let front_wt = match eff_type {
            PlotType::ResidentialTerrace => if seed % 2 == 0 { "short_wall" } else { "brick_pier_railings" },
            PlotType::ResidentialSemi => if seed % 2 == 0 { "privet_hedge" } else { "short_wall" },
            PlotType::ResidentialSuburban => if seed % 2 == 0 { "privet_hedge" } else { "short_wall" },
            PlotType::GatedCommunity => "short_wall",
            _ => "short_wall",
        };
        let compound_wt = match seed % 3 {
            0 => "brick_wall",
            1 => "brick_pier_railings",
            _ => "stone_wall",
        };

        // A) GATED COMMUNITY EXTERIOR COMPOUND WALL + MULTIPLE WIDE GATES (3.6m–4.2m) ALIGNED TO EVERY ALLEY/PATH!
        if is_gated {
            // Pull exterior compound wall slightly inward so it never encroaches onto external road sidewalks!
            let inset_poly: Vec<[f32; 2]> = zone_poly
                .iter()
                .map(|&p| {
                    let (u, v) = to_uv(p);
                    let du = if u < 0.5 * (u_min + u_max) { 0.45 } else { -0.45 };
                    let dv = if v < 0.5 * (v_min + v_max) { 0.45 } else { -0.45 };
                    to_world(u + du, v + dv)
                })
                .collect();

            let mut total_gates_placed = 0usize;
            for ei in 0..inset_poly.len() {
                let a = inset_poly[ei];
                let b = inset_poly[(ei + 1) % inset_poly.len()];
                let elen = (b[0] - a[0]).hypot(b[1] - a[1]);
                if elen < 3.0 {
                    continue;
                }
                let faces_rd = edge_faces_road(a, b);
                // Collect every internal path / alley endpoint hitting near this perimeter edge!
                let mut gate_ts: Vec<(f32, f32, &'static str)> = Vec::new();
                for pl in &all_paths {
                    for &ep in &[pl.p0, pl.p1] {
                        if pt_seg_dist(ep[0], ep[1], a[0], a[1], b[0], b[1]) < 3.2 {
                            let t = (((ep[0] - a[0]) * (b[0] - a[0]) + (ep[1] - a[1]) * (b[1] - a[1]))
                                / (elen * elen))
                                .clamp(0.08, 0.92);
                            if !gate_ts.iter().any(|&(ot, _, _)| (ot - t).abs() * elen < 6.5) {
                                let (gw, gwt) = if faces_rd {
                                    (4.2f32, "brick_arch_entry")
                                } else {
                                    (3.6f32, "iron_gate")
                                };
                                gate_ts.push((t, gw, gwt));
                            }
                        }
                    }
                }
                // Guarantee a main entry gate on the primary road edge even on compact gated compounds!
                if gate_ts.is_empty() && faces_rd && elen >= 16.0 {
                    gate_ts.push((0.5, 4.2, "brick_arch_entry"));
                }
                gate_ts.sort_by(|x, y| x.0.partial_cmp(&y.0).unwrap_or(std::cmp::Ordering::Equal));

                let dx = (b[0] - a[0]) / elen;
                let dz = (b[1] - a[1]) / elen;
                let mut cur_d = 0.0f32;
                for (t, gw, gwt) in gate_ts {
                    let cd = (t * elen).clamp(gw * 0.5 + 0.8, elen - gw * 0.5 - 0.8);
                    let g_start = (cd - gw * 0.5).max(cur_d);
                    let g_end = (cd + gw * 0.5).min(elen);
                    if g_start > cur_d + 1.2 {
                        push_wall_seg(
                            [a[0] + dx * cur_d, a[1] + dz * cur_d],
                            [a[0] + dx * g_start, a[1] + dz * g_start],
                            compound_wt,
                            false,
                            false,
                        );
                    }
                    push_wall_seg(
                        [a[0] + dx * g_start, a[1] + dz * g_start],
                        [a[0] + dx * g_end, a[1] + dz * g_end],
                        gwt,
                        true,
                        true,
                    );
                    total_gates_placed += 1;
                    cur_d = g_end;
                }
                if elen > cur_d + 1.2 {
                    push_wall_seg(
                        [a[0] + dx * cur_d, a[1] + dz * cur_d],
                        b,
                        compound_wt,
                        false,
                        false,
                    );
                }
            }
            let _ = total_gates_placed;
        }

        // B) Per-House Back Alley Fence + Back Gate, Single Shared Party Fence, and Front Low Wall + Front Gate!
        for (hi, hh) in houses.iter().enumerate() {
            let rb = &rows[hh.row_idx];
            let v_house_back = if rb.faces_neg_v { hh.v_far } else { hh.v_near };
            let v_house_front = if rb.faces_neg_v { hh.v_near } else { hh.v_far };
            let back_depth = (rb.v_back_edge - v_house_back).abs();
            let front_depth = (rb.v_front_edge - v_house_front).abs();

            // 1. Rear Back-Alley Fence with centered open Back Gate (2.2m wide!) opening onto the shared 3.6m Back Alley!
            if back_depth >= MIN_CORRIDOR_W {
                let pa = to_world(hh.lot_u0, rb.v_back_edge);
                let pb = to_world(hh.lot_u1, rb.v_back_edge);
                let gate_frac = ((0.5 * (hh.u0 + hh.u1) - hh.lot_u0) / (hh.lot_u1 - hh.lot_u0).max(1.0)).clamp(0.25, 0.75);
                if rb.has_back_alley {
                    emit_with_gate(&mut push_wall_seg, pa, pb, rear_wt, "garden_gate", 2.2, gate_frac);
                } else {
                    // Rear zone boundary: still add a back gate so players can slip out to surrounding terrain/park!
                    emit_with_gate(&mut push_wall_seg, pa, pb, rear_wt, "garden_gate", 2.2, gate_frac);
                }
            }

            // 2. Single Shared Back-Garden Party Fence (strictly from rear house wall -> back alley fence!)
            //    Emit ONLY on the right side (`hh.lot_u1`) so adjacent houses share EXACTLY ONE party fence (ZERO parallel fences)!
            //    Side passages between Semi-Detached pairs & Detached houses stay 100% OPEN (>= 4.2m wide)!
            if back_depth >= MIN_CORRIDOR_W {
                let p_top = to_world(hh.lot_u1, v_house_back);
                let p_bot = to_world(hh.lot_u1, rb.v_back_edge);
                push_wall_seg(p_top, p_bot, rear_wt, false, false);

                // Also close the left-most rear garden edge facing a 3.4m cross-alley/ginnel cleanly!
                let has_left_same_row = hi > 0
                    && houses[hi - 1].row_idx == hh.row_idx
                    && (houses[hi - 1].lot_u1 - hh.lot_u0).abs() < 1.5;
                if !has_left_same_row {
                    let l_top = to_world(hh.lot_u0, v_house_back);
                    let l_bot = to_world(hh.lot_u0, rb.v_back_edge);
                    push_wall_seg(l_top, l_bot, rear_wt, false, false);
                }
            }

            // 3. Front Garden Dwarf Wall / Hedge + Front Gate (2.2m wide!) — ONLY when NOT flush to road sidewalk!
            //    On curved street-facing rows, orient the front wall parallel to the house's curved street tangent!
            let eff_front_d = if hh.curved_street { rb.front_depth } else { front_depth };
            if eff_front_d >= MIN_CORRIDOR_W {
                let (fa, fb) = if hh.curved_street {
                    let f_off = hh.obb.hd + (eff_front_d - 0.35).max(2.6);
                    let w_ext = hh.obb.hw + if hh.flush_right { 0.0 } else { 0.4 };
                    (
                        [hh.obb.cx - hh.obb.ux[0] * w_ext + hh.obb.uz[0] * f_off, hh.obb.cz - hh.obb.ux[1] * w_ext + hh.obb.uz[1] * f_off],
                        [hh.obb.cx + hh.obb.ux[0] * w_ext + hh.obb.uz[0] * f_off, hh.obb.cz + hh.obb.ux[1] * w_ext + hh.obb.uz[1] * f_off],
                    )
                } else {
                    (to_world(hh.lot_u0, rb.v_front_edge), to_world(hh.lot_u1, rb.v_front_edge))
                };
                let gate_frac = if hh.curved_street {
                    0.5
                } else {
                    ((0.5 * (hh.u0 + hh.u1) - hh.lot_u0) / (hh.lot_u1 - hh.lot_u0).max(1.0)).clamp(0.25, 0.75)
                };
                emit_with_gate(&mut push_wall_seg, fa, fb, front_wt, "garden_gate", 2.2, gate_frac);

                // Low front party divider ONLY on flush terraced/semi central seams (zero side-gap!)
                if hh.flush_right {
                    let (da, db) = if hh.curved_street {
                        let f_off = hh.obb.hd + (eff_front_d - 0.35).max(2.6);
                        (
                            [hh.obb.cx + hh.obb.ux[0] * hh.obb.hw + hh.obb.uz[0] * hh.obb.hd, hh.obb.cz + hh.obb.ux[1] * hh.obb.hw + hh.obb.uz[1] * hh.obb.hd],
                            [hh.obb.cx + hh.obb.ux[0] * hh.obb.hw + hh.obb.uz[0] * f_off, hh.obb.cz + hh.obb.ux[1] * hh.obb.hw + hh.obb.uz[1] * f_off],
                        )
                    } else {
                        (to_world(hh.u1, v_house_front), to_world(hh.u1, rb.v_front_edge))
                    };
                    push_wall_seg(da, db, front_wt, false, false);
                }
            }
        }

        // C) Residents' Common Park Low Borders (open >=4.0m wide entries on all sides!)
        if let Some((pu0, pu1, pv0, pv1)) = park_box {
            for (a, b) in [
                (to_world(pu0, pv0), to_world(pu1, pv0)),
                (to_world(pu0, pv1), to_world(pu1, pv1)),
            ] {
                let len = (b[0] - a[0]).hypot(b[1] - a[1]);
                if len >= 12.0 {
                    let dx = (b[0] - a[0]) / len;
                    let dz = (b[1] - a[1]) / len;
                    // Leave a generous 5.0m open central park gateway on BOTH north & south park edges!
                    let g0 = [a[0] + dx * (len * 0.5 - 2.5), a[1] + dz * (len * 0.5 - 2.5)];
                    let g1 = [a[0] + dx * (len * 0.5 + 2.5), a[1] + dz * (len * 0.5 + 2.5)];
                    push_wall_seg(a, g0, "short_wall", false, false);
                    push_wall_seg(g1, b, "short_wall", false, false);
                }
            }
        }
    }

    // 12. Save selectable live-editable District boundary + parametric metadata!
    if cfg.save_district {
        let [r, g, b] = eff_type.color_rgb();
        let hex = format!("#{:02x}{:02x}{:02x}", r, g, b);
        let idx = scene.districts.len() + 1;
        let did = format!("d_az_{}_{}", cfg.seed, idx);
        let meta = cfg.to_district_meta(generated_bids, generated_stroke_uids, generated_wall_uids);
        scene.districts.push(District {
            id: did.clone(),
            code: format!("Z{}", idx),
            name: eff_type.label().to_string(),
            sub: format!("{} bldgs", result.buildings_added),
            color: hex,
            points: zone_poly
                .iter()
                .map(|p| Pt2 {
                    x: (p[0] * 10.0).round() / 10.0,
                    z: (p[1] * 10.0).round() / 10.0,
                })
                .collect(),
            zone_meta: Some(meta),
        });
        result.district_id = Some(did);
    }

    result
}

/// Connect any Car Park polygon cleanly to the closest external vehicular road (`road_tarmac` / `alley_lane`)
/// by emitting a perpendicular `5.6m` wide `alley_lane` access road from the road's centerline straight `2.4m`
/// into the carpark's entrance throat (triggering seamless T-junction apron + dropped kerbs + aligned 6.0m aisle!).
fn emit_carpark_access_road(
    scene: &mut Scene,
    solved: &crate::wfc_solver::SolvedScene,
    cp_poly: &[[f32; 2]],
    existing_obbs: &[Obb2D],
    placed_obbs: &[Obb2D],
    seed: u32,
) -> Option<String> {
    if cp_poly.len() < 3 {
        return None;
    }
    let mut best: Option<(f32, [f32; 2], [f32; 2], [f32; 2])> = None; // (dist, road_pt, edge_mid, in_dir)
    for i in 0..cp_poly.len() {
        let a = cp_poly[i];
        let b = cp_poly[(i + 1) % cp_poly.len()];
        let elen = (b[0] - a[0]).hypot(b[1] - a[1]);
        if elen < 6.5 {
            continue;
        }
        let mx = 0.5 * (a[0] + b[0]);
        let mz = 0.5 * (a[1] + b[1]);
        let tx = (b[0] - a[0]) / elen;
        let tz = (b[1] - a[1]) / elen;
        let (mut inx, mut inz) = (-tz, tx);
        if !point_in_poly(mx + inx * 1.2, mz + inz * 1.2, cp_poly) {
            inx = -inx;
            inz = -inz;
        }
        // Find closest point on any vehicular road outside this edge
        for r in &solved.road_network.roads {
            if r.is_pavement_band || r.pts.len() < 2 {
                continue;
            }
            for k in 1..r.pts.len() {
                let ra = r.pts[k - 1];
                let rb = r.pts[k];
                let vx = rb[0] - ra[0];
                let vz = rb[1] - ra[1];
                let l2 = vx * vx + vz * vz;
                let t = if l2 > 1e-6 {
                    (((mx - ra[0]) * vx + (mz - ra[1]) * vz) / l2).clamp(0.0, 1.0)
                } else {
                    0.0
                };
                let rp = [ra[0] + vx * t, ra[1] + vz * t];
                let d = (rp[0] - mx).hypot(rp[1] - mz);
                if d > 32.0 || d < 2.2 {
                    continue;
                }
                // Ensure the vector from carpark edge to road points OUTWARD (opposite `in_dir`)
                let ox = (rp[0] - mx) / d;
                let oz = (rp[1] - mz) / d;
                if ox * inx + oz * inz > -0.25 {
                    continue;
                }
                // Ensure the connector doesn't plow through a building!
                let steps = ((d / 1.5).ceil() as usize).max(3);
                let hits_bldg = (1..steps).any(|s| {
                    let f = s as f32 / steps as f32;
                    let qx = mx + (rp[0] - mx) * f;
                    let qz = mz + (rp[1] - mz) * f;
                    existing_obbs.iter().any(|ob| ob.contains_padded(qx, qz, 2.2))
                        || placed_obbs.iter().any(|ob| ob.contains_padded(qx, qz, 2.2))
                });
                if hits_bldg {
                    continue;
                }
                if best.map(|b| d < b.0).unwrap_or(true) {
                    best = Some((d, rp, [mx, mz], [inx, inz]));
                }
            }
        }
    }

    let (_, road_pt, edge_mid, in_dir) = best?;
    let inside_pt = [edge_mid[0] + in_dir[0] * 2.5, edge_mid[1] + in_dir[1] * 2.5];
    let uid = format!("az_cprd_{}_{}", seed, scene.strokes.len() + 1);
    scene.strokes.push(Stroke {
        uid: uid.clone(),
        kind: "poly".into(),
        closed: false,
        ground_type: "alley_lane".into(),
        width: Some(5.6),
        points: Some(vec![
            Pt2 { x: (road_pt[0] * 10.0).round() / 10.0, z: (road_pt[1] * 10.0).round() / 10.0 },
            Pt2 { x: (edge_mid[0] * 10.0).round() / 10.0, z: (edge_mid[1] * 10.0).round() / 10.0 },
            Pt2 { x: (inside_pt[0] * 10.0).round() / 10.0, z: (inside_pt[1] * 10.0).round() / 10.0 },
        ]),
        nodes: None,
        no_auto_wfc: false,
    });
    Some(uid)
}

/// Shared geometric helpers for Coherent Industrial & Commercial Estate Planners:
/// Snaps an endpoint cleanly onto the nearest external vehicular road centerline (within `max_dist`)
/// so `road_solver.rs` automatically welds a crisp T-junction tarmac apron + curved kerb fillets!
fn snap_endpoint_to_road_cl(
    pt: [f32; 2],
    out_dir: [f32; 2],
    solved: &crate::wfc_solver::SolvedScene,
    max_dist: f32,
) -> Option<[f32; 2]> {
    let mut best: Option<(f32, [f32; 2])> = None;
    for r in &solved.road_network.roads {
        if r.is_pavement_band || r.pts.len() < 2 {
            continue;
        }
        for k in 1..r.pts.len() {
            let a = r.pts[k - 1];
            let b = r.pts[k];
            let vx = b[0] - a[0];
            let vz = b[1] - a[1];
            let l2 = vx * vx + vz * vz;
            let t = if l2 > 1e-6 {
                (((pt[0] - a[0]) * vx + (pt[1] - a[1]) * vz) / l2).clamp(0.0, 1.0)
            } else {
                0.0
            };
            let q = [a[0] + vx * t, a[1] + vz * t];
            let d = (q[0] - pt[0]).hypot(q[1] - pt[1]);
            if d > max_dist || d < 0.2 {
                continue;
            }
            let dot = ((q[0] - pt[0]) * out_dir[0] + (q[1] - pt[1]) * out_dir[1]) / d;
            if dot < 0.15 {
                continue;
            }
            if best.map(|be| d < be.0).unwrap_or(true) {
                best = Some((d, q));
            }
        }
    }
    best.map(|(_, q)| q)
}

/// Dedicated Coherent Industrial / Forecourt / Dock Estate Planner:
/// - Small drivable haulage roads (`alley_lane`, 5.8m wide) turning off main roads via T-junctions
/// - Dedicated Staff Car Parks with nailed 5.6m road entrances feeding straight into their 6.0m driving aisles
/// - Wide concrete loading forecourts & outdoor storage yards (lumber/bricks/steel/containers/plant)
/// - Mix of flush light-industrial Trade Units (`workshop`/`garage`) & standalone heavy Warehouses/Lumber Mills
/// - Perimeter security fencing with 6.0m rolled-open `yard_gate` entrances + 3.4m pedestrian flank paths
/// - Strict `>= 3.0m` (3× player width) anti-tight-corridor rule & zero fences across roads/carparks!
fn populate_industrial_estate(
    scene: &mut Scene,
    solved: &crate::wfc_solver::SolvedScene,
    zone_poly: &[[f32; 2]],
    area_m2: f32,
    raw_primary_ux: [f32; 2],
    eff_type: PlotType,
    cfg: &ZoneFillConfig,
) -> ZoneFillResult {
    use crate::model::{parse_key, District};
    use crate::wfc_solver::local_to_world_xf;

    const MIN_CORRIDOR_W: f32 = 3.0;
    const SERVICE_RD_W: f32 = 5.8;
    const CARPARK_RD_W: f32 = 5.6;
    const PED_PATH_W: f32 = 3.4;

    let mut result = ZoneFillResult {
        area_m2,
        ..Default::default()
    };
    let seed = cfg.seed.wrapping_mul(2654435761) ^ (area_m2 as u32);
    let yard_gt: &'static str = if eff_type == PlotType::WaterfrontDock {
        "dock_apron"
    } else {
        "concrete_yard"
    };

    let water_polys: Vec<&[[f32; 2]]> = solved
        .road_network
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| cz.pts.as_slice())
        .collect();

    let mut existing_obbs: Vec<Obb2D> = Vec::with_capacity(solved.buildings.len());
    for b in &solved.buildings {
        let wc = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz);
        let w = (b.bounds.x1 - b.bounds.x0).max(3.0);
        let d = (b.bounds.z1 - b.bounds.z0).max(3.0);
        let ang = b.xform.angle;
        existing_obbs.push(Obb2D::from_center_axes(
            wc[0],
            wc[1],
            w,
            d,
            [ang.cos(), -ang.sin()],
            [ang.sin(), ang.cos()],
        ));
    }

    let pt_hits_road_or_water = |x: f32, z: f32, road_pad: f32| -> bool {
        if water_polys.iter().any(|p| point_in_poly(x, z, p)) {
            return true;
        }
        for r in &solved.road_network.roads {
            let thr = r.half_w + r.sidewalk_w + road_pad;
            for i in 1..r.pts.len() {
                if pt_seg_dist(x, z, r.pts[i - 1][0], r.pts[i - 1][1], r.pts[i][0], r.pts[i][1]) < thr {
                    return true;
                }
            }
        }
        false
    };

    // 1. Orthonormal Industrial Frame (ux = along primary road frontage, uz = inward!)
    let mut best_front: Option<([f32; 2], [f32; 2], f32)> = None;
    for i in 0..zone_poly.len() {
        let a = zone_poly[i];
        let b = zone_poly[(i + 1) % zone_poly.len()];
        let dx = b[0] - a[0];
        let dz = b[1] - a[1];
        let len = dx.hypot(dz);
        if len < 4.0 {
            continue;
        }
        let tx = dx / len;
        let tz = dz / len;
        let mx = 0.5 * (a[0] + b[0]);
        let mz = 0.5 * (a[1] + b[1]);
        let (mut nx, mut nz) = (-tz, tx);
        if !point_in_poly(mx + nx * 1.1, mz + nz * 1.1, zone_poly) {
            nx = -nx;
            nz = -nz;
        }
        let ox = mx - nx * 4.5;
        let oz = mz - nz * 4.5;
        let faces_rd = solved.road_network.roads.iter().any(|r| {
            !r.is_pavement_band
                && (1..r.pts.len()).any(|k| {
                    pt_seg_dist(ox, oz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1])
                        < r.half_w + r.sidewalk_w + 9.0
                })
        });
        let sc = len + if faces_rd { 48.0 } else { 0.0 };
        if best_front.map(|bf| sc > bf.2).unwrap_or(true) {
            best_front = Some(([tx, tz], [nx, nz], sc));
        }
    }
    let (ux, uz) = if let Some((u, v, _)) = best_front {
        (u, v)
    } else {
        let l = raw_primary_ux[0].hypot(raw_primary_ux[1]).max(1e-4);
        let u = [raw_primary_ux[0] / l, raw_primary_ux[1] / l];
        (u, [-u[1], u[0]])
    };

    let to_world = |u: f32, v: f32| -> [f32; 2] { [ux[0] * u + uz[0] * v, ux[1] * u + uz[1] * v] };
    let to_uv = |p: [f32; 2]| -> (f32, f32) { (p[0] * ux[0] + p[1] * ux[1], p[0] * uz[0] + p[1] * uz[1]) };

    let (mut u_min, mut u_max, mut v_min, mut v_max) =
        (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
    for &p in zone_poly {
        let (u, v) = to_uv(p);
        u_min = u_min.min(u);
        u_max = u_max.max(u);
        v_min = v_min.min(v);
        v_max = v_max.max(v);
    }
    let u_span = (u_max - u_min).max(1.0);
    let _v_span = (v_max - v_min).max(1.0);

    let scanline_intervals = |axis_is_v: bool, coord: f32| -> Vec<(f32, f32)> {
        let mut hits: Vec<f32> = Vec::new();
        let n = zone_poly.len();
        for i in 0..n {
            let (au, av) = to_uv(zone_poly[i]);
            let (bu, bv) = to_uv(zone_poly[(i + 1) % n]);
            let (p0, p1, q0, q1) = if axis_is_v { (av, bv, au, bu) } else { (au, bu, av, bv) };
            if (p0 <= coord && p1 > coord) || (p1 <= coord && p0 > coord) {
                let t = (coord - p0) / (p1 - p0);
                hits.push(q0 + (q1 - q0) * t);
            }
        }
        hits.sort_by(|a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
        let mut out = Vec::new();
        for pair in hits.chunks_exact(2) {
            if pair[1] > pair[0] + 0.5 {
                out.push((pair[0], pair[1]));
            }
        }
        out
    };
    let intersect_intervals = |a: &[(f32, f32)], b: &[(f32, f32)]| -> Vec<(f32, f32)> {
        let mut out = Vec::new();
        for &(a0, a1) in a {
            for &(b0, b1) in b {
                let s0 = a0.max(b0);
                let s1 = a1.min(b1);
                if s1 > s0 + 0.5 {
                    out.push((s0, s1));
                }
            }
        }
        out
    };
    let subtract_interval = |segs: Vec<(f32, f32)>, cut0: f32, cut1: f32| -> Vec<(f32, f32)> {
        let mut out = Vec::new();
        for (s0, s1) in segs {
            if cut1 <= s0 || cut0 >= s1 {
                out.push((s0, s1));
            } else {
                if cut0 > s0 + 0.5 {
                    out.push((s0, cut0));
                }
                if s1 > cut1 + 0.5 {
                    out.push((cut1, s1));
                }
            }
        }
        out
    };
    let clip_poly_halfplane = |poly: &[[f32; 2]], orig: [f32; 2], keep_n: [f32; 2]| -> Vec<[f32; 2]> {
        if poly.len() < 3 {
            return Vec::new();
        }
        let sdist = |p: [f32; 2]| -> f32 { (p[0] - orig[0]) * keep_n[0] + (p[1] - orig[1]) * keep_n[1] };
        let mut out: Vec<[f32; 2]> = Vec::with_capacity(poly.len() + 2);
        let n = poly.len();
        for i in 0..n {
            let a = poly[i];
            let b = poly[(i + 1) % n];
            let da = sdist(a);
            let db = sdist(b);
            let ina = da >= -1e-4;
            let inb = db >= -1e-4;
            if ina {
                out.push(a);
            }
            if ina != inb {
                let denom = da - db;
                if denom.abs() > 1e-6 {
                    let t = (da / denom).clamp(0.0, 1.0);
                    out.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
                }
            }
        }
        let mut clean: Vec<[f32; 2]> = Vec::with_capacity(out.len());
        for p in out {
            if clean.last().map(|l| (l[0] - p[0]).hypot(l[1] - p[1]) > 0.18).unwrap_or(true) {
                clean.push(p);
            }
        }
        if clean.len() > 2
            && (clean[0][0] - clean.last().unwrap()[0]).hypot(clean[0][1] - clean.last().unwrap()[1]) < 0.18
        {
            clean.pop();
        }
        clean
    };
    let clip_zone_to_uv_box = |u0: f32, u1: f32, v0: f32, v1: f32| -> Vec<[f32; 2]> {
        let mut p = zone_poly.to_vec();
        p = clip_poly_halfplane(&p, to_world(u0, 0.0), ux);
        p = clip_poly_halfplane(&p, to_world(u1, 0.0), [-ux[0], -ux[1]]);
        p = clip_poly_halfplane(&p, to_world(0.0, v0), uz);
        p = clip_poly_halfplane(&p, to_world(0.0, v1), [-uz[0], -uz[1]]);
        p
    };
    let poly_area_2d = |poly: &[[f32; 2]]| -> f32 {
        if poly.len() < 3 {
            return 0.0;
        }
        let mut a2 = 0.0f32;
        for i in 0..poly.len() {
            let p = poly[i];
            let q = poly[(i + 1) % poly.len()];
            a2 += p[0] * q[1] - q[0] * p[1];
        }
        a2.abs() * 0.5
    };

    // 2. Plan Internal Estate Road Network (`alley_lane`, 5.8m), Staff Car Park(s), Loading Forecourts & Shed Bands!
    let min_s = cfg.min_scale.clamp(0.75, 2.25);
    let max_s = cfg.max_scale.clamp(min_s, 2.50);
    let shed_wc = ((4.0 * ((min_s + max_s) * 0.5)).round() as i32).clamp(4, 7); // 12m..21m wide industrial sheds
    let shed_dc = ((3.2 * ((min_s + max_s) * 0.5)).round() as i32).clamp(3, 5); // 9m..15m deep
    let trade_wc = 4i32; // 12m wide flush light-industrial trade units
    let bd_main = shed_dc as f32 * CELL_SIZE;

    struct IndRoad {
        pts: Vec<[f32; 2]>,
        width: f32,
        ground_type: &'static str,
    }
    struct IndUnit {
        u0: f32,
        u1: f32,
        v_near: f32,
        yard_u0: f32,
        yard_u1: f32,
        yard_v0: f32,
        yard_v1: f32,
        w_cells: i32,
        d_cells: i32,
        obb: Obb2D,
        angle: f32,
        btype: &'static str,
        floors: u32,
    }
    struct CarParkBox {
        u0: f32,
        u1: f32,
        v0: f32,
        v1: f32,
        entry_from_neg_u: bool,
        entry_from_neg_v: bool,
        entry_axis_is_u: bool,
    }

    let mut ind_roads: Vec<IndRoad> = Vec::new();
    let mut carparks: Vec<CarParkBox> = Vec::new();
    let mut units: Vec<IndUnit> = Vec::new();
    let max_bldgs = if cfg.target_count > 0 { cfg.target_count } else { 14 };

    let shed_fits = |obb: &Obb2D, placed: &[IndUnit]| -> bool {
        let c = obb.corners();
        for p in [
            [obb.cx, obb.cz],
            c[0],
            c[1],
            c[2],
            c[3],
            [0.5 * (c[0][0] + c[1][0]), 0.5 * (c[0][1] + c[1][1])],
            [0.5 * (c[1][0] + c[2][0]), 0.5 * (c[1][1] + c[2][1])],
            [0.5 * (c[2][0] + c[3][0]), 0.5 * (c[2][1] + c[3][1])],
            [0.5 * (c[3][0] + c[0][0]), 0.5 * (c[3][1] + c[0][1])],
        ] {
            if !point_in_poly(p[0], p[1], zone_poly) || pt_hits_road_or_water(p[0], p[1], 0.55) {
                return false;
            }
        }
        if existing_obbs.iter().any(|eb| eb.overlaps(obb, 2.0)) {
            return false;
        }
        if placed.iter().any(|u| u.obb.overlaps(obb, -0.05)) {
            return false;
        }
        true
    };

    let v_start = v_min + 1.2;
    let v_end = v_max - 1.2;
    let avail_v = (v_end - v_start).max(1.0);
    let is_deep_estate = avail_v >= 2.0 * (bd_main + 9.0) + SERVICE_RD_W + 4.0 && max_bldgs >= 2;
    let is_compact_one = max_bldgs == 1 || avail_v < 26.0;

    if is_deep_estate {
        // FULL INDUSTRIAL ESTATE WITH CENTRAL HAULAGE SPINE ROAD + ACCESS ROADS TO FORECOURTS & STAFF CAR PARK!
        //   North Wing: [Perimeter / Rear Fire Lane >=3.8m] -> North Warehouses/Trade Units -> [North Loading Forecourt 11m]
        //   ======== CENTRAL HAULAGE SPINE ROAD (5.8m alley_lane) ========
        //   South Wing: [South Loading Forecourt 11m] -> South Warehouses -> [South Rear Fire Lane >=3.8m]
        //   Plus 1–2 Perpendicular Estate Access Roads (5.8m alley_lane) welded straight into North & South Main Roads!
        let v_spine = 0.5 * (v_start + v_end);
        let spine_v0 = v_spine - SERVICE_RD_W * 0.5;
        let spine_v1 = v_spine + SERVICE_RD_W * 0.5;

        // Horizontal Central Haulage Spine Road spanning across the estate
        let spine_ivs = scanline_intervals(true, v_spine);
        let (sp_u0, sp_u1) = spine_ivs
            .iter()
            .max_by(|a, b| (a.1 - a.0).partial_cmp(&(b.1 - b.0)).unwrap_or(std::cmp::Ordering::Equal))
            .copied()
            .unwrap_or((u_min + 4.0, u_max - 4.0));
        let sp_p0 = snap_endpoint_to_road_cl(to_world(sp_u0 + 2.0, v_spine), [-ux[0], -ux[1]], solved, 14.0)
            .unwrap_or_else(|| to_world(sp_u0 + 3.0, v_spine));
        let sp_p1 = snap_endpoint_to_road_cl(to_world(sp_u1 - 2.0, v_spine), ux, solved, 14.0)
            .unwrap_or_else(|| to_world(sp_u1 - 3.0, v_spine));
        ind_roads.push(IndRoad {
            pts: vec![sp_p0, sp_p1],
            width: SERVICE_RD_W,
            ground_type: "alley_lane",
        });

        // 1 or 2 Perpendicular Estate Entry/Exit Access Roads welded cleanly to external north & south main streets!
        let mut access_us: Vec<f32> = Vec::new();
        if u_span >= 72.0 {
            access_us.push(u_min + u_span * 0.30);
            access_us.push(u_min + u_span * 0.72);
        } else {
            access_us.push(u_min + u_span * 0.34);
        }
        for &au in &access_us {
            let v_ivs = scanline_intervals(false, au);
            if let Some(&(av0, av1)) = v_ivs.iter().max_by(|a, b| (a.1 - a.0).partial_cmp(&(b.1 - b.0)).unwrap_or(std::cmp::Ordering::Equal)) {
                let p_north = snap_endpoint_to_road_cl(to_world(au, av0), [-uz[0], -uz[1]], solved, 18.0)
                    .unwrap_or_else(|| to_world(au, av0 - 0.5));
                let p_mid = to_world(au, v_spine);
                let p_south_snap = snap_endpoint_to_road_cl(to_world(au, av1), uz, solved, 18.0);
                let mut pts = vec![p_north, p_mid];
                if let Some(ps) = p_south_snap {
                    pts.push(ps);
                } else {
                    pts.push(to_world(au, (v_spine + 12.0).min(av1 - 3.0)));
                }
                ind_roads.push(IndRoad {
                    pts,
                    width: SERVICE_RD_W,
                    ground_type: "alley_lane",
                });
            }
        }

        // Reserve dedicated Staff Car Park right beside the first Estate Access Road in the North-West wing!
        // Sized >= 18m × 16m so BS 8300 packs 2 crisp rows + a 6.0m driving aisle straight off the access road!
        let main_au = access_us[0];
        let cp_v0 = v_start + 1.5;
        let cp_v1 = (spine_v0 - 1.2).min(cp_v0 + 21.0);
        let cp_iv = intersect_intervals(&scanline_intervals(true, cp_v0 + 1.0), &scanline_intervals(true, cp_v1 - 1.0));
        if let Some(&(lu, _)) = cp_iv.first() {
            let cp_u1 = main_au - SERVICE_RD_W * 0.5 - 1.0;
            let cp_u0 = (lu + 1.4).max(cp_u1 - 26.0);
            if cp_u1 - cp_u0 >= 15.0 && cp_v1 - cp_v0 >= 15.0 {
                carparks.push(CarParkBox {
                    u0: cp_u0,
                    u1: cp_u1,
                    v0: cp_v0,
                    v1: cp_v1,
                    entry_from_neg_u: false, // Access spur enters cleanly from the Estate Access Road on +u!
                    entry_from_neg_v: false,
                    entry_axis_is_u: true,
                });
                // Emit dedicated 5.6m Carpark Access Spur straight from Estate Access Road into the Carpark's 6.0m center aisle!
                let aisle_v = 0.5 * (cp_v0 + cp_v1);
                ind_roads.push(IndRoad {
                    pts: vec![
                        to_world(main_au, aisle_v),
                        to_world(cp_u1, aisle_v),
                        to_world(cp_u1 - 2.6, aisle_v),
                    ],
                    width: CARPARK_RD_W,
                    ground_type: "alley_lane",
                });
            }
        }

        // Place North Wing & South Wing Industrial Warehouses / Flush Trade Units facing straight onto the Central Haulage Spine!
        let wings = [
            // North wing: faces +uz (south toward Central Spine Road), loading forecourt sits between building and Spine!
            (v_start + 3.6, spine_v0 - 0.6, false),
            // South wing: faces -uz (north toward Central Spine Road), loading forecourt sits between Spine and building!
            (spine_v1 + 0.6, v_end - 3.6, true),
        ];

        for (wi, &(wv0, wv1, faces_neg_v)) in wings.iter().enumerate() {
            let w_depth = wv1 - wv0;
            if w_depth < bd_main + 6.5 {
                continue;
            }
            let fc_depth = (w_depth - bd_main).clamp(8.5, 14.5);
            let (b_v0, b_v1) = if faces_neg_v {
                // Forecourt on north (near spine), building behind it
                (wv0 + fc_depth, (wv0 + fc_depth + bd_main).min(wv1))
            } else {
                // Building on north (near perimeter fire lane), forecourt south (facing spine)
                ((wv1 - fc_depth - bd_main).max(wv0), wv1 - fc_depth)
            };
            let iv0 = scanline_intervals(true, b_v0 + 0.4);
            let iv1 = scanline_intervals(true, b_v1 - 0.4);
            let mut segs = intersect_intervals(&iv0, &iv1);
            segs = segs
                .into_iter()
                .filter_map(|(a, b)| if b - a >= 13.0 { Some((a + 1.8, b - 1.8)) } else { None })
                .collect();
            for &au in &access_us {
                segs = subtract_interval(segs, au - SERVICE_RD_W * 0.5 - 1.2, au + SERVICE_RD_W * 0.5 + 1.2);
            }
            for cp in &carparks {
                if b_v1 > cp.v0 - 1.5 && b_v0 < cp.v1 + 1.5 {
                    segs = subtract_interval(segs, cp.u0 - 1.5, cp.u1 + 1.5);
                }
            }

            let front_dir = if faces_neg_v { [-uz[0], -uz[1]] } else { uz };
            let b_angle = front_dir[0].atan2(front_dir[1]);
            let b_ux = [b_angle.cos(), -b_angle.sin()];
            let b_uz = [b_angle.sin(), b_angle.cos()];
            let vc = 0.5 * (b_v0 + b_v1);
            let cur_dc = ((b_v1 - b_v0) / CELL_SIZE).round().clamp(3.0, 5.0) as i32;
            let cur_bd = cur_dc as f32 * CELL_SIZE;

            for (si, (s0, s1)) in segs.into_iter().enumerate() {
                if units.len() >= max_bldgs {
                    break;
                }
                let seg_len = s1 - s0;
                // Alternate coherent industrial sub-styles: flush light-industrial trade units on one wing,
                // standalone heavy warehouses/lumber mills + spacious storage yards on the other!
                let use_trade_terrace = eff_type == PlotType::Industrial && wi == 0 && seg_len >= 26.0 && (seed + si as u32) % 2 == 0;
                if use_trade_terrace {
                    let bw = trade_wc as f32 * CELL_SIZE; // 12m flush units
                    let n_fit = ((seg_len - 2.0) / bw).floor().clamp(1.0, 3.0) as usize;
                    let used = n_fit as f32 * bw;
                    let start_u = s0 + (seg_len - used) * 0.5;
                    for k in 0..n_fit {
                        if units.len() >= max_bldgs {
                            break;
                        }
                        let hu0 = start_u + k as f32 * bw;
                        let hu1 = hu0 + bw;
                        let [wx, wz] = to_world(0.5 * (hu0 + hu1), vc);
                        let obb = Obb2D::from_center_axes(wx, wz, bw, cur_bd, b_ux, b_uz);
                        if shed_fits(&obb, &units) {
                            let h = hash_u32(seed ^ (wi as u32 * 401) ^ (si as u32 * 73) ^ (k as u32 * 29));
                            let btype = if (h % 2) == 0 { "workshop" } else { "garage" };
                            units.push(IndUnit {
                                u0: hu0,
                                u1: hu1,
                                v_near: b_v0,
                                yard_u0: if k == 0 { s0 } else { hu0 },
                                yard_u1: if k + 1 == n_fit { s1 } else { hu1 },
                                yard_v0: wv0,
                                yard_v1: wv1,
                                w_cells: trade_wc,
                                d_cells: cur_dc,
                                obb,
                                angle: b_angle,
                                btype,
                                floors: 1,
                            });
                        }
                    }
                } else {
                    // Heavy standalone Warehouses / Lumber Mills / Gas Station separated by >= 7.0m haulage & storage yards!
                    let bw = (shed_wc as f32 * CELL_SIZE).min((seg_len - 2.0).max(9.0));
                    let wc_actual = (bw / CELL_SIZE).floor().clamp(3.0, 7.0) as i32;
                    let bw_actual = wc_actual as f32 * CELL_SIZE;
                    let yard_gap = 7.5f32;
                    let pitch = bw_actual + yard_gap;
                    let n_fit = (((seg_len + yard_gap) / pitch).floor() as usize).max(if seg_len >= bw_actual + 1.0 { 1 } else { 0 });
                    let used = n_fit as f32 * bw_actual + n_fit.saturating_sub(1) as f32 * yard_gap;
                    let start_u = s0 + ((seg_len - used) * 0.5).max(0.0);
                    for k in 0..n_fit {
                        if units.len() >= max_bldgs {
                            break;
                        }
                        let hu0 = start_u + k as f32 * pitch;
                        let hu1 = hu0 + bw_actual;
                        let [wx, wz] = to_world(0.5 * (hu0 + hu1), vc);
                        let obb = Obb2D::from_center_axes(wx, wz, bw_actual, cur_bd, b_ux, b_uz);
                        if shed_fits(&obb, &units) {
                            let h = hash_u32(seed ^ (wi as u32 * 607) ^ (si as u32 * 89) ^ (k as u32 * 43));
                            let (btype, floors) = pick_building_for_plot(eff_type, bw_actual, cur_bd, wi == 0 && k == 0, h);
                            let yu0 = if k == 0 { s0 } else { hu0 - yard_gap * 0.5 };
                            let yu1 = if k + 1 == n_fit { s1 } else { hu1 + yard_gap * 0.5 };
                            units.push(IndUnit {
                                u0: hu0,
                                u1: hu1,
                                v_near: b_v0,
                                yard_u0: yu0,
                                yard_u1: yu1,
                                yard_v0: wv0,
                                yard_v1: wv1,
                                w_cells: wc_actual,
                                d_cells: cur_dc,
                                obb,
                                angle: b_angle,
                                btype,
                                floors,
                            });
                            // Emit a crisp 5.8m Haulage Forecourt Branch Spur from the Central Spine into the forecourt throat!
                            let fc_u = 0.5 * (hu0 + hu1);
                            let fc_in_v = if faces_neg_v { wv0 + 2.8 } else { wv1 - 2.8 };
                            ind_roads.push(IndRoad {
                                pts: vec![to_world(fc_u, v_spine), to_world(fc_u, fc_in_v)],
                                width: SERVICE_RD_W,
                                ground_type: "alley_lane",
                            });
                        }
                    }
                }
            }
        }

        // Wide 3.4m pedestrian safety walkway connecting Staff Car Park straight down to the Central Spine & Workshops!
        if let Some(cp) = carparks.first() {
            let pu = 0.5 * (cp.u0 + cp.u1);
            ind_roads.push(IndRoad {
                pts: vec![to_world(pu, cp.v1), to_world(pu, v_spine)],
                width: PED_PATH_W,
                ground_type: "pavement",
            });
        }
    } else {
        // COMPACT / SINGLE-DEPOT OR SHALLOW INDUSTRIAL YARD:
        // Front Loading Forecourt + Staff Car Park side-by-side off a clean 5.8m Access Road from the main street!
        let front_dir = [-uz[0], -uz[1]]; // faces front road
        let b_angle = front_dir[0].atan2(front_dir[1]);
        let b_ux = [b_angle.cos(), -b_angle.sin()];
        let b_uz = [b_angle.sin(), b_angle.cos()];

        let fc_d = (avail_v - bd_main - 2.0).clamp(6.5, 14.5);
        let b_v0 = (v_start + fc_d).min(v_end - bd_main - 1.0).max(v_start + 1.5);
        let b_v1 = (b_v0 + bd_main).min(v_end - 1.0);
        let cur_dc = ((b_v1 - b_v0) / CELL_SIZE).floor().clamp(3.0, 5.0) as i32;
        let cur_bd = cur_dc as f32 * CELL_SIZE;

        // Reserve Staff Car Park on the left flank (if block is wide enough >= 34m)
        let mut build_u0 = u_min + 2.0;
        let build_u1 = u_max - 2.0;
        if u_span >= 34.0 && area_m2 >= 750.0 {
            let cp_w = (u_span * 0.34).clamp(14.5, 22.0);
            let cp_u0 = u_min + 1.6;
            let cp_u1 = cp_u0 + cp_w;
            let cp_v0 = v_start + 1.0;
            let cp_v1 = (v_end - 1.2).min(cp_v0 + 22.0);
            if cp_v1 - cp_v0 >= 14.0 {
                carparks.push(CarParkBox {
                    u0: cp_u0,
                    u1: cp_u1,
                    v0: cp_v0,
                    v1: cp_v1,
                    entry_from_neg_u: false,
                    entry_from_neg_v: true,
                    entry_axis_is_u: false,
                });
                let cp_mid_u = 0.5 * (cp_u0 + cp_u1);
                let rd_start = snap_endpoint_to_road_cl(to_world(cp_mid_u, cp_v0), [-uz[0], -uz[1]], solved, 18.0)
                    .unwrap_or_else(|| to_world(cp_mid_u, v_min - 1.0));
                ind_roads.push(IndRoad {
                    pts: vec![rd_start, to_world(cp_mid_u, cp_v0), to_world(cp_mid_u, cp_v0 + 2.6)],
                    width: CARPARK_RD_W,
                    ground_type: "alley_lane",
                });
                build_u0 = cp_u1 + 2.2;
            }
        }

        let avail_u = (build_u1 - build_u0).max(9.0);
        let wc_actual = if is_compact_one {
            ((avail_u * 0.55) / CELL_SIZE).round().clamp(4.0, 6.0) as i32
        } else {
            shed_wc.clamp(4, 6)
        };
        let bw = wc_actual as f32 * CELL_SIZE;
        let gap = 7.0f32;
        let n_fit = if is_compact_one {
            1usize
        } else {
            (((avail_u + gap) / (bw + gap)).floor() as usize).clamp(1, max_bldgs)
        };
        let used = n_fit as f32 * bw + n_fit.saturating_sub(1) as f32 * gap;
        let start_u = build_u0 + ((avail_u - used) * 0.5).max(0.0);
        let vc = 0.5 * (b_v0 + b_v1);

        for k in 0..n_fit {
            let hu0 = start_u + k as f32 * (bw + gap);
            let hu1 = hu0 + bw;
            let [wx, wz] = to_world(0.5 * (hu0 + hu1), vc);
            let obb = Obb2D::from_center_axes(wx, wz, bw, cur_bd, b_ux, b_uz);
            if shed_fits(&obb, &units) {
                let h = hash_u32(seed ^ (k as u32 * 197));
                let (btype, floors) = pick_building_for_plot(eff_type, bw, cur_bd, k == 0, h);
                let yu0 = if k == 0 { build_u0 } else { hu0 - gap * 0.5 };
                let yu1 = if k + 1 == n_fit { build_u1 } else { hu1 + gap * 0.5 };
                units.push(IndUnit {
                    u0: hu0,
                    u1: hu1,
                    v_near: b_v0,
                    yard_u0: yu0,
                    yard_u1: yu1,
                    yard_v0: v_start,
                    yard_v1: v_end,
                    w_cells: wc_actual,
                    d_cells: cur_dc,
                    obb,
                    angle: b_angle,
                    btype,
                    floors,
                });
                // Dedicated 5.8m Haulage Forecourt Access Road straight from main street into the loading apron!
                let fc_u = 0.5 * (hu0 + hu1);
                let rd_start = snap_endpoint_to_road_cl(to_world(fc_u, v_start), [-uz[0], -uz[1]], solved, 18.0)
                    .unwrap_or_else(|| to_world(fc_u, v_min - 1.0));
                ind_roads.push(IndRoad {
                    pts: vec![rd_start, to_world(fc_u, v_start), to_world(fc_u, v_start + 3.2)],
                    width: SERVICE_RD_W,
                    ground_type: "alley_lane",
                });
            }
        }
    }

    // 3. Write all Industrial Buildings into scene.cells + scene.transforms!
    let mut max_gx = 180i32;
    for k in scene.cells.keys() {
        if let Some((gx, _)) = parse_key(k) {
            max_gx = max_gx.max(gx);
        }
    }
    let mut stage_gx = max_gx + 6;
    let stage_gz = -40i32;

    let mut generated_bids: Vec<String> = Vec::with_capacity(units.len());
    let mut generated_stroke_uids: Vec<String> = Vec::new();
    let mut generated_wall_uids: Vec<String> = Vec::new();
    let placed_obbs: Vec<Obb2D> = units.iter().map(|u| u.obb).collect();

    for (ui, u) in units.iter().enumerate() {
        let bid = format!("az_{}_{}", cfg.seed, scene.transforms.len() + ui + 1);
        let gx0 = stage_gx;
        let gz0 = stage_gz;
        stage_gx += u.w_cells + 3;
        for dz in 0..u.d_cells {
            for dx in 0..u.w_cells {
                scene.cells.insert(
                    key_of(gx0 + dx, gz0 + dz),
                    CellData {
                        building_id: bid.clone(),
                        btype: u.btype.to_string(),
                        floors: Some(u.floors),
                        room_override: None,
                        floor_override: None,
                        cladding: None,
                        paint: None,
                        trim: None,
                        roof: None,
                        sign_text: None,
                        sign_tone: None,
                        door_overrides: None,
                    },
                );
                result.cells_added += 1;
            }
        }
        let lcx = (gx0 as f32 + u.w_cells as f32 * 0.5) * CELL_SIZE;
        let lcz = (gz0 as f32 + u.d_cells as f32 * 0.5) * CELL_SIZE;
        scene.transforms.insert(
            bid.clone(),
            BuildingTransform {
                ox: ((u.obb.cx - lcx) * 100.0).round() / 100.0,
                oy: 0.0,
                oz: ((u.obb.cz - lcz) * 100.0).round() / 100.0,
                angle: (u.angle * 10000.0).round() / 10000.0,
            },
        );
        generated_bids.push(bid);
        result.buildings_added += 1;
    }

    // 4. Emit Small Industrial Access Roads (`alley_lane`) & Pedestrian Cut-Throughs (`pavement`)!
    for (ri, r) in ind_roads.iter().enumerate() {
        let uid = format!("az_indrd_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, ri);
        scene.strokes.push(Stroke {
            uid: uid.clone(),
            kind: "poly".into(),
            closed: false,
            ground_type: r.ground_type.to_string(),
            width: Some(r.width),
            points: Some(
                r.pts
                    .iter()
                    .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                    .collect(),
            ),
            nodes: None,
            no_auto_wfc: false,
        });
        generated_stroke_uids.push(uid);
        result.paths_added += 1;
    }

    // 5. Emit Dedicated Staff Car Parks (`carpark`) & Loading Forecourts / Storage Yards (`concrete_yard` / `dock_apron`)!
    if cfg.carve_yards {
        for (ci, cp) in carparks.iter().enumerate() {
            let poly = clip_zone_to_uv_box(cp.u0, cp.u1, cp.v0, cp.v1);
            let a = poly_area_2d(&poly);
            if poly.len() >= 3 && a >= 90.0 {
                let uid = format!("az_cp_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, ci);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: true,
                    ground_type: "carpark".into(),
                    width: None,
                    points: Some(
                        poly.iter()
                            .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                            .collect(),
                    ),
                    nodes: None,
                    no_auto_wfc: true, // Managed carpark: urban_wfc fills bays/cars/aisles, our planner controls perimeter knee-rails cleanly!
                });
                generated_stroke_uids.push(uid);
                result.yards_added += 1;
                result.lot_areas.push(a);
            }
        }
        for (ui, u) in units.iter().enumerate() {
            let poly = clip_zone_to_uv_box(u.yard_u0, u.yard_u1, u.yard_v0, u.yard_v1);
            let a = poly_area_2d(&poly);
            if poly.len() >= 3 && a >= 60.0 {
                let uid = format!("az_yard_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, ui);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: true,
                    ground_type: yard_gt.to_string(),
                    width: None,
                    points: Some(
                        poly.iter()
                            .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                            .collect(),
                    ),
                    nodes: None,
                    no_auto_wfc: true, // urban_wfc fills lumber/bricks/steel/containers/floodlights, ZERO double-fencing!
                });
                generated_stroke_uids.push(uid);
                result.yards_added += 1;
                result.lot_areas.push(a);
            }
        }
    }

    // 6. Emit Industrial Perimeter Security Fence + Rolled-Open 6.0m `yard_gate`s + Carpark Knee-Rails (ZERO blocked entrances!)
    if cfg.inner_walls {
        let mut placed_walls: Vec<([f32; 2], [f32; 2], bool)> = Vec::new();

        let pt_on_ind_road = |x: f32, z: f32, pad: f32| -> bool {
            ind_roads.iter().any(|r| {
                r.pts.windows(2).any(|w| {
                    pt_seg_dist(x, z, w[0][0], w[0][1], w[1][0], w[1][1]) < r.width * 0.5 + pad
                })
            })
        };

        let mut push_wall = |a: [f32; 2], b: [f32; 2], wt: &str, is_gate: bool, allow_on_road: bool| {
            let len = (b[0] - a[0]).hypot(b[1] - a[1]);
            if len < if is_gate { 2.0 } else { 1.4 } {
                return;
            }
            if is_gate {
                let mx = 0.5 * (a[0] + b[0]);
                let mz = 0.5 * (a[1] + b[1]);
                if placed_obbs.iter().any(|ob| ob.contains_padded(mx, mz, 0.35))
                    || pt_hits_road_or_water(mx, mz, 0.25)
                {
                    return;
                }
                let uid = format!("az_ig_{}_{}", cfg.seed, scene.walls.len() + 1);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: wt.to_string(),
                    points: Some(vec![
                        Pt2 { x: (a[0] * 10.0).round() / 10.0, z: (a[1] * 10.0).round() / 10.0 },
                        Pt2 { x: (b[0] * 10.0).round() / 10.0, z: (b[1] * 10.0).round() / 10.0 },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                placed_walls.push((a, b, true));
                generated_wall_uids.push(uid);
                result.walls_added += 1;
                return;
            }

            let steps = ((len / 0.85).ceil() as usize).max(3);
            let mut run_s: Option<f32> = None;
            let mut spans: Vec<([f32; 2], [f32; 2])> = Vec::new();
            for k in 0..steps {
                let t0 = k as f32 / steps as f32;
                let t1 = (k + 1) as f32 / steps as f32;
                let tm = 0.5 * (t0 + t1);
                let wx = a[0] + (b[0] - a[0]) * tm;
                let wz = a[1] + (b[1] - a[1]) * tm;
                let blocked = !point_in_poly(wx, wz, zone_poly)
                    || placed_obbs.iter().any(|ob| ob.contains_padded(wx, wz, 0.40))
                    || existing_obbs.iter().any(|eb| eb.contains_padded(wx, wz, 0.40))
                    || pt_hits_road_or_water(wx, wz, 0.40)
                    || (!allow_on_road && pt_on_ind_road(wx, wz, 0.25));
                if !blocked {
                    if run_s.is_none() {
                        run_s = Some(t0);
                    }
                } else if let Some(st) = run_s.take() {
                    spans.push((
                        [a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st],
                        [a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0],
                    ));
                }
            }
            if let Some(st) = run_s {
                spans.push(([a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st], b));
            }
            for (sa, sb) in spans {
                let sl = (sb[0] - sa[0]).hypot(sb[1] - sa[1]);
                if sl < 1.5 {
                    continue;
                }
                let ma = [0.5 * (sa[0] + sb[0]), 0.5 * (sa[1] + sb[1])];
                let sdir = [(sb[0] - sa[0]) / sl, (sb[1] - sa[1]) / sl];
                // Strict >= 3.0m (3x player width) parallel wall & building clearance!
                let tight_w = placed_walls.iter().any(|&(pa, pb, pg)| {
                    if pg {
                        return pt_seg_dist(ma[0], ma[1], pa[0], pa[1], pb[0], pb[1]) < 0.85;
                    }
                    let pl = (pb[0] - pa[0]).hypot(pb[1] - pa[1]).max(1e-4);
                    let pdir = [(pb[0] - pa[0]) / pl, (pb[1] - pa[1]) / pl];
                    let par = (sdir[0] * pdir[0] + sdir[1] * pdir[1]).abs();
                    let d = pt_seg_dist(ma[0], ma[1], pa[0], pa[1], pb[0], pb[1]);
                    // Consecutive frontage panels share a post. Only overlapping
                    // projections can form a parallel slot.
                    let t = (ma[0]-pa[0])*pdir[0] + (ma[1]-pa[1])*pdir[1];
                    let overlap = t+0.5*sl*par > 0.1 && t-0.5*sl*par < pl-0.1;
                    overlap && (d < 0.85 || (par > 0.65 && d < MIN_CORRIDOR_W - 0.05))
                });
                if tight_w {
                    continue;
                }
                let tight_b = placed_obbs.iter().any(|ob| {
                    let c = ob.corners();
                    (0..4).any(|ei| {
                        let ea = c[ei];
                        let eb = c[(ei + 1) % 4];
                        let el = (eb[0] - ea[0]).hypot(eb[1] - ea[1]).max(1e-4);
                        let ed = [(eb[0] - ea[0]) / el, (eb[1] - ea[1]) / el];
                        let par = (sdir[0] * ed[0] + sdir[1] * ed[1]).abs();
                        par > 0.72 && pt_seg_dist(ma[0], ma[1], ea[0], ea[1], eb[0], eb[1]) < MIN_CORRIDOR_W - 0.15
                    })
                });
                if tight_b {
                    continue;
                }
                let uid = format!("az_iw_{}_{}", cfg.seed, scene.walls.len() + 1);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: wt.to_string(),
                    points: Some(vec![
                        Pt2 { x: (sa[0] * 10.0).round() / 10.0, z: (sa[1] * 10.0).round() / 10.0 },
                        Pt2 { x: (sb[0] * 10.0).round() / 10.0, z: (sb[1] * 10.0).round() / 10.0 },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                placed_walls.push((sa, sb, false));
                generated_wall_uids.push(uid);
                result.walls_added += 1;
            }
        };

        let perim_wt = match eff_type {
            PlotType::WaterfrontDock => "precast_wall",
            PlotType::ForecourtTransit => "short_wall",
            _ => match seed % 3 {
                0 => "palisade_fence",
                1 => "corrugated_fence",
                _ => "precast_wall",
            },
        };

        // A) Industrial Compound Perimeter Fence with wide 6.2m rolled-open `yard_gate` wherever a road enters!
        let inset_poly: Vec<[f32; 2]> = zone_poly
            .iter()
            .map(|&p| {
                let (u, v) = to_uv(p);
                let du = if u < 0.5 * (u_min + u_max) { 0.45 } else { -0.45 };
                let dv = if v < 0.5 * (v_min + v_max) { 0.45 } else { -0.45 };
                to_world(u + du, v + dv)
            })
            .collect();

        for ei in 0..inset_poly.len() {
            let a = inset_poly[ei];
            let b = inset_poly[(ei + 1) % inset_poly.len()];
            let elen = (b[0] - a[0]).hypot(b[1] - a[1]);
            if elen < 3.0 {
                continue;
            }
            let dx = (b[0] - a[0]) / elen;
            let dz = (b[1] - a[1]) / elen;
            // Detect EVERY internal road crossing this outer perimeter edge -> install rolled-open 6.2m `yard_gate`!
            let mut gate_ts: Vec<f32> = Vec::new();
            for r in &ind_roads {
                if r.ground_type != "alley_lane" {
                    continue;
                }
                for w in r.pts.windows(2) {
                    let rx = w[1][0] - w[0][0];
                    let rz = w[1][1] - w[0][1];
                    let den = (b[0] - a[0]) * rz - (b[1] - a[1]) * rx;
                    if den.abs() > 1e-5 {
                        let qx = w[0][0] - a[0];
                        let qz = w[0][1] - a[1];
                        let t = (qx * rz - qz * rx) / den;
                        let u = (qx * (b[1] - a[1]) - qz * (b[0] - a[0])) / den;
                        if t >= 0.04 && t <= 0.96 && u >= -0.05 && u <= 1.05 {
                            if !gate_ts.iter().any(|&ot| (ot - t).abs() * elen < 7.5) {
                                gate_ts.push(t);
                            }
                        }
                    }
                }
            }
            gate_ts.sort_by(|x, y| x.partial_cmp(y).unwrap_or(std::cmp::Ordering::Equal));
            let gw = 6.2f32;
            let mut cur_d = 0.0f32;
            for t in gate_ts {
                let cd = (t * elen).clamp(gw * 0.5 + 0.5, elen - gw * 0.5 - 0.5);
                let gs = (cd - gw * 0.5).max(cur_d);
                let ge = (cd + gw * 0.5).min(elen);
                if gs > cur_d + 1.4 {
                    push_wall(
                        [a[0] + dx * cur_d, a[1] + dz * cur_d],
                        [a[0] + dx * gs, a[1] + dz * gs],
                        perim_wt,
                        false,
                        false,
                    );
                }
                push_wall(
                    [a[0] + dx * gs, a[1] + dz * gs],
                    [a[0] + dx * ge, a[1] + dz * ge],
                    "yard_gate",
                    true,
                    true,
                );
                cur_d = ge;
            }
            if elen > cur_d + 1.4 {
                push_wall(
                    [a[0] + dx * cur_d, a[1] + dz * cur_d],
                    b,
                    perim_wt,
                    false,
                    false,
                );
            }
        }

        // B) Neat low `knee_rail` around Staff Car Parks (STRICTLY leaving the 6.2m road entrance throat & pedestrian path open!)
        for cp in &carparks {
            let sides = [
                (to_world(cp.u0, cp.v0), to_world(cp.u1, cp.v0), !cp.entry_axis_is_u && cp.entry_from_neg_v),
                (to_world(cp.u0, cp.v1), to_world(cp.u1, cp.v1), !cp.entry_axis_is_u && !cp.entry_from_neg_v),
                (to_world(cp.u0, cp.v0), to_world(cp.u0, cp.v1), cp.entry_axis_is_u && cp.entry_from_neg_u),
                (to_world(cp.u1, cp.v0), to_world(cp.u1, cp.v1), cp.entry_axis_is_u && !cp.entry_from_neg_u),
            ];
            for (sa, sb, _has_entry) in sides {
                // `push_wall` automatically clips cleanly around `ind_roads` (both the 5.6m carpark access road AND 3.4m pedestrian walkway)!
                push_wall(sa, sb, "knee_rail", false, false);
            }
        }

        // C) Single yard divider fences between separate standalone storage yards (with wide 4.0m forklift/flank openings!)
        for i in 0..units.len() {
            let u = &units[i];
            let has_flush_right = units.iter().any(|o| {
                (o.u0 - u.u1).abs() < 0.25 && (o.v_near - u.v_near).abs() < 1.0
            });
            if !has_flush_right && (u.yard_u1 - u.u1).abs() >= 2.5 {
                let da = to_world(u.yard_u1, u.yard_v0);
                let db = to_world(u.yard_u1, u.yard_v1);
                let l = (db[0] - da[0]).hypot(db[1] - da[1]);
                if l >= 9.0 {
                    // Leave a wide 4.2m flank/forklift passage in the middle of yard dividers
                    let dx = (db[0] - da[0]) / l;
                    let dz = (db[1] - da[1]) / l;
                    push_wall(da, [da[0] + dx * (l * 0.5 - 2.1), da[1] + dz * (l * 0.5 - 2.1)], "mesh_fence", false, false);
                    push_wall([da[0] + dx * (l * 0.5 + 2.1), da[1] + dz * (l * 0.5 + 2.1)], db, "mesh_fence", false, false);
                }
            }
        }
    }

    // 7. Save selectable District boundary + parametric metadata!
    if cfg.save_district {
        let [r, g, b] = eff_type.color_rgb();
        let hex = format!("#{:02x}{:02x}{:02x}", r, g, b);
        let idx = scene.districts.len() + 1;
        let did = format!("d_az_{}_{}", cfg.seed, idx);
        let meta = cfg.to_district_meta(generated_bids, generated_stroke_uids, generated_wall_uids);
        scene.districts.push(District {
            id: did.clone(),
            code: format!("Z{}", idx),
            name: eff_type.label().to_string(),
            sub: format!("{} bldgs", result.buildings_added),
            color: hex,
            points: zone_poly
                .iter()
                .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                .collect(),
            zone_meta: Some(meta),
        });
        result.district_id = Some(did);
    }

    result
}

/// Dedicated Coherent Commercial / High-Street Planner:
/// - Flush High-Street shopfront parades (2–4 contiguous shops) separated by wide `3.6m` paved pedestrian alleys!
/// - Small `5.6m–5.8m` Carpark Access Roads (`alley_lane`) turning off the main street via T-junctions straight
///   into rear/side Customer Car Parks (aligned cleanly with the 6.0m center driving aisle!)
/// - Rear concrete delivery courts (`concrete_yard`) & service lanes behind shops + pocket Market Plazas (`common_plaza`)!
/// - Zero grass gardens (100% authentic commercial paving/yards/carparks) and strict `>= 3.0m` anti-corridor guarantee!
fn populate_commercial_estate(
    scene: &mut Scene,
    solved: &crate::wfc_solver::SolvedScene,
    zone_poly: &[[f32; 2]],
    area_m2: f32,
    raw_primary_ux: [f32; 2],
    cfg: &ZoneFillConfig,
) -> ZoneFillResult {
    use crate::model::{parse_key, District};
    use crate::wfc_solver::local_to_world_xf;

    const MIN_CORRIDOR_W: f32 = 3.0;
    const SHOP_ALLEY_W: f32 = 3.6;
    const CARPARK_RD_W: f32 = 5.6;
    const SERVICE_ALLEY_W: f32 = 4.6;

    let mut result = ZoneFillResult {
        area_m2,
        ..Default::default()
    };
    let seed = cfg.seed.wrapping_mul(2654435761) ^ (area_m2 as u32);

    let water_polys: Vec<&[[f32; 2]]> = solved
        .road_network
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| cz.pts.as_slice())
        .collect();

    let mut existing_obbs: Vec<Obb2D> = Vec::with_capacity(solved.buildings.len());
    for b in &solved.buildings {
        let wc = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz);
        let w = (b.bounds.x1 - b.bounds.x0).max(3.0);
        let d = (b.bounds.z1 - b.bounds.z0).max(3.0);
        let ang = b.xform.angle;
        existing_obbs.push(Obb2D::from_center_axes(
            wc[0],
            wc[1],
            w,
            d,
            [ang.cos(), -ang.sin()],
            [ang.sin(), ang.cos()],
        ));
    }

    let pt_hits_road_or_water = |x: f32, z: f32, road_pad: f32| -> bool {
        if water_polys.iter().any(|p| point_in_poly(x, z, p)) {
            return true;
        }
        for r in &solved.road_network.roads {
            let thr = r.half_w + r.sidewalk_w + road_pad;
            for i in 1..r.pts.len() {
                if pt_seg_dist(x, z, r.pts[i - 1][0], r.pts[i - 1][1], r.pts[i][0], r.pts[i][1]) < thr {
                    return true;
                }
            }
        }
        false
    };

    // 1. Orthonormal High-Street Frame (ux = along primary street, uz = inward!)
    let mut best_front: Option<([f32; 2], [f32; 2], f32)> = None;
    for i in 0..zone_poly.len() {
        let a = zone_poly[i];
        let b = zone_poly[(i + 1) % zone_poly.len()];
        let dx = b[0] - a[0];
        let dz = b[1] - a[1];
        let len = dx.hypot(dz);
        if len < 4.0 {
            continue;
        }
        let tx = dx / len;
        let tz = dz / len;
        let mx = 0.5 * (a[0] + b[0]);
        let mz = 0.5 * (a[1] + b[1]);
        let (mut nx, mut nz) = (-tz, tx);
        if !point_in_poly(mx + nx * 1.1, mz + nz * 1.1, zone_poly) {
            nx = -nx;
            nz = -nz;
        }
        let ox = mx - nx * 4.5;
        let oz = mz - nz * 4.5;
        let faces_rd = solved.road_network.roads.iter().any(|r| {
            !r.is_pavement_band
                && (1..r.pts.len()).any(|k| {
                    pt_seg_dist(ox, oz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1])
                        < r.half_w + r.sidewalk_w + 9.0
                })
        });
        let sc = len + if faces_rd { 48.0 } else { 0.0 };
        if best_front.map(|bf| sc > bf.2).unwrap_or(true) {
            best_front = Some(([tx, tz], [nx, nz], sc));
        }
    }
    let (ux, uz) = if let Some((u, v, _)) = best_front {
        (u, v)
    } else {
        let l = raw_primary_ux[0].hypot(raw_primary_ux[1]).max(1e-4);
        let u = [raw_primary_ux[0] / l, raw_primary_ux[1] / l];
        (u, [-u[1], u[0]])
    };

    let to_world = |u: f32, v: f32| -> [f32; 2] { [ux[0] * u + uz[0] * v, ux[1] * u + uz[1] * v] };
    let to_uv = |p: [f32; 2]| -> (f32, f32) { (p[0] * ux[0] + p[1] * ux[1], p[0] * uz[0] + p[1] * uz[1]) };

    let (mut u_min, mut u_max, mut v_min, mut v_max) =
        (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
    for &p in zone_poly {
        let (u, v) = to_uv(p);
        u_min = u_min.min(u);
        u_max = u_max.max(u);
        v_min = v_min.min(v);
        v_max = v_max.max(v);
    }
    let u_span = (u_max - u_min).max(1.0);
    let _v_span = (v_max - v_min).max(1.0);

    let scanline_intervals = |axis_is_v: bool, coord: f32| -> Vec<(f32, f32)> {
        let mut hits: Vec<f32> = Vec::new();
        let n = zone_poly.len();
        for i in 0..n {
            let (au, av) = to_uv(zone_poly[i]);
            let (bu, bv) = to_uv(zone_poly[(i + 1) % n]);
            let (p0, p1, q0, q1) = if axis_is_v { (av, bv, au, bu) } else { (au, bu, av, bv) };
            if (p0 <= coord && p1 > coord) || (p1 <= coord && p0 > coord) {
                let t = (coord - p0) / (p1 - p0);
                hits.push(q0 + (q1 - q0) * t);
            }
        }
        hits.sort_by(|a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
        let mut out = Vec::new();
        for pair in hits.chunks_exact(2) {
            if pair[1] > pair[0] + 0.5 {
                out.push((pair[0], pair[1]));
            }
        }
        out
    };
    let intersect_intervals = |a: &[(f32, f32)], b: &[(f32, f32)]| -> Vec<(f32, f32)> {
        let mut out = Vec::new();
        for &(a0, a1) in a {
            for &(b0, b1) in b {
                let s0 = a0.max(b0);
                let s1 = a1.min(b1);
                if s1 > s0 + 0.5 {
                    out.push((s0, s1));
                }
            }
        }
        out
    };
    let subtract_interval = |segs: Vec<(f32, f32)>, cut0: f32, cut1: f32| -> Vec<(f32, f32)> {
        let mut out = Vec::new();
        for (s0, s1) in segs {
            if cut1 <= s0 || cut0 >= s1 {
                out.push((s0, s1));
            } else {
                if cut0 > s0 + 0.5 {
                    out.push((s0, cut0));
                }
                if s1 > cut1 + 0.5 {
                    out.push((cut1, s1));
                }
            }
        }
        out
    };
    let clip_poly_halfplane = |poly: &[[f32; 2]], orig: [f32; 2], keep_n: [f32; 2]| -> Vec<[f32; 2]> {
        if poly.len() < 3 {
            return Vec::new();
        }
        let sdist = |p: [f32; 2]| -> f32 { (p[0] - orig[0]) * keep_n[0] + (p[1] - orig[1]) * keep_n[1] };
        let mut out: Vec<[f32; 2]> = Vec::with_capacity(poly.len() + 2);
        let n = poly.len();
        for i in 0..n {
            let a = poly[i];
            let b = poly[(i + 1) % n];
            let da = sdist(a);
            let db = sdist(b);
            let ina = da >= -1e-4;
            let inb = db >= -1e-4;
            if ina {
                out.push(a);
            }
            if ina != inb {
                let denom = da - db;
                if denom.abs() > 1e-6 {
                    let t = (da / denom).clamp(0.0, 1.0);
                    out.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
                }
            }
        }
        let mut clean: Vec<[f32; 2]> = Vec::with_capacity(out.len());
        for p in out {
            if clean.last().map(|l| (l[0] - p[0]).hypot(l[1] - p[1]) > 0.18).unwrap_or(true) {
                clean.push(p);
            }
        }
        if clean.len() > 2
            && (clean[0][0] - clean.last().unwrap()[0]).hypot(clean[0][1] - clean.last().unwrap()[1]) < 0.18
        {
            clean.pop();
        }
        clean
    };
    let clip_zone_to_uv_box = |u0: f32, u1: f32, v0: f32, v1: f32| -> Vec<[f32; 2]> {
        let mut p = zone_poly.to_vec();
        p = clip_poly_halfplane(&p, to_world(u0, 0.0), ux);
        p = clip_poly_halfplane(&p, to_world(u1, 0.0), [-ux[0], -ux[1]]);
        p = clip_poly_halfplane(&p, to_world(0.0, v0), uz);
        p = clip_poly_halfplane(&p, to_world(0.0, v1), [-uz[0], -uz[1]]);
        p
    };
    let poly_area_2d = |poly: &[[f32; 2]]| -> f32 {
        if poly.len() < 3 {
            return 0.0;
        }
        let mut a2 = 0.0f32;
        for i in 0..poly.len() {
            let p = poly[i];
            let q = poly[(i + 1) % poly.len()];
            a2 += p[0] * q[1] - q[0] * p[1];
        }
        a2.abs() * 0.5
    };

    let min_s = cfg.min_scale.clamp(0.75, 2.0);
    let max_s = cfg.max_scale.clamp(min_s, 2.25);
    // Crisp High-Street shopfront width (9m..12m = 3..4 cells) so 2–3 shop parades fit cleanly between 3.6m pedestrian alleys!
    let shop_wc = ((3.4 * ((min_s + max_s) * 0.5)).round() as i32).clamp(3, 4);
    let shop_dc = 3i32; // 9m deep retail footprint
    let bd = shop_dc as f32 * CELL_SIZE; // 9.0m
    let max_shops = if cfg.target_count > 0 { cfg.target_count } else { 24 };

    struct CommPath {
        pts: Vec<[f32; 2]>,
        width: f32,
        ground_type: &'static str,
    }
    struct CommShop {
        u1: f32,
        v0: f32,
        v1: f32,
        yard_u0: f32,
        yard_u1: f32,
        yard_v0: f32,
        yard_v1: f32,
        w_cells: i32,
        d_cells: i32,
        obb: Obb2D,
        angle: f32,
        btype: &'static str,
        floors: u32,
        flush_right: bool,
    }
    let mut comm_paths: Vec<CommPath> = Vec::new();
    let mut shops: Vec<CommShop> = Vec::new();
    let mut cp_boxes: Vec<(f32, f32, f32, f32)> = Vec::new(); // (u0, u1, v0, v1)
    let mut plaza_boxes: Vec<(f32, f32, f32, f32)> = Vec::new();

    let shop_fits_flush = |obb: &Obb2D, placed: &[CommShop], paths: &[CommPath], allow_flush_edge: bool| -> bool {
        let c = obb.corners();
        // The service lanes belong to this same paint operation. They aren't
        // in the solved network yet. Reserve their kerbs before accepting a
        // shop, or the sidewalk solver can push it into the opposite row.
        let corners = c.map(glam::Vec2::from_array);
        for path in paths.iter().filter(|p| p.ground_type == "alley_lane") {
            use crate::footprint::Line;
            let clearance = path.width * 0.5 + crate::road_solver::ALLEY_SIDEWALK
                + crate::wfc_solver::SIDEWALK_CLEARANCE + 0.08; // strokes saved to 0.1 m
            if path.pts.windows(2).any(|w| {
                let lane = Line::new(w[0].into(), w[1].into());
                obb.contains_padded(lane.a.x, lane.a.y, 0.0)
                    || (0..4).any(|i| lane.gap(Line::new(corners[i], corners[(i + 1) % 4])) < clearance)
            }) {
                return false;
            }
        }
        if !point_in_poly(obb.cx, obb.cz, zone_poly) {
            return false;
        }
        let r_pad = if allow_flush_edge { -0.05 } else { 0.45 };
        for p in [
            [obb.cx, obb.cz],
            c[0],
            c[1],
            c[2],
            c[3],
            [0.5 * (c[0][0] + c[1][0]), 0.5 * (c[0][1] + c[1][1])],
            [0.5 * (c[1][0] + c[2][0]), 0.5 * (c[1][1] + c[2][1])],
            [0.5 * (c[2][0] + c[3][0]), 0.5 * (c[2][1] + c[3][1])],
            [0.5 * (c[3][0] + c[0][0]), 0.5 * (c[3][1] + c[0][1])],
        ] {
            if pt_hits_road_or_water(p[0], p[1], r_pad) {
                return false;
            }
            if !allow_flush_edge && !point_in_poly(p[0], p[1], zone_poly) {
                return false;
            }
        }
        if allow_flush_edge {
            // Keep at least 2 corners (the rear wall) & center strictly inside `zone_poly` so shops never wander outside the plot!
            let in_cnt = c.iter().filter(|p| point_in_poly(p[0], p[1], zone_poly)).count();
            if in_cnt < 2 {
                return false;
            }
        }
        if existing_obbs.iter().any(|eb| eb.overlaps(obb, 1.5)) {
            return false;
        }
        if placed.iter().any(|s| s.obb.overlaps(obb, -0.05)) {
            return false;
        }
        true
    };

    let v_start = v_min + 0.15;
    let v_end = v_max - 0.15;
    let avail_v = (v_end - v_start).max(1.0);
    // M22: High-Street shopfronts default to 0.0m FLUSH with the street sidewalk (custom setback overrides if set!)
    let is_flush_high_st = cfg.setback_m.map(|s| s <= 0.65).unwrap_or(true);
    let shop_sb = cfg.setback_m.map(|s| s.clamp(0.0, 6.0)).unwrap_or(0.0);

    // 2. Plan Commercial Circulation:
    //    - High-Street Shopfront Row along Front Street (flush parades of 2–3 shops broken by 3.6m paved Shopping Alleys!)
    //    - Small `5.6m` Carpark Access Road (`alley_lane`) turning off the Front Street straight into the Rear Customer Car Park!
    //    - Rear Service / Delivery Alley + Concrete Delivery Yards behind shops!
    //    - On deep blocks (>= 46m): Second Shopfront Row on the Far Street + Central Customer Car Park & Market Plaza!
    let want_two_rows = avail_v >= 2.0 * (shop_sb + bd + 5.0) + 18.0 && max_shops >= 4;
    let cp_access_u = u_min + u_span * 0.24; // Small road turns off the High Street on the left-third into the rear car park!
    let border_spans = find_bordering_curved_road_spans(zone_poly, solved);

    // Cross pedestrian Shopping Alleys (3.6m wide `pavement`) cutting straight between shop parades to the car park & plaza!
    let mut ped_alley_us: Vec<f32> = Vec::new();
    if u_span >= 44.0 {
        ped_alley_us.push(u_min + u_span * 0.56);
    }
    if u_span >= 78.0 {
        ped_alley_us.push(u_min + u_span * 0.82);
    }

    if want_two_rows {
        // DEEP HIGH-STREET BLOCK:
        //   North High-Street Shopfront Parade (faces -uz) -> Rear Delivery Yards (5.8m)
        //   === Rear Delivery / Service Alley (4.6m alley_lane) ===
        //   Central Customer Car Park (left/center, fed by 5.6m Carpark Access Road!) + Market Plaza (right!)
        //   South Shopfront Parade (faces +uz far road) -> Rear Delivery Yards!
        let r1_v0 = v_start + shop_sb;
        let r1_v1 = r1_v0 + bd;
        let r1_yd1 = r1_v1 + 5.8;
        let srv_v = r1_yd1 + SERVICE_ALLEY_W * 0.5;
        let mid_v0 = r1_yd1 + SERVICE_ALLEY_W + 0.5;

        let r2_v1 = v_end - shop_sb;
        let r2_v0 = r2_v1 - bd;
        let r2_yd0 = r2_v0 - 5.4;
        let mid_v1 = r2_yd0 - 0.6;

        // Horizontal Rear Service Alley behind North shops
        if let Some(&(lu, ru)) = scanline_intervals(true, srv_v).iter().max_by(|a, b| (a.1 - a.0).partial_cmp(&(b.1 - b.0)).unwrap_or(std::cmp::Ordering::Equal)) {
            let sp0 = snap_endpoint_to_road_cl(to_world(lu + 1.5, srv_v), [-ux[0], -ux[1]], solved, 14.0)
                .unwrap_or_else(|| to_world(lu + 2.0, srv_v));
            let sp1 = snap_endpoint_to_road_cl(to_world(ru - 1.5, srv_v), ux, solved, 14.0)
                .unwrap_or_else(|| to_world(ru - 2.0, srv_v));
            comm_paths.push(CommPath {
                pts: vec![sp0, sp1],
                width: SERVICE_ALLEY_W,
                ground_type: "alley_lane",
            });
        }

        // Central Customer Car Park + Market Plaza between North & South High-Street rows (when depth permits >= 13.0m)
        let mut entry_rd_u_opt: Option<f32> = None;
        if mid_v1 - mid_v0 >= 13.0 {
            let miv = intersect_intervals(&scanline_intervals(true, mid_v0 + 1.0), &scanline_intervals(true, mid_v1 - 1.0));
            if let Some(&(lu, ru)) = miv.iter().max_by(|a, b| (a.1 - a.0).partial_cmp(&(b.1 - b.0)).unwrap_or(std::cmp::Ordering::Equal)) {
                let mspan = ru - lu - 3.0;
                if mspan >= 15.0 {
                    let cp_w = (mspan * 0.58).clamp(16.0, 38.0).min(mspan);
                    let cp_u0 = lu + 1.5;
                    let cp_u1 = (cp_u0 + cp_w).min(ru - 1.5);
                    cp_boxes.push((cp_u0, cp_u1, mid_v0, mid_v1));

                    // Small 5.6m Carpark Access Road turning straight off the North Main Street through a clean gap right into the Car Park!
                    let entry_u = (0.5 * (cp_u0 + cp_u1)).clamp(cp_u0 + 5.5, cp_u1 - 5.5);
                    let rd_start = snap_endpoint_to_road_cl(to_world(entry_u, v_start), [-uz[0], -uz[1]], solved, 18.0)
                        .unwrap_or_else(|| to_world(entry_u, v_min - 1.0));
                    comm_paths.push(CommPath {
                        pts: vec![rd_start, to_world(entry_u, srv_v), to_world(entry_u, mid_v0 + 2.8)],
                        width: CARPARK_RD_W,
                        ground_type: "alley_lane",
                    });
                    entry_rd_u_opt = Some(entry_u);

                    // Market Plaza beside the Customer Car Park on the right half!
                    let pz_u0 = cp_u1 + SHOP_ALLEY_W + 0.8;
                    let pz_u1 = ru - 1.5;
                    if pz_u1 - pz_u0 >= 12.0 {
                        plaza_boxes.push((pz_u0, pz_u1, mid_v0 + 0.5, mid_v1 - 0.5));
                    }
                }
            }
        }

        // Wide 3.6m Shopping Alleys between shops linking North Street <-> Car Park / Market Plaza <-> South Street!
        for &pu in &ped_alley_us {
            if entry_rd_u_opt.map(|eu| (pu - eu).abs() < 8.5).unwrap_or(false) {
                continue;
            }
            if let Some(&(pv0, pv1)) = scanline_intervals(false, pu).iter().max_by(|a, b| (a.1 - a.0).partial_cmp(&(b.1 - b.0)).unwrap_or(std::cmp::Ordering::Equal)) {
                comm_paths.push(CommPath {
                    pts: vec![to_world(pu, pv0 - 0.8), to_world(pu, pv1 + 0.8)],
                    width: SHOP_ALLEY_W,
                    ground_type: "pavement",
                });
            }
        }

        // Place North & South Flush High-Street Shopfront Parades (arc-length curved road marching FIRST!)
        for &(sv0, sv1, yd0, yd1, faces_neg_v) in &[
            (r1_v0, r1_v1, r1_v0, r1_yd1, true),
            (r2_v0, r2_v1, r2_yd0, r2_v1, false),
        ] {
            let row_in_dir = if faces_neg_v { uz } else { [-uz[0], -uz[1]] };
            let matching_spans: Vec<&RoadFrontageSpan> = border_spans
                .iter()
                .filter(|sp| sp.avg_in_n[0] * row_in_dir[0] + sp.avg_in_n[1] * row_in_dir[1] > 0.30)
                .collect();
            let shops_before = shops.len();
            let target_sb = shop_sb.max(0.06);
            if !matching_spans.is_empty() {
                for (spi, span) in matching_spans.iter().enumerate() {
                    let mut s = span.s0 + 0.8;
                    let mut parade_n = 0usize;
                    while s + 9.0 <= span.s1 - 0.2 && shops.len() < max_shops {
                        if parade_n >= 3 {
                            let r = &solved.road_network.roads[span.road_idx];
                            let sw_edge = r.half_w + r.sidewalk_w;
                            let (ap, at) = crate::road_solver::point_at_dist(&r.pts, &r.dists, (s + SHOP_ALLEY_W * 0.5).clamp(0.0, r.total_len));
                            let ain = [-at[1] * span.side, at[0] * span.side];
                            comm_paths.push(CommPath {
                                pts: vec![
                                    [ap[0] + ain[0] * (sw_edge - 0.5), ap[1] + ain[1] * (sw_edge - 0.5)],
                                    [ap[0] + ain[0] * (sw_edge + target_sb + bd + 6.8), ap[1] + ain[1] * (sw_edge + target_sb + bd + 6.8)],
                                ],
                                width: SHOP_ALLEY_W,
                                ground_type: "pavement",
                            });
                            s += SHOP_ALLEY_W + 0.25;
                            parade_n = 0;
                            continue;
                        }
                        let mut fitted = None;
                        let prev_ref = if parade_n > 0 && is_flush_high_st { shops.last().map(|sh| &sh.obb) } else { None };
                        for &twc in &[shop_wc, 3i32] {
                            let bw = twc as f32 * CELL_SIZE;
                            if s + bw > span.s1 + 0.1 {
                                continue;
                            }
                            let (sobb, sang, wedged, eff_s) = snap_building_to_curved_road(
                                span.road_idx,
                                span.side,
                                s + bw * 0.5,
                                bw,
                                bd,
                                target_sb,
                                prev_ref,
                                solved,
                            );
                            let (su, sv) = to_uv([sobb.cx, sobb.cz]);
                            let hits_access = faces_neg_v
                                && entry_rd_u_opt.map(|eu| (su - eu).abs() < CARPARK_RD_W * 0.5 + bw * 0.5 + 1.2).unwrap_or(false);
                            let hits_ped = ped_alley_us.iter().any(|&pu| {
                                entry_rd_u_opt.map(|eu| (pu - eu).abs() >= 8.5).unwrap_or(true)
                                    && (su - pu).abs() < SHOP_ALLEY_W * 0.5 + bw * 0.5 + 0.3
                            });
                            let hits_mid_box = cp_boxes.iter().chain(plaza_boxes.iter()).any(|&(bu0, bu1, bv0, bv1)| {
                                su + bw * 0.5 > bu0 - 0.8 && su - bw * 0.5 < bu1 + 0.8 && sv + bd * 0.5 > bv0 - 0.8 && sv - bd * 0.5 < bv1 + 0.8
                            });
                            if !hits_access && !hits_ped && !hits_mid_box && shop_fits_flush(&sobb, &shops, &comm_paths, is_flush_high_st) {
                                fitted = Some((twc, bw, sobb, sang, sv - bd * 0.5, sv + bd * 0.5, wedged, eff_s));
                                break;
                            }
                        }
                        if let Some((twc, bw, obb, use_ang, fsv0, fsv1, wedged, eff_s)) = fitted {
                            let h = hash_u32(seed ^ (spi as u32 * 211) ^ (shops.len() as u32 * 53));
                            let (btype, floors) = pick_building_for_plot(PlotType::Commercial, bw, bd, false, h);
                            if parade_n > 0 && wedged {
                                if let Some(prev) = shops.last_mut() {
                                    prev.flush_right = true;
                                }
                            }
                            let eff_u0 = obb.cx * ux[0] + obb.cz * ux[1] - bw * 0.5;
                            let eff_u1 = eff_u0 + bw;
                            shops.push(CommShop {
                                u1: eff_u1,
                                v0: fsv0,
                                v1: fsv1,
                                yard_u0: eff_u0,
                                yard_u1: eff_u1,
                                yard_v0: yd0.min(fsv0),
                                yard_v1: yd1.max(fsv1),
                                w_cells: twc,
                                d_cells: shop_dc,
                                obb,
                                angle: use_ang,
                                btype,
                                floors,
                                flush_right: false,
                            });
                            s = (eff_s + bw * 0.5).max(s + bw * 0.85) + if is_flush_high_st { 0.0 } else { 0.2 };
                            parade_n += 1;
                        } else {
                            s += 3.0;
                            parade_n = 0;
                        }
                    }
                }
            }
            if shops.len() > shops_before {
                continue;
            }

            // Fallback scanline packing if this row edge does not border a vehicular road
            let inner_v = if faces_neg_v { sv1 - 0.4 } else { sv0 + 0.4 };
            let mid_row_v = 0.5 * (sv0 + sv1);
            let mut segs = intersect_intervals(&scanline_intervals(true, inner_v), &scanline_intervals(true, mid_row_v));
            segs = segs
                .into_iter()
                .filter_map(|(a, b)| if b - a >= 9.5 { Some((a + 1.0, b - 1.0)) } else { None })
                .collect();
            // Cut out Carpark Access Road on North row (and any pedestrian Shopping Alleys on both rows!)
            if faces_neg_v {
                if let Some(entry_rd_u) = entry_rd_u_opt {
                    segs = subtract_interval(segs, entry_rd_u - CARPARK_RD_W * 0.5 - 1.4, entry_rd_u + CARPARK_RD_W * 0.5 + 1.4);
                }
            }
            for &pu in &ped_alley_us {
                if entry_rd_u_opt.map(|eu| (pu - eu).abs() >= 8.5).unwrap_or(true) {
                    segs = subtract_interval(segs, pu - SHOP_ALLEY_W * 0.5 - 0.3, pu + SHOP_ALLEY_W * 0.5 + 0.3);
                }
            }

            let front_dir = if faces_neg_v { [-uz[0], -uz[1]] } else { uz };
            let s_angle = front_dir[0].atan2(front_dir[1]);
            let s_ux = [s_angle.cos(), -s_angle.sin()];
            let s_uz = [s_angle.sin(), s_angle.cos()];
            let vc = 0.5 * (sv0 + sv1);

            for (si, (s0, s1)) in segs.into_iter().enumerate() {
                let mut cur = s0;
                let mut parade_n = 0usize;
                while cur + 9.0 <= s1 + 0.1 && shops.len() < max_shops {
                    if parade_n >= 3 {
                        // Break long High-Street terrace with a wide 3.6m pedestrian Shopping Alley!
                        let au = cur + SHOP_ALLEY_W * 0.5;
                        comm_paths.push(CommPath {
                            pts: vec![to_world(au, yd0.min(sv0) - 0.8), to_world(au, yd1.max(sv1) + 0.8)],
                            width: SHOP_ALLEY_W,
                            ground_type: "pavement",
                        });
                        cur += SHOP_ALLEY_W + 0.2;
                        parade_n = 0;
                        continue;
                    }
                    // M22: Try primary shop width (`shop_wc`) snapped FLUSH to the curved/tilted road sidewalk with elastic party-wall pivot!
                    let mut fitted = None;
                    let prev_ref = if parade_n > 0 { shops.last().map(|s| &s.obb) } else { None };
                    for &twc in &[shop_wc, 3i32] {
                        let bw = twc as f32 * CELL_SIZE;
                        if cur + bw > s1 + 0.25 {
                            continue;
                        }
                        let u_mid = cur + bw * 0.5;
                        // Track the actual local curved/tilted street edge of `zone_poly` at `u_mid`!
                        let (loc_sv0, loc_sv1, loc_vc) = if let Some(&(pv0, pv1)) = scanline_intervals(false, u_mid)
                            .iter()
                            .max_by(|a, b| (a.1 - a.0).partial_cmp(&(b.1 - b.0)).unwrap_or(std::cmp::Ordering::Equal))
                        {
                            if faces_neg_v {
                                let hi = (mid_v0 - bd - 1.2).max(sv0);
                                let v0 = (pv0 + 0.15 + shop_sb).clamp(sv0, hi);
                                (v0, v0 + bd, v0 + bd * 0.5)
                            } else {
                                let lo = (mid_v1 + bd + 1.2).min(sv1);
                                let v1 = (pv1 - 0.15 - shop_sb).clamp(lo, sv1);
                                (v1 - bd, v1, v1 - bd * 0.5)
                            }
                        } else {
                            (sv0, sv1, vc)
                        };
                        if is_flush_high_st {
                            let [wx, wz] = to_world(u_mid, loc_vc);
                            let (sobb, sang, wedged) =
                                snap_flush_building_to_sidewalk(wx, wz, bw, bd, s_angle, prev_ref, solved);
                            if shop_fits_flush(&sobb, &shops, &comm_paths, true) {
                                fitted = Some((twc, bw, sobb, sang, loc_sv0, loc_sv1, wedged));
                                break;
                            }
                        }
                        // Fallback: nominal chord alignment with inward nudge along angled block boundaries
                        let sgn = if faces_neg_v { 1.0f32 } else { -1.0f32 };
                        for &v_nudge in &[0.0f32, 1.4 * sgn, 2.8 * sgn] {
                            let [wx, wz] = to_world(u_mid, loc_vc + v_nudge);
                            let obb = Obb2D::from_center_axes(wx, wz, bw, bd, s_ux, s_uz);
                            if shop_fits_flush(&obb, &shops, &comm_paths, is_flush_high_st) {
                                fitted = Some((twc, bw, obb, s_angle, loc_sv0 + v_nudge, loc_sv1 + v_nudge, true));
                                break;
                            }
                        }
                        if fitted.is_some() {
                            break;
                        }
                    }
                    if let Some((twc, bw, obb, use_ang, fsv0, fsv1, wedged)) = fitted {
                        let h = hash_u32(seed ^ (si as u32 * 211) ^ (shops.len() as u32 * 53));
                        let (btype, floors) = pick_building_for_plot(PlotType::Commercial, bw, bd, false, h);
                        if parade_n > 0 && wedged {
                            if let Some(prev) = shops.last_mut() {
                                prev.flush_right = true;
                            }
                        }
                        let eff_u0 = obb.cx * ux[0] + obb.cz * ux[1] - bw * 0.5;
                        let eff_u1 = eff_u0 + bw;
                        shops.push(CommShop {
                            u1: eff_u1,
                            v0: fsv0,
                            v1: fsv1,
                            yard_u0: eff_u0,
                            yard_u1: eff_u1,
                            yard_v0: yd0.min(fsv0),
                            yard_v1: yd1.max(fsv1),
                            w_cells: twc,
                            d_cells: shop_dc,
                            obb,
                            angle: use_ang,
                            btype,
                            floors,
                            flush_right: false,
                        });
                        cur = eff_u1.max(cur + bw * 0.85);
                        parade_n += 1;
                    } else {
                        cur += 3.0;
                        parade_n = 0;
                    }
                }
            }
        }
    } else {
        // COMPACT / SINGLE-ROW HIGH-STREET BLOCK (handles 1-shop to 6-shop blocks cleanly, e.g. Comm-1 & Comm-3+1!):
        //   Front High-Street Shopfront Row (with 3.6m pedestrian alley between parades)
        //   Side/Rear Customer Car Park fed straight by a 5.6m Carpark Access Road from the Front Street
        //   Rear Concrete Delivery Yard behind the shops!
        let r1_v0 = v_start + shop_sb;
        let r1_v1 = r1_v0 + bd;
        let front_dir = [-uz[0], -uz[1]];
        let s_angle = front_dir[0].atan2(front_dir[1]);
        let s_ux = [s_angle.cos(), -s_angle.sin()];
        let s_uz = [s_angle.sin(), s_angle.cos()];

        // Carve Customer Car Park on the left flank (or rear if shallow & wide) so even 1-shop commercial plots have a full carpark + access road!
        let mut shop_u0 = u_min + 1.2;
        let shop_u1 = u_max - 1.2;
        if u_span >= 32.0 && avail_v >= 16.0 {
            let cp_w = (u_span * 0.34).clamp(15.0, 24.0);
            let cp_u0 = u_min + 1.2;
            let cp_u1 = cp_u0 + cp_w;
            let cp_v0 = v_start + 0.8;
            let cp_v1 = (v_end - 1.0).min(cp_v0 + 24.0);
            cp_boxes.push((cp_u0, cp_u1, cp_v0, cp_v1));

            let entry_u = 0.5 * (cp_u0 + cp_u1);
            let rd_start = snap_endpoint_to_road_cl(to_world(entry_u, cp_v0), [-uz[0], -uz[1]], solved, 18.0)
                .unwrap_or_else(|| to_world(entry_u, v_min - 1.0));
            comm_paths.push(CommPath {
                pts: vec![rd_start, to_world(entry_u, cp_v0), to_world(entry_u, cp_v0 + 2.8)],
                width: CARPARK_RD_W,
                ground_type: "alley_lane",
            });
            // Wide 3.6m pedestrian walkway between the Customer Car Park and the Shops!
            let walk_u = cp_u1 + SHOP_ALLEY_W * 0.5 + 0.2;
            comm_paths.push(CommPath {
                pts: vec![to_world(walk_u, v_start - 0.8), to_world(walk_u, v_end + 0.8)],
                width: SHOP_ALLEY_W,
                ground_type: "pavement",
            });
            shop_u0 = cp_u1 + SHOP_ALLEY_W + 0.6;
        } else if avail_v >= shop_sb + bd + 17.0 {
            // Rear Customer Car Park behind front shops with 5.6m access road turning off street!
            let cp_v0 = r1_v1 + 5.5;
            let cp_v1 = v_end - 1.0;
            cp_boxes.push((u_min + 1.5, u_max - 1.5, cp_v0, cp_v1));
            let rd_start = snap_endpoint_to_road_cl(to_world(cp_access_u, v_start), [-uz[0], -uz[1]], solved, 18.0)
                .unwrap_or_else(|| to_world(cp_access_u, v_min - 1.0));
            comm_paths.push(CommPath {
                pts: vec![rd_start, to_world(cp_access_u, cp_v0 + 2.6)],
                width: CARPARK_RD_W,
                ground_type: "alley_lane",
            });
            shop_u0 = cp_access_u + CARPARK_RD_W * 0.5 + 1.2;
        }

        let bw = shop_wc as f32 * CELL_SIZE;
        let vc = 0.5 * (r1_v0 + r1_v1);
        let yd1 = if let Some(cp) = cp_boxes.first() {
            if cp.2 > r1_v1 + 1.0 { cp.2 - 0.6 } else { v_end - 0.8 }
        } else {
            v_end - 0.8
        };

        // M23: True Arc-Length Curved-Road Frontage Marching on compact / single-row High Streets too!
        // Ensures curved streets (e.g. Kestrel II K4A/K4B/K8/K9B & user-painted curved commercial zones) hug the road curve!
        if !border_spans.is_empty() {
            let target_sb = shop_sb.max(0.06);
            for (spi, span) in border_spans.iter().enumerate() {
                if shops.len() >= max_shops {
                    break;
                }
                let mut s = span.s0 + 0.8;
                let mut parade_n = 0usize;
                while s + 9.0 <= span.s1 - 0.2 && shops.len() < max_shops {
                    if parade_n >= 2 {
                        let r = &solved.road_network.roads[span.road_idx];
                        let sw_edge = r.half_w + r.sidewalk_w;
                        let (ap, at) = crate::road_solver::point_at_dist(&r.pts, &r.dists, (s + SHOP_ALLEY_W * 0.5).clamp(0.0, r.total_len));
                        let ain = [-at[1] * span.side, at[0] * span.side];
                        comm_paths.push(CommPath {
                            pts: vec![
                                [ap[0] + ain[0] * (sw_edge - 0.5), ap[1] + ain[1] * (sw_edge - 0.5)],
                                [ap[0] + ain[0] * (sw_edge + target_sb + bd + 6.5), ap[1] + ain[1] * (sw_edge + target_sb + bd + 6.5)],
                            ],
                            width: SHOP_ALLEY_W,
                            ground_type: "pavement",
                        });
                        s += SHOP_ALLEY_W + 0.25;
                        parade_n = 0;
                        continue;
                    }
                    let mut fitted = None;
                    let prev_ref = if parade_n > 0 && is_flush_high_st { shops.last().map(|sh| &sh.obb) } else { None };
                    for &twc in &[shop_wc, 3i32] {
                        let tbw = twc as f32 * CELL_SIZE;
                        if s + tbw > span.s1 + 0.1 {
                            continue;
                        }
                        let (sobb, sang, wedged, eff_s) = snap_building_to_curved_road(
                            span.road_idx,
                            span.side,
                            s + tbw * 0.5,
                            tbw,
                            bd,
                            target_sb,
                            prev_ref,
                            solved,
                        );
                        let (su, sv) = to_uv([sobb.cx, sobb.cz]);
                        let hits_cp = cp_boxes.iter().any(|&(bu0, bu1, bv0, bv1)| {
                            su + tbw * 0.5 > bu0 - 0.8 && su - tbw * 0.5 < bu1 + 0.8 && sv + bd * 0.5 > bv0 - 0.8 && sv - bd * 0.5 < bv1 + 0.8
                        });
                        let hits_path = comm_paths.iter().any(|cp| {
                            cp.pts.windows(2).any(|w| {
                                pt_seg_dist(sobb.cx, sobb.cz, w[0][0], w[0][1], w[1][0], w[1][1]) < cp.width * 0.5 + tbw * 0.42
                            })
                        });
                        if !hits_cp && !hits_path && shop_fits_flush(&sobb, &shops, &comm_paths, is_flush_high_st) {
                            fitted = Some((twc, tbw, sobb, sang, sv - bd * 0.5, sv + bd * 0.5, wedged, eff_s));
                            break;
                        }
                    }
                    if let Some((twc, tbw, obb, use_ang, fsv0, fsv1, wedged, eff_s)) = fitted {
                        let h = hash_u32(seed ^ (spi as u32 * 179) ^ (shops.len() as u32 * 137));
                        let (btype, floors) = pick_building_for_plot(PlotType::Commercial, tbw, bd, false, h);
                        if parade_n > 0 && wedged {
                            if let Some(prev) = shops.last_mut() {
                                prev.flush_right = true;
                            }
                        }
                        let eff_u0 = obb.cx * ux[0] + obb.cz * ux[1] - tbw * 0.5;
                        let eff_u1 = eff_u0 + tbw;
                        shops.push(CommShop {
                            u1: eff_u1,
                            v0: fsv0,
                            v1: fsv1,
                            yard_u0: eff_u0,
                            yard_u1: eff_u1,
                            yard_v0: fsv0.min(r1_v0),
                            yard_v1: yd1.max(fsv1 + 4.5).min(v_end - 0.5),
                            w_cells: twc,
                            d_cells: shop_dc,
                            obb,
                            angle: use_ang,
                            btype,
                            floors,
                            flush_right: false,
                        });
                        s = (eff_s + tbw * 0.5).max(s + tbw * 0.85) + if is_flush_high_st { 0.0 } else { 0.2 };
                        parade_n += 1;
                    } else {
                        s += 3.0;
                        parade_n = 0;
                    }
                }
            }
        }

        let used_curved_comm = !shops.is_empty();
        let mut cur = shop_u0;
        let mut parade_n = 0usize;
        while !used_curved_comm && cur + bw <= shop_u1 + 0.1 && shops.len() < max_shops {
            if parade_n >= 2 {
                // Wide 3.6m pedestrian alley between shop pairs!
                let au = cur + SHOP_ALLEY_W * 0.5;
                comm_paths.push(CommPath {
                    pts: vec![to_world(au, v_start - 0.8), to_world(au, yd1 + 0.8)],
                    width: SHOP_ALLEY_W,
                    ground_type: "pavement",
                });
                cur += SHOP_ALLEY_W + 0.2;
                parade_n = 0;
                continue;
            }
            let [wx, wz] = to_world(cur + bw * 0.5, vc);
            let prev_ref = if parade_n > 0 { shops.last().map(|s| &s.obb) } else { None };
            let (cand_obb, cand_ang, wedged) = if is_flush_high_st {
                snap_flush_building_to_sidewalk(wx, wz, bw, bd, s_angle, prev_ref, solved)
            } else {
                (Obb2D::from_center_axes(wx, wz, bw, bd, s_ux, s_uz), s_angle, true)
            };
            let (use_obb, use_ang, use_wedged) = if shop_fits_flush(&cand_obb, &shops, &comm_paths, is_flush_high_st) {
                (Some(cand_obb), cand_ang, wedged)
            } else {
                let nom_obb = Obb2D::from_center_axes(wx, wz, bw, bd, s_ux, s_uz);
                if shop_fits_flush(&nom_obb, &shops, &comm_paths, is_flush_high_st) {
                    (Some(nom_obb), s_angle, true)
                } else {
                    (None, s_angle, false)
                }
            };
            if let Some(obb) = use_obb {
                let h = hash_u32(seed ^ (shops.len() as u32 * 137));
                let (btype, floors) = pick_building_for_plot(PlotType::Commercial, bw, bd, false, h);
                if parade_n > 0 && use_wedged {
                    if let Some(prev) = shops.last_mut() {
                        prev.flush_right = true;
                    }
                }
                let eff_u0 = obb.cx * ux[0] + obb.cz * ux[1] - bw * 0.5;
                let eff_u1 = eff_u0 + bw;
                shops.push(CommShop {
                    u1: eff_u1,
                    v0: r1_v0,
                    v1: r1_v1,
                    yard_u0: eff_u0,
                    yard_u1: eff_u1,
                    yard_v0: r1_v0,
                    yard_v1: yd1,
                    w_cells: shop_wc,
                    d_cells: shop_dc,
                    obb,
                    angle: use_ang,
                    btype,
                    floors,
                    flush_right: false,
                });
                cur = eff_u1.max(cur + bw * 0.85);
                parade_n += 1;
            } else {
                cur += 3.0;
                parade_n = 0;
            }
        }
        // Expand single shop's concrete delivery yard to fill the non-carpark portion of the zone!
        if shops.len() == 1 {
            shops[0].yard_u0 = shop_u0;
            shops[0].yard_u1 = shop_u1;
        }
    }

    // 3. Write all Commercial Shops into scene.cells + scene.transforms!
    let mut max_gx = 180i32;
    for k in scene.cells.keys() {
        if let Some((gx, _)) = parse_key(k) {
            max_gx = max_gx.max(gx);
        }
    }
    let mut stage_gx = max_gx + 6;
    let stage_gz = -40i32;

    let mut generated_bids: Vec<String> = Vec::with_capacity(shops.len());
    let mut generated_stroke_uids: Vec<String> = Vec::new();
    let mut generated_wall_uids: Vec<String> = Vec::new();
    let placed_obbs: Vec<Obb2D> = shops.iter().map(|s| s.obb).collect();

    for (si, sh) in shops.iter().enumerate() {
        let bid = format!("az_{}_{}", cfg.seed, scene.transforms.len() + si + 1);
        let gx0 = stage_gx;
        let gz0 = stage_gz;
        stage_gx += sh.w_cells + 3;
        for dz in 0..sh.d_cells {
            for dx in 0..sh.w_cells {
                scene.cells.insert(
                    key_of(gx0 + dx, gz0 + dz),
                    CellData {
                        building_id: bid.clone(),
                        btype: sh.btype.to_string(),
                        floors: Some(sh.floors),
                        room_override: None,
                        floor_override: None,
                        cladding: None,
                        paint: None,
                        trim: None,
                        roof: None,
                        sign_text: None,
                        sign_tone: None,
                        door_overrides: None,
                    },
                );
                result.cells_added += 1;
            }
        }
        let lcx = (gx0 as f32 + sh.w_cells as f32 * 0.5) * CELL_SIZE;
        let lcz = (gz0 as f32 + sh.d_cells as f32 * 0.5) * CELL_SIZE;
        scene.transforms.insert(
            bid.clone(),
            BuildingTransform {
                ox: ((sh.obb.cx - lcx) * 100.0).round() / 100.0,
                oy: 0.0,
                oz: ((sh.obb.cz - lcz) * 100.0).round() / 100.0,
                angle: (sh.angle * 10000.0).round() / 10000.0,
            },
        );
        generated_bids.push(bid);
        result.buildings_added += 1;
    }

    // 4. Emit Small Carpark Access Roads (`alley_lane`), Service Alleys, and 3.6m Shopping Alleys (`pavement`)!
    for (pi, cp) in comm_paths.iter().enumerate() {
        let uid = format!("az_cmrd_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, pi);
        scene.strokes.push(Stroke {
            uid: uid.clone(),
            kind: "poly".into(),
            closed: false,
            ground_type: cp.ground_type.to_string(),
            width: Some(cp.width),
            points: Some(
                cp.pts
                    .iter()
                    .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                    .collect(),
            ),
            nodes: None,
            no_auto_wfc: false,
        });
        generated_stroke_uids.push(uid);
        result.paths_added += 1;
    }

    // 5. Emit Customer Car Parks (`carpark`), Market Plazas (`common_plaza`), and Rear Concrete Delivery Yards (`concrete_yard`)!
    if cfg.carve_yards {
        for (ci, &(u0, u1, v0, v1)) in cp_boxes.iter().enumerate() {
            let poly = clip_zone_to_uv_box(u0, u1, v0, v1);
            let a = poly_area_2d(&poly);
            if poly.len() >= 3 && a >= 90.0 {
                let uid = format!("az_cp_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, ci);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: true,
                    ground_type: "carpark".into(),
                    width: None,
                    points: Some(
                        poly.iter()
                            .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                            .collect(),
                    ),
                    nodes: None,
                    no_auto_wfc: true,
                });
                generated_stroke_uids.push(uid);
                result.yards_added += 1;
                result.lot_areas.push(a);
            }
        }
        for (pi, &(u0, u1, v0, v1)) in plaza_boxes.iter().enumerate() {
            let poly = clip_zone_to_uv_box(u0, u1, v0, v1);
            let a = poly_area_2d(&poly);
            if poly.len() >= 3 && a >= 60.0 {
                let uid = format!("az_plaza_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, pi);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: true,
                    ground_type: "common_plaza".into(),
                    width: None,
                    points: Some(
                        poly.iter()
                            .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                            .collect(),
                    ),
                    nodes: None,
                    no_auto_wfc: true,
                });
                generated_stroke_uids.push(uid);
                result.yards_added += 1;
                result.lot_areas.push(a);
            }
        }
        for (si, sh) in shops.iter().enumerate() {
            let poly = clip_zone_to_uv_box(sh.yard_u0, sh.yard_u1, sh.yard_v0, sh.yard_v1);
            let a = poly_area_2d(&poly);
            if poly.len() >= 3 && a >= 40.0 {
                let uid = format!("az_cyard_{}_{}_{}", cfg.seed, scene.strokes.len() + 1, si);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: true,
                    ground_type: "concrete_yard".into(),
                    width: None,
                    points: Some(
                        poly.iter()
                            .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                            .collect(),
                    ),
                    nodes: None,
                    no_auto_wfc: true,
                });
                generated_stroke_uids.push(uid);
                result.yards_added += 1;
                result.lot_areas.push(a);
            }
        }
    }

    // 6. Emit Clean Commercial Yard Walls + Delivery Gates + Carpark Knee-Rails (ZERO blocked entrances or tight corridors!)
    if cfg.inner_walls {
        let mut placed_walls: Vec<([f32; 2], [f32; 2], bool)> = Vec::new();
        let pt_on_comm_path = |x: f32, z: f32, pad: f32| -> bool {
            comm_paths.iter().any(|r| {
                r.pts.windows(2).any(|w| {
                    pt_seg_dist(x, z, w[0][0], w[0][1], w[1][0], w[1][1]) < r.width * 0.5 + pad
                })
            })
        };

        let mut push_wall = |a: [f32; 2], b: [f32; 2], wt: &str, is_gate: bool| {
            let len = (b[0] - a[0]).hypot(b[1] - a[1]);
            if len < if is_gate { 1.8 } else { 1.4 } {
                return;
            }
            if is_gate {
                let mx = 0.5 * (a[0] + b[0]);
                let mz = 0.5 * (a[1] + b[1]);
                if placed_obbs.iter().any(|ob| ob.contains_padded(mx, mz, 0.3))
                    || pt_hits_road_or_water(mx, mz, 0.25)
                {
                    return;
                }
                let uid = format!("az_cg_{}_{}", cfg.seed, scene.walls.len() + 1);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: wt.to_string(),
                    points: Some(vec![
                        Pt2 { x: (a[0] * 10.0).round() / 10.0, z: (a[1] * 10.0).round() / 10.0 },
                        Pt2 { x: (b[0] * 10.0).round() / 10.0, z: (b[1] * 10.0).round() / 10.0 },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                placed_walls.push((a, b, true));
                generated_wall_uids.push(uid);
                result.walls_added += 1;
                return;
            }

            let steps = ((len / 0.8).ceil() as usize).max(3);
            let mut run_s: Option<f32> = None;
            let mut spans: Vec<([f32; 2], [f32; 2])> = Vec::new();
            for k in 0..steps {
                let t0 = k as f32 / steps as f32;
                let t1 = (k + 1) as f32 / steps as f32;
                let tm = 0.5 * (t0 + t1);
                let wx = a[0] + (b[0] - a[0]) * tm;
                let wz = a[1] + (b[1] - a[1]) * tm;
                let blocked = !point_in_poly(wx, wz, zone_poly)
                    || placed_obbs.iter().any(|ob| ob.contains_padded(wx, wz, 0.35))
                    || existing_obbs.iter().any(|eb| eb.contains_padded(wx, wz, 0.35))
                    || pt_hits_road_or_water(wx, wz, 0.40)
                    || pt_on_comm_path(wx, wz, 0.25);
                if !blocked {
                    if run_s.is_none() {
                        run_s = Some(t0);
                    }
                } else if let Some(st) = run_s.take() {
                    spans.push((
                        [a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st],
                        [a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0],
                    ));
                }
            }
            if let Some(st) = run_s {
                spans.push(([a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st], b));
            }
            for (sa, sb) in spans {
                let sl = (sb[0] - sa[0]).hypot(sb[1] - sa[1]);
                if sl < 1.4 {
                    continue;
                }
                let ma = [0.5 * (sa[0] + sb[0]), 0.5 * (sa[1] + sb[1])];
                let sdir = [(sb[0] - sa[0]) / sl, (sb[1] - sa[1]) / sl];
                let tight_w = placed_walls.iter().any(|&(pa, pb, pg)| {
                    if pg {
                        return pt_seg_dist(ma[0], ma[1], pa[0], pa[1], pb[0], pb[1]) < 0.8;
                    }
                    let pl = (pb[0] - pa[0]).hypot(pb[1] - pa[1]).max(1e-4);
                    let pdir = [(pb[0] - pa[0]) / pl, (pb[1] - pa[1]) / pl];
                    let par = (sdir[0] * pdir[0] + sdir[1] * pdir[1]).abs();
                    let d = pt_seg_dist(ma[0], ma[1], pa[0], pa[1], pb[0], pb[1]);
                    // Consecutive frontage panels share a post. Only overlapping
                    // projections can form a parallel slot.
                    let t = (ma[0]-pa[0])*pdir[0] + (ma[1]-pa[1])*pdir[1];
                    let overlap = t+0.5*sl*par > 0.1 && t-0.5*sl*par < pl-0.1;
                    overlap && (d < 0.85 || (par > 0.65 && d < MIN_CORRIDOR_W - 0.05))
                });
                if tight_w {
                    continue;
                }
                let tight_b = placed_obbs.iter().any(|ob| {
                    let c = ob.corners();
                    (0..4).any(|ei| {
                        let ea = c[ei];
                        let eb = c[(ei + 1) % 4];
                        let el = (eb[0] - ea[0]).hypot(eb[1] - ea[1]).max(1e-4);
                        let ed = [(eb[0] - ea[0]) / el, (eb[1] - ea[1]) / el];
                        let par = (sdir[0] * ed[0] + sdir[1] * ed[1]).abs();
                        par > 0.72 && pt_seg_dist(ma[0], ma[1], ea[0], ea[1], eb[0], eb[1]) < MIN_CORRIDOR_W - 0.15
                    })
                });
                if tight_b {
                    continue;
                }
                let uid = format!("az_cw_{}_{}", cfg.seed, scene.walls.len() + 1);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: wt.to_string(),
                    points: Some(vec![
                        Pt2 { x: (sa[0] * 10.0).round() / 10.0, z: (sa[1] * 10.0).round() / 10.0 },
                        Pt2 { x: (sb[0] * 10.0).round() / 10.0, z: (sb[1] * 10.0).round() / 10.0 },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                placed_walls.push((sa, sb, false));
                generated_wall_uids.push(uid);
                result.walls_added += 1;
            }
        };

        // Low `knee_rail` framing Customer Car Parks (automatically breaks around the 5.6m access road & 3.6m pedestrian alleys!)
        for &(u0, u1, v0, v1) in &cp_boxes {
            for (sa, sb) in [
                (to_world(u0, v0), to_world(u1, v0)),
                (to_world(u0, v1), to_world(u1, v1)),
                (to_world(u0, v0), to_world(u0, v1)),
                (to_world(u1, v0), to_world(u1, v1)),
            ] {
                push_wall(sa, sb, "knee_rail", false);
            }
        }

        // Rear delivery yard fences + open `iron_gate` / `yard_gate` (3.2m) behind each shop parade!
        for sh in &shops {
            let rear_is_v1 = (sh.yard_v1 - sh.v1).abs() > (sh.v0 - sh.yard_v0).abs();
            let v_back = if rear_is_v1 { sh.yard_v1 } else { sh.yard_v0 };
            let v_shop_back = if rear_is_v1 { sh.v1 } else { sh.v0 };
            let back_d = (v_back - v_shop_back).abs();
            if back_d >= MIN_CORRIDOR_W {
                let pa = to_world(sh.yard_u0, v_back);
                let pb = to_world(sh.yard_u1, v_back);
                let l = (pb[0] - pa[0]).hypot(pb[1] - pa[1]);
                let gw = 3.4f32;
                if l >= gw + 2.2 {
                    let dx = (pb[0] - pa[0]) / l;
                    let dz = (pb[1] - pa[1]) / l;
                    let g0 = [pa[0] + dx * (l * 0.5 - gw * 0.5), pa[1] + dz * (l * 0.5 - gw * 0.5)];
                    let g1 = [pa[0] + dx * (l * 0.5 + gw * 0.5), pa[1] + dz * (l * 0.5 + gw * 0.5)];
                    push_wall(pa, g0, "brick_wall", false);
                    push_wall(g0, g1, "iron_gate", true);
                    push_wall(g1, pb, "brick_wall", false);
                }
                // Single shared rear divider wall ONLY along flush shop seams (zero tight corridors!)
                if sh.flush_right {
                    push_wall(to_world(sh.u1, v_shop_back), to_world(sh.u1, v_back), "brick_wall", false);
                }
            }
        }
    }

    // 7. Save selectable District boundary + parametric metadata!
    if cfg.save_district {
        let [r, g, b] = PlotType::Commercial.color_rgb();
        let hex = format!("#{:02x}{:02x}{:02x}", r, g, b);
        let idx = scene.districts.len() + 1;
        let did = format!("d_az_{}_{}", cfg.seed, idx);
        let meta = cfg.to_district_meta(generated_bids, generated_stroke_uids, generated_wall_uids);
        scene.districts.push(District {
            id: did.clone(),
            code: format!("Z{}", idx),
            name: PlotType::Commercial.label().to_string(),
            sub: format!("{} bldgs", result.buildings_added),
            color: hex,
            points: zone_poly
                .iter()
                .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                .collect(),
            zone_meta: Some(meta),
        });
        result.district_id = Some(did);
    }

    result
}

/// M5: Dedicated Coherent Public Common / Park Planner.
/// Produces a real playable British urban park with:
///   - Full `az_park_` lawn populated by `urban_wfc` with mature tree groves, benches, lamps & natural cover
///   - Central `common_plaza` focal court with monument, seating ring & lamps
///   - Wide `3.8m` radial pedestrian promenades extending cleanly to ALL surrounding streets (`AlleySidewalkMouth` joins!)
///   - Optional Park Café Pavilion tucked cleanly beside the central plaza (never stranded on raw grass!)
///   - Perimeter `brick_pier_railings` automatically carved with wide `iron_gate` entrances by M2!
fn populate_common_park(
    scene: &mut Scene,
    solved: &crate::wfc_solver::SolvedScene,
    zone_poly: &[[f32; 2]],
    area_m2: f32,
    raw_primary_ux: [f32; 2],
    cfg: &ZoneFillConfig,
) -> ZoneFillResult {
    use crate::model::{parse_key, District};

    let mut result = ZoneFillResult {
        area_m2,
        ..Default::default()
    };
    let mut generated_bids: Vec<String> = Vec::new();
    let mut generated_stroke_uids: Vec<String> = Vec::new();
    let mut generated_wall_uids: Vec<String> = Vec::new();

    let l = raw_primary_ux[0].hypot(raw_primary_ux[1]).max(1e-4);
    let ux = [raw_primary_ux[0] / l, raw_primary_ux[1] / l];
    let uz = [-ux[1], ux[0]];
    let to_world = |u: f32, v: f32| -> [f32; 2] { [ux[0] * u + uz[0] * v, ux[1] * u + uz[1] * v] };
    let to_uv = |p: [f32; 2]| -> (f32, f32) { (p[0] * ux[0] + p[1] * ux[1], p[0] * uz[0] + p[1] * uz[1]) };

    let (mut u_min, mut u_max, mut v_min, mut v_max) =
        (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
    for &p in zone_poly {
        let (u, v) = to_uv(p);
        u_min = u_min.min(u);
        u_max = u_max.max(u);
        v_min = v_min.min(v);
        v_max = v_max.max(v);
    }
    let uc = 0.5 * (u_min + u_max);
    let vc = 0.5 * (v_min + v_max);
    let u_span = (u_max - u_min).max(6.0);
    let v_span = (v_max - v_min).max(6.0);

    // 1. Full lush park green polygon (`az_park_` prefix triggers rich tree groves + benches + lamps + natural cover in `urban_wfc.rs`!)
    if cfg.carve_yards {
        let uid = format!("az_park_{}_{}", cfg.seed, scene.strokes.len() + 1);
        scene.strokes.push(Stroke {
            uid: uid.clone(),
            kind: "poly".into(),
            closed: true,
            ground_type: "grass_garden".into(),
            width: None,
            points: Some(
                zone_poly
                    .iter()
                    .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                    .collect(),
            ),
            nodes: None,
            no_auto_wfc: true,
        });
        generated_stroke_uids.push(uid);
        result.yards_added += 1;
        result.lot_areas.push(area_m2);

        // 2. Central paved Common Plaza (~18m × 14m) at the heart of the park!
        let phw = (u_span * 0.16).clamp(6.0, 10.0);
        let phd = (v_span * 0.18).clamp(5.5, 8.5);
        let plaza_pts = [
            to_world(uc - phw, vc - phd),
            to_world(uc + phw, vc - phd),
            to_world(uc + phw, vc + phd),
            to_world(uc - phw, vc + phd),
        ];
        if plaza_pts.iter().all(|p| point_in_poly(p[0], p[1], zone_poly)) {
            let puid = format!("az_plaza_{}_{}", cfg.seed, scene.strokes.len() + 1);
            scene.strokes.push(Stroke {
                uid: puid.clone(),
                kind: "poly".into(),
                closed: true,
                ground_type: "common_plaza".into(),
                width: None,
                points: Some(
                    plaza_pts
                        .iter()
                        .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                        .collect(),
                ),
                nodes: None,
                no_auto_wfc: true,
            });
            generated_stroke_uids.push(puid);
            result.yards_added += 1;
        }
    }

    // 3. Cross-Park `3.8m` Radial Pedestrian Promenades (`pavement`) extending cleanly to ALL 4 park edges
    //    (Pass 0 in `road_solver.rs` automatically merges them into surrounding outer sidewalks with `AlleySidewalkMouth`s!)
    let scan_extent = |axis_is_v: bool, coord: f32| -> Option<(f32, f32)> {
        let mut hits: Vec<f32> = Vec::new();
        let n = zone_poly.len();
        for i in 0..n {
            let (au, av) = to_uv(zone_poly[i]);
            let (bu, bv) = to_uv(zone_poly[(i + 1) % n]);
            let (p0, p1, q0, q1) = if axis_is_v { (av, bv, au, bu) } else { (au, bu, av, bv) };
            if (p0 <= coord && p1 > coord) || (p1 <= coord && p0 > coord) {
                let t = (coord - p0) / (p1 - p0);
                hits.push(q0 + (q1 - q0) * t);
            }
        }
        hits.sort_by(|a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
        if hits.len() >= 2 {
            Some((hits[0], *hits.last().unwrap()))
        } else {
            None
        }
    };
    if let Some((u0, u1)) = scan_extent(true, vc) {
        let p0 = to_world(u0 - 0.6, vc);
        let p1 = to_world(u1 + 0.6, vc);
        let uid = format!("az_pkpath_{}_{}_ew", cfg.seed, scene.strokes.len() + 1);
        scene.strokes.push(Stroke {
            uid: uid.clone(),
            kind: "poly".into(),
            closed: false,
            ground_type: "pavement".into(),
            width: Some(3.8),
            points: Some(vec![
                Pt2 { x: (p0[0] * 10.0).round() / 10.0, z: (p0[1] * 10.0).round() / 10.0 },
                Pt2 { x: (p1[0] * 10.0).round() / 10.0, z: (p1[1] * 10.0).round() / 10.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        generated_stroke_uids.push(uid);
        result.paths_added += 1;
    }
    if let Some((v0, v1)) = scan_extent(false, uc) {
        let p0 = to_world(uc, v0 - 0.6);
        let p1 = to_world(uc, v1 + 0.6);
        let uid = format!("az_pkpath_{}_{}_ns", cfg.seed, scene.strokes.len() + 1);
        scene.strokes.push(Stroke {
            uid: uid.clone(),
            kind: "poly".into(),
            closed: false,
            ground_type: "pavement".into(),
            width: Some(3.8),
            points: Some(vec![
                Pt2 { x: (p0[0] * 10.0).round() / 10.0, z: (p0[1] * 10.0).round() / 10.0 },
                Pt2 { x: (p1[0] * 10.0).round() / 10.0, z: (p1[1] * 10.0).round() / 10.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        generated_stroke_uids.push(uid);
        result.paths_added += 1;
    }

    // 4. Optional Park Café Pavilion (`restaurant`, 3×3 cells = 9×9m) tucked cleanly beside the NE quadrant of the central plaza!
    if area_m2 >= 1800.0 && cfg.target_count != 0 {
        let pav_u = uc + (u_span * 0.16).clamp(6.0, 10.0) + 6.0;
        let pav_v = vc - (v_span * 0.18).clamp(5.5, 8.5) - 5.5;
        let pav_w = to_world(pav_u, pav_v);
        let clear = point_in_poly(pav_w[0], pav_w[1], zone_poly)
            && !solved.road_network.roads.iter().any(|r| {
                !r.is_pavement_band
                    && (1..r.pts.len()).any(|k| {
                        pt_seg_dist(pav_w[0], pav_w[1], r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1])
                            < r.half_w + r.sidewalk_w + 5.5
                    })
            });
        if clear {
            let mut max_gx = 180i32;
            for k in scene.cells.keys() {
                if let Some((gx, _)) = parse_key(k) {
                    max_gx = max_gx.max(gx);
                }
            }
            let gx0 = max_gx + 6;
            let gz0 = -40i32;
            let bid = format!("az_{}_{}", cfg.seed, scene.transforms.len() + 1);
            for dz in 0..3 {
                for dx in 0..3 {
                    scene.cells.insert(
                        key_of(gx0 + dx, gz0 + dz),
                        CellData {
                            building_id: bid.clone(),
                            btype: "restaurant".into(),
                            floors: Some(1),
                            room_override: None,
                            floor_override: None,
                            cladding: None,
                            paint: None,
                            trim: None,
                            roof: None,
                            sign_text: Some("PARK PAVILION".into()),
                            sign_tone: None,
                            door_overrides: None,
                        },
                    );
                    result.cells_added += 1;
                }
            }
            let lcx = (gx0 as f32 + 1.5) * CELL_SIZE;
            let lcz = (gz0 as f32 + 1.5) * CELL_SIZE;
            // Face the pavilion cleanly toward the central park plaza!
            let fdx = to_world(uc, vc)[0] - pav_w[0];
            let fdz = to_world(uc, vc)[1] - pav_w[1];
            let ang = fdx.atan2(fdz);
            scene.transforms.insert(
                bid.clone(),
                BuildingTransform {
                    ox: ((pav_w[0] - lcx) * 100.0).round() / 100.0,
                    oy: 0.0,
                    oz: ((pav_w[1] - lcz) * 100.0).round() / 100.0,
                    angle: (ang * 10000.0).round() / 10000.0,
                },
            );
            generated_bids.push(bid);
            result.buildings_added += 1;
        }
    }

    // 5. Classic Low Park Perimeter `brick_pier_railings` around the outer park boundary
    //    (M2 automatically carves 4 crisp wide-open `iron_gate` park entrances where all 4 radial promenades cross!)
    if cfg.inner_walls {
        let n = zone_poly.len();
        for i in 0..n {
            let a = zone_poly[i];
            let b = zone_poly[(i + 1) % n];
            if (b[0] - a[0]).hypot(b[1] - a[1]) >= 2.0 {
                let uid = format!("az_pkw_{}_{}_{}", cfg.seed, scene.walls.len() + 1, i);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: "brick_pier_railings".into(),
                    points: Some(vec![
                        Pt2 { x: (a[0] * 10.0).round() / 10.0, z: (a[1] * 10.0).round() / 10.0 },
                        Pt2 { x: (b[0] * 10.0).round() / 10.0, z: (b[1] * 10.0).round() / 10.0 },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                generated_wall_uids.push(uid);
                result.walls_added += 1;
            }
        }
    }

    // 6. Save selectable District boundary
    if cfg.save_district {
        let [r, g, b] = PlotType::CommonPark.color_rgb();
        let hex = format!("#{:02x}{:02x}{:02x}", r, g, b);
        let idx = scene.districts.len() + 1;
        let did = format!("d_az_{}_{}", cfg.seed, idx);
        let meta = cfg.to_district_meta(generated_bids, generated_stroke_uids, generated_wall_uids);
        scene.districts.push(District {
            id: did.clone(),
            code: format!("Z{}", idx),
            name: PlotType::CommonPark.label().to_string(),
            sub: format!("{} bldgs", result.buildings_added),
            color: hex,
            points: zone_poly
                .iter()
                .map(|p| Pt2 { x: (p[0] * 10.0).round() / 10.0, z: (p[1] * 10.0).round() / 10.0 })
                .collect(),
            zone_meta: Some(meta),
        });
        result.district_id = Some(did);
    }

    result
}

/// Remove all buildings, sub-lot yards, and inner walls previously generated by `scene.districts[dist_idx]`.
pub fn clear_district_generated(scene: &mut Scene, dist_idx: usize) {
    let Some(meta) = scene.districts.get_mut(dist_idx).and_then(|d| d.zone_meta.as_mut()) else {
        return;
    };
    let bids: HashSet<String> = meta.generated_bids.drain(..).collect();
    let suids: HashSet<String> = meta.generated_stroke_uids.drain(..).collect();
    let wuids: HashSet<String> = meta.generated_wall_uids.drain(..).collect();
    if !bids.is_empty() {
        scene.cells.retain(|_, c| !bids.contains(&c.building_id));
        for bid in &bids {
            scene.transforms.remove(bid);
        }
    }
    if !suids.is_empty() {
        scene.strokes.retain(|s| !suids.contains(&s.uid));
    }
    if !wuids.is_empty() {
        scene.walls.retain(|w| !wuids.contains(&w.uid));
    }
}

/// Live-regenerate a selected drawn District zone using its current boundary `points` and `zone_meta`
/// (replaces ONLY this district's generated buildings, sub-lots, and inner walls while respecting all other scene elements!).
pub fn regenerate_district_zone(scene: &mut Scene, dist_idx: usize) -> ZoneFillResult {
    if dist_idx >= scene.districts.len() {
        return ZoneFillResult::default();
    }
    clear_district_generated(scene, dist_idx);
    let raw_poly: Vec<[f32; 2]> = scene.districts[dist_idx]
        .points
        .iter()
        .map(|p| [p.x, p.z])
        .collect();
    let mut cfg = scene.districts[dist_idx]
        .zone_meta
        .as_ref()
        .map(ZoneFillConfig::from_district_meta)
        .unwrap_or_default();
    // Temporarily populate with `save_district: true` then splice the generated metadata back into THIS district!
    // CRITICAL: compare against `orig_len` (NOT `dist_idx + 1`) so an early return from `populate_painted_zone`
    // (e.g. a small/narrow zone < 45 m²) NEVER pops & corrupts an unrelated trailing district!
    cfg.save_district = true;
    let orig_len = scene.districts.len();
    let solved_clean = crate::wfc_solver::solve_scene(scene);
    let res = populate_painted_zone(scene, &solved_clean, &raw_poly, &cfg);
    if scene.districts.len() > orig_len {
        let fresh = scene.districts.pop().unwrap();
        scene.districts.truncate(orig_len);
        if let Some(target) = scene.districts.get_mut(dist_idx) {
            target.name = fresh.name;
            target.sub = fresh.sub;
            target.color = fresh.color;
            if fresh.points.len() >= 3 {
                target.points = fresh.points;
            }
            target.zone_meta = fresh.zone_meta;
        }
    }
    res
}

/// Delete a drawn District boundary AND all of its generated buildings, sub-lots, and inner boundary walls.
pub fn delete_district_zone(scene: &mut Scene, dist_idx: usize) {
    if dist_idx >= scene.districts.len() {
        return;
    }
    clear_district_generated(scene, dist_idx);
    scene.districts.remove(dist_idx);
}

struct CadastralSubdivOutput {
    lots: Vec<(Vec<[f32; 2]>, &'static str)>,
    alleys: Vec<([f32; 2], [f32; 2], f32, &'static str)>,
    walls: Vec<([f32; 2], [f32; 2], &'static str)>,
}

/// Shared exact polygonal cadastral lot subdivision, rear-alley/footpath carving, bounded carpark splitting,
/// and inner property boundary wall generator used by OSM / 12 UK Towns / Reference Trace plot packing!
fn subdivide_plot_cadastral(
    zone_poly: &[[f32; 2]],
    zone_obbs: &[Obb2D],
    eff_type: PlotType,
    seed: u32,
    max_cp_count: usize,
    max_cp_area: f32,
    pt_blocked: &dyn Fn(f32, f32, f32) -> bool,
    pt_near_road: &dyn Fn(f32, f32) -> bool,
) -> CadastralSubdivOutput {
    let mut out = CadastralSubdivOutput {
        lots: Vec::new(),
        alleys: Vec::new(),
        walls: Vec::new(),
    };
    if zone_poly.len() < 3 || zone_obbs.is_empty() {
        return out;
    }

    let clip_poly_halfplane = |poly: &[[f32; 2]], orig: [f32; 2], keep_n: [f32; 2]| -> Vec<[f32; 2]> {
        if poly.len() < 3 {
            return Vec::new();
        }
        let sdist = |p: [f32; 2]| -> f32 { (p[0] - orig[0]) * keep_n[0] + (p[1] - orig[1]) * keep_n[1] };
        let mut res: Vec<[f32; 2]> = Vec::with_capacity(poly.len() + 2);
        let n = poly.len();
        for i in 0..n {
            let a = poly[i];
            let b = poly[(i + 1) % n];
            let da = sdist(a);
            let db = sdist(b);
            let ina = da >= -1e-4;
            let inb = db >= -1e-4;
            if ina {
                res.push(a);
            }
            if ina != inb {
                let denom = da - db;
                if denom.abs() > 1e-6 {
                    let t = (da / denom).clamp(0.0, 1.0);
                    res.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
                }
            }
        }
        let mut clean: Vec<[f32; 2]> = Vec::with_capacity(res.len());
        for p in res {
            if clean.last().map(|l| (l[0] - p[0]).hypot(l[1] - p[1]) > 0.18).unwrap_or(true) {
                clean.push(p);
            }
        }
        if clean.len() > 2
            && (clean[0][0] - clean.last().unwrap()[0]).hypot(clean[0][1] - clean.last().unwrap()[1]) < 0.18
        {
            clean.pop();
        }
        clean
    };

    let obb_support = |ob: &Obb2D, dir: [f32; 2]| -> f32 {
        ob.hw * (ob.ux[0] * dir[0] + ob.ux[1] * dir[1]).abs()
            + ob.hd * (ob.uz[0] * dir[0] + ob.uz[1] * dir[1]).abs()
    };

    let poly_area_2d = |poly: &[[f32; 2]]| -> f32 {
        if poly.len() < 3 {
            return 0.0;
        }
        let mut a2 = 0.0f32;
        for i in 0..poly.len() {
            let p = poly[i];
            let q = poly[(i + 1) % poly.len()];
            a2 += p[0] * q[1] - q[0] * p[1];
        }
        a2.abs() * 0.5
    };

    let poly_spans_uv = |poly: &[[f32; 2]], ux: [f32; 2], uz: [f32; 2]| -> (f32, f32) {
        let (mut u0, mut u1, mut v0, mut v1) =
            (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
        for p in poly {
            let u = p[0] * ux[0] + p[1] * ux[1];
            let v = p[0] * uz[0] + p[1] * uz[1];
            u0 = u0.min(u);
            u1 = u1.max(u);
            v0 = v0.min(v);
            v1 = v1.max(v);
        }
        ((u1 - u0).max(0.0), (v1 - v0).max(0.0))
    };

    let cadastral_bisector = |bi: &Obb2D, bj: &Obb2D| -> ([f32; 2], [f32; 2], bool) {
        let dv = [bj.cx - bi.cx, bj.cz - bi.cz];
        let par = (bi.ux[0] * bj.ux[0] + bi.ux[1] * bj.ux[1]).abs();
        if par >= 0.84 {
            let du = dv[0] * bi.ux[0] + dv[1] * bi.ux[1];
            let dw = dv[0] * bi.uz[0] + dv[1] * bi.uz[1];
            if dw.abs() >= bi.hd + bj.hd + 2.8 {
                let s = if dw >= 0.0 { 1.0 } else { -1.0 };
                let dir = [bi.uz[0] * s, bi.uz[1] * s];
                let wi = bi.cx * dir[0] + bi.cz * dir[1] + obb_support(bi, dir);
                let wj = bj.cx * dir[0] + bj.cz * dir[1] - obb_support(bj, dir);
                let w_mid = (wi + wj) * 0.5;
                return ([dir[0] * w_mid, dir[1] * w_mid], [-dir[0], -dir[1]], true);
            }
            if du.abs() > dw.abs() * 0.85 {
                let s = if du >= 0.0 { 1.0 } else { -1.0 };
                let dir = [bi.ux[0] * s, bi.ux[1] * s];
                let ui = bi.cx * dir[0] + bi.cz * dir[1] + obb_support(bi, dir);
                let uj = bj.cx * dir[0] + bj.cz * dir[1] - obb_support(bj, dir);
                let u_mid = (ui + uj) * 0.5;
                return ([dir[0] * u_mid, dir[1] * u_mid], [-dir[0], -dir[1]], false);
            }
        }
        let l = dv[0].hypot(dv[1]).max(1e-4);
        let dir = [dv[0] / l, dv[1] / l];
        let ri = obb_support(bi, dir);
        let rj = obb_support(bj, dir);
        let mid_t = ri + ((l - ri - rj) * 0.5).max(0.2);
        let is_btb = (bi.uz[0] * bj.uz[0] + bi.uz[1] * bj.uz[1]) < -0.5;
        ([bi.cx + dir[0] * mid_t, bi.cz + dir[1] * mid_t], [-dir[0], -dir[1]], is_btb)
    };

    let clip_line_to_poly = |orig: [f32; 2], tang: [f32; 2], poly: &[[f32; 2]]| -> Option<([f32; 2], [f32; 2])> {
        let mut ts: Vec<f32> = Vec::new();
        let n = poly.len();
        for i in 0..n {
            let a = poly[i];
            let b = poly[(i + 1) % n];
            let ex = b[0] - a[0];
            let ez = b[1] - a[1];
            let den = tang[0] * ez - tang[1] * ex;
            if den.abs() < 1e-5 {
                continue;
            }
            let qx = a[0] - orig[0];
            let qz = a[1] - orig[1];
            let t = (qx * ez - qz * ex) / den;
            let u = (qx * tang[1] - qz * tang[0]) / den;
            if u >= -0.005 && u <= 1.005 {
                ts.push(t);
            }
        }
        if ts.len() < 2 {
            return None;
        }
        ts.sort_by(|a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
        let mut best: Option<(f32, f32)> = None;
        for k in 0..(ts.len() - 1) {
            let tm = (ts[k] + ts[k + 1]) * 0.5;
            let mp = [orig[0] + tang[0] * tm, orig[1] + tang[1] * tm];
            if point_in_poly(mp[0], mp[1], poly) {
                let span = ts[k + 1] - ts[k];
                if best.map(|b| span > (b.1 - b.0)).unwrap_or(true) {
                    best = Some((ts[k], ts[k + 1]));
                }
            }
        }
        best.map(|(t0, t1)| (
            [orig[0] + tang[0] * t0, orig[1] + tang[1] * t0],
            [orig[0] + tang[0] * t1, orig[1] + tang[1] * t1],
        ))
    };

    let split_parcel_for_carpark = |parcel: &[[f32; 2]], ob: &Obb2D, min_a: f32, max_a: f32| -> Option<(Vec<[f32; 2]>, Vec<[f32; 2]>)> {
        let ux = ob.ux;
        let uz = ob.uz;
        let cands: [([f32; 2], f32, f32); 4] = [
            (ux, ob.hw + 1.8, 1.25),
            ([-ux[0], -ux[1]], ob.hw + 1.8, 1.25),
            (uz, ob.hd + 2.2, 0.95),
            ([-uz[0], -uz[1]], ob.hd + 2.2, 0.90),
        ];
        let mut best: Option<(f32, Vec<[f32; 2]>, Vec<[f32; 2]>)> = None;
        for (n_cp, min_off, pref) in cands {
            let mut max_proj = f32::NEG_INFINITY;
            for p in parcel {
                let pr = (p[0] - ob.cx) * n_cp[0] + (p[1] - ob.cz) * n_cp[1];
                max_proj = max_proj.max(pr);
            }
            if max_proj - min_off < 11.8 {
                continue;
            }
            let orig_full = [ob.cx + n_cp[0] * min_off, ob.cz + n_cp[1] * min_off];
            let full_cp = clip_poly_halfplane(parcel, orig_full, n_cp);
            let full_a = poly_area_2d(&full_cp);
            if full_a < min_a {
                continue;
            }
            let mut chosen_off = min_off;
            if full_a > max_a {
                let mut lo = min_off;
                let mut hi = (max_proj - 11.6).max(min_off);
                for _ in 0..10 {
                    let mid = (lo + hi) * 0.5;
                    let o = [ob.cx + n_cp[0] * mid, ob.cz + n_cp[1] * mid];
                    let a = poly_area_2d(&clip_poly_halfplane(parcel, o, n_cp));
                    if a > max_a {
                        lo = mid;
                    } else {
                        hi = mid;
                    }
                }
                chosen_off = hi;
            }
            let split_orig = [ob.cx + n_cp[0] * chosen_off, ob.cz + n_cp[1] * chosen_off];
            let cp_poly = clip_poly_halfplane(parcel, split_orig, n_cp);
            let yd_poly = clip_poly_halfplane(parcel, split_orig, [-n_cp[0], -n_cp[1]]);
            let cp_a = poly_area_2d(&cp_poly);
            let yd_a = poly_area_2d(&yd_poly);
            if cp_poly.len() < 3 || yd_poly.len() < 3 || cp_a < min_a || yd_a < 105.0 {
                continue;
            }
            if !point_in_poly(ob.cx, ob.cz, &yd_poly) {
                continue;
            }
            let (su, sv) = poly_spans_uv(&cp_poly, ux, uz);
            if su.min(sv) < 11.2 || su.max(sv) < 12.2 {
                continue;
            }
            let road_touch = cp_poly.iter().any(|p| pt_near_road(p[0], p[1]));
            let score = cp_a * pref * if road_touch { 1.25 } else { 1.0 };
            if best.as_ref().map(|b| score > b.0).unwrap_or(true) {
                best = Some((score, cp_poly, yd_poly));
            }
        }
        best.map(|(_, cp, yd)| (cp, yd))
    };

    // 1. Discover back-to-back rear service alleys / footpaths!
    struct CorridorSpec {
        orig: [f32; 2],
        norm: [f32; 2],
        width: f32,
        half_inset: f32,
        p0: [f32; 2],
        p1: [f32; 2],
        is_btb: bool,
    }
    let mut corridors: Vec<CorridorSpec> = Vec::new();
    let mut btb_pairs: HashSet<(usize, usize)> = HashSet::new();
    if zone_obbs.len() >= 2 {
        for i in 0..zone_obbs.len() {
            for j in (i + 1)..zone_obbs.len() {
                let (orig, keep_n, is_btb) = cadastral_bisector(&zone_obbs[i], &zone_obbs[j]);
                if !is_btb {
                    continue;
                }
                let mut n = keep_n;
                if n[0] < -1e-4 || (n[0].abs() <= 1e-4 && n[1] < 0.0) {
                    n = [-n[0], -n[1]];
                }
                let off = orig[0] * n[0] + orig[1] * n[1];
                let already = corridors.iter().any(|c| {
                    let dot = (c.norm[0] * n[0] + c.norm[1] * n[1]).abs();
                    let c_off = c.orig[0] * n[0] + c.orig[1] * n[1];
                    dot > 0.96 && (c_off - off).abs() < 4.5
                });
                if already {
                    btb_pairs.insert((i, j));
                    continue;
                }
                let tang = [-n[1], n[0]];
                if let Some((p0, p1)) = clip_line_to_poly(orig, tang, zone_poly) {
                    let sl = (p1[0] - p0[0]).hypot(p1[1] - p0[1]);
                    let c_w = match eff_type {
                        PlotType::Industrial | PlotType::ForecourtTransit => 4.2f32,
                        PlotType::WaterfrontDock => 3.8f32,
                        PlotType::Commercial | PlotType::Auto => 3.6f32,
                        PlotType::ResidentialTerrace
                        | PlotType::ResidentialSemi
                        | PlotType::GatedCommunity
                        | PlotType::Apartments => 3.6f32,
                        _ => 3.4f32,
                    };
                    let wh = c_w * 0.5;
                    let steps = ((sl / 2.2).ceil() as usize).max(4);
                    let clear = (1..steps).all(|k| {
                        let t = k as f32 / steps as f32;
                        let wx = p0[0] + (p1[0] - p0[0]) * t;
                        let wz = p0[1] + (p1[1] - p0[1]) * t;
                        !zone_obbs.iter().any(|ob| ob.contains_padded(wx, wz, wh + 0.5))
                            && !pt_blocked(wx, wz, 0.2)
                    });
                    if sl >= 15.0 && clear && corridors.len() < 2 {
                        corridors.push(CorridorSpec {
                            orig,
                            norm: n,
                            width: c_w,
                            half_inset: wh + 0.28,
                            p0,
                            p1,
                            is_btb: true,
                        });
                        btb_pairs.insert((i, j));
                    }
                }
            }
        }
    }
    for c in &corridors {
        out.alleys.push((c.p0, c.p1, c.width, "pavement"));
    }

    // 2. Compute exact polygonal cadastral parcel for every building in the plot!
    let mut parcels: Vec<(Vec<[f32; 2]>, f32)> = Vec::with_capacity(zone_obbs.len());
    for i in 0..zone_obbs.len() {
        let mut lot = zone_poly.to_vec();
        for j in 0..zone_obbs.len() {
            if i == j {
                continue;
            }
            let (mut orig, keep_n, is_btb) = cadastral_bisector(&zone_obbs[i], &zone_obbs[j]);
            let pair_key = (i.min(j), i.max(j));
            if is_btb && btb_pairs.contains(&pair_key) {
                for cor in &corridors {
                    if cor.is_btb && (cor.norm[0] * keep_n[0] + cor.norm[1] * keep_n[1]).abs() > 0.94 {
                        let d_line = ((orig[0] - cor.orig[0]) * cor.norm[0] + (orig[1] - cor.orig[1]) * cor.norm[1]).abs();
                        if d_line < 4.5 {
                            orig = [cor.orig[0] + keep_n[0] * cor.half_inset, cor.orig[1] + keep_n[1] * cor.half_inset];
                            break;
                        }
                    }
                }
            }
            let cand = clip_poly_halfplane(&lot, orig, keep_n);
            if cand.len() >= 3 && point_in_poly(zone_obbs[i].cx, zone_obbs[i].cz, &cand) {
                lot = cand;
            }
        }
        let a = poly_area_2d(&lot);
        parcels.push((lot, a));
    }

    // 3. Allocate bounded carparks (strictly capped by caller!) + zone-specific yards/plazas/gardens/docks!
    let mut order: Vec<usize> = (0..parcels.len()).collect();
    order.sort_by(|&a, &b| parcels[b].1.partial_cmp(&parcels[a].1).unwrap_or(std::cmp::Ordering::Equal));
    let mut cp_used = 0usize;
    let mut cp_area_used = 0.0f32;

    for li in order {
        let (ref lot, la) = parcels[li];
        if lot.len() < 3 || la < 32.0 {
            continue;
        }
        let h = hash_u32(seed ^ (li as u32).wrapping_mul(997));
        let default_gt: &'static str = match eff_type {
            PlotType::ResidentialSuburban | PlotType::ResidentialSemi | PlotType::GatedCommunity => "grass_garden",
            PlotType::ResidentialTerrace => if h % 4 == 0 { "common_plaza" } else { "grass_garden" },
            PlotType::Commercial | PlotType::Auto => if (la < 240.0 && h % 2 == 0) || h % 5 == 0 {
                "common_plaza"
            } else {
                "concrete_yard"
            },
            PlotType::Industrial | PlotType::ForecourtTransit => "concrete_yard",
            PlotType::WaterfrontDock => "dock_apron",
            PlotType::Apartments => if h % 3 == 0 { "common_plaza" } else { "grass_garden" },
            PlotType::CivicReligious => if la < 260.0 { "common_plaza" } else { "grass_garden" },
            PlotType::CommonPark => "grass_garden",
            PlotType::CarPark => "carpark",
        };
        let rem_cp = max_cp_area - cp_area_used;
        if cp_used < max_cp_count && rem_cp >= 165.0 && la >= 420.0 {
            if let Some((cp_poly, yd_poly)) = split_parcel_for_carpark(lot, &zone_obbs[li], 165.0, rem_cp) {
                cp_area_used += poly_area_2d(&cp_poly);
                cp_used += 1;
                out.lots.push((cp_poly, "carpark"));
                out.lots.push((yd_poly, default_gt));
                continue;
            }
        }
        out.lots.push((lot.clone(), default_gt));
    }

    // 4. Emit crisp interior dividing walls/fences/hedges along shared parcel seams!
    if out.lots.len() >= 2 {
        let on_outer_edge = |mx: f32, mz: f32| -> bool {
            for k in 0..zone_poly.len() {
                let a = zone_poly[k];
                let b = zone_poly[(k + 1) % zone_poly.len()];
                if pt_seg_dist(mx, mz, a[0], a[1], b[0], b[1]) < 0.85 {
                    return true;
                }
            }
            false
        };
        let gate_gap_w = match eff_type {
            PlotType::Industrial | PlotType::WaterfrontDock | PlotType::ForecourtTransit => 4.2f32,
            PlotType::Commercial | PlotType::Auto => 3.4f32,
            _ => 2.4f32,
        };
        let mut placed_segs: Vec<([f32; 2], [f32; 2])> = Vec::new();
        for (li, (lot, gt)) in out.lots.iter().enumerate() {
            let n = lot.len();
            for ei in 0..n {
                let a = lot[ei];
                let b = lot[(ei + 1) % n];
                let len = (b[0] - a[0]).hypot(b[1] - a[1]);
                if len < 1.8 {
                    continue;
                }
                let mx = (a[0] + b[0]) * 0.5;
                let mz = (a[1] + b[1]) * 0.5;
                if on_outer_edge(mx, mz) {
                    continue;
                }
                let flanks_alley = corridors
                    .iter()
                    .any(|c| pt_seg_dist(mx, mz, c.p0[0], c.p0[1], c.p1[0], c.p1[1]) < c.half_inset + 0.8);
                let h = hash_u32(seed ^ (li as u32).wrapping_mul(311) ^ (ei as u32).wrapping_mul(53));
                let wt = if *gt == "carpark" && eff_type != PlotType::Industrial {
                    if h % 2 == 0 { "short_wall" } else { "knee_rail" }
                } else {
                    match eff_type {
                        PlotType::ResidentialSuburban | PlotType::ResidentialSemi => match h % 4 {
                            0 => "short_wall",
                            1 => "privet_hedge",
                            2 => "timber_balustrade",
                            _ => "timber_fence",
                        },
                        PlotType::ResidentialTerrace | PlotType::GatedCommunity => match h % 3 {
                            0 => "short_wall",
                            1 => "timber_fence",
                            _ => "brick_wall",
                        },
                        PlotType::Industrial | PlotType::ForecourtTransit => match h % 4 {
                            0 => "palisade_fence",
                            1 => "corrugated_fence",
                            2 => "mesh_fence",
                            _ => "precast_wall",
                        },
                        PlotType::WaterfrontDock => if h % 2 == 0 { "precast_wall" } else { "palisade_fence" },
                        PlotType::CivicReligious | PlotType::Apartments => if h % 2 == 0 { "brick_pier_railings" } else { "short_wall" },
                        _ => match h % 3 {
                            0 => "brick_wall",
                            1 => "short_wall",
                            _ => "stone_wall",
                        },
                    }
                };
                // Walk segment & skip any portion inside buildings/roads
                let steps = ((len / 1.0).ceil() as usize).max(3);
                let mut run_s: Option<f32> = None;
                let mut spans: Vec<([f32; 2], [f32; 2])> = Vec::new();
                for k in 0..steps {
                    let t0 = k as f32 / steps as f32;
                    let t1 = (k + 1) as f32 / steps as f32;
                    let tm = (t0 + t1) * 0.5;
                    let wx = a[0] + (b[0] - a[0]) * tm;
                    let wz = a[1] + (b[1] - a[1]) * tm;
                    let blocked = zone_obbs.iter().any(|ob| ob.contains_padded(wx, wz, 0.45))
                        || pt_blocked(wx, wz, 0.3);
                    if !blocked {
                        if run_s.is_none() {
                            run_s = Some(t0);
                        }
                    } else if let Some(st) = run_s.take() {
                        spans.push((
                            [a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st],
                            [a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0],
                        ));
                    }
                }
                if let Some(st) = run_s {
                    spans.push(([a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st], b));
                }
                for (sa, sb) in spans {
                    let sl = (sb[0] - sa[0]).hypot(sb[1] - sa[1]);
                    if sl < 1.8 {
                        continue;
                    }
                    let ma = [(sa[0] + sb[0]) * 0.5, (sa[1] + sb[1]) * 0.5];
                    let sdir = [(sb[0] - sa[0]) / sl, (sb[1] - sa[1]) / sl];
                    if placed_segs.iter().any(|(pa, pb)| {
                        let pl = (pb[0] - pa[0]).hypot(pb[1] - pa[1]).max(1e-4);
                        let pdir = [(pb[0] - pa[0]) / pl, (pb[1] - pa[1]) / pl];
                        let par = (sdir[0] * pdir[0] + sdir[1] * pdir[1]).abs();
                        let d = pt_seg_dist(ma[0], ma[1], pa[0], pa[1], pb[0], pb[1]);
                        d < 1.2 || (par > 0.68 && d < 3.0)
                    }) {
                        continue;
                    }
                    if (flanks_alley || *gt == "carpark") && sl >= gate_gap_w + 4.0 {
                        let dx = (sb[0] - sa[0]) / sl;
                        let dz = (sb[1] - sa[1]) / sl;
                        let gh = gate_gap_w * 0.5;
                        let g0 = [sa[0] + dx * (sl * 0.5 - gh), sa[1] + dz * (sl * 0.5 - gh)];
                        let g1 = [sa[0] + dx * (sl * 0.5 + gh), sa[1] + dz * (sl * 0.5 + gh)];
                        out.walls.push((sa, g0, wt));
                        out.walls.push((g1, sb, wt));
                        placed_segs.push((sa, g0));
                        placed_segs.push((g1, sb));
                    } else {
                        out.walls.push((sa, sb, wt));
                        placed_segs.push((sa, sb));
                    }
                }
            }
        }
    }

    out
}

/// M22/M23: Continuous arc-length span along a vehicular road bordering a zone polygon!
#[derive(Clone, Debug)]
struct RoadFrontageSpan {
    road_idx: usize,
    side: f32, // -1.0 or +1.0: inward normal = [-tang[1] * side, tang[0] * side] points INTO `zone_poly`
    s0: f32,
    s1: f32,
    avg_in_n: [f32; 2],
}

/// Find every vehicular road arc bordering `zone_poly` so storefronts and street-facing residential
/// rows march directly along the smooth curved road spline instead of a rigid straight Cartesian chord!
fn find_bordering_curved_road_spans(
    zone_poly: &[[f32; 2]],
    solved: &crate::wfc_solver::SolvedScene,
) -> Vec<RoadFrontageSpan> {
    let mut spans: Vec<RoadFrontageSpan> = Vec::new();
    if zone_poly.len() < 3 {
        return spans;
    }
    let water_polys: Vec<&[[f32; 2]]> = solved
        .road_network
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| cz.pts.as_slice())
        .collect();

    for (ri, r) in solved.road_network.roads.iter().enumerate() {
        if r.is_pavement_band || r.pts.len() < 2 || r.total_len < 7.5 {
            continue;
        }
        let sw_edge = r.half_w + r.sidewalk_w;
        let step = 1.0f32;
        let n_steps = ((r.total_len / step).ceil() as usize).max(2);

        for &side in &[-1.0f32, 1.0f32] {
            let mut active: Vec<(f32, [f32; 2])> = Vec::new();
            for k in 0..=n_steps {
                let s = (k as f32 * step).min(r.total_len);
                let (p, t) = crate::road_solver::point_at_dist(&r.pts, &r.dists, s);
                let in_n = [-t[1] * side, t[0] * side];
                let q1 = [p[0] + in_n[0] * (sw_edge + 1.8), p[1] + in_n[1] * (sw_edge + 1.8)];
                let q2 = [p[0] + in_n[0] * (sw_edge + 5.2), p[1] + in_n[1] * (sw_edge + 5.2)];
                let q3 = [p[0] + in_n[0] * (sw_edge + 8.5), p[1] + in_n[1] * (sw_edge + 8.5)];
                let in_zone = point_in_poly(q1[0], q1[1], zone_poly)
                    || point_in_poly(q2[0], q2[1], zone_poly)
                    || point_in_poly(q3[0], q3[1], zone_poly);
                if !in_zone {
                    continue;
                }
                if water_polys.iter().any(|wp| point_in_poly(q2[0], q2[1], wp)) {
                    continue;
                }
                let hits_other_road = solved.road_network.roads.iter().enumerate().any(|(oi, or)| {
                    if oi == ri || or.is_pavement_band {
                        return false;
                    }
                    let thr = or.half_w + or.sidewalk_w + 0.2;
                    (1..or.pts.len()).any(|m| {
                        pt_seg_dist(q1[0], q1[1], or.pts[m - 1][0], or.pts[m - 1][1], or.pts[m][0], or.pts[m][1]) < thr
                    })
                });
                if !hits_other_road {
                    active.push((s, in_n));
                }
            }
            if active.is_empty() {
                continue;
            }
            let mut cur_s0 = active[0].0;
            let mut cur_s1 = active[0].0;
            let mut sum_n = active[0].1;
            for &(s, n) in &active[1..] {
                if s - cur_s1 <= 2.6 {
                    cur_s1 = s;
                    sum_n[0] += n[0];
                    sum_n[1] += n[1];
                } else {
                    if cur_s1 - cur_s0 >= 7.5 {
                        let nl = sum_n[0].hypot(sum_n[1]).max(1e-4);
                        spans.push(RoadFrontageSpan {
                            road_idx: ri,
                            side,
                            s0: cur_s0,
                            s1: cur_s1,
                            avg_in_n: [sum_n[0] / nl, sum_n[1] / nl],
                        });
                    }
                    cur_s0 = s;
                    cur_s1 = s;
                    sum_n = n;
                }
            }
            if cur_s1 - cur_s0 >= 7.5 {
                let nl = sum_n[0].hypot(sum_n[1]).max(1e-4);
                spans.push(RoadFrontageSpan {
                    road_idx: ri,
                    side,
                    s0: cur_s0,
                    s1: cur_s1,
                    avg_in_n: [sum_n[0] / nl, sum_n[1] / nl],
                });
            }
        }
    }

    spans.sort_by(|a, b| (b.s1 - b.s0).partial_cmp(&(a.s1 - a.s0)).unwrap_or(std::cmp::Ordering::Equal));
    spans
}

/// M22/M23: Place ANY street-facing building directly along curved road `road_idx` at arc-length `s_mid`
/// and setback `target_setback` (0.06m = flush storefront/terrace; 3.5..5.0m = curved set-back residential!).
/// Automatically enforces concave front-corner clearance, Regime A/B elastic party-wall pivot on flush rows,
/// and Regime C automatic pullback on severe road bends (`> 28°`)!
/// Returns `(obb, angle, wedged, eff_s_mid)`.
fn snap_building_to_curved_road(
    road_idx: usize,
    side: f32,
    s_mid: f32,
    bw: f32,
    bd: f32,
    target_setback: f32,
    elastic_prev: Option<&Obb2D>,
    solved: &crate::wfc_solver::SolvedScene,
) -> (Obb2D, f32, bool, f32) {
    let r = &solved.road_network.roads[road_idx];
    let sw_edge = r.half_w + r.sidewalk_w;
    let is_flush = target_setback <= 0.65;

    let build_at_s = |s_val: f32, extra_pullback: f32| -> (Obb2D, f32, [f32; 2], [f32; 2], [f32; 2]) {
        let sc = s_val.clamp(0.0, r.total_len);
        let (p, tang) = crate::road_solver::point_at_dist(&r.pts, &r.dists, sc);
        let in_n = [-tang[1] * side, tang[0] * side];
        let out_n = [-in_n[0], -in_n[1]];
        let ang = out_n[0].atan2(out_n[1]);
        let ux = [ang.cos(), -ang.sin()];
        let uz = [ang.sin(), ang.cos()];
        let eff_sb = target_setback.max(0.06) + extra_pullback;
        let mut cx = p[0] + in_n[0] * (sw_edge + eff_sb + bd * 0.5);
        let mut cz = p[1] + in_n[1] * (sw_edge + eff_sb + bd * 0.5);
        let min_allowed_d = sw_edge + eff_sb.min(0.06).max(0.04) + (eff_sb - 0.06).max(0.0) * 0.85;
        let mut min_corner_d = f32::INFINITY;
        for &csgn in &[-1.0f32, 1.0f32] {
            let fx = cx + ux[0] * (csgn * bw * 0.5) + uz[0] * (bd * 0.5);
            let fz = cz + ux[1] * (csgn * bw * 0.5) + uz[1] * (bd * 0.5);
            for k in 1..r.pts.len() {
                let d = pt_seg_dist(fx, fz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]);
                if d < min_corner_d {
                    min_corner_d = d;
                }
            }
        }
        if min_corner_d < min_allowed_d {
            let push = (min_allowed_d - min_corner_d).min(2.2);
            cx += in_n[0] * push;
            cz += in_n[1] * push;
        }
        (Obb2D::from_center_axes(cx, cz, bw, bd, ux, uz), ang, ux, uz, tang)
    };

    let (_, ta) = crate::road_solver::point_at_dist(&r.pts, &r.dists, (s_mid - bw * 0.55).clamp(0.0, r.total_len));
    let (_, tb) = crate::road_solver::point_at_dist(&r.pts, &r.dists, (s_mid + bw * 0.55).clamp(0.0, r.total_len));
    let local_turn_deg = (ta[0] * tb[0] + ta[1] * tb[1]).clamp(-1.0, 1.0).acos().to_degrees();

    // REGIME C — Severe road corner (> 28°): pull cleanly back `+2.4m` instead of forcing adherence!
    if local_turn_deg > 28.0 {
        let (obb, ang, _, _, _) = build_at_s(s_mid, 2.4);
        return (obb, ang, false, s_mid);
    }

    let (obb, ang, ux, uz, tang) = build_at_s(s_mid, 0.0);

    // REGIME A & B — Elastic neighbor pivot for flush parades (handles BOTH convex & concave curves!)
    if is_flush {
        if let Some(prev) = elastic_prev {
            let d_theta = (prev.uz[0] * uz[0] + prev.uz[1] * uz[1]).clamp(-1.0, 1.0).acos().to_degrees();
            let dx_p = obb.cx - prev.cx;
            let dz_p = obb.cz - prev.cz;
            let m_sgn = if dx_p * ux[0] + dz_p * ux[1] >= 0.0 { 1.0f32 } else { -1.0 };
            let t_march = [ux[0] * m_sgn, ux[1] * m_sgn];
            let p_sgn = if prev.ux[0] * t_march[0] + prev.ux[1] * t_march[1] >= 0.0 { 1.0f32 } else { -1.0 };

            let p_front = [
                prev.cx + prev.ux[0] * (p_sgn * prev.hw) + prev.uz[0] * prev.hd,
                prev.cz + prev.ux[1] * (p_sgn * prev.hw) + prev.uz[1] * prev.hd,
            ];
            let p_rear = [
                prev.cx + prev.ux[0] * (p_sgn * prev.hw) - prev.uz[0] * prev.hd,
                prev.cz + prev.ux[1] * (p_sgn * prev.hw) - prev.uz[1] * prev.hd,
            ];
            let c_front = [
                obb.cx - t_march[0] * (bw * 0.5) + uz[0] * (bd * 0.5),
                obb.cz - t_march[1] * (bw * 0.5) + uz[1] * (bd * 0.5),
            ];
            let c_rear = [
                obb.cx - t_march[0] * (bw * 0.5) - uz[0] * (bd * 0.5),
                obb.cz - t_march[1] * (bw * 0.5) - uz[1] * (bd * 0.5),
            ];
            let gap_f = (c_front[0] - p_front[0]) * t_march[0] + (c_front[1] - p_front[1]) * t_march[1];
            let gap_r = (c_rear[0] - p_rear[0]) * t_march[0] + (c_rear[1] - p_rear[1]) * t_march[1];
            let min_g = gap_f.min(gap_r);
            let spread = (gap_f - gap_r).abs();
            let s_dir = if t_march[0] * tang[0] + t_march[1] * tang[1] >= 0.0 { 1.0f32 } else { -1.0 };

            if d_theta <= 16.0 && spread <= 2.05 {
                let target_pinch = if spread < 0.08 { 0.02 } else { 0.16 };
                let shift = (target_pinch - min_g).clamp(-1.8, 2.2);
                let s2 = (s_mid + s_dir * shift).clamp(0.0, r.total_len);
                let (obb2, ang2, _, _, _) = build_at_s(s2, 0.0);
                return (obb2, ang2, true, s2);
            } else {
                let shift = (0.55 - min_g).clamp(0.0, 2.8);
                let s2 = (s_mid + s_dir * shift).clamp(0.0, r.total_len);
                let (obb2, ang2, _, _, _) = build_at_s(s2, 0.0);
                return (obb2, ang2, false, s2);
            }
        }
    }

    (obb, ang, is_flush, s_mid)
}

/// M22: Universal Curved-Road Flush Frontage, Elastic Party-Wall Pivot & Severe-Corner Pullback!
/// - Aligns flush street-facing buildings 0.0m flush to the nearest curved vehicular road sidewalk back-edge.
/// - Handles BOTH convex bends (front corners pinch tight to ~0.16m, rear opens up to ~1.95m -> sealed by PartyWallWedge)
///   AND concave bends (rear corners pinch tight to ~0.16m, front opens up to ~1.95m -> sealed by PartyWallWedge).
/// - On severe street bends (`local_turn_deg > 28°` or tight road junction apex), pulls the building cleanly
///   back (`+2.4m`) into the plot rather than trying to force adherence!
fn snap_flush_building_to_sidewalk(
    nom_cx: f32,
    nom_cz: f32,
    bw: f32,
    bd: f32,
    nom_angle: f32,
    prev_flush: Option<&Obb2D>,
    solved: &crate::wfc_solver::SolvedScene,
) -> (Obb2D, f32, bool) {
    let nom_ux = [nom_angle.cos(), -nom_angle.sin()];
    let nom_uz = [nom_angle.sin(), nom_angle.cos()];
    let nom_obb = Obb2D::from_center_axes(nom_cx, nom_cz, bw, bd, nom_ux, nom_uz);
    let f_nom = [nom_cx + nom_uz[0] * (bd * 0.5), nom_cz + nom_uz[1] * (bd * 0.5)];

    // Find closest vehicular road facing our nominal front wall (generous reach for sweeping curves!)
    let mut best_road: Option<(usize, f32, [f32; 2], f32, f32)> = None;
    for (ri, r) in solved.road_network.roads.iter().enumerate() {
        if r.is_pavement_band || r.pts.len() < 2 {
            continue;
        }
        let sw_edge = r.half_w + r.sidewalk_w;
        let mut bd_cl = f32::INFINITY;
        let mut bq = f_nom;
        let mut bd_along = 0.0f32;
        for k in 1..r.pts.len() {
            let a = r.pts[k - 1];
            let b = r.pts[k];
            let dx = b[0] - a[0];
            let dz = b[1] - a[1];
            let l2 = dx * dx + dz * dz;
            if l2 < 1e-6 {
                continue;
            }
            let t = (((f_nom[0] - a[0]) * dx + (f_nom[1] - a[1]) * dz) / l2).clamp(0.0, 1.0);
            let q = [a[0] + dx * t, a[1] + dz * t];
            let d = (f_nom[0] - q[0]).hypot(f_nom[1] - q[1]);
            if d < bd_cl {
                bd_cl = d;
                bq = q;
                bd_along = r.dists[k - 1] + (r.dists[k] - r.dists[k - 1]) * t;
            }
        }
        if bd_cl < sw_edge - 1.5 || bd_cl > sw_edge + 12.0 {
            continue;
        }
        let vx = f_nom[0] - bq[0];
        let vz = f_nom[1] - bq[1];
        let vl = vx.hypot(vz).max(1e-4);
        let in_v = [vx / vl, vz / vl];
        // Must face toward this road (accept up to ~75° sweeping bend from chord!)
        if in_v[0] * nom_uz[0] + in_v[1] * nom_uz[1] > -0.25 {
            continue;
        }
        let score = (bd_cl - sw_edge).abs();
        if best_road.map(|(_, bs, _, _, _)| score < bs).unwrap_or(true) {
            best_road = Some((ri, score, bq, bd_along, sw_edge));
        }
    }

    let Some((ri, _, q0, d_hit, sw_edge)) = best_road else {
        return (nom_obb, nom_angle, true);
    };
    let r = &solved.road_network.roads[ri];

    // Measure local road curvature across this building's frontage span `±bw * 0.55`
    let (_, ta) = crate::road_solver::point_at_dist(&r.pts, &r.dists, (d_hit - bw * 0.55).clamp(0.0, r.total_len));
    let (_, tb) = crate::road_solver::point_at_dist(&r.pts, &r.dists, (d_hit + bw * 0.55).clamp(0.0, r.total_len));
    let local_turn_deg = (ta[0] * tb[0] + ta[1] * tb[1]).clamp(-1.0, 1.0).acos().to_degrees();

    // REGIME C — Severe Road Bend (> 28° sharp curve/hairpin): pull cleanly back instead of forcing adherence!
    if local_turn_deg > 28.0 {
        let back_cx = nom_cx - nom_uz[0] * 2.4;
        let back_cz = nom_cz - nom_uz[1] * 2.4;
        return (
            Obb2D::from_center_axes(back_cx, back_cz, bw, bd, nom_ux, nom_uz),
            nom_angle,
            false,
        );
    }

    // Helper: project a world front point onto road `r` and build a 0.05m flush OBB aligned tangent to `r`!
    let make_flush_at = |fp: [f32; 2]| -> (Obb2D, f32, [f32; 2], [f32; 2]) {
        let mut bd_cl = f32::INFINITY;
        let mut bq = q0;
        let mut b_tang = [1.0f32, 0.0];
        for k in 1..r.pts.len() {
            let a = r.pts[k - 1];
            let b = r.pts[k];
            let dx = b[0] - a[0];
            let dz = b[1] - a[1];
            let l2 = dx * dx + dz * dz;
            if l2 < 1e-6 {
                continue;
            }
            let t = (((fp[0] - a[0]) * dx + (fp[1] - a[1]) * dz) / l2).clamp(0.0, 1.0);
            let q = [a[0] + dx * t, a[1] + dz * t];
            let d = (fp[0] - q[0]).hypot(fp[1] - q[1]);
            if d < bd_cl {
                bd_cl = d;
                bq = q;
                let l = l2.sqrt();
                b_tang = [dx / l, dz / l];
            }
        }
        // Inward normal perpendicular to road tangent pointing into the building plot
        let mut in_n = [-b_tang[1], b_tang[0]];
        if (fp[0] - bq[0]) * in_n[0] + (fp[1] - bq[1]) * in_n[1] < 0.0 {
            in_n = [-in_n[0], -in_n[1]];
        }
        let out_n = [-in_n[0], -in_n[1]];
        let ang = out_n[0].atan2(out_n[1]);
        let ux = [ang.cos(), -ang.sin()];
        let uz = [ang.sin(), ang.cos()];
        let mut cx = bq[0] + in_n[0] * (sw_edge + 0.06 + bd * 0.5);
        let mut cz = bq[1] + in_n[1] * (sw_edge + 0.06 + bd * 0.5);
        // On concave street bends, ensure neither front corner dips onto the curved sidewalk!
        let mut min_corner_d = f32::INFINITY;
        for sgn in [-1.0f32, 1.0f32] {
            let fx = cx + ux[0] * (sgn * bw * 0.5) + uz[0] * (bd * 0.5);
            let fz = cz + ux[1] * (sgn * bw * 0.5) + uz[1] * (bd * 0.5);
            for k in 1..r.pts.len() {
                let d = pt_seg_dist(fx, fz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]);
                if d < min_corner_d {
                    min_corner_d = d;
                }
            }
        }
        if min_corner_d < sw_edge + 0.04 {
            let push = (sw_edge + 0.04 - min_corner_d).min(1.6);
            cx += in_n[0] * push;
            cz += in_n[1] * push;
        }
        (Obb2D::from_center_axes(cx, cz, bw, bd, ux, uz), ang, ux, uz)
    };

    let (mut obb, mut ang, ux, uz) = make_flush_at(f_nom);

    // REGIME A & B — Elastic Neighbor Pivot (handles BOTH convex & concave bends cleanly!)
    if let Some(prev) = prev_flush {
        let d_theta = (prev.uz[0] * uz[0] + prev.uz[1] * uz[1]).clamp(-1.0, 1.0).acos().to_degrees();
        let dx_p = obb.cx - prev.cx;
        let dz_p = obb.cz - prev.cz;
        let m_sgn = if dx_p * ux[0] + dz_p * ux[1] >= 0.0 { 1.0f32 } else { -1.0 };
        let t_march = [ux[0] * m_sgn, ux[1] * m_sgn];
        let p_sgn = if prev.ux[0] * t_march[0] + prev.ux[1] * t_march[1] >= 0.0 { 1.0f32 } else { -1.0 };

        // Leading corners of `prev` vs trailing corners of candidate
        let p_front = [
            prev.cx + prev.ux[0] * (p_sgn * prev.hw) + prev.uz[0] * prev.hd,
            prev.cz + prev.ux[1] * (p_sgn * prev.hw) + prev.uz[1] * prev.hd,
        ];
        let p_rear = [
            prev.cx + prev.ux[0] * (p_sgn * prev.hw) - prev.uz[0] * prev.hd,
            prev.cz + prev.ux[1] * (p_sgn * prev.hw) - prev.uz[1] * prev.hd,
        ];
        let c_front = [
            obb.cx - t_march[0] * (bw * 0.5) + uz[0] * (bd * 0.5),
            obb.cz - t_march[1] * (bw * 0.5) + uz[1] * (bd * 0.5),
        ];
        let c_rear = [
            obb.cx - t_march[0] * (bw * 0.5) - uz[0] * (bd * 0.5),
            obb.cz - t_march[1] * (bw * 0.5) - uz[1] * (bd * 0.5),
        ];
        let gap_f = (c_front[0] - p_front[0]) * t_march[0] + (c_front[1] - p_front[1]) * t_march[1];
        let gap_r = (c_rear[0] - p_rear[0]) * t_march[0] + (c_rear[1] - p_rear[1]) * t_march[1];
        let min_g = gap_f.min(gap_r);
        let spread = (gap_f - gap_r).abs();

        if d_theta <= 14.5 && spread <= 1.85 {
            // REGIME A: Elastic masonry party-wall pinch (`0.16m` tight corner -> `0.16 + spread <= 2.0m` wide corner)!
            let target_pinch = if spread < 0.08 { 0.02 } else { 0.16 };
            let shift = (target_pinch - min_g).clamp(-1.8, 2.2);
            let shifted_fp = [
                obb.cx + t_march[0] * shift + uz[0] * (bd * 0.5),
                obb.cz + t_march[1] * shift + uz[1] * (bd * 0.5),
            ];
            let (obb2, ang2, _, _) = make_flush_at(shifted_fp);
            obb = obb2;
            ang = ang2;
            return (obb, ang, true);
        } else {
            // REGIME B: Moderate bend (> 14.5° or spread > 1.85m) -> clean stepped break (no oversized wedge!)
            let shift = (0.55 - min_g).clamp(0.0, 2.8);
            let shifted_fp = [
                obb.cx + t_march[0] * shift + uz[0] * (bd * 0.5),
                obb.cz + t_march[1] * shift + uz[1] * (bd * 0.5),
            ];
            let (obb2, ang2, _, _) = make_flush_at(shifted_fp);
            return (obb2, ang2, false);
        }
    }

    (obb, ang, true)
}
