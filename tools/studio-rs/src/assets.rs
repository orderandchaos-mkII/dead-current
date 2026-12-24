use std::collections::HashMap;
use std::fs;
use std::path::Path;

// Street Works boxes are [x,z,width,depth,height,base,surface tag]. The
// authoring shelf and a solved raid use the same unrotated mesh pivot.
#[derive(serde::Deserialize)]
pub struct StreetCover {
    pub boxes: Vec<[f32; 7]>,
    // A switchback anchored at local (x,z), facing +/-Z, rising to a deck.
    #[serde(default)]
    pub stairs: Vec<[f32; 4]>,
}
type Cover = HashMap<String, StreetCover>;
static COVER: std::sync::OnceLock<Cover> = std::sync::OnceLock::new();

pub fn street_cover(source: &str, id: &str) -> Option<&'static StreetCover> {
    COVER.get()?.get(&format!("{source}:{id}"))
}

fn read_cover(bytes: &[u8]) -> Result<Cover, String> {
    if bytes.is_empty() {
        return Ok(Cover::new());
    }
    let json = bytes.strip_prefix(b"COV1").ok_or("Invalid street cover trailer")?;
    let cover: Cover = serde_json::from_slice(json).map_err(|e| format!("Street cover: {e}"))?;
    for (id, parts) in &cover {
        let stairs=!parts.stairs.is_empty();
        if parts.boxes.is_empty()
            || parts.boxes.iter().any(|p|p[6]==-3.)!=stairs
            || parts.boxes.iter().any(|p|p[6]==-2.)!=stairs
            || parts.boxes.iter().any(|p| {
            !p.iter().all(|v| v.is_finite()) || p[2..5].iter().any(|&v| v <= 0.)
                || p[5] < 0. || !(matches!(p[6], 0. | 1.)
                    || (!parts.stairs.is_empty() && matches!(p[6], -2. | -3.)))
        }) || parts.stairs.iter().any(|a| {
            !a.iter().all(|v| v.is_finite()) || a[2].abs()!=1. || a[3]<=1.88
                || !parts.boxes.iter().any(|p|p[6]==-3. && (p[4]+p[5]-a[3]).abs()<0.01)
        }) {
            return Err(format!("Invalid street cover dimensions for {id}"));
        }
    }
    Ok(cover)
}

