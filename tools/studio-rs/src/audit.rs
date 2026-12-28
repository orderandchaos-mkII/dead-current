//! Inspection of the *solved* scene. No renderer, window server or network required.
use crate::assets::{measured,size,AssetLibrary};
use crate::catalogue::{wall_spec,CELL_SIZE};
use crate::footprint::*;
use crate::model::Scene;
use crate::urban_wfc::AutoWall;
use crate::dressing::{organic,prop_box};
use crate::wfc_solver::{solve_scene,SolvedScene,world_to_local_xf};
use glam::{vec2,Vec2};
use serde::Serialize;
use std::collections::BTreeMap;
use std::{fs,path::Path};

#[derive(Debug,Serialize)]
pub struct Issue {
    pub kind:&'static str,
    pub object:String,
    pub position:[f32;2],
    pub metres:f32,
}
#[derive(Default,Debug,Serialize)]
pub struct Report {
    pub name:String,
    pub buildings:usize,
    pub entrances:usize,
    pub joints:usize,
    pub party:usize,
    pub walls:usize,
    pub gates:usize,
    pub road_joins:usize,
    pub inside:usize,
    pub outside:usize,
    pub triangles:usize,
    pub cover_rays:usize,
    pub stairs:usize,
    pub cells:usize,
    pub thresholds:usize,
    pub issues:Vec<Issue>,
}

impl Report {
    fn flag(&mut self,kind:&'static str,object:String,p:Vec2,d:f32){
        self.issues.push(Issue{kind,object,position:p.to_array(),metres:d});
    }
    fn counts(&self)->BTreeMap<&'static str,usize>{
        let mut counts=BTreeMap::new();
        for i in &self.issues{*counts.entry(i.kind).or_default()+=1;}
        counts
    }
}

