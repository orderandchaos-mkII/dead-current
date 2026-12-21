//! The two wagon positions share a single rail approach. Local +X follows
//! the rails, +Z crosses from the train to the lorry. See auto-freight.png.
use super::{bar, controls as ctl, disc};
use crate::catalogue::{palette::*, tint};
use crate::mesh_builder::{Frame, MeshStream};
use crate::model::Marker;
use crate::wfc_solver::SolvedScene;
use std::f32::consts::{FRAC_PI_2, PI};

pub const TRANSFER: &str = "West freight siding";
const BODY: [f32; 3] = [6.058, 2.591, 2.438];
const BED: f32 = 1.12;
const TOP: f32 = BED + BODY[1];
const CORNER: f32 = BODY[0] * 0.5 - 0.09;
const EDGE: f32 = BODY[2] * 0.5 - 0.08;
const BAY: f32 = 4.80;
const RUNNERS: [f32; 2] = [-3.92, 8.25];
const BEAM: f32 = 7.22;
const LEG: f32 = 3.84;
const STEEL: [f32; 3] = [0.936, 0.421, 0.057];
const DARK: [f32; 3] = [0.532, 0.205, 0.057];
const SEA: [f32; 3] = [0.082, 0.386, 0.38];

fn at(f: Frame, x: f32, y: f32, z: f32) -> Frame {
    f.local(x, y, z, 0., 1.)
}
fn ends(f: Frame) -> [Frame; 2] {
    [f, f.local(0., 0., 0., PI, 1.)]
}
fn upright(x: f32, z: f32) -> [f32; 3] {
    [x, 0., z]
}
type Volume = ([f32; 3], [f32; 3]);

// Rendered underframes and the cover trace use these same dimensions.
// The gap below the chassis and both exposed ends of the flat stay open.
fn wagon(transfer: bool) -> (f32, f32) {
    if transfer {
        (7.46, 2.42)
    } else {
        (10.56, 3.46)
    }
}
fn posts() -> impl Iterator<Item = [f32; 3]> {
    RUNNERS.into_iter().flat_map(|z| [-LEG, LEG].map(|x| upright(x, z)))
}
pub fn hulls(transfer: bool, mut emit: impl FnMut(Volume)) {
    let (len, axle) = wagon(transfer);
    emit(([0., 0.762, 0.], [len, BED - 0.762, 2.64]));
    for sign in [-1., 1.] {
        emit(([sign * axle, 0.12, 0.], [1.04, 0.68, 2.10]));
        for side in [-1., 1.] {
            emit(([sign * (len * 0.5 + 0.24), 0.776, side * 0.874], [0.49, 0.37, 0.36]));
        }
    }
    if transfer {
        emit(([0., BED, 0.], BODY));
        emit(([0., TOP, 0.], [BODY[0], 0.29, BODY[2]]));
        for [x, _, z] in posts() {
            emit(([x, -0.28, z], [0.98, 0.79, 1.06]));
            emit(([x, 0.51, z], [0.58, BEAM - 0.51, 0.56]));
        }
        for x in [-LEG, LEG] {
            emit(([x, BEAM, 2.165], [0.75, 0.91, 13.65]));
        }
        emit(([-LEG, 5.21, 6.29], [2.08, 2.12, 1.85]));
    } else {
        emit(([0., BED, 0.], [10.38, 2.72, 2.84]));
    }
}

// Each position owns the rail up to the next marker on the same line.
// Only the eastern terminus needs a buffer stop.
pub fn next(markers: &[Marker], m: &Marker) -> Option<f32> {
    markers
        .iter()
        .filter(|p| p.kind == "siding" && (p.z - m.z).abs() < 0.01 && p.x > m.x)
        .map(|p| p.x)
        .min_by(f32::total_cmp)
}
pub fn limits(markers: &[Marker], m: &Marker, west: f32) -> (f32, f32) {
    let following = next(markers, m);
    let start = if markers
        .iter()
        .any(|p| p.kind == "siding" && (p.z - m.z).abs() < 0.01 && p.x < m.x)
    {
        m.x - 18.
    } else {
        west
    };
    let end = following.unwrap_or(m.x + 36.) - 18.;
    (start, end)
}

