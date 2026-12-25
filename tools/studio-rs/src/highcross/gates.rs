//! The projector and the road disc are game equipment. These buildings
//! belong to the city. Their doors are locked, so the four different
//! silhouettes also explain where the public street comes to an end.
use super::*;
use crate::landmarks::{bar, disc};

struct Boundary {
    x: f32,
    z: f32,
    yaw: f32,
    width: f32,
    depth: f32,
    height: f32,
    overhang: f32,
    wall: Dye,
    trim: Dye,
}
const SITES: [Boundary; 4] = [
    Boundary {
        x: -291.6,
        z: -207.,
        yaw: EAST,
        width: 19.6,
        depth: 6.8,
        height: 10.6,
        overhang: 2.46,
        wall: [0.303, 0.293, 0.276],
        trim: OCHRE,
    },
    Boundary {
        x: 138.,
        z: -405.,
        yaw: 0.,
        width: 17.6,
        depth: 9.6,
        height: 6.8,
        overhang: 1.93,
        wall: [0.61, 0.63, 0.556],
        trim: TEAL,
    },
    Boundary {
        x: -138.5,
        z: 405.35,
        yaw: SOUTH,
        width: 16.5,
        depth: 8.9,
        height: 5.9,
        overhang: 2.14,
        wall: [0.354, 0.375, 0.388],
        trim: VERMILION,
    },
    Boundary {
        x: 287.,
        z: 258.,
        yaw: -EAST,
        width: 20.8,
        depth: 9.6,
        height: 5.6,
        overhang: 2.69,
        wall: [0.261, 0.262, 0.228],
        trim: [0.642, 0.226, 0.092],
    },
];

impl Boundary {
    fn base(&self) -> Frame {
        Frame::new(self.x, 0., self.z, self.yaw, 1.)
    }

    fn build(&self, s: &mut MeshStream, i: usize) {
        let f = self.base();
        let (w, d, h, k) = (self.width, self.depth, self.height, self.overhang);
        f.box3(s, 0., -0.15, -d * 0.5, w, h + 0.15, d, self.wall, 113.);
        f.box3(s, 0., 3.53, k * 0.5, w + 0.1, 0.57, k + 0.044, self.wall, 113.);
        for side in [-1., 1.] {
            let x = side * (w * 0.5 - 0.431);
            f.box3(s, x, 0., k * 0.5, 0.864, 4.25, k, tint(self.wall, 0.831), 113.);
            if !s.recording() {
                f.box3(s, x, 0.488, k + 0.038, 0.787, 0.842, 0.084, self.trim, 115.);
                f.box3(s, x, 0.706, k + 0.088, 0.757, 0.117, 0.033, INK, 0.);
                batten(s, run(f, side * 3.73, 3.391, k - 0.448, 0.), 2.12, if i % 2 == 0 { AMBER } else { TUBE });
            }
        }
        if !s.recording() {
            f.box3(s, 0., h - 0.046, -d * 0.5, w + 0.142, 0.23, d + 0.127, STEEL, 115.);
            f.box3(s, 0., 3.533, k + 0.019, w + 0.16, 0.56, 0.12, self.trim, 115.);
            f.box3(s, 0., 3.524, k + 0.087, w + 0.203, 0.112, 0.067, INK, 3.);
            for j in 0..14 {
                f.box3(s, (j as f32 - 6.5) * (w - 1.29) / 14., 3.37, k * 0.5, 0.091, 0.177, k, STEEL, 3.);
            }
        }
        match i {
            0 => boiler(s, f),
            1 => infirmary(s, f),
            2 => turnstiles(s, f),
            _ => siding(s, f),
        }
    }
}

