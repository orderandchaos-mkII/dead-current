//! Street construction sections. Width runs along the kerb. A is the
//! footprint bearing in degrees, +Z faces the carriageway at zero.
//! Jobs are grouped by precinct in edges.rs, with breaks at actual doors,
//! junctions, loading bays, sightlines, and the network of accessible stops.
use super::*;
use Piece::*;

#[derive(Clone, Copy, PartialEq)]
pub(super) enum Piece {
    Bed,
    Hedge,
    Screen,
    Apron,
    Rail,
    Vent,
    Grid,
    Dock,
    Pipe,
    Booth,
    Pod,
    Van,
    Cab,
    Bank,
    Apron2,
    Crib,
    Mail,
    Paver,
    Twin,
    Ramp,
    Yard,
    Hut,
    Works,
    Splitter,
    Lorry,
    Coach,
    Baffle,
    Bunk,
    Back,
}
pub(super) type Placement = (Piece, f32, f32, f32);

fn sizes(k: Piece) -> [f32; 3] {
    match k {
        Bed => [6.94, 1.33, 1.304],
        Hedge => [5.27, 1.476, 1.702],
        Screen => [7.22, 0.61, 1.898],
        Apron => [7.622, 0.831, 1.276],
        Rail => [5.68, 0.619, 1.261],
        Vent => [5.81, 1.465, 1.786],
        Grid => [3.088, 1.106, 2.198],
        Dock => [5.649, 1.716, 1.295],
        Pipe => [8.61, 1.39, 1.782],
        Booth => [2.784, 1.047, 2.652],
        Pod => [6.418, 2.47, 2.676],
        Van => [5.13, 2.177, 2.494],
        Cab => [4.825, 2.109, 1.707],
        Bank => [3.973, 1.949, 1.646],
        Apron2 => [4.118, 0.96, 1.255],
        Crib => [4.73, 1.62, 1.644],
        Mail => [2.613, 0.747, 1.74],
        Paver => [3.4, 0.748, 1.264],
        Twin => [2.691, 1.681, 1.68],
        Ramp => [8.514, 2.692, 2.61],
        Yard => [12.66, 4.62, 4.641],
        Hut => [5.829, 3.433, 3.21],
        Works => [5.22, 0.931, 1.922],
        Splitter => [8.932, 1.678, 1.742],
        Lorry => [7.682, 2.582, 3.54],
        Coach => [10.48, 2.54, 3.13],
        Baffle => [8.488, 0.837, 1.977],
        Bunk => [7.008, 2.127, 2.64],
        Back => [6.092, 1.15, 1.77],
    }
}

fn district(x: f32, z: f32) -> u8 {
    if z < -156. {
        if x < -94. {
            0
        } else {
            1
        }
    } else if z < -43. {
        2
    } else if z < 84. {
        3
    } else if z < 189. || (x < 86. && z < 272.) {
        4
    } else {
        5
    }
}

// The drifts on sheltered planters also break the straight concrete
// silhouette against a pale wall. The soil and stone are the actual cover.
fn garden(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, key: u32, green: bool) {
    let rock = if green { tint(STEEL, 1.14) } else { CEMENT };
    f.box3(s, 0., 0., 0., w - 0.106, h, d - 0.05, rock, 113.);
    if !green {
        // Raised soil at the back retains the wind screen behind the bench.
        f.box3(s, 0., h, -0.263, 4.258, 0.479, 0.615, CEMENT, 113.);
        if !s.recording() {
            f.box3(s, 0., h + 0.443, -0.263, 4.404, 0.101, 0.764, STEEL, 3.);
        }
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.058, 0., w, 0.214, d, STEEL, 113.);
    f.box3(s, 0., h - 0.129, 0., w, 0.147, d, if green { RIM } else { CHALK }, 113.);
    f.box3(s, 0., h + 0.022, 0., w - 0.25, 0.038, d - 0.259, INK, 0.);
    for i in 1..4 {
        f.box3(s, w * (i as f32 * 0.25 - 0.5), 0.244, 0., 0.021, h - 0.36, d - 0.039, INK, 0.);
    }
    for j in 0..11 {
        let n = key.wrapping_add(j * 11239);
        let x = (j as f32 - 5.) * (w - 0.873) / 10.;
        let height = 0.156 + 0.213 * ((n >> 4) % 11) as f32 / 10.;
        let p = run(f, x, h + 0.023, (n % 5) as f32 * 0.099 + if green { -0.195 } else { 0.062 }, n as f32 * 0.005);
        let c = if green { [0.154, 0.273, 0.203] } else { [0.308, 0.312, 0.181] };
        p.cyl(s, 0., 0., 0., 0.36, height, tint(c, 0.747 + 0.076 * ((n >> 3) % 8) as f32), 0., 5, 0.197, 1.);
    }
}

