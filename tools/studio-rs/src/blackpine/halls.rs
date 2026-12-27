//! Every shed has a drive-through axis, foot exits across it, and a
//! recognisable roof. Stations use the same local metres as the openings.
use super::*;

#[derive(Clone, Copy)]
pub(super) struct Bay {
    pub f: Frame,
    pub a: f32,
    pub b: f32,
    pub h: f32,
    pub index: usize,
    pub sector: u8,
    pub light: Colour,
    pub paint: Colour,
}
#[derive(Clone, Copy)]
enum Top {
    Monitor,
    NorthLight,
    Barrel,
    Flat,
}

pub(super) fn bays() -> impl Iterator<Item = Bay> {
    plan().halls.iter().enumerate().map(|(index, hall)| {
        let (h, paint, light) = match hall.6.as_str() {
            "Saw" => (12., GREEN, HOT),
            "Cases" => (9.4, COACH, ICE),
            "Arc" => (25., OXIDE, FLAME),
            "Cast" => (19.4, RUST, HOT),
            "Forge" => (17.5, OXIDE, HOT),
            "Motor" => (13.8, BLUE, ICE),
            "Weld" => (11.7, BLUED, [0.49, 0.73, 1.]),
            "Recovery" => (10.8, BLUE, HOT),
            "Transfer" => (12.3, IRON, HOT),
            "Bond" => (11.9, COACH, ICE),
            "Refit" => (15.2, OLIVE, HOT),
            "Glass" => (12.8, ALLOY, ICE),
            "Range" => (8.7, CEMENT, ICE),
            "Bath" => (9.4, COACH, HOT),
            "Drill" => (11., OLIVE, ICE),
            _ => panic!("Unknown workshop {}", hall.1),
        };
        let across = hall.4 > hall.5;
        Bay {
            f: at(hall.2, hall.3, (if across { 0. } else { -EAST }) - hall.7.to_radians()),
            index,
            sector: hall.0.as_bytes()[0] - b'A',
            h,
            light,
            paint,
            a: hall.4.max(hall.5) * 0.5,
            b: hall.4.min(hall.5) * 0.5,
        }
    })
}

