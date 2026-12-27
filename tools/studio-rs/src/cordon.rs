//! Physical raid boundaries and the two different railway cuts.
//! Clockwise in X,Z. Close the loops here so fence, collision, navigation,
//! route survey and both maps get the same final joint.
use crate::{
    highcross::enamel::*,
    mesh_builder::{Frame, MeshStream},
};
use std::f32::consts::FRAC_PI_2;

type Point = [f32; 2];

#[rustfmt::skip]
pub const HIGHCROSS: &[Point] = &[
    // Ambulance annex on the crown of the depot. Clinic terraces
    // climb back up towards Station Avenue in three separate steps.
    [-416.,-267.],[-398.,-321.],[-403.,-353.],[-357.,-420.],[-324.,-420.],
    [-299.,-401.],[-277.,-420.],[-55.,-420.],[-18.,-406.],[19.,-420.],
    [68.,-409.],[96.,-381.],[119.,-404.],[145.,-400.],[139.,-354.],
    [179.,-335.],[182.,-309.],[225.,-284.],[216.,-255.],[180.,-232.],
    [212.,-230.],[216.,-195.],[264.,-186.],[301.,-156.],[290.,-121.],
    [300.,-117.],[300.,-38.],
    // The two sealed ends of the railway take a bite out of the city.
    [259.,-30.],[216.,-26.],[193.,-22.],[214.,-13.],[268.,-10.],
    [301.,-9.],[301.,62.],[280.,70.],[301.,78.],[301.,142.],
    // District Heat. Behind the sidings the road fans out around the
    // transfer tanks and narrows again at the inspection lane.
    [344.,164.],[352.,189.],[397.,212.],[416.,253.],[416.,285.],
    // The tram estate sits behind the plant. West of the market the
    // condemned wholesale district forces traffic onto the diagonal.
    [380.,291.],[400.,309.],[392.,334.],[415.,360.],[392.,393.],
    [363.,413.],[308.,405.],[291.,420.],[216.,420.],[194.,414.],
    [184.,420.],[78.,420.],[-53.,420.],[-74.,405.],[-84.,373.],
    [-123.,370.],[-132.,324.],[-126.,287.],[-162.,269.],[-199.,276.],
    [-186.,238.],[-237.,230.],[-241.,209.],[-291.,195.],[-285.,167.],
    [-299.,102.],[-284.,83.],[-302.,77.],[-302.,68.],
    [-267.,57.],[-229.,51.],[-206.,41.],[-225.,34.],[-272.,36.],
    [-304.,20.],[-304.,-76.],[-285.,-117.],[-304.,-145.],
    [-304.,-180.],[-350.,-186.],[-396.,-224.],
];

#[rustfmt::skip]
pub const BLACKPINE: &[Point] = &[
    // Quarry road, log fan and narrow mouth of the freight cut.
    [-320.,-288.],[-309.,-355.],[-256.,-374.],[-232.,-434.],
    [-198.,-439.],[-161.,-402.],[-91.,-405.],[-54.,-450.],[35.,-450.],
    [55.,-402.],[124.,-401.],[180.,-435.],[214.,-431.],
    // Slag tip rises into a second switchback above the hot end.
    [254.,-366.],[304.,-351.],[392.,-358.],[430.,-322.],[402.,-255.],
    [347.,-237.],[320.,-185.],[273.,-158.],[240.,-140.],[250.,-120.],
    [297.,-85.],[303.,-36.],[290.,-21.],[307.,8.],[315.,69.],
    [311.,189.],[320.,274.],[297.,314.],[284.,361.],[222.,378.],
    // Barracks, optical range and the gully behind the bus terminus.
    [176.,435.],[146.,433.],[92.,389.],[52.,403.],[34.,450.],[-48.,450.],
    [-69.,425.],[-121.,422.],[-152.,404.],[-180.,406.],[-209.,437.],
    [-245.,410.],[-292.,384.],[-296.,348.],[-266.,316.],[-262.,271.],
    [-311.,253.],[-322.,195.],[-293.,159.],[-289.,111.],
    // The dogleg behind bonded freight only reconnects at the old winch.
    [-333.,96.],[-404.,126.],[-430.,63.],[-411.,28.],[-347.,-14.],
    [-297.,-37.],[-256.,-54.],[-243.,-92.],[-288.,-151.],
    [-294.,-186.],[-263.,-214.],[-283.,-245.],
];

