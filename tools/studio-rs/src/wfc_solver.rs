use crate::catalogue::{building_spec, BuildingSpec, CELL_SIZE};
use crate::footprint::{FLOOR, SHELL, MIN_GAP, Rect};
use glam::{vec2, Vec2};
use crate::model::{key_of, parse_key, BuildingTransform, CellData, Scene};
use crate::road_solver::{pt_seg_dist, solve_road_network, RoadNetwork};
use crate::terrain::TerrainField;
use crate::urban_wfc::{solve_urban_context, UrbanContext};
use std::collections::{BTreeMap, HashMap, HashSet, VecDeque};

#[derive(Debug, Clone, Copy)]
pub struct Dir {
    pub name: &'static str,
    pub dx: i32,
    pub dz: i32,
}

pub const DIRS: [Dir; 4] = [
    Dir { name: "N", dx: 0, dz: -1 },
    Dir { name: "E", dx: 1, dz: 0 },
    Dir { name: "S", dx: 0, dz: 1 },
    Dir { name: "W", dx: -1, dz: 0 },
];

#[derive(Debug, Clone)]
pub struct SolvedCell {
    pub key: String,
    pub gx: i32,
    pub gz: i32,
    pub floors: u32,
    pub room_type: String,
    pub floor_override: Option<String>,
    pub door_overrides: BTreeMap<String, String>,
}

#[derive(Debug, Clone, Copy)]
pub struct Bounds2D {
    pub x0: f32,
    pub z0: f32,
    pub x1: f32,
    pub z1: f32,
    pub cx: f32,
    pub cz: f32,
    pub w: f32,
    pub d: f32,
}

#[derive(Debug, Clone, Copy)]
pub struct ResolvedXform {
    pub cx: f32,
    pub cz: f32,
    pub angle: f32,
    pub ox: f32,
    pub oz: f32,
}

#[derive(Debug, Clone)]
pub struct ExtEdge {
    pub gx: i32,
    pub gz: i32,
    pub floors: u32,
    pub dir: Dir,
    pub wx: f32,
    pub wz: f32,
    pub is_party: bool,
    pub touches_building: bool,
    pub neighbor_floors: u32,
    pub gangway_elev: f32,
    pub module: &'static str,
    pub has_door: bool,
    pub door_width: f32,
    pub has_awning: bool,
    pub has_balcony: bool,
    pub has_auto_porch: bool,
    pub has_canopy: bool,
    pub has_sign: bool,
    pub has_railing: bool,
    pub has_stairs: bool,
    pub has_gangway_door: bool,
}

#[derive(Debug, Clone)]
pub struct PartitionEdge {
    pub wx: f32,
    pub wz: f32,
    pub dir: Dir,
    pub has_door: bool,
    pub door_width: f32,
}

#[derive(Debug, Clone)]
pub struct ForecourtGeom {
    pub cx: f32,
    pub cz: f32,
    pub cw: f32,
    pub cd: f32,
    pub theta: f32,
    pub columns: Vec<[f32; 2]>,
    pub pumps: Vec<[f32; 2]>,
    pub island_w: f32,
    pub island_d: f32,
}

impl ForecourtGeom {
    // Local coordinates along and across the weighbridge.
    pub fn signals(&self) -> [[f32; 2]; 2] {
        let end = self.cw * 0.5 + 0.89;
        let shoulder = self.cd * 0.5 + 0.79;
        [[-end, -shoulder], [-end, shoulder]]
    }
}

#[derive(Debug, Clone)]
pub struct StructurePillar {
    pub wx: f32,
    pub wz: f32,
    pub grounded: bool,
}

#[derive(Debug, Clone)]
pub struct StructureInfo {
    pub kind: &'static str,
    pub elev_y: f32,
    pub pillars: Vec<StructurePillar>,
}

#[derive(Debug, Clone)]
pub struct BuildingStyle {
    pub cladding: String,
    pub paint: String,
    pub trim: String,
    pub roof: String,
    pub sign_text: String,
    pub sign_tone: String,
    pub story_height: f32,
    pub max_floors: u32,
}

#[derive(Debug, Clone)]
pub struct InteriorProp {
    pub source: &'static str,
    pub asset_id: &'static str,
    pub wx: f32,
    pub y: f32,
    pub wz: f32,
    pub angle: f32,
    pub scale: f32,
    pub bounds: [f32; 3],
    pub is_loot: bool,
    pub loot_tier: u8,
    pub room: String,
}

#[derive(Debug, Clone)]
pub struct RaiderRoute {
    pub name: String,
    pub archetype: &'static str, // "risk_run" | "stealth_loot"
    pub color: [u8; 3],
    pub waypoints: Vec<[f32; 2]>,
    pub stops: Vec<String>,
    pub total_dist_m: f32,
    pub militia_contacts: usize,
    pub min_horror_dist_m: f32,
}

#[derive(Debug, Clone)]
pub struct SolvedBuilding {
    /// Stable raid premises key shared by the room export and the mesh.
    pub site: Option<&'static str>,
    pub occupant: Option<&'static crate::rooms::Occupant>,
    pub id: String,
    pub base_id: String,
    pub spec: &'static BuildingSpec,
    pub style: BuildingStyle,
    pub seed: u32,
    pub cells: Vec<SolvedCell>,
    pub cell_keys: HashSet<String>,
    pub bounds: Bounds2D,
    pub world_bounds: Bounds2D,
    pub xform: ResolvedXform,
    pub street_dir: Dir,
    pub edges: Vec<ExtEdge>,
    pub partitions: Vec<PartitionEdge>,
    pub forecourt: Option<ForecourtGeom>,
    pub structure: Option<StructureInfo>,
    /// Rule-driven 3D interior furniture & tiered indoor loot containers (guaranteed door & aisle clear!)
    pub interior_props: Vec<InteriorProp>,
    pub upstairs: Vec<crate::upper::Bay>,
    pub windows: Vec<crate::rooms::windows::Bay>,
    /// Paths reserved for circulation through connected rooms, in world metres.
    pub aisle_segments: Vec<([f32; 2], [f32; 2])>,
    /// Building-local stairwell and its ascent direction.
    pub stairs: Option<Rect>,
    pub stair_plan: Option<crate::stairs::Plan>,
    /// Fitted plant selected once for both geometry and physics.
    pub workstation: Option<Rect>,
    /// Horizontal datum elevation of building ground floor (above uphill terrain)
    pub base_y: f32,
    /// Lowest surrounding terrain elevation under this building's footprint
    pub min_ground_y: f32,
}

/// M22: Tapered masonry party-wall infill wedge bridging two adjacent flush buildings around a subtle
/// convex or concave road bend (min gap <= 0.68m, max gap <= 2.15m), keeping both interiors
/// 100% orthogonal while forming one seamless curved British high-street / terrace facade & roofline!
#[derive(Debug, Clone)]
pub struct PartyWallWedge {
    /// 4 world-space XZ corners: [a_front, b_front, b_rear, a_rear]
    pub quad: [[f32; 2]; 4],
    pub base_y: f32,
    pub min_ground_y: f32,
    pub wall_height: f32,
    pub paint: String,
    pub cladding: String,
    pub is_slate_roof: bool,
    pub front_gap: f32,
    pub rear_gap: f32,
}

/// M22/M23: Flush flagstone sidewalk-to-plinth & alley-to-storefront paving apron closing any
/// curved-road arc crescent, party-wall wedge front, shopping-alley spandrel, or storefront setback strip!
#[derive(Debug, Clone)]
pub struct FlushShopApron {
    /// 4 world-space XZ corners: [bldg_edge_0, bldg_edge_1, sw_1, sw_0]
    pub quad: [[f32; 2]; 4],
    pub height: f32,
    pub skirt_right: bool,
    pub skirt_left: bool,
}

#[derive(Debug, Clone, Default)]
pub struct SolvedScene {
    pub highcross: bool,
    pub blackpine: bool,
    pub buildings: Vec<SolvedBuilding>,
    pub road_network: RoadNetwork,
    pub urban: UrbanContext,
    pub terrain: TerrainField,
    pub contours: Vec<([f32; 2], [f32; 2], bool)>,
    pub raider_routes: Vec<RaiderRoute>,
    /// M22: Tapered masonry party-wall wedges bridging curved flush shopfronts & terraces!
    pub party_wedges: Vec<PartyWallWedge>,
    /// M22: Seamless flagstone sidewalk aprons welding flush street facades to curved pavements!
    pub flush_aprons: Vec<FlushShopApron>,
}

pub fn local_to_world_xf(xf: &ResolvedXform, lx: f32, lz: f32) -> [f32; 2] {
    if xf.angle.abs() < 1e-6 && xf.ox.abs() < 1e-6 && xf.oz.abs() < 1e-6 {
        return [lx, lz];
    }
    let dx = lx - xf.cx;
    let dz = lz - xf.cz;
    let cs = xf.angle.cos();
    let sn = xf.angle.sin();
    [xf.cx + xf.ox + dx * cs + dz * sn, xf.cz + xf.oz - dx * sn + dz * cs]
}

pub fn world_to_local_xf(xf: &ResolvedXform, wx: f32, wz: f32) -> [f32; 2] {
    if xf.angle.abs() < 1e-6 && xf.ox.abs() < 1e-6 && xf.oz.abs() < 1e-6 {
        return [wx, wz];
    }
    let dx = wx - (xf.cx + xf.ox);
    let dz = wz - (xf.cz + xf.oz);
    let cs = xf.angle.cos();
    let sn = xf.angle.sin();
    [xf.cx + dx * cs - dz * sn, xf.cz + dx * sn + dz * cs]
}

impl SolvedBuilding {
    /// The unexpanded floor plate with world axes. Use the enclosing
    /// world_bounds only for broad-phase tests on a diagonal parcel.
    pub fn footprint(&self) -> Rect {
        let b = self.bounds;
        let centre = local_to_world_xf(&self.xform, b.cx, b.cz);
        Rect::new(Vec2::from_array(centre), self.xform.angle, vec2(b.w, b.d) * 0.5)
    }
}

pub fn hash_str(s: &str) -> u32 {
    let mut h: u32 = 2166136261;
    for b in s.bytes() {
        h ^= b as u32;
        h = h.wrapping_mul(16777619);
    }
    h
}

pub fn hash_int(n: i32) -> u32 {
    let mut x = (n as u32) ^ 0x9e3779b9;
    x = (x ^ (x >> 16)).wrapping_mul(0x7feb352d);
    x = (x ^ (x >> 15)).wrapping_mul(0x846ca68b);
    x ^ (x >> 16)
}

#[derive(Clone, Copy)]
struct ClearSeg {
    ax: f32,
    az: f32,
    bx: f32,
    bz: f32,
    req: f32,
}

fn build_sidewalk_segs(net: &RoadNetwork, setback: f32) -> Vec<ClearSeg> {
    let mut segs = Vec::new();
    for r in &net.roads {
        if r.is_pavement_band {
            continue;
        }
        let req = r.half_w + r.sidewalk_w + setback;
        for i in 1..r.pts.len() {
            segs.push(ClearSeg {
                ax: r.pts[i - 1][0],
                az: r.pts[i - 1][1],
                bx: r.pts[i][0],
                bz: r.pts[i][1],
                req,
            });
        }
    }
    segs
}

fn road_score_at(wx: f32, wz: f32, wdx: f32, wdz: f32, net: &RoadNetwork) -> f32 {
    let mut best = 0.0f32;
    for r in &net.roads {
        if r.is_pavement_band {
            continue;
        }
        for i in 1..r.pts.len() {
            let a = r.pts[i - 1];
            let b = r.pts[i];
            let vx = b[0] - a[0];
            let vz = b[1] - a[1];
            let l2 = vx * vx + vz * vz;
            let t = if l2 > 1e-6 {
                (((wx - a[0]) * vx + (wz - a[1]) * vz) / l2).clamp(0.0, 1.0)
            } else {
                0.0
            };
            let qx = a[0] + vx * t;
            let qz = a[1] + vz * t;
            let dx = qx - wx;
            let dz = qz - wz;
            let dist = dx.hypot(dz);
            if dist > 26.0 || dist < 1e-4 {
                continue;
            }
            let dot = (dx * wdx + dz * wdz) / dist;
            if dot <= 0.15 {
                continue;
            }
            let w_road = if r.is_tarmac { 1.35 } else { 0.85 };
            let sc = w_road * dot / ((dist - r.half_w).max(1.0) + 1.5);
            if sc > best {
                best = sc;
            }
        }
    }
    best
}

pub fn contour_snap_to_road(b: &SolvedBuilding, net: &RoadNetwork) -> BuildingTransform {
    let segs = build_sidewalk_segs(net, 0.35);
    if segs.is_empty() {
        return BuildingTransform::default();
    }
    let wb = b.world_bounds;
    let mut best_d = f32::INFINITY;
    let mut best_seg: Option<ClearSeg> = None;
    let mut best_proj = [wb.cx, wb.cz];
    for &seg in &segs {
        let vx = seg.bx - seg.ax;
        let vz = seg.bz - seg.az;
        let l2 = vx * vx + vz * vz;
        let t = if l2 > 1e-6 {
            (((wb.cx - seg.ax) * vx + (wb.cz - seg.az) * vz) / l2).clamp(0.0, 1.0)
        } else {
            0.0
        };
        let qx = seg.ax + vx * t;
        let qz = seg.az + vz * t;
        let d = (wb.cx - qx).hypot(wb.cz - qz);
        if d < best_d {
            best_d = d;
            best_seg = Some(seg);
            best_proj = [qx, qz];
        }
    }
    let Some(seg) = best_seg else {
        return BuildingTransform::default();
    };
    let wider_x = b.bounds.w >= b.bounds.d;
    let mut ang = (-(seg.bz - seg.az)).atan2(seg.bx - seg.ax)
        + if wider_x { 0.0 } else { std::f32::consts::FRAC_PI_2 };
    while ang > std::f32::consts::FRAC_PI_2 {
        ang -= std::f32::consts::PI;
    }
    while ang < -std::f32::consts::FRAC_PI_2 {
        ang += std::f32::consts::PI;
    }
    let mut rx = wb.cx - best_proj[0];
    let mut rz = wb.cz - best_proj[1];
    let rl = rx.hypot(rz).max(1e-5);
    rx /= rl;
    rz /= rl;
    let half_depth = (if wider_x { b.bounds.d } else { b.bounds.w }) * 0.5;
    let target_dist = seg.req + half_depth;
    let ox = best_proj[0] + rx * target_dist - b.bounds.cx;
    let oz = best_proj[1] + rz * target_dist - b.bounds.cz;
    BuildingTransform {
        angle: (ang * 10000.0).round() / 10000.0,
        ox: (ox * 100.0).round() / 100.0,
        oy: 0.0,
        oz: (oz * 100.0).round() / 100.0,
    }
}

pub const SIDEWALK_CLEARANCE: f32 = 0.35;

