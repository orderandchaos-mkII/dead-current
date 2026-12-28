//! Ground prepared by tools/districts/plots. Keep it in ordinary street
//! batches so every renderer, the overhead camera and visibility use the same
//! geometry. The authoring tool can request the uncut survey for a new bake.
use super::{clamp_u8, CollBlock, Tri3, Vertex, LOCAL_SPACE};
use flate2::read::GzDecoder;
use std::{collections::HashMap, io::Read, path::Path};

#[derive(serde::Deserialize)]
pub(super) struct Plots {
    // Grid coordinates, pigment, normal, material and a local pair of UVs.
    vertices: Vec<[i32; 12]>,
    faces: Vec<[u32; 3]>,
    solids: Vec<[f32; 7]>,
    corners: Vec<[i32; 7]>,
    foundation: usize,
    pub atlas: serde_json::Value,
}

pub(super) fn load(root: &Path, name: &str) -> Result<Plots, String> {
    let path = root.join("design/maps").join(name).join("surface.json.gz");
    let mut bytes = Vec::new();
    std::fs::File::open(&path)
        .and_then(|file| GzDecoder::new(file).read_to_end(&mut bytes))
        .map_err(|e| format!("read {}: {e}", path.display()))?;
    let plots: Plots =
        serde_json::from_slice(&bytes).map_err(|e| format!("{}: {e}", path.display()))?;
    if plots.faces.is_empty() || plots.solids.is_empty() || plots.corners.is_empty() {
        return Err(format!("Incomplete ground in {}", path.display()));
    }
    Ok(plots)
}

pub(super) fn paving(mat: u8) -> bool {
    matches!(mat, 161..=183 | 193..=215)
}

// On a facing course the normal is up. Use its two redundant axes and
// the three detail bytes for two signed 19-bit UVs at 1/512 metre. The
// high bytes must survive normalized signed GL_BYTE vertex attributes.
pub(super) fn course(norm: [f32; 3]) -> ([i8; 3], [u8; 3]) {
    let [u, _, v] = norm.map(|c| (c * LOCAL_SPACE).round() as i32);
    debug_assert!((-262144..262144).contains(&u) && (-262144..262144).contains(&v));
    let n = [(u >> 12) as i8, 127, (v >> 12) as i8];
    let uv = [u as u8, v as u8, (((u >> 8) & 15) | ((v >> 4) & 240)) as u8];
    (n, uv)
}

impl Plots {
    pub fn obstacles(&self, blocks: &mut Vec<CollBlock>) {
        blocks.extend(
            self.solids
                .iter()
                .map(|&[x, z, w, d, y, h, tag]| CollBlock {
                    x,
                    z,
                    w,
                    d,
                    y,
                    h,
                    sheet: tag as i32,
                }),
        );
    }

    // A joint is keyed in world coordinates, never by draw order. All copies
    // of a kerb vertex meet the same ramp, including duplicates across cells.
    pub fn set_out(&self, triangles: &mut Vec<Tri3>) -> Result<(), String> {
        let mut corners: HashMap<_, _> = self
            .corners
            .iter()
            .map(|&[m, x, y, z, a, b, c]| {
                (
                    [m, x, y, z],
                    ([a, b, c].map(|v| v as f32 / LOCAL_SPACE), false),
                )
            })
            .collect();
        let start = triangles.len();
        triangles.retain_mut(|tri| {
            let v = tri.v[0];
            if v.layer != 0. {
                return true;
            }
            let mat = clamp_u8(v.mat);
            // The full flat foundation is retessellated as one sheet, including
            // the unpaved parts. Preserve slopes, transport, paint and platforms.
            if matches!(mat, 116 | 134) && tri.v.iter().all(|p| p.pos[1].abs() < 0.5 / LOCAL_SPACE)
            {
                return false;
            }
            if !matches!(mat, 13 | 54 | 90) {
                return true;
            }
            let rgb = v.col.map(|x| clamp_u8(x * 255.));
            let side = mat == 13 && v.norm[1].abs() < 0.003 && rgb == [112, 117, 128];
            let top = v.norm[1] > 0.86
                && matches!(rgb, [148, 153, 163] | [110, 115, 125] | [117, 115, 110]);
            if side || top {
                for point in &mut tri.v {
                    let [x, y, z] = point.pos.map(|c| (c * LOCAL_SPACE).round() as i32);
                    if let Some((new, found)) =
                        corners.get_mut(&[if side { 13 } else { 90 }, x, y, z])
                    {
                        point.pos = *new;
                        *found = true;
                    }
                    if side {
                        // The lit return is cast stone, never the actor material.
                        point.mat = 113.;
                        point.col = [147., 144., 134.].map(|c| c / 255.);
                    }
                }
            }
            true
        });
        let replaced = start - triangles.len();
        if replaced != self.foundation || corners.values().any(|(_, seen)| !*seen) {
            let missing = corners
                .iter()
                .find(|(_, (_, seen))| !*seen)
                .map(|(key, _)| key);
            return Err(format!(
                "Rebake property plots. Foundation {replaced}/{}, missing kerb {missing:?}",
                self.foundation
            ));
        }
        let points: Vec<Vertex> = self
            .vertices
            .iter()
            .map(|&[x, y, z, r, g, b, i, j, k, m, u, v]| Vertex {
                pos: [x, y, z].map(|c| c as f32 / LOCAL_SPACE),
                col: [r, g, b].map(|c| c as f32 / 255.),
                norm: if paving(m as u8) {
                    [u as f32 / LOCAL_SPACE, 1., v as f32 / LOCAL_SPACE]
                } else {
                    [i, j, k].map(|c| c as f32 / 127.)
                },
                mat: m as f32,
                layer: 0.,
            })
            .collect();
        triangles.reserve(self.faces.len());
        for &face in &self.faces {
            let tri = Tri3 {
                v: face.map(|i| points[i as usize]),
            };
            super::subdivide_tri(tri, 24., triangles, 16);
        }
        Ok(())
    }
}

#[test]
fn metred_coordinates_survive_packing() {
    for u in [-262144, -136923, -4097, -2, -1, 0, 1, 4095, 4096, 262143] {
        for v in [-262144, -12804, 1353, 257377, 262143] {
            let (n, b) = course([u as f32 / 512., 1., v as f32 / 512.]);
            assert_eq!(
                u,
                (n[0] as i32) * 4096 + (b[2] as i32 & 15) * 256 + b[0] as i32
            );
            assert_eq!(
                v,
                (n[2] as i32) * 4096 + (b[2] as i32 >> 4) * 256 + b[1] as i32
            );
        }
    }
}
