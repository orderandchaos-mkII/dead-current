//! A tenant's furniture, wall graphics and lighting share a single address.
//! Hero equipment is measured from the NW corner of the walkable podium.
use super::{instruments::*, *};
use crate::{footprint::FLOOR, mesh_builder::Vertex, rooms::Use, wfc_solver::SolvedBuilding};

pub(crate) fn palettes(verts: &mut [Vertex], b: &SolvedBuilding) {
    use crate::rooms::{Axes, Use::*};
    use glam::vec2;
    let Some(o) = b.occupant else { return };
    let code = o.door_code().as_bytes()[0];
    let transit = matches!(code, b'C' | b'D');
    let axis = Axes::new(b.bounds, b.street_dir);
    let is_wall = wall_faces(b);
    let bounds = b.world_bounds;
    let centre = vec2(bounds.cx, bounds.cz);
    let half = vec2(bounds.w, bounds.d) * 0.5;
    let skin = match code {
        b'B' if o.floors.len() > 1 => 114.,
        b'D' => 114.,
        b'F' => 115.,
        _ => 113.,
    };
    // Keep the existing weathering. Lime plaster on the steps,
    // blue aggregate at the concourse, warm ash in the heat works.
    let wash = match code {
        b'A' | b'E' => [0.968, 0.983, 1.048],
        b'B' | b'D' => [0.856, 0.964, 1.096],
        b'C' => [0.916, 0.919, 1.046],
        _ => [0.963, 0.902, 0.943],
    };
    // All three corners of a wall triangle must agree on the treatment,
    // including the reveal between a painted room and the street.
    for tri in verts.chunks_exact_mut(3) {
        let v = tri[0];
        if v.mat == 74. && v.layer == 1. && v.pos[1] < b.base_y + b.style.story_height
            && entries::fitted_lintel(o.door_code(), v.pos)
        {
            for v in tri {
                v.col = INK;
                v.mat = 3.;
            }
        } else if matches!(o.door_code(), "E05" | "E13")
            && v.mat == 74.
            && v.layer == 2.
            && v.pos[1] < b.base_y + b.style.story_height
        {
            // Keep neighbouring tenants' lighting distinct, even through the door.
            let darkroom = o.door_code() == "E13" && v.pos[0] < bounds.cx - 3.;
            let games = o.door_code() == "E05" && v.pos[2] > bounds.cz + 4.;
            if darkroom || games {
                for v in tri {
                    v.col = if games { [0.737, 0.09, 0.407] } else { [0.805, 0.146, 0.072] };
                }
            }
        } else if v.mat == 55. && v.norm[1] < -0.97 && matches!(code, b'B' | b'C' | b'D' | b'E') {
            for v in tri {
                v.mat = 128.;
                v.col = if o.door_code() == "D03" { [0.497, 0.532, 0.574] } else { [0.64, 0.654, 0.674] };
            }
        } else if is_wall(v) && v.norm[1].abs() < 0.025 {
            let normal = vec2(v.norm[0], v.norm[2]);
            let p = tri.iter().map(|q| vec2(q.pos[0], q.pos[2])).sum::<glam::Vec2>() / 3. - centre;
            let y = tri.iter().map(|q| q.pos[1]).sum::<f32>() / 3. - b.base_y;
            if p.dot(normal) > normal.abs().dot(half) - 0.164 || y < 0. {
                for v in tri {
                    v.mat = if code == b'D' && y > 5. { 113. } else { skin };
                    for (channel, scale) in v.col.iter_mut().zip(wash) {
                        *channel = (*channel * scale).min(1.);
                    }
                }
                continue;
            }
            let level = (y / b.style.story_height) as usize;
            let Some(floor) = o.floors.get(level) else { continue };
            let position = p + axis.centre + normal * 0.83;
            let area = floor.activity(axis, position);
            let seed = b.seed as usize + level * 7;
            let feature = normal.dot(if seed % 2 == 1 { axis.face } else { axis.side }) > 0.84;
            let plaster = [0.708, 0.674, 0.621];
            let slate = [0.423, 0.501, 0.586];
            let tile = [0.611, 0.69, 0.711];
            let (mat, dye) = match area {
                _ if level == 0 && o.door_code() == "E05" => (130., [0.248, 0.191, 0.379]),
                _ if level == 0 && o.door_code() == "E13" && position.x < axis.centre.x - 3. => {
                    (115., [0.227, 0.27, 0.299])
                }
                Kitchen | Clinic | Chemist | Lab | Fish | Cold | Laundry => (114., tile),
                Parlour | Bedsit | Reading | Bedroom if feature => {
                    (130., [plaster, [0.559, 0.404, 0.438], tile, [0.653, 0.531, 0.506]][seed % 4])
                }
                Parlour | Bedsit | Bedroom | Reading => (132., [plaster, [0.722, 0.673, 0.642], tile][seed % 3]),
                Tapes | Diner | Arcade | Bar if feature => (131., [0.471, 0.262, 0.264]),
                Tapes | Diner | Arcade | Bar => (132., if level == 0 { plaster } else { slate }),
                Office | Print | Records | Electronics | Reception | Radio | Exchange => {
                    (132., if feature { [0.361, 0.462, 0.552] } else { [0.657, 0.654, 0.591] })
                }
                Market | Stall => (114., [0.698, 0.713, 0.673]),
                Workshop | Garage | Boiler | Freight if feature => (115., slate),
                _ => (113., [0.486, 0.498, 0.479]),
            };
            for v in tri {
                v.mat = mat;
                v.col = dye;
            }
        } else if transit && (v.mat == 74. || v.mat == 77.) && v.col[0] > 0.92 && v.col[1] < 0.23 && v.col[2] > 0.39 {
            for v in tri {
                v.col = TUBE;
            }
        }
    }
}

