//! The public side of the relief road. Objects here have both a waiting
//! side and a street side. Keep the posts out of the clear door width.
use super::instruments::{tube, SHELL};
use super::*;

pub(super) fn stop(s: &mut MeshStream, f: Frame, face: u8, stop: u8) {
    // Route 06 reads pink the full length of the line. The reverse
    // face still identifies the local precinct.
    let col = HOT_PINK;
    f.box3(s, 0., 0., -1.175, 7.831, 1.143, 0.242, STEEL, 113.);
    f.box3(s, -3.4, 1.097, -1.175, 0.994, 1.386, 0.236, TEAL, 115.);
    f.box3(s, 3.41, 0., 0., 0.28, 2.501, 2.439, STEEL, 3.);
    f.box3(s, 0., 2.441, 0., 8.207, 0.318, 2.713, STEEL, 115.);
    for x in [-3.881, -0.79, 2.572] {
        f.box3(s, x, 0., -1.053, 0.214, 2.55, 0.249, STEEL, 3.);
    }
    for x in [-1.12, 1.219] {
        f.box3(s, x, 0., -0.519, 2.136, 0.442, 0.83, INK, 115.);
    }
    f.box3(s, -3.221, 0.007, 0.612, 0.422, 2.897, 0.226, STEEL, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, -0.213, 1.128, -1.178, 5.457, 1.344, 0.075, STEEL, 119.);
    f.box3(s, 0., 2.591, 0., 8.251, 0.145, 2.87, col, 3.);
    plate(s, run(f, 3.222, 0.749, -0.158, -EAST), 116 + stop, 1.867, 1.151, false);
    plate(s, run(f, 3.578, 0.485, 0., EAST), 24, 1.254, 1.76, false);
    plate(s, run(f, -3.353, 1.188, -0.973, 0.), 111 + stop, 0.924, 0.444, false);
    plate(s, run(f, -3.362, 0.579, -1.324, SOUTH), face, 1.172, 1.584, false);
    for i in 0..6 {
        let u = (i as f32 - 2.5) * 0.747;
        f.box3(s, u, 0.416, -0.49, 0.697, 0.079, 0.829, if i % 3 == 0 { col } else { tint(SHELL, 0.89) }, 3.);
        f.box3(s, u, 0.459, -0.904, 0.682, 0.478, 0.093, STEEL, 3.);
        f.box3(s, u, 1.523, -1.111, 0.717, 0.036, 0.013, SHELL, 0.);
    }
    for x in [-2.22, 0., 2.22] {
        let glow = if x > 0. { ICE } else if face == 3 { AMBER } else { TUBE };
        batten(s, run(f, x, 2.274, -0.051, 0.), 2.042, glow);
        f.box3(s, x, 2.319, 1.297, 2.175, 0.144, 0.123, INK, 3.);
    }
    plate(s, run(f, -3.221, 2.282, 0.808, 0.), 111 + stop, 0.992, 0.483, true);
    street_life::waiting(s, f, stop);
}

pub(super) fn address(s: &mut MeshStream, f: Frame, sector: u8) {
    f.box3(s, 0., 0., 0., 2.008, 0.295, 0.634, STEEL, 113.);
    f.box3(s, 0., 0.25, 0., 1.793, 3.091, 0.453, CEMENT, 113.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 3.335, 0., 1.891, 0.25, 0.507, STEEL, 3.);
    for side in [-1., 1.] {
        let p = run(f, 0., 0., 0.271 * side, if side > 0. { 0. } else { SOUTH });
        plate(s, run(p, 0., 0.951, 0., 0.), sector, 1.558, 2.116, false);
        p.box3(s, 0., 0.523, -0.01, 1.794, 0.166, 0.071, PRECINCTS[sector as usize], 0.);
        batten(s, run(p, 0., 3.286, 0.084, 0.), 1.543, ICE);
    }
}

pub(super) fn route(s: &mut MeshStream, f: Frame, id: u8) {
    for x in [-2.224, 2.224] {
        f.box3(s, x, 0., 0., 0.259, 0.889, 0.387, STEEL, 3.);
        f.box3(s, x, 0.829, 0., 0.121, 2.951, 0.134, INK, 3.);
    }
    if s.recording() {
        return;
    }
    for x in [-2.224, 2.224] {
        f.box3(s, x, 0.533, 0., 0.263, 0.093, 0.404, OCHRE, 0.);
        f.box3(s, x, 0.697, 0., 0.263, 0.091, 0.404, CHALK, 0.);
    }
    f.box3(s, 0., 2.518, 0., 4.681, 1.371, 0.207, INK, 3.);
    plate(s, run(f, 0., 2.578, 0.131, 0.), id, 4.381, 1.251, false);
    for side in [-1., 1.] {
        f.box3(s, 0., 3.2 + side * 0.311, -0.141, 4.561, 0.069, 0.154, STEEL, 3.);
    }
    f.box3(s, 0., 3.875, 0., 4.833, 0.075, 0.41, STEEL, 3.);
}

pub(super) fn kiosk(s: &mut MeshStream, f: Frame, id: u8) {
    f.box3(s, 0., 0., 0., 3.923, 1.113, 2.148, CEMENT, 114.);
    f.box3(s, 0., 1.098, -0.917, 3.941, 1.44, 0.387, STEEL, 115.);
    f.box3(s, 0., 2.494, 0., 4.192, 0.365, 2.481, INK, 115.);
    for side in [-1., 1.] {
        f.box3(s, side * 1.838, 1.096, 0., 0.238, 1.482, 2.176, TEAL, 3.);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 2.602, 0., 4.223, 0.153, 2.552, ACID, 3.);
    f.box3(s, 0., 1.081, 0.91, 4.019, 0.063, 0.74, INK, 3.);
    for j in -1i32..=1 {
        let p = run(f, 1.189 * j as f32, 0.661, -1.127, SOUTH);
        plate(s, p, 24 + (id + j.unsigned_abs() as u8) % 8, 1.071, 1.482, false);
    }
    for i in 0..4 {
        let p = run(f, i as f32 * 0.52 - 0.521, 1.16, 0.428, 0.);
        for j in 0..3 {
            let g = run(p, 0., j as f32 * 0.243, -0.322 * j as f32, 0.);
            g.box3(s, 0., 0., 0., 0.511, 0.266, 0.149, SHELL, 0.);
            print(s, g, 24 + (id + i + j * 2) % 8, 0., 0.017, 0.079, 0.374, 0.244, false);
            g.box3(s, 0., 0., 0.091, 0.517, 0.027, 0.092, TEAL, 3.);
        }
    }
    f.box3(s, 0.19, 1.083, -0.198, 2.239, 0.495, 0.557, TEAL, 115.);
    tube(s, run(f, -1.273, 1.163, 0.524, 0.), 20, 0.493);
    for i in 0..3 {
        f.box3(s, 0.641, 1.151 + i as f32 * 0.061, 0.882, 0.4, 0.059, 0.492, if i == 2 { CHALK } else { STEEL }, 0.);
    }
    batten(s, run(f, -0.541, 2.329, 0.64, 0.), 2.165, TUBE);
}
