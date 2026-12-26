use crate::assets::AssetLibrary;
use crate::canvas_2d::{
    poly_pts_to_bezier_nodes, smooth_freehand_to_bezier, weld_connected_road_strokes,
    BuildPaintMode, Canvas2D, Canvas2DParams, ZonePaintMode,
};
use crate::catalogue::{
    all_building_specs, all_ground_specs, all_wall_specs, ground_spec, wall_spec,
};
use crate::demo_director::{DemoDirector, DemoTickCtx};
use crate::game_export::{
    export_live_bundle_from_memory, find_game_assets_dir, find_game_binary, find_preview_binary,
    write_teleport_bookmark,
};
use crate::gizmo_3d::{Gizmo3DState, GizmoMode};
use crate::history::CommandHistory;
use crate::mesh_builder::{build_scene_mesh, Vertex};
use crate::model::{LayoutMode, Scene, Selection, Tool};
use crate::osm_importer::{load_or_fetch_preset, resolve_and_fetch_osm, OsmMapData, OSM_PRESETS};
use crate::ref_trace::{grab_clipboard_image_macos, pick_image_file_macos, RefTraceMode, RefTraceState};
use crate::renderer_3d::{FlyCamera, GpuSceneResources, Viewport3DCallback};
use crate::trace_vectorizer::{
    delete_district_zone, extract_osm_guides_with_roads, extract_trace_guides_with_roads,
    materialize_guides_to_scene, regenerate_district_zone, simplify_and_enlarge_scene_plots,
    simplify_scene_strokes, snap_and_simplify_zone_polygon, PlotLayout, PlotOverride, PlotType,
    TraceGuidePreview, TraceGuideRoad, VectorizeOptions, VectorizeStats, ZoneFillConfig,
};
use crate::wfc_solver::{contour_snap_to_road, solve_scene, SolvedScene};
use eframe::egui::{self, Color32, RichText};
use eframe::egui_wgpu;
use eframe::wgpu;
use std::fs;
use std::path::PathBuf;
use std::sync::{mpsc, Arc};
use std::time::Instant;

pub struct StudioApp {
    root_dir: PathBuf,
    assets: AssetLibrary,
    scene: Scene,
    solved: Arc<SolvedScene>,
    history: CommandHistory,
    selection: Option<Selection>,
    tool: Tool,
    layout: LayoutMode,
    active_map: String,
    active_building_type: String,
    active_room_type: String,
    active_wall_type: String,
    active_ground_type: String,
    pen_closed: bool,
    build_paint_mode: BuildPaintMode,
    build_brush_size: i32,
    zone_paint_mode: ZonePaintMode,
    zone_fill_cfg: ZoneFillConfig,
    curve_smooth: f32,
    road_width_override: Option<f32>,
    road_auto_snap: bool,
    asset_search: String,
    asset_tab: String,
    stamp_asset: Option<(String, String, String, [f32; 3])>,
    show_pathways: bool,
    show_districts: bool,
    show_contours: bool,
    show_raiders: bool,
    show_loot: bool,
    show_roofs: bool,
    show_markers: bool,
    show_history: bool,
    show_world_check: bool,
    world_check: Option<crate::audit::Report>,
    show_trace_tools: bool,
    left_tab_outliner: bool,
    outliner_search: String,
    unsaved_edits: bool,
    terrain_mode: String,
    terrain_radius: f32,
    terrain_height: f32,
    ref_trace: RefTraceState,
    osm_map: Option<OsmMapData>,
    osm_query: String,
    osm_rx: Option<mpsc::Receiver<Result<OsmMapData, String>>>,
    osm_fetching: bool,
    trace_preview: Option<TraceGuidePreview>,
    selected_plot_id: Option<usize>,
    custom_guide_roads: Option<Vec<TraceGuideRoad>>,
    edit_splines_active: bool,
    draft_spline_width: f32,
    draft_plot_mode: bool,
    slide_ref_active: bool,
    show_level_frame: bool,
    auto_live_trace: bool,
    pending_retrace: bool,
    last_retrace: Instant,
    vec_opts: VectorizeOptions,
    last_vec_stats: Option<VectorizeStats>,
    ruler_active: bool,
    ruler_pts: Vec<[f32; 2]>,
    ruler_target_m: f32,
    cut_y: f32,
    lighting: u32,
    canvas2d: Canvas2D,
    cam3d: FlyCamera,
    gizmo3d: Gizmo3DState,
    target_format: wgpu::TextureFormat,
    pending_mesh: Option<Arc<Vec<Vertex>>>,
    last_mesh_verts: Arc<Vec<Vertex>>,
    auto_sync_game: bool,
    live_sync_rx: Option<mpsc::Receiver<Result<String, String>>>,
    live_sync_busy: bool,
    live_sync_resync_queued: bool,
    live_dirty_since: Option<Instant>,
    live_sync_msg: String,
    game_child: Option<std::process::Child>,
    play_start_fly: bool,
    pending_launch_mode: Option<(bool, bool, bool)>, // (is_full_game, start_fly, play_here)
    tri_count: usize,
    solve_ms: f32,
    mesh_ms: f32,
    start_time: Instant,
    last_frame: Instant,
    fps_smooth: f32,
    status_msg: String,
    save_name: String,
    need_initial_fit: bool,
    last_2d_rect: Option<egui::Rect>,
    last_3d_rect: egui::Rect,
    demo: DemoDirector,
    shot_hide_hud_frames: u8,
    shot_full_window: bool,
    shot_send_next: bool,
}

impl StudioApp {
    pub fn new(cc: &eframe::CreationContext<'_>, demo_blank: bool) -> Self {
        let render_state = cc
            .wgpu_render_state
            .as_ref()
            .expect("wgpu render state required for native Metal 3D viewport");
        let target_format = render_state.target_format;
        render_state
            .renderer
            .write()
            .callback_resources
            .insert(GpuSceneResources::init(render_state));

        // Locate assets directory (works both via `cargo run` from repo root and via Launch .command!)
        let root_dir = Self::find_root_dir();
        let pack_path = root_dir.join("tools/studio-rs/assets/asset-pack.bin");
        let assets = AssetLibrary::load_from_bin(&pack_path).unwrap_or_else(|e| {
            eprintln!("Asset pack warning: {}", e);
            AssetLibrary::default()
        });

        let scene = if demo_blank {
            Scene { name: "blank-demo".into(), ..Default::default() }
        } else {
            Self::load_preset_json(&root_dir, "kestrel.json")
                .unwrap_or_else(crate::kestrel_gen::build_kestrel_redesigned)
        };
        let history = CommandHistory::new(&scene, if demo_blank { "New Blank District" } else { "Load 0 · Kestrel Redesigned" });

        let mut app = Self {
            root_dir,
            assets,
            save_name: scene.name.clone(),
            scene,
            solved: Arc::new(SolvedScene::default()),
            history,
            selection: None,
            tool: Tool::Select,
            layout: LayoutMode::Split,
            active_map: "kestrel".into(),
            active_building_type: "video_store".into(),
            active_room_type: "shopfront".into(),
            active_wall_type: "brick_pier_railings".into(),
            active_ground_type: "road_tarmac".into(),
            pen_closed: false,
            build_paint_mode: BuildPaintMode::PaintBrush,
            build_brush_size: 1,
            zone_paint_mode: ZonePaintMode::FreehandZone,
            zone_fill_cfg: ZoneFillConfig::default(),
            curve_smooth: 1.8,
            road_width_override: None,
            road_auto_snap: true,
            asset_search: String::new(),
            asset_tab: "all".into(),
            stamp_asset: None,
            show_pathways: false,
            show_districts: true,
            show_contours: true,
            show_raiders: true,
            show_loot: true,
            show_roofs: true,
            show_markers: false,
            show_history: false,
            show_world_check: false,
            world_check: None,
            show_trace_tools: false,
            left_tab_outliner: false,
            outliner_search: String::new(),
            unsaved_edits: false,
            terrain_mode: "hill".into(),
            terrain_radius: 12.0,
            terrain_height: 1.4,
            ref_trace: RefTraceState::default(),
            osm_map: None,
            osm_query: "52.0933, 1.3145".into(),
            osm_rx: None,
            osm_fetching: false,
            trace_preview: None,
            selected_plot_id: None,
            custom_guide_roads: None,
            edit_splines_active: false,
            draft_spline_width: crate::streets::STREET,
            draft_plot_mode: false,
            slide_ref_active: false,
            show_level_frame: false,
            auto_live_trace: true,
            pending_retrace: false,
            last_retrace: Instant::now(),
            vec_opts: VectorizeOptions::default(),
            last_vec_stats: None,
            ruler_active: false,
            ruler_pts: Vec::new(),
            ruler_target_m: 100.0,
            cut_y: 999.0,
            lighting: 1, // Dusk (Dead Current)
            canvas2d: Canvas2D::default(),
            cam3d: FlyCamera::default(),
            gizmo3d: Gizmo3DState::default(),
            target_format,
            pending_mesh: None,
            last_mesh_verts: Arc::new(Vec::new()),
            auto_sync_game: false,
            live_sync_rx: None,
            live_sync_busy: false,
            live_sync_resync_queued: false,
            live_dirty_since: None,
            live_sync_msg: String::new(),
            game_child: None,
            play_start_fly: false,
            pending_launch_mode: None,
            tri_count: 0,
            solve_ms: 0.0,
            mesh_ms: 0.0,
            start_time: Instant::now(),
            last_frame: Instant::now(),
            fps_smooth: 60.0,
            status_msg: "Native Rust + Metal GPU ready".into(),
            need_initial_fit: !demo_blank,
            last_2d_rect: None,
            last_3d_rect: egui::Rect::NOTHING,
            demo: if demo_blank { DemoDirector::new_blank_demo() } else { DemoDirector::default() },
            shot_hide_hud_frames: 0,
            shot_full_window: false,
            shot_send_next: false,
        };
        if demo_blank {
            app.active_map = "blank".into();
            app.layout = LayoutMode::Only2D;
            app.lighting = 0;
            app.canvas2d.pan_x = 0.0;
            app.canvas2d.pan_z = 0.0;
            app.canvas2d.zoom = 3.55;
            app.cam3d.focus_point(0.0, 0.0, 82.0, 52.0);
        } else {
            app.cam3d.focus_point(-4.0, 12.0, 78.0, 44.0);
        }
        app.rebuild_all();
        app.unsaved_edits = false;
        app
    }

    fn find_root_dir() -> PathBuf {
        let cwd = std::env::current_dir().unwrap_or_else(|_| PathBuf::from("."));
        for cand in [
            cwd.clone(),
            cwd.join("../.."),
            PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../.."),
        ] {
            if cand.join("tools/studio-rs/assets/asset-pack.bin").exists() {
                return cand;
            }
        }
        cwd
    }

    fn load_preset_json(root: &PathBuf, file: &str) -> Option<Scene> {
        let p = root.join("tools/studio-rs/assets/maps").join(file);
        let text = fs::read_to_string(p).ok()?;
        serde_json::from_str(&text).ok()
    }

    fn load_map_preset(&mut self, key: &str) {
        self.active_map = key.to_string();
        let (scene, label) = match key {
            "kestrel" => (
                Self::load_preset_json(&self.root_dir, "kestrel.json")
                    .unwrap_or_else(crate::kestrel_gen::build_kestrel_redesigned),
                "0 · Kestrel Redesigned",
            ),
            "wherry" => (
                Self::load_preset_json(&self.root_dir, "wherry-quay.json").unwrap_or_default(),
                "1 · Wherry Quay",
            ),
            "ramparts" => (
                Self::load_preset_json(&self.root_dir, "tower-ramparts.json").unwrap_or_default(),
                "2 · Tower Ramparts",
            ),
            k if crate::raids::is_raid(k)=>(crate::raids::make(k),
                crate::raids::ROTATION.iter().find(|pair|pair.0==k).unwrap().1),
            "meridian"|"breakwater"|"juniper"=>(crate::examples::make(key),
                crate::examples::EXAMPLES.iter().find(|pair|pair.0==key).unwrap().1),
            "demo" => (
                Self::load_preset_json(&self.root_dir, "demo-town.json").unwrap_or_default(),
                "Demo Town",
            ),
            _ => (
                Scene { name: "new-district".into(), ..Default::default() },
                "Blank District",
            ),
        };
        self.scene = scene;
        self.save_name = self.scene.name.clone();
        self.selection = None;
        self.osm_map = None;
        self.trace_preview = None;
        self.selected_plot_id = None;
        self.custom_guide_roads = None;
        self.vec_opts.plot_overrides.clear();
        self.edit_splines_active = false;
        self.draft_plot_mode = false;
        self.slide_ref_active = false;
        self.show_level_frame = false;
        self.pending_retrace = false;
        self.ruler_active = false;
        self.ruler_pts.clear();
        self.history.commit(&self.scene, &format!("Load {}", label), "🗺");
        self.ref_trace.load_for_map(&self.root_dir, key);
        self.rebuild_all();
        self.unsaved_edits = false;
        match key {
            "meridian"=>{
                self.lighting=2;
                self.cam3d.x=2.75;
                self.cam3d.y=self.solved.buildings.iter().find(|b|b.spec.id=="relay_hall").map_or(0.,|b|b.base_y)+1.58;
                self.cam3d.z=4.;
                self.cam3d.yaw=(-2.75_f32).atan2(-3.7);
                self.cam3d.pitch=-0.028;
            }
            "breakwater"=>{
                self.lighting=1;
                self.cam3d.focus_point(0.,-6.,55.,32.);
            }
            "juniper"=>self.cam3d.focus_point(0.,0.,78.,57.),
            "kestrel" => self.cam3d.focus_point(-4.0, 12.0, 78.0, 44.0),
            "wherry" => self.cam3d.focus_point(15.0, -8.0, 62.0, 38.0),
            "ramparts" => self.cam3d.focus_point(24.0, 6.0, 62.0, 38.0),
            _ => self.cam3d.focus_point(4.0, 2.0, 34.0, 24.0),
        }
        self.need_initial_fit = true;
    }

    fn run_checks(&mut self) {
        let mut report = crate::audit::inspect(&self.scene, &self.solved);
        if !self.draft_plot_mode {
            report.triangles = self.tri_count;
        }
        self.world_check = Some(report);
        self.show_world_check = true;
    }

    fn show_checks(&mut self, ctx: &egui::Context) {
        if !self.show_world_check || self.shot_hide_hud_frames > 0 { return }
        let mut recheck = false;
        let mut focus = None;
        egui::Window::new("World checks")
            .open(&mut self.show_world_check)
            .default_width(340.0)
            .default_pos([26.0, 82.0])
            .show(ctx, |ui| {
                let Some(r) = &self.world_check else {
                    ui.label("The map has changed.");
                    recheck = ui.button("Check updated map").clicked();
                    return;
                };
                let ok = r.issues.is_empty();
                let accent = if ok { Color32::from_rgb(76, 231, 181) } else { Color32::from_rgb(255, 158, 105) };
                ui.horizontal(|ui| {
                    let result = if ok { "No conflicts found".to_string() }
                        else { format!("{} locations to review", r.issues.len()) };
                    ui.label(RichText::new(result).color(accent).strong());
                    recheck = ui.small_button("Run again").clicked();
                });
                ui.label(RichText::new(&r.name).weak());
                ui.separator();
                egui::Grid::new("world-check-summary").num_columns(2).spacing([16., 4.]).show(ui,|ui|{
                    for (title, value) in [
                        ("Buildings / entrances", format!("{} / {}", r.buildings, r.entrances)),
                        ("Wall spans / gates", format!("{} / {}", r.walls, r.gates)),
                        ("Façade joins / party walls", format!("{} / {}", r.joints, r.party)),
                        ("Road connections", r.road_joins.to_string()),
                        ("Indoor / outdoor props", format!("{} / {}", r.inside, r.outside)),
                        ("Floor cells / thresholds", format!("{} / {}", r.cells, r.thresholds)),
                        ("Scene triangles", if r.triangles>0 {r.triangles.to_string()}else{"Draft".into()}),
                    ] {
                        ui.weak(title);
                        ui.monospace(value);
                        ui.end_row();
                    }
                });
                ui.separator();
                ui.small(format!("Free gaps ≥ {:.2} m   ·   Target {:.2} m",crate::footprint::MIN_GAP,crate::footprint::PREFERRED_GAP));
                ui.small("Joints within 12° of square   ·   Seams ≤ 25 mm");
                ui.small("Ground floor walk test with a 0.72 m player");
                if !ok {
                    ui.separator();
                    ui.label("Select a location to centre both views.");
                    egui::ScrollArea::vertical().max_height(265.0).show(ui, |ui| {
                        for (i, issue) in r.issues.iter().enumerate() {
                            let [x,z] = issue.position;
                            let measure = if issue.metres.abs() > 0.0001 && issue.metres.abs()<999. {
                                format!("  ·  {:.2} m", issue.metres)
                            } else {String::new()};
                            ui.push_id(i, |ui| {
                                let label = format!("{}{}   ({x:.1}, {z:.1})",issue.kind,measure);
                                if ui.link(label).clicked() { focus = Some((x,z)); }
                                ui.small(&issue.object);
                            });
                        }
                    });
                }
            });
        if recheck { self.run_checks(); }
        if let Some((x,z)) = focus {
            self.need_initial_fit = false;
            self.canvas2d.pan_x = x;
            self.canvas2d.pan_z = z;
            self.canvas2d.zoom = self.canvas2d.zoom.max(24.);
            self.cam3d.focus_point(x,z,7.0,10.0);
            self.cam3d.y += self.solved.terrain.height(x,z);
            self.show_roofs = false;
        }
    }

    fn rebuild_all(&mut self) {
        self.world_check = None;
        self.unsaved_edits = true;
        let t0 = Instant::now();
        self.solved = Arc::new(solve_scene(&self.scene));
        self.solve_ms = t0.elapsed().as_secs_f32() * 1000.0;

        // While agreeing a Rough 2D Plot from a trace, keep edits instant in 2D and skip heavy 3D population until approved!
        if self.draft_plot_mode {
            self.mesh_ms = 0.0;
            return;
        }

        let t1 = Instant::now();
        let verts = Arc::new(build_scene_mesh(&self.scene, &self.solved, &self.assets));
        self.mesh_ms = t1.elapsed().as_secs_f32() * 1000.0;
        self.tri_count = verts.len() / 3;
        self.last_mesh_verts = Arc::clone(&verts);
        self.pending_mesh = Some(verts);
        if self.auto_sync_game {
            self.live_dirty_since = Some(Instant::now());
        }
    }

    fn trigger_live_game_sync(&mut self) {
        if self.draft_plot_mode {
            self.status_msg = "Approve Rough 2D Plot to 3D first before pushing to game".into();
            return;
        }
        if self.live_sync_busy {
            self.live_sync_resync_queued = true;
            return;
        }
        self.live_dirty_since = None;
        self.live_sync_busy = true;
        self.live_sync_resync_queued = false;
        let assets_dir = find_game_assets_dir();
        let map_name = if self.save_name.trim().is_empty() {
            self.active_map.clone()
        } else {
            self.save_name.clone()
        };
        let scene_snap = self.scene.clone();
        let solved_snap = Arc::clone(&self.solved);
        let verts_snap = Arc::clone(&self.last_mesh_verts);
        let (tx, rx) = mpsc::channel();
        self.live_sync_rx = Some(rx);
        self.live_sync_msg = "Syncing…".into();
        std::thread::spawn(move || {
            let res = export_live_bundle_from_memory(
                &assets_dir,
                &map_name,
                &scene_snap,
                &solved_snap,
                &verts_snap,
            );
            let _ = tx.send(res);
        });
    }

    fn teleport_game_to_camera(&mut self) {
        let fwd = self.cam3d.forward();
        let (tx, tz, pitch) = if self.cam3d.y > 7.5 && fwd.y < -0.08 {
            // Bird's-eye camera: drop player onto the exact ground point the camera is looking at!
            let gy_est = self.solved.terrain.height(self.cam3d.x, self.cam3d.z);
            let t = ((self.cam3d.y - gy_est) / (-fwd.y)).clamp(2.0, 140.0);
            (self.cam3d.x + fwd.x * t, self.cam3d.z + fwd.z * t, -0.05f32)
        } else {
            // Street-level walk camera: drop player right at the camera eye!
            (self.cam3d.x, self.cam3d.z, self.cam3d.pitch.clamp(-1.0, 1.0))
        };
        // Dead Current `front(yaw) = (sin(yaw), -cos(yaw))`
        let dc_yaw = fwd.x.atan2(-fwd.z);
        let assets_dir = find_game_assets_dir();
        match write_teleport_bookmark(&assets_dir, tx, tz, dc_yaw, pitch) {
            Ok(()) => {
                self.status_msg = format!("📍 Teleported Dead Current to ({:.1}, {:.1})", tx, tz);
            }
            Err(e) => {
                self.status_msg = format!("Teleport error: {}", e);
            }
        }
    }

    fn is_game_running(&mut self) -> bool {
        if let Some(child) = &mut self.game_child {
            match child.try_wait() {
                Ok(Some(_)) => {
                    self.game_child = None;
                    false
                }
                Ok(None) => true,
                Err(_) => {
                    self.game_child = None;
                    false
                }
            }
        } else {
            false
        }
    }

    fn stop_game(&mut self) {
        if let Some(mut child) = self.game_child.take() {
            let _ = child.kill();
            let _ = child.wait();
            self.status_msg = "■ Stopped Map Preview".into();
        }
    }

    fn launch_preview_mode(&mut self, play_here: bool) {
        if play_here {
            self.teleport_game_to_camera();
        }
        self.auto_sync_game = true;
        if self.is_game_running() {
            self.trigger_live_game_sync();
            return;
        }
        self.pending_launch_mode = Some((false, self.play_start_fly, play_here));
        self.trigger_live_game_sync();
    }

    fn launch_full_game(&mut self) {
        self.auto_sync_game = true;
        if self.is_game_running() {
            self.stop_game();
        }
        self.pending_launch_mode = Some((true, false, false));
        self.trigger_live_game_sync();
    }

