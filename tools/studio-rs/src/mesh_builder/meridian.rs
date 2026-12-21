//! The three overnight buildings of Meridian. Source paintings and their
//! original prompts live in art/districts/after-dark. Keep the collision
//! faces and fittings attached to the same solved bays in either client.
use super::{frontages::canopy, sign_letters, Frame, MeshStream};
use crate::catalogue::{palette::*, tint};
use crate::footprint::Rect;
use crate::landmarks::{
    bar,
    controls::{at, case, grille, reader, stroke, CYAN, LASER, PHOSPHOR, SHELL},
    disc, duct,
};
use crate::wfc_solver::{ExtEdge, SolvedBuilding};
use glam::vec2;
use std::f32::consts::{PI, TAU};

type Colour = [f32; 3];
const NIGHT: Colour = [0.055, 0.092, 0.144];
const HOT: Colour = [1., 0.047, 0.273];
const CASE: Colour = [0.192, 0.31, 0.346];
const WARM: Colour = [1., 0.371, 0.089];
const LIME: Colour = [0.281, 0.998, 0.663];

fn edge(e: &ExtEdge) -> Frame {
    Frame::new(e.wx, 0., e.wz, (e.dir.dx as f32).atan2(e.dir.dz as f32), 1.)
}

// Vary the extrusion on the front and rear faces to give the fin its rake.
// Quads are wound outwards even when reflecting a blade to the opposite side.
fn casting(s: &mut MeshStream, f: Frame, shape: [[f32; 3]; 4], depth: f32, col: Colour, mat: f32) {
    let mut a = shape.map(|[x, y, z]| f.pt(x, y, z));
    let mut b = shape.map(|[x, y, z]| f.pt(x, y, z - depth));
    let [[x, y, _], [u, v, _], [i, j, _], _] = shape;
    if (u - x) * (j - y) < (v - y) * (i - x) {
        a.reverse();
        b.reverse();
    }
    s.quad(a[0], a[1], a[2], a[3], col, mat, 1., None);
    s.quad(b[3], b[2], b[1], b[0], col, mat, 1., None);
    for k in 0..4 {
        let l = (k + 1) % 4;
        s.quad(
            a[k],
            b[k],
            b[l],
            a[l],
            tint(col, if k == 1 { 0.92 } else { 0.79 }),
            mat,
            1.,
            None,
        );
    }
}

