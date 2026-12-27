//! Blackpine Works. The forestry lease, rail plant and requisitioned line, 1991.
//! One survey (metres, north is -Z) feeds the planning desk, Studio and the game.
use crate::{
    examples::Plan,
    highcross::enamel::*,
    mesh_builder::{Frame, MeshStream},
    model::Scene,
    rooms::Occupant,
    terrain::TerrainField,
    urban_wfc::UrbanContext,
    wfc_solver::SolvedScene,
};
use serde::Deserialize;
use std::{
    f32::consts::{FRAC_PI_2 as EAST, PI as SOUTH},
    sync::OnceLock,
};

mod backup;
pub(crate) use backup::feed;
mod cladding;
mod contractors;
mod dorms;
mod fabric;
mod finish;
mod fitout;
mod forest;
mod halls;
mod hot_end;
mod lease;
mod mains;
mod plant;
mod rail;
mod returns;
mod security;
mod stacks;
mod shift;
pub(crate) use shift::breaks;
mod stand;
mod supplies;
mod tenants;
#[cfg(test)]
mod tests;
mod timber;
mod vehicles;
mod yard;
pub(crate) use yard::collection_points;
pub(crate) use dorms::furniture as billet_furniture;
use fabric::*;
pub(crate) use fabric::{rod as stock_rod, print as print_sheet};
pub(crate) use fitout::{cases, floor_kit};
#[cfg(test)]
pub(crate) use fitout::{equipment, plant as station_hulls};
pub use forest::{foundation, ground};
pub(crate) use halls::{plant_sound, Plant};
pub(crate) use lease::shelters as awnings;
pub(crate) use lease::{palettes, placard};
pub(crate) use supplies::supplies;
pub(crate) use tenants::{directory, occupants};
#[cfg(test)]
pub(crate) use tests::test_site;
pub(crate) use yard::trees;

type Point = [f32; 2];
type Colour = [f32; 3];
const SITE: &str = include_str!("../../../../design/maps/blackpine/works.json");

// Sheet rows are [width, [east,north], ...] so that the desktop field book
// can follow a road without a second coordinate system.
struct Road {
    width: f32,
    points: Vec<Point>,
}
impl<'de> Deserialize<'de> for Road {
    fn deserialize<D: serde::Deserializer<'de>>(d: D) -> Result<Self, D::Error> {
        use serde::de::Error;
        let mut row = Vec::<serde_json::Value>::deserialize(d)?.into_iter();
        let width = row
            .next()
            .and_then(|n| n.as_f64())
            .ok_or_else(|| D::Error::custom("missing road width"))? as f32;
        let points = row
            .map(serde_json::from_value)
            .collect::<Result<Vec<_>, _>>()
            .map_err(D::Error::custom)?;
        Ok(Self { width, points })
    }
}

#[derive(Deserialize)]
// The bearing in degrees turns the roof, loading bays and equipment together.
struct Hall(String, String, f32, f32, f32, f32, String, f32);
#[derive(Deserialize)]
pub(crate) struct Works {
    pub bounds: [f32; 4],
    roads: Vec<Road>,
    tracks: Vec<Vec<Point>>,
    wagons: Vec<(f32, f32, i32, String)>,
    halls: Vec<Hall>,
    gates: [[f32; 4]; 2],
    towers: Vec<[f32; 3]>,
    cordon: Vec<Vec<Point>>,
    arrivals: Vec<(f32, f32, f32, String)>,
    exits: [(f32, f32, String); 4],
    crossings: [Point; 6],
    aprons: Vec<[f32; 4]>,
}

pub(crate) fn plan() -> &'static Works {
    static SITE_PLAN: OnceLock<Works> = OnceLock::new();
    SITE_PLAN.get_or_init(|| serde_json::from_str(SITE).expect("Blackpine survey"))
}

pub fn court_names() -> Vec<&'static str> {
    plan().arrivals.iter().map(|a| a.3.as_str()).collect()
}

pub fn survey() -> serde_json::Value {
    let mut raw: serde_json::Value = serde_json::from_str(SITE).unwrap();
    raw.as_object_mut().unwrap().retain(|k, _| {
        matches!(
            k.as_str(),
            "halls" | "tracks" | "wagons" | "aprons" | "towers" | "cordon" | "sections"
        )
    });
    let mut layouts = Vec::new();
    for b in halls::bays() {
        let plan = &plan().halls[b.index];
        let round = |x: f32| (x * 1000.).round() / 1000.;
        let parts = MeshStream::hulls(|s| stations(s, b));
        let plant = parts
            .iter()
            .filter_map(|p| {
                let [x, y, z] = p.base;
                let [w, h, d] = p.size;
                (!p.paving && y < 1.941 && y + h > 0.26).then_some([x, z, w, d, p.yaw].map(round))
            })
            .collect::<Vec<_>>();
        layouts
            .push(serde_json::json!({"sector":plan.0,"eave":b.h,"doors":b.doors(),"plant":plant}));
    }
    raw["layouts"] = layouts.into();
    raw
}

