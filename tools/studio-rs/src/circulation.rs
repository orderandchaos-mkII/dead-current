//! Ground floor circulation. Rasterise in building space so a rotated terrace
//! has exactly the same door clearance as a north-facing one. The audit tests
//! the finished obstacles, independently of the furniture proposal heuristics.
use crate::catalogue::CELL_SIZE;
use crate::footprint::{Rect, FLOOR, PLAYER_WIDTH, SHELL, MIN_GAP};
use crate::model::Scene;
use crate::wfc_solver::{world_to_local_xf, SolvedBuilding};
use glam::{vec2,Vec2};

const SAMPLES: usize = 20;
const STEP:f32 = CELL_SIZE / SAMPLES as f32;
const RADIUS:f32 = PLAYER_WIDTH*0.5;
const WALL: u8=0;
const FREE: u8=1;
const REACHED: u8=2;

/// Reserve working space in front of machinery, storage and shop fixtures.
/// Work faces may share the same aisle. A desk can have its own tucked
/// chair, but facing the backs of a bank of shelves is never useful.
pub fn working_space(id:&str,r:Rect)->Option<Rect> {
    if !matches!(id,"workbench"|"lathe"|"parts-rack"|"drill-press"|"compressor"|
        "rolling-cabinet"|"locker-bank"|"warehouse-rack"|"display-wall"|"dispatch-bench"|
        crate::exchange::DESK|crate::exchange::BAY|
        "shop-shelves"|"shelves"|"chest-freezer"|"cupboard"|"desk") { return None }
    let half=MIN_GAP*0.5+0.015;
    Some(Rect::aligned(r.c+r.front*(r.half.y+half),r.front,vec2(r.half.x,half)))
}

/// Keep a raider's whole footprint clear at both ends of a work face.
/// Movement tests the axis-aligned player square, even in a rotated shop.
pub fn clear_work(id:&str,r:Rect,yaw:f32)->Option<Rect> {
    let space=working_space(id,r)?;
    let width=(space.half.x-0.21).clamp(0.10,0.72);
    let half=PLAYER_WIDTH*0.5*(yaw.cos().abs()+yaw.sin().abs())+0.075;
    Some(Rect::aligned(space.c,space.front,vec2(space.half.x.max(width+half),space.half.y)))
}

pub const CHAIR_OFFSET:f32=0.96;

pub fn paired_seat(desk:Rect,id:&str,seat:Rect)->bool {
    matches!(id,"chair"|"canteen-chair"|"office-chair") &&
        seat.front.dot(desk.front) < -0.99 &&
        seat.c.distance(desk.c+desk.front*CHAIR_OFFSET)<0.01
}

/// A paired workstation is occupied on purpose. Standing inspections are
/// for unseated counters and free work surfaces, in the world frame.
pub fn seated(b:&SolvedBuilding,p:&crate::wfc_solver::InteriorProp)->bool {
    if p.asset_id!="desk"{return false}
    let rect=|q:&crate::wfc_solver::InteriorProp|crate::assets::size(q.source,q.asset_id,q.bounds)
        .rect(vec2(q.wx,q.wz),q.angle,q.scale);
    let desk=rect(p);
    b.interior_props.iter().any(|q|paired_seat(desk,q.asset_id,rect(q)))
}

#[derive(Clone)]
struct Floor {
    origin:Vec2,
    stride:usize,
    mask:Vec<u8>,
    radius:f32,
}

