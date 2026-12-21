//! Arrival courts, freight elevator and recovery beacons. See auto-streets.png.
//! Keep the live lamps, lifting shutter and the usable pad clear.
use super::{
    bar,
    controls::{at, case, crt, grille, Image, CYAN, ORANGE, SHELL},
    disc, duct,
};
use crate::catalogue::palette::*;
use crate::mesh_builder::{sign_letters, Frame, MeshStream};
use std::f32::consts::{FRAC_PI_2, PI};

pub(crate) fn lift(s: &mut MeshStream, f: Frame, number: usize) {
    let stripe = [0.092, 0.354, 0.412];
    for sign in [-1., 1.] {
        let p = at(f, 1.412 * sign, 0., 1.524);
        // Recess the guides within the two solid side jambs. The first
        // 2.52 metres between them belong to the moving shutter.
        p.box3(s, 0., 0.01, 0.014, 0.29, 2.953, 0.074, TAR, 3.);
        p.cyl(s, 0., 0.172, 0.061, 0.081, 2.721, ZINC, 3., 12, 0.081, 1.);
        for y in [0.107, 2.582] {
            case(s, at(p, 0., y + 0.156, -0.073), 0.288, 0.391, 0.241, ORANGE);
            disc(s, at(p, 0., y + 0.154, 0.159), 0.064, 0.036, IRON, 3., 8);
        }
        for y in [0.627, 1.532, 2.326] {
            p.cyl(s, 0., y, 0.041, 0.104, 0.074, SLATE, 3., 9, 0.104, 1.);
        }
        let side = f.local(sign * 1.529, 0., 0., sign * FRAC_PI_2, 1.);
        for i in 0..3 {
            let a = at(side, -1.01 + i as f32 * 1.004, 0., 0.);
            case(s, at(a, 0., 1.634, -0.018), 0.997, 3.171, 0.055, SHELL);
            a.box3(s, 0., 0.095, 0.028, 0.966, 0.61, 0.039, stripe, 3.);
            a.box3(s, 0., 1.573, 0.023, 0.989, 0.328, 0.038, stripe, 3.);
            a.box3(s, 0., 1.419, 0.023, 0.989, 0.065, 0.04, stripe, 3.);
            if i == 1 {
                grille(s, at(a, 0., 2.476, 0.046), 0.811, 0.461, 7, SLATE);
            }
        }
        let q = at(side, 0., 0., 0.069);
        duct(
            s,
            &[
                q.pt(0.789, 0., 0.),
                q.pt(0.789, 1.128, 0.),
                q.pt(0.476, 1.335, 0.),
                q.pt(0.433, 2.633, 0.),
                q.pt(0.77, 2.972, 0.),
                q.pt(0.77, 3.349, 0.),
                q.pt(0.77, 3.73, -0.352),
                q.pt(0.77, 3.731, -1.002),
            ],
            0.055,
            INK,
        );
        for y in [0.569, 1.896, 2.439] {
            q.box3(
                s,
                if y > 1. { 0.433 } else { 0.789 },
                y,
                -0.008,
                0.172,
                0.043,
                0.168,
                IRON,
                3.,
            );
        }
        // Cable drum and bolted bearing plates above the concrete head.
        let drum = f.local(0., 3.731, -0.701, sign * FRAC_PI_2, 1.);
        disc(s, drum, 0.259, 0.662, IRON, 3., 16);
        for i in 1..6 {
            disc(s, at(drum, 0., 0., i as f32 * 0.11), 0.266, 0.035, TAR, 3., 14);
        }
        case(s, at(drum, 0., 0., 0.608), 0.71, 0.668, 0.172, ORANGE);
        disc(s, at(drum, 0., 0., 0.768), 0.196, 0.106, ZINC, 3., 12);
        f.box3(s, sign * 0.68, 3.462, -0.713, 0.29, 0.115, 0.832, TAR, 3.);
        // Car rails and safety lamps show when the gate is called.
        let inside = f.local(sign * 1.258, 0., 0., -sign * FRAC_PI_2, 1.);
        inside.box3(s, 0., 0.064, 0.022, 2.642, 0.284, 0.064, SLATE, 3.);
        inside.box3(s, 0., 0.967, 0.041, 2.52, 0.073, 0.092, ORANGE, 3.);
        case(s, at(inside, 0., 1.524, -0.022), 0.556, 2.446, 0.117, IRON);
        for j in 0..11 {
            inside.box3(s, 0., 0.479 + j as f32 * 0.197, 0.118, 0.511, 0.061, 0.059, OCHRE, 3.);
        }
        inside.box3(s, 0., 2.677, 0.044, 1.727, 0.074, 0.108, [0.398, 0.687, 0.716], 74.);
    }
    // The timer-driven amber/green lens sits on the centre lintel at
    // Y 3.047, Z 1.752. No permanent lamp pretends the lift is active.
    case(s, at(f, 0., 3.452, 1.367), 3.225, 0.57, 0.289, SHELL);
    for x in [-0.958, 0.958] {
        grille(s, at(f, x, 3.443, 1.659), 0.805, 0.283, 4, SLATE);
        f.box3(s, x, 3.108, 1.562, 0.698, 0.038, 0.075, ORANGE, 3.);
    }
    crt(s, at(f, 0., 3.455, 1.65), 0.68, 0.516, Image::Down, CYAN);
    let rear = at(f, 0., 0., -1.358);
    case(s, at(rear, 0., 1.561, -0.014), 2.368, 2.873, 0.086, stripe);
    sign_letters(
        s,
        rear,
        &format!("L0{}", number + 1),
        1.681,
        0.085,
        [0.445, 0.881, 0.919],
        1.479,
    );
    grille(s, at(rear, 0., 0.624, 0.082), 1.179, 0.347, 5, SLATE);
    f.box3(s, 0., 0.027, 1.282, 2.469, 0.024, 0.198, TAR, 3.);
    for i in -5..=5 {
        let x = i as f32 * 0.211;
        let p = |a: f32, d| f.pt(x + a, 0.054, d);
        s.quad(
            p(-0.087, 1.368),
            p(0.012, 1.368),
            p(0.104, 1.198),
            p(0.005, 1.198),
            GOLD,
            3.,
            1.,
            None,
        );
    }
}

