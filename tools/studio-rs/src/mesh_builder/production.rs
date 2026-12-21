//! Fitted machinery for the working sites. All dimensions are local metres.
//! +Z is the operator side. See the routing, tide and broadcast studies.
use super::{Frame, MeshStream};
use crate::catalogue::{palette::*, tint};
use crate::footprint::{Rect, FLOOR};
use crate::landmarks::{
    bar,
    controls::{self as ctl, at, case, crt, grille, Image, CYAN, LASER, ORANGE, PHOSPHOR, SHELL},
    disc, duct,
};
use glam::vec2;
use std::f32::consts::{FRAC_PI_2, PI, TAU};
type Colour = [f32; 3];
const IVORY: Colour = [0.81, 0.784, 0.69];
const STEEL: Colour = [0.219, 0.34, 0.416];

pub(super) fn bench(key: &str) -> Option<[f32; 3]> {
    Some(match key {
        "SWITCH" => [4.68, 0.98, 1.98],
        "PARCELS" => [4.98, 1.31, 0.82],
        "tr_b_33" => [3.06, 1.286, 1.39],
        "COLD 7" => [3.381, 1.164, 1.83],
        "NORTH ICE" => [3.29, 1.22, 1.72],
        "SOUND" => [2.794, 0.962, 1.68],
        "NET SHED" => [3.936, 1.02, 1.164],
        "PRESS" => [3.846, 2.163, 1.418],
        "HI FI" => [3.492, 0.827, 1.739],
        "tr_b_26" => [1.729, 0.58, 1.923],
        _ => return None,
    })
}

/// Ground cabinets, then the separate headstock, reel and guard volumes.
/// Shots through the belt scanner and through the net must stay possible.
pub(super) fn solids(key: &str, r: Rect, mut emit: impl FnMut(Rect, f32, f32)) {
    let Some([_, _, h]) = bench(key) else { return };
    let mut part = |x, y, z, w, ht, d| {
        emit(
            Rect::aligned(r.to_world(vec2(x, z)), r.front, vec2(w, d) * 0.5),
            FLOOR + y,
            ht,
        )
    };
    match key {
        "PARCELS" => {
            part(0., 0., 0., 4.98, h, 1.02);
            for z in [-0.528, 0.528] {
                part(0.4, h, z, 0.58, 0.91, 0.234);
            }
            part(0.4, 1.73, 0., 0.58, 0.32, 1.29);
            part(0.29, h, 0., 0.56, 0.48, 0.54);
            part(-1.38, h, 0., 0.69, 0.445, 0.622);
            part(-0.347, 0.77, 0.44, 0.581, 0.82, 0.38);
        }
        "PRESS" => {
            part(0., 0., -0.525, 3.84, 2.44, 1.038);
            part(0., 0., 0.53, 3.116, 1.18, 1.07);
            part(1.651, 0., 0.647, 0.514, h, 0.825);
        }
        "NET SHED" => {
            for x in [-1.472, 1.472] {
                part(x, 0., 0., 0.99, 1.996, 0.99);
            }
            part(0., 0., -0.061, 1.954, h * 0.74, 0.615);
            part(0., 2.315, -0.26, 3.424, 0.134, 0.132);
        }
        "tr_b_33" => {
            part(-0.663, 0., 0., 1.73, h, 1.255);
            part(0.92, 0., 0., 1.2, 1.083, 1.105);
            part(1.143, 1.083, -0.188, 0.59, 0.639, 0.49);
        }
        "COLD 7" => {
            part(-0.384, 0., 0., 2.576, 1.367, 1.1);
            part(1.28, 0., 0., 0.784, h, 1.136);
        }
        "HI FI" => {
            part(0., 0., 0., 3.49, 0.922, 0.827);
            part(-0.53, 0.922, -0.078, 2.407, 0.795, 0.624);
            part(1.283, 0.922, -0.093, 0.795, 0.585, 0.576);
        }
        "SOUND" => {
            part(0., 0., 0., 2.789, 0.895, 0.958);
            part(-0.31, 0.895, -0.026, 2.152, 0.785, 0.831);
        }
        _ => emit(r, FLOOR, h),
    }
}

pub(super) fn build(s: &mut MeshStream, f: Frame, key: &str, ceiling: f32) {
    match key {
        "SWITCH" => routes(s, f, ceiling),
        "PARCELS" => belt(s, f),
        "tr_b_33" => dispatch(s, f),
        "COLD 7" => compressor(s, f, ceiling),
        "NORTH ICE" => ice(s, f),
        "NET SHED" => net(s, f),
        "SOUND" => sounder(s, f),
        "PRESS" => press(s, f),
        "HI FI" => service(s, f),
        "tr_b_26" => arcade(s, f),
        _ => unreachable!("unknown factory station {key}"),
    }
}

