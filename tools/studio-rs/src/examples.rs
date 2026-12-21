//! Editable, seeded district recipes. No special renderer or screenshot-only
//! objects. Each recipe builds a normal Studio Scene, including its roads.
use crate::catalogue::CELL_SIZE;
use crate::model::*;
use crate::trace_vectorizer::{populate_painted_zone,PlotType,ZoneFillConfig};
use crate::wfc_solver::solve_scene;
use std::f32::consts::{FRAC_PI_2, PI};

pub const EXAMPLES:[(&str,&str);3]=[
    ("meridian","Meridian Arcade"),
    ("breakwater","Breakwater Exchange"),
    ("juniper","Juniper Mews"),
];
pub fn make(name:&str)->Scene{
    let mut plan=Plan(Scene{name:name.into(),seed:1986,..Default::default()});
    match name{
        "meridian"=>meridian(&mut plan),
        "breakwater"=>breakwater(&mut plan),
        "juniper"=>juniper(&mut plan),
        _=>{}
    }
    plan.0
}
pub(crate) struct Plan(pub Scene);
impl Plan{
    pub(crate) fn ground(&mut self,kind:&str,width:f32,points:&[[f32;2]]){
        self.0.strokes.push(Stroke{
            uid:format!("{}_surface_{}",self.0.name,self.0.strokes.len()),kind:"poly".into(),
            ground_type:kind.into(),closed:width==0.,width:(width>0.).then_some(width),
            points:Some(points.iter().map(|&[x,z]|Pt2{x,z}).collect()),nodes:None,no_auto_wfc:false,
        });
    }
    pub(crate) fn lot(&mut self,kind:&str,[x,z,x1,z1]:[f32;4]){
        self.ground(kind,0.,&[[x,z],[x1,z],[x1,z1],[x,z1]]);
    }
    pub(crate) fn shop(&mut self,kind:&str,[x,z]:[f32;2],[w,d,h]:[i32;3],rot:f32,name:&str,tone:&str){
        let index=self.0.transforms.len();
        let id=format!("{}_{}_{}",self.0.name,kind,index);
        let start=200+index as i32*16;
        for u in 0..w{ for v in 0..d{
            self.0.cells.insert(key_of(start+u,v),CellData{
                building_id:id.clone(), btype:kind.into(),floors:Some(h as u32),
                room_override:None,floor_override:None,door_overrides:None,
                paint:None,trim:None,cladding:None,roof:None,
                sign_text:(!name.is_empty()).then(||name.into()),sign_tone:Some(tone.into())
            });
        }}
        self.0.transforms.insert(id,BuildingTransform{
            ox:x-(start as f32+w as f32*0.5)*CELL_SIZE,oz:z-d as f32*CELL_SIZE*0.5,angle:rot,oy:0.
        });
    }
    pub(crate) fn wall(&mut self,kind:&str,a:[f32;2],b:[f32;2]){
        self.0.walls.push(WallStroke{uid:format!("{}_panel_{}",self.0.name,self.0.walls.len()),
            kind:"poly".into(),wall_type:kind.into(),panel_width:None,nodes:None,
            points:Some(vec![Pt2{x:a[0],z:a[1]},Pt2{x:b[0],z:b[1]}])});
    }
    fn zone(&mut self,plot_type:PlotType,seed:u32,points:&[[f32;2]]) {
        let solved=solve_scene(&self.0);
        let (min_scale,max_scale)=plot_type.default_size_range_scale();
        let cfg=ZoneFillConfig{plot_type,seed,min_scale,max_scale,..Default::default()};
        populate_painted_zone(&mut self.0,&solved,points,&cfg);
    }
    pub(crate) fn tree(&mut self,x:f32,z:f32,id:&str,scale:f32,angle:f32){
        let m=crate::assets::measured("street",id).expect("tree in Studio asset pack");
        self.0.props.push(PlacedProp{uid:format!("{}_grove_{}",self.0.name,self.0.props.len()),source:"street".into(),
            asset_id:id.into(),title:"Courtyard tree".into(),x,y:0.,z,angle,scale,bounds:m.bounds});
    }
}