pub fn track(s: &mut MeshStream, world: &SolvedScene, markers: &[Marker], m: &Marker) {
    let surface = |x| world.terrain.surface(&world.road_network, x, m.z);
    let following = next(markers, m);
    let (start, end) = limits(markers, m, crate::vista_builder::perimeter(world)[0] - 4.);
    let n = ((end - start) / 2.).ceil().max(1.) as i32;
    let step = (end - start) / n as f32;
    // Road panels leave a flange groove against each running rail. Carry
    // each rail's four corners to the next sample, including the ramps.
    let mut y0 = surface(start);
    for i in 0..n {
        let x0 = start + i as f32 * step;
        let x = x0 + step * 0.5;
        let x1 = x0 + step;
        let y1 = surface(x1);
        let t = Frame::new(x, (y0 + y1) * 0.5, m.z, 0., 1.);
        let road = world.road_network.roads.iter().any(|r| {
            r.pts.windows(2).any(|p| {
                let [ax, az] = p[0];
                let [bx, bz] = p[1];
                crate::road_solver::pt_seg_dist(x, m.z, ax, az, bx, bz) < r.half_w + r.sidewalk_w + 0.9
            })
        });
        if road {
            t.box3(s, 0., -0.048, 0., step - 0.013, 0.156, 1.248, SLATE, 3.);
            for sign in [-1., 1.] {
                t.box3(s, 0., -0.048, sign * 1.33, step - 0.013, 0.156, 1.026, SLATE, 3.);
                t.box3(s, 0., 0.109, sign * 1.74, step - 0.024, 0.008, 0.099, OCHRE, 13.);
            }
        } else {
            for j in [-step / 3., 0., step / 3.] {
                t.box3(
                    s,
                    j,
                    -0.059 + j * (y1 - y0) / step,
                    0.,
                    0.235,
                    0.117,
                    2.49,
                    [0.236, 0.156, 0.119],
                    0.,
                );
            }
        }
        for offset in [-0.748, 0.748] {
            let z = m.z + offset;
            let end = |x, y| {
                [
                    [x, y + 0.040, z - 0.038],
                    [x, y + 0.115, z - 0.038],
                    [x, y + 0.115, z + 0.038],
                    [x, y + 0.040, z + 0.038],
                ]
            };
            let (a, b) = (end(x0, y0), end(x1, y1));
            for j in 0..3 {
                s.quad(
                    a[j],
                    a[j + 1],
                    b[j + 1],
                    b[j],
                    if j == 1 { ZINC } else { IRON },
                    3.,
                    1.,
                    None,
                );
            }
        }
        y0 = y1;
    }
    if following.is_none() {
        let x = m.x + 17.4;
        let t = Frame::new(x, surface(x), m.z, 0., 1.);
        t.box3(s, 0., 0.80, 0., 0.36, 0.28, 2.28, DINER_RED, 0.);
        for z in [-0.75, 0.75] {
            t.box3(s, 0., 0., z, 0.33, 0.80, 0.21, INK, 0.);
            t.box3(s, -0.16, 0.81, z, 0.38, 0.26, 0.38, IRON, 0.);
        }
    }
    let f = Frame::new(m.x, surface(m.x), m.z, 0., 1.);
    let transfer = m.label == TRANSFER;
    running_gear(s, f, transfer);
    if transfer {
        portal(s, f);
        box_load(s, f);
    } else {
        covered_van(s, at(f, 0., BED - 1., 0.));
    }
}