impl Bay {
    pub(super) fn end_width(self) -> f32 {
        if self.index == 12 {
            4.2
        } else if self.index == 10 {
            11.5
        } else {
            (self.b * 0.44).clamp(5.3, 9.5)
        }
    }
    // Exact opening centres and normals in survey coordinates. The chart,
    // guide and QA pass use the very same apertures as the construction.
    pub(super) fn doors(self) -> Vec<[f32; 5]> {
        let mut doors = vec![];
        let mut add = |f: Frame, x: f32, w: f32| {
            let [u, _, v] = f.pt(x, 0., 0.);
            let [a, _, b] = f.pt(x, 0., 1.);
            doors.push([u, v, w, a - u, b - v]);
        };
        for sign in [-1., 1.] {
            add(self.end(sign), 0., self.end_width());
            for &(x, w) in self.docks(sign > 0.) {
                add(self.side(sign), x * sign, w)
            }
        }
        doors
    }
    fn roof(&self) -> Top {
        match self.index {
            0 | 2 | 4 | 10 => Top::Monitor,
            1 | 5 | 6 | 11 => Top::NorthLight,
            7 | 9 | 14 => Top::Barrel,
            _ => Top::Flat,
        }
    }
    // Facing out of the building with +Z local to this elevation.
    pub fn side(self, sign: f32) -> Frame {
        offset(
            self.f,
            0.,
            0.,
            sign * self.b,
            if sign > 0. { 0. } else { SOUTH },
        )
    }
    pub fn end(self, sign: f32) -> Frame {
        offset(self.f, self.a * sign, 0., 0., EAST * sign)
    }
    // Centres in metres, on the long axis of the hall. Service doors occur
    // opposite electrical rooms, side-docks or specific stations on the line.
    fn docks(self, positive: bool) -> &'static [(f32, f32)] {
        match (self.index, positive) {
            (0, true) => &[(-33., 7.), (0., 5.), (34., 7.)],
            (0, false) => &[(-38., 10.), (-14., 6.), (15., 6.), (39., 8.)],
            (1, true) => &[(-14., 5.), (18., 6.)],
            (1, false) => &[(5., 7.)],
            (2, true) => &[(-34., 6.), (-3., 9.), (31., 5.)],
            (2, false) => &[(-24., 10.), (18., 8.)],
            (3, true) => &[(-14., 8.), (11., 6.)],
            (3, false) => &[(6., 7.)],
            (4, true) => &[(-44., 7.), (-8., 8.), (35., 6.)],
            (4, false) => &[(-31., 7.), (0., 6.), (43., 9.)],
            (5, true) => &[(-26., 7.), (4., 4.), (36., 6.)],
            (5, false) => &[(-32., 6.), (22., 7.)],
            (6, true) => &[(-18., 4.), (12., 5.)],
            (6, false) => &[(-14., 7.), (17., 7.)],
            (7, true) => &[(-30., 8.), (-9., 8.), (12., 8.), (33., 8.)],
            (7, false) => &[(-25., 7.), (31., 6.)],
            (8, true) => &[(-32., 8.), (0., 9.), (27., 8.)],
            (8, false) => &[(-36., 8.), (-14., 8.), (8., 8.), (30., 8.)],
            (9, true) => &[(-21., 5.), (14., 6.)],
            (9, false) => &[(-18., 9.), (2., 5.), (20., 7.)],
            (10, true) => &[(-34., 5.), (4., 7.), (30., 6.)],
            (10, false) => &[(-26., 8.), (22., 8.)],
            (11, true) => &[(-21., 5.), (20., 4.)],
            (11, false) => &[(-7., 6.), (23., 5.)],
            (12, true) => &[(-41., 4.), (19., 3.)],
            (12, false) => &[(-19., 4.), (41., 4.)],
            (13, true) => &[(-13., 5.), (14., 3.5)],
            (13, false) => &[(6., 4.)],
            (14, true) => &[(-12., 5.), (15., 5.)],
            _ => &[(-3., 6.)],
        }
    }
}

fn wall(s: &mut MeshStream, bay: Bay, f: Frame, l: f32, r: f32) {
    let w = r - l;
    if w <= 0. {
        return;
    }
    let x = (r + l) * 0.5;
    // A precast sill takes forklift strikes. The upper infill is either
    // profiled steel or blockwork. Columns and drips sit proud on both faces.
    let tiled = matches!(bay.index, 11..=13);
    let sill = if tiled { 2.19 } else { 1.29 };
    f.box3(
        s,
        x,
        0.,
        0.,
        w,
        sill,
        0.52,
        if tiled { COACH } else { CEMENT },
        CAST,
    );
    f.box3(
        s,
        x,
        sill,
        0.,
        w,
        5.85 - sill,
        0.343,
        if tiled { ALLOY } else { bay.paint },
        if tiled { BRICK } else { FLUTE },
    );
    if !s.recording() {
        f.box3(s, x, sill - 0.18, 0., w, 0.164, 0.592, BLUED, STEEL);
    }
    let n = (w / 6.9).ceil() as usize;
    for j in 0..=n {
        let t = l + w * j as f32 / n as f32;
        f.box3(s, t, 0.045, 0., 0.36, bay.h, 0.82, BLUED, STEEL);
        f.box3(s, t, 0., 0., 0.47, 1.84, 0.92, CEMENT, CAST);
        if s.recording() {
            continue;
        }
        f.box3(
            s,
            t,
            1.12,
            0.,
            0.484,
            0.31,
            0.937,
            SECTORS[bay.sector as usize],
            STEEL,
        );
        if j % 3 == 1 {
            for dx in [-0.107, 0.107] {
                pipe(
                    s,
                    f,
                    [t + dx, 0.14, 0.497],
                    [t + dx, bay.h - 0.065, 0.497],
                    0.093,
                    if dx < 0. { IRON } else { RUST },
                );
            }
            f.box3(s, t, 1.45, 0.539, 0.523, 0.863, 0.225, ALLOY, PANEL);
            f.box3(s, t, 1.69, 0.657, 0.421, 0.175, 0.035, INK, SHUTTER);
        }
    }
}

