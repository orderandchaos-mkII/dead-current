//! Checks against the reloaded Studio document, not a second hand-copied map.
use super::*;
use std::collections::BTreeSet;

#[test]
fn pine_sprays_keep_their_fold_and_clear_the_path() {
    let mut mesh = MeshStream::with_capacity(1024);
    let frame = Frame::new(14., 2., -33., 0.82, 1.);
    for species in ["Fir", "Pine", "Spruce"] {
        for seed in 0..4096 {
            mesh.verts.clear();
            stand::tree(&mut mesh, frame, species, seed);
            let fronds: Vec<_> = mesh
                .verts
                .iter()
                .filter(|v| v.mat.floor() == 148.)
                .collect();
            let (whorls, branches) = fronds.split_at(3 * 6 * 6);
            for pair in whorls.chunks_exact(6) {
                assert!(pair[0].norm[1] > 0. && pair[3].norm[1] < 0.);
                assert!(pair.iter().all(|p| p.pos[1] >= 4.181));
            }
            assert_eq!(branches.len(), (16 + seed % 4) * 30);
            assert!(mesh.verts.len() / 3 <= 304);
            // A six-facet bough and a smaller four-facet spray. Both have
            // a ridge, a pinned root and a single two-sided surface.
            for branch in branches.chunks_exact(30).flat_map(|pair| [&pair[..18], &pair[18..]]) {
                let height = |corner| {
                    branch
                        .iter()
                        .find(|v| v.mat == 148. + corner as f32 / 128.)
                        .unwrap()
                        .pos[1]
                };
                assert!(height(4) > 0.5 * (height(0) + height(2)) + 0.08);
                for (i, tri) in branch.chunks_exact(3).enumerate() {
                    assert!(tri.iter().all(|p| p.pos[1] >= 4.181));
                    assert!(tri[0].norm[1] > 0., "inverted lobe {i} of {species}:{seed}");
                }
            }
        }
    }
}

pub(crate) fn test_site(scene: &Scene, solved: &SolvedScene) {
    assert_eq!(scene.name, "blackpine");
    assert!(scene.strokes.iter().all(|s| s.no_auto_wfc));
    assert!(solved.urban.auto_props.is_empty());
    let map = plan();
    assert_eq!(map.towers.len(), 10);
    assert_eq!(map.arrivals.len(), 6);
    assert_eq!(map.wagons.len(), 52);
    assert!(trees().count() > 2200);
    assert_eq!(map.halls.len(), 15);
    assert_eq!(solved.urban.street_lamps.len(), 337);
    assert_eq!(solved.urban.street_lamps.iter().filter(|p| p.yard).count(), 24);
    let mut arts = BTreeSet::new();
    let mut departments = BTreeSet::new();
    let mut sites = 0;
    for h in &map.halls {
        assert!(arts.insert(&h.6));
        departments.insert(&h.0);
        let floor = crate::footprint::Rect::new(
            glam::vec2(h.2, h.3), -h.7.to_radians(), glam::vec2(h.4, h.5) * 0.5);
        let supplies_here = supplies()
            .filter(|c| {
                let [x, _, z] = c.point;
                floor.to_local(glam::vec2(x,z)).abs().cmplt(floor.half).all()
            })
            .count();
        assert!(supplies_here >= 2, "{} has no stock", h.1);
        sites += supplies_here;
        for b in &solved.buildings {
            let lot = b.footprint();
            assert!(
                !floor.overlaps(lot, 0.),
                "{} overlaps {}",
                b.id,
                h.1
            );
        }
    }
    assert_eq!(departments.len(), 8);
    assert_eq!(sites, 45);
    let mut leases = BTreeSet::new();
    let mut fixtures = BTreeSet::new();
    let mut workshops = BTreeSet::new();
    let mut levels = 0;
    let addresses = directory();
    assert_eq!(addresses.lines().count(), 84);
    for b in &solved.buildings {
        let o = b.occupant.expect("empty lease");
        let key = o.door_code();
        assert!(leases.insert(key));
        assert_eq!(
            o.floors.len(),
            crate::stairs::levels(b) as usize,
            "{key} storeys"
        );
        for level in 0..o.floors.len() as u32 {
            levels += 1;
            let kit = floor_kit(key, level).collect::<Vec<_>>();
            assert!(!kit.is_empty(), "{key} {level} missing kit");
            if level == 1 {
                let expected = match key {
                    "H01" => 16,
                    "H02" => 12,
                    "G04" => 10,
                    _ => 0,
                };
                let beds: Vec<_> = kit
                    .iter()
                    .filter(|(name, _)| *name == "tubular-bunk")
                    .map(|(_, [x, z, w, d, yaw])| {
                        crate::footprint::Rect::new(
                            glam::vec2(b.bounds.x0 + x, b.bounds.z0 + z),
                            *yaw,
                            glam::vec2(*w, *d) * 0.5,
                        )
                    })
                    .collect();
                assert_eq!(beds.len(), expected, "{key} double bunks");
                for (i, bed) in beds.iter().enumerate() {
                    assert!(
                        beds[..i].iter().all(|r| !bed.overlaps(*r, 1.20)),
                        "{key} bunks too close"
                    );
                    for a in b
                        .upstairs
                        .iter()
                        .filter(|bay| bay.level == level)
                        .filter_map(|bay| bay.fixture)
                    {
                        assert!(!bed.overlaps(a.rect, 0.22), "{key} bunk {i} fouls {}", a.id);
                    }
                }
            }
            let hulls = station_hulls(b, level).collect::<Vec<_>>();
            for (name, [x, z, w, d, yaw]) in kit {
                fixtures.insert(name);
                let half = |w: f32, d: f32| (w * yaw.cos().abs() + d * yaw.sin().abs()) * 0.5;
                let xh = half(w, d);
                let zh = half(d, w);
                assert!(
                    x >= xh && x + xh <= b.bounds.w && z >= zh && z + zh <= b.bounds.d,
                    "{name} outside {key} on {level}"
                );
                assert!(
                    hulls.iter().any(|[u, v, a, c, _]| (u - x).abs()
                        + (v - z).abs()
                        + (a - w).abs()
                        + (c - d).abs()
                        < 0.005),
                    "{name} missing cover in {key} on {level}"
                );
            }
        }
        for c in cases(b) {
            assert_eq!(c.pool, "Tackle");
            assert!(workshops.insert((key, c.name)));
        }
    }
    assert_eq!(
        workshops,
        BTreeSet::from([("C01", "Kerr's fittings"), ("F01", "Collimator sights")])
    );
    assert_eq!(leases.len(), 84);
    assert_eq!(levels, 103);
    assert_eq!(fixtures.len(), 34);
    for (line, unit) in addresses.lines().zip(tenants::BOOK) {
        let address = line.split('\t').next().unwrap();
        assert_eq!(address, unit.tenant.door_code());
        assert!(leases.contains(address));
    }
    assert!(lease::shelters(solved).count() >= leases.len() * 2);
}
