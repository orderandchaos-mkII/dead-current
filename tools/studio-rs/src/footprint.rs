//! Ground-plane geometry in metres, shared by planning, validation and export.
//! A cell edge is the OUTSIDE of a facade. Boundary walls are drawn on their centreline.
use crate::catalogue::{wall_spec, CELL_SIZE};
use crate::urban_wfc::AutoWall;
use crate::wfc_solver::{local_to_world_xf, SolvedBuilding};
use glam::{vec2, Vec2};

// Keep in step with blocked() and walkable() in game.hpp and navigation.hpp.
pub const PLAYER_WIDTH: f32 = 2.0 * 0.36;
pub const MIN_GAP: f32 = 2.0 * PLAYER_WIDTH;
pub const PREFERRED_GAP: f32 = 3.0 * PLAYER_WIDTH;
pub const SEAM: f32 = 0.025;
pub const SQUARE_COS: f32 = 0.9781476; // 12 degrees from the outward normal
pub const SHELL: f32 = 0.28;
pub const FLOOR: f32 = 0.06;

// Authored trees have a wide, high crown. Only the trunk obstructs a
// pedestrian or displaces a fixture on the ground floor. The gameplay
// hull is aligned to the district, even when the building turns.
pub fn trunk(id: &str, scale: f32) -> Option<f32> {
    matches!(id, "ash" | "wind-pine" | "pollard" | "apple" | "snag").then_some(0.52 * scale)
}

pub fn floor_prop(p: &crate::model::PlacedProp, b: &SolvedBuilding) -> Rect {
    let centre=Vec2::from_array(crate::wfc_solver::world_to_local_xf(&b.xform,p.x,p.z));
    if let Some(width)=trunk(&p.asset_id,p.scale) {
        return Rect::new(centre,-b.xform.angle,Vec2::splat(width*0.5));
    }
    crate::assets::size(&p.source,&p.asset_id,p.bounds).rect(centre,p.angle-b.xform.angle,p.scale)
}

// The extraction sign spans east/west. The approach faces the centre of
// the district. Reserve the landing before fitting lot walls and furniture.
pub const EXIT_POST: f32 = 2.755;
pub const EXIT_RADIUS: f32 = 3.6;
pub const EXIT_SPACE: f32 = EXIT_RADIUS+0.59;
pub const EXIT_RUN: f32 = 6.8;
pub fn exit_clearance(x: f32, z: f32) -> [Rect; 2] {
    let p = vec2(x, z);
    [
        Rect::new(p, 0., vec2(EXIT_POST + 2., EXIT_SPACE)),
        Line::new(p, p - vec2(0., z.signum() * EXIT_RUN)).rect(1.09),
    ]
}

// The freight prop and the old container socket both open in a raid.
// Keep the shell in sync with Renderer::placeFreight in loot-art.cpp.
pub fn freight(id:&str)->bool { matches!(id, "crate" | "Freight") }
pub const CASE_WIDTH:f32=0.94;
pub const CASE_DEPTH:f32=0.62;
pub const CASE_HEIGHT:f32=0.65;

#[derive(Clone, Copy, Debug)]
pub struct Line {
    pub a: Vec2,
    pub b: Vec2,
}

impl Line {
    pub fn new(a: Vec2, b: Vec2) -> Self { Self { a, b } }
    pub fn wall(w: &AutoWall) -> Self {
        Self::new(vec2(w.ax,w.az), vec2(w.bx,w.bz))
    }
    pub fn len(self) -> f32 { self.a.distance(self.b) }
    pub fn mid(self) -> Vec2 { (self.a+self.b)*0.5 }
    pub fn dir(self) -> Vec2 { (self.b-self.a).normalize_or_zero() }
    pub fn closest(self, p: Vec2) -> Vec2 {
        let v = self.b - self.a;
        self.a + v * ((p-self.a).dot(v) / v.length_squared().max(1e-12)).clamp(0.0, 1.0)
    }
    pub fn distance(self, p: Vec2) -> f32 { self.closest(p).distance(p) }
    pub fn at_end(self, i: usize) -> Vec2 { if i==0 {self.a} else {self.b} }
    pub fn reversed(self) -> Self { Self::new(self.b,self.a) }
    pub fn intersects(self, other: Self) -> Option<Vec2> {
        let a = self.b - self.a;
        let b = other.b - other.a;
        let det = a.perp_dot(b);
        if det.abs() < 1e-6 {return None}
        let t = (other.a-self.a).perp_dot(b)/det;
        let u = (other.a-self.a).perp_dot(a)/det;
        if (0.0..=1.0).contains(&t) && (0.0..=1.0).contains(&u) {
            Some(self.a + t*a)
        } else {None}
    }
    pub fn gap(self, other: Self) -> f32 {
        if self.intersects(other).is_some() {return 0.0}
        self.distance(other.a).min(self.distance(other.b)).min(other.distance(self.a)).min(other.distance(self.b))
    }
    pub fn rect(self, half_width: f32) -> Rect {
        Rect::aligned(self.mid(), self.dir(), vec2(half_width, self.len()*0.5))
    }
}

