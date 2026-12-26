use crate::catalogue::CELL_SIZE;
use crate::model::{Scene, TerrainNode};
use crate::road_solver::{point_in_poly, pt_seg_dist, RoadNetwork};
use crate::wfc_solver::{local_to_world_xf, world_to_local_xf, SolvedBuilding};

/// Fast bilinear-cached 3D terrain topology field combining:
/// 1. Map-aware macro hillside relief (water-level quay climbing gently inland, or undulating town crest)
/// 2. Open-space tactical micro-topography (grassy bumps, earth berms, and drainage swale divots)
///    smoothly attenuated to 0 under roads, sidewalks, water, buildings, and paved lots
/// 3. Interactive user-sculpted hills, divots, and plateaus (`Scene.terrain_nodes`)
#[derive(Debug, Clone)]
pub struct TerrainField {
    pub x0: f32,
    pub z0: f32,
    pub step: f32,
    pub nx: usize,
    pub nz: usize,
    /// Smooth hillside elevation safe for roads, sidewalks, lots, and building datums
    pub macro_grid: Vec<f32>,
    /// C-infinity bridge-aware roadbed surface (matches dry land +0.10m, arches smoothly over water bridges!)
    pub road_grid: Vec<f32>,
    /// Micro bump (+mound/berm) & divot (-hollow/swale) delta, zeroed on roads/buildings/water/lots
    pub micro_grid: Vec<f32>,
    /// 0.0 inside water basin, 1.0 on dry land (smoothly feathered across quay/shoreline)
    pub land_mask: Vec<f32>,
    /// True if map has a southern harbour/waterfront basin
    pub has_south_water: bool,
    pub water_north_z: f32,
    pub map_x0: f32,
    pub map_x1: f32,
    pub map_z0: f32,
    pub map_z1: f32,
    pub seed: u32,
    pub nodes: Vec<TerrainNode>,
    pub min_elev: f32,
    pub max_elev: f32,
    pub is_flat: bool,
}

impl Default for TerrainField {
    fn default() -> Self {
        let nx = 21usize;
        let nz = 21usize;
        let n = nx * nz;
        Self {
            x0: -120.0,
            z0: -120.0,
            step: 12.0,
            nx,
            nz,
            macro_grid: vec![0.0; n],
            road_grid: vec![0.10; n],
            micro_grid: vec![0.0; n],
            land_mask: vec![1.0; n],
            has_south_water: false,
            water_north_z: 999.0,
            map_x0: -120.0,
            map_x1: 120.0,
            map_z0: -120.0,
            map_z1: 120.0,
            seed: 0,
            nodes: Vec::new(),
            min_elev: 0.0,
            max_elev: 0.0,
            is_flat: true,
        }
    }
}

#[inline]
fn hash2f(ix: i32, iz: i32, seed: u32) -> f32 {
    let mut x = (ix.wrapping_mul(374761393) as u32)
        ^ (iz.wrapping_mul(668265263) as u32)
        ^ seed.wrapping_mul(2246822519);
    x = (x ^ (x >> 13)).wrapping_mul(1274126177);
    x ^= x >> 16;
    (x & 0x00ff_ffff) as f32 / 16777216.0
}

#[inline]
fn smooth_noise(x: f32, z: f32, seed: u32) -> f32 {
    let ix = x.floor() as i32;
    let iz = z.floor() as i32;
    let fx = x - ix as f32;
    let fz = z - iz as f32;
    let ux = fx * fx * (3.0 - 2.0 * fx);
    let uz = fz * fz * (3.0 - 2.0 * fz);
    let a = hash2f(ix, iz, seed);
    let b = hash2f(ix + 1, iz, seed);
    let c = hash2f(ix, iz + 1, seed);
    let d = hash2f(ix + 1, iz + 1, seed);
    let ab = a + (b - a) * ux;
    let cd = c + (d - c) * ux;
    ab + (cd - ab) * uz
}

#[inline]
fn fbm2(x: f32, z: f32, seed: u32) -> f32 {
    let n1 = smooth_noise(x, z, seed) * 2.0 - 1.0;
    let n2 = smooth_noise(x * 2.07 + 13.4, z * 2.03 - 7.1, seed.wrapping_add(17)) * 2.0 - 1.0;
    let n3 = smooth_noise(x * 4.19 - 5.2, z * 4.11 + 19.3, seed.wrapping_add(43)) * 2.0 - 1.0;
    n1 * 0.62 + n2 * 0.27 + n3 * 0.11
}

