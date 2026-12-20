use crate::assets::AssetLibrary;
use crate::catalogue::{
    cladding_mat, marker_color, paint_rgb, palette, room_floor_color, tint, wall_spec, CELL_SIZE,
};
use crate::model::Scene;
use crate::terrain::TerrainField;
use crate::wfc_solver::{local_to_world_xf, ResolvedXform, SolvedBuilding, SolvedScene};
use bytemuck::{Pod, Zeroable};
use std::f32::consts::PI;

#[repr(C)]
#[derive(Debug, Clone, Copy, Pod, Zeroable)]
pub struct Vertex {
    pub pos: [f32; 3],
    pub norm: [f32; 3],
    pub col: [f32; 3],
    pub mat: f32,
    pub layer: f32,
}

// Replay the same world-space primitives for collision. This also covers
// procedural scenery outside UrbanContext, including road ends and piers.
pub struct ScenicSolid {
    pub base:[f32;3],
    pub yaw:f32,
    pub size:[f32;3],
    pub paving:bool,
}

pub struct MeshStream {
    pub verts: Vec<Vertex>,
    record: Option<Vec<ScenicSolid>>,
}

impl MeshStream {
    pub fn with_capacity(cap: usize) -> Self {
        Self {
            verts: Vec::with_capacity(cap),
            record: None,
        }
    }

    #[inline]
    pub fn tri(&mut self, a: [f32; 3], b: [f32; 3], c: [f32; 3], col: [f32; 3], mat: f32, layer: f32, nrm: Option<[f32; 3]>) {
        let n = nrm.unwrap_or_else(|| {
            let ux = b[0] - a[0];
            let uy = b[1] - a[1];
            let uz = b[2] - a[2];
            let vx = c[0] - a[0];
            let vy = c[1] - a[1];
            let vz = c[2] - a[2];
            let nx = uy * vz - uz * vy;
            let ny = uz * vx - ux * vz;
            let nz = ux * vy - uy * vx;
            let l = (nx * nx + ny * ny + nz * nz).sqrt();
            if l > 1e-6 {
                [nx / l, ny / l, nz / l]
            } else {
                [0.0, 1.0, 0.0]
            }
        });
        self.verts.push(Vertex { pos: a, norm: n, col, mat, layer });
        self.verts.push(Vertex { pos: b, norm: n, col, mat, layer });
        self.verts.push(Vertex { pos: c, norm: n, col, mat, layer });
    }

    #[inline]
    pub fn quad(&mut self, a: [f32; 3], b: [f32; 3], c: [f32; 3], d: [f32; 3], col: [f32; 3], mat: f32, layer: f32, nrm: Option<[f32; 3]>) {
        self.tri(a, b, c, col, mat, layer, nrm);
        self.tri(c, d, a, col, mat, layer, nrm);
    }

    pub fn add_asset(
        &mut self,
        assets: &AssetLibrary,
        source: &str,
        id: &str,
        x: f32,
        y: f32,
        z: f32,
        angle: f32,
        scale: f32,
        layer: f32,
        fallback_bounds: [f32; 3],
    ) {
        self.add_asset_tinted(assets, source, id, x, y, z, angle, scale, layer, fallback_bounds, None);
    }

    /// M9: Variant of `add_asset` that recolors neutral cream/white body-panel vertices on vehicles
    /// into authentic 1980s British car paint colors while leaving tyres, windows, chrome & lights untouched!
    pub fn add_asset_tinted(
        &mut self,
        assets: &AssetLibrary,
        source: &str,
        id: &str,
        x: f32,
        y: f32,
        z: f32,
        angle: f32,
        scale: f32,
        layer: f32,
        fallback_bounds: [f32; 3],
        body_tint: Option<[f32; 3]>,
    ) {
        if let Some(m) = assets.get(source, id) {
            let cs = angle.cos();
            let sn = angle.sin();
            let v_count = m.verts.len() / 10;
            self.verts.reserve(v_count);
            for i in 0..v_count {
                let o = i * 10;
                let px = m.verts[o] * scale;
                let py = m.verts[o + 1] * scale;
                let pz = m.verts[o + 2] * scale;
                let nx = m.verts[o + 3];
                let ny = m.verts[o + 4];
                let nz = m.verts[o + 5];
                let mut r = m.verts[o + 6];
                let mut g = m.verts[o + 7];
                let mut b = m.verts[o + 8];
                if let Some(tc) = body_tint {
                    // Recolor bright cream/off-white chassis body panels; keep dark tyres, glass & maroon trim!
                    if r > 0.56 && g > 0.52 && b > 0.40 && (r - b).abs() < 0.30 {
                        let lum = (0.30 * r + 0.59 * g + 0.11 * b).clamp(0.45, 1.0);
                        r = (tc[0] * lum * 1.15).clamp(0.05, 0.98);
                        g = (tc[1] * lum * 1.15).clamp(0.05, 0.98);
                        b = (tc[2] * lum * 1.15).clamp(0.05, 0.98);
                    }
                }
                self.verts.push(Vertex {
                    pos: [x + px * cs + pz * sn, y + py, z - px * sn + pz * cs],
                    norm: [nx * cs + nz * sn, ny, -nx * sn + nz * cs],
                    col: [r, g, b],
                    mat: m.verts[o + 9],
                    layer,
                });
            }
        } else {
            let f = Frame::new(x, y, z, angle, layer);
            f.box3(self, 0.0, 0.0, 0.0, fallback_bounds[0] * scale, fallback_bounds[1] * scale, fallback_bounds[2] * scale, palette::OCEAN, 13.0);
        }
    }
}

#[derive(Clone, Copy)]
pub struct Frame {
    ox: f32,
    oy: f32,
    oz: f32,
    cs: f32,
    sn: f32,
    layer: f32,
}

impl Frame {
    pub fn new(ox: f32, oy: f32, oz: f32, yaw: f32, layer: f32) -> Self {
        Self {
            ox,
            oy,
            oz,
            cs: yaw.cos(),
            sn: yaw.sin(),
            layer,
        }
    }

    #[inline]
    pub(crate) fn pt(&self, x: f32, y: f32, z: f32) -> [f32; 3] {
        [
            self.ox + x * self.cs + z * self.sn,
            self.oy + y,
            self.oz - x * self.sn + z * self.cs,
        ]
    }

    pub(crate) fn local(&self, lx: f32, ly: f32, lz: f32, d_yaw: f32, layer: f32) -> Self {
        let p = self.pt(lx, ly, lz);
        let cur_yaw = self.sn.atan2(self.cs);
        Self::new(p[0], p[1], p[2], cur_yaw + d_yaw, layer)
    }

    // Horizontal quay slabs carry people on their upper face. Register
    // that datum separately from objects which should stop a walk or bullet.
    pub fn pavement(&self,s:&mut MeshStream,x:f32,y:f32,z:f32,w:f32,h:f32,d:f32,col:[f32;3],mat:f32) {
        if let Some(solids)=&mut s.record {
            solids.push(ScenicSolid{base:self.pt(x,y,z),yaw:self.sn.atan2(self.cs),size:[w,h,d],paving:true});
        } else {
            self.box3(s,x,y,z,w,h,d,col,mat)
        }
    }

    pub fn box3(&self, s: &mut MeshStream, cx: f32, y0: f32, cz: f32, w: f32, h: f32, d: f32, col: [f32; 3], mat: f32) {
        self.box3_l(s, cx, y0, cz, w, h, d, col, mat, self.layer);
    }

    fn box3_l(&self, s: &mut MeshStream, cx: f32, y0: f32, cz: f32, w: f32, h: f32, d: f32, col: [f32; 3], mat: f32, layer: f32) {
        if w <= 1e-4 || h <= 1e-4 || d <= 1e-4 {
            return;
        }
        if let Some(solids)=&mut s.record {
            if h>=0.27 && w.min(d)>=0.092 && mat!=74. && mat!=59. {
                solids.push(ScenicSolid{base:self.pt(cx,y0,cz),yaw:self.sn.atan2(self.cs),size:[w,h,d],paving:false});
            }
            return
        }
        let x0 = cx - w * 0.5;
        let x1 = cx + w * 0.5;
        let y1 = y0 + h;
        let z0 = cz - d * 0.5;
        let z1 = cz + d * 0.5;
        let p000 = self.pt(x0, y0, z0);
        let p100 = self.pt(x1, y0, z0);
        let p110 = self.pt(x1, y1, z0);
        let p010 = self.pt(x0, y1, z0);
        let p001 = self.pt(x0, y0, z1);
        let p101 = self.pt(x1, y0, z1);
        let p111 = self.pt(x1, y1, z1);
        let p011 = self.pt(x0, y1, z1);
        s.quad(p001, p101, p111, p011, col, mat, layer, None);
        s.quad(p100, p000, p010, p110, col, mat, layer, None);
        s.quad(p000, p001, p011, p010, col, mat, layer, None);
        s.quad(p101, p100, p110, p111, col, mat, layer, None);
        s.quad(p011, p111, p110, p010, col, mat, layer, None);
        s.quad(p000, p100, p101, p001, col, mat, layer, None);
    }

    pub fn cyl(&self, s: &mut MeshStream, cx: f32, y0: f32, cz: f32, r_bot: f32, h: f32, col: [f32; 3], mat: f32, segs: usize, r_top: f32, layer: f32) {
        let y1 = y0 + h;
        if let Some(solids)=&mut s.record {
            let w=r_top+r_bot;
            if h>=0.32 && w>=0.116 && mat!=74. {
                solids.push(ScenicSolid{base:self.pt(cx,y0,cz),yaw:0.,size:[w,h,w],paving:false});
            }
            return
        }
        let top_c = self.pt(cx, y1, cz);
        for i in 0..segs {
            let a0 = (i as f32 / segs as f32) * PI * 2.0;
            let a1 = ((i + 1) as f32 / segs as f32) * PI * 2.0;
            let b0 = self.pt(cx + a0.cos() * r_bot, y0, cz + a0.sin() * r_bot);
            let b1 = self.pt(cx + a1.cos() * r_bot, y0, cz + a1.sin() * r_bot);
            let t0 = self.pt(cx + a0.cos() * r_top, y1, cz + a0.sin() * r_top);
            let t1 = self.pt(cx + a1.cos() * r_top, y1, cz + a1.sin() * r_top);
            s.quad(b0, b1, t1, t0, col, mat, layer, None);
            if r_top > 0.01 {
                s.tri(top_c, t0, t1, col, mat, layer, Some([0.0, 1.0, 0.0]));
            }
        }
    }
}

fn transform_verts_range(verts: &mut [Vertex], xf: &ResolvedXform, y_offset: f32) {
    let has_xz = xf.angle.abs() >= 1e-6 || xf.ox.abs() >= 1e-6 || xf.oz.abs() >= 1e-6;
    if !has_xz && y_offset.abs() < 1e-6 {
        return;
    }
    let cs = xf.angle.cos();
    let sn = xf.angle.sin();
    for v in verts {
        if has_xz {
            let dx = v.pos[0] - xf.cx;
            let dz = v.pos[2] - xf.cz;
            v.pos[0] = xf.cx + xf.ox + dx * cs + dz * sn;
            v.pos[2] = xf.cz + xf.oz - dx * sn + dz * cs;
            let nx = v.norm[0];
            let nz = v.norm[2];
            v.norm[0] = nx * cs + nz * sn;
            v.norm[2] = -nx * sn + nz * cs;
        }
        v.pos[1] += y_offset;
    }
}

/// Subdivide large 2D triangles until every edge <= `max_edge` so sloped zones hug terrain smoothly!
fn subdivide_tri_2d(tri: [[f32; 2]; 3], max_edge: f32, out: &mut Vec<[[f32; 2]; 3]>, depth: u8) {
    let [a, b, c] = tri;
    let ab = (b[0] - a[0]).hypot(b[1] - a[1]);
    let bc = (c[0] - b[0]).hypot(c[1] - b[1]);
    let ca = (a[0] - c[0]).hypot(a[1] - c[1]);
    if depth >= 14 || (ab <= max_edge && bc <= max_edge && ca <= max_edge) {
        out.push(tri);
        return;
    }
    if ab >= bc && ab >= ca {
        let m = [(a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5];
        subdivide_tri_2d([a, m, c], max_edge, out, depth + 1);
        subdivide_tri_2d([m, b, c], max_edge, out, depth + 1);
    } else if bc >= ca {
        let m = [(b[0] + c[0]) * 0.5, (b[1] + c[1]) * 0.5];
        subdivide_tri_2d([a, b, m], max_edge, out, depth + 1);
        subdivide_tri_2d([a, m, c], max_edge, out, depth + 1);
    } else {
        let m = [(c[0] + a[0]) * 0.5, (c[1] + a[1]) * 0.5];
        subdivide_tri_2d([a, b, m], max_edge, out, depth + 1);
        subdivide_tri_2d([m, b, c], max_edge, out, depth + 1);
    }
}

/// Build the full 3D subdivided terrain mesh (hills, valleys, bumps, berms, tactical divots & roadbed subgrade cut!)
fn build_terrain_mesh(s: &mut MeshStream, terrain: &TerrainField, net: &crate::road_solver::RoadNetwork) {
    let nx = terrain.nx;
    let nz = terrain.nz;
    let step = terrain.step;

    let terrain_col = |x: f32, z: f32, norm: [f32; 3], micro: f32, underwater: bool| -> [f32; 3] {
        if underwater {
            return [0.06, 0.095, 0.115];
        }
        let mut r = 0.165f32;
        let mut g = 0.210f32;
        let mut b = 0.170f32;
        // Raised tactical berms / mounds shift warmer sage-olive; sunken drainage divots shift dark damp moss!
        if micro > 0.04 {
            let t = (micro / 0.85).clamp(0.0, 1.0);
            r += t * 0.042;
            g += t * 0.040;
            b += t * 0.008;
        } else if micro < -0.04 {
            let t = (-micro / 0.65).clamp(0.0, 1.0);
            r -= t * 0.042;
            g -= t * 0.046;
            b -= t * 0.032;
        }
        // Subtle rocky/earthy grass wear on steeper slopes
        let slope = (1.0 - norm[1]).clamp(0.0, 1.0);
        if slope > 0.015 {
            let st = ((slope - 0.015) * 9.0).clamp(0.0, 0.65);
            r = r * (1.0 - st) + 0.23 * st;
            g = g * (1.0 - st) + 0.21 * st;
            b = b * (1.0 - st) + 0.175 * st;
        }
        // Subtle highland warmth on upper hills
        let h_boost = (terrain.macro_height(x, z) / 6.0).clamp(0.0, 1.0) * 0.02;
        [r + h_boost, g + h_boost * 0.8, b]
    };

    // High-resolution playable terrain grid (2.0m cells — renders every bump, berm & divot crisply!)
    if nx >= 2 && nz >= 2 {
        let mut pts = vec![[0.0f32; 3]; nx * nz];
        let mut nrms = vec![[0.0f32, 1.0, 0.0]; nx * nz];
        let mut cols = vec![[0.165f32, 0.21, 0.17]; nx * nz];
        for iz in 0..nz {
            let wz = terrain.z0 + iz as f32 * step;
            for ix in 0..nx {
                let wx = terrain.x0 + ix as f32 * step;
                let idx = iz * nx + ix;
                let mh = terrain.macro_grid[idx];
                let mi = terrain.micro_grid[idx];
                let uw = terrain.land_mask[idx] < 0.22;
                let mut h = if uw { -1.5 } else { mh + mi };
                if !uw {
                    // Subtle roadbed subgrade cut beneath carriageways & junction aprons so terrain NEVER pokes through sloped roads!
                    let mut in_roadbed = false;
                    for jc in &net.junctions {
                        if (wx - jc.x).hypot(wz - jc.z) <= jc.radius + 1.5
                            && crate::road_solver::point_in_poly(wx, wz, &jc.apron_pts)
                        {
                            in_roadbed = true;
                            break;
                        }
                    }
                    if !in_roadbed {
                        'rchk: for r in &net.roads {
                            if r.is_pavement_band {
                                continue;
                            }
                            let thr = r.half_w + 0.35;
                            for k in 1..r.pts.len() {
                                if crate::road_solver::pt_seg_dist(
                                    wx, wz, r.pts[k - 1][0], r.pts[k - 1][1], r.pts[k][0], r.pts[k][1],
                                ) < thr
                                {
                                    in_roadbed = true;
                                    break 'rchk;
                                }
                            }
                        }
                    }
                    if in_roadbed {
                        h = terrain.road_height(wx, wz) - 0.16;
                    }
                }
                let n = if uw { [0.0, 1.0, 0.0] } else { terrain.normal(wx, wz) };
                pts[idx] = [wx, h, wz];
                nrms[idx] = n;
                cols[idx] = terrain_col(wx, wz, n, mi, uw);
            }
        }
        s.verts.reserve((nx - 1) * (nz - 1) * 6);
        for iz in 0..(nz - 1) {
            for ix in 0..(nx - 1) {
                let i00 = iz * nx + ix;
                let i10 = i00 + 1;
                let i01 = i00 + nx;
                let i11 = i01 + 1;
                s.verts.push(Vertex { pos: pts[i00], norm: nrms[i00], col: cols[i00], mat: 13.0, layer: 0.0 });
                s.verts.push(Vertex { pos: pts[i10], norm: nrms[i10], col: cols[i10], mat: 13.0, layer: 0.0 });
                s.verts.push(Vertex { pos: pts[i11], norm: nrms[i11], col: cols[i11], mat: 13.0, layer: 0.0 });
                s.verts.push(Vertex { pos: pts[i11], norm: nrms[i11], col: cols[i11], mat: 13.0, layer: 0.0 });
                s.verts.push(Vertex { pos: pts[i01], norm: nrms[i01], col: cols[i01], mat: 13.0, layer: 0.0 });
                s.verts.push(Vertex { pos: pts[i00], norm: nrms[i00], col: cols[i00], mat: 13.0, layer: 0.0 });
            }
        }
    }

    // Seamless Outer Horizon Terrain Skirt (connects playable grid bounds out to ±420m rolling distant hills!)
    let gx0 = terrain.x0;
    let gz0 = terrain.z0;
    let gx1 = terrain.x0 + (nx.saturating_sub(1)) as f32 * step;
    let gz1 = terrain.z0 + (nz.saturating_sub(1)) as f32 * step;
    let half = 420.0f32;
    let mut emit_strip = |x_a: f32, x_b: f32, z_a: f32, z_b: f32, sx: usize, sz: usize| {
        if x_b - x_a < 1.0 || z_b - z_a < 1.0 {
            return;
        }
        for iz in 0..sz {
            let za = z_a + (z_b - z_a) * (iz as f32 / sz as f32);
            let zb = z_a + (z_b - z_a) * ((iz + 1) as f32 / sz as f32);
            for ix in 0..sx {
                let xa = x_a + (x_b - x_a) * (ix as f32 / sx as f32);
                let xb = x_a + (x_b - x_a) * ((ix + 1) as f32 / sx as f32);
                let p00 = [xa, terrain.macro_height(xa, za), za];
                let p10 = [xb, terrain.macro_height(xb, za), za];
                let p11 = [xb, terrain.macro_height(xb, zb), zb];
                let p01 = [xa, terrain.macro_height(xa, zb), zb];
                let uw = terrain.has_south_water && (za + zb) * 0.5 > terrain.water_north_z;
                let col = if uw { [0.06, 0.095, 0.115] } else { [0.16, 0.20, 0.165] };
                s.quad(p00, p10, p11, p01, col, 2.0, 0.0, None);
            }
        }
    };
    emit_strip(-half, half, -half, gz0, 18, 8);
    emit_strip(-half, half, gz1, half, 18, 8);
    emit_strip(-half, gx0, gz0, gz1, 8, 12);
    emit_strip(gx1, half, gz0, gz1, 8, 12);
}

