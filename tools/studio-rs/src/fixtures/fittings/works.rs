use super::*;

pub fn tools(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.862, 0.827, WOOD, IRON);
    f.box3(s, 0., 0.78, -0.381, 1.828, 0.934, 0.064, VINYL, 3.);
    for j in 0..4 {
        f.label(s, 0., 0.939 + j as f32 * 0.193, -0.34, 1.82, 0.023, TAR);
    }
    for j in -4..=4 {
        let x = j as f32 * 0.181;
        let y = 1.469 - 0.029 * ((j + 4) % 3) as f32;
        f.dial(s, x, y, -0.328, 0.063, CHALK, 8);
        f.dial(s, x, y, -0.322, 0.039, VINYL, 6);
        f.label(s, x, y - 0.363, -0.331, 0.033, 0.32, ZINC);
        f.label(
            s,
            x,
            y - 0.375,
            -0.329,
            0.056,
            0.151,
            if j < 0 { OXIDE } else { OCHRE },
        );
    }
    f.box3(s, -0.614, 0.78, 0.222, 0.304, 0.103, 0.346, SLATE, 3.);
    for x in [-0.695, -0.526] {
        f.box3(s, x, 0.866, 0.244, 0.084, 0.122, 0.251, IRON, 3.);
        f.box3(s, x, 0.964, 0.244, 0.104, 0.033, 0.248, ZINC, 3.);
    }
    f.box3(s, -0.616, 0.891, 0.267, 0.518, 0.038, 0.045, ZINC, 3.);
}

pub fn motor(s: &mut MeshStream, f: Frame) {
    for x in [-0.505, 0.505] {
        f.box3(s, x, 0., 0., 0.134, 0.17, 0.917, SLATE, 3.);
        f.box3(s, x, 0.12, 0., 0.131, 0.654, 0.137, OXIDE, 3.);
    }
    f.box3(s, 0., 0.413, 0., 1.344, 0.155, 0.562, IRON, 3.);
    f.box3(s, 0., 0.528, 0., 0.902, 0.474, 0.514, SLATE, 3.);
    for i in 0..5 {
        let x = (i as f32 - 2.) * 0.164;
        f.cyl(s, x, 0.938, 0., 0.076, 0.207, ZINC, 3., 6, 0.076, 1.);
        f.box3(s, x, 0.78, 0.301, 0.096, 0.224, 0.161, ZINC, 3.);
    }
    f.box3(s, 0., 1.121, 0., 0.913, 0.114, 0.281, OXIDE, 3.);
    f.label(s, 0., 1.142, 0.144, 0.47, 0.036, PAPER);
    f.dial(s, -0.114, 0.667, 0.395, 0.199, BLACK, 12);
    f.dial(s, -0.114, 0.667, 0.40, 0.143, SMOKE, 12);
    f.dial(s, -0.114, 0.667, 0.405, 0.047, TAR, 7);
    f.box3(s, -0.254, 0.651, -0.292, 0.655, 0.126, 0.227, TAR, 3.);
}

pub fn net(s: &mut MeshStream, f: Frame) {
    for x in [-1.045, 1.045] {
        f.box3(s, x, 0., 0., 0.102, 1.967, 0.117, WOOD, 57.);
        f.box3(s, x, 0., 0., 0.161, 0.092, 0.645, IRON, 3.);
    }
    f.box3(s, 0., 1.858, 0., 2.241, 0.09, 0.096, WOOD, 57.);
    for k in 0..2 {
        let g = f.local(0., 0., 0., PI * k as f32, 1.);
        for i in 0..15 {
            let x = i as f32 * 0.128 - 0.904;
            let h = 0.35 + x * x * 0.403;
            g.stroke(
                s,
                [x - 0.089, h],
                [x + 0.098, 1.88],
                0.042,
                0.022,
                TEAL,
                13.,
            );
            g.stroke(
                s,
                [x + 0.092, h],
                [x - 0.096, 1.88],
                0.046,
                0.023,
                MOSS,
                13.,
            );
        }
        for j in 0..6 {
            let y = 0.633 + j as f32 * 0.217;
            g.stroke(s, [-1., y + 0.157], [0., y], 0.049, 0.024, BRINE, 13.);
            g.stroke(s, [0., y], [1., y + 0.157], 0.049, 0.024, VINYL, 13.);
        }
    }
    for i in -3..=3 {
        let x = i as f32 * 0.283;
        f.cyl(
            s,
            x,
            1.547 + 0.228 * x * x,
            0.,
            0.081,
            0.162,
            if i % 2 == 0 { OXIDE } else { OCHRE },
            3.,
            7,
            0.079,
            1.,
        );
    }
}

pub fn cold(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 1.973, 0.261, 0.894, IRON, 3.);
    f.box3(s, 0., 0.258, 0., 1.909, 1.531, 0.842, OCEAN, 3.);
    for x in [-0.438, 0.438] {
        for (i, (r, c)) in [(0.423, PLASTIC), (0.376, TAR), (0.342, SLATE)]
            .into_iter()
            .enumerate()
        {
            f.dial(s, x, 1.22, 0.426 + 0.004 * i as f32, r, c, 16);
        }
        for i in 0..7 {
            let a = i as f32 * TAU / 7.;
            f.stroke(
                s,
                [x, 1.22],
                [x + a.cos() * 0.311, 1.22 + a.sin() * 0.311],
                0.439,
                0.1,
                ZINC,
                13.,
            );
        }
        f.dial(s, x, 1.22, 0.444, 0.098, BLACK, 8);
        for i in 0..6 {
            f.label(s, x, 0.318 + i as f32 * 0.061, 0.428, 0.763, 0.038, TAR);
        }
    }
    f.box3(s, 0., 1.763, 0., 1.972, 0.087, 0.881, CHALK, 3.);
    f.decal(s, 0., 1.778, 0.448, 0.193, 0.037, CYAN, 74.);
}

