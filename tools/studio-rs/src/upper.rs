//! Dry floors. The actual fitted solid and clear approach are shared by
//! collision, stock placement, the Studio viewport and the district mesh.
use crate::{
    assets::{self, AssetLibrary},
    catalogue::{palette, CELL_SIZE},
    circulation::stair_cell,
    footprint::SHELL,
    mesh_builder::{Frame, MeshStream},
    stairs,
    wfc_solver::{local_to_world_xf, SolvedBuilding},
};
use glam::{vec2, Vec2};

pub const TOP: f32 = 0.78;
#[derive(Clone,Debug)]
pub struct Bay {
    pub fixture: Option<crate::rooms::Fit>,
    pub level:u32,
    pub point: Vec2,
    pub yaw: f32,
    pub floor: f32,
    pub kind: Kind,
}
#[derive(Debug, Clone, Copy, PartialEq)]
pub enum Kind {
    Fitted,
    Aid,
    Radio,
    Writing,
    Service,
    Kitchen,
    Seat,
}

impl Bay {
    pub fn origin(&self) -> Vec2 {
        let Some(a)=self.fixture else {return self.point};
        self.point - a.size.rect(Vec2::ZERO,self.yaw,a.scale).c
    }
    pub fn stand(&self) -> Vec2 {
        if let Some(a)=self.fixture {
            let n=vec2(self.yaw.sin(),self.yaw.cos());
            let x=crate::rooms::counter(a.id).map_or(0.,|p|p.x);
            return self.origin()+n*(a.rect.half.y+0.798)-n.perp()*(x*a.scale);
        }
        self.point + vec2(self.yaw.sin(), self.yaw.cos()) * (CELL_SIZE * 0.5 - SHELL - 0.36)
    }
    pub fn dims(&self) -> [f32; 3] {
        if let Some(a)=self.fixture{return a.size.bounds.map(|v|v*a.scale)}
        match self.kind {
            Kind::Seat => [1.87, 0.83, 0.82],
            _ => [1.62, TOP, 0.62],
        }
    }
    fn object(&self) -> Option<(&'static str, f32, f32, f32)> {
        match self.kind {
            Kind::Radio => Some(("radio", 0.95, -0.39, TOP)),
            Kind::Writing => Some(("desk-fan", 0.93, 0.44, TOP)),
            Kind::Kitchen => Some(("kettle", 0.93, -0.37, TOP)),
            Kind::Seat => Some(("sofa", 0.9, 0., 0.)),
            Kind::Aid | Kind::Service | Kind::Fitted => None,
        }
    }
}

pub fn plan(b:&SolvedBuilding)->&[Bay]{&b.upstairs}

pub fn fit(b:&SolvedBuilding)->Vec<Bay>{
    use crate::footprint::Rect;
    let Some(well)=b.stairs else {return vec![]};
    if b.occupant.is_none(){return preview(b)}
    let mut bays=vec![];
    let lobby=Rect::aligned(well.c-well.front*2.483,well.front,vec2(1.389,1.419));
    let plant=crate::mesh_builder::spinning_floor(b);
    for level in 1..stairs::levels(b) {
        let mut route=crate::circulation::Landing::new(b,level,well,&plant);
        let mut avoid=if let Some(p)=&b.stair_plan{
            p.reserve.iter().map(|r|Rect::aligned(r.c,r.front,r.half+Vec2::splat(0.065))).collect()
        }else{vec![well,lobby]};
        for &m in &plant{avoid.push(Rect::aligned(m.c,m.front,m.half+vec2(0.671,1.294)));}
        let mandatory=avoid.len();
        for e in b.edges.iter() {
            let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
            let space=if e.has_gangway_door || e.has_balcony{0.99}else{SHELL+0.112};
            avoid.push(Rect::aligned(vec2(e.wx,e.wz)-n*(space*0.5),n,vec2(1.5,space*0.5)));
        }
        crate::rooms::arrange(b,level,false,|a|{
            let r=a.rect;
            let obstacles=if a.partition(){&avoid[..mandatory]}else{&avoid[..]};
            if obstacles.iter().any(|p|r.overlaps(*p,0.02)){
                return false
            }
            if !r.corners().iter().all(|p|b.cells.iter().any(|c|
                c.floors>level && (crate::rooms::centre(c.gx,c.gz)-*p).abs().max_element()<1.501)) {
                return false
            }
            let work=crate::rooms::counter(a.id).map(|p|a.origin()+r.front*(r.half.y+0.798)+r.side*(p.x*a.scale));
            if !route.fits(r,work) {return false}
            let point=Vec2::from_array(local_to_world_xf(&b.xform,r.c.x,r.c.y));
            bays.push(Bay{fixture:Some(a),point,level,yaw:b.xform.angle+a.yaw(),
                floor:level as f32*b.style.story_height,kind:Kind::Fitted});
            true
        });
    }
    bays
}

