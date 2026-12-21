//! Machinery from the original studies in art/districts/after-dark.
//! Frames are local to an equipment face (+Z toward the viewer).
use crate::catalogue::{palette::*, tint};
use crate::mesh_builder::{Frame, MeshStream};
use crate::wfc_solver::{local_to_world_xf, SolvedBuilding};
use std::f32::consts::{FRAC_PI_2, PI, TAU};

type Colour = [f32; 3];

// A turned face with a raised rim. Used for the tide gauge and tape reels.
pub fn disc(s: &mut MeshStream, f: Frame, r: f32, depth: f32, col: Colour, mat: f32, n: usize) {
    let point = |k: usize, z| {
        let a = k as f32 * TAU / n as f32;
        f.pt(r * a.cos(), r * a.sin(), z)
    };
    for k in 0..n {
        s.tri(
            f.pt(0., 0., depth),
            point(k, depth),
            point(k + 1, depth),
            col,
            mat,
            1.,
            None,
        );
        s.quad(
            point(k, 0.),
            point(k + 1, 0.),
            point(k + 1, depth),
            point(k, depth),
            tint(col, 0.67),
            3.,
            1.,
            None,
        );
    }
}

// Narrow solid rectangular stock in the face plane. Use the same cross
// section for diagonal ironwork and pipes as for the straight runs.
pub fn bar(s: &mut MeshStream, f: Frame, a: [f32; 2], b: [f32; 2], w: f32, d: f32, col: Colour) {
    let dx = b[0] - a[0];
    let dy = b[1] - a[1];
    let k = w * 0.5 / dx.hypot(dy).max(0.001);
    let pt =
        |p: [f32; 2], side: f32, z: f32| f.pt(p[0] - side * dy * k, p[1] + side * dx * k, z * d);
    let corners = |z| [pt(a, -1., z), pt(b, -1., z), pt(b, 1., z), pt(a, 1., z)];
    let back = corners(-0.5);
    let face = corners(0.5);
    for i in 0..4 {
        let j = (i + 1) % 4;
        s.quad(back[i], back[j], face[j], face[i], col, 3., 1., None);
    }
    s.quad(face[0], face[1], face[2], face[3], col, 3., 1., None);
    s.quad(back[3], back[2], back[1], back[0], col, 3., 1., None);
}

