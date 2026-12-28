//! Addressed interiors for Dead Current. Studio lots outside the playable
//! districts still use the catalogue defaults and painted room overrides.
#[path = "rooms/addresses.rs"]
mod addresses;
#[path = "rooms/dividers.rs"]
pub mod dividers;
#[path = "rooms/finishes.rs"]
pub mod finishes;
#[path = "rooms/layout.rs"]
mod layout;
#[path = "rooms/lights.rs"]
mod lights;
#[path = "rooms/prints.rs"]
mod prints;
#[path = "rooms/uses.rs"]
mod uses;
#[path = "rooms/windows.rs"]
pub mod windows;

pub use layout::{arrange, Fit};

use crate::{
    catalogue::CELL_SIZE,
    wfc_solver::{Bounds2D, Dir, SolvedBuilding},
};
use glam::{vec2, Vec2};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Use {
    Arcade,
    Bar,
    Bedroom,
    Bedsit,
    Boiler,
    Chapel,
    Chemist,
    Clinic,
    Cold,
    Diner,
    Electronics,
    Exchange,
    Fish,
    Freight,
    Garage,
    Kitchen,
    Lab,
    Laundry,
    Market,
    Mill,
    Nets,
    Office,
    Parlour,
    Print,
    Radio,
    Reading,
    Reception,
    Records,
    Shelter,
    Sorting,
    Stall,
    Store,
    Tapes,
    Workshop,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Plan {
    /// Work around a freestanding centre, with a service corner.
    Island,
    /// Parallel runs up the long axis.
    Run,
    /// L-shaped public room wrapped round a back room.
    Dogleg,
    /// A broad view across the street with a short return.
    Gallery,
    /// Neighbouring rooms off a shared entrance.
    Split,
    /// Long central circulation flanked by work stations.
    Spine,
    /// Short clusters on either side of a cross aisle.
    Bays,
    /// A staggered, offset counter and a small service room.
    Offset,
}

#[derive(Debug, Clone, Copy)]
pub struct Floor {
    pub front: Use,
    pub back: Use,
    pub plan: Plan,
    pub title: &'static str,
}

#[derive(Debug)]
pub struct Occupant {
    pub address: &'static str,
    pub id: &'static str,
    pub floors: &'static [Floor],
}

impl Occupant {
    /// Faces in the local frame of a lease. On a bend the nearest road
    /// can be a loading lane, or on the other side of a garden wall.
    pub fn frontage(&self) -> Option<&'static str> {
        match self.address {
            // Breakfast rooms face the drying green. The nurse's entrance
            // stays on the bus route, with a second door into the estate.
            "H-A04" => Some("W"),
            // Ambulance flats, pound and market cafe enter off their aprons.
            "H-B18" | "H-C11" | "H-E17" => Some("N"),
            // The hotel addresses the cafe court. The canteen and the
            // shift house open towards one another under the pines.
            "H-E11" | "P-G02" => Some("W"),
            "P-G01" => Some("E"),
            _ => None,
        }
    }

    /// New district directories prefix each address. The street sign and
    /// the directory for that district can use the shorter sector code.
    pub fn door_code(&self) -> &'static str {
        self.address.strip_prefix("H-").or_else(|| self.address.strip_prefix("P-")).unwrap_or(self.address)
    }
}

pub fn occupant(district: &str, id: &str) -> Option<&'static Occupant> {
    addresses::book(district).find(|o| o.id == id)
}

pub fn storey(b: &SolvedBuilding, level: u32) -> Option<Floor> {
    b.occupant?.floors.get(level as usize).copied()
}

impl Use {
    pub fn room(self) -> &'static str {
        use Use::*;
        match self {
            Arcade => "arcade_floor",
            Bar | Diner => "dining_floor",
            Bedroom => "bedroom",
            Bedsit | Parlour => "living_room",
            Boiler | Workshop => "machine_shop",
            Chapel => "nave",
            Chemist => "dispensary",
            Clinic => "waiting_room",
            Cold => "cold_store",
            Electronics => "showroom",
            Exchange => "concourse",
            Fish => "fish_counter",
            Freight | Nets => "warehouse_bay",
            Garage => "vehicle_bay",
            Kitchen => "kitchen",
            Lab => "laboratory",
            Laundry => "laundry_hall",
            Market => "retail_aisles",
            Mill => "saw_hall",
            Office => "office",
            Print => "print_room",
            Radio => "radio_room",
            Reading => "reading_room",
            Reception => "entry_hall",
            Records => "records",
            Shelter => "shelter",
            Sorting => "sorting_room",
            Stall => "shopfront",
            Store => "storeroom",
            Tapes => "video_library",
        }
    }
}

/// Local coordinates increase towards the street (y) and across the
/// frontage (x). Only the public face of the parcel defines the plan, so
/// moving or turning it in Studio preserves the relationship between rooms.
#[derive(Clone, Copy)]
pub struct Axes {
    pub centre: Vec2,
    pub face: Vec2,
    pub side: Vec2,
    pub half: Vec2,
}

impl Axes {
    pub fn new(bounds: Bounds2D, street: Dir) -> Self {
        let face = vec2(street.dx as f32, street.dz as f32);
        let half = if street.dx == 0 {
            vec2(bounds.w, bounds.d)
        } else {
            vec2(bounds.d, bounds.w)
        } * 0.5;
        Self {
            centre: vec2(bounds.cx, bounds.cz),
            face,
            side: -face.perp(),
            half,
        }
    }
    pub fn uv(self, p: Vec2) -> Vec2 {
        let d = p - self.centre;
        vec2(d.dot(self.side), d.dot(self.face)) / self.half
    }
    pub fn point(self, u: f32, v: f32) -> Vec2 {
        self.centre + self.face * (v * self.half.y) + self.side * (u * self.half.x)
    }
}

