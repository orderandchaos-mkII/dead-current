//! The city buys the same room kits for the hotels and the low-rent flats
//! used by the night staff. Keep the detail on the party walls. The view
//! through a real outside window must stay clear, even on the top floor.
use super::*;
use crate::{footprint::Rect, wfc_solver::SolvedBuilding};
use glam::vec2;

pub(super) fn rooms(s: &mut MeshStream, b: &SolvedBuilding, o: &Occupant) {
    if b.spec.id != "hotel" {
        return;
    }
    let (panelling, cloth) = match o.door_code() {
        "B03" => ([0.438, 0.292, 0.196], [0.263, 0.465, 0.471]),
        "B10" => ([0.247, 0.324, 0.306], [0.536, 0.403, 0.271]),
        "E11" => ([0.341, 0.179, 0.13], [0.614, 0.237, 0.137]),
        "E18" => ([0.234, 0.319, 0.372], [0.681, 0.516, 0.264]),
        "F14" => ([0.327, 0.181, 0.136], [0.381, 0.253, 0.46]),
        _ => ([0.292, 0.185, 0.131], [0.518, 0.207, 0.126]),
    };
    for (index, bay) in b.upstairs.iter().enumerate() {
        let Some(a) = bay.fixture else {
            continue;
        };
        let f = Frame::new(bay.point.x, b.base_y + bay.floor, bay.point.y, bay.yaw, 1.);
        if a.id == "linen-bed" {
            // The head is the short west end in the linen-bed model.
            // This thick upholstered panel belongs to the bed itself.
            let h = run(f, -1.024, 0., 0., EAST);
            h.box3(s, 0., 0.817, 0., 1.202, 0.562, 0.114, panelling, 131.);
            if s.recording() {
                continue;
            }
            for x in [-0.375, 0., 0.375] {
                h.box3(s, x, 0.86, 0.072, 0.369, 0.466, 0.076, cloth, 133.);
                h.box3(s, x, 1.081, 0.106, 0.017, 0.019, 0.018, panelling, 3.);
            }
            h.box3(s, 0., 1.384, 0., 1.204, 0.046, 0.14, panelling, 131.);
            let side = if index % 2 == 0 { 1. } else { -1. };
            h.box3(s, side * 0.443, 1.425, 0., 0.056, 0.187, 0.074, STEEL, 3.);
            h.box3(s, side * 0.443, 1.572, 0.092, 0.211, 0.101, 0.256, panelling, 3.);
            h.box3(s, side * 0.443, 1.556, 0.169, 0.182, 0.034, 0.094, AMBER, 74.125);
        }
        if s.recording() || a.id != "partition" || a.size.bounds[0] < 4.91 {
            continue;
        }
        let [width, height, d] = a.size.bounds;
        let r = a.rect;
        for side in [1., -1.] {
            // Hang a single view for each room, with timber picture rail
            // above it. Reject positions behind tall wardrobes or at a T.
            let n = r.front * side;
            let back = run(f, 0., 0., side * d * 0.5, if side == 1. { 0. } else { SOUTH });
            let shade = if side == 1. { cloth.map(|v| v * 0.65 + 0.121) } else { tint(panelling, 1.58) };
            let h = height.min(2.546);
            back.box3(s, 0., 0.971, 0.009, width - 0.019, h - 0.971, 0.014, tint(shade, 1.341), 130.);
            back.box3(s, 0., h - 0.052, 0.022, width - 0.029, 0.068, 0.049, panelling, 131.);
            let clear = |&offset: &f32| {
                let c = r.c + n * (0.352 + d * 0.5) + r.side * (offset * side);
                let area = Rect::aligned(c, n, vec2(1.039, 0.321));
                !b.upstairs.iter().any(|q| {
                    q.level == bay.level
                        && q.fixture.is_some_and(|v| v.size.bounds[1] > 1.119 && v.rect.overlaps(area, 0.))
                })
            };
            let Some(x) = [0., -0.169, 0.169, -0.279, 0.279].map(|t| t * width).into_iter().find(clear) else {
                continue;
            };
            let g = run(back, x, 1.286, 0.027, 0.);
            g.box3(s, 0., -0.089, 0., 1.876, 1.024, 0.037, panelling, 131.);
            g.box3(s, 0., -0.047, 0.02, 1.792, 0.933, 0.013, CHALK, 0.);
            print(
                s,
                g,
                if (index + bay.level as usize) % 2 == 0 { 129 } else { 130 },
                0.,
                0.,
                0.041,
                1.686,
                0.843,
                false,
            );
        }
    }
}
