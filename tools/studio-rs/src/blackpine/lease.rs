//! Leases along the industrial roads. Public doors have a works address,
//! truck bays share a shelter, and the civil and military optics shops each
//! have their own painted sign. No business name emits light.
use super::*;
use crate::{
    mesh_builder::Vertex,
    rooms::{Axes, Use},
    wfc_solver::{local_to_world_xf, ExtEdge, SolvedBuilding},
};
use glam::vec2;

fn strip(id: &str) -> u8 {
    id.as_bytes()[0] - b'A'
}
fn liveries(id: u8) -> (Colour, Colour) {
    match id {
        0 => (GREEN, [0.517, 0.477, 0.372]),
        1 => (OXIDE, [0.459, 0.232, 0.211]),
        2 => (BLUE, [0.371, 0.451, 0.523]),
        3 => (BLUE, [0.479, 0.512, 0.541]),
        4 => (OLIVE, [0.339, 0.389, 0.304]),
        5 => (COACH, [0.687, 0.728, 0.749]),
        6 => ([0.411, 0.211, 0.277], [0.594, 0.482, 0.443]),
        _ => (RUST, [0.316, 0.358, 0.357]),
    }
}

// Keep an entire wall triangle on one finish, even at a junction
// between two different departments. The normal points into the room.
pub(crate) fn palettes(verts: &mut [Vertex], b: &SolvedBuilding) {
    use Use::*;
    let Some(o) = b.occupant else { return };
    let id = o.door_code();
    let district = strip(id);
    let is_wall = wall_faces(b);
    let (dye, stone) = liveries(district);
    let axis = Axes::new(b.bounds, b.street_dir);
    let r = b.world_bounds;
    let half = vec2(r.w, r.d) * 0.5;
    let centre = vec2(r.cx, r.cz);
    let outer = match district {
        0 | 2 if b.spec.industrial => FLUTE,
        0 | 1 => BRICK,
        4 if b.spec.industrial => PANEL,
        5 => 114.,
        6 if id != "G04" => BRICK,
        _ => CAST,
    };
    for tri in verts.chunks_exact_mut(3) {
        let v = tri[0];
        if v.mat == 74. && v.layer == 2. && v.col[0] > 0.88 && v.col[1] < 0.38 {
            let lamp = match district {
                0 | 6 => HOT,
                1 => FLAME,
                4 | 7 => [0.778, 0.967, 0.711],
                _ => ICE,
            };
            for q in tri {
                q.col = lamp
            }
            continue;
        }
        if v.mat == 55. && v.norm[1] < -0.98 && district != 6 {
            for q in tri {
                q.mat = if b.spec.industrial { FLUTE } else { 128. };
                q.col = [0.526, 0.568, 0.591]
            }
            continue;
        }
        if !is_wall(v) || v.norm[1].abs() > 0.045 {
            continue;
        }
        let n = vec2(v.norm[0], v.norm[2]);
        let p = tri
            .iter()
            .map(|q| vec2(q.pos[0], q.pos[2]))
            .sum::<glam::Vec2>()
            / 3.
            - centre;
        let y = tri.iter().map(|q| q.pos[1]).sum::<f32>() / 3. - b.base_y;
        let level = (y / b.style.story_height) as usize;
        let Some(floor) = o.floors.get(level) else {
            continue;
        };
        let seed = b.seed as usize + level;
        let feature = n.dot(if seed % 2 == 0 { axis.face } else { axis.side }) > 0.91;
        let (mat, paint) = if p.dot(n) > n.abs().dot(half) - 0.158 || y < 0. {
            let cladding = if level > 0 && b.spec.industrial && district != 5 {
                FLUTE
            } else {
                outer
            };
            // The weathered red lower courses survive below a newer
            // lightweight addition or a cold-rolled panel enclosure.
            let variation = [0.927, 1., 1.078, 0.886][seed % 4];
            (cladding, tint(stone, variation))
        } else {
            let use_ = floor.activity(axis, p + axis.centre + n * 0.806);
            let warm = [0.717, 0.654, 0.593];
            let chalk = [0.661, 0.698, 0.706];
            let mint = [0.367, 0.526, 0.511];
            match use_ {
                Clinic | Lab | Chemist | Cold | Kitchen | Laundry => {
                    (114., if feature { mint } else { chalk })
                }
                Workshop | Garage | Mill | Freight if feature => (FLUTE, tint(stone, 1.18)),
                Garage | Boiler | Sorting | Workshop | Mill if matches!(district, 0 | 1 | 3) => {
                    (BRICK, [0.529, 0.302, 0.251])
                }
                Radio | Electronics | Exchange if feature => (PANEL, tint(stone, 0.769)),
                Office | Print | Reading | Reception | Records | Radio | Electronics | Exchange => {
                    (
                        132.,
                        if feature {
                            mint
                        } else {
                            [warm, chalk, [0.605, 0.618, 0.557]][seed % 3]
                        },
                    )
                }
                Bar | Parlour | Diner | Bedroom | Bedsit if feature => (
                    if district == 7 { PANEL } else { PINE },
                    if district == 7 {
                        stone
                    } else {
                        [0.488, 0.327, 0.23]
                    },
                ),
                Bar | Parlour | Diner | Bedroom | Bedsit => (
                    if district == 7 { 132. } else { 130. },
                    [warm, chalk, [0.691, 0.537, 0.451]][seed % 3],
                ),
                Market | Stall | Store if feature => (114., [0.683, 0.603, 0.461]),
                _ => (
                    CAST,
                    if feature {
                        tint(dye, 1.32)
                    } else {
                        [0.551, 0.571, 0.552]
                    },
                ),
            }
        };
        for q in tri {
            q.mat = mat;
            q.col = paint;
        }
    }
}

