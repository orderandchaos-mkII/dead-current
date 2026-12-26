//! Short suspended ducts tie the tank pads back to a consumer. In the
//! scrap yard they double as a skyline seen from the north cutting.
use super::*;

fn gantry(s: &mut MeshStream, points: &[Point], height: f32, r: f32, c: Colour) {
    let y = height;
    for segment in points.windows(2) {
        let [[x, z], [u, v]] = [segment[0], segment[1]];
        let yaw = (u - x).atan2(v - z);
        let g = at((x + u) * 0.5, (z + v) * 0.5, yaw);
        let d = (x - u).hypot(z - v);
        let w = r * 4.041;
        for (dx, hue, rr) in [(-r, c, r), (r * 0.88, IRON, r * 0.693)] {
            pipe(s, g, [dx, y, -d * 0.5], [dx, y, d * 0.5], rr, hue);
        }
        for side in [-1., 1.] {
            let x = w * 0.49 * side;
            g.box3(s, x, y - r - 0.348, 0., 0.194, 0.191, d, BLUED, STEEL);
            g.box3(s, x, y - r - 1.476, 0., 0.157, 0.197, d, IRON, STEEL);
        }
        let n = (d / 3.74).ceil().max(1.) as i32;
        let u = d / n as f32;
        for j in 0..n {
            let z = u * (j as f32 - n as f32 * 0.5);
            if j % 2 == 0 {
                g.box3(s, 0., y - r - 0.317, z, w, 0.351, 0.224, BLUED, STEEL);
                pipe(
                    s,
                    g,
                    [-r, y, z - 0.201],
                    [-r, y, z + 0.196],
                    r + 0.118,
                    if j % 6 == 0 { HAZARD } else { CEMENT },
                );
            }
            for sign in [-1., 1.] {
                let x = sign * w * 0.49;
                let a = y - r - 0.31;
                let b = a - 1.073;
                let (a, b) = if j % 2 == 0 { (a, b) } else { (b, a) };
                bar(s, g, [x, a, z], [x, b, z + u], 0.094, IRON);
            }
        }
    }
    for pair in points.windows(3) {
        let [x, z] = pair[1];
        let f = at(x, z, 0.);
        f.box3(
            s,
            0.,
            y - r - 1.411,
            0.,
            r * 4.361,
            r * 2.17 + 1.362,
            r * 4.361,
            BLUED,
            FLUTE,
        );
        f.box3(
            s,
            0.,
            y + r - 0.21,
            0.,
            r * 4.647,
            0.412,
            r * 4.647,
            IRON,
            STEEL,
        );
    }
}

pub(super) fn connect(s: &mut MeshStream) {
    if s.recording() {
        return;
    }
    // Quench feed, dust cyclones, gas holders, nitrogen and optical furnaces.
    for (line, y, r, c) in [
        (
            &[[242., -175.], [239., -153.], [239., -114.], [204., -102.]][..],
            12.088,
            0.784,
            RUST,
        ),
        (
            &[
                [239., -153.],
                [274., -146.],
                [264., -129.],
                [264., -114.],
                [264., -99.],
            ],
            14.56,
            0.953,
            BLUE,
        ),
        (&[[264., -114.], [239., -114.]], 10.387, 0.667, CEMENT),
        (
            &[[66., -68.], [66., -77.], [66., -95.], [85., -93.]],
            12.2,
            0.605,
            IRON,
        ),
        (&[[64., -140.], [66., -95.]], 8.374, 0.671, OXIDE),
        (
            &[[62.64, -254.32], [74.13, -254.09], [74.13, -209.]],
            12.369,
            0.874,
            IRON,
        ),
        (
            &[
                [122.6, -306.1],
                [133.8, -305.8],
                [133.5, -294.8],
                [155., -294.7],
            ],
            13.521,
            0.911,
            COACH,
        ),
        (
            &[[133.5, -294.8], [111.85, -294.81], [111.69, -283.86]],
            11.154,
            0.707,
            CEMENT,
        ),
        (
            &[
                [-196.66, -78.55],
                [-183., -74.],
                [-177., -65.],
                [-132.4, -65.],
            ],
            10.421,
            0.712,
            BLUE,
        ),
        (
            &[
                [181.03, 292.5],
                [211.02, 292.79],
                [210.84, 282.96],
                [192., 273.52],
            ],
            13.642,
            0.666,
            COACH,
        ),
    ] {
        gantry(s, line, y, r, c)
    }
    let cooler = at(192., 272., 0.);
    cooler.box3(s, 0., 8.7, 0., 5.828, 6.16, 5.649, BLUED, FLUTE);
    cooler.box3(s, 0., 13.844, 0., 5.952, 0.773, 5.759, ALLOY, SHUTTER);
    drum(s, cooler, 0., 14.845, 0., 1.654, 0.718, IRON, STEEL);
}
