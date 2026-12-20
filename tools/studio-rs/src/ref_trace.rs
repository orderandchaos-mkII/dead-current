use eframe::egui::{self, ColorImage, TextureHandle, TextureOptions};
use std::fs;
use std::path::Path;
use std::process::Command;
use std::sync::Arc;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum RefTraceMode {
    EdgeTrace,
    Underlay,
    Overlay,
    UnderlayAndTrace,
}

impl RefTraceMode {
    pub fn label(self) -> &'static str {
        match self {
            RefTraceMode::EdgeTrace => "Edge Trace (Blueprint)",
            RefTraceMode::Underlay => "Photo Underlay",
            RefTraceMode::Overlay => "Photo Overlay",
            RefTraceMode::UnderlayAndTrace => "Underlay + Edge Trace",
        }
    }
}

#[derive(Debug, Clone)]
pub struct RefImageData {
    pub width: u32,
    pub height: u32,
    pub photo_rgba: Vec<u8>,
    pub trace_rgba: Vec<u8>,
}

#[derive(Debug, Clone, Copy)]
pub struct RefTraceGpuParams {
    pub enabled: bool,
    pub opacity: f32,
    pub cx: f32,
    pub cz: f32,
    pub width_m: f32,
    pub height_m: f32,
    pub rot_rad: f32,
    pub use_photo: bool,
}

impl Default for RefTraceGpuParams {
    fn default() -> Self {
        Self {
            enabled: false,
            opacity: 0.45,
            cx: 0.0,
            cz: 0.0,
            width_m: 220.0,
            height_m: 200.0,
            rot_rad: 0.0,
            use_photo: false,
        }
    }
}

pub struct RefTraceState {
    pub visible_2d: bool,
    pub visible_3d: bool,
    pub mode: RefTraceMode,
    pub opacity_2d: f32,
    pub opacity_3d: f32,
    pub cx: f32,
    pub cz: f32,
    pub width_m: f32,
    pub aspect: f32,
    pub rot_deg: f32,
    pub label: String,
    pub data: Option<Arc<RefImageData>>,
    pub photo_tex: Option<TextureHandle>,
    pub trace_tex: Option<TextureHandle>,
    pub gpu_dirty: bool,
    pub gpu_upload_photo: bool,
}

impl Default for RefTraceState {
    fn default() -> Self {
        Self {
            visible_2d: true,
            visible_3d: true,
            mode: RefTraceMode::EdgeTrace,
            opacity_2d: 0.65,
            opacity_3d: 0.42,
            cx: -2.0,
            cz: -4.0,
            width_m: 230.0,
            aspect: 1710.0 / 1590.0,
            rot_deg: 0.0,
            label: "None".into(),
            data: None,
            photo_tex: None,
            trace_tex: None,
            gpu_dirty: false,
            gpu_upload_photo: false,
        }
    }
}

impl RefTraceState {
    pub fn height_m(&self) -> f32 {
        self.width_m / self.aspect.max(0.1)
    }

    pub fn gpu_params(&self) -> RefTraceGpuParams {
        let use_photo = matches!(self.mode, RefTraceMode::Underlay | RefTraceMode::Overlay);
        RefTraceGpuParams {
            enabled: self.visible_3d && self.data.is_some(),
            opacity: self.opacity_3d,
            cx: self.cx,
            cz: self.cz,
            width_m: self.width_m.max(1.0),
            height_m: self.height_m().max(1.0),
            rot_rad: self.rot_deg.to_radians(),
            use_photo,
        }
    }

    pub fn default_calibration(map_key: &str) -> (f32, f32, f32, f32) {
        match map_key {
            // (cx, cz, width_m, rot_deg) calibrated to road anchor coordinates in wherry-quay.json & tower-ramparts.json
            "wherry" => (-2.0, -4.0, 230.0, 0.0),
            "ramparts" => (-7.0, 2.0, 221.0, 0.0),
            _ => (0.0, 0.0, 180.0, 0.0),
        }
    }

