//! Larger pieces assembled on the shop floor. Hand wheels, individual
//! files and louvres stay out of the collision stream. A row blocks the
//! same shot, in the same place, at all graphics settings.
use super::*;
use crate::landmarks::{bar, disc};

const BIRCH: Dye = [0.697, 0.451, 0.283];
const WALNUT: Dye = [0.348, 0.201, 0.144];
const MOSS: Dye = [0.327, 0.431, 0.357];
const PARCHMENT: Dye = [0.784, 0.774, 0.672];
const COAL: Dye = [0.11, 0.135, 0.158];

// A pair of faces over a common wheeled carriage. The crank is on the
// aisle end. The short dark slots pick up the ink around each shelf.
pub(super) fn compact(s: &mut MeshStream, f: Frame, key: usize, accent: Dye) {
    let paint = [MOSS, STEEL, accent][key % 3];
    f.box3(s, 0., 0.065, 0., 4.273, 2.092, 1.09, paint, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 4.311, 0.154, 1.127, COAL, 3.);
    f.box3(s, 0., 2.126, 0., 4.326, 0.077, 1.156, STEEL, 3.);
    for sign in [-1., 1.] {
        let end = run(f, sign * 2.151, 0., 0., sign * EAST);
        end.box3(s, 0., 0.151, 0., 1.134, 1.996, 0.094, paint, 115.);
        end.box3(s, 0., 1.709, 0.052, 0.781, 0.281, 0.032, PARCHMENT, 0.);
        end.box3(s, -0.27, 1.742, 0.079, 0.17, 0.216, 0.032, [OCHRE, VERMILION, TEAL, STEEL][key % 4], 0.);
        for j in 0..=key % 4 {
            end.box3(s, -0.052 + j as f32 * 0.085, 1.811, 0.075, 0.042, 0.099, 0.023, INK, 0.);
        }
        if sign > 0. {
            let boss = run(end, 0., 1.067, 0.054, 0.);
            disc(s, boss, 0.228, 0.054, INK, 3., 12);
            disc(s, run(boss, 0., 0., 0.054, 0.), 0.196, 0.044, RIM, 3., 12);
            for i in 0..3 {
                let a = i as f32 * 2.094 + key as f32 * 0.862;
                let (x, y) = (a.cos() * 0.241, a.sin() * 0.241);
                bar(s, run(boss, 0., 0., 0.113, 0.), [0., 0.], [x, y], 0.062, 0.054, STEEL);
                disc(s, run(boss, x, y, 0.132, 0.), 0.048, 0.111, INK, 0., 7);
            }
            disc(s, run(boss, 0., 0., 0.139, 0.), 0.086, 0.056, VERMILION, 0., 9);
        }
        let face = run(f, 0., 0., sign * 0.551, if sign > 0. { 0. } else { SOUTH });
        for u in [-0.701, 0.701] {
            face.box3(s, u, 0.175, 0.039, 0.043, 1.948, 0.085, paint, 3.);
        }
        for j in 0..5 {
            let y = 0.189 + j as f32 * 0.388;
            face.box3(s, 0., y - 0.035, 0.017, 4.218, 0.046, 0.098, INK, 0.);
            for k in 0..3 {
                let center = (k as f32 - 1.) * 1.401;
                let slot = run(face, center, y + 0.012, 0.012, 0.);
                if (j * 3 + k + key * 2) % 19 == 2 {
                    face.box3(s, center, y + 0.011, 0., 1.343, 0.335, 0.015, COAL, 3.);
                    face.box3(s, center - 0.331, y + 0.008, 0.038, 0.514, 0.203, 0.143, BIRCH, 0.);
                } else {
                    strip(s, slot, if (j + k * 2 + key) % 7 == 0 { 106 } else { 105 }, 1.344, 0.333);
                }
            }
        }
    }
}

