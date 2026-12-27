//! The floor at street level comes first. Use one permanent parcel key for
//! the shell, street address, stair, furnishings, plate and contract target.
//! Dimensions count three metre bays in X and Z. Height is the complete
//! building including any inaccessible lift-served storeys above the stairs.
use super::*;
use crate::rooms::{Floor, Plan::*, Use::*};

pub(super) struct Parcel {
    pub tenant: Occupant,
    shell: &'static str,
    pub x: f32,
    pub z: f32,
    pub bays: [i32; 2],
    // Degrees clockwise on the plan. Studio uses radians about +Y.
    pub bearing: f32,
    pub height: f32,
}

macro_rules! at {
    ($key:literal $shell:ident ($x:expr, $z:expr, $bearing:expr) [$w:expr,$d:expr] $top:literal,
        $($front:ident $back:ident $plan:ident $name:literal),+ $(,)?) => {
        Parcel {
            tenant: Occupant {
                address: concat!("H-", $key),
                id: concat!("highcross_", $key),
                floors: &[$( Floor { front: $front, back: $back, plan: $plan, title: $name }, )+],
            },
            shell: stringify!($shell),
            x: $x as f32, z: $z as f32, bearing: $bearing as f32, bays: [$w, $d], height: $top as f32,
        }
    }
}

