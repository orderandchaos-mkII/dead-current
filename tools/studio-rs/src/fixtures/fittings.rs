//! Fitted interiors. A set has one pivot, a known working side (+Z), and
//! where appropriate a real clear span for stock. The little face graphics
//! are flat triangles, leaving geometry for profiles and moving hardware.
use super::*;
use std::f32::consts::{PI, TAU};

#[path = "fittings/electrical.rs"]
mod electrical;
#[path = "fittings/home.rs"]
mod home;
#[path = "fittings/trade.rs"]
mod trade;
#[path = "fittings/works.rs"]
mod works;

type Colour = [f32; 3];
type Draw = fn(&mut MeshStream, Frame);
const PAPER: Colour = [0.89, 0.85, 0.70];
const PLASTIC: Colour = [0.69, 0.66, 0.53];
const BLACK: Colour = [0.028, 0.035, 0.063];
const WALNUT: Colour = [0.28, 0.135, 0.09];
const VINYL: Colour = [0.12, 0.29, 0.31];
const CYAN: Colour = [0.27, 0.83, 0.88];
const INDIGO: Colour = [0.19, 0.16, 0.34];
const LAMP: Colour = [1., 0.64, 0.23];

pub fn models() -> impl Iterator<Item = AssetMesh> {
    const KIT: &[(&str, &str, &str, Draw)] = &[
        (
            "type-86",
            "Dual floppy workstation",
            "Office",
            electrical::office,
        ),
        (
            "copy-room",
            "Continuous paper printer",
            "Office",
            electrical::printer,
        ),
        (
            "shortwave",
            "Twin-band listening post",
            "Office",
            electrical::receiver,
        ),
        (
            "scope-bench",
            "Oscilloscope and solder station",
            "Office",
            electrical::scope,
        ),
        (
            "pigeonholes",
            "Post sorting desk",
            "Office",
            electrical::mail,
        ),
        (
            "index-steel",
            "Card file drawers",
            "Office",
            electrical::file,
        ),
        (
            "teller",
            "Curved ticket counter",
            "Office",
            electrical::teller,
        ),
        (
            "tube-tv",
            "Woodgrain television and VCR",
            "Home",
            electrical::television,
        ),
        (
            "hi-fi",
            "Component system and LPs",
            "Home",
            electrical::hifi,
        ),
        ("range", "Enamel cooker and sink", "Home", home::range),
        ("galley", "Galley sink and hot plate", "Home", home::galley),
        ("fridge", "Two door refrigerator", "Home", home::fridge),
        (
            "microwave",
            "Microwave and plate stack",
            "Home",
            home::pantry,
        ),
        (
            "pantry",
            "Dresser with crockery and tins",
            "Home",
            home::hutch,
        ),
        (
            "clock-radio",
            "LED clock radio and bedside table",
            "Home",
            home::clock,
        ),
        ("wardrobe", "Mirrored wardrobe", "Home", home::wardrobe),
        (
            "washstand",
            "Basin and lighted mirror",
            "Home",
            home::vanity,
        ),
        (
            "swivel",
            "Oxide red swivel chair",
            "Home",
            home::chair_lounge,
        ),
        (
            "loveseat",
            "Corduroy settee and cushion",
            "Home",
            home::sofa,
        ),
        (
            "record-table",
            "Low table with magazines",
            "Home",
            home::magazines,
        ),
        (
            "breakfast",
            "Drop-leaf breakfast table",
            "Home",
            home::breakfast,
        ),
        (
            "linen-bed",
            "Striped bed and night table",
            "Home",
            home::bed,
        ),
        ("bunk-pair", "Shift bunks with ladder", "Home", home::bunks),
        ("valet", "Travel bench and coat rail", "Home", home::valet),
        (
            "sideboard",
            "Teak sideboard and reading lamp",
            "Home",
            home::sideboard,
        ),
        (
            "roller",
            "Front-load washing machines",
            "Service",
            home::wash,
        ),
        (
            "folding",
            "Laundry counter and baskets",
            "Service",
            home::fold,
        ),
        (
            "cash-wrap",
            "Grocery till and conveyor",
            "Retail",
            trade::till,
        ),
        (
            "night-chiller",
            "Illuminated bottle cooler",
            "Retail",
            trade::chiller,
        ),
        (
            "dry-goods",
            "Double-sided grocery gondola",
            "Retail",
            trade::market,
        ),
        ("fish-ice", "Iced fish under a scale", "Retail", trade::fish),
        (
            "snack-bar",
            "Stools and lunch counter",
            "Retail",
            trade::bar,
        ),
        (
            "coffee",
            "Twin coffee urns and mugs",
            "Retail",
            trade::coffee,
        ),
        (
            "paperbacks",
            "Mixed-height bookshelves",
            "Retail",
            trade::books,
        ),
        (
            "rental",
            "Tape returns and new releases",
            "Retail",
            trade::video,
        ),
        (
            "display-wall",
            "Stacked television monitors",
            "Retail",
            trade::monitors,
        ),
        (
            "chemist",
            "Apothecary drawers and bottles",
            "Medical",
            trade::pharmacy,
        ),
        (
            "triage",
            "Examination couch and drip",
            "Medical",
            trade::triage,
        ),
        (
            "aid-trolley",
            "Enamel dressing trolley",
            "Medical",
            trade::trolley,
        ),
        (
            "centrifuge",
            "Sample preparation bench",
            "Medical",
            trade::lab,
        ),
        ("screen", "Canvas privacy screen", "Medical", trade::screen),
        ("transom", "Reeded glass room divider", "Office", divider),
        ("tools", "Pegboard and vice", "Industry", works::tools),
        ("hoist", "Engine on service frame", "Industry", works::motor),
        ("tackle", "Net beam and cork floats", "Industry", works::net),
        ("brine", "Ice plant condenser", "Industry", works::cold),
        (
            "switchgear",
            "Power distribution board",
            "Industry",
            works::breaker,
        ),
        (
            "sawhorse",
            "Trestles and sawn boards",
            "Industry",
            works::timber,
        ),
        (
            "bales",
            "Tied stacks of newsprint",
            "Industry",
            works::bales,
        ),
        (
            "dispatch",
            "Packing table and parcels",
            "Industry",
            works::packing,
        ),
        ("cart", "Rolling parts chest", "Industry", works::cart),
    ];
    KIT.iter()
        .map(|&(id, title, group, draw)| model(id, title, group, draw))
}