pub fn inspect(scene:&Scene,s:&SolvedScene)->Report {
    let bodies=Footprint::all(&s.buildings);
    let walls=&s.urban.resolved_walls;
    let mut report=Report{
        name:scene.name.clone(),buildings:bodies.len(),walls:walls.len(),
        entrances:bodies.iter().map(|b|b.entrances.len()).sum(),
        inside:s.buildings.iter().map(|b|b.interior_props.len()).sum(),
        outside:s.urban.auto_props.len()+scene.props.len(),
        road_joins:s.road_network.join_assets.len(),..Default::default()
    };
    for (i,a) in bodies.iter().enumerate() {
        let b=&s.buildings[a.index];
        if !b.spec.non_accessible && !b.edges.iter().any(|e|e.has_door) {
            report.flag("no entrance",b.id.clone(),a.outer.c,0.);
        }
        for other in &bodies[..i] {
            if !a.outer.near(other.outer,PREFERRED_GAP) {continue}
            let gap=other.solids.iter().map(|&r|a.gap(r)).fold(f32::INFINITY,f32::min);
            let shared=a.faces.iter().any(|f|f.party && other.faces.iter().any(|g|g.party &&
                    f.normal.dot(g.normal)< -0.999 && g.line.distance(f.line.mid())<SEAM));
            let wedge=s.party_wedges.iter().any(|w|{
                let [p,q,r,t]=w.quad.map(Vec2::from_array);
                let x=0.5*(p+t);
                let y=0.5*(q+r);
                (a.contains(x,SEAM)&&other.contains(y,SEAM))||(a.contains(y,SEAM)&&other.contains(x,SEAM))
            });
            if gap >= -SEAM && (shared || wedge) {
                report.party+=1;
            } else if gap<MIN_GAP-SEAM {
                let kind=if gap< -SEAM {"building overlap"} else {"building gap"};
                report.flag(kind,format!("{} / {}",b.id,s.buildings[other.index].id), (a.outer.c+other.outer.c)*0.5,gap);
            }
        }
        inspect_interior(&mut report,b);
        let walk=crate::circulation::check(scene,b);
        report.stairs+=b.stairs.is_some() as usize;
        report.cells+=walk.cells;
        report.thresholds+=walk.thresholds;
        for (kind,p) in walk.blocked {
            let world=crate::wfc_solver::local_to_world_xf(&b.xform,p.x,p.y);
            report.flag(kind,format!("{} {}",b.id,b.spec.id),Vec2::from_array(world),0.);
        }
    }
    for (i,w) in walls.iter().enumerate(){
        let line=Line::wall(w);
        let r=wall_rect(w);
        let gate=wall_spec(&w.wall_type).is_gate;
        let label=||format!("{i} {} {}", w.wall_type,w.source_uid.as_deref().unwrap_or(w.kind));
        if line.len()<0.25{report.flag("collapsed wall",label(),line.mid(),line.len());}
        if gate {
            report.gates+=1;
            let throat=gate_opening(w);
            let passage=Rect::aligned(throat.c,throat.front,vec2(1.32,MIN_GAP*0.5));
            if throat.half.y*2.<MIN_GAP {report.flag("gate width",label(),line.mid(),throat.half.y*2.)}
            if walls.iter().enumerate().any(|(j,q)|j!=i && wall_rect(q).overlaps(passage,0.)) {
                report.flag("gate blocked",label(),line.mid(),0.);
            }
            for part in gate_parts(w).iter().skip(2) {
                if walls.iter().enumerate().any(|(j,q)|j!=i && !wall_spec(&q.wall_type).is_gate && wall_rect(q).overlaps(*part,-0.02) &&
                    Line::wall(q).distance(part.c)<part.half.y*0.7) {
                    report.flag("leaf in wall",label(),part.c,0.);
                }
            }
            for p in [line.a,line.b] {
                let d=walls.iter().filter(|w|!wall_spec(&w.wall_type).is_gate)
                    .map(|w|Line::wall(w).distance(p)).fold(f32::INFINITY,f32::min);
                if d>SEAM && !bodies.iter().any(|a|a.contains(p,SEAM)){
                    report.flag("gate seam",label(),p,d.min(999.));
                }
            }
        }
        for body in &bodies {
            if body.entrances.iter().any(|e|e.overlaps(r, -0.01)) {
                report.flag("wall at entrance",format!("{} / {}",label(),s.buildings[body.index].id),line.mid(),0.);
            }
            if !body.outer.near(r,MIN_GAP) {continue}
            if body.joined(line) {
                report.joints+=1;
                continue
            }
            let d=body.gap(r);
            if d<MIN_GAP-0.001 {
                let nearest=if body.gap(Line::new(line.a,line.a).rect(0.0))<body.gap(Line::new(line.b,line.b).rect(0.0)){line.a}else{line.b};
                let k=if body.contains(nearest, SEAM) {"skew join"} else {"wall gap"};
                report.flag(k,format!("{} / {}",label(),s.buildings[body.index].id),nearest,d);
            }
        }
        if !gate {
            if s.urban.door_paths.iter().any(|p|Line::new(vec2(p.ax,p.az),vec2(p.bx,p.bz)).rect(p.width*0.5).overlaps(r,-0.005)){
                report.flag("wall on path",label(),line.mid(),0.);
            }
            for (j,other) in walls[..i].iter().enumerate() {
                if wall_spec(&other.wall_type).is_gate {continue}
                let o=Line::wall(other);
                if !r.near(wall_rect(other),MIN_GAP) {continue}
                if [line.a,line.b].iter().any(|&p|o.distance(p)<=SEAM) || [o.a,o.b].iter().any(|&p|line.distance(p)<=SEAM) {continue}
                let d=r.gap(wall_rect(other));
                if d<MIN_GAP-0.001 {
                    let joined=walls.iter().any(|connector|{
                        let c=Line::wall(connector);
                        ((c.a.distance(line.a).min(c.a.distance(line.b))<SEAM && o.distance(c.b)<SEAM) ||
                         (c.b.distance(line.a).min(c.b.distance(line.b))<SEAM && o.distance(c.a)<SEAM)) &&
                        c.len()<MIN_GAP+0.9 && c.gap(line)<SEAM
                    });
                    if !joined {
                        let k=if line.intersects(o).is_some() {"wall crossing"} else {"wall pair"};
                        report.flag(k,format!("{} / {j} {}",label(),other.wall_type),line.closest(o.mid()),d);
                    }
                }
            }
        }
    }
    inspect_outside(&mut report,scene,s,&bodies,walls);
    report
}

