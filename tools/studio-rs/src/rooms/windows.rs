//! Schedule window treatments once, after furniture and stairs. The visible
//! masonry, shot collision and runtime glass all share the same dimensions.
use super::{Axes, Use};
use crate::{
    catalogue::{palette::*, tint, CELL_SIZE},
    footprint::{Rect, SHELL},
    mesh_builder::{Frame, MeshStream},
    wfc_solver::{hash_int, world_to_local_xf, ExtEdge, SolvedBuilding},
};
use glam::{vec2, Vec2};
use std::f32::consts::PI;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Treatment {
    Glass,
    Boards,
    Panel,
    Lining,
}

#[derive(Clone, Copy, Debug)]
pub struct Bay {
    pub edge: usize,
    pub level: u32,
    pub treatment: Treatment,
    pub width: f32,
    pub sill: f32,
    pub height: f32,
    pub room: Use,
    pub seed: u32,
}
pub fn bay(b: &SolvedBuilding, i: usize, level: u32) -> Option<Bay> {
    b.windows
        .iter()
        .find(|w| w.edge == i && w.level == level)
        .copied()
}
pub fn face(e: &ExtEdge) -> Vec2 {
    vec2(e.dir.dx as f32, e.dir.dz as f32)
}
pub fn inner(e: &ExtEdge, y: f32) -> Frame {
    Frame::new(e.wx, y, e.wz, (e.dir.dx as f32).atan2(e.dir.dz as f32), 1.)
        .local(0., 0., -SHELL, PI, 1.)
}

