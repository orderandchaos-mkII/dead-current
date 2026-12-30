//! Shared furniture and street props in the shipped district packs.
//! Keep source geometry for the editor, collision, survey and practical
//! lights. Only factor out complete, unchanged placements in the last pass.
use super::{
    clamp_i16, clamp_u8, mesh_builder, surface_edges, AssetLibrary, SolvedScene, Tri3, Vertex,
};
use crate::mesh_builder::survey::{Placement, Survey};
use std::collections::BTreeMap;

#[derive(Default)]
pub(super) struct Pack {
    pub replaced: Vec<bool>,
    pub tree_feet: Vec<[f32; 3]>,
    models: Vec<Model>,
}

struct Model {
    vertices: Vec<u8>,
    transforms: Vec<[f32; 8]>,
}

// Match the final paint as well as the asset ID. Tint, bulb substitutions
// and the world-space direction of planks all distinguish variants.
fn finish(p: &Placement, source: &[f32], placed: &[Vertex]) -> Option<Vec<u8>> {
    let [x, y, z, angle, scale] = p.transform;
    if !(0.01..=32.).contains(&scale) || p.layer > 2.5 {
        return None;
    }
    let (sn, cs) = angle.sin_cos();
    let mut key = Vec::with_capacity(placed.len() * 5);
    for (v, local) in placed.iter().zip(source.chunks_exact(10)) {
        let [a, b, c] = [local[0], local[1], local[2]].map(|n| n * scale);
        let pos = [x + a * cs + c * sn, y + b, z - a * sn + c * cs];
        let normal = [
            local[3] * cs + local[5] * sn,
            local[4],
            -local[3] * sn + local[5] * cs,
        ];
        if v.layer != p.layer
            || pos
                .iter()
                .zip(v.pos)
                .chain(normal.iter().zip(v.norm))
                .any(|(a, b)| !(a - b).is_finite() || (a - b).abs() > 0.0001)
            || pos[0].abs() > 495.
            || pos[2].abs() > 495.
            || !(-14.0..=58.0).contains(&pos[1])
        {
            return None;
        }
        let mut mat = clamp_u8(v.mat);
        let finish = mesh_builder::finishes::packed(v.mat);
        // Keep deformed vegetation, wires, decals with UV payloads, walls
        // and special purpose shaders in their original packed ranges.
        if !matches!(mat, 0 | 1 | 3 | 7 | 13 | 15 | 82)
            || finish & 15 == 10
            || (mat != 13 && v.mat.fract() != 0.)
        {
            return None;
        }
        if mat == 13 && p.layer == 0. && v.norm[1] > 0.86 {
            mat = 90;
        }
        key.extend(v.col.map(|c| clamp_u8(c * 255.)));
        key.extend([mat, finish]);
    }
    Some(key)
}

impl Pack {
    // Rooted plants use the regular 24-byte instanced format. Pay the mesh
    // cost once per species. The two spare bytes carry wind and leaf ink.
    pub(super) fn add_plants(&mut self, vertices: Vec<u8>, transforms: Vec<[f32; 8]>) {
        if transforms.is_empty() {
            return;
        }
        assert!(!vertices.is_empty() && vertices.len() % 72 == 0);
        self.models.push(Model {
            vertices,
            transforms,
        });
    }

    fn expanded_triangles(&self) -> usize {
        self.models
            .iter()
            .map(|m| m.vertices.len() / 72 * m.transforms.len())
            .sum()
    }

    pub(super) fn check_size(&self) -> Result<(), String> {
        let copies: usize = self.models.iter().map(|m| m.transforms.len()).sum();
        let expanded = self.expanded_triangles() * 3;
        if copies > 131_072 || expanded > 20_000_000 {
            return Err(format!(
                "District exceeds the instance budget ({copies} placements, {expanded} expanded vertices)"
            ));
        }
        Ok(())
    }

