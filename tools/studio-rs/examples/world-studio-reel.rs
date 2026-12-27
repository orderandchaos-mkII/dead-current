//! Offscreen promo capture target. This example compiles the actual Studio panels,
//! editor, solver and GPU viewport together with a fixed-clock recording driver.
#![allow(dead_code)]
#[path = "../src/assets.rs"]
mod assets;
#[path = "../src/audit.rs"]
mod audit;
#[path = "../src/bridges.rs"]
mod bridges;
#[path = "../src/canvas_2d.rs"]
mod canvas_2d;
#[path = "../src/catalogue.rs"]
mod catalogue;
#[path = "../src/circulation.rs"]
mod circulation;
#[path = "../src/connections.rs"]
mod connections;
#[path = "../src/cover.rs"]
mod cover;
#[path = "../src/demo_director.rs"]
mod demo_director;
#[path = "../src/dressing.rs"]
mod dressing;
#[path = "../src/examples.rs"]
mod examples;
#[path = "../src/exchange.rs"]
mod exchange;
#[path = "../src/blackpine/mod.rs"]
mod blackpine;
#[path = "../src/cordon.rs"]
mod cordon;
#[path = "../src/compounds.rs"]
mod compounds;
#[path = "../src/highcross/mod.rs"]
mod highcross;
#[path = "../src/landmarks.rs"]
mod landmarks;
#[path = "../src/streets.rs"]
mod streets;
#[path = "../src/fixtures.rs"]
mod fixtures;
#[path = "../src/footprint.rs"]
mod footprint;
#[path = "../src/game_export.rs"]
mod game_export;
#[path = "../src/gizmo_3d.rs"]
mod gizmo_3d;
#[path = "../src/history.rs"]
mod history;
#[path = "../src/inspect_3d.rs"]
mod inspect_3d;
#[path = "../src/kestrel_gen.rs"]
mod kestrel_gen;
#[path = "../src/mesh_builder.rs"]
mod mesh_builder;
#[path = "../src/model.rs"]
mod model;
#[path = "../src/osm_importer.rs"]
mod osm_importer;
#[path = "../src/raids.rs"]
mod raids;
#[path = "../src/ref_trace.rs"]
mod ref_trace;
#[path = "../src/renderer_3d.rs"]
mod renderer_3d;
#[path = "../src/rooms.rs"]
mod rooms;
#[path = "../src/road_solver.rs"]
mod road_solver;
#[path = "../src/spatial_sdf.rs"]
mod spatial_sdf;
#[path = "../src/stairs.rs"]
mod stairs;
#[path = "../src/terrain.rs"]
mod terrain;
#[path = "../src/trace_vectorizer.rs"]
mod trace_vectorizer;
#[path = "../src/upper.rs"]
mod upper;
#[path = "../src/urban_wfc.rs"]
mod urban_wfc;
#[path = "../src/vista_builder.rs"]
mod vista_builder;
#[path = "../src/wfc_solver.rs"]
mod wfc_solver;
mod app {
    include!("../src/app.rs");
    include!("../../reel/world-studio/record.rs");
}
#[path = "../../reel/world-studio/stage.rs"]
mod stage;

fn main() -> Result<(), Box<dyn std::error::Error>> {
    app::record()
}
