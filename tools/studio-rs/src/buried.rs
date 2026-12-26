//! Strip faces embedded in opaque solids from the two large district packs.
//! Starts and counts in the native and WebGL draw tables are floats. Every
//! vertex offset must therefore remain exactly representable in 24 bits.
//! Run after lights and gameplay are solved, before triangle subdivision.
//!
//! Recognise only the complete six quads emitted by Frame::box3, including
//! their closing triangles. A door frame, decal or open window is never a
//! blocker inferred from bounds. Accept a face only if *all three* corners
//! lie inside one convex solid. Edges near a join stay, even at a very small
//! intersection. No reliance on camera positions or hand-picked view cones.
use super::{Vertex, LOCAL_SPACE};
use crate::vista_builder::DISTANT;
use glam::Vec3;
use std::collections::HashMap;

#[derive(Clone, Copy)]
struct Solid {
    centre: Vec3,
    across: Vec3,
    half: Vec3,
    distant: bool,
}

const EPS: f32 = 2.0 / LOCAL_SPACE;
const CELL: f32 = 1.75;
fn bucket(p: Vec3) -> [i32; 3] {
    (p / CELL).floor().as_ivec3().to_array()
}

impl Solid {
    fn read(block: &[Vertex]) -> Option<Self> {
        // Probe the two shared bottom corners first. Most triangles belong
        // to the terrain, turned stock or imported props and fail here.
        if block[13].pos != block[0].pos
            || block[18].pos != block[1].pos
            || block[0].norm[1].abs() > 0.001
        {
            return None;
        }
        let layer = block[0].layer;
        if layer > 2.5 && layer != DISTANT {
            return None;
        }
        let mat = block[0].mat;
        if !matches!(mat.round() as u8,0|2..=5|12|13|54..=59|82|90|113..=118|120..=126|135..=145)
            || mat.fract() != 0.
        {
            return None;
        }
        let indices = [
            0, 1, 2, 2, 4, 0, 6, 7, 8, 8, 10, 6, 7, 0, 4, 4, 8, 7, 1, 6, 10, 10, 2, 1, 4, 2, 10,
            10, 8, 4, 7, 6, 1, 1, 0, 7,
        ];
        if !block
            .iter()
            .zip(indices)
            .all(|(v, i)| v.pos == block[i].pos && v.mat == mat && v.layer == layer)
        {
            return None;
        }
        let pt = |i: usize| Vec3::from(block[i].pos);
        let w = pt(1) - pt(0);
        let d = pt(0) - pt(7);
        let h = pt(4).y - pt(0).y;
        let size = Vec3::new(w.length(), h, d.length());
        if !size.is_finite() || size.min_element() < 0.018 || size.max_element() > 190. {
            return None;
        }
        let across = w / size.x;
        if across.y != 0. {
            return None;
        }
        let normal = across.cross(Vec3::Y);
        let centre = (pt(7) + pt(2)) * 0.5;
        let half = size * 0.5;
        // Check every corner against the oriented prism. This also excludes
        // trapezoidal or bent instances with the same vertex ordering.
        for (i, x, y, z) in [
            (0, -1., -1., 1.),
            (1, 1., -1., 1.),
            (2, 1., 1., 1.),
            (4, -1., 1., 1.),
            (6, 1., -1., -1.),
            (7, -1., -1., -1.),
            (8, -1., 1., -1.),
            (10, 1., 1., -1.),
        ] {
            let q = centre + across * (x * half.x) + normal * (z * half.z) + Vec3::Y * (y * half.y);
            if pt(i).distance_squared(q) > 0.0005 * 0.0005 {
                return None;
            }
        }
        Some(Self {
            centre,
            across,
            half: half - Vec3::splat(EPS),
            distant: layer == DISTANT,
        })
    }
    #[inline]
    fn inside(&self, p: Vec3) -> bool {
        let d = p - self.centre;
        d.y.abs() < self.half.y
            && (self.across.x * d.x + self.across.z * d.z).abs() < self.half.x
            && (self.across.x * d.z - self.across.z * d.x).abs() < self.half.z
    }
}

#[derive(Default)]
pub(super) struct Interior {
    cells: HashMap<[i32; 3], Vec<u32>>,
    solids: Vec<Solid>,
}
impl Interior {
    pub(super) fn new(verts: &[Vertex]) -> Self {
        let mut out = Self::default();
        let mut at = 0;
        while at + 36 <= verts.len() {
            let Some(b) = Solid::read(&verts[at..at + 36]) else {
                at += 3;
                continue;
            };
            at += 36;
            let extent = b.across.abs() * b.half.x
                + Vec3::Y * b.half.y
                + b.across.cross(Vec3::Y).abs() * b.half.z;
            let [l, lo, m] = bucket(b.centre - extent);
            let [r, hi, n] = bucket(b.centre + extent);
            let index = out.solids.len() as u32;
            out.solids.push(b);
            for x in l..=r {
                for z in m..=n {
                    for y in lo..=hi {
                        out.cells.entry([x, y, z]).or_default().push(index);
                    }
                }
            }
        }
        out
    }
    #[inline]
    pub(super) fn hides(&self, t: &[Vertex]) -> bool {
        // The chart compiler recovers eaves from the upward tar faces even
        // where the playable building is capped by a much taller wing.
        if matches!(t[0].mat.round() as u8, 13 | 86) && t[0].norm[1] > 0.97 {
            return false;
        }
        let p = Vec3::from(t[0].pos);
        let Some(candidates) = self.cells.get(&bucket(p)) else {
            return false;
        };
        let distant = t[0].layer == DISTANT;
        candidates.iter().any(|&i| {
            let b = &self.solids[i as usize];
            b.distant == distant
                && b.inside(p)
                && b.inside(t[1].pos.into())
                && b.inside(t[2].pos.into())
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::mesh_builder::{Frame, MeshStream};

    #[test]
    fn only_complete_buried_faces_are_removed() {
        let mut s = MeshStream::with_capacity(100);
        let f = Frame::new(-146., 1., 73., 0.842, 1.);
        let c = [0.31, 0.33, 0.44];
        f.box3(&mut s, 0., 0., 0., 5., 1., 1., c, 0.);
        let index = Interior::new(&s.verts);
        assert_eq!(index.solids.len(), 1);
        assert!(!s.verts.chunks_exact(3).any(|t| index.hides(t)));
        let mut test = |end, z, layer| {
            s.tri(
                f.pt(-1., 0.3, z),
                f.pt(1., 0.55, z),
                f.pt(end, 0.75, z),
                c,
                0.,
                layer,
                None,
            );
            index.hides(&s.verts[s.verts.len() - 3..])
        };
        assert!(test(1.3, 0., 1.));
        assert!(!test(2.6, 0., 1.));
        assert!(!test(1.3, 0.499, 1.));
        assert!(!test(1.3, 0., DISTANT));
        // Preserve the physical roof footprint underneath a tower.
        let mut roof: Vec<_> = s.verts[36..39].to_vec();
        for v in &mut roof {
            v.mat = 13.;
            v.norm = [0., 1., 0.];
        }
        assert!(!index.hides(&roof));
        // One missing face means it cannot hide a triangle.
        assert!(Interior::new(&s.verts[6..]).solids.is_empty());
    }
}
