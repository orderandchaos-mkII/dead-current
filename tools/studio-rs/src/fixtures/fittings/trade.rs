use super::*;

pub fn till(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.716, 0.762, 0.78, 3, BRINE, PLASTIC);
    f.mat(s, 0.301, 0.784, 0., 0.934, 0.567, INK);
    for i in [-0.296, 0.296] {
        f.box3(s, 0.308, 0.78, i, 0.966, 0.039, 0.022, ZINC, 3.);
    }
    let g = f.local(-0.49, 0.78, -0.041, 0.102, 1.);
    g.box3(s, 0., 0., 0., 0.48, 0.132, 0.494, IRON, 3.);
    g.label(s, 0., 0.044, 0.249, 0.433, 0.066, ZINC);
    g.label(s, 0., 0.074, 0.254, 0.261, 0.02, TAR);
    g.box3(s, 0., 0.13, 0., 0.433, 0.053, 0.423, PLASTIC, 13.);
    g.box3(s, 0., 0.16, -0.129, 0.426, 0.157, 0.19, PLASTIC, 13.);
    g.decal(s, 0.078, 0.211, -0.03, 0.212, 0.072, GLASS, 74.);
    for i in 0..4 {
        g.mat(
            s,
            -0.032,
            0.187,
            0.005 + i as f32 * 0.054,
            0.28,
            0.04,
            if i == 0 { TEAL } else { INK },
        );
        g.decal(
            s,
            0.013 + i as f32 * 0.037,
            0.229,
            -0.026,
            0.022,
            0.032,
            MINT,
            74.,
        );
    }
    g.mat(s, 0.153, 0.187, 0.093, 0.053, 0.181, OXIDE);
    g.box3(s, -0.133, 0.298, -0.114, 0.087, 0.078, 0.012, PAPER, 13.);
    g.box3(s, 0.136, 0.288, -0.188, 0.029, 0.248, 0.03, SLATE, 3.);
    g.box3(s, 0.136, 0.487, -0.193, 0.319, 0.153, 0.067, TAR, 3.);
    let back = g.local(0.136, 0.516, -0.232, PI, 1.);
    back.decal(s, 0., 0., 0.001, 0.23, 0.089, VINYL, 74.);
    back.decal(s, 0.042, 0.034, 0.007, 0.081, 0.013, CYAN, 74.);
    let fascia = f.local(0., 0.162, -0.362, PI, 1.);
    for (y, c) in [(0.04, DINER_RED), (0.12, OCHRE), (0.20, CREAM)] {
        fascia.label(s, 0., y, 0.006, 1.677, 0.069, c);
    }
}

/// Continuous stock blocks with individual fronts and gaps for sold rows.
/// The customer can see down both sides of the island.
fn cartons(s: &mut MeshStream, f: Frame, w: f32, h: f32, y: f32, z: f32, row: usize, qty: usize) {
    let colours = [OXIDE, BRINE, OCHRE, CREAM, OCEAN, PLUM, TEAL];
    let pitch = w / qty as f32;
    for i in 0..qty {
        if (row * 2 + i * 5) % 13 == 7 {
            continue;
        }
        let x = (i as f32 - (qty as f32 - 1.) * 0.5) * pitch;
        let c = colours[(row + 3 * i) % 7];
        let height = h * (1. - 0.073 * ((i + row) % 3) as f32);
        let g = f.local(x, y, 0., 0., 1.);
        // Exposed front, sides and top. The shelf and riser close the rest.
        let d = pitch * 0.473;
        for k in [-1., 1.] {
            g.local(k * d, 0., z - 0.093, k * PI * 0.5, 1.).label(
                s,
                0.,
                0.,
                0.,
                0.186,
                height,
                tint(c, 0.71),
            );
        }
        g.mat(s, 0., height, z - 0.093, d * 2., 0.186, tint(c, 1.16));
        g.label(s, 0., 0., z, d * 2., height, c);
        g.label(
            s,
            0.,
            height * 0.51,
            z + 0.004,
            d * 1.83,
            height * 0.27,
            if c == CREAM { OXIDE } else { PAPER },
        );
        if i % 3 == 1 {
            g.label(
                s,
                -d * 0.12,
                height * 0.19,
                z + 0.006,
                d * 0.94,
                height * 0.087,
                INK,
            );
        }
    }
}