fn running_gear(s: &mut MeshStream, f: Frame, transfer: bool) {
    let (len, axle) = wagon(transfer);
    f.box3(s, 0., 0.795, 0., len, 0.306, 2.42, INK, 3.);
    f.box3(s, 0., 1.055, 0., len, 0.065, 2.64, ZINC, 3.);
    for side in ends(f) {
        side.box3(s, 0., 0.78, 1.225, len, 0.25, 0.09, IRON, 3.);
        for i in -2..=2 {
            side.box3(s, i as f32 * len / 5., 0.79, 1.287, 0.095, 0.24, 0.068, SLATE, 3.);
        }
        for x in [-axle, axle] {
            let w = at(side, x, 0.526, 0.664);
            disc(s, w, 0.45, 0.052, INK, 3., 16);
            disc(s, at(w, 0., 0., 0.052), 0.41, 0.114, ZINC, 3., 16);
            disc(s, at(w, 0., 0., 0.167), 0.334, 0.042, IRON, 3., 14);
            disc(s, at(w, 0., 0., 0.209), 0.148, 0.17, TAR, 3., 10);
            w.box3(s, 0., -0.122, 0.42, 0.307, 0.275, 0.22, RUST, 3.);
            w.box3(s, 0., 0.146, 0.42, 1.235, 0.097, 0.162, SLATE, 3.);
            for a in [-1., 1.] {
                bar(
                    s,
                    at(w, 0., 0., 0.42),
                    [a * 0.48, 0.18],
                    [a * 0.68, 0.39],
                    0.09,
                    0.126,
                    INK,
                );
                w.box3(s, a * 0.86, 0.38, 0.614, 0.31, 0.065, 0.019, CREAM, 13.);
            }
        }
        let end = side.local(len * 0.5, 0., 0., FRAC_PI_2, 1.);
        end.box3(s, 0., 0.735, 0., 2.65, 0.362, 0.093, RUST, 3.);
        for q in [-0.874, 0.874] {
            disc(s, at(end, q, 0.96, 0.046), 0.119, 0.37, IRON, 3., 10);
            disc(s, at(end, q, 0.96, 0.41), 0.201, 0.086, INK, 3., 14);
            disc(s, at(end, q, 0.96, 0.497), 0.161, 0.009, SLATE, 3., 12);
        }
        end.box3(s, 0., 0.832, 0.22, 0.145, 0.16, 0.45, TAR, 3.);
        let link = at(end, 0., 0., 0.405);
        for q in [-0.092, 0.092] {
            link.box3(s, q, 0.517, 0., 0.046, 0.39, 0.066, IRON, 3.);
        }
        link.box3(s, 0., 0.486, 0., 0.21, 0.056, 0.066, INK, 3.);
    }
}

