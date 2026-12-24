//! Place things against the feature that makes sense of them, then reserve
//! their transformed mesh footprints. Empty space is a valid result.
#[path = "dressing/cover.rs"]
mod cover;
use crate::assets::{measured,size};
use crate::catalogue::wall_spec;
use crate::footprint::*;
use crate::model::Scene;
use crate::road_solver::{point_in_poly, RoadNetwork};
use crate::terrain::TerrainField;
use crate::spatial_sdf::SpatialLedger;
use crate::urban_wfc::{AutoProp, UrbanContext};
use crate::wfc_solver::{local_to_world_xf,SolvedBuilding};
use glam::{vec2,Vec2};

pub fn organic(id:&str)->bool {
    matches!(id,"ash"|"wind-pine"|"pollard"|"apple"|"snag"|"thorn"|"rushes")
}
pub fn prop_box(p:&AutoProp)->Rect {
    size(p.source,p.asset_id,p.bounds).rect(vec2(p.x,p.z),p.angle,p.scale)
}

/// One vertical datum for rendering, collision and the editor's move tool.
/// Deck traffic rides on the road crown even when the terrain below is water.
pub fn prop_y(p:&AutoProp, net:&RoadNetwork, terrain:&TerrainField)->f32 {
    let m=size(p.source,p.asset_id,p.bounds);
    let ground=match p.kind {
        "bridge_box"=>terrain.road_height(p.x,p.z)+0.06,
        "street_car"|"bridge_vehicle"|"road_barrier"=>terrain.road_height(p.x,p.z)+0.02,
        _=>terrain.surface(net,p.x,p.z)-if organic(p.asset_id){0.09}else{0.},
    };
    ground-(m.center[1]-m.bounds[1]*0.5)*p.scale+p.y
}

type Item=(&'static str,&'static str);
/// Front is local +Z. Account for an asymmetric pivot before rotating the item.
fn against(wall:Vec2,front:Vec2,offset:f32,item:Item,kind:&'static str)->Option<AutoProp>{
    let (source,asset_id)=item;
    let model=measured(source,asset_id)?;
    let angle=front.x.atan2(front.y);
    let r=model.rect(Vec2::ZERO,angle,1.);
    let pos=wall+front*(offset+r.half.y)-r.c;
    Some(AutoProp{source,asset_id,x:pos.x,z:pos.y,y:0.,scale:1.,angle,bounds:model.bounds,kind})
}
fn edges(pts:&[[f32;2]]) -> Vec<(Line,Vec2)>{
    let mut edges=Vec::new();
    for i in 0..pts.len() {
        let edge=Line::new(Vec2::from_array(pts[i]),Vec2::from_array(pts[(i+1)%pts.len()]));
        if edge.len()<3.5 {continue}
        let n=edge.dir().perp();
        let inward=if point_in_poly((edge.mid()+n*0.2).x,(edge.mid()+n*0.2).y,pts){n}else{-n};
        edges.push((edge,inward));
    }
    edges.sort_by(|a,b|b.0.len().total_cmp(&a.0.len()));
    edges
}

pub fn plaza(props:&mut Vec<AutoProp>,pts:&[[f32;2]],seed:usize){
    // A small waiting area or a newsstand at the edge of the square. The
    // seats face the centre. Lamps mark the ends of a row, never its aisle.
    for (i,(l,n)) in edges(pts).into_iter().take(4).enumerate() {
        if l.len()<9.5 {continue}
        let pair=if (i+seed)%3==0 {
            [("street","news"),("review","curb-newspaper-boxes")]
        }else{
            [("street","park-seat"),("street","trough")]
        };
        let side=if i%2==0 {1.}else{-1.};
        let start=l.mid()+l.dir()*side*(l.len()*0.24);
        for (item,x) in [(pair[0],0.),(pair[1],3.15),(("street","swan-lamp"),-1.95)]{
            if l.len()<18. && x!=0. {continue}
            let p=start+l.dir()*x*side;
            if let Some(q)=against(p,n,0.82,item,"plaza"){
                if prop_box(&q).corners().iter().all(|c|point_in_poly(c.x,c.y,pts)){
                    props.push(q)
                }
            }
        }
    }
}

