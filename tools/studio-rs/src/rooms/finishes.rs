//! Wall finishes, carpets, work mats and the secondary light switch plates
//! that make a room readable from the threshold. Everything is placed inside
//! the local shell before the building transform is applied.
use super::{
    centre, lights, prints, storey,
    windows::{self, Treatment},
    Axes, Use,
};
use crate::{
    catalogue::{palette::*, room_floor_color, tint},
    footprint::FLOOR,
    mesh_builder::{Frame, MeshStream},
    wfc_solver::{hash_int, world_to_local_xf, SolvedBuilding, SolvedCell},
};
use glam::{vec2, Vec2};
use std::f32::consts::PI;
type Colour = [f32; 3];

/// This lookup is used in the visual slab builder and the footstep grid.
pub fn surface(b: &SolvedBuilding, c: &SolvedCell, level: u32) -> (Colour, f32) {
    let Some(f) = storey(b, level) else {
        return room_floor_color(&c.room_type);
    };
    let area = f.activity(Axes::new(b.bounds, b.street_dir), centre(c.gx, c.gz));
    if level == 0 && c.floor_override.is_some() {
        return room_floor_color(&c.room_type);
    }
    let (mut tone, material) = room_floor_color(area.room());
    match area {
        Use::Kitchen | Use::Fish | Use::Cold => tone = [0.673, 0.709, 0.669],
        Use::Office | Use::Print | Use::Records => tone = [0.387, 0.449, 0.491],
        Use::Bedroom | Use::Parlour | Use::Reading | Use::Bedsit => {
            tone = tint(
                WOOD,
                [1.18, 1.27, 0.94][(level as usize + b.seed as usize) % 3],
            )
        }
        Use::Market | Use::Tapes | Use::Stall => tone = [0.56, 0.567, 0.546],
        _ => {}
    }
    (tone, material)
}
pub(super) fn paint(room: Use, k: u32) -> (Colour, Colour, Colour) {
    use Use::*;
    match room {
        Parlour | Bedroom | Bedsit | Reading => match k % 4 {
            0 => ([0.437, 0.321, 0.248], WOOD, CREAM),
            1 => ([0.263, 0.392, 0.373], SLATE, [0.769, 0.683, 0.503]),
            2 => ([0.404, 0.301, 0.355], PLUM, [0.80, 0.69, 0.62]),
            _ => ([0.353, 0.408, 0.46], WOOD, CHALK),
        },
        Arcade | Bar | Tapes => (PLUM, INK, [0.744, 0.209, 0.312]),
        Clinic | Chemist | Lab | Kitchen | Fish | Cold => ([0.52, 0.649, 0.598], BRINE, CREAM),
        Market | Diner | Laundry => ([0.734, 0.626, 0.427], DINER_RED, CREAM),
        Office | Print | Electronics | Records | Radio => {
            ([0.404, 0.437, 0.481], SLATE, [0.723, 0.69, 0.539])
        }
        _ => (
            [0.349, 0.376, 0.367],
            SLATE,
            if k % 3 == 0 { OCHRE } else { ZINC },
        ),
    }
}
// A fabric draw curtain gathers by the reveal, clear of the ballistics
// rectangle even where the cloth fans out at its hem. The alternating
// slopes give each fold a distinct highlight under a moving torch.
fn curtains(s: &mut MeshStream, f: Frame, w: windows::Bay, seed: u32) {
    let h = w.sill + w.height + 0.186;
    let room_tint = [PLUM, [0.363, 0.334, 0.241], RUST, BRINE, SLATE][seed as usize % 5];
    f.box3(s, 0., h, 0.097, w.width + 0.826, 0.076, 0.093, WOOD, 57.);
    for end in [-1., 1.] {
        let origin = end * (w.width * 0.5 + 0.117);
        let index = if end > 0. { 7 } else { 5 };
        let y = if w.seed % 3 == 0 {
            0.28
        } else {
            w.sill - 0.233
        };
        let row = [
            (y, 0.31),
            (y + 0.088, 0.308),
            (w.sill + 0.201, 0.189),
            (h - 0.06, 0.294),
        ];
        let shade = |n: usize| if n % 2 == 0 { 1.13 } else { 0.74 };
        let pt = |k: usize, b: usize| {
            let (yy, span) = row[b];
            let x =
                origin + end * ((k as f32 / index as f32) * span + if b == 2 { 0.076 } else { 0. });
            f.pt(x, yy, 0.102 + if k % 2 == 0 { 0.035 } else { -0.031 })
        };
        for k in 0..index {
            for i in 0..3 {
                let col = if i == 0 {
                    tint(CREAM, 0.86)
                } else {
                    tint(room_tint, shade(k))
                };
                let (l, r) = if end > 0. { (k, k + 1) } else { (k + 1, k) };
                s.quad(
                    pt(l, i),
                    pt(r, i),
                    pt(r, i + 1),
                    pt(l, i + 1),
                    col,
                    13.,
                    1.,
                    None,
                );
            }
        }
        f.box3(
            s,
            origin + end * 0.168,
            w.sill + 0.162,
            0.133,
            0.214,
            0.073,
            0.035,
            OCHRE,
            3.,
        );
        for k in 0..4 {
            f.box3(
                s,
                origin + end * (k as f32 * 0.084 + 0.017),
                h - 0.06,
                0.093,
                0.023,
                0.119,
                0.029,
                ZINC,
                3.,
            );
        }
    }
}

