//! Two different scales of construction. Feet, stilts and occupied
//! podiums are real cover. Everything above them belongs to the horizon.
use super::*;
use crate::vista_builder::DISTANT;

pub(super) struct Wing {
    pub x: f32,
    pub z: f32,
    pub w: f32,
    pub d: f32,
    pub h: f32,
    yaw: f32,
    skin: u8,
    key: usize,
}
pub(super) fn wings() -> impl Iterator<Item = Wing> {
    massing::WINGS.iter().enumerate().map(|(key, a)| {
        let [x, z, x1, z1, h, skin, bearing] = a.map(f32::from);
        Wing { x: (x + x1) * 0.5, z: (z + z1) * 0.5, w: x1 - x, d: z1 - z, h, yaw: -bearing.to_radians(), skin: skin as u8, key }
    })
}
impl Wing {
    // Release a colonnade from the longer face. It is continuous all the
    // way round the corner, so a visible opening never leads to a dead end.
    fn porch(&self) -> bool {
        self.w.min(self.d) > 13. && self.w.max(self.d) > 21. && self.skin != 125 && self.key % 3 != 0
    }
    fn front(&self) -> (Frame, f32, f32) {
        let east = self.d > self.w;
        let mut yaw = if east { EAST } else { 0. };
        let flip = if east && self.x.abs() < 95. { self.x > 0. } else { self.key % 2 == 0 };
        if flip {
            yaw += SOUTH
        }
        (Frame::new(self.x, 0., self.z, yaw+self.yaw, 1.), self.w.max(self.d), self.w.min(self.d))
    }
    pub(super) fn shelter(&self) -> Option<[f32; 5]> {
        let (frame, w, d) = self.front();
        let [x, _, z] = frame.pt(0., 0., d * 0.5 - 2.);
        self.porch().then_some([x, z, w, 4., self.yaw+if self.d > self.w { EAST } else { 0. }])
    }
    // The overhead survey shows the walkable colonnade separately from
    // the wall behind it. Return the footprint at the eaves, then at grade.
    pub(super) fn footprint(&self) -> [f32; 10] {
        let (f, w, d) = self.front();
        let inset = if self.porch() { 4. } else { 0. };
        let [x, _, z] = f.pt(0., 0., -inset * 0.5);
        let (width, depth) = if self.d > self.w { (d - inset, w) } else { (w, d - inset) };
        [self.x, self.z, self.w, self.d, x, z, width, depth, self.h, -self.yaw]
    }
    fn foot(&self, s: &mut MeshStream) {
        let (f, w, d) = self.front();
        let inset = if self.porch() { 4. } else { 0. };
        let (h, colour, mat) = match self.skin {
            120 => (4.65, [0.464, 0.462, 0.412], 113.),
            121 => (5.7, [0.326, 0.389, 0.403], 113.),
            122 => (6.35, [0.387, 0.423, 0.462], 113.),
            125 => (5.15, [0.327, 0.356, 0.35], 115.),
            _ => (5.23, CEMENT, 113.),
        };
        let lip = d * 0.5 - inset;
        f.box3(s, 0., -0.19, -inset * 0.5, w, h + 0.19, d - inset, colour, mat);
        if self.porch() {
            f.box3(s, 0., h - 0.85, d * 0.5 - 2., w, 0.87, 4.05, tint(colour, 0.88), 113.);
            let bays = (w / 6.).round() as i32;
            for i in 0..=bays {
                let u = (w - 1.9) * (i as f32 / bays as f32 - 0.5);
                f.box3(s, u, 0., d * 0.5 - 0.96, 1.12, h - 0.81, 1.58, colour, 113.);
                if !s.recording() {
                    f.box3(s, u, 0.12, d * 0.5 - 0.96, 1.16, 0.31, 1.62, STEEL, 3.);
                    if i % 2 == 1 {
                        batten(
                            s,
                            run(f, u - 2.45, h - 1.026, lip + 1.06, 0.),
                            1.82,
                            if self.skin == 121 { AMBER } else { TUBE },
                        );
                    }
                }
            }
        }
        if s.recording() {
            return;
        }
        f.box3(s, 0., h - 0.295, 0., w + 0.146, 0.3, d + 0.145, STEEL, 115.);
        f.box3(s, 0., h - 0.08, 0., w + 0.21, 0.226, d + 0.217, colour, 113.);
        f.box3(s, 0., 0.09, -inset * 0.5, w + 0.061, 0.475, d - inset + 0.056, STEEL, 113.);
        let door = run(f, if w > 19. { w * 0.161 } else { 0. }, 0., lip + 0.012, 0.);
        // Plant doors are shuttered and externally dogged. Only the
        // furnished addresses have a clear threshold and a lit way in.
        if self.skin == 125 || self.skin == 123 {
            grille(s, run(door, 0., 0.12, 0.06, 0.), 4.6, 3.96, 19);
            for x in [-2.42, 2.42] {
                door.box3(s, x, 0., 0.108, 0.23, 4.18, 0.24, tint(VERMILION, 0.67), 113.);
            }
            plate(s, run(door, 1.06, 1.42, 0.199, 0.), 40, 0.68, 0.33, false);
        } else {
            door.box3(s, 0., 0.05, 0.027, 3.88, 3.23, 0.097, INK, 3.);
            for x in [-0.84, 0.84] {
                door.box3(s, x, 0.094, 0.087, 1.63, 2.91, 0.087, if self.skin == 121 { TEAL } else { STEEL }, 115.);
                door.box3(s, x, 1.52, 0.132, 1.22, 0.37, 0.026, INK, 119.);
            }
            door.box3(s, 0., 1.21, 0.208, 3.77, 0.104, 0.112, INK, 3.);
            door.box3(s, 0., 3.21, 0.602, 4.34, 0.189, 1.206, STEEL, 115.);
            if self.key % 4 < 2 {
                batten(s, run(door, 0., 3.074, 0.828, 0.), 1.3, if self.key % 4 == 1 { STOP } else { AMBER });
            }
            if w > 13. {
                plate(s, run(door, -2.66, 1.49, 0.055, 0.), 37, 0.92, 0.449, false);
            }
        }
        let detail = run(f, -w * 0.5 + 3.13, 0., lip, 0.);
        if w > 15. {
            grille(s, run(detail, 0., 1.12, 0.081, 0.), 2.92, 1.13, 10);
            for i in 0..2 {
                duct(
                    s,
                    run(detail, 1.87 + 0.25 * i as f32, 0., 0.127, 0.),
                    h - 0.28,
                    0.079,
                    if i == 0 { STEEL } else { RIM },
                );
            }
            if self.skin == 125 {
                plate(s, run(detail, 0., 2.57, 0.099, 0.), 35, 1.05, 0.51, false)
            }
        }
        // Return walls on either side of the arcade have their own clear
        // length. On the front keep the shut door, sign and air intake clear.
        for dir in [-1., 1.] {
            let end = run(f, dir * w * 0.5, 0., -inset * 0.5, dir * EAST);
            let seed = self.key * 5 + if dir < 0. { 1 } else { 2 };
            street_life::service(s, end, d - inset - 0.9, h, self.skin, seed, false);
        }
        let entrance = if w > 19. { w * 0.161 } else { 0. };
        for (i,(l,r)) in [
            (-w * 0.5 + if w > 15. { 5.92 } else { 0.56 }, entrance - 3.461),
            (entrance + 2.843, w * 0.5 - 0.57),
        ].into_iter().enumerate() {
            let side = run(f, (l + r) * 0.5, 0., lip, 0.);
            street_life::service(s, side, r - l, h, self.skin, self.key * 5 + 3 + i, true);
        }
        let back = run(f, 0., 0., -d * 0.5, SOUTH);
        if w <= 18. {
            street_life::service(s, back, w - 1.19, h, self.skin, self.key * 5, false);
        } else {
            let n = (w / 6.3) as i32;
            for i in 0..n {
                let x = (i as f32 - (n - 1) as f32 * 0.5) * 6.17;
                if (self.key + i as usize * 7) % 4 == 1 {
                    street_life::service(s, run(back, x, 0., 0., 0.), 6.13, h, self.skin, self.key * 37 + i as usize, false);
                } else if i % 3 == 1 || self.skin == 125 {
                    grille(s, run(back, x, 0.71, 0.062, 0.), 3.71, 1.84, 9);
                } else {
                    back.box3(s, x, 1.62, 0.038, 4.13, 1.19, 0.07, INK, 0.);
                    back.box3(s, x, 1.73, 0.075, 3.96, 0.95, 0.025, STEEL, 119.);
                    for u in [-1., 0., 1.] {
                        back.box3(s, x + u, 1.67, 0.1, 0.055, 1.07, 0.09, INK, 0.)
                    }
                }
            }
        }
        let f = Frame::new(self.x, 0., self.z, self.yaw, DISTANT);
        crown(s, f, self.w, self.d, h, self.h, self.skin, self.key);
        elevations::wing(s, f, self.w, self.d, h, self.h, self.skin, self.key, false);
    }
}

