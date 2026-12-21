use crate::mesh_builder::Vertex;
use crate::ref_trace::{RefImageData, RefTraceGpuParams};
use bytemuck::{Pod, Zeroable};
use eframe::egui;
use eframe::egui_wgpu;
use eframe::wgpu;
use glam::{Mat4, Vec3};
use std::sync::Arc;

const SHADER_WGSL:&str=concat!(include_str!("uniforms.wgsl"),include_str!("world.wgsl"));
const BLIT_WGSL:&str=concat!(include_str!("uniforms.wgsl"),include_str!("finish.wgsl"));
const HDR:wgpu::TextureFormat=wgpu::TextureFormat::Rgba16Float;


#[repr(C)]
#[derive(Clone, Copy, Pod, Zeroable)]
struct Uniforms {
    view_proj: [[f32; 4]; 4],
    eye_cut: [f32; 4],
    flags: [f32; 4],
    trace_rect: [f32; 4],
    trace_opts: [f32; 4],
    inverse_vp:[[f32;4];4],
    render:[f32;4],
    lamps:[Lamp;32],
}

#[derive(Debug, Clone, Copy)]
pub struct FlyCamera {
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub yaw: f32,
    pub pitch: f32,
}

impl Default for FlyCamera {
    fn default() -> Self {
        Self {
            x: 34.0,
            y: 38.0,
            z: 36.0,
            yaw: -2.4,
            pitch: -0.62,
        }
    }
}

impl FlyCamera {
    pub fn forward(&self) -> Vec3 {
        let cp = self.pitch.cos();
        Vec3::new(self.yaw.sin() * cp, self.pitch.sin(), self.yaw.cos() * cp).normalize()
    }

    pub fn focus_point(&mut self, tx: f32, tz: f32, dist: f32, height: f32) {
        self.x = tx + dist * 0.68;
        self.y = height;
        self.z = tz + dist * 0.68;
        self.yaw = (tx - self.x).atan2(tz - self.z);
        let horiz = (tx - self.x).hypot(tz - self.z).max(0.1);
        self.pitch = -((height - 2.0).atan2(horiz)).clamp(-1.45, 1.45);
    }

    pub fn view_proj(&self, aspect: f32) -> Mat4 {
        let eye = Vec3::new(self.x, self.y, self.z);
        let target = eye + self.forward();
        let view = Mat4::look_at_rh(eye, target, Vec3::Y);
        let proj = Mat4::perspective_rh(52.0f32.to_radians(), aspect.max(0.1), 0.35, 1400.0);
        proj * view
    }
}

pub struct GpuSceneResources {
    pipeline: wgpu::RenderPipeline,
    bgl: wgpu::BindGroupLayout,
    uniform_buf: wgpu::Buffer,
    trace_tex: wgpu::Texture,
    trace_view: wgpu::TextureView,
    trace_sampler: wgpu::Sampler,
    bind_group: wgpu::BindGroup,
    vertex_chunks: Vec<(wgpu::Buffer, u32)>,
    lamps:Vec<Lamp>,
    depth_tex: Option<wgpu::Texture>,
    depth_view: Option<wgpu::TextureView>,
    depth_size: [u32; 2],
    color_tex: Option<wgpu::Texture>,
    color_view: Option<wgpu::TextureView>,
    blit_pipeline: wgpu::RenderPipeline,
    blit_bgl: wgpu::BindGroupLayout,
    blit_sampler: wgpu::Sampler,
    blit_bg: Option<wgpu::BindGroup>,
}

fn post_pipeline(device:&wgpu::Device,target_format:wgpu::TextureFormat)
    ->(wgpu::RenderPipeline,wgpu::BindGroupLayout,wgpu::Sampler){
        // Blit pipeline so our dedicated offscreen depth-tested 3D Metal target composites crisply into egui's render pass!
        let blit_shader = device.create_shader_module(wgpu::ShaderModuleDescriptor {
            label: Some("3d-blit"),
            source: wgpu::ShaderSource::Wgsl(BLIT_WGSL.into()),
        });
        let blit_pipeline = device.create_render_pipeline(&wgpu::RenderPipelineDescriptor {
            label: Some("3d-blit-pipe"),
            layout: None,
            vertex: wgpu::VertexState {
                module: &blit_shader,
                entry_point: Some("vs_blit"),
                buffers: &[],
                compilation_options: Default::default(),
            },
            fragment: Some(wgpu::FragmentState {
                module: &blit_shader,
                entry_point: Some("fs_blit"),
                targets: &[Some(wgpu::ColorTargetState {
                    format: target_format,
                    blend: None,
                    write_mask: wgpu::ColorWrites::ALL,
                })],
                compilation_options: Default::default(),
            }),
            primitive: wgpu::PrimitiveState::default(),
            depth_stencil: None,
            multisample: wgpu::MultisampleState::default(),
            multiview: None,
            cache: None,
        });
        let blit_sampler = device.create_sampler(&wgpu::SamplerDescriptor {
            mag_filter: wgpu::FilterMode::Linear,
            min_filter: wgpu::FilterMode::Linear,
            ..Default::default()
        });

        let layout=blit_pipeline.get_bind_group_layout(0);
        (blit_pipeline,layout,blit_sampler)
}