fn gate(s: &mut MeshStream, bay: Bay, f: Frame, w: f32, serial: usize) {
    let clear = if w >= 6. { 5.14 } else { 3.64 };
    f.box3(s, 0., clear, 0., w, 5.85 - clear, 0.39, IRON, SHUTTER);
    if s.recording() {
        return;
    }
    f.box3(
        s,
        0.,
        clear - 0.073,
        0.,
        w + 0.412,
        0.179,
        0.605,
        INK,
        STEEL,
    );
    stripe(s, offset(f, 0., clear, 0.316, 0.), w, 0.209);
    for side in [-1., 1.] {
        f.box3(
            s,
            side * (w * 0.5 - 0.076),
            0.1,
            0.,
            0.157,
            clear - 0.1,
            0.43,
            INK,
            STEEL,
        );
        f.box3(
            s,
            side * (w * 0.5 - 0.076),
            0.27,
            0.,
            0.176,
            1.339,
            0.45,
            HAZARD,
            STEEL,
        );
    }
    // A clear lintel and a short return keep running players out of the rails.
    f.box3(
        s,
        0.,
        5.61,
        0.43,
        w + 0.97,
        0.106,
        1.42,
        SECTORS[bay.sector as usize],
        STEEL,
    );
    // A three metre fixture stays within the practical light collector's
    // 3.05 m lens limit even on the widest drive-through doors.
    batten(s, offset(f, 0., 5.34, 0.691, 0.), (w * 0.56).min(3.), bay.light);
    if serial % 2 == 0 {
        plaque(
            s,
            offset(f, w * 0.5 - 0.739, 4.34, 0.229, 0.),
            73 + bay.sector,
            1.16,
            false,
        )
    }
}

// Slotted clerestory. The panes are full-height collision above the portals.
// Individual bands of light survive the fog, with unlit stretches in between.
fn belt(s: &mut MeshStream, b: Bay, f: Frame, w: f32, end: bool) {
    let split = (b.h - 5.85) * 0.52;
    f.box3(
        s,
        0.,
        5.85,
        0.,
        w,
        split,
        0.314,
        if b.index == 2 {
            RUST
        } else {
            tint(b.paint, 1.24)
        },
        if end { FLUTE } else { WIRED },
    );
    f.box3(
        s,
        0.,
        5.85 + split,
        0.,
        w,
        b.h - 5.85 - split,
        0.393,
        if b.index == 11 { GREEN } else { IRON },
        FLUTE,
    );
    if s.recording() {
        return;
    }
    // Straddle the panel joint. A flush bottom face fights the fluted
    // wall at every upward angle from the floor.
    for y in [5.89, 5.85 + split - 0.113, b.h - 0.212] {
        f.box3(s, 0., y, 0., w + 0.42, 0.231, 0.707, BLUED, STEEL);
    }
    let count = (w / 5.3).round() as i32;
    for i in 0..count {
        let x = (i as f32 + 0.5) * w / count as f32 - w * 0.5;
        f.box3(s, x, 5.94, 0., 0.154, split, 0.427, INK, STEEL);
        if !end && (i + 2 * b.index as i32) % 7 <= 1 {
            for sign in [-1., 1.] {
                let light = offset(f, x, 6.33, sign * 0.178, if sign > 0. { 0. } else { SOUTH });
                let h = (split - 0.65).min(1.91);
                light.decal(s, 0., 0., 0., 3.85, h, tint(b.light, 0.46), LAMP);
                for dx in [-1.61, -0.83, 0., 0.83, 1.61] {
                    light.box3(s, dx, -0.03, 0.04, 0.065, h + 0.13, 0.077, BLUED, STEEL);
                }
            }
        }
    }
    if end {
        // Read the department from across the yard and the plant name
        // as you reach the door. Keep the rest of the wall unlettered.
        let width = (b.end_width() + 1.65).min((b.h - 6.49) * 4.);
        plaque(
            s,
            offset(f, -0.21, 6.28, 0.764, 0.),
            b.index as u8,
            width,
            false,
        );
        if b.h > 14. {
            let wide = w * 0.57;
            f.box3(s, 0., b.h - 2.73, 0.329, wide, 1.79, 0.414, INK, SHUTTER);
            for y in (0..6).map(|j| b.h - 2.68 + j as f32 * 0.278) {
                f.box3(s, 0., y, 0.597, wide, 0.074, 0.271, IRON, STEEL);
            }
        }
    }
}