// How much of the sightline would be lost to furniture? A low counter
// underneath the window is good, the back of a fridge is not.
fn clear(b: &SolvedBuilding, level: u32, zone: Rect, low: f32) -> bool {
    if b.stairs.is_some_and(|r| zone.separation(r) < 0.19) {
        return false;
    }
    if level > 0 {
        return !b
            .upstairs
            .iter()
            .filter(|q| q.level == level)
            .filter_map(|q| q.fixture)
            .any(|a| a.size.bounds[1] * a.scale > low && zone.separation(a.rect) < 0.04);
    }
    if b.workstation.is_some_and(|r| zone.separation(r) < 0.08) {
        return false;
    }
    !b.interior_props
        .iter()
        .filter(|p| p.y + p.bounds[1] * p.scale > low)
        .any(|p| {
            let xy = Vec2::from_array(world_to_local_xf(&b.xform, p.wx, p.wz));
            zone.separation(crate::assets::size(p.source, p.asset_id, p.bounds).rect(
                xy,
                p.angle - b.xform.angle,
                p.scale,
            )) < 0.04
        })
}
pub fn schedule(b: &SolvedBuilding, walls: &[crate::urban_wfc::AutoWall]) -> Vec<Bay> {
    let mut windows = Vec::new();
    let Some(o) = b.occupant else { return windows };
    if b.spec.id == "relay_hall" || b.spec.non_accessible {
        return windows;
    }
    // Special equipment like the tide recorder and oscilloscope has first
    // call on its mounting wall. Keep it clear of posters as well as glass.
    let mounted = if b.spec.landmark.is_some() && b.workstation.is_none() {
        crate::mesh_builder::equipment_mount(b).map(|f| {
            let [x, _, z] = f.pt(0., 0., 0.);
            vec2(x, z)
        })
    } else {
        None
    };
    // Give a few upstairs rooms a reason to face away from the street.
    // Each looks at a different stage of a crossing. Furniture, balconies,
    // walls and shutters can still veto a proposed firing position.
    let court = match o.address {
        "H-A03" => Some((-121., -346.)),  // drying green
        "H-A04" => Some((-148., -359.)),
        "H-B08" => Some((-343., -307.)),  // first coach
        "H-C01" => Some((-23., -100.)),   // records colonnade
        "H-C03" => Some((22., -114.)),
        "H-D01" => Some((-105., 26.)),    // parcel crossing
        "H-E10" => Some((71., 125.)),     // hotel landing
        "H-E11" => Some((48., 116.)),
        "H-F17" => Some((361., 274.)),    // returning lorries
        "P-A05" => Some((-148., -327.)),  // green timber
        "P-B03" => Some((147., -302.)),   // settling works
        "P-D01" => Some((17., -57.)),     // track inspection
        "P-G01" => Some((-165., 323.)),   // shift court
        "P-G02" => Some((-180., 319.)),
        "P-H01" => Some((257., 125.)),    // billets
        "P-H02" => Some((267., 101.)),
        _ => None,
    };
    let target = court.map(|(x,z)| b.footprint().to_local(vec2(x,z)));
    let axes = Axes::new(b.bounds, b.street_dir);
    for (fl, storey) in o.floors.iter().enumerate() {
        let level = fl as u32;
        let mut available = Vec::new();
        if fl > 0 && b.spec.landmark == Some("spindle_works") {
            continue;
        }
        for (edge, e) in b.edges.iter().enumerate() {
            if e.floors <= level
                || e.is_party
                || e.touches_building
                || e.has_door
                || e.has_stairs
                || e.has_gangway_door
                || (e.has_balcony && fl > 0)
                || !matches!(
                    e.module,
                    "wall_window" | "factory_window" | "shopfront_window" | "blank_service"
                )
            {
                continue;
            }
            if fl == 0 && o.address.starts_with("H-") {
                let along = if e.dir.dx == 0 { e.wx - b.bounds.x0 } else { e.wz - b.bounds.z0 };
                let bay = (along / crate::catalogue::CELL_SIZE).floor() as usize;
                if crate::highcross::mounted(o.door_code(), e.dir.name.as_bytes()[0], bay) {
                    continue;
                }
            }
            let n = face(e);
            let p = vec2(e.wx, e.wz) - n * SHELL;
            if fl == 0 && mounted.is_some_and(|q| q.distance(p) < 0.12) {
                continue;
            }
            let room = if storey.rear(axes, p - n) {
                storey.back
            } else {
                storey.front
            };
            let seed = hash_int((b.seed ^ (edge as u32 * 131 + level * 1337)) as i32);
            let street = n == axes.face;
            // Keep the Cold Bunker entrance clear for the pressure bellows,
            // and the bonded store's eastern gate clear for its repeater.
            if b.spec.landmark == Some("cold_bunker") && street {
                continue;
            }
            if b.site == Some("tr_b_23")
                && b.spec.id == "warehouse"
                && b.edges.iter().any(|door| {
                    door.has_door
                        && door.dir.name == e.dir.name
                        && (door.wx - e.wx).hypot(door.wz - e.wz) < 3.05
                })
            {
                continue;
            }
            let store = e.module == "shopfront_window" && fl == 0;
            let (width, sill, top) = if store {
                (2.14, 0.84, 2.43)
            } else if b.spec.industrial && fl == 0 {
                (1.84, 1.08, 2.62)
            } else if matches!(room, Use::Kitchen | Use::Diner | Use::Office) {
                (1.63, 1.06, 2.36)
            } else {
                (1.44, 0.94, 2.32)
            };
            if fl == 0 {
                let at = crate::wfc_solver::local_to_world_xf(&b.xform, e.wx, e.wz);
                let yaw = b.xform.angle + n.x.atan2(n.y);
                let frame = Rect::new(Vec2::from_array(at), yaw, vec2(width * 0.5 + 0.105, 0.175));
                if walls
                    .iter()
                    .any(|w| frame.overlaps(crate::footprint::wall_rect(w), 0.03))
                {
                    continue;
                }
            }
            let window = Bay {
                edge,
                level,
                width,
                sill,
                height: top - sill,
                room,
                seed,
                treatment: Treatment::Glass,
            };
            let behind = Rect::aligned(p - n * 0.46, n, vec2(width * 0.46, 0.46));
            let sight = if let Some(goal) = target {
                let delta = goal - (p - axes.centre);
                let cos = delta.normalize_or_zero().dot(n);
                if cos > 0.47 { (cos * 39.) as u32 } else { 0 }
            } else { 0 };
            let score = sight + (if store {
                8
            } else if street {
                6
            } else {
                0
            }) + (seed % 5);
            let seen = clear(b, level, behind, sill + 0.22);
            let wall = clear(
                b,
                level,
                Rect::aligned(p - n * 0.321, n, vec2(0.875, 0.321)),
                1.22,
            );
            available.push((score, seen, wall, window));
        }
        available.sort_by_key(|q| std::cmp::Reverse(q.0));
        // A second view on a different wall gives a cross shot. Leave some
        // rooms, especially store rooms, with only a single exposed side.
        let mut outlook = None;
        let mut printed = 0;
        let posters = if available.len() > 12 {
            4
        } else if available.len() > 7 {
            3
        } else {
            2
        };
        let mut planks = 0;
        let want_board = b.seed.wrapping_add(level) % 4 != 0 && (fl == 0 || b.seed % 3 == 1);
        let mut left = if fl == 0 && available.len() >= 7 && b.seed % 4 != 0 {
            2
        } else {
            1
        };
        for (_, seen, wall, mut w) in available {
            let n = face(&b.edges[w.edge]);
            if seen && left > 0 && outlook != Some(n) {
                outlook = Some(n);
                left -= 1;
            } else if want_board && wall && planks == 0 && (!seen || left == 0 || outlook.is_some())
            {
                planks += 1;
                w.treatment = Treatment::Boards;
            } else if wall && printed < posters {
                w.treatment = Treatment::Panel;
                printed += 1;
            } else if !wall
                && !seen
                && (w.room.home() || matches!(w.room, Use::Kitchen | Use::Office | Use::Reception))
            {
                // Use a solid backing behind wall units and tall wardrobes.
                w.treatment = Treatment::Lining;
            } else {
                continue;
            }
            windows.push(w);
        }
    }
    windows
}

