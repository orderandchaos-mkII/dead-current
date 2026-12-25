//! Small high-street trades. A whole station fits inside a single bay of
//! joinery. Draw the big silhouettes first so movement, bullets and sight
//! rays use the same shape. Loose objects on the counter have no hull.
use super::*;
use crate::landmarks::{bar, disc, duct as pipe};
const WOOD: Dye = [0.45, 0.294, 0.161];
const PEARL: Dye = [0.75, 0.763, 0.678];
const LACQUER: Dye = [0.218, 0.094, 0.094];

fn top(s: &mut MeshStream, f: Frame, id: u8, width: f32, depth: f32, lit: bool) {
    let (w, d) = (width * 0.5, depth * 0.5);
    let at = s.verts.len();
    s.quad(
        f.pt(-w, 0., d),
        f.pt(w, 0., d),
        f.pt(w, 0., -d),
        f.pt(-w, 0., -d),
        [0.935; 3],
        if lit { 112. } else { 111. },
        1.,
        None,
    );
    register(s, at, id);
}

fn dresser(s: &mut MeshStream, f: Frame, w: f32, d: f32, c: Dye) {
    f.box3(s, 0., 0.076, 0., w - 0.06, 0.752, d - 0.065, c, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., w - 0.154, 0.122, d - 0.152, INK, 3.);
    f.box3(s, 0., 0.788, 0., w, 0.074, d, PEARL, 3.);
    let n = (w / 0.451).round() as usize;
    for j in 0..n {
        let x = w * 0.965 * ((j as f32 + 0.5) / n as f32 - 0.5);
        f.box3(s, x, 0.138, d * 0.5 - 0.031, w * 0.924 / n as f32, 0.617, 0.04, tint(c, 1.268), 0.);
        f.box3(s, x, 0.659, d * 0.5 - 0.012, 0.17, 0.036, 0.036, INK, 3.);
    }
}

// A shallow silver-gelatin print bath and a bellows enlarger. The second
// station in the room upstairs is a horizontal backlit proofing desk.
pub(super) fn photo(s: &mut MeshStream, f: Frame, proofs: bool) {
    dresser(s, f, 1.735, 0.844, if proofs { STEEL } else { TEAL });
    f.box3(s, 0., 0.861, -0.35, 1.685, 1.112, 0.131, INK, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 1.907, -0.163, 1.731, 0.106, 0.45, STEEL, 3.);
    batten(s, run(f, 0., 1.852, -0.032, 0.), 1.429, if proofs { ICE } else { STOP });
    if proofs {
        print(s, f, 135, 0., 0.966, -0.276, 1.138, 0.882, true);
        f.box3(s, 0., 0.862, 0.039, 1.041, 0.053, 0.614, INK, 0.);
        top(s, run(f, 0., 0.923, 0.043, -0.036), 135, 0.741, 0.555, true);
        for x in [-0.66, 0.654] {
            f.cyl(s, x, 0.86, 0.156, 0.128, 0.058, STEEL, 3., 12, 0.128, 1.);
            f.cyl(s, x, 0.915, 0.156, 0.106, 0.013, RIM, 3., 12, 0.106, 1.);
        }
    } else {
        let b = run(f, -0.353, 0.862, 0.102, 0.);
        b.box3(s, 0., 0., 0., 0.698, 0.059, 0.56, RIM, 3.);
        b.box3(s, 0., 0., -0.312, 0.095, 0.949, 0.091, CHALK, 3.);
        b.box3(s, 0., 0.671, -0.142, 0.111, 0.142, 0.398, STEEL, 3.);
        b.cyl(s, 0., 0.652, 0., 0.214, 0.207, LACQUER, 0., 12, 0.129, 1.);
        b.cyl(s, 0., 0.583, 0., 0.187, 0.094, INK, 3., 12, 0.218, 1.);
        for i in 0..5 {
            b.box3(s, 0., 0.401 + i as f32 * 0.039, 0., 0.273, 0.024, 0.239, STEEL, 3.);
        }
        b.cyl(s, 0., 0.324, 0., 0.079, 0.213, INK, 3., 10, 0.1, 1.);
        b.cyl(s, 0., 0.312, 0., 0.065, 0.02, STOP, 74., 10, 0.064, 1.);
        top(s, run(b, 0., 0.068, 0., 0.069), 135, 0.344, 0.266, false);
        for j in 0..2 {
            let p = run(f, 0.204 + 0.354 * j as f32, 0.863, 0.116, 0.);
            p.box3(s, 0., 0., 0., 0.318, 0.081, 0.502, if j == 0 { RIM } else { VERMILION }, 0.);
            p.box3(s, 0., 0.071, 0., 0.273, 0.018, 0.45, STEEL, 119.);
            p.box3(s, 0., 0.084, 0., 0.21, 0.012, 0.315, PEARL, 0.);
        }
        // Two strips hanging from the dryer, above the baths.
        for x in [0.272, 0.582] {
            f.box3(s, x, 1.074, -0.261, 0.21, 0.824, 0.012, LACQUER, 0.);
            for y in [1.098, 1.294, 1.49, 1.686] {
                print(s, f, 135, x, y, -0.248, 0.175, 0.168, false);
            }
            f.box3(s, x, 1.828, -0.245, 0.058, 0.103, 0.047, OCHRE, 0.);
        }
    }
}

