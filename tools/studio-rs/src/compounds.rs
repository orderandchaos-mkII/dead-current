//! Occupied pieces of city and industry with no walkable interior.
//! One survey drives the perimeter collision, model and two map projections.
//! Local X is the long run of the timber, pipe rack or centrifuge bridge.
use crate::{
    blackpine::stock_rod as rod,
    highcross::enamel::{marked_pier, ACID, ELECTRIC, HOT_PINK, RUBINE},
    mesh_builder::{Frame, MeshStream},
    terrain::TerrainField,
};
use std::f32::consts::{FRAC_PI_2, PI};

type Paint = [f32; 3];
const BASE: Paint = [0.394, 0.411, 0.439];
const TIN: Paint = [0.285, 0.338, 0.369];
const COAL: Paint = [0.093, 0.119, 0.152];
const SAND: Paint = [0.671, 0.583, 0.442];
const WOOD: Paint = [0.399, 0.245, 0.155];
const OXIDE: Paint = [0.544, 0.193, 0.092];

#[derive(Clone, Copy)]
enum Plant {
    Intake,
    ColdRoom,
    Return,
    Timber,
    Clarifier,
    Cradle,
    Tailings,
}
use Plant::*;

struct Site {
    name: &'static str,
    plan: [f32; 5],
    height: f32,
    plant: Plant,
}

// X, Z, width, depth, bearing clockwise on the plan, then the solid
// height above grade. The city blocks join the blind ends of two towers.
#[rustfmt::skip]
const CITY: [Site; 3] = [
    Site {name:"Intake court",   plan:[-149.,-104.,26.,36.,16.], height:4.6, plant:Intake},
    Site {name:"Chilled stores", plan:[-64.,-268.,32.,16.,0.],  height:6.4, plant:ColdRoom},
    Site {name:"Return mains",   plan:[55.,216.,19.,34.,27.],   height:3.9, plant:Return},
];
#[rustfmt::skip]
const WORKS: [Site; 4] = [
    Site {name:"Green timber",    plan:[-151.,-316.,56.,17.,4.], height:4.1,  plant:Timber},
    Site {name:"Slag clarifiers", plan:[150.,-286.,61.,29.,-4.], height:3.15, plant:Clarifier},
    Site {name:"Log cradle",      plan:[-284.,46.,47.,15.,-11.], height:3.3,  plant:Cradle},
    Site {name:"Tailings cells",  plan:[-82.,382.,49.,23.,-6.],  height:2.95, plant:Tailings},
];

fn sites(works: bool) -> &'static [Site] {
    if works {
        &WORKS
    } else {
        &CITY
    }
}

pub fn survey(works: bool) -> Vec<(&'static str, [f32; 5], f32)> {
    sites(works)
        .iter()
        .map(|s| (s.name, s.plan, s.height))
        .collect()
}

// Canopies have a roof but open sides. They must protect against rain
// without switching footsteps, ambient sound or fog to indoor treatment.
pub fn canopy(works: bool) -> [f32; 5] {
    if works {
        [-181.5, 356., 9., 3.25, -40.8f32.to_radians()]
    } else {
        [45., 125.6, 9.8, 4.1, 8f32.to_radians()]
    }
}

