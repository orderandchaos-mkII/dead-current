use crate::assets::AssetLibrary;
use crate::mesh_builder::build_scene_mesh;
use crate::model::Scene;
use crate::renderer_3d::{render_shots_offscreen, ShotSpec};
use crate::wfc_solver::{local_to_world_xf, solve_scene, SolvedBuilding, SolvedScene};
use std::path::Path;
use std::time::Instant;

/// Run the full 36-shot native Apple Metal 3D in-game inspection suite on Kestrel Redesigned
/// (or any given map JSON), saving 9 high-resolution 2×2 contact sheets (`1920×1200`) + individual PPMs!
pub fn run_inspect_3d_suite(root: &Path, out_dir: &Path) -> Result<(), String> {
    std::fs::create_dir_all(out_dir).map_err(|e| e.to_string())?;
    let t0 = Instant::now();
    let assets = AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .map_err(|e| format!("load asset-pack.bin: {}", e))?;
    let map_path = root.join("tools/studio-rs/assets/maps/kestrel.json");
    let txt = std::fs::read_to_string(&map_path).map_err(|e| format!("read kestrel.json: {}", e))?;
    let scene: Scene = serde_json::from_str(&txt).map_err(|e| format!("parse kestrel.json: {}", e))?;
    let solved = solve_scene(&scene);
    let verts = build_scene_mesh(&scene, &solved, &assets);
    println!(
        "3D Inspect: loaded kestrel.json ({} bldgs, {} lamps, {} poles, {} wires, {} terminals, {} tris) in {:.1} ms",
        solved.buildings.len(),
        solved.urban.street_lamps.len(),
        solved.urban.telegraph_poles.len(),
        solved.urban.overhead_wires.len(),
        solved.urban.wall_terminals.len(),
        verts.len() / 3,
        t0.elapsed().as_secs_f32() * 1000.0
    );

    let shots = build_36_kestrel_shots(&solved);
    let (sw, sh) = (960u32, 600u32);
    let t_ren = Instant::now();
    let mut frames = render_shots_offscreen(&verts, &shots, sw, sh)?;
    println!(
        "3D Inspect: rendered {} native Metal {}x{} frames in {:.1} ms",
        frames.len(),
        sw,
        sh,
        t_ren.elapsed().as_secs_f32() * 1000.0
    );

    // Stamp crisp banner labels onto each frame and write individual PPMs + 9 labeled 2×2 sheets!
    for (i, (shot, rgb)) in shots.iter().zip(frames.iter_mut()).enumerate() {
        stamp_banner(rgb, sw as usize, sh as usize, &shot.label);
        let indiv = out_dir.join(format!("shot_{:02}_{}.ppm", i + 1, shot.name));
        write_ppm(&indiv, rgb, sw as usize, sh as usize)?;
    }

    let sheet_titles = [
        "01_street_corners",
        "02_canal_bridges",
        "03_heroes_west",
        "04_heroes_east",
        "05_interiors_commercial_ind",
        "06_interiors_civic_res",
        "07_gardens_carparks_yards",
        "08_joins_walls_buildings_fc",
        "09_entrances_exits_eyelevel",
    ];
    for (si, stitle) in sheet_titles.iter().enumerate() {
        let base = si * 4;
        if base >= frames.len() {
            break;
        }
        let bw = sw as usize * 2;
        let bh = sh as usize * 2;
        let mut sheet = vec![16u8; bw * bh * 3];
        for q in 0..4 {
            let idx = base + q;
            if idx >= frames.len() {
                break;
            }
            let ox = (q % 2) * sw as usize;
            let oy = (q / 2) * sh as usize;
            let src = &frames[idx];
            for y in 0..sh as usize {
                let s0 = y * sw as usize * 3;
                let d0 = ((oy + y) * bw + ox) * 3;
                sheet[d0..d0 + sw as usize * 3].copy_from_slice(&src[s0..s0 + sw as usize * 3]);
            }
        }
        // Crisp 2px center crosshair divider
        for x in 0..bw {
            for dy in 0..2 {
                let i = ((sh as usize - 1 + dy) * bw + x) * 3;
                sheet[i..i + 3].copy_from_slice(&[22, 28, 38]);
            }
        }
        for y in 0..bh {
            for dx in 0..2 {
                let i = (y * bw + (sw as usize - 1 + dx)) * 3;
                sheet[i..i + 3].copy_from_slice(&[22, 28, 38]);
            }
        }
        let spath = out_dir.join(format!("sheet_{}.ppm", stitle));
        write_ppm(&spath, &sheet, bw, bh)?;
        println!("  Wrote sheet: {}", spath.display());
    }

    Ok(())
}