// A covered passage in a dual-frontage high street. The west side is a
// working service lane, the east side looks onto an enclosed garden.
fn meridian(p:&mut Plan){
    for z in [-23.,23.]{p.ground("road_tarmac",crate::streets::STREET,&[[-57.,z],[56.,z]])}
    for x in [-30.,32.]{p.ground("road_tarmac",crate::streets::STREET,&[[x,-50.],[x,50.]])}
    p.ground("pavement",crate::streets::WALK,&[[-8.,-23.],[-8.,23.]]);
    p.ground("pavement",crate::streets::WALK,&[[15.,-23.],[15.,23.]]);
    p.lot("common_plaza",[-9.8,15.2,16.5,18.7]);
    p.lot("cobble",[-9.8,-18.7,16.5,-15.2]);
    p.lot("grass_garden",[4.8,-13.6,13.,13.6]);
    p.shop("relay_hall",[0.,0.],[3,10,1],0.,"MERIDIAN","mint");
    for (i,(kind,sign,h,tone)) in [
        ("arcade","VECTOR",2,"rose"),("diner","LOOP 24",1,"gold"),("video_store","SPECTRA",3,"mint")].into_iter().enumerate(){
        p.shop(kind,[-17.,(i as f32-1.)*10.65],[3,4,h],-FRAC_PI_2,sign,tone);
    }
    p.shop("studio_apartment",[21.,-9.],[4,3,4],FRAC_PI_2,"PHASE A","blue");
    p.shop("studio_apartment",[21.,9.],[4,3,3],FRAC_PI_2,"PHASE B","rose");
    for (i,(kind,sign,h,tone)) in [
        ("hotel","ORBIT",4,"rose"),("launderette","SPIN",1,"mint"),("bookshop","INDEX",2,"gold"),
        ("grocer","HOURS",2,"mint"),("restaurant","LOTUS",3,"rose")].into_iter().enumerate(){
        p.shop(kind,[(i as f32-2.)*9.,35.],[3,3,h],PI,sign,tone);
    }
    p.shop("relay_09",[-15.,-35.],[5,3,2],0.,"AIR MAIL","gold");
    p.shop("library",[0.,-36.5],[4,4,3],0.,"ARCHIVE","blue");
    p.shop("pharmacy",[15.,-35.],[4,3,1],0.,"APOTHECA","mint");
    p.lot("carpark",[-51.,-15.,-37.,15.]);
    p.shop("warehouse",[43.5,0.],[6,3,2],-FRAC_PI_2,"DEPOT 5","gold");
    for (i,z) in [-10.,-5.,0.,5.,10.].into_iter().enumerate(){
        p.tree(if i%2==0{8.2}else{10.2},z,if i%2==0 {"apple"} else {"ash"},0.58,i as f32*1.8);
    }
    for z in [-13.8,13.8]{p.wall("brick_pier_railings",[4.5,z],[13.,z])}
}

// A distribution street and the backs of the same lots facing the water.
// Warehouses frame paths to the quay. The opposite parade has service yards.
fn breakwater(p:&mut Plan){
    p.ground("road_tarmac",crate::streets::MAIN,&[[-72.,0.],[0.,0.],[42.,0.],[72.,-4.]]);
    for x in [-48.,46.]{p.ground("alley_lane",crate::streets::SERVICE,&[[x,-31.],[x,40.]])}
    p.ground("water_canal",0.,&[[-87.,-66.],[88.,-66.],[88.,-42.],[8.,-40.],[-6.,-36.],[-87.,-36.]]);
    p.ground("dock_apron",0.,&[[-65.,-36.],[-6.,-36.],[8.,-40.],[68.,-41.5],[68.,-25.],[-65.,-25.]]);
    p.ground("pavement",crate::streets::WALK,&[[-4.,0.],[-4.,-30.]]);
    p.shop("bonded_stores",[-33.,-16.],[6,5,1],0.,"FREEPORT","blue");
    p.shop("pump_house",[-15.,-14.],[4,4,2],0.,"ECHO","gold");
    p.shop("ferry_shed",[8.,-13.],[5,3,1],0.,"FERRY","rose");
    p.shop("warehouse",[29.,-16.],[7,5,2],0.,"COLD STORE","mint");
    p.lot("concrete_yard",[1.,-24.5,16.,-18.]);
    for (i,(kind,sign,h,tone)) in [
        ("hotel","TIDE",3,"mint"),("diner","RAY",1,"rose"),("video_store","LATE TAPE",2,"blue"),
        ("launderette","RINSE",2,"mint"),("arcade","PIXEL",2,"rose"),("grocer","MART",1,"gold")].into_iter().enumerate(){
        let run=i as f32*10.7-32.5+if i>=3 {8.8}else{0.};
        p.shop(kind,[run,12.],[3,3,h],PI,sign,tone);
    }
    p.lot("concrete_yard",[-38.,17.,-10.,31.]);
    p.lot("carpark",[3.,17.,37.,35.]);
    p.ground("alley_lane",crate::streets::LANE,&[[-48.,34.],[-4.,34.],[-4.,0.]]);
    p.shop("post_office",[58.,12.],[4,4,3],-FRAC_PI_2,"HARBOUR","mint");
    p.wall("brick_wall",[8.,-17.5],[8.,-24.5]);
    p.wall("mesh_fence",[8.,-24.5],[12.,-24.5]);
    p.wall("yard_gate",[12.,-24.5],[17.,-24.5]);
    p.wall("mesh_fence",[17.,-24.5],[39.,-24.5]);
}