// Bent leaves, each with a pale central fold and a darker underside.
fn plant(s: &mut MeshStream, f: Frame, key: usize) {
    if s.recording() {
        return;
    }
    for j in 0..15 {
        let a = j as f32 * 2.399 + key as f32 * 0.49;
        let p = run(f, 0., 0., 0., a);
        let l = 0.36 + 0.102 * (j % 4) as f32;
        let h = 1.38 - 0.044 * j as f32;
        let tips = [p.pt(0., 0., 0.), p.pt(0., h * 0.64, l * 0.21), p.pt(0., h, l * 0.572), p.pt(0., h * 0.817, l)];
        let c = tint([0.26, 0.425, 0.241], 0.76 + (j % 5) as f32 * 0.119);
        for side in [-1., 1.] {
            let mid = p.pt(side * 0.099, h * 0.544, l * 0.252);
            let far = p.pt(side * 0.078, h - 0.069, l * 0.599);
            let col = if side > 0. { c } else { tint(c, 0.728) };
            s.tri(tips[0], mid, tips[1], col, 0., 1., None);
            s.quad(tips[1], mid, far, tips[2], col, 0., 1., None);
            s.tri(tips[2], far, tips[3], col, 0., 1., None);
        }
    }
}

// Back-to-back benches leave both ends of a planter free as crossing points.
pub(super) fn island(s: &mut MeshStream, f: Frame, n: usize, c: Dye) {
    f.box3(s, 0., 0.064, 0., 4.14, 0.787, 0.943, c, 114.);
    for sign in [-1., 1.] {
        f.box3(s, 0., 0.226, sign * 0.739, 3.358, 0.242, 0.516, WALNUT, 131.);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.018, 0., 4.208, 0.128, 0.976, COAL, 3.);
    f.box3(s, 0., 0.849, 0., 4.263, 0.102, 1.032, PARCHMENT, 3.);
    f.box3(s, 0., 0.941, 0., 3.976, 0.025, 0.799, [0.18, 0.126, 0.099], 0.);
    for k in 0..3 {
        plant(s, run(f, k as f32 * 1.247 - 1.247, 0.937, 0., 0.), n + 2 * k);
    }
    for sign in [-1., 1.] {
        for j in [-1., 1.] {
            f.box3(s, j * 1.314, 0., sign * 0.691, 0.125, 0.389, 0.433, STEEL, 3.);
        }
        for j in -2..=2 {
            f.box3(
                s,
                j as f32 * 0.674,
                0.451,
                sign * 0.735,
                0.646,
                0.049,
                0.515,
                tint(BIRCH, 1. + 0.03 * j as f32),
                131.,
            );
        }
    }
}

// A low sideboard carries a slatted privacy screen. The centre remains
// open at eye height, even with the collection of books on either side.
pub(super) fn divider(s: &mut MeshStream, f: Frame, n: usize, c: Dye) {
    f.box3(s, 0., 0.057, 0., 4.354, 0.692, 0.88, WALNUT, 131.);
    for side in [-1., 1.] {
        f.box3(s, side * 1.452, 0.74, 0., 1.381, 1.464, 0.563, BIRCH, 131.);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.029, 0., 4.151, 0.136, 0.771, COAL, 0.);
    f.box3(s, 0., 0.736, 0., 4.436, 0.073, 0.914, BIRCH, 131.);
    f.box3(s, 0., 2.161, 0., 4.357, 0.087, 0.613, WALNUT, 131.);
    for sign in [-1., 1.] {
        let face = run(f, 0., 0., 0., if sign < 0. { SOUTH } else { 0. });
        for j in -2..=2 {
            let g = run(face, j as f32 * 0.856, 0.145, 0.453, 0.);
            g.box3(s, 0., 0., 0., 0.833, 0.557, 0.035, tint(WALNUT, 1.23), 131.);
            g.box3(s, 0.247, 0.424, 0.014, 0.185, 0.038, 0.067, INK, 3.);
        }
        for side in [-1., 1.] {
            let x = side * 1.453;
            let bay = run(face, x, 0.814, 0.292, 0.);
            if sign * side > 0. {
                for k in 0..3 {
                    let y = 0.454 * k as f32;
                    strip(s, run(bay, 0., y, 0., 0.), 106, 1.329, 0.414);
                    bay.box3(s, 0., y + 0.414, 0.005, 1.373, 0.041, 0.038, WALNUT, 131.);
                }
            } else {
                for k in -4..=4 {
                    bay.box3(s, 0.147 * k as f32, 0., 0.003, 0.06, 1.36, 0.143, WALNUT, 131.);
                }
            }
        }
    }
    // A small portable receiver, with a sloped telescoping aerial.
    let radio = run(f, 0.177, 0.806, 0.053, n as f32 * 1.34);
    radio.box3(s, 0., 0., 0., 0.642, 0.377, 0.199, c, 115.);
    radio.box3(s, 0., 0.291, 0.109, 0.601, 0.057, 0.047, INK, 0.);
    radio.box3(s, 0.1, 0.307, 0.134, 0.31, 0.021, 0.012, AMBER, 74.);
    for x in [-0.187, 0.187] {
        disc(s, run(radio, x, 0.144, 0.1, 0.), 0.114, 0.037, COAL, 0., 10)
    }
    bar(s, run(radio, 0., 0., -0.082, 0.), [-0.25, 0.36], [-0.478, 0.826], 0.022, 0.02, STEEL);
}

