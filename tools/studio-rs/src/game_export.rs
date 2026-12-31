use crate::assets::AssetLibrary;
use crate::catalogue::CELL_SIZE;
use crate::mesh_builder::{self, MeshStream, Vertex};
use crate::model::Scene;
use crate::road_solver::{point_in_poly, pt_seg_dist};
use crate::wfc_solver::{local_to_world_xf, solve_scene, world_to_local_xf, SolvedBuilding, SolvedScene};
use std::collections::{BTreeMap, VecDeque};
use std::fmt::Write as FmtWrite;
use std::path::{Path, PathBuf};
use std::time::{Instant, SystemTime, UNIX_EPOCH};

#[path="plots.rs"]
mod plots;
#[path="buried.rs"]
mod buried;
#[path="deployment.rs"]
mod deployment;
#[path="stock.rs"]
mod stock;
#[path = "practicals.rs"]
mod practicals;
#[path = "surface_edges.rs"]
mod surface_edges;
#[path = "instances.rs"]
mod instances;
#[path = "undergrowth.rs"]
mod undergrowth;

const SPACE: f32 = 64.0;
const LOCAL_SPACE: f32 = 512.0;
const SURFACE_SIDE: usize = 2048;
const HEIGHT_SIDE: usize = 513;

#[derive(Clone, Copy)]
struct Tri3 {
    v: [Vertex; 3],
}

#[derive(Clone, Copy)]
struct CollBlock {
    x: f32,
    z: f32,
    w: f32,
    d: f32,
    h: f32,
    y: f32,
    sheet: i32,
}

#[derive(Clone, Copy)]
struct ExportRoof {
    x: f32,
    z: f32,
    w: f32,
    d: f32,
    s: f32,
    c: f32,
}

#[derive(Clone)]
struct ExportRoom {
    x: f32,
    z: f32,
    w: f32,
    d: f32,
    h: f32,
    name: String,
}

#[derive(Clone, Copy)]
struct ExportDoor {
    x: f32,
    z: f32,
    room: i32,
    crosswise: bool,
    width: f32,
}

#[derive(Clone)]
struct ExportExit {
    x: f32,
    z: f32,
    lx: f32,
    ly: f32,
    lz: f32,
    name: String,
}

#[derive(Clone, Copy)]
struct ExportLamp {
    x: f32,
    z: f32,
    y: f32,
    tint: i32,
}

#[derive(Clone)]
struct ExportSite {
    ax: f32,
    az: f32,
    name: String,
    sx: f32,
    sy: f32,
    sz: f32,
    axis: i32,
    pool: &'static str,
    level: u8,
    shelf: u8, // Warehouse decks numbered from the ground up.
    first: i32,
    vertices: i32,
}

#[derive(Clone, Copy)]
struct ExportPathSeg {
    x: f32,
    z: f32,
    end_x: f32,
    end_z: f32,
    r: f32,
    kind: i32,
}

#[derive(Clone)]
struct ExportCamera {
    sx: f32,
    sz: f32,
    ix: f32,
    iz: f32,
    hdg: f32,
    fac: f32,
    place: String,
    room: String,
}

#[derive(Clone)]
struct ExportView {
    x: f32,
    z: f32,
    yaw: f32,
    pitch: f32,
    tag: String,
    name: String,
}

#[derive(Clone, Copy)]
struct ExportEdge {
    ax: f32,
    az: f32,
    bx: f32,
    bz: f32,
}

#[derive(Clone, Copy)]
struct ExportThreshold {
    ax: f32,
    az: f32,
    ox: f32,
    oz: f32,
    width: f32,
    gate: i32,
}

#[derive(Clone)]
struct ExportInterior {
    first: i32,
    doors: i32,
    job: i32,
    jobs: i32,
    cx: f32,
    cz: f32,
    w: f32,
    d: f32,
    s: f32,
    c: f32,
    ceiling: f32,
    // Centre and half extents of occupied slabs for concave interiors.
    slabs: Vec<[f32;4]>,
    // Same local cell grid and material IDs as the rendered ground floor.
    // Zero marks the holes in a concave building.
    columns: usize,
    finishes: Vec<u8>,
    story: f32,
    upper: Vec<u8>,
}

#[derive(Clone, Copy)]
struct ExportFixture {
    px: f32,
    pz: f32,
    fx: f32,
    fz: f32,
    h: f32,
}

/// Centre on the glass plane, outward normal, then absolute sill and clear spans.
struct ExportPane {
    centre:[f32;2], normal:[f32;2], sill:f32, width:f32, height:f32,
}

#[cfg_attr(test, derive(Default))]
struct ExportedLayout {
    panes: Vec<ExportPane>,
    heights: Vec<i16>,
    blocks: Vec<CollBlock>,
    trunks: Vec<CollBlock>,
    bushes: Vec<CollBlock>,
    foliage: undergrowth::Contacts,
    cover: Vec<ExportRoof>,
    aisles: Vec<[f32; 2]>,
    rooms: Vec<ExportRoom>,
    doors: Vec<ExportDoor>,
    spawns: Vec<[f32; 2]>,
    approaches: Vec<[f32; 2]>,
    homes: Vec<[f32; 2]>,
    nests: Vec<[f32; 2]>,
    rivals: Vec<[f32; 2]>,
    visits: Vec<[f32; 2]>,
    watches: Vec<ExportEdge>,
    exits: Vec<ExportExit>,
    lamps: Vec<ExportLamp>,
    streetlights: Vec<u32>,
    beams: Vec<([f32; 2], bool)>,
    sources: Vec<practicals::Source>,
    sites: Vec<ExportSite>,
    path_segments: Vec<ExportPathSeg>,
    crossings: [[f32; 2]; 6],
    crossing_widths: [f32; 6],
    crossing_posts: [[f32; 2]; 12],
    cameras: Vec<ExportCamera>,
    views: Vec<ExportView>,
    perimeter: Vec<ExportEdge>,
    routes: Vec<ExportEdge>,
    thresholds: Vec<ExportThreshold>,
    stairs: Vec<([f32;2],[f32;2],f32,f32,u32,u8)>,
    stair_plans: std::collections::BTreeMap<usize,crate::stairs::Plan>,
    interiors: Vec<ExportInterior>,
    workplaces: Vec<[f32; 2]>,
    phones: Vec<ExportFixture>,
    breakers: Vec<ExportFixture>,
    lifts: Vec<ExportFixture>,
    receivers: Vec<ExportFixture>,
    lift_anchor: [f32; 2],
    dead_drop_site_indices: Vec<usize>,
    dead_drop_coords: Vec<[f32; 3]>,
}

fn pool_to_u8(pool: &str) -> u8 {
    match pool {
        "Search" => 0,
        "WeaponCase" => 1,
        "WeaponCrate" => 2,
        "Utility" => 3,
        "Freight" => 4,
        "Duffel" => 5,
        "Service" => 6,
        "Field" => 7,
        "Vault" => 8,
        "Medic" => 9,
        "Cooler" => 10,
        "Suitcase" => 11,
        "Cash" => 12,
        "Files" => 13,
        "Tackle" => 14,
        "Recorder" => 15,
        "Locker" => 16,
        "Reliquary" => 17,
        "Produce" => 18,
        "Drum" => 19,
        "Pod" => 20,
        "Clinic"=>22, "Works"=>23, "Signal"=>24, "Rations"=>25, "Watch"=>26,
        "Effects"=>27, "Votive"=>28, "BenchGun"=>30, "RackGun"=>31, "WallGun"=>32,
        "Rounds"=>33, "AmmoBox"=>34, "LooseAmmo"=>35,
        _ => 0,
    }
}

fn epoch_ms() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_millis() as u64)
        .unwrap_or(1)
}

fn atomic_write(path: &Path, data: &[u8]) -> Result<(), String> {
    let tmp = path.with_extension("tmp");
    std::fs::write(&tmp, data).map_err(|e| format!("write {}: {}", tmp.display(), e))?;
    std::fs::rename(&tmp, path).map_err(|e| format!("rename {} -> {}: {}", tmp.display(), path.display(), e))
}

/// Locate Dead Current's live `build/assets` directory relative to CWD or executable.
pub fn find_game_assets_dir() -> PathBuf {
    let mut cands: Vec<PathBuf> = Vec::new();
    if let Ok(cwd) = std::env::current_dir() {
        let mut p = cwd.as_path();
        for _ in 0..5 {
            cands.push(p.join("build/assets"));
            if let Some(parent) = p.parent() {
                p = parent;
            } else {
                break;
            }
        }
    }
    if let Ok(exe) = std::env::current_exe() {
        let mut p = exe.as_path();
        for _ in 0..6 {
            cands.push(p.join("build/assets"));
            if let Some(parent) = p.parent() {
                p = parent;
            } else {
                break;
            }
        }
    }
    for c in &cands {
        if c.is_dir() {
            return c.clone();
        }
    }
    cands.into_iter().next().unwrap_or_else(|| PathBuf::from("build/assets"))
}

/// Locate the compiled standalone decoupled Map Previewer (`build/dead-current-preview`).
pub fn find_preview_binary() -> Option<PathBuf> {
    let assets_dir = find_game_assets_dir();
    if let Some(build_dir) = assets_dir.parent() {
        let bin = build_dir.join("dead-current-preview");
        if bin.is_file() {
            return Some(bin);
        }
    }
    let fallback = PathBuf::from("build/dead-current-preview");
    if fallback.is_file() {
        Some(fallback)
    } else {
        None
    }
}

/// Locate the compiled native Dead Current executable (`build/dead-current`).
pub fn find_game_binary() -> Option<PathBuf> {
    let assets_dir = find_game_assets_dir();
    if let Some(build_dir) = assets_dir.parent() {
        let bin = build_dir.join("dead-current");
        if bin.is_file() {
            return Some(bin);
        }
    }
    let fallback = PathBuf::from("build/dead-current");
    if fallback.is_file() {
        Some(fallback)
    } else {
        None
    }
}

/// Write a tiny atomic teleport bookmark so the live running game jumps directly to Studio's camera!
pub fn write_teleport_bookmark(assets_dir: &Path, x: f32, z: f32, yaw: f32, pitch: f32) -> Result<(), String> {
    std::fs::create_dir_all(assets_dir).map_err(|e| format!("mkdir {}: {}", assets_dir.display(), e))?;
    let payload = format!(
        "rev={} x={:.3} z={:.3} yaw={:.4} pitch={:.4}\n",
        epoch_ms(),
        x,
        z,
        yaw,
        pitch.clamp(-1.2, 1.2)
    );
    atomic_write(&assets_dir.join("kestrel2.teleport"), payload.as_bytes())
}

/// Live hot-reload export straight from World Studio's already-solved in-memory Scene + Mesh!
/// Atomically writes `kestrel2.live.bin`, `kestrel2.layout.bin`, and bumps `kestrel2.rev`.
pub fn export_live_bundle_from_memory(
    assets_dir: &Path,
    map_name: &str,
    scene: &Scene,
    solved: &SolvedScene,
    base_verts: &[Vertex],
) -> Result<String, String> {
    let t0 = Instant::now();
    std::fs::create_dir_all(assets_dir).map_err(|e| format!("mkdir {}: {}", assets_dir.display(), e))?;

    let mut layout = build_exported_layout(scene, solved);
    let mut verts = base_verts.to_vec();
    append_service_lift_mesh(&mut verts, &layout);
    practicals::install(scene, &solved, &mut verts, &mut layout);

    let mesh_path = assets_dir.join("kestrel2.live.bin");
    let mesh_tmp = assets_dir.join("kestrel2.live.bin.tmp");
    let (batch_count, tri_count, lid_ranges) =
        write_native_bin_mesh(&mesh_tmp, &verts, solved, &mut layout, None, None)?;
    let revision=epoch_ms();
    let mut stamp=b"DCPAIR01".to_vec();
    stamp.extend_from_slice(&revision.to_le_bytes());
    {
        use std::io::Write;
        std::fs::OpenOptions::new().append(true).open(&mesh_tmp)
            .and_then(|mut file|file.write_all(&stamp))
            .map_err(|e|format!("tag mesh: {e}"))?;
    }

    for (idx, &(first, count)) in lid_ranges.iter().enumerate() {
        if let Some(&si) = layout.dead_drop_site_indices.get(idx) {
            layout.sites[si].first = first as i32;
            layout.sites[si].vertices = count as i32;
        }
    }

    let mut layout_bytes=serialize_layout_bin(&layout);
    layout_bytes.extend_from_slice(&stamp);
    std::fs::rename(&mesh_tmp,&mesh_path)
        .map_err(|e|format!("rename {} -> {}: {}",mesh_tmp.display(),mesh_path.display(),e))?;
    atomic_write(&assets_dir.join("kestrel2.layout.bin"), &layout_bytes)?;

    let clean_name: String = map_name
        .chars()
        .map(|c| if c.is_ascii_alphanumeric() || c == '-' || c == '_' || c == ' ' { c } else { '_' })
        .collect();
    let rev_txt = format!("rev={} map={}\n", revision, clean_name.trim());
    atomic_write(&assets_dir.join("kestrel2.rev"), rev_txt.as_bytes())?;

    Ok(format!(
        "Synced '{}' live in {:.0} ms ({} batches, {}k tris, {} sites)",
        clean_name.trim(),
        t0.elapsed().as_secs_f32() * 1000.0,
        batch_count,
        tri_count / 1000,
        layout.sites.len()
    ))
}

fn serialize_layout_bin(l: &ExportedLayout) -> Vec<u8> {
    // Build compact deduplicated string table so C++ stores `vector<string>` and binds stable `const char*`!
    let mut strings: Vec<String> = Vec::new();
    let mut str_map: BTreeMap<String, u32> = BTreeMap::new();
    let mut intern = |s: &str| -> u32 {
        if let Some(&id) = str_map.get(s) {
            return id;
        }
        let id = strings.len() as u32;
        strings.push(s.to_string());
        str_map.insert(s.to_string(), id);
        id
    };

    // Pre-intern all strings
    let room_names: Vec<u32> = l.rooms.iter().map(|r| intern(&r.name)).collect();
    let exit_names: Vec<u32> = l.exits.iter().map(|e| intern(&e.name)).collect();
    let site_names: Vec<u32> = l.sites.iter().map(|s| intern(&s.name)).collect();
    let cam_strs: Vec<(u32, u32)> = l.cameras.iter().map(|c| (intern(&c.place), intern(&c.room))).collect();
    let view_strs: Vec<(u32, u32)> = l.views.iter().map(|v| (intern(&v.tag), intern(&v.name))).collect();

    let mut out: Vec<u8> = Vec::with_capacity(680 * 1024);
    let push_u32 = |b: &mut Vec<u8>, v: u32| b.extend_from_slice(&v.to_le_bytes());
    let push_i32 = |b: &mut Vec<u8>, v: i32| b.extend_from_slice(&v.to_le_bytes());
    let push_f32 = |b: &mut Vec<u8>, v: f32| b.extend_from_slice(&v.to_le_bytes());
    let push_vec2 = |b: &mut Vec<u8>, p: [f32; 2]| {
        b.extend_from_slice(&p[0].to_le_bytes());
        b.extend_from_slice(&p[1].to_le_bytes());
    };
    let push_blocks = |b: &mut Vec<u8>, list: &[CollBlock]| {
        push_u32(b, list.len() as u32);
        for x in list {
            push_f32(b, x.x);
            push_f32(b, x.z);
            push_f32(b, x.w);
            push_f32(b, x.d);
            push_f32(b, x.h);
            push_f32(b, x.y);
            push_i32(b, x.sheet);
        }
    };
    let push_vec2s = |b: &mut Vec<u8>, list: &[[f32; 2]]| {
        push_u32(b, list.len() as u32);
        for &p in list {
            push_vec2(b, p);
        }
    };
    let push_edges = |b: &mut Vec<u8>, list: &[ExportEdge]| {
        push_u32(b, list.len() as u32);
        for e in list {
            push_f32(b, e.ax);
            push_f32(b, e.az);
            push_f32(b, e.bx);
            push_f32(b, e.bz);
        }
    };
    let push_fixtures = |b: &mut Vec<u8>, list: &[ExportFixture]| {
        push_u32(b, list.len() as u32);
        for f in list {
            push_f32(b, f.px);
            push_f32(b, f.pz);
            push_f32(b, f.fx);
            push_f32(b, f.fz);
            push_f32(b, f.h);
        }
    };

    // Header
    out.extend_from_slice(b"DCLY");
    push_u32(&mut out, 5);

    // 513 x 513 int16 heightfield
    for &h in &l.heights {
        out.extend_from_slice(&h.to_le_bytes());
    }

    // String table
    push_u32(&mut out, strings.len() as u32);
    for s in &strings {
        let bytes = s.as_bytes();
        push_u32(&mut out, bytes.len() as u32);
        out.extend_from_slice(bytes);
    }

    push_blocks(&mut out, &l.blocks);
    push_blocks(&mut out, &l.trunks);
    push_blocks(&mut out, &l.bushes);

    push_u32(&mut out, l.cover.len() as u32);
    for r in &l.cover {
        push_f32(&mut out, r.x);
        push_f32(&mut out, r.z);
        push_f32(&mut out, r.w);
        push_f32(&mut out, r.d);
        push_f32(&mut out, r.s);
        push_f32(&mut out, r.c);
    }

    push_vec2s(&mut out, &l.aisles);

    push_u32(&mut out, l.rooms.len() as u32);
    for (r, &ni) in l.rooms.iter().zip(room_names.iter()) {
        push_f32(&mut out, r.x);
        push_f32(&mut out, r.z);
        push_f32(&mut out, r.w);
        push_f32(&mut out, r.d);
        push_f32(&mut out, r.h);
        push_u32(&mut out, ni);
    }

    push_u32(&mut out, l.doors.len() as u32);
    for d in &l.doors {
        push_f32(&mut out, d.x);
        push_f32(&mut out, d.z);
        push_i32(&mut out, d.room);
        out.push(if d.crosswise { 1 } else { 0 });
        out.extend_from_slice(&[0u8; 3]);
        push_f32(&mut out, d.width);
    }

    push_vec2s(&mut out, &l.spawns);
    push_vec2s(&mut out, &l.approaches);
    push_vec2s(&mut out, &l.homes);
    push_vec2s(&mut out, &l.nests);
    push_vec2s(&mut out, &l.rivals);
    push_vec2s(&mut out, &l.visits);
    push_edges(&mut out, &l.watches);

    push_u32(&mut out, l.exits.len() as u32);
    for (e, &ni) in l.exits.iter().zip(exit_names.iter()) {
        push_f32(&mut out, e.x);
        push_f32(&mut out, e.z);
        push_f32(&mut out, e.lx);
        push_f32(&mut out, e.ly);
        push_f32(&mut out, e.lz);
        push_u32(&mut out, ni);
    }

    push_u32(&mut out, l.lamps.len() as u32);
    for lm in &l.lamps {
        push_f32(&mut out, lm.x);
        push_f32(&mut out, lm.z);
        push_f32(&mut out, lm.y);
        push_i32(&mut out, lm.tint);
    }

    push_u32(&mut out, l.sites.len() as u32);
    for (s, &ni) in l.sites.iter().zip(site_names.iter()) {
        push_f32(&mut out, s.ax);
        push_f32(&mut out, s.az);
        push_u32(&mut out, ni);
        push_f32(&mut out, s.sx);
        push_f32(&mut out, s.sy);
        push_f32(&mut out, s.sz);
        push_i32(&mut out, s.axis);
        out.push(pool_to_u8(s.pool));
        out.extend_from_slice(&[s.level,s.shelf,0]);
        push_i32(&mut out, s.first);
        push_i32(&mut out, s.vertices);
    }

    push_u32(&mut out, l.path_segments.len() as u32);
    for ps in &l.path_segments {
        push_f32(&mut out, ps.x);
        push_f32(&mut out, ps.z);
        push_f32(&mut out, ps.end_x);
        push_f32(&mut out, ps.end_z);
        push_f32(&mut out, ps.r);
        push_i32(&mut out, ps.kind);
    }

    for &p in &l.crossings {
        push_vec2(&mut out, p);
    }
    for &w in &l.crossing_widths {
        push_f32(&mut out, w);
    }
    for &p in &l.crossing_posts {
        push_vec2(&mut out, p);
    }

    push_u32(&mut out, l.cameras.len() as u32);
    for (c, &(pi, ri)) in l.cameras.iter().zip(cam_strs.iter()) {
        push_f32(&mut out, c.sx);
        push_f32(&mut out, c.sz);
        push_f32(&mut out, c.ix);
        push_f32(&mut out, c.iz);
        push_f32(&mut out, c.hdg);
        push_f32(&mut out, c.fac);
        push_u32(&mut out, pi);
        push_u32(&mut out, ri);
    }

    push_u32(&mut out, l.views.len() as u32);
    for (v, &(ti, ni)) in l.views.iter().zip(view_strs.iter()) {
        push_f32(&mut out, v.x);
        push_f32(&mut out, v.z);
        push_f32(&mut out, v.yaw);
        push_f32(&mut out, v.pitch);
        push_u32(&mut out, ti);
        push_u32(&mut out, ni);
    }

    push_edges(&mut out, &l.perimeter);
    push_edges(&mut out, &l.routes);

    push_u32(&mut out, l.thresholds.len() as u32);
    for t in &l.thresholds {
        push_f32(&mut out, t.ax);
        push_f32(&mut out, t.az);
        push_f32(&mut out, t.ox);
        push_f32(&mut out, t.oz);
        push_f32(&mut out, t.width);
        push_i32(&mut out, t.gate);
    }

    push_u32(&mut out, l.interiors.len() as u32);
    for h in &l.interiors {
        push_i32(&mut out, h.first);
        push_i32(&mut out, h.doors);
        push_i32(&mut out, h.job);
        push_i32(&mut out, h.jobs);
        push_f32(&mut out, h.cx);
        push_f32(&mut out, h.cz);
        push_f32(&mut out, h.w);
        push_f32(&mut out, h.d);
        push_f32(&mut out, h.s);
        push_f32(&mut out, h.c);
        push_f32(&mut out, h.ceiling);
        push_u32(&mut out,h.slabs.len() as u32);
        for slab in &h.slabs {
            for &v in slab {push_f32(&mut out,v);}
        }
    }

    push_vec2s(&mut out, &l.workplaces);
    push_fixtures(&mut out, &l.phones);
    push_fixtures(&mut out, &practicals::mounts(&l.phones,false));
    push_fixtures(&mut out, &practicals::mounts(&l.phones,true));
    push_fixtures(&mut out, &l.breakers);
    push_fixtures(&mut out, &l.lifts);
    push_fixtures(&mut out, &l.receivers);
    push_u32(&mut out, l.sources.len() as u32);
    for s in &l.sources {
        push_vec2(&mut out, [s.x, s.z]);
        push_f32(&mut out, s.y);
        out.push(s.kind);
        out.push(s.seed);
    }
    push_u32(&mut out,l.stairs.len() as u32);
    for &(at,axis,y,h,n,_) in &l.stairs {
        push_vec2(&mut out,at);
        push_vec2(&mut out,axis);
        push_f32(&mut out,y);
        push_f32(&mut out,h);
        push_u32(&mut out,n);
    }
    // The walking surface is written from the same runs as the treads.
    // Legacy single-cell stairs and prop stairs have no STEP entry.
    if !l.stair_plans.is_empty() {
        out.extend_from_slice(b"STEP");
        push_u32(&mut out, l.stair_plans.len() as u32);
        for (&i, p) in &l.stair_plans {
            push_u32(&mut out, i as u32);
            push_f32(&mut out, p.landing);
            push_u32(&mut out, p.runs.len() as u32);
            for r in &p.runs {
                push_vec2(&mut out, r.a.to_array());
                push_vec2(&mut out, r.b.to_array());
                for n in [r.width, r.lo, r.hi] {
                    push_f32(&mut out, n);
                }
            }
            push_u32(&mut out, p.edges.len() as u32);
            for e in &p.edges {
                push_vec2(&mut out, e.a.to_array());
                push_vec2(&mut out, e.b.to_array());
                out.push(e.kind.gate());
            }
        }
    }
    // Optional v4 tail. Older live preview clients stop after the stairs.
    out.extend_from_slice(b"SLMP");
    push_u32(&mut out, l.streetlights.len() as u32);
    for &i in &l.streetlights { push_u32(&mut out, i); }
    // Keep the original lamp indices for encounters. Old bundles without
    // optics still load and use the omnidirectional light path.
    out.extend_from_slice(b"BEAM");
    push_u32(&mut out, l.beams.len() as u32);
    for &(direction, yard) in &l.beams {
        push_vec2(&mut out, direction);
        out.push(yard as u8);
    }
    // Optional, after SLMP so pre-existing Studio bundles remain readable.
    out.extend_from_slice(b"FLRS");
    push_u32(&mut out, l.stairs.len() as u32);
    for s in &l.stairs { out.push(s.5); }
    push_u32(&mut out, l.interiors.len() as u32);
    for room in &l.interiors {
        push_u32(&mut out,room.columns as u32);
        push_u32(&mut out,room.finishes.len() as u32);
        out.extend_from_slice(&room.finishes);
        push_f32(&mut out,room.story);
        push_u32(&mut out,room.upper.len() as u32);
        out.extend_from_slice(&room.upper);
    }
    out.extend_from_slice(b"PANE");
    push_u32(&mut out,l.panes.len() as u32);
    for p in &l.panes {
        for x in [p.centre[0],p.centre[1],p.normal[0],p.normal[1],p.sill,p.width,p.height] {
            push_f32(&mut out,x);
        }
    }
    out
}

