use super::*;

/// Convex glass in a chamfered, deeply recessed bezel. The lit phosphor
/// stops before the edge, leaving a dark mask and two broken reflections.
pub(super) fn tube(s: &mut MeshStream, f: Frame, w: f32, h: f32, mode: u8) {
    let ring = |i: usize, k: f32, z: f32| {
        let (x, y) = [
            (-0.89, -1.),
            (0.89, -1.),
            (1., -0.86),
            (1., 0.86),
            (0.89, 1.),
            (-0.89, 1.),
            (-1., 0.86),
            (-1., -0.86),
        ][i % 8];
        f.pt(x * k * w * 0.5, y * k * h * 0.5, z)
    };
    let base = match mode {
        0 => [0.021, 0.085, 0.076],
        1 => [0.031, 0.065, 0.112],
        2 => [0.023, 0.105, 0.14],
        _ => [0.09, 0.041, 0.057],
    };
    let c = match mode {
        0 => MINT,
        1 => OCEAN,
        2 => CYAN,
        _ => LAMP,
    };
    for i in 0..8 {
        s.quad(
            ring(i, 1., 0.004),
            ring(i + 1, 1., 0.004),
            ring(i + 1, 0.90, 0.018),
            ring(i, 0.90, 0.018),
            if (4..7).contains(&i) {
                INK
            } else {
                tint(SLATE, 0.72)
            },
            3.,
            1.,
            None,
        );
    }
    for i in 1..7 {
        s.tri(
            ring(0, 0.9, 0.018),
            ring(i, 0.9, 0.018),
            ring(i + 1, 0.9, 0.018),
            base,
            74.,
            1.,
            None,
        );
    }
    if mode == 2 {
        let q = [
            [-0.39, 0.0],
            [-0.25, 0.03],
            [-0.218, 0.21],
            [-0.185, -0.27],
            [-0.15, 0.01],
            [0.02, 0.02],
            [0.08, 0.18],
            [0.12, -0.2],
            [0.16, 0.01],
            [0.38, 0.02],
        ];
        let at = |p: [f32; 2]| [p[0] * w, p[1] * h];
        for e in q.windows(2) {
            f.stroke(s, at(e[0]), at(e[1]), 0.022, 0.009, c, 74.);
        }
    } else if mode == 1 {
        // A held frame of a storm racing over a coastal skyline.
        f.decal(
            s,
            0.,
            -0.15 * h,
            0.021,
            w * 0.85,
            h * 0.21,
            [0.235, 0.15, 0.23],
            74.,
        );
        f.dial(
            s,
            0.19 * w,
            0.083 * h,
            0.023,
            0.18 * h,
            [0.94, 0.47, 0.32],
            10,
        );
        for (i, k) in [4, 2, 5, 8, 5, 6, 2, 2, 3, 2, 5, 4].into_iter().enumerate() {
            f.decal(
                s,
                w * (-0.385 + i as f32 * 0.07),
                -0.22 * h,
                0.026,
                0.072 * w,
                h * 0.039 * k as f32,
                [0.021, 0.031, 0.071],
                74.,
            );
        }
        f.decal(
            s,
            -0.05 * w,
            -0.30 * h,
            0.027,
            0.54 * w,
            0.018 * h,
            TEAL,
            74.,
        );
    } else {
        for (i, q) in [6, 9, 3, 5, 8, 0, 2].into_iter().enumerate() {
            if q == 0 {
                continue;
            }
            let y = (0.295 - i as f32 * 0.1) * h;
            let width = w * q as f32 * 0.043;
            f.decal(
                s,
                -0.344 * w + width * 0.5,
                y,
                0.022,
                width,
                0.035 * h,
                c,
                74.,
            );
            if i < 5 {
                f.decal(
                    s,
                    0.27 * w,
                    y,
                    0.022,
                    0.13 * w,
                    0.033 * h,
                    tint(c, 0.58),
                    74.,
                );
            }
        }
        f.decal(s, -0.19 * w, -0.31 * h, 0.022, 0.034 * w, 0.058 * h, c, 74.);
    }
    f.stroke(
        s,
        [-0.32 * w, 0.19 * h],
        [-0.18 * w, 0.34 * h],
        0.028,
        0.018 * h,
        PLASTIC,
        13.,
    );
}