// Bonded Stores. The dial measures water in the dock, not time. Both
// pressure lines return to the wall just above the shelter. Everything
// projecting over the doorstep clears the raised roller doors.
pub fn gauge(s: &mut MeshStream, b: &SolvedBuilding) {
    // The dial faces the eastern quay. Nearby road edits can put the
    // solver's street frontage on the west loading doors instead.
    let east = |e: &crate::wfc_solver::ExtEdge| local_to_world_xf(&b.xform, e.wx, e.wz)[0];
    let Some(entry) = b
        .edges
        .iter()
        .filter(|e| e.has_door)
        .max_by(|a, b| east(a).total_cmp(&east(b)))
    else {
        return;
    };
    let [x, z] = local_to_world_xf(&b.xform, entry.wx, entry.wz);
    let yaw = (entry.dir.dx as f32).atan2(entry.dir.dz as f32) + b.xform.angle;
    let f = Frame::new(x, b.base_y, z, yaw, 1.);
    let orange = [0.98, 0.32, 0.058];
    // Weak backlighting under the painted graduations keeps the tide
    // readable from across the wet apron without lighting the whole shed.
    let face = [0.488, 0.385, 0.256];
    // Stepped parapet with a pitched cap and a ribbed backing plate.
    let c = f.local(0., b.style.story_height + 0.63, 0.23, 0., 1.);
    c.box3(s, 0., -0.79, -0.46, 7.86, 1.01, 0.54, BRINE, 56.);
    c.box3(s, 0., -0.63, -0.19, 5.16, 2.27, 0.38, BRINE, 56.);
    for sign in [-1., 1.] {
        let back = c.local(0., 0., -0.145, 0., 1.);
        bar(s, back, [0., 2.16], [sign * 2.68, 1.64], 0.147, 0.62, SLATE);
        c.box3(s, 3.285 * sign, 0.21, -0.43, 1.36, 0.12, 0.68, SLATE, 3.);
        let a = c.pt(0., 1.6, 0.);
        let d = c.pt(sign * 2.58, 1.6, 0.);
        let top = c.pt(0., 2.16, 0.);
        s.tri(a, d, top, BRINE, 56., 1., Some([yaw.sin(), 0., yaw.cos()]));
        let pipe = c.local(0., 0., 0.036, 0., 1.);
        let path = [
            [1.28, -0.83],
            [1.73, -1.29],
            [2.11, -1.29],
            [2.33, -1.52],
            [2.33, -2.17],
        ];
        for seg in path.windows(2) {
            let pt = |i: usize| [seg[i][0] * sign, seg[i][1]];
            bar(s, pipe, pt(0), pt(1), 0.199, 0.215, CREAM);
        }
        pipe.box3(s, sign * 2.33, -2.2, 0., 0.33, 0.123, 0.31, IRON, 3.);
        pipe.box3(s, sign * 2.33, -1.84, 0., 0.24, 0.078, 0.265, SLATE, 3.);
    }
    disc(s, c, 1.91, 0.185, INK, 3., 48);
    disc(
        s,
        c.local(0., 0., 0.186, 0., 1.),
        1.804,
        0.052,
        CHALK,
        3.,
        48,
    );
    disc(
        s,
        c.local(0., 0., 0.239, 0., 1.),
        1.737,
        0.032,
        face,
        74.,
        48,
    );
    let scale = c.local(0., 0., 0.28, 0., 1.);
    for i in 0..60 {
        let a = TAU * i as f32 / 60.;
        let point = |r: f32| [a.cos() * r, a.sin() * r];
        let major = i % 5 == 0;
        bar(
            s,
            scale,
            point(1.68),
            point(if major { 1.31 } else { 1.52 }),
            if major { 0.067 } else { 0.03 },
            0.025,
            INK,
        );
        if i % 15 == 0 {
            disc(
                s,
                c.local(1.89 * a.cos(), 1.89 * a.sin(), 0.187, 0., 1.),
                0.13,
                0.087,
                SLATE,
                3.,
                8,
            );
        }
    }
    bar(
        s,
        c.local(0., 0., 0.309, 0., 1.),
        [-0.28, -0.32],
        [1.01, 1.18],
        0.181,
        0.04,
        INK,
    );
    bar(
        s,
        c.local(0., 0., 0.354, 0., 1.),
        [0., 0.],
        [1.05, 1.21],
        0.118,
        0.06,
        orange,
    );
    disc(
        s,
        c.local(0., 0., 0.413, 0., 1.),
        0.212,
        0.079,
        IRON,
        3.,
        12,
    );
    disc(
        s,
        c.local(0., 0., 0.493, 0., 1.),
        0.104,
        0.041,
        orange,
        3.,
        10,
    );
    // Canvas strips. Tilt the shelter down toward the quay.
    let end = f.local(0., 0., 0., -FRAC_PI_2, 1.);
    for i in -4..=4 {
        bar(
            s,
            end.local(0., 0., -0.438 * i as f32, 0., 1.),
            [0., 3.85],
            [1.12, 3.37],
            0.116,
            0.438,
            if i % 2 == 0 { orange } else { CREAM },
        );
    }
    f.box3(s, 0., 3.25, 1.12, 4.03, 0.112, 0.105, IRON, 3.);
    for sign in [-1., 1.] {
        bar(
            s,
            end.local(0., 0., 1.75 * sign, 0., 1.),
            [0., 2.86],
            [1.06, 3.31],
            0.079,
            0.09,
            IRON,
        );
    }
    f.box3(s, 0., 3.39, 0.48, 0.92, 0.08, 0.24, [1., 0.65, 0.19], 74.);
    // Rescue float on the solid end bay and service ladder by the shutter.
    let ring = f.local(5.84, 1.67, 0.155, 0., 1.);
    for i in 0..24 {
        let point = |k: usize| {
            let a = TAU * k as f32 / 24.;
            [0.59 * a.cos(), 0.59 * a.sin()]
        };
        bar(
            s,
            ring,
            point(i),
            point(i + 1),
            0.182,
            0.197,
            if i % 6 < 2 { CREAM } else { DINER_RED },
        );
    }
    for x in [4.33, 4.79] {
        f.box3(s, x, 0.45, 0.24, 0.071, 5.61, 0.067, IRON, 3.);
        for y in [0.62, 2.74, 5.28] {
            f.box3(s, x, y, 0.105, 0.064, 0.07, 0.24, IRON, 3.);
        }
    }
    for i in 0..17 {
        f.box3(
            s,
            4.56,
            0.63 + 0.318 * i as f32,
            0.24,
            0.47,
            0.049,
            0.057,
            SLATE,
            3.,
        );
    }
}

