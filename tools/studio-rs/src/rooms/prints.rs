//! Paper and advertising. Print IDs index the original designs in
//! tools/interior-prints.cjs. These are opaque, unlit art on the interior
//! wall only. A glass opening can never become an invisible picture rail.
use super::{windows::Bay, Use};
use crate::{
    catalogue::{palette::*, tint},
    mesh_builder::{Frame, MeshStream},
};

const PAPER: [f32; 3] = [0.89, 0.836, 0.696];
const BORDER: [f32; 3] = [0.208, 0.122, 0.126];

fn library(room: Use) -> &'static [u8] {
    use Use::*;
    match room {
        Bedroom => &[6, 7, 34, 33, 4, 35, 5],
        Parlour => &[32, 33, 5, 4, 6, 7, 0, 3, 34, 35],
        Bedsit => &[7, 34, 9, 2, 4, 6, 37, 35],
        Kitchen => &[33, 6, 35, 5, 4, 7],
        Chapel => &[4, 7, 20, 22],
        Diner | Bar => &[44, 13, 14, 12, 15, 1, 5],
        Market | Stall => &[46, 12, 15, 13, 14, 44, 43],
        Reception => &[20, 21, 25, 2, 22, 27, 3],
        Tapes | Arcade => &[8, 9, 10, 11, 47, 37, 39, 15],
        Electronics => &[36, 37, 39, 38, 26, 24],
        Chemist => &[31, 30, 27, 29, 28],
        Clinic | Lab => &[28, 29, 30, 31, 24, 26],
        Boiler | Garage | Workshop => &[16, 17, 19, 26, 27, 18, 24],
        Fish | Nets | Cold => &[40, 41, 42, 43, 18, 27, 1, 5],
        Freight | Mill | Store => &[26, 27, 16, 18, 17, 24, 20],
        Laundry => &[45, 15, 13, 25, 24, 6],
        Reading => &[4, 5, 7, 8, 0, 2, 3, 20],
        Shelter => &[22, 30, 24, 5, 21],
        Radio | Exchange => &[23, 21, 37, 39, 24, 25],
        Sorting | Print => &[23, 26, 27, 24, 2, 36],
        Office | Records => &[24, 27, 36, 38, 20, 23, 4, 0],
    }
}
fn print(s: &mut MeshStream, f: Frame, x: f32, cy: f32, z: f32, w: f32, h: f32, id: u8) {
    let start = s.verts.len();
    f.decal(s, x, cy - h * 0.5, z, w, h, [1.; 3], 109.);
    // Preserve the four corners through winding, batching and packing.
    for (v, corner) in s.verts[start..].iter_mut().zip([0, 1, 3, 3, 2, 0]) {
        v.mat += ((id * 4 + corner) as f32) / 1024.;
    }
}
fn frame(s: &mut MeshStream, f: Frame, id: u8, x: f32, y: f32, w: f32, h: f32) {
    let rim = if (4..=7).contains(&id) || (32..=35).contains(&id) {
        BORDER
    } else {
        TAR
    };
    f.box3(
        s,
        x,
        y - h * 0.5 - 0.054,
        0.033,
        w + 0.108,
        h + 0.108,
        0.047,
        rim,
        57.,
    );
    f.label(
        s,
        x,
        y - h * 0.5 - 0.023,
        0.061,
        w + 0.046,
        h + 0.046,
        PAPER,
    );
    print(s, f, x, y, 0.067, w, h, id);
}
fn noticeboard(s: &mut MeshStream, f: Frame, id: u8, k: u32) {
    f.box3(s, 0., 1.224, 0.037, 1.728, 1.075, 0.066, WOOD, 57.);
    f.label(s, 0., 1.266, 0.074, 1.647, 0.988, [0.455, 0.279, 0.189]);
    print(s, f, -0.364, 1.733, 0.083, 0.771, 0.849, id);
    let pinned = |s: &mut MeshStream, x, y, w, h, z, tone| {
        f.label(s, x, y, z, w, h, tone);
        f.dial(s, x + 0.015, y + h - 0.03, z + 0.006, 0.014, DINER_RED, 6);
        for i in 0..4 {
            f.label(
                s,
                x - 0.024,
                y + 0.052 + 0.043 * i as f32,
                z + 0.005,
                w * 0.65,
                0.011,
                IRON,
            );
        }
    };
    pinned(s, 0.347, 1.634, 0.412, 0.52, 0.083, PAPER);
    pinned(
        s,
        0.57,
        1.36,
        0.305,
        0.369,
        0.094,
        if k % 2 == 0 {
            CREAM
        } else {
            [0.663, 0.806, 0.71]
        },
    );
    f.label(s, 0.178, 1.437, 0.094, 0.24, 0.203, GOLD);
    for i in 0..7 {
        f.label(
            s,
            0.075 + i as f32 * 0.035,
            1.392,
            0.097,
            0.029,
            0.06,
            CREAM,
        );
    }
    for x in [-0.677, -0.044] {
        f.dial(s, x, 2.121, 0.092, 0.021, OXIDE, 7);
    }
    f.box3(s, 0., 1.196, 0.072, 1.732, 0.044, 0.126, BORDER, 57.);
}
pub fn display(s: &mut MeshStream, f: Frame, w: Bay, index: usize, key: u32) {
    let prints = library(w.room);
    let id = prints[(key as usize + index) % prints.len()];
    let other = prints[(key as usize + index + 1) % prints.len()];
    let j = (w.seed % 11) as f32 * 0.023 - 0.115;
    match id {
        20..=27 if w.seed % 3 != 0 => noticeboard(s, f, id, w.seed),
        32..=35 => {
            frame(s, f, id, -0.241, 1.77 + j, 0.57, 0.67);
            frame(s, f, 32 + (id - 31) % 4, 0.34, 1.848 + j, 0.342, 0.37);
            frame(s, f, 32 + (id - 30) % 4, 0.34, 1.384 + j, 0.257, 0.255);
        }
        28 | 29 => {
            f.box3(s, 0., 1.375, 0.049, 1.199, 0.789, 0.096, SLATE, 3.);
            for side in [-1., 1.] {
                print(
                    s,
                    f,
                    side * 0.277,
                    1.766,
                    0.1,
                    0.524,
                    0.694,
                    if side < 0. { 28 } else { 29 },
                );
            }
            f.decal(s, 0., 2.085, 0.104, 1.079, 0.016, [0.56, 0.95, 0.89], 74.);
        }
        4..=7 | 0..=3 if w.room.home() || w.room == Use::Reading => {
            let width = if (4..=7).contains(&id) { 0.957 } else { 1.468 };
            frame(s, f, id, j, 1.803 + j, width, 0.981);
            f.box3(s, j, 2.346 + j, 0.104, 0.48, 0.042, 0.185, OCHRE, 3.);
            f.box3(s, j, 2.335 + j, 0.183, 0.382, 0.026, 0.032, CREAM, 13.);
        }
        16..=19 | 30..=31 => {
            let size = if id <= 19 { 0.601 } else { 0.753 };
            f.box3(
                s,
                j,
                1.75 - size * 0.5,
                0.024,
                size + 0.033,
                size + 0.033,
                0.044,
                IRON,
                3.,
            );
            print(s, f, j, 1.77, 0.052, size, size, id);
            if id < 20 {
                f.box3(s, 0.529, 1.411, 0.061, 0.281, 0.515, 0.121, SLATE, 3.);
                for i in 0..3 {
                    f.label(s, 0.53, 1.831 - 0.041 * i as f32, 0.126, 0.16, 0.019, INK);
                }
                f.dial(s, 0.53, 1.586, 0.126, 0.086, OXIDE, 9);
                f.dial(s, 0.53, 1.615, 0.13, 0.049, DINER_RED, 8);
                f.box3(s, 0.53, 0.229, 0.039, 0.046, 1.19, 0.041, IRON, 3.);
            }
        }
        44..=47 => {
            frame(s, f, id, j, 1.871, 0.954, 1.117);
            f.box3(s, j, 2.48, 0.115, 1.06, 0.091, 0.203, TAR, 3.);
            f.box3(
                s,
                j,
                2.454,
                0.165,
                0.993,
                0.038,
                0.08,
                [0.96, 0.8, 0.53],
                74.,
            );
        }
        _ => {
            // Tape a movie one-sheet to plaster or pair a sales poster
            // with a smaller item in the same shop's range.
            let pair = w.seed % 3 == 0
                && matches!(
                    w.room,
                    Use::Arcade | Use::Tapes | Use::Market | Use::Electronics
                );
            let x = if pair { -0.401 } else { j };
            let width = if pair { 0.811 } else { 0.956 };
            f.label(
                s,
                x,
                1.139 + j,
                0.018,
                width + 0.032,
                1.299,
                tint(PAPER, 0.79),
            );
            print(s, f, x, 1.79 + j, 0.024, width, 1.261, id);
            for k in [-1., 1.] {
                f.stroke(
                    s,
                    [x + k * (width * 0.5 - 0.126), 2.473 + j],
                    [x + k * (width * 0.5 + 0.06), 2.31 + j],
                    0.031,
                    0.048,
                    CHALK,
                    13.,
                );
            }
            if pair {
                print(s, f, 0.421, 1.818 + j, 0.023, 0.731, 1.09, other);
            }
        }
    }
}
