use crate::catalogue::{wall_spec, CELL_SIZE};
use crate::model::{
    key_of, BezierNode, BuildingTransform, PlacedProp, Pt2, Scene, Selection, Tool, WallStroke,
};
use crate::renderer_3d::FlyCamera;
use crate::road_solver::sample_wall;
use crate::wfc_solver::{local_to_world_xf, world_to_local_xf, SolvedScene};
use eframe::egui::{self, Color32, FontId, Pos2, Rect, Stroke as EStroke};
use glam::{Mat4, Vec3, Vec4};
use std::time::{Instant, SystemTime, UNIX_EPOCH};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum GizmoMode {
    All,
    Move,
    Rotate,
    Scale,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum GizmoHandle {
    AxisX,
    AxisY,
    AxisZ,
    PlaneXZ,
    RotateY,
    ScaleAxis(u8), // 0=X, 1=Y, 2=Z, 3=Uniform
    Vertex(usize),
}

#[derive(Debug, Clone)]
enum DragStartState {
    Building {
        base_id: String,
        orig_tf: BuildingTransform,
    },
    Prop {
        uid: String,
        orig_pos: [f32; 3],
        orig_angle: f32,
        orig_scale: f32,
    },
    Marker {
        uid: String,
        orig_xz: [f32; 2],
    },
    TerrainNode {
        uid: String,
        orig_xz: [f32; 2],
        orig_h: f32,
    },
    WallAll {
        uid: String,
        orig_pts: Vec<[f32; 2]>,
        orig_nodes: Option<Vec<BezierNode>>,
    },
    WallVertex {
        uid: String,
        idx: usize,
        orig_pt: [f32; 2],
    },
    StrokeAll {
        uid: String,
        orig_pts: Vec<[f32; 2]>,
    },
    StrokeVertex {
        uid: String,
        idx: usize,
        orig_pt: [f32; 2],
    },
}

#[derive(Debug, Clone)]
struct ActiveDrag {
    handle: GizmoHandle,
    origin: Vec3,
    ax_x: Vec3,
    ax_z: Vec3,
    local_space: bool,
    start_param: f32,
    start_plane_hit: Vec3,
    start_angle_rad: f32,
    start_mouse: Pos2,
    current_label: String,
    state: DragStartState,
    moved: bool,
    cloned: bool,
}

pub struct Gizmo3DResult {
    pub consumed_pointer: bool,
    pub changed: bool,
    pub commit_label: Option<(String, String)>,
    pub status_hint: Option<String>,
}

impl Default for Gizmo3DResult {
    fn default() -> Self {
        Self {
            consumed_pointer: false,
            changed: false,
            commit_label: None,
            status_hint: None,
        }
    }
}

pub struct Gizmo3DState {
    pub mode: GizmoMode,
    pub local_space: bool,
    drag: Option<ActiveDrag>,
    hovered: Option<GizmoHandle>,
    last_rebuild: Instant,
}

impl Default for Gizmo3DState {
    fn default() -> Self {
        Self {
            mode: GizmoMode::All,
            local_space: false,
            drag: None,
            hovered: None,
            last_rebuild: Instant::now(),
        }
    }
}

impl Gizmo3DState {
    pub fn is_dragging(&self) -> bool {
        self.drag.is_some()
    }

    pub fn is_hovering_handle(&self) -> bool {
        self.hovered.is_some()
    }

    /// World-space anchor point & transform capability flags for the currently selected object.
    /// Returns `(world_origin, supports_y, supports_rotate, supports_scale)`.
    pub fn selection_anchor(
        scene: &Scene,
        solved: &SolvedScene,
        sel: &Selection,
    ) -> Option<(Vec3, bool, bool, bool)> {
        match sel {
            Selection::Building { building_id, .. } => {
                let b = solved.buildings.iter().find(|b| &b.base_id == building_id)?;
                let cx = b.world_bounds.cx;
                let cz = b.world_bounds.cz;
                let h = (b.style.max_floors.max(1) as f32 * b.style.story_height * 0.5).clamp(1.6, 6.0);
                Some((Vec3::new(cx, b.base_y + h, cz), true, true, false))
            }
            Selection::Prop { uid } => {
                let p = scene.props.iter().find(|p| &p.uid == uid)?;
                let gy = solved.terrain.height(p.x, p.z);
                let cy = gy + p.y + (p.bounds[1] * p.scale * 0.45).clamp(0.4, 3.0);
                Some((Vec3::new(p.x, cy, p.z), true, true, true))
            }
            Selection::Marker { uid } => {
                let m = scene.markers.iter().find(|m| &m.uid == uid)?;
                let gy = solved.terrain.height(m.x, m.z);
                Some((Vec3::new(m.x, gy + 1.6, m.z), false, false, false))
            }
            Selection::TerrainNode { uid } => {
                let tn = scene.terrain_nodes.iter().find(|t| &t.uid == uid)?;
                let gy = solved.terrain.height(tn.x, tn.z);
                Some((Vec3::new(tn.x, gy + 1.2, tn.z), true, false, false))
            }
            Selection::Wall { uid } => {
                let w = scene.walls.iter().find(|w| &w.uid == uid)?;
                let pts = wall_ctrl_pts(w);
                if pts.is_empty() {
                    return None;
                }
                let (mut sx, mut sz) = (0.0, 0.0);
                for p in &pts {
                    sx += p[0];
                    sz += p[1];
                }
                let cx = sx / pts.len() as f32;
                let cz = sz / pts.len() as f32;
                let gy = solved.terrain.height(cx, cz);
                Some((Vec3::new(cx, gy + 1.4, cz), false, true, false))
            }
            Selection::Stroke { uid } => {
                let s = scene.strokes.iter().find(|s| &s.uid == uid)?;
                let pts = stroke_ctrl_pts(s);
                if pts.is_empty() {
                    return None;
                }
                let (mut sx, mut sz) = (0.0, 0.0);
                for p in &pts {
                    sx += p[0];
                    sz += p[1];
                }
                let cx = sx / pts.len() as f32;
                let cz = sz / pts.len() as f32;
                let gy = solved.terrain.height(cx, cz);
                Some((Vec3::new(cx, gy + 0.8, cz), false, false, false))
            }
            Selection::District { .. } => None,
        }
    }

    /// World XZ centroid of any selection (including Districts) for unified 2D+3D camera framing.
    pub fn selection_world_xz(scene: &Scene, solved: &SolvedScene, sel: &Selection) -> Option<[f32; 2]> {
        if let Some((anchor, _, _, _)) = Self::selection_anchor(scene, solved, sel) {
            return Some([anchor.x, anchor.z]);
        }
        if let Selection::District { id } = sel {
            if let Some(d) = scene.districts.iter().find(|d| &d.id == id) {
                if !d.points.is_empty() {
                    let n = d.points.len() as f32;
                    let cx = d.points.iter().map(|p| p.x).sum::<f32>() / n;
                    let cz = d.points.iter().map(|p| p.z).sum::<f32>() / n;
                    return Some([cx, cz]);
                }
            }
        }
        None
    }

    /// Local yaw angle (radians) of the selected Building or Prop for Local-space gizmo axes.
    pub fn selection_yaw(scene: &Scene, solved: &SolvedScene, sel: &Selection) -> Option<f32> {
        match sel {
            Selection::Building { building_id, .. } => solved
                .buildings
                .iter()
                .find(|b| &b.base_id == building_id)
                .map(|b| b.xform.angle),
            Selection::Prop { uid } => scene
                .props
                .iter()
                .find(|p| &p.uid == uid)
                .map(|p| p.angle),
            _ => None,
        }
    }

    /// Focus 3D camera neatly onto the selected object (`F` key, Unity/Unreal Frame Selected!).
    pub fn focus_camera_on_selection(
        scene: &Scene,
        solved: &SolvedScene,
        sel: &Selection,
        cam: &mut FlyCamera,
    ) -> bool {
        if let Some((anchor, _, _, _)) = Self::selection_anchor(scene, solved, sel) {
            let dist = match sel {
                Selection::Building { building_id, .. } => solved
                    .buildings
                    .iter()
                    .find(|b| &b.base_id == building_id)
                    .map(|b| (b.world_bounds.w.hypot(b.world_bounds.d) * 1.15).clamp(16.0, 62.0))
                    .unwrap_or(28.0),
                Selection::Prop { uid } => scene
                    .props
                    .iter()
                    .find(|p| &p.uid == uid)
                    .map(|p| (p.bounds[0].max(p.bounds[2]) * p.scale * 3.2).clamp(6.0, 22.0))
                    .unwrap_or(10.0),
                _ => 24.0,
            };
            cam.focus_point(anchor.x, anchor.z, dist, (anchor.y + dist * 0.55).clamp(4.0, 85.0));
            return true;
        }
        if let Some([cx, cz]) = Self::selection_world_xz(scene, solved, sel) {
            cam.focus_point(cx, cz, 48.0, 36.0);
            return true;
        }
        false
    }

    /// Duplicate currently selected object (`Cmd+D` or `Alt+Drag` clone!) and select the new copy.
    pub fn duplicate_selection(
        scene: &mut Scene,
        _solved: &SolvedScene,
        sel: &mut Option<Selection>,
        offset_xz: [f32; 2],
    ) -> Option<(String, String)> {
        let cur = sel.clone()?;
        let tag = (epoch_nanos() % 1_000_000) as u64;
        match cur {
            Selection::Prop { uid } => {
                let mut clone = scene.props.iter().find(|p| p.uid == uid)?.clone();
                let new_uid = format!("prop_{}", epoch_nanos());
                clone.uid = new_uid.clone();
                clone.x = ((clone.x + offset_xz[0]) * 100.0).round() / 100.0;
                clone.z = ((clone.z + offset_xz[1]) * 100.0).round() / 100.0;
                let title = if clone.title.is_empty() {
                    clone.asset_id.clone()
                } else {
                    clone.title.clone()
                };
                scene.props.push(clone);
                *sel = Some(Selection::Prop { uid: new_uid });
                Some((format!("Duplicate Prop {}", title), "⧉".into()))
            }
            Selection::Building { building_id, .. } => {
                let orig_cells: Vec<(i32, i32, crate::model::CellData)> = scene
                    .cells
                    .iter()
                    .filter(|(_, c)| c.building_id == building_id)
                    .filter_map(|(k, c)| {
                        let mut sp = k.split(',');
                        let gx = sp.next()?.parse::<i32>().ok()?;
                        let gz = sp.next()?.parse::<i32>().ok()?;
                        Some((gx, gz, c.clone()))
                    })
                    .collect();
                if orig_cells.is_empty() {
                    return None;
                }
                // Find nearest unoccupied grid offset (dgx, dgz) so cell BTreeMap keys never collide,
                // then compensate ox/oz so the duplicate spawns at the exact requested world offset!
                let mut found_off = None;
                'search: for r in 1..=90i32 {
                    for dgx in -r..=r {
                        for dgz in [-r, r] {
                            if orig_cells
                                .iter()
                                .all(|(gx, gz, _)| !scene.cells.contains_key(&key_of(gx + dgx, gz + dgz)))
                            {
                                found_off = Some((dgx, dgz));
                                break 'search;
                            }
                        }
                    }
                    for dgz in (-r + 1)..r {
                        for dgx in [-r, r] {
                            if orig_cells
                                .iter()
                                .all(|(gx, gz, _)| !scene.cells.contains_key(&key_of(gx + dgx, gz + dgz)))
                            {
                                found_off = Some((dgx, dgz));
                                break 'search;
                            }
                        }
                    }
                }
                let (dgx, dgz) = found_off?;
                let new_bid = format!("{}_c{}", building_id, tag % 10_000);
                let mut first_cell = None;
                for (gx, gz, mut c) in orig_cells {
                    let ngx = gx + dgx;
                    let ngz = gz + dgz;
                    let nk = key_of(ngx, ngz);
                    c.building_id = new_bid.clone();
                    if first_cell.is_none() {
                        first_cell = Some((nk.clone(), ngx, ngz));
                    }
                    scene.cells.insert(nk, c);
                }
                let mut tf = scene.transforms.get(&building_id).copied().unwrap_or_default();
                tf.ox = ((tf.ox - dgx as f32 * CELL_SIZE + offset_xz[0]) * 100.0).round() / 100.0;
                tf.oz = ((tf.oz - dgz as f32 * CELL_SIZE + offset_xz[1]) * 100.0).round() / 100.0;
                scene.transforms.insert(new_bid.clone(), tf);
                if let Some((cell_key, gx, gz)) = first_cell {
                    *sel = Some(Selection::Building {
                        building_id: new_bid.clone(),
                        cell_key,
                        gx,
                        gz,
                    });
                }
                Some((format!("Duplicate Building {}", building_id), "⧉".into()))
            }
            Selection::Marker { uid } => {
                let mut clone = scene.markers.iter().find(|m| m.uid == uid)?.clone();
                let new_uid = format!("m_{}", epoch_nanos());
                clone.uid = new_uid.clone();
                clone.x = ((clone.x + offset_xz[0]) * 100.0).round() / 100.0;
                clone.z = ((clone.z + offset_xz[1]) * 100.0).round() / 100.0;
                scene.markers.push(clone);
                *sel = Some(Selection::Marker { uid: new_uid });
                Some(("Duplicate Marker".into(), "⧉".into()))
            }
            Selection::TerrainNode { uid } => {
                let mut clone = scene.terrain_nodes.iter().find(|t| t.uid == uid)?.clone();
                let new_uid = format!("tn_{}", epoch_nanos());
                clone.uid = new_uid.clone();
                clone.x = ((clone.x + offset_xz[0]) * 100.0).round() / 100.0;
                clone.z = ((clone.z + offset_xz[1]) * 100.0).round() / 100.0;
                scene.terrain_nodes.push(clone);
                *sel = Some(Selection::TerrainNode { uid: new_uid });
                Some(("Duplicate Terrain Node".into(), "⧉".into()))
            }
            Selection::Wall { uid } => {
                let mut clone = scene.walls.iter().find(|w| w.uid == uid)?.clone();
                let new_uid = format!("wall_{}", epoch_nanos());
                clone.uid = new_uid.clone();
                if let Some(nodes) = &mut clone.nodes {
                    for n in nodes.iter_mut() {
                        n.x += offset_xz[0];
                        n.z += offset_xz[1];
                        if let Some(ih) = &mut n.in_h {
                            ih.x += offset_xz[0];
                            ih.z += offset_xz[1];
                        }
                        if let Some(oh) = &mut n.out_h {
                            oh.x += offset_xz[0];
                            oh.z += offset_xz[1];
                        }
                    }
                }
                if let Some(pts) = &mut clone.points {
                    for p in pts.iter_mut() {
                        p.x += offset_xz[0];
                        p.z += offset_xz[1];
                    }
                }
                scene.walls.push(clone);
                *sel = Some(Selection::Wall { uid: new_uid });
                Some(("Duplicate Wall".into(), "⧉".into()))
            }
            _ => None,
        }
    }

    /// Snap selected Prop or Building cleanly onto the floor / road / terrain surface underneath (`End` key).
    pub fn snap_selection_to_surface(
        scene: &mut Scene,
        solved: &SolvedScene,
        sel: &Selection,
    ) -> Option<(String, String)> {
        match sel {
            Selection::Prop { uid } => {
                let p = scene.props.iter_mut().find(|p| &p.uid == uid)?;
                let gy = solved.terrain.height(p.x, p.z);
                // 1. Check if inside any building footprint -> sit flush on interior ground floor!
                let mut floor_y: Option<f32> = None;
                for b in &solved.buildings {
                    let lo = world_to_local_xf(&b.xform, p.x, p.z);
                    if lo[0] >= b.bounds.x0 && lo[0] <= b.bounds.x1 && lo[1] >= b.bounds.z0 && lo[1] <= b.bounds.z1 {
                        let gx = (lo[0] / CELL_SIZE).floor() as i32;
                        let gz = (lo[1] / CELL_SIZE).floor() as i32;
                        if b.cells.iter().any(|c| c.gx == gx && c.gz == gz) {
                            floor_y = Some(b.base_y + 0.14);
                            break;
                        }
                    }
                }
                if let Some(fy) = floor_y {
                    p.y = ((fy - gy) * 100.0).round() / 100.0;
                    return Some((format!("Snap {} to Interior Floor", p.title), "⬇".into()));
                }
                // 2. Check if on any road/bridge -> sit flush on road deck!
                let mut on_road = false;
                'rd: for r in &solved.road_network.roads {
                    let lim = r.half_w + r.sidewalk_w;
                    for seg in r.pts.windows(2) {
                        let vx = seg[1][0] - seg[0][0];
                        let vz = seg[1][1] - seg[0][1];
                        let l2 = vx * vx + vz * vz;
                        let t = if l2 > 1e-6 {
                            (((p.x - seg[0][0]) * vx + (p.z - seg[0][1]) * vz) / l2).clamp(0.0, 1.0)
                        } else {
                            0.0
                        };
                        let d = (p.x - (seg[0][0] + vx * t)).hypot(p.z - (seg[0][1] + vz * t));
                        if d <= lim {
                            on_road = true;
                            break 'rd;
                        }
                    }
                }
                if on_road {
                    let ry = solved.terrain.road_height(p.x, p.z) + 0.02;
                    p.y = ((ry - gy) * 100.0).round() / 100.0;
                    return Some((format!("Snap {} to Road Surface", p.title), "⬇".into()));
                }
                // 3. Otherwise flush on terrain ground
                p.y = 0.0;
                Some((format!("Snap {} to Ground", p.title), "⬇".into()))
            }
            Selection::Building { building_id, .. } => {
                let tf = scene.transforms.entry(building_id.clone()).or_default();
                tf.oy = 0.0;
                Some((format!("Ground Building {}", building_id), "⬇".into()))
            }
            _ => None,
        }
    }

    /// Delete currently selected object cleanly (`Delete` / `Backspace` key).
    pub fn delete_selection(scene: &mut Scene, sel: &mut Option<Selection>) -> Option<(String, String)> {
        let cur = sel.take()?;
        match cur {
            Selection::Prop { uid } => {
                if let Some(idx) = scene.props.iter().position(|p| p.uid == uid) {
                    let title = scene.props[idx].title.clone();
                    scene.props.remove(idx);
                    return Some((format!("Delete Prop {}", title), "⌫".into()));
                }
            }
            Selection::Building { building_id, .. } => {
                let before = scene.cells.len();
                scene.cells.retain(|_, c| c.building_id != building_id);
                scene.transforms.remove(&building_id);
                if scene.cells.len() != before {
                    return Some((format!("Delete Building {}", building_id), "⌫".into()));
                }
            }
            Selection::Marker { uid } => {
                if let Some(idx) = scene.markers.iter().position(|m| m.uid == uid) {
                    scene.markers.remove(idx);
                    return Some(("Delete Marker".into(), "⌫".into()));
                }
            }
            Selection::TerrainNode { uid } => {
                if let Some(idx) = scene.terrain_nodes.iter().position(|t| t.uid == uid) {
                    scene.terrain_nodes.remove(idx);
                    return Some(("Delete Terrain Node".into(), "⌫".into()));
                }
            }
            Selection::Wall { uid } => {
                if let Some(idx) = scene.walls.iter().position(|w| w.uid == uid) {
                    scene.walls.remove(idx);
                    return Some(("Delete Wall".into(), "⌫".into()));
                }
            }
            Selection::Stroke { uid } => {
                if let Some(idx) = scene.strokes.iter().position(|s| s.uid == uid) {
                    scene.strokes.remove(idx);
                    return Some(("Delete Road/Zone".into(), "⌫".into()));
                }
            }
            Selection::District { id } => {
                if let Some(idx) = scene.districts.iter().position(|d| d.id == id) {
                    scene.districts.remove(idx);
                    return Some(("Delete District".into(), "⌫".into()));
                }
            }
        }
        None
    }

    /// Run 3D gizmo interaction (picking + dragging) and paint 3D overlay directly on top of the Metal viewport.
    #[allow(clippy::too_many_arguments)]
    pub fn interact_and_paint(
        &mut self,
        ui: &egui::Ui,
        vp_rect: Rect,
        vp_resp: &egui::Response,
        cam: &FlyCamera,
        scene: &mut Scene,
        solved: &SolvedScene,
        selection: &mut Option<Selection>,
        tool: Tool,
        stamp_asset: Option<(&str, &str, &str, [f32; 3])>,
        show_markers: bool,
        show_contours: bool,
    ) -> Gizmo3DResult {
        let mut res = Gizmo3DResult::default();
        let aspect = (vp_rect.width() / vp_rect.height().max(1.0)).max(0.1);
        let vp = cam.view_proj(aspect);
        let inv_vp = vp.inverse();
        let cam_eye = Vec3::new(cam.x, cam.y, cam.z);

        let ptr_pos = ui.input(|i| i.pointer.interact_pos());
        let primary_down = ui.input(|i| i.pointer.primary_down());
        let primary_pressed = ui.input(|i| i.pointer.primary_pressed());
        let shift = ui.input(|i| i.modifiers.shift);
        let alt = ui.input(|i| i.modifiers.alt);
        let top_bar_rect = Rect::from_min_size(vp_rect.min + egui::vec2(8.0, 8.0), egui::vec2(396.0, 28.0));
        let on_overlay_bar = selection.is_some() && ptr_pos.map(|p| top_bar_rect.contains(p)).unwrap_or(false);
        let in_vp = ptr_pos.map(|p| vp_rect.contains(p)).unwrap_or(false) && !on_overlay_bar;

        // 1. Compute active selection's gizmo anchor, local/world basis & screen-constant scale
        let sel_info = selection
            .as_ref()
            .and_then(|s| Self::selection_anchor(scene, solved, s));
        let (ax_x, ax_z) = if self.local_space {
            if let Some(ang) = selection.as_ref().and_then(|s| Self::selection_yaw(scene, solved, s)) {
                (
                    Vec3::new(ang.cos(), 0.0, -ang.sin()),
                    Vec3::new(ang.sin(), 0.0, ang.cos()),
                )
            } else {
                (Vec3::X, Vec3::Z)
            }
        } else {
            (Vec3::X, Vec3::Z)
        };
        let gizmo_scale = sel_info
            .map(|(o, _, _, _)| ((o - cam_eye).length() * 0.165).clamp(1.25, 28.0))
            .unwrap_or(3.0);

        // Collect 3D vertex handles for selected Wall or Stroke
        let vertex_handles: Vec<Vec3> = match selection.as_ref() {
            Some(Selection::Wall { uid }) => scene
                .walls
                .iter()
                .find(|w| &w.uid == uid)
                .map(|w| {
                    wall_ctrl_pts(w)
                        .into_iter()
                        .map(|p| Vec3::new(p[0], solved.terrain.height(p[0], p[1]) + 1.35, p[1]))
                        .collect()
                })
                .unwrap_or_default(),
            Some(Selection::Stroke { uid }) => scene
                .strokes
                .iter()
                .find(|s| &s.uid == uid)
                .map(|s| {
                    stroke_ctrl_pts(s)
                        .into_iter()
                        .map(|p| Vec3::new(p[0], solved.terrain.height(p[0], p[1]) + 0.65, p[1]))
                        .collect()
                })
                .unwrap_or_default(),
            _ => Vec::new(),
        };

        // 2. Hit-test gizmo handles when not actively dragging
        self.hovered = None;
        if self.drag.is_none() && in_vp {
            if let Some(mp) = ptr_pos {
                if let Some((origin, supports_y, supports_rot, supports_scale)) = sel_info {
                    self.hovered = hit_test_gizmo(
                        vp,
                        vp_rect,
                        mp,
                        origin,
                        ax_x,
                        ax_z,
                        gizmo_scale,
                        supports_y,
                        supports_rot,
                        supports_scale,
                        self.mode,
                        &vertex_handles,
                    );
                }
            }
        }

        // 3. Begin drag on gizmo handle! (Alt+Drag on Move/Plane handles clones in-place like Unreal!)
        if primary_pressed && in_vp && self.drag.is_none() {
            if let (Some(handle), Some(mp), Some((origin, _, _, _))) =
                (self.hovered, ptr_pos, sel_info)
            {
                let mut cloned = false;
                let can_clone_handle = matches!(
                    handle,
                    GizmoHandle::AxisX | GizmoHandle::AxisY | GizmoHandle::AxisZ | GizmoHandle::PlaneXZ
                );
                if alt && can_clone_handle {
                    if Self::duplicate_selection(scene, solved, selection, [0.0, 0.0]).is_some() {
                        cloned = true;
                        res.changed = true;
                    }
                }
                if let Some(sel) = selection.as_ref() {
                    let (ray_o, ray_d) = screen_to_ray(inv_vp, cam_eye, vp_rect, mp);
                    let start_param = match handle {
                        GizmoHandle::AxisX | GizmoHandle::ScaleAxis(0) => {
                            ray_axis_param(ray_o, ray_d, origin, ax_x).unwrap_or(0.0)
                        }
                        GizmoHandle::AxisY | GizmoHandle::ScaleAxis(1) => {
                            ray_axis_param(ray_o, ray_d, origin, Vec3::Y).unwrap_or(0.0)
                        }
                        GizmoHandle::AxisZ | GizmoHandle::ScaleAxis(2) => {
                            ray_axis_param(ray_o, ray_d, origin, ax_z).unwrap_or(0.0)
                        }
                        _ => 0.0,
                    };
                    let plane_y = match handle {
                        GizmoHandle::Vertex(idx) => vertex_handles.get(idx).map(|v| v.y).unwrap_or(origin.y),
                        _ => origin.y,
                    };
                    let start_plane_hit = ray_plane_y(ray_o, ray_d, plane_y).unwrap_or(origin);
                    let start_angle_rad = (start_plane_hit.x - origin.x).atan2(start_plane_hit.z - origin.z);

                    if let Some(state) = capture_drag_start(scene, sel, handle) {
                        self.drag = Some(ActiveDrag {
                            handle,
                            origin,
                            ax_x,
                            ax_z,
                            local_space: self.local_space,
                            start_param,
                            start_plane_hit,
                            start_angle_rad,
                            start_mouse: mp,
                            current_label: if cloned { "CLONE".into() } else { String::new() },
                            state,
                            moved: cloned,
                            cloned,
                        });
                        res.consumed_pointer = true;
                    }
                }
            }
        }

        // 4. Update active gizmo drag!
        if let Some(drag) = self.drag.as_mut() {
            res.consumed_pointer = true;
            if primary_down {
                if let Some(mp) = ptr_pos {
                    let (ray_o, ray_d) = screen_to_ray(inv_vp, cam_eye, vp_rect, mp);
                    let tag = if drag.cloned { "CLONE · " } else { "" };
                    let (dx, dy, dz, d_yaw, scale_mul) = match drag.handle {
                        GizmoHandle::AxisX => {
                            let mut d = ray_axis_param(ray_o, ray_d, drag.origin, drag.ax_x)
                                .map(|p| p - drag.start_param)
                                .unwrap_or(0.0);
                            if shift {
                                d = (d * 2.0).round() * 0.5;
                            }
                            let sp_tag = if drag.local_space { "Local X" } else { "X" };
                            drag.current_label = format!("{}{} {:+.2}m{}", tag, sp_tag, d, if shift { " (SNAP)" } else { "" });
                            let v = drag.ax_x * d;
                            (v.x, 0.0, v.z, 0.0, 1.0)
                        }
                        GizmoHandle::AxisY => {
                            let mut d = ray_axis_param(ray_o, ray_d, drag.origin, Vec3::Y)
                                .map(|p| p - drag.start_param)
                                .unwrap_or(0.0);
                            if shift {
                                d = (d * 4.0).round() * 0.25;
                            }
                            drag.current_label = format!("{}Y {:+.2}m{}", tag, d, if shift { " (SNAP)" } else { "" });
                            (0.0, d, 0.0, 0.0, 1.0)
                        }
                        GizmoHandle::AxisZ => {
                            let mut d = ray_axis_param(ray_o, ray_d, drag.origin, drag.ax_z)
                                .map(|p| p - drag.start_param)
                                .unwrap_or(0.0);
                            if shift {
                                d = (d * 2.0).round() * 0.5;
                            }
                            let sp_tag = if drag.local_space { "Local Z" } else { "Z" };
                            drag.current_label = format!("{}{} {:+.2}m{}", tag, sp_tag, d, if shift { " (SNAP)" } else { "" });
                            let v = drag.ax_z * d;
                            (v.x, 0.0, v.z, 0.0, 1.0)
                        }
                        GizmoHandle::PlaneXZ | GizmoHandle::Vertex(_) => {
                            let hit = ray_plane_y(ray_o, ray_d, drag.start_plane_hit.y)
                                .unwrap_or(drag.start_plane_hit);
                            let raw = hit - drag.start_plane_hit;
                            let (dx, dz) = if shift && drag.local_space && matches!(drag.handle, GizmoHandle::PlaneXZ) {
                                let lx = (raw.dot(drag.ax_x) * 2.0).round() * 0.5;
                                let lz = (raw.dot(drag.ax_z) * 2.0).round() * 0.5;
                                let v = drag.ax_x * lx + drag.ax_z * lz;
                                (v.x, v.z)
                            } else {
                                let mut dx = raw.x;
                                let mut dz = raw.z;
                                if shift {
                                    dx = (dx * 2.0).round() * 0.5;
                                    dz = (dz * 2.0).round() * 0.5;
                                }
                                (dx, dz)
                            };
                            drag.current_label = format!(
                                "{}XZ ({:+.2}, {:+.2})m{}",
                                tag,
                                dx,
                                dz,
                                if shift { " (SNAP)" } else { "" }
                            );
                            (dx, 0.0, dz, 0.0, 1.0)
                        }
                        GizmoHandle::RotateY => {
                            let hit = ray_plane_y(ray_o, ray_d, drag.origin.y).unwrap_or(drag.start_plane_hit);
                            let cur_ang = (hit.x - drag.origin.x).atan2(hit.z - drag.origin.z);
                            let mut delta = cur_ang - drag.start_angle_rad;
                            while delta > std::f32::consts::PI {
                                delta -= std::f32::consts::TAU;
                            }
                            while delta < -std::f32::consts::PI {
                                delta += std::f32::consts::TAU;
                            }
                            if shift {
                                let step = 15.0f32.to_radians();
                                delta = (delta / step).round() * step;
                            }
                            drag.current_label = format!(
                                "Yaw {:+.1}°{}",
                                delta.to_degrees(),
                                if shift { " (15° SNAP)" } else { "" }
                            );
                            (0.0, 0.0, 0.0, delta, 1.0)
                        }
                        GizmoHandle::ScaleAxis(ax) => {
                            let mul = if ax == 3 {
                                let px = (mp.x - drag.start_mouse.x) - (mp.y - drag.start_mouse.y) * 0.6;
                                (1.0 + px * 0.008).clamp(0.15, 6.0)
                            } else {
                                let dir = match ax {
                                    0 => drag.ax_x,
                                    1 => Vec3::Y,
                                    _ => drag.ax_z,
                                };
                                let d = ray_axis_param(ray_o, ray_d, drag.origin, dir)
                                    .map(|p| p - drag.start_param)
                                    .unwrap_or(0.0);
                                (1.0 + d / gizmo_scale.max(1.0)).clamp(0.15, 6.0)
                            };
                            let orig_s = match &drag.state {
                                DragStartState::Prop { orig_scale, .. } => *orig_scale,
                                _ => 1.0,
                            };
                            let mut target = (orig_s * mul).clamp(0.25, 4.0);
                            if shift {
                                target = (target * 10.0).round() / 10.0;
                            }
                            let eff_mul = target / orig_s.max(0.01);
                            drag.current_label = format!(
                                "Scale {:.2}×{}",
                                target,
                                if shift { " (0.1 SNAP)" } else { "" }
                            );
                            (0.0, 0.0, 0.0, 0.0, eff_mul)
                        }
                    };

                    if dx.abs() > 1e-4
                        || dy.abs() > 1e-4
                        || dz.abs() > 1e-4
                        || d_yaw.abs() > 1e-4
                        || (scale_mul - 1.0).abs() > 1e-4
                    {
                        apply_drag_delta(scene, &drag.state, dx, dy, dz, d_yaw, scale_mul);
                        drag.moved = true;
                        if self.last_rebuild.elapsed().as_millis() >= 28 {
                            self.last_rebuild = Instant::now();
                            res.changed = true;
                        }
                    }
                }
            } else {
                // Pointer released -> finalize rebuild & push clean Undo history entry!
                let done = self.drag.take().unwrap();
                if done.moved {
                    res.changed = true;
                    let (lbl, ic) = if done.cloned {
                        match &done.state {
                            DragStartState::Building { .. } => ("Clone Building in 3D", "⧉"),
                            DragStartState::Prop { .. } => ("Clone Prop in 3D", "⧉"),
                            DragStartState::Marker { .. } => ("Clone Marker in 3D", "⧉"),
                            DragStartState::WallAll { .. } => ("Clone Wall in 3D", "⧉"),
                            _ => ("Clone Object in 3D", "⧉"),
                        }
                    } else {
                        match (&done.state, done.handle) {
                            (DragStartState::Building { .. }, GizmoHandle::RotateY) => ("Rotate Building in 3D", "↻"),
                            (DragStartState::Building { .. }, _) => ("Move Building in 3D", "✥"),
                            (DragStartState::Prop { .. }, GizmoHandle::RotateY) => ("Rotate Prop in 3D", "↻"),
                            (DragStartState::Prop { .. }, GizmoHandle::ScaleAxis(_)) => ("Scale Prop in 3D", "⤢"),
                            (DragStartState::Prop { .. }, _) => ("Move Prop in 3D", "✥"),
                            (DragStartState::Marker { .. }, _) => ("Move Marker in 3D", "📍"),
                            (DragStartState::TerrainNode { .. }, GizmoHandle::AxisY) => ("Sculpt Terrain Height in 3D", "⛰"),
                            (DragStartState::TerrainNode { .. }, _) => ("Move Terrain Node in 3D", "⛰"),
                            (DragStartState::WallVertex { .. }, _) => ("Move Wall Corner in 3D", "🧱"),
                            (DragStartState::WallAll { .. }, _) => ("Move Wall in 3D", "🧱"),
                            (DragStartState::StrokeVertex { .. }, _) => ("Move Road Point in 3D", "🛣"),
                            (DragStartState::StrokeAll { .. }, _) => ("Move Road/Zone in 3D", "🛣"),
                        }
                    };
                    res.commit_label = Some((lbl.into(), ic.into()));
                    res.status_hint = Some(format!("{} {}", lbl, done.current_label));
                }
            }
        } else if vp_resp.clicked_by(egui::PointerButton::Primary) && in_vp {
            // 5. Left-click (no drag): either Stamp Asset in 3D OR 3D Ray-Pick Object!
            if let Some(mp) = ptr_pos {
                let (ray_o, ray_d) = screen_to_ray(inv_vp, cam_eye, vp_rect, mp);
                if tool == Tool::Asset {
                    if let Some((src, aid, title, bounds)) = stamp_asset {
                        if let Some(hit) = raycast_scene_surface(ray_o, ray_d, solved) {
                            let gy = solved.terrain.height(hit.x, hit.z);
                            let uid = format!("prop_{}", epoch_nanos());
                            scene.props.push(PlacedProp {
                                uid: uid.clone(),
                                source: src.into(),
                                asset_id: aid.into(),
                                title: title.into(),
                                x: hit.x,
                                y: (hit.y - gy).max(0.0),
                                z: hit.z,
                                angle: 0.0,
                                scale: 1.0,
                                bounds,
                            });
                            *selection = Some(Selection::Prop { uid });
                            res.changed = true;
                            res.commit_label = Some((format!("Place {} in 3D", title), "📦".into()));
                            res.status_hint = Some(format!(
                                "Placed '{}' at ({:.1}, {:.1}, {:.1}) — drag 3D gizmo to position!",
                                title, hit.x, hit.y, hit.z
                            ));
                            res.consumed_pointer = true;
                        }
                    }
                } else {
                    match pick_object_3d(ray_o, ray_d, scene, solved, show_markers, show_contours) {
                        Some(PickHit::Direct(sel, label)) => {
                            *selection = Some(sel);
                            res.status_hint = Some(format!(
                                "Selected {} — drag RGB arrows (X/Y/Z), amber XZ pad, or cyan ring (Shift snaps, F frames, Del deletes)",
                                label
                            ));
                            res.consumed_pointer = true;
                        }
                        Some(PickHit::AutoProp(idx)) => {
                            // Promote procedural auto-prop (car, tree, crate, skip) into a real movable PlacedProp!
                            if let Some(ap) = solved.urban.auto_props.get(idx) {
                                let uid = format!("prop_{}", epoch_nanos());
                                let gy = solved.terrain.height(ap.x, ap.z);
                                let is_veh = ap.kind == "street_car"
                                    || ap.kind == "carpark_car"
                                    || matches!(ap.asset_id, "truck" | "van");
                                let world_y = if ap.kind == "street_car" {
                                    solved.terrain.road_height(ap.x, ap.z) + 0.02
                                } else if is_veh {
                                    solved.terrain.macro_height(ap.x, ap.z) + 0.09
                                } else {
                                    gy + ap.y
                                };
                                scene.suppressed_auto_props.push([ap.x, ap.z]);
                                scene.props.push(PlacedProp {
                                    uid: uid.clone(),
                                    source: ap.source.into(),
                                    asset_id: ap.asset_id.into(),
                                    title: ap.asset_id.into(),
                                    x: ap.x,
                                    y: world_y - gy,
                                    z: ap.z,
                                    angle: ap.angle,
                                    scale: ap.scale,
                                    bounds: ap.bounds,
                                });
                                *selection = Some(Selection::Prop { uid });
                                res.changed = true;
                                res.commit_label = Some((format!("Detach {} for 3D Editing", ap.asset_id), "✥".into()));
                                res.status_hint = Some(format!(
                                    "Selected '{}' (promoted to movable 3D prop) — drag RGB gizmo to move/rotate or Del to remove!",
                                    ap.asset_id
                                ));
                                res.consumed_pointer = true;
                            }
                        }
                        Some(PickHit::AutoWall(idx)) => {
                            // Promote procedural auto-wall / auto-gate into a real editable WallStroke!
                            if let Some(rw) = solved.urban.resolved_walls.get(idx) {
                                let sp = wall_spec(&rw.wall_type);
                                let uid = format!("auto_wall_{}", epoch_nanos());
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
                                    "Selected '{}' (promoted to editable wall/gate) — drag 3D gizmo/endpoints, change style in Inspector, or Del to remove!",
                                    sp.label
                                ));
                                res.consumed_pointer = true;
                            }
                        }
                        None => {
                            *selection = None;
                        }
                    }
                }
            }
        }

        // 6. Paint 3D Selection Wireframe + 3D Transform Gizmo + Mode Overlay!
        let painter = ui.painter().with_clip_rect(vp_rect);
        if let Some(sel) = selection.as_ref() {
            paint_selection_wireframe(&painter, vp, vp_rect, scene, solved, sel);
        }
        if let Some((origin, supports_y, supports_rot, supports_scale)) = sel_info {
            let active_h = self.drag.as_ref().map(|d| d.handle).or(self.hovered);
            paint_gizmo(
                &painter,
                vp,
                vp_rect,
                origin,
                ax_x,
                ax_z,
                gizmo_scale,
                supports_y,
                supports_rot,
                supports_scale,
                self.mode,
                active_h,
                &vertex_handles,
            );
            if let (Some(drag), Some(mp)) = (&self.drag, ptr_pos) {
                if !drag.current_label.is_empty() {
                    let pill = Rect::from_min_size(mp + egui::vec2(14.0, -24.0), egui::vec2(178.0, 22.0));
                    painter.rect_filled(pill, 4.0, Color32::from_rgba_unmultiplied(12, 18, 26, 235));
                    painter.rect_stroke(pill, 4.0, EStroke::new(1.0_f32, Color32::from_rgb(56, 232, 158)), egui::StrokeKind::Inside);
                    painter.text(
                        pill.center(),
                        egui::Align2::CENTER_CENTER,
                        &drag.current_label,
                        FontId::monospace(11.0),
                        Color32::from_rgb(235, 250, 244),
                    );
                }
            }
        }

        // Compact bottom-left 3D manipulation hint strip
        let hint_txt = if selection.is_some() {
            "3D GIZMO · Alt+Drag: Clone · Shift: Snap · L: Local/World · End: Ground · ⌘D: Dup · F: Frame · Del: Delete"
        } else {
            "3D VIEW · Click any Building, Car, Tree, Prop or Wall to select & move · Drag: Look · WASD: Fly"
        };
        let hint_pos = Pos2::new(vp_rect.min.x + 10.0, vp_rect.max.y - 10.0);
        let bg = Rect::from_min_max(
            Pos2::new(vp_rect.min.x + 6.0, vp_rect.max.y - 24.0),
            Pos2::new((vp_rect.min.x + 650.0).min(vp_rect.max.x - 6.0), vp_rect.max.y - 4.0),
        );
        painter.rect_filled(bg, 4.0, Color32::from_rgba_unmultiplied(10, 14, 20, 185));
        painter.text(
            hint_pos,
            egui::Align2::LEFT_BOTTOM,
            hint_txt,
            FontId::monospace(10.0),
            Color32::from_rgb(185, 220, 210),
        );

        // Set grab cursor when hovering or dragging a 3D gizmo handle
        if self.drag.is_some() {
            ui.ctx().set_cursor_icon(egui::CursorIcon::Grabbing);
        } else if self.hovered.is_some() {
            ui.ctx().set_cursor_icon(egui::CursorIcon::Grab);
        }

        res
    }
}