// The horizon uses two vertical cells. No face may straddle their datum.
pub(super) fn rise(
    s: &mut MeshStream,
    f: Frame,
    x: f32,
    z: f32,
    w: f32,
    d: f32,
    y: f32,
    top: f32,
    colour: Dye,
    mat: f32,
) {
    for (bottom, cap) in [(y, top.min(48.)), (y.max(48.), top)] {
        if cap > bottom {
            f.box3(s, x, bottom, z, w, cap - bottom, d, colour, mat)
        }
    }
}

fn crown(s: &mut MeshStream, f: Frame, w: f32, d: f32, y: f32, h: f32, skin: u8, key: usize) {
    let paint = match skin {
        120 => [0.503, 0.516, 0.478],
        121 => [0.368, 0.427, 0.445],
        122 => [0.412, 0.443, 0.465],
        125 => [0.343, 0.394, 0.384],
        _ => CEMENT,
    };
    let col = tint(paint, 0.82 + (key % 7) as f32 * 0.047);
    let core = tint(col, 0.771);
    let mass = if d > w { f.local(0., 0., 0., EAST, DISTANT) } else { f };
    let (w, d) = (w.max(d), w.min(d));
    let lip = if skin == 120 { 0.62 } else { 0.33 };
    rise(s, mass, 0., 0., w - 0.43, d - 0.46, y, h, col, skin as f32);
    rise(s, mass, 0., 0., w + 0.29, d + 0.3, h - 0.52, h + 0.28, core, 123.);
    // A plant deck, a water tank and broad lift shafts which break the
    // silhouette. The turn is chosen in street space, not camera space.
    let flip = if key % 2 == 0 { 1. } else { -1. };
    if h > 17. {
        let shaft = (w * 0.197).clamp(2.95, 8.3);
        let x = flip * (w * 0.5 - shaft * 0.65);
        rise(s, mass, x, 0., shaft, d + 0.654, y, h + 1.96, core, 123.);
        rise(s, mass, x + 0.18, 0., shaft * 0.211, d + 0.763, y, h + 1.38, tint(core, 0.57), 124.);
        rise(s, mass, -0.138 * w, 0., w * 0.37, d * 0.52, h, h + 2.69, core, 124.);
        if h > 33. {
            rise(s, mass, -0.14 * w, 0., 0.233, 0.236, h + 2.6, h + 6.92, STEEL, 123.);
            rise(s, mass, -0.14 * w, 0., 0.359, 0.361, h + 6.91, h + 7.21, STOP, 127.);
        }
    }
    // A return edge on horizontal walkways and shadow slots beneath
    // every second balcony. Offices use attached vertical ribs instead.
    if skin == 120 || skin == 121 {
        let mut z = (y / 3.18).ceil() * 3.18 + 0.29;
        while z < h - 0.79 {
            rise(s, mass, 0., 0., w + 0.161, d + lip, z, z + 0.327, col, 123.);
            rise(s, mass, 0., 0., w + 0.028, d + lip * 0.88, z - 0.132, z, INK, 123.);
            z += if skin == 120 { 3.18 } else { 6.36 };
        }
    } else if skin == 122 || skin == 124 {
        let bays = (w / 5.8).ceil() as i32;
        for i in 0..=bays {
            let x = (i as f32 / bays as f32 - 0.5) * (w - 0.5);
            // The return pier used to pass right through the tower.
            // At the end of the run that sealed the entire glazed face.
            let web = if i % 3 == 0 { 0.89 } else { 0.405 };
            for side in [-1., 1.] {
                rise(s, mass, x, side * (d * 0.5 - 0.281), web, 0.593, y, h, col, 123.);
            }
        }
    }
    if skin == 125 {
        let mut z = -w * 0.5 + 1.89;
        while z < w * 0.5 {
            for side in [-1., 1.] {
                rise(s, mass, z, side * (d * 0.5 - 0.22), 0.67, 0.70, y, h + 0.24, core, 123.);
            }
            z += 6.21;
        }
    }
}

