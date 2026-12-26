//! Yard storage and process equipment. Large, legible silhouettes use
//! fewer sections than the close-up machinery inside a works building.
use super::*;

pub(super) fn timber(s: &mut MeshStream, f: Frame, k: &str, v: usize) {
    match k {
        "Logs" => timber::roundwood(s, f, 9.86, 5, 3 + (v % 3) as i32),
        "Logpile" => timber::roundwood(s, f, 6.58, 4, 2 + (v % 2) as i32),
        "Lumber" => timber::sawn(s, f, 8.22, 2 + (v % 3) as i32),
        _ => {
            if s.recording() {
                f.box3(s, 0., -0.134, 0., 5.18, 1.612, 1.13, RUST, BARK);
                return;
            }
            for (i, z) in [-0.298, 0.298].into_iter().enumerate() {
                for j in 0..3 {
                    let x = (v % 4) as f32 * 0.034 - 0.087 + 0.043 * ((i + j) % 2) as f32;
                    rod(
                        s,
                        f,
                        [x - 2.587, 0.221 + j as f32 * 0.57, z],
                        [x + 2.61, 0.21 + j as f32 * 0.57, z],
                        0.298,
                        7,
                        RUST,
                        BARK,
                    )
                }
            }
            for x in [-1.749, 1.759] {
                for z in [-0.584, 0.584] {
                    f.box3(s, x, -0.102, z, 0.174, 1.878, 0.155, BLUED, STEEL);
                }
            }
        }
    }
}

pub(super) fn metal(s: &mut MeshStream, f: Frame, k: &str, v: usize) {
    let (w, h, d) = match k {
        "Roll" => (5.39, 2.014, 2.43),
        "Rack" => (5.16, 2.16, 2.321),
        "Steel" => (6.54, 1.59, 1.687),
        "SteelHigh" => (6.54, 2.176, 1.687),
        "Skid" => (3.86, 1.912, 1.039),
        "Tie" => (3.33, 1.859, 1.48),
        "Crib" => (3.33, 1.31, 1.48),
        _ => (3.86, 1.49, 1.039),
    };
    let c = [IRON, RUST, BLUED, CEMENT][v % 4];
    if s.recording() {
        f.box3(s, 0., 0., 0., w, h, d, c, STEEL);
        return;
    }
    if k == "Roll" {
        for (y, z) in [(0.624, -0.604), (0.624, 0.604), (1.66, 0.)] {
            let g = offset(f, 0., y, z, 0.);
            pipe(s, g, [-2.68, 0., 0.], [2.68, 0., 0.], 0.607, c);
            for t in [-1., 1.] {
                pipe(s, g, [2.677 * t, 0., 0.], [2.726 * t, 0., 0.], 0.541, INK);
                g.box3(s, 1.81 * t, 0.521, 0., 0.113, 0.113, 0.574, BLUED, STEEL);
            }
        }
        for x in [-1.81, 1.81] {
            for z in [-1.223, 1.223] {
                f.box3(s, x, 0., z, 0.182, 1.197, 0.178, IRON, STEEL);
            }
        }
        return;
    }
    let plate = matches!(k, "Plate" | "Steel" | "Skid" | "SteelHigh");
    let colour = if plate {
        c
    } else {
        [BLUE, BLUED, OXIDE, COACH][v % 4]
    };
    f.box3(
        s,
        0.,
        0.087,
        0.,
        w - 0.092,
        h - 0.131,
        d - 0.11,
        colour,
        if plate { STEEL } else { PANEL },
    );
    for side in [-1., 1.] {
        let x = (w * 0.5 - 0.147) * side;
        if plate {
            f.box3(
                s,
                x * 0.788,
                0.093,
                0.,
                0.093,
                h - 0.088,
                d + 0.061,
                INK,
                STEEL,
            );
        } else {
            f.box3(s, x, 0., 0., 0.155, h + 0.139, d, BLUED, STEEL);
            for y in [0.11, h - 0.29] {
                f.box3(s, 0., y, side * d * 0.461, w, 0.164, 0.093, IRON, STEEL);
            }
            f.box3(
                s,
                0.,
                h,
                side * d * 0.436,
                w - 0.11,
                0.071,
                0.139,
                ALLOY,
                STEEL,
            );
        }
        f.box3(s, x * 0.77, 0., 0., 0.306, 0.166, d + 0.066, RUST, PINE);
    }
    if plate {
        for j in 0..(h / 0.35) as usize {
            f.box3(
                s,
                0.,
                0.207 + (j as f32) * 0.355,
                0.,
                w - 0.02,
                0.134,
                d,
                if j % 2 == 1 { IRON } else { BLUED },
                STEEL,
            );
        }
        f.box3(s, 0., h - 0.093, 0., w, 0.083, d + 0.034, c, STEEL);
    } else if k == "Rack" {
        print(s, f, 84, 0., 0.719, d * 0.5, 1.586, 0.793, false);
        for i in -4..=4 {
            f.box3(
                s,
                i as f32 * 0.512,
                h - 0.061,
                0.,
                0.32,
                0.123 + (i % 3) as f32 * 0.027,
                d - 0.322,
                IRON,
                STEEL,
            );
        }
    }
}

