//! Surveyed positions. The shared fleet goes through the ordinary Studio asset
//! path (including its vaulting, lamp and destruction data). Heavy plant uses
//! the very same sections as its indoor counterpart, at the local ground datum.
use super::*;

#[derive(Deserialize)]
struct Load(String, f32, f32, f32, #[serde(default)] f32);

fn manifest() -> impl Iterator<Item = &'static Load> {
    type Survey = std::collections::BTreeMap<String, Vec<Load>>;
    static BOOK: OnceLock<Survey> = OnceLock::new();
    BOOK.get_or_init(|| {
        serde_json::from_str(include_str!(
            "../../../../design/maps/blackpine/freight.json"
        ))
        .expect("freight positions")
    })
    .values()
    .flatten()
    .filter(|Load(id,x,z,..)| {
        let (x,z)=(*x,*z);
        if !matches!(id.as_str(),"Pine"|"Fir"|"Spruce"|"Snag"|"Crag"|"Ridge"|"Stone"|"Fell") {
            return true;
        }
        // The tree line continues past the fence. Only leave space
        // for the fence itself and the two clearings at each turnout.
        let outline = crate::cordon::BLACKPINE;
        !crate::cordon::outside(outline,x,z,0.) ||
                          crate::cordon::outside(outline,x,z,1.)
    })
}

pub(super) fn street(p: &mut Plan) {
    for Load(id, x, z, degrees, rise) in manifest() {
        if !id.as_bytes()[0].is_ascii_lowercase() {
            continue;
        }
        let mut title = id.replace('-', " ");
        title.get_mut(..1).unwrap().make_ascii_uppercase();
        let angle = degrees.to_radians();
        if matches!(
            id.as_str(),
            "saloon" | "truck" | "motorbike" | "garbage-truck" | "van" | "tractor" | "phone-booth"
        ) {
            let model = crate::assets::measured("prop", id).expect("vehicle or call box");
            p.0.props.push(crate::model::PlacedProp {
                uid: format!("works_fleet_{}", p.0.props.len()),
                source: "prop".into(),
                asset_id: id.clone(),
                title,
                x: *x,
                z: *z,
                angle,
                y: *rise,
                scale: 1.,
                bounds: model.bounds,
            });
        } else {
            p.furnishing(id, &title, [*x, *z], angle);
            p.0.props.last_mut().unwrap().y = *rise;
        }
    }
}

pub(crate) fn collection_points(mut place: impl FnMut(Frame, &str)) {
    for &Load(ref id, x, z, a, _) in manifest() {
        let kind = match id.as_str() {
            "Bin" => "bins",
            k @ ("Generator" | "Barrier" | "Screen") => k,
            _ => continue,
        };
        place(at(x, z, a.to_radians()), kind);
    }
}

pub(super) fn lamps(urban: &mut UrbanContext) {
    for &Load(ref id, x, z, a, _) in manifest() {
        let yard = id == "Flood";
        if id == "Light" || yard {
            urban.street_lamps.push(crate::urban_wfc::StreetLamp {
                x,
                z,
                angle: a.to_radians(),
                warm: !yard && (x < 68. || z < -38. || z > 341.),
                yard,
            });
        }
    }
}

// Use the survey position for repeatable wear and paint. Moving one stack
// cannot recolour half the sawmill or change any other section's silhouette.
pub(super) fn variation(x: f32, z: f32) -> usize {
    let v = ((x * 8.) as i32).wrapping_mul(5189111) ^ ((z * 8.) as i32).wrapping_mul(982451653);
    (v as u32 ^ (v as u32 >> 15)) as usize
}

