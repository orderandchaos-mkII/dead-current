//! Work above the rolling doors. The frontage faces local +Z. All the plant
//! sits on the outside of the columns, clear of both the yard and the cranes.
//! This only runs when emitting art. The continuous walls carry collision.
use super::{halls::Bay, *};

// Pressed steel weather blades. Use a folded section here so the black gaps
// stay visible when looking up from the foot of the building.
pub(super) fn intake(s: &mut MeshStream, f: Frame, w: f32, h: f32, c: Colour) {
    f.box3(s, 0., 0., 0.32, w, h, 0.84, INK, SHUTTER);
    let blades = (h / 0.29).round().max(3.);
    for i in 0..blades as i32 {
        let y = (i as f32 + 0.57) * h / blades;
        let x = w * 0.49;
        let a = |x| f.pt(x, y + 0.068, 0.711);
        let b = |x| f.pt(x, y - 0.046, 0.997);
        let d = |x| f.pt(x, y - 0.111, 0.997);
        s.quad(a(-x), b(-x), b(x), a(x), c, STEEL, 1., None);
        s.quad(b(-x), d(-x), d(x), b(x), tint(c, 0.68), STEEL, 1., None);
    }
    let n = (w / 1.87).ceil() as i32;
    for i in 0..=n {
        let x = (w - 0.08) * (i as f32 / n as f32 - 0.5);
        f.box3(s, x, -0.026, 0.852, 0.122, h + 0.061, 0.364, BLUED, STEEL);
    }
    f.box3(s, 0., h - 0.044, 0.655, w + 0.261, 0.133, 1.05, IRON, STEEL);
}

// A side-lit ribbon of reinforced glass. Blank replacement panels mark
// repairs. A head flashing and drip sill give the thin sheet a real shadow.
fn glazing(s: &mut MeshStream, f: Frame, w: f32, h: f32, seed: usize, c: Colour) {
    let n = (w / 1.78).round().max(3.) as usize;
    let pane = (w - 0.13) / n as f32;
    f.box3(s, 0., -0.077, 0.35, w + 0.19, h + 0.15, 0.656, INK, PANEL);
    for j in 0..n {
        let x = (j as f32 + 0.5 - n as f32 * 0.5) * pane;
        let k = crate::wfc_solver::hash_int((47 * seed + j) as i32);
        let m = if k % 13 == 1 { PANEL } else { WIRED };
        let col = if m == PANEL {
            tint(IRON, 1.3)
        } else if k % 8 < 2 {
            tint(c, 0.59)
        } else if k % 8 == 3 {
            tint(COACH, 0.73)
        } else {
            tint(BLUED, 0.74 + (k % 4) as f32 * 0.26)
        };
        f.decal(s, x, 0.02, 0.716, pane - 0.078, h - 0.046, col, m);
        if j % 3 == 2 && j + 1 != n {
            f.box3(
                s,
                x + pane * 0.5,
                -0.015,
                0.734,
                0.136,
                h + 0.023,
                0.235,
                IRON,
                STEEL,
            );
        }
    }
    f.box3(
        s,
        0.,
        h * 0.703,
        0.709,
        w + 0.038,
        0.088,
        0.149,
        BLUED,
        STEEL,
    );
    f.box3(s, 0., -0.138, 0.599, w + 0.318, 0.154, 0.884, IRON, STEEL);
    f.box3(
        s,
        0.,
        h - 0.073,
        0.627,
        w + 0.46,
        0.113,
        1.156,
        ALLOY,
        STEEL,
    );
}

