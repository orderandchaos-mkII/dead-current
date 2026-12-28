//! The district floor book supplies stair runs, openings and guards. Legacy
//! Studio studies and standalone tower assets retain the one-bay switchback.
#[path = "stairs/build.rs"]
mod build;
#[path = "stairs/finish.rs"]
mod finish;
#[path = "stairs/lift.rs"]
mod lift;
#[path = "stairs/plan.rs"]
mod plan;
#[path = "stairs/schedule.rs"]
mod schedule;
#[cfg(test)]
#[path = "stairs/tests.rs"]
mod tests;
use crate::footprint::Rect;
use glam::{vec2, Vec2};
pub use plan::Plan;
use plan::{EdgeKind, Run};

#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Form {
    Single,
    Line,
    Angle,
    Return,
    Well,
    Wrap,
    Branch,
}
#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Use {
    Home,
    Common,
    Public,
    Health,
    Work,
    Staff,
    Plant,
}
use crate::{circulation, footprint::FLOOR, wfc_solver::SolvedBuilding};

pub const START: f32 = -1.18;
pub const TURN: f32 = 0.30;
pub const END: f32 = 1.18;
pub const HALF: f32 = 1.08;

pub fn levels(b: &SolvedBuilding) -> u32 {
    if let Some(p) = &b.stair_plan {
        return p.levels;
    }
    let at = circulation::stair_cell(b);
    b.cells
        .iter()
        .find(|c| Some((c.gx, c.gz)) == at)
        .map_or(1, |c| c.floors)
}

pub fn fit(b: &mut SolvedBuilding) {
    if let Some(plan) = Plan::for_building(b) {
        // A bay wall can't run through a stair. The stair enclosure becomes
        // the new partition. Keep doors only if their full swing still fits.
        let nw = vec2(b.bounds.x0, b.bounds.z0);
        let address = b.occupant.unwrap().address;
        b.partitions.retain(|wall| {
            // Open the back of the parlour onto the new quarter-turn hall.
            // Remove the lone end panel left across the vault receiving aisle.
            let local = vec2(wall.wx, wall.wz) - nw;
            if (address == "H-A04" && local.distance(vec2(7.5, 12.)) < 0.01)
                || (address == "H-C10" && local.distance(vec2(9., 25.5)) < 0.01)
            {
                return false;
            }
            let n = vec2(wall.dir.dx as f32, wall.dir.dz as f32);
            let r = Rect::aligned(vec2(wall.wx, wall.wz), n, vec2(1.5, 0.09));
            !plan.reserve.iter().any(|zone| {
                zone.overlaps(r, 0.12)
                    || (wall.has_door && zone.overlaps(crate::footprint::open_leaf(wall), 0.25))
            })
        });
        b.stairs = Some(plan.frame);
        b.stair_plan = Some(plan);
    } else {
        b.stairs = circulation::choose_stairs(b);
    }
}

pub fn reserved(b: &SolvedBuilding, r: Rect, pad: f32) -> bool {
    if let Some(p) = &b.stair_plan {
        p.reserve.iter().any(|w| w.overlaps(r, pad))
    } else {
        b.stairs.is_some_and(|w| w.overlaps(r, pad))
    }
}

/// Subtract the same openings in plan for visible soffits and collision.
/// All quarters are exact, even if the building turns with the street.
pub fn slab(b: &SolvedBuilding, at: Vec2, size: Vec2, mut emit: impl FnMut(Vec2, Vec2)) {
    let Some(p) = &b.stair_plan else {
        emit(at, size);
        return;
    };
    let min = at - size * 0.5;
    let max = at + size * 0.5;
    fn slice(lo: Vec2, hi: Vec2, cuts: &[Rect], emit: &mut impl FnMut(Vec2, Vec2)) {
        if (hi - lo).min_element() < 0.001 {
            return;
        }
        let Some((cut, rest)) = cuts.split_first() else {
            emit((hi + lo) * 0.5, hi - lo);
            return;
        };
        let extent = vec2(cut.radius(Vec2::X), cut.radius(Vec2::Y));
        let a = (cut.c - extent).max(lo);
        let b = (cut.c + extent).min(hi);
        if (b - a).min_element() <= 0. {
            slice(lo, hi, rest, emit);
            return;
        }
        slice(lo, vec2(a.x, hi.y), rest, emit);
        slice(vec2(b.x, lo.y), hi, rest, emit);
        slice(vec2(a.x, lo.y), vec2(b.x, a.y), rest, emit);
        slice(vec2(a.x, b.y), vec2(b.x, hi.y), rest, emit);
    }
    slice(min, max, &p.holes, &mut emit);
}

#[derive(Clone, Copy, PartialEq)]
pub enum Part {
    Tread,
    Cap,
    Guard,
    Post,
    Deck,
    Rail,
}

