//! The last inhabited metres of the Highcross towers. Thin attached work
//! belongs on the existing solid walls. Keep the routes and the pillars clear.
use super::*;
use crate::landmarks::disc;
use crate::mesh_builder::aftermath::newsprint;

// Old adhesive and scraps trapped under the current notice. Coordinates
// describe the outside corners of a torn strip of paper, bent away from the
// wall at its free end. The original print retains its four UV corners.
fn peel(s: &mut MeshStream, f: Frame, x: f32, y: f32, w: f32, h: f32, c: Dye) {
    let p = |x, y, z| f.pt(x, y, z);
    let a = p(x, y + h, 0.);
    let b = p(x + w, y + h * 0.96, 0.);
    let m = p(x + w * 0.61, y + h * 0.414, 0.019);
    s.tri(a, p(x + w * 0.05, y + h * 0.16, 0.013), m, c, 0., 1., None);
    s.tri(a, m, b, c, 0., 1., None);
    s.tri(
        m,
        p(x + w * 0.973, y, 0.058),
        b,
        tint(c, 0.792),
        0.,
        1.,
        None,
    );
}

fn pasted(s: &mut MeshStream, f: Frame, main: u8, key: usize) {
    let buff = [0.606, 0.57, 0.467];
    let small = if main == 29 {
        28
    } else if key % 3 == 0 {
        24
    } else {
        31
    };
    let scuff = run(f, 0., 0., 0.023, 0.);
    peel(s, scuff, -0.635, 0.051, 0.584, 0.821, buff);
    peel(s, scuff, 0.172, 0.268, 0.693, 0.732, TEAL);
    f.decal(s, -0.246, 0.117, 0.032, 0.682, 0.986, buff, 0.);
    print(s, f, main, -0.224, 0.204, 0.057, 0.634, 0.886, false);
    print(s, f, small, 0.319, 0.116, 0.074, 0.438, 0.613, false);
    peel(
        s,
        run(f, 0., 0., 0.087, 0.),
        -0.543,
        0.156,
        0.235,
        0.309,
        CHALK,
    );
    let tear = run(f, 0., 0., 0.081, 0.);
    peel(s, tear, 0.173, 0.684, 0.337, 0.162, buff);
    for i in 0..6 {
        if (key + 3 * i) % 7 < 2 {
            continue;
        }
        let x = 0.128 + i as f32 * 0.059;
        let h = 0.081 + 0.012 * ((i + key) % 4) as f32;
        f.decal(s, x, 0.131 - h, 0.086, 0.047, h, buff, 0.);
    }
}

// Vary the end vents by use. New slats are lighter, others have dented or
// fallen into the opening. The cast hood only projects above a runner's head.
fn air(s: &mut MeshStream, f: Frame, w: f32, key: usize) {
    let h = if key % 3 == 1 { 0.771 } else { 1.206 };
    f.box3(s, 0., 0., 0.026, w, h, 0.141, INK, 115.);
    let n = (h / 0.154) as usize;
    for j in 0..n {
        if (j + key) % 31 == 0 {
            continue;
        }
        let y = (j as f32 + 0.674) * h / n as f32;
        let a = f.pt(-0.487 * w, y - 0.051, 0.166);
        let b = f.pt(0.487 * w, y - 0.051, 0.166);
        let z = if j == 1 && key % 5 == 0 { 0.144 } else { 0.084 };
        s.quad(
            a,
            b,
            f.pt(0.487 * w, y + 0.057, z),
            f.pt(-0.487 * w, y + 0.057, 0.084),
            if (j + 3 * key) % 29 == 2 { RIM } else { STEEL },
            3.,
            1.,
            None,
        );
    }
    let count = (w / 2.147).ceil() as i32;
    for j in 0..=count {
        let x = (w - 0.047) * (j as f32 / count as f32 - 0.5);
        f.box3(s, x, -0.021, 0.142, 0.081, h + 0.075, 0.125, STEEL, 3.);
    }
    f.box3(
        s,
        0.,
        h - 0.029,
        0.196,
        w + 0.25,
        0.105,
        0.532,
        CEMENT,
        113.,
    );
    f.box3(s, 0., h + 0.034, 0.433, w + 0.298, 0.049, 0.137, RIM, 3.);
}