fn plinth(s: &mut MeshStream, f: Frame, k: Piece, w: f32, d: f32, h: f32, key: u32) {
    let yellow = matches!(k, Paver | Apron2);
    let granite = matches!(k, Apron | Screen);
    let colour = if granite { [0.324, 0.384, 0.412] } else { CEMENT };
    let slope = if yellow { 0.265 } else { 0.192 };
    f.box3(s, 0., 0., 0., w, h, d - slope, colour, 113.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., w + 0.01, 0.275, d, colour, 113.);
    f.box3(s, 0., 0.271, 0., w, 0.147, d - 0.098, tint(colour, 1.07), 113.);
    f.box3(s, 0., h - 0.122, 0., w + 0.017, 0.163, d - 0.109, if granite { RIM } else { tint(colour, 0.803) }, 113.);
    for side in [-1., 1.] {
        let u = side * (w * 0.5 - 0.214);
        let col = if yellow {
            OCHRE
        } else if k == Screen {
            STEEL
        } else {
            VERMILION
        };
        f.box3(s, u, 0.465, 0., 0.176, h - 0.612, d - slope + 0.018, col, 0.);
        f.box3(s, u, h - 0.325, 0., 0.179, 0.064, d - slope + 0.023, CHALK, 0.);
    }
    if k == Screen {
        let cut = w * 0.243;
        for x in [-cut, 0., cut] {
            f.box3(s, x, 0.45, 0., 0.041, h - 0.55, d - 0.161, STEEL, 3.);
        }
        plate(s, run(f, cut * 0.5, 0.623, d * 0.5 - 0.051, 0.), 24 + (key % 8) as u8, 0.68, 0.949, false);
    } else if k == Rail || k == Apron {
        f.box3(s, 0., h + 0.116, 0., w - 0.53, 0.057, 0.077, STEEL, 3.);
        for i in [-1., 0., 1.] {
            f.box3(s, i * (w * 0.5 - 0.35), h, 0., 0.064, 0.158, 0.066, STEEL, 3.)
        }
    }
}