// The six fenced courts are authored in the street plans. The other
// approaches use existing hard cover. Bearings are 32nds of a turn from north.
type Entry = (Point, u8, &'static str);
#[rustfmt::skip]
const CITY: &[Entry] = &[
    ([-380., -344.], 11, "Coach approach"),
    ([28., -412.], 22, "Pathology lane"),
    ([54., -346.], 17, "Ambulance approach"),
    ([276., -168.], 21, "Bailiffs’ bend"),
    ([-358., -222.], 11, "Inspection lane"),
    ([-140., -176.], 13, "Library steps"),
    ([2., -190.], 16, "Bookstall ramp"),
    ([-244., -158.], 11, "Estate motor pool"),
    ([-272., -30.], 9, "West rail bank"),
    ([294., -64.], 23, "Surveyors’ lane"),
    ([278., 26.], 23, "Radio siding"),
    ([-290., 74.], 7, "Night freight"),
    ([-232., 202.], 4, "Refrigeration yard"),
    ([134., 126.], 27, "Arcade approach"),
    ([258., 164.], 26, "Valve store"),
    ([-50., -6.], 14, "Ticket hall ramp"),
    ([-56., 376.], 12, "Terminus mews"),
    ([158., 364.], 30, "Tram works"),
];
#[rustfmt::skip]
const WORKS: &[Entry] = &[
    ([-78., -282.], 17, "Rigging trail"),
    ([-112., -388.], 15, "Skidder road"),
    ([230., -308.], 20, "Crane lay-by"),
    ([-280., -284.], 12, "Kiln track"),
    ([2., -208.], 21, "Sand siding"),
    ([324., -206.], 21, "Oxygen road"),
    ([-88., -126.], 16, "Coil yard"),
    ([244., -90.], 22, "Firebrick loading"),
    ([-302., -28.], 9, "Recovery track"),
    ([-244., -10.], 8, "Pipefitters’ lane"),
    ([242., 26.], 27, "Dog section"),
    ([44., -30.], 23, "Hauliers’ lay-by"),
    ([-218., 154.], 5, "Load test bay"),
    ([284., 178.], 30, "Field kitchen"),
    ([-2., 190.], 1, "Freight bend"),
    ([-240., 346.], 1, "Last bus"),
    ([-122., 356.], 5, "Cooperative yard"),
    ([-2., 392.], 2, "Line patrol hut"),
];
pub fn entries(works: bool) -> &'static [Entry] {
    if works {
        WORKS
    } else {
        CITY
    }
}

pub fn entry_names(works: bool) -> Vec<&'static str> {
    let mut names = if works {
        crate::blackpine::court_names()
    } else {
        vec![
            "Estate loop",
            "North Steps",
            "Ambulance yard",
            "Ash service gate",
            "Terminus lane",
            "South heat gate",
        ]
    };
    names.extend(entries(works).iter().map(|e| e.2));
    names
}

pub fn edges(loop_: &[Point]) -> impl Iterator<Item = (Point, Point)> + '_ {
    loop_
        .iter()
        .copied()
        .zip(loop_.iter().copied().cycle().skip(1))
}

// Keep scenic-only tree trunks and distant towers outside every return,
// including the outward turns that cross the original street limits.
pub fn outside(outline: &[Point], x: f32, z: f32, margin: f32) -> bool {
    let mut inside = false;
    for ([ax, az], [bx, bz]) in edges(outline) {
        let (u, v) = (bx - ax, bz - az);
        let t = (((x - ax) * u + (z - az) * v) / (u * u + v * v)).clamp(0., 1.);
        if (x - ax - t * u).powi(2) + (z - az - t * v).powi(2) < margin * margin {
            return false;
        }
        if (az > z) != (bz > z) && x < ax + (z - az) * u / v {
            inside = !inside;
        }
    }
    !inside
}

