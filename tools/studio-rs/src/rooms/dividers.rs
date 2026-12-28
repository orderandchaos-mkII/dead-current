//! Upstairs walls are planned before the furniture. An opening belongs to
//! one panel, so accepting a door and reserving its approach are atomic.
use super::{centre, finishes::paint, Axes, Fit, Floor, Plan, Use};
use crate::{
    assets::Size,
    catalogue::{palette::*, tint},
    footprint::{Rect, SHELL},
    mesh_builder::{Frame, MeshStream},
    wfc_solver::{hash_int, SolvedBuilding},
};
use glam::{vec2, Vec2};
use std::f32::consts::PI;

pub const HEIGHT: f32 = 2.27;
pub const GAP: f32 = 1.58;
const DEPTH: f32 = 0.164;
#[derive(Default)]
pub struct Draft {
    pub walls: Vec<Fit>,
    pub rooms: Vec<Rect>,
    pub shared: Option<Rect>,
    pub corridor: Option<Rect>,
}
impl Fit {
    pub fn partition(self) -> bool {
        self.source == "joinery"
    }
    pub fn opening(self) -> Option<Rect> {
        if self.id != "door-return" {
            return None;
        }
        let r = self.rect;
        Some(Rect::aligned(
            r.c + r.side * (r.half.x + GAP * 0.5),
            r.front,
            vec2(GAP * 0.5, DEPTH * 0.5),
        ))
    }
}

impl Draft {
    // Runs increase along the panel's right axis, with an optional opening
    // at the far end. The exported collider uses the untrimmed dimensions.
    fn run(&mut self, from: Vec2, to: Vec2, door: bool, h: f32, zone: Use) {
        let x = to - from;
        let w = x.length() - if door { GAP } else { 0. };
        if w < 0.17 {
            return;
        }
        let v = x.normalize();
        let rect = Rect::aligned(from + v * w * 0.5, v.perp(), vec2(w, DEPTH) * 0.5);
        let size = Size {
            bounds: [w, h, DEPTH],
            center: [0., h * 0.5, 0.],
        };
        self.walls.push(Fit {
            source: "joinery",
            id: if door { "door-return" } else { "partition" },
            size,
            scale: 1.,
            rect,
            zone,
        });
    }

    /// A landing and service room at the stair end, a straight or offset
    /// central walk, then separate guest rooms along the two outside walls.
    fn lodging(&mut self, b: &SolvedBuilding, f: Floor, seed: u32, h: f32) {
        let bounds = b.bounds;
        let swap = bounds.w < bounds.d || (bounds.w == bounds.d && seed % 2 == 0);
        let (u, v, long, short) = if swap {
            (Vec2::Y, Vec2::X, bounds.d, bounds.w)
        } else {
            (Vec2::X, Vec2::Y, bounds.w, bounds.d)
        };
        let o = vec2(bounds.x0, bounds.z0);
        let mid = short * 0.5 + [-0.653, 0., 0.653][(seed % 3) as usize];
        let m = 1.13;
        let groups = (long / 6.).floor() as usize;
        let span = long / groups as f32;
        let t = SHELL - 0.021;
        self.corridor = Some(Rect::aligned(
            o + u * long * 0.5 + v * mid,
            v,
            vec2(long * 0.5, m),
        ));
        for (row, (start, end)) in [(t, mid - m), (short - t, mid + m)].into_iter().enumerate() {
            let n = if row == 0 { v } else { -v };
            let depth = (end - start).abs();
            for j in 0..groups {
                let a = if j == 0 { t } else { span * j as f32 };
                let z = if j + 1 == groups {
                    long - t
                } else {
                    span * (j + 1) as f32
                };
                let suite = Rect::aligned(
                    o + u * ((a + z) * 0.5) + v * ((start + end) * 0.5),
                    n,
                    vec2(z - a, depth) * 0.5,
                );
                let stairs = crate::stairs::reserved(b, suite, 0.33);
                // Give the hotel office the first available room alongside
                // the landing, even if the old end suite is now a stair.
                let staff = row == 1 && self.shared.is_none() && !stairs;
                let use_here = if staff || stairs { f.back } else { f.front };
                if j > 0 {
                    self.run(
                        o + u * a + v * start,
                        o + u * a + v * end,
                        false,
                        h,
                        use_here,
                    );
                }
                if stairs {
                    continue;
                }
                if staff {
                    self.shared = Some(suite)
                } else {
                    self.rooms.push(suite)
                }
                let mut l = o + u * a + v * end;
                let mut r = o + u * z + v * end;
                if (seed as usize + j + row) % 2 == 1 {
                    std::mem::swap(&mut l, &mut r)
                }
                let pivot = r - (r - l).normalize() * if seed % 5 == 0 { 1.453 } else { 0.822 };
                self.run(l, pivot, true, h, use_here);
                self.run(pivot, r, false, h, use_here);
            }
        }
    }
}

