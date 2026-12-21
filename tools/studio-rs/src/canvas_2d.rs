use crate::catalogue::{
    building_spec, ground_spec, marker_color, room_color, wall_spec, CELL_SIZE,
};
use crate::model::{
    key_of, BezierNode, BuildingTransform, CellData, PlacedProp, Pt2, Scene, Selection, Stroke,
    TerrainNode, Tool, WallStroke,
};
use crate::osm_importer::OsmMapData;
use crate::ref_trace::{RefTraceMode, RefTraceState};
use crate::renderer_3d::FlyCamera;
use crate::road_solver::{point_in_poly, pt_seg_dist, sample_stroke, sample_wall};
use crate::trace_vectorizer::{
    extract_clean_outer_boundary, flood_block_polygon, populate_painted_zone,
    regenerate_district_zone, snap_and_simplify_zone_polygon, TraceGuidePreview, TraceGuideRoad,
    ZoneFillConfig,
};
use crate::wfc_solver::{local_to_world_xf, world_to_local_xf, SolvedBuilding, SolvedScene};
use eframe::egui::{self, Color32, FontId, Pos2, Rect, Stroke as EStroke, Vec2};
use std::time::{SystemTime, UNIX_EPOCH};

fn wall_uid_nanos() -> u128 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_nanos())
        .unwrap_or(0)
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BuildPaintMode {
    PaintBrush,
    DragBox,
    FreehandShape,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ZonePaintMode {
    FreehandZone,
    DragBox,
    FloodBlock,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FreehandTarget {
    Pen,
    Wall,
    GuideSpline,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ContinueKind {
    Stroke,
    Wall,
}

#[derive(Debug, Clone)]
pub struct ContinueSplineTarget {
    pub kind: ContinueKind,
    pub uid: String,
    /// `true` = extending from last control point (`len - 1`), `false` = extending from first point (`0`).
    pub at_end: bool,
    pub label: String,
    pub anchor: [f32; 2],
    pub width_m: f32,
    pub color: [u8; 3],
}

enum EndpointHit {
    Existing(ContinueSplineTarget),
    AutoWall {
        idx: usize,
        at_end: bool,
        anchor: [f32; 2],
        label: String,
        color: [u8; 3],
    },
}

#[derive(Clone)]
pub enum DragOp {
    Pan { start_pos: Pos2, start_pan: [f32; 2] },
    MoveBuilding { base_id: String, start_w: [f32; 2], orig_ox: f32, orig_oz: f32 },
    RotateBuilding { base_id: String, piv: [f32; 2] },
    DragProp { uid: String, off: [f32; 2] },
    DragMarker { uid: String, off: [f32; 2] },
    DragCam3D,
    DragStrokePt { uid: String, idx: usize },
    DragStrokeBezier { uid: String, idx: usize, part: u8 }, // 0=anchor, 1=in_h, 2=out_h, 3=pull_both_handles
    DragStrokeCurveSeg {
        uid: String,
        seg_idx: usize,
        t: f32,
        start_w: [f32; 2],
        orig_out: Pt2,
        orig_in: Pt2,
    },
    DragWallPt { uid: String, idx: usize },
    DragWallBezier { uid: String, idx: usize, part: u8 }, // 0=anchor, 1=in_h, 2=out_h, 3=pull_both_handles
    DragWallCurveSeg {
        uid: String,
        seg_idx: usize,
        t: f32,
        start_w: [f32; 2],
        orig_out: Pt2,
        orig_in: Pt2,
    },
    DragDistrictPt { id: String, idx: usize },
    SlideRef { start_pos: Pos2, orig_cx: f32, orig_cz: f32 },
    DragGuideRoadPt { road_idx: usize, pt_idx: usize },
    PaintBuildBrush { cells: Vec<(i32, i32)>, last_cell: (i32, i32) },
    PaintBuildBox { start_cell: (i32, i32), cur_cell: (i32, i32) },
    PaintBuildLasso { raw_pts: Vec<[f32; 2]> },
    PaintZoneLasso { raw_pts: Vec<[f32; 2]> },
    PaintZoneBox { start_w: [f32; 2], cur_w: [f32; 2] },
    PaintRoomBrush { cells: Vec<(i32, i32)>, last_cell: (i32, i32) },
    EraseBrush { last_cell: (i32, i32), erased_any: bool },
    FreehandCurve {
        raw_pts: Vec<[f32; 2]>,
        target: FreehandTarget,
        start_snap: Option<[f32; 2]>,
        end_snap: Option<[f32; 2]>,
        continue_target: Option<ContinueSplineTarget>,
    },
}

pub struct Canvas2D {
    pub pan_x: f32,
    pub pan_z: f32,
    pub zoom: f32, // px per meter
    pub pointer_world: [f32; 2],
    pub drag: Option<DragOp>,
    pub draft_pts: Vec<Pt2>,
    pub continue_target: Option<ContinueSplineTarget>,
}

impl Default for Canvas2D {
    fn default() -> Self {
        Self {
            pan_x: 0.0,
            pan_z: 0.0,
            zoom: 4.8,
            pointer_world: [0.0, 0.0],
            drag: None,
            draft_pts: Vec::new(),
            continue_target: None,
        }
    }
}

pub struct Canvas2DParams<'a> {
    pub scene: &'a mut Scene,
    pub solved: &'a SolvedScene,
    pub selection: &'a mut Option<Selection>,
    pub tool: Tool,
    pub active_building_type: &'a str,
    pub active_room_type: &'a str,
    pub active_wall_type: &'a str,
    pub active_ground_type: &'a str,
    pub pen_closed: bool,
    pub build_paint_mode: BuildPaintMode,
    pub build_brush_size: i32,
    pub zone_paint_mode: ZonePaintMode,
    pub zone_fill_cfg: &'a mut ZoneFillConfig,
    pub curve_smooth: f32,
    pub road_width_override: Option<f32>,
    pub road_auto_snap: bool,
    pub stamp_asset: Option<(&'a str, &'a str, &'a str, [f32; 3])>,
    pub show_pathways: bool,
    pub show_districts: bool,
    pub show_contours: bool,
    pub show_raiders: bool,
    pub show_loot: bool,
    pub terrain_mode: &'a str,
    pub terrain_radius: f32,
    pub terrain_height: f32,
    pub ref_trace: &'a mut RefTraceState,
    pub osm_map: Option<&'a mut OsmMapData>,
    pub trace_preview: Option<&'a mut TraceGuidePreview>,
    pub selected_plot_id: Option<usize>,
    pub slide_ref_active: bool,
    pub edit_splines_active: bool,
    pub draft_spline_width: f32,
    pub show_level_frame: bool,
    pub level_w: f32,
    pub level_h: f32,
    pub ruler_active: bool,
    pub ruler_pts: &'a mut Vec<[f32; 2]>,
    pub cam3d: &'a mut FlyCamera,
    pub demo_active: bool,
}

pub struct Canvas2DResult {
    pub changed: bool,
    pub ref_moved: bool,
    pub guide_roads_edited: bool,
    pub clicked_plot_id: Option<usize>,
    pub commit_label: Option<(String, String)>,
    pub status_hint: Option<String>,
}

impl Canvas2D {
    pub fn start_continue_stroke(&mut self, st: &Stroke, at_end: bool) -> bool {
        if st.closed {
            return false;
        }
        let Some(anchor) = stroke_endpoint_pos(st, at_end) else {
            return false;
        };
        let gt = ground_spec(&st.ground_type);
        let width_m = st.width.unwrap_or(gt.width);
        self.drag = None;
        self.draft_pts = vec![Pt2 { x: anchor[0], z: anchor[1] }];
        self.continue_target = Some(ContinueSplineTarget {
            kind: ContinueKind::Stroke,
            uid: st.uid.clone(),
            at_end,
            label: gt.label.to_string(),
            anchor,
            width_m,
            color: gt.color,
        });
        true
    }

    pub fn start_continue_wall(&mut self, w: &WallStroke, at_end: bool) -> bool {
        let Some(anchor) = wall_endpoint_pos(w, at_end) else {
            return false;
        };
        let ws = wall_spec(&w.wall_type);
        self.drag = None;
        self.draft_pts = vec![Pt2 { x: anchor[0], z: anchor[1] }];
        self.continue_target = Some(ContinueSplineTarget {
            kind: ContinueKind::Wall,
            uid: w.uid.clone(),
            at_end,
            label: ws.label.to_string(),
            anchor,
            width_m: 0.9,
            color: ws.swatch,
        });
        true
    }

    pub fn fit_to_bounds(&mut self, half_w: f32, half_h: f32, rect: Rect) {
        self.pan_x = 0.0;
        self.pan_z = 0.0;
        let span_x = (half_w * 2.0).max(40.0) + 40.0;
        let span_z = (half_h * 2.0).max(40.0) + 40.0;
        self.zoom = (rect.width() / span_x).min(rect.height() / span_z).clamp(1.2, 22.0);
    }

    pub fn fit_to_scene(&mut self, scene: &Scene, solved: &SolvedScene, rect: Rect) {
        let (mut x0, mut z0, mut x1, mut z1) =
            (f32::INFINITY, f32::INFINITY, f32::NEG_INFINITY, f32::NEG_INFINITY);
        // Always use SOLVED world bounds for buildings (off-grid/auto-zone cells have local gx/gz offset by transforms!)
        for b in &solved.buildings {
            x0 = x0.min(b.world_bounds.x0);
            z0 = z0.min(b.world_bounds.z0);
            x1 = x1.max(b.world_bounds.x1);
            z1 = z1.max(b.world_bounds.z1);
        }
        for s in &scene.strokes {
            for [px, pz] in sample_stroke(s, 4.0) {
                x0 = x0.min(px);
                z0 = z0.min(pz);
                x1 = x1.max(px);
                z1 = z1.max(pz);
            }
        }
        if !x0.is_finite() {
            for k in scene.cells.keys() {
                if let Some((gx, gz)) = crate::model::parse_key(k) {
                    x0 = x0.min(gx as f32 * CELL_SIZE);
                    z0 = z0.min(gz as f32 * CELL_SIZE);
                    x1 = x1.max((gx + 1) as f32 * CELL_SIZE);
                    z1 = z1.max((gz + 1) as f32 * CELL_SIZE);
                }
            }
        }
        if !x0.is_finite() {
            self.pan_x = 0.0;
            self.pan_z = 0.0;
            self.zoom = 5.0;
            return;
        }
        self.pan_x = (x0 + x1) * 0.5;
        self.pan_z = (z0 + z1) * 0.5;
        let span_x = (x1 - x0).max(30.0) + 18.0;
        let span_z = (z1 - z0).max(30.0) + 18.0;
        self.zoom = (rect.width() / span_x).min(rect.height() / span_z).clamp(1.2, 22.0);
    }

    #[inline]
    pub fn w2s(&self, rect: Rect, wx: f32, wz: f32) -> Pos2 {
        let c = rect.center();
        Pos2::new(c.x + (wx - self.pan_x) * self.zoom, c.y + (wz - self.pan_z) * self.zoom)
    }

    #[inline]
    fn s2w(&self, rect: Rect, p: Pos2) -> [f32; 2] {
        let c = rect.center();
        [self.pan_x + (p.x - c.x) / self.zoom, self.pan_z + (p.y - c.y) / self.zoom]
    }

    fn rotate_handle_world(b: &SolvedBuilding) -> [f32; 2] {
        local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.z0 - 3.6)
    }

    fn draw_ref_quad(
        &self,
        painter: &egui::Painter,
        rect: Rect,
        tex_id: egui::TextureId,
        rt: &RefTraceState,
        opacity: f32,
        draw_frame: bool,
    ) {
        let hw = rt.width_m * 0.5;
        let hh = rt.height_m() * 0.5;
        let rad = rt.rot_deg.to_radians();
        let cs = rad.cos();
        let sn = rad.sin();
        let to_s = |lx: f32, lz: f32| {
            let wx = rt.cx + lx * cs - lz * sn;
            let wz = rt.cz + lx * sn + lz * cs;
            self.w2s(rect, wx, wz)
        };
        let p00 = to_s(-hw, -hh);
        let p10 = to_s(hw, -hh);
        let p11 = to_s(hw, hh);
        let p01 = to_s(-hw, hh);
        let a = (opacity.clamp(0.0, 1.0) * 255.0).round() as u8;
        // Anti-glare blueprint tint on bright map underlays so CAD splines & buildings read with crisp contrast!
        let tint = if draw_frame {
            Color32::from_rgba_unmultiplied(186, 194, 204, a)
        } else {
            Color32::from_rgba_unmultiplied(255, 255, 255, a)
        };
        let mut mesh = egui::epaint::Mesh::with_texture(tex_id);
        mesh.vertices = vec![
            egui::epaint::Vertex { pos: p00, uv: Pos2::new(0.0, 0.0), color: tint },
            egui::epaint::Vertex { pos: p10, uv: Pos2::new(1.0, 0.0), color: tint },
            egui::epaint::Vertex { pos: p11, uv: Pos2::new(1.0, 1.0), color: tint },
            egui::epaint::Vertex { pos: p01, uv: Pos2::new(0.0, 1.0), color: tint },
        ];
        mesh.indices = vec![0, 1, 2, 0, 2, 3];
        painter.add(egui::Shape::mesh(mesh));
        if draw_frame {
            let border = EStroke::new(1.2_f32, Color32::from_rgba_unmultiplied(74, 245, 205, 110));
            painter.line_segment([p00, p10], border);
            painter.line_segment([p10, p11], border);
            painter.line_segment([p11, p01], border);
            painter.line_segment([p01, p00], border);
            painter.text(
                Pos2::new(p00.x + 6.0, p00.y + 4.0),
                egui::Align2::LEFT_TOP,
                format!("SOURCE REF · {}", rt.label),
                FontId::monospace(10.0),
                Color32::from_rgba_unmultiplied(74, 245, 205, 180),
            );
        }
    }

    pub fn ui(&mut self, ui: &mut egui::Ui, mut p: Canvas2DParams<'_>) -> Canvas2DResult {
        let mut res = Canvas2DResult {
            changed: false,
            ref_moved: false,
            guide_roads_edited: false,
            clicked_plot_id: None,
            commit_label: None,
            status_hint: None,
        };
        let avail = ui.available_size();
        let (rect, response) = ui.allocate_exact_size(avail, egui::Sense::click_and_drag());
        let painter = ui.painter_at(rect);

        // Background
        painter.rect_filled(rect, 0.0, Color32::from_rgb(20, 24, 33));
        let ptr_pos = if p.demo_active {
            None
        } else {
            ui.input(|i| i.pointer.interact_pos())
        };

        // During scripted `--demo-blank` playback, DemoDirector drives `self.drag` as a live visual preview;
        // suppress interactive mouse/key input & `!any_down` auto-commit so previews are NEVER double-committed per frame!
        if !p.demo_active {
        // Trackpad & wheel zoom (smooth dampened!)
        if response.hovered() {
            if let Some(pos) = ui.input(|i| i.pointer.hover_pos()) {
                self.pointer_world = self.s2w(rect, pos);
            }
            let scroll = ui.input(|i| i.smooth_scroll_delta.y);
            if scroll.abs() > 0.1 {
                let before = self.pointer_world;
                let factor = (1.0 + scroll * 0.0022).clamp(0.85, 1.18);
                self.zoom = (self.zoom * factor).clamp(1.0, 42.0);
                if let Some(pos) = ui.input(|i| i.pointer.hover_pos()) {
                    let after = self.s2w(rect, pos);
                    self.pan_x += before[0] - after[0];
                    self.pan_z += before[1] - after[1];
                }
            }
        }

        // Clear stale continue-spline draft if the user switched to an incompatible tool
        if let Some(ct) = &self.continue_target {
            let ok = match ct.kind {
                ContinueKind::Stroke => p.tool == Tool::Pen && !p.pen_closed,
                ContinueKind::Wall => p.tool == Tool::Walls,
            };
            if !ok {
                self.continue_target = None;
                self.draft_pts.clear();
            }
        }

        // Handle finish-draft keys (Backspace / Enter / Escape)
        if !self.draft_pts.is_empty() && ui.input(|i| i.key_pressed(egui::Key::Backspace)) {
            self.draft_pts.pop();
            if self.draft_pts.is_empty() {
                self.continue_target = None;
                res.status_hint = Some("Cancelled draft".into());
            } else {
                res.status_hint = Some(format!("Removed last corner ({} pts remaining)", self.draft_pts.len()));
            }
        }
        if !self.draft_pts.is_empty() && ui.input(|i| i.key_pressed(egui::Key::Enter) || i.key_pressed(egui::Key::Escape)) {
            if ui.input(|i| i.key_pressed(egui::Key::Enter)) {
                if p.edit_splines_active {
                    if let Some(tp) = p.trace_preview.as_deref_mut() {
                        if self.draft_pts.len() >= 2 {
                            tp.roads.push(TraceGuideRoad {
                                pts: self.draft_pts.iter().map(|q| [q.x, q.z]).collect(),
                                width_m: p.draft_spline_width,
                                is_major: p.draft_spline_width >= crate::streets::MAIN,
                                ground: if p.draft_spline_width <= crate::streets::SERVICE { "alley_lane" } else { "road_tarmac" },
                                name: String::new(),
                            });
                            res.guide_roads_edited = true;
                        }
                    }
                } else {
                    self.commit_draft(
                        p.scene,
                        p.solved,
                        p.selection,
                        p.tool,
                        p.active_wall_type,
                        p.active_ground_type,
                        p.pen_closed,
                        p.road_auto_snap,
                        p.curve_smooth,
                        p.zone_fill_cfg,
                        &mut res,
                    );
                }
            }
            self.draft_pts.clear();
            self.continue_target = None;
        }

        // Pointer interactions
        let shift = ui.input(|i| i.modifiers.shift);
        let space = ui.input(|i| i.key_down(egui::Key::Space));
        let any_down = ui.input(|i| i.pointer.any_down());
        // ptr_pos hoisted above for 2D overlay rendering

        // Interactive 2-Point Scale Ruler overrides normal clicks while active!
        if p.ruler_active && response.clicked_by(egui::PointerButton::Primary) {
            if let Some(sp) = ptr_pos {
                let w = self.s2w(rect, sp);
                if p.ruler_pts.len() >= 2 {
                    p.ruler_pts.clear();
                }
                p.ruler_pts.push(w);
            }
        } else if p.slide_ref_active && response.drag_started_by(egui::PointerButton::Primary) && any_down {
            if let Some(sp) = ptr_pos {
                let (orig_cx, orig_cz) = if let Some(osm) = p.osm_map.as_deref() {
                    (osm.cx, osm.cz)
                } else {
                    (p.ref_trace.cx, p.ref_trace.cz)
                };
                self.drag = Some(DragOp::SlideRef {
                    start_pos: sp,
                    orig_cx,
                    orig_cz,
                });
            }
        } else if p.trace_preview.is_some()
            && !p.edit_splines_active
            && response.clicked_by(egui::PointerButton::Primary)
        {
            if let (Some(sp), Some(tp)) = (ptr_pos, p.trace_preview.as_deref()) {
                let [wx, wz] = self.s2w(rect, sp);
                for plot in &tp.plots {
                    if point_in_poly(wx, wz, &plot.pts) {
                        res.clicked_plot_id = Some(plot.id);
                        break;
                    }
                }
            }
        } else if p.edit_splines_active
            && (response.drag_started_by(egui::PointerButton::Primary) || response.clicked_by(egui::PointerButton::Primary))
        {
            let is_drag = response.drag_started_by(egui::PointerButton::Primary) && any_down;
            if let (Some(sp), Some(tp)) = (ptr_pos, p.trace_preview.as_deref_mut()) {
                let [wx, wz] = self.s2w(rect, sp);
                let tol = (10.0 / self.zoom).max(1.2);
                let mut handled = false;
                // 1. Check existing road spline vertices
                'verts: for ri in 0..tp.roads.len() {
                    for pi in 0..tp.roads[ri].pts.len() {
                        let q = tp.roads[ri].pts[pi];
                        if (wx - q[0]).hypot(wz - q[1]) < tol {
                            if shift {
                                if tp.roads[ri].pts.len() <= 2 {
                                    tp.roads.remove(ri);
                                } else {
                                    tp.roads[ri].pts.remove(pi);
                                }
                                res.guide_roads_edited = true;
                            } else if is_drag {
                                self.drag = Some(DragOp::DragGuideRoadPt { road_idx: ri, pt_idx: pi });
                            }
                            handled = true;
                            break 'verts;
                        }
                    }
                }
                // 2. Check '+' midpoint insert OR Shift+Click segment to delete whole road spline!
                if !handled {
                    'segs: for ri in 0..tp.roads.len() {
                        for pi in 1..tp.roads[ri].pts.len() {
                            let a = tp.roads[ri].pts[pi - 1];
                            let b = tp.roads[ri].pts[pi];
                            let mx = (a[0] + b[0]) * 0.5;
                            let mz = (a[1] + b[1]) * 0.5;
                            if shift && pt_seg_dist(wx, wz, a[0], a[1], b[0], b[1]) < (tp.roads[ri].width_m * 0.5).max(tol) {
                                tp.roads.remove(ri);
                                res.guide_roads_edited = true;
                                handled = true;
                                break 'segs;
                            } else if !shift && (wx - mx).hypot(wz - mz) < tol * 0.9 {
                                tp.roads[ri].pts.insert(pi, [mx, mz]);
                                if is_drag {
                                    self.drag = Some(DragOp::DragGuideRoadPt { road_idx: ri, pt_idx: pi });
                                }
                                res.guide_roads_edited = true;
                                handled = true;
                                break 'segs;
                            }
                        }
                    }
                }
                // 3. Otherwise click-drag to freehand-paint a smooth curved road spline, OR click points to place CAD vertices!
                if !handled && !shift {
                    if is_drag && self.draft_pts.is_empty() {
                        let start_snap = if p.road_auto_snap {
                            snap_pt_to_guide_roads([wx, wz], tp)
                        } else {
                            None
                        };
                        let p0 = start_snap.unwrap_or([wx, wz]);
                        self.drag = Some(DragOp::FreehandCurve {
                            raw_pts: vec![p0],
                            target: FreehandTarget::GuideSpline,
                            start_snap,
                            end_snap: None,
                            continue_target: None,
                        });
                    } else if response.clicked_by(egui::PointerButton::Primary) {
                        self.draft_pts.push(Pt2 {
                            x: (wx * 4.0).round() * 0.25,
                            z: (wz * 4.0).round() * 0.25,
                        });
                    }
                }
            }
        } else if response.drag_started_by(egui::PointerButton::Middle)
            || response.drag_started_by(egui::PointerButton::Secondary)
            || (space && response.drag_started_by(egui::PointerButton::Primary))
        {
            if let Some(sp) = ptr_pos {
                self.drag = Some(DragOp::Pan {
                    start_pos: sp,
                    start_pan: [self.pan_x, self.pan_z],
                });
            }
        } else if p.tool == Tool::Terrain && response.clicked_by(egui::PointerButton::Secondary) {
            if let Some(sp) = ptr_pos {
                let [wx, wz] = self.s2w(rect, sp);
                if let Some((idx, _)) = p
                    .scene
                    .terrain_nodes
                    .iter()
                    .enumerate()
                    .min_by(|(_, a), (_, b)| {
                        (a.x - wx)
                            .hypot(a.z - wz)
                            .partial_cmp(&(b.x - wx).hypot(b.z - wz))
                            .unwrap_or(std::cmp::Ordering::Equal)
                    })
                    .filter(|(_, n)| (n.x - wx).hypot(n.z - wz) < n.radius.max(p.terrain_radius))
                {
                    p.scene.terrain_nodes.remove(idx);
                    res.changed = true;
                    res.commit_label = Some(("Remove Terrain Node".into(), "⌫".into()));
                }
            }
        } else if response.drag_started_by(egui::PointerButton::Primary) || response.clicked_by(egui::PointerButton::Primary) {
            let is_drag = response.drag_started_by(egui::PointerButton::Primary) && any_down;
            if let Some(sp) = ptr_pos {
                let [wx, wz] = self.s2w(rect, sp);
                let gx = (wx / CELL_SIZE).floor() as i32;
                let gz = (wz / CELL_SIZE).floor() as i32;
                match p.tool {
                    Tool::Select => {
                        let alt_down = ui.input(|i| i.modifiers.alt);
                        let cmd_down = ui.input(|i| i.modifiers.command);
                        self.handle_select_down(
                            rect,
                            sp,
                            wx,
                            wz,
                            shift,
                            alt_down,
                            cmd_down,
                            is_drag,
                            p.scene,
                            p.solved,
                            p.selection,
                            p.cam3d,
                            &mut res,
                        );
                    }
                    Tool::Build => {
                        let k = key_of(gx, gz);
                        let spec = building_spec(p.active_building_type);
                        if shift {
                            if let Some(c) = p.scene.cells.get_mut(&k) {
                                c.floors = Some((c.floors.unwrap_or(spec.floors) + 1).min(6));
                                res.changed = true;
                                res.commit_label = Some((format!("Raise Floor · {}", spec.label), "⬆".into()));
                            }
                        } else if is_drag {
                            let mode = if ui.input(|i| i.modifiers.alt) {
                                BuildPaintMode::DragBox
                            } else {
                                p.build_paint_mode
                            };
                            match mode {
                                BuildPaintMode::PaintBrush => {
                                    let mut cells = Vec::new();
                                    stamp_brush_cells(&mut cells, (gx, gz), p.build_brush_size);
                                    self.drag = Some(DragOp::PaintBuildBrush {
                                        cells,
                                        last_cell: (gx, gz),
                                    });
                                }
                                BuildPaintMode::DragBox => {
                                    self.drag = Some(DragOp::PaintBuildBox {
                                        start_cell: (gx, gz),
                                        cur_cell: (gx, gz),
                                    });
                                }
                                BuildPaintMode::FreehandShape => {
                                    self.drag = Some(DragOp::PaintBuildLasso {
                                        raw_pts: vec![[wx, wz]],
                                    });
                                }
                            }
                        } else {
                            let mut cells = Vec::new();
                            stamp_brush_cells(&mut cells, (gx, gz), p.build_brush_size);
                            commit_painted_building_cells(
                                p.scene,
                                p.selection,
                                &cells,
                                p.active_building_type,
                                &mut res,
                            );
                        }
                    }
                    Tool::ZoneFill => {
                        // Shift+Click (in ANY ZoneFill sub-mode!) or continuing an active straight-line polygon:
                        // places crisp straight-line area vertices; click start vertex / Double-Click / Enter closes & fills!
                        if shift || !self.draft_pts.is_empty() {
                            if response.clicked_by(egui::PointerButton::Primary) || (shift && is_drag) {
                                let tol_close = (13.0 / self.zoom).max(1.1);
                                let close_hit = self.draft_pts.len() >= 3
                                    && (wx - self.draft_pts[0].x).hypot(wz - self.draft_pts[0].z) < tol_close;
                                if close_hit {
                                    self.commit_draft(
                                        p.scene,
                                        p.solved,
                                        p.selection,
                                        p.tool,
                                        p.active_wall_type,
                                        p.active_ground_type,
                                        true,
                                        p.road_auto_snap,
                                        p.curve_smooth,
                                        p.zone_fill_cfg,
                                        &mut res,
                                    );
                                    self.draft_pts.clear();
                                    self.continue_target = None;
                                } else {
                                    self.draft_pts.push(Pt2 {
                                        x: (wx * 4.0).round() * 0.25,
                                        z: (wz * 4.0).round() * 0.25,
                                    });
                                    res.status_hint = Some(format!(
                                        "Straight Area: {} pts · Shift+Click/Click to add · Click start / Dbl-Click / Enter to fill · Backspace=undo",
                                        self.draft_pts.len()
                                    ));
                                }
                            }
                        } else {
                            let mode = if ui.input(|i| i.modifiers.alt) {
                                ZonePaintMode::DragBox
                            } else {
                                p.zone_paint_mode
                            };
                            match mode {
                                ZonePaintMode::FloodBlock => {
                                    if response.clicked_by(egui::PointerButton::Primary) {
                                        if let Some(poly) = flood_block_polygon([wx, wz], p.solved) {
                                            let zr = populate_painted_zone(p.scene, p.solved, &poly, p.zone_fill_cfg);
                                            p.zone_fill_cfg.seed = p.zone_fill_cfg.seed.wrapping_add(1);
                                            if zr.buildings_added > 0 || zr.yards_added > 0 {
                                                if let Some(did) = zr.district_id {
                                                    *p.selection = Some(Selection::District { id: did });
                                                }
                                                res.changed = true;
                                                let lbl = format!(
                                                    "Auto-Fill {} ({} bldgs, {} yards, {} walls)",
                                                    p.zone_fill_cfg.plot_type.label(),
                                                    zr.buildings_added,
                                                    zr.yards_added,
                                                    zr.walls_added
                                                );
                                                res.status_hint = Some(format!("{} · {:.0} m²", lbl, zr.area_m2));
                                                res.commit_label = Some((lbl, "🏙".into()));
                                            } else {
                                                res.status_hint = Some("Block too small or full — try smaller Min Size!".into());
                                            }
                                        } else {
                                            res.status_hint = Some("Not enclosed by roads — Shift+Click straight polygon, or switch to ⬠ Freehand / ▭ Box!".into());
                                        }
                                    }
                                }
                                ZonePaintMode::DragBox => {
                                    if is_drag {
                                        self.drag = Some(DragOp::PaintZoneBox {
                                            start_w: [wx, wz],
                                            cur_w: [wx, wz],
                                        });
                                    }
                                }
                                ZonePaintMode::FreehandZone => {
                                    if is_drag {
                                        self.drag = Some(DragOp::PaintZoneLasso {
                                            raw_pts: vec![[wx, wz]],
                                        });
                                    } else if response.clicked_by(egui::PointerButton::Primary) {
                                        self.draft_pts.push(Pt2 {
                                            x: (wx * 4.0).round() * 0.25,
                                            z: (wz * 4.0).round() * 0.25,
                                        });
                                    }
                                }
                            }
                        }
                    }
                    Tool::Rooms => {
                        if is_drag {
                            self.drag = Some(DragOp::PaintRoomBrush {
                                cells: vec![(gx, gz)],
                                last_cell: (gx, gz),
                            });
                        } else {
                            let k = key_of(gx, gz);
                            if let Some(c) = p.scene.cells.get_mut(&k) {
                                c.room_override = Some(p.active_room_type.to_string());
                                res.changed = true;
                                res.commit_label = Some((format!("Assign Room · {}", p.active_room_type), "◫".into()));
                            }
                        }
                    }
                    Tool::Walls | Tool::Pen => {
                        let ep_tol = (13.0 / self.zoom).max(1.15);
                        if !shift && is_drag && self.draft_pts.is_empty() {
                            let target = if p.tool == Tool::Walls {
                                FreehandTarget::Wall
                            } else {
                                FreehandTarget::Pen
                            };
                            // Illustrator-style: dragging out from any open spline/wall endpoint continues THAT asset!
                            let mut cont_tgt: Option<ContinueSplineTarget> = None;
                            if p.tool == Tool::Walls || !p.pen_closed {
                                if let Some(hit) = find_spline_endpoint_hit(wx, wz, ep_tol, p.tool, p.pen_closed, p.scene, p.solved) {
                                    cont_tgt = Some(resolve_endpoint_hit(hit, p.scene, p.solved, &mut res));
                                }
                            }
                            let start_snap = if let Some(ct) = &cont_tgt {
                                Some(ct.anchor)
                            } else if p.road_auto_snap && target == FreehandTarget::Pen && !p.pen_closed {
                                snap_pt_to_scene_roads([wx, wz], p.solved)
                            } else {
                                None
                            };
                            let p0 = start_snap.unwrap_or([wx, wz]);
                            self.drag = Some(DragOp::FreehandCurve {
                                raw_pts: vec![p0],
                                target,
                                start_snap,
                                end_snap: None,
                                continue_target: cont_tgt,
                            });
                        } else if response.clicked_by(egui::PointerButton::Primary) || (shift && is_drag) {
                            let mut armed_continue = false;
                            if self.draft_pts.is_empty() && (p.tool == Tool::Walls || !p.pen_closed) {
                                if let Some(hit) = find_spline_endpoint_hit(wx, wz, ep_tol, p.tool, p.pen_closed, p.scene, p.solved) {
                                    let ct = resolve_endpoint_hit(hit, p.scene, p.solved, &mut res);
                                    let anc = ct.anchor;
                                    let lbl = ct.label.clone();
                                    match ct.kind {
                                        ContinueKind::Stroke => *p.selection = Some(Selection::Stroke { uid: ct.uid.clone() }),
                                        ContinueKind::Wall => *p.selection = Some(Selection::Wall { uid: ct.uid.clone() }),
                                    }
                                    self.draft_pts.push(Pt2 { x: anc[0], z: anc[1] });
                                    self.continue_target = Some(ct);
                                    res.status_hint = Some(format!(
                                        "↳ Continuing {} from endpoint · Click / Shift+Click to extend · Dbl-Click / Enter to finish · Esc=cancel",
                                        lbl
                                    ));
                                    armed_continue = true;
                                }
                            }
                            if !armed_continue {
                                let pt = if p.road_auto_snap && p.tool == Tool::Pen && !p.pen_closed {
                                    snap_pt_to_scene_roads([wx, wz], p.solved).unwrap_or([wx, wz])
                                } else {
                                    [wx, wz]
                                };
                                let tol_close = (13.0 / self.zoom).max(1.1);
                                let close_hit = p.tool == Tool::Pen
                                    && p.pen_closed
                                    && self.draft_pts.len() >= 3
                                    && (pt[0] - self.draft_pts[0].x).hypot(pt[1] - self.draft_pts[0].z) < tol_close;
                                if close_hit {
                                    self.commit_draft(
                                        p.scene,
                                        p.solved,
                                        p.selection,
                                        p.tool,
                                        p.active_wall_type,
                                        p.active_ground_type,
                                        true,
                                        p.road_auto_snap,
                                        p.curve_smooth,
                                        p.zone_fill_cfg,
                                        &mut res,
                                    );
                                    self.draft_pts.clear();
                                    self.continue_target = None;
                                } else {
                                    self.draft_pts.push(Pt2 { x: (pt[0] * 4.0).round() * 0.25, z: (pt[1] * 4.0).round() * 0.25 });
                                }
                            }
                        }
                    }
                    Tool::Terrain => {
                        if response.clicked_by(egui::PointerButton::Primary) {
                            let uid = format!("tn_{}", p.scene.terrain_nodes.len() + 1);
                            let kind = p.terrain_mode.to_string();
                            let lbl = match kind.as_str() {
                                "divot" => "Dig Terrain Divot",
                                "plateau" => "Flatten Terrain Plateau",
                                _ => "Raise Terrain Hill",
                            };
                            p.scene.terrain_nodes.push(TerrainNode {
                                uid,
                                kind,
                                x: (wx * 4.0).round() * 0.25,
                                z: (wz * 4.0).round() * 0.25,
                                radius: p.terrain_radius,
                                height: p.terrain_height,
                            });
                            res.changed = true;
                            res.commit_label = Some((lbl.into(), "⛰".into()));
                        } else if response.clicked_by(egui::PointerButton::Secondary) {
                            if let Some((idx, _)) = p
                                .scene
                                .terrain_nodes
                                .iter()
                                .enumerate()
                                .min_by(|(_, a), (_, b)| {
                                    (a.x - wx)
                                        .hypot(a.z - wz)
                                        .partial_cmp(&(b.x - wx).hypot(b.z - wz))
                                        .unwrap_or(std::cmp::Ordering::Equal)
                                })
                                .filter(|(_, n)| (n.x - wx).hypot(n.z - wz) < n.radius.max(p.terrain_radius))
                            {
                                p.scene.terrain_nodes.remove(idx);
                                res.changed = true;
                                res.commit_label = Some(("Remove Terrain Node".into(), "⌫".into()));
                            }
                        }
                    }
                    Tool::Asset => {
                        if response.clicked_by(egui::PointerButton::Primary) {
                            if let Some((src, aid, title, bnd)) = p.stamp_asset {
                                let uid = format!("p_{}", p.scene.props.len() + 1);
                                p.scene.props.push(PlacedProp {
                                    uid: uid.clone(),
                                    source: src.to_string(),
                                    asset_id: aid.to_string(),
                                    title: title.to_string(),
                                    x: (wx * 4.0).round() * 0.25,
                                    y: 0.0,
                                    z: (wz * 4.0).round() * 0.25,
                                    angle: 0.0,
                                    scale: 1.0,
                                    bounds: bnd,
                                });
                                *p.selection = Some(Selection::Prop { uid });
                                res.changed = true;
                                res.commit_label = Some((format!("Place {}", title), "❖".into()));
                            }
                        }
                    }
                    Tool::Erase => {
                        if is_drag {
                            let mut erased_any = false;
                            let mut cells = Vec::new();
                            stamp_brush_cells(&mut cells, (gx, gz), p.build_brush_size);
                            for (cx, cz) in cells {
                                if p.scene.cells.remove(&key_of(cx, cz)).is_some() {
                                    erased_any = true;
                                }
                            }
                            if let Some(idx) = p.scene.props.iter().position(|pr| (pr.x - wx).hypot(pr.z - wz) < 1.8) {
                                p.scene.props.remove(idx);
                                erased_any = true;
                            }
                            if erased_any {
                                res.changed = true;
                            }
                            self.drag = Some(DragOp::EraseBrush {
                                last_cell: (gx, gz),
                                erased_any,
                            });
                        } else {
                            let k = key_of(gx, gz);
                            if p.scene.cells.remove(&k).is_some() {
                                res.changed = true;
                                res.commit_label = Some(("Erase Building Cell".into(), "⌫".into()));
                            } else if let Some(idx) = p.scene.props.iter().position(|pr| (pr.x - wx).hypot(pr.z - wz) < 1.6) {
                                p.scene.props.remove(idx);
                                res.changed = true;
                                res.commit_label = Some(("Erase Prop".into(), "⌫".into()));
                            }
                        }
                    }
                    Tool::Doors => {}
                }
            }
        }

        if response.double_clicked() && !self.draft_pts.is_empty() {
            if p.edit_splines_active {
                if let Some(tp) = p.trace_preview.as_deref_mut() {
                    if self.draft_pts.len() >= 2 {
                        tp.roads.push(TraceGuideRoad {
                            pts: self.draft_pts.iter().map(|q| [q.x, q.z]).collect(),
                            width_m: p.draft_spline_width,
                            is_major: p.draft_spline_width >= crate::streets::MAIN,
                            ground: if p.draft_spline_width <= crate::streets::SERVICE { "alley_lane" } else { "road_tarmac" },
                            name: String::new(),
                        });
                        res.guide_roads_edited = true;
                    }
                }
            } else {
                self.commit_draft(
                    p.scene,
                    p.solved,
                    p.selection,
                    p.tool,
                    p.active_wall_type,
                    p.active_ground_type,
                    p.pen_closed,
                    p.road_auto_snap,
                    p.curve_smooth,
                    p.zone_fill_cfg,
                    &mut res,
                );
            }
            self.draft_pts.clear();
            self.continue_target = None;
        } else if response.double_clicked() && self.draft_pts.is_empty() && p.tool == Tool::Select {
            // Illustrator Double-Click on any Road / Zone / Wall Anchor -> auto-converts poly -> Bezier & toggles Smooth <-> Sharp Corner!
            if let Some(sp) = ptr_pos {
                let [wx, wz] = self.s2w(rect, sp);
                let tol = (12.0 / self.zoom).max(0.85);
                if let Some(Selection::Stroke { uid }) = p.selection.clone() {
                    if let Some(st) = p.scene.strokes.iter_mut().find(|x| x.uid == uid) {
                        if st.nodes.is_none() {
                            if let Some(pts) = st.points.clone() {
                                if let Some(idx) = pts.iter().position(|q| (wx - q.x).hypot(wz - q.z) < tol) {
                                    let mut nodes = poly_pts_to_bezier_nodes(&pts, st.closed, false);
                                    toggle_bezier_anchor_smooth(&mut nodes, idx, st.closed);
                                    st.kind = "bezier".into();
                                    st.points = None;
                                    st.nodes = Some(nodes);
                                    res.changed = true;
                                    res.commit_label = Some(("Toggle Smooth Curve Anchor".into(), "✒".into()));
                                    res.status_hint = Some("Converted spline to Bezier & toggled Smooth/Corner anchor!".into());
                                }
                            }
                        } else if let Some(nodes) = &mut st.nodes {
                            if let Some((idx, 0)) = hit_bezier_nodes(nodes, wx, wz, tol) {
                                toggle_bezier_anchor_smooth(nodes, idx, st.closed);
                                res.changed = true;
                                res.commit_label = Some(("Toggle Smooth / Corner Anchor".into(), "✒".into()));
                                res.status_hint = Some("Toggled Bezier anchor between Smooth curve & Sharp corner".into());
                            }
                        }
                    }
                } else if let Some(Selection::Wall { uid }) = p.selection.clone() {
                    if let Some(w) = p.scene.walls.iter_mut().find(|x| x.uid == uid) {
                        if w.nodes.is_none() {
                            if let Some(pts) = w.points.clone() {
                                if let Some(idx) = pts.iter().position(|q| (wx - q.x).hypot(wz - q.z) < tol) {
                                    let mut nodes = poly_pts_to_bezier_nodes(&pts, false, false);
                                    toggle_bezier_anchor_smooth(&mut nodes, idx, false);
                                    w.kind = "bezier".into();
                                    w.points = None;
                                    w.nodes = Some(nodes);
                                    res.changed = true;
                                    res.commit_label = Some(("Toggle Smooth Wall Anchor".into(), "✒".into()));
                                    res.status_hint = Some("Converted wall to Bezier & toggled Smooth/Corner anchor!".into());
                                }
                            }
                        } else if let Some(nodes) = &mut w.nodes {
                            if let Some((idx, 0)) = hit_bezier_nodes(nodes, wx, wz, tol) {
                                toggle_bezier_anchor_smooth(nodes, idx, false);
                                res.changed = true;
                                res.commit_label = Some(("Toggle Smooth / Corner Wall Anchor".into(), "✒".into()));
                                res.status_hint = Some("Toggled Wall Bezier anchor between Smooth & Corner".into());
                            }
                        }
                    }
                }
            }
        }

        // Active Drag Update (STRICTLY guarded by `any_down` so canvas can NEVER get stuck in Pan/Drag mode!)
        let alt = ui.input(|i| i.modifiers.alt);
        if any_down {
            if let Some(sp) = ptr_pos {
                let [wx, wz] = self.s2w(rect, sp);
                let gx = (wx / CELL_SIZE).floor() as i32;
                let gz = (wz / CELL_SIZE).floor() as i32;
                match self.drag.as_mut() {
                    Some(DragOp::Pan { start_pos, start_pan }) => {
                        let delta = sp - *start_pos;
                        self.pan_x = start_pan[0] - delta.x / self.zoom;
                        self.pan_z = start_pan[1] - delta.y / self.zoom;
                    }
                    Some(DragOp::DragCam3D) => {
                        p.cam3d.x = wx;
                        p.cam3d.z = wz;
                    }
                    Some(DragOp::MoveBuilding { base_id, start_w, orig_ox, orig_oz }) => {
                        let tf = p.scene.transforms.entry(base_id.clone()).or_insert_with(BuildingTransform::default);
                        tf.ox = ((*orig_ox + (wx - start_w[0])) * 20.0).round() / 20.0;
                        tf.oz = ((*orig_oz + (wz - start_w[1])) * 20.0).round() / 20.0;
                        res.changed = true;
                    }
                    Some(DragOp::RotateBuilding { base_id, piv }) => {
                        let ang = (wx - piv[0]).atan2(-(wz - piv[1]));
                        let snapped = if shift { (ang / (std::f32::consts::PI / 12.0)).round() * (std::f32::consts::PI / 12.0) } else { ang };
                        let tf = p.scene.transforms.entry(base_id.clone()).or_insert_with(BuildingTransform::default);
                        tf.angle = -(snapped * 1000.0).round() / 1000.0;
                        res.changed = true;
                    }
                    Some(DragOp::DragProp { uid, off }) => {
                        if let Some(pr) = p.scene.props.iter_mut().find(|x| &x.uid == uid) {
                            pr.x = ((wx + off[0]) * 20.0).round() / 20.0;
                            pr.z = ((wz + off[1]) * 20.0).round() / 20.0;
                            res.changed = true;
                        }
                    }
                    Some(DragOp::DragMarker { uid, off }) => {
                        if let Some(m) = p.scene.markers.iter_mut().find(|x| &x.uid == uid) {
                            m.x = ((wx + off[0]) * 10.0).round() / 10.0;
                            m.z = ((wz + off[1]) * 10.0).round() / 10.0;
                            res.changed = true;
                        }
                    }
                    Some(DragOp::DragStrokePt { uid, idx }) => {
                        if let Some(st) = p.scene.strokes.iter_mut().find(|x| &x.uid == uid) {
                            if let Some(pts) = &mut st.points {
                                if let Some(pt) = pts.get_mut(*idx) {
                                    pt.x = (wx * 10.0).round() / 10.0;
                                    pt.z = (wz * 10.0).round() / 10.0;
                                    res.changed = true;
                                }
                            }
                        }
                    }
                    Some(DragOp::DragStrokeBezier { uid, idx, part }) => {
                        if let Some(st) = p.scene.strokes.iter_mut().find(|x| &x.uid == uid) {
                            if let Some(nodes) = &mut st.nodes {
                                if let Some(nd) = nodes.get_mut(*idx) {
                                    update_bezier_node_drag(nd, *part, wx, wz, alt);
                                    res.changed = true;
                                }
                            }
                        }
                    }
                    Some(DragOp::DragStrokeCurveSeg { uid, seg_idx, t, start_w, orig_out, orig_in }) => {
                        if let Some(st) = p.scene.strokes.iter_mut().find(|x| &x.uid == uid) {
                            if let Some(nodes) = &mut st.nodes {
                                update_bezier_curve_seg_drag(nodes, st.closed, *seg_idx, *t, *start_w, *orig_out, *orig_in, wx, wz);
                                res.changed = true;
                            }
                        }
                    }
                    Some(DragOp::DragWallPt { uid, idx }) => {
                        if let Some(w) = p.scene.walls.iter_mut().find(|x| &x.uid == uid) {
                            if let Some(pts) = &mut w.points {
                                if let Some(pt) = pts.get_mut(*idx) {
                                    pt.x = (wx * 10.0).round() / 10.0;
                                    pt.z = (wz * 10.0).round() / 10.0;
                                    res.changed = true;
                                }
                            }
                        }
                    }
                    Some(DragOp::DragWallBezier { uid, idx, part }) => {
                        if let Some(w) = p.scene.walls.iter_mut().find(|x| &x.uid == uid) {
                            if let Some(nodes) = &mut w.nodes {
                                if let Some(nd) = nodes.get_mut(*idx) {
                                    update_bezier_node_drag(nd, *part, wx, wz, alt);
                                    res.changed = true;
                                }
                            }
                        }
                    }
                    Some(DragOp::DragWallCurveSeg { uid, seg_idx, t, start_w, orig_out, orig_in }) => {
                        if let Some(w) = p.scene.walls.iter_mut().find(|x| &x.uid == uid) {
                            if let Some(nodes) = &mut w.nodes {
                                update_bezier_curve_seg_drag(nodes, false, *seg_idx, *t, *start_w, *orig_out, *orig_in, wx, wz);
                                res.changed = true;
                            }
                        }
                    }
                    Some(DragOp::DragDistrictPt { id, idx }) => {
                        if let Some(d) = p.scene.districts.iter_mut().find(|x| &x.id == id) {
                            if let Some(pt) = d.points.get_mut(*idx) {
                                pt.x = (wx * 10.0).round() / 10.0;
                                pt.z = (wz * 10.0).round() / 10.0;
                            }
                        }
                    }
                    Some(DragOp::SlideRef { start_pos, orig_cx, orig_cz }) => {
                        let delta = sp - *start_pos;
                        let ncx = ((*orig_cx + delta.x / self.zoom) * 4.0).round() * 0.25;
                        let ncz = ((*orig_cz + delta.y / self.zoom) * 4.0).round() * 0.25;
                        if let Some(osm) = p.osm_map.as_deref_mut() {
                            osm.cx = ncx;
                            osm.cz = ncz;
                        } else {
                            p.ref_trace.cx = ncx;
                            p.ref_trace.cz = ncz;
                        }
                        res.ref_moved = true;
                    }
                    Some(DragOp::DragGuideRoadPt { road_idx, pt_idx }) => {
                        if let Some(tp) = p.trace_preview.as_deref_mut() {
                            if let Some(r) = tp.roads.get_mut(*road_idx) {
                                if let Some(pt) = r.pts.get_mut(*pt_idx) {
                                    pt[0] = (wx * 4.0).round() * 0.25;
                                    pt[1] = (wz * 4.0).round() * 0.25;
                                    res.guide_roads_edited = true;
                                }
                            }
                        }
                    }
                    Some(DragOp::PaintBuildBrush { cells, last_cell }) => {
                        if (gx, gz) != *last_cell {
                            let (x0, z0) = *last_cell;
                            let steps = (gx - x0).abs().max((gz - z0).abs()).max(1);
                            for s in 1..=steps {
                                let t = s as f32 / steps as f32;
                                let cx = (x0 as f32 + (gx - x0) as f32 * t).round() as i32;
                                let cz = (z0 as f32 + (gz - z0) as f32 * t).round() as i32;
                                stamp_brush_cells(cells, (cx, cz), p.build_brush_size);
                            }
                            *last_cell = (gx, gz);
                        }
                    }
                    Some(DragOp::PaintBuildBox { cur_cell, .. }) => {
                        *cur_cell = (gx, gz);
                    }
                    Some(DragOp::PaintBuildLasso { raw_pts }) => {
                        let min_step = (4.0 / self.zoom).clamp(0.45, 1.4);
                        if let Some(last) = raw_pts.last() {
                            if (wx - last[0]).hypot(wz - last[1]) >= min_step {
                                raw_pts.push([wx, wz]);
                            }
                        }
                    }
                    Some(DragOp::PaintZoneLasso { raw_pts }) => {
                        let min_step = (5.0 / self.zoom).clamp(0.65, 1.8);
                        if let Some(last) = raw_pts.last() {
                            if (wx - last[0]).hypot(wz - last[1]) >= min_step {
                                raw_pts.push([wx, wz]);
                            }
                        }
                    }
                    Some(DragOp::PaintZoneBox { cur_w, .. }) => {
                        *cur_w = [wx, wz];
                    }
                    Some(DragOp::PaintRoomBrush { cells, last_cell }) => {
                        if (gx, gz) != *last_cell {
                            let (x0, z0) = *last_cell;
                            let steps = (gx - x0).abs().max((gz - z0).abs()).max(1);
                            for s in 1..=steps {
                                let t = s as f32 / steps as f32;
                                let cx = (x0 as f32 + (gx - x0) as f32 * t).round() as i32;
                                let cz = (z0 as f32 + (gz - z0) as f32 * t).round() as i32;
                                if !cells.contains(&(cx, cz)) {
                                    cells.push((cx, cz));
                                }
                            }
                            *last_cell = (gx, gz);
                        }
                    }
                    Some(DragOp::EraseBrush { last_cell, erased_any }) => {
                        let (x0, z0) = *last_cell;
                        let steps = (gx - x0).abs().max((gz - z0).abs()).max(1);
                        let mut stamp = Vec::new();
                        for s in 0..=steps {
                            let t = s as f32 / steps as f32;
                            let cx = (x0 as f32 + (gx - x0) as f32 * t).round() as i32;
                            let cz = (z0 as f32 + (gz - z0) as f32 * t).round() as i32;
                            stamp_brush_cells(&mut stamp, (cx, cz), p.build_brush_size);
                        }
                        for (cx, cz) in stamp {
                            if p.scene.cells.remove(&key_of(cx, cz)).is_some() {
                                *erased_any = true;
                                res.changed = true;
                            }
                        }
                        if let Some(idx) = p.scene.props.iter().position(|pr| (pr.x - wx).hypot(pr.z - wz) < 1.8) {
                            p.scene.props.remove(idx);
                            *erased_any = true;
                            res.changed = true;
                        }
                        *last_cell = (gx, gz);
                    }
                    Some(DragOp::FreehandCurve { raw_pts, target, end_snap, .. }) => {
                        let min_step = (4.5 / self.zoom).clamp(0.55, 1.6);
                        let snapped = if p.road_auto_snap {
                            match target {
                                FreehandTarget::Pen if !p.pen_closed => snap_pt_to_scene_roads([wx, wz], p.solved),
                                FreehandTarget::GuideSpline => p.trace_preview.as_deref().and_then(|tp| snap_pt_to_guide_roads([wx, wz], tp)),
                                _ => None,
                            }
                        } else {
                            None
                        };
                        *end_snap = snapped;
                        let cur = snapped.unwrap_or([wx, wz]);
                        if let Some(last) = raw_pts.last() {
                            if (cur[0] - last[0]).hypot(cur[1] - last[1]) >= min_step {
                                raw_pts.push(cur);
                            }
                        }
                    }
                    None => {}
                }
            }
        }
        if !any_down || response.drag_stopped() {
            if let Some(op) = self.drag.take() {
                match op {
                    DragOp::MoveBuilding { .. } => res.commit_label = Some(("Move Building".into(), "✥".into())),
                    DragOp::RotateBuilding { .. } => res.commit_label = Some(("Rotate Building".into(), "↻".into())),
                    DragOp::DragProp { .. } => res.commit_label = Some(("Move Prop".into(), "✥".into())),
                    DragOp::DragMarker { .. } => res.commit_label = Some(("Move Marker".into(), "◉".into())),
                    DragOp::DragStrokePt { uid, .. }
                    | DragOp::DragStrokeBezier { uid, .. }
                    | DragOp::DragStrokeCurveSeg { uid, .. } => {
                        let (final_uid, welded) = weld_connected_road_strokes(&mut p.scene.strokes, &uid, p.curve_smooth);
                        if welded > 0 {
                            *p.selection = Some(Selection::Stroke { uid: final_uid });
                            res.changed = true;
                            res.status_hint = Some(format!("Combined {} joined road segments into 1 smooth curve!", welded + 1));
                            res.commit_label = Some((format!("Combine {} Joined Roads", welded + 1), "🔗".into()));
                        } else {
                            res.commit_label = Some(("Reshape Road / Zone Curve".into(), "✒".into()));
                        }
                    }
                    DragOp::DragWallPt { .. }
                    | DragOp::DragWallBezier { .. }
                    | DragOp::DragWallCurveSeg { .. } => {
                        res.commit_label = Some(("Reshape Wall Curve".into(), "✒".into()));
                    }
                    DragOp::DragDistrictPt { id, .. } => {
                        if let Some(d_idx) = p.scene.districts.iter().position(|d| d.id == id) {
                            if p.scene.districts[d_idx].zone_meta.is_some() {
                                let zr = regenerate_district_zone(p.scene, d_idx);
                                res.status_hint = Some(format!(
                                    "Reshaped Zone · {} bldgs, {} yards, {} walls",
                                    zr.buildings_added, zr.yards_added, zr.walls_added
                                ));
                            }
                            res.changed = true;
                            res.commit_label = Some(("Reshape Zone Boundary".into(), "⬠".into()));
                        }
                    }
                    DragOp::PaintBuildBrush { cells, .. } => {
                        commit_painted_building_cells(p.scene, p.selection, &cells, p.active_building_type, &mut res);
                    }
                    DragOp::PaintBuildBox { start_cell, cur_cell } => {
                        let cells = rect_cells(start_cell, cur_cell);
                        commit_painted_building_cells(p.scene, p.selection, &cells, p.active_building_type, &mut res);
                    }
                    DragOp::PaintBuildLasso { raw_pts } => {
                        let cells = lasso_cells(&raw_pts);
                        commit_painted_building_cells(p.scene, p.selection, &cells, p.active_building_type, &mut res);
                    }
                    DragOp::PaintZoneLasso { raw_pts } => {
                        if raw_pts.len() >= 3 {
                            let zr = populate_painted_zone(p.scene, p.solved, &raw_pts, p.zone_fill_cfg);
                            p.zone_fill_cfg.seed = p.zone_fill_cfg.seed.wrapping_add(1);
                            if zr.buildings_added > 0 || zr.yards_added > 0 {
                                if let Some(did) = zr.district_id {
                                    *p.selection = Some(Selection::District { id: did });
                                }
                                res.changed = true;
                                let lbl = format!(
                                    "Auto-Fill {} ({} bldgs, {} yards, {} walls)",
                                    p.zone_fill_cfg.plot_type.label(),
                                    zr.buildings_added,
                                    zr.yards_added,
                                    zr.walls_added
                                );
                                res.status_hint = Some(format!("{} · {:.0} m²", lbl, zr.area_m2));
                                res.commit_label = Some((lbl, "🏙".into()));
                            } else {
                                res.status_hint = Some("Zone too small or blocked by roads/buildings — drag a larger shape or lower Min Size.".into());
                            }
                        }
                    }
                    DragOp::PaintZoneBox { start_w, cur_w } => {
                        let x0 = start_w[0].min(cur_w[0]);
                        let x1 = start_w[0].max(cur_w[0]);
                        let z0 = start_w[1].min(cur_w[1]);
                        let z1 = start_w[1].max(cur_w[1]);
                        if (x1 - x0) >= 6.0 && (z1 - z0) >= 6.0 {
                            let poly = [[x0, z0], [x1, z0], [x1, z1], [x0, z1]];
                            let zr = populate_painted_zone(p.scene, p.solved, &poly, p.zone_fill_cfg);
                            p.zone_fill_cfg.seed = p.zone_fill_cfg.seed.wrapping_add(1);
                            if zr.buildings_added > 0 || zr.yards_added > 0 {
                                if let Some(did) = zr.district_id {
                                    *p.selection = Some(Selection::District { id: did });
                                }
                                res.changed = true;
                                let lbl = format!(
                                    "Auto-Fill {} ({} bldgs, {} yards, {} walls)",
                                    p.zone_fill_cfg.plot_type.label(),
                                    zr.buildings_added,
                                    zr.yards_added,
                                    zr.walls_added
                                );
                                res.status_hint = Some(format!("{} · {:.0}×{:.0}m", lbl, x1 - x0, z1 - z0));
                                res.commit_label = Some((lbl, "🏙".into()));
                            } else {
                                res.status_hint = Some("Zone too small or blocked by roads/buildings — drag a larger box or lower Min Size.".into());
                            }
                        }
                    }
                    DragOp::PaintRoomBrush { cells, .. } => {
                        let mut painted = 0usize;
                        for (cx, cz) in cells {
                            if let Some(c) = p.scene.cells.get_mut(&key_of(cx, cz)) {
                                c.room_override = Some(p.active_room_type.to_string());
                                painted += 1;
                            }
                        }
                        if painted > 0 {
                            res.changed = true;
                            res.commit_label = Some((format!("Paint Room · {} ({} cells)", p.active_room_type, painted), "◫".into()));
                        }
                    }
                    DragOp::EraseBrush { erased_any, .. } => {
                        if erased_any {
                            res.commit_label = Some(("Erase Cells / Props".into(), "⌫".into()));
                        }
                    }
                    DragOp::FreehandCurve { mut raw_pts, target, end_snap, continue_target, .. } => {
                        if let Some(sn) = end_snap {
                            if let Some(last) = raw_pts.last_mut() {
                                *last = sn;
                            }
                        }
                        if raw_pts.len() >= 2 && poly_len_2d(&raw_pts) >= 2.2 {
                            match target {
                                FreehandTarget::Pen => {
                                    let closed = continue_target.is_none() && p.pen_closed && raw_pts.len() >= 3;
                                    let gt = ground_spec(p.active_ground_type);
                                    if let Some(ct) = continue_target.filter(|c| c.kind == ContinueKind::Stroke) {
                                        let nodes = smooth_freehand_to_bezier(&raw_pts, p.curve_smooth, false);
                                        if nodes.len() >= 2 {
                                            if let Some(st) = p.scene.strokes.iter_mut().find(|s| s.uid == ct.uid) {
                                                let mut existing = if let Some(n) = st.nodes.take() {
                                                    n
                                                } else if let Some(pts) = st.points.take() {
                                                    poly_pts_to_bezier_nodes(&pts, false, false)
                                                } else {
                                                    Vec::new()
                                                };
                                                extend_bezier_with_bezier(&mut existing, ct.at_end, nodes);
                                                st.kind = "bezier".into();
                                                st.points = None;
                                                st.nodes = Some(existing);
                                                let (final_uid, welded) = if p.road_auto_snap {
                                                    weld_connected_road_strokes(&mut p.scene.strokes, &ct.uid, p.curve_smooth)
                                                } else {
                                                    (ct.uid.clone(), 0)
                                                };
                                                *p.selection = Some(Selection::Stroke { uid: final_uid });
                                                res.changed = true;
                                                let lbl = if welded > 0 {
                                                    format!("Continue & Join {}", ct.label)
                                                } else {
                                                    format!("Continue {}", ct.label)
                                                };
                                                res.status_hint = Some(format!("↳ Extended {} spline seamlessly!", ct.label));
                                                res.commit_label = Some((lbl, "↳".into()));
                                            }
                                        }
                                    } else if closed {
                                        let (clean_poly, snap_hits) = snap_and_simplify_zone_polygon(&raw_pts, p.solved, 8.5);
                                        if clean_poly.len() >= 3 {
                                            let uid = format!("s_{}", p.scene.strokes.len() + 1);
                                            p.scene.strokes.push(Stroke {
                                                uid: uid.clone(),
                                                kind: "poly".into(),
                                                closed: true,
                                                ground_type: p.active_ground_type.to_string(),
                                                width: None,
                                                points: Some(
                                                    clean_poly
                                                        .iter()
                                                        .map(|q| Pt2 {
                                                            x: (q[0] * 10.0).round() / 10.0,
                                                            z: (q[1] * 10.0).round() / 10.0,
                                                        })
                                                        .collect(),
                                                ),
                                                nodes: None,
                                                no_auto_wfc: false,
                                            });
                                            *p.selection = Some(Selection::Stroke { uid });
                                            res.changed = true;
                                            if snap_hits > 0 {
                                                res.status_hint = Some(format!(
                                                    "Painted simplified {} ({} corners · snapped to roads)",
                                                    gt.label,
                                                    clean_poly.len()
                                                ));
                                            }
                                            res.commit_label = Some((format!("Paint {} Zone", gt.label), "⬠".into()));
                                        }
                                    } else {
                                        let nodes = smooth_freehand_to_bezier(&raw_pts, p.curve_smooth, false);
                                        if nodes.len() >= 2 {
                                            let width = p.road_width_override.unwrap_or(gt.width);
                                            let uid = format!("s_{}", p.scene.strokes.len() + 1);
                                            p.scene.strokes.push(Stroke {
                                                uid: uid.clone(),
                                                kind: "bezier".into(),
                                                closed: false,
                                                ground_type: p.active_ground_type.to_string(),
                                                width: Some((width * 10.0).round() / 10.0),
                                                points: None,
                                                nodes: Some(nodes),
                                                no_auto_wfc: false,
                                            });
                                            let (final_uid, welded) = if p.road_auto_snap {
                                                weld_connected_road_strokes(&mut p.scene.strokes, &uid, p.curve_smooth)
                                            } else {
                                                (uid, 0)
                                            };
                                            *p.selection = Some(Selection::Stroke { uid: final_uid });
                                            res.changed = true;
                                            if welded > 0 {
                                                res.status_hint = Some(format!(
                                                    "Combined {} joined {} segments into 1 smooth road!",
                                                    welded + 1,
                                                    gt.label
                                                ));
                                                res.commit_label = Some((format!("Combine {} Joined Roads", welded + 1), "🔗".into()));
                                            } else {
                                                res.commit_label = Some((format!("Paint Smooth {}", gt.label), "〰".into()));
                                            }
                                        }
                                    }
                                }
                                FreehandTarget::Wall => {
                                    let nodes = smooth_freehand_to_bezier(&raw_pts, p.curve_smooth, false);
                                    if nodes.len() >= 2 {
                                        if let Some(ct) = continue_target.filter(|c| c.kind == ContinueKind::Wall) {
                                            if let Some(w) = p.scene.walls.iter_mut().find(|x| x.uid == ct.uid) {
                                                let mut existing = if let Some(n) = w.nodes.take() {
                                                    n
                                                } else if let Some(pts) = w.points.take() {
                                                    poly_pts_to_bezier_nodes(&pts, false, false)
                                                } else {
                                                    Vec::new()
                                                };
                                                extend_bezier_with_bezier(&mut existing, ct.at_end, nodes);
                                                w.kind = "bezier".into();
                                                w.points = None;
                                                w.nodes = Some(existing);
                                                *p.selection = Some(Selection::Wall { uid: ct.uid.clone() });
                                                res.changed = true;
                                                res.status_hint = Some(format!("↳ Extended {} spline seamlessly!", ct.label));
                                                res.commit_label = Some((format!("Continue {}", ct.label), "🧱".into()));
                                            }
                                        } else {
                                            let uid = format!("wall_{}", wall_uid_nanos());
                                            p.scene.walls.push(WallStroke {
                                                uid: uid.clone(),
                                                kind: "bezier".into(),
                                                wall_type: p.active_wall_type.to_string(),
                                                points: None,
                                                nodes: Some(nodes),
                                                panel_width: None,
                                            });
                                            *p.selection = Some(Selection::Wall { uid });
                                            res.changed = true;
                                            res.commit_label = Some((format!("Paint Smooth {}", wall_spec(p.active_wall_type).label), "🧱".into()));
                                        }
                                    }
                                }
                                FreehandTarget::GuideSpline => {
                                    if let Some(tp) = p.trace_preview.as_deref_mut() {
                                        let nodes = smooth_freehand_to_bezier(&raw_pts, p.curve_smooth, false);
                                        let smooth_pts = sample_bezier_nodes(&nodes, false, 3.2);
                                        if smooth_pts.len() >= 2 {
                                            tp.roads.push(TraceGuideRoad {
                                                pts: smooth_pts,
                                                width_m: p.draft_spline_width,
                                                is_major: p.draft_spline_width >= crate::streets::MAIN,
                                                ground: if p.draft_spline_width <= crate::streets::SERVICE { "alley_lane" } else { "road_tarmac" },
                                                name: String::new(),
                                            });
                                            res.guide_roads_edited = true;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    _ => {}
                }
            }
        }
        } // end if !p.demo_active

        // ================= RENDER 2D CAD MAP =================
        let [wx_min, wz_min] = self.s2w(rect, rect.min);
        let [wx_max, wz_max] = self.s2w(rect, rect.max);

        // 1. 3m Grid + 15m Major Lines
        if self.zoom >= 3.2 {
            let gx0 = (wx_min / CELL_SIZE).floor() as i32;
            let gx1 = (wx_max / CELL_SIZE).ceil() as i32;
            let gz0 = (wz_min / CELL_SIZE).floor() as i32;
            let gz1 = (wz_max / CELL_SIZE).ceil() as i32;
            for gx in gx0..=gx1 {
                let x = self.w2s(rect, gx as f32 * CELL_SIZE, 0.0).x;
                let col = if gx % 5 == 0 {
                    Color32::from_rgba_unmultiplied(130, 165, 200, 42)
                } else {
                    Color32::from_rgba_unmultiplied(130, 165, 200, 15)
                };
                painter.line_segment([Pos2::new(x, rect.min.y), Pos2::new(x, rect.max.y)], EStroke::new(1.0_f32, col));
            }
            for gz in gz0..=gz1 {
                let y = self.w2s(rect, 0.0, gz as f32 * CELL_SIZE).y;
                let col = if gz % 5 == 0 {
                    Color32::from_rgba_unmultiplied(130, 165, 200, 42)
                } else {
                    Color32::from_rgba_unmultiplied(130, 165, 200, 15)
                };
                painter.line_segment([Pos2::new(rect.min.x, y), Pos2::new(rect.max.x, y)], EStroke::new(1.0_f32, col));
            }
        }

        // Standard Dead Current 240x180m raid district reference frame (non-restrictive guide matching Wherry Quay & Customs scale!)
        let b0 = self.w2s(rect, -120.0, -90.0);
        let b1 = self.w2s(rect, 120.0, 90.0);
        painter.rect_stroke(Rect::from_min_max(b0, b1), 0.0, EStroke::new(1.3_f32, Color32::from_rgba_unmultiplied(56, 232, 158, 75)), egui::StrokeKind::Middle);
        painter.text(
            Pos2::new(b0.x + 6.0, b0.y - 4.0),
            egui::Align2::LEFT_BOTTOM,
            "RAID SCALE REF · 240m × 180m",
            FontId::monospace(9.5),
            Color32::from_rgba_unmultiplied(56, 232, 158, 125),
        );

        // 1B. Topographic Elevation Contour Lines (0.75m intervals, major lines every 1.5m!)
        if p.show_contours && !p.solved.contours.is_empty() {
            let minor = EStroke::new(0.85_f32, Color32::from_rgba_unmultiplied(150, 210, 165, 36));
            let major = EStroke::new(1.35_f32, Color32::from_rgba_unmultiplied(175, 232, 185, 68));
            for &(a, b, is_major) in &p.solved.contours {
                if a[0].max(b[0]) < wx_min || a[0].min(b[0]) > wx_max || a[1].max(b[1]) < wz_min || a[1].min(b[1]) > wz_max {
                    continue;
                }
                painter.line_segment(
                    [self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1])],
                    if is_major { major } else { minor },
                );
            }
            // Show interactive user-sculpted hill / divot / plateau markers
            for tn in &p.scene.terrain_nodes {
                let c = self.w2s(rect, tn.x, tn.z);
                let col = match tn.kind.as_str() {
                    "divot" => Color32::from_rgba_unmultiplied(110, 175, 255, 115),
                    "plateau" => Color32::from_rgba_unmultiplied(245, 205, 110, 115),
                    _ => Color32::from_rgba_unmultiplied(115, 240, 160, 115),
                };
                painter.circle_stroke(c, (tn.radius * self.zoom).max(4.0), EStroke::new(1.4_f32, col));
                painter.circle_filled(c, 3.5, col);
            }
        }

        // 1C. Source Reference Photo Underlay (drawn cleanly beneath roads, zones & buildings!)
        if p.ref_trace.visible_2d
            && matches!(p.ref_trace.mode, RefTraceMode::Underlay | RefTraceMode::UnderlayAndTrace)
        {
            if let Some(tex) = &p.ref_trace.photo_tex {
                let op = if p.ref_trace.mode == RefTraceMode::UnderlayAndTrace {
                    p.ref_trace.opacity_2d * 0.55
                } else {
                    p.ref_trace.opacity_2d
                };
                self.draw_ref_quad(&painter, rect, tex.id(), p.ref_trace, op, true);
            }
        }

        // 2. Closed Ground Zones (Carparks, Yards, Plazas, Gardens, Water)
        let net = &p.solved.road_network;
        for cz in &net.closed_zones {
            if cz.pts.len() < 3 {
                continue;
            }
            let is_sel = matches!(p.selection, Some(Selection::Stroke { uid }) if uid == &cz.uid);
            let spts: Vec<Pos2> = cz.pts.iter().map(|q| self.w2s(rect, q[0], q[1])).collect();
            let c = cz.gt.color;
            // Ear-clipped triangles so even concave zones fill crisply in 2D!
            let fill = Color32::from_rgb(c[0], c[1], c[2]);
            for [a, b, d] in crate::mesh_builder::triangulate_poly_2d(&cz.pts) {
                painter.add(egui::Shape::convex_polygon(
                    vec![self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1]), self.w2s(rect, d[0], d[1])],
                    fill,
                    EStroke::NONE,
                ));
            }
            let stroke = if is_sel {
                EStroke::new(2.2_f32, Color32::from_rgb(56, 232, 158))
            } else {
                EStroke::new(1.0_f32, Color32::from_rgba_unmultiplied(255, 255, 255, 36))
            };
            for i in 0..spts.len() {
                painter.line_segment([spts[i], spts[(i + 1) % spts.len()]], stroke);
            }
        }

        // Open ground strokes (including canals) are separate from both
        // closed lots and roads. Keep the road deck above them at crossings.
        for strip in &net.other_open {
            if strip.pts.len() < 2 || strip.half_w <= 0.0 {
                continue;
            }
            let points: Vec<_> = strip.pts.iter().map(|p| self.w2s(rect, p[0], p[1])).collect();
            let width = (2.0 * strip.half_w * self.zoom).max(1.0);
            let selected = matches!(p.selection, Some(Selection::Stroke { uid }) if uid == &strip.uid);
            if selected || strip.gt.water {
                let edge = if selected { Color32::from_rgb(56, 232, 158) } else { Color32::from_rgb(80, 151, 177) };
                painter.add(egui::Shape::line(points.clone(), EStroke::new(width + if selected { 4.0 } else { 2.0 }, edge)));
            }
            let [r, g, b] = strip.gt.color;
            painter.add(egui::Shape::line(points, EStroke::new(width, Color32::from_rgb(r, g, b))));
        }

        // 3. Roads, Two-Tone Sidewalks & Junctions
        for kr in &net.kerb_runs {
            for i in 0..(kr.inner.len().saturating_sub(1)) {
                if !kr.flags[i] {
                    continue;
                }
                let quad = vec![
                    self.w2s(rect, kr.inner[i][0], kr.inner[i][1]),
                    self.w2s(rect, kr.inner[i + 1][0], kr.inner[i + 1][1]),
                    self.w2s(rect, kr.outer[i + 1][0], kr.outer[i + 1][1]),
                    self.w2s(rect, kr.outer[i][0], kr.outer[i][1]),
                ];
                painter.add(egui::Shape::convex_polygon(quad, Color32::from_rgb(98, 104, 116), EStroke::NONE));
            }
        }
        for r in &net.roads {
            let c = r.gt.color;
            let col = Color32::from_rgb(c[0], c[1], c[2]);
            for i in 0..(r.pts.len().saturating_sub(1)) {
                let quad = vec![
                    self.w2s(rect, r.left_pts[i][0], r.left_pts[i][1]),
                    self.w2s(rect, r.left_pts[i + 1][0], r.left_pts[i + 1][1]),
                    self.w2s(rect, r.right_pts[i + 1][0], r.right_pts[i + 1][1]),
                    self.w2s(rect, r.right_pts[i][0], r.right_pts[i][1]),
                ];
                painter.add(egui::Shape::convex_polygon(quad, col, EStroke::NONE));
                if r.gt.markings && i % 2 == 0 {
                    painter.line_segment(
                        [self.w2s(rect, r.pts[i][0], r.pts[i][1]), self.w2s(rect, r.pts[i + 1][0], r.pts[i + 1][1])],
                        EStroke::new((0.14 * self.zoom).max(1.0), Color32::from_rgba_unmultiplied(210, 215, 224, 140)),
                    );
                }
            }
        }
        for jc in &net.junctions {
            if jc.apron_pts.len() >= 3 {
                let c = Color32::from_rgb(
                    (jc.rgb[0] * 255.0) as u8,
                    (jc.rgb[1] * 255.0) as u8,
                    (jc.rgb[2] * 255.0) as u8,
                );
                let spts: Vec<Pos2> = jc.apron_pts.iter().map(|q| self.w2s(rect, q[0], q[1])).collect();
                painter.add(egui::Shape::convex_polygon(spts, c, EStroke::NONE));
            }
        }

        // 3B. Street-Join Architectural Thresholds (tactile alley mouths, dropped-kerb driveway give-ways, & chamfered path hubs)
        if self.zoom >= 1.8 {
            for ja in &net.join_assets {
                let rx = -ja.dz;
                let rz = ja.dx;
                let wpt = |u: f32, v: f32| self.w2s(rect, ja.cx + rx * u + ja.dx * v, ja.cz + rz * u + ja.dz * v);
                match ja.kind {
                    crate::road_solver::JoinAssetKind::AlleySidewalkMouth => {
                        let hw = ja.half_w;
                        let strip = vec![
                            wpt(-(hw - 0.1), -0.18),
                            wpt(hw - 0.1, -0.18),
                            wpt(hw - 0.1, 0.42),
                            wpt(-(hw - 0.1), 0.42),
                        ];
                        painter.add(egui::Shape::convex_polygon(
                            strip,
                            Color32::from_rgba_unmultiplied(235, 212, 148, 195),
                            EStroke::NONE,
                        ));
                        for &side in &[-1.0f32, 1.0f32] {
                            let bp = wpt(side * (hw - 0.30).max(0.75), 0.72);
                            painter.circle_filled(bp, (0.24 * self.zoom).clamp(1.6, 4.2), Color32::from_rgb(248, 206, 86));
                        }
                    }
                    crate::road_solver::JoinAssetKind::DrivewayCrossover => {
                        let hw = ja.half_w;
                        let cheek = EStroke::new((0.20 * self.zoom).max(1.2), Color32::from_rgb(172, 180, 194));
                        painter.line_segment([wpt(-(hw + 0.2), -1.0), wpt(-(hw + 0.2), 1.0)], cheek);
                        painter.line_segment([wpt(hw + 0.2, -1.0), wpt(hw + 0.2, 1.0)], cheek);
                        let gw_st = EStroke::new((0.15 * self.zoom).max(1.1), Color32::from_rgba_unmultiplied(235, 240, 248, 210));
                        painter.line_segment([wpt(-hw * 0.85, -0.55), wpt(hw * 0.85, -0.55)], gw_st);
                    }
                    crate::road_solver::JoinAssetKind::PathIntersection => {
                        let rad = (ja.half_w * 1.25).clamp(1.5, 2.6);
                        let mut oct = Vec::with_capacity(8);
                        for k in 0..8 {
                            let ang = (k as f32 + 0.5) * std::f32::consts::FRAC_PI_4;
                            oct.push(wpt(ang.cos() * rad, ang.sin() * rad));
                        }
                        painter.add(egui::Shape::convex_polygon(
                            oct,
                            Color32::from_rgba_unmultiplied(116, 122, 134, 215),
                            EStroke::new(0.8_f32, Color32::from_rgba_unmultiplied(64, 70, 82, 160)),
                        ));
                    }
                }
            }
        }

        // 4. Car Park Bay Lines & Gas Station Forecourt Crossovers
        if self.zoom >= 2.2 {
            let st = EStroke::new((0.12 * self.zoom).max(1.0), Color32::from_rgba_unmultiplied(232, 236, 244, 180));
            for bl in &p.solved.urban.bay_lines {
                painter.line_segment([self.w2s(rect, bl.ax, bl.az), self.w2s(rect, bl.bx, bl.bz)], st);
            }
        }
        for co in &p.solved.urban.forecourt_crossovers {
            let cs = co.angle.cos();
            let sn = co.angle.sin();
            let hw = co.width * 0.5;
            let hd = co.depth * 0.5;
            let pt = |lx: f32, lz: f32| self.w2s(rect, co.cx + lx * cs + lz * sn, co.cz - lx * sn + lz * cs);
            let poly = vec![pt(-hw, -hd), pt(hw, -hd), pt(hw, hd), pt(-hw, hd)];
            painter.add(egui::Shape::convex_polygon(poly, Color32::from_rgb(37, 41, 51), EStroke::NONE));
            let cheek = EStroke::new((0.22 * self.zoom).max(1.5), Color32::from_rgb(154, 162, 178));
            painter.line_segment([pt(-hw, -hd), pt(-hw, hd)], cheek);
            painter.line_segment([pt(hw, -hd), pt(hw, hd)], cheek);
            painter.line_segment(
                [pt(-hw * 0.9, -hd * 0.92), pt(hw * 0.9, -hd * 0.92)],
                EStroke::new((0.16 * self.zoom).max(1.4), Color32::from_rgb(255, 209, 102)),
            );
            if self.zoom >= 3.5 {
                let dir = if co.is_in { 1.0f32 } else { -1.0f32 };
                let al = (co.depth * 0.34).min(1.1);
                let arr = EStroke::new((0.16 * self.zoom).max(1.4), Color32::from_rgb(238, 244, 252));
                painter.line_segment([pt(0.0, -dir * al), pt(0.0, dir * al)], arr);
                painter.line_segment([pt(-al * 0.55, dir * al * 0.32), pt(0.0, dir * al)], arr);
                painter.line_segment([pt(al * 0.55, dir * al * 0.32), pt(0.0, dir * al)], arr);
            }
        }

        // 5. Solved Buildings (including rotated off-grid footprints, cross-hatched sealed fillers & forecourts!)
        for b in &p.solved.buildings {
            let wb = b.world_bounds;
            if wb.x1 < wx_min - 8.0 || wb.x0 > wx_max + 8.0 || wb.z1 < wz_min - 8.0 || wb.z0 > wz_max + 8.0 {
                continue;
            }
            let is_sel = matches!(p.selection, Some(Selection::Building { building_id, .. }) if building_id == &b.base_id);
            for c in &b.cells {
                let x0 = c.gx as f32 * CELL_SIZE;
                let z0 = c.gz as f32 * CELL_SIZE;
                let pts = [
                    local_to_world_xf(&b.xform, x0, z0),
                    local_to_world_xf(&b.xform, x0 + CELL_SIZE, z0),
                    local_to_world_xf(&b.xform, x0 + CELL_SIZE, z0 + CELL_SIZE),
                    local_to_world_xf(&b.xform, x0, z0 + CELL_SIZE),
                ];
                let spts: Vec<Pos2> = pts.iter().map(|q| self.w2s(rect, q[0], q[1])).collect();
                let fill = if b.spec.non_accessible {
                    Color32::from_rgba_unmultiplied(76, 82, 98, 165)
                } else if p.show_pathways {
                    let rc = room_color(&c.room_type);
                    Color32::from_rgba_unmultiplied(rc[0], rc[1], rc[2], 70)
                } else {
                    let bc = b.spec.color;
                    Color32::from_rgba_unmultiplied(bc[0], bc[1], bc[2], 105)
                };
                painter.add(egui::Shape::convex_polygon(spts.clone(), fill, EStroke::NONE));
                if b.spec.non_accessible {
                    // Crisp diagonal architectural cross-hatch on sealed filler cells
                    painter.line_segment([spts[0], spts[2]], EStroke::new(1.0_f32, Color32::from_rgba_unmultiplied(180, 192, 210, 80)));
                    painter.line_segment([spts[1], spts[3]], EStroke::new(1.0_f32, Color32::from_rgba_unmultiplied(180, 192, 210, 50)));
                }
            }
            // Exterior walls & doorways
            let w_thick = (0.26 * self.zoom).max(1.8);
            for e in &b.edges {
                let is_h = e.dir.dz != 0;
                let hw = if is_h { CELL_SIZE * 0.5 } else { 0.0 };
                let hd = if is_h { 0.0 } else { CELL_SIZE * 0.5 };
                let p0 = local_to_world_xf(&b.xform, e.wx - hw, e.wz - hd);
                let p1 = local_to_world_xf(&b.xform, e.wx + hw, e.wz + hd);
                let col = if is_sel {
                    Color32::from_rgb(66, 245, 167)
                } else if e.module == "shopfront_window" {
                    Color32::from_rgb(84, 208, 255)
                } else if e.module == "roller_shutter" {
                    Color32::from_rgb(240, 139, 70)
                } else {
                    Color32::from_rgb(b.spec.color[0], b.spec.color[1], b.spec.color[2])
                };
                painter.line_segment([self.w2s(rect, p0[0], p0[1]), self.w2s(rect, p1[0], p1[1])], EStroke::new(w_thick, col));
                if e.has_door {
                    let dm = local_to_world_xf(&b.xform, e.wx, e.wz);
                    painter.circle_filled(self.w2s(rect, dm[0], dm[1]), (0.24 * self.zoom).max(2.6), Color32::from_rgb(56, 232, 158));
                }
            }
            // Gas station forecourt overlay on 2D plan
            if let Some(fc) = &b.forecourt {
                let cs = fc.theta.cos();
                let sn = fc.theta.sin();
                let corners: Vec<Pos2> = [
                    [-fc.cw * 0.5, -fc.cd * 0.5],
                    [fc.cw * 0.5, -fc.cd * 0.5],
                    [fc.cw * 0.5, fc.cd * 0.5],
                    [-fc.cw * 0.5, fc.cd * 0.5],
                ]
                .iter()
                .map(|[u, v]| {
                    let w = local_to_world_xf(&b.xform, fc.cx + u * cs + v * sn, fc.cz - u * sn + v * cs);
                    self.w2s(rect, w[0], w[1])
                })
                .collect();
                painter.add(egui::Shape::convex_polygon(corners.clone(), Color32::from_rgba_unmultiplied(240, 210, 175, 42), EStroke::NONE));
                for i in 0..4 {
                    painter.line_segment([corners[i], corners[(i + 1) % 4]], EStroke::new(1.8_f32, Color32::from_rgb(255, 107, 157)));
                }
                for pump in &fc.pumps {
                    let wp = local_to_world_xf(&b.xform, pump[0], pump[1]);
                    painter.circle_filled(self.w2s(rect, wp[0], wp[1]), 3.5, Color32::from_rgb(56, 232, 158));
                }
            }
            // Building Label
            if self.zoom >= 5.0 {
                let lp = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.z0 - 0.8);
                let txt = if b.spec.non_accessible {
                    format!("{} · SEALED", b.spec.label)
                } else if b.style.max_floors > 1 {
                    format!("{} · {}F", b.spec.label, b.style.max_floors)
                } else {
                    b.spec.label.to_string()
                };
                painter.text(
                    self.w2s(rect, lp[0], lp[1]),
                    egui::Align2::CENTER_BOTTOM,
                    txt,
                    FontId::proportional(10.0),
                    if is_sel { Color32::from_rgb(66, 245, 167) } else { Color32::from_rgb(225, 235, 246) },
                );
            }
            // Rotation handle when selected
            if is_sel && p.tool == Tool::Select {
                let top = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.z0);
                let h = Self::rotate_handle_world(b);
                let ps = self.w2s(rect, top[0], top[1]);
                let hs = self.w2s(rect, h[0], h[1]);
                painter.line_segment([ps, hs], EStroke::new(1.8_f32, Color32::from_rgb(56, 232, 158)));
                painter.circle_filled(hs, 6.0, Color32::from_rgb(14, 22, 33));
                painter.circle_stroke(hs, 6.0, EStroke::new(2.0_f32, Color32::from_rgb(56, 232, 158)));
            }
        }

        // 5B. M22 Flush Flagstone Sidewalk Aprons & Elastic Masonry Party-Wall Wedges!
        for ap in &p.solved.flush_aprons {
            let pts: Vec<Pos2> = ap.quad.iter().map(|q| self.w2s(rect, q[0], q[1])).collect();
            painter.add(egui::Shape::convex_polygon(
                pts,
                Color32::from_rgba_unmultiplied(128, 136, 150, 210),
                EStroke::NONE,
            ));
        }
        for pw in &p.solved.party_wedges {
            let pts: Vec<Pos2> = pw.quad.iter().map(|q| self.w2s(rect, q[0], q[1])).collect();
            painter.add(egui::Shape::convex_polygon(
                pts.clone(),
                Color32::from_rgba_unmultiplied(186, 118, 92, 215),
                EStroke::new(1.2_f32, Color32::from_rgb(220, 156, 122)),
            ));
        }

        // 5C. M3 Exact Door-Anchored Paved Garden Footpaths
        for dp in &p.solved.urban.door_paths {
            painter.line_segment(
                [self.w2s(rect, dp.ax, dp.az), self.w2s(rect, dp.bx, dp.bz)],
                EStroke::new((dp.width * self.zoom).max(2.0), Color32::from_rgba_unmultiplied(156, 164, 178, 220)),
            );
        }

        // 6. M2 Unified Smoothed Walls & Gates (plus bright highlight on any selected user wall spline!)
        for rw in &p.solved.urban.resolved_walls {
            let sp = wall_spec(&rw.wall_type);
            let col = if sp.is_gate {
                Color32::from_rgb(255, 206, 92)
            } else {
                Color32::from_rgb(sp.swatch[0], sp.swatch[1], sp.swatch[2])
            };
            painter.line_segment(
                [self.w2s(rect, rw.ax, rw.az), self.w2s(rect, rw.bx, rw.bz)],
                EStroke::new(((sp.thickness + 0.14) * self.zoom).max(2.2), col),
            );
        }
        if let Some(Selection::Wall { uid }) = &p.selection {
            if let Some(w) = p.scene.walls.iter().find(|x| &x.uid == uid) {
                let sp = wall_spec(&w.wall_type);
                let pts = sample_wall(w, 1.5);
                for i in 1..pts.len() {
                    painter.line_segment(
                        [self.w2s(rect, pts[i - 1][0], pts[i - 1][1]), self.w2s(rect, pts[i][0], pts[i][1])],
                        EStroke::new(((sp.thickness + 0.22) * self.zoom).max(3.2), Color32::from_rgb(66, 245, 167)),
                    );
                }
            }
        }

        // 7. Auto-Props & Placed Props (Woodland Canopies, Understory Scrub, Open Cover, Cars!)
        for ap in &p.solved.urban.auto_props {
            let s = self.w2s(rect, ap.x, ap.z);
            if matches!(ap.asset_id, "ash" | "wind-pine" | "pollard" | "apple" | "snag") {
                let r = (ap.bounds[0] * 0.42 * ap.scale * self.zoom).max(3.6);
                let fill = if ap.asset_id == "wind-pine" {
                    Color32::from_rgba_unmultiplied(44, 128, 88, 165)
                } else if ap.asset_id == "snag" {
                    Color32::from_rgba_unmultiplied(115, 102, 86, 150)
                } else {
                    Color32::from_rgba_unmultiplied(64, 162, 106, 150)
                };
                painter.circle_filled(s, r, fill);
                painter.circle_stroke(s, r, EStroke::new(1.0_f32, Color32::from_rgba_unmultiplied(22, 54, 38, 185)));
            } else if matches!(ap.asset_id, "thorn" | "rushes") {
                let r = (ap.bounds[0] * 0.36 * ap.scale * self.zoom).max(2.4);
                let fill = if ap.asset_id == "rushes" {
                    Color32::from_rgba_unmultiplied(78, 168, 138, 155)
                } else {
                    Color32::from_rgba_unmultiplied(76, 138, 78, 150)
                };
                painter.circle_filled(s, r, fill);
            } else if ap.kind == "open_cover" || ap.kind == "open_understory" {
                let r = (ap.bounds[0].max(ap.bounds[2]) * 0.34 * ap.scale * self.zoom).max(2.6);
                painter.rect_filled(
                    Rect::from_center_size(s, Vec2::splat(r * 1.45)),
                    2.0,
                    Color32::from_rgba_unmultiplied(212, 178, 118, 175),
                );
            } else {
                let r = (ap.bounds[0].max(ap.bounds[2]) * 0.35 * self.zoom).max(3.0);
                painter.rect_filled(Rect::from_center_size(s, Vec2::splat(r * 1.4)), 2.0, Color32::from_rgba_unmultiplied(130, 186, 245, 175));
            }
        }
        // Live Terrain Brush Ring Preview when Terrain Tool is active!
        if p.tool == Tool::Terrain {
            if let Some(sp) = ptr_pos {
                let [wx, wz] = self.s2w(rect, sp);
                let elev = p.solved.terrain.height(wx, wz);
                let bcol = match p.terrain_mode {
                    "divot" => Color32::from_rgb(100, 180, 255),
                    "plateau" => Color32::from_rgb(245, 205, 110),
                    _ => Color32::from_rgb(66, 245, 167),
                };
                painter.circle_stroke(sp, (p.terrain_radius * self.zoom).max(6.0), EStroke::new(1.8_f32, bcol));
                painter.text(
                    Pos2::new(sp.x, sp.y - (p.terrain_radius * self.zoom).max(6.0) - 6.0),
                    egui::Align2::CENTER_BOTTOM,
                    format!("{} · Y {:+.2}m", p.terrain_mode.to_uppercase(), elev),
                    FontId::monospace(10.0),
                    bcol,
                );
            }
        }
        for pr in &p.scene.props {
            let is_sel = matches!(p.selection, Some(Selection::Prop { uid }) if uid == &pr.uid);
            let s = self.w2s(rect, pr.x, pr.z);
            let r = (pr.bounds[0].max(pr.bounds[2]) * 0.38 * pr.scale * self.zoom).max(4.0);
            painter.rect_filled(
                Rect::from_center_size(s, Vec2::splat(r * 1.5)),
                2.0,
                if is_sel { Color32::from_rgb(66, 245, 167) } else { Color32::from_rgb(100, 210, 175) },
            );
        }

        // 7B. Source Reference Blueprint Edge Trace or Photo Overlay (drawn crisp ON TOP of buildings & roads!)
        if p.ref_trace.visible_2d {
            match p.ref_trace.mode {
                RefTraceMode::EdgeTrace | RefTraceMode::UnderlayAndTrace => {
                    if let Some(tex) = &p.ref_trace.trace_tex {
                        self.draw_ref_quad(
                            &painter,
                            rect,
                            tex.id(),
                            p.ref_trace,
                            p.ref_trace.opacity_2d,
                            p.ref_trace.mode == RefTraceMode::EdgeTrace,
                        );
                    }
                }
                RefTraceMode::Overlay => {
                    if let Some(tex) = &p.ref_trace.photo_tex {
                        self.draw_ref_quad(&painter, rect, tex.id(), p.ref_trace, p.ref_trace.opacity_2d, true);
                    }
                }
                RefTraceMode::Underlay => {}
            }
        }

        // 8. Interior Walkable Aisles, Tiered Loot Spots & AI Raider Pathing Overlays!
        if p.show_pathways || p.show_loot {
            for b in &p.solved.buildings {
                if p.show_pathways {
                    for &(a, c) in &b.aisle_segments {
                        painter.line_segment(
                            [self.w2s(rect, a[0], a[1]), self.w2s(rect, c[0], c[1])],
                            EStroke::new(1.5_f32, Color32::from_rgba_unmultiplied(64, 240, 178, 175)),
                        );
                    }
                    if self.zoom >= 5.0 {
                        for ip in &b.interior_props {
                            if ip.is_loot {
                                continue;
                            }
                            let s = self.w2s(rect, ip.wx, ip.wz);
                            let r = (ip.bounds[0].max(ip.bounds[2]) * 0.35 * ip.scale * self.zoom).clamp(2.0, 8.0);
                            painter.rect_filled(
                                Rect::from_center_size(s, Vec2::splat(r * 1.4)),
                                1.5,
                                Color32::from_rgba_unmultiplied(150, 196, 232, 165),
                            );
                        }
                    }
                }
                if p.show_loot {
                    for ip in &b.interior_props {
                        if !ip.is_loot {
                            continue;
                        }
                        let s = self.w2s(rect, ip.wx, ip.wz);
                        let (col, rad) = match ip.loot_tier {
                            1 => (Color32::from_rgb(255, 212, 66), 4.0_f32),
                            2 => (Color32::from_rgb(84, 212, 255), 3.2_f32),
                            _ => (Color32::from_rgb(132, 224, 152), 2.6_f32),
                        };
                        painter.circle_filled(s, rad, col);
                        painter.circle_stroke(s, rad, EStroke::new(1.0_f32, Color32::from_rgb(14, 18, 26)));
                    }
                }
            }
            if p.show_loot {
                for pr in &p.scene.props {
                    if pr.source == "container" {
                        let s = self.w2s(rect, pr.x, pr.z);
                        painter.circle_filled(s, 4.2, Color32::from_rgb(255, 188, 56));
                        painter.circle_stroke(s, 4.2, EStroke::new(1.2_f32, Color32::from_rgb(14, 18, 26)));
                    }
                }
            }
        }

        if p.show_raiders {
            for rt in &p.solved.raider_routes {
                if rt.waypoints.len() < 2 {
                    continue;
                }
                let col = Color32::from_rgb(rt.color[0], rt.color[1], rt.color[2]);
                let bg = Color32::from_rgba_unmultiplied(12, 16, 24, 190);
                for i in 1..rt.waypoints.len() {
                    let a = self.w2s(rect, rt.waypoints[i - 1][0], rt.waypoints[i - 1][1]);
                    let b = self.w2s(rect, rt.waypoints[i][0], rt.waypoints[i][1]);
                    painter.line_segment([a, b], EStroke::new(4.0_f32, bg));
                    painter.line_segment([a, b], EStroke::new(2.2_f32, col));
                    // Directional chevron every 3rd segment
                    if i % 3 == 1 {
                        let dir = (b - a).normalized();
                        if dir.length_sq() > 0.1 {
                            let mid = a + (b - a) * 0.55;
                            let perp = Vec2::new(-dir.y, dir.x);
                            painter.line_segment([mid, mid - dir * 6.5 + perp * 4.2], EStroke::new(2.0_f32, col));
                            painter.line_segment([mid, mid - dir * 6.5 - perp * 4.2], EStroke::new(2.0_f32, col));
                        }
                    }
                }
                if let Some(p0) = rt.waypoints.first() {
                    let s0 = self.w2s(rect, p0[0], p0[1]);
                    painter.circle_filled(s0, 5.0, col);
                }
            }
        }

        // 8B. Raid Markers
        for m in &p.scene.markers {
            let mc = marker_color(&m.kind);
            let col = Color32::from_rgb(mc[0], mc[1], mc[2]);
            let s = self.w2s(rect, m.x, m.z);
            painter.circle_filled(s, 4.5, col);
            if self.zoom >= 4.0 && !m.label.is_empty() {
                painter.text(Pos2::new(s.x, s.y - 7.0), egui::Align2::CENTER_BOTTOM, &m.label, FontId::proportional(9.5), col);
            }
        }

        // 9. Named Districts & Selectable Editable Zone Boundaries Overlay!
        if p.show_districts {
            for d in &p.scene.districts {
                if d.points.len() < 3 {
                    continue;
                }
                let is_sel = matches!(p.selection, Some(Selection::District { id }) if id == &d.id);
                let rgb = crate::catalogue::parse_hex_color(&d.color);
                let col = if is_sel { Color32::from_rgb(255, 228, 92) } else { Color32::from_rgb(rgb[0], rgb[1], rgb[2]) };
                let spts: Vec<Pos2> = d.points.iter().map(|q| self.w2s(rect, q.x, q.z)).collect();
                if is_sel {
                    let raw2: Vec<[f32; 2]> = d.points.iter().map(|q| [q.x, q.z]).collect();
                    let fill = Color32::from_rgba_unmultiplied(rgb[0], rgb[1], rgb[2], 32);
                    for [a, b, c] in crate::mesh_builder::triangulate_poly_2d(&raw2) {
                        painter.add(egui::Shape::convex_polygon(
                            vec![self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1]), self.w2s(rect, c[0], c[1])],
                            fill,
                            EStroke::NONE,
                        ));
                    }
                }
                let ew = if is_sel { 3.0_f32 } else { 1.8_f32 };
                let ec = if is_sel { col } else { Color32::from_rgba_unmultiplied(rgb[0], rgb[1], rgb[2], 195) };
                for i in 0..spts.len() {
                    painter.line_segment([spts[i], spts[(i + 1) % spts.len()]], EStroke::new(ew, ec));
                }
                let cx = d.points.iter().map(|q| q.x).sum::<f32>() / d.points.len() as f32;
                let z_min = d.points.iter().map(|q| q.z).fold(f32::INFINITY, f32::min);
                let lbl = if is_sel {
                    format!("★ {} · {} ({})", d.code, d.name, d.sub)
                } else {
                    format!("{} · {}", d.code, d.name)
                };
                let pill_c = self.w2s(rect, cx, z_min + 2.5);
                let pill = Rect::from_center_size(pill_c, Vec2::new(lbl.len() as f32 * 6.3 + 12.0, 17.0));
                painter.rect_filled(pill, 3.5, Color32::from_rgba_unmultiplied(12, 18, 26, if is_sel { 235 } else { 185 }));
                painter.rect_stroke(pill, 3.5, EStroke::new(if is_sel { 1.6_f32 } else { 1.0_f32 }, ec), egui::StrokeKind::Middle);
                painter.text(pill_c, egui::Align2::CENTER_CENTER, lbl, FontId::monospace(10.0), col);
            }
        }

        // 10. Selected District / Polygon / Road / Wall Vertex & Cubic Bezier Curve Edit Handles!
        if let Some(Selection::District { id }) = p.selection {
            if let Some(d) = p.scene.districts.iter().find(|x| &x.id == id) {
                let pts = &d.points;
                if pts.len() >= 3 {
                    for i in 0..pts.len() {
                        let a = pts[i];
                        let b = pts[(i + 1) % pts.len()];
                        let ms = self.w2s(rect, (a.x + b.x) * 0.5, (a.z + b.z) * 0.5);
                        painter.circle_filled(ms, 4.5, Color32::from_rgba_unmultiplied(255, 224, 92, 85));
                        painter.circle_stroke(ms, 4.5, EStroke::new(1.2_f32, Color32::from_rgb(255, 224, 92)));
                    }
                    for pt in pts {
                        let ps = self.w2s(rect, pt.x, pt.z);
                        painter.rect_filled(Rect::from_center_size(ps, Vec2::splat(9.0)), 1.5, Color32::from_rgb(255, 224, 92));
                        painter.rect_stroke(Rect::from_center_size(ps, Vec2::splat(9.0)), 1.5, EStroke::new(1.2_f32, Color32::from_rgb(16, 22, 30)), egui::StrokeKind::Middle);
                    }
                }
            }
        } else if let Some(Selection::Stroke { uid }) = p.selection {
            let hov_w = ptr_pos.map(|_| self.pointer_world);
            if let Some(st) = p.scene.strokes.iter().find(|x| &x.uid == uid) {
                if let Some(nodes) = &st.nodes {
                    draw_bezier_handles(&painter, |x, z| self.w2s(rect, x, z), nodes, st.closed, hov_w, self.zoom);
                    draw_spline_hint_pill(&painter, rect, true);
                } else if let Some(pts) = &st.points {
                    draw_poly_handles(&painter, |x, z| self.w2s(rect, x, z), pts, st.closed, hov_w, self.zoom);
                    draw_spline_hint_pill(&painter, rect, false);
                }
            }
        } else if let Some(Selection::Wall { uid }) = p.selection {
            let hov_w = ptr_pos.map(|_| self.pointer_world);
            if let Some(w) = p.scene.walls.iter().find(|x| &x.uid == uid) {
                if let Some(nodes) = &w.nodes {
                    draw_bezier_handles(&painter, |x, z| self.w2s(rect, x, z), nodes, false, hov_w, self.zoom);
                    draw_spline_hint_pill(&painter, rect, true);
                } else if let Some(pts) = &w.points {
                    draw_poly_handles(&painter, |x, z| self.w2s(rect, x, z), pts, false, hov_w, self.zoom);
                    draw_spline_hint_pill(&painter, rect, false);
                }
            }
        }

        // 11. In-Progress Click-Drag Building Shape & Freehand Smooth Curve Live Previews!
        if let Some(drag) = &self.drag {
            match drag {
                DragOp::PaintBuildBrush { cells, .. } => {
                    let sp = building_spec(p.active_building_type);
                    draw_build_cells_preview(&painter, |x, z| self.w2s(rect, x, z), cells, sp.color, sp.label, self.pointer_world);
                }
                DragOp::PaintBuildBox { start_cell, cur_cell } => {
                    let cells = rect_cells(*start_cell, *cur_cell);
                    let sp = building_spec(p.active_building_type);
                    draw_build_cells_preview(&painter, |x, z| self.w2s(rect, x, z), &cells, sp.color, sp.label, self.pointer_world);
                }
                DragOp::PaintBuildLasso { raw_pts } => {
                    let cells = lasso_cells(raw_pts);
                    let sp = building_spec(p.active_building_type);
                    draw_build_cells_preview(&painter, |x, z| self.w2s(rect, x, z), &cells, sp.color, sp.label, self.pointer_world);
                    for i in 1..raw_pts.len() {
                        painter.line_segment(
                            [self.w2s(rect, raw_pts[i - 1][0], raw_pts[i - 1][1]), self.w2s(rect, raw_pts[i][0], raw_pts[i][1])],
                            EStroke::new(2.0_f32, Color32::from_rgb(255, 224, 102)),
                        );
                    }
                    if raw_pts.len() >= 3 {
                        painter.line_segment(
                            [self.w2s(rect, raw_pts.last().unwrap()[0], raw_pts.last().unwrap()[1]), self.w2s(rect, raw_pts[0][0], raw_pts[0][1])],
                            EStroke::new(1.4_f32, Color32::from_rgba_unmultiplied(255, 224, 102, 140)),
                        );
                    }
                }
                DragOp::PaintZoneLasso { raw_pts } => {
                    let [cr, cg, cb] = p.zone_fill_cfg.plot_type.color_rgb();
                    // Faint raw hand gesture trace underneath
                    for i in 1..raw_pts.len() {
                        painter.line_segment(
                            [self.w2s(rect, raw_pts[i - 1][0], raw_pts[i - 1][1]), self.w2s(rect, raw_pts[i][0], raw_pts[i][1])],
                            EStroke::new(1.1_f32, Color32::from_rgba_unmultiplied(cr, cg, cb, 75)),
                        );
                    }
                    let (snapped, snap_hits) = if raw_pts.len() >= 3 {
                        snap_and_simplify_zone_polygon(raw_pts, p.solved, 8.5)
                    } else {
                        (raw_pts.clone(), 0)
                    };
                    draw_zone_fill_preview(
                        &painter,
                        |x, z| self.w2s(rect, x, z),
                        &snapped,
                        [cr, cg, cb],
                        p.zone_fill_cfg.plot_type.label(),
                        snap_hits > 0,
                        self.pointer_world,
                    );
                }
                DragOp::PaintZoneBox { start_w, cur_w } => {
                    let [cr, cg, cb] = p.zone_fill_cfg.plot_type.color_rgb();
                    let x0 = start_w[0].min(cur_w[0]);
                    let x1 = start_w[0].max(cur_w[0]);
                    let z0 = start_w[1].min(cur_w[1]);
                    let z1 = start_w[1].max(cur_w[1]);
                    let raw_box = [[x0, z0], [x1, z0], [x1, z1], [x0, z1]];
                    let (snapped, snap_hits) = snap_and_simplify_zone_polygon(&raw_box, p.solved, 8.5);
                    draw_zone_fill_preview(
                        &painter,
                        |x, z| self.w2s(rect, x, z),
                        &snapped,
                        [cr, cg, cb],
                        p.zone_fill_cfg.plot_type.label(),
                        snap_hits > 0,
                        self.pointer_world,
                    );
                }
                DragOp::PaintRoomBrush { cells, .. } => {
                    let rc = room_color(p.active_room_type);
                    draw_build_cells_preview(&painter, |x, z| self.w2s(rect, x, z), cells, rc, p.active_room_type, self.pointer_world);
                }
                DragOp::FreehandCurve { raw_pts, target, start_snap, end_snap, continue_target } => {
                    // 1) Faint raw gesture guideline
                    for i in 1..raw_pts.len() {
                        painter.line_segment(
                            [self.w2s(rect, raw_pts[i - 1][0], raw_pts[i - 1][1]), self.w2s(rect, raw_pts[i][0], raw_pts[i][1])],
                            EStroke::new(1.2_f32, Color32::from_rgba_unmultiplied(160, 195, 220, 85)),
                        );
                    }
                    // 2) Live fitted smooth Cubic Bezier road ribbon OR road-snapped simplified closed zone preview!
                    if raw_pts.len() >= 2 {
                        let closed = continue_target.is_none() && *target == FreehandTarget::Pen && p.pen_closed && raw_pts.len() >= 3;
                        if closed {
                            let gt = ground_spec(p.active_ground_type);
                            let (snapped, snap_hits) = snap_and_simplify_zone_polygon(raw_pts, p.solved, 8.5);
                            draw_zone_fill_preview(
                                &painter,
                                |x, z| self.w2s(rect, x, z),
                                &snapped,
                                gt.color,
                                gt.label,
                                snap_hits > 0,
                                self.pointer_world,
                            );
                        } else {
                        let nodes = smooth_freehand_to_bezier(raw_pts, p.curve_smooth, false);
                        let curve = sample_bezier_nodes(&nodes, false, 1.4);
                        if curve.len() >= 2 {
                            let width_m = if let Some(ct) = continue_target {
                                ct.width_m
                            } else {
                                match target {
                                    FreehandTarget::Pen => p.road_width_override.unwrap_or_else(|| ground_spec(p.active_ground_type).width),
                                    FreehandTarget::GuideSpline => p.draft_spline_width,
                                    FreehandTarget::Wall => 0.9,
                                }
                            };
                            let hw = width_m * 0.5;
                            let rib_col = if let Some(ct) = continue_target {
                                Color32::from_rgba_unmultiplied(ct.color[0], ct.color[1], ct.color[2], 210)
                            } else {
                                match target {
                                    FreehandTarget::Wall => {
                                        let ws = wall_spec(p.active_wall_type);
                                        Color32::from_rgba_unmultiplied(ws.swatch[0], ws.swatch[1], ws.swatch[2], 210)
                                    }
                                    _ => Color32::from_rgba_unmultiplied(54, 68, 86, 175),
                                }
                            };
                            for i in 1..curve.len() {
                                let a = curve[i - 1];
                                let b = curve[i];
                                let dx = b[0] - a[0];
                                let dz = b[1] - a[1];
                                let l = dx.hypot(dz).max(1e-4);
                                let nx = -dz / l * hw;
                                let nz = dx / l * hw;
                                if width_m >= 1.5 {
                                    let q = vec![
                                        self.w2s(rect, a[0] + nx, a[1] + nz),
                                        self.w2s(rect, b[0] + nx, b[1] + nz),
                                        self.w2s(rect, b[0] - nx, b[1] - nz),
                                        self.w2s(rect, a[0] - nx, a[1] - nz),
                                    ];
                                    painter.add(egui::Shape::convex_polygon(q, rib_col, EStroke::NONE));
                                    painter.line_segment(
                                        [self.w2s(rect, a[0] + nx, a[1] + nz), self.w2s(rect, b[0] + nx, b[1] + nz)],
                                        EStroke::new(1.3_f32, Color32::from_rgba_unmultiplied(185, 225, 245, 190)),
                                    );
                                    painter.line_segment(
                                        [self.w2s(rect, a[0] - nx, a[1] - nz), self.w2s(rect, b[0] - nx, b[1] - nz)],
                                        EStroke::new(1.3_f32, Color32::from_rgba_unmultiplied(185, 225, 245, 190)),
                                    );
                                }
                                painter.line_segment(
                                    [self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1])],
                                    EStroke::new(2.4_f32, Color32::from_rgb(76, 238, 255)),
                                );
                            }
                        }
                        // Draw fitted Bezier anchor knots + live length pill
                        for nd in &nodes {
                            painter.circle_filled(self.w2s(rect, nd.x, nd.z), 3.6, Color32::from_rgb(56, 232, 158));
                        }
                        let len_m = poly_len_2d(&curve);
                        let tip = self.w2s(rect, self.pointer_world[0], self.pointer_world[1]);
                        let lbl = if let Some(ct) = continue_target {
                            format!("↳ Continuing {} · {:.1}m · {} anchors", ct.label, len_m, nodes.len())
                        } else {
                            format!("{:.1}m · {} anchors (Smooth Curve)", len_m, nodes.len())
                        };
                        let pill = Rect::from_min_size(Pos2::new(tip.x + 12.0, tip.y - 24.0), Vec2::new(lbl.len() as f32 * 6.4 + 14.0, 20.0));
                        painter.rect_filled(pill, 4.0, Color32::from_rgba_unmultiplied(12, 18, 26, 225));
                        painter.rect_stroke(pill, 4.0, EStroke::new(1.2_f32, Color32::from_rgb(76, 238, 255)), egui::StrokeKind::Middle);
                        painter.text(pill.center(), egui::Align2::CENTER_CENTER, lbl, FontId::monospace(10.0), Color32::from_rgb(215, 248, 255));
                        }
                    }
                    // 3) Glowing magnet-snap indicators on start/end road joins!
                    for snap in [start_snap, end_snap].into_iter().flatten() {
                        let sp = self.w2s(rect, snap[0], snap[1]);
                        painter.circle_stroke(sp, 9.5, EStroke::new(2.2_f32, Color32::from_rgb(56, 242, 175)));
                        painter.circle_filled(sp, 4.0, Color32::from_rgb(56, 242, 175));
                        painter.text(Pos2::new(sp.x, sp.y - 13.0), egui::Align2::CENTER_BOTTOM, "SNAP JOIN", FontId::monospace(9.5), Color32::from_rgb(56, 242, 175));
                    }
                }
                _ => {}
            }
        }
        // Hover brush footprint preview for Build / Erase so the user always sees their exact 3m cell footprint!
        if self.drag.is_none() && response.hovered() && matches!(p.tool, Tool::Build | Tool::Erase) && p.trace_preview.is_none() {
            let hgx = (self.pointer_world[0] / CELL_SIZE).floor() as i32;
            let hgz = (self.pointer_world[1] / CELL_SIZE).floor() as i32;
            let mut hcells = Vec::new();
            stamp_brush_cells(&mut hcells, (hgx, hgz), p.build_brush_size);
            let col = if p.tool == Tool::Erase {
                Color32::from_rgba_unmultiplied(245, 92, 92, 120)
            } else {
                let c = building_spec(p.active_building_type).color;
                Color32::from_rgba_unmultiplied(c[0], c[1], c[2], 95)
            };
            for (cx, cz) in hcells {
                let p0 = self.w2s(rect, cx as f32 * CELL_SIZE, cz as f32 * CELL_SIZE);
                let p1 = self.w2s(rect, (cx + 1) as f32 * CELL_SIZE, (cz + 1) as f32 * CELL_SIZE);
                painter.rect_stroke(Rect::from_min_max(p0, p1), 0.0, EStroke::new(1.6_f32, col), egui::StrokeKind::Middle);
            }
        }

        // Hover endpoint continue-spline indicator for Pen (open) / Walls!
        if self.drag.is_none()
            && self.draft_pts.is_empty()
            && response.hovered()
            && p.trace_preview.is_none()
            && ((p.tool == Tool::Pen && !p.pen_closed) || p.tool == Tool::Walls)
        {
            let ep_tol = (13.0 / self.zoom).max(1.15);
            if let Some(hit) = find_spline_endpoint_hit(
                self.pointer_world[0],
                self.pointer_world[1],
                ep_tol,
                p.tool,
                p.pen_closed,
                p.scene,
                p.solved,
            ) {
                let (anc, lbl) = match &hit {
                    EndpointHit::Existing(ct) => (ct.anchor, ct.label.as_str()),
                    EndpointHit::AutoWall { anchor, label, .. } => (*anchor, label.as_str()),
                };
                let sp = self.w2s(rect, anc[0], anc[1]);
                let ring_col = Color32::from_rgb(66, 245, 195);
                painter.circle_stroke(sp, 10.0, EStroke::new(2.2_f32, ring_col));
                painter.circle_filled(sp, 4.2, ring_col);
                let tag = format!("↳ Continue {}", lbl);
                let pill = Rect::from_center_size(
                    Pos2::new(sp.x, sp.y - 20.0),
                    Vec2::new(tag.len() as f32 * 6.2 + 14.0, 18.0),
                );
                painter.rect_filled(pill, 4.0, Color32::from_rgba_unmultiplied(10, 18, 28, 232));
                painter.rect_stroke(pill, 4.0, EStroke::new(1.1_f32, ring_col), egui::StrokeKind::Inside);
                painter.text(pill.center(), egui::Align2::CENTER_CENTER, tag, FontId::monospace(9.5), ring_col);
            }
        }

        // 11. In-Progress Click-Placed Straight-Line Area / Wall / Pen Draft Preview
        if !self.draft_pts.is_empty() {
            let is_area_draft = self.continue_target.is_none() && (p.tool == Tool::ZoneFill || (p.tool == Tool::Pen && p.pen_closed));
            let col = if let Some(ct) = &self.continue_target {
                Color32::from_rgb(ct.color[0].max(90), ct.color[1].max(200), ct.color[2].max(175))
            } else if p.tool == Tool::ZoneFill {
                Color32::from_rgb(255, 224, 92)
            } else {
                Color32::from_rgb(56, 232, 158)
            };
            for i in 1..self.draft_pts.len() {
                painter.line_segment(
                    [self.w2s(rect, self.draft_pts[i - 1].x, self.draft_pts[i - 1].z), self.w2s(rect, self.draft_pts[i].x, self.draft_pts[i].z)],
                    EStroke::new(2.4_f32, col),
                );
            }
            let last = *self.draft_pts.last().unwrap();
            let cur_s = self.w2s(rect, self.pointer_world[0], self.pointer_world[1]);
            painter.line_segment(
                [self.w2s(rect, last.x, last.z), cur_s],
                EStroke::new(1.8_f32, Color32::from_rgba_unmultiplied(col.r(), col.g(), col.b(), 195)),
            );
            // Closing rubber-band preview line back to start vertex when drawing a closed area!
            let first = self.draft_pts[0];
            let first_s = self.w2s(rect, first.x, first.z);
            if is_area_draft && self.draft_pts.len() >= 2 {
                painter.line_segment(
                    [cur_s, first_s],
                    EStroke::new(1.2_f32, Color32::from_rgba_unmultiplied(col.r(), col.g(), col.b(), 110)),
                );
            }
            let tol_close = (13.0 / self.zoom).max(1.1);
            let near_start = is_area_draft
                && self.draft_pts.len() >= 3
                && (self.pointer_world[0] - first.x).hypot(self.pointer_world[1] - first.z) < tol_close;
            for (vi, pt) in self.draft_pts.iter().enumerate() {
                let ps = self.w2s(rect, pt.x, pt.z);
                if vi == 0 && near_start {
                    painter.circle_stroke(ps, 9.0, EStroke::new(2.0_f32, Color32::from_rgb(56, 232, 158)));
                }
                painter.rect_filled(Rect::from_center_size(ps, Vec2::splat(7.5)), 1.2, col);
                painter.rect_stroke(Rect::from_center_size(ps, Vec2::splat(7.5)), 1.2, EStroke::new(1.2_f32, Color32::WHITE), egui::StrokeKind::Middle);
            }
            let tip = if let Some(ct) = &self.continue_target {
                let added = self.draft_pts.len().saturating_sub(1);
                format!(
                    "↳ Continuing {} (+{} pts) · Click / Shift+Click to extend · Dbl-Click / Enter to finish · Backspace=undo · Esc=cancel",
                    ct.label, added
                )
            } else if is_area_draft {
                format!(
                    "⬠ Straight Area ({} pts) · Click / Shift+Click to add corner · Click start / Dbl-Click / Enter to close & fill · Backspace=undo · Esc=cancel",
                    self.draft_pts.len()
                )
            } else {
                format!(
                    "╱ Straight Line ({} pts) · Click / Shift+Click to add · Dbl-Click / Enter to finish · Backspace=undo · Esc=cancel",
                    self.draft_pts.len()
                )
            };
            let pill = Rect::from_center_size(
                Pos2::new(rect.center().x, rect.bottom() - 16.0),
                Vec2::new((rect.width() - 28.0).min(780.0), 20.0),
            );
            painter.rect_filled(pill, 4.0, Color32::from_rgba_unmultiplied(12, 18, 28, 225));
            painter.rect_stroke(pill, 4.0, EStroke::new(1.0_f32, col), egui::StrokeKind::Inside);
            painter.text(pill.center(), egui::Align2::CENTER_CENTER, tip, FontId::monospace(9.5), col);
        }

        // 11A-0. Crisp 1:1 Dark Blueprint OpenStreetMap Vector Underlay (real buildings, parks, water & surrounding roads!)
        if let Some(osm) = p.osm_map.as_deref() {
            if osm.visible_underlay {
                // Water & Park context polygons
                for z in &osm.zones {
                    if z.pts.len() < 3 || !matches!(z.kind, "water" | "park" | "carpark") {
                        continue;
                    }
                    let fill = match z.kind {
                        "water" => Color32::from_rgba_unmultiplied(26, 98, 152, 95),
                        "park" => Color32::from_rgba_unmultiplied(36, 98, 62, 62),
                        _ => Color32::from_rgba_unmultiplied(46, 72, 82, 48),
                    };
                    let wpts: Vec<[f32; 2]> = z.pts.iter().map(|q| osm.to_world(q[0], q[1])).collect();
                    for [a, b, c] in crate::mesh_builder::triangulate_poly_2d(&wpts) {
                        painter.add(egui::Shape::convex_polygon(
                            vec![self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1]), self.w2s(rect, c[0], c[1])],
                            fill,
                            EStroke::NONE,
                        ));
                    }
                }
                // Faint surrounding OSM roads (so you see where streets continue outside the level boundary!)
                let r_ghost = EStroke::new(1.5_f32, Color32::from_rgba_unmultiplied(110, 155, 190, 80));
                for r in &osm.roads {
                    if r.is_footpath || r.pts.len() < 2 {
                        continue;
                    }
                    for i in 1..r.pts.len() {
                        let a = osm.to_world(r.pts[i - 1][0], r.pts[i - 1][1]);
                        let b = osm.to_world(r.pts[i][0], r.pts[i][1]);
                        painter.line_segment([self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1])], r_ghost);
                    }
                }
                // Ghosted real OSM building footprints (crystal-clear guide showing where real buildings sit!)
                let ob_fill = Color32::from_rgba_unmultiplied(128, 156, 188, 48);
                let ob_edge = EStroke::new(1.0_f32, Color32::from_rgba_unmultiplied(150, 182, 214, 110));
                for b in &osm.buildings {
                    if b.pts.len() < 3 {
                        continue;
                    }
                    let wpts: Vec<[f32; 2]> = b.pts.iter().map(|q| osm.to_world(q[0], q[1])).collect();
                    for [a, bp, c] in crate::mesh_builder::triangulate_poly_2d(&wpts) {
                        painter.add(egui::Shape::convex_polygon(
                            vec![self.w2s(rect, a[0], a[1]), self.w2s(rect, bp[0], bp[1]), self.w2s(rect, c[0], c[1])],
                            ob_fill,
                            EStroke::NONE,
                        ));
                    }
                    let spts: Vec<Pos2> = wpts.iter().map(|q| self.w2s(rect, q[0], q[1])).collect();
                    for i in 0..spts.len() {
                        painter.line_segment([spts[i], spts[(i + 1) % spts.len()]], ob_edge);
                    }
                }
            }
        }

        // 11A. Clean 3-Layer Live Guide: Road Splines With Width -> Clickable City-Block Plots -> Packed Buildings & Courtyards!
        if let Some(tp) = p.trace_preview.as_deref() {
            // 1) Clickable City-Block Plots (crisp parcel borders — NO blinding white wash-out!)
            for plot in &tp.plots {
                if plot.pts.len() < 3 {
                    continue;
                }
                let is_sel = p.selected_plot_id == Some(plot.id);
                let [cr, cg, cb] = plot.plot_type.color_rgb();
                let p_fill = if is_sel {
                    Color32::from_rgba_unmultiplied(cr, cg, cb, 40)
                } else {
                    Color32::from_rgba_unmultiplied(cr, cg, cb, 12)
                };
                let p_edge = if is_sel {
                    Color32::from_rgb(255, 228, 86)
                } else {
                    Color32::from_rgba_unmultiplied(cr, cg, cb, 210)
                };
                let edge_w = if is_sel { 3.2_f32 } else { 1.6_f32 };
                for [a, b, c] in crate::mesh_builder::triangulate_poly_2d(&plot.pts) {
                    painter.add(egui::Shape::convex_polygon(
                        vec![self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1]), self.w2s(rect, c[0], c[1])],
                        p_fill,
                        EStroke::NONE,
                    ));
                }
                let spts: Vec<Pos2> = plot.pts.iter().map(|q| self.w2s(rect, q[0], q[1])).collect();
                for i in 0..spts.len() {
                    painter.line_segment([spts[i], spts[(i + 1) % spts.len()]], EStroke::new(edge_w, p_edge));
                }
            }

            // 2) Interior Courtyards, Gardens, Car Parks, Industrial Yards, Parks & Water Zones
            for z in &tp.zones {
                if z.pts.len() < 3 {
                    continue;
                }
                let (fill, stroke, tag) = match z.kind {
                    "water" => (
                        Color32::from_rgba_unmultiplied(36, 155, 235, 85),
                        Color32::from_rgb(76, 205, 255),
                        "WATER",
                    ),
                    "park" => (
                        Color32::from_rgba_unmultiplied(54, 195, 112, 34),
                        Color32::from_rgb(78, 228, 138),
                        "PARK",
                    ),
                    "garden" => (
                        Color32::from_rgba_unmultiplied(92, 204, 88, 24),
                        Color32::from_rgb(122, 228, 114),
                        "GARDEN",
                    ),
                    "dock_apron" => (
                        Color32::from_rgba_unmultiplied(64, 198, 206, 36),
                        Color32::from_rgb(76, 224, 232),
                        "DOCK QUAY",
                    ),
                    "industrial_yard" => (
                        Color32::from_rgba_unmultiplied(72, 92, 118, 28),
                        Color32::from_rgb(148, 182, 218),
                        "YARD",
                    ),
                    "carpark" => (
                        Color32::from_rgba_unmultiplied(36, 192, 140, 28),
                        Color32::from_rgb(56, 232, 168),
                        "CAR PARK",
                    ),
                    _ => (
                        Color32::from_rgba_unmultiplied(128, 224, 72, 24),
                        Color32::from_rgb(154, 245, 96),
                        "COURTYARD",
                    ),
                };
                for [a, b, c] in crate::mesh_builder::triangulate_poly_2d(&z.pts) {
                    painter.add(egui::Shape::convex_polygon(
                        vec![self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1]), self.w2s(rect, c[0], c[1])],
                        fill,
                        EStroke::NONE,
                    ));
                }
                let spts: Vec<Pos2> = z.pts.iter().map(|q| self.w2s(rect, q[0], q[1])).collect();
                for i in 0..spts.len() {
                    painter.line_segment([spts[i], spts[(i + 1) % spts.len()]], EStroke::new(1.4_f32, stroke));
                }
                if self.zoom >= 2.8 {
                    let cx = z.pts.iter().map(|q| q[0]).sum::<f32>() / z.pts.len() as f32;
                    let cz = z.pts.iter().map(|q| q[1]).sum::<f32>() / z.pts.len() as f32;
                    painter.text(
                        self.w2s(rect, cx, cz),
                        egui::Align2::CENTER_CENTER,
                        tag,
                        FontId::monospace(8.5),
                        stroke,
                    );
                }
            }

            // 3) Sleek Dark-Asphalt Road Splines With Width (crisp cyan kerb rails + centerline — never blurry sausages!)
            for r in &tp.roads {
                if r.pts.len() < 2 {
                    continue;
                }
                let hw = r.width_m * 0.5;
                let band_col = if r.is_major {
                    Color32::from_rgba_unmultiplied(18, 28, 42, 185)
                } else {
                    Color32::from_rgba_unmultiplied(24, 36, 52, 165)
                };
                let edge_col = if r.is_major {
                    Color32::from_rgb(72, 232, 255)
                } else {
                    Color32::from_rgba_unmultiplied(98, 212, 240, 215)
                };
                for pt in &r.pts {
                    let spt = self.w2s(rect, pt[0], pt[1]);
                    painter.circle_filled(spt, (hw * self.zoom).max(2.0), band_col);
                }
                for i in 1..r.pts.len() {
                    let a = r.pts[i - 1];
                    let b = r.pts[i];
                    let mut dx = b[0] - a[0];
                    let mut dz = b[1] - a[1];
                    let l = dx.hypot(dz).max(1e-5);
                    dx /= l;
                    dz /= l;
                    let nx = -dz * hw;
                    let nz = dx * hw;
                    let q = vec![
                        self.w2s(rect, a[0] - nx, a[1] - nz),
                        self.w2s(rect, b[0] - nx, b[1] - nz),
                        self.w2s(rect, b[0] + nx, b[1] + nz),
                        self.w2s(rect, a[0] + nx, a[1] + nz),
                    ];
                    painter.add(egui::Shape::convex_polygon(q.clone(), band_col, EStroke::NONE));
                    painter.line_segment([q[0], q[1]], EStroke::new(1.5_f32, edge_col));
                    painter.line_segment([q[3], q[2]], EStroke::new(1.5_f32, edge_col));
                    painter.line_segment(
                        [self.w2s(rect, a[0], a[1]), self.w2s(rect, b[0], b[1])],
                        EStroke::new(
                            if r.is_major { 1.4_f32 } else { 1.0_f32 },
                            Color32::from_rgba_unmultiplied(150, 240, 255, 160),
                        ),
                    );
                }
                if p.edit_splines_active {
                    for i in 1..r.pts.len() {
                        let a = r.pts[i - 1];
                        let b = r.pts[i];
                        let ms = self.w2s(rect, (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5);
                        painter.circle_filled(ms, 4.2, Color32::from_rgba_unmultiplied(56, 232, 158, 210));
                    }
                    for pt in &r.pts {
                        let spt = self.w2s(rect, pt[0], pt[1]);
                        painter.circle_filled(spt, 5.0, Color32::WHITE);
                        painter.circle_stroke(spt, 5.0, EStroke::new(2.0_f32, Color32::from_rgb(20, 150, 220)));
                    }
                } else if !r.name.is_empty() && self.zoom >= 2.2 {
                    let mid = r.pts[r.pts.len() / 2];
                    painter.text(
                        self.w2s(rect, mid[0], mid[1]),
                        egui::Align2::CENTER_CENTER,
                        &r.name,
                        FontId::monospace(9.0),
                        Color32::from_rgba_unmultiplied(190, 242, 255, 215),
                    );
                }
            }

            // 4) High-Contrast Architectural Packed Buildings (crisp dark ink border + bright street-front bar!)
            for b in &tp.buildings {
                let is_sel = p.selected_plot_id == Some(b.plot_id);
                let [cr, cg, cb] = b.plot_type.color_rgb();
                let b_fill = Color32::from_rgba_unmultiplied(cr, cg, cb, if is_sel { 210 } else { 172 });
                let b_stroke = EStroke::new(
                    if is_sel { 2.4_f32 } else { 1.6_f32 },
                    if is_sel { Color32::from_rgb(255, 244, 130) } else { Color32::from_rgb(16, 20, 28) },
                );
                let b_front = EStroke::new(3.0_f32, Color32::from_rgb(255, 250, 220));
                let sc: Vec<Pos2> = b.corners.iter().map(|c| self.w2s(rect, c[0], c[1])).collect();
                painter.add(egui::Shape::convex_polygon(sc.clone(), b_fill, b_stroke));
                painter.line_segment([sc[0], sc[1]], b_front);
                if self.zoom >= 2.2 {
                    let wm = (b.w_cells as f32 * CELL_SIZE).round() as i32;
                    let dm = (b.d_cells as f32 * CELL_SIZE).round() as i32;
                    painter.text(
                        self.w2s(rect, b.cx, b.cz),
                        egui::Align2::CENTER_CENTER,
                        format!("{}×{}", wm, dm),
                        FontId::monospace(8.8),
                        Color32::from_rgb(14, 18, 26),
                    );
                }
            }

            // 5) Crisp Clickable Plot Badges (shows Plot #, Type, Layout, and Packed Building Count!)
            if self.zoom >= 1.8 {
                for plot in &tp.plots {
                    let is_sel = p.selected_plot_id == Some(plot.id);
                    let [cr, cg, cb] = plot.plot_type.color_rgb();
                    let ps = self.w2s(rect, plot.cx, plot.cz);
                    let lbl = if is_sel {
                        format!(
                            "★ P{} · {} · {} ({}/{})",
                            plot.id,
                            plot.plot_type.short_tag(),
                            plot.layout.short_tag(),
                            plot.packed_count,
                            plot.max_fit_at_scale
                        )
                    } else if plot.has_override {
                        format!("● P{} · {} ({})", plot.id, plot.plot_type.short_tag(), plot.packed_count)
                    } else {
                        format!("P{} · {} ({})", plot.id, plot.plot_type.short_tag(), plot.packed_count)
                    };
                    let est_w = (lbl.len() as f32 * 5.8 + 10.0).max(58.0);
                    let pill = Rect::from_center_size(ps, Vec2::new(est_w, 16.0));
                    painter.rect_filled(
                        pill,
                        3.0,
                        if is_sel {
                            Color32::from_rgba_unmultiplied(18, 26, 36, 238)
                        } else {
                            Color32::from_rgba_unmultiplied(12, 18, 26, 185)
                        },
                    );
                    painter.rect_stroke(
                        pill,
                        3.0,
                        EStroke::new(
                            if is_sel { 1.6_f32 } else { 1.0_f32 },
                            if is_sel { Color32::from_rgb(255, 228, 96) } else { Color32::from_rgba_unmultiplied(cr, cg, cb, 170) },
                        ),
                        egui::StrokeKind::Middle,
                    );
                    painter.text(
                        ps,
                        egui::Align2::CENTER_CENTER,
                        lbl,
                        FontId::monospace(9.0),
                        if is_sel { Color32::from_rgb(255, 236, 130) } else { Color32::from_rgb(cr, cg, cb) },
                    );
                }
            }

            // Compact live pack legend badge in top-left of 2D canvas
            let n_courts = tp.zones.iter().filter(|z| z.kind != "water").count();
            let leg_pos = Pos2::new(rect.min.x + 12.0, rect.min.y + 10.0);
            let leg_rect = Rect::from_min_size(leg_pos, Vec2::new(540.0, 24.0));
            painter.rect_filled(leg_rect, 4.0, Color32::from_rgba_unmultiplied(12, 18, 26, 220));
            painter.rect_stroke(leg_rect, 4.0, EStroke::new(1.0_f32, Color32::from_rgba_unmultiplied(76, 235, 255, 130)), egui::StrokeKind::Middle);
            painter.text(
                Pos2::new(leg_pos.x + 8.0, leg_pos.y + 12.0),
                egui::Align2::LEFT_CENTER,
                format!(
                    "LIVE PACK ({:.0}ms): ━ Roads ({})  ⬠ Plots ({})  ▢ Buildings ({})  ◇ Yards ({}) · Click any Plot to customize!",
                    tp.compute_ms,
                    tp.roads.len(),
                    tp.plots.len(),
                    tp.buildings.len(),
                    n_courts
                ),
                FontId::monospace(10.0),
                Color32::from_rgb(225, 242, 252),
            );
        }

        // 11B. Fixed Playable Level Boundary Viewfinder (Darkened outside matte + glowing frame!)
        if p.show_level_frame && (p.osm_map.is_some() || p.ref_trace.data.is_some()) {
            let hw = p.level_w * 0.5;
            let hh = p.level_h * 0.5;
            let s0 = self.w2s(rect, -hw, -hh);
            let s1 = self.w2s(rect, hw, hh);
            let frame_r = Rect::from_min_max(s0, s1);
            // Soft darkened viewfinder matte outside the playable level boundary
            let veil = Color32::from_rgba_unmultiplied(10, 14, 20, 130);
            if frame_r.min.y > rect.min.y {
                painter.rect_filled(Rect::from_min_max(rect.min, Pos2::new(rect.max.x, frame_r.min.y.min(rect.max.y))), 0.0, veil);
            }
            if frame_r.max.y < rect.max.y {
                painter.rect_filled(Rect::from_min_max(Pos2::new(rect.min.x, frame_r.max.y.max(rect.min.y)), rect.max), 0.0, veil);
            }
            let mid_top = frame_r.min.y.max(rect.min.y);
            let mid_bot = frame_r.max.y.min(rect.max.y);
            if mid_bot > mid_top {
                if frame_r.min.x > rect.min.x {
                    painter.rect_filled(Rect::from_min_max(Pos2::new(rect.min.x, mid_top), Pos2::new(frame_r.min.x.min(rect.max.x), mid_bot)), 0.0, veil);
                }
                if frame_r.max.x < rect.max.x {
                    painter.rect_filled(Rect::from_min_max(Pos2::new(frame_r.max.x.max(rect.min.x), mid_top), Pos2::new(rect.max.x, mid_bot)), 0.0, veil);
                }
            }
            let frame_col = if p.slide_ref_active {
                Color32::from_rgb(56, 232, 158)
            } else {
                Color32::from_rgb(255, 206, 84)
            };
            painter.rect_stroke(frame_r, 0.0, EStroke::new(2.4_f32, frame_col), egui::StrokeKind::Middle);
            let lbl = if p.slide_ref_active {
                format!("LEVEL BOUNDARY · {:.0}m × {:.0}m  [✋ DRAG SOURCE MAP TO POSITION]", p.level_w, p.level_h)
            } else {
                format!("LEVEL BOUNDARY · {:.0}m × {:.0}m", p.level_w, p.level_h)
            };
            painter.text(
                Pos2::new(frame_r.min.x + 6.0, frame_r.min.y - 6.0),
                egui::Align2::LEFT_BOTTOM,
                lbl,
                FontId::monospace(10.5),
                frame_col,
            );
        }

        // 11C. 2-Point Scale Calibration Ruler Preview!
        if p.ruler_active || !p.ruler_pts.is_empty() {
            let rcol = Color32::from_rgb(84, 232, 255);
            for pt in p.ruler_pts.iter() {
                let ps = self.w2s(rect, pt[0], pt[1]);
                painter.circle_filled(ps, 5.0, rcol);
                painter.circle_stroke(ps, 8.0, EStroke::new(1.6_f32, Color32::WHITE));
            }
            if p.ruler_pts.len() == 1 && p.ruler_active {
                let a = p.ruler_pts[0];
                let b = self.pointer_world;
                let sa = self.w2s(rect, a[0], a[1]);
                let sb = self.w2s(rect, b[0], b[1]);
                painter.line_segment([sa, sb], EStroke::new(2.0_f32, rcol));
                let dist = (b[0] - a[0]).hypot(b[1] - a[1]);
                painter.text(
                    Pos2::new((sa.x + sb.x) * 0.5, (sa.y + sb.y) * 0.5 - 8.0),
                    egui::Align2::CENTER_BOTTOM,
                    format!("{:.1} m (click 2nd point)", dist),
                    FontId::monospace(11.0),
                    rcol,
                );
            } else if p.ruler_pts.len() >= 2 {
                let a = p.ruler_pts[0];
                let b = p.ruler_pts[1];
                let sa = self.w2s(rect, a[0], a[1]);
                let sb = self.w2s(rect, b[0], b[1]);
                painter.line_segment([sa, sb], EStroke::new(2.4_f32, rcol));
                let dist = (b[0] - a[0]).hypot(b[1] - a[1]);
                painter.text(
                    Pos2::new((sa.x + sb.x) * 0.5, (sa.y + sb.y) * 0.5 - 8.0),
                    egui::Align2::CENTER_BOTTOM,
                    format!("Measured: {:.1} m", dist),
                    FontId::monospace(11.0),
                    rcol,
                );
            }
        }

        // 12. Live 3D Camera Icon & View Cone!
        let cam_s = self.w2s(rect, p.cam3d.x, p.cam3d.z);
        let fwd = p.cam3d.forward();
        let f_ang = fwd.x.atan2(fwd.z);
        let cone_l = 22.0f32;
        let a1 = f_ang - 0.45;
        let a2 = f_ang + 0.45;
        let c1 = Pos2::new(cam_s.x + a1.sin() * cone_l, cam_s.y + a1.cos() * cone_l);
        let c2 = Pos2::new(cam_s.x + a2.sin() * cone_l, cam_s.y + a2.cos() * cone_l);
        painter.add(egui::Shape::convex_polygon(
            vec![cam_s, c1, c2],
            Color32::from_rgba_unmultiplied(84, 208, 255, 65),
            EStroke::NONE,
        ));
        painter.circle_filled(cam_s, 5.5, Color32::from_rgb(84, 208, 255));
        painter.circle_stroke(cam_s, 5.5, EStroke::new(1.6_f32, Color32::WHITE));

        // 13. Live Architectural Metric Scale Bar (bottom-left of 2D CAD view -> true 1:1 spatial sense at any zoom!)
        {
            let target_px = 115.0f32;
            let raw_m = target_px / self.zoom.max(0.2);
            let nice_steps = [5.0f32, 10.0, 20.0, 25.0, 50.0, 100.0, 200.0];
            let bar_m = *nice_steps
                .iter()
                .min_by(|a, b| ((**a - raw_m).abs()).partial_cmp(&((**b - raw_m).abs())).unwrap_or(std::cmp::Ordering::Equal))
                .unwrap_or(&50.0);
            let bar_px = (bar_m * self.zoom).clamp(48.0, 220.0);
            let box_w = bar_px.max(175.0) + 22.0;
            let box_h = 34.0;
            let origin = Pos2::new(rect.min.x + 12.0, rect.max.y - box_h - 10.0);
            let bg = Rect::from_min_size(origin, Vec2::new(box_w, box_h));
            painter.rect_filled(bg, 4.0, Color32::from_rgba_unmultiplied(12, 18, 26, 222));
            painter.rect_stroke(bg, 4.0, EStroke::new(1.0_f32, Color32::from_rgba_unmultiplied(90, 165, 195, 115)), egui::StrokeKind::Middle);
            let bx0 = origin.x + 10.0;
            let by = origin.y + 13.0;
            let segs = 4;
            let seg_w = bar_px / segs as f32;
            for si in 0..segs {
                let r = Rect::from_min_size(Pos2::new(bx0 + si as f32 * seg_w, by - 3.0), Vec2::new(seg_w, 5.0));
                let c = if si % 2 == 0 { Color32::from_rgb(56, 232, 158) } else { Color32::from_rgb(225, 238, 248) };
                painter.rect_filled(r, 0.0, c);
            }
            painter.text(
                Pos2::new(bx0 + bar_px + 6.0, by),
                egui::Align2::LEFT_CENTER,
                format!("{:.0} m", bar_m),
                FontId::monospace(10.5),
                Color32::from_rgb(230, 248, 255),
            );
            painter.text(
                Pos2::new(bx0, origin.y + 26.0),
                egui::Align2::LEFT_CENTER,
                "1:1 m · Cell 3m · Car 4.6m · Road 8.5m",
                FontId::monospace(8.8),
                Color32::from_rgba_unmultiplied(165, 195, 215, 190),
            );
        }

        res
    }

    fn handle_select_down(
        &mut self,
        rect: Rect,
        sp: Pos2,
        wx: f32,
        wz: f32,
        shift: bool,
        alt: bool,
        cmd: bool,
        is_drag: bool,
        scene: &mut Scene,
        solved: &SolvedScene,
        selection: &mut Option<Selection>,
        cam3d: &mut FlyCamera,
        res: &mut Canvas2DResult,
    ) {
        let tol = (11.5 / self.zoom).max(0.75);

        // 0. Selected Building Rotation Handle
        if let Some(Selection::Building { building_id, .. }) = selection {
            if let Some(b) = solved.buildings.iter().find(|x| &x.base_id == building_id) {
                let h = Self::rotate_handle_world(b);
                if (wx - h[0]).hypot(wz - h[1]) < tol * 1.4 {
                    if is_drag {
                        self.drag = Some(DragOp::RotateBuilding {
                            base_id: b.base_id.clone(),
                            piv: [b.bounds.cx + b.xform.ox, b.bounds.cz + b.xform.oz],
                        });
                    }
                    return;
                }
            }
        }

        // 1. 3D Camera Handle
        if (wx - cam3d.x).hypot(wz - cam3d.z) < tol * 1.4 {
            if is_drag {
                self.drag = Some(DragOp::DragCam3D);
            }
            return;
        }

        // 2. Selected District / Polygon / Road / Wall Vertices & Cubic Bezier Curve Handles!
        if let Some(Selection::District { id }) = selection.clone() {
            if let Some(d_idx) = scene.districts.iter().position(|x| x.id == id) {
                let n = scene.districts[d_idx].points.len();
                for i in 0..n {
                    let pt = scene.districts[d_idx].points[i];
                    if (wx - pt.x).hypot(wz - pt.z) < tol * 1.15 {
                        if shift && n > 3 {
                            scene.districts[d_idx].points.remove(i);
                            if scene.districts[d_idx].zone_meta.is_some() {
                                regenerate_district_zone(scene, d_idx);
                            }
                            res.changed = true;
                            res.commit_label = Some(("Remove Zone Corner".into(), "−".into()));
                            return;
                        }
                        if is_drag {
                            self.drag = Some(DragOp::DragDistrictPt { id, idx: i });
                        }
                        return;
                    }
                }
                if n >= 3 {
                    for i in 0..n {
                        let a = scene.districts[d_idx].points[i];
                        let b = scene.districts[d_idx].points[(i + 1) % n];
                        let mx = (a.x + b.x) * 0.5;
                        let mz = (a.z + b.z) * 0.5;
                        if (wx - mx).hypot(wz - mz) < tol {
                            scene.districts[d_idx].points.insert(i + 1, Pt2 { x: mx, z: mz });
                            if is_drag {
                                self.drag = Some(DragOp::DragDistrictPt { id, idx: i + 1 });
                            }
                            return;
                        }
                    }
                }
            }
        } else if let Some(Selection::Stroke { uid }) = selection.clone() {
            if let Some(st) = scene.strokes.iter_mut().find(|x| x.uid == uid) {
                if let Some(nodes) = &mut st.nodes {
                    // 1. Check Bezier handles (priority!) & anchor points
                    if let Some((idx, mut part)) = hit_bezier_nodes(nodes, wx, wz, tol) {
                        if shift && part == 0 && nodes.len() > if st.closed { 3 } else { 2 } {
                            nodes.remove(idx);
                            res.changed = true;
                            res.commit_label = Some(("Remove Curve Anchor".into(), "−".into()));
                            return;
                        }
                        // Alt+Drag an anchor point = Illustrator Anchor Point tool (pull symmetric smooth handles out!)
                        if alt && part == 0 {
                            part = 3;
                        }
                        if is_drag {
                            self.drag = Some(DragOp::DragStrokeBezier { uid, idx, part });
                        }
                        return;
                    }
                    // 2. Check segment `+` midpoint dot -> exact De Casteljau insert anchor!
                    if let Some((seg_idx, _mp)) = hit_bezier_midpoints(nodes, st.closed, wx, wz, tol * 0.9) {
                        let new_idx = insert_bezier_node_at_t(nodes, st.closed, seg_idx, 0.5);
                        if is_drag {
                            self.drag = Some(DragOp::DragStrokeBezier { uid, idx: new_idx, part: 0 });
                        }
                        res.changed = true;
                        res.commit_label = Some(("Insert Curve Anchor".into(), "+".into()));
                        return;
                    }
                    // 3. Check curve body -> Cmd+Click inserts exact anchor at cursor `t`, Drag directly sculpts curve segment!
                    if let Some((seg_idx, t, _hit)) = hit_bezier_curve_seg(nodes, st.closed, wx, wz, tol * 0.85) {
                        if cmd {
                            let new_idx = insert_bezier_node_at_t(nodes, st.closed, seg_idx, t);
                            if is_drag {
                                self.drag = Some(DragOp::DragStrokeBezier { uid, idx: new_idx, part: 0 });
                            }
                            res.changed = true;
                            res.commit_label = Some(("Insert Curve Anchor".into(), "+".into()));
                            return;
                        }
                        if is_drag {
                            let next_idx = (seg_idx + 1) % nodes.len();
                            let a = nodes[seg_idx];
                            let b = nodes[next_idx];
                            let orig_out = a.out_h.unwrap_or(Pt2 {
                                x: a.x + (b.x - a.x) / 3.0,
                                z: a.z + (b.z - a.z) / 3.0,
                            });
                            let orig_in = b.in_h.unwrap_or(Pt2 {
                                x: b.x + (a.x - b.x) / 3.0,
                                z: b.z + (a.z - b.z) / 3.0,
                            });
                            self.drag = Some(DragOp::DragStrokeCurveSeg {
                                uid,
                                seg_idx,
                                t,
                                start_w: [wx, wz],
                                orig_out,
                                orig_in,
                            });
                            return;
                        }
                    }
                } else if let Some(pts) = &mut st.points {
                    for i in 0..pts.len() {
                        if (wx - pts[i].x).hypot(wz - pts[i].z) < tol * 1.15 {
                            if shift && pts.len() > if st.closed { 3 } else { 2 } {
                                pts.remove(i);
                                res.changed = true;
                                res.commit_label = Some(("Remove Spline Point".into(), "−".into()));
                                return;
                            }
                            // Alt+Drag a polyline point = instantly convert to Bezier & pull smooth handles out!
                            if alt && is_drag {
                                let nodes = poly_pts_to_bezier_nodes(pts, st.closed, false);
                                st.kind = "bezier".into();
                                st.points = None;
                                st.nodes = Some(nodes);
                                self.drag = Some(DragOp::DragStrokeBezier { uid, idx: i, part: 3 });
                                res.changed = true;
                                res.status_hint = Some("Converted to Bezier spline — pulling smooth tangent handles!".into());
                                return;
                            }
                            if is_drag {
                                self.drag = Some(DragOp::DragStrokePt { uid, idx: i });
                            }
                            return;
                        }
                    }
                    // Midpoint `+` insertion works on BOTH open roads/paths AND closed zones!
                    let seg_count = if st.closed { pts.len() } else { pts.len().saturating_sub(1) };
                    for i in 0..seg_count {
                        let a = pts[i];
                        let b = pts[(i + 1) % pts.len()];
                        let mx = (a.x + b.x) * 0.5;
                        let mz = (a.z + b.z) * 0.5;
                        if (wx - mx).hypot(wz - mz) < tol * 0.95 {
                            pts.insert(i + 1, Pt2 { x: mx, z: mz });
                            if is_drag {
                                self.drag = Some(DragOp::DragStrokePt { uid, idx: i + 1 });
                            }
                            res.changed = true;
                            res.commit_label = Some(("Insert Spline Point".into(), "+".into()));
                            return;
                        }
                    }
                    // Drag directly on any polyline road segment -> auto-convert to Bezier & bend smoothly!
                    if is_drag && pts.len() >= 2 {
                        for i in 0..seg_count {
                            let a = pts[i];
                            let b = pts[(i + 1) % pts.len()];
                            let dx = b.x - a.x;
                            let dz = b.z - a.z;
                            let l2 = dx * dx + dz * dz;
                            if l2 < 1.0 {
                                continue;
                            }
                            let t = ((wx - a.x) * dx + (wz - a.z) * dz) / l2;
                            if t > 0.14 && t < 0.86 {
                                let qx = a.x + dx * t;
                                let qz = a.z + dz * t;
                                if (wx - qx).hypot(wz - qz) < tol * 0.85 {
                                    let nodes = poly_pts_to_bezier_nodes(pts, st.closed, false);
                                    let next_idx = (i + 1) % nodes.len();
                                    let orig_out = nodes[i].out_h.unwrap_or(Pt2 { x: a.x + dx / 3.0, z: a.z + dz / 3.0 });
                                    let orig_in = nodes[next_idx].in_h.unwrap_or(Pt2 { x: b.x - dx / 3.0, z: b.z - dz / 3.0 });
                                    st.kind = "bezier".into();
                                    st.points = None;
                                    st.nodes = Some(nodes);
                                    self.drag = Some(DragOp::DragStrokeCurveSeg {
                                        uid,
                                        seg_idx: i,
                                        t,
                                        start_w: [wx, wz],
                                        orig_out,
                                        orig_in,
                                    });
                                    res.changed = true;
                                    res.status_hint = Some("Converted to Bezier — bending road curve directly!".into());
                                    return;
                                }
                            }
                        }
                    }
                }
            }
        } else if let Some(Selection::Wall { uid }) = selection.clone() {
            if let Some(w) = scene.walls.iter_mut().find(|x| x.uid == uid) {
                if let Some(nodes) = &mut w.nodes {
                    if let Some((idx, mut part)) = hit_bezier_nodes(nodes, wx, wz, tol) {
                        if shift && part == 0 && nodes.len() > 2 {
                            nodes.remove(idx);
                            res.changed = true;
                            res.commit_label = Some(("Remove Wall Anchor".into(), "−".into()));
                            return;
                        }
                        if alt && part == 0 {
                            part = 3;
                        }
                        if is_drag {
                            self.drag = Some(DragOp::DragWallBezier { uid, idx, part });
                        }
                        return;
                    }
                    if let Some((seg_idx, _mp)) = hit_bezier_midpoints(nodes, false, wx, wz, tol * 0.9) {
                        let new_idx = insert_bezier_node_at_t(nodes, false, seg_idx, 0.5);
                        if is_drag {
                            self.drag = Some(DragOp::DragWallBezier { uid, idx: new_idx, part: 0 });
                        }
                        res.changed = true;
                        res.commit_label = Some(("Insert Wall Anchor".into(), "+".into()));
                        return;
                    }
                    if let Some((seg_idx, t, _hit)) = hit_bezier_curve_seg(nodes, false, wx, wz, tol * 0.85) {
                        if cmd {
                            let new_idx = insert_bezier_node_at_t(nodes, false, seg_idx, t);
                            if is_drag {
                                self.drag = Some(DragOp::DragWallBezier { uid, idx: new_idx, part: 0 });
                            }
                            res.changed = true;
                            res.commit_label = Some(("Insert Wall Anchor".into(), "+".into()));
                            return;
                        }
                        if is_drag {
                            let a = nodes[seg_idx];
                            let b = nodes[seg_idx + 1];
                            let orig_out = a.out_h.unwrap_or(Pt2 {
                                x: a.x + (b.x - a.x) / 3.0,
                                z: a.z + (b.z - a.z) / 3.0,
                            });
                            let orig_in = b.in_h.unwrap_or(Pt2 {
                                x: b.x + (a.x - b.x) / 3.0,
                                z: b.z + (a.z - b.z) / 3.0,
                            });
                            self.drag = Some(DragOp::DragWallCurveSeg {
                                uid,
                                seg_idx,
                                t,
                                start_w: [wx, wz],
                                orig_out,
                                orig_in,
                            });
                            return;
                        }
                    }
                } else if let Some(pts) = &mut w.points {
                    for i in 0..pts.len() {
                        if (wx - pts[i].x).hypot(wz - pts[i].z) < tol * 1.15 {
                            if shift && pts.len() > 2 {
                                pts.remove(i);
                                res.changed = true;
                                res.commit_label = Some(("Remove Wall Point".into(), "−".into()));
                                return;
                            }
                            if alt && is_drag {
                                let nodes = poly_pts_to_bezier_nodes(pts, false, false);
                                w.kind = "bezier".into();
                                w.points = None;
                                w.nodes = Some(nodes);
                                self.drag = Some(DragOp::DragWallBezier { uid, idx: i, part: 3 });
                                res.changed = true;
                                res.status_hint = Some("Converted wall to Bezier — pulling smooth tangent handles!".into());
                                return;
                            }
                            if is_drag {
                                self.drag = Some(DragOp::DragWallPt { uid, idx: i });
                            }
                            return;
                        }
                    }
                    for i in 0..pts.len().saturating_sub(1) {
                        let a = pts[i];
                        let b = pts[i + 1];
                        let mx = (a.x + b.x) * 0.5;
                        let mz = (a.z + b.z) * 0.5;
                        if (wx - mx).hypot(wz - mz) < tol * 0.95 {
                            pts.insert(i + 1, Pt2 { x: mx, z: mz });
                            if is_drag {
                                self.drag = Some(DragOp::DragWallPt { uid, idx: i + 1 });
                            }
                            res.changed = true;
                            res.commit_label = Some(("Insert Wall Point".into(), "+".into()));
                            return;
                        }
                    }
                }
            }
        }

        // 3. Markers
        for m in scene.markers.iter().rev() {
            if (wx - m.x).hypot(wz - m.z) < tol.max(1.2) {
                *selection = Some(Selection::Marker { uid: m.uid.clone() });
                if is_drag {
                    self.drag = Some(DragOp::DragMarker { uid: m.uid.clone(), off: [m.x - wx, m.z - wz] });
                }
                return;
            }
        }

        // 4. Props
        for pr in scene.props.iter().rev() {
            let r = (pr.bounds[0].hypot(pr.bounds[2]) * 0.5 * pr.scale).max(0.9);
            if (wx - pr.x).hypot(wz - pr.z) < r {
                *selection = Some(Selection::Prop { uid: pr.uid.clone() });
                if is_drag {
                    self.drag = Some(DragOp::DragProp { uid: pr.uid.clone(), off: [pr.x - wx, pr.z - wz] });
                }
                return;
            }
        }

        // 5. All Walls, Fences & Gates (User Walls AND Procedural Auto-Walls / Auto-Gates — closest hit wins!)
        let wall_tol = tol.max(0.85);
        let mut best_wall_d = wall_tol;
        let mut best_user_uid: Option<String> = None;
        let mut best_auto_idx: Option<usize> = None;

        for (idx, rw) in solved.urban.resolved_walls.iter().enumerate() {
            let d = pt_seg_dist(wx, wz, rw.ax, rw.az, rw.bx, rw.bz);
            if d < best_wall_d {
                best_wall_d = d;
                if let Some(uid) = rw.source_uid.as_ref().filter(|u| scene.walls.iter().any(|w| &w.uid == *u)) {
                    best_user_uid = Some(uid.clone());
                    best_auto_idx = None;
                } else {
                    best_user_uid = None;
                    best_auto_idx = Some(idx);
                }
            }
        }
        for w in scene.walls.iter().rev() {
            let pts = sample_wall(w, 2.0);
            for k in 1..pts.len() {
                let d = pt_seg_dist(wx, wz, pts[k - 1][0], pts[k - 1][1], pts[k][0], pts[k][1]);
                if d < best_wall_d {
                    best_wall_d = d;
                    best_user_uid = Some(w.uid.clone());
                    best_auto_idx = None;
                }
            }
        }
        if let Some(uid) = best_user_uid {
            *selection = Some(Selection::Wall { uid });
            return;
        }
        if let Some(idx) = best_auto_idx {
            if let Some(rw) = solved.urban.resolved_walls.get(idx) {
                let sp = wall_spec(&rw.wall_type);
                let uid = format!("auto_wall_{}", wall_uid_nanos());
                scene.suppressed_auto_walls.push([rw.ax, rw.az, rw.bx, rw.bz]);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: rw.wall_type.clone(),
                    points: Some(vec![
                        Pt2 { x: rw.ax, z: rw.az },
                        Pt2 { x: rw.bx, z: rw.bz },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                *selection = Some(Selection::Wall { uid });
                res.changed = true;
                res.commit_label = Some((format!("Detach {} for Editing", sp.label), "🧱".into()));
                res.status_hint = Some(format!(
                    "Selected '{}' (promoted to editable wall/gate) — drag endpoints, convert to Bezier, change style, or Del to remove!",
                    sp.label
                ));
                return;
            }
        }

        // 6. Buildings (supports off-grid rotation!)
        for b in solved.buildings.iter().rev() {
            let wb = b.world_bounds;
            if wx < wb.x0 - 0.5 || wx > wb.x1 + 0.5 || wz < wb.z0 - 0.5 || wz > wb.z1 + 0.5 {
                continue;
            }
            let [lx, lz] = world_to_local_xf(&b.xform, wx, wz);
            let lgx = (lx / CELL_SIZE).floor() as i32;
            let lgz = (lz / CELL_SIZE).floor() as i32;
            let lk = key_of(lgx, lgz);
            if b.cell_keys.contains(&lk) {
                *selection = Some(Selection::Building {
                    building_id: b.base_id.clone(),
                    cell_key: lk,
                    gx: lgx,
                    gz: lgz,
                });
                if is_drag {
                    let orig = scene.transforms.get(&b.base_id).copied().unwrap_or_default();
                    self.drag = Some(DragOp::MoveBuilding {
                        base_id: b.base_id.clone(),
                        start_w: [wx, wz],
                        orig_ox: orig.ox,
                        orig_oz: orig.oz,
                    });
                }
                return;
            }
        }

        // 6B. Drawn Zone Boundaries (click boundary edge OR top header badge to select & live-edit zone!)
        for d in scene.districts.iter().rev() {
            if d.points.len() < 3 {
                continue;
            }
            let cx = d.points.iter().map(|q| q.x).sum::<f32>() / d.points.len() as f32;
            let z_min = d.points.iter().map(|q| q.z).fold(f32::INFINITY, f32::min);
            let pill_hit = (wx - cx).abs() < (14.0f32).max(tol * 3.5) && (wz - (z_min + 2.5)).abs() < (3.2f32).max(tol * 1.4);
            let edge_hit = (0..d.points.len()).any(|i| {
                let a = d.points[i];
                let b = d.points[(i + 1) % d.points.len()];
                pt_seg_dist(wx, wz, a.x, a.z, b.x, b.z) < tol.max(1.6)
            });
            if pill_hit || edge_hit {
                *selection = Some(Selection::District { id: d.id.clone() });
                return;
            }
        }

        // 7. Closed Ground Zones (click inside!) & Open Road Strokes
        for st in scene.strokes.iter().rev() {
            let pts = sample_stroke(st, 2.0);
            if st.closed && pts.len() >= 3 && point_in_poly(wx, wz, &pts) {
                *selection = Some(Selection::Stroke { uid: st.uid.clone() });
                return;
            }
            let hw = st.width.unwrap_or_else(|| ground_spec(&st.ground_type).width) * 0.5;
            for k in 1..pts.len() {
                if pt_seg_dist(wx, wz, pts[k - 1][0], pts[k - 1][1], pts[k][0], pts[k][1]) < hw.max(tol) {
                    *selection = Some(Selection::Stroke { uid: st.uid.clone() });
                    return;
                }
            }
        }

        // Empty space -> deselect (and ONLY pan when actively dragging, NEVER on mouse-up click!)
        *selection = None;
        if is_drag {
            self.drag = Some(DragOp::Pan {
                start_pos: sp,
                start_pan: [self.pan_x, self.pan_z],
            });
        }
        let _ = rect;
    }

    #[allow(clippy::too_many_arguments)]
    fn commit_draft(
        &mut self,
        scene: &mut Scene,
        solved: &SolvedScene,
        selection: &mut Option<Selection>,
        tool: Tool,
        wall_type: &str,
        ground_type: &str,
        pen_closed: bool,
        road_auto_snap: bool,
        curve_smooth: f32,
        zone_cfg: &mut ZoneFillConfig,
        res: &mut Canvas2DResult,
    ) {
        if self.draft_pts.len() < 2 {
            return;
        }
        // Continuing an existing open spline/wall directly from its clicked endpoint!
        if let Some(ct) = self.continue_target.take() {
            let new_pts = &self.draft_pts[1..];
            if new_pts.is_empty() {
                return;
            }
            match ct.kind {
                ContinueKind::Wall => {
                    if let Some(w) = scene.walls.iter_mut().find(|x| x.uid == ct.uid) {
                        if let Some(nodes) = &mut w.nodes {
                            extend_bezier_with_poly(nodes, ct.at_end, new_pts);
                        } else if let Some(pts) = &mut w.points {
                            extend_poly_pts(pts, ct.at_end, new_pts);
                        }
                        *selection = Some(Selection::Wall { uid: ct.uid.clone() });
                        res.changed = true;
                        res.status_hint = Some(format!("↳ Extended {} (+{} pts)", ct.label, new_pts.len()));
                        res.commit_label = Some((format!("Continue {}", ct.label), "🧱".into()));
                        return;
                    }
                }
                ContinueKind::Stroke => {
                    if let Some(st) = scene.strokes.iter_mut().find(|x| x.uid == ct.uid) {
                        if let Some(nodes) = &mut st.nodes {
                            extend_bezier_with_poly(nodes, ct.at_end, new_pts);
                        } else if let Some(pts) = &mut st.points {
                            extend_poly_pts(pts, ct.at_end, new_pts);
                        }
                        let (final_uid, welded) = if road_auto_snap {
                            weld_connected_road_strokes(&mut scene.strokes, &ct.uid, curve_smooth)
                        } else {
                            (ct.uid.clone(), 0)
                        };
                        *selection = Some(Selection::Stroke { uid: final_uid });
                        res.changed = true;
                        res.status_hint = Some(format!("↳ Extended {} (+{} pts)", ct.label, new_pts.len()));
                        let lbl = if welded > 0 {
                            format!("Continue & Join {}", ct.label)
                        } else {
                            format!("Continue {}", ct.label)
                        };
                        res.commit_label = Some((lbl, "↳".into()));
                        return;
                    }
                }
            }
        }
        if tool == Tool::ZoneFill && self.draft_pts.len() >= 3 {
            let poly: Vec<[f32; 2]> = self.draft_pts.iter().map(|q| [q.x, q.z]).collect();
            let zr = populate_painted_zone(scene, solved, &poly, zone_cfg);
            zone_cfg.seed = zone_cfg.seed.wrapping_add(1);
            if zr.buildings_added > 0 || zr.yards_added > 0 {
                if let Some(did) = zr.district_id {
                    *selection = Some(Selection::District { id: did });
                }
                res.changed = true;
                let lbl = format!(
                    "Auto-Fill {} ({} bldgs, {} yards)",
                    zone_cfg.plot_type.label(),
                    zr.buildings_added,
                    zr.yards_added
                );
                res.status_hint = Some(format!("{} · {:.0} m²", lbl, zr.area_m2));
                res.commit_label = Some((lbl, "🏙".into()));
            }
            return;
        }
        if tool == Tool::Walls {
            let uid = format!("wall_{}", wall_uid_nanos());
            scene.walls.push(WallStroke {
                uid: uid.clone(),
                kind: "poly".into(),
                wall_type: wall_type.to_string(),
                points: Some(self.draft_pts.clone()),
                nodes: None,
                panel_width: None,
            });
            *selection = Some(Selection::Wall { uid });
            res.changed = true;
            res.commit_label = Some((format!("Draw {}", wall_spec(wall_type).label), "🧱".into()));
        } else if tool == Tool::Pen {
            let closed = pen_closed && self.draft_pts.len() >= 3;
            let gt = ground_spec(ground_type);
            if closed {
                let raw: Vec<[f32; 2]> = self.draft_pts.iter().map(|q| [q.x, q.z]).collect();
                let (clean_poly, _) = snap_and_simplify_zone_polygon(&raw, solved, 8.5);
                if clean_poly.len() >= 3 {
                    let uid = format!("s_{}", scene.strokes.len() + 1);
                    scene.strokes.push(Stroke {
                        uid: uid.clone(),
                        kind: "poly".into(),
                        closed: true,
                        ground_type: ground_type.to_string(),
                        width: None,
                        points: Some(
                            clean_poly
                                .into_iter()
                                .map(|q| Pt2 {
                                    x: (q[0] * 10.0).round() / 10.0,
                                    z: (q[1] * 10.0).round() / 10.0,
                                })
                                .collect(),
                        ),
                        nodes: None,
                        no_auto_wfc: false,
                    });
                    *selection = Some(Selection::Stroke { uid });
                    res.changed = true;
                    res.commit_label = Some((format!("Draw {} Zone", gt.label), "⬠".into()));
                }
            } else {
                let uid = format!("s_{}", scene.strokes.len() + 1);
                scene.strokes.push(Stroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    closed: false,
                    ground_type: ground_type.to_string(),
                    width: Some(gt.width),
                    points: Some(self.draft_pts.clone()),
                    nodes: None,
                    no_auto_wfc: false,
                });
                let (final_uid, welded) = if road_auto_snap {
                    weld_connected_road_strokes(&mut scene.strokes, &uid, curve_smooth)
                } else {
                    (uid, 0)
                };
                *selection = Some(Selection::Stroke { uid: final_uid });
                res.changed = true;
                if welded > 0 {
                    res.commit_label = Some((format!("Combine {} Joined Roads", welded + 1), "🔗".into()));
                } else {
                    res.commit_label = Some((format!("Draw {}", gt.label), "✒".into()));
                }
            }
        }
    }
}

