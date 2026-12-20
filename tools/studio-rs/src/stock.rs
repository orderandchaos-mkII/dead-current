//! Runtime stock is a projection of the placed furniture, in metres. The
//! display never moves to the nearest patch of floor if a reach test fails.
use super::{Scene,SolvedScene,ExportRoom,ExportSite,point_inside_building};
use glam::{Vec2,vec2};
use crate::wfc_solver::{InteriorProp,SolvedBuilding};

type Pool=(&'static str,&'static str);
fn container(asset:&str)->Option<Pool>{
    Some(match asset {
        "WeaponCase"=>("WeaponCase","Sidearm case"),
        "WeaponCrate"=>("WeaponCrate","Ordnance crate"),
        "Utility"|"toolbox"|"tool-chest"=>("Utility","Tool chest"),
        "Freight"|"crate"=>("Freight","Freight case"),
        "Duffel"|"duffel"|"kitbag"=>("Duffel","Courier duffel"),
        "Service"=>("Service","Service kit"),
        "Field"=>("Field","Field satchel"),
        "Vault"|"safe"=>("Vault","Office safe"),
        "Medic"|"medkit"|"first-aid"=>("Medic","First aid kit"),
        "Cooler"|"cooler"=>("Cooler","Cold locker"),
        "Suitcase"|"suitcase"=>("Suitcase","Travel case"),
        "Cash"|"cash-register"|"till"=>("Cash","Cash drawer"),
        "Files"|"filing-cabinet"=>("Files","Filing drawer"),
        "Tackle"|"tackle"=>("Tackle","Parts box"),
        "Recorder"|"cassette-deck"|"reel-tape"=>("Recorder","Tape unit"),
        "Locker"|"locker"=>("Locker","Steel locker"),
        "Reliquary"|"reliquary"=>("Reliquary","Votive case"),
        "Produce"|"carton"=>("Produce","Produce carton"),
        "Drum"|"drum"=>("Drum","Fuel drum"),
        "Pod"=>("Pod","Transit pod"),
        "ammo-tin"|"ammo-box"=>("AmmoBox","Ammunition tin"),
        _=>return None
    })
}

fn loose(b:&SolvedBuilding,p:&InteriorProp)->Pool{
    match (b.spec.id,p.room.as_str()){
        ("pharmacy",_)=>("Clinic","Medical supplies"),
        ("restaurant"|"diner"|"grocer",_)|(_,"kitchen")=>("Rations","Provisions"),
        ("church",_)=>("Votive","Offering"),
        ("warehouse"|"garage"|"workshop"|"lumber_mill"|"gas_station",_)=>("Works","Workshop parts"),
        ("arcade"|"post_office"|"video_store"|"library"|"bookshop",_)=>("Signal","Electronics"),
        _=>("Effects","Personal effects")
    }
}
fn delta(p:&InteriorProp)->Vec2{vec2(p.wx,p.wz)}
fn front(yaw:f32)->Vec2 {vec2(yaw.sin(),yaw.cos())}
fn surface(b:&SolvedBuilding,p:&InteriorProp)->bool {
    if !matches!(p.asset_id,"desk"|"altar"|"crate"|"rolling-cabinet"|"dispatch-bench") {return false}
    // Check the projected upper surface, including terminals and already
    // allocated containers. Desks also have a fixed lamp on the left.
    let n=front(p.angle);
    !b.interior_props.iter().any(|other|{
        if other.y<p.y+p.bounds[1]*p.scale-0.04{return false}
        let q=delta(other)-delta(p);
        q.dot(n).abs()<p.bounds[2]*0.5*p.scale+0.12 &&
            q.dot(n.perp()).abs()<p.bounds[0]*0.5*p.scale+0.12
    })
}

fn make(point:Vec2,y:f32,at:Vec2,(pool,name):Pool)->ExportSite{
    let dir=at-point;
    let axis=((dir.x.atan2(dir.y)/std::f32::consts::FRAC_PI_2).round() as i32).rem_euclid(4);
    ExportSite{ax:at.x,az:at.y,sx:point.x,sz:point.y,sy:y,axis,pool,name:name.into(),first:0,vertices:0}
}

