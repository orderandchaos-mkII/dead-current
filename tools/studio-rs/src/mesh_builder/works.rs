//! Working parts for the municipal buildings. See art/districts/after-dark/*-works.png.
//! The same local coordinates are used by the Studio brush and both game clients.
use super::{Frame, MeshStream};
use crate::catalogue::palette::*;
use crate::landmarks::{bar, controls as ctl, disc};
use crate::wfc_solver::{ForecourtGeom, SolvedBuilding};
use std::f32::consts::{FRAC_PI_2, PI};

type Colour = [f32; 3];
const SAFETY: Colour = [0.97, 0.30, 0.053];
const BRASS: Colour = [0.79, 0.51, 0.20];
const AMBER: Colour = [0.98, 0.52, 0.14];
const GLASS: Colour = [0.15, 0.51, 0.43];

fn fitting(f: Frame, x: f32, y: f32, z: f32) -> Frame {
    f.local(x, y, z, 0., 2.)
}

// The vehicle travels parallel to the window. A continuous slot surrounds
// the steel deck. Both lights and their foundations sit beyond the kerbs.
pub(super) fn scale(s: &mut MeshStream, f: Frame, fc: &ForecourtGeom) {
    let (l, w) = (fc.cw, fc.cd);
    let y = 0.167;
    f.box3(
        s,
        0.,
        -0.37,
        0.,
        l + 3.85,
        0.37 + y,
        w + 1.994,
        [0.345, 0.355, 0.368],
        55.,
    );
    f.box3(s, 0., y, 0., l + 0.114, 0.018, w + 0.106, INK, 3.);
    let plate = fitting(f, 0., y + 0.018, 0.);
    plate.box3(s, 0., 0., 0., l, 0.019, w, SLATE, 3.);
    for i in -2..=2 {
        let p = fitting(plate, i as f32 * 3., 0.019, 0.);
        p.box3(s, 0., 0., 0., 2.965, 0.008, w - 0.105, [0.193, 0.244, 0.286], 3.);
        for a in [-1., 1.] {
            // Tyre paths, lifting covers and recessed screw heads.
            p.box3(s, 0., 0.008, a * 0.93, 2.963, 0.006, 0.498, [0.154, 0.193, 0.236], 3.);
            p.box3(s, 0., 0.009, a * 1.48, 2.962, 0.006, 0.172, ZINC, 3.);
            for x in [-1.39, 1.39] {
                p.box3(s, x, 0.013, a * 1.48, 0.073, 0.013, 0.066, TAR, 3.);
            }
        }
    }
    for sign in [-1., 1.] {
        let end = plate.local(0., 0., 0., if sign > 0. { 0. } else { PI }, 1.);
        end.box3(s, 0., 0.003, w * 0.5 + 0.209, l + 0.66, 0.012, 0.151, GOLD, 13.);
        end.box3(s, l * 0.5 + 0.328, 0.003, 0., 0.13, 0.014, w + 0.594, GOLD, 13.);
        for x in [-6.97, 0., 6.97] {
            let hatch = fitting(end, x, 0.028, w * 0.5 - 0.39);
            hatch.box3(s, 0., 0., 0., 0.696, 0.015, 0.54, INK, 3.);
            hatch.box3(s, 0., 0.014, 0., 0.633, 0.017, 0.472, IRON, 3.);
            hatch.box3(s, 0., 0.029, 0.124, 0.192, 0.012, 0.054, TAR, 3.);
        }
        for k in 0..8 {
            let x = l * 0.5 + 0.448;
            let z = k as f32 * 0.452 - 1.81;
            let pt = |a, b| end.pt(x + a, 0.006, z + b);
            s.quad(
                pt(0., 0.),
                pt(0., 0.22),
                pt(0.52, 0.44),
                pt(0.52, 0.22),
                OCHRE,
                13.,
                1.,
                None,
            );
        }
    }
    plate.box3(s, -l * 0.5 - 1.52, 0., 0., 0.208, 0.018, w + 0.74, CHALK, 13.);
    // Paired axle readers look inwards across the approach. An empty
    // deck reads zero. The small green studs mark the edges in blackout.
    for side in [-1., 1.] {
        for k in -5..=5 {
            let x = k as f32 * 1.361;
            let z = side * (0.5 * w + 0.226);
            plate.box3(s, x, 0.017, z, 0.342, 0.032, 0.191, INK, 3.);
            plate.box3(s, x, 0.049, z, 0.234, 0.018, 0.116, ctl::CYAN, 74.);
        }
    }
    for [x, z] in fc.signals() {
        let p = f.local(x, 0.157, z, if z < 0. { 0. } else { PI }, 1.);
        p.box3(s, 0., -0.19, 0., 1.308, 0.29, 0.833, SLATE, 3.);
        p.box3(s, 0., 0.093, 0., 1.206, 0.081, 0.786, SAFETY, 3.);
        let shape = [[-0.547, 0.16], [0.543, 0.16], [0.431, 2.329], [-0.044, 2.329]];
        for j in 0..4 {
            let at = |j: usize, z| p.pt(shape[j % 4][0], shape[j % 4][1], z);
            s.quad(
                at(j, -0.344),
                at(j + 1, -0.344),
                at(j + 1, 0.344),
                at(j, 0.344),
                ctl::SHELL,
                3.,
                1.,
                None,
            );
            let z = if j % 2 == 0 { 0.344 } else { -0.344 };
            if j < 2 {
                s.quad(
                    at(0, z),
                    at(1, z),
                    at(2, z),
                    at(3, z),
                    if j == 0 { SLATE } else { BRINE },
                    3.,
                    1.,
                    None,
                );
            }
        }
        ctl::reader(s, fitting(p, 0.03, 1.135, 0.343), 0.828, ctl::LASER);
        ctl::grille(s, fitting(p, 0.177, 1.909, 0.347), 0.362, 0.236, 6, ZINC);
        ctl::case(s, fitting(p, -0.065, 0.553, 0.346), 0.494, 0.459, 0.096, IRON);
        for q in [-0.15, 0.] {
            p.cyl(s, q, 0.163, 0.394, 0.033, 0.182, TAR, 3., 6, 0.033, 1.);
        }
        p.box3(
            s,
            0.143,
            2.313,
            0.,
            0.282,
            0.067,
            0.49,
            if z > 0. { GOLD } else { ctl::CYAN },
            74.,
        );
    }
}

