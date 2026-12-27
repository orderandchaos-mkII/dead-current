//! Fitted furniture measured from the NW corner of each tenant's ground
//! plan. The plan, the raid and the field book share the same dimensions.
use super::*;
use crate::{footprint::FLOOR, wfc_solver::SolvedBuilding};
#[derive(Clone, Copy)]
enum Kit {
    Scales,
    Chart,
    Saw,
    Kiln,
    Urn,
    Radio,
    Winch,
    Engine,
    Stove,
    Gunrack,
    Washer,
    Arc,
    Scope,
    Gurney,
    Crate,
    Tank,
    Panel,
    Spares,
    Guns,
    Model,
    Rotor,
    Rig,
    Till,
    Belt,
    Signal,
    Waybill,
    Card,
    Cartons,
    Treads,
    Optic,
    Laser,
    Desk,
    Bunk,
    Stereo,
}
use Kit::*;

type Placement = (&'static str, u32, Kit, f32, f32, i8, f32, f32);
#[rustfmt::skip]
const FIT:&[Placement]=&[
    ("A01",0,Scales,7.0,6.5,1,2.076,0.909),
    ("A01",1,Chart,16.0,3.0,-1,3.087,1.258),
    ("A02",0,Saw,19.886,12.0,-1,2.076,0.909),
    ("A03",0,Kiln,7.762,25.887,2,2.076,0.909),
    ("A04",0,Scales,17.0,13.5,2,2.076,0.909),
    ("A05",0,Urn,17.0,4.0,-1,2.076,0.909),
    ("A05",1,Radio,9.88,16.356,2,2.076,0.909),
    ("A06",0,Winch,15.0,3.0,-1,2.076,0.909),
    ("A07",0,Engine,14.0,3.0,0,2.076,0.909),
    ("A08",0,Urn,5.0,13.5,1,1.100,0.639),
    ("A09",0,Stove,14.5,15.5,2,2.076,0.909),
    ("A09",1,Gunrack,0.999,10.0,1,3.087,1.258),
    ("A10",0,Winch,2.5,2.0,0,2.076,0.909),
    ("A11",0,Washer,13.5,2.5,-1,2.076,0.909),
    ("B01",0,Arc,11.0,6.5,1,3.087,1.258),
    ("B01",1,Scope,12.0,10.0,-1,2.076,0.909),
    ("B02",0,Winch,3.0,4.0,1,2.076,0.909),
    ("B03",0,Saw,23.063,14.5,-1,2.076,0.909),
    ("B04",0,Scales,1.408,2.236,0,2.076,0.909),
    ("B05",0,Gurney,13.5,15.0,2,3.087,1.258),
    ("B05",1,Scope,13.0,15.0,2,2.076,0.909),
    ("B06",0,Engine,7.056,1.177,0,2.076,0.909),
    ("B07",0,Kiln,18.0,12.5,-1,2.076,0.909),
    ("B08",0,Urn,2.5,13.5,2,2.076,0.909),
    ("B09",0,Crate,2.5,1.5,0,2.076,0.909),
    ("B10",0,Saw,5.0,5.0,1,2.076,0.909),
    ("B11",0,Tank,14.0,3.0,0,2.076,0.909),
    ("B12",0,Panel,11.0,8.0,-1,2.076,0.909),
    ("B12",1,Spares,18.0,4.0,-1,2.076,0.909),
    ("C01",0,Guns,20.0,3.5,0,3.087,1.258),
    ("C01",1,Model,5.5,4.5,0,2.076,0.909),
    ("C02",0,Rotor,7.0,13.5,1,2.076,0.909),
    ("C03",0,Tank,7.0,2.0,1,1.575,0.784),
    ("C04",0,Rig,17.062,21.0,-1,2.076,0.909),
    ("C05",0,Rig,17.062,4.585,-1,2.076,0.909),
    ("C06",0,Spares,21.0,12.0,2,2.076,0.909),
    ("C07",0,Rotor,15.528,19.886,2,2.076,0.909),
    ("C08",0,Urn,6.0,7.0,0,2.076,0.909),
    ("C09",0,Stove,17.5,3.0,-1,2.076,0.909),
    ("C09",1,Model,18.0,14.5,-1,2.076,0.909),
    ("C10",0,Rotor,10.5,4.0,0,2.076,0.909),
    ("C11",0,Washer,11.0,13.0,2,2.076,0.909),
    ("C12",0,Till,7.5,7.5,2,1.575,0.784),
    ("D01",0,Belt,14.0,14.0,-1,3.087,1.258),
    ("D01",1,Signal,5.5,23.5,2,2.076,0.909),
    ("D02",0,Waybill,10.5,13.0,0,2.076,0.909),
    ("D03",0,Engine,17.0,11.0,2,2.076,0.909),
    ("D04",0,Scales,7.5,27.0,2,2.076,0.909),
    ("D05",0,Waybill,12.5,3.0,-1,2.076,0.909),
    ("D06",0,Card,9.5,10.5,1,2.076,0.909),
    ("D07",0,Cartons,1.5,2.5,1,2.076,0.909),
    ("D08",0,Urn,13.0,11.0,-1,2.076,0.909),
    ("D09",0,Signal,4.5,1.5,0,2.076,0.909),
    ("D10",0,Kiln,8.5,16.5,2,2.076,0.909),
    ("D11",0,Radio,2.0,8.0,1,2.076,0.909),
    ("D12",0,Rig,11.5,16.5,2,2.076,0.909),
    ("D13",0,Cartons,15.5,21.0,-1,2.076,0.909),
    ("E01",0,Treads,3.5,6.5,1,3.087,1.258),
    ("E01",1,Chart,4.5,13.0,2,3.087,1.258),
    ("E02",0,Scope,2.0,11.5,1,2.076,0.909),
    ("E03",0,Panel,2.5,14.176,2,2.076,0.909),
    ("E04",0,Tank,25.887,11.5,-1,2.076,0.909),
    ("E05",0,Kiln,5.413,6.35,1,2.076,0.909),
    ("E06",0,Urn,20.176,4.938,-1,2.076,0.909),
    ("E07",0,Treads,1.5,2.5,1,2.272,1.104),
    ("E08",0,Spares,13.5,2.5,-1,2.076,0.909),
    ("F01",0,Optic,5.0,6.5,0,3.087,1.258),
    ("F01",1,Laser,11.0,15.0,2,3.087,1.258),
    ("F02",0,Scope,6.0,13.0,2,2.076,0.909),
    ("F03",0,Crate,1.177,2.0,1,2.076,0.909),
    ("F04",0,Radio,3.0,16.5,1,2.076,0.909),
    ("F05",0,Waybill,2.0,3.0,1,2.076,0.909),
    ("F06",0,Laser,12.0,15.5,2,3.087,1.258),
    ("F07",0,Card,2.5,1.5,0,2.076,0.909),
    ("G01",0,Urn,8.237,12.351,-1,2.076,0.909),
    ("G01",1,Chart,12.856,14.766,2,3.087,1.258),
    ("G02",0,Stove,5.766,14.822,1,2.076,0.909),
    ("G02",1,Desk,13.5,16.0,-1,2.076,0.909),
    ("G03",0,Gurney,16.884,17.5,-1,3.087,1.258),
    ("G04",0,Stove,19.886,14.469,-1,2.076,0.909),
    ("G04",2,Stereo,20.176,7.762,-1,2.076,0.909),
    ("G05",0,Washer,15.528,13.885,2,2.076,0.909),
    ("G06",0,Till,13.5,5.5,-1,2.076,0.909),
    ("G07",0,Till,13.5,8.5,-1,2.076,0.909),
    ("G08",0,Engine,7.0,9.5,1,2.076,0.909),
    ("G09",0,Panel,15.0,15.0,-1,2.076,0.909),
    ("G09",1,Radio,13.0,15.0,-1,2.076,0.909),
    ("G10",0,Stereo,7.5,4.0,1,1.575,0.784),
    ("G11",0,Cartons,14.176,24.706,-1,2.076,0.909),
    ("H01",0,Gunrack,9.0,4.5,-1,3.087,1.258),
    ("H02",0,Washer,5.0,8.0,1,2.076,0.909),
    ("H03",0,Urn,11.0,3.5,0,2.076,0.909),
    ("H04",0,Gurney,0.999,15.327,1,3.087,1.258),
    ("H05",0,Rotor,1.177,2.5,1,2.076,0.909),
    ("H06",0,Gunrack,1.33,8.5,1,3.087,0.79),
    ("H07",0,Radio,2.0,17.5,1,2.076,0.909),
    ("H07",1,Chart,8.5,0.999,0,3.087,1.258),
    ("H08",0,Spares,5.0,2.0,0,2.076,0.909),
    ("H09",0,Desk,2.0,3.0,1,2.076,0.909),
    ("H10",0,Signal,7.5,7.5,0,2.076,0.909),
];

impl Kit {
    fn name(self) -> &'static str {
        match self {
            Scales => "weigh-ticket",
            Chart => "plot-board",
            Saw => "saw-wheel",
            Kiln => "heat-control",
            Urn => "coffee-urn",
            Radio => "scrambler",
            Winch => "drum-winder",
            Engine => "engine-stand",
            Stove => "hob",
            Gunrack => "rifle-store",
            Washer => "spin-dryer",
            Arc => "furnace-desk",
            Scope => "microscope",
            Gurney => "burns-gurney",
            Crate => "packing-case",
            Tank => "gas-bank",
            Panel => "breaker-panel",
            Spares => "parts-index",
            Guns => "rifle-vise",
            Model => "model-garage",
            Rotor => "armature",
            Rig => "clamp-stand",
            Till => "checkout",
            Belt => "parcel-scale",
            Signal => "lever-frame",
            Waybill => "in-trays",
            Card => "punch-rack",
            Cartons => "sorting-bins",
            Treads => "idler-stand",
            Optic => "collimator",
            Laser => "test-rail",
            Desk => "writing-desk",
            Bunk => "tubular-bunk",
            Stereo => "stereo-deck",
        }
    }
}

