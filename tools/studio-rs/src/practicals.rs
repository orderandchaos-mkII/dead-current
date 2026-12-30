//! Bind the game's lighting and local soundscape to geometry. Coordinates are
//! taken before spatial batching so a fixture split between tiles fires once.
use super::*;
use crate::mesh_builder::{lightbox_text, Frame, MeshStream};
use std::f32::consts::PI;

#[derive(Clone, Copy)]
pub(super) struct Source {
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub kind: u8,
    pub seed: u8,
}

// Values shared with utility-clock.hpp and ambience.hpp.
const TUBE: u8 = 2;
const CABLE: u8 = 3;
const TREES: u8 = 8;
const DRAFT: u8 = 9;
const QUAY: u8 = 10;
const AWNING: u8 = 11;
const COMPRESSOR: u8 = 12;
const ROLLERS: u8 = 13;
const FAN: u8 = 14;

fn hash([x, y, z]: [f32; 3]) -> u32 {
    let mut n = 0x683b_9137u32;
    for f in [x, y, z] {
        n = (n ^ ((f * 64.).round() as i32 as u32)).wrapping_mul(0x45d9f3b);
        n ^= n >> 16;
    }
    n
}
fn near(a: [f32; 2], b: [f32; 2], r: f32) -> bool {
    (a[0] - b[0]).powi(2) + (a[1] - b[1]).powi(2) < r * r
}
fn add(l: &mut ExportedLayout, kind: u8, p: [f32; 3], spacing: f32) {
    let [x, y, z] = p;
    if !l
        .sources
        .iter()
        .any(|s| s.kind == kind && near([s.x, s.z], [x, z], spacing))
    {
        l.sources.push(Source {
            x,
            y,
            z,
            kind,
            seed: (1 + hash(p) % 127) as u8,
        });
    }
}

fn fixtures(verts: &mut [Vertex], l: &mut ExportedLayout) {
    let mut first = 0;
    while first + 3 <= verts.len() {
        let v = verts[first];
        let mat = v.mat.round() as u8;
        if v.layer > 2.5 || !matches!(mat, 74 | 77 | 83 | 89) {
            first += 3;
            continue;
        }
        // Consecutive faces of a lens, light box or a matched pair of strips.
        // Individual letters on signs stay emissive without competing for lamps.
        let mut lo = glam::Vec3::from_array(v.pos);
        let mut hi = lo;
        let mut last = first;
        while last + 3 <= verts.len() {
            let t = &verts[last..last + 3];
            if t[0].mat != v.mat || t[0].col != v.col || t[0].layer != v.layer {
                break;
            }
            let mid = glam::Vec3::from_array(t[0].pos);
            if last > first && mat != 83 && (mid - (lo + hi) * 0.5).length_squared() > 3.2 {
                break;
            }
            for p in t {
                let a = glam::Vec3::from_array(p.pos);
                lo = lo.min(a);
                hi = hi.max(a);
            }
            last += 3;
        }
        let chunk = &mut verts[first..last];
        first = last;
        let [x, y, z] = ((lo + hi) * 0.5).to_array();
        let span = hi - lo;
        if !x.is_finite() || !y.is_finite() || !z.is_finite() {
            continue;
        }
        // Upper-storey windows and the distant skyline are self-lit. Don't let
        // a fitting on a different floor steal a pool or buzz through a slab.
        let lift=y-game_floor(&l.heights,x,z);
        if (lift>6.4 || (mat==77 && lift>4.95)) && v.mat!=74.125 {
            let fitting=l.stairs.iter().any(|&([cx,cz],[fx,fz],..)|{
                let a=(x-cx)*fx+(z-cz)*fz;
                let across=(x-cx)*fz-(z-cz)*fx;
                across.abs()<0.04 && ((mat==77 && (a+3.).abs()<0.04) ||
                    (mat==74 && (a-1.09).abs()<0.04))
            });
            if !fitting{continue}
        }
        let is_tube = mat == 77;
        if is_tube {
            let n = hash([x, y, z]);
            let failing = n % 7 == 0
                && !l
                    .sources
                    .iter()
                    .any(|s| s.kind == TUBE && s.seed >= 128 && near([s.x, s.z], [x, z], 13.));
            let seed = (1 + (n >> 8) % 127) as u8 | if failing { 128 } else { 0 };
            l.sources.push(Source {
                x,
                y,
                z,
                kind: TUBE,
                seed,
            });
            // The export copy carries the seed in fractional bits until the
            // writer packs it in vertex byte 13. Studio's vertex ABI is intact.
            for p in chunk.iter_mut() {
                p.mat = 77. + seed as f32 / 1024.
            }
        } else if mat != 83 {
            // Reject decals, road cones, sign glyphs and pinhead indicators.
            if chunk.len() < 30
                || span.max_element() < 0.115
                || span.max_element() > 3.05
                || y - game_floor(&l.heights, x, z) < 1.52
                || (span.x.min(span.z) < 0.014 && span.y < 0.42)
            {
                continue;
            }
            if l.lamps
                .iter()
                .any(|q| (q.y - y).abs() < 1. && near([x, z], [q.x, q.z], 1.25))
            {
                continue;
            }
        }
        // The exchange floor reflects the full-width amber lens and the
        // smaller red inspection lights on the shuttered hatches.
        let [r, g, b] = v.col;
        if mat == 83 || (mat==74 && v.col==crate::exchange::BULB) {
            let seed=if mat!=83 {3} else if span.x>span.z {1} else {2};
            l.sources.push(Source{x,y,z,kind:15,seed});
        }
        let tint = if r > g * 1.65 && b > g {
            1
        } else if r > b * 1.3 {
            3
        } else if g > r * 1.12 && g > b * 1.03 {
            2
        } else {
            0
        };
        l.lamps.push(ExportLamp { x, z, y, tint });
    }
}

