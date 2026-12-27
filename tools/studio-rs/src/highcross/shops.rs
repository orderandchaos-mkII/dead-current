//! Shop fittings along the occupied streets. Bay zero is always the
//! northernmost or westernmost bay. Face out into the street. No sign
//! or lowered shutter may cover a live door or breakable pane.
use super::*;
use crate::{landmarks::bar, wfc_solver::SolvedBuilding};
use Mount::*;

#[derive(Clone, Copy, PartialEq)]
enum Mount {
    Window,
    Blade,
    Roll,
    Canvas,
    Stall,
    Hatch,
}

// Address, facade, first bay, span, print and attachment.
#[rustfmt::skip]
const STREET: &[(&str, u8, usize, usize, u8, Mount)]=&[
    ("A02", b'W', 1, 1, 92, Blade),
    ("A05", b'E', 0, 1, 89, Canvas),
    ("A08", b'N', 1, 1, 90, Roll),
    ("A09", b'W', 1, 1, 95, Blade),
    ("A12", b'S', 4, 1, 93, Window),
    ("A15", b'S', 4, 1, 92, Window),
    ("A16", b'N', 5, 1, 102, Blade),
    ("A17", b'W', 0, 1, 91, Roll),

    ("B02", b'W', 4, 1, 102, Window),
    ("B04", b'W', 4, 1, 96, Canvas),
    ("B09", b'S', 0, 1, 92, Roll),
    ("B12", b'S', 4, 1, 95, Blade),
    ("B14", b'S', 5, 1, 90, Canvas),
    ("B16", b'S', 1, 1, 93, Blade),
    ("B17", b'S', 5, 2, 90, Canvas),

    ("C02", b'S', 5, 2, 94, Roll),
    ("C05", b'N', 1, 1, 90, Blade),
    ("C06", b'W', 4, 1, 97, Window),
    ("C12", b'E', 0, 2, 90, Canvas),
    ("C13", b'W', 6, 1, 97, Window),

    ("D01", b'N', 1, 1, 102, Blade),
    ("D02", b'N', 0, 1, 102, Window),
    ("D04", b'E', 0, 1, 89, Roll),
    ("D05", b'S', 5, 2, 90, Canvas),
    ("D10", b'N', 0, 2, 90, Canvas),
    ("D11", b'W', 5, 2, 93, Roll),
    ("D14", b'W', 0, 2, 102, Window),
    ("D15", b'W', 0, 1, 90, Blade),
    ("D16", b'W', 7, 1, 94, Window),

    ("E01", b'N', 1, 4, 87, Stall),
    ("E01", b'N', 8, 4, 88, Stall),
    ("E01", b'S', 8, 1, 100, Hatch),
    ("E02", b'N', 0, 1, 93, Roll),
    ("E03", b'W', 1, 1, 91, Blade),
    ("E05", b'W', 0, 1, 98, Roll),
    ("E06", b'E', 4, 2, 88, Canvas),
    ("E07", b'S', 6, 1, 88, Blade),
    ("E08", b'N', 4, 1, 92, Window),
    ("E10", b'N', 5, 3, 90, Canvas),
    ("E13", b'N', 1, 1, 97, Blade),
    ("E14", b'N', 6, 3, 89, Canvas),
    ("E17", b'W', 4, 1, 90, Window),
    ("E19", b'S', 4, 1, 89, Roll),
    ("E21", b'S', 2, 1, 100, Hatch),

    ("F01", b'W', 7, 1, 99, Hatch),
    ("F03", b'N', 5, 1, 99, Window),
    ("F05", b'N', 8, 1, 100, Hatch),
    ("F06", b'W', 0, 1, 99, Hatch),
    ("F08", b'W', 7, 1, 101, Hatch),
    ("F11", b'S', 4, 1, 90, Canvas),
    ("F15", b'E', 0, 1, 89, Roll),
    ("F18", b'W', 0, 1, 92, Blade),
];

// Reserve these exact bays before assigning breakable windows. A shift in
// the road or entrance should never hang a shutter over a live pane.
pub(crate) fn mounted(address: &str, side: u8, bay: usize) -> bool {
    STREET.iter().any(|&(id, wall, first, count, ..)| {
        id == address && wall == side && (first..first + count).contains(&bay)
    })
}

// Match canopy cloth, hanger bars and shutter trim to the shop vinyls.
fn paint(id: u8) -> Dye {
    match id {
        87 | 95 | 98 | 99 => ACID,
        88 | 89 | 92 | 94 | 100 => ELECTRIC,
        90 | 97 | 101 | 102 => RUBINE,
        91 | 93 | 96 => HOT_PINK,
        _ => STEEL,
    }
}

struct Front {
    f: Frame,
    width: f32,
    yaw: f32,
    page: u8,
    mount: Mount,
}

