//! Small, shallow fixtures from the four interior studies. Use only a
//! continuous section of backing wall with space to stand in front of it.
use super::{Frame, MeshStream};
use crate::catalogue::{palette::*, tint};
use crate::footprint::{Rect, SHELL};
use crate::landmarks::{bar, disc};
use crate::wfc_solver::{world_to_local_xf, SolvedBuilding};
use glam::vec2;
use std::f32::consts::{PI, TAU};

fn mount(b: &SolvedBuilding) -> Option<Frame> {
    let mut best = None;
    let mut score = 0.;
    let mut inspect = |x: f32, z: f32, yaw: f32, thickness: f32| {
        let f = Frame::new(x, 1.56, z, yaw, 1.).local(0., 0., thickness, 0., 1.);
        let [cx, _, cz] = f.pt(0., 0., 0.55);
        let station = Rect::new(vec2(cx, cz), yaw, vec2(1.08, 0.55));
        if b.stairs.is_some_and(|r| r.separation(station) < 0.25) {
            return;
        }
        let mut clearance = 5.0f32;
        for p in &b.interior_props {
            if p.y > 2.4 {
                continue;
            }
            let [px, pz] = world_to_local_xf(&b.xform, p.wx, p.wz);
            let r = Rect::new(
                vec2(px, pz),
                p.angle - b.xform.angle,
                vec2(p.bounds[0], p.bounds[2]) * 0.5 * p.scale,
            );
            clearance = clearance.min(station.separation(r));
        }
        if clearance < 0.04 {
            return;
        }
        // Prefer a panel visible from an entrance.
        let approach = b
            .edges
            .iter()
            .filter(|e| e.has_door)
            .map(|e| {
                let v = station.to_local(vec2(e.wx, e.wz));
                v.y / (0.9 + v.x.abs()) / (1. + v.length() * 0.15)
            })
            .fold(0.0f32, f32::max);
        let rank = clearance.min(1.) + approach;
        if rank > score {
            score = rank;
            best = Some(f);
        }
    };
    for e in &b.edges {
        let ticket_window = b.spec.landmark == Some("weighbridge") && e.module == "wall_window";
        if !e.has_door
            && (ticket_window || matches!(e.module, "factory_window" | "blank_service" | "party_wall"))
        {
            inspect(e.wx, e.wz, (e.dir.dx as f32).atan2(e.dir.dz as f32) + PI, SHELL);
        }
    }
    for p in b.partitions.iter().filter(|p| !p.has_door) {
        for turn in [0., PI] {
            inspect(p.wx, p.wz, (p.dir.dx as f32).atan2(p.dir.dz as f32) + turn, 0.09);
        }
    }
    best
}

// Maximum projection into the room is less than the player's radius.
// No new furniture, pickups or interaction prompts are introduced.
type Paint = [f32; 3];
const ORANGE: Paint = [0.98, 0.30, 0.049];
const BRASS: Paint = [0.79, 0.45, 0.13];
fn face(f: Frame, x: f32, y: f32, z: f32) -> Frame {
    f.local(x, y, z, 0., 1.)
}
fn radial(r: f32, a: f32) -> [f32; 2] {
    [r * a.cos(), r * a.sin()]
}
fn rim(s: &mut MeshStream, f: Frame, r: f32, w: f32, colours: &[Paint]) {
    for i in 0..24 {
        let a = i as f32 * TAU / 24.;
        let b = (i + 1) as f32 * TAU / 24.;
        bar(
            s,
            f,
            radial(r, a),
            radial(r, b),
            w,
            0.064,
            colours[i / 3 % colours.len()],
        );
    }
}
fn dial(s: &mut MeshStream, f: Frame, angle: f32) {
    disc(s, f, 0.42, 0.054, CREAM, 3., 24);
    disc(s, face(f, 0., 0., 0.054), 0.36, 0.021, INK, 3., 24);
    let glass = face(f, 0., 0., 0.08);
    for i in 0..19 {
        let a = PI * (i as f32 / 13. - 0.19);
        bar(
            s,
            glass,
            radial(if i % 3 == 0 { 0.24 } else { 0.29 }, a),
            radial(0.34, a),
            0.018,
            0.013,
            CHALK,
        );
    }
    bar(s, glass, [0., 0.], radial(0.29, angle), 0.034, 0.045, GOLD);
    disc(s, glass, 0.069, 0.047, BRASS, 3., 8);
}