const ENAMEL: [f32; 3] = [0.13, 0.19, 0.235];
const RIM: [f32; 3] = [0.34, 0.40, 0.43];
const INK: [f32; 3] = [0.045, 0.053, 0.10];
const YELLOW: [f32; 3] = [0.94, 0.55, 0.10];
const CYAN: [f32; 3] = [0.15, 0.90, 1.];

fn plinth(f: Frame, s: &mut MeshStream) {
    f.box3(s, 0., -0.15, 0., 0.74, 0.32, 0.61, RIM, 0.);
    f.box3(s, 0., 0.17, 0., 0.62, 0.72, 0.49, ENAMEL, 0.);
    for k in 0..4 {
        f.box3(
            s,
            0.,
            0.36 + k as f32 * 0.072,
            0.252,
            0.42,
            0.035,
            0.028,
            INK,
            0.,
        )
    }
}
fn kiosk(f: Frame, s: &mut MeshStream, rotary: bool) {
    plinth(f, s);
    let trim = if rotary { YELLOW } else { [0.68, 0.06, 0.114] };
    f.box3(s, 0., 0.89, -0.14, 0.68, 1.14, 0.27, trim, 0.);
    f.box3(s, 0., 0.94, 0., 0.59, 0.93, 0.04, ENAMEL, 0.);
    f.box3(s, 0., 0.89, 0.12, 0.68, 0.07, 0.44, RIM, 0.);
    for k in [-1., 1.] {
        f.box3(s, 0.315 * k, 1.69, 0.12, 0.056, 0.34, 0.36, trim, 0.);
    }
    f.box3(s, 0., 1.96, 0., 0.75, 0.10, 0.75, ENAMEL, 0.);
    f.box3(s, 0., 1.91, 0.23, 0.53, 0.04, 0.08, CYAN, 74.);
    f.box3(s, 0., 1.80, 0.044, 0.37, 0.06, 0.06, INK, 0.);
    if rotary {
        f.box3(s, 0., 1., 0.105, 0.47, 0.18, 0.39, trim, 0.);
        f.cyl(s, 0., 1.18, 0.18, 0.113, 0.012, RIM, 0., 10, 0.113, 1.);
        for k in 0..10 {
            let a = k as f32 * 0.572;
            f.cyl(
                s,
                0.082 * a.cos(),
                1.193,
                0.18 + 0.082 * a.sin(),
                0.016,
                0.007,
                INK,
                0.,
                5,
                0.016,
                1.,
            );
        }
    } else {
        f.box3(s, 0.094, 1.40, 0.056, 0.24, 0.33, 0.085, INK, 0.);
        for row in 0..4 {
            for col in 0..3 {
                f.box3(
                    s,
                    0.027 + 0.068 * col as f32,
                    1.42 + 0.074 * row as f32,
                    0.103,
                    0.05,
                    0.048,
                    0.021,
                    RIM,
                    0.,
                );
            }
        }
        f.box3(s, -0.164, 1.24, 0.07, 0.162, 0.47, 0.085, INK, 0.);
    }
}

