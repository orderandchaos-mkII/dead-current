//! Machinery from the original studies in art/districts/after-dark.
//! Frames are local to an equipment face (+Z toward the viewer).
use crate::catalogue::tint;
use crate::mesh_builder::{Frame, MeshStream};
use std::f32::consts::TAU;

type Colour = [f32; 3];

// A turned face with a raised rim. Used for instruments, rollers and reels.
pub fn disc(s: &mut MeshStream, f: Frame, r: f32, depth: f32, col: Colour, mat: f32, n: usize) {
    let point = |k: usize, z| {
        let a = k as f32 * TAU / n as f32;
        f.pt(r * a.cos(), r * a.sin(), z)
    };
    for k in 0..n {
        s.tri(
            f.pt(0., 0., depth),
            point(k, depth),
            point(k + 1, depth),
            col,
            mat,
            1.,
            None,
        );
        s.quad(
            point(k, 0.),
            point(k + 1, 0.),
            point(k + 1, depth),
            point(k, depth),
            tint(col, 0.67),
            3.,
            1.,
            None,
        );
    }
}

// Narrow solid rectangular stock in the face plane. Use the same cross
// section for diagonal ironwork and pipes as for the straight runs.
pub fn bar(s: &mut MeshStream, f: Frame, a: [f32; 2], b: [f32; 2], w: f32, d: f32, col: Colour) {
    let dx = b[0] - a[0];
    let dy = b[1] - a[1];
    let k = w * 0.5 / dx.hypot(dy).max(0.001);
    let pt = |p: [f32; 2], side: f32, z: f32| f.pt(p[0] - side * dy * k, p[1] + side * dx * k, z * d);
    let corners = |z| [pt(a, -1., z), pt(b, -1., z), pt(b, 1., z), pt(a, 1., z)];
    let back = corners(-0.5);
    let face = corners(0.5);
    for i in 0..4 {
        let j = (i + 1) % 4;
        s.quad(back[i], back[j], face[j], face[i], col, 3., 1., None);
    }
    s.quad(face[0], face[1], face[2], face[3], col, 3., 1., None);
    s.quad(back[3], back[2], back[1], back[0], col, 3., 1., None);
}

/// Sweep circular stock through the actual corners of a service run.
/// A shared, mitred ring closes each elbow, including runs between two
/// differently oriented local frames. The ends terminate inside housings.
pub fn duct(s: &mut MeshStream, points: &[[f32; 3]], r: f32, col: Colour) {
    use glam::Vec3;
    let mut run = Vec::with_capacity(points.len());
    for &p in points {
        let v = Vec3::from_array(p);
        if run.last().is_none_or(|last: &Vec3| last.distance_squared(v) > 0.00001) {
            run.push(v);
        }
    }
    if run.len() < 2 {
        return;
    }
    let dir = (run[1] - run[0]).normalize();
    let mut cross = dir.any_orthonormal_vector();
    let mut before = dir;
    let mut prev = [[0.; 3]; 10];
    for (j, &pos) in run.iter().enumerate() {
        let after = run.get(j + 1).map_or(before, |p| (*p - pos).normalize());
        let normal = (before + after).normalize_or_zero();
        let across = before.cross(cross).normalize();
        let ring: [_; 10] = std::array::from_fn(|i| {
            let (a, b) = (TAU * i as f32 / 10.).sin_cos();
            let v = (cross * b + across * a) * r;
            (pos + v - before * (v.dot(normal) / normal.dot(before).max(0.46))).to_array()
        });
        if j > 0 {
            for i in 0..10 {
                let k = (i + 1) % 10;
                s.quad(prev[i], prev[k], ring[k], ring[i], col, 3., 1., None);
            }
        }
        prev = ring;
        if before.dot(after) < 0.99999 {
            let c = cross - 2. * normal * cross.dot(normal);
            cross = (c - after * c.dot(after)).normalize_or_zero();
            if cross.length_squared() < 0.5 {
                cross = after.any_orthonormal_vector();
            }
        }
        before = after;
    }
}

#[path = "landmarks/controls.rs"]
pub mod controls;
#[path = "landmarks/freight.rs"]
pub mod freight;
#[path = "landmarks/quay.rs"]
pub mod quay;
#[path = "landmarks/transit.rs"]
pub mod transit;