// A steel stair rises across the front of the steam return to the two
// valves. The lower flight is behind the barred grating in the plinth.
fn boiler(s: &mut MeshStream, f: Frame) {
    if s.recording() {
        f.box3(s, 0., 0., 0.37, 10.712, 3.472, 0.74, INK, 3.);
    }
    for side in [-1., 1.] {
        let x = side * 6.97;
        f.box3(s, x, 0., 0.607, 2.945, 3.538, 1.24, CEMENT, 113.);
        if !s.recording() {
            grille(s, run(f, x, 0.51, 1.261, 0.), 2.34, 2.73, 18);
            duct(s, run(f, side * 8.251, 4.103, 0.81, 0.), 10.14, 0.478, STEEL);
            duct(s, run(f, side * 6.97, 4.103, 0.84, 0.), 11.312, 0.562, tint(VERMILION, 0.717));
            f.box3(s, x, 7.672, 0.91, 2.66, 0.195, 1.573, INK, 0.);
            for n in 0..2 {
                disc(
                    s,
                    run(f, x, 6.541, 1.31 + n as f32 * 0.118, 0.),
                    if n == 0 { 0.458 } else { 0.306 },
                    0.145,
                    if n == 0 { OCHRE } else { INK },
                    3.,
                    12,
                );
            }
        }
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.05, 0.029, 10.712, 3.472, 0.127, INK, 3.);
    for j in -23..=23 {
        f.box3(s, j as f32 * 0.218, 0.16, 0.662, 0.043, 3.353, 0.061, STEEL, 3.);
    }
    for j in 0..17 {
        f.box3(s, 0., 0.256 + j as f32 * 0.19, 0.696, 10.331, 0.032, 0.046, STEEL, 3.);
    }
    for side in [-1., 1.] {
        f.box3(s, side * 2.65, 0.133, 0.29, 5.1, 1.312, 0.466, STEEL, 115.);
        plate(s, run(f, side * 1.58, 1.225, 0.751, 0.), 34, 0.964, 0.474, false);
    }
    let flight = run(f, 0., 4.25, 1.066, 0.);
    for j in 0..29 {
        let x = j as f32 * 0.332 - 4.63;
        let y = j as f32 * 0.2;
        flight.box3(s, x, y, 0., 0.357, 0.153, 1.434, RIM, 3.);
        if j % 4 == 0 {
            flight.box3(s, x, y, 0.818, 0.071, 1.143, 0.075, OCHRE, 3.);
        }
    }
    bar(s, run(f, 0., 0., 1.802, 0.), [-4.726, 4.12], [4.93, 9.94], 0.252, 0.123, STEEL);
    for offset in [0.651, 1.207] {
        bar(s, run(f, 0., 0., 1.883, 0.), [-4.714, 4.25 + offset], [4.788, 9.972 + offset], 0.076, 0.084, OCHRE);
    }
    f.box3(s, 5.608, 9.794, 0.993, 1.624, 0.215, 2.061, RIM, 3.);
    grille(s, run(f, -3.35, 7.824, 0.097, 0.), 3.21, 1.907, 12);
}

// A clean intake side and a fuel-stained vehicle side. The doors have
// gasketed vision strips and wall rub rails at stretcher height.
fn infirmary(s: &mut MeshStream, f: Frame) {
    if s.recording() {
        f.box3(s, 0., 0., 0.121, 11.482, 3.4, 0.247, INK, 3.);
    }
    for side in [-1., 1.] {
        let x = side * 6.846;
        f.box3(s, x, 0., 0.384, 1.795, 3.59, 0.806, tint(CHALK, 0.824), 113.);
        if !s.recording() {
            f.box3(s, x, 0.186, 0.898, 1.657, 2.861, 0.257, TEAL, 115.);
            f.box3(s, x, 1.631, 1.067, 1.061, 0.312, 0.115, CHALK, 3.);
            f.box3(s, x, 1.214, 1.067, 0.312, 1.128, 0.116, CHALK, 3.);
        }
    }
    if s.recording() {
        return;
    }
    for lane in [-1., 1.] {
        let x = lane * 2.876;
        f.box3(s, x, 0., 0.081, 5.728, 3.4, 0.14, INK, 3.);
        for side in [-1., 1.] {
            let u = x + side * 1.396;
            f.box3(s, u, 0.078, 0.164, 2.743, 3.24, 0.127, CHALK, 115.);
            f.box3(s, u, 1.477, 0.236, 2.21, 0.742, 0.086, INK, 0.);
            f.box3(s, u, 1.547, 0.285, 2.075, 0.611, 0.042, tint(TEAL, 0.468), 119.);
            f.box3(s, u, 2.063, 0.317, 1.94, 0.023, 0.018, RIM, 119.);
            f.box3(s, u, 0.627, 0.262, 2.718, 0.468, 0.084, TEAL, 115.);
            f.box3(s, u, 0.16, 0.237, 2.63, 0.32, 0.091, STEEL, 115.);
            for k in [0., 0.372] {
                f.box3(s, u - side * 1.143, 1.17 + k, 0.32, 0.083, 0.057, 0.14, STEEL, 3.);
            }
            f.box3(s, u - side * 1.143, 1.166, 0.403, 0.1, 0.434, 0.08, STEEL, 3.);
        }
        for j in 0..3 {
            f.box3(s, lane * (3.55 + j as f32 * 1.58), 4.674, 0.097, 1.46, 1.28, 0.235, INK, 3.);
            grille(s, run(f, lane * (3.55 + j as f32 * 1.58), 4.788, 0.244, 0.), 1.32, 1.041, 11);
        }
    }
    // Cantilevered beam, enamel cross facing along the approach.
    f.box3(s, 0., 6.84, -3.19, 2.13, 4.609, 1.951, CEMENT, 113.);
    f.box3(s, 0., 8.832, -2.015, 3.391, 0.964, 0.604, TEAL, 115.);
    f.box3(s, 0., 7.632, -2.015, 0.964, 3.391, 0.608, TEAL, 115.);
    f.box3(s, 0., 8.912, -1.697, 3.227, 0.804, 0.089, TUBE, 74.);
    f.box3(s, 0., 7.712, -1.697, 0.804, 3.227, 0.09, TUBE, 74.);
}

