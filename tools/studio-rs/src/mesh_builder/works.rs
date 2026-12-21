//! Working parts for the municipal buildings. See art/districts/after-dark/*-works.png.
//! The same local coordinates are used by the Studio brush and both game clients.
use super::{Frame, MeshStream};
use crate::catalogue::{palette::*, tint};
use crate::landmarks::{bar, disc};
use crate::wfc_solver::{ForecourtGeom, SolvedBuilding};
use std::f32::consts::{FRAC_PI_2, PI};

type Colour = [f32; 3];
const SAFETY: Colour = [0.97, 0.30, 0.053];
const BRASS: Colour = [0.79, 0.51, 0.20];
const AMBER: Colour = [0.98, 0.52, 0.14];
const GLASS: Colour = [0.15, 0.51, 0.43];

fn fitting(f: Frame, x: f32, y: f32, z: f32) -> Frame {
    f.local(x, y, z, 0., 2.)
}

// The scale occupies the same apron, four column pads and instrument
// footprints as the solved yard. The middle stays open to pedestrians.
pub(super) fn scale(s: &mut MeshStream, f: Frame, fc: &ForecourtGeom) {
    let w = fc.cw;
    f.box3(s, 0., 0.056, 0., w, 0.042, fc.cd, SLATE, 3.);
    for i in -4..=4 {
        f.box3(s, i as f32 * w * 0.1, 0.098, 0., 0.042, 0.009, fc.cd, INK, 3.);
    }
    for sign in [-1., 1.] {
        for i in 0..22 {
            let x0 = -w * 0.5 + i as f32 * w / 22.;
            let x1 = x0 + w / 22.;
            let z = sign * fc.cd * 0.5;
            let p = |x, d| f.pt(x, 0.111, z - sign * d);
            let col = if i % 2 == 0 { GOLD } else { INK };
            s.quad(p(x0, 0.), p(x1, 0.), p(x1 + 0.23, 0.3), p(x0 + 0.23, 0.3), col, 13., 1., None);
        }
        let x = w * 0.36 * sign;
        for z in [-fc.cd * 0.32, fc.cd * 0.32] {
            f.box3(s, x, 0., z, 0.48, 0.46, 0.48, SMOKE, 55.);
            f.box3(s, x, 0.46, z, 0.30, 3.93, 0.30, OXIDE, 3.);
            for y in [0.58, 0.94, 1.3] {
                f.box3(s, x, y, z, 0.32, 0.15, 0.32, CREAM, 3.);
            }
            f.box3(s, x, 4.16, z, 0.43, 0.14, 0.43, BRASS, 3.);
        }
        f.box3(s, x, 4.35, 0., 0.36, 0.26, fc.cd * 0.64 + 0.39, OXIDE, 3.);
        // Cast iron scale, needle, paper roll and a slot for the ticket.
        let g = fitting(f, sign * 1.7, 0., 0.);
        g.cyl(s, 0., 0.1, 0., 0.43, 0.16, INK, 3., 10, 0.36, 1.);
        g.cyl(s, 0., 0.26, 0., 0.29, 0.86, SLATE, 3., 8, 0.18, 1.);
        for a in [0., PI] {
            let face = g.local(0., 1.16, 0., a, 1.);
            disc(s, face, 0.401, 0.19, IRON, 3., 18);
            disc(s, fitting(face, 0., 0., 0.19), 0.325, 0.02, CREAM, 13., 18);
            for j in -4..=4 {
                let r = j as f32 * 0.48;
                bar(
                    s,
                    fitting(face, 0., 0., 0.22),
                    [0.23 * r.sin(), 0.23 * r.cos()],
                    [0.30 * r.sin(), 0.30 * r.cos()],
                    0.026,
                    0.015,
                    INK,
                );
            }
            bar(s, fitting(face, 0., 0., 0.235), [0., 0.], [0.14, 0.16], 0.039, 0.03, DINER_RED);
        }
        g.box3(s, sign * 0.28, 0.53, 0., 0.33, 0.28, 0.40, BRASS, 3.);
        g.box3(s, sign * 0.28, 0.69, 0.20, 0.27, 0.039, 0.04, INK, 3.);
        g.box3(s, sign * 0.28, 0.61, 0.23, 0.20, 0.092, 0.04, CHALK, 13.);
    }
    // A small corrugated rain shield over the ticket desk. The balance
    // and its pivots sit clear of the route underneath.
    f.box3_l(s, 0., 4.41, 0., w * 0.84, 0.19, fc.cd * 0.78, SLATE, 13., 2.);
    for i in -3..=3 {
        f.box3(s, 0., 4.60, i as f32 * 0.56, w * 0.84, 0.08, 0.075, IRON, 3.);
    }
    f.box3(s, 0., 4.33, 1.89, w * 0.67, 0.09, 0.065, AMBER, 74.);
    let p = fitting(f, 0., 4.63, 0.);
    for z in [-0.54, 0.54] {
        let yoke = fitting(p, 0., 0., z);
        for side in [-1., 1.] {
            bar(s, yoke, [1.26 * side, 0.], [0., 1.87], 0.4, 0.36, OXIDE);
        }
        yoke.box3(s, 0., 0., 0., 3., 0.28, 0.55, OXIDE, 3.);
        yoke.box3(s, 0., 0.28, 0., 1.54, 0.62, 0.20, DINER_RED, 3.);
        let face = yoke.local(0., 1.87, 0., if z > 0. { 0. } else { PI }, 2.);
        disc(s, face, 0.43, 0.31, SLATE, 3., 14);
        disc(s, fitting(face, 0., 0., 0.31), 0.26, 0.10, BRASS, 3., 12);
    }
    let arm = w * 0.56;
    bar(s, p, [-arm, 1.96], [arm, 1.78], 0.39, 0.56, GOLD);
    for i in -12..=12 {
        let x = arm * i as f32 / 13.;
        p.box3(s, x, 1.89 - 0.09 * x / arm, 0.29, 0.045, if i % 3 == 0 { 0.17 } else { 0.10 }, 0.03, INK, 3.);
    }
    p.cyl(s, -arm, 0.99, 0., 0.12, 1.12, IRON, 3., 10, 0.12, 2.);
    for i in 0..4 {
        let y = 0.01 + 0.32 * i as f32;
        p.cyl(s, -arm, y, 0., 0.75, 0.29, SLATE, 3., 16, 0.75, 2.);
        p.cyl(s, -arm, y + 0.04, 0., 0.76, 0.048, BRASS, 3., 16, 0.76, 2.);
    }
    p.box3(s, arm * 0.79, 1.34, 0., 1.37, 0.93, 0.87, CREAM, 13.);
    for i in [-1., 1.] {
        p.box3(s, arm * 0.79 + i * 0.31, 1.33, 0., 0.16, 0.95, 0.89, DINER_RED, 3.);
    }
}

