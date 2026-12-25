//! The job of the room should be legible from the door, before the
//! player can read the label of a single pickup.
use super::{instruments::*, *};
use crate::landmarks::{bar, controls::case, disc};

const WOOD: Dye = [0.57, 0.344, 0.172];
const RUBBER: Dye = [0.13, 0.128, 0.137];

fn belt(s: &mut MeshStream, f: Frame, colour: Dye, count: i32) {
    let span = count as f32 * 1.06;
    f.box3(s, 0., 0.12, 0., span, 0.773, 1.121, STEEL, 3.);
    if !s.recording() {
        f.box3(s, 0., 0.143, 0., span - 0.139, 0.619, 1.135, TEAL, 115.);
        f.box3(s, 0., 0.879, 0., span - 0.11, 0.055, 1.057, RUBBER, 0.);
        for k in 0..count {
            let x = (k as f32 - 0.5 * (count - 1) as f32) * 1.06;
            for j in 0..5 {
                // Polished ridges across the rubber, parallel to each roller.
                let u = run(f, x + j as f32 * 0.211 - 0.422, 0.918, -0.596, 0.);
                u.box3(s, 0., -0.026, 0.603, 0.125, 0.048, 1.103, STEEL, 3.);
                disc(s, run(u, 0., -0.066, 1.175, 0.), 0.045, 0.029, INK, 3., 7);
            }
            if k % 2 == 0 {
                grille(s, run(f, x, 0.352, 0.568, 0.), 0.756, 0.233, 4);
            }
        }
        for side in [-1., 1.] {
            let x = side * (span * 0.5 - 0.211);
            f.box3(s, x, 0., 0., 0.179, 0.711, 1.128, INK, 3.);
            f.box3(s, 0., 0.713, side * 0.565, span + 0.044, 0.109, 0.034, colour, 3.);
            f.box3(s, 0., 0.905, side * 0.561, span + 0.051, 0.063, 0.077, RIM, 3.);
        }
    }
    for k in 0..count - 1 {
        if k % 3 == 1 || k == 4 {
            continue;
        }
        let x = (k as f32 - 0.5 * (count - 1) as f32) * 1.04;
        let g = run(f, x, 0.934, if k == 3 { -0.14 } else { 0.11 }, if k % 2 == 0 { 0.095 } else { -0.169 });
        let h = [0.45, 0.31, 0.29, 0.492][k as usize % 4];
        let w = [0.72, 0.83, 0.56, 0.71][k as usize % 4];
        g.box3(s, 0., 0., 0., w, h, 0.529, tint(WOOD, 0.93 + k as f32 * 0.058), 0.);
        if !s.recording() {
            for side in [-1., 1.] {
                g.box3(s, side * w * 0.271, 0., 0., 0.053, h + 0.01, 0.542, CHALK, 0.);
            }
            g.box3(s, 0., 0.116, 0.272, 0.213, 0.127, 0.012, CHALK, 0.);
            g.box3(s, 0., 0.183, 0.282, 0.151, 0.019, 0.011, INK, 0.);
        }
    }
}

pub(super) fn mail(s: &mut MeshStream, f: Frame, h: f32) {
    // Two parallel sorting runs stop short of the east loading doors.
    belt(s, run(f, 25.98, 0., 5.11, EAST), OCHRE, 6);
    belt(s, run(f, 29.43, 0., 5.11, EAST), VERMILION, 6);
    belt(s, run(f, 27.19, 0., 16.67, 0.), VERMILION, 6);
    for (x, z) in [(24.61, 8.01), (30.77, 8.01), (29.66, 15.23)] {
        let g = run(f, x, 0., z, if z > 10. { SOUTH } else { 0. });
        g.box3(s, 0., 0., 0., 1.24, 0.92, 1.183, RIM, 3.);
        if s.recording() {
            continue;
        }
        g.box3(s, 0., 0.877, 0., 1.337, 0.122, 1.239, INK, 3.);
        g.box3(s, 0., 1.002, 0.1, 0.97, 0.114, 0.838, STEEL, 3.);
        g.box3(s, 0., 1.087, 0.1, 0.938, 0.044, 0.781, SHELL, 3.);
        g.box3(s, 0., 0.955, -0.51, 0.069, 0.714, 0.076, TEAL, 3.);
        case(s, run(g, 0., 1.657, -0.566, 0.), 0.571, 0.27, 0.185, RIM);
        g.box3(s, 0., 1.567, -0.379, 0.426, 0.168, 0.038, INK, 0.);
        for u in [-0.113, 0., 0.113] {
            g.box3(s, u, 1.602, -0.354, 0.075, 0.099, 0.005, AMBER, 74.125);
            g.box3(s, u, 1.622, -0.349, 0.041, 0.057, 0.006, INK, 0.);
        }
        plate(s, run(g, 0., 0.236, 0.626, 0.), 44, 0.818, 0.392, false);
    }
    if s.recording() {
        return;
    }
    for x in [25.96, 29.44] {
        let g = run(f, x, 0., 5.011, EAST);
        g.box3(s, 0., h - 0.625, 0., 7.94, 0.348, 0.618, TEAL, 115.);
        for u in [-2.99, -0.9, 1.19, 3.28] {
            batten(s, run(g, u, h - 0.772, 0., 0.), 1.83, AMBER)
        }
    }
    plate(s, run(f, 26.8, 2.285, 16.74, 0.), 13, 3.175, 0.91, false);
    for side in [-1., 1.] {
        f.box3(s, 26.8 + side * 1.226, 3.153, 16.74, 0.063, h - 3.139, 0.07, INK, 3.);
    }
}

