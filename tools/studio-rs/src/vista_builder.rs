use crate::catalogue::{palette, tint};
use crate::mesh_builder::{Frame, MeshStream};
use crate::wfc_solver::{hash_int as hash_u, SolvedScene};
use crate::road_solver::{point_in_poly, pt_seg_dist};
use std::f32::consts::PI;

#[path = "vista_builder/outskirts.rs"]
mod outskirts;
pub use outskirts::build_outskirts;

/// Never use this layer for an actor, interactive prop or playable building.
pub const DISTANT: f32 = 5.;

fn street_bounds(solved: &SolvedScene) -> [f32; 4] {
    let (mut px0, mut pz0, mut px1, mut pz1) = (f32::INFINITY, f32::INFINITY, f32::NEG_INFINITY, f32::NEG_INFINITY);
    for b in &solved.buildings {
        px0 = px0.min(b.world_bounds.x0);
        pz0 = pz0.min(b.world_bounds.z0);
        px1 = px1.max(b.world_bounds.x1);
        pz1 = pz1.max(b.world_bounds.z1);
    }
    for r in &solved.road_network.roads {
        for p in &r.pts {
            px0 = px0.min(p[0]);
            pz0 = pz0.min(p[1]);
            px1 = px1.max(p[0]);
            pz1 = pz1.max(p[1]);
        }
    }
    if !px0.is_finite() {
        px0 = -40.0;
        pz0 = -40.0;
        px1 = 40.0;
        pz1 = 40.0;
    }
    [px0,pz0,px1,pz1]
}

/// The natural ends of the streets and parcels define the playable wall.
/// A river can extend far beyond it and a dock can face any direction.
pub fn perimeter(solved: &SolvedScene) -> [f32;4] {
    if solved.blackpine {return crate::blackpine::plan().bounds}
    if solved.highcross {return crate::highcross::BOUNDS}
    let [px0,pz0,px1,pz1]=street_bounds(solved);
    let bx0 = (px0 - 11.0).clamp(-195.0, -30.0);
    let bx1 = (px1 + 11.0).clamp(30.0, 195.0);
    let bz0 = (pz0 - 11.0).clamp(-350.0, -30.0);
    let bz1 = (pz1 + 11.0).clamp(30.0, 350.0);

    [bx0,bz0,bx1,bz1]
}

fn draw_watchtower(s: &mut MeshStream, x: f32, y: f32, z: f32, yaw: f32) {
    let f = Frame::new(x, y, z, yaw, 1.0);
    // Deep foundation piers + 4 concrete trestle legs + cross-bracing
    for sx in [-1.15f32, 1.15] {
        for sz in [-1.15f32, 1.15] {
            f.box3(s, sx, -1.6, sz, 0.34, 7.8, 0.34, palette::SMOKE, 55.0);
        }
    }
    f.box3(s, 0.0, 2.8, 0.0, 2.6, 0.24, 2.6, palette::IRON, 3.0);
    // Armoured guardhouse booth + dark lookout slit + roof + red perimeter strobe!
    f.box3(s, 0.0, 6.0, 0.0, 3.4, 0.35, 3.4, palette::SMOKE, 55.0);
    f.box3(s, 0.0, 6.35, 0.0, 3.0, 1.15, 3.0, palette::ZINC, 55.0);
    f.box3(s, 0.0, 7.50, 0.0, 3.08, 0.85, 3.08, palette::GLASS, 59.0);
    f.box3(s, 0.0, 8.35, 0.0, 3.5, 0.32, 3.5, palette::TAR, 13.0);
    f.cyl(s, 0.0, 8.67, 0.0, 0.12, 1.8, palette::IRON, 3.0, 6, 0.08, 1.0);
    f.box3(s, 0.0, 10.45, 0.0, 0.32, 0.32, 0.32, palette::ROSE, 74.0);
    // Downward perimeter floodlight
    f.box3(s, 0.0, 6.1, 1.75, 0.55, 0.28, 0.22, palette::GOLD, 74.0);
}

fn draw_smokestack(s: &mut MeshStream, x: f32, y: f32, z: f32, h: f32) {
    let f = Frame::new(x, y, z, 0.0, 1.0);
    f.box3(s, 0.0, -2.2, 0.0, 5.2, 6.7, 5.2, palette::CLAY, 58.0);
    f.cyl(s, 0.0, 4.5, 0.0, 1.85, h, palette::CLAY, 58.0, 10, 0.95, 1.0);
    f.cyl(s, 0.0, 4.5 + h - 2.2, 0.0, 1.12, 1.1, palette::CHALK, 13.0, 10, 1.08, 1.0);
    f.cyl(s, 0.0, 4.5 + h - 0.6, 0.0, 1.05, 0.65, palette::ROSE, 74.0, 10, 1.05, 1.0);
}

fn draw_tank_farm(s: &mut MeshStream, cx: f32, y: f32, cz: f32, seed: u32) {
    // OMEX Ipswich-inspired cylindrical oil/chemical storage tank farm!
    let f = Frame::new(cx, y, cz, 0.0, 1.0);
    f.box3(s, 0.0, -2.2, 0.0, 52.0, 2.32, 36.0, [0.24, 0.26, 0.30], 55.0);
    // Low concrete containment bund wall
    f.box3(s, 0.0, 0.0, -18.0, 52.0, 1.6, 0.5, palette::SMOKE, 55.0);
    f.box3(s, 0.0, 0.0, 18.0, 52.0, 1.6, 0.5, palette::SMOKE, 55.0);
    f.box3(s, -26.0, 0.0, 0.0, 0.5, 1.6, 36.0, palette::SMOKE, 55.0);
    f.box3(s, 26.0, 0.0, 0.0, 0.5, 1.6, 36.0, palette::SMOKE, 55.0);
    let tanks = [
        (-16.0, -8.5, 6.8, 10.5),
        (0.0, -8.5, 7.6, 12.0),
        (16.0, -8.5, 6.2, 9.8),
        (-14.0, 8.0, 5.8, 9.5),
        (2.0, 8.5, 6.6, 11.2),
        (16.5, 8.0, 5.2, 8.8),
    ];
    for (i, &(tx, tz, r, h)) in tanks.iter().enumerate() {
        let col = if (i + seed as usize) % 2 == 0 { palette::CHALK } else { palette::ZINC };
        f.cyl(s, tx, 0.12, tz, r, h, tint(col, 0.86), 55.0, 14, r, 1.0);
        f.cyl(s, tx, 0.12 + h, tz, r * 0.96, 1.1, tint(palette::SMOKE, 0.9), 13.0, 14, r * 0.22, 1.0);
        // Red top hazard band
        f.cyl(s, tx, 0.12 + h - 0.85, tz, r + 0.08, 0.45, palette::OXIDE, 13.0, 14, r + 0.08, 1.0);
    }
}