#[rustfmt::skip]
pub(super) const BOOK: &[Parcel] = &[
    // A · North steps. The old laundry and tenants' rooms turn their
    // backs on the bus street and share a drying yard inside the estate.
    at!("A01" library (-160,-291,0) [7,5] 48,
        Reception Reading Split "Tenants' union", Office Print Gallery "Rent appeals"),
    at!("A02" launderette (-178.8,-311.5,-11) [4,7] 0,
        Laundry Store Run "Estate wash house"),
    at!("A03" studio_apartment (-160.7,-361,-15) [8,5] 67,
        Parlour Kitchen Dogleg "Night nurse's maisonette", Bedroom Reading Bays "Two sisters' room",
        Bedsit Radio Split "Radio enthusiast"),
    at!("A04" terrace (-114,-344,0) [5,8] 42,
        Kitchen Parlour Offset "Breakfast room", Bedroom Office Spine "Dressmaker's landing"),
    at!("A05" grocer (-112,-291,0) [4,6] 0,
        Market Cold Run "Milk and provisions"),
    at!("A06" studio_apartment (-215,-348,4) [5,7] 49,
        Reception Laundry Gallery "Block 17 porter", Parlour Tapes Split "Video club flat",
        Bedroom Kitchen Island "Porter's bachelor flat"),
    at!("A07" workshop (-252,-345,-10) [6,4] 0,
        Workshop Electronics Bays "Aerial repair"),
    at!("A08" diner (-239.4,-294.5,-12) [7,4] 0,
        Diner Kitchen Spine "First shift cafe"),
    at!("A09" pharmacy (-252,-219,24) [5,5] 16,
        Chemist Store Island "Estate dispensary", Clinic Office Split "Health visitor"),
    at!("A10" house (-216.3,-179.9,-12) [5,5] 0,
        Parlour Kitchen Offset "Boilerman's cottage", Bedroom Radio Dogleg "Watch room"),
    at!("A11" terrace (-164,-214.8,0) [5,8] 39,
        Parlour Kitchen Gallery "Braided rug flat", Bedroom Workshop Bays "Model maker's room"),
    at!("A12" bookshop (-117,-178,0) [6,5] 0,
        Reading Stall Offset "Newspaper library", Records Print Split "Local circular"),
    at!("A13" studio_apartment (-116,-251.2,0) [6,5] 73,
        Reception Shelter Dogleg "Block 22 refuge", Kitchen Parlour Run "Caretaker's flat",
        Bedsit Reading Offset "Lodger's studio"),
    at!("A14" garage (-232,-131,-24) [5,5] 0,
        Garage Store Bays "Estate motor pool"),
    at!("A15" launderette (-210,-69,13) [6,5] 14,
        Laundry Shelter Split "Overnight laundry", Bedroom Bedsit Gallery "Temporary lodging"),
    at!("A16" post_office (-171.4,-122.7,16) [6,4] 0,
        Sorting Stall Spine "Collection counter", Office Records Dogleg "Postal orders"),
    at!("A17" video_store (-125.4,-78.7,-6) [5,6] 35,
        Tapes Electronics Island "Video rental and TV repair", Office Store Split "Rental accounts"),

    // B · North Infirmary. The sterile side of the avenue faces the public
    // entrance. The coach depot houses the ambulance and laundry annex.
    at!("B01" pharmacy (31,-288,0) [7,9] 37,
        Reception Clinic Spine "Outpatients", Clinic Lab Bays "Blood bank",
        Office Records Split "Patient registry"),
    at!("B02" post_office (-35,-290,0) [7,5] 23,
        Records Stall Gallery "Benefit office", Sorting Office Spine "Unclaimed cheques"),
    at!("B03" hotel (-32,-347,-8) [6,9] 68,
        Reception Diner Island "Visiting families", Bedroom Kitchen Bays "Family accommodation",
        Bedroom Laundry Split "Long stay rooms"),
    at!("B04" bookshop (-75,-332,0) [5,5] 0,
        Reading Market Dogleg "Flowers and newspapers"),
    at!("B05" pharmacy (74,-358,22) [6,6] 0,
        Lab Cold Spine "Pathology", Records Office Gallery "Pathology library"),
    at!("B06" warehouse (127.8,-317.8,-10) [6,8] 0,
        Cold Freight Run "Sterile deliveries"),
    at!("B07" workshop (-372.2,-357.9,40) [5,7] 0,
        Workshop Lab Gallery "Prosthetic workshop"),
    at!("B08" garage (-331.9,-356.4,10) [8,6] 0,
        Garage Office Spine "Ambulance control", Radio Records Gallery "Mutual aid dispatch"),
    at!("B09" launderette (-313,-391.4,0) [5,4] 0,
        Laundry Cold Offset "Linen transfer"),
    at!("B10" hotel (183.9,-269.8,28) [6,6] 54,
        Reception Office Offset "Residents' hall", Bedsit Bedroom Split "Night registrar's quarters",
        Bedroom Parlour Gallery "Junior doctors"),
    at!("B11" workshop (124,-257,-10) [5,7] 12,
        Electronics Workshop Dogleg "Imaging repair"),
    at!("B12" pharmacy (158.9,-205,0) [6,5] 0,
        Clinic Chemist Offset "Animal bite unit", Lab Shelter Split "Observation"),
    at!("B13" warehouse (190,-210,0) [7,9] 16,
        Freight Sorting Bays "Medical stores", Office Radio Dogleg "Stores dispatcher"),
    at!("B14" diner (159.4,-320.9,23) [6,4] 0,
        Diner Stall Gallery "Ambulance canteen"),
    at!("B15" library (-65.9,-219.5,-14) [7,6] 44,
        Reading Records Spine "Technical library", Print Office Run "Microfiche copy service",
        Reading Radio Offset "Talking books"),
    at!("B16" bookshop (-31.1,-179.8,0) [7,5] 0,
        Stall Reading Gallery "Bookstall under the flyover"),
    at!("B17" restaurant (37,-181,0) [8,5] 21,
        Diner Kitchen Bays "Night porter grill", Bar Tapes Dogleg "Staff social club"),
    at!("B18" studio_apartment (83.3,-221.3,11) [5,5] 56,
        Kitchen Bedsit Split "Ambulance flats", Parlour Bedroom Dogleg "South-facing flat"),

    // C · Civic pair and licence offices. The service bridge spans the
    // gap between the tall pair. Records has an independent public exit.
    at!("C01" post_office (37,-111,0) [10,10] 121,
        Radio Exchange Spine "Control room", Office Radio Island "Signal engineers",
        Records Electronics Offset "Interlocking diagrams"),
    at!("C02" video_store (35,-76,-10) [7,5] 0,
        Electronics Store Split "Pocket radios and clocks"),
    at!("C03" library (-39,-99,0) [11,12] 105,
        Records Reception Gallery "Public records", Print Office Dogleg "Drawing office",
        Records Reading Run "Municipal survey archive"),
    at!("C04" post_office (-34,-135,0) [8,4] 0,
        Stall Office Split "Licence payments"),
    at!("C05" restaurant (-34.9,-65.9,8) [7,5] 0,
        Diner Kitchen Run "Civil service dining room"),
    at!("C06" workshop (-87.2,-89.8,-6) [5,6] 0,
        Print Workshop Gallery "Stencil room"),
    at!("C07" bookshop (109.6,-99.8,12) [5,8] 39,
        Records Stall Spine "Land registry", Office Reading Bays "Title disputes"),
    at!("C08" post_office (142.6,-138.3,0) [5,6] 0,
        Sorting Radio Dogleg "Pneumatic dispatch"),
    at!("C09" library (148.3,-77.6,-17) [6,5] 0,
        Reading Office Island "Citizens' advice"),
    at!("C10" warehouse (194.4,-139.8,26) [8,9] 31,
        Freight Records Gallery "Vault intake", Records Office Spine "Deed bundles"),
    at!("C11" garage (247,-143.2,-35) [6,5] 0,
        Garage Workshop Split "Bailiff's impound"),
    at!("C12" diner (235.8,-86.1,20) [4,7] 0,
        Diner Bar Offset "Surveyors' lunch bar"),
    at!("C13" workshop (187.3,-88.4,-10) [6,7] 16,
        Workshop Print Bays "Enamel sign works", Electronics Office Split "Lettering studio"),

    // D · Exchange. A west ticket concourse, mail tracks, railwaymen's
    // welfare, the signalling works and a late parade under one viaduct.
    at!("D01" warehouse (-137,4,0) [11,9] 0,
        Sorting Freight Spine "Parcel exchange", Office Records Offset "Missing mail"),
    at!("D02" post_office (-80,-24,-9) [7,5] 23,
        Stall Sorting Bays "Poste restante", Radio Electronics Split "Telex booths"),
    at!("D03" relay_hall (-35.7,-14,-9) [6,12] 0,
        Exchange Stall Spine "West ticket concourse"),
    at!("D04" grocer (-34,36,-9) [6,6] 0,
        Market Stall Island "Platform provisions"),
    at!("D05" diner (-61,40,-9) [7,5] 0,
        Diner Kitchen Gallery "Last service counter"),
    at!("D06" hotel (-145,66,0) [8,6] 52,
        Reception Bar Dogleg "Railway hotel", Bedroom Laundry Spine "Railway lodgings",
        Bedroom Radio Bays "Radio inspector", Shelter Kitchen Split "Overflow beds"),
    at!("D07" workshop (-212.1,9.4,-12) [6,8] 0,
        Workshop Garage Gallery "Brake testing"),
    at!("D08" warehouse (-239,68,-13) [9,6] 0,
        Freight Cold Offset "Night freight"),
    at!("D09" garage (-252,-17,13) [6,6] 0,
        Garage Workshop Run "Switch motor shop"),
    at!("D10" restaurant (34,-28,-10) [7,7] 22,
        Diner Kitchen Split "Commuter restaurant", Bar Radio Gallery "Railwaymen's club"),
    at!("D11" bookshop (35,39,-9) [7,8] 0,
        Stall Tapes Run "East news and tapes"),
    at!("D12" relay_hall (65,49,-9) [5,10] 0,
        Exchange Radio Spine "Long distance booths"),
    at!("D13" garage (121.9,-38.5,12) [10,5] 0,
        Garage Office Offset "Motorail ramp"),
    at!("D14" post_office (111,32,-9) [7,7] 36,
        Sorting Freight Spine "Unclaimed luggage", Office Records Split "Parcel tracing"),
    at!("D15" diner (193,45,5) [7,6] 0,
        Kitchen Diner Dogleg "Staff mess"),
    at!("D16" workshop (255,7,-5) [7,8] 0,
        Electronics Workshop Split "Train radio repair"),
    at!("D17" warehouse (202,-39,-10) [8,6] 0,
        Freight Store Spine "Track materials"),
    at!("D18" workshop (-81,61,-4) [5,4] 0,
        Electronics Radio Bays "Bus dispatcher"),

    // E · Covered shopping walk and wholesale market. Short north-south
    // shops lead into a dry arcade. Fish arrives at the western cold store.
    at!("E01" grocer (-146,119,0) [13,8] 0,
        Market Stall Bays "Market hall", Office Sorting Offset "Traders' office"),
    at!("E02" bookshop (-37,102,-4) [5,5] 0,
        Reading Office Dogleg "Travel and maps"),
    at!("E03" video_store (-37,124,0) [5,6] 0,
        Tapes Electronics Run "Private hire library"),
    at!("E04" pharmacy (-37,151,-11) [5,7] 0,
        Chemist Lab Offset "Optician and darkroom"),
    at!("E05" arcade (-83,121.6,0) [7,8] 49,
        Arcade Stall Island "Pinball club", Electronics Store Gallery "Board repair"),
    at!("E06" diner (-125,169,-7) [5,6] 0,
        Fish Kitchen Run "Fry counter"),
    at!("E07" warehouse (-182.1,167.7,-15) [8,7] 0,
        Cold Fish Split "Fish auction"),
    at!("E08" launderette (-221.8,113.2,-13) [6,5] 0,
        Laundry Workshop Gallery "Sack mending"),
    at!("E09" garage (-253.4,157.7,19) [5,8] 0,
        Garage Cold Spine "Refrigeration service"),
    at!("E10" restaurant (36,112,-8) [8,6] 44,
        Bar Diner Bays "Music cafe", Electronics Tapes Dogleg "Record dealer's studio"),
    at!("E11" hotel (74.8,139.2,24) [6,9] 58,
        Reception Stall Run "Coach hotel", Bedroom Office Gallery "Travelling sales",
        Bedroom Parlour Split "Top floor suite"),
    at!("E12" studio_apartment (124,109,4) [8,6] 63,
        Parlour Kitchen Gallery "South arcade flats", Bedroom Tapes Dogleg "Cassette collector",
        Kitchen Office Split "Bookkeeper's home"),
    at!("E13" bookshop (164,149,0) [8,5] 0,
        Print Reading Run "Photo lab", Records Office Offset "Proofing room"),
    at!("E14" grocer (245,95,-5) [10,6] 0,
        Market Cold Spine "Cooperative store"),
    at!("E15" studio_apartment (218,120,-16) [5,7] 31,
        Kitchen Parlour Split "Grocer's rooms", Bedroom Reading Bays "Corner bedroom"),
    at!("E16" pharmacy (-146,214,-7) [8,5] 0,
        Clinic Office Gallery "Trade injuries"),
    at!("E17" terrace (-111,232.3,-18) [4,6] 36,
        Diner Kitchen Offset "Yard cafe", Bedroom Kitchen Spine "Cafe owner's rooms"),
    at!("E18" hotel (-52,205,-11) [7,7] 55,
        Reception Reading Island "Terminus boarding house", Bedroom Laundry Run "Short stay rooms"),
    at!("E19" grocer (-32,246,0) [6,5] 0,
        Market Sorting Split "Home delivery"),
    at!("E20" garage (-210,215,10) [6,7] 0,
        Garage Electronics Bays "Meter calibration shop"),
    at!("E21" warehouse (-141.4,241.1,0) [8,8] 0,
        Freight Market Island "Fruit wholesalers"),

    // F · District heating, motor depot, and the last blocks of the line.
    at!("F01" workshop (152,221,0) [12,10] 24,
        Boiler Workshop Dogleg "District heat", Radio Office Gallery "Boiler watch"),
    at!("F02" post_office (36,196,0) [7,5] 0,
        Office Stall Split "Heating accounts", Records Print Spine "Meter records"),
    at!("F03" workshop (78,242,11) [7,7] 0,
        Workshop Electronics Island "Thermostat works"),
    at!("F04" garage (132,263,11) [5,6] 0,
        Garage Store Run "Pipe team garage"),
    at!("F05" warehouse (221,184,-18) [10,7] 18,
        Freight Workshop Bays "Valve store", Office Sorting Gallery "Parts desk"),
    at!("F06" workshop (238,263,11) [6,6] 0,
        Boiler Radio Offset "Ash hoist"),
    at!("F07" warehouse (225,310,11) [11,7] 0,
        Freight Cold Run "Contractors' yard"),
    at!("F08" workshop (184,355,17) [6,9] 19,
        Workshop Electronics Spine "Motor rewind", Office Records Offset "Service schedules"),
    at!("F09" garage (232,356.1,-6) [8,7] 0,
        Garage Workshop Dogleg "Coach works"),
    at!("F10" post_office (140,322,-14) [5,8] 0,
        Office Radio Spine "Tram depot control"),
    at!("F11" diner (73,310,-5) [6,5] 0,
        Diner Kitchen Gallery "Depot canteen"),
    at!("F12" studio_apartment (37,346,0) [8,10] 48,
        Reception Workshop Offset "Union housing", Kitchen Parlour Split "Night shift family",
        Bedroom Reading Gallery "Exam room"),
    at!("F13" garage (-61,309,0) [7,6] 0,
        Garage Stall Island "Hire cars"),
    at!("F14" hotel (-57,363,11) [7,5] 76,
        Reception Bar Spine "South end hotel", Bedroom Shelter Bays "Stranded passengers",
        Office Radio Split "Watch command"),
    at!("F15" grocer (-106.1,305,0) [6,6] 0,
        Market Cold Offset "New town cooperative"),
    at!("F16" studio_apartment (385.1,364.8,22) [9,6] 62,
        Kitchen Parlour Spine "Warden's flat", Bedroom Radio Split "Intercept post"),
    at!("F17" terrace (377.4,310.5,-30) [7,5] 31,
        Parlour Bedroom Dogleg "South facing bedsit", Kitchen Parlour Gallery "Pianist's flat"),
    at!("F18" launderette (356,375.5,-34) [6,6] 0,
        Laundry Kitchen Split "Steam laundry and tea stand"),
];

