//! The Central Line cuts the old streets on a 1 in 6.67 skew. Only the
//! service deck is above reach. Bearings, columns, signs and the subway
//! use the same alignment as their solid and rain-shadow counterparts.
use super::*;
use crate::landmarks::{bar, disc};
use crate::vista_builder::DISTANT;

fn yaw() -> f32 {
    0.15f32.atan()
}
fn line(x: f32) -> Frame {
    Frame::new(x, 0., 10. - x * 0.15, yaw(), 1.)
}
pub(super) fn roofs() -> Vec<[f32; 5]> {
    vec![
        [0., 10., 617., 10.8, yaw()],
        [142., 18., 12., 56., 0.],
        [-24., 128., 10.94, 78., 0.],
        [-35., 8., 17.63, 9., 0.],
        [-35., 23., 17.63, 9., 0.],
        [34., -8., 16., 18., 0.],
        [-53., 53., 17., 4.54, 0.],
    ]
}

// Jointed twin box girders. The boulevard has one long centre span.
// Every drop leg is placed between streets and outside the sweep of a door.
fn viaduct(s: &mut MeshStream) {
    let f = line(0.);
    for (i, x) in [
        -292., -257., -228., -205., -170., -141., -120., -86., -61., -37., -18., 18., 42., 67., 99., 121., 158., 188.,
        215., 245., 269., 291.,
    ]
    .into_iter()
    .enumerate()
    {
        let post = line(x);
        let is_station = x.abs() < 86.;
        post.box3(s, 0., 0., 0., 2.75, 0.56, 4.05, STEEL, 113.);
        post.box3(s, 0., 0.51, 0., 2.27, 6.8, 3.56, CEMENT, 113.);
        post.box3(s, 0., 6.53, 0., 2.88, 1.24, 8.34, CEMENT, 113.);
        if s.recording() {
            continue;
        }
        let head = run(post, 0., 0., 0., EAST);
        for side in [-1., 1.] {
            bar(s, head, [side * 1.24, 5.33], [side * 3.67, 6.94], 0.76, 2.24, CEMENT);
            let g = run(post, 0., 0., side * 1.792, if side > 0. { 0. } else { SOUTH });
            g.box3(s, 0., 0.89, 0., 2.24, 0.34, 0.059, if is_station { ELECTRIC } else { STEEL }, 113.);
            g.box3(s, 0., 1.271, 0., 2.24, 0.049, 0.061, CHALK, 0.);
            if is_station {
                plate(s, run(g, -0.25, 1.57, 0.035, 0.), 3, 1.04, 1.41, false);
                batten(s, run(g, 0., 3.59, 0.27, 0.), 1.35, if i % 3 == 1 { AMBER } else { TUBE });
            } else {
                grille(s, run(g, 0., 3.7, 0.058, 0.), 0.96, 0.34, 4);
            }
            duct(s, run(g, 0.877, 0.51, 0.114, 0.), 6.1, 0.089, STEEL);
            post.box3(s, 0., 7.75, side * 2.59, 2.8, 0.41, 2.02, INK, 3.);
        }
    }
    // Both the local collision model and optical silhouette include the
    // soffit. Large structural spans are split before the stepped hull fit.
    for i in -13..=13 {
        let p = run(f, i as f32 * 24., 0., 0., 0.);
        p.box3(s, 0., 8.63, 0., 24., 0.92, 10.8, CEMENT, 113.);
        for side in [-1., 1.] {
            p.box3(s, 0., 8.095, side * 2.58, 24., 0.637, 2.721, STEEL, 113.);
        }
        if s.recording() {
            continue;
        }
        p.box3(s, 0., 8.409, 0., 0.29, 0.34, 10.33, INK, 0.);
        for side in [-1., 1.] {
            let face = run(p, 0., 0., side * 5.34, if side < 0. { SOUTH } else { 0. });
            face.box3(s, 0., 9.48, 0., 23.989, 0.81, 0.327, CEMENT, 113.);
            face.box3(s, 0., 9.12, 0.142, 23.97, 0.189, 0.165, ELECTRIC, 0.);
            face.box3(s, 0., 9.327, 0.147, 23.97, 0.058, 0.166, CHALK, 0.);
            face.box3(s, 0., 10.66, -0.115, 24., 0.085, 0.108, STEEL, 3.);
            for x in [-10., -6., -2., 2., 6., 10.] {
                face.box3(s, x, 10.11, -0.12, 0.07, 0.573, 0.071, STEEL, 3.);
                p.box3(s, x, 8.063, side * 0.72, 0.109, 0.623, 0.967, INK, 3.);
            }
            for rail in [-1., 1.] {
                p.box3(s, 0., 9.55, side * 2.21 + rail * 0.758, 24., 0.248, 0.144, STEEL, 3.);
                p.box3(
                    s,
                    0.,
                    8.223,
                    side * 0.68 + rail * 0.174,
                    24.,
                    0.245,
                    0.245,
                    if rail > 0. { STEEL } else { [0.493, 0.257, 0.124] },
                    3.,
                );
            }
            if i % 2 == 0 {
                p.box3(s, 0., 9.52, 4.71 * side, 0.205, 5.14, 0.287, STEEL, 3.);
                p.box3(s, 0., 14.512, side * 2.459, 0.204, 0.214, 5.29, STEEL, 3.);
            }
            p.box3(s, 0., 14.326, side * 2.23, 24., 0.057, 0.059, INK, 0.);
        }
    }
    if s.recording() {
        return;
    }
    // A thin far silhouette carries the deck through street-level fog.
    let far = Frame::new(0., 0., 10., yaw(), DISTANT);
    // Separate spans share the same 24 m endpoints as the close deck.
    // A single district-wide face can't fit in a packed local cell.
    for i in -16..=16 {
        far.box3(s, i as f32 * 24., 8.74, 0., 24., 1.446, 10.34, STEEL, 123.);
    }
    for i in -2..=2 {
        car(s, f.local(14. + i as f32 * 18.76, 0., 2.15, 0., DISTANT), i == 2);
    }
}