impl GpuSceneResources {
    pub fn init(render_state: &egui_wgpu::RenderState) -> Self {
        let device = &render_state.device;
        let target_format = render_state.target_format;

        let shader = device.create_shader_module(wgpu::ShaderModuleDescriptor {
            label: Some("dead-current-3d"),
            source: wgpu::ShaderSource::Wgsl(SHADER_WGSL.into()),
        });

        let uniform_buf = device.create_buffer(&wgpu::BufferDescriptor {
            label: Some("3d-uniforms"),
            size: std::mem::size_of::<Uniforms>() as u64,
            usage: wgpu::BufferUsages::UNIFORM | wgpu::BufferUsages::COPY_DST,
            mapped_at_creation: false,
        });

        let bgl = device.create_bind_group_layout(&wgpu::BindGroupLayoutDescriptor {
            label: Some("3d-bgl"),
            entries: &[
                wgpu::BindGroupLayoutEntry {
                    binding: 0,
                    visibility: wgpu::ShaderStages::VERTEX_FRAGMENT,
                    ty: wgpu::BindingType::Buffer {
                        ty: wgpu::BufferBindingType::Uniform,
                        has_dynamic_offset: false,
                        min_binding_size: None,
                    },
                    count: None,
                },
                wgpu::BindGroupLayoutEntry {
                    binding: 1,
                    visibility: wgpu::ShaderStages::FRAGMENT,
                    ty: wgpu::BindingType::Texture {
                        sample_type: wgpu::TextureSampleType::Float { filterable: true },
                        view_dimension: wgpu::TextureViewDimension::D2,
                        multisampled: false,
                    },
                    count: None,
                },
                wgpu::BindGroupLayoutEntry {
                    binding: 2,
                    visibility: wgpu::ShaderStages::FRAGMENT,
                    ty: wgpu::BindingType::Sampler(wgpu::SamplerBindingType::Filtering),
                    count: None,
                },
            ],
        });

        let trace_tex = device.create_texture(&wgpu::TextureDescriptor {
            label: Some("3d-trace-dummy"),
            size: wgpu::Extent3d { width: 1, height: 1, depth_or_array_layers: 1 },
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            format: wgpu::TextureFormat::Rgba8UnormSrgb,
            usage: wgpu::TextureUsages::TEXTURE_BINDING | wgpu::TextureUsages::COPY_DST,
            view_formats: &[],
        });
        let trace_view = trace_tex.create_view(&Default::default());
        let trace_sampler = device.create_sampler(&wgpu::SamplerDescriptor {
            mag_filter: wgpu::FilterMode::Linear,
            min_filter: wgpu::FilterMode::Linear,
            address_mode_u: wgpu::AddressMode::ClampToEdge,
            address_mode_v: wgpu::AddressMode::ClampToEdge,
            ..Default::default()
        });

        let bind_group = device.create_bind_group(&wgpu::BindGroupDescriptor {
            label: Some("3d-bg"),
            layout: &bgl,
            entries: &[
                wgpu::BindGroupEntry {
                    binding: 0,
                    resource: uniform_buf.as_entire_binding(),
                },
                wgpu::BindGroupEntry {
                    binding: 1,
                    resource: wgpu::BindingResource::TextureView(&trace_view),
                },
                wgpu::BindGroupEntry {
                    binding: 2,
                    resource: wgpu::BindingResource::Sampler(&trace_sampler),
                },
            ],
        });

        let layout = device.create_pipeline_layout(&wgpu::PipelineLayoutDescriptor {
            label: Some("3d-pl"),
            bind_group_layouts: &[&bgl],
            push_constant_ranges: &[],
        });

        let pipeline = device.create_render_pipeline(&wgpu::RenderPipelineDescriptor {
            label: Some("3d-pipeline"),
            layout: Some(&layout),
            vertex: wgpu::VertexState {
                module: &shader,
                entry_point: Some("vs_main"),
                buffers: &[wgpu::VertexBufferLayout {
                    array_stride: std::mem::size_of::<Vertex>() as u64,
                    step_mode: wgpu::VertexStepMode::Vertex,
                    attributes: &[
                        wgpu::VertexAttribute { offset: 0, shader_location: 0, format: wgpu::VertexFormat::Float32x3 },
                        wgpu::VertexAttribute { offset: 12, shader_location: 1, format: wgpu::VertexFormat::Float32x3 },
                        wgpu::VertexAttribute { offset: 24, shader_location: 2, format: wgpu::VertexFormat::Float32x3 },
                        wgpu::VertexAttribute { offset: 36, shader_location: 3, format: wgpu::VertexFormat::Float32 },
                        wgpu::VertexAttribute { offset: 40, shader_location: 4, format: wgpu::VertexFormat::Float32 },
                    ],
                }],
                compilation_options: Default::default(),
            },
            fragment: Some(wgpu::FragmentState {
                module: &shader,
                entry_point: Some("fs_main"),
                targets: &[Some(wgpu::ColorTargetState {
                    format: HDR,
                    blend: None,
                    write_mask: wgpu::ColorWrites::ALL,
                })],
                compilation_options: Default::default(),
            }),
            primitive: wgpu::PrimitiveState {
                topology: wgpu::PrimitiveTopology::TriangleList,
                cull_mode: None,
                ..Default::default()
            },
            depth_stencil: Some(wgpu::DepthStencilState {
                format: wgpu::TextureFormat::Depth32Float,
                depth_write_enabled: true,
                depth_compare: wgpu::CompareFunction::LessEqual,
                stencil: Default::default(),
                bias: Default::default(),
            }),
            multisample: wgpu::MultisampleState::default(),
            multiview: None,
            cache: None,
        });

        let (blit_pipeline,blit_bgl,blit_sampler)=post_pipeline(device,target_format);

        Self {
            pipeline,
            bgl,
            uniform_buf,
            trace_tex,
            trace_view,
            trace_sampler,
            bind_group,
            vertex_chunks: Vec::new(),
            lamps:Vec::new(),
            depth_tex: None,
            depth_view: None,
            depth_size: [0, 0],
            color_tex: None,
            color_view: None,
            blit_pipeline,
            blit_bgl,
            blit_sampler,
            blit_bg: None,
        }
    }