fn box_load(s: &mut MeshStream, f: Frame) {
    let [l, h, w] = BODY;
    let base = at(f, 0., BED, 0.);
    base.box3(s, 0., 0., 0., l - 0.112, h, w - 0.124, SEA, 3.);
    for side in ends(base) {
        // Pressed ribs, interrupted at the corner posts. Castings are
        // directly below the four ends of the spreader.
        for k in -10..=10 {
            side.box3(
                s,
                k as f32 * 0.271,
                0.113,
                w * 0.5 - 0.036,
                0.132,
                h - 0.23,
                0.061,
                if k % 4 == 0 { tint(SEA, 0.91) } else { tint(SEA, 1.09) },
                3.,
            );
        }
        for y in [0., h - 0.113] {
            side.box3(s, 0., y, w * 0.5 - 0.064, l, 0.113, 0.131, BRINE, 3.);
        }
        for x in [-CORNER, CORNER] {
            side.box3(s, x, 0., EDGE, 0.175, h, 0.153, BRINE, 3.);
            for y in [0., h - 0.153] {
                side.box3(s, x, y, EDGE, 0.184, 0.153, 0.17, OCHRE, 3.);
                side.box3(s, x, y + 0.059, EDGE + 0.086, 0.086, 0.048, 0.008, INK, 3.);
            }
            side.box3(s, x, h - 0.04, EDGE, 0.22, 0.23, 0.203, STEEL, 3.);
        }
        let notice = at(side, -2.26, 1.78, w * 0.50);
        notice.box3(s, 0., 0., 0., 0.593, 0.33, 0.012, CHALK, 13.);
        for i in 0..3 {
            notice.box3(s, -0.039, i as f32 * 0.089 + 0.05, 0.009, 0.395, 0.047, 0.011, TAR, 3.);
        }
        for z in [-EDGE, EDGE] {
            let lock = side.local(CORNER + 0.113, h + 0.147, z, FRAC_PI_2, 1.);
            lock.box3(s, 0., -0.136, -0.023, 0.249, 0.288, 0.103, TAR, 3.);
            lock.box3(s, 0., -0.103, 0.043, 0.208, 0.066, 0.04, ctl::LASER, 74.);
            disc(s, at(lock, 0., 0.046, 0.033), 0.067, 0.061, IRON, 3., 8);
        }
        // End crossheads, lift ropes and twistlock housings.
        side.box3(s, CORNER, h + 0.053, 0., 0.216, 0.24, w, STEEL, 3.);
        side.box3(s, 0., h + 0.085, 0.83, l - 0.21, 0.226, 0.174, STEEL, 3.);
        for z in [-0.83, 0.83] {
            let rope = at(side, 2.596, h + 0.286, z);
            rope.box3(s, 0., 0., 0., 0.267, 0.279, 0.145, DARK, 3.);
            disc(s, at(rope, 0., 0.148, 0.071), 0.113, 0.065, IRON, 3., 10);
            for x in [-0.105, 0.105] {
                rope.box3(s, x, 0.126, 0., 0.035, BEAM + 0.42 - TOP, 0.035, INK, 3.);
            }
        }
    }
    let back = base.local(l * 0.5, 0., 0., FRAC_PI_2, 1.);
    for k in -3..=3 {
        back.box3(s, k as f32 * 0.284, 0.095, -0.042, 0.152, h - 0.2, 0.083, SEA, 3.);
    }
    let end = base.local(-l * 0.5, 0., 0., -FRAC_PI_2, 1.);
    end.box3(s, 0., 0., -0.037, w - 0.30, h, 0.058, INK, 3.);
    for a in [-1., 1.] {
        end.box3(s, a * 0.535, 0.065, 0., 1.032, h - 0.13, 0.045, SEA, 3.);
        for j in 0..4 {
            let y = 0.176 + j as f32 * 0.653;
            end.box3(s, a * 0.535, y, 0.024, 1.016, 0.281, 0.069, tint(SEA, 1.145), 3.);
            end.box3(s, a * 1.028, y + 0.047, 0.08, 0.24, 0.081, 0.062, IRON, 3.);
        }
        for x in [a * 0.235, a * 0.826] {
            end.cyl(s, x, 0.051, 0.101, 0.024, h - 0.103, ZINC, 3., 6, 0.024, 1.);
            for y in [0.08, 0.745, 1.82, h - 0.143] {
                end.box3(s, x, y, 0.099, 0.092, 0.075, 0.088, SLATE, 3.);
            }
            end.box3(s, x.signum() * 0.538, 0.852, 0.141, 0.61, 0.048, 0.052, CHALK, 3.);
        }
    }
    end.box3(s, 0.528, 1.583, 0.07, 0.37, 0.282, 0.039, CREAM, 13.);
    end.box3(s, -0.521, 0.544, 0.036, 0.368, 0.128, 0.071, GOLD, 13.);
}