pub fn solve_scene(scene: &Scene) -> SolvedScene {
    let mut road_network = solve_road_network(&scene.strokes);
    let sw_segs = build_sidewalk_segs(&road_network, SIDEWALK_CLEARANCE);

    // 1. Group cells by buildingId and split into connected components
    let mut by_bid: BTreeMap<String, Vec<(String, i32, i32, CellData)>> = BTreeMap::new();
    for (k, cd) in &scene.cells {
        if let Some((gx, gz)) = parse_key(k) {
            by_bid
                .entry(cd.building_id.clone())
                .or_default()
                .push((k.clone(), gx, gz, cd.clone()));
        }
    }

    struct RawBuilding {
        id: String,
        base_id: String,
        spec: &'static BuildingSpec,
        cells: Vec<(String, i32, i32, CellData)>,
        bounds: Bounds2D,
        xf: ResolvedXform,
        fc_dir: Option<Dir>,
    }

    let mut raw_list: Vec<RawBuilding> = Vec::new();
    for (bid, list) in by_bid {
        let mut remaining: HashMap<(i32, i32), (String, CellData)> = HashMap::new();
        for (k, gx, gz, cd) in list {
            remaining.insert((gx, gz), (k, cd));
        }
        let mut comp_idx = 0usize;
        while let Some(&start_coord) = remaining.keys().min() {
            let mut q = VecDeque::new();
            let mut comp = Vec::new();
            if let Some((k, cd)) = remaining.remove(&start_coord) {
                q.push_back(start_coord);
                comp.push((k, start_coord.0, start_coord.1, cd));
            }
            while let Some((cx, cz)) = q.pop_front() {
                for d in DIRS {
                    let nc = (cx + d.dx, cz + d.dz);
                    if let Some((k, cd)) = remaining.remove(&nc) {
                        q.push_back(nc);
                        comp.push((k, nc.0, nc.1, cd));
                    }
                }
            }
            comp.sort_by_key(|c| (c.1, c.2));
            let spec = building_spec(&comp[0].3.btype);
            let id = if comp_idx == 0 {
                bid.clone()
            } else {
                format!("{}#{}", bid, comp_idx)
            };
            comp_idx += 1;

            let (mut x0, mut z0, mut x1, mut z1) =
                (f32::INFINITY, f32::INFINITY, f32::NEG_INFINITY, f32::NEG_INFINITY);
            for &(_, gx, gz, _) in &comp {
                x0 = x0.min(gx as f32 * CELL_SIZE);
                z0 = z0.min(gz as f32 * CELL_SIZE);
                x1 = x1.max((gx + 1) as f32 * CELL_SIZE);
                z1 = z1.max((gz + 1) as f32 * CELL_SIZE);
            }
            let bounds = Bounds2D {
                x0,
                z0,
                x1,
                z1,
                cx: (x0 + x1) * 0.5,
                cz: (z0 + z1) * 0.5,
                w: x1 - x0,
                d: z1 - z0,
            };
            let tf = scene.transforms.get(&bid).copied().unwrap_or_default();
            let xf = ResolvedXform {
                cx: bounds.cx,
                cz: bounds.cz,
                angle: tf.angle,
                ox: tf.ox,
                oz: tf.oz,
            };
            // Determine initial gas station forecourt direction
            let fc_dir = if spec.has_forecourt || comp[0].3.roof.as_deref() == Some("canopy") {
                let mut best_d = DIRS[2];
                let mut best_sc = -1.0f32;
                let cs = xf.angle.cos();
                let sn = xf.angle.sin();
                for d in DIRS {
                    let wdx = d.dx as f32 * cs + d.dz as f32 * sn;
                    let wdz = -d.dx as f32 * sn + d.dz as f32 * cs;
                    let px = bounds.cx + xf.ox + wdx * (bounds.w.max(bounds.d) * 0.5);
                    let pz = bounds.cz + xf.oz + wdz * (bounds.w.max(bounds.d) * 0.5);
                    let sc = road_score_at(px, pz, wdx, wdz, &road_network);
                    if sc > best_sc {
                        best_sc = sc;
                        best_d = d;
                    }
                }
                Some(best_d)
            } else {
                None
            };

            raw_list.push(RawBuilding {
                id,
                base_id: bid.clone(),
                spec,
                cells: comp,
                bounds,
                xf,
                fc_dir,
            });
        }
    }

    // 2. Sidewalk + Gas Forecourt Multi-Constraint Projection + Automatic Wedge/Flatiron Corner-Cell Pruning!
    //    (1) Averages all simultaneous sidewalk penetration vectors so buildings in V-wedges glide smoothly
    //        along the bisector into the widest interior pocket instead of ping-ponging between opposite curbs.
    //    (2) If a building physically has too many cells for a tight triangular/wedge plot, automatically prunes
    //        the worst overhanging corner cell(s) while keeping a connected modular footprint (>= 2 cells)!
    let cell_sidewalk_pen = |xf_try: &ResolvedXform, gx: i32, gz: i32, wcx: f32, wcz: f32| -> (f32, f32, f32) {
        let x0 = gx as f32 * CELL_SIZE;
        let z0 = gz as f32 * CELL_SIZE;
        let pts = [
            local_to_world_xf(xf_try, x0, z0),
            local_to_world_xf(xf_try, x0 + CELL_SIZE, z0),
            local_to_world_xf(xf_try, x0 + CELL_SIZE, z0 + CELL_SIZE),
            local_to_world_xf(xf_try, x0, z0 + CELL_SIZE),
            local_to_world_xf(xf_try, x0 + CELL_SIZE * 0.5, z0 + CELL_SIZE * 0.5),
        ];
        let mut worst = 0.0f32;
        let mut snx = 0.0f32;
        let mut snz = 0.0f32;
        for [wx, wz] in pts {
            for &seg in &sw_segs {
                let vx = seg.bx - seg.ax;
                let vz = seg.bz - seg.az;
                let l2 = vx * vx + vz * vz;
                let t = if l2 > 1e-6 {
                    (((wx - seg.ax) * vx + (wz - seg.az) * vz) / l2).clamp(0.0, 1.0)
                } else {
                    0.0
                };
                let qx = seg.ax + vx * t;
                let qz = seg.az + vz * t;
                let d = (wx - qx).hypot(wz - qz);
                let mut pen = seg.req - d;
                if pen <= 0.01 {
                    continue;
                }
                let mut nx = wx - qx;
                let mut nz = wz - qz;
                let nl = nx.hypot(nz);
                let ct = if l2 > 1e-6 {
                    (((wcx - seg.ax) * vx + (wcz - seg.az) * vz) / l2).clamp(0.0, 1.0)
                } else {
                    0.0
                };
                let mut cnx = wcx - (seg.ax + vx * ct);
                let mut cnz = wcz - (seg.az + vz * ct);
                let cnl = cnx.hypot(cnz);
                if cnl > 0.25 {
                    cnx /= cnl;
                    cnz /= cnl;
                    if nl < 0.05 || (nx * cnx + nz * cnz) < 0.0 {
                        nx = cnx;
                        nz = cnz;
                        pen = seg.req + (-(wx - qx) * cnx - (wz - qz) * cnz).max(0.0);
                    } else {
                        nx /= nl;
                        nz /= nl;
                    }
                } else if nl > 0.05 {
                    nx /= nl;
                    nz /= nl;
                } else {
                    let sl = l2.sqrt().max(1.0);
                    nx = -vz / sl;
                    nz = vx / sl;
                }
                if pen > worst {
                    worst = pen;
                }
                snx += nx * pen;
                snz += nz * pen;
            }
        }
        (worst, snx, snz)
    };

    let is_connected_cells = |cells: &[(String, i32, i32, CellData)], skip_idx: usize| -> bool {
        let rem: Vec<(i32, i32)> = cells
            .iter()
            .enumerate()
            .filter(|&(i, _)| i != skip_idx)
            .map(|(_, c)| (c.1, c.2))
            .collect();
        if rem.len() < 2 {
            return false;
        }
        let mut vis = vec![false; rem.len()];
        let mut q = std::collections::VecDeque::new();
        vis[0] = true;
        q.push_back(0usize);
        let mut count = 1usize;
        while let Some(u) = q.pop_front() {
            for v in 0..rem.len() {
                if !vis[v] && ((rem[u].0 - rem[v].0).abs() + (rem[u].1 - rem[v].1).abs() == 1) {
                    vis[v] = true;
                    count += 1;
                    q.push_back(v);
                }
            }
        }
        count == rem.len()
    };

    for rb in &mut raw_list {
        if rb.spec.is_structure == Some("gangway") || sw_segs.is_empty() {
            continue;
        }
        let max_drift = if rb.fc_dir.is_some() { 11.5f32 } else { 9.5f32 };
        let run_projection = |rb: &mut RawBuilding, iters: usize| -> f32 {
            let mut dox = 0.0f32;
            let mut doz = 0.0f32;
            let mut final_worst = 0.0f32;
            for _ in 0..iters {
                let mut worst_pen = 0.0f32;
                let mut sum_nx = 0.0f32;
                let mut sum_nz = 0.0f32;
                let mut xf_try = rb.xf;
                xf_try.ox += dox;
                xf_try.oz += doz;
                let wcx = xf_try.cx + xf_try.ox;
                let wcz = xf_try.cz + xf_try.oz;

                for &(_, gx, gz, _) in &rb.cells {
                    let (w, nx, nz) = cell_sidewalk_pen(&xf_try, gx, gz, wcx, wcz);
                    if w > worst_pen {
                        worst_pen = w;
                    }
                    sum_nx += nx;
                    sum_nz += nz;
                }
                if let Some(sd) = rb.fc_dir {
                    let dist_out = (if sd.dz != 0 { rb.bounds.d } else { rb.bounds.w }) * 0.5 + 4.2;
                    let fcx = rb.bounds.cx + sd.dx as f32 * dist_out;
                    let fcz = rb.bounds.cz + sd.dz as f32 * dist_out;
                    let cw = ((if sd.dz != 0 { rb.bounds.w } else { rb.bounds.d }) * 0.92).max(7.2);
                    let cd = 5.4f32;
                    let hx = if sd.dz != 0 { cw * 0.5 } else { cd * 0.5 };
                    let hz = if sd.dz != 0 { cd * 0.5 } else { cw * 0.5 };
                    for [wx, wz] in [
                        local_to_world_xf(&xf_try, fcx - hx, fcz - hz),
                        local_to_world_xf(&xf_try, fcx + hx, fcz - hz),
                        local_to_world_xf(&xf_try, fcx + hx, fcz + hz),
                        local_to_world_xf(&xf_try, fcx - hx, fcz + hz),
                    ] {
                        for &seg in &sw_segs {
                            let vx = seg.bx - seg.ax;
                            let vz = seg.bz - seg.az;
                            let l2 = vx * vx + vz * vz;
                            let t = if l2 > 1e-6 {
                                (((wx - seg.ax) * vx + (wz - seg.az) * vz) / l2).clamp(0.0, 1.0)
                            } else {
                                0.0
                            };
                            let qx = seg.ax + vx * t;
                            let qz = seg.az + vz * t;
                            let d = (wx - qx).hypot(wz - qz);
                            let pen = seg.req - d;
                            if pen > 0.01 {
                                let nl = (wx - qx).hypot(wz - qz).max(1e-4);
                                let nx = (wx - qx) / nl;
                                let nz = (wz - qz) / nl;
                                if pen > worst_pen {
                                    worst_pen = pen;
                                }
                                sum_nx += nx * pen;
                                sum_nz += nz * pen;
                            }
                        }
                    }
                }
                final_worst = worst_pen;
                if worst_pen <= 0.03 {
                    break;
                }
                let sl = sum_nx.hypot(sum_nz);
                if sl < 1e-4 {
                    break;
                }
                let step = (worst_pen * 0.65 + 0.03).min(1.25);
                let cand_ox = dox + (sum_nx / sl) * step;
                let cand_oz = doz + (sum_nz / sl) * step;
                if cand_ox.hypot(cand_oz) > max_drift {
                    break;
                }
                dox = cand_ox;
                doz = cand_oz;
            }
            rb.xf.ox += dox;
            rb.xf.oz += doz;
            final_worst
        };

        let mut rem_pen = run_projection(rb, 28);

        // Stage 2: If a building STILL overhangs a sidewalk inside a tight wedge/triangle plot,
        // automatically carve off the worst overhanging corner cell(s) (Flatiron/L-shape fit) until 0 overhang!
        if rb.fc_dir.is_none() && rb.spec.is_structure.is_none() {
            let mut prunes = 0usize;
            while rem_pen > 0.22 && rb.cells.len() > 2 && prunes < 6 {
                let wcx = rb.xf.cx + rb.xf.ox;
                let wcz = rb.xf.cz + rb.xf.oz;
                let mut worst_idx: Option<usize> = None;
                let mut worst_val = 0.18f32;
                for (ci, &(_, gx, gz, _)) in rb.cells.iter().enumerate() {
                    let (w, _, _) = cell_sidewalk_pen(&rb.xf, gx, gz, wcx, wcz);
                    if w > worst_val && is_connected_cells(&rb.cells, ci) {
                        worst_val = w;
                        worst_idx = Some(ci);
                    }
                }
                let Some(ci) = worst_idx else { break };
                rb.cells.remove(ci);
                prunes += 1;
                // Recompute local bounds while preserving world positions of every remaining cell!
                let (mut x0, mut z0, mut x1, mut z1) =
                    (f32::INFINITY, f32::INFINITY, f32::NEG_INFINITY, f32::NEG_INFINITY);
                for &(_, gx, gz, _) in &rb.cells {
                    x0 = x0.min(gx as f32 * CELL_SIZE);
                    z0 = z0.min(gz as f32 * CELL_SIZE);
                    x1 = x1.max((gx + 1) as f32 * CELL_SIZE);
                    z1 = z1.max((gz + 1) as f32 * CELL_SIZE);
                }
                let new_cx = (x0 + x1) * 0.5;
                let new_cz = (z0 + z1) * 0.5;
                let old_pos = local_to_world_xf(&rb.xf, new_cx, new_cz);
                rb.bounds = Bounds2D {
                    x0,
                    z0,
                    x1,
                    z1,
                    cx: new_cx,
                    cz: new_cz,
                    w: x1 - x0,
                    d: z1 - z0,
                };
                rb.xf.cx = new_cx;
                rb.xf.cz = new_cz;
                rb.xf.ox = old_pos[0] - new_cx;
                rb.xf.oz = old_pos[1] - new_cz;
                rem_pen = run_projection(rb, 16);
            }
        }
    }

    // Road projection can squeeze the end of a row into its neighbour,
    // especially at a corner between independently painted districts. Resolve
    // this *after* projection, before choosing doors. Keep authored anchors.
    let mut plots:Vec<_>=raw_list.iter().map(|b|{
        let c=local_to_world_xf(&b.xf,b.bounds.cx,b.bounds.cz);
        Rect::new(Vec2::from_array(c),b.xf.angle,vec2(b.bounds.w,b.bounds.d)*0.5)
    }).collect();
    let movable:Vec<_>=raw_list.iter().map(|b|b.spec.is_structure.is_none() && b.fc_dir.is_none() &&
        (b.id.starts_with("az_") || b.id.starts_with("tr_b_")) &&
        (b.bounds.w*b.bounds.d-b.cells.len() as f32*CELL_SIZE*CELL_SIZE).abs()<0.05).collect();
    let valid_joint=|a:Rect,b:Rect| {
        let normal=if a.side.dot(b.side).abs()>0.99999 || a.side.dot(b.front).abs()>0.99999 {
            [a.side,a.front]
        } else {return false};
        normal.iter().any(|&n|{
            let d=(a.c-b.c).dot(n).abs()-a.radius(n)-b.radius(n);
            let t=n.perp();
            d.abs()<0.018 && (a.c-b.c).dot(t).abs()<a.radius(t)+b.radius(t)-1.45
        })
    };
    for i in 0..plots.len(){
        if raw_list[i].spec.is_structure.is_some(){continue}
        for j in 0..i{
            if (!movable[i] && !movable[j]) || raw_list[j].spec.is_structure.is_some() {continue}
            if !plots[i].near(plots[j],MIN_GAP) || plots[i].gap(plots[j])>=MIN_GAP || valid_joint(plots[i],plots[j]){continue}
            let mut best=None;
            let mut cost=f32::INFINITY;
            for (m,k) in [(i,j),(j,i)]{
                if !movable[m]{continue}
                let (a,b)=(plots[m],plots[k]);
                for axis in [a.side,a.front,b.side,b.front]{
                    let n=if (a.c-b.c).dot(axis)>0.{axis}else{-axis};
                    let gap=(a.c-b.c).dot(n)-a.radius(n)-b.radius(n);
                    for target in [0.,crate::footprint::PREFERRED_GAP+0.025,MIN_GAP+0.035] {
                        // Do not close an intended walkway. Only repair a
                        // sub-half-metre crack as a party wall.
                        if target==0. && gap.abs()>0.48 {continue}
                        let delta=n*(target-gap);
                        let price=delta.length()+if target>0. && target<2.0 {1.}else{0.};
                        if price>=cost || delta.length()>4.5 {continue}
                        let mut trial=a;
                        trial.c+=delta;
                        if target==0. && !valid_joint(trial,b) {continue}
                        if plots.iter().enumerate().any(|(idx,&q)|idx!=m && trial.near(q,MIN_GAP)
                            && trial.gap(q)<MIN_GAP && !valid_joint(trial,q)){continue}
                        if trial.corners().iter().any(|p|sw_segs.iter().any(|seg|
                            pt_seg_dist(p.x,p.y,seg.ax,seg.az,seg.bx,seg.bz)<seg.req-0.04) ||
                            road_network.closed_zones.iter().any(|z|z.gt.water && crate::road_solver::point_in_poly(p.x,p.y,&z.pts))){continue}
                        cost=price;
                        best=Some((m,delta));
                    }
                }
            }
            if let Some((m,delta))=best{
                raw_list[m].xf.ox+=delta.x;
                raw_list[m].xf.oz+=delta.y;
                plots[m].c+=delta;
                continue
            }
            // An end unit at an oblique corner may be hemmed in on three
            // sides. Shorten only a generated rectangular run, preserving
            // two complete bays in each dimension and every existing joint.
            let mut trim=None;
            for (m,k) in [(i,j),(j,i)]{
                if !movable[m] || trim.is_some(){continue}
                let a=plots[m];
                for n in [a.side,-a.side,a.front,-a.front]{
                    if (plots[k].c-a.c).dot(n)<0. || a.radius(n)<CELL_SIZE*1.49 {continue}
                    let side=a.side.dot(n).abs()>0.5;
                    let half=a.half-(if side {Vec2::X}else{Vec2::Y})*(CELL_SIZE*0.5);
                    let candidate=Rect::aligned(a.c-n*CELL_SIZE*0.5,a.front,half);
                    if candidate.gap(plots[k])<MIN_GAP || plots.iter().enumerate().any(|(j,&q)|j!=m && j!=k &&
                        ((a.near(q,0.02) && valid_joint(a,q) && !valid_joint(candidate,q))
                        || (candidate.near(q,MIN_GAP) && candidate.gap(q)<MIN_GAP && !valid_joint(candidate,q)))){continue}
                    trim=Some((m,candidate));
                    break
                }
            }
            if let Some((m,r))=trim{
                let rb=&mut raw_list[m];
                let [cx,cz]=world_to_local_xf(&rb.xf,r.c.x,r.c.y);
                rb.cells.retain(|(_,x,z,_)|{
                    (( *x as f32+0.5)*CELL_SIZE-cx).abs()<r.half.x &&
                    (( *z as f32+0.5)*CELL_SIZE-cz).abs()<r.half.y
                });
                rb.bounds=Bounds2D{x0:cx-r.half.x,z0:cz-r.half.y,x1:cx+r.half.x,z1:cz+r.half.y,
                    cx,cz,w:2.*r.half.x,d:2.*r.half.y};
                rb.xf.cx=cx;rb.xf.cz=cz;rb.xf.ox=r.c.x-cx;rb.xf.oz=r.c.y-cz;
                plots[m]=r;
            }
        }
    }

    // 3. Solve exterior facades, rooms, partitions, structures & forecourts
    let mut buildings: Vec<SolvedBuilding> = Vec::with_capacity(raw_list.len());
    // Cells are stored in a packing grid. Their transformed positions, not
    // their grid neighbours, decide whether a party wall or gangway exists.
    let neighbours:Vec<_>=raw_list.iter().map(|b|{
        let occupied:HashMap<_,_>=b.cells.iter().map(|c|((c.1,c.2),c.3.floors.unwrap_or(b.spec.floors))).collect();
        (b.id.clone(),b.xf,b.bounds,b.spec.is_structure,occupied)
    }).collect();

    for rb in raw_list {
        let b_seed_off = scene.building_seeds.get(&rb.base_id).copied().unwrap_or(0);
        let seed = hash_str(&rb.id)
            .wrapping_add(scene.seed.wrapping_mul(2654435761))
            .wrapping_add(b_seed_off.wrapping_mul(1013904223));
        let first = &rb.cells[0].3;
        let max_floors = rb
            .cells
            .iter()
            .map(|c| c.3.floors.unwrap_or(rb.spec.floors))
            .max()
            .unwrap_or(rb.spec.floors);
        let paint_default = if (scene.seed != 0 || b_seed_off != 0) && first.paint.is_none()
            && !rb.spec.is_church && rb.spec.landmark.is_none() {
            const RES_PAINTS: &[&str] = &["brick", "ochre", "cream", "chalk", "clay", "smoke"];
            const IND_PAINTS: &[&str] = &["slate", "smoke", "iron", "brick", "zinc"];
            const COM_PAINTS: &[&str] = &["cream", "ochre", "brick", "chalk", "brine", "slate", "clay"];
            let pool = if rb.spec.industrial {
                IND_PAINTS
            } else if rb.spec.is_residential {
                RES_PAINTS
            } else {
                COM_PAINTS
            };
            pool[(seed as usize) % pool.len()].to_string()
        } else {
            rb.spec.paint.to_string()
        };
        let style = BuildingStyle {
            cladding: first.cladding.clone().unwrap_or_else(|| rb.spec.cladding.to_string()),
            paint: first.paint.clone().unwrap_or(paint_default),
            trim: first.trim.clone().unwrap_or_else(|| rb.spec.trim.to_string()),
            roof: first.roof.clone().unwrap_or_else(|| rb.spec.roof.to_string()),
            sign_text: first.sign_text.clone().unwrap_or_else(|| {
                rb.spec.landmark.map(|_| rb.spec.label.to_owned()).unwrap_or_default()
            }),
            sign_tone: first
                .sign_tone
                .clone()
                .unwrap_or_else(|| rb.spec.sign_tone.to_string()),
            story_height: rb.spec.story_height,
            max_floors,
        };

        let mut cell_keys = HashSet::with_capacity(rb.cells.len());
        let mut solved_cells = Vec::with_capacity(rb.cells.len());
        let (mut wx0, mut wz0, mut wx1, mut wz1) =
            (f32::INFINITY, f32::INFINITY, f32::NEG_INFINITY, f32::NEG_INFINITY);
        for (k, gx, gz, cd) in &rb.cells {
            cell_keys.insert(k.clone());
            let x0 = *gx as f32 * CELL_SIZE;
            let z0 = *gz as f32 * CELL_SIZE;
            for [px, pz] in [
                local_to_world_xf(&rb.xf, x0, z0),
                local_to_world_xf(&rb.xf, x0 + CELL_SIZE, z0),
                local_to_world_xf(&rb.xf, x0 + CELL_SIZE, z0 + CELL_SIZE),
                local_to_world_xf(&rb.xf, x0, z0 + CELL_SIZE),
            ] {
                wx0 = wx0.min(px);
                wz0 = wz0.min(pz);
                wx1 = wx1.max(px);
                wz1 = wz1.max(pz);
            }
            solved_cells.push(SolvedCell {
                key: k.clone(),
                gx: *gx,
                gz: *gz,
                floors: cd.floors.unwrap_or(rb.spec.floors),
                room_type: cd
                    .room_override
                    .clone()
                    .unwrap_or_else(|| rb.spec.room_front.to_string()),
                floor_override: cd.floor_override.clone(),
                door_overrides: cd.door_overrides.clone().unwrap_or_default(),
            });
        }
        let world_bounds = Bounds2D {
            x0: wx0,
            z0: wz0,
            x1: wx1,
            z1: wz1,
            cx: (wx0 + wx1) * 0.5,
            cz: (wz0 + wz1) * 0.5,
            w: wx1 - wx0,
            d: wz1 - wz0,
        };

        // Pick dominant street direction
        let mut dir_scores = [0.0f32; 4];
        let mut dir_counts = [0u32; 4];
        let cs = rb.xf.angle.cos();
        let sn = rb.xf.angle.sin();
        let mut edges: Vec<ExtEdge> = Vec::new();
        for c in &solved_cells {
            for (di, d) in DIRS.iter().enumerate() {
                let nk = key_of(c.gx + d.dx, c.gz + d.dz);
                if cell_keys.contains(&nk) {
                    continue;
                }
                let wx = (c.gx as f32 + 0.5 + d.dx as f32 * 0.5) * CELL_SIZE;
                let wz = (c.gz as f32 + 0.5 + d.dz as f32 * 0.5) * CELL_SIZE;
                let [wwx, wwz] = local_to_world_xf(&rb.xf, wx, wz);
                let wdx = d.dx as f32 * cs + d.dz as f32 * sn;
                let wdz = -d.dx as f32 * sn + d.dz as f32 * cs;

                // Probe just inside the adjoining bay. A bounding box alone
                // would seal a door looking into an L-shaped courtyard.
                let mut neighbour=None;
                for (id,xf,bd,kind,cells) in &neighbours {
                    if id==&rb.id {continue}
                    let [x,z]=world_to_local_xf(xf,wwx+wdx*0.08,wwz+wdz*0.08);
                    if x<bd.x0 || x>=bd.x1 || z<bd.z0 || z>=bd.z1 {continue}
                    let key=((x/CELL_SIZE).floor() as i32,(z/CELL_SIZE).floor() as i32);
                    if let Some(&floors)=cells.get(&key) {
                        neighbour=Some((*kind,floors));
                        if kind.is_none(){break}
                    }
                }
                let nb_struct=neighbour.and_then(|n|n.0);
                let is_party=neighbour.is_some() && (nb_struct.is_none() || rb.spec.is_structure.is_some());
                let r_sc = if is_party {
                    0.0
                } else {
                    road_score_at(wwx, wwz, wdx, wdz, &road_network)
                };
                if !is_party {
                    dir_scores[di] += r_sc;
                    dir_counts[di] += 1;
                }
                let nb_floors=neighbour.map_or(0,|n|n.1);
                let gangway_elev = if nb_struct == Some("gangway") {
                    if nb_floors <= 1 { 1.2 } else { (nb_floors - 1) as f32 * 3.6 }
                } else {
                    0.0
                };
                edges.push(ExtEdge {
                    gx: c.gx,
                    gz: c.gz,
                    floors: c.floors,
                    dir: *d,
                    wx,
                    wz,
                    is_party,
                    touches_building: neighbour.is_some() && nb_struct.is_none(),
                    neighbor_floors: nb_floors,
                    gangway_elev,
                    module: if is_party { "party_wall" } else { "wall_window" },
                    has_door: false,
                    door_width: 2.1,
                    has_awning: false,
                    has_balcony: false,
                    has_auto_porch: false,
                    has_canopy: false,
                    has_sign: false,
                    has_railing: false,
                    has_stairs: false,
                    has_gangway_door: rb.spec.is_structure.is_none() && nb_struct == Some("gangway"),
                });
            }
        }

        let mut street_dir = DIRS[2];
        let mut best_sc = -1.0f32;
        for (di, d) in DIRS.iter().enumerate() {
            if dir_counts[di] == 0 {
                continue;
            }
            let sc = dir_scores[di] * 10.0
                + dir_counts[di] as f32 * 0.3
                + if di == 2 { 0.15 } else if di == 1 { 0.08 } else { 0.0 };
            if sc > best_sc {
                best_sc = sc;
                street_dir = *d;
            }
        }

        if rb.spec.id=="relay_hall" {
            // Keep a through-route along the long axis when at least one
            // end of the hall is exposed. Use the street score to pick its head.
            if let Some(i)=(0..4).filter(|&i|dir_counts[i]>0 && (DIRS[i].dz!=0)==(rb.bounds.d>=rb.bounds.w))
                .max_by(|&a,&b|dir_scores[a].total_cmp(&dir_scores[b])){
                street_dir=DIRS[i];
            }
        }

        let occupant = crate::rooms::occupant(&scene.name, &rb.id);
        if let Some(front) = occupant.and_then(|o| o.frontage()) {
            if let Some(i) = DIRS.iter().position(|d| d.name == front) {
                if dir_counts[i] > 0 { street_dir = DIRS[i]; }
            }
        }
        // Assign multi-room interior zones for enterable buildings (M7 Squarified Multi-Room Subdivision!)
        if !rb.spec.non_accessible && rb.spec.is_structure.is_none() && solved_cells.len() >= 4 {
            let f_cx = rb.bounds.cx;
            let f_cz = rb.bounds.cz;
            let lat_dx = -street_dir.dz as f32;
            let lat_dz = street_dir.dx as f32;
            let ground = occupant.map(|o| o.floors[0])
                .filter(|_| !rb.spec.is_church && rb.spec.id != "relay_hall");
            let area = solved_cells.len();
            let axes = crate::rooms::Axes::new(rb.bounds, street_dir);
            let multi_suite = solved_cells.len() >= 10
                && matches!(rb.spec.id, "studio_apartment" | "hotel" | "post_office" | "library");
            for c in &mut solved_cells {
                if scene.cells.get(&c.key).and_then(|x| x.room_override.as_ref()).is_some() {
                    continue;
                }
                let wx = (c.gx as f32 + 0.5) * CELL_SIZE;
                let wz = (c.gz as f32 + 0.5) * CELL_SIZE;
                let proj = (wx - f_cx) * street_dir.dx as f32 + (wz - f_cz) * street_dir.dz as f32;
                let lat = (wx - f_cx) * lat_dx + (wz - f_cz) * lat_dz;
                if let Some(floor) = ground {
                    c.room_type = floor.zone(axes, vec2(wx,wz), area).to_owned();
                } else if multi_suite {
                    if proj >= 0.4 {
                        c.room_type = if lat < -1.8 {
                            "suite_west".to_string()
                        } else if lat > 1.8 {
                            "suite_east".to_string()
                        } else {
                            rb.spec.room_front.to_string()
                        };
                    } else if lat < -0.5 {
                        c.room_type = rb.spec.room_rear.to_string();
                    } else {
                        c.room_type = "back_suite".to_string();
                    }
                } else {
                    c.room_type = if proj < -0.5 {
                        rb.spec.room_rear.to_string()
                    } else {
                        rb.spec.room_front.to_string()
                    };
                }
            }
        }

        // Assign facade modules & doors
        let mut structure: Option<StructureInfo> = None;
        if rb.spec.non_accessible {
            let mut door_used = false;
            for e in &mut edges {
                if e.is_party {
                    continue;
                }
                let is_front = e.dir.name == street_dir.name;
                if rb.spec.shopfront && is_front {
                    e.module = "sealed_shutter";
                } else if is_front && !door_used {
                    e.module = "sealed_door";
                    door_used = true;
                } else if is_front || (hash_int((e.gx * 13 + e.gz * 29).wrapping_add(seed as i32)) % 3) != 0 {
                    e.module = "wall_window";
                } else {
                    e.module = "blank_service";
                }
            }
        } else if let Some(skind) = rb.spec.is_structure {
            let elev_y = match skind {
                "porch" => 0.24,
                "overhang" => 0.0,
                "gangway" => {
                    if style.max_floors <= 1 {
                        1.2
                    } else {
                        (style.max_floors - 1) as f32 * 3.6
                    }
                }
                _ => 0.0,
            };
            let mut stair_placed = false;
            for e in &mut edges {
                if e.touches_building {
                    continue;
                }
                if skind == "porch" {
                    if !stair_placed && e.dir.name == street_dir.name {
                        e.has_stairs = true;
                        stair_placed = true;
                    } else {
                        e.has_railing = true;
                    }
                } else if skind == "gangway" {
                    e.has_railing = true;
                }
            }
            // Grounded pillars at outer corners of structure cells
            let mut pmap: BTreeMap<(i32, i32), StructurePillar> = BTreeMap::new();
            for c in &solved_cells {
                for (dx, dz) in [(0, 0), (1, 0), (0, 1), (1, 1)] {
                    let vx = c.gx + dx;
                    let vz = c.gz + dz;
                    pmap.entry((vx, vz)).or_insert(StructurePillar {
                        wx: vx as f32 * CELL_SIZE,
                        wz: vz as f32 * CELL_SIZE,
                        grounded: true,
                    });
                }
            }
            structure = Some(StructureInfo {
                kind: skind,
                elev_y,
                pillars: pmap.into_values().collect(),
            });
        } else {
            // Standard enterable building: front door + rear service door + stylized facade modules
            let mut front_idx: Option<usize> = None;
            let mut best_front = f32::NEG_INFINITY;
            for (i, e) in edges.iter().enumerate() {
                if e.is_party {
                    continue;
                }
                let mut sc = if e.dir.name == street_dir.name { 20.0 } else { 0.0 };
                sc -= (e.wx - rb.bounds.cx).hypot(e.wz - rb.bounds.cz) * 0.5;
                if sc > best_front {
                    best_front = sc;
                    front_idx = Some(i);
                }
            }
            if let Some(fi) = front_idx {
                edges[fi].has_door = true;
                edges[fi].door_width = if rb.spec.industrial {
                    2.25
                } else if rb.spec.is_church {
                    1.90
                } else if rb.spec.is_residential && occupant.is_some() {
                    // Square world collision slices need more of the jamb
                    // clear on the diagonal terraces.
                    1.58
                } else if rb.spec.is_residential {
                    1.18
                } else {
                    1.80
                };
                edges[fi].has_sign = !style.sign_text.is_empty();
                edges[fi].has_canopy = rb.spec.shopfront;
                if rb.spec.is_church {
                    edges[fi].module = "chapel_porch";
                }
            }
            if solved_cells.len() >= 4 {
                let mut rear_idx: Option<usize> = None;
                let mut best_rear = f32::NEG_INFINITY;
                for (i, e) in edges.iter().enumerate() {
                    if e.is_party || e.has_door {
                        continue;
                    }
                    let opp = e.dir.dx == -street_dir.dx && e.dir.dz == -street_dir.dz;
                    let mut sc = if opp { 18.0 } else if e.dir.name != street_dir.name { 8.0 } else { -10.0 };
                    sc -= (e.wx - rb.bounds.cx).hypot(e.wz - rb.bounds.cz) * 0.5;
                    if sc > best_rear {
                        best_rear = sc;
                        rear_idx = Some(i);
                    }
                }
                if let Some(ri) = rear_idx {
                    edges[ri].has_door = true;
                    edges[ri].door_width = if rb.spec.industrial {
                        2.15
                    } else if occupant.is_some() {
                        1.53
                    } else if rb.spec.is_residential {
                        1.12
                    } else {
                        1.26
                    };
                }
            }

            let mut shutter_count = 0usize;
            let allow_retail_awning = matches!(
                rb.spec.id,
                "diner" | "restaurant" | "bookshop" | "grocer" | "video_store" | "arcade" | "launderette" | "pharmacy"
            );
            for e in &mut edges {
                if e.is_party || e.has_door {
                    continue;
                }
                let is_front = e.dir.name == street_dir.name;
                if rb.spec.id=="relay_hall" {
                    e.module=crate::exchange::module(e,&rb.bounds);
                } else if rb.spec.is_church {
                    e.module = "chapel_arch";
                } else if rb.spec.industrial {
                    if is_front && rb.spec.has_shutters && shutter_count < 2 {
                        e.module = "roller_shutter";
                        shutter_count += 1;
                    } else {
                        e.module = "factory_window";
                    }
                } else if rb.spec.shopfront && is_front {
                    e.module = "shopfront_window";
                    e.has_awning = allow_retail_awning;
                } else if (hash_int((e.gx * 7 + e.gz * 19).wrapping_add(seed as i32)) % 4) == 0 {
                    e.module = "blank_service";
                } else {
                    e.module = "wall_window";
                    if rb.spec.has_balcony && e.floors >= 2 && is_front {
                        e.has_balcony = true;
                    }
                }
            }
        }

        if rb.spec.id=="relay_hall" {
            for e in &mut edges{
                if e.has_door{e.door_width=2.25}
            }
        }

        // A player's axis-aligned footprint projects farther across a
        // diagonal sill. Preserve the straight approach through both jambs.
        let (sin, cos) = rb.xf.angle.sin_cos();
        let district_lease = occupant.is_some_and(|o| o.address.starts_with("H-") || o.address.starts_with("P-"));
        let extra_span = if district_lease {
            (sin.abs() + cos.abs() - 1.).max(0.)
        } else { 0. };
        for e in &mut edges {
            if e.has_door && extra_span > 0. {
                e.door_width = e.door_width.max(1.53 + 0.65 * extra_span);
            }
        }

        // Carry the public part of a terraced house through to its yard
        // door. A private sleeping bay must not be the route to the back gate.
        // Respect explicit room painting, including a deliberate garden room.
        if rb.spec.id=="terrace" {
            for e in edges.iter().filter(|e|e.has_door) {
                for c in &mut solved_cells {
                    if c.room_type!="bedroom" || scene.cells.get(&c.key).is_some_and(|t|t.room_override.is_some()){continue}
                    let lateral=(c.gx-e.gx)*street_dir.dz-(c.gz-e.gz)*street_dir.dx;
                    let inward=(c.gx-e.gx)*street_dir.dx+(c.gz-e.gz)*street_dir.dz;
                    if (e.gx,e.gz)==(c.gx,c.gz) || (lateral==0 && inward>0 && e.dir.name!=street_dir.name){
                        c.room_type="living_room".into();
                    }
                }
            }
        }

        // Interior partition walls between distinct room zones (M7: 1 guaranteed doorway per adjacent room pair!)
        let mut partitions = Vec::new();
        if !rb.spec.non_accessible && rb.spec.is_structure.is_none() {
            let room_by_coord: HashMap<(i32, i32), &str> = solved_cells
                .iter()
                .map(|c| ((c.gx, c.gz), c.room_type.as_str()))
                .collect();
            // Two bedrooms on opposite sides of a hall can have the same
            // room type. Each connected component still needs its own door.
            let mut rooms=HashMap::new();
            for c in &solved_cells{
                let coord=(c.gx,c.gz);
                if rooms.contains_key(&coord){continue}
                let id=rooms.len();
                rooms.insert(coord,id);
                let mut queue=VecDeque::from([coord]);
                while let Some((x,z))=queue.pop_front(){
                    for d in DIRS {
                        let q=(x+d.dx,z+d.dz);
                        if !rooms.contains_key(&q) && room_by_coord.get(&q)==Some(&c.room_type.as_str()){
                            rooms.insert(q,id);
                            queue.push_back(q);
                        }
                    }
                }
            }
            let mut opened_pairs=HashSet::new();
            for c in &solved_cells {
                let here=rooms[&(c.gx,c.gz)];
                for &d in &[DIRS[1], DIRS[2]] {
                    if let Some(&there) = rooms.get(&(c.gx + d.dx, c.gz + d.dz)) {
                        if here!=there {
                            let pair_key = (here.min(there),here.max(there));
                            let has_d = opened_pairs.insert(pair_key);
                            partitions.push(PartitionEdge {
                                wx: (c.gx as f32 + 0.5 + d.dx as f32 * 0.5) * CELL_SIZE,
                                wz: (c.gz as f32 + 0.5 + d.dz as f32 * 0.5) * CELL_SIZE,
                                dir: d,
                                has_door: has_d,
                                door_width: if district_lease {
                                    // The open leaf takes a further slice of the clear
                                    // span on the hinge side, including in workshops.
                                    (1.62 + 1.2 * extra_span).max(if rb.spec.industrial {1.85} else {1.62})
                                } else if rb.spec.industrial {
                                    1.85
                                } else if occupant.is_some() {
                                    if (sin * cos).abs() > 0.28 { 1.87 } else { 1.62 }
                                } else if rb.spec.is_residential {
                                    1.12
                                } else {
                                    1.35
                                },
                            });
                        }
                    }
                }
            }
        }

        // Gas station forecourt geometry (single source of truth for 2D & 3D)
        let forecourt = if rb.spec.is_structure.is_none()
            && (rb.spec.has_forecourt || style.roof == "canopy")
        {
            let sd = street_dir;
            let theta = (sd.dx as f32).atan2(sd.dz as f32);
            let dist_out = (if sd.dz != 0 { rb.bounds.d } else { rb.bounds.w }) * 0.5 + 4.2;
            let cx = rb.bounds.cx + sd.dx as f32 * dist_out;
            let cz = rb.bounds.cz + sd.dz as f32 * dist_out;
            if rb.spec.landmark == Some("weighbridge") {
                // A 15 m flush road deck parallel to the window of the weigh office.
                Some(ForecourtGeom {
                    cx, cz, cw: 15., cd: 3.35, theta,
                    columns: Vec::new(), pumps: Vec::new(), island_w: 0., island_d: 0.,
                })
            } else {
                let cw = ((if sd.dz != 0 { rb.bounds.w } else { rb.bounds.d }) * 0.92).max(7.2);
                let cd = 5.4;
                let cs2 = theta.cos();
                let sn2 = theta.sin();
                let to_w2 = |u: f32, v: f32| [cx + u * cs2 + v * sn2, cz - u * sn2 + v * cs2];
                let mut columns = Vec::with_capacity(4);
                for sx in [-cw * 0.36, cw * 0.36] {
                    for sz in [-cd * 0.32, cd * 0.32] {
                        columns.push(to_w2(sx, sz));
                    }
                }
                let pumps = vec![to_w2(-1.7, 0.0), to_w2(1.7, 0.0)];
                Some(ForecourtGeom {
                    cx,
                    cz,
                    cw,
                    cd,
                    theta,
                    columns,
                    pumps,
                    island_w: cw * 0.72,
                    island_d: 1.35,
                })
            }
        } else {
            None
        };

        let site=crate::raids::landmarks(&scene.name).and_then(|rows|{
            rows.iter().map(|p|p.0).find(|&key|rb.id==key || rb.spec.landmark==Some(key) || style.sign_text==key)
        });
        let sb = SolvedBuilding {
            site,
            occupant,
            id: rb.id,
            base_id: rb.base_id,
            spec: rb.spec,
            style,
            seed,
            cells: solved_cells,
            cell_keys,
            bounds: rb.bounds,
            world_bounds,
            xform: rb.xf,
            street_dir,
            edges,
            partitions,
            forecourt,
            structure,
            interior_props: Vec::new(),
            upstairs: Vec::new(),
            windows: Vec::new(),
            aisle_segments: Vec::new(),
            stairs:None,
            stair_plan:None,
            workstation:None,
            base_y: 0.0,
            min_ground_y: 0.0,
        };
        buildings.push(sb);
    }

    let terrain = TerrainField::build(scene, &road_network, &buildings);
    for b in &mut buildings {
        let (by, my) = terrain.building_foundation_range(b);
        let oy = scene.transforms.get(&b.base_id).map(|t| t.oy).unwrap_or(0.0);
        b.base_y = by + oy;
        b.min_ground_y = my;
    }

    // M22: Detect curved flush building seams -> seal with tapered masonry party-wall wedges
    // (and mark enclosed facing walls as `party_wall` so windows never open into solid brick wedges!)
    let party_wedges = solve_party_wall_wedges(&mut buildings, &road_network);
    for b in &mut buildings {
        crate::stairs::fit(b);
        populate_building_interior(b, scene, false);
        if !b.interior_props.is_empty() && !crate::circulation::check(scene,b).blocked.is_empty()
            && !crate::rooms::repair(scene,b) {
            // A display or counter has closed an otherwise legal cul-de-sac.
            // Backtrack the layout as a whole to preserve all furniture groups.
            b.aisle_segments.clear();
            b.interior_props.clear();
            populate_building_interior(b,scene,true);
        }
        if b.occupant.is_none() && crate::raids::is_raid(&scene.name){
            crate::raids::dress(scene,b);
        }
        b.upstairs = crate::upper::fit(b);
    }
    // M22: Detect flush street-front buildings within 2.2m of a road sidewalk -> seal arc-chord crescents with continuous pavement!
    let flush_aprons = solve_flush_shop_aprons(scene, &buildings, &road_network);

    let highcross=scene.name=="highcross";
    let blackpine=scene.name=="blackpine";
    let mut urban = solve_urban_context(scene, &buildings, &mut road_network, &terrain, &flush_aprons);
    if blackpine {
        crate::blackpine::street_plan(&mut urban);
    } else if highcross {
        crate::highcross::street_plan(&mut urban);
    }
    // Garden walls and fence posts can terminate on the outside of a
    // building. Fit the glazing after those sightlines are known.
    for b in &mut buildings {
        b.windows=crate::rooms::windows::schedule(b,&urban.resolved_walls);
    }
    let contours = terrain.extract_contours(0.75);
    let raider_routes = solve_raider_routes(scene, &buildings, &road_network, &terrain);
    SolvedScene {
        highcross,
        blackpine,
        buildings,
        road_network,
        urban,
        terrain,
        contours,
        raider_routes,
        party_wedges,
        flush_aprons,
    }
}