// The counting floor is recognisable even when the lettering disappears
// in rain. The two end wheels show the hub through the spokes.
fn spools(s: &mut MeshStream, f: Frame) {
    let axle = f.local(-3.76, 4.60, 1.07, FRAC_PI_2, 2.);
    disc(s, axle, 0.16, 7.52, BRASS, 3., 10);
    for sign in [-1., 1.] {
        let x = 3.46 * sign;
        let side = f.local(x, 0., 0., -FRAC_PI_2, 2.);
        side.box3(s, 0.12, 3.20, 0., 0.26, 1.57, 0.32, SLATE, 3.);
        bar(s, side, [0., 3.25], [1.31, 4.6], 0.18, 0.19, IRON);
        side.box3(s, 0.86, 4.43, 0., 1.8, 0.26, 0.32, IRON, 3.);
        disc(s, side.local(1.07, 4.60, 0., PI, 2.), 0.26, 0.24, OCHRE, 3., 12);
    }
    f.box3(s, 0., 3.35, 1.72, 6.83, 0.16, 0.18, SLATE, 3.);
    f.box3(s, 0., 3.29, 1.72, 1.85, 0.075, 0.16, [0.52, 0.30, 0.13], 74.);
    for (i, c) in [SAFETY, [0.16, 0.76, 0.82], CREAM].into_iter().enumerate() {
        let drum = f.local(-3.08 + i as f32 * 2.16, 4.60, 1.07, FRAC_PI_2, 2.);
        disc(s, drum, 0.84, 1.84, c, 13., 16);
        for n in 0..9 {
            disc(s, fitting(drum, 0., 0., 0.10 + n as f32 * 0.2), 0.857, 0.048, tint(c, 0.55), 3., 16);
        }
        for z in [-0.12, 1.84] {
            let wheel = fitting(drum, 0., 0., z);
            disc(s, wheel, 1., 0.14, TAR, 3., 16);
            disc(s, fitting(wheel, 0., 0., 0.145), 0.25, 0.08, BRASS, 3., 12);
        }
    }
}