fn face(b: &SolvedBuilding, side: u8, bay: usize, span: usize) -> (Frame, f32) {
    let [w, d] = [b.bounds.w, b.bounds.d];
    let u = 3. * (bay as f32 + 0.5 * span as f32);
    let (x, z, yaw) = match side {
        b'N' => (u - 0.5 * w, -0.5 * d, SOUTH),
        b'S' => (u - 0.5 * w, 0.5 * d, 0.),
        b'E' => (0.5 * w, u - 0.5 * d, EAST),
        b'W' => (-0.5 * w, u - 0.5 * d, -EAST),
        _ => unreachable!(),
    };
    let f = Frame::new(b.world_bounds.cx, b.base_y, b.world_bounds.cz, b.xform.angle, 1.);
    (run(f, x, 0., z, yaw), yaw + b.xform.angle)
}
fn fronts(solved: &SolvedScene) -> impl Iterator<Item = Front> + '_ {
    STREET.iter().filter_map(move |&(address, side, first, span, page, mount)| {
        let b = solved.buildings.iter().find(|b| b.occupant.is_some_and(|o| o.door_code() == address))?;
        let (f, yaw) = face(b, side, first, span);
        Some(Front { f, width: 3. * span as f32 - 0.247, yaw, page, mount })
    })
}

#[cfg(test)]
pub(super) fn check(solved: &SolvedScene) {
    use crate::rooms::windows::{bay, Treatment};
    let mut occupied = std::collections::BTreeSet::new();
    for &(address, side, first, n, id, _) in STREET {
        let b = solved.buildings.iter().find(|b| b.occupant.is_some_and(|o| o.door_code() == address)).unwrap();
        assert!((87..103).contains(&id));
        for k in first..first + n {
            assert!(occupied.insert((address, side, k)));
            let (frame, _) = face(b, side, k, 1);
            let [cx, _, cz] = frame.pt(0., 0., 0.);
            let (i, e) = b
                .edges
                .iter()
                .enumerate()
                .find(|(_, e)| {
                    let [x, z] = crate::wfc_solver::local_to_world_xf(&b.xform, e.wx, e.wz);
                    (x - cx).hypot(z - cz) < 0.26
                })
                .unwrap_or_else(|| panic!("{address} missing bay {k}"));
            assert!(!e.has_door && e.module != "roller_shutter", "{address} bay {k} is a door");
            assert!(
                !matches!(bay(b, i, 0).map(|w| w.treatment), Some(Treatment::Glass | Treatment::Boards)),
                "{address} bay {k} is a live window"
            );
        }
    }
}

const CANVAS: Dye = [0.849, 0.824, 0.799];
const OXIDE: Dye = [0.218, 0.259, 0.251];

// Two pitched runs of striped cloth on steel scissor arms. A weighted
// valance hangs below the roller. Far enough up to run under the lip.
fn awning(s: &mut MeshStream, f: Frame, w: f32, reach: f32, c: Dye) {
    if s.recording() {
        f.box3(s, 0., 2.646, reach * 0.5, w, 0.368, reach, c, 0.);
        return;
    }
    let rear = 3.294;
    let lip = 2.858;
    let stripes = (w / 0.427).round() as i32 | 1;
    let spread = w / stripes as f32;
    for j in 0..stripes {
        let x = spread * (j as f32 - (stripes - 1) as f32 * 0.5);
        let colour = if j % 2 == 0 { c } else { CANVAS };
        let k = run(f, x, 0., 0., EAST);
        bar(s, k, [-reach, lip], [-0.054, rear], 0.035, spread + 0.001, colour);
        f.box3(s, x, lip - 0.266, reach, spread, 0.278, 0.052, tint(colour, 0.92), 133.);
    }
    f.box3(s, 0., rear - 0.063, 0.117, w + 0.082, 0.157, 0.196, STEEL, 115.);
    f.box3(s, 0., lip - 0.284, reach, w + 0.031, 0.041, 0.072, INK, 3.);
    f.box3(s, 0., lip - 0.104, reach - 0.076, w + 0.09, 0.122, 0.124, tint(c, 0.61), 115.);
    let spans = (w / 3.07).round() as i32;
    for i in 0..=spans {
        let x = (w - 0.311) * (i as f32 / spans as f32 - 0.5);
        let g = run(f, x, 0., 0., -EAST);
        bar(s, g, [0.09, 2.314], [reach - 0.106, lip - 0.069], 0.047, 0.066, RIM);
        bar(s, g, [0.091, 3.186], [reach - 0.106, lip - 0.069], 0.071, 0.09, STEEL);
        g.box3(s, 0.086, 2.206, 0., 0.159, 0.973, 0.109, INK, 3.);
    }
}

