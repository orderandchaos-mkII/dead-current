//! Small, shallow fixtures from the four interior studies. Use only a
//! continuous section of backing wall with space to stand in front of it.
use super::{Frame, MeshStream};
use crate::catalogue::palette::*;
use crate::footprint::{Rect, SHELL};
use crate::landmarks::{bar, controls as panel, disc, duct};
use crate::wfc_solver::{world_to_local_xf, SolvedBuilding};
use glam::vec2;
use std::f32::consts::{PI, TAU};

pub(crate) fn mount(b: &SolvedBuilding) -> Option<Frame> {
    let mut best = None;
    let mut score = 0.;
    let mut inspect = |x: f32, z: f32, yaw: f32, thickness: f32| {
        let f = Frame::new(x, 1.56, z, yaw, 1.).local(0., 0., thickness, 0., 1.);
        let [cx, _, cz] = f.pt(0., 0., 0.55);
        let station = Rect::new(vec2(cx, cz), yaw, vec2(1.08, 0.55));
        if b.stairs.is_some_and(|r| r.separation(station) < 0.25) {
            return;
        }
        let mut clearance = 5.0f32;
        for p in &b.interior_props {
            if p.y > 2.4 {
                continue;
            }
            let [px, pz] = world_to_local_xf(&b.xform, p.wx, p.wz);
            let r = Rect::new(
                vec2(px, pz),
                p.angle - b.xform.angle,
                vec2(p.bounds[0], p.bounds[2]) * 0.5 * p.scale,
            );
            clearance = clearance.min(station.separation(r));
        }
        if clearance < 0.04 {
            return;
        }
        // Prefer a panel visible from an entrance.
        let approach = b
            .edges
            .iter()
            .filter(|e| e.has_door)
            .map(|e| {
                let v = station.to_local(vec2(e.wx, e.wz));
                v.y / (0.9 + v.x.abs()) / (1. + v.length() * 0.15)
            })
            .fold(0.0f32, f32::max);
        let rank = clearance.min(1.) + approach;
        if rank > score {
            score = rank;
            best = Some(f);
        }
    };
    for e in &b.edges {
        let ticket_window = b.spec.landmark == Some("weighbridge") && e.module == "wall_window";
        if !e.has_door && (ticket_window || matches!(e.module, "factory_window" | "blank_service" | "party_wall")) {
            inspect(e.wx, e.wz, (e.dir.dx as f32).atan2(e.dir.dz as f32) + PI, SHELL);
        }
    }
    for p in b.partitions.iter().filter(|p| !p.has_door) {
        for turn in [0., PI] {
            inspect(p.wx, p.wz, (p.dir.dx as f32).atan2(p.dir.dz as f32) + turn, 0.09);
        }
    }
    best
}

// Maximum projection into the room is less than the player's radius.
// No new furniture, pickups or interaction prompts are introduced.
type Paint = [f32; 3];
const ORANGE: Paint = [0.98, 0.30, 0.049];
const BRASS: Paint = [0.79, 0.45, 0.13];
fn face(f: Frame, x: f32, y: f32, z: f32) -> Frame {
    f.local(x, y, z, 0., 1.)
}
fn radial(r: f32, a: f32) -> [f32; 2] {
    [r * a.cos(), r * a.sin()]
}
fn rim(s: &mut MeshStream, f: Frame, r: f32, w: f32, colours: &[Paint]) {
    for i in 0..24 {
        let a = i as f32 * TAU / 24.;
        let b = (i + 1) as f32 * TAU / 24.;
        bar(
            s,
            f,
            radial(r, a),
            radial(r, b),
            w,
            0.064,
            colours[i / 3 % colours.len()],
        );
    }
}
fn dial(s: &mut MeshStream, f: Frame, angle: f32) {
    disc(s, f, 0.42, 0.054, CREAM, 3., 24);
    disc(s, face(f, 0., 0., 0.054), 0.36, 0.021, INK, 3., 24);
    let glass = face(f, 0., 0., 0.08);
    for i in 0..19 {
        let a = PI * (i as f32 / 13. - 0.19);
        bar(
            s,
            glass,
            radial(if i % 3 == 0 { 0.24 } else { 0.29 }, a),
            radial(0.34, a),
            0.018,
            0.013,
            CHALK,
        );
    }
    bar(s, glass, [0., 0.], radial(0.29, angle), 0.034, 0.045, GOLD);
    disc(s, glass, 0.069, 0.047, BRASS, 3., 8);
}

