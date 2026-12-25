//! The civic avenue. A long view needs a fixed horizon and a succession
//! of human-sized objects which get smaller against it. The light masts
//! and zebra are kept out of the track of turning traffic.
use super::*;
use crate::landmarks::{bar, disc};
const JUNCTIONS: [f32; 8] = [-380., -244., -156., -46., 83., 172., 270., 384.];

fn paint(s: &mut MeshStream, f: Frame, x: f32, z: f32, w: f32, d: f32, dye: Dye) {
    if s.recording() {
        return;
    }
    let (a, b, c, d) = (x - w * 0.5, z - d * 0.5, x + w * 0.5, z + d * 0.5);
    let pt = |x, z| f.pt(x, 0.153, z);
    s.quad(pt(a, b), pt(a, d), pt(c, d), pt(c, b), dye, 0., 0., None);
}

const HEADS: [(f32, f32); 3] = [(-9.21, 6.98), (-5.39, 6.98), (0., 3.78)];
const RED: f32 = 0.343 + 2. * 0.469;
fn mast(z: f32, side: f32) -> Frame {
    Frame::new(side * 12.54, 0., z + side * 13.513, if side > 0. { 0. } else { SOUTH }, 1.)
}

// A narrow red lens shines in one direction only. Export its optical
// centre with its facing so the renderer can see it through the rain.
pub(crate) fn signals() -> impl Iterator<Item = ([f32; 3], u8)> {
    JUNCTIONS.into_iter().flat_map(|z| {
        [-1., 1.].into_iter().flat_map(move |side| {
            let f = mast(z, side);
            HEADS.into_iter().map(move |(x, h)| (f.pt(x, h - 1.493 + RED, 0.51), u8::from(side > 0.)))
        })
    })
}
fn signal(s: &mut MeshStream, f: Frame) {
    // One real collision post. A pair of pressed hoods and the walk
    // button hang above it, leaving the entire footway clear at the heel.
    f.box3(s, 0., 0.094, 0., 0.338, 0.61, 0.331, STEEL, 3.);
    f.cyl(s, 0., 0.668, 0., 0.117, 6.279, STEEL, 3., 10, 0.073, 1.);
    if s.recording() {
        return;
    }
    bar(s, f, [0., 6.269], [-5.16, 6.881], 0.143, 0.138, STEEL);
    bar(s, f, [-5.16, 6.881], [-9.61, 6.881], 0.123, 0.126, STEEL);
    bar(s, f, [0., 6.875], [-3.96, 6.73], 0.048, 0.06, INK);
    f.box3(s, 0., 0.931, 0.14, 0.255, 0.44, 0.15, OCHRE, 3.);
    disc(s, run(f, 0., 1.16, 0.226, 0.), 0.079, 0.049, INK, 0., 12);
    for (x, h) in HEADS {
        let p = run(f, x, h - 1.493, 0.224, 0.);
        p.box3(s, 0., 0., 0., 0.636, 1.59, 0.207, INK, 3.);
        p.box3(s, 0., 0.073, -0.067, 0.511, 1.479, 0.421, STEEL, 3.);
        p.box3(s, 0., 0.107, 0.14, 0.474, 1.396, 0.07, INK, 0.);
        for i in 0..3 {
            let y = 0.343 + i as f32 * 0.469;
            let hit = i == 2;
            disc(s, run(p, 0., y, 0.175, 0.), 0.194, 0.069, STEEL, 3., 10);
            disc(
                s,
                run(p, 0., y, 0.246, 0.),
                0.163,
                0.028,
                if hit { STOP } else { INK },
                if hit { 74. } else { 0. },
                12,
            );
            p.box3(s, 0., y + 0.187, 0.26, 0.469, 0.052, 0.408, INK, 0.);
        }
    }
}

