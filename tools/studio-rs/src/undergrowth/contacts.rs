//! The host has no renderer. Carry one packed contact per reachable plant,
//! sorted into eight-metre tiles for both the native simulation and WASM.
use super::{Plant, Vec2};
use std::{collections::BTreeMap, fmt::Write};

#[derive(Default)]
pub(in super::super) struct Contacts(BTreeMap<usize, Vec<u32>>);
impl Contacts {
    pub(super) fn add(&mut self, kind: Plant, p: Vec2, size: f32, lift: f32) {
        use Plant::*;
        // Optical cover and sound are different. A sparse flower stem can
        // touch a passing sleeve without hiding anything from a sentry.
        let (sound, radius) = match kind {
            Tuft => (0, 0.31),
            Bent => (0, 0.38),
            Daisy | Willowherb => (0, 0.24),
            Sedge | Oats => (1, 0.62),
            MoorGrass => (1, 0.57),
            Fern | Bracken => (2, 0.56),
            Privet | Briar => (3, 0.73),
            Hazel | Dogwood => (3, 1.19),
            Ivy | Creeper => return,
        };
        let [x, z] = p.to_array().map(|v| ((v + 512.) * 32.) as u32);
        let cell = ((x >> 8) + 128 * (z >> 8)) as usize;
        let r = (radius * size * 64.).round() as u32;
        let y = (lift * 40. + 6.).round() as u32;
        // See trial::Planting. 2 x 8 bits of position, seven of radius,
        // five of height relative to the ground, two for the sound bank.
        assert!(cell < 128 * 128 && (1..=96).contains(&r) && y < 32);
        self.0
            .entry(cell)
            .or_default()
            .push((x & 255) | ((z & 255) << 8) | (r << 16) | (y << 23) | (sound << 28));
    }
    pub(in super::super) fn emit(&self, src: &mut String) {
        if self.0.is_empty() {
            return;
        }
        let mut starts = Vec::with_capacity(128 * 128 + 1);
        let mut roots = Vec::new();
        for i in 0..128 * 128 {
            starts.push(roots.len() as u32);
            if let Some(row) = self.0.get(&i) {
                roots.extend_from_slice(row);
            }
        }
        starts.push(roots.len() as u32);
        for (name, words) in [("plantRows", starts), ("plantRoots", roots)] {
            writeln!(src, "    static constexpr uint32_t {name}[]={{").unwrap();
            for line in words.chunks(16) {
                for word in line {
                    write!(src, "{word},").unwrap();
                }
                src.push('\n');
            }
            src.push_str("    };\n");
        }
        src.push_str("    m.planting={plantRows,plantRoots};\n");
    }
}
