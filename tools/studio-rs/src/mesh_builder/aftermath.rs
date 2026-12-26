//! Grounded, cosmetic details at specific points of use. The large objects
//! (including overturned bins, barricades and crashed cars) are ordinary
//! measured props. Nothing added here should stop a footstep or a bullet.
//!
//! Use the actual road mesh. The centre of a bin, a kerb a metre away and
//! the pieces tipped onto the road can all stand at different heights.
use super::{Frame, MeshStream, Scene, SolvedScene, Vertex, PI};
use crate::wfc_solver::hash_int;
use glam::{Vec2, Vec3, Vec3Swizzles};
use std::collections::HashMap;

type Dye = [f32; 3];
const INK: Dye = [0.056, 0.063, 0.089];
const SOOT: Dye = [0.124, 0.128, 0.157];
const ZINC: Dye = [0.521, 0.548, 0.587];
const GLASS: Dye = [0.274, 0.476, 0.483];
const PAPER: Dye = [0.737, 0.723, 0.651];
const KRAFT: Dye = [0.562, 0.421, 0.278];
const RUST: Dye = [0.397, 0.233, 0.17];
const ENAMEL: [Dye; 5] = [
    [0.612, 0.053, 0.195],
    [0.134, 0.31, 0.566],
    [0.825, 0.494, 0.138],
    [0.178, 0.371, 0.298],
    [0.427, 0.124, 0.208],
];

fn cell(k: f32) -> i32 {
    (k / 5.).floor() as i32
}
struct Paving<'a> {
    verts: &'a [Vertex],
    index: HashMap<(i32, i32), Vec<usize>>,
}
impl<'a> Paving<'a> {
    fn index(verts: &'a [Vertex]) -> Self {
        let mut index: HashMap<_, Vec<usize>> = HashMap::new();
        for (i, tri) in verts.chunks_exact(3).enumerate() {
            if tri[0].layer != 0. || tri[0].norm[1] < 0.87 || tri[0].mat == 6. {
                continue;
            }
            let a = Vec3::from(tri[0].pos);
            let b = Vec3::from(tri[1].pos);
            let c = Vec3::from(tri[2].pos);
            let lo = a.min(b).min(c);
            let hi = a.max(b).max(c);
            for x in cell(lo.x)..=cell(hi.x) {
                for z in cell(lo.z)..=cell(hi.z) {
                    index.entry((x, z)).or_default().push(i * 3);
                }
            }
        }
        Self { verts, index }
    }

    fn top(&self, p: Vec2) -> Option<(f32, f32)> {
        let mut top = None;
        for &i in self.index.get(&(cell(p.x), cell(p.y)))? {
            let a = Vec3::from(self.verts[i].pos);
            let b = Vec3::from(self.verts[i + 1].pos) - a;
            let c = Vec3::from(self.verts[i + 2].pos) - a;
            let q = p - a.xz();
            let area = b.xz().perp_dot(c.xz());
            if area.abs() < 0.000001 {
                continue;
            }
            let u = q.perp_dot(c.xz()) / area;
            let v = b.xz().perp_dot(q) / area;
            if u.min(v) < -0.00002 || u + v > 1.00002 {
                continue;
            }
            let y = a.y + b.y * u + c.y * v;
            if top.is_none_or(|(last, _)| y > last) {
                top = Some((y, self.verts[i].mat));
            }
        }
        top
    }
    // Reject pieces straddling a kerb or hanging over an edge. Include the
    // centre, or a thin gutter channel can pass between all four corners.
    fn set(&self, mut f: Frame, r: f32) -> Option<Frame> {
        let p = Vec2::new(f.ox, f.oz);
        let y = self.top(p)?.0;
        for d in [Vec2::X, -Vec2::X, Vec2::Y, -Vec2::Y] {
            if (self.top(p + r * d)?.0 - y).abs() > 0.029 {
                return None;
            }
        }
        f.oy = y + 0.013;
        Some(f)
    }
}

