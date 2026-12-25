//! Household fittings and public rooms. Coordinates inside a fitting
//! are in metres from the midpoint of its footprint. A solid base and
//! the large cabinet above it also exist in the raid collision stream.
use super::*;
use crate::{footprint::FLOOR, landmarks::disc};
const OAK: Dye = [0.481, 0.296, 0.194];
const VINYL: Dye = [0.324, 0.194, 0.138];
const HONEY: Dye = [0.698, 0.498, 0.206];
const MILK: Dye = [0.796, 0.762, 0.694];

pub(super) fn rug(s: &mut MeshStream, f: Frame, w: f32, d: f32, c: Dye) {
    if s.recording() {
        return;
    }
    for (i, dye) in [c, MILK, c, tint(c, 0.682), c].into_iter().enumerate() {
        let border = [0., 0.113, 0.185, 0.317, 0.393][i];
        f.box3(s, 0., 0.019 + i as f32 * 0.003, 0., w - border, 0.012, d - border, dye, 133.);
    }
}

fn table_lamp(s: &mut MeshStream, p: Frame, c: Dye) {
    p.cyl(s, 0., 0., 0., 0.126, 0.057, INK, 3., 12, 0.107, 1.);
    p.cyl(s, 0., 0.038, 0., 0.024, 0.271, STEEL, 3., 8, 0.023, 1.);
    p.cyl(s, 0., 0.274, 0., 0.187, 0.201, c, 133., 10, 0.113, 1.);
    p.cyl(s, 0., 0.263, 0., 0.162, 0.029, AMBER, 74., 10, 0.159, 1.);
}

// Upholstered modular bench. Recess the seat and offset the two lower
// plinths, so the light catches the piping without a floating shadow.
pub(super) fn couch(s: &mut MeshStream, f: Frame, c: Dye) {
    f.box3(s, 0., 0.094, 0., 2.319, 0.336, 0.853, c, 133.);
    f.box3(s, 0., 0.369, -0.306, 2.303, 0.521, 0.269, c, 133.);
    if s.recording() {
        return;
    }
    let dark = tint(c, 0.606);
    let edge = tint(c, 1.264);
    f.box3(s, 0., 0.026, 0., 2.134, 0.077, 0.69, VINYL, 131.);
    f.box3(s, 0., 0.112, 0., 2.328, 0.057, 0.864, dark, 133.);
    for end in [-1., 1.] {
        f.box3(s, end * 1.089, 0.359, 0., 0.173, 0.274, 0.857, dark, 133.);
        f.box3(s, end * 1.089, 0.586, 0., 0.179, 0.057, 0.864, c, 133.);
        let p = run(f, end * 0.497, 0., 0., 0.);
        p.box3(s, 0., 0.321, 0.167, 0.961, 0.138, 0.622, edge, 133.);
        p.box3(s, 0., 0.348, 0.172, 0.969, 0.021, 0.622, dark, 133.);
        p.box3(s, 0., 0.461, -0.213, 0.973, 0.468, 0.306, tint(c, 1.056), 133.);
        p.box3(s, 0., 0.839, -0.216, 0.97, 0.064, 0.324, edge, 133.);
        for u in [-0.214, 0.214] {
            p.box3(s, u, 0.641, -0.063, 0.032, 0.024, 0.032, dark, 3.);
        }
    }
    let cushion = run(f, 0.728, 0.421, 0.142, -0.192);
    cushion.box3(s, 0., 0., 0., 0.38, 0.361, 0.166, HONEY, 133.);
    cushion.box3(s, 0., 0.178, 0., 0.387, 0.038, 0.172, MILK, 133.);
}