impl Frame {
    pub(crate) fn decal(
        self,
        s: &mut MeshStream,
        x: f32,
        y: f32,
        z: f32,
        w: f32,
        h: f32,
        c: Colour,
        mat: f32,
    ) {
        let l = x - w * 0.5;
        let r = x + w * 0.5;
        s.quad(
            self.pt(l, y, z),
            self.pt(r, y, z),
            self.pt(r, y + h, z),
            self.pt(l, y + h, z),
            c,
            mat,
            1.,
            None,
        );
    }
    pub(crate) fn label(
        self,
        s: &mut MeshStream,
        x: f32,
        y: f32,
        z: f32,
        w: f32,
        h: f32,
        c: Colour,
    ) {
        self.decal(s, x, y, z, w, h, c, 13.);
    }
    pub(crate) fn mat(self, s: &mut MeshStream, x: f32, y: f32, z: f32, w: f32, d: f32, c: Colour) {
        let (l, r, t, b) = (x - w * 0.5, x + w * 0.5, z - d * 0.5, z + d * 0.5);
        s.quad(
            self.pt(l, y, b),
            self.pt(r, y, b),
            self.pt(r, y, t),
            self.pt(l, y, t),
            c,
            13.,
            1.,
            None,
        );
    }
    pub(crate) fn dial(
        self,
        s: &mut MeshStream,
        x: f32,
        y: f32,
        z: f32,
        r: f32,
        c: Colour,
        n: usize,
    ) {
        let at = |i| {
            let a = i as f32 * TAU / n as f32;
            self.pt(x + a.cos() * r, y + a.sin() * r, z)
        };
        for i in 1..n - 1 {
            s.tri(at(0), at(i), at(i + 1), c, 13., 1., None);
        }
    }
    pub(crate) fn stroke(
        self,
        s: &mut MeshStream,
        a: [f32; 2],
        b: [f32; 2],
        z: f32,
        w: f32,
        c: Colour,
        mat: f32,
    ) {
        let d = glam::vec2(b[0] - a[0], b[1] - a[1])
            .normalize_or_zero()
            .perp()
            * (w * 0.5);
        let p = |v: [f32; 2], k: f32| self.pt(v[0] + k * d.x, v[1] + k * d.y, z);
        s.quad(p(a, -1.), p(b, -1.), p(b, 1.), p(a, 1.), c, mat, 1., None);
    }
}