    fn spawn_runner_process(&mut self, is_full_game: bool, start_fly: bool, play_here: bool) {
        if is_full_game {
            let Some(bin) = find_game_binary() else {
                self.status_msg = "Cannot find build/dead-current — run CMake build first".into();
                return;
            };
            let mut cmd = std::process::Command::new(&bin);
            cmd.arg("--map").arg("kestrel2").arg("--play-live");
            if let Some(repo_root) = bin.parent().and_then(|p| p.parent()) {
                cmd.current_dir(repo_root);
            }
            match cmd.spawn() {
                Ok(child) => {
                    self.game_child = Some(child);
                    self.status_msg = "🎮 Launched full Dead Current raid (Auto-Sync ON)".into();
                }
                Err(e) => self.status_msg = format!("Failed to launch game: {}", e),
            }
            return;
        }
        let Some(bin) = find_preview_binary() else {
            self.status_msg = "Cannot find build/dead-current-preview — build target dead-current-preview".into();
            return;
        };
        let mut cmd = std::process::Command::new(&bin);
        if play_here {
            cmd.arg("--play-here");
        }
        if start_fly {
            cmd.arg("--fly");
        }
        if self.lighting == 2 {
            cmd.arg("--night");
        }
        if let Some(repo_root) = bin.parent().and_then(|p| p.parent()) {
            cmd.current_dir(repo_root);
        }
        match cmd.spawn() {
            Ok(child) => {
                self.game_child = Some(child);
                self.status_msg =
                    "▶ Map Preview running (decoupled renderer · Auto-Sync ON · [F] Fly [N] Night [T] Torch [Tab] Mouse)"
                        .into();
            }
            Err(e) => {
                self.status_msg = format!("Failed to launch Map Preview: {}", e);
            }
        }
    }

    fn start_new_map_from_clipboard(&mut self) {
        match grab_clipboard_image_macos() {
            Ok(p) => {
                self.start_new_map_from_trace(std::path::Path::new(&p));
                if self.ref_trace.data.is_some() {
                    self.ref_trace.label = "Clipboard Trace".into();
                    self.save_name = "clipboard-map".into();
                    self.scene.name = "clipboard-map".into();
                }
            }
            Err(e) => {
                self.status_msg = e;
            }
        }
    }

    fn start_new_map_from_trace(&mut self, path: &std::path::Path) {
        match self.ref_trace.load_custom_image(path) {
            Ok(()) => {
                let stem = path
                    .file_stem()
                    .and_then(|s| s.to_str())
                    .unwrap_or("traced-district")
                    .to_string();
                self.active_map = "custom".into();
                self.scene = Scene {
                    name: stem.clone(),
                    ..Default::default()
                };
                self.save_name = stem;
                self.selection = None;
                self.osm_map = None;
                self.trace_preview = None;
                self.selected_plot_id = None;
                self.custom_guide_roads = None;
                self.vec_opts.plot_overrides.clear();
                self.edit_splines_active = false;
                self.ref_trace.cx = 0.0;
                self.ref_trace.cz = 0.0;
                // Aspect-aware initial 1:1 width so panoramic screenshots cover the entire level frame with slide headroom
                self.ref_trace.width_m = (self.vec_opts.level_w * 1.30)
                    .max(self.vec_opts.level_h * self.ref_trace.aspect * 1.20)
                    .clamp(160.0, 620.0)
                    .round();
                self.ref_trace.rot_deg = 0.0;
                self.ref_trace.visible_2d = true;
                self.ref_trace.mode = RefTraceMode::Underlay;
                self.ref_trace.opacity_2d = 0.68;
                self.draft_plot_mode = true;
                self.slide_ref_active = true;
                self.show_level_frame = true;
                self.layout = LayoutMode::Only2D;
                self.ruler_active = false;
                self.ruler_pts.clear();
                self.last_vec_stats = None;
                self.history.commit(&self.scene, "New Map From Trace", "🗺");
                self.rebuild_all();
                // Immediately compute fast Live Trace Guide Lines (roads + buildings + courtyards/carparks)!
                self.update_live_trace_guides();
                self.slide_ref_active = true;
                self.need_initial_fit = true;
                self.status_msg = format!(
                    "Live Trace Guides active on '{}' — slide map or move sliders to see roads, buildings & courtyards update live!",
                    self.ref_trace.label
                );
            }
            Err(e) => {
                self.status_msg = format!("Ref image error: {}", e);
            }
        }
    }

    fn start_fetch_osm_query(&mut self) {
        let q = self.osm_query.trim().to_string();
        if q.is_empty() || self.osm_fetching {
            return;
        }
        let root = self.root_dir.clone();
        let (tx, rx) = mpsc::channel();
        self.osm_rx = Some(rx);
        self.osm_fetching = true;
        self.status_msg = format!("Fetching OpenStreetMap data for '{}'…", q);
        std::thread::spawn(move || {
            let res = resolve_and_fetch_osm(&root, &q, 310.0, 270.0);
            let _ = tx.send(res);
        });
    }

    fn start_load_osm_preset(&mut self, stem: &str, label: &str, lat: f64, lon: f64) {
        if self.osm_fetching {
            return;
        }
        self.osm_query = format!("{:.4}, {:.4}", lat, lon);
        let root = self.root_dir.clone();
        let st = stem.to_string();
        let lb = label.to_string();
        let (tx, rx) = mpsc::channel();
        self.osm_rx = Some(rx);
        self.osm_fetching = true;
        self.status_msg = format!("Loading OSM '{}' ({:.4}, {:.4})…", lb, lat, lon);
        std::thread::spawn(move || {
            let res = load_or_fetch_preset(&root, &st, &lb, lat, lon);
            let _ = tx.send(res);
        });
    }

    fn activate_loaded_osm(&mut self, osm: OsmMapData) {
        let slug: String = osm
            .label
            .to_lowercase()
            .chars()
            .map(|c| if c.is_ascii_alphanumeric() { c } else { '-' })
            .collect();
        self.active_map = "osm".into();
        self.save_name = slug.trim_matches('-').to_string();
        self.scene = Scene {
            name: self.save_name.clone(),
            ..Default::default()
        };
        self.selection = None;
        self.selected_plot_id = None;
        self.custom_guide_roads = None;
        self.vec_opts.plot_overrides.clear();
        self.ref_trace.visible_2d = false;
        self.ref_trace.visible_3d = false;
        self.osm_map = Some(osm);
        self.draft_plot_mode = true;
        self.slide_ref_active = true;
        self.edit_splines_active = false;
        self.show_level_frame = true;
        self.layout = LayoutMode::Only2D;
        self.ruler_active = false;
        self.ruler_pts.clear();
        self.history.commit(&self.scene, "Load OpenStreetMap Area", "🌍");
        self.rebuild_all();
        self.update_live_trace_guides();
        self.need_initial_fit = true;
    }

    fn update_live_trace_guides(&mut self) {
        let img_opt = self.ref_trace.data.clone();
        if self.osm_map.is_none() && img_opt.is_none() && self.custom_guide_roads.is_none() {
            self.status_msg = "Enter OSM coordinates or load a source map first!".into();
            return;
        }
        let mut opts = self.vec_opts.clone();
        opts.cx = self.ref_trace.cx;
        opts.cz = self.ref_trace.cz;
        opts.width_m = self.ref_trace.width_m;
        opts.height_m = self.ref_trace.height_m();
        opts.rot_deg = self.ref_trace.rot_deg;

        // Clear any previous committed 2D draft while packing live guides so stale plots don't ghost underneath
        if !self.scene.cells.is_empty() || !self.scene.strokes.is_empty() {
            self.scene.cells.clear();
            self.scene.strokes.clear();
            self.scene.walls.clear();
            self.scene.transforms.clear();
            self.selection = None;
            self.rebuild_all();
        }

        let preview = if let Some(osm) = &self.osm_map {
            extract_osm_guides_with_roads(osm, self.custom_guide_roads.as_deref(), &opts)
        } else {
            extract_trace_guides_with_roads(
                img_opt.as_deref(),
                self.custom_guide_roads.as_deref(),
                &opts,
            )
        };
        let n_roads = preview.roads.len();
        let n_plots = preview.plots.len();
        let n_bldgs = preview.buildings.len();
        let n_courts = preview
            .zones
            .iter()
            .filter(|z| z.kind != "water")
            .count();
        let n_water = preview.zones.iter().filter(|z| z.kind == "water").count();
        let n_parks = preview.zones.iter().filter(|z| z.kind == "park").count();
        let ms = preview.compute_ms;

        self.draft_plot_mode = true;
        self.show_level_frame = true;
        if self.osm_map.is_none() && img_opt.is_some() {
            self.ref_trace.visible_2d = true;
        }
        self.last_vec_stats = Some(VectorizeStats {
            roads: n_roads,
            plots: n_plots,
            water_zones: n_water,
            park_zones: n_parks,
            courtyard_zones: n_courts,
            buildings: n_bldgs,
            bldg_cells: preview.buildings.iter().map(|b| (b.w_cells * b.d_cells) as usize).sum(),
            playable_w: preview.playable_w,
            playable_h: preview.playable_h,
        });
        self.trace_preview = Some(preview);
        self.last_retrace = Instant::now();
        self.pending_retrace = false;
        let src_tag = self.osm_map.as_ref().map(|o| o.label.as_str()).unwrap_or("Trace");
        self.status_msg = format!(
            "{} ({:.1}ms): {} splines · {} plots · {} bldgs · {} yards/parks",
            src_tag, ms, n_roads, n_plots, n_bldgs, n_courts
        );
    }

    fn commit_guides_to_2d_plot(&mut self) {
        if self.trace_preview.is_none() {
            self.update_live_trace_guides();
        }
        let Some(preview) = self.trace_preview.take() else {
            return;
        };
        let name = if self.save_name.is_empty() {
            "traced-map".into()
        } else {
            self.save_name.clone()
        };
        let t0 = Instant::now();
        let (new_scene, stats) =
            materialize_guides_to_scene(&preview, &name, self.vec_opts.snap_buildings_to_roads);
        let ms = t0.elapsed().as_secs_f32() * 1000.0;

        self.scene = new_scene;
        self.selection = None;
        self.slide_ref_active = false;
        self.edit_splines_active = false;
        self.draft_plot_mode = true;
        self.show_level_frame = true;
        self.layout = LayoutMode::Only2D;
        self.last_vec_stats = Some(stats.clone());
        self.history.commit(&self.scene, "Commit Trace Guides to 2D Plot", "📐");
        self.rebuild_all();
        self.status_msg = format!(
            "Committed 2D Plot ({:.0}ms): {} roads · {} bldgs · {} courtyards — tweak manually or click Approve & Populate 3D!",
            ms, stats.roads, stats.buildings, stats.courtyard_zones
        );
    }

    fn approve_plot_and_populate_3d(&mut self) {
        // If user approves directly from Live Trace Guides, materialize guides into the scene first!
        if let Some(preview) = self.trace_preview.take() {
            let name = if self.save_name.is_empty() {
                "traced-map".into()
            } else {
                self.save_name.clone()
            };
            let (new_scene, stats) =
                materialize_guides_to_scene(&preview, &name, self.vec_opts.snap_buildings_to_roads);
            self.scene = new_scene;
            self.last_vec_stats = Some(stats);
        }
        self.draft_plot_mode = false;
        self.slide_ref_active = false;
        self.edit_splines_active = false;
        self.selected_plot_id = None;
        self.custom_guide_roads = None;
        self.show_level_frame = false;
        self.layout = LayoutMode::Split;
        self.ruler_active = false;
        self.ruler_pts.clear();
        self.history.commit(&self.scene, "Approve 2D Plot & Populate 3D", "🚀");
        self.rebuild_all();
        self.cam3d.focus_point(0.0, 0.0, 64.0, 38.0);
        self.status_msg = format!(
            "3D World Populated! {} bldgs · {} woodland/cover · {} tris ({:.1}ms)",
            self.solved.buildings.len(),
            self.solved.urban.auto_props.iter().filter(|p| p.kind == "woodland" || p.kind.starts_with("open_")).count(),
            self.tri_count,
            self.mesh_ms
        );
    }

    fn save_scene(&mut self) {
        let saves = self.root_dir.join("tools/editor/saves");
        let _ = fs::create_dir_all(&saves);
        let fname = if self.save_name.is_empty() {
            "custom-district".into()
        } else {
            self.save_name.clone()
        };
        let path = saves.join(format!("{}.json", fname));
        if let Ok(json) = serde_json::to_string_pretty(&self.scene) {
            if fs::write(&path, json).is_ok() {
                self.unsaved_edits = false;
                self.status_msg = format!("💾 Saved -> {}", path.display());
            }
        }
    }

    fn frame_selection(&mut self) {
        if let Some(sel) = &self.selection {
            let mut framed = false;
            if Gizmo3DState::focus_camera_on_selection(&self.scene, &self.solved, sel, &mut self.cam3d) {
                framed = true;
            }
            if let Some([wx, wz]) = Gizmo3DState::selection_world_xz(&self.scene, &self.solved, sel) {
                self.canvas2d.pan_x = wx;
                self.canvas2d.pan_z = wz;
                framed = true;
            }
            if framed {
                self.status_msg = "⌖ Framed selection in 2D & 3D".into();
            }
        }
    }

    fn duplicate_current_selection(&mut self) {
        if let Some((lbl, ic)) = Gizmo3DState::duplicate_selection(
            &mut self.scene,
            &self.solved,
            &mut self.selection,
            [2.0, 2.0],
        ) {
            self.history.commit(&self.scene, &lbl, &ic);
            self.rebuild_all();
            self.status_msg = format!("⧉ {}", lbl);
        }
    }

    fn ground_current_selection(&mut self) {
        if let Some(sel) = &self.selection {
            if let Some((lbl, ic)) =
                Gizmo3DState::snap_selection_to_surface(&mut self.scene, &self.solved, sel)
            {
                self.history.commit(&self.scene, &lbl, &ic);
                self.rebuild_all();
                self.status_msg = format!("⬇ {}", lbl);
            }
        }
    }

    fn delete_current_selection(&mut self) {
        if let Some((lbl, ic)) = Gizmo3DState::delete_selection(&mut self.scene, &mut self.selection) {
            self.history.commit(&self.scene, &lbl, &ic);
            self.rebuild_all();
            self.status_msg = lbl;
        }
    }

    fn request_screenshot(&mut self, full_window: bool) {
        self.shot_full_window = full_window || self.layout == LayoutMode::Only2D;
        // Hide 3D gizmo/hint overlay for 2 frames when capturing clean 3D viewport!
        self.shot_hide_hud_frames = if self.shot_full_window { 0 } else { 2 };
        self.shot_send_next = true;
    }

    fn open_screenshots_folder(&mut self) {
        let dir = self.root_dir.join("screenshots");
        let _ = fs::create_dir_all(&dir);
        #[cfg(target_os = "macos")]
        {
            let _ = std::process::Command::new("open").arg(&dir).spawn();
        }
        self.status_msg = format!("📂 Opened {}", dir.display());
    }

    fn handle_screenshot_event(&mut self, ctx: &egui::Context) {
        if self.shot_send_next {
            self.shot_send_next = false;
            ctx.send_viewport_cmd(egui::ViewportCommand::Screenshot(egui::UserData::default()));
            ctx.request_repaint();
        }

        let captured = ctx.input(|i| {
            i.events.iter().find_map(|e| match e {
                egui::Event::Screenshot { image, .. } => Some(Arc::clone(image)),
                _ => None,
            })
        });
        let Some(img) = captured else {
            return;
        };

        let ppp = ctx.pixels_per_point();
        let iw = img.width();
        let ih = img.height();
        let (x0, y0, cw, ch) = if !self.shot_full_window
            && self.last_3d_rect.width() > 20.0
            && self.last_3d_rect.height() > 20.0
        {
            let rx0 = ((self.last_3d_rect.min.x * ppp).round() as isize).clamp(0, iw as isize) as usize;
            let ry0 = ((self.last_3d_rect.min.y * ppp).round() as isize).clamp(0, ih as isize) as usize;
            let rx1 = ((self.last_3d_rect.max.x * ppp).round() as isize).clamp(0, iw as isize) as usize;
            let ry1 = ((self.last_3d_rect.max.y * ppp).round() as isize).clamp(0, ih as isize) as usize;
            if rx1 > rx0 + 16 && ry1 > ry0 + 16 {
                (rx0, ry0, rx1 - rx0, ry1 - ry0)
            } else {
                (0, 0, iw, ih)
            }
        } else {
            (0, 0, iw, ih)
        };

        let mut rgb = Vec::with_capacity(cw * ch * 3);
        for y in y0..(y0 + ch) {
            let row = y * iw;
            for x in x0..(x0 + cw) {
                let c = img.pixels[row + x];
                rgb.push(c.r());
                rgb.push(c.g());
                rgb.push(c.b());
            }
        }

        let shots_dir = self.root_dir.join("screenshots");
        let _ = fs::create_dir_all(&shots_dir);
        let slug: String = self
            .active_map
            .chars()
            .map(|c| if c.is_ascii_alphanumeric() { c.to_ascii_lowercase() } else { '-' })
            .collect();
        let ms = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_millis())
            .unwrap_or(0);
        let tag = if self.shot_full_window { "studio_full" } else { "studio_3d" };
        let fname = format!("{}_{}_{}.png", tag, if slug.is_empty() { "map" } else { &slug }, ms % 100_000_000);
        let out_path = shots_dir.join(&fname);
        let out_disp = format!("screenshots/{}", fname);
        self.status_msg = format!("📷 Saved & copied {} ({}×{})", out_disp, cw, ch);