pub(super) fn bed(s: &mut MeshStream, f: Frame, colour: Dye) {
    f.box3(s, 0., 0.083, 0., 1.269, 0.441, 2.112, OAK, 131.);
    f.box3(s, 0., 0.183, -1.021, 1.291, 0.743, 0.104, VINYL, 131.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 1.131, 0.171, 1.989, INK, 3.);
    f.box3(s, 0., 0.296, 0., 1.262, 0.261, 2.099, MILK, 133.);
    f.box3(s, 0., 0.211, 0., 1.288, 0.115, 2.126, VINYL, 131.);
    f.box3(s, 0., 0.486, 0.275, 1.293, 0.134, 1.601, colour, 133.);
    let blanket = run(f, 0., 0.336, 0.636, 0.);
    blanket.box3(s, 0., 0., 0., 1.34, 0.303, 0.412, tint(colour, 0.672), 133.);
    for u in [-0.164, 0.11, 0.158] {
        blanket.box3(s, 0., 0., u, 1.343, 0.318, 0.025, MILK, 133.);
    }
    let pillow = run(f, -0.063, 0.552, -0.737, 0.081);
    pillow.box3(s, 0., 0., 0., 0.886, 0.149, 0.391, [0.778, 0.766, 0.68], 133.);
    pillow.box3(s, 0.346, -0.004, 0., 0.051, 0.16, 0.401, RIM, 133.);
    f.box3(s, 0., 0.579, -0.447, 1.304, 0.067, 0.193, tint(colour, 1.412), 133.);
}

pub(super) fn pantry(s: &mut MeshStream, f: Frame, c: Dye) {
    // 3.62 m of fitted joinery. The sink and chopping block are recessed
    // in one worktop. Cupboard seams and the tap face into the room.
    let timber = tint(c, 0.64);
    f.box3(s, 0., 0.041, 0., 3.614, 0.828, 0.701, timber, 131.);
    f.box3(s, 0., 1.526, -0.193, 3.533, 0.815, 0.399, c, 131.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 3.51, 0.094, 0.597, INK, 3.);
    f.box3(s, 0., 0.839, 0., 3.674, 0.069, 0.789, MILK, 118.);
    f.box3(s, 0., 0.911, -0.364, 3.635, 0.711, 0.079, [0.581, 0.721, 0.664], 114.);
    f.box3(s, 0., 2.323, -0.187, 3.637, 0.066, 0.454, timber, 131.);
    for i in 0..6 {
        let x = (i as f32 - 2.5) * 0.586;
        let sign = if i % 2 == 1 { -1. } else { 1. };
        let p = run(f, x, 0., 0., 0.);
        for (j, z) in [0.377, 0.029].into_iter().enumerate() {
            let y = if j == 0 { 0.107 } else { 1.578 };
            p.box3(s, 0., y, z, 0.565, 0.71, 0.053, c, 131.);
            p.box3(s, sign * 0.193, y + if j == 0 { 0.526 } else { 0.089 }, z + 0.064, 0.047, 0.125, 0.065, INK, 3.);
        }
    }
    let sink = run(f, -0.589, 0.915, 0.072, 0.);
    sink.box3(s, 0., 0., 0., 0.972, 0.019, 0.467, STEEL, 3.);
    sink.box3(s, 0., 0.016, 0., 0.83, 0.009, 0.374, INK, 0.);
    for x in [0.532, 0.594, 0.656, 0.718, 0.78, 0.842, 0.904] {
        sink.box3(s, x, 0., 0., 0.033, 0.025, 0.403, RIM, 3.);
    }
    for x in [-0.088, 0.088] {
        sink.cyl(s, x, 0., -0.288, 0.03, 0.089, RIM, 3., 7, 0.031, 1.);
    }
    sink.cyl(s, 0., 0., -0.299, 0.021, 0.298, RIM, 3., 7, 0.022, 1.);
    sink.box3(s, 0., 0.267, -0.201, 0.043, 0.047, 0.242, RIM, 3.);
    sink.cyl(s, 0., 0.201, -0.086, 0.021, 0.078, STEEL, 3., 7, 0.029, 1.);
    let tea = run(f, 1.146, 0.914, 0., 0.);
    tea.box3(s, 0., 0., 0., 0.923, 0.037, 0.431, HONEY, 131.);
    tea.cyl(s, -0.195, 0.034, 0., 0.156, 0.269, TEAL, 3., 10, 0.13, 1.);
    tea.cyl(s, -0.195, 0.296, 0., 0.121, 0.04, INK, 3., 10, 0.063, 1.);
    for k in 0..2 {
        let p = run(tea, 0.091 + 0.171 * k as f32, 0.033, 0.074 - k as f32 * 0.154, 0.);
        p.cyl(s, 0., 0., 0., 0.059, 0.136, if k == 0 { MILK } else { VERMILION }, 3., 8, 0.069, 1.);
        p.cyl(s, 0., 0.132, 0., 0.058, 0.01, VINYL, 0., 8, 0.06, 1.);
        p.box3(s, 0.074, 0.031, 0., 0.048, 0.08, 0.022, RIM, 3.);
    }
    batten(s, run(f, -0.34, 1.421, -0.12, 0.), 1.386, [1., 0.788, 0.527]);
}

