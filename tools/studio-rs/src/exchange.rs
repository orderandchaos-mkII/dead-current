//! The recording island and the relay bays at Meridian.
//! Use the same placements in the editable Studio hall and the raid.
use crate::catalogue::{palette::*, tint, CELL_SIZE};
use crate::footprint::FLOOR;
use crate::landmarks::{bar, disc};
use crate::mesh_builder::{Frame, MeshStream};
use crate::wfc_solver::{world_to_local_xf, Bounds2D, ExtEdge, SolvedBuilding};
use glam::{vec2, Vec2};
use std::f32::consts::{FRAC_PI_2, TAU};

pub const DESK: &str = "operator-island";
pub const BAY: &str = "line-relays";
pub const BULB: [f32; 3] = [1., 0.06, 0.153];
const WINE: [f32; 3] = [0.48, 0.083, 0.107];
const COPPER: [f32; 3] = [0.75, 0.34, 0.073];
const PAPER: [f32; 3] = [0.97, 0.81, 0.54];

// Count bays from the end of the long wall, independent of plot rotation.
fn bay(e: &ExtEdge, r: &Bounds2D) -> Option<(usize, bool)> {
    let (distance, normal) = if r.d >= r.w {
        (e.wz - r.z0, e.dir.dx)
    } else {
        (e.wx - r.x0, e.dir.dz)
    };
    (normal != 0).then_some(((distance / CELL_SIZE).floor() as usize, normal < 0))
}

pub fn module(e: &ExtEdge, r: &Bounds2D) -> &'static str {
    let Some((i, west)) = bay(e, r) else {
        return "relay_wall";
    };
    match (i + if west { 0 } else { 3 }) % 7 {
        0 | 2 | 5 => "relay_windows",
        3 => "relay_hatch",
        _ => "relay_wall",
    }
}

pub fn fitting(e: &ExtEdge, b: &SolvedBuilding) -> Option<(&'static str, &'static str)> {
    if e.has_door || e.is_party {
        return None;
    }
    let (i, west) = bay(e, &b.bounds)?;
    // The west ticket hall has an end-of-shift cash box. The eastern
    // telephone room keeps its circuit logs at the south end of the run.
    if b.id=="highcross_D03" && west && i==2 { return Some(("container","Cash")) }
    if b.id=="highcross_D12" && !west && i==7 { return Some(("container","Files")) }
    // Keep the field recording on the same side of the west entrance.
    if west && i == 1 && b.style.sign_text == "MERIDIAN" {
        return Some(("container", "Files"));
    }
    match e.module {
        "relay_windows" => Some(("review", BAY)),
        "relay_wall" if (i + west as usize) % 3 == 0 => Some(("prop", "locker-bank")),
        "relay_wall" if i % 4 == 1 => Some(("review", "cyber-terminal-kiosk")),
        _ => None,
    }
}

// The big console fits only on a clear, single-storey switching floor.
// Smaller, divided or repainted halls retain ordinary solved aisles.
pub fn island_yaw(b: &SolvedBuilding) -> Option<f32> {
    let r = &b.bounds;
    let along_z = r.d >= r.w;
    (b.spec.id == "relay_hall"
        && r.w.min(r.d) >= 9.
        && r.w.max(r.d) >= 15.
        && (r.w * r.d - b.cells.len() as f32 * CELL_SIZE * CELL_SIZE).abs() < 0.01
        && b.partitions.is_empty()
        && b.stairs.is_none()
        && b.style.max_floors == 1
        && b.edges
            .iter()
            .filter(|e| e.has_door)
            .all(|e| (e.dir.dz != 0) == along_z))
    .then_some(if along_z { 0. } else { FRAC_PI_2 })
}

// A pair of 1.44 m clear routes around the long-distance desk. Join the
// actual door approaches rather than assuming a particular cell origin.
pub fn aisles(b: &SolvedBuilding, yaw: f32) -> Vec<([f32; 2], [f32; 2])> {
    let hub = vec2(b.bounds.cx, b.bounds.cz);
    let axis = vec2(yaw.sin(), yaw.cos());
    let across = -axis.perp();
    let mut paths = Vec::new();
    let mut link = |a: Vec2, c: Vec2| paths.push((a.to_array(), c.to_array()));
    for side in [-1., 1.] {
        let edge = hub + across * 2.91 * side;
        let end = hub + axis * 3.25 * side;
        link(edge - axis * 3.25, edge + axis * 3.25);
        link(end - across * 2.91, end + across * 2.91);
    }
    for e in b.edges.iter().filter(|e| e.has_door) {
        let a = vec2(e.wx, e.wz);
        let n = vec2(e.dir.dx as f32, e.dir.dz as f32);
        let c = a - n * 1.5;
        let mid = hub + axis * (c - hub).dot(axis);
        link(a, c);
        if c.distance(mid) > 0.01 {
            link(c, mid)
        }
        link(mid, hub + n * 3.25);
    }
    paths
}