fn service(s: &mut MeshStream, f: Frame, k: Piece, w: f32, d: f32, h: f32, key: u32, accent: Dye) {
    let mail = k == Mail;
    let casing = if mail {
        VERMILION
    } else if k == Vent {
        CEMENT
    } else {
        tint(STEEL, 0.798 + 0.142 * (key % 5) as f32)
    };
    f.box3(s, 0., 0., 0., w - 0.104, h, d - 0.133, casing, if k == Vent { 113. } else { 115. });
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., w, 0.291, d, CEMENT, 113.);
    f.box3(s, 0., h - 0.116, 0., w + 0.013, 0.137, d, STEEL, 3.);
    let p = run(f, 0., 0., d * 0.5 - 0.039, 0.);
    match k {
        Vent => {
            for side in [-1., 1.] {
                let g = run(f, 0., 0.428, side * (d * 0.5 - 0.065), if side > 0. { 0. } else { SOUTH });
                grille(s, run(g, -0.464, 0., 0., 0.), w - 1.464, h - 0.734, 7);
                g.box3(s, w * 0.5 - 0.583, 0., 0., 0.738, h - 0.727, 0.09, STEEL, 115.);
            }
            p.box3(s, 0., h - 0.277, 0., w - 0.232, 0.056, 0.045, accent, 0.);
            plate(s, run(p, w * 0.5 - 0.59, 0.9, 0.088, 0.), 40, 0.547, 0.271, false);
        }
        Mail => {
            for i in -2..=2 {
                let x = i as f32 * 0.447;
                p.box3(s, x, 0.456, 0., 0.434, 0.68, 0.029, TEAL, 3.);
                p.box3(s, x, 1.016, 0.032, 0.34, 0.048, 0.092, INK, 3.);
            }
            plate(s, run(p, 0., 1.21, 0.005, 0.), 44, 0.682, 0.327, false);
        }
        Grid => {
            for side in [-1., 1.] {
                let g = run(p, side * 0.732, 0.38, 0., 0.);
                g.box3(s, 0., 0., 0., 1.381, 1.621, 0.05, if key % 2 == 0 { TEAL } else { STEEL }, 115.);
                g.box3(s, -side * 0.502, 0.681, 0.047, 0.087, 0.314, 0.099, INK, 3.);
                grille(s, run(g, 0., 0.196, 0.022, 0.), 1.04, 0.301, 4);
            }
            plate(s, run(p, -0.762, 1.32, 0.046, 0.), if key % 3 == 1 { 45 } else { 40 }, 0.686, 0.33, false);
            p.box3(
                s,
                0.796,
                1.511,
                0.034,
                0.184,
                0.073,
                0.036,
                if key % 3 == 0 { TUBE } else { OCHRE },
                if key % 3 == 0 { 74.125 } else { 0. },
            );
        }
        // Cast flood tanks line the south side of the relief road.
        _ => {
            for i in [-1., 0., 1.] {
                f.box3(s, i * 1.472, 0.263, 0., 0.097, h - 0.3, d - 0.02, INK, 3.);
            }
            grille(s, run(p, -0.727, 0.501, 0.012, 0.), 1.14, 0.686, 6);
            plate(s, run(p, 0.814, 0.771, 0.026, 0.), if key % 2 == 1 { 35 } else { 41 }, 0.654, 0.321, false);
            f.box3(s, 0., h - 0.244, 0., w - 0.063, 0.083, d - 0.081, accent, 0.);
        }
    }
}
// Compact, boxy fleet body. The cowl, roof and both windshields share
// a folded profile. Use the doors and bumpers as parking contact points.
fn fleet(s: &mut MeshStream, f: Frame, van: bool, key: u32) {
    let paint = [
        [0.723, 0.641, 0.458],
        [0.322, 0.44, 0.425],
        [0.561, 0.262, 0.193],
        [0.353, 0.433, 0.48],
        [0.623, 0.647, 0.59],
        [0.26, 0.261, 0.285],
    ][key as usize % 6];
    let (w, d) = if van { (5.03, 2.047) } else { (4.71, 1.973) };
    let x = w * 0.5;
    let z = d * 0.5;
    let mid = if van { -0.21 } else { -0.157 };
    let b = if van { 4.326 } else { 2.836 };
    let sill = if van { 1.32 } else { 1.006 };
    let roof = if van { 2.469 } else { 1.707 };
    f.box3(s, 0., 0.203, 0., w, sill - 0.203, d, paint, 3.);
    f.box3(
        s,
        mid,
        sill - 0.051,
        0.,
        b,
        roof - sill,
        d - 0.19,
        if van { paint } else { INK },
        if van { 115. } else { 119. },
    );
    if s.recording() {
        return;
    }
    f.box3(s, mid, roof - 0.086, 0., b + 0.047, 0.112, d - 0.124, paint, 3.);
    f.box3(s, 0., sill - 0.131, 0., w + 0.012, 0.098, d + 0.032, tint(paint, 1.1), 3.);
    f.box3(s, 0., 0.346, 0., w + 0.072, 0.136, d + 0.026, INK, 3.);
    let cab = mid + b * 0.5;
    let mut corners = [[0.; 3]; 4];
    for side in [-1., 1.] {
        let tail = side < 0.;
        let u = side * (x + 0.026);
        f.box3(s, u, 0.546, 0., 0.067, 0.212, 1.856, INK, 0.);
        for sign in [-1., 1.] {
            f.box3(
                s,
                u + side * 0.024,
                0.566,
                sign * 0.673,
                0.082,
                0.158,
                0.427,
                if tail { [0.7, 0.081, 0.046] } else { CHALK },
                0.,
            );
            f.box3(s, u + side * 0.025, 0.569, sign * 0.874, 0.084, 0.156, 0.081, OCHRE, 0.);
        }
        f.box3(s, u + side * 0.049, 0.398, 0., 0.022, 0.124, 0.434, if tail { OCHRE } else { CHALK }, 0.);
        let g = run(f, 0., 0., side * z, if tail { SOUTH } else { 0. });
        let radius = if van { 0.421 } else { 0.358 };
        for k in [-1., 1.] {
            let p = run(g, k * (x - 0.833), radius, -0.168, 0.);
            crate::landmarks::disc(s, p, radius, 0.226, INK, 0., 9);
            crate::landmarks::disc(s, run(p, 0., 0., 0.232, 0.), radius * 0.545, 0.016, STEEL, 3., 8);
        }
        let win = run(f, cab - 0.625, sill, side * (z - 0.085), if tail { SOUTH } else { 0. });
        win.box3(s, 0., 0., 0., 1.024, roof - sill - 0.112, 0.048, INK, 119.);
        win.box3(s, 0.134 * side, -0.193, 0.118, 0.179, 0.046, 0.092, INK, 3.);
        win.box3(s, 0.404 * side, 0.036, 0.146, 0.227, 0.139, 0.21, STEEL, 3.);
        if van {
            g.box3(s, -side * 0.949, 0.764, 0., 2.893, 1.523, 0.09, paint, 115.);
            g.box3(s, -side * 0.951, 1.556, 0.059, 2.851, 0.139, 0.031, if key % 3 == 0 { TEAL } else { OCHRE }, 0.);
            if key % 4 != 0 {
                plate(
                    s,
                    run(g, -side * 0.984, 0.872, 0.09, 0.),
                    [34, 36, 44, 35][key as usize % 4],
                    1.069,
                    0.521,
                    false,
                );
            }
        } else {
            g.box3(s, -side * 0.299, 0.922, -0.077, 0.089, 0.617, 0.083, paint, 3.);
            g.box3(s, 0., 0.548, 0.012, w - 0.306, 0.083, 0.029, STEEL, 3.);
        }
        let i = if tail { 0 } else { 2 };
        corners[i] = f.pt(cab + 0.323, sill - 0.016, side * (z - 0.071));
        corners[i + 1] = f.pt(cab - 0.089, roof - 0.036, side * (z - 0.112));
        s.tri(corners[i], corners[i + 1], f.pt(cab - 0.084, sill - 0.044, side * (z - 0.061)), paint, 3., 1., None);
    }
    s.quad(corners[2], corners[0], corners[1], corners[3], [0.137, 0.213, 0.244], 119., 1., None);
}