// A carillon fed by a line recorder. Its two precast cheeks carry the same
// cross beam. The tubes hang from that beam and are open at the bottom.
pub(super) fn carillon(s: &mut MeshStream, f: Frame, width: f32) {
    let f = at(f, 0., 0., 0.03);
    let reach = (width * 0.405).clamp(2.63, 5.18);
    f.box3(s, 0., -0.14, 0., reach * 2. + 0.47, 0.62, 3.78, SLATE, 55.);
    for sign in [-1., 1.] {
        let peak = if sign < 0. { 9.47 } else { 8.16 };
        let p = |x: f32, height: f32| [sign * x, 0.41 + height, 1.692 - height * 0.082];
        let face = |h: f32| p(reach + (1.98 - reach) * h / peak, h);
        let inner = |h: f32| p(1.392, h);
        for n in 0..4 {
            let lo = peak * n as f32 * 0.25;
            let hi = lo + peak * 0.25 - 0.022;
            casting(
                s,
                f,
                [inner(lo), face(lo), face(hi), inner(hi)],
                2.61,
                SHELL,
                55.,
            );
            if n > 0 {
                casting(
                    s,
                    f,
                    [
                        inner(lo - 0.025),
                        face(lo - 0.025),
                        face(lo + 0.002),
                        inner(lo + 0.002),
                    ],
                    2.61,
                    IRON,
                    3.,
                );
            }
        }
        let reply = at(f, sign * 1.382, 0., 0.);
        reply.box3(s, 0., 0.5, 0.03, 0.116, 6.98, 1.44, IRON, 3.);
        reply.box3(s, -sign * 0.065, 0.74, 0.42, 0.052, 6.5, 0.092, HOT, 74.);
        for z in [-0.99, 0.96] {
            f.cyl(s, sign * 1.81, 0.18, z, 0.159, 0.63, ZINC, 3., 8, 0.113, 2.);
        }
    }
    f.box3(s, 0., 7.19, 0., 3.03, 0.34, 0.53, NIGHT, 3.);
    f.box3(s, 0., 0.38, -0.485, 2.91, 0.571, 0.78, OXIDE, 3.);
    for k in -4i32..=4 {
        let x = k as f32 * 0.287;
        let d = k.abs() as f32;
        let base = 1.097 + d * 0.451 + if k % 2 == 0 { 0. } else { 0.299 };
        let end = 7.145 - d * 0.262;
        f.cyl(s, x, end, 0., 0.034, 7.24 - end, SLATE, 3., 6, 0.034, 2.);
        f.cyl(s, x, base, 0., 0.102, end - base, IRON, 3., 10, 0.102, 2.);
        for (y, h, r, c, m) in [
            (end - 0.222, 0.222, 0.13, ZINC, 3.),
            (
                base + 0.081,
                end - base - 0.398,
                0.113,
                [0.64, 0.456, 0.499],
                3.,
            ),
            (base, 0.085, 0.142, IRON, 3.),
            (base + 0.082, 0.181, 0.133, HOT, 74.),
        ] {
            f.cyl(s, x, y, 0., r, h, c, m, 10, r, 2.);
        }
        for z in [-0.111, 0.111] {
            f.box3(
                s,
                x,
                base + 0.2,
                z,
                0.089,
                end - base - 0.622,
                0.031,
                HOT,
                74.,
            );
            f.box3(
                s,
                x,
                base + 0.31,
                z * 1.15,
                0.04,
                (end - base) * 0.36,
                0.019,
                [1., 0.523, 0.686],
                74.,
            );
        }
    }
}

