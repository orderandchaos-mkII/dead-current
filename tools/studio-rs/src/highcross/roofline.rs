//! Each part of town has a recognisable silhouette. These structures are
//! above the last public floor, with no raid collision or accessible loot.
use super::*;
use crate::vista_builder::DISTANT;
use blocks::rise;

fn roof(x: f32, z: f32, yaw: f32) -> Frame {
    Frame::new(x, 0., z, yaw, DISTANT)
}
fn local(f: Frame, x: f32, y: f32, z: f32, a: f32) -> Frame {
    f.local(x, y, z, a, DISTANT)
}

// Inclined steel or roof panel, using the actual slope for front, rear
// and edge normals. These short spans all lie inside one vertical cell.
fn beam(s: &mut MeshStream, f: Frame, a: [f32; 2], b: [f32; 2], gauge: f32, d: f32, dye: Dye, mat: f32) {
    let (x, y) = (b[0] - a[0], b[1] - a[1]);
    let scale = gauge * 0.5 / x.hypot(y);
    let face = |z| {
        let point = |p: [f32; 2], shift: f32| f.pt(p[0] - y * scale * shift, p[1] + x * scale * shift, z);
        [point(a, -1.), point(b, -1.), point(b, 1.), point(a, 1.)]
    };
    let [a, b, c, d0] = face(-d * 0.5);
    let [e, f, g, h] = face(d * 0.5);
    for [a, b, c, d] in [[a, b, f, e], [b, c, g, f], [c, d0, h, g], [d0, a, e, h], [e, f, g, h], [d0, c, b, a]] {
        s.quad(a, b, c, d, dye, mat, DISTANT, None);
    }
}

// The north loop was cut through an occupied street. Two oversailing
// transfer girders pick up the flats over the road and a recessed arcade
// runs under them. The opening is twenty metres across, fourteen high.
fn union(s: &mut MeshStream) {
    let f = roof(-160.41, -273.25, EAST);
    let w = 20.87;
    rise(s, f, 0., 0., w, 15.486, 15.19, 45.91, [0.476, 0.497, 0.475], 120.);
    rise(s, f, 0., 0., w, 15.678, 44.927, 46.234, STEEL, 123.);
    rise(s, f, 0., 0., w, 15.935, 46.21, 46.54, CEMENT, 123.);
    rise(s, f, 0., 0., w, 15.61, 14.611, 15.495, INK, 124.);
    for side in [-1., 1.] {
        rise(s, f, 0., side * 7.047, 21.489, 1.523, 13.601, 15.748, CEMENT, 123.);
        rise(s, f, 0., side * 7.053, 21.625, 1.618, 14.826, 15.166, STEEL, 124.);
        for end in [-1., 1.] {
            let p = local(f, end * 9.913, 0., side * 5.21, 0.);
            p.box3(s, 0., 12.514, 0., 1.366, 2.142, 5.54, CEMENT, 123.);
            p.box3(s, 0., 12.249, 0., 1.438, 0.285, 5.596, STEEL, 123.);
            p.box3(s, -end * 0.173, 12.183, 0., 0.433, 0.097, 2.151, AMBER, 127.);
            rise(s, p, -end * 0.533, side * 2.48, 0.921, 0.907, 14.64, 46.214, STEEL, 123.);
        }
        for a in [-7., -3.5, 0., 3.5, 7.] {
            f.box3(s, a, 14.113, side * 2.839, 0.497, 0.548, 5.743, STEEL, 124.);
        }
        f.box3(s, 0., 13.968, side * 2.041, w, 0.203, 0.211, VERMILION, 123.);
        let front = local(f, 0., 0., side * 7.789, if side > 0. { 0. } else { SOUTH });
        flats(s, front, 17.24, 5, 9, 4.379 + side);
    }
}