fn rack(s: &mut MeshStream, f: Frame) {
    for j in 0..3 {
        let h = 3.48 + j as f32 * 0.17;
        f.box3(s, 0., h, 0.73, 5.92, 0.10, 0.14, SAFETY, 3.);
        f.box3(s, 0., h, 0.28, 5.88, 0.085, 0.42, SLATE, 3.);
    }
    for i in -2..=2 {
        let side = f.local(i as f32 * 1.42, 3.44, 0., -FRAC_PI_2, 2.);
        side.box3(s, 0.42, -0.06, 0., 0.87, 0.09, 0.12, OCHRE, 3.);
        side.box3(s, 0.85, 0., 0., 0.07, 0.49, 0.12, OCHRE, 3.);
        bar(s, side, [0., -0.39], [0.65, 0.], 0.09, 0.10, SLATE);
    }
    f.box3(s, 0., 3.29, 0.62, 2.38, 0.075, 0.1, MINT, 74.);
}

pub(super) fn chute(s: &mut MeshStream, gable: Frame, rise: f32) {
    let f = fitting(gable, 0., rise * 0.77, 0.);
    // A suspended grain chute. Frame coordinates along each side run
    // from the gable toward the mouth of the chute.
    f.box3(s, 0., -1.32, 0.11, 2.3, 1.46, 0.24, SLATE, 3.);
    for sign in [-1., 1.] {
        let side = f.local(sign * 1.14, 0., 0., -FRAC_PI_2, 2.);
        bar(s, side, [0., -0.4], [1.65, -2.46], 1.06, 0.14, BRINE);
        bar(s, side, [0., 0.], [1.92, -2.07], 0.10, 0.16, BRASS);
        bar(s, side, [0., -1.2], [1.08, -2.86], 0.08, 0.13, BRASS);
        f.box3(s, sign * 1.2, -1.90, 0.16, 0.15, 2.06, 0.24, OCHRE, 3.);
        bar(s, f, [sign * 1.18, 0.], [sign * 2.73, -2.43], 0.082, 0.1, INK);
    }
    bar(s, f.local(0., 0., 0., -FRAC_PI_2, 2.), [0., 0.], [1.92, -2.07], 0.14, 2.23, TEAL);
    f.box3(s, 0., -2.07, 1.91, 2.51, 0.14, 0.17, BRASS, 3.);
    f.box3(s, 0., -2.90, 1.21, 2.51, 0.14, 0.17, IRON, 3.);
    for j in -1..=1 {
        f.box3(s, j as f32 * 0.76, -3.08, 1.2, 0.49, 0.15, 0.13, AMBER, 74.);
    }
}

