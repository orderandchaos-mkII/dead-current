//! Tactile edge strips, paint bands and landing lights. The handrail is a
//! separate continuous mesh resting on posts, with a matching ballistic hull.
use super::{Form, Plan, Use};
use crate::{
    catalogue::palette,
    footprint::FLOOR,
    mesh_builder::{Frame, MeshStream},
};
use glam::Vec2;
type Colour = [f32; 3];
// Plain painted detail keeps its own pigment. The slab and steel finishes
// on the backplate would recolour the lettering or chip through fine lines.
const PRINT: f32 = 0.;

// Painted enamel lettering, lit and culled with its backing panel.
pub(super) fn lettering(
    s: &mut MeshStream,
    f: Frame,
    layer: f32,
    text: &str,
    y: f32,
    z: f32,
    pitch: f32,
    ink: Colour,
) {
    let left = -0.5 * ((text.chars().count() * 6 - 1) as f32) * pitch;
    for (i, ch) in text.chars().enumerate() {
        for (row, bits) in crate::inspect_3d::glyph_5x7(ch).into_iter().enumerate() {
            let mut x = 0;
            while x < 5 {
                if bits & (1 << (4 - x)) == 0 {
                    x += 1;
                    continue;
                }
                let start = x;
                while x < 5 && bits & (1 << (4 - x)) != 0 {
                    x += 1
                }
                let a = left + (i * 6 + start) as f32 * pitch;
                let b = left + (i * 6 + x) as f32 * pitch;
                let h = y + (3.5 - row as f32) * pitch;
                s.quad(
                    f.pt(a, h - pitch, z),
                    f.pt(b, h - pitch, z),
                    f.pt(b, h, z),
                    f.pt(a, h, z),
                    ink,
                    PRINT,
                    layer,
                    None,
                );
            }
        }
    }
}

impl Plan {
    pub fn accent(&self) -> Colour {
        match self.usage {
            Use::Health => [0.19, 0.64, 0.57],
            Use::Work | Use::Plant => [0.92, 0.53, 0.13],
            Use::Public => [0.72, 0.15, 0.28],
            Use::Common => [0.21, 0.37, 0.56],
            Use::Home => [0.40, 0.22, 0.14],
            Use::Staff => [0.27, 0.48, 0.54],
        }
    }

    /// The blank face below the descending flight is seen from the lobby.
    /// Face it towards the queue. A divided stair only needs one directory.
    fn directory(&self, s: &mut MeshStream, frame: Frame, h: f32, tenant: &crate::rooms::Occupant) {
        if !matches!(
            self.form,
            Form::Branch | Form::Return | Form::Wrap | Form::Well
        ) {
            return;
        }
        let ink = palette::INK;
        let ivory = [0.94, 0.92, 0.81];
        let colour = self.accent();
        let staff = matches!(self.usage, Use::Work | Use::Plant);
        for (i, run) in self.runs.iter().filter(|r| r.hi == 1.).enumerate() {
            let f = frame.local(run.b.x, FLOOR, run.b.y - 0.046, std::f32::consts::PI, 1.);
            let w = run.width;
            f.box3(
                s,
                0.,
                0.007,
                0.014,
                w - 0.04,
                0.13,
                0.035,
                palette::IRON,
                3.,
            );
            // Reveal the access hatch for the enclosed service space.
            if staff || i > 0 {
                let span = w * 0.64;
                f.box3(s, 0., 0.29, 0.009, span, 0.43, 0.023, ink, 3.);
                for j in 0..6 {
                    f.box3(
                        s,
                        0.,
                        0.33 + j as f32 * 0.06,
                        0.025,
                        span - 0.067,
                        0.033,
                        0.031,
                        palette::ZINC,
                        3.,
                    );
                }
            }
            let side = if run.b.x > self.runs[0].a.x { 1. } else { -1. };
            let tall = h - 0.28;
            let strip = 0.12 * w;
            f.box3(
                s,
                side * (w * 0.5 - strip * 0.5 - 0.064),
                0.15,
                0.01,
                strip,
                tall - 0.13,
                0.022,
                colour,
                3.,
            );
            if i > 0 {
                continue;
            }
            // Broad enamel header, pressed edges and low-contrast bolt heads.
            let span = (w - strip - 0.31).min(1.48);
            let panel = f.local(-side * (strip + 0.07) * 0.5, 0., 0., 0., 1.);
            let bottom = 1.41 - 0.211 * (self.levels - 2) as f32;
            panel.box3(
                s,
                0.,
                bottom - 0.06,
                0.021,
                span + 0.058,
                2.155 - bottom,
                0.046,
                ink,
                3.,
            );
            panel.box3(s, 0., 1.65, 0.047, span, 0.416, 0.018, colour, 3.);
            // Ground is 00. Arrows lead to the open flight, not the shaft.
            let dial = panel.local(-side * span * 0.204, 0., 0., 0., 1.);
            lettering(s, dial, 1., "01", 1.86, 0.064, 0.043, ivory);
            let arrow = panel.local(side * span * 0.26, 1.86, 0., 0., 1.);
            // Print the navigation marks in matte paint so corrosion of the
            // metal backplate never punches holes through the small glyphs.
            arrow.box3(
                s,
                -side * 0.07,
                -0.025,
                0.062,
                0.19,
                0.05,
                0.012,
                ivory,
                PRINT,
            );
            s.tri(
                arrow.pt(side * 0.015, -side * 0.123, 0.069),
                arrow.pt(side * 0.163, 0., 0.069),
                arrow.pt(side * 0.015, side * 0.123, 0.069),
                ivory,
                PRINT,
                1.,
                None,
            );
            for k in 1..self.levels {
                // Name the department or the public use of a floor. The
                // floor guide sometimes describes the private tenant.
                let destination = match (tenant.address, k) {
                    ("H-A03" | "H-A06" | "H-A13" | "H-B18" | "H-E12" | "H-F12", _) => {
                        "FLATS".into()
                    }
                    ("H-E11", 2) => "SUITE".into(),
                    ("H-D06" | "H-E11" | "H-E18" | "H-F14", _) => "GUEST ROOMS".into(),
                    ("H-B10", 1) => "REGISTRAR".into(),
                    ("P-C01", _) => "PRIVATE".into(),
                    ("P-G04", 2) => "UNION OFFICE".into(),
                    ("P-G09", _) => "DUTY OFFICE".into(),
                    _ => tenant.floors[k as usize]
                        .title
                        .to_ascii_uppercase()
                        .replace(['’', '\''], ""),
                };
                let label = if k > 1 {
                    format!("0{k}  {destination}")
                } else {
                    destination
                };
                let pitch = ((span - 0.086) / (label.len() * 6 - 1) as f32).min(0.018);
                let y = 1.529 - (k - 1) as f32 * 0.211;
                lettering(s, panel, 1., &label, y, 0.052, pitch, ivory);
                panel.box3(
                    s,
                    0.,
                    y - 0.10,
                    0.05,
                    span - 0.048,
                    0.009,
                    0.015,
                    palette::ZINC,
                    3.,
                );
            }
        }
    }