// An open-ended roller sits between two bearings.
fn shaft(s: &mut MeshStream, f: Frame, x: f32, y: f32, z: f32, r: f32, len: f32, col: Colour) {
    let axis = f.local(x - len * 0.5, y, z, FRAC_PI_2, 1.);
    disc(s, axis, r, len, col, 3., 16);
    let end = f.local(x - len * 0.5, y, z, -FRAC_PI_2, 1.);
    disc(s, end, r, 0.008, col, 3., 16);
}
fn dial(s: &mut MeshStream, f: Frame, r: f32, col: Colour) {
    disc(s, f, r, 0.027, TAR, 3., 12);
    disc(s, at(f, 0., 0., 0.026), r * 0.798, 0.023, col, 3., 12);
    bar(
        s,
        at(f, 0., 0., 0.056),
        [0., 0.],
        [-r * 0.313, r * 0.565],
        0.012,
        0.012,
        IVORY,
    );
}
fn cabinet(s: &mut MeshStream, f: Frame, w: f32, h: f32, d: f32, col: Colour, doors: usize) {
    f.box3(s, 0., 0., 0., w - 0.126, 0.134, d - 0.118, INK, 3.);
    f.box3(s, 0., 0.105, -0.016, w, h - 0.105, d - 0.032, tint(col, 0.609), 3.);
    for j in 0..doors {
        let dx = w / doors as f32;
        let a = at(f, -w * 0.5 + dx * (j as f32 + 0.5), 0., d * 0.5 - 0.012);
        a.box3(s, 0., 0.133, 0., dx - 0.016, h - 0.151, 0.031, col, 3.);
        a.box3(s, -dx * 0.362, h - 0.227, 0.019, 0.036, 0.158, 0.058, TAR, 3.);
        if j % 2 == 0 {
            grille(s, at(a, 0., 0.293, 0.017), dx * 0.577, 0.139, 4, SLATE);
        }
    }
}
fn routes(s: &mut MeshStream, f: Frame, ceiling: f32) {
    cabinet(s, at(f, 0., 0., -0.041), 4.671, 0.929, 0.884, [0.38, 0.478, 0.473], 7);
    case(s, at(f, 0., 1.447, -0.489), 4.676, 1.098, 0.656, SLATE);
    let panel = at(f, -0.37, 1.495, 0.16);
    case(s, panel, 3.785, 0.807, 0.041, INK);
    let face = at(panel, 0., 0., 0.056);
    // Rail mimic with a passing loop, crossovers and six occupied circuits.
    for line in [
        &[(-1.765, 0.092), (1.762, 0.092)][..],
        &[(-1.765, -0.094), (1.762, -0.094)],
        &[(-1.37, 0.092), (-1.074, 0.264), (-0.46, 0.264), (-0.165, 0.092)],
        &[(-0.903, -0.094), (-0.605, 0.092)],
        &[(0.035, 0.092), (0.341, -0.094)],
        &[(0.386, 0.092), (0.687, 0.275), (1.687, 0.275)],
        &[(0.617, -0.094), (0.92, -0.271), (1.683, -0.271)],
        &[(1.155, -0.094), (1.431, 0.092)],
    ] {
        for p in line.windows(2) {
            ctl::stroke(s, face, [p[0].0, p[0].1], [p[1].0, p[1].1], 0.014, [0.59, 0.725, 0.186]);
        }
        for &(x, y) in line {
            disc(s, at(face, x, y, 0.003), 0.024, 0.008, GOLD, 74., 8);
        }
    }
    for (x, y) in [
        (-1.31, -0.094),
        (-0.903, 0.264),
        (-0.23, 0.092),
        (0.217, -0.094),
        (1.21, 0.275),
        (1.47, -0.271),
    ] {
        face.box3(s, x, y - 0.013, 0.008, 0.18, 0.026, 0.012, LASER, 74.);
    }
    crt(s, at(f, 1.894, 1.59, 0.18), 0.627, 0.523, Image::Route, PHOSPHOR);
    grille(s, at(f, 1.912, 1.174, 0.172), 0.507, 0.161, 5, ZINC);
    for i in 0..14 {
        let a = at(f, -2.054 + i as f32 * 0.313, 0.919, 0.286);
        a.box3(s, 0., 0., 0., 0.284, 0.038, 0.33, SHELL, 3.);
        a.box3(s, 0., 0.035, 0., 0.091, 0.026, 0.246, INK, 3.);
        let end = if i % 4 == 2 { -0.08 } else { 0.081 };
        let handle = a.local(0., 0.03, 0., -FRAC_PI_2, 1.);
        bar(s, handle, [0., 0.], [end, 0.141], 0.025, 0.028, IRON);
        shaft(
            s,
            a,
            0.,
            0.177,
            end,
            0.033,
            0.131,
            if i % 3 == 0 { DINER_RED } else { TAR },
        );
        a.box3(
            s,
            0.094,
            0.04,
            -0.076,
            0.038,
            0.023,
            0.056,
            if i % 4 == 2 { LASER } else { GOLD },
            74.,
        );
    }
    // The riser terminates at the soffit. Hold the cables in a ladder tray.
    let h = ceiling - 1.79;
    for i in 0..6 {
        let x = 1.361 + i as f32 * 0.099;
        f.cyl(
            s,
            x,
            1.79,
            -0.297,
            0.036,
            h,
            if i == 1 { OCHRE } else { TAR },
            3.,
            7,
            0.036,
            1.,
        );
    }
    for x in [1.253, 1.971] {
        f.box3(s, x, 1.79, -0.291, 0.046, h, 0.173, ZINC, 3.);
    }
    for i in 1..(h / 0.376) as i32 {
        f.box3(
            s,
            1.612,
            1.873 + i as f32 * 0.376,
            -0.228,
            0.729,
            0.044,
            0.047,
            IRON,
            3.,
        );
    }
}