fn fittings(id: &'static str) -> impl Iterator<Item = Placement> {
    let bunks =
        super::dorms::rows(id)
            .iter()
            .copied()
            .flat_map(move |(x, z, dx, dz, turn, count)| {
                (0..count).map(move |n| {
                    (
                        id,
                        1,
                        Bunk,
                        x + dx * n as f32,
                        z + dz * n as f32,
                        turn,
                        2.49,
                        1.16,
                    )
                })
            });
    FIT.iter().copied().filter(move |p| p.0 == id).chain(bunks)
}
pub(crate) fn floor_kit(
    id: &'static str,
    level: u32,
) -> impl Iterator<Item = (&'static str, [f32; 5])> {
    fittings(id).filter_map(move |(_, j, k, x, z, r, w, d)| {
        (j == level).then_some((k.name(), [x, z, w, d, r as f32 * EAST]))
    })
}

fn room(b: &SolvedBuilding) -> Frame {
    let f = Frame::new(
        b.world_bounds.cx,
        b.base_y,
        b.world_bounds.cz,
        b.xform.angle,
        1.,
    );
    offset(f, -b.bounds.w * 0.5, FLOOR, -b.bounds.d * 0.5, 0.)
}
fn position(b: &SolvedBuilding, f: Frame, p: Placement) -> Frame {
    let (_, level, _, x, z, yaw, ..) = p;
    offset(
        f,
        x,
        level as f32 * b.style.story_height,
        z,
        yaw as f32 * EAST,
    )
}

pub(super) fn build(s: &mut MeshStream, world: &SolvedScene) {
    for b in &world.buildings {
        equipment(s, b, room(b))
    }
}

pub(crate) fn equipment(s: &mut MeshStream, b: &SolvedBuilding, base: Frame) {
    let Some(o) = b.occupant else { return };
    for p in fittings(o.door_code()) {
        let (_, _, k, _, _, _, w, d) = p;
        let f = position(b, base, p);
        if s.recording() {
            let h = match k {
                Gurney => 0.901,
                Crate | Cartons => 1.284,
                Bunk => 2.05,
                Gunrack => 1.813,
                Tank | Panel | Washer | Spares => 1.654,
                _ => DESK,
            };
            f.box3(s, 0., 0., 0., w, h, d, BLUED, PANEL);
            if matches!(k, Arc | Signal | Card | Belt | Optic | Guns) {
                f.box3(
                    s,
                    0.,
                    DESK,
                    -d * 0.432,
                    w * 0.94,
                    if matches!(k, Guns | Optic) {
                        0.79
                    } else {
                        1.201
                    },
                    0.115,
                    BLUED,
                    STEEL,
                );
            }
            if matches!(
                k,
                Saw | Winch
                    | Engine
                    | Rotor
                    | Treads
                    | Scope
                    | Rig
                    | Stereo
                    | Kiln
                    | Radio
                    | Model
                    | Desk
                    | Till
                    | Laser
            ) {
                let x = if matches!(k, Treads | Rotor | Winch | Laser) {
                    0.
                } else {
                    -0.16 * w
                };
                f.box3(s, x, DESK, 0., w * 0.576, 0.561, d * 0.62, IRON, STEEL);
            }
            continue;
        }
        let start = s.verts.len();
        match k {
            Bunk | Gurney => cot(s, f, k, w, d),
            Crate | Cartons => packing(s, f, k, w, d),
            Gunrack => armoury(s, f, w, d),
            Tank | Panel | Washer | Spares => cabinet(s, f, k, w, d),
            _ => {
                let dye = match o.door_code().as_bytes()[0] {
                    b'A' => GREEN,
                    b'B' => OXIDE,
                    b'C' => BLUE,
                    b'D' => IRON,
                    b'F' => COACH,
                    b'G' => RUST,
                    _ => OLIVE,
                };
                table(s, f, w, d, dye, k);
                let g = offset(f, 0., DESK, 0., 0.);
                match k {
                    Guns | Optic | Laser => alignment(s, g, w, d, k),
                    Saw | Winch | Engine | Rotor | Treads | Rig | Scales => machine(s, g, k, w, d),
                    Urn | Stove | Stereo | Model => home(s, g, k, w, d),
                    _ => dispatch(s, g, k, w, d),
                }
            }
        }
        if let Some(survey) = &mut s.survey {
            survey.fitted(o.address, k.name(), p.1, f, start..s.verts.len());
        }
    }
}