#[derive(Clone, Copy, Debug)]
pub struct Rect {
    pub c: Vec2,
    pub side: Vec2,
    pub front: Vec2,
    pub half: Vec2,
    extent: Vec2,
}
impl Rect {
    pub fn new(c: Vec2, yaw: f32, half: Vec2) -> Self {
        Self::aligned(c, vec2(yaw.sin(),yaw.cos()),half)
    }
    /// `front` is the world direction of local +Z, matching Frame::pt.
    pub fn aligned(c: Vec2, front: Vec2, half: Vec2) -> Self {
        let front=if front.length_squared()<0.5 {Vec2::Y} else {front};
        let side = -front.perp();
        Self {c,side,front,half,extent:side.abs()*half.x + front.abs()*half.y}
    }
    pub fn local_vector(self, v: Vec2) -> Vec2 {
        vec2(v.dot(self.side), v.dot(self.front))
    }
    pub fn to_local(self, p: Vec2) -> Vec2 {
        self.local_vector(p - self.c)
    }
    pub fn to_world(self, p: Vec2) -> Vec2 { self.c+self.side*p.x+self.front*p.y }
    pub fn corners(self) -> [Vec2;4] {
        let x=self.side*self.half.x;
        let y=self.front*self.half.y;
        [self.c-x-y,self.c+x-y,self.c+x+y,self.c-x+y]
    }
    pub fn point_gap(self,p:Vec2)->f32 {
        (self.to_local(p).abs()-self.half).max(Vec2::ZERO).length()
    }
    pub fn near(self, other: Self, pad:f32) -> bool {
        (self.c-other.c).abs().cmple(self.extent+other.extent+Vec2::splat(pad)).all()
    }
    pub fn radius(self, axis:Vec2) -> f32 {
        self.half.x*self.side.dot(axis).abs()+self.half.y*self.front.dot(axis).abs()
    }
    /// Positive when disjoint. Negative values are minimum translation depths.
    pub fn separation(self, other:Self) -> f32 {
        let d=self.c-other.c;
        let mut s=f32::NEG_INFINITY;
        for a in [self.side,self.front,other.side,other.front] {
            s=s.max(d.dot(a).abs()-self.radius(a)-other.radius(a));
        }
        s
    }
    pub fn overlaps(self, other:Self, pad:f32)->bool {
        self.near(other,pad.max(0.0)) && self.separation(other)<pad
    }
    /// Exact Euclidean corner clearance as well as the closest parallel faces.
    pub fn gap(self, other:Self) -> f32 {
        let sep=self.separation(other);
        if sep<=0.0 {return sep}
        let mut d=f32::INFINITY;
        for p in self.corners(){d=d.min(other.point_gap(p))}
        for p in other.corners(){d=d.min(self.point_gap(p))}
        d
    }
}

#[derive(Clone,Copy,Debug)]
pub struct Face {
    pub line:Line,
    pub normal:Vec2,
    pub opening:f32,
    pub party:bool,
}
impl Face {
    pub fn fits(self, end:Vec2, away:Vec2)->bool {
        !self.party && self.line.distance(end)<=SEAM && self.normal.dot(away)>=SQUARE_COS
            && self.line.mid().distance(end) >= self.opening
    }
}

