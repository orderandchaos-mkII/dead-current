//! The main runs north-south. West sidings handle timber and cases,
// east sidings take scrap, coil and the army's tracked transporters.
use super::*;
use plant::*;

fn bed(s: &mut MeshStream, a: Point, b: Point) {
    let (dx, dz) = (b[0] - a[0], b[1] - a[1]);
    let len = dx.hypot(dz);
    let f = at(a[0], a[1], dx.atan2(dz));
    // Divide the long straight into short batches before drawing sleepers.
    let n = (len / 22.).ceil() as i32;
    for i in 0..n {
        let w = len / n as f32;
        let m = (i as f32 + 0.5) * w;
        f.box3(s, 0., 0.01, m, 4.771, 0.045, w, IRON, BALLAST);
        for side in [-1., 1.] {
            let x = 0.813 * side;
            f.box3(s, x, 0.122, m, 0.14, 0.074, w + 0.082, INK, STEEL);
            f.box3(s, x, 0.195, m, 0.097, 0.017, w + 0.08, ALLOY, STEEL);
        }
    }
    let count = (len / 0.864).round() as i32;
    for i in 0..count {
        let z = (i as f32 + 0.5) * len / count as f32;
        f.box3(
            s,
            0.,
            0.053,
            z,
            2.886,
            0.086,
            0.288,
            if i % 5 == 0 { RUST } else { BLUED },
            PINE,
        );
    }
}

fn line(s: &mut MeshStream) {
    for track in &plan().tracks {
        if !s.recording() {
            for w in track.windows(2) {
                bed(s, w[0], w[1])
            }
        }
    }
    // Paired portals, set back from the six road crossings and switch fans.
    let posts = [
        -432., -391., -366., -323., -278., -249., -195., -153., -117., -71., -39., -16., 11., 56.,
        93., 118., 171., 207., 246., 283., 310., 344., 372., 429.,
    ];
    for (i, &z) in posts.iter().enumerate() {
        let f = at(17., z, 0.);
        for side in [-1., 1.] {
            let x = if z == 11. && side < 0. {
                -8.78
            } else {
                7.081 * side
            };
            f.box3(s, x, 0., 0., 0.587, 8.826, 0.683, BLUED, STEEL);
            f.box3(s, x, 0., 0., 1.147, 1.53, 1.384, CEMENT, CAST);
            if s.recording() {
                continue;
            }
            f.box3(s, x, 1.54, 0., 0.717, 0.414, 0.871, HAZARD, STEEL);
            bar(
                s,
                f,
                [x, 5.337, 0.],
                [x - side * 3.86, 8.584, 0.],
                0.217,
                IRON,
            );
            for j in 0..5 {
                drum(
                    s,
                    f,
                    side * 4.,
                    7.689 + j as f32 * 0.169,
                    0.,
                    0.301,
                    0.109,
                    GREEN,
                    STEEL,
                )
            }
            // The contact line is straight. Its messenger sags separately.
            if let Some(&end) = posts.get(i + 1) {
                let w = end - z;
                let g = offset(f, 4. * side, 0., 0., 0.);
                bar(s, g, [0., 7.614, 0.], [0., 7.614, w], 0.046, INK);
                let pt = |i: f32| [0., 9.178 - 2.81 * i * (1. - i), w * i];
                for j in 0..5 {
                    let p = pt(j as f32 / 5.);
                    bar(s, g, p, pt((j + 1) as f32 / 5.), 0.055, BLUED);
                    bar(s, g, p, [0., 7.614, p[2]], 0.023, INK);
                }
            }
        }
        f.box3(s, 0., 8.57, 0., 18.225, 0.603, 0.553, IRON, STEEL);
        if !s.recording() {
            for k in -5..=5 {
                let x = k as f32 * 1.336;
                bar(
                    s,
                    f,
                    [x, 8.82, -0.342],
                    [x + 0.671, 9.911, -0.342],
                    0.082,
                    INK,
                );
                bar(
                    s,
                    f,
                    [x + 0.671, 9.911, -0.342],
                    [x + 1.336, 8.82, -0.342],
                    0.082,
                    INK,
                );
            }
            f.box3(s, 0., 9.831, 0., 15.217, 0.201, 0.883, BLUED, STEEL);
            if i % 3 != 0 {
                batten(s, offset(f, 0., 8.201, 0.191, 0.), 2.814, HOT)
            }
        }
    }
    // Standing signal heads face oncoming trains. A pair of red lenses
    // marks the fouling point on each side of a level crossing.
    for (i, &[_, z]) in plan().crossings.iter().enumerate() {
        for sign in [-1., 1.] {
            let g = at(
                17. + sign * 8.736,
                z + sign
                    * match i {
                        1 => 18.,
                        2 => 24.,
                        _ => 10.486,
                    },
                if sign > 0. { 0. } else { SOUTH },
            );
            drum(s, g, 0., 0., 0., 0.146, 5.249, IRON, STEEL);
            g.box3(s, 0., 0., 0., 0.751, 1.147, 0.751, BLUED, PANEL);
            g.box3(s, 0., 4.126, 0., 0.936, 2.016, 0.347, INK, STEEL);
            if s.recording() {
                continue;
            }
            for j in 0..3 {
                let lit = if i % 3 == 0 && sign < 0. { 1 } else { 2 };
                g.box3(
                    s,
                    0.,
                    4.297 + j as f32 * 0.607,
                    0.257,
                    0.447,
                    0.447,
                    0.291,
                    if j == lit {
                        if lit == 1 {
                            HOT
                        } else {
                            SIGNAL
                        }
                    } else {
                        IRON
                    },
                    if j == lit { LAMP } else { STEEL },
                );
                g.box3(
                    s,
                    0.,
                    4.76 + j as f32 * 0.607,
                    0.361,
                    0.717,
                    0.061,
                    0.639,
                    INK,
                    STEEL,
                );
            }
            plaque(s, offset(g, 0., 2.811, 0.184, 0.), 76, 1.4, false);
        }
    }
}