// A circular comes from the shop that needs it. Keep personal rooms
// and their existing family, record sleeve and landscape prints.
pub(crate) fn placard(
    s: &mut MeshStream,
    f: Frame,
    o: &Occupant,
    room: Use,
    j: usize,
    key: u32,
) -> bool {
    if !o.id.starts_with("blackpine_") || j > 1 || (j == 1 && key % 5 != 0) {
        return false;
    }
    use Use::*;
    if matches!(
        room,
        Reading | Parlour | Bedroom | Bedsit | Chapel | Clinic | Kitchen | Chemist | Tapes | Bar
    ) {
        return false;
    }
    let name = o.door_code();
    let area = strip(name);
    let page = match (area, room) {
        (0, Workshop | Mill | Garage | Freight | Sorting) => 66,
        (1, Workshop | Garage) => 65,
        (1, Mill | Freight | Sorting) | (3, Store | Freight) | (4, Freight) => 67,
        (2 | 4, Workshop | Garage | Mill) => 65,
        (3, Radio | Sorting | Office | Exchange) => 70,
        (5, Lab | Electronics | Workshop | Store) => 68,
        (5, Radio | Shelter) => 71,
        (6 | 7, Laundry) => 72,
        (7, Reception | Sorting | Radio | Office | Shelter) => 69,
        (_, Diner) => 86,
        (
            _,
            Office | Reception | Store | Garage | Workshop | Sorting | Freight | Shelter | Boiler,
        ) => 73 + area,
        _ => return false,
    };
    let (w, h) = if page >= 73 {
        (1.013, 0.507)
    } else {
        (0.707, 1.086)
    };
    plaque(s, offset(f, 0., 1.692 - h * 0.5, 0.068, 0.), page, w, false);
    true
}

struct Porch {
    f: Frame,
    width: f32,
    depth: f32,
    yaw: f32,
    height: f32,
    roller: bool,
    main: bool,
    loading: bool,
}

fn door_frame(b: &SolvedBuilding, e: &ExtEdge) -> (Frame, f32) {
    let [x, z] = local_to_world_xf(&b.xform, e.wx, e.wz);
    let yaw = b.xform.angle + (e.dir.dx as f32).atan2(e.dir.dz as f32);
    (Frame::new(x, b.base_y, z, yaw, 1.), yaw)
}

