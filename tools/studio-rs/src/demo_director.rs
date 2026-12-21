use crate::canvas_2d::{
    poly_pts_to_bezier_nodes, Canvas2D, DragOp, FreehandTarget, ZonePaintMode,
};
use crate::model::{LayoutMode, PlacedProp, Pt2, Scene, Selection, Stroke, TerrainNode, Tool};
use crate::renderer_3d::FlyCamera;
use crate::trace_vectorizer::{populate_painted_zone, PlotLayout, PlotType, ZoneFillConfig};
use crate::wfc_solver::SolvedScene;
use eframe::egui::{self, Color32, FontId, Pos2, Rect, Stroke as EStroke, Vec2};
use std::path::Path;
use std::time::Instant;

pub const DEMO_GO_FLAG: &str = "/tmp/studio_demo_go.flag";
pub const DEMO_DONE_FLAG: &str = "/tmp/studio_demo_done.flag";
const TOTAL_DEMO_SECS: f32 = 52.0;

pub struct DemoDirector {
    pub active: bool,
    pub started: bool,
    pub finished: bool,
    pub use_wall_clock: bool,
    pub start_instant: Option<Instant>,
    pub t: f32,
    pub step_done: [bool; 16],
    pub cursor_w: Option<[f32; 2]>,
    pub click_pulse: f32,
    pub banner_step: &'static str,
    pub banner_title: &'static str,
    pub banner_sub: &'static str,
    pub last_flex_rebuild: f32,
    pub hero_prop_uid: Option<String>,
    /// Saved original node[1] position & handles of `demo_rd_east` so Step 4 Bezier flex is exact & reversible.
    pub flex_orig: Option<([f32; 2], [f32; 2], [f32; 2])>,
}

impl Default for DemoDirector {
    fn default() -> Self {
        Self {
            active: false,
            started: false,
            finished: false,
            use_wall_clock: true,
            start_instant: None,
            t: 0.0,
            step_done: [false; 16],
            cursor_w: None,
            click_pulse: 0.0,
            banner_step: "STEP 1 / 7",
            banner_title: "New Blank District",
            banner_sub: "1:1 human scale (5'6\"-6'0\") · Live 2D CAD + Apple Metal 3D",
            last_flex_rebuild: -1.0,
            hero_prop_uid: None,
            flex_orig: None,
        }
    }
}

pub struct DemoTickCtx<'a> {
    pub scene: &'a mut Scene,
    pub solved: &'a SolvedScene,
    pub selection: &'a mut Option<Selection>,
    pub tool: &'a mut Tool,
    pub layout: &'a mut LayoutMode,
    pub active_ground_type: &'a mut String,
    pub pen_closed: &'a mut bool,
    pub zone_paint_mode: &'a mut ZonePaintMode,
    pub zone_fill_cfg: &'a mut ZoneFillConfig,
    pub show_contours: &'a mut bool,
    pub show_districts: &'a mut bool,
    pub show_pathways: &'a mut bool,
    pub show_roofs: &'a mut bool,
    pub lighting: &'a mut u32,
    pub canvas2d: &'a mut Canvas2D,
    pub cam3d: &'a mut FlyCamera,
    pub status_msg: &'a mut String,
}

fn lerp(a: f32, b: f32, t: f32) -> f32 {
    a + (b - a) * t.clamp(0.0, 1.0)
}

fn smoothstep(t: f32) -> f32 {
    let x = t.clamp(0.0, 1.0);
    x * x * (3.0 - 2.0 * x)
}

fn pts_to_pt2(pts: &[[f32; 2]]) -> Vec<Pt2> {
    pts.iter().map(|p| Pt2 { x: p[0], z: p[1] }).collect()
}

fn sample_poly_progress(pts: &[[f32; 2]], frac: f32) -> Vec<[f32; 2]> {
    if pts.len() < 2 {
        return pts.to_vec();
    }
    let f = frac.clamp(0.0, 1.0);
    let mut dists = vec![0.0f32; pts.len()];
    for i in 1..pts.len() {
        dists[i] = dists[i - 1] + (pts[i][0] - pts[i - 1][0]).hypot(pts[i][1] - pts[i - 1][1]);
    }
    let total = *dists.last().unwrap_or(&0.0);
    if total < 1e-4 {
        return pts.to_vec();
    }
    let target = total * f;
    let mut out = vec![pts[0]];
    let n_samples = ((target / 2.4).ceil() as usize).clamp(1, 64);
    for s in 1..=n_samples {
        let d = target * (s as f32 / n_samples as f32);
        let mut idx = 0usize;
        while idx + 2 < pts.len() && dists[idx + 1] < d {
            idx += 1;
        }
        let seg = (dists[idx + 1] - dists[idx]).max(1e-5);
        let u = ((d - dists[idx]) / seg).clamp(0.0, 1.0);
        out.push([
            pts[idx][0] + (pts[idx + 1][0] - pts[idx][0]) * u,
            pts[idx][1] + (pts[idx + 1][1] - pts[idx][1]) * u,
        ]);
    }
    out
}

