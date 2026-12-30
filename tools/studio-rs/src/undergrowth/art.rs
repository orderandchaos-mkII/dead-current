//! Opaque, two-sided leaf shapes. No cutout sheets or camera-facing cards.
//! Colour and the bend of each fold carry the drawing even at low resolution.
use super::{clamp_u8, unit, vec3, Vec3, TAU};

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub(super) enum Plant {
    Tuft,
    Bent,
    Sedge,
    Oats,
    Fern,
    Daisy,
    Willowherb,
    Privet,
    Briar,
    Ivy,
    Creeper,
    Bracken,
    MoorGrass,
    Hazel,
    Dogwood,
}
use Plant::*;

impl Plant {
    pub(super) fn cover(self) -> Option<(f32, f32)> {
        match self {
            Privet | Briar => Some((1.24, 1.13)),
            Hazel | Dogwood => Some((2.24, 1.24)),
            Sedge | Oats => Some((1.06, 0.92)),
            _ => None,
        }
    }
    // Must match the rooted model range in DistrictInstances and scene.vert.
    fn material(self) -> u8 {
        match self {
            Privet | Briar | Hazel | Dogwood => 154,
            Sedge | Oats => 155,
            Tuft | Bent | MoorGrass => 156,
            Fern | Daisy | Willowherb | Bracken => 157,
            Ivy | Creeper => 158,
        }
    }
}

