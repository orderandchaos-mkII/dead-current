//! Each position is on the local plan of a production hall. The units
//! carry their own supplies. The same transform drives kit and searches.
use super::*;
use halls::Bay;
#[derive(Clone, Copy)]
enum Support {
    Cart,
    Dispatch,
    Chest,
    Instrument,
    Aid,
    Bench,
}
use Support::*;
pub(crate) struct Supply {
    pub point: [f32; 3],
    pub facing: Point,
    pub pool: &'static str,
    pub name: &'static str,
}

type Position = (f32, f32, i8, Support, &'static str, &'static str);
#[rustfmt::skip]
const WORKSTATIONS:[&[Position];15]=[
    &[ // Green chain
        (-37.5,-14.,0,Chest,"Utility","Felling tools"),
        (-5.,8.,2,Bench,"Works","Chain spares"),
        (33.,9.5,2,Aid,"Medic","Saw station first aid"),
    ],
    &[ // Case works
        (-17.,8.,1,Dispatch,"Files","Dispatch copies"),
        (19.,-10.5,0,Chest,"Utility","Crating tools"),
    ],
    &[ // Melt shop
        (-34.,16.5,2,Aid,"Medic","Burns kit"),
        (-22.,-14.,0,Cart,"Service","Arc furnace spares"),
        (5.,20.,2,Instrument,"Recorder","Melt log"),
        (29.,-8.,0,Bench,"Works","Cooling pump parts"),
    ],
    &[ // Caster
        (-11.,-9.,0,Bench,"Works","Mould fittings"),
        (16.,8.,-1,Cart,"Utility","Casting tools"),
    ],
    &[ // Wheel forge
        (-43.,13.,1,Instrument,"Service","Press service case"),
        (-16.,-11.,0,Bench,"Works","Drive components"),
        (13.5,8.,-1,Aid,"Medic","Forge first aid"),
        (39.,-8.5,0,Cart,"Utility","Die tools"),
    ],
    &[ // Motor works
        (-26.,-11.5,0,Instrument,"Signal","Motor controls"),
        (4.,14.,2,Cart,"Service","Winding spares"),
        (34.,7.,2,Bench,"Works","Stator parts"),
    ],
    &[ // Weld bays
        (-17.,-9.,-1,Cart,"Utility","Torch fittings"),
        (18.,14.5,2,Aid,"Medic","Welding first aid"),
    ],
    &[ // Recovery
        (-23.5,8.,1,Chest,"Tackle","Vehicle tool kit"),
        (-13.,-14.5,0,Bench,"Works","Recovery parts"),
        (26.,7.,-1,Cart,"Service","Starter spares"),
    ],
    &[ // Transfer 04
        (-34.,7.,2,Dispatch,"Files","Freight dockets"),
        (-10.,-11.,1,Bench,"Rations","Crew break"),
        (2.,11.,2,Instrument,"Service","Transfer spares"),
        (32.,-6.,0,Instrument,"Recorder","Shift reports"),
    ],
    &[ // Bonded stores
        (-27.,-9.,0,Dispatch,"Files","Customs register"),
        (-10.5,16.,2,Chest,"Utility","Seized tools"),
        (12.,-7.5,0,Bench,"Watch","Confiscated supplies"),
        (28.,16.,2,Chest,"AmmoBox","Bonded ammunition"),
    ],
    &[ // Refit line
        (-31.5,15.,1,Chest,"AmmoBox","Refit ammunition"),
        (-17.,-19.5,0,Cart,"Service","Track spares"),
        (13.,5.5,0,Bench,"Works","Hull fittings"),
        (31.,-15.,0,Bench,"Watch","Crew supplies"),
    ],
    &[ // Optical glass
        (-17.,-12.5,0,Instrument,"Signal","Photocell"),
        (0.5,9.,2,Instrument,"Service","Grinding spares"),
        (23.5,6.,1,Dispatch,"Files","Inspection records"),
    ],
    &[ // Test gallery
        (-35.,-6.,0,Chest,"AmmoBox","Test rounds"),
        (-35.,6.,2,Bench,"Watch","Range issue"),
    ],
    &[ // Pithead baths
        (-13.5,8.,1,Chest,"Effects","Shift effects"),
        (9.,-6.5,2,Aid,"Medic","Washroom kit"),
    ],
    &[ // Drill shed
        (-13.,-7.5,0,Chest,"AmmoBox","Drill ammunition"),
        (1.,8.5,2,Bench,"Watch","Duty supplies"),
        (17.,-7.5,0,Bench,"Utility","Section tools"),
    ],
];
fn mount(b: Bay, x: f32, z: f32, q: i8) -> Frame {
    offset(b.f, x, 0.077, z, q as f32 * EAST)
}
pub(crate) fn supplies() -> impl Iterator<Item = Supply> {
    halls::bays().flat_map(|b| {
        WORKSTATIONS[b.index]
            .iter()
            .map(move |&(x, z, q, k, pool, name)| {
                let f = mount(b, x, z, q);
                let y = k.height();
                let point = f.pt(k.centre(), y, 0.047);
                let [u, _, v] = f.pt(k.centre(), y, 1.047);
                Supply {
                    point,
                    facing: [u - point[0], v - point[2]],
                    pool,
                    name,
                }
            })
    })
}

