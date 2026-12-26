//! Common shop kit. The stands and lower frames are solid. Details above
//! them never leave invisible holes in a main road or service passage.
use super::*;
use halls::Bay;

// Pressboard export cases. 7-61 is the same lot seen at the kiln, in the
// sliding-door van and on receipt in the military optical test room.
pub(super) fn case(s: &mut MeshStream, f: Frame, w: f32, h: f32, d: f32, stencil: bool) {
    f.box3(
        s,
        0.,
        0.,
        0.,
        w,
        h,
        d,
        if stencil { SAND } else { [0.491, 0.367, 0.237] },
        PINE,
    );
    if s.recording() {
        return;
    }
    for side in [-1., 1.] {
        for face in [-1., 1.] {
            f.box3(
                s,
                side * (w * 0.5 - 0.109),
                0.103,
                face * d * 0.5,
                0.165,
                h - 0.206,
                0.062,
                SAND,
                PINE,
            );
            f.box3(
                s,
                0.,
                if side > 0. { h - 0.146 } else { 0.017 },
                face * d * 0.5,
                w - 0.042,
                0.129,
                0.094,
                SAND,
                PINE,
            );
        }
        let t = side * w * 0.309;
        f.box3(s, t, 0., 0., 0.044, h + 0.009, d + 0.145, INK, STEEL);
    }
    if stencil {
        let span = (w * 0.5).min(h * 1.29);
        print(
            s,
            f,
            83,
            0.,
            (h - span * 0.5) * 0.5,
            d * 0.5 + 0.014,
            span,
            span * 0.5,
            false,
        );
    }
}
pub(super) fn pallet(s: &mut MeshStream, f: Frame, rows: i32) {
    let h = rows as f32 * 0.879 + 0.128;
    if s.recording() {
        f.box3(s, 0., 0., 0., 2.46, h, 1.53, SAND, PINE);
        return;
    }
    for i in [-1., 0., 1.] {
        f.box3(s, i * 0.987, 0., 0., 0.193, 0.13, 1.59, RUST, PINE)
    }
    for i in 0..rows {
        f.box3(
            s,
            0.,
            0.115 + i as f32 * 0.879,
            0.,
            2.5,
            0.074,
            1.576,
            SAND,
            PINE,
        );
        for side in [-1., 1.] {
            case(
                s,
                offset(f, 0.612 * side, 0.19 + i as f32 * 0.879, 0., 0.),
                1.18,
                0.799,
                1.46,
                i == rows - 1 && side > 0.,
            );
        }
    }
}
pub(super) fn bins(s: &mut MeshStream, f: Frame, n: i32, c: Colour) {
    for i in 0..n {
        let g = offset(f, (i as f32 - (n - 1) as f32 * 0.5) * 0.857, 0., 0., 0.);
        drum(
            s,
            g,
            0.,
            0.,
            0.,
            0.381,
            1.134,
            if i % 3 == 2 { OXIDE } else { c },
            STEEL,
        );
        if !s.recording() {
            for y in [0.02, 0.387, 0.81, 1.1] {
                drum(s, g, 0., y, 0., 0.399, 0.032, BLUED, STEEL)
            }
            g.box3(s, 0., 0.464, 0.358, 0.239, 0.246, 0.046, CHALK, STEEL);
            g.box3(s, 0., 0.489, 0.385, 0.191, 0.085, 0.013, VERMILION, STEEL);
            drum(s, g, 0.19, 1.131, 0., 0.058, 0.027, INK, STEEL);
        }
    }
}
// A pair of strapped sheet rolls facing the travel lane, chocked on a sled.
pub(super) fn coil(s: &mut MeshStream, f: Frame, r: f32, colour: Colour) {
    if s.recording() {
        f.box3(s, 0., 0., 0., 1.91 * r, 2.04 * r, 1.5 * r, IRON, STEEL);
        return;
    }
    for side in [-1., 1.] {
        f.box3(
            s,
            side * 0.573 * r,
            0.,
            0.,
            0.327 * r,
            0.313 * r,
            1.58 * r,
            RUST,
            PINE,
        );
    }
    let h = r * 1.059;
    let p = |i: i32, v: f32, z: f32| {
        let (sn, cs) = (i as f32 * std::f32::consts::TAU / 16.).sin_cos();
        f.pt(cs * r * v, h + sn * r * v, z * r)
    };
    for i in 0..16 {
        let j = i + 1;
        s.quad(
            p(i, 1., -0.741),
            p(j, 1., -0.741),
            p(j, 1., 0.741),
            p(i, 1., 0.741),
            colour,
            STEEL,
            1.,
            None,
        );
        s.quad(
            p(j, 0.218, -0.741),
            p(i, 0.218, -0.741),
            p(i, 0.218, 0.741),
            p(j, 0.218, 0.741),
            INK,
            STEEL,
            1.,
            None,
        );
        for side in [-1., 1.] {
            let z = 0.741 * side;
            for (a, b, c) in [
                (0.218, 0.321, BLUED),
                (0.321, 0.907, colour),
                (0.907, 0.944, IRON),
                (0.944, 1., colour),
            ] {
                let [k, l] = if side > 0. { [i, j] } else { [j, i] };
                s.quad(
                    p(k, a, z),
                    p(k, b, z),
                    p(l, b, z),
                    p(l, a, z),
                    c,
                    STEEL,
                    1.,
                    None,
                );
            }
            let z = 0.471 * side;
            s.quad(
                p(i, 1.006, z),
                p(j, 1.006, z),
                p(j, 1.006, z + 0.061),
                p(i, 1.006, z + 0.061),
                INK,
                STEEL,
                1.,
                None,
            );
        }
    }
}
pub(super) fn control(s: &mut MeshStream, f: Frame, id: u8, paint: Colour) {
    f.box3(s, 0., 0., 0., 2.882, 1.07, 1.311, paint, PANEL);
    f.box3(s, 0., 1.07, -0.431, 2.91, 1.086, 0.471, paint, STEEL);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 1.019, 0.091, 3.003, 0.123, 1.371, INK, STEEL);
    print(s, f, id, -0.696, 1.184, -0.187, 1.149, 0.86, true);
    for i in 0..6 {
        let x = 0.027 + 0.221 * i as f32;
        f.box3(s, x, 1.231, -0.191, 0.112, 0.6, 0.022, INK, STEEL);
        let v = 0.151 + 0.051 * ((i * 7 + id as i32) % 8) as f32;
        f.box3(
            s,
            x,
            1.239,
            -0.172,
            0.073,
            v,
            0.022,
            if i == 4 { FLAME } else { ICE },
            LAMP,
        );
        f.box3(s, x, 1.93, -0.17, 0.127, 0.086, 0.083, CHALK, STEEL);
    }
    for i in 0..9 {
        let x = -1.283 + 0.296 * i as f32;
        f.box3(s, x, 1.15, 0.277, 0.141, 0.06, 0.441, IRON, SHUTTER);
        f.box3(
            s,
            x,
            1.195,
            0.101 + 0.071 * ((4 * i + 1) % 5) as f32,
            0.151,
            0.112,
            0.129,
            if i % 4 == 0 { VERMILION } else { CHALK },
            STEEL,
        );
    }
    f.box3(s, 0., 0.058, 0., 2.94, 0.21, 1.328, BLUED, STEEL);
}
pub(super) fn locker(s: &mut MeshStream, f: Frame, w: f32, c: Colour) {
    f.box3(s, 0., 0., 0., w, 2.374, 1.042, c, PANEL);
    if s.recording() {
        return;
    }
    let n = (w / 0.739).round() as i32;
    for i in 0..n {
        let x = (i as f32 + 0.5) * w / n as f32 - w * 0.5;
        f.box3(
            s,
            x,
            0.1,
            0.542,
            w / n as f32 - 0.047,
            2.23,
            0.078,
            if i % 5 == 4 { tint(c, 0.78) } else { c },
            STEEL,
        );
        f.box3(
            s,
            x,
            1.79,
            0.589,
            w / n as f32 * 0.73,
            0.291,
            0.043,
            BLUED,
            SHUTTER,
        );
        f.box3(s, x, 1.55, 0.591, 0.28, 0.141, 0.022, SAND, STEEL);
        f.box3(s, x - 0.204, 0.961, 0.603, 0.067, 0.164, 0.049, INK, STEEL);
    }
}
pub(super) fn conveyor(s: &mut MeshStream, f: Frame, w: f32, d: f32, steel: bool) {
    let bed = if steel { OXIDE } else { COACH };
    if s.recording() {
        f.box3(s, 0., 0., 0., w, 1.15, d, bed, STEEL);
        return;
    }
    for i in 0..=(w / 3.).ceil() as i32 {
        let x = -w * 0.5 + 0.18 + (w - 0.36) * i as f32 / (w / 3.).ceil();
        for side in [-1., 1.] {
            f.box3(
                s,
                x,
                0.,
                side * (d * 0.5 - 0.179),
                0.291,
                1.05,
                0.26,
                IRON,
                STEEL,
            );
        }
    }
    f.box3(s, 0., 0.17, 0., w - 0.219, 0.644, d - 0.381, INK, PANEL);
    for side in [-1., 1.] {
        f.box3(
            s,
            0.,
            0.648,
            side * (d * 0.5 - 0.097),
            w,
            0.449,
            0.195,
            bed,
            STEEL,
        );
        f.box3(
            s,
            0.,
            1.018,
            side * (d * 0.5 - 0.1),
            w - 0.087,
            0.058,
            0.224,
            HAZARD,
            STEEL,
        );
    }
    // Bearings terminate inside the side rails. Flush end discs
    // alternated with the enamel on every roller as the eye moved.
    let spindle = d * 0.5 - 0.128;
    let rollers = (w / 0.59).floor() as i32;
    for i in 0..rollers {
        let x = -w * 0.5 + (i as f32 + 0.5) * w / rollers as f32;
        pipe(
            s,
            f,
            [x, 0.947, -spindle],
            [x, 0.947, spindle],
            0.221,
            if i % 3 == 0 { IRON } else { ALLOY },
        );
    }
}