fn water_column(s: &mut MeshStream, f: Frame, h: f32) {
    let top = h + 0.35;
    for (i, colour) in [SAFETY, CREAM].into_iter().enumerate() {
        let x = i as f32 * 1.09 - 1.12;
        let end = top - i as f32 * 1.41;
        f.cyl(s, x, 1.03, 0.14, 0.19, end - 1.03, colour, 3., 12, 0.19, 1.);
        for y in [1.04, end] {
            let joint = fitting(f, x, y, -0.01);
            disc(s, joint, 0.24, 0.24, colour, 3., 12);
            disc(s, fitting(joint, 0., 0., 0.235), 0.207, 0.08, colour, 3., 12);
        }
        for j in 0..3 {
            f.cyl(s, x, 1.38 + j as f32 * (end - 1.92) * 0.5, 0.14, 0.215, 0.10, IRON, 3., 12, 0.215, 1.);
        }
    }
    let t = fitting(f, 1.1, 0., 0.05);
    t.box3(s, 0., 0.62, 0., 0.88, h - 0.84, 0.38, BRASS, 3.);
    t.box3(s, 0., 0.82, 0.205, 0.58, h - 1.24, 0.08, SLATE, 3.);
    t.box3(s, 0., 0.86, 0.26, 0.46, (h - 1.3) * 0.71, 0.052, GLASS, 74.);
    for j in 0..13 {
        t.box3(
            s,
            -0.21,
            0.94 + (h - 1.5) * j as f32 / 12.,
            0.30,
            if j % 4 == 0 { 0.42 } else { 0.21 },
            0.047,
            0.03,
            CHALK,
            3.,
        );
    }
}

// Breakwater. The saw is a half blade held by the guard. Teeth taper to
// one side instead of looking like a second circular dial on the quay.
fn saw(s: &mut MeshStream, f: Frame) {
    let p = fitting(f, 0., 3.99, 0.57);
    let at = |angle: f32, r: f32, z: f32| p.pt(angle.cos() * r, angle.sin() * r, z);
    for i in 0..18 {
        let a = PI * i as f32 / 18.;
        let b = a + PI / 18.;
        let col = if i % 3 == 0 { CHALK } else { ZINC };
        for z in [-0.08, 0.08] {
            let tip = at(b, 2.19, z);
            let v = at(a, 1.87, z);
            let u = at(b, 1.87, z);
            s.tri(v, u, p.pt(0., 0., z), col, 3., 2., None);
            s.tri(v, tip, u, tint(col, 1.24), 3., 2., None);
        }
        s.quad(
            at(a, 1.87, -0.08),
            at(b, 2.19, -0.08),
            at(b, 2.19, 0.08),
            at(a, 1.87, 0.08),
            SLATE,
            3.,
            2.,
            None,
        );
    }
    p.box3(s, 0., -0.53, 0., 5.38, 0.86, 1.32, GOLD, 13.);
    p.box3(s, 0., -0.59, 0., 5.53, 0.08, 1.4, SLATE, 3.);
    for sign in [-1., 1.] {
        p.box3(s, sign * 2.47, -0.56, 0.64, 0.14, 0.89, 0.15, IRON, 3.);
        bar(s, p, [sign * 2.4, 0.29], [sign * 1.62, 0.9], 0.15, 0.23, OCHRE);
    }
    for j in -2..=2 {
        p.box3(s, j as f32 * 0.94, -0.67, 0.43, 0.45, 0.09, 0.20, AMBER, 74.);
    }
    disc(s, fitting(p, 0., -0.08, 0.68), 0.31, 0.15, IRON, 3., 12);
    disc(s, fitting(p, 0., -0.08, 0.84), 0.14, 0.05, BRASS, 3., 8);
}

fn baffles(s: &mut MeshStream, f: Frame) {
    let p = fitting(f, 0., 3.46, 0.);
    p.box3(s, 0., -0.11, 0.48, 6.12, 0.18, 1.1, IRON, 3.);
    for i in 0..5 {
        let x = (i as f32 - 2.) * 1.21;
        let h = 2.88 - i as f32 * 0.39;
        let depth = 1.28 - i as f32 * 0.14;
        p.box3(s, x, 0., 0.11, 1.16, h, 0.32, SLATE, 3.);
        // Angled folded sheet with a dark opening below.
        for side in [-0.57, 0.57] {
            let a = p.pt(x + side, 0., depth);
            let b = p.pt(x + side, h, 0.25);
            s.tri(a, b, p.pt(x + side, 0., 0.12), OCHRE, 3., 2., None);
        }
        let panel = p.local(x, 0., 0., -FRAC_PI_2, 2.);
        bar(s, panel, [depth, 0.], [0.25, h], 0.13, 1.14, GOLD);
        p.box3(s, x, 0., depth, 1.16, 0.079, 0.13, SAFETY, 3.);
        p.box3(s, x, h, 0.25, 0.18, 0.26, 0.12, IRON, 3.);
        p.box3(s, x, -0.2, 0.73, 0.89, 0.09, 0.14, GLASS, 74.);
    }
}

