//! Clinical and municipal rooms. Material, proportions and silhouette
//! change before a visitor reads the sign on the door.
use super::{instruments::*, *};
use crate::landmarks::disc;

pub(super) fn gurney(s: &mut MeshStream, f: Frame, n: usize) {
    let enamel = if n % 2 == 0 { TEAL } else { STEEL };
    f.box3(s, 0., 0.195, 0., 0.841, 0.613, 2.134, enamel, 3.);
    f.box3(s, 0., 0.812, -1.022, 0.948, 0.476, 0.119, enamel, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.719, 0., 0.972, 0.142, 2.171, RIM, 3.);
    f.box3(s, 0., 0.85, 0., 0.931, 0.138, 2.095, CHALK, 0.);
    f.box3(s, 0., 0.973, -0.691, 0.793, 0.146, 0.456, SHELL, 0.);
    f.box3(s, 0., 0.974, 0.419, 0.954, 0.081, 1.326, tint(TEAL, 1.35), 0.);
    f.box3(s, 0., 1.064, -0.145, 0.954, 0.038, 0.206, CHALK, 0.);
    for x in [-0.457, 0.457] {
        for z in [-0.747, 0.747] {
            let g = run(f, x, 0., z, if x < 0. { -EAST } else { EAST });
            g.box3(s, 0., 0.071, 0., 0.068, 0.762, 0.085, STEEL, 3.);
            disc(s, run(g, 0., 0.105, 0., 0.), 0.109, 0.074, INK, 0., 9);
            disc(s, run(g, 0., 0.105, 0.075, 0.), 0.046, 0.013, RIM, 3., 9);
        }
        for z in [-0.74, 0.127] {
            f.box3(s, x, 0.821, z, 0.037, 0.338, 0.048, STEEL, 3.);
        }
        f.box3(s, x, 1.137, -0.31, 0.06, 0.054, 0.951, RIM, 3.);
    }
    f.box3(s, 0., 0.794, 1.053, 0.935, 0.443, 0.106, enamel, 3.);
    plate(s, run(f, 0.082, 0.868, 1.123, 0.), 36, 0.561, 0.27, false);
}

pub(super) fn ward(s: &mut MeshStream, f: Frame) {
    // A plugged-in portable ECG cart for every other treatment bay.
    for (i, x) in [4.021, 7.37, 10.77].into_iter().enumerate() {
        gurney(s, run(f, x, 0., 2.056, 0.), i);
        let g = run(f, x + 1.211, 0., 1.229, 0.);
        g.box3(s, 0., 0.141, 0., 0.803, 0.865, 0.671, SHELL, 3.);
        if !s.recording() {
            g.box3(s, 0., 0.031, 0., 0.712, 0.127, 0.623, INK, 3.);
            for j in 0..3 {
                let y = 0.264 + j as f32 * 0.217;
                g.box3(s, 0., y, 0.341, 0.71, 0.198, 0.064, TEAL, 3.);
                g.box3(s, 0., y + 0.1, 0.379, 0.352, 0.031, 0.047, SHELL, 3.);
            }
            if i != 2 {
                tube(s, run(g, 0., 1.013, -0.12, 0.), 22, 0.763)
            }
            let mount = run(f, x, 0., 0.41, 0.);
            mount.box3(s, 0., 0.267, -0.06, 3.353, 2.826, 0.158, tint(TEAL, 0.612), 115.);
            mount.box3(s, 0., 1.472, 0., 3.373, 0.334, 0.261, RIM, 3.);
            batten(s, run(mount, 0., 1.47, 0.134, 0.), 1.241, TUBE);
            for u in [-0.895, -0.736] {
                disc(s, run(mount, u, 1.662, 0.127, 0.), 0.067, 0.042, TEAL, 3., 9)
            }
            if i == 1 {
                plate(s, run(mount, 0., 2.012, 0.074, 0.), 26, 0.652, 0.912, false)
            }
        }
    }
    for (x, z, a) in [(13.52, 8.212, 0.), (9.98, 8.212, 0.)] {
        let g = run(f, x, 0., z, a);
        g.box3(s, 0., 0., 0., 3.359, 1.184, 0.863, TEAL, 114.);
        if !s.recording() {
            g.box3(s, 0., 1.091, 0., 3.467, 0.116, 1.013, CHALK, 3.);
            g.box3(s, 0., 0.24, 0.463, 3.262, 0.121, 0.084, STEEL, 3.);
            tube(s, run(g, -0.738, 1.206, -0.142, SOUTH), 22, 0.568);
            plate(s, run(g, 0.441, 0.431, 0.484, 0.), 36, 1.26, 0.613, false);
        }
    }
}
