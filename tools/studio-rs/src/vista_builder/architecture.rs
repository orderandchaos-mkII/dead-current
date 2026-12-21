use super::*;

// Windows on an inaccessible face only need one pane. Put the reveal
// and the lit part on separate planes so a dark mullion divides the pair.
fn pane(s: &mut MeshStream, f: Frame, x: f32, y: f32, w: f32, h: f32, c: Colour, lit: bool) {
    let z = if lit { 0.086 } else { 0.04 };
    let l = x - w * 0.5;
    let r = x + w * 0.5;
    s.quad(
        f.pt(l, y, z),
        f.pt(r, y, z),
        f.pt(r, y + h, z),
        f.pt(l, y + h, z),
        c,
        if lit { 74. } else { 59. },
        DISTANT,
        None,
    );
}

fn windows(s: &mut MeshStream, f: Frame, w: f32, levels: u32, seed: u32) {
    let n = (w / 2.9).floor().max(1.) as u32;
    let pitch = w / n as f32;
    for level in 0..levels {
        let y = level as f32 * 3.1 + 1.03;
        for i in 0..n {
            let hash = hash_u((seed ^ (level * 853 + i * 71)) as i32);
            let x = (i as f32 + 0.5) * pitch - w * 0.5;
            pane(s, f, x, y, pitch * 0.63, 1.43, INK, false);
            if hash % 6 == 0 {
                let col = match (hash >> 6) % 5 {
                    0 => [0.25, 0.60, 0.64],
                    1 => [0.86, 0.64, 0.38],
                    _ => [0.86, 0.42, 0.14],
                };
                for side in [-1., 1.] {
                    if side > 0. && hash % 4 == 0 {
                        continue;
                    }
                    pane(
                        s,
                        f,
                        x + side * pitch * 0.134,
                        y + 0.14,
                        pitch * 0.216,
                        1.14,
                        col,
                        true,
                    );
                }
            }
        }
    }
}

fn terrace(s: &mut MeshStream, f: Frame, w: f32, seed: u32) {
    let floors = 2 + seed % 3;
    let h = floors as f32 * 3.1 + 0.26;
    let c = [CLAY, DUST, SMOKE, BRINE][(seed % 4) as usize];
    f.box3(s, 0., -2., 0., w, h + 2., 9., c, 58.);
    f.box3(s, 0., h - 0.23, 0., w + 0.3, 0.25, 9.5, ZINC, 55.);
    windows(s, f.local(0., 0., 4.5, 0., DISTANT), w, floors, seed);
    for sign in [-1., 1.] {
        let x = sign * (w * 0.5 + 0.1);
        let z = sign * 4.82;
        s.quad(
            f.pt(-x, h, z),
            f.pt(x, h, z),
            f.pt(x, h + 3.6, 0.),
            f.pt(-x, h + 3.6, 0.),
            SLATE,
            13.,
            DISTANT,
            None,
        );
        s.tri(
            f.pt(x, h, z),
            f.pt(x, h, -z),
            f.pt(x, h + 3.6, 0.),
            c,
            58.,
            DISTANT,
            None,
        );
        let sx = sign * (w * 0.5 - 1.12);
        f.box3(s, sx, h, -0.68, 1.41, 4.7, 1.24, CLAY, 58.);
        f.box3(s, sx, h + 4.7, -0.68, 1.65, 0.23, 1.37, ZINC, 55.);
        for i in [-0.42, 0., 0.42] {
            f.box3(s, sx + i, h + 4.93, -0.68, 0.27, 0.58, 0.28, OXIDE, 58.);
        }
    }
}

