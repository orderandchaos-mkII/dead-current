use crate::catalogue::{ground_spec, GroundSpec};
use crate::model::{Stroke, WallStroke};
use std::f32::consts::PI;

#[derive(Debug, Clone)]
pub struct RoadRibbon {
    pub uid: String,
    pub ground_type: String,
    pub gt: &'static GroundSpec,
    pub half_w: f32,
    pub sidewalk_w: f32,
    pub kerb_w: f32,
    pub sidewalk_h: f32,
    pub is_tarmac: bool,
    pub is_pavement_band: bool,
    pub y: f32,
    pub pts: Vec<[f32; 2]>,
    pub left_pts: Vec<[f32; 2]>,
    pub right_pts: Vec<[f32; 2]>,
    pub dists: Vec<f32>,
    pub total_len: f32,
    pub junction_clips: Vec<(f32, f32)>,
}

#[derive(Debug, Clone)]
pub struct KerbRun {
    pub inner: Vec<[f32; 2]>,
    pub kerb: Vec<[f32; 2]>,
    pub outer: Vec<[f32; 2]>,
    pub flags: Vec<bool>,
    pub height: f32,
    pub is_tarmac: bool,
}

#[derive(Debug, Clone)]
pub struct KerbFillet {
    pub arc: Vec<[f32; 2]>,
    pub outer_arc: Vec<[f32; 2]>,
    pub flags: Vec<bool>,
    pub h_start: f32,
    pub h_end: f32,
    pub kerb_w: f32,
    pub is_tarmac: bool,
}

#[derive(Debug, Clone)]
pub struct StopBar {
    pub cx: f32,
    pub cz: f32,
    pub dx: f32,
    pub dz: f32,
    pub half_w: f32,
    pub dashed: bool,
}

#[derive(Debug, Clone)]
pub struct Crossing {
    pub cx: f32,
    pub cz: f32,
    pub dx: f32,
    pub dz: f32,
    pub half_w: f32,
}

#[derive(Debug, Clone)]
pub struct Junction {
    pub x: f32,
    pub z: f32,
    pub radius: f32,
    pub arm_count: usize,
    pub has_tarmac: bool,
    pub rgb: [f32; 3],
    pub y: f32,
    pub apron_pts: Vec<[f32; 2]>,
    pub kerb_fillets: Vec<KerbFillet>,
    pub stop_bars: Vec<StopBar>,
    pub crossings: Vec<Crossing>,
}

#[derive(Debug, Clone)]
pub struct ClosedZone {
    pub uid: String,
    pub ground_type: String,
    pub gt: &'static GroundSpec,
    pub pts: Vec<[f32; 2]>,
    pub no_auto_wfc: bool,
}

#[derive(Debug, Clone)]
pub struct OpenNonRoad {
    pub uid: String,
    pub gt: &'static GroundSpec,
    pub half_w: f32,
    pub pts: Vec<[f32; 2]>,
}

#[derive(Debug, Clone)]
pub struct RoadEndCap {
    pub cx: f32,
    pub cz: f32,
    /// Unit vector pointing OUTWARD past the carriageway end (into the wrap-around promenade)
    pub dx: f32,
    pub dz: f32,
    pub half_w: f32,
    pub sidewalk_w: f32,
    pub kerb_w: f32,
    pub prom_depth: f32,
    pub height: f32,
    pub is_tarmac: bool,
    pub has_footpath_join: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum JoinAssetKind {
    /// Pedestrian alley / ginnel / shopping passage merging flush into a street's raised sidewalk
    /// (flared flagstone apron + tactile blister paving strip + flanking cast-iron anti-vehicle bollards!)
    AlleySidewalkMouth,
    /// Small service road / carpark access (`alley_lane`) meeting a main `road_tarmac` road
    /// (tapered dropped-kerb granite cheeks + concrete rumble crossover + double-dashed give-way markings + corner guards!)
    DrivewayCrossover,
    /// Two pavements / pedestrian alleys meeting or crossing (chamfered octagonal flagstone hub + inset drain grate!)
    PathIntersection,
}

#[derive(Debug, Clone)]
pub struct RoadJoinAsset {
    pub kind: JoinAssetKind,
    pub cx: f32,
    pub cz: f32,
    /// Unit vector pointing INTO the minor alley / driveway (away from the major road)
    pub dx: f32,
    pub dz: f32,
    /// M15: Parent street tangent at oblique AlleySidewalkMouth / DrivewayCrossover joins!
    pub street_tx: f32,
    pub street_tz: f32,
    pub miter_half_w: f32,
    pub half_w: f32,
    pub height: f32,
    /// M27: Exact flanking parent-road sidewalk terminal edges `(inner_kerb_pt, outer_back_pt)`
    /// captured from adjacent junction `kerb_fillets` so dropped-kerb crossovers weld 100% watertight!
    pub left_sw_edge: Option<([f32; 2], [f32; 2])>,
    pub right_sw_edge: Option<([f32; 2], [f32; 2])>,
}

#[derive(Debug, Clone, Default)]
pub struct RoadNetwork {
    pub roads: Vec<RoadRibbon>,
    pub kerb_runs: Vec<KerbRun>,
    pub end_caps: Vec<RoadEndCap>,
    pub junctions: Vec<Junction>,
    pub join_assets: Vec<RoadJoinAsset>,
    pub closed_zones: Vec<ClosedZone>,
    pub other_open: Vec<OpenNonRoad>,
}

pub fn pt_seg_dist(px: f32, pz: f32, ax: f32, az: f32, bx: f32, bz: f32) -> f32 {
    let vx = bx - ax;
    let vz = bz - az;
    let l2 = vx * vx + vz * vz;
    if l2 < 1e-6 {
        return (px - ax).hypot(pz - az);
    }
    let t = (((px - ax) * vx + (pz - az) * vz) / l2).clamp(0.0, 1.0);
    (px - (ax + vx * t)).hypot(pz - (az + vz * t))
}

pub fn point_in_poly(px: f32, pz: f32, pts: &[[f32; 2]]) -> bool {
    let n = pts.len();
    if n < 3 {
        return false;
    }
    let mut inside = false;
    let mut j = n - 1;
    for i in 0..n {
        let (xi, zi) = (pts[i][0], pts[i][1]);
        let (xj, zj) = (pts[j][0], pts[j][1]);
        let dz = zj - zi;
        if ((zi > pz) != (zj > pz)) && (px < (xj - xi) * (pz - zi) / dz + xi) {
            inside = !inside;
        }
        j = i;
    }
    inside
}

pub fn sample_stroke(s: &Stroke, step: f32) -> Vec<[f32; 2]> {
    let mut pts = Vec::new();
    if s.kind == "bezier" {
        if let Some(nodes) = &s.nodes {
            if nodes.len() >= 2 {
                let seg_count = if s.closed { nodes.len() } else { nodes.len() - 1 };
                for i in 0..seg_count {
                    let a = &nodes[i];
                    let b = &nodes[(i + 1) % nodes.len()];
                    let c1 = a.out_h.unwrap_or(crate::model::Pt2 { x: a.x, z: a.z });
                    let c2 = b.in_h.unwrap_or(crate::model::Pt2 { x: b.x, z: b.z });
                    let approx = (b.x - a.x).hypot(b.z - a.z)
                        + (c1.x - a.x).hypot(c1.z - a.z) * 0.5
                        + (c2.x - b.x).hypot(c2.z - b.z) * 0.5;
                    let n = ((approx / step).ceil() as usize).clamp(4, 48);
                    for k in 0..n {
                        let t = k as f32 / n as f32;
                        let mt = 1.0 - t;
                        let x = mt * mt * mt * a.x
                            + 3.0 * mt * mt * t * c1.x
                            + 3.0 * mt * t * t * c2.x
                            + t * t * t * b.x;
                        let z = mt * mt * mt * a.z
                            + 3.0 * mt * mt * t * c1.z
                            + 3.0 * mt * t * t * c2.z
                            + t * t * t * b.z;
                        pts.push([x, z]);
                    }
                }
                let last = if s.closed { &nodes[0] } else { nodes.last().unwrap() };
                pts.push([last.x, last.z]);
            }
        }
    } else if let Some(raw) = &s.points {
        for p in raw {
            pts.push([p.x, p.z]);
        }
        if s.closed && raw.len() >= 3 {
            pts.push([raw[0].x, raw[0].z]);
        }
    }
    pts
}

pub fn sample_wall(w: &WallStroke, step: f32) -> Vec<[f32; 2]> {
    let fake = Stroke {
        uid: w.uid.clone(),
        kind: w.kind.clone(),
        closed: false,
        ground_type: String::new(),
        width: None,
        points: w.points.clone(),
        nodes: w.nodes.clone(),
        no_auto_wfc: true,
    };
    sample_stroke(&fake, step)
}

fn resample_polyline(raw: &[[f32; 2]], step: f32) -> Vec<[f32; 2]> {
    if raw.len() < 2 {
        return raw.to_vec();
    }
    let mut out = vec![raw[0]];
    for i in 1..raw.len() {
        let a = raw[i - 1];
        let b = raw[i];
        let seg = (b[0] - a[0]).hypot(b[1] - a[1]);
        if seg < 0.05 {
            continue;
        }
        let n = ((seg / step).ceil() as usize).max(1);
        for k in 1..=n {
            let t = k as f32 / n as f32;
            out.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
        }
    }
    out
}

fn seg_intersect_2d(a: [f32; 2], b: [f32; 2], c: [f32; 2], d: [f32; 2]) -> Option<(f32, f32, [f32; 2])> {
    let rx = b[0] - a[0];
    let rz = b[1] - a[1];
    let sx = d[0] - c[0];
    let sz = d[1] - c[1];
    let den = rx * sz - rz * sx;
    if den.abs() < 1e-5 {
        return None;
    }
    let qpx = c[0] - a[0];
    let qpz = c[1] - a[1];
    let t = (qpx * sz - qpz * sx) / den;
    let u = (qpx * rz - qpz * rx) / den;
    if t >= -0.02 && t <= 1.02 && u >= -0.02 && u <= 1.02 {
        let tc = t.clamp(0.0, 1.0);
        let uc = u.clamp(0.0, 1.0);
        Some((tc, uc, [a[0] + tc * rx, a[1] + tc * rz]))
    } else {
        None
    }
}

pub fn point_at_dist(pts: &[[f32; 2]], dists: &[f32], target: f32) -> ([f32; 2], [f32; 2]) {
    let n = pts.len();
    if n < 2 {
        return (pts[0], [1.0, 0.0]);
    }
    let d = target.clamp(0.0, dists[n - 1]);
    let mut i = 0;
    while i + 1 < n - 1 && dists[i + 1] < d {
        i += 1;
    }
    let span = (dists[i + 1] - dists[i]).max(1e-5);
    let t = ((d - dists[i]) / span).clamp(0.0, 1.0);
    let px = pts[i][0] + (pts[i + 1][0] - pts[i][0]) * t;
    let pz = pts[i][1] + (pts[i + 1][1] - pts[i][1]) * t;
    let mut dx = pts[i + 1][0] - pts[i][0];
    let mut dz = pts[i + 1][1] - pts[i][1];
    let l = dx.hypot(dz).max(1e-5);
    dx /= l;
    dz /= l;
    ([px, pz], [dx, dz])
}

pub fn solve_road_network(strokes: &[Stroke]) -> RoadNetwork {
    let mut net = RoadNetwork::default();
    let mut road_idx_seq = 0usize;

    for s in strokes {
        let gt = ground_spec(&s.ground_type);
        let hw = s.width.unwrap_or(gt.width) * 0.5;
        if s.closed {
            let mut pts = sample_stroke(s, 1.8);
            if pts.len() > 2 {
                let first = pts[0];
                let last = *pts.last().unwrap();
                if (first[0] - last[0]).hypot(first[1] - last[1]) < 0.05 {
                    pts.pop();
                }
            }
            if pts.len() >= 3 {
                net.closed_zones.push(ClosedZone {
                    uid: s.uid.clone(),
                    ground_type: s.ground_type.clone(),
                    gt,
                    pts,
                    no_auto_wfc: s.no_auto_wfc,
                });
            }
            continue;
        }
        let is_road = gt.road || s.ground_type == "cobble" || s.ground_type == "pavement";
        if !is_road {
            let pts = sample_stroke(s, 1.8);
            if pts.len() >= 2 {
                net.other_open.push(OpenNonRoad {
                    uid: s.uid.clone(),
                    gt,
                    half_w: hw,
                    pts,
                });
            }
            continue;
        }

        let raw = sample_stroke(s, 1.6);
        let pts = resample_polyline(&raw, 1.6);
        if pts.len() < 2 {
            continue;
        }

        let is_tarmac = s.ground_type == "road_tarmac";
        let is_alley = s.ground_type == "alley_lane";
        let is_pavement_band = s.ground_type == "pavement" && hw < 2.2;
        let sidewalk_w = crate::streets::sidewalk(&s.ground_type, hw * 2.);
        let kerb_w = if is_tarmac {
            0.19
        } else if is_alley {
            0.15
        } else {
            0.20
        };
        let sidewalk_h = if is_tarmac {
            0.12
        } else if is_alley {
            0.08
        } else {
            0.06
        };

        let mut dists = vec![0.0f32; pts.len()];
        for i in 1..pts.len() {
            dists[i] = dists[i - 1] + (pts[i][0] - pts[i - 1][0]).hypot(pts[i][1] - pts[i - 1][1]);
        }
        let total_len = *dists.last().unwrap_or(&0.0);

        let mut left_pts = Vec::with_capacity(pts.len());
        let mut right_pts = Vec::with_capacity(pts.len());
        for i in 0..pts.len() {
            let prev = pts[i.saturating_sub(1)];
            let next = pts[(i + 1).min(pts.len() - 1)];
            let mut dx = next[0] - prev[0];
            let mut dz = next[1] - prev[1];
            let l = dx.hypot(dz).max(1e-5);
            dx /= l;
            dz /= l;
            // Left normal = (-dz, dx), Right normal = (dz, -dx)
            left_pts.push([pts[i][0] - dz * hw, pts[i][1] + dx * hw]);
            right_pts.push([pts[i][0] + dz * hw, pts[i][1] - dx * hw]);
        }

        // Micro-layered road heights: pedestrian paths/footbridges sit flush with raised sidewalks (0.141m vs 0.140m)
        // so mitered sidewalk-to-footbridge joins blend seamlessly without a stepped ledge!
        let base_y = if is_pavement_band {
            0.141
        } else if is_tarmac {
            0.0252
        } else if s.ground_type == "cobble" {
            0.0224
        } else {
            0.0210
        };
        let y = base_y + (road_idx_seq as f32) * 0.00018;
        road_idx_seq += 1;

        net.roads.push(RoadRibbon {
            uid: s.uid.clone(),
            ground_type: s.ground_type.clone(),
            gt,
            half_w: hw,
            sidewalk_w,
            kerb_w,
            sidewalk_h,
            is_tarmac,
            is_pavement_band,
            y,
            pts,
            left_pts,
            right_pts,
            dists,
            total_len,
            junction_clips: Vec::new(),
        });
    }

    // PASS 0: UNIVERSAL PROXIMITY MERGING FOR SMALL ROADS, ALLEYS & PAVEMENTS!
    // Automatically snaps & extends open endpoints of `alley_lane` small roads and `pavement` alleys/footpaths
    // cleanly into nearby outside roads & pavements (within ~12m–15m ahead) so they weld into real junctions & flush joins!
    let rebuild_ribbon = |r: &mut RoadRibbon| {
        let pts = resample_polyline(&r.pts, 1.6);
        if pts.len() < 2 {
            return;
        }
        let mut dists = vec![0.0f32; pts.len()];
        for i in 1..pts.len() {
            dists[i] = dists[i - 1] + (pts[i][0] - pts[i - 1][0]).hypot(pts[i][1] - pts[i - 1][1]);
        }
        let total_len = *dists.last().unwrap_or(&0.0);
        let mut left_pts = Vec::with_capacity(pts.len());
        let mut right_pts = Vec::with_capacity(pts.len());
        for i in 0..pts.len() {
            let prev = pts[i.saturating_sub(1)];
            let next = pts[(i + 1).min(pts.len() - 1)];
            let mut dx = next[0] - prev[0];
            let mut dz = next[1] - prev[1];
            let l = dx.hypot(dz).max(1e-5);
            dx /= l;
            dz /= l;
            left_pts.push([pts[i][0] - dz * r.half_w, pts[i][1] + dx * r.half_w]);
            right_pts.push([pts[i][0] + dz * r.half_w, pts[i][1] - dx * r.half_w]);
        }
        r.pts = pts;
        r.dists = dists;
        r.total_len = total_len;
        r.left_pts = left_pts;
        r.right_pts = right_pts;
    };

    let water_zones: Vec<&Vec<[f32; 2]>> = net
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| &cz.pts)
        .collect();