fn build_36_kestrel_shots(solved: &SolvedScene) -> Vec<ShotSpec> {
    let gnd = |x: f32, z: f32| -> f32 { solved.terrain.height(x, z).max(0.05) };
    let bridge_y = |x: f32, z: f32| -> f32 { solved.terrain.road_height(x, z) };

    let find_bldg = |needle: &str| -> Option<&SolvedBuilding> {
        solved
            .buildings
            .iter()
            .find(|b| b.base_id == needle || b.id == needle)
            .or_else(|| solved.buildings.iter().find(|b| b.spec.id == needle))
    };

    // Helper: crisp top-corner room interior cutaway shot (Daylight, roofs OFF, cut cleanly at ceiling height!)
    let make_interior_shot = |name: &str, label: &str, b: &SolvedBuilding| -> ShotSpec {
        let inset_x = ((b.bounds.x1 - b.bounds.x0) * 0.10).clamp(0.45, 0.85);
        let inset_z = ((b.bounds.z1 - b.bounds.z0) * 0.10).clamp(0.45, 0.85);
        let p_eye = local_to_world_xf(&b.xform, b.bounds.x0 + inset_x, b.bounds.z0 + inset_z);
        let p_tgt = local_to_world_xf(
            &b.xform,
            b.bounds.x1 - inset_x * 1.4,
            b.bounds.z1 - inset_z * 1.4,
        );
        ShotSpec {
            name: name.into(),
            label: label.into(),
            eye: [p_eye[0], b.base_y + 2.55, p_eye[1]],
            target: [p_tgt[0], b.base_y + 0.55, p_tgt[1]],
            fov_deg: 76.0,
            show_roofs: false,
            show_markers: false,
            cut_y: b.base_y + 2.75,
            lighting: 0,
        }
    };

    // Helper: 5'9" human eye-level shot standing directly outside a building's primary entrance door!
    let make_door_shot = |name: &str, label: &str, b: &SolvedBuilding| -> ShotSpec {
        let door_edge = b
            .edges
            .iter()
            .find(|e| e.has_door && e.dir.dx == b.street_dir.dx && e.dir.dz == b.street_dir.dz)
            .or_else(|| b.edges.iter().find(|e| e.has_door));
        if let Some(e) = door_edge {
            let dp = local_to_world_xf(&b.xform, e.wx, e.wz);
            let cs = b.xform.angle.cos();
            let sn = b.xform.angle.sin();
            let nx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
            let nz = -e.dir.dx as f32 * sn + e.dir.dz as f32 * cs;
            let tx = -nz;
            let tz = nx;
            let ex = dp[0] + nx * 4.4 + tx * 1.3;
            let ez = dp[1] + nz * 4.4 + tz * 1.3;
            let ey = gnd(ex, ez).max(b.base_y - 0.1) + 1.65;
            ShotSpec {
                name: name.into(),
                label: label.into(),
                eye: [ex, ey, ez],
                target: [dp[0], b.base_y + 1.25, dp[1]],
                fov_deg: 56.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            }
        } else {
            ShotSpec {
                name: name.into(),
                label: label.into(),
                eye: [b.world_bounds.cx, b.base_y + 1.65, b.world_bounds.z1 + 5.0],
                target: [b.world_bounds.cx, b.base_y + 1.3, b.world_bounds.cz],
                fov_deg: 56.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            }
        }
    };

    let mut shots = Vec::with_capacity(36);

    // =========================================================================
    // SHEET 1: STREET CORNERS LOOKING DOWN KEY STREETS (5'9" = 1.65m HUMAN EYE LEVEL!)
    // =========================================================================
    shots.push(ShotSpec {
        name: "street_long_road_east".into(),
        label: "01 STREET CORNER: LONG RD LOOKING EAST (5'9\" EYE)".into(),
        eye: [-86.0, gnd(-86.0, 24.5) + 1.65, 24.5],
        target: [-26.0, gnd(-26.0, 24.0) + 1.8, 24.0],
        fov_deg: 58.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "street_spindle_east".into(),
        label: "02 STREET CORNER: SPINDLE SPINE LOOKING EAST (5'9\" EYE)".into(),
        eye: [-76.0, gnd(-76.0, -15.5) + 1.65, -15.5],
        target: [-10.0, gnd(-10.0, -12.0) + 2.6, -12.0],
        fov_deg: 58.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "street_west_spine_south".into(),
        label: "03 STREET CORNER: WEST SPINE LOOKING SOUTH (5'9\" EYE)".into(),
        eye: [-78.0, gnd(-78.0, -58.0) + 1.65, -58.0],
        target: [-80.0, gnd(-80.0, 12.0) + 2.2, 12.0],
        fov_deg: 58.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "street_east_diag_south".into(),
        label: "04 STREET CORNER: EAST STATION AVE LOOKING SW (5'9\" EYE)".into(),
        eye: [82.0, gnd(82.0, -30.0) + 1.65, -30.0],
        target: [72.0, gnd(72.0, 24.0) + 2.0, 24.0],
        fov_deg: 58.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });

    // =========================================================================
    // SHEET 2: ALL 4 CANAL BRIDGES & WATER CROSSINGS (5'9" EYE / LOW APPROACH!)
    // =========================================================================
    shots.push(ShotSpec {
        name: "bridge_c0_footbridge".into(),
        label: "05 BRIDGE C0: FOOTBRIDGE-TO-ROAD JOIN AUDIT".into(),
        eye: [-22.0, 12.5, -52.0],
        target: [6.0, 1.2, -51.0],
        fov_deg: 56.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "bridge_c1_spindle_exchange".into(),
        label: "06 BRIDGE C1: SPINDLE-EXCHANGE BRIDGE LOOKING EAST".into(),
        eye: [-16.0, bridge_y(-16.0, -12.0) + 2.0, -12.0],
        target: [32.0, gnd(32.0, -12.0) + 2.4, -12.0],
        fov_deg: 58.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });
    shots.push(ShotSpec {
        name: "bridge_c2_weighbridge".into(),
        label: "07 BRIDGE C2: LONG RD BRIDGE LOOKING WEST TO K-066".into(),
        eye: [12.0, bridge_y(12.0, 24.0) + 2.2, 24.0],
        target: [-38.0, gnd(-38.0, 28.0) + 2.2, 28.0],
        fov_deg: 58.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });
    shots.push(ShotSpec {
        name: "bridge_c3_old_sluice".into(),
        label: "08 BRIDGE C3: OLD SLUICE BACKWAY LOOKING EAST".into(),
        eye: [-22.0, bridge_y(-22.0, 62.0) + 2.0, 62.0],
        target: [28.0, gnd(28.0, 50.0) + 2.0, 50.0],
        fov_deg: 60.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });

    // =========================================================================
    // SHEET 3: SCENIC HERO SHOTS — WEST BANK LANDMARKS (DUSK 80s NOIR!)
    // =========================================================================
    shots.push(ShotSpec {
        name: "hero_ice_bonded".into(),
        label: "09 SCENIC HERO: ICE DOCKS & BONDED STORE".into(),
        eye: [-68.0, 18.0, -24.0],
        target: [-106.0, 2.5, -48.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "hero_relay09_ridge".into(),
        label: "10 SCENIC HERO: RELAY 09 RIDGE (+4.8M DORMS)".into(),
        eye: [-14.0, 19.0, -14.0],
        target: [-48.0, 5.5, -42.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "hero_spindle_fortress".into(),
        label: "11 SCENIC HERO: SPINDLE WORKS & 2F GANGWAY".into(),
        eye: [-30.0, 14.0, -16.5],
        target: [-52.0, 3.8, -2.5],
        fov_deg: 56.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "hero_tithe_weighbridge".into(),
        label: "12 SCENIC HERO: ST JUDE CHURCH & WEIGHBRIDGE K-066".into(),
        eye: [-22.0, 16.0, 16.0],
        target: [-48.0, 3.0, 40.0],
        fov_deg: 56.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });

    // =========================================================================
    // SHEET 4: SCENIC HERO SHOTS — EAST BANK LANDMARKS (DUSK 80s NOIR!)
    // =========================================================================
    shots.push(ShotSpec {
        name: "hero_pump_estuary".into(),
        label: "13 SCENIC HERO: PUMP HOUSE & ESTUARY QUAY (X3)".into(),
        eye: [18.0, 16.5, -62.0],
        target: [48.0, 2.5, -26.0],
        fov_deg: 56.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "hero_exchange_square".into(),
        label: "14 SCENIC HERO: EXCHANGE TOWN SQUARE (5 LANDMARKS)".into(),
        eye: [18.0, 19.5, 22.0],
        target: [48.0, 3.0, 4.0],
        fov_deg: 56.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "hero_cold_bunker".into(),
        label: "15 SCENIC HERO: COLD BUNKER CLINIC & WARD CUT".into(),
        eye: [62.0, 15.0, 56.0],
        target: [34.0, 2.0, 36.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    shots.push(ShotSpec {
        name: "hero_drydock_peninsula".into(),
        label: "16 SCENIC HERO: DRY DOCK & TIMBER WHARF PENINSULA".into(),
        eye: [72.0, 18.0, 66.0],
        target: [96.0, 3.0, 33.0],
        fov_deg: 56.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });

    // =========================================================================
    // SHEETS 5 & 6: TOP-CORNER ROOM CUTAWAY SHOTS OF 8 KEY INTERIORS (DAYLIGHT, ROOFS OFF!)
    // =========================================================================
    let int_specs: [(&str, &str, &str); 8] = [
        ("int_venn_crt", "17 INTERIOR CORNER: VENN CRT VIDEO STORE", "k_venn_crt"),
        ("int_spindle_mill", "18 INTERIOR CORNER: SPINDLE LUMBER MILL", "k_spindle_mill"),
        ("int_scale_diner", "19 INTERIOR CORNER: SCALE DINER", "k_scale_diner"),
        ("int_station_arcade", "20 INTERIOR CORNER: STATION ROAD ARCADE", "k_station_arcade"),
        ("int_tithe_church", "21 INTERIOR CORNER: ST JUDE PARISH CHURCH", "k_tithe_church"),
        ("int_cold_bunker", "22 INTERIOR CORNER: COLD BUNKER CLINIC", "k_cold_bunker"),
        ("int_exchange_hotel", "23 INTERIOR CORNER: EXCHANGE HOTEL LOBBY", "k_exchange_hotel"),
        ("int_ward_house", "24 INTERIOR CORNER: WARD CUT RESIDENTIAL HOUSE", "k_ward_cottage"),
    ];
    for (sname, slabel, bid) in int_specs {
        if let Some(b) = find_bldg(bid) {
            shots.push(make_interior_shot(sname, slabel, b));
        }
    }

    // =========================================================================
    // SHEET 7: GARDENS, CARPARKS & OUTDOOR STORAGE YARDS CLOSE-UPS (DAYLIGHT!)
    // =========================================================================
    shots.push(ShotSpec {
        name: "detail_gardens_relay".into(),
        label: "25 DETAIL: RELAY 09 PRIVATE GARDENS & FOOTPATHS".into(),
        eye: [-32.0, 16.0, -18.0],
        target: [-52.0, 3.5, -38.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });
    shots.push(ShotSpec {
        name: "detail_carpark_bonded".into(),
        label: "26 DETAIL: BONDED STAFF CARPARK (BAYS & WALLS)".into(),
        eye: [-82.0, 12.5, 22.0],
        target: [-104.0, 1.0, 10.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });
    shots.push(ShotSpec {
        name: "detail_carpark_station".into(),
        label: "27 DETAIL: STATION RD COMMUTER CARPARK".into(),
        eye: [96.0, 12.0, 21.5],
        target: [113.0, 1.0, 9.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });
    shots.push(ShotSpec {
        name: "detail_storage_yards".into(),
        label: "28 DETAIL: ICE DOCKS OUTDOOR STORAGE COMPOUNDS".into(),
        eye: [-80.0, 14.5, -24.0],
        target: [-102.0, 1.5, -46.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });

    // =========================================================================
    // SHEET 8: CRITICAL SEAMS & JOINS (WALLS/FENCES, BUILDING JOINS, FORECOURT/KERB!)
    // =========================================================================
    shots.push(ShotSpec {
        name: "join_wall_fence_corners".into(),
        label: "29 JOIN AUDIT: GARDEN WALLS, FENCES & T-JUNCTIONS".into(),
        eye: [-58.0, 11.5, -16.0],
        target: [-48.0, 3.8, -37.0],
        fov_deg: 52.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });
    shots.push(ShotSpec {
        name: "join_spindle_gangway".into(),
        label: "30 JOIN AUDIT: SPINDLE MILL + 2F GANGWAY + WORKS 02".into(),
        eye: [-47.0, 5.2, -16.0],
        target: [-47.0, 4.4, -2.5],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });
    shots.push(ShotSpec {
        name: "join_shop_row_alley".into(),
        label: "31 JOIN AUDIT: VENN CRT SHOP ROW & REAR ALLEY".into(),
        eye: [-30.0, 11.5, 22.0],
        target: [-54.0, 2.0, 12.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });
    shots.push(ShotSpec {
        name: "join_forecourt_kerb".into(),
        label: "32 JOIN AUDIT: WEIGHBRIDGE K-066 FORECOURT & KERBS".into(),
        eye: [-22.0, 8.5, 20.5],
        target: [-38.0, 2.0, 34.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 0,
    });

    // =========================================================================
    // SHEET 9: BUILDING ENTRANCES & EXITS AT 5'9" (1.65m) HUMAN EYE LEVEL!
    // =========================================================================
    let door_specs: [(&str, &str, &str); 4] = [
        ("door_venn_crt_eye", "33 ENTRANCE (5'9\" EYE): VENN CRT SHOPFRONT", "k_venn_crt"),
        ("door_church_eye", "34 ENTRANCE (5'9\" EYE): ST JUDE CHURCH PORTAL", "k_tithe_church"),
        ("door_spindle_eye", "35 ENTRANCE (5'9\" EYE): SPINDLE MILL INDUSTRIAL", "k_spindle_mill"),
        ("door_ward_house_eye", "36 ENTRANCE (5'9\" EYE): WARD CUT HOUSE DOOR", "k_ward_cottage"),
    ];
    for (sname, slabel, bid) in door_specs {
        if let Some(b) = find_bldg(bid) {
            shots.push(make_door_shot(sname, slabel, b));
        }
    }

    // 37. High-angle West-looking audit of Bridge C0 (exact user viewpoint: BOTH joins + canal mouth + north quay!)
    shots.push(ShotSpec {
        name: "bridge_c0_aerial_west".into(),
        label: "37 BRIDGE C0 AERIAL: BOTH JOINS & CANAL MOUTH AUDIT".into(),
        eye: [34.0, 27.0, -45.0],
        target: [-10.0, 1.5, -55.0],
        fov_deg: 54.0,
        show_roofs: true,
        show_markers: false,
        cut_y: 80.0,
        lighting: 1,
    });
    // 38. Aerial audit of Scale Diner triangular wedge plot (verifying zero building overhang over sidewalks!)
    if let Some(diner) = find_bldg("k_scale_diner") {
        let cx = diner.world_bounds.cx;
        let cz = diner.world_bounds.cz;
        shots.push(ShotSpec {
            name: "scale_diner_wedge".into(),
            label: "38 SCALE DINER WEDGE PLOT FIT AUDIT".into(),
            eye: [cx + 22.0, 24.0, cz - 24.0],
            target: [cx, 2.0, cz],
            fov_deg: 52.0,
            show_roofs: true,
            show_markers: false,
            cut_y: 80.0,
            lighting: 1,
        });
    }

    shots
}

fn write_ppm(path: &Path, rgb: &[u8], w: usize, h: usize) -> Result<(), String> {
    let mut out = format!("P6\n{} {}\n255\n", w, h).into_bytes();
    out.extend_from_slice(rgb);
    std::fs::write(path, out).map_err(|e| format!("write {}: {}", path.display(), e))
}

/// Stamp a high-contrast dark label bar + crisp 2× scaled 5×7 bitmap text into the top-left corner.
fn stamp_banner(rgb: &mut [u8], w: usize, h: usize, text: &str) {
    let bar_h = 26usize.min(h);
    let bar_w = ((text.len() * 12 + 18).min(w)).max(120.min(w));
    for y in 0..bar_h {
        for x in 0..bar_w {
            let i = (y * w + x) * 3;
            rgb[i] = (rgb[i] as u16 / 4) as u8;
            rgb[i + 1] = (rgb[i + 1] as u16 / 4 + 4) as u8;
            rgb[i + 2] = (rgb[i + 2] as u16 / 4 + 8) as u8;
        }
    }
    let mut cx = 9usize;
    for ch in text.chars() {
        let g = glyph_5x7(ch.to_ascii_uppercase());
        for (ry, row) in g.iter().enumerate() {
            for rx in 0..5usize {
                if (row >> (4 - rx)) & 1 != 0 {
                    for sy in 0..2usize {
                        for sx in 0..2usize {
                            let px = cx + rx * 2 + sx;
                            let py = 6 + ry * 2 + sy;
                            if px < w && py < h {
                                let i = (py * w + px) * 3;
                                rgb[i] = 242;
                                rgb[i + 1] = 248;
                                rgb[i + 2] = 255;
                            }
                        }
                    }
                }
            }
        }
        cx += 12;
        if cx + 10 >= w {
            break;
        }
    }
}

pub(crate) fn glyph_5x7(c: char) -> [u8; 7] {
    match c {
        'A' => [0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001],
        'B' => [0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110],
        'C' => [0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110],
        'D' => [0b11100, 0b10010, 0b10001, 0b10001, 0b10001, 0b10010, 0b11100],
        'E' => [0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111],
        'F' => [0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000],
        'G' => [0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01110],
        'H' => [0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001],
        'I' => [0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110],
        'J' => [0b00111, 0b00010, 0b00010, 0b00010, 0b10010, 0b10010, 0b01100],
        'K' => [0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001],
        'L' => [0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111],
        'M' => [0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001],
        'N' => [0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001],
        'O' => [0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110],
        'P' => [0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000],
        'Q' => [0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101],
        'R' => [0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001],
        'S' => [0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110],
        'T' => [0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100],
        'U' => [0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110],
        'V' => [0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100],
        'W' => [0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001],
        'X' => [0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001],
        'Y' => [0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100],
        'Z' => [0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111],
        '0' => [0b01110, 0b10011, 0b10101, 0b10101, 0b11001, 0b10001, 0b01110],
        '1' => [0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110],
        '2' => [0b01110, 0b10001, 0b00001, 0b00110, 0b01000, 0b10000, 0b11111],
        '3' => [0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110],
        '4' => [0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010],
        '5' => [0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110],
        '6' => [0b01110, 0b10000, 0b11110, 0b10001, 0b10001, 0b10001, 0b01110],
        '7' => [0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000],
        '8' => [0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110],
        '9' => [0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00001, 0b01110],
        ':' => [0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b00000],
        '-' => [0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000],
        '+' => [0b00000, 0b00100, 0b00100, 0b11111, 0b00100, 0b00100, 0b00000],
        '.' => [0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b01100, 0b01100],
        ',' => [0b00000, 0b00000, 0b00000, 0b00000, 0b00100, 0b00100, 0b01000],
        '(' => [0b00010, 0b00100, 0b01000, 0b01000, 0b01000, 0b00100, 0b00010],
        ')' => [0b01000, 0b00100, 0b00010, 0b00010, 0b00010, 0b00100, 0b01000],
        '&' => [0b01100, 0b10010, 0b10100, 0b01000, 0b10101, 0b10010, 0b01101],
        '\'' => [0b00100, 0b00100, 0b01000, 0b00000, 0b00000, 0b00000, 0b00000],
        '"' => [0b01010, 0b01010, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000],
        '/' => [0b00001, 0b00010, 0b00010, 0b00100, 0b01000, 0b01000, 0b10000],
        _ => [0b00000; 7],
    }
}

/// Comprehensive 12-Zone Exterior + Interior 3D Visual & Geometric Audit Harness.
/// Generates every concrete `PlotType` on a realistic sloped block bordered by outer arterial roads
/// (plus harbour canal for `WaterfrontDock` & outer east footpath for pavement-merge coverage),
/// measures 15 structural/exterior/interior defect metrics, and renders 8 native Apple Metal 3D frames
/// (6 Exterior + 2 Interior) per zone into labelled `1920x2400` PNG contact sheets + individual PNGs!
pub fn run_audit_12_zones(root: &Path, out_dir: &Path) -> Result<(), String> {
    use crate::catalogue::CELL_SIZE;
    use crate::road_solver::{point_in_poly, pt_seg_dist, JoinAssetKind};
    use crate::trace_vectorizer::PlotType;
    use crate::wfc_solver::world_to_local_xf;

    std::fs::create_dir_all(out_dir).map_err(|e| e.to_string())?;
    let assets = AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .map_err(|e| format!("load asset-pack.bin: {}", e))?;

    let all_types: [(usize, &str, PlotType); 12] = [
        (1, "commercial", PlotType::Commercial),
        (2, "res_terrace", PlotType::ResidentialTerrace),
        (3, "res_semi", PlotType::ResidentialSemi),
        (4, "res_suburban", PlotType::ResidentialSuburban),
        (5, "gated_community", PlotType::GatedCommunity),
        (6, "apartments", PlotType::Apartments),
        (7, "industrial", PlotType::Industrial),
        (8, "waterfront_dock", PlotType::WaterfrontDock),
        (9, "civic_religious", PlotType::CivicReligious),
        (10, "forecourt_transit", PlotType::ForecourtTransit),
        (11, "carpark", PlotType::CarPark),
        (12, "common_park", PlotType::CommonPark),
    ];

    let mut report_lines: Vec<String> = Vec::new();
    report_lines.push(
        "IDX | ZONE                | BLDGS | DOORS | PROPS | DPATHS | JOINS(X/M/H) | TIGHT_W | W_HIT_RD | W_HIT_B | W_BLK_D | ORPH_G | IPROP_DOOR | FLOOR_OVL | ENDCAP_LOT | TRIS | NANS"
            .into(),
    );
    report_lines.push("-".repeat(185));

    let (sw, sh) = (960u32, 600u32);

    for &(idx, slug, ptype) in &all_types {
        let sc = zone_scene(ptype, 42 + idx as u32 * 13);
        let solved = solve_scene(&sc);
        let verts = build_scene_mesh(&sc, &solved, &assets);

        // =========================================================================
        // 15-METRIC AUTOMATED EXTERIOR + INTERIOR DIAGNOSTICS
        // =========================================================================
        let nans = verts
            .iter()
            .filter(|v| !v.pos[0].is_finite() || !v.pos[1].is_finite() || !v.pos[2].is_finite())
            .count();
        let total_cells: usize = solved.buildings.iter().map(|b| b.cells.len()).sum();
        let total_doors: usize = solved
            .buildings
            .iter()
            .map(|b| b.edges.iter().filter(|e| e.has_door || e.module == "roller_shutter").count())
            .sum();
        let total_iprops: usize = solved.buildings.iter().map(|b| b.interior_props.len()).sum();

        let xover_n = solved.road_network.join_assets.iter().filter(|j| j.kind == JoinAssetKind::DrivewayCrossover).count();
        let mouth_n = solved.road_network.join_assets.iter().filter(|j| j.kind == JoinAssetKind::AlleySidewalkMouth).count();
        let hub_n = solved.road_network.join_assets.iter().filter(|j| j.kind == JoinAssetKind::PathIntersection).count();

        // Collect all solid wall segments & gates from M2 `resolved_walls` (exact rendered & collision walls!)
        let is_gate_wt = |wt: &str| {
            matches!(wt, "garden_gate" | "iron_gate" | "yard_gate" | "brick_arch_entry" | "gate_entry")
        };
        let mut wall_segs: Vec<([f32; 2], [f32; 2], String)> = Vec::new();
        let mut gate_segs: Vec<([f32; 2], [f32; 2], String)> = Vec::new();
        for rw in &solved.urban.resolved_walls {
            if (rw.bx - rw.ax).hypot(rw.bz - rw.az) < 0.35 {
                continue;
            }
            if is_gate_wt(&rw.wall_type) {
                gate_segs.push(([rw.ax, rw.az], [rw.bx, rw.bz], rw.wall_type.clone()));
            } else {
                wall_segs.push(([rw.ax, rw.az], [rw.bx, rw.bz], rw.wall_type.clone()));
            }
        }
        let physical=crate::audit::inspect(&sc,&solved);
        let orphan_gates=physical.issues.iter().filter(|q|q.kind=="gate seam").count();

        // Metric A: Tight parallel wall corridors (< 2.85m)
        let mut tight_w = 0usize;
        for i in 0..wall_segs.len() {
            let (a0, a1, _) = &wall_segs[i];
            let al = (a1[0] - a0[0]).hypot(a1[1] - a0[1]).max(1e-4);
            let ad = [(a1[0] - a0[0]) / al, (a1[1] - a0[1]) / al];
            let am = [0.5 * (a0[0] + a1[0]), 0.5 * (a0[1] + a1[1])];
            for j in (i + 1)..wall_segs.len() {
                let (b0, b1, _) = &wall_segs[j];
                let bl = (b1[0] - b0[0]).hypot(b1[1] - b0[1]).max(1e-4);
                let bd = [(b1[0] - b0[0]) / bl, (b1[1] - b0[1]) / bl];
                let par = (ad[0] * bd[0] + ad[1] * bd[1]).abs();
                if par < 0.78 {
                    continue;
                }
                let bm = [0.5 * (b0[0] + b1[0]), 0.5 * (b0[1] + b1[1])];
                // Must overlap longitudinally (not end-to-end collinear segments!)
                let proj_a0 = (b0[0] - a0[0]) * ad[0] + (b0[1] - a0[1]) * ad[1];
                let proj_a1 = (b1[0] - a0[0]) * ad[0] + (b1[1] - a0[1]) * ad[1];
                let ov_lo = proj_a0.min(proj_a1).max(0.0);
                let ov_hi = proj_a0.max(proj_a1).min(al);
                if ov_hi - ov_lo < 1.2 {
                    continue;
                }
                let d1 = pt_seg_dist(am[0], am[1], b0[0], b0[1], b1[0], b1[1]);
                let d2 = pt_seg_dist(bm[0], bm[1], a0[0], a0[1], a1[0], a1[1]);
                let d = d1.min(d2);
                if d > 0.35 && d < 2.85 {
                    tight_w += 1;
                }
            }
        }

        // Metric B: Walls overlapping vehicular road carriageway (tarmac)
        let mut w_hit_rd = 0usize;
        for (a, b, _) in &wall_segs {
            let m = [0.5 * (a[0] + b[0]), 0.5 * (a[1] + b[1])];
            let hits = solved.road_network.roads.iter().any(|r| {
                !r.is_pavement_band
                    && (1..r.pts.len()).any(|k| {
                        pt_seg_dist(m[0], m[1], r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1])
                            < r.half_w - 0.15
                    })
            });
            if hits {
                w_hit_rd += 1;
            }
        }

        // Metric C: Walls penetrating building interiors
        let mut w_hit_b = 0usize;
        for (a, b, _) in &wall_segs {
            let m = [0.5 * (a[0] + b[0]), 0.5 * (a[1] + b[1])];
            let inside = solved.buildings.iter().any(|bl| {
                let lp = world_to_local_xf(&bl.xform, m[0], m[1]);
                lp[0] > bl.bounds.x0 + 0.35
                    && lp[0] < bl.bounds.x1 - 0.35
                    && lp[1] > bl.bounds.z0 + 0.35
                    && lp[1] < bl.bounds.z1 - 0.35
            });
            if inside {
                w_hit_b += 1;
            }
        }

        // Metric D: Walls crossing within 1.25m in front of an exterior door!
        let mut w_blk_d = 0usize;
        for bl in &solved.buildings {
            let cs = bl.xform.angle.cos();
            let sn = bl.xform.angle.sin();
            for e in &bl.edges {
                if !e.has_door && e.module != "roller_shutter" {
                    continue;
                }
                let dp = local_to_world_xf(&bl.xform, e.wx, e.wz);
                let nx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
                let nz = -e.dir.dx as f32 * sn + e.dir.dz as f32 * cs;
                let out_pt = [dp[0] + nx * 1.0, dp[1] + nz * 1.0];
                if wall_segs
                    .iter()
                    .any(|(a, b, _)| pt_seg_dist(out_pt[0], out_pt[1], a[0], a[1], b[0], b[1]) < 0.85)
                {
                    w_blk_d += 1;
                }
            }
        }

        // Metric E: Building corners intruding into vehicular road tarmac!
        let mut b_hit_rd = 0usize;
        for bl in &solved.buildings {
            let cs = [
                local_to_world_xf(&bl.xform, bl.bounds.x0 + 0.1, bl.bounds.z0 + 0.1),
                local_to_world_xf(&bl.xform, bl.bounds.x1 - 0.1, bl.bounds.z0 + 0.1),
                local_to_world_xf(&bl.xform, bl.bounds.x1 - 0.1, bl.bounds.z1 - 0.1),
                local_to_world_xf(&bl.xform, bl.bounds.x0 + 0.1, bl.bounds.z1 - 0.1),
            ];
            let hits = cs.iter().any(|p| {
                solved.road_network.roads.iter().any(|r| {
                    !r.is_pavement_band
                        && (1..r.pts.len()).any(|k| {
                            pt_seg_dist(p[0], p[1], r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1])
                                < r.half_w + 0.1
                        })
                })
            });
            if hits {
                b_hit_rd += 1;
            }
        }

        // Metrics F/G/H: Interior prop checks (door blockage, prop-prop overlap, wall-prop floating mid-room)
        let mut iprop_door = 0usize;
        let mut iprop_ovl = 0usize;
        let mut iprop_mid = 0usize;
        let mut max_drop = 0.0f32;
        for bl in &solved.buildings {
            max_drop = max_drop.max((bl.base_y - bl.min_ground_y).max(0.0));
            let doors_w: Vec<[f32; 2]> = bl
                .edges
                .iter()
                .filter(|e| e.has_door || e.module == "roller_shutter")
                .map(|e| local_to_world_xf(&bl.xform, e.wx, e.wz))
                .collect();
            let part_doors_w: Vec<[f32; 2]> = bl
                .partitions
                .iter()
                .filter(|p| p.has_door)
                .map(|p| local_to_world_xf(&bl.xform, p.wx, p.wz))
                .collect();
            for (pi, pr) in bl.interior_props.iter().enumerate() {
                // Skip ceiling fixtures (y > base_y + 1.8)
                if pr.y > bl.base_y + 1.8 {
                    continue;
                }
                if doors_w
                    .iter()
                    .chain(part_doors_w.iter())
                    .any(|d| (d[0] - pr.wx).hypot(d[1] - pr.wz) < 1.05)
                {
                    iprop_door += 1;
                }
                for pj in (pi + 1)..bl.interior_props.len() {
                    let o = &bl.interior_props[pj];
                    // True same-level floor collision (ignores intentional tabletop loot stacked on desks at y >= 0.55m!)
                    if (o.y - pr.y).abs() > 0.35 {
                        continue;
                    }
                    let rad = 0.28 * (pr.bounds[0].min(pr.bounds[2]) * pr.scale + o.bounds[0].min(o.bounds[2]) * o.scale);
                    if (o.wx - pr.wx).hypot(o.wz - pr.wz) < rad.clamp(0.30, 0.65) {
                        iprop_ovl += 1;
                    }
                }
                // Check if non-centerpiece floor prop is stranded > 1.1m from every exterior/partition wall
                let lp = world_to_local_xf(&bl.xform, pr.wx, pr.wz);
                let d_ext = (lp[0] - bl.bounds.x0)
                    .abs()
                    .min((bl.bounds.x1 - lp[0]).abs())
                    .min((lp[1] - bl.bounds.z0).abs())
                    .min((bl.bounds.z1 - lp[1]).abs());
                let d_part = bl
                    .partitions
                    .iter()
                    .map(|pt| (lp[0] - pt.wx).hypot(lp[1] - pt.wz))
                    .fold(f32::INFINITY, f32::min);
                if d_ext.min(d_part) > 1.25 && !pr.is_loot {
                    iprop_mid += 1;
                }
            }
        }

        // Metric I: Stray road end-caps inside carparks/yards
        let endcap_lot = solved
            .road_network
            .end_caps
            .iter()
            .filter(|ec| {
                solved.road_network.closed_zones.iter().any(|cz| {
                    matches!(cz.ground_type.as_str(), "carpark" | "concrete_yard" | "industrial_yard" | "dock_apron")
                        && point_in_poly(ec.cx, ec.cz, &cz.pts)
                })
            })
            .count();

        let _ = (total_cells, b_hit_rd, iprop_mid, max_drop);
        let line = format!(
            "{:02}  | {:<19} | {:>5} | {:>5} | {:>5} | {:>6} | {:>2}/{:>2}/{:>2}     | {:>7} | {:>8} | {:>7} | {:>7} | {:>6} | {:>10} | {:>9} | {:>10} | {:>6} | {:>4}",
            idx,
            ptype.label(),
            solved.buildings.len(),
            total_doors,
            total_iprops,
            solved.urban.door_paths.len(),
            xover_n,
            mouth_n,
            hub_n,
            tight_w,
            w_hit_rd,
            w_hit_b,
            w_blk_d,
            orphan_gates,
            iprop_door,
            iprop_ovl,
            endcap_lot,
            verts.len() / 3,
            nans
        );
        println!("{}", line);
        report_lines.push(line);

        // =========================================================================
        // BUILD 8 TARGETED EXTERIOR + INTERIOR CAMERA ANGLES FOR THIS ZONE
        // =========================================================================
        let gnd = |x: f32, z: f32| -> f32 { solved.terrain.height(x, z).max(0.05) };
        let mut shots: Vec<ShotSpec> = Vec::with_capacity(8);

        // 01: High Aerial Overview SW -> NE (Roofs ON, Daylight)
        shots.push(ShotSpec {
            name: "01_aerial_sw".into(),
            label: format!("01 {} - AERIAL SW->NE (ROOFS ON)", ptype.short_tag()),
            eye: [-62.0, gnd(-62.0, 56.0) + 46.0, 56.0],
            target: [0.0, gnd(0.0, 0.0) + 1.5, 0.0],
            fov_deg: 52.0,
            show_roofs: true,
            show_markers: false,
            cut_y: 80.0,
            lighting: 0,
        });

        // 02: Opposite Aerial Overview NE -> SW (Roofs ON, Daylight)
        shots.push(ShotSpec {
            name: "02_aerial_ne".into(),
            label: format!("02 {} - AERIAL NE->SW (REAR & JOINS)", ptype.short_tag()),
            eye: [62.0, gnd(62.0, -54.0) + 44.0, -54.0],
            target: [0.0, gnd(0.0, 0.0) + 1.5, 0.0],
            fov_deg: 52.0,
            show_roofs: true,
            show_markers: false,
            cut_y: 80.0,
            lighting: 0,
        });

        // 03: Street Join Close-Up (DrivewayCrossover > AlleySidewalkMouth > North Street Kerb)
        let join_primary = solved
            .road_network
            .join_assets
            .iter()
            .find(|j| j.kind == JoinAssetKind::DrivewayCrossover)
            .or_else(|| solved.road_network.join_assets.iter().find(|j| j.kind == JoinAssetKind::AlleySidewalkMouth))
            .or_else(|| solved.road_network.join_assets.first());
        if let Some(ja) = join_primary {
            let ex = ja.cx + ja.dx * 11.5 - ja.dz * 4.5;
            let ez = ja.cz + ja.dz * 11.5 + ja.dx * 4.5;
            let jtag = match ja.kind {
                JoinAssetKind::DrivewayCrossover => "DRIVEWAY CROSSOVER JOIN",
                JoinAssetKind::AlleySidewalkMouth => "ALLEY SIDEWALK MOUTH JOIN",
                JoinAssetKind::PathIntersection => "PATH INTERSECTION HUB",
            };
            shots.push(ShotSpec {
                name: "03_street_join".into(),
                label: format!("03 {} - {} (EYE)", ptype.short_tag(), jtag),
                eye: [ex, gnd(ex, ez) + 3.2, ez],
                target: [ja.cx - ja.dx * 1.5, gnd(ja.cx, ja.cz) + 0.5, ja.cz - ja.dz * 1.5],
                fov_deg: 54.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        } else {
            shots.push(ShotSpec {
                name: "03_street_join".into(),
                label: format!("03 {} - FRONT STREET & KERB (5'9\" EYE)", ptype.short_tag()),
                eye: [-34.0, gnd(-34.0, -43.0) + 2.4, -43.0],
                target: [12.0, gnd(12.0, -24.0) + 2.0, -24.0],
                fov_deg: 56.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        }

        // 04: Mid-Block Interior Circulation (Alley / Carpark Aisle / Courtyard / Park / Quay at 5'9" eye height!)
        let mid_road = solved
            .road_network
            .roads
            .iter()
            .find(|r| !r.uid.starts_with("rd_") && r.pts.len() >= 2);
        let mid_cp = solved
            .road_network
            .closed_zones
            .iter()
            .find(|cz| matches!(cz.ground_type.as_str(), "carpark" | "common_plaza" | "dock_apron" | "park"))
            .or_else(|| solved.road_network.closed_zones.iter().find(|cz| !cz.gt.water));
        if let Some(mr) = mid_road {
            let p0 = mr.pts[0];
            let p1 = *mr.pts.last().unwrap();
            let dx = p1[0] - p0[0];
            let dz = p1[1] - p0[1];
            let l = dx.hypot(dz).max(1.0);
            let ux = dx / l;
            let uz = dz / l;
            let ex = p0[0] + ux * (l * 0.18);
            let ez = p0[1] + uz * (l * 0.18);
            let tx = p0[0] + ux * (l * 0.85);
            let tz = p0[1] + uz * (l * 0.85);
            shots.push(ShotSpec {
                name: "04_mid_circulation".into(),
                label: format!("04 {} - INTERIOR ALLEY/ROAD CORRIDOR (5'9\")", ptype.short_tag()),
                eye: [ex, gnd(ex, ez) + 1.85, ez],
                target: [tx, gnd(tx, tz) + 1.4, tz],
                fov_deg: 60.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        } else if let Some(cz) = mid_cp {
            let (mut cx, mut cz_c) = (0.0f32, 0.0f32);
            for p in &cz.pts {
                cx += p[0];
                cz_c += p[1];
            }
            cx /= cz.pts.len().max(1) as f32;
            cz_c /= cz.pts.len().max(1) as f32;
            let ex = cx - 14.0;
            let ez = cz_c - 10.0;
            shots.push(ShotSpec {
                name: "04_mid_circulation".into(),
                label: format!("04 {} - {} EYE-LEVEL", ptype.short_tag(), cz.ground_type.to_uppercase()),
                eye: [ex, gnd(ex, ez) + 2.4, ez],
                target: [cx + 8.0, gnd(cx + 8.0, cz_c + 6.0) + 1.0, cz_c + 6.0],
                fov_deg: 58.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        } else {
            shots.push(ShotSpec {
                name: "04_mid_circulation".into(),
                label: format!("04 {} - MID-BLOCK EYE-LEVEL", ptype.short_tag()),
                eye: [-18.0, gnd(-18.0, 0.0) + 2.2, 0.0],
                target: [18.0, gnd(18.0, 0.0) + 1.5, 0.0],
                fov_deg: 58.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        }

        // 05: Seams, Gates, Fences & Secondary Join Close-Up (sampled from M2 `resolved_walls`!)
        let gate_wall = solved.urban.resolved_walls.iter().find(|w| is_gate_wt(&w.wall_type));
        let join_secondary = solved.road_network.join_assets.get(1);
        if let Some(gw) = gate_wall {
            let a = [gw.ax, gw.az];
            let b = [gw.bx, gw.bz];
            let mx = 0.5 * (a[0] + b[0]);
            let mz = 0.5 * (a[1] + b[1]);
            let dx = b[0] - a[0];
            let dz = b[1] - a[1];
            let l = dx.hypot(dz).max(1e-3);
            let nx = -dz / l;
            let nz = dx / l;
            let ex = mx + nx * 7.8 + (dx / l) * 2.5;
            let ez = mz + nz * 7.8 + (dz / l) * 2.5;
            shots.push(ShotSpec {
                name: "05_seams_gates".into(),
                label: format!("05 {} - GATE & WALL SEAM ({})", ptype.short_tag(), gw.wall_type.to_uppercase()),
                eye: [ex, gnd(ex, ez) + 2.4, ez],
                target: [mx, gnd(mx, mz) + 1.1, mz],
                fov_deg: 54.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        } else if let Some(j2) = join_secondary {
            let ex = j2.cx + j2.dx * 10.0 + j2.dz * 4.5;
            let ez = j2.cz + j2.dz * 10.0 - j2.dx * 4.5;
            shots.push(ShotSpec {
                name: "05_seams_gates".into(),
                label: format!("05 {} - SECONDARY JOIN & KERB SEAM", ptype.short_tag()),
                eye: [ex, gnd(ex, ez) + 2.8, ez],
                target: [j2.cx, gnd(j2.cx, j2.cz) + 0.5, j2.cz],
                fov_deg: 54.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        } else {
            shots.push(ShotSpec {
                name: "05_seams_gates".into(),
                label: format!("05 {} - EAST CORNER & BOUNDARY SEAM", ptype.short_tag()),
                eye: [48.0, gnd(48.0, 28.0) + 4.5, 28.0],
                target: [18.0, gnd(18.0, 8.0) + 1.2, 8.0],
                fov_deg: 56.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        }

        // Helper: find an accessible building for facade & interior inspection
        let acc_bldgs: Vec<&SolvedBuilding> = solved
            .buildings
            .iter()
            .filter(|b| b.structure.is_none() && !b.spec.non_accessible && !b.cells.is_empty())
            .collect();

        // 06: Hero Building Entrance / Facade Detail (5'9" eye height!)
        if let Some(b0) = acc_bldgs.first() {
            let door_edge = b0
                .edges
                .iter()
                .find(|e| (e.has_door || e.module == "roller_shutter") && e.dir.dx == b0.street_dir.dx && e.dir.dz == b0.street_dir.dz)
                .or_else(|| b0.edges.iter().find(|e| e.has_door || e.module == "roller_shutter"));
            if let Some(e) = door_edge {
                let dp = local_to_world_xf(&b0.xform, e.wx, e.wz);
                let cs = b0.xform.angle.cos();
                let sn = b0.xform.angle.sin();
                let nx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
                let nz = -e.dir.dx as f32 * sn + e.dir.dz as f32 * cs;
                let tx = -nz;
                let tz = nx;
                let ex = dp[0] + nx * 6.5 + tx * 2.2;
                let ez = dp[1] + nz * 6.5 + tz * 2.2;
                shots.push(ShotSpec {
                    name: "06_hero_entrance".into(),
                    label: format!("06 {} - ENTRANCE/FACADE ({})", ptype.short_tag(), b0.spec.id.to_uppercase()),
                    eye: [ex, gnd(ex, ez).max(b0.base_y) + 1.75, ez],
                    target: [dp[0], b0.base_y + 1.5, dp[1]],
                    fov_deg: 56.0,
                    show_roofs: true,
                    show_markers: false,
                    cut_y: 80.0,
                    lighting: 0,
                });
            } else {
                shots.push(ShotSpec {
                    name: "06_hero_entrance".into(),
                    label: format!("06 {} - HERO FACADE ({})", ptype.short_tag(), b0.spec.id.to_uppercase()),
                    eye: [b0.world_bounds.cx + 8.0, b0.base_y + 2.4, b0.world_bounds.z1 + 8.0],
                    target: [b0.world_bounds.cx, b0.base_y + 2.0, b0.world_bounds.cz],
                    fov_deg: 56.0,
                    show_roofs: true,
                    show_markers: false,
                    cut_y: 80.0,
                    lighting: 0,
                });
            }
        } else {
            // 0-building zone (CarPark / CommonPark): inspect South-East boundary & props!
            shots.push(ShotSpec {
                name: "06_zone_detail_1".into(),
                label: format!("06 {} - ZONE INTERIOR DETAIL (EYE)", ptype.short_tag()),
                eye: [-22.0, gnd(-22.0, -16.0) + 2.8, -16.0],
                target: [14.0, gnd(14.0, 12.0) + 1.0, 12.0],
                fov_deg: 58.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        }

        // Helper: safe interior room camera placed inside an actual occupied cell corner aiming diagonally across!
        let make_room_cam = |b: &SolvedBuilding, use_roofs: bool, flip_corner: bool, shot_name: &str, title: &str| -> ShotSpec {
            // Pick min-corner cell (or max-corner cell if flipped) so camera is GUARANTEED inside a real cell!
            let c_start = if flip_corner {
                b.cells.iter().max_by_key(|c| c.gx + c.gz).unwrap()
            } else {
                b.cells.iter().min_by_key(|c| c.gx + c.gz).unwrap()
            };
            let c_end = if flip_corner {
                b.cells.iter().min_by_key(|c| c.gx + c.gz).unwrap()
            } else {
                b.cells.iter().max_by_key(|c| c.gx + c.gz).unwrap()
            };
            let sx = (c_start.gx as f32 + if flip_corner { 0.80 } else { 0.20 }) * CELL_SIZE;
            let sz = (c_start.gz as f32 + if flip_corner { 0.80 } else { 0.20 }) * CELL_SIZE;
            let tx = (c_end.gx as f32 + if flip_corner { 0.25 } else { 0.75 }) * CELL_SIZE;
            let tz = (c_end.gz as f32 + if flip_corner { 0.25 } else { 0.75 }) * CELL_SIZE;
            let pe = local_to_world_xf(&b.xform, sx, sz);
            let mut pt = local_to_world_xf(&b.xform, tx, tz);
            // If 1x1 cell, aim across the same cell
            if (pt[0] - pe[0]).hypot(pt[1] - pe[1]) < 0.8 {
                pt = local_to_world_xf(&b.xform, (c_start.gx as f32 + 0.75) * CELL_SIZE, (c_start.gz as f32 + 0.75) * CELL_SIZE);
            }
            if use_roofs {
                // Full interior eye/corner shot WITH roofs & ceilings ON (checks ceiling lamps, doors, wall seams!)
                let eye_h = (b.style.story_height - 0.65).clamp(1.75, 2.35);
                ShotSpec {
                    name: shot_name.into(),
                    label: title.into(),
                    eye: [pe[0], b.base_y + eye_h, pe[1]],
                    target: [pt[0], b.base_y + 1.05, pt[1]],
                    fov_deg: 78.0,
                    show_roofs: true,
                    show_markers: false,
                    cut_y: 80.0,
                    lighting: 0,
                }
            } else {
                // Architectural cutaway (Roofs OFF, cut right below ceiling at base_y + 2.72m!)
                // Positioned slightly above & outside the corner looking into the entire floorplan!
                let dx = pt[0] - pe[0];
                let dz = pt[1] - pe[1];
                let l = dx.hypot(dz).max(1.0);
                let ex = pe[0] - (dx / l) * 3.8;
                let ez = pe[1] - (dz / l) * 3.8;
                let mid = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz);
                ShotSpec {
                    name: shot_name.into(),
                    label: title.into(),
                    eye: [ex, b.base_y + 7.5, ez],
                    target: [mid[0], b.base_y + 0.6, mid[1]],
                    fov_deg: 62.0,
                    show_roofs: false,
                    show_markers: false,
                    cut_y: b.base_y + 2.72,
                    lighting: 0,
                }
            }
        };

        // 07: Interior #1 (Roofs ON — checks ceiling lights, walls, doors, windows, furniture!)
        // 08: Interior #2 / Floorplan Cutaway (Roofs OFF — checks full room layout, prop placement & doorway clearance!)
        if let Some(b0) = acc_bldgs.first() {
            shots.push(make_room_cam(
                b0,
                true,
                false,
                "07_interior_closed",
                &format!("07 {} - INTERIOR ROOF ON ({})", ptype.short_tag(), b0.spec.id.to_uppercase()),
            ));
            let b1 = acc_bldgs
                .iter()
                .find(|b| b.spec.id != b0.spec.id)
                .or_else(|| acc_bldgs.get(1))
                .copied()
                .unwrap_or(*b0);
            shots.push(make_room_cam(
                b1,
                false,
                b1.id == b0.id,
                "08_interior_cutaway",
                &format!("08 {} - INTERIOR CUTAWAY ({})", ptype.short_tag(), b1.spec.id.to_uppercase()),
            ));
        } else {
            // 0-building zones (CarPark / CommonPark): low close-ups of bays/aisles/props & opposite street join!
            shots.push(ShotSpec {
                name: "07_detail_west".into(),
                label: format!("07 {} - WEST BOUNDARY & PROPS", ptype.short_tag()),
                eye: [-44.0, gnd(-44.0, 12.0) + 3.2, 12.0],
                target: [-4.0, gnd(-4.0, -4.0) + 0.8, -4.0],
                fov_deg: 56.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
            shots.push(ShotSpec {
                name: "08_detail_topdown".into(),
                label: format!("08 {} - NEAR-VERTICAL LAYOUT CHECK", ptype.short_tag()),
                eye: [0.0, gnd(0.0, 0.0) + 62.0, 16.0],
                target: [0.0, gnd(0.0, 0.0), 0.0],
                fov_deg: 64.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        }

        // Only move the close-up camera when its sightline is obstructed.
        for shot in &mut shots {
            if shot.name=="05_seams_gates" || shot.name=="06_hero_entrance"{
                clear_sightline(shot,&solved);
            }
        }
        let mut frames = render_shots_offscreen(&verts, &shots, sw, sh)?;
        let zone_dir = out_dir.join(format!("{:02}_{}", idx, slug));
        std::fs::create_dir_all(&zone_dir).map_err(|e| e.to_string())?;
        for (shot, rgb) in shots.iter().zip(frames.iter_mut()) {
            stamp_banner(rgb, sw as usize, sh as usize, &shot.label);
            let p = zone_dir.join(format!("{}.png", shot.name));
            crate::app::write_png_rgb(&p, sw, sh, rgb).map_err(|e| e.to_string())?;
        }

        // Stitch crisp 2x4 labelled contact sheet (`1920x2400` PNG) — all 8 views of this zone!
        let bw = sw as usize * 2;
        let bh = sh as usize * 4;
        let mut sheet = vec![16u8; bw * bh * 3];
        for (q, src) in frames.iter().enumerate().take(8) {
            let ox = (q % 2) * sw as usize;
            let oy = (q / 2) * sh as usize;
            for y in 0..sh as usize {
                let s0 = y * sw as usize * 3;
                let d0 = ((oy + y) * bw + ox) * 3;
                sheet[d0..d0 + sw as usize * 3].copy_from_slice(&src[s0..s0 + sw as usize * 3]);
            }
        }
        // Subtle 2px dividers between panels
        for row in 1..4 {
            for x in 0..bw {
                for dy in 0..2 {
                    let i = ((row * sh as usize - 1 + dy) * bw + x) * 3;
                    sheet[i..i + 3].copy_from_slice(&[24, 30, 42]);
                }
            }
        }
        for y in 0..bh {
            for dx in 0..2 {
                let i = (y * bw + (sw as usize - 1 + dx)) * 3;
                sheet[i..i + 3].copy_from_slice(&[24, 30, 42]);
            }
        }
        let sheet_path = out_dir.join(format!("sheet_{:02}_{}.png", idx, slug));
        crate::app::write_png_rgb(&sheet_path, bw as u32, bh as u32, &sheet).map_err(|e| e.to_string())?;
    }

    std::fs::write(out_dir.join("metrics.txt"), report_lines.join("\n") + "\n").map_err(|e| e.to_string())?;
    println!("12-Zone Visual Audit complete! Contact sheets + metrics written to {}", out_dir.display());
    Ok(())
}

/// Round-2 Deep Feature & Join Microscope Audit (`--audit-joins <out_dir>`).
/// Constructs targeted stress-test scenes + live `kestrel.json` and shoots 64 ultra-close forensic
/// Native Apple Metal 3D angles across 8 themed contact sheets covering EVERY architectural feature
/// and EVERY join type in Dead Current World Studio!
pub fn run_audit_features_and_joins(root: &Path, out_dir: &Path) -> Result<(), String> {
    use crate::catalogue::CELL_SIZE;
    use crate::model::{key_of, BuildingTransform, CellData, Pt2, Scene, Stroke, TerrainNode, WallStroke};
    use crate::road_solver::JoinAssetKind;

    std::fs::create_dir_all(out_dir).map_err(|e| e.to_string())?;
    let assets = AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .map_err(|e| format!("load asset-pack.bin: {}", e))?;

    let (sw, sh) = (960u32, 600u32);
    let write_sheet = |sheet_name: &str, shots: &[ShotSpec], verts: &[crate::mesh_builder::Vertex]| -> Result<(), String> {
        let mut frames = render_shots_offscreen(verts, shots, sw, sh)?;
        let sub_dir = out_dir.join(sheet_name);
        std::fs::create_dir_all(&sub_dir).map_err(|e| e.to_string())?;
        for (shot, rgb) in shots.iter().zip(frames.iter_mut()) {
            stamp_banner(rgb, sw as usize, sh as usize, &shot.label);
            crate::app::write_png_rgb(&sub_dir.join(format!("{}.png", shot.name)), sw, sh, rgb)
                .map_err(|e| e.to_string())?;
        }
        let bw = sw as usize * 2;
        let bh = sh as usize * 4;
        let mut sheet = vec![16u8; bw * bh * 3];
        for (q, src) in frames.iter().enumerate().take(8) {
            let ox = (q % 2) * sw as usize;
            let oy = (q / 2) * sh as usize;
            for y in 0..sh as usize {
                let s0 = y * sw as usize * 3;
                let d0 = ((oy + y) * bw + ox) * 3;
                sheet[d0..d0 + sw as usize * 3].copy_from_slice(&src[s0..s0 + sw as usize * 3]);
            }
        }
        for row in 1..4 {
            for x in 0..bw {
                for dy in 0..2 {
                    let i = ((row * sh as usize - 1 + dy) * bw + x) * 3;
                    sheet[i..i + 3].copy_from_slice(&[24, 30, 42]);
                }
            }
        }
        for y in 0..bh {
            for dx in 0..2 {
                let i = (y * bw + (sw as usize - 1 + dx)) * 3;
                sheet[i..i + 3].copy_from_slice(&[24, 30, 42]);
            }
        }
        crate::app::write_png_rgb(&out_dir.join(format!("{}.png", sheet_name)), bw as u32, bh as u32, &sheet)
            .map_err(|e| e.to_string())?;
        println!("  Wrote microscope sheet: {}.png", sheet_name);
        Ok(())
    };

    // Helper: stamp a building cleanly into a Scene at world `(wx, wz)` with `w_cells x d_cells` & `angle`
    let add_bldg = |sc: &mut Scene,
                    bid: &str,
                    btype: &str,
                    floors: u32,
                    gx0: i32,
                    gz0: i32,
                    wc: i32,
                    dc: i32,
                    wx: f32,
                    wz: f32,
                    angle: f32| {
        for dz in 0..dc {
            for dx in 0..wc {
                sc.cells.insert(
                    key_of(gx0 + dx, gz0 + dz),
                    CellData {
                        building_id: bid.into(),
                        btype: btype.into(),
                        floors: Some(floors),
                        room_override: None,
                        floor_override: None,
                        cladding: None,
                        paint: None,
                        trim: None,
                        roof: None,
                        sign_text: None,
                        sign_tone: None,
                        door_overrides: None,
                    },
                );
            }
        }
        let lcx = (gx0 as f32 + wc as f32 * 0.5) * CELL_SIZE;
        let lcz = (gz0 as f32 + dc as f32 * 0.5) * CELL_SIZE;
        sc.transforms.insert(
            bid.into(),
            BuildingTransform {
                ox: wx - lcx,
                oy: 0.0,
                oz: wz - lcz,
                angle,
            },
        );
    };

    // =========================================================================
    // SCENE A: ROAD, BRIDGE, ALLEY, CARPARK & FORECOURT JOIN STRESS TEST
    // =========================================================================
    {
        let mut sc = Scene {
            name: "microscope-roads-joins".into(),
            ..Default::default()
        };
        // Steep hill on SW quadrant to stress-test curved sloped roads & gas station forecourt plinth!
        sc.terrain_nodes.push(TerrainNode {
            uid: "hill_sw".into(),
            kind: "hill".into(),
            x: -24.0,
            z: 24.0,
            radius: 24.0,
            height: 2.2,
        });
        // Canal running N-S at x = 18..28
        sc.strokes.push(Stroke {
            uid: "canal".into(),
            kind: "poly".into(),
            closed: true,
            ground_type: "water_canal".into(),
            width: None,
            points: Some(vec![
                Pt2 { x: 18.0, z: -65.0 },
                Pt2 { x: 28.0, z: -65.0 },
                Pt2 { x: 28.0, z: 65.0 },
                Pt2 { x: 18.0, z: 65.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Main E-W arterial (crosses canal as vehicular bridge at x=18..28, crossroads at (0,0), T-jc at (44,0), acute Y-fork at (-32,0))
        sc.strokes.push(Stroke {
            uid: "rd_ew".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.4),
            points: Some(vec![Pt2 { x: -64.0, z: 0.0 }, Pt2 { x: 64.0, z: 0.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Main N-S crossroad at x = 0 (4-way intersection at (0,0) + curved sloped southern leg!)
        sc.strokes.push(Stroke {
            uid: "rd_ns".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![
                Pt2 { x: 0.0, z: -55.0 },
                Pt2 { x: 0.0, z: 0.0 },
                Pt2 { x: -4.0, z: 24.0 },
                Pt2 { x: -16.0, z: 46.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        // East T-junction road at x = 44
        sc.strokes.push(Stroke {
            uid: "rd_east_t".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(7.6),
            points: Some(vec![Pt2 { x: 44.0, z: 0.0 }, Pt2 { x: 44.0, z: -52.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Acute ~42° Y-fork branching off (-32, 0) to dead-end cap at (-50, 34)
        sc.strokes.push(Stroke {
            uid: "rd_yfork".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(7.2),
            points: Some(vec![Pt2 { x: -32.0, z: 0.0 }, Pt2 { x: -50.0, z: 32.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Drowning road stub aimed at canal (tests M4 water-edge trim!)
        sc.strokes.push(Stroke {
            uid: "rd_water_stub".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(7.2),
            points: Some(vec![Pt2 { x: 44.0, z: -26.0 }, Pt2 { x: 22.0, z: -26.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Pedestrian footbridge parallel to bridge at z = 14 joining x=0 road sidewalk to x=44 east side!
        sc.strokes.push(Stroke {
            uid: "footbridge".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "pavement".into(),
            width: Some(3.4),
            points: Some(vec![Pt2 { x: 6.5, z: 14.0 }, Pt2 { x: 44.0, z: 14.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Car Park + Small Access Road (DrivewayCrossover off North-West rd_ew!)
        sc.strokes.push(Stroke {
            uid: "cp_lot".into(),
            kind: "poly".into(),
            closed: true,
            ground_type: "carpark".into(),
            width: None,
            points: Some(vec![
                Pt2 { x: -48.0, z: -38.0 },
                Pt2 { x: -12.0, z: -38.0 },
                Pt2 { x: -12.0, z: -12.0 },
                Pt2 { x: -48.0, z: -12.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
        sc.strokes.push(Stroke {
            uid: "cp_access".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "alley_lane".into(),
            width: Some(5.6),
            points: Some(vec![Pt2 { x: -28.0, z: -2.0 }, Pt2 { x: -28.0, z: -17.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Straight 90° AlleySidewalkMouth + Angled ~55° AlleySidewalkMouth + PathIntersection 4-way hub!
        sc.strokes.push(Stroke {
            uid: "alley_90".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "pavement".into(),
            width: Some(3.6),
            points: Some(vec![Pt2 { x: 36.0, z: 4.5 }, Pt2 { x: 36.0, z: 32.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        sc.strokes.push(Stroke {
            uid: "alley_55".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "pavement".into(),
            width: Some(3.4),
            points: Some(vec![Pt2 { x: 48.0, z: 4.5 }, Pt2 { x: 58.0, z: 24.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Gas Station on sloped SW quadrant facing rd_ew!
        add_bldg(&mut sc, "b_gas", "gas_station", 1, 200, 0, 4, 3, -24.0, 21.0, std::f32::consts::PI);

        let solved = solve_scene(&sc);
        let verts = build_scene_mesh(&sc, &solved, &assets);
        let gnd = |x: f32, z: f32| solved.terrain.road_height(x, z);

        // SHEET 01: ROAD-TO-ROAD & BRIDGE JOINS (8 Close-Ups!)
        let shots_01 = vec![
            ShotSpec {
                name: "01_crossroads_4way".into(),
                label: "01 4-WAY CROSSROADS KERB FILLETS & ZEBRA".into(),
                eye: [-14.0, gnd(-14.0, -14.0) + 7.5, -14.0],
                target: [0.0, gnd(0.0, 0.0) + 0.3, 0.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "02_tjunction".into(),
                label: "02 T-JUNCTION STOP BAR & KERB FILLET".into(),
                eye: [32.0, gnd(32.0, 12.0) + 5.5, 12.0],
                target: [44.0, gnd(44.0, -2.0) + 0.3, -2.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "03_acute_yfork".into(),
                label: "03 ACUTE 42-DEG Y-FORK STRESS JOIN".into(),
                eye: [-20.0, gnd(-20.0, 14.0) + 6.5, 14.0],
                target: [-34.0, gnd(-34.0, 2.0) + 0.3, 2.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "04_road_bridge_abutment".into(),
                label: "04 VEHICULAR BRIDGE ABUTMENT & PARAPET JOIN".into(),
                eye: [9.0, gnd(9.0, 9.0) + 3.8, 9.0],
                target: [22.0, gnd(22.0, 0.0) + 0.8, 0.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "05_footbridge_road_join".into(),
                label: "05 FOOTBRIDGE TO ROAD SIDEWALK MITER".into(),
                eye: [11.0, gnd(11.0, 23.0) + 4.2, 23.0],
                target: [5.0, gnd(5.0, 14.0) + 0.3, 14.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "06_deadend_cap".into(),
                label: "06 ROAD DEAD-END CAP KERB & BOLLARDS".into(),
                eye: [-40.0, gnd(-40.0, 22.0) + 4.2, 22.0],
                target: [-50.0, gnd(-50.0, 32.0) + 0.3, 32.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "07_sloped_curved_road".into(),
                label: "07 CURVED ROAD ON +2.2M TERRAIN SLOPE".into(),
                eye: [8.0, gnd(8.0, 18.0) + 3.2, 18.0],
                target: [-8.0, gnd(-8.0, 32.0) + 0.4, 32.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "08_water_edge_road_trim".into(),
                label: "08 M4 DEAD-END ROAD TRIM AT CANAL BANK".into(),
                eye: [22.0, gnd(22.0, -23.0) + 3.6, -23.0],
                target: [32.0, gnd(32.0, -26.0) + 0.3, -26.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
        ];
        write_sheet("m01_roads_and_bridges", &shots_01, &verts)?;

        // SHEET 09: DEEP TRANSPORT JOINS, KERBS, DRAINS & MANHOLES (8 Ultra-Close Forensic Views!)
        let shots_09 = vec![
            ShotSpec {
                name: "01_kerb_gully_drain".into(),
                label: "01 M21 KERB-GUTTER STORM DRAIN & KERB INLET".into(),
                eye: [11.5, gnd(11.5, 4.8) + 1.45, 4.8],
                target: [15.5, gnd(15.5, 2.8) + 0.04, 2.8],
                fov_deg: 46.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "02_sidewalk_manhole_covers".into(),
                label: "02 M21 SIDEWALK TELECOM COVER & ROAD MANHOLE".into(),
                eye: [-41.0, gnd(-41.0, 27.0) + 2.2, 27.0],
                target: [-49.0, gnd(-49.0, 30.5) + 0.05, 30.5],
                fov_deg: 48.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "03_bridge_parapet_pier".into(),
                label: "03 M14 VEHICULAR BRIDGE PARAPET & PIER (CLOSED WATER)".into(),
                eye: [10.0, gnd(10.0, 7.5) + 2.8, 7.5],
                target: [21.0, gnd(21.0, 0.0) + 0.7, 0.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "04_oblique_55_alley_mouth".into(),
                label: "04 M15 55-DEG OBLIQUE ALLEY MOUTH & TACTILE STRIP".into(),
                eye: [44.5, gnd(44.5, 11.2) + 2.2, 11.2],
                target: [48.5, gnd(48.5, 5.2) + 0.2, 5.2],
                fov_deg: 46.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "05_xover_cheeks_and_kerb".into(),
                label: "05 M15 DRIVEWAY CROSSOVER CHEEKS & KERB DROP".into(),
                eye: [-23.0, gnd(-23.0, -1.5) + 2.1, -1.5],
                target: [-28.0, gnd(-28.0, -7.2) + 0.2, -7.2],
                fov_deg: 48.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "06_carpark_wheelstop_align".into(),
                label: "06 M20 CARPARK WHEEL-STOPS & BAY HEADER LINES".into(),
                eye: [-20.0, gnd(-20.0, -16.0) + 4.4, -16.0],
                target: [-31.0, gnd(-31.0, -23.0) + 0.3, -23.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "07_deadend_chevron_cap".into(),
                label: "07 M14 DEAD-END CHEVRON BARRIER & PROMENADE".into(),
                eye: [-43.0, gnd(-43.0, 24.0) + 2.6, 24.0],
                target: [-50.5, gnd(-50.5, 32.5) + 0.5, 32.5],
                fov_deg: 48.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "08_path_hub_and_90_mouth".into(),
                label: "08 M15 PATH INTERSECTION HUB & 90-DEG MOUTH".into(),
                eye: [30.5, gnd(30.5, 11.5) + 2.8, 11.5],
                target: [36.0, gnd(36.0, 7.5) + 0.2, 7.5],
                fov_deg: 48.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
        ];
        write_sheet("m09_transport_joins_and_drains", &shots_09, &verts)?;

        // SHEET 02: ALLEY, CARPARK, CROSSOVER & FORECOURT JOINS (8 Close-Ups!)
        let xover = solved.road_network.join_assets.iter().find(|j| j.kind == JoinAssetKind::DrivewayCrossover);
        let hub = solved.road_network.join_assets.iter().find(|j| j.kind == JoinAssetKind::PathIntersection);
        let (x_cx, x_cz) = xover.map(|j| (j.cx, j.cz)).unwrap_or((-28.0, -6.5));
        let (h_cx, h_cz) = hub.map(|j| (j.cx, j.cz)).unwrap_or((36.0, 14.0));
        let shots_02 = vec![
            ShotSpec {
                name: "01_crossover_street_side".into(),
                label: "01 DRIVEWAY CROSSOVER FROM MAIN STREET".into(),
                eye: [x_cx - 7.5, gnd(x_cx, x_cz) + 2.6, x_cz + 8.5],
                target: [x_cx, gnd(x_cx, x_cz) + 0.3, x_cz - 2.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "02_crossover_inside_out".into(),
                label: "02 DRIVEWAY CROSSOVER FROM INSIDE CARPARK".into(),
                eye: [-28.0, gnd(-28.0, -19.0) + 2.4, -19.0],
                target: [x_cx, gnd(x_cx, x_cz) + 0.3, x_cz + 3.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "03_carpark_throat_bays".into(),
                label: "03 CARPARK THROAT, KERB DROP & AISLE ALIGN".into(),
                eye: [-17.0, gnd(-17.0, -14.0) + 5.8, -14.0],
                target: [-32.0, gnd(-32.0, -24.0) + 0.4, -24.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "04_alley_mouth_90".into(),
                label: "04 ALLEY SIDEWALK MOUTH 90-DEG JOIN".into(),
                eye: [30.0, gnd(30.0, 10.0) + 2.6, 10.0],
                target: [36.0, gnd(36.0, 5.0) + 0.3, 5.0],
                fov_deg: 48.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "05_alley_mouth_55_angled".into(),
                label: "05 ALLEY SIDEWALK MOUTH 55-DEG ANGLED STRESS".into(),
                eye: [43.0, gnd(43.0, 12.0) + 2.8, 12.0],
                target: [48.5, gnd(48.5, 5.5) + 0.3, 5.5],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "06_path_intersection_hub".into(),
                label: "06 PATH INTERSECTION OCTAGONAL HUB & GRATE".into(),
                eye: [h_cx - 6.0, gnd(h_cx, h_cz) + 3.6, h_cz + 6.0],
                target: [h_cx, gnd(h_cx, h_cz) + 0.2, h_cz],
                fov_deg: 48.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "07_forecourt_canopy_slope".into(),
                label: "07 GAS FORECOURT CANOPY & PLINTH ON SLOPE".into(),
                eye: [-12.0, gnd(-12.0, 6.0) + 3.2, 6.0],
                target: [-24.0, gnd(-24.0, 15.0) + 1.4, 15.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "08_forecourt_crossovers".into(),
                label: "08 FORECOURT IN/OUT ROAD CROSSOVERS".into(),
                eye: [-35.0, gnd(-35.0, 5.0) + 4.8, 5.0],
                target: [-22.0, gnd(-22.0, 12.0) + 0.8, 12.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
        ];
        write_sheet("m02_alleys_carparks_forecourts", &shots_02, &verts)?;
    }

    // =========================================================================
    // SCENE B: WALL/GATE/SLOPE JOINS & BUILDING EXTERIOR / ROOF / PLINTH STRESS
    // =========================================================================
    {
        let mut sc = Scene {
            name: "microscope-walls-buildings".into(),
            ..Default::default()
        };
        // Steep hill on East side (+2.4m!) to stress-test stepped walls & sloped building foundations!
        sc.terrain_nodes.push(TerrainNode {
            uid: "steep_hill".into(),
            kind: "hill".into(),
            x: 34.0,
            z: 0.0,
            radius: 18.0,
            height: 2.4,
        });
        // Front main street along z = -22
        sc.strokes.push(Stroke {
            uid: "rd_front".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![Pt2 { x: -64.0, z: -22.0 }, Pt2 { x: 64.0, z: -22.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        // Pedestrian walkway cutting across park railing & timber fence
        sc.strokes.push(Stroke {
            uid: "park_walk".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "pavement".into(),
            width: Some(3.4),
            points: Some(vec![Pt2 { x: -42.0, z: -18.0 }, Pt2 { x: -42.0, z: 12.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });

        // 1. Flush Terraced Pair (exact 0.0m seam!) at x = -18..-12 & -12..-6, z = -10..-1 (facing North road -> angle = PI)
        add_bldg(&mut sc, "b_t1", "terrace", 2, 10, 10, 2, 3, -15.0, -6.0, std::f32::consts::PI);
        add_bldg(&mut sc, "b_t2", "terrace", 2, 20, 10, 2, 3, -9.0, -6.0, std::f32::consts::PI);
        // 2. Shopfront (`arcade` + `bookshop`) at x = 6..18, z = -10..-1
        add_bldg(&mut sc, "b_shop", "arcade", 2, 30, 10, 4, 3, 10.0, -6.0, std::f32::consts::PI);
        // 3. Steep-Slope House (straddling +2.4m hill at x = 32, z = -6!)
        add_bldg(&mut sc, "b_slope_h", "house", 2, 40, 10, 3, 3, 30.0, -6.0, std::f32::consts::PI);
        // 4. Industrial Workshop on slope at x = 32, z = 14 (roller shutters + saw-tooth roof + clerestory!)
        add_bldg(&mut sc, "b_ind", "workshop", 1, 50, 10, 5, 4, 32.0, 16.0, std::f32::consts::PI);
        // 5. 3-Story Hotel with balconies at x = -12, z = 20
        add_bldg(&mut sc, "b_hotel", "hotel", 3, 60, 10, 4, 3, -12.0, 20.0, std::f32::consts::PI);
        // 6. Church with chapel porch, spire & stained glass at x = 8, z = 20
        add_bldg(&mut sc, "b_church", "church", 1, 70, 10, 4, 5, 10.0, 21.0, std::f32::consts::PI);
        // 7. Elevated Steel Gangway bridging between b_t2 (-9,-6) and b_hotel (-12,20) — or porch/overhang next to b_shop!
        add_bldg(&mut sc, "b_gangway", "gangway", 2, 80, 10, 1, 4, 2.0, 6.0, 0.0);

        // Walls & Gates showcasing EVERY join type:
        // A. Brick corner miter + brick_arch_entry at x = -54..-30, z = -12 (crossed by park_walk at x=-42!)
        sc.walls.push(WallStroke {
            uid: "w_park_rail".into(),
            kind: "poly".into(),
            wall_type: "brick_pier_railings".into(),
            points: Some(vec![Pt2 { x: -54.0, z: -12.0 }, Pt2 { x: -30.0, z: -12.0 }]),
            nodes: None, panel_width: None,
        });
        // B. Brick wall corner + brick_arch_entry at z = 6
        sc.walls.push(WallStroke {
            uid: "w_brick_L".into(),
            kind: "poly".into(),
            wall_type: "brick_wall".into(),
            points: Some(vec![
                Pt2 { x: -54.0, z: 16.0 },
                Pt2 { x: -54.0, z: 6.0 },
                Pt2 { x: -45.0, z: 6.0 },
            ]),
            nodes: None, panel_width: None,
        });
        sc.walls.push(WallStroke {
            uid: "w_arch".into(),
            kind: "poly".into(),
            wall_type: "brick_arch_entry".into(),
            points: Some(vec![Pt2 { x: -45.0, z: 6.0 }, Pt2 { x: -40.5, z: 6.0 }]),
            nodes: None, panel_width: None,
        });
        sc.walls.push(WallStroke {
            uid: "w_brick_R".into(),
            kind: "poly".into(),
            wall_type: "brick_wall".into(),
            points: Some(vec![Pt2 { x: -40.5, z: 6.0 }, Pt2 { x: -30.0, z: 6.0 }]),
            nodes: None, panel_width: None,
        });
        // C. Timber fence + garden_gate + butt join to terrace corner (-18, -1.5) & mixed transition to brick wall!
        sc.walls.push(WallStroke {
            uid: "w_timb_butt".into(),
            kind: "poly".into(),
            wall_type: "timber_fence".into(),
            points: Some(vec![
                Pt2 { x: -18.0, z: -1.5 },
                Pt2 { x: -18.0, z: 8.0 },
                Pt2 { x: -13.5, z: 8.0 },
            ]),
            nodes: None, panel_width: None,
        });
        sc.walls.push(WallStroke {
            uid: "w_ggate".into(),
            kind: "poly".into(),
            wall_type: "garden_gate".into(),
            points: Some(vec![Pt2 { x: -13.5, z: 8.0 }, Pt2 { x: -11.3, z: 8.0 }]),
            nodes: None, panel_width: None,
        });
        sc.walls.push(WallStroke {
            uid: "w_timb_R".into(),
            kind: "poly".into(),
            wall_type: "timber_fence".into(),
            points: Some(vec![Pt2 { x: -11.3, z: 8.0 }, Pt2 { x: -6.0, z: 8.0 }, Pt2 { x: -6.0, z: -1.5 }]),
            nodes: None, panel_width: None,
        });
        // D. Precast industrial wall + rolled-open yard_gate + steep-slope stepped wall!
        sc.walls.push(WallStroke {
            uid: "w_pre_L".into(),
            kind: "poly".into(),
            wall_type: "precast_wall".into(),
            points: Some(vec![Pt2 { x: 20.0, z: 6.0 }, Pt2 { x: 29.0, z: 6.0 }]),
            nodes: None, panel_width: None,
        });
        sc.walls.push(WallStroke {
            uid: "w_ygate".into(),
            kind: "poly".into(),
            wall_type: "yard_gate".into(),
            points: Some(vec![Pt2 { x: 29.0, z: 6.0 }, Pt2 { x: 35.0, z: 6.0 }]),
            nodes: None, panel_width: None,
        });
        sc.walls.push(WallStroke {
            uid: "w_pre_R_slope".into(),
            kind: "poly".into(),
            wall_type: "precast_wall".into(),
            points: Some(vec![Pt2 { x: 35.0, z: 6.0 }, Pt2 { x: 52.0, z: 6.0 }, Pt2 { x: 52.0, z: -12.0 }]),
            nodes: None, panel_width: None,
        });

        let solved = solve_scene(&sc);
        let verts = build_scene_mesh(&sc, &solved, &assets);
        let gnd = |x: f32, z: f32| solved.terrain.height(x, z).max(0.05);

        // SHEET 03: WALL-TO-WALL, WALL-TO-GATE & WALL-TO-BUILDING JOINS (8 Close-Ups!)
        let shots_03 = vec![
            ShotSpec {
                name: "01_brick_corner_miter".into(),
                label: "01 BRICK WALL 90-DEG CORNER MITER".into(),
                eye: [-48.5, gnd(-48.5, 11.5) + 2.4, 11.5],
                target: [-54.0, gnd(-54.0, 6.0) + 1.1, 6.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "02_wall_to_building_butt".into(),
                label: "02 TIMBER FENCE BUTT JOIN AT BUILDING CORNER".into(),
                eye: [-23.5, gnd(-23.5, 3.0) + 2.2, 3.0],
                target: [-18.0, gnd(-18.0, -1.5) + 1.4, -1.5],
                fov_deg: 48.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "03_brick_arch_entry".into(),
                label: "03 BRICK ARCH ENTRY & FLANKING BRICK WALL".into(),
                eye: [-42.8, gnd(-42.8, 13.5) + 2.4, 13.5],
                target: [-42.8, gnd(-42.8, 6.0) + 1.6, 6.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "04_iron_gate_auto_carve".into(),
                label: "04 M2 AUTO-CARVED IRON GATE ON PARK RAILING".into(),
                eye: [-37.0, gnd(-37.0, -18.0) + 2.4, -18.0],
                target: [-42.0, gnd(-42.0, -12.0) + 1.1, -12.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "05_garden_gate_swing".into(),
                label: "05 GARDEN GATE & TIMBER FENCE JOIN".into(),
                eye: [-12.4, gnd(-12.4, 14.0) + 2.2, 14.0],
                target: [-12.4, gnd(-12.4, 8.0) + 1.1, 8.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "06_yard_gate_precast".into(),
                label: "06 YARD GATE ROLLED LEAF VS PRECAST WALL".into(),
                eye: [32.0, gnd(32.0, 1.0) + 2.4, 1.0],
                target: [32.0, gnd(32.0, 6.0) + 1.4, 6.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "07_wall_steep_slope".into(),
                label: "07 PRECAST WALL STEPPING OVER +2.4M SLOPE".into(),
                eye: [42.0, gnd(42.0, -5.0) + 3.0, -5.0],
                target: [46.0, gnd(46.0, 6.0) + 1.4, 6.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "08_doorpath_steps_seam".into(),
                label: "08 M3 DOORPATH TO FRONT DOOR STEPS & SIDEWALK".into(),
                eye: [-17.5, gnd(-17.5, -16.0) + 1.9, -16.0],
                target: [-13.5, gnd(-13.5, -10.5) + 0.9, -10.5],
                fov_deg: 48.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
        ];
        write_sheet("m03_walls_gates_and_slopes", &shots_03, &verts)?;

        // SHEET 04: BUILDING EXTERIORS, PARTY WALLS, FOUNDATIONS & ROOFS (8 Close-Ups!)
        let shots_04 = vec![
            ShotSpec {
                name: "01_party_wall_front_roof".into(),
                label: "01 FLUSH TERRACE PARTY-WALL & ROOF SEAM".into(),
                eye: [-12.0, gnd(-12.0, -18.5) + 4.2, -18.5],
                target: [-12.0, gnd(-12.0, -10.0) + 3.2, -10.0],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "02_slope_plinth_stairs".into(),
                label: "02 HOUSE PLINTH & AUTO-STAIRS ON +2.4M HILL".into(),
                eye: [24.0, gnd(24.0, -16.5) + 2.4, -16.5],
                target: [30.0, gnd(30.0, -9.5) + 1.6, -9.5],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "03_shopfront_awning_sign".into(),
                label: "03 COMMERCIAL SHOPFRONT CANOPY, AWNING & SIGN".into(),
                eye: [16.0, gnd(16.0, -18.0) + 2.6, -18.0],
                target: [10.0, gnd(10.0, -10.5) + 2.4, -10.5],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "04_hotel_balcony_cornice".into(),
                label: "04 3-STORY HOTEL BALCONY, SILLS & PARAPET".into(),
                eye: [-4.0, gnd(-4.0, 9.5) + 4.8, 9.5],
                target: [-12.0, gnd(-12.0, 15.5) + 4.5, 15.5],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "05_industrial_sawtooth_shutter".into(),
                label: "05 WORKSHOP SAW-TOOTH ROOF & ROLLER SHUTTER".into(),
                eye: [23.0, gnd(23.0, 4.0) + 3.6, 4.0],
                target: [32.0, gnd(32.0, 10.5) + 2.5, 10.5],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "06_church_porch_spire".into(),
                label: "06 CHURCH PORCH, SPIRE & STAINED GLASS".into(),
                eye: [19.0, gnd(19.0, 9.0) + 3.4, 9.0],
                target: [10.0, gnd(10.0, 15.5) + 3.2, 15.5],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "07_steel_gangway_pillars".into(),
                label: "07 ELEVATED STEEL GANGWAY PILLARS & RAILINGS".into(),
                eye: [-5.5, gnd(-5.5, 11.0) + 3.4, 11.0],
                target: [2.0, gnd(2.0, 6.0) + 2.6, 6.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "08_slope_rear_foundation".into(),
                label: "08 REAR FOUNDATION SKIRT ON STEEP SLOPE".into(),
                eye: [22.0, gnd(22.0, 3.0) + 2.2, 3.0],
                target: [30.0, gnd(30.0, -2.0) + 1.4, -2.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
        ];
        write_sheet("m04_buildings_roofs_plinths", &shots_04, &verts)?;
    }

    // =========================================================================
    // SCENE C: INTERIOR ARCHITECTURAL JOINS & ALL ARCHETYPE ROOMS + LOOT CONTACT
    // =========================================================================
    {
        let mut sc = Scene {
            name: "microscope-interiors".into(),
            ..Default::default()
        };
        sc.strokes.push(Stroke {
            uid: "rd_int".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![Pt2 { x: -80.0, z: -22.0 }, Pt2 { x: 80.0, z: -22.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
        add_bldg(&mut sc, "i_church", "church", 1, 10, 10, 4, 6, -54.0, -4.0, std::f32::consts::PI);
        add_bldg(&mut sc, "i_diner", "diner", 1, 20, 10, 4, 3, -34.0, -6.0, std::f32::consts::PI);
        add_bldg(&mut sc, "i_arcade", "arcade", 1, 30, 10, 4, 3, -18.0, -6.0, std::f32::consts::PI);
        add_bldg(&mut sc, "i_bookshop", "bookshop", 2, 40, 10, 4, 3, -2.0, -6.0, std::f32::consts::PI);
        add_bldg(&mut sc, "i_workshop", "workshop", 1, 50, 10, 5, 4, 16.0, -5.0, std::f32::consts::PI);
        add_bldg(&mut sc, "i_warehouse", "warehouse", 1, 60, 10, 5, 4, 36.0, -5.0, std::f32::consts::PI);
        add_bldg(&mut sc, "i_house", "house", 2, 70, 10, 3, 3, -34.0, 14.0, std::f32::consts::PI);
        add_bldg(&mut sc, "i_hotel", "hotel", 3, 80, 10, 5, 4, -12.0, 15.0, std::f32::consts::PI);

        let solved = solve_scene(&sc);
        let verts = build_scene_mesh(&sc, &solved, &assets);

        // Forensic interior check: check staircase-cell vs interior prop overlaps & tabletop loot Y contact!
        let mut stair_prop_hits = 0usize;
        for b in &solved.buildings {
            if b.style.max_floors >= 2 && b.cells.len() >= 4 {
                let mut best_cell: Option<(&crate::wfc_solver::SolvedCell, f32)> = None;
                for c in &b.cells {
                    let cx = (c.gx as f32 + 0.5) * CELL_SIZE;
                    let cz = (c.gz as f32 + 0.5) * CELL_SIZE;
                    let min_d = b
                        .edges
                        .iter()
                        .filter(|e| e.has_door || e.module == "roller_shutter")
                        .map(|e| (cx - e.wx).hypot(cz - e.wz))
                        .chain(b.partitions.iter().filter(|p| p.has_door).map(|p| (cx - p.wx).hypot(cz - p.wz)))
                        .fold(f32::INFINITY, f32::min);
                    if min_d >= 2.25 && best_cell.map(|(_, bd)| min_d > bd).unwrap_or(true) {
                        best_cell = Some((c, min_d));
                    }
                }
                if let Some((scell, _)) = best_cell {
                    let sw = local_to_world_xf(&b.xform, (scell.gx as f32 + 0.5) * CELL_SIZE, (scell.gz as f32 + 0.5) * CELL_SIZE);
                    for pr in &b.interior_props {
                        if (pr.wx - sw[0]).hypot(pr.wz - sw[1]) < 1.35 {
                            stair_prop_hits += 1;
                            println!("  [FORENSIC] STAIR COLLISION in {}: {} at ({:.1},{:.1}) vs stair cell ({:.1},{:.1})",
                                b.id, pr.asset_id, pr.wx, pr.wz, sw[0], sw[1]);
                        }
                    }
                }
            }
        }
        println!("  [FORENSIC] Total staircase-vs-interior-prop overlaps across showcase: {}", stair_prop_hits);

        let find_b = |id: &str| solved.buildings.iter().find(|b| b.base_id == id || b.id == id).unwrap();
        let cam_in_room = |b: &SolvedBuilding, lx_frac: f32, lz_frac: f32, tx_frac: f32, tz_frac: f32, eye_y: f32, tgt_y: f32, name: &str, label: &str| -> ShotSpec {
            let ex_l = b.bounds.x0 + (b.bounds.x1 - b.bounds.x0) * lx_frac;
            let ez_l = b.bounds.z0 + (b.bounds.z1 - b.bounds.z0) * lz_frac;
            let tx_l = b.bounds.x0 + (b.bounds.x1 - b.bounds.x0) * tx_frac;
            let tz_l = b.bounds.z0 + (b.bounds.z1 - b.bounds.z0) * tz_frac;
            let pe = local_to_world_xf(&b.xform, ex_l, ez_l);
            let pt = local_to_world_xf(&b.xform, tx_l, tz_l);
            ShotSpec {
                name: name.into(),
                label: label.into(),
                eye: [pe[0], b.base_y + eye_y, pe[1]],
                target: [pt[0], b.base_y + tgt_y, pt[1]],
                fov_deg: 72.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            }
        };

        let b_house = find_b("i_house");
        let b_book = find_b("i_bookshop");
        let b_hotel = find_b("i_hotel");
        let b_work = find_b("i_workshop");
        let b_church = find_b("i_church");
        let b_diner = find_b("i_diner");
        let b_arc = find_b("i_arcade");
        let b_ware = find_b("i_warehouse");

        // Find a real staircase cell in `b_book` to aim straight at the staircase!
        let stair_cam_book = {
            let mut best = &b_book.cells[0];
            let mut best_d = -1.0f32;
            for c in &b_book.cells {
                let cx = (c.gx as f32 + 0.5) * CELL_SIZE;
                let cz = (c.gz as f32 + 0.5) * CELL_SIZE;
                let md = b_book.edges.iter().filter(|e| e.has_door).map(|e| (cx - e.wx).hypot(cz - e.wz)).fold(f32::INFINITY, f32::min);
                if md > best_d { best_d = md; best = c; }
            }
            let st_w = local_to_world_xf(&b_book.xform, (best.gx as f32 + 0.5) * CELL_SIZE, (best.gz as f32 + 0.5) * CELL_SIZE);
            let opp_c = b_book.cells.iter().max_by(|a, c| {
                let da = ((a.gx - best.gx) as f32).hypot((a.gz - best.gz) as f32);
                let dc = ((c.gx - best.gx) as f32).hypot((c.gz - best.gz) as f32);
                da.partial_cmp(&dc).unwrap_or(std::cmp::Ordering::Equal)
            }).unwrap();
            let ew = local_to_world_xf(&b_book.xform, (opp_c.gx as f32 + 0.5) * CELL_SIZE, (opp_c.gz as f32 + 0.5) * CELL_SIZE);
            ShotSpec {
                name: "04_staircase_join".into(),
                label: "04 INTERIOR 3D STAIRCASE FLOOR & CEILING JOIN".into(),
                eye: [ew[0], b_book.base_y + 1.85, ew[1]],
                target: [st_w[0], b_book.base_y + 1.45, st_w[1]],
                fov_deg: 68.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            }
        };

        // Find a tabletop loot item (`y > 0.45`) for an ultra-close contact shot!
        let loot_shot = {
            let mut found = None;
            for b in &[b_book, b_house, b_diner, b_work, b_hotel] {
                if let Some(lp) = b.interior_props.iter().find(|p| p.is_loot && p.y > 0.45) {
                    found = Some((*b, lp));
                    break;
                }
            }
            if let Some((b, lp)) = found {
                let bc = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz);
                let dx = bc[0] - lp.wx;
                let dz = bc[1] - lp.wz;
                let l = dx.hypot(dz).max(0.1);
                ShotSpec {
                    name: "08_tabletop_loot_contact".into(),
                    label: format!("08 TABLETOP LOOT CONTACT ({} Y={:.2}M)", lp.asset_id.to_uppercase(), lp.y),
                    eye: [lp.wx + dx / l * 2.1, b.base_y + lp.y + 0.75, lp.wz + dz / l * 2.1],
                    target: [lp.wx, b.base_y + lp.y + 0.05, lp.wz],
                    fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
                }
            } else {
                cam_in_room(b_house, 0.2, 0.2, 0.8, 0.8, 1.6, 0.9, "08_tabletop_loot_contact", "08 HOUSE INTERIOR DETAIL")
            }
        };

        // SHEET 06: INTERIOR ARCHITECTURAL & STRUCTURAL JOINS (8 Close-Ups!)
        let shots_06 = vec![
            cam_in_room(b_book, 0.50, 0.35, 0.50, 0.98, 1.55, 1.15, "01_ext_door_inside", "01 EXTERIOR DOORWAY FRAME & SILL (INSIDE OUT)"),
            cam_in_room(b_house, 0.22, 0.25, 0.82, 0.65, 1.75, 1.05, "02_partition_corner", "02 PARTITION WALL, BASEBOARD & CORNER JOIN"),
            cam_in_room(b_hotel, 0.48, 0.22, 0.48, 0.78, 1.75, 1.15, "03_framed_part_door", "03 FRAMED PARTITION DOORWAY & OPEN LEAF"),
            stair_cam_book,
            cam_in_room(b_house, 0.18, 0.18, 0.78, 0.78, 1.70, 2.55, "05_ceiling_lights_sconces", "05 CEILING SOFFIT, PENDANT LAMPS & SCONCES"),
            cam_in_room(b_book, 0.75, 0.65, 0.12, 0.65, 1.50, 1.25, "06_interior_window_sill", "06 INTERIOR WINDOW SILL & PROP CLEARANCE"),
            cam_in_room(b_hotel, 0.15, 0.15, 0.88, 0.85, 1.95, 1.10, "07_multiroom_sightline", "07 MULTI-ROOM HOTEL DOORWAY SIGHTLINE"),
            cam_in_room(b_work, 0.50, 0.30, 0.50, 0.95, 1.95, 1.70, "08_roller_shutter_inside", "08 INDUSTRIAL ROLLER SHUTTER & CLERESTORY INSIDE"),
        ];
        write_sheet("m06_interior_arch_joins", &shots_06, &verts)?;

        // SHEET 07: ALL INTERIOR ARCHETYPE ROOMS & TABLETOP LOOT CONTACT (8 Close-Ups!)
        let shots_07 = vec![
            cam_in_room(b_church, 0.50, 0.90, 0.50, 0.10, 2.25, 1.10, "01_church_nave", "01 CHURCH NAVE PEWS, ALTAR, LECTERN & TIMBER"),
            cam_in_room(b_diner, 0.12, 0.88, 0.88, 0.18, 2.05, 0.95, "02_diner_booths", "02 DINER BOOTHS, CHAIRS & JUKEBOX"),
            cam_in_room(b_arc, 0.12, 0.88, 0.88, 0.20, 2.05, 1.05, "03_arcade_room", "03 ARCADE CABINETS, VENDING & TROFFERS"),
            cam_in_room(b_book, 0.12, 0.88, 0.88, 0.20, 2.05, 1.00, "04_bookshop_aisles", "04 BOOKSHOP SHELVES, READING DESK & STAIRS"),
            cam_in_room(b_work, 0.12, 0.88, 0.88, 0.15, 2.30, 1.15, "05_workshop_machinery", "05 WORKSHOP LATHE, BENCH & TOOL RACKS"),
            cam_in_room(b_ware, 0.12, 0.88, 0.88, 0.15, 2.40, 1.10, "06_warehouse_racks", "06 WAREHOUSE PALLET-RACK COVER AISLES"),
            cam_in_room(b_house, 0.85, 0.85, 0.15, 0.15, 1.95, 0.95, "07_house_living", "07 RESIDENTIAL HOUSE LIVING ROOM & KITCHEN"),
            loot_shot,
        ];
        write_sheet("m07_interior_archetypes_loot", &shots_07, &verts)?;
    }

    // =========================================================================
    // SCENE D: LIVE KESTREL II FLAGSHIP MAP (STREET UTILITIES, WIRES, QUAY & STRESS!)
    // =========================================================================
    {
        let map_path = root.join("tools/studio-rs/assets/maps/kestrel.json");
        let txt = std::fs::read_to_string(&map_path).map_err(|e| format!("read kestrel.json: {}", e))?;
        let scene: Scene = serde_json::from_str(&txt).map_err(|e| format!("parse kestrel.json: {}", e))?;
        let solved = solve_scene(&scene);
        let verts = build_scene_mesh(&scene, &solved, &assets);
        let gnd = |x: f32, z: f32| solved.terrain.height(x, z).max(0.05);
        let bridge_y = |x: f32, z: f32| solved.terrain.road_height(x, z);

        println!(
            "  [FORENSIC] Kestrel II live: {} bldgs, {} resolved_walls, {} door_paths, {} join_assets, {} poles, {} wires, {} terminals, {} tris",
            solved.buildings.len(),
            solved.urban.resolved_walls.len(),
            solved.urban.door_paths.len(),
            solved.road_network.join_assets.len(),
            solved.urban.telegraph_poles.len(),
            solved.urban.overhead_wires.len(),
            solved.urban.wall_terminals.len(),
            verts.len() / 3
        );

        // Pick a real telegraph pole, wall terminal, streetlight, and water pier for Sheet 05!
        let tp = solved.urban.telegraph_poles.first();
        let wt = solved.urban.wall_terminals.first();
        let sl = solved.urban.street_lamps.first();
        let (tpx, tpz) = tp.map(|p| (p.x, p.z)).unwrap_or((-40.0, 24.0));
        let (wtx, wty, wtz, wnx, wnz) = wt.map(|t| (t.x, t.y, t.z, t.nx, t.nz)).unwrap_or((-38.0, 4.5, 20.0, 0.0, 1.0));
        let (slx, slz) = sl.map(|l| (l.x, l.z)).unwrap_or((-50.0, 24.0));

        // SHEET 05: STREET INFRASTRUCTURE, WIRES, QUAY, VISTA & PROPS (8 Close-Ups!)
        let shots_05 = vec![
            ShotSpec {
                name: "01_telegraph_pole_wires".into(),
                label: "01 TELEGRAPH POLE, CROSSARMS, INSULATORS & WIRES".into(),
                eye: [tpx + 6.5, bridge_y(tpx, tpz) + 4.8, tpz + 6.5],
                target: [tpx, bridge_y(tpx, tpz) + 5.8, tpz],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "02_wall_terminal_dropwire".into(),
                label: "02 BUILDING WALL TERMINAL & CATENARY DROP-WIRE".into(),
                eye: [wtx + wnx * 5.2 - wnz * 2.5, wty + 0.6, wtz + wnz * 5.2 + wnx * 2.5],
                target: [wtx, wty - 0.3, wtz],
                fov_deg: 50.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "03_swan_neck_streetlight".into(),
                label: "03 1980S SWAN-NECK STREETLIGHT PLINTH & ARM".into(),
                eye: [slx + 5.5, bridge_y(slx, slz) + 3.2, slz + 5.5],
                target: [slx, bridge_y(slx, slz) + 3.4, slz],
                fov_deg: 58.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 1,
            },
            ShotSpec {
                name: "04_waterfront_quay_pier".into(),
                label: "04 WATERFRONT QUAY WALL, PIER & BOAT JOIN".into(),
                eye: [18.0, gnd(18.0, 48.0) + 5.5, 48.0],
                target: [4.0, 0.2, 62.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "05_map_boundary_vista".into(),
                label: "05 MAP BOUNDARY WALL, DISTANT CITY & HARBOUR VISTA".into(),
                eye: [34.0, gnd(34.0, 32.0) + 12.0, 32.0],
                target: [80.0, 6.0, 75.0],
                fov_deg: 58.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 1,
            },
            ShotSpec {
                name: "06_kestrel_carpark_cars".into(),
                label: "06 KESTREL CARPARK MULTI-COLOR CARS & BAYS".into(),
                eye: [48.0, gnd(48.0, -34.0) + 6.5, -34.0],
                target: [64.0, gnd(64.0, -24.0) + 0.8, -24.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "07_kestrel_freight_storage".into(),
                label: "07 KESTREL INDUSTRIAL FREIGHT YARD PROPS".into(),
                eye: [72.0, gnd(72.0, 12.0) + 5.0, 12.0],
                target: [96.0, gnd(96.0, 18.0) + 1.4, 18.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "08_kestrel_woodland_cover".into(),
                label: "08 OPEN WOODLAND TREES, BUMPS & COVER GROUNDING".into(),
                eye: [-102.0, gnd(-102.0, -48.0) + 3.2, -48.0],
                target: [-76.0, gnd(-76.0, -56.0) + 1.5, -56.0],
                fov_deg: 58.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
        ];
        write_sheet("m05_utilities_quays_and_props", &shots_05, &verts)?;

        // SHEET 08: LIVE KESTREL II REAL-MAP STRESS AUDIT (8 Close-Ups!)
        let shots_08 = vec![
            ShotSpec {
                name: "01_k2_long_rd_bridge".into(),
                label: "01 KESTREL II: LONG ROAD CANAL BRIDGE JOIN".into(),
                eye: [-22.0, bridge_y(-22.0, 24.0) + 3.6, 24.0],
                target: [6.0, bridge_y(6.0, 24.0) + 1.0, 24.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "02_k2_north_footbridge".into(),
                label: "02 KESTREL II: NORTH FOOTBRIDGE TO ROAD JOIN".into(),
                eye: [-14.0, bridge_y(-14.0, -44.0) + 4.8, -44.0],
                target: [6.0, bridge_y(6.0, -52.0) + 0.6, -52.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "03_k2_scale_diner_island".into(),
                label: "03 KESTREL II: SCALE DINER ISLAND & SIDEWALK".into(),
                eye: [-58.0, gnd(-58.0, 4.0) + 13.5, 4.0],
                target: [-36.0, gnd(-36.0, 22.0) + 1.4, 22.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "04_k2_st_jude_church".into(),
                label: "04 KESTREL II: ST JUDE CHURCH GATE & STEPS".into(),
                eye: [-62.0, gnd(-62.0, -42.0) + 4.5, -42.0],
                target: [-74.0, gnd(-74.0, -56.0) + 2.2, -56.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "05_k2_spindle_spine".into(),
                label: "05 KESTREL II: SPINDLE MILL STREET CORRIDOR".into(),
                eye: [-74.0, bridge_y(-74.0, -14.0) + 2.2, -14.0],
                target: [-14.0, bridge_y(-14.0, -12.0) + 2.2, -12.0],
                fov_deg: 58.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 1,
            },
            ShotSpec {
                name: "06_k2_exchange_arcade".into(),
                label: "06 KESTREL II: EXCHANGE ARCADE CORNER & CROSSING".into(),
                eye: [48.0, bridge_y(48.0, -2.0) + 2.6, -2.0],
                target: [32.0, gnd(32.0, -14.0) + 2.4, -14.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 1,
            },
            ShotSpec {
                name: "07_k2_west_terraces".into(),
                label: "07 KESTREL II: WEST TERRACES PATHS & WALLS".into(),
                eye: [-94.0, gnd(-94.0, 42.0) + 12.0, 42.0],
                target: [-68.0, gnd(-68.0, 18.0) + 2.0, 18.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "08_k2_south_drydock".into(),
                label: "08 KESTREL II: SOUTH DRYDOCK QUAY & CRANES".into(),
                eye: [24.0, gnd(24.0, 42.0) + 12.0, 42.0],
                target: [12.0, 1.5, 62.0],
                fov_deg: 58.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 1,
            },
        ];
        write_sheet("m08_kestrel2_live_stress", &shots_08, &verts)?;

        // EXHAUSTIVE ALL-JUNCTIONS MICROSCOPE AUDIT OF KESTREL II (100% of solved junctions!)
        println!(
            "  [FORENSIC] Kestrel II Road Junctions ({} total):",
            solved.road_network.junctions.len()
        );
        let mut jc_shots: Vec<ShotSpec> = Vec::new();
        for (ji, jc) in solved.road_network.junctions.iter().enumerate() {
            println!(
                "    J{:02} @ ({:6.1}, {:6.1}) | arms={} | r={:.1}m | tarmac={} | fillets={} | xings={} | stops={} | apron_pts={}",
                ji + 1,
                jc.x,
                jc.z,
                jc.arm_count,
                jc.radius,
                jc.has_tarmac,
                jc.kerb_fillets.len(),
                jc.crossings.len(),
                jc.stop_bars.len(),
                jc.apron_pts.len(),
            );
            let cy = bridge_y(jc.x, jc.z);
            let dist = (jc.radius * 1.55).clamp(10.5, 19.0);
            let elev = (jc.radius * 2.6).clamp(18.5, 29.0);
            jc_shots.push(ShotSpec {
                name: format!("j{:02}_arms{}_at_{}_{}", ji + 1, jc.arm_count, jc.x as i32, jc.z as i32),
                label: format!(
                    "J{:02} ({:.0},{:.0}) {}A R={:.1} F={} X={}",
                    ji + 1,
                    jc.x,
                    jc.z,
                    jc.arm_count,
                    jc.radius,
                    jc.kerb_fillets.len(),
                    jc.crossings.len()
                ),
                eye: [jc.x - dist * 0.72, cy + elev, jc.z + dist * 0.72],
                target: [jc.x, cy + 0.5, jc.z],
                fov_deg: 50.0,
                show_roofs: true,
                show_markers: false,
                cut_y: 80.0,
                lighting: 0,
            });
        }
        // Also capture any DrivewayCrossovers or AlleySidewalkMouths > 8m from a junction!
        for (ai, ja) in solved.road_network.join_assets.iter().enumerate() {
            let near_jc = solved
                .road_network
                .junctions
                .iter()
                .any(|jc| (jc.x - ja.cx).hypot(jc.z - ja.cz) < 8.5);
            if near_jc {
                continue;
            }
            if matches!(
                ja.kind,
                crate::road_solver::JoinAssetKind::DrivewayCrossover
                    | crate::road_solver::JoinAssetKind::AlleySidewalkMouth
            ) {
                let tag = match ja.kind {
                    crate::road_solver::JoinAssetKind::DrivewayCrossover => "XOVER",
                    _ => "MOUTH",
                };
                let cy = bridge_y(ja.cx, ja.cz);
                jc_shots.push(ShotSpec {
                    name: format!("ja{:02}_{}_{}_{}", ai + 1, tag.to_lowercase(), ja.cx as i32, ja.cz as i32),
                    label: format!("JA{:02} {} ({:.0},{:.0}) W={:.1}M", ai + 1, tag, ja.cx, ja.cz, ja.half_w * 2.0),
                    eye: [ja.cx - ja.dx * 11.0 - ja.dz * 5.0, cy + 11.5, ja.cz - ja.dz * 11.0 + ja.dx * 5.0],
                    target: [ja.cx, cy + 0.4, ja.cz],
                    fov_deg: 48.0,
                    show_roofs: true,
                    show_markers: false,
                    cut_y: 80.0,
                    lighting: 0,
                });
            }
        }
        for (page, chunk) in jc_shots.chunks(8).enumerate() {
            write_sheet(&format!("m11_kestrel2_junctions_p{:02}", page + 1), chunk, &verts)?;
        }
    }

    // =========================================================================
    // SCENE E: M22 CURVED FLUSH HIGH STREET, CONVEX/CONCAVE WEDGES & SEVERE CORNER PULLBACK
    // =========================================================================
    {
        let mut sc = Scene {
            name: "microscope-m22-curved-flush".into(),
            ..Default::default()
        };
        // Smooth S-curve High Street: gentle convex bend on the west, gentle concave bend in the middle,
        // and a sharp 65° severe bend on the far east!
        sc.strokes.push(Stroke {
            uid: "rd_curve_hs".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![
                Pt2 { x: -64.0, z: -12.0 },
                Pt2 { x: -46.0, z: -16.5 },
                Pt2 { x: -28.0, z: -18.5 },
                Pt2 { x: -10.0, z: -17.0 },
                Pt2 { x: 8.0, z: -12.5 },
                Pt2 { x: 26.0, z: -10.0 },
                Pt2 { x: 44.0, z: -11.5 },
                Pt2 { x: 52.0, z: 4.0 },
                Pt2 { x: 56.0, z: 24.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });

        let solved_rd = solve_scene(&sc);

        // Zone 1 (South of S-curve): Commercial High Street hugging BOTH convex (left) & concave (right) curves + severe corner!
        let comm_poly = vec![
            [-58.0, -7.2],
            [-45.0, -10.4],
            [-28.0, -12.3],
            [-10.0, -10.8],
            [8.0, -6.4],
            [26.0, -3.9],
            [42.0, -5.2],
            [45.0, 22.0],
            [-58.0, 22.0],
        ];
        let mut cfg_c = crate::trace_vectorizer::ZoneFillConfig::default();
        cfg_c.plot_type = crate::trace_vectorizer::PlotType::Commercial;
        cfg_c.layout = crate::trace_vectorizer::PlotLayout::RoadAdjacent;
        cfg_c.min_scale = 0.75;
        cfg_c.max_scale = 1.05;
        cfg_c.setback_m = Some(0.0);
        cfg_c.seed = 11;
        let _ = crate::trace_vectorizer::populate_painted_zone(&mut sc, &solved_rd, &comm_poly, &cfg_c);

        // Zone 2 (North of S-curve): Flush Victorian Terraced Row hugging the opposite side of the curve!
        let terr_poly = vec![
            [-56.0, -44.0],
            [34.0, -44.0],
            [34.0, -16.5],
            [8.0, -18.8],
            [-10.0, -23.3],
            [-28.0, -24.8],
            [-45.0, -22.8],
            [-56.0, -18.5],
        ];
        let mut cfg_t = crate::trace_vectorizer::ZoneFillConfig::default();
        cfg_t.plot_type = crate::trace_vectorizer::PlotType::ResidentialTerrace;
        cfg_t.layout = crate::trace_vectorizer::PlotLayout::RoadAdjacent;
        cfg_t.min_scale = 0.60;
        cfg_t.max_scale = 0.85;
        cfg_t.setback_m = Some(0.0);
        cfg_t.seed = 22;
        let _ = crate::trace_vectorizer::populate_painted_zone(&mut sc, &solved_rd, &terr_poly, &cfg_t);

        let solved = solve_scene(&sc);
        let verts = build_scene_mesh(&sc, &solved, &assets);
        println!(
            "  [FORENSIC] M22 Curved Flush Showcase: {} bldgs, {} party_wedges, {} flush_aprons, {} door_paths",
            solved.buildings.len(),
            solved.party_wedges.len(),
            solved.flush_aprons.len(),
            solved.urban.door_paths.len(),
        );
        let gnd = |x: f32, z: f32| solved.terrain.height(x, z).max(0.05);
        let shots_10 = vec![
            ShotSpec {
                name: "01_curved_hs_overview".into(),
                label: "01 M22 CURVED HIGH ST + FLUSH TERRACES OVERVIEW".into(),
                eye: [-6.0, 38.0, -54.0],
                target: [-4.0, 2.0, -8.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "02_convex_shopfront_street".into(),
                label: "02 CONVEX BEND: FLUSH SHOPFRONTS & PAVEMENT APRON".into(),
                eye: [-52.0, gnd(-52.0, -16.0) + 3.2, -16.0],
                target: [-14.0, gnd(-14.0, -11.0) + 2.4, -11.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "03_concave_shopfront_street".into(),
                label: "03 CONCAVE BEND: FLUSH SHOPFRONTS & PILASTER WEDGES".into(),
                eye: [-14.0, gnd(-14.0, -16.0) + 3.2, -16.0],
                target: [28.0, gnd(28.0, -6.0) + 2.4, -6.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "04_rear_masonry_wedges".into(),
                label: "04 REAR VIEW: TAPERED MASONRY PARTY-WALL WEDGES".into(),
                eye: [-32.0, gnd(-32.0, 6.0) + 5.0, 6.0],
                target: [-16.0, gnd(-16.0, -6.0) + 2.8, -6.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "05_flush_terrace_curve".into(),
                label: "05 FLUSH VICTORIAN TERRACES ON CURVED ROAD".into(),
                eye: [-48.0, gnd(-48.0, -16.5) + 3.4, -16.5],
                target: [-12.0, gnd(-12.0, -25.0) + 2.6, -25.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "06_severe_corner_pullback".into(),
                label: "06 SEVERE 65-DEG CORNER AUTOMATIC PULLBACK".into(),
                eye: [24.0, 18.0, -26.0],
                target: [46.0, 1.5, -2.0],
                fov_deg: 54.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "07_wedge_closeup_front".into(),
                label: "07 CLOSE-UP: FRONT SEAM, DOWNPIPE & FLUSH APRON".into(),
                eye: [-22.0, gnd(-22.0, -17.5) + 2.4, -17.5],
                target: [-18.0, gnd(-18.0, -10.5) + 2.0, -10.5],
                fov_deg: 46.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: 0,
            },
            ShotSpec {
                name: "08_cutaway_orthogonal_interiors".into(),
                label: "08 ROOFS OFF: ORTHOGONAL INTERIORS + ELASTIC WALLS".into(),
                eye: [-14.0, 26.0, -34.0],
                target: [-14.0, 1.0, -8.0],
                fov_deg: 52.0, show_roofs: false, show_markers: false, cut_y: 80.0, lighting: 0,
            },
        ];
        write_sheet("m10_flush_curved_wedges", &shots_10, &verts)?;
    }

    println!("Feature & Join Microscope Audit complete -> {}", out_dir.display());
    Ok(())
}

/// Headless forensic step-by-step runner & Metal 3D screenshotter for `--demo-blank`.
pub fn run_inspect_demo(root: &Path, out_dir: &Path) -> Result<(), String> {
    use crate::canvas_2d::{Canvas2D, ZonePaintMode};
    use crate::demo_director::{DemoDirector, DemoTickCtx};
    use crate::model::{LayoutMode, Selection, Tool};
    use crate::renderer_3d::FlyCamera;
    use crate::trace_vectorizer::ZoneFillConfig;

    std::fs::create_dir_all(out_dir).map_err(|e| e.to_string())?;
    let assets = AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .map_err(|e| format!("load asset-pack.bin: {}", e))?;

    let mut scene = Scene {
        name: "new-district".into(),
        ..Default::default()
    };
    let mut solved = solve_scene(&scene);
    let mut demo = DemoDirector::new_blank_demo();
    demo.started = true; // bypass /tmp flag wait
    demo.use_wall_clock = false; // deterministic stepping for headless audit
    let mut selection: Option<Selection> = None;
    let mut tool = Tool::Select;
    let mut layout = LayoutMode::Split;
    let mut active_ground_type = "road_tarmac".to_string();
    let mut pen_closed = false;
    let mut zone_paint_mode = ZonePaintMode::FreehandZone;
    let mut zone_fill_cfg = ZoneFillConfig::default();
    let mut show_contours = true;
    let mut show_districts = true;
    let mut show_pathways = true;
    let mut show_roofs = true;
    let mut lighting = 0u32;
    let mut canvas2d = Canvas2D::default();
    let mut cam3d = FlyCamera::default();
    let mut status_msg = String::new();

    let mut snap_step3 = false;
    let mut snap_step4_mid = false;
    let mut snap_step4_end = false;
    let snap_final = false;
    let mut total_rebuilds = 0usize;
    let mut total_solve_ms = 0.0f32;
    let mut total_mesh_ms = 0.0f32;

    let render_stage = |tag: &str, sc: &Scene, sol: &SolvedScene, lighting_mode: u32| -> Result<(), String> {
        let t_m = Instant::now();
        let verts = build_scene_mesh(sc, sol, &assets);
        let m_ms = t_m.elapsed().as_secs_f32() * 1000.0;
        println!(
            "=== STAGE {} === strokes={} roads={} junctions={} joins={} bldgs={} tris={} mesh={:.1}ms",
            tag,
            sc.strokes.len(),
            sol.road_network.roads.len(),
            sol.road_network.junctions.len(),
            sol.road_network.join_assets.len(),
            sol.buildings.len(),
            verts.len() / 3,
            m_ms
        );
        for st in &sc.strokes {
            let n_nodes = st.nodes.as_ref().map(|n| n.len()).unwrap_or(0);
            let n_pts = st.points.as_ref().map(|p| p.len()).unwrap_or(0);
            println!("  stroke {} [{}] closed={} w={:?} nodes={} pts={}", st.uid, st.ground_type, st.closed, st.width, n_nodes, n_pts);
            if let Some(ns) = &st.nodes {
                for (i, nd) in ns.iter().enumerate() {
                    println!(
                        "    node[{}]: ({:.1},{:.1}) in={:?} out={:?}",
                        i,
                        nd.x,
                        nd.z,
                        nd.in_h.as_ref().map(|p| (p.x, p.z)),
                        nd.out_h.as_ref().map(|p| (p.x, p.z))
                    );
                }
            }
        }
        for (ji, j) in sol.road_network.junctions.iter().enumerate() {
            println!("  junction[{}]: ({:.1},{:.1}) deg={} r={:.1}", ji, j.x, j.z, j.arm_count, j.radius);
        }
        let shots = vec![
            ShotSpec {
                name: format!("{}_overview", tag),
                label: format!("{} OVERVIEW", tag),
                eye: [0.0, 95.0, 68.0],
                target: [0.0, 0.0, 0.0],
                fov_deg: 56.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: lighting_mode,
            },
            ShotSpec {
                name: format!("{}_bridge", tag),
                label: format!("{} BRIDGE & CANAL", tag),
                eye: [-14.0, 18.0, 26.0],
                target: [0.0, 1.0, 0.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: lighting_mode,
            },
            ShotSpec {
                name: format!("{}_junc_east", tag),
                label: format!("{} EAST JUNCTION", tag),
                eye: [12.0, 24.0, 22.0],
                target: [32.0, 1.0, -2.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: lighting_mode,
            },
            ShotSpec {
                name: format!("{}_junc_west", tag),
                label: format!("{} WEST JUNCTION", tag),
                eye: [-12.0, 24.0, 24.0],
                target: [-32.0, 1.0, 1.0],
                fov_deg: 52.0, show_roofs: true, show_markers: false, cut_y: 80.0, lighting: lighting_mode,
            },
        ];
        let (sw, sh) = (800u32, 500u32);
        let mut frames = render_shots_offscreen(&verts, &shots, sw, sh)?;
        let bw = sw as usize * 2;
        let bh = sh as usize * 2;
        let mut sheet = vec![16u8; bw * bh * 3];
        for (q, (shot, rgb)) in shots.iter().zip(frames.iter_mut()).enumerate() {
            stamp_banner(rgb, sw as usize, sh as usize, &shot.label);
            let ox = (q % 2) * sw as usize;
            let oy = (q / 2) * sh as usize;
            for y in 0..sh as usize {
                let s0 = y * sw as usize * 3;
                let d0 = ((oy + y) * bw + ox) * 3;
                sheet[d0..d0 + sw as usize * 3].copy_from_slice(&rgb[s0..s0 + sw as usize * 3]);
            }
        }
        let png = out_dir.join(format!("{}.png", tag));
        crate::app::write_png_rgb(&png, bw as u32, bh as u32, &sheet).map_err(|e| e.to_string())?;
        println!("  Saved -> {}", png.display());
        Ok(())
    };

    for _step in 0..1700 {
        let need_rb = demo.tick(
            1.0 / 30.0,
            &mut DemoTickCtx {
                scene: &mut scene,
                solved: &solved,
                selection: &mut selection,
                tool: &mut tool,
                layout: &mut layout,
                active_ground_type: &mut active_ground_type,
                pen_closed: &mut pen_closed,
                zone_paint_mode: &mut zone_paint_mode,
                zone_fill_cfg: &mut zone_fill_cfg,
                show_contours: &mut show_contours,
                show_districts: &mut show_districts,
                show_pathways: &mut show_pathways,
                show_roofs: &mut show_roofs,
                lighting: &mut lighting,
                canvas2d: &mut canvas2d,
                cam3d: &mut cam3d,
                status_msg: &mut status_msg,
            },
        );
        if need_rb {
            total_rebuilds += 1;
            let t0 = Instant::now();
            solved = solve_scene(&scene);
            let s_ms = t0.elapsed().as_secs_f32() * 1000.0;
            total_solve_ms += s_ms;
            let t1 = Instant::now();
            let _v = build_scene_mesh(&scene, &solved, &assets);
            let m_ms = t1.elapsed().as_secs_f32() * 1000.0;
            total_mesh_ms += m_ms;
            if s_ms + m_ms > 150.0 {
                println!("  [SLOW REBUILD at t={:.2}s] solve={:.1}ms mesh={:.1}ms", demo.t, s_ms, m_ms);
            }
        }
        if !snap_step3 && demo.t >= 17.5 {
            snap_step3 = true;
            render_stage("01_step3_roads", &scene, &solved, 0)?;
        }
        if !snap_step4_mid && demo.t >= 20.4 {
            snap_step4_mid = true;
            render_stage("02_step4_flex_peak", &scene, &solved, 0)?;
        }
        if !snap_step4_end && demo.t >= 22.7 {
            snap_step4_end = true;
            render_stage("03_step4_flex_end", &scene, &solved, 0)?;
        }
        if demo.t >= 43.0 {
            let _ = snap_final;
            render_stage("04_step7_final_dusk", &scene, &solved, 1)?;
            break;
        }
    }
    println!(
        "TOTAL DEMO REBUILDS={} sum_solve={:.0}ms sum_mesh={:.0}ms (total_cpu={:.1}s)",
        total_rebuilds,
        total_solve_ms,
        total_mesh_ms,
        (total_solve_ms + total_mesh_ms) / 1000.0
    );
    Ok(())
}

/// Shared input for the screenshot suite, CPU-only checks and regression tests.
pub fn zone_scene(ptype: crate::trace_vectorizer::PlotType, seed:u32) -> Scene {
    use crate::model::{Pt2, Stroke};
    use crate::trace_vectorizer::{populate_painted_zone, PlotType, ZoneFillConfig};
    // Realistic slightly irregular city block (~104m × 74m) matching real painted/OSM blocks
    let block_poly: Vec<[f32; 2]> = vec![
        [-50.0, -34.0],
        [44.0, -37.0],
        [52.0, -24.0],
        [50.0, 24.0],
        [36.0, 35.0],
        [-42.0, 34.0],
        [-52.0, 14.0],
    ];

    let mut sc = Scene {
        name: format!("{}-{}", ptype.to_id(), seed),
        ..Default::default()
    };
    // Outer North Arterial Road
    sc.strokes.push(Stroke {
        uid: "rd_north".into(),
        kind: "poly".into(),
        closed: false,
        ground_type: "road_tarmac".into(),
        width: Some(8.4),
        points: Some(vec![Pt2 { x: -78.0, z: -42.0 }, Pt2 { x: 78.0, z: -45.0 }]),
        nodes: None,
        no_auto_wfc: false,
    });
    // Outer West & East Cross Streets
    sc.strokes.push(Stroke {
        uid: "rd_west".into(),
        kind: "poly".into(),
        closed: false,
        ground_type: "road_tarmac".into(),
        width: Some(7.6),
        points: Some(vec![Pt2 { x: -60.0, z: -56.0 }, Pt2 { x: -62.0, z: 54.0 }]),
        nodes: None,
        no_auto_wfc: false,
    });
    sc.strokes.push(Stroke {
        uid: "rd_east".into(),
        kind: "poly".into(),
        closed: false,
        ground_type: "road_tarmac".into(),
        width: Some(7.6),
        points: Some(vec![Pt2 { x: 60.0, z: -56.0 }, Pt2 { x: 58.0, z: 54.0 }]),
        nodes: None,
        no_auto_wfc: false,
    });
    // South border: Harbour water basin for WaterfrontDock, South Arterial Road for all other zones!
    if ptype == PlotType::WaterfrontDock {
        sc.strokes.push(Stroke {
            uid: "harbour_water".into(),
            kind: "poly".into(),
            closed: true,
            ground_type: "water_canal".into(),
            width: None,
            points: Some(vec![
                Pt2 { x: -86.0, z: 36.0 },
                Pt2 { x: 86.0, z: 36.0 },
                Pt2 { x: 86.0, z: 74.0 },
                Pt2 { x: -86.0, z: 74.0 },
            ]),
            nodes: None,
            no_auto_wfc: false,
        });
    } else {
        sc.strokes.push(Stroke {
            uid: "rd_south".into(),
            kind: "poly".into(),
            closed: false,
            ground_type: "road_tarmac".into(),
            width: Some(8.0),
            points: Some(vec![Pt2 { x: -78.0, z: 43.0 }, Pt2 { x: 78.0, z: 44.0 }]),
            nodes: None,
            no_auto_wfc: false,
        });
    }

    // Pre-solve surrounding roads, then populate this zone type with its exact default scale & settings!
    let solved0 = solve_scene(&sc);
    let (smin, smax) = ptype.default_size_range_scale();
    let cfg = ZoneFillConfig {
        plot_type: ptype,
        min_scale: smin,
        max_scale: smax,
        seed: seed,
        ..Default::default()
    };
    let _fill_res = populate_painted_zone(&mut sc, &solved0, &block_poly, &cfg);
    sc
}

/// Aimed close-ups need a clear ray from *outside* the subject. Try a
/// shorter standoff and both shoulders before lifting above a tight court.
fn clear_sightline(shot:&mut ShotSpec,solved:&SolvedScene){
    use crate::footprint::*;
    use glam::vec2;
    let eye=vec2(shot.eye[0],shot.eye[2]);
    let target=vec2(shot.target[0],shot.target[2]);
    let dir=(eye-target).normalize_or_zero();
    let bodies=Footprint::all(&solved.buildings);
    let solids:Vec<_>=solved.urban.resolved_walls.iter()
        .filter(|w|!crate::catalogue::wall_spec(&w.wall_type).is_gate)
        .map(wall_rect)
        .chain(solved.urban.auto_props.iter().filter(|p|p.bounds[1]*p.scale>1.15).map(crate::dressing::prop_box))
        .chain(bodies.iter().flat_map(|b|b.solids.iter().copied())).collect();
    for distance in [eye.distance(target),5.1,3.9,3.15,2.65] {
        for angle in [0f32,-0.31,0.31,-0.56,0.56]{
            let axis=dir*angle.cos()+dir.perp()*angle.sin();
            let q=target+axis*distance;
            let ray=Line::new(target+axis*0.55,q+axis*0.22).rect(0.33);
            if solids.iter().any(|r|r.overlaps(ray,0.)){continue}
            shot.eye=[q.x,solved.terrain.height(q.x,q.y).max(shot.target[1]-1.4)+1.85,q.y];
            if distance<4. {shot.fov_deg=72.;}
            return
        }
    }
    let q=target+dir*2.8;
    shot.eye=[q.x,shot.target[1]+5.,q.y];
    shot.fov_deg=68.;
}
