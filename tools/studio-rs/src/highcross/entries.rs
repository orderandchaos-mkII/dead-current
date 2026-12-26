//! Street addresses you can pick out from the opposite kerb. The
//! forward edge is the public door, measured from the cladding face.
//! Each colonnade has a route on its outer side as well as under the roof.
use super::*;

struct Entrance {
    x: f32,
    z: f32,
    yaw: f32,
    span: f32,
    projection: f32,
    address: &'static str,
}
const ENTRIES: &[Entrance] = &[
    Entrance { x: 22., z: -112.5, yaw: -EAST, span: 7.321, projection: 3.246, address: "C01" },
    Entrance { x: -22.5, z: -100.5, yaw: EAST, span: 9.153, projection: 3.197, address: "C03" },
];

// The two recessed entrances provide their own light. Blank off the
// standard amber lens at the lintel so it cannot compete with the tube.
pub(super) fn fitted_lintel(address: &str, [x, _, z]: [f32; 3]) -> bool {
    ENTRIES.iter().any(|e| e.address == address && (x - e.x).abs() < 1.3 && (z - e.z).abs() < 1.3)
}

pub(super) fn shelter() -> impl Iterator<Item = [f32; 5]> {
    ENTRIES.iter().map(|p| {
        let [x, _, z] = Frame::new(p.x, 0., p.z, p.yaw, 1.).pt(0., 0., p.projection * 0.5);
        [x, z, p.span, p.projection, p.yaw]
    })
}

// Rubine folded aluminium returns. The original metal leaves and their
// card reader still move in the throat of the opening.
fn signal(s: &mut MeshStream, f: Frame, w: f32, d: f32) {
    let red = RUBINE;
    let shadow = tint(RUBINE, 0.39);
    f.box3(s, 0., 2.693, d * 0.5, w, 0.641, d, red, 115.);
    for side in [-1., 1.] {
        f.box3(s, side * 1.873, 0., 0.437, 1.234, 2.887, 0.833, red, 115.);
        f.box3(s, side * 2.264, 0., 1.454, 0.482, 2.694, 2.397, shadow, 115.);
        f.box3(s, side * 2.963, 0., 1.529, 0.283, 2.717, 2.507, red, 115.);
    }
    if s.recording() {
        return;
    }
    // Conceal the redundant flanking service panels behind the new plinth.
    for side in [-1., 1.] {
        f.box3(s, side * 3.167, 0.054, 0.177, 2.547, 2.643, 0.389, STEEL, 115.);
        grille(s, run(f, side * 3.866, 0.393, 0.457, 0.), 0.884, 1.865, 12);
    }
    f.box3(s, 0., 3.293, d * 0.5, w + 0.135, 0.176, d + 0.116, STEEL, 3.);
    f.box3(s, 0., 3.138, d + 0.026, w - 0.202, 0.063, 0.052, shadow, 3.);
    f.box3(s, 0., 2.916, d + 0.019, 2.911, 0.111, 0.059, INK, 3.);
    f.box3(s, 0., 2.653, d * 0.47, w - 0.214, 0.063, d * 0.87, INK, 0.);
    for x in -7..=7 {
        f.box3(s, x as f32 * 0.457, 2.594, 1.529, 0.179, 0.114, 2.682, shadow, 115.);
    }
    for side in [-1., 1.] {
        for (x, l) in [(2.264, 2.672), (2.963, 2.833)] {
            let u = side * x;
            f.box3(s, u, 0.036, l - 0.035, 0.376, 2.711, 0.147, red, 115.);
            f.box3(s, u, 0.012, l - 0.275, 0.419, 0.294, 0.714, INK, 3.);
            f.box3(s, u, 2.227, l + 0.041, 0.217, 0.187, 0.046, CHALK, 0.);
        }
        f.box3(s, side * 1.282, 0.093, 0.874, 0.177, 2.481, 0.063, INK, 3.);
        f.box3(s, side * 1.282, 0.257, 0.924, 0.087, 2.281, 0.038, CHALK, 3.);
        f.box3(s, side * 1.917, 0.092, 1.999, 0.078, 2.421, 0.109, red, 3.);
        f.box3(s, side * 1.917, 1.16, 1.735, 0.078, 0.096, 1.668, red, 3.);
        f.box3(s, side * 1.653, 0.079, 0.875, 0.482, 0.19, 0.099, STEEL, 3.);
    }
    plate(s, run(f, 1.711, 1.671, 0.889, 0.), 45, 0.558, 0.27, false);
    plate(s, run(f, -1.721, 1.671, 0.889, 0.), 37, 0.562, 0.273, false);
    batten(s, run(f, 0., 2.493, 2.662, 0.), 1.987, [1., 0.124, 0.139]);
    batten(s, run(f, 0., 2.479, 0.472, 0.), 1.648, TUBE);
    // Low-profile studs delineate the threshold but don't form a step.
    f.box3(s, 0., 0.008, 1.889, 3.782, 0.022, 2.124, STEEL, 118.);
    f.box3(s, 0., 0.016, d, 3.834, 0.026, 0.632, OCHRE, 117.);
    for x in [-3.36, 3.36] {
        f.box3(s, x, 2.726, d + 0.013, 0.047, 0.571, 0.051, INK, 0.);
    }
}