pub fn build(s: &mut MeshStream, terrain: &TerrainField, works: bool) {
    for site in sites(works) {
        let [x, z, w, d, angle] = site.plan;
        let h = site.height;
        let f = Frame::new(x, terrain.height(x, z), z, -angle.to_radians(), 1.);
        // One solid, shared by the navigation, ballistic and visibility tests.
        // The plinth continues under the undulating ground at the timber yards.
        let logs = matches!(site.plant, Timber | Cradle);
        let material = if logs {
            135.
        } else if works {
            138.
        } else {
            113.
        };
        f.box3(
            s,
            0.,
            -0.61,
            0.,
            w,
            h + 0.61,
            d,
            if logs { WOOD } else { BASE },
            material,
        );
        if s.recording() {
            continue;
        }
        if logs {
            boom(s, f, w, d, h, matches!(site.plant, Cradle));
            continue;
        }
        let colour = match site.plant {
            Intake => ELECTRIC,
            ColdRoom => ACID,
            Return => RUBINE,
            Clarifier => HOT_PINK,
            _ => OXIDE,
        };
        for (wall, a) in [0., FRAC_PI_2, PI, -FRAC_PI_2].into_iter().enumerate() {
            let (width, depth) = if wall % 2 == 0 { (w, d) } else { (d, w) };
            let face = f
                .local(0., 0., 0., a, 1.)
                .local(0., 0., depth * 0.5, 0., 1.);
            revetment(
                s,
                face,
                width,
                h,
                colour,
                (wall + width as usize) % 15,
                works,
            );
        }
        if works {
            water(s, f, w, d, h, colour, matches!(site.plant, Clarifier));
        } else {
            plant_room(s, f, w, d, h, colour, site.plant);
        }
    }
    waiting(s, terrain, works);
    if !works {
        wash(s);
    }
}

fn revetment(s: &mut MeshStream, f: Frame, w: f32, h: f32, colour: Paint, id: usize, works: bool) {
    let metal = if works { 139. } else { 3. };
    let bays = (w / 4.65).round() as usize;
    let width = w / bays as f32;
    f.box3(s, 0., h - 0.308, 0.038, w + 0.24, 0.195, 0.27, COAL, metal);
    f.box3(s, 0., 0.13, 0.035, w, 0.34, 0.19, TIN, metal);
    for i in 0..bays {
        let x = (i as f32 + 0.5) * width - w * 0.5;
        let left = x - width * 0.5 + 0.16;
        let accent = (i + id) % 4 == 0;
        if i == 1 || i + 2 == bays {
            marked_pier(
                s,
                f,
                [left, 0.04, 0.13],
                [0.59, h - 0.22, 0.38],
                i == 1,
                ((i + id) % 16) as u8,
                colour,
            );
        } else {
            f.box3(s, left, 0.04, 0.103, 0.257, h - 0.15, 0.32, TIN, metal);
        }
        if accent || (!works && i % 3 == 1) {
            // Rain hoods, deep louvres and the heat stain above the vent.
            let z = 0.075;
            let y = h - 1.84;
            f.box3(s, x, y, z, width * 0.54, 1.12, 0.18, COAL, metal);
            for n in 0..5 {
                f.box3(
                    s,
                    x,
                    y + 0.105 + n as f32 * 0.211,
                    0.171,
                    width * 0.51,
                    0.099,
                    0.136,
                    TIN,
                    metal,
                );
            }
            f.box3(
                s,
                x,
                y + 1.13,
                0.143,
                width * 0.63,
                0.094,
                0.413,
                colour,
                metal,
            );
        } else if works {
            f.box3(s, x, h + 0.14, 0., width - 0.24, 0.122, 0.14, TIN, metal);
            for dx in [-0.44, 0.44] {
                f.box3(
                    s,
                    x + dx * width,
                    h - 0.24,
                    0.,
                    0.118,
                    1.25,
                    0.118,
                    TIN,
                    metal,
                );
            }
            f.box3(
                s,
                x,
                h + 0.93,
                0.,
                width - 0.18,
                0.094,
                0.148,
                if i % 3 == 2 { colour } else { TIN },
                metal,
            );
        } else {
            f.box3(
                s,
                x,
                h - 1.01,
                0.064,
                width - 0.83,
                0.19,
                0.16,
                colour,
                metal,
            );
            for j in 0..3 {
                f.box3(
                    s,
                    x - width * 0.246 + j as f32 * 0.18,
                    0.61,
                    0.062,
                    0.094,
                    0.57,
                    0.145,
                    COAL,
                    metal,
                );
            }
        }
    }
}

