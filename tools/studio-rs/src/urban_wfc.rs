use crate::catalogue::CELL_SIZE;
use crate::model::Scene;
use crate::road_solver::{point_in_poly, pt_seg_dist, sample_wall, RoadNetwork};
use crate::terrain::TerrainField;
use crate::wfc_solver::{local_to_world_xf, world_to_local_xf, SolvedBuilding};
use std::f32::consts::PI;

#[derive(Debug, Clone)]
pub struct AutoWall {
    pub ax: f32,
    pub az: f32,
    pub bx: f32,
    pub bz: f32,
    pub wall_type: String,
    pub kind: &'static str, // "lot" | "street" | "courtyard" | "user" | "auto_gate"
    /// Original `scene.walls` UID if this segment came from a user wall; `None` for procedural WFC walls & auto-carved gates.
    pub source_uid: Option<String>,
}

#[derive(Debug, Clone)]
pub struct AutoProp {
    pub source: &'static str,
    pub asset_id: &'static str,
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub angle: f32,
    pub scale: f32,
    pub bounds: [f32; 3],
    pub kind: &'static str,
}

#[derive(Debug, Clone, Copy)]
pub struct BayLine {
    pub ax: f32,
    pub az: f32,
    pub bx: f32,
    pub bz: f32,
}

#[derive(Debug, Clone, Copy)]
pub struct WheelStop {
    pub cx: f32,
    pub cz: f32,
    pub angle: f32,
}

#[derive(Debug, Clone)]
pub struct Roadblock {
    pub cx: f32,
    pub cz: f32,
    pub angle: f32,
    pub half_w: f32,
    pub label: String,
}

#[derive(Debug, Clone)]
pub struct ForecourtCrossover {
    pub cx: f32,
    pub cz: f32,
    pub angle: f32,
    pub width: f32,
    pub depth: f32,
    pub is_in: bool,
}

#[derive(Debug, Clone)]
pub struct StreetLamp {
    pub x: f32,
    pub z: f32,
    /// Yaw angle pointing INWARD over the road carriageway so the swan-neck lantern overhangs traffic!
    pub angle: f32,
    /// True = warm 80s sodium-vapor amber, false = cool industrial mercury-cyan
    pub warm: bool,
}

#[derive(Debug, Clone)]
pub struct TelegraphPole {
    pub x: f32,
    pub z: f32,
    /// Direction along the street; crossarm sits perpendicular to this direction
    pub street_yaw: f32,
    pub arm_h: f32,
}

#[derive(Debug, Clone)]
pub struct OverheadWire {
    pub ax: f32,
    pub ay: f32,
    pub az: f32,
    pub bx: f32,
    pub by: f32,
    pub bz: f32,
    pub sag: f32,
    /// True when ay/by are ground-relative heights on road_height; false when Endpoint B is an absolute world Y (building terminal!)
    pub b_is_abs_y: bool,
    pub thickness: f32,
}

#[derive(Debug, Clone)]
pub struct WallTerminal {
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub nx: f32,
    pub nz: f32,
}

#[derive(Debug, Clone)]
pub struct DoorPath {
    pub ax: f32,
    pub az: f32,
    pub bx: f32,
    pub bz: f32,
    pub width: f32,
}

#[derive(Debug, Clone, Default)]
pub struct UrbanContext {
    pub auto_walls: Vec<AutoWall>,
    /// M2 Unified smoothed wall/gate network (user walls + auto_walls after SDF carving, gate harmonization, inward swing, stub pruning & corner welding).
    pub resolved_walls: Vec<AutoWall>,
    /// M3 Exact door-sill-anchored paved walkways linking grass-facing doors cleanly to sidewalks & alleys.
    pub door_paths: Vec<DoorPath>,
    pub auto_props: Vec<AutoProp>,
    pub bay_lines: Vec<BayLine>,
    pub wheel_stops: Vec<WheelStop>,
    pub roadblocks: Vec<Roadblock>,
    pub forecourt_crossovers: Vec<ForecourtCrossover>,
    pub street_lamps: Vec<StreetLamp>,
    pub telegraph_poles: Vec<TelegraphPole>,
    pub overhead_wires: Vec<OverheadWire>,
    pub wall_terminals: Vec<WallTerminal>,
}

fn hash2_raw(x: f32, z: f32, salt: i32) -> u32 {
    let mut h = ((x * 3.0).round() as i32)
        .wrapping_mul(374761393)
        .wrapping_add(((z * 3.0).round() as i32).wrapping_mul(668265263))
        .wrapping_add(salt.wrapping_mul(1442695041)) as u32;
    h = (h ^ (h >> 13)).wrapping_mul(1274126177);
    h ^ (h >> 16)
}

fn poly_area(pts: &[[f32; 2]]) -> f32 {
    let mut a = 0.0f32;
    for i in 0..pts.len() {
        let p = pts[i];
        let q = pts[(i + 1) % pts.len()];
        a += p[0] * q[1] - q[0] * p[1];
    }
    a.abs() * 0.5
}

fn quads_overlap(qa: &[[f32; 2]; 4], qb: &[[f32; 2]; 4], pad: f32) -> bool {
    for quad in [qa, qb] {
        for i in 0..4 {
            let p0 = quad[i];
            let p1 = quad[(i + 1) % 4];
            let mut ax = -(p1[1] - p0[1]);
            let mut az = p1[0] - p0[0];
            let al = ax.hypot(az).max(1e-5);
            ax /= al;
            az /= al;
            let (mut min_a, mut max_a) = (f32::INFINITY, f32::NEG_INFINITY);
            let (mut min_b, mut max_b) = (f32::INFINITY, f32::NEG_INFINITY);
            for p in qa {
                let v = p[0] * ax + p[1] * az;
                min_a = min_a.min(v);
                max_a = max_a.max(v);
            }
            for p in qb {
                let v = p[0] * ax + p[1] * az;
                min_b = min_b.min(v);
                max_b = max_b.max(v);
            }
            if max_a + pad <= min_b || max_b + pad <= min_a {
                return false;
            }
        }
    }
    true
}

fn simplify_run(pts: &[[f32; 2]], tol: f32) -> Vec<[f32; 2]> {
    if pts.len() <= 2 {
        return pts.to_vec();
    }
    let a = pts[0];
    let b = *pts.last().unwrap();
    let mut max_d = 0.0f32;
    let mut idx = 0usize;
    for i in 1..(pts.len() - 1) {
        let d = pt_seg_dist(pts[i][0], pts[i][1], a[0], a[1], b[0], b[1]);
        if d > max_d {
            max_d = d;
            idx = i;
        }
    }
    if max_d > tol {
        let mut left = simplify_run(&pts[..=idx], tol);
        let right = simplify_run(&pts[idx..], tol);
        left.pop();
        left.extend(right);
        left
    } else {
        vec![a, b]
    }
}

fn line_hit_2d(a: [f32; 2], b: [f32; 2], c: [f32; 2], d: [f32; 2]) -> Option<[f32; 2]> {
    let rx = b[0] - a[0];
    let rz = b[1] - a[1];
    let sx = d[0] - c[0];
    let sz = d[1] - c[1];
    let den = rx * sz - rz * sx;
    if den.abs() < 1e-3 {
        return None;
    }
    let qpx = c[0] - a[0];
    let qpz = c[1] - a[1];
    let t = (qpx * sz - qpz * sx) / den;
    Some([a[0] + t * rx, a[1] + t * rz])
}

pub fn pt_in_crossover_obb(co: &ForecourtCrossover, wx: f32, wz: f32, pad_x: f32, pad_z: f32) -> bool {
    let dx = wx - co.cx;
    let dz = wz - co.cz;
    let c = co.angle.cos();
    let s = co.angle.sin();
    let lx = dx * c - dz * s;
    let lz = dx * s + dz * c;
    lx.abs() < co.width * 0.5 + pad_x && lz.abs() < co.depth * 0.5 + pad_z
}

pub fn seg_hits_crossover(
    ax: f32,
    az: f32,
    bx: f32,
    bz: f32,
    xovers: &[ForecourtCrossover],
    pad_x: f32,
    pad_z: f32,
) -> bool {
    if xovers.is_empty() {
        return false;
    }
    let steps = 12usize;
    for k in 0..=steps {
        let t = k as f32 / steps as f32;
        let px = ax + (bx - ax) * t;
        let pz = az + (bz - az) * t;
        if xovers
            .iter()
            .any(|co| pt_in_crossover_obb(co, px, pz, pad_x, pad_z))
        {
            return true;
        }
    }
    false
}

pub fn count_forecourt_wall_crossings(urban: &UrbanContext) -> usize {
    urban
        .auto_walls
        .iter()
        .filter(|w| seg_hits_crossover(w.ax, w.az, w.bx, w.bz, &urban.forecourt_crossovers, 0.5, 0.9))
        .count()
}