fn domestic_trim(s: &mut MeshStream, f: Frame, area: Use, top: f32, seed: u32, feature: bool) {
    let (_, rail, tone) = paint(area, seed);
    f.label(s, 0., 0.843, 0.014, 2.994, top - 0.843, tint(tone, 0.873));
    f.box3(
        s,
        0.,
        top - 0.128,
        0.026,
        2.986,
        0.065,
        0.044,
        tint(rail, 1.08),
        13.,
    );
    if !feature {
        return;
    }
    // A thin metallic line, a woven stripe or a repeated offset diamond.
    // Leave flat paper behind framed photographs and printed notices.
    let faded = tint(tone, 0.768);
    match seed % 3 {
        0 => {
            for i in -6..=6 {
                f.label(s, i as f32 * 0.227, 0.853, 0.019, 0.024, top - 1., faded);
            }
        }
        1 => {
            for j in 0..3 {
                f.label(
                    s,
                    0.,
                    top - 0.318 - j as f32 * 0.071,
                    0.019,
                    2.987,
                    0.031,
                    if j == 1 { rail } else { faded },
                );
            }
        }
        _ => {
            for i in -6..=6 {
                let x = i as f32 * 0.226;
                for t in [-1., 1.] {
                    f.stroke(
                        s,
                        [x, 1.102],
                        [x + 0.081 * t, 1.194],
                        0.022,
                        0.017,
                        faded,
                        13.,
                    );
                    f.stroke(
                        s,
                        [x + 0.081 * t, 1.194],
                        [x, 1.286],
                        0.022,
                        0.017,
                        faded,
                        13.,
                    );
                }
            }
        }
    }
}