pub struct Footprint {
    pub index:usize,
    pub outer:Rect,
    pub solids:Vec<Rect>,
    pub faces:Vec<Face>,
    pub entrances:Vec<Rect>,
}
impl Footprint {
    pub fn all(buildings:&[SolvedBuilding])->Vec<Self>{
        buildings.iter().enumerate().filter(|(_,b)|b.structure.is_none()).map(|(bi,b)| {
            let world=|x,z|Vec2::from_array(local_to_world_xf(&b.xform,x,z));
            let bd=b.bounds;
            let outer=Rect::new(world(bd.cx,bd.cz),b.xform.angle,vec2(bd.w,bd.d)*0.5);
            let solids=if (bd.w*bd.d-b.cells.len() as f32*CELL_SIZE*CELL_SIZE).abs()<0.01 {
                vec![outer]
            } else {
                b.cells.iter().map(|c|Rect::new(world((c.gx as f32+0.5)*CELL_SIZE,(c.gz as f32+0.5)*CELL_SIZE),b.xform.angle,Vec2::splat(CELL_SIZE*0.5))).collect()
            };
            let mut faces=Vec::new();
            let mut entrances=Vec::new();
            for e in &b.edges {
                let c=world(e.wx,e.wz);
                let n=outer.side*e.dir.dx as f32+outer.front*e.dir.dz as f32;
                let h=n.perp() * (CELL_SIZE*0.5);
                let shutter=e.module=="roller_shutter";
                let opening=e.has_door || shutter || e.has_stairs;
                let blocked=if shutter {1.6} else if opening {(0.5*e.door_width+0.32).max(1.0)} else {0.};
                faces.push(Face{line:Line::new(c-h,c+h), normal:n,opening:blocked,party:e.is_party});
                if opening {
                    let depth=if shutter {4.4} else {2.35};
                    let width=if shutter {1.55} else {(0.5*e.door_width+0.18).max(0.80)};
                    entrances.push(Rect::aligned(c+n*(depth*0.5),n,vec2(width,depth*0.5+0.1)));
                }
            }
            Self{index:bi,outer,solids,faces,entrances}
        }).collect()
    }
    pub fn gap(&self,r:Rect)->f32{
        self.solids.iter().map(|x|x.gap(r)).fold(f32::INFINITY,f32::min)
    }
    pub fn contains(&self,p:Vec2,pad:f32)->bool {
        self.outer.point_gap(p)<=pad && self.solids.iter().any(|r|r.point_gap(p)<=pad)
    }
    pub fn joined(&self,l:Line)->bool {
        let d=l.dir();
        self.faces.iter().any(|f|f.fits(l.a,d) || f.fits(l.b,-d))
            && self.solids.iter().all(|s| !s.overlaps(l.rect(0.001),-SEAM))
    }
}

/// Conservative envelopes include post caps, plinths and hedge foliage.
pub fn wall_half(kind:&str)->f32 {
    let spec=wall_spec(kind);
    match kind {
        "brick_arch_entry"=>0.31,
        "iron_gate"=>0.26,
        "garden_gate"=>0.14,
        "checkpoint"=>0.18,
        "yard_gate"=>0.28,
        "tall_hedgerow"=>0.73,
        "privet_hedge"=>0.38,
        "brick_pier_railings"=>0.26,
        "retaining_wall"=>0.33,
        _=>spec.thickness*0.5+if spec.posts {0.1} else {0.04},
    }
}
pub fn wall_rect(w:&AutoWall)->Rect {
    let mut line=Line::wall(w);
    let spec=wall_spec(&w.wall_type);
    let apron = if spec.is_gate {wall_half(&w.wall_type)} else if spec.posts {spec.thickness*0.5 + 0.10} else {0.04};
    let extra=line.dir()*apron;
    line.a-=extra; line.b+=extra;
    line.rect(wall_half(&w.wall_type))
}

