//! Roof fittings for the after-dark district paintings. The brush
//! owns the machinery, so changing a sign or moving a house cannot detach it.
//! Coordinates are in the building frame, before its terrain and yaw transform.
use super::{Frame, MeshStream};
use crate::catalogue::{palette::*, CELL_SIZE};
use crate::landmarks::bar;
use crate::wfc_solver::SolvedBuilding;
use std::f32::consts::{FRAC_PI_2, TAU};

type Colour = [f32; 3];

fn radial(angle: f32, r: f32) -> [f32; 2] {
    [r * angle.cos(), r * angle.sin()]
}

// Banding on the emergency lifebuoy.
fn ring(s: &mut MeshStream, f: Frame, r: f32, width: f32, depth: f32, colours: &[Colour]) {
    for i in 0..32 {
        let a = i as f32 * TAU / 32.;
        let b = (i + 1) as f32 * TAU / 32.;
        bar(
            s,
            f,
            radial(a, r),
            radial(b, r),
            width,
            depth,
            colours[(i / 4) % colours.len()],
        );
    }
}

fn aerial(s: &mut MeshStream, f: Frame) {
    // A ribbed parabolic reflector, tilted up toward the skyline. Both
    // surfaces are visible on the approach from the orchard.
    f.cyl(s, 0., 0., 0., 1.42, 0.53, SMOKE, 55., 12, 1.3, 2.);
    for x in [-0.92, 0.92] {
        bar(s, f, [x, 0.45], [0., 3.22], 0.28, 0.52, IRON);
    }
    let point = |i: usize, r: f32, offset: f32| {
        let [x, y] = radial(i as f32 * TAU / 24., r);
        let z = 0.132 * r * r + offset;
        f.pt(x, 3.31 + 0.8 * y + 0.6 * z, 0.8 * z - 0.6 * y)
    };
    for i in 0..24 {
        for j in 0..4 {
            let r = 0.66 * j as f32;
            for (offset, colour) in [(0., if i % 6 == 0 { ZINC } else { CHALK }), (-0.13, SLATE)] {
                let a = point(i, r, offset);
                let b = point(i, r + 0.66, offset);
                let c = point(i + 1, r + 0.66, offset);
                let d = point(i + 1, r, offset);
                if offset == 0. {
                    s.tri(a, b, c, colour, 3., 2., None);
                    if j > 0 {
                        s.tri(a, c, d, colour, 3., 2., None);
                    }
                } else {
                    s.tri(c, b, a, colour, 3., 2., None);
                    if j > 0 {
                        s.tri(d, c, a, colour, 3., 2., None);
                    }
                }
            }
        }
        s.quad(
            point(i, 2.64, 0.),
            point(i, 2.64, -0.13),
            point(i + 1, 2.64, -0.13),
            point(i + 1, 2.64, 0.),
            CREAM,
            3.,
            2.,
            None,
        );
    }
    // The feed and warning light stand clear of the concave face.
    let arm = f.local(0., 3.31, 0., FRAC_PI_2, 2.);
    bar(s, arm, [0., 0.], [-1.65, 1.24], 0.108, 0.108, IRON);
    arm.box3(s, -1.65, 1.05, 0., 0.52, 0.38, 0.46, SLATE, 3.);
    arm.box3(s, -1.65, 1.42, 0., 0.24, 0.24, 0.24, ROSE, 74.);
}

fn chimneys(s: &mut MeshStream, f: Frame) {
    for (x, h) in [(-1.45, 12.8), (1.45, 10.5)] {
        f.cyl(s, x, 0., 0., 1., h, CLAY, 58., 16, 0.59, 2.);
        for y in [0.34, 0.51, 0.66, 0.96] {
            let r = 1.05 - 0.41 * y;
            f.cyl(s, x, h * y, 0., r, 0.16, IRON, 3., 16, r, 2.);
        }
        f.cyl(s, x, h - 2.25, 0., 0.719, 0.92, CHALK, 58., 16, 0.68, 2.);
        f.cyl(s, x, h, 0., 0.76, 0.35, OXIDE, 58., 16, 0.76, 2.);
        f.cyl(s, x, h + 0.35, 0., 0.54, 0.015, INK, 3., 16, 0.54, 2.);
        f.box3(s, x, h + 0.35, 0.61, 0.14, 0.25, 0.14, ROSE, 74.);
    }
    f.box3(s, 0., 3.83, 0.76, 5.1, 0.21, 1.22, IRON, 3.);
    for x in [-2.45, -0.82, 0.82, 2.45] {
        f.box3(s, x, 4., 1.3, 0.07, 1., 0.07, OCHRE, 3.);
    }
    f.box3(s, 0., 4.93, 1.3, 5., 0.08, 0.08, OCHRE, 3.);
}