impl Floor {
    fn new(b:&SolvedBuilding) -> Self {
        // A one-sample blocked border keeps flood neighbours in bounds.
        let stride=(b.bounds.w/CELL_SIZE).round() as usize*SAMPLES+2;
        let height=(b.bounds.d/CELL_SIZE).round() as usize*SAMPLES+2;
        let mut grid=Self{origin:vec2(b.bounds.x0,b.bounds.z0)-Vec2::splat(STEP),
            stride,radius:RADIUS,mask:vec![WALL;stride*height]};
        for c in &b.cells {
            let start=grid.index(vec2(c.gx as f32,c.gz as f32)*CELL_SIZE+Vec2::splat(STEP*0.5));
            for i in 0..SAMPLES {
                let row=start+i*stride;
                grid.mask[row..row+SAMPLES].fill(FREE);
            }
        }
        grid
    }
    fn room_for_turns(&mut self,b:&SolvedBuilding) {
        let (s,c)=b.xform.angle.sin_cos();
        self.radius=0.514*(c.abs()+s.abs())+0.026*(s*c).abs();
    }
    fn coords(&self, point:Vec2) -> [usize;2] {
        let p=(point-self.origin)/STEP;
        [(p.x as usize).min(self.stride-1),(p.y as usize).min(self.mask.len()/self.stride-1)]
    }
    fn index(&self,p:Vec2)->usize{
        let [x,z]=self.coords(p);
        z*self.stride+x
    }
    fn block(&mut self,r:Rect) {
        // blocked() expands both extents independently, including corners.
        let pad=vec2(r.radius(Vec2::X),r.radius(Vec2::Y))+Vec2::splat(self.radius);
        let [x0,z0]=self.coords(r.c-pad);
        let [x1,z1]=self.coords(r.c+pad);
        for z in z0..=z1{
            for x in x0..=x1{
                let p=self.origin+vec2(x as f32+0.5,z as f32+0.5)*STEP;
                if (r.to_local(p).abs()-r.half).max_element()<self.radius {self.mask[z*self.stride+x]=WALL}
            }
        }
    }
    fn core(&mut self, b: &SolvedBuilding, level: u32) {
        if let Some(plan) = &b.stair_plan {
            // Shoulders are solved in stair axes, without the additional
            // padding needed for world-axis hull slices on diagonals.
            let old = self.radius;
            // The centre of a landing must remain a valid standing
            // point after snapping to the 150 mm sampling grid.
            self.radius = if level == 0 {
                (old + 0.04).min(plan.landing * 0.5 - STEP * 0.6)
            } else {
                RADIUS + 0.085
            };
            for &r in &plan.holes {
                self.block(r)
            }
            self.radius = old;
            for r in crate::rooms::fittings(b, level) {
                self.block(r)
            }
        } else if let Some(r) = b.stairs {
            self.block(r);
        }
    }
    fn wall(&mut self,center:Vec2,n:Vec2,thick:f32,opening:f32){
        if opening<=0.0 {
            self.block(Rect::aligned(center,n,vec2(CELL_SIZE,thick)*0.5));
        } else {
            let half=(CELL_SIZE-opening)*0.25;
            for sign in [-1.,1.] {
                let c=center+n.perp()*sign*(opening*0.5+half);
                self.block(Rect::aligned(c,n,vec2(half,thick*0.5)));
            }
        }
    }
    fn flood(&mut self,start:usize) {
        let mut stack=vec![start];
        self.mask[start]=REACHED;
        while let Some(idx)=stack.pop(){
            for q in [idx-1,idx+1,idx-self.stride,idx+self.stride]{
                if self.mask[q]==FREE {
                    self.mask[q]=REACHED;
                    stack.push(q);
                }
            }
        }
    }
}

/// Above the public floor the landing is the only guaranteed entry.
/// Test each solid against a copy of the walk grid. Reserve enough space
/// for the conservative hull used by the game on oblique streets.
pub struct Landing {
    grid:Floor,
    start:usize,
    work:Vec<usize>,
    bays:Vec<usize>,
}

