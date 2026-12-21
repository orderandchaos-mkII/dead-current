//! Break up long approaches after the doors, walkways, gates and lots have
//! been fitted. Work from street kerbs and loading bays so every object has
//! a facing and an address, even when the plan is rotated or hand edited.
use super::*;
use crate::road_solver::{point_at_dist, RoadNetwork, RoadRibbon};
use crate::terrain::TerrainField;
use crate::wfc_solver::{hash_int, hash_str};

const VAN: Item = ("prop", "van");
const CAR: Item = ("prop", "saloon");
const TRUCK: Item = ("prop", "truck");

fn at(item: Item, centre: Vec2, front: Vec2, kind: &'static str) -> Option<AutoProp> {
    let (source, asset_id) = item;
    let model = measured(source, asset_id)?;
    let angle = front.x.atan2(front.y);
    let origin = centre - model.rect(Vec2::ZERO, angle, 1.).c;
    Some(AutoProp {
        source,
        asset_id,
        x: origin.x,
        z: origin.y,
        angle,
        y: 0.,
        scale: 1.,
        bounds: model.bounds,
        kind,
    })
}

fn sample(r: &RoadRibbon, d: f32) -> Vec2 {
    Vec2::from_array(point_at_dist(&r.pts, &r.dists, d).0)
}

// Four corners can fit while the body straddles a notch or a path in a
// concave parcel. Test the actual boundary, including very short segments.
fn crosses_border(body: Rect, pts: &[[f32; 2]]) -> bool {
    pts.iter().zip(pts.iter().cycle().skip(1)).any(|(&a, &b)| {
        let edge = Line::new(Vec2::from_array(a), Vec2::from_array(b));
        body.overlaps(edge.rect(0.), 0.)
    })
}

struct Frontages<'a> {
    net: &'a RoadNetwork,
    terrain: &'a TerrainField,
    solid: Vec<Rect>,
    keep_clear: Vec<Rect>,
}