// =============================================================================
// 3D Projection & Ray Intersection Math
// =============================================================================

fn epoch_nanos() -> u128 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_nanos())
        .unwrap_or(1)
}

fn world_to_screen(vp: Mat4, rect: Rect, p: Vec3) -> Option<Pos2> {
    let clip = vp * Vec4::new(p.x, p.y, p.z, 1.0);
    if clip.w <= 0.05 {
        return None;
    }
    let ndc = clip.truncate() / clip.w;
    Some(Pos2::new(
        rect.min.x + (ndc.x * 0.5 + 0.5) * rect.width(),
        rect.min.y + (0.5 - ndc.y * 0.5) * rect.height(),
    ))
}

fn screen_to_ray(inv_vp: Mat4, cam_eye: Vec3, rect: Rect, pos: Pos2) -> (Vec3, Vec3) {
    let nx = ((pos.x - rect.min.x) / rect.width().max(1.0)) * 2.0 - 1.0;
    let ny = 1.0 - ((pos.y - rect.min.y) / rect.height().max(1.0)) * 2.0;
    let near_c = inv_vp * Vec4::new(nx, ny, 0.0, 1.0);
    let far_c = inv_vp * Vec4::new(nx, ny, 1.0, 1.0);
    let near = near_c.truncate() / near_c.w.max(1e-6);
    let far = far_c.truncate() / far_c.w.max(1e-6);
    let dir = (far - near).normalize_or_zero();
    (cam_eye, dir)
}

