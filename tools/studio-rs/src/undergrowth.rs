//! Root the vegetation in the finished surface survey. Baked once alongside
//! the layout, so the host, a browser and every native preset share the same
//! stands. Nothing is populated in a moving circle around a player.
use super::{clamp_u8, game_floor, instances::Pack, CollBlock, ExportedLayout, Tri3};
use crate::cordon;
use glam::{vec2, vec3, Vec2, Vec3, Vec3Swizzles};
use std::f32::consts::TAU;

#[path = "undergrowth/art.rs"]
mod art;
#[path = "undergrowth/tree_pits.rs"]
mod tree_pits;
use art::Plant;
#[path = "undergrowth/contacts.rs"]
mod contacts;
pub(super) use contacts::Contacts;

// Half-metre sampling matches the finished plot footstep grid. Test the
// jittered position against the real triangle, including raised soil beds.
const SIDE: usize = 2048;
const HALF: f32 = 512.;
const SEAM: u8 = 1;
const MEADOW: u8 = 2;
const FOREST: u8 = 3;
const GARDEN: u8 = 4;

fn hash(mut x: u32) -> u32 {
    x = (x ^ (x >> 16)).wrapping_mul(0x7feb352d);
    x = (x ^ (x >> 15)).wrapping_mul(0x846ca68b);
    x ^ (x >> 16)
}
fn unit(x: u32) -> f32 {
    (hash(x) >> 8) as f32 / 16777216.
}
fn coord(x: f32) -> usize {
    ((x + HALF) * 2.).clamp(0., (SIDE - 1) as f32) as usize
}
fn idx(p: Vec2) -> usize {
    coord(p.x) + coord(p.y) * SIDE
}
fn root(i: usize) -> Vec2 {
    let x = i as u32;
    (vec2((i % SIDE) as f32, (i / SIDE) as f32) + 0.05 + 0.90 * vec2(unit(x), unit(x ^ 0xd01fe34a)))
        * 0.5
        - HALF
}
// Multiple wavelengths break up obvious rows and keep species in colonies.
fn field(p: Vec2, seed: u32) -> f32 {
    let a = p.floor();
    let delta = p - a;
    let t = delta * delta * (3. - 2. * delta);
    let f = |x: i32, y: i32| {
        unit(seed ^ (a.x as i32 + x) as u32 ^ ((a.y as i32 + y) as u32).wrapping_mul(12509))
    };
    let line = |y| f(0, y) * (1. - t.x) + f(1, y) * t.x;
    line(0) * (1. - t.y) + line(1) * t.y
}
#[derive(Clone, Copy)]
struct Cell {
    height: f32,
    soil: u8,
    shade: bool,
    edge: bool,
    clear: bool,
}
impl Default for Cell {
    fn default() -> Self {
        Self {
            height: -100.,
            soil: 0,
            shade: false,
            edge: false,
            clear: false,
        }
    }
}

