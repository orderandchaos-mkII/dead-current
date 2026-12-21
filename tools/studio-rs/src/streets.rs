//! Studio dimensions in metres, shared by the pen, traces, zone packing
//! and raid recipes. A stroke stores finished carriageway width. Solving a
//! saved scene must never apply the conversion from survey widths again.
use crate::model::Scene;

pub const MAIN: f32 = 6.2;
pub const STREET: f32 = 5.2;
pub const LOCAL: f32 = 4.6;
pub const SERVICE: f32 = 3.8;
pub const LANE: f32 = 3.2;
pub const WALK: f32 = 2.2;
pub const SIDEWALK: f32 = 1.25;
pub const ALLEY_SIDEWALK: f32 = 0.85;

pub fn sidewalk(kind: &str, width: f32) -> f32 {
    match kind {
        "pavement" if width < 4.4 => 0.,
        "road_tarmac" => SIDEWALK,
        "alley_lane" => ALLEY_SIDEWALK,
        _ => 0.95,
    }
}

/// Convert source measurements once, before packing the adjacent lots.
/// A pedestrian street in a survey can be many metres wide.
pub fn from_survey(kind: &str, width: f32) -> f32 {
    let target = match kind {
        "road_tarmac" if width >= 8.5 => MAIN,
        "road_tarmac" if width > MAIN => STREET,
        "road_tarmac" => LOCAL,
        "alley_lane" if width >= 5.0 => SERVICE,
        "alley_lane" => LANE,
        "pavement" => WALK,
        _ => width,
    };
    width.min(target)
}

/// Used when creating presets and by the undoable action for older plans.
/// Lots, wide paved squares, water and explicitly protected paths stay put.
pub fn tighten(scene: &mut Scene) -> usize {
    let mut changes = 0;
    for s in &mut scene.strokes {
        if s.closed || s.no_auto_wfc {
            continue;
        }
        if let Some(width) = &mut s.width {
            // A saved plan can mix old and new strokes. Preserve the
            // finished profiles and hand-drawn plazas on repeated use.
            let kind = s.ground_type.as_str();
            match kind {
                "road_tarmac" if [MAIN, STREET, LOCAL].contains(width) => continue,
                "alley_lane" if [SERVICE, LANE].contains(width) => continue,
                "pavement" if *width >= 4.4 => continue,
                _ => {}
            }
            let w = from_survey(kind, *width);
            if w < *width {
                *width = w;
                changes += 1;
            }
        }
    }
    changes
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::examples::Plan;
    use crate::road_solver::solve_road_network;

    #[test]
    fn retrofit_is_explicit_and_stable() {
        let mut p = Plan(Scene::default());
        for (i, (kind, w)) in [
            ("road_tarmac", 13.2),
            ("road_tarmac", 8.),
            ("road_tarmac", 6.),
            ("alley_lane", 5.6),
            ("alley_lane", 4.4),
            ("alley_lane", 2.4),
            ("pavement", 3.8),
            ("water_canal", 9.),
            ("road_tarmac", 9.),
        ]
        .into_iter()
        .enumerate()
        {
            let x = i as f32 * 40.;
            p.ground(kind, w, &[[x, 0.], [x, 50.]]);
        }
        p.0.strokes.last_mut().unwrap().no_auto_wfc = true;
        p.lot("carpark", [0., -40., 50., -10.]);
        assert_eq!(solve_road_network(&p.0.strokes).roads[0].half_w, 6.6);
        let mut history = crate::history::CommandHistory::new(&p.0, "Draw streets");
        assert_eq!(tighten(&mut p.0), 6);
        history.commit(&p.0, "Tighten streets", "road");
        assert_eq!(history.undo().unwrap().strokes[0].width, Some(13.2));
        assert_eq!(history.redo().unwrap().strokes[0].width, Some(MAIN));
        assert_eq!(tighten(&mut p.0), 0);
        let copy: Scene = serde_json::from_str(&serde_json::to_string(&p.0).unwrap()).unwrap();
        let net = solve_road_network(&copy.strokes);
        assert_eq!(
            net.roads.iter().map(|r| r.half_w * 2.).collect::<Vec<_>>(),
            [MAIN, STREET, LOCAL, SERVICE, LANE, 2.4, WALK, 9.]
        );
        assert_eq!(net.roads[0].sidewalk_w, SIDEWALK);
        assert_eq!(net.roads[3].sidewalk_w, ALLEY_SIDEWALK);
        assert_eq!(net.roads[6].sidewalk_w, 0.);
        assert_eq!(net.other_open[0].half_w, 4.5);
        assert_eq!(net.closed_zones.len(), 1);
    }
}