/// Robust 2D Ear-Clipping Triangulator for ANY simple polygon (convex, concave, L-shape, wedge, trapezoid!)
pub fn triangulate_poly_2d(raw: &[[f32; 2]]) -> Vec<[[f32; 2]; 3]> {
    let mut pts = raw.to_vec();
    if pts.len() > 2 {
        let f = pts[0];
        let l = *pts.last().unwrap();
        if (f[0] - l[0]).hypot(f[1] - l[1]) < 1e-4 {
            pts.pop();
        }
    }
    if pts.len() < 3 {
        return Vec::new();
    }
    let mut area2 = 0.0f32;
    for i in 0..pts.len() {
        let a = pts[i];
        let b = pts[(i + 1) % pts.len()];
        area2 += a[0] * b[1] - b[0] * a[1];
    }
    if area2 < 0.0 {
        pts.reverse();
    }
    let cross = |a: [f32; 2], b: [f32; 2], c: [f32; 2]| {
        (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    };
    let pt_in_tri = |p: [f32; 2], a: [f32; 2], b: [f32; 2], c: [f32; 2]| {
        cross(a, b, p) >= -1e-5 && cross(b, c, p) >= -1e-5 && cross(c, a, p) >= -1e-5
    };
    let mut idx: Vec<usize> = (0..pts.len()).collect();
    let mut tris = Vec::with_capacity(pts.len().saturating_sub(2));
    let mut guard = idx.len() * idx.len() + 16;
    while idx.len() > 3 && guard > 0 {
        guard -= 1;
        let mut clipped = false;
        let m = idx.len();
        for i in 0..m {
            let i0 = idx[(i + m - 1) % m];
            let i1 = idx[i];
            let i2 = idx[(i + 1) % m];
            let (a, b, c) = (pts[i0], pts[i1], pts[i2]);
            if cross(a, b, c) <= 1e-5 {
                continue;
            }
            let mut has_in = false;
            for &k in &idx {
                if k == i0 || k == i1 || k == i2 {
                    continue;
                }
                if pt_in_tri(pts[k], a, b, c) {
                    has_in = true;
                    break;
                }
            }
            if !has_in {
                tris.push([a, b, c]);
                idx.remove(i);
                clipped = true;
                break;
            }
        }
        if !clipped {
            break;
        }
    }
    if idx.len() == 3 {
        tris.push([pts[idx[0]], pts[idx[1]], pts[idx[2]]]);
    }
    tris
}

fn build_wall_segment_with_host(
    s: &mut MeshStream,
    ax: f32,
    az: f32,
    bx: f32,
    bz: f32,
    wall_type: &str,
    panel_width: Option<f32>,
    host_wall: Option<&str>,
    terrain: &TerrainField,
) {
    let dx = bx - ax;
    let dz = bz - az;
    let total_len = dx.hypot(dz);
    if total_len < 0.25 {
        return;
    }
    let spec = wall_spec(wall_type);
    for span in crate::footprint::wall_spans([ax,az],[bx,bz],spec.is_gate,terrain) {
        let [sax,saz]=span.a;
        let [sbx,sbz]=span.b;
        let (ya,yb,y_mid)=(span.ya,span.yb,span.base);
        let dy=(ya-yb).abs();
        let foot_drop = ((y_mid - ya.min(yb)) + 0.58 + dy * 0.35).max(0.55);
        build_wall_span_single(s, sax, saz, sbx, sbz, y_mid, foot_drop, wall_type, panel_width, host_wall);
        // M16: Interlocking vertical step-pier between sloped masonry/precast sub-bays so steep hills show zero sawtooth gaps!
        if !span.last && dy > 0.14 && !spec.is_gate && spec.posts {
            let y_lo = ya.min(yb) - 0.35;
            let y_hi = ya.max(yb) + spec.height + 0.16;
            let pf = Frame::new(sbx, y_lo, sbz, dx.atan2(dz), 1.0);
            pf.box3(s, 0.0, 0.0, 0.0, spec.thickness + 0.14, (y_hi - y_lo).max(0.5), 0.30, spec.cap, 55.0);
        }
    }
}

fn build_wall_span_single(
    s: &mut MeshStream,
    ax: f32,
    az: f32,
    bx: f32,
    bz: f32,
    base_y: f32,
    foot_drop: f32,
    wall_type: &str,
    panel_width: Option<f32>,
    host_wall: Option<&str>,
) {
    let dx = bx - ax;
    let dz = bz - az;
    let len = dx.hypot(dz);
    if len < 0.25 {
        return;
    }
    let spec = wall_spec(wall_type);
    let mx = (ax + bx) * 0.5;
    let mz = (az + bz) * 0.5;
    let theta = dx.atan2(dz);
    let f = Frame::new(mx, base_y, mz, theta, 1.0);
    let h = spec.height;
    let t = spec.thickness;
    let target_bay = panel_width.filter(|&w| w > 0.4);
    // Underground footing skirt on solid walls/hedges so slopes NEVER expose floating gaps!
    if !spec.is_gate && matches!(wall_type, "brick_wall" | "short_wall" | "stone_wall" | "precast_wall" | "retaining_wall" | "brick_pier_railings" | "privet_hedge" | "broken_wall") {
        f.box3(s, 0.0, -foot_drop, 0.0, t + 0.08, foot_drop + 0.04, len + 0.04, palette::SMOKE, 55.0);
    } else if !spec.is_gate && matches!(wall_type, "timber_fence" | "corrugated_fence" | "palisade_fence" | "mesh_fence" | "knee_rail") {
        // Concrete gravel-board plinth beneath fences on uneven ground
        f.box3(s, 0.0, -foot_drop, 0.0, t.max(0.14), foot_drop + 0.06, len + 0.02, palette::SMOKE, 55.0);
    }

    match wall_type {
        "privet_hedge" => {
            f.box3(s, 0.0, 0.0, 0.0, t + 0.14, 0.18, len, palette::CLAY, 58.0);
            let chunks = ((len / 1.4).ceil() as usize).max(2);
            let step = len / chunks as f32;
            for i in 0..chunks {
                let z = (i as f32 + 0.5 - chunks as f32 * 0.5) * step;
                let hv = h * (0.94 + ((i * 7) % 3) as f32 * 0.04);
                let wv = t * (0.95 + ((i * 5) % 3) as f32 * 0.05);
                f.box3(s, 0.0, 0.16, z, wv, hv - 0.22, step + 0.04, if i % 2 == 0 { palette::MOSS } else { tint(palette::LEAF, 0.72) }, 13.0);
                f.box3(s, 0.0, hv - 0.14, z, wv * 0.88, 0.16, step * 0.94, tint(palette::LEAF, 0.84), 13.0);
            }
        }
        "tall_hedgerow" => {
            let chunks = ((len / 1.8).ceil() as usize).max(2);
            let step = len / chunks as f32;
            for i in 0..chunks {
                let z = (i as f32 + 0.5 - chunks as f32 * 0.5) * step;
                let hv = h * (0.82 + ((i * 11) % 5) as f32 * 0.09);
                let xo = (((i * 3) % 3) as f32 - 1.0) * 0.12;
                f.cyl(s, xo, 0.0, z, 0.12, 0.72, palette::WOOD, 57.0, 6, 0.09, 1.0);
                f.box3(s, xo, 0.42, z, t * (0.92 + (i % 2) as f32 * 0.16), hv - 0.65, step + 0.25, if i % 2 == 0 { palette::MOSS } else { tint(palette::LEAF, 0.66) }, 13.0);
                f.box3(s, xo * 0.6, hv - 0.45, z, t * 0.78, 0.52, step * 0.82, tint(palette::LEAF, 0.80), 13.0);
            }
        }
        "brick_pier_railings" => {
            let ph = 0.65;
            f.box3(s, 0.0, 0.0, 0.0, t, ph, len, spec.color, spec.mat_id);
            f.box3(s, 0.0, ph, 0.0, t + 0.07, 0.08, len, spec.cap, 13.0);
            let bay = target_bay.unwrap_or(3.2);
            let n_posts = ((len / bay).ceil() as usize).max(1) + 1;
            for i in 0..n_posts {
                let z = (i as f32 / (n_posts - 1) as f32 - 0.5) * len;
                f.box3(s, 0.0, 0.0, z, t + 0.14, h + 0.12, 0.36, spec.color, spec.mat_id);
                f.box3(s, 0.0, h + 0.12, z, t + 0.22, 0.09, 0.44, spec.cap, 13.0);
            }
            f.box3(s, 0.0, ph + 0.16, 0.0, 0.05, 0.05, len, palette::TAR, 3.0);
            f.box3(s, 0.0, h - 0.12, 0.0, 0.06, 0.05, len, palette::TAR, 3.0);
            let n_bars = ((len / 0.24) as usize).max(4);
            for i in 1..n_bars {
                let z = (i as f32 / n_bars as f32 - 0.5) * len;
                f.box3(s, 0.0, ph + 0.08, z, 0.032, h - ph - 0.04, 0.032, palette::IRON, 3.0);
            }
        }
        "knee_rail" => {
            let bay = target_bay.unwrap_or(2.2);
            let n_posts = ((len / bay).ceil() as usize).max(1) + 1;
            f.box3(s, 0.0, 0.0, 0.0, 0.22, 0.10, len, palette::SMOKE, 55.0);
            for i in 0..n_posts {
                let z = (i as f32 / (n_posts - 1) as f32 - 0.5) * (len - 0.14).max(0.05);
                f.box3(s, 0.0, 0.08, z, 0.11, h - 0.08, 0.11, palette::TAR, 3.0);
                if i == 0 || i == n_posts - 1 {
                    f.box3(s, 0.0, h - 0.18, z, 0.13, 0.10, 0.13, palette::GOLD, 74.0);
                }
            }
            f.box3(s, 0.0, h - 0.10, 0.0, 0.09, 0.09, len, palette::SLATE, 3.0);
        }
        "palisade_fence" => {
            let bay = target_bay.unwrap_or(2.75);
            let n_posts = ((len / bay).ceil() as usize).max(1) + 1;
            for i in 0..n_posts {
                let z = (i as f32 / (n_posts - 1) as f32 - 0.5) * (len - 0.12).max(0.05);
                f.box3(s, 0.0, 0.0, z, 0.14, h - 0.08, 0.12, palette::IRON, 3.0);
            }
            f.box3(s, 0.0, 0.34, 0.0, 0.08, 0.07, len, palette::IRON, 3.0);
            f.box3(s, 0.0, h - 0.36, 0.0, 0.08, 0.07, len, palette::IRON, 3.0);
            let n_pales = ((len / 0.22) as usize).max(4);
            for i in 0..=n_pales {
                let z = (i as f32 / n_pales as f32 - 0.5) * (len - 0.08).max(0.05);
                f.box3(s, 0.04, 0.04, z, 0.035, h, 0.065, spec.color, 3.0);
            }
        }
        "retaining_wall" => {
            f.box3(s, 0.0, 0.0, 0.0, t + 0.10, 0.36, len, palette::SMOKE, 55.0);
            f.box3(s, 0.0, 0.36, 0.0, t, h - 0.36, len, spec.color, spec.mat_id);
            f.box3(s, 0.0, h, 0.0, t + 0.14, 0.14, len, palette::CHALK, 55.0);
            let bay = target_bay.unwrap_or(3.4);
            let n_posts = ((len / bay).ceil() as usize).max(1) + 1;
            for i in 0..n_posts {
                let z = (i as f32 / (n_posts - 1) as f32 - 0.5) * len;
                f.box3(s, 0.0, 0.0, z, t + 0.22, h + 0.06, 0.38, spec.color, spec.mat_id);
                f.box3(s, 0.0, h + 0.06, z, t + 0.28, 0.12, 0.44, palette::CHALK, 55.0);
            }
        }
        "brick_arch_entry" => {
            for side in [-0.5f32, 0.5f32] {
                f.box3(s, 0.0, 0.0, side * len, 0.54, h, 0.54, palette::CLAY, 58.0);
                f.box3(s, 0.0, h, side * len, 0.62, 0.14, 0.62, palette::CHALK, 55.0);
            }
            f.box3(s, 0.0, h - 0.34, 0.0, 0.48, 0.38, len + 0.42, palette::CLAY, 58.0);
            f.box3(s, 0.0, h - 0.40, 0.0, 0.56, 0.12, len + 0.50, palette::CHALK, 55.0);
            f.box3(s, 0.0, h + 0.04, 0.0, 0.56, 0.12, len + 0.50, palette::SLATE, 13.0);
            f.box3(s, 0.0, h - 0.58, 0.0, 0.18, 0.22, 0.18, palette::GOLD, 74.0);
            let half_span = (len * 0.5 - crate::footprint::IRON_HINGE).max(0.45);
            for side in [-1.0f32, 1.0f32] {
                let hinge=crate::footprint::IRON_HINGE;
                f.box3(s,0.,0.18,side*(len*0.5-hinge*0.5),0.08,0.08,hinge,palette::IRON,3.);
                let lf = f.local(0.,0.,side*(len*0.5-hinge),side*crate::footprint::SWING,1.);
                let dir = -side;
                lf.box3(s, 0.0, 0.18, dir * half_span * 0.5, 0.06, 0.06, half_span, palette::TAR, 3.0);
                lf.box3(s, 0.0, h - 0.72, dir * half_span * 0.5, 0.06, 0.06, half_span, palette::TAR, 3.0);
                let bars = ((half_span / 0.22).round() as usize).max(3);
                for i in 0..=bars {
                    lf.box3(s, 0.0, 0.14, dir * (i as f32 / bars as f32) * half_span, 0.036, h - 0.78, 0.036, palette::IRON, 3.0);
                }
            }
        }
        "mesh_fence" => {
            let bay = target_bay.unwrap_or(2.4);
            let n_posts = ((len / bay).ceil() as usize).max(1) + 1;
            for i in 0..n_posts {
                let z = (i as f32 / (n_posts - 1) as f32 - 0.5) * (len - 0.12).max(0.05);
                f.box3(s, 0.0, 0.0, z, 0.12, h, 0.12, palette::IRON, 13.0);
            }
            f.box3(s, 0.0, h - 0.08, 0.0, 0.08, 0.08, len, palette::ZINC, 13.0);
            f.box3(s, 0.0, h * 0.5, 0.0, 0.06, 0.06, len, palette::ZINC, 13.0);
            f.box3(s, 0.0, 0.08, 0.0, 0.08, 0.08, len, palette::ZINC, 13.0);
            let n_bars = ((len / 0.45) as usize).max(3);
            for i in 1..n_bars {
                let z = (i as f32 / n_bars as f32 - 0.5) * len;
                f.box3(s, 0.0, 0.10, z, 0.03, h - 0.18, 0.03, palette::ZINC, 13.0);
            }
        }
        "steel_railing" | "timber_balustrade" | "guard_rail" => {
            let bay = target_bay.unwrap_or(1.8);
            let n_posts = ((len / bay).ceil() as usize).max(1) + 1;
            for i in 0..n_posts {
                let z = (i as f32 / (n_posts - 1) as f32 - 0.5) * (len - 0.10).max(0.05);
                f.box3(s, 0.0, 0.0, z, 0.09, h, 0.09, spec.color, spec.mat_id);
            }
            f.box3(s, 0.0, h - 0.08, 0.0, 0.10, 0.08, len, spec.cap, 13.0);
            f.box3(s, 0.0, h * 0.48, 0.0, 0.07, 0.06, len, spec.color, spec.mat_id);
        }
        "garden_gate" => {
            for side in [-0.5f32, 0.5f32] {
                f.box3(s, 0.0, 0.0, side * len, 0.22, h + 0.14, 0.22, palette::WOOD, 57.0);
                f.box3(s, 0.0, h + 0.14, side * len, 0.27, 0.06, 0.27, palette::OCHRE, 13.0);
            }
            // M16: Black wrought-iron latch striker plate on the catch post (+len*0.5)
            f.box3(s, 0.0, h * 0.54, len * 0.5 - 0.12, 0.08, 0.14, 0.06, palette::TAR, 3.0);
            // Swung wide open into the garden with iron strap hinges & latch bar so it reads unmistakably as an open wooden gate!
            let leaf = ((len - 0.28) * 0.52).clamp(0.65, 1.35);
            let hinge=crate::footprint::GARDEN_HINGE;
            for y in [0.38,h-0.40]{
                f.box3(s,0.,y,-len*0.5+hinge*0.5,0.08,0.065,hinge,palette::IRON,3.);
            }
            let lf = f.local(0.0,0.0,-len*0.5+hinge,crate::footprint::SWING,1.);
            let planks = ((leaf / 0.18).round() as usize).max(4);
            let pw = leaf / planks as f32;
            for i in 0..planks {
                lf.box3(s, 0.0, 0.08, (i as f32 + 0.5) * pw, 0.06, h - 0.16, pw - 0.02, if i % 2 == 0 { palette::WOOD } else { tint(palette::WOOD, 0.92) }, 57.0);
            }
            lf.box3(s, 0.04, 0.36, leaf * 0.5, 0.05, 0.12, leaf - 0.04, palette::OCHRE, 57.0);
            lf.box3(s, 0.04, h - 0.42, leaf * 0.5, 0.05, 0.12, leaf - 0.04, palette::OCHRE, 57.0);
            // Twin black iron strap hinges + iron ring latch
            lf.box3(s, 0.05, 0.38, leaf * 0.24, 0.03, 0.06, leaf * 0.44, palette::TAR, 3.0);
            lf.box3(s, 0.05, h - 0.40, leaf * 0.24, 0.03, 0.06, leaf * 0.44, palette::TAR, 3.0);
            lf.box3(s, 0.0, h * 0.54, leaf - 0.10, 0.14, 0.05, 0.14, palette::TAR, 3.0);
        }
        "iron_gate" => {
            // M16: Harmonize gate height & masonry piers with flanking `brick_pier_railings` / `short_wall` so park gates match!
            let brick_host = matches!(host_wall, Some("brick_pier_railings" | "short_wall" | "brick_wall" | "retaining_wall"));
            let gh = match host_wall {
                Some("brick_pier_railings") => 1.45,
                Some("short_wall") => 1.15,
                _ => h,
            };
            let (pier_col, pier_mat, cap_col) = if brick_host {
                (palette::CLAY, 58.0, palette::CHALK)
            } else {
                (palette::SMOKE, 55.0, palette::ZINC)
            };
            for side in [-0.5f32, 0.5f32] {
                f.box3(s, 0.0, 0.0, side * len, 0.44, gh + 0.14, 0.44, pier_col, pier_mat);
                f.box3(s, 0.0, gh + 0.14, side * len, 0.52, 0.10, 0.52, cap_col, 13.0);
            }
            // Swung wide open inward symmetrically on both piers!
            let half_span = (len * 0.5 - crate::footprint::IRON_HINGE).max(0.4);
            for side in [-1.0f32, 1.0f32] {
                let hinge=crate::footprint::IRON_HINGE;
                f.box3(s,0.,0.18,side*(len*0.5-hinge*0.5),0.08,0.08,hinge,palette::IRON,3.);
                let lf = f.local(0.,0.,side*(len*0.5-hinge),side*crate::footprint::SWING,1.);
                let dir = -side;
                lf.box3(s, 0.0, 0.16, dir * half_span * 0.5, 0.06, 0.06, half_span, palette::TAR, 3.0);
                lf.box3(s, 0.0, gh - 0.18, dir * half_span * 0.5, 0.06, 0.06, half_span, palette::TAR, 3.0);
                let bars = ((half_span / 0.18).round() as usize).max(3);
                for i in 0..=bars {
                    let bz = dir * (i as f32 / bars as f32) * half_span;
                    let sh = gh - 0.10 + ((i as f32 / bars as f32) * PI).sin() * 0.12;
                    lf.box3(s, 0.0, 0.12, bz, 0.035, sh, 0.035, palette::IRON, 3.0);
                }
            }
        }
        "checkpoint" => {
            // The game owns both moving leaves. The sill and jambs are fixed.
            for side in [-0.5f32, 0.5] {
                f.box3(s, 0., 0., side*len, 0.36, h, 0.36, palette::SLATE, 13.);
                for y in [0.26, 1.82, 2.10, 2.85] {
                    f.box3(s, 0., y, side*len, 0.38, 0.12, 0.38, palette::GOLD, 13.);
                }
            }
            f.box3(s, 0., 0., 0., 0.24, 0.04, len, palette::IRON, 3.);
            f.box3(s, 0., h, 0., 0.4, 0.22, len+0.4, palette::IRON, 3.);
            // Two caged amber work lights sit on opposite sides of the
            // fixed channel. They stay put when the shutter retracts.
            for side in [-1.,1.] {
                let u=side*(len*0.22);
                f.box3(s,side*0.36,h+0.10,u,0.46,0.125,1.29,palette::TAR,3.);
                f.box3(s,side*0.43,h+0.035,u,0.19,0.074,1.06,[1.,0.65,0.26],74.);
                for j in [-1.,1.] {
                    f.box3(s,side*0.43,h+0.018,u+j*0.461,0.224,0.092,0.042,palette::IRON,3.);
                }
            }
        }
        "yard_gate" => {
            // Heavy industrial rolling yard gate: steel guide posts + floor track + gate leaf rolled ~82% open so lorries & players pass right through!
            for side in [-0.5f32, 0.5f32] {
                f.box3(s, 0.0, 0.0, side * len, 0.30, h + 0.20, 0.30, palette::SLATE, 13.0);
                f.box3(s, 0.0, h + 0.20, side * len, 0.36, 0.08, 0.36, palette::GOLD, 13.0);
            }
            // Ground steel slide rail flush across the entrance throat
            f.box3(s, crate::footprint::SLIDER_OFFSET, 0.0, 0.0, 0.14, 0.04, len, palette::IRON, 3.0);
            // Rolled-open gate leaf parked cleanly alongside the -Z post
            let leaf_len = (len * 0.65).clamp(1.2, 3.6);
            let leaf_cz = -len * 0.5 - leaf_len * 0.32;
            let track=crate::footprint::SLIDER_OFFSET;
            for y in [0.25,h-0.25] {
                f.box3(s,track*0.5,y,-len*0.5,track,0.08,0.08,palette::IRON,3.0);
            }
            f.box3(s, track, 0.12, leaf_cz, t, h - 0.24, leaf_len, spec.color, 3.0);
            f.box3(s, track, h * 0.52, leaf_cz, t + 0.04, 0.16, leaf_len - 0.1, spec.cap, 13.0);
        }
        "broken_wall" => {
            let segs = ((len / 1.4).round() as usize).max(3);
            let step = len / segs as f32;
            for i in 0..segs {
                let z = (i as f32 + 0.5 - segs as f32 * 0.5) * step;
                let hf = if i == segs / 2 { 0.38 } else if i % 2 == 0 { 0.92 } else { 0.68 };
                f.box3(s, 0.0, 0.0, z, t, h * hf, step - 0.02, spec.color, spec.mat_id);
            }
        }
        _ => {
            f.box3(s, 0.0, 0.0, 0.0, t, h, len, spec.color, spec.mat_id);
            f.box3(s, 0.0, h, 0.0, t + 0.08, 0.10, len, spec.cap, 13.0);
            if spec.posts {
                let bay = target_bay.unwrap_or(if wall_type == "timber_fence" || wall_type == "corrugated_fence" { 2.2 } else { 3.0 });
                let pw = if wall_type == "timber_fence" { 0.16 } else { 0.26 };
                let n_posts = ((len / bay).ceil() as usize).max(1) + 1;
                for i in 0..n_posts {
                    let z = (i as f32 / (n_posts - 1) as f32 - 0.5) * len;
                    f.box3(s, 0.0, 0.0, z, t + 0.12, h + 0.14, pw, spec.cap, 13.0);
                }
            }
        }
    }
}

fn build_building(s: &mut MeshStream, b: &SolvedBuilding, terrain: &TerrainField) {
    let start_v = s.verts.len();
    let wall_rgb = paint_rgb(&b.style.paint);
    let trim_rgb = paint_rgb(&b.style.trim);
    let wall_mat = cladding_mat(&b.style.cladding);
    let story_h = b.style.story_height;

    if let Some(st) = &b.structure {
        // Covered Porch / Overhang Colonnade / Elevated Steel Gangway grounded onto sloped terrain!
        let elev = st.elev_y;
        for c in &b.cells {
            let wx = (c.gx as f32 + 0.5) * CELL_SIZE;
            let wz = (c.gz as f32 + 0.5) * CELL_SIZE;
            let f = Frame::new(wx, 0.0, wz, 0.0, 1.0);
            if st.kind == "porch" {
                let under = ((b.base_y - b.min_ground_y) + 0.75).max(0.5);
                f.box3(s, 0.0, -under, 0.0, CELL_SIZE, elev + under, CELL_SIZE, palette::SMOKE, 55.0);
                f.box3(s, 0.0, 0.0, 0.0, CELL_SIZE, elev, CELL_SIZE, palette::WOOD, 57.0);
                f.box3_l(s, 0.0, story_h - 0.22, 0.0, CELL_SIZE + 0.24, 0.22, CELL_SIZE + 0.24, palette::SLATE, 13.0, 2.0);
            } else if st.kind == "overhang" {
                let eff_fl = b.style.max_floors.max(2);
                f.box3(s, 0.0, 0.0, 0.0, CELL_SIZE, 0.06, CELL_SIZE, palette::ZINC, 11.0);
                f.box3(s, 0.0, story_h - 0.24, 0.0, CELL_SIZE + 0.10, 0.26, CELL_SIZE + 0.10, palette::SMOKE, 55.0);
                f.box3(s, 0.0, story_h - 0.28, 0.0, 0.65, 0.04, 0.65, palette::GOLD, 74.0);
                f.box3_l(s, 0.0, eff_fl as f32 * story_h, 0.0, CELL_SIZE + 0.18, 0.24, CELL_SIZE + 0.18, palette::TAR, 13.0, 2.0);
            } else {
                // Elevated steel gangway deck
                f.box3(s, 0.0, elev - 0.24, 0.0, CELL_SIZE, 0.24, CELL_SIZE, palette::IRON, 3.0);
                f.box3(s, 0.0, elev, 0.0, CELL_SIZE - 0.06, 0.06, CELL_SIZE - 0.06, palette::SLATE, 56.0);
            }
        }
        let col_h = if st.kind == "gangway" {
            elev
        } else {
            story_h - 0.22
        };
        for p in &st.pillars {
            let pw = local_to_world_xf(&b.xform, p.wx, p.wz);
            let p_drop = ((b.base_y - terrain.height(pw[0], pw[1])) + 0.55).max(0.25);
            let pf = Frame::new(p.wx, 0.0, p.wz, 0.0, 1.0);
            pf.box3(s, 0.0, -p_drop, 0.0, 0.30, p_drop + 0.22, 0.30, palette::SMOKE, 55.0);
            pf.box3(s, 0.0, 0.22, 0.0, 0.18, (col_h - 0.22).max(0.2), 0.18, if st.kind == "gangway" { palette::IRON } else { palette::CHALK }, 13.0);
        }
        for e in &b.edges {
            if e.touches_building {
                continue;
            }
            let theta = (e.dir.dx as f32).atan2(e.dir.dz as f32);
            let f = Frame::new(e.wx, 0.0, e.wz, theta, 1.0);
            if st.kind == "overhang" {
                let eff_fl = b.style.max_floors.max(2);
                f.box3(s, 0.0, story_h - 0.36, -0.02, CELL_SIZE + 0.14, 0.28, 0.32, palette::IRON, 3.0);
                for fl in 1..eff_fl {
                    let by = fl as f32 * story_h;
                    f.box3(s, 0.0, by, -0.14, CELL_SIZE, 1.0, 0.28, wall_rgb, wall_mat);
                    f.box3(s, 0.0, by + 2.52, -0.14, CELL_SIZE, story_h - 2.52, 0.28, wall_rgb, wall_mat);
                    f.box3(s, -1.14, by + 1.0, -0.14, 0.72, 1.52, 0.28, wall_rgb, wall_mat);
                    f.box3(s, 1.14, by + 1.0, -0.14, 0.72, 1.52, 0.28, wall_rgb, wall_mat);
                    f.box3(s, 0.0, by + 1.05, -0.04, 1.46, 1.42, 0.08, palette::GLASS, 59.0);
                }
            } else if e.has_railing {
                let ry = if st.kind == "gangway" { elev + 0.06 } else { elev };
                f.box3(s, 0.0, ry + 0.96, -0.04, CELL_SIZE, 0.08, 0.08, if st.kind == "gangway" { palette::GOLD } else { palette::CHALK }, 13.0);
                f.box3(s, 0.0, ry + 0.48, -0.04, CELL_SIZE, 0.06, 0.06, palette::IRON, 3.0);
                // M17: Vertical steel stanchion balusters + kick-plate toe-board so gangway rails never float!
                f.box3(s, 0.0, ry + 0.02, -0.04, CELL_SIZE, 0.14, 0.05, palette::SLATE, 3.0);
                for &ux in &[-1.38f32, -0.46, 0.46, 1.38] {
                    f.box3(s, ux, ry, -0.04, 0.065, 0.98, 0.065, palette::TAR, 3.0);
                }
            }
        }
        transform_verts_range(&mut s.verts[start_v..], &b.xform, b.base_y);
        return;
    }

    // 1. Interior floors, ceilings & VARIED room-specific 3D ceiling fixtures + interior lamps!
    if !b.spec.non_accessible {
        let is_church = b.spec.id == "church";
        let is_arcade_video = matches!(b.spec.id, "video_store" | "arcade" | "launderette");
        let is_diner_pub = matches!(b.spec.id, "diner" | "restaurant" | "bar" | "cafe");
        let is_residential = matches!(b.spec.id, "house" | "terrace" | "studio_apartment" | "hotel" | "cottage");
        let is_ind = b.spec.industrial;

        for (ci, c) in b.cells.iter().enumerate() {
            let wx = (c.gx as f32 + 0.5) * CELL_SIZE;
            let wz = (c.gz as f32 + 0.5) * CELL_SIZE;
            let (fl_col, fl_mat) = room_floor_color(&c.room_type);
            let f = Frame::new(wx, 0.0, wz, 0.0, 1.0);
            f.box3(s, 0.0, 0.0, 0.0, CELL_SIZE, crate::footprint::FLOOR, CELL_SIZE, fl_col, fl_mat);
            let ceil_slab_col = if is_ind {
                [0.58, 0.62, 0.66]
            } else if is_church {
                [0.44, 0.34, 0.25]
            } else {
                [0.84, 0.82, 0.76]
            };
            let is_stair_cell = crate::circulation::stair_cell(b) == Some((c.gx, c.gz));
            // M12: Compute exact flush interior ceiling extents (flush on interior seams, inset 0.12m only at exterior walls!)
            let ext_w = !b.cell_keys.contains(&format!("{},{}", c.gx - 1, c.gz));
            let ext_e = !b.cell_keys.contains(&format!("{},{}", c.gx + 1, c.gz));
            let ext_n = !b.cell_keys.contains(&format!("{},{}", c.gx, c.gz - 1));
            let ext_s = !b.cell_keys.contains(&format!("{},{}", c.gx, c.gz + 1));
            let cx0 = -CELL_SIZE * 0.5 + if ext_w { 0.12 } else { 0.0 };
            let cx1 = CELL_SIZE * 0.5 - if ext_e { 0.12 } else { 0.0 };
            let cz0 = -CELL_SIZE * 0.5 + if ext_n { 0.12 } else { 0.0 };
            let cz1 = CELL_SIZE * 0.5 - if ext_s { 0.12 } else { 0.0 };
            let cw = (cx1 - cx0).max(0.5);
            let cd = (cz1 - cz0).max(0.5);
            let cox = (cx0 + cx1) * 0.5;
            let coz = (cz0 + cz1) * 0.5;

            for fl in 1..c.floors {
                if let Some(stair)=b.stairs.filter(|_|is_stair_cell) {
                    // The landing returns to the adjacent bay. Frame the hole on
                    // four sides with a continuous lip, leaving both flights open.
                    let yaw=stair.front.x.atan2(stair.front.y);
                    let sf=Frame::new(wx,fl as f32*story_h-0.14,wz,yaw,2.);
                    let trim=if is_ind {palette::IRON}else{palette::WOOD};
                    for side in [-1.,1.] {
                        sf.box3(s,side*1.29,0.,0.,0.42,0.14,3.,ceil_slab_col,55.);
                        sf.box3(s,0.,0.,side*1.34,2.16,0.14,0.32,ceil_slab_col,55.);
                        sf.box3(s,side*1.105,-0.05,0.,0.05,0.18,2.36,trim,57.);
                    }
                } else {
                    f.box3_l(s, cox, fl as f32 * story_h - 0.14, coz, cw, 0.14, cd, ceil_slab_col, 55.0, 2.0);
                }
            }

            // M11: Never hang a ceiling lamp inside the reserved stairwell opening!
            if is_stair_cell {
                continue;
            }

            // Room-appropriate 3D ceiling light fixture (layer 1 when hanging low in rooms, layer 2 for ceiling mount!)
            let ceil_y = story_h - 0.16;
            let rt = c.room_type.as_str();
            if rt=="concourse" {
                let lengthwise=b.bounds.d>=b.bounds.w;
                let centre=if lengthwise {wx-b.bounds.cx}else{wz-b.bounds.cz};
                if centre.abs()<1.51 {
                    let panel=f.local(0.,ceil_y,0.,if lengthwise{0.}else{PI*0.5},2.);
                    panel.box3(s,0.,-0.05,0.,1.68,0.14,1.23,palette::INK,3.);
                    panel.box3(s,0.,-0.066,0.,1.48,0.02,1.05,[0.34,0.78,1.],83.);
                    for k in -2..=2{
                        panel.box3(s,0.,-0.071,k as f32*0.171,1.48,0.01,0.018,palette::SLATE,3.);
                    }
                    for x in [-0.38,0.,0.38]{
                        panel.box3(s,x,-0.073,0.,0.018,0.01,1.06,palette::SLATE,3.);
                    }
                }
                for sign in [-1.,1.] {
                    let strip=f.local(0.,ceil_y,0.,if lengthwise{0.}else{PI*0.5},2.);
                    strip.box3(s,sign*1.39,-0.014,0.,0.045,0.12,3.,palette::SLATE,3.);
                }
            } else if is_church || rt == "nave" || rt == "sanctuary" {
                // Hanging wrought-iron 6-lamp ring chandelier on steel suspension rod!
                if ci % 2 == 0 {
                    let drop = (story_h * 0.28).clamp(0.85, 1.55);
                    let hy = ceil_y - drop;
                    f.cyl(s, 0.0, hy + 0.06, 0.0, 0.035, drop, palette::TAR, 3.0, 6, 0.035, 2.0);
                    f.cyl(s, 0.0, hy, 0.0, 0.72, 0.07, palette::IRON, 3.0, 10, 0.72, 2.0);
                    for k in 0..6 {
                        let ang = k as f32 * std::f32::consts::TAU / 6.0;
                        let lx = ang.cos() * 0.64;
                        let lz = ang.sin() * 0.64;
                        f.cyl(s, lx, hy + 0.06, lz, 0.045, 0.14, palette::CHALK, 13.0, 6, 0.04, 2.0);
                        f.cyl(s, lx, hy + 0.19, lz, 0.048, 0.09, [1.0, 0.78, 0.34], 74.0, 6, 0.025, 2.0);
                    }
                }
            } else if is_ind || matches!(rt, "workshop" | "loading_bay" | "garage" | "warehouse" | "factory") {
                // Suspended industrial enamel high-bay dome pendant lamp with warm sodium/halogen core!
                let drop = (story_h * 0.20).clamp(0.48, 1.05);
                let hy = ceil_y - drop;
                f.cyl(s, 0.0, hy + 0.22, 0.0, 0.03, drop - 0.18, palette::TAR, 3.0, 6, 0.03, 2.0);
                f.cyl(s, 0.0, hy, 0.0, 0.36, 0.22, [0.16, 0.26, 0.24], 3.0, 8, 0.10, 2.0);
                let bulb_col = if ci % 3 == 0 { [0.95, 0.90, 0.72] } else { [1.0, 0.76, 0.36] };
                f.cyl(s, 0.0, hy - 0.08, 0.0, 0.15, 0.11, bulb_col, 74.0, 6, 0.09, 2.0);
            } else if is_diner_pub || matches!(rt, "dining" | "bar" | "cafe") {
                // Retro 80s Diner brass pendant globe + warm neon ceiling cove bar!
                let drop = 0.56f32;
                let hy = ceil_y - drop;
                f.cyl(s, 0.0, hy + 0.18, 0.0, 0.025, drop - 0.15, palette::GOLD, 3.0, 6, 0.025, 2.0);
                f.cyl(s, 0.0, hy + 0.12, 0.0, 0.28, 0.12, palette::OXIDE, 3.0, 8, 0.09, 2.0);
                f.cyl(s, 0.0, hy - 0.05, 0.0, 0.18, 0.18, [1.0, 0.84, 0.48], 74.0, 8, 0.14, 2.0);
                if ci % 2 == 1 {
                    f.box3_l(s, 0.0, ceil_y - 0.10, 0.0, 1.85, 0.05, 0.08, [1.0, 0.38, 0.62], 74.0, 2.0);
                }
            } else if is_arcade_video || matches!(rt, "shopfront" | "showroom" | "arcade" | "laundry") {
                // 1980s Twin-Tube Recessed Fluorescent Louvered Troffer + retro cyan/magenta shop accent!
                f.box3_l(s, 0.0, ceil_y - 0.08, 0.0, 1.55, 0.08, 0.48, palette::ZINC, 3.0, 2.0);
                let tube_col = if b.spec.id == "arcade" && ci % 2 == 1 {
                    [1.0, 0.32, 0.68]
                } else if is_arcade_video && ci % 2 == 0 {
                    [0.54, 0.94, 1.0]
                } else {
                    [0.92, 0.96, 1.0]
                };
                f.box3_l(s, 0.0, ceil_y - 0.12, -0.10, 1.42, 0.045, 0.09, tube_col, 77.0, 2.0);
                f.box3_l(s, 0.0, ceil_y - 0.12, 0.10, 1.42, 0.045, 0.09, tube_col, 77.0, 2.0);
            } else if is_residential || matches!(rt, "living" | "bedroom" | "studio" | "hotel_room") {
                // Warm Domestic Drum Fabric Pendant Shade on brass ceiling rose!
                let drop = 0.42f32;
                let hy = ceil_y - drop;
                f.cyl(s, 0.0, ceil_y - 0.04, 0.0, 0.11, 0.05, palette::GOLD, 3.0, 6, 0.11, 2.0);
                f.cyl(s, 0.0, hy + 0.18, 0.0, 0.018, drop - 0.18, palette::TAR, 3.0, 5, 0.018, 2.0);
                let shade_col = if ci % 2 == 0 { [0.95, 0.86, 0.66] } else { [0.90, 0.72, 0.56] };
                f.cyl(s, 0.0, hy, 0.0, 0.28, 0.24, shade_col, 13.0, 8, 0.23, 2.0);
                f.cyl(s, 0.0, hy - 0.02, 0.0, 0.16, 0.14, [1.0, 0.84, 0.52], 74.0, 6, 0.14, 2.0);
            } else if matches!(rt, "storage" | "backroom" | "hallway" | "utility" | "corridor") {
                // Compact Caged Cast-Iron Bulkhead Lamp!
                f.box3_l(s, 0.0, ceil_y - 0.07, 0.0, 0.34, 0.07, 0.22, palette::TAR, 3.0, 2.0);
                f.box3_l(s, 0.0, ceil_y - 0.14, 0.0, 0.24, 0.08, 0.15, [1.0, 0.78, 0.40], 74.0, 2.0);
            } else {
                // Classic Twin-Tube Box Batten Fluorescent Strip (clinics, offices, kitchens, libraries)
                f.box3_l(s, 0.0, ceil_y - 0.08, 0.0, 1.48, 0.07, 0.24, palette::SLATE, 3.0, 2.0);
                f.box3_l(s, 0.0, ceil_y - 0.12, 0.0, 1.36, 0.045, 0.14, [0.94, 0.96, 0.90], 77.0, 2.0);
            }
        }

        // Interior Wall Sconces mounted neatly along solid interior walls (gives rich warm wall-wash lighting!)
        for (ei, e) in b.edges.iter().enumerate() {
            if b.spec.id=="relay_hall" {break}
            if e.has_door || e.module == "roller_shutter" || matches!(e.module,"wall_window"|"shopfront_window"|"chapel_arch"|"factory_window") || ei % 3 != 0 {
                continue;
            }
            let theta = (e.dir.dx as f32).atan2(e.dir.dz as f32);
            let f = Frame::new(e.wx, 0.0, e.wz, theta, 1.0);
            // Mounted on the INNER face (-Z in edge frame, recessed past wall thickness -0.30) at y = 2.15m!
            let sconce_col = if is_arcade_video {
                [0.52, 0.92, 1.0]
            } else {
                [1.0, 0.80, 0.44]
            };
            f.box3(s, 0.0, 2.10, -0.32, 0.14, 0.22, 0.10, palette::IRON, 3.0);
            f.box3(s, 0.0, 2.18, -0.39, 0.16, 0.18, 0.12, sconce_col, 74.0);
        }

        // Desk lamps share the surfaces reserved by the furniture solver.
        let mut lamps_placed = 0usize;
        for (pi, ip) in b.interior_props.iter().enumerate() {
            if lamps_placed >= 4 {
                break;
            }
            let is_surface = ip.asset_id == "desk" && ip.room != "dining_floor";
            if is_surface && pi % 2 == 0 {
                // M13: Place desk lamp on the desk's LEFT-REAR corner in desk-local rotated coords
                // so tabletop loot on the opposite RIGHT wing (`u = +0.34m`) NEVER interpenetrates!
                let lp = crate::wfc_solver::world_to_local_xf(&b.xform, ip.wx, ip.wz);
                let top_y = ip.y + ip.bounds[1] * ip.scale;
                let lyaw = ip.angle - b.xform.angle;
                let off_u = -(ip.bounds[0] * ip.scale * 0.28).clamp(0.28, 0.44);
                let off_v = -(ip.bounds[2] * ip.scale * 0.14).clamp(0.06, 0.14);
                let lx = lp[0] + off_u * lyaw.cos() + off_v * lyaw.sin();
                let lz = lp[1] - off_u * lyaw.sin() + off_v * lyaw.cos();
                let lf = Frame::new(lx, top_y, lz, lyaw, 1.0);
                // Retro 80s Banker's / Brass Desk Lamp (weighted base + stem + glowing green/amber shade!)
                lf.cyl(s, 0.0, 0.0, 0.0, 0.09, 0.04, palette::GOLD, 3.0, 6, 0.07, 1.0);
                lf.cyl(s, 0.0, 0.04, 0.0, 0.022, 0.30, palette::GOLD, 3.0, 6, 0.018, 1.0);
                let shade = if is_residential || is_diner_pub {
                    [1.0, 0.80, 0.42]
                } else {
                    [0.34, 0.94, 0.64]
                };
                lf.cyl(s, 0.0, 0.30, 0.0, 0.14, 0.14, shade, 74.0, 8, 0.08, 1.0);
                lamps_placed += 1;
            }
        }

    }

    // 2. Exterior WFC Facade Walls + Architectural Sloped-Terrain Foundation Plinth, Basement Vents & Entrance Steps!
    let wall_t = crate::footprint::SHELL;
    let plinth_col = if b.spec.industrial { palette::SMOKE } else { tint(palette::SMOKE, 0.88) };
    let plinth_depth = ((b.base_y - b.min_ground_y) + 1.05).max(0.85);
    for e in &b.edges {
        let h_tot = e.floors as f32 * story_h;
        let theta = (e.dir.dx as f32).atan2(e.dir.dz as f32);
        let f = Frame::new(e.wx, 0.0, e.wz, theta, 1.0);
        // Rusticated stone/concrete foundation underbuild wall extending deeply into the hillside!
        f.box3(s, 0.0, -plinth_depth, -wall_t * 0.5 + 0.03, CELL_SIZE + 0.06, plinth_depth + 0.04, wall_t + 0.12, plinth_col, 55.0);
        // Dressed stone water-table damp-proof coping band right along ground floor datum
        f.box3(s, 0.0, -0.06, -wall_t * 0.5 + 0.06, CELL_SIZE + 0.08, 0.11, wall_t + 0.16, palette::ZINC, 55.0);

        // Compute exact local slope drop outside this edge for semi-basement windows / entrance stairs / vehicle ramps!
        let out_w = local_to_world_xf(&b.xform, e.wx + e.dir.dx as f32 * 1.1, e.wz + e.dir.dz as f32 * 1.1);
        let ground_out = terrain.macro_height(out_w[0], out_w[1]);
        let local_drop = (b.base_y - ground_out).max(0.0);

        if local_drop >= 1.05 && !e.has_door && e.module != "roller_shutter" && !e.is_party {
            // British hillside semi-basement coal-cellar grille / recessed iron-barred basement window!
            let by = -0.82;
            f.box3(s, 0.0, by, 0.06, 1.24, 0.52, 0.10, palette::INK, 59.0);
            f.box3(s, 0.0, by + 0.50, 0.09, 1.38, 0.10, 0.16, palette::CHALK, 55.0);
            f.box3(s, 0.0, by - 0.08, 0.09, 1.36, 0.09, 0.16, palette::ZINC, 55.0);
            for bx in [-0.42f32, -0.14, 0.14, 0.42] {
                f.box3(s, bx, by, 0.10, 0.04, 0.50, 0.04, palette::IRON, 3.0);
            }
        }
        if e.has_door && local_drop > 0.14 {
            // Compact Concrete/Stone Entrance Stoop Landing + Step Flight + Handrails (hugs facade without blocking sidewalks!)
            let dw = (e.door_width + 0.36).min(CELL_SIZE - 0.16);
            let land_d = 0.56;
            let n_steps = ((local_drop / 0.19).ceil() as usize).clamp(1, 8);
            let step_h = local_drop / n_steps as f32;
            let tread = 0.24f32;
            // Solid top stoop landing
            f.box3(s, 0.0, -(local_drop + 0.45), land_d * 0.5, dw, local_drop + 0.48, land_d, palette::SMOKE, 55.0);
            f.box3(s, 0.0, 0.0, land_d * 0.5, dw + 0.06, 0.06, land_d + 0.04, palette::ZINC, 13.0);
            // Solid step treads descending cleanly into sloped sidewalk/terrain
            for si in 0..n_steps {
                let top_y = -(si as f32 + 1.0) * step_h;
                let bot_y = -(local_drop + 0.48);
                let sz = land_d + (si as f32 + 0.5) * tread;
                f.box3(s, 0.0, bot_y, sz, dw - 0.06, (top_y - bot_y).max(0.08), tread + 0.02, palette::ZINC, 55.0);
            }
            // Flanking masonry cheek walls + dark wrought-iron tubular handrails + M17 level bottom landing pad!
            let flight_d = land_d + n_steps as f32 * tread;
            f.box3(s, 0.0, -(local_drop + 0.56), flight_d + 0.32, dw + 0.16, 0.58, 0.66, palette::SMOKE, 55.0);
            f.box3(s, 0.0, -local_drop - 0.01, flight_d + 0.32, dw + 0.20, 0.05, 0.70, palette::ZINC, 13.0);
            for side in [-1.0f32, 1.0f32] {
                let cx = side * (dw * 0.5 + 0.06);
                f.box3(s, cx, -(local_drop + 0.45), land_d * 0.5, 0.14, local_drop + 0.55, land_d, plinth_col, 55.0);
                // Top & bottom handrail stanchions anchored cleanly onto cheek wall + landing pad
                f.box3(s, cx, 0.04, 0.16, 0.055, 0.92, 0.055, palette::TAR, 3.0);
                f.box3(s, cx, -local_drop, flight_d - 0.04, 0.055, 0.92, 0.055, palette::TAR, 3.0);
                let r_a = f.pt(cx, 0.94, 0.16);
                let r_b = f.pt(cx, -local_drop + 0.92, flight_d - 0.04);
                s.quad(
                    [r_a[0] - 0.03, r_a[1], r_a[2]],
                    [r_a[0] + 0.03, r_a[1], r_a[2]],
                    [r_b[0] + 0.03, r_b[1], r_b[2]],
                    [r_b[0] - 0.03, r_b[1], r_b[2]],
                    palette::IRON,
                    3.0,
                    1.0,
                    None,
                );
            }
        } else if e.module == "roller_shutter" && local_drop > 0.10 {
            // Graded Concrete Vehicle Ramp for Industrial Garages & Workshops on Slopes!
            let rw = CELL_SIZE - 0.36;
            let rlen = (local_drop * 3.4).clamp(1.6, 3.8);
            let bot = -(local_drop + 0.35);
            let p00 = f.pt(-rw * 0.5, 0.04, 0.0);
            let p10 = f.pt(rw * 0.5, 0.04, 0.0);
            let p11 = f.pt(rw * 0.5, -local_drop - 0.04, rlen);
            let p01 = f.pt(-rw * 0.5, -local_drop - 0.04, rlen);
            let b00 = f.pt(-rw * 0.5, bot, 0.0);
            let b10 = f.pt(rw * 0.5, bot, 0.0);
            let b11 = f.pt(rw * 0.5, bot, rlen);
            let b01 = f.pt(-rw * 0.5, bot, rlen);
            s.quad(p00, p10, p11, p01, palette::SMOKE, 55.0, 1.0, None);
            s.quad(b00, p00, p01, b01, palette::ZINC, 55.0, 1.0, None);
            s.quad(p10, b10, b11, p11, palette::ZINC, 55.0, 1.0, None);
            // Yellow hazard curb strips flanking ramp edges
            for side in [-1.0f32, 1.0f32] {
                let sx = side * (rw * 0.5 - 0.08);
                let q0 = f.pt(sx - 0.06, 0.06, 0.0);
                let q1 = f.pt(sx + 0.06, 0.06, 0.0);
                let q2 = f.pt(sx + 0.06, -local_drop - 0.02, rlen);
                let q3 = f.pt(sx - 0.06, -local_drop - 0.02, rlen);
                s.quad(q0, q1, q2, q3, palette::GOLD, 13.0, 1.0, None);
            }
        }
        // M12: Micro-inset E/W walls (`e.dir.dx != 0`) by 0.008m inside `wall_t` so perpendicular exterior corner cubes NEVER Z-fight!
        let corner_eps = if e.dir.dx != 0 { 0.008 } else { 0.0 };
        let solid = |s: &mut MeshStream, u: f32, y0: f32, w: f32, h: f32, col: [f32; 3], mat: f32| {
            if w >= 0.04 && h >= 0.04 {
                f.box3(s, u, y0, -wall_t * 0.5 + corner_eps * 0.5, w, h, wall_t - corner_eps, col, mat);
            }
        };

        if e.module == "party_wall" {
            solid(s, 0.0, 0.0, CELL_SIZE, h_tot, tint(wall_rgb, 0.85), wall_mat);
        } else if e.has_door {
            let dw = e.door_width;
            // Calibrated to 5'6"-6'0" (1.68-1.83m) character height: 2.14m residential, 2.28m shopfront, 2.65m industrial!
            let dh=crate::footprint::door_height(b,e);
            let side = (CELL_SIZE - dw) * 0.5;
            solid(s, -(dw * 0.5 + side * 0.5), 0.0, side, story_h, wall_rgb, wall_mat);
            solid(s, dw * 0.5 + side * 0.5, 0.0, side, story_h, wall_rgb, wall_mat);
            solid(s, 0.0, dh, dw, story_h - dh, wall_rgb, wall_mat);
            for sx in [-1.0f32, 1.0f32] {
                f.box3(s, sx * (dw * 0.5 + 0.06), 0.0, 0.0, 0.12, dh, 0.36, trim_rgb, 13.0);
            }
            f.box3(s, 0.0, dh, 0.12, dw + 0.38, 0.18, 0.55, palette::TAR, 13.0);
            let glow = paint_rgb(&b.style.sign_tone);
            f.box3(s, 0.0, dh + 0.03, 0.39, dw * 0.72, 0.08, 0.06, glow, 74.0);
            if e.module == "chapel_porch" {
                let pd = 1.48;
                let pw = 2.75;
                f.box3(s, 0.0, 0.0, pd * 0.5, pw, 0.24, pd, palette::SMOKE, 55.0);
                // Welcoming stone threshold front step onto chapel porch
                f.box3(s, 0.0, 0.0, pd + 0.18, pw - 0.20, 0.12, 0.36, palette::ZINC, 55.0);
                for sx in [-1.0f32, 1.0f32] {
                    f.box3(s, sx * (pw * 0.5 - 0.14), 0.24, pd - 0.14, 0.18, 2.62, 0.18, palette::WOOD, 57.0);
                }
                f.box3_l(s, 0.0, 2.84, pd * 0.5, pw + 0.20, 0.22, pd + 0.20, palette::SLATE, 13.0, 2.0);
            } else if e.has_canopy {
                f.box3(s, 0.0, 2.88, 0.62, CELL_SIZE - 0.10, 0.18, 1.24, trim_rgb, 13.0);
            }
            if e.has_sign {
                // Put the marquee on the canopy fascia so it is legible
                // from directly below the eaves as well as across the road.
                let sign_frame=f.local(0.,0.,if e.has_canopy{1.10}else{0.},0.,1.);
                let by=if e.has_canopy {2.97}else{2.93};
                let tone=match b.style.sign_tone.as_str() {
                    "rose"=>[1.,0.105,0.365],"mint"=>[0.16,0.99,0.81],
                    "gold"=>[1.,0.605,0.19],"blue"=>[0.19,0.64,1.],_=>glow,
                };
                // Slim sign tray fastened to the lintel and a double-sided
                // projecting blade on two steel outriggers.
                sign_frame.box3(s,0.,by-0.286,0.11,2.86,0.572,0.24,palette::INK,3.);
                sign_frame.box3(s,0.,by-0.284,0.234,2.80,0.023,0.012,tone,74.);
                lightbox_text(s,sign_frame,&b.style.sign_text,by,0.238,tone);
                if b.spec.shopfront {
                    for y in [by+0.23,by+0.84] {
                        f.box3(s,1.33,y,0.42,0.085,0.075,0.84,palette::IRON,3.);
                    }
                    f.box3(s,1.33,by+0.05,0.89,0.16,1.02,0.77,palette::INK,3.);
                    f.box3(s,1.33,by+0.11,0.89,0.18,0.90,0.645,tone,74.);
                }
            }
            if b.spec.id=="relay_hall" && e.dir.dz<=0 && e.dir.dx<=0 {
                // The circular neon frame sits on the reveal, outside the
                // walking envelope of the opening.
                for k in 0..40{
                    let point=|i:usize,r:f32| {
                        let a=i as f32*PI/20.;
                        f.pt(r*a.cos(),1.62+r*a.sin(),-0.326)
                    };
                    s.quad(point(k,1.46),point(k,1.515),point(k+1,1.515),point(k+1,1.46),[0.09,0.92,1.],74.,1.,None);
                }
            }
        } else if e.module=="concourse_tile" {
            solid(s,0.,0.,CELL_SIZE,h_tot,[0.38,0.41,0.52],82.);
            f.box3(s,0.,0.06,-0.298,3.,0.15,0.052,palette::SLATE,3.);
            // Narrow service raceway on the rear of the tiled arcade. Use
            // the same head height and an unbroken run through each bay.
            if e.dir.dx!=0 && b.bounds.d>=b.bounds.w || e.dir.dz!=0 && b.bounds.w>b.bounds.d {
                f.box3(s,0.,2.91,0.084,3.,0.20,0.18,palette::SLATE,3.);
                f.box3(s,0.,2.95,0.19,2.89,0.058,0.054,[0.07,0.83,1.],74.);
                f.box3(s,0.,0.07,0.036,3.,0.35,0.10,palette::IRON,3.);
                if (e.gx+e.gz).rem_euclid(4)==1{
                    f.box3(s,0.,1.79,0.068,2.42,0.59,0.16,palette::INK,3.);
                    lightbox_text(s,f,&b.style.sign_text,2.08,0.155,[1.,0.11,0.35]);
                }
            }
            if (e.gx+e.gz).rem_euclid(2)==0 {
                f.box3(s,1.22,1.19,-0.315,0.21,1.88,0.095,palette::INK,3.);
                f.box3(s,1.22,1.28,-0.377,0.082,1.70,0.04,[1.,0.048,0.24],74.);
            }
        } else if e.module=="concourse_glass" {
            solid(s,0.,0.,CELL_SIZE,0.35,palette::SLATE,82.);
            solid(s,0.,story_h-0.55,CELL_SIZE,0.55,palette::SLATE,82.);
            for sign in [-1.,1.] {
                solid(s,sign*1.43,0.35,0.14,story_h-0.9,palette::INK,3.);
            }
            for y in [0.35,story_h-0.65] {
                f.box3(s,0.,y,-0.16,3.,0.10,0.35,palette::IRON,3.);
            }
            f.box3(s,0.,story_h-0.46,-0.302,2.70,0.031,0.032,[0.92,0.064,0.33],74.);
        } else if e.module == "shopfront_window" {
            // M12: Outer shopfront fascia dado (`0.14m`, corner-trimmed) + clean interior plaster inner wall -> ZERO red interior Z-fighting!
            f.box3(s, 0.0, 0.0, -0.070, CELL_SIZE - 0.08, 0.72, 0.14, tint(trim_rgb, 0.8), 54.0);
            f.box3(s, 0.0, 0.0, -0.215, CELL_SIZE - 0.34, 0.72, 0.13, wall_rgb, wall_mat);
            solid(s, 0.0, 2.75, CELL_SIZE, story_h - 2.75, wall_rgb, wall_mat);
            solid(s, -CELL_SIZE * 0.45, 0.72, 0.30, 2.03, wall_rgb, wall_mat);
            solid(s, CELL_SIZE * 0.45, 0.72, 0.30, 2.03, wall_rgb, wall_mat);
            f.box3(s, 0.0, 0.72, -0.06, CELL_SIZE - 0.56, 2.03, 0.08, palette::GLASS, 59.0);
            f.box3(s, 0.0, 0.72, 0.02, 0.09, 2.03, 0.12, palette::TAR, 13.0);
            // M12: Interior shopfront sill ledge
            f.box3(s, 0.0, 0.68, -wall_t - 0.02, CELL_SIZE - 0.44, 0.07, 0.12, palette::WOOD, 57.0);
            if e.has_awning {
                let aw_d = if b.spec.verandah { 1.50 } else { 1.02 };
                let aw_y = (2.78f32).max(2.72 + (local_drop * 0.15).min(0.24));
                f.box3(s, 0.0, aw_y, aw_d * 0.5, CELL_SIZE - 0.12, 0.14, aw_d, trim_rgb, 13.0);
                f.box3(s, 0.0, aw_y - 0.14, aw_d - 0.03, CELL_SIZE - 0.12, 0.18, 0.06, palette::CREAM, 13.0);
                if b.spec.verandah {
                    for sx in [-1.0f32, 1.0f32] {
                        f.box3(s, sx * (CELL_SIZE * 0.5 - 0.16), 0.0, aw_d - 0.14, 0.14, aw_y, 0.14, palette::IRON, 3.0);
                    }
                }
            }
        } else if e.module == "roller_shutter" {
            solid(s, -CELL_SIZE * 0.44, 0.0, 0.36, story_h, wall_rgb, wall_mat);
            solid(s, CELL_SIZE * 0.44, 0.0, 0.36, story_h, wall_rgb, wall_mat);
            if b.spec.industrial && story_h >= 4.4 {
                let ch = 0.92;
                let cy = story_h - ch - 0.24;
                solid(s, 0.0, 3.05, CELL_SIZE, (cy - 3.05).max(0.05), wall_rgb, wall_mat);
                solid(s, 0.0, cy + ch, CELL_SIZE, story_h - (cy + ch), wall_rgb, wall_mat);
                let lit = ((e.gx * 5 + e.gz * 11).abs() % 3) != 0;
                f.box3(s, 0.0, cy + 0.04, -0.04, CELL_SIZE - 0.14, ch - 0.08, 0.08, if lit { palette::GOLD } else { palette::GLASS }, if lit { 74.0 } else { 59.0 });
                f.box3(s, 0.0, cy - 0.04, 0.05, CELL_SIZE, 0.08, 0.20, palette::IRON, 3.0);
            } else {
                solid(s, 0.0, 3.05, CELL_SIZE, story_h - 3.05, wall_rgb, wall_mat);
            }
            // The shutter is open in both navigation and the room graph. Keep
            // the slats above head height and the rails on the outside jambs.
            f.box3(s, 0.0, 2.66, -0.04, CELL_SIZE - 0.70, 0.39, 0.14, trim_rgb, 56.0);
            f.box3(s, 0.0, 2.62, -0.04, CELL_SIZE - 0.72, 0.05, 0.17, palette::IRON, 3.0);
            for side in [-1.0,1.0] {
                f.box3(s, side*1.20, 0.05, 0.04, 0.11, 2.9, 0.12, palette::SLATE, 3.0);
                for k in [0.,1.,2.] {
                    f.box3(s,side*1.20,0.18+k*0.24,0.11,0.11,0.10,0.03,palette::GOLD,13.0);
                }
            }
            f.box3(s, 0.0, 2.95, 0.16, CELL_SIZE - 0.52, 0.24, 0.38, palette::SLATE, 13.0);
            f.box3(s, 0.0, 3.02, 0.36, 1.1, 0.09, 0.07, palette::GOLD, 74.0);
        } else if e.module == "factory_window" {
            let wh = (story_h * 0.24).clamp(0.86, 1.16);
            let wy = (story_h - wh - 0.24).max(2.15);
            // M12: Keep 0.24m masonry corner piers at BOTH ends of clerestory windows so yellow glass never leaks through perpendicular wall corners!
            let ww = CELL_SIZE - 0.48;
            solid(s, 0.0, 0.0, CELL_SIZE, wy, wall_rgb, wall_mat);
            solid(s, 0.0, wy + wh, CELL_SIZE, story_h - (wy + wh), wall_rgb, wall_mat);
            solid(s, -(CELL_SIZE * 0.5 - 0.12), wy, 0.24, wh, wall_rgb, wall_mat);
            solid(s, CELL_SIZE * 0.5 - 0.12, wy, 0.24, wh, wall_rgb, wall_mat);
            let lit = ((e.gx * 7 + e.gz * 13).abs() % 3) != 0;
            f.box3(s, 0.0, wy + 0.04, -0.04, ww, wh - 0.08, 0.08, if lit { palette::GOLD } else { palette::GLASS }, if lit { 74.0 } else { 59.0 });
            f.box3(s, 0.0, wy - 0.05, 0.05, CELL_SIZE - 0.06, 0.09, 0.22, palette::IRON, 3.0);
            f.box3(s, 0.0, wy + wh, 0.05, CELL_SIZE - 0.06, 0.09, 0.22, palette::TAR, 3.0);
            for mx in [-0.88, -0.44, 0.0, 0.44, 0.88] {
                f.box3(s, mx, wy, 0.02, 0.055, wh, 0.10, palette::TAR, 3.0);
            }
        } else if e.module == "chapel_arch" {
            // Gothic recessed lancet stained-glass window with stone sill, arch surround & dark leaded iron mullions!
            solid(s, 0.0, 0.0, CELL_SIZE, 1.15, wall_rgb, wall_mat);
            solid(s, 0.0, 3.45, CELL_SIZE, story_h - 3.45, wall_rgb, wall_mat);
            for sx in [-1.0f32, 1.0f32] {
                solid(s, sx * 1.05, 1.15, 0.90, 2.30, wall_rgb, wall_mat);
            }
            // Deep moody leaded stained glass (amber/crimson/cobalt alternating by cell, never flat blinding pink!)
            let pane_col = match ((e.gx + e.gz * 3).abs()) % 3 {
                0 => [0.58, 0.24, 0.38], // deep rose stained glass
                1 => [0.22, 0.38, 0.58], // gothic cobalt glass
                _ => [0.68, 0.46, 0.22], // warm amber glass
            };
            f.box3(s, 0.0, 1.18, -0.07, 1.14, 2.24, 0.06, pane_col, 59.0);
            // Stone projecting sill & Gothic lintel
            f.box3(s, 0.0, 1.08, 0.06, 1.38, 0.11, 0.22, palette::ZINC, 55.0);
            f.box3(s, 0.0, 3.44, 0.06, 1.38, 0.13, 0.22, palette::ZINC, 55.0);
            // Dark iron leaded mullions (vertical + 2 horizontal transoms)
            for mx in [-0.36f32, 0.0, 0.36] {
                f.box3(s, mx, 1.16, 0.01, 0.055, 2.28, 0.10, palette::TAR, 3.0);
            }
            for my in [1.92f32, 2.68] {
                f.box3(s, 0.0, my, 0.01, 1.18, 0.055, 0.10, palette::TAR, 3.0);
            }
        } else if e.module == "sealed_shutter" {
            solid(s, -CELL_SIZE * 0.44, 0.0, 0.36, story_h, wall_rgb, wall_mat);
            solid(s, CELL_SIZE * 0.44, 0.0, 0.36, story_h, wall_rgb, wall_mat);
            solid(s, 0.0, 2.75, CELL_SIZE, story_h - 2.75, wall_rgb, wall_mat);
            solid(s, 0.0, 0.0, CELL_SIZE, 0.20, palette::SMOKE, 55.0);
            f.box3(s, 0.0, 0.20, -0.04, CELL_SIZE - 0.68, 2.55, 0.14, tint(palette::SLATE, 0.92), 56.0);
            f.box3(s, 0.0, 2.75, 0.14, CELL_SIZE - 0.14, 0.46, 0.24, tint(trim_rgb, 0.78), 13.0);
        } else if e.module == "sealed_door" {
            let dw = 1.28;
            let dh = 2.38;
            let side = (CELL_SIZE - dw) * 0.5;
            solid(s, -(dw * 0.5 + side * 0.5), 0.0, side, story_h, wall_rgb, wall_mat);
            solid(s, dw * 0.5 + side * 0.5, 0.0, side, story_h, wall_rgb, wall_mat);
            solid(s, 0.0, dh, dw, story_h - dh, wall_rgb, wall_mat);
            f.box3(s, 0.0, 0.0, -0.08, dw, dh, 0.16, tint(if b.spec.industrial { palette::IRON } else { palette::WOOD }, 0.78), 57.0);
            f.box3(s, 0.0, dh, 0.06, dw + 0.28, 0.16, 0.22, palette::SMOKE, 55.0);
            f.box3(s, 0.0, 1.15, 0.04, dw + 0.08, 0.14, 0.06, palette::OCHRE, 57.0);
        } else if e.module == "blank_service" {
            solid(s, 0.0, 0.0, CELL_SIZE, story_h, wall_rgb, wall_mat);
        } else {
            let wy = 1.05;
            let wh = 1.48;
            let ww = 1.55;
            let side = (CELL_SIZE - ww) * 0.5;
            solid(s, 0.0, 0.0, CELL_SIZE, wy, wall_rgb, wall_mat);
            solid(s, 0.0, wy + wh, CELL_SIZE, story_h - (wy + wh), wall_rgb, wall_mat);
            solid(s, -(ww * 0.5 + side * 0.5), wy, side, wh, wall_rgb, wall_mat);
            solid(s, ww * 0.5 + side * 0.5, wy, side, wh, wall_rgb, wall_mat);
            let lit = ((e.gx * 7 + e.gz * 13).abs() & 3) == 1;
            f.box3(s, 0.0, wy + 0.06, -0.03, ww - 0.12, wh - 0.12, 0.08, if lit { palette::GOLD } else { palette::GLASS }, if lit { 74.0 } else { 59.0 });
            f.box3(s, 0.0, wy - 0.05, 0.06, ww + 0.14, 0.09, 0.20, palette::SMOKE, 13.0);
            // M12: Interior wooden/steel window sill & side jamb casings so interior windows look framed!
            let icase = if b.spec.industrial { palette::SLATE } else { palette::WOOD };
            f.box3(s, 0.0, wy - 0.04, -wall_t - 0.01, ww + 0.16, 0.07, 0.12, icase, 57.0);
            f.box3(s, 0.0, wy + wh - 0.02, -wall_t + 0.02, ww + 0.14, 0.07, 0.06, icase, 57.0);
            for sx in [-1.0f32, 1.0f32] {
                f.box3(s, sx * (ww * 0.5 + 0.03), wy, -wall_t + 0.02, 0.06, wh, 0.06, icase, 57.0);
            }
        }

        // Upper storeys
        for fl in 1..e.floors {
            let by = fl as f32 * story_h;
            // M17: Trim floor stringcourse slightly inward (`CELL_SIZE - 0.06`) so flush terrace cornices never Z-fight!
            f.box3(s, 0.0, by - 0.08, 0.05, CELL_SIZE - 0.06, 0.16, 0.15, palette::IRON, 3.0);
            if e.module == "party_wall" {
                solid(s, 0.0, by, CELL_SIZE, story_h, tint(wall_rgb, 0.85), wall_mat);
            } else if fl == 1 && e.has_gangway_door {
                // M17: Cut real framed upper-floor access doorway wherever an elevated steel gangway meets this facade!
                let dw = 1.48f32;
                let dh = (story_h - 0.45).min(2.26);
                let side = (CELL_SIZE - dw) * 0.5;
                solid(s, -(dw * 0.5 + side * 0.5), by, side, story_h, wall_rgb, wall_mat);
                solid(s, dw * 0.5 + side * 0.5, by, side, story_h, wall_rgb, wall_mat);
                solid(s, 0.0, by + dh, dw, story_h - dh, wall_rgb, wall_mat);
                for sx in [-1.0f32, 1.0f32] {
                    f.box3(s, sx * (dw * 0.5 + 0.05), by, 0.0, 0.10, dh, 0.34, palette::IRON, 3.0);
                }
                f.box3(s, 0.0, by + dh, 0.06, dw + 0.24, 0.14, 0.36, palette::TAR, 3.0);
                f.box3(s, 0.0, by + dh + 0.04, 0.24, 0.72, 0.07, 0.05, palette::GOLD, 74.0);
            } else {
                let ww = 1.48;
                let sill=if e.has_balcony{0.18}else{1.};
                let wh = 2.48-sill;
                let wy = by + sill;
                let side = (CELL_SIZE - ww) * 0.5;
                solid(s, 0.0, by, CELL_SIZE, sill, wall_rgb, wall_mat);
                solid(s, 0.0, wy + wh, CELL_SIZE, story_h - 2.48, wall_rgb, wall_mat);
                solid(s, -(ww * 0.5 + side * 0.5), wy, side, wh, wall_rgb, wall_mat);
                solid(s, ww * 0.5 + side * 0.5, wy, side, wh, wall_rgb, wall_mat);
                let lit = ((e.gx * 11 + e.gz * 17 + fl as i32 * 5).abs() % 5) == 0;
                f.box3(s, 0.0, wy + 0.05, -0.04, ww - 0.10, wh - 0.10, 0.08, if lit { palette::CREAM } else { palette::GLASS }, if lit { 74.0 } else { 59.0 });
                f.box3(s, 0.0, wy - 0.05, 0.06, ww + 0.12, 0.08, 0.18, palette::SMOKE, 13.0);
                if e.has_balcony {
                    // French doors, cantilever with a cast-in edge and steel
                    // returns. The former handrail had no posts or brackets.
                    f.box3(s,0.,wy,0.,0.065,wh,0.12,palette::IRON,3.);
                    f.box3(s,0.,by+0.04,0.44,CELL_SIZE-0.34,0.14,1.02,palette::SLATE,55.);
                    for sign in [-1.,1.]{
                        f.box3(s,sign*0.98,by-0.14,0.32,0.10,0.19,0.73,palette::IRON,3.);
                        f.box3(s,sign*1.26,by+0.17,0.43,0.042,0.96,0.89,palette::BRINE,3.);
                        f.box3(s,sign*1.26,by+1.09,0.43,0.064,0.065,0.94,palette::TAR,3.);
                    }
                    for i in -4..=4 {
                        f.box3(s,i as f32*0.315,by+0.17,0.90,0.036,0.96,0.036,palette::SLATE,3.);
                    }
                    for y in [0.37,1.09] {
                        f.box3(s,0.,by+y,0.90,2.60,0.065,0.065,palette::TAR,3.);
                    }
                }
            }
        }
    }

    // 3. M7/M12 Interior partitions (exterior-trimmed against Z-fighting, wide 81° doors, deep casings & baseboards!)
    let part_dh=crate::footprint::partition_height(b);
    let part_wall_col = if b.spec.industrial { [0.64, 0.66, 0.69] } else { [0.89, 0.86, 0.79] };
    let frame_col = if b.spec.industrial { palette::SLATE } else { tint(palette::WOOD, 0.86) };
    let leaf_col = if b.spec.industrial { palette::ZINC } else { tint(palette::WOOD, 1.12) };
    for p in &b.partitions {
        let theta = (p.dir.dx as f32).atan2(p.dir.dz as f32);
        let f = Frame::new(p.wx, 0.0, p.wz, theta, 1.0);
        // M12: Pull any exterior-touching partition end inward by `0.30m` so cream partitions NEVER Z-fight exterior brick facades!
        let a_gx = ((p.wx - p.dir.dx as f32 * 0.5 * CELL_SIZE) / CELL_SIZE).floor() as i32;
        let a_gz = ((p.wz - p.dir.dz as f32 * 0.5 * CELL_SIZE) / CELL_SIZE).floor() as i32;
        let b_gx = ((p.wx + p.dir.dx as f32 * 0.5 * CELL_SIZE) / CELL_SIZE).floor() as i32;
        let b_gz = ((p.wz + p.dir.dz as f32 * 0.5 * CELL_SIZE) / CELL_SIZE).floor() as i32;
        // Frame local +X vector in grid steps: `(cos(theta), -sin(theta)) = (dir.dz, -dir.dx)`
        let tx = p.dir.dz;
        let tz = -p.dir.dx;
        let neg_ext = !b.cell_keys.contains(&format!("{},{}", a_gx - tx, a_gz - tz))
            && !b.cell_keys.contains(&format!("{},{}", b_gx - tx, b_gz - tz));
        let pos_ext = !b.cell_keys.contains(&format!("{},{}", a_gx + tx, a_gz + tz))
            && !b.cell_keys.contains(&format!("{},{}", b_gx + tx, b_gz + tz));
        let u_min = -CELL_SIZE * 0.5 + if neg_ext { 0.30 } else { 0.0 };
        let u_max = CELL_SIZE * 0.5 - if pos_ext { 0.30 } else { 0.0 };
        let span_u = (u_max - u_min).max(0.5);
        let mid_u = (u_min + u_max) * 0.5;

        if p.has_door {
            let d_lo = -p.door_width * 0.5;
            let d_hi = p.door_width * 0.5;
            let l_w = (d_lo - u_min).max(0.0);
            let r_w = (u_max - d_hi).max(0.0);
            if l_w >= 0.04 {
                f.box3(s, u_min + l_w * 0.5, 0.06, 0.0, l_w, story_h - 0.14, 0.18, part_wall_col, 55.0);
                f.box3(s, u_min + l_w * 0.5, 0.06, 0.0, l_w, 0.13, 0.22, frame_col, 57.0);
            }
            if r_w >= 0.04 {
                f.box3(s, d_hi + r_w * 0.5, 0.06, 0.0, r_w, story_h - 0.14, 0.18, part_wall_col, 55.0);
                f.box3(s, d_hi + r_w * 0.5, 0.06, 0.0, r_w, 0.13, 0.22, frame_col, 57.0);
            }
            f.box3(s, 0.0, part_dh, 0.0, p.door_width, (story_h - part_dh - 0.08).max(0.2), 0.18, part_wall_col, 55.0);
            // Architectural timber/steel door jamb casings & header architrave (deep 0.27m so doorway reads cleanly from every angle!)
            for sx in [-1.0f32, 1.0f32] {
                f.box3(s, sx * (p.door_width * 0.5 + 0.045), 0.06, 0.0, 0.095, part_dh - 0.02, 0.27, frame_col, 57.0);
            }
            f.box3(s, 0.0, part_dh - 0.02, 0.0, p.door_width + 0.20, 0.11, 0.27, frame_col, 57.0);
            // Crisp hardwood threshold strip under doorway
            f.box3(s, 0.0, 0.06, 0.0, p.door_width, 0.018, 0.22, frame_col, 57.0);
            // Wide-open interior door leaf (~81° swung flush out of walk path so sightlines & legibility stay razor clear!)
            let leaf_w = (p.door_width * 0.72).clamp(0.75, 1.02);
            let lf = f.local(-p.door_width * 0.5 + 0.05, 0.08, 0.09, 1.42, 1.0);
            lf.box3(s, leaf_w * 0.5, 0.0, 0.0, leaf_w, part_dh - 0.12, 0.055, leaf_col, 57.0);
            lf.box3(s, leaf_w - 0.12, 0.98, 0.0, 0.11, 0.04, 0.14, palette::GOLD, 3.0);
        } else {
            f.box3(s, mid_u, 0.06, 0.0, span_u, story_h - 0.14, 0.18, part_wall_col, 55.0);
            f.box3(s, mid_u, 0.06, 0.0, span_u, 0.13, 0.22, frame_col, 57.0);
        }
    }

    // Two short flights meet on a half landing in the same bay. The lobby
    // and floor opening use the dimensions checked by circulation::check.
    if let Some(stair)=b.stairs {
        let yaw=stair.front.x.atan2(stair.front.y);
        let steps=((story_h/0.43).ceil() as usize).clamp(7,11);
        let (wood,mat)=if b.spec.industrial {(palette::SLATE,3.)}else{(tint(palette::WOOD,0.92),57.)};
        let rail=tint(palette::IRON,0.74);
        let floors=b.cells.iter().find(|c|Some((c.gx,c.gz))==crate::circulation::stair_cell(b)).map_or(1,|c|c.floors);
        for fl in 0..floors.saturating_sub(1) {
            let base=if fl==0{crate::footprint::FLOOR}else{fl as f32*story_h};
            let height=(fl+1) as f32*story_h-base;
            let rise=height/(2*steps) as f32;
            let tread=1.48/steps as f32;
            let sf=Frame::new(stair.c.x,base,stair.c.y,yaw,if fl==0{1.}else{2.});
            sf.box3(s,0.,height*0.5-0.16,0.74,2.16,0.16,0.88,wood,mat);
            for flight in 0..2{
                let dir=if flight==0{1.}else{-1.};
                let y_offset=flight as f32*height*0.5;
                for i in 0..steps {
                    let z=-0.44+dir*((i as f32+0.5)*tread-0.74);
                    let top=y_offset+(i+1) as f32*rise;
                    sf.box3(s,dir*0.55,top-rise-0.075,z,1.03,rise+0.075,tread+0.01,wood,mat);
                    if i==0 || i==steps/2 || i==steps-1{
                        sf.box3(s,dir*0.065,top,z,0.045,0.87,0.045,rail,3.);
                    }
                }
                let a=sf.pt(dir*0.065,y_offset+0.86+rise*0.5,-0.44-dir*0.74);
                let c=sf.pt(dir*0.065,y_offset+0.86+height*0.5,-0.44+dir*0.74);
                let offset=|v:[f32;3],h:f32|[v[0],v[1]+h,v[2]];
                s.quad(a,c,offset(c,0.07),offset(a,0.07),rail,3.,sf.layer,None);
            }
        }
    }

    // 4. M7/M11/M12 Flush Painted Plaster Interior Ceiling Soffits (zero 6cm cracks, open stairwell cutout!) + Roofs
    let ceil_col = if b.spec.id=="relay_hall" {[0.22,0.255,0.36]} else if b.spec.industrial {
        [0.58, 0.62, 0.66]
    } else if b.spec.is_church {
        [0.44, 0.34, 0.25] // Warm timber cathedral nave ceiling
    } else {
        [0.84, 0.82, 0.76] // Warm painted plaster / acoustic ceiling tile
    };
    let top_y = b.style.max_floors as f32 * story_h;
    let roof = b.style.roof.as_str();
    for c in &b.cells {
        let wx = (c.gx as f32 + 0.5) * CELL_SIZE;
        let wz = (c.gz as f32 + 0.5) * CELL_SIZE;
        let ch = c.floors as f32 * story_h;
        if !b.spec.non_accessible && b.structure.is_none() && crate::circulation::stair_cell(b) != Some((c.gx, c.gz)) {
            // M12: Flush interior ceiling seams (`CELL_SIZE` on interior edges, inset `0.12m` only on exterior edges -> ZERO red hairline cracks!)
            let ext_w = !b.cell_keys.contains(&format!("{},{}", c.gx - 1, c.gz));
            let ext_e = !b.cell_keys.contains(&format!("{},{}", c.gx + 1, c.gz));
            let ext_n = !b.cell_keys.contains(&format!("{},{}", c.gx, c.gz - 1));
            let ext_s = !b.cell_keys.contains(&format!("{},{}", c.gx, c.gz + 1));
            let cx0 = -CELL_SIZE * 0.5 + if ext_w { 0.12 } else { 0.0 };
            let cx1 = CELL_SIZE * 0.5 - if ext_e { 0.12 } else { 0.0 };
            let cz0 = -CELL_SIZE * 0.5 + if ext_n { 0.12 } else { 0.0 };
            let cz1 = CELL_SIZE * 0.5 - if ext_s { 0.12 } else { 0.0 };
            let cf = Frame::new(wx, story_h - 0.08, wz, 0.0, 2.0);
            cf.box3(s, (cx0 + cx1) * 0.5, 0.0, (cz0 + cz1) * 0.5, (cx1 - cx0).max(0.5), 0.08, (cz1 - cz0).max(0.5), ceil_col, 55.0);
        }
        let rf = Frame::new(wx, ch, wz, 0.0, 2.0);
        rf.box3(s, 0.0, 0.0, 0.0, CELL_SIZE + 0.20, 0.22, CELL_SIZE + 0.20, palette::TAR, 13.0);
        if roof == "flat" || roof == "canopy" {
            // One parapet around the exposed perimeter, including stepped
            // roofs. Interior grid lines must stay clear for rooftop equipment.
            for d in crate::wfc_solver::DIRS {
                if b.cells.iter().any(|n|n.gx==c.gx+d.dx && n.gz==c.gz+d.dz && n.floors>=c.floors){continue}
                let x=d.dx as f32*(CELL_SIZE*0.5-0.11);
                let z=d.dz as f32*(CELL_SIZE*0.5-0.11);
                let (w,depth)=if d.dx==0{(CELL_SIZE,0.22)}else{(0.22,CELL_SIZE)};
                rf.box3(s,x,0.22,z,w,0.44,depth,palette::IRON,13.);
            }
        }
    }

    let rw = b.bounds.w + 0.46;
    let rd = b.bounds.d + 0.46;
    let ridge_x = b.bounds.w >= b.bounds.d;
    let (len, span) = if ridge_x { (rw, rd) } else { (rd, rw) };
    let rf = Frame::new(b.bounds.cx, top_y + 0.22, b.bounds.cz, if ridge_x { 0.0 } else { PI * 0.5 }, 2.0);

    if roof == "gable" || roof == "hip" || roof == "steeple" || roof == "aframe" {
        let rise = (span * if roof == "aframe" { 0.62 } else { 0.36 }).min(4.6);
        let hw = len * 0.5;
        let hd = span * 0.5;
        let l0 = rf.pt(-hw, 0.0, -hd);
        let l1 = rf.pt(hw, 0.0, -hd);
        let r0 = rf.pt(-hw, 0.0, hd);
        let r1 = rf.pt(hw, 0.0, hd);
        let t0 = rf.pt(-hw, rise, 0.0);
        let t1 = rf.pt(hw, rise, 0.0);
        s.quad(l0, t0, t1, l1, palette::SLATE, 13.0, 2.0, None);
        s.quad(r1, t1, t0, r0, tint(palette::SLATE, 0.90), 13.0, 2.0, None);
        s.tri(l0, r0, t0, wall_rgb, wall_mat, 2.0, None);
        s.tri(r1, l1, t1, wall_rgb, wall_mat, 2.0, None);
        rf.box3(s, 0.0, rise - 0.06, 0.0, len + 0.10, 0.16, 0.20, palette::TAR, 13.0);
        if b.spec.is_residential {
            rf.box3(s, hw * 0.45, rise * 0.45, -hd * 0.35, 0.72, rise * 0.95 + 1.1, 0.72, palette::CLAY, 58.0);
        }
        if roof == "steeple" {
            // Grounded church belfry tower & tall spire!
            let tf = Frame::new(b.bounds.cx, top_y - 0.6, b.bounds.cz - b.bounds.d * 0.24, 0.0, 2.0);
            tf.box3(s, 0.0, 0.0, 0.0, 3.2, 4.4, 3.2, wall_rgb, wall_mat);
            tf.box3(s, 0.0, 4.4, 0.0, 3.5, 0.35, 3.5, palette::SLATE, 13.0);
            let spire_base = 4.75;
            let spire_top = tf.pt(0.0, spire_base + 7.2, 0.0);
            let sc = [
                tf.pt(-1.45, spire_base, -1.45),
                tf.pt(1.45, spire_base, -1.45),
                tf.pt(1.45, spire_base, 1.45),
                tf.pt(-1.45, spire_base, 1.45),
            ];
            for i in 0..4 {
                s.tri(sc[i], sc[(i + 1) % 4], spire_top, palette::SLATE, 13.0, 2.0, None);
            }
            tf.box3(s, 0.0, spire_base + 7.2, 0.0, 0.26, 0.65, 0.26, palette::ROSE, 74.0);
        }
    } else if roof == "sawtooth" {
        let bays = ((len / 3.2).round() as usize).max(2);
        let bw = len / bays as f32;
        let rise = 1.65;
        let hd = span * 0.5;
        for i in 0..bays {
            let x0 = -len * 0.5 + i as f32 * bw;
            let x1 = x0 + bw;
            let p0 = rf.pt(x0, 0.0, -hd);
            let p1 = rf.pt(x0, 0.0, hd);
            let q0 = rf.pt(x1, 0.0, -hd);
            let q1 = rf.pt(x1, 0.0, hd);
            let r0 = rf.pt(x0 + bw * 0.16, rise, -hd);
            let r1 = rf.pt(x0 + bw * 0.16, rise, hd);
            s.quad(p0, p1, r1, r0, palette::GLASS, 59.0, 2.0, None);
            s.quad(r0, r1, q1, q0, palette::SLATE, 13.0, 2.0, None);
            s.tri(p0, r0, q0, wall_rgb, wall_mat, 2.0, None);
            s.tri(q1, r1, p1, wall_rgb, wall_mat, 2.0, None);
        }
        if b.spec.has_smokestack {
            rf.cyl(s, -len * 0.36, 0.0, -hd * 0.55, 0.55, 8.8, palette::CLAY, 58.0, 10, 0.38, 2.0);
            rf.cyl(s, -len * 0.36, 8.6, -hd * 0.55, 0.44, 0.45, palette::ROSE, 74.0, 10, 0.44, 2.0);
        }
    } else {
        // Flat parapet rooftop HVAC plant
        rf.box3(s, -len * 0.18, 0.22, 0.0, (len * 0.34).min(3.0), 0.95, (span * 0.36).min(2.4), palette::SMOKE, 55.0);
        rf.cyl(s, len * 0.22, 0.22, 0.0, 0.55, 0.85, palette::ZINC, 13.0, 8, 0.55, 2.0);
    }

    // 5. Gas Station Forecourt Canopy, Ground-Hugging Concrete Apron Slab, Retaining Plinth & Twin Pumps!
    if let Some(fc) = &b.forecourt {
        let fc_w = local_to_world_xf(&b.xform, fc.cx, fc.cz);
        let fc_dy = terrain.macro_height(fc_w[0], fc_w[1]) - b.base_y;
        let cf = Frame::new(fc.cx, fc_dy, fc.cz, fc.theta, 1.0);
        // Solid retaining concrete foundation plinth beneath forecourt apron so it never floats on a slope!
        cf.box3(s, 0.0, -1.05, -0.75, fc.cw + 1.25, 1.07, fc.cd + 3.05, palette::SMOKE, 55.0);
        // Paved concrete forecourt apron slab extending back to the kiosk wall!
        cf.box3(s, 0.0, 0.015, -0.75, fc.cw + 1.2, 0.04, fc.cd + 3.0, [0.34, 0.36, 0.40], 55.0);
        // Canopy deck + glowing rose/neon fascia strip
        cf.box3_l(s, 0.0, 4.35, 0.0, fc.cw, 0.55, fc.cd, palette::CREAM, 13.0, 2.0);
        cf.box3_l(s, 0.0, 4.44, fc.cd * 0.5 + 0.03, fc.cw + 0.08, 0.14, 0.06, palette::ROSE, 74.0, 2.0);
        cf.box3_l(s, 0.0, 4.44, -fc.cd * 0.5 - 0.03, fc.cw + 0.08, 0.14, 0.06, palette::ROSE, 74.0, 2.0);
        // 4 Grounded H-columns
        for sx in [-fc.cw * 0.36, fc.cw * 0.36] {
            for sz in [-fc.cd * 0.32, fc.cd * 0.32] {
                cf.box3(s, sx, 0.0, sz, 0.36, 0.35, 0.36, palette::SMOKE, 55.0);
                cf.box3(s, sx, 0.35, sz, 0.24, 4.05, 0.24, palette::SLATE, 3.0);
            }
        }
        // Concrete pump island & twin retro fuel dispensers
        cf.box3(s, 0.0, 0.05, 0.0, fc.island_w, 0.22, fc.island_d, palette::ZINC, 55.0);
        for px in [-1.7f32, 1.7f32] {
            cf.box3(s, px, 0.27, 0.0, 0.72, 1.48, 0.48, palette::SLATE, 13.0);
            cf.box3(s, px, 1.15, 0.26, 0.50, 0.34, 0.04, palette::MINT, 74.0);
            cf.box3(s, px, 1.75, 0.0, 0.80, 0.16, 0.56, palette::ROSE, 13.0);
        }
    }

    transform_verts_range(&mut s.verts[start_v..], &b.xform, b.base_y);
}

pub fn scenery_solids(solved:&SolvedScene)->Vec<ScenicSolid> {
    let mut s=MeshStream{verts:Vec::new(),record:Some(Vec::new())};
    crate::vista_builder::build_world_vista(&mut s,solved);
    // The porch, overhang and steel gangway use building-local frames.
    for b in solved.buildings.iter().filter(|b|b.structure.is_some()) {
        let i=s.record.as_ref().unwrap().len();
        build_building(&mut s,b,&solved.terrain);
        for q in &mut s.record.as_mut().unwrap()[i..] {
            let [x,z]=local_to_world_xf(&b.xform,q.base[0],q.base[2]);
            q.base=[x,q.base[1]+b.base_y,z];
            q.yaw+=b.xform.angle;
        }
    }
    s.record.unwrap()
}

pub fn build_scene_mesh(scene: &Scene, solved: &SolvedScene, assets: &AssetLibrary) -> Vec<Vertex> {
    let mut s = MeshStream::with_capacity(340_000);
    let terrain = &solved.terrain;

    let net = &solved.road_network;

    // 0. Full 3D Subdivided Terrain Mesh (hills, valleys, bumps, berms, tactical divots & subgrade roadbeds!)
    build_terrain_mesh(&mut s, terrain, net);
    for m in scene.markers.iter().filter(|m|m.kind=="siding"){
        crate::raids::freight(&mut s,solved,m.x,m.z);
    }

    // 1. Closed non-rectangular ground zones (ear-clipped + subdivided for smooth hillside drape!)
    let mut paved_zone_lifts: Vec<(usize, f32)> = Vec::new();
    for (cz_idx, cz) in net.closed_zones.iter().enumerate() {
        if cz.pts.len() < 3 {
            continue;
        }
        let is_water = cz.gt.water;
        let is_garden = cz.gt.lot_kind == Some("garden");
        let mat = if is_water {6.} else if is_garden {13.} else {2.};
        let dock=cz.gt.id=="dock_apron";
        if !is_water && !is_garden {paved_zone_lifts.push((cz_idx,0.085));}
        let mut sub_tris = Vec::new();
        for tri in triangulate_poly_2d(&cz.pts) {
            if is_water {
                sub_tris.push(tri);
            } else {
                subdivide_tri_2d(tri, if dock {2.6}else{3.75}, &mut sub_tris, 0);
            }
        }
        let sample_z = |p: [f32; 2]|terrain.lot_height(cz,p[0],p[1]);
        for [a, b, c] in sub_tris {
            let mx = (a[0] + b[0] + c[0]) / 3.0;
            let mz = (a[1] + b[1] + c[1]) / 3.0;
            let nrm = if is_water || dock { [0., 1., 0.] } else { terrain.normal(mx, mz) };
            s.tri(
                [a[0], sample_z(a), a[1]],
                [b[0], sample_z(b), b[1]],
                [c[0], sample_z(c), c[1]],
                cz.gt.rgb,
                mat,
                0.0,
                Some(nrm),
            );
        }
        // Stone retaining kerb skirt along paved lots (carparks, yards, plazas) so edges never float on slopes!
        if !is_water && !is_garden {
            for i in 0..cz.pts.len() {
                let a = glam::Vec2::from_array(cz.pts[i]);
                let b = glam::Vec2::from_array(cz.pts[(i+1)%cz.pts.len()]);
                let limit=if dock{2.6}else{3.75};
                let n=((a.distance(b)/limit).ceil() as usize).clamp(1,512).next_power_of_two();
                for k in 0..n {
                    let span=|j|a.lerp(b,j as f32/n as f32).to_array();
                    let a=span(k); let b=span(k+1);
                    let ha=sample_z(a);let hb=sample_z(b);
                    let bottom=|h:f32| if dock{-1.6}else{h-0.65};
                    s.quad([a[0],bottom(ha),a[1]],[b[0],bottom(hb),b[1]],
                        [b[0],hb,b[1]],[a[0],ha,a[1]],palette::SMOKE,55.,0.,None);
                }
            }
        }
    }

    // 2. Open water canals / dirt tracks (with crisp granite canal retaining walls on water banks!)
    for os in &net.other_open {
        if os.pts.len() < 2 {
            continue;
        }
        let is_water = os.gt.water;
        let lift = if is_water { -0.22 } else { 0.025 };
        let mat = if is_water { 6.0 } else { 2.0 };
        let mut left = Vec::with_capacity(os.pts.len());
        let mut right = Vec::with_capacity(os.pts.len());
        for i in 0..os.pts.len() {
            let prev = os.pts[i.saturating_sub(1)];
            let next = os.pts[(i + 1).min(os.pts.len() - 1)];
            let mut dx = next[0] - prev[0];
            let mut dz = next[1] - prev[1];
            let l = dx.hypot(dz).max(1e-5);
            dx /= l;
            dz /= l;
            let lx = os.pts[i][0] - dz * os.half_w;
            let lz = os.pts[i][1] + dx * os.half_w;
            let rx = os.pts[i][0] + dz * os.half_w;
            let rz = os.pts[i][1] - dx * os.half_w;
            let yl = if is_water { lift } else { terrain.macro_height(lx, lz) + lift };
            let yr = if is_water { lift } else { terrain.macro_height(rx, rz) + lift };
            left.push([lx, yl, lz]);
            right.push([rx, yr, rz]);
        }
        // Collect closed water polygons so open canals NEVER draw a stone retaining wall across open estuary/lake mouths!
        let water_polys: Vec<&[[f32; 2]]> = net
            .closed_zones
            .iter()
            .filter(|cz| cz.gt.water && cz.pts.len() >= 3)
            .map(|cz| cz.pts.as_slice())
            .collect();
        let in_closed_water = |x: f32, z: f32| -> bool {
            water_polys.iter().any(|poly| crate::road_solver::point_in_poly(x, z, poly))
        };
        for i in 0..(os.pts.len() - 1) {
            s.quad(left[i], left[i + 1], right[i + 1], right[i], os.gt.rgb, mat, 0.0, if is_water { Some([0.0, 1.0, 0.0]) } else { None });
            if is_water {
                // Stone canal embankment retaining walls & coping ONLY along dry-land banks (skip spans opening into estuaries/harbors!)
                for (a0, b0) in [(left[i], left[i + 1]), (right[i + 1], right[i])] {
                    let seg_len = (b0[0] - a0[0]).hypot(b0[2] - a0[2]);
                    let sub_n = ((seg_len / 3.5).ceil() as usize).clamp(1, 10);
                    let dx = b0[0] - a0[0];
                    let dz = b0[2] - a0[2];
                    let l = dx.hypot(dz).max(1e-4);
                    // Outward normal pointing FROM canal water INTO the dry bank
                    let out_x = -dz / l;
                    let out_z = dx / l;
                    let mid_c = [(os.pts[i][0] + os.pts[i + 1][0]) * 0.5, (os.pts[i][1] + os.pts[i + 1][1]) * 0.5];
                    let mid_e = [(a0[0] + b0[0]) * 0.5, (a0[2] + b0[2]) * 0.5];
                    let sgn = if (mid_e[0] - mid_c[0]) * out_x + (mid_e[1] - mid_c[1]) * out_z >= 0.0 { 1.0 } else { -1.0 };
                    let bx_n = out_x * sgn;
                    let bz_n = out_z * sgn;
                    for sk in 0..sub_n {
                        let t0 = sk as f32 / sub_n as f32;
                        let t1 = (sk + 1) as f32 / sub_n as f32;
                        let a = [a0[0] + dx * t0, a0[1], a0[2] + dz * t0];
                        let b = [a0[0] + dx * t1, a0[1], a0[2] + dz * t1];
                        let mx = (a[0] + b[0]) * 0.5;
                        let mz = (a[2] + b[2]) * 0.5;
                        // Skip retaining wall if this bank span opens into a harbor/estuary/lake polygon!
                        if in_closed_water(mx, mz) || in_closed_water(mx + bx_n * 1.6, mz + bz_n * 1.6) {
                            continue;
                        }
                        let top_a = terrain.macro_height(a[0] + bx_n * 0.8, a[2] + bz_n * 0.8).max(0.55);
                        let top_b = terrain.macro_height(b[0] + bx_n * 0.8, b[2] + bz_n * 0.8).max(0.55);
                        s.quad([a[0], -1.45, a[2]], [b[0], -1.45, b[2]], [b[0], top_b, b[2]], [a[0], top_a, a[2]], palette::SMOKE, 55.0, 0.0, None);
                        let nx = bx_n * 0.45;
                        let nz = bz_n * 0.45;
                        s.quad(
                            [a[0], top_a + 0.05, a[2]],
                            [b[0], top_b + 0.05, b[2]],
                            [b[0] + nx, top_b + 0.05, b[2] + nz],
                            [a[0] + nx, top_a + 0.05, a[2] + nz],
                            palette::CHALK,
                            55.0,
                            0.0,
                            Some([0.0, 1.0, 0.0]),
                        );
                    }
                }
            }
        }
    }

    // Silky-smooth C-infinity road & bridge deck elevation (zero cliffs, zero sawtooth steps, unified across roads/bridges/kerbs/crossings!)
    let road_macro_y = |x: f32, z: f32| -> f32 { terrain.road_height(x, z) };

    // 3. Raised two-tone sidewalks & granite kerbstones draped cleanly over smooth road_height (and solid 3D canal bridge parapets!)
    let flag_col = [0.43, 0.45, 0.49];
    let path_col = [0.46, 0.45, 0.43];
    let gran_col = [0.58, 0.60, 0.64];
    let face_col = [0.44, 0.46, 0.50];
    for kr in &net.kerb_runs {
        let h = kr.height;
        let kh = h + 0.008;
        let top_col = if kr.is_tarmac { flag_col } else { path_col };
        let mut prev_on_bridge = false;
        let mut last_bridge_pt: Option<([f32; 2], f32)> = None;
        for i in 0..(kr.inner.len().saturating_sub(1)) {
            if !kr.flags[i] {
                if prev_on_bridge {
                    if let Some((bp, by)) = last_bridge_pt.take() {
                        let pf = Frame::new(bp[0], by + h, bp[1], 0.0, 0.0);
                        pf.box3(&mut s, 0.0, 0.0, 0.0, 0.42, 1.16, 0.42, palette::ZINC, 55.0);
                    }
                    prev_on_bridge = false;
                }
                continue;
            }
            let (ai0, bi0) = (kr.inner[i], kr.inner[i + 1]);
            let (ak0, bk0) = (kr.kerb[i], kr.kerb[i + 1]);
            let (ao0, bo0) = (kr.outer[i], kr.outer[i + 1]);
            let klen = (bi0[0] - ai0[0]).hypot(bi0[1] - ai0[1]);
            let sub_n = ((klen / 2.0).ceil() as usize).clamp(1, 8);
            let lerp2 = |a: [f32; 2], b: [f32; 2], t: f32| [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t];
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
                        matches!(w.wall_type.as_str(), "checkpoint" | "yard_gate" | "brick_arch_entry" | "iron_gate")
                            && ((kmx - w.ax).hypot(kmz - w.az) < 2.25
                                || (kmx - w.bx).hypot(kmz - w.bz) < 2.25)
                    });
                    let near_xover = net.join_assets.iter().any(|ja| {
                        ja.kind == crate::road_solver::JoinAssetKind::DrivewayCrossover
                            && (kmx - ja.cx).hypot(kmz - ja.cz) < ja.half_w + 1.8
                    });
                    if near_gate_pier || near_xover {
                        continue;
                    }
                }
                let raw_on_bridge = terrain.is_underwater((ai[0] + bi[0]) * 0.5, (ai[1] + bi[1]) * 0.5)
                    || terrain.is_underwater((ao[0] + bo[0]) * 0.5, (ao[1] + bo[1]) * 0.5);
                // M25: NEVER build a solid concrete bridge parapet wall across a footbridge / alley entrance!
                let pmx = 0.5 * (ao[0] + bo[0]);
                let pmz = 0.5 * (ao[1] + bo[1]);
                let blocks_ped_path = raw_on_bridge
                    && (net.join_assets.iter().any(|ja| {
                        ja.kind == crate::road_solver::JoinAssetKind::AlleySidewalkMouth
                            && (pmx - ja.cx).hypot(pmz - ja.cz) < ja.miter_half_w.max(ja.half_w) + 0.95
                    }) || net.roads.iter().any(|pr| {
                        pr.is_pavement_band
                            && (1..pr.pts.len()).any(|k| {
                                crate::road_solver::pt_seg_dist(pmx, pmz, pr.pts[k - 1][0], pr.pts[k - 1][1], pr.pts[k][0], pr.pts[k][1])
                                    < pr.half_w + 0.75
                            })
                    }));
                let on_bridge = raw_on_bridge && !blocks_ped_path;
                let hai = road_macro_y(ai[0], ai[1]);
                let hbi = road_macro_y(bi[0], bi[1]);
                let hak = road_macro_y(ak[0], ak[1]);
                let hbk = road_macro_y(bk[0], bk[1]);
                let hao = road_macro_y(ao[0], ao[1]);
                let hbo = road_macro_y(bo[0], bo[1]);
                s.quad([ai[0], hai + kh, ai[1]], [bi[0], hbi + kh, bi[1]], [bk[0], hbk + kh, bk[1]], [ak[0], hak + kh, ak[1]], gran_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
                s.quad([ak[0], hak + h, ak[1]], [bk[0], hbk + h, bk[1]], [bo[0], hbo + h, bo[1]], [ao[0], hao + h, ao[1]], top_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
                s.quad([ai[0], hai + 0.015, ai[1]], [bi[0], hbi + 0.015, bi[1]], [bi[0], hbi + kh, bi[1]], [ai[0], hai + kh, ai[1]], face_col, 13.0, 0.0, None);
                if on_bridge {
                    // Solid 3D concrete bridge parapet wall (0.28m thick, ZERO coplanar Z-fighting!) + coping cap + steel girder!
                    let ph = 1.02;
                    let mut nx = ao[0] - ak[0];
                    let mut nz = ao[1] - ak[1];
                    let nl = nx.hypot(nz).max(1e-4);
                    nx = nx / nl * 0.28;
                    nz = nz / nl * 0.28;
                    let a_in = [ao[0] - nx, ao[1] - nz];
                    let b_in = [bo[0] - nx, bo[1] - nz];
                    let mid_a = [(ao[0] + a_in[0]) * 0.5, (ao[1] + a_in[1]) * 0.5];
                    let mid_b = [(bo[0] + b_in[0]) * 0.5, (bo[1] + b_in[1]) * 0.5];
                    if !prev_on_bridge {
                        // Crisp stone abutment end-pier at bridge entry
                        let pf = Frame::new(mid_a[0], hao + h, mid_a[1], 0.0, 0.0);
                        pf.box3(&mut s, 0.0, 0.0, 0.0, 0.42, 1.16, 0.42, palette::ZINC, 55.0);
                    }
                    prev_on_bridge = true;
                    last_bridge_pt = Some((mid_b, hbo));
                    s.quad([a_in[0], hao + h, a_in[1]], [b_in[0], hbo + h, b_in[1]], [b_in[0], hbo + h + ph, b_in[1]], [a_in[0], hao + h + ph, a_in[1]], palette::CHALK, 55.0, 0.0, None);
                    s.quad([bo[0], hbo + h, bo[1]], [ao[0], hao + h, ao[1]], [ao[0], hao + h + ph, ao[1]], [bo[0], hbo + h + ph, bo[1]], palette::SMOKE, 55.0, 0.0, None);
                    s.quad([a_in[0], hao + h + ph, a_in[1]], [b_in[0], hbo + h + ph, b_in[1]], [bo[0], hbo + h + ph, bo[1]], [ao[0], hao + h + ph, ao[1]], palette::ZINC, 55.0, 0.0, Some([0.0, 1.0, 0.0]));
                    // Recessed steel I-girder skirt strictly below parapet bottom
                    s.quad([ao[0], hao - 0.58, ao[1]], [bo[0], hbo - 0.58, bo[1]], [bo[0], hbo + h - 0.01, bo[1]], [ao[0], hao + h - 0.01, ao[1]], palette::SLATE, 3.0, 0.0, None);
                } else {
                    if prev_on_bridge {
                        if let Some((bp, by)) = last_bridge_pt.take() {
                            let pf = Frame::new(bp[0], by + h, bp[1], 0.0, 0.0);
                            pf.box3(&mut s, 0.0, 0.0, 0.0, 0.42, 1.16, 0.42, palette::ZINC, 55.0);
                        }
                        prev_on_bridge = false;
                    }
                    let bot_a = hao.min(terrain.height(ao[0], ao[1])) - 0.55;
                    let bot_b = hbo.min(terrain.height(bo[0], bo[1])) - 0.55;
                    s.quad([ao[0], bot_a, ao[1]], [bo[0], bot_b, bo[1]], [bo[0], hbo + h, bo[1]], [ao[0], hao + h, ao[1]], face_col, 13.0, 0.0, None);
                }
            }
        }
        if prev_on_bridge {
            if let Some((bp, by)) = last_bridge_pt.take() {
                let pf = Frame::new(bp[0], by + h, bp[1], 0.0, 0.0);
                pf.box3(&mut s, 0.0, 0.0, 0.0, 0.42, 1.16, 0.42, palette::ZINC, 55.0);
            }
        }
    }

    // 3A-Drains (M21): Authentic 1980s British Kerb-Gutter Cast-Iron Storm Drains, Sidewalk Telecom/Water Covers & Road Sewer Manholes!
    {
        let near_jc_or_xover = |x: f32, z: f32, r_jc: f32| -> bool {
            net.junctions.iter().any(|jc| (x - jc.x).hypot(z - jc.z) < jc.radius + r_jc)
                || net.join_assets.iter().any(|ja| (x - ja.cx).hypot(z - ja.cz) < ja.half_w + 2.4)
                || solved
                    .urban
                    .forecourt_crossovers
                    .iter()
                    .any(|co| (x - co.cx).hypot(z - co.cz) < co.width * 0.5 + 2.5)
        };
        let mut placed_gullies: Vec<[f32; 2]> = Vec::new();
        let mut placed_covers: Vec<[f32; 2]> = Vec::new();
        for (kri, kr) in net.kerb_runs.iter().enumerate() {
            if !kr.is_tarmac {
                continue;
            }
            let h = kr.height;
            let mut acc_gully = 7.0 + ((kri * 7) % 9) as f32;
            let mut acc_cover = 13.0 + ((kri * 11) % 13) as f32;
            for i in 0..(kr.inner.len().saturating_sub(1)) {
                if !kr.flags[i] {
                    continue;
                }
                let ai = kr.inner[i];
                let bi = kr.inner[i + 1];
                let ao = kr.outer[i];
                let bo = kr.outer[i + 1];
                let tx = bi[0] - ai[0];
                let tz = bi[1] - ai[1];
                let slen = tx.hypot(tz);
                if slen < 0.7 {
                    continue;
                }
                acc_gully += slen;
                acc_cover += slen;
                let mx = 0.5 * (ai[0] + bi[0]);
                let mz = 0.5 * (ai[1] + bi[1]);
                let omx = 0.5 * (ao[0] + bo[0]);
                let omz = 0.5 * (ao[1] + bo[1]);
                if terrain.is_underwater(mx, mz) || terrain.is_underwater(omx, omz) {
                    continue;
                }
                let ux = tx / slen;
                let uz = tz / slen;
                let sw_x = omx - mx;
                let sw_z = omz - mz;
                let sw_w = sw_x.hypot(sw_z).max(1e-4);
                // Unit vector pointing FROM kerb INTO the asphalt gutter (opposite sidewalk!)
                let in_x = -sw_x / sw_w;
                let in_z = -sw_z / sw_w;

                // 1) Roadside Gutter Cast-Iron Storm Gully Grate (every ~14..20m + upstream of crossings along main streets!)
                let gully_pitch = 14.0 + (((mx as i32).wrapping_mul(17) ^ (mz as i32).wrapping_mul(31)).abs() % 6) as f32;
                if acc_gully >= gully_pitch {
                    let gx = mx + in_x * 0.28;
                    let gz = mz + in_z * 0.28;
                    if !near_jc_or_xover(gx, gz, 1.5)
                        && !placed_gullies.iter().any(|p| (p[0] - gx).hypot(p[1] - gz) < 9.5)
                    {
                        acc_gully = 0.0;
                        placed_gullies.push([gx, gz]);
                        let gy = road_macro_y(gx, gz) + 0.036;
                        let yaw = ux.atan2(uz);
                        let gf = Frame::new(gx, gy, gz, yaw, 0.0);
                        // Recessed cast-iron perimeter frame + deep dark storm sump pit + 6 raised cast-iron drainage bars!
                        gf.box3(&mut s, 0.0, 0.0, 0.0, 0.44, 0.020, 0.74, palette::TAR, 3.0);
                        gf.box3(&mut s, 0.0, 0.012, 0.0, 0.32, 0.012, 0.60, palette::INK, 3.0);
                        for k in 0..6 {
                            let bz = -0.25 + k as f32 * 0.10;
                            gf.box3(&mut s, 0.0, 0.016, bz, 0.33, 0.013, 0.034, palette::ZINC, 3.0);
                        }
                        // Kerbside weir storm inlet slot notched cleanly into the granite kerb face!
                        let ky = road_macro_y(mx, mz) + 0.025;
                        let kf = Frame::new(mx + in_x * 0.02, ky, mz + in_z * 0.02, yaw, 0.0);
                        kf.box3(&mut s, 0.0, 0.0, 0.0, 0.07, (h - 0.042).clamp(0.055, 0.095), 0.52, palette::INK, 3.0);
                    }
                }

                // 2) Sidewalk Cast-Iron Utility / GPO Telecom Chamber Cover (every ~28..38m on wide flagstone sidewalks!)
                let cover_pitch = 28.0 + (((omx as i32).wrapping_mul(13) ^ (omz as i32).wrapping_mul(29)).abs() % 11) as f32;
                if acc_cover >= cover_pitch && sw_w >= 1.25 {
                    let cx = mx + (sw_x / sw_w) * (sw_w * 0.56);
                    let cz = mz + (sw_z / sw_w) * (sw_w * 0.56);
                    let clear_sw = !near_jc_or_xover(cx, cz, 2.2)
                        && !placed_covers.iter().any(|p| (p[0] - cx).hypot(p[1] - cz) < 14.0)
                        && !solved.urban.street_lamps.iter().any(|sl| (sl.x - cx).hypot(sl.z - cz) < 1.6)
                        && !solved.urban.telegraph_poles.iter().any(|tp| (tp.x - cx).hypot(tp.z - cz) < 1.6)
                        && !solved.urban.door_paths.iter().any(|dp| {
                            crate::road_solver::pt_seg_dist(cx, cz, dp.ax, dp.az, dp.bx, dp.bz) < 1.1
                        });
                    if clear_sw {
                        acc_cover = 0.0;
                        placed_covers.push([cx, cz]);
                        let cy = road_macro_y(cx, cz) + h + 0.004;
                        let yaw = ux.atan2(uz);
                        let cf = Frame::new(cx, cy, cz, yaw, 0.0);
                        let is_twin_telecom = (((cx * 3.0) as i32 ^ (cz * 5.0) as i32) & 1) == 0;
                        if is_twin_telecom {
                            // 1980s UK GPO / BT Twin-Leaf Cast-Iron Telecom Chamber Cover
                            cf.box3(&mut s, 0.0, 0.0, 0.0, 0.50, 0.014, 0.92, palette::TAR, 3.0);
                            cf.box3(&mut s, 0.0, 0.008, -0.22, 0.40, 0.012, 0.40, palette::SLATE, 3.0);
                            cf.box3(&mut s, 0.0, 0.008, 0.22, 0.40, 0.012, 0.40, palette::SLATE, 3.0);
                            cf.box3(&mut s, 0.0, 0.014, -0.22, 0.05, 0.008, 0.14, palette::INK, 3.0);
                            cf.box3(&mut s, 0.0, 0.014, 0.22, 0.05, 0.008, 0.14, palette::INK, 3.0);
                        } else {
                            // Square Cast-Iron Water/Sewer Sidewalk Inspection Hatch
                            cf.box3(&mut s, 0.0, 0.0, 0.0, 0.56, 0.014, 0.56, palette::IRON, 3.0);
                            cf.box3(&mut s, 0.0, 0.008, 0.0, 0.46, 0.012, 0.46, palette::SLATE, 3.0);
                            cf.box3(&mut s, -0.14, 0.014, -0.14, 0.06, 0.008, 0.06, palette::INK, 3.0);
                            cf.box3(&mut s, 0.14, 0.014, 0.14, 0.06, 0.008, 0.06, palette::INK, 3.0);
                        }
                    }
                }
            }
        }

        // 3) Occasional Round Cast-Iron Carriageway Sewer Manhole Covers along tarmac road lanes!
        let mut placed_manholes: Vec<[f32; 2]> = Vec::new();
        for (ri, r) in net.roads.iter().enumerate() {
            if !r.is_tarmac || r.half_w < 3.2 || r.total_len < 24.0 || r.pts.len() < 2 {
                continue;
            }
            let mut d = 14.0 + ((ri * 9) % 11) as f32;
            while d < r.total_len - 10.0 {
                let in_jc = r.junction_clips.iter().any(|&(c0, c1)| d >= c0 - 3.5 && d <= c1 + 3.5);
                if !in_jc {
                    let (pt, tang) = crate::road_solver::point_at_dist(&r.pts, &r.dists, d);
                    let side = if ((ri as i32 + (d as i32 / 20)) & 1) == 0 { 1.0f32 } else { -1.0 };
                    let mx = pt[0] - tang[1] * side * (r.half_w * 0.42);
                    let mz = pt[1] + tang[0] * side * (r.half_w * 0.42);
                    if !terrain.is_underwater(mx, mz)
                        && !near_jc_or_xover(mx, mz, 4.0)
                        && !placed_manholes.iter().any(|p| (p[0] - mx).hypot(p[1] - mz) < 24.0)
                    {
                        placed_manholes.push([mx, mz]);
                        let my = road_macro_y(mx, mz) + r.y + 0.008;
                        let mf = Frame::new(mx, my, mz, 0.0, 0.0);
                        mf.cyl(&mut s, 0.0, 0.0, 0.0, 0.36, 0.014, palette::TAR, 3.0, 10, 0.36, 0.0);
                        mf.cyl(&mut s, 0.0, 0.006, 0.0, 0.31, 0.013, palette::SLATE, 3.0, 10, 0.31, 0.0);
                        mf.box3(&mut s, 0.0, 0.012, 0.0, 0.54, 0.009, 0.04, palette::IRON, 3.0);
                        mf.box3(&mut s, 0.0, 0.012, 0.0, 0.04, 0.009, 0.54, palette::IRON, 3.0);
                    }
                }
                d += 36.0;
            }
        }
    }

    // 3B. Dead-End Road End-Caps (returned granite kerb + flush wrap-around flagstone promenade + bollards at footbridge/path joins!)
    for ec in &net.end_caps {
        let top_col = if ec.is_tarmac { flag_col } else { path_col };
        let h = ec.height;
        let kh = h + 0.008;
        let rx = -ec.dz; // right normal perpendicular to outward (dx, dz)
        let rz = ec.dx;
        let hw = ec.half_w;
        let ow = ec.half_w + ec.sidewalk_w;
        let kw = ec.kerb_w;
        let pd = ec.prom_depth;
        let pt_at = |u: f32, v: f32| -> [f32; 2] {
            [ec.cx + rx * u + ec.dx * v, ec.cz + rz * u + ec.dz * v]
        };
        let p_in_l = pt_at(-hw, 0.0);
        let p_in_r = pt_at(hw, 0.0);
        let p_kb_l = pt_at(-hw, kw);
        let p_kb_r = pt_at(hw, kw);
        let p_fl_l = pt_at(-ow, 0.0);
        let p_fl_r = pt_at(ow, 0.0);
        let p_out_l = pt_at(-ow, pd);
        let p_out_r = pt_at(ow, pd);
        let y_of = |p: [f32; 2]| road_macro_y(p[0], p[1]);

        // Transverse granite kerb sealing the carriageway end + vertical kerb face
        s.quad([p_in_l[0], y_of(p_in_l) + kh, p_in_l[1]], [p_in_r[0], y_of(p_in_r) + kh, p_in_r[1]], [p_kb_r[0], y_of(p_kb_r) + kh, p_kb_r[1]], [p_kb_l[0], y_of(p_kb_l) + kh, p_kb_l[1]], gran_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
        s.quad([p_in_l[0], y_of(p_in_l) + 0.015, p_in_l[1]], [p_in_r[0], y_of(p_in_r) + 0.015, p_in_r[1]], [p_in_r[0], y_of(p_in_r) + kh, p_in_r[1]], [p_in_l[0], y_of(p_in_l) + kh, p_in_l[1]], face_col, 13.0, 0.0, None);
        // Full wrap-around pedestrian flagstone promenade joining left & right sidewalks cleanly!
        s.quad([p_fl_l[0], y_of(p_fl_l) + h, p_fl_l[1]], [p_fl_r[0], y_of(p_fl_r) + h, p_fl_r[1]], [p_out_r[0], y_of(p_out_r) + h, p_out_r[1]], [p_out_l[0], y_of(p_out_l) + h, p_out_l[1]], top_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
        // Solid stone/concrete quay abutment skirts reaching well below bank & waterbed so NO corner ever hangs in air!
        for (a, b) in [(p_fl_l, p_out_l), (p_out_l, p_out_r), (p_out_r, p_fl_r)] {
            let ya = y_of(a);
            let yb = y_of(b);
            let ba = ya.min(terrain.height(a[0], a[1])).min(-1.8) - 0.35;
            let bb = yb.min(terrain.height(b[0], b[1])).min(-1.8) - 0.35;
            s.quad([a[0], ba, a[1]], [b[0], bb, b[1]], [b[0], yb + h, b[1]], [a[0], ya + h, a[1]], face_col, 13.0, 0.0, None);
        }
        // M14: Reflective steel traffic bollards + end-of-road warning marker on ALL tarmac dead-end caps!
        if ec.has_footpath_join {
            for &u_frac in &[-0.46f32, 0.0, 0.46] {
                let bp = pt_at(hw * u_frac, kw * 0.65 + 0.14);
                let by = y_of(bp) + h;
                let bf = Frame::new(bp[0], by, bp[1], 0.0, 0.0);
                bf.cyl(&mut s, 0.0, 0.0, 0.0, 0.10, 0.88, palette::TAR, 3.0, 8, 0.09, 0.0);
                bf.cyl(&mut s, 0.0, 0.66, 0.0, 0.106, 0.10, palette::GOLD, 74.0, 8, 0.106, 0.0);
            }
        } else if ec.is_tarmac {
            let cap_yaw = ec.dx.atan2(ec.dz);
            for &u_frac in &[-0.58f32, 0.58] {
                let bp = pt_at(hw * u_frac, kw * 0.65 + 0.18);
                let by = y_of(bp) + h;
                let bf = Frame::new(bp[0], by, bp[1], cap_yaw, 0.0);
                bf.cyl(&mut s, 0.0, 0.0, 0.0, 0.10, 0.90, palette::TAR, 3.0, 8, 0.09, 0.0);
                bf.cyl(&mut s, 0.0, 0.68, 0.0, 0.106, 0.11, palette::OXIDE, 74.0, 8, 0.106, 0.0);
            }
            // Classic British red-and-white reflective dead-end chevron rail centered on carriageway end
            let cp = pt_at(0.0, kw * 0.65 + 0.24);
            let cy = y_of(cp) + h;
            let cf = Frame::new(cp[0], cy, cp[1], cap_yaw, 0.0);
            for sx in [-0.72f32, 0.72] {
                cf.box3(&mut s, sx, 0.0, 0.0, 0.08, 0.92, 0.08, palette::SLATE, 3.0);
            }
            cf.box3(&mut s, 0.0, 0.64, 0.0, 1.85, 0.28, 0.07, palette::OXIDE, 13.0);
            for sx in [-0.54f32, 0.0, 0.54] {
                cf.box3(&mut s, sx, 0.66, -0.04, 0.28, 0.22, 0.02, palette::CHALK, 74.0);
                cf.box3(&mut s, sx, 0.66, 0.04, 0.28, 0.22, 0.02, palette::CHALK, 74.0);
            }
        }
    }

    // 3C. 3D Architectural Street-Join Assets (Alley-to-Sidewalk Thresholds, Dropped-Kerb Driveways, & Chamfered Path Hubs!)
    let y_of = |p: [f32; 2]| road_macro_y(p[0], p[1]);
    for ja in &net.join_assets {
        let rx = -ja.dz; // right perpendicular to `ja.dx, ja.dz`
        let rz = ja.dx;
        let pt_at = |u: f32, v: f32| -> [f32; 2] {
            [ja.cx + rx * u + ja.dx * v, ja.cz + rz * u + ja.dz * v]
        };
        let hw = ja.half_w;
        match ja.kind {
            crate::road_solver::JoinAssetKind::AlleySidewalkMouth => {
                // M15: True oblique-angle mitered flagstone apron + street-parallel tactile strip!
                // Ensure street tangent `(stx, stz)` has positive dot product with alley right vector `(rx, rz)`.
                let dot_sr = ja.street_tx * rx + ja.street_tz * rz;
                let (stx, stz) = if dot_sr >= 0.0 {
                    (ja.street_tx, ja.street_tz)
                } else {
                    (-ja.street_tx, -ja.street_tz)
                };
                // Outward street normal pointing INTO the alley (perpendicular to parent sidewalk edge!)
                let mut snx = -stz;
                let mut snz = stx;
                if snx * ja.dx + snz * ja.dz < 0.0 {
                    snx = -snx;
                    snz = -snz;
                }
                let mhw = ja.miter_half_w.max(hw);
                let h = ja.height + 0.004;
                let flare = mhw + 0.62;
                // Street-facing edge (`p0..p1`) runs EXACTLY parallel to parent sidewalk; alley edge (`p3..p2`) tapers cleanly into the alley!
                let p0 = [ja.cx - stx * flare - snx * 0.42, ja.cz - stz * flare - snz * 0.42];
                let p1 = [ja.cx + stx * flare - snx * 0.42, ja.cz + stz * flare - snz * 0.42];
                let throat_d = 1.65 + (mhw - hw).max(0.0) * 0.65;
                let p2 = pt_at(hw + 0.12, throat_d);
                let p3 = pt_at(-(hw + 0.12), throat_d);
                s.quad(
                    [p0[0], y_of(p0) + h, p0[1]],
                    [p1[0], y_of(p1) + h, p1[1]],
                    [p2[0], y_of(p2) + h, p2[1]],
                    [p3[0], y_of(p3) + h, p3[1]],
                    flag_col,
                    13.0,
                    0.0,
                    Some([0.0, 1.0, 0.0]),
                );
                // 2) Authentic UK BS 7997 buff/cream tactile paving strip aligned STRICTLY parallel to parent street sidewalk!
                let th = h + 0.008;
                let tw = (mhw - 0.16).max(hw - 0.12);
                let t0 = [ja.cx - stx * tw - snx * 0.18, ja.cz - stz * tw - snz * 0.18];
                let t1 = [ja.cx + stx * tw - snx * 0.18, ja.cz + stz * tw - snz * 0.18];
                let t2 = [ja.cx + stx * tw + snx * 0.42, ja.cz + stz * tw + snz * 0.42];
                let t3 = [ja.cx - stx * tw + snx * 0.42, ja.cz - stz * tw + snz * 0.42];
                s.quad(
                    [t0[0], y_of(t0) + th, t0[1]],
                    [t1[0], y_of(t1) + th, t1[1]],
                    [t2[0], y_of(t2) + th, t2[1]],
                    [t3[0], y_of(t3) + th, t3[1]],
                    palette::CREAM,
                    54.0,
                    0.0,
                    Some([0.0, 1.0, 0.0]),
                );
                // 3) Pair of cast-iron anti-vehicle alley bollards set cleanly inside the alley throat (`throat_d * 0.62`)
                for &side in &[-1.0f32, 1.0f32] {
                    let bp = pt_at(side * (hw - 0.28).max(0.75), throat_d * 0.62);
                    let by = y_of(bp) + h;
                    let bf = Frame::new(bp[0], by, bp[1], 0.0, 0.0);
                    bf.cyl(&mut s, 0.0, 0.0, 0.0, 0.12, 0.14, palette::IRON, 3.0, 8, 0.11, 0.0);
                    bf.cyl(&mut s, 0.0, 0.14, 0.0, 0.09, 0.76, palette::TAR, 3.0, 8, 0.08, 0.0);
                    bf.cyl(&mut s, 0.0, 0.68, 0.0, 0.096, 0.09, palette::GOLD, 74.0, 8, 0.096, 0.0);
                    bf.cyl(&mut s, 0.0, 0.90, 0.0, 0.085, 0.06, palette::IRON, 3.0, 8, 0.04, 0.0);
                }
            }
            crate::road_solver::JoinAssetKind::DrivewayCrossover => {
                // M26: Full terrain-conforming, oblique-aligned UK dropped-kerb vehicle crossover!
                //   - Aligns front kerb edge & cheeks cleanly parallel to angled/curved parent sidewalks
                //   - Subdivided 8x6 concrete rumble-apron smoothly ramping from road (+0.032m) up to carpark/yard level (+0.095m+)
                //   - Exact bilinear triangle-height oracle (`apron_y_at`) guarantees ZERO z-fighting or hillside clipping
                //     on BOTH the segmented ACO linear storm drain AND double-dashed Give-Way markings!
                //   - Properly wound solid 3D granite cheeks (BOTH left & right lit upward identically) + flank seal!
                let dot_sr = ja.street_tx * rx + ja.street_tz * rz;
                let (stx, stz) = if dot_sr >= 0.0 {
                    (ja.street_tx, ja.street_tz)
                } else {
                    (-ja.street_tx, -ja.street_tz)
                };
                let skew = ((stx * ja.dx + stz * ja.dz) / (stx * rx + stz * rz).abs().max(0.72)).clamp(-0.42, 0.42);
                let pt_ob = |u: f32, v: f32| -> [f32; 2] {
                    // Skew street-facing half (`v <= 0.85`) parallel to parent kerb, smoothly squaring up inside lot (`v >= 2.0`)
                    let sw = ((2.0 - v) / 2.0).clamp(0.0, 1.0);
                    pt_at(u, v + u * skew * sw)
                };

                // Detect if this crossover feeds a raised paved closed zone (`carpark` / `concrete_yard` / `dock_apron` / `forecourt`)
                let mut target_lot_lift: Option<f32> = None;
                for &probe_v in &[1.4f32, 2.2, 3.0] {
                    let pp = pt_ob(0.0, probe_v);
                    for &(cz_idx, plift) in &paved_zone_lifts {
                        let cz = &net.closed_zones[cz_idx];
                        if crate::road_solver::point_in_poly(pp[0], pp[1], &cz.pts) {
                            target_lot_lift = Some(target_lot_lift.map(|m| m.max(plift)).unwrap_or(plift));
                        }
                    }
                }
                let ramp_lift = |v: f32| -> f32 {
                    if let Some(lot_l) = target_lot_lift {
                        // Smooth cubic ramp from main road carriageway (+0.032m) up to seamlessly meet carpark slab (`lot_l + 0.008m`)!
                        let t = ((v + 1.55) / 2.45).clamp(0.0, 1.0);
                        let ss = t * t * (3.0 - 2.0 * t);
                        let hi = lot_l + 0.008;
                        let base = 0.032 + (hi - 0.032) * ss;
                        // Gentle 4mm feather down at the very rear edge so transition into carpark tarmac is invisible
                        let back_t = ((v - 1.75) / 0.85).clamp(0.0, 1.0);
                        base - 0.004 * back_t
                    } else {
                        // Gentle sidewalk threshold crown (+0.032m -> +0.050m -> +0.034m) for service alley lanes
                        let t_up = ((v + 1.6) / 1.5).clamp(0.0, 1.0);
                        let t_dn = ((v - 0.3) / 1.8).clamp(0.0, 1.0);
                        let s_up = t_up * t_up * (3.0 - 2.0 * t_up);
                        let s_dn = t_dn * t_dn * (3.0 - 2.0 * t_dn);
                        0.032 + 0.018 * s_up - 0.016 * s_dn
                    }
                };

                // 1) Subdivided 8x6 terrain-conforming concrete vehicle rumble-apron
                let u_min = -(hw + 1.08);
                let u_max = hw + 1.08;
                let v_min = -1.52f32;
                let v_max = 2.45f32;
                const NU: usize = 8;
                const NV: usize = 6;
                let mut gx_pts = [[ [0.0f32; 2]; NV + 1 ]; NU + 1];
                let mut gy_pts = [[ 0.0f32; NV + 1 ]; NU + 1];
                for iu in 0..=NU {
                    let u = u_min + (u_max - u_min) * (iu as f32 / NU as f32);
                    for iv in 0..=NV {
                        let v = v_min + (v_max - v_min) * (iv as f32 / NV as f32);
                        let p = pt_ob(u, v);
                        gx_pts[iu][iv] = p;
                        gy_pts[iu][iv] = y_of(p) + ramp_lift(v);
                    }
                }
                let apron_col = tint(flag_col, 0.86);
                for iu in 0..NU {
                    for iv in 0..NV {
                        let a = gx_pts[iu][iv];
                        let b = gx_pts[iu + 1][iv];
                        let c = gx_pts[iu + 1][iv + 1];
                        let d = gx_pts[iu][iv + 1];
                        s.quad(
                            [a[0], gy_pts[iu][iv], a[1]],
                            [b[0], gy_pts[iu + 1][iv], b[1]],
                            [c[0], gy_pts[iu + 1][iv + 1], c[1]],
                            [d[0], gy_pts[iu][iv + 1], d[1]],
                            apron_col,
                            55.0,
                            0.0,
                            Some([0.0, 1.0, 0.0]),
                        );
                    }
                }
                // Exact piecewise-linear triangle height oracle matching `MeshStream::quad`'s `(a,b,c)+(c,d,a)` split!
                let apron_y_at = |u: f32, v: f32| -> f32 {
                    let fu = ((u - u_min) / (u_max - u_min)).clamp(0.0, 1.0) * NU as f32;
                    let fv = ((v - v_min) / (v_max - v_min)).clamp(0.0, 1.0) * NV as f32;
                    let iu = (fu.floor() as usize).min(NU - 1);
                    let iv = (fv.floor() as usize).min(NV - 1);
                    let su = (fu - iu as f32).clamp(0.0, 1.0);
                    let sv = (fv - iv as f32).clamp(0.0, 1.0);
                    let ya = gy_pts[iu][iv];
                    let yb = gy_pts[iu + 1][iv];
                    let yc = gy_pts[iu + 1][iv + 1];
                    let yd = gy_pts[iu][iv + 1];
                    if su >= sv {
                        ya + su * (yb - ya) + sv * (yc - yb)
                    } else {
                        ya + sv * (yd - ya) + su * (yc - yd)
                    }
                };
                let emit_apron_strip = |s: &mut MeshStream, u0: f32, u1: f32, v0: f32, v1: f32, dz_lift: f32, col: [f32; 3], mat: f32| {
                    let p0 = pt_ob(u0, v0);
                    let p1 = pt_ob(u1, v0);
                    let p2 = pt_ob(u1, v1);
                    let p3 = pt_ob(u0, v1);
                    s.quad(
                        [p0[0], apron_y_at(u0, v0) + dz_lift, p0[1]],
                        [p1[0], apron_y_at(u1, v0) + dz_lift, p1[1]],
                        [p2[0], apron_y_at(u1, v1) + dz_lift, p2[1]],
                        [p3[0], apron_y_at(u0, v1) + dz_lift, p3[1]],
                        col,
                        mat,
                        0.0,
                        Some([0.0, 1.0, 0.0]),
                    );
                };

                // 2) Terrain-conforming UK ACO linear cast-iron storm drainage trench (12 linked segments -> ZERO hillside slicing!)
                let dr_v = 0.16f32;
                let dr_u0 = -(hw + 0.04);
                let dr_u1 = hw + 0.04;
                let dr_segs = 12usize;
                for si in 0..dr_segs {
                    let ua = dr_u0 + (dr_u1 - dr_u0) * (si as f32 / dr_segs as f32);
                    let ub = dr_u0 + (dr_u1 - dr_u0) * ((si + 1) as f32 / dr_segs as f32);
                    emit_apron_strip(&mut s, ua, ub, dr_v - 0.12, dr_v + 0.12, 0.009, palette::TAR, 3.0);
                    emit_apron_strip(&mut s, ua, ub, dr_v - 0.072, dr_v + 0.072, 0.013, palette::INK, 3.0);
                }
                let n_slats = ((hw * 2.0 / 0.26).round() as usize).clamp(8, 26);
                for si in 0..=n_slats {
                    let uc = -hw + 0.04 + (si as f32 / n_slats as f32) * (hw * 2.0 - 0.08);
                    emit_apron_strip(&mut s, uc - 0.022, uc + 0.022, dr_v - 0.082, dr_v + 0.082, 0.017, palette::ZINC, 3.0);
                }

                // 3) Properly-wound solid 3D tapered granite dropped-kerb cheeks + watertight sidewalk bridge
                //    directly welding onto the parent road's curved `kerb_fillets` (`left_sw_edge` / `right_sw_edge`)!
                let emit_up_quad = |s: &mut MeshStream, a: [f32; 3], b: [f32; 3], c: [f32; 3], d: [f32; 3], col: [f32; 3], mat: f32, nrm: Option<[f32; 3]>| {
                    let ny = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]);
                    if ny >= 0.0 {
                        s.quad(a, b, c, d, col, mat, 0.0, nrm);
                    } else {
                        s.quad(a, d, c, b, col, mat, 0.0, nrm);
                    }
                };
                let to_local_uv = |p: [f32; 2]| -> (f32, f32) {
                    let lx = p[0] - ja.cx;
                    let lz = p[1] - ja.cz;
                    (lx * rx + lz * rz, lx * ja.dx + lz * ja.dz)
                };

                // Seal concave carriageway throat gap between parent junction apron & concrete crossover (`v_throat .. v_min + 0.2`)!
                let mut v_throat = v_min - 0.85;
                for sw_opt in [ja.left_sw_edge, ja.right_sw_edge].into_iter().flatten() {
                    let (_, vi) = to_local_uv(sw_opt.0);
                    v_throat = v_throat.min(vi - 0.85);
                }
                v_throat = v_throat.clamp(-6.2, v_min - 0.2);
                let throat_sub = 3usize;
                for k in 0..throat_sub {
                    let va = v_throat + (v_min + 0.22 - v_throat) * (k as f32 / throat_sub as f32);
                    let vb = v_throat + (v_min + 0.22 - v_throat) * ((k + 1) as f32 / throat_sub as f32);
                    let p0 = pt_ob(-(hw + 0.35), va);
                    let p1 = pt_ob(hw + 0.35, va);
                    let p2 = pt_ob(hw + 0.35, vb);
                    let p3 = pt_ob(-(hw + 0.35), vb);
                    emit_up_quad(
                        &mut s,
                        [p0[0], y_of(p0) + 0.017, p0[1]],
                        [p1[0], y_of(p1) + 0.017, p1[1]],
                        [p2[0], y_of(p2) + 0.017, p2[1]],
                        [p3[0], y_of(p3) + 0.017, p3[1]],
                        [0.155, 0.168, 0.215],
                        2.0,
                        Some([0.0, 1.0, 0.0]),
                    );
                }

                let cv0 = -1.16f32;
                let cv1 = 0.92f32;
                let c_sub = 4usize;
                for &side in &[-1.0f32, 1.0f32] {
                    let sw_edge = if side < 0.0 { ja.left_sw_edge } else { ja.right_sw_edge };
                    let sw_w = sw_edge
                        .map(|(pi, po)| (po[0] - pi[0]).hypot(po[1] - pi[1]).clamp(1.65, 2.55))
                        .unwrap_or(1.85);
                    let u_in = side * (hw + 0.04);
                    let u_out = side * (hw + 0.88);
                    let u_wing = side * (hw + sw_w);
                    let (u_lo, u_hi) = if u_in < u_out { (u_in, u_out) } else { (u_out, u_in) };
                    let (w_lo, w_hi) = if u_out < u_wing { (u_out, u_wing) } else { (u_wing, u_out) };
                    let h_sw = ja.height; // matches parent road sidewalk height `0.12m`!
                    let cheek_y = |u: f32, v: f32| -> f32 {
                        let p = pt_ob(u, v);
                        let t_ramp = ((u.abs() - (hw + 0.04)) / 0.84).clamp(0.0, 1.0);
                        let y_low = apron_y_at(u_in, v) + 0.010;
                        let y_high = (y_of(p) + h_sw + 0.004).max(y_low + 0.020);
                        y_low + (y_high - y_low) * t_ramp
                    };
                    // Outward upward-tilted granite ramp normal
                    let ramp_nrm = [side * -rx * 0.11, 0.994, side * -rz * 0.11];
                    for k in 0..c_sub {
                        let va = cv0 + (cv1 - cv0) * (k as f32 / c_sub as f32);
                        let vb = cv0 + (cv1 - cv0) * ((k + 1) as f32 / c_sub as f32);
                        // Sloped granite cheek top (guaranteed upward +Y winding on BOTH sides!)
                        let p00 = pt_ob(u_lo, va);
                        let p10 = pt_ob(u_hi, va);
                        let p11 = pt_ob(u_hi, vb);
                        let p01 = pt_ob(u_lo, vb);
                        emit_up_quad(
                            &mut s,
                            [p00[0], cheek_y(u_lo, va), p00[1]],
                            [p10[0], cheek_y(u_hi, va), p10[1]],
                            [p11[0], cheek_y(u_hi, vb), p11[1]],
                            [p01[0], cheek_y(u_lo, vb), p01[1]],
                            gran_col,
                            13.0,
                            Some(ramp_nrm),
                        );
                        // Full-width matching white flagstone sidewalk shoulder (`u_out .. u_wing`) flush with parent sidewalk!
                        let w00 = pt_ob(w_lo, va);
                        let w10 = pt_ob(w_hi, va);
                        let w11 = pt_ob(w_hi, vb);
                        let w01 = pt_ob(w_lo, vb);
                        let wy = |p: [f32; 2], v: f32| (y_of(p) + h_sw).max(apron_y_at(u_in, v) + 0.012);
                        emit_up_quad(
                            &mut s,
                            [w00[0], wy(w00, va), w00[1]],
                            [w10[0], wy(w10, va), w10[1]],
                            [w11[0], wy(w11, vb), w11[1]],
                            [w01[0], wy(w01, vb), w01[1]],
                            flag_col,
                            13.0,
                            Some([0.0, 1.0, 0.0]),
                        );
                        // Outer vertical stone skirt beneath `u_wing`
                        let ow0 = pt_ob(u_wing, va);
                        let ow1 = pt_ob(u_wing, vb);
                        let y_ow0 = wy(ow0, va);
                        let y_ow1 = wy(ow1, vb);
                        let out_n = [side * rx, 0.0, side * rz];
                        if side > 0.0 {
                            s.quad([ow0[0], y_ow0 - 0.38, ow0[1]], [ow1[0], y_ow1 - 0.38, ow1[1]], [ow1[0], y_ow1, ow1[1]], [ow0[0], y_ow0, ow0[1]], face_col, 13.0, 0.0, Some(out_n));
                        } else {
                            s.quad([ow1[0], y_ow1 - 0.38, ow1[1]], [ow0[0], y_ow0 - 0.38, ow0[1]], [ow0[0], y_ow0, ow0[1]], [ow1[0], y_ow1, ow1[1]], face_col, 13.0, 0.0, Some(out_n));
                        }
                    }

                    // Watertight sidewalk bridge welding parent road's curved fillet OR cross-street sidewalk `(sw_in, sw_out)`
                    // seamlessly into the cheek front `(c_in_f, c_out_f, c_wing_f)`!
                    if let Some((sw_in, sw_out)) = sw_edge {
                        let (u_sw_in, v_sw_in) = to_local_uv(sw_in);
                        let (u_sw_out, v_sw_out) = to_local_uv(sw_out);
                        let c_in_f = pt_ob(u_in, cv0);
                        let c_out_f = pt_ob(u_out, cv0);
                        let c_wing_f = pt_ob(u_wing, cv0);
                        let is_turned_in = (u_sw_out - u_sw_in) * side >= 0.35;
                        if (v_sw_in < cv0 - 0.04 || v_sw_out < cv0 - 0.04) && is_turned_in {
                            let sw_dir_x = sw_out[0] - sw_in[0];
                            let sw_dir_z = sw_out[1] - sw_in[1];
                            let sw_len = sw_dir_x.hypot(sw_dir_z).max(1e-4);
                            let kerb_frac = (0.24 / sw_len).clamp(0.08, 0.22);
                            let sw_kb = [sw_in[0] + sw_dir_x * kerb_frac, sw_in[1] + sw_dir_z * kerb_frac];
                            let b_sub = 3usize;
                            let lerp2 = |a: [f32; 2], b: [f32; 2], t: f32| [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t];
                            let y_in_end = cheek_y(u_in, cv0);
                            let y_out_end = cheek_y(u_out, cv0);
                            for bk in 0..b_sub {
                                let t0 = bk as f32 / b_sub as f32;
                                let t1 = (bk + 1) as f32 / b_sub as f32;
                                // 1) Tapered dropper granite kerbstrip (`sw_in..sw_kb` -> `c_in_f..c_out_f`)
                                let ka0 = lerp2(sw_in, c_in_f, t0);
                                let ka1 = lerp2(sw_in, c_in_f, t1);
                                let kb0 = lerp2(sw_kb, c_out_f, t0);
                                let kb1 = lerp2(sw_kb, c_out_f, t1);
                                let drop0 = ((t0 - 0.35) / 0.65).clamp(0.0, 1.0);
                                let drop1 = ((t1 - 0.35) / 0.65).clamp(0.0, 1.0);
                                let y_ka0 = (y_of(ka0) + 0.125) * (1.0 - drop0) + (y_in_end + (y_of(ka0) - y_of(c_in_f))) * drop0;
                                let y_ka1 = (y_of(ka1) + 0.125) * (1.0 - drop1) + (y_in_end + (y_of(ka1) - y_of(c_in_f))) * drop1;
                                let y_kb0 = (y_of(kb0) + h_sw) * (1.0 - t0) + y_out_end * t0;
                                let y_kb1 = (y_of(kb1) + h_sw) * (1.0 - t1) + y_out_end * t1;
                                emit_up_quad(
                                    &mut s,
                                    [ka0[0], y_ka0, ka0[1]],
                                    [kb0[0], y_kb0, kb0[1]],
                                    [kb1[0], y_kb1, kb1[1]],
                                    [ka1[0], y_ka1, ka1[1]],
                                    gran_col,
                                    13.0,
                                    Some([0.0, 1.0, 0.0]),
                                );
                                let in_n = [-side * rx, 0.0, -side * rz];
                                if side > 0.0 {
                                    s.quad([ka1[0], y_of(ka1) + 0.015, ka1[1]], [ka0[0], y_of(ka0) + 0.015, ka0[1]], [ka0[0], y_ka0, ka0[1]], [ka1[0], y_ka1, ka1[1]], face_col, 13.0, 0.0, Some(in_n));
                                } else {
                                    s.quad([ka0[0], y_of(ka0) + 0.015, ka0[1]], [ka1[0], y_of(ka1) + 0.015, ka1[1]], [ka1[0], y_ka1, ka1[1]], [ka0[0], y_ka0, ka0[1]], face_col, 13.0, 0.0, Some(in_n));
                                }
                                // 2) Matching white flagstone sidewalk body (`sw_kb..sw_out` -> `c_out_f..c_wing_f`)
                                let fa0 = kb0;
                                let fa1 = kb1;
                                let fb0 = lerp2(sw_out, c_wing_f, t0);
                                let fb1 = lerp2(sw_out, c_wing_f, t1);
                                emit_up_quad(
                                    &mut s,
                                    [fa0[0], y_of(fa0) + h_sw, fa0[1]],
                                    [fb0[0], y_of(fb0) + h_sw, fb0[1]],
                                    [fb1[0], y_of(fb1) + h_sw, fb1[1]],
                                    [fa1[0], y_of(fa1) + h_sw, fa1[1]],
                                    flag_col,
                                    13.0,
                                    Some([0.0, 1.0, 0.0]),
                                );
                                let out_n = [side * rx, 0.0, side * rz];
                                let yf0 = y_of(fb0) + h_sw;
                                let yf1 = y_of(fb1) + h_sw;
                                if side > 0.0 {
                                    s.quad([fb0[0], yf0 - 0.38, fb0[1]], [fb1[0], yf1 - 0.38, fb1[1]], [fb1[0], yf1, fb1[1]], [fb0[0], yf0, fb0[1]], face_col, 13.0, 0.0, Some(out_n));
                                } else {
                                    s.quad([fb1[0], yf1 - 0.38, fb1[1]], [fb0[0], yf0 - 0.38, fb0[1]], [fb0[0], yf0, fb0[1]], [fb1[0], yf1, fb1[1]], face_col, 13.0, 0.0, Some(out_n));
                                }
                            }
                        } else if v_sw_in < cv0 + 0.55 || v_sw_out < cv0 + 0.55 {
                            // Cross-street / oblique sidewalk end (e.g. diagonal kerb run meeting a driveway cheek!):
                            // Convex-hull fan over `{sw_in, sw_out, c_in_f, c_out_f, c_wing_f}` guarantees 100% watertight
                            // zero-bowtie corner pavement at exact sidewalk height `h_sw` + crisp stone skirts!
                            let mut pts_h = vec![sw_in, sw_out, c_in_f, c_out_f, c_wing_f];
                            pts_h.sort_by(|a, b| {
                                a[0].partial_cmp(&b[0])
                                    .unwrap_or(std::cmp::Ordering::Equal)
                                    .then_with(|| a[1].partial_cmp(&b[1]).unwrap_or(std::cmp::Ordering::Equal))
                            });
                            let cross_2d = |o: [f32; 2], a: [f32; 2], b: [f32; 2]| {
                                (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
                            };
                            let mut hull: Vec<[f32; 2]> = Vec::new();
                            for &p in &pts_h {
                                while hull.len() >= 2 && cross_2d(hull[hull.len() - 2], hull[hull.len() - 1], p) <= 1e-4 {
                                    hull.pop();
                                }
                                hull.push(p);
                            }
                            let lower_len = hull.len();
                            for &p in pts_h.iter().rev() {
                                while hull.len() > lower_len && cross_2d(hull[hull.len() - 2], hull[hull.len() - 1], p) <= 1e-4 {
                                    hull.pop();
                                }
                                hull.push(p);
                            }
                            hull.pop();
                            if hull.len() >= 3 {
                                let hc = [
                                    hull.iter().map(|q| q[0]).sum::<f32>() / hull.len() as f32,
                                    hull.iter().map(|q| q[1]).sum::<f32>() / hull.len() as f32,
                                ];
                                let y_hc = y_of(hc) + h_sw;
                                for hi in 0..hull.len() {
                                    let a = hull[hi];
                                    let b = hull[(hi + 1) % hull.len()];
                                    let ya = y_of(a) + h_sw;
                                    let yb = y_of(b) + h_sw;
                                    // Ensure upward +Y winding on every fan triangle
                                    let ny = (a[1] - hc[1]) * (b[0] - hc[0]) - (a[0] - hc[0]) * (b[1] - hc[1]);
                                    if ny >= 0.0 {
                                        s.tri([hc[0], y_hc, hc[1]], [a[0], ya, a[1]], [b[0], yb, b[1]], flag_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
                                    } else {
                                        s.tri([hc[0], y_hc, hc[1]], [b[0], yb, b[1]], [a[0], ya, a[1]], flag_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
                                    }
                                    // Vertical kerb/stone skirt beneath exposed perimeter edges
                                    let edx = b[0] - a[0];
                                    let edz = b[1] - a[1];
                                    let el = edx.hypot(edz).max(1e-4);
                                    let mx = 0.5 * (a[0] + b[0]);
                                    let mz = 0.5 * (a[1] + b[1]);
                                    let mut nx = edz / el;
                                    let mut nz = -edx / el;
                                    if (mx - hc[0]) * nx + (mz - hc[1]) * nz < 0.0 {
                                        nx = -nx;
                                        nz = -nz;
                                    }
                                    s.quad(
                                        [a[0], ya - 0.32, a[1]],
                                        [b[0], yb - 0.32, b[1]],
                                        [b[0], yb, b[1]],
                                        [a[0], ya, a[1]],
                                        face_col,
                                        13.0,
                                        0.0,
                                        Some([nx, 0.0, nz]),
                                    );
                                }
                            }
                        }
                    }

                    // Crisp front (`cv0`, only when unbridged) and back (`cv1`) vertical stone end-caps!
                    let need_front_cap = sw_edge
                        .map(|(pi, _)| to_local_uv(pi).1 >= cv0 - 0.04)
                        .unwrap_or(true);
                    for (end_v, end_n, flip, enabled) in [
                        (cv0, [-ja.dx, 0.0, -ja.dz], false, need_front_cap),
                        (cv1, [ja.dx, 0.0, ja.dz], true, true),
                    ] {
                        if !enabled {
                            continue;
                        }
                        let e0 = pt_ob(u_lo, end_v);
                        let e1 = pt_ob(u_hi, end_v);
                        let y0 = cheek_y(u_lo, end_v);
                        let y1 = cheek_y(u_hi, end_v);
                        let yb0 = y_of(e0) - 0.25;
                        let yb1 = y_of(e1) - 0.25;
                        if !flip {
                            s.quad([e0[0], yb0, e0[1]], [e1[0], yb1, e1[1]], [e1[0], y1, e1[1]], [e0[0], y0, e0[1]], face_col, 13.0, 0.0, Some(end_n));
                        } else {
                            s.quad([e1[0], yb1, e1[1]], [e0[0], yb0, e0[1]], [e0[0], y0, e0[1]], [e1[0], y1, e1[1]], face_col, 13.0, 0.0, Some(end_n));
                        }
                        // Back cap for outer sidewalk shoulder `w_lo..w_hi`
                        let s0 = pt_ob(w_lo, end_v);
                        let s1 = pt_ob(w_hi, end_v);
                        let ys0 = y_of(s0) + h_sw;
                        let ys1 = y_of(s1) + h_sw;
                        if !flip {
                            s.quad([s0[0], ys0 - 0.38, s0[1]], [s1[0], ys1 - 0.38, s1[1]], [s1[0], ys1, s1[1]], [s0[0], ys0, s0[1]], face_col, 13.0, 0.0, Some(end_n));
                        } else {
                            s.quad([s1[0], ys1 - 0.38, s1[1]], [s0[0], ys0 - 0.38, s0[1]], [s0[0], ys0, s0[1]], [s1[0], ys1, s1[1]], face_col, 13.0, 0.0, Some(end_n));
                        }
                    }
                    // Reflective steel hazard guard bollard tucked neatly on the outer granite cheek
                    let bu = side * (hw + 0.56);
                    let bv = 0.42f32;
                    let gp = pt_ob(bu, bv);
                    let gy = cheek_y(bu, bv);
                    let gf = Frame::new(gp[0], gy, gp[1], 0.0, 0.0);
                    gf.cyl(&mut s, 0.0, 0.0, 0.0, 0.11, 0.72, palette::SLATE, 3.0, 8, 0.10, 0.0);
                    gf.cyl(&mut s, 0.0, 0.48, 0.0, 0.115, 0.11, palette::GOLD, 74.0, 8, 0.115, 0.0);
                }

                // 4) Authentic UK double-dashed Give-Way road markings draped cleanly at exact `+0.014m` above apron!
                let n_dashes = ((hw * 2.0 / 0.85).floor() as usize).clamp(3, 8);
                let step = (hw * 1.82) / n_dashes as f32;
                let dash_w = step * 0.52;
                for row_v in [-0.82f32, -0.44f32] {
                    for di in 0..n_dashes {
                        let uc = -hw * 0.91 + (di as f32 + 0.5) * step;
                        emit_apron_strip(
                            &mut s,
                            uc - dash_w * 0.5,
                            uc + dash_w * 0.5,
                            row_v - 0.08,
                            row_v + 0.08,
                            0.014,
                            palette::CHALK,
                            13.0,
                        );
                    }
                }
            }
            crate::road_solver::JoinAssetKind::PathIntersection => {
                // Chamfered octagonal paving hub + dark cobble trim + recessed cast-iron drainage grate!
                let rad = (hw * 1.32).clamp(1.6, 2.8);
                let h = ja.height;
                let cy = y_of([ja.cx, ja.cz]) + h;
                let mut ring = Vec::with_capacity(8);
                for k in 0..8 {
                    let ang = (k as f32 + 0.5) * (PI * 0.25);
                    let p = pt_at(ang.cos() * rad, ang.sin() * rad);
                    ring.push([p[0], y_of(p) + h, p[1]]);
                }
                for k in 0..8 {
                    let a = ring[k];
                    let b = ring[(k + 1) % 8];
                    s.tri([ja.cx, cy, ja.cz], a, b, tint(flag_col, 1.04), 54.0, 0.0, Some([0.0, 1.0, 0.0]));
                }
                // Cast-iron square drainage grate inset neatly near the hub corner!
                let gp = pt_at(rad * 0.45, rad * 0.45);
                let g0 = [gp[0] - 0.26, y_of(gp) + h + 0.006, gp[1] - 0.26];
                let g1 = [gp[0] + 0.26, y_of(gp) + h + 0.006, gp[1] - 0.26];
                let g2 = [gp[0] + 0.26, y_of(gp) + h + 0.006, gp[1] + 0.26];
                let g3 = [gp[0] - 0.26, y_of(gp) + h + 0.006, gp[1] + 0.26];
                s.quad(g0, g1, g2, g3, palette::TAR, 3.0, 0.0, Some([0.0, 1.0, 0.0]));
            }
        }
    }

    // 4. Road ribbons (clipped strictly clear of junction aprons so NO unclipped square tarmac stubs ever stick behind curved sidewalks!)
    for r in &net.roads {
        let rib_col = if r.is_pavement_band {
            if r.half_w >= 1.5 { flag_col } else { path_col }
        } else {
            r.gt.rgb
        };
        let rib_mat = if r.is_pavement_band { 13.0 } else { 2.0 };
        for i in 0..(r.pts.len().saturating_sub(1)) {
            let (al0, bl0) = (r.left_pts[i], r.left_pts[i + 1]);
            let (ar0, br0) = (r.right_pts[i], r.right_pts[i + 1]);
            let (ac0, bc0) = (r.pts[i], r.pts[i + 1]);
            let seg_len = (bc0[0] - ac0[0]).hypot(bc0[1] - ac0[1]);
            let d_seg0 = r.dists[i];
            let d_seg1 = r.dists[i + 1];
            let d_span = (d_seg1 - d_seg0).max(1e-5);
            let sub_n = ((seg_len / 2.2).ceil() as usize).clamp(1, 8);
            for si in 0..sub_n {
                let mut t0 = si as f32 / sub_n as f32;
                let mut t1 = (si + 1) as f32 / sub_n as f32;
                // M25: Exact interval clipping against junction aprons (+0.22m tuck under `jc.y`) —
                // completely eliminates dark-green terrain hairline cracks where road ribbons meet junction aprons!
                if !r.is_pavement_band && !r.junction_clips.is_empty() {
                    let mut da = d_seg0 + d_span * t0;
                    let mut db = d_seg0 + d_span * t1;
                    let mut skipped = false;
                    for &(c0, c1) in &r.junction_clips {
                        let lo = c0 + 0.22;
                        let hi = c1 - 0.22;
                        if lo >= hi {
                            continue;
                        }
                        if da >= lo && db <= hi {
                            skipped = true;
                            break;
                        }
                        if da < lo && db > lo && db <= hi {
                            db = lo;
                        } else if da >= lo && da < hi && db > hi {
                            da = hi;
                        }
                    }
                    if skipped || db - da < 0.04 {
                        continue;
                    }
                    t0 = ((da - d_seg0) / d_span).clamp(0.0, 1.0);
                    t1 = ((db - d_seg0) / d_span).clamp(0.0, 1.0);
                }
                let lerp2 = |a: [f32; 2], b: [f32; 2], t: f32| [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t];
                let al = lerp2(al0, bl0, t0);
                let bl = lerp2(al0, bl0, t1);
                let ar = lerp2(ar0, br0, t0);
                let br = lerp2(ar0, br0, t1);
                let yal = road_macro_y(al[0], al[1]) + r.y;
                let ybl = road_macro_y(bl[0], bl[1]) + r.y;
                let yar = road_macro_y(ar[0], ar[1]) + r.y;
                let ybr = road_macro_y(br[0], br[1]) + r.y;
                if r.half_w > 3.2 {
                    let ac = lerp2(ac0, bc0, t0);
                    let bc = lerp2(ac0, bc0, t1);
                    let yac = road_macro_y(ac[0], ac[1]) + r.y;
                    let ybc = road_macro_y(bc[0], bc[1]) + r.y;
                    s.quad([al[0], yal, al[1]], [bl[0], ybl, bl[1]], [bc[0], ybc, bc[1]], [ac[0], yac, ac[1]], rib_col, rib_mat, 0.0, Some([0.0, 1.0, 0.0]));
                    s.quad([ac[0], yac, ac[1]], [bc[0], ybc, bc[1]], [br[0], ybr, br[1]], [ar[0], yar, ar[1]], rib_col, rib_mat, 0.0, Some([0.0, 1.0, 0.0]));
                } else {
                    s.quad([al[0], yal, al[1]], [bl[0], ybl, bl[1]], [br[0], ybr, br[1]], [ar[0], yar, ar[1]], rib_col, rib_mat, 0.0, Some([0.0, 1.0, 0.0]));
                }
                // Grounded concrete fascia skirts along every pedestrian path/footbridge so it NEVER hovers over banks!
                if r.is_pavement_band {
                    for (a, b, ya, yb) in [(al, bl, yal, ybl), (br, ar, ybr, yar)] {
                        s.quad([a[0], ya - 0.45, a[1]], [b[0], yb - 0.45, b[1]], [b[0], yb, b[1]], [a[0], ya, a[1]], face_col, 13.0, 0.0, None);
                    }
                    // M14: Per-2m subdivided footbridge girder + continuous safety railings spanning BOTH water AND full sloped embankments!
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
                    if over_water_or_bank {
                        for (a, b, ya, yb) in [(al, bl, yal, ybl), (ar, br, yar, ybr)] {
                            let dx = b[0] - a[0];
                            let dz = b[1] - a[1];
                            let slen = dx.hypot(dz).max(1e-4);
                            let yaw = dx.atan2(dz);
                            let mx = (a[0] + b[0]) * 0.5;
                            let mz = (a[1] + b[1]) * 0.5;
                            let ym = (ya + yb) * 0.5;
                            let f = Frame::new(mx, ym, mz, yaw, 0.0);
                            f.box3(&mut s, 0.0, -0.36, 0.0, 0.20, 0.42, slen + 0.04, palette::SLATE, 3.0);
                            f.box3(&mut s, 0.0, 0.98, 0.0, 0.08, 0.07, slen + 0.04, palette::IRON, 3.0);
                            f.box3(&mut s, 0.0, 0.52, 0.0, 0.06, 0.05, slen + 0.04, palette::IRON, 3.0);
                            f.box3(&mut s, 0.0, 0.04, -slen * 0.46, 0.08, 0.96, 0.08, palette::TAR, 3.0);
                            f.box3(&mut s, 0.0, 0.04, slen * 0.46, 0.08, 0.96, 0.08, palette::TAR, 3.0);
                        }
                    }
                }
            }
            if r.gt.markings && i % 2 == 0 {
                let d_mid = (r.dists[i] + r.dists[i + 1]) * 0.5;
                let in_junction = r
                    .junction_clips
                    .iter()
                    .any(|&(c0, c1)| d_mid >= c0 - 1.6 && d_mid <= c1 + 1.6);
                if in_junction {
                    continue;
                }
                let p0 = r.pts[i];
                let p1 = r.pts[i + 1];
                let mx = (p0[0] + p1[0]) * 0.5;
                let mz = (p0[1] + p1[1]) * 0.5;
                let near_crossing = net.junctions.iter().any(|jc| {
                    jc.crossings
                        .iter()
                        .any(|zc| (mx - zc.cx).hypot(mz - zc.cz) < 3.4)
                });
                if near_crossing {
                    continue;
                }
                let mut dx = p1[0] - p0[0];
                let mut dz = p1[1] - p0[1];
                let l = dx.hypot(dz).max(1e-5);
                dx /= l;
                dz /= l;
                let nx = -dz * 0.08;
                let nz = dx * 0.08;
                let my0 = road_macro_y(p0[0], p0[1]) + r.y + 0.015;
                let my1 = road_macro_y(p1[0], p1[1]) + r.y + 0.015;
                s.quad([p0[0] - nx, my0, p0[1] - nz], [p1[0] - nx, my1, p1[1] - nz], [p1[0] + nx, my1, p1[1] + nz], [p0[0] + nx, my0, p0[1] + nz], palette::CHALK, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
            }
        }
    }

    // 5. Unified Junction Aprons (ear-clipped + <=2.4m subdivided so curved terrain NEVER pokes through!) + Curved Corner Sidewalks + Stop Bars + Crossings
    for jc in &net.junctions {
        if jc.apron_pts.len() >= 3 {
            let mut sub_tris: Vec<[[f32; 2]; 3]> = Vec::new();
            let ear_tris = triangulate_poly_2d(&jc.apron_pts);
            if !ear_tris.is_empty() {
                for tri in ear_tris {
                    subdivide_tri_2d(tri, 2.4, &mut sub_tris, 0);
                }
            } else {
                let mut cx = 0.0f32;
                let mut cz = 0.0f32;
                for p in &jc.apron_pts {
                    cx += p[0];
                    cz += p[1];
                }
                cx /= jc.apron_pts.len() as f32;
                cz /= jc.apron_pts.len() as f32;
                for i in 0..jc.apron_pts.len() {
                    let a = jc.apron_pts[i];
                    let b = jc.apron_pts[(i + 1) % jc.apron_pts.len()];
                    subdivide_tri_2d([[cx, cz], a, b], 2.4, &mut sub_tris, 0);
                }
            }
            for [a, b, c] in sub_tris {
                let ya = road_macro_y(a[0], a[1]) + jc.y;
                let yb = road_macro_y(b[0], b[1]) + jc.y;
                let yc = road_macro_y(c[0], c[1]) + jc.y;
                s.tri([a[0], ya, a[1]], [b[0], yb, b[1]], [c[0], yc, c[1]], jc.rgb, 2.0, 0.0, Some([0.0, 1.0, 0.0]));
            }
            for kf in &jc.kerb_fillets {
                if kf.arc.len() < 2 || kf.outer_arc.len() != kf.arc.len() {
                    continue;
                }
                let top_col = if kf.is_tarmac { flag_col } else { path_col };
                let n_seg = kf.arc.len() - 1;
                for i in 0..n_seg {
                    if i < kf.flags.len() && !kf.flags[i] {
                        continue;
                    }
                    let a = kf.arc[i];
                    let b = kf.arc[i + 1];
                    let ao = kf.outer_arc[i];
                    let bo = kf.outer_arc[i + 1];
                    let ha = kf.h_start + (kf.h_end - kf.h_start) * (i as f32 / n_seg as f32);
                    let hb = kf.h_start + (kf.h_end - kf.h_start) * ((i + 1) as f32 / n_seg as f32);
                    let lerp_k = |ip: [f32; 2], op: [f32; 2]| {
                        let d = (op[0] - ip[0]).hypot(op[1] - ip[1]).max(1e-4);
                        let frac = (kf.kerb_w / d).min(0.65);
                        [ip[0] + (op[0] - ip[0]) * frac, ip[1] + (op[1] - ip[1]) * frac]
                    };
                    let ak = lerp_k(a, ao);
                    let bk = lerp_k(b, bo);
                    let ya = road_macro_y(a[0], a[1]);
                    let yb = road_macro_y(b[0], b[1]);
                    let yak = road_macro_y(ak[0], ak[1]);
                    let ybk = road_macro_y(bk[0], bk[1]);
                    let yao = road_macro_y(ao[0], ao[1]);
                    let ybo = road_macro_y(bo[0], bo[1]);
                    s.quad([a[0], ya + ha + 0.008, a[1]], [b[0], yb + hb + 0.008, b[1]], [bk[0], ybk + hb + 0.008, bk[1]], [ak[0], yak + ha + 0.008, ak[1]], gran_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
                    s.quad([ak[0], yak + ha, ak[1]], [bk[0], ybk + hb, bk[1]], [bo[0], ybo + hb, bo[1]], [ao[0], yao + ha, ao[1]], top_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
                    s.quad([a[0], ya + 0.015, a[1]], [b[0], yb + 0.015, b[1]], [b[0], yb + hb + 0.008, b[1]], [a[0], ya + ha + 0.008, a[1]], face_col, 13.0, 0.0, None);
                    s.quad([ao[0], yao - 0.55, ao[1]], [bo[0], ybo - 0.55, bo[1]], [bo[0], ybo + hb, bo[1]], [ao[0], yao + ha, ao[1]], face_col, 13.0, 0.0, None);
                }
            }
        }
        let my_off = 0.068f32;
        for sb in &jc.stop_bars {
            let nx = -sb.dz;
            let nz = sb.dx;
            for &(u0, u1) in &[(-sb.half_w, 0.0f32), (0.0, sb.half_w)] {
                let p0 = [sb.cx + nx * u0 - sb.dx * 0.16, sb.cz + nz * u0 - sb.dz * 0.16];
                let p1 = [sb.cx + nx * u1 - sb.dx * 0.16, sb.cz + nz * u1 - sb.dz * 0.16];
                let p2 = [sb.cx + nx * u1 + sb.dx * 0.16, sb.cz + nz * u1 + sb.dz * 0.16];
                let p3 = [sb.cx + nx * u0 + sb.dx * 0.16, sb.cz + nz * u0 + sb.dz * 0.16];
                s.quad(
                    [p0[0], road_macro_y(p0[0], p0[1]) + my_off, p0[1]],
                    [p1[0], road_macro_y(p1[0], p1[1]) + my_off, p1[1]],
                    [p2[0], road_macro_y(p2[0], p2[1]) + my_off, p2[1]],
                    [p3[0], road_macro_y(p3[0], p3[1]) + my_off, p3[1]],
                    palette::CHALK, 13.0, 0.0, Some([0.0, 1.0, 0.0]),
                );
            }
        }
        for zc in &jc.crossings {
            let nx = -zc.dz;
            let nz = zc.dx;
            let n = ((zc.half_w * 2.0 / 0.85) as usize).max(4);
            for k in 0..n {
                let u = -zc.half_w + (k as f32 + 0.5) * (zc.half_w * 2.0 / n as f32);
                let px = zc.cx + nx * u;
                let pz = zc.cz + nz * u;
                let sw = 0.22;
                let sl = 1.15;
                let p0 = [px - nx * sw - zc.dx * sl, pz - nz * sw - zc.dz * sl];
                let p1 = [px + nx * sw - zc.dx * sl, pz + nz * sw - zc.dz * sl];
                let p2 = [px + nx * sw + zc.dx * sl, pz + nz * sw + zc.dz * sl];
                let p3 = [px - nx * sw + zc.dx * sl, pz - nz * sw + zc.dz * sl];
                s.quad(
                    [p0[0], road_macro_y(p0[0], p0[1]) + my_off, p0[1]],
                    [p1[0], road_macro_y(p1[0], p1[1]) + my_off, p1[1]],
                    [p2[0], road_macro_y(p2[0], p2[1]) + my_off, p2[1]],
                    [p3[0], road_macro_y(p3[0], p3[1]) + my_off, p3[1]],
                    palette::CHALK, 13.0, 0.0, Some([0.0, 1.0, 0.0]),
                );
            }
        }
    }

    // 6. Gas Station Forecourt IN / OUT Dropped-Kerb Crossovers + Car Park Bay Markings & Wheel-Stops
    let urban = &solved.urban;
    for co in &urban.forecourt_crossovers {
        let cy = road_macro_y(co.cx, co.cz);
        let f = Frame::new(co.cx, cy, co.cz, co.angle, 0.0);
        // Solid concrete under-apron so crossover ramp seamlessly bridges any roadside grade!
        f.box3(&mut s, 0.0, -0.55, 0.0, co.width + 0.10, 0.58, co.depth, palette::SMOKE, 55.0);
        f.box3(&mut s, 0.0, 0.028, 0.0, co.width, 0.030, co.depth, [0.15, 0.17, 0.22], 2.0);
        for side in [-1.0f32, 1.0f32] {
            f.box3(&mut s, side * (co.width * 0.5 + 0.15), 0.015, 0.0, 0.30, 0.075, co.depth - 0.12, [0.56, 0.58, 0.62], 13.0);
        }
        f.box3(&mut s, 0.0, 0.060, -co.depth * 0.5 + 0.24, co.width - 0.25, 0.006, 0.16, palette::GOLD, 13.0);
        let dir = if co.is_in { 1.0f32 } else { -1.0f32 };
        f.box3(&mut s, 0.0, 0.061, 0.0, 0.24, 0.006, 1.45, palette::CHALK, 13.0);
        for side in [-1.0f32, 1.0f32] {
            let af = f.local(side * 0.32, 0.061, dir * 0.44, side * dir * 0.68, 0.0);
            af.box3(&mut s, 0.0, 0.0, 0.0, 0.20, 0.006, 0.78, palette::CHALK, 13.0);
        }
    }
    for bl in &urban.bay_lines {
        let mut dx = bl.bx - bl.ax;
        let mut dz = bl.bz - bl.az;
        let l = dx.hypot(dz).max(1e-5);
        dx /= l;
        dz /= l;
        let nx = -dz * 0.06;
        let nz = dx * 0.06;
        let ya = terrain.macro_height(bl.ax, bl.az) + 0.105;
        let yb = terrain.macro_height(bl.bx, bl.bz) + 0.105;
        s.quad([bl.ax - nx, ya, bl.az - nz], [bl.bx - nx, yb, bl.bz - nz], [bl.bx + nx, yb, bl.bz + nz], [bl.ax + nx, ya, bl.az + nz], palette::CHALK, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
    }
    for ws in &urban.wheel_stops {
        let wy = terrain.macro_height(ws.cx, ws.cz) + 0.092;
        let f = Frame::new(ws.cx, wy, ws.cz, ws.angle, 0.0);
        f.box3(&mut s, 0.0, 0.0, 0.0, 1.72, 0.14, 0.18, palette::ZINC, 55.0);
        f.box3(&mut s, 0.0, 0.13, 0.0, 0.55, 0.02, 0.19, palette::GOLD, 13.0);
    }

    // 7. Buildings (Modular WFC + Sloped Plinth Foundations, Basement Vents, Entrance Steps & 3D Furnished Interiors + Loot!)
    for b in &solved.buildings {
        build_building(&mut s, b, terrain);
        for ip in &b.interior_props {
            s.add_asset(
                assets,
                ip.source,
                ip.asset_id,
                ip.wx,
                b.base_y + ip.y,
                ip.wz,
                ip.angle,
                ip.scale,
                // Preview only. Native pickup meshes carry live open/empty states.
                if ip.is_loot {4.0} else {1.0},
                ip.bounds,
            );
        }
    }

    // 7B. M22 Elastic Masonry Party-Wall Wedges (seals curved convex/concave flush shopfront & terrace seams cleanly!)
    for pw in &solved.party_wedges {
        let mut q = pw.quad;
        // Ensure consistent CCW winding in XZ (`cross > 0`) for outward-facing masonry walls
        let cross = (q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[1][1] - q[0][1]) * (q[2][0] - q[0][0]);
        if cross < 0.0 {
            q.swap(0, 1);
            q.swap(2, 3);
        }
        let y_bot = pw.min_ground_y - 0.85;
        let y0 = pw.base_y;
        let y_top = pw.base_y + pw.wall_height;
        let wcol = tint(paint_rgb(&pw.paint), 0.94);
        let wmat = cladding_mat(&pw.cladding);
        let roof_col = if pw.is_slate_roof { palette::SLATE } else { palette::TAR };

        // 4 vertical faces: stone foundation plinth + brickwork/masonry prism + coping band
        for k in 0..4 {
            let a = q[k];
            let b = q[(k + 1) % 4];
            if (b[0] - a[0]).hypot(b[1] - a[1]) < 0.02 {
                continue;
            }
            s.quad([a[0], y_bot, a[1]], [b[0], y_bot, b[1]], [b[0], y0, b[1]], [a[0], y0, a[1]], palette::SMOKE, 55.0, 1.0, None);
            s.quad([a[0], y0, a[1]], [b[0], y0, b[1]], [b[0], y_top, b[1]], [a[0], y_top, a[1]], wcol, wmat, 1.0, None);
            s.quad([a[0], y_top, a[1]], [b[0], y_top, b[1]], [b[0], y_top + 0.22, b[1]], [a[0], y_top + 0.22, a[1]], palette::IRON, 13.0, 2.0, None);
        }
        // Layer-2 bridged roof cap (hides cleanly when Roofs OFF!):
        // Pitched slate gable bridge for terraced/gable roofs; crisp flat parapet deck for commercial/flat roofs!
        if pw.is_slate_roof {
            let depth_m = (0.5 * ((q[3][0] - q[0][0]).hypot(q[3][1] - q[0][1]) + (q[2][0] - q[1][0]).hypot(q[2][1] - q[1][1]))).max(3.0);
            let rise = ((depth_m + 0.46) * 0.36).min(4.6);
            let r_a = [0.5 * (q[0][0] + q[3][0]), y_top + 0.22 + rise, 0.5 * (q[0][1] + q[3][1])];
            let r_b = [0.5 * (q[1][0] + q[2][0]), y_top + 0.22 + rise, 0.5 * (q[1][1] + q[2][1])];
            let f_a = [q[0][0], y_top + 0.22, q[0][1]];
            let f_b = [q[1][0], y_top + 0.22, q[1][1]];
            let b_b = [q[2][0], y_top + 0.22, q[2][1]];
            let b_a = [q[3][0], y_top + 0.22, q[3][1]];
            // Front & rear pitched slate roof slopes flowing continuously between both curved gable roofs!
            s.quad(f_a, f_b, r_b, r_a, palette::SLATE, 13.0, 2.0, None);
            s.quad(r_a, r_b, b_b, b_a, tint(palette::SLATE, 0.90), 13.0, 2.0, None);
            // Seal side gable triangles so zero daylight peeks beneath the roof ridge
            s.tri(f_a, r_a, b_a, wcol, wmat, 2.0, None);
            s.tri(b_b, r_b, f_b, wcol, wmat, 2.0, None);
        } else {
            s.quad(
                [q[0][0], y_top + 0.22, q[0][1]],
                [q[1][0], y_top + 0.22, q[1][1]],
                [q[2][0], y_top + 0.22, q[2][1]],
                [q[3][0], y_top + 0.22, q[3][1]],
                roof_col,
                13.0,
                2.0,
                Some([0.0, 1.0, 0.0]),
            );
        }
        // Authentic British cast-iron rainwater downpipe tucked into the street-facing masonry pilaster seam!
        if pw.front_gap >= 0.14 {
            let fm = [0.5 * (pw.quad[0][0] + pw.quad[1][0]), 0.5 * (pw.quad[0][1] + pw.quad[1][1])];
            let rm = [0.5 * (pw.quad[2][0] + pw.quad[3][0]), 0.5 * (pw.quad[2][1] + pw.quad[3][1])];
            let mut fnx = fm[0] - rm[0];
            let mut fnz = fm[1] - rm[1];
            let fl = fnx.hypot(fnz).max(1e-4);
            fnx /= fl;
            fnz /= fl;
            let df = Frame::new(fm[0] + fnx * 0.05, y0, fm[1] + fnz * 0.05, 0.0, 1.0);
            df.cyl(&mut s, 0.0, 0.0, 0.0, 0.055, pw.wall_height, palette::TAR, 3.0, 6, 0.055, 1.0);
        }
    }

    // 7C. M22/M23 Curved Flagstone Sidewalk-to-Plinth, Party-Wall & Alley-Spandrel Aprons!
    // Ensure consistent upward-facing winding on every apron quad + emit side curbs ONLY on outer ends!
    for ap in &solved.flush_aprons {
        let mut q = ap.quad;
        // Ensure non-degenerate & upward-facing winding (positive signed area in X-Z so normal points +Y!)
        let area2 = (q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[1][1] - q[0][1]) * (q[2][0] - q[0][0])
            + (q[2][0] - q[0][0]) * (q[3][1] - q[0][1]) - (q[2][1] - q[0][1]) * (q[3][0] - q[0][0]);
        if area2.abs() < 0.02 {
            continue;
        }
        // Check for bow-tie twist by testing opposite edges; untwist if needed
        let cross2 = |a: [f32; 2], b: [f32; 2], c: [f32; 2]| -> f32 {
            (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        };
        if cross2(q[0], q[1], q[2]) * cross2(q[0], q[2], q[3]) < 0.0 {
            q.swap(2, 3);
        }
        let h = ap.height - 0.002;
        let y0 = road_macro_y(q[0][0], q[0][1]) + h;
        let y1 = road_macro_y(q[1][0], q[1][1]) + h;
        let y2 = road_macro_y(q[2][0], q[2][1]) + h;
        let y3 = road_macro_y(q[3][0], q[3][1]) + h;
        let p0 = [q[0][0], y0, q[0][1]];
        let p1 = [q[1][0], y1, q[1][1]];
        let p2 = [q[2][0], y2, q[2][1]];
        let p3 = [q[3][0], y3, q[3][1]];
        // Check XZ normal sign so front-face culling never hides a spandrel quad!
        let n_y = (p1[2] - p0[2]) * (p2[0] - p0[0]) - (p1[0] - p0[0]) * (p2[2] - p0[2]);
        if n_y >= 0.0 {
            s.quad(p0, p1, p2, p3, flag_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
        } else {
            s.quad(p0, p3, p2, p1, flag_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
        }
        if ap.skirt_right {
            s.quad([q[1][0], y1 - 0.40, q[1][1]], [q[2][0], y2 - 0.40, q[2][1]], [q[2][0], y2, q[2][1]], [q[1][0], y1, q[1][1]], face_col, 13.0, 0.0, None);
        }
        if ap.skirt_left {
            s.quad([q[3][0], y3 - 0.40, q[3][1]], [q[0][0], y0 - 0.40, q[0][1]], [q[0][0], y0, q[0][1]], [q[3][0], y3, q[3][1]], face_col, 13.0, 0.0, None);
        }
    }

    // 8. M3 Exact Door-Anchored Flagstone Garden & Entrance Footpaths!
    for dp in &urban.door_paths {
        let dx = dp.bx - dp.ax;
        let dz = dp.bz - dp.az;
        let len = dx.hypot(dz);
        if len < 0.6 {
            continue;
        }
        let ux = dx / len;
        let uz = dz / len;
        let rx = -uz;
        let rz = ux;
        let hw = dp.width.max(1.38) * 0.5;
        let n_seg = ((len / 1.4).ceil() as usize).clamp(2, 16);
        let stone_col = [0.46, 0.48, 0.52];
        let edge_col = [0.34, 0.36, 0.40];
        // M16: Dressed concrete doorstep threshold apron anchored flush at the doorway start `(dp.ax, dp.az)`!
        let dp_yaw = ux.atan2(uz);
        let dpy = terrain.macro_height(dp.ax, dp.az).max(terrain.height(dp.ax, dp.az));
        let tf = Frame::new(dp.ax + ux * 0.24, dpy, dp.az + uz * 0.24, dp_yaw, 0.0);
        tf.box3(&mut s, 0.0, -0.22, 0.0, hw * 2.0 + 0.26, 0.31, 0.56, palette::ZINC, 55.0);
        for k in 0..n_seg {
            let t0 = k as f32 / n_seg as f32;
            let t1 = (k + 1) as f32 / n_seg as f32;
            let a = [dp.ax + dx * t0, dp.az + dz * t0];
            let b = [dp.ax + dx * t1, dp.az + dz * t1];
            let al = [a[0] - rx * hw, a[1] - rz * hw];
            let ar = [a[0] + rx * hw, a[1] + rz * hw];
            let bl = [b[0] - rx * hw, b[1] - rz * hw];
            let br = [b[0] + rx * hw, b[1] + rz * hw];
            let h_off = 0.068;
            let yal = terrain.macro_height(al[0], al[1]).max(terrain.height(al[0], al[1])) + h_off;
            let yar = terrain.macro_height(ar[0], ar[1]).max(terrain.height(ar[0], ar[1])) + h_off;
            let ybl = terrain.macro_height(bl[0], bl[1]).max(terrain.height(bl[0], bl[1])) + h_off;
            let ybr = terrain.macro_height(br[0], br[1]).max(terrain.height(br[0], br[1])) + h_off;
            s.quad([al[0], yal, al[1]], [ar[0], yar, ar[1]], [br[0], ybr, br[1]], [bl[0], ybl, bl[1]], stone_col, 13.0, 0.0, Some([0.0, 1.0, 0.0]));
            // Grounded stone curbing skirts on both edges so slopes never expose floating edges
            s.quad([al[0], yal - 0.24, al[1]], [bl[0], ybl - 0.24, bl[1]], [bl[0], ybl, bl[1]], [al[0], yal, al[1]], edge_col, 13.0, 0.0, None);
            s.quad([br[0], ybr - 0.24, br[1]], [ar[0], yar - 0.24, ar[1]], [ar[0], yar, ar[1]], [br[0], ybr, br[1]], edge_col, 13.0, 0.0, None);
        }
    }

    // 8B. M2/M16 Unified Terrain-Hugging Smoothed Walls, Host-Matched Gates & 90° Masonry Corner Piers!
    for rw in &urban.resolved_walls {
        let host_wall = if rw.wall_type == "iron_gate" {
            urban
                .resolved_walls
                .iter()
                .find(|ow| {
                    !wall_spec(&ow.wall_type).is_gate
                        && ((ow.ax - rw.ax).hypot(ow.az - rw.az) < 0.85
                            || (ow.bx - rw.ax).hypot(ow.bz - rw.az) < 0.85
                            || (ow.ax - rw.bx).hypot(ow.az - rw.bz) < 0.85
                            || (ow.bx - rw.bx).hypot(ow.bz - rw.bz) < 0.85)
                })
                .map(|ow| ow.wall_type.as_str())
        } else {
            None
        };
        build_wall_segment_with_host(&mut s, rw.ax, rw.az, rw.bx, rw.bz, &rw.wall_type, None, host_wall, terrain);
    }
    // M16: Emit dedicated square stone-capped corner piers at every solid wall-to-wall 30°..150° corner
    // so thick walls NEVER swallow their own corner post!
    let mut corner_piers: Vec<[f32; 2]> = Vec::new();
    for i in 0..urban.resolved_walls.len() {
        let wi = &urban.resolved_walls[i];
        let si = wall_spec(&wi.wall_type);
        if si.is_gate || !si.posts {
            continue;
        }
        let dxi = wi.bx - wi.ax;
        let dzi = wi.bz - wi.az;
        let li = dxi.hypot(dzi).max(1e-4);
        let ui = [dxi / li, dzi / li];
        for j in (i + 1)..urban.resolved_walls.len() {
            let wj = &urban.resolved_walls[j];
            let sj = wall_spec(&wj.wall_type);
            if sj.is_gate || !sj.posts {
                continue;
            }
            let dxj = wj.bx - wj.ax;
            let dzj = wj.bz - wj.az;
            let lj = dxj.hypot(dzj).max(1e-4);
            let uj = [dxj / lj, dzj / lj];
            if (ui[0] * uj[0] + ui[1] * uj[1]).abs() > 0.86 {
                continue;
            }
            for pi in [[wi.ax, wi.az], [wi.bx, wi.bz]] {
                for pj in [[wj.ax, wj.az], [wj.bx, wj.bz]] {
                    if (pi[0] - pj[0]).hypot(pi[1] - pj[1]) < 0.35 {
                        let cp = [0.5 * (pi[0] + pj[0]), 0.5 * (pi[1] + pj[1])];
                        if !corner_piers.iter().any(|c| (c[0] - cp[0]).hypot(c[1] - cp[1]) < 0.55) {
                            corner_piers.push(cp);
                            let h = si.height.max(sj.height);
                            let pw = si.thickness.max(sj.thickness) + 0.24;
                            let cy = terrain.height(cp[0], cp[1]);
                            let cf = Frame::new(cp[0], cy, cp[1], 0.0, 1.0);
                            // Match the wall's structural post material (`si.cap`) so 90° corners show a crisp visible stone/concrete pier!
                            let pier_col = if wi.wall_type == "brick_wall" || wi.wall_type == "precast_wall" {
                                si.cap
                            } else {
                                si.color
                            };
                            cf.box3(&mut s, 0.0, -0.55, 0.0, pw, h + 0.72, pw, pier_col, 55.0);
                            cf.box3(&mut s, 0.0, h + 0.17, 0.0, pw + 0.10, 0.11, pw + 0.10, palette::CHALK, 13.0);
                        }
                    }
                }
            }
        }
    }

    // 9. Tactical Roadblocks grounded flush on sloped road & bridge surfaces
    for rb in &urban.roadblocks {
        let ry = terrain.road_height(rb.cx, rb.cz) + 0.025;
        let f = Frame::new(rb.cx, ry, rb.cz, rb.angle, 1.0);
        let span = (rb.half_w * 1.65).clamp(4.0, 7.6);
        let n = ((span / 2.2).floor() as i32).max(2);
        for i in 0..n {
            let u = -span * 0.5 + (i as f32 + 0.5) * (span / n as f32);
            let z_stagger = if i % 2 == 0 { -0.55 } else { 0.55 };
            f.box3(&mut s, u, -0.20, z_stagger, 1.85, 1.12, 0.56, palette::SMOKE, 55.0);
            f.box3(&mut s, u, 0.92, z_stagger, 1.75, 0.10, 0.28, palette::GOLD, 13.0);
        }
        f.cyl(&mut s, -span * 0.42, 0.92, -0.55, 0.08, 0.26, palette::GOLD, 74.0, 8, 0.08, 1.0);
    }

    // Use the same crown and material as the visible ground layer. Offsets
    // explicitly authored for roof equipment still use the terrain datum.
    let ground=|x,z|terrain.surface(net,x,z);
    for p in &scene.props {
        let py = if p.y.abs()>0.001 {terrain.height(p.x,p.z)+p.y} else {ground(p.x,p.z)};
        s.add_asset(assets, &p.source, &p.asset_id, p.x, py, p.z, p.angle, p.scale, 1.0, p.bounds);
    }
    for ap in &urban.auto_props {
        let is_vehicle = ap.kind == "street_car" || ap.kind == "carpark_car" || ap.asset_id == "truck" || ap.asset_id == "van";
        let model=crate::assets::size(ap.source,ap.asset_id,ap.bounds);
        let ground_y=if ap.kind=="street_car" {
            terrain.road_height(ap.x, ap.z) + 0.02
        }else {
            ground(ap.x,ap.z) - if crate::dressing::organic(ap.asset_id) {0.09}else{0.}
        }-(model.center[1]-model.bounds[1]*0.5)*ap.scale;
        // M9: Authentic 1980s British vehicle paintwork palette so carparks & streets have rich color variety!
        let car_tint = if is_vehicle || ap.asset_id == "saloon" {
            const CAR_PALETTE: [[f32; 3]; 10] = [
                [0.24, 0.34, 0.48], // 80s Slate Blue
                [0.32, 0.39, 0.26], // British Olive Drab
                [0.54, 0.19, 0.18], // Oxblood Maroon
                [0.72, 0.58, 0.24], // Mustard Ochre
                [0.19, 0.24, 0.36], // Faded Navy
                [0.58, 0.32, 0.20], // Rust Terracotta
                [0.44, 0.50, 0.45], // Sage Grey
                [0.26, 0.27, 0.30], // Charcoal Graphite
                [0.82, 0.78, 0.68], // Classic Cream
                [0.78, 0.52, 0.18], // Retro Amber / Taxi
            ];
            let ch = (((ap.x * 7.3).round() as i32).wrapping_mul(374761393)
                ^ ((ap.z * 7.3).round() as i32).wrapping_mul(668265263)) as u32;
            Some(CAR_PALETTE[(ch as usize) % CAR_PALETTE.len()])
        } else {
            None
        };
        s.add_asset_tinted(assets, ap.source, ap.asset_id, ap.x, ground_y + ap.y, ap.z, ap.angle, ap.scale, if matches!(ap.kind,"yard_loot"|"loot"){4.}else{1.}, ap.bounds, car_tint);
    }

    // 10B. 1980s British Swan-Neck Streetlights (grounded on sidewalks, sleek curved outreach arm + glowing sodium/cyan luminaire!)
    for sl in &urban.street_lamps {
        let base_y = terrain.road_height(sl.x, sl.z) + 0.14;
        let f = Frame::new(sl.x, base_y, sl.z, sl.angle, 1.0);
        // Cast-iron plinth base + tapering fluted column (5.35m tall!)
        f.cyl(&mut s, 0.0, -0.30, 0.0, 0.14, 1.15, palette::TAR, 3.0, 8, 0.11, 1.0);
        f.cyl(&mut s, 0.0, 0.85, 0.0, 0.085, 4.10, palette::SLATE, 3.0, 8, 0.055, 1.0);
        // Smooth swept 3-segment swan-neck outreach bracket curving up and +1.35m over the carriageway (+Z in local frame)
        let arm_pts = [
            [0.0f32, 4.88f32, 0.0f32],
            [0.0, 5.24, 0.42],
            [0.0, 5.42, 0.92],
            [0.0, 5.44, 1.32],
        ];
        for k in 0..3 {
            let a = f.pt(arm_pts[k][0], arm_pts[k][1], arm_pts[k][2]);
            let b = f.pt(arm_pts[k + 1][0], arm_pts[k + 1][1], arm_pts[k + 1][2]);
            let r = 0.042 - k as f32 * 0.005;
            let perp = f.pt(r, arm_pts[k][1], arm_pts[k][2]);
            let rx = perp[0] - a[0];
            let rz = perp[2] - a[2];
            // 4-sided tubular bracket segment
            s.quad([a[0] - rx, a[1] - r, a[2] - rz], [b[0] - rx, b[1] - r, b[2] - rz], [b[0] - rx, b[1] + r, b[2] - rz], [a[0] - rx, a[1] + r, a[2] - rz], palette::SLATE, 3.0, 1.0, None);
            s.quad([a[0] + rx, a[1] - r, a[2] + rz], [b[0] + rx, b[1] - r, b[2] + rz], [b[0] + rx, b[1] + r, b[2] + rz], [a[0] + rx, a[1] + r, a[2] + rz], palette::SLATE, 3.0, 1.0, None);
            s.quad([a[0] - rx, a[1] + r, a[2] - rz], [b[0] - rx, b[1] + r, b[2] - rz], [b[0] + rx, b[1] + r, b[2] + rz], [a[0] + rx, a[1] + r, a[2] + rz], palette::SLATE, 3.0, 1.0, Some([0.0, 1.0, 0.0]));
            s.quad([a[0] - rx, a[1] - r, a[2] - rz], [b[0] - rx, b[1] - r, b[2] - rz], [b[0] + rx, b[1] - r, b[2] + rz], [a[0] + rx, a[1] - r, a[2] + rz], palette::TAR, 3.0, 1.0, Some([0.0, -1.0, 0.0]));
        }
        // Ribbed aluminum lantern canopy + glowing warm 80s low-pressure sodium-amber / retro-cyan bowl diffuser (mat 74!)
        f.box3(&mut s, 0.0, 5.36, 1.38, 0.34, 0.13, 0.66, palette::ZINC, 3.0);
        let bulb_col = if sl.warm { [1.0, 0.80, 0.38] } else { [0.56, 0.94, 1.0] };
        f.box3(&mut s, 0.0, 5.24, 1.40, 0.28, 0.13, 0.54, bulb_col, 74.0);
    }

    // 10C. Creosoted Wooden Telegraph / Utility Poles with Twin Crossarms, Crisp V-Braces & White Porcelain Insulators!
    for tp in &urban.telegraph_poles {
        let base_y = terrain.road_height(tp.x, tp.z) + 0.14;
        let f = Frame::new(tp.x, base_y, tp.z, tp.street_yaw, 1.0);
        let h = tp.arm_h + 0.55;
        // Tapering creosoted oak pole grounded cleanly into sidewalk
        f.cyl(&mut s, 0.0, -0.40, 0.0, 0.15, h + 0.40, [0.22, 0.16, 0.12], 57.0, 8, 0.10, 1.0);
        // Primary upper wooden crossarm (2.10m wide perpendicular to street -> local X axis!)
        f.box3(&mut s, 0.0, tp.arm_h - 0.06, 0.0, 2.12, 0.13, 0.14, [0.28, 0.21, 0.15], 57.0);
        // Secondary lower telecom service crossarm (1.28m wide at arm_h - 0.54m)
        f.box3(&mut s, 0.0, tp.arm_h - 0.58, 0.0, 1.28, 0.10, 0.12, [0.28, 0.21, 0.15], 57.0);
        // Crisp 3D diagonal iron V-braces supporting the main crossarm (visible from every viewing angle!)
        for side in [-1.0f32, 1.0f32] {
            let a = f.pt(0.0, tp.arm_h - 0.54, 0.0);
            let b = f.pt(side * 0.72, tp.arm_h - 0.04, 0.0);
            let nz = f.pt(0.0, tp.arm_h - 0.54, 0.035);
            let dxz = nz[0] - a[0];
            let dzz = nz[2] - a[2];
            s.quad([a[0], a[1] - 0.035, a[2]], [b[0], b[1] - 0.035, b[2]], [b[0], b[1] + 0.035, b[2]], [a[0], a[1] + 0.035, a[2]], palette::IRON, 3.0, 1.0, None);
            s.quad([a[0] - dxz, a[1], a[2] - dzz], [b[0] - dxz, b[1], b[2] - dzz], [b[0] + dxz, b[1], b[2] + dzz], [a[0] + dxz, a[1], a[2] + dzz], palette::IRON, 3.0, 1.0, None);
        }
        // 3 white ceramic porcelain insulators on top of upper crossarm + 2 on lower arm
        for &u in &[-0.86f32, 0.0, 0.86] {
            f.cyl(&mut s, u, tp.arm_h + 0.06, 0.0, 0.055, 0.14, palette::CHALK, 13.0, 6, 0.04, 1.0);
        }
        for &u in &[-0.48f32, 0.48] {
            f.cyl(&mut s, u, tp.arm_h - 0.48, 0.0, 0.045, 0.11, palette::CHALK, 13.0, 6, 0.035, 1.0);
        }
    }

    // 10D. Building Facade Electrical Wall Terminals (junction fuse box + insulator bracket + down-conduit!)
    for wt in &urban.wall_terminals {
        let yaw = wt.nx.atan2(wt.nz);
        let f = Frame::new(wt.x, wt.y, wt.z, yaw, 1.0);
        // Steel junction box mounted on upper wall
        f.box3(&mut s, 0.0, -0.18, 0.0, 0.30, 0.38, 0.18, palette::SLATE, 3.0);
        // Projecting iron insulator masthead bracket + white porcelain pin insulator
        f.box3(&mut s, 0.0, 0.08, 0.10, 0.24, 0.06, 0.20, palette::TAR, 3.0);
        f.cyl(&mut s, 0.0, 0.12, 0.16, 0.045, 0.12, palette::CHALK, 13.0, 6, 0.035, 1.0);
        // Vertical iron conduit pipe dropping 2.2m down the exterior facade
        f.cyl(&mut s, 0.0, -2.35, 0.04, 0.032, 2.20, palette::IRON, 3.0, 6, 0.032, 1.0);
    }

    // 10E. 3D Catenary Sagging Overhead Telegraph & Building Service Drop-Wires!
    for ow in &urban.overhead_wires {
        let ya = terrain.road_height(ow.ax, ow.az) + 0.14 + ow.ay;
        let yb = if ow.b_is_abs_y {
            ow.by
        } else {
            terrain.road_height(ow.bx, ow.bz) + 0.14 + ow.by
        };
        let dx = ow.bx - ow.ax;
        let dz = ow.bz - ow.az;
        let hl = dx.hypot(dz).max(1e-4);
        let px = -dz / hl * ow.thickness * 0.5;
        let pz = dx / hl * ow.thickness * 0.5;
        let py = ow.thickness * 0.5;
        let segs = 10usize;
        let wire_col = [0.07, 0.08, 0.10];
        let pt_t = |t: f32| -> [f32; 3] {
            let x = ow.ax + dx * t;
            let z = ow.az + dz * t;
            let y = ya + (yb - ya) * t - 4.0 * ow.sag * t * (1.0 - t);
            [x, y, z]
        };
        for k in 0..segs {
            let a = pt_t(k as f32 / segs as f32);
            let b = pt_t((k + 1) as f32 / segs as f32);
            // Crossed vertical + horizontal ribbon quads so every thin cable reads cleanly from ANY angle!
            s.quad(
                [a[0], a[1] - py, a[2]],
                [b[0], b[1] - py, b[2]],
                [b[0], b[1] + py, b[2]],
                [a[0], a[1] + py, a[2]],
                wire_col,
                3.0,
                1.0,
                None,
            );
            s.quad(
                [a[0] - px, a[1], a[2] - pz],
                [b[0] - px, b[1], b[2] - pz],
                [b[0] + px, b[1], b[2] + pz],
                [a[0] + px, a[1], a[2] + pz],
                wire_col,
                3.0,
                1.0,
                Some([0.0, 1.0, 0.0]),
            );
        }
    }

    // 11. Diegetic Map Boundaries, Unreachable City Skyline, Waterfront Docks, Boats & Dock Cranes!
    crate::vista_builder::build_world_vista(&mut s, solved);

    // 12. Raid Markers (Layer 3 — glowing beacon cones sitting cleanly on terrain!)
    for m in &scene.markers {
        if m.kind == "roadblock" {
            continue;
        }
        let mc = marker_color(&m.kind);
        let col = [mc[0] as f32 / 255.0, mc[1] as f32 / 255.0, mc[2] as f32 / 255.0];
        let my = terrain.height(m.x, m.z) + 0.05;
        let f = Frame::new(m.x, my, m.z, 0.0, 3.0);
        f.cyl(&mut s, 0.0, 0.0, 0.0, 0.9, 3.2, col, 74.0, 8, 0.05, 3.0);
    }

    s.verts
}

/// Merge runs of the studio's five-by-seven alphabet into thin luminous strips.
pub(crate) fn lightbox_text(s:&mut MeshStream,frame:Frame,label:&str,y:f32,z:f32,color:[f32;3]){
    let text=label.trim().to_ascii_uppercase();
    let count=text.chars().take(16).count();
    if count==0{return}
    let pitch=(2.64/(count*6-1) as f32).min(0.054);
    let left=-0.5*(count*6-1) as f32*pitch;
    for (i,ch) in text.chars().take(count).enumerate(){
        for (row,bits) in crate::inspect_3d::glyph_5x7(ch).into_iter().enumerate(){
            let mut k=0;
            while k<5{
                if bits & (1<<(4-k))==0 {k+=1;continue}
                let start=k;
                while k<5 && bits&(1<<(4-k))!=0{k+=1}
                let a=left+(6*i+start) as f32*pitch;
                let b=left+(6*i+k) as f32*pitch;
                let h=y+(3.5-row as f32)*pitch;
                s.quad(frame.pt(a,h-pitch,z),frame.pt(b,h-pitch,z),frame.pt(b,h,z),frame.pt(a,h,z),color,74.,1.,None);
            }
        }
    }
}