// The same trace runs along both walls and across the recorder inside.
pub(super) fn playback(s: &mut MeshStream, f: Frame, w: f32, scale: f32, offset: i32) {
    let n = (w * 12.).round() as i32;
    stroke(
        s,
        f,
        [-w * 0.5, 0.],
        [w * 0.5, 0.],
        0.022 * scale,
        [0.75, 0.021, 0.146],
    );
    for i in 0..n {
        let phase = (i + offset * 37).rem_euclid(101) as f32;
        let noise = |q: f32| ((q * 2.337 + 0.73).sin() * 43.821).fract().abs();
        let amplitude = 0.011
            + 0.019 * noise(phase)
            + (0.45 * (1. - ((phase - 28.) / 12.).abs()).max(0.)
                + 0.225 * (1. - ((phase - 51.) / 6.).abs()).max(0.)
                + 0.303 * (1. - ((phase - 76.) / 15.).abs()).max(0.))
                * noise(phase + 12.);
        let x = w * ((i as f32 + 0.5) / n as f32 - 0.5);
        let h = amplitude * scale;
        if h > 0.034 {
            stroke(
                s,
                f,
                [x, -h],
                [x, h * (0.608 + 0.66 * noise(phase + 0.58))],
                0.032 * scale,
                HOT,
            );
        }
    }
}
// The player can recognise the chapel recording desk on the other side
// of the garden. Keep the existing plot, plinth and three stone hulls.
pub(super) fn garden(s: &mut MeshStream, f: Frame, id: &str, scale: f32) -> bool {
    match id {
        "votive" => {
            f.box3(s, 0., 0., 0., 1.492, 0.416, 0.873, SLATE, 55.);
            case(s, at(f, 0., 1.345, -0.418), 1.291, 1.881, 0.824, IRON);
            case(s, at(f, 0., 1.347, 0.404), 1.113, 1.642, 0.05, NIGHT);
            case(s, at(f, 0., 1.683, 0.456), 1.012, 0.711, 0.038, TAR);
            playback(s, at(f, 0., 1.649, 0.498), 0.946, 0.723, 2);
            sign_letters(s, f, "IN MEMORY", 1.159, 0.463, WARM, 0.907);
            f.box3(s, 0., 0.874, 0.453, 0.612, 0.169, 0.138, SLATE, 3.);
            f.box3(s, 0., 0.945, 0.528, 0.407, 0.042, 0.03, HOT, 74.);
            for x in [-0.57, 0.57] {
                f.box3(s, x, 0.75, 0.414, 0.036, 1.202, 0.032, HOT, 74.);
            }
        }
        "graves" => {
            let q = scale;
            f.box3(s, 0., 0., 0., 3.471 * q, 0.212 * q, 2.123 * q, SLATE, 55.);
            for (x, h) in [(-1.128, 1.14), (0.053, 1.528), (1.18, 0.804)] {
                let p = at(f, x * q, 0.203 * q, -0.763 * q);
                case(
                    s,
                    at(p, 0., h * 0.5 * q, 0.),
                    0.819 * q,
                    h * q,
                    0.315 * q,
                    SMOKE,
                );
                case(
                    s,
                    at(p, 0., h * 0.5 * q, 0.315 * q),
                    0.65 * q,
                    (h - 0.18) * q,
                    0.017,
                    NIGHT,
                );
                let y = h * 0.56 * q;
                p.box3(s, 0., y - 0.167, 0.351, 0.046, 0.349, 0.024, CYAN, 74.);
                p.box3(s, 0., y + 0.039, 0.351, 0.204, 0.046, 0.024, CYAN, 74.);
                p.box3(
                    s,
                    0.,
                    0.017,
                    1.011 * q,
                    0.814 * q,
                    0.038,
                    1.197 * q,
                    TAR,
                    3.,
                );
                p.box3(s, 0., 0.059, 1.453 * q, 0.576, 0.011, 0.05, HOT, 74.);
            }
        }
        _ => return false,
    }
    true
}

fn memorial(s: &mut MeshStream, f: Frame, by: f32, h: f32, index: i32, ground: bool) {
    // Preserve the actual wall behind the smoked-glass spandrels.
    let y = by + if ground { 0.56 } else { 0.26 };
    let height = by + h - y - 0.32;
    let p = at(f, 0., y, 0.);
    p.box3(s, 0., 0., 0.084, 2.973, height, 0.105, NIGHT, 59.);
    for x in [-1.437, -0.846, 0.846, 1.437] {
        p.box3(s, x, 0., 0.137, 0.058, height, 0.123, IRON, 3.);
    }
    for y in [0., height - 0.075] {
        p.box3(s, 0., y, 0.171, 3., 0.075, 0.138, SLATE, 3.);
    }
    if ground {
        let trace = at(p, 0., 1.13, 0.15);
        playback(s, trace, 2.984, 1.25, index);
        for x in [-1.48, 1.48] {
            trace.box3(s, x, -0.53, 0.023, 0.033, 1.06, 0.033, NIGHT, 13.);
        }
    } else {
        p.box3(s, 0., height - 0.4, 0.17, 2.962, 0.225, 0.19, SLATE, 55.);
    }
}
fn entrance(s: &mut MeshStream, f: Frame) {
    for sign in [-1., 1.] {
        f.box3(
            s,
            sign * 1.29,
            -0.09,
            0.759,
            0.389,
            3.191,
            1.542,
            SLATE,
            55.,
        );
        f.box3(s, sign * 1.29, 0., 1.538, 0.281, 3.044, 0.027, IRON, 3.);
        f.box3(s, sign * 1.084, 0.19, 1.278, 0.034, 2.729, 0.043, LIME, 74.);
    }
    f.box3(s, 0., 2.881, 0.733, 3.08, 0.54, 1.727, SLATE, 55.);
    // Recessed ceiling lamps, serrated metal threshold flush to the ground.
    for i in 0..3 {
        f.box3(
            s,
            0.,
            2.838,
            0.442 + i as f32 * 0.451,
            2.164,
            0.049,
            0.143,
            LIME,
            74.,
        );
    }
    for i in 0..5 {
        let w = 3.164 + i as f32 * 0.316;
        f.box3(
            s,
            0.,
            -0.087,
            0.244 + i as f32 * 0.395,
            w,
            0.153 - i as f32 * 0.012,
            0.39,
            SLATE,
            55.,
        );
        f.box3(
            s,
            0.,
            0.058 - i as f32 * 0.012,
            0.425 + i as f32 * 0.395,
            w,
            0.013,
            0.026,
            ZINC,
            3.,
        );
    }
}