// A bridge crane runs on the two wall girders. The cage is suspended on
// the operator's side. The hook remains above the tallest AI clearance.
pub(super) fn crane(s: &mut MeshStream, b: Bay, x: f32, load: f32, c: Colour) {
    let y = b.h - 4.06;
    let f = offset(b.f, x, y, 0., 0.);
    let r = b.b - 1.23;
    if s.recording() {
        f.box3(s, 0., 0., 0., 3.76, 1.03, 2. * r, c, STEEL);
        f.box3(s, 0., -2.89, r - 2.77, 3.27, 2.91, 2.76, c, STEEL);
        return;
    }
    for side in [-1., 1.] {
        b.f.box3(
            s,
            0.,
            y - 0.65,
            r * side,
            2. * b.a,
            0.626,
            0.548,
            IRON,
            STEEL,
        );
        b.f.box3(s, 0., y - 0.1, r * side, 2. * b.a, 0.134, 0.858, INK, STEEL);
        f.box3(s, side * 1.411, 0., 0., 0.735, 1.271, r * 2., c, STEEL);
        for h in [0.03, 1.203] {
            f.box3(
                s,
                side * 1.411,
                h,
                0.,
                0.976,
                0.121,
                r * 2.,
                tint(c, 0.781),
                STEEL,
            )
        }
        for i in -(r as i32 / 2)..=r as i32 / 2 {
            f.box3(
                s,
                side * 1.8,
                0.,
                2. * i as f32,
                0.194,
                1.31,
                0.126,
                OXIDE,
                STEEL,
            );
        }
        for j in [-1., 1.] {
            bar(
                s,
                f,
                [side * 0.815, 0.52, load + j * 0.379],
                [side * 0.57, -3.81, load + j * 0.281],
                0.048,
                INK,
            );
        }
    }
    f.box3(s, 0., 1.37, load, 4.178, 0.991, 3.617, BLUED, PANEL);
    f.box3(s, 0., -4.08, load, 1.582, 0.86, 1.027, HAZARD, STEEL);
    stripe(s, offset(f, 0., -4.02, load + 0.518, 0.), 1.47, 0.73);
    for (p, q) in [
        ([0., -4.04], [-0.24, -4.79]),
        ([-0.24, -4.79], [0.09, -5.066]),
        ([0.09, -5.066], [0.413, -4.74]),
    ] {
        bar(s, f, [p[0], p[1], load], [q[0], q[1], load], 0.182, INK);
    }
    let cab = offset(f, 0., -2.79, r - 2.728, 0.);
    cab.box3(s, 0., 0., 0., 3.21, 2.824, 2.72, c, STEEL);
    cab.box3(s, 0., 0.738, 0., 3.251, 1.617, 2.79, BLUE, WIRED);
    for i in [-1., 1.] {
        for j in [-1., 0., 1.] {
            cab.box3(
                s,
                1.624 * i,
                0.679,
                j * 1.358,
                0.117,
                1.758,
                0.101,
                INK,
                STEEL,
            );
        }
        batten(
            s,
            offset(cab, 0., 0.372, 1.412 * i, if i > 0. { 0. } else { SOUTH }),
            1.94,
            HOT,
        );
    }
}