fn archive(s: &mut MeshStream, f: Frame, w: f32, d: f32) {
    f.box3(s, 0., 3.003, d * 0.5, w, 0.39, d, CEMENT, 113.);
    for side in [-1., 1.] {
        if side < 0. {
            marked_pier(s, f, [-3.468, 0.284, 1.906], [1.139, 2.61, 2.372], false, 2, RUBINE);
            f.box3(s, -3.468, 2.89, 1.906, 1.16, 0.215, 2.414, STEEL, 113.);
        } else {
            for step in 0..2 {
                let x = side * (3.118 + step as f32 * 0.688);
                f.box3(s, x, 0., 1.907, 0.419, 3.067, 2.372, CEMENT, 113.);
            }
        }
        f.box3(s, side * 3.102, 0., 0.194, 2.944, 3.148, 0.438, TEAL, 115.);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 3.369, d * 0.5, w + 0.251, 0.188, d + 0.127, TEAL, 115.);
    f.box3(s, 0., 2.75, 0.262, 5.471, 0.359, 0.347, TEAL, 115.);
    for side in [-1., 1.] {
        let screen = run(f, side * 2.223, 0., 0.407, 0.);
        for j in 0..6 {
            screen.box3(s, (j as f32 - 2.5) * 0.205, 0.236, 0.085, 0.084, 2.547, 0.222, STEEL, 3.);
        }
        f.box3(s, side * 3.469, 0.065, 1.955, 1.197, 0.259, 2.408, STEEL, 3.);
        if side > 0. {
            f.box3(s, side * 3.47, 1.571, 3.147, 1.194, 0.127, 0.052, RUBINE, 3.);
            f.box3(s, side * 3.469, 2.28, 3.18, 1.209, 0.369, 0.094, TEAL, 3.);
        }
    }
    batten(s, run(f, 0., 2.788, 1.956, 0.), 3.11, TUBE);
    for u in -2..=2 {
        f.box3(s, u as f32 * 1.381, 2.894, 1.67, 0.267, 0.147, 2.967, STEEL, 113.);
    }
    f.box3(s, 0., 0.011, d, 5.771, 0.026, 0.641, CHALK, 117.);
}

pub(super) fn build(s: &mut MeshStream, solved: &SolvedScene) {
    for p in ENTRIES {
        let b = solved
            .buildings
            .iter()
            .find(|b| b.occupant.is_some_and(|t| t.door_code() == p.address))
            .expect("Highcross address");
        let f = Frame::new(p.x, b.base_y, p.z, p.yaw, 1.);
        match p.address {
            "C01" => signal(s, f, p.span, p.projection),
            _ => archive(s, f, p.span, p.projection),
        }
        let number = addresses::BOOK.iter().position(|a| a.tenant.id == b.id).unwrap();
        tenant(s, run(f, 0., if p.address == "C01" { 2.704 } else { 2.789 }, p.projection + 0.136, 0.), number, 2.382);
    }
}