// Choose a genuine strip of floor for each machine. Test the whole
// envelope and its service aisle in building coordinates. Re-evaluate
// after a Studio edit, since the partitions, loot and stair can all move.
pub(crate) fn fit_station(b: &mut SolvedBuilding, scene: &crate::model::Scene) {
    let Some(key) = b.spec.landmark.or(b.site) else { return };
    let (length, depth) = match key {
        "saw_mill" => (3.84, 1.03),
        "weighbridge" => (2.52, 0.78),
        _ => {
            let Some([w, d, _]) = super::production::bench(key) else {
                return;
            };
            (w, d)
        }
    };
    let office = key == "weighbridge";
    let mut clear = Vec::new();
    for e in &b.edges {
        let n = vec2(e.dir.dx as f32, e.dir.dz as f32);
        let entry = e.has_door || e.module == "roller_shutter" || e.has_stairs;
        let d = if entry { 1.04 } else { SHELL * 0.5 };
        clear.push((Rect::aligned(vec2(e.wx, e.wz) - n * d, n, vec2(1.50, d)), 0.02));
    }
    for e in &b.partitions {
        let n = vec2(e.dir.dx as f32, e.dir.dz as f32);
        clear.push((
            Rect::aligned(vec2(e.wx, e.wz), n, vec2(1.50, if e.has_door { 1.34 } else { 0.09 })),
            0.28,
        ));
    }
    if let Some(stairs) = b.stairs {
        clear.push((stairs, 0.80));
    }
    for p in &scene.props {
        if p.y > 2.65 + crate::footprint::FLOOR {
            continue;
        }
        let [x, z] = world_to_local_xf(&b.xform, p.x, p.z);
        let r = crate::assets::size(&p.source, &p.asset_id, p.bounds).rect(vec2(x, z), p.angle - b.xform.angle, p.scale);
        clear.push((r, 0.32));
    }
    let clearances: Vec<_> = b
        .aisle_segments
        .iter()
        .map(|(a, c)| {
            let p = |q: &[f32; 2]| glam::Vec2::from_array(world_to_local_xf(&b.xform, q[0], q[1]));
            crate::footprint::Line::new(p(a), p(c)).rect(0.545)
        })
        .collect();
    let mut candidates = Vec::new();
    for e in &b.edges {
        if e.has_door || e.module == "roller_shutter" || e.has_stairs {
            continue;
        }
        if office && (e.module != "shopfront_window" || e.dir.name != b.street_dir.name) {
            continue;
        }
        let face = -vec2(e.dir.dx as f32, e.dir.dz as f32);
        let half = vec2(length, depth) * 0.5;
        for shift in [0., -0.15, 0.15, -0.75, 0.75, -1.5, 1.5, -2.25, 2.25] {
            if office && f32::abs(shift) > 0.16 {
                continue;
            }
            for offset in [0.115, 2.34, 3.24, 1.25, 1.65, 4.34, 5.33, 6.5] {
                if (office || key == "tr_b_26") && offset > 0.2 {
                    continue;
                }
                let centre = vec2(e.wx, e.wz) + face * (SHELL + half.y + offset) + face.perp() * shift;
                let area = Rect::aligned(centre, face, half);
                let on_route = clearances.iter().any(|r| r.overlaps(area, 0.07));
                let supported = area.corners().iter().all(|q| {
                    b.cells.iter().any(|c| {
                        (c.gx as f32 * 3. + 1.5 - q.x).abs() <= 1.501 && (c.gz as f32 * 3. + 1.5 - q.y).abs() <= 1.501
                    })
                });
                if !supported {
                    continue;
                }
                let aisle = Rect::aligned(centre + face * (half.y + 0.62), face, vec2(half.x - 0.11, 0.59));
                if clear
                    .iter()
                    .any(|(r, pad)| area.overlaps(*r, *pad) || aisle.overlaps(*r, 0.))
                {
                    continue;
                }
                // Allow circulation around both sides of a freestanding frame.
                if offset > 1. && clear.iter().any(|(r, _)| area.overlaps(*r, 1.04)) {
                    continue;
                }
                let wall_case = matches!(key, "SWITCH" | "HI FI" | "COLD 7" | "NORTH ICE");
                let viewing = Rect::aligned(centre + face * (half.y + 1.648), face, vec2(half.x + 0.412, 1.61));
                let open = clear.iter().all(|(r, _)| !viewing.overlaps(*r, 0.));
                let obscures = offset < 0.2
                    && !office
                    && b.edges.iter().any(|e| {
                        let d = area.to_local(vec2(e.wx, e.wz));
                        e.module.contains("window") && d.y < 0. && d.y.abs() < half.y + 0.55 && d.x.abs() < half.x + 0.855
                    });
                let score = if open { 7. } else { 0. } - if obscures { 6. } else { 0. }
                    + if (offset > 1.) != wall_case { 2. } else { 0. }
                    - shift.abs() * 0.07
                    + b.edges
                        .iter()
                        .filter(|e| e.has_door || e.module == "roller_shutter")
                        .map(|d| {
                            let v = area.to_local(vec2(d.wx, d.wz));
                            v.y / (1. + v.x.abs()) / (1. + v.length() * 0.17)
                        })
                        .fold(0f32, f32::max);
                candidates.push((score - if on_route { 4. } else { 0. }, area));
            }
        }
    }
    // Prefer the original aisle, then try alternate routes around an
    // island. Only accept a fit after checking doors and work faces.
    candidates.sort_by(|a, b| b.0.total_cmp(&a.0));
    for (_, area) in candidates {
        b.workstation = Some(area);
        if crate::circulation::check(scene, b).blocked.is_empty() {
            return;
        }
    }
    b.workstation = None;
}

pub(crate) fn solids(b: &SolvedBuilding, mut emit: impl FnMut(Rect, f32, f32)) {
    super::meridian::solids(b, &mut emit);
    use crate::footprint::FLOOR;
    for row in spinning_floor(b) {
        let y = b.style.story_height;
        emit(row, y, 1.36);
        let drive = Rect::aligned(row.c - row.side * 3.206, row.front, vec2(0.31, 0.464));
        emit(drive, y + 1.36, 0.51);
        emit(
            Rect::aligned(row.c, row.front, vec2(row.half.x, 0.217)),
            y + 1.84,
            0.516,
        );
    }
    let Some(r) = b.workstation else { return };
    let part = |x: f32, w: f32| Rect::aligned(r.c + r.side * x, r.front, vec2(w * 0.5, r.half.y));
    match b.spec.landmark {
        Some("weighbridge") => {
            emit(r, FLOOR, 0.85);
            emit(part(-0.56, 1.12), 0.91, 0.901);
            emit(part(0.264, 0.502), 0.91, 0.58);
        }
        Some("saw_mill") => {
            emit(r, FLOOR, 0.92);
            emit(part(0.265, 0.77), FLOOR + 0.92, 0.76);
            emit(
                Rect::aligned(r.c - r.side * 0.441 + r.front * 0.326, r.front, vec2(0.253, 0.178)),
                FLOOR + 0.92,
                0.746,
            );
            emit(
                Rect::aligned(r.c + r.side * 0.265, r.front, vec2(0.147, 0.147)),
                FLOOR + 1.68,
                b.style.story_height - 2.93,
            );
        }
        _ => super::production::solids(b.site.unwrap(), r, emit),
    }
}