// Steel casements and a document hatch, with the number display visible
// from the cab. The central doorway and the full width of the deck stay free.
pub(super) fn weigh_window(s: &mut MeshStream, f: Frame, display: bool) {
    for x in [-1.209, -0.59, 0., 0.59, 1.209] {
        f.box3(s, x, 0.698, 0.024, 0.071, 2.051, 0.168, TAR, 3.);
    }
    for y in [0.8, 1.12, 2.21, 2.68] {
        f.box3(s, 0., y, 0.063, 2.52, 0.077, 0.132, SLATE, 3.);
    }
    f.box3(s, 0., 0.68, 0.137, 2.697, 0.119, 0.337, ctl::SHELL, 3.);
    f.box3(s, 0., 2.82, 0.349, 3., 0.221, 0.925, SLATE, 3.);
    f.box3(s, 0., 2.773, 0.58, 2.28, 0.076, 0.138, [0.529, 0.381, 0.185], 74.);
    for x in [-1.32, 1.32] {
        let p = f.local(x, 0., 0., -FRAC_PI_2, 1.);
        bar(s, p, [0.076, 0.87], [0.586, 2.81], 0.186, 0.148, ctl::SHELL);
    }
    if display {
        ctl::case(s, fitting(f, 0., 1.69, 0.066), 2.169, 0.846, 0.143, IRON);
        f.box3(s, 0., 1.379, 0.214, 1.987, 0.592, 0.059, TAR, 3.);
        crate::mesh_builder::sign_letters(s, f, "00000 KG", 1.71, 0.256, ctl::PHOSPHOR, 1.95);
    } else {
        f.box3(s, -0.307, 0.878, 0.179, 0.867, 0.074, 0.511, BRINE, 3.);
        f.box3(s, -0.317, 0.965, 0.127, 0.738, 0.077, 0.114, INK, 3.);
    }
}

