//! Sleeping blocks measured from the north-west corner of the upper floor.
//! Keep the quarters together. Beds face a shared aisle with a gap to the
//! stair and service rooms, and the duty desk has a clear view along it.
type Furniture = (&'static str, f32, f32, i8);

// Centre of first double bunk, stride between bunks, yaw in quarter turns,
// number of frames. Paired rows face each other, ladders to the aisle.
type Row = (f32, f32, f32, f32, i8, usize);
pub(super) fn rows(address: &str) -> &'static [Row] {
    match address {
        // Keep 1.57 m from the wall axes to the headboards. The
        // long western bay breaks at the partition door.
        "H01" => &[
            (2.82, 2.29, 0., 2.58, 0, 4),
            (9.18, 2.29, 0., 2.58, 2, 4),
            (2.82, 15.74, 0., 2.58, 0, 4),
            (9.18, 15.74, 0., 2.58, 2, 4),
        ],
        // Two sections behind the laundry. A transverse aisle meets the
        // spine between the sections. Both doors lead into free space.
        "H02" => &[
            (3.38, 12.36, 2.52, 0., -1, 3),
            (3.38, 19.67, 2.52, 0., 1, 3),
            (12.64, 12.36, 2.52, 0., -1, 3),
            (12.64, 19.67, 2.52, 0., 1, 3),
        ],
        // The lodgers keep their washroom, table and listening corner.
        "G04" => &[
            (11.68, 2.65, 0., 2.63, 0, 3),
            (18.57, 2.65, 0., 2.63, 2, 3),
            (11.68, 13.21, 0., 2.63, 0, 2),
            (18.57, 13.21, 0., 2.63, 2, 2),
        ],
        _ => &[],
    }
}

// These use the ordinary fitted-room assets, including working surfaces,
// reach points, stock rolls and stair clearance. A linen bed is reserved
// for the duty officer or caretaker, separate from the main bunk room.
pub(crate) fn furniture(address: &str, level: u32) -> Option<&'static [Furniture]> {
    if level != 1 {
        return None;
    }
    Some(match address {
        "P-H01" => &[
            ("linen-bed", 14., 3.32, 1),
            ("clock-radio", 14., 5., 0),
            ("wardrobe", 11.8, 3.42, 1),
            ("shortwave", 13.95, 7.90, 2),
            ("swivel", 13.9, 6.66, 2),
            ("locker-bank", 19.95, 5.83, -1),
            ("locker-bank", 19.95, 7.68, -1),
            ("sideboard", 17.03, 7.95, 2),
            ("bunk-pair", 14.39, 11.12, 0),
            ("bunk-pair", 14.39, 15.61, 2),
            ("screen", 16.46, 11.14, 1),
            ("aid-trolley", 16.65, 15.52, 2),
            ("washstand", 20.04, 12.64, -1),
            ("locker-bank", 19.94, 15.32, -1),
            ("locker-bank", 19.94, 17.18, -1),
            ("changing-bench", 17.72, 18.4, 1),
            ("locker-bank", 19.94, 20.24, -1),
            ("locker-bank", 19.94, 22.10, -1),
            ("locker-bank", 19.94, 23.96, -1),
            ("locker-bank", 19.94, 25.82, -1),
            ("changing-bench", 16.45, 24.25, 1),
            ("sideboard", 15.6, 29.15, 2),
            ("locker-bank", 2.56, 29., 2),
            ("locker-bank", 4.48, 29., 2),
            ("locker-bank", 7.44, 29., 2),
            ("locker-bank", 9.36, 29., 2),
            ("changing-bench", 3.52, 26.41, 0),
            ("changing-bench", 8.4, 26.41, 0),
        ],
        "P-H02" => &[
            ("linen-bed", 3.69, 2.09, 0),
            ("clock-radio", 5.32, 2.09, 0),
            ("screen", 6.25, 2.09, 1),
            ("bunk-pair", 9., 2.06, 0),
            ("bunk-pair", 12., 2.06, 0),
            ("wardrobe", 1.01, 3.92, 1),
            ("sideboard", 4.38, 8., 2),
            ("shortwave", 9.47, 7.95, 2),
            ("swivel", 9.44, 6.73, 2),
            ("aid-trolley", 13.65, 7.97, 2),
            ("locker-bank", 20.02, 5.55, -1),
            ("locker-bank", 20.02, 7.41, -1),
            ("valet", 19.78, 15.4, -1),
            ("washstand", 1.01, 17.33, 1),
            ("locker-bank", 3.39, 26.05, 2),
            ("locker-bank", 5.26, 26.05, 2),
            ("locker-bank", 7.13, 26.05, 2),
            ("locker-bank", 9., 26.05, 2),
            ("locker-bank", 12.12, 26.05, 2),
            ("locker-bank", 13.99, 26.05, 2),
            ("locker-bank", 15.86, 26.05, 2),
            ("locker-bank", 17.73, 26.05, 2),
            ("changing-bench", 4.44, 23.63, 0),
            ("changing-bench", 7.31, 23.63, 0),
            ("changing-bench", 13.15, 23.63, 0),
            ("changing-bench", 16.16, 23.63, 0),
        ],
        "P-G04" => &[
            ("linen-bed", 2.65, 6., 0),
            ("clock-radio", 4.36, 6., 0),
            ("wardrobe", 1.07, 8.21, 1),
            ("sideboard", 1.04, 11.93, 1),
            ("shortwave", 7.79, 5.86, -1),
            ("swivel", 6.51, 5.84, 1),
            ("washstand", 1.04, 14., 1),
            ("bunk-pair", 2.42, 18.61, 2),
            ("bunk-pair", 5.83, 18.61, 2),
            ("aid-trolley", 7.94, 14.37, -1),
            ("changing-bench", 13.45, 19.79, 2),
            ("locker-bank", 16.9, 19.84, 2),
            ("locker-bank", 18.88, 19.84, 2),
        ],
        _ => return None,
    })
}
