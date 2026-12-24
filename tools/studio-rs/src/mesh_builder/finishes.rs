//! Keep the original swatch identity when a prop is repainted. The two
//! source libraries use different palettes, including several shared inks
//! (e.g. the brass pigment also marks the slats on a packing pallet).
//! Values are decoded in scene.frag. Zero is unclassified legacy geometry.
#[derive(Debug, PartialEq, Copy, Clone)]
#[repr(u8)]
enum Finish {
    Paint = 1,
    Timber,
    Stone,
    Cloth,
    Rubber,
    Leaf,
    Glass,
    Metal,
    Boards,
    Canopy,
}

fn classify(source: &str, id: &str, colour: u32) -> Finish {
    use Finish::*;
    if matches!(source, "street" | "review") {
        // tools/streets/form.py and build-new-props.cjs
        // Grass, reed heads and briars share several tree swatches. Give
        // only the street tree crowns the deeper light of the outer woods.
        let foliage = if matches!(id, "wind-pine" | "ash" | "pollard" | "apple" | "windthrow") {
            Canopy
        } else {
            Leaf
        };
        return match colour {
            0xb54049 | 0xf3daba if id=="market-cart" => Cloth,
            // Shared pigments on corrugated card, transport strapping,
            // iron and stone need different roughness in the rain.
            0x82746d | 0xb99b7f | 0xddbb97 | 0xebe1bd | 0xc48554
                if matches!(id,"carton-load"|"freight-unload") => Cloth,
            0x435367 | 0x738294 | 0x874733 | 0xabacaa | 0x547481
                if matches!(id,"iron-beams"|"drum-screen"|"dustbin"|"tin-drum"|
                    "filled-drum"|"tipped-bin"|"pinned-sleepers"|"watchtower"|
                    "freight-through"|"freight-unload"|"freight-stack") => Metal,
            0x223745 | 0x375462 | 0x477971 => Glass,
            0x553632 | 0x473639 | 0x92543d | 0xc48554 => match id {
                "log-crib" | "sleepers" | "park-seat" | "flatbed" | "dinghy"
                | "crew-pickup" | "trestle" | "machine-crate" | "pinned-sleepers" => Boards,
                _ => Timber,
            },
            0x36605a | 0x699873 | 0x1c4148 | 0x47786f | 0x728558 | 0xb2c573 => foliage,
            0x2c5964 | 0xb09051 if matches!(id, "rushes" | "wind-pine" | "windthrow" | "thorn" | "haycart") => {
                foliage
            }
            _ if matches!(id, "sandbag" | "sandbag-row" | "sandbag-corner" | "sandbag-high" | "burst-sack") => Cloth,
            0x52535a | 0x87878b | 0xb4a494 | 0x82746d | 0xcfbda5 | 0x383844 => Stone,
            0xb85d3b if id != "freight-box" => Stone,
            0x738294 | 0xabacaa | 0xb99b7f | 0x976239 => Metal,
            _ if matches!(
                id,
                "oilskins" | "sacks" | "sandbank" | "awning" | "handbills"
            ) =>
            {
                Cloth
            }
            0x252738 | 0x333648 | 0x101427
                if matches!(
                    id,
                    "tyre"
                        | "tyre-pile"
                        | "flatbed"
                        | "line-van"
                        | "saloon-86"
                        | "route-bus"
                        | "line-truck"
                        | "courier"
                        | "hardtop"
                        | "service-pickup"
                        | "pickup"
                        | "crew-pickup"
                        | "dock-truck"
                        | "front-impact"
                        | "burnt-shell"
                        | "rolled-van"
                        | "wreck-stack"
                        | "gen-trailer"
                        | "dustcart-bin"
                        | "bulk-bin"
                        | "tipped-bin"
                        | "haycart"
                ) =>
            {
                Rubber
            }
            _ => Paint,
        };
    }
    // Original prop library. Select the swatch before the street-fuse
    // or fleet body tint is applied, so tyres and glazing stay distinct.
    match colour {
        0x102f32 => Glass,
        _ if matches!(id, "brick-wall" | "concrete-wall" | "broken-wall" | "font") => Stone,
        _ if matches!(
            id,
            "authority-flag"
                | "welding-curtain"
                | "carton"
                | "Duffel"
                | "sofa"
                | "umbrella"
                | "stitched-rabbit"
                | "hymnal"
                | "receipt-roll"
                | "returned-mail"
        ) =>
        {
            Cloth
        }
        0xaa8164 | 0xe8c59d
            if matches!(
                id,
                "pallet"
                    | "crate"
                    | "cable-reel"
                    | "workbench"
                    | "chair"
                    | "changing-bench"
                    | "desk"
                    | "park-bench"
                    | "pew"
                    | "shelves"
                    | "wall-shelf"
                    | "WeaponCrate"
                    | "Produce"
            ) =>
        {
            Boards
        }
        _ if matches!(id, "timber-fence" | "cupboard" | "lectern" | "organ") => Timber,
        0x0b0c17 | 0x171e2d
            if matches!(
                id,
                "saloon"
                    | "truck"
                    | "van"
                    | "motorbike"
                    | "tractor"
                    | "garbage-truck"
                    | "pallet-jack"
                    | "wire-bundle"
                    | "cable-reel"
                    | "tube-flex"
                    | "tube-loop"
                    | "wheelchair"
            ) =>
        {
            Rubber
        }
        0xaa8164 => Metal,
        _ => Paint,
    }
}