    pub fn reset_calibration(&mut self, map_key: &str) {
        let (cx, cz, w, rot) = Self::default_calibration(map_key);
        self.cx = cx;
        self.cz = cz;
        self.width_m = w;
        self.rot_deg = rot;
    }

    pub fn load_for_map(&mut self, root_dir: &Path, map_key: &str) {
        let (file, lbl) = match map_key {
            "wherry" => ("wherry-quay-ref.bmp", "Ipswich · Wherry Quay Source Ref"),
            "ramparts" => ("tower-ramparts-ref.bmp", "Ipswich · Tower Ramparts Source Ref"),
            _ => {
                self.data = None;
                self.photo_tex = None;
                self.trace_tex = None;
                self.label = "No preset reference".into();
                self.gpu_dirty = true;
                return;
            }
        };
        let path = root_dir.join("tools/studio-rs/assets/refs").join(file);
        self.reset_calibration(map_key);
        match load_bmp_as_ref(&path) {
            Ok(img) => {
                self.aspect = img.width as f32 / img.height.max(1) as f32;
                self.data = Some(Arc::new(img));
                self.photo_tex = None;
                self.trace_tex = None;
                self.label = lbl.into();
                self.gpu_dirty = true;
            }
            Err(e) => {
                eprintln!("Ref trace load warning ({}): {}", path.display(), e);
                self.data = None;
                self.label = format!("Missing ref ({})", file);
            }
        }
    }

    pub fn load_custom_image(&mut self, path: &Path) -> Result<(), String> {
        let ext = path
            .extension()
            .and_then(|s| s.to_str())
            .unwrap_or("")
            .to_lowercase();
        let img = if ext == "bmp" {
            load_bmp_as_ref(path)?
        } else {
            let tmp = Path::new("/tmp/dead_current_custom_ref.bmp");
            let st = Command::new("sips")
                .args(["-s", "format", "bmp", "--resampleWidth", "1400"])
                .arg(path)
                .arg("--out")
                .arg(tmp)
                .status()
                .map_err(|e| format!("Failed invoking sips: {}", e))?;
            if !st.success() {
                return Err("macOS sips failed converting reference image".into());
            }
            load_bmp_as_ref(tmp)?
        };
        self.aspect = img.width as f32 / img.height.max(1) as f32;
        self.data = Some(Arc::new(img));
        self.photo_tex = None;
        self.trace_tex = None;
        self.label = path
            .file_name()
            .and_then(|s| s.to_str())
            .unwrap_or("Custom Reference")
            .to_string();
        self.visible_2d = true;
        self.gpu_dirty = true;
        Ok(())
    }

    pub fn ensure_egui_textures(&mut self, ctx: &egui::Context) {
        let Some(data) = &self.data else { return };
        if self.photo_tex.is_none() {
            let img = ColorImage::from_rgba_unmultiplied(
                [data.width as usize, data.height as usize],
                &data.photo_rgba,
            );
            self.photo_tex = Some(ctx.load_texture("ref_photo", img, TextureOptions::LINEAR));
        }
        if self.trace_tex.is_none() {
            let img = ColorImage::from_rgba_unmultiplied(
                [data.width as usize, data.height as usize],
                &data.trace_rgba,
            );
            self.trace_tex = Some(ctx.load_texture("ref_trace", img, TextureOptions::LINEAR));
        }
    }
}

/// Native macOS Finder open-file dialog for loading any PNG/JPG/WEBP/HEIC source map!
pub fn pick_image_file_macos() -> Option<String> {
    let out = Command::new("osascript")
        .args([
            "-e",
            r#"POSIX path of (choose file of type {"public.image"} with prompt "Select Source Reference Map")"#,
        ])
        .output()
        .ok()?;
    if !out.status.success() {
        return None;
    }
    let s = String::from_utf8_lossy(&out.stdout).trim().to_string();
    if s.is_empty() { None } else { Some(s) }
}