fn parcel(s: &mut MeshStream, f: Frame, w: f32, h: f32, d: f32, col: Colour) {
    f.box3(s, 0., 0., 0., w, h, d, col, 57.);
    f.box3(s, 0., 0.003, 0., w * 0.129, h + 0.009, d + 0.01, CREAM, 3.);
    f.box3(
        s,
        -w * 0.262,
        0.55 * h,
        d * 0.5 + 0.006,
        w * 0.292,
        h * 0.283,
        0.013,
        IVORY,
        3.,
    );
    for j in [1, 2, 4, 7, 9, 10, 13] {
        f.box3(
            s,
            -w * 0.367 + j as f32 * w * 0.016,
            0.639 * h,
            d * 0.5 + 0.016,
            0.008,
            h * 0.144,
            0.008,
            INK,
            3.,
        );
    }
}

fn belt(s: &mut MeshStream, f: Frame) {
    for x in [-2.278, -0.922, 0.395, 2.261] {
        for z in [-0.428, 0.428] {
            f.box3(s, x, 0., z, 0.203, 0.073, 0.168, TAR, 3.);
            f.box3(s, x, 0.045, z, 0.12, 0.665, 0.118, STEEL, 3.);
        }
        f.box3(s, x, 0.17, 0., 0.095, 0.084, 0.897, SLATE, 3.);
    }
    for z in [-0.477, 0.477] {
        f.box3(s, 0., 0.508, z, 4.981, 0.266, 0.081, STEEL, 3.);
        f.box3(s, 0., 0.715, z, 4.96, 0.025, 0.09, ORANGE, 3.);
    }
    f.box3(s, 0., 0.092, 0., 1.949, 0.646, 0.824, SLATE, 56.);
    f.box3(s, -0.157, 0.698, 0., 3.533, 0.122, 0.884, TAR, 3.);
    for i in 0..13 {
        let x = if i < 5 {
            -2.434 + i as f32 * 0.113
        } else {
            1.665 + (i - 5) as f32 * 0.111
        };
        disc(s, at(f, x, 0.767, -0.451), 0.051, 0.902, ZINC, 3., 9);
        disc(s, at(f, x, 0.724, 0.512), 0.024, 0.017, IRON, 3., 8);
    }
    for sign in [-1., 1.] {
        let p = f.local(0.4, 0., sign * 0.531, if sign < 0. { PI } else { 0. }, 1.);
        case(s, at(p, 0., 1.133, -0.123), 0.586, 1.705, 0.235, SHELL);
        case(s, at(p, 0., 0.673, 0.101), 0.519, 0.673, 0.026, STEEL);
        grille(s, at(p, 0., 0.587, 0.132), 0.31, 0.234, 5, ZINC);
        p.box3(s, 0., 1.345, -0.121, 0.095, 0.018, 0.046, LASER, 74.);
        p.box3(
            s,
            0.,
            1.531,
            0.116,
            0.277,
            0.034,
            0.023,
            if sign > 0. { CYAN } else { GOLD },
            74.,
        );
    }
    let arch = f.local(0.11, 1.892, 0., FRAC_PI_2, 1.);
    case(s, arch, 1.293, 0.326, 0.58, SHELL);
    arch.box3(s, 0., -0.181, 0.279, 0.836, 0.053, 0.371, TAR, 3.);
    arch.box3(s, 0., -0.197, 0.276, 0.796, 0.028, 0.043, LASER, 74.);
    parcel(s, at(f, 0.29, 0.82, 0.), 0.56, 0.48, 0.54, CLAY);
    parcel(s, at(f, -1.38, 0.82, 0.), 0.69, 0.445, 0.622, WOOD);
    // Line projected on the package in the scanner, including its sides.
    f.box3(s, 0.405, 1.301, 0., 0.024, 0.011, 0.562, LASER, 74.);
    for z in [-0.281, 0.281] {
        f.box3(s, 0.405, 0.841, z, 0.024, 0.464, 0.014, LASER, 74.);
    }
    let p = at(f, -0.347, 0., 0.418);
    p.box3(s, 0., 0.658, 0., 0.087, 0.604, 0.088, IRON, 3.);
    case(s, at(p, 0., 1.384, -0.156), 0.58, 0.432, 0.296, IRON);
    crt(s, at(p, -0.043, 1.389, 0.137), 0.381, 0.297, Image::Levels, PHOSPHOR);
    dial(s, at(p, 0.202, 1.302, 0.136), 0.048, ORANGE);
    ctl::reader(s, at(f, 1.823, 0.532, 0.505), 0.691, GOLD);
}