fn stroke_endpoint_pos(st: &Stroke, at_end: bool) -> Option<[f32; 2]> {
    if let Some(nodes) = &st.nodes {
        if nodes.len() < 2 {
            return None;
        }
        let n = if at_end { nodes.last()? } else { nodes.first()? };
        Some([n.x, n.z])
    } else if let Some(pts) = &st.points {
        if pts.len() < 2 {
            return None;
        }
        let q = if at_end { pts.last()? } else { pts.first()? };
        Some([q.x, q.z])
    } else {
        None
    }
}

fn wall_endpoint_pos(w: &WallStroke, at_end: bool) -> Option<[f32; 2]> {
    if let Some(nodes) = &w.nodes {
        if nodes.len() < 2 {
            return None;
        }
        let n = if at_end { nodes.last()? } else { nodes.first()? };
        Some([n.x, n.z])
    } else if let Some(pts) = &w.points {
        if pts.len() < 2 {
            return None;
        }
        let q = if at_end { pts.last()? } else { pts.first()? };
        Some([q.x, q.z])
    } else {
        None
    }
}

fn find_spline_endpoint_hit(
    wx: f32,
    wz: f32,
    tol: f32,
    tool: Tool,
    pen_closed: bool,
    scene: &Scene,
    solved: &SolvedScene,
) -> Option<EndpointHit> {
    let mut best_d = tol;
    let mut best: Option<EndpointHit> = None;

    if tool == Tool::Pen && !pen_closed {
        for st in scene.strokes.iter().rev() {
            if st.closed {
                continue;
            }
            for at_end in [true, false] {
                if let Some(anc) = stroke_endpoint_pos(st, at_end) {
                    let d = (wx - anc[0]).hypot(wz - anc[1]);
                    if d < best_d {
                        best_d = d;
                        let gt = ground_spec(&st.ground_type);
                        best = Some(EndpointHit::Existing(ContinueSplineTarget {
                            kind: ContinueKind::Stroke,
                            uid: st.uid.clone(),
                            at_end,
                            label: gt.label.to_string(),
                            anchor: anc,
                            width_m: st.width.unwrap_or(gt.width),
                            color: gt.color,
                        }));
                    }
                }
            }
        }
    } else if tool == Tool::Walls {
        for w in scene.walls.iter().rev() {
            for at_end in [true, false] {
                if let Some(anc) = wall_endpoint_pos(w, at_end) {
                    let d = (wx - anc[0]).hypot(wz - anc[1]);
                    if d < best_d {
                        best_d = d;
                        let ws = wall_spec(&w.wall_type);
                        best = Some(EndpointHit::Existing(ContinueSplineTarget {
                            kind: ContinueKind::Wall,
                            uid: w.uid.clone(),
                            at_end,
                            label: ws.label.to_string(),
                            anchor: anc,
                            width_m: 0.9,
                            color: ws.swatch,
                        }));
                    }
                }
            }
        }
        // Also let the user click an endpoint of any procedural auto-wall to promote & continue it!
        for (idx, rw) in solved.urban.resolved_walls.iter().enumerate() {
            if rw.source_uid.is_some() {
                continue;
            }
            let ws = wall_spec(&rw.wall_type);
            if ws.is_gate {
                continue;
            }
            for (at_end, anc) in [(false, [rw.ax, rw.az]), (true, [rw.bx, rw.bz])] {
                let d = (wx - anc[0]).hypot(wz - anc[1]);
                if d < best_d {
                    best_d = d;
                    best = Some(EndpointHit::AutoWall {
                        idx,
                        at_end,
                        anchor: anc,
                        label: ws.label.to_string(),
                        color: ws.swatch,
                    });
                }
            }
        }
    }
    best
}