/// A clear working surface 78 cm above the floor. Keep this datum in
/// step with stock.rs and Site::standY for the dry floors.
fn table(s: &mut MeshStream, f: Frame, w: f32, d: f32, top: Colour, body: Colour) {
    let x = w * 0.5 - 0.075;
    for side in [-x, x] {
        f.box3(s, side, 0., 0., 0.068, 0.72, d - 0.085, body, 3.);
        f.box3(s, side, 0., 0., 0.085, 0.052, d - 0.03, TAR, 3.);
    }
    f.box3(s, 0., 0.38, -d * 0.37, w - 0.16, 0.33, 0.041, body, 3.);
    f.box3(
        s,
        0.,
        0.714,
        0.,
        w,
        0.066,
        d,
        top,
        if top == WOOD { 57. } else { 13. },
    );
    f.label(s, 0., 0.724, d * 0.5 + 0.003, w - 0.01, 0.015, body);
}

fn cupboard(
    s: &mut MeshStream,
    f: Frame,
    w: f32,
    d: f32,
    h: f32,
    n: i32,
    tone: Colour,
    top: Colour,
) {
    f.box3(s, 0., 0., 0., w - 0.13, 0.12, d - 0.12, TAR, 3.);
    f.box3(
        s,
        0.,
        0.095,
        0.,
        w - 0.032,
        h - 0.13,
        d - 0.04,
        tint(tone, 0.65),
        3.,
    );
    f.box3(
        s,
        0.,
        h - 0.052,
        0.,
        w,
        0.052,
        d,
        top,
        if top == WOOD { 57. } else { 13. },
    );
    let pitch = (w - 0.06) / n as f32;
    for i in 0..n {
        let x = -w * 0.5 + 0.03 + pitch * (i as f32 + 0.5);
        f.label(s, x, 0.12, d * 0.5 - 0.016, pitch - 0.015, h - 0.19, tone);
        f.label(s, x, h - 0.18, d * 0.5 - 0.011, pitch * 0.44, 0.032, INK);
        f.label(s, x, h - 0.173, d * 0.5 - 0.008, pitch * 0.38, 0.018, ZINC);
    }
}