pub fn market(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0.042, 0., 1.907, 1.484, 0.06, SLATE, 3.);
    f.box3(s, 0., 0., 0., 1.979, 0.164, 0.782, VINYL, 3.);
    for i in 0..4 {
        let y = 0.161 + i as f32 * 0.34;
        f.box3(s, 0., y, 0., 2., 0.054, 0.795, PLASTIC, 13.);
        for k in 0..2 {
            let row = f.local(0., y, 0., k as f32 * PI, 1.);
            row.label(
                s,
                0.,
                0.014,
                0.401,
                1.99,
                0.029,
                if i == 2 { OXIDE } else { OCHRE },
            );
            cartons(s, row, 1.834, 0.253, 0.054, 0.332, i * 2 + k, 7);
        }
    }
}

pub fn chiller(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., -0.203, 1.481, 2.023, 0.252, SLATE, 3.);
    for t in [-1., 1.] {
        f.box3(s, t * 0.711, 0., 0., 0.081, 2.021, 0.728, IRON, 3.);
    }
    f.box3(s, 0., 0., 0., 1.44, 0.263, 0.735, PLASTIC, 13.);
    for i in 0..5 {
        f.label(s, 0., 0.044 + 0.037 * i as f32, 0.372, 1.176, 0.022, TAR);
    }
    for i in 0..4 {
        let y = 0.258 + i as f32 * 0.381;
        f.box3(s, 0., y, 0.064, 1.424, 0.055, 0.543, ZINC, 3.);
        f.decal(s, 0., y + 0.008, 0.339, 1.332, 0.022, tint(CYAN, 0.63), 74.);
        cartons(s, f, 1.306, 0.268, y + 0.055, 0.277, i + 2, 7);
    }
    f.box3(s, 0., 1.818, 0.014, 1.493, 0.219, 0.739, PLASTIC, 13.);
    f.decal(s, 0., 1.855, 0.388, 1.334, 0.139, [0.12, 0.54, 0.53], 74.);
    for j in -1..=1 {
        f.stroke(
            s,
            [j as f32 * 0.08 - 0.087, 1.857],
            [j as f32 * 0.08 + 0.036, 1.991],
            0.393,
            0.046,
            PAPER,
            74.,
        );
    }
    for x in [-0.662, 0., 0.662] {
        f.box3(s, x, 0.24, 0.329, 0.046, 1.579, 0.05, INK, 3.);
    }
    f.box3(s, -0.069, 0.812, 0.391, 0.026, 0.516, 0.034, ZINC, 3.);
}

pub fn fish(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.913, 0.848, 0.78, 3, OCEAN, ZINC);
    f.box3(s, -0.279, 0.78, 0., 1.285, 0.075, 0.731, PAPER, 13.);
    for i in 0..5 {
        let g = f.local(
            -0.772 + i as f32 * 0.227,
            0.862,
            0.,
            if i % 2 == 0 { 0.15 } else { PI + 0.09 },
            1.,
        );
        let p = |x, z| g.pt(x, 0., z);
        s.quad(
            p(0., 0.281),
            p(0.077, 0.094),
            p(0.025, -0.183),
            p(-0.047, -0.129),
            GLASS,
            3.,
            1.,
            None,
        );
        s.tri(
            p(0., 0.281),
            p(-0.028, -0.143),
            p(-0.089, 0.093),
            ZINC,
            3.,
            1.,
            None,
        );
        s.tri(
            p(0., -0.104),
            p(0.082, -0.263),
            p(-0.071, -0.276),
            SLATE,
            3.,
            1.,
            None,
        );
        g.mat(s, -0.027, 0.007, 0.166, 0.034, 0.03, BLACK);
    }
    f.box3(s, 0.691, 0.78, -0.315, 0.081, 0.54, 0.085, SLATE, 3.);
    f.box3(s, 0.691, 1.262, -0.318, 0.341, 0.201, 0.089, PLASTIC, 13.);
    f.dial(s, 0.691, 1.366, -0.268, 0.089, INK, 12);
    f.dial(s, 0.691, 1.366, -0.264, 0.074, PAPER, 10);
    f.stroke(
        s,
        [0.691, 1.366],
        [0.63, 1.406],
        -0.26,
        0.013,
        DINER_RED,
        13.,
    );
}

