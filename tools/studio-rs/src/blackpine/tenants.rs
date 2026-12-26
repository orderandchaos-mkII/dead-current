//! One code per door, including individual shop-floor leases. Coordinates
//! are in metres, footprints in three-metre bays. Floors start at street level.
use super::*;
use crate::rooms::{Floor, Plan::*, Use::*};

pub(super) struct Unit {
    pub tenant: Occupant,
    pub shell: &'static str,
    pub x: f32,
    pub z: f32,
    pub bays: [i32; 2],
}

macro_rules! unit {
    ($key:literal $shell:ident ($x:expr,$z:expr) [$w:expr,$d:expr],
        $($front:ident $back:ident $plan:ident $title:literal),+ $(,)?) => {
        Unit {
            tenant: Occupant {
                address: concat!("P-", $key),
                id: concat!("blackpine_", $key),
                floors: &[$(Floor {front:$front, back:$back, plan:$plan, title:$title},)+],
            },
            shell: stringify!($shell),
            x: $x as f32, z: $z as f32, bays: [$w, $d],
        }
    }
}

#[rustfmt::skip]
pub(super) const BOOK: &[Unit] = &[

    // A  Sawmill and case works
    unit!("A01" post_office (-128,-224) [6,5],
        Office Sorting Spine "Dispatch scales",
        Reading Records Gallery "Forest survey office"),
    unit!("A02" workshop (-213,-224) [7,5],
        Workshop Store Run "Saw doctors"),
    unit!("A03" warehouse (-228,-257) [5,9],
        Mill Boiler Bays "Steam kiln"),
    unit!("A04" workshop (-178,-227) [7,5],
        Freight Workshop Dogleg "Timber grading"),
    unit!("A05" terrace (-108,-365) [7,6],
        Kitchen Reading Island "Foreman’s kitchen",
        Bedroom Radio Gallery "Night watch flat"),
    unit!("A06" grocer (-206,-319) [6,5],
        Store Workshop Offset "Rigging store"),
    unit!("A07" garage (-69,-368) [6,7],
        Garage Workshop Split "Skidder repairs"),
    unit!("A08" diner (-164,-359) [5,5],
        Diner Kitchen Dogleg "Timber canteen"),
    unit!("A09" studio_apartment (-290,-327) [6,6],
        Shelter Parlour Island "Forester’s cottage",
        Bedroom Store Bays "Loft and gun cabinet"),
    unit!("A10" warehouse (-97,-284) [7,5],
        Freight Store Run "Rope and chain"),
    unit!("A11" launderette (-263,-269) [5,5],
        Laundry Boiler Gallery "Kiln washroom"),

    // B  Steel and wheel forge
    unit!("B01" workshop (91,-141) [8,5],
        Radio Electronics Run "Furnace control",
        Lab Records Gallery "Metallurgy lab"),
    unit!("B02" warehouse (208,-303) [7,7],
        Mill Store Island "Crane spares"),
    unit!("B03" garage (168,-319) [8,6],
        Garage Mill Bays "Scrap shears"),
    unit!("B04" post_office (79,-289) [6,5],
        Reception Sorting Spine "Salvage weighbridge"),
    unit!("B05" pharmacy (102,-312) [6,6],
        Clinic Chemist Dogleg "Burns centre",
        Lab Office Offset "Shift surgery"),
    unit!("B06" workshop (248,-198) [5,6],
        Workshop Store Spine "Roller repair"),
    unit!("B07" workshop (139,-141) [7,5],
        Boiler Radio Offset "Quench control"),
    unit!("B08" diner (86,-240) [6,5],
        Diner Kitchen Gallery "Furnace mess"),
    unit!("B09" warehouse (148,-240) [7,5],
        Mill Freight Run "Electrode store"),
    unit!("B10" launderette (222,-78) [6,7],
        Workshop Mill Island "Refractory shop"),
    unit!("B11" workshop (264,-225) [6,8],
        Boiler Lab Bays "Oxygen plant"),
    unit!("B12" terrace (153,-379) [7,5],
        Radio Office Split "Ropeway control",
        Bedsit Workshop Run "Winch inspector"),

    // C  Garage and motor works
    unit!("C01" workshop (-84,30) [8,8],
        Workshop Store Spine "Kerr’s toolroom",
        Parlour Bedroom Offset "Kerr’s flat"),
    unit!("C02" garage (-205,-137) [6,9],
        Workshop Garage Gallery "Stator repair"),
    unit!("C03" workshop (-214,-78) [5,6],
        Mill Store Bays "Shield gas"),
    unit!("C04" garage (-160,-57) [6,9],
        Garage Workshop Offset "Torch repairs"),
    unit!("C05" workshop (-192,-56) [6,8],
        Workshop Mill Spine "Pipefitters"),
    unit!("C06" post_office (-101,-13) [8,5],
        Stall Store Dogleg "Hire counter"),
    unit!("C07" workshop (-52,-138) [6,7],
        Mill Lab Run "Coil varnish"),
    unit!("C08" diner (-110,16) [5,6],
        Kitchen Diner Gallery "Garage cafe"),
    unit!("C09" studio_apartment (-260,-4) [7,6],
        Kitchen Workshop Dogleg "Tow driver’s house",
        Bedroom Reading Split "Model cars"),
    unit!("C10" warehouse (-16,-127) [5,9],
        Electronics Freight Bays "Traction stores"),
    unit!("C11" launderette (-149,-29) [5,5],
        Laundry Shelter Island "Contractors’ wash"),
    unit!("C12" grocer (-35,40) [5,5],
        Stall Market Split "Roadside kiosk"),

    // D  Freight and dispatch
    unit!("D01" post_office (34,-89) [6,9],
        Sorting Records Run "Traffic office",
        Radio Office Spine "Spur interlocking"),
    unit!("D02" warehouse (-46,147) [5,10],
        Records Freight Split "Rail inventory"),
    unit!("D03" garage (-176,181) [10,6],
        Garage Store Gallery "Forklift depot"),
    unit!("D04" workshop (-218,132) [5,10],
        Workshop Freight Island "Load testing"),
    unit!("D05" post_office (-218,97) [5,5],
        Office Sorting Offset "Bonded customs"),
    unit!("D06" post_office (-102,90) [7,5],
        Reception Records Split "Time office"),
    unit!("D07" warehouse (33,142) [5,8],
        Freight Stall Run "Parcels shed"),
    unit!("D08" diner (-50,186) [5,6],
        Kitchen Bar Dogleg "Yard tea hut"),
    unit!("D09" workshop (0,-313) [5,5],
        Radio Workshop Spine "North signal box"),
    unit!("D10" warehouse (34,-242) [5,6],
        Boiler Store Island "Sand drying"),
    unit!("D11" garage (34,391) [6,6],
        Garage Office Run "Line patrol"),
    unit!("D12" workshop (-2,-83) [5,6],
        Electronics Mill Split "Points workshop"),
    unit!("D13" warehouse (-272,119) [6,8],
        Records Freight Offset "Dead letter shed"),

    // E  Vehicle refit
    unit!("E01" garage (157,140) [8,6],
        Garage Workshop Bays "Armour inspection",
        Records Office Spine "Vehicle registry"),
    unit!("E02" workshop (97,74) [5,6],
        Electronics Lab Offset "Rangefinders"),
    unit!("E03" post_office (203,35) [6,5],
        Office Radio Gallery "Movement control"),
    unit!("E04" warehouse (155,-15) [9,8],
        Mill Workshop Spine "Fuel service"),
    unit!("E05" workshop (219,-16) [5,7],
        Boiler Store Split "Paint mixer"),
    unit!("E06" diner (79,-21) [7,6],
        Diner Bar Island "Hauliers’ stop"),
    unit!("E07" warehouse (190,137) [5,6],
        Freight Store Dogleg "Track shoes"),
    unit!("E08" workshop (97,109) [5,6],
        Workshop Garage Gallery "Fitting room"),

    // F  Optics and sight fitting
    unit!("F01" workshop (151,294) [9,6],
        Electronics Workshop Bays "Sight assembly",
        Lab Reading Split "Acceptance lab"),
    unit!("F02" workshop (204,242) [7,5],
        Workshop Mill Run "Lens grinding"),
    unit!("F03" warehouse (209,217) [5,6],
        Cold Store Spine "Optical blanks"),
    unit!("F04" post_office (107,204) [5,7],
        Radio Office Dogleg "Plant security"),
    unit!("F05" library (110,290) [5,6],
        Reading Records Offset "Test records"),
    unit!("F06" workshop (197,294) [5,6],
        Lab Electronics Island "Calibration bench"),
    unit!("F07" post_office (83,347) [6,5],
        Reception Office Split "South pass office"),

    // G  Bathhouse and housing
    unit!("G01" diner (-195,325) [9,8],
        Diner Kitchen Spine "Works canteen",
        Office Reading Dogleg "Union rooms"),
    unit!("G02" terrace (-155,328) [6,7],
        Kitchen Parlour Gallery "Boilerman’s flat",
        Bedroom Bedroom Split "Family loft"),
    unit!("G03" pharmacy (-215,223) [6,7],
        Clinic Shelter Run "Quarry rescue"),
    unit!("G04" studio_apartment (-165,233) [7,7],
        Kitchen Laundry Bays "Lodgers’ kitchen",
        Shelter Bedroom Run "Bunk floor",
        Parlour Tapes Offset "Union listening room"),
    unit!("G05" launderette (-205,252) [6,5],
        Laundry Store Island "Soap house"),
    unit!("G06" post_office (-104,311) [6,7],
        Reception Records Spine "Pay office"),
    unit!("G07" grocer (-82,329) [5,6],
        Market Cold Dogleg "Shift cooperative"),
    unit!("G08" garage (-254,365) [6,5],
        Garage Radio Split "Last bus depot"),
    unit!("G09" terrace (-272,215) [6,8],
        Radio Workshop Offset "Outfall watch",
        Bedroom Reading Gallery "Warden’s room"),
    unit!("G10" diner (-139,383) [6,5],
        Bar Kitchen Island "Drivers’ bar"),
    unit!("G11" warehouse (-4,300) [5,9],
        Freight Workshop Run "Return crates"),

    // H  Barracks and guard detail
    unit!("H01" studio_apartment (272,90) [7,10],
        Shelter Store Spine "Barracks one",
        Bedroom Shelter Bays "East dormitory"),
    unit!("H02" studio_apartment (267,131) [7,9],
        Laundry Shelter Offset "Barracks two",
        Shelter Bedroom Run "Duty bunks"),
    unit!("H03" diner (268,172) [6,9],
        Kitchen Diner Dogleg "Field kitchen"),
    unit!("H04" pharmacy (221,174) [5,6],
        Clinic Store Split "Aid station"),
    unit!("H05" workshop (269,344) [5,6],
        Boiler Workshop Island "Generator crew"),
    unit!("H06" warehouse (115,149) [6,5],
        Store Sorting Spine "Quartermaster"),
    unit!("H07" post_office (234,92) [6,7],
        Radio Electronics Run "Radio command",
        Office Records Bays "Operations room"),
    unit!("H08" garage (273,7) [6,8],
        Garage Shelter Gallery "Dog section"),
    unit!("H09" terrace (273,-18) [5,5],
        Bedsit Reading Offset "Duty officer"),
    unit!("H10" post_office (271,-59) [5,6],
        Electronics Radio Spine "Hill repeater"),
];