pub(super) fn turntable(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 2.273, 0.822, WOOD);
    for x in [-0.91, 0.91] {
        f.box3(s, x, 0.862, 0., 0.423, 0.68, 0.48, LACQUER, 131.);
    }
    if s.recording() {
        return;
    }
    for x in [-0.91, 0.91] {
        f.box3(s, x, 0.884, 0.242, 0.38, 0.631, 0.029, INK, 0.);
        for (y, r) in [(1.088, 0.162), (1.39, 0.086)] {
            disc(s, run(f, x, y, 0.258, 0.), r, 0.014, STEEL, 3., 14);
            disc(s, run(f, x, y, 0.268, 0.), r * 0.776, 0.017, INK, 0., 14);
            disc(s, run(f, x, y, 0.284, 0.), r * 0.335, 0.018, WOOD, 0., 10);
        }
    }
    let p = run(f, -0.245, 0.862, 0.063, -0.064);
    p.box3(s, 0., 0., 0., 0.708, 0.1, 0.522, INK, 3.);
    p.cyl(s, -0.064, 0.096, 0., 0.228, 0.045, RIM, 3., 22, 0.224, 1.);
    top(s, run(p, -0.064, 0.151, 0., 0.), 132, 0.411, 0.411, false);
    p.cyl(s, -0.064, 0.15, 0., 0.009, 0.019, RIM, 3., 6, 0.009, 1.);
    pipe(
        s,
        &[p.pt(0.242, 0.104, -0.15), p.pt(0.242, 0.19, -0.15), p.pt(0.143, 0.19, 0.098), p.pt(0.055, 0.171, 0.122)],
        0.013,
        RIM,
    );
    p.box3(s, 0.059, 0.155, 0.126, 0.072, 0.041, 0.031, VERMILION, 0.);
    f.box3(s, 0.416, 0.864, 0.031, 0.476, 0.216, 0.549, INK, 0.);
    for j in 0..7 {
        f.box3(
            s,
            0.419,
            0.9,
            -0.178 + j as f32 * 0.051,
            0.438,
            0.459 - 0.021 * j as f32,
            0.048,
            [CHALK, TEAL, LACQUER][j % 3],
            0.,
        );
    }
    let cover = run(f, 0.427, 0.939, 0.262, 0.077);
    cover.box3(s, 0., 0., 0., 0.416, 0.416, 0.019, CHALK, 0.);
    print(s, cover, 131, 0., 0., 0.016, 0.416, 0.416, false);
}

// The cabinet sits on tapered legs. The score lamps, knocker, return slot,
// flipper buttons and mechanical plunger remain visible at crouch height.
pub(super) fn orbital(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0.565, 0., 0.73, 0.351, 1.544, LACQUER, 3.);
    f.box3(s, 0., 0.915, -0.56, 0.76, 0.795, 0.33, INK, 3.);
    if s.recording() {
        f.box3(s, 0., 0., 0., 0.646, 0.57, 1.394, INK, 3.);
        return;
    }
    print(s, f, 133, 0., 1.142, -0.389, 0.698, 0.474, true);
    f.box3(s, 0., 1.647, -0.388, 0.713, 0.018, 0.018, TUBE, 74.);
    f.box3(s, 0., 1.012, -0.388, 0.667, 0.089, 0.028, STEEL, 3.);
    for x in [-1., 1.] {
        let g = run(f, 0., 0., x * 0.684, 0.);
        for j in [-1., 1.] {
            bar(s, g, [0.297 * j, 0.612], [0.372 * j, 0.04], 0.061, 0.073, RIM);
            g.cyl(s, j * 0.372, 0., 0., 0.046, 0.058, INK, 3., 7, 0.044, 1.);
        }
        f.box3(s, 0.341 * x, 0.902, 0., 0.054, 0.075, 1.56, RIM, 3.);
        f.box3(s, 0.36 * x, 0.716, 0., 0.014, 0.092, 1.531, OCHRE, 0.);
        disc(s, run(f, x * 0.354, 0.794, 0.481, x * EAST), 0.041, 0.045, STOP, 74., 8);
    }
    top(s, run(f, 0., 0.919, 0.168, 0.), 134, 0.622, 1.11, true);
    for (x, z) in [(-0.123, -0.194), (0.083, -0.194), (-0.014, -0.022)] {
        f.cyl(s, x, 0.918, z, 0.077, 0.044, INK, 0., 10, 0.075, 1.);
        f.cyl(s, x, 0.959, z, 0.067, 0.013, AMBER, 74., 10, 0.066, 1.);
    }
    for (x, yaw) in [(-0.105, 0.357), (0.105, -0.357)] {
        run(f, x, 0.924, 0.585, yaw).box3(s, 0., 0., 0., 0.144, 0.039, 0.034, PEARL, 3.);
    }
    f.box3(s, 0., 0.911, 0.753, 0.731, 0.066, 0.069, STEEL, 3.);
    f.box3(s, -0.017, 0.582, 0.777, 0.326, 0.271, 0.042, INK, 0.);
    f.box3(s, -0.063, 0.756, 0.812, 0.046, 0.066, 0.041, VERMILION, 0.);
    disc(s, run(f, 0.242, 0.738, 0.761, 0.), 0.024, 0.115, STEEL, 3., 8);
    disc(s, run(f, 0.242, 0.738, 0.857, 0.), 0.043, 0.042, RIM, 3., 10);
}