fn entrance(s: &mut MeshStream, b: Bay, sign: f32) {
    let f = b.end(sign);
    let w = b.end_width();
    wall(s, b, f, -b.b, -w * 0.5);
    wall(s, b, f, w * 0.5, b.b);
    gate(s, b, f, w, 1);
    // Formed cheek at the receiver side of the main door. Leave the
    // entire opening clear, including the tyre stops and the wicket.
    let span = ((b.b - w * 0.5) * 0.5 - 1.791).min(4.59);
    if span > 2.42 {
        let x = w * 0.5 + 0.237 + span * 0.5;
        let paint = SECTORS[b.sector as usize];
        f.box3(s, x, 0., 0.751, span + 0.135, 0.802, 1.417, BLUED, CAST);
        marked_pier(
            s,
            f,
            [x, 0.791, 0.729],
            [span, 4.256, 1.382],
            false,
            6 + b.sector,
            paint,
        );
        f.box3(s, x, 5.028, 0.743, span + 0.092, 0.372, 1.412, IRON, STEEL);
        if !s.recording() {
            f.box3(s, x, 5.257, 1.476, span + 0.092, 0.091, 0.108, paint, STEEL);
        }
    }
    belt(s, b, f, 2. * b.b, true);
    if s.recording() {
        return;
    }
    cladding::end(s, b, f, sign);
    let x = (b.b + w * 0.5) * 0.5;
    plaque(
        s,
        offset(f, -x, 1.83, 0.753, 0.),
        65 + match b.index {
            0 | 1 => 1,
            2..=4 | 8 | 9 => 2,
            5..=7 => 0,
            10 => 4,
            11 => 3,
            12 | 14 => 6,
            _ => 7,
        },
        (x - w * 0.5).min(1.862),
        false,
    );
    let u = if sign > 0. { 0.73 } else { 0.35 };
    f.box3(s, x, 1.43, 0.775, 2.33, 1.425, 0.304, BLUED, STEEL);
    f.box3(
        s,
        x,
        1.55,
        0.945,
        2.107,
        1.16,
        0.051,
        tint(b.light, u),
        WIRED,
    );
    for i in [-0.927, -0.34, 0.34, 0.927] {
        f.box3(s, x + i, 1.55, 1.002, 0.04, 1.18, 0.083, INK, STEEL)
    }
}
fn flank(s: &mut MeshStream, b: Bay, sign: f32) {
    let f = b.side(sign);
    let slots = b.docks(sign > 0.);
    let mut from = -b.a;
    for j in 0..slots.len() {
        let (key, w) = slots[if sign > 0. { j } else { slots.len() - 1 - j }];
        let x = key * sign;
        wall(s, b, f, from, x - w * 0.5);
        gate(s, b, offset(f, x, 0., 0., 0.), w, j + 1);
        from = x + w * 0.5;
    }
    wall(s, b, f, from, b.a);
    belt(s, b, f, 2. * b.a, false);
    cladding::side(s, b, f, sign);
}

// Roof sheets are two-sided. Each pitch meets a capped gable. Changing
// the profile changes the roof silhouette, skylights and the wall shadow.
// Both sides render in the game. Separate the weather skin from the
// underside, especially on the vertical faces of a monitor roof. Adjacent
// facets use the same displaced ridge vertex, so daylight can't leak in.
const ROOF_DEPTH: f32 = 0.28;
fn outer(b: Bay, [z, y]: Point) -> Point {
    let lip = if matches!(b.roof(), Top::Monitor) && y > 0. && z != 0. {
        0.19 * z.signum()
    } else {
        0.
    };
    [z + lip, y + ROOF_DEPTH]
}