        std::thread::spawn(move || {
            if write_png_rgb(&out_path, cw as u32, ch as u32, &rgb).is_ok() {
                #[cfg(target_os = "macos")]
                {
                    if let Ok(abs) = fs::canonicalize(&out_path) {
                        let s = abs.to_string_lossy().replace('\\', "\\\\").replace('"', "\\\"");
                        let script = format!(
                            "set the clipboard to (read (POSIX file \"{}\") as «class PNGf»)",
                            s
                        );
                        let _ = std::process::Command::new("osascript")
                            .args(["-e", &script])
                            .status();
                    }
                }
            }
        });
    }

    fn handle_global_shortcuts(&mut self, ctx: &egui::Context) {
        if ctx.wants_keyboard_input() {
            return;
        }
        ctx.input(|i| {
            let cmd = i.modifiers.command;
            if cmd && i.key_pressed(egui::Key::S) {
                self.save_scene();
            } else if cmd && i.key_pressed(egui::Key::D) {
                self.duplicate_current_selection();
            } else if cmd && i.key_pressed(egui::Key::Z) {
                if i.modifiers.shift {
                    if let Some(s) = self.history.redo() {
                        self.scene = s;
                        self.rebuild_all();
                    }
                } else if let Some(s) = self.history.undo() {
                    self.scene = s;
                    self.rebuild_all();
                }
            } else if cmd && i.key_pressed(egui::Key::Y) {
                if let Some(s) = self.history.redo() {
                    self.scene = s;
                    self.rebuild_all();
                }
            } else if (cmd && i.key_pressed(egui::Key::V))
                || i.events.iter().any(|e| matches!(e, egui::Event::Paste(_)))
            {
                self.start_new_map_from_clipboard();
            } else if cmd && i.key_pressed(egui::Key::R) {
                self.trigger_live_game_sync();
            } else if !cmd && i.key_pressed(egui::Key::V) {
                self.tool = Tool::Select;
            } else if !cmd && i.key_pressed(egui::Key::B) {
                self.tool = Tool::Build;
            } else if !cmd && i.key_pressed(egui::Key::Z) {
                self.tool = Tool::ZoneFill;
            } else if !cmd && i.key_pressed(egui::Key::R) {
                self.tool = Tool::Rooms;
            } else if !cmd && i.key_pressed(egui::Key::G) {
                self.tool = Tool::Walls;
            } else if !cmd && i.key_pressed(egui::Key::P) {
                self.tool = Tool::Pen;
            } else if !cmd && i.key_pressed(egui::Key::X) {
                self.show_roofs = !self.show_roofs;
            } else if !cmd && i.key_pressed(egui::Key::H) {
                self.show_history = !self.show_history;
            } else if !cmd && i.key_pressed(egui::Key::I) {
                self.ref_trace.visible_2d = !self.ref_trace.visible_2d;
            } else if !cmd && i.key_pressed(egui::Key::L) {
                self.gizmo3d.local_space = !self.gizmo3d.local_space;
                self.status_msg = if self.gizmo3d.local_space {
                    "Gizmo Space: LOCAL (aligned to object angle)".into()
                } else {
                    "Gizmo Space: WORLD (X/Y/Z axes)".into()
                };
            } else if !cmd && i.key_pressed(egui::Key::F) {
                self.frame_selection();
            } else if i.key_pressed(egui::Key::F12) {
                self.request_screenshot(i.modifiers.shift);
            } else if i.key_pressed(egui::Key::End) {
                self.ground_current_selection();
            } else if i.key_pressed(egui::Key::Delete) || i.key_pressed(egui::Key::Backspace) {
                self.delete_current_selection();
            }
        });
    }

    fn update_3d_camera(&mut self, ui: &egui::Ui, resp: &egui::Response, dt: f32, allow_primary_orbit: bool) {
        if allow_primary_orbit && resp.dragged_by(egui::PointerButton::Primary) {
            let d = resp.drag_delta();
            self.cam3d.yaw -= d.x * 0.0055;
            self.cam3d.pitch = (self.cam3d.pitch - d.y * 0.0055).clamp(-1.52, 1.52);
        } else if resp.dragged_by(egui::PointerButton::Secondary) || resp.dragged_by(egui::PointerButton::Middle) {
            let d = resp.drag_delta();
            let fwd = self.cam3d.forward();
            let right = fwd.cross(glam::Vec3::Y).normalize_or_zero();
            let sp = (self.cam3d.y * 0.015).max(0.08);
            self.cam3d.x -= right.x * d.x * sp;
            self.cam3d.z -= right.z * d.x * sp;
            self.cam3d.y = (self.cam3d.y + d.y * sp).clamp(1.5, 220.0);
        }

        if resp.hovered() {
            let scroll = ui.input(|i| i.smooth_scroll_delta.y);
            if scroll.abs() > 0.1 {
                let fwd = self.cam3d.forward();
                let step = scroll * 0.08;
                self.cam3d.x += fwd.x * step;
                self.cam3d.y = (self.cam3d.y + fwd.y * step).clamp(1.5, 220.0);
                self.cam3d.z += fwd.z * step;
            }
        }

        if !ui.ctx().wants_keyboard_input() && !ui.input(|i| i.modifiers.command) {
            let speed = if ui.input(|i| i.modifiers.shift) { 58.0 } else { 22.0 } * dt;
            let fwd = self.cam3d.forward();
            let flat_fwd = glam::Vec3::new(fwd.x, 0.0, fwd.z).normalize_or_zero();
            let right = flat_fwd.cross(glam::Vec3::Y).normalize_or_zero();
            ui.input(|i| {
                if i.key_down(egui::Key::W) {
                    self.cam3d.x += flat_fwd.x * speed;
                    self.cam3d.z += flat_fwd.z * speed;
                }
                if i.key_down(egui::Key::S) {
                    self.cam3d.x -= flat_fwd.x * speed;
                    self.cam3d.z -= flat_fwd.z * speed;
                }
                if i.key_down(egui::Key::D) {
                    self.cam3d.x += right.x * speed;
                    self.cam3d.z += right.z * speed;
                }
                if i.key_down(egui::Key::A) {
                    self.cam3d.x -= right.x * speed;
                    self.cam3d.z -= right.z * speed;
                }
                if i.key_down(egui::Key::E) {
                    self.cam3d.y = (self.cam3d.y + speed).clamp(1.5, 220.0);
                }
                if i.key_down(egui::Key::Q) {
                    self.cam3d.y = (self.cam3d.y - speed).clamp(1.5, 220.0);
                }
            });
        }
    }

    // =========================================================================
    // GRANULAR & GLOBAL REGENERATION CONTROLS (All / Per-Zone / Per-Road / Building / Wall / Props)
    // =========================================================================

    fn regen_all(&mut self, reroll_seeds: bool) {
        if reroll_seeds {
            self.scene.seed = self.scene.seed.wrapping_add(1);
        }
        let mut zones_done = 0usize;
        let mut total_bldgs = 0usize;
        let mut d_idx = 0usize;
        while d_idx < self.scene.districts.len() {
            if self.scene.districts[d_idx].zone_meta.is_some() {
                if reroll_seeds {
                    if let Some(m) = self.scene.districts[d_idx].zone_meta.as_mut() {
                        m.seed = m.seed.wrapping_add(1);
                    }
                }
                let zr = regenerate_district_zone(&mut self.scene, d_idx);
                total_bldgs += zr.buildings_added;
                zones_done += 1;
            }
            d_idx += 1;
        }
        let lbl = if reroll_seeds {
            "Re-Roll All Zones & World"
        } else {
            "Regen All Zones & World"
        };
        self.history.commit(&self.scene, lbl, if reroll_seeds { "🎲" } else { "↻" });
        self.rebuild_all();
        self.status_msg = format!(
            "{} · {} zones regenerated ({} zone bldgs), {} total bldgs, seed #{}",
            lbl,
            zones_done,
            total_bldgs,
            self.solved.buildings.len(),
            self.scene.seed
        );
    }

    fn regen_all_zones(&mut self, reroll_seeds: bool) {
        let mut zones_done = 0usize;
        let mut total_bldgs = 0usize;
        let mut d_idx = 0usize;
        while d_idx < self.scene.districts.len() {
            if self.scene.districts[d_idx].zone_meta.is_some() {
                if reroll_seeds {
                    if let Some(m) = self.scene.districts[d_idx].zone_meta.as_mut() {
                        m.seed = m.seed.wrapping_add(1);
                    }
                }
                let zr = regenerate_district_zone(&mut self.scene, d_idx);
                total_bldgs += zr.buildings_added;
                zones_done += 1;
            }
            d_idx += 1;
        }
        if zones_done == 0 {
            self.status_msg = "No auto-fill zones to regenerate (paint a zone with Zone Fill first).".into();
            return;
        }
        let lbl = if reroll_seeds { "Re-Roll All Zones" } else { "Regen All Zones" };
        self.history.commit(&self.scene, lbl, "🏙");
        self.rebuild_all();
        self.status_msg = format!("{} · {} zones ({} bldgs)", lbl, zones_done, total_bldgs);
    }

    fn regen_single_zone(&mut self, d_idx: usize, reroll_seed: bool) {
        if d_idx >= self.scene.districts.len() {
            return;
        }
        if self.scene.districts[d_idx].zone_meta.is_none() {
            let mut cfg = self.zone_fill_cfg.clone();
            if reroll_seed {
                cfg.seed = cfg.seed.wrapping_add(1);
            }
            self.scene.districts[d_idx].zone_meta =
                Some(cfg.to_district_meta(Vec::new(), Vec::new(), Vec::new()));
        } else if reroll_seed {
            if let Some(m) = self.scene.districts[d_idx].zone_meta.as_mut() {
                m.seed = m.seed.wrapping_add(1);
            }
        }
        let zcode = self.scene.districts[d_idx].code.clone();
        let zname = self.scene.districts[d_idx].name.clone();
        let zr = regenerate_district_zone(&mut self.scene, d_idx);
        let lbl = if reroll_seed {
            format!("Re-Roll Zone {}", zcode)
        } else {
            format!("Regen Zone {}", zcode)
        };
        self.history.commit(&self.scene, &lbl, if reroll_seed { "🎲" } else { "↻" });
        self.rebuild_all();
        self.status_msg = format!(
            "{} ({}) · {} bldgs, {} lots, {} paths, {} walls",
            lbl, zname, zr.buildings_added, zr.yards_added, zr.paths_added, zr.walls_added
        );
    }

    fn regen_all_roads(&mut self) {
        let mut smoothed = 0usize;
        let open_uids: Vec<String> = self
            .scene
            .strokes
            .iter()
            .filter(|s| !s.closed && !s.no_auto_wfc && s.ground_type != "water_canal")
            .map(|s| s.uid.clone())
            .collect();
        for uid in &open_uids {
            if let Some(st) = self.scene.strokes.iter_mut().find(|s| s.uid == *uid) {
                let sampled = crate::road_solver::sample_stroke(st, 1.5);
                if sampled.len() >= 3 {
                    let nodes = smooth_freehand_to_bezier(&sampled, self.curve_smooth, false);
                    if nodes.len() >= 2 {
                        st.kind = "bezier".into();
                        st.points = None;
                        st.nodes = Some(nodes);
                        smoothed += 1;
                    }
                }
            }
        }
        // Re-sync auto-zones against refreshed road curves & re-solve junctions/kerbs/bridges/drains!
        let mut zones_updated = 0usize;
        let mut d_idx = 0usize;
        while d_idx < self.scene.districts.len() {
            if self.scene.districts[d_idx].zone_meta.is_some() {
                regenerate_district_zone(&mut self.scene, d_idx);
                zones_updated += 1;
            }
            d_idx += 1;
        }
        self.history.commit(&self.scene, "Regen All Roads & Joins", "🛣");
        self.rebuild_all();
        self.status_msg = format!(
            "Regenerated {} road curves, {} junctions, {} join assets & {} adjacent zones",
            smoothed,
            self.solved.road_network.junctions.len(),
            self.solved.road_network.join_assets.len(),
            zones_updated
        );
    }

    fn regen_single_road(&mut self, uid: &str) {
        let Some(st_idx) = self.scene.strokes.iter().position(|s| s.uid == uid) else {
            return;
        };
        let is_closed = self.scene.strokes[st_idx].closed;
        let gtype = self.scene.strokes[st_idx].ground_type.clone();
        let sampled = crate::road_solver::sample_stroke(&self.scene.strokes[st_idx], 1.5);
        if !is_closed && sampled.len() >= 3 {
            let nodes = smooth_freehand_to_bezier(&sampled, self.curve_smooth, false);
            if nodes.len() >= 2 {
                let st = &mut self.scene.strokes[st_idx];
                st.kind = "bezier".into();
                st.points = None;
                st.nodes = Some(nodes);
            }
        } else if is_closed {
            // Closed ground lot (carpark / yard / garden): advance global lot seed so bays, cars & props refresh!
            self.scene.seed = self.scene.seed.wrapping_add(1);
        }
        // Regenerate any auto-filled districts bordering this road/stroke (within 18m) so frontages & driveways re-snap!
        let mut adj_zones = 0usize;
        if !sampled.is_empty() {
            let mut d_idx = 0usize;
            while d_idx < self.scene.districts.len() {
                if self.scene.districts[d_idx].zone_meta.is_none() {
                    d_idx += 1;
                    continue;
                }
                let near = self.scene.districts[d_idx].points.iter().any(|dp| {
                    sampled
                        .iter()
                        .any(|sp| (dp.x - sp[0]).hypot(dp.z - sp[1]) < 18.0)
                });
                if near {
                    regenerate_district_zone(&mut self.scene, d_idx);
                    adj_zones += 1;
                }
                d_idx += 1;
            }
        }
        let lbl = if is_closed {
            format!("Regen Lot ({})", gtype)
        } else {
            format!("Regen Road ({})", gtype)
        };
        self.history.commit(&self.scene, &lbl, "🛣");
        self.rebuild_all();
        self.status_msg = if is_closed {
            format!("Regenerated {} lot · {} bays, {} props", gtype, self.solved.urban.wheel_stops.len(), self.solved.urban.auto_props.len())
        } else {
            format!("Regenerated {} road & joins · re-synced {} bordering zone(s)", gtype, adj_zones)
        };
    }

    fn regen_single_building(&mut self, building_id: &str, reroll_style: bool) {
        let entry = self.scene.building_seeds.entry(building_id.to_string()).or_insert(0);
        *entry = entry.wrapping_add(1);
        let new_seed = *entry;
        if reroll_style {
            for c in self.scene.cells.values_mut() {
                if c.building_id == building_id {
                    c.paint = None;
                    c.trim = None;
                    c.cladding = None;
                }
            }
        }
        let lbl = if reroll_style {
            format!("Re-Roll Building {}", building_id)
        } else {
            format!("Regen Building {}", building_id)
        };
        self.history.commit(&self.scene, &lbl, if reroll_style { "🎲" } else { "↻" });
        self.rebuild_all();
        self.status_msg = format!("{} (variant #{})", lbl, new_seed);
    }

    fn regen_urban_props(&mut self) {
        self.scene.seed = self.scene.seed.wrapping_add(1);
        self.history.commit(&self.scene, "Re-Roll Street Props & Woodland", "🌲");
        self.rebuild_all();
        self.status_msg = format!(
            "Re-rolled street cars, woodland, cover & lot props (seed #{} · {} auto-props)",
            self.scene.seed,
            self.solved.urban.auto_props.len()
        );
    }
}