fn dado(s: &mut MeshStream, f: Frame, room: Use, k: u32) {
    let (wall, rail, band) = paint(room, k);
    // Ending just below the lowest sill keeps the view through every
    // framed window clear. Leave the original brick above for the workshops.
    f.label(s, 0., 0.061, 0.015, 2.984, 0.692, wall);
    f.box3(
        s,
        0.,
        0.069,
        0.041,
        2.983,
        0.102,
        0.032,
        rail,
        if room.home() { 57. } else { 3. },
    );
    f.label(s, 0., 0.736, 0.022, 2.98, 0.079, rail);
    f.label(s, 0., 0.817, 0.017, 2.98, 0.024, band);
    if room.home() || matches!(room, Use::Reading | Use::Reception) {
        for i in -4..=4 {
            f.label(
                s,
                i as f32 * 0.327,
                0.173,
                0.021,
                0.018,
                0.568,
                tint(wall, 0.72),
            );
        }
    } else if matches!(
        room,
        Use::Kitchen | Use::Clinic | Use::Lab | Use::Cold | Use::Fish
    ) {
        for i in -5..=5 {
            f.label(
                s,
                i as f32 * 0.265,
                0.147,
                0.021,
                0.012,
                0.613,
                tint(wall, 0.71),
            );
        }
        for i in 1..=2 {
            f.label(
                s,
                0.,
                0.14 + i as f32 * 0.211,
                0.021,
                2.966,
                0.012,
                tint(wall, 0.71),
            );
        }
    }
}
fn floor_mat(s: &mut MeshStream, f: Frame, kind: Use, k: u32, wide: bool) {
    let size = if wide { 2.41 } else { 1.83 };
    let (cloth, selvedge, accent) = match k % 4 {
        0 => (RUST, [0.74, 0.514, 0.344], PLUM),
        1 => (BRINE, CHALK, SLATE),
        2 => (PLUM, OCHRE, INK),
        _ => ([0.404, 0.199, 0.282], [0.686, 0.484, 0.367], BRINE),
    };
    let domestic = kind.home() || matches!(kind, Use::Reading | Use::Reception | Use::Shelter);
    let base = if domestic { cloth } else { TAR };
    let edge = if domestic { selvedge } else { IRON };
    let d = if domestic { 1.41 } else { 0.878 };
    f.mat(s, 0., 0.012, 0., size, d, base);
    for sign in [-1., 1.] {
        f.mat(
            s,
            0.,
            0.015,
            sign * (d * 0.5 - 0.075),
            size - 0.117,
            0.046,
            edge,
        );
        f.mat(
            s,
            sign * (size * 0.5 - 0.078),
            0.015,
            0.,
            0.053,
            d - 0.113,
            edge,
        );
    }
    if domestic {
        for i in -1..=1 {
            let x = i as f32 * size * 0.256;
            let a = f.local(x, 0.019, 0., PI * 0.25, 1.);
            a.mat(s, 0., 0., 0., 0.331, 0.331, accent);
            a.mat(s, 0., 0.005, 0., 0.193, 0.193, edge);
            a.mat(s, 0., 0.01, 0., 0.092, 0.092, cloth);
        }
        for k in [-1., 1.] {
            for i in -3..=3 {
                f.mat(s, i as f32 * 0.206, 0.02, k * 0.473, 0.082, 0.041, edge);
            }
        }
    } else {
        for i in -4..=4 {
            f.mat(s, i as f32 * 0.146, 0.016, 0., 0.035, 0.511, SLATE);
        }
    }
}
pub fn dress(s: &mut MeshStream, b: &SolvedBuilding) {
    let Some(o) = b.occupant else { return };
    if b.spec.id == "relay_hall" || b.spec.id == "church" {
        return;
    }
    lights::install(s, b);
    let axes = Axes::new(b.bounds, b.street_dir);
    for (level, floor) in o.floors.iter().enumerate() {
        let level = level as u32;
        let y = b.style.story_height * level as f32;
        let seed = hash_int((b.seed ^ level * 881) as i32);
        let mut printed: Vec<Use> = Vec::new();
        for (i, e) in b.edges.iter().enumerate().filter(|(_, e)| e.floors > level) {
            let g = windows::inner(e, y);
            let n = windows::face(e);
            let area = floor.activity(axes, vec2(e.wx, e.wz) - n * 1.45);
            if e.has_gangway_door || e.has_balcony && level > 0 || e.has_stairs {
                continue;
            }
            if level == 0 && (e.has_door || e.module == "roller_shutter") {
                // Put the light switch on the strike side. The wide roller
                // and the road behind it must stay clear.
                if e.has_door && e.door_width < 1.9 {
                    let x = e.door_width * 0.5 + 0.229;
                    g.box3(s, x, 1.191, 0.024, 0.157, 0.198, 0.053, CHALK, 13.);
                    g.label(s, x, 1.236, 0.058, 0.083, 0.106, IRON);
                    g.label(s, x, 1.271, 0.065, 0.045, 0.057, CREAM);
                }
                continue;
            }
            if b.spec.landmark == Some("spindle_works") && level > 0 {
                continue;
            }
            let bay = windows::bay(b, i, level);
            if bay.is_some()
                || area.home()
                || matches!(
                    area,
                    Use::Clinic
                        | Use::Reading
                        | Use::Kitchen
                        | Use::Diner
                        | Use::Market
                        | Use::Tapes
                        | Use::Office
                )
            {
                dado(s, g, area, seed);
            }
            let Some(w) = bay else { continue };
            if w.treatment == Treatment::Glass && w.room.home() && w.seed % 4 != 0 {
                curtains(s, g, w, seed);
            }
            if matches!(w.treatment, Treatment::Panel | Treatment::Lining) {
                let top = b.style.story_height - 0.15;
                if w.room.home()
                    || matches!(
                        w.room,
                        Use::Diner
                            | Use::Office
                            | Use::Lab
                            | Use::Kitchen
                            | Use::Reading
                            | Use::Market
                            | Use::Clinic
                            | Use::Laundry
                    )
                {
                    let feature =
                        w.room.home() && (w.treatment == Treatment::Lining || w.seed % 2 == 0);
                    domestic_trim(s, g, w.room, top, seed, feature);
                }
                if w.treatment == Treatment::Lining {
                    continue;
                }
                let j = printed.iter().filter(|&&a| a == w.room).count();
                if !crate::highcross::placard(s, g, o, w.room, j, w.seed)
                    && !crate::blackpine::placard(s, g, o, w.room, j, w.seed)
                {
                    prints::display(s, g, w, j, seed);
                }
                printed.push(w.room);
            }
        }
        // Rugs anchor the seating group or the side of a bed. Rubber mats
        // sit on the operator side of a sink, till, machine or service desk.
        let mut laid: Vec<Vec2> = vec![];
        let well = crate::circulation::stair_cell(b);
        let mut mat = |id: &str, point: Vec2, heading: f32| {
            let offset = match id {
                "loveseat" | "linen-bed" | "studio-daybed" | "diner-booth" => 0.919,
                "cash-wrap" | "range" | "lathe" | "hoist" | "triage" | "roller" | "teller"
                | "snack-bar" => 0.882,
                _ => return,
            };
            if laid.len() >= 2 {
                return;
            }
            let n = vec2(heading.sin(), heading.cos());
            let at = point + n * offset;
            if laid.iter().any(|p| at.distance(*p) < 3.6) {
                return;
            }
            let area = floor.activity(axes, point);
            let wide = b.cells.len() > 10;
            let a = if wide { 1.22 } else { 0.94 };
            if crate::stairs::reserved(
                b,
                crate::footprint::Rect::aligned(at, n, vec2(a, 0.734)),
                0.1,
            ) {
                return;
            }
            for x in [-a, a] {
                for z in [-0.734, 0.734] {
                    let c = at - n.perp() * x + n * z;
                    if !b.cells.iter().any(|q| {
                        q.floors > level
                            && well != Some((q.gx, q.gz))
                            && (centre(q.gx, q.gz) - c).abs().max_element() <= 1.501
                    }) {
                        return;
                    }
                }
            }
            if b.edges.iter().any(|e| {
                let q = windows::face(e);
                let d = at - vec2(e.wx, e.wz);
                d.dot(q).abs() < 0.341 + 0.734 * n.dot(q).abs() + a * n.perp().dot(q).abs()
                    && d.dot(q.perp()).abs() < 2.37
            }) {
                return;
            }
            let f = Frame::new(at.x, if level == 0 { FLOOR } else { y }, at.y, heading, 1.);
            floor_mat(s, f, area, seed ^ laid.len() as u32, wide);
            laid.push(at);
        };
        if level == 0 {
            for a in &b.interior_props {
                let p = Vec2::from_array(world_to_local_xf(&b.xform, a.wx, a.wz));
                mat(a.asset_id, p, a.angle - b.xform.angle);
            }
        } else {
            for a in b
                .upstairs
                .iter()
                .filter(|q| q.level == level)
                .filter_map(|q| q.fixture)
            {
                mat(a.id, a.rect.c, a.yaw());
            }
        }
    }
}