struct Ground(Vec<Cell>);
impl Ground {
    fn area(&mut self, lo: Vec2, hi: Vec2, mut paint: impl FnMut(Vec2, &mut Cell)) {
        for z in coord(lo.y)..=coord(hi.y) {
            for x in coord(lo.x)..=coord(hi.x) {
                let i = x + z * SIDE;
                let p = root(i);
                if p.cmpge(lo).all() && p.cmple(hi).all() {
                    paint(p, &mut self.0[i]);
                }
            }
        }
    }
    fn keep_out(&mut self, p: Vec2, radius: f32) {
        self.area(p - radius, p + radius, |q, c| {
            if p.distance_squared(q) < radius * radius {
                c.clear = true
            }
        });
    }
    fn soil(tri: &Tri3, works: bool) -> Option<u8> {
        let v = tri.v[0];
        if v.layer != 0. {
            return None;
        }
        let m = super::street_material(v);
        let course = m & 31;
        Some(match m {
            // A street surface or a raised pavement always wins over the
            // foundation underneath. Thin markings never make a new soil.
            2 | 11 | 90 => 0,
            116 => SEAM,
            134 if works => FOREST,
            161..=215 if course == 5 => MEADOW,
            161..=215 if course == 6 && v.col[1] > v.col[0] && v.col[1] > v.col[2] * 1.24 => GARDEN,
            161..=215 if matches!(course,1..=4|6|7|9..=11|16|17|20..=23) => 0,
            _ => return None,
        })
    }
    fn surface(&mut self, tri: &Tri3, works: bool) {
        let Some(soil) = Self::soil(tri, works) else {
            return;
        };
        let [a, b, c] = tri.v.map(|p| Vec3::from(p.pos));
        let ab = b.xz() - a.xz();
        let ac = c.xz() - a.xz();
        let det = ab.perp_dot(ac);
        if det.abs() < 0.00001 {
            return;
        }
        self.area(a.min(b).min(c).xz(), a.max(b).max(c).xz(), |p, cell| {
            let d = p - a.xz();
            let v = d.perp_dot(ac) / det;
            let w = ab.perp_dot(d) / det;
            if v < 0. || w < 0. || v + w > 1. {
                return;
            }
            let h = a.y + (b.y - a.y) * v + (c.y - a.y) * w;
            if h > cell.height || (h == cell.height && soil < cell.soil) {
                cell.height = h;
                cell.soil = soil;
            }
        });
    }
    fn reserve(&mut self, layout: &ExportedLayout) {
        for house in &layout.interiors {
            let mid = vec2(house.cx, house.cz);
            let axis = vec2(house.s, -house.c);
            let span = vec2(house.w, house.d);
            let r = axis.abs() * house.w + axis.perp().abs() * house.d;
            self.area(mid - r, mid + r, |p, c| {
                let local = vec2((p - mid).dot(axis), (p - mid).dot(axis.perp()));
                if local.abs().cmple(span).all() {
                    c.clear = true;
                }
            });
        }
        for b in layout.blocks.iter().chain(&layout.trunks) {
            if b.y > 1.9 || b.y + b.h < 0.06 {
                continue;
            }
            let at = vec2(b.x, b.z);
            let span = vec2(b.w, b.d) * 0.5 + 0.15;
            self.area(at - span, at + span, |_, c| c.clear = true);
        }
        for b in &layout.trunks {
            let p = vec2(b.x, b.z);
            let r = (b.h * 0.33 + 2.).clamp(3., 7.);
            self.area(p - r, p + r, |q, c| {
                if p.distance_squared(q) < r * r {
                    c.shade = true
                }
            });
        }
        for s in &layout.path_segments {
            let a = vec2(s.x, s.z);
            let b = vec2(s.end_x, s.end_z);
            let ab = b - a;
            let r = s.r + 0.29;
            self.area(a.min(b) - r, a.max(b) + r, |q, c| {
                let t = ((q - a).dot(ab) / ab.length_squared().max(0.0001)).clamp(0., 1.);
                if (a + t * ab).distance_squared(q) < r * r {
                    c.clear = true;
                }
            });
        }
        for t in &layout.thresholds {
            self.keep_out(vec2(t.ax, t.az), 2.25);
        }
        for d in &layout.doors {
            self.keep_out(vec2(d.x, d.z), d.width + 1.);
        }
        for s in &layout.sites {
            self.keep_out(vec2(s.sx, s.sz), 1.35);
            self.keep_out(vec2(s.ax, s.az), 1.1);
        }
        for &p in layout
            .spawns
            .iter()
            .chain(&layout.approaches)
            .chain(&layout.crossings)
        {
            self.keep_out(p.into(), 3.);
        }
        for s in &layout.exits {
            self.keep_out(vec2(s.x, s.z), 4.);
        }
        for s in layout
            .phones
            .iter()
            .chain(&layout.breakers)
            .chain(&layout.lifts)
            .chain(&layout.receivers)
        {
            self.keep_out(vec2(s.px, s.pz), 1.45);
        }
    }
    fn room(&self, p: Vec2, h: f32, r: f32) -> bool {
        (0..8).all(|i| {
            let c = self.0[idx(p + Vec2::from_angle(i as f32 * TAU / 8.) * r)];
            !c.clear && c.soil >= MEADOW && (c.height - h).abs() < 0.18
        })
    }
}