fn car(s: &mut MeshStream, f: Frame, cab: bool) {
    f.box3(s, 0., 10.232, 0., 18.32, 0.423, 2.94, INK, 124.);
    f.box3(s, 0., 10.62, 0., 18.15, 2.82, 3.073, CHALK, 123.);
    f.box3(s, 0., 11.494, 0., 18.193, 1.543, 3.123, INK, 123.);
    f.box3(s, 0., 10.791, 0., 18.204, 0.312, 3.142, ELECTRIC, 123.);
    f.box3(s, 0., 13.4, 0., 17.91, 0.249, 2.856, STEEL, 123.);
    for x in [-6., 6.] {
        f.box3(s, x, 9.741, 0., 2.16, 0.612, 2.78, INK, 124.);
        f.box3(s, x, 13.58, 0., 3.39, 0.336, 1.72, RIM, 124.);
        for side in [-1., 1.] {
            f.box3(s, x + side * 0.416, 10.676, 0., 0.796, 2.48, 3.159, STEEL, 124.);
            f.box3(s, x + side * 0.416, 11.717, 0., 0.572, 1.052, 3.176, INK, 123.);
        }
    }
    for i in -2..=2 {
        f.box3(
            s,
            i as f32 * 1.89,
            11.685,
            0.,
            1.64,
            1.059,
            3.149,
            if i == 0 { [0.39, 0.47, 0.389] } else { [0.14, 0.213, 0.209] },
            127.,
        );
    }
    for side in [-1., 1.] {
        f.box3(s, 7.84 * side, 11.68, 0., 1.41, 1.051, 3.146, STEEL, 123.);
        if cab {
            f.box3(s, 9.177, 11.55, side * 0.712, 0.22, 1.389, 1.327, INK, 123.);
            f.box3(s, 9.146, 10.975, side * 1.104, 0.241, 0.207, 0.452, STOP, 127.);
        }
    }
}