impl eframe::App for StudioApp {
    fn update(&mut self, ctx: &egui::Context, _frame: &mut eframe::Frame) {
        let now = Instant::now();
        let dt = (now - self.last_frame).as_secs_f32().clamp(0.001, 0.1);
        self.last_frame = now;
        self.fps_smooth = self.fps_smooth * 0.9 + (1.0 / dt) * 0.1;

        self.handle_global_shortcuts(ctx);
        self.handle_screenshot_event(ctx);

        // Poll background OSM fetch result (non-blocking 120 FPS!)
        if let Some(rx) = &self.osm_rx {
            if let Ok(res) = rx.try_recv() {
                self.osm_fetching = false;
                self.osm_rx = None;
                match res {
                    Ok(osm) => self.activate_loaded_osm(osm),
                    Err(e) => self.status_msg = format!("OSM error: {}", e),
                }
            }
        }

        // Poll background Live Game Hot-Reload export result!
        let _game_alive = self.is_game_running();
        if let Some(rx) = &self.live_sync_rx {
            if let Ok(res) = rx.try_recv() {
                self.live_sync_busy = false;
                self.live_sync_rx = None;
                match res {
                    Ok(msg) => {
                        self.live_sync_msg = "Synced".into();
                        self.status_msg = format!("⚡ {}", msg);
                        if let Some((is_full_game, start_fly, play_here)) = self.pending_launch_mode.take() {
                            self.spawn_runner_process(is_full_game, start_fly, play_here);
                        }
                    }
                    Err(e) => {
                        self.live_sync_msg = "Error".into();
                        self.status_msg = format!("Live sync error: {}", e);
                        self.pending_launch_mode = None;
                    }
                }
                if self.live_sync_resync_queued {
                    self.live_sync_resync_queued = false;
                    self.trigger_live_game_sync();
                }
            }
        }
        // Debounced Auto-Sync (~420ms after last map edit)
        if self.auto_sync_game && !self.live_sync_busy {
            if let Some(dirty_at) = self.live_dirty_since {
                if dirty_at.elapsed().as_millis() >= 420 {
                    self.trigger_live_game_sync();
                } else {
                    ctx.request_repaint();
                }
            }
        }
        if self.live_sync_busy {
            ctx.request_repaint();
        }

        // Live ~45ms throttled pack update whenever user drags map, edits splines, or moves sliders!
        if self.pending_retrace
            && (self.osm_map.is_some() || self.ref_trace.data.is_some() || self.custom_guide_roads.is_some())
            && self.last_retrace.elapsed().as_secs_f32() >= 0.045
        {
            self.update_live_trace_guides();
        }

        // Dark retro-CAD visuals
        let mut style = (*ctx.style()).clone();
        style.visuals = egui::Visuals::dark();
        style.visuals.panel_fill = Color32::from_rgb(16, 20, 29);
        ctx.set_style(style);

        // ================= TOP BAR (SINGLE CLEAN UNITY-STYLE WORKSPACE TOOLBAR) =================
        egui::TopBottomPanel::top("top_bar").show(ctx, |ui| {
            ui.add_space(3.0);
            ui.horizontal(|ui| {
                // LEFT: Brand · Map Menu · Save · Undo/Redo
                ui.label(
                    RichText::new("DEAD CURRENT")
                        .strong()
                        .color(Color32::from_rgb(56, 232, 158)),
                );
                ui.separator();

                let map_lbl = match self.active_map.as_str() {
                    "meridian"=>"Meridian…",
                    "juniper"=>"Juniper…",
                    "breakwater"=>"Breakwater…",
                    "demo"=>"Demo Town…",
                    "kestrel" => "🗺 Kestrel…",
                    "wherry" => "🗺 Wherry…",
                    "ramparts" => "🗺 Ramparts…",
                    "osm" => "🌍 OSM Map…",
                    "custom" => "🗺 Trace…",
                    _ => "🗺 Blank…",
                };
                ui.menu_button(map_lbl, |ui| {
                    if ui.button("Check world…").clicked() {
                        self.run_checks();
                        ui.close_menu();
                    }
                    ui.separator();
                    ui.label(RichText::new("DISTRICT PRESETS").weak().size(10.0));
                    for (key, lbl) in [
                        crate::raids::ROTATION[0],
                        crate::raids::ROTATION[1],
                        crate::raids::ROTATION[2],
                        crate::raids::ROTATION[3],
                        crate::raids::ROTATION[4],
                        ("kestrel", "0 · Kestrel Redesigned"),
                        ("wherry", "1 · Wherry Quay"),
                        ("ramparts", "2 · Tower Ramparts"),
                        ("demo","Demo Town"),
                        crate::examples::EXAMPLES[0],
                        crate::examples::EXAMPLES[1],
                        crate::examples::EXAMPLES[2],
                        ("blank", "📄 New Blank District"),
                    ] {
                        if ui.selectable_label(self.active_map == key, lbl).clicked() {
                            self.load_map_preset(key);
                            ui.close_menu();
                        }
                    }
                    ui.separator();
                    ui.label(RichText::new("TRACE & REAL MAPS").weak().size(10.0));
                    if ui.button("📋 Paste Trace From Clipboard (⌘V)").clicked() {
                        self.start_new_map_from_clipboard();
                        ui.close_menu();
                    }
                    if ui.button("🖼 Import Trace Image…").clicked() {
                        if let Some(p) = pick_image_file_macos() {
                            self.start_new_map_from_trace(std::path::Path::new(&p));
                        }
                        ui.close_menu();
                    }
                    ui.menu_button(
                        if self.osm_fetching { "⏳ Loading OSM…" } else { "🌍 UK OpenStreetMap Presets" },
                        |ui| {
                            for &(stem, lbl, lat, lon) in OSM_PRESETS {
                                if ui.button(lbl).clicked() {
                                    self.start_load_osm_preset(stem, lbl, lat, lon);
                                    ui.close_menu();
                                }
                            }
                        },
                    );
                });

                let save_txt = if self.unsaved_edits {
                    RichText::new("💾 Save*").color(Color32::from_rgb(255, 212, 92))
                } else {
                    RichText::new("💾 Save")
                };
                if ui.button(save_txt).on_hover_text("Save scene JSON (⌘S)").clicked() {
                    self.save_scene();
                }

                if ui
                    .add_enabled(self.history.can_undo(), egui::Button::new("↺"))
                    .on_hover_text("Undo (⌘Z)")
                    .clicked()
                {
                    if let Some(s) = self.history.undo() {
                        self.scene = s;
                        self.rebuild_all();
                    }
                }
                if ui
                    .add_enabled(self.history.can_redo(), egui::Button::new("↻"))
                    .on_hover_text("Redo (⇧⌘Z)")
                    .clicked()
                {
                    if let Some(s) = self.history.redo() {
                        self.scene = s;
                        self.rebuild_all();
                    }
                }

                ui.separator();

                // REGEN BAR: 1-Click Regen All + Granular Regen Menu (Zones / Roads / Urban Props)
                if ui
                    .add(
                        egui::Button::new(
                            RichText::new("↻ Regen All")
                                .strong()
                                .color(Color32::from_rgb(18, 22, 28)),
                        )
                        .fill(Color32::from_rgb(245, 194, 78)),
                    )
                    .on_hover_text("Regenerate all zones, roads, walls & 3D WFC (Shift+Click to also advance seeds / re-roll)")
                    .clicked()
                {
                    let shift = ui.input(|i| i.modifiers.shift);
                    self.regen_all(shift);
                }
                ui.menu_button("…", |ui| {
                    let n_zones = self.scene.districts.iter().filter(|d| d.zone_meta.is_some()).count();
                    let n_roads = self.scene.strokes.iter().filter(|s| !s.closed).count();
                    if ui.button("↻ Regen All (Keep Seeds)").clicked() {
                        self.regen_all(false);
                        ui.close_menu();
                    }
                    if ui.button("🎲 Re-Roll All (New Seeds)").clicked() {
                        self.regen_all(true);
                        ui.close_menu();
                    }
                    ui.separator();
                    if ui.button(format!("🏙 Regen All Zones ({})", n_zones)).clicked() {
                        self.regen_all_zones(false);
                        ui.close_menu();
                    }
                    if ui.button(format!("🎲 Re-Roll All Zones ({})", n_zones)).clicked() {
                        self.regen_all_zones(true);
                        ui.close_menu();
                    }
                    if ui.button(format!("🛣 Regen All Roads & Joins ({})", n_roads)).clicked() {
                        self.regen_all_roads();
                        ui.close_menu();
                    }
                    if ui.button("Tighten streets")
                        .on_hover_text("Narrow old roads, lanes and footpaths to current widths. Keep the street layout, lots and buildings.")
                        .clicked() {
                        let count = crate::streets::tighten(&mut self.scene);
                        if count != 0 {
                            self.history.commit(&self.scene, "Tighten streets", "🛣");
                            self.rebuild_all();
                        }
                        self.status_msg = format!("Narrowed {count} streets and paths");
                        ui.close_menu();
                    }
                    if ui.button("🌲 Re-Roll Street Props & Woodland").clicked() {
                        self.regen_urban_props();
                        ui.close_menu();
                    }
                    if !self.scene.suppressed_auto_props.is_empty() || !self.scene.suppressed_auto_walls.is_empty() {
                        ui.separator();
                    }
                    if !self.scene.suppressed_auto_props.is_empty() {
                        if ui
                            .button(format!("🧹 Restore {} Suppressed Auto-Props", self.scene.suppressed_auto_props.len()))
                            .clicked()
                        {
                            self.scene.suppressed_auto_props.clear();
                            self.history.commit(&self.scene, "Restore Suppressed Auto-Props", "🧹");
                            self.rebuild_all();
                            ui.close_menu();
                        }
                    }
                    if !self.scene.suppressed_auto_walls.is_empty() {
                        if ui
                            .button(format!("🧹 Restore {} Suppressed Auto-Walls", self.scene.suppressed_auto_walls.len()))
                            .clicked()
                        {
                            self.scene.suppressed_auto_walls.clear();
                            self.history.commit(&self.scene, "Restore Suppressed Auto-Walls", "🧹");
                            self.rebuild_all();
                            ui.close_menu();
                        }
                    }
                });

                ui.separator();

                // CENTER: Hero Play-In-Editor Bar (Decoupled OpenGL Map Preview!)
                let running = self.is_game_running();
                if running {
                    if ui
                        .add(
                            egui::Button::new(RichText::new("■ Stop").strong().color(Color32::WHITE))
                                .fill(Color32::from_rgb(205, 58, 66)),
                        )
                        .on_hover_text("Stop the running Map Preview window")
                        .clicked()
                    {
                        self.stop_game();
                    }
                } else if ui
                    .add_enabled(
                        !self.live_sync_busy,
                        egui::Button::new(RichText::new("▶ Play").strong().color(Color32::from_rgb(10, 22, 16)))
                            .fill(Color32::from_rgb(56, 232, 158)),
                    )
                    .on_hover_text("Play in Editor: run ONLY the rendered map in Dead Current's exact OpenGL engine (Auto-Sync ON)")
                    .clicked()
                {
                    self.launch_preview_mode(false);
                }
                if ui
                    .add_enabled(
                        !self.live_sync_busy,
                        egui::Button::new(RichText::new("▶ Here").strong().color(Color32::from_rgb(12, 20, 28)))
                            .fill(Color32::from_rgb(86, 198, 255)),
                    )
                    .on_hover_text("Play From Here: drop straight into the rendered map at your Studio 3D camera")
                    .clicked()
                {
                    self.launch_preview_mode(true);
                }
                if ui
                    .button("📍 Jump")
                    .on_hover_text("Teleport the running Map Preview camera to this Studio 3D view")
                    .clicked()
                {
                    self.teleport_game_to_camera();
                }
                let auto_lbl = if self.live_sync_busy { "⚡ Sync…" } else { "⚡ Auto" };
                if ui
                    .toggle_value(&mut self.auto_sync_game, auto_lbl)
                    .on_hover_text("Auto-Sync: live hot-reload edits into Map Preview automatically")
                    .changed()
                    && self.auto_sync_game
                {
                    self.trigger_live_game_sync();
                }
                ui.menu_button("…", |ui| {
                    if ui
                        .add_enabled(!self.live_sync_busy, egui::Button::new("⚡ Sync Now (⌘R)"))
                        .clicked()
                    {
                        self.trigger_live_game_sync();
                        ui.close_menu();
                    }
                    ui.checkbox(&mut self.play_start_fly, "Start Play in Fly Mode");
                    ui.separator();
                    if ui
                        .add_enabled(!self.live_sync_busy, egui::Button::new("🎮 Launch Full Game (AI & Combat)"))
                        .clicked()
                    {
                        self.launch_full_game();
                        ui.close_menu();
                    }
                });

                // RIGHT: Layout Switcher · Centre · Roofs · View Popover
                ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                    ui.menu_button("👁 View…", |ui| {
                        if ui.button("Check world…").on_hover_text("Inspect joins, clearance, routes and prop placement").clicked() {
                            self.run_checks();
                            ui.close_menu();
                        }
                        ui.separator();
                        ui.label(RichText::new("LIGHTING").weak().size(10.0));
                        ui.horizontal(|ui| {
                            ui.selectable_value(&mut self.lighting, 0, "Day");
                            ui.selectable_value(&mut self.lighting, 1, "Dusk");
                            ui.selectable_value(&mut self.lighting, 2, "Night");
                        });
                        let mut cut_slider = if self.cut_y > 20.0 { 20.0 } else { self.cut_y };
                        ui.horizontal(|ui| {
                            ui.label("Cut Y:");
                            if ui.add(egui::Slider::new(&mut cut_slider, 1.5..=20.0).show_value(true).suffix("m")).changed() {
                                self.cut_y = if cut_slider >= 19.8 { 999.0 } else { cut_slider };
                                if self.cut_y < 19.5 {
                                    self.show_roofs = false;
                                }
                            }
                        });
                        ui.separator();
                        ui.label(RichText::new("CAMERAS").weak().size(10.0));
                        if ui.button("🚶 5'9\" Street Walk View").clicked() {
                            let wx = self.canvas2d.pan_x;
                            let wz = self.canvas2d.pan_z;
                            let gy = self.solved.terrain.road_height(wx, wz).max(self.solved.terrain.height(wx, wz)).max(0.1);
                            self.cam3d.x = wx;
                            self.cam3d.z = wz;
                            self.cam3d.y = gy + 1.65;
                            self.cam3d.pitch = -0.02;
                            self.status_msg = format!("5'9\" Walk View (eye 1.65m above Y={:.1}m)", gy);
                            ui.close_menu();
                        }
                        if ui.button("⬇ Top-Down Bird's Eye").clicked() {
                            self.cam3d.x = self.canvas2d.pan_x;
                            self.cam3d.z = self.canvas2d.pan_z + 0.1;
                            self.cam3d.y = 115.0;
                            self.cam3d.pitch = -1.50;
                            ui.close_menu();
                        }
                        ui.separator();
                        ui.label(RichText::new("OVERLAYS").weak().size(10.0));
                        ui.checkbox(&mut self.show_districts, "Districts & Zones");
                        if ui.checkbox(&mut self.show_pathways, "Interior Plans (hides roofs)").changed() {
                            self.show_roofs = !self.show_pathways;
                        }
                        ui.checkbox(&mut self.show_loot, "Loot Spots");
                        ui.checkbox(&mut self.show_raiders, "AI Raider Paths");
                        ui.checkbox(&mut self.show_contours, "Terrain Contours");
                        ui.checkbox(&mut self.show_markers, "3D Beacon Pins");
                        ui.separator();
                        ui.label(RichText::new("PANELS").weak().size(10.0));
                        ui.checkbox(&mut self.show_trace_tools, "📐 Trace & OSM Packer");
                        ui.checkbox(&mut self.show_history, format!("📜 History ({})", self.history.entries.len()));
                        ui.separator();
                        ui.label(RichText::new("SCREENSHOTS").weak().size(10.0));
                        if ui.button("📷 Capture 3D Viewport (F12)").clicked() {
                            self.request_screenshot(false);
                            ui.close_menu();
                        }
                        if ui.button("🖼 Capture Full Studio (⇧F12)").clicked() {
                            self.request_screenshot(true);
                            ui.close_menu();
                        }
                        if ui.button("📂 Open screenshots/ Folder").clicked() {
                            self.open_screenshots_folder();
                            ui.close_menu();
                        }
                    });

                    if ui
                        .button("📷")
                        .on_hover_text("Screenshot clean 3D Viewport to screenshots/ + Clipboard (F12 · Shift+Click for Full Studio)")
                        .clicked()
                    {
                        let shift = ui.input(|i| i.modifiers.shift);
                        self.request_screenshot(shift);
                    }

                    let roof_lbl = if self.show_roofs { "Roofs" } else { "Roofs: OFF" };
                    ui.toggle_value(&mut self.show_roofs, roof_lbl)
                        .on_hover_text("Toggle building roofs to peek inside interiors (X)");

                    if ui.button("⌖ Centre").on_hover_text("Centre 2D & 3D cameras on map").clicked() {
                        self.need_initial_fit = true;
                        if self.active_map == "kestrel" {
                            self.cam3d.focus_point(-4.0, 12.0, 78.0, 44.0);
                        } else {
                            self.cam3d.focus_point(15.0, -8.0, 62.0, 38.0);
                        }
                    }
                    ui.separator();
                    ui.selectable_value(&mut self.layout, LayoutMode::Only3D, "3D");
                    ui.selectable_value(&mut self.layout, LayoutMode::Only2D, "2D");
                    ui.selectable_value(&mut self.layout, LayoutMode::Split, "Split");
                });
            });
            ui.add_space(3.0);
        });

        // ================= STAGE 1: DRAFT 2D PLOT / BLANK CANVAS QUICK-START BANNER =================
        let is_blank_empty = self.scene.cells.is_empty()
            && self.scene.strokes.is_empty()
            && !self.draft_plot_mode
            && self.ref_trace.data.is_none();
        if is_blank_empty {
            egui::TopBottomPanel::top("blank_quickstart_banner")
                .frame(egui::Frame::NONE.fill(Color32::from_rgb(22, 34, 44)).inner_margin(egui::Margin::symmetric(10, 6)))
                .show(ctx, |ui| {
                    ui.horizontal_centered(|ui| {
                        ui.label(
                            RichText::new("📄 BLANK MAP")
                                .strong()
                                .color(Color32::from_rgb(56, 232, 158)),
                        );
                        ui.label(RichText::new("Start from a map screenshot or draw directly using the tools on the left:").weak().size(11.5));
                        if ui
                            .add(
                                egui::Button::new(
                                    RichText::new("📋 Paste Trace From Clipboard (⌘V)")
                                        .strong()
                                        .color(Color32::from_rgb(12, 20, 26)),
                                )
                                .fill(Color32::from_rgb(84, 212, 255)),
                            )
                            .clicked()
                        {
                            self.start_new_map_from_clipboard();
                        }
                        if ui
                            .add(
                                egui::Button::new(
                                    RichText::new("🗺 Import Trace Image…")
                                        .strong()
                                        .color(Color32::from_rgb(12, 20, 26)),
                                )
                                .fill(Color32::from_rgb(56, 232, 158)),
                            )
                            .clicked()
                        {
                            if let Some(p) = pick_image_file_macos() {
                                self.start_new_map_from_trace(std::path::Path::new(&p));
                            }
                        }
                    });
                });
        } else if self.draft_plot_mode {
            egui::TopBottomPanel::top("draft_plot_banner")
                .frame(egui::Frame::NONE.fill(Color32::from_rgb(24, 38, 48)).inner_margin(egui::Margin::symmetric(10, 6)))
                .show(ctx, |ui| {
                    ui.horizontal_centered(|ui| {
                        let stage_lbl = if self.trace_preview.is_some() {
                            "👁 STAGE 1 · LIVE TRACE GUIDE LINES"
                        } else {
                            "📐 STAGE 1B · EDITABLE 2D PLOT"
                        };
                        ui.label(
                            RichText::new(stage_lbl)
                                .strong()
                                .color(Color32::from_rgb(255, 206, 84)),
                        );
                        ui.separator();
                        let summary = if let Some(tp) = &self.trace_preview {
                            let nc = tp.zones.iter().filter(|z| z.kind == "courtyard" || z.kind == "carpark").count();
                            format!(
                                "{:.0}×{:.0}m · {} splines · {} plots · {} bldgs (scale {:.2}×) · {} courtyards ({:.0}ms)",
                                tp.playable_w, tp.playable_h, tp.roads.len(), tp.plots.len(), tp.buildings.len(), self.vec_opts.building_scale, nc, tp.compute_ms
                            )
                        } else if let Some(st) = &self.last_vec_stats {
                            format!(
                                "Committed {:.0}×{:.0}m · {} roads · {} bldgs · {} courtyards",
                                st.playable_w, st.playable_h, st.roads, st.buildings, st.courtyard_zones
                            )
                        } else {
                            format!(
                                "Level Frame {:.0}×{:.0}m — Slide 1:1 map or tweak splines & Building Scale",
                                self.vec_opts.level_w, self.vec_opts.level_h
                            )
                        };
                        ui.label(RichText::new(summary).monospace().size(11.5));
                        ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                            if ui
                                .add(
                                    egui::Button::new(
                                        RichText::new("🚀 Approve & Populate 3D")
                                            .strong()
                                            .color(Color32::from_rgb(12, 20, 26)),
                                    )
                                    .fill(Color32::from_rgb(56, 232, 158)),
                                )
                                .clicked()
                            {
                                self.approve_plot_and_populate_3d();
                            }
                            if self.trace_preview.is_some() {
                                if ui
                                    .add(
                                        egui::Button::new(
                                            RichText::new("📐 Commit → 2D Plot")
                                                .strong()
                                                .color(Color32::from_rgb(12, 20, 26)),
                                        )
                                        .fill(Color32::from_rgb(84, 212, 255)),
                                    )
                                    .clicked()
                                {
                                    self.commit_guides_to_2d_plot();
                                }
                            } else {
                                if ui.button("👁 Back To Live Pack").clicked() {
                                    self.slide_ref_active = true;
                                    self.update_live_trace_guides();
                                }
                            }
                            if ui.toggle_value(&mut self.edit_splines_active, "✏ Edit Splines").changed() && self.edit_splines_active {
                                self.slide_ref_active = false;
                                self.show_level_frame = true;
                                if self.trace_preview.is_none() {
                                    self.update_live_trace_guides();
                                }
                            }
                            if ui.toggle_value(&mut self.slide_ref_active, "✋ Slide Map").changed() && self.slide_ref_active {
                                self.edit_splines_active = false;
                                self.show_level_frame = true;
                            }
                        });
                    });
                });
        }

        // ================= BOTTOM STATUS BAR =================
        egui::TopBottomPanel::bottom("status_bar").exact_height(24.0).show(ctx, |ui| {
            ui.horizontal_centered(|ui| {
                let ptr_y = self
                    .solved
                    .terrain
                    .height(self.canvas2d.pointer_world[0], self.canvas2d.pointer_world[1]);
                ui.label(
                    RichText::new(format!(
                        "{} bldgs · {} props · {:.0} FPS · ({:.1}, Y {:+.1}m, {:.1})",
                        self.solved.buildings.len(),
                        self.scene.props.len(),
                        self.fps_smooth,
                        self.canvas2d.pointer_world[0],
                        ptr_y,
                        self.canvas2d.pointer_world[1]
                    ))
                    .monospace()
                    .size(11.0)
                    .color(Color32::from_rgb(160, 185, 205)),
                );
                if self.auto_sync_game && !self.live_sync_msg.is_empty() {
                    ui.separator();
                    ui.label(
                        RichText::new(format!("⚡ {}", self.live_sync_msg))
                            .monospace()
                            .size(10.5)
                            .color(Color32::from_rgb(86, 198, 255)),
                    );
                }
                ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                    ui.label(RichText::new(&self.status_msg).size(11.0).color(Color32::from_rgb(56, 232, 158)));
                });
            });
        });

        // ================= LEFT SIDEBAR (TOOLS + SEARCHABLE SCENE OUTLINER) =================
        egui::SidePanel::left("left_panel").default_width(254.0).resizable(true).show(ctx, |ui| {
            ui.horizontal(|ui| {
                if ui.selectable_label(!self.left_tab_outliner, RichText::new("🛠 Tools").strong()).clicked() {
                    self.left_tab_outliner = false;
                }
                let outliner_lbl = format!(
                    "📋 Outliner ({})",
                    self.solved.buildings.len() + self.scene.props.len() + self.scene.walls.len()
                );
                if ui.selectable_label(self.left_tab_outliner, RichText::new(outliner_lbl).strong()).clicked() {
                    self.left_tab_outliner = true;
                }
            });
            ui.separator();

            if self.left_tab_outliner {
                // ===== SEARCHABLE SCENE HIERARCHY OUTLINER =====
                ui.horizontal(|ui| {
                    ui.add(
                        egui::TextEdit::singleline(&mut self.outliner_search)
                            .desired_width(ui.available_width() - 26.0)
                            .hint_text("Filter buildings, props, walls…"),
                    );
                    if !self.outliner_search.is_empty() && ui.small_button("✕").clicked() {
                        self.outliner_search.clear();
                    }
                });
                ui.label(
                    RichText::new("Click to select · Double-click or ⌖ to frame in 2D & 3D")
                        .weak()
                        .size(9.5),
                );
                ui.add_space(3.0);

                let q = self.outliner_search.trim().to_lowercase();
                let mut pick_sel: Option<Selection> = None;
                let mut do_frame = false;
                let mut do_delete: Option<Selection> = None;
                let mut do_regen_zone: Option<(usize, bool)> = None;
                let mut do_regen_road: Option<String> = None;
                let mut do_regen_bldg: Option<String> = None;
                let mut do_regen_walls = false;

                egui::ScrollArea::vertical().show(ui, |ui| {
                    // 0. Drawn Zones / Districts (Per-Zone Regen & Re-Roll right in Outliner!)
                    let zone_rows: Vec<(usize, String, String, String, bool)> = self
                        .scene
                        .districts
                        .iter()
                        .enumerate()
                        .filter(|(_, d)| {
                            q.is_empty()
                                || d.code.to_lowercase().contains(&q)
                                || d.name.to_lowercase().contains(&q)
                        })
                        .map(|(idx, d)| {
                            (idx, d.id.clone(), d.code.clone(), d.name.clone(), d.zone_meta.is_some())
                        })
                        .collect();
                    if !zone_rows.is_empty() {
                        egui::CollapsingHeader::new(RichText::new(format!("🏙 Zones ({})", zone_rows.len())).strong().size(11.0))
                            .default_open(true)
                            .show(ui, |ui| {
                                for (d_idx, zid, zcode, zname, has_meta) in zone_rows {
                                    let is_sel = matches!(
                                        &self.selection,
                                        Some(Selection::District { id }) if id == &zid
                                    );
                                    let sel_val = Selection::District { id: zid.clone() };
                                    ui.horizontal(|ui| {
                                        let badge = if has_meta { "★" } else { "◇" };
                                        ui.colored_label(Color32::from_rgb(255, 224, 96), badge);
                                        let r = ui.selectable_label(is_sel, format!("{} · {}", zcode, zname));
                                        if r.clicked() {
                                            pick_sel = Some(sel_val.clone());
                                        }
                                        if r.double_clicked() {
                                            pick_sel = Some(sel_val.clone());
                                            do_frame = true;
                                        }
                                        ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                                            if ui.small_button("🗑").on_hover_text("Delete Zone").clicked() {
                                                do_delete = Some(sel_val.clone());
                                            }
                                            if ui.small_button("⌖").on_hover_text("Frame Zone").clicked() {
                                                pick_sel = Some(sel_val.clone());
                                                do_frame = true;
                                            }
                                            if ui.small_button("🎲").on_hover_text("Re-Roll Zone Seed").clicked() {
                                                do_regen_zone = Some((d_idx, true));
                                            }
                                            if ui.small_button("↻").on_hover_text("Regen This Zone").clicked() {
                                                do_regen_zone = Some((d_idx, false));
                                            }
                                        });
                                    });
                                }
                            });
                    }

                    // 1. Buildings
                    let bldgs: Vec<_> = self
                        .solved
                        .buildings
                        .iter()
                        .filter(|b| {
                            q.is_empty()
                                || b.spec.label.to_lowercase().contains(&q)
                                || b.base_id.to_lowercase().contains(&q)
                        })
                        .collect();
                    egui::CollapsingHeader::new(RichText::new(format!("🏢 Buildings ({})", bldgs.len())).strong().size(11.0))
                        .default_open(true)
                        .show(ui, |ui| {
                            for b in bldgs {
                                let is_sel = matches!(
                                    &self.selection,
                                    Some(Selection::Building { building_id, .. }) if building_id == &b.base_id
                                );
                                let first_c = b.cells.first();
                                let sel_val = Selection::Building {
                                    building_id: b.base_id.clone(),
                                    cell_key: first_c.map(|c| c.key.clone()).unwrap_or_default(),
                                    gx: first_c.map(|c| c.gx).unwrap_or(0),
                                    gz: first_c.map(|c| c.gz).unwrap_or(0),
                                };
                                ui.horizontal(|ui| {
                                    let col = Color32::from_rgb(b.spec.color[0], b.spec.color[1], b.spec.color[2]);
                                    ui.colored_label(col, "■");
                                    let r = ui.selectable_label(
                                        is_sel,
                                        format!("{} ({})", b.spec.label, b.base_id),
                                    );
                                    if r.clicked() {
                                        pick_sel = Some(sel_val.clone());
                                    }
                                    if r.double_clicked() {
                                        pick_sel = Some(sel_val.clone());
                                        do_frame = true;
                                    }
                                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                                        if ui.small_button("🗑").on_hover_text("Delete").clicked() {
                                            do_delete = Some(sel_val.clone());
                                        }
                                        if ui.small_button("⌖").on_hover_text("Frame in 2D & 3D").clicked() {
                                            pick_sel = Some(sel_val.clone());
                                            do_frame = true;
                                        }
                                        if ui.small_button("↻").on_hover_text("Regen Building Interior & Facade").clicked() {
                                            do_regen_bldg = Some(b.base_id.clone());
                                        }
                                    });
                                });
                            }
                        });

                    // 2. Placed Props
                    let props: Vec<_> = self
                        .scene
                        .props
                        .iter()
                        .filter(|p| {
                            q.is_empty()
                                || p.title.to_lowercase().contains(&q)
                                || p.asset_id.to_lowercase().contains(&q)
                        })
                        .collect();
                    egui::CollapsingHeader::new(RichText::new(format!("📦 Placed Props ({})", props.len())).strong().size(11.0))
                        .default_open(!props.is_empty() && props.len() <= 24)
                        .show(ui, |ui| {
                            for p in props {
                                let is_sel = matches!(
                                    &self.selection,
                                    Some(Selection::Prop { uid }) if uid == &p.uid
                                );
                                let sel_val = Selection::Prop { uid: p.uid.clone() };
                                let lbl = if p.title.is_empty() { &p.asset_id } else { &p.title };
                                ui.horizontal(|ui| {
                                    let r = ui.selectable_label(is_sel, format!("{} ({:.0},{:.0})", lbl, p.x, p.z));
                                    if r.clicked() {
                                        pick_sel = Some(sel_val.clone());
                                    }
                                    if r.double_clicked() {
                                        pick_sel = Some(sel_val.clone());
                                        do_frame = true;
                                    }
                                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                                        if ui.small_button("🗑").clicked() {
                                            do_delete = Some(sel_val.clone());
                                        }
                                        if ui.small_button("⌖").clicked() {
                                            pick_sel = Some(sel_val.clone());
                                            do_frame = true;
                                        }
                                    });
                                });
                            }
                        });

                    // 3. Walls / Fences
                    let walls: Vec<_> = self
                        .scene
                        .walls
                        .iter()
                        .filter(|w| q.is_empty() || w.wall_type.to_lowercase().contains(&q))
                        .collect();
                    egui::CollapsingHeader::new(RichText::new(format!("🧱 Walls ({})", walls.len())).strong().size(11.0))
                        .default_open(false)
                        .show(ui, |ui| {
                            for (idx, w) in walls.iter().enumerate() {
                                let is_sel = matches!(
                                    &self.selection,
                                    Some(Selection::Wall { uid }) if uid == &w.uid
                                );
                                let sel_val = Selection::Wall { uid: w.uid.clone() };
                                ui.horizontal(|ui| {
                                    let r = ui.selectable_label(is_sel, format!("#{} {}", idx + 1, wall_spec(&w.wall_type).label));
                                    if r.clicked() {
                                        pick_sel = Some(sel_val.clone());
                                    }
                                    if r.double_clicked() {
                                        pick_sel = Some(sel_val.clone());
                                        do_frame = true;
                                    }
                                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                                        if ui.small_button("🗑").clicked() {
                                            do_delete = Some(sel_val.clone());
                                        }
                                        if ui.small_button("⌖").clicked() {
                                            pick_sel = Some(sel_val.clone());
                                            do_frame = true;
                                        }
                                        if ui.small_button("↻").on_hover_text("Regen Wall & Gates").clicked() {
                                            do_regen_walls = true;
                                        }
                                    });
                                });
                            }
                        });

                    // 4. Roads & Ground Zones
                    let strokes: Vec<_> = self
                        .scene
                        .strokes
                        .iter()
                        .filter(|s| q.is_empty() || s.ground_type.to_lowercase().contains(&q))
                        .collect();
                    egui::CollapsingHeader::new(RichText::new(format!("🛣 Roads & Zones ({})", strokes.len())).strong().size(11.0))
                        .default_open(false)
                        .show(ui, |ui| {
                            for (idx, s) in strokes.iter().enumerate() {
                                let is_sel = matches!(
                                    &self.selection,
                                    Some(Selection::Stroke { uid }) if uid == &s.uid
                                );
                                let sel_val = Selection::Stroke { uid: s.uid.clone() };
                                let tag = if s.closed { "Zone" } else { "Road" };
                                ui.horizontal(|ui| {
                                    let r = ui.selectable_label(is_sel, format!("{} #{} {}", tag, idx + 1, s.ground_type));
                                    if r.clicked() {
                                        pick_sel = Some(sel_val.clone());
                                    }
                                    if r.double_clicked() {
                                        pick_sel = Some(sel_val.clone());
                                        do_frame = true;
                                    }
                                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                                        if ui.small_button("🗑").clicked() {
                                            do_delete = Some(sel_val.clone());
                                        }
                                        if ui.small_button("⌖").clicked() {
                                            pick_sel = Some(sel_val.clone());
                                            do_frame = true;
                                        }
                                        if ui
                                            .small_button("↻")
                                            .on_hover_text(if s.closed { "Regen Lot & Props" } else { "Regen Road, Joins & Adjacent Zones" })
                                            .clicked()
                                        {
                                            do_regen_road = Some(s.uid.clone());
                                        }
                                    });
                                });
                            }
                        });

                    // 5. Raid Markers
                    let markers: Vec<_> = self
                        .scene
                        .markers
                        .iter()
                        .filter(|m| {
                            q.is_empty()
                                || m.label.to_lowercase().contains(&q)
                                || m.kind.to_lowercase().contains(&q)
                        })
                        .collect();
                    egui::CollapsingHeader::new(RichText::new(format!("📍 Markers ({})", markers.len())).strong().size(11.0))
                        .default_open(false)
                        .show(ui, |ui| {
                            for m in markers {
                                let is_sel = matches!(
                                    &self.selection,
                                    Some(Selection::Marker { uid }) if uid == &m.uid
                                );
                                let sel_val = Selection::Marker { uid: m.uid.clone() };
                                ui.horizontal(|ui| {
                                    let r = ui.selectable_label(is_sel, format!("{} [{}]", m.label, m.kind));
                                    if r.clicked() {
                                        pick_sel = Some(sel_val.clone());
                                    }
                                    if r.double_clicked() {
                                        pick_sel = Some(sel_val.clone());
                                        do_frame = true;
                                    }
                                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                                        if ui.small_button("🗑").clicked() {
                                            do_delete = Some(sel_val.clone());
                                        }
                                        if ui.small_button("⌖").clicked() {
                                            pick_sel = Some(sel_val.clone());
                                            do_frame = true;
                                        }
                                    });
                                });
                            }
                        });

                    // 6. Terrain Sculpt Nodes
                    if !self.scene.terrain_nodes.is_empty() {
                        let tnodes: Vec<_> = self
                            .scene
                            .terrain_nodes
                            .iter()
                            .filter(|t| q.is_empty() || t.kind.to_lowercase().contains(&q))
                            .collect();
                        egui::CollapsingHeader::new(RichText::new(format!("⛰ Terrain ({})", tnodes.len())).strong().size(11.0))
                            .default_open(false)
                            .show(ui, |ui| {
                                for (idx, t) in tnodes.iter().enumerate() {
                                    let is_sel = matches!(
                                        &self.selection,
                                        Some(Selection::TerrainNode { uid }) if uid == &t.uid
                                    );
                                    let sel_val = Selection::TerrainNode { uid: t.uid.clone() };
                                    ui.horizontal(|ui| {
                                        let r = ui.selectable_label(is_sel, format!("#{} {} ({:+.1}m)", idx + 1, t.kind, t.height));
                                        if r.clicked() {
                                            pick_sel = Some(sel_val.clone());
                                        }
                                        if r.double_clicked() {
                                            pick_sel = Some(sel_val.clone());
                                            do_frame = true;
                                        }
                                        ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                                            if ui.small_button("🗑").clicked() {
                                                do_delete = Some(sel_val.clone());
                                            }
                                            if ui.small_button("⌖").clicked() {
                                                pick_sel = Some(sel_val.clone());
                                                do_frame = true;
                                            }
                                        });
                                    });
                                }
                            });
                    }
                });

                if let Some(sel) = pick_sel {
                    self.selection = Some(sel);
                    if do_frame {
                        self.frame_selection();
                    }
                }
                if let Some((d_idx, reroll)) = do_regen_zone {
                    self.regen_single_zone(d_idx, reroll);
                } else if let Some(uid) = do_regen_road {
                    self.regen_single_road(&uid);
                } else if let Some(bid) = do_regen_bldg {
                    self.regen_single_building(&bid, true);
                } else if do_regen_walls {
                    self.rebuild_all();
                    self.status_msg = format!(
                        "Regenerated {} walls, gates & 90° masonry corner piers",
                        self.solved.urban.resolved_walls.len()
                    );
                }
                if let Some(del_sel) = do_delete {
                    let was_selected = self.selection.as_ref() == Some(&del_sel);
                    let mut tmp = Some(del_sel);
                    if let Some((lbl, ic)) = Gizmo3DState::delete_selection(&mut self.scene, &mut tmp) {
                        if was_selected {
                            self.selection = None;
                        }
                        self.history.commit(&self.scene, &lbl, &ic);
                        self.rebuild_all();
                        self.status_msg = lbl;
                    }
                }
            } else {
                ui.horizontal_wrapped(|ui| {
                    for (t, lbl) in [
                        (Tool::Select, "Select (V)"),
                        (Tool::Build, "Build (B)"),
                        (Tool::ZoneFill, "Auto-Zone (Z)"),
                        (Tool::Rooms, "Rooms"),
                        (Tool::Walls, "Walls (G)"),
                        (Tool::Pen, "Roads/Zones (P)"),
                        (Tool::Terrain, "Terrain"),
                        (Tool::Asset, "Assets"),
                        (Tool::Erase, "Erase"),
                    ] {
                        if ui.selectable_label(self.tool == t, lbl).clicked() {
                            self.tool = t;
                        }
                    }
                });
                ui.separator();

                egui::ScrollArea::vertical().show(ui, |ui| match self.tool {
                Tool::Build => {
                    ui.label(RichText::new("PAINT BUILDING SHAPE").strong().size(11.0));
                    ui.horizontal(|ui| {
                        ui.selectable_value(&mut self.build_paint_mode, BuildPaintMode::PaintBrush, "▦ Brush");
                        ui.selectable_value(&mut self.build_paint_mode, BuildPaintMode::DragBox, "Box");
                        ui.selectable_value(&mut self.build_paint_mode, BuildPaintMode::FreehandShape, "Shape");
                    });
                    if self.build_paint_mode == BuildPaintMode::PaintBrush {
                        ui.horizontal(|ui| {
                            ui.label(RichText::new("Brush:").size(10.5));
                            for (sz, lbl) in [(1, "1×1"), (2, "2×2"), (3, "3×3")] {
                                ui.selectable_value(&mut self.build_brush_size, sz, lbl);
                            }
                        });
                    }
                    let hint = match self.build_paint_mode {
                        BuildPaintMode::PaintBrush => "Click-drag to sweep any L/U/T shape · Alt+Drag for Box · Shift+Click raises +1 floor.",
                        BuildPaintMode::DragBox => "Click & drag corner-to-corner to pull out a snapped building footprint.",
                        BuildPaintMode::FreehandShape => "Click-drag an outline loop around any shape; interior cells fill on release.",
                    };
                    ui.label(RichText::new(hint).weak().size(9.5));
                    ui.separator();
                    let choose_type = |ui: &mut egui::Ui, sp: &crate::catalogue::BuildingSpec, active: &mut String| {
                        let sel = active == sp.key();
                        let col = Color32::from_rgb(sp.color[0], sp.color[1], sp.color[2]);
                        ui.horizontal(|ui| {
                            ui.colored_label(col, "■");
                            if ui.selectable_label(sel, sp.label).clicked() {
                                *active = sp.key().to_string();
                            }
                        });
                    };
                    ui.collapsing("Landmarks", |ui| {
                        for sp in all_building_specs().iter().filter(|s| s.landmark.is_some()) {
                            choose_type(ui, sp, &mut self.active_building_type);
                        }
                    });
                    ui.label(RichText::new("BUILDING TYPES (incl. Sealed Fillers)").strong().size(11.0));
                    for sp in all_building_specs().iter().filter(|s| s.landmark.is_none()) {
                        choose_type(ui, sp, &mut self.active_building_type);
                    }
                }
                Tool::ZoneFill => {
                    ui.label(RichText::new("AUTO-FILL DISTRICT ZONES").strong().size(11.0));
                    ui.horizontal(|ui| {
                        ui.selectable_value(&mut self.zone_paint_mode, ZonePaintMode::FreehandZone, "Freehand");
                        ui.selectable_value(&mut self.zone_paint_mode, ZonePaintMode::DragBox, "Box");
                        ui.selectable_value(&mut self.zone_paint_mode, ZonePaintMode::FloodBlock, "Block");
                    });
                    let zhint = match self.zone_paint_mode {
                        ZonePaintMode::FreehandZone => "Click-drag ANY zone outline (or tap corners + Enter). Auto-fills with aligned buildings & yards! Alt+Drag = Box.",
                        ZonePaintMode::DragBox => "Click & drag a rectangular zone; auto-fills with aligned buildings, gardens & carparks.",
                        ZonePaintMode::FloodBlock => "Click once inside any road-bounded city block to fill the entire block automatically!",
                    };
                    ui.label(RichText::new(zhint).weak().size(9.5));
                    ui.separator();

                    ui.label(RichText::new("ZONE TYPE").strong().size(10.5));
                    for &pt in PlotType::ALL {
                        if pt == PlotType::Auto {
                            continue;
                        }
                        let [r, g, b] = pt.color_rgb();
                        let sel = self.zone_fill_cfg.plot_type == pt;
                        ui.horizontal(|ui| {
                            ui.colored_label(Color32::from_rgb(r, g, b), "■");
                            if ui.selectable_label(sel, pt.label()).clicked() {
                                self.zone_fill_cfg.plot_type = pt;
                                let (mn, mx) = pt.default_size_range_scale();
                                self.zone_fill_cfg.min_scale = mn;
                                self.zone_fill_cfg.max_scale = mx;
                            }
                        });
                    }
                    ui.separator();

                    egui::ComboBox::from_label("Layout")
                        .selected_text(self.zone_fill_cfg.layout.label())
                        .show_ui(ui, |ui| {
                            for &ly in PlotLayout::ALL {
                                if ly == PlotLayout::MatchOsm {
                                    continue;
                                }
                                ui.selectable_value(&mut self.zone_fill_cfg.layout, ly, ly.label());
                            }
                        });
                    let mut min_w_m = ((4.0 * self.zone_fill_cfg.min_scale).round() * 3.0).clamp(6.0, 27.0);
                    let mut max_w_m = ((4.0 * self.zone_fill_cfg.max_scale).round() * 3.0).clamp(min_w_m, 30.0);
                    ui.label(
                        RichText::new(format!("BUILDING WIDTH RANGE ({:.0}m .. {:.0}m)", min_w_m, max_w_m))
                            .strong()
                            .size(10.0),
                    );
                    if ui
                        .add(egui::Slider::new(&mut min_w_m, 6.0..=27.0).step_by(3.0).suffix(" m").text("Min Width"))
                        .changed()
                    {
                        self.zone_fill_cfg.min_scale = min_w_m / 12.0;
                        if self.zone_fill_cfg.max_scale < self.zone_fill_cfg.min_scale {
                            self.zone_fill_cfg.max_scale = self.zone_fill_cfg.min_scale;
                        }
                    }
                    if ui
                        .add(egui::Slider::new(&mut max_w_m, 6.0..=30.0).step_by(3.0).suffix(" m").text("Max Width"))
                        .changed()
                    {
                        self.zone_fill_cfg.max_scale = max_w_m / 12.0;
                        if self.zone_fill_cfg.min_scale > self.zone_fill_cfg.max_scale {
                            self.zone_fill_cfg.min_scale = self.zone_fill_cfg.max_scale;
                        }
                    }
                    ui.add(
                        egui::Slider::new(&mut self.zone_fill_cfg.density, 0.25..=1.0)
                            .text("Density"),
                    );
                    let mut tc = self.zone_fill_cfg.target_count as i32;
                    if ui.add(egui::Slider::new(&mut tc, 0..=36).text("Target (0=Auto)")).changed() {
                        self.zone_fill_cfg.target_count = tc.max(0) as usize;
                    }
                    let mut use_sb = self.zone_fill_cfg.setback_m.is_some();
                    if ui.checkbox(&mut use_sb, "Custom Inset / Setback (m)").changed() {
                        self.zone_fill_cfg.setback_m = if use_sb { Some(3.0) } else { None };
                    }
                    if let Some(sb) = &mut self.zone_fill_cfg.setback_m {
                        ui.add(egui::Slider::new(sb, 0.5..=16.0).text("Inset (m)"));
                    }
                    ui.checkbox(&mut self.zone_fill_cfg.carve_yards, "Bounded Carpark & Sub-Lot Yards");
                    ui.checkbox(&mut self.zone_fill_cfg.inner_walls, "Inner Walls Between Buildings");
                    ui.checkbox(&mut self.zone_fill_cfg.save_district, "Save Selectable Zone Boundary");
                    ui.horizontal(|ui| {
                        ui.label(format!("Seed #{}", self.zone_fill_cfg.seed));
                        if ui.button("🎲 Next Seed").clicked() {
                            self.zone_fill_cfg.seed = self.zone_fill_cfg.seed.wrapping_add(1);
                        }
                    });
                }
                Tool::Walls => {
                    ui.label(RichText::new("BOUNDARIES, HEDGES & GATES (22)").strong().size(11.0));
                    ui.label(RichText::new("Click-drag to paint a smooth curved wall, or tap corners + Enter.").weak().size(9.5));
                    ui.add(egui::Slider::new(&mut self.curve_smooth, 0.5..=4.0).text("Curve Smooth"));
                    ui.separator();
                    for sp in all_wall_specs() {
                        let sel = self.active_wall_type == sp.id;
                        let col = Color32::from_rgb(sp.swatch[0], sp.swatch[1], sp.swatch[2]);
                        ui.horizontal(|ui| {
                            ui.colored_label(col, "▬");
                            if ui.selectable_label(sel, format!("{} ({:.1}m)", sp.label, sp.height)).clicked() {
                                self.active_wall_type = sp.id.to_string();
                            }
                        });
                    }
                }
                Tool::Pen => {
                    ui.label(RichText::new("PAINT SMOOTH ROADS & ZONES").strong().size(11.0));
                    ui.label(RichText::new("Click-drag to paint a road or zone; automatically smooths into a clean Bezier curve with snap joins! (Or tap points + Enter.)").weak().size(9.5));
                    ui.add(egui::Slider::new(&mut self.curve_smooth, 0.5..=4.0).text("Curve Smooth"));
                    if !self.pen_closed {
                        let def_w = ground_spec(&self.active_ground_type).width;
                        let mut rw = self.road_width_override.unwrap_or(def_w);
                        if ui.add(egui::Slider::new(&mut rw, 2.5..=14.0).text("Width (m)")).changed() {
                            self.road_width_override = Some(rw);
                        }
                        ui.checkbox(&mut self.road_auto_snap, "Auto-Snap Joins to Existing Roads");
                    }
                    ui.checkbox(&mut self.pen_closed, "Closed Polygon Zone (Car Park / Yard / Garden)");
                    ui.separator();
                    for sp in all_ground_specs() {
                        let sel = self.active_ground_type == sp.id;
                        let col = Color32::from_rgb(sp.color[0], sp.color[1], sp.color[2]);
                        ui.horizontal(|ui| {
                            ui.colored_label(col, "■");
                            if ui.selectable_label(sel, sp.label).clicked() {
                                self.active_ground_type = sp.id.to_string();
                                self.pen_closed = !sp.road;
                                self.road_width_override = None;
                            }
                        });
                    }
                }
                Tool::Terrain => {
                    ui.label(RichText::new("3D TOPOLOGY SCULPT BRUSH").strong().size(11.0));
                    ui.label(RichText::new("Left-click 2D map to sculpt; Right-click to remove nearest node. Buildings automatically adapt with stone plinths, basement vents & stairs!").weak().size(10.0));
                    ui.add_space(6.0);
                    ui.selectable_value(&mut self.terrain_mode, "hill".into(), "▲ Raise Hill / Berm");
                    ui.selectable_value(&mut self.terrain_mode, "divot".into(), "▼ Dig Divot / Swale");
                    ui.selectable_value(&mut self.terrain_mode, "plateau".into(), "▬ Flatten Plateau");
                    ui.add_space(6.0);
                    ui.add(egui::Slider::new(&mut self.terrain_radius, 4.0..=32.0).text("Radius (m)"));
                    ui.add(egui::Slider::new(&mut self.terrain_height, 0.3..=4.0).text("Height (m)"));
                    ui.add_space(8.0);
                    ui.label(format!(
                        "Map Relief: {:.1}m .. {:.1}m ({} sculpt nodes)",
                        self.solved.terrain.min_elev,
                        self.solved.terrain.max_elev,
                        self.scene.terrain_nodes.len()
                    ));
                    if !self.scene.terrain_nodes.is_empty() && ui.button("Clear Custom Sculpt Nodes").clicked() {
                        self.scene.terrain_nodes.clear();
                        self.history.commit(&self.scene, "Clear Terrain Sculpt", "⛰");
                        self.rebuild_all();
                    }
                }
                Tool::Rooms => {
                    ui.label(RichText::new("ROOM OVERRIDE PAINT").strong().size(11.0));
                    for r in ["shopfront", "showroom", "dining_floor", "kitchen", "living_room", "bedroom", "storeroom", "vehicle_bay", "machine_shop", "nave", "vestry"] {
                        if ui.selectable_label(self.active_room_type == r, r).clicked() {
                            self.active_room_type = r.to_string();
                        }
                    }
                }
                _ => {
                    ui.label(RichText::new(format!("ASSET LIBRARY ({} REAL 3D ASSETS)", self.assets.items.len())).strong().size(11.0));
                    ui.text_edit_singleline(&mut self.asset_search);
                    ui.horizontal(|ui| {
                        for (k, l) in [("all", "All"), ("review", "New(12)"), ("prop", "Props"), ("street", "Kit"), ("container", "Loot")] {
                            if ui.selectable_label(self.asset_tab == k, l).clicked() {
                                self.asset_tab = k.to_string();
                            }
                        }
                    });
                    let q = self.asset_search.to_lowercase();
                    for item in &self.assets.items {
                        if self.asset_tab != "all" && item.source != self.asset_tab {
                            continue;
                        }
                        if !q.is_empty() && !item.title.to_lowercase().contains(&q) && !item.id.to_lowercase().contains(&q) {
                            continue;
                        }
                        let is_stamp = self.stamp_asset.as_ref().map(|x| x.0 == item.source && x.1 == item.id).unwrap_or(false);
                        if ui.selectable_label(is_stamp, format!("{} [{:.1}×{:.1}m]", item.title, item.bounds[0], item.bounds[2])).clicked() {
                            self.stamp_asset = Some((item.source.clone(), item.id.clone(), item.title.clone(), item.bounds));
                            self.tool = Tool::Asset;
                        }
                    }
                }
            });
            }
        });

        // ================= RIGHT SIDEBAR (SCROLLABLE INSPECTOR + TRACE + HISTORY) =================
        egui::SidePanel::right("right_panel").default_width(270.0).resizable(true).show(ctx, |ui| {
            egui::ScrollArea::vertical().show(ui, |ui| {
            let mut dirty = false;
            let mut commit_note: Option<(&str, &str)> = None;

            ui.horizontal(|ui| {
                ui.label(RichText::new("INSPECTOR").strong().color(Color32::from_rgb(56, 232, 158)));
                if self.selection.is_some() {
                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                        if ui.small_button("✕").on_hover_text("Clear selection").clicked() {
                            self.selection = None;
                        }
                    });
                }
            });
            if self.selection.is_some() {
                ui.horizontal(|ui| {
                    if ui.small_button("⌖ Frame").on_hover_text("Frame selected in 2D & 3D (F)").clicked() {
                        self.frame_selection();
                    }
                    if ui.small_button("Dup").on_hover_text("Duplicate selected (⌘D or Alt+Drag)").clicked() {
                        self.duplicate_current_selection();
                    }
                    if ui.small_button("⬇ Ground").on_hover_text("Snap flush to floor / road / terrain (End)").clicked() {
                        self.ground_current_selection();
                    }
                    if ui.small_button("🗑 Del").on_hover_text("Delete selected (Del)").clicked() {
                        self.delete_current_selection();
                    }
                });
            }
            ui.separator();

            // ================= PER-PLOT INSPECTOR (TYPE · LAYOUT · SCALE · TARGET COUNT) =================
            if let Some(tp_snap) = self.trace_preview.clone() {
                if !tp_snap.plots.is_empty() {
                    // Auto-select Plot #1 if nothing selected yet or previous id out of range
                    if self.selected_plot_id.map(|id| !tp_snap.plots.iter().any(|p| p.id == id)).unwrap_or(true) {
                        self.selected_plot_id = Some(tp_snap.plots[0].id);
                    }
                    let sel_id = self.selected_plot_id.unwrap_or(1);
                    if let Some(plot) = tp_snap.plots.iter().find(|p| p.id == sel_id).cloned() {
                        let [cr, cg, cb] = plot.plot_type.color_rgb();
                        egui::Frame::NONE
                            .fill(Color32::from_rgb(20, 29, 40))
                            .stroke(egui::Stroke::new(1.2_f32, Color32::from_rgb(cr, cg, cb)))
                            .corner_radius(5.0)
                            .inner_margin(egui::Margin::same(8))
                            .show(ui, |ui| {
                                ui.horizontal(|ui| {
                                    ui.label(
                                        RichText::new(format!("⬠ PLOT #{}", plot.id))
                                            .strong()
                                            .color(Color32::from_rgb(255, 228, 96)),
                                    );
                                    ui.label(RichText::new(format!("{:.0} m²", plot.area_m2)).weak().size(10.5));
                                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                                        if ui.small_button("▶").clicked() {
                                            let idx = tp_snap.plots.iter().position(|p| p.id == sel_id).unwrap_or(0);
                                            self.selected_plot_id = Some(tp_snap.plots[(idx + 1) % tp_snap.plots.len()].id);
                                        }
                                        if ui.small_button("◀").clicked() {
                                            let idx = tp_snap.plots.iter().position(|p| p.id == sel_id).unwrap_or(0);
                                            let prev = if idx == 0 { tp_snap.plots.len() - 1 } else { idx - 1 };
                                            self.selected_plot_id = Some(tp_snap.plots[prev].id);
                                        }
                                    });
                                });

                                // Capacity readout showing Scale strictly as the limiting factor!
                                let cap_msg = if let Some(tgt) = plot.target_count {
                                    if tgt > plot.max_fit_at_scale {
                                        format!(
                                            "Packed: {} / {} target (capped by {:.2}× scale!)",
                                            plot.packed_count, tgt, plot.effective_scale
                                        )
                                    } else {
                                        format!(
                                            "Packed: {} / {} target (max {} fit at {:.2}×)",
                                            plot.packed_count, tgt, plot.max_fit_at_scale, plot.effective_scale
                                        )
                                    }
                                } else {
                                    format!(
                                        "Packed: {} bldgs (max {} fit at {:.2}× scale)",
                                        plot.packed_count, plot.max_fit_at_scale, plot.effective_scale
                                    )
                                };
                                ui.label(RichText::new(cap_msg).monospace().size(10.0).color(Color32::from_rgb(185, 228, 245)));
                                ui.add_space(4.0);

                                // Lookup or build editable PlotOverride anchored at this plot's centroid
                                let ov_idx = self.vec_opts.plot_overrides.iter().position(|o| {
                                    crate::road_solver::point_in_poly(o.anchor_cx, o.anchor_cz, &plot.pts)
                                        || (o.anchor_cx - plot.cx).hypot(o.anchor_cz - plot.cz) < 18.0
                                });
                                let mut ov = ov_idx
                                    .map(|i| self.vec_opts.plot_overrides[i].clone())
                                    .unwrap_or_else(|| PlotOverride::new_at(plot.cx, plot.cz));
                                ov.anchor_cx = plot.cx;
                                ov.anchor_cz = plot.cz;

                                let mut ov_changed = false;

                                // 1. Plot Type (10 archetypes!)
                                egui::ComboBox::from_id_salt("plot_type_cb")
                                    .selected_text(if ov.plot_type == PlotType::Auto {
                                        format!("Auto ({})", plot.plot_type.short_tag())
                                    } else {
                                        ov.plot_type.label().to_string()
                                    })
                                    .width(172.0)
                                    .show_ui(ui, |ui| {
                                        for &pt in PlotType::ALL {
                                            if ui.selectable_label(ov.plot_type == pt, pt.label()).clicked() {
                                                ov.plot_type = pt;
                                                ov_changed = true;
                                            }
                                        }
                                    });

                                // 2. Layout Style (8 placement patterns!)
                                egui::ComboBox::from_id_salt("plot_layout_cb")
                                    .selected_text(if ov.layout == PlotLayout::Auto {
                                        format!("Auto ({})", plot.layout.short_tag())
                                    } else {
                                        ov.layout.label().to_string()
                                    })
                                    .width(172.0)
                                    .show_ui(ui, |ui| {
                                        for &lt in PlotLayout::ALL {
                                            if ui.selectable_label(ov.layout == lt, lt.label()).clicked() {
                                                ov.layout = lt;
                                                ov_changed = true;
                                            }
                                        }
                                    });

                                // 3. Per-Plot Building Scale (scale is the limiting factor!)
                                let mut custom_scale = ov.building_scale.is_some();
                                let mut s_val = ov.building_scale.unwrap_or(self.vec_opts.building_scale);
                                ui.horizontal(|ui| {
                                    if ui.checkbox(&mut custom_scale, "Scale").changed() {
                                        ov.building_scale = if custom_scale { Some(s_val) } else { None };
                                        ov_changed = true;
                                    }
                                    if ui.add(egui::Slider::new(&mut s_val, 0.45..=2.2).suffix("×")).changed() {
                                        ov.building_scale = Some(s_val);
                                        ov_changed = true;
                                    }
                                });

                                // 4. Per-Plot Target Building Count (strictly capped by scale capacity!)
                                let mut use_target = ov.target_count.is_some();
                                let mut t_val = ov.target_count.unwrap_or(plot.packed_count);
                                ui.horizontal(|ui| {
                                    if ui.checkbox(&mut use_target, "Target").changed() {
                                        ov.target_count = if use_target { Some(t_val) } else { None };
                                        ov_changed = true;
                                    }
                                    if ui.add(egui::Slider::new(&mut t_val, 0..=24).suffix(" bldgs")).changed() {
                                        ov.target_count = Some(t_val);
                                        ov_changed = true;
                                    }
                                });

                                // 5. Per-Plot Road Snap / Set-Back Distance (m)
                                let mut use_sb = ov.setback_m.is_some();
                                let mut sb_val = ov.setback_m.unwrap_or(0.65);
                                ui.horizontal(|ui| {
                                    if ui.checkbox(&mut use_sb, "Setback").changed() {
                                        ov.setback_m = if use_sb { Some(sb_val) } else { None };
                                        ov_changed = true;
                                    }
                                    if ui.add(egui::Slider::new(&mut sb_val, 0.5..=16.0).suffix("m")).changed() {
                                        ov.setback_m = Some(sb_val);
                                        ov_changed = true;
                                    }
                                });

                                ui.horizontal(|ui| {
                                    if ui.small_button("↺ Reset Plot").clicked() {
                                        if let Some(idx) = ov_idx {
                                            self.vec_opts.plot_overrides.remove(idx);
                                            self.pending_retrace = true;
                                        }
                                    }
                                    if !self.vec_opts.plot_overrides.is_empty() && ui.small_button("Clear All").clicked() {
                                        self.vec_opts.plot_overrides.clear();
                                        self.pending_retrace = true;
                                    }
                                });

                                if ov_changed {
                                    if let Some(idx) = ov_idx {
                                        self.vec_opts.plot_overrides[idx] = ov;
                                    } else {
                                        self.vec_opts.plot_overrides.push(ov);
                                    }
                                    self.pending_retrace = true;
                                }
                            });
                        ui.separator();
                    }
                }
            }

            match self.selection.clone() {
                Some(Selection::Building { building_id, .. }) => {
                    if let Some(sb) = self.solved.buildings.iter().find(|b| b.base_id == building_id).cloned() {
                        ui.label(RichText::new(sb.spec.label).strong());
                        ui.label(RichText::new(format!("{} cells · {} floors · {}", sb.cells.len(), sb.style.max_floors, if sb.spec.non_accessible { "SEALED FILLER" } else { "ENTERABLE" })).weak().size(11.0));
                        ui.add_space(4.0);

                        let tf = self.scene.transforms.entry(building_id.clone()).or_default();
                        ui.horizontal(|ui| {
                            ui.label("X");
                            if ui.add(egui::DragValue::new(&mut tf.ox).speed(0.1).suffix("m")).changed() {
                                dirty = true;
                            }
                            ui.label("Y");
                            if ui.add(egui::DragValue::new(&mut tf.oy).speed(0.05).range(-12.0..=24.0).suffix("m")).changed() {
                                dirty = true;
                            }
                            ui.label("Z");
                            if ui.add(egui::DragValue::new(&mut tf.oz).speed(0.1).suffix("m")).changed() {
                                dirty = true;
                            }
                        });
                        let mut deg = tf.angle.to_degrees();
                        if ui.add(egui::Slider::new(&mut deg, -180.0..=180.0).text("Angle°")).changed() {
                            tf.angle = deg.to_radians();
                            dirty = true;
                        }
                        ui.horizontal(|ui| {
                            if ui.button("↻ Regen Building").on_hover_text("Re-roll this building's windows, rooms, interior furniture & loot").clicked() {
                                let entry = self.scene.building_seeds.entry(building_id.clone()).or_insert(0);
                                *entry = entry.wrapping_add(1);
                                dirty = true;
                                commit_note = Some(("Regen Building", "↻"));
                            }
                            if ui.button("🎲 Re-Roll Look").on_hover_text("Re-roll paint, facade & interior layout").clicked() {
                                let entry = self.scene.building_seeds.entry(building_id.clone()).or_insert(0);
                                *entry = entry.wrapping_add(1);
                                for c in self.scene.cells.values_mut() {
                                    if c.building_id == building_id {
                                        c.paint = None;
                                        c.trim = None;
                                        c.cladding = None;
                                    }
                                }
                                dirty = true;
                                commit_note = Some(("Re-Roll Building Look", "🎲"));
                            }
                        });
                        ui.horizontal(|ui| {
                            if ui.button("Contour Snap").clicked() {
                                let snap = contour_snap_to_road(&sb, &self.solved.road_network);
                                self.scene.transforms.insert(building_id.clone(), snap);
                                dirty = true;
                                commit_note = Some(("Contour Snap Building", "↻"));
                            }
                            if ui.button("Reset Xform").clicked() {
                                self.scene.transforms.remove(&building_id);
                                dirty = true;
                                commit_note = Some(("Reset Building Transform", "↺"));
                            }
                        });

                        // Quick Building Type switcher (including Sealed Fillers!)
                        egui::ComboBox::from_label("Type")
                            .selected_text(sb.spec.label)
                            .show_ui(ui, |ui| {
                                for sp in all_building_specs() {
                                    let choice = ui.selectable_label(sb.spec.key() == sp.key(), sp.label);
                                    if sp.landmark.is_some() {
                                        choice.clone().on_hover_text("Keep this building in place when regenerating its district.");
                                    }
                                    if choice.clicked() {
                                        crate::trace_vectorizer::change_type(&mut self.scene, &building_id, sp.key());
                                        dirty = true;
                                        commit_note = Some(("Change Building Type", "▦"));
                                    }
                                }
                            });

                        egui::ComboBox::from_label("Roof")
                            .selected_text(&sb.style.roof)
                            .show_ui(ui, |ui| {
                                for r in ["flat", "gable", "hip", "sawtooth", "aframe", "steeple", "canopy"] {
                                    if ui.selectable_label(sb.style.roof == r, r).clicked() {
                                        for c in self.scene.cells.values_mut() {
                                            if c.building_id == building_id {
                                                c.roof = Some(r.to_string());
                                            }
                                        }
                                        dirty = true;
                                        commit_note = Some(("Change Roof", "⌂"));
                                    }
                                }
                            });
                    }
                }
                Some(Selection::Wall { uid }) => {
                    if let Some(w) = self.scene.walls.iter_mut().find(|x| x.uid == uid) {
                        ui.label(RichText::new("BOUNDARY / WALL").strong());
                        let cur = wall_spec(&w.wall_type).label;
                        egui::ComboBox::from_label("Style").selected_text(cur).show_ui(ui, |ui| {
                            for sp in all_wall_specs() {
                                if ui.selectable_label(w.wall_type == sp.id, sp.label).clicked() {
                                    w.wall_type = sp.id.to_string();
                                    dirty = true;
                                    commit_note = Some(("Change Boundary Style", "🧱"));
                                }
                            }
                        });
                        let mut pw = w.panel_width.unwrap_or(2.4);
                        if ui.add(egui::Slider::new(&mut pw, 0.8..=4.0).text("Panel W")).changed() {
                            w.panel_width = Some(pw);
                            dirty = true;
                        }
                        ui.horizontal(|ui| {
                            if w.nodes.is_none() {
                                if ui
                                    .button("✒ Bezier Handles")
                                    .on_hover_text("Convert polyline wall to editable Illustrator Bezier curves (keeps exact shape!)")
                                    .clicked()
                                {
                                    if let Some(pts) = w.points.take() {
                                        w.kind = "bezier".into();
                                        w.nodes = Some(poly_pts_to_bezier_nodes(&pts, false, false));
                                        dirty = true;
                                        commit_note = Some(("Enable Wall Bezier Handles", "✒"));
                                    }
                                }
                            } else {
                                if ui.button("〰 Smooth").on_hover_text("Smooth all Bezier anchor handles").clicked() {
                                    if let Some(nodes) = &w.nodes {
                                        let pts: Vec<_> = nodes.iter().map(|n| crate::model::Pt2 { x: n.x, z: n.z }).collect();
                                        w.nodes = Some(poly_pts_to_bezier_nodes(&pts, false, true));
                                        dirty = true;
                                        commit_note = Some(("Smooth Wall Bezier", "〰"));
                                    }
                                }
                                if ui.button("◿ Corners").on_hover_text("Retract all Bezier handles to sharp corners").clicked() {
                                    if let Some(nodes) = &mut w.nodes {
                                        for nd in nodes.iter_mut() {
                                            nd.in_h = None;
                                            nd.out_h = None;
                                        }
                                        dirty = true;
                                        commit_note = Some(("Straighten Wall Corners", "◿"));
                                    }
                                }
                            }
                        });
                        let w_snapshot = w.clone();
                        ui.horizontal(|ui| {
                            if ui
                                .button("↳ Continue End")
                                .on_hover_text("Continue drawing this wall/fence directly from its endpoint (or pick Wall tool & click either endpoint!)")
                                .clicked()
                            {
                                self.active_wall_type = w_snapshot.wall_type.clone();
                                self.tool = Tool::Walls;
                                if self.canvas2d.start_continue_wall(&w_snapshot, true) {
                                    self.status_msg = format!(
                                        "↳ Continuing {} from endpoint · Click to extend · Dbl-Click / Enter to finish",
                                        wall_spec(&w_snapshot.wall_type).label
                                    );
                                }
                            }
                            if ui.button("↻ Regen Wall & Gates").on_hover_text("Re-run M2/M16 gate carving, pier matching & corner welding").clicked() {
                                dirty = true;
                                self.status_msg = "Regenerated wall segments, gates & corner piers".into();
                            }
                            if ui.button("🗑 Delete Wall").clicked() {
                                self.scene.walls.retain(|x| x.uid != uid);
                                self.selection = None;
                                dirty = true;
                                commit_note = Some(("Delete Wall", "⌫"));
                            }
                        });
                    }
                }
                Some(Selection::District { id }) => {
                    if let Some(d_idx) = self.scene.districts.iter().position(|d| d.id == id) {
                        ui.label(
                            RichText::new(format!(
                                "ZONE BOUNDARY · {} ({})",
                                self.scene.districts[d_idx].code, self.scene.districts[d_idx].name
                            ))
                            .strong()
                            .color(Color32::from_rgb(255, 224, 96)),
                        );
                        ui.label(
                            RichText::new("Drag yellow corners on 2D map to reshape · Click '+' midpoints to add corner · Shift+Click corner to remove.")
                                .weak()
                                .size(9.5),
                        );
                        ui.separator();

                        // Ensure zone_meta exists even on older district overlays so ANY zone boundary can be auto-filled & tuned!
                        let mut cfg = self.scene.districts[d_idx]
                            .zone_meta
                            .as_ref()
                            .map(ZoneFillConfig::from_district_meta)
                            .unwrap_or_else(|| self.zone_fill_cfg.clone());
                        let mut regen = false;

                        egui::ComboBox::from_label("Zone Type")
                            .selected_text(cfg.plot_type.label())
                            .show_ui(ui, |ui| {
                                for &pt in PlotType::ALL {
                                    if pt == PlotType::Auto {
                                        continue;
                                    }
                                    if ui.selectable_label(cfg.plot_type == pt, pt.label()).clicked() {
                                        cfg.plot_type = pt;
                                        let (mn, mx) = pt.default_size_range_scale();
                                        cfg.min_scale = mn;
                                        cfg.max_scale = mx;
                                        regen = true;
                                    }
                                }
                            });
                        egui::ComboBox::from_label("Layout")
                            .selected_text(cfg.layout.label())
                            .show_ui(ui, |ui| {
                                for &ly in PlotLayout::ALL {
                                    if ly == PlotLayout::MatchOsm {
                                        continue;
                                    }
                                    if ui.selectable_label(cfg.layout == ly, ly.label()).clicked() {
                                        cfg.layout = ly;
                                        regen = true;
                                    }
                                }
                            });

                        let mut min_w_m = ((4.0 * cfg.min_scale).round() * 3.0).clamp(6.0, 27.0);
                        let mut max_w_m = ((4.0 * cfg.max_scale).round() * 3.0).clamp(min_w_m, 30.0);
                        ui.label(
                            RichText::new(format!("Building Width Range ({:.0}m .. {:.0}m)", min_w_m, max_w_m))
                                .strong()
                                .size(10.0),
                        );
                        let r_min = ui.add(egui::Slider::new(&mut min_w_m, 6.0..=27.0).step_by(3.0).suffix(" m").text("Min Width"));
                        if r_min.changed() {
                            cfg.min_scale = min_w_m / 12.0;
                            if cfg.max_scale < cfg.min_scale {
                                cfg.max_scale = cfg.min_scale;
                            }
                        }
                        if r_min.drag_stopped() || (r_min.changed() && !r_min.dragged()) {
                            regen = true;
                        }
                        let r_max = ui.add(egui::Slider::new(&mut max_w_m, 6.0..=30.0).step_by(3.0).suffix(" m").text("Max Width"));
                        if r_max.changed() {
                            cfg.max_scale = max_w_m / 12.0;
                            if cfg.min_scale > cfg.max_scale {
                                cfg.min_scale = cfg.max_scale;
                            }
                        }
                        if r_max.drag_stopped() || (r_max.changed() && !r_max.dragged()) {
                            regen = true;
                        }

                        let mut use_sb = cfg.setback_m.is_some();
                        if ui.checkbox(&mut use_sb, "Custom Inset / Setback (m)").changed() {
                            cfg.setback_m = if use_sb { Some(3.0) } else { None };
                            regen = true;
                        }
                        if let Some(sb) = &mut cfg.setback_m {
                            let r_sb = ui.add(egui::Slider::new(sb, 0.0..=16.0).text("Inset (m)"));
                            if r_sb.drag_stopped() || (r_sb.changed() && !r_sb.dragged()) {
                                regen = true;
                            }
                        }

                        let r_den = ui.add(egui::Slider::new(&mut cfg.density, 0.25..=1.0).text("Density"));
                        if r_den.drag_stopped() || (r_den.changed() && !r_den.dragged()) {
                            regen = true;
                        }
                        let mut tc = cfg.target_count as i32;
                        let r_tc = ui.add(egui::Slider::new(&mut tc, 0..=36).text("Target (0=Auto)"));
                        if r_tc.changed() {
                            cfg.target_count = tc.max(0) as usize;
                        }
                        if r_tc.drag_stopped() || (r_tc.changed() && !r_tc.dragged()) {
                            regen = true;
                        }
                        if ui.checkbox(&mut cfg.carve_yards, "Bounded Carpark & Sub-Lot Yards").changed() {
                            regen = true;
                        }
                        if ui.checkbox(&mut cfg.inner_walls, "Inner Walls Between Buildings").changed() {
                            regen = true;
                        }

                        // Persist live slider values onto district metadata even while mid-drag
                        if let Some(m) = self.scene.districts[d_idx].zone_meta.as_mut() {
                            m.zone_type = cfg.plot_type.to_id().to_string();
                            m.layout = cfg.layout.to_id().to_string();
                            m.min_scale = cfg.min_scale;
                            m.max_scale = cfg.max_scale;
                            m.density = cfg.density;
                            m.setback_m = cfg.setback_m;
                            m.target_count = cfg.target_count;
                            m.carve_yards = cfg.carve_yards;
                            m.inner_walls = cfg.inner_walls;
                            m.seed = cfg.seed;
                        } else if regen {
                            self.scene.districts[d_idx].zone_meta =
                                Some(cfg.to_district_meta(Vec::new(), Vec::new(), Vec::new()));
                        }

                        ui.horizontal(|ui| {
                            if ui
                                .add(
                                    egui::Button::new(
                                        RichText::new("↻ Regen Zone")
                                            .strong()
                                            .color(Color32::from_rgb(18, 22, 28)),
                                    )
                                    .fill(Color32::from_rgb(245, 194, 78)),
                                )
                                .on_hover_text("Rebuild this zone against current roads & boundary (keeps seed)")
                                .clicked()
                            {
                                if self.scene.districts[d_idx].zone_meta.is_none() {
                                    self.scene.districts[d_idx].zone_meta =
                                        Some(cfg.to_district_meta(Vec::new(), Vec::new(), Vec::new()));
                                }
                                regen = true;
                            }
                            if ui.button("🎲 Re-Roll").on_hover_text("Advance this zone's seed & generate a fresh layout").clicked() {
                                cfg.seed = cfg.seed.wrapping_add(1);
                                if let Some(m) = self.scene.districts[d_idx].zone_meta.as_mut() {
                                    m.seed = cfg.seed;
                                } else {
                                    self.scene.districts[d_idx].zone_meta =
                                        Some(cfg.to_district_meta(Vec::new(), Vec::new(), Vec::new()));
                                }
                                regen = true;
                            }
                            if ui.button("⬠ Snap").on_hover_text("Snap zone boundary cleanly to roads & regenerate").clicked() {
                                let raw: Vec<[f32; 2]> = self.scene.districts[d_idx]
                                    .points
                                    .iter()
                                    .map(|p| [p.x, p.z])
                                    .collect();
                                let (clean, _) = snap_and_simplify_zone_polygon(&raw, &self.solved, 8.5);
                                if clean.len() >= 3 {
                                    self.scene.districts[d_idx].points = clean
                                        .into_iter()
                                        .map(|q| crate::model::Pt2 {
                                            x: (q[0] * 10.0).round() / 10.0,
                                            z: (q[1] * 10.0).round() / 10.0,
                                        })
                                        .collect();
                                    regen = true;
                                }
                            }
                        });
                        if ui.button("🗑 Delete Zone & Contents").clicked() {
                            delete_district_zone(&mut self.scene, d_idx);
                            self.selection = None;
                            dirty = true;
                            commit_note = Some(("Delete Zone Boundary", "⌫"));
                        } else if regen {
                            let zr = regenerate_district_zone(&mut self.scene, d_idx);
                            self.status_msg = format!(
                                "Updated {} · {} bldgs, {} lots, {} paths/alleys, {} boundary walls",
                                cfg.plot_type.label(),
                                zr.buildings_added,
                                zr.yards_added,
                                zr.paths_added,
                                zr.walls_added
                            );
                            dirty = true;
                            commit_note = Some(("Update Zone Parameters", "🏙"));
                        }
                    }
                }
                Some(Selection::Stroke { uid }) => {
                    let mut trigger_regen_road = false;
                    if let Some(st) = self.scene.strokes.iter_mut().find(|x| x.uid == uid) {
                        ui.label(RichText::new(if st.closed { "NON-RECTANGULAR ZONE" } else { "ROAD / PATH CURVE" }).strong());
                        ui.label(
                            RichText::new(
                                "Drag ■ anchor or ○ cyan handle (Alt=break) · Alt+Drag ■ = pull handles · Dbl-Click ■ = smooth/corner · Drag curve = bend · Click + = insert · Shift+Click ■ = delete.",
                            )
                            .weak()
                            .size(9.5),
                        );
                        ui.horizontal(|ui| {
                            if st.nodes.is_none() {
                                if ui
                                    .add(
                                        egui::Button::new(
                                            RichText::new("✒ Edit Bezier Handles")
                                                .strong()
                                                .color(Color32::from_rgb(12, 22, 34)),
                                        )
                                        .fill(Color32::from_rgb(84, 218, 255)),
                                    )
                                    .on_hover_text("Convert polyline into Illustrator-style cubic Bezier anchors & handles (preserves exact shape!)")
                                    .clicked()
                                {
                                    if let Some(pts) = st.points.take() {
                                        st.kind = "bezier".into();
                                        st.nodes = Some(poly_pts_to_bezier_nodes(&pts, st.closed, false));
                                        dirty = true;
                                        commit_note = Some(("Enable Bezier Handles", "✒"));
                                    }
                                }
                            } else {
                                if ui.button("〰 Smooth All").on_hover_text("Recompute smooth Catmull-Rom tangent handles on all anchors").clicked() {
                                    if let Some(nodes) = &st.nodes {
                                        let pts: Vec<_> = nodes.iter().map(|n| crate::model::Pt2 { x: n.x, z: n.z }).collect();
                                        st.nodes = Some(poly_pts_to_bezier_nodes(&pts, st.closed, true));
                                        dirty = true;
                                        commit_note = Some(("Smooth All Curve Handles", "〰"));
                                    }
                                }
                                if ui.button("Sharp Corners").on_hover_text("Retract all Bezier handles to sharp straight corners").clicked() {
                                    if let Some(nodes) = &mut st.nodes {
                                        for nd in nodes.iter_mut() {
                                            nd.in_h = None;
                                            nd.out_h = None;
                                        }
                                        dirty = true;
                                        commit_note = Some(("Retract Curve Handles", "◿"));
                                    }
                                }
                            }
                            if !st.closed {
                                if ui
                                    .button("↳ Continue End")
                                    .on_hover_text("Continue drawing this road/path spline from its endpoint (or pick Pen tool & click/drag either endpoint!)")
                                    .clicked()
                                {
                                    let st_clone = st.clone();
                                    self.active_ground_type = st_clone.ground_type.clone();
                                    self.pen_closed = false;
                                    self.tool = Tool::Pen;
                                    if self.canvas2d.start_continue_stroke(&st_clone, true) {
                                        self.status_msg = format!(
                                            "↳ Continuing {} from endpoint · Click to extend · Dbl-Click / Enter to finish",
                                            ground_spec(&st_clone.ground_type).label
                                        );
                                    }
                                }
                            }
                        });
                        let regen_lbl = if st.closed { "↻ Regen Lot & Props" } else { "↻ Regen Road & Joins" };
                        let regen_tip = if st.closed {
                            "Re-pack carpark stalls, wheel-stops, cars & yard props for this lot"
                        } else {
                            "Re-smooth this road curve, rebuild junctions/kerbs/drains & re-sync bordering zones"
                        };
                        if ui
                            .add(
                                egui::Button::new(
                                    RichText::new(regen_lbl)
                                        .strong()
                                        .color(Color32::from_rgb(18, 22, 28)),
                                )
                                .fill(Color32::from_rgb(245, 194, 78)),
                            )
                            .on_hover_text(regen_tip)
                            .clicked()
                        {
                            trigger_regen_road = true;
                        }
                        ui.add_space(3.0);
                        egui::ComboBox::from_label("Ground").selected_text(&st.ground_type).show_ui(ui, |ui| {
                            for gs in all_ground_specs() {
                                if ui.selectable_label(st.ground_type == gs.id, gs.label).clicked() {
                                    st.ground_type = gs.id.to_string();
                                    dirty = true;
                                    commit_note = Some(("Change Zone Ground", "✒"));
                                }
                            }
                        });
                        if !st.closed {
                            let def_w = ground_spec(&st.ground_type).width;
                            let mut sw = st.width.unwrap_or(def_w);
                            if ui.add(egui::Slider::new(&mut sw, 2.5..=15.0).text("Width (m)")).changed() {
                                st.width = Some((sw * 10.0).round() / 10.0);
                                dirty = true;
                            }
                            if ui.button("〰 Smooth Into Clean Curve").clicked() {
                                let sampled = crate::road_solver::sample_stroke(st, 1.5);
                                let nodes = smooth_freehand_to_bezier(&sampled, self.curve_smooth, false);
                                if nodes.len() >= 2 {
                                    st.kind = "bezier".into();
                                    st.points = None;
                                    st.nodes = Some(nodes);
                                    dirty = true;
                                    commit_note = Some(("Smooth Road Curve", "〰"));
                                }
                            }
                        } else if ui.button("⬠ Snap to Roads & Simplify").clicked() {
                            let sampled = crate::road_solver::sample_stroke(st, 1.8);
                            let (clean, _) = snap_and_simplify_zone_polygon(&sampled, &self.solved, 8.5);
                            if clean.len() >= 3 {
                                st.kind = "poly".into();
                                st.nodes = None;
                                st.points = Some(
                                    clean
                                        .into_iter()
                                        .map(|q| crate::model::Pt2 {
                                            x: (q[0] * 10.0).round() / 10.0,
                                            z: (q[1] * 10.0).round() / 10.0,
                                        })
                                        .collect(),
                                );
                                dirty = true;
                                commit_note = Some(("Snap & Simplify Zone", "⬠"));
                            }
                        }
                        let is_open_road = !st.closed;
                        if ui.button("🗑 Delete Zone / Road").clicked() {
                            self.scene.strokes.retain(|x| x.uid != uid);
                            self.selection = None;
                            dirty = true;
                            commit_note = Some(("Delete Stroke", "⌫"));
                        } else if is_open_road && ui.button("🔗 Combine Joined Roads").clicked() {
                            let (new_uid, welded) =
                                weld_connected_road_strokes(&mut self.scene.strokes, &uid, self.curve_smooth);
                            if welded > 0 {
                                self.selection = Some(Selection::Stroke { uid: new_uid });
                                dirty = true;
                                commit_note = Some(("Combine Joined Roads", "🔗"));
                                self.status_msg = format!("Combined {} joined road segments into 1 smooth curve!", welded + 1);
                            } else {
                                self.status_msg = "No adjacent endpoint-connected road of same type found.".into();
                            }
                        }
                    }
                    if trigger_regen_road {
                        self.regen_single_road(&uid);
                    }
                }
                Some(Selection::Prop { uid }) => {
                    if let Some(pr) = self.scene.props.iter_mut().find(|x| x.uid == uid) {
                        ui.label(RichText::new(&pr.title).strong());
                        ui.horizontal(|ui| {
                            ui.label("X");
                            if ui.add(egui::DragValue::new(&mut pr.x).speed(0.08).suffix("m")).changed() {
                                dirty = true;
                            }
                            ui.label("Y");
                            if ui.add(egui::DragValue::new(&mut pr.y).speed(0.05).range(-6.0..=32.0).suffix("m")).changed() {
                                dirty = true;
                            }
                            ui.label("Z");
                            if ui.add(egui::DragValue::new(&mut pr.z).speed(0.08).suffix("m")).changed() {
                                dirty = true;
                            }
                        });
                        let mut deg = pr.angle.to_degrees();
                        if ui.add(egui::Slider::new(&mut deg, -180.0..=180.0).text("Yaw°")).changed() {
                            pr.angle = deg.to_radians();
                            dirty = true;
                        }
                        if ui.add(egui::Slider::new(&mut pr.scale, 0.3..=3.0).text("Scale")).changed() {
                            dirty = true;
                        }
                        let mut del_prop = false;
                        ui.horizontal(|ui| {
                            if ui.button("Ground Y=0").clicked() {
                                pr.y = 0.0;
                                dirty = true;
                                commit_note = Some(("Ground Prop", "⬇"));
                            }
                            if ui.button("🗑 Delete").clicked() {
                                del_prop = true;
                            }
                        });
                        if del_prop {
                            self.scene.props.retain(|x| x.uid != uid);
                            self.selection = None;
                            dirty = true;
                            commit_note = Some(("Delete Prop", "⌫"));
                        }
                    }
                }
                Some(Selection::TerrainNode { uid }) => {
                    if let Some(tn) = self.scene.terrain_nodes.iter_mut().find(|x| x.uid == uid) {
                        ui.label(RichText::new(format!("TERRAIN · {}", tn.kind.to_uppercase())).strong());
                        if ui.add(egui::Slider::new(&mut tn.height, -8.0..=14.0).text("Height m")).changed() {
                            dirty = true;
                        }
                        if ui.add(egui::Slider::new(&mut tn.radius, 4.0..=45.0).text("Radius m")).changed() {
                            dirty = true;
                        }
                        if ui.button("🗑 Delete Terrain Node").clicked() {
                            self.scene.terrain_nodes.retain(|x| x.uid != uid);
                            self.selection = None;
                            dirty = true;
                            commit_note = Some(("Delete Terrain Node", "⌫"));
                        }
                    }
                }
                _ => {
                    ui.label(RichText::new("Click any Building, Car, Tree, Prop, Wall, or Zone in 2D or 3D to select & move.").weak().size(10.5));
                    ui.add_space(5.0);
                    let n_furn: usize = self.solved.buildings.iter().map(|b| b.interior_props.iter().filter(|p| !p.is_loot).count()).sum();
                    let n_t1: usize = self.solved.buildings.iter().map(|b| b.interior_props.iter().filter(|p| p.is_loot && p.loot_tier == 1).count()).sum();
                    let n_t2: usize = self.solved.buildings.iter().map(|b| b.interior_props.iter().filter(|p| p.is_loot && p.loot_tier == 2).count()).sum();
                    let n_t3: usize = self.solved.buildings.iter().map(|b| b.interior_props.iter().filter(|p| p.is_loot && p.loot_tier == 3).count()).sum();
                    let n_ext_loot = self.scene.props.iter().filter(|p| p.source == "container").count();
                    let n_yard_props = self.solved.urban.auto_props.iter().filter(|p| p.kind.starts_with("yard_")).count();
                    let n_spawns = self.scene.markers.iter().filter(|m| m.kind == "player_spawn").count();
                    let n_ext = self.scene.markers.iter().filter(|m| m.kind == "extract").count();
                    let n_mil = self.scene.markers.iter().filter(|m| m.kind == "militia_zone").count();
                    let n_hor = self.scene.markers.iter().filter(|m| m.kind == "horror_zone").count();

                    ui.label(RichText::new("TACTICAL & SCALE SUMMARY (5'6\"–6'0\" = 1.75m)").strong().size(10.5).color(Color32::from_rgb(56, 232, 158)));
                    ui.label(format!("• {} buildings · {} interior fixtures", self.solved.buildings.len(), n_furn));
                    ui.label(format!("• {} loot spots (T1:{} · T2:{} · T3:{} · Ext:{})", n_t1 + n_t2 + n_t3 + n_ext_loot, n_t1, n_t2, n_t3, n_ext_loot));
                    ui.label(format!("• {} spawns · {} extracts · {} militia · {} horrors", n_spawns, n_ext, n_mil, n_hor));
                    ui.label(format!("• {} storage yard props · {} carpark bays", n_yard_props, self.solved.urban.wheel_stops.len()));
                    ui.label(format!(
                        "• {} streetlights · {} poles · {} cables -> {} terminals",
                        self.solved.urban.street_lamps.len(),
                        self.solved.urban.telegraph_poles.len(),
                        self.solved.urban.overhead_wires.len(),
                        self.solved.urban.wall_terminals.len()
                    ));
                    ui.label(format!("• {} boundaries · Elev {:.1}..{:.1}m", self.solved.urban.auto_walls.len() + self.scene.walls.len(), self.solved.terrain.min_elev, self.solved.terrain.max_elev));

                    if !self.solved.raider_routes.is_empty() {
                        ui.add_space(5.0);
                        ui.label(RichText::new("AI RAIDER PATHING").strong().size(10.5).color(Color32::from_rgb(84, 212, 255)));
                        for rt in &self.solved.raider_routes {
                            let c = Color32::from_rgb(rt.color[0], rt.color[1], rt.color[2]);
                            ui.label(
                                RichText::new(format!(
                                    "• {} ({:.0}m · {} mil · >{:.0}m hor)",
                                    rt.name, rt.total_dist_m, rt.militia_contacts, rt.min_horror_dist_m
                                ))
                                .size(10.0)
                                .color(c),
                            );
                        }
                    }
                    ui.add_space(5.0);
                    ui.label(
                        RichText::new(format!("REGENERATE WORLD (SEED #{})", self.scene.seed))
                            .strong()
                            .size(10.5)
                            .color(Color32::from_rgb(245, 194, 78)),
                    );
                    let mut qa_regen: Option<&'static str> = None;
                    ui.horizontal(|ui| {
                        if ui
                            .add(
                                egui::Button::new(RichText::new("↻ Regen All").strong().color(Color32::from_rgb(18, 22, 28)))
                                    .fill(Color32::from_rgb(245, 194, 78)),
                            )
                            .clicked()
                        {
                            qa_regen = Some("all");
                        }
                        if ui.button("🎲 Re-Roll All").clicked() {
                            qa_regen = Some("reroll_all");
                        }
                    });
                    ui.horizontal(|ui| {
                        if ui.button("🏢 Zones").on_hover_text("Regenerate all auto-fill zones").clicked() {
                            qa_regen = Some("zones");
                        }
                        if ui.button("📐 Roads").on_hover_text("Re-smooth all road curves, junctions, bridges & drains").clicked() {
                            qa_regen = Some("roads");
                        }
                        if ui.button("🌲 Props").on_hover_text("Re-roll street cars, woodland, cover & lot props").clicked() {
                            qa_regen = Some("props");
                        }
                    });
                    match qa_regen {
                        Some("all") => self.regen_all(false),
                        Some("reroll_all") => self.regen_all(true),
                        Some("zones") => self.regen_all_zones(false),
                        Some("roads") => self.regen_all_roads(),
                        Some("props") => self.regen_urban_props(),
                        _ => {}
                    }
                    ui.add_space(4.0);
                    if ui.button("↻ Contour-Snap All Buildings").clicked() {
                        let bldgs = self.solved.buildings.clone();
                        for b in &bldgs {
                            if b.structure.is_some() {
                                continue;
                            }
                            let snap = contour_snap_to_road(b, &self.solved.road_network);
                            self.scene.transforms.insert(b.base_id.clone(), snap);
                        }
                        dirty = true;
                        commit_note = Some(("Contour-Snap All Buildings", "↻"));
                    }
                }
            }

            if dirty {
                if let Some((lbl, ic)) = commit_note {
                    self.history.commit(&self.scene, lbl, ic);
                }
                self.rebuild_all();
            }

            let trace_tools_visible = self.show_trace_tools
                || self.draft_plot_mode
                || self.ref_trace.data.is_some()
                || self.osm_map.is_some();

            ui.separator();
            if !trace_tools_visible {
                if ui
                    .button("📐 Open Trace & OSM Packer Tools")
                    .on_hover_text("Show Source Trace Overlay & OpenStreetMap vector packer controls")
                    .clicked()
                {
                    self.show_trace_tools = true;
                }
            } else {
            egui::CollapsingHeader::new(RichText::new("📐 SOURCE TRACE OVERLAY").strong().size(10.5))
                .default_open(self.ref_trace.data.is_some())
                .show(ui, |ui| {
                    ui.label(RichText::new(&self.ref_trace.label).weak().size(10.0));
                    ui.horizontal(|ui| {
                        ui.checkbox(&mut self.ref_trace.visible_2d, "2D View");
                        ui.checkbox(&mut self.ref_trace.visible_3d, "3D Ground");
                    });
                    let prev_mode = self.ref_trace.mode;
                    egui::ComboBox::from_id_salt("ref_trace_mode")
                        .selected_text(self.ref_trace.mode.label())
                        .width(185.0)
                        .show_ui(ui, |ui| {
                            ui.selectable_value(&mut self.ref_trace.mode, RefTraceMode::EdgeTrace, RefTraceMode::EdgeTrace.label());
                            ui.selectable_value(&mut self.ref_trace.mode, RefTraceMode::Underlay, RefTraceMode::Underlay.label());
                            ui.selectable_value(&mut self.ref_trace.mode, RefTraceMode::Overlay, RefTraceMode::Overlay.label());
                            ui.selectable_value(&mut self.ref_trace.mode, RefTraceMode::UnderlayAndTrace, RefTraceMode::UnderlayAndTrace.label());
                        });
                    if self.ref_trace.mode != prev_mode {
                        let want_photo = matches!(self.ref_trace.mode, RefTraceMode::Underlay | RefTraceMode::Overlay);
                        if want_photo != self.ref_trace.gpu_upload_photo {
                            self.ref_trace.gpu_upload_photo = want_photo;
                            self.ref_trace.gpu_dirty = true;
                        }
                    }
                    let mut ref_changed = false;
                    ui.add(egui::Slider::new(&mut self.ref_trace.opacity_2d, 0.05..=1.0).text("2D Opacity"));
                    ui.add(egui::Slider::new(&mut self.ref_trace.opacity_3d, 0.05..=1.0).text("3D Opacity"));
                    ref_changed |= ui.add(egui::Slider::new(&mut self.ref_trace.width_m, 80.0..=850.0).text("1:1 Real W (m)")).changed();
                    ref_changed |= ui.add(egui::Slider::new(&mut self.ref_trace.cx, -320.0..=320.0).text("Slide X (m)")).changed();
                    ref_changed |= ui.add(egui::Slider::new(&mut self.ref_trace.cz, -320.0..=320.0).text("Slide Z (m)")).changed();
                    ref_changed |= ui.add(egui::Slider::new(&mut self.ref_trace.rot_deg, -180.0..=180.0).text("Rot°")).changed();
                    if ref_changed && (self.draft_plot_mode || self.trace_preview.is_some()) && self.auto_live_trace {
                        self.custom_guide_roads = None;
                        self.pending_retrace = true;
                    }
                    ui.horizontal(|ui| {
                        if ui.button("📂 Load Image…").clicked() {
                            if let Some(p) = pick_image_file_macos() {
                                if self.scene.cells.is_empty() && self.scene.strokes.is_empty() {
                                    self.start_new_map_from_trace(std::path::Path::new(&p));
                                } else {
                                    match self.ref_trace.load_custom_image(std::path::Path::new(&p)) {
                                        Ok(()) => self.status_msg = format!("Loaded reference: {}", self.ref_trace.label),
                                        Err(e) => self.status_msg = format!("Ref load error: {}", e),
                                    }
                                }
                            }
                        }
                        if ui.button("📋 Paste Ref").clicked() {
                            if self.scene.cells.is_empty() && self.scene.strokes.is_empty() {
                                self.start_new_map_from_clipboard();
                            } else {
                                match grab_clipboard_image_macos() {
                                    Ok(p) => match self.ref_trace.load_custom_image(std::path::Path::new(&p)) {
                                        Ok(()) => {
                                            self.ref_trace.label = "Clipboard Trace".into();
                                            self.status_msg = "Loaded clipboard image as reference trace!".into();
                                        }
                                        Err(e) => self.status_msg = format!("Ref load error: {}", e),
                                    },
                                    Err(e) => self.status_msg = e,
                                }
                            }
                        }
                        if ui.button("↺ Reset").clicked() {
                            self.ref_trace.reset_calibration(&self.active_map);
                        }
                    });
                });

            ui.separator();
            egui::CollapsingHeader::new(RichText::new("🌍 OSM & TRACE PACKER").strong().size(10.5))
                .default_open(false)
                .show(ui, |ui| {
                    ui.label(
                        RichText::new("Roads are splines with width · Plots fill between splines · Building Scale sets how many buildings pack per plot")
                            .weak()
                            .size(10.0),
                    );
                    ui.add_space(4.0);
                    ui.label(RichText::new("🌍 OPENSTREETMAP (EXACT 1:1 VECTORS)").strong().size(10.0).color(Color32::from_rgb(84, 212, 255)));
                    ui.horizontal(|ui| {
                        let r_in = ui.add(
                            egui::TextEdit::singleline(&mut self.osm_query)
                                .desired_width(155.0)
                                .hint_text("52.0933, 1.3145 or URL"),
                        );
                        if ui.add_enabled(!self.osm_fetching, egui::Button::new("Fetch")).clicked()
                            || (r_in.lost_focus() && ui.input(|i| i.key_pressed(egui::Key::Enter)))
                        {
                            self.start_fetch_osm_query();
                        }
                    });
                    if let Some(osm) = &mut self.osm_map {
                        ui.label(
                            RichText::new(format!(
                                "{} · {:.4}, {:.4} · {} roads · {} bldgs",
                                osm.label, osm.origin_lat, osm.origin_lon, osm.roads.len(), osm.buildings.len()
                            ))
                            .weak()
                            .size(9.5),
                        );
                        let mut osm_moved = false;
                        ui.checkbox(&mut osm.visible_underlay, "Show Real OSM Underlay");
                        osm_moved |= ui.add(egui::Slider::new(&mut osm.cx, -240.0..=240.0).text("Slide X (m)")).changed();
                        osm_moved |= ui.add(egui::Slider::new(&mut osm.cz, -240.0..=240.0).text("Slide Z (m)")).changed();
                        osm_moved |= ui.add(egui::Slider::new(&mut osm.rot_deg, -180.0..=180.0).text("Rot°")).changed();
                        if osm_moved && self.auto_live_trace {
                            self.custom_guide_roads = None;
                            self.pending_retrace = true;
                        }
                    }
                    ui.add_space(4.0);
                    ui.label(RichText::new("1. LEVEL BOUNDARY & GUIDE MAP").strong().size(10.0));
                    let mut pack_changed = false;
                    let mut roads_need_retrace = false;
                    ui.horizontal_wrapped(|ui| {
                        if ui.button("150×140m").clicked() {
                            self.vec_opts.level_w = 150.0;
                            self.vec_opts.level_h = 140.0;
                            self.show_level_frame = true;
                            roads_need_retrace = true;
                        }
                        if ui.button("195×175m").clicked() {
                            self.vec_opts.level_w = 195.0;
                            self.vec_opts.level_h = 175.0;
                            self.show_level_frame = true;
                            roads_need_retrace = true;
                        }
                        if ui.button("260×210m").clicked() {
                            self.vec_opts.level_w = 260.0;
                            self.vec_opts.level_h = 210.0;
                            self.show_level_frame = true;
                            roads_need_retrace = true;
                        }
                    });
                    roads_need_retrace |= ui.add(egui::Slider::new(&mut self.vec_opts.level_w, 90.0..=360.0).text("Level W (m)")).changed();
                    roads_need_retrace |= ui.add(egui::Slider::new(&mut self.vec_opts.level_h, 90.0..=300.0).text("Level H (m)")).changed();
                    ui.horizontal_wrapped(|ui| {
                        let s_lbl = if self.slide_ref_active { "✋ Sliding Map" } else { "✋ Slide Map" };
                        if ui.toggle_value(&mut self.slide_ref_active, s_lbl).changed() && self.slide_ref_active {
                            self.edit_splines_active = false;
                            self.show_level_frame = true;
                            self.ruler_active = false;
                        }
                        let e_lbl = if self.edit_splines_active { "✏ Editing Splines" } else { "✏ Edit Splines" };
                        if ui.toggle_value(&mut self.edit_splines_active, e_lbl).changed() && self.edit_splines_active {
                            self.slide_ref_active = false;
                            self.show_level_frame = true;
                            self.ruler_active = false;
                            if self.trace_preview.is_none() {
                                self.update_live_trace_guides();
                            }
                        }
                        ui.checkbox(&mut self.show_level_frame, "Frame");
                    });
                    if self.edit_splines_active {
                        ui.label(
                            RichText::new("Drag white dots · Click green midpoints to bend · Shift+Click to delete · Click+Enter to draw new road")
                                .weak()
                                .size(9.5),
                        );
                        ui.horizontal(|ui| {
                            ui.label("New Width:");
                            ui.selectable_value(&mut self.draft_spline_width, crate::streets::MAIN, "6.2m Main");
                            ui.selectable_value(&mut self.draft_spline_width, crate::streets::STREET, "5.2m Street");
                            ui.selectable_value(&mut self.draft_spline_width, crate::streets::LANE, "3.2m Alley");
                        });
                    }
                    // 2-Point 1:1 Scale Ruler
                    ui.horizontal(|ui| {
                        let r_lbl = if self.ruler_active { "📏 Click 2 Points…" } else { "📏 Project 1:1 Scale" };
                        if ui.toggle_value(&mut self.ruler_active, r_lbl).changed() && self.ruler_active {
                            self.ruler_pts.clear();
                            self.slide_ref_active = false;
                            self.edit_splines_active = false;
                        }
                        if self.ruler_pts.len() >= 2 {
                            let cur_d = (self.ruler_pts[1][0] - self.ruler_pts[0][0])
                                .hypot(self.ruler_pts[1][1] - self.ruler_pts[0][1])
                                .max(0.5);
                            ui.add(egui::DragValue::new(&mut self.ruler_target_m).range(10.0..=600.0).suffix("m"));
                            if ui.button("Apply").clicked() {
                                let factor = (self.ruler_target_m / cur_d).clamp(0.15, 6.0);
                                self.ref_trace.width_m = (self.ref_trace.width_m * factor).clamp(80.0, 850.0);
                                self.ruler_active = false;
                                self.ruler_pts.clear();
                                roads_need_retrace = true;
                                self.status_msg = format!("Projected 1:1 source width -> {:.1} m", self.ref_trace.width_m);
                            }
                        }
                    });

                    ui.add_space(5.0);
                    ui.horizontal(|ui| {
                        ui.label(RichText::new("2. PLOT PACKING (LIVE)").strong().size(10.0));
                        ui.checkbox(&mut self.auto_live_trace, "Live");
                    });
                    pack_changed |= ui
                        .add(egui::Slider::new(&mut self.vec_opts.building_scale, 0.5..=2.0).text("Building Scale"))
                        .on_hover_text("Controls building size & how many buildings pack into each plot (0.5x = dense small terraces, 1.8x = big commercial blocks)")
                        .changed();
                    pack_changed |= ui
                        .add(egui::Slider::new(&mut self.vec_opts.plot_fill, 0.2..=1.0).text("Plot Fill"))
                        .on_hover_text("How tightly plots pack with buildings vs open courtyards")
                        .changed();
                    pack_changed |= ui
                        .add(egui::Slider::new(&mut self.vec_opts.guide_influence, 0.0..=1.0).text("Map Guide"))
                        .on_hover_text("How closely building & courtyard placement follows the source map underlay")
                        .changed();
                    roads_need_retrace |= ui
                        .add(egui::Slider::new(&mut self.vec_opts.road_width_scale, 0.6..=1.6).text("Road Width"))
                        .changed();
                    roads_need_retrace |= ui
                        .add(egui::Slider::new(&mut self.vec_opts.leeway_m, 1.5..=9.0).text("Spline Smooth"))
                        .changed();
                    ui.horizontal_wrapped(|ui| {
                        roads_need_retrace |= ui.checkbox(&mut self.vec_opts.extract_roads, "Roads").changed();
                        roads_need_retrace |= ui.checkbox(&mut self.vec_opts.include_minor_roads, "Alleys").changed();
                        roads_need_retrace |= ui.checkbox(&mut self.vec_opts.include_footpaths, "Footpaths").changed();
                        pack_changed |= ui.checkbox(&mut self.vec_opts.extract_buildings, "Bldgs").changed();
                        pack_changed |= ui.checkbox(&mut self.vec_opts.extract_courtyards, "Courtyards").changed();
                        pack_changed |= ui.checkbox(&mut self.vec_opts.extract_parks, "Parks").changed();
                        roads_need_retrace |= ui.checkbox(&mut self.vec_opts.extract_water, "Water").changed();
                    });
                    if roads_need_retrace {
                        self.custom_guide_roads = None;
                        pack_changed = true;
                    }
                    if pack_changed && self.auto_live_trace && (self.osm_map.is_some() || self.ref_trace.data.is_some() || self.custom_guide_roads.is_some()) {
                        self.draft_plot_mode = true;
                        self.show_level_frame = true;
                        self.pending_retrace = true;
                    }
                    ui.add_space(4.0);
                    ui.horizontal_wrapped(|ui| {
                        if ui.button("↺ Re-Trace Roads").clicked() {
                            self.custom_guide_roads = None;
                            self.update_live_trace_guides();
                        }
                        if ui.button("🗑 Clear Roads").clicked() {
                            self.custom_guide_roads = Some(Vec::new());
                            self.edit_splines_active = true;
                            self.slide_ref_active = false;
                            self.update_live_trace_guides();
                        }
                        if ui.button("📐 Commit → 2D Plot").clicked() {
                            self.commit_guides_to_2d_plot();
                        }
                    });
                    if self.trace_preview.is_none() {
                        ui.horizontal(|ui| {
                            if ui.button("🧱 Enlarge Plots").clicked() {
                                let (b, a) = simplify_and_enlarge_scene_plots(&mut self.scene, true);
                                self.history.commit(&self.scene, "Simplify & Enlarge Plots", "🧱");
                                self.rebuild_all();
                                self.status_msg = format!("Simplified & enlarged building plots: {} → {} cells", b, a);
                            }
                            if ui.button("✨ Simplify Roads").clicked() {
                                let (b, a) = simplify_scene_strokes(&mut self.scene, self.vec_opts.leeway_m);
                                self.history.commit(&self.scene, "Simplify Map Roads", "✨");
                                self.rebuild_all();
                                self.status_msg = format!("Simplified map strokes: {} → {} vertices", b, a);
                            }
                        });
                    }
                    if self.draft_plot_mode {
                        ui.add_space(4.0);
                        if ui
                            .add(
                                egui::Button::new(
                                    RichText::new("🚀 Stage 2 · Approve & Populate 3D")
                                        .strong()
                                        .color(Color32::from_rgb(12, 20, 26)),
                                )
                                .fill(Color32::from_rgb(56, 232, 158)),
                            )
                            .clicked()
                        {
                            self.approve_plot_and_populate_3d();
                        }
                    }
                });
            }

            if self.show_history {
                ui.separator();
                ui.label(RichText::new("CHAIN OF COMMAND HISTORY").strong().size(11.0));
                let mut jump_to = None;
                egui::ScrollArea::vertical().max_height(240.0).show(ui, |ui| {
                    for (idx, e) in self.history.entries.iter().enumerate() {
                        let cur = idx == self.history.cursor;
                        if ui.selectable_label(cur, format!("{:02} {} {}", e.id, e.icon, e.label)).clicked() {
                            jump_to = Some(idx);
                        }
                    }
                });
                if let Some(j) = jump_to {
                    if let Some(s) = self.history.jump(j) {
                        self.scene = s;
                        self.rebuild_all();
                    }
                }
            }
            });
        });

        // ================= CENTRAL WORKSPACE (SPLIT 2D CAD + LIVE 3D METAL FLYOVER) =================
        egui::CentralPanel::default().frame(egui::Frame::NONE).show(ctx, |ui| {
            let full = ui.available_rect_before_wrap();
            let show_2d = self.layout != LayoutMode::Only3D;
            let show_3d = self.layout != LayoutMode::Only2D;

            let (rect_2d, rect_3d) = if show_2d && show_3d {
                let mid = full.center().x;
                (
                    egui::Rect::from_min_max(full.min, egui::Pos2::new(mid - 1.0, full.max.y)),
                    egui::Rect::from_min_max(egui::Pos2::new(mid + 1.0, full.min.y), full.max),
                )
            } else if show_2d {
                (full, egui::Rect::NOTHING)
            } else {
                (egui::Rect::NOTHING, full)
            };

            if show_2d {
                self.ref_trace.ensure_egui_textures(ctx);
                if self.need_initial_fit {
                    if self.scene.cells.is_empty() && self.scene.strokes.is_empty() && (self.osm_map.is_some() || self.ref_trace.data.is_some()) {
                        self.canvas2d.fit_to_bounds(self.vec_opts.level_w * 0.65, self.vec_opts.level_h * 0.65, rect_2d);
                    } else {
                        self.canvas2d.fit_to_scene(&self.scene, &self.solved, rect_2d);
                    }
                    self.need_initial_fit = false;
                }
                let mut ui2d = ui.new_child(egui::UiBuilder::new().max_rect(rect_2d));
                self.last_2d_rect = Some(rect_2d);
                let stamp = self
                    .stamp_asset
                    .as_ref()
                    .map(|(s, a, t, b)| (s.as_str(), a.as_str(), t.as_str(), *b));
                let c_res = self.canvas2d.ui(
                    &mut ui2d,
                    Canvas2DParams {
                        scene: &mut self.scene,
                        solved: &self.solved,
                        selection: &mut self.selection,
                        tool: self.tool,
                        active_building_type: &self.active_building_type,
                        active_room_type: &self.active_room_type,
                        active_wall_type: &self.active_wall_type,
                        active_ground_type: &self.active_ground_type,
                        pen_closed: self.pen_closed,
                        build_paint_mode: self.build_paint_mode,
                        build_brush_size: self.build_brush_size,
                        zone_paint_mode: self.zone_paint_mode,
                        zone_fill_cfg: &mut self.zone_fill_cfg,
                        curve_smooth: self.curve_smooth,
                        road_width_override: self.road_width_override,
                        road_auto_snap: self.road_auto_snap,
                        stamp_asset: stamp,
                        show_pathways: self.show_pathways,
                        show_districts: self.show_districts,
                        show_contours: self.show_contours,
                        show_raiders: self.show_raiders,
                        show_loot: self.show_loot,
                        terrain_mode: &self.terrain_mode,
                        terrain_radius: self.terrain_radius,
                        terrain_height: self.terrain_height,
                        ref_trace: &mut self.ref_trace,
                        osm_map: self.osm_map.as_mut(),
                        trace_preview: self.trace_preview.as_mut(),
                        selected_plot_id: self.selected_plot_id,
                        slide_ref_active: self.slide_ref_active,
                        edit_splines_active: self.edit_splines_active,
                        draft_spline_width: self.draft_spline_width,
                        show_level_frame: self.draft_plot_mode || self.show_level_frame || self.slide_ref_active || self.edit_splines_active,
                        level_w: self.vec_opts.level_w,
                        level_h: self.vec_opts.level_h,
                        ruler_active: self.ruler_active,
                        ruler_pts: &mut self.ruler_pts,
                        cam3d: &mut self.cam3d,
                        demo_active: self.demo.active,
                    },
                );
                if let Some((lbl, ic)) = c_res.commit_label {
                    self.history.commit(&self.scene, &lbl, &ic);
                }
                if let Some(hint) = c_res.status_hint {
                    self.status_msg = hint;
                }
                if let Some(pid) = c_res.clicked_plot_id {
                    self.selected_plot_id = Some(pid);
                }
                if c_res.guide_roads_edited {
                    if let Some(tp) = &self.trace_preview {
                        self.custom_guide_roads = Some(tp.roads.clone());
                    }
                    self.pending_retrace = true;
                }
                if c_res.ref_moved && (self.draft_plot_mode || self.trace_preview.is_some()) && self.auto_live_trace {
                    self.custom_guide_roads = None;
                    self.pending_retrace = true;
                }
                if c_res.changed {
                    self.rebuild_all();
                }
                if self.show_world_check {
                    if let Some(check) = &self.world_check {
                        let painter = ui.painter_at(rect_2d);
                        let orange = Color32::from_rgb(255, 129, 68);
                        for issue in &check.issues {
                            let [x,z] = issue.position;
                            let p = self.canvas2d.w2s(rect_2d,x,z);
                            painter.circle_stroke(p, 10., egui::Stroke::new(3.0f32, Color32::BLACK));
                            painter.circle_stroke(p, 10., egui::Stroke::new(1.7f32, orange));
                            painter.circle_filled(p, 2., orange);
                        }
                    }
                }
            }

            if show_3d {
                self.last_3d_rect = rect_3d;
                let mut ui3d = ui.new_child(egui::UiBuilder::new().max_rect(rect_3d));
                let (vp_rect, vp_resp) = ui3d.allocate_exact_size(rect_3d.size(), egui::Sense::click_and_drag());

                // 1. Submit Metal 3D scene first so 3D Gizmo overlays paint crisply on top!
                let aspect = (vp_rect.width() / vp_rect.height().max(1.0)).max(0.1);
                let trace_params = self.ref_trace.gpu_params();
                let pending_trace_img = if self.ref_trace.gpu_dirty {
                    self.ref_trace.gpu_dirty = false;
                    self.ref_trace.data.clone().map(|d| (d, trace_params.use_photo))
                } else {
                    None
                };
                let cb = Viewport3DCallback {
                    camera: self.cam3d,
                    aspect,
                    cut_y: self.cut_y,
                    show_roofs: self.show_roofs,
                    show_markers: self.show_markers,
                    lighting: self.lighting,
                    time: self.start_time.elapsed().as_secs_f32(),
                    target_format: self.target_format,
                    pending_mesh: self.pending_mesh.take(),
                    trace_params,
                    pending_trace_img,
                };
                ui3d.painter().add(egui_wgpu::Callback::new_paint_callback(vp_rect, cb));

                let hide_hud = self.shot_hide_hud_frames > 0;
                if self.shot_hide_hud_frames > 0 {
                    self.shot_hide_hud_frames -= 1;
                }

                // 2. Interactive 3D Object Selection + RGB Move/Rotate/Vertex Gizmo Overlay!
                let mut consumed_3d = false;
                if !hide_hud {
                    // 2A. Always-Visible Top-Right 3D Camera Telemetry HUD (coords + yaw/pitch + ground look-at + 1-click Copy!)
                    {
                        let yaw_deg = self.cam3d.yaw.to_degrees().rem_euclid(360.0);
                        let pitch_deg = self.cam3d.pitch.to_degrees();
                        let fwd = self.cam3d.forward();
                        let look_str = if fwd.y < -0.05 {
                            let t = (self.cam3d.y / -fwd.y).min(240.0);
                            format!(" · AT ({:.1}, {:.1})", self.cam3d.x + fwd.x * t, self.cam3d.z + fwd.z * t)
                        } else {
                            String::new()
                        };
                        let hud_txt = format!(
                            "CAM ({:.1}, {:.1}, {:.1}) · YAW {:.1}° PITCH {:.1}°{}",
                            self.cam3d.x, self.cam3d.y, self.cam3d.z, yaw_deg, pitch_deg, look_str
                        );
                        let hud_w = (hud_txt.len() as f32 * 6.5 + 46.0).clamp(290.0, (vp_rect.width() - 16.0).max(290.0));
                        let hud_rect = egui::Rect::from_min_size(
                            egui::pos2(vp_rect.right() - hud_w - 8.0, vp_rect.top() + 8.0),
                            egui::vec2(hud_w, 24.0),
                        );
                        ui3d.painter().rect_filled(
                            hud_rect,
                            4.0,
                            Color32::from_rgba_unmultiplied(10, 16, 24, 222),
                        );
                        ui3d.painter().rect_stroke(
                            hud_rect,
                            4.0,
                            egui::Stroke::new(1.0_f32, Color32::from_rgba_unmultiplied(84, 218, 255, 130)),
                            egui::StrokeKind::Inside,
                        );
                        let mut hud_ui = ui3d.new_child(egui::UiBuilder::new().max_rect(hud_rect.shrink2(egui::vec2(6.0, 2.0))));
                        hud_ui.horizontal_centered(|ui| {
                            ui.label(
                                RichText::new(&hud_txt)
                                    .monospace()
                                    .size(10.5)
                                    .color(Color32::from_rgb(200, 238, 255)),
                            );
                            if ui
                                .small_button("📋")
                                .on_hover_text("Copy camera coordinates & angles to clipboard")
                                .clicked()
                            {
                                ui.ctx().copy_text(hud_txt.clone());
                                self.status_msg = format!("Copied camera pose: {}", hud_txt);
                            }
                        });
                    }

                    let stamp = self
                        .stamp_asset
                        .as_ref()
                        .map(|(s, a, t, b)| (s.as_str(), a.as_str(), t.as_str(), *b));
                    let g_res = self.gizmo3d.interact_and_paint(
                        &ui3d,
                        vp_rect,
                        &vp_resp,
                        &self.cam3d,
                        &mut self.scene,
                        &self.solved,
                        &mut self.selection,
                        self.tool,
                        stamp,
                        self.show_markers,
                        self.show_contours,
                    );
                    consumed_3d = g_res.consumed_pointer;
                    if let Some((lbl, ic)) = g_res.commit_label {
                        self.history.commit(&self.scene, &lbl, &ic);
                    }
                    if let Some(hint) = g_res.status_hint {
                        self.status_msg = hint;
                    }
                    if g_res.changed {
                        self.rebuild_all();
                    }

                    // 3. Compact top-left floating 3D Gizmo mode strip when an object is selected
                    if self.selection.is_some() {
                        let bar_rect = egui::Rect::from_min_size(
                            vp_rect.min + egui::vec2(8.0, 8.0),
                            egui::vec2(396.0, 28.0),
                        );
                        ui3d.painter().rect_filled(
                            bar_rect,
                            5.0,
                            Color32::from_rgba_unmultiplied(12, 18, 26, 220),
                        );
                        let mut bar_ui = ui3d.new_child(egui::UiBuilder::new().max_rect(bar_rect.shrink(3.0)));
                        bar_ui.horizontal(|ui| {
                            ui.selectable_value(&mut self.gizmo3d.mode, GizmoMode::All, "All");
                            ui.selectable_value(&mut self.gizmo3d.mode, GizmoMode::Move, "↔ Move");
                            ui.selectable_value(&mut self.gizmo3d.mode, GizmoMode::Rotate, "↻ Rot");
                            ui.selectable_value(&mut self.gizmo3d.mode, GizmoMode::Scale, "Scale")
                                .on_hover_text("Scale Props in 3D (Shift snaps to 0.1×)");
                            ui.separator();
                            let sp_lbl = if self.gizmo3d.local_space { "Local" } else { "World" };
                            if ui
                                .selectable_label(self.gizmo3d.local_space, sp_lbl)
                                .on_hover_text("Toggle Local vs World gizmo axes (L)")
                                .clicked()
                            {
                                self.gizmo3d.local_space = !self.gizmo3d.local_space;
                            }
                            if ui
                                .small_button("⌖ Frame")
                                .on_hover_text("Frame selection in 2D & 3D (F)")
                                .clicked()
                            {
                                self.frame_selection();
                            }
                        });
                    }
                }

                // 4. 3D Camera flight/orbit (yields primary-drag whenever hovering or dragging a gizmo handle!)
                let allow_orbit = !consumed_3d
                    && !self.gizmo3d.is_dragging()
                    && !self.gizmo3d.is_hovering_handle();
                if !self.demo.active {
                    self.update_3d_camera(&ui3d, &vp_resp, dt, allow_orbit);
                }
            } else {
                self.last_3d_rect = egui::Rect::NOTHING;
            }
        });

        // Built-in live `--demo-blank` choreography (drives real tools, Bezier splines, auto-zones & 3D gizmos!)
        if self.demo.active {
            let need_rb = self.demo.tick(
                dt,
                &mut DemoTickCtx {
                    scene: &mut self.scene,
                    solved: &self.solved,
                    selection: &mut self.selection,
                    tool: &mut self.tool,
                    layout: &mut self.layout,
                    active_ground_type: &mut self.active_ground_type,
                    pen_closed: &mut self.pen_closed,
                    zone_paint_mode: &mut self.zone_paint_mode,
                    zone_fill_cfg: &mut self.zone_fill_cfg,
                    show_contours: &mut self.show_contours,
                    show_districts: &mut self.show_districts,
                    show_pathways: &mut self.show_pathways,
                    show_roofs: &mut self.show_roofs,
                    lighting: &mut self.lighting,
                    canvas2d: &mut self.canvas2d,
                    cam3d: &mut self.cam3d,
                    status_msg: &mut self.status_msg,
                },
            );
            if need_rb {
                self.rebuild_all();
            }
            let r2d = if matches!(self.layout, LayoutMode::Only3D) { None } else { self.last_2d_rect };
            self.demo.paint_overlay(ctx, &self.canvas2d, r2d);
        }

        self.show_checks(ctx);

        // Request continuous smooth 60/120Hz repaint for water animation & silky WASD flyover!
        ctx.request_repaint();
    }
}