// A cluster has its own sequence. Adding a stop at the other end of a map
// cannot rearrange a pile, change its colours or move a tyre track.
struct Toss(u32);
impl Toss {
    fn at(f: Frame) -> Self {
        let x = (f.ox * 25.).round() as i32;
        let z = (f.oz * 25.).round() as i32;
        Self(hash_int(x ^ z.rotate_left(16)))
    }
    fn pick(&mut self, n: usize) -> usize {
        self.0 = hash_int(self.0 as i32);
        self.0 as usize % n
    }
    fn range(&mut self, a: f32, b: f32) -> f32 {
        a + (b - a) * self.pick(16384) as f32 / 16384.
    }
}

fn scrap(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, c: Dye) {
    let w = w * 0.5;
    let d = d * 0.5;
    let a = f.pt(-w, 0., -d);
    let b = f.pt(-w, 0., d);
    let u = f.pt(w, h, d * 0.62);
    let v = f.pt(w, 0., -d * 0.881);
    s.tri(a, b, u, c, 0., 1., None);
    s.tri(u, v, a, c, 0., 1., None);
}

// Folded broadsheet, pink pay slip or oily fast-food wrapper.
pub(crate) fn newsprint(s: &mut MeshStream, f: Frame, tint: Dye, tabloid: bool) {
    let (w, d) = if tabloid {
        (0.196, 0.233)
    } else {
        (0.103, 0.123)
    };
    let a = |x, z| f.pt(x, 0., z);
    let l = |x, z| f.pt(x, if tabloid { 0.035 } else { 0.057 }, z);
    s.quad(
        a(-w, -d),
        a(-w, d),
        a(w * 0.47, d),
        a(w * 0.47, -d),
        PAPER,
        0.,
        1.,
        None,
    );
    s.quad(
        a(w * 0.47, -d),
        a(w * 0.47, d),
        l(w, d),
        l(w, -d),
        if tabloid { PAPER } else { tint },
        0.,
        1.,
        None,
    );
    let mut ink = |x: f32, z: f32, dx: f32, dz: f32, col| {
        let p = |x, z| f.pt(x, 0.006, z);
        s.quad(
            p(x, z),
            p(x, z + dz),
            p(x + dx, z + dz),
            p(x + dx, z),
            col,
            0.,
            1.,
            None,
        );
    };
    ink(-0.917 * w, -0.88 * d, 1.313 * w, 0.314 * d, tint);
    if tabloid {
        ink(-0.904 * w, -0.471 * d, 0.711 * w, 0.824 * d, SOOT);
        for i in 0..5 {
            ink(
                -0.071 * w,
                (-0.455 + i as f32 * 0.177) * d,
                0.451 * w,
                0.081 * d,
                ZINC,
            );
        }
        ink(-0.91 * w, 0.485 * d, 1.261 * w, 0.121 * d, INK);
        ink(-0.91 * w, 0.687 * d, 0.883 * w, 0.117 * d, ZINC);
    } else {
        ink(-0.914 * w, -0.178 * d, 1.193 * w, 0.124 * d, SOOT);
    }
}

fn drink(s: &mut MeshStream, f: Frame, c: Dye, upright: bool) {
    // An aluminium pull-tab tin with crimped ends. A discarded one is more
    // often on its side, exposing both the base and the open tab.
    let p = |t: f32, i: usize, r: f32| {
        let (sn, cs) = ((i % 7) as f32 * 2. * PI / 7.).sin_cos();
        if upright {
            f.pt(sn * r, t, cs * r)
        } else {
            f.pt(t - 0.072, 0.039 - sn * r, cs * r)
        }
    };
    for i in 0..7 {
        let mut last = (0., 0.033);
        for (t, r, col) in [
            (0.022, 0.042, ZINC),
            (0.094, 0.041, c),
            (0.117, 0.041, PAPER),
            (0.144, 0.032, ZINC),
        ] {
            s.quad(
                p(last.0, i, last.1),
                p(last.0, i + 1, last.1),
                p(t, i + 1, r),
                p(t, i, r),
                col,
                3.,
                1.,
                None,
            );
            last = (t, r);
        }
        s.tri(
            p(0.144, 0, 0.),
            p(0.144, i, 0.032),
            p(0.144, i + 1, 0.032),
            ZINC,
            3.,
            1.,
            None,
        );
        if !upright {
            s.tri(
                p(0., 0, 0.),
                p(0., i + 1, 0.033),
                p(0., i, 0.033),
                SOOT,
                3.,
                1.,
                None,
            );
        }
    }
}

