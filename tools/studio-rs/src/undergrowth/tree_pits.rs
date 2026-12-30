//! Fit street furniture to the *finished* walk, including the original road
//! mesh outside the property plots. A tree may straddle two different levels.
use super::super::Vertex;
use super::{
    unit, vec2, vec3, CollBlock, ExportedLayout, Ground, Tri3, Vec2, Vec3, Vec3Swizzles, TAU,
};

// Index the footing faces once. Tree positions are exact, so sampling the
// closest half-metre grass cell can put a grate on the wrong side of a kerb.
struct Paving<'a>(Vec<Vec<&'a Tri3>>);
const SIDE: usize = 128;
fn bin(v: f32) -> usize {
    ((v + 512.) / 8.).clamp(0., (SIDE - 1) as f32) as usize
}
#[derive(Clone, Copy)]
struct Surface {
    height: f32,
    mat: u8,
    axis: Vec2,
}
impl Surface {
    fn hard(self) -> bool {
        matches!(self.mat, 2 | 11 | 90 | 116)
            || (self.mat >= 161 && !matches!(self.mat & 31, 5 | 6 | 16))
    }
}
impl<'a> Paving<'a> {
    fn new(tris: &'a [Tri3], works: bool) -> Self {
        let mut tiles = vec![Vec::new(); SIDE * SIDE];
        for t in tris {
            if Ground::soil(t, works).is_none() {
                continue;
            }
            let [a, b, c] = t.v.map(|v| Vec3::from(v.pos).xz());
            let lo = a.min(b).min(c);
            let hi = a.max(b).max(c);
            for z in bin(lo.y)..=bin(hi.y) {
                for x in bin(lo.x)..=bin(hi.x) {
                    tiles[z * SIDE + x].push(t);
                }
            }
        }
        Self(tiles)
    }
    fn at(&self, p: Vec2) -> Surface {
        let mut top = Surface {
            height: -100.,
            mat: 0,
            axis: Vec2::X,
        };
        for t in &self.0[bin(p.y) * SIDE + bin(p.x)] {
            let [a, b, c] = t.v.map(|v| Vec3::from(v.pos));
            let (e, f, d) = (b - a, c - a, p - a.xz());
            let det = e.xz().perp_dot(f.xz());
            if det.abs() < 1e-5 {
                continue;
            }
            let (s, u) = (d.perp_dot(f.xz()) / det, e.xz().perp_dot(d) / det);
            if s < 0. || u < 0. || s + u > 1. {
                continue;
            }
            let h = a.y + s * e.y + u * f.y;
            let mat = super::super::street_material(t.v[0]);
            if h > top.height || (h == top.height && mat < top.mat) {
                // Plot normals carry the paving's local UVs. Recover the
                // course direction to put the frame on the flagstone grid.
                let [i, j, k] = t.v.map(|v| v.norm[0]);
                let axis = (e.xz() * (k - i) - f.xz() * (j - i)).normalize_or_zero();
                top = Surface {
                    height: h,
                    mat,
                    axis: if mat >= 161 && axis != Vec2::ZERO {
                        axis
                    } else {
                        Vec2::X
                    },
                };
            }
        }
        top
    }
}