fn winding_gear(s: &mut MeshStream, f: Frame, h: f32) {
    let red = [0.88, 0.095, 0.053];
    let p = fitting(f, 0., 3.53, 0.55);
    let height = (h - 3.13).max(1.25);
    p.box3(s, 0., -0.16, -0.19, 4., 0.27, 0.83, OXIDE, 3.);
    p.cyl(s, 0., 0., 0., 0.11, height, BRASS, 3., 12, 0.11, 2.);
    for i in 0..11 {
        p.cyl(s, 0., i as f32 * height / 11., 0., 0.17, 0.058, IRON, 3., 12, 0.17, 2.);
    }
    p.box3(s, 0., height - 0.12, -0.26, 0.88, 0.45, 1.12, red, 3.);
    for sign in [-1., 1.] {
        let r = fitting(p, sign * 1.77, 0.14, 0.);
        disc(s, fitting(r, 0., 0., -0.46), 0.43, 0.55, SLATE, 3., 16);
        disc(s, fitting(r, 0., 0., 0.09), 0.36, 0.13, OCHRE, 3., 16);
        disc(s, fitting(r, 0., 0., 0.22), 0.19, 0.11, IRON, 3., 8);
        let lamp = fitting(p, sign * 2.75, 0.57, -0.29);
        lamp.box3(s, 0., -0.44, 0., 0.79, 0.88, 0.51, SLATE, 3.);
        lamp.box3(s, 0., -0.31, 0.31, 0.56, 0.62, 0.14, if sign < 0. { red } else { MINT }, 74.);
        for i in -1..=1 {
            lamp.box3(s, i as f32 * 0.17, -0.36, 0.4, 0.032, 0.71, 0.05, INK, 3.);
        }
    }
}

// Reused boat with the keel up. Each strake follows both the sheer at
// the ends and the taper of the bow. The ribs are visible from below.
fn boat(s: &mut MeshStream, f: Frame) {
    let p = fitting(f, 0., 3.36, 0.03);
    let side = |i: i32, j: i32, sign: f32| {
        let t = i as f32 / 6.;
        let q = j as f32 / 5.;
        let beam = (1. - t * t).max(0.).sqrt();
        p.pt(3.29 * t, 0.42 * t * t + q * 1.38, 1.07 + sign * beam * (1. - q * q * q) * 1.09)
    };
    for i in -6..6 {
        let (a, b) = (side(i, 0, 1.), side(i, 0, -1.));
        s.quad(a, b, side(i + 1, 0, -1.), side(i + 1, 0, 1.), WOOD, 57., 2., None);
        for sign in [-1., 1.] {
            for j in 0..5 {
                let c = [CREAM, TEAL, BRINE, TEAL, SLATE][j as usize];
                s.quad(
                    side(i, j, sign),
                    side(i + 1, j, sign),
                    side(i + 1, j + 1, sign),
                    side(i, j + 1, sign),
                    c,
                    13.,
                    2.,
                    None,
                );
            }
        }
        p.box3(
            s,
            i as f32 * 0.548,
            0.42 * (i as f32 / 6.).powi(2) - 0.08,
            0.99,
            0.1,
            0.11,
            (a[0] - b[0]).hypot(a[2] - b[2]),
            OCHRE,
            3.,
        );
    }
    for x in [-2.65, 2.65] {
        let t = f.local(x, 3.66, 0., -FRAC_PI_2, 2.);
        t.box3(s, 0.15, 0., 0., 0.21, 2.35, 0.19, IRON, 3.);
        bar(s, t, [0., 1.25], [1.45, 2.22], 0.17, 0.16, OXIDE);
        t.box3(s, 0.99, 2.13, 0., 2.01, 0.18, 0.18, OCHRE, 3.);
        bar(s, t, [1.7, 2.15], [1.7, 0.08], 0.053, 0.081, INK);
    }
    bar(s, fitting(p, 0., 0., 1.10), [-3.25, 1.77], [0., 1.38], 0.083, 0.1, CREAM);
    bar(s, fitting(p, 0., 0., 1.10), [0., 1.38], [3.25, 1.77], 0.083, 0.1, CREAM);
    p.cyl(s, 0., -0.35, 1.73, 0.19, 0.3, AMBER, 74., 10, 0.15, 1.);
}

