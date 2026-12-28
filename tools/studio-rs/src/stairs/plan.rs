//! All stairs are dimensioned before either floor is dressed. A run includes
//! the two nosings at its ends. Flat runs are intermediate landings. The
//! entrance and exit pads stay on the floor slab, outside the opening.
use super::{schedule, Form, Use};
use crate::{
    footprint::{Rect, FLOOR},
    wfc_solver::SolvedBuilding,
};
use glam::{vec2, Vec2};

#[derive(Clone, Copy, Debug)]
pub struct Run {
    pub a: Vec2,
    pub b: Vec2,
    pub width: f32,
    pub lo: f32,
    pub hi: f32,
}
impl Run {
    pub fn dir(self) -> Vec2 {
        (self.b - self.a).normalize()
    }
    #[cfg(test)]
    pub fn rect(self) -> Rect {
        Rect::aligned(
            (self.a + self.b) * 0.5,
            self.dir(),
            vec2(self.width, self.a.distance(self.b)) * 0.5,
        )
    }
    pub fn flat(self) -> bool {
        self.lo == self.hi
    }
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub enum EdgeKind {
    Cheek,
    Bottom,
    Top,
    Void,
    Divider,
    Balcony,
}
impl EdgeKind {
    pub fn gate(self) -> u8 {
        match self {
            Self::Bottom => 1,
            Self::Top => 2,
            _ => 0,
        }
    }
}
#[derive(Clone, Copy, Debug)]
pub struct Edge {
    pub a: Vec2,
    pub b: Vec2,
    pub kind: EdgeKind,
}

#[derive(Clone, Debug)]
pub struct Plan {
    pub frame: Rect,
    pub form: Form,
    pub lift: Option<super::lift::Lift>,
    pub usage: Use,
    pub levels: u32,
    pub risers: u32,
    pub landing: f32,
    pub material: u8,
    pub runs: Vec<Run>,
    pub edges: Vec<Edge>,
    /// Building-space polygons for cutting the deck and keeping fixtures out.
    pub holes: Vec<Rect>,
    pub reserve: Vec<Rect>,
}

impl Plan {
    pub fn for_building(b: &SolvedBuilding) -> Option<Self> {
        use EdgeKind::*;
        use Form::*;
        let tenant = b.occupant?;
        let (form, usage, clear, x, z, turns) = schedule::at(tenant.address)?;
        let h = b.style.story_height;
        let (going, rise) = match usage {
            Use::Home => (0.25, 0.20),
            Use::Common => (0.29, 0.17),
            Use::Public | Use::Health => (0.30, 0.17),
            Use::Work => (0.285, 0.17),
            Use::Staff => (0.28, 0.17),
            Use::Plant => (0.27, 0.19),
        };
        let flights = match form {
            Single => 1,
            Wrap => 3,
            Line if h - FLOOR > 4. => 3,
            _ => 2,
        };
        let k = flights as f32;
        let levels = tenant.floors.len() as u32;
        // All holes in a stack line up. Only the lowest floor has a 60 mm sill.
        let tallest = if levels > 2 { h } else { h - FLOOR };
        let risers = (tallest / (k * rise) - 0.0001).ceil() as u32;
        let length = (risers - 1) as f32 * going;
        let lane = clear + 0.20;
        let land = lane.max(if usage == Use::Home { 1.2 } else { 1.5 });
        let gap = if form == Well { 1.50 } else { 0.10 };
        let depth = length + land * 2.;
        let (width, depth) = match form {
            Line | Single => (lane, k * length + (k + 1.) * land),
            Angle | Wrap => (depth, depth),
            Branch => (3. * lane + 2. * gap, depth),
            _ => (2. * lane + gap, depth),
        };
        let axis = [-Vec2::Y, Vec2::X, Vec2::Y, -Vec2::X][turns as usize];
        let frame = Rect::aligned(
            vec2(b.bounds.cx + x, b.bounds.cz + z),
            axis,
            vec2(width, depth) * 0.5,
        );
        let material = match usage {
            Use::Home => 57,
            Use::Plant | Use::Work => 3,
            Use::Staff if b.spec.industrial => 3,
            _ => 55,
        };
        let mut p = Self {
            frame,
            form,
            usage,
            levels,
            risers,
            landing: land,
            material,
            lift: super::lift::Lift::for_building(b),
            runs: vec![],
            edges: vec![],
            holes: vec![],
            reserve: vec![],
        };
        let w = width * 0.5;
        let d = depth * 0.5;
        let front = -d + land;
        let rear = d - land;
        let h = lane * 0.5;
        // For a northward climb +X is plan left. Ends of flights face
        // an entire landing, including the two arms of a divided stair.
        match form {
            Single | Line => {
                p.reserve.push(frame);
                p.cut(-w, front, w, rear);
                for i in 0..flights {
                    let z = front + (length + land) * i as f32;
                    let f = (i + 1) as f32 / k;
                    p.run(vec2(0., z), vec2(0., z + length), lane, i as f32 / k, f);
                    if i + 1 < flights {
                        p.run(
                            vec2(0., z + length),
                            vec2(0., z + length + land),
                            width,
                            f,
                            f,
                        );
                    }
                }
                for x in [-w, w] {
                    p.edge(x, front, x, rear, Cheek);
                }
                p.edge(-w, front, w, front, Top);
                p.edge(-w, rear, w, rear, Bottom);
            }
            Angle | Wrap => {
                let mid = w - land * 0.5;
                let inner = w - land;
                let back = d - land * 0.5;
                if form == Angle {
                    p.reserve.push(p.area(inner, -d, w, d));
                    p.reserve.push(p.area(-w, rear, inner, d));
                    p.cut(inner, front, w, d);
                    p.cut(-inner, rear, inner, d);
                } else {
                    p.reserve.push(frame);
                    p.cut(-w, front, w, d);
                }
                p.run(vec2(mid, front), vec2(mid, rear), lane, 0., 1. / k);
                p.run(vec2(mid, rear), vec2(mid, d), land, 1. / k, 1. / k);
                p.run(vec2(inner, back), vec2(-inner, back), lane, 1. / k, 2. / k);
                p.edge(w, front, w, d, Cheek);
                p.edge(inner, front, w, front, Top);
                let inside = if form == Angle { Cheek } else { Void };
                p.edge(inner, front, inner, rear, inside);
                p.edge(-inner, rear, inner, rear, inside);
                if form == Angle {
                    p.edge(-inner, d, w, d, Cheek);
                    p.edge(-inner, rear, -inner, d, Bottom);
                } else {
                    p.run(vec2(-mid, rear), vec2(-mid, d), land, 2. / k, 2. / k);
                    p.run(vec2(-mid, rear), vec2(-mid, front), lane, 2. / k, 1.);
                    p.edge(-w, d, w, d, Cheek);
                    p.edge(-w, front, -w, d, Cheek);
                    p.edge(-inner, front, -inner, rear, Void);
                    p.edge(-w, front, -inner, front, Bottom);
                    p.edge(-inner, front, inner, front, Balcony);
                }
            }
            Return | Well | Branch => {
                p.reserve.push(frame);
                p.cut(-w, front, w, d);
                let from = if form == Branch { 0. } else { -w + h };
                p.run(vec2(from, front), vec2(from, rear), lane, 0., 0.5);
                p.run(vec2(0., rear), vec2(0., d), width, 0.5, 0.5);
                p.edge(from - h, front, from + h, front, Top);
                for x in [-w, w] {
                    p.edge(x, front, x, d, Cheek);
                }
                p.edge(-w, d, w, d, Cheek);
                for sign in [1., -1.] {
                    if form != Branch && sign < 0. {
                        continue;
                    }
                    let x = sign * (w - h);
                    p.run(vec2(x, rear), vec2(x, front), lane, 0.5, 1.);
                    p.edge(x - h, front, x + h, front, Bottom);
                    if form == Well {
                        let g = gap * 0.5;
                        for x in [-g, g] {
                            p.edge(x, front, x, rear, Void);
                        }
                        p.edge(-g, front, g, front, Balcony);
                        p.edge(-g, rear, g, rear, Void);
                    } else {
                        let u = sign * (w - lane - gap * 0.5);
                        p.edge(u, front, u, rear, Divider);
                    }
                }
            }
        }
        Some(p)
    }