// A below-grade route between Motorail and the mail yard. The plant
// room over the subway keeps players off the roof of a single-height
// terrain cell. Both ramps enter directly from the pedestrian surface.
fn subway(s: &mut MeshStream) {
    let f = Frame::new(142., 0., 18., 0., 1.);
    f.box3(s, 0., 0.335, 0., 12.6, 0.54, 56., CEMENT, 113.);
    f.box3(s, 0., 0.842, 0., 12.1, 2.41, 54., STEEL, 115.);
    f.box3(s, 0., 3.21, 0., 12.71, 0.268, 54.59, CEMENT, 113.);
    for side in [-1., 1.] {
        f.box3(s, side * 5.99, -2.94, 0., 0.66, 4.89, 80., [0.745, 0.81, 0.759], 114.);
        f.box3(s, side * 8.55, -2.89, 0., 5., 4.17, 80., CEMENT, 113.);
        f.box3(s, side * 5.697, -2.84, 0., 0.227, 0.72, 56., STEEL, 113.);
        let portal = run(f, 0., 0., side * 28., if side < 0. { SOUTH } else { 0. });
        for x in [-5.42, 5.42] {
            portal.box3(s, x, -2.8, 0., 0.68, 6.39, 1.17, tint(ELECTRIC, 0.61), 113.);
        }
        if s.recording() {
            continue;
        }
        portal.box3(s, 0., 0.168, 0., 11.23, 1.61, 0.813, INK, 115.);
        plate(s, run(portal, 0., 0.327, 0.427, 0.), 10, 4.54, 1.297, false);
        batten(s, run(portal, 0., -0.005, -0.33, 0.), 2.52, TUBE);
        for x in [-3.69, 3.69] {
            grille(s, run(portal, x, 0.42, 0.473, 0.), 1.38, 1.096, 8);
        }
        for x in [-4.94, 4.94] {
            let rail = run(portal, x, 0., 0., -EAST);
            for y in [0.575, 0.934] {
                bar(s, rail, [0., -2.75 + y], [12., y], 0.081, 0.074, RIM);
            }
            for i in 0..=4 {
                let run = i as f32 * 3.;
                rail.box3(s, run, -2.75 + run * 2.75 / 12., 0., 0.078, 0.98, 0.069, STEEL, 3.);
            }
        }
        // The line on the wall follows the gradient at both mouths.
        let wall = run(f, side * 5.638, -2.75, 0., -side * EAST);
        wall.box3(s, 0., 1.61, 0., 56., 0.183, 0.079, ELECTRIC, 0.);
        wall.box3(s, 0., 1.82, 0., 56., 0.028, 0.08, INK, 0.);
        wall.box3(s, 0., 2.62, 0.146, 56., 0.172, 0.285, STEEL, 3.);
        for u in [-1., 1.] {
            bar(s, wall, [u * 28., 1.698], [u * 40., 4.448], 0.168, 0.074, ELECTRIC);
        }
        // The two advertising runs look across to the plant doors.
        let start = if side > 0. { 11. } else { 5.4 };
        for i in 0..5 {
            let id = 24 + (i * 2 + if side > 0. { 1 } else { 0 }) % 8;
            plate(s, run(wall, start + (i as f32 - 2.) * 1.53, 0.698, 0.091, 0.), id, 1.164, 1.621, false);
        }
        for u in [-1.91, 0., 1.91] {
            batten(s, run(wall, start + u, 2.49, 0.355, 0.), 1.832, if side > 0. { AMBER } else { TUBE })
        }
        for u in [-24.69, -12.] {
            plate(s, run(wall, u, 0.712, 0.09, 0.), 3, 1.151, 1.54, false)
        }
        for i in 0..28 {
            let x = side * 1.994;
            f.box3(s, x, -2.758, i as f32 * 2. - 27., 0.432, 0.024, 1.99, OCHRE, 117.);
        }
    }
    for (i, z) in [-24., -16., -7., 2., 11., 20.].into_iter().enumerate() {
        // Maintenance alcoves break the sightline without cutting off the
        // centre lane or turning the passage into a sequence of slaloms.
        let side = if i < 2 || i == 4 { -1. } else { 1. };
        let p = run(f, side * 4.698, -2.75, z, -side * EAST);
        p.box3(s, 0., 0., 0., 3.78, 3.04, 1.918, STEEL, 115.);
        if s.recording() {
            continue;
        }
        grille(s, run(p, 0., 0.208, 0.997, 0.), 3.32, 2.11, 17);
        plate(s, run(p, -0.881, 1.276, 1.129, 0.), 40, 0.594, 0.288, false);
        for end in [-1., 1.] {
            p.box3(s, end * 1.87, 0., 0.96, 0.237, 3., 0.274, VERMILION, 3.);
        }
        batten(s, run(f, -side * 0.87, 0.073, z + 0.93, 0.), 2.22, if i == 3 { AMBER } else { TUBE });
        f.box3(s, 0., 0.243, z, 11.34, 0.09, 1.232, INK, 115.);
        if i == 1 || i == 4 {
            let anchor = run(f, 0., -0.49, z, if i == 1 { 0. } else { SOUTH });
            plate(s, anchor, 11, 2.12, 0.596, true);
        }
    }
}