fn bogies(s: &mut MeshStream, f: Frame, engine: bool) {
    f.box3(s, 0., 0.933, 0., 3.114, 0.486, 14.573, BLUED, STEEL);
    for sign in [-1., 1.] {
        f.box3(s, 0., 0.411, sign * 4.628, 2.578, 0.582, 3.758, INK, STEEL);
        if s.recording() {
            continue;
        }
        for side in [-1., 1.] {
            f.box3(
                s,
                side * 1.39,
                0.842,
                sign * 4.628,
                0.118,
                0.329,
                4.292,
                INK,
                STEEL,
            );
            for j in -1..=1 {
                if j == 0 && !engine {
                    continue;
                }
                let z = sign * 4.628 + j as f32 * 1.36;
                pipe(
                    s,
                    f,
                    [side * 0.649, 0.69, z],
                    [side * 1.283, 0.69, z],
                    0.491,
                    INK,
                );
                pipe(
                    s,
                    f,
                    [side * 1.284, 0.69, z],
                    [side * 1.391, 0.69, z],
                    0.373,
                    IRON,
                );
                f.box3(s, side * 1.421, 0.521, z, 0.17, 0.412, 0.431, BLUED, STEEL);
            }
            let x = side * 1.088;
            pipe(
                s,
                f,
                [x, 1.112, sign * 7.221],
                [x, 1.112, sign * 7.661],
                0.121,
                IRON,
            );
            pipe(
                s,
                f,
                [x, 1.112, sign * 7.631],
                [x, 1.112, sign * 7.703],
                0.244,
                INK,
            );
            f.box3(
                s,
                side * 1.589,
                1.178,
                0.,
                0.084,
                0.112,
                14.427,
                if engine { HAZARD } else { IRON },
                STEEL,
            );
        }
    }
}
fn locomotive(s: &mut MeshStream, f: Frame, k: usize) {
    let c = if k % 3 == 0 { OXIDE } else { GREEN };
    f.box3(s, 0., 1.408, 0., 3.229, 2.012, 14.291, c, FLUTE);
    f.box3(s, 0., 3.419, 0., 3.169, 1.284, 13.974, BLUED, STEEL);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 4.667, 0., 2.912, 0.349, 13.73, IRON, STEEL);
    f.box3(s, 0., 2.323, 0., 3.331, 0.409, 14.376, CHALK, STEEL);
    f.box3(s, 0., 2.775, 0., 3.294, 0.078, 14.37, ELECTRIC, STEEL);
    for sign in [-1., 1.] {
        let g = offset(f, 0., 0., 7.131 * sign, if sign > 0. { 0. } else { SOUTH });
        g.box3(s, 0., 3.092, -0.107, 3.254, 1.531, 0.276, INK, STEEL);
        g.box3(s, 0., 0.562, 0.181, 3.313, 0.428, 0.431, INK, STEEL);
        stripe(s, offset(g, 0., 0.617, 0.406, 0.), 3.261, 0.317);
        g.box3(s, 0., 4.616, -0.082, 3.28, 0.182, 0.656, c, STEEL);
        for side in [-1., 1.] {
            g.box3(
                s,
                0.749 * side,
                3.213,
                0.044,
                1.331,
                1.122,
                0.154,
                if k % 2 == 0 { COACH } else { BLUE },
                WIRED,
            );
            bar(
                s,
                g,
                [side * 0.314, 3.21, 0.148],
                [side * 0.911, 4.057, 0.148],
                0.042,
                INK,
            );
            g.box3(
                s,
                1.112 * side,
                1.631,
                0.048,
                0.764,
                0.602,
                0.257,
                INK,
                STEEL,
            );
            let c = if sign > 0. { HOT } else { SIGNAL };
            for x in [0.96, 1.265] {
                g.box3(s, x * side, 1.803, 0.149, 0.222, 0.255, 0.174, c, LAMP)
            }
        }
        plaque(s, offset(g, 0., 1.726, 0.157, 0.), 76, 1.218, false);
        let a = offset(f, sign * 1.631, 0., 0., sign * EAST);
        for j in [-1., 1.] {
            a.box3(s, 5.363 * j, 2.921, 0., 2.968, 1.593, 0.067, INK, STEEL);
            a.box3(s, 5.563 * j, 3.137, 0.06, 1.961, 1.182, 0.053, BLUE, WIRED);
            for x in [3.022, 4.171] {
                a.box3(s, x * j, 1.531, 0.051, 0.073, 2.751, 0.107, CHALK, STEEL)
            }
            for n in 0..4 {
                a.box3(
                    s,
                    3.574 * j,
                    0.606 + 0.24 * n as f32,
                    0.141,
                    1.137,
                    0.103,
                    0.263,
                    IRON,
                    TREAD,
                )
            }
        }
        a.box3(s, 0., 3.123, 0., 5.62, 1.341, 0.126, INK, SHUTTER);
        for j in 0..4 {
            a.box3(
                s,
                -2.216 + j as f32 * 1.481,
                3.183,
                0.086,
                1.346,
                1.234,
                0.079,
                IRON,
                SHUTTER,
            )
        }
        print(s, a, 15, 0., 2.049, 0.115, 0.981, 0.981, false);
    }
    // Two sprung arms bring the collector shoe up to the contact line.
    f.box3(s, 0., 4.992, 2.611, 2.049, 0.79, 4.04, BLUED, SHUTTER);
    for side in [-1., 1.] {
        let x = 0.737 * side;
        bar(s, f, [x, 4.999, -2.611], [x, 6.477, -4.659], 0.113, OXIDE);
        bar(s, f, [x, 6.477, -4.659], [x, 7.555, -1.744], 0.088, OXIDE);
    }
    f.box3(s, 0., 7.49, -1.75, 2.493, 0.128, 0.249, INK, STEEL);
}