/// Read an image directly from the macOS clipboard (Cmd+Ctrl+Shift+4 screenshots, browser Copy Image,
/// Preview/Figma copy, OR Finder-copied image files!) and save/return a ready-to-load path.
pub fn grab_clipboard_image_macos() -> Result<String, String> {
    let script = r#"(() => {
        ObjC.import("AppKit");
        const pb = $.NSPasteboard.generalPasteboard;
        const files = pb.propertyListForType("NSFilenamesPboardType");
        if (files && !files.isNil() && files.count > 0) {
            const p = ObjC.unwrap(files.objectAtIndex(0));
            if (/\.(png|jpe?g|webp|bmp|heic|tiff?)$/i.test(p)) {
                return "FILE:" + p;
            }
        }
        const img = $.NSImage.alloc.initWithPasteboard(pb);
        if (!img || img.isNil()) {
            return "NO_IMAGE";
        }
        const tiff = img.TIFFRepresentation;
        if (!tiff || tiff.isNil()) {
            return "NO_IMAGE";
        }
        const rep = $.NSBitmapImageRep.imageRepWithData(tiff);
        if (!rep || rep.isNil()) {
            return "NO_IMAGE";
        }
        const png = rep.representationUsingTypeProperties($.NSBitmapImageFileTypePNG, $({}));
        if (!png || png.isNil()) {
            return "NO_IMAGE";
        }
        const out = "/tmp/dead_current_clipboard_ref.png";
        png.writeToFileAtomically(out, true);
        return "FILE:" + out;
    })()"#;
    let out = Command::new("osascript")
        .args(["-l", "JavaScript", "-e", script])
        .output()
        .map_err(|e| format!("Clipboard read failed: {}", e))?;
    if !out.status.success() {
        return Err(format!(
            "Clipboard script error: {}",
            String::from_utf8_lossy(&out.stderr).trim()
        ));
    }
    let res = String::from_utf8_lossy(&out.stdout).trim().to_string();
    if let Some(path) = res.strip_prefix("FILE:") {
        Ok(path.to_string())
    } else {
        Err("Clipboard has no image — copy a screenshot (Cmd+Ctrl+Shift+4) or Copy Image first!".into())
    }
}

/// Pure-Rust zero-dependency uncompressed 24/32-bit BMP decoder + Sobel blueprint edge tracer!
pub fn load_bmp_as_ref(path: &Path) -> Result<RefImageData, String> {
    let bytes = fs::read(path).map_err(|e| format!("read {}: {}", path.display(), e))?;
    if bytes.len() < 54 || &bytes[0..2] != b"BM" {
        return Err("Invalid BMP header".into());
    }
    let pix_off = u32::from_le_bytes(bytes[10..14].try_into().unwrap()) as usize;
    let w_raw = i32::from_le_bytes(bytes[18..22].try_into().unwrap());
    let h_raw = i32::from_le_bytes(bytes[22..26].try_into().unwrap());
    let bpp = u16::from_le_bytes(bytes[28..30].try_into().unwrap());
    let comp = u32::from_le_bytes(bytes[30..34].try_into().unwrap());
    if w_raw <= 0 || h_raw == 0 || (bpp != 24 && bpp != 32) || (comp != 0 && comp != 3) {
        return Err(format!(
            "Unsupported BMP format: {}x{} bpp={} comp={}",
            w_raw, h_raw, bpp, comp
        ));
    }
    let w = w_raw as usize;
    let h = h_raw.unsigned_abs() as usize;
    let top_down = h_raw < 0;
    let bytes_per_px = (bpp / 8) as usize;
    let row_stride = (w * bytes_per_px + 3) & !3;
    if pix_off + row_stride * h > bytes.len() {
        return Err("Truncated BMP pixel buffer".into());
    }

    let mut photo_rgba = vec![255u8; w * h * 4];
    for y in 0..h {
        let src_y = if top_down { y } else { h - 1 - y };
        let src_row = pix_off + src_y * row_stride;
        let dst_row = y * w * 4;
        for x in 0..w {
            let so = src_row + x * bytes_per_px;
            let doff = dst_row + x * 4;
            photo_rgba[doff] = bytes[so + 2];     // R
            photo_rgba[doff + 1] = bytes[so + 1]; // G
            photo_rgba[doff + 2] = bytes[so];     // B
            photo_rgba[doff + 3] = 255;
        }
    }

    let trace_rgba = build_edge_trace_rgba(w, h, &photo_rgba);
    Ok(RefImageData {
        width: w as u32,
        height: h as u32,
        photo_rgba,
        trace_rgba,
    })
}

