//! The requisition line. The checkpoint's moving panels and controls remain
//! part of the game. Fixed inspection gantries span only the hard shoulders.
use super::*;

pub(super) fn roofs() -> impl Iterator<Item = [f32; 5]> {
    plan()
        .towers
        .iter()
        .map(|&[x, z, _]| [x, z, 6.68, 6.68, 0.])
}

pub(super) fn cordon(s: &mut MeshStream) {
    for (i, &[x, z, q]) in plan().towers.iter().enumerate() {
        let f = at(x, z, q * EAST);
        tower(
            s,
            f,
            if i == 1 || i == 5 {
                17.1
            } else if i == 7 {
                19.4
            } else {
                12.3
            },
            i,
        );
    }
    for [x, z, ..] in plan().gates {
        let f = at(x, z, if z < 80. { SOUTH } else { 0. });
        for side in [-1., 1.] {
            f.box3(s, side * 2.61, 0., 0., 0.67, 6.14, 0.77, CEMENT, CAST);
        }
        f.box3(s, 0., 5.88, 0., 7.61, 0.57, 4.22, OLIVE, PANEL);
        if s.recording() {
            continue;
        }
        for side in [-1., 1.] {
            let g = offset(f, 2.612 * side, 0., 0., 0.);
            g.box3(s, 0., 0.46, 0., 0.743, 0.67, 0.814, BLUED, STEEL);
            stripe(s, offset(g, 0., 0.589, 0.417, 0.), 0.73, 0.429);
            g.box3(s, 0., 6.36, 0., 0.187, 2.84, 0.183, BLUED, STEEL);
            beacon(s, offset(g, 0., 9.19, 0., 0.));
            let h = offset(f, 0., 0., 0., if side > 0. { 0. } else { SOUTH });
            plaque(s, offset(h, 0., 4.018, 0.223, 0.), 85, 3.42, false);
            h.box3(s, 0., 6.12, 2.072, 7.594, 0.267, 0.169, INK, STEEL);
            h.box3(s, 0., 6.162, 2.162, 7.445, 0.104, 0.061, VERMILION, LAMP);
            batten(s, offset(h, 0., 5.649, 1.797, 0.), 3.32, ICE);
            for j in [-1., 1.] {
                bar(
                    s,
                    h,
                    [j * 2.563, 4.41, 0.243],
                    [j * 2.563, 5.97, 1.94],
                    0.143,
                    IRON,
                );
            }
        }
    }
}

fn beacon(s: &mut MeshStream, f: Frame) {
    drum(s, f, 0., 0., 0., 0.142, 0.148, INK, STEEL);
    drum(s, f, 0., 0.14, 0., 0.114, 0.248, SIGNAL, LAMP);
}

