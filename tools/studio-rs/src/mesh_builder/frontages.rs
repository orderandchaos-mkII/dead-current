//! What can you read on the approach, before a door opens? See the
//! routing, broadcast, tide and streets studies. Every fitting is anchored
//! to a solved edge, including when the editor turns or mirrors the lot.
use super::{sign_letters, Frame, MeshStream};
use crate::catalogue::palette::*;
use crate::landmarks::{
    bar,
    controls::{at, case, CYAN, LASER, ORANGE, PHOSPHOR, SHELL},
    disc, duct,
};
use crate::wfc_solver::{ExtEdge, SolvedBuilding};
use std::f32::consts::{FRAC_PI_2, TAU};

type Colour = [f32; 3];
const CORAL: Colour = [0.93, 0.19, 0.235];
const ICE: Colour = [0.36, 0.846, 1.0];

fn frame(e: &ExtEdge) -> Frame {
    Frame::new(e.wx, 0., e.wz, (e.dir.dx as f32).atan2(e.dir.dz as f32), 1.)
}

pub(super) fn marquee(b: &SolvedBuilding) -> bool {
    matches!(
        b.spec.landmark.or(b.site),
        Some("tr_b_26" | "cold_bunker" | "tide_chapel" | "pine_lodge" | "MERIDIAN")
    )
}

pub(super) fn board(s: &mut MeshStream, f: Frame, label: &str, w: f32, h: f32, col: Colour) {
    f.box3(
        s,
        0.,
        -h * 0.32,
        -0.201,
        w * 0.687,
        h * 0.633,
        0.488,
        SLATE,
        3.,
    );
    case(s, f, w, h, 0.168, IRON);
    f.box3(s, 0., -0.41 * h, 0.17, w - 0.24, h * 0.815, 0.044, INK, 3.);
    sign_letters(s, f, label, 0., 0.196, col, (w - 0.42).min(4.3 * h));
}

// Full-depth cantilever with a radiused aluminium fascia. Construct the
// corners once, then follow the same edges with the flush neon inlays.
pub(super) fn canopy(
    s: &mut MeshStream,
    f: Frame,
    w: f32,
    d: f32,
    r: f32,
    bands: &[(f32, Colour, f32)],
) {
    let mut rim = vec![[-w * 0.5, 0.]];
    for sign in [-1.0f32, 1.] {
        for i in 0..=8 {
            let a = if sign < 0. { 8 - i } else { i } as f32 * FRAC_PI_2 / 8.;
            rim.push([sign * (w * 0.5 - r + r * a.sin()), d - r + r * a.cos()]);
        }
    }
    rim.push([w * 0.5, 0.]);
    let h: f32 = bands.iter().map(|b| b.0).sum();
    for pair in rim.windows(2) {
        let [a, b] = pair[0];
        let [c, e] = pair[1];
        let mut y = 0.;
        for &(height, col, m) in bands {
            let t = y + height;
            s.quad(
                f.pt(a, y, b),
                f.pt(c, y, e),
                f.pt(c, t, e),
                f.pt(a, t, b),
                col,
                m,
                1.,
                None,
            );
            y = t;
        }
        s.tri(
            f.pt(0., 0., 0.),
            f.pt(c, 0., e),
            f.pt(a, 0., b),
            SHELL,
            3.,
            1.,
            None,
        );
        s.tri(
            f.pt(0., h, 0.),
            f.pt(a, h, b),
            f.pt(c, h, e),
            SLATE,
            3.,
            1.,
            None,
        );
    }
}