fn tickets(s: &mut MeshStream, f: Frame) {
    // On the clerk's side a backing plate bridges the window jambs.
    f.box3(s, 0., -0.59, 0., 2.22, 1.19, 0.046, WOOD, 57.);
    f.box3(s, 0., -0.47, 0.042, 2.09, 0.94, 0.094, OXIDE, 3.);
    dial(s, face(f, -0.54, 0., 0.093), 0.89);
    for i in 0..3 {
        let x = 0.09 + i as f32 * 0.25;
        f.box3(s, x, -0.04, 0.109, 0.212, 0.13, 0.06, BRASS, 3.);
        f.box3(s, x, -0.23, 0.144, 0.158, 0.259, 0.012, CHALK, 13.);
        f.box3(s, x, -0.10, 0.154, 0.106, 0.011, 0.016, SLATE, 3.);
    }
    bar(
        s,
        face(f, 0., 0., 0.11),
        [0.8, -0.19],
        [1.02, 0.37],
        0.047,
        0.054,
        BRASS,
    );
    disc(s, face(f, 1.02, 0.37, 0.1), 0.072, 0.077, IRON, 3., 8);
    f.box3(s, 0.34, 0.28, 0.12, 0.31, 0.063, 0.082, [0.87, 0.46, 0.11], 74.);
}

// The quay gauge feeds a chart behind the customs door. Its last reading
// is still on the paper. The drum and pen sit inside the instrument lip.
fn tide_recorder(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., -0.59, 0.053, 2.16, 1.18, 0.107, CREAM, 3.);
    f.box3(s, 0.46, -0.52, 0.11, 1.18, 1.04, 0.069, IRON, 3.);
    dial(s, face(f, -0.61, 0.09, 0.109), 0.83);
    disc(s, face(f, -0.85, -0.406, 0.11), 0.106, 0.07, BRASS, 3., 12);
    disc(s, face(f, -0.85, -0.406, 0.18), 0.065, 0.025, MINT, 74., 12);
    for y in [-0.46, 0.39] {
        f.box3(s, 0.42, y, 0.161, 0.99, 0.075, 0.11, BRASS, 3.);
    }
    let paper = face(f, 0.42, 0., 0.16);
    paper.box3(s, 0., -0.39, 0., 0.94, 0.78, 0.041, CHALK, 13.);
    for k in -4i32..=4 {
        let q = k as f32 * 0.096;
        paper.box3(s, q, -0.388, 0.022, 0.006, 0.776, 0.005, TEAL, 3.);
        if k.abs() < 4 {
            paper.box3(s, 0., q, 0.022, 0.935, 0.006, 0.005, TEAL, 3.);
        }
    }
    let ink = face(paper, 0., 0., 0.032);
    let trace = |k: i32| [-0.466 + k as f32 * 0.034, -0.17 * (k as f32 * PI / 6.).sin()];
    for k in 0..24 {
        bar(s, ink, trace(k), trace(k + 1), 0.017, 0.012, DINER_RED);
    }
    bar(
        s,
        face(paper, 0., 0., 0.053),
        trace(24),
        [0.55, 0.09],
        0.039,
        0.025,
        OXIDE,
    );
    disc(s, face(paper, 0.55, 0.09, 0.042), 0.056, 0.042, BRASS, 3., 8);
}