const DESK: f32 = 0.963;
pub(crate) fn cases(b: &SolvedBuilding) -> impl Iterator<Item = super::supplies::Supply> + '_ {
    let id = b.occupant.map(|o| o.door_code()).unwrap_or_default();
    fittings(id).filter_map(move |p| {
        let name = match p.2 {
            Guns => "Kerr's fittings",
            Optic => "Collimator sights",
            _ => return None,
        };
        let f = position(b, room(b), p);
        let point = f.pt(0.839, DESK, 0.213);
        let [x, _, z] = f.pt(0.839, DESK, 1.213);
        Some(super::supplies::Supply {
            point,
            facing: [x - point[0], z - point[2]],
            pool: "Tackle",
            name,
        })
    })
}

#[cfg(test)]
pub(crate) fn plant(b: &SolvedBuilding, level: u32) -> impl Iterator<Item = [f32; 5]> {
    let y0 = level as f32 * b.style.story_height;
    MeshStream::hulls(|s| equipment(s, b, Frame::new(0., FLOOR, 0., 0., 1.)))
        .into_iter()
        .filter_map(move |q| {
            let [x, y, z] = q.base;
            let [w, h, d] = q.size;
            (y < y0 + 1.88 && y + h > y0 + FLOOR).then_some([x, z, w, d, q.yaw])
        })
}

// Keep the floor footprint and work height common so the supply
// cases, sightlines and hands line up. Change the joinery with the load.
fn table(s: &mut MeshStream, f: Frame, w: f32, d: f32, c: Colour, kit: Kit) {
    if matches!(
        kit,
        Chart | Desk | Model | Stereo | Radio | Till | Scope | Waybill
    ) {
        let lab = matches!(kit, Desk | Scope | Radio);
        let stain = if lab {
            [0.475, 0.584, 0.572]
        } else {
            [0.526, 0.308, 0.192]
        };
        let wood = if lab { PANEL } else { PINE };
        // A single pedestal, knee hole and an overhanging rolled lip.
        let left = if matches!(kit, Model | Chart | Till) {
            1.
        } else {
            -1.
        };
        let x = left * (0.5 * w - 0.384);
        f.box3(s, 0., DESK - 0.097, 0., w, 0.097, d, stain, wood);
        f.box3(
            s,
            0.,
            0.433,
            -0.369 * d,
            w - 0.224,
            0.437,
            0.068,
            stain,
            wood,
        );
        f.box3(
            s,
            -left * (w * 0.5 - 0.16),
            0.,
            0.,
            0.071,
            0.88,
            d * 0.847,
            c,
            wood,
        );
        f.box3(s, x, 0.061, 0., 0.573, 0.838, d * 0.837, c, wood);
        f.box3(s, x, 0., 0., 0.512, 0.09, d * 0.755, INK, STEEL);
        for j in 0..4 {
            let y = 0.108 + 0.189 * j as f32;
            f.box3(
                s,
                x,
                y,
                0.426 * d,
                0.517,
                0.16,
                0.04,
                tint(stain, 0.852),
                wood,
            );
            f.box3(
                s,
                x,
                y + 0.103,
                0.452 * d,
                0.219,
                0.036,
                0.052,
                if lab { IRON } else { SAND },
                STEEL,
            );
        }
        if matches!(kit, Chart | Waybill) {
            for (n, x) in [0.23, 0.37, 0.547].into_iter().enumerate() {
                rod(
                    s,
                    f,
                    [x, 0.112, -d * 0.202],
                    [x + 0.123, 0.886, 0.115],
                    0.073,
                    7,
                    [SAND, CHALK, ALLOY][n],
                    PINE,
                );
            }
        }
        return;
    }
    if matches!(
        kit,
        Saw | Treads | Rig | Rotor | Engine | Winch | Scales | Laser
    ) {
        // Welded trestles, expanded-metal shelf and salvaged offcuts.
        let gauge = if matches!(kit, Scales | Laser) {
            0.061
        } else {
            0.126
        };
        f.box3(s, 0., DESK - 0.106, 0., w, 0.106, d, IRON, TREAD);
        f.box3(
            s,
            0.,
            0.166,
            0.,
            w - 0.093,
            0.077,
            d - 0.128,
            tint(c, 0.74),
            STEEL,
        );
        f.box3(s, 0., 0.23, -d * 0.4, w - 0.223, 0.631, 0.069, c, FLUTE);
        for x in [0.421 * w, -0.421 * w] {
            for z in [0.365 * d, -0.365 * d] {
                f.box3(s, x, 0., z, gauge, 0.898, gauge, c, STEEL);
                f.box3(s, x, 0., z, gauge + 0.064, 0.068, gauge + 0.059, INK, STEEL);
            }
            f.box3(
                s,
                x,
                0.71,
                0.,
                gauge + 0.052,
                0.152,
                d - 0.066,
                tint(c, 1.143),
                STEEL,
            );
        }
        if matches!(kit, Scales | Laser) {
            f.box3(s, 0.18, 0.24, 0., w * 0.5, 0.379, d * 0.597, BLUED, PANEL);
            for i in 0..5 {
                f.box3(
                    s,
                    0.13,
                    0.307 + 0.052 * i as f32,
                    d * 0.31,
                    0.664,
                    0.027,
                    0.02,
                    INK,
                    STEEL,
                );
            }
        } else {
            for j in 0..3 {
                let z = d * (0.193 - 0.185 * j as f32);
                rod(
                    s,
                    f,
                    [-0.354 * w, 0.337, z],
                    [0.181 * w + j as f32 * 0.121, 0.337, z],
                    0.091,
                    6,
                    [RUST, ALLOY, IRON][j],
                    STEEL,
                );
            }
            f.box3(
                s,
                0.,
                0.778,
                d * 0.434,
                w - 0.272,
                0.105,
                0.063,
                HAZARD,
                STEEL,
            );
        }
        return;
    }
    if matches!(kit, Stove | Urn | Belt | Signal | Arc | Kiln | Card) {
        // Vitreous enamel cupboards or full-height control desks.
        let mess = matches!(kit, Urn | Stove);
        let skin = if mess {
            [0.624, 0.694, 0.603]
        } else {
            tint(c, 1.263)
        };
        f.box3(s, 0., 0., 0., w - 0.181, 0.21, d - 0.198, INK, STEEL);
        f.box3(s, 0., 0.134, 0., w - 0.066, 0.771, d - 0.117, skin, PANEL);
        f.box3(
            s,
            0.,
            DESK - 0.069,
            0.,
            w,
            0.069,
            d,
            if mess { CHALK } else { BLUED },
            STEEL,
        );
        let n = if w > 2.7 { 4 } else { 3 };
        let span = (w - 0.149) / n as f32;
        for i in 0..n {
            let x = (i as f32 - (n - 1) as f32 * 0.5) * span;
            f.box3(
                s,
                x,
                0.175,
                d * 0.5 - 0.035,
                span - 0.025,
                0.669,
                0.059,
                if mess { skin } else { c },
                PANEL,
            );
            f.box3(
                s,
                x + span * 0.327,
                0.629,
                d * 0.5,
                0.039,
                0.175,
                0.068,
                if mess { IRON } else { CHALK },
                STEEL,
            );
            if !mess {
                for j in 0..4 {
                    f.box3(
                        s,
                        x,
                        0.252 + 0.052 * j as f32,
                        d * 0.5,
                        span * 0.607,
                        0.021,
                        0.022,
                        INK,
                        STEEL,
                    );
                }
            }
        }
        return;
    }
    f.box3(
        s,
        0.,
        0.047,
        0.,
        w - 0.127,
        DESK - 0.099,
        d - 0.114,
        c,
        PANEL,
    );
    f.box3(s, 0., 0., 0., w - 0.179, 0.122, d - 0.164, INK, STEEL);
    f.box3(s, 0., DESK - 0.084, 0., w, 0.084, d, BLUED, STEEL);
    for k in [-1., 1.] {
        let x = w * k * 0.227;
        for j in 0..3 {
            let y = 0.154 + j as f32 * 0.231;
            f.box3(
                s,
                x,
                y,
                d * 0.5 - 0.044,
                w * 0.419,
                0.194,
                0.045,
                tint(c, 1. + 0.046 * j as f32),
                STEEL,
            );
            f.box3(
                s,
                x,
                y + 0.107,
                d * 0.5 - 0.021,
                w * 0.199,
                0.044,
                0.039,
                ALLOY,
                STEEL,
            );
        }
    }
}

