//! Shared construction details. All dimensions below are in metres.
use super::{Frame, MeshStream};
pub(super) type Dye = [f32; 3];
pub(super) const INK: Dye = [0.054, 0.067, 0.106];
pub(super) const STEEL: Dye = [0.196, 0.243, 0.291];
pub(super) const RIM: Dye = [0.559, 0.615, 0.661];
pub(super) const CEMENT: Dye = [0.411, 0.431, 0.474];
pub(super) const CHALK: Dye = [0.807, 0.811, 0.824];
pub(super) const OCHRE: Dye = [0.90, 0.559, 0.129];
pub(super) const VERMILION: Dye = [0.854, 0.181, 0.076];
pub(super) const TEAL: Dye = [0.091, 0.265, 0.319];
pub(super) const AMBER: Dye = [1., 0.48, 0.142];
pub(super) const TUBE: Dye = [0.52, 1., 0.888];
pub(super) const ICE: Dye = [0.56, 0.788, 1.];
pub(super) const STOP: Dye = [1., 0.102, 0.062];

pub(super) fn tint(col: Dye, factor: f32) -> Dye {
    col.map(|x| (x * factor).min(1.))
}
pub(super) fn run(f: Frame, x: f32, y: f32, z: f32, angle: f32) -> Frame {
    f.local(x, y, z, angle, 1.)
}

// Shared with highcross-art.cpp. Preserve all four corners through batching.
pub(super) fn print(s: &mut MeshStream, f: Frame, id: u8, x: f32, y: f32, z: f32, w: f32, h: f32, lit: bool) {
    if s.recording() {
        return;
    }
    let start = s.verts.len();
    f.decal(s, x, y, z, w, h, if lit { [0.93; 3] } else { [1.; 3] }, if lit { 112. } else { 111. });
    register(s, start, id);
}

pub(super) fn register(s: &mut MeshStream, start: usize, id: u8) {
    debug_assert!(id < 48 || (87..144).contains(&id));
    debug_assert_eq!(s.verts.len() - start, 6);
    for (v, corner) in s.verts[start..].iter_mut().zip([0, 1, 3, 3, 2, 0]) {
        v.mat += (id as f32 * 4. + corner as f32) / super::PRINT_SCALE;
    }
}

pub(super) fn plate(s: &mut MeshStream, f: Frame, id: u8, w: f32, h: f32, lit: bool) {
    if s.recording() {
        return;
    }
    let depth = if lit { 0.139 } else { 0.045 };
    f.box3(s, 0., -0.028, 0., w + 0.056, h + 0.056, depth, INK, 0.);
    f.box3(s, 0., -0.007, depth * 0.5, w + 0.015, h + 0.015, 0.012, RIM, 0.);
    print(s, f, id, 0., 0., depth * 0.5 + 0.013, w, h, lit);
    for x in [-1., 1.] {
        for y in [0.023, h - 0.023] {
            f.box3(s, x * (w * 0.5 - 0.022), y - 0.007, depth * 0.5 + 0.016, 0.016, 0.016, 0.009, STEEL, 0.);
        }
    }
}

pub(super) fn batten(s: &mut MeshStream, f: Frame, length: f32, col: Dye) {
    if s.recording() {
        return;
    }
    f.box3(s, 0., 0., 0., length, 0.136, 0.201, INK, 3.);
    f.box3(s, 0., -0.036, 0., length - 0.135, 0.081, 0.142, col, 74.);
    for side in [-1., 1.] {
        f.box3(s, side * (length * 0.5 - 0.067), -0.05, 0., 0.056, 0.168, 0.22, STEEL, 0.);
    }
}

pub(super) fn grille(s: &mut MeshStream, f: Frame, w: f32, h: f32, count: i32) {
    f.box3(s, 0., 0., 0., w, h, 0.11, INK, 0.);
    if s.recording() {
        return;
    }
    let step = h / count as f32;
    for i in 0..count {
        f.box3(s, 0., i as f32 * step + 0.015, 0.052, w - 0.073, step * 0.44, 0.085, STEEL, 0.);
    }
    for x in [-1., 1.] {
        f.box3(s, x * (w * 0.5 - 0.029), 0., 0.05, 0.047, h, 0.124, RIM, 0.);
    }
}
pub(super) fn duct(s: &mut MeshStream, f: Frame, h: f32, r: f32, col: Dye) {
    if s.recording() {
        return;
    }
    f.cyl(s, 0., 0., 0., r, h, col, 3., 8, r, 1.);
    let mut y = 0.51;
    while y < h - 0.13 {
        f.cyl(s, 0., y, 0., r + 0.026, 0.077, INK, 0., 8, r + 0.026, 1.);
        f.cyl(s, 0., y + 0.05, 0., r + 0.03, 0.021, RIM, 0., 8, r + 0.03, 1.);
        y += 2.37;
    }
}

// Four enamel strips on one print sheet. BOOK order is shared with
// directory(). The packer resolves these UVs to ordinary printed ink.
pub(super) fn tenant(s: &mut MeshStream, f: Frame, index: usize, w: f32) {
    if s.recording() {
        return;
    }
    let h = w * 0.25;
    f.box3(s, 0., -0.039, 0., w + 0.086, h + 0.082, 0.125, INK, 115.);
    f.box3(s, 0., -0.017, 0.051, w + 0.032, h + 0.033, 0.046, STEEL, 3.);
    strip(s, run(f, 0., 0., 0.09, 0.), index, w, h);
}

pub(super) fn strip(s: &mut MeshStream, f: Frame, index: usize, w: f32, h: f32) {
    if s.recording() {
        return;
    }
    let at = s.verts.len();
    f.decal(s, 0., 0., 0., w, h, [1.; 3], 129.);
    assert!(index < 108);
    for (v, corner) in s.verts[at..].iter_mut().zip([0, 1, 3, 3, 2, 0]) {
        v.mat += (index * 4 + corner) as f32 / 1024.;
    }
}