fn breaker(f: Frame, s: &mut MeshStream, loose: bool) {
    plinth(f, s);
    f.box3(s, 0., 0.82, 0., 0.78, 1.13, 0.542, ENAMEL, 0.);
    f.box3(s, 0., 1.94, 0.075, 0.84, 0.09, 0.79, RIM, 0.);
    f.box3(s, 0., 1.89, 0.394, 0.53, 0.049, 0.083, [0.94,0.74,0.42], 74.);
    f.box3(s, 0., 1.37, 0.271, 0.49, 0.12, 0.015, INK, 0.);
    f.box3(s, 0., 1.70, 0.278, 0.57, 0.085, 0.018, YELLOW, 0.);
    for k in 0..5 {
        f.box3(
            s,
            -0.20 + k as f32 * 0.1,
            1.70,
            0.29,
            0.046,
            0.085,
            0.018,
            INK,
            0.,
        )
    }
    f.box3(s, 0., 1.027, 0.286, 0.11, 0.23, 0.13, INK, 0.);
    f.box3(s, 0., 1.19, 0.36, 0.21, 0.065, 0.067, YELLOW, 0.);
    if loose {
        f.box3(s, -0.434, 1.88, 0., 0.22, 0.082, 0.107, INK, 0.);
        f.cyl(s, -0.5, 1.305, 0., 0.022, 0.575, INK, 0., 6, 0.025, 1.);
        f.cyl(s, -0.5, 1.246, 0., 0.015, 0.06, YELLOW, 0., 5, 0.015, 1.);
    }
}