fn resolve_endpoint_hit(
    hit: EndpointHit,
    scene: &mut Scene,
    solved: &SolvedScene,
    res: &mut Canvas2DResult,
) -> ContinueSplineTarget {
    match hit {
        EndpointHit::Existing(ct) => ct,
        EndpointHit::AutoWall { idx, at_end, anchor, label, color } => {
            let uid = format!("auto_wall_{}", wall_uid_nanos());
            if let Some(rw) = solved.urban.resolved_walls.get(idx) {
                scene.suppressed_auto_walls.push([rw.ax, rw.az, rw.bx, rw.bz]);
                scene.walls.push(WallStroke {
                    uid: uid.clone(),
                    kind: "poly".into(),
                    wall_type: rw.wall_type.clone(),
                    points: Some(vec![
                        Pt2 { x: rw.ax, z: rw.az },
                        Pt2 { x: rw.bx, z: rw.bz },
                    ]),
                    nodes: None,
                    panel_width: None,
                });
                res.changed = true;
            }
            ContinueSplineTarget {
                kind: ContinueKind::Wall,
                uid,
                at_end,
                label,
                anchor,
                width_m: 0.9,
                color,
            }
        }
    }
}

fn extend_poly_pts(existing: &mut Vec<Pt2>, at_end: bool, new_pts: &[Pt2]) {
    if at_end {
        existing.extend_from_slice(new_pts);
    } else {
        let mut prefix: Vec<Pt2> = new_pts.iter().rev().copied().collect();
        prefix.append(existing);
        *existing = prefix;
    }
}

