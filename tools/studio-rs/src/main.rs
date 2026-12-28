mod app;
mod assets;
mod bridges;
mod stairs;
mod streets;
mod upper;
mod canvas_2d;
mod catalogue;
mod connections;
mod demo_director;
mod dressing;
mod footprint;
mod exchange;
mod fixtures;
mod landmarks;
mod examples;
mod raids;
mod cordon;
mod compounds;
mod highcross;
mod blackpine;
mod rooms;
mod game_export;
mod circulation;
mod cover;
mod audit;
mod gizmo_3d;
mod history;
mod inspect_3d;
mod inventory;
mod kestrel_gen;
mod mesh_builder;
mod model;
mod osm_importer;
mod ref_trace;
mod renderer_3d;
mod road_solver;
mod spatial_sdf;
mod terrain;
mod trace_vectorizer;
mod urban_wfc;
mod vista_builder;
mod wfc_solver;

use eframe::egui;

fn main() -> eframe::Result<()> {
    // Headless self-test / benchmark / 3D Metal screenshot inspection / C++ Game Export modes!
    let args: Vec<String> = std::env::args().collect();
    if let Some(pos) = args.iter().position(|a| a == "--asset-catalogue") {
        let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let out = args.get(pos + 1).map(std::path::PathBuf::from)
            .unwrap_or_else(|| root.join("build/asset-catalogue"));
        if let Err(e) = inventory::export(&root, &out) {
            eprintln!("Asset catalogue export failed: {e}");
            std::process::exit(1);
        }
        return Ok(());
    }
    if let Some(pos) = args.iter().position(|a| a == "--review-world") {
        let root=std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
        let out=args.get(pos+1).filter(|s|!s.starts_with("--")).map(std::path::PathBuf::from)
            .unwrap_or_else(||root.join("build/world-audit/renders"));
        if let Err(e)=examples::review(&root,&out,!args.iter().any(|s|s=="--examples-only")){
            eprintln!("World review failed: {e}");
            std::process::exit(1);
        }
        return Ok(());
    }
    if let Some(pos) = args.iter().position(|a| a == "--audit-world") {
        if let Err(e) = audit::run(&args[pos+1..]) {
            eprintln!("World audit failed: {e}");
            std::process::exit(1);
        }
        return Ok(());
    }
    if let Some(pos)=args.iter().position(|a|matches!(a.as_str(),"--export-raids"|"--export-highcross"|"--export-blackpine")) {
        let root = std::path::PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
        let dir=args.get(pos+1).map(std::path::PathBuf::from).unwrap_or_else(||root.join("build/raids/districts"));
        if let Err(reason)=game_export::export_raids(&root,&dir,&args[pos],args.iter().any(|s|s=="--plot-base")) {
            eprintln!("Raid export failed: {reason}");
            std::process::exit(1);
        }
        return Ok(());
    }
    if let Some(pos) = args.iter().position(|a| a == "--export-game") {
        let root = std::path::PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
        let out_dir = args
            .get(pos + 1)
            .map(std::path::PathBuf::from)
            .unwrap_or_else(|| root.join("build/districts"));
        game_export::export_kestrel2_for_game(&root, &out_dir).expect("Kestrel II game export failed");
        return Ok(());
    }
    if let Some(pos) = args.iter().position(|a| a == "--audit-joins") {
        let root = std::path::PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
        let out_dir = args
            .get(pos + 1)
            .map(std::path::PathBuf::from)
            .unwrap_or_else(|| std::path::PathBuf::from("/tmp/join_audit"));
        inspect_3d::run_audit_features_and_joins(&root, &out_dir).expect("Feature & join microscope audit failed");
        return Ok(());
    }
    if let Some(pos) = args.iter().position(|a| a == "--inspect-demo") {
        let root = std::path::PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
        let out_dir = args
            .get(pos + 1)
            .map(std::path::PathBuf::from)
            .unwrap_or_else(|| std::path::PathBuf::from("/tmp/demo_inspect"));
        inspect_3d::run_inspect_demo(&root, &out_dir).expect("Demo inspect failed");
        return Ok(());
    }
    if let Some(pos) = args.iter().position(|a| a == "--audit-zones") {
        let root = std::path::PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
        let out_dir = args
            .get(pos + 1)
            .map(std::path::PathBuf::from)
            .unwrap_or_else(|| std::path::PathBuf::from("/tmp/zone_audit"));
        inspect_3d::run_audit_12_zones(&root, &out_dir).expect("12-zone audit failed");
        return Ok(());
    }
    if std::env::args().any(|a| a == "--inspect-3d") {
        let root = std::path::PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
        let out_dir = std::path::PathBuf::from("/tmp/kestrel_3d_inspect");
        inspect_3d::run_inspect_3d_suite(&root, &out_dir).expect("3D inspection failed");
        return Ok(());
    }
    if std::env::args().any(|a| a == "--bench-osm") {
        return run_osm_12_suite();
    }
    if std::env::args().any(|a| a == "--test-estates") {
        return run_residential_estates_test();
    }
    if std::env::args().any(|a| a == "--test-ind-comm") {
        return run_industrial_commercial_test();
    }
    if std::env::args().any(|a| a == "--bench") {
        return run_headless_bench();
    }

    let demo_blank = std::env::args().any(|a| a == "--demo-blank");
    let win_size = if demo_blank { [1440.0, 810.0] } else { [1560.0, 960.0] };
    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title("Dead Current — Native Rust Modular 2D/3D World Studio")
            .with_inner_size(win_size)
            .with_min_inner_size([980.0, 640.0]),
        renderer: eframe::Renderer::Wgpu,
        ..Default::default()
    };

    eframe::run_native(
        "Dead Current World Studio",
        options,
        Box::new(move |cc| Ok(Box::new(app::StudioApp::new(cc, demo_blank)))),
    )
}