fn ray_axis_param(ray_o: Vec3, ray_d: Vec3, axis_o: Vec3, axis_d: Vec3) -> Option<f32> {
    let w0 = axis_o - ray_o;
    let b = axis_d.dot(ray_d);
    let denom = 1.0 - b * b;
    if denom.abs() < 1e-4 {
        return None;
    }
    let d = axis_d.dot(w0);
    let e = ray_d.dot(w0);
    Some((b * e - d) / denom)
}

fn ray_plane_y(ray_o: Vec3, ray_d: Vec3, y: f32) -> Option<Vec3> {
    if ray_d.y.abs() < 1e-4 {
        return None;
    }
    let t = (y - ray_o.y) / ray_d.y;
    if t <= 0.05 || t > 1200.0 {
        return None;
    }
    Some(ray_o + ray_d * t)
}

fn ray_aabb(ro: Vec3, rd: Vec3, bmin: Vec3, bmax: Vec3) -> Option<f32> {
    let mut tmin = 0.05f32;
    let mut tmax = 1200.0f32;
    for i in 0..3 {
        let o = ro[i];
        let d = rd[i];
        if d.abs() < 1e-6 {
            if o < bmin[i] || o > bmax[i] {
                return None;
            }
        } else {
            let inv = 1.0 / d;
            let mut t0 = (bmin[i] - o) * inv;
            let mut t1 = (bmax[i] - o) * inv;
            if t0 > t1 {
                std::mem::swap(&mut t0, &mut t1);
            }
            tmin = tmin.max(t0);
            tmax = tmax.min(t1);
            if tmin > tmax {
                return None;
            }
        }
    }
    Some(tmin)
}

