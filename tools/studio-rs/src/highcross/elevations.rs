//! Exterior elevations above the playable podiums. Group service equipment
//! at real floor intervals. In elevation space +Z faces the street and
//! all heights are world metres, including the upper mesh cell at 48 m.
use super::{blocks::rise, *};
use crate::vista_builder::DISTANT;

const STONE: Dye = [0.546, 0.558, 0.568];
const ZINC: Dye = [0.355, 0.429, 0.457];
const SOOT: Dye = [0.087, 0.115, 0.158];
const CERAMIC: Dye = [0.717, 0.724, 0.683];

fn face(f: Frame, x: f32, z: f32, yaw: f32) -> Frame {
    f.local(x, 0., z, yaw, DISTANT)
}

// A sunk screen already has a solid backing. Retain the light and shade on
// the sides and underside of its hood without six faces per window detail.
fn panel(s: &mut MeshStream, f: Frame, x: f32, y: f32, z: f32, w: f32, h: f32, col: Dye, mat: f32) {
    let p = |dx, dy| f.pt(x + dx, y + dy, z);
    s.quad(
        p(-w * 0.5, 0.),
        p(w * 0.5, 0.),
        p(w * 0.5, h),
        p(-w * 0.5, h),
        col,
        mat,
        DISTANT,
        None,
    );
}

fn grille_bay(
    s: &mut MeshStream,
    f: Frame,
    x: f32,
    bottom: f32,
    width: f32,
    height: f32,
    shade: Dye,
) {
    f.box3(
        s,
        x,
        bottom,
        0.119,
        width + 0.29,
        height + 0.169,
        0.932,
        STEEL,
        124.,
    );
    panel(
        s,
        f,
        x,
        bottom + 0.112,
        0.613,
        width,
        height - 0.059,
        INK,
        124.,
    );
    let fins = (height / 0.417).round().clamp(3., 8.) as usize;
    for i in 0..fins {
        let y = bottom + height * (i as f32 + 0.27) / fins as f32;
        // Thick tilted blades catch the sky along the lip.
        let p = |u, dy, dz| f.pt(x + u, y + dy, dz);
        let a = width * 0.496;
        s.quad(
            p(-a, 0., 0.861),
            p(a, 0., 0.861),
            p(a, 0.169, 0.607),
            p(-a, 0.169, 0.607),
            shade,
            124.,
            DISTANT,
            None,
        );
        panel(s, f, x, y - 0.089, 0.864, width * 0.993, 0.097, ZINC, 124.);
    }
    for i in 1..((width / 3.4).ceil() as usize) {
        let u = x + width * (i as f32 / (width / 3.4).ceil() - 0.5);
        f.box3(
            s,
            u,
            bottom + 0.073,
            0.765,
            0.099,
            height + 0.018,
            0.312,
            STEEL,
            124.,
        );
    }
    f.box3(
        s,
        x,
        bottom + height + 0.051,
        0.41,
        width + 0.57,
        0.263,
        1.496,
        shade,
        123.,
    );
}