pub(super) fn beside_wall(
    solved: &SolvedScene,
    seed: [f32; 2],
    stand: f32,
    h: f32,
    clear: &impl Fn(f32, f32, f32) -> bool,
    reachable: &impl Fn(f32, f32) -> bool,
    road: &impl Fn(f32, f32, f32) -> bool,
) -> Option<ExportFixture> {
    let mut best = None;
    let mut score = f32::INFINITY;
    let mut consider=|x:f32,z:f32,fx:f32,fz:f32,inset:f32|{
        let px = x + fx * inset;
        let pz = z + fz * inset;
        let val = (px - seed[0]).hypot(pz - seed[1]) + 2. * fx.abs().min(fz.abs());
        if val >= score || val > 128. || road(px, pz, 0.48) {
            return;
        }
        let u = px + fx * stand;
        let v = pz + fz * stand;
        if !reachable(u, v)
            || !clear(u, v, 0.96)
            || !clear(px + fx * 0.49, pz + fz * 0.49, 0.60)
        {
            return;
        }
        if [-1., 1.]
            .iter()
            .any(|a| !clear(px + 0.48 * a * fz, pz - 0.48 * a * fx, 0.19))
        {
            return;
        }
        best = Some(ExportFixture { px, pz, fx, fz, h });
        score = val;
    };
    for b in &solved.buildings {
        if b.structure.is_some() {
            continue;
        }
        let (s, c) = b.xform.angle.sin_cos();
        for (i,e) in b.edges.iter().enumerate() {
            // A fitted bay can gain a pane after the shell is built.
            // Keep handsets, panel boxes and their cables off glazing.
            let fitted = (solved.highcross || solved.blackpine) && crate::rooms::windows::bay(b, i, 0).is_some_and(|w|
                matches!(w.treatment, crate::rooms::windows::Treatment::Glass | crate::rooms::windows::Treatment::Boards));
            if fitted || e.has_door
                || e.has_stairs
                || e.has_gangway_door
                || e.touches_building
                || e.is_party
                || e.module == "roller_shutter"
                || e.module.contains("window")
                || e.module.contains("glass")
            {
                continue;
            }
            let fx = e.dir.dx as f32 * c + e.dir.dz as f32 * s;
            let fz = e.dir.dz as f32 * c - e.dir.dx as f32 * s;
            let [x, z] = local_to_world_xf(&b.xform, e.wx, e.wz);
            consider(x,z,fx,fz,0.38);
        }
    }
    // On the working waterfront the nearest usable frontage may be
    // a flood wall. A kiosk needs a solid backing at least a bay wide.
    for w in &solved.urban.resolved_walls {
        if !matches!(w.wall_type.as_str(),"precast_wall"|"brick_wall"|"concrete_wall") {continue}
        let dx=w.bx-w.ax;
        let dz=w.bz-w.az;
        let len=dx.hypot(dz);
        if len<4. {continue}
        let mut d=1.8;
        while d<=len-1.8 {
            let x=w.ax+dx*d/len;
            let z=w.az+dz*d/len;
            for side in [-1.,1.]{
                consider(x,z,-side*dz/len,side*dx/len,0.54);
            }
            d+=2.6;
        }
    }
    best
}
pub(super) fn mounts(phones: &[ExportFixture], pilot: bool) -> Vec<ExportFixture> {
    phones
        .iter()
        .enumerate()
        .map(|(i, &p)| {
            let (x, z, h) = if pilot {
                (0., 0.112, 1.865)
            } else if i == 2 {
                (0., 0.14, 1.26)
            } else {
                (-0.164, 0.171, 1.49)
            };
            ExportFixture {
                px: p.px + x * p.fz + z * p.fx,
                pz: p.pz - x * p.fx + z * p.fz,
                h,
                ..p
            }
        })
        .collect()
}
fn station(f: ExportFixture, l: &ExportedLayout) -> Frame {
    Frame::new(
        f.px,
        game_floor(&l.heights, f.px, f.pz),
        f.pz,
        f.fx.atan2(f.fz),
        1.,
    )
}

// The aperture opens across local Z = 0. Its outer approach crosses
// the cyan rim at the same radius used by Exit::contains in game.hpp.
fn return_apron(s: &mut MeshStream, l: &ExportedLayout, f: Frame) {
    use crate::catalogue::palette::{DINER_RED, IRON, SLATE, TAR, ZINC};
    use crate::footprint::EXIT_RADIUS;
    let surface = |a: f32, r: f32, h: f32| {
        let [x, _, z] = f.pt(a.cos() * r, 0., a.sin() * r);
        [x, game_floor(&l.heights, x, z) + h, z]
    };
    for i in 0..80 {
        let theta = |u: f32| std::f32::consts::TAU * (u + i as f32) / 80.;
        let strip = |s: &mut MeshStream, r0, r1, y, a, b, color, mat| {
            let p = |t, v| surface(theta(t), v, y);
            s.quad(p(a, r0), p(b, r0), p(b, r1), p(a, r1), color, mat, 1., None);
        };
        let p = |j| surface(theta(j), 0.923, 0.051);
        s.tri(surface(0., 0., 0.051), p(1.), p(0.), SLATE, 3., 1., None);
        for (a, b, c) in [
            (0.923, 1.588, IRON),
            (1.588, 2.281, SLATE),
            (2.281, 3.251, IRON),
            (3.251, 3.76, TAR),
        ] {
            strip(s, a, b, 0.051, 0., 1., c, 3.);
        }
        for r in [1.582, 2.273, 3.223, 3.277, 3.684] {
            strip(s, r, r + 0.024, 0.069, 0., 1., ZINC, 3.);
        }
        if i % 2 == 0 {
            strip(
                s,
                EXIT_RADIUS - 0.141,
                EXIT_RADIUS + 0.013,
                0.083,
                0.063,
                0.968,
                [0.188, 0.693, 0.717],
                74.,
            );
            strip(s, 1.177, 1.298, 0.077, 0.026, 1.387, DINER_RED, 3.);
        } else {
            strip(s, 3.375, 3.479, 0.077, 0.343, 0.516, ZINC, 3.);
        }
        if i % 5 == 0 {
            strip(s, 1.347, 3.231, 0.066, 0., 0.074, INK, 3.);
        }
        {
            let (r0, r1) = (3.76, 3.78);
            s.quad(
                surface(theta(0.), r0, 0.051),
                surface(theta(1.), r0, 0.051),
                surface(theta(1.), r1, -0.046),
                surface(theta(0.), r1, -0.046),
                IRON,
                3.,
                1.,
                None,
            );
        }
    }
}

