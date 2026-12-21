//! A field boundary with a continuous, shaded understorey and individual
//! wind-cut crowns. Keep the outer branches within the wall's planting strip.
use super::{palette, tint, Frame, MeshStream};
use crate::wfc_solver::hash_int;
use std::f32::consts::TAU;

pub(super) fn mature(s: &mut MeshStream, f: Frame, len: f32, h: f32, t: f32) {
    let count = (len / 1.55).ceil().max(1.) as usize;
    let step = len / count as f32;
    let seed = hash_int((f.ox.to_bits() ^ f.oz.to_bits().rotate_left(13)) as i32);
    let leaf = 4.;
    for i in 0..count {
        let z = (i as f32 + 0.5) * step - len * 0.5;
        let k = hash_int((seed ^ i as u32) as i32);
        let x = ((k & 15) as f32 - 7.5) * t * 0.012;
        let height = h * (0.88 + ((k >> 4) & 15) as f32 * 0.013);
        let col = tint(palette::LEAF, 0.81 + ((k >> 11) & 15) as f32 * 0.022);
        f.cyl(s, x, -0.25, z, 0.12, 1.33, palette::WOOD, 57., 5, 0.06, 1.);
        // Fork at knee height. The sloping shoulders leave a glimpse of
        // each trunk and meet the next shrub well below the eye line.
        let base = f.pt(x, 0.24, z);
        let crown = f.pt(-x * 1.2, height, z + step * 0.11);
        let branch = |j: u32| {
            let a = TAU * j as f32 / 8.;
            let r = hash_int((k ^ j * 197) as i32);
            let spread = 0.86 + (r & 15) as f32 * 0.009;
            let rx = a.cos() * t * spread;
            let rz = a.sin() * step * spread;
            [
                f.pt(x + rx * 0.48, 0.59 + (r >> 4 & 7) as f32 * 0.056, z + rz * 0.63),
                f.pt(
                    rx * 0.54 - x * 0.46,
                    height * (0.67 + (r >> 8 & 7) as f32 * 0.023),
                    z + rz * 0.66,
                ),
            ]
        };
        for j in 0..8 {
            let [a, b] = branch(j);
            let [c, d] = branch((j + 1) % 8);
            let lit = tint(col, 0.91 + ((k >> j) & 3) as f32 * 0.094);
            s.tri(a, c, base, tint(palette::MOSS, 0.72), leaf, 1., None);
            s.quad(a, b, d, c, tint(lit, 0.76), leaf, 1., None);
            s.tri(b, crown, d, lit, leaf, 1., None);
            if (k >> j) & 1 != 0 {
                let tip = f.pt(
                    (j as f32 * TAU / 8.).cos() * t * 0.39,
                    height * (0.93 + ((k >> (j + 4)) & 7) as f32 * 0.018),
                    z + step * 0.48 * (j as f32 * TAU / 8.).sin(),
                );
                s.tri(b, tip, d, tint(lit, 1.16), leaf, 1., None);
                s.tri(d, tip, crown, lit, leaf, 1., None);
                s.tri(crown, tip, b, tint(lit, 0.84), leaf, 1., None);
            }
        }
    }
}
