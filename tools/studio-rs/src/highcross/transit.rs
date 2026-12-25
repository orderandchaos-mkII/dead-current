//! Working faces of the station. A gate line is porous even with all its
//! leaves dead. The wide break is on the side of the parcel lift.
use super::instruments::SHELL;
use super::*;
use crate::landmarks::{bar, disc};

pub(super) fn handpiece(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 0.442, 0.721, 0.328, STEEL, 3.);
    f.box3(s, 0., 0.054, 0.149, 0.388, 0.558, 0.089, TEAL, 3.);
    f.box3(s, 0.068, 0.463, 0.198, 0.176, 0.083, 0.024, INK, 0.);
    f.box3(s, 0.061, 0.502, 0.214, 0.143, 0.017, 0.01, TUBE, 74.125);
    for row in 0..4 {
        for col in 0..3 {
            f.box3(
                s,
                -0.012 + 0.063 * col as f32,
                0.167 + 0.064 * row as f32,
                0.211,
                0.046,
                0.041,
                0.051,
                if row == 0 && col == 0 { VERMILION } else { CHALK },
                0.,
            );
        }
    }
    f.box3(s, -0.119, 0.136, 0.251, 0.076, 0.413, 0.08, INK, 3.);
    for y in [0.15, 0.51] {
        disc(s, run(f, -0.124, y, 0.195, 0.), 0.077, 0.162, INK, 0., 10);
    }
    // Braided handset loop and change chute.
    let wire = run(f, -0.114, 0.09, 0.206, 0.);
    for (a, b) in [
        ([0., 0.], [-0.072, -0.269]),
        ([-0.072, -0.269], [-0.122, -0.287]),
        ([-0.122, -0.287], [-0.168, -0.229]),
        ([-0.168, -0.229], [-0.135, 0.18]),
        ([-0.135, 0.18], [-0.077, 0.275]),
    ] {
        bar(s, wire, a, b, 0.023, 0.02, INK);
    }
    f.box3(s, 0.06, 0.049, 0.169, 0.132, 0.083, 0.119, INK, 0.);
}

pub(super) fn phone(s: &mut MeshStream, f: Frame, outdoor: bool, id: usize) {
    let paint = if outdoor { VERMILION } else { TEAL };
    let h = if outdoor { 2.563 } else { 2.295 };
    f.box3(s, 0., 0., -0.531, 1.192, h, 0.186, paint, 115.);
    for side in [-1., 1.] {
        f.box3(s, side * 0.547, 0., 0., 0.116, 0.924, 1.226, paint, 115.);
        f.box3(s, side * 0.557, 0.899, 0.556, 0.11, h - 0.922, 0.128, paint, 3.);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 1.238, 0.079, 1.344, STEEL, 3.);
    f.box3(s, 0., h - 0.253, 0., 1.24, 0.302, 1.34, paint, 3.);
    f.box3(s, 0., h + 0.015, 0., 1.313, 0.083, 1.411, INK, 3.);
    for side in [-1., 1.] {
        let g = run(f, side * 0.561, 0., 0., side * EAST);
        for y in [0.92, 1.83] {
            g.box3(s, 0., y, 0., 1.17, 0.05, 0.104, CHALK, 0.);
        }
        g.box3(s, -side * 0.197, 0.93, 0., 0.064, h - 1.17, 0.057, STEEL, 3.);
        g.box3(s, side * 0.336, 0.93, 0., 0.266, h - 1.17, 0.021, INK, 119.);
        if outdoor {
            plate(s, run(g, 0., 1.976, 0.076, 0.), 32, 0.753, 0.361, true)
        }
    }
    let g = run(f, 0., 0., -0.433, 0.);
    g.box3(s, 0., 0.938, 0.189, 0.961, 0.059, 0.452, SHELL, 3.);
    g.box3(s, 0., 1.031, 0.036, 0.899, 0.906, 0.049, CHALK, 114.);
    handpiece(s, run(g, 0.134, 1.113, 0.234, 0.));
    print(s, g, if id % 2 == 0 { 24 } else { 31 }, -0.279, 1.2, 0.079, 0.244, 0.357, false);
    batten(s, run(f, 0., h - 0.306, 0.112, 0.), 0.729, if outdoor || id % 3 == 1 { AMBER } else { TUBE });
    plate(s, run(f, 0., h - 0.225, 0.684, 0.), 32, 0.446, 0.208, true);
}