/// Two wound copper columns around a central ceramic discharge tube.
/// The live core and the control meter belong to the simulation.
pub(crate) fn projector(s: &mut MeshStream, f: Frame, base: f32, side: f32) {
    let body = [0.143, 0.339, 0.374];
    let copper = [0.751, 0.334, 0.131];
    let p = at(f, 0., base, 0.);
    p.box3(s, 0., -0.138, 0., 1.134, 0.377, 1.479, TAR, 3.);
    p.box3(s, 0., 0.146, 0., 1.08, 0.101, 1.438, ORANGE, 3.);
    case(
        s,
        at(f, 0., 0.621 + base * 0.5, -0.687),
        1.047,
        0.873 - base,
        1.374,
        body,
    );
    for z in [-0.431, 0.431] {
        let a = at(f, 0., 0., z);
        for (i, x) in [-0.33, 0.33].into_iter().enumerate() {
            a.cyl(s, x, 1.062, 0., 0.117, 2.267, TAR, 3., 10, 0.117, 1.);
            for j in 0..13 {
                let y = 1.326 + 0.149 * j as f32;
                a.cyl(
                    s,
                    x,
                    y,
                    0.,
                    0.145,
                    0.054,
                    if i == 0 { copper } else { OCHRE },
                    3.,
                    9,
                    0.139,
                    1.,
                );
            }
        }
        a.cyl(s, 0., 1.021, 0., 0.103, 2.344, SLATE, 3., 12, 0.103, 1.);
        for y in [1.039, 3.121] {
            a.cyl(s, 0., y, 0., 0.145, 0.232, ZINC, 3., 12, 0.133, 1.);
            a.cyl(s, 0., y + 0.096, 0., 0.151, 0.041, TAR, 3., 12, 0.151, 1.);
        }
    }
    f.box3(s, 0., 1.01, 0., 0.907, 2.462, 0.563, INK, 3.);
    for x in [-0.49, 0.49] {
        let a = f.local(x, 0., 0., x.signum() * FRAC_PI_2, 1.);
        case(s, at(a, 0., 2.199, -0.05), 1.209, 2.439, 0.125, SHELL);
        a.box3(s, 0., 1.201, 0.074, 1.032, 0.462, 0.037, body, 3.);
        grille(s, at(a, 0., 2.902, 0.076), 0.812, 0.349, 5, SLATE);
        a.box3(s, 0., 2.196, 0.08, 0.743, 0.092, 0.042, TAR, 3.);
        a.box3(s, 0., 2.218, 0.101, 0.662, 0.045, 0.036, [0.178, 0.633, 0.747], 74.);
    }
    case(s, at(f, 0., 3.399, -0.598), 1.115, 0.308, 1.201, SHELL);
    duct(
        s,
        &[
            f.pt(0.491 * side, 3.293, -0.318),
            f.pt(0.591 * side, 3.609, -0.318),
            f.pt(0.473 * side, 3.742, -0.318),
            f.pt(0.096 * side, 3.742, -0.318),
            f.pt(0., 3.641, -0.318),
            f.pt(0., 3.418, -0.318),
        ],
        0.048,
        TAR,
    );
    for turn in [0., PI] {
        let a = f.local(0., 0., 0., turn, 1.);
        let sign = if turn == 0. { side } else { -side };
        bar(
            s,
            at(a, 0., 0., 0.644),
            [0.036 * sign, 0.424],
            [0.451 * sign, 1.398],
            0.135,
            0.086,
            ORANGE,
        );
        for (x, y) in [(0.036, 0.424), (0.451, 1.398)] {
            disc(s, at(a, x * sign, y, 0.671), 0.119, 0.057, ORANGE, 3., 10);
            disc(s, at(a, x * sign, y, 0.721), 0.067, 0.029, IRON, 3., 10);
        }
        let c = at(a, 0., 0., 0.676);
        case(s, at(c, 0., 0.688, -0.038), 0.701, 0.981, 0.321, SHELL);
        case(s, at(c, 0., 0.904, 0.279), 0.546, 0.376, 0.036, TAR);
        // The surface field drives the bar graph in front of this graticule.
        for k in 0..=10 {
            let a0 = k as f32 * PI / 10.;
            let (h, w) = a0.sin_cos();
            bar(
                s,
                at(c, 0., 0.817, 0.325),
                [0.153 * w, 0.153 * h],
                [0.187 * w, 0.187 * h],
                0.014,
                0.013,
                TEAL,
            );
        }
        for x in [-0.197, -0.066, 0.066, 0.197] {
            disc(s, at(c, x, 0.63, 0.277), 0.045, 0.067, IRON, 3., 9);
        }
        grille(s, at(c, 0., 0.384, 0.284), 0.408, 0.132, 4, SLATE);
        for j in 0..3 {
            let x = sign * (0.309 + j as f32 * 0.084);
            duct(
                s,
                &[
                    a.pt(x, 0.477, 0.591),
                    a.pt(x, 0.467, 0.845),
                    a.pt(x, 0.396, 0.937),
                    a.pt(x, 0.153, 1.011),
                    a.pt(x, base - 0.019, 1.181 + j as f32 * 0.072),
                ],
                0.031,
                TAR,
            );
        }
    }
}