fn keys(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 0.489, 0.039, 0.183, PLASTIC, 13.);
    f.mat(s, 0., 0.041, 0., 0.452, 0.156, SLATE);
    for row in 0..4 {
        let z = -0.056 + row as f32 * 0.038;
        f.mat(
            s,
            -0.044,
            0.045,
            z,
            0.337,
            0.027,
            if row == 0 { ZINC } else { PAPER },
        );
        f.mat(
            s,
            0.183,
            0.045,
            z,
            0.067,
            0.027,
            if row == 3 { OXIDE } else { CREAM },
        );
    }
    for i in 0..10 {
        let x = -0.189 + i as f32 * 0.033;
        f.mat(
            s,
            x,
            0.048,
            -0.016,
            0.004,
            if i > 1 && i < 8 { 0.093 } else { 0.126 },
            TAR,
        );
    }
}

pub(super) fn computer(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 0.528, 0.137, 0.416, PLASTIC, 13.);
    f.box3(s, 0., 0.127, 0., 0.323, 0.091, 0.247, SLATE, 3.);
    for y in [0.026, 0.078] {
        f.label(s, 0.12, y, 0.211, 0.233, 0.045, SMOKE);
        f.label(s, 0.105, y + 0.013, 0.214, 0.161, 0.012, BLACK);
        f.decal(s, 0.215, y + 0.022, 0.215, 0.016, 0.008, GOLD, 74.);
    }
    for i in 0..4 {
        f.label(
            s,
            -0.139,
            0.039 + i as f32 * 0.014,
            0.213,
            0.166,
            0.006,
            IRON,
        );
    }
    f.box3(s, 0., 0.206, -0.091, 0.372, 0.278, 0.237, PLASTIC, 13.);
    f.box3(s, 0., 0.178, 0.094, 0.478, 0.379, 0.224, PAPER, 13.);
    f.label(s, 0., 0.223, 0.209, 0.422, 0.307, TAR);
    tube(s, f.local(0., 0.375, 0.209, 0., 1.), 0.403, 0.293, 0);
    f.decal(s, -0.16, 0.195, 0.21, 0.044, 0.012, MINT, 74.);
    for x in [0.113, 0.159] {
        f.dial(s, x, 0.199, 0.21, 0.014, IRON, 6);
    }
    for i in 0..6 {
        f.mat(
            s,
            -0.112 + i as f32 * 0.045,
            0.56,
            0.043,
            0.018,
            0.094,
            IRON,
        );
    }
}

pub fn office(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.78, 0.84, PLASTIC, VINYL);
    let post = f.local(-0.443, 0.78, -0.161, 0.074, 1.);
    computer(s, post);
    keys(s, f.local(-0.428, 0.78, 0.218, 0.093, 1.));
    f.box3(s, 0.54, 0.123, 0., 0.49, 0.576, 0.61, VINYL, 3.);
    for y in [0.15, 0.33, 0.51] {
        f.label(s, 0.54, y, 0.31, 0.451, 0.164, OCEAN);
        f.label(s, 0.54, y + 0.1, 0.315, 0.129, 0.029, TAR);
    }
    f.mat(s, 0.36, 0.783, -0.278, 0.298, 0.206, PAPER);
    f.mat(s, 0.364, 0.785, -0.29, 0.24, 0.019, BRINE);
    f.box3(s, 0.743, 0.78, -0.30, 0.103, 0.166, 0.112, OXIDE, 13.);
    f.box3(s, 0.726, 0.935, -0.30, 0.012, 0.083, 0.012, OCHRE, 13.);
}

pub fn printer(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.62, 0.76, 0.78, 3, SMOKE, PLASTIC);
    let g = f.local(-0.37, 0.78, -0.02, 0.03, 1.);
    g.box3(s, 0., 0., 0., 0.672, 0.187, 0.434, PLASTIC, 13.);
    g.box3(s, 0., 0.178, -0.044, 0.59, 0.058, 0.208, TAR, 3.);
    g.label(s, 0., 0.09, 0.221, 0.515, 0.049, INK);
    g.decal(s, 0.28, 0.082, 0.221, 0.029, 0.032, TEAL, 74.);
    g.box3(s, 0., 0.199, -0.185, 0.41, 0.344, 0.031, ZINC, 3.);
    g.label(s, 0., 0.242, -0.16, 0.334, 0.324, PAPER);
    for i in 0..7 {
        let y = 0.292 + i as f32 * 0.035;
        g.label(
            s,
            -0.019,
            y,
            -0.156,
            0.184 + 0.04 * (i % 2) as f32,
            0.01,
            IRON,
        );
        for t in [-1., 1.] {
            g.label(s, t * 0.147, y, -0.156, 0.011, 0.011, SMOKE);
        }
    }
    g.box3(s, 0., 0.025, 0.215, 0.343, 0.023, 0.124, PAPER, 13.);
}