fn pillar(s: &mut MeshStream, f: Frame, advance: bool) {
    f.box3(s, 0., 0., 0., 0.398, 1.112, 1.78, STEEL, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.082, 0., 0.426, 0.078, 1.818, INK, 0.);
    f.box3(s, 0., 0.933, 0., 0.426, 0.195, 1.818, RIM, 3.);
    f.box3(s, 0., 1.14, 0., 0.345, 0.036, 1.738, INK, 0.);
    for sign in [-1., 1.] {
        let g = run(f, 0., 0., 0., if sign > 0. { 0. } else { SOUTH });
        g.box3(s, 0., 0.883, 0.925, 0.282, 0.198, 0.06, INK, 0.);
        let col = if advance && sign > 0. { TUBE } else { STOP };
        g.box3(s, 0., 0.964, 0.96, 0.143, 0.043, 0.025, col, 74.125);
        g.box3(s, 0., 1.148, 0.611, 0.182, 0.143, 0.209, OCHRE, 3.);
        g.box3(s, 0., 1.24, 0.713, 0.146, 0.026, 0.01, INK, 0.);
        for z in [-0.629, 0., 0.629] {
            g.box3(s, 0.201, 0.189, z, 0.018, 0.669, 0.021, INK, 0.);
        }
    }
}

fn bench(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0.076, 0., 2.65, 0.377, 0.622, TEAL, 3.);
    f.box3(s, 0., 0.425, -0.231, 2.65, 0.428, 0.149, TEAL, 3.);
    if s.recording() {
        return;
    }
    for i in -1..=1 {
        let x = i as f32 * 0.869;
        let col = if i == 1 { OCHRE } else { VERMILION };
        f.box3(s, x, 0.424, -0.201, 0.803, 0.462, 0.117, col, 3.);
        f.box3(s, x, 0.386, 0.063, 0.803, 0.098, 0.543, col, 3.);
        for side in [-1., 1.] {
            f.box3(s, x + side * 0.396, 0.453, 0.061, 0.043, 0.179, 0.349, STEEL, 3.);
        }
    }
    for x in [-0.96, 0.96] {
        f.box3(s, x, -0.05, 0., 0.117, 0.246, 0.641, INK, 3.);
    }
}

pub(super) fn concourse(s: &mut MeshStream, f: Frame, h: f32) {
    for (i, x) in [3.7, 5.59, 7.48, 10.43, 12.32, 14.21].into_iter().enumerate() {
        pillar(s, run(f, x, 0., 26.44, 0.), matches!(i, 2 | 3));
    }
    for (u, v, a) in [(4.26, 19., EAST), (13.75, 13., -EAST), (13.75, 9.34, -EAST), (4.26, 12.8, EAST)] {
        bench(s, run(f, u, 0., v, a));
    }
    if s.recording() {
        return;
    }
    // The two approach signs frame a clock. From either direction the
    // last bus is due in one minute. The southern exit has its own clock.
    let clock = run(f, 9.366, 2.402, 26.17, 0.);
    clock.box3(s, 0., 0.878, 0., 0.112, h - 3.28, 0.124, STEEL, 3.);
    clock.box3(s, 0., 0., 0., 0.972, 0.972, 0.288, INK, 3.);
    for turn in [0., SOUTH] {
        let p = run(clock, 0., 0., 0., turn);
        p.box3(s, 0., 0.024, 0.144, 0.923, 0.923, 0.034, RIM, 3.);
        print(s, p, 128, 0., 0.052, 0.172, 0.868, 0.868, false);
    }
    for (x, z, id, yaw) in [(6.34, 26.17, 13, 0.), (12.39, 26.17, 14, 0.), (9.3, 9.02, 11, SOUTH)] {
        let g = run(f, x, 2.363, z, yaw);
        for k in [-1.45, 1.45] {
            g.box3(s, k, 0.783, 0., 0.062, h - 3.15, 0.072, STEEL, 3.);
        }
        plate(s, g, id, 3.786, 1.016, false);
        batten(s, run(g, 0., 0.016, -0.068, 0.), 2.473, TUBE);
    }
    for (x, z, a) in [(13.24, 0.47, 0.), (4.73, 35.54, SOUTH)] {
        let g = run(f, x, 1.41, z, a);
        plate(s, g, 18, 3.94, 2.519, true);
        batten(s, run(g, 0., 2.61, 0.34, 0.), 3.1, AMBER);
    }
    for side in [-1., 1.] {
        let x = 9. + 1.079 * side;
        f.box3(s, x, 0.006, 25.35, 0.149, 0.016, 20.88, OCHRE, 117.);
    }
}

pub(super) fn calls(s: &mut MeshStream, f: Frame) {
    for (i, (x, z, turn)) in [
        (4., 4.05, EAST),
        (4., 5.37, EAST),
        (4., 6.69, EAST),
        (4., 8.01, EAST),
        (11., 21.78, -EAST),
        (11., 23.1, -EAST),
        (11., 24.42, -EAST),
        (11., 25.74, -EAST),
    ]
    .into_iter()
    .enumerate()
    {
        phone(s, run(f, x, 0., z, turn), false, i);
    }
    for (x, z, turn) in [(11.58, 8., -EAST), (4.16, 21., EAST)] {
        bench(s, run(f, x, 0., z, turn));
    }
}