// Connect the two sides of the signal district well above the line.
// A row of visible access covers carries the telephone trunk beneath it.
fn gallery(s: &mut MeshStream) {
    let f = Frame::new(0., 0., -102., 0., DISTANT);
    for (y, h, d, col, m) in [
        (30.8, 0.64, 5.05, STEEL, 124.),
        (31.42, 0.71, 6.1, CEMENT, 123.),
        (32.13, 3.7, 5.7, [0.36, 0.415, 0.439], 126.),
        (35.82, 0.39, 6., CEMENT, 123.),
        (36.19, 0.27, 5.9, INK, 123.),
    ] {
        f.box3(s, 0., y, 0., 49., h, d, col, m);
    }
    for i in -6..=6 {
        let x = i as f32 * 3.79;
        f.box3(s, x, 31.27, 0., 0.36, 4.99, 6.134, STEEL, 124.);
        f.box3(s, x, 30.6, 0., 1.14, 0.287, 5.481, INK, 123.);
        if i % 3 == 0 {
            f.box3(s, x, 30.536, 0., 0.91, 0.129, 0.62, AMBER, 127.);
        }
    }
    for side in [-1., 1.] {
        f.box3(s, side * 19.84, 28.74, 0., 5.7, 3.32, 6.735, CEMENT, 123.);
        f.box3(s, side * 21., 19.4, 0., 3.6, 12., 7.16, STEEL, 124.);
        f.box3(s, side * 19.92, 28.42, 0., 5.59, 0.14, 6.653, VERMILION, 127.);
    }
}

