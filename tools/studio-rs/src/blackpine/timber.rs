//! North timber lease. Logs off the siding pass through the headrig,
// grading conveyors and a nailer into the transfer store as 7-61 cases.
use super::*;
use halls::Bay;
use plant::*;

pub(super) fn log(s: &mut MeshStream, f: Frame, w: f32, r: f32) {
    if s.recording() {
        return;
    }
    // A single end grain print, with an eight-sided sapwood border. Avoid
    // stacked, capped cylinders inside every log in the open-air lease.
    let rim = |j, scale: f32, side: f32| {
        let (sn, cs) = (j as f32 * std::f32::consts::FRAC_PI_4).sin_cos();
        f.pt(side * w * 0.5, cs * r * scale, sn * r * scale)
    };
    for i in 0..8 {
        let j = (i + 1) % 8;
        s.quad(
            rim(i, 1., -1.),
            rim(j, 1., -1.),
            rim(j, 1., 1.),
            rim(i, 1., 1.),
            [0.31, 0.194, 0.131],
            BARK,
            1.,
            None,
        );
        for side in [-1., 1.] {
            let (a, b) = if side > 0. { (i, j) } else { (j, i) };
            s.quad(
                rim(a, 1., side),
                rim(b, 1., side),
                rim(b, 0.821, side),
                rim(a, 0.821, side),
                RUST,
                BARK,
                1.,
                None,
            );
            s.tri(
                rim(a, 0.821, side),
                rim(b, 0.821, side),
                f.pt(side * w * 0.5, 0., 0.),
                SAND,
                PINE,
                1.,
                None,
            );
        }
    }
}
pub(super) fn roundwood(s: &mut MeshStream, f: Frame, w: f32, n: i32, rows: i32) {
    let r = 0.421;
    if s.recording() {
        // Two steps retain the profile over the shoulder of the stack.
        f.box3(s, 0., 0., 0., w, 0.793, 2. * r * n as f32, RUST, BARK);
        if rows >= 2 {
            f.box3(
                s,
                0.,
                0.782,
                0.,
                w,
                0.719 * (rows - 1) as f32,
                2. * r * (n - 1) as f32,
                RUST,
                BARK,
            )
        }
        return;
    }
    for j in 0..rows {
        for i in 0..n - j {
            let z = (i * 2 - (n - j) + 1) as f32 * r;
            let g = offset(
                f,
                ((i * 5 + j * 3) % 7) as f32 * 0.067 - 0.17,
                r + 0.719 * j as f32,
                z,
                0.,
            );
            log(s, g, w - 0.3 + 0.05 * ((i + 3 * j) % 5) as f32, r);
        }
    }
    for x in [-w * 0.347, w * 0.325] {
        for sign in [-1., 1.] {
            f.box3(
                s,
                x,
                0.,
                sign * n as f32 * r,
                0.171,
                1.31,
                0.168,
                BLUED,
                STEEL,
            );
            f.box3(
                s,
                x,
                1.135,
                sign * n as f32 * r,
                0.184,
                0.179,
                0.177,
                HAZARD,
                STEEL,
            );
        }
    }
}
pub(super) fn sawn(s: &mut MeshStream, f: Frame, w: f32, n: i32) {
    let h = n as f32 * 0.82;
    if s.recording() {
        f.box3(s, 0., 0., 0., w, h, 1.631, SAND, PINE);
        return;
    }
    for i in 0..n {
        f.box3(
            s,
            0.,
            i as f32 * 0.82 + 0.08,
            0.,
            w,
            0.737,
            1.619,
            if i % 3 == 1 { tint(SAND, 0.83) } else { SAND },
            PINE,
        );
        for x in [-w * 0.344, 0., w * 0.344] {
            f.box3(s, x, i as f32 * 0.82, 0., 0.162, 0.091, 1.623, RUST, PINE);
        }
        for j in 1..5 {
            f.box3(
                s,
                0.,
                i as f32 * 0.82 + j as f32 * 0.14 + 0.073,
                0.,
                w - 0.072,
                0.022,
                1.651,
                RUST,
                STEEL,
            );
        }
    }
    for i in [-1., 1.] {
        f.box3(
            s,
            i * (w * 0.5 - 0.293),
            0.,
            0.,
            0.071,
            h + 0.01,
            1.694,
            BLUED,
            STEEL,
        );
    }
    print(s, f, 83, 0., h - 0.602, 0.847, 0.933, 0.466, false);
}
fn headrig(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 4.718, 1.611, 4.634, GREEN, PANEL);
    f.box3(s, 0., 1.61, -1.581, 3.191, 6.294, 1.423, COACH, PANEL);
    f.box3(s, 0., 6.583, -0.131, 3.221, 1.649, 4.374, GREEN, STEEL);
    if s.recording() {
        return;
    }
    // Guide column and twin return wheels of a vertical bandsaw.
    for y in [1.641, 6.561] {
        for (r, z, d, c) in [
            (1.573, -0.86, 1.36, INK),
            (1.35, 1.36, 1.46, HAZARD),
            (1.127, 1.46, 1.51, BLUED),
            (0.394, 1.51, 1.637, ALLOY),
        ] {
            pipe(s, f, [0., y, z], [0., y, d], r, c);
        }
        for i in 0..6 {
            let (v, u) = (i as f32 * SOUTH / 3.).sin_cos();
            bar(
                s,
                f,
                [0., y, 1.536],
                [u * 1.28, y + v * 1.28, 1.536],
                0.109,
                IRON,
            );
        }
    }
    for x in [-1.561, 1.561] {
        f.box3(s, x, 1.637, 0., 0.045, 4.961, 0.35, ALLOY, STEEL);
        f.box3(s, x, 4.417, 0., 0.361, 1.94, 0.636, HAZARD, STEEL);
    }
    stripe(s, offset(f, 0., 6.798, 2.076, 0.), 3.102, 0.408);
    pipe(s, f, [0., 8.18, -0.731], [0., 9.332, -2.747], 0.382, CEMENT);
    pipe(s, f, [0., 9.332, -2.747], [0., 9.332, -12.6], 0.382, CEMENT);
}