pub fn receiver(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.69, 0.75, WOOD, SLATE);
    let g = f.local(0.33, 0.78, -0.09, 0., 1.);
    g.box3(s, 0., 0., 0., 0.88, 0.51, 0.49, TAR, 3.);
    for i in 0..2 {
        let y = i as f32 * 0.25;
        g.label(s, 0., y + 0.015, 0.249, 0.852, 0.225, IRON);
        g.label(s, -0.073, y + 0.12, 0.253, 0.412, 0.092, INK);
        g.decal(
            s,
            -0.079,
            y + 0.137,
            0.258,
            0.36,
            0.057,
            if i == 0 { LAMP } else { CYAN },
            74.,
        );
        for j in -4..=4 {
            g.label(
                s,
                -0.079 + j as f32 * 0.032,
                y + 0.138,
                0.263,
                0.007,
                0.023,
                SLATE,
            );
        }
        for x in [-0.34, 0.212, 0.353] {
            g.dial(s, x, y + 0.113, 0.256, 0.056, BLACK, 10);
            g.dial(s, x, y + 0.113, 0.261, 0.043, ZINC, 8);
            g.label(s, x, y + 0.128, 0.265, 0.01, 0.022, INK);
        }
    }
    for i in [-1., 1.] {
        g.box3(
            s,
            0.329 * i,
            0.497,
            -0.176,
            0.018,
            0.415 + 0.175 * i,
            0.018,
            ZINC,
            3.,
        );
    }
    f.box3(s, -0.644, 0.78, -0.197, 0.196, 0.227, 0.246, IRON, 3.);
    for i in 0..5 {
        f.label(
            s,
            -0.644,
            0.818 + 0.031 * i as f32,
            -0.07,
            0.152,
            0.015,
            INK,
        );
    }
}

pub fn scope(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.64, 0.77, PLASTIC, BRINE);
    let g = f.local(-0.429, 0.78, -0.133, 0.116, 1.);
    g.box3(s, 0., 0., 0., 0.67, 0.41, 0.435, BRINE, 3.);
    g.label(s, 0., 0.016, 0.222, 0.64, 0.374, PLASTIC);
    g.label(s, -0.102, 0.046, 0.227, 0.397, 0.309, INK);
    tube(s, g.local(-0.102, 0.202, 0.229, 0., 1.), 0.375, 0.299, 2);
    for i in 0..3 {
        let y = 0.093 + i as f32 * 0.111;
        for x in [0.154, 0.252] {
            g.dial(s, x, y, 0.225, 0.035, INK, 7);
        }
        g.dial(
            s,
            0.154,
            y,
            0.23,
            0.022,
            if i == 1 { DINER_RED } else { ZINC },
            6,
        );
    }
    f.mat(s, 0.081, 0.784, 0.024, 0.367, 0.458, MOSS);
    for i in 0..4 {
        f.mat(
            s,
            0.066,
            0.787,
            -0.114 + 0.071 * i as f32,
            0.145,
            0.045,
            TAR,
        );
    }
    f.box3(s, 0.55, 0.78, -0.234, 0.407, 0.146, 0.212, OCHRE, 3.);
    f.dial(s, 0.583, 0.85, -0.121, 0.051, TAR, 8);
    f.decal(s, 0.402, 0.84, -0.12, 0.052, 0.029, ROSE, 74.);
}

pub fn mail(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.981, 0.797, WOOD, BRINE);
    f.box3(s, 0., 0.78, -0.21, 1.96, 0.911, 0.34, WOOD, 57.);
    for j in 0..5 {
        for i in 0..8 {
            let x = (i as f32 - 3.5) * 0.238;
            let y = 0.82 + j as f32 * 0.171;
            f.label(s, x, y, -0.036, 0.217, 0.146, TAR);
            if (j * 3 + i * 5) % 7 < 4 {
                let count = 0.023 + 0.012 * ((i + j) % 4) as f32;
                f.label(s, x + 0.008, y, -0.03, 0.168, count, PAPER);
                f.label(
                    s,
                    x - 0.01,
                    y + count,
                    -0.024,
                    0.167,
                    0.015,
                    if j % 2 == 0 { CHALK } else { OCHRE },
                );
            }
        }
    }
    f.box3(s, 0.754, 0.78, 0.184, 0.231, 0.182, 0.22, CLAY, 13.);
    f.label(s, 0.743, 0.868, 0.302, 0.14, 0.074, PAPER);
}

pub fn file(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 1.29, 1.48, 0.57, SLATE, 3.);
    for i in -1..=1 {
        let x = i as f32 * 0.423;
        for j in 0..5 {
            let y = 0.071 + 0.278 * j as f32;
            f.label(
                s,
                x,
                y,
                0.29,
                0.403,
                0.262,
                if (i + j) % 3 == 1 { OCEAN } else { ZINC },
            );
            f.label(s, x, y + 0.104, 0.295, 0.19, 0.042, TAR);
            f.label(s, x, y + 0.17, 0.295, 0.116, 0.052, PAPER);
        }
    }
}