/// A back yard is fitted only after its fences have been resolved. The raw
/// plot typically contains the entire house plus both paths.
fn back_yard(sites:&mut Sites,out:&mut Vec<AutoProp>,zone:&crate::road_solver::ClosedZone,
    walls:&[crate::urban_wfc::AutoWall],seed:usize) {
    let inside=|p:Vec2|point_in_poly(p.x,p.y,&zone.pts);
    let mut runs=Vec::new();
    for w in walls {
        if !matches!(w.wall_type.as_str(),"timber_fence"|"stone_wall"|"short_wall"|"privet_hedge"|"brick_wall"|"tall_hedgerow"){continue}
        let l=Line::wall(w);
        if l.len()<2.6{continue}
        for normal in [l.dir().perp(),-l.dir().perp()] {
            let inset=wall_half(&w.wall_type)+0.13;
            for at in [0.50,0.28,0.72]{
                let p=l.a.lerp(l.b,at);
                if inside(p+normal*(inset+0.48)) && inside(p+normal*(inset+1.6)) {
                    runs.push((p,normal,inset))
                }
            }
        }
    }
    if runs.is_empty(){return}
    let n=runs.len();
    runs.rotate_left(seed%n);
    let items=[("review","garden-potting-bench"),("street","park-seat"),("review","backyard-barbecue"),("street","trough")];
    let mut count=0;
    for (i,&(p,normal,inset)) in runs.iter().enumerate(){
        for j in 0..items.len(){
            let item=items[(seed+i/4+j)%items.len()];
            let Some(prop)=against(p,normal,inset,item,"garden") else{continue};
            if !prop_box(&prop).corners().iter().all(|&p|inside(p)){continue}
            if sites.place(out,prop){count+=1;break}
        }
        if count>=1{break}
    }
    // Only add a young tree when its complete crown fits. Keep mature ash
    // specimens for the common and the wider gardens.
    if seed%4!=0{
        let Some(m)=measured("street","apple")else{return};
        for scale in [0.65,0.47] {
            for &(p,normal,inset) in runs.iter().rev() {
                let angle=normal.x.atan2(normal.y);
                let footprint=m.rect(Vec2::ZERO,angle,scale);
                let pos=p+normal*(footprint.half.y+inset)-footprint.c;
                let tree=AutoProp{source:"street",asset_id:"apple",x:pos.x,z:pos.y,y:0.,angle,scale,bounds:m.bounds,kind:"garden"};
                if prop_box(&tree).corners().iter().all(|&p|inside(p)) && sites.place(out,tree){return}
            }
        }
    }
}

/// Use a passing pedestrian as the anchor for a line of waiting seats.
/// The fronts are set back from the path edge. Keep both the path and
/// a crossing at the centre of the square clear.
fn promenade(sites:&mut Sites,out:&mut Vec<AutoProp>,pts:&[[f32;2]],seed:usize) {
    let area=(0..pts.len()).map(|i|Vec2::from_array(pts[i]).perp_dot(Vec2::from_array(pts[(i+1)%pts.len()]))).sum::<f32>().abs()*0.5;
    if area<160. {return}
    let inside=|p:Vec2|point_in_poly(p.x,p.y,pts);
    let center=pts.iter().map(|&p|Vec2::from_array(p)).sum::<Vec2>()/(pts.len() as f32);
    let mut seats=0;
    let cap=(area/185.).clamp(2.,16.) as usize;
    for road in &sites.ledger.roads {
        if !road.is_pavement{continue}
        let Some(model)=measured("review","planter-seat")else{continue};
        let pitch=model.bounds[0]+0.65;
        for seg in road.pts.windows(2){
            let l=Line::new(Vec2::from_array(seg[0]),Vec2::from_array(seg[1]));
            if l.len()<7. {continue}
            let t=l.dir();
            let cross=l.closest(center);
            for sign in [-1.,1.] {
                for d in [0.5,1.5,3.5,4.5,6.5] {
                    let p=cross+t*sign*(3.15+pitch*d);
                    if p.distance(l.closest(p))>0.05 || !inside(p){continue}
                    let side=if ((seats/2+seed)%2)==0{1.}else{-1.};
                    for n in [t.perp()*side,t.perp()*-side]{
                        let anchor=p+n*(road.half_w+0.67+model.bounds[2]);
                        let Some(q)=against(anchor,-n,0.,("review","planter-seat"),"promenade") else{continue};
                        if !prop_box(&q).corners().iter().all(|&c|inside(c)){continue}
                        if sites.place(out,q){seats+=1;break}
                    }
                    if seats>=cap{return}
                }
            }
        }
    }
}

