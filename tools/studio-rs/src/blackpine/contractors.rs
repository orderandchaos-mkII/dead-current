//! Contractors' row and the requisitioned vehicle line.
use super::*;
use super::{halls::Bay, plant::*, vehicles::*};

pub(super) fn stator(s: &mut MeshStream, f: Frame, wound: bool) {
    f.box3(s, 0., 0., 0., 3.971, 0.51, 2.827, BLUED, STEEL);
    if s.recording() {
        f.box3(s, 0., 0.51, 0., 2.907, 2.72, 2.395, IRON, PANEL);
        return;
    }
    let copper = [0.714, 0.318, 0.112];
    // Concentric rings and twelve individual windings round the core.
    pipe(s, f, [0., 1.712, -1.15], [0., 1.712, 1.071], 1.449, IRON);
    for x in [-1., 1.] {
        for (r, z1, z2, c) in [
            (1.409, 1.039, 1.187, COACH),
            (1.28, 1.184, 1.207, INK),
            (0.937, 1.209, 1.248, IRON),
            (0.759, 1.249, 1.274, BLUED),
            (0.437, 1.271, 1.307, INK),
        ] {
            pipe(s, f, [0., 1.712, x * z1], [0., 1.712, x * z2], r, c);
        }
        for j in 0..12 {
            let (sn, cs) = (j as f32 * SOUTH / 6.).sin_cos();
            let t = if j % 3 == 0 && !wound {
                IRON
            } else if wound {
                copper
            } else {
                CHALK
            };
            pipe(
                s,
                f,
                [1.11 * sn, 1.712 + cs * 1.11, x * 1.174],
                [1.11 * sn, 1.712 + cs * 1.11, x * 1.391],
                0.206,
                t,
            );
        }
        for j in 0..6 {
            let z = 0.37 * j as f32 - 1.;
            f.box3(s, x * 1.426, 0.519, z, 0.116, 2.023, 0.123, COACH, STEEL);
        }
    }
    if wound {
        pipe(s, f, [0., 1.712, -1.39], [0., 1.712, 1.742], 0.327, CEMENT)
    }
}
fn spool(s: &mut MeshStream, f: Frame, r: f32) {
    if s.recording() {
        f.box3(s, 0., 0., 0., r * 2., r * 2., r * 1.673, IRON, STEEL);
        return;
    }
    let point = |d: f32| [0., r, r * d];
    pipe(s, f, point(-0.76), point(0.76), r * 0.81, OXIDE);
    for x in [-1., 1.] {
        pipe(s, f, point(0.72 * x), point(0.82 * x), r, SAND);
        pipe(s, f, point(0.82 * x), point(0.84 * x), r * 0.51, RUST);
        pipe(s, f, point(0.84 * x), point(0.86 * x), r * 0.17, INK);
        for j in 0..6 {
            let z = 0.113 * j as f32;
            pipe(
                s,
                f,
                point(x * z),
                point(x * (z + 0.062)),
                r * 0.817,
                [0.659, 0.288, 0.134],
            )
        }
        f.box3(
            s,
            x * r * 0.522,
            0.,
            0.,
            r * 0.17,
            r * 0.247,
            1.69 * r,
            IRON,
            STEEL,
        );
    }
}
fn winding(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for (j, x) in [-35., -25., -14., 7., 21., 34.].into_iter().enumerate() {
        stator(s, o(x, if j == 2 { -3.7 } else { -6.84 }, 0.), j >= 2);
        control(s, o(x - 3.56, -8.82, 0.), 52, BLUE);
        if !s.recording() {
            pipe(s, b.f, [x, 3.055, -7.3], [x, 8.34, -7.3], 0.224, OXIDE);
        }
    }
    pipe(
        s,
        b.f,
        [-39., 8.343, -7.3],
        [41., 8.343, -7.3],
        0.234,
        OXIDE,
    );
    crane(s, b, -1., 0., HAZARD);
    for (x, z, yaw) in [
        (-40., 6., 0.),
        (-27., 6., 0.),
        (-12., 11., EAST),
        (6., 8., 0.),
        (19., 7., 0.),
        (29., 10., EAST),
        (39., 5., EAST),
    ] {
        let g = o(x, z, yaw);
        spool(s, g, 1.451);
        spool(s, offset(g, 3.452, 0., 0., 0.19), 1.136);
        bins(s, offset(g, 0., 0., 3.181, 0.), 3, IRON);
    }
    for x in [-33., -18., -5., 10., 23., 39.] {
        locker(s, o(x, 16., SOUTH), 4.98, GREEN);
        pallet(s, o(x, -15., 0.), 2);
    }
    for x in [-41., -10., 1., 28., 42.] {
        pallet(s, o(x, -1.328, SOUTH * 0.06), 1)
    }
}

