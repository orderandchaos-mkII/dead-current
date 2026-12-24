//! Fixed addresses for each work site. Smaller loose pieces follow their
//! load, so an edit that closes a yard cannot leave an orphaned drum behind.
use super::addresses::{district, Mark};
use super::*;

impl Frontages<'_> {
    fn paved(&self, at: Vec2) -> bool {
        self.net.closed_zones.iter().any(|zone| {
            matches!(
                zone.gt.id,
                "dock_apron" | "concrete_yard" | "carpark" | "cobble" | "common_plaza" | "pavement"
            ) && zone.pts.len() >= 3
                && point_in_poly(at.x, at.y, &zone.pts)
        })
    }

    // Try the exact address first. Slide sideways along the wall before
    // trying the diagonals. A load may move at most two metres.
    fn mark(
        &mut self,
        sites: &mut Sites,
        out: &mut Vec<AutoProp>,
        (id, x, z, degrees): Mark,
        kind: &'static str,
    ) {
        let source = match id {
            "phone-booth" | "van" | "saloon" | "truck" | "motorbike" => "prop",
            _ => "street",
        };
        let target = vec2(x as f32, z as f32);
        let bay = if kind == "carpark_car" {
            let Some(lot) = self.net.closed_zones.iter().find(|z| {
                z.gt.id == "carpark"
                    && !z.no_auto_wfc
                    && z.pts.len() >= 3
                    && point_in_poly(target.x, target.y, &z.pts)
            }) else {
                return;
            };
            Some(lot)
        } else {
            None
        };
        let theta = (degrees as f32).to_radians();
        let facing = vec2(theta.sin(), theta.cos());
        let Some(mut item) = at((source, id), target, facing, kind) else {
            return;
        };
        let initial = vec2(item.x, item.z);
        for ring in 0..=4 {
            let n = if ring == 0 { 1 } else { 16 };
            for j in 0..n {
                let a = std::f32::consts::PI * (j % 2) as f32 + std::f32::consts::TAU * (j / 2) as f32 / 16.;
                let v = (facing.perp() * a.cos() + facing * a.sin()) * (ring as f32 * 0.5);
                let dest = target + v;
                if kind == "bank" && self.paved(dest) {
                    continue;
                }
                if ring > 0 {
                    let shift = Line::new(target, dest).rect(0.1);
                    if sites.roads.iter().any(|(road, _)| road.overlaps(shift, 0.))
                        || sites.reserved.iter().any(|q| q.overlaps(shift, 0.))
                    {
                        continue;
                    }
                }
                [item.x, item.z] = (initial + v).to_array();
                if let Some(z) = bay {
                    if !point_in_poly(dest.x, dest.y, &z.pts) || crosses_border(prop_box(&item), &z.pts) {
                        continue;
                    }
                }
                if self.place(sites, out, item.clone()) {
                    return;
                }
            }
        }
    }

    pub(super) fn deliveries(
        &mut self,
        sites: &mut Sites,
        out: &mut Vec<AutoProp>,
        scene: &Scene,
        ctx: &UrbanContext,
    ) {
        let Some(d) = district(&scene.name) else { return };
        // Removing a checkpoint in Studio must remove its tower and
        // sandbag wings. Match the opening after the wall solver has run.
        for &q in d.gates {
            let p = vec2(q.1 as f32, q.2 as f32);
            if ctx
                .resolved_walls
                .iter()
                .any(|w| w.wall_type == "checkpoint" && wall_rect(w).point_gap(p) < 23.)
            {
                self.mark(sites, out, q, "checkpoint")
            }
        }
        if sites.bodies.is_empty() {
            return;
        }
        for &q in d.freight {
            self.mark(sites, out, q, "depot")
        }
        for &q in d.parking {
            self.mark(sites, out, q, "carpark_car")
        }
        for &q in d.frontages {
            self.mark(sites, out, q, "roadside")
        }
    }

    fn details(&mut self, sites: &mut Sites, out: &mut Vec<AutoProp>) {
        for i in 0..out.len() {
            let p = &out[i];
            if !matches!(p.kind, "checkpoint" | "depot" | "roadside") {
                continue;
            }
            let id = match p.asset_id {
                "sandbag-corner" => "sandbag",
                "sandbag-row" => "burst-sack",
                "drum-screen" => "filled-drum",
                "machine-crate" | "iron-beams" => "tin-drum",
                "bulk-bin" => "sacks",
                _ => continue,
            };
            let r = prop_box(p);
            if out
                .iter()
                .any(|s| s.asset_id == id && r.point_gap(vec2(s.x, s.z)) < 20.)
            {
                continue;
            }
            let Some(dim) = measured("street", id) else {
                continue;
            };
            for sign in [1., -1.] {
                let pos = r.c + r.side * (sign * (r.half.x + dim.bounds[0] * 0.5 + 0.32));
                let Some(q) = at(("street", id), pos, r.front, "roadside") else {
                    continue;
                };
                if self.place_beside(sites, out, q, Some(r.c)) {
                    break;
                }
            }
        }
    }

    fn plant(&mut self, sites: &mut Sites, out: &mut Vec<AutoProp>, tree: AutoProp, face: Vec2) -> bool {
        let trunk = vec2(tree.x, tree.z);
        let bed = if self.paved(trunk) {
            let Some(bed) = at(("street", "tree-bed"), trunk, face, "planter") else {
                return false;
            };
            if !sites.accepts(&bed) {
                return false;
            }
            Some(bed)
        } else {
            None
        };
        if !self.place(sites, out, tree) {
            return false;
        }
        if let Some(bed) = bed {
            sites.occupied.push(prop_box(&bed));
            out.push(bed);
        }
        true
    }

    pub(in crate::dressing) fn verges(&mut self, sites: &mut Sites, out: &mut Vec<AutoProp>, scene: &Scene) {
        let Some(d) = district(&scene.name) else { return };
        if self.net.roads.is_empty() {
            return;
        }
        self.details(sites, out);
        for &q in d.banks {
            self.mark(sites, out, q, "bank")
        }
        let mut slots = Vec::new();
        for r in self.net.roads.iter().filter(|r| available(r, scene)) {
            let seed = hash_str(&r.uid) ^ scene.seed;
            let mut d = 6. + (seed % 4) as f32;
            while d < r.total_len - 5. {
                let c = sample(r, d);
                let t = (sample(r, d + 1.) - sample(r, d - 1.)).normalize_or_zero();
                if t.length_squared() > 0.9
                    && !self
                        .net
                        .junctions
                        .iter()
                        .any(|j| c.distance(vec2(j.x, j.z)) < j.radius + 3.)
                {
                    for side in [-1., 1.] {
                        let normal = t.perp() * side;
                        let key = hash_int((seed ^ (d * side).to_bits()) as i32);
                        let edge = c + normal * (r.half_w + r.sidewalk_w);
                        slots.push((key, edge, normal));
                    }
                }
                d += 7.;
            }
        }
        slots.sort_by_key(|s| s.0);
        let mut trees = 0;
        for (seed, edge, normal) in slots {
            let id = match (seed / 37) % 13 {
                0..=4 => "pollard",
                5..=6 => "apple",
                7..=10 => "ash",
                _ => "wind-pine",
            };
            for i in 0..2 {
                let key = seed.rotate_left(i * 7);
                let a = (key % 360) as f32;
                let front = Vec2::from_angle(a.to_radians()).rotate(-normal);
                // Smaller pollards fit the old street plots. The largest crowns
                // belong on the park paths and less constrained verges.
                let scale = match id {
                    "wind-pine" => 0.69 + (key % 25) as f32 * 0.01,
                    "apple" => 0.63 + (key % 23) as f32 * 0.01,
                    _ => 0.54 + (key % 23) as f32 * 0.01,
                };
                let c = edge + normal.perp() * (8.6 * i as f32);
                let Some(mut tree) = scaled(("street", id), c, front, "verge", scale) else {
                    break;
                };
                let shift = normal * (prop_box(&tree).radius(normal) + 0.63 + 0.32 * i as f32);
                tree.x += shift.x;
                tree.z += shift.y;
                if !self.plant(sites, out, tree, -normal) {
                    break;
                }
                trees += 1;
                if trees == 36 {
                    return;
                }
                if key % 3 == 0 {
                    break;
                }
            }
        }
    }
}
