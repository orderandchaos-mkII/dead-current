//! Fit functional groups to a parcel before embellishing them. The same
//! plan works across the upper slab, a split ground floor and a narrow
//! frontage. Each proposed fit still has to pass the physical room checks.
use super::{centre, storey, Axes, Floor, Plan, Use};
use crate::{
    assets::{measured, Size},
    footprint::{Line, Rect, SHELL},
    wfc_solver::{hash_int, hash_str, SolvedBuilding, DIRS},
};
use glam::{vec2, Vec2};
use std::f32::consts::PI;

#[derive(Clone, Copy, Debug)]
pub struct Fit {
    pub source: &'static str,
    pub id: &'static str,
    pub zone: Use,
    pub size: Size,
    pub rect: Rect,
    pub scale: f32,
}
impl Fit {
    pub fn yaw(self) -> f32 {
        self.rect.front.x.atan2(self.rect.front.y)
    }
    pub fn origin(self) -> Vec2 {
        self.rect.c - self.size.rect(Vec2::ZERO, self.yaw(), self.scale).c
    }
    fn solid(&self) -> bool {
        matches!(self.id, "crate" | "warehouse-rack" | "dispatch-bench")
            || super::counter(self.id).is_some()
    }
}

#[derive(Clone, Copy)]
struct Spot {
    /// The nearest cell or the inner face of a backing wall.
    p: Vec2,
    n: Vec2,
    wall: bool,
}

struct Layout<'a, F> {
    b: &'a SolvedBuilding,
    level: u32,
    floor: Floor,
    axes: Axes,
    seed: u32,
    spots: Vec<Spot>,
    items: Vec<Fit>,
    fixed: Vec<Rect>,
    seats: Vec<Rect>,
    accept: F,
}

fn asset(id: &'static str) -> (&'static str, Size) {
    if let Some(m) = measured("review", id) {
        return ("review", m);
    }
    (
        "prop",
        measured("prop", id).unwrap_or_else(|| panic!("Unregistered fitting {id}")),
    )
}

fn backed(id: &str) -> bool {
    matches!(
        id,
        "range"
            | "galley"
            | "fridge"
            | "tube-tv"
            | "hi-fi"
            | "night-chiller"
            | "roller"
            | "display-wall"
            | "chemist"
            | "lobby-fig"
            | "switchgear"
            | "brine"
            | "locker-bank"
            | "steam-pipes"
            | "wardrobe"
            | "microwave"
            | "pantry"
            | "washstand"
            | "cupboard"
            | "open-locker"
            | "vending-machine"
            | "index-steel"
            | "line-relays"
            | "letterboxes"
            | "cigarette-machine"
            | "vhs-drop-box"
            | "crt-vending-bank"
            | "laundry-rack"
    )
}
fn islands(id: &str) -> bool {
    matches!(
        id,
        "dry-goods"
            | "snack-bar"
            | "cash-wrap"
            | "teller"
            | "hoist"
            | "bales"
            | "sawhorse"
            | "tackle"
            | "motorbike"
            | "dispatch"
            | "pallet-jack"
            | "breakfast"
            | "record-table"
            | "screen"
            | "triage"
            | "fish-ice"
            | "lathe"
            | "welding-curtain"
            | "diner-booth"
    )
}

fn sites(b: &SolvedBuilding, level: u32) -> Vec<Spot> {
    let mut spots = Vec::new();
    for c in b.cells.iter().filter(|c| c.floors > level) {
        let p = centre(c.gx, c.gz);
        for dir in DIRS {
            let n = vec2(dir.dx as f32, dir.dz as f32);
            let wall = p - n * 1.5;
            let outside = b.edges.iter().find(|e| {
                e.gx == c.gx && e.gz == c.gz && e.dir.dx == -dir.dx && e.dir.dz == -dir.dz
            });
            let partition = if level == 0 {
                b.partitions
                    .iter()
                    .find(|e| vec2(e.wx, e.wz).distance_squared(wall) < 0.01)
            } else {
                None
            };
            if outside.is_some_and(|e| level > 0 || (!e.has_door && e.module != "roller_shutter"))
                || partition.is_some_and(|e| !e.has_door)
            {
                spots.push(Spot {
                    p: wall
                        + n * if outside.is_some() {
                            SHELL + 0.142
                        } else {
                            0.179
                        },
                    n,
                    wall: true,
                });
            }
            if outside.is_none() && partition.is_none() {
                spots.push(Spot {
                    p: p - n * 1.43,
                    n,
                    wall: false,
                });
                spots.push(Spot {
                    p: p - n * 0.791,
                    n,
                    wall: false,
                });
            }
            spots.push(Spot { p, n, wall: false });
        }
    }
    spots
}