// Portable screen, fume extractor, bench and twin bottles.
pub(super) fn weld(s: &mut MeshStream, f: Frame, live: bool) {
    f.box3(s, 0., 0., -1.721, 5.876, 2.324, 0.164, BLUE, FLUTE);
    f.box3(s, -2.932, 0., 0.136, 0.149, 2.324, 3.849, BLUE, FLUTE);
    f.box3(s, -0.628, 0., 0.429, 3.481, 1.063, 1.71, IRON, PANEL);
    f.box3(s, 2.17, 0., 0., 1.011, 1.536, 1.93, OXIDE, PANEL);
    for i in [-1., 1.] {
        drum(
            s,
            f,
            1.362 + 0.279 * i,
            0.,
            -1.278,
            0.248,
            1.938,
            if i > 0. { OXIDE } else { GREEN },
            STEEL,
        )
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 2.171, -1.721, 5.99, 0.188, 0.212, BLUED, STEEL);
    for x in [-2.938, 2.938] {
        f.box3(s, x, 0., -1.721, 0.172, 2.388, 0.203, IRON, STEEL)
    }
    f.box3(s, -0.626, 0.995, 0.422, 3.626, 0.173, 1.788, BLUED, TREAD);
    f.box3(s, -0.69, 1.172, 0.522, 1.196, 0.139, 0.781, ALLOY, STEEL);
    f.box3(s, -0.643, 1.292, 0.335, 1.049, 0.494, 0.121, IRON, STEEL);
    pipe(
        s,
        f,
        [-1.368, 3.004, 0.223],
        [-2.33, 4.312, -0.615],
        0.252,
        IRON,
    );
    pipe(
        s,
        f,
        [-2.33, 4.312, -0.615],
        [-2.33, 8.328, -0.615],
        0.252,
        IRON,
    );
    f.cyl(
        s, -1.362, 2.676, 0.22, 0.761, 0.47, BLUED, STEEL, 8, 0.252, 1.,
    );
    f.box3(
        s,
        -1.359,
        2.586,
        0.22,
        0.918,
        0.139,
        0.356,
        if live { [0.491, 0.791, 1.] } else { ALLOY },
        if live { LAMP } else { STEEL },
    );
    for i in [-1., 1.] {
        drum(
            s,
            f,
            1.362 + 0.279 * i,
            1.81,
            -1.278,
            0.078,
            0.357,
            ALLOY,
            STEEL,
        )
    }
    // The return lead is still clamped to the jig. No disembodied welder.
    for (a, b) in [
        ([2.172, 0.94, 1.], [1.683, 0.324, 1.42]),
        ([1.683, 0.324, 1.42], [1.26, 1.203, 1.091]),
        ([1.26, 1.203, 1.091], [-0.32, 1.359, 0.71]),
    ] {
        bar(s, f, a, b, 0.046, INK)
    }
    print(s, f, 65, -2.226, 0.912, -1.618, 0.72, 1.106, false);
}
fn welding(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for (i, x) in [-24., -13., -2., 10., 22.].into_iter().enumerate() {
        weld(s, o(x, -10., 0.), i == 1 || i == 3);
        if i % 2 == 1 {
            coil(s, o(x, -16., EAST), 1.36, ALLOY)
        }
        if i % 2 == 0 {
            weld(s, o(x + 2., 5., SOUTH), i == 0)
        } else {
            bins(s, o(x, 11., 0.), 5, GREEN)
        }
    }
    for x in [-26., -7., 4., 19.] {
        locker(s, o(x, 16., SOUTH), 5.361, BLUE)
    }
    for (x, z) in [(-27., -3.), (-12., 1.), (6., -2.), (17., -3.), (12., 6.)] {
        coil(s, o(x, z, 0.174), 1.319, IRON)
    }
}