fn scope(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., -0.46, 0.052, 2.12, 0.92, 0.112, BRINE, 3.);
    f.box3(s, -0.57, -0.26, 0.114, 0.78, 0.58, 0.045, INK, 3.);
    let trace = face(f, -0.91, 0.03, 0.148);
    let mut last = [0., 0.];
    for (i, y) in [0.07, 0.01, -0.04, 0.06, 0.17, 0.13, -0.12, -0.04, 0.03, 0., 0.018]
        .into_iter()
        .enumerate()
    {
        let pt = [(i + 1) as f32 * 0.062, y];
        bar(s, trace, last, pt, 0.018, 0.018, MINT);
        last = pt;
    }
    for i in 0..6 {
        for j in -1..=1 {
            let port = face(f, -0.01 + i as f32 * 0.18, j as f32 * 0.21, 0.109);
            disc(s, port, 0.068, 0.04, BRASS, 3., 8);
            disc(s, face(port, 0., 0., 0.041), 0.042, 0.012, INK, 3., 8);
        }
    }
    for (x, y, n) in [(0., 0.21, 3), (0.36, 0., 3), (0.71, 0.21, 1)] {
        let at = |i: f32| [x + i * 0.018 * n as f32, y - 0.37 * (PI * i * 0.10).sin()];
        for i in 0..10 {
            bar(
                s,
                face(f, 0., 0., 0.17),
                at(i as f32),
                at((i + 1) as f32),
                0.027,
                0.026,
                GOLD,
            );
        }
    }
}

fn valve(s: &mut MeshStream, f: Frame, pump: bool) {
    let wheel = face(f, -0.28, 0., 0.18);
    for side in [-1., 1.] {
        let c = if pump {
            if side < 0. {
                ORANGE
            } else {
                CREAM
            }
        } else {
            BRASS
        };
        let x = side * 0.81;
        f.box3(s, x, 0., 0.074, 0.14, 0.79, 0.146, c, 3.);
        bar(s, face(f, 0., 0., 0.077), [0., 0.], [x, 0.], 0.14, 0.143, c);
        disc(s, face(f, x, 0., 0.), 0.129, 0.168, IRON, 3., 12);
    }
    for i in 0..6 {
        bar(
            s,
            wheel,
            [0., 0.],
            radial(0.415, i as f32 * TAU / 6.),
            0.052,
            0.045,
            DINER_RED,
        );
    }
    rim(s, wheel, 0.415, 0.10, &[DINER_RED]);
    disc(s, face(wheel, 0., 0., -0.167), 0.108, 0.21, BRASS, 3., 10);
    if pump {
        f.box3(s, 0.44, -0.51, 0.088, 0.27, 1.18, 0.18, SLATE, 3.);
        f.box3(s, 0.44, -0.46, 0.18, 0.14, 0.71, 0.022, [0.18, 0.58, 0.4], 74.);
        for i in 0..7 {
            f.box3(
                s,
                0.51,
                -0.36 + i as f32 * 0.14,
                0.2,
                0.115,
                0.02,
                0.02,
                CHALK,
                3.,
            );
        }
    } else {
        for (x, c) in [(0.5, DINER_RED), (0.86, MINT)] {
            f.box3(s, x, 0.20, 0.087, 0.31, 0.33, 0.18, INK, 3.);
            disc(s, face(f, x, 0.365, 0.18), 0.105, 0.039, c, 74., 12);
        }
        f.box3(s, 0., -0.71, 0.017, 2.15, 0.19, 0.045, INK, 3.);
        for i in -4..=4 {
            let x = i as f32 * 0.228;
            bar(
                s,
                face(f, 0., 0., 0.049),
                [x - 0.071, -0.71],
                [x + 0.071, -0.52],
                0.12,
                0.013,
                GOLD,
            );
        }
    }
}