// Soft, tied refuse sacks. A pinched neck, an off-axis knot and unequal
// folds keep these distinct from the much larger searchable duffels.
pub(crate) fn sack(s: &mut MeshStream, f: Frame, size: f32, blue: bool) {
    let colour = if blue {
        [0.151, 0.211, 0.327]
    } else {
        [0.103, 0.113, 0.153]
    };
    let crease = [0.956, 1.22, 0.883, 1.04, 0.863, 1.15, 1.069, 0.861, 1.084];
    let ring = |i: usize, j: usize| {
        let k = i % crease.len();
        let (r, h, drift) = [
            (0.169, 0., 0.),
            (0.226, 0.114, 0.),
            (0.179, 0.271, 0.023),
            (0.035, 0.363, 0.064),
            (0.073, 0.435, 0.034),
        ][j];
        let (sn, cs) = (k as f32 * 2. * PI / 9. + 0.12 * j as f32).sin_cos();
        let rr = if j == 0 { r } else { r * crease[k] };
        let y = if j == 0 {
            0.
        } else {
            h + 0.067 * (crease[k] - 1.)
        };
        f.pt(
            size * (rr * cs + drift),
            size * y,
            size * (rr * sn * 0.827 - drift),
        )
    };
    for i in 0..9 {
        for j in 0..4 {
            let c = if j == 3 {
                INK
            } else {
                colour.map(|v| v * crease[i])
            };
            s.quad(
                ring(i, j),
                ring(i, j + 1),
                ring(i + 1, j + 1),
                ring(i + 1, j),
                c,
                0.,
                1.,
                None,
            );
        }
        s.tri(
            ring(i + 1, 4),
            ring(i, 4),
            f.pt(size * 0.034, size * 0.414, -size * 0.034),
            INK,
            0.,
            1.,
            None,
        );
    }
}

// A bent carton, outward-splayed side flaps, shadow inside, strip of tape.
fn carton(s: &mut MeshStream, f: Frame, c: Dye) {
    let p = |x, y, z| f.pt(x, y, z);
    let w = 0.183;
    let d = 0.136;
    let h = 0.175;
    s.quad(
        p(-w, 0., -d),
        p(-w, 0., d),
        p(w, 0., d),
        p(w, 0., -d),
        RUST,
        0.,
        1.,
        None,
    );
    for dir in [-1., 1.] {
        let z = dir * d;
        let x = dir * w;
        s.quad(
            p(-x, 0., z),
            p(x, 0., z),
            p(x, h, z),
            p(-x, h, z),
            KRAFT,
            0.,
            1.,
            None,
        );
        s.quad(
            p(x, 0., z),
            p(x, 0., -z),
            p(x, h, -z),
            p(x, h, z),
            KRAFT,
            0.,
            1.,
            None,
        );
        s.quad(
            p(x, h, z),
            p(x, h, -z),
            p(1.361 * x, h + 0.053, -z),
            p(1.36 * x, h + 0.081, z),
            KRAFT,
            0.,
            1.,
            None,
        );
        s.quad(
            p(-x, h, z),
            p(x, h, z),
            p(x, h - 0.051, 1.79 * z),
            p(-x, h - 0.079, 1.75 * z),
            KRAFT,
            0.,
            1.,
            None,
        );
        let face = f.local(0., 0., z * 1.059, if dir < 0. { PI } else { 0. }, 1.);
        face.decal(s, 0., 0.041, 0., 0.313, 0.043, c, 0.);
        face.decal(s, -0.063, 0.019, 0.005, 0.114, 0.092, PAPER, 0.);
    }
}

