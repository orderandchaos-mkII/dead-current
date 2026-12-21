use super::*;

// Two stripes and a lantern with a gallery. Leave the rest of the quay
// low so the open water is still visible from the working pier.
fn beacon(s: &mut MeshStream, f: Frame) {
    for i in 0..4 {
        let r = 2.31 - i as f32 * 0.24;
        f.cyl(
            s,
            0.,
            i as f32 * 3.2,
            0.,
            r,
            3.2,
            if i % 2 == 0 { CHALK } else { OXIDE },
            55.,
            12,
            r - 0.24,
            DISTANT,
        );
    }
    for sign in [-1., 1.] {
        f.box3(s, 0., 6.72, sign * 1.84, 0.42, 1.31, 0.16, INK, 3.);
    }
    f.cyl(s, 0., 12.8, 0., 2.02, 0.47, TAR, 3., 12, 2.23, DISTANT);
    f.cyl(
        s,
        0.,
        13.27,
        0.,
        1.16,
        1.86,
        [1., 0.64, 0.31],
        74.,
        12,
        1.16,
        DISTANT,
    );
    for i in 0..6 {
        let a = i as f32 * TAU / 6.;
        f.box3(s, 1.18 * a.cos(), 13.24, 1.18 * a.sin(), 0.15, 2., 0.15, TAR, 3.);
    }
    f.cyl(s, 0., 15.13, 0., 1.67, 1.54, SLATE, 3., 12, 0.19, DISTANT);
}

fn span(s: &mut MeshStream, e: &Edge, u: f32, width: f32) {
    let f = e.at(u, 82., 0.);
    let w = width.max(78.) + 24.;
    let rise = 43.;
    f.box3(s, 0., 18., 0., w, 1.68, 7.2, SLATE, 3.);
    f.box3(s, 0., 19.68, 3.51, w, 0.47, 0.32, ZINC, 3.);
    for sign in [-1., 1.] {
        let pier = f.local(sign * 0.236 * w, 0., 0., 0., DISTANT);
        for face in [-1., 1.] {
            let leg = pier.local(0., 0., 3.1 * face, 0., DISTANT);
            leg.box3(s, 0., -3., 0., 2.3, rise + 3., 1.69, SMOKE, 55.);
            for i in 1..=5 {
                let u = sign * w * 0.043 * i as f32;
                for x in [-u, u] {
                    bar(s, leg, [0., rise - 6. + i as f32], [x, 19.76], 0.19, 0.19, ZINC);
                }
            }
        }
        pier.box3(s, 0., rise - 1.12, 0., 2.2, 1.12, 6.3, SMOKE, 55.);
        pier.box3(s, 0., rise, 0., 0.54, 0.72, 0.54, ROSE, 74.);
    }
    for i in -5..=5 {
        let x = i as f32 * w / 11.;
        f.box3(s, x, 20., 2.2, 0.15, 3.14, 0.15, IRON, 3.);
        f.box3(s, x, 23.14, 2.2, 0.75, 0.25, 0.42, GOLD, 74.);
    }
}

pub(super) fn channel(s: &mut MeshStream, e: &Edge, a: f32, b: f32) {
    let w = b - a;
    let u = (a + b) * 0.5;
    let dock = e.at(u, 28., 0.);
    // Carry the inlet through to the outer harbour, clear of the ground
    // grid. The quay returns along its narrow ends, enclosing the basin.
    let sea = |x, d: f32| e.origin.pt(x, 0.01, -d);
    s.quad(
        sea(a, 0.6),
        sea(b, 0.6),
        sea(b, 23.),
        sea(a, 23.),
        [0.085, 0.185, 0.255],
        6.,
        DISTANT,
        Some([0., 1., 0.]),
    );
    dock.box3(s, 0., -2.8, 0., w, 4.58, 18., SMOKE, 55.);
    dock.box3(s, 0., 1.78, 8.38, w, 0.36, 1.42, ZINC, 55.);
    for i in 0..(w / 4.2) as i32 {
        let x = 2.1 - w * 0.5 + i as f32 * 4.2;
        dock.box3(s, x, -0.3, 9.1, 0.47, 2.64, 0.49, TAR, 3.);
    }
    if w < 10. {
        return;
    }
    if w < 42. {
        // Lock keepers' gallery over a narrow canal.
        dock.box3(s, 0., 1.78, 0., w * 0.77, 4.33, 5.2, BRINE, 56.);
        dock.box3(s, 0., 6.11, 0., w * 0.82, 0.41, 5.86, IRON, 3.);
        for i in -2..=2 {
            dock.box3(
                s,
                i as f32 * w * 0.137,
                4.33,
                2.63,
                w * 0.112,
                1.1,
                0.12,
                GOLD,
                74.,
            );
        }
        for sign in [-1., 1.] {
            let f = dock.local(w * 0.32 * sign, 0., 5., 0., DISTANT);
            f.box3(s, 0., 0., 0., 1.2, 9., 1.2, IRON, 3.);
            f.box3(
                s,
                0.,
                9.,
                0.,
                0.61,
                0.56,
                0.61,
                if sign < 0. { ROSE } else { MINT },
                74.,
            );
        }
        dock.box3(s, 0., 7.51, 5., w * 0.7, 1.08, 1.26, OXIDE, 3.);
        return;
    }
    let n = (w / 53.).round().max(1.) as u32;
    let pitch = w / n as f32;
    for i in 0..n {
        let h = hash_u((e.seed ^ i * 307) as i32);
        let x = a + (i as f32 + 0.5) * pitch;
        let [cx, y, cz] = e.at(x, 27., 1.78).pt(0., 0., 0.);
        let angle = if i % 2 == 0 { -0.68 } else { 0.81 };
        draw_dock_crane_at(
            s,
            cx,
            y,
            cz,
            e.yaw + PI + angle,
            if i % 2 == 0 { OXIDE } else { OCHRE },
        );
        let [sx, sy, sz] = e.at(x + pitch * 0.31, 28., 1.78).pt(0., 0., 0.);
        draw_shipping_container_stack_at(s, sx, sy, sz, e.yaw, h % 65536);
        let [x1, _, z1] = e.at(x, 10., 0.).pt(0., 0., 0.);
        draw_boat(
            s,
            x1,
            z1,
            e.yaw + FRAC_PI_2,
            if i % 2 == 0 && pitch > 41. { 1 } else { 0 },
        );
        if i % 2 == 0 {
            let bank = e.land(x, 51.);
            for j in -2..=2 {
                let dx = j as f32 * 5.3;
                bank.cyl(s, dx, -2., 0., 2.57, 19.7, CHALK, 55., 10, 2.57, DISTANT);
                bank.cyl(s, dx, 16., 0., 2.64, 0.67, OXIDE, 3., 10, 2.64, DISTANT);
            }
            bank.box3(s, 0., 17.7, 0., 26.6, 2.83, 4.6, SLATE, 3.);
            bank.box3(s, 0., 20.53, 0., 0.46, 0.59, 0.46, ROSE, 74.);
        } else {
            architecture::mill(s, e.land(x, 47.), pitch * 0.89, h);
        }
    }
    beacon(s, e.at(a + 4.6, 24., 1.78));
    if w > 72. {
        span(s, e, u, w);
    }
}
