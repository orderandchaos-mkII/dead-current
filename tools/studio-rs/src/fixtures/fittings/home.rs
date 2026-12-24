use super::*;

fn sink(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 0.53, 0.021, 0.415, ZINC, 3.);
    f.mat(s, 0., 0.024, 0., 0.462, 0.356, TAR);
    f.mat(s, 0., 0.027, 0.02, 0.414, 0.287, OCEAN);
    f.mat(s, 0., 0.032, 0.05, 0.057, 0.052, INK);
    f.box3(s, 0., 0.016, -0.183, 0.03, 0.24, 0.03, IRON, 3.);
    f.box3(s, 0., 0.242, -0.111, 0.033, 0.032, 0.169, ZINC, 3.);
    f.box3(s, 0., 0.211, -0.04, 0.031, 0.045, 0.032, ZINC, 3.);
    for x in [-0.111, 0.111] {
        f.cyl(s, x, 0.02, -0.182, 0.031, 0.063, ZINC, 3., 6, 0.033, 1.);
        f.mat(
            s,
            x,
            0.086,
            -0.182,
            0.04,
            0.035,
            if x > 0. { BLUE } else { OXIDE },
        );
    }
}

fn hob(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 0.591, 0.022, 0.521, INK, 3.);
    for x in [-0.139, 0.139] {
        for z in [-0.129, 0.124] {
            let r = if x * z > 0. { 0.111 } else { 0.085 };
            f.cyl(s, x, 0.022, z, r, 0.014, ZINC, 3., 10, r, 1.);
            f.cyl(
                s,
                x,
                0.036,
                z,
                r - 0.015,
                0.012,
                BLACK,
                3.,
                9,
                r - 0.015,
                1.,
            );
        }
    }
}

pub fn range(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 2.028, 0.724, 0.866, 3, BRINE, PLASTIC);
    let a = -0.655;
    f.label(s, a, 0.116, 0.358, 0.633, 0.693, PLASTIC);
    f.label(s, a, 0.187, 0.363, 0.561, 0.424, TAR);
    f.label(s, a, 0.218, 0.368, 0.492, 0.344, GLASS);
    f.box3(s, a, 0.601, 0.388, 0.51, 0.04, 0.065, ZINC, 3.);
    for i in -2..=2 {
        f.dial(s, a + i as f32 * 0.109, 0.73, 0.366, 0.033, INK, 7);
    }
    f.decal(s, a - 0.22, 0.785, 0.366, 0.06, 0.012, LAMP, 74.);
    hob(s, f.local(a, 0.866, 0., 0., 1.));
    sink(s, f.local(0.591, 0.866, 0.031, 0., 1.));
    // The three units share a tiled splashback, an extractor with its own
    // warm work lamp, and a pair of inset enamel doors over the sink.
    f.box3(s, 0., 0.866, -0.338, 2.012, 1.369, 0.04, PLASTIC, 13.);
    for i in -4..=4 {
        f.label(
            s,
            i as f32 * 0.215,
            0.872,
            -0.314,
            0.011,
            0.78,
            tint(BRINE, 0.66),
        );
    }
    for i in 0..4 {
        f.label(
            s,
            0.,
            0.98 + i as f32 * 0.174,
            -0.31,
            1.99,
            0.012,
            tint(BRINE, 0.69),
        );
    }
    f.box3(s, 0.364, 1.515, -0.157, 1.281, 0.701, 0.387, IRON, 3.);
    for i in 0..3 {
        let x = -0.053 + i as f32 * 0.416;
        f.label(s, x, 1.531, 0.042, 0.399, 0.662, BRINE);
        f.label(s, x, 1.55, 0.048, 0.37, 0.607, tint(BRINE, 1.24));
        f.box3(s, x + 0.108, 1.61, 0.067, 0.126, 0.028, 0.046, INK, 3.);
    }
    f.box3(s, a, 1.62, -0.124, 0.671, 0.579, 0.401, SLATE, 3.);
    f.box3(s, a, 1.556, -0.046, 0.733, 0.145, 0.621, ZINC, 3.);
    for i in 0..4 {
        f.label(s, a, 1.807 + i as f32 * 0.072, 0.083, 0.518, 0.035, IRON);
    }
    f.label(s, a, 1.581, 0.269, 0.681, 0.078, INK);
    f.decal(s, a - 0.159, 1.596, 0.273, 0.254, 0.033, LAMP, 74.);
    for i in 0..2 {
        f.dial(
            s,
            a + 0.139 + i as f32 * 0.099,
            1.62,
            0.274,
            0.025,
            CHALK,
            6,
        );
    }
    f.box3(
        s,
        0.354,
        1.491,
        -0.1,
        1.08,
        0.031,
        0.089,
        [0.96, 0.87, 0.54],
        74.,
    );
    f.box3(s, 0., 2.207, -0.14, 2.037, 0.049, 0.438, WOOD, 57.);
}

