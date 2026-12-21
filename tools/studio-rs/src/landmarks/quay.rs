//! Dock machinery follows the surveyed bank even where the building
//! sits at an angle to it. See art/districts/after-dark/auto-quay.png.
use super::{bar, controls as ctl, duct};
use crate::catalogue::palette::*;
use crate::mesh_builder::{Frame, MeshStream};
use crate::wfc_solver::{local_to_world_xf, SolvedBuilding, SolvedScene};
use glam::Vec2;
use std::f32::consts::{FRAC_PI_2, PI};

const GATE: [f32; 3] = [0.737, 0.087, 0.049];
const BLUE: [f32; 3] = [0.102, 0.254, 0.362];

fn bank(world: &SolvedScene, b: &SolvedBuilding, width: f32) -> Option<(Vec2, Vec2)> {
    let centre = Vec2::from_array(local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz));
    let mut best = (15_f32, None);
    for zone in world.road_network.closed_zones.iter().filter(|z| z.gt.water) {
        for (a, c) in zone.pts.iter().zip(zone.pts.iter().cycle().skip(1)) {
            let a = Vec2::from_array(*a);
            let d = Vec2::from_array(*c) - a;
            let length = d.length();
            if length < width + 0.75 {
                continue;
            }
            let axis = d / length;
            let t = axis.dot(centre - a);
            if t < width * 0.5 || t > length - width * 0.5 {
                continue;
            }
            let q = a + axis * t;
            let reach = q.distance(centre);
            if reach < best.0 && reach > b.bounds.w.min(b.bounds.d) * 0.5 {
                let front = (q - centre) / reach;
                let test = q + front * 0.42;
                if crate::road_solver::point_in_poly(test.x, test.y, &zone.pts) {
                    best = (reach, Some((q, front)));
                }
            }
        }
    }
    best.1
}

// Reserve the gate face and the discharge channel for the entire length
// of the jetty generator's search. Do not tie up boats across an outlet.
pub fn outflows(world: &SolvedScene) -> Vec<crate::footprint::Rect> {
    world
        .buildings
        .iter()
        .filter(|b| b.spec.landmark == Some("red_sluice"))
        .filter_map(|b| bank(world, b, 10.4))
        .map(|(point, front)| crate::footprint::Rect::aligned(point + front * 9., front, glam::vec2(5.67, 11.66)))
        .collect()
}

pub fn installations(s: &mut MeshStream, world: &SolvedScene) {
    for b in &world.buildings {
        let width = match b.spec.landmark {
            Some("red_sluice") => 10.4,
            Some("bonded_stores") => 0.61,
            _ => continue,
        };
        let Some((point, front)) = bank(world, b, width) else {
            continue;
        };
        let f = Frame::new(point.x, 0.008, point.y, front.x.atan2(front.y), 1.);
        if b.spec.landmark == Some("red_sluice") {
            gates(s, f, b.base_y);
        } else {
            staff(s, f, b.base_y);
        }
    }
}