fn street_press(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, key: u32, area: u8) {
    f.box3(s, 0., 0., 0., w - 0.14, h, d - 0.194, TEAL, 115.);
    if s.recording() {
        return;
    }
    let page = 24 + [5, 2, 7, 0, 3, 6][area as usize];
    f.box3(s, 0., 0., 0., w, 0.469, d, CEMENT, 113.);
    f.box3(s, 0., h - 0.117, 0., w + 0.114, 0.153, d + 0.071, STEEL, 3.);
    let p = run(f, 0., 0., d * 0.5 - 0.031, 0.);
    for side in [-1., 1.] {
        let id = if side > 0. { page } else { 24 + ((page - 24) + 1 + (key % 7) as u8) % 8 };
        plate(s, run(p, side * 0.614, 0.711, 0., 0.), id, 1.064, 1.484, false);
    }
    if key % 3 == 1 {
        batten(s, run(p, 0., 2.341, 0.008, 0.), 1.813, if area == 4 { AMBER } else { TUBE })
    }
    grille(s, run(f, 0., 0.848, -d * 0.5 + 0.069, SOUTH), 1.79, 0.454, 4);
}

fn freight(s: &mut MeshStream, f: Frame, k: Piece, w: f32, d: f32, h: f32, key: u32) {
    if k == Pod {
        let paint = [TEAL, STEEL, [0.563, 0.204, 0.092], [0.651, 0.431, 0.189]][key as usize % 4];
        f.box3(s, 0., 0., 0., w - 0.056, h, d - 0.096, paint, 115.);
        if !s.recording() {
            for v in [-1., 1.] {
                f.box3(s, v * (w * 0.5 - 0.068), 0., 0., 0.199, h + 0.08, d, STEEL, 3.);
                f.box3(s, 0., if v < 0. { 0.096 } else { h - 0.18 }, 0., w, 0.156, d, STEEL, 3.);
            }
            for i in -9..=9 {
                f.box3(s, i as f32 * 0.298, 0.225, 0., 0.146, h - 0.459, d - 0.027, tint(paint, 1.07), 115.);
            }
            for x in [-0.955, -0.169, 0.169, 0.955] {
                f.box3(s, w * 0.5 + 0.026, 0.223, x, 0.093, h - 0.484, 0.056, RIM, 3.);
            }
            plate(s, run(f, w * 0.38, 1.603, d * 0.5 + 0.031, 0.), 39, 0.932, 0.462, false);
        }
    } else if k == Pipe {
        f.box3(s, 0., 0., 0., w, 0.639, d, STEEL, 113.);
        let parts = run(f, -w * 0.5, 0., 0., EAST);
        for i in 0..2 {
            let y = 0.872 + i as f32 * 0.605;
            let g = run(parts, 0., y, 0., 0.);
            if s.recording() {
                f.box3(s, 0., y - 0.298, 0., w, 0.597, 0.689, INK, 3.);
                continue;
            }
            crate::landmarks::disc(s, g, 0.309, w, if i == 0 { STEEL } else { [0.496, 0.281, 0.156] }, 3., 9);
            for end in [0.067, 3.116, 5.38, w - 0.259] {
                crate::landmarks::disc(s, run(g, 0., 0., end, 0.), 0.367, 0.155, INK, 3., 9);
            }
        }
        if !s.recording() {
            for end in [0.51, w - 0.511] {
                parts.box3(s, 0., 0.327, end, 1.19, 1.686, 0.193, STEEL, 115.);
                parts.box3(s, 0., 1.348, end, 1.22, 0.276, 0.213, OCHRE, 0.);
            }
        }
    } else if k == Works {
        f.box3(s, 0., 0., 0., w - 0.171, h, d * 0.38, STEEL, 115.);
        if s.recording() {
            return;
        }
        for x in [-2.34, 0., 2.34] {
            f.box3(s, x, 0., 0., 0.471, 0.374, d, CEMENT, 113.);
            f.box3(s, x, 0.287, 0., 0.183, h - 0.156, d * 0.478, OCHRE, 3.);
        }
        f.box3(s, 0., 1.361, 0., w, 0.179, d * 0.44, CHALK, 0.);
        plate(s, run(f, 1.194, 0.673, d * 0.25, 0.), 40, 1.076, 0.531, false);
    } else {
        let n = if k == Twin { 2 } else { 3 };
        for j in 0..n {
            let p = run(f, ((j as f32 + 0.5) / n as f32 - 0.5) * w, 0., 0., 0.);
            let span = w / n as f32;
            let top = if k == Dock {
                if j == (key % 3) as i32 {
                    h
                } else {
                    h + 0.519
                }
            } else if j == 1 {
                h * 0.861
            } else {
                h
            };
            let col = if k == Twin { TEAL } else { [0.486, 0.323, 0.191] };
            p.box3(
                s,
                0.,
                0.,
                0.,
                span - 0.067,
                top,
                d - 0.074,
                tint(col, 0.928 + (j % 2) as f32 * 0.242),
                if k == Twin { 115. } else { 0. },
            );
            if s.recording() {
                continue;
            }
            p.box3(s, 0., 0., 0., span - 0.013, 0.189, d - 0.026, STEEL, 3.);
            p.box3(s, 0., top - 0.111, 0., span - 0.019, 0.129, d, if k == Twin { INK } else { tint(col, 1.347) }, 3.);
            for a in [-0.289, 0.289] {
                p.box3(s, a * span, 0.154, 0., 0.065, top - 0.107, d + 0.017, if k == Twin { STEEL } else { INK }, 3.);
            }
            if k == Twin {
                p.box3(s, 0., top - 0.488, 0., span * 0.431, 0.147, d - 0.048, INK, 0.);
            }
            if k == Crib {
                p.box3(s, 0., 0.68, 0., span + 0.011, 0.053, d - 0.052, INK, 0.);
            }
        }
    }
}