fn pitch(s: &mut MeshStream, b: Bay, p: Point, q: Point, light: bool) {
    let f = b.f.local(0., b.h, 0., 0., FAR);
    let a = b.a + 0.74;
    let at = |x, [z, y]: Point| f.pt(x, y, z);
    let [u, v, w, x] = [at(-a, p), at(-a, q), at(a, q), at(a, p)];
    let (op, oq) = (outer(b, p), outer(b, q));
    let [i, j, k, l] = [at(-a, op), at(-a, oq), at(a, oq), at(a, op)];
    s.quad(u, v, j, i, IRON, STEEL, FAR, None);
    s.quad(w, x, l, k, IRON, STEEL, FAR, None);
    if p[0] == -b.b {
        s.quad(x, u, i, l, INK, STEEL, FAR, None)
    }
    if q[0] == b.b {
        s.quad(v, w, k, j, INK, STEEL, FAR, None)
    }
    s.quad(
        i,
        j,
        k,
        l,
        if light { ALLOY } else { tint(b.paint, 0.789) },
        if light { WIRED } else { FLUTE },
        FAR,
        None,
    );
    s.quad(
        x,
        w,
        v,
        u,
        if light { tint(b.light, 0.42) } else { BLUED },
        if light { LAMP } else { FLUTE },
        1.,
        None,
    );
    f.box3(s, 0., q[1] - 0.121, q[0], 2. * a, 0.196, 0.177, INK, STEEL);
    if p[0] == q[0] {
        let from = p[1].min(q[1]);
        for i in -(b.a as i32 / 3)..=b.a as i32 / 3 {
            f.box3(
                s,
                i as f32 * 3.,
                from,
                q[0],
                0.131,
                (q[1] - p[1]).abs(),
                0.211,
                INK,
                STEEL,
            );
        }
    } else {
        for side in [-1., 1.] {
            // The outer gable and inner liner meet the underside of the
            // overhang at different points along the hall.
            for (depth, c, layer) in [(0.112, b.paint, FAR), (-0.112, BLUED, 1.)] {
                let end = |pt| at((b.a + depth) * side, pt);
                let (lo, hi) = (end(p), end(q));
                let (foot, base) = (end([p[0], 0.]), end([q[0], 0.]));
                let mut facet = |a, b, d| {
                    if depth * side > 0. {
                        s.tri(a, b, d, c, FLUTE, layer, None)
                    } else {
                        s.tri(d, b, a, c, FLUTE, layer, None)
                    }
                };
                if p[1] > 0. {
                    facet(foot, lo, hi)
                }
                if q[1] > 0. {
                    facet(foot, hi, base)
                }
            }
        }
    }
}
fn roof(s: &mut MeshStream, b: Bay) {
    let r = b.b;
    if !s.recording() {
        match b.roof() {
            Top::Monitor => {
                let w = r * 0.29;
                pitch(s, b, [-r, 0.], [-w, 2.1], false);
                pitch(s, b, [-w, 2.1], [-w, 4.84], true);
                pitch(s, b, [-w, 4.84], [0., 5.717], false);
                pitch(s, b, [0., 5.717], [w, 4.84], false);
                pitch(s, b, [w, 4.84], [w, 2.1], true);
                pitch(s, b, [w, 2.1], [r, 0.], false);
            }
            Top::NorthLight => {
                let n = (r / 5.).round() as i32;
                for i in 0..n {
                    let a = 2. * r * i as f32 / n as f32 - r;
                    let c = 2. * r * (i + 1) as f32 / n as f32 - r;
                    pitch(s, b, [a, 0.], [a + 0.81, 3.67], true);
                    pitch(s, b, [a + 0.81, 3.67], [c, 0.], false);
                }
            }
            Top::Barrel => {
                let ridge = |i: i32| {
                    let t = (i - 6) as f32 / 6.;
                    [r * t, r * 0.29 * (1. - t * t)]
                };
                for i in 0..12 {
                    pitch(s, b, ridge(i), ridge(i + 1), i == 5 || i == 6)
                }
            }
            Top::Flat => {
                pitch(s, b, [-r, 0.], [r, 0.], false);
                let f = b.f.local(0., b.h + ROOF_DEPTH, 0., 0., FAR);
                for i in 0..5 {
                    let x = b.a * (i as f32 - 2.) * 0.398;
                    f.box3(s, x, 0., -r * 0.4, 5.17, 1.56, 4.23, CEMENT, PANEL);
                    f.box3(s, x, 0.51, -r * 0.4, 5.28, 0.84, 4.36, INK, SHUTTER);
                    f.cyl(
                        s,
                        x,
                        1.56,
                        -r * 0.4,
                        1.31,
                        1.44,
                        BLUED,
                        STEEL,
                        10,
                        1.38,
                        FAR,
                    );
                }
            }
        }
    }
    let n = (b.a / 6.).round() as i32;
    // Open-web girders. Looking across the mill, the lower chords
    // converge on one bright patch at the far door.
    let cells = (r / 2.1).round() as i32;
    for j in 0..=n {
        let x = (2. * j as f32 / n as f32 - 1.) * (b.a - 0.32);
        let f = offset(b.f, x, b.h - 1.46, 0., EAST);
        if !s.recording() {
            for y in [0., 1.25] {
                f.box3(s, 0., y, 0., 2. * r, 0.194, 0.366, INK, STEEL)
            }
            let joint = |i: i32| {
                [
                    r * (2. * i as f32 / cells as f32 - 1.),
                    1.21 * (i % 2) as f32 + 0.121,
                    0.,
                ]
            };
            for i in 0..cells {
                bar(s, f, joint(i), joint(i + 1), 0.122, IRON)
            }
        }
        for side in [-1., 1.] {
            let z = side * (r - 0.66);
            // A header takes the truss above each level-door bay. Only
            // piers with clear footings carry down to the shop floor.
            let over_dock = b
                .docks(side > 0.)
                .iter()
                .any(|&(u, w)| (x - u).abs() < w * 0.5 + 0.64);
            let foot = if over_dock { 5.84 } else { 0. };
            b.f.box3(s, x, foot, z, 0.536, b.h - foot, 0.548, BLUED, STEEL);
            if s.recording() {
                continue;
            }
            if over_dock {
                b.f.box3(s, x, foot - 0.062, z, 1.18, 0.482, 0.78, HAZARD, STEEL);
                continue;
            }
            // Keep pools of task light within working height in a blackout.
            // High roof tubes alone would leave the machinery below in shadow.
            if j > 0 && j < n && (j + (side > 0.) as i32) % 3 != 0 {
                let g = offset(b.f, x, 4.26, z, if side > 0. { SOUTH } else { 0. });
                let c = if (j + b.index as i32) % 3 == 0 {
                    ICE
                } else {
                    HOT
                };
                g.box3(s, 0., 0.28, 1.24, 0.213, 0.234, 2.779, IRON, STEEL);
                bar(s, g, [0., 1.66, 0.], [0., 0.47, 2.42], 0.094, IRON);
                batten(s, offset(g, 0., 0.04, 2.463, 0.), 2.28, c);
            }
            if j > 0 && j < n {
                bar(
                    s,
                    b.f,
                    [x, b.h - 4.6, z],
                    [x, b.h - 1.32, z - side * 3.48],
                    0.218,
                    IRON,
                );
                if (j as usize + b.index) % 4 != 2 {
                    batten(
                        s,
                        offset(b.f, x, b.h - 1.74, side * r * 0.42, 0.),
                        3.561,
                        if j % 3 == 0 { ICE } else { b.light },
                    );
                }
            }
        }
    }
}

