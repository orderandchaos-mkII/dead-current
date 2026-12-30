//! Highcross, municipal railway district, winter 1991.
//! North is -Z. The timetable, walking routes, buildings, interior book
//! and skyline are all laid out in metres in the same coordinate space.
use crate::{
    examples::Plan,
    mesh_builder::{Frame, MeshStream},
    model::Scene,
    rooms::Occupant,
    wfc_solver::SolvedScene,
};
use std::f32::consts::{FRAC_PI_2 as EAST, PI as SOUTH};

mod addresses;
pub(crate) use addresses::directory;
mod avenue;
mod blocks;
pub(crate) mod enamel;
mod entries;
mod elevations;
mod rail;
mod roofline;
mod shops;
pub(crate) use shops::mounted;
pub(crate) use avenue::signals;
mod domestic;
mod fittings;
mod furniture;
mod hardware;
mod high_street;
// The final sheet is the architectural stencil mask (see hcPrints::count).
pub(crate) const SHEETS: u8 = 145;
pub(crate) const PRINT_SCALE: f32 = 2048.;
mod instruments;
mod interiors;
mod joinery;
mod kerb;
mod lodgings;
mod massing;
mod streets;
mod transit;
pub(crate) use joinery::floor_kit;
mod care;
mod edges;
mod forecourts;
mod street_life;
pub(crate) use forecourts::collection_points;
mod gates;
mod public;
mod sections;
pub(crate) use sections::hedge_roots;
#[cfg(test)]
mod tests;
mod trade;
use enamel::*;
use hardware::*;
pub(crate) use hardware::print as print_sheet;

// North Steps, Infirmary, Civic Offices, Station, Market, Heat Works.
const PRECINCTS: [Dye; 6] = [HOT_PINK, ACID, RUBINE, ELECTRIC, ACID, RUBINE];
#[cfg(test)]
pub(crate) use interiors::equipment;
pub(crate) use interiors::{palettes, placard, plant};
#[cfg(test)]
pub(crate) use tests::test_sections;

pub const BOUNDS: [f32; 4] = [-416., -420., 416., 420.];
// A raid picks one haunt from each set of five. Use the full length of the city.
// The solver checks the clearance from patrols, nests and player starts.
pub const HAUNTS: [[f32; 2]; 15] = [
    // West. Coach apron, estate walk, rear lane, parcel exchange, return loop.
    [-336., -271.],
    [-193., -327.],
    [-177., -106.],
    [-106., 21.],
    [-138., 231.],
    // Station Avenue. Ambulance run, records, viaduct, freight approach.
    [3., -270.],
    [-7., -90.],
    [-3., 24.],
    [39., 142.], // delivery loop behind the music cafe
    [3., 215.],
    // East. Clinic stores, Factory Street, railway approach, heat siding.
    [199., -286.],
    [167., -170.],
    [170., 38.],
    [165., 178.],
    [363., 294.], // behind the ash trucks
];

// F6 follows the transit service. F7 pairs this face of the building
// with the same threshold on the inside. In particular both civic
// buildings should be approached from the avenue, not the loading bays.
pub const VISITS: [(&str, [f32; 2]); 12] = [
    ("C01", [22., -112.5]),
    ("C03", [-22.5, -100.5]),
    ("A03", [-164.09, -367.856]),
    ("A01", [-160., -283.5]),
    ("B04", [-82.5, -332.]),
    ("B01", [20.5, -288.]),
    ("D03", [-34.366, 4.013]),
    ("D01", [-120.5, 4.]),
    ("D12", [62.653, 34.185]),
    ("E01", [-146., 107.]),
    ("F01", [134., 219.5]),
    ("F17", [373.65, 304.005]),
];

pub const LANDMARKS: &[(&str, &str)] = &[
    ("highcross_C01", "Control Room"),
    ("highcross_D01", "Parcel Exchange"),
    ("highcross_C03", "Public Records"),
    ("highcross_B01", "Outpatients"),
    ("highcross_A01", "Tenants' Union"),
    ("highcross_F01", "District Heat"),
    ("highcross_E01", "Market Hall"),
];

pub fn occupants() -> impl Iterator<Item = &'static Occupant> {
    addresses::BOOK.iter().map(|p| &p.tenant)
}

pub fn make() -> Scene {
    let mut p = Plan(Scene { name: "highcross".into(), seed: 1991, ..Default::default() });
    streets::layout(&mut p);
    addresses::survey(&mut p);
    streets::deployment(&mut p);
    streets::enclosures(&mut p);
    kerb::layout(&mut p);
    // A six-lane street with specific loading, bus and crossing bays.
    // The automatic roadside furniture pass would close these routes.
    for stroke in &mut p.0.strokes {
        stroke.no_auto_wfc = true;
    }
    p.0
}