fn pump(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, area: u8, key: u32) {
    let col = if area == 1 || area == 3 { TEAL } else { STEEL };
    f.box3(s, 0., 0., 0., w, h, d, tint(CEMENT, 0.75 + 0.072 * (key % 6) as f32), if area == 1 { 114. } else { 113. });
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., w + 0.132, 0.511, d + 0.131, STEEL, 113.);
    f.box3(s, 0., h - 0.203, 0., w + 0.357, 0.234, d + 0.389, INK, 115.);
    f.box3(s, 0., h + 0.02, 0., w + 0.376, 0.079, d + 0.4, col, 3.);
    for end in [-1., 1.] {
        let g = run(f, 0., 0., end * (d * 0.5 + 0.086), if end > 0. { 0. } else { SOUTH });
        g.box3(s, 0., 0.591, 0., w + 0.013, 0.117, 0.212, if area == 3 { VERMILION } else { OCHRE }, 0.);
        if end < 0. || key % 3 == 1 {
            for sign in [-1., 1.] {
                grille(s, run(g, sign * w * 0.207, h * 0.418, 0., 0.), w * 0.366, h * 0.257, 8);
            }
        } else {
            g.box3(s, 0., 0.024, 0., 2.477, 2.487, 0.146, col, 115.);
            grille(s, run(g, 0., 0.052, 0.111, 0.), 2.274, 2.298, 14);
            plate(s, run(g, -1.935, 1.293, 0.057, 0.), if area == 5 { 34 } else { 40 }, 0.968, 0.469, false);
            if key % 2 == 1 {
                batten(s, run(g, 0., 2.55, 0.34, 0.), 1.625, AMBER)
            }
        }
    }
    if w > 9. {
        let g = run(f, 0.237 * w, 0., 0., 0.);
        g.box3(s, 0., h, 0., 3.182, 1.656, 2.529, STEEL, 115.);
        grille(s, run(g, 0., h + 0.214, 1.317, 0.), 2.736, 1.171, 7);
        for i in [0.82, 1.23] {
            duct(s, run(g, i, h + 1.25, 0., 0.), 2.49, 0.161, STEEL);
        }
    }
}
// The last replacement coach shares a cab width, headlamp group and
// wheel with the short wheelbase lorries from the wholesale market.
fn coachwork(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, bus: bool, area: u8, key: u32) {
    use crate::landmarks::disc;
    let (x, z) = (w * 0.5, d * 0.5);
    let stripe = if bus { TEAL } else { [VERMILION, TEAL, OCHRE, STEEL][key as usize % 4] };
    let cab = if bus { CHALK } else { [RIM, [0.288, 0.363, 0.439], [0.58, 0.295, 0.178], OCHRE][key as usize % 4] };
    let l = if bus { w } else { 2.249 };
    let body = run(f, x - l * 0.5, 0., 0., 0.);
    let tail = run(f, -1.18, 0., 0., 0.);
    f.box3(s, 0., 0.423, 0., w - 0.131, 0.594, d - 0.318, INK, 3.);
    body.box3(s, 0., 0.576, 0., l, 0.988, d - 0.07, cab, 115.);
    body.box3(s, 0., 1.554, 0., l - 0.095, 1.201, d - 0.136, STEEL, 119.);
    if !bus {
        tail.box3(s, 0., 0.965, 0., w - 2.464, h - 0.973, d - 0.076, CHALK, 115.);
    }
    if s.recording() {
        return;
    }
    body.box3(s, 0., 2.702, 0., l - 0.053, 0.267, d - 0.097, cab, 115.);
    body.box3(s, 0., 1.349, 0., l + 0.02, 0.193, d - 0.035, stripe, 0.);
    if bus {
        body.box3(s, 0., 2.948, 0., l - 0.136, 0.149, d - 0.246, STEEL, 3.);
        body.box3(s, -1.772, 3.096, 0., 3.217, 0.278, 1.583, RIM, 3.);
        for i in 0..12 {
            f.box3(s, ((i as f32 / 11.) - 0.5) * (w - 0.214), 1.532, 0., 0.087, 1.201, d - 0.095, INK, 3.);
        }
        // Twin doors by the front axle, an emergency exit in the middle.
        for a in [x - 0.745, -0.951] {
            f.box3(s, a, 0.367, z - 0.081, 1.209, 2.445, 0.147, INK, 0.);
            for u in [-0.282, 0.282] {
                f.box3(s, a + u, 0.914, z - 0.021, 0.481, 1.661, 0.046, STEEL, 119.);
                f.box3(s, a + u, 0.648, z + 0.019, 0.467, 0.037, 0.049, CHALK, 3.);
            }
        }
        grille(s, run(f, -x, 0.863, 0., -EAST), 1.779, 0.427, 4);
    } else {
        for i in [-1., 1.] {
            body.box3(s, i * (l * 0.5 - 0.107), 1.514, 0., 0.125, 1.295, d - 0.085, cab, 3.);
            tail.box3(s, i * (x - 1.326), 0.966, 0., 0.166, h - 0.959, d, STEEL, 3.);
        }
        tail.box3(s, 0., h - 0.149, 0., w - 2.41, 0.176, d, STEEL, 3.);
        tail.box3(s, 0., 1.138, 0., w - 2.392, 0.256, d - 0.04, stripe, 3.);
        let latch = run(f, -x + 0.038, 1.025, 0., -EAST);
        for a in [-0.926, -0.164, 0.164, 0.926] {
            latch.box3(s, a, 0.049, 0., 0.084, h - 1.177, 0.096, STEEL, 3.);
            latch.box3(s, a, 0.588, 0.07, 0.167, 0.139, 0.068, INK, 0.);
        }
        latch.box3(s, 0., 0., 0., 0.039, h - 1.089, 0.067, INK, 0.);
    }
    let front = run(f, x, 0., 0., EAST);
    grille(s, run(front, 0., 0.735, 0.029, 0.), 1.178, 0.594, 5);
    front.box3(s, 0., 1.554, -0.045, 0.071, 1.198, 0.043, INK, 0.);
    for end in [-1., 1.] {
        let back = end < 0.;
        let edge = run(f, if back { -x } else { x }, 0., 0., if back { -EAST } else { EAST });
        edge.box3(s, 0., 0.456, 0., d - 0.016, 0.226, 0.153, STEEL, 3.);
        edge.box3(s, 0., 0.469, 0.09, 0.548, 0.157, 0.044, if back { OCHRE } else { CHALK }, 0.);
        for a in [-1., 1.] {
            edge.box3(s, a * 0.899, 0.671, 0.021, 0.494, 0.241, 0.08, INK, 0.);
            edge.box3(s, a * 0.837, 0.711, 0.053, 0.299, 0.172, 0.046, if back { VERMILION } else { RIM }, 0.);
            edge.box3(s, a * 1.065, 0.711, 0.057, 0.098, 0.172, 0.057, OCHRE, 0.);
        }
        let side = run(f, 0., 0., end * z, if back { SOUTH } else { 0. });
        side.box3(s, end * (x - 0.293), 2.187, 0.046, 0.061, 0.103, 0.449, STEEL, 3.);
        side.box3(s, end * (x - 0.34), 1.917, 0.228, 0.18, 0.393, 0.124, INK, 0.);
        side.box3(s, 0., 0.773, -0.127, w - 1.8, 0.151, 0.144, INK, 3.);
        for (i, a) in [x - 1.509, -x + 1.316, -x + 2.495].into_iter().enumerate() {
            if i == 2 && bus {
                continue;
            }
            let rim = run(side, end * a, 0.493, -0.347, 0.);
            disc(s, rim, 0.489, 0.366, INK, 0., 10);
            disc(s, run(rim, 0., 0., 0.362, 0.), 0.268, 0.051, STEEL, 3., 9);
            disc(s, run(rim, 0., 0., 0.409, 0.), 0.125, 0.063, RIM, 3., 7);
        }
        if !bus {
            let id = match area {
                1 => 36,
                3 => 44,
                5 => 34,
                _ => 39,
            };
            plate(s, run(side, -end * 1.091, 1.967, -0.016, 0.), id, 1.724, 0.835, false);
            side.box3(s, end * (x - 1.725), 1.108, -0.028, 0.236, 0.079, 0.08, STEEL, 0.);
        }
    }
}

