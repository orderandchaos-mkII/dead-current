use serde_json::Value;
use std::collections::HashMap;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

#[derive(Debug, Clone)]
pub struct OsmRoad {
    pub pts: Vec<[f32; 2]>,
    pub width_m: f32,
    pub is_major: bool,
    pub is_service: bool,
    pub is_footpath: bool,
    pub highway: String,
    pub name: String,
}

#[derive(Debug, Clone)]
pub struct OsmBuilding {
    pub pts: Vec<[f32; 2]>,
    pub cx: f32,
    pub cz: f32,
    pub area_m2: f32,
    pub levels: u32,
    pub tag_building: String,
    pub tag_shop: String,
    pub tag_amenity: String,
    pub name: String,
}

#[derive(Debug, Clone)]
pub struct OsmZone {
    pub pts: Vec<[f32; 2]>,
    /// "water" | "park" | "carpark" | "industrial" | "commercial" | "residential" | "religious"
    pub kind: &'static str,
    pub name: String,
}

#[derive(Debug, Clone)]
pub struct OsmMapData {
    pub label: String,
    pub origin_lat: f64,
    pub origin_lon: f64,
    pub span_w: f32,
    pub span_h: f32,
    pub roads: Vec<OsmRoad>,
    pub buildings: Vec<OsmBuilding>,
    pub zones: Vec<OsmZone>,
    /// Slide offset in world metres (moves the 1:1 OSM vector map underneath the fixed Level Boundary!)
    pub cx: f32,
    pub cz: f32,
    pub rot_deg: f32,
    pub visible_underlay: bool,
}

impl OsmMapData {
    #[inline]
    pub fn to_world(&self, lx: f32, lz: f32) -> [f32; 2] {
        if self.rot_deg.abs() < 1e-4 {
            [lx + self.cx, lz + self.cz]
        } else {
            let rad = self.rot_deg.to_radians();
            let cs = rad.cos();
            let sn = rad.sin();
            [self.cx + lx * cs - lz * sn, self.cz + lx * sn + lz * cs]
        }
    }
}

pub const OSM_PRESETS: &[(&str, &str, f64, f64)] = &[
    ("01_woodbridge_town", "Woodbridge Town", 52.0933, 1.3145),
    ("02_ipswich_waterfront", "Ipswich Waterfront", 52.0522, 1.1585),
    ("03_ipswich_highstreet", "Ipswich High St", 52.0575, 1.1540),
    ("04_ipswich_landseer", "Ipswich Landseer Rd", 52.0432, 1.1795),
    ("05_norwich_tombland", "Norwich Tombland", 52.6316, 1.2988),
    ("06_lowestoft_harbour", "Lowestoft Harbour", 52.4730, 1.7505),
    ("07_felixstowe_industrial", "Felixstowe Industrial", 51.9648, 1.3260),
    ("08_colchester_highst", "Colchester High St", 51.8898, 0.9035),
    ("09_bury_st_edmunds", "Bury St Edmunds", 52.2458, 0.7148),
    ("10_great_yarmouth_quay", "Great Yarmouth Quay", 52.6062, 1.7250),
    ("11_aldeburgh_coast", "Aldeburgh Coast", 52.1525, 1.6012),
    ("12_stowmarket_town", "Stowmarket Town", 52.1890, 0.9985),
];