// A discontinuous blue or red halo around the rooftop clock. The hands,
// mast and open ring remain readable even when the windows disappear.
fn clock(s: &mut MeshStream, f: Frame, accent: Colour) {
    for side in [-1., 1.] {
        f.box3(s, side * 1.84, 0., 0., 0.26, 3.84, 0.23, IRON, 3.);
    }
    let c = f.local(0., 4.1, 0., 0., DISTANT);
    crate::landmarks::disc(s, c, 3.22, 0.48, INK, 3., 24);
    let point = |i| {
        let a = TAU * i as f32 / 24.;
        [a.cos() * 3., a.sin() * 3.]
    };
    // The circular housing extends from z=0 to +0.48. Keep the neon
    // and hands fully in front even after the game's vertex quantization.
    let dial = c.local(0., 0., 0.60, 0., DISTANT);
    for i in 0..24 {
        if i == 9 || i == 10 {
            continue;
        }
        let start = s.verts.len();
        bar(s, dial, point(i), point(i + 1), 0.205, 0.14, accent);
        for v in &mut s.verts[start..] {
            v.mat = 74.;
        }
    }
    let start = s.verts.len();
    for i in (0..24).step_by(6) {
        let [x, y] = point(i);
        bar(
            s,
            dial,
            [x * 0.77, y * 0.77],
            [x * 0.91, y * 0.91],
            0.24,
            0.1,
            CREAM,
        );
    }
    for end in [[-1.37, 0.71], [1.1, 2.14]] {
        bar(s, dial, [0., 0.], end, 0.28, 0.18, CREAM);
    }
    for v in &mut s.verts[start..] {
        v.mat = 74.;
    }
}

fn tower(s: &mut MeshStream, f: Frame, w: f32, levels: u32, seed: u32, signature: bool) {
    let h = 3.1 * levels as f32 + 0.24;
    let c = [SLATE, DUST, BRINE, SMOKE][(seed % 4) as usize];
    let accent = [ROSE, BLUE, MINT, GOLD][((seed >> 4) % 4) as usize];
    let d = w * 0.64;
    f.box3(s, 0., -2.4, 0., w, h + 2.4, d, c, 55.);
    for (x, z, yaw, len) in [
        (0., d * 0.5, 0., w),
        (-w * 0.5, 0., -FRAC_PI_2, d),
        (w * 0.5, 0., FRAC_PI_2, d),
    ] {
        let face = f.local(x, 0., z, yaw, DISTANT);
        if seed % 3 == 1 {
            // Continuous ribbon windows in the offices. Whole rooms
            // are dark, some have just the high strip over the blinds.
            for i in 0..levels {
                let y = i as f32 * 3.1 + 0.88;
                pane(s, face, 0., y, len - 0.8, 1.87, INK, false);
                let n = (len / 3.).floor() as i32;
                for j in 0..n {
                    let v = hash_u(seed.wrapping_add(i * 31 + j as u32 * 89) as i32);
                    let u = (j as f32 + 0.5) * len / n as f32 - len * 0.5;
                    face.box3(s, u - 0.98, y, 0.14, 0.12, 1.87, 0.21, c, 3.);
                    if v % 7 <= 1 {
                        pane(s, face, u, y + 0.79, 1.93, 0.84, [0.25, 0.65, 0.72], true);
                    }
                }
            }
        } else {
            windows(s, face, len, levels, seed ^ len.to_bits());
        }
    }
    if seed % 3 == 2 {
        // Pale concrete ribs with a stepped plant house.
        for x in [-0.46, -0.32, 0., 0.32, 0.46] {
            f.box3(s, w * x, 0., d * 0.5, 0.47, h + 0.91, 0.67, ZINC, 55.);
        }
        f.box3(s, 0., h + 3.36, -1., w * 0.38, 2.3, d * 0.49, SMOKE, 3.);
    } else {
        for i in (1..=levels).step_by(2) {
            f.box3(s, 0., i as f32 * 3.1, 0., w + 0.54, 0.23, d + 0.58, ZINC, 55.);
        }
    }
    let side = if seed & 1 == 0 { -1. } else { 1. };
    f.box3(
        s,
        w * side * 0.38,
        -1.,
        d * 0.5,
        2.9,
        h + 3.7,
        2.2,
        tint(c, 0.57),
        55.,
    );
    f.box3(s, 0., h, 0., w + 0.34, 0.56, d + 0.42, IRON, 3.);
    f.box3(s, 0., h + 0.56, -1., w * 0.62, 2.93, d * 0.63, SLATE, 3.);
    if signature || seed % 4 == 1 {
        f.box3(
            s,
            w * side * 0.38,
            3.44,
            d * 0.5 + 1.14,
            0.3,
            h - 1.,
            0.14,
            accent,
            74.,
        );
        f.box3(s, 0., h + 0.16, d * 0.5 + 0.22, w - 0.42, 0.16, 0.08, accent, 74.);
    }
    if signature {
        clock(s, f.local(0., h + 0.56, d * 0.5 - 0.41, 0., DISTANT), accent);
    }
    if seed % 3 == 0 {
        f.box3(s, 1., h + 3.49, -1.5, 0.24, 6., 0.26, IRON, 3.);
        f.box3(s, 1., h + 9.49, -1.5, 0.46, 0.6, 0.46, ROSE, 74.);
    }
}

