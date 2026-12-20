//! Physical edges of the street network. Both rendering and the raid export
//! consume these members. The water exclusion grid only controls walking.
use crate::catalogue::palette;
use crate::mesh_builder::{Frame, MeshStream};
use crate::wfc_solver::SolvedScene;
use glam::{vec2, Vec2};

#[derive(Clone, Copy, Debug, PartialEq)]
pub enum Part {
    Parapet,
    Pier,
    Rail,
    Post,
    Beam,
}

#[derive(Clone, Copy)]
pub struct Member {
    pub a: Vec2,
    pub b: Vec2,
    pub bottom: [f32; 2],
    pub height: f32,
    pub width: f32,
    pub part: Part,
}

impl Member {
    pub fn along(self) -> Vec2 {
        (self.b - self.a).normalize_or_zero()
    }
    pub fn base(self, t: f32) -> f32 {
        self.bottom[0] + (self.bottom[1] - self.bottom[0]) * t
    }
    fn render(self, s: &mut MeshStream) {
        let Self {
            a,
            b,
            part,
            bottom: [ya, yb],
            width,
            height,
            ..
        } = self;
        let d = b - a;
        let (col, mat) = match part {
            Part::Pier => (palette::ZINC, 55.),
            Part::Parapet => (palette::CHALK, 55.),
            Part::Rail => (palette::IRON, 3.),
            Part::Post => (palette::TAR, 3.),
            Part::Beam => (palette::SLATE, 3.),
        };
        let center = (a + b) * 0.5;
        let f = Frame::new(center.x, ya, center.y, d.x.atan2(d.y), 0.);
        let first = s.verts.len();
        f.box3(s, 0., 0., 0., width, height, d.length(), col, mat);
        let axis = self.along();
        let slope = (yb - ya) / d.length().max(0.0001);
        for v in &mut s.verts[first..] {
            let pos = vec2(v.pos[0], v.pos[2]);
            v.pos[1] += slope * (pos - a).dot(axis);
            if v.norm[1].abs() > 0.5 {
                let scale = v.norm[1] / (1. + slope * slope).sqrt();
                v.norm = [-slope * axis.x * scale, scale, -slope * axis.y * scale];
                if part == Part::Parapet {
                    v.col = palette::ZINC;
                }
            } else if part == Part::Parapet && vec2(v.norm[0], v.norm[2]).dot(axis.perp()) > 0.5 {
                v.col = palette::SMOKE;
            }
        }
    }
}

fn column(out: &mut Vec<Member>, at: Vec2, base: f32, part: Part) {
    let (width, height) = if part == Part::Pier {
        (0.42, 1.16)
    } else {
        (0.08, 0.98)
    };
    let end = Vec2::Y * (width * 0.5);
    out.push(Member {
        a: at - end,
        b: at + end,
        bottom: [base; 2],
        width,
        height,
        part,
    });
}