// The yard controller needs to see the lorry coming in at an oblique angle.
// Windows wrap both returns. Old blinds cover the screens at the desk end.
fn control(s: &mut MeshStream, f: Frame, w: f32, b: Bay) {
    f.box3(s, 0., 0., 1.35, w, 3.17, 2.674, BLUED, PANEL);
    f.box3(
        s,
        0.,
        0.038,
        1.422,
        w + 0.103,
        0.735,
        2.839,
        tint(b.paint, 1.36),
        FLUTE,
    );
    f.box3(s, 0., 2.947, 1.69, w + 0.54, 0.355, 3.34, IRON, TREAD);
    f.box3(s, 0., 3.215, 1.48, w + 0.66, 0.13, 3.938, ALLOY, STEEL);
    f.box3(s, 0., 0.769, 2.817, w + 0.34, 0.12, 0.455, INK, STEEL);
    let panes = (w / 1.27).round() as usize;
    let pitch = (w - 0.42) / panes as f32;
    for i in 0..panes {
        let x = ((i as f32 + 0.5) - panes as f32 * 0.5) * pitch;
        let cold = i < 2 || i == panes - 1;
        let col = if cold {
            tint(COACH, 0.75)
        } else if (i + b.index) % 5 < 2 {
            tint(ICE, 0.6)
        } else {
            tint(BLUE, 1.42)
        };
        f.decal(s, x, 0.871, 2.724, pitch - 0.093, 2.057, col, WIRED);
        if i + 1 < panes {
            f.box3(
                s,
                x + pitch * 0.5,
                0.835,
                2.747,
                0.081,
                2.16,
                0.184,
                INK,
                STEEL,
            );
        }
        if cold {
            for j in 0..(if i == 0 { 7 } else { 4 }) {
                f.box3(
                    s,
                    x,
                    2.705 - j as f32 * 0.208,
                    2.754,
                    pitch - 0.125,
                    0.125,
                    0.111,
                    IRON,
                    STEEL,
                );
            }
        } else if i % 4 == 2 {
            f.decal(
                s,
                x,
                2.565,
                2.763,
                pitch * 0.873,
                0.124,
                tint(ICE, 0.767),
                LAMP,
            );
        }
    }
    f.box3(s, 0., 2.301, 2.72, w + 0.064, 0.073, 0.115, INK, STEEL);
    for side in [-1., 1.] {
        let end = offset(f, side * w * 0.5, 0., 1.607, side * EAST);
        for x in [-0.487, 0.487] {
            end.decal(s, x, 0.873, 0.042, 0.845, 2.043, COACH, WIRED);
        }
        let x = side * w * 0.372;
        bar(s, f, [x, -1.759, 0.229], [x, 0.197, 2.677], 0.221, BLUED);
        f.box3(s, x, -0.061, 1.599, 0.363, 0.22, 2.81, IRON, STEEL);
    }
}

// Cantilevered inspection walk. The rail terminates at each end wall.
// The only ladder connects two maintenance levels, well clear of a player.
fn walk(s: &mut MeshStream, f: Frame, w: f32, c: Colour) {
    let n = (w / 3.1).ceil() as i32;
    f.box3(s, 0., -0.187, 1.209, w, 0.217, 2.373, BLUED, TREAD);
    f.box3(s, 0., -0.243, 2.37, w + 0.07, 0.413, 0.179, IRON, STEEL);
    for i in 0..=n {
        let x = (i as f32 / n as f32 - 0.5) * (w - 0.119);
        if i % 2 == 0 || i == n {
            bar(s, f, [x, -1.533, 0.221], [x, -0.078, 2.339], 0.128, RUST);
            f.box3(s, x, -0.281, 1.361, 0.172, 0.16, 2.371, IRON, STEEL);
        }
        f.box3(s, x, -0.114, 2.354, 0.096, 1.25, 0.116, BLUED, STEEL);
    }
    for y in [0.495, 1.052] {
        f.box3(s, 0., y, 2.408, w + 0.059, 0.096, 0.122, c, STEEL);
        for side in [-1., 1.] {
            f.box3(
                s,
                side * w * 0.5,
                y - 0.021,
                1.365,
                0.104,
                0.135,
                2.159,
                IRON,
                STEEL,
            );
        }
    }
}

