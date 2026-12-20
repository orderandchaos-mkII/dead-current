use crate::canvas_2d::smooth_freehand_to_bezier;
use crate::catalogue::CELL_SIZE;
use crate::model::{
    key_of, BuildingTransform, CellData, Marker, PlacedProp, Pt2, Scene, Stroke, TerrainNode,
    WallStroke,
};
use crate::road_solver::{point_in_poly, pt_seg_dist, sample_stroke};
use crate::trace_vectorizer::{
    poly_has_self_intersection, populate_painted_zone, PlotLayout, PlotType, ZoneFillConfig,
};
use crate::urban_wfc::count_forecourt_wall_crossings;
use crate::wfc_solver::{solve_scene, SolvedScene};

/// First-principles redesigned **Kestrel V3** — 80s retro-cyberpunk coastal dystopia extraction shooter map (`~274 × 198 m`).
/// Asymmetric non-rectangular port silhouette (NW Ice Quay promontory, deep NE Flooded Estuary Cove,
/// diagonal SW Kiln Railway Cutting, jagged SE Dry Dock Harbor Inlet), broken non-grid street topology with ONLY
/// 4 funneled canal bridges (`C0..C3`), 14 spacious organic districts (`48-68` modular buildings),
/// calibrated `5'6"-6'0"` human-scale furnished interiors, tiered loot economy, distributed threats & AI raider pathing.
pub fn build_kestrel_redesigned() -> Scene {
    let mut scene = Scene {
        name: "kestrel-redesigned".into(),
        ..Default::default()
    };

    // =========================================================================
    // 1. ASYMMETRIC WATER GEOGRAPHY (Winding Central Canal + Curve-Matched NE Estuary Cove + SE Dry Dock Inlet)
    // =========================================================================
    // Winding S-bend Central Canal (10.0m wide) splitting West & East Kestrel into ONLY 4 bridge crossings (C0..C3!)
    scene.strokes.push(Stroke {
        uid: "k_central_canal".into(),
        kind: "bezier".into(),
        closed: false,
        ground_type: "water_canal".into(),
        width: Some(10.0),
        points: None,
        nodes: Some(smooth_freehand_to_bezier(
            &[
                [8.0, -104.0],
                [6.0, -76.0],
                [4.0, -52.0],
                [1.0, -12.0],
                [-4.0, 24.0],
                [-9.0, 62.0],
                [-14.0, 104.0],
            ],
            1.4,
            false,
        )),
        no_auto_wfc: false,
    });

    // Sweeping NW-to-NE Quay Loop Road (wraps cleanly around Pump House Quay connecting Spindle/Exchange Rd to Estuary Quay!)
    // Built first so `k_ne_estuary_cove` shoreline hugs the exact concentric Bezier curve of the road!
    let quay_loop_stroke = Stroke {
        uid: "k_rd_north_east".into(),
        kind: "bezier".into(),
        closed: false,
        ground_type: "road_tarmac".into(),
        width: Some(7.6),
        points: None,
        nodes: Some(smooth_freehand_to_bezier(
            &[
                [18.0, -12.0],
                [16.2, -26.5],
                [17.4, -41.5],
                [25.5, -50.5],
                [42.0, -45.5],
                [62.0, -39.5],
                [80.0, -36.0],
                [124.0, -26.0],
            ],
            1.45,
            false,
        )),
        no_auto_wfc: false,
    };

    // Deep NE Flooded Estuary Cove: shoreline offset concentrically (`7.8m` = 3.8m half-w + 2.2m sidewalk + 1.8m stone quay)
    // along the exact Bezier curve of `k_rd_north_east` so the waterline mirrors the curved harbour road!
    {
        let q_pts = sample_stroke(&quay_loop_stroke, 2.4);
        let quay_off = 7.8f32;
        let mut shore: Vec<Pt2> = Vec::new();
        for i in 0..q_pts.len() {
            let p = q_pts[i];
            let prev = q_pts[i.saturating_sub(1)];
            let next = q_pts[(i + 1).min(q_pts.len() - 1)];
            let mut tx = next[0] - prev[0];
            let mut tz = next[1] - prev[1];
            let tl = tx.hypot(tz).max(1e-5);
            tx /= tl;
            tz /= tl;
            // Left normal of a clockwise-sweeping N->E curve points outward (W/NW/N) toward the Estuary water!
            let nx = tz;
            let nz = -tx;
            let wx = p[0] + nx * quay_off;
            let wz = p[1] + nz * quay_off;
            // Start coastline right north of the C0 footbridge landing and sweep concentrically around the entire NW+NE road curve!
            if (p[1] <= -46.2 || p[0] >= 25.0) && wx >= 8.2 && wx <= 114.5 {
                let wz_safe = if wx < 16.0 { wz.min(-53.5) } else { wz };
                shore.push(Pt2 {
                    x: (wx * 10.0).round() / 10.0,
                    z: (wz_safe * 10.0).round() / 10.0,
                });
            }
        }
        // Build closed CCW/CW polygon: north outer boundary -> right edge -> curved shoreline (E -> W) -> canal junction
        let mut cove_pts = vec![
            Pt2 { x: 7.0, z: -104.0 },
            Pt2 { x: 114.0, z: -104.0 },
        ];
        if let Some(last) = shore.last().copied() {
            cove_pts.push(Pt2 { x: 114.0, z: last.z });
        }
        for sp in shore.into_iter().rev() {
            cove_pts.push(sp);
        }
        cove_pts.push(Pt2 { x: 4.5, z: -55.0 });
        scene.strokes.push(Stroke {
            uid: "k_ne_estuary_cove".into(),
            kind: "poly".into(),
            closed: true,
            ground_type: "water_canal".into(),
            width: None,
            points: Some(cove_pts),
            nodes: None,
            no_auto_wfc: false,
        });
    }
    scene.strokes.push(quay_loop_stroke);

    // Deep SE Dry Dock Harbor Inlet (carves bottom-right so Dry Dock & Timber Wharf overhang an industrial peninsula!)
    scene.strokes.push(Stroke {
        uid: "k_se_drydock_inlet".into(),
        kind: "poly".into(),
        closed: true,
        ground_type: "water_canal".into(),
        width: None,
        points: Some(
            [
                [56.0, 56.0],
                [96.0, 51.0],
                [142.0, 51.0],
                [142.0, 102.0],
                [50.0, 102.0],
            ]
            .iter()
            .map(|p| Pt2 { x: p[0], z: p[1] })
            .collect(),
        ),
        nodes: None,
        no_auto_wfc: false,
    });

    // =========================================================================
    // 2. ASYMMETRIC ORGANIC STREET TOPOLOGY & 4 FUNNELED CANAL BRIDGES (C0..C3)
    //    (Broken towpaths + oblique diagonal collectors -> ZERO Manhattan checkerboard!)
    // =========================================================================
    let mut add_road = |uid: &str, gt: &str, width: f32, pts: &[[f32; 2]]| {
        let nodes = smooth_freehand_to_bezier(pts, 1.35, false);
        scene.strokes.push(Stroke {
            uid: uid.into(),
            kind: "bezier".into(),
            closed: false,
            ground_type: gt.into(),
            width: Some(width),
            points: None,
            nodes: Some(nodes),
            no_auto_wfc: false,
        });
    };

    // --- 4 Curving East-West Tactical Lanes (1 bridge each: C0, C1, C2, C3!) ---
    // Lane 1A: North Ridge Crescent (juts NW at Ice Quay, sweeps down-east over Relay 09 to Bridge C0!)
    add_road(
        "k_rd_north_west",
        "road_tarmac",
        7.6,
        &[[-128.0, -74.0], [-78.0, -70.0], [-44.0, -60.0], [-14.0, -52.0]],
    );
    // Bridge C0: Narrow Steel-Railed North Canal Footbridge (Relay 09 <-> Pump House Quay NW curve!)
    add_road(
        "k_br_c0_footbridge",
        "pavement",
        4.2,
        &[[-14.0, -52.0], [4.0, -51.0], [18.8, -45.8]],
    );

    // Lane 2: Spindle Works -> Bridge C1 -> Exchange Boulevard -> Station North (gentle S-curve!)
    add_road(
        "k_rd_spindle_exchange",
        "road_tarmac",
        7.8,
        &[
            [-128.0, -22.0],
            [-78.0, -16.0],
            [-44.0, -14.0],
            [-14.0, -12.0],
            [18.0, -12.0],
            [52.0, -14.0],
            [86.0, -6.0],
            [126.0, -2.0],
        ],
    );

    // Lane 3: THE LONG ROAD Arterial -> Scale Row -> Weighbridge K-066 -> Bridge C2 -> Station Road
    add_road(
        "k_rd_long_road",
        "road_tarmac",
        9.0,
        &[
            [-120.0, 22.0],
            [-84.0, 25.0],
            [-48.0, 24.0],
            [-18.0, 24.0],
            [18.0, 24.0],
            [52.0, 22.0],
            [80.0, 18.0],
            [126.0, 22.0],
        ],
    );

    // Lane 4: Diagonal SW Kiln Lane -> Tithe Parish -> Bridge C3 (Old Sluice) -> Cold Bunker -> Dry Dock Wharf
    add_road(
        "k_rd_south_sluice",
        "alley_lane",
        5.4,
        &[
            [-96.0, 50.0],
            [-66.0, 68.0],
            [-40.0, 66.0],
            [-22.0, 62.0],
            [14.0, 62.0],
            [48.0, 54.0],
            [84.0, 46.0],
            [120.0, 44.0],
        ],
    );

    // --- Broken & Diagonal N-S Collectors (Forcing genuine lane commitment through Spindle & Pump House!) ---
    // West Outer Dock Road (chamfers diagonally SE along the SW Railway Cutting!)
    add_road(
        "k_rd_west_outer",
        "road_tarmac",
        7.8,
        &[[-128.0, -74.0], [-128.0, -22.0], [-120.0, 22.0], [-96.0, 50.0]],
    );
    // West Bonded-Scale Dog-Leg Spine (curves obliquely toward Tithe Parish!)
    add_road(
        "k_rd_west_spine",
        "road_tarmac",
        7.6,
        &[[-78.0, -70.0], [-78.0, -16.0], [-84.0, 25.0], [-66.0, 68.0]],
    );
    // West Canal Towpath NORTH only (C0 <-> C1; intentionally broken at Spindle Works -> forces interior fights!)
    add_road(
        "k_rd_west_towpath_n",
        "alley_lane",
        5.2,
        &[[-14.0, -52.0], [-14.0, -12.0]],
    );
    // West Canal Towpath SOUTH only (C2 <-> C3)
    add_road(
        "k_rd_west_towpath_s",
        "alley_lane",
        5.2,
        &[[-18.0, 24.0], [-22.0, 62.0]],
    );
    // East Canal Quay SOUTH-MID only (C1 <-> C2 <-> C3; Pump House Quay above C1 is a coastal pocket!)
    add_road(
        "k_rd_east_quay_s",
        "alley_lane",
        5.2,
        &[[18.0, -12.0], [18.0, 24.0], [14.0, 62.0]],
    );
    // Diagonal Station Ring Avenue (sweeps obliquely NE -> SW creating wedge & trapezoidal East districts!)
    add_road(
        "k_rd_east_diag_ring",
        "road_tarmac",
        7.8,
        &[[80.0, -36.0], [86.0, -6.0], [80.0, 18.0], [54.0, 53.0]],
    );
    // East Outer Freight Perimeter (compact angled East edge)
    add_road(
        "k_rd_east_outer",
        "alley_lane",
        5.6,
        &[[124.0, -26.0], [126.0, -2.0], [126.0, 22.0], [120.0, 44.0]],
    );

    // =========================================================================
    // 3. SCULPTED 3D TERRAIN TOPOLOGY (High Ground, Sunken Clinic Cutting & SW Wooded Hillside)
    // =========================================================================
    scene.terrain_nodes = vec![
        // Relay 09 High Ridge (NW Dorms elevated +4.8m overwatch down across the canal & Spindle!)
        TerrainNode { uid: "k_tn_relay_ridge".into(), kind: "hill".into(), x: -46.0, z: -64.0, radius: 36.0, height: 4.8 },
        // Kiln Wooded SW Railway Cutting Hillside (asymmetric SW slope elevating Tithe Parish!)
        TerrainNode { uid: "k_tn_kiln_hill".into(), kind: "hill".into(), x: -94.0, z: 68.0, radius: 38.0, height: 4.1 },
        // Exchange Civic Rise (lifts Exchange Square gently above the canal towpath)
        TerrainNode { uid: "k_tn_exchange_rise".into(), kind: "plateau".into(), x: 52.0, z: 3.0, radius: 32.0, height: 2.3 },
        // Boarding Terraces NE Slope (elevated East overwatch overlooking Estuary Cove!)
        TerrainNode { uid: "k_tn_boarding_slope".into(), kind: "hill".into(), x: 106.0, z: -18.0, radius: 28.0, height: 3.4 },
        // Cold Bunker Sunken Ward Cutting (recessed -1.4m hollow for high-tension med-clinic approaches!)
        TerrainNode { uid: "k_tn_cold_divot".into(), kind: "divot".into(), x: 34.0, z: 42.0, radius: 20.0, height: 1.4 },
    ];

    // =========================================================================
    // 4. HERO KESTREL LANDMARK BUILDINGS (22 Bespoke Macro-Compass Anchors!)
    //    Positioned cleanly inside their asymmetric districts so `populate_painted_zone`
    //    packs 30-45 additional street-aligned buildings, yards, carparks & gardens around them!
    // =========================================================================
    let mut stage_gx = 200i32;
    let stage_gz = -60i32;

    let mut place_hero = |bid: &str,
                          btype: &str,
                          w_cells: i32,
                          d_cells: i32,
                          floors: u32,
                          cx: f32,
                          cz: f32,
                          angle: f32,
                          sign_text: Option<&str>,
                          sign_tone: Option<&str>,
                          cladding: Option<&str>,
                          paint: Option<&str>| {
        let gx0 = stage_gx;
        let gz0 = stage_gz;
        stage_gx += w_cells + 4;
        for dz in 0..d_cells {
            for dx in 0..w_cells {
                scene.cells.insert(
                    key_of(gx0 + dx, gz0 + dz),
                    CellData {
                        building_id: bid.into(),
                        btype: btype.into(),
                        floors: Some(floors),
                        room_override: None,
                        floor_override: None,
                        cladding: cladding.map(|s| s.into()),
                        paint: paint.map(|s| s.into()),
                        trim: None,
                        roof: if bid=="k_relay_09"{Some("flat".into())}else{None},
                        sign_text: sign_text.map(|s| s.into()),
                        sign_tone: sign_tone.map(|s| s.into()),
                        door_overrides: None,
                    },
                );
            }
        }
        let lcx = (gx0 as f32 + w_cells as f32 * 0.5) * CELL_SIZE;
        let lcz = (gz0 as f32 + d_cells as f32 * 0.5) * CELL_SIZE;
        scene.transforms.insert(
            bid.into(),
            BuildingTransform {
                ox: ((cx - lcx) * 100.0).round() / 100.0,
                oy: 0.0,
                oz: ((cz - lcz) * 100.0).round() / 100.0,
                angle: (angle * 10000.0).round() / 10000.0,
            },
        );
    };

    // K1 · Ice Docks & Bonded Store (West Outer — Big Red Customs Anchors)
    place_hero("k_ice_docks", "warehouse", 5, 4, 1, -110.0, -56.0, 0.0, Some("ICE DOCKS"), Some("blue"), Some("corrugated"), Some("ocean"));
    place_hero("k_bonded_store", "warehouse", 5, 4, 1, -110.0, -5.0, 0.0, Some("BONDED"), Some("gold"), Some("brick"), Some("clay"));

    // K2 · Relay 09 Ridge (NW Elevated Dorms & Signal Post)
    place_hero("k_relay_09", "post_office", 4, 3, 2, -48.0, -49.0, 0.0, Some("RELAY 09"), Some("rose"), Some("concrete"), Some("smoke"));
    place_hero("k_relay_dorms_w", "studio_apartment", 4, 3, 3, -64.0, -29.0, 0.0, Some("BLOCK A"), Some("mint"), None, None);
    place_hero("k_relay_dorms_e", "terrace", 4, 3, 3, -27.0, -27.0, 0.0, Some("BLOCK B"), Some("mint"), None, None);

    // K3 · Spindle Works Fortress (West-Central — Customs Skeleton w/ Smokestack + 2F Steel Gangway!)
    place_hero("k_spindle_mill", "lumber_mill", 5, 3, 1, -59.0, -2.5, 0.0, Some("SPINDLE"), Some("gold"), Some("brick"), Some("clay"));
    place_hero("k_spindle_shop", "workshop", 4, 3, 1, -36.5, -2.5, 0.0, Some("WORKS 02"), Some("blue"), Some("corrugated"), Some("slate"));
    // 2F Steel Catwalk Gangway spanning high between Spindle Mill & Spindle Works 02!
    place_hero("k_spindle_catwalk", "gangway", 3, 1, 2, -47.0, -2.5, 0.0, None, None, None, None);

    // K4 · Venn CRT & Scale Row Highstreet (SW-Central Neon Commercial Fronting Long Road!)
    place_hero("k_venn_crt", "video_store", 4, 3, 2, -64.0, 14.0, 0.0, Some("VENN CRT"), Some("rose"), Some("tile"), Some("plum"));
    place_hero("k_scale_books", "bookshop", 4, 3, 2, -50.0, 14.0, 0.0, Some("BOOKS"), Some("mint"), None, None);
    place_hero("k_scale_diner", "diner", 4, 3, 1, -96.0, 35.0, 0.0, Some("SCALE DINER"), Some("gold"), None, None);

    // K5 · Tithe Parish Church (SW Spire Silhouette Landmark!)
    place_hero("k_tithe_church", "church", 4, 4, 1, -63.0, 41.0, 0.0, Some("ST JUDE"), Some("rose"), Some("stone"), Some("chalk"));

    // K6 · Weighbridge K-066 Petrol & Forecourt (North wall 9m south of Long Road z=24, 12m west of towpath -> LOCKED NORTH!)
    place_hero("k_weighbridge_gas", "gas_station", 5, 3, 1, -38.0, 37.5, std::f32::consts::PI, Some("K-066"), Some("rose"), None, None);

    // K7 · Pump House, Ferry Shed & Anchor Quay (NE Waterfront overlooking Estuary Cove & X3 Ferry Slip!)
    place_hero("k_pump_house", "workshop", 5, 3, 1, 33.0, -28.0, 0.0, Some("PUMP HOUSE"), Some("mint"), Some("brick"), Some("brine"));
    place_hero("k_ferry_shed", "garage", 4, 3, 1, 51.0, -26.5, 0.0, Some("FERRY SHED"), Some("blue"), Some("corrugated"), Some("ocean"));
    place_hero("k_ferry_pub", "restaurant", 4, 3, 2, 66.5, -23.0, 0.0, Some("ANCHOR"), Some("gold"), None, None);

    // K8 · Exchange Square (East-Central Civic Core enclosing Cobbled Town Square on ALL 4 sides!)
    place_hero("k_exchange_post", "post_office", 4, 3, 2, 32.0, -2.0, 0.0, Some("EXCHANGE"), Some("gold"), Some("stone"), Some("chalk"));
    place_hero("k_exchange_hotel", "hotel", 4, 3, 3, 32.0, 12.0, std::f32::consts::PI, Some("HOTEL"), Some("blue"), None, None);
    place_hero("k_exchange_cafe", "diner", 4, 2, 1, 46.0, -4.0, 0.0, Some("EXCH CAFE"), Some("rose"), None, None);
    place_hero("k_exchange_market", "grocer", 4, 2, 2, 46.0, 9.6, std::f32::consts::PI, Some("MARKET"), Some("mint"), None, None);
    place_hero("k_exchange_lib", "library", 4, 3, 2, 58.7, 3.0, std::f32::consts::FRAC_PI_2, Some("LIBRARY"), Some("blue"), None, None);

    // K9 · Boarding Terraces & Station Road (Far East)
    place_hero("k_boarding_n", "terrace", 4, 3, 3, 95.0, -20.5, 0.0, None, None, None, None);
    place_hero("k_station_arcade", "arcade", 4, 3, 1, 94.5, 9.0, std::f32::consts::PI, Some("ARCADE"), Some("rose"), None, None);

    // K10 · Cold Bunker Clinic + Ward Cut Cottage & Dry Dock Peninsula (SE Harbor Overhang!)
    place_hero("k_cold_bunker", "pharmacy", 5, 3, 2, 31.0, 35.0, 0.0, Some("COLD BUNKER"), Some("mint"), Some("concrete"), Some("smoke"));
    place_hero("k_ward_cottage", "house", 3, 3, 2, 50.0, 33.5, 0.0, None, None, None, None);
    place_hero("k_dry_dock_hall", "warehouse", 5, 4, 1, 86.5, 33.0, 0.0, Some("DRY DOCK"), Some("gold"), Some("corrugated"), Some("slate"));
    place_hero("k_dry_dock_mill", "lumber_mill", 4, 3, 1, 109.5, 32.5, 0.0, Some("TIMBER WHARF"), Some("gold"), None, None);

    // =========================================================================
    // 5. POPULATE ALL 14 SPACIOUS ASYMMETRIC CADASTRAL DISTRICTS!
    // =========================================================================
    struct DistSpec {
        code: &'static str,
        name: &'static str,
        plot_type: PlotType,
        layout: PlotLayout,
        target_count: usize,
        min_scale: f32,
        max_scale: f32,
        carve_yards: bool,
        inner_walls: bool,
        seed: u32,
        poly: &'static [[f32; 2]],
    }

    let district_specs: &[DistSpec] = &[
        // K1A: Ice Docks Cold Store & Container Yard (NW Promontory Industrial, ~38x42m!)
        DistSpec {
            code: "K1A",
            name: "Ice Docks",
            plot_type: PlotType::Industrial,
            layout: PlotLayout::DeepInterior,
            target_count: 4,
            min_scale: 0.85,
            max_scale: 1.28,
            carve_yards: true,
            inner_walls: true,
            seed: 101,
            poly: &[[-121.0, -68.0], [-84.0, -64.0], [-84.0, -28.0], [-121.0, -28.0]],
        },
        // K1B: Bonded Store Customs Yard (North half industrial compound; South half reserved for bounded staff carpark!)
        DistSpec {
            code: "K1B",
            name: "Bonded Store",
            plot_type: PlotType::Industrial,
            layout: PlotLayout::DeepInterior,
            target_count: 3,
            min_scale: 0.80,
            max_scale: 1.22,
            carve_yards: true,
            inner_walls: true,
            seed: 102,
            poly: &[[-121.0, -15.0], [-85.0, -10.0], [-88.0, 4.0], [-118.0, 4.0]],
        },
        // K2: Relay 09 High Ground (NW Dorms & Terraced Gardens, ~52x40m!)
        DistSpec {
            code: "K2",
            name: "Relay 09 Ridge",
            plot_type: PlotType::Apartments,
            layout: PlotLayout::SetBack,
            target_count: 7,
            min_scale: 0.78,
            max_scale: 1.12,
            carve_yards: true,
            inner_walls: true,
            seed: 201,
            poly: &[[-72.0, -62.0], [-20.0, -46.0], [-20.0, -19.0], [-72.0, -22.0]],
        },
        // K3: Spindle Works Fortress (West-Central Industrial reaching right to canal embankment!)
        DistSpec {
            code: "K3",
            name: "Spindle Works",
            plot_type: PlotType::Industrial,
            layout: PlotLayout::DeepInterior,
            target_count: 5,
            min_scale: 0.82,
            max_scale: 1.22,
            carve_yards: true,
            inner_walls: true,
            seed: 301,
            poly: &[[-72.0, -9.0], [-9.0, -5.0], [-11.0, 7.0], [-74.0, 6.0]],
        },
        // K4A: Venn CRT & Scale Row North Highstreet (Neon Commercial Row + Rear Delivery Yards!)
        DistSpec {
            code: "K4A",
            name: "Venn CRT Row",
            plot_type: PlotType::Commercial,
            layout: PlotLayout::RoadAdjacent,
            target_count: 6,
            min_scale: 0.72,
            max_scale: 1.05,
            carve_yards: true,
            inner_walls: true,
            seed: 401,
            poly: &[[-75.0, 8.0], [-12.0, 8.0], [-14.0, 18.0], [-76.0, 19.0]],
        },
        // K4B: Scale Diner & West High St (Angled SW Commercial Wedge + Bounded Customer Carpark!)
        DistSpec {
            code: "K4B",
            name: "Scale Row High St",
            plot_type: PlotType::Commercial,
            layout: PlotLayout::RoadAdjacent,
            target_count: 4,
            min_scale: 0.75,
            max_scale: 1.10,
            carve_yards: true,
            inner_walls: true,
            seed: 402,
            poly: &[[-113.0, 29.0], [-88.0, 31.0], [-73.0, 56.0], [-94.0, 45.0]],
        },
        // K5: Kiln Cottages & Tithe Parish (SW Diagonal Hillside Residential + Churchyard + Private Gardens!)
        DistSpec {
            code: "K5",
            name: "Kiln & Tithe",
            plot_type: PlotType::ResidentialSuburban,
            layout: PlotLayout::SetBack,
            target_count: 5,
            min_scale: 0.72,
            max_scale: 1.00,
            carve_yards: true,
            inner_walls: true,
            seed: 501,
            poly: &[[-77.0, 31.0], [-49.0, 30.0], [-49.0, 60.0], [-64.0, 61.0]],
        },
        // K6: Weighbridge K-066 Forecourt Yard (Center-South New Gas facing NORTH onto Long Road!)
        DistSpec {
            code: "K6",
            name: "Weighbridge K-066",
            plot_type: PlotType::ForecourtTransit,
            layout: PlotLayout::SetBack,
            target_count: 3,
            min_scale: 0.78,
            max_scale: 1.05,
            carve_yards: true,
            inner_walls: true,
            seed: 601,
            poly: &[[-47.0, 30.0], [-25.0, 30.0], [-27.0, 57.0], [-47.0, 58.0]],
        },
        // K7: Pump House & Anchor Estuary Quay (Massive NE Waterfront Peninsula framed by the curved Quay Loop!)
        DistSpec {
            code: "K7",
            name: "Pump House Quay",
            plot_type: PlotType::WaterfrontDock,
            layout: PlotLayout::RoadAdjacent,
            target_count: 5,
            min_scale: 0.80,
            max_scale: 1.18,
            carve_yards: true,
            inner_walls: true,
            seed: 701,
            poly: &[[23.5, -40.5], [44.0, -37.0], [73.5, -29.5], [77.5, -14.5], [24.0, -19.0]],
        },
        // K8: Exchange Square & Market Quarter (Massive East-Central Civic Core + Commercial Highstreet!)
        DistSpec {
            code: "K8",
            name: "Exchange & Market",
            plot_type: PlotType::Commercial,
            layout: PlotLayout::RoadAdjacent,
            target_count: 8,
            min_scale: 0.76,
            max_scale: 1.12,
            carve_yards: true,
            inner_walls: true,
            seed: 801,
            poly: &[[24.0, -6.5], [79.0, -1.0], [74.0, 14.5], [24.0, 17.5]],
        },
        // K9A: Boarding Terraces (Elevated NE Coastal Terrace Rowhouses — street-flush UK terraces w/ rear gardens!)
        DistSpec {
            code: "K9A",
            name: "Boarding Terraces",
            plot_type: PlotType::ResidentialTerrace,
            layout: PlotLayout::RoadAdjacent,
            target_count: 5,
            min_scale: 0.68,
            max_scale: 0.95,
            carve_yards: true,
            inner_walls: true,
            seed: 901,
            poly: &[[86.0, -30.0], [119.0, -21.0], [119.0, -8.0], [90.0, -12.0]],
        },
        // K9B: Station Road Commercial Strip (West half shops; East half reserved for bounded Commuter Carpark!)
        DistSpec {
            code: "K9B",
            name: "Station Road",
            plot_type: PlotType::Commercial,
            layout: PlotLayout::RoadAdjacent,
            target_count: 3,
            min_scale: 0.72,
            max_scale: 1.05,
            carve_yards: true,
            inner_walls: true,
            seed: 902,
            poly: &[[89.0, 0.0], [103.5, 1.5], [103.5, 15.0], [87.0, 14.0]],
        },
        // K10A: Cold Bunker & Ward Cut Gardens (Sunken Med Clinic + Cottage Gardens Wedge!)
        DistSpec {
            code: "K10A",
            name: "Cold Bunker & Ward Cut",
            plot_type: PlotType::ResidentialSuburban,
            layout: PlotLayout::SetBack,
            target_count: 5,
            min_scale: 0.68,
            max_scale: 0.95,
            carve_yards: true,
            inner_walls: true,
            seed: 1001,
            poly: &[[23.0, 29.5], [68.0, 25.0], [49.0, 49.0], [20.0, 56.0]],
        },
        // K10B: Dry Dock Peninsula (SE Harbor Industrial Lumber, Brick & Container Compound!)
        DistSpec {
            code: "K10B",
            name: "Dry Dock Peninsula",
            plot_type: PlotType::Industrial,
            layout: PlotLayout::DeepInterior,
            target_count: 4,
            min_scale: 0.80,
            max_scale: 1.22,
            carve_yards: true,
            inner_walls: true,
            seed: 1002,
            poly: &[[78.0, 25.0], [120.0, 27.0], [114.0, 39.5], [68.0, 46.0]],
        },
    ];

    for spec in district_specs {
        let solved_step = solve_scene(&scene);
        let cfg = ZoneFillConfig {
            plot_type: spec.plot_type,
            layout: spec.layout,
            min_scale: spec.min_scale,
            max_scale: spec.max_scale,
            density: 0.85,
            setback_m: None,
            target_count: spec.target_count,
            carve_yards: spec.carve_yards,
            inner_walls: spec.inner_walls,
            save_district: true,
            seed: spec.seed,
        };
        let _res = populate_painted_zone(&mut scene, &solved_step, spec.poly, &cfg);
        if let Some(d) = scene.districts.last_mut() {
            d.code = spec.code.into();
            d.name = spec.name.into();
        }
    }

    // Add dedicated cobbled Exchange Town Square plaza right between Exchange Post, Cafe, Market, Library & Hotel!
    scene.strokes.push(Stroke {
        uid: "k_exchange_plaza".into(),
        kind: "poly".into(),
        closed: true,
        ground_type: "common_plaza".into(),
        width: None,
        points: Some(vec![
            Pt2 { x: 42.0, z: 0.5 },
            Pt2 { x: 58.0, z: 0.5 },
            Pt2 { x: 58.0, z: 9.5 },
            Pt2 { x: 42.0, z: 9.5 },
        ]),
        nodes: None,
        no_auto_wfc: false,
    });

    // 2 Dedicated Bounded Off-Street BS 8300 Carparks (one West Bank, one East Bank — crisp walled bays + 80s vehicles!)
    // 1. Bonded Store Freight & Staff Carpark (West Mid — south of Bonded Store)
    scene.strokes.push(Stroke {
        uid: "k_cp_bonded".into(),
        kind: "poly".into(),
        closed: true,
        ground_type: "carpark".into(),
        width: None,
        points: Some(vec![
            Pt2 { x: -115.0, z: 4.5 },
            Pt2 { x: -90.0, z: 4.5 },
            Pt2 { x: -90.0, z: 16.5 },
            Pt2 { x: -114.0, z: 15.5 },
        ]),
        nodes: None,
        no_auto_wfc: false,
    });
    // 2. Station Road Commuter Carpark (East Mid — east of Station Road Arcade)
    scene.strokes.push(Stroke {
        uid: "k_cp_station".into(),
        kind: "poly".into(),
        closed: true,
        ground_type: "carpark".into(),
        width: None,
        points: Some(vec![
            Pt2 { x: 104.5, z: 2.5 },
            Pt2 { x: 120.5, z: 3.5 },
            Pt2 { x: 120.5, z: 15.5 },
            Pt2 { x: 104.5, z: 15.0 },
        ]),
        nodes: None,
        no_auto_wfc: false,
    });

    // =========================================================================
    // 6. SIGNATURE 80s RETRO-CYBERPUNK MICRO-LANDMARKS & OUTDOOR TACTICAL LOOT!
    // =========================================================================
    let mut push_prop = |uid: &str, src: &str, aid: &str, title: &str, x: f32, z: f32, angle: f32, bounds: [f32; 3]| {
        scene.props.push(PlacedProp {
            uid: uid.into(),
            source: src.into(),
            asset_id: aid.into(),
            title: title.into(),
            x,
            // Height above the local hillside to the Relay 09 roof slab.
            y: if aid=="rooftop-dish-array" {8.30045}else{0.0},
            z,
            angle,
            scale: 1.0,
            bounds,
        });
    };

    // Hero 80s Retro-Noir orientation props
    push_prop("k_pr_relay_dish", "review", "rooftop-dish-array", "Relay 09 Microwave Array", -48.0, -49.0, 0.2, [1.6, 2.8, 1.4]);
    push_prop("k_pr_vhs_drop", "review", "vhs-drop-box", "Venn CRT Night Drop", -62.49408, 19.41097, 0.0, [0.8, 1.4, 0.9]);
    push_prop("k_pr_diner_sign", "review", "diner-neon-signpost", "Scale Row Diner Pylon", -91.87043, 31.0384, 3.14159, [2.4, 4.1, 0.7]);
    push_prop("k_pr_gas_totem", "review", "neon-totem-sign", "K-066 Forecourt Totem", -28.5642, 32.14334, -3.13676, [1.6, 4.6, 0.7]);
    push_prop("k_pr_pump_term", "review", "cyber-terminal-kiosk", "Pump House Sluice Terminal", 27.0, -33.18, 3.14159, [0.9, 2.8, 0.9]);
    push_prop("k_pr_exch_phone", "review", "retro-payphone-kiosk", "Exchange Video-Payphone", 44.49997, 5.74002, -3.14159, [1.3, 2.6, 1.4]);
    push_prop("k_pr_exch_press", "review", "curb-newspaper-boxes", "Exchange Press Boxes", 50.49997, 6.07997, -3.14159, [1.9, 1.4, 0.6]);
    push_prop("k_pr_station_vend", "review", "crt-vending-bank", "Station Rd Vending Bank", 92.93327, 12.05344, 1e-05, [1.1, 2.1, 0.9]);
    push_prop("k_pr_drydock_beacon", "review", "cyber-terminal-kiosk", "Dry Dock Winch Console", 94.84326, 41.10117, 0.0, [0.9, 2.8, 0.9]);

    // Outdoor Registered Tactical Loot Containers (risk/reward magnets across ALL 4 lanes!)
    push_prop("k_loot_ice_freight", "container", "Freight", "Ice Docks Freight Crate", -113.0, -49.3895, 0.0, [0.9, 0.7, 0.7]);
    push_prop("k_loot_bonded_wpn", "container", "WeaponCrate", "Bonded Customs Weapon Crate", -113.0, 1.51265, 0.0, [1.3, 0.4, 0.5]);
    push_prop("k_loot_relay_vault", "container", "Vault", "Relay 09 Authority Vault", -38.98698, -46.20125, -1.88199, [0.8, 0.9, 0.6]);
    push_prop("k_loot_spindle_wpn", "container", "WeaponCrate", "Spindle Works Weapon Crate", -46.30831, -7.82848, -3.12893, [1.3, 0.4, 0.5]);
    push_prop("k_loot_spindle_pod", "container", "Pod", "Spindle Yard Weapon Pod", -27.5839, 4.9577, 3.08793, [0.9, 0.3, 0.5]);
    push_prop("k_loot_venn_cash", "container", "Cash", "Venn CRT Back-Alley Cash", -57.60503, 10.77097, 1.5708, [0.4, 0.2, 0.3]);
    push_prop("k_loot_kiln_duffel", "container", "Duffel", "Tithe Churchyard Duffel", -54.4837, 51.41953, -3.06069, [0.7, 0.3, 0.4]);
    push_prop("k_loot_gas_svc", "container", "Service", "Weighbridge Mechanic Box", -45.86819, 44.06103, -1.57079, [0.5, 0.4, 0.3]);
    push_prop("k_loot_pump_drum", "container", "Drum", "Pump House Watertight Drum", 43.50341, -35.62348, -0.24207, [0.5, 0.7, 0.5]);
    push_prop("k_loot_exch_vault", "container", "Vault", "Exchange Square Vault", 41.49997, 6.02044, -3.14159, [0.8, 0.9, 0.6]);
    push_prop("k_loot_bunker_med1", "container", "Medic", "Cold Bunker Med Case A", 34.01709, 40.11194, 0.0, [0.5, 0.4, 0.3]);
    push_prop("k_loot_bunker_med2", "container", "Medic", "Cold Bunker Med Case B", 38.91644, 38.21258, 1.5708, [0.5, 0.4, 0.3]);
    push_prop("k_loot_drydock_wpn", "container", "WeaponCrate", "Dry Dock Slipway Weapon Crate", 96.85591, 35.92117, 1.5708, [1.3, 0.4, 0.5]);
    push_prop("k_loot_drydock_frt", "container", "Freight", "Dry Dock Timber Freight Crate", 111.0, 37.6105, 0.0, [0.9, 0.7, 0.7]);
    push_prop("k_loot_board_suit", "container", "Suitcase", "Boarding Terraces Suitcase", 107.77756, -17.38318, -1.6522, [0.7, 0.3, 0.5]);

    // =========================================================================
    // 7. 12 STAGGERED PERIMETER SPAWNS (>= 42m separation!), 4 EXTRACTS, 7 MILITIA, 4 HORRORS & 5 ROADBLOCKS!
    // =========================================================================
    let mut add_marker = |uid: &str, kind: &str, x: f32, z: f32, label: &str| {
        scene.markers.push(Marker {
            uid: uid.into(),
            kind: kind.into(),
            x,
            z,
            label: label.into(),
        });
    };

    // 6 West Bank Perimeter Spawns (min separation >= 42.8 m, zero spawn-to-spawn direct sightlines!)
    add_marker("k_sp_01", "player_spawn", -134.0, -76.0, "P1 · Ice Quay North");
    add_marker("k_sp_02", "player_spawn", -134.0, -22.0, "P2 · Bonded West Gate");
    add_marker("k_sp_03", "player_spawn", -126.0, 24.0, "P3 · West Long Road");
    add_marker("k_sp_04", "player_spawn", -100.0, 58.0, "P4 · Kiln SW Ridge");
    add_marker("k_sp_05", "player_spawn", -58.0, 74.0, "P5 · Tithe Orchard");
    add_marker("k_sp_06", "player_spawn", -52.0, -74.0, "P6 · Relay North Spur (Dorms Rush)");

    // 6 East Bank Perimeter Spawns (min separation >= 42.0 m!)
    add_marker("k_sp_07", "player_spawn", 86.0, -39.5, "P7 · Estuary East Gate");
    add_marker("k_sp_08", "player_spawn", 130.0, -36.0, "P8 · Boarding Terraces NE");
    add_marker("k_sp_09", "player_spawn", 134.0, 6.0, "P9 · East Freight Spur");
    add_marker("k_sp_10", "player_spawn", 125.0, 47.0, "P10 · Dry Dock Slipway");
    add_marker("k_sp_11", "player_spawn", 46.0, 62.0, "P11 · Ward Cut South (Med Rush)");
    add_marker("k_sp_12", "player_spawn", 4.0, 72.0, "P12 · East Sluice Bank");

    // 4 Asymmetric Non-Corner Extractions (Opposite-Bank Assignment!)
    add_marker("k_ex_01", "extract", -86.0, -78.0, "X1 · Pine Tunnel Cut (East Spawns)");
    add_marker("k_ex_02", "extract", -34.0, 72.0, "X2 · Old Sluice Underpass (East Spawns)");
    add_marker("k_ex_03", "extract", 42.0, -51.5, "X3 · Estuary Ferry Slip (West Spawns · Boat)");
    add_marker("k_ex_04", "extract", 128.0, -14.0, "X4 · East Freight Bunker ZB-04 (West Spawns)");

    // 7 Distributed Militia Patrol Zones (West Outer, NW, West-Mid, Center, East-Mid, SE-Mid, Far SE!)
    add_marker("k_mil_01", "militia_zone", -102.0, 6.0, "Militia · Bonded Store Yard");
    add_marker("k_mil_02", "militia_zone", -46.0, -40.0, "Militia · Relay 09 Ridge");
    add_marker("k_mil_03", "militia_zone", -46.0, -12.0, "Militia · Spindle Works Fortress");
    add_marker("k_mil_04", "militia_zone", -36.0, 24.5, "Militia · Weighbridge K-066");
    add_marker("k_mil_05", "militia_zone", 48.0, 6.0, "Militia · Exchange Town Square");
    add_marker("k_mil_06", "militia_zone", 34.0, 44.0, "Militia · Cold Bunker Clinic");
    add_marker("k_mil_07", "militia_zone", 94.0, 34.0, "Militia · Dry Dock Peninsula");

    // 4 Flank Horror Lairs (placed on quiet bypass lanes so dodging gunfire still brings Horror tension!)
    add_marker("k_hor_01", "horror_zone", -56.0, 56.0, "Horror · Tithe Parish & Old Sluice");
    add_marker("k_hor_02", "horror_zone", -68.0, 6.0, "Horror · Spindle Dark Alley");
    add_marker("k_hor_03", "horror_zone", 26.5, -35.0, "Horror · Pump House Spillway");
    add_marker("k_hor_04", "horror_zone", 104.0, -16.0, "Horror · Boarding Terraces Cellars");

    // 5 Tactical Authority Roadblocks (forcing Customs-style lane commitment & cover chicanes!)
    add_marker("k_rb_01", "roadblock", -78.0, -42.0, "Checkpoint · Bonded North");
    add_marker("k_rb_02", "roadblock", -60.0, 24.5, "Barricade · Scale Row Long Rd");
    add_marker("k_rb_03", "roadblock", 16.0, 24.0, "Choke · C2 Weighbridge Bridge East");
    add_marker("k_rb_04", "roadblock", 70.0, -10.0, "Barricade · Exchange East");
    add_marker("k_rb_05", "roadblock", 76.0, 30.0, "Checkpoint · Dry Dock Gate");

    // Angled SW Railway Cutting Concrete Retaining Wall framing the asymmetric SW edge!
    scene.walls.push(WallStroke {
        uid: "k_sw_rail_retaining".into(),
        kind: "poly".into(),
        wall_type: "retaining_wall".into(),
        points: Some(vec![
            Pt2 { x: -122.0, z: 32.0 },
            Pt2 { x: -100.0, z: 58.0 },
            Pt2 { x: -66.0, z: 74.0 },
            Pt2 { x: -38.0, z: 76.0 },
        ]),
        nodes: None,
        panel_width: None,
    });

    scene
}