struct Pit {
    centre: Vec2,
    axis: Vec2,
    opening: f32,
    top: f32,
    foot: f32,
    radius: f32,
    round: bool,
    raised: bool,
}
impl Pit {
    fn survey(
        t: &CollBlock,
        paving: &Paving,
        works: bool,
        layout: &ExportedLayout,
        flares: &[[f32; 3]],
    ) -> Option<Self> {
        let centre = vec2(t.x, t.z);
        let soil = paving.at(centre);
        // The mill conifers are procedural. Their bark tapers from the
        // basal ring below grade to the leader 79 cm up the trunk.
        let flare = flares
            .iter()
            .find(|&&[x, z, _]| x == t.x && z == t.z)
            .map_or(t.w * 0.91, |v| v[2]);
        let opening = (flare + 0.104).max(0.42);
        let radius = opening + if works { 0.35 } else { 0.42 };
        let around = |r: f32| {
            std::array::from_fn::<_, 16, _>(|i| {
                paving.at(centre + Vec2::from_angle(TAU * i as f32 / 16.) * r)
            })
        };
        // Sample at the bark. Testing at the outside of the growth gap
        // produces stray ironwork on the grass side of a winding path.
        let roots = around(flare);
        let rim = around(radius * 1.06);
        let paved = rim.iter().filter(|v| v.hard()).count();
        let formed = matches!(soil.mat, 165 | 197) && paved >= 8;
        if !soil.hard() && !formed && !roots.iter().any(|v| v.hard()) {
            return None;
        }
        // A verge can end partway round the tree. A gap in the survey
        // has no elevation, so never extend the skirt to the sentinel.
        let mut samples = roots
            .iter()
            .chain(&rim)
            .chain([&soil])
            .filter(|v| v.mat != 0);
        let (low, high) = samples
            .clone()
            .fold((f32::INFINITY, f32::NEG_INFINITY), |(lo, hi), v| {
                (lo.min(v.height), hi.max(v.height))
            });
        let kerb = samples.any(|v| matches!(v.mat, 2 | 11 | 90));
        let level = high - low < 0.065;
        // Low stone frames protect exposed earth where there is room.
        // At a change of grade the skirt becomes a short kerb return.
        // On through pavements, use iron trays nearly flush with the walk.
        let road = matches!(soil.mat, 2 | 11);
        let clear = || {
            !layout.path_segments.iter().any(|s| {
                let a = vec2(s.x, s.z);
                let d = vec2(s.end_x, s.end_z) - a;
                let t = ((centre - a).dot(d) / d.length_squared().max(0.0001)).clamp(0., 1.);
                centre.distance(a + t * d) < s.r + radius + 0.44
            }) && !layout
                .thresholds
                .iter()
                .any(|t| centre.distance(vec2(t.ax, t.az)) < radius + 1.85)
        };
        let verge = !soil.hard() && paved < 8;
        let raised = road || (level && !kerb && (verge || (formed && paved >= 10)) && clear());
        let round = kerb || !level || verge || (works && raised);
        let axis = if soil.mat >= 161 {
            soil.axis
        } else {
            rim.iter()
                .find(|v| v.mat >= 161)
                .map_or(Vec2::X, |s| s.axis)
        };
        Some(Self {
            centre,
            axis,
            opening,
            top: high + 0.014,
            foot: low - 0.032,
            radius: radius + if raised { 0.12 } else { 0. },
            round,
            raised,
        })
    }

    fn separate(&mut self, other: &mut Self) {
        // Tight groups at the works gate. Leave a joint between frames,
        // lose projecting corners first, then trim only the outer bands.
        let span = self.centre.distance(other.centre) - 0.048;
        let outside = |p: &Self| {
            if p.round {
                p.radius
            } else {
                p.radius * std::f32::consts::SQRT_2
            }
        };
        if outside(self) + outside(other) <= span {
            return;
        }
        self.round = true;
        other.round = true;
        let excess = self.radius + other.radius - span;
        if excess > 0. {
            let spare =
                |p: &Self| (p.radius - p.opening - if p.raised { 0.23 } else { 0.15 }).max(0.);
            let a = spare(self);
            let b = spare(other);
            let trim = (excess / (a + b).max(0.001)).min(1.);
            self.radius -= trim * a;
            other.radius -= trim * b;
        }
    }
}

pub(super) fn fit(
    tris: &mut Vec<Tri3>,
    layout: &mut ExportedLayout,
    flares: &[[f32; 3]],
    survey: &mut super::Survey,
) {
    let works = survey.works;
    let paving = Paving::new(tris, works);
    let mut beds: Vec<_> = layout
        .trunks
        .iter()
        .filter_map(|b| Pit::survey(b, &paving, works, layout, flares))
        .collect();
    drop(paving);
    for i in 0..beds.len() {
        let (earlier, rest) = beds.split_at_mut(i);
        for other in earlier {
            rest[0].separate(other);
        }
    }
    let mut counts = [0; 4];
    for bed in beds {
        counts[bed.round as usize + 2 * bed.raised as usize] += 1;
        let r = bed.radius;
        let p = bed.centre;
        survey.ground.area(p - r * 1.5, p + r * 1.5, |q, c| {
            let d = q - p;
            let distance = if bed.round {
                d.length()
            } else {
                vec2(d.dot(bed.axis), d.dot(bed.axis.perp()))
                    .abs()
                    .max_element()
            };
            if distance < r + 0.065 {
                c.clear = true;
            }
        });
        bed.build(tris);
        bed.regrowth(survey, layout);
    }
    println!(
        "Tree wells (square / circular): flush {} / {}, raised {} / {}",
        counts[0], counts[1], counts[2], counts[3]
    );
}