// Dimensions in the equipment frame, before any placement transform. Use
// separate hulls for the desktop, the raised switchboard and the tape deck.
// This keeps the space over the desk shoulders clear for shots.
pub const PARTS: [([f32; 3], [f32; 3]); 4] = [
    ([0., 0., 0.], [3.62, 0.96, 2.16]),
    ([0., 0.96, 0.12], [3.14, 0.53, 0.57]),
    ([0.51, 0.96, -0.63], [1.75, 1.19, 0.42]),
    ([0., 0.96, 0.18], [0.81, 0.71, 0.72]),
];

fn cut_corners(s: &mut MeshStream, f: Frame, w: f32, d: f32, y: f32, h: f32, col: [f32; 3]) {
    let (x, z) = (w * 0.5, d * 0.5);
    let cut = 0.19;
    let p = [
        [-x + cut, z],
        [x - cut, z],
        [x, z - cut],
        [x, -z + cut],
        [x - cut, -z],
        [-x + cut, -z],
        [-x, -z + cut],
        [-x, z - cut],
    ];
    for i in 0..8 {
        let [a, b] = p[i];
        let [c, e] = p[(i + 1) % 8];
        s.quad(
            f.pt(a, y, b),
            f.pt(c, y, e),
            f.pt(c, y + h, e),
            f.pt(a, y + h, b),
            col,
            82.,
            1.,
            None,
        );
        s.tri(
            f.pt(0., y + h, 0.),
            f.pt(a, y + h, b),
            f.pt(c, y + h, e),
            col,
            82.,
            1.,
            None,
        );
    }
}

