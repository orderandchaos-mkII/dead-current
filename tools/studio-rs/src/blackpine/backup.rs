//! Standby sets, yard distribution and the collection skips. The coarse
//! envelope is common to both the renderer and the collision pass in stacks.
use super::*;
use crate::mesh_builder::aftermath::{newsprint, sack};
use glam::Vec2;

// Portable transformer jackets share these folded grilles. Deep slots and
// a bright leading edge read even when the motor is completely shut down.
fn grille(s: &mut MeshStream, f: Frame, w: f32, h: f32, n: i32, c: Colour) {
    f.box3(s, 0., 0., 0., w, h, 0.082, INK, SHUTTER);
    for i in 0..n {
        let y = (i as f32 + 0.37) * h / n as f32;
        let x = 0.475 * w;
        let a = |x| f.pt(x, y + 0.046, 0.037);
        let b = |x| f.pt(x, y, 0.102);
        s.quad(a(-x), b(-x), b(x), a(x), c, STEEL, 1., None);
        s.quad(
            b(-x),
            f.pt(-x, y - 0.027, 0.102),
            f.pt(x, y - 0.027, 0.102),
            b(x),
            tint(c, 0.76),
            STEEL,
            1.,
            None,
        );
    }
    f.box3(
        s,
        0.,
        h - 0.029,
        0.028,
        w + 0.063,
        0.059,
        0.215,
        IRON,
        STEEL,
    );
}