fn ray_obb_y(
    ro: Vec3,
    rd: Vec3,
    cx: f32,
    y0: f32,
    cz: f32,
    angle: f32,
    hx: f32,
    h: f32,
    hz: f32,
) -> Option<f32> {
    // Inverse of (lx*cos + lz*sin, -lx*sin + lz*cos) is (dx*cos - dz*sin, dx*sin + dz*cos)
    let cs = angle.cos();
    let sn = angle.sin();
    let dx = ro.x - cx;
    let dz = ro.z - cz;
    let lro = Vec3::new(dx * cs - dz * sn, ro.y - y0, dx * sn + dz * cs);
    let lrd = Vec3::new(rd.x * cs - rd.z * sn, rd.y, rd.x * sn + rd.z * cs);
    ray_aabb(lro, lrd, Vec3::new(-hx, 0.0, -hz), Vec3::new(hx, h, hz))
}

fn dist_pt_seg_2d(p: Pos2, a: Pos2, b: Pos2) -> f32 {
    let ab = b - a;
    let ap = p - a;
    let l2 = ab.length_sq();
    if l2 < 1e-4 {
        return ap.length();
    }
    let t = (ap.dot(ab) / l2).clamp(0.0, 1.0);
    (p - (a + ab * t)).length()
}

fn pt_in_quad_2d(p: Pos2, q: [Pos2; 4]) -> bool {
    let mut pos = 0;
    let mut neg = 0;
    for i in 0..4 {
        let a = q[i];
        let b = q[(i + 1) % 4];
        let cross = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
        if cross > 0.0 {
            pos += 1;
        } else if cross < 0.0 {
            neg += 1;
        }
    }
    pos == 0 || neg == 0
}