pub fn island(s: &mut MeshStream, f: Frame) {
    let [w, h, d] = PARTS[0].1;
    cut_corners(s, f, w - 0.22, d - 0.22, 0., 0.17, INK);
    cut_corners(s, f, w - 0.09, d - 0.09, 0.14, h - 0.29, WINE);
    cut_corners(s, f, w, d, h - 0.15, 0.15, CREAM);
    for side in [-1., 1.] {
        let face = f.local(0., 0., 0., if side > 0. { 0. } else { TAU * 0.5 }, 1.);
        for i in -2..=2 {
            face.box3(
                s,
                i as f32 * 0.6,
                0.166,
                1.04,
                0.577,
                0.615,
                0.018,
                tint(WINE, 1.15),
                82.,
            );
            face.box3(
                s,
                i as f32 * 0.6,
                0.674,
                1.058,
                0.16,
                0.038,
                0.025,
                IRON,
                3.,
            );
        }
        for i in 0..5 {
            face.box3(
                s,
                1.77,
                0.265 + 0.063 * i as f32,
                0.41,
                0.014,
                0.032,
                0.67,
                INK,
                3.,
            );
        }
    }
    // Patch rail. The lit jacks and draped leads sit proud of the bakelite.
    let [x, y, z] = PARTS[1].0;
    let [w, h, d] = PARTS[1].1;
    f.box3(s, x, y, z, w, h, d, INK, 3.);
    for sign in [-1., 1.] {
        let bay = f.local(sign * 0.975, 0., 0.421, 0., 1.);
        bay.box3(s, 0., 0.99, 0., 1.09, 0.48, 0.045, IRON, 3.);
        for i in 0..7 {
            let u = (i as f32 - 3.) * 0.145;
            for j in 0..3 {
                let on = (i * 5 + j * 11) % 7 == 1;
                bay.box3(
                    s,
                    u,
                    1.09 + 0.145 * j as f32,
                    0.035,
                    0.068,
                    0.048,
                    0.032,
                    if on { GOLD } else { INK },
                    if on { 74. } else { 3. },
                );
            }
        }
        for (i, colour) in [GOLD, TEAL, DINER_RED].into_iter().enumerate() {
            let u = (i as f32 - 1.) * 0.29;
            let cable = bay.local(u, 1.38, 0.062, 0., 1.);
            let point = |n: usize| {
                let t = n as f32 / 6.;
                [-0.145 + 0.29 * t, -0.39 * (t * TAU * 0.5).sin() - 0.145 * t]
            };
            for j in 0..6 {
                bar(s, cable, point(j), point(j + 1), 0.027, 0.027, colour)
            }
        }
    }
    // One curved glass terminal with a green pulse trace over the keybed.
    let ([x, y, z], [w, h, d]) = PARTS[3];
    f.box3(s, x, y, z, w, h, d, SLATE, 3.);
    f.box3(s, 0., 1.04, 0.55, 0.76, 0.58, 0.053, INK, 3.);
    f.box3(
        s,
        0.,
        1.116,
        0.578,
        0.618,
        0.432,
        0.028,
        [0.113, 0.668, 0.371],
        74.,
    );
    for i in -7i32..=7 {
        let y = 1.32
            + if i.abs() < 3 {
                0.065 * (i as f32 * 2.6).sin()
            } else {
                0.
            };
        f.box3(
            s,
            i as f32 * 0.038,
            y,
            0.595,
            0.038,
            0.014,
            0.006,
            [0.72, 1., 0.65],
            74.,
        );
    }
    f.box3(s, 0., 0.96, 0.79, 0.88, 0.057, 0.373, INK, 3.);
    for i in -4..=4 {
        for j in 0..3 {
            f.box3(
                s,
                i as f32 * 0.087,
                1.017,
                0.70 + j as f32 * 0.10,
                0.071,
                0.038,
                0.076,
                if i > 1 && j == 2 { DINER_RED } else { PAPER },
                3.,
            );
        }
    }
    // Handset in its cradle and a rotary dial. A sheaf of wet call slips.
    let phone = f.local(1.05, 0.96, 0.77, -0.2, 1.);
    phone.box3(s, 0., 0., 0., 0.49, 0.093, 0.4, INK, 3.);
    phone.cyl(s, 0., 0.093, 0.044, 0.119, 0.016, CREAM, 3., 16, 0.119, 1.);
    for k in 0..10 {
        let a = k as f32 * 0.55;
        phone.cyl(
            s,
            a.cos() * 0.089,
            0.109,
            0.044 + a.sin() * 0.089,
            0.015,
            0.01,
            INK,
            3.,
            5,
            0.015,
            1.,
        );
    }
    phone.box3(s, 0., 0.17, -0.128, 0.586, 0.078, 0.094, TAR, 3.);
    for sign in [-1., 1.] {
        phone.box3(s, sign * 0.251, 0.093, -0.126, 0.14, 0.145, 0.143, INK, 3.);
    }
    for i in 0..4 {
        f.local(
            -1.15,
            0.96 + i as f32 * 0.026,
            0.79,
            0.12 * i as f32 - 0.22,
            1.,
        )
        .box3(
            s,
            0.,
            0.,
            0.,
            0.41,
            0.026,
            0.307,
            if i % 2 == 0 { CHALK } else { PAPER },
            4.,
        );
    }
    let [x, y, z] = PARTS[2].0;
    let [w, h, d] = PARTS[2].1;
    let tape = f.local(x, y, z, 0., 1.);
    tape.box3(s, 0., 0., 0., w, h, d, BRINE, 3.);
    for side in [-1., 1.] {
        let face = tape.local(0., 0., 0., if side > 0. { 0. } else { TAU * 0.5 }, 1.);
        face.box3(s, 0., 0.09, 0.215, 1.64, 1.05, 0.027, SLATE, 3.);
        for sign in [-1., 1.] {
            let r = face.local(0.417 * sign, 0.84, 0.23, 0., 1.);
            disc(s, r, 0.386, 0.079, INK, 82., 24);
            disc(
                s,
                r.local(0., 0., 0.079, 0., 1.),
                0.341,
                0.017,
                IRON,
                82.,
                24,
            );
            for n in 0..3 {
                let a = sign + TAU * n as f32 / 3.;
                disc(
                    s,
                    r.local(0.21 * a.cos(), 0.21 * a.sin(), 0.096, 0., 1.),
                    0.095,
                    0.009,
                    INK,
                    82.,
                    8,
                );
            }
            disc(
                s,
                r.local(0., 0., 0.096, 0., 1.),
                0.047,
                0.047,
                CHALK,
                82.,
                8,
            );
            face.box3(
                s,
                sign * 0.23,
                0.21,
                0.23,
                0.34,
                0.152,
                0.025,
                [1., 0.62, 0.23],
                74.,
            );
            bar(
                s,
                face.local(sign * 0.23, 0.21, 0.25, 0., 1.),
                [0., 0.],
                [-0.066, 0.13],
                0.014,
                0.01,
                INK,
            );
        }
    }
}