/// Each solid has a base centre and full dimensions. The thin floor surround
/// keeps shots from slipping between a flight and the adjacent slab.
pub fn parts(b: &SolvedBuilding, mut emit: impl FnMut(Part, [f32; 3], [f32; 3])) {
    use Part::*;
    let storey = b.style.story_height;
    if let Some(p) = &b.stair_plan {
        p.build(storey, &mut emit);
        return;
    }
    let count = levels(b) - 1;
    if count == 0 {
        return;
    }
    let top = count as f32 * storey;
    let steps = ((storey / 0.43).ceil() as usize).clamp(7, 11);
    let run = TURN - START;
    let tread = run / steps as f32;
    // A back and two cheeks keep the open sides from implying an entrance.
    // Terminate as a parapet around the well on the highest floor.
    for side in [-1., 1.] {
        emit(
            Guard,
            [side * (HALF + 0.03), FLOOR, 0.],
            [0.06, top + 0.94, 2. * END],
        );
        emit(
            Post,
            [side * (HALF + 0.03), top + 1., 0.],
            [0.08, 0.045, 2. * END],
        );
    }
    emit(
        Guard,
        [0., FLOOR, END + 0.025],
        [2. * HALF + 0.12, top + 0.94, 0.05],
    );
    emit(
        Post,
        [0., top + 1., END + 0.025],
        [2. * HALF + 0.14, 0.045, 0.065],
    );
    // The ends that have no corresponding flight are visibly closed.
    emit(
        Guard,
        // The closing panel stands 30 mm proud of the last riser, whose
        // front used to flicker through the plaster from the floor below.
        [-0.55, FLOOR, START + 0.025],
        [1.06, storey - FLOOR - 0.14, 0.11],
    );
    emit(Guard, [0.55, top, START + 0.04], [1.06, 0.94, 0.08]);
    emit(Post, [0.55, top + 0.94, START + 0.04], [1.08, 0.05, 0.095]);
    for fl in 0..count {
        let base = if fl == 0 { FLOOR } else { fl as f32 * storey };
        let floor = (fl + 1) as f32 * storey;
        let half = (floor - base) * 0.5;
        let rise = half / steps as f32;
        // Bury the three cut ends halfway into the guards. Ending at
        // the inner face draws zinc over slate at exactly the same depth.
        // Keep the full opening at the unguarded front of the next floor.
        let cheek = HALF + 0.03;
        let rear = END + 0.025;
        for side in [-1., 1.] {
            emit(
                Deck,
                [side * (1.5 + cheek) * 0.5, floor - 0.14, 0.],
                [1.5 - cheek, 0.14, 3.],
            );
        }
        for end in [START, rear] {
            let edge = end.signum() * 1.5;
            emit(
                Deck,
                [0., floor - 0.14, (edge + end) * 0.5],
                [2. * cheek, 0.14, (edge - end).abs()],
            );
        }
        emit(
            Tread,
            [0., base + half - 0.16, (END + TURN) * 0.5],
            [2. * HALF, 0.16, END - TURN],
        );
        for side in [1., -1.] {
            let y = if side > 0. { base } else { base + half };
            for i in 0..steps {
                let z = (TURN + START) * 0.5 + side * ((i as f32 + 0.5) * tread - run * 0.5);
                let high = y + (i + 1) as f32 * rise;
                emit(
                    Tread,
                    [side * 0.55, high - rise - 0.075, z],
                    [1.03, rise + 0.075, tread],
                );
                if i == 0 || i == steps / 2 || i == steps - 1 {
                    emit(Post, [side * 0.065, high, z], [0.045, 0.87, 0.045]);
                }
                // The mesh uses a continuous sloping handrail. Enclose it in
                // sections of at most 24 mm of rise for the ballistic solver.
                let pieces = (rise / 0.024).ceil() as usize;
                let dz = tread / pieces as f32;
                let dy = rise / pieces as f32;
                for j in 0..pieces {
                    let zz = z + side * ((j as f32 + 0.5) * dz - tread * 0.5);
                    emit(
                        Rail,
                        [side * 0.065, high - 0.5 * rise + 0.86 + j as f32 * dy, zz],
                        [0.045, 0.07 + dy, dz + 0.001],
                    );
                }
            }
        }
    }
}

pub fn handrails(b: &SolvedBuilding, mut emit: impl FnMut([f32; 3], [f32; 3])) {
    let story = b.style.story_height;
    if let Some(p) = &b.stair_plan {
        p.rails(story, emit);
        return;
    }
    let steps = ((story / 0.43).ceil() as usize).clamp(7, 11);
    for fl in 0..levels(b) - 1 {
        let base = if fl == 0 { FLOOR } else { fl as f32 * story };
        let half = ((fl + 1) as f32 * story - base) * 0.5;
        for side in [1., -1.] {
            let y = base + 0.86 + 0.5 * half / steps as f32 + if side > 0. { 0. } else { half };
            emit(
                [side * 0.065, y, if side > 0. { START } else { TURN }],
                [side * 0.065, y + half, if side > 0. { TURN } else { START }],
            );
        }
    }
}