// The East Arcade uses the colours of the twin cabinets inside. The
// stepped blades turn the corner and let the sign read along the street.
fn arcade(s: &mut MeshStream, f: Frame) {
    let bands = [
        (0.100, TEAL, 3.),
        (0.052, CYAN, 74.),
        (0.19, TEAL, 3.),
        (0.11, CREAM, 3.),
        (0.17, CORAL, 3.),
        (0.056, ROSE, 74.),
        (0.085, CREAM, 3.),
        (0.18, TEAL, 3.),
        (0.082, BRINE, 3.),
    ];
    canopy(s, at(f, 0., 2.76, -0.041), 14.24, 1.875, 1.20, &bands);
    for x in [-5.7, -3.35, -1.24, 1.24, 3.35, 5.7] {
        f.box3(s, x, 2.683, 0.84, 0.344, 0.087, 1.67, SLATE, 3.);
        f.box3(s, x, 2.676, 0.93, 0.263, 0.023, 1.26, CREAM, 74.);
    }
    board(s, at(f, 0., 3.31, 1.795), "EAST ARCADE", 7.85, 1.138, ROSE);
    // Two banks of shaped mouldings wrap up to the roofline. The sweep
    // is a continuous extrusion, so the crown also reads from the flank.
    for side in [-1., 1.] {
        for j in 0..3 {
            let p = j as f32;
            let x = side * (4.294 + p * 0.351);
            let h = 2.826 - 0.35 * p;
            let paint = [TEAL, CREAM, CORAL][j];
            let rib = at(f, x, 3.631, 0.);
            rib.box3(s, 0., 0., 0.524, 0.279, h - 0.70, 1.28, paint, 3.);
            for i in 0..9 {
                let pt = |n: i32| {
                    let a = n as f32 * FRAC_PI_2 / 9.;
                    (h - 0.70 + 0.7 * a.sin(), 0.464 + 0.70 * a.cos())
                };
                let (y, z) = pt(i);
                let (y1, z1) = pt(i + 1);
                s.quad(
                    rib.pt(-0.14, y, z),
                    rib.pt(0.14, y, z),
                    rib.pt(0.14, y1, z1),
                    rib.pt(-0.14, y1, z1),
                    paint,
                    3.,
                    1.,
                    None,
                );
                for x in [-0.14, 0.14] {
                    s.quad(
                        rib.pt(x, y, -0.116),
                        rib.pt(x, y, z),
                        rib.pt(x, y1, z1),
                        rib.pt(x, y1, -0.116),
                        paint,
                        3.,
                        1.,
                        None,
                    );
                }
            }
            rib.box3(s, 0., h - 0.03, 0.174, 0.279, 0.035, 0.58, paint, 3.);
            rib.box3(
                s,
                0.,
                0.,
                1.174,
                0.084,
                h - 0.783,
                0.029,
                [CYAN, CREAM, ROSE][j],
                74.,
            );
        }
        let pillar = at(f, 1.383 * side, 0., 0.);
        pillar.box3(s, 0., 0.054, 0.069, 0.27, 2.64, 0.207, BRINE, 3.);
        pillar.box3(s, 0., 0.241, 0.18, 0.083, 2.331, 0.05, ROSE, 74.);
        for j in 0..3 {
            // Put the bands on the structural mullions, clear of glass.
            f.box3(
                s,
                side * (1.5 + 3. * j as f32),
                0.07,
                0.046,
                0.123,
                2.68,
                0.118,
                TEAL,
                3.,
            );
        }
    }
}