#[inline]
fn smoothstep(e0: f32, e1: f32, x: f32) -> f32 {
    let t = ((x - e0) / (e1 - e0).max(1e-5)).clamp(0.0, 1.0);
    t * t * (3.0 - 2.0 * t)
}

impl TerrainField {
    pub fn build(scene: &Scene, net: &RoadNetwork, buildings: &[SolvedBuilding]) -> Self {
        if scene.name=="blackpine" {return crate::blackpine::foundation()}
        if scene.name=="highcross" {return crate::highcross::foundation()}
        // Keep a Blank canvas 100% flat with ZERO contours until roads, buildings, zones, or terrain sculpts exist!
        if buildings.is_empty()
            && net.roads.is_empty()
            && net.closed_zones.is_empty()
            && net.other_open.is_empty()
            && scene.terrain_nodes.is_empty()
        {
            return Self::default();
        }

        // 1. Measure playable map bounds & detect southern harbour / canal water
        let mut x0 = f32::INFINITY;
        let mut x1 = f32::NEG_INFINITY;
        let mut z0 = f32::INFINITY;
        let mut z1 = f32::NEG_INFINITY;
        for b in buildings {
            x0 = x0.min(b.world_bounds.x0);
            x1 = x1.max(b.world_bounds.x1);
            z0 = z0.min(b.world_bounds.z0);
            z1 = z1.max(b.world_bounds.z1);
        }
        for r in &net.roads {
            for p in &r.pts {
                x0 = x0.min(p[0]);
                x1 = x1.max(p[0]);
                z0 = z0.min(p[1]);
                z1 = z1.max(p[1]);
            }
        }
        if !x0.is_finite() {
            x0 = -60.0;
            x1 = 60.0;
            z0 = -60.0;
            z1 = 60.0;
        }

        let water_polys: Vec<&Vec<[f32; 2]>> = net
            .closed_zones
            .iter()
            .filter(|z| z.gt.water && z.pts.len() >= 3)
            .map(|z| &z.pts)
            .collect();
        let mut water_open: Vec<([f32; 2], [f32; 2], f32)> = Vec::new();
        let mut water_north_z = f32::INFINITY;
        let mut widest_south_poly_span = 0.0f32;
        for poly in &water_polys {
            let max_z = poly.iter().map(|p| p[1]).fold(f32::NEG_INFINITY, f32::max);
            let min_z = poly.iter().map(|p| p[1]).fold(f32::INFINITY, f32::min);
            if max_z >= z1 - 15.0 {
                let mut px0 = f32::INFINITY;
                let mut px1 = f32::NEG_INFINITY;
                for p in *poly {
                    if p[1] >= z1 - 24.0 {
                        px0 = px0.min(p[0]);
                        px1 = px1.max(p[0]);
                    }
                }
                if px1 > px0 {
                    let span = px1 - px0;
                    if span > widest_south_poly_span {
                        widest_south_poly_span = span;
                        water_north_z = min_z;
                    }
                }
            }
        }
        for o in &net.other_open {
            if !o.gt.water {
                continue;
            }
            for i in 1..o.pts.len() {
                water_open.push((o.pts[i - 1], o.pts[i], o.half_w));
            }
        }
        // Only treat the distant southern horizon as an open sea basin when a SINGLE continuous
        // waterfront polygon spans >= 58% of the map width (prevents narrow canals or corner inlets
        // from flooding dry land on the opposite side of the south rim!).
        let has_south_water = widest_south_poly_span >= (x1 - x0).max(40.0) * 0.58;
        if !has_south_water {
            water_north_z = z1 + 120.0;
        } else {
            water_north_z = water_north_z.max(z1 + 3.0);
        }

        // Deterministic seed from scene name so each map keeps its distinct topography
        let mut seed: u32 = 0x517c_c1b7;
        for b in scene.name.bytes() {
            seed = seed.wrapping_mul(31).wrapping_add(b as u32);
        }

        let pad = 34.0;
        let gx0 = ((x0 - pad) / 2.0).floor() * 2.0;
        let gz0 = ((z0 - pad) / 2.0).floor() * 2.0;
        let gx1 = ((x1 + pad) / 2.0).ceil() * 2.0;
        let gz1 = ((z1 + pad) / 2.0).ceil() * 2.0;
        let step = 2.0f32;
        let nx = (((gx1 - gx0) / step).round() as usize + 1).clamp(8, 220);
        let nz = (((gz1 - gz0) / step).round() as usize + 1).clamp(8, 220);

        let mut tf = Self {
            x0: gx0,
            z0: gz0,
            step,
            nx,
            nz,
            macro_grid: vec![0.0; nx * nz],
            road_grid: vec![0.10; nx * nz],
            micro_grid: vec![0.0; nx * nz],
            land_mask: vec![1.0; nx * nz],
            has_south_water,
            water_north_z,
            map_x0: x0,
            map_x1: x1,
            map_z0: z0,
            map_z1: z1,
            seed,
            nodes: scene.terrain_nodes.clone(),
            min_elev: f32::INFINITY,
            max_elev: f32::NEG_INFINITY,
            is_flat: false,
        };

        // Pre-collect road segments with bounding boxes for fast grid masking
        struct SegBox {
            ax: f32,
            az: f32,
            bx: f32,
            bz: f32,
            excl_r: f32,
            x0: f32,
            x1: f32,
            z0: f32,
            z1: f32,
        }
        let mut road_segs: Vec<SegBox> = Vec::new();
        for r in &net.roads {
            let excl_r = r.half_w + r.sidewalk_w + 2.4;
            for i in 1..r.pts.len() {
                let a = r.pts[i - 1];
                let b = r.pts[i];
                road_segs.push(SegBox {
                    ax: a[0],
                    az: a[1],
                    bx: b[0],
                    bz: b[1],
                    excl_r,
                    x0: a[0].min(b[0]) - excl_r,
                    x1: a[0].max(b[0]) + excl_r,
                    z0: a[1].min(b[1]) - excl_r,
                    z1: a[1].max(b[1]) + excl_r,
                });
            }
        }

        // Paved lots (carparks, plazas, concrete yards) keep smooth macro grade without bumps/divots!
        struct LotBox<'a> {
            pts: &'a [[f32; 2]],
            x0: f32,
            x1: f32,
            z0: f32,
            z1: f32,
        }
        let mut paved_lots: Vec<LotBox<'_>> = Vec::new();
        for z in &net.closed_zones {
            if z.gt.water || z.pts.len() < 3 {
                continue;
            }
            if matches!(z.gt.lot_kind, Some("carpark") | Some("plaza") | Some("yard")) {
                let (mut lx0, mut lx1, mut lz0, mut lz1) =
                    (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
                for p in &z.pts {
                    lx0 = lx0.min(p[0]);
                    lx1 = lx1.max(p[0]);
                    lz0 = lz0.min(p[1]);
                    lz1 = lz1.max(p[1]);
                }
                paved_lots.push(LotBox {
                    pts: &z.pts,
                    x0: lx0 - 1.5,
                    x1: lx1 + 1.5,
                    z0: lz0 - 1.5,
                    z1: lz1 + 1.5,
                });
            }
        }

        // Set the rails under the wheels, both crane tracks and the loading
        // lane to one engineering grade. Blend back to the neighbouring road
        // outside the apron. The same grid drives feet and rendered geometry.
        let mut pads=Vec::new();
        // The steel return plates are laid on level pads. Reserve the
        // full perimeter, then blend the local grade into the approaches.
        if crate::raids::is_raid(&scene.name){
            for m in scene.markers.iter().filter(|m|m.kind=="extract"){
                pads.push((m.x,m.z,0_f32,4.94,4.94,tf.macro_analytic(m.x,m.z)));
            }
        }
        for m in scene.markers.iter().filter(|m| m.kind=="siding") {
            let (cx,cz,dx,dz)=if m.label==crate::landmarks::freight::TRANSFER {
                (m.x,m.z+2.,20.,8.5)
            } else {
                (m.x,m.z,7.,2.9)
            };
            pads.push((cx,cz,0_f32,dx,dz,tf.macro_analytic(m.x,m.z)));
        }
        for b in buildings.iter().filter(|b| b.spec.landmark==Some("weighbridge")) {
            if let Some(fc)=&b.forecourt {
                let [cx,cz]=local_to_world_xf(&b.xform,fc.cx,fc.cz);
                pads.push((cx,cz,b.xform.angle+fc.theta,fc.cw*0.5+3.,fc.cd*0.5+2.,
                    tf.macro_analytic(cx,cz)));
            }
        }
        // Compute macro elevation, land mask & raw open-ground micro relief mask
        let mut open_mask = vec![1.0f32; nx * nz];

        for iz in 0..nz {
            let wz = gz0 + iz as f32 * step;
            for ix in 0..nx {
                let wx = gx0 + ix as f32 * step;
                let idx = iz * nx + ix;

                // Water check (strictly flat at y = 0.0 water surface, seabed drops smoothly underwater)
                let mut in_water = false;
                let mut water_dist = f32::INFINITY;
                for poly in &water_polys {
                    if point_in_poly(wx, wz, poly) {
                        in_water = true;
                        water_dist = 0.0;
                        break;
                    }
                    for i in 0..poly.len() {
                        let a = poly[i];
                        let b = poly[(i + 1) % poly.len()];
                        water_dist = water_dist.min(pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]));
                    }
                }
                if !in_water {
                    for &(a, b, hw) in &water_open {
                        let d = pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) - hw;
                        if d <= 0.0 {
                            in_water = true;
                            water_dist = 0.0;
                            break;
                        }
                        water_dist = water_dist.min(d);
                    }
                }
                // Only flood the distant out-of-bounds southern horizon strictly SOUTH of playable buildings/roads;
                // inside the playable district, exact `water_polys` / `water_open` cut diagonal docks & rivers cleanly!
                if has_south_water && wz > z1 + 4.5 {
                    in_water = true;
                    water_dist = 0.0;
                }