// A blade presents both faces to pedestrians approaching along a facade.
// Its square lower mounting stays above the tallest standing player.
fn blade(s: &mut MeshStream, f: Frame, id: u8) {
    if s.recording() {
        return;
    }
    f.box3(s, 0., 2.47, 0.731, 0.161, 1.069, 1.185, INK, 115.);
    for y in [2.551, 3.343] {
        f.box3(s, 0., y, 0.156, 0.235, 0.097, 0.334, STEEL, 3.);
    }
    f.box3(s, 0., 2.447, 0.739, 0.173, 0.062, 1.213, paint(id), 3.);
    for side in [-1., 1.] {
        print(s, run(f, 0.093 * side, 2.545, 0.733, EAST * side), id, 0., 0., 0., 1.05, 0.945, false);
    }
}

fn shutter(s: &mut MeshStream, f: Frame, w: f32, c: Dye, base: f32, top: f32) {
    // The slats are weathered galvanised steel. Keep the full shop colour
    // on the roller housing and bottom rail, even under the market tubes.
    let slats = std::array::from_fn(|i| 0.72 * STEEL[i] + 0.28 * c[i]);
    f.box3(s, 0., base, 0.115, w, top - base, 0.217, slats, 115.);
    if s.recording() {
        return;
    }
    for x in [-1., 1.] {
        f.box3(s, x * w * 0.5, base, 0.192, 0.101, top - base + 0.039, 0.181, INK, 3.);
    }
    f.box3(s, 0., top - 0.071, 0.137, w + 0.149, 0.205, 0.346, c, 115.);
    let n = ((top - base) / 0.143).floor() as i32;
    for i in 1..=n {
        f.box3(s, 0., base + 0.139 * i as f32, 0.218, w - 0.1, 0.024, 0.026, OXIDE, 0.);
    }
    f.box3(s, 0., base + 0.011, 0.201, w, 0.073, 0.094, c, 3.);
}

fn display(s: &mut MeshStream, f: Frame, w: f32, id: u8, c: Dye) {
    f.box3(s, 0., 0.624, 0.061, w, 1.979, 0.164, INK, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0.788, 0.162, w - 0.104, 1.692, 0.047, tint(c, 0.49), 115.);
    let size = 1.693;
    print(s, f, id, 0., 0.882, 0.191, size, size * 0.9, false);
    for x in [-1., 1.] {
        let u = x * (size * 0.5 + 0.055);
        f.box3(s, u, 0.808, 0.19, 0.053, 1.63, 0.052, STEEL, 3.);
    }
    f.box3(s, 0., 2.513, 0.16, w + 0.012, 0.167, 0.31, c, 3.);
    f.box3(s, 0., 0.678, 0.147, w + 0.026, 0.078, 0.36, RIM, 3.);
}

// A two-axle ice cart is still waiting to be pushed back into the
// auction. Its low tray lets players see across the square from cover.
fn fish_cart(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0.337, 0., 2.923, 0.705, 1.243, TEAL, 115.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 1.025, 0., 3.047, 0.132, 1.35, INK, 3.);
    for x in [-1.023, 1.023] {
        for sign in [-1., 1.] {
            let p = run(f, x, 0.302, sign * 0.579, if sign > 0. { 0. } else { SOUTH });
            crate::landmarks::disc(s, p, 0.306, 0.119, INK, 0., 11);
            crate::landmarks::disc(s, run(p, 0., 0., 0.117, 0.), 0.194, 0.033, RIM, 3., 11);
            crate::landmarks::disc(s, run(p, 0., 0., 0.145, 0.), 0.081, 0.04, STEEL, 3., 8);
        }
    }
    for i in 0..3 {
        let k = run(f, (i as f32 - 1.) * 0.965, 1.142, 0., 0.);
        k.box3(s, 0., 0., 0., 0.921, 0.177, 1.231, RIM, 115.);
        k.box3(s, 0., 0.165, 0., 0.852, 0.049, 1.159, if i == 0 { STEEL } else { ICE }, 119.);
        k.box3(s, 0., 0.035, 0.611, 0.252, 0.098, 0.047, INK, 115.);
        if i == 0 {
            continue;
        }
        for j in 0..4 {
            let p = run(
                k,
                if j % 2 == 0 { 0.039 } else { -0.024 },
                0.201,
                (j as f32 - 1.5) * 0.271,
                if j == 1 { SOUTH - 0.125 } else { 0.041 * j as f32 },
            );
            p.box3(s, 0., 0., 0., 0.492, 0.136, 0.166, STEEL, 3.);
            p.box3(s, 0.245, 0.02, 0., 0.159, 0.085, 0.098, OXIDE, 3.);
            p.box3(s, -0.052, 0.078, 0., 0.493, 0.065, 0.101, RIM, 3.);
            p.box3(s, -0.196, 0.135, 0., 0.023, 0.017, 0.028, INK, 0.);
            p.box3(s, 0.313, 0.024, 0., 0.041, 0.06, 0.201, STEEL, 3.);
        }
    }
    for side in [-1., 1.] {
        f.box3(s, -1.683, 0.766, side * 0.383, 0.758, 0.097, 0.089, STEEL, 3.);
        f.box3(s, -2.057, 0.663, side * 0.383, 0.093, 0.227, 0.098, INK, 3.);
    }
}