fn extend_bezier_with_poly(existing: &mut Vec<BezierNode>, at_end: bool, new_pts: &[Pt2]) {
    if existing.is_empty() || new_pts.is_empty() {
        return;
    }
    let added: Vec<BezierNode> = new_pts
        .iter()
        .map(|q| BezierNode { x: q.x, z: q.z, in_h: None, out_h: None })
        .collect();
    if at_end {
        if let Some(last) = existing.last_mut() {
            last.out_h = None;
        }
        existing.extend(added);
    } else {
        if let Some(first) = existing.first_mut() {
            first.in_h = None;
        }
        let mut prefix: Vec<BezierNode> = added.into_iter().rev().collect();
        prefix.append(existing);
        *existing = prefix;
    }
}

fn extend_bezier_with_bezier(existing: &mut Vec<BezierNode>, at_end: bool, mut new_nodes: Vec<BezierNode>) {
    if existing.is_empty() || new_nodes.len() < 2 {
        return;
    }
    if at_end {
        if let Some(last) = existing.last_mut() {
            last.out_h = new_nodes[0].out_h;
        }
        existing.extend(new_nodes.into_iter().skip(1));
    } else {
        // Reverse newly drawn chain and swap in_h <-> out_h on each node so tangent directions stay exact!
        new_nodes.reverse();
        for nd in &mut new_nodes {
            std::mem::swap(&mut nd.in_h, &mut nd.out_h);
        }
        if let (Some(first), Some(joint)) = (existing.first_mut(), new_nodes.pop()) {
            first.in_h = joint.in_h;
        }
        new_nodes.append(existing);
        *existing = new_nodes;
    }
}