                let l_mask = if in_water {
                    0.0
                } else {
                    smoothstep(0.0, 4.5, water_dist)
                };
                tf.land_mask[idx] = l_mask;

                // Macro hillside elevation (gentle real-world slope + user terrain nodes)
                let mut base_macro = tf.macro_analytic(wx, wz);
                let mut level=0_f32;
                for &(x,z,heading,dx,dz,grade) in &pads {
                    if (wx-x).abs().max((wz-z).abs())>dx+dz+6. { continue }
                    let (sin,cos)=heading.sin_cos();
                    let u=((wx-x)*cos-(wz-z)*sin).abs()-dx;
                    let v=((wx-x)*sin+(wz-z)*cos).abs()-dz;
                    let weight=1.-smoothstep(0.,5.,u.max(v));
                    base_macro+=(grade-base_macro)*weight;
                    level=level.max(weight);
                }
                tf.macro_grid[idx] = if in_water {
                    -1.45
                } else {
                    base_macro * l_mask.max(0.18)
                };

                // Smooth C-infinity bridge-aware road & bridge deck surface (NEVER plunges into canals!)
                let w_arch = 1.0 - smoothstep(0.0, 14.0, water_dist);
                let dry_road = base_macro + 0.10;
                let bridge_deck = (base_macro + 0.34).max(1.18);
                tf.road_grid[idx] = dry_road * (1.0 - w_arch) + bridge_deck * w_arch;