// The optician has a trial lens tray with a pair of counterweighted test
// wheels. The station clockmaker has four different sizes of service clock.
pub(super) fn lens(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 1.976, 0.87, TEAL);
    f.box3(s, -0.483, 0.859, -0.29, 0.774, 1.326, 0.177, RIM, 3.);
    f.box3(s, 0.79, 0.859, -0.129, 0.108, 1.354, 0.109, STEEL, 3.);
    if s.recording() {
        return;
    }
    print(s, f, 136, -0.483, 1.097, -0.189, 0.719, 1.013, true);
    f.box3(s, 0.456, 1.913, -0.121, 0.674, 0.08, 0.091, PEARL, 3.);
    f.box3(s, 0.229, 1.724, -0.081, 0.068, 0.251, 0.122, STEEL, 3.);
    for x in [0.094, 0.366] {
        let g = run(f, x, 1.632, 0., 0.);
        disc(s, g, 0.134, 0.113, RIM, 3., 14);
        disc(s, run(g, 0., 0., 0.102, 0.), 0.112, 0.034, INK, 3., 12);
        for k in 0..6 {
            let a = k as f32 * SOUTH / 3.;
            disc(s, run(g, a.sin() * 0.077, a.cos() * 0.077, 0.121, 0.), 0.026, 0.028, LACQUER, 3., 7);
        }
    }
    f.box3(s, 0.343, 0.863, 0.133, 0.921, 0.108, 0.468, LACQUER, 0.);
    for j in 0..12 {
        let x = 0.014 + (j % 6) as f32 * 0.136;
        let z = 0.031 + (j / 6) as f32 * 0.196;
        f.cyl(s, x, 0.943, z, 0.057, 0.041, if j % 2 == 0 { VERMILION } else { CHALK }, 0., 8, 0.055, 1.);
        f.cyl(s, x, 0.973, z, 0.04, 0.017, STEEL, 3., 8, 0.039, 1.);
    }
}

pub(super) fn clocks(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 2.524, 0.824, WOOD);
    f.box3(s, 0., 0.846, -0.303, 2.524, 1.293, 0.191, TEAL, 115.);
    if s.recording() {
        return;
    }
    for (x, y, w) in [(-0.703, 1.102, 0.947), (0.226, 1.341, 0.64), (0.862, 1.513, 0.416), (0.842, 0.984, 0.317)] {
        plate(s, run(f, x, y, -0.162, 0.), 128, w, w, false);
    }
    f.box3(s, 0., 2.139, -0.197, 2.529, 0.061, 0.429, INK, 3.);
    batten(s, run(f, 0., 2.03, -0.066, 0.), 1.92, AMBER);
    for j in 0..3 {
        let p = run(f, -0.879 + j as f32 * 0.379, 0.864, 0.19, 0.);
        p.box3(s, 0., 0., 0., 0.319, 0.211, 0.136, [VERMILION, PEARL, OCHRE][j], 0.);
        p.box3(s, 0., 0.059, 0.071, 0.237, 0.117, 0.012, INK, 0.);
        p.box3(s, -0.049, 0.106, 0.082, 0.087, 0.028, 0.013, AMBER, 74.);
    }
}