// =============================================================================
// 3D Object Picking
// =============================================================================

enum PickHit {
    Direct(Selection, String),
    AutoProp(usize),
    AutoWall(usize),
}

fn raycast_scene_surface(ro: Vec3, rd: Vec3, solved: &SolvedScene) -> Option<Vec3> {
    // March ray cleanly against terrain + building floors for accurate 3D stamping!
    let mut best_t: Option<f32> = None;
    for b in &solved.buildings {
        let lo = world_to_local_xf(&b.xform, ro.x, ro.z);
        let lrd_x = rd.x * b.xform.angle.cos() - rd.z * b.xform.angle.sin();
        let lrd_z = rd.x * b.xform.angle.sin() + rd.z * b.xform.angle.cos();
        let lro = Vec3::new(lo[0], ro.y, lo[1]);
        let lrd = Vec3::new(lrd_x, rd.y, lrd_z);
        if let Some(t) = ray_aabb(
            lro,
            lrd,
            Vec3::new(b.bounds.x0, b.base_y, b.bounds.z0),
            Vec3::new(b.bounds.x1, b.base_y + 0.20, b.bounds.z1),
        ) {
            if best_t.map(|bt| t < bt).unwrap_or(true) {
                best_t = Some(t);
            }
        }
    }
    if let Some(t) = best_t {
        return Some(ro + rd * t);
    }
    // March against terrain heightfield
    let mut prev_t = 0.5f32;
    let mut prev_diff = (ro.y + rd.y * prev_t) - solved.terrain.height(ro.x + rd.x * prev_t, ro.z + rd.z * prev_t);
    for step in 1..240 {
        let t = 0.5 + step as f32 * 1.5;
        let p = ro + rd * t;
        let diff = p.y - solved.terrain.height(p.x, p.z);
        if prev_diff >= 0.0 && diff <= 0.0 {
            let frac = (prev_diff / (prev_diff - diff).max(1e-5)).clamp(0.0, 1.0);
            let ht = prev_t + (t - prev_t) * frac;
            let hp = ro + rd * ht;
            return Some(Vec3::new(hp.x, solved.terrain.height(hp.x, hp.z), hp.z));
        }
        prev_t = t;
        prev_diff = diff;
    }
    ray_plane_y(ro, rd, 0.0)
}