    fn ensure_targets(&mut self, device: &wgpu::Device, _format: wgpu::TextureFormat, w: u32, h: u32) {
        let w = w.max(1);
        let h = h.max(1);
        if self.depth_size == [w, h] && self.depth_view.is_some() && self.color_view.is_some() {
            return;
        }
        let dtex = device.create_texture(&wgpu::TextureDescriptor {
            label: Some("3d-depth"),
            size: wgpu::Extent3d { width: w, height: h, depth_or_array_layers: 1 },
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            format: wgpu::TextureFormat::Depth32Float,
            usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::TEXTURE_BINDING,
            view_formats: &[],
        });
        let dview = dtex.create_view(&Default::default());

        let ctex = device.create_texture(&wgpu::TextureDescriptor {
            label: Some("3d-color"),
            size: wgpu::Extent3d { width: w, height: h, depth_or_array_layers: 1 },
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            format:HDR,
            usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::TEXTURE_BINDING,
            view_formats: &[],
        });
        let cview = ctex.create_view(&Default::default());
        let bg=post_bindings(device,&self.blit_bgl,&self.uniform_buf,&cview,&self.blit_sampler,&dview);

        self.depth_tex = Some(dtex);
        self.depth_view = Some(dview);
        self.color_tex = Some(ctex);
        self.color_view = Some(cview);
        self.blit_bg = Some(bg);
        self.depth_size = [w, h];
    }
}

pub struct Viewport3DCallback {
    pub camera: FlyCamera,
    pub aspect: f32,
    pub cut_y: f32,
    pub show_roofs: bool,
    pub show_markers: bool,
    pub lighting: u32,
    pub time: f32,
    pub target_format: wgpu::TextureFormat,
    pub pending_mesh: Option<Arc<Vec<Vertex>>>,
    pub trace_params: RefTraceGpuParams,
    pub pending_trace_img: Option<(Arc<RefImageData>, bool)>,
}