    // M4: Trim any road arm whose dead-end terminates blindly INSIDE a `water_canal` harbour/basin
    // (preserving genuine land-to-land bridges whose both ends are on dry land!).
    if !water_zones.is_empty() {
        let pt_in_water = |p: [f32; 2]| -> bool {
            water_zones.iter().any(|wp| point_in_poly(p[0], p[1], wp))
        };
        for r in &mut net.roads {
            if r.pts.len() < 3 {
                continue;
            }
            let mut trimmed = false;
            // Trim trailing drowning points
            while r.pts.len() >= 3 && pt_in_water(*r.pts.last().unwrap()) {
                r.pts.pop();
                trimmed = true;
            }
            // Trim leading drowning points
            while r.pts.len() >= 3 && pt_in_water(r.pts[0]) {
                r.pts.remove(0);
                trimmed = true;
            }
            if trimmed && r.pts.len() >= 2 {
                // Pull the shoreward stub back ~1.6m from the quay lip so asphalt meets the quay cleanly!
                if r.pts.len() >= 3 {
                    let last = *r.pts.last().unwrap();
                    let prev = r.pts[r.pts.len() - 2];
                    if water_zones.iter().any(|wp| {
                        (0..wp.len()).any(|k| pt_seg_dist(last[0], last[1], wp[k][0], wp[k][1], wp[(k + 1) % wp.len()][0], wp[(k + 1) % wp.len()][1]) < 1.6)
                    }) {
                        let dx = last[0] - prev[0];
                        let dz = last[1] - prev[1];
                        let l = dx.hypot(dz).max(1e-4);
                        if l > 0.6 {
                            let step = (l - 1.4).max(0.2);
                            *r.pts.last_mut().unwrap() = [prev[0] + dx / l * step, prev[1] + dz / l * step];
                        }
                    }
                }
                rebuild_ribbon(r);
            }
        }
    }
    let veh_lot_zones: Vec<&Vec<[f32; 2]>> = net
        .closed_zones
        .iter()
        .filter(|cz| matches!(cz.gt.lot_kind, Some("carpark") | Some("yard")) && cz.pts.len() >= 3)
        .map(|cz| &cz.pts)
        .collect();
    let seg_crosses_water = |a: [f32; 2], b: [f32; 2]| -> bool {
        if water_zones.is_empty() {
            return false;
        }
        for s in 1..5 {
            let t = s as f32 / 5.0;
            let qx = a[0] + (b[0] - a[0]) * t;
            let qz = a[1] + (b[1] - a[1]) * t;
            if water_zones.iter().any(|wp| point_in_poly(qx, qz, wp)) {
                return true;
            }
        }
        false
    };

    let snap_geom: Vec<(bool, f32, f32, Vec<[f32; 2]>)> = net
        .roads
        .iter()
        .map(|r| (r.is_pavement_band, r.half_w, r.sidewalk_w, r.pts.clone()))
        .collect();

    for ri in 0..net.roads.len() {
        let is_pav = net.roads[ri].is_pavement_band;
        let is_small_rd = net.roads[ri].ground_type == "alley_lane";
        if (!is_pav && !is_small_rd) || net.roads[ri].pts.len() < 2 {
            continue;
        }
        let mut modified = false;
        for is_start in [true, false] {
            let n = net.roads[ri].pts.len();
            let (p_tip, p_prev) = if is_start {
                (net.roads[ri].pts[0], net.roads[ri].pts[1])
            } else {
                (net.roads[ri].pts[n - 1], net.roads[ri].pts[n - 2])
            };
            let mut ox = p_tip[0] - p_prev[0];
            let mut oz = p_tip[1] - p_prev[1];
            let ol = ox.hypot(oz).max(1e-5);
            ox /= ol;
            oz /= ol;

            // Keep small-road tips inside carparks / forecourts intact (they are intentional lot entrances!)
            if is_small_rd && veh_lot_zones.iter().any(|lp| point_in_poly(p_tip[0], p_tip[1], lp)) {
                continue;
            }

            // Skip if already touching/overlapping another compatible ribbon
            let already_joined = snap_geom.iter().enumerate().any(|(oj, (opav, ohw, osw, opts))| {
                if oj == ri {
                    return false;
                }
                if is_small_rd && *opav {
                    return false;
                }
                let thr = if is_small_rd { *ohw + 0.9 } else { *ohw + *osw + 0.45 };
                (1..opts.len()).any(|k| {
                    pt_seg_dist(p_tip[0], p_tip[1], opts[k - 1][0], opts[k - 1][1], opts[k][0], opts[k][1]) < thr
                })
            });
            if already_joined {
                continue;
            }

            // Search for closest outside road (first priority) or outside pavement (for pavements!) roughly ahead
            let mut best_veh: Option<(f32, [f32; 2], f32, f32)> = None;
            let mut best_pav: Option<(f32, [f32; 2])> = None;
            let max_veh_d = if is_small_rd { 15.0f32 } else { 14.5f32 };
            let max_pav_d = 12.0f32;

            for (oj, (opav, ohw, osw, opts)) in snap_geom.iter().enumerate() {
                if oj == ri || opts.len() < 2 {
                    continue;
                }
                if is_small_rd && *opav {
                    continue;
                }
                for k in 1..opts.len() {
                    let a = opts[k - 1];
                    let b = opts[k];
                    let vx = b[0] - a[0];
                    let vz = b[1] - a[1];
                    let l2 = vx * vx + vz * vz;
                    let t = if l2 > 1e-6 {
                        (((p_tip[0] - a[0]) * vx + (p_tip[1] - a[1]) * vz) / l2).clamp(0.0, 1.0)
                    } else {
                        0.0
                    };
                    let q = [a[0] + vx * t, a[1] + vz * t];
                    let d = (q[0] - p_tip[0]).hypot(q[1] - p_tip[1]);
                    if d < 0.25 {
                        continue;
                    }
                    let dot = ((q[0] - p_tip[0]) * ox + (q[1] - p_tip[1]) * oz) / d;
                    if dot < 0.28 {
                        continue;
                    }
                    if seg_crosses_water(p_tip, q) {
                        continue;
                    }
                    if !*opav {
                        if d <= max_veh_d && best_veh.map(|bv| d < bv.0).unwrap_or(true) {
                            best_veh = Some((d, q, *ohw, *osw));
                        }
                    } else if is_pav && d <= max_pav_d && best_pav.map(|bp| d < bp.0).unwrap_or(true) {
                        best_pav = Some((d, q));
                    }
                }
            }

            if let Some((d, q, ohw, osw)) = best_veh {
                let target = if is_small_rd {
                    q // Small road extends straight to centerline -> full curved-kerb T-junction!
                } else {
                    // Pedestrian alley extends into the outer sidewalk so per-edge miter-snap bevels it watertight!
                    let ux = (q[0] - p_tip[0]) / d;
                    let uz = (q[1] - p_tip[1]) / d;
                    let pull = (ohw + osw * 0.45).min(d - 0.1);
                    [q[0] - ux * pull, q[1] - uz * pull]
                };
                if is_start {
                    net.roads[ri].pts.insert(0, target);
                } else {
                    net.roads[ri].pts.push(target);
                }
                modified = true;
            } else if let Some((_, q)) = best_pav {
                if is_start {
                    net.roads[ri].pts.insert(0, q);
                } else {
                    net.roads[ri].pts.push(q);
                }
                modified = true;
            }
        }
        if modified {
            rebuild_ribbon(&mut net.roads[ri]);
        }
    }