fn pod(s: &mut MeshStream, f: Frame, lit: bool) {
    // A visor, a gasket, a folded shell and a low running lamp. Horizontal
    // slats in the backlit glass are rendered by the same code as the shops.
    case(s, f, 2.837, 2.147, 0.254, SHELL);
    let rim = at(f, 0., 0.005, 0.243);
    case(s, rim, 2.454, 1.39, 0.055, IRON);
    let pane = at(rim, 0., 0., 0.059);
    pane.box3(
        s,
        0.,
        -0.566,
        0.,
        2.296,
        1.119,
        0.017,
        if lit { WARM } else { NIGHT },
        if lit { 89. } else { 59. },
    );
    if !lit {
        for i in 0..11 {
            pane.box3(
                s,
                0.,
                i as f32 * 0.098 - 0.527,
                0.018,
                2.276,
                0.021,
                0.021,
                [0.163, 0.185, 0.229],
                3.,
            );
        }
    }
    f.box3(s, 0., 1.1, 0.072, 0.704, 0.114, 0.128, IRON, 3.);
    f.box3(
        s,
        0.,
        1.13,
        0.151,
        0.527,
        0.056,
        0.04,
        if lit { LIME } else { [0.20, 0.506, 0.482] },
        74.,
    );
    for x in [-1.276, 1.276] {
        for y in [-0.814, 0.833] {
            disc(s, at(f, x, y, 0.246), 0.034, 0.025, SLATE, 3., 6);
        }
    }
    grille(s, at(f, 0.881, -0.867, 0.259), 0.543, 0.128, 3, SLATE);
}

fn wing(s: &mut MeshStream, f: Frame) {
    canopy(
        s,
        at(f, 0., 2.731, -0.035),
        6.383,
        3.441,
        1.684,
        &[
            (0.059, IRON, 3.),
            (0.056, HOT, 74.),
            (0.211, DINER_RED, 3.),
            (0.062, SHELL, 3.),
        ],
    );
    for x in [-2.218, 0., 2.218] {
        for z in [0.748, 2.395] {
            f.cyl(s, x, 2.692, z, 0.213, 0.065, IRON, 3., 12, 0.213, 1.);
            f.cyl(s, x, 2.679, z, 0.173, 0.016, WARM, 74., 12, 0.173, 1.);
        }
    }
    for x in [-1.067, 1.067] {
        f.box3(s, x, 0.081, 0.055, 0.668, 2.497, 0.104, NIGHT, 59.);
        f.box3(s, x, 0.703, 0.109, 0.621, 0.054, 0.029, ZINC, 3.);
        f.box3(s, x, 2.134, 0.109, 0.621, 0.054, 0.029, ZINC, 3.);
    }
    let head = at(f, 0., 2.457, 0.39);
    head.box3(s, 0., -0.14, 0., 2.677, 0.349, 0.104, TAR, 3.);
    sign_letters(s, head, "PINE LODGE", 0.022, 0.057, WARM, 1.989);
}