// =========================================================================
// MANUAL CLICK-DRAG BUILDING PAINTER & FREEHAND SMOOTH CURVE ENGINE
// =========================================================================

fn stamp_brush_cells(cells: &mut Vec<(i32, i32)>, center: (i32, i32), brush_size: i32) {
    let sz = brush_size.clamp(1, 4);
    let r0 = -(sz - 1) / 2;
    let r1 = r0 + sz - 1;
    for dz in r0..=r1 {
        for dx in r0..=r1 {
            let c = (center.0 + dx, center.1 + dz);
            if !cells.contains(&c) {
                cells.push(c);
            }
        }
    }
}

fn rect_cells(a: (i32, i32), b: (i32, i32)) -> Vec<(i32, i32)> {
    let x0 = a.0.min(b.0);
    let x1 = a.0.max(b.0);
    let z0 = a.1.min(b.1);
    let z1 = a.1.max(b.1);
    let mut out = Vec::with_capacity(((x1 - x0 + 1) * (z1 - z0 + 1)).clamp(0, 400) as usize);
    'outer: for gz in z0..=z1 {
        for gx in x0..=x1 {
            out.push((gx, gz));
            if out.len() >= 400 {
                break 'outer;
            }
        }
    }
    out
}

fn lasso_cells(raw_pts: &[[f32; 2]]) -> Vec<(i32, i32)> {
    if raw_pts.is_empty() {
        return Vec::new();
    }
    // Merge any crossed-over freehand lines into ONE clean non-intersecting outer boundary!
    let clean_poly = extract_clean_outer_boundary(raw_pts);
    let poly = if clean_poly.len() >= 3 { clean_poly.as_slice() } else { raw_pts };
    let mut out = Vec::new();
    if poly.len() >= 3 {
        let mut x0 = f32::INFINITY;
        let mut x1 = f32::NEG_INFINITY;
        let mut z0 = f32::INFINITY;
        let mut z1 = f32::NEG_INFINITY;
        for p in poly {
            x0 = x0.min(p[0]);
            x1 = x1.max(p[0]);
            z0 = z0.min(p[1]);
            z1 = z1.max(p[1]);
        }
        let gx0 = (x0 / CELL_SIZE).floor() as i32;
        let gx1 = (x1 / CELL_SIZE).ceil() as i32;
        let gz0 = (z0 / CELL_SIZE).floor() as i32;
        let gz1 = (z1 / CELL_SIZE).ceil() as i32;
        'lasso: for gz in gz0..=gz1 {
            let cz = (gz as f32 + 0.5) * CELL_SIZE;
            for gx in gx0..=gx1 {
                let cx = (gx as f32 + 0.5) * CELL_SIZE;
                if point_in_poly(cx, cz, poly) {
                    out.push((gx, gz));
                    if out.len() >= 400 {
                        break 'lasso;
                    }
                }
            }
        }
    }
    // Fallback for narrow straight swipes that didn't enclose a cell center: rasterize stroked cells!
    if out.is_empty() {
        for p in raw_pts {
            let c = ((p[0] / CELL_SIZE).floor() as i32, (p[1] / CELL_SIZE).floor() as i32);
            if !out.contains(&c) {
                out.push(c);
            }
        }
    }
    out
}