// The hand-drawn layout decides where work starts, which way subsequent
// rows face and how a customer or resident moves between them.
fn focus(f: Floor, axes: Axes, back: bool, k: usize) -> (Vec2, Vec2) {
    use Plan::*;
    let x = axes.side;
    let z = axes.face;
    let long = if axes.half.x > axes.half.y { x } else { z };
    let sign = if k % 2 == 0 { 1. } else { -1. };
    let (u, v, n) = match (f.plan, back) {
        (Island, false) => (0.19 * sign, 0.13, z),
        (Island, true) => (-0.48, -0.67, x),
        (Run, false) if long == x => (0.25, 0.36 * sign, -z * sign),
        (Run, false) => (-0.36 * sign, 0.24, x * sign),
        (Run, true) if long == x => (-0.63, 0.12 * sign, x),
        (Run, true) => (0.13 * sign, -0.61, z),
        (Dogleg, false) => (-0.52, 0.27 * sign, x),
        (Dogleg, true) => (0.39, -0.51, if k % 2 == 0 { -x } else { z }),
        (Gallery, false) => (0.53 * sign, 0.54, -z),
        (Gallery, true) => (-0.28 * sign, -0.52, z),
        (Split, false) => (0.49, 0.39 * sign, -x),
        (Split, true) => (-0.48, 0.32 * sign, x),
        (Spine, false) if long == z => (0.53 * sign, 0.14, -sign * x),
        (Spine, false) => (-0.14, 0.53 * sign, -sign * z),
        (Spine, true) if long == z => (0.46 * sign, -0.71, z),
        (Spine, true) => (0.71, 0.44 * sign, -x),
        (Bays, false) => (0.28 * sign, 0.39, -x * sign),
        (Bays, true) => (0.27, -0.48, z),
        (Offset, false) => (0.34, -0.09, if k % 2 == 0 { z } else { -x }),
        (Offset, true) => (-0.56, -0.34, x),
    };
    (axes.point(u, v), n)
}