// Double-sided neon tube sign in a rolled stainless channel.
fn pylon(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., -0.52, 0., 1.79, 0.904, 0.863, SLATE, 55.);
    f.box3(s, 0., 0.371, 0., 1.532, 3.17, 0.347, IRON, 3.);
    for turn in [0., PI] {
        let face = f.local(0., 3.299, 0., turn, 1.);
        case(s, face, 1.752, 4.106, 0.229, SHELL);
        case(s, at(face, 0., 0., 0.214), 1.574, 3.918, 0.029, NIGHT);
        let lip = at(face, 0., 0., 0.263);
        for i in 0..3 {
            let y = i as f32 * 0.697 - 0.816;
            let triangle = [[-0.616, y], [0.0, y + 1.159], [0.616, y], [-0.616, y]];
            for pair in triangle.windows(2) {
                bar(
                    s,
                    at(lip, 0., 0., -0.012),
                    pair[0],
                    pair[1],
                    0.097,
                    0.044,
                    OXIDE,
                );
                stroke(s, at(lip, 0., 0., 0.017), pair[0], pair[1], 0.058, HOT);
            }
        }
        sign_letters(s, lip, "VACANCY", -1.329, 0.018, HOT, 1.41);
    }
    for sign in [-1., 1.] {
        for z in [-0.146, 0., 0.146] {
            let x = sign * 0.889;
            duct(
                s,
                &[
                    f.pt(x, 0.39, z),
                    f.pt(x, 5.112, z),
                    f.pt(x * 0.955, 5.263, z),
                    f.pt(x * 0.822, 5.371, z),
                    f.pt(0., 5.371, z),
                ],
                0.051,
                ZINC,
            );
        }
        f.box3(s, sign * 0.817, 0.191, 0., 0.239, 0.888, 0.727, SLATE, 3.);
    }
    grille(s, at(f, 0., 0.765, 0.186), 1.266, 0.481, 6, ZINC);
}

fn dispenser(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., -0.11, 0., 0.824, 0.276, 0.736, SLATE, 55.);
    f.box3(s, 0., 0.142, 0., 0.726, 1.27, 0.598, CASE, 3.);
    case(s, at(f, 0., 1.387, -0.348), 0.833, 0.736, 0.721, SHELL);
    let glass = at(f, 0., 1.39, 0.394);
    case(s, glass, 0.692, 0.467, 0.075, TAR);
    let key = at(glass, 0., 0., 0.082);
    key.box3(
        s,
        0.,
        -0.176,
        0.,
        0.564,
        0.352,
        0.01,
        [0.033, 0.216, 0.158],
        74.,
    );
    disc(
        s,
        at(key, -0.106, 0.011, 0.012),
        0.088,
        0.019,
        LIME,
        74.,
        14,
    );
    disc(s, at(key, -0.123, 0.011, 0.031), 0.03, 0.014, BRINE, 3., 10);
    key.box3(s, 0.053, -0.012, 0.026, 0.245, 0.047, 0.015, LIME, 74.);
    for x in [0.071, 0.154] {
        key.box3(s, x, -0.055, 0.026, 0.041, 0.063, 0.016, LIME, 74.);
    }
    for (y, c) in [(0.82, ZINC), (0.37, IRON)] {
        f.box3(s, 0., y, 0.301, 0.591, 0.149, 0.174, c, 3.);
        f.box3(s, 0., y + 0.036, 0.398, 0.485, 0.075, 0.02, INK, 3.);
    }
    f.box3(s, -0.071, 0.894, 0.429, 0.217, 0.022, 0.166, GOLD, 3.);
    sign_letters(s, f, "CHECK IN", 0.663, 0.309, WARM, 0.607);
}

