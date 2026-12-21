// Built inside Studio's app module for the example only. Its normal binary
// has no film flag, camera track, foreign scene or live-export side effects.
use crate::stage::Stage;
use eframe::App;

const WORK: &str = "build/world-studio-reel";

#[derive(serde::Deserialize, Debug, Clone)]
struct Cue {
    id: u32,
    time: f32,
    mode: String,
    light: u32,
    #[serde(default)]
    plan: Option<[f32; 3]>,
    #[serde(default)]
    lens: Option<[f32; 6]>,
    #[serde(default)]
    cut: Option<f32>,
    #[serde(default)]
    height_from: Option<String>,
    #[serde(default)]
    roofs_off: bool,
    #[serde(default)]
    animation: f32,
    #[serde(default)]
    clean: bool,
    #[serde(default)]
    checks: bool,
}

struct Take {
    app: StudioApp,
    director: DemoDirector,
    frame: eframe::Frame,
    dirty: bool,
    last: f32,
}

fn aim(lens: [f32; 6]) -> FlyCamera {
    let [x, y, z, u, v, w] = lens;
    FlyCamera {
        x,
        y,
        z,
        yaw: (u - x).atan2(w - z),
        pitch: (v - y).atan2((u - x).hypot(w - z)),
    }
}

impl Take {
    fn new(stage: &Stage) -> Self {
        let mut cc = eframe::CreationContext::_new_kittest(stage.ctx.clone());
        cc.wgpu_render_state = Some(stage.gpu.clone());
        // Use an isolated clock, never the shared OBS flags that belong to
        // the interactive demo. Nothing here saves over a studio preset.
        let mut app = StudioApp::new(&cc, false);
        app.scene = Scene {
            name: "Canal District".into(),
            ..Default::default()
        };
        app.active_map = "blank".into();
        app.save_name = app.scene.name.clone();
        app.history = CommandHistory::new(&app.scene, "New Blank District");
        app.layout = LayoutMode::Only2D;
        app.lighting = 0;
        app.need_initial_fit = false;
        app.show_contours = true;
        app.show_districts = true;
        app.show_pathways = true;
        app.show_raiders = false;
        app.show_loot = false;
        app.canvas2d.pan_x = 0.;
        app.canvas2d.pan_z = 0.;
        app.canvas2d.zoom = 3.55;
        app.cam3d = aim([24., 38., 34., 64., 3., -4.]);
        app.rebuild_all();
        app.unsaved_edits = false;
        let director = DemoDirector {
            active: true,
            started: true,
            use_wall_clock: false,
            ..Default::default()
        };
        Self {
            app,
            director,
            frame: eframe::Frame::_new_kittest(),
            dirty: false,
            last: 0.,
        }
    }
    fn advance(&mut self, time: f32) {
        assert!((0.0..51.99).contains(&time) && time + 0.0001 >= self.last);
        let a = &mut self.app;
        while self.last + 0.0001 < time {
            let dt = (time - self.last).min(1. / 30.);
            self.director.t = self.last;
            let solve = self.director.tick(
                dt,
                &mut DemoTickCtx {
                    scene: &mut a.scene,
                    solved: &a.solved,
                    selection: &mut a.selection,
                    tool: &mut a.tool,
                    layout: &mut a.layout,
                    active_ground_type: &mut a.active_ground_type,
                    pen_closed: &mut a.pen_closed,
                    zone_paint_mode: &mut a.zone_paint_mode,
                    zone_fill_cfg: &mut a.zone_fill_cfg,
                    show_contours: &mut a.show_contours,
                    show_districts: &mut a.show_districts,
                    show_pathways: &mut a.show_pathways,
                    show_roofs: &mut a.show_roofs,
                    lighting: &mut a.lighting,
                    canvas2d: &mut a.canvas2d,
                    cam3d: &mut a.cam3d,
                    status_msg: &mut a.status_msg,
                },
            );
            if solve {
                let t = Instant::now();
                a.solved = Arc::new(solve_scene(&a.scene));
                a.solve_ms = t.elapsed().as_secs_f32() * 1000.;
                a.world_check = None;
                self.dirty = true;
            }
            self.last += dt;
        }
    }
    fn draw(&mut self, stage: &mut Stage, c: &Cue) -> Vec<u8> {
        let before = self.last;
        self.advance(c.time);
        // DemoDirector batches its interactive GPU uploads while dragging.
        // Interpolate the mesh at this exact exposure for smooth offline playback.
        if before < 43.2 && c.time >= 38.4 && c.time > before {
            self.dirty = true;
        }
        let a = &mut self.app;
        let keep = (
            a.layout,
            a.cam3d,
            a.canvas2d.pan_x,
            a.canvas2d.pan_z,
            a.canvas2d.zoom,
        );
        a.layout = match c.mode.as_str() {
            "plan" => LayoutMode::Only2D,
            "split" => LayoutMode::Split,
            "tool" | "world" => LayoutMode::Only3D,
            "editor" => a.layout,
            _ => panic!("unknown mode"),
        };
        if let Some(mut cam) = c.lens {
            let z = cam[2];
            let x = cam[0];
            let elevation = match c.height_from.as_deref() {
                Some("road") => a.solved.terrain.road_height(x, z),
                Some("ground") => a.solved.terrain.surface(&a.solved.road_network, x, z),
                None => 0.,
                _ => panic!("unknown camera height reference"),
            };
            cam[1] += elevation;
            cam[4] += elevation;
            a.cam3d = aim(cam);
        }
        if let Some([x, z, zoom]) = c.plan {
            a.canvas2d.pan_x = x;
            a.canvas2d.pan_z = z;
            a.canvas2d.zoom = zoom;
        }
        if self.dirty && !matches!(a.layout, LayoutMode::Only2D) {
            let t = Instant::now();
            let mesh = Arc::new(build_scene_mesh(&a.scene, &a.solved, &a.assets));
            a.mesh_ms = t.elapsed().as_secs_f32() * 1000.;
            a.tri_count = mesh.len() / 3;
            a.last_mesh_verts = mesh.clone();
            a.pending_mesh = Some(mesh);
            self.dirty = false;
        }
        if c.checks && a.world_check.is_none() {
            a.run_checks();
        }
        a.show_world_check = c.checks;
        a.lighting = c.light;
        a.show_roofs = !c.roofs_off;
        a.cut_y = c.cut.unwrap_or(999.);
        a.start_time = Instant::now() - std::time::Duration::from_secs_f32(c.animation);
        a.shot_hide_hud_frames = if c.clean { 1 } else { 0 };
        let result = stage.paint(|ctx| {
            if c.mode == "world" {
                // The same 3D callback the editor paints over its right panel,
                // here taking the full surface at an authored lens position.
                let rect = ctx.screen_rect();
                let cb = Viewport3DCallback {
                    camera: a.cam3d,
                    aspect: rect.aspect_ratio(),
                    cut_y: a.cut_y,
                    show_roofs: a.show_roofs,
                    show_markers: false,
                    lighting: a.lighting,
                    time: c.animation,
                    target_format: a.target_format,
                    pending_mesh: a.pending_mesh.take(),
                    trace_params: Default::default(),
                    pending_trace_img: None,
                };
                ctx.layer_painter(egui::LayerId::background())
                    .add(egui_wgpu::Callback::new_paint_callback(rect, cb));
            } else {
                // Stay in Studio's normal demo input mode while a stroke is in
                // progress. An idle preview clock suppresses interactive mouse-up
                // commits. Our separate shot clock drives the actual tools.
                a.demo = DemoDirector {
                    active: true,
                    started: true,
                    use_wall_clock: false,
                    ..Default::default()
                };
                a.update(ctx, &mut self.frame);
                ctx.graphics_mut(|g| {
                    let layer = egui::LayerId::new(
                        egui::Order::Foreground,
                        egui::Id::new("demo_director_overlay"),
                    );
                    if let Some(matte) = g.get_mut(layer) {
                        *matte = Default::default();
                    }
                });
                a.canvas2d.zoom = c.plan.map_or(keep.4, |plan| plan[2]);
                if !matches!(a.layout, LayoutMode::Only3D) {
                    if let (Some(pos), Some(rect)) = (self.director.cursor_w, a.last_2d_rect) {
                        let p = a.canvas2d.w2s(rect, pos[0], pos[1]);
                        if rect.contains(p) {
                            let pen = ctx.layer_painter(egui::LayerId::new(
                                egui::Order::Foreground,
                                egui::Id::new("pen"),
                            ));
                            let pulse = self.director.click_pulse;
                            let green = Color32::from_rgb(72, 255, 212);
                            pen.circle_stroke(p, 12., egui::Stroke::new(1.0f32, green));
                            if pulse > 0.005 {
                                pen.circle_stroke(
                                    p,
                                    14. + 24. * (1. - pulse),
                                    egui::Stroke::new(3.0f32, green.gamma_multiply(pulse)),
                                );
                            }
                            let vecs = [
                                [0., 0.],
                                [20., 13.],
                                [11., 15.],
                                [16., 23.],
                                [10., 25.],
                                [5., 17.],
                                [0., 21.],
                            ];
                            let tip: Vec<_> =
                                vecs.iter().map(|u| p + egui::vec2(u[0], u[1])).collect();
                            for ids in [[0, 1, 2, 6], [2, 3, 4, 5]] {
                                pen.add(egui::Shape::convex_polygon(
                                    ids.iter().map(|i| tip[*i]).collect(),
                                    Color32::WHITE,
                                    egui::Stroke::new(1.2f32, Color32::BLACK),
                                ));
                            }
                        }
                    }
                }
            }
        });
        (
            a.layout,
            a.cam3d,
            a.canvas2d.pan_x,
            a.canvas2d.pan_z,
            a.canvas2d.zoom,
        ) = keep;
        result
    }
}