fn tickets(s: &mut MeshStream, f: Frame) {
    use crate::landmarks::controls as ctl;
    let metal = SLATE;
    for x in [-1.102, 1.102] {
        f.box3(s, x, 0., 0., 0.173, 0.768, 0.687, metal, 3.);
        f.box3(s, x, 0., 0., 0.259, 0.078, 0.749, TAR, 3.);
    }
    f.box3(s, 0., 0.051, -0.272, 2.28, 0.69, 0.104, metal, 3.);
    f.box3(s, 0., 0.726, 0., 2.51, 0.094, 0.771, ZINC, 3.);
    f.box3(s, 0., 0.739, 0.384, 2.493, 0.038, 0.019, BRINE, 3.);
    // The operator can see along the weigh lane over the ticket printer.
    let p = face(f, -0.56, 0.823, -0.362);
    ctl::case(s, face(p, 0., 0.475, 0.), 1.119, 0.921, 0.522, ctl::SHELL);
    ctl::crt(
        s,
        face(p, -0.037, 0.553, 0.522),
        0.894,
        0.632,
        ctl::Image::Axles,
        ctl::PHOSPHOR,
    );
    ctl::grille(s, face(p, 0.273, 0.144, 0.526), 0.405, 0.088, 4, IRON);
    for (i, c) in [MINT, TEAL, ORANGE].into_iter().enumerate() {
        p.box3(
            s,
            -0.382 + i as f32 * 0.132,
            0.114,
            0.544,
            0.079,
            0.048,
            0.049,
            c,
            if i == 0 { 74. } else { 3. },
        );
    }
    p.box3(s, -0.014, 0., 0.612, 1.097, 0.081, 0.239, SLATE, 3.);
    for y in 0..4 {
        for x in 0..14 {
            let c = if x == 0 || x >= 12 {
                ctl::ORANGE
            } else if y == 3 {
                CHALK
            } else {
                TEAL
            };
            p.box3(
                s,
                x as f32 * 0.071 - 0.482,
                0.079,
                0.557 + y as f32 * 0.048,
                0.062,
                0.028,
                0.04,
                c,
                3.,
            );
        }
    }
    let printer = face(f, 0.266, 0.824, -0.356);
    ctl::case(s, face(printer, 0., 0.307, 0.), 0.498, 0.595, 0.449, ctl::SHELL);
    ctl::reader(s, face(printer, 0., 0.363, 0.451), 0.414, ctl::LASER);
    // Continuous fanfold stock. The two perforated edges turn down to the tray.
    for i in 0..3 {
        let pt = |x, j: usize| printer.pt(x, [0.35, 0.31, 0.133, 0.047][j], [0.59, 0.647, 0.665, 0.77][j]);
        s.quad(
            pt(-0.136, i + 1),
            pt(0.136, i + 1),
            pt(0.136, i),
            pt(-0.136, i),
            CREAM,
            13.,
            1.,
            None,
        );
    }
    for i in 0..5 {
        printer.box3(
            s,
            -0.031,
            0.136 + i as f32 * 0.036,
            0.672 - i as f32 * 0.0035,
            0.143,
            0.009,
            0.005,
            IRON,
            3.,
        );
    }
    let stop = face(f, 0.893, 0.829, 0.104);
    stop.box3(s, 0., 0., 0., 0.332, 0.073, 0.30, ORANGE, 3.);
    stop.cyl(s, 0., 0.074, 0., 0.082, 0.072, TAR, 3., 10, 0.062, 1.);
    stop.cyl(s, 0., 0.141, 0., 0.105, 0.045, DINER_RED, 3., 12, 0.105, 1.);
    let tray = face(f, 0.879, 0.824, -0.259);
    tray.box3(s, 0., 0., 0., 0.409, 0.106, 0.16, BRINE, 3.);
    for i in 0..5 {
        let t = face(tray, 0.018 * (i % 2) as f32, 0.066, -0.066 + 0.028 * i as f32);
        t.box3(
            s,
            0.,
            0.,
            0.,
            0.31,
            0.266 - 0.022 * i as f32,
            0.014,
            if i % 2 == 1 { CREAM } else { CHALK },
            13.,
        );
    }
    // Three-line lamp under the top of the window reveal.
    f.box3(s, 0., 2.41, -0.203, 1.93, 0.095, 0.367, TAR, 3.);
    f.box3(s, 0., 2.38, -0.203, 1.726, 0.041, 0.255, GOLD, 74.);
}

fn tide_recorder(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., -0.59, 0.053, 2.16, 1.18, 0.107, CREAM, 3.);
    f.box3(s, 0.46, -0.52, 0.11, 1.18, 1.04, 0.069, IRON, 3.);
    dial(s, face(f, -0.61, 0.09, 0.109), 0.83);
    disc(s, face(f, -0.85, -0.406, 0.11), 0.106, 0.07, BRASS, 3., 12);
    disc(s, face(f, -0.85, -0.406, 0.18), 0.065, 0.025, MINT, 74., 12);
    for y in [-0.46, 0.39] {
        f.box3(s, 0.42, y, 0.161, 0.99, 0.075, 0.11, BRASS, 3.);
    }
    let paper = face(f, 0.42, 0., 0.16);
    paper.box3(s, 0., -0.39, 0., 0.94, 0.78, 0.041, CHALK, 13.);
    for k in -4i32..=4 {
        let q = k as f32 * 0.096;
        paper.box3(s, q, -0.388, 0.022, 0.006, 0.776, 0.005, TEAL, 3.);
        if k.abs() < 4 {
            paper.box3(s, 0., q, 0.022, 0.935, 0.006, 0.005, TEAL, 3.);
        }
    }
    let ink = face(paper, 0., 0., 0.032);
    let trace = |k: i32| [-0.466 + k as f32 * 0.034, -0.17 * (k as f32 * PI / 6.).sin()];
    for k in 0..24 {
        bar(s, ink, trace(k), trace(k + 1), 0.017, 0.012, DINER_RED);
    }
    bar(
        s,
        face(paper, 0., 0., 0.053),
        trace(24),
        [0.55, 0.09],
        0.039,
        0.025,
        OXIDE,
    );
    disc(s, face(paper, 0.55, 0.09, 0.042), 0.056, 0.042, BRASS, 3., 8);
}

// Shallow chassis for the wall-mounted electronics. An installation
// stops before the player collision radius, including connectors.
fn bezel(s: &mut MeshStream, f: Frame, label: &str, col: Paint) {
    panel::case(s, f, 2.138, 1.554, 0.049, IRON);
    f.box3(s, 0., 0.504, 0.081, 2.01, 0.231, 0.088, TAR, 3.);
    super::sign_letters(s, face(f, -0.361, 0., 0.), label, 0.622, 0.132, col, 1.115);
    panel::grille(s, face(f, 0.589, 0.624, 0.115), 0.636, 0.177, 4, ZINC);
    for side in [-1., 1.] {
        f.box3(s, side * 1.027, -0.517, 0.063, 0.041, 0.932, 0.047, col, 74.);
    }
}

fn scope(s: &mut MeshStream, f: Frame) {
    bezel(s, f, "RELAY 09", panel::PHOSPHOR);
    panel::case(s, face(f, -0.531, 0., 0.048), 0.878, 0.835, 0.076, SLATE);
    panel::crt(
        s,
        face(f, -0.535, 0.064, 0.126),
        0.808,
        0.598,
        panel::Image::Wave,
        panel::PHOSPHOR,
    );
    for i in 0..4 {
        let p = face(f, -0.806 + 0.18 * i as f32, -0.304, 0.128);
        disc(s, p, 0.073, 0.061, TAR, 3., 12);
        p.box3(s, 0., 0.016, 0.066, 0.016, 0.041, 0.009, CREAM, 3.);
    }
    for i in 0..6 {
        for j in -1..=1 {
            let port = face(f, -0.01 + i as f32 * 0.18, j as f32 * 0.21, 0.069);
            disc(s, port, 0.068, 0.056, BRASS, 3., 8);
            disc(s, face(port, 0., 0., 0.056), 0.042, 0.012, INK, 3., 8);
        }
    }
    for (j, (x, y, n)) in [(-0.01, 0.21, 3), (0.35, 0., 3), (0.71, 0.21, 1)]
        .into_iter()
        .enumerate()
    {
        let cord = [ORANGE, TEAL, CREAM][j];
        for i in [x, x + 0.18 * n as f32] {
            disc(s, face(f, i, y, 0.135), 0.047, 0.064, cord, 3., 8);
        }
        let points: Vec<_> = (0..=12)
            .map(|i| {
                let u = i as f32 / 12.;
                let slack = (PI * u).sin();
                f.pt(
                    x + u * 0.18 * n as f32,
                    y - (0.4 + 0.06 * j as f32) * slack,
                    0.181 + 0.047 * slack,
                )
            })
            .collect();
        duct(s, &points, 0.013, cord);
    }
    for n in 0..8 {
        f.box3(
            s,
            -0.877 + 0.112 * n as f32,
            -0.646,
            0.075,
            0.063,
            0.054,
            0.068,
            if n < 6 { panel::PHOSPHOR } else { SLATE },
            if n < 6 { 74. } else { 3. },
        );
    }
}