// Slanted reading faces and forms on a single two-place service desk.
pub(super) fn clerks(s: &mut MeshStream, f: Frame, n: usize, c: Dye) {
    f.box3(s, 0., 0.681, 0., 3.377, 0.148, 1.683, PARCHMENT, 115.);
    f.box3(s, 0., 0.131, 0., 3.233, 1.206, 0.145, c, 133.);
    for x in [-1.428, 1.428] {
        f.box3(s, x, 0.061, 0., 0.414, 0.641, 1.591, c, 115.);
    }
    for sign in [-1., 1.] {
        let g = run(f, 0., 0., 0., if sign < 0. { SOUTH } else { 0. });
        g.box3(s, -0.483, 0.811, 0.393, 0.637, 0.574, 0.535, COAL, 3.);
        if s.recording() {
            continue;
        }
        instruments::tube(s, run(g, -0.483, 0.919, 0.396, 0.), (n % 3 + 1) as u8, 0.638);
        g.box3(s, -0.488, 0.826, 0.741, 0.564, 0.056, 0.219, STEEL, 3.);
        for j in 0..3 {
            g.box3(s, -0.488, 0.877, 0.676 + j as f32 * 0.066, 0.505, 0.023, 0.049, PARCHMENT, 0.);
        }
        for i in 0..3 {
            let drawer = run(g, -1.414, 0.094 + 0.189 * i as f32, 0.804, 0.);
            drawer.box3(s, 0., 0., 0., 0.393, 0.162, 0.048, RIM, 3.);
            drawer.box3(s, 0., 0.089, 0.025, 0.194, 0.032, 0.079, INK, 3.);
        }
        for j in 0..3 {
            let p = run(g, 0.469 - 0.036 * j as f32, 0.83 + j as f32 * 0.055, 0.45, -0.15 + j as f32 * 0.15);
            p.box3(s, 0., 0., 0., 0.337, 0.055, 0.392, [STEEL, OCHRE, CHALK][j], 0.);
            p.box3(s, 0., 0.052, 0., 0.284, 0.014, 0.354, PARCHMENT, 0.);
        }
        let tray = run(g, 1.211, 0.831, 0.29, 0.);
        tray.box3(s, 0., 0., 0., 0.536, 0.366, 0.312, c, 115.);
        for j in 0..5 {
            tray.box3(s, -0.207 + j as f32 * 0.107, -0.005, 0., 0.038, 0.414, 0.322, WALNUT, 0.);
        }
    }
    if !s.recording() {
        f.box3(s, 0., 1.317, 0., 3.267, 0.064, 0.163, STEEL, 3.);
        f.box3(s, 0., 0.708, 0., 3.402, 0.069, 1.716, INK, 0.);
    }
}