    pub fn new(
        survey: &Survey,
        world: &[Vertex],
        assets: &AssetLibrary,
        scene: &SolvedScene,
    ) -> Self {
        let mut groups = BTreeMap::<(&str, Vec<u8>), Vec<&Placement>>::new();
        let mut tree_feet = Vec::new();
        for p in &survey.placements {
            let Some((source, id)) = p.key.split_once(':') else {
                continue;
            };
            let Some(m) = assets.get(source, id) else {
                continue;
            };
            let count = m.verts.len() / 10;
            if count < 36 || count % 3 != 0 || p.start + count > world.len() {
                continue;
            }
            // Street trees flare much wider than their collision trunk.
            // Measure the section of the actual mesh at its planting line.
            if crate::footprint::trunk(id, 1.).is_some() {
                let [x, _, z, _, scale] = p.transform;
                let mut radius = 0.0_f32;
                for tri in m.verts.chunks_exact(30) {
                    for (a, b) in [(0, 10), (10, 20), (20, 0)] {
                        let (y, h) = (tri[a + 1], tri[b + 1]);
                        if (y > 0.) == (h > 0.) {
                            continue;
                        }
                        let at = |i: usize| tri[a + i] + (tri[b + i] - tri[a + i]) * y / (y - h);
                        radius = radius.max(at(0).hypot(at(2)));
                    }
                }
                tree_feet.push([x, z, radius * scale]);
            }
            if let Some(key) = finish(p, &m.verts, &world[p.start..p.start + count]) {
                groups.entry((&p.key, key)).or_default().push(p);
            }
        }

        let mut pack = Self {
            replaced: vec![false; world.len() / 3],
            tree_feet,
            models: vec![],
        };
        for ((name, key), group) in groups {
            let (source, id) = name.split_once(':').unwrap();
            let local = &assets.get(source, id).unwrap().verts;
            let n = local.len() / 10;
            // A model entails a draw in each pass that sees it. Leave rare
            // and particularly small sets batched with the surrounding cell.
            if group.len() < 3 || (group.len() - 1) * n / 3 < 480 {
                continue;
            }
            let sample = &world[group[0].start..group[0].start + n];
            let faces: Vec<_> = sample
                .chunks_exact(3)
                .map(|f| Tri3 {
                    v: [f[0], f[1], f[2]],
                })
                .collect();
            let creases = surface_edges::creases(&faces);
            let mut vertices = Vec::with_capacity(n * 24);
            for (i, v) in local.chunks_exact(10).enumerate() {
                for a in &v[..3] {
                    vertices.extend(a.to_le_bytes())
                }
                let len = (v[3] * v[3] + v[4] * v[4] + v[5] * v[5]).sqrt().max(1e-5);
                for a in &v[3..6] {
                    vertices.extend(clamp_i16(a / len * 32767.).to_le_bytes());
                }
                vertices.extend(&key[i * 5..i * 5 + 4]);
                vertices.extend([128 | creases[i / 3], key[i * 5 + 4]]);
            }
            let mut transforms = Vec::with_capacity(group.len());
            for p in group {
                let [x, y, z, yaw, scale] = p.transform;
                let grade = clamp_u8((scene.terrain.macro_height(x, z) + 6.) * 8.);
                let (sn, cs) = yaw.sin_cos();
                let range = &mut pack.replaced[p.start / 3..(p.start + n) / 3];
                assert!(!range.contains(&true), "overlapping instances of {name}");
                range.fill(true);
                transforms.push([
                    x,
                    y,
                    z,
                    scale,
                    sn,
                    cs,
                    grade as f32,
                    // Floor group for conservative portal tests. Exterior
                    // copies and unclassified dressing use the open world.
                    p.building
                        .map_or(-1., |i| (i * 32 + p.level as usize) as f32),
                ]);
            }
            pack.models.push(Model {
                vertices,
                transforms,
            });
        }
        pack
    }

    pub fn write(&self, out: &mut Vec<u8>) {
        let models = self.models.len();
        let vertices: usize = self.models.iter().map(|m| m.vertices.len() / 24).sum();
        let placements: usize = self.models.iter().map(|m| m.transforms.len()).sum();
        let faces = self.expanded_triangles();
        println!("Shared geometry: {faces} triangles in {placements} placements of {models} models ({} source triangles)",vertices/3);
        out.extend(b"DCI1");
        for value in [models, vertices, placements] {
            out.extend((value as u32).to_le_bytes());
        }
        for m in &self.models {
            for value in [m.vertices.len() / 24, m.transforms.len()] {
                out.extend((value as u32).to_le_bytes());
            }
            out.extend(&m.vertices);
            for t in &m.transforms {
                for a in t {
                    out.extend(a.to_le_bytes());
                }
            }
        }
    }
}
