//! Runtime stock is a projection of the placed furniture, in metres. The
//! display never moves to the nearest patch of floor if a reach test fails.
use super::{Scene,SolvedScene,ExportRoom,ExportSite,point_inside_building};
use glam::{Vec2,vec2};
use crate::wfc_solver::{hash_int,InteriorProp,SolvedBuilding};

#[path="merchants.rs"]
mod merchants;
use merchants::trade;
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
// Select supplies for the clear part of a particular fitting. Cases only
// use pads wide enough for the open mesh. A bag can turn out to be a
// Porter, which needs a walkable *ground* approach.
fn contents(id:&str,roll:u32,upper:bool,guarded:bool)->Pool {
    match id {
        "aid-trolley" if upper=>("Medic","First aid / upstairs"),
        "aid-trolley"=>("Medic","First aid kit"),
        "chemist"|"centrifuge"=>("Clinic","Medical supplies"),
        "type-86" if guarded=>("LooseAmmo","Watch cartridges"),
        "type-86"|"copy-room"=>("Signal","Office electronics"),
        "shortwave" if roll%2==0=>("Recorder","Shift recording"),
        "shortwave"|"scope-bench"=>("Signal","Receiver parts"),
        "pigeonholes"=>("Effects","Unclaimed mail"),
        "teller"=>("Cash","Cash drawer"),
        "cash-wrap" if roll%3==0=>("Cash","Petty cash"),
        "cash-wrap"|"coffee"|"snack-bar"|"diner-booth"|"breakfast"|"range"|"galley"|
            "fish-ice"=>("Rations","Provisions"),
        "tools" if guarded=>("AmmoBox","Armourer's tin"),
        "tools" if roll%3==0=>("Tackle","Parts box"),
        "tools"=>("Works","Workshop parts"),
        "cart" if guarded && !upper && roll%2==0=>("WeaponCase","Patrol sidearm case"),
        "cart" if roll%5==0=>("Utility","Tool chest"),
        "cart"=>("Works","Service parts"),
        "dispatch" if guarded=>("Watch","Watch supplies"),
        "dispatch" if !upper && roll%4==0=>("Duffel","Courier duffel"),
        "dispatch" if roll%2==0=>("Service","Service kit"),
        "dispatch"=>("Works","Packing supplies"),
        "valet" if !upper=>("Suitcase","Travel case"),
        "folding" if !upper=>("Field","Laundry bag"),
        "sideboard" if !upper && roll%3==0=>("Field","Field satchel"),
        _=>("Effects","Personal effects"),
    }
}
fn delta(p:&InteriorProp)->Vec2{vec2(p.wx,p.wz)}
fn front(yaw:f32)->Vec2 {vec2(yaw.sin(),yaw.cos())}
fn surface(b:&SolvedBuilding,p:&InteriorProp)->bool {
    if !matches!(p.asset_id,"desk"|"altar"|"rolling-cabinet"|"dispatch-bench") {return false}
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
    ExportSite{ax:at.x,az:at.y,sx:point.x,sz:point.y,sy:y,axis,pool,name:name.into(),level:0,shelf:0,first:0,vertices:0}
}

// The site position is an accessible standing point, which may be off
// to one side. Keep the original case yaw separately from that direction.
fn freight(point:Vec2,y:f32,at:Vec2,yaw:f32)->ExportSite {
    let mut s=make(point,y,at,("Freight","Freight case"));
    s.axis=4+(yaw.rem_euclid(std::f32::consts::TAU)*10000.).round() as i32;
    s
}