fn run_residential_estates_test() -> eframe::Result<()> {
    use crate::road_solver::pt_seg_dist;
    use std::path::PathBuf;

    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
    let assets = assets::AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .expect("load asset-pack.bin");

    // Irregular Z2-like residential polygon (~106m × 76m) bordered by roads along north & south!
    let zone_poly: Vec<[f32; 2]> = vec![
        [-52.0, -34.0],
        [44.0, -38.0],
        [54.0, -24.0],
        [52.0, 26.0],
        [34.0, 38.0],
        [-42.0, 36.0],
        [-54.0, 14.0],
    ];

    let make_scene = || {
        let mut sc = model::Scene {
            name: "estate-test".into(),
            ..Default::default()
        };
        sc.strokes.push(model::Stroke {
            uid: "rd_north".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![
                model::Pt2 { x: -72.0, z: -42.0 },
                model::Pt2 { x: 72.0, z: -46.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        sc.strokes.push(model::Stroke {
            uid: "rd_south".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![
                model::Pt2 { x: -72.0, z: 45.0 },
                model::Pt2 { x: 72.0, z: 46.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        sc
    };

    let run_case = |pt: trace_vectorizer::PlotType, seed: u32| {
        let mut sc = make_scene();
        let sol0 = wfc_solver::solve_scene(&sc);
        let mut cfg = trace_vectorizer::ZoneFillConfig::default();
        cfg.plot_type = pt;
        cfg.layout = pt.default_layout();
        let (mn, mx) = pt.default_size_range_scale();
        cfg.min_scale = mn;
        cfg.max_scale = mx;
        cfg.seed = seed;
        let res = trace_vectorizer::populate_painted_zone(&mut sc, &sol0, &zone_poly, &cfg);
        let sol = wfc_solver::solve_scene(&sc);
        (sc, sol, res)
    };

    let (sc_t, sol_t, _rt) = run_case(trace_vectorizer::PlotType::ResidentialTerrace, 11);
    let (sc_s, sol_s, _rs) = run_case(trace_vectorizer::PlotType::ResidentialSemi, 22);
    let (sc_d, sol_d, _rd) = run_case(trace_vectorizer::PlotType::ResidentialSuburban, 33);
    let (sc_g, sol_g, _rg) = run_case(trace_vectorizer::PlotType::GatedCommunity, 44);

    for (name, sc, sol) in [
        ("Terraced Rows", &sc_t, &sol_t),
        ("Semi-Detached", &sc_s, &sol_s),
        ("Detached", &sc_d, &sol_d),
        ("Gated Community", &sc_g, &sol_g),
    ] {
        let n_bldgs = sol.buildings.len();
        let party_edges: usize = sol
            .buildings
            .iter()
            .flat_map(|b| b.edges.iter())
            .filter(|e| e.is_party)
            .count();
        let n_doors: usize = sol
            .buildings
            .iter()
            .flat_map(|b| b.edges.iter())
            .filter(|e| e.has_door)
            .count();
        let n_gates = sc
            .walls
            .iter()
            .filter(|w| w.wall_type.contains("gate") || w.wall_type == "brick_arch_entry")
            .count();
        let n_ext_gates = sc
            .walls
            .iter()
            .filter(|w| w.wall_type == "brick_arch_entry" || w.wall_type == "iron_gate")
            .count();
        let alley_min_w = sc
            .strokes
            .iter()
            .filter(|s| s.uid.starts_with("az_alley_"))
            .filter_map(|s| s.width)
            .fold(f32::INFINITY, f32::min);
        let n_alleys = sc.strokes.iter().filter(|s| s.uid.starts_with("az_alley_")).count();
        let n_parks = sc.strokes.iter().filter(|s| s.uid.starts_with("az_park_")).count();
        let park_props = sol
            .urban
            .auto_props
            .iter()
            .filter(|p| p.kind.starts_with("park_"))
            .count();

        // Check ALL non-gate solid walls (scene.walls + auto_walls) for tight parallel corridors < 2.85m!
        let mut solid_segs: Vec<([f32; 2], [f32; 2], String)> = Vec::new();
        for w in &sc.walls {
            if w.wall_type.contains("gate") || w.wall_type == "brick_arch_entry" {
                continue;
            }
            let pts = road_solver::sample_wall(w, 2.5);
            for win in pts.windows(2) {
                solid_segs.push((win[0], win[1], format!("user:{}", w.wall_type)));
            }
        }
        for aw in &sol.urban.auto_walls {
            if aw.wall_type.contains("gate") || aw.wall_type == "brick_arch_entry" {
                continue;
            }
            solid_segs.push(([aw.ax, aw.az], [aw.bx, aw.bz], format!("auto:{}:{}", aw.kind, aw.wall_type)));
        }
        let mut tight_pairs = 0usize;
        for i in 0..solid_segs.len() {
            let (a0, a1, ref ta) = solid_segs[i];
            let la = (a1[0] - a0[0]).hypot(a1[1] - a0[1]);
            if la < 1.0 {
                continue;
            }
            let da = [(a1[0] - a0[0]) / la, (a1[1] - a0[1]) / la];
            let ma = [0.5 * (a0[0] + a1[0]), 0.5 * (a0[1] + a1[1])];
            for j in (i + 1)..solid_segs.len() {
                let (b0, b1, ref tb) = solid_segs[j];
                let lb = (b1[0] - b0[0]).hypot(b1[1] - b0[1]);
                if lb < 1.0 {
                    continue;
                }
                let db = [(b1[0] - b0[0]) / lb, (b1[1] - b0[1]) / lb];
                let par = (da[0] * db[0] + da[1] * db[1]).abs();
                if par > 0.72 {
                    let d = pt_seg_dist(ma[0], ma[1], b0[0], b0[1], b1[0], b1[1]);
                    // Ignore collinear continuations across a gate opening (lateral offset < 0.35m)
                    let lat = ((ma[0] - b0[0]) * (-db[1]) + (ma[1] - b0[1]) * db[0]).abs();
                    if lat > 0.35 && d < 2.85 {
                        println!("    TIGHT: {} ({:.1},{:.1})->({:.1},{:.1}) vs {} ({:.1},{:.1})->({:.1},{:.1}) d={:.2}m lat={:.2}m",
                            ta, a0[0], a0[1], a1[0], a1[1], tb, b0[0], b0[1], b1[0], b1[1], d, lat);
                        tight_pairs += 1;
                    }
                }
            }
        }

        let verts = mesh_builder::build_scene_mesh(sc, sol, &assets);
        let nans = verts
            .iter()
            .filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite())
            .count();

        let n_mouths = sol
            .road_network
            .join_assets
            .iter()
            .filter(|j| j.kind == road_solver::JoinAssetKind::AlleySidewalkMouth)
            .count();
        let n_hubs = sol
            .road_network
            .join_assets
            .iter()
            .filter(|j| j.kind == road_solver::JoinAssetKind::PathIntersection)
            .count();
        println!(
            "{:<16} | bldgs={:2} | party_edges={:2} | doors={:2} | alleys={:2} (minW={:.1}m) | joins=(mouth={},hub={}) | gates={:2} (ext={:2}) | parks={} (props={:2}) | tight<2.85m={} | tris={} NaNs={}",
            name,
            n_bldgs,
            party_edges,
            n_doors,
            n_alleys,
            alley_min_w,
            n_mouths,
            n_hubs,
            n_gates,
            n_ext_gates,
            n_parks,
            park_props,
            tight_pairs,
            verts.len() / 3,
            nans
        );
        assert!(n_bldgs >= 6, "{} expected >= 6 buildings, got {}", name, n_bldgs);
        assert!(n_alleys >= 3, "{} expected >= 3 wide alleys/paths, got {}", name, n_alleys);
        assert!(alley_min_w >= 3.2, "{} alley width {:.2}m < 3.2m (3x player width)!", name, alley_min_w);
        assert!(n_gates >= 6, "{} expected >= 6 walkable gates, got {}", name, n_gates);
        assert!(n_parks >= 1, "{} expected >= 1 Residents' Common Park!", name);
        assert_eq!(tight_pairs, 0, "{} had {} tight parallel fence corridors < 2.85m!", name, tight_pairs);
        assert_eq!(nans, 0, "{} had NaNs in 3D mesh!", name);
    }

    let output = root.join("build/world-studio/estates_4panel.ppm");
    std::fs::create_dir_all(output.parent().unwrap()).expect("create benchmark directory");
    let out_ppm = output.to_str().expect("benchmark output path");
    dump_cadastral_4panel_ppm(
        out_ppm,
        &zone_poly,
        [(&sc_t, &sol_t), (&sc_s, &sol_s), (&sc_d, &sol_d), (&sc_g, &sol_g)],
    );
    println!("Wrote 4-panel blueprint -> {}", out_ppm);
    Ok(())
}

fn run_industrial_commercial_test() -> eframe::Result<()> {
    use crate::road_solver::{point_in_poly, pt_seg_dist};
    use std::path::PathBuf;

    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
    let assets = assets::AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .expect("load asset-pack.bin");

    let zone_poly: Vec<[f32; 2]> = vec![
        [-52.0, -34.0],
        [44.0, -38.0],
        [54.0, -24.0],
        [52.0, 26.0],
        [34.0, 38.0],
        [-42.0, 36.0],
        [-54.0, 14.0],
    ];
    let compact_poly: Vec<[f32; 2]> = vec![
        [-32.0, -34.0],
        [32.0, -36.0],
        [32.0, 0.0],
        [-32.0, 0.0],
    ];

    let make_scene = || {
        let mut sc = model::Scene {
            name: "ind-comm-test".into(),
            ..Default::default()
        };
        sc.strokes.push(model::Stroke {
            uid: "rd_north".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![
                model::Pt2 { x: -72.0, z: -42.0 },
                model::Pt2 { x: 72.0, z: -46.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        sc.strokes.push(model::Stroke {
            uid: "rd_south".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![
                model::Pt2 { x: -72.0, z: 45.0 },
                model::Pt2 { x: 72.0, z: 46.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        sc
    };

    let run_case = |pt: trace_vectorizer::PlotType, poly: &[[f32; 2]], seed: u32| {
        let mut sc = make_scene();
        let sol0 = wfc_solver::solve_scene(&sc);
        let mut cfg = trace_vectorizer::ZoneFillConfig::default();
        cfg.plot_type = pt;
        cfg.layout = pt.default_layout();
        let (mn, mx) = pt.default_size_range_scale();
        cfg.min_scale = mn;
        cfg.max_scale = mx;
        cfg.seed = seed;
        let res = trace_vectorizer::populate_painted_zone(&mut sc, &sol0, poly, &cfg);
        let sol = wfc_solver::solve_scene(&sc);
        (sc, sol, res)
    };

    let (sc_i, sol_i, _) = run_case(trace_vectorizer::PlotType::Industrial, &zone_poly, 71);
    let (sc_c, sol_c, _) = run_case(trace_vectorizer::PlotType::Commercial, &zone_poly, 82);
    let (sc_f, sol_f, _) = run_case(trace_vectorizer::PlotType::ForecourtTransit, &compact_poly, 93);
    let (sc_p, sol_p, _) = run_case(trace_vectorizer::PlotType::CarPark, &compact_poly, 104);

    for (name, sc, sol, expect_bldgs) in [
        ("Industrial Works", &sc_i, &sol_i, true),
        ("Commercial HiSt", &sc_c, &sol_c, true),
        ("Forecourt Depot", &sc_f, &sol_f, true),
        ("Car Park Access", &sc_p, &sol_p, false),
    ] {
        let n_bldgs = sol.buildings.len();
        let n_service_rds = sc.strokes.iter().filter(|s| !s.closed && s.ground_type == "alley_lane").count();
        let n_ped_alleys = sc.strokes.iter().filter(|s| !s.closed && s.ground_type == "pavement").count();
        let n_junctions = sol.road_network.junctions.len();
        let n_bays = sol.urban.wheel_stops.len();
        let n_gates = sc
            .walls
            .iter()
            .filter(|w| w.wall_type.contains("gate") || w.wall_type == "brick_arch_entry")
            .count();
        let n_storage = sol
            .urban
            .auto_props
            .iter()
            .filter(|p| p.kind.starts_with("yard_"))
            .count();
        let n_grass = sc.strokes.iter().filter(|s| s.ground_type == "grass_garden").count();

        // Verify ZERO dead-end RoadEndCaps sitting inside ANY carpark or concrete_yard!
        let blocking_endcaps = sol
            .road_network
            .end_caps
            .iter()
            .filter(|ec| {
                sol.road_network.closed_zones.iter().any(|cz| {
                    matches!(cz.gt.lot_kind, Some("carpark") | Some("yard"))
                        && cz.pts.len() >= 3
                        && point_in_poly(ec.cx, ec.cz, &cz.pts)
                })
            })
            .count();

        // Check ALL non-gate solid walls for tight parallel corridors < 2.85m
        let mut solid_segs: Vec<([f32; 2], [f32; 2])> = Vec::new();
        for w in &sc.walls {
            if w.wall_type.contains("gate") || w.wall_type == "brick_arch_entry" {
                continue;
            }
            let pts = road_solver::sample_wall(w, 2.5);
            for win in pts.windows(2) {
                solid_segs.push((win[0], win[1]));
            }
        }
        for aw in &sol.urban.auto_walls {
            if aw.wall_type.contains("gate") || aw.wall_type == "brick_arch_entry" {
                continue;
            }
            solid_segs.push(([aw.ax, aw.az], [aw.bx, aw.bz]));
        }
        let mut tight_pairs = 0usize;
        for i in 0..solid_segs.len() {
            let (a0, a1) = solid_segs[i];
            let la = (a1[0] - a0[0]).hypot(a1[1] - a0[1]);
            if la < 1.0 { continue; }
            let da = [(a1[0] - a0[0]) / la, (a1[1] - a0[1]) / la];
            let ma = [0.5 * (a0[0] + a1[0]), 0.5 * (a0[1] + a1[1])];
            for j in (i + 1)..solid_segs.len() {
                let (b0, b1) = solid_segs[j];
                let lb = (b1[0] - b0[0]).hypot(b1[1] - b0[1]);
                if lb < 1.0 { continue; }
                let db = [(b1[0] - b0[0]) / lb, (b1[1] - b0[1]) / lb];
                if (da[0] * db[0] + da[1] * db[1]).abs() > 0.72 {
                    let d = pt_seg_dist(ma[0], ma[1], b0[0], b0[1], b1[0], b1[1]);
                    let lat = ((ma[0] - b0[0]) * (-db[1]) + (ma[1] - b0[1]) * db[0]).abs();
                    if lat > 0.35 && d < 2.85 {
                        tight_pairs += 1;
                    }
                }
            }
        }

        let verts = mesh_builder::build_scene_mesh(sc, sol, &assets);
        let nans = verts
            .iter()
            .filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite())
            .count();

        let n_mouths = sol
            .road_network
            .join_assets
            .iter()
            .filter(|j| j.kind == road_solver::JoinAssetKind::AlleySidewalkMouth)
            .count();
        let n_xovers = sol
            .road_network
            .join_assets
            .iter()
            .filter(|j| j.kind == road_solver::JoinAssetKind::DrivewayCrossover)
            .count();
        let n_hubs = sol
            .road_network
            .join_assets
            .iter()
            .filter(|j| j.kind == road_solver::JoinAssetKind::PathIntersection)
            .count();
        println!(
            "{:<16} | bldgs={:2} | svcRds={:2} pedAlleys={:2} jcs={:2} | joins=(xover={},mouth={},hub={}) | bays={:2} | storage={:2} | gates={:2} | endCapInLot={} | tight<2.85m={} | grass={} | NaNs={}",
            name, n_bldgs, n_service_rds, n_ped_alleys, n_junctions, n_xovers, n_mouths, n_hubs, n_bays, n_storage, n_gates, blocking_endcaps, tight_pairs, n_grass, nans
        );
        if expect_bldgs {
            assert!(n_bldgs >= 1, "{} expected >= 1 building", name);
        }
        assert!(n_service_rds >= 1, "{} expected >= 1 small access road (`alley_lane`)!", name);
        assert!(n_junctions >= 1, "{} expected >= 1 road T-junction into main street!", name);
        assert!(n_bays >= 6, "{} expected >= 6 marked carpark bays, got {}", name, n_bays);
        assert_eq!(blocking_endcaps, 0, "{} had {} dead-end RoadEndCaps blocking carpark/forecourt!", name, blocking_endcaps);
        assert_eq!(tight_pairs, 0, "{} had {} tight parallel corridors < 2.85m!", name, tight_pairs);
        assert_eq!(n_grass, 0, "{} must have 0 residential grass gardens!", name);
        assert_eq!(nans, 0, "{} had NaNs in 3D mesh!", name);
    }

    let output = root.join("build/world-studio/ind_comm_4panel.ppm");
    std::fs::create_dir_all(output.parent().unwrap()).expect("create benchmark directory");
    let out_ppm = output.to_str().expect("benchmark output path");
    dump_cadastral_4panel_ppm(
        out_ppm,
        &zone_poly,
        [(&sc_i, &sol_i), (&sc_c, &sol_c), (&sc_f, &sol_f), (&sc_p, &sol_p)],
    );
    println!("Wrote 4-panel industrial/commercial blueprint -> {}", out_ppm);
    Ok(())
}

fn run_headless_bench() -> eframe::Result<()> {
    use std::path::PathBuf;
    use std::time::Instant;

    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
    let t_a = Instant::now();
    let assets = assets::AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .expect("load asset-pack.bin");
    println!(
        "Loaded {} 3D assets in {:.2} ms",
        assets.items.len(),
        t_a.elapsed().as_secs_f32() * 1000.0
    );
    for rf in ["wherry-quay-ref.bmp", "tower-ramparts-ref.bmp"] {
        let tr = Instant::now();
        let img = ref_trace::load_bmp_as_ref(&root.join("tools/studio-rs/assets/refs").join(rf))
            .expect("load reference trace bmp");
        let lit_px = img.trace_rgba.chunks_exact(4).filter(|p| p[3] > 20).count();
        println!(
            "  Ref Trace {:<22} | {}x{} | edge_px={} | decode+sobel={:.2} ms",
            rf,
            img.width,
            img.height,
            lit_px,
            tr.elapsed().as_secs_f32() * 1000.0
        );
        let tv = Instant::now();
        let mut opts = trace_vectorizer::VectorizeOptions::default();
        opts.width_m = 250.0;
        opts.height_m = 250.0 / (img.width as f32 / img.height.max(1) as f32);
        opts.level_w = 190.0;
        opts.level_h = 170.0;
        opts.leeway_m = 3.8;
        let preview = trace_vectorizer::extract_trace_guides(&img, &opts);
        let p_courts = preview.zones.iter().filter(|z| z.kind == "courtyard" || z.kind == "carpark").count();
        println!(
            "    -> Live Pack ({:.1} ms) | splines={} | plots={} | bldgs={} | courtyards/carparks={} | zones={}",
            preview.compute_ms, preview.roads.len(), preview.plots.len(), preview.buildings.len(), p_courts, preview.zones.len()
        );
        let (vscene, vstats) = trace_vectorizer::materialize_guides_to_scene(&preview, "auto-test", opts.snap_buildings_to_roads);
        let v_solved = wfc_solver::solve_scene(&vscene);
        let v_verts = mesh_builder::build_scene_mesh(&vscene, &v_solved, &assets);
        let v_nans = v_verts.iter().filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite()).count();
        assert_eq!(v_nans, 0, "NaN in vectorized scene from {}", rf);
        println!(
            "    -> 3D Materialize ({:.0}x{:.0}m) | splines={} | plots={} | water={} | parks={} | courts={} | bldgs={} ({} cells) | 3D tris={} | {:.1} ms | NaNs={}",
            vstats.playable_w, vstats.playable_h, vstats.roads, vstats.plots, vstats.water_zones, vstats.park_zones, vstats.courtyard_zones, vstats.buildings, vstats.bldg_cells,
            v_verts.len() / 3, tv.elapsed().as_secs_f32() * 1000.0, v_nans
        );
    }
    let custom_clip = std::path::Path::new("/private/tmp/dead_current_custom_ref.bmp");
    if custom_clip.exists() {
        if let Ok(img) = ref_trace::load_bmp_as_ref(custom_clip) {
            let aspect = img.width as f32 / img.height.max(1) as f32;
            for bscale in [0.65f32, 1.0, 1.55] {
                let mut opts = trace_vectorizer::VectorizeOptions::default();
                opts.level_w = 330.0;
                opts.level_h = 210.0;
                opts.width_m = (opts.level_w * 1.05).max(opts.level_h * aspect * 1.05).round();
                opts.height_m = opts.width_m / aspect;
                opts.building_scale = bscale;
                let preview = trace_vectorizer::extract_trace_guides(&img, &opts);
                let p_courts = preview.zones.iter().filter(|z| z.kind != "water").count();
                let p_water = preview.zones.iter().filter(|z| z.kind == "water").count();
                println!(
                    "  Woodbridge 330x210 (scale {:.2}x) -> ({:.1} ms) | splines={} | plots={} | bldgs={} | yards/parks={} | water={}",
                    bscale, preview.compute_ms,
                    preview.roads.len(), preview.plots.len(), preview.buildings.len(), p_courts, p_water
                );
                if (bscale - 1.0).abs() < 0.01 {
                    dump_preview_ppm("/tmp/rust_woodbridge_preview.ppm", &img, &opts, &preview);
                }
            }
        }
    }

    for fname in ["wherry-quay.json", "tower-ramparts.json", "demo-town.json"] {
        let txt = std::fs::read_to_string(root.join("tools/studio-rs/assets/maps").join(fname))
            .expect("read map preset");
        let scene: model::Scene = serde_json::from_str(&txt).expect("parse scene json");
        let t0 = Instant::now();
        let solved = wfc_solver::solve_scene(&scene);
        let solve_ms = t0.elapsed().as_secs_f32() * 1000.0;
        let t1 = Instant::now();
        let verts = mesh_builder::build_scene_mesh(&scene, &solved, &assets);
        let mesh_ms = t1.elapsed().as_secs_f32() * 1000.0;
        let nans = verts
            .iter()
            .filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite())
            .count();
        assert_eq!(nans, 0, "NaN vertices found in {}", fname);
        let fc_hits = urban_wfc::count_forecourt_wall_crossings(&solved.urban);
        assert_eq!(fc_hits, 0, "Forecourt entrance fence crossings found in {}", fname);
        println!(
            "  {:<20} | bldgs={:<2} | walls={:<3} | bays={:<2} | open_props={:<3} | elev={:.1}..{:.1}m | tris={:<7} | solve={:.2} ms | mesh={:.2} ms | fc_hits={} | NaNs={}",
            fname,
            solved.buildings.len(),
            solved.urban.auto_walls.len() + scene.walls.len(),
            solved.urban.wheel_stops.len(),
            solved.urban.auto_props.iter().filter(|p| p.kind.starts_with("open_") || p.kind == "woodland").count(),
            solved.terrain.min_elev,
            solved.terrain.max_elev,
            verts.len() / 3,
            solve_ms,
            mesh_ms,
            fc_hits,
            nans
        );
    }

    // Verify Manual Smooth-Curve Road Painting + Auto-Zone Residential/Commercial/Industrial Fill + Flood-Block!
    {
        let mut manual = model::Scene::default();
        manual.name = "Manual Auto-Zone Test".into();
        // Paint 4 enclosing wobbly freehand roads -> smooth into clean Cubic Beziers!
        let make_wobbly = |a: [f32; 2], b: [f32; 2]| -> Vec<[f32; 2]> {
            (0..=30)
                .map(|i| {
                    let t = i as f32 / 30.0;
                    let w = (t * 14.0).sin() * 0.55;
                    [a[0] + (b[0] - a[0]) * t + w, a[1] + (b[1] - a[1]) * t + w * 0.6]
                })
                .collect()
        };
        for (ri, (a, b)) in [
            ([-55.0f32, -35.0f32], [55.0f32, -35.0f32]),
            ([55.0, -35.0], [55.0, 35.0]),
            ([55.0, 35.0], [-55.0, 35.0]),
            ([-55.0, 35.0], [-55.0, -35.0]),
        ]
        .iter()
        .enumerate()
        {
            let nodes = canvas_2d::smooth_freehand_to_bezier(&make_wobbly(*a, *b), 1.8, false);
            assert!(nodes.len() >= 2 && nodes.len() <= 8, "Expected clean smoothed Bezier road, got {} nodes", nodes.len());
            manual.strokes.push(model::Stroke {
                uid: format!("mr_{}", ri),
                kind: "bezier".into(),
                closed: false,
                ground_type: "road_tarmac".into(),
                width: Some(8.0),
                points: None,
                nodes: Some(nodes),
                no_auto_wfc: false,
            });
        }
        let solved0 = wfc_solver::solve_scene(&manual);
        // 1. Flood-fill enclosed road block as Commercial / High St!
        let block = trace_vectorizer::flood_block_polygon([0.0, 0.0], &solved0)
            .expect("flood_block_polygon should find enclosed 110x70m road block");
        let mut cfg = trace_vectorizer::ZoneFillConfig::default();
        cfg.plot_type = trace_vectorizer::PlotType::Commercial;
        let r_comm = trace_vectorizer::populate_painted_zone(&mut manual, &solved0, &block, &cfg);
        assert!(r_comm.buildings_added >= 4, "Commercial auto-zone should place >=4 bldgs, got {}", r_comm.buildings_added);

        // 2. Paint an exterior Residential Suburban 100m street strip + Industrial zone (verify realistic ~4-6 houses per 100m!)
        let solved1 = wfc_solver::solve_scene(&manual);
        cfg.plot_type = trace_vectorizer::PlotType::ResidentialSuburban;
        let (rmin, rmax) = cfg.plot_type.default_size_range_scale();
        cfg.min_scale = rmin;
        cfg.max_scale = rmax;
        cfg.seed = 2;
        let r_res = trace_vectorizer::populate_painted_zone(
            &mut manual,
            &solved1,
            &[[-50.0, -76.0], [50.0, -76.0], [50.0, -45.0], [-50.0, -45.0]],
            &cfg,
        );
        assert!(
            r_res.buildings_added >= 3 && r_res.buildings_added <= 7,
            "100m suburban strip should fit 3..7 real-scale detached houses (not dollhouses!), got {}",
            r_res.buildings_added
        );

        let solved2 = wfc_solver::solve_scene(&manual);
        cfg.plot_type = trace_vectorizer::PlotType::Industrial;
        let (imin, imax) = cfg.plot_type.default_size_range_scale();
        cfg.min_scale = imin;
        cfg.max_scale = imax;
        cfg.seed = 3;
        let r_ind = trace_vectorizer::populate_painted_zone(
            &mut manual,
            &solved2,
            &[[66.0, -35.0], [126.0, -35.0], [126.0, 35.0], [66.0, 35.0]],
            &cfg,
        );
        assert!(r_ind.buildings_added >= 2, "Industrial auto-zone should place >=2 bldgs, got {}", r_ind.buildings_added);

        let solved_final = wfc_solver::solve_scene(&manual);
        let verts = mesh_builder::build_scene_mesh(&manual, &solved_final, &assets);
        let nans = verts.iter().filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite()).count();
        assert_eq!(nans, 0, "NaNs in manual Auto-Zone scene");

        // Verify 3-piece endpoint road welding (Road A + Bridge C + Road B -> 1 unified smooth Bezier road!)
        let mut weld_strokes = vec![
            model::Stroke {
                uid: "ra".into(),
                kind: "poly".into(),
                closed: false,
                ground_type: "road_tarmac".into(),
                width: Some(8.0),
                points: Some(vec![model::Pt2 { x: -60.0, z: -20.0 }, model::Pt2 { x: -12.0, z: -4.0 }]),
                nodes: None,
                no_auto_wfc: false,
            },
            model::Stroke {
                uid: "rb".into(),
                kind: "poly".into(),
                closed: false,
                ground_type: "road_tarmac".into(),
                width: Some(8.0),
                points: Some(vec![model::Pt2 { x: 12.0, z: 4.0 }, model::Pt2 { x: 60.0, z: 20.0 }]),
                nodes: None,
                no_auto_wfc: false,
            },
            model::Stroke {
                uid: "rc_bridge".into(),
                kind: "poly".into(),
                closed: false,
                ground_type: "road_tarmac".into(),
                width: Some(8.0),
                points: Some(vec![model::Pt2 { x: -13.5, z: -4.5 }, model::Pt2 { x: 13.5, z: 4.5 }]),
                nodes: None,
                no_auto_wfc: false,
            },
        ];
        let (_, welded_n) = canvas_2d::weld_connected_road_strokes(&mut weld_strokes, "rc_bridge", 1.8);
        assert_eq!(welded_n, 2, "Expected 3-piece road join to combine all 3 segments");
        assert_eq!(weld_strokes.len(), 1, "Expected 1 unified road after combining 3 joined segments");

        // Verify wobbly zone painted near road snaps flush to road sidewalk & simplifies cleanly!
        let mut wobbly_zone = Vec::new();
        for i in 0..24 {
            let ang = (i as f32 / 24.0) * std::f32::consts::TAU;
            let wobble = (i as f32 * 2.7).sin() * 1.4;
            wobbly_zone.push([0.0 + ang.cos() * (26.0 + wobble), -4.0 + ang.sin() * (25.0 + wobble)]);
        }
        let (clean_z, snap_hits) = trace_vectorizer::snap_and_simplify_zone_polygon(&wobbly_zone, &solved0, 8.5);
        assert!(snap_hits > 0, "Zone painted near road should snap onto road boundary");
        assert!(clean_z.len() >= 3 && clean_z.len() <= 14, "Zone shape should simplify cleanly, got {} corners", clean_z.len());

        // Verify figure-8 crossed-over polygon merges cleanly to ONE non-self-intersecting outer boundary!
        let figure8 = [
            [-30.0f32, -20.0f32],
            [0.0, -20.0],
            [30.0, 20.0],
            [0.0, 20.0],
            [-30.0, -20.0],
            [-30.0, 20.0],
            [30.0, -20.0],
            [30.0, 20.0],
        ];
        assert!(trace_vectorizer::poly_has_self_intersection(&figure8));
        let outer = trace_vectorizer::extract_clean_outer_boundary(&figure8);
        assert!(outer.len() >= 4, "Expected clean outer hull polygon");
        assert!(
            !trace_vectorizer::poly_has_self_intersection(&outer),
            "Merged outer boundary must have ZERO self-intersections!"
        );

        // Verify Commercial block has bounded rectangular carpark (NOT whole block) + inner walls between buildings!
        assert!(
            r_comm.walls_added > 0,
            "Expected inner boundary walls between buildings in Commercial zone"
        );
        let cp_count = manual.strokes.iter().filter(|s| s.ground_type == "carpark").count();
        assert!(cp_count >= 1 && cp_count <= 3, "Expected 1..3 bounded carpark lot(s) across Comm+Ind zones (not entire map), got {}", cp_count);

        // Verify live zone boundary re-edit (change Min/Max building size range + inset + regenerate)!
        if let Some(m) = manual.districts[0].zone_meta.as_mut() {
            m.min_scale = 0.55;
            m.max_scale = 0.85;
            m.setback_m = Some(5.5);
        }
        let r_regen = trace_vectorizer::regenerate_district_zone(&mut manual, 0);
        assert!(r_regen.buildings_added >= 4, "Regenerated zone should populate buildings cleanly");

        let solved_regen = wfc_solver::solve_scene(&manual);
        let verts_regen = mesh_builder::build_scene_mesh(&manual, &solved_regen, &assets);
        let nans_regen = verts_regen
            .iter()
            .filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite())
            .count();
        assert_eq!(nans_regen, 0, "NaNs after live zone regeneration");

        println!(
            "  Manual Auto-Zone     | comm={} (regen={}, walls={}) | res={} | ind={} | carparks={} (bays={}) | fig8_outer={} pts | 3-road-weld=1 | tris={} | NaNs={}",
            r_comm.buildings_added,
            r_regen.buildings_added,
            r_regen.walls_added,
            r_res.buildings_added,
            r_ind.buildings_added,
            cp_count,
            solved_regen.urban.wheel_stops.len(),
            outer.len(),
            verts_regen.len() / 3,
            nans_regen
        );
    }

    // Verify Exact Cadastral Property-Lot Boundaries (1, 2, 3 road-facing, and 3 road-facing + 1 opposite-side house!)
    {
        let zone_poly = [[-42.0f32, -28.0f32], [42.0, -28.0], [42.0, 28.0], [-42.0, 28.0]];
        let zone_area = 84.0f32 * 56.0f32;
        let make_street_scene = || -> model::Scene {
            let mut s = model::Scene::default();
            s.name = "Cadastral Test".into();
            s.strokes.push(model::Stroke {
                uid: "north_road".into(),
                kind: "poly".into(),
                closed: false,
                ground_type: "road_tarmac".into(),
                width: Some(8.0),
                points: Some(vec![model::Pt2 { x: -70.0, z: -34.5 }, model::Pt2 { x: 70.0, z: -34.5 }]),
                nodes: None,
                no_auto_wfc: false,
            });
            s
        };
        let mut base_cfg = trace_vectorizer::ZoneFillConfig::default();
        base_cfg.plot_type = trace_vectorizer::PlotType::ResidentialSuburban;
        base_cfg.layout = trace_vectorizer::PlotLayout::SetBack;
        let (rmin, rmax) = base_cfg.plot_type.default_size_range_scale();
        base_cfg.min_scale = rmin;
        base_cfg.max_scale = rmax;

        // Case 1: Single house -> owns ENTIRE zone boundary (~100%)
        let mut s1 = make_street_scene();
        let sol1_0 = wfc_solver::solve_scene(&s1);
        let mut c1 = base_cfg.clone();
        c1.target_count = 1;
        c1.seed = 11;
        let r1 = trace_vectorizer::populate_painted_zone(&mut s1, &sol1_0, &zone_poly, &c1);
        assert_eq!(r1.lot_areas.len(), 1, "Case 1 expected 1 cadastral lot");
        assert!(
            r1.lot_areas[0] >= zone_area * 0.95,
            "Case 1 single house should own entire zone ({:.0} m²), got {:.0} m²",
            zone_area,
            r1.lot_areas[0]
        );
        let sol1 = wfc_solver::solve_scene(&s1);

        // Case 2: Two houses -> cleanly divided into 2 balanced lots + dividing fence
        let mut s2 = make_street_scene();
        let sol2_0 = wfc_solver::solve_scene(&s2);
        let mut c2 = base_cfg.clone();
        c2.target_count = 2;
        c2.seed = 22;
        let r2 = trace_vectorizer::populate_painted_zone(&mut s2, &sol2_0, &zone_poly, &c2);
        assert_eq!(r2.lot_areas.len(), 2, "Case 2 expected 2 cadastral lots");
        assert!(r2.walls_added >= 1, "Case 2 expected shared dividing fence");
        for &a in &r2.lot_areas {
            let pct = a / zone_area;
            assert!(pct >= 0.32 && pct <= 0.68, "Case 2 expected balanced halves, got {:.1}%", pct * 100.0);
        }
        let sol2 = wfc_solver::solve_scene(&s2);

        // Case 3: Three road-facing houses -> 3 full-depth strip lots extending straight to the back edge!
        let mut s3 = make_street_scene();
        let sol3_0 = wfc_solver::solve_scene(&s3);
        let mut c3 = base_cfg.clone();
        c3.target_count = 3;
        c3.seed = 33;
        let r3 = trace_vectorizer::populate_painted_zone(&mut s3, &sol3_0, &zone_poly, &c3);
        assert_eq!(r3.lot_areas.len(), 3, "Case 3 expected 3 cadastral lots");
        assert!(r3.walls_added >= 2, "Case 3 expected >=2 side dividing fences");
        let lot_strokes_3: Vec<_> = s3.strokes.iter().filter(|st| st.uid.starts_with("az_lot_")).collect();
        assert_eq!(lot_strokes_3.len(), 3);
        for st in &lot_strokes_3 {
            let max_z = st.points.as_ref().unwrap().iter().map(|p| p.z).fold(f32::NEG_INFINITY, f32::max);
            assert!(max_z >= 26.5, "Case 3 front house lot must extend all the way to back edge (z=28), got {:.1}", max_z);
        }
        let sol3 = wfc_solver::solve_scene(&s3);

        // Case 4: Three road-facing houses + 1 house on opposite/back side -> back house gets ~1/2 the zone + back alley/footpath!
        let mut s4 = make_street_scene();
        let sol4_0 = wfc_solver::solve_scene(&s4);
        let mut c4 = base_cfg.clone();
        c4.target_count = 4;
        c4.seed = 44;
        let r4 = trace_vectorizer::populate_painted_zone(&mut s4, &sol4_0, &zone_poly, &c4);
        assert_eq!(r4.lot_areas.len(), 4, "Case 4 expected 4 cadastral lots");
        let max_lot_pct = r4.lot_areas.iter().copied().fold(0.0f32, f32::max) / zone_area;
        assert!(
            max_lot_pct >= 0.40 && max_lot_pct <= 0.56,
            "Case 4 single opposite-side house should own ~1/2 of the zone (40-56%), got {:.1}% (areas={:?})",
            max_lot_pct * 100.0,
            r4.lot_areas
        );
        assert!(r4.paths_added >= 1, "Case 4 expected back alley / footpath between front row and back house");
        assert!(r4.walls_added >= 4, "Case 4 expected dividing fences & alley walls");
        let sol4 = wfc_solver::solve_scene(&s4);
        let v4 = mesh_builder::build_scene_mesh(&s4, &sol4, &assets);
        let nans4 = v4.iter().filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite()).count();
        assert_eq!(nans4, 0, "NaNs in Case 4 cadastral mesh");

        dump_cadastral_4panel_ppm(
            "/tmp/cadastral_4cases.ppm",
            &zone_poly,
            [(&s1, &sol1), (&s2, &sol2), (&s3, &sol3), (&s4, &sol4)],
        );

        // Verify Commercial (1-shop & 3+1 block -> carparks + service yards, ZERO grass gardens!)
        // and Industrial (1-unit & 3+1 estate -> heavy outdoor storage compounds + compact staff carpark, ZERO grass gardens!)
        let run_zone_case = |pt: trace_vectorizer::PlotType, tc: usize, seed: u32| -> (model::Scene, wfc_solver::SolvedScene, trace_vectorizer::ZoneFillResult) {
            let mut sc = make_street_scene();
            let sol0 = wfc_solver::solve_scene(&sc);
            let mut cfg = trace_vectorizer::ZoneFillConfig::default();
            cfg.plot_type = pt;
            cfg.layout = pt.default_layout();
            let (mn, mx) = pt.default_size_range_scale();
            cfg.min_scale = mn;
            cfg.max_scale = mx;
            cfg.target_count = tc;
            cfg.seed = seed;
            let res = trace_vectorizer::populate_painted_zone(&mut sc, &sol0, &zone_poly, &cfg);
            let sol = wfc_solver::solve_scene(&sc);
            (sc, sol, res)
        };

        let (sc_c1, sol_c1, r_c1) = run_zone_case(trace_vectorizer::PlotType::Commercial, 1, 51);
        let (sc_c4, sol_c4, r_c4) = run_zone_case(trace_vectorizer::PlotType::Commercial, 4, 54);
        let (sc_i1, sol_i1, _r_i1) = run_zone_case(trace_vectorizer::PlotType::Industrial, 1, 61);
        let (sc_i4, sol_i4, r_i4) = run_zone_case(trace_vectorizer::PlotType::Industrial, 4, 64);

        for (tag, sc, sol) in [
            ("Comm-1", &sc_c1, &sol_c1),
            ("Comm-3+1", &sc_c4, &sol_c4),
            ("Ind-1", &sc_i1, &sol_i1),
            ("Ind-3+1", &sc_i4, &sol_i4),
        ] {
            let grass_n = sc.strokes.iter().filter(|st| st.ground_type == "grass_garden").count();
            assert_eq!(grass_n, 0, "{} must have ZERO residential grass gardens!", tag);
            let yard_n = sc.strokes.iter().filter(|st| st.ground_type == "concrete_yard").count();
            assert!(yard_n >= 1, "{} expected >= 1 concrete yard, got {}", tag, yard_n);
            let cp_n = sc.strokes.iter().filter(|st| st.ground_type == "carpark").count();
            assert!(cp_n >= 1, "{} expected >= 1 bounded carpark, got {}", tag, cp_n);
            let v = mesh_builder::build_scene_mesh(sc, sol, &assets);
            let nans = v.iter().filter(|vx| !vx.pos[0].is_finite() || !vx.pos[1].is_finite() || !vx.pos[2].is_finite()).count();
            assert_eq!(nans, 0, "NaNs in {} mesh", tag);
        }
        let comm_storage_props = sol_c4.urban.auto_props.iter().filter(|p| p.kind == "yard_comm").count();
        let ind_storage_props = sol_i4
            .urban
            .auto_props
            .iter()
            .filter(|p| matches!(p.kind, "yard_lumber" | "yard_bricks" | "yard_steel" | "yard_freight" | "yard_plant"))
            .count();
        assert!(comm_storage_props >= 3, "Expected commercial delivery yard props, got {}", comm_storage_props);
        assert!(ind_storage_props >= 6, "Expected industrial outdoor storage props (lumber/brick/steel/containers/plant), got {}", ind_storage_props);
        let ind_i1_bays = sol_i1.urban.wheel_stops.len();
        let comm_c1_bays = sol_c1.urban.wheel_stops.len();
        assert!(comm_c1_bays >= 6, "Commercial-1 carpark should have >=6 marked bays, got {}", comm_c1_bays);
        assert!(ind_i1_bays >= 4, "Industrial-1 staff carpark should have >=4 marked bays, got {}", ind_i1_bays);

        dump_cadastral_4panel_ppm(
            "/tmp/cadastral_comm_ind.ppm",
            &zone_poly,
            [(&sc_c1, &sol_c1), (&sc_c4, &sol_c4), (&sc_i1, &sol_i1), (&sc_i4, &sol_i4)],
        );

        println!(
            "  Cadastral Lots       | 1-house={:.0}% | 2-house=({:.0}%/{:.0}%,w={}) | 3-front=({:.0}%/{:.0}%/{:.0}%,w={}) | 3+1-back=max {:.0}% (paths={},w={},tris={},NaNs={})",
            r1.lot_areas[0] / zone_area * 100.0,
            r2.lot_areas[0] / zone_area * 100.0,
            r2.lot_areas[1] / zone_area * 100.0,
            r2.walls_added,
            r3.lot_areas[0] / zone_area * 100.0,
            r3.lot_areas[1] / zone_area * 100.0,
            r3.lot_areas[2] / zone_area * 100.0,
            r3.walls_added,
            max_lot_pct * 100.0,
            r4.paths_added,
            r4.walls_added,
            v4.len() / 3,
            nans4
        );
        println!(
            "  Comm / Ind Yards     | comm-1=(bays={},w={}) | comm-3+1=(lots={},bays={},yard_props={},paths={}) | ind-1=(bays={},storage={}) | ind-3+1=(lots={},bays={},storage={},paths={})",
            comm_c1_bays,
            r_c1.walls_added,
            r_c4.lot_areas.len(),
            sol_c4.urban.wheel_stops.len(),
            comm_storage_props,
            r_c4.paths_added,
            ind_i1_bays,
            sol_i1.urban.auto_props.iter().filter(|p| p.kind.starts_with("yard_")).count(),
            r_i4.lot_areas.len(),
            sol_i4.urban.wheel_stops.len(),
            ind_storage_props,
            r_i4.paths_added
        );
    }

    // Generate, Persist, Stress-Test & Audit KESTREL REDESIGNED (80s Retro-Cyberpunk Extraction Map)!
    {
        let t_k = Instant::now();
        let kestrel = kestrel_gen::build_kestrel_redesigned();
        let k_path = root.join("build/world-studio/bench-kestrel.json");
        std::fs::create_dir_all(k_path.parent().unwrap()).expect("create benchmark directory");
        let k_json = serde_json::to_string_pretty(&kestrel).expect("serialize kestrel.json");
        std::fs::write(&k_path, &k_json).expect("write kestrel.json");
        // Verify 100% lossless JSON round-trip!
        let k_reload: model::Scene = serde_json::from_str(&k_json).expect("reload kestrel.json");
        assert_eq!(k_reload.cells.len(), kestrel.cells.len(), "Kestrel JSON round-trip cells mismatch");
        assert_eq!(k_reload.districts.len(), kestrel.districts.len(), "Kestrel JSON round-trip districts mismatch");

        let k_solved = wfc_solver::solve_scene(&k_reload);
        let k_verts = mesh_builder::build_scene_mesh(&k_reload, &k_solved, &assets);
        let k_nans = k_verts
            .iter()
            .filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite())
            .count();
        let audit = kestrel_gen::audit_scene_integrity(&k_reload, &k_solved);

        let n_furn: usize = k_solved.buildings.iter().map(|b| b.interior_props.iter().filter(|p| !p.is_loot).count()).sum();
        let n_t1: usize = k_solved.buildings.iter().map(|b| b.interior_props.iter().filter(|p| p.is_loot && p.loot_tier == 1).count()).sum();
        let n_t2: usize = k_solved.buildings.iter().map(|b| b.interior_props.iter().filter(|p| p.is_loot && p.loot_tier == 2).count()).sum();
        let n_t3: usize = k_solved.buildings.iter().map(|b| b.interior_props.iter().filter(|p| p.is_loot && p.loot_tier == 3).count()).sum();
        let n_ext_loot = k_reload.props.iter().filter(|p| p.source == "container").count();

        println!(
            "  KESTREL REDESIGNED   | bldgs={} | furn={} | loot={}(T1:{} T2:{} T3:{} Ext:{}) | spawns={}(min_sep={:.0}m) | ex={} | bays={} | yards={} | walls={} | routes={} | elev={:.1}..{:.1}m | tris={} | {:.1}ms | NaNs={}",
            audit.buildings,
            n_furn,
            n_t1 + n_t2 + n_t3 + n_ext_loot,
            n_t1,
            n_t2,
            n_t3,
            n_ext_loot,
            audit.player_spawns,
            audit.min_spawn_sep_m,
            audit.extracts,
            audit.carpark_bays,
            audit.yard_storage_props,
            audit.walls_total,
            k_solved.raider_routes.len(),
            k_solved.terrain.min_elev,
            k_solved.terrain.max_elev,
            k_verts.len() / 3,
            t_k.elapsed().as_secs_f32() * 1000.0,
            k_nans
        );
        for rt in &k_solved.raider_routes {
            println!(
                "    Raider Route: {:<36} | dist={:5.0}m | mil={} | min_horror={:4.1}m | stops={}",
                rt.name,
                rt.total_dist_m,
                rt.militia_contacts,
                rt.min_horror_dist_m,
                rt.stops.join(" -> ")
            );
        }
        println!(
            "    Audit: overlaps={} | wet_bldgs={} | fc_hits={} | fc_crossovers={} | bowties={} | door_blocks={} | bad_spawns={} | total_issues={}",
            audit.bldg_overlaps,
            audit.bldg_in_water,
            audit.fc_wall_crossings,
            k_solved.urban.forecourt_crossovers.len(),
            audit.bowtie_districts,
            audit.interior_door_blocks,
            audit.bad_spawns,
            audit.issues.len()
        );
        for iss in &audit.issues {
            println!("      [ISSUE] {}", iss);
        }

        // Stress-test Undo/Redo + Live District Regeneration on Kestrel!
        let mut stress_scene = k_reload.clone();
        let mut hist = history::CommandHistory::new(&stress_scene, "Init Kestrel");
        let b_before = stress_scene.cells.len();
        let _r_live = trace_vectorizer::regenerate_district_zone(&mut stress_scene, 0);
        hist.commit(&stress_scene, "Regenerate K1A", "🏙");
        let undone = hist.undo().expect("History undo should succeed");
        assert_eq!(undone.cells.len(), b_before, "Undo must restore exact cell count");
        let _redone = hist.redo().expect("History redo should succeed");

        assert_eq!(k_nans, 0, "NaNs in Kestrel 3D mesh!");
        assert!(n_furn >= 80, "Expected rich 3D interior furnishing across Kestrel, got {}", n_furn);
        assert!(n_t1 + n_t2 + n_t3 + n_ext_loot >= 60, "Expected at least 60 loot sites on Kestrel");
        assert!(k_solved.raider_routes.len() >= 4, "Expected >= 4 AI Raider routes on Kestrel");

        dump_kestrel_inspection_plates("/tmp/kestrel_masterplan.ppm", "/tmp/kestrel_quadrants.ppm", &k_reload, &k_solved);
    }
    Ok(())
}

fn dump_kestrel_inspection_plates(
    master_path: &str,
    quad_path: &str,
    scene: &model::Scene,
    solved: &wfc_solver::SolvedScene,
) {
    let render_region = |buf: &mut [u8], bw: usize, ox: usize, oy: usize, pw: usize, ph: usize, wx0: f32, wx1: f32, wz0: f32, wz1: f32, detail_interiors: bool| {
        let set_px = |buf: &mut [u8], x: i32, y: i32, col: [u8; 3]| {
            if x >= ox as i32 && y >= oy as i32 && x < (ox + pw) as i32 && y < (oy + ph) as i32 {
                let i = (y as usize * bw + x as usize) * 3;
                buf[i] = col[0];
                buf[i + 1] = col[1];
                buf[i + 2] = col[2];
            }
        };
        let w2p = |wx: f32, wz: f32| -> (i32, i32) {
            let sx = ox as f32 + ((wx - wx0) / (wx1 - wx0)) * pw as f32;
            let sy = oy as f32 + ((wz - wz0) / (wz1 - wz0)) * ph as f32;
            (sx.round() as i32, sy.round() as i32)
        };
        let draw_seg = |buf: &mut [u8], a: [f32; 2], b: [f32; 2], col: [u8; 3], rad: i32| {
            let (x0, y0) = w2p(a[0], a[1]);
            let (x1, y1) = w2p(b[0], b[1]);
            let steps = (x1 - x0).abs().max((y1 - y0).abs()).max(1);
            for s in 0..=steps {
                let t = s as f32 / steps as f32;
                let px = (x0 as f32 + (x1 - x0) as f32 * t).round() as i32;
                let py = (y0 as f32 + (y1 - y0) as f32 * t).round() as i32;
                for dy in -rad..=rad {
                    for dx in -rad..=rad {
                        if dx * dx + dy * dy <= rad * rad {
                            set_px(buf, px + dx, py + dy, col);
                        }
                    }
                }
            }
        };
        let fill_poly = |buf: &mut [u8], pts: &[[f32; 2]], col: [u8; 3]| {
            if pts.len() < 3 {
                return;
            }
            let (mut x0, mut y0, mut x1, mut y1) = (pw as i32, ph as i32, 0i32, 0i32);
            for p in pts {
                let (px, py) = w2p(p[0], p[1]);
                x0 = x0.min(px - ox as i32);
                x1 = x1.max(px - ox as i32);
                y0 = y0.min(py - oy as i32);
                y1 = y1.max(py - oy as i32);
            }
            for ly in y0.max(0)..=y1.min(ph as i32 - 1) {
                let wz = wz0 + (ly as f32 / ph as f32) * (wz1 - wz0);
                for lx in x0.max(0)..=x1.min(pw as i32 - 1) {
                    let wx = wx0 + (lx as f32 / pw as f32) * (wx1 - wx0);
                    if road_solver::point_in_poly(wx, wz, pts) {
                        set_px(buf, ox as i32 + lx, oy as i32 + ly, col);
                    }
                }
            }
        };
        let ppm_scale = pw as f32 / (wx1 - wx0);

        // 1. Closed ground zones (water, gardens, carparks, concrete yards, plazas, docks)
        for cz in &solved.road_network.closed_zones {
            let col = if cz.gt.water {
                [24u8, 62, 92]
            } else {
                match cz.gt.id {
                    "carpark" => [44, 52, 74],
                    "concrete_yard" => [82, 88, 98],
                    "common_plaza" => [124, 114, 98],
                    "dock_apron" => [58, 108, 120],
                    _ => [42, 84, 58],
                }
            };
            fill_poly(buf, &cz.pts, col);
        }
        // 2. Open water canals
        for os in &solved.road_network.other_open {
            let col = if os.gt.water { [24u8, 62, 92] } else { [88, 76, 62] };
            let rad = ((os.half_w * ppm_scale).round() as i32).max(2);
            for i in 1..os.pts.len() {
                draw_seg(buf, os.pts[i - 1], os.pts[i], col, rad);
            }
        }
        // 3. Roads & Bridges (drawn cleanly ON TOP of canal water!)
        for r in &solved.road_network.roads {
            let col = if r.is_pavement_band {
                [168u8, 166, 156]
            } else if r.is_tarmac {
                [46, 52, 66]
            } else {
                [64, 68, 78]
            };
            let rad = ((r.half_w * ppm_scale).round() as i32).max(2);
            for i in 1..r.pts.len() {
                draw_seg(buf, r.pts[i - 1], r.pts[i], col, rad);
            }
        }
        // 4. Carpark bay markings
        for bl in &solved.urban.bay_lines {
            draw_seg(buf, [bl.ax, bl.az], [bl.bx, bl.bz], [202, 212, 226], 0);
        }
        // 5. Outdoor storage & woodland props
        for ap in &solved.urban.auto_props {
            let col = match ap.kind {
                "yard_lumber" => [212u8, 152, 72],
                "yard_bricks" => [212, 104, 78],
                "yard_steel" => [88, 206, 232],
                "yard_freight" | "yard_dock" => [68, 198, 165],
                "yard_plant" => [235, 190, 74],
                "yard_comm" => [128, 224, 160],
                "carpark_car" | "street_car" | "bridge_vehicle" => [222, 198, 178],
                _ => [66, 146, 86],
            };
            let (px, py) = w2p(ap.x, ap.z);
            let r = ((ap.bounds[0].max(ap.bounds[2]) * 0.45 * ppm_scale).round() as i32).clamp(2, 8);
            for dy in -r..=r {
                for dx in -r..=r {
                    if dx * dx + dy * dy <= r * r {
                        set_px(buf, px + dx, py + dy, col);
                    }
                }
            }
        }
        // 6. Auto-walls & user walls
        for aw in &solved.urban.auto_walls {
            let col = if aw.wall_type == "privet_hedge" {
                [95, 210, 120]
            } else if aw.wall_type == "palisade_fence" || aw.wall_type == "precast_wall" {
                [140, 175, 205]
            } else {
                [188, 142, 104]
            };
            draw_seg(buf, [aw.ax, aw.az], [aw.bx, aw.bz], col, 0);
        }
        for w in &scene.walls {
            if let Some(pts) = &w.points {
                for i in 1..pts.len() {
                    draw_seg(buf, [pts[i - 1].x, pts[i - 1].z], [pts[i].x, pts[i].z], [250, 138, 66], 1);
                }
            }
        }
        // 7. Buildings (with full interior aisles, furniture & Tier 1/2/3 loot in close-up mode!)
        for b in &solved.buildings {
            let bc = b.spec.color;
            let fill_c = if detail_interiors {
                [(bc[0] as u16 / 2) as u8, (bc[1] as u16 / 2) as u8, (bc[2] as u16 / 2) as u8]
            } else {
                bc
            };
            for c in &b.cells {
                let x0 = c.gx as f32 * 3.0;
                let z0 = c.gz as f32 * 3.0;
                let quad = [
                    wfc_solver::local_to_world_xf(&b.xform, x0, z0),
                    wfc_solver::local_to_world_xf(&b.xform, x0 + 3.0, z0),
                    wfc_solver::local_to_world_xf(&b.xform, x0 + 3.0, z0 + 3.0),
                    wfc_solver::local_to_world_xf(&b.xform, x0, z0 + 3.0),
                ];
                fill_poly(buf, &quad, fill_c);
            }
            if let Some(fc) = &b.forecourt {
                let cs = fc.theta.cos();
                let sn = fc.theta.sin();
                let hw = fc.cw * 0.5;
                let hd = fc.cd * 0.5;
                let mut fquad = [[0.0f32; 2]; 4];
                for (k, (lx, lz)) in [(-hw, -hd), (hw, -hd), (hw, hd), (-hw, hd)].iter().enumerate() {
                    let wx = fc.cx + lx * cs + lz * sn;
                    let wz = fc.cz - lx * sn + lz * cs;
                    fquad[k] = wfc_solver::local_to_world_xf(&b.xform, wx, wz);
                }
                fill_poly(buf, &fquad, [118, 92, 54]);
                for k in 0..4 {
                    draw_seg(buf, fquad[k], fquad[(k + 1) % 4], [240, 175, 85], 1);
                }
            }
            for e in &b.edges {
                let hx = if e.dir.dx == 0 { 1.5 } else { 0.0 };
                let hz = if e.dir.dz == 0 { 1.5 } else { 0.0 };
                let p0 = wfc_solver::local_to_world_xf(&b.xform, e.wx - hx, e.wz - hz);
                let p1 = wfc_solver::local_to_world_xf(&b.xform, e.wx + hx, e.wz + hz);
                let ec = if e.has_door { [72, 245, 168] } else { [228, 224, 214] };
                draw_seg(buf, p0, p1, ec, if e.has_door { 1 } else { 0 });
            }
            if detail_interiors {
                for &(a, c) in &b.aisle_segments {
                    draw_seg(buf, a, c, [66, 238, 178], 1);
                }
                for ip in &b.interior_props {
                    let (px, py) = w2p(ip.wx, ip.wz);
                    let col = if ip.is_loot {
                        match ip.loot_tier {
                            1 => [255, 216, 56],
                            2 => [84, 212, 255],
                            _ => [132, 228, 152],
                        }
                    } else {
                        [165, 198, 228]
                    };
                    let r = if ip.is_loot { 3 } else { 2 };
                    for dy in -r..=r {
                        for dx in -r..=r {
                            if dx * dx + dy * dy <= r * r {
                                set_px(buf, px + dx, py + dy, col);
                            }
                        }
                    }
                }
            }
        }
        // 8. AI Raider Routes (Masterplan only so Quadrant view stays razor-clear for architecture!)
        if !detail_interiors {
            for rt in &solved.raider_routes {
                for i in 1..rt.waypoints.len() {
                    draw_seg(buf, rt.waypoints[i - 1], rt.waypoints[i], rt.color, 2);
                }
            }
        }
        // 9. Raid Markers (Spawns=Mint, Extracts=Cyan, Militia=Orange, Horrors=Crimson, Roadblocks=Amber)
        for m in &scene.markers {
            let col = catalogue::marker_color(&m.kind);
            let (px, py) = w2p(m.x, m.z);
            let r = if m.kind == "extract" || m.kind == "player_spawn" { 5 } else { 4 };
            for dy in -r..=r {
                for dx in -r..=r {
                    if dx * dx + dy * dy <= r * r {
                        set_px(buf, px + dx, py + dy, col);
                    }
                }
            }
        }
    };

    // Plate 1: Full-Map Tactical Master Plan (1480 x 1040)
    let (mw, mh) = (1480usize, 1040usize);
    let mut mbuf = vec![16u8; mw * mh * 3];
    render_region(&mut mbuf, mw, 0, 0, mw, mh, -144.0, 144.0, -104.0, 104.0, false);
    let mut mout = format!("P6\n{} {}\n255\n", mw, mh).into_bytes();
    mout.extend_from_slice(&mbuf);
    let _ = std::fs::write(master_path, mout);

    // Plate 2: 4-Quadrant 2x Pro Level-Designer Close-Up (NW, NE, SW, SE with full Interiors & Loot!)
    let (qw, qh) = (740usize, 540usize);
    let (bw, bh) = (qw * 2, qh * 2);
    let mut qbuf = vec![16u8; bw * bh * 3];
    render_region(&mut qbuf, bw, 0, 0, qw, qh, -138.0, 14.0, -90.0, 16.0, true);      // NW: Ice Docks, Relay 09, Spindle
    render_region(&mut qbuf, bw, qw, 0, qw, qh, -6.0, 140.0, -90.0, 16.0, true);      // NE: Estuary Cove, Pump House, Exchange, Boarding
    render_region(&mut qbuf, bw, 0, qh, qw, qh, -138.0, 14.0, -6.0, 92.0, true);      // SW: Scale Row, Venn CRT, Kiln/Tithe, Weighbridge
    render_region(&mut qbuf, bw, qw, qh, qw, qh, -6.0, 140.0, -6.0, 92.0, true);      // SE: Cold Bunker, Station Rd, Dry Dock Peninsula
    // Divider hairlines
    for x in 0..bw {
        let i = (qh * bw + x) * 3;
        qbuf[i..i + 3].copy_from_slice(&[90, 105, 125]);
    }
    for y in 0..bh {
        let i = (y * bw + qw) * 3;
        qbuf[i..i + 3].copy_from_slice(&[90, 105, 125]);
    }
    let mut qout = format!("P6\n{} {}\n255\n", bw, bh).into_bytes();
    qout.extend_from_slice(&qbuf);
    let _ = std::fs::write(quad_path, qout);
}

fn dump_cadastral_4panel_ppm(
    path: &str,
    zone_poly: &[[f32; 2]],
    panels: [(&model::Scene, &wfc_solver::SolvedScene); 4],
) {
    let pw = 560usize;
    let ph = 420usize;
    let ow = pw * 2;
    let oh = ph * 2;
    let mut buf = vec![18u8; ow * oh * 3];
    let set_px_panel = |buf: &mut [u8], px: i32, py: i32, ox: usize, oy: usize, col: [u8; 3]| {
        if px >= ox as i32
            && py >= oy as i32
            && px < (ox + pw) as i32
            && py < (oy + ph) as i32
            && px >= 0
            && py >= 0
            && (px as usize) < ow
            && (py as usize) < oh
        {
            let i = (py as usize * ow + px as usize) * 3;
            buf[i] = col[0];
            buf[i + 1] = col[1];
            buf[i + 2] = col[2];
        }
    };
    let set_px = |buf: &mut [u8], x: i32, y: i32, col: [u8; 3]| {
        if x >= 0 && y >= 0 && (x as usize) < ow && (y as usize) < oh {
            let i = (y as usize * ow + x as usize) * 3;
            buf[i] = col[0];
            buf[i + 1] = col[1];
            buf[i + 2] = col[2];
        }
    };
    let _ = &set_px_panel;
    let draw_line = |buf: &mut [u8], x0: i32, y0: i32, x1: i32, y1: i32, col: [u8; 3], rad: i32| {
        let steps = ((x1 - x0).abs().max((y1 - y0).abs())).max(1);
        for s in 0..=steps {
            let t = s as f32 / steps as f32;
            let px = (x0 as f32 + (x1 - x0) as f32 * t).round() as i32;
            let py = (y0 as f32 + (y1 - y0) as f32 * t).round() as i32;
            for dy in -rad..=rad {
                for dx in -rad..=rad {
                    set_px(buf, px + dx, py + dy, col);
                }
            }
        }
    };
    let lot_cols = [
        [44u8, 86, 62],
        [52, 98, 74],
        [38, 78, 68],
        [62, 108, 70],
    ];
    for (pi, (scene, solved)) in panels.iter().enumerate() {
        let ox = (pi % 2) * pw;
        let oy = (pi / 2) * ph;
        let w2p = |wx: f32, wz: f32| -> (i32, i32) {
            let sx = ox as f32 + ((wx + 55.0) / 110.0) * pw as f32;
            let sy = oy as f32 + ((wz + 46.0) / 86.0) * ph as f32;
            (sx.round() as i32, sy.round() as i32)
        };
        // Fill lot polygons color-coded by surface type (grass_garden=green, carpark=slate-blue, concrete_yard=industrial grey, plaza=warm stone)
        let mut li = 0usize;
        for st in &scene.strokes {
            if !st.closed {
                continue;
            }
            let Some(pts) = &st.points else { continue };
            let col = match st.ground_type.as_str() {
                "carpark" => [44u8, 52, 72],
                "concrete_yard" => if li % 2 == 0 { [84, 90, 100] } else { [74, 80, 92] },
                "common_plaza" => [118, 110, 98],
                "dock_apron" => [64, 110, 122],
                _ => lot_cols[li % lot_cols.len()],
            };
            li += 1;
            let mut y0 = ph as i32;
            let mut y1 = 0i32;
            let mut x0 = pw as i32;
            let mut x1 = 0i32;
            let poly2: Vec<[f32; 2]> = pts.iter().map(|p| [p.x, p.z]).collect();
            for p in &poly2 {
                let (px, py) = w2p(p[0], p[1]);
                x0 = x0.min(px - ox as i32);
                x1 = x1.max(px - ox as i32);
                y0 = y0.min(py - oy as i32);
                y1 = y1.max(py - oy as i32);
            }
            for ly in y0.max(0)..=y1.min(ph as i32 - 1) {
                for lx in x0.max(0)..=x1.min(pw as i32 - 1) {
                    let wx = (lx as f32 / pw as f32) * 110.0 - 55.0;
                    let wz = (ly as f32 / ph as f32) * 86.0 - 46.0;
                    let mut inside = false;
                    let n = poly2.len();
                    let mut j = n - 1;
                    for i in 0..n {
                        if ((poly2[i][1] > wz) != (poly2[j][1] > wz))
                            && (wx < (poly2[j][0] - poly2[i][0]) * (wz - poly2[i][1]) / (poly2[j][1] - poly2[i][1] + 1e-6) + poly2[i][0])
                        {
                            inside = !inside;
                        }
                        j = i;
                    }
                    if inside {
                        set_px(&mut buf, ox as i32 + lx, oy as i32 + ly, col);
                    }
                }
            }
        }
        // Draw roads & footpaths/back alleys
        for st in &scene.strokes {
            if st.closed {
                continue;
            }
            let Some(pts) = &st.points else { continue };
            let (col, rad) = if st.ground_type == "pavement" {
                ([188, 186, 174], 4)
            } else {
                ([62, 68, 82], 12)
            };
            for k in 1..pts.len() {
                let (x0, y0) = w2p(pts[k - 1].x, pts[k - 1].z);
                let (x1, y1) = w2p(pts[k].x, pts[k].z);
                draw_line(&mut buf, x0, y0, x1, y1, col, rad);
            }
        }
        // Draw zone outline (yellow)
        for k in 0..zone_poly.len() {
            let a = zone_poly[k];
            let b = zone_poly[(k + 1) % zone_poly.len()];
            let (x0, y0) = w2p(a[0], a[1]);
            let (x1, y1) = w2p(b[0], b[1]);
            draw_line(&mut buf, x0, y0, x1, y1, [235, 200, 75], 1);
        }
        // Draw auto outer perimeter walls (light blue/green)
        for aw in &solved.urban.auto_walls {
            let (x0, y0) = w2p(aw.ax, aw.az);
            let (x1, y1) = w2p(aw.bx, aw.bz);
            let col = if aw.wall_type == "privet_hedge" {
                [95, 220, 120]
            } else if aw.wall_type == "short_wall" || aw.wall_type == "brick_pier_railings" {
                [240, 165, 125]
            } else {
                [175, 130, 95]
            };
            draw_line(&mut buf, x0, y0, x1, y1, col, 1);
        }
        // Draw explicit inner boundary walls/fences (bright orange/white)
        for w in &scene.walls {
            if let Some(pts) = &w.points {
                for k in 1..pts.len() {
                    let (x0, y0) = w2p(pts[k - 1].x, pts[k - 1].z);
                    let (x1, y1) = w2p(pts[k].x, pts[k].z);
                    draw_line(&mut buf, x0, y0, x1, y1, [255, 135, 65], 2);
                }
            }
        }
        // Draw carpark stall bay markings (crisp white lines)
        for bl in &solved.urban.bay_lines {
            let (x0, y0) = w2p(bl.ax, bl.az);
            let (x1, y1) = w2p(bl.bx, bl.bz);
            draw_line(&mut buf, x0, y0, x1, y1, [205, 214, 228], 0);
        }
        // Draw yard outdoor storage & carpark props (color-coded: lumber=warm oak, bricks=terracotta, steel=cyan, freight=teal, plant=amber, comm=mint, cars=silver)
        for pr in &solved.urban.auto_props {
            let pcol = match pr.kind {
                "yard_lumber" => [210, 152, 72],
                "yard_bricks" => [212, 104, 78],
                "yard_steel" => [88, 206, 232],
                "yard_freight" | "yard_dock" => [68, 198, 165],
                "yard_plant" => [235, 190, 74],
                "yard_comm" => [128, 224, 160],
                "carpark_car" => [225, 200, 178],
                _ => [92, 184, 108],
            };
            let (px, py) = w2p(pr.x, pr.z);
            let rad = ((pr.bounds[0].max(pr.bounds[2]) * 0.5) * (pw as f32 / 110.0)).round().clamp(2.0, 9.0) as i32;
            for dy in -rad..=rad {
                for dx in -rad..=rad {
                    if dx * dx + dy * dy <= rad * rad {
                        set_px(&mut buf, px + dx, py + dy, pcol);
                    }
                }
            }
        }
        // Draw buildings (warm terracotta rectangles)
        for b in &solved.buildings {
            let hw = (b.bounds.x1 - b.bounds.x0) * 0.5;
            let hd = (b.bounds.z1 - b.bounds.z0) * 0.5;
            let wcx = b.xform.cx + b.xform.ox;
            let wcz = b.xform.cz + b.xform.oz;
            let c = b.xform.angle.cos();
            let s = b.xform.angle.sin();
            let rot = |lx: f32, lz: f32| -> [f32; 2] { [wcx + lx * c + lz * s, wcz - lx * s + lz * c] };
            let corners = [rot(-hw, -hd), rot(hw, -hd), rot(hw, hd), rot(-hw, hd)];
            for t in 0..=16 {
                let f = t as f32 / 16.0;
                let p0 = [corners[0][0] + (corners[3][0] - corners[0][0]) * f, corners[0][1] + (corners[3][1] - corners[0][1]) * f];
                let p1 = [corners[1][0] + (corners[2][0] - corners[1][0]) * f, corners[1][1] + (corners[2][1] - corners[1][1]) * f];
                let (x0, y0) = w2p(p0[0], p0[1]);
                let (x1, y1) = w2p(p1[0], p1[1]);
                draw_line(&mut buf, x0, y0, x1, y1, [220, 118, 86], 1);
            }
        }
        // Panel divider border
        draw_line(&mut buf, ox as i32, oy as i32, (ox + pw - 1) as i32, oy as i32, [90, 100, 118], 1);
        draw_line(&mut buf, ox as i32, oy as i32, ox as i32, (oy + ph - 1) as i32, [90, 100, 118], 1);
    }
    let mut out = format!("P6\n{} {}\n255\n", ow, oh).into_bytes();
    out.extend_from_slice(&buf);
    let _ = std::fs::write(path, out);
}

fn dump_preview_ppm(
    path: &str,
    img: &ref_trace::RefImageData,
    opts: &trace_vectorizer::VectorizeOptions,
    preview: &trace_vectorizer::TraceGuidePreview,
) {
    let ow = 1100usize;
    let oh = ((ow as f32 * opts.level_h / opts.level_w).round() as usize).max(100);
    let mut buf = vec![24u8; ow * oh * 3];
    let w2p = |wx: f32, wz: f32| -> (i32, i32) {
        (
            ((wx / opts.level_w + 0.5) * ow as f32).round() as i32,
            ((wz / opts.level_h + 0.5) * oh as f32).round() as i32,
        )
    };
    // Background dimmed map
    for y in 0..oh {
        let wz = (y as f32 / oh as f32 - 0.5) * opts.level_h;
        let v = wz / opts.height_m + 0.5;
        for x in 0..ow {
            let wx = (x as f32 / ow as f32 - 0.5) * opts.level_w;
            let u = wx / opts.width_m + 0.5;
            if (0.0..=1.0).contains(&u) && (0.0..=1.0).contains(&v) {
                let ix = ((u * (img.width - 1) as f32) as usize).min(img.width as usize - 1);
                let iy = ((v * (img.height - 1) as f32) as usize).min(img.height as usize - 1);
                let si = (iy * img.width as usize + ix) * 4;
                let di = (y * ow + x) * 3;
                buf[di] = ((img.photo_rgba[si] as f32) * 0.54) as u8;
                buf[di + 1] = ((img.photo_rgba[si + 1] as f32) * 0.56) as u8;
                buf[di + 2] = ((img.photo_rgba[si + 2] as f32) * 0.59) as u8;
            }
        }
    }
    let mut draw_line = |a: [f32; 2], b: [f32; 2], col: [u8; 3], rad: i32| {
        let (x0, y0) = w2p(a[0], a[1]);
        let (x1, y1) = w2p(b[0], b[1]);
        let steps = (x1 - x0).abs().max((y1 - y0).abs()).max(1);
        for s in 0..=steps {
            let t = s as f32 / steps as f32;
            let cx = (x0 as f32 + (x1 - x0) as f32 * t).round() as i32;
            let cy = (y0 as f32 + (y1 - y0) as f32 * t).round() as i32;
            for dy in -rad..=rad {
                for dx in -rad..=rad {
                    let px = cx + dx;
                    let py = cy + dy;
                    if px >= 0 && py >= 0 && px < ow as i32 && py < oh as i32 && dx * dx + dy * dy <= rad * rad {
                        let di = (py as usize * ow + px as usize) * 3;
                        buf[di] = col[0];
                        buf[di + 1] = col[1];
                        buf[di + 2] = col[2];
                    }
                }
            }
        }
    };
    // Plots
    for pl in &preview.plots {
        let c = pl.plot_type.color_rgb();
        for i in 0..pl.pts.len() {
            draw_line(pl.pts[i], pl.pts[(i + 1) % pl.pts.len()], c, 1);
        }
    }
    // Roads
    for r in &preview.roads {
        let rpx = ((r.width_m * 0.5 / opts.level_w) * ow as f32).round().max(2.0) as i32;
        for i in 1..r.pts.len() {
            draw_line(r.pts[i - 1], r.pts[i], [24, 34, 48], rpx);
            draw_line(r.pts[i - 1], r.pts[i], [68, 232, 255], 1);
        }
    }
    // Buildings
    for b in &preview.buildings {
        let c = b.plot_type.color_rgb();
        for i in 0..4 {
            draw_line(b.corners[i], b.corners[(i + 1) % 4], c, 2);
        }
        draw_line(b.corners[0], b.corners[1], [255, 250, 210], 2);
    }
    let header = format!("P6\n{} {}\n255\n", ow, oh);
    let mut bytes = header.into_bytes();
    bytes.extend_from_slice(&buf);
    let _ = std::fs::write(path, bytes);
}

fn run_osm_12_suite() -> eframe::Result<()> {
    use std::path::PathBuf;
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../..");
    let assets = assets::AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .expect("load asset-pack.bin");
    let _ = std::fs::create_dir_all("/tmp/osm_suite");
    println!("=== RUNNING 12-MAP REAL OPENSTREETMAP SIDE-BY-SIDE VERIFICATION SUITE ===");
    for &(stem, label, lat, lon) in osm_importer::OSM_PRESETS {
        let osm = osm_importer::load_or_fetch_preset(&root, stem, label, lat, lon)
            .expect("load cached osm preset");
        let mut opts = trace_vectorizer::VectorizeOptions::default();
        opts.level_w = 240.0;
        opts.level_h = 195.0;
        opts.building_scale = 1.0;
        let preview = trace_vectorizer::extract_osm_guides_with_roads(&osm, None, &opts);
        let (vscene, _vstats) = trace_vectorizer::materialize_guides_to_scene(&preview, stem, false);
        let solved = wfc_solver::solve_scene(&vscene);
        // Assert ZERO buildings placed in water / flooded below sea level!
        let water_polys: Vec<&Vec<[f32; 2]>> = solved
            .road_network
            .closed_zones
            .iter()
            .filter(|z| z.gt.water && z.pts.len() >= 3)
            .map(|z| &z.pts)
            .collect();
        let wet_bldgs = solved
            .buildings
            .iter()
            .filter(|b| {
                let in_w = water_polys.iter().any(|p| road_solver::point_in_poly(b.world_bounds.cx, b.world_bounds.cz, p));
                in_w || (!water_polys.is_empty() && b.base_y <= 0.05)
            })
            .count();
        assert_eq!(wet_bldgs, 0, "Found {} buildings in water/sea on {}", wet_bldgs, stem);
        // Assert ZERO pedestrian crossings on complicated multi-way (>4 arm) or oversized hubs!
        let bad_crossings: usize = solved
            .road_network
            .junctions
            .iter()
            .filter(|jc| jc.arm_count > 4 || jc.radius > 9.6)
            .map(|jc| jc.crossings.len())
            .sum();
        assert_eq!(bad_crossings, 0, "Found {} crossings on complicated junctions on {}", bad_crossings, stem);
        let n_juncs = solved.road_network.junctions.len();
        let n_crossings: usize = solved.road_network.junctions.iter().map(|jc| jc.crossings.len()).sum();
        let verts = mesh_builder::build_scene_mesh(&vscene, &solved, &assets);
        let nans = verts.iter().filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite()).count();
        assert_eq!(nans, 0, "NaN in 3D OSM scene {}", stem);

        // Also verify Building Scale strictly scales packed count (0.65x vs 1.0x vs 1.55x)!
        let mut opts_sm = opts.clone();
        opts_sm.building_scale = 0.65;
        let p_sm = trace_vectorizer::extract_osm_guides_with_roads(&osm, None, &opts_sm);
        let mut opts_lg = opts.clone();
        opts_lg.building_scale = 1.55;
        let p_lg = trace_vectorizer::extract_osm_guides_with_roads(&osm, None, &opts_lg);

        let n_bays = solved.urban.wheel_stops.len();
        let n_yard_props = solved
            .urban
            .auto_props
            .iter()
            .filter(|p| p.kind.starts_with("yard_") || p.kind == "plaza" || p.kind == "garden")
            .count();
        assert!(
            n_bays <= 110,
            "{} has too many carpark bays ({} > 110) — town should not be all carparks!",
            stem,
            n_bays
        );

        println!(
            "  {:<24} | pack={:4.1}ms | splines={:<2} | juncs={:<2} | xings={:<2} | plots={:<2} | bldgs[0.65/1.0/1.55]={:<3}/{:<3}/{:<3} | bays={:<3} | yard_props={:<3} | alleys={:<2} | walls={:<3} | tris={:<7} | NaNs={}",
            stem,
            preview.compute_ms,
            preview.roads.len(),
            n_juncs,
            n_crossings,
            preview.plots.len(),
            p_sm.buildings.len(),
            preview.buildings.len(),
            p_lg.buildings.len(),
            n_bays,
            n_yard_props,
            preview.alleys.len(),
            preview.walls.len(),
            verts.len() / 3,
            nans
        );
        dump_osm_side_by_side(&format!("/tmp/osm_suite/{}.ppm", stem), &osm, &opts, &preview);
        dump_solved_roads_ppm(&format!("/tmp/osm_suite/{}_roads.ppm", stem), &opts, &solved.road_network);
    }
    Ok(())
}

/// Render crisp side-by-side comparison PPM: LEFT = Real 1:1 OSM Original | RIGHT = Our Splines + Plots + Buildings + Courtyards!
fn dump_osm_side_by_side(
    path: &str,
    osm: &osm_importer::OsmMapData,
    opts: &trace_vectorizer::VectorizeOptions,
    preview: &trace_vectorizer::TraceGuidePreview,
) {
    let pw = 560usize;
    let ph = ((pw as f32 * opts.level_h / opts.level_w).round() as usize).max(100);
    let gap = 8usize;
    let ow = pw * 2 + gap;
    let oh = ph;
    let mut buf = vec![20u8; ow * oh * 3];

    let blend_px = |buf: &mut [u8], x: i32, y: i32, col: [u8; 3], alpha: f32| {
        if x < 0 || y < 0 || x >= ow as i32 || y >= oh as i32 {
            return;
        }
        let di = (y as usize * ow + x as usize) * 3;
        let inv = 1.0 - alpha;
        buf[di] = (buf[di] as f32 * inv + col[0] as f32 * alpha) as u8;
        buf[di + 1] = (buf[di + 1] as f32 * inv + col[1] as f32 * alpha) as u8;
        buf[di + 2] = (buf[di + 2] as f32 * inv + col[2] as f32 * alpha) as u8;
    };

    let draw_poly = |buf: &mut [u8], x_off: usize, poly: &[[f32; 2]], col: [u8; 3], alpha: f32| {
        if poly.len() < 3 {
            return;
        }
        let (mut x0, mut x1, mut z0, mut z1) = (f32::INFINITY, f32::NEG_INFINITY, f32::INFINITY, f32::NEG_INFINITY);
        for p in poly {
            x0 = x0.min(p[0]);
            x1 = x1.max(p[0]);
            z0 = z0.min(p[1]);
            z1 = z1.max(p[1]);
        }
        let px0 = (((x0 / opts.level_w + 0.5) * pw as f32).floor() as i32).clamp(0, pw as i32 - 1);
        let px1 = (((x1 / opts.level_w + 0.5) * pw as f32).ceil() as i32).clamp(0, pw as i32 - 1);
        let py0 = (((z0 / opts.level_h + 0.5) * ph as f32).floor() as i32).clamp(0, ph as i32 - 1);
        let py1 = (((z1 / opts.level_h + 0.5) * ph as f32).ceil() as i32).clamp(0, ph as i32 - 1);
        for py in py0..=py1 {
            let wz = ((py as f32 + 0.5) / ph as f32 - 0.5) * opts.level_h;
            for px in px0..=px1 {
                let wx = ((px as f32 + 0.5) / pw as f32 - 0.5) * opts.level_w;
                if road_solver::point_in_poly(wx, wz, poly) {
                    blend_px(buf, px + x_off as i32, py, col, alpha);
                }
            }
        }
    };

    let draw_seg = |buf: &mut [u8], x_off: usize, a: [f32; 2], b: [f32; 2], col: [u8; 3], rad: i32| {
        let ax = ((a[0] / opts.level_w + 0.5) * pw as f32).round() as i32;
        let ay = ((a[1] / opts.level_h + 0.5) * ph as f32).round() as i32;
        let bx = ((b[0] / opts.level_w + 0.5) * pw as f32).round() as i32;
        let by = ((b[1] / opts.level_h + 0.5) * ph as f32).round() as i32;
        let steps = (bx - ax).abs().max((by - ay).abs()).max(1);
        for s in 0..=steps {
            let t = s as f32 / steps as f32;
            let cx = (ax as f32 + (bx - ax) as f32 * t).round() as i32;
            let cy = (ay as f32 + (by - ay) as f32 * t).round() as i32;
            for dy in -rad..=rad {
                for dx in -rad..=rad {
                    let px = cx + dx;
                    let py = cy + dy;
                    if px >= 0 && px < pw as i32 && py >= 0 && py < ph as i32 && dx * dx + dy * dy <= rad * rad {
                        blend_px(buf, px + x_off as i32, py, col, 1.0);
                    }
                }
            }
        }
    };

    // LEFT PANEL (x_off = 0): Original Real OSM Map (light blueprint style)
    for y in 0..ph {
        for x in 0..pw {
            let di = (y * ow + x) * 3;
            buf[di] = 36;
            buf[di + 1] = 42;
            buf[di + 2] = 52;
        }
    }
    for z in &osm.zones {
        let wpts: Vec<[f32; 2]> = z.pts.iter().map(|p| osm.to_world(p[0], p[1])).collect();
        let col = match z.kind {
            "water" => [48, 152, 224],
            "park" => [64, 156, 98],
            "carpark" => [70, 96, 112],
            _ => continue,
        };
        draw_poly(&mut buf, 0, &wpts, col, 0.72);
    }
    for r in &osm.roads {
        if r.is_footpath {
            continue;
        }
        let rad = ((r.width_m * 0.5 / opts.level_w) * pw as f32).round().max(1.0) as i32;
        let col = if r.is_major { [190, 218, 240] } else { [145, 168, 190] };
        for i in 1..r.pts.len() {
            draw_seg(&mut buf, 0, osm.to_world(r.pts[i - 1][0], r.pts[i - 1][1]), osm.to_world(r.pts[i][0], r.pts[i][1]), col, rad);
        }
    }
    for b in &osm.buildings {
        let wpts: Vec<[f32; 2]> = b.pts.iter().map(|p| osm.to_world(p[0], p[1])).collect();
        draw_poly(&mut buf, 0, &wpts, [225, 200, 155], 0.85);
    }

    // RIGHT PANEL (x_off = pw + gap): Our Packed Road Splines + Plots + Buildings + Courtyards!
    let rx = pw + gap;
    // Ghost OSM buildings softly underneath for exact visual registration check
    for b in &osm.buildings {
        let wpts: Vec<[f32; 2]> = b.pts.iter().map(|p| osm.to_world(p[0], p[1])).collect();
        draw_poly(&mut buf, rx, &wpts, [95, 120, 148], 0.30);
    }
    for z in &preview.zones {
        let col = match z.kind {
            "water" => [48, 165, 238],
            "park" => [68, 190, 116],
            "garden" => [72, 168, 86],
            "carpark" => [46, 72, 118],
            "industrial_yard" => [116, 126, 142],
            "dock_apron" => [62, 146, 162],
            _ => [162, 148, 124],
        };
        draw_poly(&mut buf, rx, &z.pts, col, 0.42);
    }
    for al in &preview.alleys {
        draw_seg(&mut buf, rx, al.p0, al.p1, [196, 194, 182], 2);
    }
    for wl in &preview.walls {
        draw_seg(&mut buf, rx, wl.p0, wl.p1, [242, 142, 72], 1);
    }
    for pl in &preview.plots {
        let c = pl.plot_type.color_rgb();
        for i in 0..pl.pts.len() {
            draw_seg(&mut buf, rx, pl.pts[i], pl.pts[(i + 1) % pl.pts.len()], c, 1);
        }
    }
    for r in &preview.roads {
        let rad = ((r.width_m * 0.5 / opts.level_w) * pw as f32).round().max(2.0) as i32;
        for i in 1..r.pts.len() {
            draw_seg(&mut buf, rx, r.pts[i - 1], r.pts[i], [18, 28, 42], rad);
            draw_seg(&mut buf, rx, r.pts[i - 1], r.pts[i], [68, 232, 255], 1);
        }
    }
    for b in &preview.buildings {
        let c = b.plot_type.color_rgb();
        draw_poly(&mut buf, rx, &b.corners, c, 0.85);
        for i in 0..4 {
            draw_seg(&mut buf, rx, b.corners[i], b.corners[(i + 1) % 4], [14, 18, 26], 1);
        }
        draw_seg(&mut buf, rx, b.corners[0], b.corners[1], [255, 250, 215], 1);
    }

    let header = format!("P6\n{} {}\n255\n", ow, oh);
    let mut bytes = header.into_bytes();
    bytes.extend_from_slice(&buf);
    let _ = std::fs::write(path, bytes);
}

/// High-res diagnostic render of the ACTUAL solved 3D RoadNetwork (ribbons, aprons, sidewalks, fillets, stop-bars & zebra crossings)
fn dump_solved_roads_ppm(
    path: &str,
    opts: &trace_vectorizer::VectorizeOptions,
    net: &road_solver::RoadNetwork,
) {
    let w = 960usize;
    let h = 780usize;
    let mut buf = vec![0u8; w * h * 3];
    for p in buf.chunks_exact_mut(3) {
        p[0] = 28;
        p[1] = 38;
        p[2] = 32;
    }
    let hw = opts.level_w * 0.5;
    let hh = opts.level_h * 0.5;
    let to_px = |pt: [f32; 2]| -> (f32, f32) {
        (((pt[0] + hw) / opts.level_w) * w as f32, ((pt[1] + hh) / opts.level_h) * h as f32)
    };
    let fill_poly = |buf: &mut [u8], pts: &[[f32; 2]], col: [u8; 3]| {
        if pts.len() < 3 {
            return;
        }
        let mut min_x = w as i32;
        let mut max_x = 0i32;
        let mut min_y = h as i32;
        let mut max_y = 0i32;
        for p in pts {
            let (px, py) = to_px(*p);
            min_x = min_x.min(px.floor() as i32);
            max_x = max_x.max(px.ceil() as i32);
            min_y = min_y.min(py.floor() as i32);
            max_y = max_y.max(py.ceil() as i32);
        }
        min_x = min_x.clamp(0, w as i32 - 1);
        max_x = max_x.clamp(0, w as i32 - 1);
        min_y = min_y.clamp(0, h as i32 - 1);
        max_y = max_y.clamp(0, h as i32 - 1);
        for yy in min_y..=max_y {
            let wz = ((yy as f32 + 0.5) / h as f32) * opts.level_h - hh;
            for xx in min_x..=max_x {
                let wx = ((xx as f32 + 0.5) / w as f32) * opts.level_w - hw;
                if road_solver::point_in_poly(wx, wz, pts) {
                    let i = (yy as usize * w + xx as usize) * 3;
                    buf[i] = col[0];
                    buf[i + 1] = col[1];
                    buf[i + 2] = col[2];
                }
            }
        }
    };
    let fill_quad = |buf: &mut [u8], a: [f32; 2], b: [f32; 2], c: [f32; 2], d: [f32; 2], col: [u8; 3]| {
        fill_poly(buf, &[a, b, c, d], col);
    };

    for cz in &net.closed_zones {
        if cz.gt.water {
            fill_poly(&mut buf, &cz.pts, [26, 76, 108]);
        }
    }
    for r in &net.roads {
        for i in 0..r.pts.len().saturating_sub(1) {
            fill_quad(&mut buf, r.left_pts[i], r.left_pts[i + 1], r.right_pts[i + 1], r.right_pts[i], [46, 52, 62]);
        }
    }
    for jc in &net.junctions {
        fill_poly(&mut buf, &jc.apron_pts, [58, 66, 78]);
    }
    for kr in &net.kerb_runs {
        for i in 0..kr.inner.len().saturating_sub(1) {
            if !kr.flags[i] {
                continue;
            }
            fill_quad(&mut buf, kr.inner[i], kr.inner[i + 1], kr.outer[i + 1], kr.outer[i], [150, 158, 168]);
        }
    }
    for jc in &net.junctions {
        for kf in &jc.kerb_fillets {
            for i in 0..kf.arc.len().saturating_sub(1) {
                if i < kf.flags.len() && !kf.flags[i] {
                    continue;
                }
                fill_quad(&mut buf, kf.arc[i], kf.arc[i + 1], kf.outer_arc[i + 1], kf.outer_arc[i], [188, 198, 212]);
            }
        }
    }
    for jc in &net.junctions {
        for sb in &jc.stop_bars {
            let nx = -sb.dz;
            let nz = sb.dx;
            fill_quad(
                &mut buf,
                [sb.cx - nx * sb.half_w - sb.dx * 0.25, sb.cz - nz * sb.half_w - sb.dz * 0.25],
                [sb.cx + nx * sb.half_w - sb.dx * 0.25, sb.cz + nz * sb.half_w - sb.dz * 0.25],
                [sb.cx + nx * sb.half_w + sb.dx * 0.25, sb.cz + nz * sb.half_w + sb.dz * 0.25],
                [sb.cx - nx * sb.half_w + sb.dx * 0.25, sb.cz - nz * sb.half_w + sb.dz * 0.25],
                [245, 248, 255],
            );
        }
        for zc in &jc.crossings {
            let nx = -zc.dz;
            let nz = zc.dx;
            let n = ((zc.half_w * 2.0 / 0.85) as usize).max(4);
            for k in 0..n {
                let u = -zc.half_w + (k as f32 + 0.5) * (zc.half_w * 2.0 / n as f32);
                let px = zc.cx + nx * u;
                let pz = zc.cz + nz * u;
                fill_quad(
                    &mut buf,
                    [px - nx * 0.22 - zc.dx * 1.15, pz - nz * 0.22 - zc.dz * 1.15],
                    [px + nx * 0.22 - zc.dx * 1.15, pz + nz * 0.22 - zc.dz * 1.15],
                    [px + nx * 0.22 + zc.dx * 1.15, pz + nz * 0.22 + zc.dz * 1.15],
                    [px - nx * 0.22 + zc.dx * 1.15, pz - nz * 0.22 + zc.dz * 1.15],
                    [255, 224, 96],
                );
            }
        }
    }

    let header = format!("P6\n{} {}\n255\n", w, h);
    let mut bytes = header.into_bytes();
    bytes.extend_from_slice(&buf);
    let _ = std::fs::write(path, bytes);
}
