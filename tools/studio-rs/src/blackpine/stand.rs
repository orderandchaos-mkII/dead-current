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

fn spar(
    s: &mut MeshStream,
    f: Frame,
    p: [f32; 3],
    a: f32,
    length: f32,
    lift: f32,
    width: f32,
    c: Colour,
) {
    // A tapered three-sided stick. The wide end is inside the live stem.
    let (sn, cs) = a.sin_cos();
    let [x, y, z] = p;
    let end = f.pt(x + cs * length, y + lift, z - sn * length);
    let root = [
        f.pt(x, y + width, z),
        f.pt(x + sn * width, y - width * 0.52, z + cs * width),
        f.pt(x - sn * width, y - width * 0.52, z - cs * width),
    ];
    for i in 0..3 {
        s.tri(
            root[i],
            root[(i + 1) % 3],
            end,
            tint(c, if i == 1 { 0.693 } else { 0.961 }),
            BARK,
            1.,
            None,
        );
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
    if snag {
        for j in 0..6 {
            let y = h * (0.34 + j as f32 * 0.102);
            if y < 2.29 {
                continue;
            }
            let a = angle + 2.437 * j as f32;
            let length = 0.52 + grain(v, j + 350) * 1.27;
            let rise = (grain(v, j + 124) - 0.213) * length * 0.85;
            let base = trunk.at(y);
            stub(s, f, base, a, length, rise, 0.047 + r * 0.124, bark);
            if j % 2 == 0 {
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
        return;
    }
    let skirt = if pine {
        0.353 + grain(v, 8) * 0.224
    } else if fir {
        0.164 + grain(v, 8) * 0.148
    } else {
        0.197 + grain(v, 8) * 0.161
    };
    let lowest = (h * skirt).max(2.22);
    let nubs = if pine { 5 } else { 4 };
    for j in 0..nubs {
        // Broken off at different heights. Reserve the eye line and the
        // original collision cylinder below it for movement.
        let y = lowest * (0.485 + 0.493 * (j as f32 + grain(v, j + 510)) / nubs as f32);
        if y < 2.56 {
            continue;
        }
        let a = angle + 2.39 * j as f32 + grain(v, j + 352);
        let len = r * 1.37 + 0.291 + grain(v, j + 620).powi(2) * (0.29 + 0.036 * h);
        let lift = ((grain(v, j + 411) - 0.35) * len * 0.685).max(2.22 - y);
        let p = trunk.at(y);
        let w = 0.041 + r * 0.103;
        spar(s, f, p, a, len, lift, w, bark);
        if j == 2 && len > 1.1 {
            let b = [
                p[0] + a.cos() * len * 0.565,
                y + lift * 0.565,
                p[2] - a.sin() * len * 0.565,
            ];
            spar(
                s,
                f,
                b,
                a + 0.88,
                len * 0.247,
                0.126 + len * 0.144,
                w * 0.47,
                bark,
            );
        }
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
        (0.234, 0.615, 0.346),
        (0.436, 0.853, 0.383),
        (0.67, 1.008, 0.254),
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
        let rim = std::array::from_fn::<_, 6, _>(|i| {
            let seed = 407 + 8 * j + i;
            let a = angle + j as f32 * 1.82 + TAU * i as f32 / 6. + 0.38 * grain(v, seed);
            let (sn, cs) = a.sin_cos();
            let w = (radius * spread * extent * (0.69 + 0.524 * grain(v, seed + 64))).max(width);
            let t = base + 0.13 * grain(v, seed + 32) - if i % 2 == 0 { 0.119 } else { 0. };
            f.pt(
                (hx + lx) * 0.5 + w * cs,
                lowest + depth * t,
                (hz + lz) * 0.5 + w * sn,
            )
        });
        for i in 0..6 {
            let (a, b) = (rim[i], rim[(i + 1) % 6]);
            let (u, w) = if i % 2 == 0 { (1, 3) } else { (3, 1) };
            let ink = tint(c, 0.69 + 0.12 * j as f32 + 0.17 * grain(v, i + 514));
            fold(s, [high, b, a], ink, [0, w, u]);
            fold(s, [low, a, b], tint(ink, 0.67), [0, u, w]);
        }
    }
    let n = 2 * (16 + v % 4);
    for j in 0..n {
        let t = (j as f32 + 0.67 * grain(v, j + 227)) / n as f32;
        let azimuth = j as f32 * 2.39996;
        let a = angle + azimuth + grain(v, j + 31) * 0.506;
        let (sn, cs) = a.sin_cos();
        let shape = if pine {
            1. - 0.85 * t * t
        } else {
            1. - 0.865 * t
        };
        let side = 1. + 0.138 * (angle + a).cos();
        let short = j % 2 == 1;
        let span = if short {
            0.591 + grain(v, j + 611) * 0.35
        } else {
            0.93 + grain(v, j + 671) * 0.14
        };
        let far = radius * shape * side * span;
        let reach = far * (0.719 + 0.414 * grain(v, j + 84));
        let width = far * (0.388 + grain(v, j + 281) * 0.219);
        let bottom = lowest + depth * t;
        let dip = if pine {
            0.334
        } else if fir {
            0.563
        } else {
            0.592
        };
        let collar = (bottom + far * (dip + 0.232 * t)).min(h);
        let fall = (dip - 0.142 + 0.394 * grain(v, j + 58) + 0.346 * t) * far;
        let [x, y, z] = trunk.at(collar);
        let bend = (grain(v, j + 93) - 0.5) * 0.44;
        // Limit the whole fold so even the lower edge of a drooping
        // bough clears the path. Clamping corners separately flips normals.
        let fall = fall.min(y - 2.182);
        let sag = (far * (0.202 + 0.157 * grain(v, j + 719)))
            .min((y - 2.182 - 0.794 * fall.max(0.)) / 1.37);
        let twist = 0.736 * (grain(v, j + 298) - 0.5);
        if j < 8 && !short {
            let side = bend * width;
            let shaft = (reach * reach + side * side).sqrt();
            let yaw = a + side.atan2(reach);
            // The exposed wood tracks the centre of the first four sprays.
            let q = (0.615 + grain(v, j + 431) * 0.24)
                .max(r * 1.58 / shaft)
                .min(0.91);
            spar(
                s,
                f,
                [x, y, z],
                yaw,
                q * shaft,
                -q * fall,
                r * 0.178 + 0.046,
                tint(bark, 1.32),
            );
        }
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
            point(0.415 + grain(v, j + 101) * 0.378, -1., 0.),
            point(1., 0., 0.),
            point(0.423 + grain(v, j + 125) * 0.359, 1., 0.),
            point(0.5, 0., 0.081 + far * 0.083),
            point(0.614, -0.325, 0.),
            point(0.619, 0.308, 0.),
        ];
        // Alternate long ribbed boughs with smaller four-triangle fans.
        // Both faces of these thin sprays share one ink print and one mesh.
        let dye = tint(
            c,
            (0.737 + 0.232 * t + 0.274 * grain(v, j + 137)) * if short { 0.82 } else { 1.025 },
        );
        if short {
            for (tri, light) in [
                ([0, 1, 4], 0.884),
                ([4, 1, 2], 1.068),
                ([0, 4, 3], 0.893),
                ([4, 2, 3], 1.121),
            ] {
                fold(s, tri.map(|i| p[i]), tint(dye, light), tri);
            }
        } else {
            for (tri, light) in [
                ([0, 1, 4], 0.924),
                ([4, 1, 5], 1.044),
                ([4, 5, 2], 1.132),
                ([0, 4, 3], 0.915),
                ([4, 2, 6], 1.067),
                ([4, 6, 3], 0.972),
            ] {
                fold(s, tri.map(|i| p[i]), tint(dye, light), tri);
            }
        }
    }
}

#[test]
fn distant_crowns_keep_their_budget_and_bury_the_trunk() {
    let mut s = MeshStream::with_capacity(160);
    let terrain = TerrainField::default();
    for i in 0..128 {
        s.verts.clear();
        far(&mut s, &terrain, 350., 310., i);
        let leaves = s.verts.iter().filter(|v| v.mat == 4.).count();
        assert_eq!(leaves, 36 * 3);
        assert!(s.verts.iter().any(|v| v.mat == BARK && v.pos[1] < -8.));
        assert!(s.verts.iter().all(|v| v.pos.iter().all(|p| p.is_finite())));
    }
}

fn far(s: &mut MeshStream, t: &TerrainField, x: f32, z: f32, v: usize) {
    let y = t.height(x, z);
    let strength = ((x.abs() - 320.).max(z.abs() - 450.) * 0.026).min(1.);
    let h = 12.4 + 18.873 * grain(v, 0) + 9.7 * strength;
    // These are the permanent trees beyond the cordon. Some are only a
    // road width past the fence. Break the profile from below, with the
    // same 36 crown triangles as the four old cones.
    let f = Frame::new(x, y, z, grain(v, 2) * TAU, FAR);
    let scale = 0.88 + 0.25 * grain(v, 217);
    let r = 0.151 * h * scale;
    let col = tint([0.117, 0.218, 0.192], 0.703 + grain(v, 17) * 0.73);
    // Behind the outer fence the distant surface is a fog sheet. Extend
    // the bole into that sheet so a low viewpoint cannot see a cut end.
    let foot = 8.2 + y.max(0.);
    f.cyl(
        s,
        0.,
        -foot,
        0.,
        0.411,
        h * 0.84 + foot,
        RUST,
        BARK,
        4,
        0.087,
        FAR,
    );
    let base = 0.184 + grain(v, 14) * 0.157;
    let pine = grain(v, 53) > 0.597;
    let skirt = if pine { base + 0.037 } else { base };
    let length = 1. - skirt;
    let bend = (grain(v, 451) - 0.5) * 0.072;
    let leader = |t: f32| f.pt(0., h * (skirt + length * t), h * bend * (t - 0.61).max(0.));
    // Narrow masses of shadow support the crown. Their tips lean into the
    // next level, and the lower rim is never a wide horizontal plane.
    for level in 0..2 {
        let t = level as f32;
        let a = 0.068 + 0.405 * t;
        let high = leader(0.788 + 0.212 * t);
        let width = r * (0.477 - 0.171 * t);
        let point = |j: usize| {
            let k = j % 4;
            let az = k as f32 * TAU / 4. + t * 0.798;
            let w = width * (0.864 + 0.194 * grain(v, 660 + level * 4 + k));
            f.pt(
                w * az.cos(),
                h * (skirt + length * (a + 0.14 * grain(v, k + 771 + level * 7))),
                -w * az.sin(),
            )
        };
        for j in 0..4 {
            s.tri(
                point(j),
                point(j + 1),
                high,
                tint(col, 0.688 + 0.225 * t),
                4.,
                FAR,
                None,
            );
        }
    }
    // A pair of facets per bough, a skewed fold in the middle and
    // staggered, drooping ends. Maintain a solid silhouette from below.
    for j in 0..14 {
        let t = (j as f32 + 0.83 * grain(v, 342 + j)) / 14.;
        let a = j as f32 * 2.39996 + grain(v, 478 + j) * 0.639;
        let (sn, cs) = a.sin_cos();
        let w = r
            * (0.856 + 0.344 * grain(v, 338 + j))
            * (if pine {
                (1. - 0.808 * t * t) * (1. - 0.36 * t)
            } else {
                1. - 0.902 * t
            });
        let root = (t + 0.273 * (1. - t) + 0.011).min(0.999);
        let lift = h * (skirt + length * root);
        let droop = (0.811 + 0.663 * grain(v, 157 + j)) * w;
        let off = (grain(v, 181 + j) - 0.5) * 0.635 * w;
        let edge = |u: f32, side: f32| {
            let y = lift - droop * u - 0.412 * side.abs() * w;
            let along = w * u;
            let width = (side * w + off * u) * 0.802;
            f.pt(
                cs * along - sn * width,
                y,
                -sn * along - cs * width + h * bend * (root - 0.61).max(0.),
            )
        };
        let collar = leader(root);
        let tip = edge(1., 0.);
        let dye = tint(col, 0.781 + 0.312 * t + 0.278 * grain(v, 294 + j));
        s.tri(
            collar,
            edge(
                0.477 + 0.278 * grain(v, 706 + j),
                -0.499 - 0.203 * grain(v, 558 + j),
            ),
            tip,
            dye,
            4.,
            FAR,
            None,
        );
        s.tri(
            collar,
            tip,
            edge(
                0.416 + 0.219 * grain(v, 705 + j),
                0.523 + 0.264 * grain(v, 608 + j),
            ),
            tint(dye, 0.832),
            4.,
            FAR,
            None,
        );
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
