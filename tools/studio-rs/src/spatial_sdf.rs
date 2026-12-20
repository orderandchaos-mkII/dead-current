//! M1 — Unified Spatial SDF & Clearance Ledger (inspired by UE5 PCG + Tiny Glade).
//!
//! Built once per `solve_scene` from the solved `RoadNetwork` and `SolvedBuilding`s.
//! Every downstream system (wall/fence smoothing, door footpaths, telegraph poles,
//! street lamps, yard/plaza/park props, and regression diagnostics) queries this
//! single source of truth so no asset ever clips a doorway, roller shutter, shop
//! awning, alley corridor, or waterfront quay.

use crate::road_solver::{point_in_poly, pt_seg_dist, RoadNetwork};
use crate::wfc_solver::{local_to_world_xf, SolvedBuilding};

#[derive(Debug, Clone, Copy)]
pub struct DoorCone {
    pub sill: [f32; 2],
    pub out_dir: [f32; 2],
    pub half_w: f32,
    pub depth: f32,
    pub is_roller: bool,
    pub is_street_facing: bool,
    pub bldg_idx: usize,
    pub base_y: f32,
}

#[derive(Debug, Clone)]
pub struct BldgObb {
    pub bldg_idx: usize,
    pub cx: f32,
    pub cz: f32,
    pub hx: f32,
    pub hz: f32,
    pub ux: [f32; 2],
    pub uz: [f32; 2],
    /// Extra overhang clearance along (-ux, +ux, -uz, +uz) when awnings/canopies/balconies exist.
    pub awning_pad: f32,
    pub corners: [[f32; 2]; 4],
}

#[derive(Debug, Clone)]
pub struct RoadCorridor {
    pub uid: String,
    pub pts: Vec<[f32; 2]>,
    pub half_w: f32,
    pub sidewalk_w: f32,
    pub is_pavement: bool,
    pub is_tarmac: bool,
}

#[derive(Debug, Clone, Default)]
pub struct SpatialLedger {
    pub doors: Vec<DoorCone>,
    pub buildings: Vec<BldgObb>,
    pub roads: Vec<RoadCorridor>,
    pub water_polys: Vec<Vec<[f32; 2]>>,
    pub open_waters: Vec<(Vec<[f32; 2]>, f32)>,
}

impl SpatialLedger {
    pub fn build(net: &RoadNetwork, buildings: &[SolvedBuilding]) -> Self {
        let mut ledger = Self::default();

        // 1. Water polygons & open canals
        for cz in &net.closed_zones {
            if cz.gt.water && cz.pts.len() >= 3 {
                ledger.water_polys.push(cz.pts.clone());
            }
        }
        for os in &net.other_open {
            if os.gt.water && os.pts.len() >= 2 {
                ledger.open_waters.push((os.pts.clone(), os.half_w));
            }
        }

        // 2. All vehicular roads, service alleys, and pedestrian pavements
        for r in &net.roads {
            if r.pts.len() < 2 {
                continue;
            }
            ledger.roads.push(RoadCorridor {
                uid: r.uid.clone(),
                pts: r.pts.clone(),
                half_w: r.half_w,
                sidewalk_w: r.sidewalk_w,
                is_pavement: r.is_pavement_band,
                is_tarmac: r.is_tarmac,
            });
        }

        // 3. Building OBBs + Awning overhang envelopes + Exterior Door/Roller-Shutter Clearance Cones
        for (bi, b) in buildings.iter().enumerate() {
            if b.structure.is_some() {
                continue;
            }
            let cs = b.xform.angle.cos();
            let sn = b.xform.angle.sin();
            let ux = [cs, -sn];
            let uz = [sn, cs];
            let wc = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz);
            let hx = (b.bounds.x1 - b.bounds.x0).max(1.5) * 0.5;
            let hz = (b.bounds.z1 - b.bounds.z0).max(1.5) * 0.5;
            let has_awning = b.edges.iter().any(|e| e.has_awning || e.has_canopy || e.has_balcony);
            let corners = [
                local_to_world_xf(&b.xform, b.bounds.x0, b.bounds.z0),
                local_to_world_xf(&b.xform, b.bounds.x1, b.bounds.z0),
                local_to_world_xf(&b.xform, b.bounds.x1, b.bounds.z1),
                local_to_world_xf(&b.xform, b.bounds.x0, b.bounds.z1),
            ];
            ledger.buildings.push(BldgObb {
                bldg_idx: bi,
                cx: wc[0],
                cz: wc[1],
                hx,
                hz,
                ux,
                uz,
                awning_pad: if has_awning { 1.45 } else { 0.0 },
                corners,
            });

            for e in &b.edges {
                if !e.has_door && e.module != "roller_shutter" {
                    continue;
                }
                let sill = local_to_world_xf(&b.xform, e.wx, e.wz);
                let mut nx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
                let mut nz = -e.dir.dx as f32 * sn + e.dir.dz as f32 * cs;
                let nl = nx.hypot(nz).max(1e-5);
                nx /= nl;
                nz /= nl;
                let is_roller = e.module == "roller_shutter";
                let is_street_facing = e.dir.dx == b.street_dir.dx && e.dir.dz == b.street_dir.dz;
                ledger.doors.push(DoorCone {
                    sill,
                    out_dir: [nx, nz],
                    half_w: if is_roller {
                        1.85
                    } else {
                        (e.door_width * 0.5 + 0.65).clamp(1.15, 1.85)
                    },
                    depth: if is_roller { 4.4 } else { 2.95 },
                    is_roller,
                    is_street_facing,
                    bldg_idx: bi,
                    base_y: b.base_y,
                });
            }
        }