impl Drop for StudioApp {
    fn drop(&mut self) {
        self.stop_game();
    }
}

/// Self-contained zero-dependency RFC 2083 lossless RGB PNG writer (uses stored deflate blocks + IEEE CRC32 + Adler32).
pub(crate) fn write_png_rgb(path: &std::path::Path, w: u32, h: u32, rgb: &[u8]) -> std::io::Result<()> {
    let row_bytes = (w as usize) * 3;
    let mut raw = Vec::with_capacity((row_bytes + 1) * (h as usize));
    for y in 0..(h as usize) {
        raw.push(0); // PNG filter: None
        let start = y * row_bytes;
        raw.extend_from_slice(&rgb[start..start + row_bytes]);
    }

    // Standard zlib stream (CMF=0x78, FLG=0x01) with uncompressed stored DEFLATE blocks + Adler32
    let mut zdata = Vec::with_capacity(raw.len() + (raw.len() / 65535 + 1) * 5 + 6);
    zdata.push(0x78);
    zdata.push(0x01);
    let mut s1: u32 = 1;
    let mut s2: u32 = 0;
    for &b in &raw {
        s1 = (s1 + b as u32) % 65521;
        s2 = (s2 + s1) % 65521;
    }
    let mut pos = 0usize;
    while pos < raw.len() {
        let len = (raw.len() - pos).min(65535);
        let is_last = pos + len >= raw.len();
        zdata.push(if is_last { 0x01 } else { 0x00 });
        let l16 = len as u16;
        zdata.extend_from_slice(&l16.to_le_bytes());
        zdata.extend_from_slice(&(!l16).to_le_bytes());
        zdata.extend_from_slice(&raw[pos..pos + len]);
        pos += len;
    }
    zdata.extend_from_slice(&((s2 << 16) | s1).to_be_bytes());

    let mut out = Vec::with_capacity(zdata.len() + 64);
    out.extend_from_slice(&[137, 80, 78, 71, 13, 10, 26, 10]);
    let push_chunk = |buf: &mut Vec<u8>, ctype: &[u8; 4], data: &[u8]| {
        buf.extend_from_slice(&(data.len() as u32).to_be_bytes());
        let start = buf.len();
        buf.extend_from_slice(ctype);
        buf.extend_from_slice(data);
        let mut crc = !0u32;
        for &b in &buf[start..] {
            crc ^= b as u32;
            for _ in 0..8 {
                crc = if (crc & 1) != 0 {
                    (crc >> 1) ^ 0xEDB8_8320
                } else {
                    crc >> 1
                };
            }
        }
        buf.extend_from_slice(&(!crc).to_be_bytes());
    };

    let mut ihdr = [0u8; 13];
    ihdr[0..4].copy_from_slice(&w.to_be_bytes());
    ihdr[4..8].copy_from_slice(&h.to_be_bytes());
    ihdr[8] = 8; // bit depth
    ihdr[9] = 2; // RGB
    push_chunk(&mut out, b"IHDR", &ihdr);
    push_chunk(&mut out, b"IDAT", &zdata);
    push_chunk(&mut out, b"IEND", &[]);
    fs::write(path, out)
}
