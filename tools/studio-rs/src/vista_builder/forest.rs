//! The wood behind the wall is a stand of trees with a common wind direction.
//! Vary the crowns within a stand. A few open gaps reveal the second ridge.
use super::*;

// The broadest canopy can reach just under half a tree height from
// the trunk. Keep it entirely on the far side of the perimeter wall.
pub(super) fn plant(s: &mut MeshStream, e: &Edge, u: f32, d: f32, h: f32, seed: u32) {
    tree(s, e.land(u, d.max(h * 0.5 + 0.4)), h, seed);
}

fn tree(s: &mut MeshStream, f: Frame, h: f32, seed: u32) {
    let pine = seed % 4 != 0;
    let lean = (0.025 + (seed >> 5 & 7) as f32 * 0.013) * h;
    let col = if pine {
        [0.078, 0.165, 0.18]
    } else {
        [0.16, 0.235, 0.166]
    };
    let col = tint(col, 0.68 + (seed >> 9 & 15) as f32 * 0.038);
    let trunk = h * 0.016;
    bar(
        s,
        f,
        [0., -1.6],
        [lean * 0.67, h * 0.76],
        trunk * 1.8,
        trunk * 1.8,
        tint(WOOD, 0.54),
    );
    let tiers = if pine { 5 } else { 4 };
    let slender = 0.75 + (seed >> 21 & 15) as f32 * 0.031;
    for j in 0..tiers {
        let hash = hash_u(seed.wrapping_add(j * 61) as i32);
        let (r, y, rise, x, z) = if pine {
            let t = j as f32 / 5.;
            (
                (0.25 - 0.186 * t) * slender,
                0.22 + 0.74 * t,
                0.32 - 0.144 * t,
                0.,
                0.,
            )
        } else {
            (
                0.25,
                [0.43, 0.46, 0.54, 0.59][j as usize],
                0.372,
                [-0.17, 0.17, 0., 0.04][j as usize],
                [-0.12, -0.09, 0.17, -0.17][j as usize] * h,
            )
        };
        let root = f.local(h * x + lean * y, y * h, z, (hash & 31) as f32 * 0.1, DISTANT);
        let tip = root.pt(lean * rise, rise * h, 0.);
        let base = root.pt(0., -h * 0.046, 0.);
        let limb = |i: u32| {
            let j = hash_u(hash.wrapping_add(i * 73) as i32);
            let a = i as f32 * TAU / 10.;
            let branch = if pine && i % 2 == 0 { 1.23 } else { 0.86 };
            let radius = r * h * (0.64 + (j % 32) as f32 * 0.019) * branch;
            root.pt(
                radius * a.cos(),
                h * (0.064 - (j >> 8 & 15) as f32 * 0.006) - radius * 0.31,
                radius * a.sin(),
            )
        };
        for i in 0..10 {
            let (p, q) = (limb(i), limb((i + 1) % 10));
            let colour = tint(col, 0.93 + (i % 3) as f32 * 0.09 + y * 0.18);
            s.tri(p, tip, q, colour, 13., DISTANT, None);
            s.tri(p, q, base, tint(col, 0.67), 13., DISTANT, None);
        }
    }
}

pub(super) fn stand(s: &mut MeshStream, e: &Edge, a: f32, b: f32, seed: u32) {
    let count = ((b - a) / 4.3).round() as i32;
    for j in 0..count {
        let h = hash_u((seed ^ j as u32 * 139) as i32);
        let u = a + (j as f32 + 0.35 + (h % 8) as f32 * 0.06) * (b - a) / count as f32;
        let d = 5.4 + (h >> 5 & 15) as f32 * 0.53;
        plant(s, e, u, d, 6.8 + (h >> 12 & 15) as f32 * 0.68, h);
        if j % 2 == 1 {
            plant(
                s,
                e,
                u + 1.5,
                d + 11.,
                14. + (h >> 16 & 15) as f32 * 0.77,
                h.rotate_left(7),
            );
        } else {
            plant(s, e, u - 1.1, 3., 5.3 + (h % 4) as f32, h.rotate_left(12));
        }
    }
}

// Use actual folded terrain under the far forest, so the tops follow an
// uneven slope and the ground is still present between trees.
pub(super) fn ridge(s: &mut MeshStream, e: &Edge, a: f32, b: f32, seed: u32) {
    let n = ((b - a) / 6.).ceil() as i32;
    let high = |u: f32| 10. + 6. * (u * 0.053).sin() + 3.2 * (u * 0.094).cos();
    for j in 0..n {
        let at = |i: i32| a + i as f32 * (b - a) / n as f32;
        let (u, v) = (at(j), at(j + 1));
        let hash = hash_u((seed ^ j as u32 * 313) as i32);
        let dir = |x| e.at(x, 52., high(x)).pt(0., 0., 0.);
        let base = |x| e.at(x, 23., -3.).pt(0., 0., 0.);
        s.quad(
            base(u),
            base(v),
            dir(v),
            dir(u),
            [0.095, 0.154, 0.18],
            13.,
            DISTANT,
            None,
        );
        let x = (u + v) * 0.5;
        let h = 12. + (hash % 16) as f32 * 0.99;
        tree(s, e.at(x, 51., high(x) - 1.), h, hash);
    }
}