// Meridian. Insulators are used where electrical feeds enter the Exchange
// and the refrigeration plant. Keep the porcelain collars out of shadow.
fn ceramic(s: &mut MeshStream, f: Frame, c: Colour) {
    f.cyl(s, 0., 0., 0., 0.065, 0.81, IRON, 3., 8, 0.065, 2.);
    for n in 0..3 {
        f.cyl(s, 0., 0.1 + 0.21 * n as f32, 0., 0.17, 0.125, c, 3., 10, 0.10, 2.);
    }
}

fn cables(s: &mut MeshStream, f: Frame, h: f32) {
    f.box3(s, 0., 2.77, 0.3, 4.3, 0.54, 0.69, OXIDE, 3.);
    f.box3(s, 0., 2.62, 0.63, 2.4, 0.09, 0.15, AMBER, 74.);
    for sign in [-1., 1.] {
        f.box3(s, sign * 1.92, 0., 0.11, 0.47, 2.78, 0.26, OXIDE, 3.);
        for i in 0..6 {
            f.box3(s, sign * (2.38 + 0.34 * i as f32), 0., 0.045, 0.107, h, 0.138, SMOKE, 55.);
        }
        f.box3(s, sign * 1.92, 0., 0.105, 0.49, 0.28, 0.29, SLATE, 3.);
    }
    for j in -1..=1 {
        let x = j as f32 * 1.35;
        let top = x * 1.59 - 1.09;
        let end = fitting(f, x, 3.33, 0.39);
        end.box3(s, 0., -0.26, 0., 0.7, 0.52, 0.56, OCHRE, 3.);
        for n in 0..4 {
            end.box3(s, 0., n as f32 * 0.095 - 0.16, 0.3, 0.54, 0.037, 0.058, IRON, 3.);
        }
        let block = fitting(f, top, h + 0.18, -0.24);
        block.box3(s, 0., 0., 0., 1.31, 0.22, 1.27, SLATE, 3.);
        for side in [-1., 1.] {
            ceramic(s, fitting(block, side * 0.34, 0.21, 0.), CHALK);
            let curve = |t: f32| {
                let ease = t * t * (3. - 2. * t);
                [top + (x - top) * ease + side * 0.155, (h + 0.32) * (1. - t) + t * 3.48]
            };
            for n in 0..8 {
                bar(
                    s,
                    fitting(f, 0., 0., 0.39),
                    curve(n as f32 / 8.),
                    curve((n + 1) as f32 / 8.),
                    0.136,
                    0.155,
                    BRASS,
                );
            }
        }
    }
}

// The splayed cold-store jambs widen outward and stay beyond the opening.
fn cold_store(s: &mut MeshStream, f: Frame) {
    for side in [-1., 1.] {
        bar(s, fitting(f, 0., 0., 0.12), [side * 2.57, 0.13], [side * 1.42, 3.71], 0.53, 0.27, BRINE);
        bar(s, fitting(f, 0., 0., 0.26), [side * 2.56, 0.14], [side * 1.36, 3.67], 0.10, 0.08, TEAL);
        for i in 0..3 {
            let x = side * (3.07 + i as f32 * 0.68);
            f.box3(s, x, 1.52, 0.09, 0.6, 1.23, 0.23, SLATE, 3.);
            f.box3(s, x, 1.64, 0.22, 0.45, 0.97, 0.09, [0.56, 0.43, 0.21], 74.);
        }
    }
    f.box3(s, 0., 3.28, 0.4, 3.49, 0.53, 0.98, BRINE, 3.);
    f.box3(s, 0., 3.29, 0.9, 2.71, 0.075, 0.049, CHALK, 74.);
    for x in -2..=2 {
        ceramic(s, fitting(f, x as f32 * 0.58, 3.81, 0.43), DINER_RED);
    }
    f.box3(s, 0., 4.59, 0.43, 2.56, 0.08, 0.085, IRON, 3.);
}