// The taking-in bay is aligned with one existing shutter, with an upper
// loading door, a stowed pallet arm and the cables for its scanner.
pub(super) fn mill_window(s: &mut MeshStream, f: Frame, level: f32, lit: bool) {
    let p = fitting(f, 0., level, 0.);
    p.box3(
        s,
        0.,
        0.84,
        -0.103,
        2.244,
        2.791,
        0.09,
        if lit { [0.352, 0.257, 0.197] } else { GLASS },
        if lit { 89. } else { 59. },
    );
    for x in [-1.103, -0.55, 0., 0.55, 1.103] {
        p.box3(s, x, 0.842, -0.069, 0.056, 2.789, 0.19, TAR, 3.);
    }
    for i in 0..6 {
        p.box3(s, 0., 0.839 + 0.554 * i as f32, -0.059, 2.269, 0.043, 0.212, SLATE, 3.);
    }
    for y in [0.719, 3.638] {
        p.box3(s, 0., y, 0.076, 2.472, 0.12, 0.218, ZINC, 55.);
    }
    p.box3(s, 0., 0.853, -0.211, 2.217, 2.755, 0.064, GLASS, 59.);
    p.box3(s, 0., 0.843, -0.259, 0.048, 2.811, 0.055, SLATE, 3.);
    for y in [1.431, 2.471] {
        p.box3(s, 0., y, -0.26, 2.236, 0.046, 0.054, TAR, 3.);
    }
    if lit {
        p.box3(s, 0., 3.193, -0.037, 1.587, 0.055, 0.071, ctl::CYAN, 74.);
    }
}

pub(super) fn mill_bay(s: &mut MeshStream, f: Frame, y: f32) {
    f.box3(s, 0., y, 0.159, 2.58, 3.625, 0.384, INK, 3.);
    for i in 0..17 {
        f.box3(s, 0., y + 0.15 + i as f32 * 0.189, 0.364, 2.324, 0.166, 0.074, ZINC, 3.);
    }
    for x in [-1.354, 1.354] {
        f.box3(s, x, 0.073, 0.174, 0.274, y + 3.795, 0.438, SLATE, 3.);
        f.box3(s, x, 0.21, 0.404, 0.139, 1.156, 0.097, SAFETY, 3.);
        for j in 0..3 {
            f.box3(
                s,
                x + j as f32 * 0.052 - 0.05,
                1.623,
                0.401,
                0.022,
                y + 1.738,
                0.029,
                INK,
                3.,
            );
        }
    }
    for h in [y - 0.834, y + 3.337] {
        f.box3(s, 0., h, 0.257, 2.722, 0.437, 0.573, SLATE, 3.);
        ctl::reader(s, fitting(f, 0., h + 0.207, 0.545), 1.683, ctl::LASER);
    }
    for (k, c) in [GOLD, TEAL, MINT].into_iter().enumerate() {
        f.box3(
            s,
            1.353,
            1.89 + k as f32 * 0.235,
            0.425,
            0.211,
            0.169,
            0.106,
            c,
            if k == 2 { 74. } else { 3. },
        );
    }
    let boom = fitting(f, -1.269, y + 2.821, 0.314);
    boom.box3(s, 0., -0.628, 0.189, 0.367, 0.931, 0.51, OCHRE, 3.);
    boom.box3(s, 0., -0.29, 1.35, 0.235, 0.31, 2.37, SAFETY, 3.);
    boom.cyl(s, 0., -0.427, 2.51, 0.201, 0.533, IRON, 3., 10, 0.201, 1.);
    boom.box3(s, 0.627, -0.251, 2.51, 1.371, 0.273, 0.202, GOLD, 3.);
    boom.box3(s, 1.25, -0.75, 2.51, 0.143, 0.754, 0.189, SLATE, 3.);
    boom.box3(s, 1.25, -0.786, 2.51, 1.078, 0.191, 0.509, SAFETY, 3.);
    boom.box3(s, 1.25, -0.814, 2.51, 0.895, 0.063, 0.452, TAR, 3.);
}