// The utility balconies are a layer in front of the room ribbon. Some
// are glazed in, others have a compressor or a blanket over the rail.
fn flats(s: &mut MeshStream, f: Frame, span: f32, bays: i32, levels: i32, seed: f32) {
    let step = span / bays as f32;
    let offset = 0.343;
    for j in 0..levels {
        let y = (5 + j) as f32 * 3.18 + offset;
        let p = local(f, 0., y, 0., 0.);
        p.box3(s, 0., -0.129, 0.873, span + 0.261, 0.198, 1.976, CEMENT, 123.);
        p.box3(s, 0., -0.117, 1.886, span + 0.325, 0.187, 0.076, STEEL, 123.);
        p.box3(s, 0., 0.071, 1.74, span + 0.124, 0.636, 0.151, tint(CEMENT, 0.917), 123.);
        p.box3(s, 0., 1.044, 1.721, span + 0.183, 0.054, 0.087, INK, 124.);
        for i in 0..=bays {
            let u = i as f32 * step - span * 0.5;
            let id = crate::wfc_solver::hash_int(i * 463 + j * 1007 + (seed * 421.) as i32);
            if i == 0 || i == bays || i % 3 == 2 {
                p.box3(s, u, 0.055, 0.843, 0.212, 3.178, 1.858, STEEL, 123.);
            } else {
                p.box3(s, u, 0.677, 1.753, 0.072, 2.489, 0.066, INK, 124.);
                p.box3(s, u, 0.11, 0.498, 0.075, 2.956, 0.091, STEEL, 123.);
            }
            if i == bays {
                continue;
            }
            let u = u + step * 0.5;
            match id % 9 {
                0 | 1 => {
                    p.box3(s, u, 0.686, 1.498, step, 2.31, 0.197, STEEL, 126.);
                    for side in [-1., 0., 1.] {
                        p.box3(s, u + side * step * 0.294, 0.662, 1.671, 0.065, 2.44, 0.069, INK, 123.);
                    }
                }
                2 => {
                    let dye = [TEAL, VERMILION, CHALK, OCHRE][(id >> 13) as usize % 4];
                    p.box3(s, u, 0.457, 1.881, 1.81, 0.653, 0.096, dye, 123.);
                    p.box3(s, u, 1.048, 1.74, 1.81, 0.076, 0.367, dye, 123.);
                    p.box3(s, u, 0.572, 1.927, 1.774, 0.104, 0.019, RIM, 123.);
                }
                3 | 4 => {
                    let x = u + 0.631;
                    p.box3(s, x, 0.349, 1.952, 1.128, 0.808, 0.492, RIM, 123.);
                    p.box3(s, x + 0.137, 0.428, 2.207, 0.698, 0.617, 0.04, INK, 124.);
                    for l in -2..=2 {
                        p.box3(s, x + 0.137, 0.703 + l as f32 * 0.113, 2.248, 0.651, 0.044, 0.058, STEEL, 123.);
                    }
                }
                _ => {}
            }
            if id % 17 == 1 {
                p.box3(s, u, 2.867, 0.952, 1.23, 0.092, 0.119, if id % 3 == 1 { TUBE } else { AMBER }, 127.);
            }
        }
    }
}

fn estate(s: &mut MeshStream) {
    union(s);
    // Long independent runs along the loop and the estate path, always
    // above a real occupied floor. The air wells between runs stay bare.
    for (x, z, yaw, w, bays, levels) in [
        (-158.733, -353.659, 0. + 15_f32.to_radians(), 15.86, 5, 10),
        (-162.667, -368.341, SOUTH + 15_f32.to_radians(), 13.2, 4, 7),
        (-222.611, -348.532, -EAST - 4_f32.to_radians(), 14.83, 4, 7),
        (-113.8, -332., 0., 11.74, 3, 7),
        (-216.262, -264.026, SOUTH - 11_f32.to_radians(), 23.35, 7, 8),
        (-223.915, -243., 0. - 11_f32.to_radians(), 21.15, 6, 7),
        (-106.9, -251.2, EAST, 13.86, 4, 11),
        (-127.92, -330.935, EAST, 22.13, 6, 9),
        (-214.517, -194.279, 0. - 28_f32.to_radians(), 19.53, 6, 6),
        (-87.1, -283., -EAST, 17.92, 5, 10),
        (-65.4, -255., 0., 16.92, 5, 3),
        (-143.788, -116.979, 0. - 26_f32.to_radians(), 22.4, 6, 7),
        (-196.292, -193.196, EAST - 28_f32.to_radians(), 10.81, 3, 5),
    ] {
        flats(s, roof(x, z, yaw), w, bays, levels, x - z * 1.627);
    }
}