// Louvred wind breaks at the health campus and a short form on the
// estate stairs. The divider version has a broad foot and reflector ends.
fn windscreen(s: &mut MeshStream, f: Frame, k: Piece, w: f32, d: f32, h: f32, accent: Dye) {
    let island = k == Splitter;
    let core = if island { 0.54 } else { 0.414 };
    let height = if island { 0.748 } else { 0.894 };
    f.box3(s, 0., 0., 0., w - 0.107, height, d - 0.108, CEMENT, 113.);
    f.box3(
        s,
        0.,
        height,
        0.,
        w - 0.663,
        h - height,
        core,
        if k == Back { CEMENT } else { STEEL },
        if k == Back { 113. } else { 115. },
    );
    if s.recording() {
        return;
    }
    let tint = if island { OCHRE } else { accent };
    f.box3(s, 0., 0.022, 0., w, 0.241, d, STEEL, 113.);
    f.box3(s, 0., height - 0.147, 0., w, 0.168, d, RIM, 113.);
    f.box3(s, 0., h - 0.061, 0., w - 0.568, 0.118, core + 0.172, tint, 3.);
    let count = if island { 6 } else { 4 };
    for i in 0..=count {
        let a = (i as f32 / count as f32 - 0.5) * (w - 0.749);
        f.box3(s, a, height, 0., 0.124, h - height + 0.023, core + 0.182, STEEL, 3.);
    }
    if k == Baffle || island {
        for i in 0..4 {
            f.box3(s, 0., height + (i as f32 + 0.522) * (h - height) / 4., 0., w - 0.709, 0.086, core + 0.092, RIM, 3.);
        }
    }
    if island {
        for side in [-1., 1.] {
            let end = run(f, side * (w * 0.5 - 0.21), 0.1, 0., EAST * side);
            end.box3(s, 0., 0., 0., 0.974, 1.26, 0.347, INK, 3.);
            for y in [0.78, 1.053] {
                end.box3(s, 0., y, 0.147, 0.746, 0.158, 0.089, CHALK, 3.);
            }
        }
    }
}

