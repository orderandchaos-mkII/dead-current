//! Fleet silhouettes. Local +Z is the front of a vehicle or a cab.
//! The transporter appears in three conditions along the refit line.
use super::*;

fn wedge(s: &mut MeshStream, f: Frame, p: &[Point], w: f32, col: Colour, mat: f32) {
    if s.recording() {
        return;
    }
    // Profile clockwise around the left side, starting at the rear sill.
    let at = |x: f32, i: usize| f.pt(x * w * 0.5, p[i][1], p[i][0]);
    for i in 0..p.len() {
        let j = (i + 1) % p.len();
        s.quad(
            at(-1., i),
            at(-1., j),
            at(1., j),
            at(1., i),
            col,
            mat,
            1.,
            None,
        );
    }
    for i in 1..p.len() - 1 {
        s.tri(at(1., 0), at(1., i), at(1., i + 1), col, mat, 1., None);
        s.tri(at(-1., 0), at(-1., i + 1), at(-1., i), col, mat, 1., None);
    }
}

pub(super) fn carrier(s: &mut MeshStream, f: Frame, stage: i32) {
    let hull = match stage {
        0 => [0.419, 0.379, 0.302],
        1 => [0.22, 0.266, 0.227],
        _ => OLIVE,
    };
    if s.recording() {
        f.box3(s, 0., 0., 0., 3.317, 1.718, 6.708, hull, STEEL);
        if stage > 0 {
            f.box3(s, 0., 1.71, -0.423, 2.737, 0.582, 4.312, hull, STEEL);
        }
        if stage == 2 {
            drum(s, f, 0., 2.24, -0.346, 1.023, 0.674, hull, STEEL)
        }
        return;
    }
    wedge(
        s,
        f,
        &[
            [-3.15, 0.34],
            [-3.33, 1.861],
            [1.283, 1.86],
            [3.693, 1.161],
            [2.932, 0.331],
        ],
        2.83,
        hull,
        PANEL,
    );
    // Running gear is deliberately wider than the armour at shoulder height.
    for side in [-1., 1.] {
        let g = offset(f, side * 1.392, 0., 0., side * EAST);
        g.box3(s, 0., 0., 0., 5.512, 0.165, 0.642, INK, TREAD);
        g.box3(s, 0., 0.836, 0., 6.373, 0.298, 0.691, INK, TREAD);
        for j in 0..7 {
            let x = (j - 3) as f32 * 0.947;
            let y = if j == 0 || j == 6 { 0.712 } else { 0.473 };
            pipe(s, g, [x, y, -0.297], [x, y, 0.315], 0.461, INK);
            pipe(s, g, [x, y, 0.311], [x, y, 0.343], 0.336, IRON);
            pipe(s, g, [x, y, 0.342], [x, y, 0.404], 0.177, hull);
        }
        g.box3(s, 0., 1.086, 0., 7.107, 0.191, 0.943, hull, STEEL);
        for j in 0..6 {
            let x = (j as f32 - 2.5) * 1.098;
            g.box3(
                s,
                x,
                0.855,
                0.432,
                1.027,
                0.521,
                0.122,
                if j % 3 == 1 { tint(hull, 1.37) } else { hull },
                PANEL,
            );
            g.box3(s, x, 1.372, 0., 0.93, 0.267, 0.684, BLUED, STEEL);
        }
        f.box3(
            s,
            side * 1.189,
            1.271,
            3.029,
            0.427,
            0.361,
            0.371,
            INK,
            STEEL,
        );
        f.box3(
            s,
            side * 1.189,
            1.329,
            3.231,
            0.331,
            0.215,
            0.064,
            if stage == 2 { HOT } else { ALLOY },
            if stage == 2 { LAMP } else { WIRED },
        );
        f.box3(
            s,
            side * 1.101,
            1.618,
            -3.35,
            0.291,
            0.177,
            0.129,
            if stage == 2 { SIGNAL } else { OXIDE },
            if stage == 2 { LAMP } else { STEEL },
        );
    }
    f.box3(s, 0., 0.303, -3.293, 1.836, 1.534, 0.183, BLUED, PANEL);
    f.box3(s, 0., 0.377, -3.401, 1.632, 1.324, 0.151, hull, STEEL);
    f.box3(s, 0., 1.17, -3.494, 0.372, 0.075, 0.082, ALLOY, STEEL);

    if stage > 0 {
        wedge(
            s,
            f,
            &[
                [-2.758, 1.723],
                [-2.462, 2.341],
                [1.355, 2.346],
                [2.401, 1.671],
            ],
            2.482,
            hull,
            STEEL,
        );
        f.box3(s, 0., 2.087, 1.716, 2.023, 0.214, 0.311, INK, WIRED);
        for side in [-1., 1.] {
            for j in 0..3 {
                f.box3(
                    s,
                    side * 1.273,
                    1.793,
                    -1.781 + 1.122 * j as f32,
                    0.251,
                    0.636,
                    1.026,
                    hull,
                    PANEL,
                );
            }
            f.box3(
                s,
                side * 1.421,
                2.009,
                0.477,
                0.077,
                0.141,
                0.764,
                INK,
                WIRED,
            );
            f.box3(
                s,
                side * 0.716,
                2.337,
                -1.913,
                0.903,
                0.177,
                0.849,
                INK,
                SHUTTER,
            );
        }
        drum(s, f, 0., 2.319, -0.317, 1.107, 0.15, BLUED, STEEL);
        if stage == 2 {
            let g = offset(f, 0., 2.458, -0.317, -0.367);
            g.cyl(s, 0., 0., 0., 1.117, 0.659, hull, PANEL, 8, 0.853, 1.);
            drum(s, g, 0., 0.658, 0., 0.703, 0.148, BLUED, STEEL);
            g.box3(s, 0., 0.089, 1.073, 0.66, 0.471, 0.893, BLUED, PANEL);
            pipe(s, g, [0., 0.376, 1.176], [0., 0.516, 3.93], 0.128, INK);
            pipe(s, g, [0., 0.486, 3.58], [0., 0.516, 4.176], 0.173, IRON);
            bar(
                s,
                g,
                [0.46, 0.679, -0.451],
                [0.481, 2.716, -0.778],
                0.027,
                INK,
            );
            g.box3(s, -0.514, 0.561, 0.485, 0.337, 0.292, 0.377, INK, STEEL);
            g.box3(s, -0.514, 0.618, 0.687, 0.253, 0.104, 0.057, ICE, LAMP);
        }
    } else {
        f.box3(s, 0., 1.851, -0.863, 2.138, 0.107, 3.462, INK, SHUTTER);
        for j in [-1., 1.] {
            bar(
                s,
                f,
                [j * 1.171, 1.984, -2.61],
                [j * 1.171, 1.984, 0.933],
                0.068,
                ALLOY,
            );
        }
    }
}

