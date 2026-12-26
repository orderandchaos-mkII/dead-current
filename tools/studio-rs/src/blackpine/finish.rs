//! The freight spur, optical line, shower block and interior parade hall.
use super::*;
use halls::Bay;
use plant::*;

pub(super) fn forklift(s: &mut MeshStream, f: Frame, carry: bool) {
    f.box3(s, 0., 0.103, -0.63, 1.997, 1.113, 2.944, HAZARD, STEEL);
    f.box3(s, 0., 0.079, 0.953, 1.632, 3.441, 0.329, BLUED, STEEL);
    f.box3(s, 0., 2.661, -0.382, 2.022, 0.277, 2.377, HAZARD, STEEL);
    if carry {
        case(s, offset(f, 0., 0.379, 1.92, 0.), 2.18, 1.467, 1.53, true)
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.73, -2.052, 1.732, 0.773, 0.246, INK, SHUTTER);
    f.box3(s, 0., 1.208, -0.753, 0.916, 0.924, 0.149, INK, STEEL);
    stripe(s, offset(f, 0., 0.273, -2.124, SOUTH), 1.857, 0.348);
    for side in [-1., 1.] {
        for z in [-1.437, 0.442] {
            f.box3(s, side * 0.921, 1.198, z, 0.119, 1.571, 0.111, INK, STEEL);
            pipe(
                s,
                f,
                [side * 0.8, 0.462, z],
                [side * 1.132, 0.462, z],
                0.461,
                INK,
            );
            pipe(
                s,
                f,
                [side * 1.134, 0.462, z],
                [side * 1.161, 0.462, z],
                0.268,
                ALLOY,
            );
        }
        f.box3(
            s,
            side * 0.448,
            0.29,
            1.922,
            0.176,
            0.098,
            1.909,
            IRON,
            STEEL,
        );
        f.box3(
            s,
            side * 0.551,
            0.322,
            1.156,
            0.131,
            2.955,
            0.188,
            ALLOY,
            STEEL,
        );
        f.box3(
            s,
            side * 0.732,
            2.334,
            0.782,
            0.332,
            0.247,
            0.235,
            INK,
            STEEL,
        );
        f.box3(
            s,
            side * 0.732,
            2.377,
            0.922,
            0.261,
            0.147,
            0.084,
            if carry { HOT } else { ALLOY },
            if carry { LAMP } else { WIRED },
        );
    }
    drum(s, f, -0.528, 2.931, -0.912, 0.121, 0.238, VERMILION, STEEL);
}

fn rack(s: &mut MeshStream, f: Frame, runs: i32, pattern: i32) {
    let w = runs as f32 * 3.366;
    for j in 0..=runs {
        let x = j as f32 * 3.366 - w * 0.5;
        for sign in [-1., 1.] {
            f.box3(s, x, 0., sign * 1.106, 0.138, 6.409, 0.179, BLUE, STEEL);
            if !s.recording() {
                f.box3(s, x, 0., sign * 1.106, 0.231, 0.931, 0.231, HAZARD, STEEL)
            }
        }
    }
    for row in 0..3 {
        let y = row as f32 * 2.108;
        f.box3(s, 0., y, 0., w, 0.337, 2.372, OXIDE, STEEL);
        for j in 0..runs {
            let x = (j as f32 + 0.5) * 3.366 - w * 0.5;
            let part = (pattern + row * 3 + j) % 7;
            if part == 6 && row != 0 {
                continue;
            }
            let g = offset(f, x, y + 0.351, 0., 0.);
            if row == 0 && part == 1 {
                bins(s, g, 3, BLUE)
            } else {
                case(
                    s,
                    g,
                    2.705,
                    if part < 2 { 1.054 } else { 1.567 },
                    1.942,
                    part % 3 == 0,
                )
            }
        }
    }
    if !s.recording() {
        for j in [-1., 1.] {
            let g = offset(f, j * (w * 0.5 + 0.13), 0., 0., j * EAST);
            for i in 0..3 {
                bar(
                    s,
                    g,
                    [-1., i as f32 * 2.1 + 0.22, 0.],
                    [1., i as f32 * 2.1 + 2.2, 0.],
                    0.051,
                    IRON,
                );
            }
        }
    }
}