// Metered ticket machine with recessed amber key row, a coin reader,
// return flap and a curved, cased CRT above an enamel footer.
pub(super) fn ticket(s: &mut MeshStream, f: Frame) {
    use crate::landmarks::controls::case;
    f.box3(s, 0., 0., 0., 1.115, 0.13, 0.817, INK, 3.);
    f.box3(s, 0., 0.13, 0., 1.005, 1.835, 0.71, tint(ELECTRIC, 0.81), 3.);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 1.936, 0., 1.156, 0.201, 0.908, INK, 3.);
    f.box3(s, 0., 1.951, 0.453, 1.003, 0.077, 0.028, AMBER, 74.);
    f.box3(s, 0., 0.824, 0.351, 0.943, 0.99, 0.057, INK, 3.);
    case(s, run(f, -0.128, 1.408, 0.384, 0.), 0.618, 0.518, 0.085, STEEL);
    print(s, f, 20, -0.121, 1.225, 0.477, 0.495, 0.361, true);
    plate(s, run(f, 0., 0.35, 0.394, 0.), 33, 0.641, 0.31, false);
    for i in 0..7 {
        f.box3(s, -0.363 + i as f32 * 0.093, 1.006, 0.411, 0.074, 0.093, 0.082, if i == 6 { OCHRE } else { CHALK }, 0.);
    }
    for i in 0..2 {
        let x = 0.244 + 0.095 * i as f32;
        disc(s, run(f, x, 1.489, 0.393, 0.), 0.045, 0.045, RIM, 3., 10);
        f.box3(s, x, 1.463, 0.439, 0.012, 0.048, 0.012, INK, 0.);
    }
    grille(s, run(f, 0.309, 1.203, 0.393, 0.), 0.205, 0.147, 4);
    f.box3(s, 0., 0.765, 0.385, 0.62, 0.096, 0.08, INK, 0.);
    f.box3(s, 0., 0.723, 0.453, 0.612, 0.058, 0.175, RIM, 0.);
    f.box3(s, 0., 0.791, 0.431, 0.521, 0.048, 0.01, STEEL, 0.);
    for x in [-0.426, 0.426] {
        for y in [0.212, 1.772] {
            disc(s, run(f, x, y, 0.393, 0.), 0.02, 0.016, RIM, 3., 6)
        }
    }
}

fn canopy(s: &mut MeshStream, f: Frame, w: f32, d: f32, h: f32) {
    f.box3(s, 0., h, 0., w, 0.44, d, STEEL, 113.);
    f.box3(s, 0., h - 0.089, 0., w - 0.28, 0.14, d - 0.281, RIM, 128.);
    for side in [-1., 1.] {
        for end in [-1., 1.] {
            let p = run(f, side * (w * 0.5 - 1.), 0., end * (d * 0.5 - 1.), 0.);
            p.box3(s, 0., 0., 0., 0.718, h, 0.717, VERMILION, 113.);
            if !s.recording() {
                p.box3(s, 0., 0., 0., 0.765, 0.36, 0.765, INK, 0.);
                p.box3(s, 0., h - 0.51, 0., 1.14, 0.49, 1.14, CEMENT, 113.);
            }
        }
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., h + 0.28, 0., w + 0.111, 0.105, d + 0.112, ELECTRIC, 0.);
    for x in [-5., 0., 5.] {
        batten(s, run(f, x, h - 0.24, 0., 0.), 2.24, TUBE);
    }
}

