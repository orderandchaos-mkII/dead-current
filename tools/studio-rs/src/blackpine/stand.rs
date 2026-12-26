//! Timberline inside and beyond the boundary. A long bare bole carries
//! irregular tiers of drooping leaders. Each tier has a broken hem, a
//! dark underside, and a highlight biased towards the new growth.
use super::*;
use std::f32::consts::TAU;

fn grain(v: usize, n: usize) -> f32 {
    let t = (v as u32).wrapping_add((n as u32).wrapping_mul(2166136261));
    let q = (t ^ (t >> 13)).wrapping_mul(1127172193);
    ((q ^ (q >> 9)) & 65535) as f32 / 65535.
}

pub(super) fn size(k: &str, v: usize) -> (f32, f32) {
    let h = match k {
        "Snag" => 3.5 + grain(v, 4) * 8.7,
        "Fir" => 8.71 + grain(v, 4) * 9.6,
        "Spruce" => 13.93 + grain(v, 4) * 13.34,
        _ => 15.54 + grain(v, 4) * 16.73,
    };
    ((0.117 + 0.0124 * h) * (0.874 + grain(v, 1) * 0.32), h)
}

pub(super) fn tree(s: &mut MeshStream, f: Frame, k: &str, v: usize) {
    if s.recording() {
        return;
    } // Trunks use the dedicated trunk grid.
    let (r, h) = size(k, v);
    let bark = tint([0.254, 0.185, 0.143], 0.71 + grain(v, 12) * 0.511);
    let snag = k == "Snag";
    let pine = k == "Pine";
    let skirt = if pine {
        0.377 + grain(v, 8) * 0.253
    } else if k == "Fir" {
        0.178 + grain(v, 8) * 0.145
    } else {
        0.183 + grain(v, 8) * 0.213
    };
    f.cyl(
        s,
        0.,
        -0.636,
        0.,
        r * 1.062,
        0.637 + h,
        bark,
        BARK,
        7,
        r * if snag { 0.48 } else { 0.337 },
        1.,
    );
    f.cyl(
        s,
        0.,
        -0.464,
        0.,
        r * 1.597,
        1.663,
        bark,
        BARK,
        6,
        r * 0.888,
        1.,
    );
    for i in 0..if snag { 6 } else { 3 } {
        let a = i as f32 * 2.576 + TAU * grain(v, 9);
        let y = (h * (if snag { 0.31 } else { skirt }) + i as f32 * 1.11).min(h - 0.51);
        let u = 0.606 + grain(v, i) * 1.13;
        if y > 2.81 {
            let tip = [
                u * a.sin(),
                y - 0.727 + grain(v, i + 2) * 1.453,
                u * a.cos(),
            ];
            rod(s, f, [0., y, 0.], tip, 0.061 + r * 0.159, 4, bark, BARK);
        }
    }
    if snag {
        f.cyl(
            s,
            0.,
            h - 0.031,
            0.,
            r * 0.481,
            0.336 + grain(v, 34),
            SAND,
            PINE,
            5,
            0.,
            1.,
        );
        return;
    }
    let radius =
        h * (if pine {
            0.132
        } else if k == "Fir" {
            0.18
        } else {
            0.163
        }) * (0.798 + 0.313 * grain(v, 21));
    let c = if pine {
        [0.122, 0.289, 0.203]
    } else if k == "Fir" {
        [0.175, 0.294, 0.152]
    } else {
        [0.078, 0.229, 0.197]
    };
    let c = tint(c, 0.894 + 0.449 * grain(v, 112));
    // Individual shoulders spiral around a leader. The folded surfaces
    // carry a common local print so the direction of growth turns with them.
    let n = if pine { 22 + v % 8 } else { 25 + v % 7 };
    let lean = (grain(v, 39) - 0.5) * 0.95;
    for j in 0..n {
        let t = j as f32 / (n - 1) as f32;
        let a = 2.39996 * j as f32 + grain(v, j + 31) * 0.616;
        let (sn, cs) = a.sin_cos();
        let leaf = grain(v, j + 54);
        let far = (1. - t * 0.822) * radius;
        let len = far * (0.797 + 0.467 * grain(v, j + 84));
        let w = far * (0.314 + grain(v, j + 281) * 0.267);
        let y = h * (skirt + (1. - skirt) * t);
        let dip = if pine { 0.261 } else { 0.519 };
        let drop = (dip + 0.369 * leaf + 0.622 * t) * far;
        let collar = 1.672 * far * (0.22 + 0.35 * t);
        let pt = |u: f32, v: f32, e: f32| {
            let px = (u * len * cs - v * w * sn) + t * t * lean;
            let pz = -(u * len * sn + v * w * cs);
            f.pt(px, (y + e).max(2.182), pz)
        };
        let base = f.pt(0., (y + collar).min(h), 0.);
        let tip = pt(1., leaf * 0.47 - 0.216, -drop);
        // The two dark underside faces share the base-to-tip diagonal.
        // Build the light ridge above that actual seam, including the
        // height clamps. An independent height can put an entire fold in
        // the same depth samples as its underside when viewed from below.
        let mut ridge = std::array::from_fn(|i| (base[i] + tip[i]) * 0.5);
        ridge[1] += 0.11 + 0.14 * far;
        let p = [
            base,
            pt(0.523, -1., -drop * 0.813),
            tip,
            pt(0.613, 1., -drop * 1.061),
            ridge,
        ];
        let col = tint(c, 0.748 + 0.345 * t + 0.23 * grain(v, j + 137));
        for (tri, k) in [
            ([0, 1, 4], 0.868),
            ([4, 1, 2], 1.),
            ([0, 4, 3], 0.823),
            ([4, 2, 3], 1.179),
            ([0, 2, 1], 0.607),
            ([0, 3, 2], 0.641),
        ] {
            let [a, b, c] = tri.map(|i| p[i]);
            let start = s.verts.len();
            s.tri(a, b, c, tint(col, k), 148., 1., None);
            for (v, q) in s.verts[start..].iter_mut().zip(tri) {
                v.mat += q as f32 / 128.;
            }
        }
    }
}

