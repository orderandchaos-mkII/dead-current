//! Fitted furniture for Highcross. The footprint book, 3D models and
//! solid hulls share one placement. Small handles and trim are visual only.
use super::{fittings::FITTINGS, *};
use crate::footprint::FLOOR;
use crate::wfc_solver::SolvedBuilding;
use Piece::*;

#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) enum Piece {
    Carriage,
    Planter,
    Louver,
    Clerks,
    Mail,
    Drives,
    Exam,
    Signal(u8),
    Ticket,
    Galley,
    Nook,
    Set,
    Cot,
    Side,
    Archive,
    Stack,
    Plan,
    Banquette,
    Wait,
    Line,
    Store,
    Drum,
    Power,
    Screen,
    Counter,
    Study,
    Ward,
    Settle,
    Orbital,
    Turntable,
    Enlarger,
    Proofs,
    Optics,
    ClockShop,
    Sewing,
    Blooms,
    Fryer,
    Tea,
    Hotel,
    Bags,
    Enamel,
    Pipes,
    Gauges,
    Fruit,
    ModelRail,
    Brace,
}

impl Piece {
    fn entry(self) -> (&'static str, f32, f32) {
        match self {
            Carriage => ("hc-mobile-stacks", 4.81, 1.32),
            Planter => ("hc-planter-bench", 4.29, 2.03),
            Louver => ("hc-divider-library", 4.457, 1.015),
            Clerks => ("hc-twin-terminals", 3.415, 1.756),
            Mail => ("hc-mail-trolley", 2.491, 1.329),
            Drives => ("hc-tape-drives", 3.61, 1.569),
            Exam => ("hc-curtained-bed", 2.269, 2.81),
            Signal(_) => ("hc-signal-desk", 1.805, 1.247),
            Ticket => ("hc-ticket-machine", 1.156, 0.975),
            Galley => ("hc-fitted-galley", 3.68, 0.84),
            Nook => ("hc-ottoman", 2.4, 0.96),
            Set => ("hc-video-recorder", 2.53, 0.85),
            Cot => ("hc-single-bed", 1.34, 2.18),
            Side => ("hc-tambour", 2.93, 0.67),
            Archive => ("hc-plan-chest", 3.56, 0.858),
            Stack => ("hc-journal-stand", 3.348, 1.07),
            Piece::Plan => ("hc-drawing-board", 2.61, 1.271),
            Banquette => ("hc-dining-bay", 2.922, 2.07),
            Wait => ("hc-concourse-seats", 2.87, 1.025),
            Line => ("hc-inspection-line", 4.466, 1.426),
            Store => ("hc-bulk-shelving", 3.715, 1.753),
            Drum => ("hc-drum-pallet", 2.477, 1.191),
            Power => ("hc-start-panel", 3.186, 0.932),
            Screen => ("hc-reeded-screen", 3.87, 0.333),
            Counter => ("hc-kiosk", 2.626, 1.073),
            Study => ("hc-relay-bench", 1.805, 1.247),
            Ward => ("hc-patient-trolley", 0.986, 2.275),
            Settle => ("hc-television-bay", 2.42, 3.758),
            Orbital => ("hc-pinball", 0.85, 1.808),
            Turntable => ("hc-turntable", 2.286, 0.834),
            Enlarger => ("hc-enlarger", 1.746, 0.856),
            Proofs => ("hc-light-table", 1.746, 0.856),
            Optics => ("hc-trial-lenses", 1.99, 0.889),
            ClockShop => ("hc-clocks", 2.539, 0.852),
            Sewing => ("hc-sewing-machine", 1.756, 1.036),
            Blooms => ("hc-flower-stall", 2.335, 0.982),
            Fryer => ("hc-fryer", 1.814, 1.177),
            Tea => ("hc-tea-urn", 1.773, 0.914),
            Hotel => ("hc-room-keys", 2.434, 0.882),
            Bags => ("hc-luggage", 2.309, 0.946),
            Enamel => ("hc-sign-jig", 2.543, 1.011),
            Pipes => ("hc-pneumatic-post", 1.755, 0.919),
            Gauges => ("hc-gauge-bank", 1.744, 0.839),
            Fruit => ("hc-fruit-crates", 3.661, 1.519),
            ModelRail => ("hc-model-railway", 2.543, 1.011),
            Brace => ("hc-prosthetic-bench", 1.99, 0.889),
        }
    }
}