/// M22: Elastic Party-Wall Wedge Solver — automatically bridges any two adjacent flush buildings
/// around gentle convex OR concave road bends (min corner gap <= 0.68m, max corner gap <= 2.15m)!
fn solve_party_wall_wedges(
    buildings: &mut [SolvedBuilding],
    net: &RoadNetwork,
) -> Vec<PartyWallWedge> {
    let mut wedges: Vec<PartyWallWedge> = Vec::new();
    let n = buildings.len();
    if n < 2 {
        return wedges;
    }

    #[derive(Clone, Copy)]
    struct SideSpan {
        front: [f32; 2],
        rear: [f32; 2],
        n_out: [f32; 2],
        dir_dx: i32,
        dir_dz: i32,
    }

    let bldg_lateral_sides = |b: &SolvedBuilding| -> Vec<SideSpan> {
        if b.structure.is_some() || b.cells.is_empty() {
            return Vec::new();
        }
        let x0 = b.bounds.x0;
        let x1 = b.bounds.x1;
        let z0 = b.bounds.z0;
        let z1 = b.bounds.z1;
        let cs = b.xform.angle.cos();
        let sn = b.xform.angle.sin();
        let rot_n = |lx: f32, lz: f32| -> [f32; 2] { [lx * cs + lz * sn, -lx * sn + lz * cs] };
        let mut out = Vec::with_capacity(2);
        // Pick the two lateral flanks perpendicular to `street_dir` (front corner = on street_dir face!)
        if b.street_dir.dz != 0 {
            let zf = if b.street_dir.dz > 0 { z1 } else { z0 };
            let zr = if b.street_dir.dz > 0 { z0 } else { z1 };
            // West flank (-X) and East flank (+X)
            out.push(SideSpan {
                front: local_to_world_xf(&b.xform, x0, zf),
                rear: local_to_world_xf(&b.xform, x0, zr),
                n_out: rot_n(-1.0, 0.0),
                dir_dx: -1,
                dir_dz: 0,
            });
            out.push(SideSpan {
                front: local_to_world_xf(&b.xform, x1, zf),
                rear: local_to_world_xf(&b.xform, x1, zr),
                n_out: rot_n(1.0, 0.0),
                dir_dx: 1,
                dir_dz: 0,
            });
        } else {
            let xf = if b.street_dir.dx > 0 { x1 } else { x0 };
            let xr = if b.street_dir.dx > 0 { x0 } else { x1 };
            // North flank (-Z) and South flank (+Z)
            out.push(SideSpan {
                front: local_to_world_xf(&b.xform, xf, z0),
                rear: local_to_world_xf(&b.xform, xr, z0),
                n_out: rot_n(0.0, -1.0),
                dir_dx: 0,
                dir_dz: -1,
            });
            out.push(SideSpan {
                front: local_to_world_xf(&b.xform, xf, z1),
                rear: local_to_world_xf(&b.xform, xr, z1),
                n_out: rot_n(0.0, 1.0),
                dir_dx: 0,
                dir_dz: 1,
            });
        }
        out
    };

    let on_any_road = |x: f32, z: f32| -> bool {
        net.roads.iter().any(|r| {
            let thr = r.half_w + if r.is_pavement_band { 0.15 } else { r.sidewalk_w * 0.5 };
            (1..r.pts.len()).any(|k| {
                pt_seg_dist(x, z, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]) < thr
            })
        })
    };

    let all_sides: Vec<Vec<SideSpan>> = buildings.iter().map(bldg_lateral_sides).collect();
    let mut party_marks = Vec::new();

    for i in 0..n {
        if all_sides[i].is_empty() {
            continue;
        }
        for j in (i + 1)..n {
            if all_sides[j].is_empty() {
                continue;
            }
            let wi = &buildings[i].world_bounds;
            let wj = &buildings[j].world_bounds;
            if wi.x1 + 2.8 < wj.x0 || wj.x1 + 2.8 < wi.x0 || wi.z1 + 2.8 < wj.z0 || wj.z1 + 2.8 < wi.z0 {
                continue;
            }
            'pair_sides: for sa in &all_sides[i] {
                let la = (sa.rear[0] - sa.front[0]).hypot(sa.rear[1] - sa.front[1]).max(1e-4);
                let ta = [(sa.rear[0] - sa.front[0]) / la, (sa.rear[1] - sa.front[1]) / la];
                for sb in &all_sides[j] {
                    // Must face each other across a gentle curve (|Δθ| <= ~18° -> dot <= -0.945)
                    let dot_n = sa.n_out[0] * sb.n_out[0] + sa.n_out[1] * sb.n_out[1];
                    if dot_n > -0.945 {
                        continue;
                    }
                    // Orient `sb` endpoints so front matches front along `ta`
                    let (b_f0, b_r0) = if (sb.rear[0] - sb.front[0]) * ta[0] + (sb.rear[1] - sb.front[1]) * ta[1] >= 0.0 {
                        (sb.front, sb.rear)
                    } else {
                        (sb.rear, sb.front)
                    };
                    let lb = (b_r0[0] - b_f0[0]).hypot(b_r0[1] - b_f0[1]).max(1e-4);
                    // Project `sb` onto `sa`'s longitudinal axis `[0..la]` to find shared masonry overlap
                    let p0 = (b_f0[0] - sa.front[0]) * ta[0] + (b_f0[1] - sa.front[1]) * ta[1];
                    let p1 = (b_r0[0] - sa.front[0]) * ta[0] + (b_r0[1] - sa.front[1]) * ta[1];
                    let ov0 = p0.min(p1).max(0.0);
                    let ov1 = p0.max(p1).min(la);
                    let ov_len = ov1 - ov0;
                    if ov_len < 0.55 * la.min(lb) || ov_len < 3.6 {
                        continue;
                    }
                    // Trimmed world-space matching endpoints along A and B
                    let a_f = [sa.front[0] + ta[0] * ov0, sa.front[1] + ta[1] * ov0];
                    let a_r = [sa.front[0] + ta[0] * ov1, sa.front[1] + ta[1] * ov1];
                    let tb = [(b_r0[0] - b_f0[0]) / lb, (b_r0[1] - b_f0[1]) / lb];
                    let t_bf = ((a_f[0] - b_f0[0]) * tb[0] + (a_f[1] - b_f0[1]) * tb[1]).clamp(0.0, lb);
                    let t_br = ((a_r[0] - b_f0[0]) * tb[0] + (a_r[1] - b_f0[1]) * tb[1]).clamp(0.0, lb);
                    let b_f = [b_f0[0] + tb[0] * t_bf, b_f0[1] + tb[1] * t_bf];
                    let b_r = [b_f0[0] + tb[0] * t_br, b_f0[1] + tb[1] * t_br];

                    // Signed perpendicular separation along `sa.n_out`
                    let gf = (b_f[0] - a_f[0]) * sa.n_out[0] + (b_f[1] - a_f[1]) * sa.n_out[1];
                    let gr = (b_r[0] - a_r[0]) * sa.n_out[0] + (b_r[1] - a_r[1]) * sa.n_out[1];
                    let min_g = gf.min(gr);
                    let max_g = gf.max(gr);
                    // Tight pinch <= 0.68m (~2ft), wide end 0.04..2.15m (~2in..7ft), non-penetrating (> -0.14m)!
                    if min_g < -0.14 || min_g > 0.68 || max_g < 0.04 || max_g > 2.15 {
                        continue;
                    }
                    let mid = [
                        0.25 * (a_f[0] + b_f[0] + b_r[0] + a_r[0]),
                        0.25 * (a_f[1] + b_f[1] + b_r[1] + a_r[1]),
                    ];
                    if on_any_road(mid[0], mid[1]) {
                        continue;
                    }

                    // Embed wedge 0.09m inside both adjacent building outer walls for a watertight brick seam!
                    let qa = [a_f[0] - sa.n_out[0] * 0.09, a_f[1] - sa.n_out[1] * 0.09];
                    let qb = [b_f[0] - sb.n_out[0] * 0.09, b_f[1] - sb.n_out[1] * 0.09];
                    let qc = [b_r[0] - sb.n_out[0] * 0.09, b_r[1] - sb.n_out[1] * 0.09];
                    let qd = [a_r[0] - sa.n_out[0] * 0.09, a_r[1] - sa.n_out[1] * 0.09];

                    let hi = buildings[i].style.max_floors as f32 * buildings[i].style.story_height;
                    let hj = buildings[j].style.max_floors as f32 * buildings[j].style.story_height;
                    let wall_h = hi.min(hj);
                    let is_slate = matches!(buildings[i].style.roof.as_str(), "gable" | "hip" | "steeple" | "aframe");
                    wedges.push(PartyWallWedge {
                        quad: [qa, qb, qc, qd],
                        base_y: buildings[i].base_y.min(buildings[j].base_y),
                        min_ground_y: buildings[i].min_ground_y.min(buildings[j].min_ground_y),
                        wall_height: wall_h,
                        paint: buildings[i].style.paint.clone(),
                        cladding: buildings[i].style.cladding.clone(),
                        is_slate_roof: is_slate,
                        front_gap: gf.max(0.0),
                        rear_gap: gr.max(0.0),
                    });
                    party_marks.push((i, sa.dir_dx, sa.dir_dz,a_f,a_r));
                    party_marks.push((j, sb.dir_dx, sb.dir_dz,b_f,b_r));
                    break 'pair_sides;
                }
            }
        }
    }

    // Seal all building side edges enclosed by a PartyWallWedge so windows never look into solid brickwork!
    for (bi, ddx, ddz,a,b) in party_marks {
        let xf=buildings[bi].xform;
        for e in &mut buildings[bi].edges {
            let [x,z]=local_to_world_xf(&xf,e.wx,e.wz);
            if e.dir.dx == ddx && e.dir.dz == ddz && pt_seg_dist(x,z,a[0],a[1],b[0],b[1])<CELL_SIZE*0.49 {
                e.is_party = true;
                e.module = "party_wall";
                e.has_door = false;
                e.has_awning = false;
                e.has_canopy = false;
                e.has_sign = false;
                e.has_balcony = false;
                e.has_auto_porch = false;
            }
        }
    }

    wedges
}