fn far(s: &mut MeshStream, t: &TerrainField, x: f32, z: f32, v: usize) {
    let y = t.height(x, z);
    let strength = ((x.abs() - 320.).max(z.abs() - 450.) * 0.026).min(1.);
    let h = 12.4 + 18.873 * grain(v, 0) + 9.7 * strength;
    let r = 0.161 * h;
    let f = Frame::new(x, y, z, grain(v, 2) * TAU, FAR);
    let col = tint([0.103, 0.201, 0.161], 0.684 + grain(v, 17) * 0.627);
    f.cyl(s, 0., -1.98, 0., 0.347, h * 0.71, RUST, BARK, 4, 0.116, FAR);
    for i in 0..4 {
        let t = i as f32 * 0.25;
        let y = h * (0.148 + 0.731 * t);
        let b = r * (1.05 - t * 0.766);
        let c = tint(col, 0.804 + t * 0.373);
        let top = f.pt(0., (y + h * 0.319).min(h), 0.);
        let rim = |j: usize| {
            let k = j % 9;
            let a = k as f32 * TAU / 9. + i as f32;
            let w = b * (0.709 + 0.538 * grain(v, i * 9 + k));
            f.pt(
                w * a.cos(),
                y + b * (grain(v, i * 10 + k + 51) - 0.5),
                -w * a.sin(),
            )
        };
        let mut a = rim(0);
        for j in 1..=9 {
            let p = rim(j);
            s.tri(a, p, top, c, 4., FAR, None);
            a = p;
        }
    }
}

pub(super) fn horizon(s: &mut MeshStream, t: &TerrainField) {
    if s.recording() {
        return;
    }
    for j in -65i32..=65 {
        for i in -55i32..=55 {
            let v = yard::variation(i as f32, j as f32);
            let x = i as f32 * 7.45 + 4.822 * (grain(v, 37) - 0.5);
            let z = j as f32 * 7.45 + 4.822 * (grain(v, 46) - 0.5);
            if x.abs() <= 323. && z.abs() <= 453. {
                continue;
            }
            if z.abs() > 445. && ((x - 17.).abs() < 10. || (x + 36.).abs() < 7.) {
                continue;
            }
            if grain(v, 139) < 0.389 {
                continue;
            }
            far(s, t, x, z, v);
        }
    }
}

// The world uses a sealed 3.2 m boundary. Follow the cutting in short
// panels to show the same limit in the landscape, including both lines
// of rail. No screen across an extraction or another walkable path.
pub(super) fn fence(s: &mut MeshStream, t: &TerrainField) {
    if s.recording() {
        return;
    }
    let [l, n, r, b] = plan().bounds;
    for sign in [-1., 1.] {
        for (x, z, a, count) in [
            (
                0.,
                if sign > 0. { b } else { n },
                if sign > 0. { SOUTH } else { 0. },
                128,
            ),
            (if sign > 0. { r } else { l }, 0., -EAST * sign, 180),
        ] {
            let f = at(x, z, a);
            let pt = |u, y, w| {
                let [x, _, z] = f.pt(u, 0., w);
                [x, y + t.height(x, z), z]
            };
            for j in 0..count {
                let u = (j - count / 2) as f32 * 5.;
                let [px, py, pz] = pt(u, 0., 0.);
                let [qx, _, qz] = pt(u + 2.5, 0., 0.);
                let cut = qz.abs() > 449.
                    && ((qx - 17.).abs() < 8. || (qx + if qz < 0. { 39. } else { 33. }).abs() < 7.);
                let w = if cut { 0.48 } else { 0.174 };
                let g = offset(f, u, py, 0., 0.);
                g.box3(s, 0., -0.759, 0., w, 4.297, w, BLUED, STEEL);
                let mut face = |b, h, d, c, m| {
                    s.quad(
                        pt(u, b, d),
                        pt(u + 5., b, d),
                        pt(u + 5., h, d),
                        pt(u, h, d),
                        c,
                        m,
                        1.,
                        None,
                    )
                };
                if cut {
                    face(-0.551, 3.24, 0., OXIDE, SHUTTER);
                    face(0.971, 1.628, 0.013, CHALK, PANEL);
                    face(2.918, 3.034, 0.015, HAZARD, STEEL);
                } else {
                    face(-0.958, 2.596, 0., tint(CEMENT, 0.644), CAST);
                    face(2.296, 2.553, 0.02, OLIVE, PANEL);
                    face(2.54, 2.677, 0.04, BLUED, STEEL);
                    for i in 0..3 {
                        let h = 2.806 + i as f32 * 0.294;
                        face(h, h + 0.048, 0., BLUED, STEEL);
                    }
                }
                if cut || j % 6 == 0 {
                    let [_, y, _] = pt(u + 2.5, 0., 0.);
                    let g = offset(f, u + 2.5, y + 1.068, 0.082, 0.);
                    if cut {
                        stripe(s, g, 4.304, 0.516);
                    } else {
                        plaque(s, g, 85, 1.438, false);
                    }
                }
                if cut && ((px - 17.).abs() > 7. || (px + 36.).abs() < 9.) && pz.abs() > 449. {
                    drum(s, g, 0., 3.531, 0., 0.151, 0.309, SIGNAL, LAMP);
                }
            }
        }
    }
}