pub fn span([x, z]: Point, [u, v]: Point) -> (Frame, f32) {
    (
        Frame::new((x + u) * 0.5, 0., (z + v) * 0.5, (z - v).atan2(u - x), 1.),
        (u - x).hypot(v - z),
    )
}

// A raised line in the city, a working cut between two goods tracks at
// the works. The openings are also the actual waypoints used by raiders.
// Each record gives the distance along the line and half its clear width.
pub const CITY_PORTALS: [(f32, f32); 6] = [
    (-190., 4.),
    (-105., 2.4),
    (0., 7.),
    (86., 2.65),
    (142., 10.8),
    (171., 3.85),
];
pub const WORKS_PORTALS: [(f32, f32); 6] = [
    (-336., 6.5),
    (-212., 8.),
    (-57., 3.5),
    (70., 6.75),
    (224., 6.2),
    (358., 3.25),
];
pub fn crossings(works: bool) -> [Point; 6] {
    if works {
        WORKS_PORTALS.map(|(z, _)| [17., z])
    } else {
        CITY_PORTALS.map(|(x, _)| [x, 10. - 0.15 * x])
    }
}

// These are solid piers with a continuous base, not doors. A train
// between portals is real cover too. Gaps only occur at the marked roads.
pub fn railway(s: &mut MeshStream, works: bool) {
    let (portals, first, last, scale, h) = if works {
        (&WORKS_PORTALS, -450., 450., 1., 2.96)
    } else {
        (&CITY_PORTALS, -208., 195., 1.0111874, 4.16)
    };
    let f = if works {
        Frame::new(17., 0., 0., -FRAC_PI_2, 1.)
    } else {
        Frame::new(0., 0., 10., 0.15f32.atan(), 1.)
    };
    let dark = [0.112, 0.139, 0.183];
    let mut previous = first;
    for (k, (at, half)) in portals.iter().copied().chain([(last, 0.)]).enumerate() {
        let w = (at - half - previous) * scale;
        let frame = f.local(previous * scale, 0., 0., 0., 1.);
        previous = at + half;
        let ink = [ELECTRIC, RUBINE, ACID, HOT_PINK, ELECTRIC, ACID, RUBINE][k];
        let colour = if works {
            [0.29, 0.32, 0.29]
        } else {
            [0.315, 0.355, 0.389]
        };
        frame.box3(
            s,
            w * 0.5,
            -0.16,
            0.,
            w,
            h + 0.16,
            0.62,
            colour,
            if works { 138. } else { 113. },
        );
        if s.recording() {
            continue;
        }
        frame.box3(s, w * 0.5, h, 0., w + 0.06, 0.141, 0.79, dark, 3.);
        let bays = (w / 5.6).ceil() as usize;
        let step = w / bays as f32;
        for i in 0..=bays {
            let x = 0.187 + (w - 0.374) * i as f32 / bays as f32;
            frame.box3(s, x, -0.12, 0., 0.36, h + 0.24, 0.84, dark, 3.);
            if i == bays {
                continue;
            }
            for side in [-1., 1.] {
                let x = (i as f32 + 0.5) * step;
                let end = i == 0 || i + 1 == bays;
                frame.box3(
                    s,
                    x,
                    h - 0.62,
                    0.323 * side,
                    step - 0.32,
                    0.25,
                    0.052,
                    ink,
                    if works { 140. } else { 119. },
                );
                if end {
                    for j in 0..3 {
                        frame.box3(
                            s,
                            x + (j as f32 - 1.) * 0.38,
                            0.57,
                            0.336 * side,
                            0.23,
                            1.47,
                            0.069,
                            ink,
                            3.,
                        );
                    }
                } else if (i + k) % 3 == 1 {
                    frame.box3(
                        s,
                        x,
                        0.68,
                        0.375 * side,
                        2.12,
                        1.09,
                        0.15,
                        dark,
                        if works { 145. } else { 56. },
                    );
                    for j in 0..5 {
                        frame.box3(
                            s,
                            x,
                            0.76 + 0.214 * j as f32,
                            0.49 * side,
                            1.84,
                            0.059,
                            0.15,
                            colour,
                            3.,
                        );
                    }
                }
            }
        }
    }
}