fn valve(s: &mut MeshStream, f: Frame, pump: bool) {
    let trim = if pump { panel::CYAN } else { ORANGE };
    let title = if pump { "PUMP 02" } else { "SLUICE" };
    // The handwheel drives a shaft through the back of a geared
    // actuator. The hydraulic returns loop into the plate below.
    panel::case(
        s,
        face(f, 0., -0.011, 0.),
        2.151,
        1.725,
        0.061,
        if pump { BRINE } else { OXIDE },
    );
    let unit = face(f, -0.373, -0.025, 0.056);
    panel::case(s, unit, 1.192, 1.024, 0.056, SLATE);
    disc(s, face(unit, 0., 0., 0.058), 0.289, 0.031, IRON, 3., 14);
    for side in [-1., 1.] {
        let p = face(unit, 0.411 * side, -0.481, 0.);
        duct(
            s,
            &[
                p.pt(0., 0.043, 0.067),
                p.pt(0., -0.141, 0.067),
                p.pt(0., -0.217, 0.038),
                p.pt(0., -0.217, -0.048),
            ],
            0.057,
            ZINC,
        );
        p.cyl(s, 0., -0.071, 0.067, 0.076, 0.073, BRASS, 3., 9, 0.076, 1.);
    }
    let wheel = face(unit, 0., 0., 0.145);
    for i in 0..6 {
        bar(
            s,
            wheel,
            [0., 0.],
            radial(0.415, i as f32 * TAU / 6.),
            0.052,
            0.045,
            DINER_RED,
        );
    }
    rim(s, wheel, 0.415, 0.094, &[DINER_RED]);
    disc(s, face(wheel, 0., 0., -0.085), 0.102, 0.123, BRASS, 3., 12);
    let panel = face(f, 0.594, 0., 0.056);
    panel::case(s, panel, 0.792, 1.427, 0.064, IRON);
    panel::crt(
        s,
        face(panel, 0., 0.352, 0.067),
        0.683,
        0.462,
        if pump { panel::Image::Levels } else { panel::Image::Wave },
        trim,
    );
    for side in [-1., 1.] {
        let p = face(panel, side * 0.163, -0.094, 0.062);
        disc(s, p, 0.122, 0.03, INK, 3., 14);
        disc(
            s,
            face(p, 0., 0., 0.036),
            0.089,
            0.038,
            if side > 0. { panel::PHOSPHOR } else { DINER_RED },
            if side > 0. { 74. } else { 3. },
            14,
        );
    }
    panel::grille(s, face(panel, 0., -0.465, 0.091), 0.628, 0.227, 5, SLATE);
    unit.box3(s, 0., 0.576, 0.022, 1.078, 0.227, 0.091, TAR, 3.);
    super::sign_letters(s, unit, title, 0.695, 0.077, trim, 0.972);
}

fn levels(s: &mut MeshStream, f: Frame) {
    panel::case(s, f, 2.15, 1.637, 0.048, IRON);
    panel::case(s, face(f, -0.21, 0.01, 0.032), 1.53, 1.16, 0.07, SLATE);
    f.box3(s, 0., 0.588, 0.084, 1.906, 0.183, 0.084, TAR, 3.);
    super::sign_letters(s, f, "SUMP LEVEL", 0.677, 0.136, panel::CYAN, 1.187);
    panel::grille(s, face(f, -0.202, -0.666, 0.073), 1.402, 0.12, 3, ZINC);
    for (i, amount) in [0.86, 0.63, 0.49, 0.31, 0.55].into_iter().enumerate() {
        let x = -0.79 + i as f32 * 0.29;
        f.box3(s, x, -0.43, 0.11, 0.19, 0.93, 0.056, INK, 3.);
        f.box3(s, x, -0.41, 0.153, 0.14, amount, 0.035, [0.86, 0.32, 0.10], 74.);
        for y in [0.46, -0.43] {
            f.box3(s, x, y, 0.14, 0.227, 0.05, 0.072, BRASS, 3.);
        }
    }
    disc(s, face(f, 0.82, 0.28, 0.02), 0.22, 0.14, BRASS, 3., 14);
    bar(
        s,
        face(f, 0., 0., 0.129),
        [0.68, 0.05],
        [0.81, -0.39],
        0.044,
        0.04,
        SLATE,
    );
    f.box3(s, 0.81, -0.51, 0.13, 0.12, 0.24, 0.116, OXIDE, 3.);
}

fn life_rings(s: &mut MeshStream, f: Frame) {
    panel::case(s, f, 2.16, 1.438, 0.047, SLATE);
    f.box3(s, 0., 0.587, 0.067, 2.134, 0.216, 0.087, BRINE, 3.);
    super::sign_letters(s, f, "RESCUE", 0.692, 0.117, CREAM, 1.161);
    for y in [-0.22, 0.12, 0.48] {
        f.box3(s, 0., y, 0.047, 2.16, 0.092, 0.10, ZINC, 3.);
    }
    for (x, col) in [(-0.36, ORANGE), (0.54, BRASS)] {
        // Sweep a closed oval section so the reflective bands share their edges.
        const SECTIONS: usize = 32;
        const SIDES: usize = 8;
        let section = |i: usize| {
            let angle = (i % SECTIONS) as f32 * TAU / SECTIONS as f32;
            std::array::from_fn::<_, SIDES, _>(|j| {
                let (sin, cos) = (j as f32 * TAU / SIDES as f32).sin_cos();
                let [dx, y] = radial(0.34 + 0.08 * cos, angle);
                f.pt(x + dx, y, 0.16 + 0.064 * sin)
            })
        };
        let mut a = section(0);
        for i in 0..SECTIONS {
            let b = section(i + 1);
            let paint = if matches!(i % 8, 3 | 4) { CREAM } else { col };
            for j in 0..SIDES {
                let k = (j + 1) % SIDES;
                s.quad(a[j], b[j], b[k], a[k], paint, 3., 1., None);
            }
            a = b;
        }
        f.box3(s, x, 0.31, 0.12, 0.08, 0.22, 0.24, IRON, 3.);
    }
    bar(
        s,
        face(f, 0., 0., 0.12),
        [-1.08, -0.72],
        [-0.84, 0.71],
        0.058,
        0.045,
        BRASS,
    );
}

