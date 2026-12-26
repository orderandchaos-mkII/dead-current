//! After shift change. All detail is attached to a recorded locker, sink,
//! table or vehicle. Low personal belongings stay inside the work area.
//! The table pass runs once stock has reserved the searchable counters.
use super::*;
use crate::mesh_builder::aftermath::newsprint;

fn boot(s: &mut MeshStream, f: Frame, c: Colour) {
    f.box3(s, 0., 0., 0.073, 0.147, 0.037, 0.307, INK, 0.);
    f.box3(s, 0., 0.035, 0.074, 0.133, 0.073, 0.294, c, 0.);
    f.box3(s, 0., 0.064, 0.161, 0.136, 0.058, 0.098, tint(c, 1.32), 0.);
    f.cyl(s, 0., 0.073, 0., 0.086, 0.219, c, 0., 7, 0.092, 1.);
    drum(s, f, 0., 0.285, 0., 0.085, 0.013, INK, 0.);
    for i in 0..3 {
        f.box3(
            s,
            0.,
            i as f32 * 0.031 + 0.13,
            0.082,
            0.073,
            0.013,
            0.022,
            SAND,
            0.,
        );
    }
}

// The hook pulls the neck up, the sleeves fall in front and the hem hangs
// a little lower on the loaded pocket side. Individual folds are geometry.
fn coat(s: &mut MeshStream, f: Frame, paint: Colour, oilskin: bool) {
    let pt = |i: usize, j: usize| {
        let (w, h, r, drift) = [
            (0.059, 0., 0.032, 0.),
            (0.217, -0.143, 0.072, -0.009),
            (0.174, -0.479, 0.089, 0.032),
            (0.187, -0.698, 0.101, 0.013),
            (0.223, if oilskin { -1.066 } else { -0.859 }, 0.119, -0.018),
        ][j];
        let k = i % 10;
        let (sn, cs) = (k as f32 * 2. * SOUTH / 10.).sin_cos();
        let slack = if j > 1 && k % 2 == 0 { 0.761 } else { 1. };
        let hem = if j == 4 { 0.059 * sn + 0.019 * cs } else { 0. };
        f.pt(w * sn * slack + drift, h + hem, 0.072 + cs * r * slack)
    };
    for j in 0..4 {
        for i in 0..10 {
            let col = if i % 3 == 1 {
                tint(paint, 0.743)
            } else {
                paint
            };
            s.quad(
                pt(i, j),
                pt(i, j + 1),
                pt(i + 1, j + 1),
                pt(i + 1, j),
                col,
                0.,
                1.,
                None,
            );
        }
    }
    let tape = if oilskin { ALLOY } else { tint(paint, 1.46) };
    bar(
        s,
        f,
        [0., -0.055, 0.119],
        [0.016, -0.721, 0.193],
        0.016,
        INK,
    );
    for side in [-1., 1.] {
        let a = [side * 0.151, -0.156, 0.077];
        let b = [side * 0.212, -0.443, 0.152];
        let c = [side * 0.149, -0.772, 0.207];
        rod(s, f, a, b, 0.083, 7, tint(paint, 0.879), 0.);
        rod(s, f, b, c, 0.073, 7, paint, 0.);
        rod(
            s,
            f,
            [side * 0.17, -0.662, 0.189],
            [side * 0.162, -0.701, 0.198],
            0.08,
            7,
            tape,
            0.,
        );
        bar(
            s,
            f,
            [0., -0.163, 0.136],
            [side * 0.107, -0.072, 0.116],
            0.039,
            tint(paint, 1.247),
        );
    }
    f.box3(
        s,
        0.083,
        -0.513,
        0.151,
        0.136,
        0.183,
        0.079,
        tint(paint, 0.87),
        0.,
    );
    f.box3(s, 0.083, -0.381, 0.172, 0.157, 0.055, 0.063, tape, 0.);
}

