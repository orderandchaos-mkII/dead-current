//! A vertical section is shared by the renderer and the ballistic hulls.
//! At n risers the flight has n-1 independent treads. The landing or the
//! upstairs floor is the last tread. All coordinates are in the stair frame.
use super::{EdgeKind, Form, Part, Plan, Run};
use crate::footprint::FLOOR;
use glam::Vec2;

type Emit<'a> = dyn FnMut(Part, [f32; 3], [f32; 3]) + 'a;

fn strip(emit: &mut Emit, part: Part, a: Vec2, b: Vec2, width: f32, bottom: f32, top: f32) {
    let centre = (a + b) * 0.5;
    let delta = (b - a).abs();
    let size = if delta.x > delta.y {
        [delta.x, top - bottom, width]
    } else {
        [width, top - bottom, delta.y]
    };
    emit(part, [centre.x, bottom, centre.y], size)
}

fn fence(emit: &mut Emit, a: Vec2, b: Vec2, y: f32, solid: bool) {
    if solid {
        strip(emit, Part::Guard, a, b, 0.088, y - 0.02, y + 1.01);
    } else {
        strip(emit, Part::Post, a, b, 0.069, y + 0.45, y + 0.50);
        let count = (a.distance(b) / 1.35).ceil() as u32;
        for i in 0..=count {
            let c = a.lerp(b, (i as f32 + 0.05) / (count as f32 + 0.1));
            emit(Part::Post, [c.x, y - 0.01, c.y], [0.059, 1.03, 0.059]);
        }
    }
    strip(emit, Part::Cap, a, b, 0.102, y + 1.005, y + 1.065);
}

impl Plan {
    fn pitches(&self, storey: f32, mut build: impl FnMut(Run, f32, f32, u32)) {
        for level in 0..self.levels - 1 {
            let base = if level == 0 {
                FLOOR
            } else {
                level as f32 * storey
            };
            let height = (level + 1) as f32 * storey - base;
            for &r in &self.runs {
                build(r, base + height * r.lo, base + height * r.hi, level);
            }
        }
    }
    pub fn rails(&self, storey: f32, mut emit: impl FnMut([f32; 3], [f32; 3])) {
        self.pitches(storey, |r, low, high, _| {
            if r.flat() {
                return;
            }
            let rise = (high - low) / self.risers as f32;
            for sign in [-1., 1.] {
                let v = r.dir().perp() * sign * (r.width * 0.5 - 0.0775);
                let (a, b) = (r.a + v, r.b + v);
                emit([a.x, low + rise + 0.89, a.y], [b.x, high + 0.89, b.y]);
            }
        });
    }

    pub fn build(&self, h: f32, emit: &mut Emit) {
        use EdgeKind::*;
        use Part::*;
        let top = h * (self.levels - 1) as f32;
        let closed = self.form == Form::Return;
        for e in &self.edges {
            let (a, b) = (e.a, e.b);
            match e.kind {
                Cheek | Divider if closed => {
                    // Stair enclosures rise to a parapet on the top floor.
                    strip(emit, Guard, a, b, 0.096, FLOOR, top + 1.01);
                    strip(emit, Cap, a, b, 0.125, top + 1.005, top + 1.07);
                }
                Cheek => {
                    strip(emit, Guard, a, b, 0.096, FLOOR, FLOOR + 0.17);
                    for level in 1..self.levels {
                        fence(emit, a, b, level as f32 * h, self.material == 55);
                    }
                }
                Bottom => strip(emit, Guard, a, b, 0.09, FLOOR, h - 0.14),
                Top => fence(emit, a, b, top, true),
                Balcony => {
                    for level in 0..self.levels {
                        let floor = if level == 0 { FLOOR } else { level as f32 * h };
                        fence(emit, a, b, floor, level == 0);
                    }
                }
                Divider => {
                    strip(emit, Guard, a, b, 0.098, FLOOR, h - 0.145);
                }
                Void => {
                    // Handrails follow the pitch either side of a lightwell.
                    // A short length of flat guard connects them across it.
                    if self.form == Form::Well && (b.y - a.y).abs() < 0.001 {
                        for level in 0..self.levels - 1 {
                            let floor = if level == 0 { FLOOR } else { level as f32 * h };
                            fence(emit, a, b, (floor + (level + 1) as f32 * h) * 0.5, false);
                        }
                    }
                }
            }
        }
        self.pitches(h, |r, low, high, level| {
            // The bottom stair has a closed plinth. In a stack, the next
            // run has a shallow soffit, leaving full headroom below it.
            if r.flat() {
                strip(
                    emit,
                    Tread,
                    r.a,
                    r.b,
                    r.width,
                    if level == 0 { FLOOR } else { high - 0.18 },
                    high,
                );
                // Rear rail along an exposed half landing. The small
                // quarter-turn elbows have two exposed faces.
                if !closed && !matches!(self.form, Form::Line | Form::Single) {
                    let side = Vec2::X * (r.width * 0.5);
                    fence(emit, r.b - side, r.b + side, high, false);
                    for sign in [-1., 1.] {
                        if r.a.x * sign >= 0. {
                            fence(emit, r.a + side * sign, r.b + side * sign, high, false);
                        }
                    }
                }
                if self.form == Form::Line {
                    for sign in [-1., 1.] {
                        let v = Vec2::X * (r.width * 0.5 - 0.0775) * sign;
                        fence(emit, r.a + v, r.b + v, high, false);
                    }
                }
                return;
            }
            let rise = (high - low) / self.risers as f32;
            let n = self.risers - 1;
            let delta = (r.b - r.a) / n as f32;
            for i in 0..n {
                let a = r.a + delta * i as f32;
                let y = low + rise * (i + 1) as f32;
                // Keep the exposed plinth inside the edge trim and the
                // upper ends just under the corresponding landing lip.
                let bottom = if level == 0 { FLOOR } else { y - rise - 0.095 };
                strip(emit, Tread, a, a + delta, r.width, bottom, y);
                if i == 0 || i == n - 1 || (i > 1 && i + 2 < n && i % 4 == 0) {
                    for sign in [-1., 1.] {
                        let c = a + delta * 0.5 + r.dir().perp() * (r.width * 0.5 - 0.0775) * sign;
                        emit(Post, [c.x, y - 0.01, c.y], [0.04, 0.91 + 0.5 * rise, 0.04]);
                    }
                }
            }
        });
        self.rails(h, |a, b| {
            let start = Vec2::new(a[0], a[2]);
            let end = Vec2::new(b[0], b[2]);
            let n = ((b[1] - a[1]) / 0.034).ceil() as u32;
            let step = (end - start) / n as f32;
            let dh = (b[1] - a[1]) / n as f32;
            for i in 0..n {
                let p = start + step * i as f32;
                let y = a[1] + dh * i as f32;
                strip(emit, Rail, p, p + step, 0.045, y, y + 0.07 + dh);
            }
        });
    }
}