pub fn solve_urban_context(
    scene: &Scene,
    buildings: &[SolvedBuilding],
    net: &mut RoadNetwork,
    terrain: &TerrainField,
    flush_aprons: &[crate::wfc_solver::FlushShopApron],
) -> UrbanContext {
    let urban_salt = (scene.seed as i32).wrapping_mul(97);
    let hash2 = |x: f32, z: f32, salt: i32| hash2_raw(x, z, salt.wrapping_add(urban_salt));
    let mut ctx = UrbanContext::default();

    let mut user_wall_segs: Vec<([f32; 2], [f32; 2])> = Vec::new();
    for w in &scene.walls {
        // Promoted auto-walls (`auto_wall_*`) replace an existing procedural segment via `suppressed_auto_walls`;
        // excluding them from `user_wall_segs` prevents adjacent street/lot auto-wall runs from breaking or changing material on click!
        if w.uid.starts_with("auto_wall_") {
            continue;
        }
        let pts = sample_wall(w, 2.0);
        for i in 1..pts.len() {
            user_wall_segs.push((pts[i - 1], pts[i]));
        }
    }

    struct RoadSeg {
        ax: f32,
        az: f32,
        bx: f32,
        bz: f32,
        half_w: f32,
        sw: f32,
    }
    let mut all_road_segs: Vec<RoadSeg> = Vec::new();
    let mut all_path_segs: Vec<RoadSeg> = Vec::new();
    for r in &net.roads {
        for i in 1..r.pts.len() {
            let seg = RoadSeg {
                ax: r.pts[i - 1][0],
                az: r.pts[i - 1][1],
                bx: r.pts[i][0],
                bz: r.pts[i][1],
                half_w: r.half_w,
                sw: r.sidewalk_w,
            };
            if r.is_pavement_band {
                all_path_segs.push(seg);
            } else {
                all_road_segs.push(seg);
            }
        }
    }

    let water_polys: Vec<&Vec<[f32; 2]>> = net
        .closed_zones
        .iter()
        .filter(|z| z.gt.water)
        .map(|z| &z.pts)
        .collect();
    let mut water_open: Vec<([f32; 2], [f32; 2], f32)> = Vec::new();
    for o in &net.other_open {
        if !o.gt.water {
            continue;
        }
        for i in 1..o.pts.len() {
            water_open.push((o.pts[i - 1], o.pts[i], o.half_w));
        }
    }

    let mut building_doors: Vec<[f32; 2]> = Vec::new();
    for b in buildings {
        for e in &b.edges {
            if e.has_door || e.module == "roller_shutter" || e.has_stairs {
                building_doors.push(local_to_world_xf(&b.xform, e.wx, e.wz));
            }
        }
    }

    let near_building = |wx: f32, wz: f32, pad: f32, for_wall: bool| -> Option<usize> {
        for (bi, b) in buildings.iter().enumerate() {
            let wb = b.world_bounds;
            let extra = if for_wall && b.forecourt.is_some() {
                pad + 6.0
            } else {
                pad + 1.0
            };
            if wx < wb.x0 - extra || wx > wb.x1 + extra || wz < wb.z0 - extra || wz > wb.z1 + extra {
                continue;
            }
            let [lx, lz] = world_to_local_xf(&b.xform, wx, wz);
            for c in &b.cells {
                let cx = (c.gx as f32 + 0.5) * CELL_SIZE;
                let cz = (c.gz as f32 + 0.5) * CELL_SIZE;
                if (lx - cx).abs() <= CELL_SIZE * 0.5 + pad && (lz - cz).abs() <= CELL_SIZE * 0.5 + pad {
                    return Some(bi);
                }
            }
            if let Some(fc) = &b.forecourt {
                let sd = b.street_dir;
                let ex_x = if for_wall { (sd.dx.abs() as f32) * 4.2 + 2.4 } else { 0.0 };
                let ex_z = if for_wall { (sd.dz.abs() as f32) * 4.2 + 2.4 } else { 0.0 };
                let sx = if for_wall { sd.dx as f32 * 1.8 } else { 0.0 };
                let sz = if for_wall { sd.dz as f32 * 1.8 } else { 0.0 };
                if (lx - (fc.cx + sx)).abs() <= fc.cw * 0.5 + pad + ex_x
                    && (lz - (fc.cz + sz)).abs() <= fc.cd * 0.5 + pad + ex_z
                {
                    return Some(bi);
                }
            }
        }
        None
    };

    let near_road_sw = |wx: f32, wz: f32, extra: f32| -> bool {
        all_road_segs
            .iter()
            .any(|s| pt_seg_dist(wx, wz, s.ax, s.az, s.bx, s.bz) < s.half_w + s.sw + extra)
            || all_path_segs
                .iter()
                .any(|s| pt_seg_dist(wx, wz, s.ax, s.az, s.bx, s.bz) < s.half_w + 0.85 + extra)
            || net.end_caps.iter().any(|ec| {
                let rx = wx - ec.cx;
                let rz = wz - ec.cz;
                let fwd = rx * ec.dx + rz * ec.dz;
                let lat = (-rx * ec.dz + rz * ec.dx).abs();
                fwd >= -0.5 - extra
                    && fwd <= ec.sidewalk_w.max(2.2) + 0.5 + extra
                    && lat <= ec.half_w + ec.sidewalk_w + extra
            })
    };

    let dist_nearest_road = |wx: f32, wz: f32| -> f32 {
        let mut best = f32::INFINITY;
        for s in &all_road_segs {
            let d = (pt_seg_dist(wx, wz, s.ax, s.az, s.bx, s.bz) - s.half_w).max(0.0);
            if d < best {
                best = d;
            }
        }
        best
    };

    let near_water = |wx: f32, wz: f32, pad: f32| -> bool {
        for poly in &water_polys {
            if point_in_poly(wx, wz, poly) {
                return true;
            }
            for i in 0..poly.len() {
                let a = poly[i];
                let b = poly[(i + 1) % poly.len()];
                if pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) < pad {
                    return true;
                }
            }
        }
        for &(a, b, hw) in &water_open {
            if pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) < hw + pad {
                return true;
            }
        }
        false
    };

    let near_any_wall = |wx: f32, wz: f32, pad: f32, auto_walls: &[AutoWall]| -> bool {
        if user_wall_segs
            .iter()
            .any(|&(a, b)| pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) < pad)
        {
            return true;
        }
        auto_walls
            .iter()
            .any(|w| pt_seg_dist(wx, wz, w.ax, w.az, w.bx, w.bz) < pad)
    };

    let near_door = |wx: f32, wz: f32, pad: f32| -> bool {
        building_doors
            .iter()
            .any(|d| (wx - d[0]).hypot(wz - d[1]) < pad)
    };

    let near_placed_prop = |wx: f32, wz: f32, r: f32, auto_props: &[AutoProp]| -> bool {
        for p in &scene.props {
            let pr = p.bounds[0].max(p.bounds[2]) * 0.5 * p.scale;
            if (wx - p.x).hypot(wz - p.z) < pr + r {
                return true;
            }
        }
        for p in auto_props {
            let pr = p.bounds[0].max(p.bounds[2]) * 0.5 * p.scale;
            if (wx - p.x).hypot(wz - p.z) < pr + r {
                return true;
            }
        }
        false
    };

    let emit_wall_with_gate = |auto_walls: &mut Vec<AutoWall>,
                               ax: f32,
                               az: f32,
                               bx: f32,
                               bz: f32,
                               wt: &str,
                               gt: Option<&str>,
                               gw: f32,
                               kind: &'static str| {
        let len = (bx - ax).hypot(bz - az);
        if len < 1.4 {
            return;
        }
        let Some(gate_type) = gt else {
            auto_walls.push(AutoWall { ax, az, bx, bz, wall_type: wt.to_string(), kind, source_uid: None });
            return;
        };
        if len < gw + 1.6 {
            auto_walls.push(AutoWall { ax, az, bx, bz, wall_type: wt.to_string(), kind, source_uid: None });
            return;
        }
        let ux = (bx - ax) / len;
        let uz = (bz - az) / len;
        let g0 = (len - gw) * 0.5;
        let g1 = g0 + gw;
        if g0 >= 0.8 {
            auto_walls.push(AutoWall {
                ax,
                az,
                bx: ax + ux * g0,
                bz: az + uz * g0,
                wall_type: wt.to_string(),
                kind,
                source_uid: None,
            });
        }
        if gate_type != "open" {
            auto_walls.push(AutoWall {
                ax: ax + ux * g0,
                az: az + uz * g0,
                bx: ax + ux * g1,
                bz: az + uz * g1,
                wall_type: gate_type.to_string(),
                kind,
                source_uid: None,
            });
        }
        if len - g1 >= 0.8 {
            auto_walls.push(AutoWall {
                ax: ax + ux * g1,
                az: az + uz * g1,
                bx,
                bz,
                wall_type: wt.to_string(),
                kind,
                source_uid: None,
            });
        }
    };

    // 1. Tactical Roadblocks snapped perpendicular across roads
    for m in &scene.markers {
        if m.kind != "roadblock" {
            continue;
        }
        let mut best_d = f32::INFINITY;
        let mut best_pt = [m.x, m.z];
        let mut best_ang = 0.0f32;
        let mut best_hw = 4.2f32;
        for s in &all_road_segs {
            let vx = s.bx - s.ax;
            let vz = s.bz - s.az;
            let l2 = vx * vx + vz * vz;
            let t = if l2 > 1e-6 {
                (((m.x - s.ax) * vx + (m.z - s.az) * vz) / l2).clamp(0.0, 1.0)
            } else {
                0.0
            };
            let qx = s.ax + vx * t;
            let qz = s.az + vz * t;
            let d = (m.x - qx).hypot(m.z - qz);
            if d < best_d {
                best_d = d;
                best_pt = [qx, qz];
                best_ang = vx.atan2(vz);
                best_hw = s.half_w;
            }
        }
        let (mut cx, mut cz, angle, half_w) = if best_d < 12.0 {
            (best_pt[0], best_pt[1], best_ang, best_hw)
        } else {
            (m.x, m.z, 0.0, 4.2)
        };
        // M24/KJ4: Never drop a tactical roadblock right in the middle of a road junction!
        // Slide it cleanly along the road axis toward the side with maximum clearance from ALL junctions!
        let min_jc_margin = |px: f32, pz: f32| -> f32 {
            net.junctions
                .iter()
                .map(|oj| (px - oj.x).hypot(pz - oj.z) - oj.radius)
                .fold(f32::INFINITY, f32::min)
        };
        if min_jc_margin(cx, cz) < 7.2 {
            let tx = angle.sin();
            let tz = angle.cos();
            let mut best_cand = (cx, cz, min_jc_margin(cx, cz));
            for step in [4.0f32, 7.0, 10.0, 13.0] {
                for sign in [-1.0f32, 1.0f32] {
                    let px = cx + tx * sign * step;
                    let pz = cz + tz * sign * step;
                    let m_val = min_jc_margin(px, pz);
                    if m_val > best_cand.2 {
                        best_cand = (px, pz, m_val);
                    }
                }
            }
            cx = best_cand.0;
            cz = best_cand.1;
        }
        ctx.roadblocks.push(Roadblock {
            cx,
            cz,
            angle,
            half_w,
            label: m.label.clone(),
        });
    }

    // 1B. Gas Station Forecourt Entry (IN) & Exit (OUT) Crossovers + Dropped Kerbs!
    let mut fc_world_centers: Vec<[f32; 2]> = Vec::new();
    let in_co_obb = |co: &ForecourtCrossover, wx: f32, wz: f32, pad_x: f32, pad_z: f32| -> bool {
        let dx = wx - co.cx;
        let dz = wz - co.cz;
        let c = co.angle.cos();
        let s = co.angle.sin();
        let lx = dx * c - dz * s;
        let lz = dx * s + dz * c;
        lx.abs() < co.width * 0.5 + pad_x && lz.abs() < co.depth * 0.5 + pad_z
    };
    let clip_kerbs = |kerbs: &mut [crate::road_solver::KerbRun], co: &ForecourtCrossover| {
        for kr in kerbs {
            for i in 0..(kr.inner.len().saturating_sub(1)) {
                if !kr.flags[i] {
                    continue;
                }
                let mx = (kr.inner[i][0] + kr.inner[i + 1][0] + kr.outer[i][0] + kr.outer[i + 1][0]) * 0.25;
                let mz = (kr.inner[i][1] + kr.inner[i + 1][1] + kr.outer[i][1] + kr.outer[i + 1][1]) * 0.25;
                if in_co_obb(co, mx, mz, 0.55, 1.1)
                    || in_co_obb(co, kr.inner[i][0], kr.inner[i][1], 0.35, 0.8)
                    || in_co_obb(co, kr.inner[i + 1][0], kr.inner[i + 1][1], 0.35, 0.8)
                {
                    kr.flags[i] = false;
                }
            }
        }
    };
    for b in buildings {
        let Some(fc) = &b.forecourt else { continue };
        let [fcx, fcz] = local_to_world_xf(&b.xform, fc.cx, fc.cz);
        fc_world_centers.push([fcx, fcz]);
        let mut best_d = f32::INFINITY;
        let mut best_seg_idx: Option<usize> = None;
        let mut best_proj = [fcx, fcz];
        for (si, s) in all_road_segs.iter().enumerate() {
            if s.sw < 2.0 {
                continue;
            }
            let vx = s.bx - s.ax;
            let vz = s.bz - s.az;
            let l2 = vx * vx + vz * vz;
            let t = if l2 > 1e-6 {
                (((fcx - s.ax) * vx + (fcz - s.az) * vz) / l2).clamp(0.0, 1.0)
            } else {
                0.0
            };
            let qx = s.ax + vx * t;
            let qz = s.az + vz * t;
            let d = (fcx - qx).hypot(fcz - qz) - s.half_w;
            if d < best_d {
                best_d = d;
                best_seg_idx = Some(si);
                best_proj = [qx, qz];
            }
        }
        if let Some(si) = best_seg_idx {
            if best_d < 14.0 {
                let s = &all_road_segs[si];
                let mut tx = s.bx - s.ax;
                let mut tz = s.bz - s.az;
                let tl = tx.hypot(tz).max(1e-5);
                tx /= tl;
                tz /= tl;
                let mut nx = fcx - best_proj[0];
                let mut nz = fcz - best_proj[1];
                let nl = nx.hypot(nz).max(1e-5);
                nx /= nl;
                nz /= nl;
                let sw = s.sw.max(2.2);
                let cross_depth = sw + (best_d - sw + 1.4).max(1.8);
                for (u_off, is_in) in [(-4.0f32, true), (4.0f32, false)] {
                    let rx = best_proj[0] + tx * u_off + nx * (s.half_w + cross_depth * 0.5 - 0.15);
                    let rz = best_proj[1] + tz * u_off + nz * (s.half_w + cross_depth * 0.5 - 0.15);
                    let co = ForecourtCrossover {
                        cx: rx,
                        cz: rz,
                        angle: nx.atan2(nz),
                        width: 4.5,
                        depth: cross_depth,
                        is_in,
                    };
                    clip_kerbs(&mut net.kerb_runs, &co);
                    ctx.forecourt_crossovers.push(co);
                }
                // Optional perpendicular corner exit street (e.g. Star Ln south of Waterworks Gas!)
                let mut best_cd = f32::INFINITY;
                let mut best_ci: Option<usize> = None;
                let mut best_cp = [fcx, fcz];
                for (ci, cs2) in all_road_segs.iter().enumerate() {
                    if cs2.sw < 2.0 {
                        continue;
                    }
                    let mut sx = cs2.bx - cs2.ax;
                    let mut sz = cs2.bz - cs2.az;
                    let sl = sx.hypot(sz).max(1e-5);
                    sx /= sl;
                    sz /= sl;
                    if (sx * tx + sz * tz).abs() > 0.45 {
                        continue;
                    }
                    let vx = cs2.bx - cs2.ax;
                    let vz = cs2.bz - cs2.az;
                    let l2 = vx * vx + vz * vz;
                    let t = if l2 > 1e-6 {
                        (((fcx - cs2.ax) * vx + (fcz - cs2.az) * vz) / l2).clamp(0.0, 1.0)
                    } else {
                        0.0
                    };
                    let qx = cs2.ax + vx * t;
                    let qz = cs2.az + vz * t;
                    let d = (fcx - qx).hypot(fcz - qz) - cs2.half_w;
                    if d < best_cd && d < 16.5 {
                        best_cd = d;
                        best_ci = Some(ci);
                        best_cp = [qx, qz];
                    }
                }
                if let Some(ci) = best_ci {
                    let cs2 = &all_road_segs[ci];
                    let mut cnx = fcx - best_cp[0];
                    let mut cnz = fcz - best_cp[1];
                    let cnl = cnx.hypot(cnz).max(1e-5);
                    cnx /= cnl;
                    cnz /= cnl;
                    let sw2 = cs2.sw.max(2.2);
                    let depth2 = sw2 + (best_cd - sw2 + 1.2).clamp(1.8, 5.5);
                    let co2 = ForecourtCrossover {
                        cx: best_cp[0] + cnx * (cs2.half_w + depth2 * 0.5 - 0.15),
                        cz: best_cp[1] + cnz * (cs2.half_w + depth2 * 0.5 - 0.15),
                        angle: cnx.atan2(cnz),
                        width: 4.8,
                        depth: depth2,
                        is_in: false,
                    };
                    clip_kerbs(&mut net.kerb_runs, &co2);
                    ctx.forecourt_crossovers.push(co2);
                }
            }
        }
    }

    // 2. WFC Outdoor Lots: Non-Rectangular Car Parks, Industrial Yards, Plazas, Common Parks & Residential Gardens
    //    (Lots with `no_auto_wfc == true` already have explicit architectural fences & gates from the estate planner,
    //     so we skip duplicate perimeter auto-walls while STILL populating sheds, trees, park benches, lamps & carpark stalls!)
    let lot_zones: Vec<_> = net
        .closed_zones
        .iter()
        .filter(|z| z.gt.lot_kind.is_some() && z.pts.len() >= 3)
        .collect();
    let mut lot_gate_centers: Vec<[f32; 2]> = Vec::new();

    for lz in &lot_zones {
        let pts = &lz.pts;
        let kind = lz.gt.lot_kind.unwrap();
        let area = poly_area(pts);
        if area < 24.0 {
            continue;
        }
        let (mut x0, mut x1, mut z0, mut z1) =
            (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
        let (mut cx, mut cz) = (0.0f32, 0.0f32);
        for p in pts {
            cx += p[0];
            cz += p[1];
            x0 = x0.min(p[0]);
            x1 = x1.max(p[0]);
            z0 = z0.min(p[1]);
            z1 = z1.max(p[1]);
        }
        cx /= pts.len() as f32;
        cz /= pts.len() as f32;
        let seed = hash2(cx, cz, 7);

        // Identify owning / closest building to specialize walls, gates & outdoor storage props!
        let owner_bldg: Option<&SolvedBuilding> = buildings
            .iter()
            .find(|b| point_in_poly(b.world_bounds.cx, b.world_bounds.cz, pts))
            .or_else(|| {
                buildings
                    .iter()
                    .map(|b| (b, (b.world_bounds.cx - cx).hypot(b.world_bounds.cz - cz)))
                    .filter(|(_, d)| *d < 18.0)
                    .min_by(|a, b| a.1.partial_cmp(&b.1).unwrap_or(std::cmp::Ordering::Equal))
                    .map(|(b, _)| b)
            });
        let is_dock_yard = lz.gt.id == "dock_apron";
        let is_comm_yard = kind == "yard"
            && !is_dock_yard
            && owner_bldg
                .map(|b| !b.spec.industrial && !b.spec.is_residential)
                .unwrap_or(false);
        let is_church_garden = kind == "garden"
            && owner_bldg.map(|b| b.spec.is_church).unwrap_or(false);

        let lot_wt = match kind {
            "carpark" => if seed % 3 == 0 { "knee_rail" } else { "short_wall" },
            "yard" if is_dock_yard => if seed % 2 == 0 { "precast_wall" } else { "palisade_fence" },
            "yard" if is_comm_yard => match seed % 3 {
                0 => "brick_wall",
                1 => "stone_wall",
                _ => "short_wall",
            },
            "yard" => match seed % 4 {
                0 => "palisade_fence",
                1 => "precast_wall",
                2 => "corrugated_fence",
                _ => "mesh_fence",
            },
            "plaza" => if seed % 2 == 0 { "brick_pier_railings" } else { "stone_wall" },
            _ if is_church_garden => if seed % 2 == 0 { "stone_wall" } else { "brick_pier_railings" },
            _ => match seed % 4 {
                0 => "timber_fence",
                1 => "short_wall",
                2 => "privet_hedge",
                _ => "stone_wall",
            },
        };
        let lot_gt = match kind {
            "carpark" => "open",
            "yard" if is_comm_yard => if seed % 2 == 0 { "yard_gate" } else { "iron_gate" },
            "yard" => "yard_gate",
            "plaza" => "iron_gate",
            _ if is_church_garden => "iron_gate",
            _ => "garden_gate",
        };
        let lot_gw = match kind {
            "carpark" => 5.6,
            "yard" if is_comm_yard => 4.2,
            "yard" => 5.2,
            "plaza" => 3.2,
            _ if is_church_garden => 3.2,
            _ => 2.1,
        };

        let mut gate_center: Option<[f32; 2]> = None;

        // Detect ALL vehicular access roads (`alley_lane` / `road_tarmac`) entering or terminating at this Car Park / Forecourt!
        // Returns `(entry_pt_on_edge_or_tip, inward_unit_dir)` so carpark aisles align straight with the incoming road
        // and the entry throat stays 100% clear of fences, bays, parked cars, trees & props!
        let mut road_entries: Vec<([f32; 2], [f32; 2])> = Vec::new();
        if matches!(kind, "carpark" | "yard") {
            for r in &net.roads {
                if r.is_pavement_band || r.pts.len() < 2 {
                    continue;
                }
                let n = r.pts.len();
                let tips = [(r.pts[0], r.pts[1]), (r.pts[n - 1], r.pts[n - 2])];
                for (tip, prev) in tips {
                    let mut dx = tip[0] - prev[0];
                    let mut dz = tip[1] - prev[1];
                    let dl = dx.hypot(dz).max(1e-5);
                    dx /= dl;
                    dz /= dl;
                    // Check if road tip sits inside this lot OR points cleanly into this lot within 3.8m of its perimeter
                    let inside = point_in_poly(tip[0], tip[1], pts);
                    let ahead = [tip[0] + dx * 2.8, tip[1] + dz * 2.8];
                    let enters = inside || point_in_poly(ahead[0], ahead[1], pts);
                    if enters {
                        let ep = if inside { tip } else { [tip[0] + dx * 1.4, tip[1] + dz * 1.4] };
                        if !road_entries.iter().any(|(o, _)| (o[0] - ep[0]).hypot(o[1] - ep[1]) < 4.5) {
                            road_entries.push((ep, [dx, dz]));
                        }
                    }
                }
            }
        }
        let in_road_entry_throat = |wx: f32, wz: f32, extra_w: f32| -> bool {
            road_entries.iter().any(|&(ep, dir)| {
                let rx = wx - ep[0];
                let rz = wz - ep[1];
                let fwd = rx * dir[0] + rz * dir[1];
                let lat = (-rx * dir[1] + rz * dir[0]).abs();
                (rx.hypot(rz) < 4.6 + extra_w) || (fwd >= -2.5 && fwd <= 9.2 && lat <= 3.1 + extra_w)
            })
        };

        if !lz.no_auto_wfc {
        struct CandRun {
            ax: f32,
            az: f32,
            bx: f32,
            bz: f32,
            len: f32,
            road_dist: f32,
        }
        let mut cands: Vec<CandRun> = Vec::new();
        for i in 0..pts.len() {
            let a = pts[i];
            let b = pts[(i + 1) % pts.len()];
            let seg_len = (b[0] - a[0]).hypot(b[1] - a[1]);
            if seg_len < 2.2 {
                continue;
            }
            let steps = ((seg_len / 1.1).round() as usize).max(4);
            let mut run_start: Option<f32> = None;
            let mut flush = |end_t: f32, rs: &mut Option<f32>| {
                if let Some(st) = rs.take() {
                    let ra = [a[0] + (b[0] - a[0]) * st, a[1] + (b[1] - a[1]) * st];
                    let rb = [a[0] + (b[0] - a[0]) * end_t, a[1] + (b[1] - a[1]) * end_t];
                    let rl = (rb[0] - ra[0]).hypot(rb[1] - ra[1]);
                    if rl >= 2.0 {
                        let rd = dist_nearest_road((ra[0] + rb[0]) * 0.5, (ra[1] + rb[1]) * 0.5);
                        cands.push(CandRun {
                            ax: ra[0],
                            az: ra[1],
                            bx: rb[0],
                            bz: rb[1],
                            len: rl,
                            road_dist: rd,
                        });
                    }
                }
            };
            for k in 0..steps {
                let t0 = k as f32 / steps as f32;
                let t1 = (k + 1) as f32 / steps as f32;
                let tm = (t0 + t1) * 0.5;
                let p0x = a[0] + (b[0] - a[0]) * t0;
                let p0z = a[1] + (b[1] - a[1]) * t0;
                let p1x = a[0] + (b[0] - a[0]) * t1;
                let p1z = a[1] + (b[1] - a[1]) * t1;
                let mx = a[0] + (b[0] - a[0]) * tm;
                let mz = a[1] + (b[1] - a[1]) * tm;
                let blocked = scene.markers.iter().any(|m|m.kind=="player_spawn"
                        && (m.x-mx).abs()<8.1 && (m.z-mz).abs()<6.2)
                    || near_building(mx, mz, 0.55, true).is_some()
                    || near_road_sw(mx, mz, 0.35)
                    || near_road_sw(p0x, p0z, 0.25)
                    || near_road_sw(p1x, p1z, 0.25)
                    || in_road_entry_throat(mx, mz, 0.6)
                    || ctx.forecourt_crossovers.iter().any(|co| in_co_obb(co, mx, mz, 0.95, 2.4))
                    || near_water(mx, mz, 0.4)
                    || near_any_wall(mx, mz, 1.35, &ctx.auto_walls);
                if !blocked {
                    if run_start.is_none() {
                        run_start = Some(t0);
                    }
                } else {
                    flush(t0, &mut run_start);
                }
            }
            flush(1.0, &mut run_start);
        }

        let mut gate_idx: Option<usize> = None;
        let mut best_rd = f32::INFINITY;
        for (i, cr) in cands.iter().enumerate() {
            if cr.len >= lot_gw + 1.2 && cr.road_dist < best_rd {
                best_rd = cr.road_dist;
                gate_idx = Some(i);
            }
        }
        let mut cp_flank_gates = 0usize;
        for (i, cr) in cands.iter().enumerate() {
            // Use authentic low front garden wall / hedge / railings on road-facing residential boundaries!
            let seg_wt = if kind == "garden" && cr.road_dist < 4.5 {
                match seed % 3 {
                    0 => "short_wall",
                    1 => "privet_hedge",
                    _ => "brick_pier_railings",
                }
            } else {
                lot_wt
            };
            if Some(i) == gate_idx {
                let gc = [(cr.ax + cr.bx) * 0.5, (cr.az + cr.bz) * 0.5];
                gate_center = Some(gc);
                lot_gate_centers.push(gc);
                emit_wall_with_gate(&mut ctx.auto_walls, cr.ax, cr.az, cr.bx, cr.bz, seg_wt, Some(lot_gt), lot_gw, "lot");
            } else if kind == "carpark" && cp_flank_gates < 2 && cr.len >= 12.0 {
                // M9: Ensure large standalone carparks have pedestrian flank exits on non-driveway sides!
                cp_flank_gates += 1;
                emit_wall_with_gate(&mut ctx.auto_walls, cr.ax, cr.az, cr.bx, cr.bz, seg_wt, Some("iron_gate"), 2.8, "lot");
            } else {
                ctx.auto_walls.push(AutoWall {
                    ax: cr.ax,
                    az: cr.az,
                    bx: cr.bx,
                    bz: cr.bz,
                    wall_type: seg_wt.to_string(),
                    kind: "lot",
                    source_uid: None,
                });
            }
        }
        }

        let lot_spot_clear = |wx: f32, wz: f32, r: f32, auto_walls: &[AutoWall], auto_props: &[AutoProp]| -> bool {
            if !point_in_poly(wx, wz, pts) {
                return false;
            }
            if near_building(wx, wz, r + 0.6, false).is_some() {
                return false;
            }
            if near_road_sw(wx, wz, r + 0.25) {
                return false;
            }
            if near_water(wx, wz, r + 0.5) {
                return false;
            }
            if near_any_wall(wx, wz, r + 0.35, auto_walls) {
                return false;
            }
            if near_door(wx, wz, r + 2.2) {
                return false;
            }
            if let Some(gc) = gate_center {
                if (wx - gc[0]).hypot(wz - gc[1]) < 4.5 {
                    return false;
                }
            }
            if in_road_entry_throat(wx, wz, r * 0.45) {
                return false;
            }
            if near_placed_prop(wx, wz, r, auto_props) {
                return false;
            }
            true
        };

        if kind == "carpark" {
            // Arbitrary Non-Rectangular Polygon WFC Car Park Packer
            let mut poly = pts.clone();
            let mut s_area = 0.0f32;
            for i in 0..poly.len() {
                let a = poly[i];
                let b = poly[(i + 1) % poly.len()];
                s_area += a[0] * b[1] - b[0] * a[1];
            }
            if s_area < 0.0 {
                poly.reverse();
            }

            let bay_w = 2.68f32;
            let bay_d = 4.85f32;
            let aisle_w = 6.0f32; // UK BS 8300 / IStructE 6.0m full road-width driving lane between rows!
            struct PlacedBay {
                stall: [[f32; 2]; 4],
                aisle: [[f32; 2]; 4],
                bx: f32,
                bz: f32,
            }
            let mut placed_bays: Vec<PlacedBay> = Vec::new();

            let mut try_place_bay = |bx: f32, bz: f32, tx: f32, tz: f32, inx: f32, inz: f32, tag: i32| {
                let hw = bay_w * 0.46;
                let hd = bay_d * 0.48;
                let stall = [
                    [bx - tx * hw - inx * hd, bz - tz * hw - inz * hd],
                    [bx + tx * hw - inx * hd, bz + tz * hw - inz * hd],
                    [bx + tx * hw + inx * hd, bz + tz * hw + inz * hd],
                    [bx - tx * hw + inx * hd, bz - tz * hw + inz * hd],
                ];
                let a_near = bay_d * 0.5 + 0.15;
                let a_far = bay_d * 0.5 + aisle_w - 0.15;
                let ahw = bay_w * 0.42;
                let aisle = [
                    [bx - tx * ahw + inx * a_near, bz - tz * ahw + inz * a_near],
                    [bx + tx * ahw + inx * a_near, bz + tz * ahw + inz * a_near],
                    [bx + tx * ahw + inx * a_far, bz + tz * ahw + inz * a_far],
                    [bx - tx * ahw + inx * a_far, bz - tz * ahw + inz * a_far],
                ];
                if !point_in_poly(bx, bz, &poly) {
                    return;
                }
                for [qx, qz] in stall {
                    if !point_in_poly(qx, qz, &poly)
                        || near_building(qx, qz, 0.75, false).is_some()
                        || near_road_sw(qx, qz, 0.25)
                        || near_water(qx, qz, 0.5)
                    {
                        return;
                    }
                }
                if let Some(gc) = gate_center {
                    if (bx - gc[0]).hypot(bz - gc[1]) < 4.8 {
                        return;
                    }
                }
                if in_road_entry_throat(bx, bz, 0.35) {
                    return;
                }
                for d_chk in [bay_d * 0.5 + 2.8, bay_d * 0.5 + aisle_w - 0.5] {
                    let ax = bx + inx * d_chk;
                    let az = bz + inz * d_chk;
                    if !point_in_poly(ax, az, &poly)
                        || near_building(ax, az, 0.65, false).is_some()
                        || near_water(ax, az, 0.4)
                    {
                        return;
                    }
                }
                for pb in &placed_bays {
                    if quads_overlap(&stall, &pb.stall, 0.04)
                        || quads_overlap(&stall, &pb.aisle, 0.08)
                        || quads_overlap(&aisle, &pb.stall, 0.08)
                    {
                        return;
                    }
                }
                placed_bays.push(PlacedBay { stall, aisle, bx, bz });
                for side in [-0.5f32, 0.5f32] {
                    let lx = bx + tx * (side * bay_w);
                    let lz = bz + tz * (side * bay_w);
                    ctx.bay_lines.push(BayLine {
                        ax: lx - inx * (bay_d * 0.48),
                        az: lz - inz * (bay_d * 0.48),
                        bx: lx + inx * (bay_d * 0.48),
                        bz: lz + inz * (bay_d * 0.48),
                    });
                }
                // M20: Crisp transverse rear bay header line framing each U-stall cleanly
                ctx.bay_lines.push(BayLine {
                    ax: bx - tx * (bay_w * 0.50) - inx * (bay_d * 0.48),
                    az: bz - tz * (bay_w * 0.50) - inz * (bay_d * 0.48),
                    bx: bx + tx * (bay_w * 0.50) - inx * (bay_d * 0.48),
                    bz: bz + tz * (bay_w * 0.50) - inz * (bay_d * 0.48),
                });
                let bay_yaw = inx.atan2(inz);
                // M20: Set wheel-stop cleanly near rear bay header (`0.40 * bay_d`) and offset parked car +0.34m forward
                // so tyres & bumpers stop cleanly AT the wheel-stop instead of rolling over it!
                ctx.wheel_stops.push(WheelStop {
                    cx: bx - inx * (bay_d * 0.40),
                    cz: bz - inz * (bay_d * 0.40),
                    angle: bay_yaw,
                });
                let h = hash2(bx, bz, 19 + tag * 11);
                if (h % 100) < 52 && !near_placed_prop(bx, bz, 1.85, &ctx.auto_props) {
                    let is_van = (h % 5) == 0;
                    let jitter = ((h % 11) as f32 - 5.0) * 0.012;
                    let flip = if (h & 8) != 0 { PI } else { 0.0 };
                    let car_fwd = if is_van { 0.26 } else { 0.22 };
                    ctx.auto_props.push(AutoProp {
                        source: "prop",
                        asset_id: if is_van { "van" } else { "saloon" },
                        x: bx + inx * car_fwd,
                        y: 0.0,
                        z: bz + inz * car_fwd,
                        angle: bay_yaw + flip + jitter,
                        scale: 1.0,
                        bounds: if is_van { [2.15, 2.36, 4.9] } else { [2.0, 1.5, 4.6] },
                        kind: "carpark_car",
                    });
                }
            };

            // Clean Parallel Multi-Row Car Park Layout (BS 8300: 4.85m bays + 6.0m driving aisles -> 16.0m double-row modules!)
            // If a vehicular access road drives straight into this carpark, align rows PARALLEL to that road's
            // inward direction so vehicles glide straight off the road directly down the 6.0m center driving aisle!
            let mut edges: Vec<([f32; 2], [f32; 2], f32, f32)> = Vec::new();
            for i in 0..poly.len() {
                let a = poly[i];
                let b = poly[(i + 1) % poly.len()];
                let len = (b[0] - a[0]).hypot(b[1] - a[1]);
                if len >= 4.0 {
                    let tx = (b[0] - a[0]) / len;
                    let tz = (b[1] - a[1]) / len;
                    let mx = (a[0] + b[0]) * 0.5;
                    let mz = (a[1] + b[1]) * 0.5;
                    let r_bonus = if near_road_sw(mx, mz, 5.0) { 12.0 } else { 0.0 };
                    let entry_bonus = if let Some(&(_, edir)) = road_entries.first() {
                        (tx * edir[0] + tz * edir[1]).abs() * 28.0
                    } else {
                        0.0
                    };
                    edges.push((a, b, len, len + r_bonus + entry_bonus));
                }
            }
            edges.sort_by(|e1, e2| e2.3.partial_cmp(&e1.3).unwrap_or(std::cmp::Ordering::Equal));

            let (ux, uz) = if let Some(&(a, b, len, _)) = edges.first() {
                ((b[0] - a[0]) / len, (b[1] - a[1]) / len)
            } else {
                (1.0f32, 0.0f32)
            };
            let vx = -uz;
            let vz = ux;

            let (mut u_min, mut u_max, mut v_min, mut v_max) =
                (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
            for p in &poly {
                let du = (p[0] - cx) * ux + (p[1] - cz) * uz;
                let dv = (p[0] - cx) * vx + (p[1] - cz) * vz;
                u_min = u_min.min(du);
                u_max = u_max.max(du);
                v_min = v_min.min(dv);
                v_max = v_max.max(dv);
            }

            let u_span = u_max - u_min;
            let v_span = v_max - v_min;
            let mut tag = 0i32;

            // Helper to lay out one neat horizontal row of bays along `(ux, uz)` at cross-coord `v_row` facing `dir * (vx, vz)`
            let mut place_row = |v_row: f32, dir: f32, u_pad_start: f32, u_pad_end: f32| {
                let avail_u = (u_max - u_pad_end) - (u_min + u_pad_start);
                let n_slots = (avail_u / bay_w).floor() as i32;
                if n_slots < 1 {
                    return;
                }
                let rem = avail_u - n_slots as f32 * bay_w;
                let u0 = u_min + u_pad_start + rem * 0.5;
                for si in 0..n_slots {
                    let u = u0 + (si as f32 + 0.5) * bay_w;
                    let bx = cx + ux * u + vx * v_row;
                    let bz = cz + uz * u + vz * v_row;
                    try_place_bay(bx, bz, ux, uz, vx * dir, vz * dir, tag);
                    tag += 1;
                }
            };

            let edge_pad = 0.65 + bay_d * 0.5; // 3.075m from outer boundary to bay center
            let module_v = 2.0 * bay_d + aisle_w + 0.30; // 16.0m center-to-center between back-to-back island rows!
            let turn_pad = if v_span >= 28.0 && u_span >= 24.0 { 5.4 } else { 1.4 };

            if v_span >= bay_d + 5.2 + 0.6 {
                // 1. South/bottom perimeter row facing inward (+v)
                let v_first = v_min + edge_pad;
                place_row(v_first, 1.0, 1.2, 1.2);

                // 2. North/top perimeter row facing inward (-v) if enough room for 2 rows + 6m driving lane!
                let v_last = v_max - edge_pad;
                if v_last - v_first >= bay_d + aisle_w - 0.3 {
                    place_row(v_last, -1.0, 1.2, 1.2);
                }

                // 3. Repeat parallel double-sided back-to-back interior rows spaced cleanly by `module_v` (6m driving lanes between EVERY row!)
                let inner_span = (v_last - bay_d * 0.5 - aisle_w) - (v_first + bay_d * 0.5 + aisle_w);
                if inner_span >= 2.0 * bay_d + 0.3 {
                    let n_islands = (((inner_span + aisle_w) / module_v).floor() as usize).max(1);
                    let used_span = (n_islands as f32) * (2.0 * bay_d + 0.3)
                        + ((n_islands.saturating_sub(1)) as f32) * aisle_w;
                    let v_start = (v_first + bay_d * 0.5 + aisle_w) + ((inner_span - used_span).max(0.0)) * 0.5;
                    for k in 0..n_islands {
                        let island_mid = v_start + bay_d + 0.15 + (k as f32) * module_v;
                        // Back-to-back pair: south-facing row + north-facing row!
                        place_row(island_mid - (bay_d * 0.5 + 0.15), -1.0, turn_pad, turn_pad);
                        place_row(island_mid + (bay_d * 0.5 + 0.15), 1.0, turn_pad, turn_pad);
                    }
                } else if v_last - v_first >= 2.0 * bay_d + aisle_w + 5.0 {
                    // Intermediate width (21..27m): single extra center row facing +v if aisle fits!
                    let mid_v = (v_first + v_last) * 0.5;
                    place_row(mid_v, 1.0, turn_pad, turn_pad);
                }
            } else if u_span >= bay_d + 5.2 + 0.6 {
                // Narrow strip oriented perpendicular to primary edge: lay rows along `v` instead!
                let mut u_first = u_min + edge_pad;
                let u_last = u_max - edge_pad;
                let n_slots = ((v_span - 2.4) / bay_w).floor() as i32;
                let v0 = v_min + (v_span - n_slots as f32 * bay_w) * 0.5;
                for &u_row in &[u_first, u_last] {
                    let dir = if (u_row - u_first).abs() < 0.1 { 1.0 } else { -1.0 };
                    if dir < 0.0 && (u_last - u_first) < bay_d + aisle_w - 0.3 {
                        continue;
                    }
                    for si in 0..n_slots {
                        let v = v0 + (si as f32 + 0.5) * bay_w;
                        let bx = cx + ux * u_row + vx * v;
                        let bz = cz + uz * u_row + vz * v;
                        try_place_bay(bx, bz, vx, vz, ux * dir, uz * dir, tag);
                        tag += 1;
                    }
                }
                u_first += 0.0;
                let _ = u_first;
            }

            // Pass 3: Corner swan-lamps & landscaped shade trees
            let (mut lamps, mut trees) = (0usize, 0usize);
            for i in 0..poly.len() {
                let prev = poly[(i + poly.len() - 1) % poly.len()];
                let cur = poly[i];
                let nxt = poly[(i + 1) % poly.len()];
                let v1 = [prev[0] - cur[0], prev[1] - cur[1]];
                let v2 = [nxt[0] - cur[0], nxt[1] - cur[1]];
                let l1 = v1[0].hypot(v1[1]).max(1e-5);
                let l2 = v2[0].hypot(v2[1]).max(1e-5);
                let mut bx = v1[0] / l1 + v2[0] / l2;
                let mut bz = v1[1] / l1 + v2[1] / l2;
                let bl = bx.hypot(bz).max(1e-5);
                bx /= bl;
                bz /= bl;
                let lx = cur[0] + bx * 2.2;
                let lz = cur[1] + bz * 2.2;
                if !lot_spot_clear(lx, lz, 1.0, &ctx.auto_walls, &ctx.auto_props)
                    || placed_bays.iter().any(|pb| (lx - pb.bx).hypot(lz - pb.bz) < 3.1)
                    || gate_center.map(|gc| (lx - gc[0]).hypot(lz - gc[1]) < 5.4).unwrap_or(false)
                {
                    continue;
                }
                if trees < 2
                    && ((seed as usize + i) % 2 == 0)
                    && lot_spot_clear(lx, lz, 1.8, &ctx.auto_walls, &ctx.auto_props)
                    && !placed_bays.iter().any(|pb| (lx - pb.bx).hypot(lz - pb.bz) < 3.6)
                {
                    ctx.auto_props.push(AutoProp {
                        source: "street",
                        asset_id: if i % 2 == 0 { "ash" } else { "wind-pine" },
                        x: lx,
                        y: 0.0,
                        z: lz,
                        angle: ((seed as usize + i) % 6) as f32,
                        scale: 0.78,
                        bounds: [3.8, 6.8, 3.8],
                        kind: "lot_tree",
                    });
                    trees += 1;
                } else if lamps < 2 {
                    ctx.auto_props.push(AutoProp {
                        source: "street",
                        asset_id: "swan-lamp",
                        x: lx,
                        y: 0.0,
                        z: lz,
                        angle: bx.atan2(bz),
                        scale: 1.0,
                        bounds: [1.5, 6.0, 1.5],
                        kind: "lot_lamp",
                    });
                    lamps += 1;
                }
            }
        } else if kind == "plaza" {
            // Leave both crossing axes free. Follow the actual polygon edges
            // of rotated and chamfered courts, facing into the square.
            crate::dressing::plaza(&mut ctx.auto_props,pts,seed as usize);
        } else if kind == "yard" {
            // Zone-Aware Aligned Outdoor Storage & Service Yard WFC Prop Packer!
            // Aligns every rack, lumber stack, brick pallet, shipping container & delivery bay cleanly along the lot's primary edge.
            let mut best_el = 0.0f32;
            let (mut ux, mut uz) = (1.0f32, 0.0f32);
            for i in 0..pts.len() {
                let a = pts[i];
                let b = pts[(i + 1) % pts.len()];
                let l = (b[0] - a[0]).hypot(b[1] - a[1]);
                if l > best_el {
                    best_el = l;
                    ux = (b[0] - a[0]) / l.max(1e-5);
                    uz = (b[1] - a[1]) / l.max(1e-5);
                }
            }
            let vx = -uz;
            let vz = ux;
            let lot_yaw = ux.atan2(uz);
            let perp_yaw = vx.atan2(vz);

            let (mut u_min, mut u_max, mut v_min, mut v_max) =
                (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
            for p in pts {
                let du = (p[0] - cx) * ux + (p[1] - cz) * uz;
                let dv = (p[0] - cx) * vx + (p[1] - cz) * vz;
                u_min = u_min.min(du);
                u_max = u_max.max(du);
                v_min = v_min.min(dv);
                v_max = v_max.max(dv);
            }
            let uv2w = |u: f32, v: f32| -> (f32, f32) { (cx + ux * u + vx * v, cz + uz * u + vz * v) };

            let archetype: &'static str = if is_dock_yard {
                "dock"
            } else if is_comm_yard {
                "commercial"
            } else {
                match owner_bldg.map(|b| b.spec.id) {
                    Some("lumber_mill") => "lumber",
                    Some("workshop") => if seed % 4 == 0 { "bricks" } else { "steel" },
                    Some("warehouse") => match seed % 3 {
                        0 => "containers",
                        1 => "steel",
                        _ => "lumber",
                    },
                    Some("garage") | Some("gas_station") => "plant",
                    _ => match seed % 5 {
                        0 => "lumber",
                        1 => "bricks",
                        2 => "steel",
                        3 => "containers",
                        _ => "plant",
                    },
                }
            };

            let prop_kind: &'static str = match archetype {
                "dock" => "yard_dock",
                "commercial" => "yard_comm",
                "lumber" => "yard_lumber",
                "bricks" => "yard_bricks",
                "steel" => "yard_steel",
                "containers" => "yard_freight",
                _ => "yard_plant",
            };

            let mut placed_yard_props = 0usize;
            let max_yard_props = ((area / 62.0).round() as usize).clamp(5, 42);
            let try_yard_prop = |u: f32, v: f32, src: &'static str, aid: &'static str, bnd: [f32; 3], ang: f32, extra_pad: f32, auto_walls: &[AutoWall], auto_props: &mut Vec<AutoProp>| -> bool {
                let (wx, wz) = uv2w(u, v);
                let r = bnd[0].max(bnd[2]) * 0.50 + extra_pad;
                if lot_spot_clear(wx, wz, r, auto_walls, auto_props) {
                    auto_props.push(AutoProp {
                        source: src,
                        asset_id: aid,
                        x: wx,
                        y: 0.0,
                        z: wz,
                        angle: ang,
                        scale: 1.0,
                        bounds: bnd,
                        kind: prop_kind,
                    });
                    return true;
                }
                false
            };

            // 1) Hero Outdoor Yard Structure / Bay on larger yards (> 240 m²)
            if area >= 240.0 {
                let hero_candidates: &[(&str, &str, [f32; 3], f32)] = match archetype {
                    "lumber" => &[("street", "implement-shed", [6.9, 4.4, 4.8], lot_yaw)],
                    "bricks" => &[
                        ("street", "hopper", [3.5, 7.3, 3.6], lot_yaw),
                        ("street", "skip", [2.2, 2.2, 4.1], perp_yaw),
                    ],
                    "steel" => &[
                        ("street", "steam-rack", [7.0, 5.2, 1.2], lot_yaw),
                        ("street", "shell", [9.8, 6.4, 1.3], lot_yaw),
                    ],
                    "containers" | "dock" => &[
                        ("street", "weigh-office", [3.1, 3.1, 3.0], lot_yaw),
                        ("street", "freight-box", [2.5, 2.6, 6.3], lot_yaw),
                    ],
                    "plant" => &[
                        ("street", "inspection-bay", [4.7, 3.6, 3.4], lot_yaw),
                        ("street", "gen-trailer", [3.5, 2.5, 1.8], lot_yaw),
                    ],
                    _ => &[
                        ("street", "dustcart-bin", [2.0, 1.9, 1.1], lot_yaw),
                        ("street", "redemption", [1.4, 2.1, 1.8], lot_yaw),
                    ],
                };
                let hero_spots = [
                    (u_min + 4.8, v_max - 4.2),
                    (u_max - 4.8, v_max - 4.2),
                    (u_min + 4.8, v_min + 4.2),
                    (u_max - 4.8, v_min + 4.2),
                ];
                for &(src, aid, bnd, ang) in hero_candidates {
                    for &(hu, hv) in &hero_spots {
                        if try_yard_prop(hu, hv, src, aid, bnd, ang, 0.45, &ctx.auto_walls, &mut ctx.auto_props) {
                            placed_yard_props += 1;
                            break;
                        }
                    }
                }
            }

            // 2) Parallel Outdoor Storage Rows (aligned cleanly to lot edges with >= 3.4m forklift/delivery aisles!)
            let row_catalog: &[(&str, &str, [f32; 3], bool)] = match archetype {
                "lumber" => &[
                    ("street", "sleepers", [2.9, 1.2, 0.7], false),
                    ("street", "log-crib", [3.9, 1.1, 0.4], false),
                    ("street", "flood-rack", [2.7, 1.9, 1.3], false),
                    ("street", "sleepers", [2.9, 1.2, 0.7], false),
                    ("prop", "pallet", [1.2, 0.2, 0.9], false),
                    ("street", "skip", [2.2, 2.2, 4.1], true),
                ],
                "bricks" => &[
                    ("street", "sandbank", [2.1, 1.1, 0.9], false),
                    ("street", "rubble", [3.0, 1.3, 2.2], false),
                    ("street", "divider", [3.1, 1.1, 0.7], false),
                    ("street", "sandbank", [2.1, 1.1, 0.9], false),
                    ("street", "skip", [2.2, 2.2, 4.1], true),
                    ("prop", "cable-reel", [1.2, 1.2, 0.8], false),
                ],
                "steel" => &[
                    ("prop", "warehouse-rack", [2.4, 2.2, 0.9], false),
                    ("prop", "parts-rack", [1.3, 1.5, 0.8], false),
                    ("street", "pipe-pair", [1.2, 2.4, 2.8], true),
                    ("prop", "wire-bundle", [3.6, 1.1, 0.2], false),
                    ("prop", "warehouse-rack", [2.4, 2.2, 0.9], false),
                    ("street", "main-bore", [2.8, 2.8, 4.2], true),
                    ("prop", "cable-reel", [1.2, 1.2, 0.8], false),
                ],
                "containers" => &[
                    ("street", "freight-box", [2.5, 2.6, 6.3], true),
                    ("prop", "crate", [1.1, 0.8, 0.7], false),
                    ("prop", "pallet", [1.2, 0.2, 0.9], false),
                    ("prop", "drum", [0.7, 1.0, 0.7], false),
                    ("prop", "pallet-jack", [0.7, 1.3, 1.8], true),
                ],
                "dock" => &[
                    ("street", "freight-box", [2.5, 2.6, 6.3], true),
                    ("prop", "crate", [1.1, 0.8, 0.7], false),
                    ("prop", "cable-reel", [1.2, 1.2, 0.8], false),
                    ("street", "chain-winch", [2.4, 1.8, 1.5], false),
                    ("prop", "drum", [0.7, 1.0, 0.7], false),
                    ("street", "ring-stand", [3.3, 2.3, 0.5], false),
                    ("street", "bitt", [1.3, 0.8, 0.7], false),
                ],
                "plant" => &[
                    ("street", "skip", [2.2, 2.2, 4.1], true),
                    ("street", "tyre-pile", [1.2, 0.8, 0.8], false),
                    ("street", "tow-pump", [1.8, 2.0, 2.2], false),
                    ("street", "distribution", [2.9, 3.2, 2.0], false),
                    ("prop", "drum", [0.7, 1.0, 0.7], false),
                    ("prop", "compressor", [1.5, 1.3, 0.7], false),
                    ("prop", "gas-bottle", [0.4, 1.5, 0.4], false),
                ],
                _ => &[
                    // Commercial Service & Delivery Yard
                    ("street", "dustcart-bin", [2.0, 1.9, 1.1], false),
                    ("street", "roll-cage", [1.0, 1.8, 0.9], false),
                    ("street", "redemption", [1.4, 2.1, 1.8], false),
                    ("prop", "crate", [1.1, 0.8, 0.7], false),
                    ("prop", "pallet", [1.2, 0.2, 0.9], false),
                    ("street", "condenser", [1.2, 1.4, 0.6], false),
                    ("street", "sacks", [1.3, 1.0, 1.1], false),
                    ("prop", "pallet-jack", [0.7, 1.3, 1.8], true),
                ],
            };

            let scale_step = (area / 950.0).sqrt().clamp(1.0, 1.75);
            let compact_comm = archetype == "commercial" && area < 240.0;
            let step_u: f32 = if compact_comm {
                3.2
            } else {
                (match archetype {
                    "containers" | "dock" => 5.6,
                    "steel" | "lumber" | "bricks" => 4.8,
                    "plant" => 4.6,
                    _ => 4.4,
                }) * scale_step
            };
            let step_v: f32 = if compact_comm {
                3.2
            } else {
                (match archetype {
                    "containers" | "dock" => 8.2,
                    "steel" | "lumber" | "bricks" => 5.8,
                    _ => 5.0,
                }) * scale_step
            };
            let edge_lo = if compact_comm { 1.8 } else { 3.0 };
            let edge_hi = if compact_comm { 1.6 } else { 2.6 };
            let mut row_i = 0usize;
            let mut v = v_min + edge_lo;
            while v <= v_max - edge_hi && placed_yard_props < max_yard_props {
                let mut col_i = 0usize;
                let mut u = u_min + edge_lo;
                while u <= u_max - edge_hi && placed_yard_props < max_yard_props {
                    // Leave a central lorry/forklift access corridor open through large yards!
                    let in_aisle = (u_max - u_min) > 16.0 && (u - (u_min + u_max) * 0.5).abs() < 2.2;
                    if !in_aisle {
                        let h = hash2(u + cx, v + cz, (row_i * 17 + col_i * 31) as i32);
                        // Keep density crisp & realistic (~68% industrial storage bays, ~52% commercial yards; guarantee >=1 prop on compact shop delivery yards)
                        let fill_pct = if archetype == "commercial" { 52 } else { 68 };
                        if (h % 100) < fill_pct || (compact_comm && placed_yard_props == 0) {
                            let idx = (row_i * 2 + col_i + (seed as usize)) % row_catalog.len();
                            let (src, aid, bnd, use_perp) = row_catalog[idx];
                            let ang = if use_perp { perp_yaw } else { lot_yaw };
                            if try_yard_prop(u, v, src, aid, bnd, ang, 0.42, &ctx.auto_walls, &mut ctx.auto_props) {
                                placed_yard_props += 1;
                            }
                        }
                    }
                    u += step_u;
                    col_i += 1;
                }
                v += step_v;
                row_i += 1;
            }

            // 3) Parked Work / Delivery Vehicle + Yard Security Floodlight!
            let (veh_src, veh_id, veh_bnd) = match archetype {
                "lumber" | "bricks" | "dock" => ("street", "flatbed", [3.1, 3.0, 6.9]),
                "containers" | "steel" => ("prop", "truck", [2.5, 2.9, 6.0]),
                "plant" => if seed % 2 == 0 { ("prop", "tractor", [2.1, 2.5, 3.4]) } else { ("prop", "van", [2.2, 2.4, 4.9]) },
                _ => if seed % 2 == 0 { ("street", "line-van", [2.6, 2.7, 4.8]) } else { ("prop", "van", [2.2, 2.4, 4.9]) },
            };
            for &(vu, vv, vang) in &[
                ((u_min + u_max) * 0.5, v_min + 4.4, perp_yaw),
                (u_max - 4.4, (v_min + v_max) * 0.5, lot_yaw),
                (u_min + 4.4, (v_min + v_max) * 0.5, lot_yaw),
            ] {
                if try_yard_prop(vu, vv, veh_src, veh_id, veh_bnd, vang, 0.55, &ctx.auto_walls, &mut ctx.auto_props) {
                    break;
                }
            }
            let (fl_src, fl_id, fl_bnd) = if area > 420.0 && archetype != "commercial" {
                ("street", "beam-stand", [3.3, 5.6, 2.5])
            } else {
                ("prop", "floodlight", [1.0, 1.9, 0.8])
            };
            let _ = try_yard_prop(u_min + 2.4, v_max - 2.4, fl_src, fl_id, fl_bnd, lot_yaw, 0.3, &ctx.auto_walls, &mut ctx.auto_props);
        } else if kind == "garden" {
            if is_church_garden {
                // M5: Rich Parish Churchyard (neat rows of gravestones, mature yew/pollard trees, votive shrine, benches & lamps!)
                let mut grave_pts: Vec<(f32, f32)> = vec![
                    (x0 + 4.5, z1 - 4.5),
                    (cx, z1 - 4.5),
                    (x1 - 4.5, z1 - 4.5),
                ];
                if area >= 320.0 {
                    let mut gz = z0 + 5.5;
                    while gz <= z1 - 4.5 {
                        let mut gx = x0 + 5.0;
                        while gx <= x1 - 5.0 {
                            let h = hash2(gx, gz, (seed as i32) + 37);
                            if h % 3 != 0 {
                                grave_pts.push((gx, gz));
                            }
                            gx += 6.2;
                        }
                        gz += 5.8;
                    }
                }
                for (gi, (gx, gz)) in grave_pts.into_iter().enumerate() {
                    if lot_spot_clear(gx, gz, 2.0, &ctx.auto_walls, &ctx.auto_props) {
                        ctx.auto_props.push(AutoProp {
                            source: "street",
                            asset_id: if gi % 7 == 5 { "votive" } else { "graves" },
                            x: gx,
                            y: 0.0,
                            z: gz,
                            angle: 0.0,
                            scale: 0.96,
                            bounds: [3.6, 1.7, 2.5],
                            kind: "garden",
                        });
                    }
                }
                for (ti, (tx, tz)) in [
                    (x0 + 3.6, z0 + 3.6),
                    (x1 - 3.6, z0 + 3.6),
                    (x0 + 3.6, z1 - 3.6),
                    (x1 - 3.6, z1 - 3.6),
                    (cx, z0 + 3.8),
                ]
                .into_iter()
                .enumerate()
                {
                    if lot_spot_clear(tx, tz, 2.3, &ctx.auto_walls, &ctx.auto_props) {
                        ctx.auto_props.push(AutoProp {
                            source: "street",
                            asset_id: if ti % 2 == 0 { "pollard" } else { "ash" },
                            x: tx,
                            y: 0.0,
                            z: tz,
                            angle: (ti as f32) * 1.1,
                            scale: 0.88,
                            bounds: [4.2, 6.4, 4.2],
                            kind: "garden",
                        });
                    }
                }
                for (bx, bz, ang) in [
                    (x1 - 3.2, z0 + 3.4, 0.0),
                    (x0 + 3.4, cz, PI * 0.5),
                    (x1 - 3.4, cz, -PI * 0.5),
                ] {
                    if lot_spot_clear(bx, bz, 1.4, &ctx.auto_walls, &ctx.auto_props) {
                        ctx.auto_props.push(AutoProp {
                            source: "street",
                            asset_id: "park-seat",
                            x: bx,
                            y: 0.0,
                            z: bz,
                            angle: ang,
                            scale: 1.0,
                            bounds: [2.0, 1.0, 0.7],
                            kind: "garden",
                        });
                    }
                }
            } else if lz.uid.starts_with("az_lot_") {
                // Estate plots include the building and its front yard.
                // Their usable rear garden is known once gates have been cut.
            } else if lz.uid.starts_with("az_park_")
                || (area >= 90.0 && !buildings.iter().any(|b| point_in_poly(b.world_bounds.cx, b.world_bounds.cz, pts)))
            {
                // Residents' Common Park / Neighbourhood Green: scales cleanly from pocket green to full 100m park!
                let mut tree_pts: Vec<(f32, f32)> = vec![
                    (x0 + 3.4, z0 + 3.4),
                    (x1 - 3.4, z0 + 3.4),
                    (x0 + 3.4, z1 - 3.4),
                    (x1 - 3.4, z1 - 3.4),
                    (cx - (x1 - x0) * 0.28, cz),
                    (cx + (x1 - x0) * 0.28, cz),
                ];
                if area >= 600.0 {
                    // Rich multi-grove canopy on large parks
                    let step = 11.5f32;
                    let mut gz = z0 + 5.5;
                    while gz <= z1 - 5.5 {
                        let mut gx = x0 + 5.5;
                        while gx <= x1 - 5.5 {
                            if (gx - cx).abs() > 7.5 || (gz - cz).abs() > 7.5 {
                                let h = hash2(gx, gz, (seed as i32) + 19);
                                if h % 3 != 0 {
                                    tree_pts.push((
                                        gx + ((h % 5) as f32 - 2.0) * 0.8,
                                        gz + (((h >> 3) % 5) as f32 - 2.0) * 0.8,
                                    ));
                                }
                            }
                            gx += step;
                        }
                        gz += step;
                    }
                }
                for (ti, (tx, tz)) in tree_pts.into_iter().enumerate() {
                    if lot_spot_clear(tx, tz, 2.3, &ctx.auto_walls, &ctx.auto_props) {
                        ctx.auto_props.push(AutoProp {
                            source: "street",
                            asset_id: match (seed as usize + ti) % 4 {
                                0 => "ash",
                                1 => "wind-pine",
                                2 => "apple",
                                _ => "pollard",
                            },
                            x: tx,
                            y: 0.0,
                            z: tz,
                            angle: (ti as f32) * 1.05,
                            scale: 0.82 + (ti % 3) as f32 * 0.10,
                            bounds: [4.2, 7.2, 4.2],
                            kind: "park_tree",
                        });
                    }
                }
                // Park benches, lamps, and low natural cover (bushes/thorns/stone planters)
                let mut bench_spots = vec![
                    (cx - 4.2, cz - 2.8, 0.25),
                    (cx + 4.2, cz - 2.8, -0.25),
                    (cx - 4.2, cz + 2.8, PI - 0.25),
                    (cx + 4.2, cz + 2.8, PI + 0.25),
                ];
                if area >= 600.0 {
                    bench_spots.extend([
                        (cx - 16.0, cz - 4.0, 0.0),
                        (cx + 16.0, cz + 4.0, PI),
                        (cx - 4.0, cz - 14.0, PI * 0.5),
                        (cx + 4.0, cz + 14.0, -PI * 0.5),
                    ]);
                }
                for (bi, (bx, bz, ang)) in bench_spots.into_iter().enumerate() {
                    if lot_spot_clear(bx, bz, 1.3, &ctx.auto_walls, &ctx.auto_props) {
                        ctx.auto_props.push(AutoProp {
                            source: "street",
                            asset_id: "park-seat",
                            x: bx,
                            y: 0.0,
                            z: bz,
                            angle: ang,
                            scale: 1.0,
                            bounds: [2.0, 1.0, 0.7],
                            kind: "park_bench",
                        });
                        if bi % 2 == 0 {
                            let lx = bx + if bx < cx { -1.8 } else { 1.8 };
                            if lot_spot_clear(lx, bz, 0.9, &ctx.auto_walls, &ctx.auto_props) {
                                ctx.auto_props.push(AutoProp {
                                    source: "street",
                                    asset_id: "swan-lamp",
                                    x: lx,
                                    y: 0.0,
                                    z: bz,
                                    angle: ang,
                                    scale: 1.0,
                                    bounds: [1.4, 5.8, 1.4],
                                    kind: "park_lamp",
                                });
                            }
                        }
                    }
                }
            } else {
                // Residential Private Garden: scales naturally from compact yard to spacious 1-house / 1/2-zone garden!
                let tree_spots = if area >= 260.0 {
                    vec![(x0 + 3.6, z1 - 3.6), (x1 - 3.8, z1 - 4.0), (cx, z1 - 3.6)]
                } else {
                    vec![(x0 + 3.2, z1 - 3.2)]
                };
                for (ti, (tx, tz)) in tree_spots.into_iter().enumerate() {
                    if lot_spot_clear(tx, tz, 2.2, &ctx.auto_walls, &ctx.auto_props) {
                        ctx.auto_props.push(AutoProp {
                            source: "street",
                            asset_id: if (seed as usize + ti) % 2 == 0 { "ash" } else { "apple" },
                            x: tx,
                            y: 0.0,
                            z: tz,
                            angle: (ti as f32) * 1.1 + 0.4,
                            scale: 0.78,
                            bounds: [3.8, 6.5, 3.8],
                            kind: "garden",
                        });
                    }
                }
                // Fitted against the final partition fences by dressing::finish.
            }
        }
    }

    // 3. Context-Aware UK NMDC Street-Lining Boundaries (Hedges, Brick Piers + Railings, Palisade, Coach Arches!)
    let near_any_lot = |wx: f32, wz: f32, pad: f32| -> bool {
        for lz in &lot_zones {
            if point_in_poly(wx, wz, &lz.pts) {
                return true;
            }
            for i in 0..lz.pts.len() {
                let a = lz.pts[i];
                let b = lz.pts[(i + 1) % lz.pts.len()];
                if pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) < pad {
                    return true;
                }
            }
        }
        false
    };
    let near_lot_gate = |wx: f32, wz: f32, pad: f32| -> bool {
        lot_gate_centers
            .iter()
            .any(|g| (wx - g[0]).hypot(wz - g[1]) < pad)
    };
    let classify_frontage = |wx: f32, wz: f32| -> &'static str {
        let (mut ind, mut res, mut com) = (0.0f32, 0.0f32, 0.0f32);
        for b in buildings {
            let d = (wx - b.world_bounds.cx).hypot(wz - b.world_bounds.cz);
            if d > 28.0 {
                continue;
            }
            let w = 1.0 / (d + 4.0);
            if b.spec.industrial {
                ind += w;
            } else if b.spec.is_residential {
                res += w;
            } else {
                com += w;
            }
        }
        if ind > res && ind > com {
            "industrial"
        } else if res > com {
            "residential"
        } else {
            "commercial"
        }
    };

    for kr in &net.kerb_runs {
        if !kr.is_tarmac || kr.outer.len() < 2 {
            continue;
        }
        let wall_pts: Vec<[f32; 2]> = kr
            .outer
            .iter()
            .enumerate()
            .map(|(i, op)| {
                let ip = kr.inner.get(i).copied().unwrap_or(*op);
                let mut ox = op[0] - ip[0];
                let mut oz = op[1] - ip[1];
                let ol = ox.hypot(oz).max(1e-5);
                ox /= ol;
                oz /= ol;
                [op[0] + ox * 0.38, op[1] + oz * 0.38]
            })
            .collect();

        let mut run: Vec<[f32; 2]> = Vec::new();
        let flush_street = |run: &mut Vec<[f32; 2]>, auto_walls: &mut Vec<AutoWall>| {
            if run.len() >= 2 {
                let clean = simplify_run(run, 0.28);
                let mut run_len = 0.0f32;
                for k in 1..clean.len() {
                    run_len += (clean[k][0] - clean[k - 1][0]).hypot(clean[k][1] - clean[k - 1][1]);
                }
                if run_len >= 4.2 {
                    let mid = clean[clean.len() / 2];
                    let h = hash2(mid[0], mid[1], 41) as usize;
                    let (wt_pool, gt_pool): (&[&str], &[&str]) = match classify_frontage(mid[0], mid[1]) {
                        "residential" => (
                            &["privet_hedge", "brick_pier_railings", "short_wall", "privet_hedge", "stone_wall"],
                            &["garden_gate", "iron_gate"],
                        ),
                        "industrial" => (
                            &["palisade_fence", "tall_hedgerow", "precast_wall", "mesh_fence", "broken_wall"],
                            &["yard_gate", "iron_gate"],
                        ),
                        _ => (
                            &["brick_pier_railings", "retaining_wall", "brick_wall", "short_wall", "stone_wall", "broken_wall"],
                            &["brick_arch_entry", "iron_gate", "garden_gate"],
                        ),
                    };
                    let wt = wt_pool[h % wt_pool.len()];
                    let gt = gt_pool[(h >> 3) % gt_pool.len()];
                    let gw = if gt == "brick_arch_entry" {
                        3.4
                    } else if gt == "yard_gate" {
                        3.2
                    } else {
                        2.1
                    };
                    let mut acc = 0.0f32;
                    let gate_target = if run_len >= 10.5 {
                        run_len * (0.36 + ((h % 28) as f32 / 100.0))
                    } else {
                        -1.0
                    };
                    let mut gate_done = false;
                    for k in 0..(clean.len() - 1) {
                        let a = clean[k];
                        let b = clean[k + 1];
                        let sl = (b[0] - a[0]).hypot(b[1] - a[1]);
                        if sl < 0.8 {
                            continue;
                        }
                        if !gate_done && gate_target > 0.0 && acc + sl >= gate_target && sl >= gw + 1.4 {
                            emit_wall_with_gate(auto_walls, a[0], a[1], b[0], b[1], wt, Some(gt), gw, "street");
                            gate_done = true;
                        } else {
                            auto_walls.push(AutoWall {
                                ax: a[0],
                                az: a[1],
                                bx: b[0],
                                bz: b[1],
                                wall_type: wt.to_string(),
                                kind: "street",
                                source_uid: None,
                            });
                        }
                        acc += sl;
                    }
                }
            }
            run.clear();
        };

        for i in 0..(wall_pts.len() - 1) {
            if !kr.flags[i] {
                flush_street(&mut run, &mut ctx.auto_walls);
                continue;
            }
            let a = wall_pts[i];
            let b = wall_pts[i + 1];
            let mx = (a[0] + b[0]) * 0.5;
            let mz = (a[1] + b[1]) * 0.5;
            let in_apron = net
                .junctions
                .iter()
                .any(|jc| jc.apron_pts.len() >= 3 && point_in_poly(mx, mz, &jc.apron_pts));
            let blocked = near_building(mx, mz, 1.15, true).is_some()
                || near_any_wall(mx, mz, 2.2, &ctx.auto_walls)
                || near_water(mx, mz, 2.6)
                || near_road_sw(mx, mz, 0.08)
                || in_apron
                || near_any_lot(mx, mz, 1.85)
                || near_lot_gate(mx, mz, 4.8)
                || ctx.forecourt_crossovers.iter().any(|co| in_co_obb(co, mx, mz, 0.95, 2.2))
                || near_door(mx, mz, 3.4);
            if !blocked {
                if run.is_empty() {
                    run.push(a);
                }
                run.push(b);
            } else {
                flush_street(&mut run, &mut ctx.auto_walls);
            }
        }
        flush_street(&mut run, &mut ctx.auto_walls);
    }

    // 3C. Courtyard Property Boundary Walls & Gates connecting adjacent same-block buildings
    let solid_idx: Vec<usize> = buildings
        .iter()
        .enumerate()
        .filter(|(_, b)| b.structure.is_none() && b.forecourt.is_none() && b.cells.len() >= 2)
        .map(|(i, _)| i)
        .collect();
    let corners: Vec<[[f32; 2]; 4]> = solid_idx
        .iter()
        .map(|&bi| {
            let b = &buildings[bi];
            let bd = b.bounds;
            [
                local_to_world_xf(&b.xform, bd.x0, bd.z0),
                local_to_world_xf(&b.xform, bd.x1, bd.z0),
                local_to_world_xf(&b.xform, bd.x1, bd.z1),
                local_to_world_xf(&b.xform, bd.x0, bd.z1),
            ]
        })
        .collect();

    for i in 0..solid_idx.len() {
        let bi = solid_idx[i];
        let ba = &buildings[bi];
        for j in (i + 1)..solid_idx.len() {
            let bj = solid_idx[j];
            let bb = &buildings[bj];
            if (ba.world_bounds.cx - bb.world_bounds.cx).hypot(ba.world_bounds.cz - bb.world_bounds.cz) > 26.0 {
                continue;
            }
            let mut best: Option<([f32; 2], [f32; 2], f32)> = None;
            for pa in corners[i] {
                for pb in corners[j] {
                    let d = (pa[0] - pb[0]).hypot(pa[1] - pb[1]);
                    if (2.6..=11.5).contains(&d) && best.map(|x| d < x.2).unwrap_or(true) {
                        best = Some((pa, pb, d));
                    }
                }
            }
            let Some((a, b, d)) = best else {
                continue;
            };
            let steps = ((d / 1.2).ceil() as usize).max(4);
            let mut clear = true;
            for k in 1..steps {
                let t = k as f32 / steps as f32;
                let px = a[0] + (b[0] - a[0]) * t;
                let pz = a[1] + (b[1] - a[1]) * t;
                if near_road_sw(px, pz, 0.35)
                    || near_water(px, pz, 0.8)
                    || near_door(px, pz, 2.4)
                    || near_lot_gate(px, pz, 4.0)
                    || ctx.forecourt_crossovers.iter().any(|co| in_co_obb(co, px, pz, 0.95, 2.2))
                    || near_any_wall(px, pz, 1.5, &ctx.auto_walls)
                {
                    clear = false;
                    break;
                }
                if let Some(hit_b) = near_building(px, pz, 0.45, false) {
                    if hit_b != bi && hit_b != bj {
                        clear = false;
                        break;
                    }
                }
            }
            if !clear {
                continue;
            }
            let is_res = ba.spec.is_residential || bb.spec.is_residential;
            let is_ind = ba.spec.industrial || bb.spec.industrial;
            let wt = if is_ind {
                "palisade_fence"
            } else if is_res {
                "timber_fence"
            } else if d > 6.5 {
                "retaining_wall"
            } else {
                "brick_wall"
            };
            let gt = if is_ind {
                "yard_gate"
            } else if is_res {
                "garden_gate"
            } else if d >= 6.0 {
                "brick_arch_entry"
            } else {
                "iron_gate"
            };
            let gw = if gt == "brick_arch_entry" {
                3.4
            } else if is_ind {
                3.2
            } else {
                2.1
            };
            emit_wall_with_gate(
                &mut ctx.auto_walls,
                a[0],
                a[1],
                b[0],
                b[1],
                wt,
                if d >= gw + 2.2 { Some(gt) } else { None },
                gw,
                "courtyard",
            );
        }
    }

    // Final safety filter:
    // 1) Keep all auto-walls strictly clear of road sidewalks (NEVER clip into grey sidewalks!)
    // 2) Enforce the global 3× Player Width (>= 3.0m) anti-tight-corridor rule: never leave an auto-wall
    //    running roughly parallel within < 3.0m of a user wall, another auto-wall, or a building wall!
    ctx.auto_walls.retain(|w| {
        !near_road_sw(w.ax, w.az, 0.25)
            && !near_road_sw(w.bx, w.bz, 0.25)
            && !near_road_sw((w.ax + w.bx) * 0.5, (w.az + w.bz) * 0.5, 0.25)
    });

    let mut kept_auto: Vec<AutoWall> = Vec::with_capacity(ctx.auto_walls.len());
    for w in ctx.auto_walls.drain(..) {
        let is_gate = w.wall_type.contains("gate") || w.wall_type == "brick_arch_entry";
        if is_gate {
            kept_auto.push(w);
            continue;
        }
        let segs_tight_parallel = |a0: [f32; 2], a1: [f32; 2], b0: [f32; 2], b1: [f32; 2]| -> bool {
            let la = (a1[0] - a0[0]).hypot(a1[1] - a0[1]).max(1e-4);
            let lb = (b1[0] - b0[0]).hypot(b1[1] - b0[1]).max(1e-4);
            let da = [(a1[0] - a0[0]) / la, (a1[1] - a0[1]) / la];
            let db = [(b1[0] - b0[0]) / lb, (b1[1] - b0[1]) / lb];
            let par = (da[0] * db[0] + da[1] * db[1]).abs();
            let ma = [0.5 * (a0[0] + a1[0]), 0.5 * (a0[1] + a1[1])];
            let mb = [0.5 * (b0[0] + b1[0]), 0.5 * (b0[1] + b1[1])];
            let d = pt_seg_dist(ma[0], ma[1], b0[0], b0[1], b1[0], b1[1])
                .min(pt_seg_dist(mb[0], mb[1], a0[0], a0[1], a1[0], a1[1]))
                .min(pt_seg_dist(a0[0], a0[1], b0[0], b0[1], b1[0], b1[1]))
                .min(pt_seg_dist(a1[0], a1[1], b0[0], b0[1], b1[0], b1[1]));
            d < 0.8 || (par > 0.65 && d < 2.95)
        };
        let tight_vs_user = user_wall_segs
            .iter()
            .any(|&(pa, pb)| segs_tight_parallel([w.ax, w.az], [w.bx, w.bz], pa, pb));
        if tight_vs_user {
            continue;
        }
        let tight_vs_auto = kept_auto.iter().any(|ow| {
            if ow.wall_type.contains("gate") || ow.wall_type == "brick_arch_entry" {
                return false;
            }
            segs_tight_parallel([w.ax, w.az], [w.bx, w.bz], [ow.ax, ow.az], [ow.bx, ow.bz])
        });
        if tight_vs_auto {
            continue;
        }
        kept_auto.push(w);
    }
    ctx.auto_walls = kept_auto;

    let nw = ctx.auto_walls.len();
    for i in 0..nw {
        if ctx.auto_walls[i].wall_type.contains("gate") || ctx.auto_walls[i].wall_type == "brick_arch_entry" {
            continue;
        }
        for j in (i + 1)..nw {
            if ctx.auto_walls[j].wall_type.contains("gate")
                || ctx.auto_walls[j].wall_type == "brick_arch_entry"
                || ctx.auto_walls[i].kind != ctx.auto_walls[j].kind
            {
                continue;
            }
            for (ea, eb) in [(true, true), (true, false), (false, true), (false, false)] {
                let pa = if ea {
                    [ctx.auto_walls[i].ax, ctx.auto_walls[i].az]
                } else {
                    [ctx.auto_walls[i].bx, ctx.auto_walls[i].bz]
                };
                let pb = if eb {
                    [ctx.auto_walls[j].ax, ctx.auto_walls[j].az]
                } else {
                    [ctx.auto_walls[j].bx, ctx.auto_walls[j].bz]
                };
                let d = (pa[0] - pb[0]).hypot(pa[1] - pb[1]);
                if d > 0.04 && d < 1.25 {
                    let mid = [(pa[0] + pb[0]) * 0.5, (pa[1] + pb[1]) * 0.5];
                    let hit = line_hit_2d(
                        [ctx.auto_walls[i].ax, ctx.auto_walls[i].az],
                        [ctx.auto_walls[i].bx, ctx.auto_walls[i].bz],
                        [ctx.auto_walls[j].ax, ctx.auto_walls[j].az],
                        [ctx.auto_walls[j].bx, ctx.auto_walls[j].bz],
                    );
                    let m = match hit {
                        Some(h) if (h[0] - mid[0]).hypot(h[1] - mid[1]) < 1.6 => h,
                        _ => mid,
                    };
                    let hits_fc = ctx
                        .forecourt_crossovers
                        .iter()
                        .any(|co| pt_in_crossover_obb(co, m[0], m[1], 1.0, 2.5));
                    if !near_road_sw(m[0], m[1], 0.05) && !hits_fc {
                        if ea {
                            ctx.auto_walls[i].ax = m[0];
                            ctx.auto_walls[i].az = m[1];
                        } else {
                            ctx.auto_walls[i].bx = m[0];
                            ctx.auto_walls[i].bz = m[1];
                        }
                        if eb {
                            ctx.auto_walls[j].ax = m[0];
                            ctx.auto_walls[j].az = m[1];
                        } else {
                            ctx.auto_walls[j].bx = m[0];
                            ctx.auto_walls[j].bz = m[1];
                        }
                    }
                }
            }
        }
    }

    // Bulletproof Forecourt Entrance Fence Clipper: splits or removes ANY auto-wall crossing an IN/OUT crossover or forecourt apron!
    if !ctx.forecourt_crossovers.is_empty() {
        let mut clean_walls = Vec::with_capacity(ctx.auto_walls.len());
        for w in ctx.auto_walls.drain(..) {
            if !seg_hits_crossover(w.ax, w.az, w.bx, w.bz, &ctx.forecourt_crossovers, 0.95, 2.4) {
                clean_walls.push(w);
                continue;
            }
            let len = (w.bx - w.ax).hypot(w.bz - w.az);
            let n = ((len / 0.5).ceil() as usize).max(4);
            let mut run_start: Option<f32> = None;
            for k in 0..n {
                let t0 = k as f32 / n as f32;
                let tm = (k as f32 + 0.5) / n as f32;
                let px = w.ax + (w.bx - w.ax) * tm;
                let pz = w.az + (w.bz - w.az) * tm;
                let blocked = ctx
                    .forecourt_crossovers
                    .iter()
                    .any(|co| pt_in_crossover_obb(co, px, pz, 0.95, 2.4));
                if !blocked {
                    if run_start.is_none() {
                        run_start = Some(t0);
                    }
                } else if let Some(st) = run_start.take() {
                    let sax = w.ax + (w.bx - w.ax) * st;
                    let saz = w.az + (w.bz - w.az) * st;
                    let sbx = w.ax + (w.bx - w.ax) * t0;
                    let sbz = w.az + (w.bz - w.az) * t0;
                    if (sbx - sax).hypot(sbz - saz) >= 1.5 {
                        clean_walls.push(AutoWall {
                            ax: sax,
                            az: saz,
                            bx: sbx,
                            bz: sbz,
                            wall_type: w.wall_type.clone(),
                            kind: w.kind,
                            source_uid: None,
                        });
                    }
                }
            }
            if let Some(st) = run_start {
                let sax = w.ax + (w.bx - w.ax) * st;
                let saz = w.az + (w.bz - w.az) * st;
                if (w.bx - sax).hypot(w.bz - saz) >= 1.5 {
                    clean_walls.push(AutoWall {
                        ax: sax,
                        az: saz,
                        bx: w.bx,
                        bz: w.bz,
                        wall_type: w.wall_type,
                        kind: w.kind,
                        source_uid: None,
                    });
                }
            }
        }
        ctx.auto_walls = clean_walls;
    }

    // 4. Curbside Street-Parked Cars
    for r in &net.roads {
        if !r.is_tarmac || r.half_w < 3.6 || r.total_len < 16.0 || r.pts.len() < 4 {
            continue;
        }
        let mut d = 7.5f32;
        while d < r.total_len - 7.5 {
            let mut si = 0usize;
            while si + 1 < r.dists.len() - 1 && r.dists[si + 1] < d {
                si += 1;
            }
            if si > 0 && si + 2 < r.pts.len() {
                let p_prev = r.pts[si - 1];
                let p0 = r.pts[si];
                let p1 = r.pts[si + 1];
                let p_next = r.pts[si + 2];
                let mut dx = p1[0] - p0[0];
                let mut dz = p1[1] - p0[1];
                let l = dx.hypot(dz).max(1e-5);
                dx /= l;
                dz /= l;
                let mut dx2 = p_next[0] - p_prev[0];
                let mut dz2 = p_next[1] - p_prev[1];
                let l2 = dx2.hypot(dz2).max(1e-5);
                dx2 /= l2;
                dz2 /= l2;
                if dx * dx2 + dz * dz2 >= 0.94 {
                    let h = hash2(p0[0], p0[1], 97);
                    if (h % 100) < 48 {
                        let side = if (h & 1) != 0 { 1.0f32 } else { -1.0f32 };
                        let nx = -dz * side;
                        let nz = dx * side;
                        let off = r.half_w - 1.15;
                        let cx = (p0[0] + p1[0]) * 0.5 + nx * off;
                        let cz = (p0[1] + p1[1]) * 0.5 + nz * off;
                        let near_jc = net
                            .junctions
                            .iter()
                            .any(|jc| jc.arm_count >= 2 && (cx - jc.x).hypot(cz - jc.z) < jc.radius + 5.8);
                        let near_rb = ctx
                            .roadblocks
                            .iter()
                            .any(|rb| (cx - rb.cx).hypot(cz - rb.cz) < 7.8);
                        let near_fc = fc_world_centers
                            .iter()
                            .any(|fc| (cx - fc[0]).hypot(cz - fc[1]) < 14.0)
                            || ctx
                                .forecourt_crossovers
                                .iter()
                                .any(|co| (cx - co.cx).hypot(cz - co.cz) < 7.5);
                        if !near_jc
                            && !near_rb
                            && !near_fc
                            && !near_water(cx, cz, 2.8)
                            && !near_door(cx, cz, 4.6)
                            && near_building(cx, cz, 1.3, false).is_none()
                            && !near_placed_prop(cx, cz, 2.4, &ctx.auto_props)
                        {
                            let is_van = (h % 4) == 0;
                            let yaw = dx.atan2(dz)
                                + if side < 0.0 { PI } else { 0.0 }
                                + (((h % 7) as f32 - 3.0) * 0.014);
                            ctx.auto_props.push(AutoProp {
                                source: "prop",
                                asset_id: if is_van { "van" } else { "saloon" },
                                x: cx,
                                y: 0.0,
                                z: cz,
                                angle: yaw,
                                scale: 1.0,
                                bounds: if is_van { [2.15, 2.36, 4.9] } else { [2.0, 1.5, 4.6] },
                                kind: "street_car",
                            });
                        }
                    }
                }
            }
            d += 10.5;
        }
    }

    // =========================================================================
    // Understory belongs to a copse. Manufactured props require a specific site.
    if !buildings.is_empty() || !net.roads.is_empty() {
        #[derive(Clone, Copy, PartialEq, Eq)]
        enum OpenZone {
            Woodland,
            TownGreen,
            Parish,
            Industrial,
            Residential,
            Waterfront,
        }

        // Precompute district polygons with classified zone tags
        let district_zones: Vec<(Vec<[f32; 2]>, OpenZone)> = scene
            .districts
            .iter()
            .filter(|d| d.points.len() >= 3)
            .map(|d| {
                let text = format!("{} {}", d.name, d.sub).to_lowercase();
                let z = if text.contains("church") || text.contains("parish") || text.contains("museum") {
                    OpenZone::Parish
                } else if text.contains("quay") || text.contains("harbour") || text.contains("dock") || text.contains("marina") {
                    OpenZone::Waterfront
                } else if text.contains("works") || text.contains("depot") || text.contains("auto") || text.contains("bus") || text.contains("sainsbury") {
                    OpenZone::Industrial
                } else if text.contains("garden") || text.contains("terrace") || text.contains("friars") {
                    OpenZone::Residential
                } else {
                    OpenZone::TownGreen
                };
                let pts: Vec<[f32; 2]> = d.points.iter().map(|p| [p.x, p.z]).collect();
                (pts, z)
            })
            .collect();

        // Owned WFC lots (carparks, plazas, concrete yards, private gardens) already have their own WFC populator;
        // keep wild open-space woodland & scrub strictly OUTSIDE walled lots (with full canopy clearance)!
        let paved_lot_polys: Vec<&Vec<[f32; 2]>> = net
            .closed_zones
            .iter()
            .filter(|z| !z.gt.water && matches!(z.gt.lot_kind, Some("carpark") | Some("plaza") | Some("yard") | Some("garden")))
            .map(|z| &z.pts)
            .collect();

        let in_paved_lot = |wx: f32, wz: f32, pad: f32| -> bool {
            for poly in &paved_lot_polys {
                if point_in_poly(wx, wz, poly) {
                    return true;
                }
                if pad > 0.0 {
                    for i in 0..poly.len() {
                        let a = poly[i];
                        let b = poly[(i + 1) % poly.len()];
                        if pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) < pad {
                            return true;
                        }
                    }
                }
            }
            false
        };

        let dist_to_water = |wx: f32, wz: f32| -> f32 {
            let mut best = if terrain.has_south_water {
                (terrain.water_north_z - wz).max(0.0)
            } else {
                f32::INFINITY
            };
            for poly in &water_polys {
                if point_in_poly(wx, wz, poly) {
                    return 0.0;
                }
                for i in 0..poly.len() {
                    let a = poly[i];
                    let b = poly[(i + 1) % poly.len()];
                    best = best.min(pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]));
                }
            }
            for &(a, b, hw) in &water_open {
                best = best.min((pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) - hw).max(0.0));
            }
            best
        };

        // Measure openness (distance to nearest building / road edge / paved lot)
        let openness_at = |wx: f32, wz: f32| -> f32 {
            let mut d = dist_nearest_road(wx, wz);
            for b in buildings {
                let wb = b.world_bounds;
                let dx = (wb.x0 - wx).max(0.0).max(wx - wb.x1);
                let dz = (wb.z0 - wz).max(0.0).max(wz - wb.z1);
                d = d.min(dx.hypot(dz));
            }
            for poly in &paved_lot_polys {
                for i in 0..poly.len() {
                    let a = poly[i];
                    let b = poly[(i + 1) % poly.len()];
                    d = d.min(pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]));
                }
            }
            d
        };

        // Smooth woodland patch coherence so trees form organic British copses rather than random noise
        let woodland_patch = |wx: f32, wz: f32| -> f32 {
            let v1 = (wx * 0.055 + 1.2).sin() * (wz * 0.052 - 0.8).cos();
            let v2 = ((wx * 0.038 - wz * 0.044) + 2.1).sin();
            (v1 * 0.55 + v2 * 0.45) * 0.5 + 0.5
        };

        let classify_open_zone = |wx: f32, wz: f32, openness: f32| -> OpenZone {
            let mut base = None;
            for (poly, z) in &district_zones {
                if point_in_poly(wx, wz, poly) {
                    base = Some(*z);
                    break;
                }
            }
            let z = base.unwrap_or_else(|| {
                if dist_to_water(wx, wz) < 16.0 {
                    return OpenZone::Waterfront;
                }
                let mut ind = 0.0f32;
                let mut res = 0.0f32;
                let mut chu = 0.0f32;
                let mut com = 0.0f32;
                for b in buildings {
                    let dd = (wx - b.world_bounds.cx).hypot(wz - b.world_bounds.cz);
                    if dd > 32.0 {
                        continue;
                    }
                    let wt = 1.0 / (dd + 4.0);
                    if b.spec.is_church {
                        chu += wt * 1.6;
                    } else if b.spec.industrial {
                        ind += wt;
                    } else if b.spec.is_residential {
                        res += wt;
                    } else {
                        com += wt;
                    }
                }
                if chu > ind && chu > res && chu > com {
                    OpenZone::Parish
                } else if ind > res && ind > com {
                    OpenZone::Industrial
                } else if res > com {
                    OpenZone::Residential
                } else {
                    OpenZone::TownGreen
                }
            });
            // Large open grassy pockets (>= 6.2m from buildings/roads) naturally form wooded copses!
            if openness >= 6.2 && z != OpenZone::Industrial && (woodland_patch(wx, wz) > 0.44 || openness >= 9.0) {
                OpenZone::Woodland
            } else {
                z
            }
        };

        let open_spot_clear = |wx: f32, wz: f32, r: f32, props: &[AutoProp]| -> bool {
            if terrain.is_underwater(wx, wz) || near_water(wx, wz, r + 1.2) {
                return false;
            }
            if near_road_sw(wx, wz, r + 0.75) {
                return false;
            }
            if near_building(wx, wz, r + 1.35, true).is_some() {
                return false;
            }
            if in_paved_lot(wx, wz, r + 1.85) {
                return false;
            }
            if near_door(wx, wz, r + 2.8) || near_lot_gate(wx, wz, r + 3.6) {
                return false;
            }
            if ctx.forecourt_crossovers.iter().any(|co| pt_in_crossover_obb(co, wx, wz, r + 1.6, r + 2.4)) {
                return false;
            }
            if near_any_wall(wx, wz, r + 0.85, &ctx.auto_walls) {
                return false;
            }
            if ctx.roadblocks.iter().any(|rb| (wx - rb.cx).hypot(wz - rb.cz) < r + 5.2) {
                return false;
            }
            if near_placed_prop(wx, wz, r, props) {
                return false;
            }
            true
        };

        let x0 = terrain.map_x0 - 4.0;
        let x1 = terrain.map_x1 + 4.0;
        let z0 = terrain.map_z0 - 4.0;
        let z1 = if terrain.has_south_water {
            (terrain.water_north_z - 2.5).min(terrain.map_z1 + 4.0)
        } else {
            terrain.map_z1 + 4.0
        };

        // Pass 5A: Multi-Layer Wooded Copses & Shade Trees + Tucked Understory Scrub/Logs!
        let mut tree_centers: Vec<([f32; 2], OpenZone)> = Vec::new();
        let tree_step = 5.4f32;
        let mut wz = z0 + 2.0;
        while wz <= z1 - 2.0 {
            let mut wx = x0 + 2.0;
            while wx <= x1 - 2.0 {
                let h = hash2(wx, wz, 311);
                let jx = wx + (((h % 100) as f32 / 100.0) - 0.5) * 2.8;
                let jz = wz + ((((h >> 8) % 100) as f32 / 100.0) - 0.5) * 2.8;
                let open = openness_at(jx, jz);
                if open >= 3.2 {
                    let zone = classify_open_zone(jx, jz, open);
                    let tree_chance = match zone {
                        OpenZone::Woodland => 78,
                        OpenZone::Parish => 44,
                        OpenZone::Residential => 42,
                        OpenZone::Waterfront => 34,
                        OpenZone::TownGreen => 36,
                        OpenZone::Industrial => 16,
                    };
                    let min_tree_sep = if zone == OpenZone::Woodland { 5.4 } else { 7.6 };
                    let far_enough = tree_centers
                        .iter()
                        .all(|(tc, _)| (jx - tc[0]).hypot(jz - tc[1]) >= min_tree_sep);
                    if far_enough && (h % 100) < tree_chance && open_spot_clear(jx, jz, 1.55, &ctx.auto_props) {
                        let (aid, bnd, sc_base) = match zone {
                            OpenZone::Woodland => match (h >> 4) % 7 {
                                0 | 1 | 2 => ("ash", [6.2, 7.2, 5.8], 0.86),
                                3 | 4 => ("wind-pine", [4.2, 10.0, 4.2], 0.92),
                                5 => ("pollard", [6.0, 5.8, 5.8], 0.85),
                                _ => ("snag", [3.2, 5.4, 3.2], 0.90),
                            },
                            OpenZone::Waterfront => if (h >> 4) % 2 == 0 {
                                ("pollard", [6.0, 5.8, 5.8], 0.82)
                            } else {
                                ("wind-pine", [4.2, 10.0, 4.2], 0.88)
                            },
                            OpenZone::Residential => if (h >> 4) % 2 == 0 {
                                ("apple", [5.2, 5.0, 4.6], 0.82)
                            } else {
                                ("ash", [6.2, 7.2, 5.8], 0.78)
                            },
                            OpenZone::Parish => if (h >> 4) % 3 == 0 {
                                ("pollard", [6.0, 5.8, 5.8], 0.86)
                            } else {
                                ("ash", [6.2, 7.2, 5.8], 0.88)
                            },
                            OpenZone::Industrial => ("wind-pine", [4.2, 10.0, 4.2], 0.80),
                            OpenZone::TownGreen => if (h >> 4) % 3 == 0 {
                                ("apple", [5.2, 5.0, 4.6], 0.84)
                            } else {
                                ("ash", [6.2, 7.2, 5.8], 0.84)
                            },
                        };
                        let sc = sc_base + ((h >> 12) % 24) as f32 * 0.01;
                        let ang = ((h >> 16) % 628) as f32 * 0.01;
                        ctx.auto_props.push(AutoProp {
                            source: "street",
                            asset_id: aid,
                            x: jx,
                            y: 0.0,
                            z: jz,
                            angle: ang,
                            scale: sc,
                            bounds: bnd,
                            kind: "woodland",
                        });
                        tree_centers.push(([jx, jz], zone));

                        // Cluster 1-2 understory briar thickets, reeds, or felled logs around woodland canopy trunks!
                        let n_under = if zone == OpenZone::Woodland { 2 } else { 1 };
                        for ui in 0..n_under {
                            let uh = hash2(jx + ui as f32 * 5.0, jz - ui as f32 * 3.0, 523);
                            let u_ang = ((uh % 628) as f32) * 0.01;
                            let u_dist = 2.6 + ((uh >> 8) % 18) as f32 * 0.1;
                            let ux = jx + u_ang.cos() * u_dist;
                            let uz = jz + u_ang.sin() * u_dist;
                            if open_spot_clear(ux, uz, 1.05, &ctx.auto_props) {
                                let in_divot = terrain.micro_delta(ux, uz) < -0.10;
                                let (uaid, ubnd, usc) = if in_divot {
                                    ("rushes", [1.5, 1.7, 1.4], 1.05)
                                } else {
                                    ("thorn", [2.8, 1.5, 2.5], 0.85 + ((uh >> 12) % 25) as f32 * 0.01)
                                };
                                ctx.auto_props.push(AutoProp {
                                    source: "street",
                                    asset_id: uaid,
                                    x: ux,
                                    y: 0.0,
                                    z: uz,
                                    angle: ((uh >> 14) % 628) as f32 * 0.01,
                                    scale: usc,
                                    bounds: ubnd,
                                    kind: "open_understory",
                                });
                            }
                        }
                    }
                }
                wx += tree_step;
            }
            wz += tree_step;
        }

    }

    // M1: Build Unified Spatial SDF & Clearance Ledger once for DoorPaths, Wall Smoothing & Pole Filtering!
    let ledger = crate::spatial_sdf::SpatialLedger::build(net, buildings);

    // M3: Exact Door-Anchored Paved Garden & Entrance Footpaths (replaces guessed UV paths; skips flush shopfronts already welded onto sidewalks!)
    ctx.door_paths = generate_door_paths(&ledger, net, buildings, flush_aprons);

    // M2: Unified Reactive Wall/Fence Smoothing & Negotiation Pass (Tiny Glade + MarkovJunior rewrites!)
    ctx.resolved_walls = smooth_resolved_walls(scene, &ctx.auto_walls, &ledger, &ctx.door_paths, buildings);

    // 6. AUTOMATIC STREETLIGHTS + CHAINED TELEGRAPH POLES + OVERHEAD CATENARY CABLES + BUILDING WALL TERMINALS!
    //    Runs automatically on EVERY map (Kestrel, OSM towns, freehand painted roads, all presets!)
    {
        let in_other_road = |x: f32, z: f32, skip_ri: usize| -> bool {
            for (oj, or) in net.roads.iter().enumerate() {
                if oj == skip_ri || or.pts.len() < 2 {
                    continue;
                }
                for k in 1..or.pts.len() {
                    let d = pt_seg_dist(x, z, or.pts[k - 1][0], or.pts[k - 1][1], or.pts[k][0], or.pts[k][1]);
                    if d < or.half_w + 0.55 {
                        return true;
                    }
                }
            }
            false
        };

        // Keep trunk cables hugging the street right-of-way (NEVER cutting chords across fenced yards or compounds!)
        let wire_in_road_corridor = |ax: f32, az: f32, bx: f32, bz: f32| -> bool {
            let steps = 8usize;
            for k in 1..steps {
                let t = k as f32 / steps as f32;
                let wx = ax + (bx - ax) * t;
                let wz = az + (bz - az) * t;
                let mut ok = net
                    .junctions
                    .iter()
                    .any(|jc| (wx - jc.x).hypot(wz - jc.z) <= jc.radius + 3.4);
                if !ok {
                    'roads: for r in &net.roads {
                        if r.is_pavement_band || r.pts.len() < 2 {
                            continue;
                        }
                        let lim = r.half_w + r.sidewalk_w.max(1.2) + 2.6;
                        for j in 1..r.pts.len() {
                            if pt_seg_dist(wx, wz, r.pts[j - 1][0], r.pts[j - 1][1], r.pts[j][0], r.pts[j][1]) <= lim {
                                ok = true;
                                break 'roads;
                            }
                        }
                    }
                }
                if !ok {
                    return false;
                }
            }
            true
        };

        let mut pole_road_runs: Vec<Vec<usize>> = vec![Vec::new(); net.roads.len()];

        for (ri, r) in net.roads.iter().enumerate() {
            if r.is_pavement_band || r.pts.len() < 2 || r.total_len < 12.0 {
                continue;
            }
            let sw = if r.sidewalk_w > 0.3 { r.sidewalk_w } else { 0.85 };
            let lamp_off = r.half_w + (sw - 0.34).clamp(0.42, 2.05);
            let pole_off = r.half_w + (sw - 0.28).clamp(0.50, 2.15);

            // 6A. Staggered British Swan-Neck Streetlights (~21m along every street, alternating sides!)
            let lamp_step = 21.0f32;
            let mut d = 8.0f32;
            let mut li = 0usize;
            while d < r.total_len - 6.0 {
                let in_jc = r
                    .junction_clips
                    .iter()
                    .any(|&(c0, c1)| d >= c0 - 3.6 && d <= c1 + 3.6);
                if !in_jc {
                    let (pt, tang) = sample_poly_dist(&r.pts, &r.dists, d);
                    let side = if (li + ri) % 2 == 0 { 1.0f32 } else { -1.0f32 };
                    let nx = -tang[1] * side;
                    let nz = tang[0] * side;
                    let lx = pt[0] + nx * lamp_off;
                    let lz = pt[1] + nz * lamp_off;
                    let clear = !near_water(lx, lz, 0.55)
                        && !in_other_road(lx, lz, ri)
                        && near_building(lx, lz, 1.28, false).is_none()
                        && !ledger.in_building(lx, lz, 0.55, true)
                        && !ledger.in_door_cone(lx, lz, 0.45)
                        && !near_door(lx, lz, 2.4)
                        && !ctx
                            .resolved_walls
                            .iter()
                            .any(|w| pt_seg_dist(lx, lz, w.ax, w.az, w.bx, w.bz) < 0.80)
                        && !ctx
                            .forecourt_crossovers
                            .iter()
                            .any(|co| in_co_obb(co, lx, lz, 0.9, 1.8))
                        && !ctx
                            .street_lamps
                            .iter()
                            .any(|sl| (lx - sl.x).hypot(lz - sl.z) < 13.5)
                        && !net
                            .junctions
                            .iter()
                            .any(|jc| (lx - jc.x).hypot(lz - jc.z) < jc.radius + 2.8);
                    if clear {
                        // Inward angle pointing OUT over the carriageway from the sidewalk!
                        let inward_yaw = (-nx).atan2(-nz);
                        let warm = ((hash2(lx, lz, 503) % 5) != 0) && r.half_w >= 3.0;
                        ctx.street_lamps.push(StreetLamp {
                            x: lx,
                            z: lz,
                            angle: inward_yaw,
                            warm,
                        });
                    }
                }
                d += lamp_step;
                li += 1;
            }

            // 6B. Continuous Curve-Hugging Line of Wooden Telegraph / Utility Poles along ONE consistent side of each street!
            //     Automatically picks the landward/building side (never rejected by waterfront quays!) and nudges past doors/lamps.
            let pole_step = 22.0f32;
            let pref_side = if ri % 2 == 0 { 1.0f32 } else { -1.0f32 };
            let score_side = |s_dir: f32| -> i32 {
                let mut ok = 0i32;
                let mut d_chk = 7.0f32;
                while d_chk < r.total_len - 5.0 {
                    let (pt, tang) = sample_poly_dist(&r.pts, &r.dists, d_chk);
                    let px = pt[0] - tang[1] * s_dir * pole_off;
                    let pz = pt[1] + tang[0] * s_dir * pole_off;
                    if !near_water(px, pz, 0.65) && near_building(px, pz, 1.15, false).is_none() {
                        ok += 1;
                    }
                    d_chk += pole_step;
                }
                ok
            };
            let pole_side = if score_side(pref_side) >= score_side(-pref_side) {
                pref_side
            } else {
                -pref_side
            };
            let mut dp = 6.5f32;
            while dp < r.total_len - 5.0 {
                let mut placed = false;
                for &nudge in &[0.0f32, 3.2, -3.2, 6.0] {
                    let dn = dp + nudge;
                    if dn < 4.5 || dn > r.total_len - 4.5 {
                        continue;
                    }
                    let in_jc = r
                        .junction_clips
                        .iter()
                        .any(|&(c0, c1)| dn >= c0 - 3.2 && dn <= c1 + 3.2);
                    if in_jc {
                        continue;
                    }
                    let (pt, tang) = sample_poly_dist(&r.pts, &r.dists, dn);
                    let nx = -tang[1] * pole_side;
                    let nz = tang[0] * pole_side;
                    let px = pt[0] + nx * pole_off;
                    let pz = pt[1] + nz * pole_off;
                    let clear = !near_water(px, pz, 0.65)
                        && !in_other_road(px, pz, ri)
                        && near_building(px, pz, 1.15, false).is_none()
                        && !ledger.in_building(px, pz, 0.65, true)
                        && !ledger.in_door_cone(px, pz, 0.50)
                        && !near_door(px, pz, 2.2)
                        && !ctx
                            .resolved_walls
                            .iter()
                            .any(|w| pt_seg_dist(px, pz, w.ax, w.az, w.bx, w.bz) < 1.35)
                        && !net
                            .join_assets
                            .iter()
                            .any(|ja| (px - ja.cx).hypot(pz - ja.cz) < ja.half_w + 2.4)
                        && !ctx
                            .forecourt_crossovers
                            .iter()
                            .any(|co| in_co_obb(co, px, pz, 1.0, 2.0))
                        && !ctx
                            .street_lamps
                            .iter()
                            .any(|sl| (px - sl.x).hypot(pz - sl.z) < 4.0)
                        && !ctx
                            .telegraph_poles
                            .iter()
                            .any(|tp| (px - tp.x).hypot(pz - tp.z) < 13.5)
                        && !net
                            .junctions
                            .iter()
                            .any(|jc| (px - jc.x).hypot(pz - jc.z) < jc.radius + 2.2);
                    if clear {
                        let street_yaw = tang[0].atan2(tang[1]);
                        let pidx = ctx.telegraph_poles.len();
                        ctx.telegraph_poles.push(TelegraphPole {
                            x: px,
                            z: pz,
                            street_yaw,
                            arm_h: 6.75,
                        });
                        pole_road_runs[ri].push(pidx);
                        placed = true;
                        break;
                    }
                }
                let _ = placed;
                dp += pole_step;
            }
        }

        // Helper: check straight wire segment does not slice through any building, gas canopy, or overhead gangway!
        let wire_clear_of_buildings = |ax: f32, az: f32, bx: f32, bz: f32, ignore_bldg: Option<usize>| -> bool {
            let steps = 8usize;
            for k in 1..steps {
                let t = k as f32 / steps as f32;
                let wx = ax + (bx - ax) * t;
                let wz = az + (bz - az) * t;
                if let Some(bi) = near_building(wx, wz, 0.15, true) {
                    if Some(bi) != ignore_bldg {
                        return false;
                    }
                }
            }
            true
        };

        // Helper: emit 2 or 3 parallel sagging overhead cables between two telegraph poles' crossarms!
        let mut pole_links: std::collections::HashSet<(usize, usize)> = std::collections::HashSet::new();
        let link_poles = |ia: usize,
                          ib: usize,
                          n_lines: usize,
                          pole_links: &mut std::collections::HashSet<(usize, usize)>,
                          wires: &mut Vec<OverheadWire>,
                          poles: &[TelegraphPole]| {
            let key = if ia < ib { (ia, ib) } else { (ib, ia) };
            if !pole_links.insert(key) {
                return;
            }
            let pa = &poles[ia];
            let pb = &poles[ib];
            let dist = (pb.x - pa.x).hypot(pb.z - pa.z);
            if dist < 4.0 || dist > 52.0 {
                return;
            }
            // Crossarm perpendicular vector for each pole (aligned so parallel wires never twist into an X!)
            let (mut rax, mut raz) = (pa.street_yaw.cos(), -pa.street_yaw.sin());
            let (mut rbx, mut rbz) = (pb.street_yaw.cos(), -pb.street_yaw.sin());
            if rax * rbx + raz * rbz < 0.0 {
                rbx = -rbx;
                rbz = -rbz;
            }
            let _ = (&mut rax, &mut raz);
            let sag = (dist * 0.032).clamp(0.28, 0.98);
            let offs: &[f32] = if n_lines >= 3 {
                &[-0.86, 0.0, 0.86]
            } else {
                &[-0.86, 0.86]
            };
            for &u in offs {
                wires.push(OverheadWire {
                    ax: pa.x + rax * u,
                    ay: pa.arm_h + 0.14,
                    az: pa.z + raz * u,
                    bx: pb.x + rbx * u,
                    by: pb.arm_h + 0.14,
                    bz: pb.z + rbz * u,
                    sag,
                    b_is_abs_y: false,
                    thickness: 0.042,
                });
            }
        };

        // 6C. Chain consecutive telegraph poles along every street (3 parallel trunk lines hugging the road corridor!)
        for run in &pole_road_runs {
            for k in 1..run.len() {
                let ia = run[k - 1];
                let ib = run[k];
                let pa = &ctx.telegraph_poles[ia];
                let pb = &ctx.telegraph_poles[ib];
                if (pb.x - pa.x).hypot(pb.z - pa.z) <= 50.0
                    && wire_clear_of_buildings(pa.x, pa.z, pb.x, pb.z, None)
                    && wire_in_road_corridor(pa.x, pa.z, pb.x, pb.z)
                {
                    link_poles(ia, ib, 3, &mut pole_links, &mut ctx.overhead_wires, &ctx.telegraph_poles);
                }
            }
        }

        // 6D. Cross-junction trunk feeder cables connecting road-end / corner poles strictly ACROSS intersections!
        let n_poles = ctx.telegraph_poles.len();
        for i in 0..n_poles {
            let deg = pole_links.iter().filter(|&&(a, b)| a == i || b == i).count();
            if deg >= 2 {
                continue;
            }
            let pa = &ctx.telegraph_poles[i];
            let mut best_j: Option<(usize, f32)> = None;
            for j in 0..n_poles {
                if i == j {
                    continue;
                }
                let key = if i < j { (i, j) } else { (j, i) };
                if pole_links.contains(&key) {
                    continue;
                }
                let pb = &ctx.telegraph_poles[j];
                let dist = (pb.x - pa.x).hypot(pb.z - pa.z);
                if dist >= 10.0
                    && dist <= 32.0
                    && wire_clear_of_buildings(pa.x, pa.z, pb.x, pb.z, None)
                    && wire_in_road_corridor(pa.x, pa.z, pb.x, pb.z)
                {
                    if best_j.map(|(_, bd)| dist < bd).unwrap_or(true) {
                        best_j = Some((j, dist));
                    }
                }
            }
            if let Some((j, _)) = best_j {
                link_poles(i, j, 2, &mut pole_links, &mut ctx.overhead_wires, &ctx.telegraph_poles);
            }
        }

        // 6E. Overhead Service Drop-Wires from nearest Telegraph Pole -> Mounted Building Wall Terminals!
        for (bi, b) in buildings.iter().enumerate() {
            if b.structure.is_some() || b.edges.is_empty() || ctx.telegraph_poles.is_empty() {
                continue;
            }
            // Find nearest telegraph pole within 32m of building center
            let mut best_pole: Option<(usize, f32)> = None;
            for (pi, p) in ctx.telegraph_poles.iter().enumerate() {
                let d = (p.x - b.world_bounds.cx).hypot(p.z - b.world_bounds.cz);
                if d <= 32.0 && best_pole.map(|(_, bd)| d < bd).unwrap_or(true) {
                    best_pole = Some((pi, d));
                }
            }
            let Some((pi, _)) = best_pole else { continue };
            let pole = &ctx.telegraph_poles[pi];
            let cs = b.xform.angle.cos();
            let sn = b.xform.angle.sin();

            // Pick the closest exterior facade edge facing toward the pole for the wall terminal mount!
            let mut best_term: Option<([f32; 2], [f32; 2], f32, u32)> = None;
            for e in &b.edges {
                if e.is_party {
                    continue;
                }
                let ep = local_to_world_xf(&b.xform, e.wx, e.wz);
                let enx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
                let enz = -e.dir.dx as f32 * sn + e.dir.dz as f32 * cs;
                let vx = pole.x - ep[0];
                let vz = pole.z - ep[1];
                let d = vx.hypot(vz).max(1e-4);
                let facing = (vx * enx + vz * enz) / d;
                if facing < 0.15 {
                    continue;
                }
                let score = d - facing * 2.5;
                if best_term.map(|(_, _, bs, _)| score < bs).unwrap_or(true) {
                    best_term = Some((ep, [enx, enz], score, e.floors));
                }
            }
            if let Some((ep, en, _, fl)) = best_term {
                // M18: Shift building WallTerminal horizontally onto the SOLID MASONRY PIER between windows
                // (`±(CELL_SIZE * 0.5 - 0.24) = ±1.26m`) so the 2.2m vertical conduit NEVER crosses glass panes!
                let etx = -en[1];
                let etz = en[0];
                let pier_sgn = if (pole.x - ep[0]) * etx + (pole.z - ep[1]) * etz >= 0.0 { 1.0f32 } else { -1.0 };
                let pier_off = 1.26 * pier_sgn;
                let tx = ep[0] + etx * pier_off + en[0] * 0.04;
                let tz = ep[1] + etz * pier_off + en[1] * 0.04;
                let dist = (pole.x - tx).hypot(pole.z - tz);
                let wire_ok = dist >= 2.8
                    && dist <= 32.0
                    && wire_clear_of_buildings(pole.x, pole.z, tx, tz, Some(bi))
                    && (1..8).all(|k| {
                        let t = k as f32 / 8.0;
                        let wx = pole.x + (tx - pole.x) * t;
                        let wz = pole.z + (tz - pole.z) * t;
                        near_building(wx, wz, 0.72, true).map(|obi| obi == bi).unwrap_or(true)
                    });
                if wire_ok {
                    // M18: Mount high enough (`>= 3.35m`) to clear shopfront awnings & upper window heads cleanly!
                    let attach_h = (b.style.story_height * (fl.min(2) as f32) - 0.22).clamp(3.35, 6.75);
                    let ty = b.base_y + attach_h;
                    ctx.wall_terminals.push(WallTerminal {
                        x: tx,
                        y: ty,
                        z: tz,
                        nx: en[0],
                        nz: en[1],
                    });
                    // Pick the lower crossarm porcelain insulator facing the building (±0.48m along local X)
                    let rx = pole.street_yaw.cos();
                    let rz = -pole.street_yaw.sin();
                    let side_u = if (tx - pole.x) * rx + (tz - pole.z) * rz >= 0.0 { 0.48 } else { -0.48 };
                    // Insulated drop-wire from pole's lower service insulator straight to building terminal pin!
                    let sag = (dist * 0.032).clamp(0.16, 0.62);
                    ctx.overhead_wires.push(OverheadWire {
                        ax: pole.x + rx * side_u,
                        ay: pole.arm_h - 0.40,
                        az: pole.z + rz * side_u,
                        bx: tx + en[0] * 0.16,
                        by: ty + 0.20,
                        bz: tz + en[1] * 0.16,
                        sag,
                        b_is_abs_y: true,
                        thickness: 0.034,
                    });
                }
            }
        }
    }

    crate::dressing::finish(&mut ctx, scene, buildings, &ledger,net);

    if !scene.suppressed_auto_props.is_empty() {
        ctx.auto_props.retain(|ap| {
            scene
                .suppressed_auto_props
                .iter()
                .all(|s| (ap.x - s[0]).hypot(ap.z - s[1]) > 0.35)
        });
    }

    ctx
}

