struct Lamp {
    position: vec4<f32>, // xyz local position, w range in metres
    energy: vec4<f32>,   // rgb intensity and effective emitter radius
}
struct Uniforms {
    view_proj: mat4x4<f32>,
    eye_cut: vec4<f32>,      // xyz = eye, w = cut_y
    flags: vec4<f32>,        // x = show_roofs, y = show_markers, z = lighting, w = time
    trace_rect: vec4<f32>,   // xy = center (cx, cz), zw = (1/width_m, 1/height_m)
    trace_opts: vec4<f32>,   // x = opacity, y = cos(rot), z = sin(rot), w = enabled
    inverse_vp: mat4x4<f32>,
    render: vec4<f32>, // light count, manual sRGB conversion
    lamps: array<Lamp,32>,
};

@group(0) @binding(0)
var<uniform> u: Uniforms;
