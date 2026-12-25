use super::*;
use std::collections::BTreeSet;

// This runs on the deserialised Studio plan used by the district round-trip test.
pub(crate) fn test_sections(scene: &Scene, solved: &SolvedScene) {
    assert!(scene.strokes.iter().all(|s| s.no_auto_wfc));
    assert!(solved.urban.auto_props.is_empty());
    assert_eq!(solved.road_network.roads.iter().filter(|r| r.is_tarmac && r.half_w >= 11.5).count(), 1);
    let mut assigned = BTreeSet::new();
    let buses: Vec<_> = scene.props.iter().filter(|q| q.asset_id == "route-bus").collect();
    for (x, z, a) in forecourts::stops() {
        let bus = buses
            .iter()
            .find(|q| {
                let (u, v) = (q.x - x, q.z - z);
                let toward = u * a.sin() + v * a.cos();
                let along = u * a.cos() - v * a.sin();
                (3.0..5.6).contains(&toward) && along.abs() < 4.22 && (q.angle - a).cos().abs() < 0.083
            })
            .expect("unserved bus stop");
        assert!(assigned.insert(&bus.uid));
    }
    assert_eq!(assigned.len(), 5);
    assert_eq!(buses.len(), assigned.len());
    assert!(edges::FRONTAGES.len() >= 1100);
    assert!(scene.props.iter().filter(|p| matches!(p.asset_id.as_str(), "ash" | "pollard" | "apple")).count() >= 80);
    assert_eq!(avenue::signals().count(), 48);
    shops::check(solved);
    let mut keys = BTreeSet::new();
    let mut floors = 0;
    for building in &solved.buildings {
        let o = building.occupant.unwrap();
        assert!(keys.insert(o.door_code()));
        floors += o.floors.len();
        for level in 0..o.floors.len() as u32 {
            for (label, [x, z, w, d, angle]) in floor_kit(o.door_code(), level) {
                let a = (angle.cos().abs() * w + angle.sin().abs() * d) * 0.5;
                let b = (angle.sin().abs() * w + angle.cos().abs() * d) * 0.5;
                assert!(
                    x >= a && z >= b && x + a <= building.bounds.w && z + b <= building.bounds.d,
                    "{} floor {level}, {label} beyond envelope",
                    o.address
                );
            }
        }
    }
    assert_eq!(keys.len(), 105);
    assert_eq!(floors, 169);
    for &(code, level, ..) in fittings::FITTINGS {
        assert!(occupants().any(|o| o.door_code() == code && level < o.floors.len() as u32), "{code}: invalid floor");
    }
}