pub fn render(
    s: &mut MeshStream,
    f: Frame,
    bay: Bay,
    story: f32,
    wall: [f32; 3],
    material: f32,
    trim: [f32; 3],
) {
    let Bay {
        width: w,
        height: h,
        sill: y,
        seed,
        ..
    } = bay;
    let brick = |s: &mut MeshStream, x, y, width, height| {
        f.box3(s, x, y, -SHELL * 0.5, width, height, SHELL, wall, material)
    };
    if matches!(bay.treatment, Treatment::Panel | Treatment::Lining) {
        brick(s, 0., 0., CELL_SIZE, story);
        return;
    }
    // Set the masonry back behind the metalwork on all four sides.
    // The finished opening stays exactly the size used by glass and shots.
    // Even a 1 mm step rounds back to coplanar in the packed district.
    let rebate = 0.034;
    let bottom = y - rebate;
    let top = y + h + rebate;
    let stub = (CELL_SIZE - w) * 0.5 - rebate;
    brick(s, 0., 0., CELL_SIZE, bottom);
    brick(s, 0., top, CELL_SIZE, story - top);
    for k in [-1., 1.] {
        let x = k * (CELL_SIZE - stub) * 0.5;
        brick(s, x, bottom, stub, top - bottom);
        f.box3(
            s,
            k * (w * 0.5 + 0.043),
            y - 0.06,
            -SHELL * 0.5,
            0.086,
            h + 0.12,
            SHELL + 0.094,
            IRON,
            3.,
        );
        f.box3(
            s,
            k * (w * 0.5 + 0.032),
            y,
            0.056,
            0.033,
            h,
            0.042,
            trim,
            13.,
        );
    }
    f.box3(
        s,
        0.,
        y - 0.104,
        -SHELL * 0.5,
        w + 0.34,
        0.104,
        SHELL + 0.262,
        ZINC,
        55.,
    );
    f.box3(
        s,
        0.,
        y + h,
        -SHELL * 0.5,
        w + 0.24,
        0.115,
        SHELL + 0.12,
        trim,
        13.,
    );
    // Rubber glazing bead and shade roller, both outside the shot rectangle.
    for z in [-SHELL - 0.035, 0.022] {
        f.box3(s, 0., y - 0.052, z, w + 0.07, 0.05, 0.056, INK, 3.);
        f.box3(s, 0., y + h + 0.008, z, w + 0.11, 0.067, 0.071, IRON, 3.);
    }
    if bay.treatment == Treatment::Boards {
        // Blackout paper behind overlapping rough boards. The diagonal
        // brace, nail heads and torn warning tape read from either side.
        f.box3(s, 0., y, -SHELL * 0.5, w + 0.02, h, 0.026, TAR, 13.);
        for a in [
            f.local(0., y, -0.06, 0., 1.),
            f.local(0., y, 0.06 - SHELL, PI, 1.),
        ] {
            let step = h / 6.;
            for j in 0..6 {
                let k = hash_int(seed.wrapping_add(j) as i32);
                let wood = tint([0.51, 0.31, 0.196], 0.68 + (k % 9) as f32 * 0.052);
                let by = j as f32 * step;
                let x = (k % 5) as f32 * 0.016 - 0.032;
                a.box3(
                    s,
                    x,
                    by + 0.006,
                    0.02,
                    w - 0.067,
                    step - 0.018,
                    0.068,
                    wood,
                    57.,
                );
                a.label(
                    s,
                    x,
                    by + step - 0.028,
                    0.056,
                    w - 0.093,
                    0.01,
                    tint(wood, 1.36),
                );
                for side in [-1., 1.] {
                    a.dial(
                        s,
                        side * (w * 0.5 - 0.117),
                        by + step * 0.52,
                        0.057,
                        0.018,
                        INK,
                        5,
                    );
                }
            }
            let run = w * 0.5 + 0.106;
            let k = if seed % 2 == 0 { 1. } else { -1. };
            let line = |v| [k * run * v, h * (0.5 + v * 0.37)];
            let colour = tint([0.53, 0.34, 0.215], 0.95);
            a.stroke(s, line(-1.), line(1.), 0.135, 0.173, TAR, 13.);
            a.stroke(s, line(-1.), line(1.), 0.144, 0.15, colour, 57.);
            for t in [-0.94, 0.94] {
                let [x, y] = line(t);
                a.dial(s, x, y, 0.147, 0.023, IRON, 6);
            }
            if seed % 3 == 0 {
                a.stroke(
                    s,
                    [-run, 0.31],
                    [run, 0.64],
                    0.155,
                    0.064,
                    [0.91, 0.54, 0.135],
                    13.,
                );
                for i in 0..11 {
                    let t = (i as f32 + 0.5) / 11.;
                    a.stroke(
                        s,
                        [-run + 2. * run * t - 0.025, 0.282 + t * 0.33],
                        [-run + 2. * run * t + 0.025, 0.345 + t * 0.33],
                        0.159,
                        0.03,
                        INK,
                        13.,
                    );
                }
            }
        }
    } else if seed % 3 == 1 && !bay.room.home() {
        // Raised blinds. Do not put opaque scenery in the clear opening.
        let z = -SHELL - 0.061;
        for j in 0..4 {
            f.box3(
                s,
                0.,
                y + h + 0.018 + 0.022 * j as f32,
                z,
                w + 0.126,
                0.014,
                0.089,
                ZINC,
                3.,
            );
        }
        f.box3(
            s,
            w * 0.5 + 0.065,
            y + h - 0.584,
            z,
            0.012,
            0.62,
            0.012,
            CREAM,
            13.,
        );
    }
}
