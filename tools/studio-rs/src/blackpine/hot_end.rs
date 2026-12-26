//! The hot end, cold since the evacuation. Trace the last shift from
//! the isolated furnaces through the stranded slabs to the wheel press.
use super::*;
use super::{halls::Bay, plant::*};

// The cooling jacket has a refractory-lined opening. A pair of rams
// raised the steel shield. One stopped just short of the bottom dogs.
fn charge_door(s: &mut MeshStream, f: Frame, jammed: bool) {
    // The steel surround projects beyond the circular shell. Include the
    // sill and both uprights in bullet cover and the navigation footprint.
    if s.recording() {
        f.box3(s, 0., 0., 5.393, 7.992, 6.147, 1.124, INK, STEEL);
        return;
    }
    let soot = [0.039, 0.035, 0.043];
    let scale = [0.173, 0.159, 0.161];
    let refractory = [0.417, 0.297, 0.222];
    f.box3(s, 0., 1.16, 5.162, 6.107, 3.981, 0.315, soot, STEEL);
    f.box3(s, 0., 0.008, 5.304, 6.614, 1.024, 0.986, BLUED, CAST);
    f.box3(s, 0., 1.008, 5.344, 6.722, 0.214, 1.141, IRON, STEEL);
    f.box3(s, 0., 1.206, 5.571, 6.452, 0.132, 0.563, scale, BRICK);
    // Each brick has its own face, depth and soot line. Broken material
    // spills down over the lip only beneath the partly raised door.
    let gap = if jammed { 0.865 } else { 0. };
    for i in -7i32..=7 {
        let k = i as f32;
        let chip = ((i * i * 3 + i + 7) % 11) as f32;
        let x = k * 0.393;
        f.box3(
            s,
            x,
            1.268,
            5.577,
            0.381,
            0.138 + chip * 0.008,
            0.477 + chip * 0.014,
            tint(refractory, 0.54 + 0.064 * chip),
            BRICK,
        );
    }
    if jammed {
        // A low crust in the middle, two broken heaps against the jambs.
        // The irregular breaks leave a section of the brick sill exposed.
        for (i, (x, z, r, height, cap)) in [
            (-2.31, 5.517, 0.46, 0.48, 0.207),
            (-2.03, 5.598, 0.39, 0.651, 0.081),
            (-1.63, 5.443, 0.494, 0.268, 0.327),
            (-1.18, 5.57, 0.278, 0.183, 0.087),
            (-0.319, 5.623, 0.241, 0.167, 0.078),
            (0.149, 5.445, 0.453, 0.209, 0.267),
            (0.729, 5.501, 0.267, 0.198, 0.071),
            (1.218, 5.553, 0.534, 0.343, 0.257),
            (1.87, 5.476, 0.535, 0.603, 0.316),
            (2.271, 5.603, 0.381, 0.388, 0.206),
        ]
        .into_iter()
        .enumerate()
        {
            let g = offset(f, x, 1.347, z, 0.371 * i as f32);
            g.cyl(
                s,
                0.,
                0.,
                0.,
                r,
                height,
                if i % 3 == 1 { scale } else { INK },
                CAST,
                5,
                cap,
                1.,
            );
        }
        for (x, run, size) in [
            (-2.228, 0.573, 0.153),
            (1.188, 0.326, 0.181),
            (1.304, 0.416, 0.125),
        ] {
            f.cyl(
                s,
                x,
                1.46 - run,
                5.835,
                0.044,
                run,
                scale,
                CAST,
                5,
                size,
                1.,
            );
        }
    }
    let door = offset(f, 0., 1.438 + gap, 5.614, 0.);
    // Recessed inspection hatch, removable cooling panels and two
    // deep rails. Burnt primer survives on the ends of the runners.
    door.box3(s, 0., 0., -0.112, 5.714, 3.373, 0.276, INK, STEEL);
    for i in -3i32..=3 {
        let x = i as f32 * 0.798;
        let paint = if i.abs() == 3 {
            RUST
        } else if i == -2 && jammed {
            IRON
        } else {
            BLUED
        };
        door.box3(s, x, 0.146, 0.043, 0.771, 3.077, 0.118, paint, PANEL);
        door.box3(s, x - 0.327, 0.219, 0.129, 0.083, 2.938, 0.114, IRON, STEEL);
    }
    for (y, h, dye) in [
        (0.013, 0.251, scale),
        (0.655, 0.136, IRON),
        (2.596, 0.143, IRON),
        (3.111, 0.238, RUST),
    ] {
        door.box3(s, 0., y, 0.179, 5.844, h, 0.196, dye, STEEL);
        for i in -3..=3 {
            let x = i as f32 * 0.897;
            rod(
                s,
                door,
                [x, y + h * 0.5, 0.258],
                [x, y + h * 0.5, 0.322],
                0.052,
                6,
                ALLOY,
                STEEL,
            );
        }
    }
    for sign in [-1., 1.] {
        let x = sign * 2.917;
        for j in 0..9 {
            let t = ((j * 7 + 3) % 11) as f32;
            f.box3(
                s,
                sign * (2.669 + 0.005 * t),
                1.379 + j as f32 * 0.421,
                5.365,
                0.341,
                0.398,
                0.124 + 0.011 * t,
                tint(refractory, 0.66 + 0.058 * t),
                BRICK,
            );
        }
        f.box3(s, x, 1.347, 5.451, 0.424, 4.746, 0.434, IRON, STEEL);
        f.box3(s, x, 1.313, 5.706, 0.187, 4.779, 0.201, ALLOY, STEEL);
        f.box3(
            s,
            x + sign * 0.219,
            1.187,
            5.532,
            0.315,
            4.972,
            0.697,
            RUST,
            STEEL,
        );
        for h in [0.319, 2.729] {
            let x = sign * 2.865;
            door.box3(s, x, h, 0.211, 0.619, 0.346, 0.215, BLUED, STEEL);
            rod(
                s,
                door,
                [x, h + 0.176, 0.296],
                [x, h + 0.176, 0.38],
                0.131,
                8,
                IRON,
                STEEL,
            );
            rod(
                s,
                door,
                [x, h + 0.176, 0.352],
                [x, h + 0.176, 0.402],
                0.068,
                6,
                ALLOY,
                STEEL,
            );
        }
        // Gussets stop short of the inspection hatch.
        bar(
            s,
            door,
            [sign * 2.494, 0.775, 0.181],
            [sign * 1.239, 2.609, 0.181],
            0.118,
            IRON,
        );
        door.box3(
            s,
            sign * 1.125,
            0.753,
            0.15,
            0.157,
            1.854,
            0.169,
            IRON,
            STEEL,
        );
        // Flexible return hoses, pinned to the header at one end.
        let points = [
            [3.64, 3.02, 5.706],
            [3.872, 3.419, 5.761],
            [4.148, 4.349, 5.156],
            [4.107, 5.221, 5.309],
            [3.827, 5.803, 5.771],
            [3.19, 5.891, 5.787],
        ];
        for segment in points.windows(2) {
            let p = |[x, y, z]: [f32; 3]| [sign * x, y, z];
            pipe(s, f, p(segment[0]), p(segment[1]), 0.091, INK);
        }
    }
    door.box3(s, 0., 0.973, 0.158, 1.867, 1.392, 0.221, RUST, STEEL);
    door.box3(s, 0., 1.159, 0.272, 1.538, 1.021, 0.135, INK, STEEL);
    // Capped sight port with independently bolted flange and swing hinge.
    for (r, z, col) in [
        (0.469, 0.381, IRON),
        (0.357, 0.42, BLUED),
        (0.239, 0.451, soot),
    ] {
        rod(
            s,
            door,
            [0., 1.667, 0.313],
            [0., 1.667, z],
            r,
            12,
            col,
            STEEL,
        );
    }
    for i in 0..8 {
        let (y, x) = (SOUTH * 0.25 * i as f32).sin_cos();
        let p = |z| [x * 0.415, 1.667 + y * 0.415, z];
        rod(s, door, p(0.37), p(0.426), 0.041, 6, ALLOY, STEEL);
    }
    drum(s, door, 0.563, 1.294, 0.422, 0.068, 0.741, ALLOY, STEEL);
    door.box3(s, 0.45, 1.586, 0.422, 0.283, 0.148, 0.114, IRON, STEEL);
    // A locked-off isolator on the left post. The strip above it is
    // a work light on the hall supply, independent of the plant.
    f.box3(s, -3.62, 1.229, 5.654, 0.679, 0.979, 0.407, IRON, PANEL);
    f.box3(s, -3.62, 1.287, 5.864, 0.551, 0.851, 0.067, OXIDE, STEEL);
    rod(
        s,
        f,
        [-3.62, 1.767, 5.881],
        [-3.62, 1.767, 5.945],
        0.191,
        8,
        INK,
        STEEL,
    );
    f.box3(
        s, -3.62, 1.427, 5.962, 0.093, 0.423, 0.073, VERMILION, STEEL,
    );
    f.box3(s, -3.788, 1.332, 5.904, 0.141, 0.23, 0.04, SAND, STEEL);
    if jammed {
        batten(s, offset(f, -2.573, 6.017, 5.948, 0.), 2.28, ICE);
    }
}