pub fn plan(b: &SolvedBuilding, level: u32, f: Floor, axes: Axes, seed: u32) -> Draft {
    let mut draft = Draft::default();
    let h = b.style.story_height - 0.072;
    if level == 0 || b.spec.landmark == Some("spindle_works") {
        return draft;
    }
    if b.spec.id == "hotel"
        && matches!(f.front, Use::Bedroom | Use::Bedsit)
        && b.bounds.w.min(b.bounds.d) >= 12.
    {
        draft.lodging(b, f, seed, h);
        return draft;
    }
    let occupied = |p: Vec2| {
        b.cells
            .iter()
            .any(|c| c.floors > level && centre(c.gx, c.gz).distance_squared(p) < 0.01)
    };
    let count = b.cells.iter().filter(|c| c.floors > level).count();
    if count < 9 || (f.plan == Plan::Island && count < 16) {
        return draft;
    }
    // Group contiguous edges of the two activities. Keep a doorway on
    // shorter returns. Long warehouses and wards get a second exit.
    let mut runs = Vec::new();
    for cell in b.cells.iter().filter(|c| c.floors > level) {
        let p = centre(cell.gx, cell.gz);
        for n in [Vec2::X, Vec2::Y] {
            let q = p + n * 3.;
            if !occupied(q) || f.rear(axes, p) == f.rear(axes, q) {
                continue;
            }
            runs.push(((p + q) * 0.5, n));
        }
    }
    while let Some((mut p, n)) = runs.pop() {
        let side = -n.perp();
        let mut q = p;
        for (at, v) in [(&mut p, -side), (&mut q, side)] {
            while let Some(i) = runs
                .iter()
                .position(|&(c, normal)| n == normal && c.distance_squared(*at + v * 3.) < 0.01)
            {
                *at = runs.swap_remove(i).0;
            }
        }
        let edge = |c: Vec2| !occupied(c - n * 1.5) && !occupied(c + n * 1.5);
        let left = p - side
            * if edge(p - side * 3.) {
                1.52 - SHELL
            } else {
                1.5
            };
        let right = q + side
            * if edge(q + side * 3.) {
                1.52 - SHELL
            } else {
                1.5
            };
        let k = hash_int((seed ^ ((p.x + p.y) as i32 as u32)) as i32);
        let len = left.distance(right);
        let groups = (len / 8.5).ceil().max(1.) as usize;
        for j in 0..groups {
            let mut a = left.lerp(right, j as f32 / groups as f32);
            let mut z = left.lerp(right, (j + 1) as f32 / groups as f32);
            if (k as usize + j) % 2 != 0 {
                std::mem::swap(&mut a, &mut z)
            }
            let span = a.distance(z);
            let tail = if span < 3.7 {
                0.335
            } else {
                span * [0.17, 0.264, 0.435][k as usize % 3]
            };
            let end = z + (a - z).normalize() * tail;
            draft.run(a, end, true, h, f.back);
            draft.run(end, z, false, h, f.back);
        }
    }
    draft
}

fn digits(f: Frame, s: &mut MeshStream, mut value: u32) {
    // A three-digit plate over the latch side of the door.
    for i in 0..3 {
        let bits = [0x3f, 6, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 7, 0x7f, 0x6f][value as usize % 10];
        value /= 10;
        let x = 0.124 - i as f32 * 0.124;
        for (j, (dx, y)) in [
            (0., 0.074),
            (0.04, 0.037),
            (0.04, -0.037),
            (0., -0.074),
            (-0.04, -0.037),
            (-0.04, 0.037),
            (0., 0.),
        ]
        .into_iter()
        .enumerate()
        {
            if bits & (1 << j) == 0 {
                continue;
            }
            let (w, h) = if dx == 0. {
                (0.076, 0.015)
            } else {
                (0.015, 0.067)
            };
            f.label(s, x + dx, y - h * 0.5, 0.007, w, h, CREAM);
        }
    }
}

pub fn build(s: &mut MeshStream, f: Frame, a: Fit, seed: u32, number: Option<u32>) {
    let [w, h, d] = a.size.bounds;
    let (wall, trim, coat) = paint(a.zone, seed);
    let finish = if a.zone.home() { 57. } else { 3. };
    let top = if a.zone.home() {
        coat
    } else {
        tint(ZINC, 1.11)
    };
    f.box3(s, 0., 0., 0., w, h, d, top, 55.);
    let door = a.opening().is_some();
    for sign in [1., -1.] {
        let g = f.local(0., 0., sign * d * 0.5, if sign > 0. { 0. } else { PI }, 1.);
        g.label(s, 0., 0.012, 0.004, w - 0.008, 0.855, wall);
        g.box3(s, 0., 0.003, 0.012, w - 0.006, 0.136, 0.028, trim, finish);
        g.box3(s, 0., 0.851, 0.012, w - 0.006, 0.061, 0.031, trim, finish);
        g.label(s, 0., 0.943, 0.005, w - 0.012, 0.02, trim);
        if !door {
            continue;
        }
        let x = (w * 0.5 - 0.325) * sign;
        if let Some(number) = number {
            g.box3(s, x, 1.496, 0.017, 0.477, 0.263, 0.041, trim, 3.);
            digits(g.local(x, 1.628, 0.042, 0., 2.), s, number);
            g.decal(s, x, 1.777, 0.018, 0.29, 0.026, OCHRE, 74.);
        } else {
            g.box3(s, x, 1.212, 0.011, 0.144, 0.173, 0.043, CREAM, 13.);
            g.label(s, x, 1.26, 0.039, 0.046, 0.069, IRON);
        }
    }
    if door {
        let c = (w + GAP) * 0.5;
        f.box3(s, c, HEIGHT, 0., GAP, h - HEIGHT, d, top, 55.);
        f.box3(
            s,
            c,
            HEIGHT - 0.04,
            0.,
            GAP + 0.19,
            0.129,
            d + 0.083,
            trim,
            finish,
        );
        for side in [-1., 1.] {
            f.box3(
                s,
                c + side * (GAP * 0.5 + 0.023),
                0.,
                0.,
                0.115,
                HEIGHT + 0.061,
                d + 0.081,
                trim,
                finish,
            );
        }
    }
}