pub(super) fn produce(s: &mut MeshStream, f: Frame, row: usize) {
    // Three slatted trays at the front with a vertical stack of empty
    // boxes against the rear rail. Keep the view across the produce.
    f.box3(s, 0., 0., 0., 3.58, 0.774, 1.427, TEAL, 115.);
    f.box3(s, 0., 0.772, -0.083, 3.52, 0.442, 1.161, WOOD, 0.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.707, 0., 3.644, 0.089, 1.501, RUBBER, 3.);
    for i in 0..3 {
        let tray = run(f, (i as f32 - 1.) * 1.157, 0.791, 0., 0.);
        tray.box3(s, 0., 0., 0., 1.118, 0.451, 1.073, INK, 0.);
        for y in [0.056, 0.199, 0.342] {
            tray.box3(s, 0., y, 0.546, 1.112, 0.095, 0.068, tint(WOOD, 0.91 + y), 0.);
        }
        for a in [-0.541, 0.541] {
            tray.box3(s, a, 0., 0., 0.07, 0.519, 1.164, WOOD, 0.)
        }
        tray.box3(s, 0., 0.214, 0.588, 0.376, 0.182, 0.013, CHALK, 0.);
        tray.box3(s, 0., 0.31, 0.604, 0.203, 0.016, 0.013, INK, 0.);
        let kind = (row + i) % 3;
        let crop = [[0.608, 0.73, 0.285], [0.872, 0.25, 0.11], [0.934, 0.62, 0.135]][kind];
        for j in 0..12 {
            if (j * 7 + row * 5 + i * 2) % 9 <= 1 {
                continue;
            }
            let x = (j % 4) as f32 * 0.236 - 0.354;
            let z = (j / 4) as f32 * 0.315 - 0.264;
            let p = run(tray, x, 0.445, z, j as f32 * 0.717);
            p.cyl(s, 0., 0., 0., 0.102, 0.141, tint(crop, 0.72 + (j % 5) as f32 * 0.084), 0., 5, 0.089, 1.);
            p.box3(s, 0., 0.123, 0., 0.072, 0.067, 0.032, TEAL, 0.);
        }
    }
}

pub(super) fn market(s: &mut MeshStream, f: Frame, h: f32) {
    for (index, (x, z, angle)) in [
        (4., 4.45, EAST),
        (4., 8.69, EAST),
        (33.44, 5.23, EAST),
        (33.44, 9.48, EAST),
        (32.08, 17.35, -EAST),
        (32.08, 21.33, -EAST),
    ]
    .into_iter()
    .enumerate()
    {
        produce(s, run(f, x, 0., z, angle), index);
    }
    for (x, z, turn) in [(35.22, 6.94, EAST), (30.56, 19.3, -EAST), (5.51, 6.6, EAST)] {
        let g = run(f, x, 0., z, turn);
        for u in [-4.19, 4.19] {
            g.box3(s, u, 0., -1., 0.17, h, 0.197, TEAL, 3.);
        }
        if s.recording() {
            continue;
        }
        g.box3(s, 0., 2.67, -1., 8.94, 0.185, 3.931, TEAL, 115.);
        for k in -8..=8 {
            g.box3(s, k as f32 * 0.521, 2.378, 0.942, 0.525, 0.447, 0.112, if k % 2 == 0 { OCHRE } else { CHALK }, 0.);
        }
        for u in [-2.1, 0., 2.1] {
            batten(s, run(g, u, 2.51, -0.31, 0.), 1.796, AMBER)
        }
        plate(s, run(g, 0., 2.257, 1.037, 0.), 7, 2.186, 0.598, false);
    }
}