/// Fast Sobel + chromatic-boundary blueprint tracer:
/// Turns any Google Map / satellite screenshot into a crisp transparent-background vector-style trace!
fn build_edge_trace_rgba(w: usize, h: usize, rgba: &[u8]) -> Vec<u8> {
    let mut lum = vec![0.0f32; w * h];
    let mut sat = vec![0.0f32; w * h];
    for i in 0..(w * h) {
        let r = rgba[i * 4] as f32 / 255.0;
        let g = rgba[i * 4 + 1] as f32 / 255.0;
        let b = rgba[i * 4 + 2] as f32 / 255.0;
        lum[i] = r * 0.299 + g * 0.587 + b * 0.114;
        let mx = r.max(g).max(b);
        let mn = r.min(g).min(b);
        sat[i] = mx - mn;
    }

    let mut out = vec![0u8; w * h * 4];
    for y in 1..(h.saturating_sub(1)) {
        for x in 1..(w.saturating_sub(1)) {
            let i00 = (y - 1) * w + (x - 1);
            let i10 = i00 + 1;
            let i20 = i00 + 2;
            let i01 = y * w + (x - 1);
            let i21 = i01 + 2;
            let i02 = (y + 1) * w + (x - 1);
            let i12 = i02 + 1;
            let i22 = i02 + 2;

            let gx = -lum[i00] + lum[i20] - 2.0 * lum[i01] + 2.0 * lum[i21] - lum[i02] + lum[i22];
            let gy = -lum[i00] - 2.0 * lum[i10] - lum[i20] + lum[i02] + 2.0 * lum[i12] + lum[i22];
            let lg = gx.hypot(gy);

            // Also detect chromatic boundaries (e.g. pale cream buildings against soft white/grey roads & blue water!)
            let sx = -sat[i00] + sat[i20] - 2.0 * sat[i01] + 2.0 * sat[i21] - sat[i02] + sat[i22];
            let sy = -sat[i00] - 2.0 * sat[i10] - sat[i20] + sat[i02] + 2.0 * sat[i12] + sat[i22];
            let sg = sx.hypot(sy);

            let mag = (lg * 1.15 + sg * 0.85).max(0.0);
            let strength = ((mag - 0.085) / 0.30).clamp(0.0, 1.0);
            if strength <= 0.02 {
                continue;
            }
            let alpha = (strength.powf(0.75) * 245.0).clamp(0.0, 255.0) as u8;
            let doff = (y * w + x) * 4;
            // Detect water-blue shoreline vs road/building edges for semantic blueprint tinting!
            let r_px = rgba[doff] as f32;
            let b_px = rgba[doff + 2] as f32;
            if b_px > r_px + 28.0 {
                // Harbour / water shoreline -> electric sky-cyan!
                out[doff] = 90;
                out[doff + 1] = 215;
                out[doff + 2] = 255;
            } else if mag > 0.42 {
                // Major road kerbs & prominent building outlines -> bright blueprint mint-cyan
                out[doff] = 74;
                out[doff + 1] = 245;
                out[doff + 2] = 205;
            } else {
                // Fine building outlines & plot dividers -> warm amber-cream trace
                out[doff] = 255;
                out[doff + 1] = 212;
                out[doff + 2] = 110;
            }
            out[doff + 3] = alpha;
        }
    }
    out
}