        ledger
    }

    /// True if `(x, z)` lies inside the outward clearance cone of ANY exterior door or roller shutter.
    pub fn in_door_cone(&self, x: f32, z: f32, extra_pad: f32) -> bool {
        for dc in &self.doors {
            let rx = x - dc.sill[0];
            let rz = z - dc.sill[1];
            let fwd = rx * dc.out_dir[0] + rz * dc.out_dir[1];
            if fwd < -0.35 || fwd > dc.depth + extra_pad {
                continue;
            }
            let lat = (rx * (-dc.out_dir[1]) + rz * dc.out_dir[0]).abs();
            // Slight outward flare (`+ 0.14 * fwd`) so players have a clean sightline & movement fan!
            let allow_w = dc.half_w + extra_pad + fwd.max(0.0) * 0.14;
            if lat <= allow_w {
                return true;
            }
        }
        false
    }

    /// True if `(x, z)` falls inside any building OBB (optionally inflated by its awning/canopy overhang).
    pub fn in_building(&self, x: f32, z: f32, pad: f32, include_awnings: bool) -> bool {
        for b in &self.buildings {
            let p = pad + if include_awnings { b.awning_pad } else { 0.0 };
            let rx = x - b.cx;
            let rz = z - b.cz;
            let lu = (rx * b.ux[0] + rz * b.ux[1]).abs();
            let lv = (rx * b.uz[0] + rz * b.uz[1]).abs();
            if lu <= b.hx + p && lv <= b.hz + p {
                return true;
            }
        }
        false
    }

    /// True if `(x, z)` lies on a vehicular road carriageway (and optionally its sidewalk).
    pub fn in_vehicular_road(&self, x: f32, z: f32, pad: f32, include_sidewalk: bool) -> bool {
        for r in &self.roads {
            if r.is_pavement {
                continue;
            }
            let thr = r.half_w + if include_sidewalk { r.sidewalk_w } else { 0.0 } + pad;
            for i in 1..r.pts.len() {
                if pt_seg_dist(x, z, r.pts[i - 1][0], r.pts[i - 1][1], r.pts[i][0], r.pts[i][1]) < thr {
                    return true;
                }
            }
        }
        false
    }

    /// True if `(x, z)` lies on any pedestrian pavement / alley corridor (`is_pavement == true`).
    pub fn in_pavement_path(&self, x: f32, z: f32, pad: f32) -> bool {
        for r in &self.roads {
            if !r.is_pavement {
                continue;
            }
            let thr = r.half_w + pad;
            for i in 1..r.pts.len() {
                if pt_seg_dist(x, z, r.pts[i - 1][0], r.pts[i - 1][1], r.pts[i][0], r.pts[i][1]) < thr {
                    return true;
                }
            }
        }
        false
    }

    /// True if `(x, z)` is inside water OR within `quay_margin` metres of a `water_canal` shoreline.
    pub fn in_water_or_quay(&self, x: f32, z: f32, quay_margin: f32) -> bool {
        for poly in &self.water_polys {
            if point_in_poly(x, z, poly) {
                return true;
            }
            if quay_margin > 0.0 {
                let n = poly.len();
                for i in 0..n {
                    let a = poly[i];
                    let b = poly[(i + 1) % n];
                    if pt_seg_dist(x, z, a[0], a[1], b[0], b[1]) < quay_margin {
                        return true;
                    }
                }
            }
        }
        for (pts, hw) in &self.open_waters {
            for i in 1..pts.len() {
                if pt_seg_dist(x, z, pts[i - 1][0], pts[i - 1][1], pts[i][0], pts[i][1]) < *hw + quay_margin {
                    return true;
                }
            }
        }
        false
    }

    /// Closest point on ANY road, service alley, or pedestrian pavement centerline (plus distance).
    pub fn nearest_corridor_point(&self, x: f32, z: f32) -> Option<([f32; 2], f32, bool)> {
        let mut best: Option<([f32; 2], f32, bool)> = None;
        for r in &self.roads {
            for i in 1..r.pts.len() {
                let a = r.pts[i - 1];
                let b = r.pts[i];
                let dx = b[0] - a[0];
                let dz = b[1] - a[1];
                let l2 = dx * dx + dz * dz;
                let t = if l2 > 1e-6 {
                    (((x - a[0]) * dx + (z - a[1]) * dz) / l2).clamp(0.0, 1.0)
                } else {
                    0.0
                };
                let px = a[0] + dx * t;
                let pz = a[1] + dz * t;
                let d = (x - px).hypot(z - pz);
                if best.map(|(_, bd, _)| d < bd).unwrap_or(true) {
                    best = Some(([px, pz], d, r.is_pavement));
                }
            }
        }
        best
    }

    /// Closest exterior building corner within `max_r` metres (for clean Tiny Glade corner snapping!).
    pub fn nearest_bldg_corner(&self, x: f32, z: f32, max_r: f32) -> Option<[f32; 2]> {
        let mut best: Option<([f32; 2], f32)> = None;
        for b in &self.buildings {
            for &c in &b.corners {
                let d = (x - c[0]).hypot(z - c[1]);
                if d <= max_r && best.map(|(_, bd)| d < bd).unwrap_or(true) {
                    best = Some((c, d));
                }
            }
        }
        best.map(|(p, _)| p)
    }
}