fn tower(s: &mut MeshStream, f: Frame, h: f32, i: usize) {
    // A locked cast stair well, with open space under the walk-around deck.
    f.box3(s, 0., 0., 0., 3.35, h, 3.35, [0.36, 0.39, 0.361], CAST);
    for a in [-1., 1.] {
        for b in [-1., 1.] {
            f.box3(s, 2.69 * a, 0., 2.69 * b, 0.38, h, 0.38, OLIVE, STEEL);
            f.box3(s, 2.69 * a, 0., 2.69 * b, 0.74, 1.17, 0.74, CEMENT, CAST);
        }
    }
    f.box3(s, 0., h - 0.41, 0., 6.741, 0.647, 6.741, BLUED, PANEL);
    f.box3(s, 0., h + 0.21, 0., 4.27, 2.97, 4.27, OLIVE, FLUTE);
    if s.recording() {
        return;
    }
    for j in 0..4 {
        let g = offset(f, 0., 0., 0., EAST * j as f32);
        for k in 0..2 {
            let y = 3.36 + (h - 3.81) * k as f32 * 0.5;
            let top = y + (h - 3.81) * 0.5;
            g.box3(s, 0., y, 2.661, 5.55, 0.294, 0.235, BLUED, STEEL);
            for sign in [-1., 1.] {
                bar(
                    s,
                    g,
                    [-2.64 * sign, y, 2.651],
                    [2.64 * sign, top, 2.67],
                    0.097,
                    OLIVE,
                );
            }
        }
        // Shallow splayed window with an eyebrow. The beacon is visible
        // beyond the tree line. Floods point down into the compound.
        g.box3(s, 0., h + 1.324, 2.136, 4.177, 1.467, 0.125, INK, STEEL);
        g.box3(
            s,
            0.,
            h + 1.422,
            2.203,
            4.081,
            1.23,
            0.041,
            if (i + j) % 5 == 0 {
                [0.996, 0.631, 0.267]
            } else {
                [0.121, 0.257, 0.277]
            },
            if (i + j) % 5 == 0 { LAMP } else { WIRED },
        );
        for u in [-1., 0., 1.] {
            g.box3(
                s,
                u * 1.123,
                h + 1.369,
                2.214,
                0.084,
                1.343,
                0.137,
                OLIVE,
                STEEL,
            );
            g.box3(
                s,
                u * 3.227,
                h + 0.211,
                3.235,
                0.081,
                1.17,
                0.081,
                ALLOY,
                STEEL,
            );
        }
        g.box3(s, 0., h + 0.285, 3.21, 6.513, 0.339, 0.095, OLIVE, PANEL);
        for y in [0.81, 1.347] {
            g.box3(s, 0., h + y, 3.231, 6.59, 0.082, 0.076, IRON, STEEL)
        }
        g.box3(s, 0., h + 2.777, 2.369, 4.623, 0.166, 0.84, BLUED, STEEL);
        if j == 0 || j == 3 {
            let light = offset(g, 0., h - 0.568, 3.391, 0.);
            for side in [-1., 1.] {
                light.box3(s, 0.53 * side, 0., 0., 0.962, 0.517, 0.443, INK, STEEL);
                light.box3(
                    s,
                    0.53 * side,
                    0.072,
                    0.223,
                    0.784,
                    0.373,
                    0.067,
                    if i % 3 == 0 { HOT } else { ICE },
                    LAMP,
                );
            }
        }
        if j == 2 {
            g.box3(s, 0., 0., 1.679, 1.33, 2.53, 0.179, BLUED, STEEL);
            g.box3(s, 0., 0.067, 1.77, 1.132, 2.36, 0.055, OLIVE, PANEL);
            g.box3(s, -0.447, 1.012, 1.817, 0.214, 0.077, 0.069, ALLOY, STEEL);
            batten(s, offset(g, 0., 2.634, 1.79, 0.), 1.1, HOT);
        } else {
            g.box3(s, 0., 2.769, 1.685, 3.359, 0.267, 0.067, OXIDE, STEEL);
            if j == 0 {
                plaque(s, offset(g, 0., 0.878, 1.721, 0.), 85, 2.79, false)
            }
        }
    }
    f.box3(s, 0., h + 3.133, 0., 5.419, 0.26, 5.419, BLUED, PANEL);
    f.box3(s, 0., h + 3.376, 0., 5.308, 0.136, 5.308, OLIVE, STEEL);
    let aerial = offset(f, 1.54, h + 3.42, -1.64, 0.);
    drum(s, aerial, 0., 0., 0., 0.093, 5.1, IRON, STEEL);
    beacon(s, offset(aerial, 0., 5.08, 0., 0.));
    for j in 0..4 {
        let y = 2.042 + j as f32 * 0.672;
        aerial.box3(
            s,
            0.,
            y,
            0.,
            2.114 - j as f32 * 0.372,
            0.06,
            0.078,
            IRON,
            STEEL,
        );
    }
    let g = offset(f, -0.875, h + 3.698, 0.867, 0.27 + i as f32 * 0.6);
    pipe(s, g, [0., 0., 0.], [0., 1.39, 0.], 0.123, ALLOY);
    pipe(s, g, [0., 1.36, -0.18], [0., 1.394, 0.43], 0.917, BLUED);
    pipe(s, g, [0., 1.393, 0.422], [0., 1.411, 0.451], 0.84, ALLOY);
    pipe(s, g, [0., 1.416, 0.431], [0., 1.522, 0.929], 0.107, INK);
}