// Accept complete exterior bays, never the back of a facade or a lintel.
// The strand is narrower than its bay and remains below the upper windows.
fn frontage(face: &[u8], origin: [f32; 2], layout: &ExportedLayout) -> Option<(Vec3, Vec2)> {
    if !matches!(face[12],113..=115|136..=138|140) || face[10] != 0 {
        return None;
    }
    // Match StreetIndex::scan after local cell quantisation. Rounding a
    // world coordinate here can put a half-grid tie in another service bay.
    let point = |i: usize| {
        let value = |j: usize| {
            i16::from_le_bytes([face[i + j], face[i + j + 1]]) as f32 / super::LOCAL_SPACE
        };
        vec3(origin[0] + value(0), value(2), origin[1] + value(4))
    };
    let [a, b, c] = [0, 16, 32].map(point);
    if a.y != b.y || c.y - a.y < 2.85 || b.xz() != c.xz() || ((b - a).length() - 3.).abs() > 0.005 {
        return None;
    }
    let mid = (a + b) * 0.5;
    let p = mid.xz();
    if (mid.y - game_floor(&layout.heights, p.x, p.y)).abs() > 0.42 {
        return None;
    }
    let n = (b - a).xz().perp().normalize();
    let outer = layout.interiors.iter().any(|h| {
        if (c.y - a.y - h.story).abs() > 0.01 {
            return false;
        }
        let delta = p - vec2(h.cx, h.cz);
        let axis = vec2(h.s, -h.c);
        let x = delta.dot(axis);
        let z = delta.dot(axis.perp());
        let nx = n.dot(axis);
        let nz = n.dot(axis.perp());
        x.abs() < h.w
            && z.abs() < h.d
            && ((nx.abs() > 0.999 && (x * nx - h.w + 0.35).abs() < 0.02)
                || (nz.abs() > 0.999 && (z * nz - h.d + 0.35).abs() < 0.02))
    });
    if !outer
        || layout
            .thresholds
            .iter()
            .any(|s| p.distance(vec2(s.ax, s.az)) < 2.45)
        || layout
            .doors
            .iter()
            .any(|s| p.distance(vec2(s.x, s.z)) < s.width + 2.)
        || layout
            .panes
            .iter()
            .any(|s| p.distance(s.centre.into()) < 1.1 + s.width * 0.5)
    {
        return None;
    }
    Some((mid, n))
}

// Match StreetIndex::seed on the packed, half-bay centre. Reserve only
// those full panels that the optional utility pass will leave bare.
fn service_bay(p: Vec3) -> bool {
    let [x, y, z] = p.to_array().map(|v| (v * 512.) as i32 as u32);
    let a = x.wrapping_mul(73856093) ^ z.wrapping_mul(19349663) ^ y.wrapping_mul(83492791);
    let b = (a ^ (a >> 16)).wrapping_mul(0x7feb352d);
    (b ^ (b >> 15)) % 5 < 3
}

fn placement(at: Vec3, size: f32, yaw: f32, tint: f32) -> [f32; 8] {
    let (s, c) = yaw.sin_cos();
    [at.x, at.y, at.z, size, s, c, tint, -1.]
}