fn levels(s: &mut MeshStream, f: Frame) {
    f.box3(s, -0.21, -0.56, 0.046, 1.53, 1.16, 0.11, SLATE, 3.);
    for (i, amount) in [0.86, 0.63, 0.49, 0.31, 0.55].into_iter().enumerate() {
        let x = -0.79 + i as f32 * 0.29;
        f.box3(s, x, -0.43, 0.11, 0.19, 0.93, 0.056, INK, 3.);
        f.box3(s, x, -0.41, 0.153, 0.14, amount, 0.035, [0.86, 0.32, 0.10], 74.);
        for y in [0.46, -0.43] {
            f.box3(s, x, y, 0.14, 0.227, 0.05, 0.072, BRASS, 3.);
        }
    }
    disc(s, face(f, 0.82, 0.28, 0.02), 0.22, 0.14, BRASS, 3., 14);
    bar(
        s,
        face(f, 0., 0., 0.129),
        [0.68, 0.05],
        [0.81, -0.39],
        0.044,
        0.04,
        SLATE,
    );
    f.box3(s, 0.81, -0.51, 0.13, 0.12, 0.24, 0.116, OXIDE, 3.);
}

fn life_rings(s: &mut MeshStream, f: Frame) {
    for y in [-0.22, 0.12, 0.48] {
        f.box3(s, 0., y, 0.047, 2.16, 0.092, 0.10, WOOD, 57.);
    }
    for (x, col) in [(-0.36, ORANGE), (0.54, BRASS)] {
        rim(s, face(f, x, 0., 0.16), 0.34, 0.16, &[col, CREAM]);
        f.box3(s, x, 0.31, 0.099, 0.08, 0.22, 0.2, IRON, 3.);
    }
    bar(
        s,
        face(f, 0., 0., 0.12),
        [-1.08, -0.72],
        [-0.84, 0.71],
        0.058,
        0.045,
        BRASS,
    );
}

fn pennants(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0.82, 0.072, 2.18, 0.053, 0.17, BRASS, 3.);
    for sign in [-1., 1.] {
        let c = face(f, sign * 0.52, 0.12, 0.105);
        for side in [-1., 1.] {
            let edge = side * 0.396;
            let col = if side > 0. { OXIDE } else { BRINE };
            s.quad(
                c.pt(0., -0.41, 0.),
                c.pt(edge, -0.83, 0.),
                c.pt(edge, 0.72, 0.),
                c.pt(0., 0.72, 0.),
                col,
                13.,
                1.,
                None,
            );
        }
        for i in 0..8 {
            let a = i as f32 * PI / 4.;
            let tip = radial(if i % 2 == 0 { 0.33 } else { 0.224 }, a);
            let base = radial(0.061, a + PI * 0.5);
            s.tri(
                c.pt(tip[0], 0.15 + tip[1], 0.02),
                c.pt(base[0], 0.15 + base[1], 0.02),
                c.pt(-base[0], 0.15 - base[1], 0.02),
                CREAM,
                3.,
                1.,
                None,
            );
        }
    }
    f.box3(s, 0., -0.81, 0.105, 2.02, 0.08, 0.224, WOOD, 57.);
    for j in -3..=3 {
        let x = j as f32 * 0.25;
        f.cyl(s, x, -0.73, 0.14, 0.064, 0.14, BRASS, 3., 8, 0.073, 1.);
        f.cyl(
            s,
            x,
            -0.59,
            0.14,
            0.034,
            0.071,
            [0.98, 0.40, 0.116],
            74.,
            6,
            0.004,
            1.,
        );
    }
}

fn hatches(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0.67, 0.066, 2.14, 0.11, 0.127, TEAL, 3.);
    for x in [-0.69, 0., 0.69] {
        f.box3(s, x, -0.62, 0.041, 0.654, 1.18, 0.102, BRINE, 3.);
        f.box3(s, x, -0.57, 0.103, 0.55, 1.07, 0.063, CHALK, 55.);
        f.box3(s, x, 0.17, 0.139, 0.38, 0.19, 0.044, [0.24, 0.47, 0.55], 74.);
        f.box3(s, x - 0.26, -0.36, 0.145, 0.073, 0.31, 0.06, OXIDE, 3.);
        f.box3(s, x - 0.133, -0.21, 0.17, 0.33, 0.069, 0.072, DINER_RED, 3.);
    }
}