fn refuge(s: &mut MeshStream, z: f32, flip: f32, box_end: bool) {
    let f = Frame::new(0., 0.134, z, if flip > 0. { 0. } else { SOUTH }, 1.);
    f.box3(s, 0., 0., 0., 1.74, 0.187, 12.5, CEMENT, 113.);
    let lip = if box_end { 1.472 } else { 1.078 };
    for side in [-1., 1.] {
        f.box3(s, 0., 0., side * 6.32, 1.19, 0.183, 0.29, CHALK, 113.);
        f.box3(s, 0., 0.177, side * 5.369, 0.45, 0.985, 0.431, STEEL, 3.);
        if !s.recording() {
            f.box3(s, 0., 0.795, side * 5.369, 0.473, 0.217, 0.459, OCHRE, 0.);
            f.box3(s, 0., 1.063, side * 5.369, 0.483, 0.103, 0.461, CHALK, 0.);
        }
    }
    for i in 0..2 {
        let p = run(f, 0., 0.142, -2.452 + i as f32 * 3.13, 0.);
        p.box3(s, 0., 0., 0., 1.17, lip, 2.83, CEMENT, 113.);
        if s.recording() {
            continue;
        }
        p.box3(s, 0., lip - 0.092, 0., 1.286, 0.158, 2.95, STEEL, 113.);
        p.box3(s, 0., lip + 0.048, 0., 1.057, 0.042, 2.742, INK, 0.);
        for x in [-0.334, 0.334] {
            for j in 0..8 {
                let h = 0.13 + 0.08 * ((i + j * 7) % 5) as f32;
                p.cyl(s, x, lip + 0.074, -1.08 + j as f32 * 0.28, 0.013, h, [0.368, 0.367, 0.23], 0., 4, 0.044, 1.);
            }
        }
    }
    if box_end {
        cabinet(s, run(f, 0., 0.13, 3.82, EAST));
    }
}

pub(super) fn cabinet(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 1.339, 0.302, 0.871, CEMENT, 113.);
    f.box3(s, 0., 0.241, 0., 1.18, 1.648, 0.765, TEAL, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 1.857, 0., 1.329, 0.128, 0.891, STEEL, 3.);
    for x in [-0.286, 0.286] {
        f.box3(s, x, 0.364, 0.381, 0.543, 1.389, 0.047, STEEL, 3.);
        grille(s, run(f, x, 0.473, 0.411, 0.), 0.393, 0.344, 5);
    }
    plate(s, run(f, -0.283, 1.326, 0.424, 0.), 40, 0.437, 0.211, false);
    f.box3(s, 0.293, 1.518, 0.428, 0.167, 0.053, 0.049, TUBE, 74.);
    f.box3(s, 0.01, 1.104, 0.432, 0.237, 0.072, 0.082, INK, 0.);
}

pub(super) fn build(s: &mut MeshStream) {
    let f = Frame::new(0., 0., 0., 0., 1.);
    for z in JUNCTIONS {
        for side in [-1., 1.] {
            let p = Frame::new(0., 0., z, if side > 0. { 0. } else { SOUTH }, 1.);
            for i in 0..20 {
                let x = (i as f32 - 9.5) * 1.108;
                paint(s, p, x, 10.55, 0.583, 3.87, tint(CHALK, 0.77 + (i % 3) as f32 * 0.068));
            }
            paint(s, p, 5.966, 13.808, 10.549, 0.326, CHALK);
            signal(s, mast(z, side));
        }
    }
    for i in -46..=46 {
        let z = i as f32 * 8. - 2.;
        if JUNCTIONS.iter().any(|a| (z - a).abs() < 17.) {
            continue;
        }
        for side in [-1., 1.] {
            for x in [4.25, 7.678] {
                paint(s, f, x * side, z, 0.126, 3.54, CHALK)
            }
            paint(s, f, 10.986 * side, z, 0.116, 7.982, OCHRE);
            paint(s, f, 0.985 * side, z, 0.148, 7.989, tint(OCHRE, 0.873));
        }
    }
    // Leave the central line of sight empty between the civic crossing
    // and the tracks. Refuge islands appear on the longer approaches.
    for (i, z) in
        [-348., -309., -270., -205., -127., -85., 44., 108., 145., 215., 243., 312., 357.].into_iter().enumerate()
    {
        refuge(s, z, if i % 2 == 0 { 1. } else { -1. }, i % 3 != 0);
    }
}