fn relay(s: &mut MeshStream, f: Frame, h: f32, key: usize) {
    let y = 1.213 + (key % 3) as f32 * 0.141;
    let paint = if key % 2 == 0 { STEEL } else { TEAL };
    for i in [-1., 1.] {
        let x = 0.218 * i;
        f.box3(s, x, 0.094, 0.044, 0.049, h - 0.315, 0.073, STEEL, 3.);
        f.box3(s, x, y - 0.185, 0.082, 0.096, 0.254, 0.093, INK, 3.);
    }
    f.box3(s, 0., y, 0.027, 0.773, 0.947, 0.151, paint, 115.);
    f.box3(s, 0.074, y + 0.033, 0.098, 0.458, 0.854, 0.061, STEEL, 3.);
    f.decal(s, 0.068, y + 0.506, 0.153, 0.302, 0.263, INK, 0.);
    if key % 4 == 1 {
        disc(
            s,
            run(f, 0.071, y + 0.633, 0.163, 0.),
            0.089,
            0.031,
            CHALK,
            0.,
            8,
        );
    } else {
        for j in 0..4 {
            f.decal(
                s,
                -0.022 + j as f32 * 0.064,
                y + 0.602,
                0.168,
                0.043,
                0.071,
                CHALK,
                0.,
            );
        }
    }
    f.decal(
        s,
        0.061,
        y + 0.214,
        0.157,
        0.313,
        0.097,
        if key % 5 == 0 { ACID } else { OCHRE },
        0.,
    );
    if key % 4 == 3 {
        let open = run(f, -0.329, y + 0.044, 0.135, -0.149);
        open.box3(
            s,
            0.276,
            0.,
            0.,
            0.562,
            0.831,
            0.049,
            tint(TEAL, 1.358),
            115.,
        );
    }
}

fn post(s: &mut MeshStream, f: Frame, key: usize) {
    f.box3(s, 0., 0.826, 0.036, 1.975, 1.19, 0.116, INK, 115.);
    for row in 0..4 {
        for i in 0..5 {
            let col = if (key + row * 3 + i) % 11 == 1 {
                TEAL
            } else {
                tint(RIM, 0.726)
            };
            let x = (i as f32 - 2.) * 0.381;
            let y = 0.859 + row as f32 * 0.282;
            let left_open = (key + row * 5 + i) % 19 == 0;
            if left_open {
                peel(
                    s,
                    run(f, x, y, 0.157, 0.),
                    -0.138,
                    0.015,
                    0.254,
                    0.127,
                    CHALK,
                );
                continue;
            }
            f.decal(s, x, y, 0.109, 0.353, 0.253, col, 3.);
            f.decal(s, x, y + 0.172, 0.128, 0.267, 0.035, INK, 0.);
            if (key + row * 5 + i) % 4 != 1 {
                f.decal(s, x - 0.057, y + 0.058, 0.127, 0.122, 0.059, CHALK, 0.);
            }
        }
    }
    f.box3(s, 0., 2.001, 0.058, 2.103, 0.077, 0.197, RIM, 3.);
    plate(s, run(f, 0., 2.124, 0.053, 0.), 44, 0.668, 0.324, false);
}