pub(super) fn console(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0.045, 0., 2.442, 0.586, 0.696, VINYL, 131.);
    f.box3(s, -0.238, 0.647, 0.012, 0.912, 0.734, 0.654, STEEL, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 2.31, 0.114, 0.605, INK, 0.);
    f.box3(s, 0., 0.621, 0., 2.454, 0.061, 0.75, OAK, 131.);
    f.box3(s, -0.048, 0.149, 0.332, 1.253, 0.409, 0.056, INK, 0.);
    for side in [-1., 1.] {
        let x = side * 0.923;
        f.box3(s, x, 0.147, 0.352, 0.526, 0.433, 0.068, OAK, 131.);
        f.box3(s, x - side * 0.143, 0.46, 0.403, 0.079, 0.039, 0.041, INK, 3.);
    }
    let set = run(f, -0.231, 0.68, -0.066, 0.);
    set.box3(s, 0., 0., 0., 1.045, 0.784, 0.664, [0.174, 0.142, 0.124], 131.);
    set.box3(s, -0.068, 0.048, 0.33, 0.843, 0.678, 0.087, INK, 0.);
    set.box3(s, -0.068, 0.081, 0.39, 0.763, 0.598, 0.043, STEEL, 119.);
    set.box3(s, -0.071, 0.132, 0.41, 0.681, 0.483, 0.038, [0.12, 0.187, 0.198], 119.);
    grille(s, run(set, 0.432, 0.097, 0.354, 0.), 0.141, 0.304, 7);
    for y in [0.504, 0.666] {
        disc(s, run(set, 0.43, y, 0.334, 0.), 0.064, 0.073, RIM, 3., 10);
        set.box3(s, 0.431, y - 0.029, 0.403, 0.016, 0.062, 0.019, INK, 0.);
    }
    // A video recorder with a tape half-ejected. Blank green level bars
    // and the standby lamp are small enough to stay out of the light bank.
    let v = run(f, -0.264, 0.207, 0.384, 0.);
    v.box3(s, 0., 0., 0., 0.792, 0.211, 0.112, STEEL, 3.);
    v.box3(s, -0.083, 0.092, 0.062, 0.427, 0.072, 0.098, INK, 3.);
    v.box3(s, -0.083, 0.091, 0.109, 0.393, 0.049, 0.112, [0.202, 0.209, 0.201], 0.);
    for j in 0..4 {
        v.box3(s, 0.178 + j as f32 * 0.042, 0.102, 0.072, 0.024, 0.036, 0.02, TUBE, 74.125);
    }
    for (i, col) in [STEEL, OCHRE, TEAL, MILK, VERMILION, INK, TEAL].into_iter().enumerate() {
        let g = run(f, 0.184 + 0.049 * i as f32, 0.167, 0.367, 0.);
        g.box3(s, 0., 0., 0., 0.047, 0.31, 0.12, col, 0.);
        g.box3(s, 0., 0.217, 0.063, 0.035, 0.037, 0.012, CHALK, 0.);
    }
    table_lamp(s, run(f, 0.872, 0.679, -0.053, 0.), HONEY);
}