// A concrete stair drum cut open on the long side. Both flights rise to
// half-landings behind the outer frame. The bars and the glass have their
// own depth so the diagonal reads even from under the building.
fn stair(s: &mut MeshStream, f: Frame, base: f32, top: f32, width: f32, accent: Dye, key: usize) {
    let count = ((top - base) / 3.31).round().max(2.) as usize;
    let floor = (top - base) / count as f32;
    let end = width * 0.5;
    rise(
        s,
        f,
        0.,
        0.362,
        width + 0.37,
        1.434,
        base - 0.312,
        top + 0.742,
        STONE,
        123.,
    );
    rise(
        s,
        f,
        0.,
        1.124,
        width - 0.446,
        0.199,
        base,
        top + 0.223,
        SOOT,
        124.,
    );
    for side in [-1., 1.] {
        rise(
            s,
            f,
            side * (end - 0.066),
            1.22,
            0.423,
            1.185,
            base - 0.22,
            top + 0.284,
            CERAMIC,
            123.,
        );
        rise(
            s,
            f,
            side * (end - 0.359),
            1.489,
            0.177,
            0.31,
            base - 0.11,
            top + 0.416,
            STEEL,
            124.,
        );
    }
    for j in 0..count {
        let y = base + floor * j as f32;
        let warm = (j * 7 + key) % 10 == 2;
        let glass = if warm {
            [0.553, 0.298, 0.132]
        } else if (j + key) % 5 == 0 {
            [0.187, 0.415, 0.433]
        } else {
            [0.164, 0.284, 0.359]
        };
        panel(
            s,
            f,
            0.,
            y + 0.062,
            1.255,
            width - 0.751,
            floor - 0.157,
            glass,
            if warm { 127. } else { 124. },
        );
        // The return flight is set back from the nearer stringer.
        for side in [-1., 1.] {
            let z = if side < 0. { 1.317 } else { 1.451 };
            let offset = if side < 0. { floor * 0.5 } else { 0. };
            let half = width * 0.32;
            for (dy, h, dye) in [(0., 0.217, ZINC), (0.846, 0.077, STEEL)] {
                let bottom = y + offset + dy;
                let a = bottom + if side < 0. { floor * 0.5 } else { 0. };
                let b = bottom + if side > 0. { floor * 0.5 } else { 0. };
                s.quad(
                    f.pt(-half, a, z),
                    f.pt(half, b, z),
                    f.pt(half, b + h, z),
                    f.pt(-half, a + h, z),
                    dye,
                    124.,
                    DISTANT,
                    None,
                );
            }
        }
        panel(
            s,
            f,
            width * 0.373,
            y + floor * 0.5,
            1.48,
            width * 0.212,
            0.241,
            STONE,
            123.,
        );
        let main = (j + key) % 4 == 0;
        f.box3(
            s,
            0.,
            y - 0.104,
            1.476,
            width + 0.088,
            if main { 0.427 } else { 0.201 },
            if main { 0.876 } else { 0.428 },
            if main { STONE } else { STEEL },
            123.,
        );
        if main {
            panel(
                s,
                f,
                0.,
                y - 0.041,
                1.942,
                width + 0.029,
                0.237,
                accent,
                124.,
            );
        }
    }
    rise(
        s,
        f,
        0.142,
        1.597,
        0.103,
        0.153,
        base + 0.086,
        top + 0.029,
        INK,
        124.,
    );
    f.box3(
        s,
        0.,
        top + 0.052,
        0.943,
        width + 0.889,
        0.672,
        2.347,
        STONE,
        123.,
    );
    f.box3(
        s,
        0.,
        base - 0.572,
        0.723,
        width + 0.624,
        0.489,
        2.454,
        STEEL,
        124.,
    );
}

// Pipe banks taper at the service floors. The deeper hood and counterweight
// housing on the roof are visible above the street even at a low angle.
fn riser(s: &mut MeshStream, f: Frame, base: f32, top: f32, w: f32, key: usize, accent: Dye) {
    let span = top - base;
    let n = (span / 10.9).round().max(1.) as usize;
    rise(s, f, 0., 0.303, w, 1.235, base, top + 0.847, ZINC, 123.);
    rise(
        s,
        f,
        0.,
        0.936,
        w * 0.771,
        0.229,
        base + 0.162,
        top + 0.426,
        INK,
        124.,
    );
    for (i, (u, size, col)) in [
        (-0.239, 0.19, STONE),
        (0., 0.148, STEEL),
        (0.191, 0.104, accent),
    ]
    .into_iter()
    .enumerate()
    {
        let inset = if i == 1 && n > 2 { span / n as f32 } else { 0. };
        rise(
            s,
            f,
            u * w,
            1.111,
            w * size,
            w * size * 0.841,
            base + 0.274 + inset,
            top + 0.273,
            col,
            124.,
        );
    }
    let step = span / n as f32;
    for j in 0..n {
        let y = base + j as f32 * step;
        let heavy = (j + key) % 3 == 0;
        f.box3(
            s,
            0.,
            y + 0.068,
            1.088,
            w + 0.133,
            if heavy { 0.604 } else { 0.271 },
            1.482,
            if heavy { STONE } else { STEEL },
            123.,
        );
        if heavy {
            panel(s, f, 0., y + 0.147, 1.849, w * 0.81, 0.308, accent, 124.);
        }
        if step > 5. {
            f.box3(
                s,
                0.,
                y + step * 0.54,
                1.353,
                w * 0.918,
                0.20,
                0.555,
                ZINC,
                124.,
            );
        }
    }
    f.box3(
        s,
        0.,
        base - 0.36,
        0.375,
        w + 0.651,
        0.514,
        2.221,
        STEEL,
        123.,
    );
    f.box3(
        s,
        0.,
        top + 0.228,
        0.759,
        w + 0.334,
        1.412,
        2.231,
        STONE,
        123.,
    );
    panel(s, f, 0., top + 0.597, 1.908, w * 0.782, 0.731, INK, 124.);
}