fn draw_power_pylon(s: &mut MeshStream, x: f32, y: f32, z: f32, yaw: f32) {
    let f = Frame::new(x, y, z, yaw, 1.0);
    // 4 tapered steel tower legs extending underground into distant slopes
    for sx in [-1.0f32, 1.0] {
        for sz in [-1.0f32, 1.0] {
            f.box3(s, sx * 2.2, -2.5, sz * 2.2, 0.32, 14.5, 0.32, palette::SLATE, 3.0);
            f.box3(s, sx * 1.4, 12.0, sz * 1.4, 0.26, 12.0, 0.26, palette::SLATE, 3.0);
            f.box3(s, sx * 0.75, 24.0, sz * 0.75, 0.22, 10.0, 0.22, palette::SLATE, 3.0);
        }
    }
    // Cross-arms for high-voltage lines
    for &(y, span) in &[(16.0f32, 13.5f32), (24.0, 15.0), (31.0, 11.5)] {
        f.box3(s, 0.0, y, 0.0, span, 0.55, 0.7, palette::IRON, 3.0);
        for sx in [-span * 0.48, span * 0.48] {
            f.cyl(s, sx, y - 1.1, 0.0, 0.16, 1.1, palette::CHALK, 13.0, 6, 0.16, 1.0);
        }
    }
    f.box3(s, 0.0, 34.2, 0.0, 0.38, 0.38, 0.38, palette::ROSE, 74.0);
}

fn draw_dock_crane_at(s: &mut MeshStream, x: f32, y: f32, z: f32, yaw: f32, tone: [f32; 3]) {
    // Iconic towering harbour lattice gantry crane (Stothert & Pitt / port silhouette!)
    let f = Frame::new(x, y, z, yaw, 1.0);
    // Steel rail sleepers + portal rail bogies & 4 towering gantry legs
    for sx in [-4.5f32, 4.5] {
        f.box3(s, sx, -0.6, 0.0, 1.5, 2.0, 12.5, palette::TAR, 3.0);
        for sz in [-4.8f32, 4.8] {
            f.box3(s, sx, 1.4, sz, 0.85, 16.0, 0.85, tone, 3.0);
        }
    }
    // Portal cross-girders + machinery deck
    f.box3(s, 0.0, 14.5, -4.8, 10.2, 1.4, 1.1, tone, 3.0);
    f.box3(s, 0.0, 14.5, 4.8, 10.2, 1.4, 1.1, tone, 3.0);
    f.box3(s, -4.5, 14.5, 0.0, 1.1, 1.4, 10.8, tone, 3.0);
    f.box3(s, 4.5, 14.5, 0.0, 1.1, 1.4, 10.8, tone, 3.0);
    f.box3(s, 0.0, 16.0, 0.0, 9.2, 1.2, 9.2, palette::SLATE, 3.0);
    // Upper lattice crane tower (17m -> 37m!)
    for sx in [-2.6f32, 2.6] {
        for sz in [-2.6f32, 2.6] {
            f.box3(s, sx, 17.2, sz, 0.62, 19.5, 0.62, tone, 3.0);
        }
    }
    for y in [22.0f32, 28.0, 34.0] {
        f.box3(s, 0.0, y, -2.6, 5.8, 0.45, 0.45, tone, 3.0);
        f.box3(s, 0.0, y, 2.6, 5.8, 0.45, 0.45, tone, 3.0);
        f.box3(s, -2.6, y, 0.0, 0.45, 0.45, 5.8, tone, 3.0);
        f.box3(s, 2.6, y, 0.0, 0.45, 0.45, 5.8, tone, 3.0);
    }
    // Glowing operator cabin overlooking the water!
    f.box3(s, 0.0, 21.5, -4.2, 3.4, 2.8, 3.0, palette::CHALK, 13.0);
    f.box3(s, 0.0, 22.1, -5.75, 2.8, 1.5, 0.12, palette::GOLD, 74.0);
    // Massive cantilevered horizontal / angled crane boom extending 28m OUT over the water (-Z) + counterweight (+Z)!
    f.box3(s, 0.0, 28.5, -8.5, 2.6, 1.6, 44.0, tone, 3.0);
    f.box3(s, 0.0, 27.6, -24.0, 2.2, 0.9, 3.2, palette::GOLD, 13.0); // hoist trolley
    f.box3(s, 0.0, 14.0, -24.0, 0.12, 13.6, 0.12, palette::TAR, 3.0); // hoist cable
    f.box3(s, 0.0, 13.2, -24.0, 2.6, 0.7, 5.5, palette::GOLD, 13.0); // container spreader bar
    f.box3(s, 0.0, 27.0, 12.0, 4.6, 3.2, 4.4, palette::SMOKE, 55.0); // concrete counterweight
    // Stay cables and open truss panels read against the sky from the quay.
    for sign in [-1.,1.] {
        let jib=f.local(sign*0.98,0.,0.,PI*0.5,1.);
        for end in [-12.2,12.3,28.7] {
            crate::landmarks::bar(s,jib,[0.,37.2],[end,29.8],0.17,0.17,palette::SLATE);
        }
        let web=f.local(0.,0.,sign*2.6,0.,1.);
        for i in 0..4{
            let h=17.2+i as f32*4.76;
            let side=if i%2==0{2.6}else{-2.6};
            crate::landmarks::bar(s,web,[side,h],[-side,h+4.76],0.22,0.22,tone);
        }
    }
    f.box3(s, 0.0, 36.5, 0.0, 4.8, 1.2, 4.8, tone, 3.0);
    f.box3(s, 0.0, 37.8, 0.0, 0.55, 0.65, 0.55, palette::ROSE, 74.0); // red aviation beacon!
}