fn gates(s: &mut MeshStream, f: Frame, shore: f32) {
    // An enclosed culvert ends under a maintenance walk between the
    // gatehouse and the headstocks. Both gates seat below low tide.
    let deck = shore.max(1.44) + 0.21;
    f.box3(s, 0., -1.71, -1.074, 10.52, deck + 1.71, 2.814, SLATE, 55.);
    f.box3(s, 0., deck - 0.25, -1.583, 10.742, 0.25, 2.102, ZINC, 55.);
    for i in -1..=1 {
        let p = ctl::at(f, i as f32 * 4.76, 0., 0.);
        p.box3(s, 0., -1.49, 0.265, 1.09, deck + 2.707, 2.937, SMOKE, 55.);
        p.box3(s, 0., deck + 1.209, 0.265, 1.168, 0.213, 3.056, ZINC, 55.);
        p.box3(s, 0., -0.63, 1.74, 0.863, deck + 0.328, 0.116, BRINE, 55.);
        for side in [-1., 1.] {
            p.box3(s, side * 0.33, -0.24, 1.821, 0.135, deck + 1.127, 0.091, IRON, 3.);
        }
        if i != 0 {
            p.box3(s, 0., deck + 1.41, 0.377, 0.876, 1.063, 1.097, BLUE, 3.);
            ctl::grille(s, ctl::at(p, 0., deck + 1.902, 0.936), 0.637, 0.632, 7, ZINC);
            p.cyl(s, 0., deck + 2.461, 0.3, 0.195, 0.16, TAR, 3., 10, 0.195, 1.);
            p.cyl(s, 0., deck + 2.62, 0.3, 0.14, 0.196, ctl::LASER, 74., 10, 0.141, 1.);
        }
    }
    for sign in [-1., 1.] {
        let bay = ctl::at(f, 2.38 * sign, 0., 0.);
        let top = deck + 0.743;
        bay.box3(s, 0., -1.67, 0.659, 3.692, 1.67 + top, 0.478, GATE, 56.);
        for y in [0.194, top * 0.52, top - 0.176] {
            bay.box3(s, 0., y, 0.964, 3.684, 0.152, 0.19, OXIDE, 3.);
            bay.box3(s, 0., y + 0.151, 0.954, 3.699, 0.064, 0.255, GATE, 3.);
        }
        for x in [-1.69, 1.69] {
            bay.box3(s, x, -0.78, 1.013, 0.225, top + 1.043, 0.338, IRON, 3.);
            bay.box3(s, x, 0.12, 1.163, 0.133, top, 0.08, ZINC, 3.);
        }
        for j in -3..=3 {
            bay.box3(s, j as f32 * 0.412, -0.236, 0.92, 0.101, top + 0.236, 0.114, GATE, 3.);
        }
        let ram = ctl::at(bay, 0., top, 0.784);
        for sign in [-1., 1.] {
            ram.box3(s, sign * 0.572, -0.14, -0.723, 0.17, 3.597, 0.574, ZINC, 3.);
            ram.box3(s, sign * 0.572, -0.17, -0.412, 0.083, 3.46, 0.148, BLUE, 3.);
        }
        ram.box3(s, 0., 3.228, -0.263, 1.617, 0.34, 1.584, SLATE, 3.);
        ram.box3(s, 0., -0.175, 0.028, 0.842, 0.3, 0.741, GATE, 3.);
        ram.cyl(s, 0., 0.061, 0., 0.114, 1.621, CHALK, 3., 10, 0.114, 1.);
        ram.cyl(s, 0., 1.48, 0., 0.254, 2.41, BLUE, 3., 12, 0.254, 1.);
        for y in [1.439, 1.714, 3.613, 3.841] {
            ram.cyl(s, 0., y, 0., 0.307, 0.096, ZINC, 3., 12, 0.307, 1.);
        }
        ctl::case(s, ctl::at(ram, 0., 3.024, 0.192), 0.831, 0.782, 0.354, GATE);
        ctl::reader(s, ctl::at(ram, 0., 3.054, 0.549), 0.68, ctl::CYAN);
        // Paired hydraulic lines from the cabinet, along the back of
        // the bridge to the head and return ports of the cylinder.
        for v in [-0.095, 0.095] {
            let h = 1.834 + v;
            let x = 0.461 * sign;
            duct(
                s,
                &[
                    ram.pt(2.327 * sign, h, -0.538),
                    ram.pt(x, h, -0.538),
                    ram.pt(x, h, 0.),
                    ram.pt(0.201 * sign, h, 0.),
                ],
                0.052,
                INK,
            );
        }
        let rail = ctl::at(bay, 0., deck, -0.674);
        rail.box3(s, 0., 0., 0., 4.234, 0.122, 0.113, OCHRE, 3.);
        for x in [-1.813, 0., 1.813] {
            rail.box3(s, x, 0., 0., 0.077, 1.09, 0.077, GOLD, 3.);
        }
        for y in [0.475, 1.068] {
            rail.box3(s, 0., y, 0., 3.743, 0.084, 0.096, GOLD, 3.);
        }
    }
}

fn staff(s: &mut MeshStream, f: Frame, shore: f32) {
    let h = shore + 0.728;
    f.box3(s, 0., -1.415, 0., 0.412, 1.454 + h, 0.406, IRON, 3.);
    f.box3(s, 0., -0.282, 0.203, 0.312, h + 0.198, 0.044, CREAM, 3.);
    for j in 0..(h * 10.) as i32 {
        let w = if j % 10 == 0 {
            0.28
        } else if j % 5 == 0 {
            0.196
        } else {
            0.108
        };
        f.box3(
            s,
            -0.14 + w * 0.5,
            j as f32 * 0.1,
            0.233,
            w,
            0.043,
            0.026,
            if j % 10 < 5 { OXIDE } else { TAR },
            3.,
        );
    }
    f.box3(s, 0., h, 0., 0.59, 0.2, 0.551, BLUE, 3.);
    f.box3(s, 0., h + 0.034, 0.263, 0.487, 0.079, 0.048, ctl::CYAN, 74.);
    // Arm of the ultrasonic head faces down over open water.
    f.box3(s, 0., h - 0.457, 0.576, 0.122, 0.117, 0.936, IRON, 3.);
    f.cyl(s, 0., h - 0.612, 0.942, 0.122, 0.31, GOLD, 3., 8, 0.141, 1.);
    duct(
        s,
        &[
            f.pt(0., h - 0.388, 0.964),
            f.pt(0., h - 0.266, 0.982),
            f.pt(0., h - 0.266, -0.214),
            f.pt(0., h - 0.266, -2.075),
            f.pt(0., h - 0.623, -2.075),
        ],
        0.038,
        TAR,
    );
}