fn commit_painted_building_cells(
    scene: &mut Scene,
    selection: &mut Option<Selection>,
    cells: &[(i32, i32)],
    btype: &str,
    res: &mut Canvas2DResult,
) {
    if cells.is_empty() {
        return;
    }
    let spec = building_spec(btype);
    // Seamlessly merge into any existing touching building of the same type, else start a new unified building!
    let mut bid: Option<String> = None;
    'find_nb: for &(gx, gz) in cells {
        for (dx, dz) in [(0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)] {
            if let Some(nb) = scene.cells.get(&key_of(gx + dx, gz + dz)) {
                if nb.btype == btype {
                    bid = Some(nb.building_id.clone());
                    break 'find_nb;
                }
            }
        }
    }
    let first = cells[0];
    let building_id = bid.unwrap_or_else(|| format!("b_{}_{}_{}", first.0, first.1, scene.cells.len() + 1));
    for &(gx, gz) in cells {
        let k = key_of(gx, gz);
        scene.cells.insert(
            k,
            CellData {
                building_id: building_id.clone(),
                btype: btype.to_string(),
                floors: Some(spec.floors),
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
    *selection = Some(Selection::Building {
        building_id,
        cell_key: key_of(first.0, first.1),
        gx: first.0,
        gz: first.1,
    });
    res.changed = true;
    res.commit_label = Some((
        format!("Paint {} ({} cells)", spec.label, cells.len()),
        "▦".into(),
    ));
}

fn draw_build_cells_preview(
    painter: &egui::Painter,
    w2s: impl Fn(f32, f32) -> Pos2,
    cells: &[(i32, i32)],
    rgb: [u8; 3],
    label: &str,
    ptr_w: [f32; 2],
) {
    if cells.is_empty() {
        return;
    }
    let fill = Color32::from_rgba_unmultiplied(rgb[0], rgb[1], rgb[2], 145);
    let edge = Color32::from_rgb(255, 240, 150);
    let mut gx0 = i32::MAX;
    let mut gx1 = i32::MIN;
    let mut gz0 = i32::MAX;
    let mut gz1 = i32::MIN;
    for &(gx, gz) in cells {
        gx0 = gx0.min(gx);
        gx1 = gx1.max(gx);
        gz0 = gz0.min(gz);
        gz1 = gz1.max(gz);
        let p0 = w2s(gx as f32 * CELL_SIZE, gz as f32 * CELL_SIZE);
        let p1 = w2s((gx + 1) as f32 * CELL_SIZE, (gz + 1) as f32 * CELL_SIZE);
        let r = Rect::from_min_max(p0, p1);
        painter.rect_filled(r, 0.0, fill);
        painter.rect_stroke(r, 0.0, EStroke::new(1.5_f32, edge), egui::StrokeKind::Middle);
    }
    let wm = (gx1 - gx0 + 1) as f32 * CELL_SIZE;
    let dm = (gz1 - gz0 + 1) as f32 * CELL_SIZE;
    let txt = format!("{} · {:.0}×{:.0}m ({} cells)", label, wm, dm, cells.len());
    let tip = w2s(ptr_w[0], ptr_w[1]);
    let pill = Rect::from_min_size(Pos2::new(tip.x + 12.0, tip.y - 24.0), Vec2::new(txt.len() as f32 * 6.4 + 14.0, 20.0));
    painter.rect_filled(pill, 4.0, Color32::from_rgba_unmultiplied(12, 18, 26, 228));
    painter.rect_stroke(pill, 4.0, EStroke::new(1.2_f32, edge), egui::StrokeKind::Middle);
    painter.text(pill.center(), egui::Align2::CENTER_CENTER, txt, FontId::monospace(10.0), Color32::from_rgb(255, 244, 195));
}

fn draw_zone_fill_preview(
    painter: &egui::Painter,
    w2s: impl Fn(f32, f32) -> Pos2,
    poly: &[[f32; 2]],
    rgb: [u8; 3],
    label: &str,
    snapped_to_road: bool,
    ptr_w: [f32; 2],
) {
    if poly.len() < 2 {
        return;
    }
    let fill = Color32::from_rgba_unmultiplied(rgb[0], rgb[1], rgb[2], 78);
    let edge = if snapped_to_road {
        Color32::from_rgb(72, 245, 185)
    } else {
        Color32::from_rgb(rgb[0], rgb[1], rgb[2])
    };
    if poly.len() >= 3 {
        for [a, b, c] in crate::mesh_builder::triangulate_poly_2d(poly) {
            painter.add(egui::Shape::convex_polygon(
                vec![w2s(a[0], a[1]), w2s(b[0], b[1]), w2s(c[0], c[1])],
                fill,
                EStroke::NONE,
            ));
        }
    }
    for i in 0..poly.len() {
        let a = poly[i];
        let b = poly[(i + 1) % poly.len()];
        if i + 1 == poly.len() && poly.len() < 3 {
            break;
        }
        painter.line_segment([w2s(a[0], a[1]), w2s(b[0], b[1])], EStroke::new(2.5_f32, edge));
    }
    for p in poly {
        painter.circle_filled(w2s(p[0], p[1]), 3.5, edge);
    }
    let mut area2 = 0.0f32;
    for i in 0..poly.len() {
        let a = poly[i];
        let b = poly[(i + 1) % poly.len()];
        area2 += a[0] * b[1] - b[0] * a[1];
    }
    let area = area2.abs() * 0.5;
    let snap_tag = if snapped_to_road { " · SNAP ROAD" } else { "" };
    let txt = format!("{} · {:.0} m² · {} corners{}", label, area, poly.len(), snap_tag);
    let tip = w2s(ptr_w[0], ptr_w[1]);
    let pill = Rect::from_min_size(Pos2::new(tip.x + 12.0, tip.y - 24.0), Vec2::new(txt.len() as f32 * 6.4 + 16.0, 20.0));
    painter.rect_filled(pill, 4.0, Color32::from_rgba_unmultiplied(12, 18, 26, 232));
    painter.rect_stroke(pill, 4.0, EStroke::new(1.4_f32, edge), egui::StrokeKind::Middle);
    painter.text(pill.center(), egui::Align2::CENTER_CENTER, txt, FontId::monospace(10.0), edge);
}

/// Automatically combine endpoint-connected open road strokes of the same type into ONE single
/// seamless smooth Cubic Bezier road (e.g. bridging Road A + connector C + Road B -> 1 continuous road!).
/// Never merges across a genuine 3-way T-junction or sharp hairpin foldback.
pub fn weld_connected_road_strokes(
    strokes: &mut Vec<Stroke>,
    active_uid: &str,
    smooth_level: f32,
) -> (String, usize) {
    let mut cur_uid = active_uid.to_string();
    let mut welded = 0usize;

    let end_tangent = |pts: &[[f32; 2]], at_end: bool| -> [f32; 2] {
        if pts.len() < 2 {
            return [1.0, 0.0];
        }
        if at_end {
            let p1 = *pts.last().unwrap();
            let mut p0 = pts[0];
            for k in (0..pts.len() - 1).rev() {
                if (p1[0] - pts[k][0]).hypot(p1[1] - pts[k][1]) >= 4.5 || k == 0 {
                    p0 = pts[k];
                    break;
                }
            }
            let dx = p1[0] - p0[0];
            let dz = p1[1] - p0[1];
            let l = dx.hypot(dz).max(1e-4);
            [dx / l, dz / l]
        } else {
            let p0 = pts[0];
            let mut p1 = *pts.last().unwrap();
            for k in 1..pts.len() {
                if (pts[k][0] - p0[0]).hypot(pts[k][1] - p0[1]) >= 4.5 || k + 1 == pts.len() {
                    p1 = pts[k];
                    break;
                }
            }
            let dx = p1[0] - p0[0];
            let dz = p1[1] - p0[1];
            let l = dx.hypot(dz).max(1e-4);
            [dx / l, dz / l]
        }
    };

    for _iter in 0..8 {
        let Some(ai) = strokes.iter().position(|s| s.uid == cur_uid) else {
            break;
        };
        if strokes[ai].closed {
            break;
        }
        let gt_a = ground_spec(&strokes[ai].ground_type);
        let is_road_a = gt_a.road || strokes[ai].ground_type == "cobble" || strokes[ai].ground_type == "pavement";
        if !is_road_a {
            break;
        }
        let pts_a = sample_stroke(&strokes[ai], 1.5);
        if pts_a.len() < 2 {
            break;
        }
        let hw_a = strokes[ai].width.unwrap_or(gt_a.width) * 0.5;
        let a_ends = [(false, pts_a[0]), (true, *pts_a.last().unwrap())];

        // Find the closest endpoint-to-endpoint continuation match on another open road of the same type
        let mut best: Option<(usize, bool, bool, f32, [f32; 2])> = None; // (bi, a_at_end, b_at_end, dist, jpt)
        for (bi, sb) in strokes.iter().enumerate() {
            if bi == ai || sb.closed || sb.ground_type != strokes[ai].ground_type {
                continue;
            }
            let pts_b = sample_stroke(sb, 1.5);
            if pts_b.len() < 2 {
                continue;
            }
            let hw_b = sb.width.unwrap_or(gt_a.width) * 0.5;
            let tol = (hw_a + hw_b + 3.5).max(7.2);
            let b_ends = [(false, pts_b[0]), (true, *pts_b.last().unwrap())];

            for &(a_end, pa) in &a_ends {
                for &(b_end, pb) in &b_ends {
                    let d = (pa[0] - pb[0]).hypot(pa[1] - pb[1]);
                    if d > tol {
                        continue;
                    }
                    let jpt = [(pa[0] + pb[0]) * 0.5, (pa[1] + pb[1]) * 0.5];
                    // Degree-2 safety check: do NOT weld if a 3rd road meets at this exact junction!
                    let mut third_road = false;
                    for (ci, sc) in strokes.iter().enumerate() {
                        if ci == ai || ci == bi || sc.closed {
                            continue;
                        }
                        let gtc = ground_spec(&sc.ground_type);
                        if !gtc.road && sc.ground_type != "cobble" {
                            continue;
                        }
                        let c_thr = (sc.width.unwrap_or(gtc.width) * 0.5 + 2.4).max(5.0);
                        let pts_c = sample_stroke(sc, 2.0);
                        for k in 1..pts_c.len() {
                            if pt_seg_dist(jpt[0], jpt[1], pts_c[k - 1][0], pts_c[k - 1][1], pts_c[k][0], pts_c[k][1]) < c_thr {
                                third_road = true;
                                break;
                            }
                        }
                        if third_road {
                            break;
                        }
                    }
                    if third_road {
                        continue;
                    }

                    // Continuation angle check: must flow forward through the join (not fold back into a hairpin!)
                    let ta = if a_end {
                        end_tangent(&pts_a, true)
                    } else {
                        let t = end_tangent(&pts_a, false);
                        [-t[0], -t[1]]
                    };
                    let tb = if b_end {
                        let t = end_tangent(&pts_b, true);
                        [-t[0], -t[1]]
                    } else {
                        end_tangent(&pts_b, false)
                    };
                    if ta[0] * tb[0] + ta[1] * tb[1] < -0.45 {
                        continue;
                    }

                    if best.map(|x| d < x.3).unwrap_or(true) {
                        best = Some((bi, a_end, b_end, d, jpt));
                    }
                }
            }
        }

        let Some((bi, a_end, b_end, _, jpt)) = best else {
            break;
        };

        // Orient A and B head-to-tail (A.last() -> B[0]) and splice smoothly!
        let mut pa = pts_a;
        if !a_end {
            pa.reverse();
        }
        let mut pb = sample_stroke(&strokes[bi], 1.5);
        if b_end {
            pb.reverse();
        }
        // Trim any overlapping overshoot past `jpt` monotonically along the join direction -> ZERO Z-fold or kink!
        let pa_ref = pa[pa.len().saturating_sub(4)];
        let pb_ref = pb[3.min(pb.len() - 1)];
        let jdx = pb_ref[0] - pa_ref[0];
        let jdz = pb_ref[1] - pa_ref[1];
        let jl = jdx.hypot(jdz).max(1e-4);
        let jdir = [jdx / jl, jdz / jl];
        while pa.len() > 2 {
            let p = *pa.last().unwrap();
            let proj = (p[0] - jpt[0]) * jdir[0] + (p[1] - jpt[1]) * jdir[1];
            if proj > -1.5 || (p[0] - jpt[0]).hypot(p[1] - jpt[1]) < 2.2 {
                pa.pop();
            } else {
                break;
            }
        }
        while pb.len() > 2 {
            let p = pb[0];
            let proj = (p[0] - jpt[0]) * jdir[0] + (p[1] - jpt[1]) * jdir[1];
            if proj < 1.5 || (p[0] - jpt[0]).hypot(p[1] - jpt[1]) < 2.2 {
                pb.remove(0);
            } else {
                break;
            }
        }
        pa.push(jpt);
        pa.extend(pb);

        let weld_sm = (smooth_level * 0.72).clamp(0.75, 2.2);
        let nodes = smooth_freehand_to_bezier(&pa, weld_sm, false);
        if nodes.len() < 2 {
            break;
        }
        let w_merged = strokes[ai]
            .width
            .unwrap_or(gt_a.width)
            .max(strokes[bi].width.unwrap_or(gt_a.width));
        strokes[ai].kind = "bezier".into();
        strokes[ai].points = None;
        strokes[ai].nodes = Some(nodes);
        strokes[ai].width = Some((w_merged * 10.0).round() / 10.0);
        cur_uid = strokes[ai].uid.clone();
        strokes.remove(bi);
        welded += 1;
    }

    (cur_uid, welded)
}

fn poly_len_2d(pts: &[[f32; 2]]) -> f32 {
    let mut l = 0.0f32;
    for i in 1..pts.len() {
        l += (pts[i][0] - pts[i - 1][0]).hypot(pts[i][1] - pts[i - 1][1]);
    }
    l
}

fn snap_pt_to_scene_roads(pt: [f32; 2], solved: &SolvedScene) -> Option<[f32; 2]> {
    let mut best_d = f32::INFINITY;
    let mut best_q = None;
    for r in &solved.road_network.roads {
        let thr = (r.half_w + 2.2).max(4.5);
        for i in 1..r.pts.len() {
            let a = r.pts[i - 1];
            let b = r.pts[i];
            let vx = b[0] - a[0];
            let vz = b[1] - a[1];
            let l2 = vx * vx + vz * vz;
            if l2 < 1e-5 {
                continue;
            }
            let u = (((pt[0] - a[0]) * vx + (pt[1] - a[1]) * vz) / l2).clamp(0.0, 1.0);
            let q = [a[0] + vx * u, a[1] + vz * u];
            let d = (pt[0] - q[0]).hypot(pt[1] - q[1]);
            if d < thr && d < best_d {
                best_d = d;
                best_q = Some(q);
            }
        }
    }
    best_q
}

fn snap_pt_to_guide_roads(pt: [f32; 2], tp: &TraceGuidePreview) -> Option<[f32; 2]> {
    let mut best_d = f32::INFINITY;
    let mut best_q = None;
    for r in &tp.roads {
        let thr = (r.width_m * 0.5 + 2.2).max(4.5);
        for i in 1..r.pts.len() {
            let a = r.pts[i - 1];
            let b = r.pts[i];
            let vx = b[0] - a[0];
            let vz = b[1] - a[1];
            let l2 = vx * vx + vz * vz;
            if l2 < 1e-5 {
                continue;
            }
            let u = (((pt[0] - a[0]) * vx + (pt[1] - a[1]) * vz) / l2).clamp(0.0, 1.0);
            let q = [a[0] + vx * u, a[1] + vz * u];
            let d = (pt[0] - q[0]).hypot(pt[1] - q[1]);
            if d < thr && d < best_d {
                best_d = d;
                best_q = Some(q);
            }
        }
    }
    best_q
}

fn rdp_2d(pts: &[[f32; 2]], eps: f32) -> Vec<[f32; 2]> {
    if pts.len() <= 2 {
        return pts.to_vec();
    }
    let a = pts[0];
    let b = *pts.last().unwrap();
    let mut max_d = 0.0f32;
    let mut idx = 0usize;
    for (i, p) in pts.iter().enumerate().skip(1).take(pts.len() - 2) {
        let d = pt_seg_dist(p[0], p[1], a[0], a[1], b[0], b[1]);
        if d > max_d {
            max_d = d;
            idx = i;
        }
    }
    if max_d > eps {
        let mut l = rdp_2d(&pts[..=idx], eps);
        let r = rdp_2d(&pts[idx..], eps);
        l.pop();
        l.extend(r);
        l
    } else {
        vec![a, b]
    }
}

/// Smooth a freehand mouse/trackpad drag gesture into a clean, C1-continuous, loop-free Cubic Bezier spline!
/// Pipeline: Uniform resample -> 2-pass Gaussian smooth -> straight-road snap -> RDP + min-anchor spacing -> Centripetal Catmull-Rom Bezier handles.
pub fn smooth_freehand_to_bezier(raw: &[[f32; 2]], smooth_level: f32, closed: bool) -> Vec<BezierNode> {
    if raw.len() < 2 {
        return Vec::new();
    }
    let sm = smooth_level.clamp(0.35, 4.5);

    // 1. Uniform arc-length resampling (removes cursor speed jitter)
    let mut pts = vec![raw[0]];
    let step = 1.4f32;
    for i in 1..raw.len() {
        let a = raw[i - 1];
        let b = raw[i];
        let seg = (b[0] - a[0]).hypot(b[1] - a[1]);
        if seg < 0.08 {
            continue;
        }
        let n = ((seg / step).ceil() as usize).max(1);
        for k in 1..=n {
            let t = k as f32 / n as f32;
            pts.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]);
        }
    }
    if pts.len() < 2 {
        return Vec::new();
    }

    // 2. Two-pass Gaussian/Laplacian pre-smoothing to strip hand tremor while pinning endpoints
    let n = pts.len();
    for _ in 0..2 {
        let prev = pts.clone();
        if closed && n >= 3 {
            for i in 0..n {
                let p0 = prev[(i + n - 1) % n];
                let p1 = prev[i];
                let p2 = prev[(i + 1) % n];
                pts[i] = [
                    p0[0] * 0.25 + p1[0] * 0.50 + p2[0] * 0.25,
                    p0[1] * 0.25 + p1[1] * 0.50 + p2[1] * 0.25,
                ];
            }
        } else if n >= 3 {
            for i in 1..(n - 1) {
                pts[i] = [
                    prev[i - 1][0] * 0.25 + prev[i][0] * 0.50 + prev[i + 1][0] * 0.25,
                    prev[i - 1][1] * 0.25 + prev[i][1] * 0.50 + prev[i + 1][1] * 0.25,
                ];
            }
        }
    }

    // 3. Straight-line snap for nearly-straight open strokes
    if !closed {
        let a = pts[0];
        let b = *pts.last().unwrap();
        let chord = (b[0] - a[0]).hypot(b[1] - a[1]);
        if chord >= 3.5 {
            let mut max_dev = 0.0f32;
            for p in &pts {
                max_dev = max_dev.max(pt_seg_dist(p[0], p[1], a[0], a[1], b[0], b[1]));
            }
            if max_dev <= (1.25 * sm).clamp(0.7, 3.0) && max_dev <= chord * 0.065 {
                let d = chord / 3.0;
                let tx = (b[0] - a[0]) / chord;
                let tz = (b[1] - a[1]) / chord;
                return vec![
                    BezierNode {
                        x: (a[0] * 10.0).round() / 10.0,
                        z: (a[1] * 10.0).round() / 10.0,
                        in_h: None,
                        out_h: Some(Pt2 { x: a[0] + tx * d, z: a[1] + tz * d }),
                    },
                    BezierNode {
                        x: (b[0] * 10.0).round() / 10.0,
                        z: (b[1] * 10.0).round() / 10.0,
                        in_h: Some(Pt2 { x: b[0] - tx * d, z: b[1] - tz * d }),
                        out_h: None,
                    },
                ];
            }
        }
    }

    // 4. RDP Simplification + minimum anchor separation so curves stay sleek & sculptural
    let eps = (1.35 * sm).clamp(0.65, 5.2);
    let mut anchors = if closed {
        let mut loop_pts = pts.clone();
        loop_pts.push(pts[0]);
        let mut simp = rdp_2d(&loop_pts, eps);
        if simp.len() > 2 {
            simp.pop();
        }
        simp
    } else {
        rdp_2d(&pts, eps)
    };

    let min_sep = (4.2 * sm).clamp(2.8, 11.0);
    if anchors.len() > 3 {
        let mut filtered = vec![anchors[0]];
        let end_i = if closed { anchors.len() } else { anchors.len() - 1 };
        for i in 1..end_i {
            let last = *filtered.last().unwrap();
            if (anchors[i][0] - last[0]).hypot(anchors[i][1] - last[1]) >= min_sep {
                filtered.push(anchors[i]);
            }
        }
        if !closed {
            let last_a = *anchors.last().unwrap();
            let last_f = *filtered.last().unwrap();
            if filtered.len() >= 2 && (last_a[0] - last_f[0]).hypot(last_a[1] - last_f[1]) < min_sep * 0.55 {
                *filtered.last_mut().unwrap() = last_a;
            } else {
                filtered.push(last_a);
            }
        }
        anchors = filtered;
    }
    if anchors.len() < 2 {
        return Vec::new();
    }

    // 5. Centripetal Catmull-Rom -> Cubic Bezier tangent handles (clamped <= 0.36 * chord -> zero loops!)
    let m = anchors.len();
    let tension = 0.33f32;
    let mut nodes: Vec<BezierNode> = Vec::with_capacity(m);
    for i in 0..m {
        let cur = anchors[i];
        let prev = if i > 0 {
            Some(anchors[i - 1])
        } else if closed {
            Some(anchors[m - 1])
        } else {
            None
        };
        let next = if i + 1 < m {
            Some(anchors[i + 1])
        } else if closed {
            Some(anchors[0])
        } else {
            None
        };

        let (in_h, out_h) = match (prev, next) {
            (Some(p0), Some(p2)) => {
                let d0 = (cur[0] - p0[0]).hypot(cur[1] - p0[1]).max(0.1);
                let d1 = (p2[0] - cur[0]).hypot(p2[1] - cur[1]).max(0.1);
                let v0 = [(cur[0] - p0[0]) / d0, (cur[1] - p0[1]) / d0];
                let v1 = [(p2[0] - cur[0]) / d1, (p2[1] - cur[1]) / d1];
                let mut tx = v0[0] + v1[0];
                let mut tz = v0[1] + v1[1];
                let tl = tx.hypot(tz);
                if tl > 1e-4 {
                    tx /= tl;
                    tz /= tl;
                } else {
                    tx = v1[0];
                    tz = v1[1];
                }
                let l_in = (d0 * tension).min(d0 * 0.40);
                let l_out = (d1 * tension).min(d1 * 0.40);
                (
                    Some(Pt2 { x: cur[0] - tx * l_in, z: cur[1] - tz * l_in }),
                    Some(Pt2 { x: cur[0] + tx * l_out, z: cur[1] + tz * l_out }),
                )
            }
            (None, Some(p2)) => {
                let d1 = (p2[0] - cur[0]).hypot(p2[1] - cur[1]).max(0.1);
                let tx = (p2[0] - cur[0]) / d1;
                let tz = (p2[1] - cur[1]) / d1;
                (None, Some(Pt2 { x: cur[0] + tx * d1 * tension, z: cur[1] + tz * d1 * tension }))
            }
            (Some(p0), None) => {
                let d0 = (cur[0] - p0[0]).hypot(cur[1] - p0[1]).max(0.1);
                let tx = (cur[0] - p0[0]) / d0;
                let tz = (cur[1] - p0[1]) / d0;
                (Some(Pt2 { x: cur[0] - tx * d0 * tension, z: cur[1] - tz * d0 * tension }), None)
            }
            (None, None) => (None, None),
        };
        nodes.push(BezierNode {
            x: (cur[0] * 10.0).round() / 10.0,
            z: (cur[1] * 10.0).round() / 10.0,
            in_h: in_h.map(|q| Pt2 { x: (q.x * 10.0).round() / 10.0, z: (q.z * 10.0).round() / 10.0 }),
            out_h: out_h.map(|q| Pt2 { x: (q.x * 10.0).round() / 10.0, z: (q.z * 10.0).round() / 10.0 }),
        });
    }
    // Natural relaxed open endpoint handles (aim halfway toward neighbor's handle for smoother start/end arcs!)
    if !closed && nodes.len() >= 3 {
        if let Some(h1) = nodes[1].in_h {
            let p0 = [nodes[0].x, nodes[0].z];
            nodes[0].out_h = Some(Pt2 {
                x: ((p0[0] + (h1.x - p0[0]) * 0.55) * 10.0).round() / 10.0,
                z: ((p0[1] + (h1.z - p0[1]) * 0.55) * 10.0).round() / 10.0,
            });
        }
        let last = nodes.len() - 1;
        if let Some(h_prev) = nodes[last - 1].out_h {
            let pe = [nodes[last].x, nodes[last].z];
            nodes[last].in_h = Some(Pt2 {
                x: ((pe[0] + (h_prev.x - pe[0]) * 0.55) * 10.0).round() / 10.0,
                z: ((pe[1] + (h_prev.z - pe[1]) * 0.55) * 10.0).round() / 10.0,
            });
        }
    }
    nodes
}