fn rack(s: &mut MeshStream, f: Frame) {
    for j in 0..3 {
        let h = 3.48 + j as f32 * 0.17;
        f.box3(s, 0., h, 0.73, 5.92, 0.10, 0.14, SAFETY, 3.);
        f.box3(s, 0., h, 0.28, 5.88, 0.085, 0.42, SLATE, 3.);
    }
    for i in -2..=2 {
        let side = f.local(i as f32 * 1.42, 3.44, 0., -FRAC_PI_2, 2.);
        side.box3(s, 0.42, -0.06, 0., 0.87, 0.09, 0.12, OCHRE, 3.);
        side.box3(s, 0.85, 0., 0., 0.07, 0.49, 0.12, OCHRE, 3.);
        bar(s, side, [0., -0.39], [0.65, 0.], 0.09, 0.10, SLATE);
    }
    f.box3(s, 0., 3.29, 0.62, 2.38, 0.075, 0.1, MINT, 74.);
}

pub(super) fn sampling(s: &mut MeshStream, f: Frame, h: f32) {
    // An enclosed grain analyser on the dry side of the loading door.
    // Two pneumatic pipes carry sample and return to the bin manifold.
    let p = fitting(f, 1.907, 0., 0.);
    ctl::case(s, fitting(p, 0., 1.536, 0.), 0.947, 1.764, 0.246, BRINE);
    ctl::crt(
        s,
        fitting(p, 0., 1.771, 0.244),
        0.738,
        0.582,
        ctl::Image::Levels,
        ctl::PHOSPHOR,
    );
    ctl::reader(s, fitting(p, 0., 1.164, 0.236), 0.603, ctl::ORANGE);
    for side in [-1., 1.] {
        let x = 0.204 * side;
        crate::landmarks::duct(
            s,
            &[
                p.pt(x, 2.282, 0.097),
                p.pt(x, h - 0.734, 0.097),
                p.pt(x, h - 0.415, -0.213),
            ],
            0.085,
            ZINC,
        );
        p.cyl(s, x, h - 1.437, 0.097, 0.124, 0.109, IRON, 3., 8, 0.124, 2.);
    }
    f.box3(s, 0., 3.295, 0.291, 2.991, 0.176, 0.731, SLATE, 3.);
    ctl::reader(s, fitting(f, 0., 3.391, 0.544), 2.83, ctl::LASER);
}

fn water_column(s: &mut MeshStream, f: Frame, h: f32) {
    let top = h - 0.354;
    for (i, colour) in [SAFETY, CREAM].into_iter().enumerate() {
        let x = i as f32 * 1.09 - 1.12;
        let end = top - i as f32 * 1.41;
        crate::landmarks::duct(
            s,
            &[
                f.pt(x, 1.04, -0.14),
                f.pt(x, 1.04, 0.096),
                f.pt(x, 1.198, 0.304),
                f.pt(x, end - 0.159, 0.304),
                f.pt(x, end, 0.096),
                f.pt(x, end, -0.165),
            ],
            0.181,
            colour,
        );
        for y in [1.04, end] {
            let joint = fitting(f, x, y, -0.01);
            disc(s, joint, 0.24, 0.24, colour, 3., 12);
            disc(s, fitting(joint, 0., 0., 0.235), 0.207, 0.08, colour, 3., 12);
        }
        for j in 0..3 {
            f.cyl(
                s,
                x,
                1.38 + j as f32 * (end - 1.92) * 0.5,
                0.304,
                0.215,
                0.10,
                IRON,
                3.,
                12,
                0.215,
                1.,
            );
        }
    }
    let t = fitting(f, 1.1, 0., 0.05);
    t.box3(s, 0., 0.62, 0., 0.88, h - 0.84, 0.38, BRASS, 3.);
    t.box3(s, 0., 0.82, 0.205, 0.58, h - 1.24, 0.08, SLATE, 3.);
    t.box3(s, 0., 0.86, 0.26, 0.46, (h - 1.3) * 0.71, 0.052, GLASS, 74.);
    for j in 0..13 {
        t.box3(
            s,
            -0.21,
            0.94 + (h - 1.5) * j as f32 / 12.,
            0.30,
            if j % 4 == 0 { 0.42 } else { 0.21 },
            0.047,
            0.03,
            CHALK,
            3.,
        );
    }
}