impl egui_wgpu::CallbackTrait for Viewport3DCallback {
    fn prepare(
        &self,
        device: &wgpu::Device,
        queue: &wgpu::Queue,
        screen_descriptor: &egui_wgpu::ScreenDescriptor,
        egui_encoder: &mut wgpu::CommandEncoder,
        callback_resources: &mut egui_wgpu::CallbackResources,
    ) -> Vec<wgpu::CommandBuffer> {
        let Some(res) = callback_resources.get_mut::<GpuSceneResources>() else {
            return Vec::new();
        };

        if let Some((img, use_photo)) = &self.pending_trace_img {
            let pixels = if *use_photo { &img.photo_rgba } else { &img.trace_rgba };
            let tex = device.create_texture(&wgpu::TextureDescriptor {
                label: Some("3d-trace-tex"),
                size: wgpu::Extent3d { width: img.width, height: img.height, depth_or_array_layers: 1 },
                mip_level_count: 1,
                sample_count: 1,
                dimension: wgpu::TextureDimension::D2,
                format: wgpu::TextureFormat::Rgba8UnormSrgb,
                usage: wgpu::TextureUsages::TEXTURE_BINDING | wgpu::TextureUsages::COPY_DST,
                view_formats: &[],
            });
            queue.write_texture(
                wgpu::TexelCopyTextureInfo {
                    texture: &tex,
                    mip_level: 0,
                    origin: wgpu::Origin3d::ZERO,
                    aspect: wgpu::TextureAspect::All,
                },
                pixels,
                wgpu::TexelCopyBufferLayout {
                    offset: 0,
                    bytes_per_row: Some(img.width * 4),
                    rows_per_image: Some(img.height),
                },
                wgpu::Extent3d { width: img.width, height: img.height, depth_or_array_layers: 1 },
            );
            let view = tex.create_view(&Default::default());
            res.bind_group = device.create_bind_group(&wgpu::BindGroupDescriptor {
                label: Some("3d-bg-trace"),
                layout: &res.bgl,
                entries: &[
                    wgpu::BindGroupEntry { binding: 0, resource: res.uniform_buf.as_entire_binding() },
                    wgpu::BindGroupEntry { binding: 1, resource: wgpu::BindingResource::TextureView(&view) },
                    wgpu::BindGroupEntry { binding: 2, resource: wgpu::BindingResource::Sampler(&res.trace_sampler) },
                ],
            });
            res.trace_tex = tex;
            res.trace_view = view;
        }

        if let Some(verts) = &self.pending_mesh {
            res.lamps=extract_lamps(verts);
            res.vertex_chunks.clear();
            let v_stride = std::mem::size_of::<Vertex>().max(1);
            let max_chunk_bytes = (device.limits().max_buffer_size as usize).min(64 * 1024 * 1024);
            let verts_per_chunk = ((max_chunk_bytes / v_stride) / 3).max(1) * 3;
            for (ci, chunk) in verts.chunks(verts_per_chunk).enumerate() {
                let bytes = bytemuck::cast_slice(chunk);
                if bytes.is_empty() {
                    continue;
                }
                let buf = device.create_buffer(&wgpu::BufferDescriptor {
                    label: Some(&format!("3d-scene-verts-{}", ci)),
                    size: bytes.len() as u64,
                    usage: wgpu::BufferUsages::VERTEX | wgpu::BufferUsages::COPY_DST,
                    mapped_at_creation: false,
                });
                queue.write_buffer(&buf, 0, bytes);
                res.vertex_chunks.push((buf, chunk.len() as u32));
            }
        }

        let vp_w = (screen_descriptor.size_in_pixels[0] / 2).max(64);
        let vp_h = screen_descriptor.size_in_pixels[1].max(64);
        // Scale target resolution cleanly to aspect ratio while keeping crisp Retina detail!
        let render_h = vp_h.min(1800);
        let render_w = ((render_h as f32 * self.aspect).round() as u32).clamp(64, 2800).max(vp_w.min(2000));
        res.ensure_targets(device, self.target_format, render_w, render_h);

        let vp = self.camera.view_proj(self.aspect);
        let tp = self.trace_params;
        let eye=Vec3::new(self.camera.x,self.camera.y,self.camera.z);
        let (lamps,render)=nearby_lamps(&res.lamps,eye,self.camera.forward(),self.lighting,self.target_format);
        let u = Uniforms {
            inverse_vp:vp.inverse().to_cols_array_2d(),lamps,render,
            view_proj: vp.to_cols_array_2d(),
            eye_cut: [self.camera.x, self.camera.y, self.camera.z, self.cut_y],
            flags: [
                if self.show_roofs { 1.0 } else { 0.0 },
                if self.show_markers { 1.0 } else { 0.0 },
                self.lighting as f32,
                self.time,
            ],
            trace_rect: [tp.cx, tp.cz, 1.0 / tp.width_m.max(1.0), 1.0 / tp.height_m.max(1.0)],
            trace_opts: [
                tp.opacity,
                tp.rot_rad.cos(),
                tp.rot_rad.sin(),
                if tp.enabled { 1.0 } else { 0.0 },
            ],
        };
        queue.write_buffer(&res.uniform_buf, 0, bytemuck::bytes_of(&u));

        let sky = match self.lighting {
            0 => wgpu::Color { r: 0.60, g: 0.69, b: 0.78, a: 1.0 },
            1 => wgpu::Color { r: 0.069, g: 0.105, b: 0.223, a: 1.0 },
            _ => wgpu::Color { r: 0.025, g: 0.058, b: 0.128, a: 1.0 },
        };

        if let (Some(cv), Some(dv)) = (&res.color_view, &res.depth_view) {
            let mut rpass = egui_encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
                label: Some("dead-current-3d-pass"),
                color_attachments: &[Some(wgpu::RenderPassColorAttachment {
                    view: cv,
                    resolve_target: None,
                    ops: wgpu::Operations {
                        load: wgpu::LoadOp::Clear(sky),
                        store: wgpu::StoreOp::Store,
                    },
                })],
                depth_stencil_attachment: Some(wgpu::RenderPassDepthStencilAttachment {
                    view: dv,
                    depth_ops: Some(wgpu::Operations {
                        load: wgpu::LoadOp::Clear(1.0),
                        store: wgpu::StoreOp::Store,
                    }),
                    stencil_ops: None,
                }),
                occlusion_query_set: None,
                timestamp_writes: None,
            });
            if !res.vertex_chunks.is_empty() {
                rpass.set_pipeline(&res.pipeline);
                rpass.set_bind_group(0, &res.bind_group, &[]);
                for (buf, count) in &res.vertex_chunks {
                    if *count > 0 {
                        rpass.set_vertex_buffer(0, buf.slice(..));
                        rpass.draw(0..*count, 0..1);
                    }
                }
            }
        }
        Vec::new()
    }

    fn paint(
        &self,
        _info: egui::PaintCallbackInfo,
        render_pass: &mut wgpu::RenderPass<'static>,
        callback_resources: &egui_wgpu::CallbackResources,
    ) {
        if let Some(res) = callback_resources.get::<GpuSceneResources>() {
            if let Some(bg) = &res.blit_bg {
                render_pass.set_pipeline(&res.blit_pipeline);
                render_pass.set_bind_group(0, bg, &[]);
                render_pass.draw(0..3, 0..1);
            }
        }
    }
}

