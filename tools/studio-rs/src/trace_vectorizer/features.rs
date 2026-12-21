//! Assign a recognisable roof and sign to a few buildings after packing.
//! A variant retains the building's footprint, use, room rules and stock.
use super::{PlotLayout, PlotType, Scene, TraceGuidePreview};
use crate::catalogue::building_spec;
use crate::model::parse_key;
use std::collections::{HashMap, HashSet};

fn variations(base: &str, area: PlotType) -> &'static [&'static str] {
    use PlotType::*;
    match (base, area) {
        ("post_office", _) => &["relay_09"],
        ("workshop", WaterfrontDock) => &["pump_house", "red_sluice"],
        ("workshop", Industrial) => &["spindle_works"],
        ("warehouse", WaterfrontDock) => &["bonded_stores", "drain_works"],
        ("warehouse", Industrial) => &["tithe_barn"],
        ("lumber_mill", _) => &["saw_mill"],
        ("garage", WaterfrontDock) => &["ferry_shed"],
        ("house", ResidentialSuburban | ResidentialSemi | GatedCommunity) => &["pine_lodge"],
        ("church", _) => &["tide_chapel"],
        ("gas_station", _) => &["weighbridge"],
        ("pharmacy", _) => &["cold_bunker"],
        _ => &[],
    }
}

pub(super) fn guides(plan: &mut TraceGuidePreview) {
    let plots: HashMap<_, _> = plan.plots.iter().map(|p| (p.id, p)).collect();
    let mut order: Vec<_> = plan
        .buildings
        .iter()
        .enumerate()
        .filter_map(|(i, b)| {
            let plot = plots.get(&b.plot_id)?;
            let central = plot.layout == PlotLayout::CentralLandmark;
            if (plot.has_override && !central) || b.w_cells.min(b.d_cells) < 3 {
                return None;
            }
            Some((i, central, b.w_cells * b.d_cells))
        })
        .collect();
    order.sort_by_key(|&(_, central, area)| (!central, -area));
    let limit = plan.buildings.len().div_ceil(12);
    let mut chosen = HashSet::new();
    let mut sites: Vec<(usize, f32, f32)> = Vec::new();
    for (i, _, _) in order {
        let b = &mut plan.buildings[i];
        if sites
            .iter()
            .any(|&(id, x, z)| id == b.plot_id || (b.cx - x).hypot(b.cz - z) < 36.)
        {
            continue;
        }
        if let Some(&key) = variations(b.btype, b.plot_type)
            .iter()
            .find(|&&k| chosen.insert(k))
        {
            b.btype = key;
            sites.push((b.plot_id, b.cx, b.cz));
            if sites.len() >= limit {
                break;
            }
        }
    }
}

// A zone may be regenerated between two others with the same seed. The
// transform count alone is no longer a unique suffix after a deletion.
pub(super) fn next_id(scene: &Scene, seed: u32, offset: usize) -> String {
    let mut n = scene.transforms.len() + offset + 1;
    loop {
        let id = format!("az_{seed}_{n}");
        if !scene.transforms.contains_key(&id) && !scene.cells.values().any(|c| c.building_id == id) {
            return id;
        }
        n += 1;
    }
}

pub(super) fn zone(scene: &mut Scene, ids: &[String], area: PlotType) {
    if ids.is_empty() {
        return;
    }
    // Only promote newly generated buildings. Ties follow the packer's
    // order, independent of the temporary grid used to store the cells.
    let mut plots: HashMap<_, _> = ids
        .iter()
        .map(|s| (s.as_str(), (i32::MAX, i32::MAX, i32::MIN, i32::MIN, "")))
        .collect();
    let mut existing = HashSet::new();
    for (key, c) in &scene.cells {
        if let Some(entry) = plots.get_mut(c.building_id.as_str()) {
            if let Some((x, z)) = parse_key(key) {
                let (x0, z0, x1, z1, _) = *entry;
                *entry = (x0.min(x), z0.min(z), x1.max(x), z1.max(z), c.btype.as_str());
            }
        } else {
            existing.insert(c.btype.as_str());
        }
    }
    let choice = ids
        .iter()
        .enumerate()
        .filter_map(|(i, id)| {
            let (x0, z0, x1, z1, base) = plots[id.as_str()];
            if base.is_empty() || x1 - x0 < 2 || z1 - z0 < 2 {
                return None;
            }
            let &label = variations(base, area).iter().find(|&&k| !existing.contains(k))?;
            Some(((x1 - x0 + 1) * (z1 - z0 + 1), std::cmp::Reverse(i), label))
        })
        .max();
    if let Some((_, std::cmp::Reverse(i), label)) = choice {
        for cell in scene.cells.values_mut().filter(|c| c.building_id == ids[i]) {
            cell.btype = label.into();
        }
    }
}