// One travelling hoist on the old mail siding. Measure both the inclined
// leg meshes and their short collision slices from the same two anchors.
pub const MAIL_SIDING: &str = "West freight siding";
const RAIL: f32 = 7.46;
const STEEL: [f32; 3] = [0.945, 0.478, 0.087];
const GRIP: [f32; 3] = [0.62, 0.242, 0.074];
pub struct Leg {
    pub x: f32,
    pub foot: f32,
    pub head: f32,
}
pub fn legs() -> impl Iterator<Item = Leg> {
    [-7.55, 7.55].into_iter().flat_map(|x| {
        [-1., 1.].into_iter().map(move |sign| Leg {
            x,
            foot: sign * 3.36,
            head: sign * 0.27,
        })
    })
}
impl Leg {
    pub fn solids(&self) -> impl Iterator<Item = ([f32; 3], [f32; 3])> + '_ {
        let h = RAIL / 20.;
        let foot = ([self.x, -0.26, self.foot], [0.84, 0.71, 0.87]);
        std::iter::once(foot).chain((0..20).map(move |k| {
            let z = self.foot + (self.head - self.foot) * (k as f32 + 0.5) / 20.;
            ([self.x, h * k as f32, z], [0.53, h, 0.67])
        }))
    }
}

pub fn hoist(s: &mut MeshStream, f: Frame) {
    let side = f.local(0., 0., 0., -FRAC_PI_2, 1.);
    for leg in legs() {
        let cross = side.local(0., 0., -leg.x, 0., 1.);
        let a = [leg.foot, 0.];
        let b = [leg.head, RAIL];
        bar(s, cross, a, b, 0.54, 0.53, STEEL);
        for z in [-0.283, 0.283] {
            bar(s, cross.local(0., 0., z, 0., 1.), a, b, 0.612, 0.038, GRIP);
            bar(
                s,
                cross.local(0., 0., z * 1.09, 0., 1.),
                a,
                b,
                0.48,
                0.028,
                STEEL,
            );
        }
        let ([x, y, z], [w, h, d]) = leg.solids().next().unwrap();
        f.box3(s, x, y, z, w, h, d, IRON, 3.);
        f.box3(s, x, 0.41, z, 0.88, 0.094, 0.93, TAR, 3.);
    }
    for x in [-7.55, 7.55] {
        f.box3(s, x, 4.69, 0., 0.335, 0.247, 2.74, STEEL, 3.);
        f.box3(s, x, 7.15, 0., 0.947, 0.416, 1.56, GRIP, 3.);
    }
    f.box3(s, 0., RAIL, 0., 16.36, 0.602, 0.55, STEEL, 3.);
    for y in [RAIL, RAIL + 0.6] {
        f.box3(s, 0., y, 0., 16.56, 0.08, 0.738, TAR, 3.);
    }
    // Cable loops gathered at the end of the track.
    for i in 0..4 {
        let loop_f = f.local(-6.66 + i as f32 * 1.32, RAIL, 0.29, 0., 1.);
        let point = |n: usize| {
            let a = n as f32 * PI / 6.;
            [a.cos() * 0.615, -a.sin() * (0.64 + 0.119 * i as f32)]
        };
        for k in 0..6 {
            bar(s, loop_f, point(k), point(k + 1), 0.044, 0.045, TAR);
        }
    }
    let trolley = f.local(0.84, 0., 0., 0., 1.);
    trolley.box3(s, 0., 5.21, 0., 0.863, 0.674, 0.49, STEEL, 3.);
    trolley.box3(s, 0., 7.28, 0., 2.46, 0.335, 1.24, GRIP, 3.);
    trolley.box3(s, 0.32, 7.57, 0., 1.47, 1.08, 1.13, IRON, 3.);
    for sign in [-1., 1.] {
        let face = trolley.local(0., 0., 0., if sign > 0. { 0. } else { PI }, 1.);
        for x in [-0.84, 0.84] {
            let hub = face.local(x, 7.38, 0.619, 0., 1.);
            disc(s, hub, 0.233, 0.127, INK, 3., 12);
            disc(
                s,
                hub.local(0., 0., 0.129, 0., 1.),
                0.102,
                0.045,
                STEEL,
                3.,
                8,
            );
        }
        for k in 0..6 {
            face.box3(
                s,
                0.32 * sign + (k as f32 - 2.5) * 0.187,
                7.9,
                0.58,
                0.09,
                0.58,
                0.06,
                TAR,
                3.,
            );
        }
        face.box3(s, 0.282, 5.59, 0., 0.046, 1.697, 0.046, TAR, 3.);

        disc(
            s,
            face.local(0., 5.54, 0.247, 0., 1.),
            0.197,
            0.072,
            IRON,
            3.,
            12,
        );
    }
    // Swivel and J hook remain clear of the van roof.
    let hook = [
        [0., 5.27],
        [0., 4.99],
        [-0.243, 4.81],
        [-0.22, 4.57],
        [-0.07, 4.41],
        [0.173, 4.43],
        [0.3, 4.69],
    ];
    for p in hook.windows(2) {
        bar(s, trolley, p[0], p[1], 0.133, 0.157, INK);
    }
    let signal = f.local(-7.55, 3.49, 2.21, 0., 1.);
    signal.box3(s, 0., -0.831, 0., 0.599, 1.65, 0.272, TAR, 3.);
    for n in -1..=1 {
        let glass = signal.local(0., n as f32 * 0.509, 0.146, 0., 1.);
        disc(s, glass, 0.226, 0.121, SLATE, 3., 16);
        let (c, mat) = if n == 0 {
            ([1., 0.042, 0.163], 74.)
        } else {
            (INK, 3.)
        };
        disc(
            s,
            glass.local(0., 0., 0.129, 0., 1.),
            0.175,
            0.09,
            c,
            mat,
            16,
        );
        glass.box3(s, 0., 0.219, 0.121, 0.51, 0.047, 0.422, IRON, 3.);
    }
    let stop = f.local(-7.55, 0.63, 3.55, 0., 1.);
    stop.box3(s, 0., 0., 0., 1.239, 0.72, 0.131, TAR, 3.);
    for sign in [-1., 1.] {
        bar(
            s,
            stop.local(0., 0., 0.08, 0., 1.),
            [sign * 0.536, 0.601],
            [0., 0.139],
            0.183,
            0.048,
            CREAM,
        );
    }
    // Single work lamp and cage over the other trestle.
    f.box3(s, 7.55, 7.92, 0.789, 0.148, 0.148, 2.012, IRON, 3.);
    f.box3(s, 7.55, 7.78, 1.7, 0.677, 0.197, 0.612, TAR, 3.);
    f.box3(
        s,
        7.55,
        7.59,
        1.7,
        0.521,
        0.192,
        0.435,
        [1., 0.64, 0.23],
        74.,
    );
}