pub(crate) fn placard(s: &mut MeshStream, f: Frame, o: &Occupant, room: Use, index: usize, key: u32) -> bool {
    if !o.id.starts_with("highcross_") || (key % 4 != 0 && index != 0) {
        return false;
    }
    use Use::*;
    let address = o.door_code();
    if index == 0 {
        let notice = match room {
            Diner => Some((139, 1.107, 0.773)),
            Kitchen if matches!(address, "E06" | "F18") => Some((139, 0.914, 0.639)),
            Market | Freight if address == "E21" => Some((138, 1.352, 0.944)),
            Tapes if address == "E10" => Some((131, 0.901, 0.901)),
            Reading if address == "E02" => Some((142, 0.779, 1.104)),
            Reception if matches!(address, "D06" | "E11" | "E18" | "F14") => Some((142, 0.828, 1.173)),
            Clinic if matches!(address, "B12" | "B01") => Some((143, 0.931, 0.611)),
            Office | Radio | Garage if matches!(address, "B08" | "D18" | "B09" | "F14" | "F10" | "F04") => {
                Some((143, 1.08, 0.711))
            }
            Print if address == "E13" => Some((135, 0.985, 0.788)),
            Workshop | Print if matches!(address, "C06" | "C13" | "D09" | "A11" | "F09") => Some((140, 1.156, 0.729)),
            Exchange | Sorting | Reception | Bar => Some((128, 0.539, 0.539)),
            _ => None,
        };
        if let Some((id, w, h)) = notice {
            plate(s, run(f, 0., if id == 128 { 1.964 } else { 1.701 - h * 0.5 }, 0.053, 0.), id, w, h, false);
            return true;
        }
    }
    let page = match room {
        Radio | Exchange | Electronics => {
            if key % 2 == 0 {
                24
            } else {
                28
            }
        }
        Lab | Chemist | Clinic => 26,
        Tapes | Arcade | Bar => 28,
        Kitchen | Diner | Market | Cold | Stall => 27,
        Records | Print | Office => {
            if key % 3 == 0 {
                29
            } else {
                31
            }
        }
        Freight | Sorting | Garage | Workshop | Store => 30,
        Laundry | Boiler => 25,
        Parlour | Bedroom | Bedsit | Reading => return false,
        _ => match o.door_code().as_bytes()[0] {
            b'A' => 29,
            b'B' => 26,
            b'C' => 31,
            b'D' => 24,
            b'E' => 27,
            _ => 25,
        },
    };
    let w = if key % 3 == 1 { 0.621 } else { 0.839 };
    plate(s, run(f, 0., 1.643 - w * 0.618, 0.052, 0.), page, w, w * 1.3958, false);
    true
}

