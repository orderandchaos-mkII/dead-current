use super::{make, ROTATION};
use crate::catalogue::all_building_specs;
use crate::dressing::prop_box;
use crate::footprint::{exit_clearance, PREFERRED_GAP};
use crate::model::Scene;
use crate::streets;
use crate::wfc_solver::solve_scene;
use std::collections::BTreeSet;

#[test]
fn restored_sites_and_fitted_streets_survive_export() {
    let mut pending: BTreeSet<_> = all_building_specs().iter().filter_map(|s| s.landmark).collect();
    assert_eq!(pending.len(), 13);
    for (district, _) in ROTATION {
        let mut plan: Scene = serde_json::from_slice(&serde_json::to_vec(&make(district)).unwrap()).unwrap();
        assert_eq!(streets::tighten(&mut plan), 0);
        let world = solve_scene(&plan);
        let roads = &world.road_network.roads;
        assert!(roads
            .iter()
            .all(|r| !r.is_tarmac || r.half_w <= streets::MAIN * 0.5 && r.sidewalk_w <= streets::SIDEWALK));
        for b in &world.buildings {
            let Some(key) = b.spec.landmark else { continue };
            assert!(pending.remove(key), "Duplicate {key}");
            assert_eq!(b.style.sign_text, b.spec.label, "{key}");
            assert_eq!(b.style.roof, b.spec.roof, "{key}");
            assert!(b.edges.iter().filter(|e| e.has_door).count() >= 2, "{key}");
        }
        let exits: Vec<_> = plan
            .markers
            .iter()
            .filter(|m| m.kind == "extract")
            .flat_map(|m| exit_clearance(m.x, m.z))
            .collect();
        let mut parked = 0;
        let mut bridges = 0;
        for item in &world.urban.auto_props {
            let r = prop_box(item);
            assert!(
                !exits.iter().any(|q| q.overlaps(r, 0.)),
                "{district} {}",
                item.asset_id
            );
            if item.kind == "bridge_box" {
                bridges += 1;
                assert!(roads.iter().any(|road| road.pts.windows(2).any(|segment| {
                    let [x, z] = segment[0];
                    let [u, v] = segment[1];
                    crate::road_solver::pt_seg_dist(r.c.x, r.c.y, x, z, u, v) < road.half_w + road.sidewalk_w
                })));
            }
            if item.kind != "street_car" {
                continue;
            }
            parked += 1;
            // Check the actual mesh width and heading, including on
            // diagonal lanes and streets assembled from multiple spans.
            let fits = roads.iter().any(|rd| {
                rd.is_tarmac
                    && rd.pts.windows(2).any(|q| {
                        let line = crate::footprint::Line::new(q[0].into(), q[1].into());
                        let lateral = line.dir().perp();
                        let gap = rd.half_w + (r.c - line.a).dot(lateral).abs() - r.radius(lateral);
                        line.distance(r.c) < rd.half_w
                            && gap >= PREFERRED_GAP
                            && (r.c - line.a).dot(lateral).abs() + r.radius(lateral) <= rd.half_w + 0.02
                    })
            });
            assert!(fits, "{district} {} at {:?}", item.asset_id, r.c);
        }
        assert!(parked >= 12, "{district}");
        if district == "breakwater-docks" {
            assert!(bridges >= 8);
        }
    }
    assert!(pending.is_empty(), "Missing sites {pending:?}");
}
