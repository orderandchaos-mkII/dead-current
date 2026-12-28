use super::*;
use crate::footprint::SHELL;

fn check(b: &SolvedBuilding) {
    let tenant = b.occupant.unwrap();
    let id = tenant.address;
    let p = b
        .stair_plan
        .as_ref()
        .unwrap_or_else(|| panic!("{id} has no scheduled stair"));
    let levels = tenant.floors.len() as u32;
    assert_eq!(p.levels, levels, "{id}");
    let min = vec2(b.bounds.x0, b.bounds.z0) + Vec2::splat(SHELL);
    let max = min + vec2(b.bounds.w, b.bounds.d) - Vec2::splat(2. * SHELL);
    for r in &p.reserve {
        for v in r.corners() {
            assert!(
                v.cmpge(min).all() && v.cmple(max).all(),
                "{id} extends outside the shell at {v:?}"
            );
        }
    }
    let check_pad = |v| {
        assert!(
            p.reserve.iter().any(|r| r.point_gap(v) < 0.001),
            "{id} missing landing"
        );
        assert!(
            !p.in_opening(v, p.landing * 0.5 - 0.01),
            "{id} pad over opening"
        );
    };
    check_pad(p.departure());
    p.arrivals().for_each(check_pad);
    assert_eq!(
        p.arrivals().count(),
        if p.form == Form::Branch { 2 } else { 1 }
    );
    assert!(p.risers <= if p.form == Form::Single { 16 } else { 12 });
    for r in &p.runs {
        for v in r.rect().corners() {
            assert!(
                p.in_opening(p.frame.to_world(v), 0.001),
                "{id} run goes through slab"
            );
        }
        let length = r.a.distance(r.b);
        if r.flat() {
            assert!(
                length >= p.landing - 0.001 && r.width >= p.landing - 0.001,
                "{id} short turn"
            );
            continue;
        }
        let going = length / (p.risers - 1) as f32;
        assert!(
            r.width >= 1.299 && p.landing >= r.width - 0.001,
            "{id} width"
        );
        assert!((0.2499..=0.3001).contains(&going), "{id} going {going}");
        for i in 1..levels {
            let height = b.style.story_height - if i == 1 { FLOOR } else { 0. };
            let rise = (r.hi - r.lo) * height / p.risers as f32;
            let max = match p.usage {
                Use::Home => 0.20,
                Use::Plant => 0.19,
                _ => 0.17,
            };
            assert!((0.1499..=max + 0.0001).contains(&rise), "{id} rise {rise}");
            assert!((0.55..=0.70).contains(&(2. * rise + going)), "{id} stride");
            assert!((rise / going).atan().to_degrees() < 39., "{id} steep");
        }
    }

    // The deck should disappear exactly once, even in the two intersecting
    // arms of an L. Keep its inside corner and the entire exit pad.
    let mut slab_area = 0.;
    for c in &b.cells {
        let centre = crate::rooms::centre(c.gx, c.gz);
        slab(b, centre, Vec2::splat(3.), |at, size| {
            assert!(size.min_element() > 0.);
            let tile = Rect::new(at, 0., size * 0.5);
            assert!(
                p.holes.iter().all(|r| !tile.overlaps(*r, -0.001)),
                "{id} uncut floor"
            );
            slab_area += size.x * size.y;
        });
    }
    let void_area = p
        .holes
        .iter()
        .map(|r| r.half.x * r.half.y * 4.)
        .sum::<f32>();
    let expected = b.cells.len() as f32 * 9.;
    assert!(
        (slab_area + void_area - expected).abs() < 0.015,
        "{id} slab area"
    );

    let mut reserved = p.reserve.clone();
    if let Some(l) = p.lift {
        assert!(
            p.reserve.iter().all(|r| !l.shaft.overlaps(*r, 0.01)),
            "{id} shaft across stairs"
        );
        for r in [l.shaft, l.lobby] {
            for v in r.corners() {
                assert!(
                    v.cmpge(min).all() && v.cmple(max).all(),
                    "{id} lift outside shell"
                );
            }
            reserved.push(r);
        }
    }
    for e in &b.partitions {
        let n = vec2(e.dir.dx as f32, e.dir.dz as f32);
        let wall = Rect::aligned(vec2(e.wx, e.wz), n, vec2(1.5, 0.09));
        assert!(
            reserved.iter().all(|r| !wall.overlaps(*r, 0.)),
            "{id} wall through vertical access"
        );
    }
    for level in 0..levels {
        for a in crate::rooms::fittings(b, level) {
            if p.lift
                .is_some_and(|l| l.shaft.c == a.c && a.half == l.shaft.half)
            {
                continue;
            }
            assert!(
                reserved.iter().all(|r| !a.overlaps(*r, 0.)),
                "{id} fixed obstacle at {level}"
            );
        }
        for a in b
            .upstairs
            .iter()
            .filter(|a| a.level == level)
            .filter_map(|a| a.fixture)
        {
            assert!(
                reserved.iter().all(|r| !a.rect.overlaps(*r, 0.)),
                "{id} upper obstacle {}",
                a.id
            );
        }
    }
}

#[test]
fn all_playable_floor_changes() {
    for (name, _) in crate::raids::ROTATION {
        let scene = crate::raids::make(name);
        let district = crate::wfc_solver::solve_scene(&scene);
        if !(district.highcross || district.blackpine) {
            continue;
        }
        let (mut cores, mut changes, mut lifts) = (0, 0, 0);
        for b in &district.buildings {
            if !b.occupant.is_some_and(|o| o.floors.len() > 1) {
                assert!(b.stair_plan.is_none());
                continue;
            }
            check(b);
            let p = b.stair_plan.as_ref().unwrap();
            cores += 1;
            changes += p.levels - 1;
            lifts += u32::from(p.lift.is_some());
        }
        assert_eq!(
            (cores, changes, lifts),
            if district.highcross {
                (50, 65, 23)
            } else {
                (18, 19, 4)
            }
        );
    }
}