// Names have worn off. Only the strip recorder still answers.
fn playback(s: &mut MeshStream, f: Frame) {
    panel::case(s, f, 2.195, 1.701, 0.066, IRON);
    panel::case(s, face(f, 0., 0.301, 0.054), 2.027, 0.808, 0.079, panel::SHELL);
    let display = face(f, 0., 0.296, 0.144);
    display.box3(s, 0., -0.337, 0., 1.87, 0.67, 0.035, INK, 3.);
    super::meridian::playback(s, face(display, 0., 0., 0.026), 1.852, 0.767, 3);
    for x in [-0.381, 0.381] {
        let p = face(f, x, -0.415, 0.072);
        disc(s, p, 0.304, 0.061, SLATE, 3., 20);
        disc(s, face(p, 0., 0., 0.063), 0.247, 0.019, ZINC, 3., 20);
        for i in 0..3 {
            let angle = i as f32 * TAU / 3. + x;
            disc(
                s,
                face(p, 0.151 * angle.sin(), 0.151 * angle.cos(), 0.083),
                0.073,
                0.018,
                INK,
                3.,
                8,
            );
        }
        disc(s, face(p, 0., 0., 0.088), 0.054, 0.02, BRASS, 3., 8);
        panel::grille(s, face(f, x * 2.344, -0.383, 0.073), 0.277, 0.602, 9, ZINC);
    }
    panel::reader(s, face(f, 0., -0.714, 0.079), 0.385, panel::PHOSPHOR);
    super::sign_letters(s, f, "LAST VOICE", 0.783, 0.072, panel::PHOSPHOR, 0.837);
}

fn hatches(s: &mut MeshStream, f: Frame) {
    panel::case(s, f, 2.143, 1.591, 0.047, IRON);
    f.box3(s, 0., 0.61, 0.068, 1.977, 0.142, 0.109, TEAL, 3.);
    for (i, x) in [-0.69, 0., 0.69].into_iter().enumerate() {
        f.box3(s, x, -0.62, 0.041, 0.654, 1.18, 0.102, BRINE, 3.);
        panel::case(s, face(f, x, -0.034, 0.095), 0.56, 1.084, 0.047, panel::SHELL);
        f.box3(s, x, 0.134, 0.152, 0.431, 0.271, 0.044, INK, 3.);
        super::sign_letters(
            s,
            face(f, x, 0., 0.),
            ["01", "02", "03"][i],
            0.27,
            0.176,
            panel::CYAN,
            0.363,
        );
        panel::grille(s, face(f, x, -0.456, 0.171), 0.387, 0.112, 3, SLATE);
        for y in [-0.37, 0.19] {
            f.box3(s, x + 0.246, y, 0.16, 0.05, 0.141, 0.048, ZINC, 3.);
        }
        f.box3(s, x - 0.26, -0.36, 0.145, 0.073, 0.31, 0.06, OXIDE, 3.);
        f.box3(s, x - 0.133, -0.21, 0.17, 0.33, 0.069, 0.072, DINER_RED, 3.);
    }
}

fn keys(s: &mut MeshStream, f: Frame) {
    panel::case(s, face(f, 0., 0.067, 0.), 2.136, 1.609, 0.052, ZINC);
    panel::case(s, face(f, 0., 0.714, 0.042), 1.894, 0.248, 0.076, INK);
    super::sign_letters(s, f, "VACANCY", 0.721, 0.122, ROSE, 1.232);
    panel::case(s, face(f, 0., -0.023, 0.046), 2.032, 1.174, 0.026, INK);
    for room in 1..=10 {
        let x = ((room - 1) % 5) as f32 * 0.39 - 0.78;
        let y = if room <= 5 { 0.255 } else { -0.279 };
        let p = face(f, x, y, 0.068);
        panel::case(s, p, 0.363, 0.483, 0.051, SLATE);
        let label = face(p, -0.056, 0., 0.);
        super::sign_letters(s, label, &format!("{room:02}"), 0.128, 0.055, panel::SHELL, 0.648);
        let light = if room == 3 { ROSE } else { panel::CYAN };
        p.box3(s, 0.098, 0.11, 0.054, 0.073, 0.034, 0.012, light, 74.);
        panel::case(s, face(p, 0., -0.021, 0.048), 0.302, 0.107, 0.031, ZINC);
        p.box3(s, 0., -0.044, 0.079, 0.256, 0.045, 0.012, INK, 3.);
        if room == 3 {
            // The magnetic stripe follows the card down and out of the slot.
            let card = |x, t: f32, offset: f32| p.pt(x, -0.02 - 0.153 * t, 0.083 + 0.082 * t + offset);
            for (top, bottom, offset, col) in [(0., 1., 0., panel::SHELL), (0.48, 0.72, 0.002, INK)] {
                s.quad(
                    card(-0.108, bottom, offset),
                    card(0.108, bottom, offset),
                    card(0.108, top, offset),
                    card(-0.108, top, offset),
                    col,
                    3.,
                    1.,
                    None,
                );
            }
        }
    }
}

// Trade fixtures use the four-panel study in trade-inside.png. They
// share the same mounting envelope as the valve and recorder.
// A 156-spindle frame from the period floor-space table, nominal
// 3 1/4 inch gauge with 78 positions on each side. Three parallel banks
// on the spinning floor give the operators cross aisles at both ends.
const FRAME_HALF: f32 = 3.537;
const GAUGE: f32 = 0.08255;

pub(crate) fn spinning_floor(b: &SolvedBuilding) -> Vec<Rect> {
    if b.spec.landmark != Some("spindle_works") || b.stairs.is_none() {
        return vec![];
    }
    let mut obstacles = Vec::new();
    // Fit the three long frames before giving spare space to furniture.
    let stair = b.stairs.unwrap();
    obstacles.push(stair);
    obstacles.push(Rect::aligned(stair.c - stair.front * 3., stair.front, vec2(1.5, 1.5)));
    let mut rows = Vec::new();
    let centre = vec2(b.bounds.cx, b.bounds.cz);
    let yaw = if b.bounds.d > b.bounds.w { PI / 2. } else { 0. };
    let half = vec2(FRAME_HALF, 0.495);
    let mid = Rect::new(centre, yaw, half);
    // Stagger the machine line off the centre of the three-metre bays.
    // Each bay then has a walkable strip next to the frame.
    for row in [0.212, -3.19, 3.39] {
        for shift in [0., 1.5, -1.5, 3., -3.] {
            let r = Rect::new(centre + row * mid.front + shift * mid.side, yaw, half);
            if obstacles.iter().any(|v| v.overlaps(r, 1.4)) {
                continue;
            }
            // Studio can downsize or cut back a storey. Never span a
            // step in the floor plate, a stair lobby or an outer wall.
            let supported = (-5..=5).all(|j| {
                [-1., 1.].iter().all(|k| {
                    let a = r.c + r.side * (0.99 * j as f32) + r.front * k * 1.94;
                    b.cells.iter().any(|c| {
                        c.floors > 1
                            && (c.gx as f32 * 3. + 1.5 - a.x).abs() <= 1.501
                            && (c.gz as f32 * 3. + 1.5 - a.y).abs() <= 1.501
                    })
                })
            });
            if supported {
                rows.push(r);
                break;
            }
        }
    }
    rows
}