// Two different generated district types share the same through road.
// Saved zone metadata lets the editor repaint either side independently.
fn juniper(p:&mut Plan){
    for z in [-41.,39.]{p.ground("road_tarmac",crate::streets::STREET,&[[-88.,z],[85.,z-3.]])}
    for x in [-69.,12.,66.]{p.ground("road_tarmac",crate::streets::STREET,&[[x,-52.],[x-1.,52.]])}
    p.zone(PlotType::ResidentialTerrace,826,&[[-61.,-34.],[4.,-35.],[3.,30.],[-53.,32.],[-62.,23.]]);
    p.zone(PlotType::Commercial,912,&[[19.,-35.],[58.,-36.],[57.,29.],[19.,30.]]);
}

/// A street-level and aerial portfolio. Uses the same meshes and WGSL as the
/// editor and writes lossless RGB captures plus the editable scene sources.
pub fn review(root:&std::path::Path,out:&std::path::Path,full:bool)->Result<(),String>{
    use crate::{assets::AssetLibrary,renderer_3d::{ShotSpec,render_shots_offscreen}};
    std::fs::create_dir_all(out).map_err(|e|e.to_string())?;
    let assets=AssetLibrary::load_from_bin(&root.join("tools/studio-rs/assets/asset-pack.bin"))?;
    for (key,_) in EXAMPLES{
        let scene=make(key);
        let solved=solve_scene(&scene);
        let verts=crate::mesh_builder::build_scene_mesh(&scene,&solved,&assets);
        let mut shots=Vec::new();
        let mut frame=|name:&str,eye:[f32;3],target:[f32;3],lighting:u32,fov_deg:f32|{
            shots.push(ShotSpec{name:format!("{key}-{name}"),label:name.into(),eye,target,
                fov_deg,show_roofs:true,show_markers:false,cut_y:200.,lighting});
        };
        frame("overview",[30.,72.,64.],[0.,0.,-3.],0,55.);
        let road=|x,z|solved.terrain.road_height(x,z)+1.62;
        match key{
            "meridian"=>{
                let floor=solved.buildings.iter().find(|b|b.spec.id=="relay_hall").unwrap().base_y;
                frame("concourse",[2.75,floor+1.58,4.],[0.,floor+1.45,0.3],2,64.);
                frame("operator",[-1.6,floor+1.74,2.6],[0.4,floor+1.28,0.3],2,59.);
                frame("machines",[1.2,floor+1.47,-9.2],[-3.9,floor+1.22,-6.],2,61.);
                frame("high-street",[-23.,road(-23.,21.),21.],[1.,2.5,32.],2,56.);
                frame("service",[-7.8,road(-7.8,16.),16.],[-7.9,1.46,-8.],1,64.);
                frame("garden",[14.5,road(14.5,12.),12.],[5.5,2.,-3.],2,62.);
            }
            "breakwater"=>{
                frame("night-bus",[-33.,road(-33.,-1.),-1.],[-11.,2.,7.],2,55.);
                frame("quay",[33.,solved.terrain.macro_height(33.,-31.)+1.7,-31.],[1.,solved.terrain.macro_height(1.,-26.)+2.1,-26.],1,62.);
                frame("gate",[-3.8,road(-3.8,-12.),-12.],[-3.8,road(-3.8,-31.),-31.],2,65.);
                frame("docks",[47.,30.,-60.],[0.,1.,-12.],1,56.);
            }
            "juniper"=>{
                frame("shops",[11.,road(11.,12.),12.],[17.,2.5,-10.],1,55.);
                frame("mews",[-20.,road(-20.,34.),34.],[-44.,2.,28.],1,62.);
                frame("birds-eye",[-6.,32.,51.],[-12.,0.,0.],1,55.);
            }
            _=>{}
        }
        let (w,h)=(1440u32,900u32);
        let frames=render_shots_offscreen(&verts,&shots,w,h)?;
        for (shot,frame) in shots.iter().zip(frames){
            crate::app::write_png_rgb(&out.join(format!("{}.png",shot.name)),w,h,&frame).map_err(|e|e.to_string())?;
        }
        let json=serde_json::to_vec_pretty(&scene).map_err(|e|e.to_string())?;
        std::fs::write(out.join(format!("{key}.json")),json).map_err(|e|e.to_string())?;
        println!("{key}  {} triangles  {} views",verts.len()/3,shots.len());
    }
    if full{
        crate::inspect_3d::run_audit_12_zones(root,&out.join("zones"))?;
        crate::inspect_3d::run_audit_features_and_joins(root,&out.join("joins"))?;
    }
    Ok(())
}