/// M22/M23: Complete Sidewalk-to-Storefront, Party-Wall Wedge & Alleyway-to-Sidewalk Paving Solver!
/// - Pass A: Curved-arc flagstone aprons (`~1.8m` sub-quads hugging the exact curved sidewalk!) for all storefronts
///   (`<= 4.8m` from sidewalk) and flush terraces (`<= 2.55m`), zero concave chord gaps!
/// - Pass B: Continuous sidewalk bridging across `PartyWallWedge`s, stepped bends, and `3.6m` Shopping Alleys
///   between adjacent storefronts/flush buildings (`<= 6.2m` corner gap)!
/// - Pass C: Alleyway-to-Sidewalk spandrel fills connecting every `AlleySidewalkMouth` cleanly to adjacent
///   storefront corners & facades (`<= 5.8m`) so ZERO green grass triangles remain between alleys, roads, and shops!
/// - Pass D: Side-alley strip fills welding storefront side walls to parallel `pavement` alleyways (`<= 2.8m`)!
fn solve_flush_shop_aprons(
    scene: &Scene,
    buildings: &[SolvedBuilding],
    net: &RoadNetwork,
) -> Vec<FlushShopApron> {
    let mut aprons: Vec<FlushShopApron> = Vec::new();
    let user_wall_segs: Vec<([f32; 2], [f32; 2])> = scene
        .walls
        .iter()
        .filter(|w| !crate::catalogue::wall_spec(&w.wall_type).is_gate)
        .flat_map(|w| {
            let pts = crate::road_solver::sample_wall(w, 2.0);
            (1..pts.len()).map(move |k| (pts[k - 1], pts[k]))
        })
        .collect();

    let is_walled_at = |p: [f32; 2]| -> bool {
        user_wall_segs
            .iter()
            .any(|&(wa, wb)| pt_seg_dist(p[0], p[1], wa[0], wa[1], wb[0], wb[1]) < 0.72)
    };

    // Sample a curved point along road `r` at arc-length `s` on `side` (`-1` or `+1`), embedded `0.35m` inside sidewalk!
    let road_sw_pt = |r: &crate::road_solver::RoadRibbon, s: f32, side: f32| -> [f32; 2] {
        let (p, t) = crate::road_solver::point_at_dist(&r.pts, &r.dists, s.clamp(0.0, r.total_len));
        let n = [-t[1] * side, t[0] * side];
        let off = (r.half_w + r.sidewalk_w - 0.35).max(r.half_w + 0.15);
        [p[0] + n[0] * off, p[1] + n[1] * off]
    };

    // Helper: emit a smooth curved-arc strip between straight building/gap chord `b0..b1` and road sidewalk `s0..s1`!
    let emit_curved_strip = |out: &mut Vec<FlushShopApron>,
                             r: &crate::road_solver::RoadRibbon,
                             side: f32,
                             b0: [f32; 2],
                             b1: [f32; 2],
                             s0: f32,
                             s1: f32,
                             sw_h: f32,
                             outer_skirts: (bool, bool)| {
        let span = (s1 - s0).abs().max((b1[0] - b0[0]).hypot(b1[1] - b0[1]));
        let n_seg = ((span / 1.8).ceil() as usize).clamp(1, 14);
        for k in 0..n_seg {
            let t0 = k as f32 / n_seg as f32;
            let t1 = (k + 1) as f32 / n_seg as f32;
            let ba = [b0[0] + (b1[0] - b0[0]) * t0, b0[1] + (b1[1] - b0[1]) * t0];
            let bb = [b0[0] + (b1[0] - b0[0]) * t1, b0[1] + (b1[1] - b0[1]) * t1];
            let sa = s0 + (s1 - s0) * t0;
            let sb = s0 + (s1 - s0) * t1;
            let swa = road_sw_pt(r, sa, side);
            let swb = road_sw_pt(r, sb, side);
            out.push(FlushShopApron {
                quad: [ba, bb, swb, swa],
                height: sw_h,
                skirt_left: outer_skirts.0 && k == 0,
                skirt_right: outer_skirts.1 && k + 1 == n_seg,
            });
        }
    };

    struct BldgApronRec {
        b_idx: usize,
        road_idx: usize,
        side: f32,
        bl: [f32; 2],
        br: [f32; 2],
        fl_l: [f32; 2],
        fl_r: [f32; 2],
        s_l: f32,
        s_r: f32,
        sw_l: [f32; 2],
        sw_r: [f32; 2],
        sw_h: f32,
        is_storefront: bool,
    }
    let mut recs: Vec<BldgApronRec> = Vec::new();

    let is_green_or_water = |p: [f32; 2]| -> bool {
        net.closed_zones.iter().any(|cz| {
            (cz.gt.water || matches!(cz.gt.lot_kind, Some("garden") | Some("park")))
                && cz.pts.len() >= 3
                && crate::road_solver::point_in_poly(p[0], p[1], &cz.pts)
        })
    };
    let in_other_veh_road = |p: [f32; 2], skip_ri: usize| -> bool {
        net.roads.iter().enumerate().any(|(oi, or)| {
            if oi == skip_ri || or.is_pavement_band || or.pts.len() < 2 {
                return false;
            }
            let thr = or.half_w - 0.10;
            (1..or.pts.len()).any(|k| {
                pt_seg_dist(p[0], p[1], or.pts[k - 1][0], or.pts[k - 1][1], or.pts[k][0], or.pts[k][1]) < thr
            })
        })
    };

    // PASS A: Curved-Arc Sidewalk Aprons for EVERY Storefront (<= 4.8m) & Flush Terrace (<= 2.55m),
    // PLUS Pass A2: Concrete Corner Forecourts for street-facing side walls of Commercial/Civic buildings (<= 7.2m)!
    for (bi, b) in buildings.iter().enumerate() {
        if b.structure.is_some() || b.cells.is_empty() || b.forecourt.is_some() {
            continue;
        }
        let is_storefront = b.spec.shopfront;
        let is_urban_civic = is_storefront || (!b.spec.is_residential && !b.spec.industrial && b.spec.id != "church");
        let sd = b.street_dir;
        let cs = b.xform.angle.cos();
        let sn = b.xform.angle.sin();

        // Build candidate exterior walls: front door wall first, plus the other 3 walls for commercial/civic corner buildings!
        let mut wall_cands: Vec<([f32; 2], [f32; 2], f32, f32, bool)> = Vec::with_capacity(4);
        let front_edge = if sd.dz != 0 {
            let zf = if sd.dz > 0 { b.bounds.z1 } else { b.bounds.z0 };
            (
                local_to_world_xf(&b.xform, b.bounds.x0, zf),
                local_to_world_xf(&b.xform, b.bounds.x1, zf),
            )
        } else {
            let xf = if sd.dx > 0 { b.bounds.x1 } else { b.bounds.x0 };
            (
                local_to_world_xf(&b.xform, xf, b.bounds.z0),
                local_to_world_xf(&b.xform, xf, b.bounds.z1),
            )
        };
        let f_fnx = sd.dx as f32 * cs + sd.dz as f32 * sn;
        let f_fnz = -sd.dx as f32 * sn + sd.dz as f32 * cs;
        wall_cands.push((front_edge.0, front_edge.1, f_fnx, f_fnz, true));

        if is_urban_civic {
            let all_dirs: [(i32, i32, [f32; 2], [f32; 2]); 4] = [
                (0, 1, local_to_world_xf(&b.xform, b.bounds.x0, b.bounds.z1), local_to_world_xf(&b.xform, b.bounds.x1, b.bounds.z1)),
                (0, -1, local_to_world_xf(&b.xform, b.bounds.x0, b.bounds.z0), local_to_world_xf(&b.xform, b.bounds.x1, b.bounds.z0)),
                (1, 0, local_to_world_xf(&b.xform, b.bounds.x1, b.bounds.z0), local_to_world_xf(&b.xform, b.bounds.x1, b.bounds.z1)),
                (-1, 0, local_to_world_xf(&b.xform, b.bounds.x0, b.bounds.z0), local_to_world_xf(&b.xform, b.bounds.x0, b.bounds.z1)),
            ];
            for (ddx, ddz, e0, e1) in all_dirs {
                if ddx == sd.dx && ddz == sd.dz {
                    continue;
                }
                let enx = ddx as f32 * cs + ddz as f32 * sn;
                let enz = -ddx as f32 * sn + ddz as f32 * cs;
                wall_cands.push((e0, e1, enx, enz, false));
            }
        }

        for (fl_l, fl_r, fnx, fnz, is_front) in wall_cands {
        let fm = [0.5 * (fl_l[0] + fl_r[0]), 0.5 * (fl_l[1] + fl_r[1])];
        let ftx = fl_r[0] - fl_l[0];
        let ftz = fl_r[1] - fl_l[1];
        let flen = ftx.hypot(ftz).max(1e-4);
        let ft = [ftx / flen, ftz / flen];

        let max_dm = if !is_front {
            7.20
        } else if is_storefront {
            5.40
        } else {
            2.45
        };
        let max_corner_d = if !is_front {
            8.20
        } else if is_storefront {
            6.20
        } else {
            2.85
        };
        let min_par = if !is_front {
            0.58
        } else if is_storefront {
            0.58
        } else {
            0.72
        };

        let mut best: Option<(usize, f32, f32, f32, f32, [f32; 2], [f32; 2], f32)> = None;
        for (ri, r) in net.roads.iter().enumerate() {
            if r.is_pavement_band || r.pts.len() < 2 {
                continue;
            }
            // Side-wall concrete corner forecourts ONLY snap onto main tarmac streets (`r.is_tarmac`)!
            if !is_front && !r.is_tarmac {
                continue;
            }
            let edge_d = r.half_w + r.sidewalk_w;
            // Project world point `p` onto road `r` -> `(dist_beyond_sw, s_along, side_sign, sw_pt, road_tang)`
            let proj_on_r = |p: [f32; 2]| -> Option<(f32, f32, f32, [f32; 2], [f32; 2])> {
                let mut bd = f32::INFINITY;
                let mut best_q = p;
                let mut best_s = 0.0f32;
                let mut best_t = [1.0f32, 0.0];
                for k in 1..r.pts.len() {
                    let a = r.pts[k - 1];
                    let c = r.pts[k];
                    let dx = c[0] - a[0];
                    let dz = c[1] - a[1];
                    let l2 = dx * dx + dz * dz;
                    if l2 < 1e-6 {
                        continue;
                    }
                    let t = (((p[0] - a[0]) * dx + (p[1] - a[1]) * dz) / l2).clamp(0.0, 1.0);
                    let q = [a[0] + dx * t, a[1] + dz * t];
                    let d = (p[0] - q[0]).hypot(p[1] - q[1]);
                    if d < bd {
                        bd = d;
                        best_q = q;
                        best_s = r.dists[k - 1] + (r.dists[k] - r.dists[k - 1]) * t;
                        let l = l2.sqrt();
                        best_t = [dx / l, dz / l];
                    }
                }
                if bd < edge_d - 0.65 || bd > edge_d + max_corner_d {
                    return None;
                }
                let vx = p[0] - best_q[0];
                let vz = p[1] - best_q[1];
                let n_pos = [-best_t[1], best_t[0]];
                let side = if vx * n_pos[0] + vz * n_pos[1] >= 0.0 { 1.0f32 } else { -1.0f32 };
                let sw_pt = road_sw_pt(r, best_s, side);
                Some((bd - edge_d, best_s, side, sw_pt, best_t))
            };

            let Some((dm, _sm, side_m, sw_m, rt)) = proj_on_r(fm) else { continue };
            if (rt[0] * ft[0] + rt[1] * ft[1]).abs() < min_par {
                continue;
            }
            if (sw_m[0] - fm[0]) * fnx + (sw_m[1] - fm[1]) * fnz < -0.65 {
                continue;
            }
            if dm > max_dm {
                continue;
            }
            let Some((dl, s_l, side_l, sw_l, _)) = proj_on_r(fl_l) else { continue };
            let Some((dr, s_r, side_r, sw_r, _)) = proj_on_r(fl_r) else { continue };
            if side_l != side_m || side_r != side_m || dl > max_corner_d || dr > max_corner_d {
                continue;
            }
            if best.map(|(_, bdm, _, _, _, _, _, _)| dm.abs() < bdm.abs()).unwrap_or(true) {
                best = Some((ri, dm, side_m, s_l, s_r, sw_l, sw_r, r.sidewalk_h));
            }
        }

        if let Some((ri, _dm, side, s_l, s_r, sw_l, sw_r, sw_h)) = best {
            let mid_gap = [
                0.25 * (fl_l[0] + fl_r[0] + sw_l[0] + sw_r[0]),
                0.25 * (fl_l[1] + fl_r[1] + sw_l[1] + sw_r[1]),
            ];
            let clear = !is_walled_at(mid_gap)
                && !is_green_or_water(mid_gap)
                && !in_other_veh_road(mid_gap, ri);
            if clear {
                let bl = [fl_l[0] - fnx * 0.12, fl_l[1] - fnz * 0.12];
                let br = [fl_r[0] - fnx * 0.12, fl_r[1] - fnz * 0.12];
                let r = &net.roads[ri];
                emit_curved_strip(&mut aprons, r, side, bl, br, s_l, s_r, sw_h, (true, true));
                recs.push(BldgApronRec {
                    b_idx: bi,
                    road_idx: ri,
                    side,
                    bl,
                    br,
                    fl_l,
                    fl_r,
                    s_l,
                    s_r,
                    sw_l,
                    sw_r,
                    sw_h,
                    is_storefront: is_storefront || !is_front,
                });
            }
        }
        }
    }

    // PASS B: Continuous Curved Sidewalk Bridging Between Adjacent Storefronts/Flush Buildings!
    // Seals PartyWallWedge fronts, Regime B stepped bends, AND 3.6m Shopping Alleys exiting between storefronts!
    for i in 0..recs.len() {
        for j in (i + 1)..recs.len() {
            let a = &recs[i];
            let b = &recs[j];
            if a.road_idx != b.road_idx || a.side != b.side {
                continue;
            }
            // Pick the closest pair of ends `(a_end, a_s)` vs `(b_end, b_s)`
            let pairs = [
                (a.bl, a.fl_l, a.s_l, b.bl, b.fl_l, b.s_l),
                (a.bl, a.fl_l, a.s_l, b.br, b.fl_r, b.s_r),
                (a.br, a.fl_r, a.s_r, b.bl, b.fl_l, b.s_l),
                (a.br, a.fl_r, a.s_r, b.br, b.fl_r, b.s_r),
            ];
            let mut best_p = None;
            let mut best_d = f32::INFINITY;
            for p in pairs {
                let d = (p.1[0] - p.4[0]).hypot(p.1[1] - p.4[1]);
                if d < best_d {
                    best_d = d;
                    best_p = Some(p);
                }
            }
            let max_bridge = if a.is_storefront || b.is_storefront { 6.2 } else { 2.8 };
            if let Some((ba, fa, sa, bb, fb, sb)) = best_p {
                if best_d >= 0.04 && best_d <= max_bridge && (sa - sb).abs() <= max_bridge + 3.0 {
                    // Ensure this gap actually lies BETWEEN the two buildings (not overlapping one of them!)
                    let a_smin = a.s_l.min(a.s_r);
                    let a_smax = a.s_l.max(a.s_r);
                    let b_smin = b.s_l.min(b.s_r);
                    let b_smax = b.s_l.max(b.s_r);
                    let disjoint_s = a_smax <= b_smin + 0.65 || b_smax <= a_smin + 0.65;
                    let mid = [0.5 * (fa[0] + fb[0]), 0.5 * (fa[1] + fb[1])];
                    if disjoint_s && !is_walled_at(mid) {
                        let r = &net.roads[a.road_idx];
                        emit_curved_strip(&mut aprons, r, a.side, ba, bb, sa, sb, a.sw_h, (false, false));
                    }
                }
            }
        }
    }

    // PASS C: Alleyway / Pavement Mouth Spandrel Filling (`AlleySidewalkMouth` -> Nearby Storefronts)!
    // Eliminates every grass triangle pinched between an alley throat, the road sidewalk, and a storefront corner!
    for ja in &net.join_assets {
        if ja.kind != crate::road_solver::JoinAssetKind::AlleySidewalkMouth {
            continue;
        }
        let rx = -ja.dz;
        let rz = ja.dx;
        let dot_sr = ja.street_tx * rx + ja.street_tz * rz;
        let (stx, stz) = if dot_sr >= 0.0 {
            (ja.street_tx, ja.street_tz)
        } else {
            (-ja.street_tx, -ja.street_tz)
        };
        let mut snx = -stz;
        let mut snz = stx;
        if snx * ja.dx + snz * ja.dz < 0.0 {
            snx = -snx;
            snz = -snz;
        }
        let mhw = ja.miter_half_w.max(ja.half_w);
        let ml = [ja.cx - stx * (mhw + 0.40) - snx * 0.35, ja.cz - stz * (mhw + 0.40) - snz * 0.35];
        let mr = [ja.cx + stx * (mhw + 0.40) - snx * 0.35, ja.cz + stz * (mhw + 0.40) - snz * 0.35];
        let throat_d = 3.2 + (mhw - ja.half_w).max(0.0) * 0.75;
        let al = [ja.cx - rx * (ja.half_w + 0.08) + ja.dx * throat_d, ja.cz - rz * (ja.half_w + 0.08) + ja.dz * throat_d];
        let ar = [ja.cx + rx * (ja.half_w + 0.08) + ja.dx * throat_d, ja.cz + rz * (ja.half_w + 0.08) + ja.dz * throat_d];

        for rec in &recs {
            let max_d = if rec.is_storefront { 6.5 } else { 4.8 };
            for &(b_corner, f_corner, sw_corner) in &[
                (rec.bl, rec.fl_l, rec.sw_l),
                (rec.br, rec.fl_r, rec.sw_r),
            ] {
                let d_l = (f_corner[0] - al[0]).hypot(f_corner[1] - al[1]).min((f_corner[0] - ml[0]).hypot(f_corner[1] - ml[1]));
                let d_r = (f_corner[0] - ar[0]).hypot(f_corner[1] - ar[1]).min((f_corner[0] - mr[0]).hypot(f_corner[1] - mr[1]));
                let (d_min, m_pt, a_pt) = if d_l <= d_r { (d_l, ml, al) } else { (d_r, mr, ar) };
                if d_min >= 0.08 && d_min <= max_d {
                    let spandrel_mid = [
                        0.25 * (b_corner[0] + a_pt[0] + m_pt[0] + sw_corner[0]),
                        0.25 * (b_corner[1] + a_pt[1] + m_pt[1] + sw_corner[1]),
                    ];
                    if !is_walled_at(spandrel_mid) {
                        aprons.push(FlushShopApron {
                            quad: [b_corner, a_pt, m_pt, sw_corner],
                            height: rec.sw_h,
                            skirt_left: false,
                            skirt_right: false,
                        });
                    }
                }
            }
        }
        // Also seal grass pockets between an AlleySidewalkMouth and an immediately flanking Car Park / Plaza!
        for cz in &net.closed_zones {
            if !matches!(cz.ground_type.as_str(), "carpark" | "concrete_yard" | "common_plaza") || cz.pts.len() < 3 {
                continue;
            }
            for &(m_pt, a_pt) in &[(ml, al), (mr, ar)] {
                let mut best_e: Option<(f32, [f32; 2], [f32; 2])> = None;
                for k in 0..cz.pts.len() {
                    let p0 = cz.pts[k];
                    let p1 = cz.pts[(k + 1) % cz.pts.len()];
                    let d = pt_seg_dist(a_pt[0], a_pt[1], p0[0], p0[1], p1[0], p1[1]);
                    if d < 5.5 && best_e.map(|(bd, _, _)| d < bd).unwrap_or(true) {
                        best_e = Some((d, p0, p1));
                    }
                }
                if let Some((_d, p0, p1)) = best_e {
                    // Pick the two endpoints of the nearest edge segment closest to `a_pt` & `m_pt`
                    let d0a = (p0[0] - a_pt[0]).hypot(p0[1] - a_pt[1]);
                    let d1a = (p1[0] - a_pt[0]).hypot(p1[1] - a_pt[1]);
                    let near_c = if d0a <= d1a { p0 } else { p1 };
                    let other_c = if d0a <= d1a { p1 } else { p0 };
                    let dx = other_c[0] - near_c[0];
                    let dz = other_c[1] - near_c[1];
                    let el = dx.hypot(dz).max(1e-4);
                    let far_c = [near_c[0] + dx / el * el.min(5.0), near_c[1] + dz / el * el.min(5.0)];
                    if (near_c[0] - a_pt[0]).hypot(near_c[1] - a_pt[1]) <= 6.2 {
                        // Project `far_c` outward to the sidewalk line along `-sn`
                        let d_sn = (far_c[0] - m_pt[0]) * snx + (far_c[1] - m_pt[1]) * snz;
                        if d_sn > 0.4 && d_sn < 6.5 {
                            let sw_c = [far_c[0] - snx * d_sn, far_c[1] - snz * d_sn];
                            let mid = [
                                0.25 * (near_c[0] + far_c[0] + sw_c[0] + m_pt[0]),
                                0.25 * (near_c[1] + far_c[1] + sw_c[1] + m_pt[1]),
                            ];
                            if !is_walled_at(mid) {
                                aprons.push(FlushShopApron {
                                    quad: [a_pt, near_c, far_c, m_pt],
                                    height: 0.120,
                                    skirt_left: false,
                                    skirt_right: false,
                                });
                                aprons.push(FlushShopApron {
                                    quad: [near_c, far_c, sw_c, m_pt],
                                    height: 0.120,
                                    skirt_left: false,
                                    skirt_right: false,
                                });
                            }
                        }
                    }
                }
            }
        }
        // Also seal grass triangles between an AlleySidewalkMouth and ANY nearby street-side building wall
        // (even when the building's side/gable wall rather than its front door faces the street, e.g. corner terraces!)
        for b in buildings {
            if b.structure.is_some() || b.cells.is_empty() || b.forecourt.is_some() {
                continue;
            }
            if !(b.spec.shopfront || b.spec.id == "terrace" || b.spec.id == "studio_apartment") {
                continue;
            }
            let corners = [
                local_to_world_xf(&b.xform, b.bounds.x0, b.bounds.z0),
                local_to_world_xf(&b.xform, b.bounds.x1, b.bounds.z0),
                local_to_world_xf(&b.xform, b.bounds.x1, b.bounds.z1),
                local_to_world_xf(&b.xform, b.bounds.x0, b.bounds.z1),
            ];
            for k in 0..4 {
                let c0 = corners[k];
                let c1 = corners[(k + 1) % 4];
                for &(m_pt, a_pt) in &[(ml, al), (mr, ar)] {
                    let d0 = (c0[0] - a_pt[0]).hypot(c0[1] - a_pt[1]).min((c0[0] - m_pt[0]).hypot(c0[1] - m_pt[1]));
                    let d1 = (c1[0] - a_pt[0]).hypot(c1[1] - a_pt[1]).min((c1[0] - m_pt[0]).hypot(c1[1] - m_pt[1]));
                    if d0.min(d1) < 3.8 {
                        let (near_v, far_v) = if d0 <= d1 { (c0, c1) } else { (c1, c0) };
                        let dn_sn = (near_v[0] - m_pt[0]) * snx + (near_v[1] - m_pt[1]) * snz;
                        let df_sn = (far_v[0] - m_pt[0]) * snx + (far_v[1] - m_pt[1]) * snz;
                        // Wall runs inward alongside alley (`far_v` further from road than `near_v`) OR faces the street (`<= 4.5m` back!)
                        if dn_sn >= -0.4 && dn_sn <= 4.5 && df_sn >= -0.4 && df_sn <= 8.5 {
                            let sw_n = [near_v[0] - snx * (dn_sn + 0.35), near_v[1] - snz * (dn_sn + 0.35)];
                            let mid = [
                                0.25 * (near_v[0] + a_pt[0] + m_pt[0] + sw_n[0]),
                                0.25 * (near_v[1] + a_pt[1] + m_pt[1] + sw_n[1]),
                            ];
                            if !is_walled_at(mid) {
                                aprons.push(FlushShopApron {
                                    quad: [near_v, a_pt, m_pt, sw_n],
                                    height: 0.120,
                                    skirt_left: false,
                                    skirt_right: false,
                                });
                            }
                            if df_sn > dn_sn + 1.0 && (far_v[0] - a_pt[0]).hypot(far_v[1] - a_pt[1]) <= 6.2 {
                                // Fill deep oblique alley-side triangle up to `far_v`!
                                let a_deep = [
                                    a_pt[0] + ja.dx * (df_sn - throat_d).clamp(0.5, 5.0),
                                    a_pt[1] + ja.dz * (df_sn - throat_d).clamp(0.5, 5.0),
                                ];
                                let mid2 = [
                                    0.25 * (near_v[0] + far_v[0] + a_deep[0] + a_pt[0]),
                                    0.25 * (near_v[1] + far_v[1] + a_deep[1] + a_pt[1]),
                                ];
                                if !is_walled_at(mid2) {
                                    aprons.push(FlushShopApron {
                                        quad: [near_v, far_v, a_deep, a_pt],
                                        height: 0.120,
                                        skirt_left: false,
                                        skirt_right: false,
                                    });
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // PASS C2: Seal corner concrete pockets pinched between a Commercial/Civic street apron (`recs`)
    // and an immediately adjacent `DrivewayCrossover` sidewalk shoulder!
    for ja in &net.join_assets {
        if ja.kind != crate::road_solver::JoinAssetKind::DrivewayCrossover {
            continue;
        }
        let rx = -ja.dz;
        let rz = ja.dx;
        let hw = ja.half_w;
        for (side, sw_opt) in [(-1.0f32, ja.left_sw_edge), (1.0f32, ja.right_sw_edge)] {
            let sw_w = sw_opt
                .map(|(pi, po)| (po[0] - pi[0]).hypot(po[1] - pi[1]).clamp(1.65, 2.55))
                .unwrap_or(1.85);
            let u_out = side * (hw + 0.88);
            let u_wing = side * (hw + sw_w);
            let c_front = sw_opt
                .map(|(_, po)| po)
                .unwrap_or([ja.cx + rx * u_wing - ja.dx * 1.16, ja.cz + rz * u_wing - ja.dz * 1.16]);
            let c_back = [ja.cx + rx * u_out + ja.dx * 0.92, ja.cz + rz * u_out + ja.dz * 0.92];
            for rec in &recs {
                if !rec.is_storefront {
                    continue;
                }
                for &(b_corner, sw_corner) in &[(rec.bl, rec.sw_l), (rec.br, rec.sw_r)] {
                    let db = (b_corner[0] - c_back[0]).hypot(b_corner[1] - c_back[1]);
                    let ds = (sw_corner[0] - c_front[0]).hypot(sw_corner[1] - c_front[1]);
                    if db <= 6.8 && ds <= 7.2 {
                        let mid = [
                            0.25 * (b_corner[0] + c_back[0] + c_front[0] + sw_corner[0]),
                            0.25 * (b_corner[1] + c_back[1] + c_front[1] + sw_corner[1]),
                        ];
                        if !is_walled_at(mid) && !is_green_or_water(mid) && !in_other_veh_road(mid, rec.road_idx) {
                            aprons.push(FlushShopApron {
                                quad: [b_corner, c_back, c_front, sw_corner],
                                height: rec.sw_h,
                                skirt_left: false,
                                skirt_right: false,
                            });
                        }
                    }
                }
            }
        }
    }

    // PASS D: Side-Alley Strip Sealing (weld storefront AND flush-terrace side walls to adjacent `pavement` alleyways,
    // including oblique 25–45° alley gaps up to 3.8m!)
    for rec in &recs {
        let b = &buildings[rec.b_idx];
        let sd = b.street_dir;
        let side_walls = if sd.dz != 0 {
            let (zf, zr) = if sd.dz > 0 { (b.bounds.z1, b.bounds.z0) } else { (b.bounds.z0, b.bounds.z1) };
            [
                (local_to_world_xf(&b.xform, b.bounds.x0, zf), local_to_world_xf(&b.xform, b.bounds.x0, zr)),
                (local_to_world_xf(&b.xform, b.bounds.x1, zf), local_to_world_xf(&b.xform, b.bounds.x1, zr)),
            ]
        } else {
            let (xf, xr) = if sd.dx > 0 { (b.bounds.x1, b.bounds.x0) } else { (b.bounds.x0, b.bounds.x1) };
            [
                (local_to_world_xf(&b.xform, xf, b.bounds.z0), local_to_world_xf(&b.xform, xr, b.bounds.z0)),
                (local_to_world_xf(&b.xform, xf, b.bounds.z1), local_to_world_xf(&b.xform, xr, b.bounds.z1)),
            ]
        };
        let max_side_gap = if rec.is_storefront { 3.8 } else { 3.5 };
        for (sf, sr) in side_walls {
            let sm = [0.5 * (sf[0] + sr[0]), 0.5 * (sf[1] + sr[1])];
            let sdx = sr[0] - sf[0];
            let sdz = sr[1] - sf[1];
            let slen = sdx.hypot(sdz).max(1e-4);
            let st = [sdx / slen, sdz / slen];

            for pr in &net.roads {
                if !pr.is_pavement_band || pr.pts.len() < 2 {
                    continue;
                }
                let proj_pave = |p: [f32; 2]| -> Option<(f32, [f32; 2], [f32; 2])> {
                    let mut bd = f32::INFINITY;
                    let mut bq = p;
                    let mut bt = [1.0f32, 0.0];
                    for k in 1..pr.pts.len() {
                        let a = pr.pts[k - 1];
                        let c = pr.pts[k];
                        let dx = c[0] - a[0];
                        let dz = c[1] - a[1];
                        let l2 = dx * dx + dz * dz;
                        if l2 < 1e-6 {
                            continue;
                        }
                        let t = (((p[0] - a[0]) * dx + (p[1] - a[1]) * dz) / l2).clamp(0.0, 1.0);
                        let q = [a[0] + dx * t, a[1] + dz * t];
                        let d = (p[0] - q[0]).hypot(p[1] - q[1]);
                        if d < bd {
                            bd = d;
                            bq = q;
                            let l = l2.sqrt();
                            bt = [dx / l, dz / l];
                        }
                    }
                    let gap = bd - pr.half_w;
                    if gap < 0.02 || gap > max_side_gap {
                        return None;
                    }
                    let vx = p[0] - bq[0];
                    let vz = p[1] - bq[1];
                    let vl = vx.hypot(vz).max(1e-4);
                    let edge_pt = [bq[0] + (vx / vl) * (pr.half_w - 0.18).max(0.1), bq[1] + (vz / vl) * (pr.half_w - 0.18).max(0.1)];
                    Some((gap, edge_pt, bt))
                };
                let Some((_gm, _em, pt)) = proj_pave(sm) else { continue };
                if (pt[0] * st[0] + pt[1] * st[1]).abs() < 0.55 {
                    continue;
                }
                let Some((_gf, ef, _)) = proj_pave(sf) else { continue };
                let Some((_gr, er, _)) = proj_pave(sr) else { continue };
                let mid = [0.25 * (sf[0] + sr[0] + ef[0] + er[0]), 0.25 * (sf[1] + sr[1] + ef[1] + er[1])];
                if !is_walled_at(mid) {
                    aprons.push(FlushShopApron {
                        quad: [sf, sr, er, ef],
                        height: 0.138,
                        skirt_left: false,
                        skirt_right: false,
                    });
                }
            }
        }
    }

    // Normalize winding & untwist any spandrel quads so 2D, 3D & point_in_poly all see clean convex polygons!
    let cross2 = |a: [f32; 2], b: [f32; 2], c: [f32; 2]| -> f32 {
        (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    };
    aprons.retain_mut(|ap| {
        let q = &mut ap.quad;
        if cross2(q[0], q[1], q[2]) * cross2(q[0], q[2], q[3]) < 0.0 {
            q.swap(2, 3);
        }
        let area2 = (cross2(q[0], q[1], q[2]) + cross2(q[0], q[2], q[3])).abs();
        area2 >= 0.04
    });

    aprons
}

/// Rule-driven 80s retro-cyberpunk interior furnishing + tiered indoor loot solver.
/// Reserve door thresholds and two player widths across circulation aisles.
fn populate_building_interior(b: &mut SolvedBuilding, scene: &Scene, full_access:bool) {
    if b.spec.non_accessible || b.spec.is_structure.is_some() || b.cells.is_empty() {
        return;
    }

    // 1. Collect exterior doors + roller shutters + windowed edges + partition doors in building-local space!
    let mut ext_doors: Vec<([f32; 2], bool)> = Vec::new();
    let mut window_edges: HashSet<(i32, i32, i32, i32)> = HashSet::new();
    let mut window_openings: Vec<([f32; 2], [f32; 2], f32)> = Vec::new();
    for e in &b.edges {
        if e.has_door || e.module == "roller_shutter" {
            ext_doors.push(([e.wx, e.wz], e.module == "roller_shutter"));
        } else if matches!(e.module, "wall_window" | "shopfront_window" | "chapel_arch" | "factory_window") {
            window_edges.insert((e.gx, e.gz, e.dir.dx, e.dir.dz));
            let win_hw = if e.module == "shopfront_window" { 1.18 } else { 0.82 };
            window_openings.push(([e.wx, e.wz], [e.dir.dx as f32, e.dir.dz as f32], win_hw));
        }
    }
    let mut part_doors: Vec<[f32; 2]> = Vec::new();
    for p in &b.partitions {
        if p.has_door {
            part_doors.push([p.wx, p.wz]);
        }
    }

    let switchboard=crate::exchange::island_yaw(b);
    let mut local_aisles=match switchboard {
        Some(yaw)=>crate::exchange::aisles(b,yaw),
        None=>crate::circulation::aisles(b,full_access),
    };
    if b.spec.is_church {
        let hub=vec2(b.bounds.cx,b.bounds.cz);
        let axis=vec2(b.street_dir.dx as f32,b.street_dir.dz as f32);
        let len=if b.street_dir.dz!=0 {b.bounds.d}else{b.bounds.w};
        let delta=axis*(len*0.5-1.1);
        local_aisles.push(((hub-delta).to_array(),(hub+delta).to_array()));
    }

    // Store world-space walkable aisle lines for 2D pathway inspection & audit!
    for &(a, c) in &local_aisles {
        b.aisle_segments.push((
            local_to_world_xf(&b.xform, a[0], a[1]),
            local_to_world_xf(&b.xform, c[0], c[1]),
        ));
    }

    // The plant determines the room layout. Reserve its working side
    // before fitting storage, desks and loot.
    if !full_access && crate::raids::is_raid(&scene.name) {
        crate::mesh_builder::fit_station(b,scene);
    }

    // Track occupied local oriented boxes `(lx, lz, hx, hz)` so zero props ever overlap each other, doors, walls, stairs, or aisles!
    let mut placed_local: Vec<(f32, f32, f32, f32)> = Vec::new();
    // Authored pieces are fixed obstacles even when a part of the room is rerolled.
    for item in &scene.props {
        if item.y > b.style.story_height { continue; }
        let r = crate::footprint::floor_prop(item, b);
        let extent = vec2(r.radius(Vec2::X), r.radius(Vec2::Y));
        if (r.c.x - b.bounds.cx).abs() <= b.bounds.w*0.5+extent.x &&
           (r.c.y - b.bounds.cz).abs() <= b.bounds.d*0.5+extent.y {
            placed_local.push((r.c.x,r.c.y,extent.x,extent.y));
        }
    }
    let authored=placed_local.len();
    let stair_cell=crate::circulation::stair_cell(b);
    if let Some(p)=&b.stair_plan {
        for r in &p.reserve {
            placed_local.push((
                r.c.x,
                r.c.y,
                r.radius(Vec2::X) + 0.065,
                r.radius(Vec2::Y) + 0.065,
            ));
        }
    } else if let Some(stair)=b.stairs {
        placed_local.push((stair.c.x,stair.c.y,CELL_SIZE*0.5,CELL_SIZE*0.5));
        let landing=Rect::aligned(stair.c-stair.front*1.86,stair.front,vec2(1.09,0.66));
        placed_local.push((landing.c.x,landing.c.y,landing.radius(Vec2::X),landing.radius(Vec2::Y)));
    }
    let cell_coords: HashSet<(i32, i32)> = b.cells.iter().map(|c| (c.gx, c.gz)).collect();
    let part_segs: Vec<([f32; 2], [f32; 2])> = b
        .partitions
        .iter()
        .map(|p| {
            let hx = if p.dir.dx == 0 { CELL_SIZE * 0.5 } else { 0.0 };
            let hz = if p.dir.dz == 0 { CELL_SIZE * 0.5 } else { 0.0 };
            ([p.wx - hx, p.wz - hz], [p.wx + hx, p.wz + hz])
        })
        .collect();

    // Exterior masonry projects inward from the cell edge. Keep the full mesh
    // (including backs, knobs and sill trim) out of the shell and door approach.
    let mut forbidden = Vec::new();
    if let Some(r)=b.workstation {
        let envelope=Rect::aligned(r.c+r.front*0.41,r.front,r.half+vec2(0.39,0.85));
        forbidden.push(envelope);
        placed_local.push((envelope.c.x,envelope.c.y,envelope.radius(Vec2::X),envelope.radius(Vec2::Y)));
    }
    let enclosed=placed_local.len();
    for e in &b.edges {
        let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
        let c=vec2(e.wx,e.wz);
        let sill=if matches!(e.module,"shopfront_window"|"wall_window"|"factory_window"|"chapel_arch"){0.09}else{0.0};
        let depth=SHELL+sill;
        forbidden.push(Rect::aligned(c - n*depth*0.5, n, vec2(0.5*CELL_SIZE,0.5*depth)));
        if e.has_door || e.module=="roller_shutter" {
            let extra=if b.occupant.is_some() && (b.xform.angle*2.).sin().abs()>0.86 && b.cells.len()>6{0.16}else{0.};
            let half=if e.has_door {vec2(e.door_width*0.5+0.15+extra,0.76+extra)}else{vec2(1.5,1.05)};
            forbidden.push(Rect::aligned(c - n*half.y,n,half));
        }
    }
    for p in &b.partitions {
        let n=vec2(p.dir.dx as f32,p.dir.dz as f32);
        let c=vec2(p.wx,p.wz);
        forbidden.push(Rect::aligned(c,n,vec2(CELL_SIZE*0.5,0.12)));
        if p.has_door {
            forbidden.push(Rect::aligned(c,n,vec2(p.door_width*0.5+0.13,1.16)));
        }
    }
    for &(a,c) in &local_aisles {
        let line=crate::footprint::Line::new(Vec2::from_array(a),Vec2::from_array(c));
        forbidden.push(line.rect(MIN_GAP*0.5));
    }
    let is_local_clear = |lx: f32, lz: f32, hx: f32, hz: f32, h_item: f32, placed: &[(f32, f32, f32, f32)]| -> bool {
        let check=Rect::new(vec2(lx,lz),0.0,vec2(hx,hz));
        if forbidden.iter().any(|obstacle| obstacle.overlaps(check,0.025)) {return false;}
        let gx = (lx / CELL_SIZE).floor() as i32;
        let gz = (lz / CELL_SIZE).floor() as i32;
        if !cell_coords.contains(&(gx, gz)) {
            return false;
        }
        if stair_cell == Some((gx, gz)) {
            return false;
        }
        // Check all 4 corners of the oriented furniture footprint stay strictly inside building cells!
        for sx in [-1.0f32, 1.0] {
            for sz in [-1.0f32, 1.0] {
                let cx = lx + sx * (hx + 0.08);
                let cz = lz + sz * (hz + 0.08);
                let cgx = (cx / CELL_SIZE).floor() as i32;
                let cgz = (cz / CELL_SIZE).floor() as i32;
                if !cell_coords.contains(&(cgx, cgz)) || stair_cell == Some((cgx, cgz)) {
                    return false;
                }
            }
        }
        // The raid glass schedule is resolved around the finished layout.
        // Only generic Studio studies have fixed window positions here.
        if b.occupant.is_none() && h_item > 1.08 {
            for &(wp, wn, win_hw) in &window_openings {
                let dx = lx - wp[0];
                let dz = lz - wp[1];
                let in_depth = -(dx * wn[0] + dz * wn[1]);
                let lat = (dx * (-wn[1]) + dz * wn[0]).abs();
                let depth_ext = if wn[0].abs() > 0.5 { hx } else { hz };
                let lat_ext = if wn[0].abs() > 0.5 { hz } else { hx };
                if in_depth >= -0.10 && in_depth < depth_ext + 0.62 && lat < win_hw + lat_ext + 0.08 {
                    return false;
                }
            }
        }
        let rad = hx.hypot(hz) * 0.68;
        // M8: Strict exterior door (>= 1.30m) AND industrial roller-shutter (>= 2.15m) clearance!
        for &(d, is_roller) in &ext_doors {
            let min_clear = if is_roller { rad + 1.85 } else { rad + 1.25 };
            if (lx - d[0]).hypot(lz - d[1]) < min_clear {
                return false;
            }
        }
        for &d in &part_doors {
            if (lx - d[0]).hypot(lz - d[1]) < rad + 1.02 {
                return false;
            }
        }
        // Zero overlap with existing interior props (true oriented AABB test with crisp 0.24m breathing gap!)
        for &(px, pz, phx, phz) in placed {
            if (lx - px).abs() < hx + phx + 0.24 && (lz - pz).abs() < hz + phz + 0.24 {
                return false;
            }
        }
        true
    };

    let try_place_local = |lx: f32,
                               lz: f32,
                               local_yaw: f32,
                               src: &'static str,
                               aid: &'static str,
                               bnd: [f32; 3],
                               scale: f32,
                               is_loot: bool,
                               loot_tier: u8,
                               room: &str,
                               placed: &mut Vec<(f32, f32, f32, f32)>,
                               out: &mut Vec<InteriorProp>|
     -> bool {
        let size = crate::assets::size(src,aid,bnd);
        let bnd=size.bounds;
        // Slots define the centre of the real envelope. Correct asymmetric
        // export pivots before performing clearance checks or placing models.
        let local=vec2(lx,lz)-size.rect(Vec2::ZERO,local_yaw,scale).c;
        let footprint=size.rect(local,local_yaw,scale);
        let hx=footprint.radius(Vec2::X);
        let hz=footprint.radius(Vec2::Y);
        let c=footprint.c;
        if !is_local_clear(c.x, c.y, hx, hz, bnd[1] * scale, placed) {return false;}
        // Check both orders. Work spaces may share the clear aisle itself.
        if let Some(space)=crate::circulation::clear_work(aid,footprint,b.xform.angle+local_yaw) {
            if placed.iter().any(|&(x,z,a,d)|space.overlaps(Rect::new(vec2(x,z),0.,vec2(a,d)),0.)) ||
                b.edges.iter().any(|e|{
                    let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
                    space.overlaps(Rect::aligned(vec2(e.wx,e.wz)-n*(SHELL*0.5),n,vec2(CELL_SIZE,SHELL)*0.5),0.)
                }) || part_segs.iter().any(|&(a,d)|space.overlaps(crate::footprint::Line::new(
                        Vec2::from_array(a),Vec2::from_array(d)).rect(0.09),0.)) {return false}
        }
        for other in out.iter(){
            let m=crate::assets::size(other.source,other.asset_id,other.bounds);
            let org=Vec2::from_array(world_to_local_xf(&b.xform,other.wx,other.wz));
            let r=m.rect(org,other.angle-b.xform.angle,other.scale);
            if other.asset_id=="desk" && crate::circulation::paired_seat(r,aid,footprint){continue}
            if let Some(space)=crate::circulation::clear_work(other.asset_id,r,other.angle){
                if space.overlaps(footprint,0.) {return false}
            }
        }
        if is_loot || aid=="crate" {
            // A free patch at the back of a rack is not a searchable slot.
            // Reserve a standing disc at the opening, including clearance for
            // the player's shoulders. An aisle is a valid approach.
            let n=vec2(local_yaw.sin(),local_yaw.cos());
            let reach=c+n*1.1;
            if placed.iter().any(|&(x,z,a,d)|
                (reach.x-x).abs()<a+0.48 && (reach.y-z).abs()<d+0.48) ||
                part_segs.iter().any(|&(a,d)|crate::footprint::Line::new(
                    Vec2::from_array(a),Vec2::from_array(d)).distance(reach)<0.65){
                return false
            }
        }
        let [wx,wz]=local_to_world_xf(&b.xform,local.x,local.y);
        placed.push((c.x,c.y,hx,hz));
        out.push(InteriorProp {
            source: src,
            asset_id: aid,
            wx,
            y: FLOOR - (size.center[1] - bnd[1]*0.5)*scale,
            wz,
            angle: local_yaw + b.xform.angle,
            scale,
            bounds: bnd,
            is_loot,
            loot_tier,
            room: room.to_string(),
        });
        true
    };

    if b.spec.id=="relay_hall" {
        let mut fixtures=Vec::new();
        if let Some(yaw)=switchboard {
            let id=crate::exchange::DESK;
            let m=crate::assets::measured("review",id).expect("switchboard");
            // Straddle two cells so the back of the island can be crossed
            // from either doorway even in an odd number of bays.
            let along=b.bounds.w.max(b.bounds.d);
            let offset=if (along/CELL_SIZE).round() as usize%2==1 {0.75}else{0.};
            let x=b.bounds.cx+yaw.sin()*offset;
            let z=b.bounds.cz+yaw.cos()*offset;
            try_place_local(x,z,yaw,"review",id,m.bounds,1.,false,0,"concourse",&mut placed_local,&mut fixtures);
        }
        for e in &b.edges {
            let Some((src,id))=crate::exchange::fitting(e,b) else {continue};
            let Some(m)=crate::assets::measured(src,id) else {continue};
            let n=-vec2(e.dir.dx as f32,e.dir.dz as f32);
            let yaw=n.x.atan2(n.y);
            let envelope=m.rect(Vec2::ZERO,yaw,1.);
            let gap=if id==crate::exchange::BAY {0.105}else{0.25};
            let pos=vec2(e.wx,e.wz)+n*(SHELL+gap+envelope.half.y);
            let loot=src=="container";
            try_place_local(pos.x,pos.y,yaw,src,id,m.bounds,1.,loot,if loot{2}else{0},"concourse",&mut placed_local,&mut fixtures);
        }
        b.interior_props=fixtures;
        return
    }

    // 2. Room-type-driven furniture & tiered loot catalogue (all IDs 100% verified in asset-pack.bin!)
    type SpecItem = (&'static str, &'static str, [f32; 3], f32, bool, u8);
    let room_furniture = |btype: &str, room: &str| -> &'static [SpecItem] {
        match (btype, room) {
            (_, "bedroom") | ("hotel"|"studio_apartment","suite_west"|"suite_east"|"back_suite") => &[
                ("prop","cupboard",[1.29,1.48,0.56],0.92,false,0),
                ("prop","desk",[1.61,0.78,0.76],0.89,false,0),
            ],
            ("library"|"post_office","suite_west"|"suite_east"|"back_suite") => &[
                ("prop","desk",[1.61,0.78,0.76],0.92,false,0),
                ("prop","shelves",[1.85,2.08,0.64],0.9,false,0),
            ],
            ("video_store", "showroom") => &[
                ("prop", "shop-shelves", [1.48, 1.82, 0.57], 0.96, false, 0),
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.90, false, 0),
                ("review", "retro-arcade-twin", [0.91, 1.98, 0.96], 0.94, false, 0),
                ("review", "crt-vending-bank", [1.12, 2.06, 0.89], 0.92, false, 0),
                ("prop", "desk", [1.61, 0.78, 0.76], 0.94, false, 0),
                ("prop", "television", [0.76, 0.75, 0.64], 1.0, false, 0),
            ],
            ("arcade", _) => &[
                ("review", "retro-arcade-twin", [0.91, 1.98, 0.96], 0.96, false, 0),
                ("review", "retro-arcade-twin", [0.91, 1.98, 0.96], 0.96, false, 0),
                ("review", "synth-jukebox", [0.96, 1.62, 0.71], 0.96, false, 0),
                ("review", "crt-vending-bank", [1.12, 2.06, 0.89], 0.94, false, 0),
                ("prop", "vending-machine", [1.01, 1.89, 0.82], 0.94, false, 0),
                ("prop", "cigarette-machine", [0.89, 1.51, 0.56], 0.96, false, 0),
            ],
            ("launderette", "laundry_hall") => &[
                ("street", "washers", [1.83, 1.28, 1.00], 0.92, false, 0),
                ("prop", "laundry-rack", [1.46, 1.43, 0.63], 0.94, false, 0),
                ("prop", "changing-bench", [2.06, 1.76, 0.60], 0.88, false, 0),
                ("prop", "vending-machine", [1.01, 1.89, 0.82], 0.92, false, 0),
            ],
            ("diner"|"restaurant", "dining_floor") => &[
                ("review", "synth-jukebox", [0.96, 1.62, 0.71], 0.96, false, 0),
                ("review", "crt-vending-bank", [1.12, 2.06, 0.89], 0.92, false, 0),
                ("prop", "cigarette-machine", [0.89, 1.51, 0.56], 0.96, false, 0),
            ],
            (_, "kitchen") => &[
                ("prop", "chest-freezer", [1.49, 0.89, 0.72], 0.94, false, 0),
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.90, false, 0),
                ("prop", "cupboard", [1.29, 1.48, 0.56], 0.95, false, 0),
            ],
            ("bookshop", "reading_room") | ("library", "reading_room") => &[
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.92, false, 0),
                ("prop", "shop-shelves", [1.48, 1.82, 0.57], 0.94, false, 0),
                ("prop", "desk", [1.61, 0.78, 0.76], 0.92, false, 0),
                ("prop", "office-chair", [0.63, 1.09, 0.64], 1.0, false, 0),
                ("prop", "terminal", [0.70, 0.72, 0.89], 0.95, false, 0),
            ],
            ("church", "nave") => &[
                ("prop", "pew", [3.28, 1.06, 0.72], 0.72, false, 0),
                ("prop", "pew", [3.28, 1.06, 0.72], 0.72, false, 0),
                ("prop", "altar", [3.08, 1.01, 0.92], 0.78, false, 0),
                ("prop", "lectern", [0.72, 1.26, 0.61], 1.0, false, 0),
                ("prop", "font", [0.96, 1.02, 0.91], 0.94, false, 0),
                ("prop", "organ", [3.64, 4.25, 1.10], 0.62, false, 0),
            ],
            ("church", _) => &[
                ("prop", "lectern", [0.72, 1.26, 0.61], 1.0, false, 0),
                ("prop", "font", [0.96, 1.02, 0.91], 0.94, false, 0),
                ("prop", "cupboard", [1.29, 1.48, 0.56], 0.95, false, 0),
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.88, false, 0),
            ],
            ("pharmacy", "waiting_room") | ("pharmacy", _) => &[
                ("prop", "medical-cart", [0.91, 1.07, 0.57], 1.0, false, 0),
                ("prop", "locker-bank", [1.55, 1.92, 0.66], 0.94, false, 0),
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.90, false, 0),
                ("prop", "cupboard", [1.29, 1.48, 0.56], 0.94, false, 0),
                ("prop", "desk", [1.61, 0.78, 0.76], 0.92, false, 0),
                ("prop", "wheelchair", [0.98, 0.69, 0.93], 0.96, false, 0),
            ],
            ("grocer", "retail_aisles") => &[
                ("prop", "shop-shelves", [1.48, 1.82, 0.57], 0.96, false, 0),
                ("prop", "chest-freezer", [1.49, 0.89, 0.72], 0.94, false, 0),
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.90, false, 0),
                ("prop", "crate", [1.10, 0.76, 0.71], 0.88, false, 0),
            ],
            ("weighbridge", _) => &[
                ("prop", "locker-bank", [1.55, 1.92, 0.66], 0.90, false, 0),
                ("prop", "cupboard", [1.29, 1.48, 0.56], 0.94, false, 0),
                ("prop", "desk", [1.61, 0.78, 0.76], 0.92, false, 0),
            ],
            ("hotel", _) | ("post_office", "entry_hall") => &[
                ("prop", "sofa", [2.08, 0.91, 0.91], 0.90, false, 0),
                ("prop", "desk", [1.61, 0.78, 0.76], 0.94, false, 0),
                ("prop", "letterboxes", [1.40, 0.89, 0.51], 0.96, false, 0),
                ("prop", "locker-bank", [1.55, 1.92, 0.66], 0.94, false, 0),
                ("prop", "terminal", [0.70, 0.72, 0.89], 0.96, false, 0),
                ("prop", "cupboard", [1.29, 1.48, 0.56], 0.94, false, 0),
            ],
            ("gas_station", _) => &[
                ("prop", "shop-shelves", [1.48, 1.82, 0.57], 0.94, false, 0),
                ("prop", "vending-machine", [1.01, 1.89, 0.82], 0.94, false, 0),
                ("prop", "cigarette-machine", [0.89, 1.51, 0.56], 0.96, false, 0),
                ("prop", "chest-freezer", [1.49, 0.89, 0.72], 0.92, false, 0),
            ],
            ("workshop", _) | ("lumber_mill", _) | ("garage", _) => &[
                ("prop", "workbench", [2.20, 1.75, 0.87], 0.88, false, 0),
                ("prop", "lathe", [2.61, 1.51, 0.92], 0.84, false, 0),
                ("prop", "parts-rack", [1.26, 1.55, 0.78], 0.95, false, 0),
                ("prop", "drill-press", [0.70, 2.00, 0.80], 0.96, false, 0),
                ("prop", "compressor", [1.52, 1.25, 0.73], 0.92, false, 0),
                ("prop", "rolling-cabinet", [1.17, 0.97, 0.68], 0.96, false, 0),
                ("prop", "locker-bank", [1.55, 1.92, 0.66], 0.92, false, 0),
            ],
            ("warehouse", _) => &[
                ("prop", "warehouse-rack", [2.44, 2.19, 0.95], 0.86, false, 0),
                ("prop", "parts-rack", [1.26, 1.55, 0.78], 0.95, false, 0),
                ("prop", "crate", [1.10, 0.76, 0.71], 0.94, false, 0),
                ("prop", "cable-reel", [1.16, 1.16, 0.84], 0.92, false, 0),
                ("prop", "locker-bank", [1.55, 1.92, 0.66], 0.94, false, 0),
            ],
            ("house", "living_room") | ("terrace", "living_room") | ("studio_apartment", "living_room") => &[
                ("prop", "sofa", [2.08, 0.91, 0.91], 0.90, false, 0),
                ("prop", "cupboard", [1.29, 1.48, 0.56], 0.95, false, 0),
                ("prop", "desk", [1.61, 0.78, 0.76], 0.92, false, 0),
                ("prop", "television", [0.76, 0.75, 0.64], 1.0, false, 0),
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.88, false, 0),
                ("prop", "chair", [0.51, 0.87, 0.53], 1.0, false, 0),
            ],
            ("house", _) | ("terrace", _) | ("studio_apartment", _) => &[
                ("prop", "cupboard", [1.29, 1.48, 0.56], 0.94, false, 0),
                ("prop", "desk", [1.61, 0.78, 0.76], 0.92, false, 0),
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.88, false, 0),
                ("prop", "chest-freezer", [1.49, 0.89, 0.72], 0.92, false, 0),
                ("prop", "laundry-rack", [1.46, 1.43, 0.63], 0.90, false, 0),
            ],
            _ => &[
                ("prop", "shelves", [1.85, 2.08, 0.64], 0.90, false, 0),
                ("prop", "cupboard", [1.29, 1.48, 0.56], 0.94, false, 0),
                ("prop", "rolling-cabinet", [1.17, 0.97, 0.68], 0.94, false, 0),
                ("prop", "locker-bank", [1.55, 1.92, 0.66], 0.92, false, 0),
            ],
        }
    };

    // Tiered indoor loot containers per building archetype (Tarkov-style high-value magnets vs perimeter loot!)
    let loot_pool = |btype: &str| -> &'static [SpecItem] {
        match btype {
            "pharmacy" => &[
                ("container", "Medic", [0.5, 0.4, 0.3], 1.0, true, 1),
                ("container", "Medic", [0.5, 0.4, 0.3], 1.0, true, 1),
                ("container", "Files", [0.5, 0.7, 0.5], 1.0, true, 2),
                ("container", "Locker", [0.5, 1.5, 0.5], 1.0, true, 2),
            ],
            "post_office" | "library" | "hotel" => &[
                ("container", "Vault", [0.8, 0.9, 0.6], 1.0, true, 1),
                ("container", "Files", [0.5, 0.7, 0.5], 1.0, true, 1),
                ("container", "Recorder", [0.5, 0.4, 0.4], 1.0, true, 2),
                ("container", "Suitcase", [0.7, 0.3, 0.5], 1.0, true, 2),
            ],
            "church" => &[
                ("container", "Reliquary", [0.6, 0.5, 0.4], 1.0, true, 1),
                ("container", "Medic", [0.5, 0.4, 0.3], 1.0, true, 2),
                ("container", "Duffel", [0.7, 0.3, 0.4], 1.0, true, 3),
            ],
            "warehouse" | "lumber_mill" | "workshop" => &[
                ("container", "WeaponCrate", [1.3, 0.4, 0.5], 1.0, true, 1),
                ("container", "Freight", [0.9, 0.7, 0.7], 1.0, true, 2),
                ("container", "Pod", [0.9, 0.3, 0.5], 1.0, true, 1),
                ("container", "Service", [0.5, 0.4, 0.3], 1.0, true, 2),
                ("container", "Drum", [0.5, 0.7, 0.5], 1.0, true, 2),
            ],
            "garage" | "gas_station" | "weighbridge" => &[
                ("container", "WeaponCase", [0.6, 0.2, 0.4], 1.0, true, 1),
                ("container", "Service", [0.5, 0.4, 0.3], 1.0, true, 2),
                ("container", "Cash", [0.4, 0.2, 0.3], 1.0, true, 2),
                ("container", "Drum", [0.5, 0.7, 0.5], 1.0, true, 3),
            ],
            "video_store" | "arcade" | "bookshop" => &[
                ("container", "Recorder", [0.5, 0.4, 0.4], 1.0, true, 1),
                ("container", "Cash", [0.4, 0.2, 0.3], 1.0, true, 2),
                ("container", "Utility", [0.5, 0.2, 0.3], 1.0, true, 2),
                ("container", "Files", [0.5, 0.7, 0.5], 1.0, true, 2),
            ],
            "diner" | "restaurant" | "grocer" => &[
                ("container", "Cash", [0.4, 0.2, 0.3], 1.0, true, 2),
                ("container", "Cooler", [0.6, 0.5, 0.4], 1.0, true, 2),
                ("container", "Produce", [0.8, 0.4, 0.5], 1.0, true, 3),
                ("container", "Duffel", [0.7, 0.3, 0.4], 1.0, true, 3),
            ],
            _ => &[
                // Residential houses, terraces, flats, sheds
                ("container", "Suitcase", [0.7, 0.3, 0.5], 1.0, true, 3),
                ("container", "Duffel", [0.7, 0.3, 0.4], 1.0, true, 3),
                ("container", "Tackle", [0.5, 0.3, 0.3], 1.0, true, 3),
                ("container", "Medic", [0.5, 0.4, 0.3], 1.0, true, 2),
            ],
        }
    };

    let mut out_props: Vec<InteriorProp> = Vec::new();
    let target_loot = (b.cells.len() / 4).clamp(1, if b.spec.is_residential {2} else {5});
    let mut loot_placed = 0usize;
    let lpool = loot_pool(b.spec.id);

    let is_desktop_loot = |aid: &str| -> bool {
        matches!(aid, "Cash" | "Recorder" | "Medic" | "Utility" | "WeaponCase" | "Tackle" | "Field" | "Reliquary")
    };

    // Helper: gather ONLY true wall-hugging slots (M8: tall furniture >1.05m NEVER blocks windowed walls!)
    let wall_slots_for = |gx: i32, gz: i32, w_item: f32, d_item: f32, h_item: f32| -> Vec<(f32, f32, f32)> {
        let cx = (gx as f32 + 0.5) * CELL_SIZE;
        let cz = (gz as f32 + 0.5) * CELL_SIZE;
        let depth_inset = CELL_SIZE * 0.5 - d_item * 0.5 - SHELL - 0.06;
        let mut slots: Vec<(f32, f32, f32)> = Vec::new();
        // 1. Prefer interior partition walls FIRST for tall furniture so exterior windows stay bright & unobstructed!
        for &(pa, pb) in &part_segs {
            let pmx = (pa[0] + pb[0]) * 0.5;
            let pmz = (pa[1] + pb[1]) * 0.5;
            if (pmx - cx).abs() <= CELL_SIZE * 0.55 && (pmz - cz).abs() <= CELL_SIZE * 0.55 {
                let horiz = (pa[1] - pb[1]).abs() < 0.05;
                let off = d_item * 0.5 + 0.24;
                if horiz {
                    let sgn = if cz >= pmz { 1.0f32 } else { -1.0 };
                    let yaw = if sgn > 0.0 { 0.0 } else { std::f32::consts::PI };
                    slots.push((cx, pmz + sgn * off, yaw));
                    if w_item <= 0.92 {
                        for dx in [-0.88f32, 0.88] {
                            slots.push((cx + dx, pmz + sgn * off, yaw));
                        }
                    }
                } else {
                    let sgn = if cx >= pmx { 1.0f32 } else { -1.0 };
                    let yaw = if sgn > 0.0 { std::f32::consts::FRAC_PI_2 } else { -std::f32::consts::FRAC_PI_2 };
                    slots.push((pmx + sgn * off, cz, yaw));
                    if w_item <= 0.92 {
                        for dz in [-0.88f32, 0.88] {
                            slots.push((pmx + sgn * off, cz + dz, yaw));
                        }
                    }
                }
            }
        }
        // 2. Exterior walls (STRICTLY skip windowed exterior walls when `h_item > 1.08` so tall shelves/lockers never clip glass!)
        for d in DIRS {
            if !cell_coords.contains(&(gx + d.dx, gz + d.dz)) {
                if h_item > 1.08 && window_edges.contains(&(gx, gz, d.dx, d.dz)) {
                    continue;
                }
                let depth_inset = if window_edges.contains(&(gx,gz,d.dx,d.dz)){ depth_inset-0.09 } else { depth_inset };
                let inward_yaw = (-d.dx as f32).atan2(-d.dz as f32);
                let sx = cx + d.dx as f32 * depth_inset;
                let sz = cz + d.dz as f32 * depth_inset;
                slots.push((sx, sz, inward_yaw));
                if w_item <= 0.92 {
                    let tx = -d.dz as f32;
                    let tz = d.dx as f32;
                    for sgn in [-0.88f32, 0.88] {
                        slots.push((sx + tx * sgn, sz + tz * sgn, inward_yaw));
                    }
                }
            }
        }
        slots
    };

    // 3A. M8 Structured Archetype Centerpiece Layouts (Church Pews+Altar, Diner Booths, Warehouse Racks, Bookshop Aisles!)
    if b.spec.id == "church" {
        // Determine apse direction (opposite front street entrance) and nave lateral axis!
        let fdx = -b.street_dir.dx as f32;
        let fdz = -b.street_dir.dz as f32;
        let altar_yaw = fdx.atan2(fdz);
        let lat_x = -fdz;
        let lat_z = fdx;

        // Place Altar & Lectern at the far apse end of the nave!
        let apse_dist = (if b.street_dir.dz != 0 { b.bounds.d } else { b.bounds.w }) * 0.5 - 1.45;
        let ax = b.bounds.cx + fdx * apse_dist;
        let az = b.bounds.cz + fdz * apse_dist;
        let _ = try_place_local(ax, az, altar_yaw + std::f32::consts::PI, "prop", "altar", [3.08, 1.01, 0.92], 0.78, false, 0, "nave", &mut placed_local, &mut out_props);
        let _ = try_place_local(ax + lat_x * 2.1, az + lat_z * 2.1, altar_yaw + std::f32::consts::PI, "prop", "lectern", [0.72, 1.26, 0.61], 1.0, false, 0, "nave", &mut placed_local, &mut out_props);

        // Place paired symmetrical Church Pew columns flanking a crisp 2.2m central nave procession aisle!
        let nave_len = if b.street_dir.dz != 0 { b.bounds.d } else { b.bounds.w };
        let nave_w = if b.street_dir.dz != 0 { b.bounds.w } else { b.bounds.d };
        let pew_scale = if nave_w >= 11.0 { 0.72 } else { 0.56 };
        let lat_off = (nave_w * 0.26).clamp(2.15, 3.6);
        let mut s_along = -nave_len * 0.34;
        while s_along <= nave_len * 0.28 {
            for &side in &[-1.0f32, 1.0f32] {
                let px = b.bounds.cx + fdx * s_along + lat_x * (side * lat_off);
                let pz = b.bounds.cz + fdz * s_along + lat_z * (side * lat_off);
                let _ = try_place_local(
                    px, pz, altar_yaw, "prop", "pew", [3.28, 1.06, 0.72], pew_scale, false, 0, "nave", &mut placed_local, &mut out_props,
                );
            }
            s_along += 1.95;
        }
    }
    if b.occupant.is_some() {
        let guarded=scene.markers.iter().any(|m|m.kind=="militia_zone" &&
            (m.x-b.world_bounds.cx).hypot(m.z-b.world_bounds.cz)<18.) ||
            matches!(b.style.sign_text.as_str(),"SWITCH"|"PRESS"|"SOUND"|"HI FI"|"COLD 7"|"RADIO");
        let mut floor=crate::circulation::Landing::ground(b,placed_local[..authored].iter().chain(&placed_local[enclosed..]).copied());
        crate::rooms::arrange(b,0,guarded,|a|{
            let c=a.rect.c;
            if !try_place_local(c.x,c.y,a.yaw(),a.source,a.id,a.size.bounds,a.scale,
                false,0,a.zone.room(),&mut placed_local,&mut out_props){return false}
            if floor.fits(a.rect,None){return true}
            placed_local.pop();
            out_props.pop();
            false
        });
        b.interior_props=out_props;
        return;
    }
    if matches!(b.spec.id,"diner"|"restaurant") {
        // Keep booths in runs along the outer wall, facing inwards. The bench
        // pair and its dining table are a single indivisible kit.
        let id="diner-booth";
        if let Some(model)=crate::assets::measured("review",id) {
            let [w,h,d]=model.bounds;
            for c in &b.cells{
                if c.room_type!="dining_floor"{continue}
                let mut slots=wall_slots_for(c.gx,c.gz,w,d,h);
                slots.sort_by_key(|&(_,_,yaw)|{
                    let n=vec2(yaw.sin(),yaw.cos());
                    let street=vec2(b.street_dir.dx as f32,b.street_dir.dz as f32);
                    (n.dot(street).abs()>0.5) as u8
                });
                for (x,z,yaw) in slots{
                    if try_place_local(x,z,yaw,"review",id,model.bounds,1.,false,0,&c.room_type,&mut placed_local,&mut out_props){break}
                }
            }
        }
    } else if b.cells.len()>=6 {
        // A freestanding display needs a row. Grow a run along the wall tangent,
        // using only adjacent cells in the same room. Shelving in a stockroom
        // and single arcade cabinets fall back to wall slots below.
        let island=match b.spec.id {
            "warehouse"|"lumber_mill"=>Some(("prop","warehouse-rack",0.87)),
            "arcade"=>Some(("review","retro-arcade-twin",0.96)),
            "bookshop"|"library"|"grocer"|"video_store"=>Some(("prop","shop-shelves",0.94)),
            _=>None,
        };
        if let Some((src,aid,scale))=island {
            let yaw=(b.street_dir.dx as f32).atan2(b.street_dir.dz as f32);
            let (sn,cs)=yaw.sin_cos();
            let side=vec2(cs,-sn);
            let axis=vec2(sn,cs);
            let Some(dim)=crate::assets::measured(src,aid) else {return};
            let pitch=dim.bounds[0]*scale+0.25;
            let mut cells:Vec<_>=b.cells.iter().filter(|c|c.room_type==b.spec.room_front)
                .map(|c|vec2(c.gx as f32+0.5,c.gz as f32+0.5)*CELL_SIZE).collect();
            cells.sort_by_key(|v|((axis.dot(*v)/CELL_SIZE).round() as i32,(side.dot(*v)/CELL_SIZE).round() as i32));
            for center in cells {
                let checkpoint=(out_props.len(),placed_local.len());
                let count=if aid=="retro-arcade-twin"{3}else{2};
                let start=if aid=="warehouse-rack"{center+side*(CELL_SIZE*0.5)}else{center};
                for i in 0..count {
                    let slot=start+side*((i as f32-(count-1) as f32*0.5)*pitch);
                    let room_ok=b.cells.iter().any(|c| c.room_type==b.spec.room_front &&
                         (slot.x/CELL_SIZE).floor() as i32==c.gx && (slot.y/CELL_SIZE).floor() as i32==c.gz);
                    if !room_ok || !try_place_local(slot.x,slot.y,yaw,src,aid,dim.bounds,scale,false,0,
                        b.spec.room_front,&mut placed_local,&mut out_props){
                        out_props.truncate(checkpoint.0);
                        placed_local.truncate(checkpoint.1);
                        break;
                    }
                }
            }
        }
    }

    // Choose the defining object before secondary dressing. Track connected
    // components so two bedrooms separated by a hall each get a chance.
    let mut visited=HashSet::new();
    for c in &b.cells {
        let cell=(c.gx,c.gz);
        if !visited.insert(cell){continue}
        let (source,id,sc)=match (b.spec.id,c.room_type.as_str()){
            (_,"bedroom")|("studio_apartment"|"hotel","suite_west"|"suite_east"|"back_suite")=>("review","studio-daybed",1.),
            (_,"kitchen")=>("prop","chest-freezer",0.94),
            (_,"living_room"|"waiting_room"|"entry_hall")=>("prop","sofa",0.9),
            (_,"laundry_hall")=>("street","washers",0.92),
            (_,"reading_room")=>("prop","shelves",0.92),
            (_,"machine_shop"|"vehicle_bay"|"saw_hall")=>("prop","workbench",0.88),
            ("post_office"|"library","suite_west"|"suite_east"|"back_suite")=>("prop","desk",0.92),
            (_,"showroom"|"retail_aisles"|"forecourt")=>("prop","shop-shelves",0.94),
            _=>continue,
        };
        let Some(model)=crate::assets::measured(source,id) else{continue};
        let [w,h,d]=model.bounds;
        let mut candidates=vec![cell];
        let mut placed=false;
        while let Some((gx,gz))=candidates.pop(){
            for dir in DIRS{
                let q=(gx+dir.dx,gz+dir.dz);
                if !visited.contains(&q) && b.cells.iter().any(|n|(n.gx,n.gz)==q && n.room_type==c.room_type){
                    visited.insert(q);candidates.push(q);
                }
            }
            if placed{continue}
            for (x,z,yaw) in wall_slots_for(gx,gz,w*sc,d*sc,h*sc){
                if try_place_local(x,z,yaw,source,id,model.bounds,sc,false,0,&c.room_type,&mut placed_local,&mut out_props){
                    placed=true; break
                }
            }
        }
    }

    // Secondary wall furniture

    for (ci, c) in b.cells.iter().enumerate() {
        let fpool = room_furniture(b.spec.id, &c.room_type);
        let mut placed_here = 0usize;
        for attempt in 0..fpool.len() {
            let fidx = (b.seed as usize + ci * 3 + attempt) % fpool.len();
            let (fsrc, faid, fbnd, fsc, floot, ftier) = fpool[fidx];
            // One jukebox or freezer anchors the whole room. Stock shelving
            // and matching arcade cabinets, in contrast, belong in rows.
            if matches!(faid,"synth-jukebox"|"crt-vending-bank"|"cigarette-machine"|"vending-machine"|"chest-freezer"|"workbench"|"sofa"|"altar"|"organ"|"font"|"lectern"|"wheelchair") &&
                out_props.iter().any(|p|p.asset_id==faid && p.room==c.room_type) {continue}
            // Never place loose single chairs or standalone pews off-pattern in random corners
            if matches!(faid, "canteen-chair" | "chair" | "office-chair" | "pew") {
                continue;
            }
            // CRT units require a free desk. Do not treat one as floor furniture.
            if matches!(faid,"terminal"|"television") { continue; }
            let fbnd=crate::assets::size(fsrc,faid,fbnd).bounds;
            let slots = wall_slots_for(c.gx, c.gz, fbnd[0] * fsc, fbnd[2] * fsc, fbnd[1] * fsc);
            for &(sx, sz, syaw) in &slots {
                if try_place_local(sx, sz, syaw, fsrc, faid, fbnd, fsc, floot, ftier, &c.room_type, &mut placed_local, &mut out_props) {
                    placed_here += 1;
                    if faid == "desk" {
                        // Pair a tucked chair cleanly in front of desks in diners, offices, libraries & homes!
                        if matches!(b.spec.id, "diner" | "restaurant" | "bookshop" | "library" | "house" | "terrace" | "studio_apartment" | "post_office" | "hotel") {
                            let chair_id = if matches!(b.spec.id, "diner" | "restaurant") {
                                "canteen-chair"
                            } else if matches!(b.spec.id, "bookshop" | "library") {
                                "office-chair"
                            } else {
                                "chair"
                            };
                            let fx = syaw.sin();
                            let fz = syaw.cos();
                            let _ = try_place_local(
                                sx + fx * crate::circulation::CHAIR_OFFSET,
                                sz + fz * crate::circulation::CHAIR_OFFSET,
                                syaw + std::f32::consts::PI,
                                "prop",
                                chair_id,
                                [0.51, 0.87, 0.53],
                                1.0,
                                false,
                                0,
                                &c.room_type,
                                &mut placed_local,
                                &mut out_props,
                            );
                        }
                    }
                    break;
                }
            }
            if placed_here >= 2 {
                break;
            }
        }
    }

    // Surfaces have one owner and at most one item on the free side of the desk lamp.
    // Workbenches have a tall shelf and cannot be treated as rectangular tabletops.
    let mut free_surfaces: Vec<usize> = out_props.iter().enumerate()
        .filter(|(_,p)| matches!(p.asset_id,"desk"|"rolling-cabinet"|"altar"))
        .map(|(i,_)|i).collect();
    let put_on_surface=|host:&InteriorProp,src:&'static str,id:&'static str,scale:f32,tier:u8|->Option<InteriorProp>{
        let item=crate::assets::measured(src,id)?;
        let half_x=item.bounds[0]*scale*0.5;
        let half_z=item.bounds[2]*scale*0.5;
        // Actual flat faces of the packed meshes, excluding rounded corners and back ledges.
        let (u,v,u_max,v_max)=match host.asset_id{
            "desk"=>(0.22,0.0,0.76,0.37),
            "altar"=>(0.0,0.0,0.58,0.44),
            "rolling-cabinet"=>(0.0,0.0,0.53,0.26),
            _=>return None,
        };
        if u+half_x>u_max*host.scale || v+half_z>v_max*host.scale {return None}
        let u=u-item.center[0]*scale;
        let v=v-item.center[2]*scale;
        let (sn,cs)=host.angle.sin_cos();
        Some(InteriorProp{
            source:src,asset_id:id,wx:host.wx+u*cs+v*sn,wz:host.wz-u*sn+v*cs,
            y:host.y+host.bounds[1]*host.scale-(item.center[1]-item.bounds[1]*0.5)*scale,
            angle:host.angle,scale,bounds:item.bounds,is_loot:tier>0,loot_tier:tier,room:host.room.clone(),
        })
    };
    // Reception terminals, rental CRTs and tills sit on a counter facing the room.
    let desk_unit=match b.spec.id {
        "house"|"terrace"|"studio_apartment"|"video_store"=>Some(("television",0.92)),
        "bookshop"|"library"|"pharmacy"|"hotel"|"post_office"=>Some(("terminal",0.74)),
        "grocer"|"arcade"=>Some(("till",1.0)),
        _=>None
    };
    if let Some((unit,scale))=desk_unit {
        if let Some((pos,child))=free_surfaces.iter().enumerate().find_map(|(idx,&i)|{
            let host=&out_props[i];
            if host.asset_id!="desk" { return None; }
            put_on_surface(host,"prop",unit,scale,0).map(|v|(idx,v))
        }){
            out_props.push(child);
            free_surfaces.remove(pos);
        }
    }
    // Rotate through every archetype, including pools whose size is a multiple of five.
    // A missing support retries another candidate, it never demotes a handheld to the floor.
    for li in 0..(target_loot*lpool.len()) {
        if loot_placed>=target_loot { break; }
        let lidx=(b.seed as usize+li)%lpool.len();
        let (lsrc,laid,lbnd,lsc,lloot,ltier)=lpool[lidx];
        if out_props.iter().any(|p|p.is_loot && p.asset_id==laid){continue}
        let lbnd=crate::assets::size(lsrc,laid,lbnd).bounds;
        if is_desktop_loot(laid){
            if let Some((pos,child))=free_surfaces.iter().enumerate().find_map(|(idx,&i)|
                put_on_surface(&out_props[i],lsrc,laid,lsc,ltier).map(|child|(idx,child))
            ){
                out_props.push(child);
                free_surfaces.remove(pos);
                loot_placed+=1;
            }
        }else{
            let start_ci = (b.seed as usize + li * 7) % b.cells.len();
            'cell_loop: for off in 0..b.cells.len() {
                let c = &b.cells[(start_ci + off) % b.cells.len()];
                if matches!(c.room_type.as_str(),"dining_floor"|"nave"|"waiting_room"|"kitchen") && matches!(laid,"Produce"|"Duffel"|"Suitcase"|"Files"){continue}
                if matches!(laid,"Produce"|"Cooler") && c.room_type=="dining_floor"{continue}
                let slots = wall_slots_for(c.gx, c.gz, lbnd[0] * lsc, lbnd[2] * lsc, lbnd[1] * lsc);
                for &(lx, lz, lyaw) in &slots {
                    if try_place_local(lx, lz, lyaw, lsrc, laid, lbnd, lsc, lloot, ltier, &c.room_type, &mut placed_local, &mut out_props) {
                        loot_placed += 1;
                        break 'cell_loop;
                    }
                }
            }
        }
    }

    // The spare desk by a staffed counter gets a small oscillating fan.
    // Only a spare support may be used. A briefcase or CRT takes priority.
    if b.seed%3!=0 {
        if let Some(fan)=free_surfaces.iter().find_map(|&i|{
            let host=&out_props[i];
            if host.asset_id!="desk" {return None}
            put_on_surface(host,"prop","desk-fan",0.94,0)
        }){out_props.push(fan);}
    }
    b.interior_props = out_props;
}