pub(super) fn sewing(s: &mut MeshStream, f: Frame, c: Dye) {
    dresser(s, f, 1.734, 0.936, c);
    f.box3(s, 0.079, 0.861, -0.131, 0.242, 0.436, 0.226, CHALK, 3.);
    if s.recording() {
        return;
    }
    // A spool bar stands behind the head. Keep the needle side open.
    for x in [-0.779, 0.779] {
        f.box3(s, x, 0.859, -0.398, 0.045, 1.167, 0.045, STEEL, 3.);
    }
    f.box3(s, 0., 1.902, -0.391, 1.621, 0.067, 0.158, WOOD, 0.);
    for k in 0..10 {
        let x = -0.623 + k as f32 * 0.138;
        if k == 3 || k == 7 {
            continue;
        }
        f.cyl(s, x, 1.958, -0.388, 0.053, 0.201, [TEAL, PEARL, LACQUER, OCHRE, INK][k % 5], 133., 8, 0.043, 1.);
        f.cyl(s, x, 2.151, -0.388, 0.024, 0.043, RIM, 3., 7, 0.024, 1.);
    }
    f.box3(s, 0., 1.828, -0.388, 1.409, 0.083, 0.094, STEEL, 3.);
    f.box3(s, 0., 1.807, -0.361, 1.32, 0.029, 0.072, AMBER, 74.);
    f.box3(s, -0.197, 0.861, -0.103, 0.967, 0.042, 0.456, CHALK, 3.);
    f.box3(s, -0.157, 1.219, -0.129, 0.713, 0.188, 0.217, CHALK, 3.);
    f.box3(s, -0.437, 1.106, -0.117, 0.163, 0.247, 0.22, CHALK, 3.);
    f.box3(s, -0.439, 0.935, -0.076, 0.012, 0.248, 0.017, INK, 3.);
    f.box3(s, -0.194, 1.252, -0.015, 0.442, 0.037, 0.016, VERMILION, 0.);
    disc(s, run(f, 0.084, 1.242, 0., 0.), 0.064, 0.046, STEEL, 3., 10);
    disc(s, run(f, 0.192, 1.267, -0.144, EAST), 0.131, 0.066, RIM, 3., 12);
    f.box3(s, -0.467, 0.904, 0.218, 0.349, 0.038, 0.587, VERMILION, 133.);
    let hem = |x: f32| 0.401 + 0.075 * x.sin();
    let cloth = |t: f32, bottom: bool| {
        f.pt(
            -0.642 + t * 0.349,
            if bottom { hem(t * 3.1 - 1.43) } else { 0.934 },
            0.493 + if bottom { 0.023 * (t * 18.).sin() } else { 0. },
        )
    };
    for j in 0..14 {
        let (a, b) = (j as f32 / 14., (j + 1) as f32 / 14.);
        s.quad(cloth(a, true), cloth(b, true), cloth(b, false), cloth(a, false), VERMILION, 133., 1., None);
    }
    for j in 0..5 {
        let p = if j == 0 {
            run(f, 0.093, 1.406, -0.126, 0.)
        } else {
            run(f, 0.438 + (j % 2) as f32 * 0.17, 0.863, 0.071 + (j / 3) as f32 * 0.176, 0.)
        };
        p.cyl(s, 0., 0., 0., 0.061, 0.139, [TEAL, OCHRE, PEARL, LACQUER, INK][j], 133., 10, 0.061, 1.);
        p.cyl(s, 0., 0.134, 0., 0.037, 0.031, CHALK, 0., 8, 0.037, 1.);
    }
    for j in 0..3 {
        f.box3(s, 0.503, 0.866 + j as f32 * 0.066, -0.222, 0.454, 0.065, 0.339, [TEAL, OCHRE, STEEL][j], 133.);
    }
}

pub(super) fn blooms(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 2.316, 0.472, 0.901, TEAL, 115.);
    f.box3(s, 0., 0.472, -0.203, 2.316, 0.453, 0.474, WOOD, 0.);
    if s.recording() {
        return;
    }
    // Dark enamel buckets. Vary how heavily yesterday's bunches droop.
    for i in 0..8 {
        let g = run(
            f,
            -0.867 + (i % 4) as f32 * 0.578,
            if i < 4 { 0.469 } else { 0.922 },
            if i < 4 { 0.221 } else { -0.222 },
            0.,
        );
        g.cyl(s, 0., 0., 0., 0.142, 0.289, INK, 3., 9, 0.198, 1.);
        g.cyl(s, 0., 0.264, 0., 0.2, 0.032, RIM, 3., 9, 0.202, 1.);
        g.cyl(s, 0., 0.282, 0., 0.184, 0.021, TEAL, 3., 9, 0.184, 1.);
        if i == 2 {
            continue;
        }
        for j in 0..5 {
            let p = run(g, 0., 0., 0., (j * 37 + i) as f32 * 0.409);
            let h = 0.621 + ((i * 3 + j * 4) % 7) as f32 * 0.041;
            let dye = [CHALK, [0.941, 0.321, 0.389], OCHRE, VERMILION][(i + j / 4) % 4];
            bar(s, p, [0., 0.275], [0.173, h], 0.017, 0.018, TEAL);
            bar(s, p, [0.067, 0.416], [0.236, 0.569 + j as f32 * 0.019], 0.073, 0.044, [0.217, 0.449, 0.201]);
            p.cyl(s, 0.173, h - 0.079, 0., 0.036, 0.114, dye, 133., 5, 0.102, 1.);
            p.cyl(s, 0.173, h + 0.02, 0., 0.069, 0.046, tint(dye, 1.26), 0., 5, 0.038, 1.);
        }
    }
    f.box3(s, 0., 0.273, 0.46, 1.083, 0.138, 0.037, CHALK, 0.);
    for j in 0..6 {
        f.box3(s, -0.389 + 0.153 * j as f32, 0.321, 0.482, 0.1, 0.035, 0.009, INK, 0.);
    }
}