fn sample_poly_dist(pts: &[[f32; 2]], dists: &[f32], target_d: f32) -> ([f32; 2], [f32; 2]) {
    let n = pts.len();
    if n < 2 {
        return (pts.first().copied().unwrap_or([0.0, 0.0]), [1.0, 0.0]);
    }
    let d = target_d.clamp(0.0, *dists.last().unwrap_or(&0.0));
    for i in 0..(n - 1) {
        if d <= dists[i + 1] + 1e-4 || i + 2 == n {
            let span = (dists[i + 1] - dists[i]).max(1e-5);
            let t = ((d - dists[i]) / span).clamp(0.0, 1.0);
            let p = [
                pts[i][0] + (pts[i + 1][0] - pts[i][0]) * t,
                pts[i][1] + (pts[i + 1][1] - pts[i][1]) * t,
            ];
            let mut dx = pts[i + 1][0] - pts[i][0];
            let mut dz = pts[i + 1][1] - pts[i][1];
            let l = dx.hypot(dz).max(1e-5);
            dx /= l;
            dz /= l;
            return (p, [dx, dz]);
        }
    }
    (pts[n - 1], [1.0, 0.0])
}

/// M3: Exact Door-Anchored Paved Garden & Entrance Footpaths!
/// Reads every accessible building's TRUE solved exterior door sill & outward normal,
/// and if the door opens onto unpaved grass, routes a clean `1.65m` flagstone path straight
/// to the nearest road sidewalk or pedestrian alley!
fn generate_door_paths(
    ledger: &crate::spatial_sdf::SpatialLedger,
    net: &RoadNetwork,
    buildings: &[SolvedBuilding],
    flush_aprons: &[crate::wfc_solver::FlushShopApron],
) -> Vec<DoorPath> {
    let mut paths: Vec<DoorPath> = Vec::new();
    let is_paved_surface = |x: f32, z: f32| -> bool {
        if ledger.in_vehicular_road(x, z, 0.10, true) || ledger.in_pavement_path(x, z, 0.15) {
            return true;
        }
        if flush_aprons.iter().any(|ap| point_in_poly(x, z, &ap.quad)) {
            return true;
        }
        net.closed_zones.iter().any(|cz| {
            matches!(
                cz.ground_type.as_str(),
                "carpark" | "concrete_yard" | "dock_apron" | "common_plaza" | "cobble" | "pavement"
            ) && cz.pts.len() >= 3
                && point_in_poly(x, z, &cz.pts)
        })
    };

    for dc in &ledger.doors {
        if dc.is_roller {
            continue;
        }
        let b = &buildings[dc.bldg_idx];
        if b.structure.is_some() || b.spec.non_accessible {
            continue;
        }
        let p_step = [dc.sill[0] + dc.out_dir[0] * 0.85, dc.sill[1] + dc.out_dir[1] * 0.85];
        if is_paved_surface(p_step[0], p_step[1]) {
            continue;
        }

        // Raymarch straight out from the exact door sill along `out_dir` (up to 18.0m) until we hit a sidewalk/alley/plaza!
        let mut hit_dist: Option<f32> = None;
        let max_d = 18.0f32;
        let step_d = 0.45f32;
        let mut d = 1.2f32;
        while d <= max_d {
            let qx = dc.sill[0] + dc.out_dir[0] * d;
            let qz = dc.sill[1] + dc.out_dir[1] * d;
            // Stop if we would collide with another building or water!
            if ledger.in_water_or_quay(qx, qz, 0.6) {
                break;
            }
            let hit_other_b = ledger.buildings.iter().any(|ob| {
                if ob.bldg_idx == dc.bldg_idx {
                    return false;
                }
                let rx = qx - ob.cx;
                let rz = qz - ob.cz;
                (rx * ob.ux[0] + rz * ob.ux[1]).abs() <= ob.hx + 0.55
                    && (rx * ob.uz[0] + rz * ob.uz[1]).abs() <= ob.hz + 0.55
            });
            if hit_other_b {
                break;
            }
            if is_paved_surface(qx, qz) {
                hit_dist = Some((d + 0.55).min(max_d));
                break;
            }
            d += step_d;
        }

        if let Some(hd) = hit_dist {
            if hd >= 1.5 {
                let start = [dc.sill[0] + dc.out_dir[0] * 0.12, dc.sill[1] + dc.out_dir[1] * 0.12];
                let end = [dc.sill[0] + dc.out_dir[0] * hd, dc.sill[1] + dc.out_dir[1] * hd];
                paths.push(DoorPath {
                    ax: start[0],
                    az: start[1],
                    bx: end[0],
                    bz: end[1],
                    width: 1.65,
                });
            }
        }
    }
    paths
}