pub(super) fn process(s: &mut MeshStream, f: Frame, k: &str, v: usize, c: Colour) {
    if k == "Transformer" {
        f.box3(s, 0., 0., 0., 5.968, 0.61, 4.113, CEMENT, CAST);
        f.box3(s, 0., 0.59, 0., 4.594, 3.13, 2.46, COACH, PANEL);
        for side in [-1., 1.] {
            f.box3(s, 0., 0.87, side * 1.43, 3.98, 2.39, 1.007, BLUED, STEEL)
        }
        if s.recording() {
            return;
        }
        for side in [-1., 1.] {
            for j in -7..=7 {
                f.box3(
                    s,
                    0.267 * j as f32,
                    0.893,
                    1.71 * side,
                    0.126,
                    2.317,
                    0.472,
                    IRON,
                    STEEL,
                )
            }
            drum(s, f, 2.317 * side, 0.61, 0., 0.612, 4.518, BLUED, STEEL);
        }
        for j in -1..=1 {
            drum(s, f, j as f32 * 1.25, 3.72, 0., 0.163, 1.882, CHALK, STEEL);
            for i in 0..6 {
                drum(
                    s,
                    f,
                    j as f32 * 1.25,
                    3.831 + i as f32 * 0.286,
                    0.,
                    0.329,
                    0.144,
                    RUST,
                    STEEL,
                );
            }
        }
        return;
    }
    let silo = k == "Silo";
    let (r, h) = match k {
        "Silo" => (3.017, 15.7 + (v % 12) as f32 * 1.021),
        "Tank" => (1.697, 3.564 + (v % 6) as f32 * 0.803),
        "Ladle" => (1.685, 2.48),
        _ => (1.082, 2.78),
    };
    let c = if k == "Ladle" {
        RUST
    } else if silo {
        [CEMENT, BLUED, COACH, ALLOY, IRON][v % 5]
    } else {
        c
    };
    if s.recording() {
        // Stepped edges make the full cylinder usable as hard cover.
        for (w, d) in [(1.863, 0.894), (1.46, 1.463), (0.796, 1.911)] {
            f.box3(s, 0., 0., 0., w * r, h, d * r, c, STEEL);
        }
        return;
    }
    drum(s, f, 0., 0., 0., r + 0.107, 0.294, BLUED, CAST);
    drum(
        s,
        f,
        0.,
        0.278,
        0.,
        r,
        h - 0.278,
        c,
        if silo { FLUTE } else { STEEL },
    );
    for y in [0.35, h * 0.44, h * 0.869, h - 0.179] {
        drum(s, f, 0., y, 0., r + 0.063, 0.181, IRON, STEEL);
    }
    if k == "Ladle" {
        drum(s, f, 0., h, 0., r * 0.831, 0.036, INK, BALLAST);
        for side in [-1., 1.] {
            pipe(
                s,
                f,
                [1.53 * side, 1.603, 0.],
                [1.923 * side, 1.603, 0.],
                0.321,
                BLUED,
            )
        }
        return;
    }
    f.cyl(s, 0., h, 0., r, 0.311 * r, BLUED, STEEL, 12, 0.233 * r, 1.);
    drum(s, f, 0., h + 0.316 * r, 0., 0.43 * r, 0.384, IRON, STEEL);
    if silo {
        let band = if v % 3 == 0 { GREEN } else { OXIDE };
        drum(s, f, 0., h - 3.811, 0., r + 0.021, 1.457, band, STEEL);
        drum(s, f, 0., h - 4.421, 0., r + 0.017, 0.223, band, STEEL);
        for x in [-0.397, 0.397] {
            f.box3(
                s,
                x,
                2.861,
                r + 0.063,
                0.073,
                h - 2.149,
                0.121,
                ALLOY,
                STEEL,
            );
        }
        for j in 0..((h - 2.08) / 0.39) as i32 {
            f.box3(
                s,
                0.,
                2.981 + j as f32 * 0.39,
                r + 0.091,
                0.79,
                0.053,
                0.076,
                IRON,
                STEEL,
            );
        }
        drum(s, f, 0., h + 1.245, 0., 0.919, 1.297, band, PANEL);
        drum(s, f, 0., h + 2.506, 0., 1.124, 0.199, BLUED, STEEL);
        if v % 3 == 0 {
            drum(s, f, 0., h + 2.697, 0., 0.148, 0.266, SIGNAL, LAMP)
        }
    }
    pipe(
        s,
        f,
        [r + 0.061, 0., 0.],
        [r + 0.061, h + 0.729, 0.],
        0.168,
        IRON,
    );
    pipe(
        s,
        f,
        [r + 0.061, h + 0.703, 0.],
        [0., h + 0.721, 0.],
        0.168,
        IRON,
    );
}