struct Ground<'a> {
    road: Paving<'a>,
    out: MeshStream,
}
impl Ground<'_> {
    // The two traces swerve together. Sample each edge of each section to
    // hug the road camber, and break off at a kerb or unpaved strip.
    fn skid(&mut self, f: Frame, drift: f32, length: f32) {
        let mark = |t: f32, x: f32| {
            let p = Vec3::from(f.pt(x + drift * t * t, 0., 1.216 + length * t));
            let (y, mat) = self.road.top(p.xz())?;
            (mat == 2. || mat == 116.).then_some([p.x, y + 0.017, p.z])
        };
        for side in [-1., 1.] {
            let mut old = None;
            for i in 0..=13 {
                let t = i as f32 / 13.;
                let x = side * 0.749;
                let r = 0.103 - t * t * 0.061;
                let (Some(a), Some(b)) = (mark(t, x - r), mark(t, x + r)) else {
                    break;
                };
                if (a[1] - b[1]).abs() > 0.025 {
                    break;
                }
                if let Some((c, d)) = old {
                    let c: [f32; 3] = c;
                    if (a[1] - c[1]).abs() > 0.069 {
                        break;
                    }
                    let col = INK.map(|v| v * (0.723 + t * 0.665));
                    self.out.quad(c, a, b, d, col, 0., 1., None);
                }
                old = Some((a, b));
            }
        }
    }
    fn wreck(&mut self, f: Frame, id: &str, mut rng: Toss, recovery: bool) {
        let crushed = id == "front-impact";
        let on_side = id == "rolled-van";
        let stacked = id == "wreck-stack";
        let side = if rng.pick(2) == 0 { -1. } else { 1. };
        if crushed && !recovery {
            self.skid(f, side * rng.range(0.513, 2.374), rng.range(4.359, 8.33));
        }
        // The crushed radiator is on -Z. A van sheds parcels through its
        // open rear (+Z), a stripped body leaves glass at the passenger door.
        let pivot = if on_side {
            f.local(0.287, 0., 2.337, -0.28, 1.)
        } else if crushed {
            f.local(0.413, 0., -2.015, PI + 0.197, 1.)
        } else if stacked {
            f.local(1.497 * side, 0., 2.34, 0.82 * side, 1.)
        } else {
            f.local(0.883 * side, 0., 0.029, PI * 0.5 * side, 1.)
        };
        let n = if crushed {
            32
        } else if on_side {
            19
        } else {
            14
        };
        for i in 0..n {
            let t = rng.range(0., 1.);
            let r = 0.517 + 1.069 * t;
            let x = rng.range(-r, r);
            let z = t * t * if stacked { 1.449 } else { 3.22 } + 0.134;
            let p = pivot.local(x, 0., z, rng.range(-PI, PI), 1.);
            let Some(g) = self.road.set(p, 0.122) else {
                continue;
            };
            if on_side && i % 3 == 1 {
                newsprint(&mut self.out, g, ENAMEL[i % 5], i % 2 == 1);
            } else {
                let swatch = [SOOT, GLASS, ZINC, INK, GLASS, RUST, SOOT, GLASS, ENAMEL[1]];
                let c = swatch[rng.pick(swatch.len())];
                let w = rng.range(0.033, 0.158);
                let d = rng.range(0.059, 0.195);
                scrap(&mut self.out, g, w, d, rng.range(0.021, 0.077), c);
            }
        }
        if on_side {
            for (x, z) in [(0.419, 0.491), (-0.81, 1.338), (0.341, 2.815)] {
                if let Some(g) = self
                    .road
                    .set(pivot.local(x, 0., z, rng.range(-1.97, 1.581), 1.), 0.249)
                {
                    carton(&mut self.out, g, ENAMEL[1]);
                }
            }
        } else if crushed {
            // Two bends in the separated trim strip. One indicator lens is
            // still attached to it. Keep it too low to resemble usable cover.
            if let Some(g) = self
                .road
                .set(pivot.local(-0.669, 0., 1.146, side * 0.723, 1.), 0.53)
            {
                g.box3(&mut self.out, 0., 0., 0., 0.759, 0.097, 0.116, SOOT, 3.);
                g.box3(
                    &mut self.out,
                    0.,
                    0.082,
                    0.03,
                    0.773,
                    0.048,
                    0.061,
                    ZINC,
                    3.,
                );
                let end = g.local(-0.341, 0.004, 0., -0.653, 1.);
                end.box3(
                    &mut self.out,
                    -0.153,
                    0.004,
                    0.,
                    0.327,
                    0.087,
                    0.137,
                    RUST,
                    3.,
                );
                end.box3(
                    &mut self.out,
                    -0.219,
                    0.074,
                    0.,
                    0.124,
                    0.064,
                    0.112,
                    ENAMEL[2],
                    3.,
                );
            }
        }
    }

    fn litter(&mut self, f: Frame, kind: &str) {
        let mut rng = Toss::at(f);
        let side = if rng.pick(2) == 0 { -1. } else { 1. };
        // Local centre, radius along the kerb, spill into the road, number
        // of pieces. Tickets and wrappers blow farther than scrap or glass.
        let (x, z, width, depth, items) = match kind {
            "tipped-bin" => (1.12, 0.139, 1.731, 2.17, 24),
            "bins" | "bulk-bin" | "dustcart-bin" => (side * 0.83, 0.816, 1.378, 1.43, 12),
            "dustbin" => (side * 0.37, 0.329, 0.91, 1.17, 6),
            "garbage-truck" => (side * 0.749, 3.781, 1.919, 1.773, 16),
            "skip" => (side * 1.18, 1.741, 1.25, 2.05, 14),
            "sacks" => (side * 0.41, 0.537, 1.29, 0.831, 7),
            "shelter" => (side * 1.367, 0.88, 1.28, 1.477, 8),
            "stop" => (side * 2.971, 0.394, 2.443, 1.746, 13),
            "news" => (side * 1.36, 1.37, 1.55, 2.027, 12),
            "phone-booth" => (side * 0.627, 0.605, 0.771, 0.852, 5),
            "market-cart" | "roll-cage" | "carton-load" => (side * 0.895, 0.952, 1.482, 1.711, 16),
            "drum-screen" | "trestle" | "pinned-sleepers" | "sandbag-row" | "sandbag-corner"
            | "Barrier" | "Screen"
                if rng.pick(4) != 0 =>
            {
                (side * 0.972, 0.451, 1.06, 1.076, 6)
            }
            "streetlight" if rng.pick(3) == 0 => (side * 0.475, 0.168, 1.49, 0.911, 6),
            "freight-box" | "gen-trailer" | "Generator" if rng.pick(3) == 0 => {
                (side * 1.239, 0.918, 1.446, 0.98, 7)
            }
            _ => return,
        };
        let pile = f.local(x, 0., z, 0., 1.);
        let refuse = matches!(
            kind,
            "bulk-bin" | "bins" | "dustcart-bin" | "skip" | "garbage-truck"
        );
        let packaging = matches!(
            kind,
            "market-cart" | "carton-load" | "roll-cage" | "freight-box" | "skip"
        );
        let public = matches!(kind, "stop" | "news" | "phone-booth" | "shelter");
        let mut used: Vec<(Vec2, f32)> = Vec::with_capacity(items + 2);
        for i in 0..(items + rng.pick(items / 2)) {
            let t = rng.range(0., 1.);
            let drift = if kind == "tipped-bin" { 0.893 * t } else { 0. };
            let u = rng.range(-width, width) * (0.553 + t * 0.561) + drift;
            let v = depth * t * t + 0.091;
            let p = pile.local(u, 0., v, rng.range(-PI, PI), 1.);
            let r = rng.pick(12);
            let radius = if i < 2 && (refuse || packaging) {
                0.237
            } else if r == 0 && public {
                0.193
            } else if r < 4 {
                0.131
            } else {
                0.068
            };
            let pos = Vec2::new(u, v);
            if used
                .iter()
                .any(|(q, w)| (*q - pos).length_squared() < (w + radius).powi(2))
            {
                continue;
            }
            let Some(g) = self.road.set(p, radius) else {
                continue;
            };
            used.push((pos, radius));
            let col = ENAMEL[rng.pick(ENAMEL.len())];
            if i < 2 && packaging {
                carton(&mut self.out, g, col);
            } else if i < 2 && refuse && rng.pick(7) != 1 {
                sack(&mut self.out, g, rng.range(0.717, 1.126), rng.pick(3) == 0);
            } else if r < 4 {
                newsprint(&mut self.out, g, col, r == 0 && public);
            } else if r == 4 || (r == 6 && (refuse || public)) {
                drink(&mut self.out, g, col, rng.pick(5) == 0);
            } else {
                let colour = [KRAFT, PAPER, SOOT, col, ZINC, KRAFT, INK][rng.pick(7)];
                scrap(
                    &mut self.out,
                    g,
                    rng.range(0.069, 0.188),
                    rng.range(0.061, 0.165),
                    rng.range(0.024, 0.092),
                    colour,
                );
            }
        }
    }
}