fn silo(s: &mut MeshStream, f: Frame) {
    // The planer exhaust rises through the sawtooth bays to a dust cyclone.
    for x in [-1.02, 1.02] {
        for z in [-1.02, 1.02] {
            f.box3(s, x, 0., z, 0.16, 3.9, 0.16, IRON, 3.);
        }
    }
    // Rotary airlock to the chip hopper inside, and a roof sleeve
    // around the inlet from the cutting line below.
    f.cyl(s, 0., -0.28, 0., 0.314, 1.705, IRON, 3., 12, 0.314, 2.);
    f.box3(s, 0., 0.718, 0., 0.833, 0.426, 0.831, OCHRE, 3.);
    f.cyl(s, 2.29, -0.36, 0., 0.175, 0.42, ZINC, 3., 10, 0.214, 2.);
    f.cyl(s, 2.29, 0., 0., 0.42, 0.123, SLATE, 3., 12, 0.42, 2.);
    f.cyl(s, 0., 1.4, 0., 0.34, 2.22, SLATE, 3., 16, 1.62, 2.);
    f.cyl(s, 0., 3.62, 0., 1.62, 5., ZINC, 3., 16, 1.62, 2.);
    for y in [3.6, 4.01, 6.15, 8.42] {
        f.cyl(s, 0., y, 0., 1.69, 0.16, IRON, 3., 16, 1.69, 2.);
    }
    f.cyl(s, 0., 8.62, 0., 1.72, 1.16, OXIDE, 13., 16, 0.33, 2.);
    f.cyl(s, 0., 9.78, 0., 0.33, 0.68, IRON, 3., 12, 0.33, 2.);
    f.cyl(s, 2.29, 0., 0., 0.3, 7.52, OCHRE, 3., 10, 0.3, 2.);
    bar(s, f, [2.29, 7.3], [1.35, 7.3], 0.56, 0.57, OCHRE);
}

fn intakes(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 5.32, 0.89, 2.25, SMOKE, 55.);
    for x in [-1.32, 1.32] {
        {
            // A weather hood turns the open end down over the grille.
            let p = f.local(x, 0., 0., 0., 2.);
            p.box3(s, 0., 0.788, 0., 1.575, 1.956, 1.343, TEAL, 3.);
            p.box3(s, 0., 1.29, 0., 1.631, 0.122, 1.43, ZINC, 3.);
            p.box3(s, 0., 2.116, 0.211, 1.811, 0.98, 2.06, BRINE, 3.);
            p.box3(s, 0., 3.061, 0.278, 1.881, 0.136, 2.261, SLATE, 3.);
            p.box3(s, 0., 2.668, 1.293, 1.832, 0.45, 0.318, TEAL, 3.);
            crate::landmarks::controls::grille(s, p.local(0., 2.377, 1.259, 0., 2.), 1.542, 0.57, 6, IRON);
            for k in [-1., 1.] {
                p.box3(s, k * 0.796, 1.713, 0.802, 0.118, 1.058, 0.774, SLATE, 3.);
            }
        }
    }
}

fn tanks(s: &mut MeshStream, p: Frame) {
    for x in [-1.22, 1.22] {
        let rise = if x < 0. { 1.05 } else { 0. };
        if rise > 0. {
            p.cyl(s, x, 0., 0., 1.04, rise, BRINE, 3., 16, 1.04, 2.);
            p.cyl(s, x, 0., 1.22, 0.14, rise, OCHRE, 3., 8, 0.14, 2.);
        }
        let p = p.local(0., rise, 0., 0., 2.);
        p.cyl(s, x, 0., 0., 1.04, 4., BRINE, 3., 16, 1.04, 2.);
        for (y, h, col) in [(0.38, 0.19, IRON), (2.38, 0.48, CHALK), (3.84, 0.16, SLATE)] {
            p.cyl(s, x, y, 0., 1.079, h, col, 3., 16, 1.079, 2.);
        }
        p.cyl(s, x, 4., 0., 1.13, 0.62, SLATE, 3., 16, 0.12, 2.);
        p.cyl(s, x, 0., 1.22, 0.14, 3.35, OCHRE, 3., 8, 0.14, 2.);
    }
    p.box3(s, 0., 3.17, 1.2, 2.64, 0.28, 0.28, OCHRE, 3.);
    for side in [-0.27, 0.27] {
        p.box3(s, side, 0., 1.4, 0.06, 4.5, 0.07, ZINC, 3.);
    }
    for i in 0..12 {
        p.box3(s, 0., 0.42 + 0.33 * i as f32, 1.4, 0.54, 0.05, 0.06, CHALK, 3.);
    }
}

fn gable(s: &mut MeshStream, f: Frame, id: &str, span: f32, rise: f32) {
    let r = (rise * 0.36).min(1.78);
    let c = f.local(0., rise * 0.41, 0., 0., 2.);
    match id {
        "ferry_shed" => {
            ring(
                s,
                c.local(0., 0., 0.19, 0., 2.),
                r * 0.74,
                r * 0.34,
                0.34,
                &[DINER_RED, CREAM],
            );
            f.box3(s, 0., 0.08, 0., span * 0.78, 0.125, 0.21, ROSE, 74.);
        }
        "tithe_barn" => {
            for side in [-1., 1.] {
                bar(s, f, [side * span * 0.5, -0.08], [0., rise], 0.25, 0.31, WOOD);
                bar(s, f, [side * span * 0.28, 0.13], [0., rise * 0.73], 0.15, 0.18, WOOD);
            }
            f.box3(s, 0., 0., 0., span, 0.25, 0.22, WOOD, 57.);
            {
                c.box3(s, 0., -r * 0.58, 0.12, r * 1.34, r * 1.11, 0.24, TAR, 13.);
                for i in 0..5 {
                    c.box3(
                        s,
                        0.,
                        r * (i as f32 * 0.19 - 0.48),
                        0.27,
                        r * 1.25,
                        0.1,
                        0.12,
                        OXIDE,
                        3.,
                    );
                }
            }
        }
        _ => (),
    }
}