pub(super) fn fryer(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 1.794, 0.945, RIM);
    f.box3(s, 0., 0.855, -0.361, 1.775, 1.074, 0.173, STEEL, 115.);
    f.box3(s, 0., 1.753, -0.019, 1.788, 0.344, 0.894, STEEL, 115.);
    if s.recording() {
        return;
    }
    grille(s, run(f, 0., 1.794, 0.443, 0.), 1.61, 0.231, 5);
    batten(s, run(f, 0., 1.662, 0.076, 0.), 1.323, AMBER);
    for i in [-1., 1.] {
        let t = run(f, i * 0.447, 0.86, 0.041, 0.);
        t.box3(s, 0., 0., 0., 0.846, 0.226, 0.679, RIM, 3.);
        t.box3(s, 0., 0.213, 0., 0.756, 0.017, 0.589, LACQUER, 3.);
        for j in [-1., 1.] {
            let b = run(t, j * 0.188, 0.196, 0., 0.);
            // Fold both ends of the basket back over the rail.
            for side in [-1., 1.] {
                b.box3(s, side * 0.16, 0., 0., 0.013, 0.076, 0.536, PEARL, 3.);
                b.box3(s, 0., 0., side * 0.269, 0.328, 0.076, 0.013, PEARL, 3.);
            }
            for k in 0..5 {
                b.box3(s, 0., 0.031 + 0.004 * (k % 2) as f32, k as f32 * 0.081 - 0.162, 0.315, 0.011, 0.011, WOOD, 3.);
            }
            pipe(s, &[b.pt(0., 0.06, 0.274), b.pt(0., 0.158, 0.322), b.pt(0., 0.158, 0.457)], 0.019, RIM);
            b.box3(s, 0., 0.126, 0.461, 0.067, 0.064, 0.161, if j == i { INK } else { VERMILION }, 3.);
            disc(s, run(t, j * 0.21, 0.128, 0.333, 0.), 0.053, 0.049, INK, 3., 10);
        }
    }
}

// An enamelled tea urn with a heat-proof spigot, one full pot and a stack
// of thick stoneware mugs. Doubles as a portable stand at the laundry.
pub(super) fn tea(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 1.753, 0.84, LACQUER);
    f.box3(s, 0., 0.86, -0.347, 1.639, 1.418, 0.109, WOOD, 131.);
    if s.recording() {
        return;
    }
    print(s, f, 139, 0.168, 1.31, -0.281, 1.113, 0.777, false);
    batten(s, run(f, 0., 2.158, -0.193, 0.), 1.44, AMBER);
    let g = run(f, -0.501, 0.864, 0.112, 0.275);
    g.cyl(s, 0., 0., 0., 0.223, 0.213, INK, 3., 12, 0.179, 1.);
    g.cyl(s, 0., 0.189, 0., 0.24, 0.516, RIM, 3., 14, 0.237, 1.);
    g.cyl(s, 0., 0.698, 0., 0.259, 0.065, TEAL, 3., 14, 0.132, 1.);
    g.cyl(s, 0., 0.749, 0., 0.062, 0.042, INK, 3., 8, 0.06, 1.);
    g.box3(s, 0., 0.256, 0.254, 0.059, 0.051, 0.137, INK, 3.);
    g.box3(s, 0., 0.211, 0.292, 0.042, 0.125, 0.04, STEEL, 3.);
    g.box3(s, 0., 0.311, 0.323, 0.064, 0.042, 0.103, VERMILION, 0.);
    for j in 0..6 {
        let p = run(f, 0.13 + (j % 3) as f32 * 0.183, 0.863 + (j / 3) as f32 * 0.102, 0.247, 0.);
        p.cyl(s, 0., 0., 0., 0.059, 0.131, PEARL, 0., 8, 0.072, 1.);
        p.cyl(s, 0., 0.117, 0., 0.058, 0.023, STEEL, 0., 8, 0.06, 1.);
        p.box3(s, 0.081, 0.026, 0., 0.049, 0.081, 0.041, PEARL, 0.);
    }
    let pot = run(f, 0.548, 0.862, -0.085, 0.631);
    pot.cyl(s, 0., 0., 0., 0.084, 0.206, TEAL, 0., 9, 0.108, 1.);
    pot.cyl(s, 0., 0.193, 0., 0.114, 0.045, CHALK, 0., 9, 0.045, 1.);
    bar(s, pot, [-0.031, 0.048], [-0.179, 0.195], 0.054, 0.052, TEAL);
    bar(s, pot, [0.118, 0.062], [0.125, 0.172], 0.066, 0.054, TEAL);
}

pub(super) fn keys(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 2.413, 0.862, WOOD);
    f.box3(s, 0., 0.862, -0.282, 2.36, 1.437, 0.217, LACQUER, 131.);
    if s.recording() {
        return;
    }
    print(s, f, 141, 0., 1.22, -0.167, 2.292, 0.918, false);
    for k in 0..18 {
        if matches!(k, 2 | 5 | 7 | 10 | 11 | 16) {
            continue;
        }
        let p = run(f, ((k % 6) as f32 - 2.5) * 0.382, 1.334 + (k / 6) as f32 * 0.298, -0.142, 0.);
        p.box3(s, 0.051, 0.037, 0., 0.029, 0.042, 0.065, RIM, 3.);
        p.box3(s, 0.044, -0.057, 0.039, 0.053, 0.117, 0.019, if k % 3 == 1 { VERMILION } else { OCHRE }, 0.);
        p.box3(s, 0.082, -0.081, 0.032, 0.014, 0.124, 0.017, CHALK, 3.);
    }
    f.box3(s, 0., 2.237, -0.188, 2.418, 0.082, 0.464, WOOD, 0.);
    batten(s, run(f, 0., 2.169, -0.044, 0.), 1.926, AMBER);
    let bell = run(f, -0.961, 0.864, 0.224, 0.);
    bell.cyl(s, 0., 0., 0., 0.098, 0.068, INK, 3., 10, 0.096, 1.);
    bell.cyl(s, 0., 0.061, 0., 0.094, 0.085, OCHRE, 3., 10, 0.046, 1.);
    bell.cyl(s, 0., 0.144, 0., 0.029, 0.035, CHALK, 3., 8, 0.03, 1.);
    let b = run(f, 0.249, 0.86, 0.155, -0.211);
    b.box3(s, 0., 0., 0., 0.684, 0.046, 0.376, INK, 0.);
    for x in [-0.16, 0.16] {
        b.box3(s, x, 0.044, 0., 0.313, 0.013, 0.351, CHALK, 0.);
        for i in 0..6 {
            b.box3(s, x, 0.054, i as f32 * 0.048 - 0.124, 0.263, 0.01, 0.009, STEEL, 0.);
        }
    }
}