// Top surfaces use the same loam and iron courses as the plot and its
// footstep grid. Stone side faces use the kerb material. No alpha overlays.
fn face(out: &mut Vec<Tri3>, mut pos: [Vec3; 3], toward: Vec3, mat: u8, paint: Vec3) {
    let [a, b, c] = pos;
    let mut n = (b - a).cross(c - a).normalize_or_zero();
    if n == Vec3::ZERO {
        return;
    }
    if n.dot(toward) < 0. {
        pos.swap(1, 2);
        n = -n;
    }
    out.push(Tri3 {
        v: pos.map(|v| Vertex {
            pos: v.to_array(),
            norm: if mat >= 161 {
                [v.x * 0.5, 1., v.z * 0.5]
            } else {
                n.to_array()
            },
            col: paint.to_array(),
            layer: 0.,
            mat: mat as f32,
        }),
    });
}
fn strip(out: &mut Vec<Tri3>, a: [Vec3; 2], b: [Vec3; 2], n: Vec3, mat: u8, col: Vec3) {
    face(out, [a[0], a[1], b[1]], n, mat, col);
    face(out, [a[0], b[1], b[0]], n, mat, col);
}

impl Pit {
    // Volunteer growth in the open beds. Group seedlings in the corners
    // where the kerb traps litter. Leave the iron trays clear for walkers.
    fn regrowth(&self, survey: &mut super::Survey, layout: &mut ExportedLayout) {
        use super::Plant::*;
        if !self.raised {
            return;
        }
        let seed = super::idx(self.centre) as u32;
        let phase = unit(seed + 8) * TAU;
        for j in 0..12 {
            let k = seed + 72 * j;
            let a = TAU * (j as f32 + unit(k)) / 12.;
            if unit(k + 1) > 0.52 + 0.4 * (a - phase).cos() {
                continue;
            }
            let d = Vec2::from_angle(a);
            let reach = if self.round {
                1.
            } else {
                1. / d.abs().max_element()
            };
            let p = self.centre
                + (self.axis * d.x + self.axis.perp() * d.y)
                    * reach
                    * (self.radius - 0.32 - unit(k + 2) * 0.077);
            let h = self.top + 0.043;
            let lift = h - super::game_floor(&layout.heights, p.x, p.y);
            if !(-0.13..0.42).contains(&lift) {
                continue;
            }
            let kind = match k.wrapping_mul(2767) % 13 {
                0 => Daisy,
                1 | 2 => Fern,
                3..=6 => Bent,
                _ => Tuft,
            };
            let size = 0.45 + 0.27 * unit(k + 3);
            let at = vec3(p.x, h - 0.012, p.y);
            survey
                .copies
                .entry(kind)
                .or_default()
                .push(super::placement(at, size, unit(k + 4) * TAU, unit(k + 5)));
            layout.foliage.add(kind, p, size, lift);
        }
    }