fn ladder(s: &mut MeshStream, f: Frame, h: f32) {
    for side in [-1., 1.] {
        f.box3(
            s,
            side * 0.437,
            0.,
            1.544,
            0.083,
            h + 0.977,
            0.123,
            IRON,
            STEEL,
        );
    }
    for i in 0..(h / 0.333) as i32 {
        f.box3(
            s,
            0.,
            i as f32 * 0.333 + 0.231,
            1.485,
            0.922,
            0.069,
            0.089,
            ALLOY,
            STEEL,
        );
    }
    let pt = |i, y| {
        let (sn, cs) = (i as f32 / 6. * SOUTH).sin_cos();
        [cs * 0.561, y, 1.544 + sn * 0.664]
    };
    for i in 0..6 {
        for y in [1.94, h - 0.54, h + 0.925] {
            bar(s, f, pt(i, y), pt(i + 1, y), 0.042, IRON);
        }
        if i % 2 == 1 {
            f.box3(
                s,
                pt(i, 0.)[0],
                1.897,
                pt(i, 0.)[2],
                0.039,
                h - 0.956,
                0.065,
                OXIDE,
                STEEL,
            );
        }
    }
}

// Dust offtake. A swept quarter bend keeps the mouth connected to the stack,
// even in silhouette from directly below. Ring seams hide the expansion joint.
fn flue(s: &mut MeshStream, f: Frame, r: f32, rise: f32, c: Colour) {
    let bend = 1.33 * r;
    let arm = 0.79;
    let z = arm + bend;
    let ring = |step: i32, i: i32| {
        let (sn, cs) = ((i % 10) as f32 * SOUTH / 5.).sin_cos();
        let (sin, cos) = (step.clamp(0, 4) as f32 * EAST / 4.).sin_cos();
        let y = if step == 5 { rise } else { bend * (1. - cos) };
        let d = if step == -1 { 0.057 } else { arm + bend * sin };
        f.pt(r * cs, y + sn * r * cos, d - sn * r * sin)
    };
    for j in -1..5 {
        for i in 0..10 {
            s.quad(
                ring(j, i),
                ring(j, i + 1),
                ring(j + 1, i + 1),
                ring(j + 1, i),
                c,
                STEEL,
                1.,
                None,
            );
        }
    }
    f.box3(
        s,
        0.,
        -r - 0.177,
        0.364,
        r * 2. + 0.37,
        r * 2. + 0.332,
        0.713,
        IRON,
        PANEL,
    );
    for y in [bend + 0.19, rise * 0.58, rise - 0.306] {
        drum(s, f, 0., y, z, r + 0.096, 0.179, BLUED, STEEL);
    }
    drum(s, f, 0., rise - 0.135, z, r * 0.98, 0.316, INK, STEEL);
    f.cyl(
        s,
        0.,
        rise + 0.151,
        z,
        r * 1.28,
        0.223,
        IRON,
        STEEL,
        10,
        r * 0.42,
        1.,
    );
    let n = (rise / 3.85).ceil() as i32;
    for i in 1..n {
        let y = rise * i as f32 / n as f32;
        f.box3(s, 0., y, z * 0.5, 0.249, 0.215, z + 0.074, BLUED, STEEL);
        bar(
            s,
            f,
            [0., y - 1.127, 0.139],
            [0., y + 0.115, z - 0.211],
            0.091,
            IRON,
        );
    }
}

// The green chain feeds chips to a separator. The cone drops straight
// through the screen into the reclaim duct, with a smaller filtered outlet.
fn cyclone(s: &mut MeshStream, f: Frame) {
    let z = 2.023;
    pipe(s, f, [0., 0.51, 0.112], [0., 0.51, z], 0.393, COACH);
    f.cyl(s, 0., 0.301, z, 0.341, 2.447, ALLOY, STEEL, 12, 1.17, 1.);
    drum(s, f, 0., 2.709, z, 1.171, 3.45, CEMENT, PANEL);
    for y in [2.692, 4.23, 5.855] {
        drum(s, f, 0., y, z, 1.293, 0.186, BLUED, STEEL);
    }
    f.cyl(s, 0., 6.119, z, 1.174, 0.57, ALLOY, STEEL, 12, 0.461, 1.);
    drum(s, f, 0., 6.633, z, 0.461, 1.153, IRON, STEEL);
    pipe(s, f, [-4.617, 5.357, z], [-0.371, 5.357, z], 0.456, GREEN);
    pipe(
        s,
        f,
        [-4.517, 5.357, 0.057],
        [-4.517, 5.357, z],
        0.448,
        GREEN,
    );
    for side in [-1., 1.] {
        bar(
            s,
            f,
            [side * 1.106, 0.31, 0.163],
            [side * 1.106, 2.571, z + 0.711],
            0.166,
            RUST,
        );
    }
    f.box3(s, 0., 2.454, z - 0.384, 2.787, 0.18, 2.803, GREEN, TREAD);
}