pub(super) fn lost_property(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 2.237, 0.351, 0.872, STEEL, 3.);
    for (i, (x, w, h, d)) in [
        (-0.821, 0.511, 0.68, 0.385),
        (-0.352, 0.327, 0.791, 0.594),
        (0.208, 0.727, 0.497, 0.452),
        (0.833, 0.444, 0.761, 0.421),
    ]
    .into_iter()
    .enumerate()
    {
        let p = run(f, x, 0.351, -0.109 + 0.06 * i as f32, 0.);
        p.box3(s, 0., 0., 0., w, h, d, [LACQUER, TEAL, WOOD, INK][i], 133.);
        if s.recording() {
            continue;
        }
        for j in [-1., 1.] {
            p.box3(s, j * w * 0.306, 0., 0., 0.041, h + 0.013, d + 0.018, RIM, 3.);
            p.box3(s, j * w * 0.306, h * 0.824, d * 0.5 + 0.015, 0.078, 0.071, 0.027, INK, 3.);
            p.box3(s, j * 0.086, h, 0., 0.024, 0.063, 0.026, INK, 0.);
        }
        p.box3(s, 0., h + 0.038, 0., 0.193, 0.031, 0.041, INK, 0.);
        p.box3(s, 0., h * 0.703, d * 0.5, 0.101, 0.175, 0.018, if i % 2 == 0 { CHALK } else { OCHRE }, 0.);
        p.box3(s, 0., h * 0.78, d * 0.5 + 0.013, 0.069, 0.013, 0.02, INK, 0.);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.251, 0., 2.281, 0.116, 0.931, OCHRE, 3.);
    for j in [-1., 1.] {
        f.box3(s, j * 1.091, 0.331, 0., 0.057, 0.59, 0.911, STEEL, 3.);
    }
}

// Jigs in the enamel works use the actual transfers seen around the
// district. Panels travelling through the shop still have corner clamps.
pub(super) fn enamel(s: &mut MeshStream, f: Frame, page: u8) {
    dresser(s, f, 2.531, 0.997, STEEL);
    f.box3(s, 0., 0.862, -0.303, 2.364, 1.343, 0.217, TEAL, 115.);
    if s.recording() {
        return;
    }
    for j in [-1., 1.] {
        f.box3(s, j * 1.149, 0.861, -0.163, 0.11, 1.538, 0.273, INK, 3.);
        f.box3(s, j * 1.023, 1.376, -0.027, 0.254, 0.113, 0.214, STEEL, 3.);
        f.box3(s, j * 1.073, 1.404, 0.09, 0.292, 0.058, 0.082, OCHRE, 3.);
    }
    f.box3(s, 0., 2.327, -0.119, 2.423, 0.125, 0.418, RIM, 3.);
    batten(s, run(f, 0., 2.248, -0.034, 0.), 1.844, ICE);
    plate(s, run(f, 0., 1.049, -0.108, 0.), page, 1.96, 0.84, false);
    for i in 0..4 {
        let p = run(f, 0.687 + (i % 2) as f32 * 0.254, 0.865, (i / 2) as f32 * 0.268, 0.);
        p.cyl(s, 0., 0., 0., 0.111, 0.176, [CHALK, INK, VERMILION, TEAL][i], 3., 10, 0.111, 1.);
        p.cyl(s, 0., 0.172, 0., 0.115, 0.019, RIM, 3., 10, 0.115, 1.);
    }
    let jig = run(f, -0.415, 0.862, 0.134, 0.051);
    jig.box3(s, 0., 0., 0., 1.268, 0.037, 0.53, STEEL, 3.);
    top(s, run(jig, 0., 0.043, 0., 0.), if page == 6 { 18 } else { 7 }, 1.224, 0.491, false);
}