// Alternate post, live plant and boarded up ticket windows. A fixed grouping
// per section leaves quiet places between the more legible incidents.
pub(super) fn service(
    s: &mut MeshStream,
    f: Frame,
    span: f32,
    h: f32,
    skin: u8,
    seed: usize,
    front: bool,
) {
    if span < 3.43 {
        return;
    }
    let homes = skin == 120;
    let plant = matches!(skin, 123 | 125);
    let n = (span / 17.5).ceil() as usize;
    let width = span / n as f32;
    for i in 0..n {
        let k = crate::wfc_solver::hash_int((seed * 13 + i) as i32) as usize;
        let x = width * (i as f32 + 0.5 - n as f32 * 0.5);
        let wall = run(f, x, 0., 0., 0.);
        let dir = if k % 2 == 1 { -1. } else { 1. };
        let off = dir * width * 0.193;
        if homes && front && width > 6. {
            post(s, run(wall, off, 0., 0., 0.), k);
            pasted(s, run(wall, -off, 1.05, 0., 0.), 29, k);
        } else if width > 6. && !plant && k % 4 == 2 {
            // A dark side window, with the blind and one replaced pane.
            let w = (width * 0.507).min(5.21);
            wall.box3(s, off, 1.21, 0.021, w, 1.666, 0.122, INK, 115.);
            let dx = (w - 0.134) / 4.;
            for j in 0..4 {
                let u = off + (j as f32 - 1.5) * dx;
                let pane = if (j + k) % 7 == 1 {
                    tint(TEAL, 1.477)
                } else {
                    STEEL
                };
                wall.decal(s, u, 1.303, 0.112, dx - 0.081, 1.478, pane, 119.);
            }
            let blind = if k % 3 == 0 { 0.317 } else { 0.813 };
            wall.box3(
                s,
                off,
                2.831 - blind,
                0.127,
                w - 0.065,
                blind,
                0.043,
                tint(STEEL, 1.354),
                115.,
            );
            wall.box3(s, off, 1.178, 0.041, w + 0.31, 0.13, 0.223, RIM, 113.);
            pasted(
                s,
                run(wall, -off, 1.247, 0., 0.),
                if homes { 29 } else { 28 },
                k,
            );
        } else {
            let w = if width < 6. {
                width * 0.49
            } else {
                (width * 0.463).min(5.647)
            };
            let y = if k % 3 == 1 {
                2.339
            } else {
                (h - 2.271).clamp(2.219, 3.218)
            };
            let centre = if width < 6. { 0.01 } else { off };
            air(s, run(wall, centre, y, 0., 0.), w, k);
            if width >= 5.72 && (plant || k % 5 != 1) {
                relay(s, run(wall, -off, 0., 0., 0.), h, k);
            }
            if width > 9. && k % 3 == 0 {
                let id = if plant {
                    30
                } else if homes {
                    29
                } else {
                    31
                };
                pasted(s, run(wall, -dir * width * 0.366, 0.853, 0., 0.), id, k);
            }
        }
        if width > 7. && k % 3 != 0 {
            let u = dir * (width * 0.5 - 0.529);
            let riser = run(wall, u, 0., 0.071, 0.);
            duct(s, riser, h - 0.249, 0.056, if plant { TEAL } else { STEEL });
            if plant && width > 8. {
                let x = u - dir * 0.281;
                wall.box3(s, x, 0.136, 0.047, 0.061, h - 0.38, 0.083, RIM, 3.);
                wall.box3(
                    s,
                    u - dir * 0.144,
                    0.557,
                    0.065,
                    0.464,
                    0.306,
                    0.143,
                    STEEL,
                    115.,
                );
                if k % 4 == 0 {
                    plate(s, run(wall, -off, 0.618, 0.12, 0.), 40, 0.672, 0.325, false);
                }
            }
        }
    }
}