// Closed produce stands have a folding canvas hood, slatted metal front,
// integral counter, end hinges and a grease pencil stock card.
fn stall(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, area: u8, key: u32) {
    let col = [TEAL, [0.458, 0.179, 0.098], [0.257, 0.312, 0.176], STEEL][key as usize % 4];
    f.box3(s, 0., 0., -0.085, w - 0.133, h - 0.137, d - 0.201, col, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., w, 0.188, d, INK, 3.);
    let g = run(f, 0., 0., d * 0.5 - 0.139, 0.);
    for side in [-1., 1.] {
        let a = side * (w * 0.5 - 0.197);
        g.box3(s, a, 0.166, 0., 0.216, h - 0.334, 0.194, STEEL, 3.);
        grille(s, run(g, side * 1.581, 0.864, 0., 0.), 2.946, 1.389, 10);
        for y in [0.477, 1.979] {
            g.box3(s, a, y, 0.086, 0.356, 0.149, 0.066, RIM, 0.);
        }
    }
    g.box3(s, 0., 0.753, 0.115, w - 0.245, 0.116, 0.265, STEEL, 3.);
    f.box3(s, 0., h - 0.219, 0., w, 0.24, d, INK, 115.);
    f.box3(s, 0., h - 0.041, 0., w + 0.172, 0.092, d + 0.216, col, 115.);
    for i in -6..=6 {
        let x = i as f32 * 0.528;
        g.box3(s, x, 2.254, 0.128, 0.529, 0.341, 0.22, if i % 2 == 0 { RIM } else { col }, 0.);
    }
    plate(s, run(g, 2.067, 1.132, 0.143, 0.), if area == 3 { 44 } else { 39 }, 0.84, 0.407, false);
}

