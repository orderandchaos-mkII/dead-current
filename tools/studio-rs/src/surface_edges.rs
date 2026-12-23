//! Bake a crease mask into the existing 16-byte district vertex. Imported
//! meshes, loose fittings and generated architecture use the same rule.
//! A diagonal between coplanar triangles is never a painted edge.
use super::{clamp_u8, Tri3, LOCAL_SPACE};
use crate::mesh_builder::{WIRE_FACE, WIRE_SIDE};
use std::collections::HashMap;

pub(super) fn solid(mat: u8) -> bool {
    matches!(mat, 0 | 3 | 13 | 82)
}

pub(super) fn creases(tris: &[Tri3]) -> Vec<u8> {
    let mut masks = vec![0; tris.len()];
    // Work one spatial batch at a time. Snap to the same millimetre grid
    // as the renderer so independent copies of an edge meet after export.
    let mut seen = HashMap::with_capacity(tris.len());
    for (index, t) in tris.iter().enumerate() {
        let mat = t.v[0].mat;
        if !solid(clamp_u8(mat)) || mat == WIRE_FACE || mat == WIRE_SIDE {
            continue;
        }
        let pts = t.v.map(|v| v.pos.map(|a| (a * LOCAL_SPACE).round() as i32));
        let n = t.v[0].norm;
        for k in 0..3 {
            // Bit k identifies the edge opposite vertex k.
            let a = pts[(k + 1) % 3];
            let b = pts[(k + 2) % 3];
            if (0..3).all(|i| (a[i] - b[i]).abs() < 14) {
                continue;
            }
            let edge = if a < b { (a, b) } else { (b, a) };
            let (other, bit, m) = *seen.entry(edge).or_insert((index, 1u8 << k, n));
            if index != other && (n[0] * m[0] + n[1] * m[1] + n[2] * m[2]).abs() < 0.87 {
                masks[index] |= 1 << k;
                masks[other] |= bit;
            }
        }
    }
    masks
}

// The two triangles of a vertical span have opposite winding along the
// cable. Store the offset from its centre in 1/2048 m, plus the local slope.
pub(super) fn wire(t: &Tri3) -> [[u8; 3]; 3] {
    let [a, b, c] = t.v.map(|v| v.pos);
    let offset = (b[1] - c[1]) * 0.5;
    let span = (b[0] - a[0]).hypot(b[2] - a[2]).max(0.001);
    let slope = (a[1] - b[1]) * offset.signum() / span;
    [offset, offset, -offset]
        .map(|r| [clamp_u8(128. + r * 2048.), clamp_u8(128. + 127. * slope), 0])
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::mesh_builder::MeshStream;

    #[test]
    fn shared_fold_not_the_diagonal_gets_ink() {
        let mut s = MeshStream::with_capacity(12);
        let a = [0., 0., 0.];
        let b = [1., 0., 0.];
        let c = [1., 1., 0.];
        let e = [1., 0., 1.];
        s.quad(a, b, c, [0., 1., 0.], a, 3., 1., None);
        s.quad(e, [1., 1., 1.], c, b, a, 13., 1., None);
        let tris: Vec<_> = s
            .verts
            .chunks_exact(3)
            .map(|v| Tri3 {
                v: [v[0], v[1], v[2]],
            })
            .collect();
        assert_eq!(creases(&tris), [1, 0, 0, 4]);
    }

    #[test]
    fn both_wire_triangles_recover_the_same_sloped_centreline() {
        let mut s = MeshStream::with_capacity(6);
        s.quad(
            [0., 1.98, 0.],
            [4., 2.98, 0.],
            [4., 3.02, 0.],
            [0., 2.02, 0.],
            [0.; 3],
            WIRE_FACE,
            1.,
            None,
        );
        for v in s.verts.chunks_exact(3) {
            let data = wire(&Tri3 {
                v: [v[0], v[1], v[2]],
            });
            for (p, [offset, slope, _]) in v.iter().zip(data) {
                let y = p.pos[1] - (offset as f32 - 128.) / 2048.;
                assert!((y - 2. - p.pos[0] / 4.).abs() < 0.0005);
                assert_eq!(slope, 160);
            }
        }
    }
}