fn van(s: &mut MeshStream, f: Frame, colour: Colour) {
    f.box3(s, 0., 1.408, 0., 3.078, 2.117, 13.981, colour, FLUTE);
    f.box3(s, 0., 3.523, 0., 3.084, 0.867, 14.051, colour, STEEL);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 4.391, 0., 3.219, 0.228, 14.208, BLUED, STEEL);
    for side in [-1., 1.] {
        let g = offset(f, side * 1.546, 0., 0., side * EAST);
        for x in [-6.781, -4.35, -1.96, 1.96, 4.35, 6.781] {
            g.box3(s, x, 1.434, 0., 0.147, 2.933, 0.209, BLUED, STEEL);
        }
        g.box3(
            s,
            0.,
            1.437,
            0.121,
            3.956,
            2.851,
            0.193,
            tint(colour, 0.796),
            SHUTTER,
        );
        g.box3(s, 0., 1.422, 0.216, 0.133, 2.906, 0.092, INK, STEEL);
        for sign in [-1., 1.] {
            g.box3(
                s,
                0.,
                if sign > 0. { 4.091 } else { 1.404 },
                0.211,
                8.033,
                0.153,
                0.168,
                BLUED,
                STEEL,
            );
            g.box3(
                s,
                sign * 0.456,
                2.319,
                0.263,
                0.06,
                0.763,
                0.092,
                ALLOY,
                STEEL,
            );
        }
        plaque(s, offset(g, 3.164, 2.131, 0.105, 0.), 84, 1.942, false);
        print(s, g, 15, -5.531, 2.788, 0.021, 1.33, 1.33, false);
    }
}