// An entrance to a yard reads from either side of the road. Give the
// shared loading apron a single lintel and a single number. Short rear
// entries have only a weather hood so a door cannot be mistaken for a bay.
fn porches(b: &SolvedBuilding) -> Vec<Porch> {
    let Some(o) = b.occupant else { return vec![] };
    let key = o.door_code();
    let grand = key.ends_with("01") || matches!(key, "G04" | "H02" | "B05" | "F03" | "A05" | "D05");
    let mut porches = vec![];
    for dir in crate::wfc_solver::DIRS {
        let access = |e: &&ExtEdge| {
            e.dir.name == dir.name && (e.has_door || e.module == "roller_shutter" || e.has_stairs)
        };
        let side = |e: &ExtEdge| e.wx * dir.dz as f32 - e.wz * dir.dx as f32;
        let mut list: Vec<_> = b.edges.iter().filter(access).collect();
        if list.is_empty() {
            continue;
        }
        list.sort_by(|a, b| side(a).total_cmp(&side(b)));
        let main =
            dir.name == b.street_dir.name || list.iter().any(|e| e.module == "roller_shutter");
        let left = list[0];
        let right = list.last().unwrap();
        let span = side(right) - side(left);
        let roller = list.iter().any(|e| e.module == "roller_shutter");
        let loading = span > 2.9;
        let (start, yaw) = door_frame(b, left);
        let large = main && grand;
        let depth = match (loading, large, main) {
            (true, true, _) => 2.943,
            (true, _, _) => 2.109,
            (false, true, _) => 2.337,
            (_, _, true) => 1.628,
            _ => 1.291,
        };
        let height = if roller {
            3.239
        } else {
            (crate::footprint::door_height(b, left) + 0.363).max(2.746)
        };
        porches.push(Porch {
            f: offset(start, span * 0.5, 0., 0., 0.),
            width: span + if large && !loading { 4.97 } else { 2.934 },
            depth,
            height,
            roller,
            main,
            loading,
            yaw,
        });
    }
    porches
}

pub(crate) fn shelters(solved: &SolvedScene) -> impl Iterator<Item = [f32; 5]> + '_ {
    solved.buildings.iter().flat_map(porches).map(|p| {
        let [x, _, z] = p.f.pt(0., 0., p.depth * 0.5);
        [x, z, p.width, p.depth, p.yaw]
    })
}

fn canopy(s: &mut MeshStream, p: Porch, id: &str, i: usize) {
    let Porch {
        f,
        width: w,
        depth: d,
        height: y,
        loading,
        main,
        roller,
        ..
    } = p;
    let fascia = if main {
        SECTORS[strip(id) as usize]
    } else {
        IRON
    };
    f.box3(s, 0., y, d * 0.497, w, 0.185, d, BLUED, FLUTE);
    f.box3(s, 0., y - 0.082, d, w + 0.031, 0.408, 0.187, fascia, STEEL);
    if s.recording() {
        return;
    }
    let size = if w > 6. {
        3.442
    } else {
        (w - 0.296).min(2.983)
    };
    let zero = if loading {
        -w * 0.5 + size * 0.5 + 0.179
    } else {
        0.
    };
    address(s, offset(f, zero, y - 0.013, d + 0.119, 0.), i, size);
    let hood = if matches!(strip(id), 0 | 1 | 6) {
        HOT
    } else {
        ICE
    };
    if main {
        // A small tube lights the pavement under the awning. The
        // signboard itself is ink on painted steel, including at night.
        f.box3(
            s,
            zero,
            y - 0.127,
            d - 0.489,
            1.551,
            0.118,
            0.219,
            INK,
            PANEL,
        );
        f.box3(
            s,
            zero,
            y - 0.149,
            d - 0.489,
            1.423,
            0.076,
            0.161,
            hood,
            LAMP,
        );
    }
    for side in [-1., 1.] {
        let x = (w * 0.5 - 0.167) * side;
        f.box3(s, x, y - 0.124, d * 0.499, 0.122, 0.154, d, INK, STEEL);
        f.box3(s, x, y + 0.107, d * 0.499, 0.124, 0.225, d, fascia, STEEL);
        if d > 1.45 {
            rod(
                s,
                f,
                [x, y + 0.741, 0.019],
                [x, y + 0.163, d * 0.861],
                0.041,
                5,
                ALLOY,
                STEEL,
            );
            f.box3(s, x, y + 0.587, 0.074, 0.134, 0.236, 0.087, IRON, STEEL);
        }
    }
    if loading {
        stripe(
            s,
            offset(f, w * 0.5 - 0.819, y + 0.018, d + 0.106, 0.),
            1.377,
            0.247,
        );
        let count = (w / 2.7) as i32;
        for n in 1..count {
            let x = w * (n as f32 / count as f32 - 0.5);
            f.box3(s, x, y - 0.084, d * 0.5, 0.083, 0.123, d, IRON, STEEL)
        }
    }
    if roller && loading {
        let special = match id {
            "C01" => 81,
            "F01" => 82,
            _ => 73 + strip(id),
        };
        let width = if matches!(special, 81 | 82) {
            3.096
        } else {
            2.071
        };
        let x = if w > 10. { 0.694 } else { 1.16 };
        for side in [-0.395, 0.395] {
            f.box3(
                s,
                x + side * width,
                y + 0.141,
                d - 0.885,
                0.119,
                width * 0.5 + 0.237,
                0.149,
                INK,
                STEEL,
            )
        }
        plaque(
            s,
            offset(f, x, y + 0.343, d - 0.771, 0.),
            special,
            width,
            false,
        );
    }
}