// The temperature header is traceable all the way round the pipe house.
// A sight glass and pressure needle distinguish these from fuel drums.
pub(super) fn boilers(s: &mut MeshStream, f: Frame, h: f32) {
    diagram(s, run(f, 6.163, 0., 16.883, 0.), 23, h);
    for (n, (x, z)) in [(6., 24.), (12., 24.), (18., 27.), (18., 21.), (30., 6.)].into_iter().enumerate() {
        let g = run(f, x, 0., z, if z > 10. { SOUTH } else { -EAST });
        g.box3(s, 0., 0., 0., 3.542, 0.401, 3.511, STEEL, 113.);
        g.cyl(s, 0., 0.324, 0., 1.557, 2.415, TEAL, 115., 18, 1.557, 1.);
        g.cyl(s, 0., 2.713, 0., 1.559, 0.662, RIM, 3., 18, 0.752, 1.);
        if s.recording() {
            continue;
        }
        g.cyl(s, 0., 3.295, 0., 0.456, h - 3.295, STEEL, 3., 10, 0.456, 1.);
        let colour = if n == 0 || n == 3 { OCHRE } else { VERMILION };
        for y in [0.41, 0.571, 2.487, 2.659] {
            g.cyl(s, 0., y, 0., 1.59, 0.108, if y > 2.4 { colour } else { INK }, 3., 18, 1.59, 1.);
        }
        for side in [-1., 1.] {
            let p = run(g, 0.977 * side, 0.461, 1.242, 0.);
            p.cyl(s, 0., 0., 0., 0.086, 2.422, RIM, 3., 9, 0.086, 1.);
            for y in [0.047, 0.832, 1.772] {
                p.cyl(s, 0., y, 0., 0.124, 0.067, INK, 3., 9, 0.124, 1.);
            }
        }
        let gauge = run(g, 0., 1.914, 1.596, 0.);
        disc(s, gauge, 0.351, 0.119, STEEL, 3., 18);
        disc(s, run(gauge, 0., 0., 0.127, 0.), 0.295, 0.013, CHALK, 0., 18);
        for j in -5..=5 {
            let a = j as f32 * 0.39;
            bar(
                s,
                run(gauge, 0., 0., 0.147, 0.),
                [0.224 * a.sin(), 0.224 * a.cos()],
                [0.257 * a.sin(), 0.257 * a.cos()],
                0.023,
                0.012,
                INK,
            );
        }
        let a = n as f32 * 0.631 - 0.822;
        bar(s, run(gauge, 0., 0., 0.161, 0.), [0., 0.], [0.203 * a.sin(), 0.203 * a.cos()], 0.024, 0.011, VERMILION);
        disc(s, run(gauge, 0., 0., 0.18, 0.), 0.041, 0.012, INK, 0., 8);
        if n % 2 == 0 {
            plate(s, run(g, -0.13, 0.896, 1.608, 0.), 34, 0.961, 0.459, false);
        } else {
            grille(s, run(g, -0.096, 0.857, 1.597, 0.), 0.863, 0.345, 4);
        }
        let tap = run(g, 0.568, 1.249, 1.487, 0.);
        disc(s, tap, 0.086, 0.313, STEEL, 3., 10);
        for j in 0..8 {
            let ring = run(tap, 0., 0., 0.31, 0.);
            let p = |i: i32| {
                let t = i as f32 * 0.7853982;
                [t.sin() * 0.172, t.cos() * 0.172]
            };
            bar(s, ring, p(j), p(j + 1), 0.034, 0.033, VERMILION);
            if j % 2 == 0 {
                bar(s, ring, [0., 0.], p(j), 0.026, 0.033, VERMILION)
            }
        }
        batten(s, run(g, 0., 2.897, 1.81, 0.), 1.14, AMBER);
    }
    if s.recording() {
        return;
    }
    for z in [18.69, 29.103, 29.581] {
        f.box3(s, 13.81, h - 0.709, z, 22.615, 0.312, 0.304, STEEL, 115.);
        for i in 0..5 {
            let p = run(f, 3.65 + i as f32 * 5.1, h - 0.548, z, EAST);
            disc(s, p, 0.293, 0.205, STEEL, 3., 9);
            disc(s, run(p, 0., 0., 0.079, 0.), 0.305, 0.039, OCHRE, 0., 9);
            p.box3(s, 0., 0., 0.12, 0.133, 0.577, 0.139, INK, 3.);
        }
    }
}