pub fn galley(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.32, 0.61, 0.78, 2, PLASTIC, ZINC);
    sink(s, f.local(-0.323, 0.78, 0., 0., 1.));
    f.box3(s, 0.383, 0.78, -0.142, 0.286, 0.038, 0.259, TAR, 3.);
    f.cyl(
        s, 0.387, 0.818, -0.142, 0.097, 0.015, IRON, 3., 9, 0.097, 1.,
    );
    f.label(s, 0.397, 0.589, 0.291, 0.299, 0.099, DINER_RED);
    f.label(s, 0.397, 0.616, 0.296, 0.174, 0.036, CREAM);
}

pub fn fridge(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 0.747, 1.83, 0.617, IRON, 3.);
    f.box3(s, 0., 0.077, 0.006, 0.772, 1.128, 0.707, PLASTIC, 13.);
    f.box3(s, 0., 1.229, 0.006, 0.772, 0.594, 0.707, PAPER, 13.);
    for y in [0.862, 1.278] {
        f.box3(s, -0.305, y, 0.382, 0.04, 0.269, 0.049, ZINC, 3.);
    }
    f.label(s, 0.194, 1.652, 0.364, 0.218, 0.061, BRINE);
    f.label(s, 0.046, 0.723, 0.364, 0.191, 0.293, PAPER);
    for i in 0..4 {
        f.label(s, 0.041, 0.79 + i as f32 * 0.039, 0.369, 0.096, 0.008, IRON);
    }
    f.dial(s, 0.04, 0.989, 0.373, 0.04, OXIDE, 9);
    f.dial(s, 0.226, 1.086, 0.364, 0.029, TEAL, 8);
}

pub fn sofa(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 1.557, 0.12, 0.629, WALNUT, 57.);
    f.box3(s, 0., 0.085, 0., 1.817, 0.249, 0.768, VINYL, 13.);
    for t in [-1., 1.] {
        f.box3(s, t * 0.823, 0.217, 0., 0.209, 0.419, 0.824, VINYL, 13.);
        f.box3(s, t * 0.824, 0.61, 0., 0.212, 0.04, 0.824, BRINE, 13.);
        f.box3(s, t * 0.356, 0.316, 0.067, 0.69, 0.182, 0.729, BRINE, 13.);
        f.label(s, t * 0.356, 0.446, 0.436, 0.682, 0.014, TEAL);
        f.box3(s, t * 0.356, 0.461, -0.263, 0.699, 0.449, 0.287, VINYL, 13.);
        for i in -1..=1 {
            f.dial(
                s,
                t * 0.356 + i as f32 * 0.164,
                0.704,
                -0.116,
                0.014,
                INK,
                6,
            );
        }
    }
    let p = f.local(0.436, 0.49, 0.016, 0.37, 1.);
    p.box3(s, 0., 0., 0.022, 0.379, 0.321, 0.146, OXIDE, 13.);
    for i in -1..=1 {
        p.label(
            s,
            0.025 * i as f32,
            0.0,
            0.099,
            0.013,
            0.32,
            if i == 0 { OCHRE } else { PAPER },
        );
    }
}