// The trigger group and stock have been pulled from a service receiver.
// Two small jaws hold just the body. The raid places the real parts case
// on the free end of the mat and animates it when searched.
fn action(s: &mut MeshStream, f: Frame, w: f32) {
    f.box3(
        s,
        -w * 0.071,
        0.159,
        0.,
        w * 0.452,
        0.211,
        0.177,
        BLUED,
        STEEL,
    );
    f.box3(
        s,
        -w * 0.149,
        0.243,
        0.,
        w * 0.283,
        0.093,
        0.201,
        OXIDE,
        STEEL,
    );
    f.box3(
        s,
        -w * 0.39,
        0.107,
        0.,
        w * 0.189,
        0.238,
        0.142,
        IRON,
        PANEL,
    );
    f.box3(
        s,
        -w * 0.478,
        0.056,
        0.,
        w * 0.051,
        0.336,
        0.195,
        INK,
        TREAD,
    );
    pipe(
        s,
        f,
        [w * 0.15, 0.251, 0.],
        [w * 0.469, 0.251, 0.],
        0.049,
        IRON,
    );
    for x in [0.14, 0.29, 0.466] {
        pipe(
            s,
            f,
            [x * w, 0.251, 0.],
            [(x + 0.044) * w, 0.251, 0.],
            0.063,
            BLUED,
        )
    }
    f.box3(s, 0., 0.186, 0., w * 0.36, 0.091, 0.212, INK, SHUTTER);
    f.box3(s, -0.169 * w, 0., 0., 0.11, 0.201, 0.116, INK, STEEL);
    f.box3(s, -0.116 * w, 0.351, 0., w * 0.27, 0.07, 0.092, IRON, STEEL);
    f.box3(s, 0.074 * w, 0.049, 0., 0.164, 0.171, 0.139, IRON, TREAD);
    f.box3(
        s,
        -0.084 * w,
        0.26,
        0.101,
        0.19,
        0.022,
        0.019,
        HAZARD,
        STEEL,
    );
}

fn alignment(s: &mut MeshStream, f: Frame, w: f32, d: f32, k: Kit) {
    let arms = matches!(k, Guns);
    f.box3(
        s,
        -0.092,
        0.,
        0.036,
        w * 0.829,
        0.018,
        d * 0.704,
        if arms { [0.24, 0.289, 0.203] } else { GREEN },
        TREAD,
    );
    f.box3(
        s,
        0.,
        0.,
        -d * 0.448,
        w - 0.13,
        0.79,
        0.093,
        if arms { OXIDE } else { COACH },
        PANEL,
    );
    f.box3(
        s,
        0.,
        0.751,
        -d * 0.441,
        w - 0.073,
        0.091,
        0.171,
        INK,
        STEEL,
    );
    batten(
        s,
        offset(f, 0., 0.914, -0.433, 0.),
        w - 0.43,
        if arms { HOT } else { ICE },
    );
    for x in [-1.111, 1.111] {
        f.box3(s, x, 0.552, -0.483, 0.093, 0.39, 0.119, BLUED, STEEL);
    }
    if arms {
        action(s, offset(f, -0.517, 0.074, 0.176, 0.), 1.509);
        action(s, offset(f, -0.34, 0.242, -0.32, 0.), 1.812);
        for x in [-0.939, -0.171] {
            f.box3(s, x, 0.021, 0.176, 0.216, 0.191, 0.391, IRON, STEEL);
            pipe(s, f, [x, 0.121, 0.281], [x, 0.121, 0.477], 0.044, VERMILION);
        }
        for i in 0..4 {
            let x = 0.711 + i as f32 * 0.179;
            f.box3(s, x, 0.18, -0.463, 0.098, 0.466, 0.064, INK, STEEL);
            f.box3(s, x, 0.211, -0.391, 0.084, 0.177, 0.101, HAZARD, STEEL);
        }
    } else {
        let y = 0.418;
        for i in 0..2 {
            let z = -0.216 + i as f32 * 0.303;
            pipe(s, f, [-1.331, 0.087, z], [0.184, 0.087, z], 0.055, ALLOY);
        }
        for x in [-1.161, -0.743, -0.392, 0.028] {
            f.box3(s, x, 0.131, -0.091, 0.117, 0.274, 0.134, CHALK, STEEL);
            pipe(
                s,
                f,
                [x - 0.105, y, -0.091],
                [x + 0.087, y, -0.091],
                0.163,
                INK,
            );
            pipe(
                s,
                f,
                [x + 0.08, y, -0.091],
                [x + 0.147, y, -0.091],
                0.132,
                ALLOY,
            );
            rod(
                s,
                f,
                [x + 0.14, y, -0.091],
                [x + 0.15, y, -0.091],
                0.093,
                8,
                if x < -0.3 { ICE } else { SIGNAL },
                LAMP,
            );
        }
        if matches!(k, Laser) {
            rod(
                s,
                f,
                [-1.101, y, -0.091],
                [1.047, y, -0.091],
                0.011,
                4,
                VERMILION,
                LAMP,
            );
            f.box3(s, 1.039, 0., -0.073, 0.126, 0.774, 0.607, CHALK, STEEL);
        }
        crt(s, offset(f, 0.489, 0.068, -0.209, -0.134), 53, 0.518);
    }
}