fn is_gate_type(wt: &str) -> bool {
    matches!(
        wt,
        "garden_gate" | "iron_gate" | "yard_gate" | "brick_arch_entry" | "gate_entry"
    )
}

fn is_low_or_brick_wall(wt: &str) -> bool {
    matches!(
        wt,
        "brick_wall" | "short_wall" | "stone_wall" | "brick_pier_railings" | "timber_fence" | "privet_hedge"
    )
}

fn matching_gate_for_wall(wt: &str) -> Option<&'static str> {
    match wt {
        "knee_rail" | "steel_railing" | "guard_rail" | "timber_balustrade" => None,
        "timber_fence" | "short_wall" | "privet_hedge" | "tall_hedgerow" => Some("garden_gate"),
        "precast_wall" | "palisade_fence" | "corrugated_fence" | "mesh_fence" => Some("iron_gate"),
        _ => Some("iron_gate"),
    }
}

pub(crate) fn is_manual_wall(source_uid: &Option<String>) -> bool {
    source_uid
        .as_deref()
        .map(|u| u.starts_with("auto_wall_") || u.starts_with("wall_"))
        .unwrap_or(false)
}

fn seg_matches_suppressed(ax: f32, az: f32, bx: f32, bz: f32, suppressed: &[[f32; 4]]) -> bool {
    let dx = bx - ax;
    let dz = bz - az;
    let len = dx.hypot(dz);
    if len < 0.05 {
        return false;
    }
    let ux = dx / len;
    let uz = dz / len;
    let mx = 0.5 * (ax + bx);
    let mz = 0.5 * (az + bz);
    for s in suppressed {
        let sdx = s[2] - s[0];
        let sdz = s[3] - s[1];
        let slen = sdx.hypot(sdz);
        if slen < 0.05 {
            continue;
        }
        let sux = sdx / slen;
        let suz = sdz / slen;
        if (ux * sux + uz * suz).abs() < 0.85 {
            continue;
        }
        let smx = 0.5 * (s[0] + s[2]);
        let smz = 0.5 * (s[1] + s[3]);
        if pt_seg_dist(mx, mz, s[0], s[1], s[2], s[3]) > 0.90
            && pt_seg_dist(smx, smz, ax, az, bx, bz) > 0.90
        {
            continue;
        }
        let p0 = (ax - s[0]) * sux + (az - s[1]) * suz;
        let p1 = (bx - s[0]) * sux + (bz - s[1]) * suz;
        let lo = p0.min(p1).max(0.0);
        let hi = p0.max(p1).min(slen);
        let overlap = hi - lo;
        let min_len = len.min(slen);
        let perp = ((mx - s[0]) * (-suz) + (mz - s[1]) * sux).abs();
        if perp <= 0.78 && overlap >= (min_len * 0.55).max(0.45) {
            return true;
        }
    }
    false
}