impl Frontages<'_> {
    fn exposed(&self, p: Vec2, radius: f32) -> bool {
        !self.solid.iter().any(|r| r.point_gap(p) < radius)
    }

    // Road traffic keeps clear of other streets, pedestrian crossings
    // and the full corner radius. Both ends must stay in the same lane.
    fn park(&self, road: &RoadRibbon, d: f32, side: f32, item: Item) -> Option<AutoProp> {
        let size = measured(item.0, item.1)?.bounds;
        let width = size[0];
        let half = size[2] * 0.5;
        let inset = 0.18;
        if road.half_w * 2. - width - inset < PREFERRED_GAP || d < half + 3. || d + half + 3. > road.total_len
        {
            return None;
        }
        let p = sample(road, d);
        let a = sample(road, d - half);
        let b = sample(road, d + half);
        if (p - (a + b) * 0.5).length() > 0.09 || a.distance(b) < 2. * half - 0.04 {
            return None;
        }
        let tangent = (b - a).normalize();
        let centre = p + tangent.perp() * side * (road.half_w - width * 0.5 - inset);
        let vehicle = at(item, centre, tangent * side, "street_car")?;
        self.on_lane(road, &vehicle).then_some(vehicle)
    }

    fn on_lane(&self, road: &RoadRibbon, item: &AutoProp) -> bool {
        let body = prop_box(item);
        if self
            .net
            .junctions
            .iter()
            .any(|j| body.point_gap(vec2(j.x, j.z)) < j.radius + 1.8)
            || self.net.roads.iter().any(|r| {
                r.uid != road.uid
                    && r.pts.windows(2).any(|seg| {
                        let l = Line::new(Vec2::from_array(seg[0]), Vec2::from_array(seg[1]));
                        body.overlaps(l.rect(r.half_w + r.sidewalk_w), 1.)
                    })
            })
        {
            return false;
        }
        true
    }

    // Use the same raised deck as the kerb mesh. On long bridges, stagger
    // the fuse cabinets and flood equipment along the inside of the two
    // parapets. Keep at least three player widths along the centre.
    fn bridge(&self, r: &RoadRibbon, d: f32, side: f32, item: Item) -> Option<AutoProp> {
        let [w, _, depth] = measured(item.0, item.1)?.bounds;
        let p = sample(r, d);
        let a = sample(r, d - w * 0.5);
        let b = sample(r, d + w * 0.5);
        let t = (b - a).normalize_or_zero();
        if (p - (a + b) * 0.5).length() > 0.04 || b.distance(a) < w - 0.025 {
            return None;
        }
        let edge = r.half_w + r.sidewalk_w - 0.42;
        if edge - depth < PREFERRED_GAP * 0.5 {
            return None;
        }
        let n = t.perp() * side;
        let centre = p + n * (edge - depth * 0.5);
        let cabinet = at(item, centre, -n, "bridge_box")?;
        if !self.on_lane(r, &cabinet) || !self.exposed(centre, 9.) {
            return None;
        }
        Some(cabinet)
    }

    fn yards(&mut self, sites: &mut Sites, out: &mut Vec<AutoProp>, seed: u32) {
        // Keep the long axis of a loading row parallel to the lot boundary.
        // A second, offset row is only justified in wide yards. Civic
        // squares retain a clear central aisle between their stalls.
        for z in &self.net.closed_zones {
            if z.no_auto_wfc || z.pts.len() < 3 {
                continue;
            }
            let options = match z.gt.id {
                "dock_apron" | "concrete_yard" => [
                    ("street", "freight-box"),
                    ("street", "gen-trailer"),
                    ("street", "skip"),
                    ("street", "rolls"),
                ],
                "cobble" | "common_plaza" => [
                    ("street", "news"),
                    ("prop", "newsstand"),
                    ("street", "trough"),
                    ("street", "dispatch"),
                ],
                "gravel_dirt" | "grass_garden" => [
                    ("street", "field-stone"),
                    ("street", "spall"),
                    ("street", "trough"),
                    ("street", "rubble"),
                ],
                _ => continue,
            };
            let Some((base, n)) = edges(&z.pts).into_iter().next() else {
                continue;
            };
            let tangent = base.dir();
            let mut width = 0f32;
            let mut lo = 0f32;
            let mut hi = 0f32;
            for &pt in &z.pts {
                let v = Vec2::from_array(pt) - base.a;
                width = width.max(n.dot(v));
                lo = lo.min(tangent.dot(v));
                hi = hi.max(tangent.dot(v));
            }
            if width < 11. || hi - lo < 14. {
                continue;
            }
            let civic = z.gt.lot_kind == Some("plaza");
            // A world-sized custom lot must never schedule an unbounded grid.
            let rows = if civic {
                2
            } else {
                (width / 13.).round().clamp(1., 56.) as usize
            };
            let cols = ((hi - lo) / 14.).round().clamp(1., 56.) as usize;
            let hash = hash_str(&z.uid) ^ seed;
            for row in 0..rows {
                let inward = if row * 2 < rows { n } else { -n };
                let depth = if civic && row == 0 {
                    3.5
                } else if civic {
                    width - 3.5
                } else {
                    (row as f32 + 0.5) * width / rows as f32
                };
                for col in 0..cols {
                    let h = hash_int((hash ^ (row * 73 + col) as u32) as i32);
                    let shift = if (row + hash as usize) % 2 == 0 {
                        0.32
                    } else {
                        0.68
                    };
                    let c =
                        base.a + n * depth + tangent * (lo + (hi - lo) * (col as f32 + shift) / cols as f32);
                    if !self.exposed(c, 8.) || !point_in_poly(c.x, c.y, &z.pts) {
                        continue;
                    }
                    for i in 0..options.len() {
                        let item = options[(h as usize + i) % options.len()];
                        let facing = if matches!(item.1, "freight-box" | "skip") {
                            tangent
                        } else {
                            inward
                        };
                        let Some(p) = at(item, c, facing, "yard_cover") else {
                            continue;
                        };
                        let body = prop_box(&p);
                        if crosses_border(body, &z.pts) {
                            continue;
                        }
                        if self.place(sites, out, p) {
                            break;
                        }
                    }
                }
            }
        }
    }

    fn place(&mut self, sites: &mut Sites, out: &mut Vec<AutoProp>, p: AutoProp) -> bool {
        let r = prop_box(&p);
        let bridge = p.kind == "bridge_box";
        let street = bridge || p.kind == "street_car";
        if self
            .net
            .closed_zones
            .iter()
            .any(|z| z.no_auto_wfc && (point_in_poly(r.c.x, r.c.y, &z.pts) || crosses_border(r, &z.pts)))
        {
            return false;
        }
        if self.keep_clear.iter().any(|q| q.overlaps(r, 0.25))
            || sites.occupied.iter().any(|q| q.overlaps(r, MIN_GAP))
            || sites.bodies.iter().any(|b| b.outer.overlaps(r, MIN_GAP))
            || sites.reserved.iter().any(|q| q.overlaps(r, MIN_GAP))
        {
            return false;
        }
        // Reject bridging, floating or buried loads. The model uses its
        // centre height, so check all four tyres / corners on the same layer.
        let ground = |v: Vec2| {
            if street {
                self.terrain.road_height(v.x, v.y)
            } else {
                self.terrain.surface(self.net, v.x, v.y)
            }
        };
        let y = ground(r.c);
        if r.corners().iter().any(|&v| {
            (ground(v) - y).abs() > 0.19
                || (!bridge && sites.ledger.in_water_or_quay(v.x, v.y, 1.8))
                || sites.ledger.in_door_cone(v.x, v.y, 0.6)
        }) || !sites.place(out, p)
        {
            return false;
        }
        self.solid.push(r);
        true
    }
}