pub(super) fn ladle(s: &mut MeshStream, f: Frame, full: bool) {
    f.cyl(s, 0., 0., 0., 1.327, 2.73, RUST, STEEL, 12, 1.644, 1.);
    if s.recording() {
        return;
    }
    drum(s, f, 0., 2.654, 0., 1.701, 0.2, INK, STEEL);
    drum(
        s,
        f,
        0.,
        2.86,
        0.,
        1.455,
        0.039,
        if full { [0.207, 0.184, 0.177] } else { INK },
        if full { CAST } else { STEEL },
    );
    for (r, y) in [(1.451, 0.33), (1.579, 1.56), (1.727, 2.414)] {
        drum(s, f, 0., y, 0., r, 0.176, IRON, STEEL);
    }
    for i in [-1., 1.] {
        f.box3(s, i * 1.57, 1.068, 0., 0.277, 1.34, 0.996, OXIDE, PANEL);
        pipe(
            s,
            f,
            [i * 1.59, 1.794, 0.],
            [i * 2.11, 1.794, 0.],
            0.327,
            IRON,
        );
    }
}

fn arc(s: &mut MeshStream, f: Frame, jammed: bool) {
    f.box3(s, 0., 0., 0., 9.99, 1.176, 9.99, BLUED, CAST);
    drum(s, f, 0., 1.151, 0., 4.948, 5.633, OXIDE, BRICK);
    f.box3(s, 0., 1.161, 4.173, 7.164, 4.681, 2.037, RUST, STEEL);
    f.cyl(s, 0., 6.778, 0., 5.386, 2.672, IRON, PANEL, 12, 3.164, 1.);
    for side in [-1., 1.] {
        f.box3(s, side * 5.34, 0., -1.76, 1.84, 8.348, 4.17, BLUED, PANEL);
        drum(s, f, side * 5.27, 8.15, -2.03, 0.77, 6.782, IRON, STEEL);
    }
    charge_door(s, f, jammed);
    if s.recording() {
        return;
    }
    // Water-cooled jacket and a thick refractory surround to the charge door.
    for (y, r) in [(1.13, 5.22), (4.71, 5.16), (6.14, 5.36)] {
        drum(s, f, 0., y, 0., r, 0.566, INK, STEEL)
    }
    for i in 2..=14 {
        let g = offset(f, 0., 0., 0., i as f32 * SOUTH / 8.);
        drum(
            s,
            g,
            0.,
            1.684,
            4.983,
            0.135,
            4.762,
            if i % 3 == 0 { IRON } else { RUST },
            STEEL,
        );
    }
    for side in [-1., 1.] {
        let x = side * 3.66;
        f.box3(s, x, 0., 4.91, 0.723, 6.15, 1.271, INK, STEEL);
        drum(s, f, x, 2.419, 5.588, 0.196, 3.998, CEMENT, STEEL);
        drum(
            s,
            f,
            x,
            0.254,
            5.588,
            0.277,
            2.733,
            if jammed { OXIDE } else { IRON },
            STEEL,
        );
        f.box3(
            s,
            side * 5.27,
            7.701,
            -1.376,
            2.174,
            0.56,
            4.041,
            HAZARD,
            STEEL,
        );
        pipe(
            s,
            f,
            [side * 5.27, 7.391, -0.02],
            [side * 5.27, 12.6, -0.02],
            0.218,
            OXIDE,
        );
        pipe(
            s,
            f,
            [side * 5.27, 12.6, -0.02],
            [side * 5.27, 12.6, -4.27],
            0.218,
            OXIDE,
        );
    }
    f.box3(s, 0., 6.203, 4.871, 8.93, 0.595, 2.48, BLUED, TREAD);
    stripe(s, offset(f, 0., 6.251, 6.119, 0.), 8.631, 0.315);
    // Tilting furnace, three suspended graphite columns and their feed rack.
    for i in [-1., 0., 1.] {
        let z = if i == 0. { -1.824 } else { 0.846 };
        drum(s, f, i * 1.712, 8.449, z, 0.713, 8.644, INK, STEEL);
        for j in 0..4 {
            drum(
                s,
                f,
                i * 1.712,
                9.501 + 1.54 * j as f32,
                z,
                0.753,
                0.358,
                IRON,
                STEEL,
            )
        }
        f.box3(
            s,
            i * 1.712,
            14.91 - i,
            0.,
            1.383,
            0.901,
            10.256,
            BLUED,
            STEEL,
        );
        f.box3(s, i * 1.712, 14.7 - i, z, 1.747, 1.282, 1.88, SAND, PANEL);
    }
    f.box3(s, 0., 13.95, -4.181, 12.17, 1.146, 2.613, IRON, STEEL);
    // Flue hood with a large elbow behind the electrodes.
    pipe(s, f, [0., 7.8, -3.29], [0., 9.417, -6.796], 1.371, RUST);
    drum(s, f, 0., 9.43, -6.629, 1.426, 17.611, IRON, STEEL);
    for y in [9.81, 13.336, 19.27, 23.84] {
        drum(s, f, 0., y, -6.629, 1.556, 0.352, INK, STEEL)
    }
}