fn sample_bezier_nodes(nodes: &[BezierNode], closed: bool, step: f32) -> Vec<[f32; 2]> {
    if nodes.len() < 2 {
        return Vec::new();
    }
    let mut pts = Vec::new();
    let segs = if closed { nodes.len() } else { nodes.len() - 1 };
    for i in 0..segs {
        let a = &nodes[i];
        let b = &nodes[(i + 1) % nodes.len()];
        let c1 = a.out_h.unwrap_or(Pt2 { x: a.x, z: a.z });
        let c2 = b.in_h.unwrap_or(Pt2 { x: b.x, z: b.z });
        let approx = (b.x - a.x).hypot(b.z - a.z)
            + (c1.x - a.x).hypot(c1.z - a.z) * 0.5
            + (c2.x - b.x).hypot(c2.z - b.z) * 0.5;
        let n = ((approx / step).ceil() as usize).clamp(4, 36);
        for k in 0..n {
            let t = k as f32 / n as f32;
            let mt = 1.0 - t;
            pts.push([
                mt * mt * mt * a.x + 3.0 * mt * mt * t * c1.x + 3.0 * mt * t * t * c2.x + t * t * t * b.x,
                mt * mt * mt * a.z + 3.0 * mt * mt * t * c1.z + 3.0 * mt * t * t * c2.z + t * t * t * b.z,
            ]);
        }
    }
    if !closed {
        let last = nodes.last().unwrap();
        pts.push([last.x, last.z]);
    }
    pts
}

