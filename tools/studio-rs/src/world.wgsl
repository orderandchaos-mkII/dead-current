@group(0) @binding(1)
var t_trace: texture_2d<f32>;
@group(0) @binding(2)
var s_trace: sampler;

struct VsIn {
    @location(0) pos: vec3<f32>,
    @location(1) norm: vec3<f32>,
    @location(2) col: vec3<f32>,
    @location(3) mat: f32,
    @location(4) layer: f32,
};

struct VsOut {
    @builtin(position) clip_pos: vec4<f32>,
    @location(0) pos: vec3<f32>,
    @location(1) norm: vec3<f32>,
    @location(2) col: vec3<f32>,
    @location(3) @interpolate(flat) mat: i32,
    @location(4) @interpolate(flat) layer: i32,
};

@vertex
fn vs_main(v: VsIn) -> VsOut {
    var out: VsOut;
    out.pos = v.pos;
    out.norm = v.norm;
    out.col = v.col;
    out.mat = i32(v.mat + 0.5);
    out.layer = i32(v.layer + 0.5);
    out.clip_pos = u.view_proj * vec4<f32>(v.pos, 1.0);
    return out;
}

fn hash21(p_in: vec2<f32>) -> f32 {
    var p = fract(p_in * vec2<f32>(123.34, 456.21));
    p += vec2<f32>(dot(p, p + vec2<f32>(45.32)));
    return fract(p.x * p.y);
}

fn noise(p: vec2<f32>) -> f32 {
    let i = floor(p);
    var f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(
        mix(hash21(i), hash21(i + vec2<f32>(1.0, 0.0)), f.x),
        mix(hash21(i + vec2<f32>(0.0, 1.0)), hash21(i + vec2<f32>(1.0, 1.0)), f.x),
        f.y
    );
}