fn transfer(s: &mut MeshStream, b: Bay) {
    // East side doors open straight onto the rail platform.
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for x in [-26., -4., 18., 39.] {
        conveyor(s, o(x, -6., EAST), 11.357, 2.39, false);
        for i in 0..3 {
            case(
                s,
                offset(o(x, -9. + i as f32 * 3.46, EAST), 0., 1.19, 0., 0.),
                2.61,
                1.29,
                1.43,
                i != 1,
            )
        }
        control(s, o(x - 3.407, -8., EAST), 55, BLUE);
    }
    for (i, x) in [-38., -15., 13., 35.].into_iter().enumerate() {
        rack(s, o(x, 10., SOUTH), 3, i as i32)
    }
    forklift(s, o(-29., 3., EAST * 0.836), true);
    forklift(s, o(4., -1., -EAST * 1.187), false);
    forklift(s, o(24., 3., -EAST), true);
    for x in [-39., -14., -8., 12., 19., 37.] {
        pallet(s, o(x, 4., 0.13), 2)
    }
    for x in [-41., -18., 4., 27.] {
        pallet(s, o(x, -12., 0.), 1)
    }
}
fn customs(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for (j, z) in [-21., -12., -4., 8., 19.].into_iter().enumerate() {
        for side in [-1., 1.] {
            let slide = if j % 2 == 0 { 2.63 } else { -2.37 };
            rack(
                s,
                o(side * 16.11 + slide, z, 0.),
                if j == 2 && side < 0. { 4 } else { 6 },
                j as i32 + (side > 0.) as i32,
            );
        }
    }
    for (x, z, yaw) in [
        (-11., -16., 0.08),
        (-6., 17., EAST),
        (28., 3., 0.2),
        (16., 25., SOUTH),
    ] {
        forklift(s, o(x, z, yaw), x < 0.);
    }
    for z in [-24., -13., 0., 11., 22.] {
        pallet(s, o(-28., z, 0.), 2);
        pallet(s, o(29., z + 0.62, EAST), 1);
    }
    for (x, z) in [(-7., -25.), (2., 23.), (26., -16.), (-18., 24.)] {
        control(s, o(x, z, if z < 0. { 0. } else { SOUTH }), 55, COACH);
        bins(s, o(x - 3.492, z, 0.), 3, IRON);
    }
}