fn colour(hex: u32) -> Vec3 {
    vec3(
        (hex >> 16) as f32,
        ((hex >> 8) & 255) as f32,
        (hex & 255) as f32,
    )
}
fn direction(a: f32) -> Vec3 {
    vec3(a.cos(), 0., a.sin())
}
const UP: Vec3 = Vec3::Y;
struct Mesh {
    mat: u8,
    bytes: Vec<u8>,
    seed: u32,
}
impl Mesh {
    fn next(&mut self) -> f32 {
        self.seed += 1;
        unit(self.seed)
    }
    fn face(&mut self, a: Vec3, b: Vec3, c: Vec3, pigment: Vec3, normal: Vec3) {
        self.gradient(a, b, c, [pigment; 3], normal);
    }
    fn gradient(&mut self, a: Vec3, b: Vec3, c: Vec3, cols: [Vec3; 3], normal: Vec3) {
        self.triangle([a, b, c], cols, normal, [0; 3]);
    }
    // Each woody leaf has a root-to-tip and a side-to-side coordinate.
    // Pack four bits each into the old height byte. 0 marks bark or shade.
    fn triangle(&mut self, pos: [Vec3; 3], cols: [Vec3; 3], normal: Vec3, vein: [u8; 3]) {
        let n = normal.normalize();
        for ((p, col), uv) in pos.into_iter().zip(cols).zip(vein) {
            for v in p.to_array() {
                self.bytes.extend(v.to_le_bytes());
            }
            for i in n.to_array() {
                self.bytes
                    .extend(((i * 32767.).round() as i16).to_le_bytes());
            }
            let bend = match self.mat {
                154 => 0.35 * p.y,
                155 => p.y * 0.84,
                156 => p.y * 1.35,
                157 => p.y * 0.86,
                _ => 0.,
            };
            self.bytes.extend(col.to_array().map(clamp_u8));
            self.bytes.extend([
                self.mat,
                clamp_u8(255. * bend.max(0.).powi(2)),
                if self.mat == 154 {
                    uv
                } else {
                    clamp_u8(255. * p.y.max(0.))
                },
            ]);
        }
    }
    fn strip(&mut self, a: Vec3, b: Vec3, side: Vec3, col: Vec3) {
        self.face(a - side, a + side, b + side * 0.58, col, UP);
        self.face(a - side, b + side * 0.58, b - side * 0.58, col, UP);
    }
    fn leaf(&mut self, a: Vec3, b: Vec3, side: Vec3, col: Vec3, n: Vec3) {
        let m = a.lerp(b, 0.43);
        self.triangle(
            [a, m - side, b],
            [col * 0.63, col * 0.91, col * 1.26],
            n - side * 4.,
            [0x08, 0x61, 0xf8],
        );
        self.triangle(
            [a, b, m + side],
            [col * 0.61, col * 1.18, col],
            n + side * 4.,
            [0x08, 0xf8, 0x6f],
        );
    }
    fn tuft(&mut self, tall: bool) {
        let palette = if tall {
            [0xa29756, 0x798947, 0x66844e]
        } else {
            [0x8c9c54, 0x6b8851, 0x75813c]
        };
        for j in 0..3 {
            let at = direction(2.12 * j as f32) * 0.247 - UP * 0.042;
            let base = colour(palette[j]);
            for i in 0..7 {
                let d = direction(i as f32 * 2.4 + self.next());
                let p = at + d * self.next() * 0.119;
                let extent = 0.13 + 0.19 * self.next();
                let long = (0.17 + 0.18 * self.next()) * if tall { 1.47 } else { 0.76 };
                let b = p + d * extent + UP * long;
                let side = d.cross(UP) * (0.017 + 0.019 * self.next());
                let c = base * (0.78 + 0.4 * self.next());
                // Keep one curled blade in the short tuft, with at least
                // one in each spray of taller grass. The remaining blades
                // still have their original outline at the tip.
                if (i == 0 && (j == 1 || tall)) || (tall && i == 4 && j == 2) {
                    let fold = p + d * extent * 0.43 + UP * long * 0.88;
                    let tip = b + d * 0.063 - UP * 0.038;
                    self.gradient(
                        p - side,
                        p + side,
                        fold + side * 0.63,
                        [c * 0.34, c * 0.51, c],
                        UP + d,
                    );
                    self.gradient(
                        p - side,
                        fold + side * 0.63,
                        fold - side * 0.63,
                        [c * 0.34, c, c],
                        UP + d,
                    );
                    self.gradient(
                        fold - side * 0.63,
                        fold + side * 0.63,
                        tip,
                        [c, c, c * 1.38],
                        UP + d,
                    );
                    continue;
                }
                self.gradient(
                    p - side,
                    p + side,
                    b,
                    [c * 0.38, c * 0.52, c * 1.38],
                    d + UP,
                );
            }
        }
    }
    // Behind the cordon, paint the mass of several plants together. Three
    // sprays point across one another so their silhouette survives side-on.
    // Deep heels keep them rooted on the steep cut beyond the west fence.
    fn hillside(&mut self, fern: bool) {
        let greens = if fern {
            [0x688549, 0x426b48, 0x8b994c]
        } else {
            [0xa5a65f, 0x778747, 0x919641]
        };
        for (j, pigment) in greens.into_iter().enumerate() {
            let d = direction(j as f32 * 2.1);
            let across = d.cross(UP);
            let p = d * 0.33 - UP * 0.29;
            let c = colour(pigment);
            for k in 0..6 {
                let u = k as f32 * 0.2 - 0.5;
                let base = p + across * u * 0.69 + d * (self.next() * 0.14);
                let n = d + UP * (0.65 + self.next());
                let tip = base
                    + across * u * 0.74
                    + d * (0.12 + self.next() * if fern { 0.53 } else { 0.19 })
                    + UP * (0.64 + 0.5 * self.next() - 0.46 * u.abs());
                let width = across * (0.10 + 0.085 * self.next());
                if fern && k % 2 == 0 {
                    let fold = base.lerp(tip, 0.74) + UP * 0.16;
                    self.gradient(base, fold - width, tip, [c * 0.26, c * 0.81, c * 1.27], n);
                    self.gradient(base, tip, fold + width, [c * 0.26, c * 1.2, c], n + across);
                } else {
                    self.gradient(
                        base - width,
                        base + width,
                        tip,
                        [c * 0.19, c * 0.3, c * 1.39],
                        n,
                    );
                }
            }
        }
    }
    // Overlapping tussocks fill the bottom of the stand. Individual bent
    // blades split away from that mass, with gaps between the seed heads.
    fn sedge(&mut self, oats: bool) {
        let palette = if oats {
            [0xbca162, 0x968149, 0xaa9e58]
        } else {
            [0x7e9a58, 0x688143, 0x949b53]
        };
        for j in 0..5 {
            let across = direction(j as f32 * 1.985);
            let d = across.cross(UP);
            let p = if j == 0 {
                Vec3::ZERO
            } else {
                direction(j as f32 * 1.57) * 0.36
            };
            let col = colour(palette[j % 3]) * (0.93 + self.next() * 0.17);
            let heel = p - UP * 0.064;
            let mut prev = heel - across * 0.37;
            let mut last = prev + UP * 0.38;
            for i in 1..=7 {
                let off = across * (i as f32 * 0.106 - 0.37);
                let a = heel + off + d * (self.next() * 0.16 - 0.08);
                let m = a + UP * (0.46 + 0.32 * self.next()) + off * 0.18 + d * 0.07;
                let n = d * (self.next() - 0.55) + UP * 0.73;
                let c = col * (0.75 + self.next() * 0.34);
                self.gradient(prev, a, m, [c * 0.24, c * 0.35, c * 0.78], n);
                self.gradient(prev, m, last, [c * 0.24, c * 0.78, c * 0.8], n);
                let split = m.lerp(last, 0.37);
                let peak = split
                    + UP * (0.16 + 0.45 * self.next())
                    + d * (0.29 * self.next() - 0.11)
                    + off * 0.49;
                self.gradient(split, m, peak, [c * 0.84, c * 0.78, c * 1.42], n);
                let spur = last + UP * (self.next() * 0.27 + 0.115) - d * 0.08 + off * 0.34;
                self.gradient(
                    last,
                    last.lerp(m, 0.42),
                    spur,
                    [c * 0.8, c * 0.89, c * 1.32],
                    n,
                );
                // Long curling blades outside the crown.
                let out = direction(self.next() * TAU);
                let w = out.cross(UP) * (0.016 + self.next() * 0.021);
                let k = a + UP * (0.31 + self.next() * 0.48) + out * 0.18;
                let tip = k + out * (0.16 + self.next() * 0.26) + UP * (self.next() * 0.28 - 0.15);
                self.gradient(
                    a - w,
                    a + w,
                    k + w * 0.64,
                    [c * 0.48, c * 0.48, c * 1.09],
                    n,
                );
                self.gradient(
                    a - w,
                    k + w * 0.64,
                    k - w * 0.64,
                    [c * 0.48, c * 1.09, c],
                    n,
                );
                self.gradient(
                    k - w * 0.64,
                    k + w * 0.64,
                    tip,
                    [c, c * 1.09, c * 1.41],
                    n + out,
                );
                if (i + j) % 4 == 0 {
                    let lean = off * 0.56 + d * 0.19;
                    let seed = m + UP * (0.44 + self.next() * 0.33) + lean;
                    let straw = if oats {
                        colour(0xe0c888)
                    } else {
                        colour(0xc1bb77)
                    };
                    self.strip(m, seed, across * 0.008, straw * 0.78);
                    self.leaf(
                        seed - UP * 0.065,
                        seed + UP * 0.112 + lean * 0.32,
                        across * 0.024,
                        straw,
                        n,
                    );
                }
                prev = a;
                last = m;
            }
        }
    }
    fn fern(&mut self) {
        // Keep the rachis clear near the ground and taper the opposing
        // leaflets at both ends. Older fronds lean over the younger ones.
        for j in 0..7 {
            let d = direction(j as f32 * 2.4);
            let r = d.cross(UP);
            let col = colour([0x719846, 0x88a851, 0x469656][j % 3]);
            let length = 0.40 + 0.39 * self.next();
            let lift = 0.34 + 0.39 * self.next();
            let curl = 0.089 * (self.next() - 0.5);
            let arc = |t: f32| {
                d * (length * (0.46 * t + 0.54 * t * t))
                    + UP * (lift * (2.58 * t - 1.81 * t * t) - 0.042)
                    + r * curl * t * t
            };
            for k in 0..4 {
                let t = 0.25 * k as f32;
                self.strip(arc(t), arc(t + 0.25), r * 0.009, col * 0.83);
            }
            for i in 0..8 {
                let t = 0.134 + i as f32 * 0.106;
                let width = 0.032 + 0.118 * (1. - ((t - 0.425) * 1.84).powi(2)).max(0.);
                for side in [-1., 1.] {
                    let u = t + side * 0.012;
                    let a = arc(u);
                    let b = arc(u + 0.085);
                    let mid = arc(u + 0.127);
                    let tip = mid + r * side * width + d * 0.033 + UP * (0.048 - t * 0.063);
                    self.gradient(
                        a,
                        tip,
                        b,
                        [col * 0.65, col * (1.14 + t * 0.31), col],
                        UP + r * side * 0.56,
                    );
                }
            }
            self.leaf(arc(0.91), arc(1.04), r * 0.027, col * 1.26, UP + d);
        }
    }
    fn flowers(&mut self, pink: bool) {
        for j in 0..4 {
            let d = direction(2.39 * j as f32);
            let r = d.cross(UP);
            let p = d * (0.03 + 0.22 * self.next()) - UP * 0.025;
            let h = if pink {
                0.59 + 0.32 * self.next()
            } else {
                0.25 + 0.24 * self.next()
            };
            let end = p + d * 0.086 + UP * h;
            let stem = colour(0x69853e);
            self.strip(p, end, r * 0.009, stem);
            self.strip(p, end, d * 0.007, stem);
            for side in [-1., 1.] {
                let base = p.lerp(end, 0.31 + side * 0.13);
                self.leaf(
                    base,
                    base + r * side * 0.14 + UP * 0.082,
                    d * 0.04,
                    stem,
                    UP,
                );
                self.leaf(
                    p + UP * 0.071,
                    p + d * side * 0.158 + UP * 0.11,
                    r * 0.042,
                    stem * 1.2,
                    UP,
                );
            }
            if pink {
                for i in 0..5 {
                    let dir = direction(2.4 * i as f32);
                    let sideways = dir.cross(UP);
                    let red = colour([0xe23f76, 0xfc899d, 0xd84360][(i + j) % 3]);
                    let node = p.lerp(end, 0.674 + 0.065 * i as f32);
                    let bud = node + dir * 0.035 + UP * 0.016;
                    let size = 1. - i as f32 * 0.072;
                    self.face(
                        node,
                        bud - sideways * 0.009,
                        bud + sideways * 0.009,
                        stem,
                        UP,
                    );
                    // Four folded petals and a contrasting pollen centre.
                    let centre = bud + dir * 0.018 + UP * 0.012;
                    for k in 0..4 {
                        let angle = TAU * (k as f32 + 0.12 * i as f32) / 4.;
                        let (s, c) = angle.sin_cos();
                        let u = (UP - dir * 0.55) * c + sideways * s;
                        let v = ((UP - dir * 0.55) * s - sideways * c) * 0.024 * size;
                        let edge = centre + u * 0.043 * size + dir * 0.021;
                        self.gradient(
                            bud,
                            edge - v,
                            edge + v,
                            [red * 0.68, red, red * 1.27],
                            dir + UP * 0.65 + u * 0.3,
                        );
                    }
                    self.face(
                        centre - UP * 0.01,
                        centre + sideways * 0.012 + UP * 0.009,
                        centre - sideways * 0.013 + UP * 0.006,
                        colour(0xffd373),
                        dir + UP,
                    );
                }
                self.leaf(
                    end - UP * 0.043,
                    end + UP * 0.046,
                    r * 0.019,
                    colour(0xd38878),
                    d + UP,
                );
            } else {
                let cream = colour(0xffefc5);
                for i in 0..9 {
                    let dir = direction(i as f32 * TAU / 9.);
                    let edge = end + dir * 0.068 + UP * (0.023 + dir.dot(r) * 0.039);
                    self.gradient(
                        end,
                        edge + dir.cross(UP) * 0.018,
                        edge - dir.cross(UP) * 0.018,
                        [cream * 0.82, cream, cream * 1.13],
                        UP + dir * 0.25,
                    );
                }
                for i in 0..5 {
                    let a = direction(i as f32 * TAU / 5.) * 0.024;
                    let b = direction((i + 1) as f32 * TAU / 5.) * 0.024;
                    self.face(
                        end + a + UP * (0.009 + a.dot(r) * 0.52),
                        end + UP * 0.026,
                        end + b + UP * (0.009 + b.dot(r) * 0.52),
                        colour(0xffae2c),
                        UP,
                    );
                }
            }
        }
    }
    // A mature stool has woody shoots around an older, open centre. Build
    // separate sprays, never a closed shell over the player's eye. The same
    // gaps can be used from either side of the bush, including through a scope.
    fn thicket(&mut self, dogwood: bool) {
        let bark = colour(if dogwood { 0x743d34 } else { 0x504333 });
        let shade = colour(if dogwood { 0x366348 } else { 0x516837 });
        let light = colour(if dogwood { 0x79a974 } else { 0x9baa54 });
        let count = if dogwood { 10 } else { 11 };
        for j in 0..count {
            let angle = (j as f32 + 0.32 * self.next()) * TAU / count as f32;
            let out = direction(angle);
            let side = UP.cross(out);
            let reach = 0.76 + self.next() * 0.24;
            let h = match j {
                0 => 0.73,
                3 | 6 => 1.44,
                _ => 1.08 + self.next() * 0.36,
            };
            let foot = out * (0.50 + self.next() * 0.24) - UP * 0.054;
            let elbow = out * reach + side * (self.next() - 0.5) * 0.24 + UP * (h * 0.46);
            let crown = out * (reach - 0.054) + side * (self.next() - 0.5) * 0.42 + UP * h;
            self.strip(foot, elbow, side * 0.033, bark);
            self.strip(foot, elbow, out * 0.027, bark * 0.71);
            self.strip(elbow, crown, side * 0.013, bark);
            let c = shade * (0.76 + self.next() * 0.46);
            // From within the crown the near face is only an arm's length
            // away. Overlap irregular tiers low down. Split the upper twigs
            // into fans of leaves with little slivers of sky in between.
            let half = 0.278 + self.next() * 0.074;
            for tier in 0..5 {
                let t = tier as f32;
                let origin = if tier < 2 {
                    foot.lerp(elbow, 0.25 + 0.44 * t)
                } else {
                    elbow.lerp(crown, 0.10 + 0.33 * (t - 2.))
                };
                let lightness = 0.53 + 0.152 * t;
                for hand in [-1., 1.] {
                    let s = side * hand;
                    // Alternate the joints up each stem. Twisted pairs split
                    // the outline and leave an occasional view underneath.
                    let seed = self.seed + 77414;
                    let base = origin + (crown - foot) * (unit(seed) - 0.50) * 0.084;
                    let extent =
                        half * (0.93 + 0.25 * self.next()) * if tier == 4 { 0.81 } else { 1. };
                    let tip = base
                        + s * extent
                        + UP * (0.34 * self.next() - 0.163)
                        + out * (0.32 * self.next() - 0.12);
                    let plane = (UP
                        + out * (0.90 * self.next() - 0.40)
                        + s * (unit(seed + 1) - 0.5) * 0.86)
                        * h;
                    let depth = if tier < 3 { 0.137 } else { 0.088 };
                    let low = base.lerp(tip, 0.22) - plane * depth;
                    let high = base.lerp(tip, 0.51) + plane * (depth + 0.036);
                    let lip =
                        base.lerp(tip, 0.72) - plane * (depth * (0.54 + unit(seed + 3) * 0.48));
                    let pigment = c * lightness * (0.76 + self.next() * 0.37);
                    self.triangle(
                        [low, base, high],
                        [pigment * 0.54, pigment * 0.8, pigment],
                        out - s,
                        [0x32, 0x08, 0x7f],
                    );
                    self.triangle(
                        [low, lip, high],
                        [pigment * 0.54, pigment * 0.81, pigment],
                        out + s * 0.53,
                        [0x32, 0xb3, 0x7f],
                    );
                    self.triangle(
                        [lip, tip, high],
                        [pigment * 0.81, pigment * 1.28, pigment],
                        out + UP + s,
                        [0xb3, 0xf8, 0x7f],
                    );
                    // Narrow, drooping shoots point back into the bush.
                    // Keep a gap around the eye instead of fading the leaves.
                    if tier > 0 {
                        let joint = base.lerp(tip, 0.15 + 0.3 * unit(seed + 4));
                        let reach = (joint.x.hypot(joint.z) - 0.55).clamp(0.03, 0.21);
                        let bud = joint - out * reach
                            + s * (0.07 + 0.12 * unit(seed + 5))
                            + UP * (self.next() * 0.43 - 0.231);
                        let hue = pigment * (1.05 + unit(seed + 2) * 0.42);
                        let curl = s * (unit(seed + 6) - 0.6) + UP * (unit(seed + 7) - 0.3);
                        self.leaf(joint, bud, curl.normalize() * 0.055, hue, UP - out);
                        if (j + tier) % 2 == 0 {
                            let tip = joint.lerp(bud, 0.54);
                            let end = tip + s * 0.116 + UP * (0.137 - 0.24 * unit(seed + 8));
                            self.leaf(tip, end, (UP - out) * 0.038, hue * 0.81, UP + s);
                        }
                    }
                }
            }
            // Alternate the hand and set of the lateral branches. A few
            // sprays reach down to ankle height to break up the roots.
            for i in 0..4 {
                let s = if (j + i) % 2 == 0 { side } else { -side };
                let base = if i < 2 {
                    foot.lerp(elbow, 0.25 + 0.48 * i as f32)
                } else {
                    elbow.lerp(crown, 0.21 + 0.53 * (i - 2) as f32)
                };
                let rise = if i == 0 {
                    -0.06
                } else {
                    0.072 + self.next() * 0.19
                };
                let tip = base + s * (0.17 + self.next() * 0.21) + out * 0.235 + UP * rise;
                self.strip(base, tip, (s - out) * 0.012, bark);
                let pigment = c.lerp(light, i as f32 * 0.20 + self.next() * 0.21);
                for k in 0..3 {
                    let dir = if k == 1 { s } else { out };
                    let joint = base.lerp(tip, 0.26 + k as f32 * 0.31);
                    let end = joint
                        + dir * (0.166 + self.next() * 0.144)
                        + UP * (0.29 * self.next() - 0.12);
                    let width = if dogwood { 0.083 } else { 0.099 };
                    self.leaf(
                        joint,
                        end,
                        (UP.cross(dir) + UP * 0.66) * width,
                        pigment,
                        out + UP + s,
                    );
                }
            }
        }
    }
    fn shrub(&mut self, briar: bool) {
        let pigment = if briar {
            [0x64833d, 0x83954d, 0x87903c]
        } else {
            [0x477244, 0x547e54, 0x3b7659]
        };
        for j in 0..6 {
            let side = direction(j as f32 * TAU / 5.);
            let width = if j == 0 { 0.66 } else { 0.40 };
            let centre = if j == 0 { Vec3::ZERO } else { side * 0.43 };
            let h = if j == 0 {
                1.22
            } else {
                0.66 + 0.41 * self.next()
            };
            let col = colour(pigment[j % 3]);
            let lower = centre * 0.79 - UP * 0.115;
            let crown = centre + UP * h + side * 0.094;
            // Dark interior of intertwined stems under the new growth.
            let mut ring = [(Vec3::ZERO, Vec3::ZERO); 6];
            for (i, b) in ring.iter_mut().enumerate() {
                let n = direction(i as f32 * TAU / 6. + j as f32);
                let flank = centre
                    + n * width * (0.75 + 0.37 * self.next())
                    + UP * h * (0.35 + 0.21 * self.next());
                let lip = crown + n * width * (0.44 + 0.42 * self.next())
                    - UP * h * (0.06 + 0.21 * self.next());
                *b = (flank, lip);
            }
            for i in 0..6 {
                let (a, u) = ring[i];
                let (b, v) = ring[(i + 1) % 6];
                let n = direction((i as f32 + 0.5) * TAU / 6. + j as f32);
                let s = n.cross(UP);
                let c = col * (0.71 + 0.32 * self.next());
                self.gradient(lower, a, b, [c * 0.26, c * 0.67, c * 0.58], n + UP * 0.16);
                self.gradient(a, u, b, [c * 0.67, c * 0.92, c * 0.58], n + UP * 0.45);
                self.gradient(b, u, v, [c * 0.58, c * 0.92, c * 0.94], n + UP * 0.45);
                self.gradient(u, crown, v, [c * 0.92, c * 1.08, c * 0.94], UP + n * 0.25);
                // Side shoots hang over the last season's wood. New tips
                // break up the skyline instead of ending on a polygon edge.
                let shoot = n * (0.18 + 0.09 * self.next()) - UP * (0.02 + self.next() * 0.18);
                self.leaf(a, a + shoot, s * 0.09, c * 1.17, n + UP);
                let lip = u.lerp(v, 0.45);
                let tip = lip
                    + n * (0.11 + 0.21 * self.next())
                    + UP * (0.12 + 0.24 * self.next())
                    + s * (0.23 * self.next() - 0.115);
                self.strip(lip, tip, s * 0.012, c * 0.65);
                for k in 0..3 {
                    let bud = lip.lerp(tip, 0.11 + 0.345 * k as f32);
                    let hand = if (k + i) % 2 == 0 { 1. } else { -1. };
                    let end = bud
                        + n * 0.114
                        + s * (hand * (0.09 + 0.113 * self.next()))
                        + UP * (self.next() * 0.16 - 0.07);
                    let w = (n * hand - s + UP * 0.59) * 0.049;
                    self.leaf(bud, end, w, c * (1.12 + 0.21 * k as f32), n + UP + s * hand);
                }
                self.leaf(
                    tip.lerp(lip, 0.19),
                    tip + n * 0.085 + UP * 0.087,
                    s * 0.054,
                    c * 1.48,
                    n + UP,
                );
                if briar && (i + j) % 4 == 0 {
                    let berry = lip + n * 0.12;
                    self.face(
                        berry - UP * 0.06,
                        berry - s * 0.035,
                        berry + s * 0.035,
                        colour(0xd95532),
                        n + UP * 0.27,
                    );
                }
            }
        }
    }
    fn climbing(&mut self, red: bool) {
        let outward = Vec3::Z;
        let x = Vec3::X;
        // Fork off an irregular rising stem. A few runners drape back over
        // the growth below. Keep their outlines inside a single 3 m bay.
        let lean = if red { -0.216 } else { 0.18 };
        let trunk = |t: f32| vec3(lean * t + 0.071 * (t * 17.).sin(), t * 2.72, 0.008);
        for j in 0..9 {
            let side = if j % 2 == 0 { 1. } else { -1. };
            let start = if j == 0 { 0. } else { 1. - j as f32 * 0.105 };
            let base = trunk(start);
            let reach = side * (0.36 + 0.56 * self.next()) - base.x * 0.62;
            let height = (0.29 + self.next() * 0.92).min(2.8 - base.y);
            let fall = if j % 3 == 1 {
                0.24
            } else {
                (height + base.y * 0.65) * (0.43 + 0.47 * self.next())
            };
            let shoot = |t: f32| {
                if j == 0 {
                    return trunk(t);
                }
                let u = reach * (1. - (1. - t).powi(3)) + 0.061 * (t * 12.).sin();
                base + vec3(u, t * (height - fall * t), 0.021 * t)
            };
            let n = if j == 0 { 19 } else { 9 };
            for i in 0..n {
                let a = shoot(i as f32 / n as f32);
                let b = shoot((i + 1) as f32 / n as f32);
                let stem = (b - a).cross(outward).normalize() * if j == 0 { 0.018 } else { 0.01 };
                self.strip(a, b, stem, colour(0x635539));
                let hand = if i % 2 == 0 { 1. } else { -1. };
                let delta = x * hand * (0.06 + self.next() * 0.15)
                    - UP * (0.08 + self.next() * 0.17)
                    + outward * (0.051 + self.next() * 0.093);
                let l = colour(if red && self.next() < 0.285 {
                    0xbc5a39
                } else {
                    [0x60813b, 0x37694a, 0x587c41, 0x859545][(i + j) % 4]
                });
                let m = delta.cross(outward) * 0.43;
                let tip = b + delta;
                let mid = b + delta * 0.49 + outward * 0.013;
                // Three-lobed leaf with a light central vein and two folds.
                for side in [-1., 1.] {
                    let n = outward + UP * 0.51 + m * side * 3.;
                    let shoulder = b + delta * 0.23 + m * (1.16 * side);
                    let notch = b + delta * 0.51 + m * (0.69 * side);
                    self.gradient(b, shoulder, mid, [l * 0.57, l * 1.12, l * 0.84], n);
                    self.gradient(shoulder, notch, mid, [l * 1.12, l * 0.92, l * 1.05], n);
                    self.gradient(
                        mid,
                        notch,
                        tip,
                        [l * 1.05, l * 0.92, l * 1.39],
                        n + UP * 0.21,
                    );
                }
            }
        }
    }
}
pub(super) fn model(plant: Plant) -> Vec<u8> {
    let mut m = Mesh {
        mat: plant.material(),
        bytes: Vec::new(),
        seed: plant as u32 * 7927 + 17,
    };
    match plant {
        Tuft | Bent => m.tuft(plant == Bent),
        Oats | Sedge => m.sedge(plant == Oats),
        Fern => m.fern(),
        Willowherb | Daisy => m.flowers(plant == Willowherb),
        Privet | Briar => m.shrub(plant == Briar),
        Hazel | Dogwood => m.thicket(plant == Dogwood),
        Ivy | Creeper => m.climbing(plant == Creeper),
        Bracken | MoorGrass => m.hillside(plant == Bracken),
    }
    m.bytes
}

