use serde::{Deserialize, Serialize};
use std::collections::BTreeMap;

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct Scene {
    #[serde(default)]
    pub name: String,
    #[serde(default)]
    pub cells: BTreeMap<String, CellData>,
    #[serde(default)]
    pub strokes: Vec<Stroke>,
    #[serde(default)]
    pub walls: Vec<WallStroke>,
    #[serde(default)]
    pub props: Vec<PlacedProp>,
    #[serde(default)]
    pub markers: Vec<Marker>,
    #[serde(default)]
    pub districts: Vec<District>,
    #[serde(default)]
    pub transforms: BTreeMap<String, BuildingTransform>,
    #[serde(rename = "terrainNodes", default)]
    pub terrain_nodes: Vec<TerrainNode>,
    #[serde(rename = "suppressedAutoProps", default)]
    pub suppressed_auto_props: Vec<[f32; 2]>,
    #[serde(rename = "suppressedAutoWalls", default)]
    pub suppressed_auto_walls: Vec<[f32; 4]>,
    /// Global procedural WFC seed offset (0 = default deterministic layout; incremented by Re-Roll All / Re-Roll Urban Props)
    #[serde(default)]
    pub seed: u32,
    /// Per-building WFC seed offsets (incremented by per-building Regen / Re-Roll buttons)
    #[serde(rename = "buildingSeeds", default)]
    pub building_seeds: BTreeMap<String, u32>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct TerrainNode {
    pub uid: String,
    pub kind: String, // "hill" | "divot" | "plateau"
    pub x: f32,
    pub z: f32,
    pub radius: f32,
    pub height: f32,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CellData {
    #[serde(rename = "buildingId")]
    pub building_id: String,
    #[serde(rename = "type")]
    pub btype: String,
    #[serde(default)]
    pub floors: Option<u32>,
    #[serde(rename = "roomOverride", default)]
    pub room_override: Option<String>,
    #[serde(rename = "floorOverride", default)]
    pub floor_override: Option<String>,
    #[serde(default)]
    pub cladding: Option<String>,
    #[serde(default)]
    pub paint: Option<String>,
    #[serde(default)]
    pub trim: Option<String>,
    #[serde(default)]
    pub roof: Option<String>,
    #[serde(rename = "signText", default)]
    pub sign_text: Option<String>,
    #[serde(rename = "signTone", default)]
    pub sign_tone: Option<String>,
    #[serde(rename = "doorOverrides", default)]
    pub door_overrides: Option<BTreeMap<String, String>>,
}

#[derive(Debug, Clone, Copy, Serialize, Deserialize, Default)]
pub struct Pt2 {
    pub x: f32,
    pub z: f32,
}

#[derive(Debug, Clone, Copy, Serialize, Deserialize)]
pub struct BezierNode {
    pub x: f32,
    pub z: f32,
    #[serde(rename = "in", default)]
    pub in_h: Option<Pt2>,
    #[serde(rename = "out", default)]
    pub out_h: Option<Pt2>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Stroke {
    pub uid: String,
    pub kind: String, // "poly" | "bezier"
    #[serde(default)]
    pub closed: bool,
    #[serde(rename = "groundType")]
    pub ground_type: String,
    #[serde(default)]
    pub width: Option<f32>,
    #[serde(default)]
    pub points: Option<Vec<Pt2>>,
    #[serde(default)]
    pub nodes: Option<Vec<BezierNode>>,
    #[serde(rename = "noAutoWfc", default)]
    pub no_auto_wfc: bool,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct WallStroke {
    pub uid: String,
    pub kind: String, // "poly" | "bezier"
    #[serde(rename = "wallType")]
    pub wall_type: String,
    #[serde(default)]
    pub points: Option<Vec<Pt2>>,
    #[serde(default)]
    pub nodes: Option<Vec<BezierNode>>,
    #[serde(rename = "panelWidth", default)]
    pub panel_width: Option<f32>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct PlacedProp {
    pub uid: String,
    pub source: String,
    #[serde(rename = "assetId")]
    pub asset_id: String,
    #[serde(default)]
    pub title: String,
    pub x: f32,
    #[serde(default)]
    pub y: f32,
    pub z: f32,
    #[serde(default)]
    pub angle: f32,
    #[serde(default = "default_one")]
    pub scale: f32,
    #[serde(default = "default_bounds")]
    pub bounds: [f32; 3],
}

impl PlacedProp {
    /// A kerb, raised landing or loading apron can sit above the road crown.
    pub fn ground_fixture(&self) -> bool {
        self.y.abs() <= 0.30
    }

    pub fn datum(&self, terrain: &crate::terrain::TerrainField, net: &crate::road_solver::RoadNetwork) -> f32 {
        if self.y.abs() > 0.001 {
            terrain.height(self.x, self.z) + self.y
        } else {
            terrain.surface(net, self.x, self.z)
        }
    }
}

fn default_one() -> f32 {
    1.0
}
fn default_bounds() -> [f32; 3] {
    [1.2, 1.2, 1.2]
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Marker {
    pub uid: String,
    pub kind: String,
    pub x: f32,
    pub z: f32,
    #[serde(default)]
    pub label: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct DistrictZoneMeta {
    pub zone_type: String,
    pub layout: String,
    pub min_scale: f32,
    pub max_scale: f32,
    pub density: f32,
    #[serde(default)]
    pub setback_m: Option<f32>,
    #[serde(default)]
    pub target_count: usize,
    #[serde(default = "default_true")]
    pub carve_yards: bool,
    #[serde(default = "default_true")]
    pub inner_walls: bool,
    #[serde(default)]
    pub seed: u32,
    #[serde(default)]
    pub generated_bids: Vec<String>,
    #[serde(default)]
    pub generated_stroke_uids: Vec<String>,
    #[serde(default)]
    pub generated_wall_uids: Vec<String>,
}

fn default_true() -> bool {
    true
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct District {
    pub id: String,
    #[serde(default)]
    pub code: String,
    pub name: String,
    #[serde(default)]
    pub sub: String,
    #[serde(default)]
    pub color: String,
    #[serde(default)]
    pub points: Vec<Pt2>,
    #[serde(default)]
    pub zone_meta: Option<DistrictZoneMeta>,
}

#[derive(Debug, Clone, Copy, Serialize, Deserialize, Default)]
pub struct BuildingTransform {
    #[serde(default)]
    pub angle: f32,
    #[serde(default)]
    pub ox: f32,
    #[serde(default)]
    pub oy: f32,
    #[serde(default)]
    pub oz: f32,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Selection {
    Building {
        building_id: String,
        cell_key: String,
        gx: i32,
        gz: i32,
    },
    Prop {
        uid: String,
    },
    Marker {
        uid: String,
    },
    Wall {
        uid: String,
    },
    Stroke {
        uid: String,
    },
    District {
        id: String,
    },
    TerrainNode {
        uid: String,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Tool {
    Select,
    Build,
    ZoneFill,
    Rooms,
    Walls,
    Doors,
    Pen,
    Terrain,
    Asset,
    Erase,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LayoutMode {
    Split,
    Only2D,
    Only3D,
}

pub fn key_of(gx: i32, gz: i32) -> String {
    format!("{},{}", gx, gz)
}

pub fn parse_key(k: &str) -> Option<(i32, i32)> {
    let (a, b) = k.split_once(',')?;
    Some((a.parse().ok()?, b.parse().ok()?))
}