// Inactive treatment bowls with a fixed rake arm. The two drives are
// parked at different angles, keeping the silhouette legible at distance.
fn water(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, colour: Paint, slag: bool) {
    let r = d * 0.419;
    for sign in [-1., 1.] {
        let angle = if slag {
            sign * 0.31 - 0.28
        } else {
            0.61 - sign * 0.25
        };
        let g = f.local(w * 0.253 * sign, h, 0., angle, 1.);
        let lip = if slag && sign > 0. { 2.41 } else { 1.46 };
        g.cyl(s, 0., -0.03, 0., r, lip, TIN, 138., 22, r + 0.29, 1.);
        g.cyl(
            s,
            0.,
            lip - 0.113,
            0.,
            r + 0.317,
            0.183,
            colour,
            139.,
            22,
            r + 0.317,
            1.,
        );
        g.cyl(
            s,
            0.,
            lip + 0.057,
            0.,
            r - 0.166,
            0.039,
            COAL,
            139.,
            22,
            r - 0.166,
            1.,
        );
        g.cyl(s, 0., lip, 0., 1.22, 1.24, BASE, 138., 10, 0.934, 1.);
        g.box3(
            s,
            0.,
            lip + 0.71,
            0.,
            2. * r + 0.94,
            0.31,
            1.73,
            OXIDE,
            139.,
        );
        for a in [-1., 1.] {
            for i in -4..=4 {
                g.box3(
                    s,
                    i as f32 * r * 0.244,
                    lip + 0.99,
                    0.752 * a,
                    0.108,
                    1.071,
                    0.114,
                    TIN,
                    139.,
                );
            }
            g.box3(
                s,
                0.,
                lip + 1.987,
                0.752 * a,
                2. * r + 0.14,
                0.094,
                0.132,
                SAND,
                139.,
            );
        }
        g.box3(s, 0., lip + 1.027, 0., 3.04, 2.47, 2.12, BASE, 136.);
        g.box3(s, 0., lip + 3.497, 0., 3.49, 0.23, 2.51, colour, 139.);
        g.box3(s, 0., lip + 1.956, 1.073, 2.41, 0.901, 0.13, COAL, 139.);
    }
    for x in [-1.11, 0., 1.11] {
        rod(
            s,
            f,
            [x, h + 0.563, -d * 0.48],
            [x, h + 0.563, d * 0.48],
            0.42,
            8,
            OXIDE,
            139.,
        );
    }
}

fn boom(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, cradle: bool) {
    // Sawn faces point down the haul road. The busier end shows the
    // individual ends, while the long side reads as several bound loads.
    let lifts = if cradle { 5 } else { 7 };
    let count = if cradle { 4 } else { 5 };
    let len = w / count as f32;
    let step = h / lifts as f32;
    let paint = if cradle { ELECTRIC } else { ACID };
    for sign in [-1., 1.] {
        let g = f.local(sign * (w * 0.5 - 0.041), 0., 0., sign * FRAC_PI_2, 1.);
        let stems = (d / step) as i32;
        for row in 0..lifts {
            let y = (row as f32 + 0.52) * step;
            for col in 0..stems {
                let n = (row * 23 + col * 19 + (sign > 0.) as i32 * 3) as usize;
                let x = (col as f32 - 0.5 * (stems - 1) as f32) * step;
                let depth = 0.122 + 0.034 * (n % 5) as f32;
                let radius = step * (0.46 - 0.023 * (n % 3) as f32);
                let end = [SAND, [0.525, 0.352, 0.201], [0.697, 0.523, 0.317]][n % 3];
                rod(s, g, [x, y, 0.], [x, y, depth], radius, 7, end, 135.);
                if n % 9 == 0 {
                    g.box3(s, x, y - 0.048, depth, 0.172, 0.104, 0.036, paint, 139.);
                }
            }
        }
        let side = f.local(0., 0., sign * d * 0.5, if sign > 0. { 0. } else { PI }, 1.);
        for bay in 0..count {
            let x = len * (bay as f32 + 0.5) - w * 0.5;
            for j in 0..lifts {
                let y = step * (j as f32 + 0.55);
                let dye = [WOOD, OXIDE, [0.326, 0.231, 0.188]][(bay + j) as usize % 3];
                rod(
                    s,
                    side,
                    [x - len * 0.494, y, -0.184],
                    [x + len * 0.493, y, -0.184],
                    step * 0.489,
                    7,
                    dye,
                    135.,
                );
            }
            for a in [-0.34, 0.34] {
                side.box3(
                    s,
                    x + len * a,
                    0.,
                    0.118,
                    0.163,
                    h + 0.28,
                    0.224,
                    COAL,
                    139.,
                );
                side.box3(s, x + len * a, 1.19, 0.233, 0.214, 0.52, 0.061, paint, 139.);
            }
            if cradle {
                side.box3(s, x, 0., 0.149, 0.36, h + 1.12, 0.32, OXIDE, 139.);
                side.box3(s, x, h + 0.65, 0.149, 0.43, 0.328, 0.36, SAND, 139.);
            }
        }
    }
    for i in 0..count {
        let x = len * (i as f32 + 0.5) - w * 0.5;
        let y = h + 0.17 + 0.137 * (i % 2) as f32;
        f.box3(
            s,
            x,
            h - 0.019,
            0.,
            len - 0.17,
            y - h,
            d - 0.129,
            if i % 3 == 0 { TIN } else { WOOD },
            if i % 3 == 0 { 136. } else { 135. },
        );
        for j in [-0.34, 0.34] {
            f.box3(
                s,
                x + j * len,
                y - 0.071,
                0.,
                0.174,
                0.131,
                d + 0.326,
                COAL,
                139.,
            );
        }
    }
}