#[test]
fn roots_and_wall_climbers_stay_fixed_in_wind() {
    for kind in [
        Tuft, Bent, Sedge, Oats, Fern, Daisy, Willowherb, Privet, Briar, Ivy, Creeper, Bracken,
        MoorGrass, Hazel, Dogwood,
    ] {
        let bytes = model(kind);
        assert!(!bytes.is_empty() && bytes.len() % 72 == 0);
        assert_eq!(kind.cover().is_some(), kind.material() <= 155);
        if kind.material() == 154 {
            // The shader selects a whole face using a flat tag. All three
            // corners must agree on whether it has leaf coordinates.
            let mut blades = 0;
            for face in bytes.chunks_exact(72) {
                let marked = face[23] > 0;
                assert!(face.chunks_exact(24).all(|v| (v[23] > 0) == marked));
                blades += usize::from(marked);
            }
            assert!(blades > 0 && blades < bytes.len() / 72);
        }
        let wall = matches!(kind, Ivy | Creeper);
        let mut rooted = false;
        let mut sways = false;
        let mut top = 0.0f32;
        for v in bytes.chunks_exact(24) {
            let x = f32::from_le_bytes(v[..4].try_into().unwrap());
            let y = f32::from_le_bytes(v[4..8].try_into().unwrap());
            let z = f32::from_le_bytes(v[8..12].try_into().unwrap());
            if matches!(kind, Hazel | Dogwood) {
                assert!(x.hypot(z) > 0.40, "stem crossed the central hollow");
            }
            assert_eq!(v[21], kind.material());
            if wall {
                assert!(x.abs() < 1.5, "{kind:?} reaches the neighbouring bay");
            }
            if wall || y <= 0.0 {
                assert_eq!(v[22], 0, "moving anchor on {kind:?}");
            }
            rooted |= y <= 0.0;
            sways |= v[22] > 0;
            top = top.max(y);
        }
        assert!(rooted && sways != wall, "{kind:?}");
        if let Some((_, height)) = kind.cover() {
            assert!(top >= height, "AI cover above the tips of {kind:?}");
        }
    }
}
