//! Long-distance call points, bus bays, information and pedestrian signs.
//! X, Z, facing in degrees, then either a precinct or arrow plate.
use super::*;
use Site::*;
#[derive(Clone, Copy)]
enum Site {
    Stop(u8),
    Call,
    News,
    Address,
    Way,
}
const SPOTS: &[(Site, f32, f32, f32, u8)] = &[
    // waiting at the Route 06 bays. The side door of the buses faces the shelter
    (Stop(4), -14.65, 56., 90., 3),
    (Call, -14.94, 49.21, 90., 3),
    (Stop(1), 14.32, -289.44, -90., 1),
    (Call, 16.77, -295., -90., 1),
    (Stop(2), -131., -147.9, 180., 2),
    (Stop(0), -225., -372.9, 180., 0),
    (Stop(3), -53., 53.27, 0., 3),
    (Call, -65., 53., 0., 3),
    (Call, 19.48, -12.5, -90., 3),
    (Call, -23.65, 128., 90., 4),
    (Call, -166., -278., 0., 0),
    (Call, 198., -290.4, 180., 1),
    (Call, -174., 98., 0., 4),
    (Call, 177.16, 276.57, 13.39, 5),
    // approach maps and low flanking plinths at the two civic entries
    (Address, 16.56, -108.13, -90., 2),
    (Address, -16.22, -98.51, 90., 2),
    (Address, 14.9, -281.8, -90., 1),
    (Address, -157.23, -278.81, 0., 0),
    (Address, 132., 202.86, -90., 5),
    (Address, -122.48, 98.94, 0., 4),
    (Address, -15.51, 9.01, 90., 3),
    (Address, -16.19, 96., 90., 4),
    (Address, 128., -21.8, 180., 3),
    (Address, 157.44, 61.51, 0., 3),
    (News, -17.7, -37.5, 90., 3),
    (News, 18.96, 38.61, -90., 3),
    (News, -85.88, -316.85, 83.09, 1),
    (News, 189.55, 160.83, -73.91, 4),
    (News, -209.63, 111.93, 1.55, 4),
    (News, -44.05, 53.25, 10.3, 3),
    (News, -47.25, -279.74, 0., 1),
    (News, -65.66, 110.49, 0., 4),
    // Orange subway ramps and cream direction signs above the planting.
    (Way, 142., -26.51, 180., 10),
    (Way, 142., 62.81, 0., 10),
    (Way, -16.75, 33.54, 0., 12),
    (Way, -34.91, 63.8, 10.3, 6),
    (Way, -16.75, -70.23, 180., 6),
    (Way, 16.8, 96., 0., 14),
    (Way, -113.83, 102.16, 180., 121),
    (Way, 32.21, -266.86, 0., 122),
    (Way, -11.12, -232.12, 0., 123),
    (Way, -14., 199., 0., 6),
    (Way, 171.98, 242., 180., 9),
    (Way, -111.13, 11.87, 0., 13),
    (Way, -196.55, 51.65, 12.72, 124),
    (Way, 183.67, -299., 0., 125),
    (Way, -199.5, -255.02, 0., 126),
    (Way, -14.03, 211., 0., 15),
    (Way, -15.32, 356.8, 180., 127),
];
pub(crate) fn collection_points(mut place: impl FnMut(Frame, &str)) {
    for &(site, x, z, yaw, _) in SPOTS {
        let id = match site {
            Stop(_) => "stop",
            Call => "phone-booth",
            News => "news",
            _ => continue,
        };
        place(Frame::new(x, 0., z, yaw.to_radians(), 1.), id);
    }
}
#[cfg(test)]
pub(super) fn stops() -> impl Iterator<Item = (f32, f32, f32)> {
    SPOTS.iter().filter_map(|&(site, x, z, angle, _)| matches!(site, Stop(_)).then_some((x, z, angle.to_radians())))
}
pub(super) fn build(s: &mut MeshStream) {
    for (i, &(kind, x, z, yaw, id)) in SPOTS.iter().enumerate() {
        let f = Frame::new(x, 0.081, z, yaw.to_radians(), 1.);
        match kind {
            Stop(n) => public::stop(s, f, id, n),
            Call => transit::phone(s, f, true, i),
            Address => public::address(s, f, id),
            News => public::kiosk(s, f, id),
            Way => public::route(s, f, id),
        }
    }
}
pub(super) fn shelter() -> impl Iterator<Item = [f32; 5]> {
    SPOTS.iter().filter_map(|&(k, x, z, a, _)| {
        let (w, d) = match k {
            Stop(_) => (8.25, 2.87),
            Call => (1.33, 1.41),
            News => (4.22, 2.55),
            _ => return None,
        };
        Some([x, z, w, d, a.to_radians()])
    })
}