fn two_post(s: &mut MeshStream, f: Frame, paint: Option<Colour>, lift: f32) {
    for side in [-1., 1.] {
        f.box3(s, side * 1.871, 0., 0., 0.421, 4.43, 0.58, BLUE, STEEL);
        f.box3(s, side * 1.871, 0., 0., 0.712, 0.49, 0.983, BLUED, STEEL);
        if !s.recording() {
            f.box3(s, side * 1.68, 0.525, 0., 0.14, 3.628, 0.35, INK, SHUTTER);
            f.box3(
                s,
                side * 1.36,
                lift + 0.164,
                0.,
                1.119,
                0.177,
                0.89,
                HAZARD,
                STEEL,
            );
            f.box3(
                s,
                side * 1.871,
                1.294,
                0.361,
                0.351,
                0.765,
                0.181,
                CEMENT,
                PANEL,
            );
        }
    }
    f.box3(s, 0., 4.431, 0., 4.194, 0.515, 0.547, IRON, STEEL);
    batten(s, offset(f, 0., 4.22, -0.372, SOUTH), 2.78, ICE);
    if let Some(c) = paint {
        let truck = offset(f, 0., lift, 0., 0.);
        pickup(s, truck, c, lift < 0.5);
        if !s.recording() {
            if lift < 0.5 {
                shift::motor(s, truck, lift == 0.);
            } else {
                shift::chassis(s, truck);
            }
        }
    }
}
fn garage(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    for (x, c, lift) in [
        (-30., Some(OXIDE), 0.),
        (-9., Some(COACH), 1.662),
        (12., None, 0.),
        (33., Some(CHALK), 0.212),
    ] {
        let g = o(x, 9., 0.);
        two_post(s, g, c, lift);
        let rack = offset(g, 5.11, 0., 0., -EAST);
        locker(s, rack, 5.19, OXIDE);
        if x == -30. || x == 12. {
            shift::peg(s, rack, 5.19, if x < 0. { 3 } else { 2 });
        }
        bins(s, offset(g, 4.54, 0., 6.144, 0.), 3, BLUE);
        for z in [0., 1.06, 2.12] {
            let h = if z > 2. { 3 } else { 5 };
            let f = offset(g, -4.443, 0., z, 0.);
            if s.recording() {
                drum(s, f, 0., 0., 0., 0.471, h as f32 * 0.273, INK, STEEL)
            } else {
                for i in 0..h {
                    drum(s, f, 0., i as f32 * 0.273, 0., 0.478, 0.263, INK, TREAD)
                }
            }
        }
    }
    // A partially stripped unit and a damaged carrier in the recovery bay.
    carrier(s, o(-4., -10., EAST * 0.79), 0);
    carrier(s, o(5., -9., EAST * 0.91), 1);
    for x in [-32., -15., 19., 31.] {
        if x < 0. {
            control(s, o(x, -6., 0.), 54, BLUE)
        } else {
            pickup(s, o(x, -8., EAST * 0.97), SAND, true)
        }
        locker(s, o(x, -16., 0.), 6.146, BLUE);
        pallet(s, o(x + 4., -3., 0.128), 2);
        bins(s, o(x + 5.18, -13.2, EAST), 3, GREEN);
    }
    weld(s, o(-19., -15., 0.), true);
    crane(s, b, -1., -10., HAZARD);
}

fn refit(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    // Bare tub at the west receiving door, driver's optics at the east.
    for (i, x) in [-32., -16., 0., 16., 32.].into_iter().enumerate() {
        let z = if i == 0 {
            -9.
        } else if i < 3 {
            -7.
        } else {
            -5.
        };
        carrier(
            s,
            o(x, z, EAST),
            if i == 0 {
                0
            } else if i < 3 {
                1
            } else {
                2
            },
        );
        control(s, o(x - 3., z - 4., 0.), 54, OLIVE);
        let g = o(x, z - 0.1, 0.);
        for side in [-1., 1.] {
            g.box3(s, 0., 0., side * 1.476, 12.81, 0.073, 0.413, BLUED, TREAD);
            g.box3(s, side * 5.39, 0., -4.04, 0.783, 5.863, 0.671, OLIVE, PANEL);
            g.box3(
                s,
                side * 5.39,
                5.861,
                -1.072,
                0.827,
                0.682,
                6.664,
                OLIVE,
                STEEL,
            );
            batten(s, offset(g, side * 5.37, 5.545, 0., EAST), 2.996, ICE);
        }
    }
    for x in [-29., -17., -4., 11., 24., 36.] {
        locker(s, o(x, -21., 0.), 5.67, OLIVE);
        bins(s, o(x, 18., 0.), 4, GREEN);
        pallet(s, o(x + 2., 4., 0.), 2);
    }
    for x in [-33., -12., 9., 29.] {
        stator(s, o(x, 10., 0.), false);
        weld(s, o(x + 4.7, 12., -SOUTH * 0.5), x > 0.);
    }
    carrier(s, o(17., 21.1, -0.151), 2);
    crane(s, b, -7., 4., HAZARD);
}
pub(super) fn build(s: &mut MeshStream, b: Bay) {
    match b.index {
        5 => winding(s, b),
        6 => welding(s, b),
        7 => garage(s, b),
        10 => refit(s, b),
        _ => {}
    }
}