pub(super) fn dispatch(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 1.714, 0.902, TEAL);
    f.box3(s, 0., 0.857, -0.294, 1.69, 1.724, 0.277, STEEL, 115.);
    if s.recording() {
        return;
    }
    // Pneumatic tubes bend into a receiver behind the wall panel.
    for j in 0..3 {
        let p = run(f, -0.555 + 0.555 * j as f32, 0.86, 0., 0.);
        let c = [VERMILION, ICE, OCHRE][j];
        pipe(
            s,
            &[p.pt(0., 0.773, 0.), p.pt(0., 1.41, 0.), p.pt(0., 1.567, -0.067), p.pt(0., 1.632, -0.237)],
            0.121,
            RIM,
        );
        p.cyl(s, 0., 0.132, 0., 0.174, 0.688, INK, 3., 11, 0.168, 1.);
        p.cyl(s, 0., 0.807, 0., 0.165, 0.101, TEAL, 3., 11, 0.149, 1.);
        p.box3(s, 0., 0.181, 0.119, 0.228, 0.54, 0.102, STEEL, 3.);
        p.box3(s, 0., 0.232, 0.171, 0.158, 0.437, 0.109, INK, 0.);
        p.box3(s, 0., 0.479, 0.222, 0.123, 0.148, 0.032, c, 0.);
        p.box3(s, 0., 1.016, 0.121, 0.176, 0.161, 0.051, c, 0.);
        p.box3(s, 0., 1.029, 0.158, 0.047 * (j + 1) as f32, 0.024, 0.024, INK, 0.);
    }
    f.box3(s, 0., 0.917, 0.317, 1.67, 0.174, 0.176, RIM, 3.);
    f.box3(s, 0., 1.016, 0.408, 1.161, 0.038, 0.014, INK, 3.);
    f.box3(s, -0.461, 1.016, 0.422, 0.197, 0.041, 0.016, TUBE, 74.);
    f.box3(s, 0., 2.531, -0.087, 1.741, 0.084, 0.681, TEAL, 3.);
}

pub(super) fn gauges(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 1.722, 0.821, STEEL);
    f.box3(s, 0., 0.857, -0.239, 1.685, 1.194, 0.287, TEAL, 115.);
    if s.recording() {
        return;
    }
    for x in [-0.407, 0.407] {
        plate(s, run(f, x, 1.495, -0.042, 0.), 137, 0.719, 0.47, false);
        let p = run(f, x, 1.179, -0.052, 0.);
        disc(s, p, 0.178, 0.172, INK, 3., 13);
        disc(s, run(p, 0., 0., 0.156, 0.), 0.133, 0.027, RIM, 3., 13);
        for j in 0..3 {
            let a = j as f32 * SOUTH / 3. + x;
            bar(
                s,
                run(p, 0., 0., 0.206, 0.),
                [-a.cos() * 0.154, -a.sin() * 0.154],
                [a.cos() * 0.154, a.sin() * 0.154],
                0.043,
                0.035,
                VERMILION,
            );
        }
        for d in [-0.251, 0.264] {
            pipe(
                s,
                &[p.pt(d, -0.327, 0.204), p.pt(d, 0.041, 0.204), p.pt(d, 0.127, 0.12), p.pt(d, 0.127, -0.065)],
                0.039,
                WOOD,
            );
        }
    }
}

// The only three machines on the south wall share a power trunk, a
// lit ribbon and a row of match lights above their backglasses.
pub(super) fn score_rail(s: &mut MeshStream, f: Frame) {
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 3.531, 2.524, 0.087, INK, 131.);
    for k in [-1., 0., 1.] {
        let g = run(f, k * 1.044, 0., 0.048, 0.);
        g.box3(s, 0., 0.057, 0., 0.981, 2.195, 0.044, [0.184, 0.134, 0.271], 133.);
        g.box3(s, 0., 1.886, 0.052, 0.884, 0.189, 0.059, STEEL, 3.);
        g.box3(s, 0., 1.902, 0.083, 0.858, 0.157, 0.018, INK, 0.);
        for j in 0..7 {
            let hot = ((k + 1.) as i32 * 2 + j) % 7 < 3;
            g.box3(
                s,
                -0.353 + j as f32 * 0.117,
                1.957,
                0.097,
                0.084,
                0.049,
                0.015,
                if hot { AMBER } else { LACQUER },
                if hot { 74.125 } else { 3. },
            );
        }
    }
    f.box3(s, 0., 2.263, 0.299, 3.58, 0.241, 0.787, INK, 115.);
    f.box3(s, 0., 2.371, 0.695, 3.555, 0.041, 0.016, [0.927, 0.108, 0.321], 74.);
    for x in [-0.815, 0.815] {
        batten(s, run(f, x, 2.168, 0.557, 0.), 1.508, if x < 0. { TUBE } else { [1., 0.102, 0.447] });
    }
}

