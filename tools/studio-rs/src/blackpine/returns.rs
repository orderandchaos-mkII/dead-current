//! Each return has a geographical marker behind its paired projector.
// The beacons, active side and extraction clock still belong to the raid.
use super::*;

pub(super) fn roofs() -> impl Iterator<Item = [f32; 5]> {
    let a = &plan().exits;
    [
        [a[2].0, a[2].1 + 3.11, 11.547, 9.726, 0.],
        [a[1].0, a[1].1 - 2.29, 10.88, 7.123, 0.],
    ]
    .into_iter()
}

pub(super) fn build(s: &mut MeshStream) {
    for (i, &(x, z, _)) in plan().exits.iter().enumerate() {
        let f = at(x, z, if z > 0. { SOUTH } else { 0. });
        match i {
            0 => flume(s, offset(f, -5.73, 0., 0., EAST)),
            1 => headframe(s, f),
            2 => station(s, f),
            _ => sluice(s, offset(f, 0., 0., -5.83, 0.)),
        }
    }
}

fn station(s: &mut MeshStream, f: Frame) {
    // One bay of the old coach terminus survives behind the N4 stop.
    for side in [-1., 1.] {
        let x = 4.553 * side;
        f.box3(s, x, 0., -5.84, 0.663, 5.711, 0.728, COACH, STEEL);
        f.box3(s, x, 0., -0.892, 0.417, 5.262, 0.487, COACH, STEEL);
        f.box3(s, x, 0., -5.817, 0.9, 1.274, 1.043, CEMENT, CAST);
    }
    f.box3(s, 0., 0., -6.578, 9.223, 3.58, 0.417, BLUED, FLUTE);
    f.box3(s, 0., 5.16, -3.11, 11.547, 0.431, 9.726, COACH, PANEL);
    if s.recording() {
        for side in [-1., 1.] {
            f.box3(
                s,
                side * 2.695,
                0.,
                -5.96,
                2.106,
                1.177,
                0.665,
                OXIDE,
                STEEL,
            )
        }
        return;
    }
    f.box3(s, 0., 5.442, -3.11, 11.591, 0.259, 9.774, HOT_PINK, STEEL);
    f.box3(
        s,
        0.,
        5.187,
        1.742,
        11.501,
        0.116,
        0.098,
        [0.238, 0.693, 0.674],
        LAMP,
    );
    for x in [-4.553, -1.517, 1.517, 4.553] {
        f.box3(s, x, 4.921, -3.11, 0.232, 0.39, 9.593, IRON, STEEL);
        bar(s, f, [x, 3.73, -6.321], [x, 4.98, -2.211], 0.151, IRON);
    }
    for side in [-1., 1.] {
        let x = side * 4.553;
        f.box3(s, x, 2.651, -6.251, 0.268, 2.36, 0.258, ALLOY, STEEL);
        bar(s, f, [x, 3.451, -0.884], [x, 4.993, 1.284], 0.181, COACH);
        batten(s, offset(f, x * 0.689, 4.787, -2.731, EAST), 3.112, ICE);
        f.box3(
            s,
            x * 0.592,
            0.579,
            -5.957,
            2.13,
            0.129,
            0.721,
            OXIDE,
            STEEL,
        );
        f.box3(
            s,
            x * 0.592,
            0.612,
            -6.197,
            2.14,
            0.597,
            0.219,
            OXIDE,
            STEEL,
        );
        for e in [-0.785, 0.785] {
            f.box3(s, x * 0.592 + e, 0., -5.957, 0.145, 0.612, 0.52, INK, STEEL)
        }
        plaque(
            s,
            offset(f, x * 0.586, 1.614, -6.31, 0.),
            if side > 0. { 69 } else { 65 },
            0.987,
            false,
        );
        f.box3(
            s,
            side * 1.234,
            5.613,
            -2.67,
            0.166,
            2.56,
            0.183,
            IRON,
            STEEL,
        );
    }
    plaque(s, offset(f, 0., 5.887, -2.497, 0.), 86, 4.462, false);
    for side in [-1., 1.] {
        let x = side * 5.246;
        f.box3(s, x, 0.012, 2.411, 0.163, 0.019, 16.512, CHALK, TREAD);
        f.box3(s, x * 1.615, 0.012, 0., 0.121, 0.019, 11.311, HAZARD, TREAD);
    }
}