// A furled umbrella on the wet slats. The ribs fan away from the tie.
// Keep the crooked handle against the seat so it reads above a wet road.
fn umbrella(s: &mut MeshStream, f: Frame, c: Dye) {
    let pt = |i: usize, x: f32, r: f32| {
        let (sn, cs) = ((i % 12) as f32 * 2. * SOUTH / 12.).sin_cos();
        let r = r * if i % 2 == 0 { 1. } else { 0.68 };
        f.pt(x, 0.094 + r * cs, r * sn)
    };
    for i in 0..12 {
        let edge = |i| pt(i, 0.296 - 0.014 * (i % 3) as f32, 0.103);
        s.quad(
            pt(i, -0.293, 0.025),
            pt(i + 1, -0.293, 0.025),
            pt(i + 1, 0.143, 0.061),
            pt(i, 0.143, 0.061),
            c,
            0.,
            1.,
            None,
        );
        s.quad(
            pt(i, 0.143, 0.061),
            pt(i + 1, 0.143, 0.061),
            edge(i + 1),
            edge(i),
            c,
            0.,
            1.,
            None,
        );
        s.tri(
            edge(i),
            edge(i + 1),
            f.pt(0.231, 0.094, 0.),
            INK,
            0.,
            1.,
            None,
        );
    }
    crate::landmarks::duct(
        s,
        &[f.pt(-0.383, 0.094, 0.), f.pt(0.343, 0.094, 0.)],
        0.014,
        RIM,
    );
    crate::landmarks::duct(
        s,
        &[
            f.pt(0.329, 0.094, 0.),
            f.pt(0.461, 0.094, 0.),
            f.pt(0.503, 0.094, 0.047),
            f.pt(0.502, 0.093, 0.117),
            f.pt(0.465, 0.093, 0.156),
            f.pt(0.405, 0.093, 0.145),
        ],
        0.024,
        INK,
    );
    let wrap = run(f, 0.114, 0.094, 0., EAST);
    disc(s, wrap, 0.063, 0.043, INK, 0., 9);
    let wrap = run(f, -0.386, 0.094, 0., -EAST);
    disc(s, wrap, 0.019, 0.038, INK, 3., 6);
}

fn cup(s: &mut MeshStream, f: Frame) {
    f.cyl(s, 0., 0., 0., 0.049, 0.166, CHALK, 0., 9, 0.064, 1.);
    f.cyl(s, 0., 0.036, 0., 0.057, 0.088, RUBINE, 0., 9, 0.063, 1.);
    f.cyl(s, 0., 0.157, 0., 0.071, 0.026, INK, 0., 9, 0.065, 1.);
}

pub(super) fn waiting(s: &mut MeshStream, f: Frame, stop: u8) {
    let seat = run(f, 0., 0.505, -0.493, 0.);
    let window = run(f, 0., 0., -1.129, 0.);
    match stop {
        0 => {
            pasted(s, run(window, -1.924, 1.072, 0., 0.), 29, 6);
            newsprint(s, run(seat, 0.412, 0., 0., -0.374), RUBINE, true);
        }
        1 => {
            pasted(s, run(window, 1.753, 1.077, 0., 0.), 26, 3);
            cup(s, run(seat, -1.013, 0., 0.12, 0.));
            newsprint(s, run(seat, -1.462, 0., 0.041, 0.288), ELECTRIC, false);
        }
        2 => {
            umbrella(s, run(seat, -1.592, 0., 0.06, 0.226), TEAL);
            peel(
                s,
                run(window, 0., 0., 0.079, 0.),
                0.43,
                1.472,
                0.426,
                0.683,
                RIM,
            );
        }
        3 => {
            pasted(s, run(window, -1.924, 1.103, 0., 0.), 27, 4);
            newsprint(s, run(seat, 1.67, 0., 0.051, 0.233), INK, true);
            cup(s, run(seat, 1.127, 0., 0.134, 0.));
        }
        _ => {
            pasted(s, run(window, 1.698, 1.108, 0., 0.), 28, 8);
            newsprint(s, run(seat, -1.121, 0., 0.021, 0.267), RUBINE, true);
            umbrella(s, run(seat, 0.841, 0., 0.039, -0.311), ELECTRIC);
            cup(s, run(seat, -0.631, 0., 0.138, 0.));
        }
    }
}