fn spinning_frame(s: &mut MeshStream, f: Frame, bank: usize) {
    // Traffic paint marks the travelling inspection head's envelope.
    for side in [-1., 1.] {
        f.box3(s, 0., 0.006, side * 0.784, 7.484, 0.006, 0.068, OCHRE, 13.);
        for end in [-1., 1.] {
            f.box3(s, end * 3.724, 0.006, side * 0.618, 0.057, 0.006, 0.362, OCHRE, 13.);
        }
        for j in -2..=2 {
            f.box3(s, 1.5 * j as f32, 0.005, side * 0.472, 1.46, 0.007, 0.104, IRON, 3.);
        }
    }
    let green = [0.102, 0.281, 0.233];
    let iron = [0.135, 0.166, 0.184];
    let brass = [0.64, 0.376, 0.117];
    let ivory = [0.835, 0.745, 0.612];
    let body = face(f, 0.249, 0., 0.);
    for k in -2..=2 {
        let p = face(body, k as f32 * 1.554, 0., 0.);
        for q in [-1., 1.] {
            p.box3(s, 0., 0., q * 0.354, 0.171, 0.065, 0.216, iron, 3.);
            p.box3(s, 0., 0.065, q * 0.354, 0.105, 0.57, 0.111, green, 3.);
            p.box3(s, 0., 0.52, q * 0.154, 0.085, 0.808, 0.074, iron, 3.);
        }
        p.box3(s, 0., 0.508, 0., 0.18, 0.214, 0.824, green, 3.);
        p.box3(s, 0., 1.202, 0., 0.078, 1.155, 0.081, iron, 3.);
        p.box3(s, 0., 2.302, 0., 0.123, 0.072, 0.669, iron, 3.);
    }
    for q in [-1., 1.] {
        for (height, z, depth, h, c) in [
            (0.52, 0.344, 0.241, 0.16, green),
            (0.675, 0.414, 0.101, 0.059, brass),
            (0.788, 0.357, 0.194, 0.047, iron),
            (1.16, 0.294, 0.084, 0.039, brass),
            (1.25, 0.166, 0.211, 0.147, green),
            (1.34, 0.229, 0.137, 0.066, brass),
            (2.259, 0.195, 0.088, 0.098, green),
        ] {
            body.box3(s, 0., height, z * q, 6.464, h, depth, c, 3.);
        }
        // Keep individual flared cops readable at arm's length without
        // paying for hundreds of hidden caps. Yarn passes from the
        // suspended roving to the drafting rolls, then to the spindle.
        let side = if q > 0. { body } else { body.local(0., 0., 0., PI, 2.) };
        for i in 0..78 {
            let x = (i as f32 - 38.5) * GAUGE;
            let thread = if i % 7 == 0 { CHALK } else { ivory };
            let spool = face(side, x, 0., 0.371);
            let pt =
                |j: usize, r: f32, y: f32| spool.pt(r * (j as f32 * TAU / 5.).sin(), y, r * (j as f32 * TAU / 5.).cos());
            for j in 0..5 {
                s.quad(
                    pt(j, 0.031, 0.729),
                    pt(j + 1, 0.031, 0.729),
                    pt(j + 1, 0.023, 1.016),
                    pt(j, 0.023, 1.016),
                    thread,
                    13.,
                    2.,
                    None,
                );
            }
            let edge = if i % 2 == 0 { 0.195 } else { 0.051 };
            let a = side.pt(x, 1.015, 0.371);
            let b = side.pt(x, 1.356, 0.228);
            let c = side.pt(x, 1.833, edge);
            for (a, b) in [(a, b), (b, c)] {
                let offset = |mut v: [f32; 3]| {
                    v[0] += 0.007 * f.cs;
                    v[2] -= 0.007 * f.sn;
                    v
                };
                s.quad(a, offset(a), offset(b), b, ivory, 13., 2., None);
            }
            if i % 2 == 0 {
                side.cyl(s, x, 1.84, edge, 0.065, 0.329, thread, 13., 6, 0.057, 2.);
                side.cyl(s, x, 2.169, edge, 0.016, 0.099, brass, 3., 5, 0.016, 2.);
            } else {
                side.cyl(s, x, 1.84, edge, 0.059, 0.329, CHALK, 13., 6, 0.053, 2.);
                side.cyl(s, x, 2.169, edge, 0.015, 0.099, iron, 3., 4, 0.015, 2.);
            }
        }
    }
    use crate::landmarks::controls as ctl;
    let drive = face(f, -3.184, 0., 0.);
    drive.box3(s, 0., 0., 0., 0.617, 0.19, 0.914, INK, 3.);
    let end = drive.local(0.302, 0., 0., -PI * 0.5, 2.);
    ctl::case(s, face(end, 0., 0.677, 0.), 0.983, 1.14, 0.658, SLATE);
    ctl::case(s, face(end, 0., 0.621, 0.631), 0.842, 0.89, 0.075, ctl::SHELL);
    ctl::grille(s, face(end, 0., 0.589, 0.707), 0.481, 0.473, 7, ctl::ORANGE);
    ctl::case(s, face(end, 0., 1.458, 0.083), 0.889, 0.825, 0.487, BRINE);
    ctl::case(s, face(end, 0., 1.458, 0.523), 0.807, 0.737, 0.112, ctl::SHELL);
    ctl::crt(
        s,
        face(end, 0., 1.519, 0.637),
        0.604,
        0.407,
        ctl::Image::Trace,
        ctl::PHOSPHOR,
    );
    for i in 0..4 {
        end.box3(
            s,
            -0.19 + 0.135 * i as f32,
            1.176,
            0.653,
            0.079,
            0.072,
            0.056,
            if i == 3 { ORANGE } else { MINT },
            if i <= bank { 74. } else { 3. },
        );
    }
    for sign in [-1., 1.] {
        for j in -5..=5 {
            body.box3(
                s,
                j as f32 * 0.571,
                1.267,
                0.287 * sign,
                0.215,
                0.038,
                0.031,
                if j == 2 { GOLD } else { ctl::CYAN },
                74.,
            );
        }
        let p = f.local(
            if sign > 0. {
                -1.644 + bank as f32 * 1.37
            } else {
                1.755 - bank as f32 * 1.83
            },
            0.,
            sign * 0.31,
            if sign > 0. { 0. } else { PI },
            2.,
        );
        p.box3(s, 0., 0.689, 0.11, 0.084, 0.833, 0.103, IRON, 3.);
        ctl::case(s, face(p, 0., 0.694, 0.), 0.494, 0.452, 0.214, ctl::ORANGE);
        ctl::reader(s, face(p, 0., 1.469, 0.052), 0.459, ctl::LASER);
        ctl::grille(s, face(p, 0., 0.707, 0.214), 0.317, 0.232, 5, SLATE);
    }
    // Services above each bank, kept within the actual row span.
    for j in -1..=1 {
        f.box3(s, 0., 3.735, 0.093 * j as f32, 7.04, 0.077, 0.074, IRON, 3.);
    }
    for x in [-2.67, 0., 2.67] {
        f.box3(s, x, 3.644, 0., 0.118, 0.179, 0.461, ORANGE, 3.);
        f.box3(s, x, 3.796, 0., 0.065, 0.77, 0.128, SLATE, 3.);
        f.box3(s, x, 3.51, 0., 1.342, 0.148, 0.33, TAR, 3.);
        f.box3(s, x, 3.482, 0., 1.18, 0.052, 0.258, [0.364, 0.658, 0.675], 74.);
    }
}