/// Convert any polyline (`Pt2` list) into Illustrator-editable cubic `BezierNode`s while keeping
/// every exact anchor position (`smooth = false` preserves straight segments with ready-to-grab 1/3 tangent
/// handles; `smooth = true` computes clean Catmull-Rom smooth curves!).
pub fn poly_pts_to_bezier_nodes(pts: &[Pt2], closed: bool, smooth: bool) -> Vec<BezierNode> {
    let n = pts.len();
    if n == 0 {
        return Vec::new();
    }
    if n == 1 {
        return vec![BezierNode { x: pts[0].x, z: pts[0].z, in_h: None, out_h: None }];
    }
    let r10 = |v: f32| (v * 10.0).round() / 10.0;
    let mut out = Vec::with_capacity(n);
    for i in 0..n {
        let p = pts[i];
        let prev = if i > 0 { Some(pts[i - 1]) } else if closed { Some(pts[n - 1]) } else { None };
        let next = if i + 1 < n { Some(pts[i + 1]) } else if closed { Some(pts[0]) } else { None };
        let (in_h, out_h) = if smooth {
            match (prev, next) {
                (Some(a), Some(b)) => {
                    let da = (p.x - a.x).hypot(p.z - a.z);
                    let db = (b.x - p.x).hypot(b.z - p.z);
                    let tx = b.x - a.x;
                    let tz = b.z - a.z;
                    let tl = tx.hypot(tz);
                    if tl > 1e-4 {
                        let ux = tx / tl;
                        let uz = tz / tl;
                        let li = (da * 0.32).min(tl * 0.28);
                        let lo = (db * 0.32).min(tl * 0.28);
                        (
                            Some(Pt2 { x: r10(p.x - ux * li), z: r10(p.z - uz * li) }),
                            Some(Pt2 { x: r10(p.x + ux * lo), z: r10(p.z + uz * lo) }),
                        )
                    } else {
                        (None, None)
                    }
                }
                (None, Some(b)) => (None, Some(Pt2 { x: r10(p.x + (b.x - p.x) / 3.0), z: r10(p.z + (b.z - p.z) / 3.0) })),
                (Some(a), None) => (Some(Pt2 { x: r10(p.x + (a.x - p.x) / 3.0), z: r10(p.z + (a.z - p.z) / 3.0) }), None),
                (None, None) => (None, None),
            }
        } else {
            // Shape-preserving 1/3 tangent handles so road stays 100% identical until user drags a handle!
            let ih = prev.map(|a| Pt2 { x: r10(p.x + (a.x - p.x) / 3.0), z: r10(p.z + (a.z - p.z) / 3.0) });
            let oh = next.map(|b| Pt2 { x: r10(p.x + (b.x - p.x) / 3.0), z: r10(p.z + (b.z - p.z) / 3.0) });
            (ih, oh)
        };
        out.push(BezierNode { x: r10(p.x), z: r10(p.z), in_h, out_h });
    }
    out
}

/// Toggle a Bezier anchor between Smooth (symmetric G1 tangent handles) and Sharp Corner (retracted handles).
pub fn toggle_bezier_anchor_smooth(nodes: &mut [BezierNode], idx: usize, closed: bool) {
    let n = nodes.len();
    if idx >= n || n < 2 {
        return;
    }
    let nd = nodes[idx];
    let has_smooth = match (nd.in_h, nd.out_h) {
        (Some(ih), Some(oh)) => {
            let v1 = [ih.x - nd.x, ih.z - nd.z];
            let v2 = [oh.x - nd.x, oh.z - nd.z];
            let l1 = v1[0].hypot(v1[1]);
            let l2 = v2[0].hypot(v2[1]);
            l1 > 0.2 && l2 > 0.2 && (v1[0] * v2[0] + v1[1] * v2[1]) / (l1 * l2) < -0.82
        }
        (Some(ih), None) => (ih.x - nd.x).hypot(ih.z - nd.z) > 0.2,
        (None, Some(oh)) => (oh.x - nd.x).hypot(oh.z - nd.z) > 0.2,
        (None, None) => false,
    };
    if has_smooth {
        nodes[idx].in_h = None;
        nodes[idx].out_h = None;
    } else {
        let r10 = |v: f32| (v * 10.0).round() / 10.0;
        let prev = if idx > 0 { Some(nodes[idx - 1]) } else if closed { Some(nodes[n - 1]) } else { None };
        let next = if idx + 1 < n { Some(nodes[idx + 1]) } else if closed { Some(nodes[0]) } else { None };
        match (prev, next) {
            (Some(a), Some(b)) => {
                let da = (nd.x - a.x).hypot(nd.z - a.z);
                let db = (b.x - nd.x).hypot(b.z - nd.z);
                let tx = b.x - a.x;
                let tz = b.z - a.z;
                let tl = tx.hypot(tz).max(1e-4);
                let ux = tx / tl;
                let uz = tz / tl;
                let li = (da * 0.34).max(1.5);
                let lo = (db * 0.34).max(1.5);
                nodes[idx].in_h = Some(Pt2 { x: r10(nd.x - ux * li), z: r10(nd.z - uz * li) });
                nodes[idx].out_h = Some(Pt2 { x: r10(nd.x + ux * lo), z: r10(nd.z + uz * lo) });
            }
            (None, Some(b)) => {
                nodes[idx].out_h = Some(Pt2 { x: r10(nd.x + (b.x - nd.x) / 3.0), z: r10(nd.z + (b.z - nd.z) / 3.0) });
            }
            (Some(a), None) => {
                nodes[idx].in_h = Some(Pt2 { x: r10(nd.x + (a.x - nd.x) / 3.0), z: r10(nd.z + (a.z - nd.z) / 3.0) });
            }
            (None, None) => {}
        }
    }
}

fn eval_cubic_seg(a: &BezierNode, b: &BezierNode, t: f32) -> [f32; 2] {
    let p0 = [a.x, a.z];
    let p1 = a.out_h.map(|h| [h.x, h.z]).unwrap_or(p0);
    let p3 = [b.x, b.z];
    let p2 = b.in_h.map(|h| [h.x, h.z]).unwrap_or(p3);
    let mt = 1.0 - t;
    let b0 = mt * mt * mt;
    let b1 = 3.0 * mt * mt * t;
    let b2 = 3.0 * mt * t * t;
    let b3 = t * t * t;
    [
        b0 * p0[0] + b1 * p1[0] + b2 * p2[0] + b3 * p3[0],
        b0 * p0[1] + b1 * p1[1] + b2 * p2[1] + b3 * p3[1],
    ]
}

/// Exact De Casteljau cubic Bezier subdivision — inserts a new anchor at `t` on segment `seg_idx`
/// WITHOUT changing the existing curve geometry by even 0.1 mm (Illustrator Add Anchor Point tool)!
fn insert_bezier_node_at_t(nodes: &mut Vec<BezierNode>, closed: bool, seg_idx: usize, t: f32) -> usize {
    let n = nodes.len();
    if n < 2 || seg_idx >= n {
        return 0;
    }
    let next_idx = if seg_idx + 1 < n {
        seg_idx + 1
    } else if closed {
        0
    } else {
        return seg_idx;
    };
    let a = nodes[seg_idx];
    let b = nodes[next_idx];
    let p0 = [a.x, a.z];
    let p1 = a.out_h.map(|h| [h.x, h.z]).unwrap_or(p0);
    let p3 = [b.x, b.z];
    let p2 = b.in_h.map(|h| [h.x, h.z]).unwrap_or(p3);
    let lerp = |u: [f32; 2], v: [f32; 2]| -> [f32; 2] { [u[0] + (v[0] - u[0]) * t, u[1] + (v[1] - u[1]) * t] };
    let r10 = |v: f32| (v * 10.0).round() / 10.0;
    let q0 = lerp(p0, p1);
    let q1 = lerp(p1, p2);
    let q2 = lerp(p2, p3);
    let r0 = lerp(q0, q1);
    let r1 = lerp(q1, q2);
    let s = lerp(r0, r1);
    nodes[seg_idx].out_h = Some(Pt2 { x: r10(q0[0]), z: r10(q0[1]) });
    nodes[next_idx].in_h = Some(Pt2 { x: r10(q2[0]), z: r10(q2[1]) });
    let ins_idx = seg_idx + 1;
    nodes.insert(
        ins_idx,
        BezierNode {
            x: r10(s[0]),
            z: r10(s[1]),
            in_h: Some(Pt2 { x: r10(r0[0]), z: r10(r0[1]) }),
            out_h: Some(Pt2 { x: r10(r1[0]), z: r10(r1[1]) }),
        },
    );
    ins_idx
}

fn hit_bezier_midpoints(nodes: &[BezierNode], closed: bool, wx: f32, wz: f32, tol: f32) -> Option<(usize, [f32; 2])> {
    let segs = if closed { nodes.len() } else { nodes.len().saturating_sub(1) };
    let mut best: Option<(usize, [f32; 2], f32)> = None;
    for i in 0..segs {
        let mp = eval_cubic_seg(&nodes[i], &nodes[(i + 1) % nodes.len()], 0.5);
        let d = (wx - mp[0]).hypot(wz - mp[1]);
        if d < tol && best.map(|b| d < b.2).unwrap_or(true) {
            best = Some((i, mp, d));
        }
    }
    best.map(|(i, mp, _)| (i, mp))
}

fn hit_bezier_curve_seg(nodes: &[BezierNode], closed: bool, wx: f32, wz: f32, tol: f32) -> Option<(usize, f32, [f32; 2])> {
    let segs = if closed { nodes.len() } else { nodes.len().saturating_sub(1) };
    let mut best: Option<(usize, f32, [f32; 2], f32)> = None;
    for i in 0..segs {
        let a = &nodes[i];
        let b = &nodes[(i + 1) % nodes.len()];
        for k in 2..=14 {
            let t = k as f32 / 16.0;
            let q = eval_cubic_seg(a, b, t);
            let d = (wx - q[0]).hypot(wz - q[1]);
            if d < tol && best.map(|bb| d < bb.3).unwrap_or(true) {
                best = Some((i, t, q, d));
            }
        }
    }
    best.map(|(i, t, q, _)| (i, t, q))
}

/// Illustrator Direct Segment Reshape: dragging directly on a cubic segment smoothly pulls `out_h` and `in_h`
/// so the curve tracks 1:1 under the cursor!
fn update_bezier_curve_seg_drag(
    nodes: &mut [BezierNode],
    closed: bool,
    seg_idx: usize,
    t: f32,
    start_w: [f32; 2],
    orig_out: Pt2,
    orig_in: Pt2,
    wx: f32,
    wz: f32,
) {
    let n = nodes.len();
    if n < 2 || seg_idx >= n {
        return;
    }
    let next_idx = if seg_idx + 1 < n {
        seg_idx + 1
    } else if closed {
        0
    } else {
        return;
    };
    let dx = wx - start_w[0];
    let dz = wz - start_w[1];
    let tc = t.clamp(0.15, 0.85);
    let mt = 1.0 - tc;
    let b1 = 3.0 * mt * mt * tc;
    let b2 = 3.0 * mt * tc * tc;
    let denom = (b1 * b1 + b2 * b2).max(0.05);
    let w1 = b1 / denom;
    let w2 = b2 / denom;
    let r10 = |v: f32| (v * 10.0).round() / 10.0;
    nodes[seg_idx].out_h = Some(Pt2 { x: r10(orig_out.x + dx * w1), z: r10(orig_out.z + dz * w1) });
    nodes[next_idx].in_h = Some(Pt2 { x: r10(orig_in.x + dx * w2), z: r10(orig_in.z + dz * w2) });
}

fn draw_poly_handles(
    painter: &egui::Painter,
    w2s: impl Fn(f32, f32) -> Pos2,
    pts: &[Pt2],
    closed: bool,
    hover_w: Option<[f32; 2]>,
    zoom: f32,
) {
    let tol = (11.5 / zoom).max(0.75);
    let segs = if closed { pts.len() } else { pts.len().saturating_sub(1) };
    // Crisp curve spine overlay
    for i in 0..segs {
        let a = pts[i];
        let b = pts[(i + 1) % pts.len()];
        painter.line_segment(
            [w2s(a.x, a.z), w2s(b.x, b.z)],
            EStroke::new(2.0_f32, Color32::from_rgba_unmultiplied(56, 232, 158, 175)),
        );
        let mx = (a.x + b.x) * 0.5;
        let mz = (a.z + b.z) * 0.5;
        let hov = hover_w.map(|h| (h[0] - mx).hypot(h[1] - mz) < tol * 0.95).unwrap_or(false);
        let ms = w2s(mx, mz);
        let rad = if hov { 6.0 } else { 4.2 };
        painter.circle_filled(
            ms,
            rad,
            if hov { Color32::from_rgb(255, 224, 92) } else { Color32::from_rgba_unmultiplied(56, 232, 158, 95) },
        );
        painter.circle_stroke(
            ms,
            rad,
            EStroke::new(1.2_f32, if hov { Color32::WHITE } else { Color32::from_rgb(56, 232, 158) }),
        );
    }
    for pt in pts {
        let hov = hover_w.map(|h| (h[0] - pt.x).hypot(h[1] - pt.z) < tol * 1.15).unwrap_or(false);
        let ps = w2s(pt.x, pt.z);
        let sz = if hov { 11.5 } else { 9.0 };
        painter.rect_filled(
            Rect::from_center_size(ps, Vec2::splat(sz)),
            1.5,
            if hov { Color32::from_rgb(255, 224, 92) } else { Color32::from_rgb(56, 232, 158) },
        );
        painter.rect_stroke(
            Rect::from_center_size(ps, Vec2::splat(sz)),
            1.5,
            EStroke::new(1.4_f32, Color32::WHITE),
            egui::StrokeKind::Middle,
        );
    }
}

fn draw_spline_hint_pill(painter: &egui::Painter, rect: Rect, is_bezier: bool) {
    let text = if is_bezier {
        "✒ Bezier Spline: Drag ■ anchor · Drag ○ handle (Alt=break) · Alt+Drag ■ = pull handles · Dbl-Click ■ = smooth/corner · Click + = insert · Drag curve = bend · Shift+Click ■ = delete"
    } else {
        "✒ Spline: Drag ■ point · Drag curve or Alt+Drag ■ or Dbl-Click ■ = Bezier handles · Click + = insert · Shift+Click ■ = delete"
    };
    let pill = Rect::from_center_size(
        Pos2::new(rect.center().x, rect.bottom() - 16.0),
        Vec2::new((rect.width() - 28.0).min(860.0), 20.0),
    );
    painter.rect_filled(pill, 4.0, Color32::from_rgba_unmultiplied(12, 18, 28, 225));
    painter.rect_stroke(pill, 4.0, EStroke::new(1.0_f32, Color32::from_rgb(84, 218, 255)), egui::StrokeKind::Inside);
    painter.text(
        pill.center(),
        egui::Align2::CENTER_CENTER,
        text,
        FontId::monospace(9.5),
        Color32::from_rgb(218, 240, 255),
    );
}

fn draw_bezier_handles(
    painter: &egui::Painter,
    w2s: impl Fn(f32, f32) -> Pos2,
    nodes: &[BezierNode],
    closed: bool,
    hover_w: Option<[f32; 2]>,
    zoom: f32,
) {
    let tol = (11.5 / zoom).max(0.75);
    let hov_hit = hover_w.and_then(|h| hit_bezier_nodes(nodes, h[0], h[1], tol));
    let hov_mid = if hov_hit.is_none() {
        hover_w.and_then(|h| hit_bezier_midpoints(nodes, closed, h[0], h[1], tol * 0.9))
    } else {
        None
    };

    // 1. Crisp cyan curve spine overlay along the cubic spline!
    let spine = sample_bezier_nodes(nodes, closed, 1.2);
    if spine.len() >= 2 {
        let s_pts: Vec<Pos2> = spine.iter().map(|q| w2s(q[0], q[1])).collect();
        painter.add(egui::Shape::line(
            s_pts,
            EStroke::new(2.2_f32, Color32::from_rgba_unmultiplied(84, 218, 255, 200)),
        ));
    }

    // 2. Segment `+` midpoint insertion markers (exact De Casteljau insert on click!)
    let segs = if closed { nodes.len() } else { nodes.len().saturating_sub(1) };
    for i in 0..segs {
        let mp = eval_cubic_seg(&nodes[i], &nodes[(i + 1) % nodes.len()], 0.5);
        let is_hov = hov_mid.map(|(si, _)| si == i).unwrap_or(false);
        let ms = w2s(mp[0], mp[1]);
        let r = if is_hov { 6.2 } else { 4.2 };
        painter.circle_filled(
            ms,
            r,
            if is_hov { Color32::from_rgb(255, 224, 92) } else { Color32::from_rgba_unmultiplied(84, 218, 255, 90) },
        );
        painter.circle_stroke(
            ms,
            r,
            EStroke::new(1.2_f32, if is_hov { Color32::WHITE } else { Color32::from_rgb(84, 218, 255) }),
        );
        if is_hov {
            painter.line_segment([Pos2::new(ms.x - 3.0, ms.y), Pos2::new(ms.x + 3.0, ms.y)], EStroke::new(1.4_f32, Color32::from_rgb(16, 22, 30)));
            painter.line_segment([Pos2::new(ms.x, ms.y - 3.0), Pos2::new(ms.x, ms.y + 3.0)], EStroke::new(1.4_f32, Color32::from_rgb(16, 22, 30)));
        }
    }

    // 3. Tangent handle arms + circular draggable knobs + square anchors!
    for (i, nd) in nodes.iter().enumerate() {
        let ps = w2s(nd.x, nd.z);
        for (part, h_opt) in [(1u8, nd.in_h), (2u8, nd.out_h)] {
            if let Some(h) = h_opt {
                let hs = w2s(h.x, h.z);
                let is_hov = hov_hit == Some((i, part));
                painter.line_segment(
                    [ps, hs],
                    EStroke::new(
                        if is_hov { 2.2_f32 } else { 1.5_f32 },
                        if is_hov { Color32::from_rgb(255, 224, 92) } else { Color32::from_rgba_unmultiplied(84, 218, 255, 215) },
                    ),
                );
                let rad = if is_hov { 6.8 } else { 5.0 };
                painter.circle_filled(
                    hs,
                    rad,
                    if is_hov { Color32::from_rgb(255, 224, 92) } else { Color32::from_rgb(84, 218, 255) },
                );
                painter.circle_stroke(
                    hs,
                    rad,
                    EStroke::new(1.4_f32, if is_hov { Color32::WHITE } else { Color32::from_rgb(12, 22, 34) }),
                );
            }
        }
        let is_smooth = match (nd.in_h, nd.out_h) {
            (Some(ih), Some(oh)) => {
                let v1 = [ih.x - nd.x, ih.z - nd.z];
                let v2 = [oh.x - nd.x, oh.z - nd.z];
                let l1 = v1[0].hypot(v1[1]);
                let l2 = v2[0].hypot(v2[1]);
                l1 > 0.15 && l2 > 0.15 && (v1[0] * v2[0] + v1[1] * v2[1]) / (l1 * l2) < -0.82
            }
            (Some(_), None) | (None, Some(_)) => true,
            _ => false,
        };
        let is_hov = hov_hit == Some((i, 0));
        let sz = if is_hov { 12.0 } else { 9.5 };
        let fill = if is_hov {
            Color32::from_rgb(255, 224, 92)
        } else if is_smooth {
            Color32::from_rgb(56, 232, 158)
        } else {
            Color32::from_rgb(245, 166, 68)
        };
        painter.rect_filled(Rect::from_center_size(ps, Vec2::splat(sz)), 1.5, fill);
        painter.rect_stroke(
            Rect::from_center_size(ps, Vec2::splat(sz)),
            1.5,
            EStroke::new(if is_hov { 2.0_f32 } else { 1.4_f32 }, Color32::WHITE),
            egui::StrokeKind::Middle,
        );
    }
}

fn hit_bezier_nodes(nodes: &[BezierNode], wx: f32, wz: f32, tol: f32) -> Option<(usize, u8)> {
    // Illustrator handle-first priority: check tangent handles FIRST when separated from anchor,
    // so dragging cyan handles NEVER gets accidentally intercepted by the anchor!
    let mut best_h: Option<(usize, u8, f32)> = None;
    for (i, nd) in nodes.iter().enumerate() {
        if let Some(ih) = nd.in_h {
            if (ih.x - nd.x).hypot(ih.z - nd.z) >= tol * 0.35 {
                let d = (wx - ih.x).hypot(wz - ih.z);
                if d < tol * 1.25 && best_h.map(|b| d < b.2).unwrap_or(true) {
                    best_h = Some((i, 1, d));
                }
            }
        }
        if let Some(oh) = nd.out_h {
            if (oh.x - nd.x).hypot(oh.z - nd.z) >= tol * 0.35 {
                let d = (wx - oh.x).hypot(wz - oh.z);
                if d < tol * 1.25 && best_h.map(|b| d < b.2).unwrap_or(true) {
                    best_h = Some((i, 2, d));
                }
            }
        }
    }
    if let Some((i, p, _)) = best_h {
        return Some((i, p));
    }
    // Then check anchors
    let mut best_a: Option<(usize, f32)> = None;
    for (i, nd) in nodes.iter().enumerate() {
        let d = (wx - nd.x).hypot(wz - nd.z);
        if d < tol * 1.15 && best_a.map(|b| d < b.1).unwrap_or(true) {
            best_a = Some((i, d));
        }
    }
    best_a.map(|(i, _)| (i, 0))
}

fn update_bezier_node_drag(nd: &mut BezierNode, part: u8, wx: f32, wz: f32, break_symmetry: bool) {
    let nx = (wx * 10.0).round() / 10.0;
    let nz = (wz * 10.0).round() / 10.0;
    match part {
        0 => {
            // Translate anchor + both handles together
            let dx = nx - nd.x;
            let dz = nz - nd.z;
            nd.x = nx;
            nd.z = nz;
            if let Some(ih) = &mut nd.in_h {
                ih.x = ((ih.x + dx) * 10.0).round() / 10.0;
                ih.z = ((ih.z + dz) * 10.0).round() / 10.0;
            }
            if let Some(oh) = &mut nd.out_h {
                oh.x = ((oh.x + dx) * 10.0).round() / 10.0;
                oh.z = ((oh.z + dz) * 10.0).round() / 10.0;
            }
        }
        3 => {
            // Alt+Drag Anchor = Illustrator Anchor Point tool: lock anchor, pull symmetric smooth handles out!
            let dx = nx - nd.x;
            let dz = nz - nd.z;
            nd.out_h = Some(Pt2 { x: nx, z: nz });
            nd.in_h = Some(Pt2 {
                x: ((nd.x - dx) * 10.0).round() / 10.0,
                z: ((nd.z - dz) * 10.0).round() / 10.0,
            });
        }
        1 => {
            nd.in_h = Some(Pt2 { x: nx, z: nz });
            if !break_symmetry {
                if let Some(oh) = &mut nd.out_h {
                    let old_len = (oh.x - nd.x).hypot(oh.z - nd.z);
                    let dx = nd.x - nx;
                    let dz = nd.z - nz;
                    let nl = dx.hypot(dz);
                    if nl > 0.05 {
                        let use_len = if old_len > 0.15 { old_len } else { nl };
                        oh.x = ((nd.x + dx / nl * use_len) * 10.0).round() / 10.0;
                        oh.z = ((nd.z + dz / nl * use_len) * 10.0).round() / 10.0;
                    }
                }
            }
        }
        _ => {
            nd.out_h = Some(Pt2 { x: nx, z: nz });
            if !break_symmetry {
                if let Some(ih) = &mut nd.in_h {
                    let old_len = (ih.x - nd.x).hypot(ih.z - nd.z);
                    let dx = nd.x - nx;
                    let dz = nd.z - nz;
                    let nl = dx.hypot(dz);
                    if nl > 0.05 {
                        let use_len = if old_len > 0.15 { old_len } else { nl };
                        ih.x = ((nd.x + dx / nl * use_len) * 10.0).round() / 10.0;
                        ih.z = ((nd.z + dz / nl * use_len) * 10.0).round() / 10.0;
                    }
                }
            }
        }
    }
}