fn saw(s: &mut MeshStream, f: Frame) {
    // A weather hood over the loading door and the presence detectors on
    // each jamb. The cutting equipment and its operator stay indoors.
    let p = fitting(f, 0., 3.655, 0.);
    p.box3(s, 0., 0., 0.42, 3.404, 0.155, 1.239, SLATE, 3.);
    p.box3(s, 0., 0.034, 1.034, 3.47, 0.137, 0.106, SAFETY, 3.);
    p.box3(s, 0., -0.072, 0.894, 2.29, 0.075, 0.15, INK, 3.);
    p.box3(s, 0., -0.095, 0.899, 2.115, 0.033, 0.092, ctl::CYAN, 74.);
    for sign in [-1., 1.] {
        let brace = f.local(1.343 * sign, 0., 0., -FRAC_PI_2, 1.);
        bar(s, brace, [0., 4.27], [0.919, 3.789], 0.079, 0.082, IRON);
        let gate = fitting(f, 1.397 * sign, 0., 0.);
        gate.box3(s, 0., 0.151, 0.125, 0.146, 1.69, 0.235, INK, 3.);
        gate.box3(s, 0., 0.62, 0.244, 0.063, 1.091, 0.037, ctl::LASER, 74.);
        gate.box3(s, 0., 0., 0.128, 0.224, 0.51, 0.267, SAFETY, 3.);
    }
}

pub(super) fn monorail(s: &mut MeshStream, f: Frame, h: f32) {
    // A travelling block over the engine bay. The hook is stowed above
    // the rolling shutter with space for a trailer to pass under it.
    if h < 4.09 {
        return;
    }
    let beam = fitting(f, 0., (h - 0.24).min(4.88), 0.);
    beam.box3(s, 0., -0.151, 1.251, 0.123, 0.303, 3.245, SAFETY, 3.);
    for y in [-0.205, 0.152] {
        beam.box3(s, 0., y, 1.251, 0.411, 0.067, 3.255, SAFETY, 3.);
    }
    beam.box3(s, 0., -0.274, 2.888, 0.464, 0.591, 0.148, IRON, 3.);
    beam.box3(s, 0., -0.121, 2.961, 0.329, 0.086, 0.034, ctl::LASER, 74.);
    for k in [-1., 1.] {
        beam.box3(s, k * 1.193, -0.158, 0.073, 0.309, 0.398, 0.228, SLATE, 3.);
        crate::landmarks::duct(
            s,
            &[beam.pt(k * 1.184, 0.005, 0.082), beam.pt(0., 0.004, 2.193)],
            0.057,
            SLATE,
        );
    }
    let block = fitting(beam, 0., -0.451, 2.146);
    for sign in [-1., 1.] {
        let truck = block.local(sign * 0.24, 0., 0., FRAC_PI_2 * sign, 1.);
        truck.box3(s, 0., -0.057, 0., 0.831, 0.603, 0.093, SAFETY, 3.);
        for x in [-0.235, 0.235] {
            disc(s, fitting(truck, x, 0.396, -0.127), 0.118, 0.218, INK, 3., 10);
            disc(s, fitting(truck, x, 0.396, 0.085), 0.065, 0.024, ZINC, 3., 8);
        }
        block.cyl(s, sign * 0.089, -0.474, 0., 0.018, 0.492, TAR, 3., 7, 0.018, 2.);
    }
    block.box3(s, 0., -0.083, 0., 0.599, 0.273, 0.651, SAFETY, 3.);
    ctl::grille(s, fitting(block, 0., 0.041, 0.33), 0.471, 0.193, 4, SLATE);
    disc(s, fitting(block, 0., -0.53, -0.094), 0.141, 0.193, GOLD, 3., 12);
    let hook = [
        [0., -0.634],
        [0., -0.73],
        [0.092, -0.78],
        [0.094, -0.852],
        [0., -0.918],
        [-0.093, -0.892],
        [-0.113, -0.786],
    ];
    for p in hook.windows(2) {
        bar(s, block, p[0], p[1], 0.044, 0.054, ZINC);
    }
}