// Parallel to the arrival kerb, the original 1983 roof continues past the
// three tenancies. The corners between the shops stay open to the back lane.
fn arcade(s: &mut MeshStream) {
    let f = Frame::new(-24., 0., 128., EAST, 1.);
    f.box3(s, 0., 4.637, 0., 78., 0.621, 10.94, CEMENT, 113.);
    f.box3(s, 0., 4.512, 0., 77.92, 0.159, 10.811, [0.71, 0.73, 0.67], 128.);
    for i in 0..=10 {
        let x = -37.5 + 7.5 * i as f32;
        let p = run(f, x, 0., 4.529, 0.);
        p.box3(s, 0., 0., 0., 0.723, 4.69, 1.13, [0.625, 0.707, 0.676], 114.);
        if s.recording() {
            continue;
        }
        p.box3(s, 0., 0., 0., 0.831, 0.595, 1.257, INK, 3.);
        p.box3(s, 0., 1.84, 0., 0.73, 0.17, 1.14, ELECTRIC, 113.);
        p.box3(s, 0., 4.021, 0., 1.565, 0.54, 1.803, STEEL, 3.);
        if i < 10 {
            batten(s, run(f, x + 3.74, 4.356, -2.19, 0.), 2.46, if i % 4 == 0 { AMBER } else { TUBE });
            f.box3(s, x + 3.75, 0.013, 1.014, 7.497, 0.017, 0.48, OCHRE, 117.);
        }
    }
    if s.recording() {
        return;
    }
    f.box3(s, 0., 4.814, 5.48, 78., 0.29, 0.1, STEEL, 0.);
    f.box3(s, 0., 5.113, 5.48, 78., 0.1, 0.108, ELECTRIC, 0.);
    for side in [-1., 1.] {
        let p = run(f, side * 34.7, 3.18, -0.12, EAST * side);
        plate(s, p, if side > 0. { 6 } else { 7 }, 3.5, 1., false);
        for x in [-1.47, 1.47] {
            p.box3(s, x, 1., 0., 0.09, 0.47, 0.086, INK, 0.)
        }
    }
    for (i, x) in [-22., 4., 26.].into_iter().enumerate() {
        let p = run(f, x, 3.181, 6.263, 0.);
        p.box3(s, 0., 0., -0.72, 0.091, 1.58, 1.745, INK, 3.);
        for side in [-1., 1.] {
            plate(s, run(p, side * 0.063, 0.081, -0.48, side * EAST), [97, 91, 93][i], 1.39, 1.252, false);
        }
    }
}

fn station(s: &mut MeshStream) {
    for z in [8., 23.] {
        let f = Frame::new(-35., 0., z, 0., 1.);
        canopy(s, f, 17.63, 9., 4.31);
    }
    // West ticket office, looking out to the kerb beneath the railway.
    for x in [-41.13, -39.82, -35.24] {
        ticket(s, Frame::new(x, 0., 5.36, 0., 1.));
    }
    canopy(s, Frame::new(34., 0., -8., 0., 1.), 16., 18., 4.5);
    for x in [28.79, 30.08] {
        ticket(s, Frame::new(x, 0., -16.29, 0., 1.))
    }
    if !s.recording() {
        for (x, z, yaw, page) in [(-35., 12.539, 0., 14), (-35., 18.42, SOUTH, 6), (34., 1.026, 0., 14)] {
            let p = Frame::new(x, 2.991, z, yaw, 1.);
            p.box3(s, 0., 0., 0., 5.86, 1.648, 0.112, INK, 3.);
            plate(s, run(p, 0., 0.068, 0.082, 0.), page, 5.36, 1.512, false);
        }
    }
    for (x, z, yaw, page) in [(-30., 5.32, 0., 18), (38.38, -16.39, 0., 18), (-51., 52., 0., 21)] {
        let f = Frame::new(x, 0., z, yaw, 1.);
        f.box3(s, 0., 1.172, 0., 3.68, 2.41, 0.195, INK, 3.);
        if s.recording() {
            continue;
        }
        plate(s, run(f, 0., 1.245, 0.111, 0.), page, 3.51, 2.212, true);
        for side in [-1., 1.] {
            f.box3(s, side * 1.456, 3.51, 0., 0.105, 0.94, 0.107, STEEL, 3.);
        }
        batten(s, run(f, 0., 3.65, 0.116, 0.), 2.41, AMBER);
    }
}

pub(super) fn build(s: &mut MeshStream) {
    viaduct(s);
    subway(s);
    arcade(s);
    station(s);
    canopy(s, Frame::new(-53., 0., 53., 0., 1.), 17., 4.54, 4.41);
}
