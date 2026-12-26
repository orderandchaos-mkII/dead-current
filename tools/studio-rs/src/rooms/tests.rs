use super::{addresses, windows::Treatment, Use};
use crate::{raids, stairs, wfc_solver};
use std::collections::BTreeSet;

fn required(room: Use) -> &'static [&'static [&'static str]] {
    use Use::*;
    match room {
        Arcade => &[&["retro-arcade-twin"]],
        Bar => &[&["snack-bar"]],
        Bedroom => &[&["linen-bed"]],
        Bedsit => &[
            &["studio-daybed", "linen-bed"],
            &["loveseat"],
            &["tube-tv"],
            &["galley", "range"],
        ],
        Boiler => &[&["switchgear"]],
        Chapel => &[&["altar", "lectern"]],
        Chemist => &[&["chemist"]],
        Clinic => &[&["triage"]],
        Cold => &[&["brine", "chest-freezer"]],
        Diner => &[&["diner-booth"]],
        Electronics => &[&["scope-bench"]],
        Exchange => &[&[crate::exchange::DESK, "hc-signal-desk"]],
        Fish => &[&["fish-ice"]],
        Freight | Store => &[&["warehouse-rack"]],
        Garage => &[&["hoist"]],
        Kitchen => &[&["range", "galley"]],
        Lab => &[&["centrifuge"]],
        Laundry => &[&["roller"], &["folding"]],
        Market => &[&["cash-wrap"], &["dry-goods"], &["night-chiller"]],
        Mill => &[&["sawhorse"]],
        Nets => &[&["tackle"]],
        Office => &[&["type-86"]],
        Parlour => &[&["tube-tv"], &["loveseat", "sofa"]],
        Print => &[&["copy-room"]],
        Radio => &[&["shortwave", "line-relays"]],
        Reading => &[&["paperbacks"]],
        Reception => &[&["teller", "pigeonholes"]],
        Records => &[&["index-steel"]],
        Shelter => &[&["bunk-pair"]],
        Sorting => &[&["pigeonholes"]],
        Stall => &[&["teller", "hc-ticket-machine"]],
        Tapes => &[&["rental"], &["display-wall"]],
        Workshop => &[&["tools"]],
    }
}

#[test]
fn furnished_at_every_address() {
    let mut addresses_seen = BTreeSet::new();
    let mut titles = BTreeSet::new();
    for (district, _) in raids::ROTATION {
        let scene = raids::make(district);
        let solved = wfc_solver::solve_scene(&scene);
        let mut count = 0;
        let mut boards = 0;
        let mut glass = 0;
        for b in solved
            .buildings
            .iter()
            .filter(|b| b.structure.is_none() && !b.spec.non_accessible)
        {
            let tenant = b
                .occupant
                .unwrap_or_else(|| panic!("{} has no floor plan", b.id));
            let address = tenant.address;
            assert!(addresses_seen.insert(address), "{address} assigned twice");
            assert_eq!(stairs::levels(b) as usize, tenant.floors.len(), "{address}");
            count += 1;
            let mut openings = BTreeSet::new();
            for w in &b.windows {
                assert!(openings.insert((w.level, w.edge)));
                assert!(w.level < b.edges[w.edge].floors);
                if w.treatment == Treatment::Boards {
                    boards += 1;
                }
                if w.treatment == Treatment::Glass {
                    glass += 1;
                }
            }
            for (level, f) in tenant.floors.iter().enumerate() {
                assert!(titles.insert(f.title), "Duplicate floor title {}", f.title);
                let mut ids: Vec<_> = if level == 0 {
                    b.interior_props.iter().map(|a| a.asset_id).collect()
                } else {
                    b.upstairs
                        .iter()
                        .filter(|a| a.level as usize == level)
                        .filter_map(|a| a.fixture)
                        .filter(|a| !a.partition())
                        .map(|a| a.id)
                        .collect()
                };
                if solved.highcross {
                    ids.extend(crate::highcross::floor_kit(tenant.door_code(), level as u32).map(|(name,_)|name));
                } else if solved.blackpine {
                    ids.extend(crate::blackpine::floor_kit(tenant.door_code(), level as u32).map(|(name,_)|name));
                }
                assert!(
                    ids.len() >= 3,
                    "{address} / {} has little furniture",
                    f.title
                );
                let cases = ids
                    .iter()
                    .filter(|id| crate::footprint::freight(id))
                    .count();
                assert!(cases <= 2, "{address} / {} has a row of cases", f.title);
                for room in [f.front, f.back] {
                    for options in required(room) {
                        assert!(
                            options.iter().any(|v| ids.contains(v)),
                            "{address} / {} needs {options:?} in {room:?}, has {ids:?}",
                            f.title
                        );
                    }
                }
            }
        }
        assert_eq!(
            count,
            addresses::book(district).count(),
            "{district} contains a stale address"
        );
        assert!(glass > 0 && boards > 0 && glass <= 256);
    }
}