fn hydraulics(s: &mut MeshStream, f: Frame) {
    // Gate position indicators fed through two steel conduits.
    let unit = fitting(f, 0., 3.71, 0.);
    ctl::case(s, unit, 2.72, 0.734, 0.26, OXIDE);
    for sign in [-1., 1.] {
        let p = fitting(unit, sign * 0.637, 0., 0.263);
        ctl::crt(s, p, 1.091, 0.478, ctl::Image::Levels, ctl::PHOSPHOR);
        crate::landmarks::duct(
            s,
            &[
                unit.pt(sign * 1.19, 0., 0.102),
                unit.pt(sign * 1.587, 0., 0.102),
                unit.pt(sign * 1.587, -2.86, 0.102),
                unit.pt(sign * 1.587, -2.86, -0.112),
            ],
            0.046,
            IRON,
        );
    }
}

fn intake(s: &mut MeshStream, f: Frame) {
    // Hooded louvres protect the motor bay from spray.
    let hood = fitting(f, 0., 3.598, 0.);
    hood.box3(s, 0., -0.104, 0.476, 3.982, 0.172, 1.109, BRINE, 3.);
    hood.box3(s, 0., -0.18, 0.916, 3.139, 0.085, 0.089, ctl::CYAN, 74.);
    for sign in [-1., 1.] {
        let p = hood.local(sign * 1.465, 0., 0., -FRAC_PI_2, 2.);
        bar(s, p, [0., 0.697], [0.856, 0.081], 0.091, 0.106, SLATE);
    }
}

// The Exchange. Insulators protect the overhead telephone feeds.
fn ceramic(s: &mut MeshStream, f: Frame, c: Colour) {
    f.cyl(s, 0., 0., 0., 0.065, 0.81, IRON, 3., 8, 0.065, 2.);
    for n in 0..3 {
        f.cyl(s, 0., 0.1 + 0.21 * n as f32, 0., 0.17, 0.125, c, 3., 10, 0.10, 2.);
    }
}