// Fire stairs face along the avenue, lift machinery faces the service
// lane. Avoid the 03 turn on the marked cheek and the skybridge landing.
pub(super) fn civic(
    s: &mut MeshStream,
    f: Frame,
    w: f32,
    d: f32,
    base: f32,
    top: f32,
    records: bool,
) {
    for side in [-1., 1.] {
        let short = face(f, 0., side * d * 0.5, if side > 0. { 0. } else { SOUTH });
        let hero = (side > 0.) == records;
        let leg = if records { -1. } else { 1. };
        if hero {
            let core = face(short, leg * (w * 0.5 - 6.71), 0.486, 0.);
            if records {
                stair(s, core, base + 1.192, top + 0.463, 5.858, RUBINE, 7);
            } else {
                riser(s, core, base + 1.192, top + 0.48, 4.812, 4, ELECTRIC);
            }
            for y in [21., 54., 87.] {
                // Refrigeration plant on the technical storeys has a
                // continuous intake at one end and a smaller exhaust.
                let upper = face(short, -leg * 2.171, 0.109, 0.);
                grille_bay(s, upper, 0., y + 1.97, 9.33, 2.127, ZINC);
                grille_bay(s, upper, -leg * 7.854, y + 1.98, 4.311, 2.104, STONE);
            }
        } else {
            stair(
                s,
                face(short, 4.254, 0.443, 0.),
                base + 0.989,
                top - 0.303,
                5.121,
                if records { RUBINE } else { ELECTRIC },
                4,
            );
            riser(
                s,
                face(short, -w * 0.5 + 3.8, 0.517, 0.),
                base + 1.163,
                top + 0.321,
                3.815,
                2,
                ZINC,
            );
        }
        // Cross the long return only on the outer street. The bridge
        // needs a plain landing, with visible tie-ins on either side.
        let east = face(f, side * w * 0.5, 0., side * EAST);
        let alley = (side < 0.) == records;
        if alley {
            riser(
                s,
                face(east, 2.664, 0.259, 0.),
                base + 1.074,
                top + 0.269,
                5.481,
                8,
                if records { RUBINE } else { ZINC },
            );
        }
        for y in [21., 54., 87.] {
            let head = face(east, if alley { -5.795 } else { 1.67 }, 0.113, 0.);
            grille_bay(
                s,
                head,
                0.,
                y + 1.743,
                if alley { 7.897 } else { d * 0.436 },
                2.506,
                ZINC,
            );
        }
    }
}