// Microfilm readers have a translucent front projection screen, two
// metal spools and a carriage. The audience side has a low writing ledge.
fn reader(s: &mut MeshStream, f: Frame, key: usize) {
    f.box3(s, 0., 0., 0., 1.758, 0.778, 0.852, WOOD, 0.);
    f.box3(s, 0., 0.77, -0.19, 1.376, 0.996, 0.556, STEEL, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.721, 0., 1.843, 0.089, 1.061, RUBBER, 3.);
    let g = run(f, 0., 1.336, 0.036, 0.);
    case(s, g, 1.241, 0.893, 0.128, SHELL);
    case(s, run(g, -0.137, 0., 0.125, 0.), 0.856, 0.728, 0.052, INK);
    print(s, g, if key % 3 == 0 { 29 } else { 31 }, -0.128, -0.321, 0.181, 0.525, 0.622, true);
    for i in [0.183, -0.183] {
        let p = run(g, 0.422, i, 0.137, 0.);
        disc(s, p, 0.143, 0.047, INK, 0., 12);
        disc(s, run(p, 0., 0., 0.051, 0.), 0.106, 0.031, RIM, 3., 12);
        for j in 0..3 {
            let theta = j as f32 * 2.094395;
            disc(s, run(p, 0.069 * theta.sin(), 0.069 * theta.cos(), 0.082, 0.), 0.026, 0.016, INK, 0., 7);
        }
    }
    g.box3(s, 0., -0.459, 0.259, 1.316, 0.122, 0.299, SHELL, 3.);
    for i in 0..5 {
        g.box3(
            s,
            -0.461 + i as f32 * 0.12,
            -0.485,
            0.319,
            0.092,
            0.031,
            0.067,
            if i == 0 { VERMILION } else { STEEL },
            3.,
        );
    }
    g.box3(s, 0.481, -0.457, 0.394, 0.211, 0.044, 0.127, INK, 0.);
}

pub(super) fn records(s: &mut MeshStream, f: Frame, h: f32) {
    for (i, (x, z, a)) in [
        (4.14, 6.47, 0.),
        (6.08, 6.47, 0.),
        (8.02, 6.47, 0.),
        (18., 16.85, EAST),
        (18., 18.78, EAST),
        (18., 20.71, EAST),
        (22.45, 16.85, EAST),
        (22.45, 18.78, EAST),
        (22.45, 20.71, EAST),
    ]
    .into_iter()
    .enumerate()
    {
        reader(s, run(f, x, 0., z, a), i);
    }
    for (u, z) in [(5.16, 28.593), (5.16, 31.691), (10.79, 28.593), (10.79, 31.691), (26.413, 3.018)] {
        let p = run(f, u, 0., z, 0.);
        p.box3(s, 0., 0., 0., 3.612, 1.921, 0.851, tint(WOOD, 0.807), 0.);
        if s.recording() {
            continue;
        }
        for n in 0..5 {
            for m in 0..6 {
                let k = run(p, n as f32 * 0.691 - 1.382, 0.175 + m as f32 * 0.278, 0.421, 0.);
                k.box3(s, 0., 0., 0., 0.647, 0.269, 0.061, WOOD, 0.);
                k.box3(s, 0., 0.131, 0.041, 0.232, 0.089, 0.012, CHALK, 0.);
                k.box3(s, 0., 0.079, 0.053, 0.169, 0.032, 0.074, STEEL, 3.);
            }
        }
        p.box3(s, 0., 1.897, 0., 3.705, 0.124, 0.964, INK, 0.);
    }
    if s.recording() {
        return;
    }
    for u in [18., 22.45] {
        let p = run(f, u, h - 0.632, 18.781, EAST);
        p.box3(s, 0., 0.128, 0., 6.337, 0.404, 0.446, INK, 3.);
        for sign in [-1., 1.] {
            batten(s, run(p, 1.5 * sign, 0., 0., 0.), 2.929, TUBE)
        }
    }
}