fn labels(name:&str)->[&'static str;2]{
    match name{
        "switchyard"=>["Shift recorder","Chapel consignment"],
        "breakwater-docks"=>["Refrigeration kit","Tide gauge kit"],
        "meridian-ward"=>["Exchange log","Night desk kit"],
        "highcross"=>["Signal register","Unclaimed mail"],
        "blackpine"=>["Furnace record","Optical standard"],
        _=>["",""]
    }
}
// Deliveries at specific premises. Keys persist if the street is rebuilt.
// Medical cases follow ambulance bays, ordnance follows the escort route.
fn delivery(district:&str,id:&str)->Option<Pool> {
    Some(match id {
        "switchyard_warehouse_62"=>("Pod","Parcel escort"),
        "switchyard_spindle_works_48"=>("Utility","Lathe spares"),
        "switchyard_warehouse_53"=>("Service","Signal crew"),
        "breakwater-docks_warehouse_37"=>("Service","Compressor spares"),
        "breakwater-docks_workshop_42"=>("Pod","Pier patrol"),
        "tr_b_23" if district=="breakwater-docks"=>("WeaponCrate","Bonded arms"),
        "meridian-ward_warehouse_60"=>("Pod","Press escort"),
        "meridian-ward_workshop_68"=>("Utility","Amplifier parts"),
        "meridian-ward_relay_hall_51"=>("WeaponCrate","Exchange security"),
        "highcross_A14"=>("Tackle","Pool car repairs"),
        "highcross_B08"=>("Service","Ambulance dispatcher"),
        "highcross_B01"=>("Medic","Emergency intake"),
        "highcross_B13"=>("Medic","Sterile stores"),
        "highcross_C03"=>("Pod","Records escort"),
        "highcross_C10"=>("WeaponCrate","Vault security"),
        "highcross_D01"=>("Pod","Registered freight"),
        "highcross_D16"=>("Utility","Transceiver parts"),
        "highcross_E07"=>("Cooler","Auction samples"),
        "highcross_E09"=>("Utility","Compressor spares"),
        "highcross_E10"=>("Service","Band equipment"),
        "highcross_E11"=>("Service","Coach baggage tags"),
        "highcross_F06"=>("AmmoBox","Escort ammunition"),
        "highcross_F01"=>("Service","Boiler maintenance"),
        "blackpine_A02"=>("Tackle","Saw sharpening tools"),
        "blackpine_B03"=>("Utility","Shear maintenance"),
        "blackpine_B05"=>("Medic","Ambulance transfer"),
        "blackpine_C04"=>("Service","Torch heads"),
        "blackpine_G01"=>("Cooler","Packed lunches"),
        "blackpine_G03"=>("Medic","Rescue supplies"),
        "blackpine_H06"=>("AmmoBox","Quartermaster reserve"),
        "blackpine_H07"=>("Service","Command radio parts"),
        "blackpine_A01"=>("Pod","Forestry escort"),
        "blackpine_C01"=>("WeaponCrate","Fitting samples"),
        "blackpine_D03"=>("Utility","Lift hydraulics"),
        "blackpine_D09"=>("Service","Points crew"),
        "blackpine_E01"=>("WeaponCrate","Inspection issue"),
        "blackpine_F01"=>("Pod","Proof rifles"),
        "blackpine_F04"=>("WeaponCrate","Gate arms"),
        "blackpine_H01"=>("Pod","Relief patrol"),
        _=>return None,
    })
}