fn keys(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., -0.54, 0.033, 1.99, 1.12, 0.077, TAR, 3.);
    for i in -1..=1 {
        f.box3(
            s,
            0.,
            i as f32 * 0.522 - 0.02,
            0.104,
            2.04,
            0.074,
            0.19,
            WOOD,
            57.,
        );
    }
    for i in 0..6 {
        let x = i as f32 * 0.39 - 0.975;
        f.box3(s, x, -0.51, 0.08, 0.051, 1.075, 0.16, WOOD, 57.);
        if i == 5 {
            break;
        }
        for j in [0, 1] {
            if (i, j) == (2, 0) {
                continue;
            }
            let at = face(f, x + 0.199, 0.32 - j as f32 * 0.52, 0.126);
            disc(s, at, 0.055, 0.047, BRASS, 3., 8);
            bar(s, at, [0., 0.], [-0.04, -0.21], 0.036, 0.036, BRASS);
            let col = if (i + j) % 2 == 0 { DINER_RED } else { GOLD };
            bar(s, at, [0.012, -0.09], [0.118, -0.223], 0.116, 0.05, col);
        }
    }
}

// Trade fixtures use the four-panel study in trade-inside.png. They
// share the same mounting envelope as the valve and recorder.
fn blades(s: &mut MeshStream, f: Frame) {
    for y in [-0.48, 0.46] {
        f.box3(s, 0., y, 0.05, 2.16, 0.1, 0.11, WOOD, 57.);
    }
    for i in -1..=1 {
        let x = i as f32 * 0.69;
        let c = if i == 0 { ORANGE } else { ZINC };
        let p = face(f, x, 0., 0.084);
        p.box3(s, 0., 0., 0., 0.08, 0.491, 0.142, IRON, 3.);
        disc(s, p, 0.271, 0.074, c, 3., 24);
        for k in 0..24 {
            let a = k as f32 * TAU / 24.;
            let b = a + TAU / 24.;
            let pt = |r: f32, t: f32| p.pt(r * t.cos(), r * t.sin(), 0.074);
            s.tri(
                pt(0.27, a),
                pt(0.322, b),
                pt(0.27, b),
                tint(c, 1.24),
                3.,
                1.,
                None,
            );
            if k % 6 == 3 {
                let [u, v] = radial(0.191, a);
                disc(s, face(p, u, v, 0.075), 0.024, 0.002, INK, 3., 8);
            }
        }
        disc(s, face(p, 0., 0., 0.075), 0.072, 0.039, BRASS, 3., 12);
        disc(s, face(p, 0., 0., 0.114), 0.038, 0.033, SLATE, 3., 6);
    }
}

fn samples(s: &mut MeshStream, f: Frame) {
    for side in [-1., 1.] {
        f.box3(s, side * 0.992, -0.59, 0.06, 0.095, 1.25, 0.124, IRON, 3.);
        f.box3(s, 0., side * 0.596 - 0.047, 0.084, 2.12, 0.094, 0.113, SLATE, 3.);
    }
    for (i, c) in [ORANGE, TEAL, CREAM].into_iter().enumerate() {
        let x = (i as f32 - 1.) * 0.607;
        f.cyl(s, x, -0.55, 0.112, 0.032, 1.12, BRASS, 3., 8, 0.032, 1.);
        f.box3(s, x, -0.11, 0.088, 0.357, 0.477, 0.173, c, 13.);
        for k in 0..9 {
            let y = -0.08 + k as f32 * 0.047;
            bar(
                s,
                face(f, x, y, 0.176),
                [-0.175, -0.032],
                [0.175, 0.044],
                0.024,
                0.018,
                tint(c, 0.74),
            );
        }
        for y in [-0.158, 0.37] {
            f.box3(s, x, y, 0.099, 0.44, 0.052, 0.202, BRASS, 3.);
        }
        for n in 0..3 {
            let hook = (i * 3 + n) as f32 * 0.204 - 0.816;
            disc(s, face(f, hook, -0.58, 0.142), 0.035, 0.076, BRASS, 3., 8);
            // Cross the centre yarn over the lighter threads.
            let end = if n == 1 { -hook } else { hook };
            bar(
                s,
                face(f, 0., 0., 0.201 + 0.007 * i as f32),
                [x - 0.101 + 0.1 * n as f32, -0.126],
                [end, -0.578],
                0.016,
                0.014,
                c,
            );
        }
    }
}