// Gate posts, leaves and latch hardware in the same local frame as the mesh.
// All consumers (including the game export) need to agree on the actual opening.
pub const SWING:f32=1.53;
pub const GARDEN_HINGE:f32=0.29;
pub const IRON_HINGE:f32=0.355;
pub const SLIDER_OFFSET:f32=0.56;
pub fn gate_parts(w:&AutoWall) -> Vec<Rect> {
    let line=Line::wall(w);
    let d=line.dir();
    let h=wall_half(&w.wall_type);
    let len=line.len();
    let mut parts=vec![Rect::aligned(line.a,d,Vec2::splat(h)),Rect::aligned(line.b,d,Vec2::splat(h))];
    match w.wall_type.as_str() {
        "yard_gate"=>{
            let leaf=(len*0.65).clamp(1.2,3.6);
            parts.push(Rect::aligned(line.a-d*(leaf*0.32)-d.perp()*SLIDER_OFFSET,d,vec2(0.12,leaf*0.5)));
        }
        "garden_gate"=>{
            let leaf=((len-0.28)*0.52).clamp(0.65,1.35);
            let v=d*SWING.cos()-d.perp()*SWING.sin();
            let a=line.a+d*GARDEN_HINGE;
            parts.push(Line::new(a,a+v*leaf).rect(0.075));
        }
        "brick_arch_entry"|"iron_gate"=>{
            let arch=w.wall_type=="brick_arch_entry";
            let leaf=(len*0.5-IRON_HINGE).max(if arch {0.45} else {0.4});
            for sign in [-1.,1.]{
                let v=d*(sign*SWING.cos())+d.perp()*SWING.sin();
                let a=line.mid()-sign*d*(len*0.5-IRON_HINGE);
                parts.push(Line::new(a,a+v*leaf).rect(0.035));
            }
        }
        _=>{}
    }
    parts
}
/// The largest straight passage between both sets of hardware, including the
/// projection of the swung leaves on the threshold. Used as a keep-out for props.
pub fn gate_opening(w:&AutoWall)->Rect{
    let l=Line::wall(w);
    let d=l.dir();
    let (mut lo,mut hi)=(0f32,l.len());
    for r in gate_parts(w){
        let x=(r.c-l.a).dot(d);
        if x<l.len()*0.5 {lo=lo.max(x+r.radius(d))} else {hi=hi.min(x-r.radius(d))}
    }
    Rect::aligned(l.a+d*(lo+hi)*0.5,d,vec2(1.4,(hi-lo).max(0.)*0.5))
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn distances_include_corners_and_crossings(){
        let a=Rect::new(Vec2::ZERO,0.,Vec2::ONE);
        let b=Rect::new(vec2(5.,6.),0.,Vec2::ONE);
        assert!((a.gap(b)-5.).abs()<0.001);
        let cross=Line::new(vec2(-5.,-3.),vec2(5.,3.)).rect(0.2);
        assert!(a.gap(cross)<0.);
        let diagonal=Rect::new(Vec2::ZERO,0.64,vec2(2.,0.4));
        let p=vec2(0.1,0.38);
        assert!(diagonal.to_local(diagonal.to_world(p)).distance(p)<0.0001);
    }
}

pub fn door_height(b:&SolvedBuilding,e:&crate::wfc_solver::ExtEdge)->f32{
    let h=b.style.story_height;
    if e.module=="roller_shutter" {2.62}
    else if b.spec.industrial {(h-0.55).min(2.65)}
    else if b.spec.is_church {(h-0.55).min(2.58)}
    else if b.spec.is_residential {(h-0.45).min(2.14)}
    else {(h-0.45).min(2.28)}
}

pub fn open_leaf(p:&crate::wfc_solver::PartitionEdge)->Rect{
    let n=vec2(p.dir.dx as f32,p.dir.dz as f32);
    let c=vec2(p.wx,p.wz);
    let pivot=c+n.perp()*(p.door_width*0.5-0.05)+n*0.09;
    let length=(p.door_width*0.72).clamp(0.75,1.02);
    let v=-n.perp()*1.42f32.cos()-n*1.42f32.sin();
    Rect::aligned(pivot+v*length*0.5,v,vec2(0.03,length*0.5))
}

pub struct WallSpan {
    pub a:[f32;2],pub b:[f32;2],
    pub base:f32,pub ya:f32,pub yb:f32,pub last:bool,
}
/// Long wall panels step up hills. Gates are rigid and never split.
pub fn wall_spans(a:[f32;2],b:[f32;2],gate:bool,t:&crate::terrain::TerrainField)->impl Iterator<Item=WallSpan>+'_{
    let line=Line::new(Vec2::from_array(a),Vec2::from_array(b));
    let n=if gate || line.len()<=3.1 {1} else{(line.len()/2.65).ceil() as usize};
    (0..n).map(move |i|{
        let a=line.a.lerp(line.b,i as f32/n as f32);
        let b=line.a.lerp(line.b,(i+1) as f32/n as f32);
        let (ya,yb)=(t.height(a.x,a.y),t.height(b.x,b.y));
        WallSpan{a:a.to_array(),b:b.to_array(),ya,yb,base:(ya+yb)*0.5,last:i+1==n}
    })
}

pub fn partition_height(b:&SolvedBuilding)->f32 {
    if b.spec.industrial {
        2.45
    } else if b.spec.is_residential {
        2.10
    } else {
        2.18
    }
}