fn aim_camera(cam: &mut FlyCamera, pos: [f32; 3], target: [f32; 3], alpha: f32) {
    let a = alpha.clamp(0.0, 1.0);
    cam.x = lerp(cam.x, pos[0], a);
    cam.y = lerp(cam.y, pos[1], a);
    cam.z = lerp(cam.z, pos[2], a);
    let dx = target[0] - cam.x;
    let dy = target[1] - cam.y;
    let dz = target[2] - cam.z;
    let horiz = dx.hypot(dz).max(1e-4);
    let desired_yaw = dx.atan2(dz);
    let desired_pitch = dy.atan2(horiz).clamp(-1.42, 1.2);
    let mut dyaw = desired_yaw - cam.yaw;
    while dyaw > std::f32::consts::PI {
        dyaw -= std::f32::consts::TAU;
    }
    while dyaw < -std::f32::consts::PI {
        dyaw += std::f32::consts::TAU;
    }
    cam.yaw += dyaw * a;
    cam.pitch = lerp(cam.pitch, desired_pitch, a);
}

impl DemoDirector {
    pub fn new_blank_demo() -> Self {
        let _ = std::fs::remove_file(DEMO_DONE_FLAG);
        Self {
            active: true,
            ..Default::default()
        }
    }

    /// Advances the real-time demo choreography. Returns `true` if `rebuild_all()` should run this frame.
    pub fn tick(&mut self, dt: f32, c: &mut DemoTickCtx<'_>) -> bool {
        if !self.active {
            return false;
        }
        // Hold cleanly on Frame 0 (empty Blank District in FULL 2D CAD mode!) until OBS recording trigger flag appears!
        if !self.started {
            *c.layout = LayoutMode::Only2D;
            *c.lighting = 0; // Crisp Daylight while sculpting & drawing
            *c.show_contours = true;
            *c.show_districts = true;
            *c.show_pathways = true;
            *c.show_roofs = true;
            c.canvas2d.pan_x = 0.0;
            c.canvas2d.pan_z = 0.0;
            c.canvas2d.zoom = 3.55;
            aim_camera(c.cam3d, [24.0, 38.0, 34.0], [64.0, 3.0, -4.0], 1.0);
            if Path::new(DEMO_GO_FLAG).exists() {
                self.started = true;
                self.start_instant = Some(Instant::now());
                self.t = 0.0;
            }
            return false;
        }

        let prev_t = self.t;
        if self.use_wall_clock {
            let t0 = *self.start_instant.get_or_insert_with(Instant::now);
            self.t = t0.elapsed().as_secs_f32();
        } else {
            self.t += dt.clamp(0.001, 0.05);
        }
        let dt_c = (self.t - prev_t).clamp(0.001, 0.12);
        self.click_pulse = (self.click_pulse - dt_c * 2.2).max(0.0);
        let t = self.t;
        let mut need_rebuild = false;

        // True 1:1 Dead Current Raid District layout (~210m x 150m inside the 240x180m guide frame!)
        // Canal sweeps in a sculptural S-bend from NNE to SSW, crossed cleanly by the main boulevard bridge at (0, -2).
        const CANAL_PTS: &[[f32; 2]] = &[
            [13.0, -82.0],
            [14.0, -40.0],
            [0.0, -2.0],
            [-14.0, 36.0],
            [-12.0, 82.0],
        ];
        // Main curved High Street arterial sweeping SW -> bridge (0,-2) -> curved East High Street
        const RD_MAIN: &[[f32; 2]] = &[
            [-104.0, 14.0],
            [-40.0, 3.0],
            [0.0, -2.0],
            [38.0, -4.0],
            [104.0, 8.0],
        ];
        // East Boulevard: sweeps north-south with a bold scenic curve along the Commercial Arcade (node[1] flexed in Step 4!)
        const RD_EAST: &[[f32; 2]] = &[
            [26.0, -76.0],
            [40.0, -36.0],
            [38.0, -4.0],
            [44.0, 30.0],
            [34.0, 76.0],
        ];
        // West Foundry Avenue: organic sweeping curve on the industrial/ridge side
        const RD_WEST: &[[f32; 2]] = &[
            [-30.0, -76.0],
            [-42.0, -34.0],
            [-40.0, 3.0],
            [-32.0, 36.0],
            [-40.0, 76.0],
        ];

        // 4 generous ~58m x 56m real-scale urban blocks (fits 5-10 buildings each cleanly!)
        const ZONE_COMM: &[[f32; 2]] = &[
            [44.0, -64.0],
            [100.0, -62.0],
            [100.0, -2.0],
            [44.0, -10.0],
            [44.0, -64.0],
        ];
        const ZONE_RES: &[[f32; 2]] = &[
            [46.0, 6.0],
            [100.0, 14.0],
            [100.0, 66.0],
            [46.0, 66.0],
            [46.0, 6.0],
        ];
        const ZONE_IND: &[[f32; 2]] = &[
            [-100.0, 20.0],
            [-42.0, 10.0],
            [-40.0, 66.0],
            [-100.0, 66.0],
            [-100.0, 20.0],
        ];
        const ZONE_NW_RES: &[[f32; 2]] = &[
            [-98.0, -62.0],
            [-46.0, -62.0],
            [-46.0, -4.0],
            [-98.0, 6.0],
            [-98.0, -62.0],
        ];

        // =====================================================================
        // STEP 1 (0.0 .. 2.0s): Fresh Blank District (Full 2D CAD Mode!)
        // =====================================================================
        if t < 2.0 {
            *c.layout = LayoutMode::Only2D;
            c.canvas2d.zoom = 3.55;
            self.banner_step = "STEP 1 / 7";
            self.banner_title = "New Blank District · Full 2D CAD Mode";
            self.banner_sub = "Starting from a clean 1:1 grid (5'6\"-6'0\" human scale) — blueprint first, 3D reveal next";
            let u = smoothstep((t - 0.8) / 1.2);
            self.cursor_w = Some([lerp(-18.0, -66.0, u), lerp(12.0, -34.0, u)]);

        // =====================================================================
        // STEP 2A (2.0 .. 4.5s): Sculpt 3D Terrain Hills & Plateaus (Full 2D!)
        // =====================================================================
        } else if t < 4.5 {
            *c.layout = LayoutMode::Only2D;
            self.banner_step = "STEP 2 / 7";
            self.banner_title = "Sculpt 3D Terrain";
            self.banner_sub = "Stamping NW Ridge (+3.8m) & East Civic Plateau (+2.4m) with live elevation contours";
            *c.tool = Tool::Terrain;
            *c.show_contours = true;
            if t < 3.25 {
                self.cursor_w = Some([-66.0, -34.0]);
                if !self.step_done[0] && t >= 2.35 {
                    self.step_done[0] = true;
                    self.click_pulse = 1.0;
                    c.scene.terrain_nodes.push(TerrainNode {
                        uid: "demo_hill_nw".into(),
                        kind: "hill".into(),
                        x: -66.0,
                        z: -34.0,
                        radius: 42.0,
                        height: 3.8,
                    });
                    *c.status_msg = "Raised NW Ridge Hill (+3.8m)".into();
                    need_rebuild = true;
                }
            } else {
                let u = smoothstep((t - 3.25) / 0.65);
                self.cursor_w = Some([lerp(-66.0, 68.0, u), lerp(-34.0, 4.0, u)]);
                if !self.step_done[1] && t >= 3.95 {
                    self.step_done[1] = true;
                    self.click_pulse = 1.0;
                    c.scene.terrain_nodes.push(TerrainNode {
                        uid: "demo_plat_e".into(),
                        kind: "plateau".into(),
                        x: 68.0,
                        z: 4.0,
                        radius: 46.0,
                        height: 2.4,
                    });
                    *c.status_msg = "Flattened East Civic Plateau (+2.4m)".into();
                    need_rebuild = true;
                }
            }

        // =====================================================================
        // STEP 2B (4.5 .. 7.8s): Carve Sculptural S-Bend Coastal Canal (Full 2D!)
        // =====================================================================
        } else if t < 7.8 {
            *c.layout = LayoutMode::Only2D;
            self.banner_step = "STEP 2 / 7";
            self.banner_title = "Carve S-Bend Coastal Canal";
            self.banner_sub = "Freehand smooth spline auto-builds stone canal retaining embankments & water";
            *c.tool = Tool::Pen;
            *c.active_ground_type = "water_canal".into();
            *c.pen_closed = false;
            if t < 6.8 {
                let frac = smoothstep((t - 4.6) / 2.1);
                let raw = sample_poly_progress(CANAL_PTS, frac.max(0.02));
                if let Some(&tip) = raw.last() {
                    self.cursor_w = Some(tip);
                    c.canvas2d.pointer_world = tip;
                }
                c.canvas2d.drag = Some(DragOp::FreehandCurve {
                    raw_pts: raw,
                    target: FreehandTarget::Pen,
                    start_snap: None,
                    end_snap: None,
                    continue_target: None,
                });
            } else if !self.step_done[2] {
                self.step_done[2] = true;
                self.click_pulse = 1.0;
                c.canvas2d.drag = None;
                c.scene.strokes.push(Stroke {
                    uid: "demo_canal".into(),
                    kind: "bezier".into(),
                    closed: false,
                    ground_type: "water_canal".into(),
                    width: Some(10.5),
                    points: None,
                    nodes: Some(poly_pts_to_bezier_nodes(&pts_to_pt2(CANAL_PTS), false, true)),
                    no_auto_wfc: false,
                });
                *c.status_msg = "Carved S-bend Coastal Canal with granite quay embankments".into();
                need_rebuild = true;
            }

        // =====================================================================
        // STEP 3 (7.8 .. 16.5s): Paint Curved Roads, Bridge & Junctions (Full 2D!)
        // =====================================================================
        } else if t < 16.5 {
            *c.layout = LayoutMode::Only2D;
            self.banner_step = "STEP 3 / 7";
            self.banner_title = "Paint Curved Roads, Bridge & Junctions";
            self.banner_sub = "Circular-arc kerbs, zebra crossings, storm drains & canal bridge auto-solved live";
            *c.tool = Tool::Pen;
            *c.active_ground_type = "road_tarmac".into();
            *c.pen_closed = false;

            if t < 10.4 {
                let frac = smoothstep((t - 8.0) / 2.2);
                let raw = sample_poly_progress(RD_MAIN, frac.max(0.02));
                if let Some(&tip) = raw.last() {
                    self.cursor_w = Some(tip);
                    c.canvas2d.pointer_world = tip;
                }
                c.canvas2d.drag = Some(DragOp::FreehandCurve {
                    raw_pts: raw,
                    target: FreehandTarget::Pen,
                    start_snap: None,
                    end_snap: None,
                    continue_target: None,
                });
            } else if !self.step_done[3] {
                self.step_done[3] = true;
                self.click_pulse = 1.0;
                c.canvas2d.drag = None;
                c.scene.strokes.push(Stroke {
                    uid: "demo_rd_main".into(),
                    kind: "bezier".into(),
                    closed: false,
                    ground_type: "road_tarmac".into(),
                    width: Some(8.4),
                    points: None,
                    nodes: Some(poly_pts_to_bezier_nodes(&pts_to_pt2(RD_MAIN), false, true)),
                    no_auto_wfc: false,
                });
                *c.status_msg = "Built curved Main Boulevard & 3D concrete canal bridge!".into();
                need_rebuild = true;
            } else if t >= 10.9 && t < 13.2 {
                let frac = smoothstep((t - 10.9) / 2.1);
                let raw = sample_poly_progress(RD_EAST, frac.max(0.02));
                if let Some(&tip) = raw.last() {
                    self.cursor_w = Some(tip);
                    c.canvas2d.pointer_world = tip;
                }
                c.canvas2d.drag = Some(DragOp::FreehandCurve {
                    raw_pts: raw,
                    target: FreehandTarget::Pen,
                    start_snap: None,
                    end_snap: None,
                    continue_target: None,
                });
            } else if t >= 13.2 && !self.step_done[4] {
                self.step_done[4] = true;
                self.click_pulse = 1.0;
                c.canvas2d.drag = None;
                c.scene.strokes.push(Stroke {
                    uid: "demo_rd_east".into(),
                    kind: "bezier".into(),
                    closed: false,
                    ground_type: "road_tarmac".into(),
                    width: Some(7.8),
                    points: None,
                    nodes: Some(poly_pts_to_bezier_nodes(&pts_to_pt2(RD_EAST), false, true)),
                    no_auto_wfc: false,
                });
                *c.status_msg = "Auto-built curved East Boulevard & circular 4-way junction!".into();
                need_rebuild = true;
            } else if t >= 13.7 && t < 16.0 {
                let frac = smoothstep((t - 13.7) / 2.1);
                let raw = sample_poly_progress(RD_WEST, frac.max(0.02));
                if let Some(&tip) = raw.last() {
                    self.cursor_w = Some(tip);
                    c.canvas2d.pointer_world = tip;
                }
                c.canvas2d.drag = Some(DragOp::FreehandCurve {
                    raw_pts: raw,
                    target: FreehandTarget::Pen,
                    start_snap: None,
                    end_snap: None,
                    continue_target: None,
                });
            } else if t >= 16.0 && !self.step_done[5] {
                self.step_done[5] = true;
                self.click_pulse = 1.0;
                c.canvas2d.drag = None;
                c.scene.strokes.push(Stroke {
                    uid: "demo_rd_west".into(),
                    kind: "bezier".into(),
                    closed: false,
                    ground_type: "road_tarmac".into(),
                    width: Some(7.6),
                    points: None,
                    nodes: Some(poly_pts_to_bezier_nodes(&pts_to_pt2(RD_WEST), false, true)),
                    no_auto_wfc: false,
                });
                *c.status_msg = "Curved road network connected — ready for live Bezier shaping!".into();
                need_rebuild = true;
            }

        // =====================================================================
        // STEP 4 (16.5 .. 21.5s): Illustrator Bezier Spline Editing (Huge Full 2D!)
        // =====================================================================
        } else if t < 21.5 {
            *c.layout = LayoutMode::Only2D;
            self.banner_step = "STEP 4 / 7";
            self.banner_title = "Illustrator-Style Bezier Curve Editing";
            self.banner_sub = "Grab anchors & Bezier tangent handles directly — kerbs, lanes & junctions flex live!";
            *c.tool = Tool::Select;
            *c.selection = Some(Selection::Stroke { uid: "demo_rd_east".into() });
            let phase = ((t - 16.8) / 4.2).clamp(0.0, 1.0);
            let sweep_x = if phase < 0.55 {
                lerp(0.0, -7.5, smoothstep(phase / 0.55))
            } else {
                lerp(-7.5, -1.8, smoothstep((phase - 0.55) / 0.45))
            };
            if let Some(st) = c.scene.strokes.iter_mut().find(|s| s.uid == "demo_rd_east") {
                if let Some(nodes) = &mut st.nodes {
                    if let Some(nd) = nodes.get_mut(1) {
                        if self.flex_orig.is_none() {
                            let ih = nd.in_h.as_ref().map(|p| [p.x, p.z]).unwrap_or([nd.x, nd.z - 8.0]);
                            let oh = nd.out_h.as_ref().map(|p| [p.x, p.z]).unwrap_or([nd.x, nd.z + 8.0]);
                            self.flex_orig = Some(([nd.x, nd.z], ih, oh));
                        }
                        if let Some((orig_p, orig_in, orig_out)) = self.flex_orig {
                            nd.x = orig_p[0] + sweep_x * 0.72;
                            if let Some(ih) = &mut nd.in_h {
                                ih.x = orig_in[0] + sweep_x * 1.15;
                            }
                            if let Some(oh) = &mut nd.out_h {
                                oh.x = orig_out[0] + sweep_x * 0.55;
                                self.cursor_w = Some([oh.x, oh.z]);
                                c.canvas2d.pointer_world = [oh.x, oh.z];
                            }
                        }
                    }
                }
            }
            if t - self.last_flex_rebuild >= 0.06 {
                self.last_flex_rebuild = t;
                need_rebuild = true;
            }

        // =====================================================================
        // STEP 5 (21.5 .. 38.4s): Auto-Fill Zones in 2D -> FLIP TO LIVE 3D REVEAL!
        // =====================================================================
        } else if t < 38.4 {
            self.banner_step = "STEP 5 / 7";
            *c.selection = None;
            *c.tool = Tool::ZoneFill;
            *c.zone_paint_mode = ZonePaintMode::FreehandZone;
            c.zone_fill_cfg.carve_yards = true;
            c.zone_fill_cfg.inner_walls = true;

            if t < 25.5 {
                // 5A: Paint Commercial High Street in Full 2D!
                *c.layout = LayoutMode::Only2D;
                self.banner_title = "Auto-Fill Zone · Commercial High Street";
                self.banner_sub = "Lasso a block in 2D — flush curved shopfronts, yards & carpark crossover auto-solve";
                c.zone_fill_cfg.plot_type = PlotType::Commercial;
                c.zone_fill_cfg.layout = PlotLayout::RoadAdjacent;
                c.zone_fill_cfg.min_scale = 0.78;
                c.zone_fill_cfg.max_scale = 1.15;
                c.zone_fill_cfg.density = 0.92;
                c.zone_fill_cfg.target_count = 0;
                c.zone_fill_cfg.seed = 77;
                if t < 24.1 {
                    let frac = smoothstep((t - 21.7) / 2.3);
                    let raw = sample_poly_progress(ZONE_COMM, frac.max(0.04));
                    if let Some(&tip) = raw.last() {
                        self.cursor_w = Some(tip);
                        c.canvas2d.pointer_world = tip;
                    }
                    c.canvas2d.drag = Some(DragOp::PaintZoneLasso { raw_pts: raw });
                } else if !self.step_done[6] {
                    self.step_done[6] = true;
                    self.click_pulse = 1.0;
                    c.canvas2d.drag = None;
                    let zr = populate_painted_zone(c.scene, c.solved, &ZONE_COMM[..4], c.zone_fill_cfg);
                    if let Some(d) = c.scene.districts.last_mut() {
                        d.code = "D1".into();
                        d.name = "High Street Arcade".into();
                    }
                    *c.status_msg = format!(
                        "Auto-Filled Commercial High St ({} shops, {} yards)",
                        zr.buildings_added, zr.yards_added
                    );
                    need_rebuild = true;
                }
            } else if t < 29.5 {
                // 5B: Paint Residential Terraced Estate in Full 2D!
                *c.layout = LayoutMode::Only2D;
                self.banner_title = "Auto-Fill Zone · Residential Terraced Estate";
                self.banner_sub = "Terraced houses, private gardens, back alleys, gates & communal yard — ready for 3D!";
                c.zone_fill_cfg.plot_type = PlotType::ResidentialTerrace;
                c.zone_fill_cfg.layout = PlotLayout::RoadAdjacent;
                let (mn, mx) = PlotType::ResidentialTerrace.default_size_range_scale();
                c.zone_fill_cfg.min_scale = mn;
                c.zone_fill_cfg.max_scale = mx;
                c.zone_fill_cfg.density = 0.95;
                c.zone_fill_cfg.target_count = 0;
                c.zone_fill_cfg.seed = 88;
                if t < 28.0 {
                    let frac = smoothstep((t - 25.7) / 2.2);
                    let raw = sample_poly_progress(ZONE_RES, frac.max(0.04));
                    if let Some(&tip) = raw.last() {
                        self.cursor_w = Some(tip);
                        c.canvas2d.pointer_world = tip;
                    }
                    c.canvas2d.drag = Some(DragOp::PaintZoneLasso { raw_pts: raw });
                } else if !self.step_done[7] {
                    self.step_done[7] = true;
                    self.click_pulse = 1.0;
                    c.canvas2d.drag = None;
                    let zr = populate_painted_zone(c.scene, c.solved, &ZONE_RES[..4], c.zone_fill_cfg);
                    if let Some(d) = c.scene.districts.last_mut() {
                        d.code = "D2".into();
                        d.name = "Canal Terraces".into();
                    }
                    *c.status_msg = format!(
                        "Auto-Filled Residential Estate ({} houses, {} walls)",
                        zr.buildings_added, zr.walls_added
                    );
                    need_rebuild = true;
                }
                // Pre-position 3D camera so the instant Split-3D reveal opens on a jaw-dropping angle!
                aim_camera(c.cam3d, [8.0, 32.0, 42.0], [64.0, 3.0, -4.0], 1.0);
            } else if t < 34.8 {
                // 5C: BIG FLIP TO LIVE SPLIT 2D/3D + Paint Industrial Foundry Works!
                *c.layout = LayoutMode::Split;
                c.canvas2d.zoom = lerp(c.canvas2d.zoom, 2.05, (dt_c * 7.0).clamp(0.0, 1.0));
                if t < 31.1 {
                    self.banner_title = "Flip to Live Apple Metal 3D View!";
                    self.banner_sub = "Every sculpted ridge, canal bridge, curved shopfront & terraced row rendered live";
                    self.cursor_w = None;
                    aim_camera(c.cam3d, [12.0, 30.0, 48.0], [66.0, 3.0, -2.0], dt_c * 2.5);
                } else {
                    self.banner_title = "Live 2D → 3D · Industrial Foundry Works";
                    self.banner_sub = "Lasso SW block in 2D — watch sawtooth factories, storage yards & crossover erupt in 3D";
                    c.zone_fill_cfg.plot_type = PlotType::Industrial;
                    c.zone_fill_cfg.layout = PlotLayout::DeepInterior;
                    let (mn, mx) = PlotType::Industrial.default_size_range_scale();
                    c.zone_fill_cfg.min_scale = mn;
                    c.zone_fill_cfg.max_scale = mx;
                    c.zone_fill_cfg.density = 0.92;
                    c.zone_fill_cfg.target_count = 0;
                    c.zone_fill_cfg.seed = 99;
                    if t < 33.4 {
                        let frac = smoothstep((t - 31.2) / 2.1);
                        let raw = sample_poly_progress(ZONE_IND, frac.max(0.04));
                        if let Some(&tip) = raw.last() {
                            self.cursor_w = Some(tip);
                            c.canvas2d.pointer_world = tip;
                        }
                        c.canvas2d.drag = Some(DragOp::PaintZoneLasso { raw_pts: raw });
                    } else if !self.step_done[8] {
                        self.step_done[8] = true;
                        self.click_pulse = 1.0;
                        c.canvas2d.drag = None;
                        let zr = populate_painted_zone(c.scene, c.solved, &ZONE_IND[..4], c.zone_fill_cfg);
                        if let Some(d) = c.scene.districts.last_mut() {
                            d.code = "D3".into();
                            d.name = "Foundry Yard".into();
                        }
                        *c.status_msg = format!(
                            "Auto-Filled Industrial Works ({} buildings, {} yards)",
                            zr.buildings_added, zr.yards_added
                        );
                        need_rebuild = true;
                    }
                    aim_camera(c.cam3d, [-16.0, 38.0, 82.0], [-68.0, 2.5, 38.0], dt_c * 2.6);
                }
            } else {
                // 5D: Paint NW Ridge Cottages in Live Split 2D/3D!
                *c.layout = LayoutMode::Split;
                c.canvas2d.zoom = lerp(c.canvas2d.zoom, 2.05, (dt_c * 7.0).clamp(0.0, 1.0));
                self.banner_title = "Live 2D → 3D · Ridge Cottages";
                self.banner_sub = "Semi-detached homes terraced cleanly onto the sculpted +3.8m NW Ridge";
                c.zone_fill_cfg.plot_type = PlotType::ResidentialSemi;
                c.zone_fill_cfg.layout = PlotLayout::SetBack;
                let (mn, mx) = PlotType::ResidentialSemi.default_size_range_scale();
                c.zone_fill_cfg.min_scale = mn;
                c.zone_fill_cfg.max_scale = mx;
                c.zone_fill_cfg.density = 0.92;
                c.zone_fill_cfg.target_count = 0;
                c.zone_fill_cfg.seed = 105;
                if t < 37.0 {
                    let frac = smoothstep((t - 35.0) / 1.9);
                    let raw = sample_poly_progress(ZONE_NW_RES, frac.max(0.04));
                    if let Some(&tip) = raw.last() {
                        self.cursor_w = Some(tip);
                        c.canvas2d.pointer_world = tip;
                    }
                    c.canvas2d.drag = Some(DragOp::PaintZoneLasso { raw_pts: raw });
                } else if !self.step_done[9] {
                    self.step_done[9] = true;
                    self.click_pulse = 1.0;
                    c.canvas2d.drag = None;
                    let zr = populate_painted_zone(c.scene, c.solved, &ZONE_NW_RES[..4], c.zone_fill_cfg);
                    if let Some(d) = c.scene.districts.last_mut() {
                        d.code = "D4".into();
                        d.name = "Ridge Cottages".into();
                    }
                    *c.status_msg = format!(
                        "Auto-Filled Ridge Cottages ({} homes on sculpted terrain)",
                        zr.buildings_added
                    );
                    need_rebuild = true;
                }
                aim_camera(c.cam3d, [-8.0, 38.0, 22.0], [-68.0, 3.5, -28.0], dt_c * 2.5);
            }

        // =====================================================================
        // STEP 6 (38.4 .. 43.2s): 3D Viewport Gizmo Editing + 80s Cyberpunk Dusk!
        // =====================================================================
        } else if t < 43.2 {
            *c.layout = LayoutMode::Split;
            self.banner_step = "STEP 6 / 7";
            self.banner_title = "Direct 3D Editing & 80s Dusk Lighting";
            self.banner_sub = "Click any building, wall, gate, car or prop in 3D to move/rotate with live gizmos";
            self.cursor_w = None;
            *c.tool = Tool::Select;
            *c.lighting = 1; // Atmospheric 80s Cyberpunk Dusk (lit windows & neon signs!)
            if !self.step_done[10] {
                self.step_done[10] = true;
                let uid = "demo_hero_kiosk".to_string();
                c.scene.props.push(PlacedProp {
                    uid: uid.clone(),
                    source: "review".into(),
                    asset_id: "neon-totem-sign".into(),
                    title: "High St Neon Totem".into(),
                    x: 43.42,
                    y: 0.0,
                    z: -14.1,
                    angle: -1.55,
                    scale: 1.0,
                    bounds: [1.6, 4.6, 0.7],
                });
                *c.selection = Some(Selection::Prop { uid: uid.clone() });
                self.hero_prop_uid = Some(uid);
                *c.status_msg = "Selected Neon Totem — live 3D RGB move & yaw rotation gizmo!".into();
                need_rebuild = true;
            }
            let u = smoothstep((t - 38.9) / 4.0);
            if let Some(uid) = &self.hero_prop_uid {
                if let Some(pr) = c.scene.props.iter_mut().find(|p| &p.uid == uid) {
                    // Move down the pavement before rounding the end of
                    // the stone wall. A straight diagonal cuts through it.
                    pr.x = lerp(43.42, 45.2, u * u * u);
                    pr.z = lerp(-14.1, -10.42, u * (2.0 - u));
                    pr.angle = lerp(-1.55, -0.65, u);
                }
            }
            if t - self.last_flex_rebuild >= 0.09 {
                self.last_flex_rebuild = t;
                need_rebuild = true;
            }
            aim_camera(c.cam3d, [24.0, 16.0, 12.0], [50.0, 3.0, -14.0], dt_c * 3.0);

        // =====================================================================
        // STEP 7 (43.2 .. 52.0s): Full-Screen 3D Metal Cinematic Showcase Flyover!
        // =====================================================================
        } else {
            self.banner_step = "STEP 7 / 7";
            self.banner_title = "Blank District → Complete 3D Extraction District";
            self.banner_sub = "Curved roads, S-bend canal bridge, furnished interiors, lamps, cables & yards — built live in 50s";
            *c.selection = None;
            *c.layout = LayoutMode::Only3D;
            *c.lighting = 1;
            let ft = t - 43.2;
            if ft < 4.2 {
                // Low street-level swoop across the S-bend canal bridge down the glowing High Street!
                let u = smoothstep(ft / 4.2);
                let pos = [lerp(-32.0, 30.0, u), lerp(12.0, 10.5, u), lerp(10.0, 5.0, u)];
                let tgt = [lerp(24.0, 72.0, u), 3.0, lerp(-4.0, -18.0, u)];
                aim_camera(c.cam3d, pos, tgt, dt_c * 3.2);
            } else {
                // Grand sweeping orbital hero shot around the finished coastal district
                let u = ((ft - 4.2) / 4.6).clamp(0.0, 1.0);
                let ang = lerp(0.45, 2.35, smoothstep(u));
                let rad = lerp(88.0, 108.0, smoothstep(u));
                let h = lerp(34.0, 52.0, smoothstep(u));
                aim_camera(
                    c.cam3d,
                    [ang.sin() * rad, h, ang.cos() * rad],
                    [4.0, 2.0, 2.0],
                    dt_c * 2.5,
                );
            }
            if t >= TOTAL_DEMO_SECS && !self.finished {
                self.finished = true;
                let _ = std::fs::write(DEMO_DONE_FLAG, "done\n");
            }
        }

        need_rebuild
    }