pub fn exclusion_zones(ctx:&UrbanContext,buildings:&[SolvedBuilding],scene:&Scene)->Vec<Rect>{
    let mut reserved=Vec::new();
    for m in scene.markers.iter().filter(|m|m.kind=="siding"){
        reserved.push(Rect::new(vec2(m.x,m.z),0.,vec2(18.5,3.6)));
        if m.label==crate::landmarks::freight::TRANSFER {
            reserved.push(Rect::new(vec2(m.x,m.z+4.8),0.,vec2(18.5,4.25)));
        }
    }
    for b in buildings {
        let world=|x,z|Vec2::from_array(local_to_world_xf(&b.xform,x,z));
        if let Some(fc)=&b.forecourt {
            let mut r=Rect::new(world(fc.cx,fc.cz),b.xform.angle+fc.theta,vec2(fc.cw+1.2,fc.cd+3.)*0.5);
            r.c-=r.front*0.75;
            reserved.push(r);
        }
        if let Some(s)=&b.structure {
            for p in &s.pillars {
                reserved.push(Rect::new(world(p.wx,p.wz),b.xform.angle,Vec2::splat(0.29)));
            }
        }
    }
    for p in &ctx.door_paths {
        reserved.push(Line::new(vec2(p.ax,p.az),vec2(p.bx,p.bz)).rect(p.width*0.5));
    }
    for w in &ctx.resolved_walls {
        if wall_spec(&w.wall_type).is_gate {
            reserved.push(gate_opening(w));
            reserved.extend(gate_parts(w));
        }
    }
    for co in &ctx.forecourt_crossovers{
        reserved.push(Rect::new(vec2(co.cx,co.cz),co.angle,vec2(co.width,co.depth)*0.5));
    }
    for r in &ctx.roadblocks {
        reserved.push(Rect::new(vec2(r.cx,r.cz),r.angle,vec2(r.half_w,1.15)));
    }
    for m in &scene.markers {
        if m.kind=="extract" {
            reserved.extend(exit_clearance(m.x,m.z));
        }
        if m.kind=="player_spawn" && matches!(m.label.as_str(),"East"|"West") {
            // Protect the dogleg all the way to the street.
            let flip=if m.label=="East"{1.}else{-1.};
            let p=vec2(m.x,m.z);
            reserved.push(Line::new(p,p+vec2(flip*7.8,-3.2*m.z.signum())).rect(1.16));
        }
        reserved.push(Rect::new(vec2(m.x,m.z),0.,Vec2::splat(PLAYER_WIDTH)));
    }
    for p in &ctx.street_lamps{
        reserved.push(Rect::new(vec2(p.x,p.z),0.,Vec2::splat(0.22)));
    }
    for p in &ctx.telegraph_poles{
        reserved.push(Rect::new(vec2(p.x,p.z),0.,Vec2::splat(0.24)));
    }
    reserved
}

pub fn approach(r:Rect)->Rect{
    Rect::aligned(r.c+r.front*(r.half.y+PLAYER_WIDTH+0.02),r.front,Vec2::splat(PLAYER_WIDTH))
}