// Stub-nosed forestry pickup. Worn examples are shown partway through
// a service with the bonnet raised and the inner bay exposed.
pub(super) fn pickup(s: &mut MeshStream, f: Frame, c: Colour, open: bool) {
    f.box3(s, 0., 0.28, 0., 2.046, 0.624, 5.291, c, STEEL);
    f.box3(s, 0., 0.901, 0.249, 1.991, 1.373, 1.934, c, STEEL);
    for side in [-1., 1.] {
        f.box3(
            s,
            side * 0.976,
            0.899,
            -1.699,
            0.094,
            0.583,
            1.881,
            c,
            STEEL,
        );
    }
    f.box3(s, 0., 0.899, -2.59, 1.997, 0.561, 0.14, c, STEEL);
    f.box3(s, 0., 0.899, 1.898, 1.924, 0.372, 1.382, BLUED, STEEL);
    if open {
        f.box3(s, 0., 1.277, 1.449, 1.884, 1.11, 0.142, c, STEEL);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.921, -1.582, 1.844, 0.041, 1.858, INK, TREAD);
    // Recess the glazing behind the four cab pillars.
    f.box3(s, 0., 1.401, 0.249, 2.013, 0.751, 1.896, INK, WIRED);
    f.box3(s, 0., 2.222, 0.226, 2.14, 0.129, 2.133, c, STEEL);
    for side in [-1., 1.] {
        for z in [-1.738, 1.733] {
            let wheel = offset(f, side * 1., 0.491, z, side * EAST);
            pipe(s, wheel, [0., 0., -0.273], [0., 0., 0.218], 0.497, INK);
            pipe(s, wheel, [0., 0., 0.213], [0., 0., 0.245], 0.281, ALLOY);
            pipe(s, wheel, [0., 0., 0.245], [0., 0., 0.292], 0.161, BLUED);
            f.box3(s, side * 1.051, 0.962, z, 0.235, 0.148, 1.193, INK, STEEL);
        }
        for z in [-0.67, 1.149] {
            f.box3(s, side * 0.993, 1.241, z, 0.109, 1.018, 0.173, c, STEEL);
        }
        f.box3(
            s,
            side * 1.02,
            1.133,
            -0.364,
            0.087,
            0.093,
            0.268,
            INK,
            STEEL,
        );
        f.box3(
            s,
            side * 1.119,
            1.522,
            1.127,
            0.28,
            0.203,
            0.177,
            BLUED,
            STEEL,
        );
        f.box3(s, side * 0.846, 0.899, 1.974, 0.328, 0.489, 1.346, c, STEEL);
        f.box3(
            s,
            side * 0.73,
            0.891,
            2.671,
            0.51,
            0.279,
            0.123,
            ALLOY,
            WIRED,
        );
        f.box3(
            s,
            side * 0.813,
            0.705,
            -2.668,
            0.261,
            0.456,
            0.086,
            OXIDE,
            STEEL,
        );
        f.box3(s, 0., 0.44, side * 2.657, 2.17, 0.224, 0.294, CEMENT, STEEL);
    }
    if open {
        f.box3(s, 0., 1.327, 1.536, 1.528, 0.902, 0.044, INK, SHUTTER);
        f.box3(s, 0., 1.271, 1.962, 0.809, 0.312, 0.732, IRON, PANEL);
        for i in 0..3 {
            bar(
                s,
                f,
                [-0.628, 1.311, 1.836 + i as f32 * 0.127],
                [0., 1.56, 1.972 + i as f32 * 0.127],
                0.048,
                OXIDE,
            );
        }
    } else {
        f.box3(s, 0., 1.271, 1.96, 1.879, 0.121, 1.349, c, STEEL);
    }
    f.box3(s, 0., 0.651, 2.649, 1.164, 0.63, 0.084, INK, SHUTTER);
    for i in 0..3 {
        f.box3(
            s,
            0.,
            0.711 + 0.157 * i as f32,
            2.711,
            1.113,
            0.043,
            0.092,
            ALLOY,
            STEEL,
        )
    }
    f.box3(s, 0., 0.752, 2.767, 0.249, 0.191, 0.051, c, STEEL);
}