impl Floor {
    pub fn activity(self, axes: Axes, p: Vec2) -> Use {
        if self.rear(axes, p) {
            self.back
        } else {
            self.front
        }
    }
    pub fn rear(self, axes: Axes, p: Vec2) -> bool {
        use Plan::*;
        let Vec2 { x: u, y: v } = axes.uv(p);
        match self.plan {
            Island => v < -0.25 && u < 0.27,
            Run => {
                if axes.half.x > axes.half.y {
                    u < -0.24
                } else {
                    v < -0.24
                }
            }
            Dogleg => v < 0.18 && u > -0.10,
            Gallery => v < -0.15,
            Split => u < -0.08 && (v < 0.42 || axes.half.y < 4.6),
            Spine => {
                if axes.half.y >= axes.half.x {
                    v < -0.37
                } else {
                    u > 0.37
                }
            }
            Bays => v < -0.09 && (u > -0.4 || axes.half.x < 5.),
            Offset => v < 0.2 && u < -0.12,
        }
    }

    /// In small shops part of the fit-out itself forms the partition.
    /// Keep the route around a centre island open. Larger premises get
    /// physical rooms with independent openings through the WFC door graph.
    pub fn zone(self, axes: Axes, p: Vec2, count: usize) -> &'static str {
        let enclose = count
            >= match self.plan {
                Plan::Island | Plan::Spine => 22,
                Plan::Bays | Plan::Run => 15,
                Plan::Offset => 12,
                _ => 8,
            };
        if enclose && self.rear(axes, p) {
            self.back.room()
        } else {
            self.front.room()
        }
    }
}

/// Clear rectangle on the model, expressed about its actual pivot. All
/// three axes of the display point come from the fitted surface.
pub fn counter(id: &str) -> Option<glam::Vec3> {
    let (x, z) = match id {
        "type-86" => (0.419, 0.111),
        "shortwave" => (-0.405, 0.026),
        "scope-bench" => (0.461, 0.134),
        "copy-room" | "pigeonholes" => (0.203, 0.153),
        "teller" | "cash-wrap" => (0.398, 0.048),
        "range" => return Some(glam::vec3(-0.002, 0.866, 0.069)),
        "galley" => return Some(glam::vec3(0.341, 0.78, 0.139)),
        "diner-booth" => return Some(glam::vec3(0., 0.771, 0.108)),
        "record-table" => return Some(glam::vec3(0.212, 0.352, 0.)),
        "snack-bar" => (0.287, -0.189),
        "valet" => (0.196, 0.021),
        "breakfast" => (0.22, 0.012),
        "sideboard" => (0.347, 0.02),
        "folding" | "coffee" => (0.441, 0.018),
        "dispatch" | "tools" => (0.27, 0.011),
        "cart" | "aid-trolley" => (0., 0.),
        "centrifuge" => (0.448, 0.064),
        "chemist" => (-0.225, 0.131),
        "fish-ice" => (0.661, 0.069),
        _ => return None,
    };
    Some(glam::vec3(x, 0.78, z))
}

/// A late rack or stool can close the only route round an island. Try
/// dropping that fitting before giving the entire floor over to aisles.
pub fn repair(scene: &crate::model::Scene, b: &mut SolvedBuilding) -> bool {
    if b.occupant.is_none() || b.spec.id == "relay_hall" {
        return false;
    }
    let fixtures = std::mem::take(&mut b.interior_props);
    for i in (0..fixtures.len()).rev() {
        b.interior_props.clone_from(&fixtures);
        if fixtures[i].asset_id == "type-86"
            && fixtures
                .get(i + 1)
                .is_some_and(|p| p.asset_id == "office-chair")
        {
            b.interior_props.remove(i + 1);
        }
        b.interior_props.remove(i);
        if crate::circulation::check(scene, b).blocked.is_empty() {
            return true;
        }
    }
    false
}

/// Joinery and machinery are authored separately from loose furniture.
/// In a refitted building their solids must be in the floor plan *before*
/// the first counter, screen or loot approach is accepted.
pub fn fittings(b: &SolvedBuilding, level: u32) -> Vec<crate::footprint::Rect> {
    if b.stair_plan.is_none() {
        return vec![];
    }
    let Some(o) = b.occupant else { return vec![] };
    let position = |[x, z, w, d, yaw]: [f32; 5]| {
        crate::footprint::Rect::new(
            vec2(b.bounds.x0 + x, b.bounds.z0 + z),
            yaw,
            vec2(w, d) * 0.5,
        )
    };
    let mut fixed: Vec<_> = if o.id.starts_with("highcross_") {
        crate::highcross::floor_kit(o.door_code(), level)
            .map(|(_, r)| r)
            .chain(crate::highcross::plant(b, level))
            .map(position)
            .collect()
    } else {
        crate::blackpine::floor_kit(o.door_code(), level)
            .map(|(_, r)| position(r))
            .collect()
    };
    if let Some(lift) = b.stair_plan.as_ref().and_then(|p| p.lift) {
        fixed.push(lift.shaft)
    }
    fixed
}

pub fn centre(x: i32, z: i32) -> Vec2 {
    (vec2(x as f32, z as f32) + Vec2::splat(0.5)) * CELL_SIZE
}
// Keep the published rotation covered as addresses, storeys, kit dimensions
// and neighbourhoods change. The editor still permits arbitrary sketches.
#[cfg(test)]
#[path = "rooms/tests.rs"]
mod tests;