fn control(s: &mut MeshStream, f: Frame, h: f32) {
    // The door from the avenue lines up with the live signal diagram.
    // Walk round the back to reach the independent fire escape and stairs.
    diagram(s, run(f, 18.14, 0., 13.32, -EAST), 19, h);
    for (x, z, yaw, id) in [
        (11.3, 12.29, -EAST - 0.113, 1),
        (11.3, 14.41, -EAST + 0.113, 0),
        (5.2, 7.45, EAST, 19),
        (5.2, 9.25, EAST, 1),
        (5.2, 19.1, EAST, 2),
    ] {
        desk(s, run(f, x, 0., z, yaw), id);
    }
    for i in 0..3 {
        let g = run(f, 26.54, 0., 17.41 + 3.12 * i as f32, -EAST);
        g.box3(s, 0., 0., 0., 1.97, 2.26, 0.873, STEEL, 115.);
        if s.recording() {
            continue;
        }
        for x in [-0.476, 0.476] {
            let k = run(g, x, 0., 0.45, 0.);
            grille(s, run(k, 0., 0.18, 0., 0.), 0.762, 0.544, 9);
            for j in 0..6 {
                let t = run(k, 0., 0.86 + 0.184 * j as f32, 0.044, 0.);
                t.box3(s, 0., 0., 0., 0.801, 0.162, 0.125, INK, 3.);
                t.box3(s, 0.183, 0.046, 0.068, 0.267, 0.062, 0.034, CHALK, 0.);
                t.box3(s, -0.264, 0.053, 0.07, 0.067, 0.041, 0.035, if j % 3 == 0 { AMBER } else { TUBE }, 74.125);
            }
        }
    }
    if s.recording() {
        return;
    }
    for x in [7.84, 12.81] {
        let g = run(f, x, h - 0.692, 13.32, EAST);
        g.box3(s, 0., 0.121, 0., 6.377, 0.207, 0.562, STEEL, 115.);
        for u in [-2.63, 2.63] {
            g.box3(s, u, 0.296, 0., 0.09, 0.429, 0.09, INK, 3.);
        }
        for u in [-1.5, 1.5] {
            batten(s, run(g, u, 0., 0., 0.), 2.862, if x < 10. { AMBER } else { ICE })
        }
    }
    plate(s, run(f, 21.176, 1.052, 13.42, EAST), 2, 1.235, 1.677, false);
    plate(s, run(f, 22.54, 1.41, 0.357, 0.), 37, 1.4, 0.679, false);
}

pub(super) fn build(s: &mut MeshStream, solved: &SolvedScene) {
    for b in &solved.buildings {
        let Some(o) = b.occupant else { continue };
        let frame = Frame::new(b.world_bounds.cx, b.base_y, b.world_bounds.cz, b.xform.angle, 1.);
        let f = run(frame, -b.bounds.w * 0.5, FLOOR, -b.bounds.d * 0.5, 0.);
        joinery::furnish(s, b, f, o);
        if o.door_code() == "E05" {
            high_street::score_rail(s, run(f, 10.5, 0., 23.619, SOUTH));
        }
        lodgings::rooms(s, b, o);
        equipment(s, b, f);
    }
}

// The atlas uses the same equipment hulls as the collision pass. Its
// coordinate system starts at the NW corner of the unrotated parcel.
pub(crate) fn equipment(s: &mut MeshStream, b: &SolvedBuilding, f: Frame) {
    let Some(o) = b.occupant else { return };
    let h = b.style.story_height - FLOOR;
    match o.door_code() {
        "A01" => domestic::estate(s, f),
        "A03" => domestic::maisonette(s, f, b.style.story_height),
        "B01" => care::ward(s, f),
        "C01" => control(s, f, h),
        "C03" => trade::records(s, f, h),
        "D01" => trade::mail(s, f, h),
        "D03" => transit::concourse(s, f, h),
        "D12" => transit::calls(s, f),
        "E01" => trade::market(s, f, h),
        "F01" => trade::boilers(s, f, h),
        "F17" => domestic::south_flat(s, f, b.style.story_height),
        _ => {}
    }
}

pub(crate) fn plant(b: &SolvedBuilding, level: u32) -> impl Iterator<Item = [f32; 5]> {
    let floor = level as f32 * b.style.story_height;
    let blocks = MeshStream::hulls(|s| equipment(s, b, Frame::new(0., FLOOR, 0., 0., 1.)));
    blocks.into_iter().filter_map(move |q| {
        let [x, y, z] = q.base;
        let [w, h, d] = q.size;
        (y < floor + 1.88 && y + h > floor + 0.07).then_some([x, z, w, d, q.yaw])
    })
}