fn dispatch(s: &mut MeshStream, f: Frame) {
    // A slatted pallet with bound crates, beside the tally console.
    let a = at(f, -0.661, 0., 0.);
    for x in [-0.736, 0., 0.736] {
        a.box3(s, x, 0., 0., 0.151, 0.132, 1.228, WOOD, 57.);
    }
    for i in 0..6 {
        a.box3(s, 0., 0.129, i as f32 * 0.211 - 0.53, 1.721, 0.046, 0.143, OCHRE, 57.);
    }
    for j in 0..2 {
        let b = at(a, 0., 0.175 + j as f32 * 0.603, 0.);
        b.box3(s, 0., 0., 0., 1.595, 0.572, 1.065, WOOD, 57.);
        for z in [-0.543, 0.543] {
            for y in [0., 0.495] {
                b.box3(s, 0., y, z, 1.639, 0.105, 0.078, OCHRE, 57.);
            }
            for x in [-0.753, 0.753] {
                b.box3(s, x, 0., z, 0.101, 0.6, 0.075, OCHRE, 57.);
            }
            let g = at(b, 0., 0., z);
            bar(s, g, [-0.659, 0.098], [0.64, 0.496], 0.091, 0.073, OCHRE);
        }
    }
    for x in [-0.501, 0.501] {
        for z in [-0.591, 0.591] {
            a.box3(s, x, 0.144, z, 0.044, 1.229, 0.018, TAR, 3.);
        }
        a.box3(s, x, 1.37, 0., 0.044, 0.021, 1.201, TAR, 3.);
    }
    let c = at(f, 0.92, 0., 0.);
    cabinet(s, c, 1.194, 1.009, 1.046, TEAL, 2);
    c.box3(s, 0., 1.008, 0., 1.218, 0.077, 1.109, ZINC, 3.);
    case(s, at(c, 0.223, 1.399, -0.424), 0.59, 0.663, 0.459, CREAM);
    crt(s, at(c, 0.223, 1.461, 0.037), 0.482, 0.366, Image::Levels, PHOSPHOR);
    ctl::reader(s, at(c, 0.223, 1.21, 0.028), 0.357, LASER);
    for i in 0..3 {
        c.box3(
            s,
            -0.233,
            1.086 + i as f32 * 0.031,
            0.17 + i as f32 * 0.036,
            0.397,
            0.028,
            0.302,
            if i == 1 { OCHRE } else { IVORY },
            3.,
        );
    }
}