fn occupied(s: &mut MeshStream, solved: &SolvedScene) {
    use crate::wfc_solver::local_to_world_xf;
    for b in &solved.buildings {
        let Some((idx, p)) = addresses::BOOK.iter().enumerate().find(|(_, p)| p.tenant.id == b.id) else { continue };
        let (x, z, w, d) = (b.world_bounds.cx, b.world_bounds.cz, b.bounds.w, b.bounds.d);
        let f = Frame::new(x, 0., z, b.xform.angle, 1.);
        let top = b.base_y + b.style.story_height * b.style.max_floors as f32;
        let sector = p.tenant.door_code().as_bytes()[0] - b'A';
        // Keep all the thickness outside. A landing can occupy the
        // inside corner and a clear pane can start in the very first bay.
        let pier = if sector == 2 && p.height > 80. {
            0.826
        } else if p.height > 30. {
            0.561
        } else {
            0.339
        };
        for u in [-1., 1.] {
            for v in [-1., 1.] {
                let (a, b) = (u * (w * 0.5 + 0.5 * pier - 0.092), v * (d * 0.5 + 0.5 * pier - 0.092));
                f.box3(s, a, -0.07, b, pier, top + 0.475, pier, CEMENT, 113.);
                if s.recording() {
                    continue;
                }
                f.box3(s, a, 0.146, b, pier + 0.063, 0.48, pier + 0.061, STEEL, 3.);
                f.box3(s, a, top - 0.401, b, pier + 0.133, 0.52, pier + 0.153, STEEL, 113.);
                if v < 0. && idx % 3 != 1 {
                    duct(s, run(f, a - u * (0.5 * pier + 0.216), 0., v * (d * 0.5 + 0.166), 0.), top, 0.105, STEEL);
                }
            }
        }
        if s.recording() {
            continue;
        }
        let skin = [120, 121, 122, 122, 120, 125][sector as usize];
        if p.height > top {
            let far = Frame::new(x, 0., z, b.xform.angle, DISTANT);
            crown(s, far, w, d, top + 0.11, p.height, skin, idx + 141);
            let civic = sector == 2 && p.height > 80.;
            elevations::wing(s, far, w, d, top + 0.11, p.height, skin, idx + 141, civic);
            if civic {
                elevations::civic(s, far, w, d, top, p.height, p.tenant.door_code() == "C03");
                // Deep fire stairs flank recesses of dark office ribbon.
                for side in [-1., 1.] {
                    let u = side * (w * 0.5 - 3.23);
                    rise(s, far, u, 0., 5.81, d + 1.01, top, p.height + 2., CEMENT, 123.);
                    rise(s, far, u, 0., 1.39, d + 1.229, top, p.height + 1.62, STEEL, 124.);
                    let v = side * (d * 0.5 - 2.37);
                    for end in [-1., 1.] {
                        let u = end * (w * 0.5 - 2.56);
                        // The two towers face opposite ways along the avenue.
                        // Carry 03 around the fire stair beneath the first belt.
                        let mark = (p.tenant.door_code() == "C03" && end > 0. && side > 0.)
                            || (p.tenant.door_code() == "C01" && end < 0. && side < 0.);
                        let lower = if mark {
                            let pier = far.local(u, 0., v, if side > 0. { 0. } else { SOUTH }, DISTANT);
                            let bottom = top + 0.61;
                            let head = bottom + 8.78;
                            rise(s, far, u, v, 7.26, 5.76, top, bottom, STEEL, 124.);
                            marked_pier(
                                s,
                                pier,
                                [0., bottom, 0.],
                                // Stand proud of the spine on the return too.
                                [7.26, head - bottom, 6.125],
                                true,
                                sector,
                                RUBINE,
                            );
                            head
                        } else {
                            top
                        };
                        rise(
                            s,
                            far,
                            u,
                            v,
                            7.26,
                            5.76,
                            lower,
                            p.height + 0.86,
                            tint(CEMENT, 1.095),
                            123.,
                        );
                        rise(
                            s,
                            far,
                            u + end * 0.47,
                            v,
                            0.548,
                            5.86,
                            lower,
                            p.height + 1.19,
                            INK,
                            124.,
                        );
                    }
                    f.box3(s, u, top - 0.48, 0., 5.88, 0.51, d + 1.06, STEEL, 113.);
                }
                for y in [21., 54., 87.] {
                    rise(s, far, 0., 0., w + 2.46, d + 1.397, y, y + 1.32, INK, 124.);
                    rise(s, far, 0., 0., w + 2.48, d + 1.41, y + 1.31, y + 1.56, STEEL, 123.);
                }
            }
        }
        f.box3(s, 0., top + 0.149, 0., w + 0.499, 0.429, d + 0.49, CEMENT, 113.);
        // An address has one marked public door. Other approaches retain
        // the game's sill, clear sightline and functioning shutters.
        if matches!(p.tenant.door_code(), "C01" | "C03") {
            continue;
        }
        let entrance = b
            .edges
            .iter()
            .filter(|e| e.has_door || e.module == "roller_shutter")
            .max_by_key(|e| (e.dir.name == b.street_dir.name, e.has_door));
        if let Some(e) = entrance {
            let [x, z] = local_to_world_xf(&b.xform, e.wx, e.wz);
            let yaw = (e.dir.dx as f32).atan2(e.dir.dz as f32) + b.xform.angle;
            let f = Frame::new(x, b.base_y, z, yaw, 1.);
            let h = (b.style.story_height - 0.37).min(3.282);
            let canopy = if p.height > 35. { 2.484 } else { 1.385 };
            f.box3(s, 0., h, canopy * 0.5, 4.28, 0.198, canopy, STEEL, 113.);
            f.box3(
                s,
                0.,
                h + 0.071,
                canopy,
                4.34,
                0.153,
                0.079,
                PRECINCTS[sector as usize],
                3.,
            );
            // The public plate rides the leading edge of the canopy.
            // Keep the whole shutter opening, and glass beside it, clear.
            let span = if sector == 3 || sector == 4 { 2.529 } else { 2.169 };
            tenant(s, run(f, 0., h + 0.238 - span * 0.25, canopy + 0.092, 0.), idx, span);
            if e.module != "roller_shutter" {
                batten(
                    s,
                    run(f, 0., h - 0.144, canopy * 0.71, 0.),
                    1.72,
                    [AMBER, TUBE, ICE, TUBE, AMBER, AMBER][sector as usize],
                );
            }
        }
    }
}