fn portal(s: &mut MeshStream, f: Frame) {
    // Clear between both legs on the road side, with a marked stopping
    // place directly under the outboard half of the trolley's travel.
    let lane = at(f, 0., 0., BAY);
    lane.box3(s, 0., -0.30, 0., 34.8, 0.348, 4.86, SLATE, 55.);
    for side in ends(lane) {
        side.box3(s, 0., 0.05, 1.95, 34.76, 0.008, 0.09, OCHRE, 13.);
        for k in -3..4 {
            side.box3(
                s,
                k as f32 * 4.7,
                0.051,
                0.83,
                3.12,
                0.006,
                0.33,
                tint(SLATE, 0.84),
                55.,
            );
        }
        for x in [-3.04, 3.04] {
            side.box3(s, x, 0.06, 1.33, 0.105, 0.008, 0.74, CREAM, 13.);
            side.box3(s, x - x.signum() * 0.32, 0.06, 1.65, 0.65, 0.008, 0.105, CREAM, 13.);
        }
    }
    for [x, _, z] in posts() {
        let p = at(f, x, 0., z);
        p.box3(s, 0., -0.28, 0., 0.98, 0.79, 1.06, SMOKE, 55.);
        p.box3(s, 0., 0.49, 0., 0.83, 0.14, 0.86, INK, 3.);
        p.box3(s, 0., 0.61, 0., 0.58, BEAM - 0.60, 0.56, STEEL, 3.);
        for q in [-1., 1.] {
            p.box3(s, q * 0.282, 0.61, 0., 0.052, BEAM - 0.6, 0.61, DARK, 3.);
            p.box3(s, q * 0.296, 0.78, 0., 0.045, 6.2, 0.44, STEEL, 3.);
            p.box3(s, 0., 0.617, 0.327 * q, 0.12, 0.063, 0.123, ZINC, 3.);
        }
        for y in [0.85, 1.24] {
            p.box3(s, 0., y, 0., 0.633, 0.176, 0.579, INK, 3.);
        }
        p.box3(s, 0., BEAM - 0.21, 0., 0.76, 0.22, 0.73, DARK, 3.);
        bar(
            s,
            p.local(0., 0., 0., -FRAC_PI_2, 1.),
            [0., BEAM - 1.45],
            [-z.signum() * 1.63, BEAM],
            0.253,
            0.38,
            DARK,
        );
    }
    for z in RUNNERS {
        f.box3(s, 0., BEAM - 0.61, z, 2. * LEG, 0.505, 0.39, STEEL, 3.);
    }
    for x in [-LEG, LEG] {
        let bridge = f.local(x, BEAM, 2.165, -FRAC_PI_2, 1.);
        bridge.box3(s, 0., 0., 0., 13.65, 0.91, 0.67, STEEL, 3.);
        for y in [0., 0.88] {
            bridge.box3(s, 0., y, 0., 13.67, 0.078, 0.75, DARK, 3.);
        }
        bridge.box3(s, 0., 0.95, 0., 13.48, 0.092, 0.12, SLATE, 3.);
        let outward = -x.signum();
        for n in -5..=5 {
            bridge.box3(s, n as f32 * 1.25, 0.07, 0.35 * outward, 0.076, 0.81, 0.05, DARK, 3.);
            bridge.box3(s, n as f32 * 1.25, 0.946, 0.309 * outward, 0.045, 0.78, 0.049, IRON, 3.);
        }
        for y in [1.36, 1.71] {
            bridge.box3(s, 0., y, 0.309 * outward, 12.56, 0.038, 0.047, IRON, 3.);
        }
        for z in [-1.05, 1.05] {
            let drum = f.local(x, BEAM + 1.19, z, FRAC_PI_2 * x.signum(), 1.);
            disc(s, drum, 0.226, 0.46, SLATE, 3., 12);
            disc(s, at(drum, 0., 0., 0.46), 0.105, 0.051, STEEL, 3., 8);
        }
    }
    // The trolley runs across both girders. The near cab is fixed,
    // outside the swept load and connected to the end post by a ladder.
    f.box3(s, 0., BEAM + 0.87, 0., 7.06, 0.47, 2.76, IRON, 3.);
    for z in [-0.83, 0.83] {
        f.box3(s, 0., BEAM + 1.19, z, 8.31, 0.33, 0.57, STEEL, 3.);
        let winch = f.local(-2.36, BEAM + 1.57, z, FRAC_PI_2, 1.);
        disc(s, winch, 0.39, 4.72, DARK, 3., 12);
        for x in [-2., 2.] {
            f.box3(s, x, BEAM + 1.31, z, 0.43, 0.736, 0.96, SLATE, 3.);
        }
    }
    let cab = f.local(-LEG, 5.21, 6.29, -FRAC_PI_2, 1.);
    cab.box3(s, 0., 0., 0., 1.96, 0.48, 2.01, STEEL, 3.);
    cab.box3(s, 0., 0.48, 0., 1.79, 1.31, 1.87, [0.038, 0.266, 0.302], 74.);
    cab.box3(s, 0., 1.78, 0., 2.05, 0.25, 2.18, DARK, 3.);
    for face in ends(cab) {
        for x in [-0.91, 0., 0.91] {
            face.box3(s, x, 0.423, 0.942, 0.094, 1.41, 0.113, INK, 3.);
            face.box3(s, -0.899, 0.42, x, 0.082, 1.41, 0.088, IRON, 3.);
        }
        face.box3(s, 0., 0.912, 0.952, 1.81, 0.063, 0.097, IRON, 3.);
    }
    let ladder = at(f, -LEG - 0.488, 0., RUNNERS[1]);
    let access = ladder.local(0., 0., 0., -FRAC_PI_2, 1.);
    for x in [-0.292, 0.292] {
        access.box3(s, x, 0.36, 0., 0.055, 6.96, 0.086, SLATE, 3.);
    }
    for n in 1..=20 {
        access.box3(s, 0., 0.38 + 0.334 * n as f32, 0., 0.606, 0.045, 0.051, ZINC, 3.);
    }
    ctl::reader(s, at(cab, 0., 0.228, 1.011), 1.024, ctl::LASER);
    ctl::reader(s, at(cab, 0., 1.641, 0.942), 1.729, ctl::CYAN);
    cab.box3(s, 0., 1.823, 1.054, 2.287, 0.149, 0.638, ctl::SHELL, 3.);
    for q in [-1., 1.] {
        let frame = cab.local(q * 0.953, 0., 0., -FRAC_PI_2, 1.);
        bar(s, frame, [0.957, 0.309], [1.266, 1.872], 0.118, 0.167, ctl::SHELL);
        for j in 0..3 {
            let h = 0.14 + 0.084 * j as f32;
            cab.box3(s, q * 0.537, h, 1.021, 0.327, 0.037, 0.026, SLATE, 3.);
        }
    }
    let jog = f.local(-LEG, BEAM - 0.31, 2.546, -FRAC_PI_2, 1.);
    jog.box3(s, 0., 0., 0., 1.828, 0.337, 0.802, DARK, 3.);
    ctl::reader(s, at(jog, 0., 0.151, 0.384), 1.646, ctl::LASER);
    let lamp = at(cab, -1.37, 1.01, 0.73);
    lamp.box3(s, 0.23, 0.12, -0.28, 0.69, 0.08, 0.117, INK, 3.);
    lamp.box3(s, 0., -0.273, 0., 0.47, 0.86, 0.39, TAR, 3.);
    for y in [0., 0.36] {
        let lens = at(lamp, 0., y, 0.19);
        disc(
            s,
            lens,
            0.159,
            0.064,
            if y > 0. { [0.99, 0.048, 0.11] } else { IRON },
            if y > 0. { 74. } else { 3. },
            12,
        );
        lens.box3(s, 0., 0.165, 0.109, 0.395, 0.041, 0.252, SLATE, 3.);
    }
}