fn compressor(s: &mut MeshStream, f: Frame, ceiling: f32) {
    let plant = at(f, -0.384, 0., 0.);
    plant.box3(s, 0., 0., 0., 2.583, 0.152, 1.056, SLATE, 3.);
    for x in [-0.799, 0.799] {
        case(s, at(plant, x, 0.452, -0.418), 0.261, 0.628, 0.856, IRON);
        shaft(s, plant, x, 0.891, 0., 0.479, 0.099, TAR);
    }
    shaft(s, plant, 0., 0.891, 0., 0.46, 2.284, SHELL);
    for sign in [-1., 1.] {
        shaft(s, plant, sign * 1.119, 0.891, 0., 0.48, 0.085, STEEL);
        shaft(s, plant, sign * 1.193, 0.891, 0., 0.382, 0.113, SLATE);
        let x = sign * 0.695;
        duct(
            s,
            &[
                plant.pt(x, 1.204, 0.),
                plant.pt(x, 1.552, 0.),
                plant.pt(x, 1.724, -0.165),
                plant.pt(x, 1.724, -0.304),
                plant.pt(x, 1.891, -0.458),
                plant.pt(x, ceiling, -0.458),
            ],
            0.117,
            SHELL,
        );
        for y in [1.414, 2.091, 3.753, ceiling - 0.23] {
            plant.cyl(
                s,
                x,
                y,
                if y < 1.5 { 0. } else { -0.458 },
                0.138,
                0.096,
                if sign > 0. { BLUE } else { OXIDE },
                3.,
                12,
                0.138,
                1.,
            );
        }
        let g = at(plant, x * 0.427, 1.458, 0.131);
        g.box3(s, 0., -0.209, 0., 0.065, 0.212, 0.051, TAR, 3.);
        disc(s, g, 0.119, 0.103, SLATE, 3., 16);
        disc(s, at(g, 0., 0., 0.102), 0.093, 0.012, IVORY, 3., 16);
        bar(
            s,
            at(g, 0., 0., 0.125),
            [0., -0.027],
            [0.046 * sign, 0.056],
            0.014,
            0.012,
            OXIDE,
        );
    }
    let b = at(f, 1.283, 0., 0.);
    cabinet(s, b, 0.779, 1.072, 1.069, STEEL, 1);
    case(s, at(b, 0., 1.41, -0.522), 0.78, 0.856, 0.998, SHELL);
    crt(s, at(b, 0., 1.537, 0.481), 0.602, 0.377, Image::Trace, CYAN);
    for j in -1..=1 {
        dial(
            s,
            at(b, 0.184 * j as f32, 1.154, 0.473),
            0.063,
            if j == 0 { DINER_RED } else { SLATE },
        );
    }
    ctl::reader(s, at(plant, 0., 0.912, 0.431), 0.94, CYAN);
}
fn ice(s: &mut MeshStream, f: Frame) {
    // Flake ice hopper, crusher and two lidded fish tubs on the delivery shelf.
    cabinet(s, at(f, 0., 0., -0.046), 3.277, 0.631, 1.097, STEEL, 4);
    case(s, at(f, 0., 1.248, -0.597), 3.28, 1.019, 0.676, SHELL);
    f.box3(s, 0., 0.59, 0., 3.284, 0.086, 1.219, ZINC, 3.);
    for x in [-1.411, 1.411] {
        f.box3(s, x, 0.656, -0.102, 0.436, 0.436, 0.94, TEAL, 3.);
        grille(s, at(f, x, 1.399, 0.086), 0.286, 0.438, 8, OCEAN);
    }
    for x in [-0.604, 0.604] {
        let a = at(f, x, 0., 0.);
        case(s, at(a, 0., 1.393, 0.062), 1.023, 0.506, 0.298, STEEL);
        a.box3(s, 0., 1.266, 0.374, 0.851, 0.259, 0.046, INK, 3.);
        super::sign_letters(s, a, if x < 0. { "-18 C" } else { "READY" }, 1.397, 0.401, CYAN, 1.133);
        a.box3(s, 0., 1.136, 0.234, 0.839, 0.084, 0.139, INK, 3.);
        a.box3(s, 0., 1.123, 0.257, 0.731, 0.047, 0.056, CYAN, 74.);
        a.box3(s, 0., 0.671, 0.21, 0.901, 0.285, 0.701, BRINE, 3.);
        a.box3(s, 0., 0.903, 0.21, 0.941, 0.07, 0.742, TEAL, 3.);
        a.box3(s, 0., 0.775, 0.562, 0.309, 0.062, 0.025, TAR, 3.);
        a.box3(s, 0., 0.97, 0.21, 0.85, 0.035, 0.662, [0.529, 0.762, 0.79], 3.);
        for i in -2..=2 {
            let g = a.local(i as f32 * 0.148, 0.988, 0.253 + i as f32 * 0.034, i as f32 * 0.3, 1.);
            g.box3(s, 0., 0., 0., 0.194, 0.048, 0.189, [0.555, 0.796, 0.84], 3.);
        }
    }
}

fn net(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 2.314, -0.26, 3.455, 0.139, 0.143, ORANGE, 3.);
    for side in [-1., 1.] {
        let p = at(f, side * 1.472, 0., 0.);
        cabinet(s, p, 0.983, 0.893, 0.889, STEEL, 1);
        for d in [-1., 1.] {
            p.box3(s, d * 0.394, 0.861, -0.089, 0.18, 1.166, 0.608, ORANGE, 3.);
            p.box3(s, d * 0.402, 0.872, 0.22, 0.119, 1.048, 0.03, RUST, 3.);
        }
        p.box3(s, 0., 1.886, -0.126, 0.911, 0.146, 0.699, ORANGE, 3.);
        p.box3(s, 0., 1.924, -0.257, 0.16, 0.48, 0.133, IRON, 3.);
        for y in [1.151, 1.572] {
            shaft(s, p, 0., y, -0.028, 0.213, 0.633, TAR);
            for i in [-2, -1, 0, 1, 2] {
                shaft(s, p, i as f32 * 0.125, y, -0.028, 0.218, 0.023, SLATE);
            }
            for d in [-1., 1.] {
                disc(s, at(p, d * 0.397, y, 0.221), 0.064, 0.067, IRON, 3., 10);
            }
        }
        ctl::reader(s, at(p, 0., 0.802, 0.434), 0.746, ROSE);
    }
    let tub = at(f, 0., 0., -0.064);
    tub.box3(s, 0., 0., 0., 1.912, 0.114, 0.647, TAR, 3.);
    tub.box3(s, 0., 0.097, 0., 1.868, 0.601, 0.56, TEAL, 56.);
    tub.box3(s, 0., 0.688, 0., 1.897, 0.092, 0.612, ZINC, 3.);
    // Repair seine. Each mesh strand reaches its neighbour under gravity.
    let pos = |i: i32, j: i32| {
        let t = i as f32 / 18.;
        let d = j as f32 / 10.;
        let wave = (t * TAU).sin().powi(2);
        f.pt(
            (t - 0.5) * 1.979,
            2.266 - 0.967 * d - wave * (0.235 + 0.239 * d),
            -0.266 + 0.153 * d + (t * TAU * 3.).sin() * 0.046,
        )
    };
    for i in [0, 9, 18] {
        let [x, y, z] = pos(i, 0);
        duct(s, &[[x, y, z], [x, y + 0.12, z]], 0.031, ZINC);
        let clip = at(f, (i as f32 - 9.) * 1.979 / 18., 2.284, -0.266);
        clip.box3(s, 0., -0.062, 0., 0.091, 0.239, 0.198, ZINC, 3.);
        disc(s, at(clip, 0., 0.074, 0.102), 0.028, 0.022, TAR, 3., 8);
    }
    // Flat woven ribbon avoids thousands of round, subpixel tubes.
    for j in 0..10 {
        for i in 0..18 {
            let (a, b) = if (i + j) % 2 == 0 {
                (pos(i, j), pos(i + 1, j + 1))
            } else {
                (pos(i + 1, j), pos(i, j + 1))
            };
            let p = |[x, y, z]: [f32; 3], u: f32| [x, y + u * 0.014, z];
            s.quad(
                p(a, -1.),
                p(b, -1.),
                p(b, 1.),
                p(a, 1.),
                if i % 2 == 0 { BRINE } else { TEAL },
                3.,
                1.,
                None,
            );
            s.quad(p(a, 1.), p(b, 1.), p(b, -1.), p(a, -1.), BRINE, 3., 1., None);
        }
    }
    let top: Vec<_> = (0..=18).map(|i| pos(i, 0)).collect();
    duct(s, &top, 0.021, BRINE);
    for i in (0..=18).step_by(3) {
        let [x, y, z] = pos(i, 0);
        let g = Frame::new(x, y, z, f.sn.atan2(f.cs), 1.);
        shaft(s, g, 0., 0., 0., 0.061, 0.102, GOLD);
    }
}

