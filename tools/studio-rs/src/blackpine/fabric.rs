//! Standard sections, riveted signs and the enamel process palette.
use super::*;
use glam::Vec3;

// Timber, hot end, contractors, freight, armour, optics, welfare, garrison.
// These colours pick out the entrances and painted column collars.
pub(super) const SECTORS: [Colour; 8] = [
    ACID, RUBINE, HOT_PINK, ELECTRIC, ACID, ELECTRIC, HOT_PINK, RUBINE,
];
pub(super) const INK: Colour = [0.051, 0.064, 0.105];
pub(super) const BLUED: Colour = [0.118, 0.174, 0.209];
pub(super) const IRON: Colour = [0.251, 0.292, 0.341];
pub(super) const CEMENT: Colour = [0.422, 0.437, 0.465];
pub(super) const ALLOY: Colour = [0.572, 0.619, 0.655];
pub(super) const CHALK: Colour = [0.844, 0.853, 0.871];
pub(super) const COACH: Colour = [0.192, 0.312, 0.328];
pub(super) const GREEN: Colour = [0.091, 0.241, 0.206];
pub(super) const OLIVE: Colour = [0.252, 0.289, 0.227];
pub(super) const SAND: Colour = [0.626, 0.518, 0.372];
pub(super) const OXIDE: Colour = [0.433, 0.165, 0.163];
pub(super) const RUST: Colour = [0.312, 0.177, 0.158];
pub(super) const BLUE: Colour = [0.117, 0.224, 0.354];
pub(super) const HAZARD: Colour = [0.933, 0.61, 0.119];
pub(super) const VERMILION: Colour = [0.928, 0.264, 0.096];
pub(super) const FLAME: Colour = [1., 0.386, 0.113];
pub(super) const HOT: Colour = [1., 0.791, 0.377];
pub(super) const ICE: Colour = [0.678, 0.871, 1.];
pub(super) const SIGNAL: Colour = [1., 0.082, 0.035];

pub(super) const BARK: f32 = 135.;
pub(super) const FLUTE: f32 = 136.;
pub(super) const BRICK: f32 = 137.;
pub(super) const CAST: f32 = 138.;
pub(super) const STEEL: f32 = 139.;
pub(super) const PANEL: f32 = 140.;
pub(super) const WIRED: f32 = 141.;
pub(super) const TREAD: f32 = 142.;
pub(super) const PINE: f32 = 143.;
pub(super) const BALLAST: f32 = 144.;
pub(super) const SHUTTER: f32 = 145.;
pub(super) const LAMP: f32 = 74.;
pub(super) const FAR: f32 = crate::vista_builder::DISTANT;
pub(super) fn at(x: f32, z: f32, yaw: f32) -> Frame {
    Frame::new(x, 0., z, yaw, 1.)
}
pub(super) fn offset(f: Frame, x: f32, y: f32, z: f32, yaw: f32) -> Frame {
    f.local(x, y, z, yaw, 1.)
}
pub(super) fn tint(c: Colour, k: f32) -> Colour {
    c.map(|v| (v * k).min(1.))
}

pub(super) fn print(
    s: &mut MeshStream,
    f: Frame,
    id: u8,
    x: f32,
    y: f32,
    z: f32,
    w: f32,
    h: f32,
    lit: bool,
) {
    if s.recording() {
        return;
    }
    debug_assert!(id < 16 || (49..88).contains(&id));
    let first = s.verts.len();
    f.decal(
        s,
        x,
        y,
        z,
        w,
        h,
        if lit { [0.87; 3] } else { [1.; 3] },
        if lit { 112. } else { 111. },
    );
    for (v, corner) in s.verts[first..].iter_mut().zip([0., 1., 3., 3., 2., 0.]) {
        v.mat += ((id as f32 + crate::highcross::SHEETS as f32) * 4. + corner)
            / crate::highcross::PRINT_SCALE;
    }
}
pub(super) fn address(s: &mut MeshStream, f: Frame, i: usize, w: f32) {
    if s.recording() {
        return;
    }
    let h = w * 0.25;
    f.box3(s, 0., -0.046, 0., w + 0.089, h + 0.092, 0.116, INK, STEEL);
    let from = s.verts.len();
    f.decal(s, 0., 0., 0.066, w, h, [1.; 3], 149.);
    for (v, corner) in s.verts[from..].iter_mut().zip([0., 1., 3., 3., 2., 0.]) {
        v.mat += (i as f32 * 4. + corner) / 1024.;
    }
}
pub(super) fn plaque(s: &mut MeshStream, f: Frame, id: u8, w: f32, lit: bool) {
    if s.recording() {
        return;
    }
    let h = w * match id {
        0..=14 => 214. / 960.,
        15 => 1.,
        49..=56 => 0.75,
        57..=64 => 0.4375,
        65..=72 => 688. / 448.,
        _ => 0.5,
    };
    let d = if lit { 0.161 } else { 0.076 };
    f.box3(s, 0., -0.042, 0., w + 0.115, h + 0.116, d, INK, STEEL);
    print(s, f, id, 0., 0., d * 0.5 + 0.014, w, h, lit);
    f.box3(
        s,
        0.,
        h + 0.008,
        0.,
        w + 0.108,
        0.034,
        d + 0.043,
        ALLOY,
        STEEL,
    );
}