// Lifts, cooling rooms and stairs alternate along the public-works walls.
// The intervals are divided from the measured span, including 4 m deep
// switch houses and the 177 m west retaining wing.
fn service_front(s: &mut MeshStream, f: Frame, w: f32, base: f32, roof: f32, key: usize) {
    let span = roof - base;
    if span < 4.2 || w < 3.6 {
        return;
    }
    let accent = [RUBINE, ZINC, ELECTRIC, TEAL, ZINC][key % 5];
    let bays = (w / 23.).round().max(1.) as usize;
    let pitch = w / bays as f32;
    for i in 0..bays {
        let k = key + 5 * i;
        let centre = (i as f32 + 0.5) * pitch - w * 0.5;
        let side = if k % 2 == 0 { 1. } else { -1. };
        let step = (pitch * 0.5 - 4.11).min(pitch * 0.244).max(0.);
        let x = centre + side * step;
        let g = face(f, x, 0., 0.);
        let wid = (pitch * 0.435).clamp(2.53, 5.14).min(pitch - 1.04);
        let cap = roof - 0.226 - (k % 4) as f32 * 0.215;
        if k % 3 == 1 && span > 10.4 && wid > 3.3 {
            stair(s, g, base + 0.947, cap, wid, accent, k);
        } else if span > 8.8 {
            riser(s, g, base + 0.831, cap, wid, k, accent);
        } else {
            grille_bay(
                s,
                g,
                0.,
                base + 1.074,
                wid - 0.522,
                (span * 0.38).min(2.43),
                STONE,
            );
        }
        let usable = (pitch * 0.5 + step - wid * 0.5 - 2.369).min(pitch * 0.648);
        if usable < 3.29 {
            continue;
        }
        let x = centre - side * (pitch * 0.5 - 1.263 - usable * 0.5);
        let courses = ((span - 1.4) / 10.).round().max(1.) as usize;
        let height = (span - 1.6) / courses as f32;
        for j in 0..courses {
            let y = base + 1.044 + j as f32 * height;
            if (k + 2 * j) % 4 == 1 && height > 5.5 {
                // A small glazed control gallery over the switch room.
                f.box3(s, x, y + 0.739, 0.598, usable, 3.833, 1.895, STONE, 123.);
                panel(
                    s,
                    f,
                    x,
                    y + 1.168,
                    1.567,
                    usable - 0.802,
                    2.693,
                    STEEL,
                    126.,
                );
                f.box3(
                    s,
                    x,
                    y + 4.122,
                    0.953,
                    usable + 0.245,
                    0.38,
                    1.808,
                    ZINC,
                    124.,
                );
                f.box3(
                    s,
                    x,
                    y + 0.364,
                    0.713,
                    usable + 0.353,
                    0.62,
                    1.941,
                    STEEL,
                    124.,
                );
            } else {
                let bank = (usable * if j == 0 { 0.81 } else { 0.579 }).max(2.68);
                grille_bay(
                    s,
                    f,
                    x + (usable - bank) * 0.34 * side,
                    y + height * 0.177,
                    bank,
                    (height * 0.317).min(3.196),
                    ZINC,
                );
                if j > 0 {
                    f.box3(
                        s,
                        centre,
                        y - 0.731,
                        0.199,
                        pitch - 0.253,
                        0.369,
                        1.119,
                        STONE,
                        123.,
                    );
                }
            }
        }
    }
}

// The street-facing returns of the flats have common access balconies.
// A laundry rail hangs from the slab above. Vary the number of towels,
// shape and colours by flat, leaving some of the rail empty.
fn drying_rail(s: &mut MeshStream, f: Frame, x: f32, y: f32, w: f32, key: usize) {
    f.box3(s, x, y - 0.319, 0.61, w + 0.377, 0.321, 1.897, STONE, 123.);
    f.box3(s, x, y - 0.46, 0.803, w + 0.137, 0.174, 1.38, STEEL, 124.);
    f.box3(s, x, y - 0.042, 1.481, w, 0.741, 0.175, ZINC, 123.);
    for k in [-1., 0., 1.] {
        f.box3(
            s,
            x + k * w * 0.49,
            y + 0.639,
            1.496,
            0.108,
            0.461,
            0.141,
            STEEL,
            124.,
        );
    }
    f.box3(s, x, y + 1.046, 1.501, w + 0.164, 0.079, 0.114, RIM, 124.);
    let cord = |a: f32| y + 2.21 - 0.21 * (1. - (2. * a - 1.).abs());
    for side in [-1., 1.] {
        f.box3(
            s,
            x + side * w * 0.431,
            y + 2.183,
            0.51,
            0.084,
            0.101,
            1.747,
            STEEL,
            124.,
        );
        let p = |u, dy| f.pt(u, cord(0.5 + (u - x) / w) + dy, 1.299);
        let a = x + (side - 1.) * w * 0.216;
        let b = x + (side + 1.) * w * 0.216;
        s.quad(
            p(a, 0.),
            p(b, 0.),
            p(b, 0.043),
            p(a, 0.043),
            STEEL,
            124.,
            DISTANT,
            None,
        );
    }
    let palette = [
        CERAMIC,
        TEAL,
        [0.583, 0.186, 0.186],
        ZINC,
        [0.52, 0.634, 0.693],
        [0.786, 0.54, 0.249],
    ];
    let count = (w / 1.22).floor().min(6.) as usize;
    for j in 0..count {
        let k = key * 13 + j * 5;
        if k % 7 == 1 {
            continue;
        }
        let t = 0.14 + 0.72 * (j as f32 + 0.56) / count as f32;
        let u = x + w * (t - 0.5);
        let top = cord(t) + 0.036;
        let h = 0.733 + (k % 5) as f32 * 0.132;
        let width = if k % 3 == 2 { 0.853 } else { 0.599 };
        let paint = palette[k % palette.len()];
        let mut edge = |side: f32, z: f32, col| {
            let p = |dx, dy| f.pt(u + side * dx, top + dy, z - dy * 0.083);
            let (l, r) = if side < 0. {
                (0.5 * width, 0.)
            } else {
                (0., 0.5 * width)
            };
            let y0 = |x: f32| -h + if x > 0. { 0.074 * side } else { 0. };
            let y1 = |x: f32| if x > 0. { 0. } else { 0.024 };
            s.quad(
                p(l, y0(l)),
                p(r, y0(r)),
                p(r, y1(r)),
                p(l, y1(l)),
                col,
                123.,
                DISTANT,
                None,
            )
        };
        edge(1., 1.318, paint);
        edge(-1., 1.317, tint(paint, 0.741));
    }
}