pub fn magazines(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 0.903, 0.29, 0.477, WALNUT, 57.);
    f.box3(s, 0., 0.29, 0., 1.16, 0.062, 0.621, WOOD, 57.);
    for (i, k) in [CREAM, OXIDE, BRINE].into_iter().enumerate() {
        let g = f.local(
            -0.304 + i as f32 * 0.023,
            0.352 + i as f32 * 0.021,
            -0.014,
            i as f32 * 0.169 - 0.2,
            1.,
        );
        g.box3(s, 0., 0., 0., 0.207, 0.021, 0.282, k, 13.);
        if i == 2 {
            g.mat(s, 0., 0.024, -0.082, 0.177, 0.043, PAPER);
            g.mat(s, -0.023, 0.024, 0.037, 0.134, 0.104, INDIGO);
        }
    }
}

fn chair(s: &mut MeshStream, f: Frame) {
    for i in [-1., 1.] {
        for j in [-1., 1.] {
            f.box3(
                s,
                i * 0.182,
                0.,
                j * 0.178,
                0.039,
                if j < 0. { 0.901 } else { 0.44 },
                0.036,
                WOOD,
                57.,
            );
        }
    }
    f.box3(s, 0., 0.42, 0., 0.47, 0.075, 0.456, OXIDE, 13.);
    f.box3(s, 0., 0.67, -0.178, 0.462, 0.191, 0.057, WOOD, 57.);
}
pub fn breakfast(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.217, 0.769, WOOD, WALNUT);
    for t in [-1., 1.] {
        chair(s, f.local(t * 0.825, 0., 0.049, -t * PI * 0.5 + 0.13, 1.));
    }
    f.mat(s, -0.35, 0.785, 0., 0.373, 0.638, BRINE);
    f.cyl(
        s, -0.344, 0.786, 0.037, 0.144, 0.028, PAPER, 13., 11, 0.158, 1.,
    );
    f.cyl(
        s, -0.344, 0.815, 0.037, 0.112, 0.004, PLASTIC, 13., 10, 0.106, 1.,
    );
    f.cyl(
        s, -0.235, 0.786, -0.214, 0.045, 0.105, OXIDE, 13., 7, 0.049, 1.,
    );
}

fn linen(s: &mut MeshStream, f: Frame, w: f32, d: f32, tone: Colour) {
    f.box3(s, 0., 0., 0., w, 0.144, d, PAPER, 13.);
    f.box3(
        s,
        -0.346 * w,
        0.144,
        0.,
        0.391,
        0.131,
        d * 0.771,
        PAPER,
        13.,
    );
    f.box3(
        s,
        0.105 * w,
        0.094,
        0.,
        w * 0.806,
        0.12,
        d + 0.025,
        tone,
        13.,
    );
    f.box3(s, -0.27 * w, 0.171, 0., 0.153, 0.077, d + 0.048, CHALK, 13.);
    for (i, c) in [OCHRE, PAPER, OXIDE].into_iter().enumerate() {
        f.box3(
            s,
            0.602 + 0.065 * i as f32,
            0.093,
            0.,
            0.054,
            0.129,
            d + 0.038,
            c,
            13.,
        );
    }
}

fn lamp(s: &mut MeshStream, f: Frame) {
    f.cyl(s, 0., 0., 0., 0.121, 0.047, INK, 3., 8, 0.104, 1.);
    f.cyl(s, 0., 0.037, 0., 0.022, 0.313, OCHRE, 3., 6, 0.019, 1.);
    f.cyl(
        s,
        0.,
        0.315,
        0.,
        0.165,
        0.209,
        [0.76, 0.39, 0.148],
        74.,
        8,
        0.115,
        1.,
    );
    f.cyl(s, 0., 0.306, 0., 0.169, 0.018, WALNUT, 3., 8, 0.165, 1.);
}