// Four nested pressure ribs around a clear rectangular door. The stepped
// shoulders leave the gate fully usable, including a diagonally opened gate.
fn airlock(s: &mut MeshStream, f: Frame) {
    for i in 0..4 {
        let n = i as f32;
        let z = 0.79 + n * 0.335;
        let k = 1.239 + n * 0.322;
        let top = 2.68 + n * 0.322;
        let section = |g: f32| {
            [
                [k + g, -0.155],
                [k + g, 2.223 + g * 0.12 + n * 0.089],
                [0.911 + n * 0.091 + g * 0.38, top + g],
            ]
        };
        let tint = if i == 0 { NIGHT } else { SHELL };
        for sign in [-1., 1.] {
            for (lo, hi, col, thick) in
                [(0., 0.305, tint, z + 0.04), (0.305, 0.328, IRON, z - 0.088)]
            {
                let a = section(lo);
                let b = section(hi);
                for j in 0..2 {
                    let point = |q: [f32; 2]| [q[0] * sign, q[1], z];
                    casting(
                        s,
                        f,
                        [point(a[j]), point(b[j]), point(b[j + 1]), point(a[j + 1])],
                        thick,
                        col,
                        3.,
                    );
                }
                if sign > 0. {
                    let p = |q: [f32; 2], side: f32| [q[0] * side, q[1], z];
                    casting(
                        s,
                        f,
                        [p(a[2], -1.), p(a[2], 1.), p(b[2], 1.), p(b[2], -1.)],
                        thick,
                        col,
                        3.,
                    );
                }
            }
        }
    }
    f.box3(s, 0., 2.506, 0.684, 2.317, 0.403, 0.366, SLATE, 3.);
    case(s, at(f, 0., 2.71, 0.879), 1.77, 0.317, 0.121, OXIDE);
    f.box3(s, 0., 2.632, 1.012, 1.536, 0.144, 0.036, LASER, 74.);
    for sign in [-1., 1.] {
        f.box3(s, sign * 1.083, 0.01, 0.178, 0.153, 2.493, 0.346, IRON, 3.);
        f.box3(
            s,
            sign * 1.068,
            0.216,
            0.354,
            0.066,
            2.222,
            0.042,
            LIME,
            74.,
        );
        for y in [0.23, 0.683, 2.229] {
            disc(s, at(f, sign * 2.339, y, 1.795), 0.068, 0.024, SLATE, 3., 8);
        }
    }
    // Pressure zone number, painted on the outside rib.
    let zone = at(f, -2.354, 1.734, 1.807);
    for (i, c) in [[0, 1, 2, 3, 4, 5].as_slice(), &[0, 2, 3, 4, 5, 6]]
        .into_iter()
        .enumerate()
    {
        let p = at(zone, 0., 0.193 - i as f32 * 0.44, 0.);
        let pts = [
            ([-0.081, 0.152], [0.081, 0.152]),
            ([0.082, 0.152], [0.082, 0.]),
            ([0.082, 0.], [0.082, -0.152]),
            ([-0.081, -0.152], [0.081, -0.152]),
            ([-0.082, 0.], [-0.082, -0.152]),
            ([-0.082, 0.152], [-0.082, 0.]),
            ([-0.081, 0.], [0.081, 0.]),
        ];
        for &j in c {
            bar(s, p, pts[j].0, pts[j].1, 0.053, 0.021, DINER_RED);
        }
    }
    reader(s, at(f, 1.719, 1.385, 1.122), 0.322, PHOSPHOR);
    let bank = at(f, 4.934, 1.81, 0.049);
    bank.box3(s, 0., -1.679, 0., 4.513, 3.211, 0.277, IRON, 3.);
    for i in -2..=2 {
        grille(
            s,
            at(bank, i as f32 * 0.881, 0., 0.142),
            0.797,
            2.756,
            17,
            SLATE,
        );
    }
    super::frontages::board(
        s,
        at(bank, -1.015, 0.141, 0.236),
        "COLD BUNKER",
        2.259,
        0.713,
        CYAN,
    );
}