// A three-line relay bay. The light pins stay small enough to avoid
// budgeting a dynamic lamp for each individual relay.
pub fn bank(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 2.19, 0.16, 0.36, TAR, 3.);
    for i in -1..=1 {
        let bay = f.local(i as f32 * 0.73, 0., 0., 0., 1.);
        bay.box3(s, 0., 0.16, 0., 0.714, 2.14, 0.34, BRINE, 3.);
        bay.box3(s, 0., 0.2, 0.171, 0.625, 0.47, 0.02, tint(BRINE, 0.73), 3.);
        bay.box3(s, 0., 0.76, 0.172, 0.59, 1.18, 0.023, INK, 3.);
        bay.box3(s, -0.05, 2.01, 0.172, 0.32, 0.082, 0.018, CHALK, 3.);
        for row in 0..4 {
            let y = 0.815 + row as f32 * 0.276;
            bay.box3(s, 0., y, 0.188, 0.523, 0.209, 0.015, SLATE, 3.);
            for k in 0..4 {
                let pin = (i * 11 + row * 7 + k * 3 + 19) % 9;
                let (c, m) = match pin {
                    0 | 2 => (GOLD, 74.),
                    6 => ([0.29, 0.88, 0.62], 74.),
                    _ => (INK, 3.),
                };
                bay.box3(
                    s,
                    (k as f32 - 1.5) * 0.125,
                    y + 0.08,
                    0.215,
                    0.063,
                    0.057,
                    0.044,
                    c,
                    m,
                );
            }
        }
        for j in 0..4 {
            bay.box3(
                s,
                0.,
                0.29 + 0.068 * j as f32,
                0.189,
                0.39,
                0.029,
                0.018,
                INK,
                3.,
            );
        }
    }
    f.box3(s, 0., 2.30, 0., 2.19, 0.067, 0.38, SLATE, 3.);
}

// The sealed windows are high enough for cabinets on the inside. Show
// the same lights on the two faces of the wall, including from the garden.
pub fn wall(s: &mut MeshStream, f: Frame, e: &ExtEdge, height: f32) {
    let inside = f.local(0., 0., -crate::footprint::SHELL, TAU * 0.5, 1.);
    inside.box3(s, 0., FLOOR, 0.01, 3., 1.19, 0.034, BRINE, 3.);
    inside.box3(s, 0., 1.23, 0.026, 3., 0.075, 0.047, IRON, 3.);
    inside.box3(s, 0., FLOOR, 0.035, 3., 0.134, 0.055, SLATE, 3.);
    if e.module == "relay_windows" {
        let h = (height - 2.85).clamp(0.35, 0.88);
        for face in [inside, f] {
            face.box3(s, 0., 2.51, 0.036, 2.46, h, 0.089, INK, 3.);
            for i in -1..=1 {
                let k = (e.gx + e.gz + i).rem_euclid(4);
                face.box3(
                    s,
                    0.777 * i as f32,
                    2.566,
                    0.086,
                    0.724,
                    h - 0.112,
                    0.032,
                    tint([0.36, 0.69, 0.59], 0.68 + 0.09 * k as f32),
                    74.,
                );
            }
            face.box3(s, 0., 2.48, 0.063, 2.57, 0.08, 0.165, SLATE, 3.);
        }
    } else if e.module == "relay_hatch" {
        inside.box3(s, 0., 0.96, 0.049, 1.57, 1.08, 0.095, INK, 3.);
        for i in -7..=7 {
            inside.box3(
                s,
                i as f32 * 0.094,
                1.04,
                0.102,
                0.036,
                0.917,
                0.044,
                IRON,
                3.,
            );
        }
        inside.box3(s, 0., 0.93, 0.10, 1.72, 0.09, 0.183, CHALK, 3.);
        inside.box3(s, 0., 2.34, 0.084, 0.32, 0.48, 0.16, INK, 3.);
        inside.box3(s, 0., 2.417, 0.20, 0.20, 0.315, 0.14, BULB, 74.);
        for y in [2.492, 2.62] {
            inside.box3(s, 0., y, 0.274, 0.273, 0.023, 0.03, IRON, 3.);
        }
        inside.box3(s, 0., 2.78, 0.038, 0.048, height - 2.78, 0.055, IRON, 3.);
    } else {
        for u in [0.98, 1.11] {
            inside.box3(s, u, FLOOR, 0.065, 0.066, height - FLOOR, 0.064, IRON, 3.);
        }
        inside.box3(s, 1.04, 1.50, 0.053, 0.36, 0.42, 0.167, SLATE, 3.);
    }
}