fn cables(s: &mut MeshStream, f: Frame, h: f32) {
    f.box3(s, 0., 2.77, 0.3, 4.3, 0.54, 0.69, OXIDE, 3.);
    f.box3(s, 0., 2.65, 0.63, 2.4, 0.09, 0.15, AMBER, 74.);
    super::frontages::board(s, fitting(f, 0., 3.193, 0.764), "MERIDIAN", 5.71, 0.884, ctl::CYAN);
    let reader = fitting(f, 1.928, 1.461, 0.258);
    ctl::case(s, reader, 0.411, 0.84, 0.096, SLATE);
    reader.box3(s, 0., 0.151, 0.11, 0.316, 0.133, 0.062, ctl::PHOSPHOR, 74.);
    ctl::grille(s, fitting(reader, 0., -0.073, 0.109), 0.302, 0.177, 4, TAR);
    disc(s, fitting(reader, 0., -0.269, 0.096), 0.082, 0.052, SAFETY, 3., 12);
    for sign in [-1., 1.] {
        f.box3(s, sign * 1.92, 0., 0.11, 0.47, 2.78, 0.26, OXIDE, 3.);
        for i in 0..6 {
            f.box3(
                s,
                sign * (2.38 + 0.34 * i as f32),
                0.,
                0.045,
                0.107,
                h,
                0.138,
                SMOKE,
                55.,
            );
        }
        f.box3(s, sign * 1.92, 0., 0.105, 0.49, 0.28, 0.29, SLATE, 3.);
    }
    for j in -1..=1 {
        let x = j as f32 * 1.35;
        let top = x * 1.59 - 1.09;
        let end = fitting(f, x, 3.33, 0.39);
        end.box3(s, 0., -0.26, 0., 0.7, 0.52, 0.56, OCHRE, 3.);
        for n in 0..4 {
            end.box3(s, 0., n as f32 * 0.095 - 0.16, 0.3, 0.54, 0.037, 0.058, IRON, 3.);
        }
        let block = fitting(f, top, h + 0.18, -0.24);
        block.box3(s, 0., 0., 0., 1.31, 0.22, 1.27, SLATE, 3.);
        for side in [-1., 1.] {
            ceramic(s, fitting(block, side * 0.34, 0.21, 0.), CHALK);
            let curve = |t: f32| {
                let ease = t * t * (3. - 2. * t);
                [top + (x - top) * ease + side * 0.155, (h + 0.32) * (1. - t) + t * 3.48]
            };
            for n in 0..8 {
                bar(
                    s,
                    fitting(f, 0., 0., 0.39),
                    curve(n as f32 / 8.),
                    curve((n + 1) as f32 / 8.),
                    0.136,
                    0.155,
                    BRASS,
                );
            }
        }
    }
}

pub(super) fn entries(s: &mut MeshStream, b: &SolvedBuilding) {
    let key = b.spec.key();
    if b.spec.landmark.is_none() && key != "relay_hall" {
        return;
    }
    let r = &b.bounds;
    let h = b.style.story_height * b.style.max_floors as f32;
    for d in crate::wfc_solver::DIRS {
        let yaw = (d.dx as f32).atan2(d.dz as f32);
        let width = if d.dx == 0 { r.w } else { r.d };
        if width < 6. {
            continue;
        }
        let gap = |x: f32, z: f32| if d.dx == 0 { (x - r.cx).abs() } else { (z - r.cz).abs() };
        let bay = b
            .edges
            .iter()
            .filter(|e| e.dir.name == d.name && !e.is_party && !e.touches_building);
        if key == "pump_house" && width >= 9. {
            // The gauge and return lines belong on the uninterrupted flank.
            let mut panels = bay.clone().filter(|e| !e.has_door && gap(e.wx, e.wz) < 1.55);
            if let (Some(a), Some(c)) = (panels.next(), panels.next()) {
                let f = Frame::new((a.wx + c.wx) * 0.5, 0., (a.wz + c.wz) * 0.5, yaw, 1.);
                water_column(s, f, h);
            }
        }
        let Some(e) = bay
            .filter(|e| e.has_door || (key == "ferry_shed" && e.module == "roller_shutter"))
            .min_by(|a, b| {
                let rank = |e: &crate::wfc_solver::ExtEdge| {
                    gap(e.wx, e.wz)
                        + if key == "ferry_shed" && e.module != "roller_shutter" {
                            100.
                        } else {
                            0.
                        }
                };
                rank(a).total_cmp(&rank(b))
            })
        else {
            continue;
        };
        let f = Frame::new(e.wx, 0., e.wz, yaw, 1.);
        let room = width * 0.5 - gap(e.wx, e.wz);
        match key {
            "relay_09" => rack(s, f),
            "drain_works" if room >= 3.1 => intake(s, f),
            "red_sluice" if room >= 3.17 => hydraulics(s, f),
            "ferry_shed" if room >= 1.49 && e.module == "roller_shutter" => monorail(s, f, h),
            "tithe_barn" if room >= 2.7 && d.name == b.street_dir.name => sampling(s, f, h),
            "saw_mill" if room >= 2.8 => saw(s, f),
            "relay_hall" => cables(s, f, h),
            _ => (),
        }
    }
}
