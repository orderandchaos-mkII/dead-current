//! Each coordinate is the intended parking bay or the base of a bridge
//! fitting. Project it onto the local kerb. A plan edit can close a bay,
//! but must never move the fish lorry into a neighbouring residential road.
use super::*;

enum Stop {
    Lane(Item, f32, f32),
    Span(Item, f32, f32),
    Edge(&'static str, f32, f32),
    Shoulder(&'static str, f32, f32),
    Barrier(&'static str, f32, f32),
}
use Stop::*;

const SWITCHYARD: &[Stop] = &[
    // Four crossings of the cut, north to south. Lead with the stopped
    // vehicle, then put the flood equipment on the other bank.
    Span(CREW, -16., -134.),
    Edge("flood-rack", -8., -138.),
    Edge("flood-rack", 14., -46.),
    Edge("street-fuse", 4., -42.),
    Edge("gabion", 23., 33.7),
    Edge("street-fuse", 33., 30.4),
    Span(LINE, 27., 149.),
    Edge("gabion", 38., 151.6),
    // From the Orbit stop to the coach garage and the Switch House.
    Lane(BUS, -51., -134.),
    Lane(CREW, 47., -119.),
    Lane(TRUCK, -34., -134.),
    Lane(PICKUP, 72., -164.),
    Lane(CRASH, 83., -140.),
    // The garage has pulled up just beyond the wreck. The portable
    // barrier leads approaching traffic past the damaged nose.
    Barrier("trestle", 87., -140.),
    Lane(SERVICE, 93., -141.),
    Lane(TRUCK, 109., -138.),
    // Coach layover on the Charcoal road. A linesman has set a
    // field truck beside the disabled car at the garage turn.
    Lane(SERVICE, 60., -139.),
    Lane(HARDTOP, 74., -141.),
    Lane(VAN, 60., -151.),
    Lane(LINE, 67., -159.),
    // North works, the bin round behind the Mile 9 diner, the timber mill.
    Lane(REFUSE, -96., -155.),
    Lane(TRUCK, -93., -111.),
    Lane(ROLLED, -108., -45.),
    Barrier("pinned-sleepers", -101., -39.),
    Lane(PICKUP, -36., -14.),
    Lane(VAN, -79., 16.),
    Lane(SHELL, -97., 46.),
    Lane(BUS, -89., -27.),
    // Crossing the sidings by the turnouts, small service vehicles
    // can still leave a lane for crews and the brake shop.
    Lane(LINE, -94., 147.),
    Lane(CREW, -59., 121.),
    Lane(TRUCK, 9., 133.),
    Lane(SERVICE, -57., 155.),
    Lane(LINE, 71., 151.),
    Lane(CRASH, 20., -136.),
    Lane(MAIL, 9., -158.),
    Lane(ROLLED, -14., 52.),
    // The level crossing itself must stay completely clear.
    Lane(LINE, -48., 171.),
    // A repair on the service road between the freight apron and the bank.
    Shoulder("gabion", 102., 63.),
    Shoulder("sandbag-high", 107., 78.),
];

const BREAKWATER: &[Stop] = &[
    // Island access. Western bus stranded towards Red Sluice, maintenance
    // motorcycle at the drain works. Fishing crews use the east causeway.
    Span(BUS, -53., 13.),
    Edge("flood-rack", -52., 27.),
    Edge("sandbag-high", -58., 31.),
    Span(BIKE, -30., 8.),
    Edge("gabion", -33., 12.),
    Edge("gabion", -30., 23.),
    Edge("street-fuse", -33., 31.),
    Span(LINE, 64., -65.),
    Edge("street-fuse", 67., -55.),
    Edge("gabion", 63., -48.),
    Edge("shore-power", 67., 5.),
    Edge("street-fuse", 63., 14.),
    Span(FISH, 66., 27.),
    Edge("gabion", 63., 37.),
    Edge("sandbag-high", 63., 51.),
    Edge("street-fuse", 67., 63.),
    // Two long landing stages. Flood stores, line supplies and stopped
    // bikes belong at the winches and the shore ends of these walkways.
    Edge("shore-power", 17., -7.),
    Span(BIKE, 21., -4.),
    Edge("sandbag-high", 26., -3.),
    Edge("street-fuse", 34., -6.),
    Edge("gabion", 42., -2.),
    Edge("sandbag-high", 84., -1.),
    Edge("street-fuse", 95., 3.),
    Span(BIKE, 100., 1.),
    Edge("shore-power", 106., 4.),
    Edge("shore-power", 7., 45.),
    Edge("street-fuse", 17., 42.),
    Edge("gabion", 27., 46.),
    Edge("gabion", 38., 43.),
    Edge("street-fuse", 84., 50.),
    Edge("sandbag-high", 94., 47.),
    Span(BIKE, 99., 51.),
    Edge("shore-power", 105., 49.),
    // Paved causeways between the landings. Leave the central junctions
    // open to the fishing lorries and keep the flood stores off the path.
    Shoulder("sandbag-high", 51., -4.),
    Shoulder("gabion", 74., -2.),
    Shoulder("sandbag-high", 48., 47.),
    Shoulder("gabion", 57., 44.),
    Shoulder("sandbag-high", 75., 48.),
    // East Ferry and TIDE stops. Long traffic goes by the northern ice
    // works and southern cold store. Collect the fish market bins at dusk.
    Lane(BUS, 96., -135.),
    Lane(BUS, 47., 113.),
    Lane(TRUCK, -76., -132.),
    Lane(FISH, -94., -114.),
    Lane(ROLLED, -30., -138.),
    Barrier("sandbag-high", -39., -137.),
    Lane(TRUCK, 32., -135.),
    Lane(SERVICE, 81., -132.),
    Lane(CRASH, -17., -174.),
    Barrier("drum-screen", -13., -167.),
    Lane(CREW, 80., -97.),
    Lane(PICKUP, -9., -76.),
    Lane(REFUSE, -67., 162.),
    Lane(TRUCK, -96., 114.),
    Lane(TRUCK, -29., 115.),
    Lane(FISH, -9., 152.),
    Lane(PICKUP, 107., 116.),
    Lane(SHELL, 92., 114.),
    Lane(MAIL, 71., -151.),
    Lane(FISH, -41., 151.),
    Lane(FISH, 83., 142.),
    Lane(VAN, -1., -80.),
    Lane(CREW, -24., -55.),
    // Both directions of the ice road feed the mill checkpoint.
    Lane(LINE, -14., -68.),
    Lane(SERVICE, -14., -82.),
    Lane(HARDTOP, 63., -133.),
    Lane(FISH, 19., -137.),
    // Net washing and the repair behind the pharmacy row.
    Lane(LINE, 7., 151.),
    Shoulder("gabion", -60., -23.),
    Shoulder("sandbag-high", -107., -18.),
    Lane(SERVICE, 76., 113.),
    // The last freight bay before the quay barrier. The sluice crew
    // started the same flood wall on both sides of the ramp.
    Lane(FISH, 120., 113.),
    Shoulder("sandbag-high", -58., 42.),
];

const MERIDIAN: &[Stop] = &[
    // Hotel drop-off, access to Night Press and the Luna service lanes.
    Lane(BUS, -102.5, -132.),
    Lane(VAN, -78., -144.),
    Lane(BUS, 25., -138.),
    Lane(REFUSE, -52., -132.),
    Lane(CRASH, -30., -137.),
    Barrier("trestle", -23., -138.),
    Lane(CAR, -8., -119.),
    Lane(LINE, 78., -115.),
    Lane(TRUCK, 105., -126.),
    // The shopping spine is a mix of local traffic and delivery vans.
    Lane(SHELL, -70., -74.),
    Lane(VAN, -67., -39.),
    Lane(VAN, -59., 57.),
    Lane(CAR, -6., -33.),
    Lane(VAN, -4., -5.),
    Lane(ROLLED, 105., 13.),
    Barrier("drum-screen", 98., 16.),
    // Cross-town market road and the late clinic collection.
    Lane(LINE, 52., 94.),
    Lane(CAR, 87., 66.),
    Lane(VAN, -88., 128.),
    Lane(MAIL, -29., 126.),
    Lane(VAN, 37., 128.),
    Lane(PICKUP, 97., 150.),
    Lane(CRASH, -47., 145.),
    Lane(MAIL, 88., 87.),
    Lane(SERVICE, 84., 48.),
    Lane(MAIL, -72., -78.),
    Lane(VAN, 16., 119.),
    // Night shift at the phone exchange. A 4×4 on the far
    // side of the hotel leaves the busier shopping lanes for cars.
    Lane(VAN, -6., -151.),
    Lane(LINE, 52., -158.),
    Lane(HARDTOP, -109., 87.),
    Lane(HARDTOP, 31., 174.),
    // Paper delivery across from RELAY 6 and a courier by the market.
    Lane(VAN, 44., -140.),
    Lane(MAIL, -48., 122.),
];

// A few marked bays belong to specific businesses. Reuse the planned
// wheel stop and heading, including the small skew of a parked car.
// The replacement still goes through the ordinary footprint check.
pub(in crate::dressing) fn staff_car(scene: &Scene, p: &AutoProp) -> Option<AutoProp> {
    if p.kind != "carpark_car" || p.asset_id != "saloon" {
        return None;
    }
    let addresses: &[(Item, f32, f32)] = match scene.name.as_str() {
        "switchyard" => &[
            (HARDTOP, 75., -88.),
            (MAIL, -115., -3.),
            (VAN, -87., 92.),
            (SERVICE, 82., -107.),
            (HARDTOP, 88., -127.),
            (LINE, 93., -107.),
        ],
        "breakwater-docks" => &[(FISH, -105., 78.), (HARDTOP, -5., -104.), (MAIL, 58., 127.)],
        "meridian-ward" => &[(MAIL, 43., 34.), (HARDTOP, -106., 27.)],
        _ => return None,
    };
    let &(item, _, _) = addresses
        .iter()
        .find(|&&(_, x, z)| (p.x - x).hypot(p.z - z) < 1.)?;
    let r = prop_box(p);
    let front = if item.0 == "street" { -r.front } else { r.front };
    at(item, r.c, front, p.kind)
}

pub(super) fn parking(
    plan: &mut Frontages,
    sites: &mut Sites,
    out: &mut Vec<AutoProp>,
    scene: &Scene,
    buildings: &[SolvedBuilding],
) {
    let staged = crate::raids::is_raid(&scene.name);
    // Alternate sides along exposed stretches. If an entrance or junction
    // rules out the first bay, try the opposite kerb and nearby stations.
    for r in plan
        .net
        .roads
        .iter()
        .filter(|r| available(r, scene) && r.is_tarmac)
    {
        let seed = hash_str(&r.uid) ^ scene.seed;
        let mut d = 8. + (seed % 6) as f32;
        let mut side = if seed & 1 == 0 { 1. } else { -1. };
        while d < r.total_len - 5. {
            let hash = hash_int((seed ^ d.to_bits()) as i32);
            if staged {
                let here = sample(r, d);
                let near = sites
                    .bodies
                    .iter()
                    .min_by(|a, b| a.outer.point_gap(here).total_cmp(&b.outer.point_gap(here)))
                    .map(|b| &buildings[b.index].spec);
                let industry = near
                    .is_some_and(|b| b.industrial || matches!(b.id, "garage" | "workshop" | "gas_station"));
                let shops = near.is_some_and(|b| b.shopfront || b.id == "post_office");
                let work = if scene.name == "switchyard" { CREW } else { SERVICE };
                let preferred = match hash % 10 {
                    0 if industry => work,
                    1 | 2 if industry => PICKUP,
                    1 if shops => MAIL,
                    2..=5 => VAN,
                    6..=7 => HARDTOP,
                    _ => CAR,
                };
                'bay: for choice in std::iter::once(preferred)
                    .chain([VAN, HARDTOP, MAIL, CAR].into_iter().filter(|&i| i != preferred))
                {
                    let separation = match choice {
                        MAIL => 54.,
                        PICKUP | SERVICE | CREW => 45.,
                        VAN => 16.,
                        HARDTOP => 26.,
                        _ => 12.,
                    };
                    if choice == MAIL && !shops && !industry {
                        continue;
                    }
                    for offset in [0., 3., -3., 6.] {
                        let s = d + offset;
                        if s < 3. || s > r.total_len - 3. || !plan.exposed(sample(r, s), 4.) {
                            continue;
                        }
                        for sign in [side, -side] {
                            let Some(p) = plan.park(r, s, sign, choice) else {
                                continue;
                            };
                            if out.iter().any(|other| {
                                other.asset_id == choice.1
                                    && (p.x - other.x).hypot(p.z - other.z) < separation
                            }) {
                                continue;
                            }
                            if plan.place(sites, out, p) {
                                side = -sign;
                                break 'bay;
                            }
                        }
                    }
                }
                d += 9. + (hash % 6) as f32;
                continue;
            }
            let item = match hash % 10 {
                0 => TRUCK,
                1..=5 => VAN,
                _ => CAR,
            };
            'bay: for offset in [0., 3., -3., 6.] {
                let s = d + offset;
                if !plan.exposed(sample(r, s), 4.8) {
                    continue;
                }
                for sign in [side, -side] {
                    for choice in std::iter::once(item).chain((item != CAR).then_some(CAR)) {
                        if let Some(p) = plan.park(r, s, sign, choice) {
                            if plan.place(sites, out, p) {
                                side = -sign;
                                break 'bay;
                            }
                        }
                    }
                }
            }
            d += 14. + (hash % 6) as f32;
        }
    }
}

pub(super) fn stage(plan: &mut Frontages, sites: &mut Sites, out: &mut Vec<AutoProp>, scene: &Scene) {
    let stops = match scene.name.as_str() {
        "switchyard" => SWITCHYARD,
        "breakwater-docks" => BREAKWATER,
        "meridian-ward" => MERIDIAN,
        _ => return,
    };
    for stop in stops {
        let (item, x, z, kind) = match *stop {
            Lane(i, x, z) => (i, x, z, "street_car"),
            Span(i, x, z) => (i, x, z, "bridge_vehicle"),
            Edge(id, x, z) => (("street", id), x, z, "bridge_box"),
            Barrier(id, x, z) | Shoulder(id, x, z) => (("street", id), x, z, "road_barrier"),
        };
        let target = vec2(x, z);
        let Some(m) = measured(item.0, item.1) else {
            continue;
        };
        let edge = matches!(stop, Edge(..));
        let shoulder = matches!(stop, Shoulder(..));
        let bridge = edge || matches!(stop, Span(..));
        let half = m.bounds[if edge || shoulder { 0 } else { 2 }] * 0.5;
        let mut bays = Vec::new();
        for r in plan.net.roads.iter().filter(|r| available(r, scene)) {
            if !r.is_tarmac && !edge && !shoulder && !matches!(item, LINE | FISH | BIKE | MAIL) {
                continue;
            }
            let Some((i, q)) = r
                .pts
                .windows(2)
                .enumerate()
                .map(|(i, seg)| (i, Line::new(seg[0].into(), seg[1].into()).closest(target)))
                .min_by(|a, b| {
                    a.1.distance_squared(target)
                        .total_cmp(&b.1.distance_squared(target))
                })
            else {
                continue;
            };
            if q.distance(target) > r.half_w + r.sidewalk_w {
                continue;
            }
            let station = r.dists[i] + q.distance(r.pts[i].into());
            for step in -12..=12 {
                let d = station + step as f32 * 0.5;
                if d < half + 1. || d > r.total_len - half - 1. {
                    continue;
                }
                if bridge && !on_deck(r, d, half, sites, plan.terrain) {
                    continue;
                }
                let side = (sample(r, d + 1.) - sample(r, d - 1.))
                    .perp()
                    .dot(target - q)
                    .signum();
                for sign in [side, -side] {
                    if sign != side && item == BUS && !bridge {
                        continue;
                    }
                    let prop = if edge {
                        plan.bridge(r, d, sign, item)
                    } else {
                        plan.kerb(r, d, sign, item, shoulder)
                    };
                    if let Some(mut p) = prop {
                        p.kind = kind;
                        let score = prop_box(&p).c.distance_squared(target);
                        bays.push((score, p));
                    }
                }
            }
        }
        bays.sort_by(|a, b| a.0.total_cmp(&b.0));
        for (_, p) in bays {
            if plan.place(sites, out, p) {
                break;
            }
        }
    }
}
