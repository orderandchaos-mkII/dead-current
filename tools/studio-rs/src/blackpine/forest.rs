//! Cut slopes give way to glacial spurs. All concrete pads have a level
//! datum, including both ends of the rail cut. Heights also drive physics.
use super::*;

fn grade(x: f32, z: f32) -> f32 {
    let west = (-x - 256.).max(0.);
    let east = (x - 295.).max(0.);
    let north = (z.abs() - 396.).max(0.);
    let foot = west.max(east).max(north);
    if foot == 0. {
        return 0.;
    }
    let mut clearance = foot;
    let a = plan();
    for &(cx, cz, _, _) in &a.arrivals {
        clearance = clearance.min((x - cx).abs().max((z - cz).abs()) - 14.);
    }
    for &(cx, cz, _) in &a.exits {
        clearance = clearance.min((x - cx).hypot(z - cz) - 9.);
    }
    for t in tenants::BOOK {
        if t.x > -230. && t.x < 270. && t.z.abs() < 365. {
            continue;
        }
        clearance = clearance.min(
            ((x - t.x).abs() - 1.5 * t.bays[0] as f32)
                .max((z - t.z).abs() - 1.5 * t.bays[1] as f32)
                - 9.,
        );
    }
    // Two terraces cut into the glacial grade. Keep the rail and haul
    // roads flat, and blend the open sides back into the rock face.
    if x < -250. {
        clearance=clearance.min((z-44.).abs()-56.);
    } else if x > 290. {
        clearance=clearance.min((z+303.).abs()-48.);
    }
    // Through road and twin tracks leave the reservation in cuttings.
    if north > 0. {
        clearance = clearance
            .min((x - 17.).abs() - 13.)
            .min((x + if z < 0. { 39. } else { 33. }).abs() - 12.);
    }
    let rock = 9. + 3. * (x * 0.046 - z * 0.031).cos() + 2. * (z * 0.089 + x * 0.03).sin();
    (clearance.max(0.) * 0.28).min(rock)
}

pub fn foundation() -> TerrainField {
    let macro_grid: Vec<_> = (-256..=256)
        .flat_map(|j| (-256..=256).map(move |i| grade((i * 2) as f32, (j * 2) as f32)))
        .collect();
    let len = macro_grid.len();
    let [map_x0, map_z0, map_x1, map_z1] = plan().bounds;
    TerrainField {
        x0: -512.,
        z0: -512.,
        nx: 513,
        nz: 513,
        step: 2.,
        map_x0,
        map_z0,
        map_x1,
        map_z1,
        macro_grid,
        road_grid: vec![0.10; len],
        micro_grid: vec![0.; len],
        land_mask: vec![1.; len],
        min_elev: 0.,
        is_flat: false,
        seed: 199103,
        ..Default::default()
    }
}

pub fn ground(s: &mut MeshStream, t: &TerrainField) {
    let a = plan();
    let pt = |x, z| [x, t.height(x, z), z];
    let mut tile = |x: f32, z: f32, w: f32| {
        let [cx, cz] = [x + w * 0.5, z + w * 0.5];
        let paved = a
            .aprons
            .iter()
            .any(|&[l, n, r, b]| cx >= l && cx <= r && cz >= n && cz <= b);
        let (col, mat) = if paved {
            ([0.375, 0.394, 0.387], 116.)
        } else {
            ([0.226, 0.248, 0.181], 134.)
        };
        s.quad(
            pt(x, z),
            pt(x, z + w),
            pt(x + w, z + w),
            pt(x + w, z),
            col,
            mat,
            0.,
            None,
        );
    };
    for i in -60..60 {
        for j in -61..61 {
            let (x, z) = ((i * 8) as f32, (j * 8) as f32);
            if (-256.0..=280.).contains(&x) && (-392.0..=384.).contains(&z) {
                tile(x, z, 8.);
            } else {
                for u in [0., 4.] {
                    for v in [0., 4.] {
                        tile(x + u, z + v, 4.)
                    }
                }
            }
        }
    }
}