// The high nibble records the long axis of sawn boards. Both triangles
// of a plank cover its full local span. Use the span rather than the
// diagonal, whose direction changes between the two halves.
fn grain_axis(face: &[f32], yaw: f32) -> u8 {
    let span = |i: usize| {
        let (a, b, c) = (face[i], face[10 + i], face[20 + i]);
        a.max(b).max(c) - a.min(b).min(c)
    };
    let axis = if span(0) >= span(2) { 0 } else { 8 };
    ((axis - (yaw * (16. / std::f32::consts::PI)).round() as i32) & 15) as u8
}

// As for the wire strands, the unused fraction survives subdivision and
// rounds to the original Studio material. Only the district writer unpacks it.
pub(super) fn tagged(source: &str, id: &str, face: &[f32], yaw: f32) -> f32 {
    let mat = face[9];
    if mat != 13.0 {
        return mat;
    }
    let [r, g, b] = [face[6], face[7], face[8]].map(|v| (v * 255.).round().clamp(0., 255.) as u32);
    let finish = classify(source, id, r << 16 | g << 8 | b);
    let axis = if finish == Finish::Boards {
        grain_axis(face, yaw)
    } else {
        0
    };
    mat + (finish as u8 | (axis << 4)) as f32 / 1024.
}

pub(crate) fn packed(mat: f32) -> u8 {
    if (13.0..13.25).contains(&mat) {
        ((mat - 13.) * 1024.).round() as u8
    } else {
        0
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn finishes_preserve_editor_ids_and_emissives() {
        let mut panel = [0.; 30];
        panel[6..9].copy_from_slice(&[34., 55., 69.].map(|v| v / 255.));
        for id in [0., 1., 3., 13., 77., 82., 86.] {
            panel[9] = id;
            let mat = tagged("street", "line-van", &panel, 0.);
            assert_eq!(mat.round(), id);
            assert_eq!(packed(mat), if id == 13. { Finish::Glass as u8 } else { 0 });
        }
        assert_eq!(packed(13.), 0);
    }

    #[test]
    fn a_rotated_plank_keeps_its_axis_and_original_material() {
        let mut plank = [0.; 30];
        plank[6..9].copy_from_slice(&[170., 129., 100.].map(|v| v / 255.));
        plank[9] = 13.;
        plank[10] = 1.3;
        plank[22] = 0.14;
        for axis in 0..16 {
            let yaw = -(axis as f32) * std::f32::consts::PI / 16.;
            let mat = tagged("prop", "pallet", &plank, yaw);
            assert_eq!(mat.round(), 13.);
            assert_eq!(packed(mat) >> 4, axis);
            assert_eq!(packed(mat) & 15, Finish::Boards as u8);
        }
    }

    #[test]
    fn only_tree_foliage_gets_the_canopy_finish() {
        use Finish::*;
        let mut face = [0.; 30];
        face[9] = 13.;
        face[6..9].copy_from_slice(&[28., 65., 72.].map(|v| v / 255.));
        for id in ["wind-pine", "pollard", "ash", "apple", "windthrow"] {
            let tag = tagged("street", id, &face, 1.8);
            assert_eq!(tag.round(), 13.);
            assert_eq!(packed(tag), 10); // CANOPY in scene.frag
            assert_eq!(classify("street", id, 0x473639), Timber);
        }
        assert_eq!(classify("street", "wind-pine", 0x2c5964), Canopy);
        assert_eq!(classify("street", "apple", 0xda655d), Paint);
        assert_eq!(classify("street", "pollard", 0xc48554), Timber);
        assert_eq!(classify("street", "rushes", 0x699873), Leaf);
        assert_eq!(classify("street", "thorn", 0x1c4148), Leaf);
        assert_eq!(classify("street", "haycart", 0xb09051), Leaf);
    }

    #[test]
    fn vehicle_and_furniture_swatches_are_not_interchangeable() {
        use Finish::*;
        assert_eq!(classify("street", "line-van", 0x252738), Rubber);
        assert_eq!(classify("street", "sacks", 0x252738), Cloth);
        assert_eq!(classify("prop", "pallet", 0xaa8164), Boards);
        assert_eq!(classify("prop", "drum", 0xaa8164), Metal);
        assert_eq!(classify("street", "ash", 0x473639), Timber);
        assert_eq!(classify("street", "ash", 0x699873), Canopy);
        assert_eq!(classify("street", "field-stone", 0x87878b), Stone);
    }
}