fn inspect_interior(report:&mut Report,b:&crate::wfc_solver::SolvedBuilding) {
    let mut placed=Vec::new();
    for p in &b.interior_props {
        let pos=vec2(p.wx,p.wz);
        let label=||format!("{} {} ({})",b.id,p.asset_id,p.room);
        let org=Vec2::from_array(world_to_local_xf(&b.xform,p.wx,p.wz));
        let size=size(p.source,p.asset_id,p.bounds);
        if measured(p.source,p.asset_id).is_none(){report.flag("missing model",label(),pos,0.)}
        let r=size.rect(org,p.angle-b.xform.angle,p.scale);
        let bottom=p.y+(size.center[1]-size.bounds[1]*0.5)*p.scale;
        let top=bottom+size.bounds[1]*p.scale;
        if placed.iter().any(|&(q,y0,y1):&(Rect,f32,f32)|r.overlaps(q,-0.005)&&bottom<y1-0.01&&top>y0+0.01){
            report.flag("furniture overlap",label(),pos,0.);
        }
        let supported=placed.iter().any(|&(q,_,y1)| (y1-bottom).abs()<0.012 && r.corners().iter().all(|&v|q.point_gap(v)<0.015));
        if (bottom-FLOOR).abs()>0.012 && !supported{
            report.flag("unsupported",label(),pos,bottom-FLOOR);
        }
        if matches!(p.asset_id,"Cash"|"Recorder"|"Medic"|"Utility"|"WeaponCase"|"Tackle"|"Field"|"Reliquary"|"television"|"terminal") && bottom<FLOOR+0.15 {
            report.flag("desktop item on floor",label(),pos,bottom);
        }
        placed.push((r,bottom,top));
        if let Some(p)=&b.stair_plan {
            if p.reserve.iter().any(|w|r.overlaps(*w,0.)) {report.flag("furniture on stairs",label(),pos,0.)}
        }else if let Some((gx,gz))=crate::circulation::stair_cell(b) {
            let c=vec2(gx as f32+0.5,gz as f32+0.5)*CELL_SIZE;
            if r.overlaps(Rect::new(c,0.,Vec2::splat(CELL_SIZE*0.5)),0.) {report.flag("furniture on stairs",label(),pos,0.)}
        }
        for e in &b.edges {
            let n=vec2(e.dir.dx as f32,e.dir.dz as f32);
            let wall=Rect::aligned(vec2(e.wx,e.wz)-n*SHELL*0.5,n,vec2(CELL_SIZE*0.5,SHELL*0.5));
            if r.overlaps(wall,-0.005) {
                report.flag("furniture in shell",label(),pos,r.separation(wall)); break;
            }
        }
        for p in &b.partitions {
            let n=vec2(p.dir.dx as f32,p.dir.dz as f32);
            let wall=Rect::aligned(vec2(p.wx,p.wz),n,vec2(CELL_SIZE*0.5,0.09));
            if r.overlaps(wall,-0.005) {
                report.flag("furniture in partition",label(),pos,r.separation(wall)); break;
            }
        }
    }
}

fn inspect_outside(report:&mut Report,scene:&Scene,s:&SolvedScene,buildings:&[Footprint], walls:&[AutoWall]){
    let mut reserved:Vec<Rect>=Vec::new();
    let keep_out=crate::dressing::exclusion_zones(&s.urban,&s.buildings,scene);
    for p in &scene.props {
        let rect=size(&p.source,&p.asset_id,p.bounds).rect(vec2(p.x,p.z),p.angle,p.scale);
        if measured(&p.source,&p.asset_id).is_none(){report.flag("missing model",p.uid.clone(),rect.c,0.)}
        if p.y<1.0 && buildings.iter().any(|b|b.solids.iter().any(|r|r.overlaps(rect,0.)) || b.entrances.iter().any(|r|r.overlaps(rect,0.))) {
            report.flag("placed prop at building",p.uid.clone(),rect.c,0.);
        }
        if p.asset_id=="rooftop-dish-array" {
            if !crate::dressing::roof_level(s,rect).is_some_and(|y|(y-s.terrain.height(p.x,p.z)-p.y).abs()<0.03){
                report.flag("unsupported dish",p.uid.clone(),rect.c,p.y)
            }
        }
        if p.y<1.0{
            if reserved.iter().chain(&keep_out).any(|q|q.overlaps(rect,-0.01)) ||
                walls.iter().any(|q|wall_rect(q).overlaps(rect,-0.01)){
                report.flag("placed prop conflict",p.uid.clone(),rect.c,0.)
            }
            reserved.push(rect);
        }
    }
    for p in &s.urban.auto_props {
        let r=prop_box(p);
        let label=||format!("{} {}",p.kind,p.asset_id);
        if measured(p.source,p.asset_id).is_none(){report.flag("missing model",label(),r.c,0.);}
        if buildings.iter().any(|b|b.outer.near(r,0.) && b.solids.iter().any(|a|r.overlaps(*a,-0.01))){
            report.flag("prop in building",label(),r.c,0.);
        }
        if buildings.iter().any(|b|b.entrances.iter().any(|e|e.overlaps(r,-0.01))) {
            report.flag("prop at entrance",label(),r.c,0.);
        }
        if walls.iter().any(|w|wall_rect(w).overlaps(r,-0.01)) {
            report.flag("prop at wall",label(),r.c,0.);
        }
        if s.urban.door_paths.iter().any(|p|Line::new(vec2(p.ax,p.az),vec2(p.bx,p.bz)).rect(p.width*0.5).overlaps(r,0.0)) {
            report.flag("prop on path",label(),r.c,0.);
        }
        if keep_out.iter().any(|q|r.overlaps(*q,-0.01)){
            report.flag("blocked fixture or access",label(),r.c,0.);
        }
        if !organic(p.asset_id) {
            if reserved.iter().any(|q|r.overlaps(*q,-0.01)) {
                report.flag("outdoor overlap",label(),r.c,0.);
            }
            reserved.push(r);
            if matches!(p.kind,"open_cover"|"plaza_stall"|"open_understory"){
                let d=walls.iter().map(|w|wall_rect(w).gap(r)).chain(buildings.iter().map(|b|b.gap(r))).fold(f32::INFINITY,f32::min);
                if d>2.5 {report.flag("loose scatter",label(),r.c,d.min(999.));}
            }
        }
    }
}