/// Comprehensive automated level-design, geometry, scale & interior-walkway audit for ANY Studio scene!
#[derive(Debug, Default)]
pub struct SceneAuditReport {
    pub buildings: usize,
    pub bldg_overlaps: usize,
    pub bldg_in_water: usize,
    pub fc_wall_crossings: usize,
    pub bowtie_districts: usize,
    pub interior_door_blocks: usize,
    pub player_spawns: usize,
    pub min_spawn_sep_m: f32,
    pub bad_spawns: usize,
    pub extracts: usize,
    pub carpark_bays: usize,
    pub yard_storage_props: usize,
    pub walls_total: usize,
    pub issues: Vec<String>,
}

pub fn audit_scene_integrity(scene: &Scene, solved: &SolvedScene) -> SceneAuditReport {
    let mut rep = SceneAuditReport {
        buildings: solved.buildings.len(),
        fc_wall_crossings: count_forecourt_wall_crossings(&solved.urban),
        carpark_bays: solved.urban.wheel_stops.len(),
        yard_storage_props: solved
            .urban
            .auto_props
            .iter()
            .filter(|p| p.kind.starts_with("yard_") || p.kind == "plaza" || p.kind == "garden")
            .count(),
        walls_total: scene.walls.len() + solved.urban.auto_walls.len(),
        min_spawn_sep_m: f32::INFINITY,
        ..Default::default()
    };

    // 0. Check district polygons for self-intersections / bowtie spikes
    for d in &scene.districts {
        let pts: Vec<[f32; 2]> = d.points.iter().map(|p| [p.x, p.z]).collect();
        if poly_has_self_intersection(&pts) {
            rep.bowtie_districts += 1;
            rep.issues.push(format!(
                "District '{} {}' polygon has self-intersection/bowtie!",
                d.code, d.name
            ));
        }
    }

    // 1. Check building-to-building world-space overlaps, dry-land footing & interior door clearance!
    for i in 0..solved.buildings.len() {
        let ba = &solved.buildings[i];
        if ba.spec.is_structure.is_some() {
            continue;
        }
        if solved.terrain.is_underwater(ba.world_bounds.cx, ba.world_bounds.cz) {
            rep.bldg_in_water += 1;
            rep.issues.push(format!(
                "Building '{}' center ({:.1},{:.1}) is underwater!",
                ba.id, ba.world_bounds.cx, ba.world_bounds.cz
            ));
        }
        let mut door_pts: Vec<[f32; 2]> = Vec::new();
        for e in &ba.edges {
            if e.has_door {
                door_pts.push(crate::wfc_solver::local_to_world_xf(&ba.xform, e.wx, e.wz));
            }
        }
        for p in &ba.partitions {
            if p.has_door {
                door_pts.push(crate::wfc_solver::local_to_world_xf(&ba.xform, p.wx, p.wz));
            }
        }
        for ip in &ba.interior_props {
            let pr = (ip.bounds[0].max(ip.bounds[2]) * 0.5).clamp(0.18, 1.2);
            for dp in &door_pts {
                let d = (ip.wx - dp[0]).hypot(ip.wz - dp[1]);
                if d < 0.72 + pr * 0.65 {
                    rep.interior_door_blocks += 1;
                    rep.issues.push(format!(
                        "Interior prop '{}' in '{}' too close to door ({:.2}m)",
                        ip.asset_id, ba.id, d
                    ));
                    break;
                }
            }
        }

        for j in (i + 1)..solved.buildings.len() {
            let bb = &solved.buildings[j];
            if bb.spec.is_structure.is_some() {
                continue;
            }
            let ox = ba.world_bounds.x1.min(bb.world_bounds.x1) - ba.world_bounds.x0.max(bb.world_bounds.x0);
            let oz = ba.world_bounds.z1.min(bb.world_bounds.z1) - ba.world_bounds.z0.max(bb.world_bounds.z0);
            if ox > 0.6 && oz > 0.6 {
                let mut hit = false;
                for ca in &ba.cells {
                    let pa = crate::wfc_solver::local_to_world_xf(
                        &ba.xform,
                        (ca.gx as f32 + 0.5) * CELL_SIZE,
                        (ca.gz as f32 + 0.5) * CELL_SIZE,
                    );
                    let lb = crate::wfc_solver::world_to_local_xf(&bb.xform, pa[0], pa[1]);
                    if lb[0] >= bb.bounds.x0 + 0.35
                        && lb[0] <= bb.bounds.x1 - 0.35
                        && lb[1] >= bb.bounds.z0 + 0.35
                        && lb[1] <= bb.bounds.z1 - 0.35
                    {
                        hit = true;
                        break;
                    }
                }
                if hit {
                    rep.bldg_overlaps += 1;
                    rep.issues.push(format!("Overlap between '{}' and '{}'", ba.id, bb.id));
                }
            }
        }
    }

    // 2. Check player spawns & extractions (dry land, clear of building interiors, fair spacing!)
    let water_polys: Vec<&Vec<[f32; 2]>> = solved
        .road_network
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| &cz.pts)
        .collect();
    let mut spawns: Vec<[f32; 2]> = Vec::new();
    for m in &scene.markers {
        if m.kind == "player_spawn" {
            rep.player_spawns += 1;
            spawns.push([m.x, m.z]);
            let wet = solved.terrain.is_underwater(m.x, m.z)
                || water_polys.iter().any(|p| point_in_poly(m.x, m.z, p));
            let in_bldg = solved.buildings.iter().any(|b| {
                let l = crate::wfc_solver::world_to_local_xf(&b.xform, m.x, m.z);
                l[0] >= b.bounds.x0 - 0.5
                    && l[0] <= b.bounds.x1 + 0.5
                    && l[1] >= b.bounds.z0 - 0.5
                    && l[1] <= b.bounds.z1 + 0.5
            });
            if wet || in_bldg {
                rep.bad_spawns += 1;
                rep.issues.push(format!(
                    "Spawn '{}' ({:.1},{:.1}) wet={} in_bldg={}",
                    m.label, m.x, m.z, wet, in_bldg
                ));
            }
        } else if m.kind == "extract" {
            rep.extracts += 1;
            let wet = solved.terrain.is_underwater(m.x, m.z)
                || water_polys.iter().any(|p| point_in_poly(m.x, m.z, p));
            if wet {
                rep.issues.push(format!("Extract '{}' ({:.1},{:.1}) is underwater!", m.label, m.x, m.z));
            }
        }
    }
    for i in 0..spawns.len() {
        for j in (i + 1)..spawns.len() {
            let d = (spawns[i][0] - spawns[j][0]).hypot(spawns[i][1] - spawns[j][1]);
            rep.min_spawn_sep_m = rep.min_spawn_sep_m.min(d);
        }
    }
    if spawns.len() < 2 {
        rep.min_spawn_sep_m = 0.0;
    }

    // 3. Verify road & sidewalk clearance: NO cell corner of any building may overhang a road or sidewalk!
    for b in &solved.buildings {
        if b.spec.is_structure.is_some() {
            continue;
        }
        let mut worst_pen = 0.0f32;
        for c in &b.cells {
            let x0 = c.gx as f32 * crate::catalogue::CELL_SIZE;
            let z0 = c.gz as f32 * crate::catalogue::CELL_SIZE;
            for [wx, wz] in [
                crate::wfc_solver::local_to_world_xf(&b.xform, x0, z0),
                crate::wfc_solver::local_to_world_xf(&b.xform, x0 + crate::catalogue::CELL_SIZE, z0),
                crate::wfc_solver::local_to_world_xf(&b.xform, x0 + crate::catalogue::CELL_SIZE, z0 + crate::catalogue::CELL_SIZE),
                crate::wfc_solver::local_to_world_xf(&b.xform, x0, z0 + crate::catalogue::CELL_SIZE),
            ] {
                for r in &solved.road_network.roads {
                    if r.is_pavement_band {
                        continue;
                    }
                    let req = r.half_w + r.sidewalk_w - 0.15;
                    for i in 1..r.pts.len() {
                        let d = pt_seg_dist(wx, wz, r.pts[i - 1][0], r.pts[i - 1][1], r.pts[i][0], r.pts[i][1]);
                        if d < req {
                            worst_pen = worst_pen.max(req - d);
                        }
                    }
                }
            }
        }
        if worst_pen > 0.25 {
            rep.issues.push(format!("Building '{}' overhangs road/sidewalk by {:.2}m", b.id, worst_pen));
        }
    }

    rep
}