fn exits(s: &mut MeshStream, l: &mut ExportedLayout) {
    use crate::catalogue::palette::{IRON, SLATE};
    use crate::footprint::EXIT_POST;
    use crate::landmarks::{bar, controls::at, transit::projector};
    for e in &l.exits {
        let yaw = if e.z > 0. { PI } else { 0. };
        let y = e.ly - 3.4;
        let f = Frame::new(e.x, y, e.z, yaw, 1.);
        return_apron(s, l, f);
        for side in [-1., 1.] {
            let x = side * EXIT_POST;
            let [px, _, pz] = f.pt(x, 0., 0.);
            let foot = game_floor(&l.heights, px, pz) - y;
            projector(s, at(f, x, 0., 0.), foot, side);
            emit_hull(&mut l.blocks, px, pz, 0., 1.136, 1.474, 1.072 - foot, 0., 0);
            for z in [-0.83, 0.83] {
                emit_hull(&mut l.blocks, px, pz + z, 0., 0.701, 0.33, 1.168 - foot, 0., 0);
            }
            emit_hull(&mut l.blocks, px, pz, 0., 1.071, 1.113, 2.486, 1.05 - foot, 0);
        }
        for h in [2.923, 3.205] {
            f.box3(s, 0., h, 0., 4.746, 0.069, 0.148, IRON, 3.);
        }
        for sign in [-1., 1.] {
            for i in 0..3 {
                let x = (1.572 + i as f32 * 0.232) * sign;
                let dy = if i % 2 == 0 { 0.26 } else { -0.26 };
                bar(
                    s,
                    f,
                    [x, 3.086 - dy * 0.5],
                    [x + 0.232 * sign, 3.086 + dy * 0.5],
                    0.056,
                    0.084,
                    SLATE,
                );
            }
        }
        f.box3(s, 0., 2.807, 0., 3.256, 0.469, 0.284, SLATE, 3.);
        emit_hull(&mut l.blocks, e.x, e.z, 0., 3.253, 0.284, 0.469, 2.807, 0);
        // Live lens in render.cpp reflects assignments and closing time.
        f.box3(s, 0., 3.264, 0., 0.388, 0.028, 0.298, INK, 3.);
        f.box3(s, 0., 3.28, 0., 0.268, 0.216, 0.268, [0.12, 0.22, 0.21], 3.);
        f.box3(s, 0., 3.50, 0., 0.32, 0.059, 0.32, INK, 3.);
        for turn in [0., PI] {
            let g = f.local(0., 0., 0., turn, 1.);
            g.box3(s, 0., 2.837, 0.143, 3.17, 0.409, 0.047, INK, 3.);
            lightbox_text(s, g, &e.name, 3.047, 0.176, [0.902, 0.749, 0.49]);
            for d in [-1., 1.] {
                g.box3(s, 1.494 * d, 2.933, 0.168, 0.033, 0.222, 0.028, CYAN, 74.);
            }
        }
    }
}