// Staff station closed at the end of the last late shift. The turnstile
// noses project toward the street. Stainless paddles point into the slots.
fn turnstiles(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0.35, 11.274, 1.262, 0.781, INK, 0.);
    if s.recording() {
        f.box3(s, 0., 1.262, 0.096, 10.821, 2.16, 0.202, INK, 3.);
        for j in -3..=3 {
            f.box3(s, j as f32 * 1.721, 0., 0.989, 0.493, 1.265, 1.321, STEEL, 3.);
        }
    }
    for side in [-1., 1.] {
        f.box3(s, side * 6.451, 0., 0.603, 2.173, 3.53, 1.218, tint(VERMILION, 0.598), 115.);
        if s.recording() {
            continue;
        }
        let x = side * 6.451;
        f.box3(s, x, 1.125, 1.246, 1.812, 1.714, 0.138, STEEL, 3.);
        f.box3(s, x, 1.263, 1.324, 1.591, 1.457, 0.047, INK, 119.);
        f.box3(s, x, 1.096, 1.394, 1.816, 0.147, 0.459, RIM, 3.);
        plate(s, run(f, x, 1.558, 1.384, 0.), if side > 0. { 37 } else { 33 }, 1.043, 0.51, false);
        for j in 0..6 {
            f.box3(s, side * (2.278 + j as f32 * 0.924), 4.21, 0.037, 0.854, 1.27, 0.132, STEEL, 115.);
            f.box3(s, side * (2.278 + j as f32 * 0.924), 4.304, 0.117, 0.699, 1.087, 0.069, INK, 119.);
        }
    }
    if s.recording() {
        return;
    }
    grille(s, run(f, 0., 0.076, 0.081, 0.), 10.821, 3.327, 26);
    for j in -3..=3 {
        let x = j as f32 * 1.721;
        f.box3(s, x, 0.134, 0.989, 0.471, 0.963, 1.311, RIM, 115.);
        f.box3(s, x, 1.091, 0.989, 0.493, 0.173, 1.321, INK, 0.);
        f.box3(s, x, 1.227, 1.311, 0.337, 0.093, 0.434, STEEL, 3.);
        f.box3(s, x, 1.277, 1.542, 0.27, 0.017, 0.034, INK, 0.);
        f.box3(s, x, 0.954, 1.662, 0.302, 0.044, 0.022, STOP, 74.);
        if j == 3 {
            continue;
        }
        f.box3(s, x + 0.854, 0.704, 1.105, 1.29, 0.093, 0.082, CHALK, 3.);
        for sign in [-1., 1.] {
            f.box3(s, x + 0.85 + sign * 0.25, 0.728, 1.135, 0.173, 0.081, 0.041, VERMILION, 3.);
        }
    }
    f.box3(s, -5.482, 5.971, -2.79, 4.12, 2.162, 4.391, STEEL, 115.);
    grille(s, run(f, -5.482, 6.214, -0.559, 0.), 3.61, 1.524, 12);
    // The district stopped at 02:18, the minute of the first rupture.
    let clock = run(f, 5.146, 5.647, 0.456, 0.);
    disc(s, clock, 1.326, 0.273, STEEL, 3., 20);
    disc(s, run(clock, 0., 0., 0.165, 0.), 1.177, 0.08, CHALK, 115., 20);
    for n in 0..12 {
        let t = n as f32 * SOUTH / 6.;
        bar(
            s,
            run(clock, 0., 0., 0.23, 0.),
            [t.cos() * 0.895, t.sin() * 0.895],
            [t.cos() * 1.099, t.sin() * 1.099],
            0.092,
            0.044,
            INK,
        );
    }
    bar(s, run(clock, 0., 0., 0.249, 0.), [0., 0.], [0.569, 0.218], 0.144, 0.076, INK);
    bar(s, run(clock, 0., 0., 0.292, 0.), [0., 0.], [0.882, -0.287], 0.082, 0.062, VERMILION);
}