fn plant_room(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32, colour: Paint, kind: Plant) {
    let g = f.local(0., h, 0., 0., 1.);
    if matches!(kind, ColdRoom) {
        for i in 0..5 {
            let x = (i as f32 - 2.) * 5.4;
            let t = if i == 2 { 3.61 } else { 2.32 };
            g.box3(s, x, 0., 0., 4.91, t, 9.8, TIN, 115.);
            for sign in [-1., 1.] {
                g.box3(s, x, t - 0.28, sign * 4.9, 4.88, 0.19, 0.058, colour, 3.);
                g.cyl(s, x, t, sign * 2.4, 1.85, 0.967, BASE, 3., 12, 1.74, 1.);
                g.cyl(
                    s,
                    x,
                    t + 0.966,
                    sign * 2.4,
                    1.516,
                    0.084,
                    COAL,
                    3.,
                    12,
                    1.516,
                    1.,
                );
            }
        }
        rod(
            s,
            g,
            [-w * 0.5, 0.665, 6.12],
            [w * 0.5, 0.665, 6.12],
            0.51,
            8,
            OXIDE,
            3.,
        );
        return;
    }
    let heat = matches!(kind, Return);
    for (i, x) in [-0.28, 0., 0.28].into_iter().enumerate() {
        let x = x * w;
        let radius = if heat { 1.13 } else { 0.757 };
        let y = radius + 0.617;
        let end = d * 0.5 - 1.51;
        let paint = if heat && i == 1 { OXIDE } else { TIN };
        for sign in [-1., 1.] {
            let z = sign * end;
            let height = if heat {
                (4 + i * 3) as f32
            } else {
                8.52 - sign * 2.72
            };
            g.cyl(s, x, 0., z, radius, height, paint, 3., 10, radius, 1.);
            for v in [0.26, 0.92] {
                g.cyl(
                    s,
                    x,
                    height * v,
                    z,
                    radius + 0.064,
                    0.264,
                    colour,
                    3.,
                    10,
                    radius + 0.064,
                    1.,
                );
            }
            g.cyl(
                s,
                x,
                height,
                z,
                radius + 0.17,
                0.359,
                COAL,
                3.,
                10,
                radius + 0.17,
                1.,
            );
        }
        rod(s, g, [x, y, -end], [x, y, end], radius, 10, paint, 3.);
        for j in -2..=2 {
            let z = j as f32 * d * 0.15;
            g.box3(s, x, 0., z, radius * 1.29, 0.964, 0.47, COAL, 3.);
            rod(
                s,
                g,
                [x, y, z - 0.246],
                [x, y, z + 0.246],
                radius + 0.091,
                10,
                colour,
                3.,
            );
        }
    }
    if !heat {
        g.box3(s, -w * 0.28, 0., 0., w * 0.32, 5.45, d * 0.62, BASE, 115.);
        for j in 0..7 {
            g.box3(
                s,
                -w * 0.442,
                0.53 + j as f32 * 0.634,
                0.,
                0.225,
                0.291,
                d * 0.518,
                COAL,
                3.,
            );
        }
    }
}