pub fn record() -> Result<(), Box<dyn std::error::Error>> {
    let mut args = std::env::args().skip(1);
    let name = args.next().unwrap_or_else(|| "scout".into());
    if !name.bytes().all(|b| b.is_ascii_alphanumeric() || b == b'-') || name.is_empty() {
        return Err("bad roll name".into());
    }
    let root = PathBuf::from(WORK);
    let dest = root.join(&name);
    fs::create_dir_all(&dest)?;
    let src = fs::read_to_string(root.join(format!("{name}.json")))?;
    let (width, height, scale, cues): (u32, u32, f32, Vec<Cue>) = serde_json::from_str(&src)?;
    let mut stage = Stage::new(width, height, scale)?;
    let mut take = Take::new(&stage);
    if let Some(cue) = cues.first() {
        for _ in 0..2 {
            take.draw(&mut stage, cue);
        }
    }
    for (i, cue) in cues.iter().enumerate() {
        let pixels = take.draw(&mut stage, cue);
        fs::write(dest.join(format!("{:04}.rgba", cue.id)), pixels)?;
        if i % 30 == 0 || i + 1 == cues.len() || cues.len() <= 84 {
            eprintln!(
                "Shot {} / {:.2} s / {} buildings / {} props / {:.1}k tris / {:?} {:?}",
                cue.id,
                cue.time,
                take.app.solved.buildings.len(),
                take.app.scene.props.len(),
                take.app.tri_count as f32 * 0.001,
                take.app.last_2d_rect,
                take.app.last_3d_rect
            );
        }
    }
    fs::write(
        dest.join("district.json"),
        serde_json::to_vec_pretty(&take.app.scene)?,
    )?;
    let mut report = String::new();
    let a = &take.app;
    for b in &a.solved.buildings {
        let bb = &b.world_bounds;
        report.push_str(&format!(
            "{} {} {:.2} {:.2} {:.2} {:.2} {:.2} {}\n",
            b.id,
            b.base_id,
            bb.x0,
            bb.z0,
            bb.x1,
            bb.z1,
            b.base_y,
            b.interior_props.len()
        ));
    }
    fs::write(dest.join("buildings.txt"), report)?;
    let mut audit = crate::audit::inspect(&a.scene, &a.solved);
    if !take.dirty {
        audit.triangles = a.tri_count;
    }
    fs::write(dest.join("checks.json"), serde_json::to_vec_pretty(&audit)?)?;
    Ok(())
}
