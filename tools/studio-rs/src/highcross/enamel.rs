//! Powder coat and woven awning matches for the four spot inks in press.hpp.
//! These are weathered, reflective finishes. Apply to details close to the
//! sign, leaving the paper brighter and the surrounding metal visible.
use crate::{
    catalogue,
    mesh_builder::{Frame, MeshStream, Vertex},
    wfc_solver::SolvedBuilding,
};

pub(crate) const RUBINE: [f32; 3] = [0.696, 0.063, 0.267];
pub(crate) const HOT_PINK: [f32; 3] = [0.886, 0.202, 0.533];
pub(crate) const ELECTRIC: [f32; 3] = [0.061, 0.433, 0.833];
pub(crate) const ACID: [f32; 3] = [0.538, 0.808, 0.123];

// Corrugated buildings share material 56 with the shutter blades and
// vents. Only the skin (including the shaded infill) takes the wall finish.
pub(crate) fn wall_faces(b: &SolvedBuilding) -> impl Fn(Vertex) -> bool {
    let sheet = b.style.cladding == "corrugated";
    let paint = catalogue::paint_rgb(&b.style.paint);
    let shade = catalogue::tint(paint, 0.85);
    move |v| {
        matches!(v.mat, 54. | 55.) || (sheet && v.mat == 56. && (v.col == paint || v.col == shade))
    }
}

// Cast a solid corner, then run one graphic from the front onto the return.
// The two faces use the same byte at the fold. There is no extra face on top
// of the wall to flicker in the rain. The placement still records one solid.
pub(crate) fn marked_pier(
    s: &mut MeshStream,
    f: Frame,
    [x, y, z]: [f32; 3],
    [w, h, d]: [f32; 3],
    right: bool,
    stencil: u8,
    paint: [f32; 3],
) {
    let first = s.verts.len();
    f.box3(s, x, y, z, w, h, d, [0.435, 0.45, 0.477], 113.);
    if s.recording() {
        return;
    }
    // Frame::box3 orders front, back, left, right, top, bottom.
    debug_assert_eq!(s.verts.len() - first, 36);
    debug_assert!(stencil < 16);
    if s.verts[first].layer == crate::vista_builder::DISTANT {
        for v in &mut s.verts[first..] {
            v.mat = 123.;
        }
    }
    // The mill plates give the inner reveal a fixed quarter of the
    // stencil for its stripes. The letter must face the road even on
    // narrow piers. City numerals keep their scale through the corner.
    let join = if (6..14).contains(&stencil) {
        if right {
            189
        } else {
            66
        }
    } else {
        (255. * (if right { w } else { d }) / (w + d)).round() as u16
    };
    let sides = if right { [0, 3] } else { [2, 0] };
    for (face, left, end) in [(sides[0], 0, join), (sides[1], join, 255)] {
        let at = first + face * 6;
        for (v, (u, top)) in s.verts[at..at + 6].iter_mut().zip([
            (left, 0),
            (end, 0),
            (end, 1),
            (end, 1),
            (left, 1),
            (left, 0),
        ]) {
            // 13 bits below the material rounding boundary. The exporter
            // strips these before the packed geometry reaches the renderer.
            let code = (stencil as u16 * 256 + u) * 2 + top;
            v.mat = 151. + code as f32 / 65536.;
            v.col = paint;
        }
    }
}

pub(crate) fn stencil_uv(v: Vertex) -> [u8; 3] {
    let code = ((v.mat - 151.) * 65536.).round() as u16;
    [
        (code >> 1) as u8,
        if code & 1 != 0 { 255 } else { 0 },
        (code >> 9) as u8,
    ]
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn folded_paint_has_one_solid_and_one_uv_at_the_seam() {
        for (right, layer, first, second) in [
            (false, 1., 12, 0),
            (true, crate::vista_builder::DISTANT, 0, 18),
        ] {
            for id in 0..16 {
                let build = |s: &mut MeshStream| {
                    let f = Frame::new(-21., 0.4, 10., 1.7, layer);
                    marked_pier(s, f, [0., 0., 2.], [4.1, 3., 1.3], right, id, RUBINE);
                };
                let mut s = MeshStream::with_capacity(36);
                build(&mut s);
                assert_eq!(s.verts.len(), 36);
                assert_eq!(MeshStream::hulls(build).len(), 1);
                assert_eq!(s.verts.iter().filter(|v| v.mat.round() == 151.).count(), 12);
                let start = &s.verts[first..first + 6];
                let end = &s.verts[second..second + 6];
                assert_eq!(stencil_uv(start[0]), [0, 0, id]);
                assert_eq!(stencil_uv(end[2]), [255, 255, id]);
                for (a, b) in [(start[1], end[0]), (start[2], end[4])] {
                    assert_eq!(a.pos, b.pos);
                    assert_eq!(stencil_uv(a), stencil_uv(b));
                    assert_eq!(stencil_uv(a)[2], id);
                }
            }
        }
    }
}