pub(super) fn peg(s: &mut MeshStream, f: Frame, w: f32, variant: usize) {
    if s.recording() {
        return;
    }
    // The face of the pressed doors sits at +0.581, the vent at +0.61.
    let n = (w / 0.739).round() as usize;
    let x = |i: usize| (i as f32 + 0.5) * w / n as f32 - w * 0.5;
    let main = 1 + variant % (n - 2);
    for i in 0..n {
        let g = offset(f, x(i), 1.802, 0.614, 0.);
        if (i + variant) % 4 == 1 && i != main {
            continue;
        }
        g.box3(s, 0., -0.046, 0., 0.122, 0.187, 0.079, IRON, STEEL);
        g.box3(s, 0., -0.023, 0.068, 0.036, 0.048, 0.165, ALLOY, STEEL);
        g.box3(s, 0., 0.013, 0.134, 0.051, 0.071, 0.049, ALLOY, STEEL);
        if i == main || (i + variant) % 5 == 0 {
            let k = (variant + 2 * i) % 5;
            let dye = [HAZARD, BLUE, [0.672, 0.361, 0.156], COACH, ALLOY][k];
            coat(s, offset(g, 0., 0.048, 0.107, 0.), dye, k == 0 || k == 2);
        } else if (i + variant) % 3 == 0 {
            // Damp bath towel doubled over the peg.
            let mut last = None;
            for (j, weight) in [0.65, 1.13, 0.88, 1.23, 0.84].into_iter().enumerate() {
                let u = (j as f32 - 2.) * 0.078;
                let top = g.pt(u * 0.17, 0.041 - u.abs(), 0.126);
                let hem = g.pt(u, -0.836 + u * 0.397, weight * 0.163);
                if let Some((a, b)) = last {
                    s.quad(a, b, hem, top, tint(CHALK, weight * 0.744), 0., 1., None);
                }
                last = Some((top, hem));
            }
        }
    }
    if variant % 3 != 2 {
        boot(s, offset(f, x(main) - 0.177, 0.013, 0.719, -0.134), RUST);
        boot(s, offset(f, x(main) + 0.076, 0.013, 0.744, 0.323), RUST);
    }
}

pub(super) fn soap(s: &mut MeshStream, f: Frame, key: usize) {
    if s.recording() {
        return;
    }
    let x = if key % 2 == 1 { -0.57 } else { 0.607 };
    // Keep the overflow, spout and dish separate from the basin.
    f.box3(s, x, 1.065, 0.311, 0.196, 0.038, 0.132, BLUED, STEEL);
    f.box3(s, x, 1.101, 0.312, 0.132, 0.064, 0.082, SAND, 0.);
    drum(s, f, x, 1.064, 0.523, 0.072, 0.165, CHALK, 0.);
    drum(s, f, x, 1.154, 0.523, 0.079, 0.033, BLUE, 0.);
    for i in [-1., 1.] {
        bar(
            s,
            f,
            [x, 1.181, 0.52],
            [x + 0.044 * i, 1.359, 0.525],
            0.015,
            if i > 0. { VERMILION } else { COACH },
        );
    }
    // One cloth stranded half over the sink lip.
    let u = if key % 2 == 1 { 1.31 } else { -1.41 };
    let p = |a, y, z| f.pt(a + u, y, z);
    for j in 0..4 {
        let a = j as f32 * 0.101;
        let b = a + 0.101;
        let g = |t: f32| 0.748 + 0.039 * (t * 31.).cos();
        let colour = tint(ICE, if j % 2 == 0 { 0.498 } else { 0.697 });
        s.quad(
            p(a, 1.158, 0.252 + a * 0.22),
            p(a, 1.117, g(a)),
            p(b, 1.117, g(b)),
            p(b, 1.158, 0.252 + b * 0.22),
            colour,
            0.,
            1.,
            None,
        );
        s.quad(
            p(a, 1.117, g(a)),
            p(a, 0.797 - a * 0.31, g(a) + 0.054),
            p(b, 0.797 - b * 0.31, g(b) + 0.054),
            p(b, 1.117, g(b)),
            colour,
            0.,
            1.,
            None,
        );
    }
}

// Thermal flask, enamel mug and a paper sleeve of cutlery.
fn mug(s: &mut MeshStream, f: Frame, c: Colour) {
    drum(s, f, 0., 0., 0., 0.058, 0.109, c, STEEL);
    drum(s, f, 0., 0.101, 0., 0.063, 0.021, CHALK, STEEL);
    drum(s, f, 0., 0.117, 0., 0.052, 0.011, RUST, 0.);
    for (a, b) in [
        ([0.047, 0.092, 0.], [0.102, 0.084, 0.]),
        ([0.102, 0.084, 0.], [0.102, 0.039, 0.]),
        ([0.102, 0.039, 0.], [0.043, 0.024, 0.]),
    ] {
        bar(s, f, a, b, 0.014, c);
    }
}