fn relay(s: &mut MeshStream, f: Frame, h: f32) {
    f.box3(s, 0., 0., 0., 1.526, 1.643, 1.421, BLUED, PANEL);
    let anchors = [[-0.533, -0.278], [0.533, -0.278], [0., 0.627]];
    for (n, &[x, z]) in anchors.iter().enumerate() {
        let [u, v] = anchors[(n + 1) % 3];
        f.box3(s, x, 1.4, z, 0.094, h - 1.4, 0.094, IRON, STEEL);
        let steps = (h / 1.389) as i32;
        for j in 0..steps {
            let y = 1.526 + (h - 1.526) * j as f32 / steps as f32;
            let top = y + (h - 1.526) / steps as f32;
            let (a, b) = if j % 2 == 1 { (y, top) } else { (top, y) };
            rod(
                s,
                f,
                [x, a, z],
                [u, b, v],
                0.037,
                4,
                if j % 4 >= 2 { OXIDE } else { ALLOY },
                STEEL,
            );
        }
    }
    for i in 0..3 {
        let y = h - 0.431 - 0.652 * i as f32;
        f.box3(s, 0., y, 0., 1.871, 0.115, 0.168, INK, STEEL);
        f.box3(s, 0.913, y - 0.21, 0., 0.18, 0.54, 0.271, ALLOY, STEEL);
    }
    for m in [-1., 1.] {
        rod(
            s,
            f,
            [0., h * 0.647, 0.],
            [m * 3.886, 0.249, 0.187],
            0.022,
            4,
            IRON,
            STEEL,
        );
    }
    f.box3(s, 0., h - 0.414, 0., 0.131, 2.119, 0.131, ALLOY, STEEL);
    f.box3(s, 0., h + 1.603, 0., 0.167, 0.222, 0.167, SIGNAL, LAMP);
}

fn roof(s: &mut MeshStream, b: &SolvedBuilding, id: &str, paint: Colour) {
    let r = b.world_bounds;
    let eave = b.base_y + b.style.max_floors as f32 * b.style.story_height;
    let f = Frame::new(r.cx, eave + 0.206, r.cz, b.xform.angle, 1.);
    let w = b.bounds.w;
    let d = b.bounds.d;
    if matches!(
        id,
        "A05" | "B01" | "B12" | "D01" | "E03" | "F01" | "G09" | "H07" | "H10"
    ) {
        let height = match id {
            "H10" => 18.92,
            "D01" | "H07" => 12.4,
            _ => 6.917,
        };
        relay(s, offset(f, -w * 0.188, 0., -d * 0.31, 0.), height);
    }
    if b.spec.industrial || matches!(id, "B05" | "F05" | "H01" | "H02" | "G01" | "G04") {
        // A long vent box on the plant side and a shorter glazed stair
        // head over the dormitories. Everything sits behind the parapet.
        let span = if b.spec.industrial {
            w * 0.604
        } else {
            w * 0.289
        };
        let h = if b.spec.industrial { 1.701 } else { 2.536 };
        let g = offset(f, w * 0.119, 0., d * 0.297, 0.);
        g.box3(
            s,
            0.,
            0.,
            0.,
            span,
            h,
            2.682,
            if b.spec.industrial { BLUED } else { CEMENT },
            FLUTE,
        );
        g.box3(s, 0., h, 0., span + 0.458, 0.274, 3.209, IRON, STEEL);
        g.box3(
            s,
            0.,
            h + 0.064,
            1.63,
            span + 0.406,
            0.17,
            0.095,
            paint,
            STEEL,
        );
        if b.spec.industrial {
            for i in 0..4 {
                g.box3(
                    s,
                    0.,
                    0.6 + i as f32 * 0.228,
                    1.39,
                    span - 0.723,
                    0.127,
                    0.16,
                    IRON,
                    STEEL,
                );
            }
        } else {
            for i in [-1., 0., 1.] {
                let on = id == "G04" && i == 0.;
                g.box3(
                    s,
                    span * 0.284 * i,
                    1.128,
                    1.382,
                    span * 0.215,
                    1.09,
                    0.13,
                    if on { HOT } else { BLUED },
                    if on { 89. } else { WIRED },
                );
            }
        }
    }
    if b.spec.industrial && strip(id) != 5 {
        let n = if strip(id) == 1 { 3 } else { 1 + (b.seed % 2) };
        for k in 0..n {
            let x = w * 0.361 - k as f32 * 1.393;
            let z = -d * 0.321;
            let h = if strip(id) == 1 { 4.67 } else { 2.21 } + 0.261 * (b.seed % 5) as f32;
            drum(s, f, x, 0., z, 0.411, h, IRON, STEEL);
            drum(s, f, x, h - 0.873, z, 0.431, 0.338, paint, STEEL);
            drum(s, f, x, h - 0.202, z, 0.505, 0.273, INK, STEEL);
        }
    }
}