fn draw_boat(s: &mut MeshStream, x: f32, z: f32, yaw: f32, kind: u32) {
    let f = Frame::new(x, 0.0, z, yaw, 1.0);
    match kind {
        0 => {
            // Fishing Trawler / Harbour Workboat (14m!)
            f.box3(s, 0.0, 0.05, 0.0, 4.2, 1.45, 13.2, palette::OCEAN, 13.0);
            f.box3(s, 0.0, 0.05, 7.2, 2.8, 1.55, 2.6, palette::OCEAN, 13.0); // bow
            f.box3(s, 0.0, 1.48, 0.0, 3.8, 0.14, 12.8, palette::WOOD, 57.0); // timber deck
            f.box3(s, 0.0, 1.62, -2.4, 2.9, 2.35, 3.8, palette::CHALK, 13.0); // wheelhouse
            f.box3(s, 0.0, 2.75, -0.45, 2.4, 0.85, 0.10, palette::GOLD, 74.0); // warm lit bridge window
            f.box3(s, 0.0, 3.97, -2.4, 3.1, 0.18, 4.0, palette::OXIDE, 13.0);
            f.cyl(s, 0.0, 4.15, -1.8, 0.10, 4.8, palette::ZINC, 3.0, 6, 0.06, 1.0); // mast
            f.box3(s, 0.0, 8.95, -1.8, 0.22, 0.22, 0.22, palette::GOLD, 74.0);
            f.box3(s, -1.55, 3.2, -2.2, 0.18, 0.18, 0.18, palette::ROSE, 74.0); // port nav light
            f.box3(s, 1.55, 3.2, -2.2, 0.18, 0.18, 0.18, palette::MINT, 74.0); // stbd nav light
        }
        1 => {
            // Coastal Cargo Freighter / Container Barge (36m!)
            f.box3(s, 0.0, 0.05, 0.0, 9.2, 2.8, 34.0, palette::OXIDE, 56.0);
            f.box3(s, 0.0, 0.05, 18.8, 6.2, 3.0, 5.2, palette::OXIDE, 56.0);
            f.box3(s, 0.0, 2.85, 0.0, 8.6, 0.20, 33.2, palette::SLATE, 3.0);
            // Deck shipping containers
            let ccols = [palette::BRINE, palette::GOLD, palette::OCEAN, palette::CLAY];
            for (ci, &cz) in [-3.5f32, 4.0, 11.2].iter().enumerate() {
                f.box3(s, -1.9, 3.05, cz, 2.8, 2.6, 6.2, ccols[ci % ccols.len()], 56.0);
                f.box3(s, 1.9, 3.05, cz, 2.8, 2.6, 6.2, ccols[(ci + 2) % ccols.len()], 56.0);
                if ci < 2 {
                    f.box3(s, 0.0, 5.65, cz, 2.8, 2.6, 6.2, ccols[(ci + 1) % ccols.len()], 56.0);
                }
            }
            // Aft white bridge superstructure + funnel!
            f.box3(s, 0.0, 3.05, -12.8, 7.6, 6.8, 6.4, palette::CHALK, 13.0);
            f.box3(s, 0.0, 8.2, -9.55, 6.4, 1.1, 0.14, palette::GOLD, 74.0);
            f.cyl(s, 0.0, 9.85, -14.0, 1.15, 3.8, palette::OXIDE, 13.0, 10, 0.95, 1.0);
            f.box3(s, 0.0, 13.8, -12.5, 0.35, 0.35, 0.35, palette::ROSE, 74.0);
        }
        _ => {
            // Marina Cruiser / Sailboat (9.5m!)
            f.box3(s, 0.0, 0.05, 0.0, 2.7, 0.95, 8.6, palette::CHALK, 13.0);
            f.box3(s, 0.0, 0.05, 5.0, 1.6, 1.02, 2.0, palette::CHALK, 13.0);
            f.box3(s, 0.0, 1.0, -0.8, 2.1, 1.05, 3.6, palette::CREAM, 13.0);
            f.box3(s, 0.0, 1.4, 1.05, 1.6, 0.45, 0.08, palette::BLUE, 74.0);
            f.cyl(s, 0.0, 2.05, 0.6, 0.07, 7.8, palette::ZINC, 3.0, 6, 0.04, 1.0); // sailboat mast
        }
    }
}

fn draw_shipping_container_stack_at(s: &mut MeshStream, cx: f32, y: f32, cz: f32, yaw: f32, seed: u32) {
    let f = Frame::new(cx, y, cz, yaw, 1.0);
    let cols = [palette::OXIDE, palette::BRINE, palette::GOLD, palette::OCEAN, palette::CLAY];
    for row in 0..3 {
        let rx = (row as f32 - 1.0) * 3.1;
        let stack_h = 1 + ((hash_u(seed as i32 + row * 13) % 3) as i32);
        for level in 0..stack_h {
            let col = cols[(seed as usize + row as usize * 3 + level as usize) % cols.len()];
            f.box3(s, rx, level as f32 * 2.62, 0.0, 2.6, 2.58, 12.2, col, 56.0);
        }
    }
}