impl<F: FnMut(Fit) -> bool> Layout<'_, F> {
    fn add(&mut self, a: Fit) -> bool {
        let r = a.rect;
        // Test both ends of the pick face against the permanent fittings,
        // including the player's shoulders in a rotated workshop.
        let work = crate::circulation::clear_work(a.id, r, self.b.xform.angle + a.yaw());
        if self.fixed.iter().any(|w| {
            w.overlaps(r, 0.09)
                || work.is_some_and(|p| w.overlaps(p, 0.02))
                || a.opening().is_some_and(|door| w.overlaps(door, 0.6))
        }) {
            return false;
        }
        if self.items.iter().any(|b| {
            if a.partition() && b.partition() {
                b.rect.separation(r) < -0.097
            } else {
                b.rect.overlaps(r, 0.194)
            }
        }) || self.seats.iter().any(|b| b.overlaps(r, 0.015))
        {
            return false;
        }
        // Save the approach to the working face. This is open space,
        // shared with other work areas, door traffic and combat routes.
        let pad = super::counter(a.id);
        let approach = if a.solid() {
            let offset = pad.map_or(0., |p| p.x * a.scale);
            let disc = Rect::aligned(
                r.c + r.side * offset + r.front * (r.half.y + 0.713),
                r.front,
                Vec2::splat(0.545),
            );
            if self.items.iter().any(|b| b.rect.overlaps(disc, 0.04))
                || self.fixed.iter().any(|w| w.overlaps(disc, 0.04))
                || self.b.edges.iter().any(|e| {
                    let n = vec2(e.dir.dx as f32, e.dir.dz as f32);
                    disc.overlaps(
                        Rect::aligned(vec2(e.wx, e.wz) - n * 0.14, n, vec2(1.5, 0.14)),
                        0.,
                    )
                })
                || (self.level == 0
                    && self.b.partitions.iter().any(|e| {
                        disc.overlaps(
                            Rect::aligned(
                                vec2(e.wx, e.wz),
                                vec2(e.dir.dx as f32, e.dir.dz as f32),
                                vec2(1.5, 0.1),
                            ),
                            0.,
                        )
                    }))
                || crate::stairs::reserved(self.b, disc, 0.15)
            {
                return false;
            }
            Some(disc)
        } else {
            None
        };
        if !(self.accept)(a) {
            return false;
        }
        if let Some(disc) = approach {
            self.seats.push(disc);
        }
        self.items.push(a);
        true
    }

    // The two garden homes now have wings on opposite sides of the
    // through path, which connects doors on the centre line. The bungalow
    // has a compact galley. The larger home gets a separate breakfast area.
    fn cottage(&mut self, address: &str) {
        let bungalow = address == "M33";
        let entries: &[(&str, f32, f32, i32)] = if bungalow {
            &[
                ("tube-tv", 1.743, 5.231, 2),
                ("loveseat", 1.729, 2.545, 0),
                ("studio-daybed", 7.089, 4.967, 2),
                ("galley", 8.232, 1.436, -1),
                ("fridge", 6.648, 0.851, 0),
                ("sideboard", 1.55, 0.847, 0),
                ("clock-radio", 8.131, 3.868, -1),
                ("record-table", 1.842, 3.892, 2),
            ]
        } else {
            &[
                ("tube-tv", 1.639, 8.238, 2),
                ("loveseat", 1.698, 5.437, 0),
                ("range", 8.168, 1.64, -1),
                ("fridge", 8.15, 3.439, -1),
                ("linen-bed", 7.106, 7.931, 2),
                ("breakfast", 1.146, 2.052, 1),
                ("wardrobe", 8.213, 5.348, -1),
                ("clock-radio", 6.045, 6.865, 2),
                ("microwave", 0.843, 3.639, 1),
                ("record-table", 1.56, 6.89, 0),
                ("hi-fi", 0.8, 7.581, 1),
            ]
        };
        for &(id, x, z, turn) in entries {
            let (source, size) = asset(id);
            let zone = if matches!(
                id,
                "galley" | "range" | "microwave" | "breakfast" | "fridge"
            ) {
                Use::Kitchen
            } else {
                Use::Bedsit
            };
            let c = vec2(self.b.bounds.x0 + x, self.b.bounds.z0 + z);
            let rect = Rect::new(
                c,
                turn as f32 * (PI * 0.5),
                vec2(size.bounds[0], size.bounds[2]) * 0.5,
            );
            // Where a cabinet closes a corner, slide it along this wall
            // before dropping the optional piece from the set.
            for (u, v) in [
                (0., 0.),
                (0.165, 0.),
                (-0.165, 0.),
                (0., 0.25),
                (0., -0.147),
                (0.412, 0.174),
                (-0.373, 0.221),
            ] {
                let rect = Rect::aligned(rect.to_world(vec2(u, v)), rect.front, rect.half);
                if self.add(Fit {
                    source,
                    id,
                    size,
                    scale: 1.,
                    rect,
                    zone,
                }) {
                    break;
                }
            }
        }
    }

    /// Real back walls, a door reveal, and the full swing of each opening
    /// stay clear throughout fitting. Also put candidate backing points along
    /// the new wall, so freestanding kit does not fill a corridor.
    fn divide(&mut self) -> bool {
        let draft = super::dividers::plan(self.b, self.level, self.floor, self.axes, self.seed);
        for a in draft.walls {
            if !self.add(a) {
                continue;
            }
            if let Some(gap) = a.opening() {
                self.seats.push(Rect::aligned(
                    gap.c,
                    gap.front,
                    vec2(gap.half.x - 0.083, 0.991),
                ));
            }
            let r = a.rect;
            let n = (r.half.x / 1.307).ceil().max(1.) as usize;
            for i in 0..n {
                let x = ((i * 2 + 1) as f32 / n as f32 - 1.) * r.half.x;
                for sign in [-1., 1.] {
                    let p = r.to_world(vec2(x, sign * (r.half.y + 0.22)));
                    self.spots.push(Spot {
                        p,
                        n: r.front * sign,
                        wall: true,
                    });
                }
            }
        }
        let Some(corridor) = draft.corridor else {
            return false;
        };
        self.seats.push(corridor);
        for (i, r) in draft.rooms.into_iter().enumerate() {
            self.suite(r, i);
        }
        if self.floor.front == Use::Bedsit {
            // The corridor can divide a boarding house into small studios.
            // Fit missing essentials while all the suite walls are available.
            for (id, index) in [("galley", 0), ("tube-tv", 0), ("loveseat", 1)] {
                if !self.items.iter().any(|a| a.id == id || (id == "galley" && a.id == "range")) {
                    self.place(id, Use::Bedsit, index);
                }
            }
        }
        if let Some(room) = draft.shared {
            let focus = self.floor.back;
            self.spots.retain(|s| room.point_gap(s.p) < 0.18);
            for (i, id) in focus.furniture().iter().take(7).enumerate() {
                self.place(id, focus, i);
            }
        }
        true
    }

    fn suite(&mut self, r: Rect, i: usize) {
        let variant = self.seed as usize + i;
        let zone = self.floor.front;
        let w = r.half.x;
        let d = r.half.y;
        let mut put = |id: &'static str, uv: Vec2, turn: f32| {
            let (source, size) = asset(id);
            let half = vec2(size.bounds[0], size.bounds[2]) * 0.5;
            let rect = Rect::aligned(
                r.to_world(uv),
                if turn < 0. { -r.front } else { r.front },
                half,
            );
            if rect.corners().iter().any(|p| r.point_gap(*p) > 0.) {
                return false;
            }
            self.add(Fit {
                source,
                id,
                rect,
                zone,
                size,
                scale: 1.,
            })
        };
        let left = if variant % 2 == 0 { 1. } else { -1. };
        let mut side = left;
        let bed = if zone == Use::Bedsit && variant % 2 == 1 {
            "studio-daybed"
        } else {
            "linen-bed"
        };
        'bed: for (inset, depth) in [
            (1.603, 1.073),
            (1.623, 1.651),
            (2.226, 1.297),
            (2.446, 1.832),
            (w, 1.478),
        ] {
            for sign in [left, -left] {
                if put(bed, vec2(sign * (w - inset), -d + depth), 1.) {
                    side = sign;
                    break 'bed;
                }
            }
        }
        let other = -side;
        let case = if zone == Use::Bedsit {
            "galley"
        } else if variant % 2 == 1 {
            "sideboard"
        } else {
            "valet"
        };
        if !put(case, vec2(other * (w - 1.267), -d + 0.776), 1.) {
            put("record-table", vec2(other * (w - 1.17), -d + 0.961), 1.);
        }
        let screen = if variant % 5 == 2 {
            "type-86"
        } else {
            "tube-tv"
        };
        for t in [side, other] {
            if put(screen, vec2(t * (w - 1.509), d - 0.743), -1.) {
                break;
            }
        }
        if d > 2.645 || zone == Use::Bedsit {
            let id = if zone == Use::Bedsit || variant % 2 == 0 {
                "loveseat"
            } else {
                "breakfast"
            };
            put(id, vec2(other * (w - 1.695), 0.161), 1.);
        }
    }

    fn mate(&mut self, a: Fit) {
        let r = a.rect;
        let side = if a.id == "type-86" || self.seed % 2 == 0 {
            1.
        } else {
            -1.
        };
        let (id, turn, offsets): (&str, _, &[(f32, f32)]) = match a.id {
            "type-86" => (
                "office-chair",
                PI - 0.167 * side,
                &[(-0.552, 1.061), (-0.613, 1.253), (-0.697, 1.132)],
            ),
            "tube-tv" => (
                "loveseat",
                PI,
                &[(0., 2.81), (0.13, 2.39), (-0.06, 3.49), (-0.18, 2.065)],
            ),
            "range" => ("fridge", 0., &[(1.73, 0.), (-1.73, 0.)]),
            "retro-arcade-twin" => ("retro-arcade-twin", 0., &[(1.202, 0.038), (-1.202, 0.038)]),
            "roller" => ("roller", 0., &[(1.876, 0.), (-1.876, 0.)]),
            "linen-bed" => ("clock-radio", 0., &[(-0.59, 1.29), (-0.58, -1.26)]),
            "triage" => ("screen", PI * 0.5, &[(1.638, 0.), (-1.638, 0.)]),
            "dry-goods" => ("dry-goods", 0., &[(0., 2.58), (0., -2.58)]),
            "warehouse-rack" => ("warehouse-rack", 0., &[(2.78, 0.), (-2.78, 0.)]),
            _ => return,
        };
        if self.b.cells.len() < 10
            && matches!(
                id,
                "roller"
                    | "warehouse-rack"
                    | "retro-arcade-twin"
                    | "dry-goods"
                    | "fridge"
                    | "screen"
            )
        {
            return;
        }
        let (source, size) = asset(id);
        let scale = if id == "office-chair" { 0.91 } else { 1. };
        for &(x, z) in offsets {
            let c = r.to_world(vec2(x * side, z));
            if self.level == 0
                && self.b.partitions.iter().any(|p| {
                    let d = vec2(p.dir.dx as f32, p.dir.dz as f32).perp() * 1.5;
                    let q = vec2(p.wx, p.wz);
                    Line::new(c, r.c)
                        .intersects(Line::new(q - d, q + d))
                        .is_some()
                })
            {
                continue;
            }
            if self.level > 0
                && self.items.iter().any(|wall| {
                    wall.partition() && {
                        let p = wall.rect;
                        let d = p.side * p.half.x;
                        Line::new(c, r.c)
                            .intersects(Line::new(p.c - d, p.c + d))
                            .is_some()
                    }
                })
            {
                continue;
            }
            let rect = Rect::new(
                c,
                a.yaw() + turn,
                vec2(size.bounds[0], size.bounds[2]) * (scale * 0.5),
            );
            if self.add(Fit {
                source,
                id,
                size,
                scale,
                rect,
                zone: a.zone,
            }) {
                break;
            }
        }
    }

    fn place(&mut self, id: &'static str, zone: Use, k: usize) -> bool {
        let back = zone == self.floor.back;
        let (source, size) = asset(id);
        let [w, h, d] = size.bounds;
        let compact = self.b.cells.len() < 9;
        let scale = match id {
            "lobby-fig" => 0.8,
            "boiler" | "steam-pipes" => 0.89,
            "newsstand" => 0.84,
            "diner-booth" | "loveseat" | "studio-daybed" | "retro-arcade-twin" | "snack-bar"
                if compact =>
            {
                0.90
            }
            _ => 1.,
        };
        if h * scale + 0.43 > self.b.style.story_height {
            return false;
        }
        let half = vec2(w, d) * (0.5 * scale);
        let (mut aim, mut facing) = focus(self.floor, self.axes, back, k);
        let ref_id = match id {
            "loveseat" | "record-table" => "tube-tv",
            "fridge" | "pantry" | "microwave" => "range",
            "clock-radio" => "linen-bed",
            "swivel" => "record-table",
            "cart" => "hoist",
            "aid-trolley" | "screen" => "triage",
            "folding" => "roller",
            "index-steel" | "copy-room" => "type-86",
            "night-chiller" => "dry-goods",
            "warehouse-rack" => "warehouse-rack",
            "diner-booth" => "diner-booth",
            "paperbacks" => "paperbacks",
            "rental" => "rental",
            _ => "",
        };
        let near = self
            .items
            .iter()
            .rev()
            .find(|a| a.id == ref_id && a.zone == zone)
            .map(|a| a.rect);
        let desk = matches!(id, "cash-wrap" | "teller");
        let monitor = matches!(id, "tube-tv" | "type-86" | "display-wall");
        if let Some(r) = near {
            let off = if id == "loveseat" {
                2.87
            } else if id == "record-table" {
                1.36
            } else {
                0.
            };
            if off > 0. {
                aim = r.c + r.front * off;
                facing = -r.front;
            } else {
                aim = r.c;
                facing = r.front;
            }
        } else if desk && self.level == 0 {
            if let Some(e) = self
                .b
                .edges
                .iter()
                .find(|e| e.has_door && e.dir.name == self.b.street_dir.name)
            {
                let entry = vec2(e.wx, e.wz);
                facing = -self.axes.face;
                aim = entry - 0.32 * self.axes.face * self.axes.half.y + self.axes.side * 2.37;
            }
        }
        let variation = hash_int((hash_str(id) ^ self.seed ^ (k as u32).wrapping_mul(367)) as i32);
        let mut list = Vec::new();
        let at_wall = backed(id);
        let free = islands(id);
        let rail = matches!(self.floor.plan, Plan::Run | Plan::Spine | Plan::Bays);
        for (i, spot) in self.spots.iter().enumerate() {
            let n = spot.n;
            let centre = if spot.wall {
                spot.p + n * half.y
            } else {
                spot.p
            };
            let tie = hash_int((variation ^ i as u32) as i32);
            let t = ((tie % 101) as f32 * 0.01 - 0.5) * 0.63;
            let c = centre - n.perp() * t;
            let mut cost = (aim - c).length() * 0.58;
            if self.floor.rear(self.axes, c) != back {
                cost += 6.2;
            }
            let alignment = n.dot(facing);
            cost += (1. - alignment) * if rail || near.is_some() { 1.16 } else { 0.67 };
            if !spot.wall && matches!(id, "range" | "washstand" | "pantry" | "wardrobe") {
                cost += 9.1;
            }
            if spot.wall {
                cost += if free {
                    4.7
                } else if at_wall {
                    -2.6
                } else {
                    0.28
                };
            } else if at_wall {
                cost += 1.45;
            }
            let mut weight = 0.;
            for first in self.items.iter().filter(|a| a.id == id) {
                let local = first.rect.to_local(c);
                // Continue runs at a shelf end or a parallel aisle. Small
                // positional changes are allowed where the shell pinches.
                if rail
                    || matches!(
                        id,
                        "rental" | "dry-goods" | "paperbacks" | "roller" | "warehouse-rack"
                    )
                {
                    let right =
                        (local.x.abs() - (half.x + first.rect.half.x + 0.3)).abs() + local.y.abs();
                    let across =
                        (local.y.abs() - (half.y + first.rect.half.y + 1.62)).abs() + local.x.abs();
                    let bonus = 3.6 - right.min(across) - 2. * (1. - n.dot(first.rect.front).abs());
                    if bonus > weight {
                        weight = bonus;
                    }
                }
            }
            cost -= weight;
            if monitor && n.dot(self.axes.centre - c) < 0. {
                cost += 2.1;
            }
            if id == "loveseat" || id == "record-table" {
                if let Some(r) = near {
                    let obstructed = self.items.iter().any(|w| {
                        w.partition() && {
                            let v = w.rect.side * w.rect.half.x;
                            Line::new(c, r.c)
                                .intersects(Line::new(w.rect.c - v, w.rect.c + v))
                                .is_some()
                        }
                    }) || (self.level == 0
                        && self.b.partitions.iter().any(|w| {
                            let p = vec2(w.wx, w.wz);
                            let v = vec2(w.dir.dx as f32, w.dir.dz as f32).perp() * 1.5;
                            Line::new(c, r.c)
                                .intersects(Line::new(p - v, p + v))
                                .is_some()
                        }));
                    if obstructed {
                        continue;
                    }
                }
            }
            if id == "loveseat" {
                if let Some(tv) = near {
                    let local = tv.to_local(c);
                    cost += local.x.abs() * 1.93
                        + (local.y - 2.7).abs() * 1.63
                        + 3. * (1. + tv.front.dot(n));
                }
            }
            cost += ((tie >> 10) % 131) as f32 * 0.009;
            if spot.wall || rail || half.x < 0.64 {
                list.push((cost + 0.15, centre, n));
            }
            list.push((cost, c, n));
        }
        list.sort_unstable_by(|a, b| a.0.total_cmp(&b.0));
        for (_, c, n) in list {
            let rect = Rect::aligned(c, n, half);
            let a = Fit {
                source,
                id,
                zone,
                size,
                rect,
                scale,
            };
            if self.add(a) {
                if k < 4 || id == "type-86" {
                    self.mate(a);
                }
                return true;
            }
        }
        false
    }
}