/// Use a 2×2 patch of equal-height roof. This also gives the machinery a
/// foundation on L-shaped footprints and keeps it off lower extensions.
pub(super) fn mount(b: &SolvedBuilding) -> Option<Frame> {
    let p = b
        .cells
        .iter()
        .filter(|c| c.floors == b.style.max_floors)
        .filter(|c| {
            [(0, 1), (1, 0), (1, 1)].iter().all(|&(dx, dz)| {
                b.cells
                    .iter()
                    .any(|d| d.gx == c.gx + dx && d.gz == c.gz + dz && d.floors == c.floors)
            })
        })
        .map(|c| ((c.gx + 1) as f32 * CELL_SIZE, (c.gz + 1) as f32 * CELL_SIZE))
        .min_by(|&(x, z), &(u, v)| {
            let gap = |x: f32, z: f32| (x - b.bounds.cx).hypot(z - b.bounds.cz);
            gap(x, z).total_cmp(&gap(u, v))
        })?;
    let yaw = (b.street_dir.dx as f32).atan2(b.street_dir.dz as f32);
    Some(Frame::new(
        p.0,
        b.style.story_height * b.style.max_floors as f32 + 0.22,
        p.1,
        yaw,
        2.,
    ))
}

pub(super) fn hardware(s: &mut MeshStream, b: &SolvedBuilding, roof: Frame, len: f32, span: f32) {
    let Some(id) = b.spec.landmark else { return };
    // Explicit edits to the roof take priority over the brush.
    if b.style.roof != b.spec.roof {
        return;
    }
    let Some(f) = mount(b) else { return };
    let start = s.verts.len();
    match id {
        "relay_09" => {
            // The centre dish listens along the street. The two smaller
            // dishes listen across it, each on its own scaled mounting.
            let width = if b.street_dir.dx == 0 { b.bounds.w } else { b.bounds.d };
            if width < 9. {
                aerial(s, f)
            } else {
                for (dx, turn, scale, lift) in [
                    (-0.32, -0.60, 0.68, 0.55),
                    (0., 0.12, 0.90, 0.92),
                    (0.31, 0.83, 0.51, 0.82),
                ] {
                    f.cyl(s, width * dx, 0., 0., 0.77, lift, SLATE, 3., 10, 0.62, 2.);
                    let at = f.local(width * dx, lift, 0., turn, 2.);
                    let first = s.verts.len();
                    aerial(s, at);
                    let origin = at.pt(0., 0., 0.);
                    for v in &mut s.verts[first..] {
                        for (coord, base) in v.pos.iter_mut().zip(origin) {
                            *coord = base + (*coord - base) * scale;
                        }
                    }
                }
            }
        }
        "spindle_works" => chimneys(s, f),
        "drain_works" => intakes(s, f),
        "tide_chapel" => {
            // The cemetery faces the secondary door. Carry the carillon
            // on its cross wall so it stays above the eave on approach.
            let dir = b.street_dir;
            let (width, depth) = if dir.dx == 0 {
                (b.bounds.w, b.bounds.d)
            } else {
                (b.bounds.d, b.bounds.w)
            };
            let in_ward = b.id.starts_with("meridian-ward_") && width >= 18. && depth >= 12.;
            let mount = if in_ward {
                let yaw = (dir.dx as f32).atan2(dir.dz as f32);
                Frame::new(b.bounds.cx, f.oy, b.bounds.cz, yaw, 2.).local(0., 0., 2.654 - depth * 0.5, 0., 2.)
            } else {
                f
            };
            super::meridian::carillon(s, mount, if in_ward { width } else { 6. });
            if in_ward {
                for v in &mut s.verts[start..] {
                    for (u, base) in v.pos.iter_mut().zip(mount.pt(0., 0., 0.)) {
                        *u = base + (*u - base) * 1.27;
                    }
                }
            }
        }
        "pump_house" => tanks(s, f),
        "saw_mill" => silo(s, f),
        "ferry_shed" | "tithe_barn" => {
            let rise = (span * 0.36).min(4.6);
            for side in [-1., 1.] {
                let end = roof.local(len * 0.5 * side, 0., 0., side * FRAC_PI_2, 2.);
                gable(s, end, id, span, rise);
            }
        }
        _ => (),
    }
    // Hide equipment with the roof when looking into a cutaway in Studio.
    for v in &mut s.verts[start..] {
        v.layer = 2.;
    }
}