fn places(address: &str, floor: u32) -> impl Iterator<Item = (Piece, f32, f32, f32)> + '_ {
    FITTINGS
        .iter()
        .filter(move |&&(key, level, ..)| key == address && floor == level)
        .map(|&(_, _, piece, x, z, deg)| (piece, x, z, (deg as f32).to_radians()))
}

pub(crate) fn floor_kit(address: &str, floor: u32) -> impl Iterator<Item = (&'static str, [f32; 5])> + '_ {
    places(address, floor).map(|(piece, x, z, angle)| {
        let (name, w, d) = piece.entry();
        (name, [x, z, w, d, angle])
    })
}

const WALNUT: Dye = [0.332, 0.214, 0.141];
const PEARL: Dye = [0.72, 0.722, 0.654];
const BOTTLE: Dye = [0.176, 0.332, 0.281];
const BERRY: Dye = [0.46, 0.147, 0.127];
const SLATE: Dye = [0.175, 0.277, 0.416];

pub(super) fn furnish(s: &mut MeshStream, b: &SolvedBuilding, origin: Frame, o: &Occupant) {
    let zone = o.door_code().as_bytes()[0];
    let (accent, fabric) = match zone {
        b'A' => (BOTTLE, [0.682, 0.359, 0.164]),
        b'B' => (TEAL, [0.307, 0.492, 0.384]),
        b'C' => (SLATE, [0.216, 0.314, 0.367]),
        b'D' => (BERRY, [0.499, 0.224, 0.174]),
        b'E' => ([0.537, 0.321, 0.119], BERRY),
        _ => (STEEL, [0.16, 0.294, 0.309]),
    };
    for level in 0..o.floors.len() as u32 {
        let dy = if level == 0 { 0. } else { level as f32 * b.style.story_height - FLOOR };
        for (index, (k, x, z, yaw)) in places(o.door_code(), level).enumerate() {
            let f = run(origin, x, dy, z, yaw);
            let start = s.verts.len();
            let paint = if index % 2 == 1 { tint(fabric, 1.36) } else { fabric };
            match k {
                Carriage => furniture::compact(s, f, index, accent),
                Planter => furniture::island(s, f, index, accent),
                Louver => furniture::divider(s, f, index, accent),
                Clerks => furniture::clerks(s, f, index, accent),
                Mail => furniture::post(s, f, index),
                Drives => furniture::drives(s, f, index, accent),
                Exam => furniture::exam(s, f, index),
                Signal(page) => instruments::desk(s, f, page),
                Ticket => rail::ticket(s, f),
                Galley => domestic::pantry(s, f, if zone == b'D' { PEARL } else { accent }),
                Nook => domestic::couch(s, f, paint),
                Set => domestic::console(s, f),
                Cot => domestic::bed(s, f, paint),
                Side => breakfront(s, f, accent),
                Archive => files(s, f, accent),
                Stack => journals(s, f, accent, index),
                Piece::Plan => drafting(s, f, accent, zone),
                Banquette => booth(s, f, paint),
                Wait => seats(s, f, accent),
                Line => inspection(s, f, accent),
                Store => pallets(s, f),
                Drum => drums(s, f, accent),
                Power => panel(s, f, accent),
                Screen => divider(s, f, accent),
                Counter => cash_desk(s, f, accent),
                Study => instruments::desk(
                    s,
                    f,
                    match zone {
                        b'D' => 19,
                        b'B' => 22,
                        _ => (index % 4) as u8,
                    },
                ),
                Ward => care::gurney(s, f, index),
                Orbital => high_street::orbital(s, f),
                Turntable => high_street::turntable(s, f),
                Enlarger => high_street::photo(s, f, false),
                Proofs => high_street::photo(s, f, true),
                Optics => high_street::lens(s, f),
                ClockShop => high_street::clocks(s, f),
                Sewing => high_street::sewing(s, f, accent),
                Blooms => high_street::blooms(s, f),
                Fryer => high_street::fryer(s, f),
                Tea => high_street::tea(s, f),
                Hotel => high_street::keys(s, f),
                Bags => high_street::lost_property(s, f),
                Enamel => high_street::enamel(s, f, if level == 0 { 6 } else { 9 }),
                Pipes => high_street::dispatch(s, f),
                Gauges => high_street::gauges(s, f),
                Fruit => trade::produce(s, f, index),
                ModelRail => high_street::railway(s, f),
                Brace => high_street::brace(s, f),
                Settle => {
                    domestic::couch(s, run(f, 0., 0., -1.362, 0.), fabric);
                    domestic::rug(s, run(f, 0., 0., 0.013, 0.), 2.28, 1.941, paint);
                    domestic::console(s, run(f, 0., 0., 1.437, SOUTH));
                }
            }
            if let Some(survey) = &mut s.survey {
                survey.fitted(o.address, k.entry().0, level, f, start..s.verts.len());
            }
        }
    }
}

// Low chest with sliding tambour doors, a pair of speakers and a radio.
fn breakfront(s: &mut MeshStream, f: Frame, c: Dye) {
    f.box3(s, 0., 0.087, 0., 2.852, 0.736, 0.536, WALNUT, 131.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 2.664, 0.132, 0.443, INK, 0.);
    f.box3(s, 0., 0.795, 0., 2.917, 0.069, 0.638, tint(WALNUT, 1.38), 131.);
    for sign in [-1., 1.] {
        f.box3(s, sign * 0.701, 0.146, 0.268, 1.356, 0.58, 0.061, tint(WALNUT, 1.22), 131.);
        f.box3(s, sign * 0.115, 0.328, 0.313, 0.049, 0.242, 0.039, INK, 3.);
        let g = run(f, sign * 0.992, 0.864, -0.043, -sign * 0.127);
        g.box3(s, 0., 0., 0., 0.231, 0.329, 0.232, INK, 0.);
        g.box3(s, 0., 0.019, 0.117, 0.194, 0.291, 0.017, STEEL, 133.);
        g.box3(s, 0., 0.043, 0.124, 0.044, 0.019, 0.007, CHALK, 0.);
    }
    let g = run(f, 0.318, 0.865, 0.036, 0.);
    g.box3(s, 0., 0., 0., 0.632, 0.152, 0.417, c, 115.);
    g.box3(s, 0., 0.014, 0.216, 0.619, 0.122, 0.025, INK, 0.);
    g.box3(s, -0.057, 0.066, 0.229, 0.292, 0.038, 0.011, AMBER, 74.125);
    for x in [-0.256, 0.243] {
        crate::landmarks::disc(s, run(g, x, 0.079, 0.231, 0.), 0.043, 0.054, RIM, 3., 8);
    }
    for i in 0..3 {
        let k = run(f, -0.413, 0.865 + i as f32 * 0.058, 0.031, 0.081 - i as f32 * 0.112);
        k.box3(s, 0., 0., 0., 0.246, 0.054, 0.312, [c, CHALK, BERRY][i], 0.);
    }
}

// The drawing register. Shallow labelled drawers below a run of steel
// doors house the larger boxed originals.
fn files(s: &mut MeshStream, f: Frame, c: Dye) {
    let shell = tint(c, 0.76);
    f.box3(s, 0., 0.061, 0., 3.493, 2.017, 0.714, shell, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 3.384, 0.109, 0.644, INK, 0.);
    f.box3(s, 0., 2.077, 0., 3.538, 0.058, 0.824, STEEL, 3.);
    for i in 0..3 {
        let p = run(f, (i as f32 - 1.) * 1.142, 0., 0.367, 0.);
        for j in 0..3 {
            let y = 0.117 + j as f32 * 0.268;
            p.box3(s, 0., y, 0., 1.103, 0.245, 0.047, c, 115.);
            p.box3(s, -0.368, y + 0.12, 0.025, 0.211, 0.071, 0.022, CHALK, 0.);
            p.box3(s, 0.026, y + 0.125, 0.036, 0.278, 0.048, 0.046, INK, 3.);
        }
        for sign in [-1., 1.] {
            p.box3(s, sign * 0.28, 0.945, 0., 0.538, 1.088, 0.054, RIM, 115.);
            p.box3(s, sign * 0.076, 1.194, 0.036, 0.04, 0.224, 0.046, STEEL, 3.);
            p.box3(s, sign * 0.28, 1.78, 0.031, 0.319, 0.024, 0.014, shell, 0.);
        }
    }
}

// Double-sided shelving. The colour of the binding replaces the paper
// label on alternating tiers, leaving a missing run in each bay.
fn journals(s: &mut MeshStream, f: Frame, c: Dye, n: usize) {
    f.box3(s, 0., 0.021, 0., 3.264, 0.263, 1.017, STEEL, 115.);
    f.box3(s, 0., 0.243, 0., 3.242, 1.858, 0.126, STEEL, 115.);
    for x in [-1.607, 0., 1.607] {
        f.box3(s, x, 0.147, 0., 0.102, 1.998, 1.002, c, 115.);
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 2.088, 0., 3.344, 0.089, 1.066, c, 115.);
    let colours = [CHALK, BERRY, WALNUT, PEARL, c, SLATE];
    for j in 0..4 {
        let y = 0.268 + j as f32 * 0.461;
        f.box3(s, 0., y - 0.027, 0., 3.274, 0.044, 1.048, INK, 0.);
        for (row, x) in [-0.804, 0.804].into_iter().enumerate() {
            let p = run(f, x, y + 0.018, 0., 0.);
            for i in 0..4 {
                if (i + row * 3 + j * 2 + n) % 7 == 1 {
                    continue;
                }
                let k = i + row * 4 + j * 3 + n;
                let t = colours[k % 6];
                let height = 0.284 + 0.036 * (k % 4) as f32;
                let u = (i as f32 - 1.5) * 0.343;
                p.box3(s, u, 0., 0., 0.329, height, 0.829, t, 0.);
                p.box3(
                    s,
                    u,
                    height - 0.107,
                    0.,
                    0.334,
                    0.053,
                    0.847,
                    if k % 6 == 0 || k % 6 == 3 { c } else { CHALK },
                    0.,
                );
            }
        }
    }
}

// Tilt the plan, the sliding square and the paper together. These are
// the same line and plant diagrams found in the buildings downstairs.
fn drafting(s: &mut MeshStream, f: Frame, c: Dye, zone: u8) {
    for side in [-1., 1.] {
        f.box3(s, side * 0.886, 0.04, 0., 0.369, 1.04, 0.769, c, 115.);
        f.box3(s, side * 0.886, 0., 0., 0.43, 0.091, 1.208, INK, 0.);
    }
    f.box3(s, 0., 0.364, -0.293, 1.693, 0.433, 0.17, STEEL, 115.);
    if s.recording() {
        f.box3(s, 0., 0.876, 0., 2.548, 0.29, 1.148, STEEL, 0.);
        f.box3(s, 0., 1.162, -0.354, 2.548, 0.301, 0.445, STEEL, 0.);
        return;
    }
    crate::landmarks::bar(s, run(f, 0., 0., 0., EAST), [-0.584, 0.912], [0.584, 1.448], 0.084, 2.529, WALNUT);
    let at = |x, z, h| f.pt(x, 1.228 - z * 0.459 + h, z);
    let face = |s: &mut MeshStream, x: f32, l: f32, w: f32, d: f32, h: f32, col: Dye, mat: f32| {
        s.quad(at(x, l, h), at(x + w, l, h), at(x + w, l - d, h), at(x, l - d, h), col, mat, 1., None)
    };
    face(s, -1.227, 0.549, 2.454, 1.096, 0.005, PEARL, 0.);
    face(s, -0.924, 0.445, 1.42, 0.877, 0.011, CHALK, 0.);
    let id: u8 = match zone {
        b'F' | b'E' => 23,
        b'A' | b'B' => 21,
        _ => 19,
    };
    let start = s.verts.len();
    face(s, -0.886, 0.407, 1.319, 0.809, 0.016, [1.; 3], 111.);
    register(s, start, id);
    face(s, -1.248, 0.285, 2.323, 0.054, 0.022, STEEL, 0.);
    face(s, -1.244, 0.258, 2.3, 0.012, 0.024, OCHRE, 0.);
    face(s, 0.681, 0.285, 0.037, 0.674, 0.023, BERRY, 0.);
    f.box3(s, 0., 0.883, 0.561, 2.592, 0.134, 0.071, INK, 3.);
    for x in [-0.983, 0.984] {
        f.box3(s, x, 1.441, -0.517, 0.132, 0.071, 0.138, c, 115.);
    }
}

fn seats(s: &mut MeshStream, f: Frame, c: Dye) {
    // A common spine with individual folded seats. Arm rests finish
    // slightly short of the front edge of each seat.
    for x in [-0.983, 0.983] {
        f.box3(s, x, 0., 0., 0.142, 0.384, 0.364, INK, 3.);
        f.box3(s, x, 0., 0., 0.164, 0.067, 0.771, STEEL, 3.);
    }
    f.box3(s, 0., 0.226, -0.014, 2.753, 0.289, 0.69, STEEL, 115.);
    f.box3(s, 0., 0.514, -0.317, 2.738, 0.547, 0.169, c, 115.);
    if s.recording() {
        return;
    }
    for i in 0..4 {
        let g = run(f, (i as f32 - 1.5) * 0.686, 0., 0., 0.);
        g.box3(s, 0., 0.443, 0.119, 0.634, 0.103, 0.677, tint(c, 1.353), 133.);
        g.box3(s, 0., 0.534, -0.219, 0.629, 0.532, 0.145, c, 133.);
        g.box3(s, 0., 1.03, -0.249, 0.629, 0.096, 0.204, tint(c, 1.284), 133.);
        g.box3(s, 0., 0.914, -0.147, 0.175, 0.033, 0.013, PEARL, 0.);
    }
    for x in [-1.367, -0.684, 0., 0.684, 1.367] {
        f.box3(s, x, 0.317, 0.238, 0.048, 0.384, 0.092, RIM, 3.);
        f.box3(s, x, 0.682, 0.078, 0.068, 0.062, 0.501, INK, 3.);
    }
}

fn booth(s: &mut MeshStream, f: Frame, c: Dye) {
    for sign in [-1., 1.] {
        let b = run(f, 1.084 * sign, 0., 0., -sign * EAST);
        b.box3(s, 0., 0.047, 0., 1.968, 0.448, 0.632, WALNUT, 131.);
        b.box3(s, 0., 0.481, -0.233, 1.969, 0.724, 0.22, c, 133.);
        if !s.recording() {
            b.box3(s, 0., 0., 0., 1.823, 0.112, 0.557, INK, 0.);
            b.box3(s, 0., 0.388, 0.062, 2.014, 0.113, 0.609, tint(c, 1.27), 133.);
            b.box3(s, 0., 1.177, -0.239, 2.021, 0.068, 0.268, CHALK, 0.);
            for x in [-0.76, -0.38, 0., 0.38, 0.76] {
                b.box3(s, x, 0.498, -0.133, 0.334, 0.653, 0.131, tint(c, 1.173), 133.);
            }
        }
    }
    f.box3(s, 0., 0.086, 0., 0.354, 0.648, 1.372, INK, 3.);
    f.box3(s, 0., 0.718, 0., 0.918, 0.085, 1.792, CHALK, 118.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 0.587, 0.124, 1.528, STEEL, 115.);
    f.box3(s, 0., 0.729, 0., 0.928, 0.041, 1.798, RIM, 0.);
    f.box3(s, 0., 0.802, -0.707, 0.29, 0.145, 0.153, STEEL, 115.);
    for x in [-0.091, 0., 0.091] {
        f.cyl(s, x, 0.938, -0.691, 0.038, 0.095, if x == 0. { BERRY } else { PEARL }, 0., 6, 0.031, 1.);
    }
}

fn divider(s: &mut MeshStream, f: Frame, c: Dye) {
    f.box3(s, 0., 0.127, 0., 3.796, 0.751, 0.146, c, 115.);
    f.box3(s, 0., 0.875, 0., 3.796, 1.148, 0.121, [0.496, 0.592, 0.54], 119.);
    if s.recording() {
        return;
    }
    for i in 0..4 {
        let x = (i as f32 - 1.5) * 1.255;
        f.box3(s, x, 0.029, 0., 0.067, 2.063, 0.174, STEEL, 3.);
        f.box3(s, x, 0., 0., 0.091, 0.092, 0.322, INK, 3.);
    }
    for y in [0.128, 0.848, 2.013] {
        f.box3(s, 0., y, 0., 3.866, 0.093, 0.189, STEEL, 3.);
    }
    for y in [1.239, 1.312] {
        f.box3(s, 0., y, 0., 3.801, 0.028, 0.179, CHALK, 0.);
    }
}

// Guarded inspection bench. The hood and guide rails allow a clear
// view along the line from the bay doors.
fn inspection(s: &mut MeshStream, f: Frame, c: Dye) {
    f.box3(s, 0., 0.104, 0., 4.34, 0.822, 1.214, c, 115.);
    f.box3(s, -0.939, 0.906, 0., 0.948, 0.619, 1.263, STEEL, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 4.179, 0.191, 1.062, INK, 0.);
    f.box3(s, 0., 0.889, 0., 4.437, 0.108, 1.322, INK, 3.);
    for i in 0..17 {
        f.box3(s, (i as f32 - 8.) * 0.25, 0.993, 0., 0.164, 0.039, 1.263, RIM, 3.);
    }
    for sign in [-1., 1.] {
        let p = run(f, -0.939, 0., 0., if sign == 1. { 0. } else { SOUTH });
        p.box3(s, 0., 1.053, 0.63, 0.779, 0.417, 0.07, INK, 0.);
        p.box3(s, 0., 1.186, 0.667, 0.616, 0.181, 0.014, RIM, 3.);
        p.box3(s, 0.183, 1.204, 0.685, 0.119, 0.133, 0.033, VERMILION, 3.);
        f.box3(s, 0., 0.836, sign * 0.638, 4.401, 0.068, 0.076, OCHRE, 3.);
        for x in [-1.389, 0., 1.387] {
            f.box3(s, x, 0.193, sign * 0.598, 1.304, 0.517, 0.044, tint(c, 1.33), 115.);
            f.box3(s, x - 0.421, 0.528, sign * 0.626, 0.262, 0.064, 0.042, INK, 3.);
        }
    }
    f.box3(s, -0.939, 1.523, 0., 0.968, 0.053, 1.283, OCHRE, 0.);
}

const PACK: Dye = [0.534, 0.388, 0.234];

fn pallets(s: &mut MeshStream, f: Frame) {
    for x in [-1.771, 0., 1.771] {
        for z in [-0.81, 0.81] {
            f.box3(s, x, 0., z, 0.127, 2.124, 0.123, STEEL, 3.);
        }
    }
    for n in 0..2 {
        let y = 0.172 + n as f32 * 0.981;
        f.box3(s, 0., y - 0.129, 0., 3.628, 0.135, 1.698, OCHRE, 3.);
        for i in 0..4 {
            let x = (i as f32 - 1.5) * 0.834;
            let h = [0.714, 0.453, 0.632, 0.799][(i + 2 * n) % 4];
            let p = run(f, x, y, 0., 0.);
            p.box3(s, 0., 0., 0., 0.781, h, 1.475, tint(PACK, 0.673 + h * 0.52), 0.);
            if !s.recording() {
                p.box3(s, -0.176, 0., 0., 0.063, h + 0.011, 1.496, CHALK, 0.);
                p.box3(s, 0.198, h * 0.43, 0., 0.196, 0.139, 1.483, PEARL, 0.);
            }
        }
    }
    if !s.recording() {
        f.box3(s, 0., 2.018, 0., 3.699, 0.098, 1.741, STEEL, 115.);
    }
}

fn drums(s: &mut MeshStream, f: Frame, c: Dye) {
    f.box3(s, 0., 0., 0., 2.421, 0.22, 1.147, WALNUT, 131.);
    for i in 0..3 {
        let h = if i == 1 { 1.207 } else { 1.516 };
        let p = run(f, (i as f32 - 1.) * 0.787, 0.216, 0., 0.);
        if s.recording() {
            p.box3(s, 0., 0., 0., 0.649, h, 0.649, STEEL, 0.);
            continue;
        }
        p.cyl(s, 0., 0., 0., 0.359, h, if i == 1 { BERRY } else { c }, 115., 10, 0.359, 1.);
        for level in [0.056, 0.317, 0.693, 0.976] {
            p.cyl(s, 0., level * h - 0.039, 0., 0.384, 0.062, RIM, 3., 10, 0.384, 1.);
        }
        p.cyl(s, 0., h * 0.743, 0., 0.363, 0.071, OCHRE, 0., 10, 0.363, 1.);
        p.cyl(s, -0.16, h, 0.123, 0.054, 0.038, STEEL, 3., 7, 0.054, 1.);
    }
    if !s.recording() {
        for x in [-1.146, 0., 1.146] {
            f.box3(s, x, 0., 0., 0.165, 0.192, 1.181, INK, 0.);
        }
    }
}

fn panel(s: &mut MeshStream, f: Frame, c: Dye) {
    f.box3(s, 0., 0., 0., 3.121, 2.432, 0.737, tint(c, 0.644), 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 2.411, 0., 3.169, 0.092, 0.859, STEEL, 115.);
    for i in 0..3 {
        let p = run(f, (i as f32 - 1.) * 1.015, 0., 0.381, 0.);
        p.box3(s, 0., 0.124, 0., 0.978, 2.239, 0.038, c, 115.);
        p.box3(s, 0., 0.218, 0.023, 0.868, 0.433, 0.025, INK, 0.);
        for j in 0..4 {
            p.box3(s, 0., 0.25 + j as f32 * 0.106, 0.039, 0.791, 0.042, 0.046, STEEL, 3.);
        }
        p.box3(s, -0.371, 0.991, 0.046, 0.056, 0.329, 0.064, INK, 3.);
        p.box3(s, 0., 1.512, 0.028, 0.857, 0.609, 0.044, STEEL, 115.);
        p.box3(s, 0., 1.668, 0.048, 0.796, 0.423, 0.036, INK, 0.);
        for sign in [-1., 1.] {
            p.box3(s, sign * 0.18, 1.816, 0.077, 0.289, 0.18, 0.025, CHALK, 0.);
            p.box3(s, sign * 0.211, 1.817, 0.09, 0.021, 0.113, 0.007, INK, 0.);
            p.box3(s, sign * 0.31, 1.571, 0.072, 0.092, 0.044, 0.026, if i == 0 { AMBER } else { TUBE }, 74.125);
        }
    }
}

fn cash_desk(s: &mut MeshStream, f: Frame, c: Dye) {
    f.box3(s, 0., 0.042, 0., 2.526, 0.926, 0.918, c, 115.);
    f.box3(s, -0.589, 0.944, 0., 0.702, 0.321, 0.562, STEEL, 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., 2.447, 0.174, 0.813, INK, 0.);
    f.box3(s, 0., 0.902, 0., 2.607, 0.094, 1.044, PEARL, 118.);
    f.box3(s, 0., 0.798, 0., 2.554, 0.057, 0.965, OCHRE, 0.);
    let p = run(f, -0.589, 0.995, 0., SOUTH);
    p.box3(s, 0., 0., 0., 0.761, 0.147, 0.643, INK, 0.);
    p.box3(s, 0., 0.098, -0.176, 0.681, 0.308, 0.237, PEARL, 0.);
    p.box3(s, 0., 0.212, -0.311, 0.533, 0.152, 0.039, INK, 0.);
    p.box3(s, -0.072, 0.25, -0.331, 0.318, 0.061, 0.013, TUBE, 74.125);
    for i in 0..4 {
        p.box3(s, 0., 0.26, 0.043 + 0.067 * i as f32, 0.483, 0.044, 0.048, if i == 3 { OCHRE } else { RIM }, 3.);
    }
    for x in [-0.809, 0., 0.809] {
        f.box3(s, x, 0.236, -0.461, 0.742, 0.545, 0.039, tint(c, 1.19), 115.);
        f.box3(s, x, 0.662, -0.495, 0.218, 0.049, 0.059, INK, 3.);
    }
}