fn horizon(s: &mut MeshStream) {
    if s.recording() {
        return; // the exporter takes continuous solids from the same spans
    }
    for (a,b) in crate::cordon::edges(crate::cordon::HIGHCROSS) {
        let (f,w) = crate::cordon::span(a,b);
        f.box3(s, 0., -0.15, 0., w+0.12, 4.6, 0.7, CEMENT, 113.);
        f.box3(s, 0., 4.38, 0., w+0.17, 0.18, 0.86, STEEL, 3.);
        let count = (w/7.5).ceil() as i32;
        for i in 0..count {
            let at = (i as f32 / count as f32 - 0.5) * w;
            f.box3(s, at, -0.12, 0., 0.52, 4.62, 0.96, CEMENT, 113.);
            if i%4==1 {
                f.box3(s,at,1.25,0.493,0.38,1.89,0.06,ACID,3.);
            }
        }
    }
    for side in [-1., 1.] {
        for i in -11i32..=11 {
            let j = (i + 11) as usize;
            let h = [48., 72., 119., 25., 62., 38., 96., 32., 54.][j % 9];
            let skin = [121, 122, 120, 125, 123][j % 5];
            let z = i as f32 * 39.;
            let mut x = side * (316. + ((j * 13) % 31) as f32);
            while !crate::cordon::outside(crate::cordon::HIGHCROSS,x,z,22.) {
                x+=side*24.;
            }
            let f = Frame::new(x, 0., i as f32 * 39., 0., DISTANT);
            crown(s, f, 19., 33., -0.19, h, skin, j);
            if i.abs() < 10 {
                let f = Frame::new(i as f32 * 34., 0., side * (441. + ((j * 9) % 22) as f32), 0., DISTANT);
                crown(s, f, 26., 24., -0.19, h * 0.81, skin, j + 1);
            }
        }
    }
}

pub(super) fn build(s: &mut MeshStream, solved: &SolvedScene) {
    for wing in wings() {
        wing.foot(s)
    }
    occupied(s, solved);
    horizon(s);
    if !s.recording() {
        gallery(s)
    }
}