pub(crate) fn occupants() -> impl Iterator<Item = &'static Occupant> {
    BOOK.iter().map(|p| &p.tenant)
}

pub(super) fn add(p: &mut Plan) {
    for unit in BOOK {
        let [w, d] = unit.bays;
        let key = format!("blackpine_{}_{}", unit.shell, p.0.transforms.len());
        let (paint, trim, skin) = match unit.tenant.door_code().as_bytes()[0] {
            b'A' => ("cream", "brine", "corrugated"),
            b'B' => ("oxide", "smoke", "concrete"),
            b'C' => ("ocean", "chalk", "corrugated"),
            b'D' => ("smoke", "oxide", "tile"),
            b'E' => ("brine", "cream", "corrugated"),
            b'F' => ("chalk", "ocean", "tile"),
            b'G' => ("cream", "oxide", "concrete"),
            _ => ("brine", "smoke", "concrete"),
        };
        p.shop(
            unit.shell,
            [unit.x, unit.z],
            [w, d, unit.tenant.floors.len() as i32],
            0.,
            "",
            "gold",
        );
        let t = p.0.transforms.remove(&key).unwrap();
        assert!(p.0.transforms.insert(unit.tenant.id.into(), t).is_none());
        for cell in p.0.cells.values_mut().filter(|c| c.building_id == key) {
            cell.building_id = unit.tenant.id.into();
            cell.paint = Some(paint.into());
            cell.trim = Some(trim.into());
            cell.cladding = Some(skin.into());
            cell.roof = Some("flat".into());
        }
    }
}

pub(crate) fn directory() -> String {
    use std::fmt::Write;
    let mut data = String::new();
    for unit in BOOK {
        let o = &unit.tenant;
        writeln!(
            &mut data,
            "{}\t{}\t{}",
            o.door_code(),
            o.floors[0].title,
            o.floors.get(1).map(|f| f.title).unwrap_or("")
        )
        .unwrap();
    }
    data
}