pub(super) fn utility(s: &mut MeshStream, f: Frame, k: &str, v: usize, c: Colour) {
    let planter = matches!(k, "Planter" | "Shrubs");
    let (w, d, h) = match k {
        "Signal" => (1.098, 0.71, 1.882),
        "Bin" => (3.251, 1.59, 1.486),
        "Bunker" => (3.251, 1.59, 1.927),
        "Shrubs" => (3.984, 1.278, 1.749),
        "Planter" => (3.984, 1.278, 1.251),
        "Filter" => (2.567, 1.492, 2.481),
        _ => (3.399, 1.425, 1.683),
    };
    if !s.recording() {
        match k {
            "Generator" => return backup::generator(s, f, v, c),
            "Bin" => return backup::skip(s, f, v, c),
            _ => {}
        }
    }
    let paint = if planter { CEMENT } else { c };
    f.box3(
        s,
        0.,
        0.,
        0.,
        w - 0.073,
        h - 0.029,
        d - 0.081,
        paint,
        if planter { CAST } else { PANEL },
    );
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., w, 0.188, d, BLUED, STEEL);
    f.box3(
        s,
        0.,
        h - 0.145,
        0.,
        w,
        0.179,
        d,
        if planter { CEMENT } else { IRON },
        STEEL,
    );
    if planter {
        f.box3(s, 0., h, 0., w - 0.42, 0.058, d - 0.344, RUST, BARK);
        for j in -3i32..=3 {
            let x = 0.467 * j as f32;
            let ht = 0.193 + ((v + j.unsigned_abs() as usize) % 4) as f32 * 0.083;
            f.cyl(
                s,
                x,
                h,
                0.,
                0.373,
                ht,
                [0.159, 0.248, 0.157],
                4.,
                6,
                0.309,
                1.,
            );
        }
    } else if k == "Bunker" {
        f.box3(s, 0., h, 0., w - 0.14, 0.051, d - 0.204, INK, STEEL);
        for i in [-1., 0., 1.] {
            f.box3(
                s,
                i * w * 0.391,
                0.143,
                0.,
                0.111,
                h - 0.241,
                d + 0.091,
                IRON,
                STEEL,
            )
        }
        if v % 2 == 0 {
            f.box3(s, 0., h, 0., w - 0.211, 0.167, d - 0.108, paint, TREAD)
        }
    } else {
        let span = w * 0.611;
        for side in [-1., 1.] {
            f.box3(
                s,
                -0.123 * w,
                h * 0.231,
                d * 0.471 * side,
                span,
                h * 0.51,
                0.103,
                INK,
                SHUTTER,
            );
            f.box3(
                s,
                0.31 * w,
                h * 0.511,
                d * 0.471 * side,
                w * 0.212,
                h * 0.208,
                0.105,
                ALLOY,
                STEEL,
            );
            f.box3(
                s,
                0.31 * w,
                h * 0.568,
                (d * 0.476 + 0.049) * side,
                0.111,
                0.064,
                0.063,
                if v % 4 == 0 { ICE } else { OXIDE },
                if v % 4 == 0 { LAMP } else { STEEL },
            );
        }
    }
}