// Explicit choices in the inspector become hand-authored buildings.
// The next fill will see their geometry and fit its new lots around them.
pub(crate) fn change_type(scene: &mut Scene, id: &str, key: &str) {
    for c in scene.cells.values_mut().filter(|c| c.building_id == id) {
        c.btype = key.into();
    }
    if building_spec(key).landmark.is_some() {
        for meta in scene.districts.iter_mut().filter_map(|d| d.zone_meta.as_mut()) {
            meta.generated_bids.retain(|bid| bid != id);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::examples::Plan;
    use crate::trace_vectorizer::{
        materialize_guides_to_scene, populate_painted_zone, regenerate_district_zone, TraceGuideBuilding,
        TraceGuidePlot, ZoneFillConfig,
    };
    use crate::wfc_solver::solve_scene;

    #[test]
    fn survey_scaling_follows_class_assignment() {
        use crate::trace_vectorizer::{fit_guides, TraceGuideRoad};
        let make = |ground, width_m| TraceGuideRoad {
            pts: vec![[0., 0.], [0., 50.]],
            width_m,
            ground,
            is_major: ground == "road_tarmac",
            name: String::new(),
        };
        let mut input = [
            make("road_tarmac", 13.),
            make("alley_lane", 5.),
            make("pavement", 7.),
        ];
        let mut scaled = input.clone();
        fit_guides(&mut input, 1.);
        fit_guides(&mut scaled, 1.25);
        assert_eq!(input[0].width_m, crate::streets::MAIN);
        assert_eq!(input[1].width_m, crate::streets::SERVICE);
        assert_eq!(input[2].width_m, crate::streets::WALK);
        assert!((input[0].radius() - 4.35).abs() < 0.001);
        assert!((input[2].radius() - 1.1).abs() < 0.001);
        assert_eq!(scaled[0].width_m, 7.8);
    }

    #[test]
    fn import_favours_a_central_site_and_preserves_the_room_class() {
        let mut preview = TraceGuidePreview::default();
        for i in 0..14 {
            let area = PlotType::WaterfrontDock;
            let x = 12. * i as f32;
            preview.plots.push(TraceGuidePlot {
                id: i,
                pts: vec![],
                cx: x,
                cz: 0.,
                area_m2: 324.,
                plot_type: area,
                layout: if i == 5 {
                    PlotLayout::CentralLandmark
                } else {
                    PlotLayout::Auto
                },
                effective_scale: 1.,
                target_count: None,
                packed_count: 1,
                max_fit_at_scale: 1,
                has_override: i == 0,
            });
            preview.buildings.push(TraceGuideBuilding {
                plot_id: i,
                plot_type: area,
                cx: x,
                cz: 0.,
                w_cells: if i == 1 { 2 } else { 3 },
                d_cells: 4,
                angle: 0.,
                corners: [[0.; 2]; 4],
                btype: "warehouse",
                floors: 1,
            });
        }
        guides(&mut preview);
        assert_eq!(preview.buildings[5].btype, "bonded_stores");
        assert_eq!(preview.buildings[2].btype, "drain_works");
        let (plan, _) = materialize_guides_to_scene(&preview, "Harbour", false);
        let mut copy: Scene = serde_json::from_str(&serde_json::to_string(&plan).unwrap()).unwrap();
        for seed in [0, 138] {
            copy.seed = seed;
            let world = solve_scene(&copy);
            assert_eq!(world.buildings.len(), 14);
            assert_eq!(
                world
                    .buildings
                    .iter()
                    .filter(|b| b.spec.landmark.is_some())
                    .count(),
                2
            );
            assert!(world.buildings.iter().all(|b| b.spec.id == "warehouse"));
            for b in world.buildings.iter().filter(|b| b.spec.landmark.is_some()) {
                assert_eq!(b.style.sign_text, b.spec.label);
                assert_eq!(b.style.paint, b.spec.paint);
            }
        }
    }

    #[test]
    fn a_hand_selected_site_survives_regenerating_its_neighbours() {
        let mut p = Plan(Scene::default());
        for z in [-45., 45.] {
            p.ground("road_tarmac", crate::streets::STREET, &[[-72., z], [72., z]]);
        }
        let plot_type = PlotType::Industrial;
        let (min_scale, max_scale) = plot_type.default_size_range_scale();
        let cfg = ZoneFillConfig {
            plot_type,
            min_scale,
            max_scale,
            seed: 41,
            ..Default::default()
        };
        let poly = [[-52., -34.], [54., -34.], [54., 34.], [-52., 34.]];
        let plan = &mut p.0;
        let initial = solve_scene(plan);
        let result = populate_painted_zone(plan, &initial, &poly, &cfg);
        assert!(result.buildings_added >= 2);
        let id = plan
            .cells
            .values()
            .find(|c| building_spec(&c.btype).landmark.is_some())
            .unwrap()
            .building_id
            .clone();
        change_type(plan, &id, "relay_09");
        let before = plan.transforms[&id].clone();
        let count = plan.cells.values().filter(|c| c.building_id == id).count();
        assert!(!plan.districts[0]
            .zone_meta
            .as_ref()
            .unwrap()
            .generated_bids
            .contains(&id));
        for _ in 0..2 {
            assert!(regenerate_district_zone(plan, 0).buildings_added > 0);
            let after = &plan.transforms[&id];
            assert_eq!(
                (before.ox, before.oz, before.angle),
                (after.ox, after.oz, after.angle)
            );
            assert_eq!(
                plan.cells
                    .values()
                    .filter(|c| c.building_id == id && c.btype == "relay_09")
                    .count(),
                count
            );
            assert!(!plan.districts[0]
                .zone_meta
                .as_ref()
                .unwrap()
                .generated_bids
                .contains(&id));
        }
    }
}