// Braked trolley with a dropped side and tied mail sacks.
pub(super) fn post(s: &mut MeshStream, f: Frame, n: usize) {
    f.box3(s, 0., 0.171, 0., 2.393, 1.018, 1.118, tint(STEEL, 0.78), 115.);
    f.box3(s, 0., 0.238, -0.549, 2.431, 1.446, 0.068, TEAL, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.13, 0., 2.477, 0.147, 1.239, RIM, 3.);
    for x in [-1.15, 1.15] {
        for side in [-1., 1.] {
            f.box3(s, x, 0.22, side * 0.594, 0.056, 1.552, 0.058, RIM, 3.);
            let wheel = run(f, x * 0.891, 0.119, side * 0.496, if side > 0. { 0. } else { SOUTH });
            disc(s, wheel, 0.119, 0.058, INK, 0., 9);
        }
        f.box3(s, x, 1.726, 0., 0.077, 0.063, 1.217, RIM, 3.);
        f.box3(s, x, 1.211, 0., 0.042, 0.051, 1.229, STEEL, 3.);
        for j in -2..=2 {
            f.box3(s, x, 1.12, j as f32 * 0.188, 0.032, 0.631, 0.032, STEEL, 3.);
        }
    }
    for z in [-0.591, 0.591] {
        f.box3(s, 0., 1.146, z, 2.389, 0.072, 0.058, TEAL, 3.);
        for j in -5..=5 {
            f.box3(s, j as f32 * 0.19, 0.221, z, 0.024, 0.973, 0.026, RIM, 3.);
        }
    }
    for i in 0..3 {
        let sack = run(f, (i as f32 - 1.) * 0.669, 1.164, 0.054, i as f32 * 0.3);
        let c = [BIRCH, MOSS, CHALK][(n + i) % 3];
        sack.cyl(s, 0., 0., 0., 0.362, 0.335, c, 133., 7, 0.136, 0.891);
        sack.cyl(s, 0., 0.31, 0., 0.122, 0.081, VERMILION, 0., 7, 0.114, 1.);
        sack.cyl(s, 0., 0.38, 0., 0.107, 0.135, c, 133., 7, 0.226, 0.91);
    }
    f.box3(s, -0.364, 0.519, 0.608, 1.272, 0.363, 0.068, COAL, 0.);
    strip(s, run(f, -0.364, 0.545, 0.647, 0.), 107, 1.226, 0.305);
}