// Air cooled condensers. The fans sit behind fixed guards.
// Insulated lines turn down from the header into the high service band.
pub(super) fn condensers(s: &mut MeshStream, f: Frame, n: i32, roof: f32) {
    let w = 1.124 * n as f32;
    // On sawtooth sheds the uninterrupted band between the clerestory
    // and roof truss takes a cantilever rack. Hanging the fins behind the
    // teeth would leave no exhaust clearance. A flat roof uses two skids.
    let wall = roof > 6.;
    let base = if wall { roof - 1.798 } else { roof };
    let unit = at(f, 0., base, if wall { 1.127 } else { -0.521 });
    if wall {
        let bench = at(f, 0., base, 0.);
        bench.box3(s, 0., 0.036, 0.754, w + 0.537, 0.142, 1.575, SLATE, 3.);
        for side in [-1., 1.] {
            let x = side * (w * 0.5 - 0.294);
            bench.box3(s, x, -0.892, 0.069, 0.18, 1.049, 0.188, ZINC, 3.);
            bench.box3(s, x, 0.124, 0.824, 0.151, 0.165, 1.038, IRON, 3.);
            duct(
                s,
                &[bench.pt(x, -0.774, 0.11), bench.pt(x, 0.062, 1.436)],
                0.069,
                IRON,
            );
            bench.box3(s, x, -0.067, 1.486, 0.533, 0.094, 0.123, CYAN, 74.);
        }
    } else {
        for side in [-1., 1.] {
            unit.box3(
                s,
                side * (w * 0.5 - 0.356),
                -0.124,
                -0.28,
                0.219,
                0.514,
                1.63,
                IRON,
                3.,
            );
        }
    }
    unit.box3(s, 0., 0.229, -0.32, w + 0.26, 1.284, 1.044, SLATE, 3.);
    unit.box3(s, 0., 1.478, -0.32, w + 0.354, 0.111, 1.186, SHELL, 3.);
    for i in 0..n {
        let fan = at(
            unit,
            (i as f32 - (n - 1) as f32 * 0.5) * 1.124,
            0.902,
            0.198,
        );
        case(s, fan, 1.091, 1.084, 0.12, ZINC);
        disc(s, at(fan, 0., 0., 0.121), 0.485, 0.06, TAR, 3., 20);
        for j in 0..7 {
            let a = TAU * j as f32 / 7.;
            bar(
                s,
                at(fan, 0., 0., 0.192),
                [0.068 * a.sin(), 0.068 * a.cos()],
                [0.413 * (a + 0.401).sin(), 0.413 * (a + 0.401).cos()],
                0.148,
                0.02,
                IRON,
            );
        }
        disc(s, at(fan, 0., 0., 0.203), 0.119, 0.054, SMOKE, 3., 12);
        for j in -3..=3 {
            let x = j as f32 * 0.115;
            let h = (0.201 - x * x).sqrt();
            fan.box3(s, x, -h, 0.265, 0.018, h * 2., 0.018, INK, 3.);
        }
        for j in [-1., 1.] {
            fan.box3(s, 0., j * 0.183, 0.284, 0.856, 0.027, 0.024, TAR, 3.);
        }
    }
    for j in 0..2 {
        let x = (j as f32 - 0.5) * 0.409;
        let d = if wall { 0.897 } else { 0.46 + x * 0.204 };
        let p = at(f, x, base, 0.);
        duct(
            s,
            &[
                p.pt(0., 0.343, if wall { 0.244 } else { -0.521 }),
                p.pt(0., 0.343, d - 0.154),
                p.pt(0., 0.163, d),
                p.pt(0., -0.476, d),
                p.pt(0., -0.626, d - 0.217),
                p.pt(0., -0.626, -0.18),
            ],
            0.135,
            SHELL,
        );
        p.cyl(s, 0., -0.26, d, 0.152, 0.118, TEAL, 3., 12, 0.152, 1.);
    }
}

// Reel-sized antenna scanner and an insulated downlead on the sounding
// office. The equipment sees the harbour from above the parapet.
fn scanner(s: &mut MeshStream, f: Frame, roof: f32) {
    let p = at(f, 0., roof, -1.61);
    p.box3(s, 0., -0.19, 0., 1.712, 0.51, 1.457, IRON, 3.);
    p.cyl(s, 0., 0.319, 0., 0.206, 3.732, SHELL, 3., 10, 0.147, 1.);
    for side in [-1., 1.] {
        bar(s, p, [0., 1.536], [0.702 * side, 0.32], 0.091, 0.122, ZINC);
    }
    let head = at(p, 0., 1.28, 0.);
    head.cyl(s, 0., 2.14, 0., 0.404, 0.451, BLUE, 3., 12, 0.293, 1.);
    let boom = head.local(0., 2.823, 0., 0.333, 1.);
    boom.box3(s, 0., -0.16, 0., 3.63, 0.318, 0.29, SHELL, 3.);
    boom.box3(s, 0., -0.083, 0.154, 3.007, 0.134, 0.04, SLATE, 3.);
    boom.box3(s, -1.764, -0.138, 0., 0.137, 0.272, 0.305, LASER, 74.);
    p.cyl(s, 0., 0.144, 0., 0.066, 5.256, IRON, 3., 8, 0.036, 1.);
    head.cyl(s, 0., 4.12, 0., 0.078, 0.137, LASER, 74., 9, 0.061, 1.);
    duct(
        s,
        &[
            p.pt(0., 0.536, 0.),
            p.pt(0., 0.536, 1.636),
            p.pt(0., 0.373, 1.826),
            p.pt(0., -0.762, 1.826),
            p.pt(0., -0.925, 1.43),
        ],
        0.052,
        TAR,
    );
}