pub fn canopy(s: &mut MeshStream, b: &SolvedBuilding) {
    let Some(p) = b.interior_props.iter().find(|p| p.asset_id == DESK) else {
        return;
    };
    let [x, z] = world_to_local_xf(&b.xform, p.wx, p.wz);
    let f = Frame::new(x, p.y, z, p.angle - b.xform.angle, 1.);
    // The hood projects over the keybed, leaving the two reels in silhouette.
    let light = f.local(0., 2.67, 0.43, 0., 2.);
    for i in [-1., 1.] {
        for j in [-1., 1.] {
            light.box3(
                s,
                i * 1.43,
                0.35,
                j * 0.27,
                0.038,
                b.style.story_height - 3.08,
                0.038,
                IRON,
                3.,
            );
        }
    }
    light.box3(s, 0., 0.36, 0., 3.02, 0.08, 0.71, INK, 3.);
    let corners = |x: f32, y: f32, z: f32| {
        [
            light.pt(-x, y, z),
            light.pt(x, y, z),
            light.pt(x, y, -z),
            light.pt(-x, y, -z),
        ]
    };
    let bot = corners(1.86, 0., 0.64);
    let top = corners(1.51, 0.36, 0.355);
    for i in 0..4 {
        let j = (i + 1) % 4;
        s.quad(bot[i], bot[j], top[j], top[i], COPPER, 3., 2., None);
    }
    light.box3(s, 0., -0.035, 0., 3.74, 0.06, 1.30, INK, 3.);
    light.box3(
        s,
        0.,
        -0.056,
        0.,
        3.51,
        0.024,
        1.13,
        [0.96, 0.46, 0.151],
        83.,
    );
    // Steel lip and two seams in the suspended amber diffuser.
    for u in [-0.6, 0.6] {
        light.box3(s, u, -0.067, 0., 0.024, 0.027, 1.16, SLATE, 3.);
    }
    // The floor stripe follows the chamfered corners of the console.
    let stripe = |r: f32| {
        let (w, d, c) = (2.16 + r, 1.55 + r, 0.46 + 0.58 * r);
        [
            [-w + c, d],
            [w - c, d],
            [w, d - c],
            [w, -d + c],
            [w - c, -d],
            [-w + c, -d],
            [-w, -d + c],
            [-w, d - c],
        ]
        .map(|[a, b]| f.pt(a, 0.006, b))
    };
    let (inner, outer) = (stripe(0.), stripe(0.115));
    for i in 0..8 {
        let j = (i + 1) % 8;
        s.quad(
            outer[i],
            outer[j],
            inner[j],
            inner[i],
            [0.96, 0.673, 0.165],
            13.,
            1.,
            None,
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{assets::AssetLibrary, examples::Plan, model::Scene};

    #[test]
    fn desk_clearance_and_recording_survive_rotation() {
        let path = std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("assets/asset-pack.bin");
        let assets = AssetLibrary::load_from_bin(&path).unwrap();
        for id in [DESK, BAY] {
            let m = assets.get("review", id).unwrap();
            assert!(m.verts.iter().all(|v| v.is_finite()));
            assert!((m.center[1] - m.bounds[1] * 0.5).abs() < 0.01);
            assert!(m.bounds[1] < 2.5);
        }
        for (n, yaw) in [(9, FRAC_PI_2), (10, 0.)] {
            let mut p = Plan(Scene {
                name: "exchange-test".into(),
                seed: 1986,
                ..Default::default()
            });
            p.shop(
                "relay_hall",
                [13., -36.],
                [3, n, 1],
                yaw,
                "MERIDIAN",
                "mint",
            );
            let solved = crate::wfc_solver::solve_scene(&p.0);
            let b = &solved.buildings[0];
            let access = crate::circulation::check(&p.0, b);
            assert!(access.blocked.is_empty(), "{:?}", access.blocked);
            let count = |id: &str| b.interior_props.iter().filter(|q| q.asset_id == id).count();
            assert_eq!(count(DESK), 1);
            assert!(count(BAY) >= 3);
            assert_eq!(count("Files"), 1);
            assert!(b
                .interior_props
                .iter()
                .any(|p| p.is_loot && p.asset_id == "Files"));
            assert_eq!(count("sofa") + count("lobby-fig"), 0);
        }
    }
}
