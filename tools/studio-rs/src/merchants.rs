//! What the tenant does with a room matters as much as the shell. These
//! addresses survive moves, rotations and new floor plans. The art, height
//! and standing point still come from a specific usable fitting.
use super::Pool;
use crate::wfc_solver::SolvedBuilding;

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum Tenant {
    Office,
    Laundry,
    Home,
    Canteen,
    Grocer,
    Signal,
    Health,
    Press,
    Motors,
    Parcel,
    Lodging,
    MedicalStore,
    Dispatch,
    Archive,
    Security,
    Works,
    Luggage,
    Leisure,
    Produce,
    Music,
    Timber,
    Armoury,
    Optics,
    Billet,
    Other,
}
use Tenant::*;

pub(super) fn trade(b: &SolvedBuilding) -> Tenant {
    match b.occupant.map_or("", |o| o.address) {
        "H-A01" | "H-B02" | "H-C04" | "H-C09" | "H-D03" | "H-F02" | "P-C06" | "P-G06" => Office,
        "H-A02" | "H-A15" | "H-B09" | "H-E08" | "H-F18" | "P-A11" | "P-C11" | "P-G05" => Laundry,
        "H-A03" | "H-A06" | "H-A10" | "H-A11" | "H-A13" | "H-B10" | "H-B18" | "H-E12" | "H-E15"
        | "H-F12" | "H-F17" | "P-A09" | "P-C09" | "P-G02" => Home,
        "H-A04" | "H-A08" | "H-B14" | "H-B17" | "H-C05" | "H-C12" | "H-D05" | "H-D10" | "H-D15"
        | "H-E06" | "H-E17" | "H-F11" | "P-A05" | "P-A08" | "P-B08" | "P-C08" | "P-D08"
        | "P-E06" | "P-G01" | "P-G10" | "P-H03" => Canteen,
        "H-A05" | "H-D04" | "H-E14" | "H-F15" | "P-C12" | "P-G07" => Grocer,
        "H-A07" | "H-A17" | "H-B11" | "H-C01" | "H-C02" | "H-D09" | "H-D12" | "H-D16" | "H-E13"
        | "H-E20" | "H-F03" | "P-B01" | "P-C10" | "P-D09" | "P-D12" | "P-H07" | "P-H10" => Signal,
        "H-A09" | "H-B01" | "H-B05" | "H-B12" | "H-E04" | "H-E16" | "P-B05" | "P-G03" | "P-H04" => {
            Health
        }
        "H-A12" | "H-B04" | "H-B15" | "H-B16" | "H-C06" | "H-D11" | "H-E02" | "H-E03" => Press,
        "H-A14" | "H-B07" | "H-D07" | "H-D13" | "H-E09" | "H-F04" | "H-F09" | "H-F13" | "P-A07"
        | "P-B02" | "P-B06" | "P-C02" | "P-D03" | "P-E04" => Motors,
        "H-A16" | "H-C08" | "H-D01" | "H-D02" | "H-D08" | "H-E19" | "P-D07" | "P-D13" | "P-G11" => {
            Parcel
        }
        "H-B03" | "H-D06" | "H-E11" | "H-E18" | "H-F14" | "P-G04" => Lodging,
        "H-B06" | "H-B13" | "P-B11" | "P-C07" => MedicalStore,
        "H-B08" | "H-D18" | "H-E01" | "H-F10" | "P-A01" | "P-B04" | "P-B12" | "P-D01" | "P-E03"
        | "P-G08" => Dispatch,
        "H-C03" | "H-C07" | "P-D02" | "P-D05" | "P-F05" => Archive,
        "H-C10" | "H-C11" | "H-F06" | "H-F16" | "P-B07" | "P-D04" | "P-D06" | "P-D11" | "P-F04"
        | "P-F07" | "P-G09" | "P-H09" => Security,
        "H-C13" | "H-D17" | "H-F01" | "H-F05" | "H-F07" | "H-F08" | "P-A02" | "P-A03" | "P-B03"
        | "P-B09" | "P-B10" | "P-C03" | "P-C04" | "P-C05" | "P-D10" | "P-E05" | "P-E08"
        | "P-H05" => Works,
        "H-D14" => Luggage,
        "H-E05" => Leisure,
        "H-E07" | "H-E21" => Produce,
        "H-E10" => Music,
        "P-A04" | "P-A06" | "P-A10" => Timber,
        "P-C01" | "P-E01" | "P-E07" | "P-H06" => Armoury,
        "P-E02" | "P-F01" | "P-F02" | "P-F03" | "P-F06" => Optics,
        "P-H01" | "P-H02" | "P-H08" => Billet,
        _ => Other,
    }
}

const RADIO: Pool = ("Signal", "Receiver parts");
const REPAIR: Pool = ("Works", "Service parts");
const SUSTENANCE: Pool = ("Rations", "Provisions");
const BED: Pool = ("Effects", "Personal effects");
const AID: Pool = ("Clinic", "Treatment supplies");
const WATCH: Pool = ("Watch", "Patrol supplies");
const AMMO: Pool = ("LooseAmmo", "Spare cartridges");