fn upright(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., -0.169, 1.719, 1.329, 0.391, VINYL, 131.);
    f.box3(s, 0., 0.202, 0.193, 1.731, 0.58, 0.383, OAK, 131.);
    f.box3(s, 0., 0., 0.991, 0.885, 0.469, 0.416, VINYL, 131.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 1.316, -0.131, 1.774, 0.063, 0.507, OAK, 131.);
    f.box3(s, 0., 0.809, 0.043, 1.749, 0.068, 0.153, VINYL, 131.);
    f.box3(s, 0., 0.84, 0.124, 1.676, 0.02, 0.046, HONEY, 3.);
    f.box3(s, 0., 0.4, 0.992, 0.956, 0.092, 0.469, [0.2, 0.32, 0.277], 133.);
    for i in 0..52 {
        let x = (i as f32 - 25.5) * 0.0297;
        f.box3(s, x, 0.762, 0.249, 0.027, 0.05, 0.28, MILK, 0.);
        if !matches!(i % 7, 1 | 4) && i != 51 {
            f.box3(s, x + 0.015, 0.798, 0.163, 0.019, 0.041, 0.16, INK, 0.);
        }
    }
    for side in [-1., 1.] {
        f.box3(s, side * 0.824, 0.019, 0.289, 0.092, 0.797, 0.18, VINYL, 131.);
        f.box3(s, side * 0.799, 0., 0.29, 0.152, 0.117, 0.248, INK, 3.);
    }
    for i in -1..=1 {
        f.box3(s, i as f32 * 0.082, 0.064, 0.161, 0.047, 0.043, 0.285, HONEY, 3.);
    }
    table_lamp(s, run(f, 0.609, 1.372, -0.085, 0.), MILK);
    for i in 0..4 {
        f.box3(s, -0.406, 1.377 + 0.037 * i as f32, -0.087, 0.388, 0.034, 0.286, [TEAL, RIM, MILK, STEEL][i], 0.);
    }
}

pub(super) fn maisonette(s: &mut MeshStream, f: Frame, h: f32) {
    let room = run(f, 4.724, 0., 1.227, 0.);
    couch(s, room, [0.156, 0.346, 0.319]);
    rug(s, run(room, 0., 0., 1.989, 0.), 3.357, 2.134, [0.586, 0.25, 0.116]);
    console(s, run(f, 4.616, 0., 5.471, SOUTH));
    pantry(s, run(f, 4.824, 0., 6.572, 0.), [0.254, 0.448, 0.391]);
    let top = run(f, 0., h - FLOOR, 0., 0.);
    bed(s, run(top, 3.692, 0., 1.478, 0.), [0.237, 0.477, 0.483]);
    let table = run(top, 4.818, 0., 0.973, 0.);
    table.box3(s, 0., 0., 0., 0.694, 0.508, 0.582, OAK, 131.);
    if !s.recording() {
        table_lamp(s, run(table, 0., 0.505, 0., 0.), MILK);
        table.box3(s, 0., 0.261, 0.279, 0.662, 0.016, 0.063, INK, 0.);
        plate(s, run(top, 3.114, 1.139, 0.373, 0.), 28, 0.672, 0.938, false);
        rug(s, run(top, 3.488, 0., 3.847, 0.), 3.481, 1.636, VINYL);
    }
    let study = run(f, 4.912, h * 2. - FLOOR, 1.112, 0.);
    instruments::desk(s, study, 2);
    if s.recording() {
        return;
    }
    let g = run(study, -1.363, 0., -0.761, 0.);
    plate(s, run(g, 1.35, 1.771, 0., 0.), 19, 1.39, 0.899, false);
    duct(s, run(g, -0.51, 0.058, 0.036, 0.), 2.947, 0.037, STEEL);
}
pub(super) fn south_flat(s: &mut MeshStream, f: Frame, h: f32) {
    upright(s, run(f, 15.671, h - FLOOR, 8.343, SOUTH));
    rug(s, run(f, 15.671, h - FLOOR, 6.856, SOUTH), 2.554, 1.699, [0.322, 0.383, 0.342]);
}