fn pick_object_3d(
    ro: Vec3,
    rd: Vec3,
    scene: &Scene,
    solved: &SolvedScene,
    show_markers: bool,
    show_contours: bool,
) -> Option<PickHit> {
    let mut best_t = f32::INFINITY;
    let mut best: Option<PickHit> = None;

    // 1. User-placed 3D Props (highest priority!)
    for p in &scene.props {
        let gy = solved.terrain.height(p.x, p.z);
        let hx = (p.bounds[0] * p.scale * 0.5).max(0.45);
        let hy = (p.bounds[1] * p.scale).max(0.8);
        let hz = (p.bounds[2] * p.scale * 0.5).max(0.45);
        if let Some(t) = ray_obb_y(ro, rd, p.x, gy + p.y, p.z, p.angle, hx, hy, hz) {
            if t < best_t {
                best_t = t;
                best = Some(PickHit::Direct(
                    Selection::Prop { uid: p.uid.clone() },
                    format!("Prop '{}'", if p.title.is_empty() { &p.asset_id } else { &p.title }),
                ));
            }
        }
    }

    // 2. Procedural Auto-Props (cars, trees, crates, skips — clickable & auto-promoted on pick!)
    for (idx, ap) in solved.urban.auto_props.iter().enumerate() {
        let gy = solved.terrain.height(ap.x, ap.z);
        let hx = (ap.bounds[0] * ap.scale * 0.5).max(0.45);
        let hy = (ap.bounds[1] * ap.scale).max(0.9);
        let hz = (ap.bounds[2] * ap.scale * 0.5).max(0.45);
        if let Some(t) = ray_obb_y(ro, rd, ap.x, gy + ap.y.min(0.2), ap.z, ap.angle, hx, hy, hz) {
            if t < best_t {
                best_t = t;
                best = Some(PickHit::AutoProp(idx));
            }
        }
    }

    // 3. Raid Markers (when 3D Pins are visible)
    if show_markers {
        for m in &scene.markers {
            let gy = solved.terrain.height(m.x, m.z);
            if let Some(t) = ray_aabb(
                ro,
                rd,
                Vec3::new(m.x - 1.1, gy, m.z - 1.1),
                Vec3::new(m.x + 1.1, gy + 4.5, m.z + 1.1),
            ) {
                if t < best_t {
                    best_t = t;
                    best = Some(PickHit::Direct(
                        Selection::Marker { uid: m.uid.clone() },
                        format!("Marker '{}'", m.label),
                    ));
                }
            }
        }
    }

    // 4. Terrain Nodes (when Contours are visible)
    if show_contours {
        for tn in &scene.terrain_nodes {
            let gy = solved.terrain.height(tn.x, tn.z);
            if let Some(t) = ray_aabb(
                ro,
                rd,
                Vec3::new(tn.x - 1.6, gy - 0.5, tn.z - 1.6),
                Vec3::new(tn.x + 1.6, gy + 3.0, tn.z + 1.6),
            ) {
                if t < best_t {
                    best_t = t;
                    best = Some(PickHit::Direct(
                        Selection::TerrainNode { uid: tn.uid.clone() },
                        format!("Terrain {} ({:+.1}m)", tn.kind, tn.height),
                    ));
                }
            }
        }
    }

    // 5. All Rendered Walls, Fences & Gates (both User Walls AND Procedural Auto-Walls / Auto-Gates!)
    for (idx, rw) in solved.urban.resolved_walls.iter().enumerate() {
        let dx = rw.bx - rw.ax;
        let dz = rw.bz - rw.az;
        let len = dx.hypot(dz);
        if len < 0.2 {
            continue;
        }
        let cx = 0.5 * (rw.ax + rw.bx);
        let cz = 0.5 * (rw.az + rw.bz);
        let gy = solved.terrain.height(cx, cz);
        let ang = dx.atan2(dz);
        let sp = wall_spec(&rw.wall_type);
        let hx = (sp.thickness * 0.5 + 0.35).max(0.48);
        let hy = if rw.wall_type == "brick_arch_entry" {
            3.7
        } else if sp.is_gate {
            sp.height.max(2.6)
        } else {
            sp.height.max(1.35)
        };
        if let Some(t) = ray_obb_y(ro, rd, cx, gy, cz, ang, hx, hy, len * 0.5 + 0.14) {
            if t < best_t {
                best_t = t;
                if let Some(uid) = rw.source_uid.as_ref().filter(|u| scene.walls.iter().any(|w| &w.uid == *u)) {
                    best = Some(PickHit::Direct(
                        Selection::Wall { uid: uid.clone() },
                        format!("{} ({})", sp.label, rw.wall_type),
                    ));
                } else {
                    best = Some(PickHit::AutoWall(idx));
                }
            }
        }
    }
    // 5B. Fallback check on raw user `scene.walls` (in case a user wall is temporarily carved out by water/building)
    for w in &scene.walls {
        let sp = wall_spec(&w.wall_type);
        let hx = (sp.thickness * 0.5 + 0.35).max(0.48);
        let hy = if w.wall_type == "brick_arch_entry" {
            3.7
        } else if sp.is_gate {
            sp.height.max(2.6)
        } else {
            sp.height.max(1.35)
        };
        let pts = sample_wall(w, 2.5);
        for seg in pts.windows(2) {
            let a = seg[0];
            let b = seg[1];
            let dx = b[0] - a[0];
            let dz = b[1] - a[1];
            let len = dx.hypot(dz);
            if len < 0.2 {
                continue;
            }
            let cx = 0.5 * (a[0] + b[0]);
            let cz = 0.5 * (a[1] + b[1]);
            let gy = solved.terrain.height(cx, cz);
            let ang = dx.atan2(dz);
            if let Some(t) = ray_obb_y(ro, rd, cx, gy, cz, ang, hx, hy, len * 0.5 + 0.12) {
                if t < best_t {
                    best_t = t;
                    best = Some(PickHit::Direct(
                        Selection::Wall { uid: w.uid.clone() },
                        format!("{} ({})", sp.label, w.wall_type),
                    ));
                }
            }
        }
    }

    // 6. Buildings (exact per-cell oriented 3D boxes — silhouettes match L-shapes & terraces!)
    for b in &solved.buildings {
        let cs = b.xform.angle.cos();
        let sn = b.xform.angle.sin();
        let lo = world_to_local_xf(&b.xform, ro.x, ro.z);
        let lro = Vec3::new(lo[0], ro.y, lo[1]);
        let lrd = Vec3::new(rd.x * cs - rd.z * sn, rd.y, rd.x * sn + rd.z * cs);
        let max_h = (b.style.max_floors.max(1) as f32 * b.style.story_height + 2.5).max(3.5);
        // Fast coarse AABB cull in building local space
        if ray_aabb(
            lro,
            lrd,
            Vec3::new(b.bounds.x0 - 0.3, b.min_ground_y - 0.5, b.bounds.z0 - 0.3),
            Vec3::new(b.bounds.x1 + 0.3, b.base_y + max_h, b.bounds.z1 + 0.3),
        )
        .is_none()
        {
            continue;
        }
        for c in &b.cells {
            let x0 = c.gx as f32 * CELL_SIZE;
            let z0 = c.gz as f32 * CELL_SIZE;
            let ch = c.floors.max(1) as f32 * b.style.story_height + 1.4;
            if let Some(t) = ray_aabb(
                lro,
                lrd,
                Vec3::new(x0, b.base_y, z0),
                Vec3::new(x0 + CELL_SIZE, b.base_y + ch, z0 + CELL_SIZE),
            ) {
                if t < best_t {
                    best_t = t;
                    best = Some(PickHit::Direct(
                        Selection::Building {
                            building_id: b.base_id.clone(),
                            cell_key: key_of(c.gx, c.gz),
                            gx: c.gx,
                            gz: c.gz,
                        },
                        format!("Building '{}' ({})", b.spec.label, b.base_id),
                    ));
                }
            }
        }
    }

    best
}

// =============================================================================
// 3D Gizmo Hit-Testing & Drawing
// =============================================================================

#[allow(clippy::too_many_arguments)]
fn hit_test_gizmo(
    vp: Mat4,
    rect: Rect,
    mp: Pos2,
    origin: Vec3,
    ax_x: Vec3,
    ax_z: Vec3,
    scale: f32,
    supports_y: bool,
    supports_rot: bool,
    supports_scale: bool,
    mode: GizmoMode,
    vertices: &[Vec3],
) -> Option<GizmoHandle> {
    // 1. Check 3D vertex spheres first (Wall / Road corner handles)
    for (idx, &v) in vertices.iter().enumerate() {
        if let Some(sp) = world_to_screen(vp, rect, v) {
            if (mp - sp).length() <= 11.0 {
                return Some(GizmoHandle::Vertex(idx));
            }
        }
    }

    let o2 = world_to_screen(vp, rect, origin)?;

    // Scale mode (for Props): uniform center cube + X/Y/Z cube-tipped axes
    if mode == GizmoMode::Scale && supports_scale {
        if (mp - o2).length() <= 11.0 {
            return Some(GizmoHandle::ScaleAxis(3));
        }
        let mut best_d = 12.0f32;
        let mut best_h: Option<GizmoHandle> = None;
        for (h, dir) in [
            (GizmoHandle::ScaleAxis(0), ax_x),
            (GizmoHandle::ScaleAxis(1), Vec3::Y),
            (GizmoHandle::ScaleAxis(2), ax_z),
        ] {
            if let Some(tip) = world_to_screen(vp, rect, origin + dir * scale) {
                let d = dist_pt_seg_2d(mp, o2, tip);
                if d < best_d {
                    best_d = d;
                    best_h = Some(h);
                }
            }
        }
        return best_h;
    }

    let show_move = mode != GizmoMode::Rotate;
    let show_rot = supports_rot && (mode == GizmoMode::All || mode == GizmoMode::Rotate);

    // 2. Check Amber XZ ground-plane quad
    if show_move {
        let p0 = world_to_screen(vp, rect, origin + ax_x * (scale * 0.10) + ax_z * (scale * 0.10));
        let p1 = world_to_screen(vp, rect, origin + ax_x * (scale * 0.38) + ax_z * (scale * 0.10));
        let p2 = world_to_screen(vp, rect, origin + ax_x * (scale * 0.38) + ax_z * (scale * 0.38));
        let p3 = world_to_screen(vp, rect, origin + ax_x * (scale * 0.10) + ax_z * (scale * 0.38));
        if let (Some(a), Some(b), Some(c), Some(d)) = (p0, p1, p2, p3) {
            if pt_in_quad_2d(mp, [a, b, c, d]) {
                return Some(GizmoHandle::PlaneXZ);
            }
        }
    }

    // 3. Check RGB Axis Arrows (pick closest within 12 px)
    let mut best_d = 12.0f32;
    let mut best_h: Option<GizmoHandle> = None;
    if show_move {
        let axes = [
            (GizmoHandle::AxisX, ax_x, true),
            (GizmoHandle::AxisY, Vec3::Y, supports_y),
            (GizmoHandle::AxisZ, ax_z, true),
        ];
        for (h, dir, enabled) in axes {
            if !enabled {
                continue;
            }
            if let Some(tip) = world_to_screen(vp, rect, origin + dir * scale) {
                let d = dist_pt_seg_2d(mp, o2, tip);
                if d < best_d {
                    best_d = d;
                    best_h = Some(h);
                }
            }
        }
    }
    if best_h.is_some() {
        return best_h;
    }

    // 4. Check Cyan Yaw Rotation Ring
    if show_rot {
        let r = scale * 0.78;
        let segs = 40;
        let mut prev = world_to_screen(vp, rect, origin + ax_x * r);
        for i in 1..=segs {
            let ang = i as f32 * std::f32::consts::TAU / segs as f32;
            let cur = world_to_screen(vp, rect, origin + ax_x * (ang.cos() * r) + ax_z * (ang.sin() * r));
            if let (Some(a), Some(b)) = (prev, cur) {
                let d = dist_pt_seg_2d(mp, a, b);
                if d < 10.0 {
                    return Some(GizmoHandle::RotateY);
                }
            }
            prev = cur;
        }
    }

    None
}