struct Sites<'a>{
    bodies:Vec<Footprint>,
    reserved: Vec<Rect>,
    occupied:Vec<Rect>,
    roads:Vec<(Rect,bool)>,
    ledger:&'a SpatialLedger,
}
impl Sites<'_>{
    fn accepts(&self,p:&AutoProp)->bool{
        let r=prop_box(p);
        let nearest=self.bodies.iter().filter(|b|b.outer.near(r,MIN_GAP))
            .map(|b|b.gap(r)).fold(f32::INFINITY,f32::min);
        if nearest<0.065 || self.reserved.iter().any(|&q|q.overlaps(r,0.09)) ||
            self.occupied.iter().any(|&q|q.overlaps(r,0.22)){return false}
        let deck=matches!(p.kind,"bridge_box"|"bridge_vehicle");
        if self.roads.iter().any(|&(road,ped)|{
            ((!deck && !matches!(p.kind,"street_car"|"road_barrier")) || ped) && road.overlaps(r,0.03)
        }){return false}
        if !deck && (self.ledger.in_water_or_quay(r.c.x,r.c.y,0.25) ||
            r.corners().iter().any(|c|self.ledger.in_water_or_quay(c.x,c.y,0.15))){return false}
        if matches!(p.kind,"frontage"|"service"|"plaza"|"garden"|"park_bench"|"promenade") && !organic(p.asset_id){
            // You should be able to sit down or operate the machine without
            // stepping into a fence, parked car, wall or other furniture.
            let access=approach(r);
            if self.bodies.iter().any(|b|b.outer.near(access,0.) && b.gap(access)<0.) ||
                self.reserved.iter().chain(&self.occupied).any(|q|q.overlaps(access,0.)){return false}
        }
        true
    }
    fn place(&mut self,out:&mut Vec<AutoProp>,mut p:AutoProp)->bool {
        if !self.accepts(&p){return false}
        let model=size(p.source,p.asset_id,p.bounds);
        p.bounds=model.bounds;
        let r=prop_box(&p);
        self.occupied.push(r);
        if matches!(p.kind,"frontage"|"service"|"plaza"|"garden"|"park_bench"|"promenade") && !organic(p.asset_id){
            self.occupied.push(approach(r));
        }
        out.push(p);
        true
    }
}

/// District-specific pairs without a random scatter fallback. Place the main
/// item first. A return box, bin or utility cabinet can use the adjacent bay.
fn fixture(b:&SolvedBuilding,street:bool)->Option<Item>{
    let id=b.spec.id;
    if street {
        match id {
            "video_store"=>Some(("review","vhs-drop-box")),
            "arcade"|"launderette"|"diner"=>Some(("review","crt-vending-bank")),
            "bookshop"|"grocer"|"post_office"=>Some(("review","curb-newspaper-boxes")),
            "hotel"|"library"|"pharmacy"=>Some(("street","park-seat")),
            "garage"|"gas_station"=>Some(("street","call-post")),
            _ if b.spec.shopfront=>Some(if b.seed%2==1 {("review","retro-payphone-kiosk")} else {("street","park-seat")}),
            _=>None,
        }
    } else if b.spec.industrial || b.spec.shopfront {
        Some(match b.seed%4{
            0=>("street","condenser"),
            1=>("street","street-fuse"),
            _=>("street","dustcart-bin"),
        })
    } else {None}
}

