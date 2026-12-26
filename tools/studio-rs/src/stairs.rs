//! Walkable switchbacks. All coordinates are in the stair frame. Positive
//! local X is the climbing lane, positive Z points into the half landing.
use crate::{circulation, footprint::FLOOR, wfc_solver::SolvedBuilding};

pub const START: f32 = -1.18;
pub const TURN: f32 = 0.30;
pub const END: f32 = 1.18;
pub const HALF: f32 = 1.08;

pub fn levels(b: &SolvedBuilding) -> u32 {
    let at = circulation::stair_cell(b);
    b.cells
        .iter()
        .find(|c| Some((c.gx, c.gz)) == at)
        .map_or(1, |c| c.floors)
}

#[derive(Clone, Copy, PartialEq)]
pub enum Part {
    Tread,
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