fn flask(s: &mut MeshStream, f: Frame, c: Colour) {
    drum(s, f, 0., 0., 0., 0.076, 0.312, c, STEEL);
    drum(s, f, 0., 0.009, 0., 0.082, 0.043, BLUED, STEEL);
    drum(s, f, 0., 0.225, 0., 0.081, 0.052, ALLOY, STEEL);
    drum(s, f, 0., 0.303, 0., 0.051, 0.045, INK, STEEL);
    f.box3(s, 0.086, 0.106, 0., 0.057, 0.152, 0.042, INK, STEEL);
}

pub(super) fn serving(s: &mut MeshStream, f: Frame, w: f32) {
    if w > 1.4 {
        mug(s, offset(f, -0.843, 0., 0.256, 0.637), BLUE);
        mug(s, offset(f, 0.163, 0., 0.232, -EAST), CHALK);
        let used = offset(f, 0.846, 0., 0.077, 0.158);
        for i in 0..4 {
            drum(
                s,
                used,
                0.,
                i as f32 * 0.031,
                0.,
                0.126,
                0.025,
                if i == 1 { COACH } else { CHALK },
                STEEL,
            );
        }
        used.box3(s, 0., 0.126, 0., 0.044, 0.015, 0.226, IRON, STEEL);
    } else {
        mug(s, offset(f, -0.375, 0., 0.098, 0.273), CHALK);
        mug(s, offset(f, 0.37, 0., -0.113, 1.826), GREEN);
    }
}

fn mess_tin(s: &mut MeshStream, f: Frame, paint: Colour) {
    f.box3(s, 0., 0., 0., 0.273, 0.059, 0.361, paint, STEEL);
    f.box3(s, 0., 0.048, 0., 0.249, 0.028, 0.336, BLUED, STEEL);
    f.box3(s, 0., 0.039, -0.157, 0.188, 0.293, 0.041, paint, STEEL);
    f.box3(s, 0., 0.184, -0.131, 0.096, 0.041, 0.019, SAND, STEEL);
    for i in 0..3 {
        let g = offset(f, (i as f32 - 1.) * 0.059, 0.072, 0.072, i as f32 * 0.061);
        g.box3(s, 0., 0., 0., 0.046, 0.092, 0.139, SAND, 0.);
        g.box3(s, 0., 0.082, 0., 0.054, 0.032, 0.147, RUST, 0.);
    }
    bar(
        s,
        f,
        [0.125, 0.046, -0.061],
        [0.221, 0.043, -0.054],
        0.012,
        ALLOY,
    );
    bar(
        s,
        f,
        [0.213, 0.044, -0.058],
        [0.218, 0.049, 0.12],
        0.012,
        ALLOY,
    );
    bar(
        s,
        f,
        [0.215, 0.041, 0.113],
        [0.128, 0.046, 0.114],
        0.012,
        ALLOY,
    );
}

fn tray(s: &mut MeshStream, f: Frame, c: Colour, left: bool) {
    let p = offset(f, 0., 0., 0., if left { -0.127 } else { 0.089 });
    p.box3(s, 0., 0., 0., 0.323, 0.025, 0.432, c, 0.);
    drum(s, p, 0., 0.025, -0.039, 0.131, 0.025, CHALK, STEEL);
    drum(
        s,
        p,
        0.,
        0.043,
        -0.039,
        0.106,
        0.011,
        if left { RUST } else { CEMENT },
        0.,
    );
    for i in 0..3 {
        let a = i as f32 * 2.28;
        if i == 1 && !left {
            continue;
        }
        p.box3(
            s,
            a.cos() * 0.064,
            0.053,
            -0.039 + a.sin() * 0.058,
            0.043,
            0.032,
            0.036,
            SAND,
            0.,
        );
    }
    p.box3(s, 0.016, 0.024, 0.132, 0.183, 0.014, 0.019, ALLOY, STEEL);
    p.box3(s, -0.068, 0.029, 0.135, 0.056, 0.017, 0.045, ALLOY, STEEL);
}