fn waiting(s: &mut MeshStream, terrain: &TerrainField, works: bool) {
    let [x, z, w, d, a] = canopy(works);
    let f = Frame::new(x, terrain.height(x, z), z, a, 1.);
    let dye = if works { ELECTRIC } else { HOT_PINK };
    let material = if works { 139. } else { 3. };
    let h = if works { 3.16 } else { 3.59 };
    let depth = d * 0.5;
    f.box3(s, 0., h, 0., w, 0.189, d, TIN, material);
    // Three supports leave a through line, including behind the last seat.
    for i in [-1., 0., 1.] {
        let x = i * w * 0.448;
        let z = depth - 0.326;
        f.box3(s, x, -0.19, z, 0.225, h + 0.19, 0.214, COAL, material);
        if !s.recording() {
            f.box3(s, x, 1.15, z, 0.231, 0.45, 0.226, dye, material);
            f.box3(s, x, h - 0.186, 0., 0.157, 0.186, d - 0.093, COAL, material);
            rod(
                s,
                f,
                [x, h - 1.28, z],
                [x, h - 0.25, 0.09 - depth],
                0.068,
                4,
                TIN,
                material,
            );
        }
    }
    for i in [-1., 1.] {
        // The abandoned delivery table on the cafe side gives hard cover.
        let t = if works {
            0.58
        } else if i > 0. {
            1.21
        } else {
            0.77
        };
        let x = i * w * 0.222;
        f.box3(s, x, 0.02, depth - 0.93, w * 0.298, t, 0.76, TIN, material);
        f.box3(
            s,
            x,
            t + 0.02,
            depth - 0.93,
            w * 0.312,
            0.094,
            0.92,
            SAND,
            material,
        );
    }
    if s.recording() {
        return;
    }
    for i in [-1., 1.] {
        f.box3(
            s,
            0.,
            h - 0.087,
            i * depth,
            w + 0.112,
            0.361,
            0.102,
            dye,
            material,
        );
        for j in 0..7 {
            f.box3(
                s,
                w * 0.212 + j as f32 * 0.251,
                h - 0.013,
                i * (depth + 0.058),
                0.091,
                0.212,
                0.031,
                COAL,
                3.,
            );
        }
    }
    let poster = f.local(-w * 0.255, 0., depth - 0.37, PI, 1.);
    poster.box3(s, 0., 1.43, 0., 1.71, 1.038, 0.114, BASE, material);
    let print = if works {
        crate::blackpine::print_sheet
    } else {
        crate::highcross::print_sheet
    };
    print(
        s,
        poster,
        if works { 86 } else { 90 },
        0.,
        1.945,
        0.066,
        1.61,
        0.94,
        false,
    );
}

fn wash(s: &mut MeshStream) {
    let f = Frame::new(-142., 0., -349., 15f32.to_radians(), 1.);
    for x in [-3.19, 3.19] {
        f.box3(s, x, 0., 0., 0.148, 2.81, 0.156, TIN, 3.);
        f.box3(s, x, 2.678, 0., 0.127, 0.131, 2.171, COAL, 3.);
    }
    if s.recording() {
        return;
    }
    for z in [-0.95, 0., 0.95] {
        rod(s, f, [-3.21, 2.72, z], [3.21, 2.72, z], 0.019, 4, COAL, 3.);
    }
    // Only two weathered lengths remain on the drying rack. The gaps
    // between them matter to a player watching the estate from above.
    for (x, z, w, h, c) in [
        (-1.69, -0.95, 1.67, 1.622, BASE),
        (0.98, 0., 1.21, 1.13, RUBINE),
    ] {
        f.box3(s, x, 2.717 - h, z, w, h, 0.019, c, 115.);
        f.box3(s, x, 2.812 - h, z, w + 0.011, 0.083, 0.026, COAL, 3.);
    }
}