fn melt(s: &mut MeshStream, b: Bay) {
    let o = |x, z, a| offset(b.f, x, 0.077, z, a);
    arc(s, o(-16., -1., -EAST), true);
    arc(s, o(21., -11., 0.), false);
    crane(s, b, 6., 9., HAZARD);
    for (x, z, yaw, page) in [
        (-31., -7., EAST, 49),
        (-24., 8., -EAST, 50),
        (38., -6., SOUTH, 54),
        (1., 15., 0., 49),
    ] {
        control(s, o(x, z, yaw), page, BLUED);
    }
    for (x, z, load) in [
        (-42., 9., false),
        (-10., 13., false),
        (6., 2., true),
        (13., 1., false),
        (33., 12., false),
        (16., 10., false),
        (-37., -15., false),
    ] {
        ladle(s, o(x, z, if load { EAST } else { 0. }), load);
    }
    for x in [-43., -34., -14., -5., 25., 42.] {
        let g = o(x, 20., 0.);
        drum(
            s,
            g,
            0.,
            0.,
            0.,
            2.77,
            4.633,
            if x < 0. { RUST } else { IRON },
            STEEL,
        );
        if !s.recording() {
            g.cyl(s, 0., 4.611, 0., 2.836, 2.741, INK, PANEL, 12, 0.86, 1.);
            drum(s, g, 0., 7.289, 0., 0.562, 3.13, BLUED, STEEL);
            for y in [0.12, 2.11, 4.266] {
                drum(s, g, 0., y, 0., 2.814, 0.183, ALLOY, STEEL)
            }
        }
    }
    pipe(
        s,
        b.f,
        [-46., 10.276, 20.],
        [45., 10.276, 20.],
        0.671,
        OXIDE,
    );
    for &(x, z, w) in &[
        (-45., -5., 4.1),
        (-16., -18., 4.9),
        (3., -7., 4.2),
        (32., 6., 4.),
        (40., -20., 6.4),
        (0., -20., 7.1),
        (-26., 13., 4.87),
    ] {
        locker(s, o(x, z, 0.), w, if z > 0. { GREEN } else { IRON });
    }
    for (x, z) in [
        (-37., 3.),
        (-6., -9.),
        (20., 18.),
        (41., -9.),
        (28., -21.),
        (-31., -20.),
        (7., -15.),
        (47., 9.),
    ] {
        bins(s, o(x, z, SOUTH * 0.12), 4, IRON);
    }
    // Oblique slag screens break sightlines on the charging floor.
    for (x, z, yaw) in [
        (-36., -2.9, 0.478),
        (-29., 4.4, -0.387),
        (-12., -11., 0.35),
        (23., 4.6, -0.63),
        (7., -5.5, 0.31),
    ] {
        let f = o(x, z, yaw);
        f.box3(s, 0., 0., 0., 5.72, 1.27, 0.96, CEMENT, CAST);
        if !s.recording() {
            stripe(s, offset(f, 0., 0.83, 0.49, 0.), 5.612, 0.274)
        }
    }
}

