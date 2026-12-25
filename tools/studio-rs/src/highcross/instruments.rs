//! Central Line. Deep cases, analogue controls, split-flap repeaters.
//! The slab and the equipment rack both stop a shot. Controls are trim.
use super::*;
use crate::landmarks::{
    controls::{case, crt, Image},
    disc,
};
pub(super) const SHELL: Dye = [0.641, 0.66, 0.579];
const GRAPHITE: Dye = [0.174, 0.205, 0.233];
const LIME: Dye = [0.467, 1., 0.394];

pub(super) fn tube(s: &mut MeshStream, f: Frame, id: u8, w: f32) {
    let h = w * 0.78;
    // Chamfered sleeve. The face is set into the bezel, with controls
    // down the right edge and the flyback box behind the chassis.
    f.box3(s, 0., 0.027, -w * 0.16, w * 0.81, h * 0.78, w * 0.15, INK, 0.);
    case(s, run(f, 0., h * 0.5, -w * 0.12, 0.), w, h, w * 0.52, SHELL);
    let q = run(f, -w * 0.042, h * 0.534, w * 0.414, 0.);
    case(s, q, w * 0.766, h * 0.775, 0.049, INK);
    if id == 19 || id == 22 || id == 20 {
        print(s, q, id, 0., -0.25 * h, 0.051, w * 0.666, h * 0.5, true);
    } else {
        crt(
            s,
            run(q, 0., 0., 0.036, 0.),
            w * 0.723,
            h * 0.686,
            match id % 4 {
                1 => Image::Trace,
                2 => Image::Levels,
                3 => Image::Axles,
                _ => Image::Wave,
            },
            if id % 3 == 2 { AMBER } else { LIME },
        );
    }
    for i in 0..2 {
        let f = run(f, w * 0.412, h * (0.664 - 0.183 * i as f32), w * 0.407, 0.);
        disc(s, f, w * 0.052, 0.031, INK, 3., 9);
        disc(s, run(f, 0., 0., 0.025, 0.), w * 0.036, 0.026, STEEL, 3., 9);
    }
    f.box3(s, w * 0.406, h * 0.181, w * 0.415, w * 0.062, h * 0.043, 0.018, LIME, 74.125);
}

fn keys(s: &mut MeshStream, f: Frame, lit: usize) {
    f.box3(s, 0., 0., 0., 0.391, 0.059, 0.346, GRAPHITE, 3.);
    for i in 0..4 {
        for j in 0..4 {
            let idx = i * 4 + j;
            let live = idx == lit || idx == 6;
            let colour = if idx == lit {
                AMBER
            } else if idx == 6 {
                TUBE
            } else if i == 3 {
                OCHRE
            } else {
                SHELL
            };
            f.box3(
                s,
                j as f32 * 0.086 - 0.129,
                0.05,
                i as f32 * 0.075 - 0.118,
                0.072,
                0.037,
                0.06,
                colour,
                if live { 74.125 } else { 0. },
            );
        }
    }
}

pub(super) fn desk(s: &mut MeshStream, f: Frame, screen: u8) {
    f.box3(s, 0., 0., -0.098, 1.75, 0.823, 0.94, TEAL, 115.);
    f.box3(s, 0., 0.815, -0.319, 1.68, 0.451, 0.51, STEEL, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.056, 0., 1.782, 0.111, 0.823, INK, 0.);
    f.box3(s, 0., 0.735, 0., 1.79, 0.112, 1.23, GRAPHITE, 3.);
    f.box3(s, 0., 0.814, 0., 1.794, 0.048, 1.233, SHELL, 0.);
    f.box3(s, 0., 0.742, 0.627, 1.796, 0.058, 0.056, OCHRE, 0.);
    for side in [-1., 1.] {
        f.box3(s, side * 0.831, 0.718, -0.11, 0.099, 0.724, 0.879, TEAL, 115.);
        grille(s, run(f, side * 0.625, 0.19, 0.373, 0.), 0.386, 0.316, 5);
        keys(s, run(f, side * 0.58, 0.871, 0.33, 0.), (screen as usize + if side > 0. { 4 } else { 9 }) % 16);
    }
    // A pair of warm P31 screens above the keyboard in a sloping hood.
    for i in 0..2 {
        let p = run(f, i as f32 * 0.667 - 0.337, 0.873, -0.198, 0.);
        tube(s, p, if i == 1 { screen } else { screen % 4 }, 0.625);
    }
    f.box3(s, 0., 0.864, 0.325, 0.684, 0.084, 0.335, INK, 3.);
    for i in 0..4 {
        f.box3(s, -0.051, 0.935, i as f32 * 0.055 + 0.232, 0.492, 0.032, 0.048, SHELL, 0.);
    }
    f.box3(s, 0.267, 0.91, 0.33, 0.093, 0.061, 0.21, VERMILION, 0.);
}

pub(super) fn diagram(s: &mut MeshStream, f: Frame, id: u8, h: f32) {
    let height = (h - 1.33).clamp(1.44, 2.155);
    let width = height * 1.866;
    let cut = width + 1.18;
    f.box3(s, 0., 0., 0., cut, 0.904, 0.963, GRAPHITE, 115.);
    f.box3(s, 0., 0.884, -0.112, cut - 0.037, height + 0.297, 0.675, TEAL, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.808, 0., cut + 0.121, 0.083, 1.188, INK, 0.);
    f.box3(s, 0., 0.887, 0.603, cut, 0.047, 0.013, OCHRE, 0.);
    let face = run(f, 0., 1.005, 0.313, 0.);
    plate(s, face, id, width, height, true);
    for u in [-1., 1.] {
        let x = u * (width * 0.5 + 0.298);
        f.box3(s, x, 0.995, 0.251, 0.401, height, 0.133, INK, 3.);
        grille(s, run(f, x, 1.066, 0.315, 0.), 0.324, 0.361, 6);
        for i in 0..6 {
            let g = run(f, x, 1.56 + 0.139 * i as f32, 0.336, 0.);
            for (side, c) in [(-0.074, AMBER), (0.074, TUBE)] {
                let on = if side < 0. { i == 4 } else { i % 3 != 0 };
                g.box3(s, side, 0., 0., 0.113, 0.067, 0.041, if on { c } else { STEEL }, if on { 74.125 } else { 0. });
            }
        }
    }
    for i in -2..=2 {
        let x = i as f32 * cut * 0.191;
        grille(s, run(f, x, 0.251, 0.487, 0.), cut * 0.148, 0.28, 5);
        let p = run(f, x, 0.79, -0.488, SOUTH);
        grille(s, p, cut * 0.138, 0.562, 6);
        p.box3(s, 0., 0.664, 0.031, 0.213, 0.123, 0.02, CHALK, 0.);
    }
    batten(s, run(f, 0., height + 1.038, 0.29, 0.), width * 0.71, if id == 19 { TUBE } else { AMBER });
}