#[allow(clippy::too_many_arguments)]
fn paint_gizmo(
    painter: &egui::Painter,
    vp: Mat4,
    rect: Rect,
    origin: Vec3,
    ax_x: Vec3,
    ax_z: Vec3,
    scale: f32,
    supports_y: bool,
    supports_rot: bool,
    supports_scale: bool,
    mode: GizmoMode,
    active: Option<GizmoHandle>,
    vertices: &[Vec3],
) {
    // 1. 3D Vertex Handles (Walls / Roads)
    for (idx, &v) in vertices.iter().enumerate() {
        if let Some(sp) = world_to_screen(vp, rect, v) {
            let is_act = active == Some(GizmoHandle::Vertex(idx));
            let col = if is_act {
                Color32::from_rgb(255, 240, 110)
            } else {
                Color32::from_rgb(66, 226, 255)
            };
            painter.circle_filled(sp, if is_act { 7.0 } else { 5.5 }, col);
            painter.circle_stroke(sp, if is_act { 7.0 } else { 5.5 }, EStroke::new(1.5_f32, Color32::from_rgb(12, 18, 26)));
        }
    }

    let Some(o2) = world_to_screen(vp, rect, origin) else {
        return;
    };

    // Scale mode (cube-tipped axes + uniform center box)
    if mode == GizmoMode::Scale && supports_scale {
        let axes = [
            (GizmoHandle::ScaleAxis(0), ax_x, Color32::from_rgb(245, 78, 86), "SX"),
            (GizmoHandle::ScaleAxis(1), Vec3::Y, Color32::from_rgb(68, 232, 134), "SY"),
            (GizmoHandle::ScaleAxis(2), ax_z, Color32::from_rgb(76, 158, 255), "SZ"),
        ];
        for (h, dir, base_col, lbl) in axes {
            let Some(tip) = world_to_screen(vp, rect, origin + dir * scale) else {
                continue;
            };
            let is_act = active == Some(h) || active == Some(GizmoHandle::ScaleAxis(3));
            let col = if is_act { Color32::from_rgb(255, 245, 135) } else { base_col };
            painter.line_segment([o2, tip], EStroke::new(if is_act { 3.5_f32 } else { 2.5_f32 }, col));
            let sz = if is_act { 6.5 } else { 5.0 };
            let box_r = Rect::from_center_size(tip, egui::vec2(sz * 2.0, sz * 2.0));
            painter.rect_filled(box_r, 1.5, col);
            painter.rect_stroke(box_r, 1.5, EStroke::new(1.2_f32, Color32::from_rgb(14, 18, 26)), egui::StrokeKind::Inside);
            let v = tip - o2;
            let l = v.length().max(1.0);
            painter.text(
                tip + (v / l) * 14.0,
                egui::Align2::CENTER_CENTER,
                lbl,
                FontId::monospace(10.5),
                col,
            );
        }
        let uni_act = active == Some(GizmoHandle::ScaleAxis(3));
        let ucol = if uni_act { Color32::from_rgb(255, 245, 135) } else { Color32::WHITE };
        let cr = Rect::from_center_size(o2, egui::vec2(12.0, 12.0));
        painter.rect_filled(cr, 2.0, ucol);
        painter.rect_stroke(cr, 2.0, EStroke::new(1.5_f32, Color32::from_rgb(16, 20, 28)), egui::StrokeKind::Inside);
        return;
    }

    let show_move = mode != GizmoMode::Rotate;
    let show_rot = supports_rot && (mode == GizmoMode::All || mode == GizmoMode::Rotate);

    // 2. Cyan Yaw Rotation Ring
    if show_rot {
        let is_act = active == Some(GizmoHandle::RotateY);
        let col = if is_act {
            Color32::from_rgb(255, 240, 120)
        } else {
            Color32::from_rgba_unmultiplied(64, 224, 255, 200)
        };
        let stroke = EStroke::new(if is_act { 3.2_f32 } else { 2.0_f32 }, col);
        let r = scale * 0.78;
        let segs = 48;
        let mut prev = world_to_screen(vp, rect, origin + ax_x * r);
        for i in 1..=segs {
            let ang = i as f32 * std::f32::consts::TAU / segs as f32;
            let cur = world_to_screen(vp, rect, origin + ax_x * (ang.cos() * r) + ax_z * (ang.sin() * r));
            if let (Some(a), Some(b)) = (prev, cur) {
                painter.line_segment([a, b], stroke);
            }
            prev = cur;
        }
    }

    // 3. Amber XZ Ground-Plane Drag Pad
    if show_move {
        let p0 = world_to_screen(vp, rect, origin + ax_x * (scale * 0.10) + ax_z * (scale * 0.10));
        let p1 = world_to_screen(vp, rect, origin + ax_x * (scale * 0.38) + ax_z * (scale * 0.10));
        let p2 = world_to_screen(vp, rect, origin + ax_x * (scale * 0.38) + ax_z * (scale * 0.38));
        let p3 = world_to_screen(vp, rect, origin + ax_x * (scale * 0.10) + ax_z * (scale * 0.38));
        if let (Some(a), Some(b), Some(c), Some(d)) = (p0, p1, p2, p3) {
            let is_act = active == Some(GizmoHandle::PlaneXZ);
            let fill = if is_act {
                Color32::from_rgba_unmultiplied(255, 228, 92, 175)
            } else {
                Color32::from_rgba_unmultiplied(245, 195, 65, 95)
            };
            let border = if is_act {
                Color32::from_rgb(255, 250, 170)
            } else {
                Color32::from_rgb(250, 205, 85)
            };
            painter.add(egui::Shape::convex_polygon(
                vec![a, b, c, d],
                fill,
                EStroke::new(1.5_f32, border),
            ));
        }

        // 4. Red X, Green Y, Blue Z Axis Arrows with Filled Cones & Badges
        let axes = [
            (GizmoHandle::AxisX, ax_x, Color32::from_rgb(245, 78, 86), "X", true),
            (GizmoHandle::AxisY, Vec3::Y, Color32::from_rgb(68, 232, 134), "Y", supports_y),
            (GizmoHandle::AxisZ, ax_z, Color32::from_rgb(76, 158, 255), "Z", true),
        ];
        for (h, dir, base_col, lbl, enabled) in axes {
            if !enabled {
                continue;
            }
            let Some(tip) = world_to_screen(vp, rect, origin + dir * scale) else {
                continue;
            };
            let is_act = active == Some(h);
            let col = if is_act { Color32::from_rgb(255, 245, 135) } else { base_col };
            let width = if is_act { 3.8_f32 } else { 2.6_f32 };
            painter.line_segment([o2, tip], EStroke::new(width, col));

            // Crisp 2D arrowhead aligned with projected axis!
            let v = tip - o2;
            let l = v.length();
            if l > 8.0 {
                let u = v / l;
                let perp = egui::vec2(-u.y, u.x);
                let head_len = if is_act { 14.0 } else { 11.5 };
                let head_w = if is_act { 6.2 } else { 5.0 };
                let base = tip - u * head_len;
                painter.add(egui::Shape::convex_polygon(
                    vec![tip, base + perp * head_w, base - perp * head_w],
                    col,
                    EStroke::NONE,
                ));
                painter.text(
                    tip + u * 11.0,
                    egui::Align2::CENTER_CENTER,
                    lbl,
                    FontId::monospace(if is_act { 12.5 } else { 11.0 }),
                    col,
                );
            }
        }
        // Center pivot dot
        painter.circle_filled(o2, 4.2, Color32::WHITE);
        painter.circle_stroke(o2, 4.2, EStroke::new(1.2_f32, Color32::from_rgb(16, 20, 28)));
    }
}

fn paint_selection_wireframe(
    painter: &egui::Painter,
    vp: Mat4,
    rect: Rect,
    scene: &Scene,
    solved: &SolvedScene,
    sel: &Selection,
) {
    let draw_box = |corners: [Vec3; 8], col: Color32| {
        let edges = [
            (0, 1), (1, 2), (2, 3), (3, 0),
            (4, 5), (5, 6), (6, 7), (7, 4),
            (0, 4), (1, 5), (2, 6), (3, 7),
        ];
        let st = EStroke::new(1.6_f32, col);
        for (a, b) in edges {
            if let (Some(sa), Some(sb)) = (
                world_to_screen(vp, rect, corners[a]),
                world_to_screen(vp, rect, corners[b]),
            ) {
                painter.line_segment([sa, sb], st);
            }
        }
    };
    let wire_col = Color32::from_rgba_unmultiplied(66, 245, 167, 210);
    match sel {
        Selection::Building { building_id, .. } => {
            if let Some(b) = solved.buildings.iter().find(|b| &b.base_id == building_id) {
                let y0 = b.base_y;
                let y1 = b.base_y + b.style.max_floors.max(1) as f32 * b.style.story_height;
                let lpts = [
                    [b.bounds.x0, b.bounds.z0],
                    [b.bounds.x1, b.bounds.z0],
                    [b.bounds.x1, b.bounds.z1],
                    [b.bounds.x0, b.bounds.z1],
                ];
                let mut corners = [Vec3::ZERO; 8];
                for i in 0..4 {
                    let wp = local_to_world_xf(&b.xform, lpts[i][0], lpts[i][1]);
                    corners[i] = Vec3::new(wp[0], y0, wp[1]);
                    corners[i + 4] = Vec3::new(wp[0], y1, wp[1]);
                }
                draw_box(corners, wire_col);
            }
        }
        Selection::Prop { uid } => {
            if let Some(p) = scene.props.iter().find(|p| &p.uid == uid) {
                let gy = solved.terrain.height(p.x, p.z) + p.y;
                let hx = (p.bounds[0] * p.scale * 0.5).max(0.35);
                let hy = (p.bounds[1] * p.scale).max(0.5);
                let hz = (p.bounds[2] * p.scale * 0.5).max(0.35);
                let cs = p.angle.cos();
                let sn = p.angle.sin();
                let lpts = [[-hx, -hz], [hx, -hz], [hx, hz], [-hx, hz]];
                let mut corners = [Vec3::ZERO; 8];
                for i in 0..4 {
                    let wx = p.x + lpts[i][0] * cs + lpts[i][1] * sn;
                    let wz = p.z - lpts[i][0] * sn + lpts[i][1] * cs;
                    corners[i] = Vec3::new(wx, gy, wz);
                    corners[i + 4] = Vec3::new(wx, gy + hy, wz);
                }
                draw_box(corners, wire_col);
            }
        }
        Selection::Wall { uid } => {
            if let Some(w) = scene.walls.iter().find(|w| &w.uid == uid) {
                let sp = wall_spec(&w.wall_type);
                let top_h = if w.wall_type == "brick_arch_entry" {
                    3.5
                } else if sp.is_gate {
                    sp.height.max(2.4)
                } else {
                    sp.height.max(1.2)
                };
                let pts = sample_wall(w, 2.0);
                let st = EStroke::new(2.2_f32, wire_col);
                let st_dim = EStroke::new(1.5_f32, Color32::from_rgba_unmultiplied(64, 244, 178, 165));
                for seg in pts.windows(2) {
                    let g0 = solved.terrain.height(seg[0][0], seg[0][1]);
                    let g1 = solved.terrain.height(seg[1][0], seg[1][1]);
                    let p0b = world_to_screen(vp, rect, Vec3::new(seg[0][0], g0 + 0.08, seg[0][1]));
                    let p1b = world_to_screen(vp, rect, Vec3::new(seg[1][0], g1 + 0.08, seg[1][1]));
                    let p0t = world_to_screen(vp, rect, Vec3::new(seg[0][0], g0 + top_h, seg[0][1]));
                    let p1t = world_to_screen(vp, rect, Vec3::new(seg[1][0], g1 + top_h, seg[1][1]));
                    if let (Some(a), Some(b)) = (p0t, p1t) {
                        painter.line_segment([a, b], st);
                    }
                    if let (Some(a), Some(b)) = (p0b, p1b) {
                        painter.line_segment([a, b], st_dim);
                    }
                    if let (Some(a), Some(b)) = (p0b, p0t) {
                        painter.line_segment([a, b], st_dim);
                    }
                    if let (Some(a), Some(b)) = (p1b, p1t) {
                        painter.line_segment([a, b], st_dim);
                    }
                }
            }
        }
        Selection::Marker { uid } => {
            if let Some(m) = scene.markers.iter().find(|m| &m.uid == uid) {
                let gy = solved.terrain.height(m.x, m.z);
                let r = 1.2;
                let mut corners = [Vec3::ZERO; 8];
                let lpts = [[-r, -r], [r, -r], [r, r], [-r, r]];
                for i in 0..4 {
                    corners[i] = Vec3::new(m.x + lpts[i][0], gy, m.z + lpts[i][1]);
                    corners[i + 4] = Vec3::new(m.x + lpts[i][0], gy + 3.2, m.z + lpts[i][1]);
                }
                draw_box(corners, wire_col);
            }
        }
        _ => {}
    }
}