fn caster(s: &mut MeshStream, b: Bay) {
    let o = |x, z, yaw| offset(b.f, x, 0.077, z, yaw);
    // A clear break across the line at x=1 lets two loading routes meet.
    for (x, w) in [(-12., 20.), (14., 20.)] {
        let f = o(x, -3.4, 0.);
        conveyor(s, f, w, 3.151, true);
        f.box3(
            s,
            0.,
            1.17,
            0.,
            w - 1.31,
            0.422,
            1.54,
            if x < 0. { IRON } else { RUST },
            STEEL,
        );
        if !s.recording() {
            // Dark scale along the exposed edge of the last billet.
            for j in -5..=5 {
                let g = offset(f, j as f32 * 1.683, 1.574, 0., 0.);
                let depth = ((j * j * 5 + j + 7) % 11) as f32;
                g.box3(
                    s,
                    0.,
                    0.,
                    0.,
                    1.649,
                    0.041 + depth * 0.006,
                    1.347 + depth * 0.014,
                    tint(BLUED, 0.66 + depth * 0.07),
                    STEEL,
                );
            }
        }
    }
    for i in [-20., -13., -6., 9., 18.] {
        let g = o(i, -3.4, 0.);
        for side in [-2.42, 2.42] {
            g.box3(s, 0., 0., side, 2.26, 3.12, 1.04, IRON, PANEL);
            drum(s, g, 0., 3.07, side, 0.369, 1.517, ALLOY, STEEL);
        }
        g.box3(s, 0., 4.441, 0., 2.648, 0.943, 6.48, OXIDE, STEEL);
        g.box3(s, 0., 2.733, 0., 1.56, 1.812, 3.684, BLUED, STEEL);
        if !s.recording() {
            pipe(s, g, [0., 2.16, -2.687], [0., 2.16, 2.687], 0.569, ALLOY);
            stripe(s, offset(g, 0., 4.568, 3.258, 0.), 2.552, 0.582);
            drum(s, g, 0., 5.39, 0., 0.561, 4.04, OXIDE, STEEL);
        }
    }
    pipe(s, b.f, [-22., 9.127, -3.4], [23., 9.127, -3.4], 0.778, IRON);
    crane(s, b, 0.5, -4.5, HAZARD);
    for x in [-22., -7., 8., 21.] {
        control(s, o(x, 5.4, SOUTH), 50, COACH);
        if x < 10. {
            coil(s, o(x + 4., 8.6, -0.14), 1.71, ALLOY)
        }
        bins(s, o(x + 2., -11.9, 0.), 4, OXIDE);
    }
    ladle(s, o(-24., 8., 0.), false);
    locker(s, o(22., 9.6, 0.), 5., BLUE);
}