                // Compute smooth open-ground eligibility mask for bumps & divots
                let mut om = if in_water {
                    0.0
                } else {
                    smoothstep(1.5, 6.0, water_dist)
                };

                if om > 0.01 {
                    // Attenuate around roads, sidewalks & wide junction aprons so micro-bumps NEVER poke through intersections!
                    let mut min_rd = f32::INFINITY;
                    for rs in &road_segs {
                        if wx < rs.x0 || wx > rs.x1 || wz < rs.z0 || wz > rs.z1 {
                            continue;
                        }
                        let d = pt_seg_dist(wx, wz, rs.ax, rs.az, rs.bx, rs.bz) - (rs.excl_r - 2.4);
                        if d < min_rd {
                            min_rd = d;
                        }
                    }
                    for jc in &net.junctions {
                        let d = (wx - jc.x).hypot(wz - jc.z) - (jc.radius + 3.0);
                        if d < min_rd {
                            min_rd = d;
                        }
                        if d < 5.5 && point_in_poly(wx, wz, &jc.apron_pts) {
                            min_rd = -1.0;
                            break;
                        }
                    }
                    if min_rd < 3.6 {
                        om *= smoothstep(0.6, 3.6, min_rd);
                    }
                }

                if om > 0.01 {
                    // Attenuate inside/around buildings & gas station forecourts
                    for b in buildings {
                        let wb = b.world_bounds;
                        if wx < wb.x0 - 4.5 || wx > wb.x1 + 4.5 || wz < wb.z0 - 4.5 || wz > wb.z1 + 4.5 {
                            continue;
                        }
                        let [lx, lz] = world_to_local_xf(&b.xform, wx, wz);
                        let mut hit = false;
                        for c in &b.cells {
                            let cx = (c.gx as f32 + 0.5) * CELL_SIZE;
                            let cz = (c.gz as f32 + 0.5) * CELL_SIZE;
                            if (lx - cx).abs() <= CELL_SIZE * 0.5 + 1.8
                                && (lz - cz).abs() <= CELL_SIZE * 0.5 + 1.8
                            {
                                hit = true;
                                break;
                            }
                        }
                        if !hit {
                            if let Some(fc) = &b.forecourt {
                                if (lx - fc.cx).abs() <= fc.cw * 0.5 + 3.2
                                    && (lz - fc.cz).abs() <= fc.cd * 0.5 + 3.2
                                {
                                    hit = true;
                                }
                            }
                        }
                        if hit {
                            om = 0.0;
                            break;
                        }
                    }
                }