fn sounder(s: &mut MeshStream, f: Frame) {
    cabinet(s, f, 2.788, 0.873, 0.906, STEEL, 4);
    f.box3(s, 0., 0.84, 0., 2.793, 0.061, 0.96, ZINC, 3.);
    case(s, at(f, -0.84, 1.286, -0.439), 1.062, 0.809, 0.813, SHELL);
    crt(s, at(f, -0.925, 1.31, 0.377), 0.754, 0.629, Image::Echo, PHOSPHOR);
    for i in -1..=1 {
        dial(
            s,
            at(f, -0.421, 1.289 + i as f32 * 0.18, 0.372),
            0.067,
            if i == 1 { ORANGE } else { IRON },
        );
    }
    let c = at(f, 0.236, 0., 0.);
    case(s, at(c, 0., 1.248, -0.429), 1.057, 0.734, 0.569, IRON);
    for y in [1.013, 1.382] {
        shaft(s, c, 0., y, 0.237, 0.089, 0.926, ZINC);
        for x in [-0.429, 0.429] {
            c.box3(s, x, 0.955, 0.182, 0.109, 0.548, 0.226, SLATE, 3.);
            dial(s, at(c, x, y, 0.284), 0.066, TAR);
        }
    }
    c.box3(s, 0., 0.994, 0.327, 0.723, 0.426, 0.018, IVORY, 3.);
    c.box3(s, 0., 1.507, 0.142, 0.688, 0.027, 0.023, ROSE, 74.);
    for j in 1..7 {
        c.box3(s, 0., 0.995 + 0.061 * j as f32, 0.34, 0.719, 0.006, 0.012, DUST, 3.);
    }
    for j in 1..10 {
        c.box3(s, -0.36 + 0.072 * j as f32, 0.995, 0.34, 0.006, 0.423, 0.012, DUST, 3.);
    }
    for (i, p) in ctl::BOTTOM.windows(2).enumerate() {
        let x = -0.354 + i as f32 * 0.059;
        bar(
            s,
            at(c, 0., 0., 0.355),
            [x, 1.02 + 0.36 * p[0]],
            [x + 0.059, 1.02 + 0.36 * p[1]],
            0.016,
            0.014,
            INK,
        );
    }
    // Transducer on its stand with a coiled lead back to the sounder.
    for j in 0..5 {
        f.cyl(
            s,
            1.071,
            0.901 + j as f32 * 0.04,
            -0.201,
            0.202,
            0.035,
            TAR,
            3.,
            16,
            0.202,
            1.,
        );
    }
    f.cyl(s, 1.069, 0.901, 0.207, 0.126, 0.238, ZINC, 3., 12, 0.095, 1.);
    f.cyl(s, 1.069, 1.132, 0.207, 0.081, 0.096, TAR, 3., 12, 0.051, 1.);
    duct(
        s,
        &[
            f.pt(1.069, 1.212, 0.207),
            f.pt(1.054, 1.351, 0.202),
            f.pt(0.994, 1.397, 0.083),
            f.pt(0.993, 1.356, -0.083),
            f.pt(1.029, 1.057, -0.174),
        ],
        0.023,
        TAR,
    );
    duct(s, &[f.pt(1.063, 0.988, -0.335), f.pt(0.706, 1.013, -0.323)], 0.024, TAR);
}