pub fn breaker(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 1.584, 2.127, 0.655, IRON, 3.);
    for x in [-0.514, 0., 0.514] {
        f.label(s, x, 0.131, 0.332, 0.491, 1.916, VINYL);
        f.label(s, x, 1.771, 0.337, 0.306, 0.087, PAPER);
        f.label(s, x, 1.794, 0.341, 0.213, 0.041, SLATE);
        f.dial(s, x, 1.456, 0.337, 0.182, BLACK, 12);
        f.dial(s, x, 1.456, 0.342, 0.147, CREAM, 12);
        f.stroke(s, [x, 1.455], [x + 0.172 * x, 1.542], 0.348, 0.018, TAR, 3.);
        for i in 0..3 {
            let y = 0.658 + i as f32 * 0.181;
            f.label(s, x - 0.034, y, 0.341, 0.254, 0.127, INK);
            f.box3(
                s,
                x - 0.034,
                y + 0.04,
                0.386,
                0.174,
                0.043,
                0.109,
                if i == 1 { OXIDE } else { ZINC },
                3.,
            );
            f.decal(
                s,
                x + 0.159,
                y + 0.066,
                0.344,
                0.038,
                0.026,
                if x > 0. { LAMP } else { MINT },
                74.,
            );
        }
        for i in 0..4 {
            f.label(s, x, 0.21 + i as f32 * 0.078, 0.337, 0.344, 0.047, INK);
        }
    }
}

pub fn timber(s: &mut MeshStream, f: Frame) {
    for x in [-0.748, 0.748] {
        f.box3(s, x, 0., 0., 0.143, 0.119, 0.889, TAR, 3.);
        f.box3(s, x, 0.095, 0., 0.093, 0.549, 0.106, IRON, 3.);
        f.box3(s, x, 0.601, 0., 0.109, 0.077, 0.869, OCHRE, 3.);
    }
    for j in 0..3 {
        for i in -1..=1 {
            let w = 2.372 - 0.051 * ((j + i + 1) % 4) as f32;
            f.box3(
                s,
                0.046 * i as f32,
                0.678 + 0.093 * j as f32,
                0.242 * i as f32,
                w,
                0.093,
                0.232,
                if i == j { WOOD } else { [0.583, 0.373, 0.205] },
                57.,
            );
        }
    }
    for x in [-0.526, 0.592] {
        f.box3(s, x, 0.654, 0., 0.054, 0.31, 0.748, SLATE, 3.);
    }
}

pub fn bales(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 1.652, 0.108, 1.095, WOOD, 57.);
    for j in -1..=1 {
        for i in [-1., 1.] {
            let g = f.local(0.518 * j as f32, 0.106, i * 0.265, 0.044 * i, 1.);
            let h = 0.493 + 0.174 * (j + 1) as f32;
            g.box3(s, 0., 0., 0., 0.477, h, 0.492, PLASTIC, 13.);
            for q in 0..7 {
                g.label(s, 0., h * (q as f32 + 0.25) / 7., 0.25, 0.47, 0.021, SMOKE);
            }
            g.box3(s, 0., 0., 0., 0.037, h + 0.011, 0.512, IRON, 3.);
            g.mat(s, -0.121, h + 0.003, 0., 0.157, 0.381, PAPER);
            g.mat(s, -0.121, h + 0.007, -0.111, 0.122, 0.059, OXIDE);
        }
    }
}

pub fn packing(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.999, 0.853, WOOD, VINYL);
    for (x, z, y, w, c) in [
        (-0.614, 0.118, 0., 0.526, OCHRE),
        (-0.527, -0.182, 0.0, 0.651, CLAY),
        (-0.595, 0.042, 0.225, 0.39, CHALK),
    ] {
        let g = f.local(x, 0.78 + y, z, 0.057, 1.);
        g.box3(s, 0., 0., 0., w, 0.225, 0.285, c, 13.);
        g.label(s, 0., 0.042, 0.147, w * 0.485, 0.132, PAPER);
        g.label(s, 0.026, 0.117, 0.151, 0.118, 0.013, SLATE);
        g.mat(s, 0., 0.229, 0., w, 0.04, CREAM);
    }
}

pub fn cart(s: &mut MeshStream, f: Frame) {
    for x in [-0.448, 0.448] {
        for z in [-0.244, 0.244] {
            f.box3(s, x, 0., z, 0.142, 0.159, 0.079, TAR, 3.);
        }
    }
    f.box3(s, 0., 0.126, 0., 1.035, 0.604, 0.593, OXIDE, 3.);
    f.box3(s, 0., 0.712, 0., 1.102, 0.068, 0.647, ZINC, 3.);
    for i in 0..4 {
        let y = 0.163 + 0.132 * i as f32;
        f.label(s, 0., y, 0.301, 0.972, 0.117, RUST);
        f.label(s, 0., y + 0.061, 0.306, 0.768, 0.042, CHALK);
    }
}