pub(super) fn grinder(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 3.204, 1.149, 1.93, GREEN, PANEL);
    f.box3(s, -0.983, 1.149, -0.421, 0.724, 2.038, 0.928, CHALK, PANEL);
    f.box3(s, 0., 1.144, -0.022, 2.809, 1.449, 1.351, COACH, WIRED);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 2.61, -0.049, 3.216, 0.274, 1.618, CHALK, STEEL);
    f.box3(s, 0., 1.097, 0., 3.282, 0.14, 1.974, CHALK, STEEL);
    f.box3(s, 0., 1.217, 0.668, 2.602, 1.243, 0.224, INK, STEEL);
    batten(s, offset(f, 0., 2.23, 0.77, 0.), 2.178, ICE);
    for i in [-1., 1.] {
        drum(s, f, i * 0.483, 1.236, 0.793, 0.412, 0.24, ALLOY, STEEL);
        drum(s, f, i * 0.483, 1.483, 0.793, 0.381, 0.054, ICE, LAMP);
        drum(s, f, i * 0.483, 1.861, 0.794, 0.176, 0.433, ALLOY, STEEL);
        f.box3(
            s,
            i * 1.268,
            1.216,
            0.807,
            0.178,
            1.272,
            0.246,
            ALLOY,
            STEEL,
        );
    }
    print(s, f, 53, -0.979, 0.344, 0.981, 0.746, 0.559, true);
}
fn optics(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for (x, z) in [
        (-25., -10.),
        (-12., -5.),
        (-1., -5.),
        (13., -8.),
        (26., -7.),
        (-6., 6.),
        (9., 8.),
    ] {
        let g = o(x, z, if z > 0. { SOUTH } else { 0. });
        grinder(s, g);
        pipe(
            s,
            g,
            [-0.939, 3.091, -0.316],
            [-0.939, 7.716, -0.316],
            0.204,
            GREEN,
        );
        pipe(
            s,
            g,
            [-0.939, 7.716, -0.316],
            [-0.939, 7.716, -14.],
            0.204,
            GREEN,
        );
        pallet(s, offset(g, -4., -0.001, -0.461, 0.), 1);
    }
    for x in [-16., -3., 12., 24.] {
        locker(s, o(x, -14., 0.), 4.37, CHALK)
    }
    for x in [-22., -10., 3., 16., 27.] {
        control(s, o(x, 13., SOUTH), 53, COACH);
        bins(s, o(x - 3.42, 13., 0.), 3, IRON);
    }
    for x in [-22., 20.] {
        // Two inspection rooms made of leaded glass. An offset opening
        // on each side lets players disappear behind the optical benches.
        let g = o(x, 6.72, 0.);
        g.box3(s, 0., 0., -3., 5.362, 2.937, 0.203, COACH, WIRED);
        for sign in [-1., 1.] {
            g.box3(
                s,
                sign * 2.65,
                0.,
                -1.231,
                0.145,
                2.917,
                3.473,
                GREEN,
                PANEL,
            )
        }
        g.box3(s, 0., 2.933, 0., 5.911, 0.284, 6.433, CHALK, STEEL);
        batten(s, offset(g, 0., 2.654, 1.29, 0.), 2.081, ICE);
        control(s, offset(g, 0., 0., -2.158, 0.), 53, GREEN);
    }
}
// Target carriers hang in four separate lanes, at 15, 35, 60 and 85 metres.
fn gallery(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for i in 0..4 {
        let z = -5.991 + 3.99 * i as f32;
        let t = 15. + [0., 20., 45., 70.][i];
        pipe(s, b.f, [-41., 3.426, z], [46., 3.426, z], 0.066, INK);
        let g = o(-41. + t, z, -EAST);
        g.box3(s, 0., 0.842, 0., 1.316, 2.043, 0.14, BLUED, PANEL);
        if !s.recording() {
            g.box3(s, 0., 0.926, 0.089, 1.147, 1.776, 0.032, SAND, PINE);
            for j in 0..4 {
                pipe(
                    s,
                    g,
                    [0., 1.866, 0.11 + 0.014 * j as f32],
                    [0., 1.866, 0.122 + 0.014 * j as f32],
                    0.477 - 0.103 * j as f32,
                    if j % 2 == 0 { INK } else { CHALK },
                );
            }
            g.box3(s, 0., 2.84, 0., 0.137, 0.661, 0.096, IRON, STEEL);
            batten(s, offset(g, 0., 3.191, 0.334, 0.), 0.961, ICE);
        }
        let st = o(-38., z, -EAST);
        st.box3(s, 0., 0., 0., 2.219, 1.18, 1.04, COACH, PANEL);
        crt(s, offset(st, -0.638, 1.18, 0., 0.), 53, 0.75);
    }
    for j in [-8., -4., 0., 4., 8.] {
        // Short return at the last bench, keeping the south service
        // door clear for a straight entry down either side of the bay.
        let (x, w) = if j == 8. {
            (-37.612, 2.242)
        } else {
            (-39., 5.018)
        };
        o(x, j, 0.).box3(s, 0., 0., 0., w, 2.74, 0.203, GREEN, FLUTE);
    }
    // Alternating sand traps let a runner cross the gallery without
    // creating a single enclosed corridor all the way to the butts.
    for (x, z, w) in [
        (-29., 4., 7.),
        (-15., -6., 4.),
        (-8., 2., 6.),
        (2., -4., 7.),
        (13., 5., 5.),
        (24., -3., 6.),
        (35., 2., 7.),
    ] {
        let g = o(x, z, EAST);
        g.box3(s, 0., 0., 0., w, 1.285, 1.294, OLIVE, TREAD);
        if !s.recording() {
            stripe(s, offset(g, 0., 0.946, 0.671, 0.), w, 0.294)
        }
    }
}