// A covered net rail with tag readers and stowed tackle. Keep all the
// suspended pulleys above a person and to the sides of the roller doors.
fn tackle(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 3.991, 0.621, 5.946, 0.123, 1.634, BRINE, 3.);
    f.box3(s, 0., 3.741, 1.18, 5.878, 0.305, 0.106, IRON, 3.);
    for side in [-1., 1.] {
        let p = at(f, 2.604 * side, 0., 0.);
        p.box3(s, 0., 3.52, 0.118, 0.298, 0.591, 0.279, SLATE, 3.);
        duct(s, &[p.pt(0., 3.57, 0.), p.pt(0., 3.93, 1.306)], 0.073, IRON);
        p.box3(s, 0., 3.371, 1.177, 0.16, 0.465, 0.216, ORANGE, 3.);
        disc(s, at(p, 0., 3.302, 1.075), 0.17, 0.231, ORANGE, 3., 12);
        disc(s, at(p, 0., 3.302, 1.309), 0.071, 0.025, SLATE, 3., 9);
        p.box3(s, 0., 2.806, 1.174, 0.053, 0.423, 0.058, TAR, 3.);
        for i in 0..3 {
            f.box3(
                s,
                side * (0.46 + i as f32 * 0.73),
                3.812,
                1.24,
                0.46,
                0.089,
                0.044,
                CYAN,
                74.,
            );
        }
    }
    board(s, at(f, 0., 3.91, 1.337), "NET SHED", 4.87, 0.917, ICE);
}

fn bay(s: &mut MeshStream, f: Frame, number: usize, col: Colour, label: &str) {
    // The jamb carries a light curtain, the opening stays clear.
    for side in [-1., 1.] {
        let p = at(f, 1.211 * side, 1.282, 0.112);
        p.box3(s, 0., -1.098, 0.017, 0.19, 2.193, 0.177, IRON, 3.);
        p.box3(s, 0., -0.446, 0.123, 0.067, 1.497, 0.072, col, 74.);
        for j in 0..3 {
            p.box3(
                s,
                0.,
                -1.05 + 0.195 * j as f32,
                0.112,
                0.167,
                0.088,
                0.039,
                ORANGE,
                3.,
            );
        }
    }
    let p = at(f, 0., 3.188, 0.348);
    p.box3(s, 0., -0.135, 0., 2.673, 0.197, 0.638, SLATE, 3.);
    board(
        s,
        at(p, 0., 0.04, 0.608),
        &format!("{} 0{}", label, number + 1),
        2.826,
        0.628,
        col,
    );
    p.box3(s, 0., -0.156, 0.401, 1.742, 0.059, 0.179, CREAM, 74.);
}

fn switch(s: &mut MeshStream, f: Frame) {
    let unit = at(f, 0., 4.535, 0.142);
    unit.box3(s, 0., -0.372, 0., 5.549, 0.237, 0.437, TAR, 3.);
    for k in -1..=1 {
        let post = at(unit, k as f32 * 1.578, 0., 0.148);
        post.box3(s, 0., -0.582, 0., 0.985, 1.243, 0.601, SLATE, 3.);
        for (i, col) in [PHOSPHOR, GOLD, LASER].into_iter().enumerate() {
            let u = at(post, 0., 0.424 - 0.37 * i as f32, 0.248);
            disc(s, u, 0.181, 0.128, TAR, 3., 14);
            let on = k == i as i32 - 1;
            disc(
                s,
                at(u, 0., 0., 0.126),
                0.128,
                0.046,
                if on { col } else { INK },
                if on { 74. } else { 59. },
                14,
            );
            post.box3(
                s,
                0.,
                0.59 - i as f32 * 0.37,
                0.442,
                0.413,
                0.045,
                0.311,
                IRON,
                3.,
            );
        }
        let x = 0.271 * k as f32;
        duct(
            s,
            &[
                unit.pt(x, 1.41, -0.393),
                unit.pt(x, 1.41, 0.239),
                unit.pt(k as f32 * 1.578, 1.048, 0.247),
                unit.pt(k as f32 * 1.578, 0.533, 0.247),
            ],
            0.048,
            ZINC,
        );
    }
}

