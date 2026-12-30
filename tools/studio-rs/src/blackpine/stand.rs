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

// One continuous, tapered stem. Keep the lower part on the collision post,
// then allow the leader to bend above the first branches.
struct Leader {
    h: f32,
    r: f32,
    lean: [f32; 2],
}

impl Leader {
    fn at(&self, y: f32) -> [f32; 3] {
        // Interpolate the same spans as the bark. A curved approximation
        // can leave the small branches clear of a very thin leaning tip.
        let h = self.h;
        let t = if y < 0.44 * h {
            0.075 * ((y - 0.79) / (0.44 * h - 0.79)).max(0.)
        } else if y < 0.77 * h {
            0.075 + 0.417 * (y / h - 0.44) / 0.33
        } else {
            0.492 + 0.508 * (y / h - 0.77) / 0.23
        };
        [self.lean[0] * t, y, self.lean[1] * t]
    }

    fn trunk(&self, s: &mut MeshStream, f: Frame, bark: Colour, snag: bool, v: usize) {
        let radius = self.r;
        let ring = |y, w: f32, flare: f32| {
            let [x, y, z] = self.at(y);
            std::array::from_fn::<_, 6, _>(|i| {
                let (sn, cs) = (TAU * (i as f32 / 6. + grain(v, 22))).sin_cos();
                let a = radius * w * (1. + flare * grain(v, i + 14));
                f.pt(x + cs * a, y, z + sn * a)
            })
        };
        let mut low = ring(-0.636, 1.31, 0.67);
        for top in [
            ring(0.79, 0.984, 0.083),
            ring(self.h * 0.44, 0.73, 0.098),
            ring(self.h * 0.77, 0.457, 0.121),
            ring(self.h, if snag { 0.31 } else { 0.064 }, 0.135),
        ] {
            for i in 0..6 {
                let j = (i + 1) % 6;
                let stain = tint(bark, 0.86 + grain(v, 232 + i) * 0.28);
                s.quad(low[i], top[i], top[j], low[j], stain, BARK, 1., None);
            }
            low = top;
        }
        if snag {
            let [x, y, z] = self.at(self.h);
            let splinter = f.pt(x + radius * 0.17, y + 0.21 + grain(v, 23) * 0.62, z);
            for i in 0..6 {
                let cut = if i < 2 {
                    tint(SAND, 0.71)
                } else {
                    tint(bark, 1.37)
                };
                s.tri(low[i], splinter, low[(i + 1) % 6], cut, PINE, 1., None);
            }
        }
    }
}

// Broken wood tapers to a point with a bend at the old fork. Use the
// triangular cross section on short stubs as well as the longer snags.
fn stub(
    s: &mut MeshStream,
    f: Frame,
    base: [f32; 3],
    a: f32,
    reach: f32,
    rise: f32,
    r: f32,
    bark: Colour,
) {
    let (sn, cs) = a.sin_cos();
    let pt = |u: f32, h: f32, w: f32| {
        f.pt(
            base[0] + u * cs - w * sn,
            base[1] + h,
            base[2] + u * sn + w * cs,
        )
    };
    let ring = |u, h, w, r| {
        [
            pt(u, h + r, w),
            pt(u, h - r * 0.61, w + r),
            pt(u, h - r * 0.61, w - r),
        ]
    };
    let p = ring(0., 0., 0., r);
    let q = ring(reach * 0.62, rise * 0.74 - 0.092, 0., r * 0.54);
    let tip = pt(reach, rise, reach * 0.133);
    for i in 0..3 {
        let j = (i + 1) % 3;
        s.quad(p[j], q[j], q[i], p[i], bark, BARK, 1., None);
        s.tri(q[j], tip, q[i], tint(bark, 1.23), BARK, 1., None);
    }
}

// Texture coordinates and wind weights come from the corner index. The
// roots of both the big masses and the boughs stay pinned to the leader.
fn fold(s: &mut MeshStream, p: [[f32; 3]; 3], ink: Colour, uv: [usize; 3]) {
    let start = s.verts.len();
    s.tri(p[0], p[1], p[2], ink, 148., 1., None);
    for (vertex, corner) in s.verts[start..].iter_mut().zip(uv) {
        vertex.mat += corner as f32 / 128.;
    }
}