// Short data records keep these placements editable in metres.
// Weather volumes use the same roofs as the collision model.
use super::edges::FRONTAGES;
const GRADE: f32 = 0.065;

// The waist of a raised hedge is a solid street structure. The leaves
// above its rim belong to the same wind and sight system as wild privet.
pub(crate) fn hedge_roots() -> impl Iterator<Item = [f32; 3]> {
    let [width, _, height] = sizes(Hedge);
    FRONTAGES.iter().filter(|p| p.0 == Hedge).flat_map(move |&(_, x, z, a)| {
        let bed = Frame::new(x, GRADE, z, a.to_radians(), 1.);
        (0..7).map(move |i| {
            let along = (i as f32 - 3.) * (width - 0.94) / 6.;
            bed.pt(along, height + 0.04, if i % 2 == 0 { 0.1 } else { -0.1 })
        })
    })
}

pub(super) fn build(s: &mut MeshStream) {
    for &(k, x, z, a) in FRONTAGES {
        let [w, d, h] = sizes(k);
        let f = Frame::new(x, GRADE, z, a.to_radians(), 1.);
        let area = district(x, z);
        let accent = [OCHRE, TEAL, RIM, VERMILION, OCHRE, VERMILION][area as usize];
        let key = crate::wfc_solver::hash_int((x * 10. + z * 17.) as i32);
        match k {
            Bed | Hedge => garden(s, f, w, d, h, key, k == Hedge),
            Screen | Apron | Rail | Apron2 | Paver => plinth(s, f, k, w, d, h, key),
            Vent | Grid | Mail | Bank => service(s, f, k, w, d, h, key, accent),
            Booth => street_press(s, f, w, d, h, key, area),
            Cab | Van => fleet(s, f, k == Van, key),
            Pod | Works | Twin | Crib | Dock | Pipe => freight(s, f, k, w, d, h, key),
            Coach | Lorry => coachwork(s, f, w, d, h, k == Coach, area, key),
            Baffle | Back | Splitter => windscreen(s, f, k, w, d, h, accent),
            Bunk => stall(s, f, w, d, h, area, key),
            Ramp | Yard | Hut => pump(s, f, w, d, h, area, key),
        }
    }
}
pub(super) fn shelter() -> impl Iterator<Item = [f32; 5]> {
    FRONTAGES.iter().filter_map(|&(k, x, z, a)| {
        let [w, d, _] = sizes(k);
        matches!(k, Ramp | Yard | Hut).then_some([x, z, w, d, a.to_radians()])
    })
}