pub fn build_world_vista(s: &mut MeshStream, solved: &SolvedScene) {
    if solved.blackpine {return crate::blackpine::build(s,solved)}
    if solved.highcross {return crate::highcross::build(s,solved)}
    if solved.buildings.is_empty() && solved.road_network.roads.is_empty() {
        return; // keep Blank canvas completely clean!
    }

    // Include the full basin when fitting quays, jetties and the end
    // barriers. Open water may extend well beyond the movement boundary.
    let [mut px0,mut pz0,mut px1,mut pz1] = street_bounds(solved);
    for zone in &solved.road_network.closed_zones {
        for &[x,z] in &zone.pts {
            px0=px0.min(x);pz0=pz0.min(z);px1=px1.max(x);pz1=pz1.max(z);
        }
    }
    if !px0.is_finite() {
        return;
    }

    let mut south_w_x0 = f32::INFINITY;
    let mut south_w_x1 = f32::NEG_INFINITY;

    for cz in &solved.road_network.closed_zones {
        if cz.gt.water {
            let max_z = cz.pts.iter().map(|p| p[1]).fold(f32::NEG_INFINITY, f32::max);

            if max_z >= pz1 - 15.0 {

                for p in &cz.pts {
                    if p[1] >= pz1 - 24.0 {
                        south_w_x0 = south_w_x0.min(p[0]);
                        south_w_x1 = south_w_x1.max(p[0]);
                    }
                }
            }
        }
    }
    for o in &solved.road_network.other_open {
        if o.gt.water {
            let avg_z = o.pts.iter().map(|p| p[1]).sum::<f32>() / o.pts.len().max(1) as f32;
            if avg_z >= pz1 - 20.0 {

                for p in &o.pts {
                    south_w_x0 = south_w_x0.min(p[0]);
                    south_w_x1 = south_w_x1.max(p[0]);
                }
            }
        }
    }
    let has_south_water =
        south_w_x1 > south_w_x0 && (south_w_x1 - south_w_x0) >= (px1 - px0).max(40.0) * 0.45;
    let terrain = &solved.terrain;
    // Dead-End Quarantine Barricades ONLY at true dead-end road termini touching the outer map perimeter
    // (M24/KJ3: NEVER place barricade containers inside a road junction or corner turn!)
    for r in &solved.road_network.roads {
        if r.pts.len() < 2 || !r.is_tarmac {
            continue;
        }
        for &(idx, nb_idx) in &[(0usize, 1usize), (r.pts.len() - 1, r.pts.len() - 2)] {
            let ep = r.pts[idx];
            let near_edge = ep[0] <= px0 + 10.0 || ep[0] >= px1 - 10.0 || ep[1] <= pz0 + 10.0 || (!has_south_water && ep[1] >= pz1 - 10.0);
            if !near_edge {
                continue;
            }
            let at_junction = solved
                .road_network
                .junctions
                .iter()
                .any(|jc| (ep[0] - jc.x).hypot(ep[1] - jc.z) < jc.radius + 6.0);
            if at_junction {
                continue;
            }
            let nb = r.pts[nb_idx];
            let ang = (ep[0] - nb[0]).atan2(ep[1] - nb[1]);
            let ey = terrain.macro_height(ep[0], ep[1]);
            let f = Frame::new(ep[0], ey, ep[1], ang, 1.0);
            let span = r.half_w * 2.15;
            // Heavy concrete blast blocks + corrugated blockade container + pulsing red warning strobe!
            f.box3(s, 0.0, -0.45, 0.0, span, 1.60, 0.85, palette::SMOKE, 55.0);
            f.box3(s, 0.0, 1.15, 0.0, span - 0.4, 0.22, 0.90, palette::OXIDE, 13.0);
            f.box3(s, 0.0, -0.45, 2.4, (span * 0.85).min(7.2), 3.00, 2.4, palette::BRINE, 56.0);
            f.cyl(s, -span * 0.44, 1.2, -0.4, 0.09, 1.8, palette::IRON, 3.0, 6, 0.07, 1.0);
            f.box3(s, -span * 0.44, 3.05, -0.4, 0.28, 0.28, 0.28, palette::ROSE, 74.0);
        }
    }

    build_waterfront_quays_and_docks(s, solved, px0, pz0, px1, pz1);
}