pub(super) struct Survey {
    works: bool,
    ground: Ground,
    copies: std::collections::BTreeMap<Plant, Vec<[f32; 8]>>,
}
impl Survey {
    pub(super) fn new(works: bool) -> Self {
        Self {
            works,
            ground: Ground(vec![Cell::default(); SIDE * SIDE]),
            copies: Default::default(),
        }
    }
    pub(super) fn street_trees(
        &mut self,
        tris: &mut Vec<Tri3>,
        layout: &mut ExportedLayout,
        pack: &Pack,
    ) {
        tree_pits::fit(tris, layout, &pack.tree_feet, self);
    }
    pub(super) fn observe(
        &mut self,
        t: &Tri3,
        origin: [f32; 2],
        face: &[u8],
        layout: &ExportedLayout,
    ) {
        self.ground.surface(t, self.works);
        if let Some((mid, n)) = frontage(face, origin, layout) {
            let p = mid.xz();
            let mut key = idx(p) as u32;
            key = hash(key ^ 0x51b9afd1);
            let vine = !service_bay(mid) && unit(key) < 0.28 + 0.50 * field(p * 0.074, 172);
            let foot = p + n * 0.64;
            self.ground.area(foot - 1.4, foot + 1.4, |q, c| {
                let v = q - p;
                if (0.09..1.08).contains(&v.dot(n)) && v.dot(n.perp()).abs() < 1.46 {
                    c.edge = true
                }
            });
            if vine {
                let style = if key & 1 == 0 {
                    Plant::Ivy
                } else {
                    Plant::Creeper
                };
                let at = vec3(p.x, game_floor(&layout.heights, p.x, p.y), p.y)
                    + vec3(n.x, 0., n.y) * 0.036;
                self.copies.entry(style).or_default().push(placement(
                    at,
                    0.63 + 0.36 * unit(key.wrapping_add(4)),
                    n.x.atan2(n.y),
                    unit(key.wrapping_add(5)),
                ));
            }
        }
    }

    // Grow a few mature shrubs on usable soil, before sowing the finer
    // understorey. The host has the same gaps and approaches in every
    // raid. Keep the centre clear of other high plants and solid objects.
    fn thickets(&mut self, layout: &mut ExportedLayout, outline: &[[f32; 2]]) {
        let mut sites = Vec::new();
        for (i, c) in self.ground.0.iter().enumerate() {
            if c.clear || c.soil < MEADOW {
                continue;
            }
            let key = i as u32 ^ 0x1de867;
            let chance = match c.soil {
                FOREST if c.shade => 0.008,
                FOREST => 0.003,
                _ if self.works => 0.016,
                _ => 0.038,
            };
            if unit(key) > chance {
                continue;
            }
            let p = root(i);
            let size = 0.93 + 0.18 * unit(key + 11);
            if !self.ground.room(p, c.height, 0.73)
                || !self.ground.room(p, c.height, 1.38 * size)
                || cordon::outside(outline, p.x, p.y, 0.)
            {
                continue;
            }
            let lift = c.height - game_floor(&layout.heights, p.x, p.y);
            if !(-0.09..0.18).contains(&lift) {
                continue;
            }
            let score = 0.62 * field(p * 0.091, 799) + 0.38 * unit(key + 877);
            if score > 0.41 {
                sites.push((score, i, p, size, lift));
            }
        }
        // Resolve competing roots in a patch by suitability, independent
        // of street orientation. Limit the number of large crowns per map.
        sites.sort_by(|a, b| b.0.total_cmp(&a.0));
        let mut chosen: Vec<Vec2> = Vec::new();
        for (_, i, p, size, lift) in sites {
            let seed = i as u32;
            let spacing = 4.2 + unit(seed + 127) * 6.;
            if chosen
                .iter()
                .any(|&q| p.distance_squared(q) < spacing * spacing)
            {
                continue;
            }
            let c = self.ground.0[i];
            let kind = if unit(seed + 221) < if c.shade { 0.66 } else { 0.33 } {
                Plant::Dogwood
            } else {
                Plant::Hazel
            };
            self.ground.keep_out(p, 0.87 * size);
            let at = vec3(p.x, c.height - 0.012, p.y);
            self.copies.entry(kind).or_default().push(placement(
                at,
                size,
                unit(seed + 852) * TAU,
                unit(seed + 8),
            ));
            layout.foliage.add(kind, p, size, lift);
            let (width, height) = kind.cover().unwrap();
            layout.bushes.push(CollBlock {
                x: p.x,
                z: p.y,
                w: width * size,
                d: width * size,
                h: height * size,
                y: lift - 0.012,
                sheet: -7,
            });
            chosen.push(p);
            if chosen.len() >= if self.works { 275 } else { 72 } {
                break;
            }
        }
    }