// Rollers feed the timber into a guarded blade. The extraction hood
// connects to the overhead pipe that runs out to the cyclone.
fn saw_bench(s: &mut MeshStream, f: Frame, b: &SolvedBuilding) {
    let green = [0.067, 0.294, 0.25];
    for x in [-1.75, -0.63, 0.63, 1.75] {
        for z in [-0.402, 0.402] {
            f.box3(s, x, 0., z, 0.129, 0.84, 0.125, green, 3.);
            f.box3(s, x, 0., z, 0.167, 0.064, 0.159, TAR, 3.);
        }
    }
    f.box3(s, 0., 0.113, 0., 1.324, 0.741, 0.813, green, 3.);
    for z in [-0.436, 0.436] {
        f.box3(s, 0., 0.721, z, 3.835, 0.103, 0.134, green, 3.);
        f.box3(s, 0., 0.535, z, 0.429, 0.121, 0.063, BRASS, 3.);
    }
    f.box3(s, 0., 0.84, 0., 1.636, 0.083, 1.012, ZINC, 3.);
    f.box3(s, 0., 0.923, -0.362, 1.642, 0.097, 0.072, IRON, 3.);
    for i in 0..6 {
        for side in [-1., 1.] {
            let x = (0.92 + i as f32 * 0.178) * side;
            let roll = face(f, x, 0.853, -0.402);
            disc(s, roll, 0.068, 0.804, SLATE, 3., 10);
            disc(s, face(roll, 0., 0., 0.804), 0.028, 0.098, BRASS, 3., 8);
        }
    }
    use crate::landmarks::{controls as ctl, duct};
    // A captive board runs between the fence and a sprung shoe. The
    // flush deck, powered roller tops and blade slot share one datum.
    f.box3(s, -0.3, 0.923, -0.086, 3.16, 0.056, 0.362, [0.717, 0.473, 0.259], 57.);
    for j in -2..=2 {
        let t = j as f32;
        f.box3(
            s,
            -0.314 + 0.018 * t,
            0.979,
            -0.086 + t * 0.068,
            3.084 - 0.04 * t,
            0.003,
            0.005,
            WOOD,
            3.,
        );
    }
    let head = face(f, 0.265, 0., 0.);
    for side in [-1., 1.] {
        head.box3(s, 0., 0.915, side * 0.384, 0.746, 0.684, 0.184, ctl::ORANGE, 3.);
        head.box3(s, 0., 1.028, side * 0.287, 0.716, 0.342, 0.062, TAR, 3.);
        head.box3(s, 0., 1.581, side * 0.317, 0.752, 0.075, 0.158, IRON, 3.);
        let end = head.local(0.342 * side, 0., 0., side * PI * 0.5, 1.);
        for t in [-1., 1.] {
            let p = face(end, t * 0.351, 0., 0.);
            bar(s, p, [0., 1.373], [-t * 0.12, 1.51], 0.124, 0.146, ctl::ORANGE);
            for y in [1.046, 1.32] {
                disc(s, face(p, 0., y, 0.028), 0.031, 0.021, ZINC, 3., 6);
            }
        }
        ctl::reader(s, face(end, 0., 1.402, 0.), 0.458, ctl::LASER);
        end.box3(s, 0., 0.982, 0.173, 0.368, 0.006, 0.015, ctl::LASER, 74.);
    }
    head.box3(s, 0., 1.377, 0., 0.77, 0.194, 0.776, ctl::ORANGE, 3.);
    head.box3(s, 0., 1.576, 0., 0.756, 0.104, 0.685, SLATE, 3.);
    ctl::grille(s, face(head, 0., 1.327, 0.48), 0.554, 0.29, 6, IRON);
    let pod = face(f, -0.441, 0., 0.372);
    ctl::case(s, face(pod, 0., 1.281, -0.191), 0.506, 0.767, 0.277, ctl::SHELL);
    ctl::crt(
        s,
        face(pod, 0., 1.415, 0.084),
        0.42,
        0.321,
        ctl::Image::Levels,
        ctl::PHOSPHOR,
    );
    ctl::grille(s, face(pod, 0., 1.036, 0.091), 0.33, 0.131, 4, IRON);
    for i in [-1., 0., 1.] {
        disc(
            s,
            face(pod, i * 0.119, 1.164, 0.086),
            0.036,
            0.035,
            if i < 0. { DINER_RED } else { TAR },
            3.,
            8,
        );
    }
    // Carry the hose over the aisles and through the roof to the inlet
    // of the cyclone in heritage.rs. No unsupported end above the operator.
    if let Some(roof) = super::heritage::mount(b) {
        let [x, _, z] = roof.pt(2.29, 0., 0.);
        let ceiling = b.style.story_height;
        let y = ceiling - 0.73;
        let [ax, _, az] = head.pt(0., 0., 0.);
        let len = (x - ax).hypot(z - az);
        let ramp = (len * 0.34).min(0.27);
        let unit = glam::vec2(x - ax, z - az).normalize_or_zero();
        duct(
            s,
            &[
                head.pt(0., 1.618, 0.),
                [ax, y - ramp, az],
                [ax + ramp * unit.x, y, az + ramp * unit.y],
                [x - ramp * unit.x, y, z - ramp * unit.y],
                [x, y + ramp, z],
                [x, ceiling - 0.074, z],
            ],
            0.147,
            ZINC,
        );
        for j in 0..12 {
            let h = 1.661 + j as f32 * 0.182;
            if h < y - ramp {
                head.cyl(s, 0., h, 0., 0.165, 0.043, IRON, 3., 10, 0.165, 1.);
            }
        }
        let hanger = Frame::new((ax + x) * 0.5, y, (az + z) * 0.5, unit.x.atan2(unit.y), 1.);
        hanger.box3(s, 0., -0.165, 0., 0.411, 0.043, 0.122, IRON, 3.);
        for dx in [-0.179, 0.179] {
            hanger.box3(s, dx, -0.164, 0., 0.031, 0.811, 0.077, SLATE, 3.);
        }
    }
}