pub fn run(args:&[String])->Result<(),String>{
    use crate::{osm_importer,trace_vectorizer as gen};
    let root=Path::new(env!("CARGO_MANIFEST_DIR"));
    let output=args.first().filter(|s|!s.starts_with("--")).map(std::path::PathBuf::from).unwrap_or_else(||root.join("../../build/world-audit/latest"));
    let opt=|key:&str|args.iter().position(|s|s==key).and_then(|i|args.get(i+1));
    let rounds=opt("--rounds").map_or(Ok(1),|s|s.parse::<u32>()).map_err(|e|e.to_string())?;
    if rounds==0 {return Err("Need at least one round".into())}
    let flags=|s:&str|args.iter().any(|v|v==s);
    let assets=AssetLibrary::load_from_bin(&root.join("assets/asset-pack.bin"))?;
    fs::create_dir_all(output.join("maps")).map_err(|e|e.to_string())?;
    let mut reports=Vec::new();
    let mut check=|key:&str,scene:Scene,make_mesh:bool|->Result<(),String>{
        let solved=solve_scene(&scene);
        let mut r=inspect(&scene,&solved);
        if flags("--details") && (make_mesh || !r.issues.is_empty()) {
            use serde_json::json;
            let debug=json!({
               "floors":solved.buildings.iter().map(|b|json!({
                  "id":b.id,"type":b.spec.id,"level":b.style.max_floors,"origin":[b.bounds.x0,b.bounds.z0],"street":b.street_dir.name,
                  "doors":b.edges.iter().filter(|e|e.has_door||e.module=="roller_shutter").map(|e|[e.wx,e.wz]).collect::<Vec<_>>(),
                  "cells":b.cells.iter().map(|c|json!([c.gx,c.gz,c.room_type])).collect::<Vec<_>>(),
                  "partitions":b.partitions.iter().map(|p|json!([p.wx,p.wz,p.dir.name,p.has_door])).collect::<Vec<_>>(),
                  "stair":b.stairs.map(|r|[r.c.to_array(),r.front.to_array()]),
                  "items":b.interior_props.iter().map(|p|json!([p.asset_id,world_to_local_xf(&b.xform,p.wx,p.wz),p.angle-b.xform.angle,p.scale,p.bounds,p.room])).collect::<Vec<_>>()
                })).collect::<Vec<_>>(),
               "walls":solved.urban.resolved_walls.iter().map(|w|json!([w.wall_type,w.source_uid,w.ax,w.az,w.bx,w.bz])).collect::<Vec<_>>(),
               "doors":solved.urban.door_paths.iter().map(|p|json!([p.ax,p.az,p.bx,p.bz])).collect::<Vec<_>>(),
               "buildings":Footprint::all(&solved.buildings).iter().map(|f|json!([solved.buildings[f.index].id,f.outer.corners().map(|p|p.to_array()),f.entrances.iter().map(|r|r.c.to_array()).collect::<Vec<_>>()])).collect::<Vec<_>>(),
               "props":solved.urban.auto_props.iter().map(|p|json!([p.kind,p.asset_id,p.x,p.z,p.y,p.angle,p.scale])).collect::<Vec<_>>(),
            });
            fs::write(output.join(format!("{key}.geometry.json")),debug.to_string()).map_err(|e|e.to_string())?;
        }
        r.name=key.into();
        if make_mesh {
            let verts=crate::mesh_builder::build_scene_mesh(&scene,&solved,&assets);
            if flags("--game") {
                let dir=output.join("game");
                fs::create_dir_all(&dir).map_err(|e|e.to_string())?;
                r.cover_rays=crate::game_export::write_probes(&scene,&solved,&verts,&dir.join(key))?;
            }
            r.triangles=verts.len()/3;
            if flags("--bundle") && opt("--map").is_some() {
                let dir=output.join("bundle");
                println!("{}",crate::game_export::export_live_bundle_from_memory(&dir,&scene.name,&scene,&solved,&verts)?);
            }
            if verts.len()%3!=0 || verts.iter().any(|v|!v.pos.iter().chain(&v.norm).chain(&v.col).all(|x|x.is_finite())) {
                return Err(format!("Invalid mesh in {key}"));
            }
            let data=serde_json::to_vec_pretty(&scene).map_err(|e|e.to_string())?;
            fs::write(output.join("maps").join(format!("{key}.json")),data).map_err(|e|e.to_string())?;
        }
        println!("{key:30} {:3} buildings {:4} walls {:3} joins {:3} gates {:4} inside {:4} outside | {:?}",r.buildings,r.walls,r.joints,r.gates,r.inside,r.outside,r.counts());
        reports.push(r);
        Ok(())
    };
    let read=|p:&Path| -> Result<Scene,String>{
        serde_json::from_slice(&fs::read(p).map_err(|e|e.to_string())?).map_err(|e|format!("{}: {e}",p.display()))
    };
    if flags("--raids-only") {
        for (key,_) in crate::raids::ROTATION {
            check(key,crate::raids::make(key),true)?;
        }
    } else if let Some(path)=opt("--map") {
        let mut scene=read(Path::new(path))?;
        if flags("--fit-props"){
            let before=solve_scene(&scene);
            println!("Fitted {} exterior props in the review copy",crate::dressing::fit_placed(&mut scene,&before));
        }
        check("scene",scene,true)?;
    } else {
        if !flags("--zones-only"){
            for (name,_) in crate::examples::EXAMPLES{
                check(name,crate::examples::make(name),true)?;
            }
        }
        if !flags("--examples-only"){
        for i in 0..rounds {
            for (j,&t) in gen::PlotType::ALL.iter().enumerate().skip(1) {
                let seed=(42+j as u32*13).wrapping_add(i.wrapping_mul(131));
                let mut scene=crate::inspect_3d::zone_scene(t,seed);
                if i>0 {scene.seed=seed}
                check(&format!("{}-{seed}",t.to_id()),scene,i==0 || flags("--game"))?;
            }
        }
        if !flags("--zones-only") {
            for name in ["kestrel","demo-town","wherry-quay","tower-ramparts"] {
                check(name,read(&root.join(format!("assets/maps/{name}.json")))?,true)?;
            }
            check("new-kestrel",crate::kestrel_gen::build_kestrel_redesigned(),true)?;
            if flags("--osm"){
                for &(stem,label,lat,lon) in osm_importer::OSM_PRESETS {
                    let osm=osm_importer::load_osm_json_file(&root.join(format!("assets/osm-cache/{stem}.json")),label,Some((lat,lon)))?;
                    let opts=gen::VectorizeOptions{level_w:240.,level_h:195.,building_scale:1.,..Default::default()};
                    let preview=gen::extract_osm_guides_with_roads(&osm,None,&opts);
                    let (scene,_)=gen::materialize_guides_to_scene(&preview,stem,false);
                    check(stem,scene,true)?;
                }
            }
        }
    }
    }
    let mut totals=BTreeMap::new();
    for r in &reports {for (key,n) in r.counts(){*totals.entry(key).or_insert(0usize)+=n;}}
    fs::write(output.join("audit.json"),serde_json::to_vec_pretty(&reports).map_err(|e|e.to_string())?).map_err(|e|e.to_string())?;
    println!("{} maps | {:?}",reports.len(),totals);
    if flags("--strict") && !totals.is_empty(){return Err("See audit.json for coordinates".into())}
    Ok(())
}