fn headframe(s: &mut MeshStream, f: Frame) {
    // Ore skip raised on the east runner, cathead and diverging cables.
    for x in [-4.55, 4.55] {
        for z in [-4.91, 0.41] {
            f.box3(s, x, 0., z, 0.791, 26.53, 0.791, OXIDE, STEEL);
            f.box3(s, x, 0., z, 1.451, 2.159, 1.451, CEMENT, CAST);
        }
    }
    f.box3(s, 0., 5.834, -2.29, 10.88, 1.19, 7.123, BLUED, PANEL);
    f.box3(s, 0., 0., -5.14, 5.491, 6.373, 0.652, COACH, SHUTTER);
    if s.recording() {
        return;
    }
    for j in 0..4 {
        let y = 6.197 + j as f32 * 5.07;
        for x in [-4.55, 4.55] {
            f.box3(s, x, y, -2.25, 0.642, 0.527, 5.993, RUST, STEEL);
            for k in [-1., 1.] {
                bar(
                    s,
                    f,
                    [x, y, -2.25 - 2.66 * k],
                    [x, y + 5.07, -2.25 + 2.66 * k],
                    0.221,
                    OXIDE,
                )
            }
        }
        for z in [-4.91, 0.41] {
            f.box3(s, 0., y, z, 9.636, 0.515, 0.649, OXIDE, STEEL);
            for k in [-1., 1.] {
                bar(
                    s,
                    f,
                    [-4.55 * k, y, z],
                    [4.55 * k, y + 5.07, z],
                    0.237,
                    OXIDE,
                )
            }
        }
    }
    for x in [-2.14, 2.14] {
        f.box3(s, x, 5.169, -2.25, 0.339, 23.749, 0.345, INK, STEEL);
        let g = offset(f, x, 29., -2.25, EAST);
        pipe(s, g, [0., 0., -0.452], [0., 0., 0.452], 2.772, OXIDE);
        for side in [-1., 1.] {
            pipe(
                s,
                g,
                [0., 0., side * 0.442],
                [0., 0., side * 0.513],
                2.377,
                BLUED,
            );
            pipe(
                s,
                g,
                [0., 0., side * 0.509],
                [0., 0., side * 0.779],
                0.693,
                HAZARD,
            );
            for k in 0..8 {
                let (sn, cs) = (EAST * 0.5 * k as f32).sin_cos();
                bar(
                    s,
                    g,
                    [0., 0., 0.538 * side],
                    [2.383 * sn, 2.383 * cs, 0.538 * side],
                    0.14,
                    OXIDE,
                );
            }
        }
        for z in [-4.887, 0.401] {
            bar(s, f, [x, 6.112, z], [x, 29., z], 0.054, INK)
        }
        batten(s, offset(f, x, 5.634, 0.788, 0.), 2.72, HOT);
    }
    f.box3(s, 0., 26.312, -2.25, 11.511, 0.652, 7.535, IRON, PANEL);
    f.box3(s, 2.141, 15.4, -2.25, 3.447, 4.349, 4.712, RUST, FLUTE);
    f.box3(s, 2.141, 19.699, -2.25, 3.665, 0.471, 4.838, BLUED, STEEL);
    stripe(s, offset(f, 0., 5.983, 1.285, 0.), 10.61, 0.751);
    for x in [-4.55, 4.55] {
        f.box3(s, x, 26.87, -2.25, 0.168, 6.191, 0.165, BLUED, STEEL);
        drum(s, f, x, 32.95, -2.25, 0.196, 0.349, SIGNAL, LAMP);
    }
}

