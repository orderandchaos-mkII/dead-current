//! The floodplain's municipal electronics. Local +Z is the face. Text,
//! scales and phosphor live on the mesh and share occlusion with the case.
use super::{disc, Colour};
use crate::catalogue::{palette::*, tint};
use crate::mesh_builder::{Frame, MeshStream};
pub const SHELL: Colour = [0.685, 0.697, 0.642];
pub const CYAN: Colour = [0.08, 0.934, 0.950];
pub const LASER: Colour = [0.996, 0.037, 0.245];
pub const PHOSPHOR: Colour = [0.12, 0.896, 0.428];
pub const ORANGE: Colour = [0.921, 0.274, 0.036];

pub fn at(f: Frame, x: f32, y: f32, z: f32) -> Frame {
    f.local(x, y, z, 0., 1.)
}

// Chamfered ABS or pressed metal case with a raised lip around a flat face.
pub fn case(s: &mut MeshStream, f: Frame, w: f32, h: f32, d: f32, col: Colour) {
    let (a, b) = (w * 0.5, h * 0.5);
    let k = (w.min(h) * 0.137).min(0.166);
    let pts = [
        [-a + k, -b],
        [a - k, -b],
        [a, -b + k],
        [a, b - k],
        [a - k, b],
        [-a + k, b],
        [-a, b - k],
        [-a, -b + k],
    ];
    for i in 0..8 {
        let p = |j: usize, z, scale| f.pt(pts[j % 8][0] * scale, pts[j % 8][1] * scale, z);
        let a = p(i, 0., 1.);
        let b = p(i + 1, 0., 1.);
        let c = p(i + 1, d * 0.90, 1.);
        let e = p(i, d * 0.90, 1.);
        let m = p(i, d, 0.958);
        let n = p(i + 1, d, 0.958);
        s.tri(f.pt(0., 0., 0.), b, a, tint(col, 0.7), 3., 1., None);
        s.quad(a, b, c, e, tint(col, 0.78), 3., 1., None);
        s.quad(e, c, n, m, tint(col, 1.13), 3., 1., None);
        s.tri(f.pt(0., 0., d), m, n, col, 3., 1., None);
    }
}
pub(crate) fn stroke(s: &mut MeshStream, f: Frame, a: [f32; 2], b: [f32; 2], r: f32, colour: Colour) {
    let (dx, dy) = (b[0] - a[0], b[1] - a[1]);
    let half = r * 0.5 / dx.hypot(dy).max(0.0001);
    let pt = |p: [f32; 2], i: f32| f.pt(p[0] - i * dy * half, p[1] + i * dx * half, 0.);
    s.quad(pt(a, -1.), pt(b, -1.), pt(b, 1.), pt(a, 1.), colour, 74., 1., None);
}
#[derive(Clone, Copy, PartialEq)]
pub enum Image {
    Axles,
    Trace,
    Levels,
    Down,
    Route,
    Tide,
    Wave,
    Echo,
    Vortex,
    Vector,
}
pub const BOTTOM: [f32; 13] = [
    0.74, 0.69, 0.65, 0.516, 0.41, 0.213, 0.169, 0.264, 0.41, 0.463, 0.539, 0.62, 0.706,
];
pub fn crt(s: &mut MeshStream, f: Frame, w: f32, h: f32, image: Image, glow: Colour) {
    let glass = [0.018, 0.071, 0.082];
    case(s, f, w, h, 0.049, INK);
    let f = at(f, 0., 0., 0.046);
    case(s, f, w * 0.916, h * 0.884, 0.015, glass);
    let face = at(f, 0., 0., 0.019);
    let line = |s: &mut MeshStream, a: [f32; 2], b: [f32; 2], width, col| {
        let p = |q: [f32; 2]| [(q[0] - 0.5) * w * 0.78, (q[1] - 0.5) * h * 0.71];
        stroke(s, face, p(a), p(b), h * width, col);
    };
    if matches!(image, Image::Vortex | Image::Vector) {
        let vortex = image == Image::Vortex;
        let score = if vortex { "7250" } else { "1840" };
        crate::mesh_builder::sign_letters(s, at(face, w * 0.18, h * 0.30, 0.), score, 0., 0., glow, h);
        let path = |s: &mut MeshStream, points: &[[f32; 2]], width, col| {
            for p in points.windows(2) {
                line(s, p[0], p[1], width, col);
            }
        };
        for x in [0.09, 0.215, 0.34] {
            path(s, &[[x - 0.044, 0.84], [x, 0.96], [x + 0.044, 0.84]], 0.023, GOLD);
        }
        if vortex {
            // Hexagonal tunnel, a banking ship and its tracer.
            let rim = [
                [0.02, 0.40], [0.21, 0.74], [0.59, 0.74], [0.78, 0.40],
                [0.59, 0.06], [0.21, 0.06], [0.02, 0.40],
            ];
            let ring = |r: f32| rim.map(|[x, y]| [0.40 + (x - 0.40) * r, 0.40 + (y - 0.40) * r]);
            let core = ring(0.22);
            for i in 0..6 {
                line(s, rim[i], core[i], 0.014, tint(glow, 0.55));
            }
            for outline in [rim, ring(0.55), core] {
                path(s, &outline, 0.021, glow);
            }
            path(s, &[[0.76, 0.27], [0.98, 0.15], [0.87, 0.13], [0.84, 0.01], [0.76, 0.27]], 0.031, GOLD);
            line(s, [0.71, 0.29], [0.62, 0.33], 0.021, CYAN);
        } else {
            // Mountain pass, road markings and a low coupe seen from behind.
            path(s, &[
                [0., 0.50], [0.12, 0.68], [0.17, 0.61], [0.26, 0.75],
                [0.43, 0.46], [0.57, 0.46], [0.75, 0.72], [0.89, 0.55], [1., 0.67],
            ], 0.024, glow);
            for d in [-1., 1.] {
                line(s, [0.5 + d * 0.07, 0.46], [0.5 + d * 0.48, 0.01], 0.032, glow);
                line(s, [0.5 + d * 0.07, 0.46], [0.5 + d * 0.50, 0.36], 0.018, glow);
                let x = 0.5 + d * 0.115;
                line(s, [x - 0.039, 0.115], [x + 0.039, 0.115], 0.043, LASER);
            }
            line(s, [0.50, 0.42], [0.50, 0.34], 0.023, GOLD);
            path(s, &[
                [0.32, 0.04], [0.32, 0.17], [0.40, 0.27], [0.60, 0.27],
                [0.68, 0.17], [0.68, 0.04], [0.32, 0.04],
            ], 0.027, GOLD);
            line(s, [0.32, 0.17], [0.68, 0.17], 0.022, GOLD);
        }
        return;
    }
    if image == Image::Down {
        for y in [0.49, 0.95] {
            line(s, [0.14, y], [0.5, y - 0.39], 0.087, glow);
            line(s, [0.5, y - 0.39], [0.86, y], 0.087, glow);
        }
        return;
    }
    for j in 0..7 {
        let y = j as f32 / 6.;
        line(s, [0., y], [1., y], 0.009, tint(glow, 0.122));
    }
    if matches!(image, Image::Wave | Image::Echo) {
        for i in 1..9 {
            let x = i as f32 * 0.1;
            line(s, [x, 0.], [x, 1.], 0.009, tint(glow, 0.123));
        }
        let echo = image == Image::Echo;
        if echo {
            line(s, [0.5, 0.], [0.5, 1.], 0.013, GOLD);
            line(s, [0.444, 0.169], [0.556, 0.169], 0.025, GOLD);
        }
        let n = if echo { 12 } else { 48 };
        let point = |i: usize| {
            let x = i as f32 / n as f32;
            [
                x,
                if echo {
                    BOTTOM[i]
                } else {
                    0.5 + 0.334 * (x * std::f32::consts::TAU * 3.25).sin()
                },
            ]
        };
        for i in 0..n {
            line(s, point(i), point(i + 1), 0.029, glow);
        }
        return;
    }
    if image == Image::Axles {
        let cab = [
            [0.04, 0.563],
            [0.04, 0.773],
            [0.114, 0.919],
            [0.25, 0.919],
            [0.25, 0.563],
            [0.04, 0.563],
        ];
        let box_outline = [
            [0.275, 0.563],
            [0.275, 0.968],
            [0.96, 0.968],
            [0.96, 0.563],
            [0.275, 0.563],
        ];
        for shape in [cab.as_slice(), box_outline.as_slice()] {
            for p in shape.windows(2) {
                line(s, p[0], p[1], 0.018, glow);
            }
        }
        for x in [0.14, 0.331, 0.76, 0.879] {
            let hub = at(face, (x - 0.5) * w * 0.78, -0.015 * h, 0.004);
            disc(s, hub, h * 0.049, 0.004, glow, 74., 10);
            disc(s, at(hub, 0., 0., 0.005), h * 0.025, 0.004, glass, 3., 8);
        }
    }
    if matches!(image, Image::Trace | Image::Route) {
        let trace = [
            0.52, 0.53, 0.773, 0.927, 0.31, 0.43, 0.37, 0.183, 0.62, 0.69, 0.883, 0.48, 0.46,
        ];
        let route = [
            0.13, 0.13, 0.13, 0.31, 0.31, 0.31, 0.31, 0.79, 0.79, 0.79, 0.66, 0.66, 0.66,
        ];
        let data = if image == Image::Trace { trace } else { route };
        for (i, p) in data.windows(2).enumerate() {
            let x = i as f32 / 12.;
            line(s, [x, p[0]], [x + 1. / 12., p[1]], 0.033, glow);
            if image == Image::Route && i % 2 == 1 {
                line(s, [x, p[0] - 0.055], [x, p[0] + 0.055], 0.081, GOLD);
            }
        }
    } else if image == Image::Tide {
        for i in 0..13 {
            let y = (i as f32 + 0.5) / 13.;
            line(
                s,
                [0.17, y],
                [0.76, y],
                0.034,
                if i == 11 {
                    LASER
                } else if i <= 6 {
                    glow
                } else {
                    tint(glow, 0.18)
                },
            );
            line(s, [0.01, y], [0.09, y], 0.017, CHALK);
        }
        line(s, [0.82, 0.462], [0.977, 0.503], 0.025, GOLD);
        line(s, [0.82, 0.462], [0.977, 0.421], 0.025, GOLD);
    } else {
        for (i, y) in [0.26, 0.61, 0.4, 0.84, 0.68, 0.91, 0.48].into_iter().enumerate() {
            let x = (i as f32 + 0.5) / 7.;
            line(
                s,
                [x, 0.016],
                [x, y * if image == Image::Axles { 0.36 } else { 0.95 }],
                if image == Image::Axles { 0.068 } else { 0.089 },
                glow,
            );
        }
    }
}
pub fn grille(s: &mut MeshStream, f: Frame, w: f32, h: f32, ribs: usize, col: Colour) {
    f.box3(s, 0., -h * 0.5, 0., w, h, 0.034, TAR, 3.);
    for i in 0..ribs {
        let dy = h / ribs as f32;
        f.box3(
            s,
            0.,
            -h * 0.5 + (i as f32 + 0.22) * dy,
            0.021,
            w * 0.935,
            dy * 0.46,
            0.037,
            col,
            3.,
        );
    }
}
pub fn reader(s: &mut MeshStream, f: Frame, w: f32, c: Colour) {
    let h = (w * 0.26).clamp(0.115, 0.32);
    case(s, f, w, h, 0.137, TAR);
    f.box3(s, 0., -h * 0.114, 0.135, w * 0.59, h * 0.245, 0.024, c, 74.);
    for x in [-0.405, 0.405] {
        disc(s, at(f, w * x, 0., 0.135), h * 0.163, 0.019, c, 74., 8);
    }
}