pub(super) fn mill(s: &mut MeshStream, f: Frame, w: f32, seed: u32) {
    let bays = (w / 5.6).round().max(2.) as i32;
    let h = 6.3 + (seed % 6) as f32;
    let pitch = w / bays as f32;
    let cladding = if seed % 2 == 0 { CLAY } else { BRINE };
    f.box3(s, 0., -2., 0., w, h + 2., 12., cladding, 56.);
    let face = f.local(0., 0., 6., 0., DISTANT);
    for i in 0..bays {
        let x = i as f32 * pitch - w * 0.5;
        let q = x + pitch;
        s.quad(
            f.pt(x, h, 6.18),
            f.pt(q, h + 2.8, 6.18),
            f.pt(q, h + 2.8, -6.18),
            f.pt(x, h, -6.18),
            SLATE,
            13.,
            DISTANT,
            None,
        );
        s.quad(
            f.pt(q, h, 6.),
            f.pt(q, h, -6.),
            f.pt(q, h + 2.8, -6.),
            f.pt(q, h + 2.8, 6.),
            GLASS,
            59.,
            DISTANT,
            None,
        );
        for z in [-6., 6.] {
            s.tri(
                f.pt(x, h, z),
                f.pt(q, h, z),
                f.pt(q, h + 2.8, z),
                cladding,
                56.,
                DISTANT,
                None,
            );
        }
        face.box3(s, x + 0.16, 0., 0., 0.4, h, 0.55, SLATE, 3.);
        let wx = x + pitch * 0.53;
        pane(s, face, wx, h - 2.35, pitch * 0.79, 1.75, INK, false);
        for j in [-1., 0., 1.] {
            if (i as u32 + seed % 7) % 4 != 1 {
                pane(
                    s,
                    face,
                    wx + j * pitch * 0.24,
                    h - 2.19,
                    pitch * 0.2,
                    1.4,
                    [0.74, 0.34, 0.11],
                    true,
                );
            }
        }
    }
    if seed % 3 == 1 {
        let top = h + 3.8;
        for side in [-1., 1.] {
            f.box3(s, side * 1.6, h, 0., 0.41, 4., 0.54, IRON, 3.);
        }
        f.cyl(s, 0., top, 0., 2.83, 4.4, BRINE, 3., 12, 2.83, DISTANT);
        for y in [top, top + 4.12] {
            f.cyl(s, 0., y, 0., 2.94, 0.27, ZINC, 3., 12, 2.94, DISTANT);
        }
        f.cyl(s, 0., top + 4.4, 0., 2.96, 1.34, TAR, 3., 12, 0.32, DISTANT);
    }
}