// Split the enclosure into a radiator, engine access doors and a narrow
// instrument cabinet. Both ends are seen from street level. All caps are cold.
pub(super) fn generator(s: &mut MeshStream, f: Frame, v: usize, paint: Colour) {
    let c = match v % 6 {
        1 => [0.72, 0.499, 0.187],
        2 => [0.564, 0.617, 0.588],
        3 => [0.238, 0.422, 0.386],
        _ => tint(paint, 1.78),
    };
    let accent = if v % 3 == 0 { ACID } else { HAZARD };
    f.box3(s, 0., 0., 0., 3.367, 0.276, 1.407, BLUED, STEEL);
    f.box3(s, 0., 0.244, 0., 3.292, 1.368, 1.324, c, PANEL);
    f.box3(s, 0., 1.559, 0., 3.399, 0.121, 1.437, IRON, STEEL);
    f.box3(s, -0.32, 1.672, -0.152, 1.343, 0.082, 0.81, BLUED, TREAD);
    for dir in [-1., 1.] {
        let end = offset(f, dir * 1.641, 0., 0., dir * EAST);
        if dir < 0. {
            grille(s, offset(end, 0., 0.391, 0., 0.), 1.174, 1.024, 10, IRON);
        } else {
            end.box3(s, 0., 0.349, 0.03, 1.11, 1.07, 0.059, BLUED, STEEL);
            for i in 0..2 {
                let x = i as f32 * 0.532 - 0.262;
                end.box3(s, x, 0.372, 0.074, 0.51, 1.023, 0.055, c, PANEL);
                end.box3(s, x, 1.104, 0.109, 0.283, 0.109, 0.058, INK, STEEL);
            }
            end.decal(s, 0., 0.469, 0.134, 1.032, 0.147, accent, 0.);
        }
        let face = offset(f, 0., 0., dir * 0.654, if dir > 0. { 0. } else { SOUTH });
        for dx in [-1.583, -0.659, 0.65, 1.565] {
            face.box3(s, dir * dx, 0.217, 0.026, 0.111, 1.397, 0.117, IRON, STEEL);
        }
        // Fork pockets. The 35 cm plinth tolerates a road toe or a drain.
        for x in [-0.905, 0.905] {
            face.box3(s, x, 0.069, 0.064, 0.313, 0.157, 0.053, INK, STEEL);
        }
        grille(
            s,
            offset(face, -1.119 * dir, 0.497, 0.047, 0.),
            0.727,
            0.886,
            7,
            tint(c, 0.79),
        );
        face.box3(
            s,
            0.,
            0.316,
            0.025,
            1.217,
            1.198,
            0.07,
            tint(c, 0.909),
            PANEL,
        );
        face.box3(s, 0., 1.218, 0.076, 0.278, 0.126, 0.052, BLUED, STEEL);
        face.box3(s, 0., 1.278, 0.103, 0.223, 0.029, 0.057, ALLOY, STEEL);
        face.box3(s, 0., 0.409, 0.073, 1.193, 0.111, 0.037, accent, STEEL);
        for x in [-0.311, 0.311] {
            face.box3(s, x, 1.486, 0.07, 0.145, 0.065, 0.117, ALLOY, STEEL);
        }
        let panel = offset(face, dir * 1.104, 0.586, 0.053, 0.);
        panel.box3(s, 0., 0., 0., 0.691, 0.768, 0.056, BLUED, STEEL);
        panel.box3(s, 0., 0.719, 0.042, 0.763, 0.082, 0.187, ALLOY, STEEL);
        if dir > 0. || v % 2 == 0 {
            for i in [-1., 1.] {
                let x = i * 0.149;
                panel.decal(s, x, 0.416, 0.053, 0.222, 0.186, CHALK, 0.);
                bar(
                    s,
                    panel,
                    [x, 0.437, 0.084],
                    [x + i * 0.042, 0.544, 0.084],
                    0.014,
                    INK,
                );
                panel.box3(
                    s,
                    x,
                    0.147,
                    0.056,
                    0.133,
                    0.124,
                    0.081,
                    if i > 0. { VERMILION } else { GREEN },
                    STEEL,
                );
            }
        } else {
            panel.decal(s, 0., 0.213, 0.058, 0.532, 0.358, HAZARD, 0.);
            for i in 0..3 {
                panel.decal(
                    s,
                    -0.033,
                    0.298 + i as f32 * 0.072,
                    0.076,
                    0.389,
                    0.029,
                    INK,
                    0.,
                );
            }
        }
        // Socket centre is shared with the external lead below.
        let socket = 0.981 * dir;
        face.box3(s, socket, 0.325, 0.068, 0.241, 0.174, 0.092, INK, STEEL);
        rod(
            s,
            face,
            [socket, 0.417, 0.096],
            [socket, 0.417, 0.191],
            0.076,
            6,
            ELECTRIC,
            STEEL,
        );
    }
    // Inline silencer with two mounts, an offset tail and a rain flap.
    let x = -0.927;
    let z = 0.319;
    for u in [-1.227, -0.627] {
        f.box3(s, u, 1.639, z, 0.108, 0.379, 0.142, BLUED, STEEL);
    }
    rod(
        s,
        f,
        [x - 0.519, 1.937, z],
        [x + 0.497, 1.937, z],
        0.166,
        8,
        ALLOY,
        STEEL,
    );
    pipe(
        s,
        f,
        [x + 0.454, 1.928, z],
        [x + 0.694, 1.64, z],
        0.083,
        IRON,
    );
    let tail = x - 0.37;
    drum(s, f, tail, 1.968, z, 0.081, 0.51, BLUED, STEEL);
    drum(s, f, tail, 2.411, z, 0.122, 0.087, IRON, STEEL);
    for u in [-0.98, 1.092] {
        // Bolted lifting eyes with an actual opening.
        let a = offset(f, u, 1.645, -0.126, 0.);
        for dx in [-0.127, 0.127] {
            a.box3(s, dx, 0., 0., 0.057, 0.205, 0.079, HAZARD, STEEL);
        }
        a.box3(s, 0., 0.167, 0., 0.275, 0.068, 0.097, HAZARD, STEEL);
    }
    if v % 2 == 0 {
        drum(s, f, 1.321, 1.673, 0.335, 0.13, 0.064, OXIDE, STEEL);
    }
    // The unused lead is wound on a hook below the breaker cabinet.
    if v % 3 != 1 {
        let p = |i: usize, j: usize| {
            let (sn, cs) = ((i % 10) as f32 * 2. * SOUTH / 10.).sin_cos();
            f.pt(
                1.28 + sn * 0.209,
                0.536 + cs * 0.301,
                0.828 + j as f32 * 0.058,
            )
        };
        let local = at(0., 0., 0.);
        for j in 0..2 {
            for i in 0..10 {
                bar(
                    s,
                    local,
                    p(i, j),
                    p(i + 1, j),
                    0.046,
                    if j == 0 { INK } else { BLUE },
                );
            }
        }
        f.box3(s, 1.28, 0.782, 0.831, 0.105, 0.119, 0.244, ALLOY, STEEL);
    }
}

