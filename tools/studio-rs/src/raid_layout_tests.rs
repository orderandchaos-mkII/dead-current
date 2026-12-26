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
    let mut street_kit = BTreeSet::from([
        "drum-screen",
        "trestle",
        "pinned-sleepers",
        "route-bus",
        "hardtop",
        "pickup",
        "crew-pickup",
        "service-pickup",
        "dock-truck",
        "line-truck",
        "courier",
        "burnt-shell",
        "front-impact",
        "wreck-stack",
        "rolled-van",
        "tin-drum",
        "filled-drum",
        "iron-beams",
        "precast-beams",
        "gabion",
        "split-rock",
        "outcrop",
        "windthrow",
        "split-stump",
        "shore-power",
        "market-cart",
        "carton-load",
        "machine-crate",
        "freight-through",
        "freight-unload",
        "freight-stack",
        "dustbin",
        "tipped-bin",
        "bulk-bin",
        "tree-bed",
        "sandbag-row",
        "sandbag-high",
        "sandbag-corner",
        "sandbag",
        "burst-sack",
        "watchtower",
    ]);
    for (district, _) in ROTATION {
        let mut plan: Scene = serde_json::from_slice(&serde_json::to_vec(&make(district)).unwrap()).unwrap();
        assert_eq!(streets::tighten(&mut plan), 0);
        let world = solve_scene(&plan);
        let roads = &world.road_network.roads;
        let max_width = if world.highcross { 23. } else if world.blackpine { 12. } else { streets::MAIN };
        assert!(roads.iter().all(|r| !r.is_tarmac ||
            r.half_w <= max_width * 0.5 && r.sidewalk_w <= streets::SIDEWALK));
        for b in &world.buildings {
            let Some(key) = b.spec.landmark else { continue };
            assert!(pending.remove(key), "Duplicate {key}");
            assert_eq!(b.style.sign_text, b.spec.label, "{key}");
            assert_eq!(b.style.roof, b.spec.roof, "{key}");
            assert!(b.edges.iter().filter(|e| e.has_door).count() >= 2, "{key}");
        }
        for m in plan.markers.iter().filter(|m| m.kind == "extract") {
            assert!(
                roads
                    .iter()
                    .all(|r| r.pts.windows(2).all(|p| crate::road_solver::pt_seg_dist(
                        m.x, m.z, p[0][0], p[0][1], p[1][0], p[1][1]
                    ) >= r.half_w
                        + r.sidewalk_w
                        + crate::footprint::EXIT_RADIUS
                        + 0.12)),
                "{} touches a road or kerb",
                m.label
            );
        }
        let exits: Vec<_> = plan
            .markers
            .iter()
            .filter(|m| m.kind == "extract")
            .flat_map(|m| exit_clearance(m.x, m.z))
            .collect();
        let props = &world.urban.auto_props;
        // The railway district uses fixed street sections and vehicle
        // bays. The catalogue assertions below audit the automatic pass.
        if world.highcross {
            crate::highcross::test_sections(&plan, &world);
            continue;
        }
        if world.blackpine {
            crate::blackpine::test_site(&plan,&world);
            continue;
        }
        let count = |id: &str| props.iter().filter(|p| p.asset_id == id).count();
        let kind = |tag: &str| props.iter().filter(|p| p.kind == tag).count();
        for id in ["wreck-stack", "watchtower", "garbage-truck"] {
            assert_eq!(count(id), 1, "{district} {id}");
        }
        assert!(count("freight-through") >= 1 && count("windthrow") >= 3);
        assert!(kind("verge") >= 30 && kind("planter") > 0 && kind("depot") >= 20);
        let (min_cars, spans, shelters) = match district {
            "switchyard" => (65, 2, 1),
            "breakwater-docks" => (60, 7, 2),
            "meridian-ward" => (78, 0, 1),
            _ => unreachable!(),
        };
        assert_eq!(kind("bridge_vehicle"), spans, "{district}");
        // A waiting passenger should face an open door across the kerb.
        // The second shelter at Breakwater is for the ferry shift.
        let stops: Vec<_> = plan
            .props
            .iter()
            .filter(|p| p.asset_id == "shelter")
            .map(|p| {
                crate::assets::size(&p.source, &p.asset_id, p.bounds).rect(
                    glam::vec2(p.x, p.z),
                    p.angle,
                    p.scale,
                )
            })
            .collect();
        assert_eq!(stops.len(), shelters, "{district}");
        let served = stops
            .iter()
            .filter(|stop| {
                props.iter().filter(|p| p.asset_id == "route-bus").any(|bus| {
                    let r = prop_box(bus);
                    let door = glam::vec2(bus.x, bus.z) - r.side * 1.16 - r.front * 3.53;
                    let from = door - stop.c;
                    r.side.dot(stop.front) > 0.99
                        && from.dot(stop.side).abs() <= 1.1
                        && (1.8..3.5).contains(&from.dot(stop.front))
                })
            })
            .count();
        assert_eq!(served, 1, "{district} boarding kerb");
        let mut traffic: Vec<crate::footprint::Rect> = Vec::new();
        let mut parked = 0;
        let mut bridges = 0;
        for item in &world.urban.auto_props {
            let r = prop_box(item);
            assert!(
                !exits.iter().any(|q| q.overlaps(r, 0.)),
                "{district} {}",
                item.asset_id
            );
            if item.source == "street" {
                street_kit.remove(item.asset_id);
            }
            if matches!(
                item.kind,
                "street_car" | "bridge_vehicle" | "bridge_box" | "road_barrier"
            ) {
                for other in &traffic {
                    assert!(
                        other.gap(r) >= PREFERRED_GAP,
                        "{district} {} pinches the road at {:?}",
                        item.asset_id,
                        r.c
                    );
                }
                traffic.push(r);
            }
            if item.kind == "bridge_box" {
                bridges += 1;
                assert!(roads.iter().any(|road| road.pts.windows(2).any(|segment| {
                    let [x, z] = segment[0];
                    let [u, v] = segment[1];
                    crate::road_solver::pt_seg_dist(r.c.x, r.c.y, x, z, u, v) < road.half_w + road.sidewalk_w
                })));
            }
            if !matches!(item.kind, "street_car" | "bridge_vehicle" | "road_barrier") {
                continue;
            }
            parked += usize::from(item.kind == "street_car");
            // Check the actual mesh width and heading, including on
            // diagonal lanes and streets assembled from multiple spans.
            let fits = roads.iter().any(|rd| {
                (rd.is_tarmac
                    || item.kind == "road_barrier"
                    || matches!(
                        item.asset_id,
                        "line-truck" | "dock-truck" | "courier" | "motorbike"
                    ))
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
        assert!(parked >= min_cars, "{district} lost vehicle cover");
        if district == "breakwater-docks" {
            assert!(bridges >= 8);
        }
    }
    assert!(pending.is_empty(), "Missing sites {pending:?}");
    assert!(street_kit.is_empty(), "Unplaced street models {street_kit:?}");
}

#[test]
fn freight_can_reach_the_wagons_and_scale() {
    use crate::footprint::{wall_rect, Rect};
    use crate::landmarks::freight;
    use crate::wfc_solver::local_to_world_xf;
    use glam::vec2;
    let scene = make("switchyard");
    let world = solve_scene(&scene);
    let clear = |lane: Rect| {
        for w in &world.urban.resolved_walls {
            assert!(
                !lane.overlaps(wall_rect(w), 0.),
                "{} wall at {},{} crosses {:?}",
                w.wall_type,
                w.ax,
                w.az,
                lane
            );
        }
        for b in &world.buildings {
            let bounds = &b.bounds;
            let c = local_to_world_xf(&b.xform, bounds.cx, bounds.cz);
            assert!(
                !lane.overlaps(
                    Rect::new(c.into(), b.xform.angle, vec2(bounds.w, bounds.d) * 0.5),
                    0.
                ),
                "{}",
                b.id
            );
        }
        for p in &world.urban.auto_props {
            assert!(
                !lane.overlaps(prop_box(p), 0.),
                "{} at {},{} crosses {:?}",
                p.asset_id,
                p.x,
                p.z,
                lane
            );
        }
        for p in &scene.props {
            let area = Rect::new(
                vec2(p.x, p.z),
                p.angle,
                vec2(p.bounds[0], p.bounds[2]) * 0.5 * p.scale,
            );
            assert!(!lane.overlaps(area, 0.), "{} at {},{}", p.asset_id, p.x, p.z);
        }
        let posts = world
            .urban
            .street_lamps
            .iter()
            .map(|p| (p.x, p.z))
            .chain(world.urban.telegraph_poles.iter().map(|p| (p.x, p.z)))
            .chain(world.urban.wheel_stops.iter().map(|p| (p.cx, p.cz)));
        for (x, z) in posts {
            assert!(lane.point_gap(vec2(x, z)) > 0.12, "post at {x},{z}");
        }
    };
    let level = |c: glam::Vec2| world.terrain.macro_height(c.x, c.y);
    let siding: Vec<_> = scene.markers.iter().filter(|m| m.kind == "siding").collect();
    assert_eq!(siding.len(), 2);
    for m in siding {
        let (a, b) = freight::limits(&scene.markers, m, crate::vista_builder::perimeter(&world)[0]);
        clear(Rect::new(vec2((a + b) * 0.5, m.z), 0., vec2((b - a) * 0.5, 1.51)));
        let at = vec2(m.x, m.z);
        for dx in [-3., 3.] {
            assert!((level(at + vec2(dx, 0.)) - level(at)).abs() < 0.001)
        }
        if m.label == freight::TRANSFER {
            clear(Rect::new(at + vec2(12., 4.8), 0., vec2(29., 1.87)));
            for dx in [-17., 17.] {
                for dz in [-3.92, 8.25] {
                    assert!((level(at + vec2(dx, dz)) - level(at)).abs() < 0.001);
                }
            }
        }
    }
    let b = world
        .buildings
        .iter()
        .find(|b| b.spec.landmark == Some("weighbridge"))
        .unwrap();
    let fc = b.forecourt.as_ref().unwrap();
    assert_eq!((fc.cw, fc.cd), (15., 3.35));
    assert!(fc.pumps.is_empty() && fc.columns.is_empty());
    let centre = local_to_world_xf(&b.xform, fc.cx, fc.cz);
    let deck = Rect::new(centre.into(), b.xform.angle + fc.theta, vec2(15.2, fc.cd * 0.5));
    clear(deck);
    for end in [-7.5, 7.5] {
        assert!((level(deck.c + deck.side * end) - level(deck.c)).abs() < 0.001);
    }
    for [_, z] in fc.signals() {
        assert!(z.abs() - 0.42 > fc.cd * 0.5)
    }
}