pub fn arrange(b: &SolvedBuilding, level: u32, guarded: bool, accept: impl FnMut(Fit) -> bool) {
    let Some(floor) = storey(b, level) else {
        return;
    };
    let count = b.cells.iter().filter(|c| c.floors > level).count();
    let mut fit = Layout {
        b,
        level,
        floor,
        seed: b.seed ^ level.wrapping_mul(3643),
        axes: Axes::new(b.bounds, b.street_dir),
        spots: sites(b, level),
        fixed: super::fittings(b, level),
        items: vec![],
        seats: vec![],
        accept,
    };
    let address = b.occupant.map_or("", |o| o.address);
    if let Some(lift) = b.stair_plan.as_ref().and_then(|p| p.lift) {
        fit.seats.push(lift.lobby);
    }
    // These fixed banks need an unoccupied face towards the hall.
    if level == 0 {
        let aisle = match address {
            // At the rear entrance the stair cuts off the east sidestep.
            // Keep a clear bay between the door and the first landing.
            "H-A01" => Some((12.0, 1.5, 3.00, 3.0)),
            "H-E05" => Some((10.5, 21.1, 3.25, 1.5)), // pinball players
            "H-C10" => Some((2.55, 19.5, 1.50, 4.50)), // inspection line
            "H-D14" => Some((6., 2.85, 3.75, 1.50)),  // luggage retrieval
            _ => None,
        };
        if let Some((x, z, w, d)) = aisle {
            fit.seats.push(Rect::new(
                vec2(b.bounds.x0 + x, b.bounds.z0 + z),
                0.,
                vec2(w, d) * 0.5,
            ));
        }
    }
    if level == 0 && b.spec.landmark.is_some() && b.workstation.is_none() {
        if let Some(f) = crate::mesh_builder::equipment_mount(b) {
            let [x, _, z] = f.pt(0., 0., 0.);
            let [u, _, v] = f.pt(0., 0., 1.);
            let n = vec2(u - x, v - z).normalize();
            fit.seats
                .push(Rect::aligned(vec2(x, z) + n * 0.56, n, vec2(1.17, 0.626)));
        }
    }
    if level == 0
        && b.bounds.w == 9.
        && ((address == "M33" && b.bounds.d == 6.) || (address == "M80" && b.bounds.d == 9.))
    {
        fit.cottage(address);
        if fit.items.iter().any(|p| matches!(p.id, "range" | "galley"))
            && fit
                .items
                .iter()
                .any(|p| matches!(p.id, "linen-bed" | "studio-daybed"))
            && fit.items.iter().any(|p| p.id == "tube-tv")
            && fit.items.iter().any(|p| p.id == "loveseat")
        {
            return;
        }
    }
    if level > 0 && fit.divide() {
        return;
    }
    if let Some(items) = crate::blackpine::billet_furniture(address, level) {
        for &(id, x, z, turn) in items {
            let (source, size) = asset(id);
            let c = vec2(b.bounds.x0 + x, b.bounds.z0 + z);
            let rect = Rect::new(
                c,
                turn as f32 * (PI * 0.5),
                vec2(size.bounds[0], size.bounds[2]) * 0.5,
            );
            fit.add(Fit {
                source,
                id,
                size,
                scale: 1.,
                rect,
                zone: floor.activity(fit.axes, c),
            });
        }
        return;
    }
    let walls = fit.items.len();
    // Keep the long nave and three full-width banks of spinning frames.
    let mut budget = walls + (count * 7 / 10 + 3).min(43);
    if floor.front == Use::Chapel {
        budget = 6;
    }
    if level == 1 && b.spec.landmark == Some("spindle_works") {
        budget = 4;
    }
    if level == 0
        && guarded
        && matches!(
            b.spec.id,
            "garage" | "warehouse" | "workshop" | "post_office"
        )
    {
        fit.place("dispatch-bench", floor.back, 1);
    }
    if level == 0 && floor.front == Use::Parlour && floor.back == Use::Kitchen && count <= 12 {
        fit.place("tube-tv", Use::Parlour, 0);
        if !fit.items.iter().any(|p| p.id == "loveseat") {
            fit.place("loveseat", Use::Parlour, 1);
        }
    }
    if (level > 0 || matches!(address, "Y62" | "M33" | "M80"))
        && (floor.front == Use::Bedsit || floor.back == Use::Bedsit)
    {
        if !fit.items.iter().any(|p| p.id == "tube-tv") {
            fit.place("tube-tv", Use::Bedsit, 0);
        }
        if !fit
            .items
            .iter()
            .any(|p| matches!(p.id, "linen-bed" | "studio-daybed"))
        {
            fit.place("studio-daybed", Use::Bedsit, 3);
        }
        if floor.back == Use::Print {
            fit.place("copy-room", Use::Print, 0);
        }
        if !fit.items.iter().any(|p| matches!(p.id, "galley" | "range")) {
            fit.place("galley", Use::Bedsit, 2);
        }
    }
    if address == "Y33" {
        // The change booth serves the short row of cabinets across the aisle.
        fit.place("teller", Use::Arcade, 0);
    }
    if floor.back == Use::Market || floor.front == Use::Market {
        fit.place("dry-goods", Use::Market, 1);
        fit.place("cash-wrap", Use::Market, 0);
        fit.place("night-chiller", Use::Market, 2);
    }
    // Lead with the domestic group when a shop flat doubles as a kitchen.
    let (a, z) = if floor.back.home() && matches!(floor.front, Use::Kitchen | Use::Bedroom) {
        (floor.back, floor.front)
    } else {
        (floor.front, floor.back)
    };
    for i in 0..budget * 3 {
        if fit.items.len() >= budget {
            break;
        }
        let index = i % 3;
        let (role, k) = if index == 1 {
            (z, i / 3)
        } else {
            (a, 2 * (i / 3) + index / 2)
        };
        let kit = role.furniture();
        let rest = role.refill();
        if kit.is_empty() {
            continue;
        }
        let (items, pos) = if k < kit.len() {
            (kit, k)
        } else {
            (rest, (k - kit.len()) % rest.len())
        };
        let id = items[pos];
        if k < kit.len()
            && fit
                .items
                .iter()
                .filter(|v| v.zone == role && v.id == id)
                .count()
                >= kit[..=k].iter().filter(|&v| *v == id).count()
        {
            continue;
        }
        if k >= kit.len() && count <= 16 {
            continue;
        }
        if matches!(id, "range" | "galley")
            && fit.items.iter().any(|p| matches!(p.id, "range" | "galley"))
        {
            continue;
        }
        if matches!(
            id,
            "breakfast"
                | "fridge"
                | "tube-tv"
                | "pantry"
                | "wardrobe"
                | "clock-radio"
                | "washstand"
                | "microwave"
                | "loveseat"
                | "hi-fi"
                | "valet"
                | "coffee"
        ) && fit.items.iter().any(|p| p.id == id)
        {
            continue;
        }
        if (role.home() || role == Use::Kitchen)
            && fit.items.iter().filter(|p| p.id == id).count() >= 2
        {
            continue;
        }
        if id == "crate"
            && (level != 0 || fit.items.iter().filter(|p| p.id == "crate").count() >= 2)
        {
            continue;
        }
        if !fit.place(id, role, k) && id == "range" {
            fit.place("galley", role, k);
        }
    }
}