fn mill(s: &mut MeshStream, b: Bay) {
    let o = |x, z, yaw| offset(b.f, x, 0.077, z, yaw);
    headrig(s, o(-15., -4., 0.));
    headrig(s, o(18., 6., SOUTH));
    // The log carriages stop short of the running blade. Long stock on
    // one side of the cutting floor, graded timber at the other end.
    for (x, z, w) in [
        (-31., -4., 21.),
        (1., -4., 20.),
        (7., 6., 14.),
        (33., 6., 20.),
    ] {
        let f = o(x, z, 0.);
        conveyor(s, f, w, 2.581, false);
        if x < 0. {
            log(s, offset(f, 0., 1.725, 0., 0.), 13.7, 0.542)
        } else if x > 13. {
            sawn(s, offset(f, 0., 1.169, 0., 0.), 11.83, 1)
        }
    }
    for (x, z) in [(-30., -13.), (-38., 10.), (-22., 13.), (-5., 12.)] {
        roundwood(s, o(x, z, 0.), 10., 5, 3);
    }
    for x in [3., 16., 29., 42.] {
        sawn(s, o(x, -12., 0.), 8.21, 3);
        sawn(s, o(x - 3., -16., 0.), 7.68, 1);
    }
    for x in [12., 26., 41.] {
        sawn(s, o(x, 14., 0.), 8.39, 2)
    }
    for (x, z) in [(-18., 2.), (20., -1.), (39., -4.), (-42., -9.)] {
        control(s, o(x, z, if z > 0. { SOUTH } else { 0. }), 52, BLUE)
    }
    for (x, z) in [(-6., -16.), (5., 11.), (-25., 6.), (46., -4.), (-44., -15.)] {
        bins(s, o(x, z, 0.), 3, GREEN)
    }
    crane(s, b, 0., 0., HAZARD);
}
fn cases(s: &mut MeshStream, b: Bay) {
    let o = |x, z, yaw| offset(b.f, x, 0.077, z, yaw);
    for x in [-17., -6., 7., 17.] {
        let f = o(x, -5., 0.);
        f.box3(s, 0., 0., 0., 7.342, 0.982, 2.732, COACH, PANEL);
        for side in [-1., 1.] {
            f.box3(
                s,
                side * 3.22,
                0.98,
                -0.773,
                0.317,
                2.972,
                0.318,
                IRON,
                STEEL,
            );
        }
        f.box3(s, 0., 3.714, -0.773, 6.813, 0.282, 0.619, HAZARD, STEEL);
        f.box3(s, -1., 2.289, -0.773, 0.934, 1.768, 0.671, OXIDE, STEEL);
        case(s, offset(f, 1.392, 0.982, 0.24, 0.), 2.32, 1.32, 1.54, true);
        sawn(s, o(x + 0.841, -12., 0.), 6.81, 2);
    }
    for (x, z) in [(-21., 5.), (-11., 10.), (-1., 5.), (11., 9.), (22., 11.)] {
        pallet(s, o(x, z, 0.), 2);
        pallet(s, o(x + 2.963, z + 0.173, 0.), 1);
    }
    locker(s, o(4., 13., SOUTH), 5.36, BLUE);
    control(s, o(-16., -0.8, SOUTH), 55, IRON);
    control(s, o(12., -0.8, SOUTH), 55, IRON);
}
pub(super) fn build(s: &mut MeshStream, b: Bay) {
    if b.index == 0 {
        mill(s, b)
    }
    if b.index == 1 {
        cases(s, b)
    }
}