pub(super) fn assemble(s: &mut MeshStream, solved: &SolvedScene) {
    for &Load(ref id, x, z, a, rise) in manifest() {
        let k = id.as_str();
        if k == "shelter" && z > 197. {
            // Attach the N4 timetable to its own stop in the actual fleet.
            if !s.recording() {
                let g = Frame::new(x, solved.terrain.height(x, z) + 0.09, z, a.to_radians(), 1.);
                for side in [-1., 1.] {
                    g.box3(s, side * 0.513, 2.71, 0., 0.079, 0.881, 0.085, BLUED, STEEL)
                }
                plaque(s, offset(g, 0., 3.089, 0., 0.), 86, 1.781, false);
            }
        }
        if id.as_bytes()[0].is_ascii_lowercase() || matches!(k, "Light" | "Flood") {
            continue;
        }
        let v = variation(x, z);
        let y = solved.terrain.height(x, z) + rise;
        let f = Frame::new(x, y, z, a.to_radians(), 1.);
        let paint = [BLUED, IRON, COACH, GREEN, OXIDE, RUST, BLUE][v % 7];
        match k {
            "Spruce" | "Pine" | "Fir" | "Snag" => stand::tree(s, f, k, v),
            _ if k.starts_with("Guide") => guide(s, f, k[5..].parse().expect("guide plate")),
            "Carrier" => vehicles::carrier(s, f, 2),
            "Pickup" => vehicles::pickup(s, f, paint, false),
            "Post" | "Station" | "Gatehouse" => security::post(s, f, k),
            "Coil" => plant::coil(
                s,
                f,
                1.2 + 0.079 * (v % 4) as f32,
                [IRON, BLUED, RUST][v % 3],
            ),
            "Pallet" => plant::pallet(s, f, if v % 5 == 0 { 3 } else { 2 }),
            "Group" => {
                for side in [-1., 1.] {
                    plant::pallet(
                        s,
                        offset(f, 1.36 * side, 0., 0., 0.),
                        if side < 0. { 2 } else { 3 },
                    );
                }
            }
            "Box" => plant::case(s, f, 1.32, 1.39, 1.12, v % 4 == 0),
            "Logs" | "Logpile" | "Lumber" | "Logwall" => stacks::timber(s, f, k, v),
            "Plate" | "Steel" | "Rack" | "Roll" | "Crib" | "Skid" | "Tie" | "SteelHigh" => {
                stacks::metal(s, f, k, v)
            }
            "Silo" | "Ladle" | "Boiler" | "Tank" | "Transformer" => {
                stacks::process(s, f, k, v, paint)
            }
            "Filter" | "Bin" | "Generator" | "Signal" | "Planter" | "Bunker" | "Shrubs" => {
                stacks::utility(s, f, k, v, paint)
            }
            "Barrier" | "Block" | "Rail" | "Fence" | "Screen" | "Return" => {
                security::screen(s, f, k, v)
            }
            "Crag" | "Ridge" | "Stone" | "Fell" => forest::rock(s, f, k, v),
            _ => panic!("Missing scenery section for {k}"),
        }
    }
}

pub(crate) fn trees() -> impl Iterator<Item = (f32, f32, f32, f32)> {
    manifest().filter_map(|&Load(ref k, x, z, ..)| {
        if !matches!(k.as_str(), "Spruce" | "Pine" | "Fir" | "Snag") {
            return None;
        }
        let (r, h) = stand::size(k, variation(x, z));
        Some((x, z, r, h))
    })
}

fn guide(s: &mut MeshStream, f: Frame, id: u8) {
    let foot = id == 63;
    let y = if foot { 2.18 } else { 4.49 };
    let w = if foot { 2.28 } else { 5.34 };
    let h = w * 0.4375;
    f.box3(s, 0., 0., 0., 0.622, 0.878, 0.625, CEMENT, CAST);
    f.box3(s, 0., 0.817, 0., 0.387, y + h - 0.966, 0.381, IRON, STEEL);
    if s.recording() {
        return;
    }
    let dx = if foot { 0. } else { 2.691 };
    for t in [0.15, h - 0.15] {
        f.box3(s, dx, y + t, 0., w + 0.361, 0.193, 0.318, BLUED, STEEL);
    }
    plaque(s, offset(f, dx, y, 0.261, 0.), id, w, false);
    if !foot {
        for x in [1.123, 4.27] {
            f.box3(s, x, y - 0.188, 0.39, 0.097, 0.158, 0.991, IRON, STEEL);
            batten(s, offset(f, x, y - 0.171, 0.858, SOUTH), 1.633, ICE);
        }
        bar(
            s,
            f,
            [0., y - 0.961, 0.],
            [1.62, y + 0.038, 0.],
            0.122,
            BLUED,
        );
    }
}