pub(super) fn street(s: &mut MeshStream, world: &SolvedScene) {
    for b in &world.buildings {
        let Some(o) = b.occupant else { continue };
        let key = o.door_code();
        let index = tenants::BOOK
            .iter()
            .position(|u| u.tenant.id == o.id)
            .expect("numbered lease");
        let area = strip(key);
        let (paint, _) = liveries(area);
        for p in porches(b) {
            canopy(s, p, key, index)
        }
        if s.recording() {
            continue;
        }
        roof(s, b, key, paint);
        let high = b.style.story_height * b.style.max_floors as f32;
        let plated = area == 4 || area == 7;
        for e in &b.edges {
            let (f, _) = door_frame(b, e);
            if e.has_door || e.module == "roller_shutter" {
                // Anodised door returns stand just proud of the existing
                // casing. Keep the actual width, leaf and jamb unchanged.
                let side = if e.has_door {
                    e.door_width * 0.5 + 0.165
                } else {
                    1.337
                };
                for k in [-1., 1.] {
                    f.box3(s, k * side, 0.087, 0.147, 0.108, 2.307, 0.074, paint, STEEL);
                    for y in [0.474, 0.721] {
                        f.box3(
                            s,
                            k * side,
                            y,
                            0.187,
                            0.095,
                            0.118,
                            0.021,
                            if plated { SAND } else { CHALK },
                            STEEL,
                        );
                    }
                }
                continue;
            }
            // Exterior gutters follow the three-metre module, clear
            // of the operable panes and the breaker's mounting face.
            let outer =
                (e.wx - b.bounds.cx) * e.dir.dz as f32 - (e.wz - b.bounds.cz) * e.dir.dx as f32;
            let end = if e.dir.dx == 0 {
                b.bounds.w
            } else {
                b.bounds.d
            };
            let corner = outer > end * 0.5 - 1.73;
            let heavy = (b.spec.industrial || plated) && (e.gx + e.gz).rem_euclid(3) == 0;
            if corner {
                let x = 1.263;
                f.box3(s, x, 0.147, 0.098, 0.194, high + 0.391, 0.179, BLUED, STEEL);
                f.box3(s, x, high - 0.293, 0.155, 0.327, 0.467, 0.239, paint, STEEL);
                for y in [0.393, 2.391, high - 0.397] {
                    f.box3(s, x, y, 0.131, 0.219, 0.081, 0.173, ALLOY, STEEL);
                }
            } else if heavy {
                f.box3(s, 1.396, 0.092, 0.078, 0.174, high, 0.157, paint, STEEL);
            }
            if corner || b.spec.industrial || matches!(area, 5 | 7) {
                f.box3(
                    s,
                    0.,
                    high + 0.118,
                    0.103,
                    2.978,
                    0.274,
                    0.188,
                    paint,
                    STEEL,
                );
            }
        }
    }
}