pub fn teller(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 2.01, 0.78, 0.78, 3, VINYL, PLASTIC);
    f.box3(s, 0., 0.78, -0.327, 2., 0.348, 0.094, VINYL, 3.);
    f.box3(s, 0., 1.12, -0.278, 2.095, 0.069, 0.276, WOOD, 57.);
    let back = f.local(0., 0.924, -0.38, PI, 1.);
    for i in 0..3 {
        back.label(
            s,
            0.,
            i as f32 * 0.042,
            0.002,
            1.98,
            0.018,
            [OXIDE, OCHRE, PAPER][i],
        );
    }
    let g = f.local(-0.517, 0.78, -0.066, 0.21, 1.);
    g.box3(s, 0., 0., 0., 0.436, 0.118, 0.399, PLASTIC, 13.);
    g.box3(s, 0., 0.115, -0.06, 0.396, 0.228, 0.238, PLASTIC, 13.);
    g.decal(s, 0., 0.172, 0.065, 0.328, 0.128, GLASS, 74.);
    g.decal(s, -0.062, 0.228, 0.069, 0.146, 0.022, MINT, 74.);
    for i in 0..4 {
        g.mat(s, 0., 0.121, 0.09 + 0.028 * i as f32, 0.29, 0.018, INK);
    }
}

pub fn television(s: &mut MeshStream, f: Frame) {
    // Walnut cabinet. Black VCR sits below the deep colour tube.
    f.box3(s, 0., 0., 0., 1.025, 0.27, 0.469, WOOD, 57.);
    f.label(s, 0., 0.043, 0.239, 0.731, 0.177, INK);
    f.label(s, -0.093, 0.116, 0.244, 0.371, 0.048, ZINC);
    f.decal(s, 0.238, 0.093, 0.244, 0.112, 0.037, MINT, 74.);
    f.box3(s, 0., 0.262, 0., 1.156, 0.047, 0.54, WALNUT, 57.);
    let g = f.local(0.018, 0.309, -0.012, -0.063, 1.);
    g.box3(s, 0., 0.027, 0., 0.845, 0.622, 0.495, WOOD, 57.);
    g.box3(s, 0., 0., 0., 0.661, 0.056, 0.367, IRON, 3.);
    g.label(s, 0., 0.045, 0.252, 0.81, 0.585, TAR);
    tube(s, g.local(-0.071, 0.343, 0.253, 0., 1.), 0.633, 0.539, 1);
    for i in 0..8 {
        g.label(
            s,
            0.325,
            0.102 + 0.024 * i as f32,
            0.257,
            0.113,
            0.013,
            IRON,
        );
    }
    for y in [0.393, 0.529] {
        g.dial(s, 0.325, y, 0.259, 0.057, ZINC, 10);
        g.dial(s, 0.325, y, 0.263, 0.041, INK, 10);
    }
    g.decal(s, 0.315, 0.31, 0.258, 0.027, 0.012, ROSE, 74.);
}

pub fn hifi(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.73, 0.541, 0.43, 3, WOOD, WALNUT);
    for x in [-0.611, 0.611] {
        f.box3(s, x, 0.43, 0., 0.383, 0.707, 0.431, WOOD, 57.);
        f.label(s, x, 0.449, 0.22, 0.35, 0.668, INK);
        for (y, r) in [(0.682, 0.151), (0.978, 0.085)] {
            f.dial(s, x, y, 0.226, r, IRON, 12);
            f.dial(s, x, y, 0.23, r * 0.69, BLACK, 12);
            f.dial(s, x, y, 0.234, r * 0.33, SMOKE, 9);
        }
    }
    for j in 0..3 {
        let y = 0.43 + j as f32 * 0.146;
        f.box3(s, 0., y, 0., 0.685, 0.14, 0.39, IRON, 3.);
        f.decal(
            s,
            -0.094,
            y + 0.041,
            0.199,
            0.33,
            0.049,
            if j == 2 { GOLD } else { TEAL },
            74.,
        );
        f.dial(s, 0.214, y + 0.073, 0.2, 0.05, INK, 8);
        f.dial(s, 0.214, y + 0.073, 0.204, 0.041, CHALK, 8);
    }
    f.cyl(s, -0.058, 0.864, 0., 0.172, 0.024, INK, 13., 12, 0.172, 1.);
    f.cyl(s, -0.058, 0.888, 0., 0.047, 0.012, OXIDE, 13., 9, 0.047, 1.);
    f.box3(s, 0.196, 0.866, 0., 0.017, 0.074, 0.28, ZINC, 3.);
}