fn street_fittings(s: &mut MeshStream, l: &mut ExportedLayout) {
    exits(s, l);
    for &[x, z] in &l.crossing_posts {
        let f = Frame::new(x, game_floor(&l.heights, x, z), z, 0., 1.);
        f.box3(s, 0., -0.12, 0., 0.27, 0.57, 0.27, ENAMEL, 0.);
        f.box3(s, 0., 0.45, 0., 0.112, 2.33, 0.112, INK, 0.);
        f.box3(s, 0., 1.05, 0., 0.13, 0.22, 0.13, YELLOW, 0.);
        f.box3(s, 0., 2.74, 0., 0.292, 0.09, 0.29, ENAMEL, 0.);
        f.box3(s, 0., 2.83, 0., 0.18, 0.18, 0.18, RIM, 0.);
        // The upper lens is reserved for the watch alarm. A hooded
        // downward lamp picks out the crossing even when the watch is off.
        f.box3(s,0.,2.62,0.,0.26,0.12,0.26,[0.47,0.81,1.],74.);
        f.box3(s,0.,2.58,0.,0.16,0.04,0.16,INK,0.);
        emit_hull(&mut l.blocks, x, z, 0., 0.112, 0.112, 2.90, 0., 0);
    }
    for (i, &p) in l.phones.iter().enumerate() {
        kiosk(station(p, l), s, i == 2);
        emit_hull(
            &mut l.blocks,
            p.px,
            p.pz,
            p.fx.atan2(p.fz),
            0.69,
            0.55,
            2.04,
            0.,
            0,
        );
    }
    for (i, p) in l.breakers.clone().into_iter().enumerate() {
        let f = station(p, l);
        breaker(f, s, i == 0);
        if i == 0 {
            add(l, CABLE, f.pt(-0.5, 1.246, 0.), 0.);
        }
        emit_hull(
            &mut l.blocks,
            p.px,
            p.pz,
            p.fx.atan2(p.fz),
            0.78,
            0.54,
            2.03,
            0.,
            0,
        );
    }
}

// Native material 73 carries raster coordinates and a channel in the three
// auxiliary vertex bytes. The quad sits inside the existing TV's black bezel.
fn television(s: &mut MeshStream, f: Frame, scale: f32, channel: u8) {
    let p = |x: f32, y: f32| f.pt(x * scale, y * scale, 0.343 * scale);
    let i = s.verts.len();
    s.quad(
        p(-0.278, 0.185),
        p(0.144, 0.185),
        p(0.144, 0.50),
        p(-0.278, 0.50),
        [0.40, 0.86, 1.],
        73.,
        1.,
        None,
    );
    for (v, corner) in s.verts[i..].iter_mut().zip([0, 1, 3, 3, 2, 0]) {
        v.mat += ((channel * 4 + corner) as f32) / 1024.;
    }
}