fn labels(name:&str)->[&'static str;2]{
    match name{
        "switchyard"=>["Shift recorder","Chapel consignment"],
        "breakwater-docks"=>["Refrigeration kit","Tide gauge kit"],
        "meridian-ward"=>["Exchange log","Night desk kit"],
        _=>["",""]
    }
}
pub(super) fn sites(
    scene:&Scene,solved:&SolvedScene,rooms:&[ExportRoom],spawns:&[[f32;2]],
    clear:&dyn Fn(f32,f32,f32)->bool, segment:&dyn Fn([f32;2],[f32;2],f32)->bool,
    reachable:&dyn Fn(f32,f32)->bool,floor:&dyn Fn(f32,f32)->f32,
    road:&dyn Fn(f32,f32,f32)->bool,water:&dyn Fn(f32,f32)->bool
)->Vec<ExportSite>{
    let raid=crate::raids::is_raid(&scene.name);
    let mut regular=Vec::new();
    let mut luggage=Vec::new();
    let mut loose_sites=Vec::new();
    let mut missions:[Option<ExportSite>;2]=[None,None];
    // Keep orientation even on oblique shopfronts. The last 49% of the
    // path belongs to the supporting desk or cabinet and is tested in 3D
    // by Game::reachable. Its first half must remain clear at foot level.
    let stand=|centre:Vec2,n:Vec2,y:f32,raised:bool|->Option<Vec2>{
        for d in [1.25,1.03,1.49,0.86,1.68] {
            let a=centre+n*d;
            if !clear(a.x,a.y,0.46) || !reachable(a.x,a.y){continue}
            let height=y-floor(a.x,a.y);
            if !(-0.20..=1.85).contains(&height){continue}
            let near=centre+n*if raised {d*0.49} else {0.09};
            if segment(a.to_array(),near.to_array(),0.11){return Some(a)}
        }
        None
    };

    for b in &solved.buildings {
        let job=rooms.iter().take(2).position(|r|raid &&
            (r.x-b.world_bounds.cx).hypot(r.z-b.world_bounds.cz)<0.2);
        let mut group=Vec::new();
        for p in b.interior_props.iter().filter(|p|p.is_loot) {
            let Some(pool)=container(p.asset_id) else{continue};
            let y=b.base_y+p.y;
            let point=delta(p);
            if let Some(a)=stand(point,front(p.angle),y,p.y>0.28){
                group.push(make(point,y,a,pool));
            }
        }
        if let Some(index)=job{
            // Bind the item to a real fixture in its advertised building.
            if let Some(j)=group.iter().position(|p|matches!(p.pool,"Service"|"Files"|"Recorder"|"Utility")){
                let mut record=group.remove(j);
                record.name=labels(&scene.name)[index].to_owned();
                missions[index]=Some(record);
            }
        }
        for site in group{
            if matches!(site.pool,"Duffel"|"Field"|"Suitcase"){luggage.push(site)}
            else{regular.push(site)}
        }
        let mut n_supplies=0;
        let guarded=scene.markers.iter().any(|m|m.kind=="militia_zone" &&
            (m.x-b.world_bounds.cx).hypot(m.z-b.world_bounds.cz)<19.);
        let mut has_case=false;
        for p in b.interior_props.iter().filter(|p|surface(b,p)){
            let n=front(p.angle);
            let side=-n.perp();
            let y=b.base_y+p.y+p.bounds[1]*p.scale;
            let base=delta(p);
            if p.asset_id=="dispatch-bench"{
                let weapon=base-side*0.18;
                let rounds=base+side*0.68;
                if let (Some(a),Some(c))=(stand(weapon,n,y,true),stand(rounds,n,y,true)){
                    // rollFind draws rounds from the immediately preceding bench.
                    loose_sites.push(make(weapon,y,a,("BenchGun","Inspection bench")));
                    loose_sites.push(make(rounds,y,c,("Rounds","Matching ammunition")));
                }
                continue
            }
            if n_supplies>=if b.cells.len()>22{3}else{2}{continue}
            let point=base+side*if p.asset_id=="desk"{0.28}else{0.};
            let Some(a)=stand(point,n,y,true) else{continue};
            if let Some(index)=job{
                if missions[index].is_none() {
                    missions[index]=Some(make(point,y,a,("Service",labels(&scene.name)[index])));
                    continue;
                }
            }
            // Lockable sidearm cases belong in guard workshops. The
            // tabletop must have a flat, clear 62 x 44 cm footprint.
            if guarded && !has_case && b.spec.industrial &&
                matches!(p.asset_id,"rolling-cabinet"|"crate") && p.scale>=0.86 {
                regular.push(make(point,y,a,("WeaponCase","Patrol sidearm case")));
                has_case=true;
                n_supplies+=1;
                continue
            }
            // Spare cartridges belong to the post-room escort or the
            // vehicle crew. In the shopping ward these are the other way
            // to resupply without fighting through a checkpoint.
            let issue=raid && n_supplies==0 && matches!(b.spec.id,"garage"|"post_office");
            let watch=guarded && n_supplies==1 && matches!(b.spec.id,"hotel"|"warehouse"|"workshop");
            let pool=if issue || watch {("LooseAmmo","Watch cartridges")}
                else if b.spec.industrial && n_supplies==1{("Watch","Watch supplies")}
                else{loose(b,p)};
            loose_sites.push(make(point,y,a,pool));
            n_supplies+=1;
        }
    }
    for p in &solved.urban.auto_props {
        if !matches!(p.kind,"yard_loot"|"loot"){continue}
        if let Some(pool)=container(p.asset_id){
            let point=vec2(p.x,p.z);
            let y=floor(p.x,p.z)+p.y;
            if let Some(a)=stand(point,front(p.angle),y,p.y>0.28){
                regular.push(make(point,y,a,pool));
            }
        }
    }
    let mut sites:Vec<_>=missions.into_iter().flatten().collect();
    // The Porter indexes luggage with a seven-bit site ID.
    sites.extend(luggage.into_iter().take(120));
    sites.extend(regular);
    // Low-frequency support in each insertion court. It is beside the
    // rear panel, out of the way of the two openings, with no gun roll.
    if raid {
        // Issue tins sit against the inside face of the checkpoint wall,
        // clear of the two moving leaves, with a dry, walkable approach.
        for (index,w) in solved.urban.resolved_walls.iter().filter(|w|w.wall_type=="checkpoint").enumerate(){
            let dir=vec2(w.bx-w.ax,w.bz-w.az).normalize();
            let rear=dir.perp();
            'tin: for p in [vec2(w.ax,w.az)-dir*2.8,vec2(w.bx,w.bz)+dir*2.8]{
                for n in [rear,-rear]{
                    let q=p+n*0.48;
                    let y=floor(q.x,q.y);
                    if !clear(q.x,q.y,0.25) || !solved.urban.resolved_walls.iter().any(|v|
                        v.wall_type=="precast_wall" && super::pt_seg_dist(p.x,p.y,v.ax,v.az,v.bx,v.bz)<0.02
                    ){continue}
                    if let Some(a)=stand(q,n,y,false){
                        sites.push(make(q,y,a,("AmmoBox","Checkpoint ammunition")));
                        break 'tin
                    }
                }
            }
            // The road crew keeps a long case or transit pod along the
            // opposite panel. The standing player and full case footprint
            // must both fit behind the barrier, off the vehicle lane.
            let (pool,width)=if index==0 { (("WeaponCrate","Patrol armoury crate"),1.36) }
                else { (("Pod","Escorted transit pod"),0.98) };
            'ordnance: for distance in [3.8,5.6,7.4,9.2] {
                for p in [vec2(w.bx,w.bz)+dir*distance,vec2(w.ax,w.az)-dir*distance]{
                    if !solved.urban.resolved_walls.iter().any(|v|v.wall_type=="precast_wall" &&
                        super::pt_seg_dist(p.x,p.y,v.ax,v.az,v.bx,v.bz)<0.02){continue}
                    for n in [rear,-rear]{
                        let q=p+n*0.65;
                        let y=floor(q.x,q.y);
                        if road(q.x,q.y,0.75) || water(q.x,q.y) ||
                            sites.iter().any(|a|(q.x-a.sx).hypot(q.y-a.sz)<2.45) ||
                            [-0.5,0.,0.5].iter().any(|t|{
                                let c=q+dir*(*t*width);
                                !clear(c.x,c.y,0.34) || (floor(c.x,c.y)-y).abs()>0.091
                            }){continue}
                        if let Some(a)=stand(q,n,y,false){
                            sites.push(make(q,y,a,pool));
                            break 'ordnance
                        }
                    }
                }
            }
        }
        for (i,&sp) in spawns.iter().enumerate(){
            let home=Vec2::from_array(sp);
            let inward=vec2(0.,-sp[1].signum());
            for offset in [2.8,-2.8,1.2,-1.2]{
                let point=home+inward*3.48+vec2(offset,0.);
                let y=floor(point.x,point.y);
                if !clear(point.x,point.y,0.34) || !solved.urban.resolved_walls.iter().any(|w|
                    w.wall_type=="precast_wall" && super::pt_seg_dist(point.x,point.y,w.ax,w.az,w.bx,w.bz)<0.8
                ){continue}
                if let Some(a)=stand(point,-inward,y,false){
                    let pool=if i%3==1{("Tackle","Repair tin")}else{("Utility","Maintenance box")};
                    sites.push(make(point,y,a,pool));break
                }
            }
        }
    }
    // Dead drops sit in verges and back lanes along real walls. Keep the
    // hatch away from traffic, standing water, covered interiors and gates.
    let mut buried:Vec<Vec2>=Vec::new();
    let mut walls=solved.urban.resolved_walls.iter().filter(|w|
        !crate::catalogue::wall_spec(&w.wall_type).is_gate &&
        (w.ax-w.bx).hypot(w.az-w.bz)>5.).collect::<Vec<_>>();
    // Consider boundary walls throughout the map, not just the first block.
    walls.sort_by_key(|w|w.source_uid.as_deref().unwrap_or("").bytes().fold(w.ax.to_bits()^w.bz.to_bits(),|a,b|
        a.wrapping_mul(16777619)^u32::from(b)).wrapping_mul(0x9e3779b9));
    for w in walls {
        let a=vec2(w.ax,w.az);
        let b=vec2(w.bx,w.bz);
        let n=(b-a).normalize().perp();
        for p in [a.lerp(b,0.31)+n*1.06,b.lerp(a,0.31)-n*1.06] {
            if buried.iter().any(|q|p.distance(*q)<35.) ||
                spawns.iter().any(|&s|p.distance(Vec2::from_array(s))<16.) ||
                road(p.x,p.y,2.) || water(p.x,p.y) || !clear(p.x,p.y,0.81) || !reachable(p.x,p.y) ||
                solved.buildings.iter().any(|b|point_inside_building(b,p.x,p.y,1.0)){continue}
            let y=floor(p.x,p.y);
            if [Vec2::X,Vec2::Y,-Vec2::X,-Vec2::Y].iter().any(|v|
                (floor(p.x+v.x*0.62,p.y+v.y*0.62)-y).abs()>0.09){continue}
            buried.push(p);
            sites.push(make(p,y,p,("Search","Dead drop")));
            break;
        }
        if buried.len()==12{break}
    }
    sites.extend(loose_sites);
    if sites.len()>1150{
        let last=if sites[1149].pool=="BenchGun"{1149}else{1150};
        sites.truncate(last);
    }
    sites
}