// Floor-standing tape drives for the control and switching rooms. A
// short padded return on the right houses the cards and power supply.
pub(super) fn drives(s: &mut MeshStream, f: Frame, key: usize, c: Dye) {
    f.box3(s, 0., 0.012, 0., 3.526, 2.169, 1.176, STEEL, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.087, 0., 3.563, 0.165, 1.254, INK, 0.);
    f.box3(s, 0., 2.142, 0., 3.59, 0.098, 1.26, c, 3.);
    for i in 0..3 {
        let field = run(f, (i as f32 - 1.) * 1.154, 0.197, 0.608, 0.);
        field.box3(s, 0., 0., 0., 1.131, 1.918, 0.052, PARCHMENT, 0.);
        grille(s, run(field, 0., 0.046, 0.024, 0.), 0.983, 0.433, 6);
        field.box3(s, 0., 0.549, 0.039, 0.962, 0.256, 0.07, c, 3.);
        field.box3(s, 0., 0.878, 0.037, 1.041, 0.912, 0.029, INK, 0.);
        if i < 2 {
            for k in [-1., 1.] {
                let g = run(field, k * 0.241, 1.387, 0.052, 0.);
                disc(s, g, 0.229, 0.091, tint(BIRCH, 0.83), 0., 12);
                disc(s, run(g, 0., 0., 0.091, 0.), 0.221, 0.024, RIM, 3., 12);
                disc(s, run(g, 0., 0., 0.116, 0.), 0.073, 0.016, INK, 0., 8);
                for m in 0..3 {
                    let a = m as f32 * 2.0944 + key as f32 + k * 1.48;
                    disc(s, run(g, 0.144 * a.cos(), 0.144 * a.sin(), 0.116, 0.), 0.043, 0.013, COAL, 0., 6);
                }
                bar(s, run(g, 0., 0., 0.061, 0.), [k * 0.225, -0.018], [k * 0.135, -0.357], 0.019, 0.041, BIRCH);
            }
            field.box3(s, 0., 0.986, 0.103, 0.806, 0.055, 0.068, STEEL, 3.);
        } else {
            for j in 0..5 {
                let p = run(field, 0., 0.911 + 0.171 * j as f32, 0.072, 0.);
                p.box3(s, 0., 0., 0., 0.944, 0.137, 0.041, STEEL, 3.);
                p.box3(s, 0.324, 0.017, 0.024, 0.089, 0.091, 0.035, AMBER, 74.125);
                p.box3(s, -0.126, 0.037, 0.024, 0.523, 0.053, 0.011, INK, 0.);
            }
        }
        for j in 0..6 {
            let lit = (j + i + key) % 4 == 0;
            field.box3(
                s,
                -0.331 + j as f32 * 0.135,
                0.619,
                0.082,
                0.077,
                0.127,
                0.045,
                if lit { TUBE } else { COAL },
                if lit { 74.125 } else { 0. },
            );
        }
        let rear = run(f, (i as f32 - 1.) * 1.154, 0., -0.596, SOUTH);
        rear.box3(s, 0., 0.211, 0., 1.108, 1.862, 0.061, c, 115.);
        grille(s, run(rear, 0., 1.626, 0.028, 0.), 0.917, 0.347, 6);
        rear.box3(s, -0.411, 0.796, 0.056, 0.065, 0.381, 0.047, INK, 0.);
    }
}

// The rail returns along one side of the bed, leaving the other open.
pub(super) fn exam(s: &mut MeshStream, f: Frame, n: usize) {
    let bed = run(f, -0.201, 0., 0., 0.);
    care::gurney(s, bed, n);
    f.box3(s, 0., 0.24, -1.289, 2.147, 1.695, 0.128, TEAL, 114.);
    f.box3(s, 1.026, 0.32, -0.248, 0.097, 1.581, 1.923, MOSS, 133.);
    if s.recording() {
        return;
    }
    for x in [-1., 1.] {
        f.box3(s, 1.075 * x, 0., -1.311, 0.064, 2.071, 0.071, RIM, 3.);
    }
    f.box3(s, 1.025, 0., 0.741, 0.064, 2.056, 0.066, RIM, 3.);
    f.box3(s, 1.025, 2.002, -0.265, 0.061, 0.071, 2.114, RIM, 3.);
    for j in 0..10 {
        let p = run(f, 1.031, 0.314, 0.578 - j as f32 * 0.189, 0.153);
        p.box3(s, 0., 0., 0., 0.159, 1.597, 0.111, tint(MOSS, 1.115), 133.);
        p.box3(s, 0., 1.587, 0., 0.022, 0.127, 0.023, CHALK, 3.);
    }
    f.box3(s, 0., 1.671, -1.147, 2.085, 0.168, 0.174, PARCHMENT, 0.);
    f.box3(s, 0., 1.659, -1.126, 1.828, 0.032, 0.157, TUBE, 74.);
    let mast = run(f, -0.84, 0., -1.14, 0.);
    mast.cyl(s, 0., 0., 0., 0.028, 1.642, RIM, 3., 8, 0.028, 1.);
    mast.box3(s, 0., 1.123, 0.016, 0.297, 0.045, 0.317, COAL, 3.);
    instruments::tube(s, run(mast, 0., 1.169, 0.034, 0.069), 22, 0.404);
}
