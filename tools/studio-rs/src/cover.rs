//! Independent ray expectations for tests/world-cover.cpp. These originate in
//! the Studio plan and mesh datums, never in the exported collision boxes.
use crate::catalogue::{wall_spec,CELL_SIZE};
use crate::footprint::{gate_opening,gate_parts,wall_spans,Line,SHELL};
use crate::wfc_solver::{local_to_world_xf,SolvedScene};
use glam::{vec2,Vec2};
use crate::rooms::windows::{bay,Bay,Treatment};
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
        let mut panel=|c:Vec2,n:Vec2,opening:f32,kind:&str,glass:Option<Bay>| {
            let center=world(c);
            let front=(world(c+n)-center).normalize_or_zero();
            let gap=if let Some(p)=glass {
                // Glass transmits both sight and projectiles. Test the sill,
                // the clear span, both jambs and the lintel on every storey.
                let deck=base+p.level as f32*b.style.story_height;
                ray("sill",true,center,front*0.36,deck,p.sill);
                // Cross the whole facade with 10 cm clear of each face.
                // A car or barricade just beyond it is legitimate cover.
                ray("pane",false,center,front*(SHELL*0.5+0.10),deck+p.sill,p.height);
                ray("lintel",true,center,front*0.36,deck+p.sill+p.height-0.26,0.6);
                p.width
            } else {
                if opening>0.{ray("threshold",false,center,front*0.48,base,2.);}
                else{ray(kind,true,center,front*0.48,base,2.);}
                opening
            };
            let deck=base+glass.map_or(0.,|p|p.level as f32*b.style.story_height);
            for sign in [-1.,1.]{
                let tangent=front.perp()*sign;
                // Probe the jamb, a diagonal just inside the far end and the
                // seam where this panel meets the next one.
                let jamb=if gap>0. {gap*0.5+0.05}else{CELL_SIZE*0.25};
                ray(kind,true,center+tangent*jamb,front*0.36,deck,2.);
                ray(kind,true,center+tangent*(CELL_SIZE*0.5-0.02),front*0.54+tangent*0.26,deck,2.);
            }
        };
        for (edge,e) in b.edges.iter().enumerate(){
            let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
            let opening=if e.module=="roller_shutter"{CELL_SIZE-0.72}else if e.has_door{e.door_width}else{0.};
            let center=vec2(e.wx,e.wz)-n*(SHELL*0.5);
            let window=bay(b,edge,0);
            let kind=if e.is_party{"party"}else if window.is_some_and(|p|p.treatment==Treatment::Boards){"boards"}else{"facade"};
            panel(center,n,opening,kind,window.filter(|p|p.treatment==Treatment::Glass));
            for p in b.windows.iter().filter(|p|p.edge==edge && p.level>0 && p.treatment==Treatment::Glass){
                panel(center,n,0.,"facade",Some(*p));
            }
        }
        for p in &b.partitions{
            panel(vec2(p.wx,p.wz),vec2(p.dir.dx as f32,p.dir.dz as f32),
                if p.has_door{p.door_width}else{0.},"partition",None);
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

/// Physical sightlines in model space, independent of the authored hulls.
/// Test both the visible triangles and the live collision in both directions.
fn street_checks(data: &mut String, id: &str, origin: Vec2, angle: f32, base: f32) {
    let along = vec2(angle.sin(),angle.cos());
    let world = |x,z| origin - along.perp()*x + along*z;
    let mut across = |test:&str, x:f32, z:f32, height:f32, dx:f32, dz:f32| {
        let a:Vec2 = world(x-dx,z-dz);
        let b:Vec2 = world(x+dx,z+dz);
        let h = base+height;
        writeln!(data,"{test}-{id} {} {h} {} {} {h} {}",a.x,a.y,b.x,b.y).unwrap();
    };
    match id {
        "phone-booth" => {
            across("sheet",0.,0.23,0.68,0.72,0.);
            across("gap",0.,0.23,1.46,0.72,0.);
            across("gap",0.,0.36,1.55,0.,0.44);
        }
        "saloon" => {
            across("cover",0.,0.32,0.69,1.12,0.);
            across("sheet",0.,0.32,1.12,1.12,0.);
            across("gap",0.,1.69,1.12,1.12,0.);
        }
        "saloon-86" => {
            // A crouched shot can clear the bonnet or skim the wing.
            // Check both against the rendered car at its actual street angle.
            across("gap",0.,-1.52,1.15,1.12,0.);
            across("gap",0.99,-1.53,1.15,0.,0.65);
            across("cover",0.,-1.52,0.84,1.12,0.);
            across("sheet",0.,-0.31,1.25,1.12,0.);
            across("cover",0.,0.026,1.25,1.12,0.);
            across("sheet",0.,0.38,1.25,1.12,0.);
            across("sheet",0.,0.,1.25,0.,1.43);
            across("cover",0.,0.12,1.55,1.12,0.);
        }
        "line-van" => {
            across("sheet",0.,-1.27,1.61,1.13,0.);
            across("cover",0.,0.43,1.61,1.13,0.);
            across("gap",0.,-2.13,1.89,1.13,0.);
            across("gap",0.,0.,2.46,1.13,0.);
        }
        "flatbed" => {
            across("sheet",0.,-2.57,2.18,1.32,0.);
            across("cover",0.,-2.57,1.43,1.32,0.);
            across("cover",0.,0.31,1.42,1.32,0.);
            across("gap",0.,0.31,1.79,1.32,0.);
        }
        "van" => {
            across("sheet",0.,1.17,1.62,1.21,0.);
            across("cover",0.,-1.17,1.62,1.21,0.);
        }
        "truck" | "garbage-truck" => {
            let bin=id=="garbage-truck";
            across("sheet",0.,if bin {2.6}else{1.65},1.76,1.32,0.);
            across("cover",0.,-0.32,1.36,1.32,0.);
            across(if bin {"cover"}else{"gap"},0.,-2.16,2.08,1.32,0.);
        }
        "motorbike" => {
            across("cover",0.,-0.05,0.46,0.54,0.);
            across("gap",0.,-0.38,1.15,0.54,0.);
        }
        "watchtower" => {
            across("walk",0.,0.,0.,1.88,0.);
            across("gap",0.,0.,1.62,1.88,0.);
            across("cover",0.,0.,3.94,1.72,0.);
            across("gap",0.,0.,4.66,1.72,0.);
        }
        "shelter" => {
            // Two straight lines through the 1.066 m clear aisle, flanking
            // the centre. Walk them with the same radius as a live player.
            for z in [0.24,0.38] {
                across("walk",0.,z,0.,2.43,0.);
            }
            across("gap",0.,0.31,1.62,2.43,0.);
            across("sheet",0.16,-0.81,1.62,0.,0.31);
        }
        "route-bus" => {
            across("cover",0.,2.26,1.04,1.38,0.);
            across("gap",0.,2.26,1.62,1.38,0.);
            across("sheet",0.,1.22,1.62,1.38,0.);
        }
        "market-cart" => {
            across("cover",0.,0.,1.04,0.,0.92);
            across("gap",0.,0.,1.62,0.,0.92);
        }
        "pickup" | "crew-pickup" | "service-pickup" => {
            across("cover",0.,1.26,0.59,1.13,0.);
            across(if id=="pickup" {"sheet"} else {"cover"},0.,1.26,1.04,1.13,0.);
            across(if id=="service-pickup" {"cover"}else{"gap"},0.,1.26,1.62,1.13,0.);
            across("sheet",0.,-0.38,1.53,1.13,0.);
        }
        "front-impact" | "burnt-shell" => {
            across("cover",0.,0.55,0.54,1.12,0.);
            across("gap",0.,0.55,1.04,1.12,0.);
        }
        "wreck-stack" => across("cover",0.,0.,1.62,2.18,0.),
        "freight-through" | "freight-stack" => {
            for x in [-0.48,0.,0.48] {
                across("walk",x,0.,0.,0.,3.69);
                across("gap",x,0.,1.62,0.,3.69);
            }
            if id=="freight-through" {
                across("sheet",1.15,-0.34,1.62,0.26,0.);
            } else {
                across("cover",-2.45,0.,1.62,1.48,0.);
            }
        }
        "drum-screen" => {
            across("sheet",0.,0.24,0.81,0.,0.39);
            across("cover",0.96,0.,0.61,0.,0.71);
        }
        "pinned-sleepers" => across("cover",0.16,0.,0.53,0.,0.49),
        "carton-load" | "trestle" | "tin-drum" | "dustbin" =>
            across("sheet",0.11,0.,0.53,0.,0.73),
        "machine-crate" | "filled-drum" | "bulk-bin" =>
            across("cover",0.11,0.,0.61,0.,0.77),
        "iron-beams" | "precast-beams" => {
            across("cover",0.22,0.,0.77,0.,0.9);
            across("gap",0.22,0.,1.62,0.,0.9);
        }
        "windthrow" => {
            across("cover",-0.65,0.,0.62,0.,0.72);
            across("gap",-0.65,0.,1.62,0.,0.72);
        }
        "hardtop" => {
            across("cover",0.,-0.35,1.08,1.07,0.);
            across("sheet",0.,-0.35,1.5,1.07,0.);
            across("sheet",0.,1.07,1.51,1.07,0.);
            across("cover",0.,0.33,1.53,1.07,0.);
        }
        "shore-power" => {
            across("cover",0.,0.,1.13,0.,0.7);
            across("gap",0.,0.,1.59,0.,0.7);
        }
        "line-truck" | "dock-truck" | "courier" => {
            across("cover",0.,-0.9,0.93,0.84,0.);
            across("sheet",0.,-0.9,1.5,0.84,0.);
            across(if id=="dock-truck" {"gap"} else {"cover"},0.,0.82,1.52,0.85,0.);
        }
        "sandbag-row" | "sandbag-corner" | "sandbag-high" | "gabion" => {
            across("cover",0.15,0.,0.54,0.,0.55);
            across(if id=="sandbag-row" {"gap"} else {"cover"},0.15,0.,1.04,0.,0.55);
            across("gap",0.15,0.,1.62,0.,0.55);
        }
        _ => {}
    }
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
    for p in &s.urban.auto_props {
        if p.scale==1. && matches!(p.source,"street"|"prop") {
            street_checks(&mut data,p.asset_id,vec2(p.x,p.z),p.angle,
                crate::dressing::prop_y(p,&s.road_network,&s.terrain));
        }
    }
    for p in &scene.props {
        if p.scale==1. && matches!(p.source.as_str(),"street"|"prop") && p.ground_fixture() {
            street_checks(&mut data,&p.asset_id,vec2(p.x,p.z),p.angle,
                p.datum(&s.terrain,&s.road_network));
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