fn machinery(scene: &Scene, solved: &SolvedScene, s: &mut MeshStream, l: &mut ExportedLayout) {
    let mut tree = |asset: &str, x: f32, z: f32, scale: f32| {
        let y = game_floor(&l.heights, x, z);
        if asset.contains("pine") || asset.contains("tree") || asset.contains("poplar") {
            add(l, TREES, [x, y + 2.74 * scale, z], 6.);
        } else if asset == "compressor" {
            add(l, COMPRESSOR, [x, y + 0.74, z], 9.);
        }
    };
    for p in &scene.props {
        tree(&p.asset_id, p.x, p.z, p.scale)
    }
    for p in &solved.urban.auto_props {
        tree(p.asset_id, p.x, p.z, p.scale)
    }
    if solved.blackpine {
        use crate::blackpine::{awnings,plant_sound,Plant};
        plant_sound(|pt,k|add(l,match k{
            Plant::Compressor=>COMPRESSOR,Plant::Rollers=>ROLLERS,Plant::Fan=>FAN,
        },pt,7.));
        for [x,z,_,_,_] in awnings(solved){
            add(l,AWNING,[x,game_floor(&l.heights,x,z)+2.58,z],7.);
        }
        for (x,z,_,h) in crate::blackpine::trees(){
            if h>14. {add(l,TREES,[x,game_floor(&l.heights,x,z)+4.7,z],19.);}
        }
    }
    for b in &solved.buildings {
        for p in &b.interior_props {
            let y = b.base_y + p.y;
            let pt = [p.wx, y + p.bounds[1] * 0.6 * p.scale, p.wz];
            match p.asset_id {
                // Leave home televisions quiet. Only the centre tube of
                // a showroom stack is tuned to the local broadcast.
                "display-wall" => {
                    let f=Frame::new(p.wx,y,p.wz,p.angle,1.).local(0.067,0.335,-0.067,0.,1.);
                    television(s,f,1.,(hash(pt)%25) as u8);
                    let [x,y,z]=f.pt(-0.067,0.342,0.343);
                    l.lamps.push(ExportLamp{x,y,z,tint:0});
                }
                "television" => {
                    let f = Frame::new(p.wx, y, p.wz, p.angle, 1.);
                    television(s, f, p.scale, (hash(pt) % 25) as u8);
                    let [x, y, z] = f.pt(-0.067 * p.scale, 0.34 * p.scale, 0.343 * p.scale);
                    l.lamps.push(ExportLamp { x, y, z, tint: 0 });
                }
                crate::exchange::DESK => {
                    let f=Frame::new(p.wx,y,p.wz,p.angle,1.);
                    let [x,y,z]=f.pt(0.,1.34,0.69);
                    l.lamps.push(ExportLamp{x,y,z,tint:2});
                    add(l,FAN,pt,6.);
                }
                "desk-fan" => add(l, FAN, pt, 5.),
                "compressor" | "chest-freezer" | "brine" | "night-chiller" => add(l, COMPRESSOR, pt, 9.),
                "lathe" | "drill-press" => add(l, ROLLERS, pt, 15.),
                _ => {}
            }
        }
        let (sn, cs) = b.xform.angle.sin_cos();
        for e in &b.edges {
            let [x, z] = local_to_world_xf(&b.xform, e.wx, e.wz);
            let nx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
            let nz = e.dir.dz as f32 * cs - e.dir.dx as f32 * sn;
            if e.has_awning || e.has_canopy {
                add(
                    l,
                    AWNING,
                    [x + nx * 0.82, b.base_y + 2.44, z + nz * 0.82],
                    7.,
                );
            }
            if e.has_door && !e.touches_building && !e.is_party {
                add(
                    l,
                    DRAFT,
                    [x + nx * 0.57, b.base_y + 1.84, z + nz * 0.57],
                    17.,
                );
            }
        }
    }
    for body in &solved.road_network.closed_zones {
        if !body.gt.water {
            continue;
        }
        for i in 0..body.pts.len() {
            let a = glam::Vec2::from_array(body.pts[i]);
            let b = glam::Vec2::from_array(body.pts[(i + 1) % body.pts.len()]);
            let n = (a.distance(b) / 14.).ceil().max(1.) as usize;
            for k in 0..n {
                let p = a.lerp(b, (k as f32 + 0.5) / n as f32);
                add(
                    l,
                    QUAY,
                    [p.x, game_floor(&l.heights, p.x, p.y) + 0.18, p.y],
                    9.,
                );
            }
        }
    }
}