impl Landing {
    // Furniture can be rejected as each work group is assembled. This
    // allows the next ranked position to be tried without losing the rest
    // of the group. Include the player's world-aligned shoulders at rotated
    // addresses, plus room to turn at the ends of long counters.
    pub fn ground(b:&SolvedBuilding,fixed:impl Iterator<Item=(f32,f32,f32,f32)>)->Self {
        let mut grid=Floor::new(b);
        grid.room_for_turns(b);
        let mut entry=None;
        for e in &b.edges {
            let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
            let c=vec2(e.wx,e.wz);
            let width=if e.module=="roller_shutter"{CELL_SIZE-0.72}else if e.has_door{e.door_width}else{0.};
            grid.wall(c-n*(SHELL*0.5),n,SHELL,width);
            if width>0. && entry.is_none(){entry=Some(c-n*1.317);}
        }
        for p in &b.partitions{
            let n=vec2(p.dir.dx as f32,p.dir.dz as f32);
            grid.wall(vec2(p.wx,p.wz),n,0.18,if p.has_door{p.door_width}else{0.});
            if p.has_door{grid.block(crate::footprint::open_leaf(p));}
        }
        grid.core(b,0);
        if let Some(r)=b.workstation{grid.block(r);}
        // Stair and plant movement envelopes are deliberately larger than
        // their solids, so the caller passes only the fixed furniture here.
        for (x,z,w,d) in fixed {grid.block(Rect::new(vec2(x,z),0.,vec2(w,d)));}
        let bays=b.cells.iter().filter(|c|!inside_core(b,(c.gx,c.gz))).map(|c|
            grid.index(vec2(c.gx as f32,c.gz as f32)*CELL_SIZE+Vec2::splat(STEP*0.5))).collect();
        let start=grid.index(entry.unwrap_or(vec2(b.bounds.cx,b.bounds.cz)));
        let mut work=vec![start];
        if let Some(plan)=&b.stair_plan {work.push(grid.index(plan.departure()));}
        Self::connect(grid, work, bays, b.stair_plan.is_some())
    }


    pub fn new(b:&SolvedBuilding,level:u32,well:Rect,plant:&[Rect])->Self {
        let mut grid=Floor::new(b);
        grid.room_for_turns(b);
        for e in &b.edges{
            let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
            grid.wall(vec2(e.wx,e.wz)-n*(SHELL*0.5),n,SHELL,0.);
        }
        let mut bays=Vec::new();
        for c in &b.cells {
            if c.floors<=level {
                grid.block(Rect::new(midpoint((c.gx,c.gz)),0.,Vec2::splat(CELL_SIZE*0.5)));
                continue
            }
            if !inside_core(b,(c.gx,c.gz)){
                bays.push(grid.index(vec2(c.gx as f32,c.gz as f32)*CELL_SIZE+Vec2::splat(STEP*0.5)));
            }
        }
        grid.core(b,level);
        for &r in plant{grid.block(r);}
        let mut work=vec![];
        if let Some(p)=&b.stair_plan {
            work.extend(p.arrivals().map(|a|grid.index(a)));
            if level+1<p.levels {work.push(grid.index(p.departure()));}
        } else {work.push(grid.index(well.c-well.front*CELL_SIZE));}
        Self::connect(grid, work, bays, b.stair_plan.is_some())
    }

    fn usable(mask: &Floor, bay: usize) -> bool {
        let inset = (RADIUS / STEP).ceil() as usize;
        let mut count = 0;
        for i in inset..SAMPLES - inset {
            let row = bay + i * mask.stride;
            count += mask.mask[row + inset..row + SAMPLES - inset]
                .iter()
                .filter(|&&m| m == REACHED)
                .count();
            if count >= 6 {
                return true;
            }
        }
        false
    }
    fn connect(grid: Floor, work: Vec<usize>, mut bays: Vec<usize>, fixed_core: bool) -> Self {
        let start = work[0];
        if fixed_core {
            // Protect every bay usable before adding any loose furniture.
            // The real player walk independently checks all remaining floor,
            // including the edges of partially occupied bays.
            let mut mask = grid.clone();
            if mask.mask[start] == FREE {
                mask.flood(start)
            }
            bays.retain(|&bay| Self::usable(&mask, bay));
        }
        Self {
            grid,
            start,
            work,
            bays,
        }
    }
    pub fn fits(&mut self,r:Rect,work:Option<Vec2>)->bool {
        let mut t=self.grid.clone();
        t.block(r);
        if t.mask[self.start]!=FREE{return false}
        t.flood(self.start);
        let p=work.map(|at|t.index(at));
        if p.is_some_and(|i|t.mask[i]!=REACHED) ||
            self.work.iter().any(|&i|t.mask[i]!=REACHED){return false}
        if !self.bays.iter().all(|&i|Self::usable(&t,i)){return false}
        self.grid.block(r);
        if let Some(i)=p{self.work.push(i);}
        true
    }
}