pub(super) fn post(s: &mut MeshStream, f: Frame, k: &str) {
    let (w, d, c) = match k {
        "Post" => (2.95, 2.47, OLIVE),
        "Station" => (3.971, 2.58, GREEN),
        _ => (3.645, 2.68, BLUED),
    };
    f.box3(s, 0., 0., 0., w, 3.14, d, c, FLUTE);
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., w + 0.317, 0.357, d + 0.326, CEMENT, CAST);
    f.box3(s, 0., 3.103, 0., w + 0.46, 0.253, d + 0.547, INK, STEEL);
    f.box3(
        s,
        0.,
        3.264,
        0.,
        w + 0.481,
        0.161,
        d + 0.566,
        if k == "Station" { HOT } else { OXIDE },
        PANEL,
    );
    for j in [-1., 0., 1.] {
        let g = offset(f, 0., 0., 0., j * EAST);
        let (a, b) = if j == 0. { (w, d * 0.5) } else { (d, w * 0.5) };
        g.box3(s, 0., 1.211, b, a - 0.33, 1.499, 0.175, INK, STEEL);
        g.box3(
            s,
            0.,
            1.317,
            b + 0.081,
            a - 0.52,
            1.283,
            0.072,
            BLUED,
            WIRED,
        );
        for x in [-0.151, 0.151] {
            g.box3(s, x * a, 1.289, b + 0.098, 0.067, 1.333, 0.099, c, STEEL)
        }
        g.box3(
            s,
            0.,
            1.163,
            b + 0.084,
            a - 0.282,
            0.126,
            0.353,
            ALLOY,
            STEEL,
        );
        if j == 0. {
            batten(s, offset(g, 0., 2.871, b + 0.19, 0.), w - 0.48, ICE)
        } else if k != "Station" {
            plaque(s, offset(g, 0., 0.44, b + 0.055, 0.), 85, 1.282, false)
        }
    }
    f.box3(s, -0.48, 0.099, -d * 0.5, 1.227, 2.572, 0.145, BLUED, STEEL);
    f.box3(
        s,
        -0.48,
        1.289,
        -d * 0.5 - 0.07,
        0.779,
        1.107,
        0.084,
        INK,
        WIRED,
    );
    drum(s, f, 0.82, 3.412, 0., 0.076, 2.6, IRON, STEEL);
    beacon(s, offset(f, 0.82, 5.989, 0., 0.));
}

pub(super) fn screen(s: &mut MeshStream, f: Frame, k: &str, v: usize) {
    let (w, d, h) = match k {
        "Barrier" => (3.23, 0.49, 1.28),
        "Block" => (2.121, 0.74, 1.34),
        "Rail" => (4.19, 0.347, 1.22),
        "Screen" => (4.19, 0.347, 1.878),
        "Return" => (3.23, 0.49, 1.973),
        _ => (5.64, 0.296, 2.359),
    };
    let fence = matches!(k, "Fence" | "Screen");
    let c = if fence {
        [GREEN, OLIVE, COACH, RUST][v % 4]
    } else {
        tint(CEMENT, 0.76 + (v % 5) as f32 * 0.053)
    };
    f.box3(
        s,
        0.,
        -0.21,
        0.,
        w,
        h + 0.21,
        d,
        c,
        if fence { FLUTE } else { CAST },
    );
    if s.recording() {
        return;
    }
    f.box3(s, 0., -0.08, 0., w + 0.092, 0.382, d + 0.14, BLUED, CAST);
    f.box3(
        s,
        0.,
        h - 0.111,
        0.,
        w + 0.053,
        0.127,
        d + 0.052,
        if v % 9 == 0 { OXIDE } else { IRON },
        STEEL,
    );
    for side in [-1., 1.] {
        if fence {
            f.box3(
                s,
                (w * 0.5 - 0.116) * side,
                0.,
                0.,
                0.196,
                h + 0.232,
                d + 0.16,
                BLUED,
                STEEL,
            );
        } else {
            let g = offset(f, side * w * 0.342, h - 0.28, 0., 0.);
            g.box3(
                s,
                0.,
                0.,
                0.,
                0.195,
                0.16,
                d + 0.033,
                if v % 2 == 1 { CHALK } else { HAZARD },
                STEEL,
            );
        }
        if matches!(k, "Barrier" | "Return") {
            stripe(
                s,
                offset(
                    f,
                    0.,
                    h - 0.57,
                    side * (d * 0.5 + 0.014),
                    if side > 0. { 0. } else { SOUTH },
                ),
                w - 0.107,
                0.247,
            );
        }
    }
}