fn press(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., -0.508, 3.832, 0.245, 1.083, IRON, 3.);
    f.box3(s, 0., 0.137, -0.809, 3.135, 2.155, 0.472, STEEL, 3.);
    case(s, at(f, 0., 2.254, -0.862), 3.626, 0.439, 0.816, SLATE);
    ctl::reader(s, at(f, 0., 2.225, -0.049), 1.966, LASER);
    for sign in [-1., 1.] {
        let x = sign * 1.56;
        case(s, at(f, x, 1.267, -1.01), 0.676, 2.376, 1.027, STEEL);
        grille(s, at(f, x, 1.85, 0.017), 0.469, 0.344, 8, ZINC);
        let support = at(f, sign * 1.137, 0., 0.532);
        support.box3(s, 0., 0., 0., 0.416, 0.158, 1.042, IRON, 3.);
        case(s, at(support, 0., 0.452, -0.4), 0.362, 0.773, 0.813, ORANGE);
        for side in [-1., 1.] {
            bar(
                s,
                at(support, 0., 0., side * 0.351),
                [0., 0.663],
                [sign * 0.192, 0.097],
                0.106,
                0.093,
                ORANGE,
            );
        }
        let bearing = f.local(sign * 1.246, 0.541, 0.531, sign * FRAC_PI_2, 1.);
        disc(s, bearing, 0.218, 0.146, IRON, 3., 16);
        disc(s, at(bearing, 0., 0., 0.135), 0.112, 0.066, ZINC, 3., 12);
    }
    shaft(s, f, 0., 0.541, 0.531, 0.108, 2.868, TAR);
    shaft(s, f, 0., 0.541, 0.531, 0.489, 1.898, IVORY);
    for y in [0.551, 0.94, 1.329, 1.718] {
        shaft(s, f, 0., y, -0.287, 0.196, 2.682, ZINC);
        for x in [-1.087, 1.087] {
            shaft(s, f, x, y, -0.287, 0.203, 0.059, TAR);
        }
    }
    // Unwind off the back of the stock, up to the first nip and back to
    // the delivery roller. Printed columns follow the sloping web.
    let paper = |s: &mut MeshStream, a: [f32; 2], b: [f32; 2], printed: bool| {
        let p = |x: f32, k: f32, v: f32| f.pt(x, a[0] + k * (b[0] - a[0]), a[1] + k * (b[1] - a[1]) + v);
        s.quad(
            p(-0.939, 0., 0.),
            p(0.939, 0., 0.),
            p(0.939, 1., 0.),
            p(-0.939, 1., 0.),
            IVORY,
            3.,
            1.,
            None,
        );
        s.quad(
            p(-0.939, 1., 0.),
            p(0.939, 1., 0.),
            p(0.939, 0., 0.),
            p(-0.939, 0., 0.),
            CHALK,
            3.,
            1.,
            None,
        );
        if printed {
            for i in -2..=2 {
                for j in 0..8 {
                    let x = i as f32 * 0.367;
                    let k = j as f32 * 0.116 + 0.036;
                    let t = if i == 1 && j <= 3 { SLATE } else { DUST };
                    s.quad(
                        p(x - 0.152, k, 0.013),
                        p(x + 0.152, k, 0.013),
                        p(x + 0.152, k + 0.063, 0.013),
                        p(x - 0.152, k + 0.063, 0.013),
                        t,
                        3.,
                        1.,
                        None,
                    );
                }
            }
        }
    };
    paper(s, [0.535, 0.041], [1.119, -0.162], false);
    paper(s, [1.11, -0.16], [1.944, -0.043], true);
    shaft(s, f, 0., 1.951, -0.106, 0.069, 2.678, TAR);
    let a = at(f, 1.647, 0., 0.634);
    a.box3(s, 0., 0., 0., 0.506, 1.13, 0.673, STEEL, 3.);
    case(s, at(a, 0., 1.171, -0.375), 0.538, 0.559, 0.716, SHELL);
    crt(s, at(a, 0., 1.233, 0.341), 0.429, 0.292, Image::Trace, CYAN);
    for i in -2..=2 {
        a.box3(
            s,
            i as f32 * 0.079,
            1.005,
            0.357,
            0.065,
            0.044,
            0.054,
            if i == 2 { LASER } else { SLATE },
            3.,
        );
    }
}