// =============================================================================
// Scene Drag Capture & Mutation Helpers
// =============================================================================

fn wall_ctrl_pts(w: &crate::model::WallStroke) -> Vec<[f32; 2]> {
    if let Some(nodes) = &w.nodes {
        nodes.iter().map(|n| [n.x, n.z]).collect()
    } else if let Some(pts) = &w.points {
        pts.iter().map(|p| [p.x, p.z]).collect()
    } else {
        Vec::new()
    }
}

fn stroke_ctrl_pts(s: &crate::model::Stroke) -> Vec<[f32; 2]> {
    if let Some(nodes) = &s.nodes {
        nodes.iter().map(|n| [n.x, n.z]).collect()
    } else if let Some(pts) = &s.points {
        pts.iter().map(|p| [p.x, p.z]).collect()
    } else {
        Vec::new()
    }
}

fn capture_drag_start(scene: &Scene, sel: &Selection, handle: GizmoHandle) -> Option<DragStartState> {
    match sel {
        Selection::Building { building_id, .. } => {
            let orig_tf = scene.transforms.get(building_id).copied().unwrap_or_default();
            Some(DragStartState::Building {
                base_id: building_id.clone(),
                orig_tf,
            })
        }
        Selection::Prop { uid } => {
            let p = scene.props.iter().find(|p| &p.uid == uid)?;
            Some(DragStartState::Prop {
                uid: uid.clone(),
                orig_pos: [p.x, p.y, p.z],
                orig_angle: p.angle,
                orig_scale: p.scale,
            })
        }
        Selection::Marker { uid } => {
            let m = scene.markers.iter().find(|m| &m.uid == uid)?;
            Some(DragStartState::Marker {
                uid: uid.clone(),
                orig_xz: [m.x, m.z],
            })
        }
        Selection::TerrainNode { uid } => {
            let t = scene.terrain_nodes.iter().find(|t| &t.uid == uid)?;
            Some(DragStartState::TerrainNode {
                uid: uid.clone(),
                orig_xz: [t.x, t.z],
                orig_h: t.height,
            })
        }
        Selection::Wall { uid } => {
            let w = scene.walls.iter().find(|w| &w.uid == uid)?;
            let pts = wall_ctrl_pts(w);
            if let GizmoHandle::Vertex(idx) = handle {
                pts.get(idx).map(|&pt| DragStartState::WallVertex {
                    uid: uid.clone(),
                    idx,
                    orig_pt: pt,
                })
            } else {
                Some(DragStartState::WallAll {
                    uid: uid.clone(),
                    orig_pts: pts,
                    orig_nodes: w.nodes.clone(),
                })
            }
        }
        Selection::Stroke { uid } => {
            let s = scene.strokes.iter().find(|s| &s.uid == uid)?;
            let pts = stroke_ctrl_pts(s);
            if let GizmoHandle::Vertex(idx) = handle {
                pts.get(idx).map(|&pt| DragStartState::StrokeVertex {
                    uid: uid.clone(),
                    idx,
                    orig_pt: pt,
                })
            } else {
                Some(DragStartState::StrokeAll {
                    uid: uid.clone(),
                    orig_pts: pts,
                })
            }
        }
        Selection::District { .. } => None,
    }
}

fn apply_drag_delta(
    scene: &mut Scene,
    state: &DragStartState,
    dx: f32,
    dy: f32,
    dz: f32,
    d_yaw: f32,
    scale_mul: f32,
) {
    match state {
        DragStartState::Building { base_id, orig_tf } => {
            let tf = scene.transforms.entry(base_id.clone()).or_default();
            tf.ox = ((orig_tf.ox + dx) * 100.0).round() / 100.0;
            tf.oy = ((orig_tf.oy + dy).clamp(-12.0, 24.0) * 100.0).round() / 100.0;
            tf.oz = ((orig_tf.oz + dz) * 100.0).round() / 100.0;
            tf.angle = ((orig_tf.angle + d_yaw) * 10000.0).round() / 10000.0;
        }
        DragStartState::Prop { uid, orig_pos, orig_angle, orig_scale } => {
            if let Some(p) = scene.props.iter_mut().find(|p| &p.uid == uid) {
                p.x = ((orig_pos[0] + dx) * 100.0).round() / 100.0;
                p.y = ((orig_pos[1] + dy).clamp(-6.0, 32.0) * 100.0).round() / 100.0;
                p.z = ((orig_pos[2] + dz) * 100.0).round() / 100.0;
                p.angle = ((orig_angle + d_yaw) * 10000.0).round() / 10000.0;
                p.scale = ((orig_scale * scale_mul).clamp(0.25, 4.0) * 100.0).round() / 100.0;
            }
        }
        DragStartState::Marker { uid, orig_xz } => {
            if let Some(m) = scene.markers.iter_mut().find(|m| &m.uid == uid) {
                m.x = ((orig_xz[0] + dx) * 100.0).round() / 100.0;
                m.z = ((orig_xz[1] + dz) * 100.0).round() / 100.0;
            }
        }
        DragStartState::TerrainNode { uid, orig_xz, orig_h } => {
            if let Some(t) = scene.terrain_nodes.iter_mut().find(|t| &t.uid == uid) {
                t.x = ((orig_xz[0] + dx) * 100.0).round() / 100.0;
                t.z = ((orig_xz[1] + dz) * 100.0).round() / 100.0;
                t.height = ((orig_h + dy).clamp(-8.0, 14.0) * 100.0).round() / 100.0;
            }
        }
        DragStartState::WallVertex { uid, idx, orig_pt } => {
            if let Some(w) = scene.walls.iter_mut().find(|w| &w.uid == uid) {
                let nx = ((orig_pt[0] + dx) * 100.0).round() / 100.0;
                let nz = ((orig_pt[1] + dz) * 100.0).round() / 100.0;
                if let Some(nodes) = &mut w.nodes {
                    if let Some(n) = nodes.get_mut(*idx) {
                        let ddx = nx - n.x;
                        let ddz = nz - n.z;
                        n.x = nx;
                        n.z = nz;
                        if let Some(ih) = &mut n.in_h {
                            ih.x += ddx;
                            ih.z += ddz;
                        }
                        if let Some(oh) = &mut n.out_h {
                            oh.x += ddx;
                            oh.z += ddz;
                        }
                    }
                } else if let Some(pts) = &mut w.points {
                    if let Some(p) = pts.get_mut(*idx) {
                        *p = Pt2 { x: nx, z: nz };
                    }
                }
            }
        }
        DragStartState::WallAll { uid, orig_pts, orig_nodes } => {
            if let Some(w) = scene.walls.iter_mut().find(|w| &w.uid == uid) {
                let npts = orig_pts.len().max(1) as f32;
                let cx = orig_pts.iter().map(|p| p[0]).sum::<f32>() / npts;
                let cz = orig_pts.iter().map(|p| p[1]).sum::<f32>() / npts;
                let cs = d_yaw.cos();
                let sn = d_yaw.sin();
                let xform = |px: f32, pz: f32| -> (f32, f32) {
                    let rx = px - cx;
                    let rz = pz - cz;
                    let nx = cx + rx * cs + rz * sn + dx;
                    let nz = cz - rx * sn + rz * cs + dz;
                    ((nx * 100.0).round() / 100.0, (nz * 100.0).round() / 100.0)
                };
                if let (Some(nodes), Some(onodes)) = (&mut w.nodes, orig_nodes.as_ref()) {
                    for (n, orig) in nodes.iter_mut().zip(onodes.iter()) {
                        let (nx, nz) = xform(orig.x, orig.z);
                        n.x = nx;
                        n.z = nz;
                        n.in_h = orig.in_h.map(|ih| {
                            let (hx, hz) = xform(ih.x, ih.z);
                            Pt2 { x: hx, z: hz }
                        });
                        n.out_h = orig.out_h.map(|oh| {
                            let (hx, hz) = xform(oh.x, oh.z);
                            Pt2 { x: hx, z: hz }
                        });
                    }
                } else if let Some(pts) = &mut w.points {
                    for (p, orig) in pts.iter_mut().zip(orig_pts.iter()) {
                        let (nx, nz) = xform(orig[0], orig[1]);
                        p.x = nx;
                        p.z = nz;
                    }
                }
            }
        }
        DragStartState::StrokeVertex { uid, idx, orig_pt } => {
            if let Some(s) = scene.strokes.iter_mut().find(|s| &s.uid == uid) {
                let nx = ((orig_pt[0] + dx) * 100.0).round() / 100.0;
                let nz = ((orig_pt[1] + dz) * 100.0).round() / 100.0;
                if let Some(nodes) = &mut s.nodes {
                    if let Some(n) = nodes.get_mut(*idx) {
                        let ddx = nx - n.x;
                        let ddz = nz - n.z;
                        n.x = nx;
                        n.z = nz;
                        if let Some(ih) = &mut n.in_h {
                            ih.x += ddx;
                            ih.z += ddz;
                        }
                        if let Some(oh) = &mut n.out_h {
                            oh.x += ddx;
                            oh.z += ddz;
                        }
                    }
                } else if let Some(pts) = &mut s.points {
                    if let Some(p) = pts.get_mut(*idx) {
                        *p = Pt2 { x: nx, z: nz };
                    }
                }
            }
        }
        DragStartState::StrokeAll { uid, orig_pts } => {
            if let Some(s) = scene.strokes.iter_mut().find(|s| &s.uid == uid) {
                if let Some(nodes) = &mut s.nodes {
                    for (n, orig) in nodes.iter_mut().zip(orig_pts.iter()) {
                        let nx = ((orig[0] + dx) * 100.0).round() / 100.0;
                        let nz = ((orig[1] + dz) * 100.0).round() / 100.0;
                        let ddx = nx - n.x;
                        let ddz = nz - n.z;
                        n.x = nx;
                        n.z = nz;
                        if let Some(ih) = &mut n.in_h {
                            ih.x += ddx;
                            ih.z += ddz;
                        }
                        if let Some(oh) = &mut n.out_h {
                            oh.x += ddx;
                            oh.z += ddz;
                        }
                    }
                } else if let Some(pts) = &mut s.points {
                    for (p, orig) in pts.iter_mut().zip(orig_pts.iter()) {
                        p.x = ((orig[0] + dx) * 100.0).round() / 100.0;
                        p.z = ((orig[1] + dz) * 100.0).round() / 100.0;
                    }
                }
            }
        }
    }
}