pub(crate) fn mouth(s: &mut MeshStream, f: Frame, number: usize, north: bool, district: usize, toward: f32) {
    let (col, glow) = match district {
        0 => ([0.568, 0.321, 0.143], [1., 0.482, 0.116]),
        1 => ([0.177, 0.379, 0.427], CYAN),
        _ => ([0.391, 0.232, 0.367], ROSE),
    };
    case(s, at(f, 0., 1.468, -0.054), 1.362, 1.622, 0.123, col);
    f.box3(s, 0., 1.01, 0.079, 1.127, 1.169, 0.045, TAR, 3.);
    sign_letters(
        s,
        f,
        &format!("{}0{}", if north { "N" } else { "S" }, number),
        1.875,
        0.112,
        glow,
        1.16,
    );
    // Lit arrows point into the gap, never toward the blind corner.
    for i in -1..=1 {
        let x = i as f32 * 0.277;
        for sign in [-1., 1.] {
            bar(
                s,
                at(f, 0., 0., 0.109),
                [x - 0.073 * toward, 1.335 + sign * 0.114],
                [x + 0.02 * toward, 1.335],
                0.062,
                0.022,
                SHELL,
            );
        }
    }
    grille(s, at(f, 0., 0.851, 0.074), 0.924, 0.143, 4, IRON);
    f.box3(s, 0., 2.301, 0.059, 1.407, 0.089, 0.293, SLATE, 3.);
    f.box3(s, 0., 2.246, 0.154, 1.191, 0.058, 0.067, glow, 74.);
}

// The two line-end shelters share the three-chair casting in
// tools/streets/transit.py. Mount the route tube on the left rear pane
// and carry the stop number around both ends of the folded canopy.
pub(crate) fn timetable(s: &mut MeshStream, f: Frame, taxi: bool) {
    use super::controls::{at, case, stroke, CYAN, LASER, SHELL};
    use crate::catalogue::palette::*;
    use crate::mesh_builder::sign_letters;
    use std::f32::consts::FRAC_PI_2;
    let tone = if taxi { LASER } else { CYAN };
    let label = if taxi { "CABS" } else { "07" };
    let tube = at(f, -1.339, 1.474, -0.785);
    case(s, tube, 0.832, 1.273, 0.079, SHELL);
    case(s, at(tube, 0., -0.093, 0.071), 0.748, 0.907, 0.042, SLATE);
    tube.box3(s, 0., 0.456, 0.084, 0.684, 0.168, 0.041, TAR, 3.);
    sign_letters(s, tube, label, 0.537, 0.107, tone, 0.621);
    let line = [
        [-0.174, -0.431],
        [-0.174, -0.269],
        [0.115, -0.083],
        [0.115, 0.024],
        [-0.011, 0.147],
        [-0.011, 0.264],
    ];
    for pair in line.windows(2) {
        stroke(s, at(tube, 0., 0., 0.116), pair[0], pair[1], 0.022, tone);
    }
    for [x, y] in line {
        tube.box3(s, x, y - 0.023, 0.131, 0.046, 0.046, 0.029, CREAM, 74.);
    }
    f.box3(s, 0., 2.274, 0.978, 4.343, 0.067, 0.138, TAR, 3.);
    f.box3(s, 0., 2.236, 0.978, 4.09, 0.049, 0.084, tone, 74.);
    for side in [-1., 1.] {
        let plate = f.local(2.214 * side, 2.467, 0., side * FRAC_PI_2, 1.);
        case(s, plate, 0.966, 0.503, 0.154, INK);
        sign_letters(s, plate, label, 0., 0.166, GOLD, 0.891);
    }
}