// A capped extrusion in any direction. Moving kit has a separate simple
// physical envelope. These rings, tie rods and handrails add no micro-colliders.
pub(super) fn rod(
    s: &mut MeshStream,
    f: Frame,
    a: [f32; 3],
    b: [f32; 3],
    r: f32,
    n: usize,
    col: Colour,
    mat: f32,
) {
    if s.recording() {
        return;
    }
    let a = Vec3::from(f.pt(a[0], a[1], a[2]));
    let b = Vec3::from(f.pt(b[0], b[1], b[2]));
    let dir = (b - a).normalize();
    let u = dir
        .cross(if dir.y.abs() > 0.94 { Vec3::X } else { Vec3::Y })
        .normalize()
        * r;
    let v = dir.cross(u);
    let ray = |i: usize| {
        let (sn, cs) = ((i % n) as f32 * std::f32::consts::TAU / n as f32).sin_cos();
        u * cs + v * sn
    };
    let layer = if a.y.min(b.y) > 24. { FAR } else { 1. };
    let mut p = u;
    for i in 1..=n {
        let q = ray(i);
        s.quad(
            (a + p).into(),
            (a + q).into(),
            (b + q).into(),
            (b + p).into(),
            col,
            mat,
            layer,
            None,
        );
        if n > 4 {
            s.tri(
                a.into(),
                (a + q).into(),
                (a + p).into(),
                col,
                mat,
                layer,
                None,
            );
            s.tri(
                b.into(),
                (b + p).into(),
                (b + q).into(),
                col,
                mat,
                layer,
                None,
            );
        }
        p = q;
    }
}
pub(super) fn bar(s: &mut MeshStream, f: Frame, a: [f32; 3], b: [f32; 3], r: f32, col: Colour) {
    rod(s, f, a, b, r, 4, col, STEEL)
}
pub(super) fn pipe(s: &mut MeshStream, f: Frame, a: [f32; 3], b: [f32; 3], r: f32, col: Colour) {
    rod(s, f, a, b, r, 8, col, STEEL)
}
pub(super) fn drum(
    s: &mut MeshStream,
    f: Frame,
    x: f32,
    y: f32,
    z: f32,
    r: f32,
    h: f32,
    col: Colour,
    mat: f32,
) {
    f.cyl(
        s,
        x,
        y,
        z,
        r,
        h,
        col,
        mat,
        if r > 0.66 { 12 } else { 8 },
        r,
        1.,
    );
}
pub(super) fn batten(s: &mut MeshStream, f: Frame, w: f32, c: Colour) {
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., w + 0.24, 0.242, 0.355, INK, STEEL);
    f.box3(s, 0., -0.036, 0.118, w, 0.191, 0.225, c, LAMP);
    f.box3(s, 0., 0.2, 0.085, w + 0.36, 0.051, 0.432, IRON, STEEL);
}
pub(super) fn stripe(s: &mut MeshStream, f: Frame, w: f32, h: f32) {
    if s.recording() {
        return;
    }
    f.decal(s, 0., 0., 0., w, h, HAZARD, STEEL);
    let n = ((w / h * 1.3) as i32).max(1);
    let u = w / n as f32;
    for i in 0..n {
        let p = |x, y| f.pt(-w * 0.5 + (i as f32 + x) * u, y, 0.009);
        s.quad(
            p(0., 0.),
            p(0.43, 0.),
            p(1., h),
            p(0.57, h),
            INK,
            STEEL,
            1.,
            None,
        );
    }
}
pub(super) fn crt(s: &mut MeshStream, f: Frame, id: u8, w: f32) {
    if s.recording() {
        return;
    }
    let h = w * 0.75;
    f.box3(s, 0., 0., 0., w * 0.89, h * 0.18, w * 0.52, INK, STEEL);
    f.box3(s, 0., h * 0.14, 0., w, h, w * 0.82, CEMENT, STEEL);
    f.box3(
        s,
        0.,
        h * 0.205,
        w * 0.395,
        w * 0.903,
        h * 0.84,
        w * 0.17,
        INK,
        STEEL,
    );
    print(
        s,
        f,
        id,
        -w * 0.039,
        h * 0.273,
        w * 0.49,
        w * 0.716,
        h * 0.716,
        true,
    );
    for i in 0..3 {
        f.box3(
            s,
            w * 0.38,
            h * (0.29 + i as f32 * 0.12),
            w * 0.49,
            w * 0.04,
            h * 0.041,
            w * 0.03,
            if i == 0 { ICE } else { ALLOY },
            if i == 0 { LAMP } else { STEEL },
        );
    }
}

pub(super) fn horizontal(s: &mut MeshStream, f: Frame, id: u8, w: f32, d: f32) {
    if s.recording() {
        return;
    }
    let mark = s.verts.len();
    let p = |x, z| f.pt(x * w, 0., z * d);
    s.quad(
        p(-0.5, 0.5),
        p(0.5, 0.5),
        p(0.5, -0.5),
        p(-0.5, -0.5),
        CHALK,
        111.,
        1.,
        None,
    );
    for (v, c) in s.verts[mark..].iter_mut().zip([0., 1., 3., 3., 2., 0.]) {
        v.mat += ((id as f32 + crate::highcross::SHEETS as f32) * 4. + c)
            / crate::highcross::PRINT_SCALE;
    }
}
