//! Opt-in tracing of editable instances during a mesh pass.
use super::{Frame, Vertex};
use serde::Serialize;
use std::ops::Range;

#[derive(Default)]
pub(crate) struct Survey {
    pub building: Option<usize>,
    pub level: u32,
    pub automatic: bool,
    pub shells: Vec<Range<usize>>,
    pub placements: Vec<Placement>,
    pub fittings: Vec<Fitted>,
}

#[derive(Serialize)]
pub(crate) struct Placement {
    pub key: String,
    #[serde(skip)]
    pub start: usize,
    pub transform: [f32; 5],
    pub building: Option<usize>,
    pub level: u32,
    automatic: bool,
    pub layer: f32,
}

impl Survey {
    pub fn begin_building(&mut self, range: Range<usize>) {
        self.building = Some(self.shells.len());
        self.shells.push(range);
    }

    pub fn place(&mut self, source: &str, id: &str, transform: [f32; 5], layer: f32, start: usize) {
        self.placements.push(Placement {
            key: format!("{source}:{id}"),
            start,
            transform,
            building: self.building,
            level: self.level,
            automatic: self.automatic,
            layer,
        });
    }
}

pub(crate) struct Fitted {
    pub address: &'static str,
    pub name: &'static str,
    pub level: u32,
    pub range: Range<usize>,
    pub frame: Frame,
}

impl Fitted {
    pub fn transform(&self) -> [f32; 5] {
        let f = self.frame;
        [f.ox, f.oy, f.oz, f.sn.atan2(f.cs), 1.]
    }

    // Reverse the world transform of the captured specimen once for reuse.
    pub fn local_mesh(&self, mesh: &[Vertex]) -> Vec<Vertex> {
        let f = self.frame;
        mesh[self.range.clone()]
            .iter()
            .map(|v| {
                let [x, y, z] = v.pos;
                let [nx, ny, nz] = v.norm;
                Vertex {
                    pos: [
                        (x - f.ox) * f.cs - (z - f.oz) * f.sn,
                        y - f.oy,
                        (z - f.oz) * f.cs + (x - f.ox) * f.sn,
                    ],
                    norm: [nx * f.cs - nz * f.sn, ny, nz * f.cs + nx * f.sn],
                    ..*v
                }
            })
            .collect()
    }
}
impl Survey {
    pub fn fitted(
        &mut self,
        address: &'static str,
        name: &'static str,
        level: u32,
        frame: Frame,
        range: Range<usize>,
    ) {
        self.fittings.push(Fitted {
            address,
            name,
            level,
            frame,
            range,
        });
    }
}