// This is deliberately a late pass. The same booth can carry a dynamic
// search or a discarded meal. Its role in the raid takes precedence.
pub(crate) fn breaks(s: &mut MeshStream, world: &SolvedScene, reserved: impl Fn(f32, f32) -> bool) {
    let start = s.verts.len();
    for b in &world.buildings {
        let Some(o) = b.occupant else { continue };
        let code = o.door_code();
        let mut serial = 0;
        for p in b
            .interior_props
            .iter()
            .filter(|p| p.asset_id == "diner-booth")
        {
            if reserved(p.wx, p.wz) || (p.scale - 1.).abs() > 0.01 {
                continue;
            }
            let f = Frame::new(p.wx, b.base_y + p.y + 0.779, p.wz, p.angle, 1.);
            let k = serial;
            serial += 1;
            if k > 0 && (k % 4 == 2 || k % 7 == 4) {
                continue;
            }
            let trim = if world.highcross {
                RUBINE
            } else if code.starts_with('A') {
                GREEN
            } else {
                BLUE
            };
            match (k + if code.starts_with('A') { 1 } else { 0 }) % 5 {
                0 => {
                    tray(s, offset(f, -0.159, 0., 0.035, 0.), trim, true);
                    flask(s, offset(f, 0.208, 0., -0.281, 0.299), COACH);
                    mug(s, offset(f, 0.121, 0., 0.273, -0.374), CHALK);
                    newsprint(s, offset(f, -0.067, 0., 0.394, 0.11), RUBINE, false);
                }
                1 => {
                    mess_tin(s, offset(f, -0.069, 0., 0.011, 0.088), trim);
                    mug(s, offset(f, 0.197, 0., -0.269, EAST), CHALK);
                    flask(s, offset(f, -0.232, 0., -0.311, 0.086), OXIDE);
                }
                2 => {
                    tray(s, offset(f, 0.156, 0., 0.111, 0.), COACH, false);
                    tray(s, offset(f, -0.164, 0., -0.003, 0.), trim, true);
                }
                3 => {
                    newsprint(s, offset(f, 0.015, 0., 0.221, EAST + 0.141), trim, true);
                    mug(s, offset(f, -0.237, 0., -0.154, 0.729), GREEN);
                    mug(s, offset(f, 0.16, 0., -0.227, -0.309), CHALK);
                }
                _ => {
                    flask(s, offset(f, -0.176, 0., -0.092, 0.168), trim);
                }
            }
        }
    }
    // The stand-alone Highcross pack uses the shared metal finish.
    if world.highcross {
        for v in &mut s.verts[start..] {
            if v.mat == STEEL {
                v.mat = 3.;
            }
        }
    }
}

// Tool roll on the wing, one spanner out on the cloth. Both prongs of
// the open jaw sit at separate angles to the shank.
fn spanner(s: &mut MeshStream, f: Frame, length: f32, c: Colour) {
    f.box3(s, 0., 0., 0., length, 0.019, 0.036, c, 3.);
    for side in [-1., 1.] {
        let end = offset(
            f,
            side * length * 0.5,
            0.,
            0.,
            if side > 0. { 0. } else { SOUTH },
        );
        for dir in [-1., 1.] {
            let tine = offset(end, 0.027, 0., 0.024 * dir, -0.438 * dir);
            tine.box3(s, 0., 0., 0., 0.076, 0.026, 0.023, c, 3.);
        }
    }
}