// The treatment wing stands proud of the main tower. The white mark on
// teal is an enamel relief on two concrete returns, with no name lights.
fn wards(s: &mut MeshStream) {
    let f = roof(31., -288., -EAST);
    for side in [-1., 1.] {
        let face = local(f, side * 9.272, 0., 10.549, 0.);
        face.box3(s, 0., 10.117, 0., 5.904, 27.691, 1.892, STEEL, 124.);
        face.box3(s, 0., 14.523, 1.002, 5.823, 5.82, 0.348, TEAL, 123.);
        face.box3(s, 0., 15.309, 1.204, 1.369, 4.177, 0.337, CHALK, 123.);
        face.box3(s, 0., 16.703, 1.305, 4.193, 1.371, 0.334, CHALK, 123.);
        for i in -1..=1 {
            let x = i as f32 * 1.137;
            face.box3(s, x, 20.349, 0.92, 0.494, 17.049, 0.534, CEMENT, 123.);
        }
        let p = local(f, 13.628 * side, 0., 0., side * EAST);
        p.box3(s, 0., 14.14, 0., 20.387, 13.536, 3.405, STEEL, 121.);
        for i in 0..=4 {
            p.box3(s, 0., 14.213 + 3.18 * i as f32, 0.49, 20.662, 0.423, 3.379, CEMENT, 123.);
        }
    }
    f.box3(s, 0., 29.806, 1.254, 28.18, 1.291, 21.848, CEMENT, 123.);
    f.box3(s, 0., 36.941, 0., 28.596, 1.284, 22.697, STEEL, 123.);
    f.box3(s, 0., 38.173, 0., 28.701, 0.593, 22.718, RIM, 123.);
    // VHF relay aerial on a ballasted base. Side supports terminate
    // below the high-precision cell cut at 48 metres.
    for side in [-1., 1.] {
        let p = local(f, side * 5.799, 0., 0., 0.);
        p.box3(s, 0., 38.711, 0., 3.762, 2.261, 3.77, STEEL, 124.);
        rise(s, p, 0., 0., 0.283, 0.284, 40.821, 59.299 + side * 3., STEEL, 123.);
        for j in 0..3 {
            let y = 50.197 + j as f32 * 1.843;
            p.box3(s, 0., y, 0., 4.877 - j as f32 * 0.786, 0.184, 0.172, STEEL, 123.);
        }
        for u in [-1., 1.] {
            beam(s, p, [u * 1.619, 40.95], [0., 47.543], 0.17, 0.176, CEMENT, 123.);
        }
        p.box3(s, 0., 59.231 + side * 3., 0., 0.379, 0.391, 0.377, STOP, 127.);
    }
}

// North-light sawteeth over the wholesale hall. The long rusty folds
// visible from the south are the backs of the clerestory windows.
fn hall(s: &mut MeshStream, top: f32) {
    let f = Frame::new(-146., top, 119., 0., DISTANT);
    f.box3(s, 0., 0.091, 0., 38.926, 0.922, 23.83, STEEL, 123.);
    for i in 0..4 {
        let z = -11.246 + 5.544 * i as f32;
        let p = local(f, 0., 0., z, 0.);
        p.box3(s, 0., 0.926, 0., 38.538, 2.996, 0.326, TEAL, 126.);
        p.box3(s, 0., 0.84, 0., 38.822, 0.335, 0.489, STEEL, 123.);
        for j in -8..=8 {
            p.box3(s, j as f32 * 2.39, 1.014, 0., 0.189, 2.926, 0.489, STEEL, 123.);
        }
        let f = local(p, 0., 0., 0., -EAST);
        beam(s, f, [-0.351, 4.016], [5.623, 0.964], 0.304, 38.887, [0.414, 0.228, 0.149], 123.);
        for side in [-1., 1.] {
            let end = local(f, 0., 0., side * 19.258, 0.);
            let [a, b, c] = [end.pt(0., 0.956, 0.), end.pt(0., 4.004, 0.), end.pt(5.622, 0.956, 0.)];
            s.tri(a, b, c, CEMENT, 123., DISTANT, None);
            s.tri(a, c, b, CEMENT, 123., DISTANT, None);
            beam(s, end, [-0.296, 4.061], [5.667, 0.91], 0.341, 0.466, STEEL, 123.);
        }
    }
    for x in [-19.416, 19.416] {
        f.box3(s, x, 0.585, 0., 0.471, 0.589, 24.214, STEEL, 123.);
    }
}