@fragment
fn fs_main(in: VsOut) -> @location(0) vec4<f32> {
    let show_roofs = u.flags.x > 0.5;
    let show_markers = u.flags.y > 0.5;
    let lighting = i32(u.flags.z + 0.5);
    let time = u.flags.w;
    let cut_y = u.eye_cut.w;
    let eye = u.eye_cut.xyz;

    if (in.layer == 2 && !show_roofs) { discard; }
    if (in.layer == 3 && !show_markers) { discard; }
    if ((in.layer == 1 || in.layer == 2 || in.layer == 4 || in.layer == 5) && in.pos.y > cut_y) { discard; }

    let N = normalize(in.norm);
    let V = normalize(eye - in.pos);
    var col = in.col;

    let uv = select(
        vec2<f32>(select(in.pos.x, in.pos.z, abs(N.x) > 0.5), in.pos.y),
        in.pos.xz,
        abs(N.y) > 0.6
    );
    let n1 = noise(uv * 1.4);
    let n2 = noise(uv * 6.5);

    let pixel_width=fwidth(uv);
    var wet=0.0;
    if(in.mat==81||in.mat==82){
        let density=select(1.65,6.0,in.mat==82);
        let tiles=uv*density;
        let seam=abs(fract(tiles+0.5)-0.5);
        let fw=max(vec2<f32>(0.008),pixel_width*density);
        let coverage=1.0-smoothstep(vec2<f32>(0.0),fw*1.25+0.012,seam);
        let grid=max(coverage.x,coverage.y)*(1.0-smoothstep(0.18,0.85,length(fw)));
        col*= (0.82+0.26*hash21(floor(tiles)))*(1.0-0.72*grid);
        col+=vec3<f32>(0.012,0.026,0.039)*grid;
        if(in.mat==81){wet=0.83-0.41*grid;}
    }else if (in.mat == 58) {
        let row = floor(uv.y * 5.0);
        let b = fract(vec2<f32>(uv.x * 2.5 + (row - 2.0 * floor(row * 0.5)) * 0.5, uv.y * 5.0));
        let mortar = step(0.08, b.x) * step(0.11, b.y);
        col *= mix(0.65, 0.92 + 0.16 * hash21(vec2<f32>(floor(uv.x * 2.5), row)), mortar);
    } else if (in.mat == 57 || in.mat == 71) {
        let plank = fract(select(uv.y, uv.x, in.mat == 71) * 4.0);
        let seam = smoothstep(0.02, 0.08, plank) * smoothstep(0.02, 0.08, 1.0 - plank);
        col *= (0.82 + 0.18 * seam) * (0.9 + 0.18 * n2);
    } else if (in.mat == 56) {
        col *= 0.88 + 0.14 * sin(uv.x * 36.0);
    } else if (in.mat == 55 || in.mat == 85) {
        let s = fract(uv * 0.55);
        let seam = smoothstep(0.015, 0.05, min(s.x, s.y));
        col *= (0.84 + 0.16 * seam) * (0.92 + 0.14 * n1);
    } else if (in.mat == 54 || in.mat == 11) {
        let t = fract(uv * 1.0);
        let grid = smoothstep(0.02, 0.06, min(t.x, t.y));
        col *= 0.88 + 0.14 * grid;
    } else if (in.mat == 2) {
        col *= 0.88 + 0.18 * n1 + 0.08 * n2;
        let g = abs(fract(in.pos.xz / 3.0 + vec2<f32>(0.5)) - vec2<f32>(0.5));
        let gl = 1.0 - smoothstep(0.004, 0.016, min(g.x, g.y));
        col = mix(col, col + vec3<f32>(0.04, 0.07, 0.08), gl * 0.55);
    } else if (in.mat == 6) {
        let rip = sin(in.pos.x * 2.4 + time * 1.6) * cos(in.pos.z * 2.1 - time * 1.2);
        let fres = pow(1.0 - max(0.0, dot(N, V)), 2.5);
        col = mix(col * (0.9 + 0.15 * rip), vec3<f32>(0.32, 0.55, 0.72), 0.25 + 0.5 * fres);
    } else if (in.mat == 59 || in.mat == 89) {
        let fres = pow(1.0 - abs(dot(N, V)), 2.0);
        col = mix(col, vec3<f32>(0.45, 0.68, 0.82), 0.22 + 0.45 * fres);
    }

    if (N.y>0.86 && (in.mat==2 || in.mat==6 || in.mat==11 || in.mat==54 || in.mat==55 || in.mat==91)){
        let puddle=smoothstep(0.21,0.88,0.7*noise(uv*0.35)+0.18*n1+0.12*n2);
        wet=select(0.18+0.44*puddle,0.69,in.mat==6);
    }
    if (N.y<0.85 || lighting==0){wet=0.0;}
    let radiant = (in.mat == 1 || in.mat == 74 || in.mat == 89 || in.mat == 77 || in.mat==83);
    if (radiant) {
        let boost = select(select(1.05, 1.65, lighting == 1), 2.45, lighting == 2);
        col = mix(col,col*col,select(0.5,0.0,lighting==0))*boost;
    } else {
        let sun_dir = normalize(select(vec3<f32>(-0.55, 0.68, 0.48), vec3<f32>(0.45, 0.82, 0.35), lighting == 0));
        let sun_col = select(
            select(vec3<f32>(0.058, 0.105, 0.225), vec3<f32>(0.345, 0.154, 0.126), lighting == 1),
            vec3<f32>(1.02, 0.98, 0.92),
            lighting == 0
        );
        let sky_amb = select(
            select(vec3<f32>(0.031, 0.061, 0.127), vec3<f32>(0.072, 0.137, 0.258), lighting == 1),
            vec3<f32>(0.42, 0.48, 0.56),
            lighting == 0
        );
        let gnd_amb = select(
            select(vec3<f32>(0.008, 0.012, 0.038), vec3<f32>(0.024, 0.026, 0.061), lighting == 1),
            vec3<f32>(0.22, 0.21, 0.20),
            lighting == 0
        );
        let diff = smoothstep(-0.35, 0.85, dot(N, sun_dir));
        let amb = mix(gnd_amb, sky_amb, N.y * 0.5 + 0.5);
        let ao = 0.82 + 0.18 * smoothstep(0.0, 1.8, in.pos.y);
        let albedo=col;
        col *= (amb + sun_col * diff * 0.88) * ao;
        if (lighting >= 1) {
            let rim = pow(1.0 - clamp(dot(N,V),0.0,1.0), 3.0);
            col += vec3<f32>(0.022,0.048,0.074)*rim;
            let range_to_eye=distance(eye,in.pos);
            if(range_to_eye<56.0){
                let intensity=select(0.96,1.0,lighting==2);
                for(var i=0u;i<u32(u.render.x);i++){
                    let lamp=u.lamps[i];
                    let to=lamp.position.xyz-in.pos;
                    let r=lamp.position.w;
                    let d2=dot(to,to);
                    if(d2<r*r){
                        let l=to*inverseSqrt(max(d2,0.01));
                        let attenuation=1.0-sqrt(d2)/r;
                        let falloff=attenuation*attenuation/(1.0+0.15*d2);
                        let lambert=0.14+0.86*max(0.0,dot(l,N));
                        let gloss=pow(max(0.0,dot(N,normalize(l+V))),38.0);
                        col+=intensity*lamp.energy.rgb*falloff*(lambert*(albedo*1.32+0.024)+gloss*(0.095+wet));
                    }
                }
            }
        }
    }

    let dist = length(eye - in.pos);
    let aerial=smoothstep(8.0,44.0,eye.y);
    let fog_start = select(2.0+23.0*aerial, 75.0, lighting == 0);
    let fog_end = select(72.0+140.0*aerial, 450.0, lighting == 0);
    let fog_f = 1.0-exp(-1.72*max(0.0,dist-fog_start)/fog_end);
    let fog_col = select(
        select(vec3<f32>(0.025,0.058,0.128),vec3<f32>(0.069,0.105,0.223),lighting==1),
        vec3<f32>(0.60,0.69,0.78),lighting==0
    );

    if (u.trace_opts.w > 0.5 && in.layer == 0 && in.mat != 6) {
        let rel = in.pos.xz - u.trace_rect.xy;
        let cr = u.trace_opts.y;
        let sr = u.trace_opts.z;
        let lx = rel.x * cr + rel.y * sr;
        let lz = -rel.x * sr + rel.y * cr;
        let tuv = vec2<f32>(lx * u.trace_rect.z + 0.5, lz * u.trace_rect.w + 0.5);
        if (tuv.x >= 0.0 && tuv.x <= 1.0 && tuv.y >= 0.0 && tuv.y <= 1.0) {
            let ts = textureSampleLevel(t_trace, s_trace, tuv, 0.0);
            let ta = clamp(ts.a * u.trace_opts.x, 0.0, 0.92);
            col = mix(col, ts.rgb, ta);
        }
    }

    col = mix(col, fog_col, fog_f);
    return vec4<f32>(col,wet);
}