// Below the pithead change-house roof, each worker winches a wire basket
// up to dry. Several were left at shoulder height when the shift ended.
fn baths(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for (i, z) in [-7., 0., 7.].into_iter().enumerate() {
        if !s.recording() {
            b.f.box3(s, 0., 7.491, z, 46., 0.166, 0.449, IRON, STEEL)
        }
        for j in 0..12 {
            let x = -21. + j as f32 * 3.79;
            let h = if i != 1 && (i + j) % 7 == 0 {
                2.338
            } else {
                4.277 + ((i * 3 + j * 11) % 7) as f32 * 0.261
            };
            let f = o(x, z, 0.);
            drum(
                s,
                f,
                0.,
                h,
                0.,
                0.559,
                0.87,
                if (i + j) % 4 == 0 { SAND } else { BLUED },
                TREAD,
            );
            if s.recording() {
                continue;
            }
            for y in [h, h + 0.822] {
                drum(s, f, 0., y, 0., 0.578, 0.061, IRON, STEEL)
            }
            for sign in [-1., 1.] {
                bar(
                    s,
                    f,
                    [0.56 * sign, h + 0.821, 0.],
                    [0., h + 1.34, 0.],
                    0.031,
                    CEMENT,
                );
            }
            bar(s, f, [0., h + 1.34, 0.], [0., 7.478, 0.], 0.028, IRON);
        }
    }
    for (j, x) in [-17., -4., 10., 19.].into_iter().enumerate() {
        locker(s, o(x, -5., 0.), 5.089, if x > 0. { GREEN } else { BLUE });
        shift::peg(s, o(x, -5., 0.), 5.089, [3, 0, 7, 2][j]);
        let f = o(x + 0.41, 4., 0.);
        f.box3(s, 0., 0., 0., 5.067, 1.064, 1.449, CHALK, 113.);
        f.box3(s, 0., 1.044, 0., 5.018, 1.168, 0.163, COACH, 113.);
        if !s.recording() {
            for i in -2..=2 {
                for sign in [-1., 1.] {
                    pipe(
                        s,
                        f,
                        [i as f32, 1.361, 0.078 * sign],
                        [i as f32, 1.361, 0.372 * sign],
                        0.052,
                        ALLOY,
                    );
                    f.box3(
                        s,
                        i as f32,
                        1.071,
                        sign * 0.379,
                        0.691,
                        0.054,
                        0.462,
                        IRON,
                        STEEL,
                    );
                }
            }
            if j != 3 {
                shift::soap(s, f, j);
            }
            batten(s, offset(f, 0., 2.188, 0., 0.), 2.201, ICE);
        }
    }
    for x in [-19., -10., -1., 8., 17.] {
        let f = o(x, 10., SOUTH);
        f.box3(s, 0., 0., 0., 2.433, 2.479, 0.159, COACH, 113.);
        f.box3(s, 1.214, 0., 1.082, 0.158, 2.463, 2.331, CHALK, 113.);
        if !s.recording() {
            pipe(s, f, [0., 0.134, 0.199], [0., 2.13, 0.199], 0.063, ALLOY);
            pipe(s, f, [0., 2.13, 0.199], [0., 2.13, 0.832], 0.053, ALLOY);
            drum(s, f, 0., 2.064, 0.83, 0.125, 0.131, ALLOY, STEEL);
        }
    }
}
fn drill(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for x in [-17., -7., 3., 13.] {
        locker(s, o(x, 10., SOUTH), 6.344, OLIVE);
        pallet(s, o(x + 4.1, -9., 0.), 2);
    }
    // The bare court retains a straight line down the centre. Old training
    // walls screen the two staging bays from the foot of the range.
    for (x, z, l) in [(-16., -4., 7.), (-1., 4., 9.), (12., -5., 6.)] {
        let f = o(x, z, 0.);
        f.box3(s, 0., 0., 0., l, 1.347, 0.728, OLIVE, CAST);
        if !s.recording() {
            stripe(s, offset(f, 0., 1., 0.381, 0.), l, 0.301)
        }
    }
    control(s, o(-18., -9., 0.), 56, GREEN);
    for x in [18., 21.] {
        bins(s, o(x, 6., EAST), 3, GREEN)
    }
    if s.recording() {
        return;
    }
    for x in -9..=9 {
        for side in [-1., 1.] {
            b.f.box3(
                s,
                x as f32 * 2.,
                0.083,
                side * 1.734,
                0.664,
                0.012,
                0.142,
                CHALK,
                116.,
            );
        }
    }
    plaque(
        s,
        offset(b.side(-1.), 2.6, 2.119, -0.764, SOUTH),
        69,
        2.053,
        false,
    );
}

pub(super) fn build(s: &mut MeshStream, b: Bay) {
    match b.index {
        8 => transfer(s, b),
        9 => customs(s, b),
        11 => optics(s, b),
        12 => gallery(s, b),
        13 => baths(s, b),
        14 => drill(s, b),
        _ => {}
    }
}