fn slab(s: &mut MeshStream, b: Bay) {
    let wood = b.index <= 1;
    let mat = if wood {
        PINE
    } else if b.index == 13 {
        113.
    } else {
        116.
    };
    b.f.pavement(
        s,
        0.,
        -0.03,
        0.,
        2. * b.a,
        0.107,
        2. * b.b,
        if wood { [0.433, 0.361, 0.274] } else { CEMENT },
        mat,
    );
    if s.recording() {
        return;
    }
    for side in [-1., 1.] {
        let z = side * (if b.index == 10 { 5.46 } else { 3.11 });
        b.f.box3(
            s,
            0.,
            0.079,
            z,
            2. * b.a,
            0.008,
            0.119,
            if wood { CHALK } else { HAZARD },
            116.,
        );
        for &(x, w) in b.docks(side > 0.) {
            let span = (b.b - z.abs() - 0.86).max(0.);
            for sign in [-1., 1.] {
                b.f.box3(
                    s,
                    x + sign * (w * 0.5 - 0.45),
                    0.079,
                    side * (b.b - span * 0.5),
                    0.102,
                    0.01,
                    span,
                    CHALK,
                    116.,
                );
            }
        }
        b.f.box3(
            s,
            0.,
            0.079,
            side * (b.b - 1.7),
            2. * b.a,
            0.014,
            0.421,
            BLUED,
            SHUTTER,
        );
    }
}
pub(super) fn shells(s: &mut MeshStream) {
    for b in bays() {
        slab(s, b);
        for side in [-1., 1.] {
            entrance(s, b, side);
            flank(s, b, side);
        }
        roof(s, b)
    }
}