fn covered_van(s: &mut MeshStream, f: Frame) {
    let enamel = [0.59, 0.18, 0.12];
    let iron = INK;
    let steel = ZINC;
    let orange = STEEL;
    f.box3(s, 0., 1., 0., 10.29, 2.61, 2.68, enamel, 0.);
    f.box3(s, 0., 3.61, 0., 10.54, 0.16, 2.81, steel, 0.);
    for side in ends(f) {
        side.box3(s, 0., 1.12, 1.35, 10.27, 0.15, 0.031, orange, 0.);
        for k in -5..=5 {
            side.box3(s, k as f32, 1., 1.37, 0.059, 2.61, 0.082, iron, 0.);
        }
        side.box3(s, 0., 1., 1.41, 3.73, 2.47, 0.083, iron, 0.);
        for k in [-1., 1.] {
            side.box3(s, k * 0.925, 1.06, 1.46, 1.80, 2.36, 0.056, steel, 0.);
            side.box3(s, k * 0.11, 1.34, 1.51, 0.032, 0.89, 0.074, iron, 0.);
            side.box3(s, k * 4.92, 0.75, 1.43, 0.24, 0.08, 0.055, orange, 0.);
        }
        // Reflective freight labels and two shielded red tail lights.
        side.box3(s, -3.52, 2.56, 1.37, 0.72, 0.48, 0.032, [0.88, 0.82, 0.71], 0.);
        for k in 0..3 {
            side.box3(s, -3.6, 2.65 + 0.09 * k as f32, 1.4, 0.45, 0.037, 0.024, iron, 0.);
        }
        side.box3(s, 5.16, 1.81, -1.07, 0.14, 0.26, 0.28, iron, 0.);
        side.box3(s, 5.25, 1.84, -1.07, 0.059, 0.18, 0.18, [1., 0.041, 0.14], 74.);
    }
}