fn sound_check(s: &mut MeshStream, f: Frame) {
    // A row of amber level lights across the fascia matches the VU meters.
    let p = at(f, 0., 3.78, 0.194);
    p.box3(s, 0., -0.327, 0.03, 7.342, 0.778, 0.71, TAR, 3.);
    for side in [-1., 1.] {
        for j in 0..9 {
            let h = 0.102 + 0.38 * (j as f32 * 1.229 + side).sin().abs();
            p.box3(
                s,
                side * (1.945 + j as f32 * 0.196),
                -0.209,
                0.391,
                0.141,
                h,
                0.053,
                if j == 8 { LASER } else { GOLD },
                74.,
            );
        }
    }
    board(s, at(p, 0., 0.047, 0.354), "HI FI", 3.713, 0.927, CREAM);
}

fn street(s: &mut MeshStream, b: &SolvedBuilding, e: &ExtEdge) {
    let kind = b.spec.key();
    let f = frame(e);
    let salt = (b.seed % 3) as usize;
    let tint = match kind {
        "launderette" | "pharmacy" => [CYAN, PHOSPHOR, MINT][salt],
        "arcade" | "video_store" => [ROSE, CYAN, LASER][salt],
        "restaurant" | "diner" => [GOLD, LASER, ROSE][salt],
        "hotel" | "studio_apartment" => [GOLD, BLUE, CORAL][salt],
        _ => [ICE, CREAM, GOLD][salt],
    };
    // Residential entries share the district directory number on both
    // sides. The inset call station faces the street, the floor indicator
    // and letter slots face the foyer. No projection into the doorway.
    if matches!(kind, "house" | "terrace" | "studio_apartment") && !e.has_sign && !e.has_auto_porch
    {
        let unit =
            b.id.rsplit('_')
                .next()
                .and_then(|n| n.parse::<u32>().ok())
                .unwrap_or(b.seed % 100);
        let col = [CYAN, GOLD, ROSE][salt];
        let plate = format!("{:02}", unit);
        if !e.has_canopy && !e.has_balcony {
            canopy(
                s,
                at(f, 0., 2.44, -0.05),
                2.746,
                0.786,
                0.25,
                &[(0.06, INK, 3.), (0.038, col, 74.), (0.181, SLATE, 3.)],
            );
        }
        let p = at(f, -1.173, 1.435, 0.024);
        case(s, p, 0.51, 1.316, 0.115, SHELL);
        p.box3(s, 0., -0.547, 0.117, 0.438, 1.128, 0.022, TAR, 3.);
        sign_letters(s, p, &plate, 0.397, 0.144, col, 1.461);
        for j in 0..4 {
            let y = 0.09 - j as f32 * 0.137;
            p.box3(s, -0.047, y, 0.143, 0.203, 0.068, 0.022, ZINC, 3.);
            p.box3(s, 0.127, y, 0.143, 0.048, 0.064, 0.022, col, 74.);
        }
        let inside = f.local(0., 0., -0.31, std::f32::consts::PI, 1.);
        board(
            s,
            at(inside, 0., 2.539, 0.),
            &format!("EXIT {}", plate),
            2.139,
            0.519,
            col,
        );
        let boxes = at(inside, 1.163, 1.293, 0.);
        boxes.box3(s, 0., -0.435, -0.074, 0.478, 0.873, 0.216, IRON, 3.);
        for j in 0..4 {
            let y = 0.226 - j as f32 * 0.207;
            boxes.box3(s, 0., y, 0.034, 0.428, 0.189, 0.028, TEAL, 3.);
            boxes.box3(s, 0., y + 0.10, 0.051, 0.322, 0.033, 0.022, INK, 3.);
        }
        return;
    }
    if b.spec.industrial {
        let col = [GOLD, CYAN, PHOSPHOR][salt];
        // Fixed bay numbers and safety strips on the guides never
        // advertise the live state of a shutter.
        for (i, gate) in b
            .edges
            .iter()
            .filter(|v| {
                v.dir.name == e.dir.name
                    && !v.is_party
                    && !v.touches_building
                    && v.module == "roller_shutter"
            })
            .enumerate()
        {
            let at_gate = frame(gate);
            let head = at(at_gate, -0.834, 3.183, 0.217);
            head.box3(s, 0., -0.164, 0., 0.85, 0.331, 0.448, TAR, 3.);
            sign_letters(s, head, &format!("{:02}", i + 1), 0., 0.228, col, 1.612);
            for side in [-1., 1.] {
                at_gate.box3(
                    s,
                    side * 1.336,
                    0.413,
                    0.146,
                    0.082,
                    1.878,
                    0.076,
                    SLATE,
                    3.,
                );
                at_gate.box3(s, side * 1.336, 1.166, 0.191, 0.048, 1.077, 0.029, col, 74.);
            }
        }
        if !e.has_sign {
            let label = match kind {
                "garage" => "SERVICE",
                "warehouse" => "FREIGHT",
                "lumber_mill" => "TIMBER",
                _ => "WORKS",
            };
            board(s, at(f, 0., 3.174, 0.188), label, 2.62, 0.595, col);
        }
        return;
    }
    // Fronts with no authored trading name get a trade or service plate.
    // Storefronts with existing signs keep the name on the street plan.
    if !e.has_sign {
        let shop = match kind {
            "pharmacy" => "RX",
            "bookshop" => "BOOKS",
            "grocer" => "FOOD",
            "restaurant" => "KITCHEN",
            "video_store" => "VIDEO",
            "arcade" => "GAMES",
            "launderette" => "WASH",
            "diner" => "DINER",
            "garage" => "MOTORS",
            "hotel" => "ROOMS",
            "post_office" => "POST",
            "library" => "LIBRARY",
            _ => "",
        };
        if !shop.is_empty() {
            let z = if e.has_canopy { 1.209 } else { 0.038 };
            board(s, at(f, 0., 2.99, z), shop, 2.928, 0.654, tint);
        }
    }
    if b.spec.shopfront && e.has_canopy {
        // A single line of light below the shop awning. Pause over party
        // walls, blank bays and the ends of the frontage.
        for panel in b.edges.iter().filter(|v| {
            v.dir.name == e.dir.name && v.has_awning && !v.is_party && !v.touches_building
        }) {
            let p = frame(panel);
            let d = if b.spec.verandah { 1.50 } else { 1.02 };
            p.box3(s, 0., 2.714, d - 0.139, 2.723, 0.068, 0.223, SLATE, 3.);
            p.box3(s, 0., 2.704, d - 0.032, 2.557, 0.036, 0.036, tint, 74.);
        }
    }
    // A small access reader next to the lock. Do not fit one on the
    // moving leaf or through the trim of a domestic porch.
    if !b.spec.industrial && !e.has_auto_porch && e.door_width < 2.04 {
        let p = at(f, 1.267, 1.379, 0.045);
        p.box3(s, 0., -0.195, 0.022, 0.215, 0.40, 0.147, SLATE, 3.);
        p.box3(s, 0., 0.058, 0.097, 0.129, 0.064, 0.027, tint, 74.);
        p.box3(s, 0., -0.105, 0.103, 0.16, 0.086, 0.026, INK, 3.);
    }
}