fn porch(s: &mut MeshStream, f: Frame) {
    let p = fitting(f, 0., 3.36, 0.04);
    for sign in [-1., 1.] {
        let cut = p.local(0., 0., 0.89, 0., 2.);
        bar(s, cut, [0., 1.14], [sign * 3.34, 0.12], 0.18, 1.9, BRINE);
        s.tri(p.pt(0., 1.19, 1.78), p.pt(sign * 3.38, 0., 1.78), p.pt(0., 0., 1.78), TEAL, 13., 2., None);
        bar(s, fitting(p, 0., 0., 1.84), [0., 1.15], [sign * 3.38, 0.1], 0.11, 0.13, OCHRE);
        let brace = p.local(sign * 2.33, 0., 0., -FRAC_PI_2, 2.);
        bar(s, brace, [0., -1.18], [1.61, 0.], 0.18, 0.19, WOOD);
        bar(s, brace, [0., -1.16], [0.73, 0.], 0.15, 0.18, WOOD);
        p.cyl(s, sign * 1.37, -0.43, 1.44, 0.22, 0.32, [0.85, 0.59, 0.28], 74., 12, 0.21, 1.);
        p.cyl(s, sign * 1.37, -0.17, 1.44, 0.3, 0.17, IRON, 3., 12, 0.12, 1.);
    }
    p.box3(s, 0., -0.06, 0.88, 6.6, 0.12, 1.8, SLATE, 3.);
    for i in -1..=1 {
        let x = i as f32 * 0.76;
        let h = 0.85 - 0.21 * (i as f32).abs();
        p.box3(s, x, 0.07, 1.84, 0.055, h, 0.09, GOLD, 3.);
        for j in 0..4 {
            let y = h * (0.42 + 0.18 * j as f32);
            let d = h * (0.36 - 0.055 * j as f32);
            bar(s, fitting(p, 0., 0., 1.86), [x - d, y - d * 0.8], [x, y], 0.08, 0.09, GOLD);
            bar(s, fitting(p, 0., 0., 1.86), [x + d, y - d * 0.8], [x, y], 0.08, 0.09, GOLD);
        }
    }
}

pub(super) fn bell(s: &mut MeshStream, roof: Frame, len: f32, span: f32, rise: f32) {
    let f = roof.local(len * 0.42, 0., -span * 0.27, FRAC_PI_2, 2.);
    let top = rise + 3.91;
    for x in [-1.18, 1.18] {
        for z in [-0.61, 0.61] {
            f.box3(s, x, 0., z, 0.23, top + 0.2, 0.23, SLATE, 3.);
        }
        f.box3(s, x, top, 0., 0.27, 0.18, 1.54, BRASS, 3.);
        f.box3(s, x, top - 3., 0., 0.27, 0.18, 1.54, BRASS, 3.);
    }
    f.box3(s, 0., top, 0., 2.8, 0.27, 1.58, BRINE, 3.);
    f.box3(s, 0., top - 0.56, 0., 2.69, 0.18, 0.25, WOOD, 3.);
    let r = fitting(f, 0., top - 2.47, 0.);
    r.cyl(s, 0., 0., 0., 0.91, 0.29, BRASS, 3., 16, 0.72, 2.);
    r.cyl(s, 0., 0.29, 0., 0.72, 1.11, OCHRE, 3., 16, 0.44, 2.);
    r.cyl(s, 0., 1.4, 0., 0.44, 0.47, BRASS, 3., 16, 0.16, 2.);
    r.cyl(s, 0., -0.41, 0., 0.14, 0.41, IRON, 3., 8, 0.07, 2.);
    for y in [0.36, 0.49] {
        r.cyl(s, 0., y, 0., 0.775, 0.065, BRASS, 3., 16, 0.775, 2.);
    }
    bar(s, fitting(f, 0., 0., 0.26), [-0.95, top - 0.55], [-1.56, 0.83], 0.078, 0.076, BRASS);
}