impl Support {
    fn height(self) -> f32 {
        match self {
            Chest => 0.826,
            Bench => 0.827,
            Aid => 0.989,
            _ => 1.016,
        }
    }
    fn centre(self) -> f32 {
        match self {
            Dispatch | Instrument => 0.367,
            _ => 0.,
        }
    }
}

pub(super) fn build(s: &mut MeshStream, b: Bay) {
    for &(x, z, q, k, _, _) in WORKSTATIONS[b.index] {
        let f = mount(b, x, z, q);
        let h = k.height();
        let c = b.paint;
        if s.recording() {
            f.box3(s, 0., 0., 0., 1.747, h, 0.89, BLUED, STEEL);
            if matches!(k, Instrument | Dispatch) {
                f.box3(s, -0.493, h, 0., 0.611, 0.523, 0.48, BLUED, STEEL);
            }
            continue;
        }
        match k {
            Chest => plant::case(s, f, 1.698, h - 0.009, 0.83, true),
            Bench | Dispatch | Instrument => {
                for x in [-0.747, 0.747] {
                    f.box3(s, x, 0., 0., 0.128, h - 0.051, 0.833, IRON, STEEL);
                }
                f.box3(s, 0., h - 0.094, 0., 1.779, 0.094, 0.927, SAND, PINE);
                f.box3(s, 0., 0.17, 0., 1.578, 0.156, 0.79, c, STEEL);
                if matches!(k, Dispatch | Instrument) {
                    crt(
                        s,
                        offset(f, -0.493, h, -0.036, 0.),
                        49 + (b.index % 8) as u8,
                        0.666,
                    );
                    f.box3(s, -0.492, h, 0.341, 0.711, 0.046, 0.172, ALLOY, TREAD);
                }
            }
            Cart | Aid => {
                let col = if matches!(k, Aid) {
                    CHALK
                } else if q < 1 {
                    BLUE
                } else {
                    OXIDE
                };
                f.box3(s, 0., 0.144, 0., 1.689, h - 0.211, 0.794, col, PANEL);
                for x in [-0.702, 0.702] {
                    for z in [-0.317, 0.317] {
                        f.box3(s, x, 0., z, 0.169, 0.232, 0.097, INK, STEEL);
                    }
                }
                if matches!(k, Aid) {
                    for (w, h) in [(0.116, 0.487), (0.487, 0.116)] {
                        f.box3(s, 0., 0.53 - h * 0.5, 0.411, w, h, 0.047, VERMILION, STEEL);
                    }
                } else {
                    for j in 0..3 {
                        let y = 0.302 + j as f32 * 0.221;
                        f.box3(s, 0., y, 0.397, 1.586, 0.042, 0.042, INK, STEEL);
                        f.box3(s, 0., y + 0.054, 0.419, 1.415, 0.042, 0.062, ALLOY, STEEL);
                    }
                }
                f.box3(s, 0., h - 0.074, 0., 1.773, 0.074, 0.921, BLUED, STEEL);
            }
        }
    }
}
