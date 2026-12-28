//! The lamp schedule follows work, seating and entrances. Long cool strips
//! and warm local pools share a ceiling but don't compete in the same bay.
use super::{centre, storey, Axes, Use};
use crate::{
    catalogue::palette::*,
    mesh_builder::{Frame, MeshStream},
    wfc_solver::{hash_int, world_to_local_xf, SolvedBuilding},
};
use glam::{vec2, Vec2};
use std::f32::consts::PI;

#[derive(Clone, Copy)]
struct Light {
    p: Vec2,
    yaw: f32,
    area: Use,
    order: u32,
    seed: u32,
}

fn priority(id: &str) -> Option<u32> {
    Some(match id {
        "type-86" | "triage" | "cash-wrap" | "breakfast" | "dispatch" | "radio-desk"
        | "scope-bench" | "teller" | "snack-bar" | "range" | "hoist" | "lathe" | "fish-ice"
        | "dry-goods" => 0,
        "diner-booth" | "loveseat" | "record-table" | "shortwave" | "linen-bed" | "roller"
        | "aid-trolley" | "copy-room" | "studio-daybed" | "galley" | "chest-freezer" | "rental"
        | "workbench" | "cart" => 1,
        _ => return None,
    })
}
pub fn install(s: &mut MeshStream, b: &SolvedBuilding) {
    if b.spec.id == "relay_hall" || b.spec.id == "church" {
        return;
    }
    let h = b.style.story_height;
    let axes = Axes::new(b.bounds, b.street_dir);
    let well = crate::circulation::stair_cell(b);
    for level in 0..crate::stairs::levels(b) {
        let Some(floor) = storey(b, level) else {
            continue;
        };
        let seed = b.seed ^ (713 * level);
        let cells: Vec<_> = b
            .cells
            .iter()
            .filter(|c| c.floors > level && Some((c.gx, c.gz)) != well)
            .map(|c| centre(c.gx, c.gz))
            .filter(|&p| !b.stair_plan.as_ref().is_some_and(|s| s.in_opening(p, 0.95)))
            .collect();
        let mut options = Vec::new();
        let mut task = |id: &str, mut p: Vec2, yaw: f32| {
            let Some(order) = priority(id) else { return };
            let among = hash_int((seed ^ (options.len() as u32 * 239)) as i32);
            let shift = match id {
                "linen-bed" | "loveseat" => 0.89,
                "breakfast" | "lathe" | "fish-ice" => 0.12,
                _ => 0.46,
            };
            p += vec2(yaw.sin(), yaw.cos()) * shift;
            if cells.iter().all(|&q| (q - p).abs().max_element() > 1.42) {
                return;
            }
            options.push(Light {
                p,
                yaw,
                order,
                area: floor.activity(axes, p),
                seed: among,
            });
        };
        if level == 0 {
            for a in &b.interior_props {
                let p = Vec2::from_array(world_to_local_xf(&b.xform, a.wx, a.wz));
                task(a.asset_id, p, a.angle - b.xform.angle);
            }
        } else {
            for a in b
                .upstairs
                .iter()
                .filter(|a| a.level == level)
                .filter_map(|a| a.fixture)
            {
                task(a.id, a.rect.c, a.yaw());
            }
        }
        let yaw = axes.face.x.atan2(axes.face.y);
        for (i, &c) in cells.iter().enumerate() {
            let k = hash_int((seed ^ (i as u32 * 311)) as i32);
            let mut p = c + axes.face * ((k % 7) as f32 * 0.091 - 0.281);
            if k & 1 != 0 {
                p += axes.side * 0.324;
            }
            let door = b
                .edges
                .iter()
                .any(|e| e.has_door && (vec2(e.wx, e.wz) - c).length_squared() < 2.29);
            let order = if door && level == 0 { 2 } else { 3 };
            options.push(Light {
                p,
                yaw,
                area: floor.activity(axes, c),
                seed: k,
                order,
            });
        }
        options.sort_by_key(|o| (o.order, o.seed));
        let mut lights: Vec<Light> = vec![];
        for l in options {
            if let Some(p) = &b.stair_plan {
                if p.in_opening(l.p, 0.60) || p.lift.is_some_and(|a| a.shaft.point_gap(l.p) < 0.72)
                {
                    continue;
                }
            }
            let spacing = if l.order < 2 { 4.14 } else { 4.95 };
            if lights
                .iter()
                .any(|a| a.p.distance_squared(l.p) < spacing * spacing)
            {
                continue;
            }
            if level > 0
                && b.upstairs
                    .iter()
                    .filter(|a| a.level == level)
                    .filter_map(|a| a.fixture)
                    .any(|a| {
                        a.size.bounds[1] > 2.17 && {
                            let v = a.rect.to_local(l.p).abs() - a.rect.half;
                            v.x.max(v.y) < 0.64
                        }
                    })
            {
                continue;
            }
            lights.push(l);
            let f = Frame::new(l.p.x, (level + 1) as f32 * h - 0.153, l.p.y, l.yaw, 2.);
            let first = s.verts.len();
            lamp(s, f, h, l);
            // Identify upstairs task lights to the live lamp pass. Street
            // windows at the same height are self-lit. The fraction rounds
            // away when the native material ID is written.
            if level > 0 {
                for v in &mut s.verts[first..] {
                    if v.mat == 74. || v.mat == 77. {
                        v.mat = 74.125;
                    }
                }
            }
        }
    }
}
fn lamp(s: &mut MeshStream, f: Frame, story: f32, l: Light) {
    use Use::*;
    let k = l.seed;
    let warm = [1., 0.781, 0.457];
    let cold = [0.5, 0.836, 0.958];
    let glow = match l.area {
        Tapes | Arcade | Bar | Radio if k % 3 == 0 => [1., 0.168, 0.511],
        Arcade | Tapes | Fish | Garage | Laundry | Clinic | Cold | Lab => [0.257, 0.979, 0.799],
        Bar | Parlour | Bedroom | Bedsit | Diner | Reading | Reception => warm,
        _ if k % 4 == 1 => warm,
        _ => cold,
    };
    let lead = |s: &mut MeshStream, x: f32, d: f32| {
        f.cyl(s, x, -d, 0., 0.017, d, TAR, 3., 5, 0.017, 2.);
        f.cyl(s, x, -0.066, 0., 0.084, 0.068, IRON, 3., 7, 0.094, 2.);
    };
    let fall = (story - 2.93).clamp(0.248, 1.06);
    match l.area {
        Parlour | Bedroom | Bedsit | Reading | Diner | Bar | Reception
            if (k % 4 != 0 || l.order == 0) =>
        {
            // Stitched fabric shade or a pair of blown pendant lights.
            let pair = matches!(l.area, Diner | Bar | Reception) && l.order < 2;
            let (r, d, steps) = if pair {
                (0.186, fall + 0.014, 8)
            } else {
                (0.298, fall * 0.53, 10)
            };
            for i in 0..=usize::from(pair) {
                let x = if pair { i as f32 * 0.658 - 0.329 } else { 0. };
                let y = if i == 1 { -d + 0.097 } else { -d };
                lead(s, x, -y);
                let dye = if pair {
                    [0.719, 0.427, 0.237]
                } else {
                    [0.806, 0.616, 0.359]
                };
                f.cyl(s, x, y - 0.205, 0., r, 0.217, dye, 13., steps, r * 0.63, 2.);
                f.cyl(
                    s,
                    x,
                    y - 0.214,
                    0.,
                    r + 0.006,
                    0.018,
                    WOOD,
                    57.,
                    steps,
                    r + 0.006,
                    2.,
                );
                f.cyl(
                    s,
                    x,
                    y - 0.231,
                    0.,
                    r * 0.913,
                    0.028,
                    glow,
                    74.,
                    steps,
                    r * 0.913,
                    2.,
                );
                f.cyl(s, x, y - 0.266, 0., 0.064, 0.047, CREAM, 13., 6, 0.081, 2.);
            }
        }
        Mill | Freight | Garage | Workshop | Boiler | Nets | Store if k % 3 != 1 => {
            let d = fall * 1.16;
            lead(s, 0., d);
            f.cyl(s, 0., -d - 0.075, 0., 0.109, 0.16, IRON, 3., 7, 0.075, 2.);
            f.cyl(
                s,
                0.,
                -d - 0.211,
                0.,
                0.342,
                0.165,
                BRINE,
                3.,
                10,
                0.118,
                2.,
            );
            f.cyl(s, 0., -d - 0.234, 0., 0.352, 0.032, TAR, 3., 10, 0.352, 2.);
            f.cyl(s, 0., -d - 0.257, 0., 0.212, 0.067, glow, 74., 9, 0.217, 2.);
            for x in [-0.164, 0., 0.164] {
                f.box3(s, x, -d - 0.277, 0., 0.016, 0.026, 0.498, SLATE, 3.);
            }
        }
        _ if k % 4 == 0 && l.order > 0 => {
            // Flush milk-glass utility lamp.
            f.box3(s, 0., -0.063, 0., 0.416, 0.066, 0.416, SLATE, 3.);
            f.box3(s, 0., -0.111, 0., 0.364, 0.051, 0.364, glow, 74.);
        }
        _ => {
            let d = if story > 4. { fall * 0.658 } else { 0.074 };
            let width = if l.order == 0 { 1.52 } else { 1.183 };
            for x in [-0.412, 0.412] {
                lead(s, x, d);
            }
            f.box3(s, 0., -d - 0.077, 0., width + 0.13, 0.083, 0.334, SLATE, 3.);
            for x in [-1., 1.] {
                f.box3(
                    s,
                    x * (width + 0.055) * 0.5,
                    -d - 0.137,
                    0.,
                    0.061,
                    0.061,
                    0.308,
                    ZINC,
                    3.,
                );
            }
            for z in [-0.087, 0.087] {
                f.box3(
                    s,
                    0.,
                    -d - 0.131,
                    z,
                    width,
                    0.063,
                    0.061,
                    glow,
                    if k % 9 == 0 { 77. } else { 74. },
                );
            }
            if k & 3 == 2 {
                let vent = f.local(0.11, 0., 0.614, 0., 2.);
                vent.box3(s, 0., -0.041, 0., 0.744, 0.046, 0.449, ZINC, 3.);
                for j in -3..=3 {
                    vent.box3(
                        s,
                        0.,
                        -0.052,
                        j as f32 * 0.052,
                        0.665,
                        0.023,
                        0.021,
                        TAR,
                        3.,
                    );
                }
            }
        }
    }
    if story >= 4.4 && l.order < 2 {
        // Trunk cable channel with a narrow enamel edge.
        let a = f.local(0., 0., 0., PI * 0.5, 2.);
        a.box3(s, 0., -0.041, 0., 2.32, 0.045, 0.044, SLATE, 3.);
    }
}