pub(super) fn survey(p: &mut Plan) {
    for a in BOOK {
        let [w, d] = a.bays;
        let index = p.0.transforms.len();
        let key = format!("highcross_{}_{index}", a.shell);
        let (paint, trim, skin) = match a.tenant.door_code().as_bytes()[0] {
            b'A' => ("smoke", "oxide", "concrete"),
            b'B' => ("chalk", "brine", "tile"),
            b'C' => ("slate", "smoke", "concrete"),
            b'D' => ("cream", "oxide", "tile"),
            b'E' => ("chalk", "ocean", "concrete"),
            _ => ("smoke", "oxide", "corrugated"),
        };
        p.shop(a.shell, [a.x, a.z], [w, d, a.tenant.floors.len() as i32], -a.bearing.to_radians(), "", "gold");
        let t = p.0.transforms.remove(&key).unwrap();
        assert!(p.0.transforms.insert(a.tenant.id.into(), t).is_none());
        for c in p.0.cells.values_mut().filter(|c| c.building_id == key) {
            c.building_id = a.tenant.id.into();
            c.paint = Some(paint.into());
            c.trim = Some(trim.into());
            c.cladding = Some(skin.into());
            c.roof = Some("flat".into());
        }
    }
}

// Only information a passer-by could reasonably learn at the door.
// Keep the stories of the individual residents in the rooms themselves.
pub(crate) fn directory() -> String {
    use std::fmt::Write;
    let mut sheets = String::new();
    for p in BOOK {
        let t = &p.tenant;
        let (name, details) = match t.door_code() {
            "A03" => ("Maisonettes", "01-03   /   RESIDENTS"),
            "A04" => ("Alterations", "01   DRESSMAKER"),
            "A06" => ("Block 17", "00   PORTER    01-02   FLATS"),
            "A10" => ("Plant cottage", "PRIVATE"),
            "A11" => ("North Steps", "FLATS   11A - 11B"),
            "A13" => ("Block 22", "00   REFUGE     01   CARETAKER"),
            "A15" => ("Overnight laundry", "01   LODGINGS"),
            "A17" => ("Video and TV repair", "01   ACCOUNTS"),
            "B02" => ("Benefit office", "01   PAYMENTS"),
            "B03" => ("Family rooms", "00   RECEPTION    01-02   ROOMS"),
            "B13" => ("Medical stores", "01   DISPATCH"),
            "B16" => ("Bookstall", "PERIODICALS   /   MAPS"),
            "B18" => ("Ambulance flats", "RESIDENTS   /   STAFF"),
            "C01" => ("Control room", "01   ENGINEERS    02   INTERLOCKING"),
            "C03" => ("Public records", "01   DRAWING OFFICE    02   ARCHIVE"),
            "C10" => ("Vault intake", "01   DEEDS"),
            "D06" => ("Railway hotel", "01-03   ROOMS     02   RADIO"),
            "D12" => ("Long distance", "CALLS   /   TELEGRAMS"),
            "E03" => ("Video library", "MEMBERS   /   RETURNS"),
            "E10" => ("Music cafe", "01   RECORDS"),
            "E11" => ("Coach hotel", "01-02   ROOMS"),
            "E12" => ("South arcade flats", "FLATS   12A - 12C"),
            "E15" => ("Grocer's rooms", "PRIVATE"),
            "E17" => ("Yard cafe", "01   PRIVATE"),
            "F12" => ("Union housing", "FLATS   12A - 12C"),
            "F14" => ("South End hotel", "01   ROOMS    02   NIGHT DESK"),
            "F16" => ("Service flats", "RESIDENTS"),
            "F17" => ("South bedsits", "FLATS   17A - 17B"),
            _ => (t.floors[0].title, ""),
        };
        let detail = if !details.is_empty() {
            details.to_owned()
        } else if t.floors.len() > 1 {
            t.floors[1..]
                .iter()
                .enumerate()
                .map(|(i, f)| format!("0{}   {}", i + 1, f.title.to_ascii_uppercase()))
                .collect::<Vec<_>>()
                .join("    ")
        } else {
            ["NORTH STEPS", "INFIRMARY", "CIVIC OFFICES", "STATION", "MARKET", "HEAT WORKS"]
                [(t.door_code().as_bytes()[0] - b'A') as usize]
                .to_owned()
        };
        writeln!(sheets, "{}\t{}\t{}", t.door_code(), name, detail).unwrap();
    }
    sheets
}