fn stalls(s: &mut MeshStream, f: Frame, w: f32, id: u8, ink: Dye) {
    let fruit = id == 87;
    let side = if fruit { -1. } else { 1. };
    let gap = if fruit { 1.298 } else { 0.337 };
    shutter(s, run(f, -side * 1.375, 0., 0., 0.), w - 2.92, ink, gap, 2.747);
    display(s, run(f, side * 4.421, 0., 0., 0.), 2.54, id, ink);
    if fruit {
        trade::produce(s, run(f, 1.616, 0., 1.114, -0.029), 4);
        trade::produce(s, run(f, -2.179, 0., 1.081, 0.), 2);
    } else {
        fish_cart(s, run(f, -2.562, 0., 1.698, 0.102));
        for i in 0..3 {
            let p = run(f, 1.659, 0.421 * i as f32, 0.867, 0.02 - 0.04 * i as f32);
            p.box3(s, 0., 0., 0., 1.278, 0.413, 0.915, TEAL, 115.);
            if s.recording() {
                continue;
            }
            p.box3(s, 0., 0.318, 0., 1.356, 0.082, 0.971, CEMENT, 3.);
            p.box3(s, 0., 0.392, 0., 1.162, 0.024, 0.849, INK, 0.);
            p.box3(s, 0., 0.131, 0.453, 0.638, 0.116, 0.044, INK, 0.);
        }
    }
    if s.recording() {
        return;
    }
    for x in [-3.2, 3.2] {
        batten(s, run(f, x, 2.673, 1.627, 0.), 2.268, if fruit { TUBE } else { ICE });
    }
}

impl Front {
    fn reach(&self) -> f32 {
        match self.mount {
            Canvas => 1.909,
            Stall => 2.641,
            Roll => 1.371,
            _ => 0.,
        }
    }

    fn build(self, s: &mut MeshStream) {
        let (f, w, id, c) = (self.f, self.width, self.page, paint(self.page));
        if matches!(self.mount, Stall | Canvas) {
            awning(s, f, w, self.reach(), c);
        }
        match self.mount {
            Blade => blade(s, f, id),
            Roll => {
                shutter(s, f, w, c, 0.64, 2.677);
                f.box3(s, 0., 2.732, 0.686, w + 0.116, 0.156, 1.39, c, 115.);
                if !s.recording() {
                    plate(s, run(f, 0., 0.946, 0.288, 0.), id, 1.468, 1.321, false);
                    batten(s, run(f, 0., 2.554, 0.794, 0.), 1.66, if id == 91 { ICE } else { TUBE });
                }
            }
            Window => display(s, f, w.min(2.682), id, c),
            Hatch => {
                if !s.recording() {
                    let p = run(f, 0., 0.213, 0.131, 0.);
                    grille(s, p, 2.423, 1.869, 14);
                    plate(s, run(p, 0., 0.534, 0.125, 0.), id, 0.879, 0.791, false);
                    for sign in [-1., 1.] {
                        p.box3(
                            s,
                            1.24 * sign,
                            0.,
                            0.,
                            0.087,
                            2.01,
                            0.214,
                            if id == 101 { VERMILION } else { OCHRE },
                            3.,
                        );
                    }
                }
            }
            Canvas => {
                display(s, run(f, if w < 3. { 0. } else { w * 0.5 - 1.527 }, 0., 0., 0.), 2.384, id, c);
                if w > 3. {
                    shutter(s, run(f, -1.49, 0., 0., 0.), w - 3.064, c, 1.533, 2.653);
                }
            }
            Stall => stalls(s, f, w, id, c),
        }
    }
}

pub(super) fn build(s: &mut MeshStream, solved: &SolvedScene) {
    for front in fronts(solved) {
        front.build(s);
    }
}

pub(super) fn shelter(solved: &SolvedScene) -> impl Iterator<Item = [f32; 5]> + '_ {
    fronts(solved).filter_map(|q| {
        let d = q.reach();
        if d == 0. {
            return None;
        }
        let [x, _, z] = q.f.pt(0., 0., d * 0.5);
        Some([x, z, q.width, d, q.yaw])
    })
}