fn dewar(s: &mut MeshStream, f: Frame) {
    let pipe = |y: f32, r: f32, a: f32| f.pt(r * a.cos(), y, r * a.sin());
    f.cyl(s, 0., -0.295, 0., 0.951, 0.649, SLATE, 55., 12, 0.94, 1.);
    f.cyl(s, 0., 0.283, 0., 0.837, 3.539, ZINC, 3., 16, 0.837, 1.);
    for (y, r, t) in [
        (3.817, 0.837, 0.79),
        (4.019, 0.79, 0.623),
        (4.219, 0.623, 0.299),
    ] {
        f.cyl(s, 0., y, 0., r, 0.205, SHELL, 3., 16, t, 1.);
    }
    f.cyl(s, 0., 4.419, 0., 0.335, 0.139, IRON, 3., 14, 0.335, 1.);
    for y in [0.419, 1.44, 2.783, 3.807] {
        f.cyl(s, 0., y, 0., 0.855, 0.077, SLATE, 3., 16, 0.855, 1.);
    }
    for i in 0..8 {
        let a = i as f32 * TAU / 8.;
        f.cyl(
            s,
            0.862 * a.cos(),
            3.791,
            0.862 * a.sin(),
            0.037,
            1.041,
            IRON,
            3.,
            6,
            0.037,
            1.,
        );
    }
    for y in [4.33, 4.826] {
        let rail: Vec<_> = (0..=16)
            .map(|j| pipe(y, 0.862, j as f32 * TAU / 16.))
            .collect();
        duct(s, &rail, 0.039, IRON);
    }
    duct(
        s,
        &[
            f.pt(0., 4.418, 0.),
            f.pt(0., 4.912, 0.),
            f.pt(0., 5.055, -0.14),
            f.pt(0., 5.055, -0.867),
            f.pt(0., 4.896, -1.022),
            f.pt(0., 3.388, -1.022),
        ],
        0.096,
        SLATE,
    );
    for x in [-0.266, 0.266] {
        f.box3(s, x, 0.355, 0.868, 0.05, 4.426, 0.053, SLATE, 3.);
        for y in [0.31, 1.359, 3.649] {
            f.box3(s, x, y, 0.785, 0.061, 0.041, 0.242, SLATE, 3.);
        }
    }
    for i in 0..13 {
        f.box3(
            s,
            0.,
            0.489 + i as f32 * 0.327,
            0.867,
            0.51,
            0.042,
            0.048,
            IRON,
            3.,
        );
    }
    f.cyl(s, 0., 4.88, 0., 0.112, 0.211, HOT, 74., 10, 0.095, 1.);
}

// Only Meridian has dedicated forecourt space. The editor can paint the
// same building on a terraced street with no detached equipment.
fn frontage(b: &SolvedBuilding) -> Option<Frame> {
    let e = b.edges.iter().find(|e| {
        e.has_door && e.dir.name == b.street_dir.name && !e.is_party && !e.touches_building
    })?;
    let (span, dx) = if e.dir.dx == 0 {
        (b.bounds.w, e.wx - b.bounds.cx)
    } else {
        (b.bounds.d, e.wz - b.bounds.cz)
    };
    let clearance = match b.spec.landmark {
        Some("cold_bunker") => 7.13,
        Some("pine_lodge") => 3.62,
        _ => return None,
    };
    (b.id.starts_with("meridian-ward_") && span * 0.5 - dx.abs() >= clearance).then(|| edge(e))
}
const PYLON: [f32; 2] = [-2.748, 3.102];
const TANKS: [f32; 2] = [-4.304, -6.163];
const TERMINAL: [f32; 2] = [1.36, 1.628];