// The customs shutter faces the transfer apron. Clearance on each side
// allows a loaded trolley to pass under the overhead scanner.
pub fn customs(s: &mut MeshStream, b: &SolvedBuilding) {
    let east = |e: &crate::wfc_solver::ExtEdge| local_to_world_xf(&b.xform, e.wx, e.wz)[0];
    let Some(e) = b
        .edges
        .iter()
        .filter(|e| e.has_door)
        .max_by(|a, c| east(a).total_cmp(&east(c)))
    else {
        return;
    };
    let [x, z] = local_to_world_xf(&b.xform, e.wx, e.wz);
    let f = Frame::new(
        x,
        b.base_y,
        z,
        (e.dir.dx as f32).atan2(e.dir.dz as f32) + b.xform.angle,
        1.,
    );
    for sign in [-1., 1.] {
        let side = ctl::at(f, sign * 1.592, 0., 0.);
        side.box3(s, 0., 0., 0.116, 0.434, 3.874, 0.293, BLUE, 3.);
        side.box3(s, 0., 0.214, 0.237, 0.286, 0.849, 0.177, TAR, 3.);
        side.box3(s, 0., 1.28, 0.278, 0.064, 1.748, 0.037, ctl::CYAN, 74.);
        bar(
            s,
            ctl::at(side, 0., 0., 0.143),
            [0., 3.24],
            [-0.511 * sign, 3.915],
            0.374,
            0.311,
            BLUE,
        );
    }
    f.box3(s, 0., 3.664, 0.507, 3.83, 0.393, 1.148, BLUE, 3.);
    f.box3(s, 0., 3.617, 1.062, 3.777, 0.109, 0.122, INK, 3.);
    ctl::reader(s, ctl::at(f, 0., 3.838, 1.085), 2.409, ctl::LASER);
    for sign in [-1., 1.] {
        let p = f.local(1.486 * sign, 0., 0., -FRAC_PI_2, 1.);
        bar(s, p, [0., 4.452], [0.987, 4.012], 0.042, 0.055, IRON);
    }
    // Clear the compressor below the repeater. Keep the readout visible
    // from the transfer apron when looking across the scanner.
    let plaque = ctl::at(f, 0., 4.198, 0.864);
    ctl::case(s, plaque, 3.835, 0.677, 0.207, SLATE);
    crate::mesh_builder::sign_letters(s, plaque, "BONDED STORES", 0., 0.215, CREAM, 3.503);
    let repeater = ctl::at(f, -2.587, 2.408, 0.);
    ctl::case(s, repeater, 0.772, 1.913, 0.178, BLUE);
    repeater.box3(s, 0., -0.817, 0.18, 0.56, 1.614, 0.034, INK, 3.);
    for k in 0..14 {
        let y = 0.106 * k as f32 - 0.721;
        repeater.box3(
            s,
            -0.054,
            y,
            0.221,
            0.302,
            0.065,
            0.026,
            if k < 8 { ctl::CYAN } else { IRON },
            if k < 8 { 74. } else { 3. },
        );
        repeater.box3(s, 0.159, y, 0.222, 0.067, 0.025, 0.022, CHALK, 3.);
    }
    duct(
        s,
        &[
            f.pt(-2.57, 1.529, 0.071),
            f.pt(-2.57, 0.48, 0.085),
            f.pt(-2.57, 0.48, -0.156),
        ],
        0.036,
        TAR,
    );
    // Lifebuoy on a fixed bracket between the next pair of stanchions.
    let ring = ctl::at(f, 3.614, 1.763, 0.168);
    ring.box3(s, 0., -0.396, -0.112, 0.122, 0.872, 0.136, IRON, 3.);
    for j in 0..24 {
        let p = |i: i32| {
            let (a, b) = (i as f32 * PI / 12.).sin_cos();
            [a * 0.396, b * 0.396]
        };
        bar(
            s,
            ring,
            p(j),
            p(j + 1),
            0.109,
            0.124,
            if j % 6 < 2 { CHALK } else { ctl::ORANGE },
        );
    }
}