pub(super) fn wheel(s: &mut MeshStream, f: Frame, levels: i32) {
    if s.recording() {
        drum(s, f, 0., 0., 0., 1.08, levels as f32 * 0.376, IRON, STEEL);
        return;
    }
    for n in 0..levels {
        let y = n as f32 * 0.376;
        drum(s, f, 0., y, 0., 1.037, 0.317, IRON, STEEL);
        for (r, dy, c) in [
            (1.12, 0., BLUED),
            (0.883, 0.309, INK),
            (0.416, 0.313, ALLOY),
            (0.174, 0.317, INK),
        ] {
            drum(s, f, 0., y + dy, 0., r, 0.059, c, STEEL);
        }
    }
}
fn press(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 8.72, 1.329, 6.297, IRON, PANEL);
    f.box3(s, 0., 1.32, 0., 5.383, 0.546, 4.037, BLUED, STEEL);
    wheel(s, offset(f, 0., 1.87, 0., 0.), 1);
    for side in [-1., 1.] {
        let x = side * 3.625;
        f.box3(s, x, 1.326, 0., 1.388, 9.51, 5.218, GREEN, PANEL);
        for sign in [-1., 1.] {
            drum(s, f, x, 1.34, 2.596 * sign, 0.43, 8.977, ALLOY, STEEL);
            drum(s, f, x, 1.34, 2.596 * sign, 0.549, 2.239, BLUED, STEEL);
        }
    }
    f.box3(s, 0., 9.017, 0., 9.48, 2.317, 5.998, COACH, PANEL);
    drum(s, f, 0., 5.68, 0., 1.655, 6.573, ALLOY, STEEL);
    f.box3(s, 0., 5.279, 0., 5.61, 1.151, 4.523, INK, STEEL);
    if s.recording() {
        return;
    }
    for sign in [-1., 1.] {
        stripe(
            s,
            offset(
                f,
                0.,
                5.407,
                sign * 2.278,
                if sign < 0. { SOUTH } else { 0. },
            ),
            5.491,
            0.693,
        );
        batten(
            s,
            offset(
                f,
                0.,
                9.324,
                sign * 3.042,
                if sign < 0. { SOUTH } else { 0. },
            ),
            4.302,
            HOT,
        );
    }
    for (r, c) in [(2.541, BLUED), (2.189, OXIDE), (1.72, INK), (0.731, IRON)] {
        let t = 5.16 - 0.17 * r;
        pipe(s, f, [4.172, 9.58, 0.], [t, 9.58, 0.], r, c);
    }
    plaque(s, offset(f, 0., 9.794, 3.047, 0.), 15, 1.281, false);
}
fn forge(s: &mut MeshStream, b: Bay) {
    let o = |x, z, yaw| offset(b.f, x, 0.077, z, yaw);
    press(s, o(-32., -3., EAST));
    press(s, o(2., -6., 0.));
    press(s, o(36., 4., -EAST));
    crane(s, b, -15., -7., OXIDE);
    crane(s, b, 23., 11., HAZARD);
    for (x, z, w) in [
        (-45., 9., 14.),
        (-20., -4., 11.),
        (15., -6., 12.),
        (35., -12., 12.),
        (5., 11., 13.),
    ] {
        let g = o(x, z, 0.);
        conveyor(s, g, w, 2.924, true);
        for i in -1..=1 {
            wheel(s, offset(g, i as f32 * 3.52, 1.168, 0., 0.), 1)
        }
    }
    for (x, z) in [
        (-51., -6.),
        (-23., 7.),
        (-9., -12.),
        (6., 3.),
        (31., 12.),
        (48., -8.),
    ] {
        control(s, o(x, z, if z > 0. { SOUTH } else { 0. }), 54, BLUE);
    }
    for (x, z, n) in [
        (-53., -16., 4),
        (-41., -11., 6),
        (-19., -17., 3),
        (-37., 16., 4),
        (-24., 14., 7),
        (-11., 13., 5),
        (-1., 16., 4),
        (14., -14., 4),
        (23., 0., 6),
        (20., 13., 4),
        (48., 3., 4),
        (43., 17., 5),
        (49., -15., 4),
    ] {
        for i in 0..3 {
            let g = if i == 2 {
                o(x, z + 2.51, 0.)
            } else {
                o(x + i as f32 * 2.51, z, 0.)
            };
            wheel(s, g, n - i);
        }
    }
    for (x, z) in [
        (-15., 5.),
        (-29., -14.),
        (-6., 3.),
        (34., -4.),
        (13., 5.),
        (50., 13.),
    ] {
        pallet(s, o(x, z, 0.141), 2);
    }
}