    fn area(&self, x: f32, z: f32, x1: f32, z1: f32) -> Rect {
        Rect::aligned(
            self.frame.to_world(vec2(x + x1, z + z1) * 0.5),
            self.frame.front,
            vec2(x1 - x, z1 - z) * 0.5,
        )
    }
    fn cut(&mut self, x: f32, z: f32, x1: f32, z1: f32) {
        self.holes.push(self.area(x, z, x1, z1));
    }
    fn run(&mut self, a: Vec2, b: Vec2, width: f32, lo: f32, hi: f32) {
        self.runs.push(Run {
            a,
            b,
            width,
            lo,
            hi,
        });
    }
    fn edge(&mut self, x: f32, z: f32, x1: f32, z1: f32, kind: EdgeKind) {
        if (x - x1).abs() + (z - z1).abs() > 0.001 {
            self.edges.push(Edge {
                a: vec2(x, z),
                b: vec2(x1, z1),
                kind,
            });
        }
    }
    pub fn departure(&self) -> Vec2 {
        let r = self.runs[0];
        self.frame.to_world(r.a - r.dir() * self.landing * 0.5)
    }
    pub fn arrivals(&self) -> impl Iterator<Item = Vec2> + '_ {
        self.runs
            .iter()
            .filter(|r| r.hi == 1.)
            .map(|r| self.frame.to_world(r.b + r.dir() * self.landing * 0.5))
    }
    pub fn arrival(&self) -> Vec2 {
        self.arrivals().next().unwrap()
    }

    /// A bay consumed by the core has no room to furnish. Partial bays with
    /// a free centre still need a route in the final shoulder-width audit.
    pub fn in_opening(&self, at: Vec2, pad: f32) -> bool {
        self.holes.iter().any(|r| r.point_gap(at) <= pad)
    }
}