// The first five IDs are the supply records named in gear.hpp. Keep the
// two dispatch counters first. Find each remaining case in its actual lot
// after fitting the floors. A missing desk must fail the map export.
fn bind_contracts(solved: &SolvedScene, sites: &mut Vec<ExportSite>) {
    let bindings = if solved.highcross {
        [
            ("highcross_A01", 0, "Suitcase", "Union travel case"),
            ("highcross_B01", 1, "Medic", "East treatment trolley"),
            ("highcross_C03", 0, "Suitcase", "Clerk’s travel case"),
        ]
    } else {
        [
            ("blackpine_A01", 1, "Files", "Surveyor’s desk"),
            ("blackpine_H01", 0, "Field", "Courier bag"),
            ("blackpine_C01", 0, "Tackle", "Kerr's fittings"),
        ]
    };
    for (slot, (id, level, pool, label)) in bindings.into_iter().enumerate() {
        let building = solved.buildings.iter().find(|b| b.occupant.is_some_and(|o| o.id == id)).unwrap();
        // Of paired trolleys or bags take the eastern one, with the northern
        // one winning ties. The order of the furnishings is immaterial.
        let (index, _) = sites.iter().enumerate().skip(slot + 2)
            .filter(|(_, s)| s.pool == pool && s.level == level &&
                point_inside_building(building, s.sx, s.sz, 0.) &&
                point_inside_building(building, s.ax, s.az, 0.))
            .max_by(|(_, a), (_, b)| a.sx.total_cmp(&b.sx).then(b.sz.total_cmp(&a.sz)))
            .unwrap_or_else(|| panic!("Missing {pool} on floor {level} of {id} for {label}"));
        let mut site = sites.remove(index);
        site.name = label.into();
        // Insert rather than swapping. This keeps all the ordinary Porter
        // luggage below site 128, including the one displaced by this case.
        sites.insert(slot + 2, site);
    }

    // The later jobs in src/contracts.hpp use ordinary searchable containers.
    // Furniture can change their export order, even in neighbouring shops.
    // Keep published site numbers stable, including those on the upper floors.
    let stops = if solved.highcross {
        [
            (8, "A03", 0, "Suitcase"),
            (31, "B13", 0, "Duffel"),
            (93, "A09", 0, "Medic"),
            (178, "C02", 0, "Freight"),
            (259, "D09", 0, "Utility"),
            (335, "E13", 0, "Cash"),
            (363, "E20", 0, "Recorder"),
            (414, "F13", 0, "Cash"),
            (585, "F05", 1, "Service"),
            (588, "F08", 1, "Recorder"),
        ]
    } else {
        [
            (27, "D09", 0, "Suitcase"),
            (30, "F04", 0, "Suitcase"),
            (43, "G09", 0, "Suitcase"),
            (52, "H07", 0, "Suitcase"),
            (56, "H10", 0, "Suitcase"),
            (114, "B05", 0, "Medic"),
            (287, "F02", 0, "Tackle"),
            (299, "F05", 0, "Cash"),
            (316, "G03", 0, "Medic"),
            (357, "H06", 0, "Freight"),
        ]
    };
    for (slot, address, level, pool) in stops {
        let b = solved
            .buildings
            .iter()
            .find(|b| b.occupant.is_some_and(|o| o.door_code() == address))
            .unwrap();
        let (index, _) = sites
            .iter()
            .enumerate()
            .skip(5)
            .filter(|(_, s)| {
                s.pool == pool
                    && s.level == level
                    && point_inside_building(b, s.sx, s.sz, 0.)
                    && point_inside_building(b, s.ax, s.az, 0.)
            })
            .min_by_key(|(i, _)| i.abs_diff(slot))
            .unwrap_or_else(|| {
                panic!("Missing {pool} on floor {level} of {address} for site {slot}")
            });
        // Do not split the bench gun / rounds pairs or move any Porter
        // luggage beyond the seven-bit boundary.
        assert!(!matches!(sites[slot].pool, "BenchGun" | "Rounds"));
        assert!(!matches!(sites[slot].pool, "Duffel" | "Field" | "Suitcase") || index < 128);
        sites.swap(index, slot);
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

    // A real case is solid. Stop the reach check at the visible shell.
    // Keep the long axis when reversing a case backed against a wall.
    let freight_stand=|centre:Vec2,n:Vec2,y:f32|->Option<Vec2>{
        for normal in [n,-n] {
            if let Some(a)=stand(centre,normal,y,true){return Some(a)}
        }
        for turn in [30.,-30.,60.,-60.,90.,-90.,120.,-120.,150.,-150.] {
            let normal=Vec2::from_angle((turn as f32).to_radians()).rotate(n);
            for d in [1.25,1.49,1.66,1.12,1.84,1.02] {
                let a=centre+normal*d;
                if !clear(a.x,a.y,0.42) || !reachable(a.x,a.y) || (y-floor(a.x,a.y)).abs()>0.44 {continue}
                // Stop outside the diagonal of the case and its rasterised
                // collision envelope. The game tests the last span in 3D.
                if segment(a.to_array(),(centre+normal*0.72).to_array(),0.08){return Some(a)}
            }
        }
        None
    };
    for b in &solved.buildings {
        let job=rooms.iter().take(2).position(|r|raid &&
            (r.x-b.world_bounds.cx).hypot(r.z-b.world_bounds.cz)<0.2);
        let mut group=Vec::new();
        for p in b.interior_props.iter().filter(|p|p.is_loot || crate::footprint::freight(p.asset_id)) {
            let Some(pool)=container(p.asset_id) else{continue};
            let y=b.base_y+p.y;
            let point=delta(p);
            let near=if pool.0=="Freight"{freight_stand(point,front(p.angle),y)}
                else{stand(point,front(p.angle),y,p.y>0.28)};
            if let Some(a)=near{
                group.push(if pool.0=="Freight"{freight(point,y,a,p.angle)}else{make(point,y,a,pool)});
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
        if let Some(tenant)=b.occupant {
            let mut candidates=Vec::new();
            // The duty station and boot room each issue one ammunition tin.
            // Assign it to a full-size counter before ranking loose supplies.
            let mut reserve=match tenant.id {
                "blackpine_G09"=>Some("scope-bench"),
                "blackpine_H01"=>Some("cart"),
                _=>None,
            };
            for (i,p) in b.interior_props.iter().enumerate(){
                let Some(pad)=crate::rooms::counter(p.asset_id) else{continue};
                let n=front(p.angle);
                let point=delta(p)+(n*pad.z-n.perp()*pad.x)*p.scale;
                let y=b.base_y+p.y+pad.y*p.scale;
                let Some(a)=stand(point,n,y,true) else {continue};
                let roll=hash_int((b.seed^i as u32) as i32);
                // A watch armourer keeps a sidearm on the service trolley.
                // Smaller districts can have just one such workshop, so its
                // case cannot depend on a coin flip when the furniture moves.
                let pool=if reserve==Some(p.asset_id) {
                    reserve=None;
                    ("AmmoBox","Issued ammunition")
                } else if guarded && b.spec.id=="workshop" && p.asset_id=="cart" && !has_case {
                    ("WeaponCase","Patrol sidearm case")
                } else { trade(b).counter(p.asset_id,contents(p.asset_id,roll,false,guarded),roll,0) };
                // Interviews and deliveries use real desk space in the two
                // advertised rooms, never a second case on the same pad.
                if let Some(index)=job {
                    if missions[index].is_none() &&
                        matches!(p.asset_id,"type-86"|"copy-room"|"dispatch"|"tools"|"cart"|"shortwave"|"scope-bench"){
                        missions[index]=Some(make(point,y,a,("Service",labels(&scene.name)[index])));
                        continue;
                    }
                }
                let priority=match pool.0 {
                    "Medic"|"Cash"|"Duffel"|"Field"|"Suitcase"|"AmmoBox"|"WeaponCase"=>0,
                    "Rations" if p.asset_id=="range"=>3,
                    _=>1,
                };
                if pool.0=="WeaponCase"{has_case=true}
                candidates.push((priority,roll,make(point,y,a,pool)));
            }
            candidates.sort_by_key(|p|(p.0,p.1));
            // Do not turn every clear surface into a pickup. Leave runs of
            // empty tables and at least a metre between independent finds.
            let limit=(1+b.cells.len()/9).min(4);
            let mut used:Vec<Vec2>=Vec::new();
            // The parcel escort and four dock checkpoints issue sealed
            // rounds from the guarded dispatch desk on each route.
            let mut issue=matches!(tenant.id,
                "switchyard_warehouse_62" | "breakwater-docks_post_office_44" |
                "breakwater-docks_warehouse_47" | "tr_b_14" | "tr_b_23");
            let mut sidearms=0;
            let mut tins=0;
            for (_,_,mut site) in candidates {
                let at=vec2(site.sx,site.sz);
                if used.iter().any(|other|other.distance(at)<1.35){continue}
                if issue && site.pool=="Watch" {
                    site.pool="AmmoBox";
                    site.name="Escort ammunition".to_owned();
                    issue=false;
                }
                if site.pool=="AmmoBox" && tenant.id=="blackpine_F01" {
                    if tins>=2 {
                        site.pool="Works";
                        site.name="Instrument spares".to_owned();
                    }
                    tins+=1;
                }
                // One armourer per workplace. Spare trolleys still hold
                // the tools and loose components needed by the crew.
                if site.pool=="WeaponCase" {
                    if sidearms==1 {
                        site.pool="Works";
                        site.name="Service parts".to_owned();
                    } else if sidearms>1 {
                        site.pool="Utility";
                        site.name="Tool chest".to_owned();
                    }
                    sidearms+=1;
                }
                if matches!(site.pool,"Duffel"|"Field"|"Suitcase"){luggage.push(site)}
                else{regular.push(site)}
                used.push(at);
                if used.len()>=limit{break}
            }
        }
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
                p.asset_id=="rolling-cabinet" && p.scale>=0.86 {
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
            let pool=if issue || watch {pool}
                else {trade(b).counter(p.asset_id,pool,hash_int((b.seed^n_supplies) as i32),0)};
            loose_sites.push(make(point,y,a,pool));
            n_supplies+=1;
        }
    }
    for p in &solved.urban.auto_props {
        if !matches!(p.kind,"yard_loot"|"loot") && !crate::footprint::freight(p.asset_id){continue}
        if let Some(pool)=container(p.asset_id){
            let point=vec2(p.x,p.z);
            let y=floor(p.x,p.z)+p.y;
            let near=if pool.0=="Freight"{freight_stand(point,front(p.angle),y)}
                else{stand(point,front(p.angle),y,p.y>0.28)};
            if let Some(a)=near{
                regular.push(if pool.0=="Freight"{freight(point,y,a,p.angle)}else{make(point,y,a,pool)});
            }
        }
    }
    for p in &scene.props {
        if !crate::footprint::freight(&p.asset_id){continue}
        let point=vec2(p.x,p.z);
        let y=floor(p.x,p.z)+p.y;
        if let Some(a)=freight_stand(point,front(p.angle),y){
            regular.push(freight(point,y,a,p.angle));
        }
    }
    if solved.blackpine {
        // Each tool cart belongs to a specific station. Fail export on a
        // blocked interaction instead of dropping the object from the raid.
        for site in crate::blackpine::supplies().chain(solved.buildings.iter().flat_map(crate::blackpine::cases)) {
            let [x,y,z]=site.point;
            let point=vec2(x,z);
            let at=stand(point,Vec2::from_array(site.facing),y,true)
                .unwrap_or_else(||panic!("No access to {} at {x} {z}",site.name));
            regular.push(make(point,y,at,(site.pool,site.name)));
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
        for (i,&sp) in spawns.iter().take(6).enumerate(){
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
    // Keep dry-floor searches on a known 78 cm worktop. The landing
    // grid already checked the actual standing point on this storey.
    for b in &solved.buildings {
        let mut chosen=std::collections::BTreeMap::new();
        // Both lodging houses keep a marked first-aid kit on the
        // first-floor sideboard. Personal bags use the luggage stand.
        let mut hotel_kit=b.occupant.is_some_and(|o|matches!(o.id,
            "switchyard_hotel_51" | "meridian-ward_hotel_55"));
        for (i,bay) in crate::upper::plan(b).iter().enumerate() {
            let y=b.base_y+bay.floor+crate::upper::TOP;
            if let Some(a)=bay.fixture {
                let Some(pad)=crate::rooms::counter(a.id) else {continue};
                if (pad.y*a.scale-crate::upper::TOP).abs()>0.001{continue}
                let n=front(bay.yaw);
                let point=bay.origin()+(n*pad.z-n.perp()*pad.x)*a.scale;
                let roll=hash_int((b.seed^i as u32)as i32);
                // A route through a new stair can change the order of the
                // fittings. Keep the job on the relevant item of furniture.
                let task=match (b.occupant.map(|o|o.id),bay.level,a.id) {
                    (Some("blackpine_A01"),1,"type-86")=>Some(("Files","Surveyor’s desk")),
                    (Some("highcross_F05"),1,"dispatch")=>Some(("Service","Service kit")),
                    (Some("highcross_F08"),1,"shortwave")=>Some(("Recorder","Shift recording")),
                    _=>None
                };
                let pool=if let Some(pool)=task {pool} else if hotel_kit && bay.level==1 && a.id=="sideboard" {
                    hotel_kit=false;
                    ("Medic","First aid / upstairs")
                } else { trade(b).counter(a.id,contents(a.id,roll,true,false),roll,bay.level) };
                let mut site=make(point,y,bay.stand(),pool);
                site.level=bay.level as u8;
                let priority=if task.is_some(){0}else if pool.0=="Medic"{1}else{2};
                chosen.entry(bay.level).or_insert_with(Vec::new).push((priority,roll,site));
            }else if bay.kind==crate::upper::Kind::Aid {
                let mut aid=make(bay.point,y,bay.stand(),("Medic","First aid / upstairs"));
                aid.level=1;
                sites.push(aid);
            }
        }
        for (_,mut options) in chosen {
            options.sort_by_key(|v|(v.0,v.1));
            let mut last:Option<Vec2>=None;
            let mut aid=false;
            for (_,_,mut site) in options {
                let point=vec2(site.sx,site.sz);
                if last.is_some_and(|p|p.distance(point)<4.){continue}
                // In surgery and the acceptance lab, the second trolley
                // carries consumables rather than a duplicate trauma kit.
                if site.pool=="Medic" {
                    if aid && b.occupant.is_some_and(|o|matches!(o.id,"blackpine_B05"|"blackpine_F01")){
                        site.pool="Clinic";
                        site.name="Treatment supplies".to_owned();
                    }
                    aid=true;
                }
                sites.push(site);
                if b.cells.len()<23 || last.is_some(){break}
                last=Some(point);
            }
        }
    }
    // These are the three actual load faces of warehouse-rack in
    // tools/furnishings.cjs. Bias towards the two easy-to-see decks and
    // keep stock forward of the cross braces. Never move a failed roll
    // into the aisle. Add these last to preserve the existing raid rolls.
    let decks=[(2,0.95),(3,1.67),(1,0.23),(2,0.95),(3,1.67)];
    for b in &solved.buildings {
        // The building seed already incorporates its unique ID. XORing the
        // ID a second time would repeat the same bays on zero-seed plans.
        let seed=b.seed;
        for (i,p) in b.interior_props.iter().filter(|p|p.asset_id=="warehouse-rack").enumerate() {
            let roll=hash_int((seed^i as u32) as i32);
            let n=front(p.angle);
            let side=-n.perp()*if roll&1==0 {1.} else {-1.};
            let tier=(roll>>1) as usize%decks.len();
            for j in 0..=usize::from((roll>>8)%3==0) {
                let pick=hash_int((roll^j as u32) as i32);
                let pool=trade(b).rack(pick);
                let (shelf,height)=decks[(tier+j)%decks.len()];
                // Flat components disappear behind the top shelf lip when
                // the raider's eye is lower than the shelf. Keep them on
                // the centre deck and leave the high spaces for larger stock.
                let (shelf,height)=if shelf==3 && matches!(pool.0,"Signal"|"LooseAmmo"|"Clinic"){(2,0.95)}else{(shelf,height)};
                let dir=if j==0 {side} else {-side};
                let offset=0.32+((pick>>8)%40) as f32*0.01;
                // On a sloping apron the top deck can be above reach.
                // Try the middle deck, then the other side of this bay.
                'shelf: for (slot,h) in [(shelf,height),(2,0.95)] {
                    let y=b.base_y+p.y+h*p.scale;
                    for x in [offset,0.22,0.52,-0.43] {
                        let point=delta(p)+(n*0.16+dir*x)*p.scale;
                        if sites.iter().any(|q|(q.sy-y).abs()<0.30 &&
                            (point-vec2(q.sx,q.sz)).length_squared()<0.33*0.33){continue}
                        if let Some(at)=stand(point,n,y,true) {
                            let mut item=make(point,y,at,pool);
                            item.shelf=slot;
                            sites.push(item);
                            break 'shelf
                        }
                    }
                }
            }
        }
    }
    // Append to keep mission, luggage, prize and weapon/round indices stable.
    if raid {
        for b in &solved.buildings {
            let Some(tenant)=b.occupant else {continue};
            if let Some(pool)=delivery(&scene.name,tenant.id) {
                let world=|e:&crate::wfc_solver::ExtEdge|Vec2::from_array(
                    crate::wfc_solver::local_to_world_xf(&b.xform,e.wx,e.wz));
                let (s,c)=b.xform.angle.sin_cos();
                let doors=b.edges.iter().filter(|e|e.has_door || e.module=="roller_shutter")
                    .map(world).collect::<Vec<_>>();
                let mut bays=Vec::new();
                for e in &b.edges {
                    if e.has_door || e.has_stairs || e.has_railing || e.is_party ||
                        e.touches_building || e.module=="roller_shutter" {continue}
                    let wall=world(e);
                    let (x,z)=(e.dir.dx as f32,e.dir.dz as f32);
                    let n=vec2(x*c+z*s,z*c-x*s);
                    // The runtime lid and its display use the vector from
                    // the pad to this stand, including on an angled facade.
                    let q=wall+n*0.71;
                    let near=doors.iter().map(|&p|p.distance(q)).fold(f32::INFINITY,f32::min);
                    if !(2.75..10.).contains(&near) || road(q.x,q.y,0.88) || water(q.x,q.y) ||
                        spawns.iter().any(|&home|q.distance(Vec2::from_array(home))<41.) ||
                        sites.iter().any(|a|q.distance(vec2(a.sx,a.sz))<2.45){continue}
                    let y=floor(q.x,q.y);
                    // Allow for the widest open case, plus a clear step back
                    // to search it. Never move a failed case into the road.
                    if [-0.67,0.,0.67].iter().any(|dx|{
                        let p=q+n.perp()* *dx;
                        !clear(p.x,p.y,0.37) || (floor(p.x,p.y)-y).abs()>0.059
                    }){continue}
                    if let Some(at)=stand(q,n,y,false) {
                        if road(at.x,at.y,0.18) || water(at.x,at.y){continue}
                        bays.push((near,make(q,y,at,pool)));
                    }
                }
                if let Some((_,item))=bays.into_iter().min_by(|a,b|a.0.total_cmp(&b.0)){
                    sites.push(item);
                }
            }
            // One overlooked work surface per workplace at most. Use the
            // authored free pad beside each instrument and leave a sight
            // line between independent searches. No new floor obstruction.
            let mut spare=Vec::new();
            for (i,p) in b.interior_props.iter().enumerate() {
                let pool=match p.asset_id {
                    "aid-trolley"|"centrifuge"|"chemist"=>("Clinic","Treatment supplies"),
                    "scope-bench"|"shortwave"=>("Signal","Calibration parts"),
                    "dispatch"=>("Watch","Escort supplies"),
                    "cart"|"tools"=>("Works","Repair parts"),
                    "copy-room"|"type-86" if b.cells.len()>=18=>("Signal","Spare electronics"),
                    _=>continue,
                };
                let pool=if b.id=="highcross_C10" && p.asset_id=="dispatch" {
                    ("AmmoBox","Vault escort ammunition")
                }else if b.id=="blackpine_H01" && p.asset_id=="dispatch" {
                    // The barracks ammunition is on the cart by the boots.
                    ("Watch","Patrol supplies")
                }else{trade(b).counter(p.asset_id,pool,hash_int((b.seed^i as u32) as i32),0)};
                let Some(pad)=crate::rooms::counter(p.asset_id) else {continue};
                let n=front(p.angle);
                let q=delta(p)+(n*pad.z-n.perp()*pad.x)*p.scale;
                let y=b.base_y+p.y+pad.y*p.scale;
                if sites.iter().any(|a|(y-a.sy).abs()<1.4 && q.distance(vec2(a.sx,a.sz))<2.1){continue}
                if let Some(at)=stand(q,n,y,true) {
                    // Prefer an open trolley or tools pad to the narrow
                // clearance between a scope screen and its surround.
                let confined=matches!(p.asset_id,"scope-bench"|"shortwave");
                spare.push(((confined,hash_int((b.seed^i as u32) as i32)),make(q,y,at,pool)));
                }
            }
            if let Some((_,item))=spare.into_iter().min_by_key(|v|v.0){sites.push(item)}
        }
    }
    // Supply stops on the outer routes. Face the searchable side away
    // from the vehicle, cage or plant that shelters it.
    let stops: &[(f32,f32,usize,Pool)] = if solved.highcross {
        &[
            (-324.25,-318.,3,("Utility","Depot stores")),
            (-360.,-280.75,2,("Signal","Radio van")),
            (-310.,-255.,3,("Medic","Coach first aid")),
            (-395.5,-268.,0,("Tackle","Recovery tools")),
            (-314.5,-228.,3,("Cooler","Drivers’ lunches")),
            (355.,216.,2,("Service","Weighbridge parts")),
            (373.25,257.,3,("Tackle","Axle tools")),
            (353.,291.,0,("Utility","Ash crew supplies")),
            (322.,318.,1,("Signal","Line test set")),
            (345.,323.,0,("AmmoBox","Escort reserve")),
        ]
    } else if solved.blackpine {
        &[
            (-327.5,40.25,2,("Service","Cable fittings")),
            (-338.,45.75,2,("Utility","Winch supplies")),
            (-378.,63.25,1,("Medic","Haul crew first aid")),
            (-363.25,94.,3,("Tackle","Chain tools")),
            (-324.,83.25,2,("Cooler","Drivers’ lunches")),
            (322.,-332.25,0,("Signal","Crane radio")),
            (382.25,-320.,1,("Tackle","Track spares")),
            (365.,-288.,0,("AmmoBox","Convoy reserve")),
            (338.,-270.,0,("Utility","Tip crew supplies")),
            (315.,-284.,0,("Service","Hydraulics kit")),
        ]
    } else { &[] };
    for &(x,z,side,pool) in stops {
        let p=vec2(x,z);
        let y=floor(x,z);
        let facing=[-Vec2::Y,Vec2::X,Vec2::Y,-Vec2::X][side];
        let approach=stand(p,facing,y,false).unwrap_or_else(||panic!("Blocked {} at {x},{z}",pool.1));
        sites.push(make(p,y,approach,pool));
    }
    if solved.highcross || solved.blackpine {
        bind_contracts(solved,&mut sites);
        assert!(sites.len()<=1150,"District stock exceeds the network budget");
        assert!(sites.iter().take(2).enumerate().all(|(i,s)|s.name==labels(&scene.name)[i]),
            "Missing contract fixture in {}",scene.name);
    }
    if sites.len()>1150{
        let last=if sites[1149].pool=="BenchGun"{1149}else{1150};
        sites.truncate(last);
    }
    sites
}