fn armoury(s: &mut MeshStream, f: Frame, w: f32, d: f32) {
    f.box3(s, 0., 0., -d * 0.365, w, 1.831, 0.178, OLIVE, FLUTE);
    f.box3(s, 0., 0., 0., w, 0.322, d + 0.053, BLUED, TREAD);
    for side in [-1., 1.] {
        f.box3(
            s,
            side * (w * 0.5 - 0.108),
            0.246,
            0.,
            0.146,
            1.59,
            d,
            COACH,
            PANEL,
        );
    }
    for j in 0..3 {
        let y = 0.386 + j as f32 * 0.488;
        f.box3(
            s,
            0.,
            y - 0.051,
            0.,
            w * 0.927,
            0.051,
            d * 0.648,
            IRON,
            STEEL,
        );
        for k in [-1., 1.] {
            action(s, offset(f, k * w * 0.223, y, 0., 0.), w * 0.386);
        }
    }
    f.box3(s, 0., 1.812, 0., w, 0.156, d + 0.053, OLIVE, PANEL);
    batten(s, offset(f, 0., 1.673, d * 0.5 - 0.221, 0.), w - 0.72, ICE);
}

fn cot(s: &mut MeshStream, f: Frame, k: Kit, _w: f32, d: f32) {
    let care = matches!(k, Gurney);
    let [x, _, z] = f.pt(0., 0., 0.);
    let mut seed = ((x * 100.).round() as i32 as u32).wrapping_mul(0x9e37_79b9)
        ^ ((z * 100.).round() as i32 as u32).wrapping_mul(0xa377_9b97);
    for x in [-1.18, 1.18] {
        for z in [-0.514, 0.514] {
            drum(
                s,
                f,
                x,
                0.016,
                z,
                0.052,
                if care { 1.119 } else { 2.034 },
                ALLOY,
                STEEL,
            );
            if care {
                f.box3(s, x, 0., z, 0.159, 0.132, 0.087, INK, STEEL);
            }
        }
    }
    for y in if care {
        &[0.637f32][..]
    } else {
        &[0.326, 1.479][..]
    } {
        f.box3(s, 0., *y, 0., 2.421, 0.115, d * 0.887, BLUED, STEEL);
        if care {
            f.box3(s, 0., y + 0.1, 0., 2.307, 0.17, 0.968, CHALK, 132.);
            f.box3(s, -0.871, y + 0.246, 0., 0.434, 0.129, 0.69, CHALK, 132.);
            f.box3(s, 0.482, y + 0.236, 0., 1.264, 0.088, 0.974, COACH, 132.);
            f.box3(s, 0.11, y + 0.31, 0., 0.11, 0.024, 1.008, CHALK, 132.);
        } else {
            // Issued kit, variously made up, turned back, stripped or still
            // folded at the foot of the bed. Keep the ladder clear.
            seed = seed.rotate_right(13).wrapping_mul(0x85eb_ca6b);
            let sheet =
                [ALLOY, [0.67, 0.631, 0.534], [0.747, 0.759, 0.714], CEMENT][(seed & 3) as usize];
            let wool = [
                OLIVE,
                [0.357, 0.361, 0.254],
                BLUED,
                COACH,
                IRON,
                [0.306, 0.247, 0.206],
            ][((seed >> 2) % 6) as usize];
            let state = (seed >> 5) & 7;
            f.box3(s, 0., y + 0.101, 0., 2.294, 0.166, 0.967, sheet, 132.);
            if state != 0 {
                let bias = ((seed >> 8) & 7) as f32 - 3.5;
                let pillow = offset(f, -0.861, y + 0.258, bias * 0.022, bias * 0.04);
                pillow.box3(s, 0., 0., 0., 0.415, 0.139, 0.643, tint(sheet, 1.15), 132.);
            }
            if state == 1 {
                f.box3(s, 0.81, y + 0.258, 0., 0.478, 0.186, 0.746, wool, 132.);
                f.box3(
                    s,
                    0.829,
                    y + 0.441,
                    0.,
                    0.452,
                    0.076,
                    0.733,
                    tint(wool, 1.25),
                    132.,
                );
            } else if state > 1 {
                let len = 1.015 + 0.087 * state as f32;
                f.box3(
                    s,
                    1.111 - len * 0.5,
                    y + 0.255,
                    0.,
                    len,
                    0.092,
                    0.995,
                    wool,
                    132.,
                );
                f.box3(
                    s,
                    1.218 - len,
                    y + 0.338,
                    0.,
                    0.218,
                    0.045,
                    1.013,
                    tint(wool, 1.43),
                    132.,
                );
                if seed & 0x800 != 0 {
                    f.box3(
                        s,
                        0.778,
                        y + 0.342,
                        0.,
                        0.072,
                        0.018,
                        1.023,
                        tint(sheet, 0.88),
                        132.,
                    );
                }
                if state == 3 || state == 6 {
                    let side = if state == 3 { 1. } else { -1. };
                    f.box3(
                        s,
                        1.143 - len * 0.5,
                        y + 0.064,
                        side * 0.507,
                        len - 0.08,
                        0.273,
                        0.048,
                        tint(wool, 0.9),
                        132.,
                    );
                }
            }
        }
        for sign in [-1., 1.] {
            pipe(
                s,
                f,
                [1.18 * sign, y + 0.437, -0.518],
                [1.18 * sign, y + 0.437, 0.518],
                0.043,
                ALLOY,
            );
        }
    }
    if !care {
        if seed & 4 != 0 {
            let x = if seed & 1 == 0 { 0.52 } else { -0.44 };
            f.box3(s, x, 0.009, 0., 0.85, 0.227, 0.792, OLIVE, PANEL);
            f.box3(s, x, 0.222, 0., 0.872, 0.061, 0.815, IRON, STEEL);
            for side in [-1., 1.] {
                f.box3(s, x, 0.109, side * 0.407, 0.268, 0.074, 0.033, BLUED, STEEL);
            }
        }
        for j in 0..6 {
            let y = j as f32 * 0.301 + 0.21;
            pipe(s, f, [1.18, y, -0.511], [1.18, y, 0.512], 0.038, ALLOY);
        }
        for z in [-0.519, 0.519] {
            pipe(s, f, [-1.18, 1.896, z], [1.18, 1.896, z], 0.045, ALLOY);
        }
    } else {
        drum(s, f, 1.101, 0., -0.471, 0.037, 2.166, IRON, STEEL);
        f.box3(s, 0.948, 2.082, -0.471, 0.373, 0.04, 0.057, ALLOY, STEEL);
        f.box3(s, 0.81, 1.654, -0.471, 0.174, 0.392, 0.084, CHALK, WIRED);
        f.box3(s, 0.81, 1.691, -0.42, 0.146, 0.197, 0.028, ICE, WIRED);
    }
}