// The works still have emergency power. Only the machines on that feed
// make noise. Leave the train, idle gantries and the drill hall silent.
pub(crate) fn plant_sound(mut place: impl FnMut([f32; 3], Plant)) {
    use Plant::*;
    for b in bays() {
        let on: &[(f32, f32, f32, Plant)] = match b.index {
            0 => &[(-15., -4., 1.31, Rollers), (18., 6., 1.34, Rollers)],
            1 => &[(12., -0.8, 1.23, Fan)],
            // The melt shop, caster and wheel presses are isolated.
            5 => &[(-17.56, -8.82, 1.3, Fan), (21., -6.84, 1.68, Compressor)],
            6 => &[(-13., -10., 1.66, Fan), (10., -10., 1.66, Fan)],
            7 => &[(-9., 9., 0.96, Compressor)],
            10 => &[(13., -9., 1.231, Fan)],
            11 => &[(-12., -5., 1.32, Compressor), (9., 8., 1.32, Compressor)],
            _ => &[],
        };
        for &(x, z, y, k) in on {
            place(b.f.pt(x, y, z), k)
        }
    }
}
#[derive(Clone, Copy)]
pub(crate) enum Plant {
    Rollers,
    Compressor,
    Fan,
}

// Reversing a triangle does not hide the other finish in the two-sided
// game renderer. Check the sheets and the gables, including the upright
// monitor lights. Opposite sides can have different triangle diagonals.
#[test]
fn mill_roof_skins_clear_their_liners() {
    use glam::Vec3;
    for b in bays() {
        let mut s = MeshStream::with_capacity(8192);
        roof(&mut s, b);
        let mut skins = Vec::new();
        let mut liners = Vec::new();
        for t in s.verts.chunks_exact(3) {
            // Exclude the task lights and girders below the eaves.
            if t[0].pos[1] < b.h - 0.001 || !matches!(t[0].mat, FLUTE | WIRED | LAMP) {
                continue;
            }
            let point = |i: usize| (Vec3::from(t[i].pos) * 512.).round() / 512.;
            let tri = [point(0), point(1), point(2)];
            if t[0].layer == FAR {
                skins.push(tri);
            } else {
                liners.push(tri);
            }
        }
        assert!(!liners.is_empty());
        assert_eq!(skins.len(), liners.len());
        for [a, b1, c] in liners {
            let p = (a + b1 + c) / 3.;
            // Ray through the centroid hits an outside sheet, with a
            // measurable gap even on the steepest tooth of a sawtooth roof.
            let n = (b1 - a).cross(c - a).normalize();
            let mut gap = f32::INFINITY;
            for &[q, r, t] in &skins {
                let u = r - q;
                let v = t - q;
                let h = n.cross(v);
                let det = u.dot(h);
                if det.abs() < 1e-5 {
                    continue;
                }
                let w = p - q;
                let i = w.dot(h) / det;
                let j = n.dot(w.cross(u)) / det;
                if i >= -0.001 && j >= -0.001 && i + j <= 1.001 {
                    gap = gap.min((v.dot(w.cross(u)) / det).abs());
                }
            }
            assert!(
                (0.04..0.5).contains(&gap),
                "hall {} roof at {p:?}, gap {gap}",
                b.index
            );
        }
    }
}