#[derive(Default)]
pub struct Check {
    pub cells:usize,
    pub thresholds:usize,
    pub blocked:Vec<(&'static str,Vec2)>,
}

pub fn check(scene:&Scene,b:&SolvedBuilding)->Check {
    if b.spec.non_accessible || b.structure.is_some() || b.cells.is_empty(){return Check::default()}
    let mut grid=Floor::new(b);
    let mut portals=vec![];
    for e in &b.edges{
        let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
        let c=vec2(e.wx,e.wz);
        let width=if e.module=="roller_shutter"{CELL_SIZE-0.72}else if e.has_door {e.door_width}else{0.};
        grid.wall(c-n*(SHELL*0.5),n,SHELL,width);
        if width>0.0 {portals.push(("blocked entrance",c-n*0.17))}
    }
    if portals.is_empty(){return Check::default()}
    for p in &b.partitions{
        let n=vec2(p.dir.dx as f32,p.dir.dz as f32);
        let c=vec2(p.wx,p.wz);
        grid.wall(c,n,0.18,if p.has_door{p.door_width}else{0.});
        if p.has_door{
            portals.push(("blocked partition",c));
            grid.block(crate::footprint::open_leaf(p));
        }
    }
    grid.core(b,0);
    if let Some(p)=&b.stair_plan {
        portals.push(("stair approach",p.departure()));
    } else if let Some(r)=b.stairs {
        portals.push(("stair approach",r.c-r.front*(r.half.y+0.66)+r.side*0.56));
    }
    if let Some(r)=b.workstation{
        grid.block(r);
        portals.push(("blocked operator",r.c+r.front*(r.half.y+0.65)));
    }
    for p in &b.interior_props{
        let m=crate::assets::size(p.source,p.asset_id,p.bounds);
        if p.y+(m.center[1]-m.bounds[1]*0.5)*p.scale>FLOOR+0.02 {continue}
        let org=Vec2::from_array(world_to_local_xf(&b.xform,p.wx,p.wz));
        let r=m.rect(org,p.angle-b.xform.angle,p.scale);
        grid.block(r);
        if seated(b,p){continue}
        if let Some(space)=working_space(p.asset_id,r){
            portals.push(("blocked work surface",space.c));
        }
    }
    for p in &scene.props {
        if p.y>1.85 {continue}
        grid.block(crate::footprint::floor_prop(p,b));
    }
    let mut check=Check{cells:b.cells.len(),thresholds:portals.len(),..Default::default()};
    let start=grid.index(portals[0].1);
    if grid.mask[start]==FREE{grid.flood(start)}
    for (name,c) in portals{
        if grid.mask[grid.index(c)]!=REACHED {check.blocked.push((name,c));}
    }
    for c in &b.cells {
        if inside_core(b,(c.gx,c.gz)){check.cells-=1; continue}
        let corner=vec2(c.gx as f32,c.gz as f32)*CELL_SIZE;
        let start=grid.index(corner+Vec2::splat(STEP*0.5));
        // Reaching a sliver at an entrance is insufficient. Require an
        // interior landing at least half a player width inside each bay.
        let inset=(RADIUS/STEP).ceil() as usize;
        let reachable=(inset..SAMPLES-inset).any(|i| {
            let row=start+i*grid.stride;
            grid.mask[row+inset..row+SAMPLES-inset].contains(&REACHED)
        });
        if !reachable {check.blocked.push(("unreachable cell",corner+Vec2::splat(CELL_SIZE*0.5)))}
    }
    check
}

type Cell = (i32,i32);
fn midpoint(cell:Cell)->Vec2{
    vec2(cell.0 as f32+0.5,cell.1 as f32+0.5)*CELL_SIZE
}

fn adjacent(a:Cell,b:Cell)->bool{(a.0-b.0).abs()+(a.1-b.1).abs()==1}
fn linked(b:&SolvedBuilding,a:Cell,c:Cell)->bool{
    let p=(midpoint(a)+midpoint(c))*0.5;
    adjacent(a,c) && !b.partitions.iter().any(|q| !q.has_door && vec2(q.wx,q.wz).distance_squared(p)<0.01)
}

/// A two-flight stair opens onto a full landing in the next bay. It cannot
/// point at a party wall, occupy a portal or cut off the rest of an L-shaped room.
pub fn choose_stairs(b:&SolvedBuilding)->Option<Rect>{
    use std::collections::HashSet;
    if b.spec.non_accessible || b.structure.is_some() || b.style.max_floors<2 || b.cells.len()<4{return None}
    let coords:HashSet<_>=b.cells.iter().map(|c|(c.gx,c.gz)).collect();
    let mut best=None;
    let mut score=i32::MIN;
    for c in &b.cells{
        let key=(c.gx,c.gz);
        if c.floors<2 || b.edges.iter().any(|e| (e.gx,e.gz)==key && (e.has_door || e.module=="roller_shutter")){continue}
        let at=midpoint(key);
        if b.partitions.iter().any(|p|p.has_door && vec2(p.wx,p.wz).distance(at)<1.51){continue}
        let mut options=vec![];
        for dir in crate::wfc_solver::DIRS{
            let entry=(c.gx+dir.dx,c.gz+dir.dz);
            if !b.cells.iter().any(|other|(other.gx,other.gz)==entry && other.floors>=c.floors && other.room_type==c.room_type){continue}
            let axis=-vec2(dir.dx as f32,dir.dz as f32);
            let stair=Rect::aligned(at,axis,vec2(1.09,1.18));
            // Keep the stair well away from doors and reserve both the first
            // tread and the return, including a player on the landing.
            let landing=Rect::aligned(at-axis*1.86,axis,vec2(1.09,0.66));
            if b.partitions.iter().any(|p|landing.point_gap(vec2(p.wx,p.wz))<0.28){continue}
            let corner=b.edges.iter().filter(|e|(e.gx,e.gz)==key).count() as i32;
            let aligned=dir.name==b.street_dir.name;
            let closed_end=!coords.contains(&(c.gx-dir.dx,c.gz-dir.dz));
            // A stair belongs in a shared hall before it eats the entire
            // private sleeping bay or the working end of a kitchen.
            let private=matches!(c.room_type.as_str(),"bedroom"|"suite_west"|"suite_east"|"back_suite"|"kitchen");
            let hall=b.edges.iter().any(|e|e.has_door && (e.gx,e.gz)==entry);
            let value=corner*3+aligned as i32+2*closed_end as i32+4*hall as i32-16*private as i32;
            if value>score {options.push((value,stair,entry))}
        }
        if options.is_empty(){continue}
        let mut pending=vec![options[0].2];
        let mut seen=HashSet::from([key,options[0].2]);
        while let Some(q)=pending.pop(){
            for d in crate::wfc_solver::DIRS{
                let t=(q.0+d.dx,q.1+d.dz);
                if coords.contains(&t) && !seen.contains(&t) && linked(b,q,t) {
                    seen.insert(t);pending.push(t);
                }
            }
        }
        if seen.len()!=coords.len(){continue}
        for (value,stair,_) in options{
            if value>score {score=value;best=Some(stair)}
        }
    }
    best
}

fn inside_core(b: &SolvedBuilding, key: Cell) -> bool {
    if let Some(p) = &b.stair_plan {
        p.in_opening(midpoint(key), 0.01)
    } else {
        stair_cell(b) == Some(key)
    }
}

/// The one-bay carve-out is only used by unbooked Studio buildings.
pub fn stair_cell(b:&SolvedBuilding)->Option<Cell>{
    if b.stair_plan.is_some(){return None}
    b.stairs.map(|r|((r.c.x/CELL_SIZE).floor() as i32,(r.c.y/CELL_SIZE).floor() as i32))
}

/// A sparse tree links real openings, following cells instead of crossing
/// a wall on an imaginary direct line to the centroid of a concave building.
pub fn aisles(b:&SolvedBuilding,full:bool)->Vec<([f32;2],[f32;2])>{
    use std::collections::{HashSet,HashMap,VecDeque};
    let mut segments=vec![];
    let mut targets=vec![];
    let cells:HashSet<_>=b.cells.iter().map(|c|(c.gx,c.gz)).filter(|&key|!inside_core(b,key)).collect();
    for e in &b.edges{
        if e.has_door || e.module=="roller_shutter" {
            let key=(e.gx,e.gz);
            targets.push(key);
            segments.push(([e.wx,e.wz],midpoint(key).to_array()));
        }
    }
    if targets.is_empty(){return segments}
    for p in b.partitions.iter().filter(|p|p.has_door){
        let normal=vec2(p.dir.dx as f32,p.dir.dz as f32);
        let m=vec2(p.wx,p.wz);
        for sign in [-1.,1.]{
            let q=m+normal*sign*(CELL_SIZE*0.5);
            targets.push(((q.x/CELL_SIZE).floor() as i32,(q.y/CELL_SIZE).floor() as i32));
            segments.push((m.to_array(),q.to_array()));
        }
    }
    if let Some(plan) = &b.stair_plan {
        let q = plan.departure();
        let key = (
            (q.x / CELL_SIZE).floor() as i32,
            (q.y / CELL_SIZE).floor() as i32,
        );
        targets.push(key);
        segments.push((midpoint(key).to_array(),q.to_array()));
    }else if let Some(stair)=b.stairs{
        let q=stair.c-stair.front*CELL_SIZE;
        targets.push(((q.x/CELL_SIZE).floor() as i32,(q.y/CELL_SIZE).floor() as i32));
        segments.push(((stair.c-stair.front*1.2).to_array(),q.to_array()));
    }
    if full {
        targets.extend(b.cells.iter().map(|c|(c.gx,c.gz)).filter(|q|cells.contains(q)));
    }
    let root=targets[0];
    let mut parent=HashMap::from([(root,root)]);
    let mut queue=VecDeque::from([root]);
    while let Some(q)=queue.pop_front(){
        // Prefer a straight run past a door when a choice of shortest paths exists.
        let mut dirs=crate::wfc_solver::DIRS;
        let prev=parent[&q];
        dirs.sort_by_key(|d|-(d.dx*(q.0-prev.0)+d.dz*(q.1-prev.1)));
        for d in dirs{
            let next=(q.0+d.dx,q.1+d.dz);
            if cells.contains(&next) && !parent.contains_key(&next) && linked(b,q,next){
                parent.insert(next,q);
                queue.push_back(next);
            }
        }
    }
    let mut linked_cells=HashSet::from([root]);
    for mut q in targets{
        while linked_cells.insert(q) {
            let Some(&from)=parent.get(&q) else{break};
            segments.push((midpoint(q).to_array(),midpoint(from).to_array()));
            q=from;
        }
    }
    segments
}