fn service(s: &mut MeshStream, f: Frame) {
    for x in [-1.396, 1.396] {
        let b = at(f, x, 0., -0.009);
        b.box3(s, 0., 0., 0., 0.689, 0.924, 0.744, SLATE, 3.);
        for j in 0..4 {
            let g = at(b, 0., 0.106 + j as f32 * 0.187, 0.36);
            g.box3(s, 0., 0., 0., 0.664, 0.176, 0.052, SHELL, 3.);
            g.box3(s, 0., 0.074, 0.046, 0.26, 0.034, 0.051, TAR, 3.);
        }
    }
    f.box3(s, 0., 0.835, 0., 3.487, 0.089, 0.826, CHALK, 3.);
    f.box3(s, 0., 0.095, -0.308, 2.201, 0.749, 0.124, SLATE, 3.);
    f.box3(s, -0.068, 0.775, 0.06, 1.924, 0.068, 0.081, LASER, 74.);
    for x in [-1.477, 0.374] {
        let a = at(f, x, 0.924, -0.069);
        a.box3(s, 0., 0., 0., 0.499, 0.792, 0.584, WOOD, 57.);
        a.box3(s, 0., 0.014, 0.296, 0.466, 0.765, 0.018, TAR, 3.);
        for (y, r) in [(0.231, 0.191), (0.548, 0.103), (0.704, 0.043)] {
            let g = at(a, 0., y, 0.308);
            disc(s, g, r, 0.021, ZINC, 3., 16);
            disc(s, at(g, 0., 0., 0.02), r * 0.897, 0.025, INK, 3., 16);
            disc(s, at(g, 0., 0., 0.046), r * 0.39, 0.029, IRON, 3., 12);
        }
    }
    for j in 0..3 {
        let a = at(f, -0.544, 1.049 + j as f32 * 0.252, -0.365);
        case(s, a, 1.201, 0.251, 0.586, IRON);
        for i in [-1., 1.] {
            let v = at(a, -0.218 + i * 0.161, 0.017, 0.586);
            v.box3(s, 0., -0.072, 0., 0.302, 0.152, 0.034, INK, 3.);
            v.box3(s, 0., -0.056, 0.02, 0.268, 0.116, 0.015, [0.909, 0.446, 0.089], 74.);
            bar(
                s,
                at(v, 0., 0., 0.037),
                [0., -0.056],
                [0.071 * i, 0.04],
                0.012,
                0.014,
                INK,
            );
            dial(s, at(a, 0.302 + i * 0.12, 0., 0.581), 0.081, ZINC);
        }
    }
    let a = at(f, 1.286, 1.223, -0.377);
    case(s, a, 0.791, 0.592, 0.564, SHELL);
    crt(s, at(a, -0.075, 0., 0.566), 0.533, 0.46, Image::Wave, CYAN);
    for y in [-0.147, 0.006, 0.159] {
        dial(s, at(a, 0.266, y, 0.564), 0.061, TAR);
    }
    for (j, c) in [DINER_RED, TAR].into_iter().enumerate() {
        let y = 1.106 + j as f32 * 0.093;
        duct(
            s,
            &[
                f.pt(1.643, y, 0.124),
                f.pt(1.699, 0.977, 0.272),
                f.pt(1.399, 0.946, 0.354),
                f.pt(0.892, 0.963, 0.333),
                f.pt(0.819, 1.117, 0.189),
            ],
            0.014,
            c,
        );
    }
    f.cyl(s, 0.808, 0.924, 0.189, 0.118, 0.219, SLATE, 3., 14, 0.118, 1.);
}

fn arcade(s: &mut MeshStream, f: Frame) {
    for (x, col, glow, image) in [(-0.437, TEAL, ROSE, Image::Vortex), (0.437, PLUM, CYAN, Image::Vector)] {
        let a = at(f, x, 0., 0.);
        a.box3(s, 0., 0., 0., 0.776, 0.116, 0.526, TAR, 3.);
        case(s, at(a, 0., 0.552, -0.28), 0.842, 0.942, 0.524, col);
        case(s, at(a, 0., 1.411, -0.279), 0.833, 0.909, 0.358, SLATE);
        case(s, at(a, 0., 1.776, -0.286), 0.851, 0.294, 0.535, SHELL);
        a.box3(s, 0., 1.698, 0.26, 0.702, 0.159, 0.038, TAR, 3.);
        super::sign_letters(s, a, if x > 0. { "VECTOR" } else { "VORTEX" }, 1.778, 0.29, glow, 0.617);
        crt(s, at(a, 0., 1.319, 0.082), 0.701, 0.538, image, glow);
        case(s, at(a, 0., 0.595, 0.236), 0.239, 0.428, 0.038, TAR);
        for d in [-1., 1.] {
            a.box3(s, d * 0.052, 0.648, 0.279, 0.033, 0.086, 0.016, ORANGE, 74.);
            a.box3(s, d * 0.382, 0.969, 0.111, 0.043, 0.709, 0.197, col, 3.);
        }
        a.cyl(s, -0.168, 1.005, 0.163, 0.017, 0.109, TAR, 3., 8, 0.017, 1.);
        a.cyl(s, -0.168, 1.098, 0.163, 0.044, 0.059, ORANGE, 3., 9, 0.039, 1.);
        for i in 0..3 {
            a.cyl(
                s,
                0.043 + i as f32 * 0.085,
                1.01,
                0.169,
                0.031,
                0.038,
                glow,
                74.,
                8,
                0.031,
                1.,
            );
        }
    }
}