    // Detect road-road intersections & T-junctions
    #[derive(Clone)]
    struct Hit {
        x: f32,
        z: f32,
        ra: usize,
        da: f32,
        rb: usize,
        db: f32,
    }
    let mut hits: Vec<Hit> = Vec::new();
    let n_roads = net.roads.len();
    for i in 0..n_roads {
        if net.roads[i].is_pavement_band {
            continue;
        }
        for j in (i + 1)..n_roads {
            if net.roads[j].is_pavement_band {
                continue;
            }
            let ra = &net.roads[i];
            let rb = &net.roads[j];
            let mut found_here = false;
            for si in 1..ra.pts.len() {
                for sj in 1..rb.pts.len() {
                    if let Some((t, u, pt)) =
                        seg_intersect_2d(ra.pts[si - 1], ra.pts[si], rb.pts[sj - 1], rb.pts[sj])
                    {
                        let da = ra.dists[si - 1] + (ra.dists[si] - ra.dists[si - 1]) * t;
                        let db = rb.dists[sj - 1] + (rb.dists[sj] - rb.dists[sj - 1]) * u;
                        hits.push(Hit {
                            x: pt[0],
                            z: pt[1],
                            ra: i,
                            da,
                            rb: j,
                            db,
                        });
                        found_here = true;
                    }
                }
            }
            // Endpoint proximity snap (T-junction where one road terminates near another)
            if !found_here {
                for &(road_end, other, is_a_end) in &[(i, j, true), (j, i, false)] {
                    let r_end = &net.roads[road_end];
                    let r_oth = &net.roads[other];
                    for &end_idx in &[0usize, r_end.pts.len() - 1] {
                        let ep = r_end.pts[end_idx];
                        let ed = r_end.dists[end_idx];
                        let mut best_d = f32::INFINITY;
                        let mut best_proj = ep;
                        let mut best_od = 0.0f32;
                        for k in 1..r_oth.pts.len() {
                            let a = r_oth.pts[k - 1];
                            let b = r_oth.pts[k];
                            let vx = b[0] - a[0];
                            let vz = b[1] - a[1];
                            let l2 = vx * vx + vz * vz;
                            let t = if l2 > 1e-6 {
                                (((ep[0] - a[0]) * vx + (ep[1] - a[1]) * vz) / l2).clamp(0.0, 1.0)
                            } else {
                                0.0
                            };
                            let qx = a[0] + vx * t;
                            let qz = a[1] + vz * t;
                            let d = (ep[0] - qx).hypot(ep[1] - qz);
                            if d < best_d {
                                best_d = d;
                                best_proj = [qx, qz];
                                best_od = r_oth.dists[k - 1] + (r_oth.dists[k] - r_oth.dists[k - 1]) * t;
                            }
                        }
                        if best_d < r_oth.half_w + 3.2 {
                            let (ra_i, da_v, rb_i, db_v) = if is_a_end {
                                (road_end, ed, other, best_od)
                            } else {
                                (other, best_od, road_end, ed)
                            };
                            hits.push(Hit {
                                x: best_proj[0],
                                z: best_proj[1],
                                ra: ra_i,
                                da: da_v,
                                rb: rb_i,
                                db: db_v,
                            });
                        }
                    }
                }
            }
        }
    }

    // Cluster nearby hits into unified junctions (using true centroids + iterative merging of close complex intersections!)
    struct Cluster {
        sum_x: f32,
        sum_z: f32,
        count: usize,
        max_hw: f32,
        refs: Vec<(usize, f32)>,
    }
    impl Cluster {
        fn center(&self) -> [f32; 2] {
            let n = self.count.max(1) as f32;
            [self.sum_x / n, self.sum_z / n]
        }
    }
    let mut clusters: Vec<Cluster> = Vec::new();
    for h in hits {
        let h_hw = net.roads[h.ra].half_w.max(net.roads[h.rb].half_w);
        let mut best_ci: Option<usize> = None;
        let mut best_d = f32::INFINITY;
        for (ci, c) in clusters.iter().enumerate() {
            let cc = c.center();
            let d = (cc[0] - h.x).hypot(cc[1] - h.z);
            let thr = (c.max_hw + h_hw + 2.6).max(9.2);
            if d < thr && d < best_d {
                best_d = d;
                best_ci = Some(ci);
            }
        }
        if let Some(ci) = best_ci {
            let cl = &mut clusters[ci];
            cl.sum_x += h.x;
            cl.sum_z += h.z;
            cl.count += 1;
            cl.max_hw = cl.max_hw.max(h_hw);
            cl.refs.push((h.ra, h.da));
            cl.refs.push((h.rb, h.db));
        } else {
            clusters.push(Cluster {
                sum_x: h.x,
                sum_z: h.z,
                count: 1,
                max_hw: h_hw,
                refs: vec![(h.ra, h.da), (h.rb, h.db)],
            });
        }
    }