                if om > 0.01 {
                    // Attenuate inside paved car parks, yards & plazas
                    for pl in &paved_lots {
                        if wx < pl.x0 || wx > pl.x1 || wz < pl.z0 || wz > pl.z1 {
                            continue;
                        }
                        if point_in_poly(wx, wz, pl.pts) {
                            om = 0.0;
                            break;
                        }
                    }
                }

                open_mask[idx] = om*(1.-level);
            }
        }

        // Two fast separable 3x3 blur passes on open_mask so bumps/divots blend like natural earth embankments!
        let mut tmp = vec![0.0f32; nx * nz];
        for _ in 0..2 {
            for iz in 0..nz {
                for ix in 0..nx {
                    let mut sum = 0.0f32;
                    let mut wsum = 0.0f32;
                    for dz in -1i32..=1 {
                        let jz = (iz as i32 + dz).clamp(0, nz as i32 - 1) as usize;
                        for dx in -1i32..=1 {
                            let jx = (ix as i32 + dx).clamp(0, nx as i32 - 1) as usize;
                            let wt = if dx == 0 && dz == 0 { 4.0 } else if dx == 0 || dz == 0 { 2.0 } else { 1.0 };
                            sum += open_mask[jz * nx + jx] * wt;
                            wsum += wt;
                        }
                    }
                    tmp[iz * nx + ix] = sum / wsum;
                }
            }
            std::mem::swap(&mut open_mask, &mut tmp);
        }

        // Four separable 3x3 Gaussian blur passes on `road_grid` so EVERY bridge approach & arch is 100% C-infinity smooth!
        let mut rtmp = vec![0.0f32; nx * nz];
        for _ in 0..4 {
            for iz in 0..nz {
                for ix in 0..nx {
                    let mut sum = 0.0f32;
                    let mut wsum = 0.0f32;
                    for dz in -1i32..=1 {
                        let jz = (iz as i32 + dz).clamp(0, nz as i32 - 1) as usize;
                        for dx in -1i32..=1 {
                            let jx = (ix as i32 + dx).clamp(0, nx as i32 - 1) as usize;
                            let wt = if dx == 0 && dz == 0 { 4.0 } else if dx == 0 || dz == 0 { 2.0 } else { 1.0 };
                            sum += tf.road_grid[jz * nx + jx] * wt;
                            wsum += wt;
                        }
                    }
                    let mut v = sum / wsum;
                    if tf.land_mask[iz * nx + ix] < 0.25 {
                        v = v.max(1.12);
                    }
                    rtmp[iz * nx + ix] = v;
                }
            }
            std::mem::swap(&mut tf.road_grid, &mut rtmp);
        }

        // Populate micro bump/berm (+0.35..+1.25m) & divot/swale (-0.30..-0.75m) field in open pockets!
        for iz in 0..nz {
            let wz = gz0 + iz as f32 * step;
            for ix in 0..nx {
                let wx = gx0 + ix as f32 * step;
                let idx = iz * nx + ix;
                let om = open_mask[idx];
                if om > 0.01 {
                    // Broad grassy knolls & berms (~15-22m wavelength) + sharper tactical bumps/divots (~8-12m)
                    let knoll = fbm2(wx * 0.058 + 3.1, wz * 0.058 - 4.7, seed ^ 0x1357);
                    let divot_field = smooth_noise(wx * 0.095 - 11.2, wz * 0.095 + 6.4, seed ^ 0x2468);
                    // Carve crisp shallow drainage swales / tactical hollows where divot_field dips low
                    let divot = if divot_field < 0.30 {
                        -((0.30 - divot_field) / 0.30).powf(1.4) * 0.85
                    } else if divot_field > 0.72 {
                        ((divot_field - 0.72) / 0.28).powf(1.3) * 0.95
                    } else {
                        0.0
                    };
                    let micro = (knoll * 0.78 + divot) * om;
                    tf.micro_grid[idx] = micro;
                }
                let h = tf.macro_grid[idx] + tf.micro_grid[idx];
                if tf.land_mask[idx] > 0.5 {
                    tf.min_elev = tf.min_elev.min(h);
                    tf.max_elev = tf.max_elev.max(h);
                }
            }
        }
        if !tf.min_elev.is_finite() {
            tf.min_elev = 0.0;
            tf.max_elev = 0.0;
        }
        tf
    }

    /// Smooth analytic macro hillside function (used inside the baked grid AND seamlessly beyond it!)
    pub fn macro_analytic(&self, x: f32, z: f32) -> f32 {
        if self.is_flat {
            return 0.0;
        }
        let mut h = if self.has_south_water {
            // Waterfront coastal town (e.g. Wherry Quay):
            // Quay deck starts ~+0.55m near the harbour water and climbs steadily northward up the Ipswich hill!
            let dist_inland = (self.water_north_z - z).max(0.0);
            let north_climb = smoothstep(2.0, 155.0, dist_inland) * 4.25;
            // Subtle west/east spurs framing the central Fore St / Star Ln valley
            let valley_swale = ((x * 0.022).cos() * -0.55 + (x * 0.015 + z * 0.012).sin() * 0.55)
                * smoothstep(8.0, 40.0, dist_inland);
            let rolling = fbm2(x * 0.014, z * 0.014, self.seed) * 0.72 * smoothstep(6.0, 32.0, dist_inland);
            0.52 + north_climb + valley_swale + rolling
        } else {
            // Inland town crest (e.g. Tower Ramparts / Demo Town):
            // Raised northern ramparts (+3.8m) gently falling toward southern valley & eastern/western hollows
            let span_z = (self.map_z1 - self.map_z0).max(50.0);
            let t_north = ((self.map_z1 - z) / span_z).clamp(-0.2, 1.3);
            let ridge = t_north * 2.95;
            let spurs = ((x * 0.024).sin() * 0.75 + (z * 0.026).cos() * 0.55) * 0.75;
            let rolling = fbm2(x * 0.016 + 2.0, z * 0.016 - 1.5, self.seed) * 0.85;
            0.70 + ridge + spurs + rolling
        };

        // Apply interactive user-painted hills, divots & plateaus!
        for n in &self.nodes {
            let r = n.radius.max(2.0);
            let d = (x - n.x).hypot(z - n.z);
            if d >= r {
                continue;
            }
            let u = 1.0 - d / r;
            let falloff = match n.kind.as_str() {
                "plateau" => smoothstep(0.0, 0.55, u),
                _ => u * u * (3.0 - 2.0 * u),
            };
            let sign = if n.kind == "divot" { -1.0 } else { 1.0 };
            h += sign * n.height.abs() * falloff;
        }
        h.clamp(-2.5, 14.0)
    }

    #[inline]
    fn sample_grid(&self, grid: &[f32], x: f32, z: f32) -> Option<f32> {
        let fx = (x - self.x0) / self.step;
        let fz = (z - self.z0) / self.step;
        if fx < 0.0 || fz < 0.0 || fx >= (self.nx - 1) as f32 || fz >= (self.nz - 1) as f32 {
            return None;
        }
        let ix = fx as usize;
        let iz = fz as usize;
        let tx = fx - ix as f32;
        let tz = fz - iz as f32;
        let i00 = iz * self.nx + ix;
        let i10 = i00 + 1;
        let i01 = i00 + self.nx;
        let i11 = i01 + 1;
        let a = grid[i00] + (grid[i10] - grid[i00]) * tx;
        let b = grid[i01] + (grid[i11] - grid[i01]) * tx;
        Some(a + (b - a) * tz)
    }

    /// A hard quay keeps the dry-land grade right up to its retaining face.
    /// The seabed mask belongs to the soil, never to a piled deck.
    pub fn deck_height(&self,x:f32,z:f32)->f32 {
        // Keep the piled rim above the water. Inland pads must follow the
        // surrounding streets or the slab can bury a gate by half a metre.
        let land=self.sample_grid(&self.land_mask,x,z).unwrap_or(1.);
        self.macro_analytic(x,z).max(0.88-0.60*smoothstep(0.,1.,land))
    }

    /// Use the same slab height for the visible surface, feet and exported
    /// ground. Bound the paving offset even in a district with hundreds of lots.
    pub fn lot_height(&self,zone:&crate::road_solver::ClosedZone,x:f32,z:f32)->f32 {
        match zone.gt.id {
            "water_canal"=>0.008,
            "dock_apron"=>self.deck_height(x,z)+0.085,
            "grass_garden"=>self.height(x,z)+0.055,
            _=>self.macro_height(x,z)+0.085,
        }
    }
    pub fn surface(&self,net:&RoadNetwork,x:f32,z:f32)->f32 {
        net.closed_zones.iter().filter(|z0|!z0.gt.water && z0.pts.len()>=3 && point_in_poly(x,z,&z0.pts))
            .map(|lot|self.lot_height(lot,x,z)).fold(self.height(x,z),f32::max)
    }

    /// Smooth macro terrain height (used by car parks, lots, and building foundations)
    #[inline]
    pub fn macro_height(&self, x: f32, z: f32) -> f32 {
        if let Some(h) = self.sample_grid(&self.macro_grid, x, z) {
            return h;
        }
        if self.has_south_water && z > self.water_north_z {
            return -1.45;
        }
        self.macro_analytic(x, z)
    }

    /// Silky-smooth C-infinity road & canal-bridge deck datum (zero cliffs, zero dips, zero sawtooth steps!)
    #[inline]
    pub fn road_height(&self, x: f32, z: f32) -> f32 {
        if let Some(h) = self.sample_grid(&self.road_grid, x, z) {
            return h;
        }
        self.macro_analytic(x, z) + 0.10
    }

    /// Full 3D terrain elevation including open-space bumps, berms, and tactical divots
    #[inline]
    pub fn height(&self, x: f32, z: f32) -> f32 {
        if let (Some(mh), Some(mi)) = (
            self.sample_grid(&self.macro_grid, x, z),
            self.sample_grid(&self.micro_grid, x, z),
        ) {
            return mh + mi;
        }
        self.macro_height(x, z)
    }

    /// Micro bump/divot delta at `(x, z)` (> 0 on mound/berm, < 0 in divot/swale)
    #[inline]
    pub fn micro_delta(&self, x: f32, z: f32) -> f32 {
        self.sample_grid(&self.micro_grid, x, z).unwrap_or(0.0)
    }

    #[inline]
    pub fn is_underwater(&self, x: f32, z: f32) -> bool {
        self.sample_grid(&self.land_mask, x, z)
            .map(|m| m < 0.25)
            .unwrap_or(self.has_south_water && z > self.water_north_z)
    }

    /// Analytical surface normal via central differences
    #[inline]
    pub fn normal(&self, x: f32, z: f32) -> [f32; 3] {
        let e = 1.25f32;
        let hx = self.height(x + e, z) - self.height(x - e, z);
        let hz = self.height(x, z + e) - self.height(x, z - e);
        let nx = -hx;
        let ny = 2.0 * e;
        let nz = -hz;
        let l = (nx * nx + ny * ny + nz * nz).sqrt().max(1e-5);
        [nx / l, ny / l, nz / l]
    }

    /// Compute the architectural datum elevation (`base_y`) and lowest corner (`min_y`)
    /// for placing a level-floor building onto sloped terrain without clipping dirt uphill
    /// or floating downhill!
    pub fn building_foundation_range(&self, b: &SolvedBuilding) -> (f32, f32) {
        let mut h_min = f32::INFINITY;
        let mut h_max = f32::NEG_INFINITY;
        for c in &b.cells {
            let x0 = c.gx as f32 * CELL_SIZE;
            let z0 = c.gz as f32 * CELL_SIZE;
            for [lx, lz] in [
                [x0, z0],
                [x0 + CELL_SIZE, z0],
                [x0 + CELL_SIZE, z0 + CELL_SIZE],
                [x0, z0 + CELL_SIZE],
            ] {
                let [wx, wz] = local_to_world_xf(&b.xform, lx, lz);
                let h = self.macro_height(wx, wz);
                h_min = h_min.min(h);
                h_max = h_max.max(h);
            }
        }
        if !h_min.is_finite() {
            return (0.0, 0.0);
        }
        // Set floor datum slightly above highest uphill terrain corner so ground floor stays 100% dry;
        // downhill overhang gets an authentic stone plinth, basement vents & entrance stairs!
        let base_y = (h_max + 0.06).max(0.10);
        (base_y, h_min)
    }

    /// Fast Marching-Squares 2D topographic contour line extractor for the 2D CAD view!
    /// Returns `(ax, az, bx, bz, is_major)` segments at every `interval` metres.
    pub fn extract_contours(&self, interval: f32) -> Vec<([f32; 2], [f32; 2], bool)> {
        let mut out = Vec::new();
        if self.nx < 2 || self.nz < 2 || interval <= 0.05 {
            return out;
        }
        let level_min = (self.min_elev / interval).floor() as i32;
        let level_max = (self.max_elev / interval).ceil() as i32;
        // Sample every 2nd grid cell (4m resolution) for crisp, silky-fast 2D contour lines!
        let stride = 2usize;
        for iz in (0..(self.nz - stride)).step_by(stride) {
            let z0 = self.z0 + iz as f32 * self.step;
            let z1 = z0 + stride as f32 * self.step;
            for ix in (0..(self.nx - stride)).step_by(stride) {
                let i00 = iz * self.nx + ix;
                let i10 = i00 + stride;
                let i01 = (iz + stride) * self.nx + ix;
                let i11 = i01 + stride;
                if self.land_mask[i00] < 0.45
                    || self.land_mask[i10] < 0.45
                    || self.land_mask[i01] < 0.45
                    || self.land_mask[i11] < 0.45
                {
                    continue;
                }
                let h00 = self.macro_grid[i00] + self.micro_grid[i00];
                let h10 = self.macro_grid[i10] + self.micro_grid[i10];
                let h11 = self.macro_grid[i11] + self.micro_grid[i11];
                let h01 = self.macro_grid[i01] + self.micro_grid[i01];
                let cmin = h00.min(h10).min(h11).min(h01);
                let cmax = h00.max(h10).max(h11).max(h01);
                let l0 = ((cmin / interval).ceil() as i32).max(level_min);
                let l1 = ((cmax / interval).floor() as i32).min(level_max);
                if l0 > l1 {
                    continue;
                }
                let x0 = self.x0 + ix as f32 * self.step;
                let x1 = x0 + stride as f32 * self.step;
                let corners = [[x0, z0], [x1, z0], [x1, z1], [x0, z1]];
                let vals = [h00, h10, h11, h01];
                for lvl in l0..=l1 {
                    let iso = lvl as f32 * interval;
                    let is_major = (lvl % 2) == 0;
                    let mut pts = [[0.0f32; 2]; 4];
                    let mut n_pts = 0usize;
                    for e in 0..4 {
                        let a = e;
                        let b = (e + 1) % 4;
                        let va = vals[a] - iso;
                        let vb = vals[b] - iso;
                        if (va >= 0.0 && vb < 0.0) || (va < 0.0 && vb >= 0.0) {
                            let t = va / (va - vb);
                            pts[n_pts] = [
                                corners[a][0] + (corners[b][0] - corners[a][0]) * t,
                                corners[a][1] + (corners[b][1] - corners[a][1]) * t,
                            ];
                            n_pts += 1;
                        }
                    }
                    if n_pts >= 2 {
                        out.push((pts[0], pts[1], is_major));
                    }
                    if n_pts == 4 {
                        out.push((pts[2], pts[3], is_major));
                    }
                }
            }
        }
        out
    }
}