pub(super) fn end(s: &mut MeshStream, b: Bay, f: Frame, sign: f32) {
    let west = sign < 0.;
    let seed = b.index * 2 + usize::from(west);
    let mark = SECTORS[b.sector as usize];
    let narrow = b.b < 15.;
    if b.index == 2 && west {
        control(s, offset(f, -0.25, 10.59, 0., 0.), 12.64, b);
        // Separate steel levels to either side of the weigh office.
        walk(s, offset(f, -13.66, 10.218, 0., 0.), 14.084, ALLOY);
        walk(s, offset(f, -13.69, 16.15, 0., 0.), 14.013, OXIDE);
        ladder(s, offset(f, -8.13, 10.218, 0., 0.), 5.932);
        intake(s, offset(f, -15., 10.651, 0., 0.), 9.56, 4.22, CEMENT);
        for i in 0..2 {
            let x = 10.85 + 4.587 * i as f32;
            flue(
                s,
                offset(f, x, 8.275, 0., 0.),
                if i == 0 { 1.373 } else { 0.87 },
                if i == 0 { 19.19 } else { 16.926 },
                if i == 0 { IRON } else { RUST },
            );
        }
        flue(s, offset(f, -23.56, 7.743, 0., 0.), 0.91, 13.222, COACH);
        for (x, w) in [(-13.46, 13.584), (1., 12.926), (21.86, 8.819)] {
            glazing(
                s,
                offset(f, x, 17.201, 0., 0.),
                w,
                3.626,
                seed + (x + 21.) as usize,
                ICE,
            );
        }
        intake(s, offset(f, 21.69, 7.144, 0., 0.), 7.81, 2.804, IRON);
        for y in [14.348, 15.11] {
            pipe(s, f, [-24.63, y, 0.883], [24.86, y, 0.883], 0.184, IRON);
        }
        return;
    }
    let section = (b.b - (0.5 * b.end_width() + 2.38)).max(2.917);
    let middle = b.b - section * 0.5 - 0.875;
    for dir in [-1., 1.] {
        let flank = offset(f, dir * middle, 6.783, 0., 0.);
        if b.index == 0 && dir == 1. {
            cyclone(s, flank);
        } else if dir * sign > 0. && matches!(b.index, 2..=6 | 10 | 11 | 13) {
            let radius = if b.index == 13 { 0.41 } else { 0.827 };
            flue(
                s,
                flank,
                radius,
                b.h - 5.14,
                if b.index == 11 { ALLOY } else { IRON },
            );
            if section > 8. {
                let x = if dir < 0. { -2.422 } else { 2.422 };
                flue(s, offset(flank, x, 0.71, 0., 0.), 0.454, b.h - 6.67, RUST);
            }
        } else if (dir == 1.) == (seed % 3 == 0) || b.index == 12 {
            intake(s, flank, section * 0.849, (b.h - 7.62).min(3.1), IRON);
        } else {
            glazing(
                s,
                flank,
                section * 0.919,
                (b.h - 7.58).min(3.61),
                seed,
                b.light,
            );
        }
    }
    if b.h > 14. {
        let y = (b.h - 7.101).clamp(10.31, 13.89);
        if b.h > 16. && (west || b.index == 3) {
            control(
                s,
                offset(f, 0., y + 0.352, 0., 0.),
                (b.b * 0.639).min(11.17),
                b,
            );
        } else {
            let w = b.b * 0.865;
            intake(
                s,
                offset(f, 0., y, 0., 0.),
                w * 0.851,
                (b.h - y - 2.931).min(3.631),
                CEMENT,
            );
            walk(s, offset(f, 0., y - 0.491, 0., 0.), w, mark);
        }
    } else if !narrow && b.h > 11. && matches!(b.index, 5 | 8 | 9) {
        intake(s, offset(f, 0., 9.382, 0., 0.), 8.344, b.h - 10.104, IRON);
    }
}