// The staggered tops are visible across the whole railway cut. The lower
// stage sits behind the dry side of the hall and above the bridge crane.
fn stack(s: &mut MeshStream, x: f32, z: f32, top: f32, r: f32) {
    let f = Frame::new(x, 0., z, 0., FAR);
    let mut base = 22.;
    let mut radius = r;
    while base < top {
        let h = (top - base).min(8.);
        let outer = radius - h * 0.017;
        let coat = if top - base < 26. && top - base > 8. {
            CHALK
        } else {
            OXIDE
        };
        f.cyl(s, 0., base, 0., radius, h, coat, STEEL, 16, outer, FAR);
        f.cyl(
            s,
            0.,
            base,
            0.,
            radius + 0.092,
            0.29,
            BLUED,
            STEEL,
            16,
            radius + 0.092,
            FAR,
        );
        for t in [-0.44, 0.44] {
            f.box3(s, t, base, r + 0.141, 0.123, h, 0.123, INK, STEEL);
        }
        for i in 0..12 {
            let y = base + i as f32 * 0.66;
            if y < top {
                f.box3(s, 0., y, r + 0.151, 0.903, 0.071, 0.077, IRON, STEEL);
            }
        }
        base += h;
        radius = outer;
    }
    for h in [top - 4., 46.] {
        f.cyl(
            s,
            0.,
            h,
            0.,
            r + 0.826,
            0.456,
            BLUED,
            STEEL,
            16,
            r + 0.826,
            FAR,
        );
        for j in 0..16 {
            let g = f.local(0., h, 0., j as f32 * SOUTH / 8., FAR);
            g.box3(s, 0., 0., r + 0.707, 0.075, 1.502, 0.075, INK, STEEL);
            g.box3(
                s,
                0.,
                1.428,
                r + 0.711,
                (r + 0.89) * 0.417,
                0.107,
                0.102,
                HAZARD,
                STEEL,
            );
            if j % 4 == 0 {
                g.box3(s, 0., 1.539, r + 0.709, 0.372, 0.57, 0.379, SIGNAL, LAMP)
            }
        }
    }
    f.cyl(
        s,
        0.,
        top,
        0.,
        radius + 0.09,
        0.291,
        INK,
        STEEL,
        16,
        radius + 0.167,
        FAR,
    );
}
fn scrubber(s: &mut MeshStream) {
    if s.recording() {
        return;
    }
    let f = Frame::new(119., 0., -203., 0., FAR);
    for (x, h, r) in [(-24., 86., 3.667), (0., 108., 4.853), (21., 76., 3.865)] {
        stack(s, 119. + x, -203., h, r);
        f.box3(s, x, 25., 0., 12.76, 12.132, 11.871, IRON, FLUTE);
        f.box3(s, x, 32.37, 0., 13.661, 3.024, 12.227, BLUED, SHUTTER);
        for z in [-4.742, 4.742] {
            for i in [-1., 1.] {
                f.box3(s, x + i * 6.343, 24.89, z, 0.688, 12.612, 0.712, INK, STEEL)
            }
        }
        let g = offset(f, x, 26.412, 6.127, 0.);
        for j in -3..=3 {
            g.box3(
                s,
                j as f32 * 1.18,
                0.,
                0.,
                0.918,
                4.001,
                0.214,
                COACH,
                WIRED,
            )
        }
        let pipe_run = |s: &mut MeshStream, a, b| pipe(s, f, a, b, 1.538, CEMENT);
        pipe_run(s, [x, 36., 0.], [x + 8.5, 41., 0.]);
        pipe_run(s, [x + 8.5, 41., 0.], [x + 8.5, 41., 18.]);
        pipe_run(s, [x + 8.5, 41., 18.], [x + 8.5, 27.7, 18.]);
    }
    f.box3(s, 0., 30.916, -1.81, 52., 1.702, 4.78, OXIDE, STEEL);
    // The covered ladle bridge and the return feed over the quench lane.
    let g = Frame::new(172., 0., -182., 0., FAR);
    g.box3(s, 0., 13.54, 0., 28., 1.22, 7.17, INK, STEEL);
    g.box3(s, 0., 14.75, 0., 28., 4.23, 6.401, IRON, FLUTE);
    for i in [-1., 1.] {
        g.box3(s, 0., 15.79, i * 3.274, 27., 2.279, 0.263, BLUED, WIRED);
        for j in -4..=4 {
            let x = j as f32 * 3.;
            g.box3(s, x, 13.606, i * 3.538, 0.274, 5.113, 0.352, OXIDE, STEEL);
        }
    }
}
fn return_pipe(s: &mut MeshStream) {
    for (x, r) in [(119., 0.968), (121.37, 0.697), (123.134, 0.562)] {
        let g = Frame::new(x, 0., -133., 0., 1.);
        for h in [9.381, 11.216] {
            pipe(
                s,
                g,
                [0., h, -27.],
                [0., h, 31.],
                r,
                if h < 11. { IRON } else { OXIDE },
            );
        }
    }
    for z in [-152.8, -132.4, -115.] {
        let g = at(121., z, 0.);
        for side in [-1., 1.] {
            g.box3(s, side * 3.11, 0., 0., 0.462, 12.31, 0.632, BLUED, STEEL);
            bar(s, g, [side * 3.11, 5.735, 0.], [0., 8.329, 0.], 0.263, IRON);
        }
        g.box3(s, 0., 8.137, 0., 7.145, 0.357, 0.984, IRON, STEEL);
    }
}

pub(super) fn build(s: &mut MeshStream, b: Bay) {
    match b.index {
        2 => melt(s, b),
        3 => caster(s, b),
        4 => forge(s, b),
        _ => return,
    }
}
pub(super) fn skyline(s: &mut MeshStream) {
    scrubber(s);
    return_pipe(s);
}