pub fn finish(ctx:&mut UrbanContext,scene:&Scene,buildings:&[SolvedBuilding],ledger:&SpatialLedger,net:&crate::road_solver::RoadNetwork,terrain:&crate::terrain::TerrainField) {
    let bodies=Footprint::all(buildings);
    let mut reserved=exclusion_zones(ctx,buildings,scene);
    reserved.extend(ctx.resolved_walls.iter().map(wall_rect));
    reserved.extend(bodies.iter().flat_map(|b|b.entrances.iter().copied()));
    let occupied=scene.props.iter().filter(|p|p.y<2.3)
        .map(|p|size(&p.source,&p.asset_id,p.bounds).rect(vec2(p.x,p.z),p.angle,p.scale)).collect();
    let roads=ledger.roads.iter().flat_map(|r|r.pts.windows(2).map(move |w|{
        let l=Line::new(Vec2::from_array(w[0]),Vec2::from_array(w[1]));
        let protected=if r.is_pavement {r.half_w} else {r.half_w+r.sidewalk_w.min(MIN_GAP)};
        (l.rect(protected),r.is_pavement)
    })).collect();
    let mut sites=Sites{bodies,reserved,occupied,roads,ledger};
    let mut out=Vec::new();
    // Priority goes to the purpose of a lot, then frontage, then vegetation.
    let mut proposed=std::mem::take(&mut ctx.auto_props);
    proposed.sort_by_key(|q|organic(q.asset_id));
    let plants=proposed.partition_point(|q|!organic(q.asset_id));
    for p in proposed.drain(..plants){
        if let Some(car)=cover::staff_car(scene,&p) {
            if sites.place(&mut out,car){continue}
        }
        sites.place(&mut out,p);
    }
    for i in 0..sites.bodies.len(){
        let b=&buildings[sites.bodies[i].index];
        let street=sites.bodies[i].outer;
        let normal=street.side*b.street_dir.dx as f32+street.front*b.street_dir.dz as f32;
        for public in [true,false]{
            let Some(item)=fixture(b,public) else {continue};
            let count=sites.bodies[i].faces.len();
            for j in 0..count {
                let face=sites.bodies[i].faces[(j+b.seed as usize)%count];
                if face.opening>0. || face.party || face.normal.dot(normal)*if public {1.}else{-1.}<0.9 {continue}
                let Some(p)=against(face.line.mid(),face.normal,0.22,item,if public {"frontage"}else{"service"}) else {continue};
                // A nearby pinned fixture already tells this part of the story.
                if scene.props.iter().any(|q|q.asset_id==p.asset_id && vec2(q.x,q.z).distance(vec2(p.x,p.z))<10.){break}
                if sites.place(&mut out,p){break}
            }
        }
    }
    for zone in &net.closed_zones {
        if zone.pts.len()<3{continue}
        let seed=zone.uid.bytes().fold(scene.seed,|h,b|h.wrapping_mul(16777619)^b as u32) as usize;
        match zone.gt.lot_kind {
            Some("garden") if zone.uid.starts_with("az_lot_")=>back_yard(&mut sites,&mut out,zone,&ctx.resolved_walls,seed),
            Some("plaza")=>promenade(&mut sites,&mut out,&zone.pts,seed),
            _=>{}
        }
    }
    let mut frontages=cover::fit(&mut sites,&mut out,scene,ctx,buildings,net,terrain);
    for mut p in proposed {
        if p.kind=="open_understory" && !out.iter().any(|q|q.kind=="woodland" && (q.x-p.x).hypot(q.z-p.z)<5.){continue}
        if !sites.place(&mut out,p.clone()) && matches!(p.kind,"garden"|"plaza"|"park_tree"|"lot_tree"){
            // Use a smaller tree in compact private gardens. No shrinking machines.
            p.scale*=0.62;
            sites.place(&mut out,p);
        }
    }
    // Existing gardens and woodland have first claim on the unbuilt land.
    frontages.verges(&mut sites,&mut out,scene);
    ctx.auto_props=out;
}