pub fn bar(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., -0.245, 2.31, 0.768, 0.382, VINYL, 13.);
    f.box3(s, 0., 0.729, -0.189, 2.413, 0.051, 0.581, PLASTIC, 13.);
    f.label(s, 0., 0.644, -0.05, 2.297, 0.052, OCHRE);
    f.box3(s, 0., 0.215, 0.01, 2.272, 0.037, 0.075, ZINC, 3.);
    for x in [-0.779, -0.033, 0.809] {
        f.cyl(s, x, 0., 0.432, 0.208, 0.065, INK, 3., 8, 0.163, 1.);
        f.cyl(s, x, 0.059, 0.432, 0.041, 0.391, ZINC, 3., 6, 0.041, 1.);
        f.cyl(s, x, 0.436, 0.432, 0.229, 0.042, CHALK, 3., 10, 0.23, 1.);
        f.cyl(
            s, x, 0.472, 0.432, 0.221, 0.092, DINER_RED, 13., 10, 0.203, 1.,
        );
    }
    f.box3(s, -0.911, 0.78, -0.267, 0.182, 0.189, 0.141, ZINC, 3.);
    f.label(s, -0.911, 0.871, -0.19, 0.126, 0.065, PAPER);
    flask(s, f, -0.698, 0.78, -0.246, OXIDE);
}

pub fn coffee(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.577, 0.736, 0.78, 3, DINER_RED, PLASTIC);
    f.box3(s, -0.27, 0.78, -0.054, 0.842, 0.068, 0.517, IRON, 3.);
    for x in [-0.49, -0.065] {
        f.cyl(s, x, 0.846, -0.066, 0.163, 0.444, ZINC, 3., 9, 0.16, 1.);
        f.cyl(s, x, 1.29, -0.066, 0.174, 0.062, TAR, 3., 9, 0.062, 1.);
        f.box3(s, x, 0.961, 0.128, 0.051, 0.046, 0.131, INK, 3.);
        f.label(
            s,
            x,
            1.074,
            0.097,
            0.113,
            0.092,
            if x < -0.2 { OXIDE } else { VINYL },
        );
        f.cyl(s, x, 0.848, 0.154, 0.047, 0.095, PAPER, 13., 7, 0.054, 1.);
    }
}