pub fn bed(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 2., 0.31, 1.165, WOOD, 57.);
    f.box3(s, -1.045, 0., 0., 0.096, 0.841, 1.218, WALNUT, 57.);
    linen(s, f.local(0., 0.31, 0., 0., 1.), 1.959, 1.109, INDIGO);
    for i in 0..2 {
        let x = i as f32 * 0.982 - 0.491;
        f.label(s, x, 0.057, 0.587, 0.95, 0.225, WALNUT);
        f.label(s, x, 0.166, 0.592, 0.207, 0.027, OCHRE);
    }
}

pub fn bunks(s: &mut MeshStream, f: Frame) {
    for x in [-1., 1.] {
        for z in [-0.471, 0.471] {
            f.box3(s, x, 0., z, 0.071, 2.031, 0.071, SLATE, 3.);
        }
    }
    for y in [0.268, 1.432] {
        f.box3(s, 0., y, 0., 2.023, 0.081, 0.943, IRON, 3.);
        linen(
            s,
            f.local(0., y + 0.081, 0., 0., 1.),
            1.945,
            0.84,
            if y < 1. { MOSS } else { OCEAN },
        );
    }
    f.box3(s, -0.352, 1.898, 0.471, 1.302, 0.042, 0.044, ZINC, 3.);
    for x in [0.456, 0.858] {
        f.box3(s, x, 0., 0.519, 0.045, 1.932, 0.05, ZINC, 3.);
    }
    for j in 1..7 {
        f.box3(
            s,
            0.658,
            j as f32 * 0.278,
            0.521,
            0.455,
            0.037,
            0.061,
            ZINC,
            3.,
        );
    }
}

pub fn valet(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.394, 0.587, WOOD, SLATE);
    for x in [-0.625, 0.625] {
        f.box3(s, x, 0.777, -0.241, 0.043, 1.049, 0.042, SLATE, 3.);
    }
    f.box3(s, 0., 1.801, -0.241, 1.299, 0.036, 0.043, ZINC, 3.);
    f.box3(s, -0.404, 0.94, -0.216, 0.344, 0.791, 0.123, INDIGO, 13.);
    f.label(s, -0.404, 1.03, -0.15, 0.026, 0.678, TAR);
    f.label(s, -0.49, 1.33, -0.15, 0.117, 0.078, OCHRE);
    f.box3(s, -0.404, 1.716, -0.217, 0.123, 0.089, 0.061, WALNUT, 3.);
}
pub fn sideboard(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.531, 0.612, 0.78, 3, WOOD, WALNUT);
    lamp(s, f.local(-0.52, 0.78, -0.05, 0., 1.));
    for j in 0..3 {
        f.box3(
            s,
            -0.214,
            0.78 + 0.039 * j as f32,
            0.,
            0.218,
            0.039,
            0.278,
            [INDIGO, CREAM, BRINE][j],
            13.,
        );
    }
}