pub(super) fn install(
    scene: &Scene,
    solved: &SolvedScene,
    verts: &mut Vec<Vertex>,
    l: &mut ExportedLayout,
) {
    let mut s = MeshStream::with_capacity(16000);
    street_fittings(&mut s, l);
    if crate::raids::is_raid(&scene.name) {
        let [x,z]=l.lift_anchor;
        let district=crate::raids::ROTATION.iter().position(|r|r.0==scene.name).unwrap();
        crate::landmarks::transit::lift(&mut s,Frame::new(x,lift_datum([x,z],&l.heights),z,0.,1.),district);
        arrivals(&mut s,l,scene,district);
        // Four recessed uplights in the Exchange's planted strip. Use
        // the final tree positions so an editor adjustment keeps the throw.
        if scene.name=="meridian-ward" {
            for p in scene.props.iter().filter(|p| (0.0..=28.).contains(&p.x)
                && (-50.0..=-43.2).contains(&p.z)
                && matches!(p.asset_id.as_str(),"ash"|"apple")).take(4) {
                let (x,z)=(p.x,p.z+0.91);
                let y=solved.terrain.surface(&solved.road_network,x,z);
                let f=Frame::new(x,y,z,0.,1.);
                f.box3(&mut s,0.,-0.11,0.,0.39,0.175,0.32,INK,0.);
                f.box3(&mut s,0.,0.065,0.,0.26,0.027,0.21,[0.20,0.93,1.],74.);
                for side in [-1.,1.]{
                    f.box3(&mut s,side*0.063,0.094,0.,0.021,0.018,0.23,RIM,0.);
                }
                add(l,16,f.pt(0.,0.1,0.),0.);
            }
        }
    }
    machinery(scene, solved, &mut s, l);
    if solved.blackpine || solved.highcross {
        crate::blackpine::breaks(&mut s, solved, |x,z| {
            l.sites.iter().any(|site|site.level==0 && (site.sx-x).hypot(site.sz-z)<1.29)
        });
    }
    verts.extend(s.verts);
    fixtures(verts, l);
    if solved.highcross {
        for ([x,y,z],seed) in crate::highcross::signals() {
            l.sources.push(Source{x,y,z,kind:17,seed});
        }
    }
    // Each pole gets the azimuth of its physical arm. Neon, windows and
    // the fluorescent strips in the shops don't attract a Moth.
    for lamp in &solved.urban.street_lamps {
        let reach = crate::urban_wfc::StreetLamp::OUTREACH;
        let x = lamp.x + reach * lamp.angle.sin();
        let z = lamp.z + reach * lamp.angle.cos();
        let y = solved.terrain.road_height(lamp.x, lamp.z) + 0.14 + lamp.lens_height();
        if let Some(i) = l.lamps.iter().position(|p|
            (p.x-x).abs()<0.01 && (p.z-z).abs()<0.01 && (p.y-y).abs()<0.15)
        {
            l.streetlights.push(i as u32);
            l.beams.push(([lamp.angle.sin(), lamp.angle.cos()], lamp.yard));
        }
    }
}

// Shielded service lamps are bolted to the inward wall of each insertion
// court. The fixture colour and bay number are shared with the wayfinding.
fn arrivals(s: &mut MeshStream, l: &ExportedLayout, scene: &Scene, district: usize) {
    for (k, m) in scene.markers.iter().filter(|m| m.kind == "player_spawn").enumerate() {
        let inward = -m.z.signum();
        let z = m.z + inward * 4.;
        let f = Frame::new(
            m.x,
            game_floor(&l.heights, m.x, z),
            z - inward * 0.25,
            if inward > 0. { PI } else { 0. },
            1.,
        );
        let colour = if k >= 3 { [1., 0.58, 0.24] } else { [0.31, 0.78, 1.] };
        f.box3(s, 0., 1.79, 0.132, 1.47, 0.51, 0.132, ENAMEL, 0.);
        f.box3(s, 0., 2.28, 0.264, 1.62, 0.137, 0.42, INK, 0.);
        f.box3(s, 0., 2.226, 0.36, 1.27, 0.07, 0.117, colour, 74.);
        for end in [-1., 1.] {
            f.box3(s, end * 0.724, 2.188, 0.284, 0.09, 0.103, 0.355, INK, 0.);
            f.box3(s, end * 0.698, 1.834, 0.205, 0.036, 0.346, 0.024, colour, 0.);
        }
        lightbox_text(
            s,
            f,
            &format!("{} 0{}", if k >= 3 { "S" } else { "N" }, k % 3 + 1),
            2.005,
            0.209,
            colour,
        );
        for end in [-1., 1.] {
            f.box3(s, end * 0.58, 1.85, 0.016, 0.072, 0.49, 0.30, RIM, 0.);
        }
        f.box3(s, -0.67, 0.04, -0.10, 0.041, 1.75, 0.047, RIM, 0.);
        // The last solid bay of each court faces the protected approach.
        let side = if m.label == "East" { 1. } else { -1. };
        let x = m.x + side * 5.34;
        let bay = Frame::new(
            x,
            game_floor(&l.heights, x, z),
            z - inward * 0.192,
            if inward > 0. { PI } else { 0. },
            1.,
        );
        crate::landmarks::transit::mouth(s, bay, k % 3 + 1, inward > 0., district, -side * inward);
    }
}
