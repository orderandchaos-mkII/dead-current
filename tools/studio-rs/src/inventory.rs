//! Offline source for design/maps/catalogue. Observe the same mesh pass as
//! Studio so procedural furniture, upper floors and substituted props count
//! once. No survey or preview buffers are allocated on a normal export.
use crate::{
    assets::{self, AssetLibrary},
    catalogue,
    mesh_builder::{self, MeshStream},
    raids, stairs, wfc_solver,
};
use serde_json::{json, Value};
use std::{collections::BTreeMap, fs, io::Write, path::Path};

fn brushes() -> Value {
    let buildings: Vec<_> = catalogue::all_building_specs()
        .iter()
        .map(|b| {
            let features: Vec<_> = [
                (b.shopfront, "Shopfront"),
                (b.has_forecourt, "Forecourt"),
                (b.has_shutters, "Shutters"),
                (b.has_balcony, "Balcony"),
                (b.has_smokestack, "Smokestack"),
                (b.verandah, "Verandah"),
                (b.non_accessible, "Exterior only"),
                (b.landmark.is_some(), "Landmark"),
            ]
            .into_iter()
            .filter_map(|(enabled, name)| enabled.then_some(name))
            .collect();
            json!({"id":b.key(),"title":b.label,"group":b.group,"plan":b.id,
            "color":b.color,"cladding":b.cladding,"paint":b.paint,"trim":b.trim,
            "roof":b.roof,"floors":b.floors,"height":b.story_height,
            "features":features,"rooms":[b.room_front,b.room_rear],"structure":b.is_structure})
        })
        .collect();
    let walls:Vec<_> = catalogue::all_wall_specs().iter().map(|w|json!({
        "id":w.id,"title":w.label,"group":w.category,"height":w.height,"thickness":w.thickness,
        "material":w.mat_id,"color":w.swatch,"posts":w.posts,"gate":w.is_gate
    })).collect();
    let ground: Vec<_> = catalogue::all_ground_specs()
        .iter()
        .map(|g| {
            json!({
                "id":g.id,"title":g.label,"width":g.width,"color":g.color,"road":g.road,
                "markings":g.markings,"water":g.water,"lot":g.lot_kind
            })
        })
        .collect();
    json!({"building":buildings,"wall":walls,"ground":ground})
}

// Show recipes that do not have a live example without adding their study
// lots to the district totals. Wall specimens are one level 4 m run.
fn specimens(
    dir: &Path,
    examples: &BTreeMap<&str, usize>,
) -> Result<(), Box<dyn std::error::Error>> {
    for w in catalogue::all_wall_specs() {
        let mut s = MeshStream::with_capacity(1024);
        mesh_builder::build_wall_span_single(&mut s, -2., 0., 2., 0., 0., 0., w.id, None, None);
        fs::write(
            dir.join(format!("wall-{}.bin", w.id)),
            bytemuck::cast_slice(&s.verts),
        )?;
    }
    for spec in catalogue::all_building_specs() {
        let key = spec.key();
        if examples.contains_key(key) {
            continue;
        }
        let mut plan = crate::examples::Plan(crate::examples::make("catalogue"));
        let (w, d) = match key {
            "garden_shed" | "porch" | "home_garage" => (2, 2),
            "overhang" | "gangway" => (4, 1),
            "gas_station" => (6, 4),
            _ => (4, 4),
        };
        plan.shop(
            key,
            [0., 0.],
            [w, d, spec.floors as i32],
            0.,
            "",
            spec.sign_tone,
        );
        let solved = wfc_solver::solve_scene(&plan.0);
        let b = solved
            .buildings
            .iter()
            .find(|b| b.spec.key() == key)
            .ok_or_else(|| format!("No example generated for {key}"))?;
        let mut s = MeshStream::with_capacity(8192);
        mesh_builder::build_building(&mut s, b, &solved.terrain);
        fs::write(
            dir.join(format!("{key}.bin")),
            bytemuck::cast_slice(&s.verts),
        )?;
    }
    Ok(())
}