pub(super) fn streets(s: &mut MeshStream, scene: &Scene, solved: &SolvedScene) {
    let mut g = Ground {
        road: Paving::index(&s.verts),
        out: MeshStream::with_capacity(90000),
    };
    for p in &scene.props {
        if p.y.abs() > 0.01 {
            continue;
        }
        let f = Frame::new(p.x, 0., p.z, p.angle, 1.);
        match p.asset_id.as_str() {
            id @ ("front-impact" | "burnt-shell" | "rolled-van" | "wreck-stack") => {
                let stored = solved.blackpine
                    && (-224. ..-155.).contains(&p.x)
                    && (-25. ..21.).contains(&p.z);
                g.wreck(f, id, Toss::at(f), stored);
            }
            id => g.litter(f, id),
        }
    }
    for post in &solved.urban.street_lamps {
        g.litter(
            Frame::new(post.x, 0., post.z, post.angle, 1.),
            "streetlight",
        );
    }
    if solved.blackpine {
        crate::blackpine::collection_points(|f, id| {
            if id == "Generator" {
                crate::blackpine::feed(&mut g.out, f, |p| g.road.top(p).map(|e| e.0));
            }
            g.litter(f, id);
        });
    } else if solved.highcross {
        crate::highcross::collection_points(|f, id| g.litter(f, id));
    }
    s.verts.extend(g.out.verts);
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn follows_negative_cells_and_rejects_a_kerb() {
        let mut s = MeshStream::with_capacity(36);
        let f = Frame::new(-5., 0., -5., 0., 0.);
        f.box3(&mut s, 0., -1., 0., 4., 1.125, 4., INK, 2.);
        f.box3(&mut s, 1., 0., 0., 2., 0.256, 4., PAPER, 13.);
        let road = Paving::index(&s.verts);
        assert!(road.set(f.local(0.05, 0., 0., 0., 1.), 0.22).is_none());
        assert!(road.set(f.local(-2., 0., 0., 0., 1.), 0.22).is_none());
        for (x, y) in [(-0.44, 0.125), (0.36, 0.256)] {
            let at = road.set(f.local(x, 0., 0., 0., 1.), 0.22).unwrap();
            assert!((at.oy - 0.013 - y).abs() < 0.001);
        }
    }
    #[test]
    fn nothing_tracks_across_grass() {
        let mut s = MeshStream::with_capacity(36);
        let f = Frame::new(0., 0., 0., 0., 0.);
        f.box3(&mut s, 0., -1., 0., 14., 1., 32., INK, 134.);
        let mut g = Ground {
            road: Paving::index(&s.verts),
            out: MeshStream::with_capacity(0),
        };
        g.skid(f, 0.736, 5.);
        assert!(g.out.verts.is_empty());
    }
}