/// Polygon-exact 3D waterfront architecture along EVERY real land-to-water shoreline edge
/// (diagonal wet docks, rivers, canals, coastal quays — works identically on OSM imports & preset maps!).
/// Generates:
/// - Granite quay sea wall (-1.6m .. quay_y), tide watermark band, pale dressed coping & paved promenade
/// - Vertical tarred timber rubbing fenders, cast-iron mooring bollards, glowing harbour lamps & lifebuoy posts
/// - Floating timber marina pontoons with sloped gangway ramps, pilings & moored boats strictly verified in water
/// - Alongside berthed fishing trawlers & coastal cargo freighters on wide straight commercial quays
/// - Quayside lattice rail dock cranes & cargo container stacks on wide open dock aprons clear of buildings/roads
fn build_waterfront_quays_and_docks(
    s: &mut MeshStream,
    solved: &SolvedScene,
    px0: f32,
    pz0: f32,
    px1: f32,
    pz1: f32,
) -> Vec<[f32; 2]> {
    let mut placed_jetties: Vec<[f32; 2]> = Vec::new();
    let discharge=crate::landmarks::quay::outflows(solved);
    let outlet=|x,z,r:f32|discharge.iter().any(|a|a.point_gap(glam::vec2(x,z))<r);
    let water_polys: Vec<&[[f32; 2]]> = solved
        .road_network
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| cz.pts.as_slice())
        .collect();
    if water_polys.is_empty() {
        return placed_jetties;
    }

    let terrain = &solved.terrain;
    let decks:Vec<_>=solved.road_network.closed_zones.iter().filter(|z|z.gt.id=="dock_apron").collect();
    let quay_height=|x,z| {
        if decks.iter().any(|d|crate::road_solver::point_in_poly(x,z,&d.pts)){
            terrain.deck_height(x,z)
        } else {terrain.macro_height(x,z).max(0.88)}
    };

    // Overall level envelope including water polygons so we can cleanly skip artificial map-frame clip edges!
    let (mut all_x0, mut all_z0, mut all_x1, mut all_z1) = (px0, pz0, px1, pz1);
    for cz in &solved.road_network.closed_zones {
        for p in &cz.pts {
            all_x0 = all_x0.min(p[0]);
            all_z0 = all_z0.min(p[1]);
            all_x1 = all_x1.max(p[0]);
            all_z1 = all_z1.max(p[1]);
        }
    }

    let water_ribbons: Vec<(&[[f32; 2]], f32)> = solved
        .road_network
        .other_open
        .iter()
        .filter(|o| o.gt.water && o.pts.len() >= 2)
        .map(|o| (o.pts.as_slice(), o.half_w))
        .collect();

    // True iff `(x, z)` lies in ANY water body — closed lakes/estuaries/docks OR open river/canal ribbons!
    // Prevents quay sea-walls, promenades & jetties from EVER spawning across water-to-water junctions (e.g. canal mouths)!
    let in_any_water = |x: f32, z: f32| -> bool {
        if water_polys.iter().any(|poly| point_in_poly(x, z, poly)) {
            return true;
        }
        for &(pts, hw) in &water_ribbons {
            for i in 1..pts.len() {
                if pt_seg_dist(x, z, pts[i - 1][0], pts[i - 1][1], pts[i][0], pts[i][1]) <= hw + 0.8 {
                    return true;
                }
            }
        }
        false
    };

    let near_any_road = |x: f32, z: f32, extra: f32| -> bool {
        for r in &solved.road_network.roads {
            let thr = r.half_w + extra;
            for i in 1..r.pts.len() {
                let p0 = r.pts[i - 1];
                let p1 = r.pts[i];
                if pt_seg_dist(x, z, p0[0], p0[1], p1[0], p1[1]) < thr {
                    return true;
                }
            }
        }
        false
    };

    let near_any_building = |x: f32, z: f32, pad: f32| -> bool {
        for b in &solved.buildings {
            if x >= b.world_bounds.x0 - pad
                && x <= b.world_bounds.x1 + pad
                && z >= b.world_bounds.z0 - pad
                && z <= b.world_bounds.z1 + pad
            {
                return true;
            }
        }
        false
    };

    let in_dock_apron = |x: f32, z: f32| -> bool {
        solved
            .road_network
            .closed_zones
            .iter()
            .any(|cz| !cz.gt.water && cz.gt.id == "dock_apron" && point_in_poly(x, z, &cz.pts))
    };

    // Helper verifying an oriented boat hull rectangle lies 100% inside open water and clear of bridges/quays
    // A long hull's bow, centre and stern can all miss a bridge even
    // when a whole row of containers crosses its deck. Test continuous
    // oriented footprints against every road and footway segment first.
    let hull_clear_in_water = |cx: f32, cz: f32, yaw: f32, half_w: f32, half_l: f32| -> bool {
        use crate::footprint::{Line,Rect};
        use glam::{vec2,Vec2};
        let boat=Rect::new(vec2(cx,cz),yaw,vec2(half_w,half_l));
        for r in &solved.road_network.roads {
            for span in r.pts.windows(2) {
                let road=Line::new(Vec2::from_array(span[0]),Vec2::from_array(span[1]));
                if boat.overlaps(road.rect(r.half_w),3.) {return false}
            }
        }
        let cs = yaw.cos();
        let sn = yaw.sin();
        for &sx in &[-1.0f32, 0.0, 1.0] {
            for &sz in &[-1.0f32, 0.0, 1.0] {
                let lx = sx * half_w;
                let lz = sz * half_l;
                let wx = cx + lx * cs + lz * sn;
                let wz = cz - lx * sn + lz * cs;
                if !in_any_water(wx, wz) {
                    return false;
                }
            }
        }
        true
    };

    let mut placed_boats: Vec<[f32; 2]> = Vec::new();
    let mut placed_cranes: Vec<[f32; 2]> = Vec::new();
    let mut placed_stacks: Vec<[f32; 2]> = Vec::new();

    for (wi, poly) in water_polys.iter().enumerate() {
        let n = poly.len();
        for ei in 0..n {
            let a = poly[ei];
            let b = poly[(ei + 1) % n];
            let dx = b[0] - a[0];
            let dz = b[1] - a[1];
            let len = dx.hypot(dz);
            if len < 4.0 {
                continue;
            }
            let tx = dx / len;
            let tz = dz / len;
            let mx = (a[0] + b[0]) * 0.5;
            let mz = (a[1] + b[1]) * 0.5;

            // Compute outward (water -> land) unit normal (nx, nz)
            let (mut nx, mut nz) = (-tz, tx);
            if point_in_poly(mx + nx * 1.6, mz + nz * 1.6, poly) {
                nx = -nx;
                nz = -nz;
            }
            // Must be a genuine water-to-dry-land boundary (not internal water seam!)
            if in_any_water(mx + nx * 1.8, mz + nz * 1.8)
                || !in_any_water(mx - nx * 1.4, mz - nz * 1.4)
            {
                continue;
            }

            // Skip artificial level-rectangle clip edges where water exits the outer map frame
            let clip_left = a[0] <= all_x0 + 2.2 && b[0] <= all_x0 + 2.2 && nx < -0.7;
            let clip_right = a[0] >= all_x1 - 2.2 && b[0] >= all_x1 - 2.2 && nx > 0.7;
            let clip_top = a[1] <= all_z0 + 2.2 && b[1] <= all_z0 + 2.2 && nz < -0.7;
            let clip_bot = a[1] >= all_z1 - 2.2 && b[1] >= all_z1 - 2.2 && nz > 0.7;
            if clip_left || clip_right || clip_top || clip_bot {
                continue;
            }

            // Skip pure outer void edges with no town/play area on the land side
            let land_probe_x = mx + nx * 3.5;
            let land_probe_z = mz + nz * 3.5;
            if land_probe_x < px0 - 18.0
                || land_probe_x > px1 + 18.0
                || land_probe_z < pz0 - 18.0
                || land_probe_z > pz1 + 18.0
            {
                continue;
            }

            // Frame yaw where local +Z runs along shoreline tangent (tx, tz)
            // Local +X = (tz, -tx); land_sign maps local +X * land_sign -> outward land normal (nx, nz)!
            let yaw_edge = tx.atan2(tz);
            let land_sign = if (tz * nx - tx * nz) >= 0.0 { 1.0f32 } else { -1.0 };

            // 1. Subdivide shoreline into smooth terrain-following granite quay sea-wall spans
            //    Check `is_true_shore` PER SPAN so estuary edges crossing a canal mouth NEVER build a pier across open water!
            let is_true_shore = |x: f32, z: f32| -> bool {
                !in_any_water(x + nx * 0.45, z + nz * 0.45)
                    && !in_any_water(x + nx * 1.8, z + nz * 1.8)
                    && !in_any_water(x + nx * 3.2, z + nz * 3.2)
                    && in_any_water(x - nx * 1.2, z - nz * 1.2)
            };
            let n_spans = ((len / 4.5).ceil() as usize).max(1);
            let span_len = len / n_spans as f32;
            for si in 0..n_spans {
                let t = (si as f32 + 0.5) / n_spans as f32;
                let sx = a[0] + dx * t;
                let sz = a[1] + dz * t;
                if !is_true_shore(sx, sz) {
                    continue;
                }
                let on_bridge = near_any_road(sx, sz, 2.4);
                let quay_y = quay_height(sx + nx * 1.4, sz + nz * 1.4);
                let f = Frame::new(sx, 0.0, sz, yaw_edge, 1.0);

                // Heavy ashlar granite quay wall dropping -1.6m below waterline to seabed
                let wall_h = quay_y + 1.6;
                f.pavement(
                    s,
                    land_sign * 0.72,
                    -1.6,
                    0.0,
                    1.48,
                    wall_h,
                    span_len + 0.16,
                    tint(palette::SMOKE, 0.88),
                    55.0,
                );
                // Dark tidal algae / water-line stain band right above surface
                f.box3(
                    s,
                    land_sign * -0.04,
                    0.01,
                    0.0,
                    0.10,
                    0.46,
                    span_len + 0.12,
                    tint(palette::TAR, 0.92),
                    55.0,
                );

                if !on_bridge {
                    // Dressed pale granite coping slab overhanging slightly over the water edge
                    f.pavement(
                        s,
                        land_sign * 0.34,
                        quay_y - 0.08,
                        0.0,
                        0.82,
                        0.22,
                        span_len + 0.18,
                        palette::ZINC,
                        55.0,
                    );
                    // Paved granite-concrete waterfront promenade strip behind the coping (strictly on dry land & clear of bridges!)
                    let prom_x = sx + nx * 2.1;
                    let prom_z = sz + nz * 2.1;
                    if !in_any_water(prom_x, prom_z)
                        && !near_any_road(prom_x, prom_z, 2.2)
                        && !near_any_building(prom_x, prom_z, 2.8)
                    {
                        f.pavement(
                            s,
                            land_sign * 2.10,
                            quay_y - 0.32,
                            0.0,
                            2.75,
                            0.36,
                            span_len + 0.16,
                            [0.33, 0.37, 0.41],
                            55.0,
                        );
                    }
                }
            }

            // 2. Vertical tarred timber rubbing fenders + iron straps along the water face
            let mut d = 2.0f32;
            while d <= len - 1.5 {
                let fx = a[0] + tx * d;
                let fz = a[1] + tz * d;
                if is_true_shore(fx, fz) && !near_any_road(fx, fz, 2.4) {
                    let quay_y = quay_height(fx + nx * 1.4, fz + nz * 1.4);
                    let f = Frame::new(fx, 0.0, fz, yaw_edge, 1.0);
                    f.box3(
                        s,
                        -land_sign * 0.16,
                        -0.65,
                        0.0,
                        0.28,
                        quay_y + 0.72,
                        0.32,
                        tint(palette::WOOD, 0.62),
                        57.0,
                    );
                    // Upper iron fender bracket
                    f.box3(
                        s,
                        -land_sign * 0.06,
                        quay_y - 0.24,
                        0.0,
                        0.36,
                        0.12,
                        0.36,
                        palette::IRON,
                        3.0,
                    );
                }
                d += 4.2;
            }

            // 3. Quayside cast-iron mooring bollards, glowing retro harbour lamps & emergency lifebuoys
            let mut db = 4.2f32;
            let mut idx_b = 0i32;
            while db <= len - 3.5 {
                let bx = a[0] + tx * db;
                let bz = a[1] + tz * db;
                let lx = bx + nx * 0.62;
                let lz = bz + nz * 0.62;
                if is_true_shore(bx, bz) && !outlet(bx,bz,0.35) && !near_any_road(lx, lz, 2.4) && !near_any_building(lx, lz, 0.8) {
                    let quay_y = quay_height(lx, lz);
                    let bf = Frame::new(lx, quay_y + 0.12, lz, yaw_edge, 1.0);
                    // Cast-iron mooring bollard (plinth + waisted drum + domed crown)
                    bf.box3(s, 0.0, 0.0, 0.0, 0.44, 0.10, 0.44, palette::IRON, 3.0);
                    bf.cyl(s, 0.0, 0.10, 0.0, 0.15, 0.44, palette::TAR, 3.0, 8, 0.19, 1.0);
                    bf.cyl(s, 0.0, 0.54, 0.0, 0.21, 0.10, palette::IRON, 3.0, 8, 0.16, 1.0);

                    // Every 2nd bollard (~19m): retro fluted iron harbour lamp overlooking the water!
                    if idx_b % 2 == 0 {
                        let px = bx + nx * 1.95;
                        let pz = bz + nz * 1.95;
                        if !near_any_road(px, pz, 1.2) && !near_any_building(px, pz, 1.0) {
                            let py = quay_height(px, pz);
                            let lf = Frame::new(px, py + 0.04, pz, yaw_edge, 1.0);
                            lf.cyl(s, 0.0, 0.0, 0.0, 0.20, 0.65, palette::TAR, 3.0, 8, 0.14, 1.0);
                            lf.cyl(s, 0.0, 0.65, 0.0, 0.09, 4.15, palette::IRON, 3.0, 8, 0.06, 1.0);
                            // Bracket arm leaning toward water + warm sodium harbour lantern
                            lf.box3(s, -land_sign * 0.48, 4.72, 0.0, 1.05, 0.10, 0.10, palette::IRON, 3.0);
                            lf.box3(s, -land_sign * 0.88, 4.46, 0.0, 0.34, 0.34, 0.34, palette::GOLD, 74.0);
                            lf.box3(s, -land_sign * 0.88, 4.80, 0.0, 0.42, 0.08, 0.42, palette::TAR, 3.0);
                        }
                    } else if idx_b % 4 == 3 {
                        // Bright red/white quayside life-ring emergency rescue station!
                        let rx = bx + nx * 1.75;
                        let rz = bz + nz * 1.75;
                        if !near_any_road(rx, rz, 1.2) && !near_any_building(rx, rz, 0.9) {
                            let ry = quay_height(rx, rz);
                            let rf = Frame::new(rx, ry + 0.04, rz, yaw_edge, 1.0);
                            rf.cyl(s, 0.0, 0.0, 0.0, 0.06, 1.45, palette::ZINC, 3.0, 6, 0.06, 1.0);
                            rf.box3(s, 0.0, 0.95, 0.0, 0.18, 0.62, 0.62, palette::ROSE, 13.0);
                            rf.box3(s, 0.0, 1.05, 0.0, 0.22, 0.28, 0.28, palette::CHALK, 13.0);
                        }
                    }
                }
                db += 9.5;
                idx_b += 1;
            }

            // 4. Floating Timber Marina Pontoons / Finger Jetties + Moored Boats (strictly inside open water!)
            let mut dj = 14.0f32;
            while dj <= len - 12.0 {
                let jx = a[0] + tx * dj;
                let jz = a[1] + tz * dj;
                let too_close = placed_jetties
                    .iter()
                    .any(|p| (p[0] - jx).hypot(p[1] - jz) < 28.0);
                if !too_close && !outlet(jx,jz,4.5) && is_true_shore(jx, jz) && !near_any_road(jx, jz, 6.5) {
                    // Measure clear open water extending out along (-nx, -nz)
                    let mut avail = 0.0f32;
                    let mut probe = 3.0f32;
                    while probe <= 24.0 {
                        let wx = jx - nx * probe;
                        let wz = jz - nz * probe;
                        let side_ok = in_any_water(wx + tx * 4.5, wz + tz * 4.5)
                            && in_any_water(wx - tx * 4.5, wz - tz * 4.5);
                        let other_jetty_ok = placed_jetties
                            .iter()
                            .all(|p| (p[0] - wx).hypot(p[1] - wz) >= 16.0);
                        if !in_any_water(wx, wz)
                            || !side_ok
                            || near_any_road(wx, wz, 5.0)
                            || outlet(wx,wz,4.5)
                            || !other_jetty_ok
                        {
                            break;
                        }
                        avail = probe;
                        probe += 2.0;
                    }

                    if avail >= 12.0 {
                        let plen = (avail - 2.5).clamp(9.5, 19.5);
                        let pw = 2.8f32;
                        let quay_y = quay_height(jx + nx * 1.4, jz + nz * 1.4);
                        // Jetty frame: local +Z points STRAIGHT OUT into open water (-nx, -nz)!
                        let yaw_out = (-nx).atan2(-nz);
                        let jf = Frame::new(jx, 0.0, jz, yaw_out, 1.0);

                        // Sloped access gangway from quay down to floating pontoon deck
                        let ramp_len = 3.6f32;
                        for rs in 0..4 {
                            let frac0 = rs as f32 / 4.0;
                            let frac1 = (rs as f32 + 1.0) / 4.0;
                            let rm = (frac0 + frac1) * 0.5;
                            let ry = quay_y * (1.0 - rm) + 0.48 * rm;
                            jf.box3(
                                s,
                                0.0,
                                ry - 0.10,
                                0.4 + rm * ramp_len,
                                1.65,
                                0.14,
                                ramp_len * 0.28,
                                palette::SLATE,
                                3.0,
                            );
                            for sx in [-0.78f32, 0.78] {
                                jf.cyl(
                                    s,
                                    sx,
                                    ry,
                                    0.4 + rm * ramp_len,
                                    0.04,
                                    0.95,
                                    palette::IRON,
                                    3.0,
                                    6,
                                    0.04,
                                    1.0,
                                );
                            }
                        }

                        // Floating timber pontoon walkway + mooring pilings + warm marina lights
                        let deck_z0 = ramp_len + 0.2;
                        let deck_len = (plen - ramp_len).max(6.0);
                        jf.box3(
                            s,
                            0.0,
                            0.18,
                            deck_z0 + deck_len * 0.5,
                            pw - 0.25,
                            0.28,
                            deck_len - 0.2,
                            palette::TAR,
                            55.0,
                        );
                        jf.box3(
                            s,
                            0.0,
                            0.46,
                            deck_z0 + deck_len * 0.5,
                            pw,
                            0.18,
                            deck_len,
                            palette::WOOD,
                            57.0,
                        );

                        let n_piles = ((deck_len / 5.2).ceil() as usize).max(2);
                        for k in 0..=n_piles {
                            let zl = deck_z0 + (k as f32 / n_piles as f32) * deck_len;
                            for sx in [-pw * 0.48, pw * 0.48] {
                                jf.cyl(s, sx, -0.8, zl, 0.18, 2.05, palette::TAR, 57.0, 6, 0.16, 1.0);
                            }
                            if k % 2 == 0 || k == n_piles {
                                jf.cyl(s, 0.0, 0.64, zl, 0.08, 0.85, palette::IRON, 3.0, 6, 0.07, 1.0);
                                jf.box3(s, 0.0, 1.48, zl, 0.20, 0.20, 0.20, palette::GOLD, 74.0);
                            }
                        }

                        let mid_x = jx - nx * (deck_z0 + deck_len * 0.5);
                        let mid_z = jz - nz * (deck_z0 + deck_len * 0.5);
                        placed_jetties.push([mid_x, mid_z]);

                        // Finger pontoons + moored marina boats on either side (verified 100% inside water!)
                        // jf local +X = (cos(yaw_out), -sin(yaw_out)) = (-nz, nx)
                        let (jrx, jrz) = (-nz, nx);
                        let h_seed = hash_u((wi as i32) * 97 + (ei as i32) * 31 + dj as i32);
                        for (side_i, &side) in [-1.0f32, 1.0].iter().enumerate() {
                            let fz = deck_z0 + deck_len * (0.38 + side_i as f32 * 0.34);
                            let bx_w = jx - nx * fz + jrx * (side * (pw * 0.5 + 3.1));
                            let bz_w = jz - nz * fz + jrz * (side * (pw * 0.5 + 3.1));
                            let boat_yaw = if (h_seed + side_i as u32) % 2 == 0 {
                                yaw_out + 0.04 * side
                            } else {
                                yaw_out + PI - 0.04 * side
                            };
                            let kind = if (h_seed + side_i as u32) % 3 == 0 { 0 } else { 2 };
                            let (hw, hl) = if kind == 0 { (2.6, 8.5) } else { (1.8, 5.4) };
                            let boat_clear = placed_boats
                                .iter()
                                .all(|b| (b[0] - bx_w).hypot(b[1] - bz_w) >= 10.5);
                            if boat_clear && hull_clear_in_water(bx_w, bz_w, boat_yaw, hw, hl) {
                                // Short finger pontoon beside the moored berth
                                jf.box3(
                                    s,
                                    side * (pw * 0.5 + 2.2),
                                    0.42,
                                    fz - 2.6,
                                    4.2,
                                    0.14,
                                    0.95,
                                    palette::WOOD,
                                    57.0,
                                );
                                draw_boat(s, bx_w, bz_w, boat_yaw, kind);
                                placed_boats.push([bx_w, bz_w]);
                            }
                        }
                    }
                }
                dj += 30.0;
            }

            // 5. Alongside Commercial Berthing: moor fishing trawlers / cargo freighters parallel to long straight quays!
            if len >= 22.0 {
                let mid_off = 5.4f32;
                let bx_w = mx - nx * mid_off;
                let bz_w = mz - nz * mid_off;
                let clear_j = placed_jetties
                    .iter()
                    .all(|j| (j[0] - bx_w).hypot(j[1] - bz_w) >= 18.0);
                let clear_b = placed_boats
                    .iter()
                    .all(|b| (b[0] - bx_w).hypot(b[1] - bz_w) >= 18.0);
                if clear_j && clear_b {
                    let h = hash_u((wi as i32) * 131 + (ei as i32) * 53);
                    let boat_yaw = if h % 2 == 0 { yaw_edge } else { yaw_edge + PI };
                    // Try a 36m coastal cargo freighter on long industrial quays (>= 46m), else a 14m fishing trawler!
                    if len >= 46.0
                        && hull_clear_in_water(mx - nx * 7.8, mz - nz * 7.8, boat_yaw, 5.4, 21.4)
                    {
                        draw_boat(s, mx - nx * 7.8, mz - nz * 7.8, boat_yaw, 1);
                        placed_boats.push([mx - nx * 7.8, mz - nz * 7.8]);
                    } else if hull_clear_in_water(bx_w, bz_w, boat_yaw, 2.8, 8.5) {
                        draw_boat(s, bx_w, bz_w, boat_yaw, 0);
                        placed_boats.push([bx_w, bz_w]);
                    }
                }
            }

            // 6. Quayside Rail Dock Cranes & Cargo Container Stacks strictly on paved flat industrial dock aprons!
            //    Every crane checks ALL 9 footprint corners (±6.2m × ±6.8m) so NO bogie EVER overhangs water, roads, or grass slopes!
            if len >= 18.0 && placed_cranes.len() < 4 {
                let mut dc = 12.0f32;
                while dc <= len - 10.0 && placed_cranes.len() < 4 {
                    let px = a[0] + tx * dc;
                    let pz = a[1] + tz * dc;
                    let cx = px + nx * 8.6;
                    let cz = pz + nz * 8.6;
                    let well_spaced = placed_cranes
                        .iter()
                        .all(|c| (c[0] - cx).hypot(c[1] - cz) >= 44.0);
                    let mut footprint_ok = is_true_shore(px, pz) && in_dock_apron(cx, cz);
                    let mut min_cy = f32::INFINITY;
                    let mut max_cy = f32::NEG_INFINITY;
                    if footprint_ok {
                        'fp: for &ut in &[-6.0f32, 0.0, 6.0] {
                            for &un in &[-6.6f32, 0.0, 6.6] {
                                let wx = cx + tx * ut + nx * un;
                                let wz = cz + tz * ut + nz * un;
                                if in_any_water(wx, wz)
                                    || near_any_road(wx, wz, 5.0)
                                    || near_any_building(wx, wz, 3.8)
                                {
                                    footprint_ok = false;
                                    break 'fp;
                                }
                                let hy = quay_height(wx, wz);
                                min_cy = min_cy.min(hy);
                                max_cy = max_cy.max(hy);
                            }
                        }
                        if max_cy - min_cy > 1.25 {
                            footprint_ok = false;
                        }
                    }
                    let water_out_clear = in_any_water(px - nx * 6.0, pz - nz * 6.0);
                    if well_spaced && footprint_ok && water_out_clear {
                        let cy = max_cy.max(0.88);
                        // Crane boom is local -Z -> aligns with (-nx, -nz) out over the water when yaw = nx.atan2(nz)!
                        let yaw_crane = nx.atan2(nz);
                        let h = hash_u((wi as i32) * 199 + (ei as i32) * 71 + dc as i32);
                        let tone = match h % 3 {
                            0 => palette::OXIDE,
                            1 => palette::OCHRE,
                            _ => palette::OCEAN,
                        };
                        // Grounded concrete crane rail-apron plinth so bogies never float even on slight grades!
                        let pad_h = (cy - min_cy + 1.2).max(1.2);
                        let cf = Frame::new(cx, cy, cz, yaw_crane, 1.0);
                        cf.pavement(s, 0.0, -pad_h, 0.0, 11.4, pad_h, 13.6, palette::SMOKE, 55.0);
                        draw_dock_crane_at(s, cx, cy, cz, yaw_crane, tone);
                        placed_cranes.push([cx, cz]);

                        // Optional cargo container stack tucked neatly beside the crane on the same paved dock apron!
                        let sx = cx + tx * 13.5 + nx * 2.5;
                        let sz = cz + tz * 13.5 + nz * 2.5;
                        let mut stack_ok = placed_stacks.len() < 5
                            && in_dock_apron(sx, sz)
                            && placed_stacks.iter().all(|p| (p[0] - sx).hypot(p[1] - sz) >= 20.0);
                        if stack_ok {
                            for &ut in &[-6.4f32, 0.0, 6.4] {
                                for &un in &[-5.2f32, 0.0, 5.2] {
                                    let wx = sx + tx * ut + nx * un;
                                    let wz = sz + tz * ut + nz * un;
                                    if in_any_water(wx, wz)
                                        || near_any_road(wx, wz, 4.5)
                                        || near_any_building(wx, wz, 3.8)
                                    {
                                        stack_ok = false;
                                        break;
                                    }
                                }
                            }
                        }
                        if stack_ok {
                            let sy = quay_height(sx, sz);
                            draw_shipping_container_stack_at(s, sx, sy, sz, yaw_edge, h);
                            placed_stacks.push([sx, sz]);
                        }
                    }
                    dc += 26.0;
                }
            }
        }
    }

    placed_jetties
}
