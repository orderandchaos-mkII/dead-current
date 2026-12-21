//! Offscreen eframe surface for Studio. No desktop window or capture API.
use eframe::{egui, egui_wgpu, wgpu};
use std::sync::Arc;
use std::task::{Context, Poll, Wake, Waker};

fn wait<T>(f: impl std::future::Future<Output = T>) -> T {
    struct Signal(std::thread::Thread);
    impl Wake for Signal {
        fn wake(self: Arc<Self>) {
            self.0.unpark()
        }
    }
    let waker = Waker::from(Arc::new(Signal(std::thread::current())));
    let mut cx = Context::from_waker(&waker);
    let mut f = std::pin::pin!(f);
    loop {
        if let Poll::Ready(v) = f.as_mut().poll(&mut cx) {
            return v;
        }
        std::thread::park();
    }
}

pub struct Stage {
    pub ctx: egui::Context,
    pub gpu: egui_wgpu::RenderState,
    tex: wgpu::Texture,
    view: wgpu::TextureView,
    dest: wgpu::Buffer,
    pub w: u32,
    pub h: u32,
    pub scale: f32,
    clock: u32,
}

impl Stage {
    pub fn new(w: u32, h: u32, scale: f32) -> Result<Self, String> {
        let instance = wgpu::Instance::default();
        let gpu = wait(egui_wgpu::RenderState::create(
            &Default::default(),
            &instance,
            None,
            None,
            1,
            true,
        ))
        .map_err(|e| format!("Offscreen renderer unavailable: {e}"))?;
        eprintln!(
            "World Studio on {} / {} × {}",
            gpu.adapter.get_info().name,
            w,
            h
        );
        assert_eq!(gpu.target_format, wgpu::TextureFormat::Rgba8Unorm);
        assert_eq!(w * 4 % wgpu::COPY_BYTES_PER_ROW_ALIGNMENT, 0);
        let tex = gpu.device.create_texture(&wgpu::TextureDescriptor {
            label: Some("Studio film"),
            size: wgpu::Extent3d {
                width: w,
                height: h,
                depth_or_array_layers: 1,
            },
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            format: gpu.target_format,
            usage: wgpu::TextureUsages::RENDER_ATTACHMENT | wgpu::TextureUsages::COPY_SRC,
            view_formats: &[],
        });
        let view = tex.create_view(&Default::default());
        let dest = gpu.device.create_buffer(&wgpu::BufferDescriptor {
            label: Some("Studio scanout"),
            size: (w * h * 4) as u64,
            usage: wgpu::BufferUsages::COPY_DST | wgpu::BufferUsages::MAP_READ,
            mapped_at_creation: false,
        });
        let ctx = egui::Context::default();
        ctx.set_visuals(egui::Visuals::dark());
        ctx.options_mut(|opt| opt.max_passes = 1.try_into().unwrap());
        Ok(Self {
            gpu,
            tex,
            view,
            dest,
            ctx,
            w,
            h,
            scale,
            clock: 0,
        })
    }
    pub fn paint(&mut self, mut ui: impl FnMut(&egui::Context)) -> Vec<u8> {
        let size = egui::vec2(self.w as f32, self.h as f32) / self.scale;
        let mut input = egui::RawInput {
            screen_rect: Some(egui::Rect::from_min_size(egui::Pos2::ZERO, size)),
            time: Some(self.clock as f64 / 30.),
            predicted_dt: 1. / 30.,
            ..Default::default()
        };
        self.clock += 1;
        input
            .viewports
            .get_mut(&egui::ViewportId::ROOT)
            .unwrap()
            .native_pixels_per_point = Some(self.scale);
        let output = self.ctx.run(input, |ctx| ui(ctx));
        let paint = self.ctx.tessellate(output.shapes, output.pixels_per_point);
        let mut renderer = self.gpu.renderer.write();
        let device = &self.gpu.device;
        let q = &self.gpu.queue;
        for (id, data) in &output.textures_delta.set {
            renderer.update_texture(device, q, *id, data);
        }
        let desc = egui_wgpu::ScreenDescriptor {
            size_in_pixels: [self.w, self.h],
            pixels_per_point: output.pixels_per_point,
        };
        let mut encoder = device.create_command_encoder(&Default::default());
        let extra = renderer.update_buffers(device, q, &mut encoder, &paint, &desc);
        {
            let pass = encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
                label: Some("Studio interface"),
                color_attachments: &[Some(wgpu::RenderPassColorAttachment {
                    view: &self.view,
                    resolve_target: None,
                    ops: wgpu::Operations {
                        load: wgpu::LoadOp::Clear(wgpu::Color::BLACK),
                        store: wgpu::StoreOp::Store,
                    },
                })],
                depth_stencil_attachment: None,
                timestamp_writes: None,
                occlusion_query_set: None,
            });
            renderer.render(&mut pass.forget_lifetime(), &paint, &desc);
        }
        encoder.copy_texture_to_buffer(
            self.tex.as_image_copy(),
            wgpu::TexelCopyBufferInfo {
                buffer: &self.dest,
                layout: wgpu::TexelCopyBufferLayout {
                    offset: 0,
                    bytes_per_row: Some(self.w * 4),
                    rows_per_image: Some(self.h),
                },
            },
            self.tex.size(),
        );
        q.submit(extra.into_iter().chain([encoder.finish()]));
        for id in &output.textures_delta.free {
            renderer.free_texture(id);
        }
        drop(renderer);
        let buf = self.dest.slice(..);
        let (tx, rx) = std::sync::mpsc::channel();
        buf.map_async(wgpu::MapMode::Read, move |r| tx.send(r).unwrap());
        device.poll(wgpu::Maintain::Wait);
        rx.recv().unwrap().unwrap();
        let out = buf.get_mapped_range().to_vec();
        self.dest.unmap();
        out
    }
}