    // Iteratively merge closely-spaced clusters so staggered/split joins become ONE clean hub instead of colliding arms!
    let mut cl_merged = true;
    while cl_merged {
        cl_merged = false;
        'cl_outer: for i in 0..clusters.len() {
            for j in (i + 1)..clusters.len() {
                let ca = clusters[i].center();
                let cb = clusters[j].center();
                let thr = (clusters[i].max_hw + clusters[j].max_hw + 4.0).max(11.5);
                if (ca[0] - cb[0]).hypot(ca[1] - cb[1]) < thr {
                    let b = clusters.remove(j);
                    clusters[i].sum_x += b.sum_x;
                    clusters[i].sum_z += b.sum_z;
                    clusters[i].count += b.count;
                    clusters[i].max_hw = clusters[i].max_hw.max(b.max_hw);
                    clusters[i].refs.extend(b.refs);
                    cl_merged = true;
                    break 'cl_outer;
                }
            }
        }
    }

    // Pre-extract deduplicated (road_idx, d_hit) per cluster so every arm knows the exact distance to neighboring junctions!
    struct CleanCluster {
        cx: f32,
        cz: f32,
        per_road: Vec<(usize, f32)>,
        max_hw: f32,
        has_tarmac: bool,
        rgb: [f32; 3],
        radius: f32,
    }
    let mut clean_clusters: Vec<CleanCluster> = Vec::with_capacity(clusters.len());
    let mut road_cluster_ds: Vec<Vec<(usize, f32)>> = vec![Vec::new(); n_roads];

    for (ci, cl) in clusters.into_iter().enumerate() {
        let [cx, cz] = cl.center();
        let mut per_road: Vec<(usize, f32)> = Vec::new();
        for (ri, d) in cl.refs {
            if let Some(existing) = per_road.iter_mut().find(|&&mut (r2, d2)| r2 == ri && (d2 - d).abs() < 12.0) {
                existing.1 = (existing.1 + d) * 0.5;
            } else {
                per_road.push((ri, d));
            }
        }
        let mut max_hw = 0.0f32;
        let mut has_tarmac = false;
        let mut rgb = [0.19, 0.21, 0.25];
        for &(ri, d_hit) in &per_road {
            let r = &net.roads[ri];
            if r.is_tarmac {
                has_tarmac = true;
            }
            // Always take the dominant (widest) arterial road color — never let a narrow side alley overwrite a main tarmac road!
            if r.half_w > max_hw {
                max_hw = r.half_w;
                rgb = r.gt.rgb;
            }
            road_cluster_ds[ri].push((ci, d_hit));
        }
        // Radius adapts gently to cluster spread while remaining bounded
        let mut spread = 0.0f32;
        for &(ri, d_hit) in &per_road {
            let (pt, _) = point_at_dist(&net.roads[ri].pts, &net.roads[ri].dists, d_hit);
            spread = spread.max((pt[0] - cx).hypot(pt[1] - cz));
        }
        let radius = (max_hw + crate::streets::SIDEWALK + spread * 0.45).min(max_hw + 6.5);
        clean_clusters.push(CleanCluster {
            cx,
            cz,
            per_road,
            max_hw,
            has_tarmac,
            rgb,
            radius,
        });
    }

    // 2D ray intersection helper: returns (u, v) where p0 + d0*u == p1 + d1*v
    let intersect_lines = |p0: [f32; 2], d0: [f32; 2], p1: [f32; 2], d1: [f32; 2]| -> Option<(f32, f32)> {
        let den = d0[0] * d1[1] - d0[1] * d1[0];
        if den.abs() < 0.14 {
            return None;
        }
        let dx = p1[0] - p0[0];
        let dz = p1[1] - p0[1];
        let u = (dx * d1[1] - dz * d1[0]) / den;
        let v = (dx * d0[1] - dz * d0[0]) / den;
        Some((u, v))
    };

    // Build Junction arms, aprons, bowtie-free corner kerb fillets, and clean stop-bars / crossings
    let mut road_clips: Vec<Vec<(f32, f32)>> = vec![Vec::new(); n_roads];
    let mut placed_crossings: Vec<[f32; 2]> = Vec::new();

    #[derive(Clone)]
    struct Arm {
        road_idx: usize,
        d_hit: f32,
        sign: f32,
        free_len: f32,
        dir: [f32; 2], // outgoing unit dir from junction
        angle: f32,
        half_w: f32,
        sidewalk_w: f32,
        kerb_w: f32,
        sidewalk_h: f32,
        is_tarmac: bool,
        pull: f32,
        anchor: [f32; 2],
    }

    for (jc_i, cl) in clean_clusters.iter().enumerate() {
        let mut raw_arms: Vec<Arm> = Vec::new();
        for &(ri, d_hit) in &cl.per_road {
            let r = &net.roads[ri];
            for &sign in &[-1.0f32, 1.0f32] {
                let to_end = if sign < 0.0 { d_hit } else { r.total_len - d_hit };
                if to_end < 3.2 {
                    continue;
                }
                // Distance along this arm to the next junction on the same road (or road end)
                let mut free_len = to_end;
                for &(other_ci, other_d) in &road_cluster_ds[ri] {
                    if other_ci == jc_i {
                        continue;
                    }
                    let delta = (other_d - d_hit) * sign;
                    if delta > 0.5 && delta < free_len {
                        free_len = delta;
                    }
                }
                if free_len < 3.5 {
                    continue;
                }

                let init_pull = (cl.radius + 0.9).min(free_len * 0.44).max(cl.radius * 0.55).min(to_end);
                let d_arm = (d_hit + sign * init_pull).clamp(0.0, r.total_len);
                let (pt, tang) = point_at_dist(&r.pts, &r.dists, d_arm);
                let out_dir = [tang[0] * sign, tang[1] * sign];
                // Ensure arm actually leads outward away from cluster center
                let rx = pt[0] - cl.cx;
                let rz = pt[1] - cl.cz;
                if rx.hypot(rz) > 1.5 && (rx * out_dir[0] + rz * out_dir[1]) < -0.5 {
                    continue;
                }
                let ang = out_dir[1].atan2(out_dir[0]);
                raw_arms.push(Arm {
                    road_idx: ri,
                    d_hit,
                    sign,
                    free_len,
                    dir: out_dir,
                    angle: ang,
                    half_w: r.half_w,
                    sidewalk_w: r.sidewalk_w,
                    kerb_w: r.kerb_w,
                    sidewalk_h: r.sidewalk_h,
                    is_tarmac: r.is_tarmac,
                    pull: init_pull,
                    anchor: pt,
                });
            }
        }

        if raw_arms.len() < 2 {
            continue;
        }
        raw_arms.sort_by(|a, b| a.angle.partial_cmp(&b.angle).unwrap_or(std::cmp::Ordering::Equal));

        // Deduplicate nearly-collinear outgoing arms (< 26 deg apart) keeping the wider/primary arm
        let mut arms: Vec<Arm> = Vec::with_capacity(raw_arms.len());
        for cand in raw_arms {
            if let Some(last) = arms.last_mut() {
                let mut diff = (cand.angle - last.angle).rem_euclid(2.0 * PI);
                if diff > PI {
                    diff = 2.0 * PI - diff;
                }
                if diff < 0.45 {
                    // Clip both roads cleanly at the junction even though only the wider arm shapes the apron
                    let r_c = &net.roads[cand.road_idx];
                    let clip_c = cand.pull.min(r_c.total_len * 0.48);
                    road_clips[cand.road_idx].push((cand.d_hit - clip_c, cand.d_hit + clip_c));
                    if (cand.is_tarmac && !last.is_tarmac) || cand.half_w > last.half_w + 0.25 {
                        *last = cand;
                    }
                    continue;
                }
            }
            arms.push(cand);
        }
        // Check wrap-around pair (last vs first)
        if arms.len() >= 3 {
            let diff = (arms[0].angle - arms.last().unwrap().angle).rem_euclid(2.0 * PI);
            if diff < 0.45 {
                let last = arms.pop().unwrap();
                road_clips[last.road_idx].push((last.d_hit - last.pull, last.d_hit + last.pull));
                if (last.is_tarmac && !arms[0].is_tarmac) || last.half_w > arms[0].half_w + 0.25 {
                    arms[0] = last;
                }
            }
        }
        if arms.len() < 2 {
            continue;
        }

        // Pass 1: Compute exact ray-intersection pullback per corner so acute arms NEVER cross/bowtie!
        let n_arms = arms.len();
        for i in 0..n_arms {
            let j = (i + 1) % n_arms;
            let gap = (arms[j].angle - arms[i].angle).rem_euclid(2.0 * PI);
            if gap < PI - 0.16 && gap > 0.35 {
                let a = &arms[i];
                let b = &arms[j];
                let a_ccw = [-a.dir[1], a.dir[0]];
                let b_cw = [b.dir[1], -b.dir[0]];
                let oa = [cl.cx + a_ccw[0] * a.half_w, cl.cz + a_ccw[1] * a.half_w];
                let ob = [cl.cx + b_cw[0] * b.half_w, cl.cz + b_cw[1] * b.half_w];
                if let Some((s_int, t_int)) = intersect_lines(oa, a.dir, ob, b.dir) {
                    // The narrower arm determines the turn into a service lane.
                    let turn = (a.half_w.min(b.half_w)*0.74).clamp(1.2,2.6);
                    let fillet_pad = (turn / (gap * 0.5).tan().clamp(0.42, 2.2)).clamp(1.1, 4.8);
                    let s_need = (s_int.max(0.0) + fillet_pad).min(cl.radius + 7.5);
                    let t_need = (t_int.max(0.0) + fillet_pad).min(cl.radius + 7.5);
                    let max_a = (a.free_len * 0.46).max(cl.radius * 0.65);
                    let max_b = (b.free_len * 0.46).max(cl.radius * 0.65);
                    arms[i].pull = arms[i].pull.max(s_need).min(max_a);
                    arms[j].pull = arms[j].pull.max(t_need).min(max_b);
                }
            }
        }

        // Update anchors & exact straight-sidewalk clip intervals using final per-arm pull distances!
        for a in &mut arms {
            let r = &net.roads[a.road_idx];
            let d_arm = (a.d_hit + a.sign * a.pull).clamp(0.0, r.total_len);
            let (pt, tang) = point_at_dist(&r.pts, &r.dists, d_arm);
            a.anchor = pt;
            a.dir = [tang[0] * a.sign, tang[1] * a.sign];
            a.angle = a.dir[1].atan2(a.dir[0]);
            if a.sign < 0.0 {
                road_clips[a.road_idx].push((a.d_hit - a.pull, a.d_hit + 0.5));
            } else {
                road_clips[a.road_idx].push((a.d_hit - 0.5, a.d_hit + a.pull));
            }
        }
        // Also ensure road segments inside the central cluster core are clipped even for terminated ends
        for &(ri, d_hit) in &cl.per_road {
            road_clips[ri].push((d_hit - cl.radius * 0.65, d_hit + cl.radius * 0.65));
        }

        let mut apron_pts: Vec<[f32; 2]> = Vec::new();
        let mut kerb_fillets: Vec<KerbFillet> = Vec::new();
        let mut stop_bars: Vec<StopBar> = Vec::new();
        let mut crossings: Vec<Crossing> = Vec::new();

        // Pass 2: Build exact G1 tangent Bezier corner fillets (strictly non-self-intersecting!)
        for i in 0..n_arms {
            let a = &arms[i];
            let b = &arms[(i + 1) % n_arms];
            let gap = (b.angle - a.angle).rem_euclid(2.0 * PI);
            // Right/CCW edge of arm A & Left/CW edge of arm B bound the corner between A and B
            let a_ccw = [-a.dir[1], a.dir[0]];
            let b_cw = [b.dir[1], -b.dir[0]];
            let p_a = [a.anchor[0] + a_ccw[0] * a.half_w, a.anchor[1] + a_ccw[1] * a.half_w];
            let p_ao = [
                a.anchor[0] + a_ccw[0] * (a.half_w + a.sidewalk_w),
                a.anchor[1] + a_ccw[1] * (a.half_w + a.sidewalk_w),
            ];
            let p_b = [b.anchor[0] + b_cw[0] * b.half_w, b.anchor[1] + b_cw[1] * b.half_w];
            let p_bo = [
                b.anchor[0] + b_cw[0] * (b.half_w + b.sidewalk_w),
                b.anchor[1] + b_cw[1] * (b.half_w + b.sidewalk_w),
            ];

            // M25: Exact G1-Tangent Concentric Circular-Arc Cubic Bezier for BOTH inside corners
            // (`gap < PI - 0.10`) AND outside reflex road bends (`gap > PI + 0.10`)!
            // Eliminates ALL flattened outer corners (`J01`, `J03`, `J05`, `J19`, `J24` & curved T-junction backs)!
            let neg_a = [-a.dir[0], -a.dir[1]];
            let neg_b = [-b.dir[0], -b.dir[1]];
            let chord = (p_b[0] - p_a[0]).hypot(p_b[1] - p_a[1]);
            let is_curved_corner = (gap - PI).abs() > 0.10 && gap > 0.20 && gap < 2.0 * PI - 0.20;
            let theta = (gap - PI).abs().clamp(0.05, PI - 0.05);
            // Exact circular-arc cubic Bezier handle ratio: k = (4/3) * tan(theta/4) / tan(theta/2)
            // Equals 0.5523 at 90° and 0.6667 as theta -> 0°, keeping carriageway & sidewalk width constant around the bend!
            let kappa = ((4.0 / 3.0) * (theta * 0.25).tan() / (theta * 0.5).tan().max(1e-4)).clamp(0.48, 0.68);

            let (c1, c2) = if is_curved_corner {
                if let Some((u, v)) = intersect_lines(p_a, neg_a, p_b, neg_b) {
                    if u > 0.08 && v > 0.08 && u < chord * 1.95 && v < chord * 1.95 {
                        (
                            [p_a[0] + neg_a[0] * (u * kappa), p_a[1] + neg_a[1] * (u * kappa)],
                            [p_b[0] + neg_b[0] * (v * kappa), p_b[1] + neg_b[1] * (v * kappa)],
                        )
                    } else {
                        (
                            [p_a[0] + (p_b[0] - p_a[0]) / 3.0, p_a[1] + (p_b[1] - p_a[1]) / 3.0],
                            [p_a[0] + (p_b[0] - p_a[0]) * (2.0 / 3.0), p_a[1] + (p_b[1] - p_a[1]) * (2.0 / 3.0)],
                        )
                    }
                } else {
                    (
                        [p_a[0] + (p_b[0] - p_a[0]) / 3.0, p_a[1] + (p_b[1] - p_a[1]) / 3.0],
                        [p_a[0] + (p_b[0] - p_a[0]) * (2.0 / 3.0), p_a[1] + (p_b[1] - p_a[1]) * (2.0 / 3.0)],
                    )
                }
            } else {
                (
                    [p_a[0] + (p_b[0] - p_a[0]) / 3.0, p_a[1] + (p_b[1] - p_a[1]) / 3.0],
                    [p_a[0] + (p_b[0] - p_a[0]) * (2.0 / 3.0), p_a[1] + (p_b[1] - p_a[1]) * (2.0 / 3.0)],
                )
            };

            // Concentric outer sidewalk cubic Bezier (ONLY when tangent rays intersect cleanly forward -> zero bowties!)
            let chord_o = (p_bo[0] - p_ao[0]).hypot(p_bo[1] - p_ao[1]);
            let outer_ctrl_opt = if is_curved_corner {
                intersect_lines(p_ao, neg_a, p_bo, neg_b).and_then(|(uo, vo)| {
                    if uo > 0.05 && vo > 0.05 && uo < chord_o * 1.95 && vo < chord_o * 1.95 {
                        Some((
                            [p_ao[0] + neg_a[0] * (uo * kappa), p_ao[1] + neg_a[1] * (uo * kappa)],
                            [p_bo[0] + neg_b[0] * (vo * kappa), p_bo[1] + neg_b[1] * (vo * kappa)],
                        ))
                    } else {
                        None
                    }
                })
            } else {
                Some((
                    [p_ao[0] + (p_bo[0] - p_ao[0]) / 3.0, p_ao[1] + (p_bo[1] - p_ao[1]) / 3.0],
                    [p_ao[0] + (p_bo[0] - p_ao[0]) * (2.0 / 3.0), p_ao[1] + (p_bo[1] - p_ao[1]) * (2.0 / 3.0)],
                ))
            };

            let segs = if is_curved_corner && (chord > 9.0 || theta > 0.65) { 11usize } else { 7usize };
            let mut arc = Vec::with_capacity(segs + 1);
            let mut outer_arc = Vec::with_capacity(segs + 1);
            for k in 0..=segs {
                let t = k as f32 / segs as f32;
                let mt = 1.0 - t;
                let b0 = mt * mt * mt;
                let b1 = 3.0 * mt * mt * t;
                let b2 = 3.0 * mt * t * t;
                let b3 = t * t * t;
                let px = b0 * p_a[0] + b1 * c1[0] + b2 * c2[0] + b3 * p_b[0];
                let pz = b0 * p_a[1] + b1 * c1[1] + b2 * c2[1] + b3 * p_b[1];
                arc.push([px, pz]);
                apron_pts.push([px, pz]);
            }

            if let Some((co1, co2)) = outer_ctrl_opt {
                for k in 0..=segs {
                    let t = k as f32 / segs as f32;
                    let mt = 1.0 - t;
                    let b0 = mt * mt * mt;
                    let b1 = 3.0 * mt * mt * t;
                    let b2 = 3.0 * mt * t * t;
                    let b3 = t * t * t;
                    outer_arc.push([
                        b0 * p_ao[0] + b1 * co1[0] + b2 * co2[0] + b3 * p_bo[0],
                        b0 * p_ao[1] + b1 * co1[1] + b2 * co2[1] + b3 * p_bo[1],
                    ]);
                }
            } else {
                // M15: Watertight outward-normal sidewalk fillet offset stitched cleanly to `p_ao` & `p_bo`
                // (never folds inside `arc`, eliminating missing curved sidewalk corners & triangular grass gaps!)
                for k in 0..=segs {
                    if k == 0 {
                        outer_arc.push(p_ao);
                    } else if k == segs {
                        outer_arc.push(p_bo);
                    } else {
                        let t = k as f32 / segs as f32;
                        let prev = arc[k - 1];
                        let next = arc[k + 1];
                        let tx = next[0] - prev[0];
                        let tz = next[1] - prev[1];
                        let tl = tx.hypot(tz).max(1e-4);
                        // Outward normal of arc `(i0 -> i1)` away from junction interior is `(tz, -tx)`
                        let mut nx = tz / tl;
                        let mut nz = -tx / tl;
                        if (arc[k][0] - cl.cx) * nx + (arc[k][1] - cl.cz) * nz < 0.0 {
                            nx = -nx;
                            nz = -nz;
                        }
                        let sw_t = (a.sidewalk_w * (1.0 - t) + b.sidewalk_w * t).max(0.85);
                        outer_arc.push([arc[k][0] + nx * sw_t, arc[k][1] + nz * sw_t]);
                    }
                }
            }

            // M15/M25: Guarantee `outer_arc` is strictly monotonic & outward-facing along `arc`!
            // If a cubic outer Bezier ever folds or gets squeezed on an acute/unequal corner,
            // rebuild `outer_arc` cleanly by direct outward-normal offset so zero sidewalk notches can EVER appear!
            let outer_is_clean = (0..segs).all(|k| {
                let i0 = arc[k];
                let i1 = arc[k + 1];
                let o0 = outer_arc[k];
                let o1 = outer_arc[k + 1];
                let ex = i1[0] - i0[0];
                let ez = i1[1] - i0[1];
                let elen = ex.hypot(ez);
                if elen < 0.04 {
                    return true;
                }
                let out_nx = ez / elen;
                let out_nz = -ex / elen;
                let d0 = (o0[0] - i0[0]) * out_nx + (o0[1] - i0[1]) * out_nz;
                let d1 = (o1[0] - i1[0]) * out_nx + (o1[1] - i1[1]) * out_nz;
                let ox = o1[0] - o0[0];
                let oz = o1[1] - o0[1];
                d0 >= 0.22 && d1 >= 0.22 && (ex * ox + ez * oz) >= -0.05 * elen * ox.hypot(oz)
            });
            if !outer_is_clean {
                outer_arc.clear();
                for k in 0..=segs {
                    if k == 0 {
                        outer_arc.push(p_ao);
                    } else if k == segs {
                        outer_arc.push(p_bo);
                    } else {
                        let t = k as f32 / segs as f32;
                        let prev = arc[k - 1];
                        let next = arc[k + 1];
                        let tx = next[0] - prev[0];
                        let tz = next[1] - prev[1];
                        let tl = tx.hypot(tz).max(1e-4);
                        let nx = tz / tl;
                        let nz = -tx / tl;
                        let sw_t = (a.sidewalk_w * (1.0 - t) + b.sidewalk_w * t).max(0.85);
                        outer_arc.push([arc[k][0] + nx * sw_t, arc[k][1] + nz * sw_t]);
                    }
                }
            } else {
                for k in 1..segs {
                    let prev = arc[k - 1];
                    let next = arc[k + 1];
                    let tx = next[0] - prev[0];
                    let tz = next[1] - prev[1];
                    let tl = tx.hypot(tz).max(1e-4);
                    let nx = tz / tl;
                    let nz = -tx / tl;
                    let cur_d = (outer_arc[k][0] - arc[k][0]) * nx + (outer_arc[k][1] - arc[k][1]) * nz;
                    if cur_d < 0.45 {
                        let t = k as f32 / segs as f32;
                        let sw_t = (a.sidewalk_w * (1.0 - t) + b.sidewalk_w * t).max(0.85);
                        outer_arc[k] = [arc[k][0] + nx * sw_t, arc[k][1] + nz * sw_t];
                    }
                }
            }

            if (a.sidewalk_w > 0.1 || b.sidewalk_w > 0.1) && chord > 0.4 {
                // Validate each quad segment: must have consistent outward orientation (zero bowties!) & stay outside OTHER roads
                let mut f_flags = vec![true; segs];
                for k in 0..segs {
                    let i0 = arc[k];
                    let i1 = arc[k + 1];
                    let o0 = outer_arc[k];
                    let o1 = outer_arc[k + 1];
                    let ex = i1[0] - i0[0];
                    let ez = i1[1] - i0[1];
                    let elen = ex.hypot(ez);
                    if elen < 0.05 {
                        f_flags[k] = false;
                        continue;
                    }
                    let out_nx = ez / elen;
                    let out_nz = -ex / elen;
                    let d0 = (o0[0] - i0[0]) * out_nx + (o0[1] - i0[1]) * out_nz;
                    let d1 = (o1[0] - i1[0]) * out_nx + (o1[1] - i1[1]) * out_nz;
                    let ox = o1[0] - o0[0];
                    let oz = o1[1] - o0[1];
                    if d0 < 0.10 || d1 < 0.10 || (ex * ox + ez * oz) < -0.15 * elen * ox.hypot(oz) {
                        f_flags[k] = false;
                        continue;
                    }
                    // Reject ONLY if outer/inner midpoint enters an UNRELATED road (never let arms of THIS junction punch holes in its own sidewalks!)
                    let mx_i = (i0[0] + i1[0]) * 0.5;
                    let mz_i = (i0[1] + i1[1]) * 0.5;
                    let mx_o = (o0[0] + o1[0]) * 0.5;
                    let mz_o = (o0[1] + o1[1]) * 0.5;
                    for (oj, other) in net.roads.iter().enumerate() {
                        if oj == a.road_idx
                            || oj == b.road_idx
                            || other.is_pavement_band
                            || arms.iter().any(|ar| ar.road_idx == oj)
                        {
                            continue;
                        }
                        for s in 1..other.pts.len() {
                            // M24: Skip segments of `other` already clipped inside a junction core!
                            // Otherwise the stem of a T-junction punches a gap right out of the straight opposite sidewalk!
                            let mid_d = 0.5 * (other.dists[s - 1] + other.dists[s]);
                            if road_clips[oj].iter().any(|&(c0, c1)| mid_d >= c0 - 0.35 && mid_d <= c1 + 0.35) {
                                continue;
                            }
                            let p0 = other.pts[s - 1];
                            let p1 = other.pts[s];
                            if pt_seg_dist(mx_o, mz_o, p0[0], p0[1], p1[0], p1[1]) < other.half_w - 0.1
                                || pt_seg_dist(mx_i, mz_i, p0[0], p0[1], p1[0], p1[1]) < other.half_w - 0.2
                            {
                                f_flags[k] = false;
                                break;
                            }
                        }
                        if !f_flags[k] {
                            break;
                        }
                    }
                }
                if f_flags.iter().any(|&v| v) {
                    kerb_fillets.push(KerbFillet {
                        arc,
                        outer_arc,
                        flags: f_flags,
                        h_start: a.sidewalk_h,
                        h_end: b.sidewalk_h,
                        kerb_w: a.kerb_w.max(b.kerb_w),
                        is_tarmac: a.is_tarmac || b.is_tarmac,
                    });
                }
            }
        }

        // Pass 3: Strict Stop-Bar & Pedestrian Crossing placement!
        // NO pedestrian crossings on complicated multi-way hubs (>4 arms), acute Y-splits, or short connecting stubs!
        let is_simple_junction = (n_arms == 3 || n_arms == 4) && cl.radius <= 9.6;
        let mut jc_crossing_count = 0usize;
        let max_jc_crossings = if n_arms == 4 { 2 } else { 1 };

        if is_simple_junction {
            // Helper verifying a transverse road marking box stays clear of all OTHER roads
            let marking_clear = |cx: f32, cz: f32, dx: f32, dz: f32, hw: f32, hl: f32, own_ri: usize| -> bool {
                let nx = -dz;
                let nz = dx;
                for &(sx, sl) in &[(-1.0f32, -1.0f32), (1.0, -1.0), (1.0, 1.0), (-1.0, 1.0), (0.0, 0.0)] {
                    let px = cx + nx * (sx * hw) + dx * (sl * hl);
                    let pz = cz + nz * (sx * hw) + dz * (sl * hl);
                    for (oj, other) in net.roads.iter().enumerate() {
                        if oj == own_ri || other.is_pavement_band {
                            continue;
                        }
                        for s in 1..other.pts.len() {
                            if pt_seg_dist(px, pz, other.pts[s - 1][0], other.pts[s - 1][1], other.pts[s][0], other.pts[s][1])
                                < other.half_w + 0.6
                            {
                                return false;
                            }
                        }
                    }
                    // Must stay well clear of all other junctions too
                    for (oci, ocl) in clean_clusters.iter().enumerate() {
                        if oci != jc_i && (px - ocl.cx).hypot(pz - ocl.cz) < ocl.radius + 3.2 {
                            return false;
                        }
                    }
                }
                true
            };

            for i in 0..n_arms {
                let a = &arms[i];
                if !a.is_tarmac || a.half_w < 2.6 || a.half_w > 6.4 {
                    continue;
                }
                let prev = &arms[(i + n_arms - 1) % n_arms];
                let next = &arms[(i + 1) % n_arms];
                let gap_prev = (a.angle - prev.angle).rem_euclid(2.0 * PI);
                let gap_next = (next.angle - a.angle).rem_euclid(2.0 * PI);
                let remaining = a.free_len - a.pull;

                // Clean near-orthogonal arms only (skip acute Y-splits, slip forks & short connecting stubs!)
                if gap_prev >= 0.92 && gap_next >= 0.92 && remaining >= 11.0 {
                    let sb_x = a.anchor[0] + a.dir[0] * 0.45;
                    let sb_z = a.anchor[1] + a.dir[1] * 0.45;
                    if marking_clear(sb_x, sb_z, a.dir[0], a.dir[1], a.half_w - 0.35, 0.35, a.road_idx) {
                        stop_bars.push(StopBar {
                            cx: sb_x,
                            cz: sb_z,
                            dx: a.dir[0],
                            dz: a.dir[1],
                            half_w: a.half_w - 0.35,
                            dashed: n_arms == 3 && a.half_w < cl.max_hw - 0.1,
                        });
                    }
                }

                // Pedestrian Zebra Crossing: ONLY on clean ~90° arms with >= 18m straight unobstructed run, well-spaced globally!
                let orthogonal_enough = gap_prev >= 1.10 && gap_next >= 1.10 && gap_prev <= 2.35 && gap_next <= 2.35;
                let want_arm = (n_arms == 4 && i % 2 == 0) || (n_arms == 3 && jc_crossing_count == 0);
                if want_arm && jc_crossing_count < max_jc_crossings && orthogonal_enough && remaining >= 18.0 {
                    let zc_x = a.anchor[0] + a.dir[0] * 2.4;
                    let zc_z = a.anchor[1] + a.dir[1] * 2.4;
                    let well_spaced = placed_crossings
                        .iter()
                        .all(|p| (p[0] - zc_x).hypot(p[1] - zc_z) >= 26.0);
                    if well_spaced
                        && marking_clear(zc_x, zc_z, a.dir[0], a.dir[1], a.half_w - 0.40, 1.45, a.road_idx)
                    {
                        crossings.push(Crossing {
                            cx: zc_x,
                            cz: zc_z,
                            dx: a.dir[0],
                            dz: a.dir[1],
                            half_w: a.half_w - 0.45,
                        });
                        placed_crossings.push([zc_x, zc_z]);
                        jc_crossing_count += 1;
                    }
                }
            }
        }

        net.junctions.push(Junction {
            x: cl.cx,
            z: cl.cz,
            radius: cl.radius,
            arm_count: n_arms,
            has_tarmac: cl.has_tarmac,
            rgb: cl.rgb,
            y: if cl.has_tarmac { 0.048 } else { 0.042 } + (jc_i as f32) * 0.00012,
            apron_pts,
            kerb_fillets,
            stop_bars,
            crossings,
        });
    }

    // Store junction clips on each RoadRibbon so dashed road centerlines & unclipped stubs never poke inside junction aprons!
    for (ri, clips) in road_clips.iter().enumerate() {
        net.roads[ri].junction_clips = clips.clone();
    }

    // Build crisp dead-end RoadEndCaps (returned transverse granite kerb + wrap-around pedestrian promenade + bollards when meeting a footbridge/path!)
    for (ri, r) in net.roads.iter().enumerate() {
        if r.is_pavement_band || r.pts.len() < 2 || r.total_len < 2.0 {
            continue;
        }
        let n = r.pts.len();
        let ends = [
            (0.0f32, r.pts[0], r.pts[1]),
            (r.total_len, r.pts[n - 1], r.pts[n - 2]),
        ];
        for (d_end, p_tip, p_prev) in ends {
            // Skip endpoints that belong to a multi-arm junction
            let in_clip = road_clips[ri]
                .iter()
                .any(|&(c0, c1)| d_end >= c0 - 1.2 && d_end <= c1 + 1.2);
            if in_clip {
                continue;
            }
            let near_jc = net
                .junctions
                .iter()
                .any(|jc| (p_tip[0] - jc.x).hypot(p_tip[1] - jc.z) < jc.radius + 2.5);
            if near_jc {
                continue;
            }
            // Skip endpoints that abut another vehicular road directly
            let hits_other_veh = net.roads.iter().enumerate().any(|(oj, other)| {
                if oj == ri || other.is_pavement_band {
                    return false;
                }
                (1..other.pts.len()).any(|k| {
                    pt_seg_dist(p_tip[0], p_tip[1], other.pts[k - 1][0], other.pts[k - 1][1], other.pts[k][0], other.pts[k][1])
                        < other.half_w + 1.8
                })
            });
            if hits_other_veh {
                continue;
            }
            // Skip endpoints that enter directly into a Car Park, Loading Forecourt, Concrete Yard, or Dock Apron!
            // (Small access roads must flow seamlessly into parking aisles & forecourts with zero raised dead-end kerb!)
            let mut dx = p_tip[0] - p_prev[0];
            let mut dz = p_tip[1] - p_prev[1];
            let dl = dx.hypot(dz).max(1e-5);
            dx /= dl;
            dz /= dl;
            let enters_veh_lot = net.closed_zones.iter().any(|cz| {
                matches!(cz.gt.lot_kind, Some("carpark") | Some("yard"))
                    && cz.pts.len() >= 3
                    && (point_in_poly(p_tip[0], p_tip[1], &cz.pts)
                        || point_in_poly(p_tip[0] + dx * 2.2, p_tip[1] + dz * 2.2, &cz.pts)
                        || point_in_poly(p_tip[0] - dx * 1.2, p_tip[1] - dz * 1.2, &cz.pts))
            });
            if enters_veh_lot {
                continue;
            }
            let sw = if r.sidewalk_w > 0.05 { r.sidewalk_w } else { 1.8 };
            let kw = if r.kerb_w > 0.05 { r.kerb_w } else { 0.30 };
            let sh = if r.sidewalk_h > 0.05 { r.sidewalk_h } else { 0.14 };
            // Check if a pedestrian footpath / footbridge connects into this road end!
            let has_footpath_join = net.roads.iter().any(|p| {
                if !p.is_pavement_band || p.pts.len() < 2 {
                    return false;
                }
                let p0 = p.pts[0];
                let p1 = p.pts[p.pts.len() - 1];
                (p0[0] - p_tip[0]).hypot(p0[1] - p_tip[1]) < r.half_w + sw + 5.5
                    || (p1[0] - p_tip[0]).hypot(p1[1] - p_tip[1]) < r.half_w + sw + 5.5
            });
            let prom_depth = if has_footpath_join { 1.45 } else { sw.max(1.85) };
            net.end_caps.push(RoadEndCap {
                cx: p_tip[0],
                cz: p_tip[1],
                dx,
                dz,
                half_w: r.half_w,
                sidewalk_w: sw,
                kerb_w: kw,
                prom_depth,
                height: sh,
                is_tarmac: r.is_tarmac,
                has_footpath_join,
            });
        }
    }

    // Per-edge independent MITER-SNAP of pedestrian footpaths / footbridges (`is_pavement_band`) cleanly onto
    // the exact OUTER sidewalk edge or RoadEndCap promenade of any vehicular road / curved junction they meet!
    // Left and right edges snap independently along their own rays so angled/curved joins bevel seamlessly:
    // ZERO triangular grass gaps, ZERO planks climbing across sidewalks into dark tarmac!
    let veh_roads_snap: Vec<(Vec<[f32; 2]>, Vec<f32>, Vec<(f32, f32)>, f32, f32)> = net
        .roads
        .iter()
        .filter(|r| !r.is_pavement_band && r.pts.len() >= 2)
        .map(|r| (r.pts.clone(), r.dists.clone(), r.junction_clips.clone(), r.half_w, r.sidewalk_w))
        .collect();
    let end_caps_snap = net.end_caps.clone();
    let jcs_snap: Vec<(f32, f32, f32, Vec<[f32; 2]>, Vec<Vec<[f32; 2]>>)> = net
        .junctions
        .iter()
        .map(|jc| {
            let mut fillet_quads: Vec<Vec<[f32; 2]>> = Vec::new();
            for kf in &jc.kerb_fillets {
                let m = kf.arc.len().min(kf.outer_arc.len());
                for i in 0..m.saturating_sub(1) {
                    if i < kf.flags.len() && !kf.flags[i] {
                        continue;
                    }
                    fillet_quads.push(vec![kf.arc[i], kf.arc[i + 1], kf.outer_arc[i + 1], kf.outer_arc[i]]);
                }
            }
            (jc.x, jc.z, jc.radius, jc.apron_pts.clone(), fillet_quads)
        })
        .collect();
    for r in &mut net.roads {
        if !r.is_pavement_band || r.pts.len() < 2 || r.total_len < 3.0 {
            continue;
        }
        // True iff `(px, pz)` lies anywhere on vehicular tarmac OR raised sidewalk / curved kerb fillet / RoadEndCap promenade!
        let in_veh_envelope = |px: f32, pz: f32| -> bool {
            for (jx, jz, jr, apron, fquads) in &jcs_snap {
                if (px - jx).hypot(pz - jz) <= jr + 5.5 {
                    if point_in_poly(px, pz, apron) {
                        return true;
                    }
                    for fq in fquads {
                        if point_in_poly(px, pz, fq) {
                            return true;
                        }
                    }
                }
            }
            for (vpts, vdists, clips, vhw, vsw) in &veh_roads_snap {
                let env_w = *vhw + *vsw;
                for k in 1..vpts.len() {
                    let mid_d = 0.5 * (vdists[k - 1] + vdists[k]);
                    if clips.iter().any(|&(c0, c1)| mid_d >= c0 - 0.15 && mid_d <= c1 + 0.15) {
                        continue;
                    }
                    let a = vpts[k - 1];
                    let b = vpts[k];
                    let vx = b[0] - a[0];
                    let vz = b[1] - a[1];
                    let l2 = vx * vx + vz * vz;
                    if l2 < 1e-6 {
                        continue;
                    }
                    let t = ((px - a[0]) * vx + (pz - a[1]) * vz) / l2;
                    if t >= -0.02 && t <= 1.02 {
                        let tc = t.clamp(0.0, 1.0);
                        let d = (px - (a[0] + vx * tc)).hypot(pz - (a[1] + vz * tc));
                        if d < env_w {
                            return true;
                        }
                    }
                }
            }
            for ec in &end_caps_snap {
                let rx = px - ec.cx;
                let rz = pz - ec.cz;
                let fwd = rx * ec.dx + rz * ec.dz;
                let lat = (-rx * ec.dz + rz * ec.dx).abs();
                if fwd <= ec.prom_depth && fwd >= -2.5 && lat <= ec.half_w + ec.sidewalk_w {
                    return true;
                }
            }
            false
        };

        let band_in_env = |pt: [f32; 2], tang: [f32; 2]| -> bool {
            let nx = -tang[1];
            let nz = tang[0];
            in_veh_envelope(pt[0], pt[1])
                || in_veh_envelope(pt[0] + nx * r.half_w, pt[1] + nz * r.half_w)
                || in_veh_envelope(pt[0] - nx * r.half_w, pt[1] - nz * r.half_w)
        };

        // March a single side edge ray from an anchor strictly outside the road envelope until it hits the outer sidewalk/promenade edge!
        let ray_to_sidewalk = |anchor: [f32; 2], out_dir: [f32; 2], max_s: f32| -> Option<f32> {
            let mut s = 0.08f32;
            while s <= max_s {
                let qx = anchor[0] + out_dir[0] * s;
                let qz = anchor[1] + out_dir[1] * s;
                if in_veh_envelope(qx, qz) {
                    // Tuck 0.18m flush into the outer sidewalk flagstone so the miter weld is 100% seamless & watertight!
                    return Some(s + 0.18);
                }
                s += 0.08;
            }
            None
        };

        // 1. Find safe interior start anchor `d_a0` (strictly clear of vehicular sidewalk envelope) + mitered start tips
        let mut d_clear0 = 0.0f32;
        while d_clear0 < r.total_len * 0.45 {
            let (pt, tang) = point_at_dist(&r.pts, &r.dists, d_clear0);
            if !band_in_env(pt, tang) {
                break;
            }
            d_clear0 += 0.20;
        }
        let d_a0 = (d_clear0 + 1.0).min(r.total_len * 0.42);
        let (p_a0, t_a0) = point_at_dist(&r.pts, &r.dists, d_a0);
        let n_a0 = [-t_a0[1], t_a0[0]];
        let out0 = [-t_a0[0], -t_a0[1]];
        let anc_l0 = [p_a0[0] + n_a0[0] * r.half_w, p_a0[1] + n_a0[1] * r.half_w];
        let anc_r0 = [p_a0[0] - n_a0[0] * r.half_w, p_a0[1] - n_a0[1] * r.half_w];
        let max_s0 = d_a0 + 13.5;
        let hit_l0 = ray_to_sidewalk(anc_l0, out0, max_s0);
        let hit_r0 = ray_to_sidewalk(anc_r0, out0, max_s0);
        // M24 (KJ2): Clamp extreme oblique miter skew (`<= half_w * 2.0`) so footbridges/alleys hitting
        // a road bend never shoot an elongated diagonal dagger across the tarmac carriageway!
        let max_skew = r.half_w * 2.0;
        let start_miter: Option<([f32; 2], [f32; 2])> = match (hit_l0, hit_r0) {
            (Some(sl), Some(sr)) => {
                let s_min = sl.min(sr);
                let sl_c = sl.min(s_min + max_skew);
                let sr_c = sr.min(s_min + max_skew);
                Some((
                    [anc_l0[0] + out0[0] * sl_c, anc_l0[1] + out0[1] * sl_c],
                    [anc_r0[0] + out0[0] * sr_c, anc_r0[1] + out0[1] * sr_c],
                ))
            }
            (Some(sl), None) => Some((
                [anc_l0[0] + out0[0] * sl, anc_l0[1] + out0[1] * sl],
                [anc_r0[0] + out0[0] * sl, anc_r0[1] + out0[1] * sl],
            )),
            (None, Some(sr)) => Some((
                [anc_l0[0] + out0[0] * sr, anc_l0[1] + out0[1] * sr],
                [anc_r0[0] + out0[0] * sr, anc_r0[1] + out0[1] * sr],
            )),
            (None, None) => None,
        };

        // 2. Find safe interior end anchor `d_a1` + mitered end tips
        let mut d_clear1 = r.total_len;
        while d_clear1 > r.total_len * 0.55 && d_clear1 > d_a0 + 1.5 {
            let (pt, tang) = point_at_dist(&r.pts, &r.dists, d_clear1);
            if !band_in_env(pt, tang) {
                break;
            }
            d_clear1 -= 0.20;
        }
        let d_a1 = (d_clear1 - 1.0).max(d_a0 + 1.2).max(r.total_len * 0.58);
        let (p_a1, t_a1) = point_at_dist(&r.pts, &r.dists, d_a1);
        let n_a1 = [-t_a1[1], t_a1[0]];
        let out1 = [t_a1[0], t_a1[1]];
        let anc_l1 = [p_a1[0] + n_a1[0] * r.half_w, p_a1[1] + n_a1[1] * r.half_w];
        let anc_r1 = [p_a1[0] - n_a1[0] * r.half_w, p_a1[1] - n_a1[1] * r.half_w];
        let max_s1 = (r.total_len - d_a1) + 13.5;
        let hit_l1 = ray_to_sidewalk(anc_l1, out1, max_s1);
        let hit_r1 = ray_to_sidewalk(anc_r1, out1, max_s1);
        let end_miter: Option<([f32; 2], [f32; 2])> = match (hit_l1, hit_r1) {
            (Some(sl), Some(sr)) => {
                let s_min = sl.min(sr);
                let sl_c = sl.min(s_min + max_skew);
                let sr_c = sr.min(s_min + max_skew);
                Some((
                    [anc_l1[0] + out1[0] * sl_c, anc_l1[1] + out1[1] * sl_c],
                    [anc_r1[0] + out1[0] * sr_c, anc_r1[1] + out1[1] * sr_c],
                ))
            }
            (Some(sl), None) => Some((
                [anc_l1[0] + out1[0] * sl, anc_l1[1] + out1[1] * sl],
                [anc_r1[0] + out1[0] * sl, anc_r1[1] + out1[1] * sl],
            )),
            (None, Some(sr)) => Some((
                [anc_l1[0] + out1[0] * sr, anc_l1[1] + out1[1] * sr],
                [anc_r1[0] + out1[0] * sr, anc_r1[1] + out1[1] * sr],
            )),
            (None, None) => None,
        };

        // Record crisp 3D Alley-to-Sidewalk Threshold Join Assets (flared apron + tactile paving + flanking bollards!)
        if r.half_w >= 0.95 {
            if let Some((ml, mr)) = start_miter {
                let cx = 0.5 * (ml[0] + mr[0]);
                let cz = 0.5 * (ml[1] + mr[1]);
                let mdx = mr[0] - ml[0];
                let mdz = mr[1] - ml[1];
                let mlen = mdx.hypot(mdz).max(1e-4);
                let (stx, stz, mhw) = if mlen >= r.half_w * 1.4 {
                    (mdx / mlen, mdz / mlen, (mlen * 0.5).clamp(r.half_w, r.half_w * 2.1))
                } else {
                    (-t_a0[1], t_a0[0], r.half_w)
                };
                if !net.join_assets.iter().any(|ja| (ja.cx - cx).hypot(ja.cz - cz) < 3.0) {
                    net.join_assets.push(RoadJoinAsset {
                        kind: JoinAssetKind::AlleySidewalkMouth,
                        cx,
                        cz,
                        dx: t_a0[0], // points INTO alley (away from street sidewalk!)
                        dz: t_a0[1],
                        street_tx: stx,
                        street_tz: stz,
                        miter_half_w: mhw,
                        half_w: r.half_w,
                        height: 0.141,
                        left_sw_edge: None,
                        right_sw_edge: None,
                    });
                }
            }
            if let Some((ml, mr)) = end_miter {
                let cx = 0.5 * (ml[0] + mr[0]);
                let cz = 0.5 * (ml[1] + mr[1]);
                let mdx = mr[0] - ml[0];
                let mdz = mr[1] - ml[1];
                let mlen = mdx.hypot(mdz).max(1e-4);
                let (stx, stz, mhw) = if mlen >= r.half_w * 1.4 {
                    (mdx / mlen, mdz / mlen, (mlen * 0.5).clamp(r.half_w, r.half_w * 2.1))
                } else {
                    (t_a1[1], -t_a1[0], r.half_w)
                };
                if !net.join_assets.iter().any(|ja| (ja.cx - cx).hypot(ja.cz - cz) < 3.0) {
                    net.join_assets.push(RoadJoinAsset {
                        kind: JoinAssetKind::AlleySidewalkMouth,
                        cx,
                        cz,
                        dx: -t_a1[0], // points INTO alley (away from street sidewalk!)
                        dz: -t_a1[1],
                        street_tx: stx,
                        street_tz: stz,
                        miter_half_w: mhw,
                        half_w: r.half_w,
                        height: 0.141,
                        left_sw_edge: None,
                        right_sw_edge: None,
                    });
                }
            }
        }

        if start_miter.is_some() || end_miter.is_some() {
            let body_d0 = if start_miter.is_some() { d_a0 } else { 0.0 };
            let body_d1 = if end_miter.is_some() { d_a1 } else { r.total_len };
            let body_len = (body_d1 - body_d0).max(0.8);
            let n_mid = ((body_len / 1.8).ceil() as usize).max(1);
            let mut npts: Vec<[f32; 2]> = Vec::with_capacity(n_mid + 3);
            let mut nl: Vec<[f32; 2]> = Vec::with_capacity(n_mid + 3);
            let mut nr: Vec<[f32; 2]> = Vec::with_capacity(n_mid + 3);

            if let Some((ml, mr)) = start_miter {
                npts.push([(ml[0] + mr[0]) * 0.5, (ml[1] + mr[1]) * 0.5]);
                nl.push(ml);
                nr.push(mr);
            }
            for k in 0..=n_mid {
                let d = body_d0 + body_len * (k as f32 / n_mid as f32);
                let (pt, tang) = point_at_dist(&r.pts, &r.dists, d);
                let nx = -tang[1];
                let nz = tang[0];
                npts.push(pt);
                nl.push([pt[0] + nx * r.half_w, pt[1] + nz * r.half_w]);
                nr.push([pt[0] - nx * r.half_w, pt[1] - nz * r.half_w]);
            }
            if let Some((ml, mr)) = end_miter {
                npts.push([(ml[0] + mr[0]) * 0.5, (ml[1] + mr[1]) * 0.5]);
                nl.push(ml);
                nr.push(mr);
            }

            let mut ndists = Vec::with_capacity(npts.len());
            ndists.push(0.0);
            for i in 1..npts.len() {
                let seg = (npts[i][0] - npts[i - 1][0]).hypot(npts[i][1] - npts[i - 1][1]);
                ndists.push(ndists[i - 1] + seg);
            }
            let total_l = *ndists.last().unwrap_or(&1.5);
            r.pts = npts;
            r.left_pts = nl;
            r.right_pts = nr;
            r.dists = ndists;
            r.total_len = total_l;
        }
    }

    // Build exact interval-trimmed raised two-tone sidewalks along both sides of every road (ZERO cracks at kerb fillets!)
    for (ri, r) in net.roads.iter().enumerate() {
        if r.sidewalk_w <= 0.05 || r.pts.len() < 2 {
            continue;
        }
        // Pre-insert exact junction clip boundary distances `(c0, c1)` into sample list so sidewalks weld watertight to fillets!
        let mut samp_ds: Vec<f32> = r.dists.clone();
        for &(c0, c1) in &road_clips[ri] {
            for &dc in &[c0, c1] {
                if dc > 0.05 && dc < r.total_len - 0.05 {
                    samp_ds.push(dc);
                }
            }
        }
        samp_ds.sort_by(|a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
        samp_ds.dedup_by(|a, b| (*a - *b).abs() < 0.08);

        for &side in &[-1.0f32, 1.0f32] {
            let mut inner = Vec::with_capacity(samp_ds.len());
            let mut kerb = Vec::with_capacity(samp_ds.len());
            let mut outer = Vec::with_capacity(samp_ds.len());
            for &d in &samp_ds {
                let (pt, tang) = point_at_dist(&r.pts, &r.dists, d);
                let nx = -tang[1] * side;
                let nz = tang[0] * side;
                inner.push([pt[0] + nx * r.half_w, pt[1] + nz * r.half_w]);
                kerb.push([
                    pt[0] + nx * (r.half_w + r.kerb_w),
                    pt[1] + nz * (r.half_w + r.kerb_w),
                ]);
                outer.push([
                    pt[0] + nx * (r.half_w + r.sidewalk_w),
                    pt[1] + nz * (r.half_w + r.sidewalk_w),
                ]);
            }
            let mut flags = vec![true; samp_ds.len().saturating_sub(1)];
            for i in 0..flags.len() {
                let d_mid = (samp_ds[i] + samp_ds[i + 1]) * 0.5;
                if road_clips[ri].iter().any(|&(c0, c1)| d_mid >= c0 + 0.04 && d_mid <= c1 - 0.04) {
                    flags[i] = false;
                    continue;
                }
                // M15: Smoothly collapse inverted/folded outer corner on sharp inner bends instead of punching a grass hole!
                let ix = inner[i + 1][0] - inner[i][0];
                let iz = inner[i + 1][1] - inner[i][1];
                let ox = outer[i + 1][0] - outer[i][0];
                let oz = outer[i + 1][1] - outer[i][1];
                if ix * ox + iz * oz < 0.05 * ix.hypot(iz) * ox.hypot(oz) {
                    let mid_o = [0.5 * (outer[i][0] + outer[i + 1][0]), 0.5 * (outer[i][1] + outer[i + 1][1])];
                    outer[i] = mid_o;
                    outer[i + 1] = mid_o;
                }

                let mx_i = (inner[i][0] + inner[i + 1][0]) * 0.5;
                let mz_i = (inner[i][1] + inner[i + 1][1]) * 0.5;
                let mx_o = (outer[i][0] + outer[i + 1][0]) * 0.5;
                let mz_o = (outer[i][1] + outer[i + 1][1]) * 0.5;
                let mx_m = (mx_i + mx_o) * 0.5;
                let mz_m = (mz_i + mz_o) * 0.5;

                // M15: Only clip sidewalk segments whose INNER or MIDPOINT actually enters a junction apron
                // (prevents grazing outer corners from deleting a whole sidewalk panel and exposing triangular grass gaps!)
                for jc in &net.junctions {
                    if (mx_m - jc.x).hypot(mz_m - jc.z) < jc.radius + 8.5
                        && (point_in_poly(mx_i, mz_i, &jc.apron_pts)
                            || point_in_poly(mx_m, mz_m, &jc.apron_pts))
                    {
                        flags[i] = false;
                        break;
                    }
                }
                if !flags[i] {
                    continue;
                }

                // Clip sidewalk segments inside any other road's unclipped carriageway
                // (M25: skip segments of `other` already clipped inside a junction so T-stems NEVER notch adjacent sidewalks!)
                for (oj, other) in net.roads.iter().enumerate() {
                    if oj == ri || other.is_pavement_band {
                        continue;
                    }
                    let thr = other.half_w + 0.15;
                    for k in 1..other.pts.len() {
                        let mid_d = 0.5 * (other.dists[k - 1] + other.dists[k]);
                        if other.junction_clips.iter().any(|&(c0, c1)| mid_d >= c0 - 0.35 && mid_d <= c1 + 0.35) {
                            continue;
                        }
                        let a = other.pts[k - 1];
                        let b = other.pts[k];
                        if pt_seg_dist(mx_i, mz_i, a[0], a[1], b[0], b[1]) < thr
                            || pt_seg_dist(mx_m, mz_m, a[0], a[1], b[0], b[1]) < thr - 0.1
                            || pt_seg_dist(mx_o, mz_o, a[0], a[1], b[0], b[1]) < other.half_w - 0.05
                        {
                            flags[i] = false;
                            break;
                        }
                    }
                    if !flags[i] {
                        break;
                    }
                }
                if !flags[i] {
                    continue;
                }

                // Drop kerbs cleanly wherever a small service/access road (`!is_tarmac`) enters a Car Park,
                // Loading Forecourt, or Concrete Yard so vehicles glide flush onto the apron with zero kerb lip!
                if !r.is_tarmac {
                    let in_veh_lot = net.closed_zones.iter().any(|cz| {
                        matches!(cz.gt.lot_kind, Some("carpark") | Some("yard"))
                            && cz.pts.len() >= 3
                            && (point_in_poly(mx_i, mz_i, &cz.pts)
                                || point_in_poly(mx_m, mz_m, &cz.pts)
                                || point_in_poly(mx_o, mz_o, &cz.pts))
                    });
                    if in_veh_lot {
                        flags[i] = false;
                    }
                }
                // M14: Keep sidewalks & bridge parapets intact on through-road bridges crossing closed water polygons!
                // Only drop sidewalks over water when a road's endpoint itself terminates inside water (non-bridge stub).
                if flags[i] {
                    let end_in_water = net.closed_zones.iter().any(|cz| {
                        cz.gt.water
                            && cz.pts.len() >= 3
                            && (point_in_poly(r.pts[0][0], r.pts[0][1], &cz.pts)
                                || point_in_poly(r.pts[r.pts.len() - 1][0], r.pts[r.pts.len() - 1][1], &cz.pts))
                    });
                    if end_in_water
                        && net.closed_zones.iter().any(|cz| {
                            cz.gt.water
                                && cz.pts.len() >= 3
                                && (point_in_poly(mx_m, mz_m, &cz.pts) || point_in_poly(mx_o, mz_o, &cz.pts))
                        })
                    {
                        flags[i] = false;
                    }
                }
            }
            net.kerb_runs.push(KerbRun {
                inner,
                kerb,
                outer,
                flags,
                height: r.sidewalk_h,
                is_tarmac: r.is_tarmac,
            });
        }
    }

    // PASS 6: DETECT 3D ARCHITECTURAL JOIN ASSETS FOR SMALL-ROAD CROSSOVERS & PAVEMENT INTERSECTIONS!
    // 1) `DrivewayCrossover` (M24/KJ1): ONLY for genuine carpark/yard service spurs (`az_*` or lot-connected driveways)
    //    meeting a main tarmac road at a true 3+ arm T-junction, placed STRICTLY OUTSIDE the junction apron
    //    (NEVER across 2-arm bends or inside main through-road junctions)!
    let lot_zones: Vec<&ClosedZone> = net
        .closed_zones
        .iter()
        .filter(|cz| {
            matches!(cz.ground_type.as_str(), "carpark" | "concrete_yard" | "dock_apron" | "forecourt")
                && cz.pts.len() >= 3
        })
        .collect();
    for (ri, r) in net.roads.iter().enumerate() {
        if r.ground_type != "alley_lane" || r.pts.len() < 2 {
            continue;
        }
        let p_first = r.pts[0];
        let p_last = *r.pts.last().unwrap();
        let serves_lot = r.uid.starts_with("az_")
            || r.uid.contains("cp")
            || r.uid.contains("yard")
            || r.uid.contains("drive")
            || lot_zones.iter().any(|cz| {
                point_in_poly(p_first[0], p_first[1], &cz.pts)
                    || point_in_poly(p_last[0], p_last[1], &cz.pts)
                    || cz.pts.iter().any(|q| {
                        (p_first[0] - q[0]).hypot(p_first[1] - q[1]) < 4.5
                            || (p_last[0] - q[0]).hypot(p_last[1] - q[1]) < 4.5
                    })
            });
        if !serves_lot {
            continue;
        }
        for jc in &net.junctions {
            if !jc.has_tarmac || jc.arm_count < 3 {
                continue;
            }
            // Must actually terminate or T-meet at `jc`
            let mut best_d = f32::INFINITY;
            let mut hit_dist = 0.0f32;
            for k in 0..r.pts.len() {
                let d = (r.pts[k][0] - jc.x).hypot(r.pts[k][1] - jc.z);
                if d < best_d {
                    best_d = d;
                    hit_dist = r.dists[k];
                }
            }
            if best_d > jc.radius + 2.5 {
                continue;
            }
            // Step cleanly onto the driveway mouth right outside the junction apron (`jc.radius + 0.65m`)
            for &sign in &[-1.0f32, 1.0f32] {
                let sample_d = hit_dist + sign * (jc.radius + 0.65);
                if sample_d < 0.8 || sample_d > r.total_len - 0.8 {
                    continue;
                }
                let (pt, tang) = point_at_dist(&r.pts, &r.dists, sample_d);
                // Reject if this point lands inside ANY junction apron or inside ANY other vehicular road!
                let in_any_jc = net
                    .junctions
                    .iter()
                    .any(|oj| (pt[0] - oj.x).hypot(pt[1] - oj.z) < oj.radius - 0.15);
                let in_other_road = net.roads.iter().enumerate().any(|(oi, or)| {
                    if oi == ri || or.is_pavement_band {
                        return false;
                    }
                    let thr = or.half_w + 0.35;
                    (1..or.pts.len()).any(|k| {
                        pt_seg_dist(pt[0], pt[1], or.pts[k - 1][0], or.pts[k - 1][1], or.pts[k][0], or.pts[k][1]) < thr
                    })
                });
                if in_any_jc || in_other_road {
                    continue;
                }
                let in_dx = tang[0] * sign;
                let in_dz = tang[1] * sign;
                // Find the actual parent tarmac street tangent at `jc` so oblique carpark/driveway mouths
                // align flush with angled or curved parent sidewalks!
                let mut stx = -in_dz;
                let mut stz = in_dx;
                let mut best_d_parent = f32::INFINITY;
                for (oi, pr) in net.roads.iter().enumerate() {
                    if oi == ri || !pr.is_tarmac || pr.pts.len() < 2 {
                        continue;
                    }
                    for k in 1..pr.pts.len() {
                        let pa = pr.pts[k - 1];
                        let pb = pr.pts[k];
                        let d = pt_seg_dist(jc.x, jc.z, pa[0], pa[1], pb[0], pb[1]);
                        if d < jc.radius + 2.5 && d < best_d_parent {
                            let mut pdx = pb[0] - pa[0];
                            let mut pdz = pb[1] - pa[1];
                            let pl = pdx.hypot(pdz).max(1e-5);
                            pdx /= pl;
                            pdz /= pl;
                            if (pdx * in_dx + pdz * in_dz).abs() < 0.55 {
                                best_d_parent = d;
                                let dot_r = pdx * (-in_dz) + pdz * in_dx;
                                let sgn_r = if dot_r >= 0.0 { 1.0 } else { -1.0 };
                                stx = pdx * sgn_r;
                                stz = pdz * sgn_r;
                            }
                        }
                    }
                }
                if !net.join_assets.iter().any(|ja| (ja.cx - pt[0]).hypot(ja.cz - pt[1]) < 4.5) {
                    // M27: Capture the EXACT flanking parent-road sidewalk terminal edges `(inner_kerb, outer_back)`
                    // from this junction's `kerb_fillets` so the crossover welds 100% watertight to curved/asymmetric sidewalks!
                    let rx_l = -in_dz;
                    let rz_l = in_dx;
                    let mut left_sw: Option<([f32; 2], [f32; 2])> = None;
                    let mut left_score = f32::INFINITY;
                    let mut right_sw: Option<([f32; 2], [f32; 2])> = None;
                    let mut right_score = f32::INFINITY;

                    let mut consider_edge = |p_in: [f32; 2], p_out: [f32; 2]| {
                        let u_in = (p_in[0] - pt[0]) * rx_l + (p_in[1] - pt[1]) * rz_l;
                        let v_in = (p_in[0] - pt[0]) * in_dx + (p_in[1] - pt[1]) * in_dz;
                        let u_out = (p_out[0] - pt[0]) * rx_l + (p_out[1] - pt[1]) * rz_l;
                        let v_out = (p_out[0] - pt[0]) * in_dx + (p_out[1] - pt[1]) * in_dz;
                        let v_mid = 0.5 * (v_in + v_out);
                        if !(-7.5..=2.5).contains(&v_mid) {
                            return;
                        }
                        // Side is determined by the outer/midpoint side of the driveway (accepts BOTH turned-in fillets
                        // AND diagonal cross-street sidewalks whose `sw_in..sw_out` edge runs obliquely!)
                        let u_mid = 0.5 * (u_in + u_out);
                        if u_mid < -r.half_w * 0.45 && u_in.min(u_out) > -(r.half_w + 5.8) && u_in.max(u_out) < -r.half_w * 0.15 {
                            let near_u = u_in.abs().min(u_out.abs());
                            let sc = (near_u - r.half_w).abs() * 2.2 + v_mid.abs();
                            if sc < left_score {
                                left_score = sc;
                                left_sw = Some((p_in, p_out));
                            }
                        } else if u_mid > r.half_w * 0.45 && u_in.max(u_out) < (r.half_w + 5.8) && u_in.min(u_out) > r.half_w * 0.15 {
                            let near_u = u_in.abs().min(u_out.abs());
                            let sc = (near_u - r.half_w).abs() * 2.2 + v_mid.abs();
                            if sc < right_score {
                                right_score = sc;
                                right_sw = Some((p_in, p_out));
                            }
                        }
                    };

                    // 1) Scan flanking `kerb_fillets` from parent & nearby junctions
                    for oj in &net.junctions {
                        if (oj.x - pt[0]).hypot(oj.z - pt[1]) > oj.radius + 12.0 {
                            continue;
                        }
                        for kf in &oj.kerb_fillets {
                            if kf.arc.len() < 2 || kf.outer_arc.len() != kf.arc.len() {
                                continue;
                            }
                            let n_seg = kf.arc.len() - 1;
                            for k in 0..n_seg {
                                let on = k >= kf.flags.len() || kf.flags[k];
                                if !on {
                                    continue;
                                }
                                let prev_on = k > 0 && (k - 1 >= kf.flags.len() || kf.flags[k - 1]);
                                let next_on = k + 1 < n_seg && (k + 1 >= kf.flags.len() || kf.flags[k + 1]);
                                if !prev_on {
                                    consider_edge(kf.arc[k], kf.outer_arc[k]);
                                }
                                if !next_on {
                                    consider_edge(kf.arc[k + 1], kf.outer_arc[k + 1]);
                                }
                            }
                        }
                    }
                    // 2) Also scan active start/end transitions of main tarmac `kerb_runs` (catches straight street sidewalks at asymmetric 4-way junctions like J16!)
                    for kr in &net.kerb_runs {
                        if !kr.is_tarmac || kr.inner.len() < 2 || kr.outer.len() != kr.inner.len() {
                            continue;
                        }
                        let n_seg = kr.flags.len().min(kr.inner.len() - 1);
                        for k in 0..n_seg {
                            if !kr.flags[k] {
                                continue;
                            }
                            let prev_on = k > 0 && kr.flags[k - 1];
                            let next_on = k + 1 < n_seg && kr.flags[k + 1];
                            if !prev_on {
                                consider_edge(kr.inner[k], kr.outer[k]);
                            }
                            if !next_on {
                                consider_edge(kr.inner[k + 1], kr.outer[k + 1]);
                            }
                        }
                    }

                    net.join_assets.push(RoadJoinAsset {
                        kind: JoinAssetKind::DrivewayCrossover,
                        cx: pt[0],
                        cz: pt[1],
                        dx: in_dx,
                        dz: in_dz,
                        street_tx: stx,
                        street_tz: stz,
                        miter_half_w: r.half_w,
                        half_w: r.half_w,
                        height: 0.12,
                        left_sw_edge: left_sw,
                        right_sw_edge: right_sw,
                    });
                }
            }
        }
    }

    // M27: Purge ALL orphaned small-road (`!kr.is_tarmac`) beige sidewalk stubs along every DrivewayCrossover throat!
    // (Car park entrance throats bridge directly from the main road's white `kerb_fillets` into the dropped-kerb cheeks!)
    let xover_corridors: Vec<([f32; 2], [f32; 2], f32)> = net
        .join_assets
        .iter()
        .filter(|ja| ja.kind == JoinAssetKind::DrivewayCrossover)
        .map(|ja| ([ja.cx, ja.cz], [ja.dx, ja.dz], ja.half_w))
        .collect();
    if !xover_corridors.is_empty() {
        for kr in &mut net.kerb_runs {
            if kr.is_tarmac {
                continue;
            }
            for i in 0..kr.flags.len() {
                if !kr.flags[i] {
                    continue;
                }
                let mx = 0.25 * (kr.inner[i][0] + kr.inner[i + 1][0] + kr.outer[i][0] + kr.outer[i + 1][0]);
                let mz = 0.25 * (kr.inner[i][1] + kr.inner[i + 1][1] + kr.outer[i][1] + kr.outer[i + 1][1]);
                let in_throat = xover_corridors.iter().any(|&(c, d, hw)| {
                    let rx = -d[1];
                    let rz = d[0];
                    let lx = mx - c[0];
                    let lz = mz - c[1];
                    let u = lx * rx + lz * rz;
                    let v = lx * d[0] + lz * d[1];
                    u.abs() < hw + 3.2 && v > -7.2 && v < 4.8
                });
                if in_throat {
                    kr.flags[i] = false;
                }
            }
        }
    }

    // 2) `PathIntersection`: Chamfered flagstone hubs + cast-iron drain grates wherever two pavements/alleys cross or T-join!
    let pav_indices: Vec<usize> = (0..net.roads.len())
        .filter(|&i| net.roads[i].is_pavement_band && net.roads[i].half_w >= 0.95 && net.roads[i].pts.len() >= 2)
        .collect();
    for pi in 0..pav_indices.len() {
        let ra = &net.roads[pav_indices[pi]];
        for pj in (pi + 1)..pav_indices.len() {
            let rb = &net.roads[pav_indices[pj]];
            let max_hw = ra.half_w.max(rb.half_w);
            let mut found_pt: Option<[f32; 2]> = None;
            'seg_loop: for ka in 1..ra.pts.len() {
                let a0 = ra.pts[ka - 1];
                let a1 = ra.pts[ka];
                for kb in 1..rb.pts.len() {
                    let b0 = rb.pts[kb - 1];
                    let b1 = rb.pts[kb];
                    let ax = a1[0] - a0[0];
                    let az = a1[1] - a0[1];
                    let bx = b1[0] - b0[0];
                    let bz = b1[1] - b0[1];
                    let den = ax * bz - az * bx;
                    if den.abs() > 1e-4 {
                        let qx = b0[0] - a0[0];
                        let qz = b0[1] - a0[1];
                        let t = (qx * bz - qz * bx) / den;
                        let u = (qx * az - qz * ax) / den;
                        if t >= -0.05 && t <= 1.05 && u >= -0.05 && u <= 1.05 {
                            found_pt = Some([a0[0] + ax * t.clamp(0.0, 1.0), a0[1] + az * t.clamp(0.0, 1.0)]);
                            break 'seg_loop;
                        }
                    }
                }
            }
            if found_pt.is_none() {
                // Also detect T-joins where an endpoint of `ra` touches `rb` (or vice-versa)
                for &(ep, other_pts) in &[
                    (ra.pts[0], &rb.pts),
                    (ra.pts[ra.pts.len() - 1], &rb.pts),
                    (rb.pts[0], &ra.pts),
                    (rb.pts[rb.pts.len() - 1], &ra.pts),
                ] {
                    if (1..other_pts.len()).any(|k| {
                        pt_seg_dist(ep[0], ep[1], other_pts[k - 1][0], other_pts[k - 1][1], other_pts[k][0], other_pts[k][1])
                            < max_hw + 0.55
                    }) {
                        found_pt = Some(ep);
                        break;
                    }
                }
            }
            if let Some(hp) = found_pt {
                // Skip hubs sitting inside a vehicular road carriageway or existing join asset
                let on_veh = net.roads.iter().any(|vr| {
                    !vr.is_pavement_band
                        && (1..vr.pts.len()).any(|k| {
                            pt_seg_dist(hp[0], hp[1], vr.pts[k - 1][0], vr.pts[k - 1][1], vr.pts[k][0], vr.pts[k][1])
                                < vr.half_w + vr.sidewalk_w + 0.6
                        })
                });
                if !on_veh && !net.join_assets.iter().any(|ja| (ja.cx - hp[0]).hypot(ja.cz - hp[1]) < 3.6) {
                    let da = [
                        ra.pts[ra.pts.len() - 1][0] - ra.pts[0][0],
                        ra.pts[ra.pts.len() - 1][1] - ra.pts[0][1],
                    ];
                    let dl = da[0].hypot(da[1]).max(1e-5);
                    net.join_assets.push(RoadJoinAsset {
                        kind: JoinAssetKind::PathIntersection,
                        cx: hp[0],
                        cz: hp[1],
                        dx: da[0] / dl,
                        dz: da[1] / dl,
                        street_tx: -da[1] / dl,
                        street_tz: da[0] / dl,
                        miter_half_w: max_hw,
                        half_w: max_hw,
                        height: 0.151,
                        left_sw_edge: None,
                        right_sw_edge: None,
                    });
                }
            }
        }
    }

    net
}