fn hoppers(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0.037, 0.045, 2.15, 0.21, 0.096, WOOD, 57.);
    for (i, h) in [0.26, 0.17, 0.081].into_iter().enumerate() {
        let p = face(f, (i as f32 - 1.) * 0.691, 0., 0.10);
        p.box3(s, 0., -0.12, 0., 0.599, 0.666, 0.196, BRINE, 3.);
        p.box3(s, 0., 0.526, 0., 0.64, 0.061, 0.23, OXIDE, 3.);
        p.box3(s, 0., 0.011, 0.105, 0.32, 0.412, 0.026, BRASS, 3.);
        p.box3(s, 0., 0.034, 0.12, 0.264, 0.368, 0.013, INK, 3.);
        p.box3(s, 0., 0.035, 0.13, 0.259, h, 0.013, GOLD, 13.);
        // Folded zinc cheeks around the narrower dispensing throat.
        let point = |k: f32, t: f32| p.pt(k * (0.095 + t * 0.205), -0.412 + t * 0.3, 0.06 + 0.037 * t);
        s.quad(
            point(-1., 0.),
            point(1., 0.),
            point(1., 1.),
            point(-1., 1.),
            ZINC,
            3.,
            1.,
            None,
        );
        for k in [-1., 1.] {
            s.quad(
                point(k, 0.),
                point(k, 1.),
                p.pt(k * 0.3, -0.112, -0.09),
                p.pt(k * 0.095, -0.412, -0.06),
                IRON,
                3.,
                1.,
                None,
            );
        }
        p.box3(s, 0., -0.494, 0., 0.195, 0.091, 0.13, SLATE, 3.);
        p.box3(s, 0., -0.61, 0.064, 0.027, 0.15, 0.04, BRASS, 3.);
        p.box3(s, 0., -0.632, 0.079, 0.181, 0.041, 0.06, OCHRE, 3.);
    }
}

pub(super) fn equipment(s: &mut MeshStream, b: &SolvedBuilding) {
    let Some(key) = b.spec.landmark else { return };
    let Some(f) = mount(b) else { return };
    match key {
        "weighbridge" => tickets(s, f),
        "bonded_stores" => tide_recorder(s, f),
        "relay_09" => scope(s, f),
        "pump_house" | "red_sluice" => valve(s, f, key == "pump_house"),
        "drain_works" => levels(s, f),
        "ferry_shed" => life_rings(s, f),
        "tide_chapel" => pennants(s, f),
        "cold_bunker" => hatches(s, f),
        "pine_lodge" => keys(s, f),
        "spindle_works" => samples(s, f),
        "saw_mill" => blades(s, f),
        "tithe_barn" => hoppers(s, f),
        _ => (),
    }
}

// The live plans must all yield a usable wall, even after a street,
// a staircase, the room type or a stack of shelving changes.
#[test]
fn fitted_stations() {
    let mut seen = std::collections::BTreeSet::new();
    for (district, _) in crate::raids::ROTATION {
        let world = crate::wfc_solver::solve_scene(&crate::raids::make(district));
        for b in &world.buildings {
            let Some(key) = b.spec.landmark else { continue };
            let f = mount(b).expect(key);
            let mut mesh = MeshStream::with_capacity(128);
            equipment(&mut mesh, b);
            assert!(!mesh.verts.is_empty(), "{key}");
            assert!(seen.insert(key));
            for v in &mesh.verts {
                let [x, y, z] = v.pos;
                let depth = (x - f.ox) * f.sn + (z - f.oz) * f.cs;
                assert!(
                    (-0.03..=0.25).contains(&depth) && y > 0.6 && y < 2.6,
                    "{key} beyond wall at {x}, {y}, {z} ({depth})"
                );
            }
        }
    }
    assert_eq!(seen.len(), 13);
}