fn hoppers(s: &mut MeshStream, f: Frame) {
    panel::case(s, f, 2.146, 1.603, 0.05, SLATE);
    f.box3(s, 0., 0.607, 0.093, 1.954, 0.141, 0.111, TAR, 3.);
    super::sign_letters(s, f, "GRAIN SAMPLE", 0.681, 0.153, CREAM, 0.932);
    f.box3(s, 0., -0.751, 0.115, 2.112, 0.054, 0.228, IRON, 3.);
    for (i, h) in [0.26, 0.17, 0.081].into_iter().enumerate() {
        let p = face(f, (i as f32 - 1.) * 0.691, 0., 0.10);
        p.box3(s, 0., -0.12, 0., 0.599, 0.666, 0.196, BRINE, 3.);
        p.box3(s, 0., 0.526, 0., 0.64, 0.061, 0.23, OXIDE, 3.);
        p.box3(s, 0., 0.011, 0.105, 0.32, 0.412, 0.026, BRASS, 3.);
        p.box3(s, 0., 0.034, 0.12, 0.264, 0.368, 0.013, INK, 3.);
        p.box3(s, 0., 0.035, 0.13, 0.259, h, 0.013, GOLD, 74.);
        for j in 0..5 {
            p.box3(s, 0.127, 0.067 + 0.07 * j as f32, 0.14, 0.073, 0.012, 0.01, CREAM, 3.);
        }
        // Folded zinc cheeks around the narrower dispensing throat.
        let point = |k: f32, t: f32| p.pt(k * (0.095 + t * 0.205), -0.412 + t * 0.3, 0.06 + 0.037 * t);
        s.quad(
            point(-1., 0.),
            point(1., 0.),
            point(1., 1.),
            point(-1., 1.),
            ZINC,
            3.,
            1.,
            None,
        );
        for k in [-1., 1.] {
            s.quad(
                point(k, 0.),
                point(k, 1.),
                p.pt(k * 0.3, -0.112, -0.09),
                p.pt(k * 0.095, -0.412, -0.06),
                IRON,
                3.,
                1.,
                None,
            );
        }
        p.box3(s, 0., -0.494, 0., 0.195, 0.091, 0.13, SLATE, 3.);
        p.box3(s, 0., -0.61, 0.064, 0.027, 0.15, 0.04, BRASS, 3.);
        p.box3(s, 0., -0.632, 0.079, 0.181, 0.041, 0.06, OCHRE, 3.);
    }
}

pub(super) fn equipment(s: &mut MeshStream, b: &SolvedBuilding) {
    let Some(key) = b.spec.landmark.or(b.site) else { return };
    if key == "spindle_works" {
        for (bank, row) in spinning_floor(b).into_iter().enumerate() {
            let f = Frame::new(
                row.c.x,
                b.style.story_height,
                row.c.y,
                row.front.x.atan2(row.front.y),
                2.,
            );
            spinning_frame(s, f, bank);
        }
        return;
    }
    if let Some(m) = b.workstation {
        let f = Frame::new(m.c.x, crate::footprint::FLOOR, m.c.y, m.front.x.atan2(m.front.y), 1.);
        match key {
            "weighbridge" => tickets(s, f),
            "saw_mill" => saw_bench(s, f, b),
            _ => super::production::build(s, f, key, b.style.story_height - crate::footprint::FLOOR),
        }
        return;
    }
    if b.spec.landmark.is_none() {
        return;
    }
    let Some(f) = mount(b) else { return };
    match key {
        "bonded_stores" => tide_recorder(s, f),
        "relay_09" => scope(s, f),
        "pump_house" | "red_sluice" => valve(s, f, key == "pump_house"),
        "drain_works" => levels(s, f),
        "ferry_shed" => life_rings(s, f),
        "tide_chapel" => playback(s, f),
        "cold_bunker" => hatches(s, f),
        "pine_lodge" => keys(s, f),
        "tithe_barn" => hoppers(s, f),
        _ => (),
    }
}

// The live plans must all yield a usable wall, even after a street,
// a staircase, the room type or a stack of shelving changes.
#[test]
fn fitted_stations() {
    let mut seen = std::collections::BTreeSet::new();
    for (district, _) in crate::raids::ROTATION {
        let scene = crate::raids::make(district);
        let world = crate::wfc_solver::solve_scene(&scene);
        for b in &world.buildings {
            let Some(key) = b.spec.landmark.or(b.site) else {
                continue;
            };
            // The Exchange island is generated and tested by exchange.rs.
            if key == "MERIDIAN" {
                continue;
            }
            let mut mesh = MeshStream::with_capacity(128);
            if world.highcross || world.blackpine {
                // These stations are built on the floor and include the
                // upper cabinetry. Exercise the real fitted kit, in metres
                // relative to the same parcel origin as the atlas.
                let base=Frame::new(0.,crate::footprint::FLOOR,0.,0.,1.);
                if world.blackpine {
                    crate::blackpine::equipment(&mut mesh,b,base);
                    assert!(crate::blackpine::station_hulls(b,0).next().is_some(),"{key} has no hulls");
                }else{
                    crate::highcross::equipment(&mut mesh,b,base);
                    assert!(crate::highcross::plant(b,0).next().is_some(),"{key} has no hulls");
                }
                assert!(seen.insert(key));
                assert!(!mesh.verts.is_empty(), "{key}");
                for v in &mesh.verts {
                    let [x,y,z]=v.pos;
                    assert!(x>=0. && x<=b.bounds.w && z>=0. && z<=b.bounds.d &&
                        y>=0. && y<=b.style.max_floors as f32*b.style.story_height+0.02,
                        "{key} beyond the shell at {:?}", v.pos);
                }
                continue;
            }
            equipment(&mut mesh, b);
            assert!(!mesh.verts.is_empty(), "{key}");
            assert!(seen.insert(key));
            if key == "spindle_works" {
                let rows = spinning_floor(b);
                assert_eq!(rows.len(), 3);
                for (i, row) in rows.iter().enumerate() {
                    assert!(rows[..i].iter().all(|r| row.gap(*r) >= 2.1));
                }
                assert!(mesh.verts.iter().all(|v| v.pos[1] >= b.style.story_height - 0.001));
                continue;
            }
            if matches!(key, "weighbridge" | "saw_mill") || super::production::bench(key).is_some() {
                let m = b.workstation.expect(key);
                let walk = crate::circulation::check(&scene, b);
                assert!(walk.blocked.is_empty(), "{key}: {:?}", walk.blocked);
                let mut blocks = 0;
                solids(b, |r, y, h| {
                    assert!(
                        y >= 0.05 && h > 0. && y + h <= b.style.story_height + 0.001,
                        "{key} at {y}+{h}"
                    );
                    assert!(m.overlaps(r, 0.), "{key}: collider outside plant");
                    blocks += 1;
                });
                assert!(blocks > 0);
                for v in &mesh.verts {
                    let [x, y, z] = v.pos;
                    assert!(
                        y >= 0.049 && y <= b.style.story_height + 0.02,
                        "{key} outside storey at {y}"
                    );
                    if y < 2.3 {
                        assert!(
                            m.point_gap(vec2(x, z)) < 0.084,
                            "{key} extends beyond reservation {:?}",
                            v.pos
                        );
                    }
                }
                continue;
            }
            let f = mount(b).expect(key);
            for v in &mesh.verts {
                let [x, y, z] = v.pos;
                let depth = (x - f.ox) * f.sn + (z - f.oz) * f.cs;
                assert!(
                    (-0.03..=0.25).contains(&depth) && y > 0.6 && y < 2.6,
                    "{key} beyond wall at {x}, {y}, {z} ({depth})"
                );
            }
        }
    }
    assert_eq!(seen.len(), 23 + crate::highcross::LANDMARKS.len() + crate::blackpine::LANDMARKS.len());
}