/// Multi-stop AI Raider Pathing Solver:
/// Builds a walkable street/bridge graph and computes realistic Risk-Run (engage Militia, hit Tier 1 hot zones)
/// & Stealth-Loot (avoid Horrors & Militia, hit Tier 2/3 loops, cross quiet bridges) routes from Spawns -> Opposite-Bank Extracts!
fn solve_raider_routes(
    scene: &Scene,
    buildings: &[SolvedBuilding],
    net: &RoadNetwork,
    terrain: &TerrainField,
) -> Vec<RaiderRoute> {
    let mut spawns: Vec<([f32; 2], String)> = Vec::new();
    let mut extracts: Vec<([f32; 2], String)> = Vec::new();
    let mut militias: Vec<[f32; 2]> = Vec::new();
    let mut horrors: Vec<[f32; 2]> = Vec::new();
    for m in &scene.markers {
        match m.kind.as_str() {
            "player_spawn" => spawns.push(([m.x, m.z], m.label.clone())),
            "extract" => extracts.push(([m.x, m.z], m.label.clone())),
            "militia_zone" => militias.push([m.x, m.z]),
            "horror_zone" => horrors.push([m.x, m.z]),
            _ => {}
        }
    }
    if spawns.len() < 2 || extracts.is_empty() || net.roads.is_empty() {
        return Vec::new();
    }

    // Collect Tier 1 & Tier 2 loot landmark centers
    let mut tier1_pts: Vec<([f32; 2], String)> = Vec::new();
    let mut tier2_pts: Vec<([f32; 2], String)> = Vec::new();
    for b in buildings {
        let t1 = b.interior_props.iter().filter(|p| p.is_loot && p.loot_tier == 1).count();
        let t2 = b.interior_props.iter().filter(|p| p.is_loot && p.loot_tier == 2).count();
        let lbl = if !b.style.sign_text.is_empty() {
            b.style.sign_text.clone()
        } else {
            b.spec.label.to_string()
        };
        if t1 > 0 {
            tier1_pts.push(([b.world_bounds.cx, b.world_bounds.cz], lbl));
        } else if t2 > 0 {
            tier2_pts.push(([b.world_bounds.cx, b.world_bounds.cz], lbl));
        }
    }

    // Build unified road + bridge navigation graph by sampling road ribbons every ~8m and welding nearby nodes!
    let mut nodes: Vec<[f32; 2]> = Vec::new();
    let mut adj: Vec<Vec<(usize, f32)>> = Vec::new();
    let add_or_snap_node = |p: [f32; 2], nodes: &mut Vec<[f32; 2]>, adj: &mut Vec<Vec<(usize, f32)>>| -> usize {
        for (i, n) in nodes.iter().enumerate() {
            if (n[0] - p[0]).hypot(n[1] - p[1]) < 4.2 {
                return i;
            }
        }
        let idx = nodes.len();
        nodes.push(p);
        adj.push(Vec::new());
        idx
    };

    for r in &net.roads {
        if r.pts.len() < 2 {
            continue;
        }
        let mut prev_id = add_or_snap_node(r.pts[0], &mut nodes, &mut adj);
        let mut acc = 0.0f32;
        for i in 1..r.pts.len() {
            let d = (r.pts[i][0] - r.pts[i - 1][0]).hypot(r.pts[i][1] - r.pts[i - 1][1]);
            acc += d;
            if acc >= 7.5 || i + 1 == r.pts.len() {
                let cid = add_or_snap_node(r.pts[i], &mut nodes, &mut adj);
                if cid != prev_id {
                    let dist = (nodes[cid][0] - nodes[prev_id][0]).hypot(nodes[cid][1] - nodes[prev_id][1]);
                    adj[prev_id].push((cid, dist));
                    adj[cid].push((prev_id, dist));
                }
                prev_id = cid;
                acc = 0.0;
            }
        }
    }
    // Weld cross-road intersections within 9.5m (dry land or bridge)
    let n_nodes = nodes.len();
    for i in 0..n_nodes {
        for j in (i + 1)..n_nodes {
            let d = (nodes[i][0] - nodes[j][0]).hypot(nodes[i][1] - nodes[j][1]);
            if d > 0.5 && d <= 9.5 {
                let mx = (nodes[i][0] + nodes[j][0]) * 0.5;
                let mz = (nodes[i][1] + nodes[j][1]) * 0.5;
                if !terrain.is_underwater(mx, mz) {
                    if !adj[i].iter().any(|&(nb, _)| nb == j) {
                        adj[i].push((j, d));
                        adj[j].push((i, d));
                    }
                }
            }
        }
    }
    if nodes.len() < 4 {
        return Vec::new();
    }

    let nearest_node = |p: [f32; 2]| -> usize {
        nodes
            .iter()
            .enumerate()
            .min_by(|(_, a), (_, b)| {
                let da = (a[0] - p[0]).hypot(a[1] - p[1]);
                let db = (b[0] - p[0]).hypot(b[1] - p[1]);
                da.partial_cmp(&db).unwrap_or(std::cmp::Ordering::Equal)
            })
            .map(|(i, _)| i)
            .unwrap_or(0)
    };

    // Weighted Dijkstra between two graph nodes with Horror & Militia tactical risk weights
    let dijkstra = |start: usize, goal: usize, horror_w: f32, militia_w: f32| -> Vec<[f32; 2]> {
        let n = nodes.len();
        let mut dist = vec![f32::INFINITY; n];
        let mut prev = vec![usize::MAX; n];
        let mut used = vec![false; n];
        dist[start] = 0.0;
        for _ in 0..n {
            let mut u = usize::MAX;
            let mut best = f32::INFINITY;
            for i in 0..n {
                if !used[i] && dist[i] < best {
                    best = dist[i];
                    u = i;
                }
            }
            if u == usize::MAX || u == goal {
                break;
            }
            used[u] = true;
            for &(v, base_w) in &adj[u] {
                if used[v] {
                    continue;
                }
                let mx = (nodes[u][0] + nodes[v][0]) * 0.5;
                let mz = (nodes[u][1] + nodes[v][1]) * 0.5;
                let mut pen = 0.0f32;
                for h in &horrors {
                    let dh = (mx - h[0]).hypot(mz - h[1]);
                    if dh < 28.0 {
                        pen += horror_w * (1.0 - dh / 28.0);
                    }
                }
                if militia_w > 0.0 {
                    for m in &militias {
                        let dm = (mx - m[0]).hypot(mz - m[1]);
                        if dm < 22.0 {
                            pen += militia_w * (1.0 - dm / 22.0);
                        }
                    }
                }
                let nd = dist[u] + base_w + pen;
                if nd < dist[v] {
                    dist[v] = nd;
                    prev[v] = u;
                }
            }
        }
        if !dist[goal].is_finite() {
            return vec![nodes[start], nodes[goal]];
        }
        let mut path = Vec::new();
        let mut cur = goal;
        while cur != usize::MAX {
            path.push(nodes[cur]);
            if cur == start {
                break;
            }
            cur = prev[cur];
        }
        path.reverse();
        path
    };

    // Partition spawns & extracts by West (`x < mid_x`) vs East (`x >= mid_x`) for authentic opposite-bank flow!
    let mid_x = (terrain.map_x0 + terrain.map_x1) * 0.5;
    let west_sp: Vec<_> = spawns.iter().filter(|(p, _)| p[0] < mid_x).collect();
    let east_sp: Vec<_> = spawns.iter().filter(|(p, _)| p[0] >= mid_x).collect();
    let west_ex: Vec<_> = extracts.iter().filter(|(p, _)| p[0] < mid_x).collect();
    let east_ex: Vec<_> = extracts.iter().filter(|(p, _)| p[0] >= mid_x).collect();

    let mut routes: Vec<RaiderRoute> = Vec::new();
    let route_specs: [(&str, &'static str, [u8; 3], bool, f32, f32, usize); 4] = [
        ("R1 · West Risk-Run (Militia Push)", "risk_run", [255, 118, 72], true, 42.0, -4.0, 0),
        ("R2 · West Stealth-Loot (Rat Flank)", "stealth_loot", [72, 235, 185], true, 75.0, 38.0, 1),
        ("R3 · East Risk-Run (Militia Push)", "risk_run", [255, 184, 66], false, 42.0, -4.0, 0),
        ("R4 · East Stealth-Loot (Rat Flank)", "stealth_loot", [96, 198, 255], false, 75.0, 38.0, 1),
    ];

    for (rname, arch, col, start_west, hw, mw, pick_i) in route_specs {
        let sp_pool = if start_west && !west_sp.is_empty() { &west_sp } else if !east_sp.is_empty() { &east_sp } else { &west_sp };
        let ex_pool = if start_west && !east_ex.is_empty() { &east_ex } else if !west_ex.is_empty() { &west_ex } else { &east_ex };
        if sp_pool.is_empty() || ex_pool.is_empty() {
            continue;
        }
        // Pick staggered north/south spawn & opposite-bank extract!
        let (sp_pt, sp_lbl) = sp_pool[(pick_i * 2 + 1) % sp_pool.len()];
        let (ex_pt, ex_lbl) = ex_pool[pick_i % ex_pool.len()];

        // Pick 2 intermediate loot/combat stops matching archetype!
        let mut stops_pts: Vec<([f32; 2], String)> = vec![(*sp_pt, sp_lbl.clone())];
        let loot_cands = if arch == "risk_run" && !tier1_pts.is_empty() {
            &tier1_pts
        } else if !tier2_pts.is_empty() {
            &tier2_pts
        } else {
            &tier1_pts
        };
        if !loot_cands.is_empty() {
            // Stop 1: nearest qualifying loot landmark on spawn side
            if let Some(s1) = loot_cands
                .iter()
                .filter(|(p, _)| (p[0] < mid_x) == start_west)
                .min_by(|a, b| {
                    let da = (a.0[0] - sp_pt[0]).hypot(a.0[1] - sp_pt[1]);
                    let db = (b.0[0] - sp_pt[0]).hypot(b.0[1] - sp_pt[1]);
                    da.partial_cmp(&db).unwrap_or(std::cmp::Ordering::Equal)
                })
                .or_else(|| loot_cands.first())
            {
                stops_pts.push(s1.clone());
            }
            // Stop 2: loot landmark on far side before extract
            if let Some(s2) = loot_cands
                .iter()
                .filter(|(p, _)| (p[0] < mid_x) != start_west)
                .min_by(|a, b| {
                    let da = (a.0[0] - ex_pt[0]).hypot(a.0[1] - ex_pt[1]);
                    let db = (b.0[0] - ex_pt[0]).hypot(b.0[1] - ex_pt[1]);
                    da.partial_cmp(&db).unwrap_or(std::cmp::Ordering::Equal)
                })
            {
                stops_pts.push(s2.clone());
            }
        }
        stops_pts.push((*ex_pt, ex_lbl.clone()));

        let mut waypoints: Vec<[f32; 2]> = vec![*sp_pt];
        for w in stops_pts.windows(2) {
            let n0 = nearest_node(w[0].0);
            let n1 = nearest_node(w[1].0);
            let seg = dijkstra(n0, n1, hw, mw.max(0.0));
            for pt in seg {
                if waypoints.last().map(|l| (l[0] - pt[0]).hypot(l[1] - pt[1]) > 1.5).unwrap_or(true) {
                    waypoints.push(pt);
                }
            }
        }
        waypoints.push(*ex_pt);

        let mut total_dist = 0.0f32;
        let mut min_hor = f32::INFINITY;
        let mut mil_hit: HashSet<usize> = HashSet::new();
        for i in 1..waypoints.len() {
            let a = waypoints[i - 1];
            let b = waypoints[i];
            total_dist += (b[0] - a[0]).hypot(b[1] - a[1]);
            for h in &horrors {
                min_hor = min_hor.min(pt_seg_dist(h[0], h[1], a[0], a[1], b[0], b[1]));
            }
            for (mi, m) in militias.iter().enumerate() {
                if pt_seg_dist(m[0], m[1], a[0], a[1], b[0], b[1]) < 18.0 {
                    mil_hit.insert(mi);
                }
            }
        }
        routes.push(RaiderRoute {
            name: rname.to_string(),
            archetype: arch,
            color: col,
            waypoints,
            stops: stops_pts.into_iter().map(|(_, s)| s).collect(),
            total_dist_m: total_dist,
            militia_contacts: mil_hit.len(),
            min_horror_dist_m: if min_hor.is_finite() { min_hor } else { 999.0 },
        });
    }

    routes
}