/// Camera + rendering specification for a headless 3D Apple Metal inspection screenshot.
#[derive(Debug, Clone)]
pub struct ShotSpec {
    pub name: String,
    pub label: String,
    pub eye: [f32; 3],
    pub target: [f32; 3],
    pub fov_deg: f32,
    pub show_roofs: bool,
    pub show_markers: bool,
    pub cut_y: f32,
    pub lighting: u32, // 0 = Daylight (crisp defect audit), 1 = Dusk (80s neon noir), 2 = Night
}

fn spin_block_on<F: std::future::Future>(fut: F) -> F::Output {
    use std::task::{Context, Poll, RawWaker, RawWakerVTable, Waker};
    fn clone_fn(p: *const ()) -> RawWaker {
        RawWaker::new(p, &VTABLE)
    }
    fn noop(_: *const ()) {}
    static VTABLE: RawWakerVTable = RawWakerVTable::new(clone_fn, noop, noop, noop);
    let waker = unsafe { Waker::from_raw(RawWaker::new(std::ptr::null(), &VTABLE)) };
    let mut cx = Context::from_waker(&waker);
    let mut fut = std::pin::pin!(fut);
    loop {
        if let Poll::Ready(v) = fut.as_mut().poll(&mut cx) {
            return v;
        }
        std::thread::yield_now();
    }
}