// The same subdivision, cuts at driveway mouths and steps at interrupted
// kerbs must be respected on all three paths (mesh, collision, cover test).
pub fn members(solved: &SolvedScene, mut mesh: Option<&mut MeshStream>) -> Vec<Member> {
    let mut out = Vec::new();
    let net = &solved.road_network;
    let terrain = &solved.terrain;
    let road_macro_y = |x, z| terrain.road_height(x, z);
    let flag_col = [0.43, 0.45, 0.49];
    let path_col = [0.46, 0.45, 0.43];
    let gran_col = [0.58, 0.60, 0.64];
    let face_col = [0.44, 0.46, 0.50];
    for kr in &net.kerb_runs {
        let h = kr.height;
        let kh = h + 0.008;
        let top_col = if kr.is_tarmac { flag_col } else { path_col };
        let mut last = None;
        let end = |out: &mut Vec<Member>, last: &mut Option<(Vec2, f32)>| {
            if let Some((p, y)) = last.take() {
                column(out, p, y, Part::Pier)
            }
        };
        for i in 0..kr.inner.len().saturating_sub(1) {
            if !kr.flags[i] {
                end(&mut out, &mut last);
                continue;
            }
            let (ai0, bi0) = (kr.inner[i], kr.inner[i + 1]);
            let (ak0, bk0) = (kr.kerb[i], kr.kerb[i + 1]);
            let (ao0, bo0) = (kr.outer[i], kr.outer[i + 1]);
            let klen = (bi0[0] - ai0[0]).hypot(bi0[1] - ai0[1]);
            let sub_n = ((klen / 2.0).ceil() as usize).clamp(1, 8);
            let lerp2 = |a: [f32; 2], b: [f32; 2], t: f32| {
                [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]
            };
            for si in 0..sub_n {
                let t0 = si as f32 / sub_n as f32;
                let t1 = (si + 1) as f32 / sub_n as f32;
                let ai = lerp2(ai0, bi0, t0);
                let bi = lerp2(ai0, bi0, t1);
                let ak = lerp2(ak0, bk0, t0);
                let bk = lerp2(ak0, bk0, t1);
                let ao = lerp2(ao0, bo0, t0);
                let bo = lerp2(ao0, bo0, t1);
                // M4: Drop small-road (`!kr.is_tarmac`) sidewalks cleanly around gate piers & DrivewayCrossovers
                // so white sidewalk strips NEVER run underneath concrete yard-gate piers!
                if !kr.is_tarmac {
                    let kmx = 0.25 * (ai[0] + bi[0] + ao[0] + bo[0]);
                    let kmz = 0.25 * (ai[1] + bi[1] + ao[1] + bo[1]);
                    let near_gate_pier = solved.urban.resolved_walls.iter().any(|w| {
                        matches!(
                            w.wall_type.as_str(),
                            "checkpoint" | "yard_gate" | "brick_arch_entry" | "iron_gate"
                        ) && ((kmx - w.ax).hypot(kmz - w.az) < 2.25
                            || (kmx - w.bx).hypot(kmz - w.bz) < 2.25)
                    });
                    let near_xover = net.join_assets.iter().any(|ja| {
                        ja.kind == crate::road_solver::JoinAssetKind::DrivewayCrossover
                            && (kmx - ja.cx).hypot(kmz - ja.cz) < ja.half_w + 1.8
                    });
                    if near_gate_pier || near_xover {
                        end(&mut out, &mut last);
                        continue;
                    }
                }
                let raw_on_bridge = terrain
                    .is_underwater((ai[0] + bi[0]) * 0.5, (ai[1] + bi[1]) * 0.5)
                    || terrain.is_underwater((ao[0] + bo[0]) * 0.5, (ao[1] + bo[1]) * 0.5);
                // M25: NEVER build a solid concrete bridge parapet wall across a footbridge / alley entrance!
                let pmx = 0.5 * (ao[0] + bo[0]);
                let pmz = 0.5 * (ao[1] + bo[1]);
                let blocks_ped_path = raw_on_bridge
                    && (net.join_assets.iter().any(|ja| {
                        ja.kind == crate::road_solver::JoinAssetKind::AlleySidewalkMouth
                            && (pmx - ja.cx).hypot(pmz - ja.cz)
                                < ja.miter_half_w.max(ja.half_w) + 0.95
                    }) || net.roads.iter().any(|pr| {
                        pr.is_pavement_band
                            && (1..pr.pts.len()).any(|k| {
                                crate::road_solver::pt_seg_dist(
                                    pmx,
                                    pmz,
                                    pr.pts[k - 1][0],
                                    pr.pts[k - 1][1],
                                    pr.pts[k][0],
                                    pr.pts[k][1],
                                ) < pr.half_w + 0.75
                            })
                    }));
                let on_bridge = raw_on_bridge && !blocks_ped_path;
                let hai = road_macro_y(ai[0], ai[1]);
                let hbi = road_macro_y(bi[0], bi[1]);
                let hak = road_macro_y(ak[0], ak[1]);
                let hbk = road_macro_y(bk[0], bk[1]);
                let hao = road_macro_y(ao[0], ao[1]);
                let hbo = road_macro_y(bo[0], bo[1]);
                if let Some(s) = mesh.as_deref_mut() {
                    s.quad(
                        [ai[0], hai + kh, ai[1]],
                        [bi[0], hbi + kh, bi[1]],
                        [bk[0], hbk + kh, bk[1]],
                        [ak[0], hak + kh, ak[1]],
                        gran_col,
                        13.0,
                        0.0,
                        Some([0.0, 1.0, 0.0]),
                    );
                    s.quad(
                        [ak[0], hak + h, ak[1]],
                        [bk[0], hbk + h, bk[1]],
                        [bo[0], hbo + h, bo[1]],
                        [ao[0], hao + h, ao[1]],
                        top_col,
                        13.0,
                        0.0,
                        Some([0.0, 1.0, 0.0]),
                    );
                    s.quad(
                        [ai[0], hai + 0.015, ai[1]],
                        [bi[0], hbi + 0.015, bi[1]],
                        [bi[0], hbi + kh, bi[1]],
                        [ai[0], hai + kh, ai[1]],
                        face_col,
                        13.0,
                        0.0,
                        None,
                    );
                    if !on_bridge {
                        let bot_a = hao.min(terrain.height(ao[0], ao[1])) - 0.55;
                        let bot_b = hbo.min(terrain.height(bo[0], bo[1])) - 0.55;
                        s.quad(
                            [ao[0], bot_a, ao[1]],
                            [bo[0], bot_b, bo[1]],
                            [bo[0], hbo + h, bo[1]],
                            [ao[0], hao + h, ao[1]],
                            face_col,
                            13.0,
                            0.0,
                            None,
                        );
                    }
                }
                if !on_bridge {
                    end(&mut out, &mut last);
                    continue;
                }
                let inset = |outer, kerb| {
                    let p = Vec2::from_array(outer);
                    p + (Vec2::from_array(kerb) - p).normalize_or_zero() * 0.14
                };
                let a = inset(ao, ak);
                let b = inset(bo, bk);
                if a.distance_squared(b) < 1e-6 {
                    continue;
                }
                if last.is_none() {
                    column(&mut out, a, hao + h, Part::Pier)
                }
                last = Some((b, hbo + h));
                out.push(Member {
                    a,
                    b,
                    bottom: [hao + h, hbo + h],
                    width: 0.28,
                    height: 1.02,
                    part: Part::Parapet,
                });
                out.push(Member {
                    a,
                    b,
                    bottom: [hao - 0.58, hbo - 0.58],
                    width: 0.28,
                    height: h + 0.58,
                    part: Part::Beam,
                });
            }
        }
        end(&mut out, &mut last);
    }
    // Separate rails and posts leave the openings genuinely open. The
    // walking volume still cannot pass through a waist-high railing.
    for r in net.roads.iter().filter(|r| r.is_pavement_band) {
        for i in 0..r.pts.len().saturating_sub(1) {
            let seg_len = Vec2::from_array(r.pts[i]).distance(Vec2::from_array(r.pts[i + 1]));
            let sub_n = ((seg_len / 2.2).ceil() as usize).clamp(1, 8);
            let edge = |pts: &[[f32; 2]], j: usize| {
                Vec2::from_array(pts[i])
                    .lerp(Vec2::from_array(pts[i + 1]), j as f32 / sub_n as f32)
                    .to_array()
            };
            let y = |p: [f32; 2]| road_macro_y(p[0], p[1]) + r.y;
            for j in 0..sub_n {
                let (al, bl) = (edge(&r.left_pts, j), edge(&r.left_pts, j + 1));
                let (ar, br) = (edge(&r.right_pts, j), edge(&r.right_pts, j + 1));
                let (yal, ybl, yar, ybr) = (y(al), y(bl), y(ar), y(br));
                let smx = 0.25 * (al[0] + bl[0] + ar[0] + br[0]);
                let smz = 0.25 * (al[1] + bl[1] + ar[1] + br[1]);
                let dirx = bl[0] - al[0];
                let dirz = bl[1] - al[1];
                let dl = dirx.hypot(dirz).max(1e-4);
                let ux = dirx / dl;
                let uz = dirz / dl;
                let deck_y = 0.25 * (yal + ybl + yar + ybr);
                let elevated_over_bank = (deck_y - terrain.height(smx, smz)) >= 0.36;
                let over_water_or_bank = elevated_over_bank
                    || terrain.is_underwater(smx, smz)
                    || terrain.is_underwater(smx + ux * 3.8, smz + uz * 3.8)
                    || terrain.is_underwater(smx - ux * 3.8, smz - uz * 3.8)
                    || terrain.is_underwater(smx + ux * 1.8, smz + uz * 1.8)
                    || terrain.is_underwater(smx - ux * 1.8, smz - uz * 1.8);
                if !over_water_or_bank {
                    continue;
                }
                for (start, finish, ya, yb) in [(al, bl, yal, ybl), (ar, br, yar, ybr)] {
                    let (a, b) = (Vec2::from_array(start), Vec2::from_array(finish));
                    if a.distance_squared(b) < 1e-6 {
                        continue;
                    }
                    for (base, width, height, part) in [
                        (-0.36, 0.20, 0.42, Part::Beam),
                        (0.98, 0.08, 0.07, Part::Rail),
                        (0.52, 0.06, 0.05, Part::Rail),
                    ] {
                        out.push(Member {
                            a,
                            b,
                            bottom: [ya + base, yb + base],
                            width,
                            height,
                            part,
                        });
                    }
                    for t in [0.04, 0.96] {
                        column(&mut out, a.lerp(b, t), ya + (yb - ya) * t, Part::Post);
                    }
                }
            }
        }
    }
    if let Some(s) = mesh {
        for &q in &out {
            q.render(s);
        }
    }
    out
}