pub(super) fn solids(b: &SolvedBuilding, mut emit: impl FnMut(Rect, f32, f32)) {
    let mut block = |f: Frame, x, z, w, d, y, h| {
        let [u, _, v] = f.pt(x, 0., z);
        emit(
            Rect::aligned(vec2(u, v), vec2(f.sn, f.cs), vec2(0.5 * w, 0.5 * d)),
            y,
            h,
        );
    };
    if b.spec.landmark == Some("tide_chapel") {
        for e in b
            .edges
            .iter()
            .filter(|e| e.has_door && !e.is_party && !e.touches_building)
        {
            for x in [-1.29, 1.29] {
                block(edge(e), x, 0.759, 0.389, 1.542, 0., 2.881);
            }
            block(edge(e), 0., 0.733, 3.08, 1.727, 2.881, 0.54);
        }
    }
    let Some(f) = frontage(b) else { return };
    if b.spec.landmark == Some("pine_lodge") {
        block(f, PYLON[0], PYLON[1], 1.779, 0.801, -0.33, 0.72);
        block(f, PYLON[0], PYLON[1], 1.784, 0.465, 0.39, 4.982);
        block(f, TERMINAL[0], TERMINAL[1], 0.801, 0.777, -0.113, 1.886);
    } else {
        for x in TANKS {
            block(f, x, 1.098, 1.569, 1.593, -0.199, 4.432);
        }
        for i in 0..4 {
            let n = i as f32;
            let d = 0.79 + n * 0.335;
            for sign in [-1., 1.] {
                block(
                    f,
                    sign * (1.397 + n * 0.322),
                    d * 0.5,
                    0.323,
                    d,
                    0.,
                    2.49 + n * 0.167,
                );
            }
            block(
                f,
                0.,
                d * 0.5,
                2.561 + n * 0.633,
                d,
                2.68 + n * 0.322,
                0.322,
            );
        }
    }
}

pub(super) fn build(s: &mut MeshStream, b: &SolvedBuilding) {
    let h = b.style.story_height;
    let Some(key @ ("pine_lodge" | "tide_chapel" | "cold_bunker")) = b.spec.landmark else {
        return;
    };
    for e in b
        .edges
        .iter()
        .filter(|e| !e.is_party && !e.touches_building)
    {
        let f = edge(e);
        let index = e.gx + e.gz;
        if key == "cold_bunker" {
            continue;
        }
        for fl in 0..e.floors {
            let y = fl as f32 * h;
            if fl == 0 && e.has_door {
                if key == "tide_chapel" {
                    entrance(s, f);
                } else if e.dir.name == b.street_dir.name {
                    wing(s, f);
                } else {
                    super::frontages::board(
                        s,
                        at(f, 0., 2.564, 0.324),
                        "PINE LODGE",
                        2.84,
                        0.518,
                        WARM,
                    );
                }
            } else if key == "tide_chapel" {
                memorial(s, f, y, h, index, fl == 0);
            } else {
                let lit = (e.gx * 3 + e.gz * 7 + fl as i32 * 5).rem_euclid(4) == 0;
                pod(s, at(f, 0., y + 1.606, 0.018), lit);
            }
        }
        let top = e.floors as f32 * h;
        let band = if key == "tide_chapel" { 0.528 } else { 0.304 };
        f.box3(
            s,
            0.,
            top + 0.371 - band,
            0.123,
            2.984,
            band,
            0.354,
            SLATE,
            if key == "tide_chapel" { 55. } else { 3. },
        );
        f.box3(s, 0., top + 0.372, 0.132, 3., 0.053, 0.398, ZINC, 3.);
    }

    let Some(f) = frontage(b) else { return };
    if key == "pine_lodge" {
        pylon(s, at(f, PYLON[0], 0., PYLON[1]));
        dispenser(s, at(f, TERMINAL[0], 0., TERMINAL[1]));
    } else {
        airlock(s, f);
        super::frontages::condensers(s, f, 3, h);
        for x in TANKS {
            dewar(s, at(f, x, 0., 1.098));
        }
        for i in 0..3 {
            let y = 0.694 + i as f32 * 0.332;
            duct(
                s,
                &[
                    f.pt(-3.53, y, 1.16),
                    f.pt(-3.252, y, 1.16),
                    f.pt(-3.095, y + 0.092, 1.033),
                    f.pt(-3.095, y + 0.268, 0.429),
                    f.pt(-3.095, y + 0.282, 0.),
                ],
                0.111,
                IRON,
            );
            f.box3(s, -3.271, y + 0.036, 1.121, 0.091, 0.283, 0.28, ZINC, 3.);
        }
    }
}