pub(super) fn build(s: &mut MeshStream, b: &SolvedBuilding) {
    let street_edge = b
        .edges
        .iter()
        .filter(|e| e.dir.name == b.street_dir.name && !e.is_party && !e.touches_building);
    let Some(entry) = street_edge
        .clone()
        .find(|e| e.has_door && e.module != "roller_shutter")
    else {
        return;
    };
    let Some(key) = b.spec.landmark.or(b.site) else {
        // Stay off the modular villages and single-building previews.
        if b.id.starts_with("tr_b_")
            || b.id.starts_with("switchyard_")
            || b.id.starts_with("breakwater-docks_")
            || b.id.starts_with("meridian-ward_")
        {
            street(s, b, entry);
        }
        return;
    };
    let door = frame(entry);
    let h = b.style.story_height * b.style.max_floors as f32;
    let shutters: Vec<_> = street_edge
        .filter(|e| e.module == "roller_shutter")
        .collect();
    let pair = shutters.first().zip(shutters.get(1)).and_then(|(a, c)| {
        if (a.wx - c.wx).hypot(a.wz - c.wz) > 3.01 {
            return None;
        }
        Some(Frame::new(
            (a.wx + c.wx) * 0.5,
            0.,
            (a.wz + c.wz) * 0.5,
            door.sn.atan2(door.cs),
            1.,
        ))
    });
    let two_bays = |s: &mut MeshStream, col, label| {
        for (i, e) in shutters.iter().enumerate() {
            bay(s, frame(e), i, col, label);
        }
    };
    match key {
        "tr_b_26" => arcade(s, door),
        "tr_b_33" => {
            if let Some(e) = shutters.first() {
                super::works::monorail(s, frame(e), h)
            }
            board(s, at(door, 0., 3.361, 0.138), "CANAL", 3.294, 0.779, ICE);
        }
        "SWITCH" => {
            if let Some(q) = pair {
                switch(s, q);
                two_bays(s, PHOSPHOR, "LINE")
            }
        }
        "PARCELS" => {
            if let Some(q) = pair {
                canopy(
                    s,
                    at(q, 0., 3.606, 0.),
                    5.901,
                    1.54,
                    0.384,
                    &[(0.086, ORANGE, 74.), (0.23, SLATE, 3.), (0.135, ORANGE, 3.)],
                );
                two_bays(s, GOLD, "SORT");
            }
        }
        "COLD 7" | "NORTH ICE" => {
            if let Some(q) = pair {
                let cold = key == "COLD 7";
                if !cold {
                    // Covered collection for the ice tubs. The compression
                    // plant vents above the canopy, the apron stays clear.
                    canopy(
                        s,
                        at(q, 0., 3.57, -0.022),
                        5.959,
                        2.003,
                        0.506,
                        &[
                            (0.111, TEAL, 3.),
                            (0.061, CYAN, 74.),
                            (0.354, BRINE, 3.),
                            (0.095, SHELL, 3.),
                        ],
                    );
                    for x in [-2.09, -0.856, 0.856, 2.09] {
                        q.box3(s, x, 3.525, 1.324, 0.197, 0.064, 0.82, ICE, 74.);
                    }
                    for x in [-1.49, 1.49] {
                        duct(
                            s,
                            &[q.pt(x, 5.554, -0.08), q.pt(x, 4.182, 1.791)],
                            0.055,
                            ZINC,
                        );
                    }
                }
                condensers(s, q, if cold { 4 } else { 3 }, h);
                two_bays(
                    s,
                    if cold { CYAN } else { ICE },
                    if cold { "COLD" } else { "ICE" },
                );
                // Insulated headers re-enter the wall, never a dead pipe end.
                for i in [-1., 1.] {
                    let x = 1.457 * i;
                    duct(
                        s,
                        &[
                            q.pt(x, 4.411, -0.04),
                            q.pt(x, 4.411, 0.516),
                            q.pt(x - i * 0.19, 4.411, 0.674),
                            q.pt(i * 0.44, 4.411, 0.674),
                            q.pt(i * 0.24, 4.606, 0.543),
                            q.pt(i * 0.24, 4.606, -0.014),
                        ],
                        0.117,
                        if cold { SHELL } else { TEAL },
                    );
                }
            }
        }
        "NET SHED" => {
            if let Some(q) = pair {
                tackle(s, q)
            }
        }
        "SOUND" => {
            scanner(s, door, h);
            if let Some(q) = pair {
                board(s, at(q, 0., 3.708, 0.07), "SOUNDING", 5.29, 0.925, CYAN);
            }
        }
        "HI FI" => {
            if let Some(q) = pair {
                sound_check(s, q)
            }
        }
        "PRESS" => {
            if let Some(q) = pair {
                let p = at(q, 0., 4.088, 0.167);
                for y in [-0.671, -0.539, 0.51] {
                    p.box3(s, 0., y, 0.014, 5.939, 0.083, 0.462, ROSE, 74.);
                }
                board(s, p, "NIGHT PRESS", 5.9, 0.972, ROSE);
            }
        }
        _ => {}
    }
}