// Tapered open steelwork with separate broadcast decks above the roofs.
fn transmitter(s: &mut MeshStream, f: Frame) {
    for yaw in [0., FRAC_PI_2] {
        let frame = f.local(0., 0., 0., yaw, DISTANT);
        for sign in [-1., 1.] {
            bar(s, frame, [sign * 5.2, -2.], [sign * 0.54, 39.], 0.52, 0.46, OXIDE);
        }
        for i in 0..8 {
            let y = i as f32 * 4.8;
            let w = 4.92 - i as f32 * 0.55;
            let side = if i % 2 == 0 { 1. } else { -1. };
            bar(s, frame, [-w, y], [w, y], 0.19, 0.17, SLATE);
            bar(
                s,
                frame,
                [-w * side, y],
                [(w - 0.55) * side, y + 4.8],
                0.29,
                0.23,
                OXIDE,
            );
        }
    }
    for y in [27., 31.] {
        f.cyl(s, 0., y, 0., 3.9, 1.21, IRON, 3., 10, 3.82, DISTANT);
        f.cyl(s, 0., y + 1.21, 0., 3.84, 0.22, ROSE, 74., 10, 3.84, DISTANT);
    }
    for i in 0..6 {
        f.box3(
            s,
            0.,
            38.4 + i as f32 * 2.,
            0.,
            0.58,
            2.,
            0.58,
            if i % 2 == 0 { CHALK } else { OXIDE },
            3.,
        );
    }
    f.box3(s, 0., 50.4, 0., 0.62, 0.69, 0.62, ROSE, 74.);
}

fn silos(s: &mut MeshStream, f: Frame, w: f32, seed: u32) {
    let h = 9.5 + (seed % 7) as f32 * 1.36;
    let r = (w / 6.4).min(3.15);
    for i in [-1., 0., 1.] {
        let x = i * r * 2.11;
        f.cyl(s, x, -2., 0., r, h + 2., ZINC, 55., 12, r, DISTANT);
        for y in [h * 0.53, h - 1.4] {
            f.cyl(s, x, y, 0., r + 0.11, 0.38, OXIDE, 3., 12, r + 0.11, DISTANT);
        }
        f.cyl(s, x, h, 0., r, 1.8, SLATE, 3., 12, 0.46, DISTANT);
    }
    f.box3(s, 0., h + 1.8, 0., 5.2 * r, 1.95, 1.91, IRON, 3.);
    f.box3(s, -r * 2., h + 3.75, 0., 0.41, 0.4, 0.41, ROSE, 74.);
}

fn stacks(s: &mut MeshStream, e: &Edge, u: f32, seed: u32) {
    for i in 0..(2 + seed % 2) {
        let [x, y, z] = e
            .land(u + (i as f32 - 0.75) * 5.8, 30. + i as f32 * 1.7)
            .pt(0., 0., 0.);
        draw_smokestack(s, x, y, z, 24. + (seed % 9) as f32 - i as f32 * 3.8);
    }
}

pub(super) fn street(s: &mut MeshStream, e: &Edge, a: f32, b: f32) {
    let count = ((b - a) / 26.).round() as u32;
    if count == 0 {
        return;
    }
    let pitch = (b - a) / count as f32;
    if e.woodland() {
        forest::ridge(s, e, a, b, e.seed);
    }
    for i in 0..count {
        let u = a + (i as f32 + 0.5) * pitch;
        let h = hash_u((e.seed ^ (i * 131)) as i32);
        let w = (pitch - 3.8).min(24.);
        let front = e.land(u, 13. + (h % 7) as f32);
        let clock_block = e.district == District::City && e.side == Side::East && i == count * 4 / 5;
        let copse = !clock_block
            && if e.woodland() {
                i % 4 != 3
            } else if e.side == Side::South && e.district == District::Rail {
                i % 3 != 0
            } else {
                h % 5 == 3
            };
        if copse {
            forest::stand(s, e, u - pitch * 0.5, u + pitch * 0.5, h);
        } else {
            match e.district {
                District::City if clock_block => tower(s, front, w, 5, h, true),
                District::City if i % 5 == 0 => tower(s, front, w, 4 + h % 3, h, false),
                District::City | District::Country => terrace(s, front, w, h),
                District::Port if h % 3 == 0 => terrace(s, front, w, h),
                District::Rail | District::Port if i % 5 == 2 => silos(s, front, w, h),
                _ => mill(s, front, w, h),
            }
            if h % 3 != 0 {
                forest::plant(s, e, u - w * 0.36, 5., 9. + (h % 7) as f32, h);
            }
        }
        if e.woodland() {
            continue;
        }
        let far = e.land(u, 42. + (h % 9) as f32);
        match e.district {
            District::City => {
                if i == count / 2 && e.side == Side::North {
                    transmitter(s, far);
                } else if i % 4 != 1 {
                    let levels = if i % 4 == 0 { 5 + h % 3 } else { 8 + (h >> 5) % 5 };
                    let angle = ((h >> 8) % 9) as f32 * 0.04 - 0.16;
                    tower(
                        s,
                        far.local(0., 0., 0., angle, DISTANT),
                        w * 0.82,
                        levels,
                        h.rotate_left(17),
                        false,
                    );
                }
            }
            District::Rail if e.side == Side::South => (),
            District::Rail | District::Port if i % 6 == 1 && w > 14. => stacks(s, e, u, h),
            District::Port if i % 7 == 2 && e.side != Side::East => {
                let [x, y, z] = far.pt(0., 0., 0.);
                draw_dock_crane_at(
                    s,
                    x,
                    y,
                    z,
                    e.yaw + PI + 0.54,
                    if h % 2 == 0 { OCHRE } else { OXIDE },
                );
            }
            District::Rail | District::Port if i % 3 == 0 => silos(s, far, w, h.rotate_left(17)),
            _ => mill(s, far, w, h.rotate_left(17)),
        }
    }
    if e.district == District::Rail && e.side == Side::East && b - a > 92. {
        let [x, y, z] = e.land((a + b) * 0.5, 77.).pt(0., 0., 0.);
        draw_tank_farm(s, x, y, z, e.seed);
    }
    if e.district == District::Rail && e.side == Side::North && b - a > 52. {
        let [x, y, z] = e.land((a + b) * 0.5, 63.).pt(0., 0., 0.);
        draw_power_pylon(s, x, y, z, e.yaw);
    }
    if !e.woodland() && b - a > 60. {
        let [x, y, z] = e.land(a + 5., 5.).pt(0., 0., 0.);
        draw_watchtower(s, x, y, z, e.yaw);
    }
}