pub(super) fn tree(s: &mut MeshStream, f: Frame, k: &str, v: usize) {
    if s.recording() {
        return;
    } // The trunk grid is the collision authority.
    let (r, h) = size(k, v);
    let bark = tint([0.254, 0.185, 0.143], 0.77 + grain(v, 12) * 0.431);
    let snag = k == "Snag";
    let pine = k == "Pine";
    let fir = k == "Fir";
    let angle = TAU * grain(v, 41);
    let lean = h * (0.015 + 0.05 * grain(v, 39));
    let trunk = Leader {
        h,
        r,
        lean: [lean * angle.cos(), lean * angle.sin()],
    };
    trunk.trunk(s, f, bark, snag, v);
    let skirt = if pine {
        0.353 + grain(v, 8) * 0.224
    } else if fir {
        0.164 + grain(v, 8) * 0.148
    } else {
        0.197 + grain(v, 8) * 0.161
    };
    let lowest = (h * skirt).max(2.22);
    for j in 0..if snag { 6 } else { 2 } {
        let y = if snag {
            h * (0.34 + j as f32 * 0.102)
        } else {
            lowest - 0.144 + j as f32 * 0.82
        };
        if y < 2.29 {
            continue;
        }
        let a = angle + 2.437 * j as f32;
        let length = (0.52 + grain(v, j + 350) * 1.27) * if snag { 1. } else { 0.812 };
        let rise = (grain(v, j + 124) - 0.213) * length * 0.85;
        let base = trunk.at(y);
        stub(s, f, base, a, length, rise, 0.047 + r * 0.124, bark);
        if snag && j % 2 == 0 {
            let mid = [
                base[0] + a.cos() * length * 0.62,
                y + rise * 0.74 - 0.092,
                base[2] + a.sin() * length * 0.62,
            ];
            stub(
                s,
                f,
                mid,
                a - 0.75,
                length * 0.29,
                0.34 + length * 0.31,
                0.028,
                bark,
            );
        }
    }
    if snag {
        return;
    }

    let radius =
        h * (if pine {
            0.151
        } else if fir {
            0.196
        } else {
            0.171
        }) * (0.805 + grain(v, 21) * 0.329);
    let c = if pine {
        [0.146, 0.303, 0.228]
    } else if fir {
        [0.165, 0.314, 0.218]
    } else {
        [0.104, 0.258, 0.237]
    };
    let c = tint(c, 0.782 + grain(v, 112) * 0.446);
    // Overlapping masses of shade behind the big boughs. Keep a clear
    // stem at the foot and let the last whorl close over the narrow tip.
    let depth = h - lowest;
    let spread = if pine { 1.14 } else { 1. };
    for (j, (base, top, extent)) in [
        (0.174, 0.69, 0.578),
        (0.398, 0.877, 0.476),
        (0.677, 1.008, 0.304),
    ]
    .into_iter()
    .enumerate()
    {
        let [lx, ly, lz] = trunk.at(lowest + depth * (base - 0.09));
        let [hx, hy, hz] = trunk.at(lowest + depth * top);
        let low = f.pt(lx, ly, lz);
        let high = f.pt(hx, hy, hz);
        // Centre the rim between its two roots. Even for the narrowest
        // spruce, keep both roots inside every wedge in plan view.
        let width = 0.724 * (hx - lx).hypot(hz - lz);
        let rim = std::array::from_fn::<_, 8, _>(|i| {
            let seed = 407 + 8 * j + i;
            let a = angle + j as f32 * 1.82 + TAU * i as f32 / 8. + 0.42 * grain(v, seed);
            let (sn, cs) = a.sin_cos();
            let w = (radius * spread * extent * (0.69 + 0.524 * grain(v, seed + 64))).max(width);
            let t = base + 0.092 * grain(v, seed + 32) - if i % 2 == 0 { 0.067 } else { 0. };
            f.pt(
                (hx + lx) * 0.5 + w * cs,
                lowest + depth * t,
                (hz + lz) * 0.5 + w * sn,
            )
        });
        for i in 0..8 {
            let (a, b) = (rim[i], rim[(i + 1) % 8]);
            let (u, w) = if i % 2 == 0 { (1, 3) } else { (3, 1) };
            let ink = tint(c, 0.69 + 0.12 * j as f32 + 0.17 * grain(v, i + 514));
            fold(s, [high, b, a], ink, [0, w, u]);
            fold(s, [low, a, b], tint(ink, 0.67), [0, u, w]);
        }
    }
    let n = if pine { 16 + v % 4 } else { 17 + v % 4 };
    for j in 0..n {
        let t = (j as f32 + 0.67 * grain(v, j + 227)) / n as f32;
        let a = angle + j as f32 * 2.39996 + grain(v, j + 31) * 0.628;
        let (sn, cs) = a.sin_cos();
        let shape = if pine {
            1. - 0.78 * t * t
        } else {
            1. - 0.865 * t
        };
        let side = 1. + 0.138 * (angle + a).cos();
        let far = radius * shape * side;
        let reach = far * (0.773 + 0.413 * grain(v, j + 84));
        let width = far * (0.46 + grain(v, j + 281) * 0.264);
        let bottom = lowest + depth * t;
        let dip = if pine {
            0.338
        } else if fir {
            0.618
        } else {
            0.693
        };
        let collar = (bottom + far * (dip + 0.232 * t)).min(h);
        let fall = (dip - 0.052 + 0.345 * grain(v, j + 58) + 0.616 * t) * far;
        let [x, y, z] = trunk.at(collar);
        let bend = (grain(v, j + 93) - 0.5) * 0.44;
        // Keep each underside on a single plane even on the lowest
        // branch. A separate clamp per corner can reverse a tiny fold.
        let fall = fall.min(y - 2.182);
        let sag = (far * 0.39).min((y - 2.182) * 0.244);
        let twist = 0.736 * (grain(v, j + 298) - 0.5);
        let point = |u: f32, w: f32, offset: f32| {
            let across = (w + u * bend) * width;
            f.pt(
                x + cs * reach * u - sn * across,
                y - u * fall - (w.abs() + w * twist) * sag + offset,
                z - sn * reach * u - cs * across,
            )
        };
        let p = [
            point(0., 0., 0.),
            point(0.436 + grain(v, j + 101) * 0.221, -1., 0.),
            point(1., 0., 0.),
            point(0.421 + grain(v, j + 125) * 0.235, 1., 0.),
            point(0.5, 0., 0.123 + far * 0.238),
            point(0.583, -0.392, 0.),
            point(0.595, 0.421, 0.),
        ];
        let dye = tint(c, 0.763 + 0.226 * t + 0.243 * grain(v, j + 137));
        for (tri, light) in [
            ([0, 1, 4], 0.902),
            ([4, 1, 5], 1.06),
            ([4, 5, 2], 1.14),
            ([0, 4, 3], 0.868),
            ([4, 2, 6], 1.04),
            ([4, 6, 3], 0.964),
            ([0, 5, 1], 0.683),
            ([0, 2, 5], 0.672),
            ([0, 6, 2], 0.717),
            ([0, 3, 6], 0.731),
        ] {
            fold(s, tri.map(|i| p[i]), tint(dye, light), tri);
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
        for i in -65i32..=65 {
            let v = yard::variation(i as f32, j as f32);
            let x = i as f32 * 7.45 + 4.822 * (grain(v, 37) - 0.5);
            let z = j as f32 * 7.45 + 4.822 * (grain(v, 46) - 0.5);
            if (x.abs()<=323. && z.abs()<=453.) || !crate::cordon::outside(crate::cordon::BLACKPINE,x,z,4.5) {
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
    for (a,b) in crate::cordon::edges(crate::cordon::BLACKPINE) {
            let (f,length)=crate::cordon::span(a,b);
            let count=(length/5.).ceil() as i32;
            let step=length/count as f32;
            let pt = |u, y, w| {
                let [x, _, z] = f.pt(u, 0., w);
                [x, y + t.height(x, z), z]
            };
            for j in 0..count {
                let u = j as f32 * step - length * 0.5;
                let [px, py, pz] = pt(u, 0., 0.);
                let [qx, _, qz] = pt(u + step * 0.5, 0., 0.);
                let cut = qz.abs() > 449.
                    && ((qx - 17.).abs() < 8. || (qx + if qz < 0. { 39. } else { 33. }).abs() < 7.);
                let w = if cut { 0.48 } else { 0.174 };
                let g = offset(f, u, py, 0., 0.);
                g.box3(s, 0., -0.759, 0., w, 4.297, w, BLUED, STEEL);
                let mut face = |b, h, d, c, m| {
                    s.quad(
                        pt(u, b, d),
                        pt(u + step, b, d),
                        pt(u + step, h, d),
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
                    let [_, y, _] = pt(u + step * 0.5, 0., 0.);
                    let g = offset(f, u + step * 0.5, y + 1.068, 0.082, 0.);
                    if cut {
                        stripe(s, g, step * 0.86, 0.516);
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