impl Tenant {
    // One contextual pass over the chosen spots. A cupboard keeps its
    // doors, luggage still opens and the bench gun keeps its own magazine.
    // Change only loose pieces and the small articles on open worktops.
    pub(super) fn counter(self, pad: &str, pool: Pool, roll: u32, level: u32) -> Pool {
        if self == Other {
            return pool;
        }
        let upper = level > 0;
        if matches!(pad, "aid-trolley" | "chemist" | "centrifuge") {
            return pool;
        }
        let food = matches!(
            pad,
            "galley" | "range" | "coffee" | "breakfast" | "snack-bar" | "diner-booth" | "fish-ice"
        );
        let bench = matches!(pad, "dispatch" | "tools" | "cart");
        if matches!(self, Armoury | Security | Billet) && bench && !upper {
            if pool.0 == "WeaponCase" {
                return pool;
            }
            if roll % 3 == 0 {
                return ("AmmoBox", "Issued ammunition");
            }
        }
        if food {
            return SUSTENANCE;
        }
        if !matches!(
            pool.0,
            "Signal" | "Watch" | "Effects" | "Works" | "Clinic" | "LooseAmmo" | "Rations"
        ) {
            return pool;
        }
        let pick = (roll >> 11) % 8;
        match self {
            Health | MedicalStore if bench || pick < 5 => AID,
            Health | MedicalStore => ("Signal", "Monitor parts"),
            Canteen if pick < 6 => SUSTENANCE,
            Canteen => ("Effects", "Staff belongings"),
            Music if upper => ("Signal", "Sound desk spares"),
            Music => SUSTENANCE,
            Produce | Grocer if pick < 5 => SUSTENANCE,
            Produce | Grocer => ("Works", "Weighing scale parts"),
            Press | Leisure => {
                if pick < 5 {
                    ("Signal", "Recorded media")
                } else {
                    BED
                }
            }
            Archive => {
                if upper && pick < 3 {
                    AMMO
                } else if pick < 5 {
                    ("Effects", "Clerk’s belongings")
                } else {
                    ("Signal", "Reader parts")
                }
            }
            Office => {
                if pick < 4 {
                    ("Effects", "Office sundries")
                } else {
                    ("Signal", "Office electronics")
                }
            }
            Lodging if upper && pick < 2 => ("Clinic", "Travelling medicine"),
            Lodging => {
                if upper || pick < 5 {
                    ("Effects", "Guest belongings")
                } else {
                    RADIO
                }
            }
            Home if upper && pick == 0 => AID,
            Home => {
                if pick < 5 {
                    BED
                } else if pick < 7 {
                    SUSTENANCE
                } else {
                    RADIO
                }
            }
            Luggage | Parcel => {
                if pick < 4 {
                    ("Effects", "Unclaimed package")
                } else if pick < 6 {
                    REPAIR
                } else {
                    RADIO
                }
            }
            Laundry => {
                if pick < 5 {
                    ("Effects", "Uncollected washing")
                } else {
                    REPAIR
                }
            }
            Armoury | Security => {
                if pick < 4 {
                    AMMO
                } else if pick < 7 {
                    WATCH
                } else {
                    RADIO
                }
            }
            Billet => {
                if pick < 3 {
                    WATCH
                } else if pick < 6 {
                    BED
                } else {
                    AMMO
                }
            }
            Optics => {
                if pick < 6 {
                    ("Signal", "Lens calibration parts")
                } else {
                    ("Works", "Instrument spares")
                }
            }
            Signal => {
                if pick < 6 {
                    RADIO
                } else {
                    REPAIR
                }
            }
            Dispatch => {
                if pick < 4 {
                    ("Signal", "Dispatch equipment")
                } else if pick < 6 {
                    WATCH
                } else {
                    REPAIR
                }
            }
            Motors => {
                if pick < 5 {
                    ("Works", "Vehicle parts")
                } else if pick < 7 {
                    RADIO
                } else {
                    AMMO
                }
            }
            Works => {
                if pick < 6 {
                    REPAIR
                } else {
                    RADIO
                }
            }
            Timber => {
                if pick < 5 {
                    ("Works", "Saw line spares")
                } else {
                    ("Effects", "Crew belongings")
                }
            }
            Other => pool,
        }
    }

    // The high rack is a poor place to search for a flat cartridge.
    // Racks carry loose articles only. A two-deck pick uses a fresh draw.
    pub(super) fn rack(self, roll: u32) -> Pool {
        let n = roll % 10;
        match self {
            MedicalStore | Health => {
                if n < 7 {
                    ("Clinic", "Sterile supplies")
                } else {
                    ("Signal", "Medical electronics")
                }
            }
            Armoury | Security => {
                if n < 3 {
                    AMMO
                } else if n < 7 {
                    WATCH
                } else {
                    REPAIR
                }
            }
            Billet => {
                if n < 5 {
                    WATCH
                } else {
                    BED
                }
            }
            Luggage => {
                if n < 7 {
                    ("Effects", "Left luggage")
                } else {
                    SUSTENANCE
                }
            }
            Parcel => {
                if n < 4 {
                    ("Effects", "Parcel contents")
                } else if n < 7 {
                    RADIO
                } else {
                    REPAIR
                }
            }
            Produce | Grocer | Canteen => {
                if n < 7 {
                    ("Rations", "Wholesale provisions")
                } else {
                    ("Works", "Cold store spares")
                }
            }
            Optics | Signal => {
                if n < 7 {
                    ("Signal", "Instrument parts")
                } else {
                    REPAIR
                }
            }
            Archive | Office | Press => {
                if n < 6 {
                    ("Effects", "Records box")
                } else {
                    RADIO
                }
            }
            Timber => {
                if n < 7 {
                    ("Works", "Rigging supplies")
                } else {
                    ("Effects", "Crew belongings")
                }
            }
            Motors => {
                if n < 7 {
                    ("Works", "Vehicle spares")
                } else {
                    RADIO
                }
            }
            _ => match n {
                0 | 1 => ("Signal", "Rack electronics"),
                2 => ("Watch", "Rack supplies"),
                _ => ("Works", "Rack parts"),
            },
        }
    }
}