    fn build(&self, out: &mut Vec<Tri3>) {
        let here = vec3(self.centre.x, self.top, self.centre.y);
        let r = self.radius;
        let up = Vec3::Y;
        let seed = super::idx(self.centre) as u32;
        let granite = vec3(0.63, 0.595, 0.524) * (0.83 + unit(seed) * 0.22);
        let metal = vec3(0.31, 0.335, 0.345) * (0.78 + unit(seed + 31) * 0.36);
        let soil = vec3(0.275, 0.211, 0.139);
        let cap = if self.raised { 0.112 } else { 0.028 };
        let fill = if self.raised { 0.043 } else { 0. };
        let band = if self.raised { 0.145 } else { 0.055 };
        let opening = self.opening;
        let axes = |i: usize| {
            let local = Vec2::from_angle((i % 24) as f32 * TAU / 24.);
            let ray = self.axis * local.x + self.axis.perp() * local.y;
            let d = vec3(ray.x, 0., ray.y);
            let extent = if self.round {
                1.
            } else {
                1. / local.abs().max_element()
            };
            (d, d * extent)
        };
        for i in 0..24 {
            let [a, b] = [axes(i), axes(i + 1)];
            let outward = (a.0 + b.0).normalize();
            let edge = |s: f32, h: f32| [a.1, b.1].map(|p| here + p * s + up * h);
            let circle = |s: f32, h: f32| [a.0, b.0].map(|p| here + p * s + up * h);
            let patina = unit(seed + i as u32 * 11);
            let stone = granite * (0.865 + unit(seed + i as u32 / 3) * 0.185);
            let side = edge(r, cap - 0.019);
            let crest = edge(r - 0.018, cap);
            let lip = edge(r - band, cap);
            let boundary = edge(r - band, fill);
            strip(
                out,
                edge(r, self.foot - self.top),
                side,
                outward,
                113,
                stone * 0.73,
            );
            strip(out, side, crest, up, 113, stone * 1.16);
            strip(out, crest, lip, up, 113, stone);
            strip(out, lip, boundary, -outward, 113, stone * 0.45);
            if self.raised {
                face(
                    out,
                    [here + up * fill, boundary[0], boundary[1]],
                    up,
                    165,
                    soil * (0.9 + patina * 0.2),
                );
            } else {
                // Recessed soil, open growth collar, radial drain slots,
                // and a pair of heavier ribs where the two trays meet.
                let hub = circle(opening, 0.);
                face(
                    out,
                    [here, hub[0], hub[1]],
                    up,
                    165,
                    soil * (0.94 + patina * 0.1),
                );
                strip(out, hub, boundary, up, 169, metal * 0.16);
                let outer = edge(r - band - 0.036, 0.019);
                let inner = circle(opening + 0.029, 0.019);
                let iron = metal * (0.81 + patina * 0.29);
                strip(out, circle(opening, 0.019), inner, up, 169, iron);
                strip(out, outer, edge(r - band, 0.019), up, 169, iron);
                let slot = if i % 6 == 0 { 0.025 } else { 0.084 };
                let rib = |[a, b]: [Vec3; 2]| [a.lerp(b, slot), b.lerp(a, slot)];
                strip(out, rib(inner), rib(outer), up, 169, iron);
            }
        }
    }
}

#[test]
fn surrounds_follow_the_finished_paving_and_leave_woodland_alone() {
    let tree = CollBlock {
        x: 0.,
        z: 0.,
        w: 0.43,
        d: 0.43,
        h: 6.,
        y: 0.,
        sheet: 0,
    };
    let slab = |mat, y, s: f32| Tri3 {
        v: [[-s, y, -s], [s, y, -s], [0., y, s]].map(|pos| Vertex {
            pos,
            norm: [pos[0] + pos[2], 1., pos[0] - pos[2]],
            col: [0.; 3],
            mat,
            layer: 0.,
        }),
    };
    let mut layout = ExportedLayout::default();
    let bed = |ground: &[Tri3], layout: &ExportedLayout| {
        Pit::survey(
            &tree,
            &Paving::new(ground, true),
            false,
            layout,
            &[[0., 0., 0.56]],
        )
    };
    let forest = slab(134., 0., 8.);
    assert!(bed(&[forest], &layout).is_none());
    let mut edge = slab(161., 0.1, 8.);
    for v in &mut edge.v {
        v.pos[2] += 8.60;
    }
    assert!(bed(&[forest, edge], &layout).is_none());
    // A formed patch of earth surrounded by a wide, diagonal footway.
    let court = [forest, slab(161., 0.1, 8.), slab(165., 0.11, 0.38)];
    let well = bed(&court, &layout).unwrap();
    assert!(well.raised && !well.round && well.opening > 0.56);
    assert!(well.axis.dot(vec2(1., -1.).normalize()).abs() > 0.999);
    layout.path_segments.push(super::super::ExportPathSeg {
        x: -3.,
        z: 1.,
        end_x: 3.,
        end_z: 1.,
        r: 0.5,
        kind: 0,
    });
    let mut walk = bed(&court, &layout).unwrap();
    assert!(!walk.raised && !walk.round);
    let mut neighbour = bed(&court, &layout).unwrap();
    neighbour.centre.x = 1.92;
    walk.separate(&mut neighbour);
    assert!(walk.round && neighbour.round);
    assert!(walk.radius + neighbour.radius < 1.88);
    assert!(walk.radius > walk.opening + 0.15);
    for mat in [13., 54.] {
        let kerb = bed(&[slab(mat, 0.2, 1.25)], &layout).unwrap();
        assert!(kerb.round && !kerb.raised);
        assert!(kerb.top > 0.2 && kerb.foot > 0.15);
        let mut tris = vec![];
        kerb.build(&mut tris);
        for m in [113., 165., 169.] {
            assert!(tris.iter().any(|t| t.v[0].mat == m));
        }
    }
}