fn divider(s: &mut MeshStream, f: Frame) {
    f.box3(s, 0., 0., 0., 2.68, 2.184, 0.134, WOOD, 57.);
    f.box3(s, 0., 2.184, 0., 2.68, 0.397, 0.065, GLASS, 3.);
    f.box3(s, 0., 2.565, 0., 2.714, 0.064, 0.151, WALNUT, 57.);
    for x in [-1.315, 1.315] {
        f.box3(s, x, 0., 0., 0.095, 2.615, 0.183, WALNUT, 57.);
    }
    for x in [-0.648, 0., 0.648] {
        f.box3(s, x, 2.174, 0., 0.054, 0.412, 0.134, WOOD, 57.);
    }
    for yaw in [0., PI] {
        let g = f.local(0., 0., 0., yaw, 1.);
        g.label(s, 0., 0.093, 0.071, 2.535, 2.046, PLASTIC);
        for x in [-0.837, 0., 0.837] {
            g.label(s, x, 0.107, 0.075, 0.782, 0.791, VINYL);
            g.label(s, x, 0.954, 0.075, 0.782, 1.121, CHALK);
        }
        for i in -12..=12 {
            g.label(s, i as f32 * 0.101, 2.187, 0.038, 0.025, 0.363, OCEAN);
        }
        g.label(s, 0., 0.79, 0.079, 2.54, 0.059, OCHRE);
    }
}

fn flask(s: &mut MeshStream, f: Frame, x: f32, y: f32, z: f32, tone: Colour) {
    f.cyl(s, x, y, z, 0.047, 0.18, tone, 13., 6, 0.043, 1.);
    f.cyl(s, x, y + 0.175, z, 0.025, 0.044, SLATE, 3., 5, 0.025, 1.);
    f.label(s, x, y + 0.052, z + 0.048, 0.069, 0.077, PAPER);
}
/// Dye and paint variants for this address, chosen once while baking.
/// Only recolour the named panels. Preserve warning colours, emissive
/// dials, metals, paper, and the existing mesh batching and finish tags.
pub fn fabrics(verts: &mut [crate::mesh_builder::Vertex], id: &str, seed: u32) {
    let k = crate::wfc_solver::hash_int(seed as i32) as usize;
    let variants = [
        BRINE,
        [0.562, 0.224, 0.235],
        [0.286, 0.356, 0.571],
        [0.577, 0.388, 0.198],
        [0.283, 0.348, 0.248],
        [0.545, 0.336, 0.389],
        [0.302, 0.263, 0.419],
        [0.186, 0.401, 0.421],
    ];
    let main = variants[k % variants.len()];
    let accent = variants[(k + 3) % variants.len()];
    let wood = [
        WOOD,
        [0.421, 0.217, 0.152],
        [0.315, 0.195, 0.149],
        [0.501, 0.317, 0.214],
    ][(k / 3) % 4];
    let remap: &[(Colour, Colour)] = match id {
        "loveseat" => &[
            (VINYL, tint(main, 0.71)),
            (BRINE, main),
            (TEAL, tint(main, 1.36)),
            (OXIDE, accent),
        ],
        "swivel" => &[(DINER_RED, tint(accent, 1.22)), (OXIDE, accent)],
        "linen-bed" | "bunk-pair" | "studio-daybed" => &[
            (INDIGO, tint(main, 0.78)),
            ([0.10, 0.36, 0.37], main),
            (TEAL, tint(main, 1.22)),
            (WOOD, wood),
            (OXIDE, accent),
        ],
        "type-86" | "scope-bench" => &[(VINYL, tint(main, 0.81)), (OCEAN, tint(main, 0.58))],
        "range" | "galley" | "microwave" | "roller" => &[
            (BRINE, main),
            (tint(BRINE, 1.24), tint(main, 1.24)),
            (tint(BRINE, 0.65), tint(main, 0.65)),
            (VINYL, tint(main, 0.72)),
        ],
        "wardrobe" | "valet" | "sideboard" | "pantry" | "record-table" | "clock-radio"
        | "paperbacks" | "tube-tv" => &[(WOOD, wood), (WALNUT, tint(wood, 0.566))],
        "triage" | "screen" => &[
            (BRINE, main),
            (TEAL, tint(main, 1.24)),
            (VINYL, tint(main, 0.69)),
        ],
        "breakfast" => &[(BRINE, accent), (WOOD, wood), (OXIDE, tint(main, 1.13))],
        _ => return,
    };
    for v in verts {
        for &(from, to) in remap {
            if v.col == from {
                v.col = to;
                break;
            }
        }
    }
}