// Standalone Studio studies have no booked tenants. Preserve their
// compact sample fittings and the legacy first-aid counter.
fn preview(b: &SolvedBuilding) -> Vec<Bay> {
    let Some(stair) = b.stairs else { return vec![] };
    let well = stair_cell(b).unwrap();
    let lobby = (well.0 - stair.front.x as i32, well.1 - stair.front.y as i32);
    let mut bays = vec![];
    let key =
        b.id.bytes()
            .fold(13u32, |n, c| n.wrapping_mul(31).wrapping_add(c as u32));
    for fl in 1..stairs::levels(b) {
        // Keep the first aid point at most one step on the cell graph from
        // the lobby. It stays accessible even under a stepped roofline.
        let mut edges: Vec<_> = b
            .edges
            .iter()
            .filter(|e| {
                e.floors > fl
                    && !e.has_balcony
                    && !e.has_gangway_door
                    && (e.gx, e.gz) != well
                    && (e.gx, e.gz) != lobby
            })
            .collect();
        edges.sort_by_key(|e| (e.gx - lobby.0).abs() + (e.gz - lobby.1).abs());
        let budget = (b.cells.iter().filter(|c| c.floors > fl).count() / 4).clamp(2, 6);
        let mut cells = vec![];
        for e in edges {
            if cells.len() == budget {
                break;
            }
            if cells
                .iter()
                .any(|&(x, z): &(i32, i32)| (e.gx - x).abs() + (e.gz - z).abs() < 2)
            {
                continue;
            }
            let distance = (e.gx - lobby.0).abs() + (e.gz - lobby.1).abs();
            let yaw = b.xform.angle + (-(e.dir.dx as f32)).atan2(-(e.dir.dz as f32));
            let inward = vec2(yaw.sin(), yaw.cos());
            let wall = Vec2::from_array(local_to_world_xf(&b.xform, e.wx, e.wz));
            let kind = if fl == 1 && cells.is_empty() && distance == 1 && key % 4 == 0 {
                Kind::Aid
            } else {
                match (key as usize + fl as usize + cells.len()) % 4 {
                    _ if b.spec.landmark==Some("spindle_works") => Kind::Service,
                    0 if b.spec.industrial => Kind::Service,
                    0 => Kind::Seat,
                    1 => Kind::Writing,
                    2 if !b.spec.industrial => Kind::Kitchen,
                    _ => Kind::Radio,
                }
            };
            let offset = if kind == Kind::Seat { 0.45 } else { 0.36 };
            bays.push(Bay {
                fixture:None,
                level:fl,
                point: wall + inward * (SHELL + offset),
                yaw,
                floor: fl as f32 * b.style.story_height,
                kind,
            });
            cells.push((e.gx, e.gz));
        }
    }
    bays
}