/// Parse coordinates from:
/// - Raw coords: "52.0933, 1.3145" or "52.0933 1.3145"
/// - Google Maps URL: "https://www.google.com/maps/@52.0933,1.3145,17z" or "!3d52.0933!4d1.3145"
/// - OpenStreetMap URL: "https://www.openstreetmap.org/#map=17/52.0933/1.3145"
pub fn parse_coords_or_url(raw: &str) -> Option<(f64, f64)> {
    let s = raw.trim();
    if s.is_empty() {
        return None;
    }

    // 1. Google Maps `@lat,lon`
    if let Some(pos) = s.find('@') {
        let rest = &s[pos + 1..];
        let parts: Vec<&str> = rest.split(',').collect();
        if parts.len() >= 2 {
            if let (Ok(lat), Ok(lon)) = (parts[0].trim().parse::<f64>(), parts[1].trim().parse::<f64>()) {
                if (-90.0..=90.0).contains(&lat) && (-180.0..=180.0).contains(&lon) {
                    return Some((lat, lon));
                }
            }
        }
    }

    // 2. Google Maps `!3d<lat>!4d<lon>`
    if let (Some(p3), Some(p4)) = (s.find("!3d"), s.find("!4d")) {
        let lat_s = s[p3 + 3..].split(['!', '&', '?', '/']).next().unwrap_or("");
        let lon_s = s[p4 + 3..].split(['!', '&', '?', '/']).next().unwrap_or("");
        if let (Ok(lat), Ok(lon)) = (lat_s.parse::<f64>(), lon_s.parse::<f64>()) {
            if (-90.0..=90.0).contains(&lat) && (-180.0..=180.0).contains(&lon) {
                return Some((lat, lon));
            }
        }
    }

    // 3. OpenStreetMap `#map=zoom/lat/lon`
    if let Some(pos) = s.find("#map=") {
        let parts: Vec<&str> = s[pos + 5..].split('/').collect();
        if parts.len() >= 3 {
            let lat_s = parts[1].trim();
            let lon_s = parts[2].split(['&', '?', ' ']).next().unwrap_or("").trim();
            if let (Ok(lat), Ok(lon)) = (lat_s.parse::<f64>(), lon_s.parse::<f64>()) {
                if (-90.0..=90.0).contains(&lat) && (-180.0..=180.0).contains(&lon) {
                    return Some((lat, lon));
                }
            }
        }
    }

    // 4. Plain `lat, lon` or `lat lon`
    let cleaned = s.replace(['°', 'N', 'E', 'n', 'e'], " ");
    let nums: Vec<f64> = cleaned
        .split(|c: char| c == ',' || c.is_whitespace() || c == ';')
        .filter(|t| !t.is_empty())
        .filter_map(|t| t.parse::<f64>().ok())
        .collect();
    if nums.len() == 2 && (-90.0..=90.0).contains(&nums[0]) && (-180.0..=180.0).contains(&nums[1]) {
        return Some((nums[0], nums[1]));
    }

    None
}

fn url_encode_simple(s: &str) -> String {
    let mut out = String::with_capacity(s.len() * 2);
    for b in s.bytes() {
        if b.is_ascii_alphanumeric() || matches!(b, b'-' | b'_' | b'.' | b'~') {
            out.push(b as char);
        } else if b == b' ' {
            out.push('+');
        } else {
            out.push_str(&format!("%{:02X}", b));
        }
    }
    out
}

/// Geocode a place name (e.g. "Woodbridge, Suffolk") via OpenStreetMap Nominatim!
pub fn geocode_place_name(query: &str) -> Result<(f64, f64, String), String> {
    let url = format!(
        "https://nominatim.openstreetmap.org/search?format=json&limit=1&q={}",
        url_encode_simple(query.trim())
    );
    let out = Command::new("curl")
        .args(["-sS", "--max-time", "12", "-A", "DeadCurrentWorldStudio/1.0", &url])
        .output()
        .map_err(|e| format!("curl failed: {}", e))?;
    if !out.status.success() {
        return Err(format!("Geocode error: {}", String::from_utf8_lossy(&out.stderr)));
    }
    let v: Value = serde_json::from_slice(&out.stdout)
        .map_err(|e| format!("Geocode JSON error: {}", e))?;
    let Some(first) = v.as_array().and_then(|a| a.first()) else {
        return Err(format!("Location '{}' not found on OpenStreetMap", query));
    };
    let lat = first["lat"]
        .as_str()
        .and_then(|s| s.parse::<f64>().ok())
        .ok_or_else(|| "Missing lat in Nominatim response".to_string())?;
    let lon = first["lon"]
        .as_str()
        .and_then(|s| s.parse::<f64>().ok())
        .ok_or_else(|| "Missing lon in Nominatim response".to_string())?;
    let name = first["display_name"]
        .as_str()
        .map(|s| s.split(',').take(2).collect::<Vec<_>>().join(","))
        .unwrap_or_else(|| query.to_string());
    Ok((lat, lon, name))
}

/// Resolve user query (coordinates, Google/OSM URL, or place name) and fetch/cache real 1:1 OSM vector data!
pub fn resolve_and_fetch_osm(
    root_dir: &Path,
    query: &str,
    half_w_m: f64,
    half_h_m: f64,
) -> Result<OsmMapData, String> {
    let (lat, lon, label) = if let Some((la, lo)) = parse_coords_or_url(query) {
        (la, lo, format!("OSM {:.4}, {:.4}", la, lo))
    } else {
        geocode_place_name(query)?
    };
    fetch_osm_area(root_dir, lat, lon, &label, half_w_m, half_h_m)
}