// Gneiss slabs, with the foliation pitched by a consistent fraction of
// each slab's width. Only the almost horizontal faces carry a cap of moss.
pub(super) fn rock(s: &mut MeshStream, f: Frame, k: &str, v: usize) {
    let shade = 0.864 + 0.063 * (v % 5) as f32;
    let colour = tint([0.303, 0.333, 0.315], shade);
    if k == "Fell" {
        // Uprooted windfall. Keep the walkable trunk low and the root ball tall.
        f.box3(s, -3.136, -0.614, 0., 1.371, 2.621, 1.626, RUST, BARK);
        if s.recording() {
            f.box3(s, 0.598, -0.327, 0., 6.221, 1.099, 0.819, RUST, BARK);
            return;
        }
        rod(
            s,
            f,
            [-3.45, 1.099, 0.],
            [3.816, 0.322, 0.],
            0.478,
            7,
            [0.248, 0.177, 0.119],
            BARK,
        );
        for i in 0..9 {
            let (sn, cs) = (i as f32 * 0.696).sin_cos();
            bar(
                s,
                f,
                [-3.087, 0.788, 0.],
                [-3.716, 0.887 + sn * 1.838, cs * 1.106],
                0.148,
                [0.248, 0.177, 0.119],
            );
        }
        for (x, z) in [(-1.822, -0.716), (-0.27, 0.782), (1.734, -0.612)] {
            rod(
                s,
                f,
                [x, 0.722 - x * 0.104, 0.],
                [x + 0.285, 1.195 - x * 0.104, z],
                0.122,
                5,
                RUST,
                BARK,
            );
        }
        return;
    }
    let (x, z, h) = match k {
        "Crag" => (3.087, 2.206, 2.838),
        "Ridge" => (2.041, 1.355, 1.973),
        _ => (1.329, 1.071, 1.608),
    };
    let h = h * (0.891 + 0.078 * (v % 6) as f32);
    if s.recording() {
        // Three overlapping world-space steps keep a moving actor close
        // to the irregular outline without hundreds of fine rotated slices.
        let u = x * 0.56;
        let [cx, y, cz] = f.pt(0., 0., 0.);
        let [ex, _, ez] = f.pt(1., 0., 0.);
        let (cs, sn) = (ex - cx, cz - ez);
        let c = Frame::new(cx, y, cz, 0., 1.);
        let w = 0.97 * x * cs.abs() + 1.36 * z * sn.abs();
        let d = 0.97 * x * sn.abs() + 1.36 * z * cs.abs();
        c.box3(s, 0., -1.15, 0., w, h + 1.121, d, colour, CAST);
        for sign in [-1., 1.] {
            c.box3(
                s,
                sign * u * cs,
                -1.15,
                -sign * u * sn,
                0.847 * w,
                h * 0.818 + 1.13,
                0.89 * d,
                colour,
                CAST,
            );
        }
        return;
    }
    let moss = tint([0.212, 0.267, 0.154], shade);
    let rim = [
        [0.983, 0.512],
        [0.915, -0.651],
        [0.39, -0.918],
        [-0.698, -0.957],
        [-0.991, -0.493],
        [-0.93, 0.695],
        [-0.176, 0.924],
        [0.581, 0.814],
    ];
    let top = f.pt(-0.124 * x, h, -0.075 * z);
    let point = |i: usize, j: usize| {
        let [u, t] = rim[i % 8];
        let q = ((v.wrapping_mul((i % 8) * 11 + 13) >> 8) % 23) as f32 / 23.;
        let (r, y, dx) = match j {
            0 => (1.058, -1.311, 0.),
            1 => (0.964, h * (0.309 + q * 0.265), 0.),
            2 => (0.893, h * (0.547 + q * 0.222), 0.05),
            _ => (0.647 + q * 0.154, h * (0.881 + 0.11 * t), -0.086),
        };
        f.pt((u * r + dx) * x, y, t * r * z)
    };
    for i in 0..8 {
        for j in 0..3 {
            let a = point(i, j);
            let b = point(i + 1, j);
            let c = point(i + 1, j + 1);
            let d = point(i, j + 1);
            let c1 = tint(
                colour,
                if j == 0 {
                    0.692
                } else if j == 1 {
                    1.115
                } else {
                    0.968
                },
            );
            s.tri(a, b, c, c1, 150., 1., None);
            s.tri(
                a,
                c,
                d,
                if j == 2 && (i + v) % 4 == 0 {
                    moss
                } else {
                    tint(c1, 0.935)
                },
                150.,
                1.,
                None,
            );
        }
        s.tri(
            point(i, 3),
            point(i + 1, 3),
            top,
            if (v + i / 3) % 3 == 0 { colour } else { moss },
            150.,
            1.,
            None,
        );
    }
}