fn packing(s: &mut MeshStream, f: Frame, k: Kit, w: f32, d: f32) {
    if matches!(k, Crate) {
        plant::case(s, f, w - 0.116, 1.303, d - 0.149, true);
        return;
    }
    for x in [-0.316, 0., 0.316] {
        for j in 0..if x < 0. { 2 } else { 3 } {
            let g = offset(f, w * x, j as f32 * 0.456, 0., 0.);
            g.box3(s, 0., 0., 0., w * 0.304, 0.445, d * 0.882, SAND, PINE);
            g.box3(s, 0., 0., 0., 0.111, 0.454, d * 0.899, CHALK, STEEL);
            g.box3(
                s,
                w * 0.083,
                0.18,
                d * 0.45,
                w * 0.098,
                0.157,
                0.029,
                BLUED,
                SHUTTER,
            );
        }
    }
}
fn cabinet(s: &mut MeshStream, f: Frame, k: Kit, w: f32, d: f32) {
    if matches!(k, Tank) {
        f.box3(s, 0., 0., 0., w, 0.193, d, BLUED, TREAD);
        for j in -1..=1 {
            let x = j as f32 * w * 0.306;
            drum(
                s,
                f,
                x,
                0.191,
                0.,
                0.212,
                1.33,
                if j == 0 { BLUE } else { IRON },
                STEEL,
            );
            drum(
                s,
                f,
                x,
                1.356,
                0.,
                0.217,
                0.127,
                if j == 0 { CHALK } else { VERMILION },
                STEEL,
            );
            drum(s, f, x, 1.506, 0., 0.093, 0.183, CEMENT, STEEL);
            drum(s, f, x, 1.681, 0., 0.139, 0.066, OXIDE, STEEL);
        }
        f.box3(s, 0., 0.996, 0.227, w, 0.104, 0.077, BLUED, STEEL);
        return;
    }
    let wash = matches!(k, Washer);
    let c = if wash {
        ALLOY
    } else if matches!(k, Panel) {
        COACH
    } else {
        IRON
    };
    f.box3(s, 0., 0., -0.073, w, 1.682, d - 0.147, c, PANEL);
    let g = offset(f, 0., 0., d * 0.5 - 0.148, 0.);
    if wash {
        for side in [-1., 1.] {
            let x = w * 0.248 * side;
            pipe(s, g, [x, 0.831, 0.], [x, 0.831, 0.057], 0.446, BLUED);
            pipe(s, g, [x, 0.831, 0.052], [x, 0.831, 0.094], 0.394, CEMENT);
            pipe(s, g, [x, 0.831, 0.09], [x, 0.831, 0.136], 0.344, INK);
            g.box3(s, x, 1.41, 0., w * 0.41, 0.17, 0.104, BLUED, STEEL);
            g.box3(s, x - 0.231, 1.438, 0.056, 0.25, 0.071, 0.041, HOT, LAMP);
        }
    } else if matches!(k, Panel) {
        print(s, g, 52, -0.402, 0.662, 0.018, 0.806, 0.604, true);
        g.box3(s, 0.431, 0.72, 0., 0.538, 0.509, 0.073, INK, SHUTTER);
        for j in 0..5 {
            g.box3(
                s,
                0.277 + j as f32 * 0.081,
                0.41,
                0.,
                0.061,
                0.155,
                0.11,
                if j < 2 { VERMILION } else { CHALK },
                STEEL,
            );
        }
    } else {
        for i in -2..=2 {
            for j in 0..6 {
                let x = i as f32 * 0.383;
                let y = j as f32 * 0.25 + 0.119;
                g.box3(
                    s,
                    x,
                    y,
                    0.,
                    0.353,
                    0.209,
                    0.113,
                    if (i + j) % 3 == 0 { BLUED } else { RUST },
                    STEEL,
                );
                g.box3(s, x, y + 0.071, 0.074, 0.148, 0.062, 0.045, CHALK, STEEL);
            }
        }
    }
}