pub fn wash(s: &mut MeshStream, f: Frame) {
    for t in [-1., 1.] {
        let g = f.local(t * 0.393, 0., 0., 0., 1.);
        g.box3(s, 0., 0., 0., 0.776, 1.014, 0.702, PLASTIC, 13.);
        g.label(
            s,
            0.,
            0.816,
            0.356,
            0.768,
            0.17,
            if t > 0. { BRINE } else { OCEAN },
        );
        g.label(s, -0.164, 0.862, 0.361, 0.259, 0.078, INK);
        g.decal(s, -0.196, 0.884, 0.365, 0.122, 0.032, LAMP, 74.);
        for x in [0.156, 0.29] {
            g.dial(s, x, 0.896, 0.362, 0.048, PAPER, 8);
        }
        for (i, (r, c)) in [
            (0.297, IRON),
            (0.266, CHALK),
            (0.237, BLACK),
            (0.211, GLASS),
        ]
        .into_iter()
        .enumerate()
        {
            g.dial(s, 0., 0.459, 0.356 + i as f32 * 0.006, r, c, 16);
        }
        g.stroke(s, [-0.123, 0.435], [0.01, 0.583], 0.38, 0.024, ZINC, 13.);
        g.box3(s, 0.246, 0.382, 0.387, 0.048, 0.135, 0.069, INK, 3.);
        for j in 0..4 {
            g.label(
                s,
                0.249,
                0.042 + j as f32 * 0.021,
                0.355,
                0.156,
                0.009,
                SLATE,
            );
        }
    }
}

pub fn fold(s: &mut MeshStream, f: Frame) {
    table(s, f, 1.61, 0.744, PLASTIC, VINYL);
    for j in 0..4 {
        f.box3(
            s,
            -0.472,
            0.78 + 0.068 * j as f32,
            0.,
            0.505 - (j % 2) as f32 * 0.043,
            0.068,
            0.432,
            [TEAL, PAPER, DINER_RED, CREAM][j],
            13.,
        );
    }
    f.box3(s, 0.324, 0., 0.017, 0.551, 0.458, 0.561, OCHRE, 13.);
    for i in 0..6 {
        f.label(
            s,
            0.104 + i as f32 * 0.088,
            0.112,
            0.302,
            0.054,
            0.286,
            RUST,
        );
    }
    f.box3(s, 0.324, 0.451, 0.017, 0.61, 0.054, 0.603, PLASTIC, 13.);
}
// A compact microwave perched on a laminate pantry cupboard. Keeping the
// plate stack, timer and keypad on the unit leaves the next counter free.
pub fn pantry(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.246, 0.68, 0.861, 2, [0.6, 0.34, 0.22], PAPER);
    f.box3(s, -0.223, 0.861, -0.076, 0.713, 0.407, 0.461, PLASTIC, 3.);
    f.label(s, -0.223, 0.887, 0.16, 0.652, 0.358, TAR);
    f.label(s, -0.294, 0.926, 0.164, 0.437, 0.24, GLASS);
    f.label(s, -0.294, 0.936, 0.17, 0.4, 0.21, BLACK);
    for j in 0..9 {
        f.label(
            s,
            -0.294,
            0.939 + j as f32 * 0.024,
            0.174,
            0.4,
            0.009,
            SLATE,
        );
    }
    f.box3(s, -0.035, 0.919, 0.186, 0.022, 0.251, 0.063, CHALK, 3.);
    f.decal(s, 0.043, 1.161, 0.17, 0.078, 0.039, CYAN, 74.);
    for i in 0..4 {
        for j in -1..=1 {
            f.label(
                s,
                0.043 + j as f32 * 0.027,
                0.938 + i as f32 * 0.049,
                0.17,
                0.018,
                0.026,
                if i == 0 { DINER_RED } else { PAPER },
            );
        }
    }
    for i in 0..4 {
        f.cyl(
            s,
            0.372,
            0.861 + i as f32 * 0.032,
            0.042,
            0.156,
            0.031,
            if i == 2 { BRINE } else { PAPER },
            13.,
            10,
            0.184,
            1.,
        );
    }
    f.cyl(
        s, 0.362, 0.997, 0.044, 0.099, 0.091, OCHRE, 13., 9, 0.145, 1.,
    );
    f.cyl(
        s, 0.362, 1.088, 0.044, 0.132, 0.012, IRON, 13., 9, 0.132, 1.,
    );
    flask(s, f, 0.248, 0.861, -0.19, VINYL);
    flask(s, f, 0.489, 0.861, -0.219, OXIDE);
}