fn format_layout_inc(l: &ExportedLayout) -> String {
    let mut src = String::with_capacity(512 * 1024);
    writeln!(src, "// Auto-generated by Dead Current World Studio").unwrap();

    writeln!(src, "#ifdef DC_K2_EMIT_HEIGHTS").unwrap();
    writeln!(src, "{{").unwrap();
    for row in l.heights.chunks(160) {
        for (idx, &v) in row.iter().enumerate() {
            if idx > 0 {
                src.push(',');
            }
            let _ = write!(src, "{}", v);
        }
        src.push_str(",\n");
    }
    writeln!(src, "}}").unwrap();
    writeln!(src, "#endif").unwrap();

    writeln!(src, "#ifdef DC_K2_EMIT_LAYOUT").unwrap();
    writeln!(src, "static Layout makeK2(){{").unwrap();
    writeln!(src, "    Layout m;").unwrap();

    let emit_blocks = |out: &mut String, name: &str, list: &[CollBlock]| {
        if list.is_empty() { return; }
        // Oblique streets generate hundreds of thousands of collision
        // slices. A vector initializer_list would materialise them all on
        // the caller's stack (including the browser's 8 MiB stack).
        writeln!(out, "    static constexpr Block {name}[] = {{").unwrap();
        for b in list {
            writeln!(
                out,
                "        {{{},{},{},{},{},{},{}}},",
                cf(b.x), cf(b.z), cf(b.w), cf(b.d), cf(b.h), cf(b.y), b.sheet
            )
            .unwrap();
        }
        writeln!(out, "    }};").unwrap();
        writeln!(out, "    m.{name}.assign(std::begin({name}), std::end({name}));").unwrap();
    };
    emit_blocks(&mut src, "blocks", &l.blocks);
    emit_blocks(&mut src, "trunks", &l.trunks);
    emit_blocks(&mut src, "bushes", &l.bushes);
    l.foliage.emit(&mut src);

    writeln!(src, "    m.cover = {{").unwrap();
    for r in &l.cover {
        writeln!(
            src,
            "        {{{{{},{}}},{},{},{},{}}},",
            cf(r.x), cf(r.z), cf(r.w), cf(r.d), cf(r.s), cf(r.c)
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    let fmt_vec2_list = |pts: &[[f32; 2]]| -> String {
        pts.iter()
            .map(|p| format!("{{{},{}}}", cf(p[0]), cf(p[1])))
            .collect::<Vec<_>>()
            .join(", ")
    };
    writeln!(src, "    m.aisles = {{{}}};", fmt_vec2_list(&l.aisles)).unwrap();

    writeln!(src, "    m.rooms = {{").unwrap();
    for r in &l.rooms {
        writeln!(
            src,
            "        {{{},{},{},{},{},{}}},",
            cf(r.x), cf(r.z), cf(r.w), cf(r.d), cf(r.h), escape_cpp_str(&r.name)
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.doors = {{").unwrap();
    for d in &l.doors {
        writeln!(
            src,
            "        {{{},{},{},{},{}}},",
            cf(d.x),
            cf(d.z),
            d.room,
            if d.crosswise { "true" } else { "false" },
            cf(d.width)
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.spawns = {{{}}};", fmt_vec2_list(&l.spawns)).unwrap();
    writeln!(src, "    m.approaches = {{{}}};", fmt_vec2_list(&l.approaches)).unwrap();
    writeln!(src, "    m.homes = {{{}}};", fmt_vec2_list(&l.homes)).unwrap();
    writeln!(src, "    m.nests = {{{}}};", fmt_vec2_list(&l.nests)).unwrap();
    writeln!(src, "    m.visits = {{{}}};", fmt_vec2_list(&l.visits)).unwrap();
    writeln!(src, "    m.rivals = {{{}}};", fmt_vec2_list(&l.rivals)).unwrap();

    let emit_edges = |out: &mut String, name: &str, list: &[ExportEdge]| {
        writeln!(out, "    m.{} = {{", name).unwrap();
        for e in list {
            writeln!(
                out,
                "        {{{{{},{}}},{{{},{}}}}},",
                cf(e.ax), cf(e.az), cf(e.bx), cf(e.bz)
            )
            .unwrap();
        }
        writeln!(out, "    }};").unwrap();
    };
    emit_edges(&mut src, "watches", &l.watches);

    writeln!(src, "    m.exits = {{").unwrap();
    for e in &l.exits {
        writeln!(
            src,
            "        {{{{{},{}}},{},{},{},{}}},",
            cf(e.x), cf(e.z), cf(e.lx), cf(e.ly), cf(e.lz), escape_cpp_str(&e.name)
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.lamps = {{").unwrap();
    for lm in &l.lamps {
        writeln!(src, "        {{{{{},{}}},{},{}}},", cf(lm.x), cf(lm.z), cf(lm.y), lm.tint).unwrap();
    }
    writeln!(src, "    }};").unwrap();
    writeln!(src, "    m.streetlights = {{").unwrap();
    for i in &l.streetlights { writeln!(src, "        {i},").unwrap(); }
    writeln!(src, "    }};").unwrap();
    writeln!(src, "    m.beams = {{").unwrap();
    for &([x,z], yard) in &l.beams {
        writeln!(src, "        {{{{{x:.8}f,{z:.8}f}},{yard}}},").unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.sources = {{").unwrap();
    for s in &l.sources {
        writeln!(src, "        {{{{{},{}}},{},{},{}}},", cf(s.x), cf(s.z), cf(s.y), s.kind, s.seed).unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.sites = {{").unwrap();
    for s in &l.sites {
        writeln!(src,
            "        {{{{{},{}}},{},{},{},{},{},Pool::{},{},{},{},{}}},",
            cf(s.ax),cf(s.az),escape_cpp_str(&s.name),cf(s.sx),cf(s.sy),cf(s.sz),
            s.axis,s.pool,s.first,s.vertices,s.level,s.shelf).unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.pathSegments = {{").unwrap();
    for ps in &l.path_segments {
        writeln!(
            src,
            "        {{{{{},{}}},{},{},{},{}}},",
            cf(ps.x), cf(ps.z), cf(ps.end_x), cf(ps.end_z), cf(ps.r), ps.kind
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.crossings = {{{{{}}}}};", fmt_vec2_list(&l.crossings)).unwrap();
    writeln!(
        src,
        "    m.crossingWidths = {{{{{}}}}};",
        l.crossing_widths.iter().map(|&w| cf(w)).collect::<Vec<_>>().join(", ")
    )
    .unwrap();
    writeln!(src, "    m.crossingPosts = {{{{{}}}}};", fmt_vec2_list(&l.crossing_posts)).unwrap();

    writeln!(src, "    m.cameras = {{").unwrap();
    for c in &l.cameras {
        writeln!(
            src,
            "        {{{{{},{}}},{{{},{}}},{},{},{},{}}},",
            cf(c.sx),
            cf(c.sz),
            cf(c.ix),
            cf(c.iz),
            cf(c.hdg),
            cf(c.fac),
            escape_cpp_str(&c.place),
            escape_cpp_str(&c.room)
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.views = {{").unwrap();
    for v in &l.views {
        writeln!(
            src,
            "        {{{{{},{}}},{},{},{},{}}},",
            cf(v.x),
            cf(v.z),
            cf(v.yaw),
            cf(v.pitch),
            escape_cpp_str(&v.tag),
            escape_cpp_str(&v.name)
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    emit_edges(&mut src, "routes", &l.routes);
    emit_edges(&mut src, "perimeter", &l.perimeter);

    writeln!(src,"    m.stairs = {{").unwrap();
    for &([x,z],[dx,dz],y,h,n,mat) in &l.stairs {
        writeln!(src,"        {{{{{},{}}},{{{},{}}},{},{},{},{}}},",cf(x),cf(z),cf(dx),cf(dz),cf(y),cf(h),n,mat).unwrap();
    }
    writeln!(src,"    }};").unwrap();
    for (&i,p) in &l.stair_plans {
        let point=|v:glam::Vec2|format!("{{{:.5}f,{:.5}f}}",v.x,v.y);
        writeln!(src,"    m.stairs[{i}].landing={};",cf(p.landing)).unwrap();
        writeln!(src,"    m.stairs[{i}].runs={{").unwrap();
        for r in &p.runs {
            writeln!(
                src,
                "        {{{},{},{},{:.7}f,{:.7}f}},",
                point(r.a),
                point(r.b),
                cf(r.width),
                r.lo,
                r.hi
            )
            .unwrap();
        }
        writeln!(src, "    }};\n    m.stairs[{i}].guards={{").unwrap();
        for e in &p.edges {
            writeln!(
                src,
                "        {{{},{},{}}},",
                point(e.a),
                point(e.b),
                e.kind.gate()
            )
            .unwrap();
        }
        writeln!(src, "    }};").unwrap();
    }
    writeln!(src, "    m.thresholds = {{").unwrap();
    for t in &l.thresholds {
        writeln!(
            src,
            "        {{{{{},{}}},{{{},{}}},{},{}}},",
            cf(t.ax), cf(t.az), cf(t.ox), cf(t.oz), cf(t.width), t.gate
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.interiors = {{").unwrap();
    for h in &l.interiors {
        writeln!(
            src,
            "        {{{},{},{},{},{{{},{}}},{},{},{},{},{},{{{}}},{},{{{}}},{},{{{}}}}},",
            h.first,
            h.doors,
            h.job,
            h.jobs,
            cf(h.cx),
            cf(h.cz),
            cf(h.w),
            cf(h.d),
            cf(h.s),
            cf(h.c),
            cf(h.ceiling),
            h.slabs.iter().map(|r|format!("{{{{{},{}}},{},{}}}",cf(r[0]),cf(r[1]),cf(r[2]),cf(r[3]))).collect::<Vec<_>>().join(","),
            h.columns,
            h.finishes.iter().map(u8::to_string).collect::<Vec<_>>().join(","),
            cf(h.story),
            h.upper.iter().map(u8::to_string).collect::<Vec<_>>().join(",")
        )
        .unwrap();
    }
    writeln!(src, "    }};").unwrap();

    writeln!(src, "    m.workplaces = {{{}}};", fmt_vec2_list(&l.workplaces)).unwrap();

    let emit_fixtures = |out: &mut String, name: &str, list: &[ExportFixture]| {
        writeln!(out, "    m.{} = {{", name).unwrap();
        for f in list {
            writeln!(
                out,
                "        {{{{{},{}}},{{{},{}}},{}}},",
                cf(f.px), cf(f.pz), cf(f.fx), cf(f.fz), cf(f.h)
            )
            .unwrap();
        }
        writeln!(out, "    }};").unwrap();
    };
    emit_fixtures(&mut src, "phones", &l.phones);
    emit_fixtures(&mut src, "mounts", &practicals::mounts(&l.phones,false));
    emit_fixtures(&mut src, "pilots", &practicals::mounts(&l.phones,true));
    emit_fixtures(&mut src, "breakers", &l.breakers);
    emit_fixtures(&mut src, "lifts", &l.lifts);
    emit_fixtures(&mut src, "receivers", &l.receivers);

    writeln!(src,"    m.panes = {{").unwrap();
    for p in &l.panes {
        writeln!(src,"        {{{{{},{}}},{{{},{}}},{},{},{}}},",
            cf(p.centre[0]),cf(p.centre[1]),cf(p.normal[0]),cf(p.normal[1]),cf(p.sill),cf(p.width),cf(p.height)).unwrap();
    }
    writeln!(src,"    }};").unwrap();
    writeln!(src, "    return m;").unwrap();
    writeln!(src, "}}").unwrap();
    writeln!(src, "#endif").unwrap();
    src
}

fn clamp_i16(v: f32) -> i16 {
    v.round().clamp(-32767.0, 32767.0) as i16
}

fn clamp_u8(v: f32) -> u8 {
    v.round().clamp(0.0, 255.0) as u8
}

fn clamp_i8(v: f32) -> i8 {
    v.round().clamp(-127.0, 127.0) as i8
}

/// Format float cleanly for C++ literals (always valid C++ float!)
fn cf(v: f32) -> String {
    let r = (v * 1000.0).round() / 1000.0;
    if !r.is_finite() {
        return "0.f".into();
    }
    if (r - r.round()).abs() < 1e-4 {
        format!("{}", r.round() as i32)
    } else {
        format!("{:.3}f", r)
    }
}

fn escape_cpp_str(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 2);
    out.push('"');
    for ch in s.chars() {
        match ch {
            '"' => out.push_str("\\\""),
            '\\' => out.push_str("\\\\"),
            '’' | '‘' => out.push('\''),
            '–' | '—' => out.push('-'),
            '·' => out.push('-'),
            c if c.is_ascii() => out.push(c),
            _ => out.push(' '),
        }
    }
    out.push('"');
    out
}

/// Subdivide any triangle with an edge longer than `max_edge` so every triangle fits comfortably
/// inside a single 32m×32m Dead Current localSpace=512 int16 batch with zero precision overflow!
fn subdivide_tri(t: Tri3, max_edge: f32, out: &mut Vec<Tri3>, remaining: u8) {
    let p = [t.v[0].pos, t.v[1].pos, t.v[2].pos];
    let d01 = ((p[1][0] - p[0][0]).powi(2) + (p[1][2] - p[0][2]).powi(2)).sqrt();
    let d12 = ((p[2][0] - p[1][0]).powi(2) + (p[2][2] - p[1][2]).powi(2)).sqrt();
    let d20 = ((p[0][0] - p[2][0]).powi(2) + (p[0][2] - p[2][2]).powi(2)).sqrt();
    let max_d = d01.max(d12).max(d20);
    if max_d <= max_edge || remaining == 0 {
        out.push(t);
        return;
    }
    let mid = |a: Vertex, b: Vertex| -> Vertex {
        Vertex {
            pos: [
                0.5 * (a.pos[0] + b.pos[0]),
                0.5 * (a.pos[1] + b.pos[1]),
                0.5 * (a.pos[2] + b.pos[2]),
            ],
            norm: [
                0.5 * (a.norm[0] + b.norm[0]),
                0.5 * (a.norm[1] + b.norm[1]),
                0.5 * (a.norm[2] + b.norm[2]),
            ],
            col: [
                0.5 * (a.col[0] + b.col[0]),
                0.5 * (a.col[1] + b.col[1]),
                0.5 * (a.col[2] + b.col[2]),
            ],
            mat: a.mat,
            layer: a.layer,
        }
    };
    if d01 >= d12 && d01 >= d20 {
        let m = mid(t.v[0], t.v[1]);
        subdivide_tri(Tri3 { v: [t.v[0], m, t.v[2]] }, max_edge, out, remaining - 1);
        subdivide_tri(Tri3 { v: [m, t.v[1], t.v[2]] }, max_edge, out, remaining - 1);
    } else if d12 >= d01 && d12 >= d20 {
        let m = mid(t.v[1], t.v[2]);
        subdivide_tri(Tri3 { v: [t.v[0], t.v[1], m] }, max_edge, out, remaining - 1);
        subdivide_tri(Tri3 { v: [t.v[0], m, t.v[2]] }, max_edge, out, remaining - 1);
    } else {
        let m = mid(t.v[2], t.v[0]);
        subdivide_tri(Tri3 { v: [t.v[0], t.v[1], m] }, max_edge, out, remaining - 1);
        subdivide_tri(Tri3 { v: [m, t.v[1], t.v[2]] }, max_edge, out, remaining - 1);
    }
}

/// Keep the clear part of a tabletop free for the search ray. A CRT,
/// printer, peg board or backrest only stops a round over its own footprint.
fn fitting(blocks:&mut Vec<CollBlock>,id:&str,origin:glam::Vec2,r:crate::footprint::Rect,
    angle:f32,scale:f32,y:f32,h:f32){
    let deck=crate::rooms::counter(id).map_or(h,|pad|(pad.y*scale).min(h));
    emit_hull(blocks,r.c.x,r.c.y,angle,r.half.x*1.94,r.half.y*1.94,deck,y,0);
    if h-deck<0.055{return}
    let mut raised=|x:f32,z:f32,w:f32,d:f32,top:f32|{
        let c=origin+(r.side*x+r.front*z)*scale;
        let height=top*scale-deck;
        if height>0.049{emit_hull(blocks,c.x,c.y,angle,w*scale,d*scale,height,y+deck,0);}
    };
    match id {
        "range"=>{
            // The gap between worktop and hood remains open. Trace the
            // splashback, cupboards and cooking hood at their real depths.
            raised(0.,-0.338,2.012,0.04,2.235);
            let top=origin-r.front*(0.123*scale);
            emit_hull(blocks,top.x,top.y,angle,2.018*scale,0.445*scale,0.741*scale,y+1.515*scale,0);
        }
        "type-86"=>raised(-0.443,-0.16,0.514,0.412,1.34),
        "copy-room"=>raised(-0.37,-0.03,0.655,0.412,1.077),
        "shortwave"=>raised(0.33,-0.09,0.877,0.473,1.291),
        "scope-bench"=>raised(-0.428,-0.128,0.666,0.419,1.19),
        "pigeonholes"=>raised(0.,-0.21,1.956,0.333,1.691),
        "teller"=>{raised(0.,-0.317,2.,0.115,1.19);raised(-0.517,-0.066,0.41,0.327,1.128);}
        "cash-wrap"=>raised(-0.49,-0.04,0.468,0.47,1.108),
        "valet"=>raised(-0.404,-0.216,0.34,0.12,1.735),
        "folding"=>raised(-0.47,0.,0.485,0.429,1.05),
        "coffee"=>raised(-0.262,-0.06,0.789,0.377,1.35),
        "chemist"=>raised(0.,-0.258,1.816,0.241,1.966),
        "tools"=>raised(0.,-0.381,1.816,0.059,1.709),
        "centrifuge"=>raised(-0.425,0.,0.479,0.451,1.095),
        "dispatch"=>raised(-0.56,0.,0.578,0.552,1.23),
        "diner-booth"=>for side in [-1.,1.]{raised(side*1.016,0.,0.18,1.22,1.052)},
        _=>{}
    }
}

// Tight passages retain the original axis-aligned clearance budget. On
// vehicles the tolerance is measured perpendicular to the bodywork.
enum SliceLimit {
    Axis(f32),
    Face(f32),
}

fn emit_hull(blocks: &mut Vec<CollBlock>, cx: f32, cz: f32, angle: f32, w: f32, d: f32, h: f32, y: f32, sheet: i32) {
    emit_slices(blocks,cx,cz,angle,w,d,h,y,sheet,SliceLimit::Axis(0.16))
}

fn emit_slices(blocks:&mut Vec<CollBlock>,cx:f32,cz:f32,angle:f32,w:f32,d:f32,h:f32,y:f32,sheet:i32,limit:SliceLimit) {
    let s = angle.sin().abs();
    let c = angle.cos().abs();
    if s * c < 0.00001 {
        let bw = c * w + s * d;
        let bd = s * w + c * d;
        blocks.push(CollBlock { x: cx, z: cz, w: bw, d: bd, h, y, sheet });
        return;
    }
    let cs = angle.cos();
    let sn = angle.sin();
    let swap = s * w + c * d > c * w + s * d;
    let corners: [[f32; 2]; 4] = [[-0.5, -0.5], [0.5, -0.5], [0.5, 0.5], [-0.5, 0.5]];
    let mut poly = [[0.0f32; 2]; 4];
    for (i, &[ix, iz]) in corners.iter().enumerate() {
        let lx = ix * w;
        let lz = iz * d;
        let wx = cx + lx * cs + lz * sn;
        let wz = cz - lx * sn + lz * cs;
        poly[i] = if swap { [wz, wx] } else { [wx, wz] };
    }
    let mut cuts = [poly[0][0], poly[1][0], poly[2][0], poly[3][0]];
    cuts.sort_by(|a, b| a.partial_cmp(b).unwrap_or(std::cmp::Ordering::Equal));
    let min_dim = w.min(d);
    let precision = match limit {
        SliceLimit::Axis(cap) => cap.min(if min_dim > 2.0 {0.16} else { (min_dim*0.18).clamp(0.044,0.09) }),
        SliceLimit::Face(cap) => cap,
    };
    for k in 1..4 {
        let l = cuts[k - 1];
        let r = cuts[k];
        if r - l < 0.0001 {
            continue;
        }
        let mid = 0.5 * (l + r);
        let mut edges: Vec<(f32, f32, f32)> = Vec::new();
        for i in 0..4 {
            let p0 = poly[i];
            let p1 = poly[(i + 1) % 4];
            if (p0[0] < mid) == (p1[0] < mid) {
                continue;
            }
            let slope = (p1[1] - p0[1]) / (p1[0] - p0[0]);
            edges.push((p0[0], p0[1], slope));
        }
        if edges.len() < 2 {
            continue;
        }
        let e0 = edges[0];
        let e1 = edges[1];
        let max_slope = e0.2.abs().max(e1.2.abs());
        // A near-vertical edge can travel metres along one axis while
        // advancing only millimetres across the panel. Project the span
        // onto its unit normal to avoid hundreds of overlapping slivers.
        let rate = match limit {
            SliceLimit::Axis(_) => max_slope,
            SliceLimit::Face(_) => max_slope / max_slope.hypot(1.),
        };
        let count = (((r - l) * rate / precision).ceil() as usize).clamp(1, 256);
        let step = (r - l) / count as f32;
        for i in 0..count {
            let a = l + (i as f32 + 0.5) * step;
            // Bound the whole slice at both ends. Centre-only sampling
            // leaves small triangular holes in cover along diagonal seams.
            let low=e0.1+(a-e0.0)*e0.2;
            let high=e1.1+(a-e1.0)*e1.2;
            let lo=(low-e0.2.abs()*step*0.5).min(high-e1.2.abs()*step*0.5);
            let hi=(low+e0.2.abs()*step*0.5).max(high+e1.2.abs()*step*0.5);
            let b=0.5*(lo+hi);
            let span=(hi-lo).max(0.008)+0.004;
            if swap {
                blocks.push(CollBlock { x: b, z: a, w: span, d: step + 0.008, h, y, sheet });
            } else {
                blocks.push(CollBlock { x: a, z: b, w: step + 0.008, d: span, h, y, sheet });
            }
        }
    }
}

fn emit_wall_segment(blocks: &mut Vec<CollBlock>, ax: f32, az: f32, bx: f32, bz: f32, thick: f32, h: f32, sheet: i32, bridges:&[crate::bridges::Member]) {
    let dx = bx - ax;
    let dz = bz - az;
    let len = dx.hypot(dz);
    if len < 0.25 {
        return;
    }
    let cx = 0.5 * (ax + bx);
    let cz = 0.5 * (az + bz);
    let angle = dx.atan2(dz);
    // A 5 cm overhang sealed the last visible gap on a skew footbridge.
    let close=bridges.iter().any(|q|{
        let r=(len+q.a.distance(q.b))*0.5+1.;
        ((q.a+q.b)*0.5).distance_squared(glam::vec2(cx,cz))<=r*r
    });
    emit_slices(blocks, cx, cz, angle, thick, len, h, 0.0, sheet, SliceLimit::Axis(if close{0.014}else{0.16}));
}

fn point_inside_building(b: &SolvedBuilding, wx: f32, wz: f32, pad: f32) -> bool {
    if wx < b.world_bounds.x0 - pad
        || wx > b.world_bounds.x1 + pad
        || wz < b.world_bounds.z0 - pad
        || wz > b.world_bounds.z1 + pad
    {
        return false;
    }
    let lp = world_to_local_xf(&b.xform, wx, wz);
    let gx = (lp[0] / CELL_SIZE).floor() as i32;
    let gz = (lp[1] / CELL_SIZE).floor() as i32;
    for dx in -1..=1 {
        for dz in -1..=1 {
            let key = format!("{},{}", gx + dx, gz + dz);
            if b.cell_keys.contains(&key) {
                let cx = (gx + dx) as f32 * CELL_SIZE + CELL_SIZE * 0.5;
                let cz = (gz + dz) as f32 * CELL_SIZE + CELL_SIZE * 0.5;
                if (lp[0] - cx).abs() <= CELL_SIZE * 0.5 + pad && (lp[1] - cz).abs() <= CELL_SIZE * 0.5 + pad {
                    return true;
                }
            }
        }
    }
    false
}

// The lighting field is independent of the square clearance tests used by
// placement and collision. Euclidean distance rounds the falloff at corners,
// including on rotated or L-shaped premises.
fn wall_distance_sq(b: &SolvedBuilding, wx: f32, wz: f32) -> f32 {
    let p = world_to_local_xf(&b.xform, wx, wz);
    let half = CELL_SIZE * 0.5;
    let mut nearest = f32::INFINITY;
    for cell in &b.cells {
        let dx = ((p[0] - (cell.gx as f32 * CELL_SIZE + half)).abs() - half).max(0.);
        let dz = ((p[1] - (cell.gz as f32 * CELL_SIZE + half)).abs() - half).max(0.);
        nearest = nearest.min(dx * dx + dz * dz);
        if nearest == 0. {
            break;
        }
    }
    nearest
}

fn wall_light(distance_sq: f32) -> u8 {
    let shade = (1. - distance_sq.sqrt() / 1.94).max(0.);
    clamp_u8(255. - 99. * shade * shade)
}

#[test]
fn building_shade_falls_off_without_a_dark_apron() {
    let levels = [0., 0.25, 0.5, 1., 1.4, 1.8, 2.].map(|d| wall_light(d * d));
    assert!(levels.windows(2).all(|v| v[0] < v[1]));
    assert!(levels[4] > 240);
    assert_eq!(levels[6], 255);
    assert_eq!(wall_light(20.), 255);
}

/// Export our Studio Kestrel II directly into Dead Current's native binary mesh (`kestrel2.bin`)
/// and C++ layout/heightfield/gameplay definition (`kestrel2_layout.inc`)!
pub fn export_kestrel2_for_game(root: &Path, out_dir: &Path) -> Result<(), String> {
    let t0 = Instant::now();
    std::fs::create_dir_all(out_dir).map_err(|e| format!("mkdir {}: {}", out_dir.display(), e))?;

    let assets = AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))
        .map_err(|e| format!("load asset-pack.bin: {}", e))?;
    let map_path = root.join("tools/studio-rs/assets/maps/kestrel.json");
    let txt = std::fs::read_to_string(&map_path).map_err(|e| format!("read kestrel.json: {}", e))?;
    let scene: Scene = serde_json::from_str(&txt).map_err(|e| format!("parse kestrel.json: {}", e))?;
    export_scene(out_dir,&assets,&scene,"kestrel2",None,t0,None)
}

pub fn export_raids(root:&Path,out_dir:&Path,option:&str,underlay:bool)->Result<(),String>{
    std::fs::create_dir_all(out_dir).map_err(|e|e.to_string())?;
    let assets=AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))?;
    for (i,(name,_)) in crate::raids::ROTATION.into_iter().enumerate(){
        let export=match name {
            "highcross"=>"--export-highcross",
            "blackpine"=>"--export-blackpine",
            _=>"--export-raids",
        };
        if export!=option {continue}
        let t0=Instant::now();
        let scene=crate::raids::make(name);
        if matches!(name,"highcross"|"blackpine") {
            let book=if name=="blackpine" {crate::blackpine::directory()} else {crate::highcross::directory()};
            std::fs::write(out_dir.join(format!("{name}-directory.tsv")),book)
                .map_err(|err|err.to_string())?;
        }
        let ground=if matches!(name,"highcross"|"blackpine") && !underlay {
            Some(plots::load(root,name)?)
        } else { None };
        export_scene(out_dir,&assets,&scene,["switchyard","breakwater","meridian","highcross","blackpine"][i],Some(i),t0,ground.as_ref())?;
    }
    Ok(())
}

fn export_scene(out_dir:&Path,assets:&AssetLibrary,scene:&Scene,stem:&str,index:Option<usize>,t0:Instant,plots:Option<&plots::Plots>)->Result<(),String>{
    let solved = solve_scene(scene);
    let mut stream = MeshStream::with_capacity(340_000);
    if index.is_some() {
        stream.survey = Some(Box::default());
    }
    let stream = mesh_builder::compose_scene(scene, &solved, assets, stream);
    let mut verts = stream.verts;

    // -------------------------------------------------------------------------
    // 1. BUILD HEIGHTFIELD + COLLISION + ROOMS + DOORS + LOOT + AI
    // -------------------------------------------------------------------------
    let mut layout = build_layout(&scene, &solved, plots);

    // Append matching 3D concrete Service Lift Bay directly into the exported static mesh!
    append_service_lift_mesh(&mut verts, &layout);
    practicals::install(scene, &solved, &mut verts, &mut layout);

    // -------------------------------------------------------------------------
    // 2. EXPORT BINARY MESH + 12 DEAD-DROP HATCH LIDS + 2048x2048 SURFACE MAP -> kestrel2.bin
    // -------------------------------------------------------------------------
    let mesh_path = out_dir.join(format!("{stem}.bin"));
    let shared = stream.survey.map(|s| instances::Pack::new(&s, &verts, assets, &solved));
    let (batch_count, tri_count, lid_ranges) =
        write_native_bin_mesh(&mesh_path, &verts, &solved, &mut layout, shared, plots)?;

    // Patch exact `(first, vertices)` mesh hatch ranges into `layout.sites`!
    for (idx, &(first, count)) in lid_ranges.iter().enumerate() {
        if let Some(&si) = layout.dead_drop_site_indices.get(idx) {
            layout.sites[si].first = first as i32;
            layout.sites[si].vertices = count as i32;
        }
    }

    let inc_path = out_dir.join(format!("{stem}_layout.inc"));
    let mut inc_src = format_layout_inc(&layout);
    if let Some(i)=index {
        inc_src=inc_src.replace("makeK2()",["makeK()","makeS()","makeK2()","makeH()","makeP()"][i]);
        write_atlas(out_dir,scene,&solved,&layout,i,plots)?;
        std::fs::write(out_dir.join(format!("{stem}.checks")),crate::cover::checks(scene,&solved))
            .map_err(|e|e.to_string())?;
    }
    std::fs::write(&inc_path, &inc_src).map_err(|e| format!("write {}: {}", inc_path.display(), e))?;

    // Also emit binary `kestrel2.layout.bin` right alongside for instant runtime loading!
    let bin_layout_path = out_dir.join(format!("{stem}.layout.bin"));
    let layout_bytes = serialize_layout_bin(&layout);
    std::fs::write(&bin_layout_path, &layout_bytes)
        .map_err(|e| format!("write {}: {}", bin_layout_path.display(), e))?;

    let stats = format!(
        "blocks={} trunks={} bushes={} rooms={} doors={} interiors={} lamps={} sites={} paths={} routes={} views={} lids={}",
        layout.blocks.len(),
        layout.trunks.len(),
        layout.bushes.len(),
        layout.rooms.len(),
        layout.doors.len(),
        layout.interiors.len(),
        layout.lamps.len(),
        layout.sites.len(),
        layout.path_segments.len(),
        layout.routes.len(),
        layout.views.len(),
        layout.dead_drop_coords.len()
    );

    println!(
        "Exported {stem} for Dead Current in {:.1} ms:\n  Mesh: {} ({} batches, {} tris)\n  Layout: {} ({})",
        t0.elapsed().as_secs_f32() * 1000.0,
        mesh_path.display(),
        batch_count,
        tri_count,
        inc_path.display(),
        stats
    );
    Ok(())
}

fn push_axis_box(
    verts: &mut Vec<Vertex>,
    cx: f32,
    cy: f32,
    cz: f32,
    sx: f32,
    sy: f32,
    sz: f32,
    col: [f32; 3],
    mat: f32,
) {
    let hx = sx * 0.5;
    let hy = sy * 0.5;
    let hz = sz * 0.5;
    let x0 = cx - hx;
    let x1 = cx + hx;
    let y0 = cy - hy;
    let y1 = cy + hy;
    let z0 = cz - hz;
    let z1 = cz + hz;
    let faces: [([[f32; 3]; 4], [f32; 3]); 6] = [
        ([[x0, y1, z0], [x0, y1, z1], [x1, y1, z1], [x1, y1, z0]], [0.0, 1.0, 0.0]),
        ([[x0, y0, z1], [x0, y0, z0], [x1, y0, z0], [x1, y0, z1]], [0.0, -1.0, 0.0]),
        ([[x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1]], [0.0, 0.0, 1.0]),
        ([[x1, y0, z0], [x0, y0, z0], [x0, y1, z0], [x1, y1, z0]], [0.0, 0.0, -1.0]),
        ([[x1, y0, z1], [x1, y0, z0], [x1, y1, z0], [x1, y1, z1]], [1.0, 0.0, 0.0]),
        ([[x0, y0, z0], [x0, y0, z1], [x0, y1, z1], [x0, y1, z0]], [-1.0, 0.0, 0.0]),
    ];
    for (p, n) in faces {
        for &i in &[0usize, 1, 2, 0, 2, 3] {
            verts.push(Vertex { pos: p[i], norm: n, col, mat, layer: 1.0 });
        }
    }
}

// Aiming down from an upper floor must hit the exact roof and lintel
// visible above the moving slats. Use the same five boxes for both exports.
// Coordinates are relative to the bottom of WorldState::shutter().
fn lift_shell([x,z]: [f32;2])->[CollBlock;5] {
    [
        CollBlock {x,z:z-1.50,w:3.08,d:0.28,h:3.20,y:0.,sheet:0},
        CollBlock {x:x-1.40,z,w:0.28,d:3.04,h:3.20,y:0.,sheet:0},
        CollBlock {x:x+1.40,z,w:0.28,d:3.04,h:3.20,y:0.,sheet:0},
        CollBlock {x,z,w:3.24,d:3.24,h:0.30,y:3.20,sheet:0},
        CollBlock {x,z:z+1.44,w:2.52,d:0.22,h:0.29,y:2.91,sheet:0},
    ]
}

fn lift_datum(anchor:[f32;2],heights:&[i16])->f32{
    game_floor(heights,anchor[0],anchor[1]+1.437)
}

fn append_service_lift_mesh(verts:&mut Vec<Vertex>,layout:&ExportedLayout){
    let [x,z]=layout.lift_anchor;
    let base=lift_datum([x,z],&layout.heights);
    for (i,b) in lift_shell([x,z]).into_iter().enumerate() {
        let (color,mat)=match i{
            3=>([0.28,0.30,0.31],55.),
            4=>([0.76,0.58,0.18],58.),
            _=>([0.42,0.44,0.43],55.),
        };
        push_axis_box(verts,b.x,base+b.y+b.h*0.5,b.z,b.w,b.h,b.d,color,mat);
    }
    // Thin tread plate over the walkable ground, just shy of the guides.
    push_axis_box(verts,x,base-0.006,z,2.51,0.08,2.82,[0.25,0.27,0.28],58.);
}

// The first 3.875 m under a lintel and 7.875 m along either side
// cover the entire ink falloff. Reuse the upper bits for the local
// ground datum. Y bit 7 distinguishes this from the original map format.
// Keep the sixteen-byte vertex and the checker/editor wall material IDs.
fn wall_bytes(dist:[f32;3],grade:f32)->[u8;3]{
    let q=((grade+6.)*4.).round().clamp(0.,63.) as u8;
    let [left,top,right]=dist.map(|x|(x*8.).round().clamp(0.,63.) as u8);
    [left | (q&3)<<6, top.min(31) | 128 | ((q>>2)&3)<<5, right | (q>>4)<<6]
}

#[test]
fn wall_ink_encodes_the_local_grade(){
    for i in 0..64{
        let y=i as f32*0.25-6.;
        let [a,b,c]=wall_bytes([2.5,1.125,20.],y);
        assert_eq!([a&63,b&31,c&63],[20,9,63]);
        assert_eq!(b & 128,128);
        let q=(a>>6)+((b>>5)&3)*4+(c>>6)*16;
        assert_eq!(q,i);
    }
}

// The road builder also uses 13 and 54 on the returns. Only the upward
// faces are footway. Keep the surface survey and the renderer in agreement.
fn street_material(v: Vertex) -> u8 {
    match clamp_u8(v.mat) {
        13 | 54 if v.layer == 0. && v.norm[1] > 0.86 => 90,
        other => other,
    }
}

fn write_native_bin_mesh(
    path: &Path,
    verts: &[Vertex],
    solved: &SolvedScene,
    layout: &mut ExportedLayout,
    mut shared: Option<instances::Pack>,
    plots: Option<&plots::Plots>,
) -> Result<(usize, usize, Vec<(usize, usize)>), String> {
    // 1A. Subdivide large triangles and bucket into 32m x 32m spatial cells (level 0 play, level 3 distant vista)
    let mut sub_tris: Vec<Tri3> = Vec::with_capacity(verts.len() / 3 + 4096);
    // The cells overlap from 32 to 64 m. Leave eight metres below the
    // nominal 48 m break for inclined beams and the stack ladder returns.
    let upper_cell = |v: &[Vertex]| (solved.highcross || solved.blackpine)
        && v[0].layer == crate::vista_builder::DISTANT && v.iter().all(|p| p.pos[1] >= 40.);
    // A viaduct can span the new map. Give such faces enough longest-edge
    // splits to fit one local cell. Retain the published packs' original cuts.
    let splits = if solved.highcross || solved.blackpine { 16 } else { 5 };
    let solids=(solved.highcross || solved.blackpine).then(||buried::Interior::new(verts));
    for (index, tri) in verts.chunks_exact(3).enumerate() {
        if shared.as_ref().is_some_and(|pack|pack.replaced[index]) {
            continue;
        }
        if tri[0].mat == crate::mesh_builder::WIRE_SIDE {
            continue;
        }
        // Filter out editor-only raid marker cones (layer == 3.0)
        if tri[0].layer > 2.5 && tri[0].layer != crate::vista_builder::DISTANT {
            continue;
        }
        // Large districts have a second vertical cell. Preserve the original
        // skyline clipping and batch order of the three older districts.
        let upper = upper_cell(tri);
        let mut ok = true;
        for v in tri {
            if !v.pos[0].is_finite()
                || !v.pos[1].is_finite()
                || !v.pos[2].is_finite()
                || v.pos[0].abs() > 495.0
                || v.pos[2].abs() > 495.0
                || v.pos[1] < -14.0
                || v.pos[1] > if upper { 153. } else { 58. }
            {
                ok = false;
                break;
            }
        }
        if !ok {
            if solved.highcross || solved.blackpine {
                return Err(format!("District triangle outside its mesh cell at {:?}", [tri[0].pos,tri[1].pos,tri[2].pos]));
            }
            continue;
        }
        if solids.as_ref().is_some_and(|boxes|boxes.hides(tri)) {
            continue;
        }
        subdivide_tri(Tri3 { v: [tri[0], tri[1], tri[2]] }, 24.0, &mut sub_tris, splits);
    }

    if let Some(plots)=plots { plots.set_out(&mut sub_tris)?; }
    // Only the finished raids have the final pavement, soil and thresholds.
    let mut planting = (plots.is_some() && shared.is_some())
        .then(|| undergrowth::Survey::new(solved.blackpine));
    if let (Some(survey),Some(pack)) = (planting.as_mut(),shared.as_ref()) {
        survey.street_trees(&mut sub_tris, layout, pack);
    }
    let mut buckets: BTreeMap<(i32, i32, i32), Vec<Tri3>> = BTreeMap::new();
    for t in sub_tris {
        let cx = (t.v[0].pos[0] + t.v[1].pos[0] + t.v[2].pos[0]) / 3.0;
        let cz = (t.v[0].pos[2] + t.v[1].pos[2] + t.v[2].pos[2]) / 3.0;
        // Only unreachable scenery gets extended draw distance. In a
        // long district the last two streets can be well past z = 135 m.
        let level = if t.v[0].layer != crate::vista_builder::DISTANT {
            0
        } else if upper_cell(&t.v) {
            5
        } else {
            3
        };
        let cell_sz = if level != 0 { 48.0 } else { 32.0 };
        let gx = (cx / cell_sz).floor() as i32;
        let gz = (cz / cell_sz).floor() as i32;
        buckets.entry((level, gx, gz)).or_default().push(t);
    }

    let total_tri_est: usize = buckets.values().map(|v| v.len()).sum();
    let mut vbuf: Vec<u8> = Vec::with_capacity((total_tri_est * 3 + 3) * 16);

    let push_v16 = |buf: &mut Vec<u8>, p: [i16; 3], rgb: [u8; 3], n: [i8; 3], mat: u8, rest: [u8; 3]| {
        buf.extend_from_slice(&p[0].to_le_bytes());
        buf.extend_from_slice(&p[1].to_le_bytes());
        buf.extend_from_slice(&p[2].to_le_bytes());
        buf.extend_from_slice(&rgb);
        buf.push(n[0] as u8);
        buf.push(n[1] as u8);
        buf.push(n[2] as u8);
        buf.push(mat);
        buf.extend_from_slice(&rest);
    };

    // Vertex 0..3: Sky clip-space triangle
    let sky_pts = [[-1.0f32, -1.0f32], [3.0, -1.0], [-1.0, 3.0]];
    for &[sx, sy] in &sky_pts {
        push_v16(
            &mut vbuf,
            [clamp_i16(sx * SPACE), clamp_i16(sy * SPACE), 0],
            [14, 15, 26],
            [0, 127, 0],
            0,
            [0, 0, 0],
        );
    }

    let mut cursor: usize = 3;
    let mut batches: Vec<[f32; 6]> = Vec::with_capacity(buckets.len());

    for ((level, _, _), tris) in buckets {
        if tris.is_empty() {
            continue;
        }
        let mut x0 = f32::INFINITY;
        let mut z0 = f32::INFINITY;
        let mut x1 = f32::NEG_INFINITY;
        let mut z1 = f32::NEG_INFINITY;
        for t in &tris {
            for v in &t.v {
                x0 = x0.min(v.pos[0]);
                z0 = z0.min(v.pos[2]);
                x1 = x1.max(v.pos[0]);
                z1 = z1.max(v.pos[2]);
            }
        }
        let bx = (0.5 * (x0 + x1) * SPACE).round() / SPACE;
        let bz = (0.5 * (z0 + z1) * SPACE).round() / SPACE;
        // Safety guard: ensure all vertices fit inside localSpace = 512 int16!
        let max_dx = (x1 - bx).abs().max((x0 - bx).abs());
        let max_dz = (z1 - bz).abs().max((z0 - bz).abs());
        if max_dx > 63.0 || max_dz > 63.0 {
            return Err(format!("Oversize district cell at {bx},{bz}, layer {level} ({max_dx} by {max_dz} metres from centre)"));
        }

        let first = cursor;
        let folds = if level != 0 { Vec::new() } else { surface_edges::creases(&tris) };
        for (id, t) in tris.iter().enumerate() {
            let ny = t.v[0].norm[1];
            // Native 81 is a particle streak. Preserve the slab sides and
            // undersides, including their original wall edge coordinates.
            let mat = match street_material(t.v[0]) {
                3 if t.v[0].mat == crate::mesh_builder::WIRE_FACE => 92,
                81 => 84,
                85 if ny < 0.97 => 55,
                86 if ny < 0.97 => 13,
                other => other,
            };
            // Two static materials identify silhouettes and their lit
            // windows to the native and WebGL atmospheric pass.
            let mat = if level == 0 || mat == 6 || mat==151 || (120..=127).contains(&mat) { mat }
                else if matches!(mat,74|89) { 88 } else { 87 };
            // Compute wallInk edge-distance UV bytes for vertical wall materials and windows
            let is_wall_skin = matches!(mat,12 | 54..=59 | 89) && ny.abs() < 0.2;
            let wall_rest: [[u8; 3]; 3] = if mat == 92 {
                surface_edges::wire(t)
            } else if level == 0 && surface_edges::solid(mat) {
                let [x,_,z]=t.v[0].pos;
                let grade=clamp_u8((solved.terrain.macro_height(x,z)+6.)*8.);
                let finish=crate::mesh_builder::finishes::packed(t.v[0].mat);
                [[128 | folds[id],grade,finish];3]
            } else if mat == 77 {
                let seed=((t.v[0].mat - 77.) * 1024.).round() as u8;
                [[seed, 0, 0]; 3]
            } else if mat==151 {
                // A wrap runs straight across two sides of the same concrete
                // casting. Preserve its shared U at the arris through packing.
                t.v.map(crate::highcross::enamel::stencil_uv)
            } else if mat==148{
                // The two notches move with the branch between the collar
                // and tip. Both faces of each lobe share a wind weight.
                let uv=[[127,0,0],[0,142,0],[127,255,0],[255,142,0],[127,127,0],[77,149,0],[181,152,0]];
                t.v.map(|v|uv[((v.mat-148.)*128.).round() as usize])
            } else if matches!(mat,129|149) {
                // Four address plates share a square. The GPU
                // receives plain wall ink with the subrectangle already set.
                t.v.map(|v|{
                    let code=((v.mat-mat as f32)*1024.).round() as u16;
                    let place=(code>>2) as u8;
                    let row=place%4;
                    [((code&1)*255)as u8, 192-row*64+(((code>>1)&1)*63) as u8, (if mat==149 {crate::highcross::SHEETS+28} else {56}) + place/4]
                })
            } else if matches!(mat,73|109|111|112) {
                // Ink, sheet, corner. Keep the payload below the rounding
                // boundary for material IDs, even above sheet 127.
                let scale=if matches!(mat,111|112) { crate::highcross::PRINT_SCALE } else { 1024. };
                t.v.map(|v|{
                    let code=((v.mat-mat as f32)*scale).round() as u16;
                    [((code&1)*255) as u8,(((code>>1)&1)*255) as u8,(code>>2) as u8]
                })
            } else if is_wall_skin {
                let n = t.v[0].norm;
                let edges = [
                    t.v[0].pos[0] * n[2] - t.v[0].pos[2] * n[0],
                    t.v[1].pos[0] * n[2] - t.v[1].pos[2] * n[0],
                    t.v[2].pos[0] * n[2] - t.v[2].pos[2] * n[0],
                ];
                let emin = edges[0].min(edges[1]).min(edges[2]);
                let emax = edges[0].max(edges[1]).max(edges[2]);
                let hmax = t.v[0].pos[1].max(t.v[1].pos[1]).max(t.v[2].pos[1]);
                let mut r = [[0u8; 3]; 3];
                for k in 0..3 {
                    let [x,y,z]=t.v[k].pos;
                    r[k] = wall_bytes([edges[k]-emin, hmax-y, emax-edges[k]],
                        solved.terrain.macro_height(x,z));
                }
                r
            } else {
                [[0u8; 3]; 3]
            };

            for k in 0..3 {
                let v = t.v[k];
                // A shared road corner can be in cells on opposite sides of
                // the point. Resolve half-grid ties in world space, before
                // subtracting the integral cell offset. Otherwise a cap and
                // its adjoining riser can disagree by one grid unit.
                let coordinate = |p:f32, origin:f32| {
                    if (solved.highcross || solved.blackpine) && v.layer==0. {
                        clamp_i16((p*LOCAL_SPACE).round()-origin*LOCAL_SPACE)
                    } else {
                        clamp_i16((p-origin)*LOCAL_SPACE)
                    }
                };
                let px = coordinate(v.pos[0], bx);
                let origin_y=if level==5 { 96. } else { 0. };
                let py = clamp_i16((v.pos[1]-origin_y)*LOCAL_SPACE);
                let pz = coordinate(v.pos[2], bz);
                let nl = (v.norm[0].powi(2) + v.norm[1].powi(2) + v.norm[2].powi(2))
                    .sqrt()
                    .max(1e-5);
                let rgb = [
                    clamp_u8(v.col[0] * 255.0),
                    clamp_u8(v.col[1] * 255.0),
                    clamp_u8(v.col[2] * 255.0),
                ];
                let nrm = [
                    clamp_i8(v.norm[0] / nl * 127.0),
                    clamp_i8(v.norm[1] / nl * 127.0),
                    clamp_i8(v.norm[2] / nl * 127.0),
                ];
                let (nrm,detail)=if plots::paving(mat) { plots::course(v.norm) } else { (nrm,wall_rest[k]) };
                push_v16(&mut vbuf, [px, py, pz], rgb, nrm, if matches!(mat,129|149){111}else if mat==151 && level!=0 {152}else{mat}, detail);
                cursor += 1;
            }
            if level == 0 {
                if let Some(survey) = planting.as_mut() {
                    survey.observe(t, [bx, bz], &vbuf[vbuf.len() - 48..], layout);
                }
            }
        }
        let count = cursor - first;
        if count > 0 {
            let rad = (x1 - x0).hypot(z1 - z0) * 0.5 + 0.5;
            batches.push([first as f32, count as f32, bx, bz, rad, level as f32]);
        }
    }

    if let (Some(survey), Some(pack)) = (planting, shared.as_mut()) {
        survey.plant(layout, pack)?;
    }
    let dead_drop_coords = &layout.dead_drop_coords;

    // Append dedicated 36-vertex weathered cast-iron ground hatch lids for every Dead Drop!
    let mut lid_ranges: Vec<(usize, usize)> = Vec::with_capacity(dead_drop_coords.len());
    for &[dx, dy, dz] in dead_drop_coords {
        let mut lid_verts: Vec<Vertex> = Vec::with_capacity(36);
        push_axis_box(&mut lid_verts, dx, dy + 0.045, dz, 0.72, 0.09, 0.72, [0.32, 0.30, 0.28], 58.0);
        let first = cursor;
        let bx = (dx * SPACE).round() / SPACE;
        let bz = (dz * SPACE).round() / SPACE;
        for v in &lid_verts {
            let px = clamp_i16((v.pos[0] - bx) * LOCAL_SPACE);
            let py = clamp_i16(v.pos[1] * LOCAL_SPACE);
            let pz = clamp_i16((v.pos[2] - bz) * LOCAL_SPACE);
            let nl = (v.norm[0] * v.norm[0] + v.norm[1] * v.norm[1] + v.norm[2] * v.norm[2])
                .sqrt()
                .max(1e-5);
            let rgb = [
                clamp_u8(v.col[0] * 255.0),
                clamp_u8(v.col[1] * 255.0),
                clamp_u8(v.col[2] * 255.0),
            ];
            let nrm = [
                clamp_i8(v.norm[0] / nl * 127.0),
                clamp_i8(v.norm[1] / nl * 127.0),
                clamp_i8(v.norm[2] / nl * 127.0),
            ];
            push_v16(&mut vbuf, [px, py, pz], rgb, nrm, 58, [0, 0, 0]);
            cursor += 1;
        }
        let count = cursor - first;
        batches.push([first as f32, count as f32, bx, bz, 0.65, 0.0]);
        lid_ranges.push((first, count));
    }

    if cursor >= 1 << 24 {
        return Err(format!("District draw offsets exceed 24-bit precision at {cursor} vertices"));
    }
    if batches.len() > 4096 {
        return Err(format!("Too many batches: {} > 4096", batches.len()));
    }

    // 1B. Rasterize 2048x2048x4 RGBA Ground Surface / Contact AO Map (`shade` texture)
    //     UV in scene.frag: `P.xz / 1024.0 + 0.5` -> texel_x = (x + 512) * 2, texel_z = (z + 512) * 2
    //     R = ambient occlusion (255 lit, 135 dark contact shadow), G = tarmac, B = dirt, A = concrete slab
    let mut surface = vec![0u8; SURFACE_SIDE * SURFACE_SIDE * 4];
    for px in surface.chunks_exact_mut(4) {
        px[0] = 255;
    }

    let paint_strip = |surf: &mut [u8], ax: f32, az: f32, bx: f32, bz: f32, r: f32, chan: usize| {
        let u0 = (((ax.min(bx) - r - 1.0) + 512.0) * 2.0).floor().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let u1 = (((ax.max(bx) + r + 1.0) + 512.0) * 2.0).ceil().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let v0 = (((az.min(bz) - r - 1.0) + 512.0) * 2.0).floor().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let v1 = (((az.max(bz) + r + 1.0) + 512.0) * 2.0).ceil().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        for vz in v0..=v1 {
            let wz = (vz as f32 + 0.5) * 0.5 - 512.0;
            for ux in u0..=u1 {
                let wx = (ux as f32 + 0.5) * 0.5 - 512.0;
                let d = pt_seg_dist(wx, wz, ax, az, bx, bz);
                let w = ((r + 0.28 - d) / 0.55).clamp(0.0, 1.0);
                if w > 0.0 {
                    let idx = (vz * SURFACE_SIDE + ux) * 4 + chan;
                    surf[idx] = surf[idx].max((w * 255.0).round() as u8);
                }
            }
        }
    };

    // Paint tarmac roads (G=255) & junctions (G=255)
    for r in &solved.road_network.roads {
        if r.is_pavement_band || r.pts.len() < 2 {
            continue;
        }
        let chan = if r.is_tarmac { 1 } else { 2 };
        for i in 1..r.pts.len() {
            paint_strip(&mut surface, r.pts[i - 1][0], r.pts[i - 1][1], r.pts[i][0], r.pts[i][1], r.half_w, chan);
        }
    }
    for jc in &solved.road_network.junctions {
        if jc.apron_pts.len() < 3 {
            continue;
        }
        let u0 = (((jc.x - jc.radius - 3.0) + 512.0) * 2.0).floor().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let u1 = (((jc.x + jc.radius + 3.0) + 512.0) * 2.0).ceil().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let v0 = (((jc.z - jc.radius - 3.0) + 512.0) * 2.0).floor().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let v1 = (((jc.z + jc.radius + 3.0) + 512.0) * 2.0).ceil().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        for vz in v0..=v1 {
            let wz = (vz as f32 + 0.5) * 0.5 - 512.0;
            for ux in u0..=u1 {
                let wx = (ux as f32 + 0.5) * 0.5 - 512.0;
                if point_in_poly(wx, wz, &jc.apron_pts) {
                    surface[(vz * SURFACE_SIDE + ux) * 4 + 1] = 255;
                }
            }
        }
    }
    // Paint paved concrete carparks & industrial yards (A=255)
    for cz in &solved.road_network.closed_zones {
        if cz.gt.water || cz.gt.id == "garden" || cz.gt.id == "park" || cz.pts.len() < 3 {
            continue;
        }
        let (mut x0, mut z0, mut x1, mut z1) = (f32::INFINITY, f32::INFINITY, f32::NEG_INFINITY, f32::NEG_INFINITY);
        for p in &cz.pts {
            x0 = x0.min(p[0]);
            z0 = z0.min(p[1]);
            x1 = x1.max(p[0]);
            z1 = z1.max(p[1]);
        }
        let u0 = ((x0 + 512.0) * 2.0).floor().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let u1 = ((x1 + 512.0) * 2.0).ceil().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let v0 = ((z0 + 512.0) * 2.0).floor().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let v1 = ((z1 + 512.0) * 2.0).ceil().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        for vz in v0..=v1 {
            let wz = (vz as f32 + 0.5) * 0.5 - 512.0;
            for ux in u0..=u1 {
                let wx = (ux as f32 + 0.5) * 0.5 - 512.0;
                if point_in_poly(wx, wz, &cz.pts) {
                    surface[(vz * SURFACE_SIDE + ux) * 4 + 3] = 255;
                }
            }
        }
    }
    // Paint contact occlusion into the existing R channel. Preserve the
    // separate indoor floor treatment and the road / path / slab masks.
    for b in &solved.buildings {
        if b.structure.is_some() {
            continue;
        }
        let u0 = (((b.world_bounds.x0 - 2.2) + 512.0) * 2.0).floor().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let u1 = (((b.world_bounds.x1 + 2.2) + 512.0) * 2.0).ceil().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let v0 = (((b.world_bounds.z0 - 2.2) + 512.0) * 2.0).floor().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        let v1 = (((b.world_bounds.z1 + 2.2) + 512.0) * 2.0).ceil().clamp(0.0, (SURFACE_SIDE - 1) as f32) as usize;
        for vz in v0..=v1 {
            let wz = (vz as f32 + 0.5) * 0.5 - 512.0;
            for ux in u0..=u1 {
                let wx = (ux as f32 + 0.5) * 0.5 - 512.0;
                let idx = (vz * SURFACE_SIDE + ux) * 4;
                let distance_sq = wall_distance_sq(b, wx, wz);
                if distance_sq == 0. {
                    // Clean lit indoor floor (keep AO moderate so interiors read clearly!)
                    surface[idx] = surface[idx].min(210);
                    surface[idx + 1] = 0;
                    surface[idx + 2] = 0;
                } else {
                    surface[idx] = surface[idx].min(wall_light(distance_sq));
                }
            }
        }
    }

    // 1C. Write binary payload: [num_batches: f32, total_verts: f32, batches[...], vertices[...], surface[...]]
    let mut out: Vec<u8> = Vec::with_capacity(8 + batches.len() * 24 + vbuf.len() + surface.len());
    out.extend_from_slice(&(batches.len() as f32).to_le_bytes());
    out.extend_from_slice(&(cursor as f32).to_le_bytes());
    for b in &batches {
        for &f in b {
            out.extend_from_slice(&f.to_le_bytes());
        }
    }
    // The sky's three unused material bytes mark stock meshes with a tail.
    // Live Studio and previous single-member packs retain their exact layout.
    if shared.is_some() { vbuf[13..16].copy_from_slice(b"DCI"); }
    out.extend_from_slice(&vbuf);
    out.extend_from_slice(&surface);
    if let Some(pack) = shared { pack.write(&mut out); }
    std::fs::write(path, &out).map_err(|e| format!("write {}: {}", path.display(), e))?;
    Ok((batches.len(), cursor / 3, lid_ranges))
}

fn build_exported_layout(scene: &Scene, solved: &SolvedScene) -> ExportedLayout {
    build_layout(scene,solved,None)
}

fn build_layout(scene: &Scene, solved: &SolvedScene, plots:Option<&plots::Plots>) -> ExportedLayout {
    let terrain = &solved.terrain;
    let net = &solved.road_network;
    let urban = &solved.urban;

    // -------------------------------------------------------------------------
    let scenery=crate::mesh_builder::scenery_solids(solved);
    // A. Build 513x513 2m Heightfield matching exact indoor floors + smooth bridges!
    // -------------------------------------------------------------------------
    let mut heights = vec![0i16; HEIGHT_SIDE * HEIGHT_SIDE];
    for j in 0..HEIGHT_SIDE {
        let wz = -512.0 + j as f32 * 2.0;
        for i in 0..HEIGHT_SIDE {
            let wx = -512.0 + i as f32 * 2.0;
            let mut h = terrain.height(wx, wz);

            // 1. Check if inside an enterable building -> dead-flat interior floor datum
            let mut on_bldg = false;
            for b in &solved.buildings {
                if b.structure.is_some() {
                    continue;
                }
                if point_inside_building(b, wx, wz, 0.35) {
                    h = b.base_y + crate::footprint::FLOOR;
                    on_bldg = true;
                    break;
                }
            }
            // 2. Otherwise check if on a road, sidewalk, or canal bridge -> exact smooth `road_height`!
            if !on_bldg {
                let mut on_road = false;
                let mut is_pave = false;
                for r in &net.roads {
                    let lim = r.half_w + r.sidewalk_w + 0.85;
                    for k in 1..r.pts.len() {
                        if pt_seg_dist(wx, wz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1]) <= lim {
                            on_road = true;
                            if r.is_pavement_band {
                                is_pave = true;
                            }
                            break;
                        }
                    }
                    if on_road {
                        break;
                    }
                }
                if !on_road {
                    for jc in &net.junctions {
                        if (wx - jc.x).hypot(wz - jc.z) <= jc.radius + 3.5 {
                            on_road = true;
                            break;
                        }
                    }
                }
                if on_road {
                    h = terrain.road_height(wx, wz) + if is_pave { 0.14 } else { 0.03 };
                } else {
                    h=terrain.surface(net,wx,wz);
                }
            }
            heights[j * HEIGHT_SIDE + i] = clamp_i16(h * 256.0);
        }
    }

    // -------------------------------------------------------------------------
    // B. Build Crisp Axis-Aligned / Hull-Decomposed Collision `blocks`, `trunks`, `bushes`, `cover`
    // -------------------------------------------------------------------------
    let mut blocks: Vec<CollBlock> = Vec::new();
    let mut trunks: Vec<CollBlock> = Vec::new();
    let mut bushes: Vec<CollBlock> = Vec::new();

    let on_any_road_lane = |wx: f32, wz: f32, pad: f32| -> bool {
        for r in &net.roads {
            for k in 1..r.pts.len() {
                if pt_seg_dist(wx, wz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1])
                    < r.half_w + pad
                {
                    return true;
                }
            }
        }
        false
    };

    // Burn slabs into the same 2 m grid as the walk, sound and LOS
    // queries. Sample a small skirt so interpolation at the waterline
    // stays on the quay. Roofed buildings and bridges retain their grade.
    for slab in scenery.iter().filter(|q|q.paving) {
        let [x,y,z]=slab.base;
        let [w,h,d]=slab.size;
        let (sn,cs)=slab.yaw.sin_cos();
        let radius=(w.hypot(d)*0.25+1.5).ceil() as i32;
        let cell=|p:f32|(p*0.5+256.).round() as i32;
        for j in (cell(z)-radius).max(0)..=(cell(z)+radius).min(512) {
            for i in (cell(x)-radius).max(0)..=(cell(x)+radius).min(512) {
                let (wx,wz)=(i as f32*2.-512.,j as f32*2.-512.);
                let (a,b)=(wx-x,wz-z);
                if (a*cs-b*sn).abs()>w*0.5+0.92 || (a*sn+b*cs).abs()>d*0.5+0.92 { continue }
                let old=&mut heights[j as usize*HEIGHT_SIDE+i as usize];
                let height=clamp_i16((y+h)*256.);
                if height<=*old||solved.buildings.iter().any(|b|point_inside_building(b,wx,wz,0.35)) {continue}
                *old=height;
            }
        }
    }

    let mut stairs=Vec::new();
    let mut stair_plans=std::collections::BTreeMap::new();
    let mut panes=Vec::new();
    let mut case_hulls=Vec::new();
    // B1. Building Exterior Walls & Interior Partitions (with crisp walkable doorways!)
    for b in &solved.buildings {
        if b.structure.is_some() {
            continue;
        }
        let building_start=blocks.len();
        let story_h = b.style.story_height;
        let cs = b.xform.angle.cos();
        let sn = b.xform.angle.sin();
        for (ei,e) in b.edges.iter().enumerate() {
            let h_tot = (e.floors.max(1) as f32 * story_h).min(18.0);
            let wp = local_to_world_xf(&b.xform, e.wx, e.wz);
            // Tangent along wall edge in local frame = (-dir.dz, dir.dx)
            let ltx = -e.dir.dz as f32;
            let ltz = e.dir.dx as f32;
            let wtx = ltx * cs + ltz * sn;
            let wtz = -ltx * sn + ltz * cs;
            // Wall center recessed 0.14m inside building
            let wnx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
            let wnz = -e.dir.dx as f32 * sn + e.dir.dz as f32 * cs;
            let cx = wp[0] - wnx * crate::footprint::SHELL * 0.5;
            let cz = wp[1] - wnz * crate::footprint::SHELL * 0.5;
            let wall_yaw = wtx.atan2(wtz);

            let is_opening = e.has_door || e.module == "roller_shutter" || e.has_stairs;
            if is_opening {
                // The collision opening follows the rendered jambs, even in party rows.
                let gap = if e.module == "roller_shutter" {
                    CELL_SIZE-0.72
                } else {
                    e.door_width
                };
                let stub = ((CELL_SIZE - gap) * 0.5).max(0.35);
                for &side in &[-1.0f32, 1.0] {
                    let off = side * (gap * 0.5 + stub * 0.5);
                    emit_hull(
                        &mut blocks,
                        cx + wtx * off,
                        cz + wtz * off,
                        wall_yaw,
                        crate::footprint::SHELL,
                        stub,
                        h_tot,
                        0.0,
                        0,
                    );
                }
                // Upper door lintel (y = 2.6m, blocks high bullets, never blocks walking!)
                let lintel=crate::footprint::door_height(b,e);
                if h_tot > lintel {
                    emit_hull(&mut blocks, cx, cz, wall_yaw, crate::footprint::SHELL, gap, h_tot-lintel, lintel, 0);
                }
            } else {
                // Continuous full-width bands below, between and above clear
                // openings keep the entire footprint solid to pedestrians.
                let mut from=0.;
                let thick=crate::footprint::SHELL;
                for pane in b.windows.iter().filter(|p|p.edge==ei &&
                    p.treatment==crate::rooms::windows::Treatment::Glass) {
                    let sill=pane.level as f32 * story_h+pane.sill;
                    emit_hull(&mut blocks,cx,cz,wall_yaw,thick,CELL_SIZE+0.04,sill-from,from,0);
                    let stub=(CELL_SIZE-pane.width)*0.5;
                    for side in [-1.,1.] {
                        let x=side*(pane.width+stub)*0.5;
                        emit_hull(&mut blocks,cx+x*wtx,cz+x*wtz,wall_yaw,thick,stub,pane.height,sill,0);
                    }
                    panes.push(ExportPane {centre:[cx,cz],normal:[wnx,wnz],
                        sill:b.base_y+sill, width:pane.width,height:pane.height});
                    from=sill+pane.height;
                }
                if h_tot>from {
                    emit_hull(&mut blocks,cx,cz,wall_yaw,thick,CELL_SIZE+0.04,h_tot-from,from,0);
                }
            }
        }

        // Interior partitions
        for pe in &b.partitions {
            let wp = local_to_world_xf(&b.xform, pe.wx, pe.wz);
            let ltx = -pe.dir.dz as f32;
            let ltz = pe.dir.dx as f32;
            let wtx = ltx * cs + ltz * sn;
            let wtz = -ltx * sn + ltz * cs;
            let wall_yaw = wtx.atan2(wtz);
            if pe.has_door {
                let gap = pe.door_width;
                let stub = ((CELL_SIZE - gap) * 0.5).max(0.35);
                for &side in &[-1.0f32, 1.0] {
                    let off = side * (gap * 0.5 + stub * 0.5);
                    emit_hull(
                        &mut blocks,
                        wp[0] + wtx * off,
                        wp[1] + wtz * off,
                        wall_yaw,
                        0.18,
                        stub,
                        story_h,
                        0.0,
                        0,
                    );
                }
                let r=crate::footprint::open_leaf(pe);
                let dh=crate::footprint::partition_height(b);
                let [x,z]=local_to_world_xf(&b.xform,r.c.x,r.c.y);
                emit_hull(&mut blocks,x,z,b.xform.angle+r.front.x.atan2(r.front.y),2.*r.half.x,2.*r.half.y,dh-0.04,0.,0);
                emit_hull(&mut blocks,wp[0],wp[1],wall_yaw,0.18,gap,story_h-dh,dh,0);
            } else {
                emit_hull(&mut blocks, wp[0], wp[1], wall_yaw, 0.18, CELL_SIZE, story_h, 0.0, 0);
            }
        }

        // DCLY v4. Negative tags distinguish hard stair parts and walkable
        // suspended slabs from terrain. All of them stop line of sight.
        use crate::stairs::{levels,parts,Part};
        if let Some(stair)=b.stairs {
            let at=local_to_world_xf(&b.xform,stair.c.x,stair.c.y);
            let yaw=b.xform.angle+stair.front.x.atan2(stair.front.y);
            let (sn,cs)=yaw.sin_cos();
            let mut material=crate::catalogue::stair_material(b.spec.industrial);
            if let Some(p)=&b.stair_plan {
                stair_plans.insert(stairs.len(),p.clone());
                material=p.material;
                if let Some(lift)=p.lift {
                    let r=lift.shaft;
                    let [x,z]=local_to_world_xf(&b.xform,r.c.x,r.c.y);
                    let angle=b.xform.angle+r.front.x.atan2(r.front.y);
                    emit_hull(&mut blocks,x,z,angle,r.half.x*2.,r.half.y*2.,story_h*p.levels as f32,0.,0);
                }
            }
            stairs.push((at,[sn,cs],b.base_y,story_h,levels(b),material));
            parts(b,|kind,[x,y,z],[w,h,d]|{
                let tag=if kind==Part::Deck {-3} else {-2};
                emit_hull(&mut blocks,at[0]+x*cs+z*sn,at[1]+z*cs-x*sn,yaw,w,d,h,y,tag);
            });
        }
        for bay in crate::upper::plan(b) {
            let [w,h,d]=bay.dims();
            if let Some(a)=bay.fixture{
                if a.partition(){
                    use crate::rooms::dividers::{HEIGHT,GAP};
                    emit_hull(&mut blocks,bay.point.x,bay.point.y,bay.yaw,w,d,h,bay.floor,0);
                    if a.opening().is_some(){
                        let (sn,cs)=bay.yaw.sin_cos();
                        let p=bay.point+glam::vec2(cs,-sn)*((w+GAP)*0.5);
                        emit_hull(&mut blocks,p.x,p.y,bay.yaw,GAP,d,h-HEIGHT,bay.floor+HEIGHT,0);
                    }
                    continue
                }
                let r=crate::footprint::Rect::new(bay.point,bay.yaw,glam::vec2(w,d)*0.5);
                fitting(&mut blocks,a.id,bay.origin(),r,bay.yaw,a.scale,bay.floor,h);
            }else{
                emit_hull(&mut blocks,bay.point.x,bay.point.y,bay.yaw,w,d,h,bay.floor,0);
            }
        }
        let well=crate::circulation::stair_cell(b);
        for c in &b.cells {
            if Some((c.gx,c.gz))==well {continue}
            let at=crate::rooms::centre(c.gx,c.gz);
            crate::stairs::slab(b,at,glam::Vec2::splat(CELL_SIZE),|centre,size|{
                let [x,z]=local_to_world_xf(&b.xform,centre.x,centre.y);
                for fl in 1..c.floors {
                    // Overlap at sub-centimetre tile boundaries. Rounding a
                    // rotated slab mustn't leave a vertical ray through a seam.
                    let seal = if b.stair_plan.is_some() { 0.004 } else { 0. };
                    emit_hull(
                        &mut blocks,
                        x,
                        z,
                        b.xform.angle,
                        size.x + seal,
                        size.y + seal,
                        0.14,
                        fl as f32 * story_h - 0.14,
                        -3,
                    );
                }
            });
        }
        use crate::footprint::{freight,CASE_WIDTH,CASE_HEIGHT,CASE_DEPTH};
        // Tall ground-standing furniture is solid. Leave pickups, tabletop
        // objects and small stools out of the collision graph.
        for p in &b.interior_props{
            let m=crate::assets::size(p.source,p.asset_id,p.bounds);
            let bottom=p.y+(m.center[1]-m.bounds[1]*0.5)*p.scale;
            let r=m.rect(glam::vec2(p.wx,p.wz),p.angle,p.scale);
            let h=m.bounds[1]*p.scale;
            if freight(p.asset_id) {
                let first=blocks.len();
                emit_hull(&mut blocks,p.wx,p.wz,p.angle,CASE_WIDTH,CASE_DEPTH,CASE_HEIGHT,bottom.max(0.),0);
                case_hulls.push((first..blocks.len(),p.wx,p.wz));
                continue;
            }
            if p.asset_id==crate::exchange::DESK {
                let frame=crate::mesh_builder::Frame::new(p.wx,p.y,p.wz,p.angle,1.);
                for ([x,y,z],[w,h,d]) in crate::exchange::PARTS {
                    let [x,y,z]=frame.pt(x*p.scale,y*p.scale,z*p.scale);
                    emit_hull(&mut blocks,x,z,p.angle,w*p.scale,d*p.scale,h*p.scale,y,0);
                }
                continue
            }
            if p.is_loot || bottom>crate::footprint::FLOOR+0.02 || h<0.45 || r.half.max_element()<0.27{continue}
            if p.asset_id=="display-wall" {
                // The lower plinth is deeper than the bank of CRTs.
                emit_hull(&mut blocks,r.c.x,r.c.y,p.angle,r.half.x*1.94,r.half.y*1.94,0.454+bottom,0.,0);
                emit_hull(&mut blocks,p.wx,p.wz,p.angle,1.605,0.461,h-0.454,0.454+bottom,0);
            } else if crate::rooms::counter(p.asset_id).is_some() {
                fitting(&mut blocks,p.asset_id,glam::vec2(p.wx,p.wz),r,p.angle,p.scale,bottom,h);
            }else{
                emit_hull(&mut blocks,r.c.x,r.c.y,p.angle,r.half.x*1.94,r.half.y*1.94,h+bottom,0.,0);
            }
        }

        crate::mesh_builder::equipment_solids(b,|r,y,h|{
            let [x,z]=local_to_world_xf(&b.xform,r.c.x,r.c.y);
            emit_hull(&mut blocks,x,z,b.xform.angle+r.front.x.atan2(r.front.y),2.*r.half.x,2.*r.half.y,h,y,0);
        });
        // Local floors and lintels are level even on sloping terrain. Match
        // the actual C++ interpolated foundation, including the XZ diagonal.
        set_datum(&mut blocks[building_start..],&heights,b.base_y);
        // Forecourt canopy pillars (thin 0.45m steel columns — cars & players weave freely under canopy!)
        if let Some(fc) = &b.forecourt {
            if b.spec.landmark == Some("weighbridge") {
                for [u,v] in fc.signals(){
                    let x=fc.cx+u*fc.theta.cos()+v*fc.theta.sin();
                    let z=fc.cz-u*fc.theta.sin()+v*fc.theta.cos();
                    let [px,pz]=local_to_world_xf(&b.xform,x,z);
                    let yaw=b.xform.angle+fc.theta;
                    emit_hull(&mut blocks,px,pz,yaw,1.25,0.85,0.45,0.,0);
                    for j in 0..4{
                        let inset=0.10*j as f32;
                        let sign=-v.signum();
                        let dx=inset*sign*0.5;
                        emit_hull(&mut blocks,px+dx*yaw.cos(),pz-dx*yaw.sin(),yaw,1.073-inset,0.73,0.505,0.45+j as f32*0.505,0);
                    }
                }
            }
            for &[x, z] in &fc.columns {
                let [px,pz]=local_to_world_xf(&b.xform,x,z);
                blocks.push(CollBlock { x: px, z: pz, w: 0.48, d: 0.48, h: 4.5, y: 0.0, sheet: 0 });
            }
            for &[x, z] in &fc.pumps {
                let [px,pz]=local_to_world_xf(&b.xform,x,z);
                blocks.push(CollBlock { x: px, z: pz, w: 0.85, d: 0.85, h: 1.5, y: 0.0, sheet: 0 });
            }
        }
    }

    let bridges=crate::bridges::members(solved,None);
    // Export the same solved obstacles as the editor. No second midpoint
    // filter that makes a visible fence intangible or blocks the open throat.
    for w in &urban.resolved_walls {
        let spec=crate::catalogue::wall_spec(&w.wall_type);
        if spec.is_gate {
            if w.wall_type=="checkpoint" {
                let (dx,dz)=(w.bx-w.ax,w.bz-w.az);
                let (x,z)=((w.bx+w.ax)*0.5,(w.bz+w.az)*0.5);
                emit_hull(&mut blocks,x,z,(-dz).atan2(dx),dx.hypot(dz)+0.4,0.4,0.22,spec.height,0);
            }
            for r in crate::footprint::gate_parts(w){
                emit_hull(&mut blocks,r.c.x,r.c.y,r.front.x.atan2(r.front.y),r.half.x*2.,r.half.y*2.,spec.height,0.,0);
            }
        } else {
            // Keep rail and fence identity on the collision slices, even
            // after rotation. A leap must clear the posts without planting
            // on the narrow top. These retain their hard cover properties.
            let tag=if matches!(spec.category,"Fencing"|"Railings"|"Roadside") || spec.id=="brick_pier_railings" {-5} else {0};
            for part in crate::footprint::wall_spans([w.ax,w.az],[w.bx,w.bz],false,terrain) {
                let first=blocks.len();
                emit_wall_segment(&mut blocks,part.a[0],part.a[1],part.b[0],part.b[1],spec.thickness,spec.height,tag,&bridges);
                set_datum(&mut blocks[first..],&heights,part.base);
            }
        }
    }
    // M22: Solid collision boxes sealing every tapered masonry party-wall wedge in-game!
    for pw in &solved.party_wedges {
        let fm = [0.5 * (pw.quad[0][0] + pw.quad[1][0]), 0.5 * (pw.quad[0][1] + pw.quad[1][1])];
        let rm = [0.5 * (pw.quad[2][0] + pw.quad[3][0]), 0.5 * (pw.quad[2][1] + pw.quad[3][1])];
        let avg_w = (0.5 * (pw.front_gap + pw.rear_gap)).clamp(0.24, 1.80);
        emit_wall_segment(&mut blocks, fm[0], fm[1], rm[0], rm[1], avg_w, pw.wall_height, 0,&[]);
    }

    // A wet bank prevents walking into the canal. Only the solid parts
    // above it intercept sight and gunfire. Approximate a sloping cap by
    // slices rising at most 12 mm, enclosing both ends of each slice.
    for q in bridges {
        let n=((q.bottom[0]-q.bottom[1]).abs()/0.012).ceil().max(1.) as usize;
        let d=q.b-q.a;
        let yaw=d.x.atan2(d.y);
        for j in 0..n {
            let t=j as f32/n as f32;
            let u=(j+1) as f32/n as f32;
            let p=q.a.lerp(q.b,(t+u)*0.5);
            let base=q.base(t).min(q.base(u));
            let top=q.base(t).max(q.base(u))+q.height;
            let start=blocks.len();
            // Bridge edges border non-playable water. Keep their real hard
            // cover height for gunfire, but never offer a landing outside.
            emit_hull(&mut blocks,p.x,p.y,yaw,q.width+0.002,d.length()/n as f32+0.003,top-base,0.,-4);
            for b in &mut blocks[start..] {
                b.y=base-game_floor(&heights,b.x,b.z);
            }
        }
    }

    // B3. Tactical Roadblocks (staggered jersey blocks — players can still flank around them!)
    for rb in &urban.roadblocks {
        let span = (rb.half_w * 1.65).clamp(4.0, 7.6);
        let n = ((span / 2.2).floor() as i32).max(2);
        let cs = rb.angle.cos();
        let sn = rb.angle.sin();
        for i in 0..n {
            let u = -span * 0.5 + (i as f32 + 0.5) * (span / n as f32);
            let z_stagger = if i % 2 == 0 { -0.55 } else { 0.55 };
            let wx = rb.cx + u * cs + z_stagger * sn;
            let wz = rb.cz - u * sn + z_stagger * cs;
            emit_hull(&mut blocks, wx, wz, rb.angle, 1.75, 0.56, 1.10, 0.0, 0);
        }
    }

    // Ground-bearing props. Use the mesh pivot, including asymmetrical
    // models. Small collectibles and soft foliage remain non-blocking.
    let mut add_prop=|source:&str,id:&str,r:crate::footprint::Rect,h:f32,scale:f32,x:f32,z:f32,datum:f32| {
        use crate::footprint::{freight,CASE_WIDTH,CASE_HEIGHT,CASE_DEPTH};
        if freight(id) {
            let first=blocks.len();
            emit_hull(&mut blocks,x,z,r.front.x.atan2(r.front.y),CASE_WIDTH,CASE_DEPTH,CASE_HEIGHT,0.,0);
            case_hulls.push((first..blocks.len(),x,z));
        } else if let Some(parts) = crate::assets::street_cover(source,id) {
            let first=blocks.len();
            let angle=r.front.x.atan2(r.front.y);
            let local=|u,v|glam::vec2(x,z)+(r.side*u+r.front*v)*scale;
            // Only full-size switchbacks match the actor's step and lane
            // dimensions. A resized study prop retains hard collision.
            let full_size=(scale-1.).abs()<0.001;
            for &[u,v,w,d,height,base,sheet] in &parts.boxes {
                let c=local(u,v);
                let tag=if full_size {sheet} else {sheet.max(0.)};
                // A long seat on a slightly diagonal street must not round
                // out into the narrow footway between the uprights.
                let limit=match id {
                    "saloon-86" | "line-van" | "flatbed" => SliceLimit::Face(0.04),
                    "shelter" if base<1.88 => SliceLimit::Axis(0.014),
                    _ => SliceLimit::Axis(0.16),
                };
                emit_slices(&mut blocks,c.x,c.y,angle,w*scale,d*scale,height*scale,
                    base*scale,tag as i32,limit);
            }
            set_datum(&mut blocks[first..],&heights,datum);
            if full_size {
                for &[u,v,sign,rise] in &parts.stairs {
                    stairs.push((local(u,v).to_array(),(r.front*sign).to_array(),datum,
                        rise,2,crate::catalogue::stair_material(true)));
                }
            }
        } else if let Some(width)=crate::footprint::trunk(id,scale) {
            trunks.push(CollBlock{x,z,w:width,d:width,h:4.5*scale,y:0.,sheet:0});
        } else if matches!(id,"thorn"|"rushes"){
            bushes.push(CollBlock{x,z,w:1.5*scale,d:1.5*scale,h:1.4*scale,y:0.,sheet:0});
        } else if id=="swan-lamp" {
            emit_hull(&mut blocks,x,z,0.,0.22,0.22,4.6,0.,0);
        } else if h>0.48 && r.half.max_element()>0.34 {
            emit_hull(&mut blocks,r.c.x,r.c.y,r.front.x.atan2(r.front.y),r.half.x*1.92,r.half.y*1.92,h,0.,0);
        }
    };
    for p in &urban.auto_props {
        add_prop(p.source,p.asset_id,crate::dressing::prop_box(p),p.bounds[1]*p.scale,p.scale,p.x,p.z,
            crate::dressing::prop_y(p,net,terrain));
    }
    for p in &scene.props {
        if !p.ground_fixture() || (p.source=="container" && !crate::footprint::freight(&p.asset_id)) {continue}
        let m=crate::assets::size(&p.source,&p.asset_id,p.bounds);
        let datum=p.datum(terrain,net);
        add_prop(&p.source,&p.asset_id,m.rect(glam::vec2(p.x,p.z),p.angle,p.scale),m.bounds[1]*p.scale,p.scale,p.x,p.z,datum);
    }

    if solved.blackpine {
        for (x,z,r,h) in crate::blackpine::trees() {
            trunks.push(CollBlock{x,z,w:1.83*r,d:1.83*r,h,y:0.,sheet:0});
        }
    }

    // The freight line stays open between wagons, with one buffer at its eastern stop.
    for m in scene.markers.iter().filter(|m|m.kind=="siding"){
        use crate::landmarks::freight;
        let datum=terrain.surface(net,m.x,m.z);
        freight::hulls(m.label==freight::TRANSFER, |([dx,dy,dz],[w,h,d])|{
            let (x,z)=(m.x+dx,m.z+dz);
            emit_hull(&mut blocks,x,z,0.,w,d,h,datum+dy-game_floor(&heights,x,z),0);
        });
        if freight::next(&scene.markers,m).is_none(){
            let end=m.x+17.4;
            emit_hull(&mut blocks,end,m.z,0.,0.36,2.28,1.08,terrain.surface(net,end,m.z)-game_floor(&heights,end,m.z),0);
        }
    }
    // B5. Compute Outer Playable Perimeter Bounds FIRST so water barriers stay strictly inside `inDistrict`!
    let [bx0,bz0,bx1,bz1] = crate::vista_builder::perimeter(solved);

    // B6. Low Water-Bank Containment Barriers (h = 0.05m < 0.1m: prevents walking into deep canal/estuary water,
    //     while allowing clear tactical sightlines & rifle fire across the canal and leaving all 4 bridges 100% open!)
    let water_polys: Vec<&[[f32; 2]]> = net
        .closed_zones
        .iter()
        .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
        .map(|cz| cz.pts.as_slice())
        .collect();
    let in_closed_water = |x: f32, z: f32| -> bool {
        water_polys.iter().any(|poly| point_in_poly(x, z, poly))
    };
    let in_any_water = |x: f32, z: f32| -> bool {
        if in_closed_water(x, z) {
            return true;
        }
        for os in &net.other_open {
            if os.gt.water {
                for k in 1..os.pts.len() {
                    if pt_seg_dist(x, z, os.pts[k - 1][0], os.pts[k - 1][1], os.pts[k][0], os.pts[k][1])
                        <= os.half_w + 0.5
                    {
                        return true;
                    }
                }
            }
        }
        false
    };
    // Open water canals (`other_open`)
    for os in &net.other_open {
        if !os.gt.water || os.pts.len() < 2 {
            continue;
        }
        for i in 1..os.pts.len() {
            let p0 = os.pts[i - 1];
            let p1 = os.pts[i];
            let dx = p1[0] - p0[0];
            let dz = p1[1] - p0[1];
            let len = dx.hypot(dz).max(1e-4);
            let nx = -dz / len;
            let nz = dx / len;
            let steps = ((len / 3.0).ceil() as usize).max(1);
            for &side in &[-1.0f32, 1.0] {
                for sk in 0..steps {
                    let t0 = sk as f32 / steps as f32;
                    let t1 = (sk + 1) as f32 / steps as f32;
                    let ax = p0[0] + dx * t0 + nx * side * os.half_w;
                    let az = p0[1] + dz * t0 + nz * side * os.half_w;
                    let bx = p0[0] + dx * t1 + nx * side * os.half_w;
                    let bz = p0[1] + dz * t1 + nz * side * os.half_w;
                    let mx = 0.5 * (ax + bx);
                    let mz = 0.5 * (az + bz);
                    if mx <= bx0 + 1.5 || mx >= bx1 - 1.5 || mz <= bz0 + 1.5 || mz >= bz1 - 1.5 {
                        continue;
                    }
                    if in_closed_water(mx, mz)
                        || in_closed_water(mx + nx * side * 1.4, mz + nz * side * 1.4)
                        || on_any_road_lane(mx, mz, 1.8)
                    {
                        continue;
                    }
                    emit_wall_segment(&mut blocks, ax, az, bx, bz, 0.45, 0.05, -1,&[]);
                }
            }
        }
    }
    // Closed water polygons (`k_ne_estuary_cove`, `k_se_drydock_inlet`)
    for poly in &water_polys {
        let n = poly.len();
        for i in 0..n {
            let p0 = poly[i];
            let p1 = poly[(i + 1) % n];
            let dx = p1[0] - p0[0];
            let dz = p1[1] - p0[1];
            let len = dx.hypot(dz).max(1e-4);
            let (mut nx, mut nz) = (-dz / len, dx / len);
            let emx = 0.5 * (p0[0] + p1[0]);
            let emz = 0.5 * (p0[1] + p1[1]);
            if point_in_poly(emx + nx * 1.5, emz + nz * 1.5, poly) {
                nx = -nx;
                nz = -nz;
            }
            let steps = ((len / 3.0).ceil() as usize).max(1);
            for sk in 0..steps {
                let t0 = sk as f32 / steps as f32;
                let t1 = (sk + 1) as f32 / steps as f32;
                let ax = p0[0] + dx * t0;
                let az = p0[1] + dz * t0;
                let bx = p0[0] + dx * t1;
                let bz = p0[1] + dz * t1;
                let mx = 0.5 * (ax + bx);
                let mz = 0.5 * (az + bz);
                if mx <= bx0 + 1.5 || mx >= bx1 - 1.5 || mz <= bz0 + 1.5 || mz >= bz1 - 1.5 {
                    continue;
                }
                if in_any_water(mx + nx * 1.8, mz + nz * 1.8) || on_any_road_lane(mx, mz, 1.8) {
                    continue;
                }
                emit_wall_segment(&mut blocks, ax, az, bx, bz, 0.45, 0.05, -1,&[]);
            }
        }
    }

    // Physical props outside the street solver. Apply their authored world
    // elevations to each collision slice, including inclined quays. Retaining
    // foundations stay under the walkable paving and bridge deck.
    for q in scenery.iter().filter(|q|!q.paving) {
        let [x,y,z]=q.base;
        let [w,h,d]=q.size;
        if x<bx0 || x>bx1 || z<bz0 || z>bz1 || y>14. || y+h<0. {continue}
        let floor=game_floor(&heights,x,z);
        if y+h-floor<0.32 {continue}
        let i=blocks.len();
        emit_hull(&mut blocks,x,z,q.yaw,w,d,h,0.,0);
        for b in &mut blocks[i..] {
            let base=y-game_floor(&heights,b.x,b.z);
            b.y=if base<=0.13 {0.}else{base};
            b.h=base+h-b.y;
        }
        let mut j=i;
        while j<blocks.len() {
            if blocks[j].h<0.035 {blocks.swap_remove(j);} else {j+=1;}
        }
    }
    // B7. The bounding box sizes the terrain. The surveyed line is the
    // physical obstruction, including re-entrant corners and rail ends.
    let rectangle=[[bx0,bz0],[bx1,bz0],[bx1,bz1],[bx0,bz1]];
    let outline=if solved.highcross {crate::cordon::HIGHCROSS}
        else if solved.blackpine {crate::cordon::BLACKPINE} else {&rectangle};
    let perimeter=crate::cordon::edges(outline).map(|([ax,az],[bx,bz])|{
        emit_wall_segment(&mut blocks, ax, az, bx, bz, 0.7, if solved.highcross {4.45} else {3.2}, 0,&[]);
        ExportEdge {ax,az,bx,bz}
    }).collect();

    // -------------------------------------------------------------------------
    // B8. Place Enclosed 3-Sided Service Lift Bay on an Open Reachable Yard Pad
    //     (Matches Dead Current's `WorldState::shutter()` at `pos + (0, 1.437)`!)
    // -------------------------------------------------------------------------
    // Slice accuracy costs more boxes. Index the fixed footprints once
    // instead of scanning thousands for each 50 cm flood sample. The three
    // lift walls appended after choosing its location are checked separately.
    const BUCKETS:usize=128;
    const PAD:f32=1.5;
    let bucket=|u:f32|(((u+512.)/8.) as usize).min(BUCKETS-1);
    // Set out the courts before the reachability flood and the AI/loot survey.
    if let Some(plots)=plots { plots.obstacles(&mut blocks); }
    let fixed_count=blocks.len();
    let mut bins=vec![Vec::new();BUCKETS*BUCKETS];
    for b in blocks.iter().chain(&trunks).filter(|b|b.sheet == -2 || (b.y<1.88 && b.y+b.h>0.)) {
        for z in bucket(b.z-b.d*0.5-PAD)..=bucket(b.z+b.d*0.5+PAD){
            for x in bucket(b.x-b.w*0.5-PAD)..=bucket(b.x+b.w*0.5+PAD){
                bins[z*BUCKETS+x].push(*b);
            }
        }
    }
    let is_clear_raw = |blks: &[CollBlock], wx: f32, wz: f32, r: f32| -> bool {
        if wx < bx0 + 1.5 || wx > bx1 - 1.5 || wz < bz0 + 1.5 || wz > bz1 - 1.5 {
            return false;
        }
        if in_any_water(wx, wz) && !on_any_road_lane(wx, wz, 0.2) {
            return false;
        }
        let blocks_walk=|b:&CollBlock| (b.sheet == -2 || (b.y<1.88 && b.y+b.h>0.)) && (wx-b.x).abs()<b.w*0.5+r && (wz-b.z).abs()<b.d*0.5+r;
        if r>PAD { return !blks.iter().chain(&trunks).any(blocks_walk) }
        let local=&bins[bucket(wz)*BUCKETS+bucket(wx)];
        !local.iter().chain(&blks[fixed_count..]).any(blocks_walk)
    };

    // Build pre-lift global walkability BFS (0.50m grid) so the lift door is guaranteed on the main road graph!
    // A 1.2 m shop entrance may fall between two half-metre samples.
    // Resolve it with the native raider radius plus 2 cm of headroom.
    let grid_step=0.25f32;
    let gw = (((bx1 - bx0) / grid_step).ceil() as usize).max(2);
    let gh = (((bz1 - bz0) / grid_step).ceil() as usize).max(2);
    let build_reach_grid = |blks: &[CollBlock], seed_pt: [f32; 2], excl_box: Option<[f32; 4]>| -> Vec<bool> {
        let mut open = vec![false; gw * gh];
        for j in 0..gh {
            let wz = bz0 + (j as f32 + 0.5) * grid_step;
            for i in 0..gw {
                let wx = bx0 + (i as f32 + 0.5) * grid_step;
                if let Some([ex0, ez0, ex1, ez1]) = excl_box {
                    if wx >= ex0 && wx <= ex1 && wz >= ez0 && wz <= ez1 {
                        continue;
                    }
                }
                open[j * gw + i] = is_clear_raw(blks, wx, wz, 0.38);
            }
        }
        let mut reach = vec![false; gw * gh];
        let si0 = (((seed_pt[0] - bx0) / grid_step).floor() as isize).clamp(0, gw as isize - 1) as usize;
        let sj0 = (((seed_pt[1] - bz0) / grid_step).floor() as isize).clamp(0, gh as isize - 1) as usize;
        let mut start = None;
        'find_seed: for rad in 0..=40isize {
            for dj in -rad..=rad {
                for di in -rad..=rad {
                    let ni = si0 as isize + di;
                    let nj = sj0 as isize + dj;
                    if ni >= 0 && ni < gw as isize && nj >= 0 && nj < gh as isize {
                        let idx = nj as usize * gw + ni as usize;
                        if open[idx] {
                            start = Some((ni as usize, nj as usize));
                            break 'find_seed;
                        }
                    }
                }
            }
        }
        if let Some((sx, sy)) = start {
            let mut q = VecDeque::new();
            reach[sy * gw + sx] = true;
            q.push_back((sx, sy));
            while let Some((cx, cy)) = q.pop_front() {
                for (dx, dz) in [(1isize, 0isize), (-1, 0), (0, 1), (0, -1)] {
                    let nx = cx as isize + dx;
                    let ny = cy as isize + dz;
                    if nx >= 0 && nx < gw as isize && ny >= 0 && ny < gh as isize {
                        let nidx = ny as usize * gw + nx as usize;
                        if open[nidx] && !reach[nidx] {
                            reach[nidx] = true;
                            q.push_back((nx as usize, ny as usize));
                        }
                    }
                }
            }
        }
        reach
    };

    // Find best road seed near center of Kestrel II (e.g. Spindle-Exchange Bridge / High St)
    let mut main_seed = [0.0f32, -12.0f32];
    if let Some(jc) = net
        .junctions
        .iter()
        .min_by(|a, b| a.x.hypot(a.z).partial_cmp(&b.x.hypot(b.z)).unwrap_or(std::cmp::Ordering::Equal))
    {
        main_seed = [jc.x, jc.z];
    }
    let pre_reach = build_reach_grid(&blocks, main_seed, None);
    let pre_reachable = |wx: f32, wz: f32| -> bool {
        let i = ((wx - bx0) / grid_step).floor() as isize;
        let j = ((wz - bz0) / grid_step).floor() as isize;
        if i < 0 || i >= gw as isize || j < 0 || j >= gh as isize {
            return false;
        }
        pre_reach[j as usize * gw + i as usize]
    };

    // Search for an open flat non-road, non-building, non-water pad for the 3-sided Service Lift Bay
    let home=match scene.name.as_str(){
        "switchyard"=>[52.,117.],
        "breakwater-docks"=>[18.,101.],
        "meridian-ward"=>[-37.,143.],
        "highcross"=>[117.,-84.],
        "blackpine"=>[72.,-14.],
        _=>[48.,-24.],
    };
    let lift_prefs = [
        home,
        [62.0, -14.0],
        [-52.0, -28.0],
        [42.0, 32.0],
        [-48.0, 28.0],
        [80.0, -10.0],
        [-80.0, 10.0],
    ];
    let mut lift_anchor = [48.0f32, -24.0];
    'find_lift: for &pref in &lift_prefs {
        for ring in 0..=45usize {
            let rad = ring as f32 * 1.5;
            let steps = (ring * 12).max(1);
            for k in 0..steps {
                let ang = k as f32 * std::f32::consts::TAU / steps as f32;
                let lx = pref[0] + rad * ang.cos();
                let lz = pref[1] + rad * ang.sin();
                if lx < bx0 + 5.0 || lx > bx1 - 5.0 || lz < bz0 + 5.0 || lz > bz1 - 6.0 {
                    continue;
                }
                // Keep off roads, off water, and outside building footprints
                if on_any_road_lane(lx, lz, 2.5) || in_any_water(lx, lz) {
                    continue;
                }
                // The shutter uses local elevation. Avoid a visible step
                // at the moving threshold or a lift floating above a grade.
                let lh = terrain.height(lx, lz);
                if !crate::raids::is_raid(&scene.name) && !(-0.15..=0.85).contains(&lh) {continue}
                if [(-1.5,-1.5),(1.5,-1.5),(-1.5,1.5),(1.5,1.5)].iter().any(|(u,v)|
                    (terrain.height(lx+u,lz+v)-lh).abs()>0.11){continue}
                if solved.buildings.iter().any(|b| point_inside_building(b, lx, lz, 2.8)) {
                    continue;
                }
                // Check full 4.0m x 5.4m footprint around lift shaft + front approach is 100% clear!
                let mut pad_ok = true;
                for ox in [-1.8f32, -0.9, 0.0, 0.9, 1.8] {
                    for oz in [-1.8f32, -0.9, 0.0, 0.9, 1.6, 2.35, 3.0, 3.8, 4.4] {
                        if !is_clear_raw(&blocks, lx + ox, lz + oz, 0.45) {
                            pad_ok = false;
                            break;
                        }
                    }
                    if !pad_ok {
                        break;
                    }
                }
                if pad_ok && pre_reachable(lx, lz + 2.25) {
                    lift_anchor = [lx, lz];
                    break 'find_lift;
                }
            }
        }
    }

    let mut shell=lift_shell(lift_anchor);
    set_datum(&mut shell,&heights,lift_datum(lift_anchor,&heights));
    blocks.extend(shell);

    // Rebuild final global reachability grid EXCLUDING the closed lift shaft interior so nothing spawns trapped inside!
    let lift_excl = Some([
        lift_anchor[0] - 1.65,
        lift_anchor[1] - 1.75,
        lift_anchor[0] + 1.65,
        lift_anchor[1] + 1.68,
    ]);
    let reach_grid = build_reach_grid(&blocks, main_seed, lift_excl);

    // Final collision & reachability helpers matching Dead Current's exact `blocked()` + `nav::walkable()`!
    let is_clear = |wx: f32, wz: f32, r: f32| -> bool {
        if wx < bx0 + 1.5 || wx > bx1 - 1.5 || wz < bz0 + 1.5 || wz > bz1 - 1.5 {
            return false;
        }
        if let Some([ex0, ez0, ex1, ez1]) = lift_excl {
            if wx >= ex0 && wx <= ex1 && wz >= ez0 && wz <= ez1 {
                return false;
            }
        }
        is_clear_raw(&blocks, wx, wz, r)
    };
    let is_clear_seg = |a: [f32; 2], b: [f32; 2], r: f32| -> bool {
        let len = (b[0] - a[0]).hypot(b[1] - a[1]);
        let steps = ((len / 0.14).ceil() as usize).max(2);
        for k in 0..=steps {
            let t = k as f32 / steps as f32;
            let px = a[0] + (b[0] - a[0]) * t;
            let pz = a[1] + (b[1] - a[1]) * t;
            if !is_clear(px, pz, r) {
                return false;
            }
        }
        true
    };
    let is_reachable = |wx: f32, wz: f32| -> bool {
        let i = ((wx - bx0) / grid_step).floor() as isize;
        let j = ((wz - bz0) / grid_step).floor() as isize;
        if i < 0 || i >= gw as isize || j < 0 || j >= gh as isize {
            return false;
        }
        reach_grid[j as usize * gw + i as usize]
    };
    let find_near_opt = |wx: f32, wz: f32, r: f32, max_rad: f32| -> Option<[f32; 2]> {
        if is_clear(wx, wz, r) && is_reachable(wx, wz) {
            return Some([wx, wz]);
        }
        let step = 0.45f32;
        let rings = (max_rad / step).ceil() as usize;
        for i in 1..=rings {
            let rad = i as f32 * step;
            let m = (i * 12).max(12);
            for j in 0..m {
                let ang = j as f32 * std::f32::consts::TAU / m as f32;
                let tx = wx + rad * ang.cos();
                let tz = wz + rad * ang.sin();
                if is_clear(tx, tz, r) && is_reachable(tx, tz) {
                    return Some([tx, tz]);
                }
            }
        }
        None
    };
    let find_near = |wx: f32, wz: f32, r: f32, max_rad: f32| -> [f32; 2] {
        find_near_opt(wx, wz, r, max_rad)
            .or_else(|| find_near_opt(main_seed[0], main_seed[1], r, 32.0))
            .unwrap_or(main_seed)
    };
    let floor_height_at=|x,z|game_floor(&heights,x,z);

    // -------------------------------------------------------------------------
    // C. Verify Connected Multi-Door Buildings (Local Interior BFS) + 7 Hero Rooms + 14 Interactive Doors!
    // -------------------------------------------------------------------------
    struct ValidOpening {
        at: [f32; 2],
        out: [f32; 2],
        inside: [f32; 2],
        outside: [f32; 2],
        width: f32,
        gap: f32,
        crosswise: bool,
        cardinal_ok: bool,
    }
    struct ValidBuilding {
        bi: usize,
        centre: [f32; 2],
        hw: f32,
        hd: f32,
        s_ang: f32,
        c_ang: f32,
        ceiling: f32,
        openings: Vec<ValidOpening>,
        workplaces: Vec<[f32; 2]>,
    }

    let mut cover: Vec<ExportRoof> = Vec::new();
    if solved.highcross || solved.blackpine {
        let roofs=if solved.blackpine {crate::blackpine::shelter(solved)} else {crate::highcross::shelter(solved)};
        for [x,z,w,d,angle] in roofs {
            cover.push(ExportRoof{x,z,w,d,s:angle.cos(),c:angle.sin()});
        }
    }
    let floors=crate::footprint::Footprint::all(&solved.buildings);
    let occupied=|id:usize|floors.iter().find(|f|f.index==id && f.solids.len()>1);
    let mut valid_buildings: Vec<ValidBuilding> = Vec::new();

    for (bi, b) in solved.buildings.iter().enumerate() {
        let bw = (b.bounds.x1 - b.bounds.x0).max(CELL_SIZE);
        let bd = (b.bounds.z1 - b.bounds.z0).max(CELL_SIZE);
        let b_cx = local_to_world_xf(&b.xform, b.bounds.cx, b.bounds.cz);
        let s_ang = b.xform.angle.cos();
        let c_ang = b.xform.angle.sin();
        // Follow each wing of a stepped roof. The bounding rectangle
        // would silence rain and shelter a listener in an open courtyard.
        if let Some(lot)=occupied(bi) {
            for r in &lot.solids {
                cover.push(ExportRoof{x:r.c.x,z:r.c.y,w:r.half.x*2.+1.1,d:r.half.y*2.+1.1,s:s_ang,c:c_ang});
            }
        } else {
            cover.push(ExportRoof{x:b_cx[0],z:b_cx[1],w:bw+1.1,d:bd+1.1,s:s_ang,c:c_ang});
        }
        if let Some(fc) = b.forecourt.as_ref().filter(|fc| !fc.columns.is_empty()) {
            cover.push(ExportRoof {
                x: fc.cx,
                z: fc.cz,
                w: fc.cw + 0.6,
                d: fc.cd + 0.6,
                s: fc.theta.cos(),
                c: fc.theta.sin(),
            });
        }
        if b.structure.is_some() || b.spec.non_accessible {
            continue;
        }

        let hw = bw * 0.5 + 0.35;
        let hd = bd * 0.5 + 0.35;
        let in_interior = |px: f32, pz: f32, margin: f32| -> bool {
            let dx = px - b_cx[0];
            let dz = pz - b_cx[1];
            (dx * s_ang - dz * c_ang).abs() <= hw - margin && (dx * c_ang + dz * s_ang).abs() <= hd - margin
        };

        // Collect all valid exterior openings on this building
        let cs = b.xform.angle.cos();
        let sn = b.xform.angle.sin();
        let mut cand_ops: Vec<ValidOpening> = Vec::new();
        for e in &b.edges {
            if !(e.has_door || e.module == "roller_shutter" || e.has_stairs) {
                continue;
            }
            let wp = local_to_world_xf(&b.xform, e.wx, e.wz);
            let mut wnx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
            let mut wnz = -e.dir.dx as f32 * sn + e.dir.dz as f32 * cs;
            let nl = wnx.hypot(wnz).max(1e-5);
            wnx /= nl;
            wnz /= nl;
            // Anchor threshold & door right at the wall centerline (`wp - wn * 0.14`)
            let at = [wp[0] - wnx * 0.14, wp[1] - wnz * 0.14];
            let inside = [at[0] - wnx * 0.86, at[1] - wnz * 0.86];
            let outside = [at[0] + wnx * 0.86, at[1] + wnz * 0.86];

            if !in_interior(inside[0], inside[1], 0.08) {
                continue;
            }
            if !is_clear_seg(outside, inside, 0.42) || !is_reachable(outside[0], outside[1]) || !is_reachable(inside[0], inside[1]) {
                continue;
            }
            let gap = if e.module == "roller_shutter" {
                CELL_SIZE-0.72
            } else {
                e.door_width
            };
            let crosswise = wnx.abs() > wnz.abs();
            let card_n = if crosswise { [1.0f32, 0.0] } else { [0.0f32, 1.0] };
            let card_dot = if crosswise { wnx.abs() } else { wnz.abs() };
            let cardinal_ok = card_dot > 0.995
                && is_clear(at[0], at[1], 0.42)
                && is_clear_seg(
                    [at[0] - card_n[0] * 0.78, at[1] - card_n[1] * 0.78],
                    [at[0] + card_n[0] * 0.78, at[1] + card_n[1] * 0.78],
                    0.42,
                );
            // Avoid near-duplicate openings within 1.4m
            if cand_ops.iter().any(|o| (o.at[0] - at[0]).hypot(o.at[1] - at[1]) < 1.4) {
                continue;
            }
            cand_ops.push(ValidOpening {
                at,
                out: [wnx, wnz],
                inside,
                outside,
                width: gap,
                gap,
                crosswise,
                cardinal_ok,
            });
        }

        if cand_ops.len() < 2 {
            continue;
        }

        // Use exactly 20 samples per three-metre bay in the playable
        // districts, aligned with the floor guide. A 30 cm grid starting
        // on the outside of a rotated wall can miss a full-width turn.
        let (lstep,grid_w,grid_d)=if solved.highcross || solved.blackpine {
            (0.15f32,bw*0.5,bd*0.5)
        } else { (0.30f32,hw,hd) };
        let lw = (((2.0 * grid_w) / lstep).ceil() as usize).max(2);
        let lh = (((2.0 * grid_d) / lstep).ceil() as usize).max(2);
        let to_world_local = |u: f32, v: f32| -> [f32; 2] {
            // Inverse of dx*s - dz*c = u, dx*c + dz*s = v:
            // dx = u*s + v*c, dz = -u*c + v*s
            [b_cx[0] + u * s_ang + v * c_ang, b_cx[1] - u * c_ang + v * s_ang]
        };
        let to_grid_local = |wx: f32, wz: f32| -> Option<(usize, usize)> {
            let dx = wx - b_cx[0];
            let dz = wz - b_cx[1];
            let u = dx * s_ang - dz * c_ang;
            let v = dx * c_ang + dz * s_ang;
            let i = ((u + grid_w) / lstep).floor() as isize;
            let j = ((v + grid_d) / lstep).floor() as isize;
            if i >= 0 && i < lw as isize && j >= 0 && j < lh as isize {
                Some((i as usize, j as usize))
            } else {
                None
            }
        };
        let mut lopen = vec![false; lw * lh];
        for j in 0..lh {
            let v = -grid_d + (j as f32 + 0.5) * lstep;
            for i in 0..lw {
                let u = -grid_w + (i as f32 + 0.5) * lstep;
                if u.abs() > grid_w - 0.14 || v.abs() > grid_d - 0.14 {
                    continue;
                }
                let wp = to_world_local(u, v);
                lopen[j * lw + i] = is_clear(wp[0], wp[1], 0.44);
            }
        }
        // Label connected components inside this building's interior
        let mut comp = vec![-1i32; lw * lh];
        let mut next_cid = 0i32;
        for j in 0..lh {
            for i in 0..lw {
                let idx = j * lw + i;
                if !lopen[idx] || comp[idx] >= 0 {
                    continue;
                }
                let cid = next_cid;
                next_cid += 1;
                let mut q = VecDeque::new();
                comp[idx] = cid;
                q.push_back((i, j));
                while let Some((cx, cy)) = q.pop_front() {
                    for (dx, dz) in [(1isize, 0isize), (-1, 0), (0, 1), (0, -1)] {
                        let nx = cx as isize + dx;
                        let ny = cy as isize + dz;
                        if nx >= 0 && nx < lw as isize && ny >= 0 && ny < lh as isize {
                            let nidx = ny as usize * lw + nx as usize;
                            if lopen[nidx] && comp[nidx] < 0 {
                                comp[nidx] = cid;
                                q.push_back((nx as usize, ny as usize));
                            }
                        }
                    }
                }
            }
        }
        let op_comp = |pt: [f32; 2]| -> Option<i32> {
            let (si, sj) = to_grid_local(pt[0], pt[1])?;
            for rad in 0..=2isize {
                for dj in -rad..=rad {
                    for di in -rad..=rad {
                        let ni = si as isize + di;
                        let nj = sj as isize + dj;
                        if ni >= 0 && ni < lw as isize && nj >= 0 && nj < lh as isize {
                            let c = comp[nj as usize * lw + ni as usize];
                            if c >= 0 {
                                return Some(c);
                            }
                        }
                    }
                }
            }
            None
        };
        // Find which interior component connects the largest number of openings (preferring cardinal openings!)
        let mut best_cid: Option<i32> = None;
        let mut best_score = (0usize, 0usize);
        for cid in 0..next_cid {
            let mut cnt = 0usize;
            let mut card_cnt = 0usize;
            for op in &cand_ops {
                if op_comp(op.inside) == Some(cid) {
                    cnt += 1;
                    if op.cardinal_ok {
                        card_cnt += 1;
                    }
                }
            }
            if cnt >= 2 && (card_cnt >= 2, cnt) > (best_score.1 >= 2, best_score.0) {
                best_cid = Some(cid);
                best_score = (cnt, card_cnt);
            }
        }
        let Some(win_cid) = best_cid else {
            continue;
        };
        let conn_ops: Vec<ValidOpening> = cand_ops
            .into_iter()
            .filter(|op| op_comp(op.inside) == Some(win_cid))
            .collect();
        if conn_ops.len() < 2 {
            continue;
        }
        // Sample up to 3 clean workplaces strictly inside `win_cid`!
        let mut work_pts: Vec<[f32; 2]> = Vec::new();
        for c in &b.cells {
            let wp = local_to_world_xf(
                &b.xform,
                (c.gx as f32 + 0.5) * CELL_SIZE,
                (c.gz as f32 + 0.5) * CELL_SIZE,
            );
            if in_interior(wp[0], wp[1], 0.25) && is_clear(wp[0], wp[1], 0.48) && op_comp(wp) == Some(win_cid) {
                if work_pts.iter().all(|w| (w[0] - wp[0]).hypot(w[1] - wp[1]) >= 2.2) {
                    work_pts.push(wp);
                    if work_pts.len() >= 3 {
                        break;
                    }
                }
            }
        }
        valid_buildings.push(ValidBuilding {
            bi,
            centre: b_cx,
            hw,
            hd,
            s_ang,
            c_ang,
            ceiling: b.style.story_height.max(3.1),
            openings: conn_ops,
            workplaces: work_pts,
        });
    }

    // Choose 7 Hero Rooms (`m.rooms`) & 14 Interactive Doors (`m.doors`) from verified buildings with >= 2 cardinal doors!
    let mut hero_chosen: Vec<(usize, String, [usize; 2])> = Vec::new(); // (vb_idx, label, [op0, op1])
    let pick_two_cardinal = |vb: &ValidBuilding| -> Option<[usize; 2]> {
        let cards: Vec<usize> = vb
            .openings
            .iter()
            .enumerate()
            .filter(|(_, o)| o.cardinal_ok)
            .map(|(i, _)| i)
            .collect();
        if cards.len() < 2 {
            return None;
        }
        // Pick the pair that are farthest apart so closing either door leaves a great tactical flank route!
        let mut best = [cards[0], cards[1]];
        let mut best_d = -1.0f32;
        for a in 0..cards.len() {
            for b in (a + 1)..cards.len() {
                let pa = vb.openings[cards[a]].at;
                let pb = vb.openings[cards[b]].at;
                let d = (pa[0] - pb[0]).hypot(pa[1] - pb[1]);
                if d > best_d {
                    best_d = d;
                    best = [cards[a], cards[b]];
                }
            }
        }
        Some(best)
    };
    let landmarks = crate::raids::landmarks(&scene.name);
    let hero_specs=landmarks.unwrap_or(&[]);
    for &(hid,label) in hero_specs {
        if hero_chosen.len() >= 7 {
            break;
        }
        if let Some((vbi, vb)) = valid_buildings
            .iter()
            .enumerate()
            .find(|(_, vb)| {
                let b=&solved.buildings[vb.bi];
                b.site==Some(hid)
            })
        {
            if let Some(pair) = pick_two_cardinal(vb) {
                hero_chosen.push((vbi, label.to_string(), pair));
            }
        }
    }
    for (vbi, vb) in valid_buildings.iter().enumerate() {
        if hero_chosen.len() >= 7 {
            break;
        }
        if hero_chosen.iter().any(|(idx, _, _)| *idx == vbi) {
            continue;
        }
        if let Some(pair) = pick_two_cardinal(vb) {
            let b = &solved.buildings[vb.bi];
            hero_chosen.push((vbi, b.spec.label.to_string(), pair));
        }
    }

    let mut rooms: Vec<ExportRoom> = Vec::new();
    let mut doors: Vec<ExportDoor> = Vec::new();
    let mut door_positions: Vec<[f32; 2]> = Vec::new();
    for (ri, (vbi, label, pair)) in hero_chosen.iter().enumerate().take(7) {
        let vb = &valid_buildings[*vbi];
        let b = &solved.buildings[vb.bi];
        let rw = (b.world_bounds.x1 - b.world_bounds.x0).max(4.0);
        let rd = (b.world_bounds.z1 - b.world_bounds.z0).max(4.0);
        rooms.push(ExportRoom {
            x: b.world_bounds.cx,
            z: b.world_bounds.cz,
            w: rw,
            d: rd,
            h: b.style.story_height.max(3.4),
            name: label.clone(),
        });
        for &oi in pair {
            let op = &vb.openings[oi];
            // Span `gap + 0.14` so the closed sliding leaves seal flush into the wall jambs!
            let dw = op.gap + 0.14;
            doors.push(ExportDoor {
                x: op.at[0],
                z: op.at[1],
                room: ri as i32,
                crosswise: op.crosswise,
                width: dw,
            });
            door_positions.push(op.at);
        }
    }
    // Safe minimum padding for brand-new/small Studio maps (< 7 buildings) so Dead Current's fixed room/door masks never go out of bounds!
    while rooms.len() < 7 {
        let ri = rooms.len();
        // Padding for the fixed-size protocol belongs in the unplayable
        // strip between the mainland and reserved upper levels.
        let px = 291.0 + ri as f32 * 6.0;
        let pz = 0.;
        rooms.push(ExportRoom {
            x: px,
            z: pz,
            w: 4.0,
            d: 4.0,
            h: 3.4,
            name: format!("Sector {}", ri + 1),
        });
        for side in [-1.0f32, 1.0] {
            doors.push(ExportDoor {
                x: px + side * 1.8,
                z: pz,
                room: ri as i32,
                crosswise: true,
                width: 2.2,
            });
            door_positions.push([px + side * 1.8, pz]);
        }
    }

    // The wire budget is 14 motors. A pair of perimeter gates replaces
    // both leaves of the last room. Its ordinary doorways remain walkable.
    // An edited checkpoint that fails the hardware/clearance test remains
    // an open passage and cannot create an invisible collider in a street.
    let mut available=doors.len();
    for wall in &urban.resolved_walls {
        if wall.wall_type!="checkpoint" || available==0 {continue}
        let dx=wall.bx-wall.ax;
        let dz=wall.bz-wall.az;
        let at=[(wall.ax+wall.bx)*0.5,(wall.az+wall.bz)*0.5];
        let len=dx.hypot(dz);
        if dx.abs().min(dz.abs())>0.01 || !(2.4..=5.2).contains(&len) {continue}
        let n=if dx.abs()>dz.abs(){[0.,1.]}else{[1.,0.]};
        if !is_clear_seg([at[0]-n[0],at[1]-n[1]],[at[0]+n[0],at[1]+n[1]],0.54){continue}
        available-=1;
        door_positions[available]=at;
        doors[available]=ExportDoor{x:at[0],z:at[1],room:(available/2) as i32,
            crosswise:dz.abs()>dx.abs(),width:len-0.22};
    }

    // Emit verified connected `m.interiors`, `m.thresholds`, `m.workplaces`!
    let mut interiors: Vec<ExportInterior> = Vec::new();
    let mut thresholds: Vec<ExportThreshold> = Vec::new();
    let mut workplaces: Vec<[f32; 2]> = Vec::new();
    for vb in &valid_buildings {
        let first_t = thresholds.len() as i32;
        let first_w = workplaces.len() as i32;
        for op in &vb.openings {
            let gate_idx = door_positions
                .iter()
                .position(|d| (d[0] - op.at[0]).hypot(d[1] - op.at[1]) < 0.01)
                .map(|g| g as i32)
                .unwrap_or(-1);
            thresholds.push(ExportThreshold {
                ax: op.at[0],
                az: op.at[1],
                ox: op.out[0],
                oz: op.out[1],
                width: op.width,
                gate: gate_idx,
            });
        }
        for &wpt in &vb.workplaces {
            workplaces.push(wpt);
        }
        let b=&solved.buildings[vb.bi];
        let columns=(b.bounds.w/CELL_SIZE).round() as usize;
        let rows=(b.bounds.d/CELL_SIZE).round() as usize;
        let mut finishes=vec![0;columns*rows];
        let levels=crate::stairs::levels(b);
        let mut upper=vec![0;columns*rows*levels.saturating_sub(1) as usize];
        for cell in &b.cells {
            let x=cell.gx-(b.bounds.x0/CELL_SIZE).round() as i32;
            let z=cell.gz-(b.bounds.z0/CELL_SIZE).round() as i32;
            let index=z as usize*columns+x as usize;
            finishes[index]=crate::rooms::finishes::surface(b,cell,0).1 as u8;
            for level in 1..levels.min(cell.floors) {
                upper[(level-1) as usize*finishes.len()+index]=crate::rooms::finishes::surface(b,cell,level).1 as u8;
            }
        }
        interiors.push(ExportInterior {
            columns,
            finishes,
            story:b.style.story_height,
            upper,
            first: first_t,
            doors: vb.openings.len() as i32,
            job: first_w,
            jobs: vb.workplaces.len() as i32,
            cx: vb.centre[0],
            cz: vb.centre[1],
            w: vb.hw,
            d: vb.hd,
            s: vb.s_ang,
            c: vb.c_ang,
            ceiling: vb.ceiling,
            slabs: occupied(vb.bi).into_iter().flat_map(|lot|lot.solids.iter())
                .map(|r|[r.c.x,r.c.y,r.half.x,r.half.y]).collect(),
        });
    }

    // -------------------------------------------------------------------------
    // D. Hemisphere-Ordered Spawns (0..2 North z<0, 3..5 South z>0), Walkable Approaches, Exits (0..1 N, 2..3 S)
    // -------------------------------------------------------------------------
    let pick_hemisphere_pts = |want_south: bool, seeds: &[[f32; 2]], count: usize, min_sep: f32, r: f32| -> Vec<[f32; 2]> {
        let mut out: Vec<[f32; 2]> = Vec::new();
        let z_ok = |z: f32| if want_south { z > 10.0 } else { z < -10.0 };
        for &s in seeds {
            if out.len() >= count {
                break;
            }
            if let Some(pt) = find_near_opt(s[0], s[1], r, 14.0) {
                if z_ok(pt[1]) && out.iter().all(|q| (q[0] - pt[0]).hypot(q[1] - pt[1]) >= min_sep) {
                    out.push(pt);
                }
            }
        }
        // Fallback scan over road vertices in that hemisphere
        for rd in &net.roads {
            for &p in &rd.pts {
                if out.len() >= count {
                    break;
                }
                if !z_ok(p[1]) {
                    continue;
                }
                if let Some(pt) = find_near_opt(p[0], p[1], r, 8.0) {
                    if z_ok(pt[1]) && out.iter().all(|q| (q[0] - pt[0]).hypot(q[1] - pt[1]) >= min_sep) {
                        out.push(pt);
                    }
                }
            }
        }
        while out.len() < count {
            let z_hint = if want_south { 36.0 } else { -36.0 };
            let x_hint = (out.len() as f32 - 1.0) * 45.0;
            let pt = find_near(x_hint, z_hint, r, 35.0);
            out.push(pt);
        }
        out
    };

    let mut north_spawn_seeds: Vec<[f32; 2]> = Vec::new();
    let mut south_spawn_seeds: Vec<[f32; 2]> = Vec::new();
    for m in &scene.markers {
        if m.kind == "player_spawn" {
            if m.z < -8.0 {
                north_spawn_seeds.push([m.x, m.z]);
            } else if m.z > 8.0 {
                south_spawn_seeds.push([m.x, m.z]);
            }
        }
    }
    north_spawn_seeds.extend_from_slice(&[[-118.0, -68.0], [-52.0, -72.0], [92.0, -34.0], [42.0, -56.0]]);
    south_spawn_seeds.extend_from_slice(&[[-112.0, 48.0], [-52.0, 68.0], [98.0, 32.0], [44.0, 64.0]]);

    let mut spawn_pts = pick_hemisphere_pts(false, &north_spawn_seeds, 3, 28.0, 0.85);
    spawn_pts.extend(pick_hemisphere_pts(true, &south_spawn_seeds, 3, 28.0, 0.85));

    // Walkable inward approach vector (`> 1.5m` clear segment) for every spawn!
    let mut approach_pts: Vec<[f32; 2]> = Vec::with_capacity(6);
    for &sp in &spawn_pts {
        // The side of the insertion court with the dogleg is known.
        // Frame its gap, keeping two widths free around the approach.
        if let Some(m)=scene.markers.iter().find(|m| m.kind=="player_spawn"
            && (m.x-sp[0]).hypot(m.z-sp[1])<2. && matches!(m.label.as_str(),"East"|"West")) {
            let flip=if m.label=="East"{1.}else{-1.};
            let p=[m.x+flip*6.8,m.z-m.z.signum()*2.98];
            if is_clear_seg(sp,p,0.65) {
                approach_pts.push(p);
                continue
            }
        }
        let to_c = [-sp[0], -sp[1]];
        let to_l = to_c[0].hypot(to_c[1]).max(1.0);
        let base_ang = (to_c[1] / to_l).atan2(to_c[0] / to_l);
        let mut chosen = [sp[0] + to_c[0] / to_l * 3.2, sp[1] + to_c[1] / to_l * 3.2];
        for step_k in 0..24 {
            let sign = if step_k % 2 == 0 { 1.0 } else { -1.0 };
            let ang = base_ang + sign * ((step_k + 1) / 2) as f32 * (std::f32::consts::PI / 12.0);
            let cand = [sp[0] + ang.cos() * 3.2, sp[1] + ang.sin() * 3.2];
            if is_clear_seg(sp, cand, 0.52) {
                chosen = cand;
                break;
            }
        }
        approach_pts.push(chosen);
    }

    // Hemisphere-ordered Exits: 0..1 North (`z < 0`), 2..3 South (`z > 0`)
    let mut north_exit_seeds: Vec<([f32; 2], String)> = Vec::new();
    let mut south_exit_seeds: Vec<([f32; 2], String)> = Vec::new();
    for m in &scene.markers {
        if m.kind == "extract" {
            let short = m.label.split('(').next().unwrap_or(&m.label).trim().to_string();
            if m.z < -8.0 {
                north_exit_seeds.push(([m.x, m.z], short));
            } else {
                south_exit_seeds.push(([m.x, m.z], short));
            }
        }
    }
    north_exit_seeds.push(([-122.0, -70.0], "X1 Pine Tunnel Cut".into()));
    north_exit_seeds.push(([84.0, -38.0], "X3 Estuary Ferry Slip".into()));
    south_exit_seeds.push(([-106.0, 72.0], "X2 Old Sluice Underpass".into()));
    south_exit_seeds.push(([114.0, 26.0], "X4 East Freight Bunker".into()));

    // Keep the activation disc clear, leave room outside each gantry
    // foot, and frame the sign from the last six metres of the run-in.
    // A navigable centre alone can put the sign behind a fence.
    use crate::footprint::{EXIT_POST, EXIT_RUN, PREFERRED_GAP};
    let landing=|[x,z]:[f32;2]| {
        for ring in 0..=32 {
            let n=if ring==0 {1} else {ring*8};
            for step in 0..n {
                let angle=std::f32::consts::TAU*step as f32/n as f32;
                let r=ring as f32*0.5;
                let u=x+angle.cos()*r;
                let v=z+angle.sin()*r;
                if !is_reachable(u,v) || !is_clear(u,v,crate::footprint::EXIT_SPACE) ||
                    // A clear path may still run across a raised pavement.
                    // Leave the entire luminous edge on its own slab.
                    net.roads.iter().any(|r|r.pts.windows(2).any(|p|
                        pt_seg_dist(u,v,p[0][0],p[0][1],p[1][0],p[1][1])
                            < r.half_w+r.sidewalk_w+crate::footprint::EXIT_RADIUS+0.12
                    )) ||
                    (0..16).any(|k|{
                        let (s,c)=(k as f32*std::f32::consts::TAU/16.).sin_cos();
                        let (x,z)=(u+c*3.83,v+s*3.83);
                        in_any_water(x,z) || !is_reachable(x,z) ||
                            (floor_height_at(x,z)-floor_height_at(u,v)).abs()>0.356
                    }) ||
                    cover.iter().any(|b| {
                        let (dx,dz)=(u-b.x,v-b.z);
                        (dx*b.s-dz*b.c).abs()<b.w*0.5+1.5 && (dx*b.c+dz*b.s).abs()<b.d*0.5+1.5
                    }) { continue }
                let level=floor_height_at(u,v);
                // The posts are added by practicals after route generation.
                // Leave a continuous lane between them or beside them.
                if ![-EXIT_POST,EXIT_POST].iter().all(|dx| is_clear(u+dx,v,2.03) &&
                    (floor_height_at(u+dx,v)-level).abs()<0.29 &&
                    !net.roads.iter().any(|r| r.pts.windows(2).any(|p|
                        pt_seg_dist(u+dx,v,p[0][0],p[0][1],p[1][0],p[1][1])<PREFERRED_GAP*0.5+0.28
                    ))) {continue}
                if is_clear_seg([u,v],[u,v-v.signum()*EXIT_RUN],1.09) {return Some([u,v])}
            }
        }
        None
    };
    let mut exits: Vec<ExportExit> = Vec::new();
    let mut exit_pts: Vec<[f32; 2]> = Vec::new();
    for (want_south, list) in [(false, &north_exit_seeds), (true, &south_exit_seeds)] {
        let mut added = 0usize;
        let z_ok = |z: f32| if want_south { z > 10.0 } else { z < -10.0 };
        for (pos, label) in list {
            if added >= 2 {
                break;
            }
            if let Some(pt) = landing(*pos) {
                if z_ok(pt[1]) && exit_pts.iter().all(|q| (q[0] - pt[0]).hypot(q[1] - pt[1]) >= 25.0) {
                    let ey = floor_height_at(pt[0], pt[1]);
                    exits.push(ExportExit {
                        x: pt[0],
                        z: pt[1],
                        lx: pt[0],
                        ly: ey + 3.4,
                        lz: pt[1],
                        name: label.clone(),
                    });
                    exit_pts.push(pt);
                    added += 1;
                }
            }
        }
        while added < 2 {
            let fallback_pt = find_near(if added == 0 { -80.0 } else { 80.0 }, if want_south { 52.0 } else { -52.0 }, 0.85, 30.0);
            let ey = floor_height_at(fallback_pt[0], fallback_pt[1]);
            exits.push(ExportExit {
                x: fallback_pt[0],
                z: fallback_pt[1],
                lx: fallback_pt[0],
                ly: ey + 3.4,
                lz: fallback_pt[1],
                name: if want_south { "South Canal Gate" } else { "North Ridge Gate" }.into(),
            });
            exit_pts.push(fallback_pt);
            added += 1;
        }
    }

    let field=solved.highcross || solved.blackpine;
    if field {
        for &([x,z],turn,name) in crate::cordon::entries(solved.blackpine) {
            let (dx,dz)=(f32::from(turn)*std::f32::consts::PI/16.).sin_cos();
            let into=[x+dx*7.,z-dz*7.];
            assert!(is_reachable(x,z) && is_clear(x,z,0.6) && is_clear_seg([x,z],into,0.48),
                "Blocked entry at {name} ({x}, {z})");
            spawn_pts.push([x,z]);
            approach_pts.push(into);
        }
    }
    let stock=stock::sites(scene,solved,&rooms,&spawn_pts,&is_clear,&is_clear_seg,
        &is_reachable,&floor_height_at,&on_any_road_lane,&in_any_water);
    let mut all_sites=stock;
    let mut dead_drop_coords=Vec::new();
    let mut dead_drop_site_indices=Vec::new();
    for (i,site) in all_sites.iter().enumerate(){
        if site.name=="Dead drop"{
            dead_drop_site_indices.push(i);
            dead_drop_coords.push([site.sx,site.sy,site.sz]);
        }
    }
    // Older Studio scenes retain the historic fixed contract indices.
    // Reserve empty, buried points instead of inventing exposed field crates
    // in the middle of a shop. Production districts must supply real stock.
    if !crate::raids::is_raid(&scene.name) {
        while all_sites.len()<32 {
            let a=all_sites.len() as f32 * 2.39996;
            let p=find_near(18.*a.cos(),18.*a.sin(),0.5,24.);
            let y=floor_height_at(p[0],p[1]);
            dead_drop_site_indices.push(all_sites.len());
            dead_drop_coords.push([p[0], y, p[1]]);
            all_sites.push(ExportSite{ax:p[0],az:p[1],sx:p[0],sz:p[1],sy:y,name:"Dead drop".into(),
                pool:"Search",axis:0,level:0,shelf:0,first:0,vertices:0});
        }
    }

    // E. Militia posts, Hollow nests, visitor territories and entry lanes.
    // -------------------------------------------------------------------------
    let mut militia_pts: Vec<[f32; 2]> = Vec::new();
    let mut horror_pts: Vec<[f32; 2]> = Vec::new();
    for m in &scene.markers {
        if m.kind == "militia_zone" || m.kind == "roadblock" {
            militia_pts.push(find_near(m.x, m.z, 0.55, 10.0));
        } else if m.kind == "horror_zone" {
            horror_pts.push(find_near(m.x, m.z, 0.55, 10.0));
        }
    }
    let mut open_nodes: Vec<[f32; 2]> = Vec::new();
    for jc in &net.junctions {
        if let Some(p) = find_near_opt(jc.x, jc.z, 0.55, 8.0) {
            open_nodes.push(p);
        }
    }
    for vb in &valid_buildings {
        if let Some(op) = vb.openings.first() {
            open_nodes.push(op.outside);
        }
    }
    if open_nodes.is_empty() {
        open_nodes.push(main_seed);
    }

    let pick_clear_spread = |seeds: &[[f32; 2]], fallbacks: &[[f32; 2]], count: usize, min_sep: f32, avoid_spawns: bool| -> Vec<[f32; 2]> {
        let mut out: Vec<[f32; 2]> = Vec::new();
        for &p in seeds.iter().chain(fallbacks.iter()) {
            if out.len() >= count {
                break;
            }
            let c = find_near(p[0], p[1], 0.55, 10.0);
            let sep_ok = out.iter().all(|q| (q[0] - c[0]).hypot(q[1] - c[1]) >= min_sep);
            let sp_ok = !avoid_spawns || spawn_pts.iter().all(|s| (s[0] - c[0]).hypot(s[1] - c[1]) >= 22.0);
            if sep_ok && sp_ok {
                out.push(c);
            }
        }
        let mut k = 0usize;
        while out.len() < count {
            let base = fallbacks[k % fallbacks.len()];
            let ang = k as f32 * 1.618;
            let c = find_near(base[0] + ang.cos() * 4.5, base[1] + ang.sin() * 4.5, 0.55, 14.0);
            out.push(c);
            k += 1;
        }
        out
    };

    let watches_pts = pick_clear_spread(&militia_pts, &open_nodes, 16, 10.0, true);
    let homes_pts = pick_clear_spread(&horror_pts, &open_nodes, 16, 12.0, true);
    let mut nests_pts = pick_clear_spread(&horror_pts, &open_nodes, if field {15} else {12}, 14.0, true);
    let mut visits_pts = pick_clear_spread(&horror_pts, &open_nodes, 12, 14.0, true);
    // Independent raiders and clients share every surveyed entrance.
    // Older Studio recipes still have their own set of runner markers.
    let mut rivals_pts = if field {
        Vec::new()
    } else {
        let seeds: Vec<_> = scene.markers.iter().filter(|m| m.kind == "rival_spawn")
            .map(|m| [m.x,m.z]).collect();
        pick_clear_spread(&seeds, &open_nodes, 4, 24., true)
    };

    // -------------------------------------------------------------------------
    // F. 6 Crossings, 3 Phones, 2 Breakers, 1 Venn CRT, 16 Views, 12 Cameras, Unobstructed Street Routes
    // -------------------------------------------------------------------------
    let mut crossing_raw: [([f32; 2], f32); 6] = [
        ([4.0, -52.0], 4.2),   // Bridge C0 Footbridge
        ([1.0, -12.0], 7.8),   // Bridge C1 Spindle-Exchange
        ([-4.0, 24.0], 7.8),   // Bridge C2 Long Rd
        ([-9.0, 62.0], 6.4),   // Bridge C3 Old Sluice
        ([-78.0, -24.0], 7.6), // West Spine checkpoint
        ([74.0, 4.0], 7.6),    // East Station Ave checkpoint
    ];
    for (crossing,marker) in crossing_raw.iter_mut().zip(scene.markers.iter().filter(|m|m.kind=="crossing")) {
        *crossing=([marker.x,marker.z],5.2);
    }
    let mut crossing_pts = Vec::with_capacity(6);
    let mut crossing_ws = Vec::with_capacity(6);
    let mut crossing_posts = Vec::with_capacity(12);
    for &(cp, cw) in &crossing_raw {
        let mut p = find_near(cp[0], cp[1], 0.72, 10.0);
        // Span the carriageway perpendicular to the nearest lane. A second
        // street may meet this one, so check both verges before planting posts.
        let mut tangent=0.;
        let mut best=f32::INFINITY;
        let mut centre=p;
        let mut half=cw*0.5;
        for r in &net.roads{
            for seg in r.pts.windows(2){
                let ([x,z],[u,v])=(seg[0],seg[1]);
                let d=pt_seg_dist(p[0],p[1],x,z,u,v);
                if d<best && (v-z).hypot(u-x)>0.001 {
                    best=d;
                    tangent=(v-z).atan2(u-x);
                    let line=crate::footprint::Line::new(glam::vec2(x,z),glam::vec2(u,v));
                    centre=line.closest(glam::Vec2::from_array(p)).to_array();
                    half=r.half_w;
                }
            }
        }
        if best<=half && is_clear(centre[0],centre[1],0.72) && is_reachable(centre[0],centre[1]) {
            p=centre;
        }
        crossing_pts.push(p);
        let mut radius=half+0.35;
        let mut dir=[-tangent.sin(),tangent.cos()];
        let mut optimum=f32::INFINITY;
        for k in 0..13 {
            let turn=if k%2==0 {-(k as f32)*0.11}else{(k+1) as f32*0.11};
            let angle=tangent+turn;
            let (dx,dz)=(-angle.sin(),angle.cos());
            for index in 0..7 {
                let r=half+0.35+0.60*index as f32;
                let mut cost=turn.abs()*4.+(r-half)*0.6;
                if cost>=optimum {continue}
                for side in [-1.,1.]{
                    let (x,z)=(p[0]+side*dx*r,p[1]+side*dz*r);
                    // A bridge has a solid kerb above water. A slim post
                    // fits here even when the parapet is close behind it.
                    let deck=on_any_road_lane(x,z,0.48);
                    if !is_clear(x,z,if deck {0.18} else {0.79}) ||
                        (in_any_water(x,z) && !deck) {cost+=100.}
                    if on_any_road_lane(x,z,0.08) {cost+=6.}
                    if net.roads.iter().any(|road|road.pts.windows(2).any(|seg|
                        pt_seg_dist(x,z,seg[0][0],seg[0][1],seg[1][0],seg[1][1])<1.16)) {cost+=120.}
                }
                if cost<optimum {optimum=cost;radius=r;dir=[dx,dz]}
            }
        }
        crossing_ws.push(2.*radius-0.7);
        for side in [-1.,1.] {
            crossing_posts.push([p[0]+side*radius*dir[0],p[1]+side*radius*dir[1]]);
        }
    }

    // Helper for fixtures that require a clear reachable front stand point `pos + dir * dist`!
    let find_fixture_spot_dir = |seed: [f32; 2], dir: [f32; 2], stand_dist: f32, r: f32| -> [f32; 2] {
        for ring in 0..=36usize {
            let rad = ring as f32 * 0.65;
            let m = (ring * 12).max(1);
            for k in 0..m {
                let ang = k as f32 * std::f32::consts::TAU / m as f32;
                let px = seed[0] + rad * ang.cos();
                let pz = seed[1] + rad * ang.sin();
                let stand = [px + dir[0] * stand_dist, pz + dir[1] * stand_dist];
                if is_clear(px, pz, r)
                    && is_clear(stand[0], stand[1], r)
                    && is_reachable(stand[0], stand[1])
                    && is_clear_seg([px, pz], stand, 0.38)
                {
                    return [px, pz];
                }
            }
        }
        find_near(seed[0], seed[1], r, 20.0)
    };

    // Utility boxes belong to a working frontage. Keep the whole service
    // area clear of the phone user, other panels, pickups and traffic.
    let mut fitted: Vec<[f32;2]>=Vec::new();
    let mut wall_station = |seed:[f32;2],stand:f32,h:f32| {
        let reserved=|x:f32,z:f32,r:f32| on_any_road_lane(x,z,r)
            || fitted.iter().any(|[u,v]|(x-u).hypot(z-v)<3.6)
            || all_sites.iter().any(|a|(x-a.sx).hypot(z-a.sz)<1.4 || (x-a.ax).hypot(z-a.az)<1.);
        let f=practicals::beside_wall(solved,seed,stand,h,&is_clear,&is_reachable,&reserved)
            .unwrap_or_else(|| {
                let [px,pz]=find_fixture_spot_dir(seed,[0.,1.],stand,0.68);
                ExportFixture {px,pz,fx:0.,fz:1.,h}
            });
        fitted.push([f.px,f.pz]);
        f
    };
    let [north,exchange,night,first,second]=if solved.blackpine {
        [[-125.,-218.],[36.,-83.],[-193.,332.],[88.,-136.],[149.,286.]]
    }else if solved.highcross {
        [[20.,-296.],[-42.,3.],[-45.,144.],[-57.,-94.],[142.,205.]]
    }else{
        [[-42.,-46.],[34.,-16.],[-32.,32.],[-58.,-12.],[58.,12.]]
    };
    let phones=vec![wall_station(north,1.33,1.55),wall_station(exchange,1.33,1.55),
        wall_station(night,1.33,1.25)];
    let breakers=vec![wall_station(first,1.42,1.4),wall_station(second,1.42,1.4)];
    let mut receivers=Vec::new();
    for b in &solved.buildings {
        for p in b.interior_props.iter().filter(|p|matches!(p.asset_id,"television"|"display-wall")) {
            let (fx,fz)=p.angle.sin_cos();
            let (x,y,z)=if p.asset_id=="display-wall"{(0.,0.677,0.286)}else{(-0.067,0.34,0.352)};
            let px=p.wx+(z*fx+x*fz)*p.scale;
            let pz=p.wz+(z*fz-x*fx)*p.scale;
            receivers.push(ExportFixture{px,pz,fx,fz,h:b.base_y+p.y+y*p.scale-floor_height_at(px,pz)});
        }
    }
    // Keep a clear listening point first for the close-up inspection camera.
    receivers.sort_by_key(|p|!is_clear(p.px+p.fx*0.72,p.pz+p.fz*0.72,0.40));

    // Path Segments (all roads & bridges for accurate footsteps & rain puddles!)
    let mut path_segments: Vec<ExportPathSeg> = Vec::new();
    let mut routes: Vec<ExportEdge> = Vec::new();
    for r in &net.roads {
        let kind = if r.is_pavement_band {
            3
        } else if r.is_tarmac {
            1
        } else {
            2
        };
        for i in 1..r.pts.len() {
            let a = r.pts[i - 1];
            let b = r.pts[i];
            let len = (b[0] - a[0]).hypot(b[1] - a[1]);
            if len < 0.2 {
                continue;
            }
            path_segments.push(ExportPathSeg {
                x: a[0],
                z: a[1],
                end_x: b[0],
                end_z: b[1],
                r: r.half_w + 0.6,
                kind,
            });
        }
        // Sample clear unobstructed main street spans (~3-8m chunks) for `auditStreets`!
        if r.is_tarmac && r.pts.len() >= 2 {
            let mut anchor = r.pts[0];
            for &pt in r.pts.iter().skip(1) {
                let d = (pt[0] - anchor[0]).hypot(pt[1] - anchor[1]);
                if d >= 3.5 {
                    if is_clear_seg(anchor, pt, 0.58) && is_reachable(anchor[0], anchor[1]) && is_reachable(pt[0], pt[1]) {
                        routes.push(ExportEdge {
                            ax: anchor[0],
                            az: anchor[1],
                            bx: pt[0],
                            bz: pt[1],
                        });
                    }
                    anchor = pt;
                }
            }
        }
    }

    // 12 Verified F5 Tour Cameras (paired directly with verified connected building thresholds!)
    let mut cameras: Vec<ExportCamera> = Vec::new();
    let cam_count = valid_buildings.len().min(12);
    for k in 0..cam_count {
        let sample = &valid_buildings[k * valid_buildings.len() / cam_count];
        let (vb, op) = if solved.highcross || solved.blackpine {
            let (key, [x, z]) = if solved.blackpine {crate::blackpine::VISITS[k]}else{crate::highcross::VISITS[k]};
            // A Studio edit can move the door or remove the lot.
            let v = valid_buildings.iter().find(|v| {
                solved.buildings[v.bi].occupant.is_some_and(|o| o.door_code() == key)
            }).unwrap_or(sample);
            let distance = |door: &ValidOpening| (door.at[0]-x).hypot(door.at[1]-z);
            let door = v.openings.iter().min_by(|a, b| distance(a).total_cmp(&distance(b))).unwrap();
            (v, door)
        } else {
            (sample, &sample.openings[0])
        };
        let b = &solved.buildings[vb.bi];
        let setbacks: &[f32] = if solved.highcross || solved.blackpine { &[6.4, 4.6, 3.25, 2.05, 1.45] } else { &[1.45] };
        let street_p = setbacks.iter().find_map(|&d| {
            let at = [op.at[0] + op.out[0] * d, op.at[1] + op.out[1] * d];
            (is_clear_seg(at, op.inside, 0.44) && is_reachable(at[0], at[1])).then_some(at)
        }).unwrap_or(op.outside);
        let inside_p = op.inside;
        let hdg = (inside_p[0] - street_p[0]).atan2(-(inside_p[1] - street_p[1]));
        let (place,room) = if let Some(o) = b.occupant.filter(|_| solved.highcross || solved.blackpine) {
            (format!("{}   /   {}",o.door_code(),o.floors[0].title),
             format!("{}   /   {}   /   Interior",o.door_code(),o.floors[0].title))
        } else {
            (b.spec.label.into(), b.id.clone())
        };
        cameras.push(ExportCamera {
            sx: street_p[0],
            sz: street_p[1],
            ix: inside_p[0],
            iz: inside_p[1],
            hdg,
            fac: hdg,
            place,
            room,
        });
    }

    // Survey locations come from the particular district. Approach each
    // major address from the street, then show the exits and issue bays.
    let mut views: Vec<ExportView> = Vec::new();
    let mut view=|p:[f32;2],target:[f32;2],name:&str|{
        let tag=format!("V{:02}",views.len()+1);
        views.push(ExportView{x:p[0],z:p[1],yaw:(target[0]-p[0]).atan2(p[1]-target[1]),
            pitch:-0.032,tag,name:name.to_owned()});
    };
    for r in rooms.iter().take(7) {
        let goal=[r.x,r.z];
        let mut best=None;
        let mut far=0.;
        if let Some(h)=interiors.iter().find(|h|(h.cx-r.x).hypot(h.cz-r.z)<0.5) {
            for t in &thresholds[h.first as usize..(h.first+h.doors) as usize] {
                let start=[t.ax+t.ox*0.8,t.az+t.oz*0.8];
                for d in [10.,8.,6.,4.,2.] {
                    let p=[t.ax+t.ox*d,t.az+t.oz*d];
                    if d>far && is_clear_seg(p,start,0.42) && is_reachable(p[0],p[1]) {
                        best=Some((p,[t.ax,t.az]));far=d;break
                    }
                }
            }
        }
        let (p,target)=best.unwrap_or_else(||(find_near(r.x,r.z+6.,0.58,16.),goal));
        view(p,target,&r.name);
    }
    for e in &exits {
        view(find_near(e.x,e.z-e.z.signum()*6.,0.62,12.),[e.x,e.z],&e.name);
    }
    for (k,f) in phones.iter().chain(breakers.iter()).enumerate(){
        let d=if k<3 {1.33}else{1.42};
        view([f.px+f.fx*d,f.pz+f.fz*d],[f.px,f.pz],
             ["North handset","Exchange line","Night phone","Power A","Power B"][k]);
    }

    // Navigation Aisles (`m.aisles`): populate doorway centers/sills, clear interior cell centers,
    // and road corridor waypoints so Dead Current's visibility-graph navmesh threads EVERY door & alley!
    let mut aisles_pts: Vec<[f32; 2]> = Vec::new();
    let mut push_aisle = |pt: [f32; 2]| {
        if is_clear(pt[0], pt[1], 0.40)
            && is_reachable(pt[0], pt[1])
            && aisles_pts.iter().all(|q| (q[0] - pt[0]).hypot(q[1] - pt[1]) >= 1.1)
        {
            aisles_pts.push(pt);
        }
    };
    for b in &solved.buildings {
        if b.structure.is_some() || b.spec.non_accessible {
            continue;
        }
        let cs = b.xform.angle.cos();
        let sn = b.xform.angle.sin();
        for e in &b.edges {
            if e.has_door || e.module == "roller_shutter" || e.has_stairs {
                let wp = local_to_world_xf(&b.xform, e.wx, e.wz);
                let mut wnx = e.dir.dx as f32 * cs + e.dir.dz as f32 * sn;
                let mut wnz = -e.dir.dx as f32 * sn + e.dir.dz as f32 * cs;
                let nl = wnx.hypot(wnz).max(1e-5);
                wnx /= nl;
                wnz /= nl;
                let at = [wp[0] - wnx * 0.14, wp[1] - wnz * 0.14];
                push_aisle([at[0] + wnx * 0.95, at[1] + wnz * 0.95]);
                push_aisle(at);
                push_aisle([at[0] - wnx * 0.95, at[1] - wnz * 0.95]);
            }
        }
        for c in &b.cells {
            let wp = local_to_world_xf(
                &b.xform,
                (c.gx as f32 + 0.5) * CELL_SIZE,
                (c.gz as f32 + 0.5) * CELL_SIZE,
            );
            push_aisle(wp);
        }
        // The backs of long work benches and island shelves can hide a
        // return from every cell centre. Seed the approach to each display
        // and the turns around its ends in the actual local frame.
        for prop in &b.interior_props {
            if crate::rooms::counter(prop.asset_id).is_none() &&
                !matches!(prop.asset_id,"warehouse-rack"|"crate"){continue}
            let r=crate::assets::size(prop.source,prop.asset_id,prop.bounds)
                .rect(glam::vec2(prop.wx,prop.wz),prop.angle,prop.scale);
            for k in [-1.,1.] {
                let p=r.c+r.front*(r.half.y+0.714)+r.side*k*(r.half.x+0.676);
                push_aisle(p.to_array());
            }
        }
        for p in b.partitions.iter().filter(|p|p.has_door){
            for k in [-1.,0.,1.] {
                push_aisle(local_to_world_xf(&b.xform,p.wx+p.dir.dx as f32*k*1.17,p.wz+p.dir.dz as f32*k*1.17));
            }
        }
    }
    for r in &net.roads {
        let mut last = [1e9f32, 1e9f32];
        for &pt in &r.pts {
            if (pt[0] - last[0]).hypot(pt[1] - last[1]) >= 5.5 {
                push_aisle(pt);
                last = pt;
            }
        }
    }

    let mut watches: Vec<ExportEdge> = Vec::with_capacity(watches_pts.len());
    for (wi, &wp) in watches_pts.iter().enumerate() {
        let look = watches_pts[(wi + 1) % watches_pts.len()];
        let dx = look[0] - wp[0];
        let dz = look[1] - wp[1];
        let l = dx.hypot(dz).max(1.0);
        watches.push(ExportEdge {
            ax: wp[0],
            az: wp[1],
            bx: wp[0] + dx / l * 14.0,
            bz: wp[1] + dz / l * 14.0,
        });
    }

    let haunts = if solved.blackpine {
        Some(&crate::blackpine::HAUNTS)
    } else if solved.highcross {
        Some(&crate::highcross::HAUNTS)
    } else {
        None
    };
    if let Some(points)=deployment::solve(&spawn_pts,&watches_pts,&nests_pts,&rivals_pts,
        haunts,
        &doors,&rooms,&crossing_posts,&phones,&breakers,&is_clear,&is_reachable,&is_clear_seg,
        |p| solved.buildings.iter().any(|b|point_inside_building(b,p[0],p[1],0.1))) {
        watches=points.posts;
        rivals_pts=points.rivals;
        nests_pts=points.nests;
        visits_pts=points.visits;
    } else if crate::raids::is_raid(&scene.name) {
        assert!(!field,"{} has insufficient patrol lanes",scene.name);
        eprintln!("{} has insufficient patrol lanes",scene.name);
    }
    if field {
        rivals_pts.clone_from(&spawn_pts);
    }
    let lifts = vec![ExportFixture { px: lift_anchor[0], pz: lift_anchor[1], fx: 0.0, fz: 1.0, h: 0.0 }];

    let mut crossings_arr = [[0.0f32; 2]; 6];
    let mut crossing_ws_arr = [6.0f32; 6];
    let mut crossing_posts_arr = [[0.0f32; 2]; 12];
    for i in 0..6 {
        crossings_arr[i] = crossing_pts[i];
        crossing_ws_arr[i] = crossing_ws[i];
    }
    for i in 0..12 {
        crossing_posts_arr[i] = crossing_posts[i];
    }

    // The game draws freight from the searchable stock. If a hand-edited
    // scene buries a case inside masonry, omit its obstruction too. The raid
    // bake independently requires a usable stand for every authored case.
    for (range,x,z) in case_hulls.into_iter().rev() {
        if !all_sites.iter().any(|p|p.pool=="Freight" && (p.sx-x).hypot(p.sz-z)<0.005) {
            blocks.drain(range);
        }
    }
    ExportedLayout {
        heights,
        blocks,
        trunks,
        bushes,
        foliage: Default::default(),
        cover,
        aisles: aisles_pts,
        rooms,
        doors,
        spawns: spawn_pts,
        approaches: approach_pts,
        homes: homes_pts,
        nests: nests_pts,
        rivals: rivals_pts,
        visits: visits_pts,
        watches,
        exits,
        lamps: vec![],
        streetlights: vec![],
        beams: vec![],
        sources: vec![],
        sites: all_sites,
        path_segments,
        crossings: crossings_arr,
        crossing_widths: crossing_ws_arr,
        crossing_posts: crossing_posts_arr,
        cameras,
        views,
        perimeter,
        routes,
        thresholds,
        stairs,
        stair_plans,
        interiors,
        workplaces,
        phones,
        breakers,
        lifts,
        receivers,
        panes,
        lift_anchor,
        dead_drop_site_indices,
        dead_drop_coords,
    }
}

// Match src/terrain.hpp. C++ samples the two triangles of the 2 m grid,
// including at wall centres, even when their heights differ across a block.
fn game_floor(heights:&[i16],x:f32,z:f32)->f32{
    let u=((x+512.)*0.5).clamp(0.,512.);
    let v=((z+512.)*0.5).clamp(0.,512.);
    let i=(u as usize).min(HEIGHT_SIDE-2);
    let j=(v as usize).min(HEIGHT_SIDE-2);
    let (dx,dz)=(u-i as f32,v-j as f32);
    let at=j*HEIGHT_SIDE+i;
    let h=|idx|heights[at+idx] as f32/256.;
    let (a,b,c,d)=(h(0usize),h(1),h(HEIGHT_SIDE),h(HEIGHT_SIDE+1));
    if dx>=dz {a+(b-a)*dx+(d-b)*dz} else {a+(d-c)*dx+(c-a)*dz}
}

fn set_datum(blocks:&mut [CollBlock],heights:&[i16],datum:f32){
    for block in blocks{
        let change=datum-game_floor(heights,block.x,block.z);
        // Grounded colliders need a zero base for blocked() and the nav graph.
        if block.y==0. {block.h=(block.h+change).max(0.05)}else{block.y+=change}
    }
}


/// Use the actual binary serializer for cover tests against the C++ simulator.
pub fn write_probes(scene:&Scene,solved:&SolvedScene,verts:&[Vertex],path:&Path)->Result<usize,String>{
    let mut layout=build_exported_layout(scene,solved);
    practicals::install(scene,solved,&mut verts.to_vec(),&mut layout);
    let bytes=serialize_layout_bin(&layout);
    std::fs::write(path.with_extension("layout.bin"),bytes).map_err(|e|e.to_string())?;
    let probes=crate::cover::probes(solved);
    std::fs::write(path.with_extension("rays"),probes.as_bytes()).map_err(|e|e.to_string())?;
    Ok(probes.lines().count()*2)
}

// Small local-space plans for the interior guide. Metres and yaw follow
// Studio convention, with the origin at the corner of the ground slab.
// These records are in the review JSON only, never the runtime map.
fn room_plan(
    b: &SolvedBuilding,
    level: u32,
    f: crate::rooms::Floor,
    l: &ExportedLayout,
) -> serde_json::Value {
    use crate::rooms::{
        centre,
        windows::{face, Treatment},
        Axes,
    };
    use glam::{vec2, Vec2};
    use serde_json::json;
    let axes = Axes::new(b.bounds, b.street_dir);
    let local = |x, z| Vec2::from_array(crate::wfc_solver::world_to_local_xf(&b.xform, x, z));
    let small = |v: f32| (v * 1000.).round() / 1000.;
    let point = |p: Vec2| [small(p.x - b.bounds.x0), small(p.y - b.bounds.z0)];
    let rect = |r: crate::footprint::Rect| {
        let [x, z] = point(r.c);
        [
            x,
            z,
            small(r.half.x * 2.),
            small(r.half.y * 2.),
            small(r.front.x.atan2(r.front.y)),
        ]
    };
    let mut kit = Vec::new();
    let mut models = Vec::new();
    if level == 0 {
        for a in &b.interior_props {
            let m = crate::assets::size(a.source, a.asset_id, a.bounds);
            let r = m.rect(local(a.wx, a.wz), a.angle - b.xform.angle, a.scale);
            kit.push(rect(r));
            models.push(a.asset_id);
        }
    } else {
        for a in b
            .upstairs
            .iter()
            .filter(|a| a.level == level)
            .filter_map(|a| a.fixture)
        {
            kit.push(rect(a.rect));
            models.push(a.id);
        }
    }
    if let Some(o) = b.occupant.filter(|o| o.id.starts_with("highcross_")) {
        for (name, footprint) in crate::highcross::floor_kit(o.door_code(), level) {
            kit.push(footprint);
            models.push(name);
        }
    }
    if let Some(o)=b.occupant.filter(|o|o.id.starts_with("blackpine_")) {
        for (name,footprint) in crate::blackpine::floor_kit(o.door_code(),level) {
            kit.push(footprint);
            models.push(name);
        }
    }
    let cells = b
        .cells
        .iter()
        .filter(|c| c.floors > level)
        .map(|c| {
            let p = centre(c.gx, c.gz);
            let [x, z] = point(p);
            [x, z, if f.rear(axes, p) { 1. } else { 0. }]
        })
        .collect::<Vec<_>>();
    let mut walls = Vec::new();
    let mut leaves = Vec::new();
    if level == 0 {
        for p in &b.partitions {
            if p.has_door {
                leaves.push(rect(crate::footprint::open_leaf(p)));
            }
            let gap = if p.has_door { p.door_width } else { 0. };
            walls.push(json!([
                point(vec2(p.wx, p.wz)),
                [p.dir.dx, p.dir.dz],
                small(gap)
            ]));
        }
    }
    let mut borders = Vec::new();
    for (i, e) in b.edges.iter().enumerate().filter(|(_, e)| e.floors > level) {
        let bay = crate::rooms::windows::bay(b, i, level);
        let (kind, width) = match bay {
            Some(w) if w.treatment == Treatment::Glass => ("glass", w.width),
            Some(w) if w.treatment == Treatment::Boards => ("boards", w.width),
            Some(w) if w.treatment == Treatment::Panel => ("print", 1.),
            _ if level == 0 && e.module == "roller_shutter" => ("door", 2.28),
            _ if level == 0 && e.has_door => ("door", e.door_width),
            _ => ("wall", 0.),
        };
        borders.push(json!([
            point(vec2(e.wx, e.wz)),
            face(e).to_array(),
            kind,
            small(width)
        ]));
    }
    let stock = l
        .sites
        .iter()
        .enumerate()
        .filter_map(|(i, s)| {
            if s.level as u32 != level {
                return None;
            }
            let p = local(s.sx, s.sz);
            if !b
                .cells
                .iter()
                .any(|c| c.floors > level && (p - centre(c.gx, c.gz)).abs().max_element() < 1.5)
            {
                return None;
            }
            Some(json!([i, point(p), point(local(s.ax, s.az))]))
        })
        .collect::<Vec<_>>();
    let count = |t| {
        b.windows
            .iter()
            .filter(|w| w.level == level && w.treatment == t)
            .count()
    };
    let mut equipment = if level == 0 {
        b.workstation.into_iter().map(rect).collect::<Vec<_>>()
    } else {
        crate::mesh_builder::spinning_floor(b)
            .into_iter()
            .map(rect)
            .collect()
    };
    if b.id.starts_with("highcross_") {
        equipment.extend(crate::highcross::plant(b,level).map(|r|r.map(small)));
    }
    json!({"title":f.title,"front":format!("{:?}",f.front),"back":format!("{:?}",f.back),
        "layout":format!("{:?}",f.plan),"models":models,"glass":count(Treatment::Glass),
        "boards":count(Treatment::Boards),"prints":count(Treatment::Panel),
        "size":[b.bounds.w,b.bounds.d],"cells":cells,"kit":kit,"walls":walls,"leaves":leaves,"edges":borders,
        "stair":b.stairs.map(rect),"stock":stock,"equipment":equipment,
        "circulation":b.stair_plan.as_ref().map(|p|json!({
            "form":format!("{:?}",p.form),"use":format!("{:?}",p.usage),"risers":p.risers,
            "lift":p.lift.map(|l|json!({"kind":format!("{:?}",l.kind),
                "shaft":rect(l.shaft),"lobby":rect(l.lobby),"door":l.door})),
            "landing":p.landing,"departure":point(p.departure()),
            "arrivals":p.arrivals().map(point).collect::<Vec<_>>(),
            "reserve":p.reserve.iter().copied().map(rect).collect::<Vec<_>>(),
            "holes":p.holes.iter().copied().map(rect).collect::<Vec<_>>(),
            "runs":p.runs.iter().map(|r|json!([point(p.frame.to_world(r.a)),point(p.frame.to_world(r.b)),r.width,r.lo,r.hi])).collect::<Vec<_>>(),
            "guards":p.edges.iter().map(|e|json!([point(p.frame.to_world(e.a)),point(p.frame.to_world(e.b)),e.kind.gate()])).collect::<Vec<_>>()
        }))})
}

fn stock_rows(l: &ExportedLayout) -> Vec<serde_json::Value> {
    l.sites.iter().map(|a| serde_json::json!([
        a.sx, a.sz, a.pool, a.name, a.ax, a.az, a.sy, a.level, a.shelf
    ])).collect()
}

/// The mesh pass only sees Studio's placeholder boxes. Keep the actual
/// searchable containers and the loose item pools separate from those.
pub(crate) fn catalogue_layout(scene: &Scene, s: &SolvedScene) -> (Vec<serde_json::Value>, Vec<Vec<serde_json::Value>>) {
    let layout = build_exported_layout(scene, s);
    let rooms = s.buildings.iter().map(|b| {
        b.occupant.into_iter().flat_map(|o| o.floors.iter().enumerate())
            .map(|(level, &floor)| room_plan(b, level as u32, floor, &layout)).collect()
    }).collect();
    (stock_rows(&layout), rooms)
}

/// One coordinate source for the interactive atlas, native and browser builds.
/// Capture the final snapped positions, never the original design markers.
fn write_atlas(out:&Path,scene:&Scene,s:&SolvedScene,l:&ExportedLayout,i:usize,plots:Option<&plots::Plots>)->Result<(),String>{
    use serde_json::json;
    let key=["Y","B","M","H","P"][i];
    if l.visits==l.nests || l.watches.len()!=16 {
        return Err(format!("{} lacks separated patrols, nests and haunts",scene.name));
    }
    use crate::footprint::freight;
    let cases=s.buildings.iter().flat_map(|b|&b.interior_props)
        .filter(|p|freight(p.asset_id)).map(|p|(p.wx,p.wz))
        .chain(s.urban.auto_props.iter().filter(|p|freight(p.asset_id)).map(|p|(p.x,p.z)))
        .chain(scene.props.iter().filter(|p|freight(&p.asset_id)).map(|p|(p.x,p.z)));
    for (x,z) in cases {
        if l.sites.iter().filter(|p|p.pool=="Freight" && (p.sx-x).hypot(p.sz-z)<0.005).count()!=1 {
            return Err(format!("{} needs a single searchable case at ({x:.2}, {z:.2})",scene.name))
        }
    }
    let binary_doors=l.doors.iter().filter(|d|d.width>3.6).count();
    let entry_names=if s.highcross || s.blackpine {crate::cordon::entry_names(s.blackpine)} else {Vec::new()};
    let expected=if entry_names.is_empty(){6}else{entry_names.len()};
    if l.rooms.iter().any(|r| r.x.abs()>if s.blackpine {320.} else if s.highcross {300.} else {210.}) || binary_doors!=2 ||
            l.spawns.len()!=expected || l.approaches.len()!=expected || l.exits.len()!=4 || l.doors.len()!=14 {
        return Err(format!("{} lacks playable gates or markers ({} checkpoints)",scene.name,binary_doors));
    }
    for (slot,(_,name)) in crate::raids::landmarks(&scene.name).unwrap().iter().enumerate(){
        let room=&l.rooms[slot];
        if room.name!=*name {return Err(format!("Expected {name}, got {}",room.name))}
        if slot<2 {
            let site=&l.sites[slot];
            if (site.sx-room.x).abs()>room.w*0.5 || (site.sz-room.z).abs()>room.d*0.5 {
                return Err(format!("Missing contract in {name}"))
            }
        }
    }
    let mut lots=Vec::new();
    for footprint in crate::footprint::Footprint::all(&s.buildings) {
        let b=&s.buildings[footprint.index];
        let x=b.world_bounds.cx;
        let z=b.world_bounds.cz;
        let inside=l.interiors.iter().find(|r|(r.cx-x).hypot(r.cz-z)<0.5);
        let doors=inside.map(|h|l.thresholds[h.first as usize..(h.first+h.doors) as usize].iter()
            .map(|t|[t.ax,t.az,t.width,t.gate as f32,t.ox,t.oz]).collect::<Vec<_>>()).unwrap_or_default();
        if s.highcross || s.blackpine {
            if let Some(o) = b.occupant {
                if doors.len() < 2 {
                    return Err(format!(
                        "{} lost its connected entrances at {}",
                        scene.name, o.address
                    ));
                }
                if o.floors.len() > 1 && b.stair_plan.is_none() {
                    return Err(format!("Missing stair plan at {}", o.address));
                }
            }
        }
        // A named site can also be a regular, unshuttered interior. Require
        // the same connected entrances and a reason to visit it in either case.
        if let Some(key) = b.spec.landmark {
            if doors.len() < 2 {
                return Err(format!("{} needs two connected entrances at {key}",scene.name));
            }
            if !l.sites.iter().any(|p| footprint.contains(glam::vec2(p.sx,p.sz),0.)) {
                return Err(format!("{} needs searchable stock at {key}",scene.name));
            }
        }
        let room=l.rooms.iter().position(|r|(r.x-x).hypot(r.z-z)<0.5);
        let name=if let Some(slot)=room{&l.rooms[slot].name}
            else if (s.highcross || s.blackpine) && b.occupant.is_some(){b.occupant.unwrap().floors[0].title}
            else if !b.style.sign_text.is_empty(){&b.style.sign_text}
            else{b.spec.label};
        // Camera scouts use the same operator side as the fitted room.
        let station=b.workstation.map(|m|{
            let [x,z]=local_to_world_xf(&b.xform,m.c.x,m.c.y);
            [x,z,m.front.x.atan2(m.front.y)+b.xform.angle,m.half.x,m.half.y]
        });
        let floors=b.occupant.map(|o|o.floors.iter().enumerate().map(|(level,&f)|
            room_plan(b,level as u32,f,l)
        ).collect::<Vec<_>>());
        lots.push(json!({"id":b.id,"address":b.occupant.map(|o|o.door_code()),"floors":floors,"name":name,"room":room,"kind":b.spec.id,"landmark":b.spec.landmark,"station":station,
            "x":x,"z":z,"stories":b.style.max_floors,"doors":doors,
            "plan":footprint.outer.corners().map(|p|p.to_array()),
            "solids":footprint.solids.iter().map(|r|[r.c.x,r.c.y,r.half.x*2.,r.half.y*2.]).collect::<Vec<_>>()}));
    }
    let fixtures=|list:&[ExportFixture]|list.iter().map(|p|
        json!([p.px,p.pz,p.fx,p.fz,p.h])).collect::<Vec<_>>();
    let props=s.urban.auto_props.iter().map(|p|json!([p.x,p.z,p.angle,p.asset_id,p.scale,p.kind]))
        .chain(scene.props.iter().map(|p|json!([p.x,p.z,p.angle,p.asset_id,p.scale,p.source])))
        .collect::<Vec<_>>();
    let mut data=json!({"key":key,"name":crate::raids::ROTATION[i].1,"slug":scene.name,
        "bounds":crate::vista_builder::perimeter(s),
        "perimeter":l.perimeter.iter().map(|e|[e.ax,e.az]).collect::<Vec<_>>(),
        "lots":lots,"entryNames":entry_names,"spawns":l.spawns,"approaches":l.approaches,"crossings":l.crossings,
        "exits":l.exits.iter().map(|e|json!([e.x,e.z,e.name])).collect::<Vec<_>>(),
        "walls":s.urban.resolved_walls.iter().map(|w|json!([w.ax,w.az,w.bx,w.bz,w.wall_type])).collect::<Vec<_>>(),
        "ground":scene.strokes,"homes":l.homes,"nests":l.nests,"rivals":l.rivals,"visits":l.visits,
        "props":props,"phones":fixtures(&l.phones),"breakers":fixtures(&l.breakers),
        "streetLamps":s.urban.street_lamps.iter().map(|p|[p.x,p.z]).collect::<Vec<_>>(),
        "windows":l.panes.iter().map(|p|json!([p.centre,p.normal,p.sill,p.width,p.height])).collect::<Vec<_>>(),
        "tvs":fixtures(&l.receivers),"lift":l.lift_anchor,"liftButtons":fixtures(&l.lifts),
        "sidings":scene.markers.iter().filter(|m|m.kind=="siding").map(|m|[m.x,m.z]).collect::<Vec<_>>(),
        "doors":l.doors.iter().map(|d|json!([d.x,d.z,d.width,d.crosswise])).collect::<Vec<_>>(),
        "stairs":l.stairs.iter().map(|&([x,z],dir,_,_,n,_)|json!([x,z,n,dir])).collect::<Vec<_>>(),
        "stock":stock_rows(l),
        "posts":l.watches.iter().map(|w|[w.ax,w.az,w.bx,w.bz]).collect::<Vec<_>>(),
        "routes":l.routes.iter().map(|r|[r.ax,r.az,r.bx,r.bz]).collect::<Vec<_>>(),
        "views":l.views.iter().map(|v|json!([v.x,v.z,v.yaw,v.pitch,v.tag,v.name])).collect::<Vec<_>>()
    });
    if s.highcross || s.blackpine {
        data["compounds"]=json!(crate::compounds::survey(s.blackpine));
        data["canopy"]=json!(crate::compounds::canopy(s.blackpine));
    }
    if s.highcross {
        data["podiums"]=json!(crate::highcross::podiums());
    }else if s.blackpine {
        data["works"]=crate::blackpine::survey();
    }
    if let Some(plots)=plots { data["grounds"]=plots.atlas.clone(); }
    std::fs::write(out.join(format!("{key}.json")),data.to_string()).map_err(|e|e.to_string())
}