// A sealed waste stream by the plant and an open collection body at the
// loading docks. Wheels and the fork channel share the original footprint.
pub(super) fn skip(s: &mut MeshStream, f: Frame, v: usize, c: Colour) {
    let colour = if v % 5 == 0 {
        tint(HAZARD, 0.739)
    } else {
        tint(c, 1.422)
    };
    f.box3(s, 0., 0.152, 0., 3.104, 1.143, 1.314, colour, PANEL);
    f.box3(s, 0., 1.244, 0., 3.21, 0.109, 1.42, INK, STEEL);
    let open = v % 3 != 1;
    for dir in [-1., 1.] {
        let face = offset(f, 0., 0., 0.688 * dir, if dir > 0. { 0. } else { SOUTH });
        face.box3(s, 0., 1.281, 0.007, 3.253, 0.146, 0.186, IRON, STEEL);
        face.box3(s, 0., 0.249, -0.015, 3.122, 0.074, 0.147, RUST, STEEL);
        for x in [-1.483, -0.614, 0.614, 1.483] {
            face.box3(s, x, 0.222, 0.011, 0.073, 1.107, 0.132, IRON, STEEL);
        }
        for x in [-1.282, 1.282] {
            rod(
                s,
                face,
                [x, 0.126, -0.273],
                [x, 0.126, -0.139],
                0.141,
                7,
                INK,
                STEEL,
            );
            face.decal(
                s,
                x,
                0.963,
                0.012,
                0.221,
                0.174,
                if dir > 0. { RUBINE } else { HAZARD },
                0.,
            );
        }
        face.decal(s, 0., 0.753, 0.017, 0.82, 0.277, tint(CHALK, 0.864), 0.);
        for i in 0..3 {
            face.decal(
                s,
                -0.319,
                0.788 + i as f32 * 0.081,
                0.034,
                0.088,
                0.043,
                INK,
                0.,
            );
            face.decal(
                s,
                -0.035,
                0.788 + i as f32 * 0.081,
                0.036,
                0.33,
                0.023,
                INK,
                0.,
            );
        }
        let end = offset(f, dir * 1.562, 0., 0., dir * EAST);
        end.box3(s, 0., 1.278, 0., 1.498, 0.14, 0.152, IRON, STEEL);
        end.box3(s, 0., 0.751, 0., 1.43, 0.243, 0.197, BLUED, STEEL);
        end.box3(s, 0., 0.794, 0.109, 0.468, 0.133, 0.057, ALLOY, STEEL);
    }
    for j in -1i32..=1 {
        let x = j as f32 * 0.99;
        if !open || (j + 1) as usize == v % 3 {
            f.box3(s, x, 1.341, 0., 0.96, 0.144, 1.312, BLUED, TREAD);
            f.box3(s, x, 1.47, 0.477, 0.417, 0.061, 0.113, IRON, STEEL);
        } else {
            for i in 0..3 {
                let dx = (-0.4 + i as f32 * 0.404) * (if j == 0 { 1. } else { -1. });
                let k = (v + i + j.unsigned_abs() as usize) % 7;
                let z = if i % 2 == 0 { -0.276 } else { 0.253 };
                let b = offset(f, x + dx, 1.324, z, 0.727 * k as f32);
                if k == 0 || k == 5 {
                    b.box3(s, 0., 0., 0., 0.613, 0.248, 0.378, SAND, 0.);
                    b.box3(s, 0., 0.239, 0., 0.136, 0.024, 0.381, CHALK, 0.);
                } else {
                    sack(s, b, 0.653 + k as f32 * 0.059, k % 2 == 0);
                }
            }
            if j == 0 {
                newsprint(s, offset(f, -0.272, 1.417, 0.141, 0.393), RUBINE, true);
            }
        }
    }
    for i in 0..3 {
        f.box3(
            s,
            (i as f32 - 1.) * 0.997,
            1.376,
            -0.701,
            0.317,
            0.095,
            0.143,
            ALLOY,
            STEEL,
        );
    }
}