    /// Paints crisp animated demo cursor over the 2D canvas + sleek lower-third chapter banner.
    pub fn paint_overlay(
        &self,
        ctx: &egui::Context,
        canvas2d: &Canvas2D,
        rect_2d: Option<Rect>,
    ) {
        if !self.active || !self.started {
            return;
        }
        let painter = ctx.layer_painter(egui::LayerId::new(
            egui::Order::Foreground,
            egui::Id::new("demo_director_overlay"),
        ));

        // 1. Crisp animated vector cursor + click ripple on the 2D CAD canvas
        if let (Some(r2d), Some(cw)) = (rect_2d, self.cursor_w) {
            let sp = canvas2d.w2s(r2d, cw[0], cw[1]);
            if r2d.contains(sp) {
                if self.click_pulse > 0.01 {
                    let p = 1.0 - self.click_pulse;
                    let rad = 6.0 + p * 26.0;
                    let alpha = (self.click_pulse * 220.0) as u8;
                    painter.circle_stroke(
                        sp,
                        rad,
                        EStroke::new(2.4_f32, Color32::from_rgba_unmultiplied(66, 245, 195, alpha)),
                    );
                }
                let tip = sp;
                let poly = vec![
                    tip,
                    Pos2::new(tip.x + 15.0, tip.y + 11.0),
                    Pos2::new(tip.x + 8.0, tip.y + 12.0),
                    Pos2::new(tip.x + 11.0, tip.y + 20.0),
                    Pos2::new(tip.x + 7.5, tip.y + 21.5),
                    Pos2::new(tip.x + 4.5, tip.y + 13.5),
                    Pos2::new(tip.x + 0.0, tip.y + 17.5),
                ];
                painter.add(egui::Shape::convex_polygon(
                    vec![poly[0], poly[1], poly[2], poly[6]],
                    Color32::WHITE,
                    EStroke::new(1.4_f32, Color32::from_rgb(12, 16, 24)),
                ));
                painter.add(egui::Shape::convex_polygon(
                    vec![poly[2], poly[3], poly[4], poly[5]],
                    Color32::WHITE,
                    EStroke::new(1.2_f32, Color32::from_rgb(12, 16, 24)),
                ));
            }
        }

        // 2. Sleek lower-third cinema chapter banner + progress bar
        let screen = ctx.screen_rect();
        let bw = 640.0f32.min(screen.width() - 40.0);
        let bh = 48.0f32;
        let rect = Rect::from_center_size(
            Pos2::new(screen.center().x, screen.bottom() - 56.0),
            Vec2::new(bw, bh),
        );
        painter.rect_filled(rect, 8.0, Color32::from_rgba_unmultiplied(10, 15, 24, 228));
        painter.rect_stroke(
            rect,
            8.0,
            EStroke::new(1.4_f32, Color32::from_rgba_unmultiplied(66, 235, 185, 210)),
            egui::StrokeKind::Inside,
        );
        let badge = Rect::from_min_size(Pos2::new(rect.left() + 10.0, rect.top() + 8.0), Vec2::new(78.0, 18.0));
        painter.rect_filled(badge, 4.0, Color32::from_rgb(52, 225, 165));
        painter.text(
            badge.center(),
            egui::Align2::CENTER_CENTER,
            self.banner_step,
            FontId::monospace(10.0),
            Color32::from_rgb(10, 18, 22),
        );
        painter.text(
            Pos2::new(badge.right() + 10.0, badge.center().y),
            egui::Align2::LEFT_CENTER,
            self.banner_title,
            FontId::proportional(14.5),
            Color32::WHITE,
        );
        painter.text(
            Pos2::new(rect.left() + 12.0, rect.bottom() - 12.0),
            egui::Align2::LEFT_CENTER,
            self.banner_sub,
            FontId::proportional(11.0),
            Color32::from_rgb(176, 206, 222),
        );
        let prog = (self.t / TOTAL_DEMO_SECS).clamp(0.0, 1.0);
        let bar = Rect::from_min_max(
            Pos2::new(rect.left() + 4.0, rect.bottom() - 3.5),
            Pos2::new(rect.left() + 4.0 + (rect.width() - 8.0) * prog, rect.bottom() - 1.0),
        );
        painter.rect_filled(bar, 1.5, Color32::from_rgb(66, 245, 195));
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{assets, audit, bridges, footprint, wfc_solver};

    #[test]
    fn canal_demo_has_a_bridge_clear_frontages_and_a_free_sign_path() {
        let mut scene = Scene::default();
        let mut solved = SolvedScene::default();
        let mut director = DemoDirector {
            active: true,
            started: true,
            use_wall_clock: false,
            ..Default::default()
        };
        let mut settings = ZoneFillConfig::default();
        let mut plan = Canvas2D::default();
        let mut selection = None;
        // Sample the actual tool commits, then the whole 3D drag. The sign
        // isn't a structural edit, so re-use the surrounding street geometry.
        let commits = [2.6, 4.1, 7.0, 10.6, 13.4, 16.2, 16.7, 21.3, 24.4, 28.3, 33.7, 37.5];
        for time in commits.into_iter().chain((0..=120).map(|i| 38.9 + i as f32 / 30.0)) {
            director.t = time - 0.01;
            let rebuild = director.tick(0.01, &mut DemoTickCtx {
                scene: &mut scene, solved: &solved, selection: &mut selection,
                tool: &mut Tool::Select, layout: &mut LayoutMode::Only2D,
                active_ground_type: &mut String::new(), pen_closed: &mut false,
                zone_paint_mode: &mut ZonePaintMode::FreehandZone, zone_fill_cfg: &mut settings,
                show_contours: &mut true, show_districts: &mut true, show_pathways: &mut true,
                show_roofs: &mut true, lighting: &mut 0, canvas2d: &mut plan,
                cam3d: &mut FlyCamera::default(), status_msg: &mut String::new(),
            });
            if time < 38.4 {
                if rebuild && time >= 21.0 { solved = wfc_solver::solve_scene(&scene); }
                continue;
            }
            let p = &scene.props[0];
            let rect = assets::size(&p.source, &p.asset_id, p.bounds)
                .rect(glam::vec2(p.x, p.z), p.angle, p.scale);
            for b in footprint::Footprint::all(&solved.buildings) {
                assert!(b.gap(rect) > 0.1 && b.entrances.iter().all(|r| r.gap(rect) > 0.1),
                    "sign obstructs building {} at {time}", solved.buildings[b.index].id);
            }
            for w in &solved.urban.resolved_walls {
                assert!(footprint::wall_rect(w).gap(rect) > 0.1, "sign in wall at {time}");
            }
        }
        let solved = wfc_solver::solve_scene(&scene);
        assert!(solved.road_network.other_open.iter().any(|s| s.gt.water));
        assert!(!bridges::members(&solved, None).is_empty());
        let report = audit::inspect(&scene, &solved);
        assert_eq!(scene.districts.len(), 4);
        assert!(report.buildings >= 20 && report.entrances > report.buildings);
        assert!(report.issues.is_empty(), "{:#?}", report.issues);
    }
}