pub(super) fn motor(s: &mut MeshStream, f: Frame, repair: bool) {
    // Valve cover and plug wells. Lines turn down between the block and
    // the old air cleaner. The leads disappear beneath the distributor.
    f.box3(s, -0.064, 1.549, 1.957, 0.358, 0.122, 0.713, BLUED, STEEL);
    f.box3(s, -0.071, 1.663, 1.957, 0.273, 0.038, 0.655, ALLOY, STEEL);
    for i in 0..4 {
        let z = 1.706 + i as f32 * 0.166;
        drum(s, f, 0.027, 1.691, z, 0.033, 0.041, INK, STEEL);
        crate::landmarks::duct(
            s,
            &[
                f.pt(0.027, 1.716, z),
                f.pt(0.115, 1.753, z),
                f.pt(0.242, 1.685, z + 0.053),
                f.pt(0.414, 1.403, 1.837),
            ],
            0.014,
            RUST,
        );
    }
    drum(s, f, -0.127, 1.677, 1.766, 0.063, 0.072, HAZARD, STEEL);
    drum(s, f, -0.493, 1.279, 1.894, 0.184, 0.21, BLUED, STEEL);
    drum(s, f, -0.493, 1.469, 1.894, 0.199, 0.066, IRON, STEEL);
    pipe(
        s,
        f,
        [-0.479, 1.389, 2.016],
        [-0.285, 1.39, 2.273],
        0.098,
        INK,
    );
    f.box3(s, 0., 1.264, 2.498, 1.297, 0.219, 0.115, INK, SHUTTER);
    f.box3(s, 0., 1.482, 2.498, 1.304, 0.039, 0.127, IRON, STEEL);
    drum(s, f, 0.344, 1.509, 2.497, 0.056, 0.044, ALLOY, STEEL);
    bar(
        s,
        f,
        [-0.626, 1.366, 2.351],
        [-0.611, 2.184, 1.511],
        0.023,
        HAZARD,
    );
    f.box3(s, 0.534, 1.264, 2.104, 0.296, 0.258, 0.422, INK, PANEL);
    f.box3(s, 0.534, 1.512, 2.104, 0.311, 0.031, 0.446, ALLOY, STEEL);
    for sign in [-1., 1.] {
        drum(
            s,
            f,
            0.534 + sign * 0.092,
            1.531,
            2.217,
            0.032,
            0.071,
            if sign < 0. { OXIDE } else { INK },
            STEEL,
        );
        bar(
            s,
            f,
            [0.534 + sign * 0.092, 1.573, 2.217],
            [0.534 + sign * 0.103, 1.45, 2.407],
            0.027,
            if sign < 0. { VERMILION } else { BLUED },
        );
    }
    if !repair {
        return;
    }
    // The mat folds over the painted wing and hangs clear of the wheel.
    let p = |x, y, z| f.pt(x, y, z);
    for i in 0..5 {
        let z = 1.646 + i as f32 * 0.162;
        let h = |z: f32| 0.921 - 0.109 * (z * 29.).sin();
        let x = |z: f32| -1.078 + 0.026 * (z * 22.).cos();
        let c = if i % 2 == 1 { COACH } else { tint(COACH, 1.267) };
        let u = z + 0.162;
        s.quad(
            p(-1.064, 1.411, z),
            p(-1.064, 1.411, u),
            p(-0.704, 1.411, u),
            p(-0.704, 1.411, z),
            c,
            0.,
            1.,
            None,
        );
        s.quad(
            p(-1.064, 1.411, z),
            p(x(z), h(z), z),
            p(x(u), h(u), u),
            p(-1.064, 1.411, u),
            c,
            0.,
            1.,
            None,
        );
    }
    spanner(
        s,
        offset(f, -0.881, 1.425, 2.095, EAST - 0.369),
        0.289,
        ALLOY,
    );
    spanner(s, offset(f, -0.751, 1.426, 1.873, EAST), 0.202, CEMENT);
    // Flexible inspection lamp clipped to the open bonnet.
    crate::landmarks::duct(
        s,
        &[
            p(0.599, 1.317, 1.638),
            p(0.641, 1.981, 1.693),
            p(0.61, 2.278, 1.639),
            p(0.231, 2.251, 1.604),
        ],
        0.025,
        INK,
    );
    f.box3(s, 0.033, 2.147, 1.581, 0.516, 0.142, 0.109, BLUED, STEEL);
    f.box3(s, 0.031, 2.153, 1.637, 0.413, 0.093, 0.078, ICE, LAMP);
}

pub(super) fn chassis(s: &mut MeshStream, f: Frame) {
    for z in [-1.738, 1.733] {
        pipe(s, f, [-0.983, 0.291, z], [0.983, 0.291, z], 0.081, BLUED);
        f.box3(s, 0., 0.145, z, 0.403, 0.292, 0.296, IRON, PANEL);
    }
    pipe(s, f, [0., 0.214, -1.84], [0., 0.214, 1.758], 0.079, RUST);
    for side in [-1., 1.] {
        f.box3(
            s,
            side * 0.764,
            0.162,
            0.,
            0.114,
            0.153,
            4.792,
            BLUED,
            STEEL,
        );
    }
    pipe(
        s,
        f,
        [-0.472, 0.233, -2.697],
        [-0.472, 0.233, 1.627],
        0.065,
        IRON,
    );
    rod(
        s,
        f,
        [-0.472, 0.213, -1.498],
        [-0.472, 0.213, -0.444],
        0.126,
        7,
        CEMENT,
        STEEL,
    );
}