/// Load a cached preset by file stem (e.g. "01_woodbridge_town") or fetch it if missing!
pub fn load_or_fetch_preset(
    root_dir: &Path,
    file_stem: &str,
    label: &str,
    lat: f64,
    lon: f64,
) -> Result<OsmMapData, String> {
    let p = root_dir
        .join("tools/studio-rs/assets/osm-cache")
        .join(format!("{}.json", file_stem));
    if p.exists() {
        return load_osm_json_file(&p, label, Some((lat, lon)));
    }
    fetch_osm_area(root_dir, lat, lon, label, 300.0, 260.0)
}

/// Fetch a `2*half_w_m × 2*half_h_m` real-world box from OpenStreetMap API v0.6 JSON (cached locally on disk!)
pub fn fetch_osm_area(
    root_dir: &Path,
    lat: f64,
    lon: f64,
    label: &str,
    half_w_m: f64,
    half_h_m: f64,
) -> Result<OsmMapData, String> {
    let cache_dir = root_dir.join("tools/studio-rs/assets/osm-cache");
    let _ = fs::create_dir_all(&cache_dir);
    let cache_key = format!("osm_{:.4}_{:.4}_{:.0}x{:.0}.json", lat, lon, half_w_m * 2.0, half_h_m * 2.0);
    let cache_path: PathBuf = cache_dir.join(cache_key);
    if cache_path.exists() && fs::metadata(&cache_path).map(|m| m.len() > 2000).unwrap_or(false) {
        return load_osm_json_file(&cache_path, label, Some((lat, lon)));
    }

    let dlat = half_h_m / 110_574.0;
    let cos_lat = lat.to_radians().cos().abs().max(0.15);
    let dlon = half_w_m / (111_320.0 * cos_lat);
    let min_lon = lon - dlon;
    let min_lat = lat - dlat;
    let max_lon = lon + dlon;
    let max_lat = lat + dlat;

    // 1. Primary: Official OpenStreetMap API v0.6 JSON (~0.4–1.0s, zero queue, full geometry + tags!)
    let osm_url = format!(
        "https://api.openstreetmap.org/api/0.6/map.json?bbox={:.5},{:.5},{:.5},{:.5}",
        min_lon, min_lat, max_lon, max_lat
    );
    let out = Command::new("curl")
        .args(["-sS", "--max-time", "20", "-A", "DeadCurrentWorldStudio/1.0", &osm_url])
        .output()
        .map_err(|e| format!("curl failed: {}", e))?;

    let raw_bytes = if out.status.success() && out.stdout.len() > 200 && out.stdout[0] == b'{' {
        out.stdout
    } else {
        // 2. Fallback: Overpass API (useful if bbox hits dense city node limit)
        let q = format!(
            "[out:json][timeout:18];(way[\"highway\"]({0:.5},{1:.5},{2:.5},{3:.5});way[\"building\"]({0:.5},{1:.5},{2:.5},{3:.5});way[\"natural\"=\"water\"]({0:.5},{1:.5},{2:.5},{3:.5});way[\"waterway\"]({0:.5},{1:.5},{2:.5},{3:.5});way[\"leisure\"]({0:.5},{1:.5},{2:.5},{3:.5});way[\"landuse\"]({0:.5},{1:.5},{2:.5},{3:.5});way[\"amenity\"]({0:.5},{1:.5},{2:.5},{3:.5}););(._;>;);out body;",
            min_lat, min_lon, max_lat, max_lon
        );
        let out2 = Command::new("curl")
            .args([
                "-sS",
                "--max-time",
                "22",
                "-A",
                "DeadCurrentWorldStudio/1.0",
                "-G",
                "https://overpass-api.de/api/interpreter",
                "--data-urlencode",
                &format!("data={}", q),
            ])
            .output()
            .map_err(|e| format!("Overpass curl failed: {}", e))?;
        if !out2.status.success() || out2.stdout.is_empty() || out2.stdout[0] != b'{' {
            return Err(format!(
                "OSM fetch failed (v0.6: {}, overpass: {})",
                String::from_utf8_lossy(&out.stdout).chars().take(120).collect::<String>(),
                String::from_utf8_lossy(&out2.stderr).chars().take(120).collect::<String>()
            ));
        }
        out2.stdout
    };

    let _ = fs::write(&cache_path, &raw_bytes);
    parse_osm_json(&raw_bytes, label, Some((lat, lon)))
}