// A model of the viaduct outside, down to the skew and the piers.
// The end of the baseboard is still bare cork.
pub(super) fn railway(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 2.527, 0.996, WOOD);
    if s.recording() {
        f.box3(s, 0., 0.853, -0.055, 2.136, 0.323, 0.413, STEEL, 0.);
        return;
    }
    f.box3(s, 0., 0.868, 0., 2.438, 0.052, 0.885, WOOD, 131.);
    f.box3(s, -0.209, 0.92, 0., 1.934, 0.008, 0.866, [0.351, 0.442, 0.241], 133.);
    f.box3(s, 0., 0.927, 0., 0.301, 0.009, 0.871, STEEL, 3.);
    for i in 0..10 {
        f.box3(s, 0., 0.937, i as f32 * 0.087 - 0.389, 0.01, 0.005, 0.039, CHALK, 0.);
    }
    for (x, z, w, h) in [
        (-0.92, -0.285, 0.246, 0.326),
        (-0.673, -0.301, 0.194, 0.608),
        (-0.391, -0.254, 0.274, 0.142),
        (-0.358, 0.314, 0.232, 0.172),
        (0.53, 0.301, 0.215, 0.385),
    ] {
        f.box3(s, x, 0.928, z, w, h, 0.156, CHALK, 113.);
        f.box3(s, x, 0.93 + h, z, w + 0.011, 0.017, 0.164, RIM, 3.);
        for j in 1..((h / 0.063) as i32) {
            f.box3(s, x, 0.928 + j as f32 * 0.063, z + 0.076, w - 0.017, 0.028, 0.012, STEEL, 3.);
        }
    }
    let bridge = run(f, 0., 0.935, -0.002, 0.15f32.atan());
    for x in [-1.041, -0.61, -0.264, 0.264, 0.61, 1.041] {
        bridge.box3(s, x, 0., 0., 0.051, 0.159, 0.079, RIM, 0.);
        bridge.box3(s, x, 0.121, 0., 0.121, 0.046, 0.197, STEEL, 3.);
    }
    bridge.box3(s, 0., 0.161, 0., 2.329, 0.053, 0.189, CEMENT, 113.);
    for z in [-0.043, 0.043] {
        bridge.box3(s, 0., 0.211, z, 2.341, 0.014, 0.016, INK, 3.);
    }
    for i in 0..3 {
        let carriage = run(bridge, 0.607 - i as f32 * 0.403, 0.223, 0., 0.);
        carriage.box3(s, 0., 0., 0., 0.374, 0.113, 0.122, PEARL, 3.);
        for side in [-1., 1.] {
            carriage.box3(s, 0., 0.018, side * 0.062, 0.367, 0.022, 0.007, VERMILION, 0.);
            carriage.box3(s, 0., 0.049, side * 0.062, 0.351, 0.043, 0.009, INK, 0.);
            for door in [-0.104, 0.104] {
                carriage.box3(s, door, 0., side * 0.065, 0.034, 0.098, 0.012, STEEL, 3.);
            }
        }
    }
    top(s, run(f, 0.926, 0.93, 0.252, -0.117), 140, 0.422, 0.313, false);
    let light = run(f, -1.166, 0.931, 0.288, 0.195);
    bar(s, light, [0., 0.], [0.028, 0.872], 0.033, 0.041, STEEL);
    bar(s, light, [0.028, 0.846], [0.727, 0.974], 0.06, 0.046, STEEL);
    batten(s, run(light, 0.748, 0.893, -0.06, 0.), 0.71, AMBER);
}

// Below-knee socket shells, opposed hinge pins and a rubber foot. The
// second alignment jig is still open for measuring the replacement shaft.
pub(super) fn brace(s: &mut MeshStream, f: Frame) {
    dresser(s, f, 1.976, 0.853, STEEL);
    f.box3(s, 0., 0.849, -0.327, 1.875, 1.361, 0.146, TEAL, 115.);
    if s.recording() {
        return;
    }
    for i in [-1., 1.] {
        let p = run(f, i * 0.461, 0.858, 0.092, -i * 0.229);
        p.box3(s, 0., 0., 0., 0.673, 0.072, 0.449, INK, 3.);
        p.box3(s, 0., 0.068, -0.126, 0.06, 1.086, 0.063, RIM, 3.);
        for h in [0.197, 0.682, 0.961] {
            p.box3(s, 0., h, -0.138, 0.371, 0.043, 0.046, INK, 3.);
            for side in [-1., 1.] {
                p.box3(s, 0.153 * side, h, -0.017, 0.036, 0.045, 0.273, STEEL, 3.);
                disc(s, run(p, 0.153 * side, h + 0.019, 0.101, 0.), 0.031, 0.057, OCHRE, 3., 8);
            }
        }
        p.cyl(s, 0., 0.631, 0., 0.067, 0.228, CHALK, 0., 11, 0.111, 1.);
        p.cyl(s, 0., 0.842, 0., 0.116, 0.189, PEARL, 0., 11, 0.132, 1.);
        p.cyl(s, 0., 1.023, 0., 0.121, 0.016, INK, 3., 11, 0.124, 1.);
        p.cyl(s, 0., 0.571, 0., 0.063, 0.085, VERMILION, 3., 10, 0.071, 1.);
        if i < 0. {
            p.cyl(s, 0., 0.2, 0., 0.035, 0.389, RIM, 3., 9, 0.045, 1.);
            p.box3(s, 0., 0.144, 0., 0.108, 0.103, 0.151, STEEL, 3.);
            p.box3(s, 0., 0.076, 0.068, 0.143, 0.09, 0.289, INK, 0.);
            p.box3(s, 0., 0.086, 0.198, 0.137, 0.073, 0.085, STEEL, 0.);
        }
    }
    f.box3(s, 0., 2.18, -0.189, 1.947, 0.089, 0.459, INK, 3.);
    batten(s, run(f, 0., 2.105, -0.086, 0.), 1.54, ICE);
}