    pub fn trim(&self, s: &mut MeshStream, frame: Frame, h: f32, tenant: &crate::rooms::Occupant) {
        self.directory(s, frame, h, tenant);
        let mark = match self.material {
            57 => [0.74, 0.49, 0.28],
            3 => self.accent(),
            _ => [0.91, 0.86, 0.69],
        };
        for fl in 0..self.levels - 1 {
            let y = if fl == 0 { FLOOR } else { h * fl as f32 };
            let dy = h * (fl + 1) as f32 - y;
            let layer = if fl == 0 { 1. } else { 2. };
            for r in self.runs.iter().filter(|r| !r.flat()) {
                let n = r.dir();
                let local = frame.local(r.a.x, y + dy * r.lo, r.a.y, n.x.atan2(n.y), layer);
                let run = r.a.distance(r.b) / (self.risers - 1) as f32;
                let rise = (r.hi - r.lo) * dy / self.risers as f32;
                for i in 0..self.risers {
                    let colour = if i == 0 || i + 1 == self.risers {
                        mark
                    } else if self.material == 3 {
                        palette::ZINC
                    } else {
                        mark.map(|v| v * 0.76)
                    };
                    let z = run * i as f32;
                    let top = rise * (i + 1) as f32;
                    local.box3(
                        s,
                        0.,
                        top - 0.024,
                        z + 0.023,
                        r.width - 0.16,
                        0.032,
                        0.062,
                        colour,
                        3.,
                    );
                }
            }
            // Keep the cast return identifiable from its landing. A two-tone
            // dado, a recessed plate and a warm bulkhead face the first run.
            if self.form == Form::Return {
                let w = self.frame.half.x;
                let z = self.frame.half.y;
                let f = frame.local(0., y + dy * 0.5, z - 0.049, std::f32::consts::PI, layer);
                f.box3(
                    s,
                    0.,
                    0.07,
                    0.004,
                    2. * w - 0.1,
                    0.72,
                    0.013,
                    self.accent().map(|a| a * 0.64),
                    55.,
                );
                f.box3(
                    s,
                    0.,
                    0.86,
                    0.008,
                    2. * w - 0.1,
                    0.055,
                    0.021,
                    self.accent(),
                    3.,
                );
                // The incoming run meets a large storey marker before turning.
                let number = f.local(w * 0.48, 0., 0., 0., layer);
                lettering(
                    s,
                    number,
                    layer,
                    &format!("0{}", fl + 1),
                    1.42,
                    0.017,
                    0.087,
                    [0.91, 0.865, 0.75],
                );
                f.box3(s, 0., 1.98, 0.045, 0.88, 0.18, 0.10, palette::INK, 3.);
                f.box3(
                    s,
                    0.,
                    2.022,
                    0.1,
                    0.78,
                    0.09,
                    0.035,
                    [1., 0.61, 0.30],
                    74.125,
                );
            }
        }
    }

    /// Luminaires stay over solid floor on every storey, including above
    /// the last return and at the far ends of the straight and L flights.
    pub fn lights(&self, s: &mut MeshStream, f: Frame, h: f32) {
        let start = self.frame.to_local(self.departure());
        let end = self.frame.to_local(self.arrival());
        for level in 0..self.levels {
            let p = if level == 0 { start } else { end };
            let n = if level == 0 {
                Vec2::Y
            } else {
                self.runs.iter().find(|r| r.hi == 1.).unwrap().dir()
            };
            let light = f.local(
                p.x,
                h * (level + 1) as f32 - 0.26,
                p.y,
                n.x.atan2(n.y),
                if level == 0 { 1. } else { 2. },
            );
            let w = self.landing.min(1.65) - 0.35;
            light.box3(s, 0., 0., 0., w, 0.12, 0.24, palette::INK, 3.);
            let tint = if self.material == 57 {
                [1., 0.72, 0.42]
            } else {
                [0.55, 0.86, 1.]
            };
            light.box3(s, 0., -0.052, 0., w - 0.10, 0.055, 0.155, tint, 74.125);
            for sign in [-1., 1.] {
                light.box3(
                    s,
                    sign * (w * 0.5 - 0.11),
                    -0.066,
                    0.,
                    0.032,
                    0.065,
                    0.18,
                    palette::IRON,
                    3.,
                );
            }
        }
    }
}