pub fn load_osm_json_file(
    path: &Path,
    label: &str,
    origin_hint: Option<(f64, f64)>,
) -> Result<OsmMapData, String> {
    let raw = fs::read(path).map_err(|e| format!("Read OSM file failed: {}", e))?;
    parse_osm_json(&raw, label, origin_hint)
}

fn poly_area_abs(pts: &[[f32; 2]]) -> f32 {
    if pts.len() < 3 {
        return 0.0;
    }
    let mut a = 0.0f32;
    for i in 0..pts.len() {
        let p = pts[i];
        let q = pts[(i + 1) % pts.len()];
        a += p[0] * q[1] - q[0] * p[1];
    }
    (a * 0.5).abs()
}

/// Convert a linear waterway (e.g. narrow river/stream) into a closed ribbon polygon of width `w_m`.
fn ribbon_to_poly(pts: &[[f32; 2]], half_w: f32) -> Vec<[f32; 2]> {
    if pts.len() < 2 {
        return Vec::new();
    }
    let mut left = Vec::with_capacity(pts.len());
    let mut right = Vec::with_capacity(pts.len());
    for i in 0..pts.len() {
        let (dx, dz) = if i == 0 {
            (pts[1][0] - pts[0][0], pts[1][1] - pts[0][1])
        } else if i + 1 == pts.len() {
            (pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1])
        } else {
            (pts[i + 1][0] - pts[i - 1][0], pts[i + 1][1] - pts[i - 1][1])
        };
        let l = dx.hypot(dz).max(1e-4);
        let nx = -dz / l * half_w;
        let nz = dx / l * half_w;
        left.push([pts[i][0] + nx, pts[i][1] + nz]);
        right.push([pts[i][0] - nx, pts[i][1] - nz]);
    }
    right.reverse();
    left.extend(right);
    left
}

fn parse_width_tag(tags: &serde_json::Map<String, Value>) -> Option<f32> {
    if let Some(ws) = tags.get("width").and_then(|v| v.as_str()) {
        let num = ws.split_whitespace().next().unwrap_or("").trim_end_matches('m');
        if let Ok(v) = num.parse::<f32>() {
            if (1.5..=28.0).contains(&v) {
                return Some(v);
            }
        }
    }
    if let Some(ls) = tags.get("lanes").and_then(|v| v.as_str()) {
        if let Ok(lanes) = ls.parse::<f32>() {
            if (1.0..=6.0).contains(&lanes) {
                return Some((lanes * 3.4 + 1.4).clamp(4.2, 18.0));
            }
        }
    }
    None
}