pub(super) fn fit(
    sites: &mut Sites,
    out: &mut Vec<AutoProp>,
    scene: &Scene,
    ctx: &UrbanContext,
    buildings: &[SolvedBuilding],
    net: &RoadNetwork,
    terrain: &TerrainField,
) {
    let mut solid: Vec<_> = sites
        .bodies
        .iter()
        .flat_map(|b| b.solids.iter().copied())
        .collect();
    solid.extend(
        ctx.resolved_walls
            .iter()
            .filter(|w| {
                let spec = wall_spec(&w.wall_type);
                !spec.is_gate && spec.height >= 1.15 && spec.category == "Masonry"
            })
            .map(wall_rect),
    );
    solid.extend(
        out.iter()
            .filter(|p| !organic(p.asset_id) && p.bounds[1] > 1.15 && p.bounds[0].max(p.bounds[2]) > 1.25)
            .map(prop_box),
    );
    solid.extend(
        scene
            .props
            .iter()
            .filter(|p| !organic(&p.asset_id) && p.y < 0.2 && p.bounds[1] * p.scale > 1.15)
            .map(|p| size(&p.source, &p.asset_id, p.bounds).rect(vec2(p.x, p.z), p.angle, p.scale)),
    );
    let keep_clear = scene
        .markers
        .iter()
        .filter_map(|m| {
            let size = match m.kind.as_str() {
                "player_spawn" => 7.,
                "extract" | "crossing" | "roadblock" => 3.,
                _ => return None,
            };
            Some(Rect::new(vec2(m.x, m.z), 0., Vec2::splat(size)))
        })
        .collect();
    let mut plan = Frontages {
        net,
        terrain,
        solid,
        keep_clear,
    };
    let eligible = |r: &RoadRibbon| {
        !r.is_pavement_band
            && r.total_len >= 12.
            && !scene.strokes.iter().any(|s| s.uid == r.uid && s.no_auto_wfc)
    };

    for r in net.roads.iter().filter(|r| eligible(r) && r.sidewalk_w > 0.) {
        let mut side = if hash_str(&r.uid) % 2 == 0 { 1. } else { -1. };
        let mut d = 6.;
        while d < r.total_len - 2. {
            let centre = sample(r, d);
            // A causeway has a dry centre with water off both kerbs.
            let normal = (sample(r, d + 1.) - sample(r, d - 1.)).normalize_or_zero().perp();
            let bank = normal * (r.half_w + r.sidewalk_w + 2.5);
            if [-4.5, 0., 4.5].iter().all(|off| {
                let q = sample(r, (d + off).min(r.total_len));
                terrain.is_underwater(q.x, q.y)
                    || [q - bank, q + bank]
                        .iter()
                        .all(|p| sites.ledger.in_water_or_quay(p.x, p.y, 0.))
            }) && plan.exposed(centre, 8.)
            {
                'box_fit: for sign in [side, -side] {
                    for item in [("street", "flood-rack"), ("street", "street-fuse")] {
                        if let Some(p) = plan.bridge(r, d, sign, item) {
                            if plan.place(sites, out, p) {
                                side = -sign;
                                d += 12.;
                                break 'box_fit;
                            }
                        }
                    }
                }
            }
            d += 2.;
        }
    }

    // Alternate sides along exposed stretches. If an entrance or junction
    // rules out the first bay, try the opposite kerb and nearby stations.
    for r in net.roads.iter().filter(|r| eligible(r) && r.is_tarmac) {
        let seed = hash_str(&r.uid) ^ scene.seed;
        let mut d = 8. + (seed % 6) as f32;
        let mut side = if seed & 1 == 0 { 1. } else { -1. };
        while d < r.total_len - 5. {
            let hash = hash_int((seed ^ d.to_bits()) as i32);
            let item = match hash % 10 {
                0 => TRUCK,
                1..=5 => VAN,
                _ => CAR,
            };
            'bay: for offset in [0., 3., -3., 6.] {
                let s = d + offset;
                if !plan.exposed(sample(r, s), 4.8) {
                    continue;
                }
                for sign in [side, -side] {
                    for choice in std::iter::once(item).chain((item != CAR).then_some(CAR)) {
                        if let Some(p) = plan.park(r, s, sign, choice) {
                            if plan.place(sites, out, p) {
                                side = -sign;
                                break 'bay;
                            }
                        }
                    }
                }
            }
            d += 14. + (hash % 6) as f32;
        }
    }

    // When a road, forecourt or alley still has an unprotected side,
    // turn a kiosk or a working bay toward that street. Never occupy a
    // pavement. Leave both ends of each bay open to a pair of runners.
    for r in net.roads.iter().filter(|r| eligible(r)) {
        let mut d = 5.;
        while d <= r.total_len - 4. {
            let (point, tangent) = point_at_dist(&r.pts, &r.dists, d);
            let axis = Vec2::from_array(tangent);
            let point = Vec2::from_array(point);
            let seed = hash_int((hash_str(&r.uid) ^ scene.seed ^ d.to_bits()) as i32);
            for side in [-1., 1.] {
                let n = axis.perp() * side;
                let edge = point + n * (r.half_w + r.sidewalk_w);
                let target = edge + n * 3.5;
                if !plan.exposed(target, 7.5) || sites.ledger.in_water_or_quay(target.x, target.y, 1.) {
                    continue;
                }
                let Some(near) = sites
                    .bodies
                    .iter()
                    .min_by(|a, b| a.outer.point_gap(target).total_cmp(&b.outer.point_gap(target)))
                else {
                    continue;
                };
                if near.outer.point_gap(target) > 32. {
                    continue;
                }
                let b = &buildings[near.index];
                let options = if b.spec.industrial {
                    [
                        ("street", "freight-box"),
                        ("street", "skip"),
                        ("street", "gen-trailer"),
                        ("street", "weigh-office"),
                    ]
                } else if b.spec.is_residential {
                    [
                        ("street", "switch-hut"),
                        ("street", "distribution"),
                        ("street", "skip"),
                        ("street", "dustcart-bin"),
                    ]
                } else {
                    [
                        ("street", "news"),
                        ("prop", "newsstand"),
                        ("street", "dispatch"),
                        ("street", "distribution"),
                    ]
                };
                for i in 0..options.len() {
                    let item = options[(i + seed as usize) % options.len()];
                    let along = matches!(item.1, "freight-box" | "skip");
                    let front = if along { axis * side } else { -n };
                    let Some(model) = measured(item.0, item.1) else {
                        continue;
                    };
                    let depth = model.bounds[if along { 0 } else { 2 }];
                    let centre = edge + n * (depth * 0.5 + 1.7);
                    let Some(p) = at(item, centre, front, "loading_bay") else {
                        continue;
                    };
                    let body = prop_box(&p);
                    if net
                        .junctions
                        .iter()
                        .any(|j| body.point_gap(vec2(j.x, j.z)) < j.radius + 1.)
                    {
                        continue;
                    }
                    if plan.place(sites, out, p) {
                        break;
                    }
                }
            }
            d += 5.;
        }
    }
    plan.yards(sites, out, scene.seed);
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn yard_loads_cannot_bridge_a_notch_in_the_property_line() {
        let lot = [
            [0., 0.],
            [20., 0.],
            [20., 16.],
            [10.5, 16.],
            [10.5, 8.],
            [9.5, 8.],
            [9.5, 16.],
            [0., 16.],
        ];
        let body = Rect::new(vec2(10., 10.), 0.27, vec2(2., 1.));
        assert!(body.corners().iter().all(|p| point_in_poly(p.x, p.y, &lot)));
        assert!(crosses_border(body, &lot));
        assert!(!crosses_border(Rect::new(vec2(5., 10.), 0.27, body.half), &lot));
    }
}