fn chimneys(s: &mut MeshStream) {
    let f = roof(152., 221., 0.);
    f.box3(s, 0., 23.791, 5.169, 28.447, 3.981, 13.377, STEEL, 124.);
    f.box3(s, 0., 27.571, 5.169, 28.8, 0.675, 13.804, CEMENT, 123.);
    for side in [-1., 1.] {
        let p = local(f, side * 7.593, 0., 5.179, 0.);
        let end = 78.49 + side * 5.867;
        let red = [0.698, 0.213, 0.129];
        let radius = |y| 3.043 - (y - 28.) * 0.025;
        let course = |s: &mut MeshStream, y: f32, top: f32, c, lip: f32, mat| {
            p.cyl(s, 0., y, 0., radius(y) + lip, top - y, c, mat, 16, radius(top) + lip, DISTANT);
        };
        course(s, 27.891, 30.268, STEEL, 0.429, 123.);
        course(s, 30.268, 48., CEMENT, 0., 123.);
        course(s, 48., end - 19.348, CEMENT, 0., 123.);
        for j in 0..6 {
            let y = end - 19.348 + j as f32 * 3.225;
            course(s, y, y + 3.225, if j % 2 == 0 { RIM } else { red }, 0., 123.);
        }
        for y in [32.112, 42.623, 50.552, end - 11.096, end - 2.449] {
            course(s, y, y + 0.366, STEEL, 0.455, 124.);
            course(s, y + 0.366, y + 0.547, INK, 0.103, 123.);
        }
        course(s, end - 0.476, end + 0.268, INK, 0.191, 123.);
        for i in [-1., 1.] {
            let x = i * (radius(end) + 0.131);
            p.box3(s, x, end + 0.167, 0., 0.292, 0.458, 0.295, STOP, 127.);
            // One coarse steel ladder with rest landings.
            let z = i * 0.329;
            for (a, b) in [(28.128, 48.), (48., end - 2.121)] {
                beam(
                    s,
                    local(p, 0., 0., z, 0.),
                    [-radius(a) - 0.22, a],
                    [-radius(b) - 0.22, b],
                    0.087,
                    0.082,
                    STEEL,
                    123.,
                );
            }
        }
        for i in 0..123 {
            let y = 28.361 + 0.443 * i as f32;
            if y > end - 2. {
                break;
            }
            p.box3(s, -radius(y) - 0.227, y, 0., 0.063, 0.061, 0.829, STEEL, 123.);
        }
    }
    // Enclosed feeder gantries bridge the ash road at opposite ends.
    for (x, z, d) in [(158.338, 201.5, 10.349), (163.973, 240.5, 10.747)] {
        let u = roof(x, z, 0.);
        for side in [-1., 1.] {
            let x = side * 1.443;
            u.box3(s, x, 8.835, 0., 0.284, 2.148, d, STEEL, 124.);
            u.box3(s, x, 10.514, 0., 0.476, 0.607, d, CEMENT, 123.);
            for i in -2..=2 {
                u.box3(s, x * 1.122, 8.52, i as f32 * 2.061, 0.204, 2.862, 0.211, STEEL, 123.);
            }
        }
        u.box3(s, 0., 8.383, 0., 3.562, 0.392, d, STEEL, 123.);
        u.box3(s, 0., 10.984, 0., 3.634, 0.338, d, [0.634, 0.217, 0.131], 123.);
    }
}

pub(super) fn shelter() -> impl Iterator<Item = [f32; 5]> {
    // Apartment span, signal gallery and the two enclosed heat links.
    [
        [-160.41, -273.25, 20.87, 15.61, EAST],
        [0., -102., 44.5, 5.9, 0.],
        [158.338, 201.5, 3.634, 10.349, 0.],
        [163.973, 240.5, 3.634, 10.747, 0.],
    ]
    .into_iter()
}

pub(super) fn build(s: &mut MeshStream, solved: &SolvedScene) {
    if s.recording() {
        return;
    }
    estate(s);
    wards(s);
    let m = solved.buildings.iter().find(|b| b.id == "highcross_E01").expect("market hall");
    hall(s, m.base_y + m.style.story_height * m.style.max_floors as f32);
    chimneys(s);
}