// Carry the tracks out of the yard, including the catenary frames,
// undercarriages and coupler gaps. Leave sky visible through the web.
pub(super) fn viaduct(s: &mut MeshStream, e: &Edge) {
    let f = e.at(0., 36., 0.);
    let spans = (e.length / 26.).ceil() as i32;
    for i in -spans / 2 - 1..=spans / 2 + 1 {
        let section = f.local(26. * i as f32, 0., 0., 0., DISTANT);
        section.box3(s, -13., -2., 0., 2.24, 15., 5.8, SMOKE, 55.);
        section.box3(s, -13., 11.64, 0., 4.24, 1.36, 7.5, ZINC, 55.);
        section.box3(s, 0., 13., 0., 26., 1.13, 7., SLATE, 3.);
        let face = section.local(0., 13.5, 3.53, 0., DISTANT);
        face.box3(s, 0., 3.24, 0., 26., 0.34, 0.43, IRON, 3.);
        for k in 0..8 {
            let x = k as f32 * 3.25 - 13.;
            let d = if k % 2 == 0 { 0. } else { 3.4 };
            bar(s, face, [x, d], [x + 3.25, 3.4 - d], 0.29, 0.4, OXIDE);
        }
        section.box3(s, -13., 14., -2.9, 0.31, 8., 0.41, IRON, 3.);
        section.box3(s, -13., 21., 0., 0.34, 0.36, 7.5, IRON, 3.);
        section.box3(s, 0., 20.78, 0., 26., 0.076, 0.07, TAR, 3.);
        if (-3..=1).contains(&i) {
            let car = section.local(0., 14.1, 0., 0., DISTANT);
            car.box3(s, 0., 0., 0., 24., 0.96, 3., INK, 3.);
            car.box3(s, 0., 0.96, 0., 25.3, 3.92, 3.22, BRINE, 3.);
            car.box3(s, 0., 4.88, 0., 25.54, 0.52, 3.27, ZINC, 13.);
            for k in -5..=5 {
                car.box3(
                    s,
                    k as f32 * 2.1,
                    3.04,
                    1.63,
                    1.56,
                    1.21,
                    0.06,
                    if k % 4 == 1 { INK } else { GOLD },
                    if k % 4 == 1 { 3. } else { 74. },
                );
            }
        }
    }
}
