//! Independent ray expectations for tests/world-cover.cpp. These originate in
//! the Studio plan and mesh datums, never in the exported collision boxes.
use crate::catalogue::{wall_spec,CELL_SIZE};
use crate::footprint::{gate_opening,gate_parts,wall_spans,Line,SHELL};
use crate::wfc_solver::{local_to_world_xf,SolvedScene};
use glam::{vec2,Vec2};
use std::fmt::Write;

pub fn probes(s:&SolvedScene)->String{
    let mut data=String::new();
    let mut ray=|kind:&str,solid:bool,at:Vec2,delta:Vec2,base:f32,height:f32|{
        let a=at-delta;
        let b=at+delta;
        for y in [0.42,1.06,1.63]{
            if y>=height-0.025{continue}
            let h=base+y;
            writeln!(&mut data,"{kind} {} {} {} {h} {} {} {h}",solid as u8,a.x,a.y,b.x,b.y).unwrap();
        }
    };
    for b in &s.buildings{
        if b.structure.is_some(){continue}
        let world=|v:Vec2|Vec2::from_array(local_to_world_xf(&b.xform,v.x,v.y));
        let base=b.base_y;
        let mut panel=|c:Vec2,n:Vec2,opening:f32,kind:&str| {
            let center=world(c);
            let front=(world(c+n)-center).normalize_or_zero();
            if opening>0.{
                ray("threshold",false,center,front*0.48,base,2.);
            } else {
                ray(kind,true,center,front*0.48,base,2.);
            }
            for sign in [-1.,1.]{
                let tangent=front.perp()*sign;
                // Probe the jamb, a diagonal just inside the far end and the
                // seam where this panel meets the next one.
                let jamb=if opening>0. {opening*0.5+0.05}else{CELL_SIZE*0.25};
                ray(kind,true,center+tangent*jamb,front*0.36,base,2.);
                ray(kind,true,center+tangent*(CELL_SIZE*0.5-0.02),front*0.54+tangent*0.26,base,2.);
            }
        };
        for e in &b.edges{
            let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
            let opening=if e.module=="roller_shutter"{CELL_SIZE-0.72}else if e.has_door{e.door_width}else{0.};
            panel(vec2(e.wx,e.wz)-n*(SHELL*0.5),n,opening,if e.is_party{"party"}else{"facade"});
        }
        for p in &b.partitions{
            panel(vec2(p.wx,p.wz),vec2(p.dir.dx as f32,p.dir.dz as f32),
                if p.has_door{p.door_width}else{0.},"partition");
        }
    }
    for wall in &s.urban.resolved_walls{
        let l=Line::wall(wall);
        let w=wall_spec(&wall.wall_type);
        for span in wall_spans(l.a.to_array(),l.b.to_array(),w.is_gate,&s.terrain){
            if w.is_gate{
                let r=gate_opening(wall);
                // Either approach can be raised above the average pier
                // base by a paved yard, a bank or an uneven street verge.
                let delta=r.side*0.62;
                let ground=[r.c-delta,r.c,r.c+delta].into_iter().map(|p|
                    s.terrain.surface(&s.road_network,p.x,p.y)).fold(span.base,f32::max);
                ray("open-gate",false,r.c,delta,ground,2.);
                for post in gate_parts(wall).iter().take(2){
                    ray("pier",true,post.c,r.side*0.49,span.base,w.height);
                }
            } else{
                let section=Line::new(Vec2::from_array(span.a),Vec2::from_array(span.b));
                let d=section.dir();
                let n=d.perp();
                for fraction in [0.015,0.5,0.985] {
                    ray(w.id,true,section.a.lerp(section.b,fraction),n*0.45+d*0.21,span.base,w.height);
                }
            }
        }
    }
    // Oblique and head-on shots through actual bridge members, including
    // thin metal crossbars and both ends of sloped parapets. A separate
    // packed-mesh check exercises the open areas above and between rails.
    for q in crate::bridges::members(s,None) {
        use crate::bridges::Part;
        let tag=match q.part{
            Part::Parapet=>"parapet", Part::Pier=>"abutment",
            Part::Rail=>"footrail", Part::Post=>"stanchion", Part::Beam=>continue,
        };
        let axis=q.along();
        for t in [0.035,0.5,0.965] {
            let at=q.a.lerp(q.b,t);
            let delta=axis.perp()*0.47+axis*if t==0.5{0.}else{0.14};
            let (a,b)=(at-delta,at+delta);
            for y in [q.height*0.5,q.height-0.015]{
                let h=q.base(t)+y;
                writeln!(&mut data,"{tag} 1 {} {} {h} {} {} {h}",a.x,a.y,b.x,b.y).unwrap();
            }
        }
    }
    data
}

/// Sampling manifest for the compressed district test. Expectations come
/// from the solved placements, before mesh quantisation or hull slicing.
pub fn checks(scene:&crate::model::Scene,s:&SolvedScene)->String {
    use crate::bridges::Part;
    let mut data=String::new();
    for q in crate::bridges::members(s,None) {
        if q.a.distance(q.b)<0.48 || q.part==Part::Beam {continue}
        let at=q.a.lerp(q.b,0.5);
        // Measure immediately across each face. Probing too far beyond
        // it also tests adjacent lamp posts and the masonry at a landing.
        let delta=q.along().perp()*(0.045+q.width*0.5);
        let (a,b)=(at-delta,at+delta);
        for (kind,y) in [("cover",q.height*0.5),("gap",q.height+0.13)] {
            let h=q.base(0.5)+y;
            writeln!(data,"{kind} {} {h} {} {} {h} {}",a.x,a.y,b.x,b.y).unwrap();
        }
    }
    let mut case=|x:f32,z:f32,yaw:f32|{
        writeln!(data,"case {x} 0 {z} {} 0 {}",yaw.sin(),yaw.cos()).unwrap();
    };
    for p in &s.urban.auto_props {
        if crate::footprint::freight(p.asset_id){case(p.x,p.z,p.angle);}
    }
    for p in &scene.props {
        if crate::footprint::freight(&p.asset_id){case(p.x,p.z,p.angle);}
    }
    for b in &s.buildings {
        for p in &b.interior_props{
            if crate::footprint::freight(p.asset_id){case(p.wx,p.wz,p.angle);}
        }
    }
    for b in &s.buildings {
        for p in &b.interior_props {
            if p.asset_id=="warehouse-rack" {
                writeln!(data,"rack {} {} {} {} {} {}",p.wx,b.base_y+p.y,p.wz,
                         p.angle.sin(),p.scale,p.angle.cos()).unwrap();
            }
            let m=crate::assets::size(p.source,p.asset_id,p.bounds);
            let r=m.rect(vec2(p.wx,p.wz),p.angle,p.scale);
            if crate::circulation::seated(b,p){continue}
            if let Some(space)=crate::circulation::working_space(p.asset_id,r) {
                let d=space.side*(space.half.x-0.21).clamp(0.10,0.72);
                let (a,b)=(space.c-d,space.c+d);
                writeln!(data,"walk-{} {} 0 {} {} 0 {}",p.asset_id,a.x,a.y,b.x,b.y).unwrap();
            }
        }
    }
    data
}