fn machine(s: &mut MeshStream, f: Frame, k: Kit, w: f32, d: f32) {
    let x = -w * 0.18;
    match k {
        Saw => {
            f.box3(s, x, 0., -0.127, 0.171, 1.051, 0.187, BLUE, STEEL);
            pipe(s, f, [x, 0.707, -0.12], [x, 0.707, 0.103], 0.517, IRON);
            pipe(s, f, [x, 0.707, 0.081], [x, 0.707, 0.124], 0.423, BLUED);
            pipe(s, f, [x, 0.707, 0.127], [x, 0.707, 0.179], 0.183, HAZARD);
            for j in 0..21 {
                let g = j as f32 * (SOUTH * 2. / 21.);
                let p = |a: f32, r: f32| f.pt(x + r * a.cos(), 0.707 + r * a.sin(), 0.115);
                s.tri(
                    p(g, 0.494),
                    p(g + 0.228, 0.494),
                    p(g, 0.582),
                    ALLOY,
                    STEEL,
                    1.,
                    None,
                );
            }
            f.box3(s, 0.37, 0., 0., 0.891, 0.19, 0.56, BLUE, STEEL);
            f.box3(s, 0.49, 0.196, 0., 0.603, 0.073, 0.383, ALLOY, STEEL);
        }
        Winch | Rotor => {
            let wire = matches!(k, Winch);
            let c = if wire { IRON } else { OXIDE };
            for a in [-1., 1.] {
                f.box3(s, a * 0.679, 0., 0., 0.27, 0.459, 0.71, BLUED, PANEL);
                pipe(s, f, [a * 0.541, 0.49, 0.], [a * 0.597, 0.49, 0.], 0.446, c);
            }
            pipe(s, f, [-0.956, 0.49, 0.], [0.954, 0.49, 0.], 0.116, IRON);
            for j in -6..=6 {
                let u = j as f32 * 0.082;
                pipe(
                    s,
                    f,
                    [u - 0.034, 0.49, 0.],
                    [u + 0.035, 0.49, 0.],
                    0.371,
                    if j % 3 == 0 {
                        if wire {
                            INK
                        } else {
                            SAND
                        }
                    } else {
                        c
                    },
                );
            }
        }
        Treads => {
            let n = if w > 3. { 4 } else { 3 };
            for j in 0..n {
                let x = (j as f32 - (n - 1) as f32 * 0.5) * 0.69;
                pipe(s, f, [x, 0.35, -0.237], [x, 0.35, 0.243], 0.342, INK);
                pipe(s, f, [x, 0.35, 0.239], [x, 0.35, 0.299], 0.291, OLIVE);
                pipe(s, f, [x, 0.35, 0.291], [x, 0.35, 0.361], 0.123, IRON);
            }
            f.box3(s, 0., 0.669, 0., w * 0.969, 0.129, 0.612, BLUED, TREAD);
            for j in -3..=3 {
                f.box3(
                    s,
                    w * 0.131 * j as f32,
                    0.784,
                    0.,
                    w * 0.103,
                    0.077,
                    0.667,
                    OLIVE,
                    STEEL,
                )
            }
        }
        Engine | Rig => {
            let small = matches!(k, Rig);
            f.box3(s, x, 0., 0., 1.03, 0.481, 0.664, IRON, STEEL);
            for j in -1..=1 {
                let a = x + j as f32 * 0.286;
                drum(s, f, a, 0.472, 0., 0.121, 0.319, BLUED, STEEL);
                drum(s, f, a, 0.669, 0., 0.132, 0.092, ALLOY, STEEL);
                pipe(s, f, [a, 0.163, 0.281], [a, 0.179, 0.403], 0.087, INK);
            }
            if small {
                f.box3(s, x, 0.761, 0., 1.19, 0.139, 0.497, OXIDE, STEEL);
                drum(s, f, x, 0.888, 0., 0.044, 0.457, ALLOY, STEEL);
                f.box3(s, x, 1.241, 0., 0.614, 0.052, 0.072, BLUED, STEEL);
            }
            crt(s, offset(f, w * 0.257, 0., 0., -0.167), 54, 0.626);
        }
        _ => {
            f.box3(s, x, 0., 0., 1.03, 0.188, d * 0.873, ALLOY, TREAD);
            drum(s, f, x, 0.167, 0., 0.334, 0.087, BLUED, STEEL);
            f.box3(s, x, 0.083, -0.361, 0.094, 1.174, 0.087, IRON, STEEL);
            pipe(s, f, [x, 0.878, -0.343], [x, 0.878, -0.112], 0.307, BLUED);
            pipe(s, f, [x, 0.878, -0.119], [x, 0.878, -0.098], 0.266, CHALK);
            bar(
                s,
                f,
                [x, 0.878, -0.076],
                [x + 0.187, 0.978, -0.076],
                0.023,
                OXIDE,
            );
            crt(s, offset(f, 0.554, 0., 0., 0.), 55, 0.753);
        }
    }
}

fn home(s: &mut MeshStream, f: Frame, k: Kit, w: f32, d: f32) {
    match k {
        Urn => {
            shift::serving(s, f, w);
            let n = if w < 1.4 { 1 } else { 2 };
            for i in 0..n {
                let x = if n == 1 { 0. } else { (i as f32 - 0.5) * 0.871 };
                for dx in [-0.141, 0.141] {
                    f.box3(s, x + dx, 0., 0., 0.083, 0.213, 0.27, BLUED, STEEL)
                }
                drum(s, f, x, 0.21, 0., 0.244, 0.583, ALLOY, STEEL);
                drum(s, f, x, 0.38, 0., 0.252, 0.111, OXIDE, STEEL);
                drum(s, f, x, 0.751, 0., 0.273, 0.122, BLUED, STEEL);
                drum(s, f, x, 0.867, 0., 0.094, 0.087, INK, STEEL);
                f.box3(s, x, 0.186, 0.249, 0.064, 0.199, 0.122, INK, STEEL);
                f.box3(s, x, 0.38, 0.261, 0.146, 0.059, 0.077, VERMILION, STEEL);
            }
        }
        Stove => {
            f.box3(s, 0., 0., 0., w * 0.85, 0.129, d * 0.88, CHALK, STEEL);
            for j in [-1., 0., 1.] {
                let x = w * 0.277 * j;
                drum(s, f, x, 0.117, 0., 0.251, 0.046, INK, STEEL);
                f.box3(s, x, 0.093, 0.342, 0.093, 0.091, 0.067, BLUED, STEEL);
            }
            drum(s, f, -0.575, 0.175, 0., 0.228, 0.314, OXIDE, STEEL);
            drum(s, f, -0.575, 0.49, 0., 0.235, 0.051, BLUED, STEEL);
            drum(s, f, -0.575, 0.531, 0., 0.078, 0.051, INK, STEEL);
        }
        Stereo => {
            for side in [-1., 1.] {
                let x = side * w * 0.374;
                f.box3(s, x, 0., 0., w * 0.226, 0.773, 0.431, RUST, PINE);
                for (y, h) in [(0.23, 0.15), (0.547, 0.088)] {
                    pipe(s, f, [x, y, 0.208], [x, y, 0.251], h, INK);
                    pipe(s, f, [x, y, 0.247], [x, y, 0.264], h * 0.527, BLUED);
                }
            }
            for i in 0..3 {
                let g = offset(f, 0., i as f32 * 0.163, 0., 0.);
                g.box3(s, 0., 0., 0., w * 0.47, 0.149, 0.453, BLUED, STEEL);
                g.box3(
                    s,
                    -0.083,
                    0.053,
                    0.228,
                    w * 0.228,
                    0.048,
                    0.014,
                    if i == 2 { HOT } else { INK },
                    if i == 2 { LAMP } else { STEEL },
                );
                pipe(
                    s,
                    g,
                    [0.249, 0.078, 0.219],
                    [0.249, 0.078, 0.261],
                    0.053,
                    ALLOY,
                );
            }
        }
        _ => {
            // The tow driver's upstairs models turn up in Kerr's spare room too.
            for i in -1..=1 {
                let car = offset(f, i as f32 * 0.606, 0., 0., 0.566 + i as f32 * 0.012);
                let c = [VERMILION, CHALK, GREEN][(i + 1) as usize];
                car.box3(s, 0., 0.056, 0., 0.291, 0.121, 0.589, c, STEEL);
                car.box3(s, 0., 0.169, -0.021, 0.252, 0.103, 0.319, INK, WIRED);
                car.box3(s, 0., 0.269, -0.021, 0.262, 0.033, 0.309, c, STEEL);
                for side in [-1., 1.] {
                    for z in [-0.181, 0.181] {
                        pipe(
                            s,
                            car,
                            [side * 0.12, 0.073, z],
                            [side * 0.158, 0.073, z],
                            0.073,
                            INK,
                        )
                    }
                }
                for side in [-1., 1.] {
                    car.box3(
                        s,
                        side * 0.099,
                        0.103,
                        0.292,
                        0.066,
                        0.046,
                        0.017,
                        CHALK,
                        STEEL,
                    )
                }
            }
        }
    }
}