pub fn build(s: &mut MeshStream, solved: &SolvedScene) {
    blocks::build(s, solved);
    entries::build(s, solved);
    shops::build(s, solved);
    roofline::build(s, solved);
    rail::build(s);
    crate::cordon::railway(s, false);
    crate::compounds::build(s, &solved.terrain, false);
    avenue::build(s);
    interiors::build(s, solved);
    forecourts::build(s);
    sections::build(s);
    gates::build(s);
}

use crate::terrain::TerrainField;
use crate::urban_wfc::UrbanContext;

// Both portals have a twelve metre ramp. Build the mesh and the native
// walking datum from the same two metre samples, down to the diagonal.
fn grade(x: f32, z: f32) -> f32 {
    let throat = ((10. - (x - 142.).abs()) / 4.).clamp(0., 1.);
    let ramp = ((40. - (z - 18.).abs()) / 12.).clamp(0., 1.);
    -2.75 * throat * ramp
}

pub fn foundation() -> TerrainField {
    let macro_grid: Vec<_> =
        (-256..=256).flat_map(|j| (-256..=256).map(move |i| grade((i * 2) as f32, (j * 2) as f32))).collect();
    let len = macro_grid.len();
    TerrainField {
        x0: -512.,
        z0: -512.,
        nx: 513,
        nz: 513,
        step: 2.,
        map_x0: BOUNDS[0],
        map_z0: BOUNDS[1],
        map_x1: BOUNDS[2],
        map_z1: BOUNDS[3],
        macro_grid,
        road_grid: vec![0.10; len],
        micro_grid: vec![0.; len],
        land_mask: vec![1.; len],
        min_elev: -2.75,
        is_flat: false,
        seed: 1991,
        ..Default::default()
    }
}

pub fn ground(s: &mut MeshStream, terrain: &TerrainField) {
    // Keep most of the foundation coarse. Split at both toes of the
    // ramps, so the service floor never pokes through the drain channels.
    let mut xs: Vec<_> = (-47..=47).map(|i| (i * 10) as f32).collect();
    xs.extend([132., 134., 136., 138., 142., 144., 146., 148., 152.]);
    let mut zs: Vec<_> = (-48..=48).map(|i| (i * 10) as f32).collect();
    zs.extend([-22., -18., -16., -14., -12., 42., 44., 46., 48., 52., 54., 56., 58.]);
    xs.sort_by(f32::total_cmp);
    zs.sort_by(f32::total_cmp);
    let pt = |x, z| [x, terrain.height(x, z), z];
    for x in xs.windows(2) {
        for z in zs.windows(2) {
            let [a, b, c, d] = [pt(x[0], z[0]), pt(x[0], z[1]), pt(x[1], z[1]), pt(x[1], z[0])];
            s.quad(a, b, c, d, [0.375, 0.406, 0.398], 116., 0., None);
        }
    }
}

pub fn street_plan(urban: &mut UrbanContext) {
    let walls = std::mem::take(&mut urban.resolved_walls);
    *urban = UrbanContext::default();
    urban.resolved_walls = walls.into_iter().filter(|w| w.kind == "user").collect();
    // Survey against the finished plots, not just the early road centrelines.
    // The stagger clears the coach bays, side gates and projecting podiums.
    #[derive(serde::Deserialize)]
    enum Fitting { Sodium, Mercury, Apron }
    let survey: Vec<(f32, f32, f32, Fitting)> = serde_json::from_str(include_str!(
        "../../../../design/maps/highcross/lighting.json"
    )).expect("Highcross lamp survey");
    urban.street_lamps = survey.into_iter().map(|(x,z,degrees,fitting)| {
        crate::urban_wfc::StreetLamp {
            x, z, angle: degrees.to_radians(),
            warm: matches!(fitting, Fitting::Sodium),
            yard: matches!(fitting, Fitting::Apron),
        }
    }).collect();
}

pub fn podiums() -> Vec<[f32; 10]> {
    blocks::wings().map(|wing| wing.footprint()).collect()
}

pub fn shelter(solved: &SolvedScene) -> Vec<[f32; 5]> {
    blocks::wings()
        .filter_map(|w| w.shelter())
        .chain(rail::roofs())
        .chain(forecourts::shelter())
        .chain(sections::shelter())
        .chain(entries::shelter())
        .chain(roofline::shelter())
        .chain(shops::shelter(solved))
        .chain(gates::shelter())
        .chain([crate::compounds::canopy(false)])
        .collect()
}
