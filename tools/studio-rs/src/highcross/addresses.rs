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
    pub height: f32,
}

macro_rules! at {
    ($key:literal $shell:ident ($x:expr, $z:expr) [$w:expr,$d:expr] $top:literal,
        $($front:ident $back:ident $plan:ident $name:literal),+ $(,)?) => {
        Parcel {
            tenant: Occupant {
                address: concat!("H-", $key),
                id: concat!("highcross_", $key),
                floors: &[$( Floor { front: $front, back: $back, plan: $plan, title: $name }, )+],
            },
            shell: stringify!($shell),
            x: $x as f32, z: $z as f32, bays: [$w, $d], height: $top as f32,
        }
    }
}

#[rustfmt::skip]
pub(super) const BOOK: &[Parcel] = &[
    // A · North steps. The old laundry and tenants' rooms turn their
    // backs on the bus street and share a drying yard inside the estate.
    at!("A01" library (-160,-291) [7,5] 48,
        Reception Reading Split "Tenants' union", Office Print Gallery "Rent appeals"),
    at!("A02" launderette (-182,-310) [4,7] 0,
        Laundry Store Run "Estate wash house"),
    at!("A03" studio_apartment (-161,-361) [8,5] 67,
        Parlour Kitchen Dogleg "Night nurse's maisonette", Bedroom Reading Bays "Two sisters' room",
        Bedsit Radio Split "Radio enthusiast"),
    at!("A04" terrace (-114,-344) [5,8] 42,
        Kitchen Parlour Offset "Breakfast room", Bedroom Office Spine "Dressmaker's landing"),
    at!("A05" grocer (-112,-291) [4,6] 0,
        Market Cold Run "Milk and provisions"),
    at!("A06" studio_apartment (-215,-348) [5,7] 49,
        Reception Laundry Gallery "Block 17 porter", Parlour Tapes Split "Video club flat",
        Bedroom Kitchen Island "Porter's bachelor flat"),
    at!("A07" workshop (-252,-345) [6,4] 0,
        Workshop Electronics Bays "Aerial repair"),
    at!("A08" diner (-238,-289) [7,4] 0,
        Diner Kitchen Spine "First shift cafe"),
    at!("A09" pharmacy (-252,-219) [5,5] 16,
        Chemist Store Island "Estate dispensary", Clinic Office Split "Health visitor"),
    at!("A10" house (-213,-177) [5,5] 0,
        Parlour Kitchen Offset "Boilerman's cottage", Bedroom Radio Dogleg "Watch room"),
    at!("A11" terrace (-164,-213) [5,8] 39,
        Parlour Kitchen Gallery "Braided rug flat", Bedroom Workshop Bays "Model maker's room"),
    at!("A12" bookshop (-117,-178) [6,5] 0,
        Reading Stall Offset "Newspaper library", Records Print Split "Local circular"),
    at!("A13" studio_apartment (-116,-251) [6,5] 73,
        Reception Shelter Dogleg "Block 22 refuge", Kitchen Parlour Run "Caretaker's flat",
        Bedsit Reading Offset "Lodger's studio"),
    at!("A14" garage (-232,-131) [5,5] 0,
        Garage Store Bays "Estate motor pool"),
    at!("A15" launderette (-210,-69) [6,5] 14,
        Laundry Shelter Split "Overnight laundry", Bedroom Bedsit Gallery "Temporary lodging"),
    at!("A16" post_office (-169,-122) [6,4] 0,
        Sorting Stall Spine "Collection counter", Office Records Dogleg "Postal orders"),
    at!("A17" video_store (-123,-79) [5,6] 35,
        Tapes Electronics Island "Video rental and TV repair", Office Store Split "Rental accounts"),

    // B · North Infirmary. The sterile side of the avenue faces the public
    // entrance. Supplies arrive from the independent east ambulance yard.
    at!("B01" pharmacy (31,-288) [7,9] 37,
        Reception Clinic Spine "Outpatients", Clinic Lab Bays "Blood bank",
        Office Records Split "Patient registry"),
    at!("B02" post_office (-35,-290) [7,5] 23,
        Records Stall Gallery "Benefit office", Sorting Office Spine "Unclaimed cheques"),
    at!("B03" hotel (-32,-347) [6,9] 68,
        Reception Diner Island "Visiting families", Bedroom Kitchen Bays "Family accommodation",
        Bedroom Laundry Split "Long stay rooms"),
    at!("B04" bookshop (-75,-332) [5,5] 0,
        Reading Market Dogleg "Flowers and newspapers"),
    at!("B05" pharmacy (74,-358) [6,6] 0,
        Lab Cold Spine "Pathology", Records Office Gallery "Pathology library"),
    at!("B06" warehouse (128,-317) [6,8] 0,
        Cold Freight Run "Sterile deliveries"),
    at!("B07" workshop (185,-358) [5,7] 0,
        Workshop Lab Gallery "Prosthetic workshop"),
    at!("B08" garage (232,-344) [8,6] 0,
        Garage Office Spine "Ambulance control"),
    at!("B09" launderette (248,-314) [5,4] 0,
        Laundry Cold Offset "Linen transfer"),
    at!("B10" hotel (185,-271) [6,6] 54,
        Reception Office Offset "Residents' hall", Bedsit Bedroom Split "Night registrar's quarters",
        Bedroom Parlour Gallery "Junior doctors"),
    at!("B11" workshop (124,-257) [5,7] 12,
        Electronics Workshop Dogleg "Imaging repair"),
    at!("B12" pharmacy (159,-205) [6,5] 0,
        Clinic Chemist Offset "Animal bite unit", Lab Shelter Split "Observation"),
    at!("B13" warehouse (245,-254) [7,9] 16,
        Freight Sorting Bays "Medical stores", Office Radio Dogleg "Stores dispatcher"),
    at!("B14" diner (255,-202) [6,4] 0,
        Diner Stall Gallery "Ambulance canteen"),
    at!("B15" library (-66,-219) [7,6] 44,
        Reading Records Spine "Technical library", Print Office Run "Microfiche copy service",
        Reading Radio Offset "Talking books"),
    at!("B16" bookshop (-32,-180) [7,5] 0,
        Stall Reading Gallery "Bookstall under the flyover"),
    at!("B17" restaurant (37,-181) [8,5] 21,
        Diner Kitchen Bays "Night porter grill", Bar Tapes Dogleg "Staff social club"),
    at!("B18" studio_apartment (87,-220) [5,5] 56,
        Kitchen Bedsit Split "Ambulance flats", Parlour Bedroom Dogleg "South-facing flat"),

    // C · Civic pair and licence offices. The service bridge spans the
    // gap between the tall pair. Records has an independent public exit.
    at!("C01" post_office (37,-111) [10,10] 121,
        Radio Exchange Spine "Control room", Office Radio Island "Signal engineers",
        Records Electronics Offset "Interlocking diagrams"),
    at!("C02" video_store (35,-76) [7,5] 0,
        Electronics Store Split "Pocket radios and clocks"),
    at!("C03" library (-39,-99) [11,12] 105,
        Records Reception Gallery "Public records", Print Office Dogleg "Drawing office",
        Records Reading Run "Municipal survey archive"),
    at!("C04" post_office (-34,-135) [8,4] 0,
        Stall Office Split "Licence payments"),
    at!("C05" restaurant (-35,-65) [7,5] 0,
        Diner Kitchen Run "Civil service dining room"),
    at!("C06" workshop (-87,-88) [5,6] 0,
        Print Workshop Gallery "Stencil room"),
    at!("C07" bookshop (104,-101) [5,8] 39,
        Records Stall Spine "Land registry", Office Reading Bays "Title disputes"),
    at!("C08" post_office (147,-136) [5,6] 0,
        Sorting Radio Dogleg "Pneumatic dispatch"),
    at!("C09" library (147,-81) [6,5] 0,
        Reading Office Island "Citizens' advice"),
    at!("C10" warehouse (195,-139) [8,9] 31,
        Freight Records Gallery "Vault intake", Records Office Spine "Deed bundles"),
    at!("C11" garage (248,-148) [6,5] 0,
        Garage Workshop Split "Bailiff's impound"),
    at!("C12" diner (235,-84) [4,7] 0,
        Diner Bar Offset "Surveyors' lunch bar"),
    at!("C13" workshop (187,-90) [6,7] 16,
        Workshop Print Bays "Enamel sign works", Electronics Office Split "Lettering studio"),

    // D · Exchange. A west ticket concourse, mail tracks, railwaymen's
    // welfare, the signalling works and a late parade under one viaduct.
    at!("D01" warehouse (-137,4) [11,9] 0,
        Sorting Freight Spine "Parcel exchange", Office Records Offset "Missing mail"),
    at!("D02" post_office (-80,-24) [7,5] 23,
        Stall Sorting Bays "Poste restante", Radio Electronics Split "Telex booths"),
    at!("D03" relay_hall (-36,-14) [6,12] 0,
        Exchange Stall Spine "West ticket concourse"),
    at!("D04" grocer (-34,36) [6,6] 0,
        Market Stall Island "Platform provisions"),
    at!("D05" diner (-61,40) [7,5] 0,
        Diner Kitchen Gallery "Last service counter"),
    at!("D06" hotel (-145,66) [8,6] 52,
        Reception Bar Dogleg "Railway hotel", Bedroom Laundry Spine "Railway lodgings",
        Bedroom Radio Bays "Radio inspector", Shelter Kitchen Split "Overflow beds"),
    at!("D07" workshop (-210,9) [6,8] 0,
        Workshop Garage Gallery "Brake testing"),
    at!("D08" warehouse (-239,68) [9,6] 0,
        Freight Cold Offset "Night freight"),
    at!("D09" garage (-252,-17) [6,6] 0,
        Garage Workshop Run "Switch motor shop"),
    at!("D10" restaurant (34,-28) [7,7] 22,
        Diner Kitchen Split "Commuter restaurant", Bar Radio Gallery "Railwaymen's club"),
    at!("D11" bookshop (35,39) [7,8] 0,
        Stall Tapes Run "East news and tapes"),
    at!("D12" relay_hall (65,49) [5,10] 0,
        Exchange Radio Spine "Long distance booths"),
    at!("D13" garage (122,-39) [10,5] 0,
        Garage Office Offset "Motorail ramp"),
    at!("D14" post_office (111,32) [7,7] 36,
        Sorting Freight Spine "Unclaimed luggage", Office Records Split "Parcel tracing"),
    at!("D15" diner (193,45) [7,6] 0,
        Kitchen Diner Dogleg "Staff mess"),
    at!("D16" workshop (255,7) [7,8] 0,
        Electronics Workshop Split "Train radio repair"),
    at!("D17" warehouse (202,-39) [8,6] 0,
        Freight Store Spine "Track materials"),
    at!("D18" workshop (-81,61) [5,4] 0,
        Electronics Radio Bays "Bus dispatcher"),

    // E · Covered shopping walk and wholesale market. Short north-south
    // shops lead into a dry arcade. Fish arrives at the western cold store.
    at!("E01" grocer (-146,119) [13,8] 0,
        Market Stall Bays "Market hall", Office Sorting Offset "Traders' office"),
    at!("E02" bookshop (-37,102) [5,5] 0,
        Reading Office Dogleg "Travel and maps"),
    at!("E03" video_store (-37,124) [5,6] 0,
        Tapes Electronics Run "Private hire library"),
    at!("E04" pharmacy (-37,151) [5,7] 0,
        Chemist Lab Offset "Optician and darkroom"),
    at!("E05" arcade (-83,124) [7,8] 49,
        Arcade Stall Island "Pinball club", Electronics Store Gallery "Board repair"),
    at!("E06" diner (-125,169) [5,6] 0,
        Fish Kitchen Run "Fry counter"),
    at!("E07" warehouse (-181,168) [8,7] 0,
        Cold Fish Split "Fish auction"),
    at!("E08" launderette (-222,110) [6,5] 0,
        Laundry Workshop Gallery "Sack mending"),
    at!("E09" garage (-252,154) [5,8] 0,
        Garage Cold Spine "Refrigeration service"),
    at!("E10" restaurant (36,112) [8,6] 44,
        Bar Diner Bays "Music cafe", Electronics Tapes Dogleg "Record dealer's studio"),
    at!("E11" hotel (76,144) [6,9] 58,
        Reception Stall Run "Coach hotel", Bedroom Office Gallery "Travelling sales",
        Bedroom Parlour Split "Top floor suite"),
    at!("E12" studio_apartment (124,109) [8,6] 63,
        Parlour Kitchen Gallery "South arcade flats", Bedroom Tapes Dogleg "Cassette collector",
        Kitchen Office Split "Bookkeeper's home"),
    at!("E13" bookshop (164,149) [8,5] 0,
        Print Reading Run "Photo lab", Records Office Offset "Proofing room"),
    at!("E14" grocer (245,95) [10,6] 0,
        Market Cold Spine "Cooperative store"),
    at!("E15" studio_apartment (218,120) [5,7] 31,
        Kitchen Parlour Split "Grocer's rooms", Bedroom Reading Bays "Corner bedroom"),
    at!("E16" pharmacy (-146,214) [8,5] 0,
        Clinic Office Gallery "Trade injuries"),
    at!("E17" terrace (-110,232) [4,6] 36,
        Diner Kitchen Offset "Yard cafe", Bedroom Kitchen Spine "Cafe owner's rooms"),
    at!("E18" hotel (-52,205) [7,7] 55,
        Reception Reading Island "Terminus boarding house", Bedroom Laundry Run "Short stay rooms"),
    at!("E19" grocer (-32,246) [6,5] 0,
        Market Sorting Split "Home delivery"),
    at!("E20" garage (-249,221) [6,7] 0,
        Garage Electronics Bays "Meter calibration shop"),
    at!("E21" warehouse (-202,258) [8,8] 0,
        Freight Market Island "Fruit wholesalers"),

    // F · District heating, motor depot, and the last blocks of the line.
    at!("F01" workshop (152,221) [12,10] 24,
        Boiler Workshop Dogleg "District heat", Radio Office Gallery "Boiler watch"),
    at!("F02" post_office (36,196) [7,5] 0,
        Office Stall Split "Heating accounts", Records Print Spine "Meter records"),
    at!("F03" workshop (78,242) [7,7] 0,
        Workshop Electronics Island "Thermostat works"),
    at!("F04" garage (132,263) [5,6] 0,
        Garage Store Run "Pipe team garage"),
    at!("F05" warehouse (221,184) [10,7] 18,
        Freight Workshop Bays "Valve store", Office Sorting Gallery "Parts desk"),
    at!("F06" workshop (238,263) [6,6] 0,
        Boiler Radio Offset "Ash hoist"),
    at!("F07" warehouse (225,310) [11,7] 0,
        Freight Cold Run "Contractors' yard"),
    at!("F08" workshop (184,355) [6,9] 19,
        Workshop Electronics Spine "Motor rewind", Office Records Offset "Service schedules"),
    at!("F09" garage (232,356) [8,7] 0,
        Garage Workshop Dogleg "Coach works"),
    at!("F10" post_office (140,322) [5,8] 0,
        Office Radio Spine "Tram depot control"),
    at!("F11" diner (73,310) [6,5] 0,
        Diner Kitchen Gallery "Depot canteen"),
    at!("F12" studio_apartment (37,346) [8,10] 48,
        Reception Workshop Offset "Union housing", Kitchen Parlour Split "Night shift family",
        Bedroom Reading Gallery "Exam room"),
    at!("F13" garage (-61,309) [7,6] 0,
        Garage Stall Island "Hire cars"),
    at!("F14" hotel (-57,363) [7,5] 76,
        Reception Bar Spine "South end hotel", Bedroom Shelter Bays "Stranded passengers",
        Office Radio Split "Watch command"),
    at!("F15" grocer (-107,305) [6,6] 0,
        Market Cold Offset "New town cooperative"),
    at!("F16" studio_apartment (-142,361) [9,6] 62,
        Kitchen Parlour Spine "Warden's flat", Bedroom Radio Split "Intercept post"),
    at!("F17" terrace (-200,310) [7,5] 31,
        Parlour Bedroom Dogleg "South facing bedsit", Kitchen Parlour Gallery "Pianist's flat"),
    at!("F18" launderette (-230,360) [6,6] 0,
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
        p.shop(a.shell, [a.x, a.z], [w, d, a.tenant.floors.len() as i32], 0., "", "gold");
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