fn sluice(s: &mut MeshStream, f: Frame) {
    // Pump-house threshold. Two inspection wheels shut the retaining wall.
    f.box3(s, 0., 0., 0., 10.54, 6.352, 1.209, CEMENT, CAST);
    for sign in [-1., 1.] {
        f.box3(s, sign * 4.918, 0., 0.39, 1.23, 9.814, 2.817, BLUED, CAST);
        f.box3(s, sign * 3.551, 0., 0.73, 1.177, 5.419, 1.124, COACH, STEEL);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 6.273, 0., 11.47, 0.95, 2.714, IRON, STEEL);
    for side in [-1., 1.] {
        let x = 1.479 * side;
        f.box3(s, x, 0., 0.588, 2.834, 5.933, 0.339, COACH, FLUTE);
        for j in 0..5 {
            f.box3(
                s,
                x,
                j as f32 * 1.311 + 0.32,
                0.801,
                2.85,
                0.221,
                0.158,
                BLUED,
                STEEL,
            )
        }
        f.box3(
            s,
            0.186 * side,
            0.,
            0.841,
            0.226,
            5.995,
            0.165,
            OXIDE,
            STEEL,
        );
        drum(s, f, x, 2.15, 0.789, 0.16, 6.438, IRON, STEEL);
        let g = offset(f, x, 3.259, 1.188, 0.);
        pipe(s, g, [0., 0., -0.421], [0., 0., 0.168], 0.258, OXIDE);
        let p = |angle: f32| [angle.sin() * 1.098, angle.cos() * 1.098, 0.119];
        for i in 0..16 {
            let a = SOUTH * i as f32 / 8.;
            rod(s, g, p(a), p(a + SOUTH / 8.), 0.083, 4, VERMILION, STEEL);
            if i % 4 == 0 {
                bar(s, g, [0., 0., 0.058], p(a), 0.065, OXIDE)
            }
        }
        f.box3(s, x, 8.18, 0., 1.84, 1.488, 1.918, COACH, PANEL);
        f.box3(s, x, 8.36, 0.958, 1.391, 0.867, 0.066, INK, SHUTTER);
        batten(s, offset(f, 4.874 * side, 5.703, 1.89, 0.), 1.31, ICE);
        drum(s, f, 4.918 * side, 9.714, 0.591, 0.28, 0.318, HOT, LAMP);
        pipe(
            s,
            f,
            [3.551 * side, 0.09, -0.125],
            [3.551 * side, 8.481, -0.125],
            0.421,
            BLUED,
        );
        pipe(
            s,
            f,
            [3.551 * side, 8.45, -0.125],
            [2.161 * side, 8.45, -0.125],
            0.424,
            BLUED,
        );
    }
}

fn flume(s: &mut MeshStream, f: Frame) {
    // The tail of the old log flume is chained shut above the lower steps.
    for sign in [-1., 1.] {
        f.box3(s, sign * 2.737, -0.64, 0., 0.927, 5.611, 2.752, RUST, PINE);
        f.box3(
            s,
            sign * 3.316,
            -0.77,
            -1.822,
            1.031,
            6.91,
            1.113,
            BLUED,
            STEEL,
        );
    }
    f.box3(s, 0., -0.183, -1.398, 6.05, 3.788, 1.871, CEMENT, CAST);
    for sign in [-1., 1.] {
        for z in [-15.96, -31.92] {
            f.box3(
                s,
                sign * 3.134,
                0.,
                z,
                0.696,
                5.38 - z * 0.183,
                0.777,
                BLUED,
                STEEL,
            );
        }
    }
    if s.recording() {
        f.box3(s, 0., 0., 0., 4.792, 0.692, 1.728, RUST, PINE);
        return;
    }
    let timber = [0.439, 0.309, 0.198];
    for i in 0..7 {
        let y = i as f32 * 0.29;
        f.box3(
            s,
            0.,
            y,
            1.32 - 0.371 * i as f32,
            4.717,
            0.295,
            0.448,
            if i % 2 == 0 { RUST } else { timber },
            PINE,
        );
    }
    f.box3(s, 0., 3.62, -0.287, 6.48, 0.619, 2.682, BLUED, STEEL);
    for i in -3..=3 {
        let x = 0.738 * i as f32;
        f.box3(
            s,
            x,
            4.117,
            0.,
            0.619,
            2.512,
            0.329,
            if i % 2 == 0 { RUST } else { timber },
            PINE,
        );
    }
    for side in [-1., 1.] {
        let x = side * 2.603;
        f.box3(s, 0., 5.296, side * 0.23, 5.73, 0.274, 0.244, BLUED, STEEL);
        bar(s, f, [-x, 1.779, 0.381], [x, 0.731, 1.435], 0.054, OXIDE);
        batten(s, offset(f, side * 2.47, 3.447, 1.239, 0.), 1.121, HOT);
        let u = side * 3.134;
        rod(
            s,
            f,
            [u, 5.203, 0.146],
            [u, 11.28, -32.87],
            0.494,
            6,
            timber,
            PINE,
        );
        rod(
            s,
            f,
            [u, 6.791, 0.146],
            [u, 12.79, -32.87],
            0.192,
            6,
            RUST,
            PINE,
        );
        for j in 0..9 {
            let g = offset(f, u, 5.27 + 0.731 * j as f32, -3.99 * j as f32, 0.);
            g.box3(s, 0., -0.239, 0., 0.278, 1.927, 0.301, BLUED, STEEL);
        }
    }
    for j in -2..=2 {
        let x = j as f32 * 1.144;
        rod(
            s,
            f,
            [x, 5.02, 0.],
            [x, 11.14, -32.87],
            0.676,
            4,
            RUST,
            PINE,
        );
    }
}