#[test]
fn cover_trailer_checks_stairs_and_keeps_legacy_packs_readable() {
    assert!(read_cover(&[]).unwrap().is_empty());
    assert_eq!(read_cover(br#"COV1{"street:example":{"boxes":[[0,0,1,1,1,0,1]]}}"#).unwrap().len(),1);
    for bad in [
        "COV2{}", "COV1{", r#"COV1{"s":{"boxes":[]}}"#,
        r#"COV1{"s":{"boxes":[[0,0,-1,1,1,0,0]]}}"#,
        r#"COV1{"s":{"boxes":[[0,0,1,1,1,0,2]]}}"#,
        r#"COV1{"s":{"boxes":[[0,0,1,1,1,0,-2]]}}"#,
        r#"COV1{"s":{"boxes":[[0,0,1,1,1,0,0]],"stairs":[[0,0,1,3]]}}"#,
        r#"COV1{"s":{"boxes":[[0,0,1,1,1,0,-2],[0,0,1,1,1,1,-3]],"stairs":[[0,0,1,3]]}}"#,
    ] {
        assert!(read_cover(bad.as_bytes()).is_err(),"{bad}");
    }
}

#[derive(Debug, Clone)]
pub struct AssetMesh {
    pub id: String,
    pub source: String,
    pub title: String,
    pub group: String,
    pub bounds: [f32; 3],
    pub center: [f32; 3],
    /// Interleaved 10 floats per vertex: [px, py, pz, nx, ny, nz, r, g, b, mat_id]
    pub verts: Vec<f32>,
}

#[derive(Default)]
pub struct AssetLibrary {
    pub items: Vec<AssetMesh>,
    pub by_key: HashMap<String, usize>,
}

impl AssetLibrary {
    pub fn load_from_bin(path: &Path) -> Result<Self, String> {
        let data = fs::read(path).map_err(|e| format!("Failed reading {}: {}", path.display(), e))?;
        if data.len() < 8 || &data[0..4] != b"DCA1" {
            return Err("Invalid asset-pack.bin header (expected DCA1)".to_string());
        }
        let count = u32::from_le_bytes(data[4..8].try_into().unwrap()) as usize;
        let mut off = 8usize;
        let mut items = Vec::with_capacity(count);
        let mut by_key = HashMap::with_capacity(count);

        let read_str = |buf: &[u8], o: &mut usize| -> Result<String, String> {
            if *o + 2 > buf.len() {
                return Err("Unexpected EOF reading string length".into());
            }
            let l = u16::from_le_bytes(buf[*o..*o + 2].try_into().unwrap()) as usize;
            *o += 2;
            if *o + l > buf.len() {
                return Err("Unexpected EOF reading string body".into());
            }
            let s = String::from_utf8_lossy(&buf[*o..*o + l]).into_owned();
            *o += l;
            Ok(s)
        };
        let read_f32 = |buf: &[u8], o: &mut usize| -> f32 {
            let v = f32::from_le_bytes(buf[*o..*o + 4].try_into().unwrap());
            *o += 4;
            v
        };

        for idx in 0..count {
            let id = read_str(&data, &mut off)?;
            let source = read_str(&data, &mut off)?;
            let title = read_str(&data, &mut off)?;
            let group = read_str(&data, &mut off)?;
            if off + 28 > data.len() {
                return Err("Unexpected EOF reading asset metadata".into());
            }
            let bounds = [
                read_f32(&data, &mut off),
                read_f32(&data, &mut off),
                read_f32(&data, &mut off),
            ];
            let center = [
                read_f32(&data, &mut off),
                read_f32(&data, &mut off),
                read_f32(&data, &mut off),
            ];
            let v_count = u32::from_le_bytes(data[off..off + 4].try_into().unwrap()) as usize;
            off += 4;
            let f_count = v_count * 10;
            let byte_len = f_count * 4;
            if off + byte_len > data.len() {
                return Err("Unexpected EOF reading asset vertex buffer".into());
            }
            let mut verts = vec![0.0f32; f_count];
            let dst: &mut [u8] = bytemuck::cast_slice_mut(&mut verts);
            dst.copy_from_slice(&data[off..off + byte_len]);
            off += byte_len;

            let key = format!("{}:{}", source, id);
            by_key.insert(key, idx);
            items.push(AssetMesh {
                id,
                source,
                title,
                group,
                bounds,
                center,
                verts,
            });
        }

        for model in crate::fixtures::catalogue().into_iter().chain(crate::fixtures::machinery())
            .chain(crate::fixtures::fittings::models()) {
            by_key.insert(format!("{}:{}",model.source,model.id),items.len());
            items.push(model);
        }
        let cover = read_cover(&data[off..])?;
        COVER.get_or_init(|| cover);
        SIZES.get_or_init(|| measure(&items));
        Ok(Self { items, by_key })
    }

    pub fn get(&self, source: &str, id: &str) -> Option<&AssetMesh> {
        let key = format!("{}:{}", source, id);
        self.by_key.get(&key).map(|&i| &self.items[i])
    }
}

/// Mesh vertices are not necessarily centred on their placement origin. Use the
/// rendered footprint (including overhang and scale), not catalogue estimates.
#[derive(Debug, Copy, Clone)]
pub struct Size {
    pub bounds: [f32;3],
    pub center: [f32;3],
}
impl Size {
    pub fn rect(self, origin:glam::Vec2, yaw:f32, scale:f32) -> crate::footprint::Rect {
        let half=glam::vec2(self.bounds[0],self.bounds[2])*scale*0.5;
        let mut r=crate::footprint::Rect::new(origin,yaw,half);
        r.c=r.to_world(glam::vec2(self.center[0],self.center[2])*scale);
        r
    }
}
type Sizes = HashMap<String,HashMap<String,Size>>;
static SIZES: std::sync::OnceLock<Sizes> = std::sync::OnceLock::new();

fn measure(items:&[AssetMesh])->Sizes {
    let mut sizes = Sizes::new();
    for item in items {
        let mut lo=glam::Vec3::splat(f32::INFINITY);
        let mut hi=-lo;
        for v in item.verts.chunks_exact(10) {
            let p=glam::vec3(v[0],v[1],v[2]);
            lo=lo.min(p);hi=hi.max(p);
        }
        if !lo.is_finite() || !hi.is_finite() { continue; }
        sizes.entry(item.source.clone()).or_default().insert(item.id.clone(),Size{
            bounds:(hi-lo).to_array(),
            center:((lo+hi)*0.5).to_array(),
        });
    }
    sizes
}
pub fn measured(source:&str,id:&str)->Option<Size>{
    // Normal launch primes the index during asset loading. Geometry-only callers
    // (tests and benchmarks) must resolve the very same bounds before solving.
    if SIZES.get().is_none() {
        let _=AssetLibrary::load_from_bin(&Path::new(env!("CARGO_MANIFEST_DIR")).join("assets/asset-pack.bin"));
    }
    SIZES.get()?.get(source)?.get(id).copied()
}
pub fn size(source:&str,id:&str, fallback:[f32;3])->Size{
    measured(source,id).unwrap_or(Size{bounds:fallback,center:[0.,fallback[1]*0.5,0.]})
}