fn horn(s: &mut MeshStream, f: Frame) {
    let p = fitting(f, 0., 3.45, 0.45);
    for sign in [-1., 1.] {
        let brace = f.local(sign * 1.68, 0., 0., -FRAC_PI_2, 2.);
        bar(s, brace, [0., 2.21], [1.29, 3.22], 0.16, 0.21, BRINE);
        bar(s, fitting(f, 0., 0., 0.08), [sign * 2.32, 0.1], [sign * 1.64, 3.28], 0.33, 0.21, BRINE);
    }
    p.box3(s, 0., -0.26, 0.34, 3.45, 0.15, 1.59, BRINE, 3.);
    p.box3(s, 0., 0.10, 0.18, 1.52, 0.22, 0.28, IRON, 3.);
    let axis = p.local(-0.94, 0.59, 0.21, 1.21, 2.);
    for i in 0..9 {
        let t = i as f32 / 8.;
        disc(s, fitting(axis, 0., 0., t * 0.2), 0.18 + t * t * 0.44, 0.21, BRASS, 3., 16);
    }
    disc(s, fitting(axis, 0., 0., 1.82), 0.52, 0.015, INK, 3., 16);
    disc(s, fitting(axis, 0., 0., 1.84), 0.19, 0.04, OCHRE, 3., 12);
}

// Pick the most central loading door on each facade so adjacent shutters
// share machinery. Do this before applying the building's yaw and base height.
pub(super) fn entries(s: &mut MeshStream, b: &SolvedBuilding) {
    let key = b.spec.key();
    if b.spec.landmark.is_none() && key != "relay_hall" {
        return;
    }
    let r = &b.bounds;
    let h = b.style.story_height * b.style.max_floors as f32;
    for d in crate::wfc_solver::DIRS {
        let yaw = (d.dx as f32).atan2(d.dz as f32);
        let width = if d.dx == 0 { r.w } else { r.d };
        if width < 6. {
            continue;
        }
        let gap = |x: f32, z: f32| if d.dx == 0 { (x - r.cx).abs() } else { (z - r.cz).abs() };
        let bay = b.edges.iter().filter(|e| e.dir.name == d.name && !e.is_party && !e.touches_building);
        if key == "pump_house" && width >= 9. {
            // The gauge and return lines belong on the uninterrupted flank.
            let mut panels = bay.clone().filter(|e| !e.has_door && gap(e.wx, e.wz) < 1.55);
            if let (Some(a), Some(c)) = (panels.next(), panels.next()) {
                let f = Frame::new((a.wx + c.wx) * 0.5, 0., (a.wz + c.wz) * 0.5, yaw, 1.);
                water_column(s, f, h);
            }
        }
        let Some(e) = bay.filter(|e| e.has_door).min_by(|a, b| gap(a.wx, a.wz).total_cmp(&gap(b.wx, b.wz)))
        else {
            continue;
        };
        let f = Frame::new(e.wx, 0., e.wz, yaw, 1.);
        let room = width * 0.5 - gap(e.wx, e.wz);
        match key {
            "relay_09" => rack(s, f),
            "spindle_works" if room >= 3.75 => spools(s, f),
            "drain_works" if room >= 3.1 => baffles(s, f),
            "red_sluice" if room >= 3.17 => winding_gear(s, f, h),
            "ferry_shed" if room >= 3.28 => boat(s, f),
            "saw_mill" if room >= 2.8 => saw(s, f),
            "pine_lodge" if room >= 3.45 => porch(s, f),
            "cold_bunker" if room >= 4.77 => cold_store(s, f),
            "tide_chapel" => horn(s, f),
            "relay_hall" => cables(s, f, h),
            _ => (),
        }
    }
}