pub fn furnish(s: &mut MeshStream, b: &SolvedBuilding, library: &AssetLibrary) {
    let Some(stair) = b.stairs else { return };
    let yaw = b.xform.angle + stair.front.x.atan2(stair.front.y);
    let [x, z] = local_to_world_xf(&b.xform, stair.c.x, stair.c.y);
    if let Some(p)=&b.stair_plan {
        p.lights(s,Frame::new(x,b.base_y,z,yaw,2.),b.style.story_height);
    } else { for fl in 1..stairs::levels(b) {
        let h = b.style.story_height;
        let floor = b.base_y + fl as f32 * h;
        let f = Frame::new(x, floor, z, yaw, 2.);
        // Wall lantern on the half landing, and a louvred strip suspended
        // from the slab or roof over the lobby. Lenses seed actual lamps.
        let high = 2.07 - h * 0.5;
        f.box3(s, 0., high, 1.143, 0.85, 0.15, 0.074, palette::INK, 3.);
        f.box3(
            s,
            0.,
            high + 0.033,
            1.09,
            0.74,
            0.077,
            0.05,
            [1., 0.47, 0.23],
            74.,
        );
        let ceiling = h - 0.25;
        f.box3(s, 0., ceiling, -3., 1.6, 0.11, 0.24, palette::INK, 3.);
        f.box3(
            s,
            0.,
            ceiling - 0.051,
            -3.,
            1.46,
            0.056,
            0.145,
            [0.29, 0.83, 1.],
            77.,
        );
        for t in [-1., 1.] {
            f.box3(
                s,
                t * 0.685,
                ceiling - 0.065,
                -3.,
                0.032,
                0.06,
                0.17,
                palette::IRON,
                3.,
            );
        }
    }}
    let mut room_numbers=std::collections::BTreeMap::new();
    for bay in plan(b) {
        if let Some(survey) = &mut s.survey { survey.level = bay.level; }
        let y = b.base_y + bay.floor;
        if let Some(a)=bay.fixture{
            if a.partition(){
                let door=if a.opening().is_some() && b.spec.id=="hotel" {
                    let i=room_numbers.entry(bay.level).or_insert(0);
                    *i+=1;
                    Some((bay.level+1)*100+*i)
                }else{None};
                let f=Frame::new(bay.point.x,y,bay.point.y,bay.yaw,2.);
                crate::rooms::dividers::build(s,f,a,b.seed^bay.level,door);
                continue
            }
            let o=bay.origin();
            let bottom=(a.size.center[1]-a.size.bounds[1]*0.5)*a.scale;
            let first=s.verts.len();
            s.add_asset(library,a.source,a.id,o.x,y-bottom,o.y,bay.yaw,a.scale,2.,a.size.bounds);
            crate::fixtures::fittings::fabrics(&mut s.verts[first..],a.id,b.seed^(bay.level*881));
            continue;
        }
        let f = Frame::new(bay.point.x, y, bay.point.y, bay.yaw, 2.);
        if bay.kind != Kind::Seat {
            let tone = match bay.kind {
                Kind::Aid => palette::CREAM,
                Kind::Kitchen | Kind::Service => palette::BRINE,
                Kind::Radio => palette::SLATE,
                _ => palette::WOOD,
            };
            f.box3(s, 0., 0., 0., 1.52, 0.08, 0.52, palette::INK, 3.);
            f.box3(s, 0., 0.08, 0., 1.58, 0.64, 0.57, tone, 3.);
            f.box3(s, 0., 0.72, 0., 1.62, 0.06, 0.62, palette::ZINC, 3.);
            for t in [-1., 1.] {
                f.box3(s, t * 0.392, 0.125, 0.296, 0.759, 0.55, 0.024, tone, 3.);
                f.box3(
                    s,
                    t * 0.083,
                    0.46,
                    0.319,
                    0.043,
                    0.144,
                    0.032,
                    palette::INK,
                    3.,
                );
            }
            if bay.kind == Kind::Service {
                // Spare carriers and tools on a drawer cabinet in the mill.
                for j in 0..3{
                    let y=0.185+0.166*j as f32;
                    f.box3(s,-0.391,y,0.313,0.689,0.147,0.036,palette::IRON,3.);
                    f.box3(s,-0.391,y+0.042,0.337,0.354,0.027,0.031,palette::ZINC,3.);
                }
                f.box3(s,0.261,TOP,0.,0.819,0.081,0.425,palette::TAR,3.);
                for j in 0..5{
                    let x=-0.047+j as f32*0.149;
                    f.cyl(s,x,TOP+0.081,0.,0.036,0.206,palette::OCHRE,3.,7,0.029,2.);
                    f.cyl(s,x,TOP+0.11,0.,0.062,0.128,palette::ZINC,3.,8,0.063,2.);
                }
            }
            if bay.kind == Kind::Aid {
                f.box3(s, 0., 0.14, 0.315, 0.52, 0.35, 0.023, palette::BRINE, 3.);
                f.box3(s, 0., 0.177, 0.334, 0.085, 0.274, 0.02, palette::CREAM, 3.);
                f.box3(s, 0., 0.27, 0.345, 0.28, 0.085, 0.02, palette::CREAM, 3.);
                // The raid renderer owns the moving lid.
                s.add_asset(
                    library,
                    "container",
                    "Medic",
                    bay.point.x,
                    y + TOP,
                    bay.point.y,
                    bay.yaw,
                    1.,
                    4.,
                    [0.48, 0.35, 0.29],
                );
            }
        }
        if let Some((id, k, offset, top)) = bay.object() {
            let shape = assets::size("prop", id, [0.38, 0.32, 0.38]);
            let [x, y, z] = f.pt(
                offset - shape.center[0] * k,
                top - (shape.center[1] - shape.bounds[1] * 0.5) * k,
                -shape.center[2] * k,
            );
            s.add_asset(library, "prop", id, x, y, z, bay.yaw, k, 2., shape.bounds);
        }
    }
}