/// Render an arbitrary batch of 3D screenshots offscreen on native Apple Metal (wgpu)
/// using the EXACT same shader, vertex layout, and depth pipeline as the interactive World Studio!
/// Returns one tightly packed `width * height * 3` RGB buffer per shot.
pub fn render_shots_offscreen(
    verts: &[Vertex],
    shots: &[ShotSpec],
    width: u32,
    height: u32,
) -> Result<Vec<Vec<u8>>, String> {
    let instance = wgpu::Instance::default();
    let adapter = spin_block_on(instance.request_adapter(&wgpu::RequestAdapterOptions {
        power_preference: wgpu::PowerPreference::HighPerformance,
        compatible_surface: None,
        force_fallback_adapter: false,
    }))
    .ok_or_else(|| "No wgpu GPU adapter available for headless 3D screenshots".to_string())?;

    let (device, queue) = spin_block_on(adapter.request_device(
        &wgpu::DeviceDescriptor {
            label: Some("headless-3d-inspect"),
            required_features: wgpu::Features::empty(),
            required_limits: wgpu::Limits::default(),
            memory_hints: Default::default(),
        },
        None,
    ))
    .map_err(|e| format!("request_device failed: {}", e))?;

    let target_format = wgpu::TextureFormat::Rgba8UnormSrgb;
    let shader = device.create_shader_module(wgpu::ShaderModuleDescriptor {
        label: Some("headless-3d-shader"),
        source: wgpu::ShaderSource::Wgsl(SHADER_WGSL.into()),
    });
    let uniform_buf = device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("headless-uniforms"),
        size: std::mem::size_of::<Uniforms>() as u64,
        usage: wgpu::BufferUsages::UNIFORM | wgpu::BufferUsages::COPY_DST,
        mapped_at_creation: false,
    });
    let bgl = device.create_bind_group_layout(&wgpu::BindGroupLayoutDescriptor {
        label: Some("headless-bgl"),
        entries: &[
            wgpu::BindGroupLayoutEntry {
                binding: 0,
                visibility: wgpu::ShaderStages::VERTEX_FRAGMENT,
                ty: wgpu::BindingType::Buffer {
                    ty: wgpu::BufferBindingType::Uniform,
                    has_dynamic_offset: false,
                    min_binding_size: None,
                },
                count: None,
            },
            wgpu::BindGroupLayoutEntry {
                binding: 1,
                visibility: wgpu::ShaderStages::FRAGMENT,
                ty: wgpu::BindingType::Texture {
                    sample_type: wgpu::TextureSampleType::Float { filterable: true },
                    view_dimension: wgpu::TextureViewDimension::D2,
                    multisampled: false,
                },
                count: None,
            },
            wgpu::BindGroupLayoutEntry {
                binding: 2,
                visibility: wgpu::ShaderStages::FRAGMENT,
                ty: wgpu::BindingType::Sampler(wgpu::SamplerBindingType::Filtering),
                count: None,
            },
        ],
    });
    let trace_tex = device.create_texture(&wgpu::TextureDescriptor {
        label: Some("headless-trace-dummy"),
        size: wgpu::Extent3d { width: 1, height: 1, depth_or_array_layers: 1 },
        mip_level_count: 1,
        sample_count: 1,
        dimension: wgpu::TextureDimension::D2,
        format: wgpu::TextureFormat::Rgba8UnormSrgb,
        usage: wgpu::TextureUsages::TEXTURE_BINDING | wgpu::TextureUsages::COPY_DST,
        view_formats: &[],
    });
    let trace_view = trace_tex.create_view(&Default::default());
    let trace_sampler = device.create_sampler(&wgpu::SamplerDescriptor::default());
    let bind_group = device.create_bind_group(&wgpu::BindGroupDescriptor {
        label: Some("headless-bg"),
        layout: &bgl,
        entries: &[
            wgpu::BindGroupEntry { binding: 0, resource: uniform_buf.as_entire_binding() },
            wgpu::BindGroupEntry { binding: 1, resource: wgpu::BindingResource::TextureView(&trace_view) },
            wgpu::BindGroupEntry { binding: 2, resource: wgpu::BindingResource::Sampler(&trace_sampler) },
        ],
    });
    let pl = device.create_pipeline_layout(&wgpu::PipelineLayoutDescriptor {
        label: Some("headless-pl"),
        bind_group_layouts: &[&bgl],
        push_constant_ranges: &[],
    });
    let pipeline = device.create_render_pipeline(&wgpu::RenderPipelineDescriptor {
        label: Some("headless-pipeline"),
        layout: Some(&pl),
        vertex: wgpu::VertexState {
            module: &shader,
            entry_point: Some("vs_main"),
            buffers: &[wgpu::VertexBufferLayout {
                array_stride: std::mem::size_of::<Vertex>() as u64,
                step_mode: wgpu::VertexStepMode::Vertex,
                attributes: &[
                    wgpu::VertexAttribute { offset: 0, shader_location: 0, format: wgpu::VertexFormat::Float32x3 },
                    wgpu::VertexAttribute { offset: 12, shader_location: 1, format: wgpu::VertexFormat::Float32x3 },
                    wgpu::VertexAttribute { offset: 24, shader_location: 2, format: wgpu::VertexFormat::Float32x3 },
                    wgpu::VertexAttribute { offset: 36, shader_location: 3, format: wgpu::VertexFormat::Float32 },
                    wgpu::VertexAttribute { offset: 40, shader_location: 4, format: wgpu::VertexFormat::Float32 },
                ],
            }],
            compilation_options: Default::default(),
        },
        fragment: Some(wgpu::FragmentState {
            module: &shader,
            entry_point: Some("fs_main"),
            targets: &[Some(wgpu::ColorTargetState {
                format: HDR,
                blend: None,
                write_mask: wgpu::ColorWrites::ALL,
            })],
            compilation_options: Default::default(),
        }),
        primitive: wgpu::PrimitiveState {
            topology: wgpu::PrimitiveTopology::TriangleList,
            cull_mode: None,
            ..Default::default()
        },
        depth_stencil: Some(wgpu::DepthStencilState {
            format: wgpu::TextureFormat::Depth32Float,
            depth_write_enabled: true,
            depth_compare: wgpu::CompareFunction::LessEqual,
            stencil: Default::default(),
            bias: Default::default(),
        }),
        multisample: wgpu::MultisampleState::default(),
        multiview: None,
        cache: None,
    });

    // Upload scene vertices once in chunks
    let mut vertex_chunks: Vec<(wgpu::Buffer, u32)> = Vec::new();
    let v_stride = std::mem::size_of::<Vertex>().max(1);
    let max_chunk_bytes = (device.limits().max_buffer_size as usize).min(64 * 1024 * 1024);
    let verts_per_chunk = ((max_chunk_bytes / v_stride) / 3).max(1) * 3;
    for (ci, chunk) in verts.chunks(verts_per_chunk).enumerate() {
        let bytes = bytemuck::cast_slice(chunk);
        if bytes.is_empty() {
            continue;
        }
        let buf = device.create_buffer(&wgpu::BufferDescriptor {
            label: Some(&format!("headless-verts-{}", ci)),
            size: bytes.len() as u64,
            usage: wgpu::BufferUsages::VERTEX | wgpu::BufferUsages::COPY_DST,
            mapped_at_creation: false,
        });
        queue.write_buffer(&buf, 0, bytes);
        vertex_chunks.push((buf, chunk.len() as u32));
    }

    let color_tex = device.create_texture(&wgpu::TextureDescriptor {
        label: Some("headless-color"),
        size: wgpu::Extent3d { width, height, depth_or_array_layers: 1 },
        mip_level_count: 1,
        sample_count: 1,
        dimension: wgpu::TextureDimension::D2,
        format: HDR,
        usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::TEXTURE_BINDING,
        view_formats: &[],
    });
    let color_view = color_tex.create_view(&Default::default());
    let output_tex = device.create_texture(&wgpu::TextureDescriptor {
        label: Some("headless-color"),
        size: wgpu::Extent3d { width, height, depth_or_array_layers: 1 },
        mip_level_count: 1,
        sample_count: 1,
        dimension: wgpu::TextureDimension::D2,
        format: target_format,
        usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::COPY_SRC,
        view_formats: &[],
    });
    let output_view = output_tex.create_view(&Default::default());
    let depth_tex = device.create_texture(&wgpu::TextureDescriptor {
        label: Some("headless-depth"),
        size: wgpu::Extent3d { width, height, depth_or_array_layers: 1 },
        mip_level_count: 1,
        sample_count: 1,
        dimension: wgpu::TextureDimension::D2,
        format: wgpu::TextureFormat::Depth32Float,
        usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::TEXTURE_BINDING,
        view_formats: &[],
    });
    let depth_view = depth_tex.create_view(&Default::default());

    let (post,post_layout,sampler)=post_pipeline(&device,target_format);
    let post_bg=post_bindings(&device,&post_layout,&uniform_buf,&color_view,&sampler,&depth_view);
    let emitters=extract_lamps(verts);
    let unpadded_bpr = width * 4;
    let align = wgpu::COPY_BYTES_PER_ROW_ALIGNMENT;
    let padded_bpr = ((unpadded_bpr + align - 1) / align) * align;
    let readback_buf = device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("headless-readback"),
        size: (padded_bpr * height) as u64,
        usage: wgpu::BufferUsages::COPY_DST | wgpu::BufferUsages::MAP_READ,
        mapped_at_creation: false,
    });

    let aspect = width as f32 / height.max(1) as f32;
    let mut results = Vec::with_capacity(shots.len());

    for shot in shots {
        let eye = Vec3::from_array(shot.eye);
        let mut target = Vec3::from_array(shot.target);
        if (target - eye).length_squared() < 1e-4 {
            target = eye + Vec3::Z;
        }
        let view = Mat4::look_at_rh(eye, target, Vec3::Y);
        let proj = Mat4::perspective_rh(shot.fov_deg.to_radians(), aspect, 0.20, 1400.0);
        let vp = proj * view;

        let (lamps,render)=nearby_lamps(&emitters,eye,(target-eye).normalize(),shot.lighting,target_format);
        let u = Uniforms {
            inverse_vp:vp.inverse().to_cols_array_2d(),lamps,render,
            view_proj: vp.to_cols_array_2d(),
            eye_cut: [eye.x, eye.y, eye.z, shot.cut_y],
            flags: [
                if shot.show_roofs { 1.0 } else { 0.0 },
                if shot.show_markers { 1.0 } else { 0.0 },
                shot.lighting as f32,
                1.2,
            ],
            trace_rect: [0.0, 0.0, 1.0, 1.0],
            trace_opts: [0.0, 1.0, 0.0, 0.0],
        };
        queue.write_buffer(&uniform_buf, 0, bytemuck::bytes_of(&u));

        let sky = match shot.lighting {
            0 => wgpu::Color { r: 0.60, g: 0.69, b: 0.78, a: 1.0 },
            1 => wgpu::Color { r: 0.069, g: 0.105, b: 0.223, a: 1.0 },
            _ => wgpu::Color { r: 0.025, g: 0.058, b: 0.128, a: 1.0 },
        };

        let mut encoder = device.create_command_encoder(&wgpu::CommandEncoderDescriptor {
            label: Some("headless-enc"),
        });
        {
            let mut rpass = encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
                label: Some("headless-rpass"),
                color_attachments: &[Some(wgpu::RenderPassColorAttachment {
                    view: &color_view,
                    resolve_target: None,
                    ops: wgpu::Operations {
                        load: wgpu::LoadOp::Clear(sky),
                        store: wgpu::StoreOp::Store,
                    },
                })],
                depth_stencil_attachment: Some(wgpu::RenderPassDepthStencilAttachment {
                    view: &depth_view,
                    depth_ops: Some(wgpu::Operations {
                        load: wgpu::LoadOp::Clear(1.0),
                        store: wgpu::StoreOp::Store,
                    }),
                    stencil_ops: None,
                }),
                occlusion_query_set: None,
                timestamp_writes: None,
            });
            rpass.set_pipeline(&pipeline);
            rpass.set_bind_group(0, &bind_group, &[]);
            for (buf, count) in &vertex_chunks {
                if *count > 0 {
                    rpass.set_vertex_buffer(0, buf.slice(..));
                    rpass.draw(0..*count, 0..1);
                }
            }
        }
        {
            let mut pass=encoder.begin_render_pass(&wgpu::RenderPassDescriptor{
                label:Some("Studio finish"),
                color_attachments:&[Some(wgpu::RenderPassColorAttachment{
                    view:&output_view,resolve_target:None,
                    ops:wgpu::Operations{load:wgpu::LoadOp::Clear(wgpu::Color::BLACK),store:wgpu::StoreOp::Store},
                })],
                depth_stencil_attachment:None,occlusion_query_set:None,timestamp_writes:None,
            });
            pass.set_pipeline(&post);
            pass.set_bind_group(0,&post_bg,&[]);
            pass.draw(0..3,0..1);
        }
        encoder.copy_texture_to_buffer(
            wgpu::TexelCopyTextureInfo {
                texture: &output_tex,
                mip_level: 0,
                origin: wgpu::Origin3d::ZERO,
                aspect: wgpu::TextureAspect::All,
            },
            wgpu::TexelCopyBufferInfo {
                buffer: &readback_buf,
                layout: wgpu::TexelCopyBufferLayout {
                    offset: 0,
                    bytes_per_row: Some(padded_bpr),
                    rows_per_image: Some(height),
                },
            },
            wgpu::Extent3d { width, height, depth_or_array_layers: 1 },
        );
        queue.submit(std::iter::once(encoder.finish()));

        let slice = readback_buf.slice(..);
        let done = std::sync::Arc::new(std::sync::atomic::AtomicBool::new(false));
        let done_c = done.clone();
        slice.map_async(wgpu::MapMode::Read, move |_| {
            done_c.store(true, std::sync::atomic::Ordering::Release);
        });
        device.poll(wgpu::Maintain::Wait);
        while !done.load(std::sync::atomic::Ordering::Acquire) {
            device.poll(wgpu::Maintain::Poll);
            std::thread::yield_now();
        }
        let data = slice.get_mapped_range();
        let mut rgb = Vec::with_capacity((width * height * 3) as usize);
        for y in 0..height as usize {
            let row = &data[y * padded_bpr as usize..y * padded_bpr as usize + (width as usize * 4)];
            for px in row.chunks_exact(4) {
                rgb.push(px[0]);
                rgb.push(px[1]);
                rgb.push(px[2]);
            }
        }
        drop(data);
        readback_buf.unmap();
        results.push(rgb);
    }

    Ok(results)
}