pub fn hutch(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.582, 0.624, 0.84, 3, WOOD, WALNUT);
    f.box3(s, 0., 0.833, -0.278, 1.507, 1.182, 0.056, WALNUT, 57.);
    for t in [-1., 1.] {
        f.box3(s, 0.724 * t, 0.833, -0.082, 0.053, 1.187, 0.427, WOOD, 57.);
    }
    f.box3(s, 0., 2., -0.088, 1.618, 0.101, 0.498, WOOD, 57.);
    for i in 0..3 {
        let y = 0.996 + i as f32 * 0.339;
        f.box3(s, 0., y - 0.045, -0.091, 1.478, 0.045, 0.371, WOOD, 57.);
        for j in 0..5 {
            let x = j as f32 * 0.249 - 0.489;
            let c = [OXIDE, CREAM, TEAL, OCHRE, PAPER][(i * 2 + j) % 5];
            if i == 1 && j > 0 && j < 4 {
                f.cyl(s, x, y, -0.025, 0.081, 0.13, c, 13., 7, 0.081, 1.);
                f.box3(s, x + 0.082, y + 0.043, -0.024, 0.064, 0.07, 0.03, c, 13.);
            } else if i != 2 || j > 1 {
                f.cyl(s, x, y, -0.1, 0.103, 0.224, c, 3., 8, 0.103, 1.);
                f.cyl(s, x, y + 0.224, -0.1, 0.09, 0.024, INK, 3., 8, 0.105, 1.);
                f.label(s, x, y + 0.056, 0.009, 0.104, 0.082, PAPER);
            }
        }
    }
}

pub fn clock(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 0.68, 0.524, 0.546, 1, WOOD, WALNUT);
    let g = f.local(-0.093, 0.546, -0.027, 0.17, 1.);
    g.box3(s, 0., 0., 0., 0.351, 0.142, 0.198, BLACK, 13.);
    g.label(s, 0., 0.021, 0.103, 0.307, 0.105, TAR);
    for (j, segments) in [6, 0x5b, 0x3f, 0x7d].into_iter().enumerate() {
        let x = -0.113 + j as f32 * 0.066 + if j >= 2 { 0.026 } else { 0. };
        for (k, (dx, dy)) in [
            (0., 0.034),
            (0.02, 0.017),
            (0.02, -0.017),
            (0., -0.034),
            (-0.02, -0.017),
            (-0.02, 0.017),
            (0., 0.),
        ]
        .into_iter()
        .enumerate()
        {
            if (segments & (1 << k)) == 0 {
                continue;
            }
            let (w, h) = if dx == 0. {
                (0.036, 0.009)
            } else {
                (0.01, 0.031)
            };
            g.decal(
                s,
                x + dx,
                0.071 + dy - h * 0.5,
                0.109,
                w,
                h,
                [1., 0.11, 0.06],
                74.,
            );
        }
    }
    for y in [0.058, 0.087] {
        g.decal(s, 0., y, 0.111, 0.009, 0.009, OXIDE, 74.);
    }
    for i in 0..4 {
        g.box3(
            s,
            i as f32 * 0.04 - 0.105,
            0.142,
            0.018,
            0.03,
            0.018,
            0.048,
            IRON,
            3.,
        );
    }
    f.cyl(
        s, 0.209, 0.546, 0.096, 0.056, 0.139, SMOKE, 3., 7, 0.061, 1.,
    );
    f.cyl(
        s, 0.209, 0.685, 0.096, 0.052, 0.004, SLATE, 3., 7, 0.052, 1.,
    );
}