pub const LANDMARKS: &[(&str, &str)] = &[
    ("blackpine_B01", "Furnace Control"),
    ("blackpine_F01", "Sight Assembly"),
    ("blackpine_C01", "Kerr's Toolroom"),
    ("blackpine_A01", "Dispatch Scales"),
    ("blackpine_E01", "Armour Inspection"),
    ("blackpine_D01", "Traffic Office"),
    ("blackpine_H01", "Barracks One"),
];
// Each raid draws one territory per belt. Follow freight movement north
// to south, from the log line and scrap dump down to the proving ground.
pub const HAUNTS: [Point; 15] = [
    [-158., -237.],
    [-199., -64.],
    [-348., 61.], // blind end of the log cradle
    [-165., 149.],
    [-220., 293.],
    [14., -313.],
    [44., -170.],
    [-32., 79.],
    [-95., 206.], // shift change at bonded freight
    [-34., 298.],
    [356., -317.], // settling tanks and scrap tip
    [170., -252.],
    [176., -97.],
    [188., 119.],
    [208., 268.],
];

pub const VISITS: [(&str, Point); 12] = [
    ("A01", [-130., -209.]),
    ("A03", [-247.226, -252.553]),
    ("B01", [95., -125.]),
    ("B07", [142., -124.]),
    ("D01", [49., -90.]),
    ("C04", [-144.119, -58.95]),
    ("C01", [-88., 2.]),
    ("D05", [-219.138, 77.976]),
    ("G01", [-177.138, 323.944]),
    ("E01", [156., 161.]),
    ("H01", [250., 88.]),
    ("F01", [154., 314.]),
];

pub fn make() -> Scene {
    let a = plan();
    let mut p = Plan(Scene {
        name: "blackpine".into(),
        seed: 199103,
        ..Default::default()
    });
    for road in &a.roads {
        p.ground("road_tarmac", road.width, &road.points);
    }
    tenants::add(&mut p);
    for &(x, z, flip, _) in &a.arrivals {
        p.court(x, z, flip)
    }
    p.exits(
        a.exits
            .each_ref()
            .map(|(x, z, name)| ([*x, *z], name.as_str())),
    );
    for [x, z, w, e] in a.gates {
        p.checkpoint(x, z, w, e)
    }
    for run in &a.cordon {
        for pair in run.windows(2) {
            // The repair beside the south checkpoint opens a flank towards
            // Sight Assembly. The adjacent fence still covers a retreat.
            if pair[0] == [208., 332.] && pair[1] == [187., 332.] {
                p.yard_fence(332., [208., 199.5, 190.5, 187.], false);
            } else {
                p.wall("mesh_fence", pair[0], pair[1])
            }
        }
    }
    // The security line crosses both carriageways. Preserve its planned
    // gates and gaps when Studio carves automatic kerb openings.
    for panel in &mut p.0.walls {
        panel.uid.insert_str(0, "wall_")
    }
    p.marks("crossing", &a.crossings);
    p.marks(
        "militia_zone",
        &[
            // Arrival routes from log traffic, scrapyard, personnel and the depot.
            [-205., -337.],
            [173., -355.],
            [-18., -293.],
            [-224., 260.],
            [202., 341.],
            [112., 318.],
            // Watch at the two gates, the radio station and the sidings.
            [100., 32.],
            [161., 287.],
            [248., 102.],
            [-76., 66.],
            // Patrols pass the steel transfer lane, workshops, docks and refit.
            [126., -224.],
            [142., -124.],
            [-171., -97.],
            [-117., 88.],
            [94., 166.],
            [225., 268.],
        ],
    );
    p.marks(
        "horror_zone",
        &[
            [-146., -264.],
            [-236., -163.],
            [121., -253.],
            [163., -131.],
            // The west shop doors and freight junction cross two watch routes.
            [-145., -104.],
            [-184., -9.],
            [-47., 41.],
            [-130., 121.],
            // Openings in the sleeping quarter and proving-ground perimeter.
            [-246., 213.],
            [46., 207.],
            [219., 148.],
            [251., 261.],
            [-377., 81.], [394., -311.], [-235., -104.],
        ],
    );
    yard::street(&mut p);
    for stroke in &mut p.0.strokes {
        stroke.no_auto_wfc = true
    }
    p.0
}

pub fn street_plan(urban: &mut UrbanContext) {
    let walls = std::mem::take(&mut urban.resolved_walls);
    *urban = UrbanContext::default();
    yard::lamps(urban);
    urban.resolved_walls = walls.into_iter().filter(|w| w.kind == "user").collect();
}

pub fn shelter(solved: &SolvedScene) -> Vec<[f32; 5]> {
    plan()
        .halls
        .iter()
        .map(|h| [h.2, h.3, h.4, h.5, -h.7.to_radians()])
        .chain(security::roofs())
        .chain(returns::roofs())
        .chain(lease::shelters(solved))
        .chain([crate::compounds::canopy(true)])
        .collect()
}

fn stations(s: &mut MeshStream, b: halls::Bay) {
    hot_end::build(s, b);
    timber::build(s, b);
    contractors::build(s, b);
    finish::build(s, b);
    supplies::build(s, b);
}
pub fn build(s: &mut MeshStream, solved: &SolvedScene) {
    halls::shells(s);
    for b in halls::bays() {
        stations(s, b)
    }
    hot_end::skyline(s);
    rail::build(s);
    crate::cordon::railway(s, true);
    crate::compounds::build(s, &solved.terrain, true);
    security::cordon(s);
    yard::assemble(s, solved);
    stand::horizon(s, &solved.terrain);
    stand::fence(s, &solved.terrain);
    mains::connect(s);
    returns::build(s);
    fitout::build(s, solved);
    lease::street(s, solved);
}