// Paired ash separators, a shuttered charging bay, and the enclosed
// conveyor leading east across the boundary to the other half of the mill.
fn siding(s: &mut MeshStream, f: Frame) {
    if s.recording() {
        f.box3(s, 0., 0., 0.106, 9.95, 3.422, 0.213, INK, 3.);
    }
    for side in [-1., 1.] {
        let x = side * 6.42;
        f.box3(s, x, 0., 0.644, 2.21, 5.122, 1.297, tint(CEMENT, 0.678), 113.);
        if s.recording() {
            continue;
        }
        let flue = run(f, x, 0., -3.16, 0.);
        flue.cyl(s, 0., 5.516, 0., 1.041, 3.361, STEEL, 115., 14, 3.263, 1.);
        flue.cyl(s, 0., 8.82, 0., 3.26, 7.423, CEMENT, 115., 14, 3.26, 1.);
        for height in [8.93, 11.18, 13.93, 16.185] {
            flue.cyl(s, 0., height, 0., 3.39, 0.227, INK, 3., 14, 3.39, 1.);
        }
        flue.cyl(s, 0., 15.05, 0., 3.31, 0.87, if side > 0. { OCHRE } else { VERMILION }, 115., 14, 3.31, 1.);
        flue.cyl(s, 0., 16.35, 0., 3.32, 0.975, STEEL, 115., 14, 1.361, 1.);
        flue.cyl(s, 0., 17.32, 0., 1.364, 0.671, INK, 3., 14, 1.364, 1.);
        for j in [-1., 1.] {
            let u = x + j * 2.496;
            f.box3(s, u, 5.451, 0.213, 0.293, 11.272, 0.553, STEEL, 3.);
            duct(s, run(f, x + j * 0.427, 0.34, 1.485, 0.), 6.343, 0.221, if j > 0. { OCHRE } else { STEEL });
        }
        bar(s, run(f, x, 0., 0.33, 0.), [-2.486, 5.707], [2.486, 8.742], 0.25, 0.308, STEEL);
        bar(s, run(f, x, 0., 0.33, 0.), [2.486, 5.707], [-2.486, 8.742], 0.25, 0.308, STEEL);
        grille(s, run(f, x + side * 2.339, 0.3, 0.133, 0.), 1.974, 2.948, 15);
        plate(s, run(f, x, 2.286, 1.742, 0.), 41, 1.279, 0.623, false);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 16.831, -3.16, 15.482, 1.811, 1.856, CEMENT, 115.);
    f.box3(s, 0., 16.737, -5.92, 2.653, 2.727, 9.21, STEEL, 115.);
    f.box3(s, 0., 16.831, -2.081, 15.679, 0.319, 0.41, OCHRE, 3.);
    for i in -3..=3 {
        f.box3(s, i as f32 * 1.686, 17.081, -2.177, 0.161, 1.594, 0.266, INK, 3.);
    }
    grille(s, run(f, 0., 0.117, 0.1, 0.), 9.716, 3.334, 23);
    for side in [-1., 1.] {
        f.box3(s, side * 4.89, 0., 0.181, 0.468, 3.582, 0.47, OCHRE, 115.);
        f.box3(s, side * 1.717, 0.411, 0.229, 2.161, 0.457, 0.052, INK, 0.);
    }
}

pub(super) fn shelter() -> impl Iterator<Item = [f32; 5]> {
    SITES.iter().map(|b| {
        let [x, _, z] = b.base().pt(0., 0., b.overhang * 0.5);
        [x, z, b.width, b.overhang, b.yaw]
    })
}

pub(super) fn build(s: &mut MeshStream) {
    for (i, g) in SITES.iter().enumerate() {
        g.build(s, i)
    }
    if s.recording() {
        return;
    }
    // Put the turn on the street, before the gate comes into view. Each
    // mast is seated in a verge fixture. A left turn from one direction
    // becomes a right turn when travelling the opposite way.
    for (i, (x, z, yaw)) in
        [(-278.47, -198.75, 0.), (124.74, -390.51, -EAST), (-146.72, 391.41, EAST), (264.71, 265.25, SOUTH)]
            .into_iter()
            .enumerate()
    {
        let f = Frame::new(x, 0., z, yaw, 1.);
        let [lx, _, lz] = f.pt(-1., 0., 0.);
        debug_assert!((lx - x) * (SITES[i].x - x) + (lz - z) * (SITES[i].z - z) > 0.);
        f.box3(s, 0., 1., 0., 0.172, 2.356, 0.167, STEEL, 3.);
        f.box3(s, 0., 2.64, 0., 3.724, 0.961, 0.175, INK, 0.);
        for side in [-1., 1.] {
            let sign = run(f, 0., 2.668, side * 0.142, if side > 0. { 0. } else { SOUTH });
            plate(s, sign, 103 + i as u8 + if side > 0. { 0 } else { 4 }, 3.623, 0.905, false);
        }
        f.box3(s, 0., 3.619, 0., 3.876, 0.086, 0.458, STEEL, 3.);
    }
}