pub fn wardrobe(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 1.45, 2.074, 0.627, WALNUT, 57.);
    f.box3(s, 0., 2.044, 0., 1.536, 0.092, 0.698, WOOD, 57.);
    f.box3(s, 0., 0.02, 0., 1.48, 0.083, 0.672, INK, 13.);
    for j in [-1., 1.] {
        let x = 0.351 * j;
        f.label(s, x, 0.111, 0.319, 0.689, 1.901, WOOD);
        if j > 0. {
            f.label(s, x, 0.337, 0.325, 0.506, 1.513, SLATE);
            f.label(s, x, 0.353, 0.331, 0.477, 1.477, GLASS);
            for i in 0..3 {
                let y = 1.116 + 0.095 * i as f32;
                f.stroke(
                    s,
                    [x - 0.221, y - 0.24],
                    [x + 0.221, y + 0.226],
                    0.338,
                    if i == 0 { 0.067 } else { 0.022 },
                    ZINC,
                    13.,
                );
            }
        } else {
            for i in 0..9 {
                f.label(s, x, 1.379 + i as f32 * 0.046, 0.326, 0.447, 0.024, WALNUT);
            }
        }
        f.box3(s, 0.062 * j, 0.857, 0.349, 0.045, 0.237, 0.08, OCHRE, 3.);
    }
}

pub fn vanity(s: &mut MeshStream, f: Frame) {
    cupboard(s, f, 1.274, 0.646, 0.86, 2, PLASTIC, CHALK);
    sink(s, f.local(-0.104, 0.861, 0.032, 0., 1.));
    f.box3(s, 0., 0.851, -0.304, 1.212, 1.298, 0.056, BRINE, 3.);
    f.box3(s, -0.093, 1.152, -0.241, 0.873, 0.837, 0.104, TAR, 3.);
    f.label(s, -0.093, 1.175, -0.185, 0.824, 0.79, GLASS);
    for i in 0..3 {
        let v = i as f32 * 0.084;
        f.stroke(
            s,
            [-0.479, 1.222 + v],
            [0.298 - v, 1.951],
            -0.178,
            if i == 0 { 0.059 } else { 0.019 },
            ZINC,
            13.,
        );
    }
    f.box3(s, -0.081, 2., -0.209, 0.924, 0.092, 0.171, PLASTIC, 3.);
    f.decal(
        s,
        -0.081,
        2.011,
        -0.12,
        0.853,
        0.069,
        [0.64, 0.87, 0.91],
        74.,
    );
    for y in [1.11, 1.51] {
        f.box3(s, 0.459, y, -0.154, 0.222, 0.04, 0.246, CREAM, 3.);
        flask(
            s,
            f,
            0.453,
            y + 0.04,
            -0.146,
            if y < 1.4 { TAR } else { OXIDE },
        );
    }
    f.box3(s, 0.272, 0.724, 0.348, 0.401, 0.029, 0.088, ZINC, 3.);
    f.box3(s, 0.216, 0.361, 0.399, 0.189, 0.39, 0.024, INDIGO, 13.);
    f.label(s, 0.216, 0.417, 0.414, 0.187, 0.021, CREAM);
}

pub fn chair_lounge(s: &mut MeshStream, f: Frame) {
    f.cyl(s, 0., 0., 0., 0.349, 0.059, IRON, 3., 10, 0.287, 1.);
    f.cyl(s, 0., 0.046, 0., 0.086, 0.224, ZINC, 3., 7, 0.065, 1.);
    f.box3(s, 0., 0.234, 0., 0.786, 0.203, 0.694, WALNUT, 57.);
    f.box3(s, 0., 0.437, 0.044, 0.663, 0.143, 0.654, DINER_RED, 13.);
    f.box3(s, 0., 0.441, -0.292, 0.721, 0.528, 0.226, OXIDE, 13.);
    for t in [-1., 1.] {
        f.box3(s, t * 0.396, 0.302, -0.009, 0.126, 0.318, 0.717, WOOD, 57.);
        f.box3(s, t * 0.398, 0.602, -0.013, 0.155, 0.088, 0.754, OXIDE, 13.);
    }
    for x in [-0.199, 0., 0.199] {
        f.dial(s, x, 0.731, -0.173, 0.016, WALNUT, 7);
    }
}