fn stacks(s: &mut MeshStream, f: Frame, books: bool) {
    let w = if books { 1.438 } else { 1.771 };
    f.box3(
        s,
        0.,
        0.,
        -0.167,
        w,
        1.952,
        0.092,
        if books { WOOD } else { INDIGO },
        13.,
    );
    for t in [-1., 1.] {
        f.box3(
            s,
            t * w * 0.5,
            0.,
            0.,
            0.058,
            1.982,
            0.461,
            if books { WOOD } else { SLATE },
            3.,
        );
    }
    for j in 0..5 {
        let y = 0.107 + j as f32 * 0.37;
        f.box3(
            s,
            0.,
            y,
            0.,
            w,
            0.044,
            0.467,
            if books { WOOD } else { SMOKE },
            13.,
        );
        if books {
            for i in 0..4 {
                if (j * 9 + i * 4) % 13 == 2 {
                    continue;
                }
                let x = (i as f32 - 1.5) * 0.333;
                let h = 0.194 + ((j + 2 * i) % 5) as f32 * 0.024;
                f.box3(s, x, y + 0.044, 0.012, 0.324, h, 0.251, IRON, 13.);
                for k in 0..4 {
                    let x = x + (k as f32 - 1.5) * 0.078;
                    let c = [VINYL, PAPER, CLAY, CHALK, INDIGO, OXIDE, OCHRE][(i + j + k * 3) % 7];
                    f.label(s, x, y + 0.046, 0.142, 0.071, h - 0.003, c);
                    f.label(
                        s,
                        x,
                        y + 0.039 + h * 0.73,
                        0.146,
                        0.058,
                        0.022,
                        if c == PAPER { INK } else { PAPER },
                    );
                }
            }
        } else {
            f.box3(s, 0., y + 0.044, 0.031, w - 0.094, 0.239, 0.189, INK, 3.);
            for i in 0..9 {
                let x = (i as f32 - 4.) * 0.181;
                let c = [INDIGO, OXIDE, TEAL, OCHRE, PLUM][(i * 3 + j) % 5];
                f.label(s, x, y + 0.046, 0.131, 0.162, 0.23, c);
                f.label(s, x, y + 0.211, 0.136, 0.131, 0.036, PAPER);
                if i % 3 == 1 {
                    f.dial(s, x, y + 0.15, 0.14, 0.043, BLACK, 7);
                } else {
                    f.stroke(
                        s,
                        [x - 0.067, y + 0.073],
                        [x + 0.051, y + 0.196],
                        0.14,
                        0.037,
                        if i % 2 == 1 { TAR } else { ROSE },
                        13.,
                    );
                }
            }
        }
    }
}
pub fn books(s: &mut MeshStream, f: Frame) {
    stacks(s, f, true);
}
pub fn video(s: &mut MeshStream, f: Frame) {
    stacks(s, f, false);
}

pub fn monitors(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.718, 0.629, 0.454, 3, IRON, TAR);
    for j in 0..2 {
        for i in -1..=1 {
            let m = f.local(
                i as f32 * 0.542,
                0.454 + j as f32 * 0.446,
                0.,
                0.081 * i as f32,
                1.,
            );
            m.box3(
                s,
                0.,
                0.,
                0.,
                0.513,
                0.441,
                0.478,
                if i + j == 0 { ZINC } else { SLATE },
                3.,
            );
            m.label(s, 0., 0.023, 0.243, 0.476, 0.39, BLACK);
            if i - j == 0 || i + j == 2 {
                electrical::tube(s, m.local(0., 0.222, 0.244, 0., 1.), 0.458, 0.366, 1);
            } else {
                m.label(s, 0., 0.045, 0.247, 0.431, 0.343, GLASS);
                m.stroke(
                    s,
                    [-0.189, 0.262],
                    [-0.056, 0.378],
                    0.251,
                    0.022,
                    SMOKE,
                    13.,
                );
            }
            m.decal(
                s,
                0.164,
                0.011,
                0.245,
                0.039,
                0.009,
                if i == j { MINT } else { ROSE },
                74.,
            );
        }
    }
}

pub fn pharmacy(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.864, 0.759, 0.78, 4, PLASTIC, ZINC);
    f.box3(s, 0., 0.78, -0.258, 1.832, 1.191, 0.254, BRINE, 3.);
    for j in 0..6 {
        for i in -3..=3 {
            let y = 0.814 + j as f32 * 0.191;
            let x = i as f32 * 0.249;
            f.label(
                s,
                x,
                y,
                -0.126,
                0.232,
                0.169,
                if (i + j) % 5 == 0 { CHALK } else { PAPER },
            );
            f.label(s, x, y + 0.047, -0.122, 0.093, 0.035, INK);
            f.label(
                s,
                x,
                y + 0.104,
                -0.122,
                0.131,
                0.03,
                if j == 2 { DINER_RED } else { VINYL },
            );
        }
    }
    for i in 0..3 {
        flask(
            s,
            f,
            0.431 + 0.134 * i as f32,
            0.78,
            0.088,
            if i == 0 { BRINE } else { RUST },
        );
    }
}