pub fn parse_osm_json(
    raw: &[u8],
    label: &str,
    origin_hint: Option<(f64, f64)>,
) -> Result<OsmMapData, String> {
    let root: Value = serde_json::from_slice(raw).map_err(|e| format!("Invalid OSM JSON: {}", e))?;
    let elements = root
        .get("elements")
        .and_then(|v| v.as_array())
        .ok_or_else(|| "OSM JSON missing 'elements' array".to_string())?;

    // 1. Collect all nodes (id -> (lat, lon))
    let mut node_coords: HashMap<i64, (f64, f64)> = HashMap::with_capacity(elements.len());
    let (mut min_lat, mut max_lat) = (f64::INFINITY, f64::NEG_INFINITY);
    let (mut min_lon, mut max_lon) = (f64::INFINITY, f64::NEG_INFINITY);

    for el in elements {
        if el.get("type").and_then(|v| v.as_str()) == Some("node") {
            if let (Some(id), Some(lat), Some(lon)) = (
                el.get("id").and_then(|v| v.as_i64()),
                el.get("lat").and_then(|v| v.as_f64()),
                el.get("lon").and_then(|v| v.as_f64()),
            ) {
                node_coords.insert(id, (lat, lon));
                min_lat = min_lat.min(lat);
                max_lat = max_lat.max(lat);
                min_lon = min_lon.min(lon);
                max_lon = max_lon.max(lon);
            }
        }
    }
    if node_coords.is_empty() {
        return Err("OSM response contained zero nodes".into());
    }

    // Prefer explicit `bounds` object from OSM v0.6 API if present, else origin_hint, else node midpoint
    let (origin_lat, origin_lon, span_w, span_h) = if let Some(b) = root.get("bounds") {
        let bl0 = b["minlat"].as_f64().unwrap_or(min_lat);
        let bl1 = b["maxlat"].as_f64().unwrap_or(max_lat);
        let bo0 = b["minlon"].as_f64().unwrap_or(min_lon);
        let bo1 = b["maxlon"].as_f64().unwrap_or(max_lon);
        let olat = (bl0 + bl1) * 0.5;
        let olon = (bo0 + bo1) * 0.5;
        let sw = ((bo1 - bo0) * 111_320.0 * olat.to_radians().cos().abs()) as f32;
        let sh = ((bl1 - bl0) * 110_574.0) as f32;
        (olat, olon, sw.max(120.0), sh.max(120.0))
    } else if let Some((olat, olon)) = origin_hint {
        let sw = ((max_lon - min_lon) * 111_320.0 * olat.to_radians().cos().abs()) as f32;
        let sh = ((max_lat - min_lat) * 110_574.0) as f32;
        (olat, olon, sw.max(120.0), sh.max(120.0))
    } else {
        let olat = (min_lat + max_lat) * 0.5;
        let olon = (min_lon + max_lon) * 0.5;
        let sw = ((max_lon - min_lon) * 111_320.0 * olat.to_radians().cos().abs()) as f32;
        let sh = ((max_lat - min_lat) * 110_574.0) as f32;
        (olat, olon, sw.max(120.0), sh.max(120.0))
    };

    let m_per_lon = 111_320.0 * origin_lat.to_radians().cos();
    let m_per_lat = 110_574.0;
    let project = |lat: f64, lon: f64| -> [f32; 2] {
        [
            ((lon - origin_lon) * m_per_lon) as f32,
            (-(lat - origin_lat) * m_per_lat) as f32,
        ]
    };

    let mut roads = Vec::new();
    let mut buildings = Vec::new();
    let mut zones = Vec::new();

    // 2. Parse all ways (roads, buildings, water, parks, car parks, landuse)
    for el in elements {
        if el.get("type").and_then(|v| v.as_str()) != Some("way") {
            continue;
        }
        let Some(tags) = el.get("tags").and_then(|v| v.as_object()) else {
            continue;
        };
        let Some(nids) = el.get("nodes").and_then(|v| v.as_array()) else {
            continue;
        };
        let mut pts = Vec::with_capacity(nids.len());
        for nid in nids {
            if let Some(id) = nid.as_i64() {
                if let Some(&(la, lo)) = node_coords.get(&id) {
                    pts.push(project(la, lo));
                }
            }
        }
        if pts.len() < 2 {
            continue;
        }
        let is_closed = pts.len() >= 4
            && (pts[0][0] - pts.last().unwrap()[0]).hypot(pts[0][1] - pts.last().unwrap()[1]) < 0.2;
        let name = tags
            .get("name")
            .and_then(|v| v.as_str())
            .unwrap_or("")
            .to_string();

        // A) Buildings
        if let Some(btag) = tags.get("building").and_then(|v| v.as_str()) {
            if btag != "no" && pts.len() >= 3 {
                let mut ring = pts.clone();
                if is_closed {
                    ring.pop();
                }
                let area = poly_area_abs(&ring);
                if area >= 10.0 {
                    let cx = ring.iter().map(|p| p[0]).sum::<f32>() / ring.len() as f32;
                    let cz = ring.iter().map(|p| p[1]).sum::<f32>() / ring.len() as f32;
                    let levels = tags
                        .get("building:levels")
                        .and_then(|v| v.as_str())
                        .and_then(|s| s.parse::<f32>().ok())
                        .map(|f| f.round().clamp(1.0, 5.0) as u32)
                        .unwrap_or(2);
                    buildings.push(OsmBuilding {
                        pts: ring,
                        cx,
                        cz,
                        area_m2: area,
                        levels,
                        tag_building: btag.to_string(),
                        tag_shop: tags.get("shop").and_then(|v| v.as_str()).unwrap_or("").to_string(),
                        tag_amenity: tags.get("amenity").and_then(|v| v.as_str()).unwrap_or("").to_string(),
                        name: name.clone(),
                    });
                }
            }
            continue;
        }

        // B) Roads / Highways (ignore indoor/underground/area plazas)
        if let Some(hw) = tags.get("highway").and_then(|v| v.as_str()) {
            let is_area = tags.get("area").and_then(|v| v.as_str()) == Some("yes");
            let is_tunnel = tags.get("tunnel").and_then(|v| v.as_str()).is_some();
            if is_area || is_tunnel || matches!(hw, "proposed" | "construction" | "bus_stop" | "crossing" | "elevator" | "corridor") {
                continue;
            }
            let explicit_w = parse_width_tag(tags);
            let (def_w, is_major, is_service, is_footpath) = match hw {
                "motorway" | "motorway_link" | "trunk" | "trunk_link" => (11.5, true, false, false),
                "primary" | "primary_link" => (9.8, true, false, false),
                "secondary" | "secondary_link" => (8.4, true, false, false),
                "tertiary" | "tertiary_link" => (7.2, true, false, false),
                "unclassified" | "residential" | "living_street" | "road" => (6.0, false, false, false),
                "pedestrian" => (5.2, false, true, false),
                "service" | "track" => {
                    // Skip tiny parking aisles & private driveways so they don't shatter car parks / yards into slivers!
                    let svc = tags.get("service").and_then(|v| v.as_str()).unwrap_or("");
                    if matches!(svc, "parking_aisle" | "driveway" | "drive-through") {
                        continue;
                    }
                    (4.4, false, true, false)
                }
                "footway" | "path" | "cycleway" | "bridleway" | "steps" => (2.6, false, false, true),
                _ => continue,
            };
            roads.push(OsmRoad {
                pts,
                width_m: explicit_w.unwrap_or(def_w).clamp(2.4, 15.0),
                is_major,
                is_service,
                is_footpath,
                highway: hw.to_string(),
                name,
            });
            continue;
        }

        // C) Water (Closed water polygons + linear rivers/canals)
        let nat = tags.get("natural").and_then(|v| v.as_str()).unwrap_or("");
        let ww = tags.get("waterway").and_then(|v| v.as_str()).unwrap_or("");
        if nat == "water" || nat == "bay" || nat == "coastline" || ww == "dock" || ww == "riverbank" || ww == "basin" {
            if is_closed && pts.len() >= 4 {
                let mut ring = pts;
                ring.pop();
                if poly_area_abs(&ring) >= 35.0 {
                    zones.push(OsmZone { pts: ring, kind: "water", name });
                }
            }
            continue;
        }
        if matches!(ww, "river" | "canal" | "stream" | "drain") {
            let half_w = match ww {
                "river" => 8.0,
                "canal" => 5.5,
                _ => 2.5,
            };
            let poly = ribbon_to_poly(&pts, half_w);
            if poly.len() >= 4 {
                zones.push(OsmZone { pts: poly, kind: "water", name });
            }
            continue;
        }

        // D) Parks, Car Parks & Semantic Landuse Zones (Closed polygons)
        if is_closed && pts.len() >= 4 {
            let mut ring = pts;
            ring.pop();
            if poly_area_abs(&ring) < 30.0 {
                continue;
            }
            let leisure = tags.get("leisure").and_then(|v| v.as_str()).unwrap_or("");
            let landuse = tags.get("landuse").and_then(|v| v.as_str()).unwrap_or("");
            let amenity = tags.get("amenity").and_then(|v| v.as_str()).unwrap_or("");

            let kind_opt = if amenity == "parking" {
                Some("carpark")
            } else if amenity == "place_of_worship" || landuse == "religious" || landuse == "cemetery" {
                Some("religious")
            } else if matches!(
                leisure,
                "park" | "garden" | "pitch" | "recreation_ground" | "playground" | "nature_reserve" | "common" | "bowling_green"
            ) || matches!(
                landuse,
                "grass" | "meadow" | "forest" | "village_green" | "recreation_ground" | "allotments" | "orchard"
            ) || matches!(nat, "wood" | "scrub" | "heath" | "grassland")
            {
                Some("park")
            } else if matches!(landuse, "industrial" | "port" | "depot" | "quarry" | "brownfield") {
                Some("industrial")
            } else if matches!(landuse, "commercial" | "retail") {
                Some("commercial")
            } else if landuse == "residential" {
                Some("residential")
            } else {
                None
            };
            if let Some(kind) = kind_opt {
                zones.push(OsmZone { pts: ring, kind, name });
            }
        }
    }

    Ok(OsmMapData {
        label: label.to_string(),
        origin_lat,
        origin_lon,
        span_w,
        span_h,
        roads,
        buildings,
        zones,
        cx: 0.0,
        cz: 0.0,
        rot_deg: 0.0,
        visible_underlay: true,
    })
}