pub(super) fn wing(
    s: &mut MeshStream,
    f: Frame,
    w: f32,
    d: f32,
    base: f32,
    roof: f32,
    skin: u8,
    key: usize,
    civic: bool,
) {
    if civic || roof - base < 4.28 {
        return;
    }
    let mass = if d > w { face(f, 0., 0., EAST) } else { f };
    let (w, d) = (w.max(d), w.min(d));
    for side in [-1., 1.] {
        let k = key + if side > 0. { 2 } else { 7 };
        let long = face(mass, 0., side * d * 0.5, if side > 0. { 0. } else { SOUTH });
        let end = face(mass, side * w * 0.5, 0., side * EAST);
        if skin == 123 {
            service_front(s, long, w, base, roof, k);
            service_front(s, end, d, base + 0.319, roof - 0.293, k + 12);
            continue;
        }
        if skin == 120 && w > 13.1 {
            let span = (w * 0.384).clamp(5.4, 9.52);
            let x = (if key % 2 == 0 { -side } else { side }) * w * 0.169;
            // The porch and window grid share the same 3.18 m floor.
            let first = ((base + 0.489) / 3.18).ceil() * 3.18 + 0.654;
            for i in 0..4 {
                let y = first + i as f32 * 3.18;
                if y + 2.75 > roof {
                    break;
                }
                if i == 0 || (k + i) % 3 != 0 {
                    drying_rail(s, long, x, y, span, k + 5 * i);
                }
            }
        }
        let span = roof - base;
        if (skin == 121 || skin == 122) && w > 24. && span > 13.5 {
            let floors = (w / 32.).ceil() as usize;
            for i in 0..floors {
                let step = w / floors as f32;
                let u = (i as f32 + 0.489) * step - w * 0.5;
                let y = base + 0.369 * span + (i % 2) as f32 * 3.261;
                let len = step * 0.612;
                if y + 3.2 < roof {
                    grille_bay(s, long, u, y, len, 1.817, STONE)
                }
            }
        }
        if skin == 125 && w > 16. {
            let n = (w / 19.).ceil() as usize;
            for i in 0..n {
                let x = ((i as f32 + 0.5) / n as f32 - 0.5) * w;
                grille_bay(
                    s,
                    long,
                    x,
                    roof - 3.469,
                    (w / n as f32 * 0.677).min(12.52),
                    2.033,
                    ZINC,
                );
            }
        }
        if span > 11. && d > 7.3 {
            let sign = if k % 2 == 0 { 1. } else { -1. };
            let slot = face(end, sign * (d * 0.172).min(5.307), 0., 0.);
            if k % 4 == 0 && skin != 125 && d > 10. {
                stair(
                    s,
                    slot,
                    base + 1.348,
                    roof - 0.113,
                    4.19,
                    if skin == 120 { TEAL } else { ZINC },
                    k,
                );
            } else if skin == 125 || (k % 3 == 0 && span > 19.) {
                riser(
                    s,
                    slot,
                    base + 0.865,
                    roof - 0.422,
                    (d * 0.339).clamp(2.532, 4.682),
                    k,
                    if skin == 125 { TEAL } else { ZINC },
                );
            } else {
                grille_bay(s, end, 0., base + 1.974, d * 0.656, 2.054, STONE);
            }
        }
    }
}