pub fn triage(s: &mut MeshStream, f: Frame) {
    for x in [-0.739, 0.739] {
        f.box3(s, x, 0., 0., 0.115, 0.629, 0.587, IRON, 3.);
        f.box3(s, x, 0., 0., 0.163, 0.088, 0.786, SLATE, 3.);
    }
    f.box3(s, 0., 0.602, 0., 1.956, 0.094, 0.759, ZINC, 3.);
    f.box3(s, 0.283, 0.692, 0., 1.369, 0.119, 0.724, TEAL, 13.);
    f.box3(s, -0.687, 0.689, 0., 0.571, 0.249, 0.715, VINYL, 13.);
    f.box3(s, -0.712, 0.922, 0., 0.315, 0.089, 0.551, PAPER, 13.);
    f.box3(s, -0.804, 0.661, -0.393, 0.033, 1.344, 0.035, ZINC, 3.);
    f.box3(s, -0.802, 1.983, -0.393, 0.411, 0.022, 0.044, SLATE, 3.);
    f.box3(s, -0.917, 1.713, -0.393, 0.123, 0.262, 0.081, PAPER, 13.);
    f.label(s, -0.917, 1.754, -0.348, 0.096, 0.082, OXIDE);
    f.stroke(
        s,
        [-0.917, 1.715],
        [-0.787, 0.945],
        -0.346,
        0.016,
        PLASTIC,
        13.,
    );
}

pub fn trolley(s: &mut MeshStream, f: Frame) {
    for t in [-1., 1.] {
        f.box3(s, t * 0.409, 0.045, 0., 0.044, 0.717, 0.46, ZINC, 3.);
        for j in [-0.196, 0.196] {
            f.box3(s, t * 0.409, 0., j, 0.094, 0.122, 0.076, TAR, 3.);
        }
    }
    f.box3(s, 0., 0.169, 0., 0.844, 0.393, 0.494, PAPER, 13.);
    f.box3(s, 0., 0.719, 0., 0.937, 0.061, 0.596, PLASTIC, 13.);
    f.label(s, 0., 0.194, 0.251, 0.797, 0.329, BRINE);
    f.label(s, 0., 0.226, 0.256, 0.078, 0.254, PAPER);
    f.label(s, 0., 0.315, 0.258, 0.241, 0.078, PAPER);
}

pub fn lab(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.624, 0.736, 0.78, 3, BRINE, PAPER);
    f.cyl(
        s, -0.425, 0.78, 0., 0.259, 0.26, PLASTIC, 13., 12, 0.217, 1.,
    );
    f.cyl(s, -0.425, 1.04, 0., 0.208, 0.033, SLATE, 3., 12, 0.208, 1.);
    f.cyl(s, -0.425, 1.073, 0., 0.146, 0.026, VINYL, 3., 12, 0.117, 1.);
    f.dial(s, -0.442, 0.903, 0.249, 0.062, INK, 8);
    f.box3(s, 0.056, 0.78, -0.202, 0.32, 0.082, 0.136, OCHRE, 13.);
    for i in 0..4 {
        let x = -0.047 + i as f32 * 0.071;
        f.box3(s, x, 0.856, -0.206, 0.043, 0.132, 0.049, OCEAN, 3.);
        f.box3(
            s,
            x,
            0.983,
            -0.206,
            0.051,
            0.034,
            0.054,
            if i == 2 { OXIDE } else { PAPER },
            13.,
        );
    }
}

pub fn screen(s: &mut MeshStream, f: Frame) {
    for t in [-1., 1.] {
        f.box3(s, t * 0.745, 0., 0., 0.058, 0.056, 0.483, IRON, 3.);
        f.box3(s, t * 0.745, 0., 0., 0.04, 1.939, 0.04, ZINC, 3.);
    }
    f.box3(s, 0., 1.887, 0., 1.526, 0.037, 0.037, ZINC, 3.);
    for i in 0..11 {
        let x = (i as f32 - 5.) * 0.132;
        f.box3(
            s,
            x,
            0.272,
            (i % 2) as f32 * 0.039,
            0.138,
            1.638,
            0.054,
            if i % 2 == 0 { BRINE } else { TEAL },
            13.,
        );
    }
}