pub fn export(root: &Path, dir: &Path) -> Result<(), Box<dyn std::error::Error>> {
    fs::create_dir_all(dir)?;
    let pack = root.join("tools/studio-rs/assets/asset-pack.bin");
    let library = AssetLibrary::load_from_bin(&pack)?;
    let mut header = [0; 8];
    std::io::Read::read_exact(&mut fs::File::open(pack)?, &mut header)?;
    let packed = u32::from_le_bytes(header[4..].try_into()?) as usize;
    let mut raw = std::io::BufWriter::new(fs::File::create(dir.join("models.bin"))?);
    let mut models = vec![];
    for (index, m) in library.items.iter().enumerate() {
        let key = format!("{}:{}", m.source, m.id);
        if library.by_key.get(&key) != Some(&index) || m.verts.len() % 30 != 0 {
            return Err(format!("Duplicate key or malformed mesh: {key}").into());
        }
        let measured =
            assets::measured(&m.source, &m.id).ok_or_else(|| format!("Empty mesh: {key}"))?;
        let cover = assets::street_cover(&m.source, &m.id)
            .map(|c| json!({"boxes":c.boxes,"stairs":c.stairs}));
        models.push(
            json!({"key":key,"title":m.title,"group":m.group,"packed":index<packed,
            "triangles":m.verts.len()/30,"bounds":measured.bounds,"center":measured.center,
            "placementBounds":m.bounds,"cover":cover}),
        );
        raw.write_all(bytemuck::cast_slice(&m.verts))?;
    }
    raw.flush()?;

    let mut maps = vec![];
    // A shell is a parametric recipe. Retain one small, real example of
    // each brush for the contact sheet, independent of its district file.
    let mut examples = BTreeMap::new();
    for (name, title) in raids::ROTATION {
        let scene = raids::make(name);
        let solved = wfc_solver::solve_scene(&scene);
        let mut stream = MeshStream::with_capacity(340_000);
        stream.survey = Some(Box::default());
        let stream = mesh_builder::compose_scene(&scene, &solved, &library, stream);
        let survey = stream.survey.unwrap();
        if survey.shells.len() != solved.buildings.len() {
            return Err(format!("Missing building ranges for {name}").into());
        }
        let mut sites = vec![];
        let mut specimens_written = std::collections::BTreeSet::new();
        let mut fitted = vec![];
        for part in &survey.fittings {
            if specimens_written.insert(part.name) {
                let mesh = part.local_mesh(&stream.verts);
                fs::write(
                    dir.join(format!("fit-{}-{}.bin", name, part.name)),
                    bytemuck::cast_slice(&mesh),
                )?;
            }
            fitted.push(
                json!({"id":part.name,"address":part.address,"level":part.level,
                "triangles":part.range.len()/3,"transform":part.transform()}),
            );
        }
        for (idx, b) in solved.buildings.iter().enumerate() {
            let range = survey.shells[idx].clone();
            let key = b.spec.key();
            if !range.is_empty() && range.len() < *examples.get(key).unwrap_or(&usize::MAX) {
                examples.insert(key, range.len());
                fs::write(
                    dir.join(format!("{key}.bin")),
                    bytemuck::cast_slice(&stream.verts[range.clone()]),
                )?;
            }
            let floors: Vec<_> = b.occupant.map(|o|o.floors.iter().map(|f| json!({
                "title":f.title, "front":f.front.room(), "rear":f.back.room(), "plan":format!("{:?}",f.plan)
            })).collect()).unwrap_or_default();
            sites.push(
                json!({"id":b.id,"key":key,"site":b.site,"address":b.occupant.map(|o|o.address),
                "name":b.style.sign_text,"floors":floors,"levels":stairs::levels(b),
                "angle":b.xform.angle,"height":b.style.story_height,
                "corner":wfc_solver::local_to_world_xf(&b.xform,b.bounds.x0,b.bounds.z0),
                "point":[b.world_bounds.cx,b.base_y,b.world_bounds.cz],
                "size":[b.bounds.w,b.bounds.d],"triangles":range.len()/3}),
            );
        }
        for p in &survey.placements {
            if !library.by_key.contains_key(&p.key) {
                return Err(format!("{name} substituted a fallback box for {}", p.key).into());
            }
        }
        let mut walls = BTreeMap::new();
        for segment in &solved.urban.resolved_walls {
            *walls
                .entry(catalogue::wall_spec(&segment.wall_type).id)
                .or_insert(0) += 1;
        }
        let mut ground = BTreeMap::new();
        for stroke in &scene.strokes {
            *ground
                .entry(catalogue::ground_spec(&stroke.ground_type).id)
                .or_insert(0) += 1;
        }
        // Count generated features separately. A single bridge, for example,
        // contributes many structural members to both rendering and collision.
        use crate::bridges::Part;
        use crate::road_solver::JoinAssetKind;
        let urban = &solved.urban;
        let net = &solved.road_network;
        let joins = |kind| net.join_assets.iter().filter(|a| a.kind == kind).count();
        let members = crate::bridges::members(&solved, None);
        let pieces = |part| members.iter().filter(|a| a.part == part).count();
        let details = json!({
            "street_lamps": urban.street_lamps.len(),
            "telegraph_poles": urban.telegraph_poles.len(),
            "wall_terminals": urban.wall_terminals.len(),
            "overhead_wires": urban.overhead_wires.len(),
            "door_paths": urban.door_paths.len(),
            "wheel_stops": urban.wheel_stops.len(),
            "roadblocks": urban.roadblocks.len(),
            "bay_lines": urban.bay_lines.len(),
            "forecourt_crossovers": urban.forecourt_crossovers.len(),
            "alley_mouths": joins(JoinAssetKind::AlleySidewalkMouth),
            "driveways": joins(JoinAssetKind::DrivewayCrossover),
            "path_joins": joins(JoinAssetKind::PathIntersection),
            "end_caps": net.end_caps.len(),
            "junctions": net.junctions.len(),
            "crossings": net.junctions.iter().map(|j| j.crossings.len()).sum::<usize>(),
            "bridge_parapets": pieces(Part::Parapet),
            "bridge_piers": pieces(Part::Pier),
            "bridge_rails": pieces(Part::Rail),
            "bridge_posts": pieces(Part::Post),
            "bridge_beams": pieces(Part::Beam),
        });
        eprintln!(
            "{title}: {} mesh placements, {} sites",
            survey.placements.len(),
            sites.len()
        );
        drop(stream.verts);
        let directory = match name {
            "highcross" => crate::highcross::directory(),
            "blackpine" => crate::blackpine::directory(),
            _ => String::new(),
        };
        let (stock, plans) = crate::game_export::catalogue_layout(&scene, &solved);
        maps.push(
            json!({"id":name,"title":title,"placements":survey.placements,"sites":sites,
            "wall":walls,"ground":ground,"details":details,"directory":directory,"stock":stock,
            "plans":plans,"fitted":fitted}),
        );
    }
    specimens(dir, &examples)?;
    let mut output = std::io::BufWriter::new(fs::File::create(dir.join("inventory.json"))?);
    serde_json::to_writer(
        &mut output,
        &json!({"models":models,"maps":maps,"brushes":brushes()}),
    )?;
    output.flush()?;
    Ok(())
}