fn tank(s: &mut MeshStream, f: Frame) {
    if s.recording() {
        f.box3(s, 0., 1.31, 0., 2.947, 3.057, 13.329, IRON, STEEL);
        return;
    }
    pipe(s, f, [0., 2.851, -6.741], [0., 2.851, 6.741], 1.526, ALLOY);
    for z in [-6.272, -3.803, -2.922, 0., 2.922, 3.803, 6.272] {
        pipe(
            s,
            f,
            [0., 2.851, z - 0.104],
            [0., 2.851, z + 0.104],
            1.57,
            if z == 0. { OXIDE } else { BLUED },
        );
    }
    f.box3(s, 0., 4.392, 0., 1.619, 0.139, 8.972, INK, TREAD);
    drum(s, f, 0., 4.457, 0., 0.514, 0.411, VERMILION, STEEL);
    for side in [-1., 1.] {
        f.box3(
            s,
            side * 1.538,
            2.628,
            0.,
            0.06,
            0.502,
            13.361,
            OXIDE,
            STEEL,
        );
        let g = offset(f, side * 1.718, 0., 0., side * EAST);
        for i in [-1., 1.] {
            g.box3(s, i * 0.427, 0.862, 0., 0.08, 4.271, 0.101, INK, STEEL)
        }
        for j in 0..10 {
            g.box3(
                s,
                0.,
                1.017 + j as f32 * 0.402,
                0.,
                0.92,
                0.076,
                0.082,
                BLUED,
                STEEL,
            )
        }
    }
}
fn flat(s: &mut MeshStream, f: Frame, kind: &str) {
    for z in [-7., 7.] {
        f.box3(s, 0., 1.417, z, 3.08, 1.013, 0.196, IRON, PANEL);
    }
    let g = offset(f, 0., 1.422, 0., 0.);
    match kind {
        "Armour" => {
            vehicles::carrier(s, g, 1);
            pallet(s, offset(g, 0., 0., 5.434, 0.), 1);
            pallet(s, offset(g, 0., 0., -5.493, 0.), 2);
        }
        "Flat" => {
            for z in [-5., -2.1, 0.79, 3.57] {
                pallet(s, offset(g, 0., 0., z, 0.), if z > 0. { 2 } else { 1 })
            }
        }
        "Log" => {
            timber::roundwood(s, offset(g, 0., 0., 0., EAST), 13., 3, 3);
            for z in [-5., -1.71, 1.71, 5.] {
                for sign in [-1., 1.] {
                    f.box3(s, sign * 1.44, 1.29, z, 0.164, 2.691, 0.23, OXIDE, STEEL);
                }
            }
        }
        "Coil" => {
            for z in [-4.69, -1.58, 1.58, 4.69] {
                coil(s, offset(g, 0., 0., z, EAST), 1.324, IRON)
            }
        }
        _ => unreachable!("Unknown flat load {kind}"),
    }
}

pub(super) fn build(s: &mut MeshStream) {
    line(s);
    for (i, (x, z, heading, load)) in plan().wagons.iter().enumerate() {
        let f = at(*x, *z, *heading as f32 * EAST);
        bogies(s, f, load == "Cab");
        match load.as_str() {
            "Cab" => locomotive(s, f, i),
            "Van" => van(s, f, if i % 3 == 2 { GREEN } else { OXIDE }),
            "Tanker" => tank(s, f),
            other => flat(s, f, other),
        }
    }
}