// The tenants meet beside a model of their estate. The opening through
// the block lines up with the opening the player walked under outside.
pub(super) fn estate(s: &mut MeshStream, f: Frame) {
    let p = run(f, 9.662, 0., 6.131, EAST);
    p.box3(s, 0., 0.017, 0., 3.852, 0.898, 0.847, STEEL, 115.);
    p.box3(s, 0., 0.9, -0.401, 4.146, 1.714, 0.218, OAK, 131.);
    if !s.recording() {
        p.box3(s, 0., 0.821, 0., 3.964, 0.117, 0.957, MILK, 118.);
        p.box3(s, 0., 1.048, -0.268, 3.918, 1.419, 0.091, VINYL, 133.);
        for x in [-1.734, 1.734] {
            p.box3(s, x, 0.034, 0., 0.054, 0.776, 0.896, INK, 3.);
        }
        plate(s, run(p, -1.454, 1.351, -0.194, 0.), 0, 0.626, 0.849, false);
        plate(s, run(p, 1.462, 1.336, -0.194, 0.), 31, 0.636, 0.881, false);
        for i in 0..7 {
            let k = run(p, ((i % 4) as f32 - 1.47) * 0.541, 1.429 + (i / 4) as f32 * 0.488, -0.182, 0.);
            let tint = [CHALK, MILK, [0.574, 0.752, 0.624], OCHRE][i % 4];
            k.box3(s, 0., 0., 0., 0.433, 0.417, 0.036, tint, 0.);
            k.box3(s, 0., 0.378, 0.023, 0.043, 0.042, 0.024, VERMILION, 0.);
            k.box3(s, -0.036, 0.289, 0.024, 0.27, 0.038, 0.021, INK, 0.);
            for j in 0..4 {
                k.box3(s, -0.013, 0.128 + j as f32 * 0.034, 0.026, 0.315, 0.011, 0.021, STEEL, 0.);
            }
        }
        let model = run(p, -0.297, 0.947, 0.063, 0.);
        model.box3(s, 0., 0., 0., 2.632, 0.062, 0.601, STEEL, 3.);
        model.box3(s, 0., 0.064, 0., 2.356, 0.009, 0.051, OCHRE, 0.);
        for x in [-0.941, -0.592, -0.392, 0.204, 0.466, 1.091] {
            model.box3(s, x, 0.056, 0.14, if x < -0.7 { 0.324 } else { 0.157 }, 0.245 + x * 0.103, 0.147, RIM, 3.);
        }
        for x in [-0.801, -0.441, 0., 0.565, 0.991] {
            model.box3(s, x, 0.056, -0.159, 0.217, 0.357 + x * 0.073, 0.161, CHALK, 113.);
        }
        model.box3(s, 0., 0.136, 0., 0.173, 0.198, 0.487, MILK, 3.);
        model.box3(s, 0., 0.267, 0., 0.177, 0.043, 0.494, VERMILION, 0.);
        batten(s, run(p, 0., 2.514, 0.123, 0.), 2.427, [0.636, 0.92, 1.]);
        p.box3(s, 0., 2.636, -0.053, 2.613, 0.074, 0.697, TEAL, 115.);
    }
    let bench = run(f, 0.927, 0., 7.097, EAST);
    couch(s, bench, TEAL);
    rug(s, run(bench, 0., 0., 1.319, 0.), 2.925, 1.473, [0.504, 0.257, 0.149]);
}