// Group by equipment bay instead of mirroring both sides or lighting every
// window. The high runs remain legible above containers and parked lorries.
pub(super) fn side(s: &mut MeshStream, b: Bay, f: Frame, sign: f32) {
    if s.recording() {
        return;
    }
    let seed = b.index * 11 + if sign > 0. { 8 } else { 3 };
    let n = ((b.a * 2.) / 16.).round().max(3.) as usize;
    let bay = (b.a * 2. - 1.423) / n as f32;
    let y = 5.85 + (b.h - 5.85) * 0.52;
    let h = b.h - y;
    let hot = matches!(b.index, 2..=4);
    let paint = if matches!(b.index, 11..=13) {
        CEMENT
    } else {
        IRON
    };
    for i in 0..n {
        let x = (i as f32 + 0.5 - n as f32 * 0.5) * bay;
        let k = i + seed;
        let bay_f = offset(f, x, 0., 0., 0.);
        if b.index == 0 && i == if sign > 0. { 1 } else { n - 2 } {
            cyclone(s, offset(bay_f, 0., 6.794, 0., 0.));
        } else if k % 5 == 1 && matches!(b.index, 2..=7 | 10 | 11) {
            let r = if hot { 1.137 } else { 0.688 };
            let y0 = 6.729 + r;
            let x0 = -bay * 0.241;
            for j in 0..2 {
                let u = x0 + j as f32 * r * 2.773;
                flue(
                    s,
                    offset(bay_f, u, y0, 0., 0.),
                    r,
                    b.h - y0 + 1.98 - j as f32 * 1.029,
                    if j == 0 { IRON } else { b.paint },
                );
            }
            intake(
                s,
                offset(bay_f, bay * 0.284, y0, 0., 0.),
                bay * 0.23,
                (b.h - y0 - 0.66).min(3.43),
                CEMENT,
            );
        } else if (hot || b.index == 10) && k % 4 == 0 {
            let height = y + 0.846;
            walk(
                s,
                offset(bay_f, 0., height - 0.487, 0., 0.),
                bay - 0.538,
                ALLOY,
            );
            intake(
                s,
                offset(bay_f, 0., height, 0., 0.),
                bay - 2.225,
                (h - 1.49).min(4.328),
                paint,
            );
        } else if k % 3 == 1 && h > 2. {
            intake(
                s,
                offset(bay_f, -0.099 * bay, y + 0.286, 0., 0.),
                bay * 0.658,
                h * 0.678,
                paint,
            );
        } else if h > 2.18 {
            glazing(
                s,
                offset(bay_f, 0., y + 0.544, 0., 0.),
                bay - 0.833,
                (h - 1.103).min(5.436),
                k,
                b.light,
            );
        } else {
            // Narrow pressed vents above the test gallery and changing rooms.
            intake(
                s,
                offset(
                    bay_f,
                    if i % 2 == 0 { 1.397 } else { -1.478 },
                    y + 0.179,
                    0.,
                    0.,
                ),
                bay * 0.383,
                h - 0.522,
                BLUED,
            );
        }
        if k % 5 != 1 && hot && k % 3 == 2 {
            let r = bay * 0.417;
            let low = 6.239;
            for dir in [-1., 1.] {
                bar(
                    s,
                    bay_f,
                    [-dir * r, low, 0.705],
                    [dir * r, y - 0.219, 0.775],
                    0.173,
                    BLUED,
                );
            }
        }
    }
}
