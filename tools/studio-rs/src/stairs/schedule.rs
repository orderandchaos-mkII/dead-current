//! Dimensions from design/maps/circulation. Offsets use building axes, before
//! the street rotation. Quarter turns run clockwise from plan north.
use super::{Form, Use};

pub(super) fn at(address: &str) -> Option<(Form, Use, f32, f32, f32, i32)> {
    use Form::*;
    use Use::*;
    // Form, use, clear width, local east, local south, quarter turns.
    Some(match address {
        "H-A01" => (Angle, Public, 1.60, 4.70, 0.00, 0), // Tenants' Union
        "H-A03" => (Well, Common, 1.50, 4.00, 1.00, 3), // Night nurse's maisonette
        "H-A04" => (Angle, Home, 1.12, -2.00, 3.00, 0), // Breakfast room
        "H-A06" => (Return, Common, 1.50, 1.40, -4.70, 0), // Block 17 porter
        "H-A09" => (Return, Public, 1.50, -1.00, 3.65, 1), // Estate dispensary
        "H-A10" => (Single, Home, 1.10, -2.90, 0.70, 0), // Boilerman's cottage
        "H-A11" => (Angle, Home, 1.15, 1.20, 4.50, 3), // Braided rug flat
        "H-A12" => (Line, Public, 1.55, 2.85, 0.00, 2), // Newspaper library
        "H-A13" => (Return, Common, 1.60, -0.80, -5.15, 3), // Block 22 refuge
        "H-A15" => (Angle, Common, 1.35, 3.20, 2.70, 2), // Overnight laundry
        "H-A16" => (Return, Staff, 1.30, 3.90, 0.00, 1), // Collection counter
        "H-A17" => (Angle, Staff, 1.30, 1.50, 4.00, 3), // Video rental and TV repair
        "H-B01" => (Return, Health, 1.80, -5.55, -5.05, 0), // Outpatients
        "H-B02" => (Well, Public, 1.70, 4.45, 0.00, 1), // Benefit office
        "H-B03" => (Return, Common, 1.60, 1.00, 5.50, 2), // Visiting families
        "H-B05" => (Angle, Staff, 1.45, 3.80, -1.00, 0), // Pathology
        "H-B08" => (Wrap, Work, 1.50, 5.00, 0.00, 2), // Ambulance control
        "H-B10" => (Well, Common, 1.55, 3.05, 0.00, 1), // Residents' hall
        "H-B12" => (Return, Health, 1.70, 3.00, 0.20, 1), // Animal bite unit
        "H-B13" => (Wrap, Work, 1.50, 3.60, 5.50, 2), // Medical stores
        "H-B15" => (Well, Public, 1.70, 0.00, 3.45, 2), // Technical library
        "H-B17" => (Angle, Common, 1.50, 4.00, 1.00, 3), // Night porter grill
        "H-B18" => (Return, Common, 1.40, -4.25, -0.50, 3), // Ambulance flats
        "H-C01" => (Return, Work, 1.60, 1.00, 5.00, 2), // Control Room
        "H-C03" => (Branch, Public, 1.80, -0.55, -7.60, 0), // Public Records
        "H-C07" => (Angle, Public, 1.60, 0.00, 4.00, 0), // Land registry
        "H-C10" => (Wrap, Work, 1.50, -2.40, 6.30, 2), // Vault intake
        "H-C13" => (Line, Work, 1.45, 4.00, 0.00, 2), // Enamel sign works
        "H-D01" => (Wrap, Work, 1.65, 2.55, -6.40, 0), // Parcel Exchange
        "H-D02" => (Angle, Public, 1.55, -5.65, 0.50, 2), // Poste restante
        "H-D06" => (Return, Common, 1.70, 7.25, -1.25, 1), // Railway hotel
        "H-D10" => (Line, Common, 1.65, -4.50, 0.00, 2), // Commuter restaurant
        "H-D14" => (Return, Staff, 1.40, 1.50, 4.55, 2), // Unclaimed luggage
        "H-E01" => (Line, Work, 1.55, 6.50, 1.00, 0), // Market Hall
        "H-E05" => (Angle, Staff, 1.30, 1.70, 4.50, 3), // Pinball club
        "H-E10" => (Line, Staff, 1.40, 5.40, 0.00, 0), // Music cafe
        "H-E11" => (Well, Common, 1.60, 0.60, -6.10, 0), // Coach hotel
        "H-E12" => (Return, Common, 1.50, 2.90, 3.80, 2), // South arcade flats
        "H-E13" => (Return, Staff, 1.25, -6.30, 0.00, 3), // Photo lab
        "H-E15" => (Angle, Home, 1.15, -1.00, 4.20, 0), // Grocer's rooms
        "H-E17" => (Single, Home, 1.15, 2.40, 1.20, 0), // Yard cafe
        "H-E18" => (Return, Common, 1.60, 4.60, 1.00, 1), // Terminus boarding house
        "H-F01" => (Line, Work, 1.60, 9.75, 9.25, 1), // District Heat
        "H-F02" => (Angle, Staff, 1.40, -4.70, -1.00, 1), // Heating accounts
        "H-F05" => (Wrap, Work, 1.55, 5.50, 1.00, 1), // Valve store
        "H-F08" => (Wrap, Work, 1.40, 3.90, 2.50, 0), // Motor rewind
        "H-F12" => (Well, Common, 1.65, 5.85, 4.80, 2), // Union housing
        "H-F14" => (Return, Common, 1.60, -6.95, 1.55, 3), // South end hotel
        "H-F16" => (Angle, Common, 1.40, 10.25, 1.70, 0), // Warden's flat
        "H-F17" => (Line, Common, 1.35, 9.15, 0.40, 0), // South facing bedsit
        "P-A01" => (Angle, Staff, 1.40, 3.80, 1.00, 0), // Dispatch Scales
        "P-A05" => (Angle, Common, 1.35, -4.40, 1.00, 2), // Foreman’s kitchen
        "P-A09" => (Line, Home, 1.10, 3.20, 2.00, 0), // Forester’s cottage
        "P-B01" => (Wrap, Work, 1.60, 5.00, 0.00, 0), // Furnace Control
        "P-B05" => (Return, Health, 1.80, 2.85, 0.00, 1), // Burns centre
        "P-B12" => (Return, Plant, 1.25, 5.70, 0.50, 1), // Ropeway control
        "P-C01" => (Wrap, Work, 1.35, 4.50, 2.00, 0), // Kerr's Toolroom
        "P-C09" => (Angle, Home, 1.15, -4.00, 0.60, 1), // Tow driver’s house
        "P-D01" => (Line, Work, 1.50, 2.00, -5.60, 1), // Traffic Office
        "P-E01" => (Line, Work, 1.65, 5.30, 0.00, 0), // Armour Inspection
        "P-F01" => (Wrap, Work, 1.45, 6.00, 0.00, 2), // Sight Assembly
        "P-G01" => (Branch, Public, 1.80, 4.00, 5.70, 2), // Works canteen
        "P-G02" => (Angle, Home, 1.15, 0.75, 5.15, 3), // Boilerman’s flat
        "P-G04" => (Return, Common, 1.55, -5.15, -0.35, 3), // Lodgers’ kitchen
        "P-G09" => (Return, Plant, 1.25, 0.50, 4.00, 2), // Outfall watch
        "P-H01" => (Return, Common, 1.80, 3.35, 4.35, 2), // Barracks One
        "P-H02" => (Line, Common, 1.75, -1.60, -8.45, 1), // Barracks two
        "P-H07" => (Well, Work, 1.55, 0.00, -5.00, 0), // Radio command
        _ => return None,
    })
}