fn post_bindings(device:&wgpu::Device,layout:&wgpu::BindGroupLayout,uniform:&wgpu::Buffer,
    color:&wgpu::TextureView,sampler:&wgpu::Sampler,depth:&wgpu::TextureView)->wgpu::BindGroup{
    device.create_bind_group(&wgpu::BindGroupDescriptor{
        label:Some("Studio HDR and depth"),layout,
        entries:&[
            wgpu::BindGroupEntry{binding:0,resource:uniform.as_entire_binding()},
            wgpu::BindGroupEntry{binding:1,resource:wgpu::BindingResource::TextureView(color)},
            wgpu::BindGroupEntry{binding:2,resource:wgpu::BindingResource::Sampler(sampler)},
            wgpu::BindGroupEntry{binding:3,resource:wgpu::BindingResource::TextureView(depth)},
        ],
    })
}

#[repr(C)]
#[derive(Copy,Clone,Pod,Zeroable,Default)]
struct Lamp {
    position:[f32;4],
    energy:[f32;4],
}

/// Bin emissive triangles by location and hue. Area-weighted centroids keep
/// the lights on their source even for tiny letters or asymmetric machinery.
/// Run once on mesh upload, including headless captures, never per frame.
fn extract_lamps(verts:&[Vertex])->Vec<Lamp>{
    use std::collections::BTreeMap;
    let mut bins=BTreeMap::new();
    for v in verts.chunks_exact(3){
        let mat=v[0].mat.round() as u32;
        if !matches!(mat,1|74|77|83|89) || v[0].layer==3. {continue}
        let a=Vec3::from_array(v[0].pos);
        let b=Vec3::from_array(v[1].pos);
        let c=Vec3::from_array(v[2].pos);
        let area=0.5*(b-a).cross(c-a).length();
        if area<0.00001{continue}
        let mid=(a+b+c)/3.;
        let rgb=Vec3::from_array(v[0].col);
        let hue=if mat==83 {4}else if matches!(mat,74|89) && rgb.x>0.90 && rgb.y>0.72 && rgb.z<0.5{5}else if rgb.x>rgb.z*1.3 {if rgb.x>rgb.y*2. {0}else{1}}
            else if rgb.z>rgb.x*1.2 {2}else{3};
        let bin=bins.entry(((mid*0.55).round().as_ivec3().to_array(),hue))
            .or_insert((Vec3::ZERO,Vec3::ZERO,0f32));
        bin.0+=mid*area;bin.1+=rgb*area;bin.2+=area;
    }
    bins.into_iter().filter_map(|((_,hue),(pos,color,area))|{
        if area<0.004{return None}
        let size=area.sqrt().clamp(0.12,1.45);
        let mut rgb=(color/area).clamp(Vec3::ZERO,Vec3::ONE);
        // A tiny pink tube and a luminous upper window have different output.
        let (range,power)=match hue{
            0=>(4.25,1.85),
            1=>(5.4,0.85),
            2=>(5.3,1.22),
            4=>(6.7,1.15),
            5=>(10.2,3.8),
            _=>(4.1,0.38),
        };
        rgb=rgb*rgb*power*(0.42+size*0.52);
        Some(Lamp{position:(pos/area).extend(range).to_array(),energy:rgb.extend(size*0.32).to_array()})
    }).collect()
}
fn nearby_lamps(all:&[Lamp],eye:Vec3,forward:Vec3,lighting:u32,format:wgpu::TextureFormat)->([Lamp;32],[f32;4]){
    let mut lamps=[Lamp::default();32];
    let mut ranked=Vec::new();
    if lighting!=0{
        for l in all {
            let d=Vec3::from_slice(&l.position)-eye;
            let distance=d.length();
            let along=d.dot(forward);
            if distance>62. || along< -7. {continue}
            let score=(distance+(-along).max(0.)+3.)/(0.75+l.energy[3]);
            ranked.push((score,*l));
        }
        ranked.sort_by(|a,b|a.0.total_cmp(&b.0));
        for (q,(_,v)) in lamps.iter_mut().zip(&ranked){*q=*v}
    }
    (lamps,[ranked.len().min(32) as f32,if format.is_srgb(){0.}else{1.},0.,0.])
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn viewport_and_capture_shaders_validate() {
        use wgpu::naga::{front::wgsl,valid::{Validator,Capabilities,ValidationFlags}};
        for source in [SHADER_WGSL,BLIT_WGSL]{
            let module=wgsl::parse_str(source).unwrap_or_else(|e|panic!("{}",e.emit_to_string(source)));
            Validator::new(ValidationFlags::all(),Capabilities::empty()).validate(&module)
                .unwrap_or_else(|e|panic!("{}",e.emit_to_string(source)));
            let uniform=module.types.iter().find(|(_,t)|t.name.as_deref()==Some("Uniforms")).unwrap();
            let wgpu::naga::TypeInner::Struct{span,..}=uniform.1.inner else {panic!("Expected uniform block")};
            assert_eq!(std::mem::size_of::<Uniforms>(),span as usize);
        }
    }
}