/// Returns the terrain-relative height of a continuous flat roof under the
/// entire mount. A dish cannot perch on a ridge, parapet or stair opening.
pub fn roof_level(s:&crate::wfc_solver::SolvedScene,r:Rect)->Option<f32>{
    use crate::{catalogue::CELL_SIZE,wfc_solver::world_to_local_xf};
    for b in &s.buildings {
        if b.structure.is_some() || !matches!(b.style.roof.as_str(),"flat"|"canopy"){continue}
        let wide=Rect::aligned(r.c,r.front,r.half+Vec2::splat(0.3));
        let mut level=None;
        if wide.corners().iter().chain([&wide.c]).all(|p|{
            let [x,z]=world_to_local_xf(&b.xform,p.x,p.y);
            let gx=(x/CELL_SIZE).floor() as i32;
            let gz=(z/CELL_SIZE).floor() as i32;
            if let Some(cell)=b.cells.iter().find(|c|c.gx==gx && c.gz==gz){
                *level.get_or_insert(cell.floors)==cell.floors
            }else{false}
        }){
            return Some(b.base_y+level? as f32*b.style.story_height+0.22)
        }
    }
    None
}

/// An explicit authoring operation for old outdoor presets. Running the
/// generator never relocates someone's hand-placed items behind their back.
pub fn fit_placed(scene:&mut Scene,s:&crate::wfc_solver::SolvedScene)->usize{
    let ctx=&s.urban;
    let bodies=Footprint::all(&s.buildings);
    let ledger=SpatialLedger::build(&s.road_network,&s.buildings);
    let mut hard=exclusion_zones(ctx,&s.buildings,scene);
    hard.extend(ctx.resolved_walls.iter().map(wall_rect));
    hard.extend(bodies.iter().flat_map(|b|b.entrances.iter().copied()));
    let roads:Vec<_>=ledger.roads.iter().flat_map(|rd|rd.pts.windows(2).map(move |w|{
        let l=Line::new(Vec2::from_array(w[0]),Vec2::from_array(w[1]));
        l.rect(rd.half_w)
    })).collect();
    let mut changed=0;
    let mut pins=Vec::new();
    for p in &mut scene.props{
        let Some(m)=measured(&p.source,&p.asset_id) else {continue};
        let at=vec2(p.x,p.z);
        let r=m.rect(at,p.angle,p.scale);
        if p.asset_id=="rooftop-dish-array" {
            if let Some((q,y))=bodies.iter()
                .flat_map(|b|[b.outer.c,b.outer.c+b.outer.side*1.5,b.outer.c-b.outer.side*1.5])
                .filter_map(|c|roof_level(s,m.rect(c,p.angle,p.scale)).map(|y|(c,y)))
                .min_by(|(a,_),(b,_)|a.distance(at).total_cmp(&b.distance(at))){
                [p.x,p.z]=q.to_array();
                p.y=y-s.terrain.height(q.x,q.y);
                changed+=1
            }
            continue
        }
        if p.y.abs()>0.02 {continue}
        let legal=|test:Rect|{
            !bodies.iter().any(|b|b.outer.near(test,0.1) && b.gap(test)<0.1)
                && !hard.iter().chain(&roads).chain(&pins).any(|q|q.overlaps(test,0.12))
                && !ledger.in_water_or_quay(test.c.x,test.c.y,0.2)
                && !test.corners().iter().any(|q|ledger.in_water_or_quay(q.x,q.y,0.2))
        };
        // Keep the open face of each stop on its chosen kerb. A lamp or
        // driveway can move it along the route, never turn its back on the
        // bus. Reserve the exit at both ends of the bench aisle as well.
        if matches!(p.asset_id.as_str(),"shelter"|"stop-07") {
            let apron=if p.asset_id=="shelter" {PLAYER_WIDTH}else{0.};
            let mut best=None;
            for road in ledger.roads.iter().filter(|rd| !rd.is_pavement) {
                for win in road.pts.windows(2) {
                    let l=Line::new(win[0].into(),win[1].into());
                    let near=l.closest(at);
                    if near.distance(at)>9. {continue}
                    let toward=if l.dir().perp().dot(r.front)>0. {l.dir().perp()}else{-l.dir().perp()};
                    if toward.dot(r.front)<SQUARE_COS || (near-at).dot(toward)<=0. {continue}
                    let angle=toward.x.atan2(toward.y);
                    let model=m.rect(Vec2::ZERO,angle,p.scale);
                    let setback=road.half_w+road.sidewalk_w+model.half.y+0.24;
                    for n in -20..=20 {
                        let c=near+l.dir()*(n as f32*0.4)-toward*setback;
                        let score=c.distance_squared(at);
                        if best.is_some_and(|(s,_,_,_)|s<=score){continue}
                        let reserved=Rect::aligned(c,toward,model.half+vec2(apron,0.));
                        if legal(reserved){best=Some((score,c-model.c,angle,reserved))}
                    }
                }
            }
            if let Some((_,q,angle,reserved))=best{
                if q.distance(at)>0.001 || (p.angle-angle).abs()>0.001{
                    [p.x,p.z]=q.to_array();
                    p.angle=angle;
                    changed+=1;
                }
                pins.push(reserved);
                continue;
            }
        }
        let facing=matches!(p.source.as_str(),"container"|"review");
        let mut best=if legal(r){Some((if facing{11.}else{0.},at,p.angle))}else{None};
        let mut consider=|target:Vec2,n:Vec2,offset:f32,bias:f32|{
            let yaw=n.x.atan2(n.y);
            let model=m.rect(Vec2::ZERO,yaw,p.scale);
            let centre=target+n*(offset+model.half.y);
            let cost=centre.distance(at)+bias;
            if best.is_some_and(|(score,_,_)|score<=cost){return}
            let test=Rect::aligned(centre,n,model.half);
            if legal(test){best=Some((cost,centre-model.c,yaw))}
        };
        for b in &bodies {
            let owner=&s.buildings[b.index];
            let matches=match p.asset_id.as_str(){
                "diner-neon-signpost"=>matches!(owner.spec.id,"diner"|"restaurant"),
                "vhs-drop-box"=>owner.spec.id=="video_store",
                "graves"=>owner.spec.is_church,
                "garden-potting-bench"|"backyard-barbecue"=>owner.spec.is_residential,
                _=>false,
            };
            for f in &b.faces {
                if f.opening>0. || f.party {continue}
                for d in [0.25,0.75,2.2] {
                    consider(f.line.mid(),f.normal,d,if matches{-12.}else{d});
                }
            }
        }
        for w in &ctx.resolved_walls {
            if wall_spec(&w.wall_type).is_gate{continue}
            let l=Line::wall(w);
            if l.len()<r.half.x*2.+0.3 {continue}
            for n in [l.dir().perp(),-l.dir().perp()]{
                for x in [0.25,0.5,0.75]{
                    consider(l.a.lerp(l.b,x),n,wall_half(&w.wall_type)+0.25,if p.source=="review" {5.}else{1.5});
                }
            }
        }
        // Vehicle bays and bus shelters stay parallel to the carriageway.
        if !facing {
            let vehicle=matches!(p.asset_id.as_str(),"truck"|"saloon"|"van");
            for rd in &ledger.roads {
                if rd.is_pavement{continue}
                for win in rd.pts.windows(2){
                    let l=Line::new(Vec2::from_array(win[0]),Vec2::from_array(win[1]));
                    for normal in [l.dir().perp(),-l.dir().perp()]{
                        let dist=rd.half_w+rd.sidewalk_w+0.42;
                        let q=l.closest(at);
                        if vehicle {
                            consider(q+normal*(dist+r.half.x)-l.dir()*r.half.y,l.dir(),0.,-1.);
                        }else{
                            consider(q+normal*(dist+2.*r.half.y),-normal,0.,0.);
                        }
                    }
                }
            }
        }
        if let Some((_,q,a))=best{
            if at.distance(q)>0.001 || (p.angle-a).abs()>0.001{
                [p.x,p.z]=q.to_array();
                p.angle=a;
                changed+=1;
            }
        }
        pins.push(m.rect(vec2(p.x,p.z),p.angle,p.scale));
    }
    changed
}