/// Coarse cuts for the quay, carriageways and footpath crossings. The final
/// pass fits the remaining panels to exact occupied faces and gate sockets.
fn smooth_resolved_walls(
    scene: &Scene,
    auto_walls: &[AutoWall],
    ledger: &crate::spatial_sdf::SpatialLedger,
    door_paths: &[DoorPath],
    buildings: &[SolvedBuilding],
) -> Vec<AutoWall> {
    let mut raw: Vec<AutoWall> = Vec::with_capacity(scene.walls.len() * 2 + auto_walls.len());
    for w in &scene.walls {
        let pts = sample_wall(w, 1.5);
        for win in pts.windows(2) {
            if (win[1][0] - win[0][0]).hypot(win[1][1] - win[0][1]) >= 0.35 {
                raw.push(AutoWall {
                    ax: win[0][0],
                    az: win[0][1],
                    bx: win[1][0],
                    bz: win[1][1],
                    wall_type: w.wall_type.clone(),
                    kind: "user",
                    source_uid: Some(w.uid.clone()),
                });
            }
        }
    }
    for aw in auto_walls {
        if (aw.bx - aw.ax).hypot(aw.bz - aw.az) >= 0.35 {
            raw.push(aw.clone());
        }
    }

    crate::connections::align_paths(&mut raw,door_paths);

    // Check if point hits a `DoorPath` or `pavement` corridor, returning `(hit, path_dir)`!
    let hit_ped_path = |x: f32, z: f32, dx: f32, dz: f32| -> Option<[f32; 2]> {
        for r in &ledger.roads {
            if !r.is_pavement {
                continue;
            }
            for k in 1..r.pts.len() {
                let a = r.pts[k - 1];
                let b = r.pts[k];
                let along = ((b[0]-a[0])*dx+(b[1]-a[1])*dz).abs() > 0.95*(b[0]-a[0]).hypot(b[1]-a[1]);
                let thr = if along && r.half_w>=1.35 { r.half_w - 0.12 } else { r.half_w + 0.24 };
                if pt_seg_dist(x, z, a[0], a[1], b[0], b[1]) < thr {
                    let dx = b[0] - a[0];
                    let dz = b[1] - a[1];
                    let l = dx.hypot(dz).max(1e-4);
                    return Some([dx / l, dz / l]);
                }
            }
        }
        for dp in door_paths {
            if pt_seg_dist(x, z, dp.ax, dp.az, dp.bx, dp.bz) < dp.width * 0.5 + 0.22 {
                let dx = dp.bx - dp.ax;
                let dz = dp.bz - dp.az;
                let l = dx.hypot(dz).max(1e-4);
                return Some([dx / l, dz / l]);
            }
        }
        None
    };

    // RULES 1, 2 & 3: Water-Quay, Building, DoorCone, Vehicular Road & Pedestrian Path Reactive Carving!
    let mut carved: Vec<AutoWall> = Vec::with_capacity(raw.len() + 24);
    let mut existing_gate_centers: Vec<[f32; 2]> = Vec::new();
    for w in &raw {
        if is_gate_type(&w.wall_type) {
            let mx = 0.5 * (w.ax + w.bx);
            let mz = 0.5 * (w.az + w.bz);
            let a_in_water = ledger.in_water_or_quay(w.ax, w.az, 4.4)
                || ledger.in_water_or_quay(w.bx, w.bz, 4.4)
                || ledger.in_water_or_quay(mx, mz, 4.4);
            let hits_bldg = ledger.in_building(mx, mz, 0.15, false);
            let hits_tarmac = ledger.in_vehicular_road(mx, mz, -0.15, false);
            // Only reject a gate if its piers sit directly jammed inside a door sill (<1.6m!)
            let jams_door = ledger.doors.iter().any(|dc| {
                let rx = mx - dc.sill[0];
                let rz = mz - dc.sill[1];
                let fwd = rx * dc.out_dir[0] + rz * dc.out_dir[1];
                let lat = (rx * (-dc.out_dir[1]) + rz * dc.out_dir[0]).abs();
                (fwd > -0.3 && fwd < 1.85 && lat < dc.half_w + 0.15)
                    || (w.ax - dc.sill[0]).hypot(w.az - dc.sill[1]) < 1.35
                    || (w.bx - dc.sill[0]).hypot(w.bz - dc.sill[1]) < 1.35
            });
            if is_manual_wall(&w.source_uid) || (!a_in_water && !hits_bldg && !hits_tarmac && !jams_door) {
                existing_gate_centers.push([mx, mz]);
                carved.push(w.clone());
            }
        }
    }

    for w in &raw {
        if is_gate_type(&w.wall_type) {
            continue;
        }
        let len = (w.bx - w.ax).hypot(w.bz - w.az);
        if len < 0.5 {
            continue;
        }
        // User-drawn or promoted auto-walls (`wall_*` / `auto_wall_*`) keep direct WYSIWYG geometry
        // so dragging/repositioning them never makes them vanish over tarmac or a DoorPath!
        if is_manual_wall(&w.source_uid) {
            carved.push(w.clone());
            continue;
        }
        let wdx = (w.bx - w.ax) / len;
        let wdz = (w.bz - w.az) / len;
        let steps = ((len / 0.35).ceil() as usize).max(4);
        // Sample state: 0 = clear solid wall, 1 = hard blocked (water/bldg/door_cone/veh_road), 2 = ped path crossing
        let mut states = vec![0u8; steps];
        let mut cross_dirs = vec![[0.0f32, 0.0f32]; steps];
        for k in 0..steps {
            let tm = (k as f32 + 0.5) / steps as f32;
            let px = w.ax + (w.bx - w.ax) * tm;
            let pz = w.az + (w.bz - w.az) * tm;
            if ledger.in_water_or_quay(px, pz, 4.4)
                || ledger.in_building(px, pz, 0.22, false)
                || ledger.in_vehicular_road(px, pz, 0.25, true)
            {
                states[k] = 1;
            } else if let Some(pdir) = hit_ped_path(px, pz, wdx, wdz) {
                states[k] = 2;
                cross_dirs[k] = pdir;
            }
        }

        // Emit clear solid spans (`state == 0`) AND detect transverse pedestrian path crossings (`state == 2`)!
        let mut i = 0usize;
        while i < steps {
            let st = states[i];
            let mut j = i + 1;
            while j < steps && states[j] == st {
                j += 1;
            }
            let t0 = i as f32 / steps as f32;
            let t1 = j as f32 / steps as f32;
            let pa = [w.ax + (w.bx - w.ax) * t0, w.az + (w.bz - w.az) * t0];
            let pb = [w.ax + (w.bx - w.ax) * t1, w.az + (w.bz - w.az) * t1];
            let slen = (pb[0] - pa[0]).hypot(pb[1] - pa[1]);

            if st == 0 && slen >= 0.45 {
                carved.push(AutoWall {
                    ax: pa[0],
                    az: pa[1],
                    bx: pb[0],
                    bz: pb[1],
                    wall_type: w.wall_type.clone(),
                    kind: w.kind,
                    source_uid: w.source_uid.clone(),
                });
            } else if st == 2 && i > 0 && j < steps && states[i - 1] == 0 && states[j] == 0 {
                // Transverse path cut right through a continuous wall -> auto-insert a matched open gate!
                let pdir = cross_dirs[(i + j) / 2];
                let par = (wdx * pdir[0] + wdz * pdir[1]).abs();
                let mx = 0.5 * (pa[0] + pb[0]);
                let mz = 0.5 * (pa[1] + pb[1]);
                let already_gate = existing_gate_centers
                    .iter()
                    .any(|g| (g[0] - mx).hypot(g[1] - mz) < 2.8);
                if par < 0.70 && slen >= 1.4 && slen <= 5.2 && !already_gate {
                    if let Some(gt) = matching_gate_for_wall(&w.wall_type) {
                        existing_gate_centers.push([mx, mz]);
                        carved.push(AutoWall {
                            ax: pa[0],
                            az: pa[1],
                            bx: pb[0],
                            bz: pb[1],
                            wall_type: gt.to_string(),
                            kind: "auto_gate",
                            source_uid: None,
                        });
                    }
                }
            }
            i = j;
        }
    }

    // Honor user-suppressed procedural auto-walls & auto-carved gates (promoted or deleted in 2D/3D)!
    if !scene.suppressed_auto_walls.is_empty() {
        carved.retain(|w| {
            w.source_uid.is_some()
                || !seg_matches_suppressed(w.ax, w.az, w.bx, w.bz, &scene.suppressed_auto_walls)
        });
    }

    // RULE 4: Gate Type / Height Harmonization (`yard_gate` next to waist-high brick walls -> `iron_gate`!)
    let solid_snapshot: Vec<([f32; 2], [f32; 2], String)> = carved
        .iter()
        .filter(|w| !is_gate_type(&w.wall_type))
        .map(|w| ([w.ax, w.az], [w.bx, w.bz], w.wall_type.clone()))
        .collect();
    for w in &mut carved {
        if w.wall_type == "yard_gate" && !is_manual_wall(&w.source_uid) {
            let mut near_low = 0usize;
            let mut near_tall = 0usize;
            for (sa, sb, swt) in &solid_snapshot {
                let da = pt_seg_dist(w.ax, w.az, sa[0], sa[1], sb[0], sb[1]);
                let db = pt_seg_dist(w.bx, w.bz, sa[0], sa[1], sb[0], sb[1]);
                if da.min(db) < 2.2 {
                    if is_low_or_brick_wall(swt) {
                        near_low += 1;
                    } else {
                        near_tall += 1;
                    }
                }
            }
            if near_low > near_tall {
                w.wall_type = "iron_gate".to_string();
            }
        }
    }

    // RULE 5: Inward-Only Gate Swing Orientation (gates ALWAYS open INTO gardens/courtyards, NEVER into alleys!)
    for w in &mut carved {
        if is_manual_wall(&w.source_uid) || !matches!(w.wall_type.as_str(), "garden_gate" | "iron_gate" | "brick_arch_entry") {
            continue;
        }
        let mx = 0.5 * (w.ax + w.bx);
        let mz = 0.5 * (w.az + w.bz);
        if let Some((cp, _, _)) = ledger.nearest_corridor_point(mx, mz) {
            let in_x = mx - cp[0];
            let in_z = mz - cp[1];
            let dx = w.bx - w.ax;
            let dz = w.bz - w.az;
            // `garden_gate` leaf swings into local +X = (dz, -dx); `iron_gate` & `brick_arch_entry` swing into local -X = (-dz, dx)!
            let swing_dir = if w.wall_type == "garden_gate" {
                [dz, -dx]
            } else {
                [-dz, dx]
            };
            if swing_dir[0] * in_x + swing_dir[1] * in_z < 0.0 {
                std::mem::swap(&mut w.ax, &mut w.bx);
                std::mem::swap(&mut w.az, &mut w.bz);
            }
        }
    }

    crate::connections::fit_walls(carved, buildings, ledger, door_paths)
}