// These are the connected sets. Local +Z on the isolator points out of the
// receiving wall. The last two fields select a socket and bow past an obstacle.
// Keep the other relief sets in reserve. No cables across carriageways.
fn connection(f: Frame) -> Option<(Frame, f32, f32)> {
    let [x, _, z] = f.pt(0., 0., 0.);
    for (gx, gz, u, v, yaw, side, bow) in [
        // C03 Shield gas
        (-206.21, -91.4, -210.028, -88.19, 112., -1., 0.079),
        // Cases Case works
        (-106.91, -210.83, -101.35, -213., 0., -1., 0.079),
        // H04 Aid station
        (211.57, 188.09, 212.183, 179.713, -26., -1., 0.079),
        // D06 Time office
        (-83.42, 82.66, -91.5, 85.96, 90., -1., 0.079),
        // E05 Paint mixer
        (224.55, -34.12, 221.322, -26.743, 185., -1., 0.079),
        // C04 Torch repairs
        (-170.08, -33.48, -166.146, -42.644, 7., 1., 0.079),
        // D04 Load testing
        (-238.87, 144.17, -223.323, 145.002, -80., 1., 0.079),
        // C02 Stator repair
        (-224.28, -146.38, -213.614, -142.835, -94., -1., 0.079),
        // E04 Fuel service
        (182.52, -14.95, 168.174, -17.965, 104., -1., 0.884),
        // C06 Hire counter
        (-74.47, -4.43, -89., -7.89, 90., -1., 0.079),
        // E02 Rangefinders
        (97.09, 49.11, 97.611, 64.742, 190., -1., 0.079),
    ] {
        if (gx - x).abs() < 0.018 && (gz - z).abs() < 0.018 {
            return Some((at(u, v, f32::to_radians(yaw)), side, bow));
        }
    }
    None
}

pub(crate) fn feed(s: &mut MeshStream, f: Frame, grade: impl Fn(Vec2) -> Option<f32>) {
    let Some((wall, side, bow)) = connection(f) else {
        return;
    };
    let local = at(0., 0., 0.);
    wall.box3(s, 0., 0.547, 0.079, 0.64, 0.858, 0.338, BLUED, STEEL);
    wall.box3(s, -0.041, 0.616, 0.251, 0.466, 0.713, 0.077, ALLOY, PANEL);
    wall.box3(s, 0., 1.36, 0.177, 0.749, 0.076, 0.477, IRON, STEEL);
    wall.box3(s, 0.093, 0.844, 0.306, 0.073, 0.265, 0.116, OXIDE, STEEL);
    wall.decal(s, -0.093, 1.179, 0.315, 0.253, 0.072, HAZARD, 0.);
    wall.box3(
        s, -0.126, 0.431, 0.267, 0.168, 0.276, 0.243, ELECTRIC, STEEL,
    );
    wall.box3(s, 0.243, 0.873, 0.248, 0.081, 0.124, 0.117, INK, STEEL);
    let [x, y, z] = f.pt(0.981, 0.417, 0.788 * side);
    let mut last = [x, y, z];
    let [x, _, z] = f.pt(0.981, 0., 0.947 * side);
    let start = Vec2::new(x, z);
    let [u, _, v] = wall.pt(-0.126, 0., 0.363);
    let end = Vec2::new(u, v);
    let along = end - start;
    let normal = Vec2::new(-along.y, along.x).normalize();
    let n = (along.length() / 0.279).ceil() as usize;
    // Use the same surface query as the loose pieces. The pavement behind
    // the machine can be a full kerb below the one in front.
    for j in 0..=n {
        let t = j as f32 / n as f32;
        let slip = (t * SOUTH).sin() * (bow + 0.182 * (t * SOUTH * 2.).sin());
        let p = start + along * t + normal * slip;
        let y = grade(p).unwrap_or(0.) + 0.047;
        let next = [p.x, y, p.y];
        bar(
            s,
            local,
            last,
            next,
            0.055,
            if j == 1 || j + 1 == n { HAZARD } else { BLUE },
        );
        last = next;
    }
    bar(s, local, last, wall.pt(-0.126, 0.503, 0.279), 0.055, BLUE);
}

#[cfg(test)]
#[test]
fn the_eleven_connected_sets_still_match_the_survey() {
    let mut count = 0;
    super::yard::collection_points(|f, id| {
        if id == "Generator" && connection(f).is_some() {
            count += 1
        }
    });
    assert_eq!(count, 11);
}