    fn borders(&mut self, layout: &mut ExportedLayout) {
        for [x, y, z] in crate::highcross::hedge_roots() {
            let seed = idx(vec2(x, z)) as u32;
            let size = 0.61 + 0.22 * unit(seed);
            let kind = Plant::Privet;
            self.copies.entry(kind).or_default().push(placement(
                vec3(x, y, z),
                size,
                unit(seed + 20) * TAU,
                0.14 + unit(seed + 62) * 0.61,
            ));
            // Screen elevated sightlines. The solid stone below already
            // handles movement and impacts. Feet cannot reach these roots.
            let (width, height) = kind.cover().unwrap();
            layout.bushes.push(CollBlock {
                x,
                z,
                w: width * size,
                d: width * size,
                h: height * size,
                y: y - game_floor(&layout.heights, x, z),
                sheet: 0,
            });
        }
    }

    pub(super) fn plant(
        mut self,
        layout: &mut ExportedLayout,
        pack: &mut Pack,
    ) -> Result<(), String> {
        self.ground.reserve(layout);
        let outline = if self.works {
            cordon::BLACKPINE
        } else {
            cordon::HIGHCROSS
        };
        self.thickets(layout, outline);
        if !self.works {
            self.borders(layout);
        }
        let Self {
            ground,
            works,
            mut copies,
        } = self;
        for (i, c) in ground.0.iter().enumerate() {
            if c.soil == 0 || c.clear || (c.soil == SEAM && !c.edge && !c.shade) {
                continue;
            }
            let key = i as u32 ^ if works { 0xceda55 } else { 0xdca1 };
            let p = root(i);
            let thicket = field(p * 0.136, 31);
            let tuft = field(p * 0.48, 221);
            let growth = thicket * 0.63 + tuft * 0.37;
            let bank = c.soil == FOREST && c.height > 0.04;
            let chance = match c.soil {
                SEAM if c.edge => 0.17,
                SEAM => 0.048,
                FOREST => 0.116,
                _ => 0.34,
            };
            let draw = unit(key);
            let sprout = chance * (growth * 2.61 - 0.48).clamp(0.02, 1.74);
            // Keep a broken ground layer through the thin patches, even
            // where a long sloping bank cannot carry a dense stand.
            if draw > sprout && !(bank && draw < 0.066) {
                continue;
            }
            let age = unit(key + 623);
            let sun = field(p * 0.081, 443);
            let roll = unit(key + 444);
            let tint = field(p * 0.34, 112) * 0.79 + 0.21 * unit(key + 7704);
            let at = vec3(p.x, c.height - 0.012, p.y);
            let yaw = unit(key + 994) * TAU;
            let heath = if roll < (0.73 - sun * 0.54) {
                Plant::Bracken
            } else {
                Plant::MoorGrass
            };
            if cordon::outside(outline, p.x, p.y, 5.) {
                // Scenery extends a full sightline past the fence. Use the
                // actual slope, even where the collision heightfield ends.
                // These static colonies never become hiding or audio volumes.
                if c.soil == SEAM
                    || p.abs().max_element() >= 490.
                    || cordon::outside(outline, p.x, p.y, 88.)
                {
                    continue;
                }
                let far = cordon::outside(outline, p.x, p.y, 28.);
                let density = if far { 0.12 } else { 0.38 };
                if unit(key + 739) * chance > density * 0.116 {
                    continue;
                }
                let size = if far {
                    1.06 + age * 0.56 + thicket * 0.37
                } else {
                    0.74 + age * 0.77 + thicket * 0.39
                };
                copies
                    .entry(heath)
                    .or_default()
                    .push(placement(at, size, yaw, tint));
                continue;
            }
            let grade = game_floor(&layout.heights, p.x, p.y);
            let offset = c.height - grade;
            if !(-0.13..0.42).contains(&offset) {
                continue;
            }
            let mut size = 0.72 + age * 0.55;
            let kind = if draw > sprout {
                size *= 1.04;
                heath
            } else if c.soil == SEAM {
                size *= 0.64;
                if roll < 0.06 {
                    Plant::Daisy
                } else if c.shade && roll < 0.17 {
                    Plant::Fern
                } else {
                    Plant::Tuft
                }
            } else if growth > 0.585 && roll < 0.29 && ground.room(p, c.height, 0.89 * size) {
                // Borders keep a few low shrubs. Deep scrub can hide a crouched
                // raider, with an occasional taller spine in a dense colony.
                if (sun < 0.44 || c.shade) && roll < 0.16 {
                    size *= if thicket > 0.72 { 1.26 } else { 0.87 };
                    if tint > 0.54 {
                        Plant::Briar
                    } else {
                        Plant::Privet
                    }
                } else {
                    size *= if thicket > 0.71 { 1.18 } else { 0.88 };
                    if sun > 0.56 {
                        Plant::Oats
                    } else {
                        Plant::Sedge
                    }
                }
            } else if c.soil == FOREST
                && (bank || c.shade)
                && roll >= 0.17
                && unit(key + 381) < if bank { 0.81 } else { 0.43 }
            {
                // The bank runs obliquely across the playable boundary.
                // Blend the same broad sprays in amongst the finer tufts.
                size *= if bank { 1.12 + 0.3 * thicket } else { 0.78 };
                heath
            } else if (c.shade || sun < 0.33) && roll < 0.156 {
                Plant::Fern
            } else if sun > 0.46 && tuft > 0.51 && roll < 0.165 {
                if field(p * 0.187, 240) > 0.55 {
                    Plant::Willowherb
                } else {
                    Plant::Daisy
                }
            } else if roll < 0.34 {
                size *= 0.5 + 0.54 * growth;
                Plant::Bent
            } else {
                Plant::Tuft
            };
            copies
                .entry(kind)
                .or_default()
                .push(placement(at, size, yaw, tint));
            layout.foliage.add(kind, p, size, offset);
            if let Some((width, height)) = kind.cover() {
                let w = width * size;
                // Only the dense core has an optical depth. The sparse seed
                // heads and outer sprays do not blind AI or stop a projectile.
                layout.bushes.push(CollBlock {
                    x: p.x,
                    z: p.y,
                    w,
                    d: w,
                    h: height * size,
                    y: offset - 0.012,
                    sheet: 0,
                });
            }
        }
        for (plant, roots) in copies {
            let vertices = art::model(plant);
            println!(
                "  {plant:?}  {} roots, {} triangles each",
                roots.len(),
                vertices.len() / 72
            );
            pack.add_plants(vertices, roots);
        }
        pack.check_size()
    }
}

#[test]
fn raised_paving_keeps_grass_out_in_either_export_order() {
    use super::Vertex;

    let sheet = |mat, y| Tri3 {
        v: [[-2., y, -2.], [2., y, -2.], [0., y, 2.]].map(|pos| Vertex {
            pos,
            norm: [0., 1., 0.],
            col: [0.; 3],
            mat,
            layer: 0.,
        }),
    };
    let mut ground = Ground(vec![Cell::default(); SIDE * SIDE]);
    let centre = idx(Vec2::ZERO);
    let soil = sheet(165., 0.1);
    for h in [0.1, 0.24] {
        let paving = sheet(2., h);
        for order in [[&soil, &paving], [&paving, &soil]] {
            ground.0[centre] = Cell::default();
            for t in order {
                ground.surface(t, false);
            }
            assert_eq!(ground.0[centre].soil, 0);
            assert_eq!(ground.0[centre].height, h);
            ground.surface(&sheet(165., 0.32), false);
            assert_eq!(ground.0[centre].soil, MEADOW);
        }
    }
}