fn dispatch(s: &mut MeshStream, f: Frame, k: Kit, w: f32, d: f32) {
    match k {
        Arc | Signal | Card | Belt => {
            let c = if matches!(k, Arc) { RUST } else { COACH };
            let z = -d * 0.291;
            f.box3(s, 0., 0., -d * 0.445, w - 0.098, 1.314, 0.102, c, PANEL);
            if matches!(k, Card) {
                for j in 0..4 {
                    for i in -3..=3 {
                        let x = i as f32 * 0.244;
                        let y = j as f32 * 0.212 + 0.33;
                        f.box3(s, x, y, z, 0.222, 0.122, 0.117, IRON, STEEL);
                        if (j + i) % 3 != 0 {
                            f.box3(s, x, y + 0.118, z, 0.129, 0.079, 0.043, CHALK, PINE);
                        }
                    }
                }
                f.box3(s, 0.462, 0., 0.092, 0.448, 0.507, 0.335, BLUED, PANEL);
                f.box3(s, 0.462, 0.45, 0.269, 0.313, 0.033, 0.082, HAZARD, STEEL);
                return;
            }
            let count = if matches!(k, Arc) { 3 } else { 2 };
            let size = w / (count as f32 + 0.357);
            let shift = (count - 1) as f32 * 0.5;
            for i in 0..count {
                let x = (i as f32 - shift) * size;
                if matches!(k, Belt) && i == 0 {
                    for j in -3..=3 {
                        let u = x + j as f32 * 0.168;
                        pipe(s, f, [u, 0.074, -0.489], [u, 0.074, 0.551], 0.069, IRON);
                    }
                    plant::case(s, offset(f, x, 0.156, 0.091, 0.), 0.702, 0.487, 0.455, true);
                    continue;
                }
                let page = if matches!(k, Arc) {
                    [49, 50, 54][i as usize]
                } else {
                    55
                };
                crt(s, offset(f, x, 0., z + 0.181, 0.), page, size.min(0.915));
            }
            if matches!(k, Signal) {
                for i in -4..=4 {
                    let x = i as f32 * 0.18;
                    let a = if i % 3 == 0 { 0.221 } else { 0.441 };
                    bar(s, f, [x, 0., 0.323], [x, 0.457, a], 0.027, INK);
                    f.box3(
                        s,
                        x,
                        0.439,
                        a,
                        0.096,
                        0.146,
                        0.061,
                        if i % 2 == 0 { VERMILION } else { CHALK },
                        STEEL,
                    );
                }
            } else {
                for j in 0..8 {
                    f.box3(
                        s,
                        w * 0.092 * (j as f32 - 3.5),
                        0.018,
                        0.449,
                        0.115,
                        0.071,
                        0.134,
                        if j % 3 == 1 { VERMILION } else { ALLOY },
                        STEEL,
                    )
                }
            }
            batten(
                s,
                offset(f, 0., 1.148, z, 0.),
                w - 0.59,
                if matches!(k, Arc) { HOT } else { ICE },
            );
        }
        Chart => {
            f.box3(s, 0., 0., 0., 2.146, 0.091, 1.047, INK, STEEL);
            let g = offset(f, 0., 0.098, 0., 0.);
            for (x, z, paint) in [
                (-0.57, -0.25, CHALK),
                (0.727, 0.121, VERMILION),
                (-0.349, 0.253, ICE),
            ] {
                drum(s, g, x, 0.001, z, 0.083, 0.113, paint, STEEL);
            }
            super::fabric::horizontal(s, g, 90, 2.092, 1.017);
        }
        Scope => {
            let g = offset(f, -0.481, 0., 0., -0.276);
            g.box3(s, 0., 0., 0., 0.489, 0.081, 0.511, CHALK, STEEL);
            g.box3(s, 0., 0., -0.138, 0.107, 0.457, 0.132, IRON, STEEL);
            g.box3(s, 0., 0.16, 0., 0.311, 0.049, 0.289, INK, STEEL);
            rod(
                s,
                g,
                [0., 0.249, 0.074],
                [0., 0.658, -0.043],
                0.098,
                7,
                CHALK,
                STEEL,
            );
            rod(
                s,
                g,
                [0., 0.649, -0.043],
                [0., 0.793, 0.123],
                0.053,
                7,
                INK,
                STEEL,
            );
            crt(s, offset(f, 0.433, 0., -0.014, -0.219), 53, 0.758);
        }
        Waybill => {
            for x in [-0.548, 0., 0.548] {
                for j in 0..4 {
                    let y = j as f32 * 0.201;
                    f.box3(s, x, y, -0.079, 0.512, 0.036, 0.593, IRON, STEEL);
                    f.box3(
                        s,
                        x,
                        y + 0.029,
                        -0.067,
                        0.438,
                        if j % 2 == 1 { 0.137 } else { 0.084 },
                        0.56,
                        CHALK,
                        PINE,
                    );
                }
            }
        }
        _ => {
            let page = match k {
                Radio => 51,
                Kiln => 50,
                Till => 56,
                _ => 55,
            };
            crt(
                s,
                offset(f, -w * 0.183, 0., -0.064, 0.),
                page,
                w.min(2.) * 0.409,
            );
            f.box3(s, -w * 0.169, 0., 0.314, 0.686, 0.084, 0.146, ALLOY, TREAD);
            f.box3(s, w * 0.254, 0., 0., w * 0.341, 0.453, 0.572, INK, STEEL);
            for j in 0..4 {
                f.box3(
                    s,
                    w * 0.253,
                    0.043 + 0.094 * j as f32,
                    0.294,
                    w * 0.274,
                    0.041,
                    0.028,
                    if j == 1 { HOT } else { ALLOY },
                    if j == 1 { LAMP } else { STEEL },
                );
            }
            if matches!(k, Radio) {
                drum(s, f, w * 0.381, 0.448, 0., 0.016, 0.951, IRON, STEEL);
            }
        }
    }
}
