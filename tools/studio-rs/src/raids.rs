//! Original raid plans built around snapshots of Studio's street imports.
//! Street / lot alignments © OpenStreetMap contributors (ODbL 1.0).
//! See assets/raids/README.md. These recipes are also editable Studio presets.
use crate::{examples::Plan, model::{Marker, Scene, Pt2}};
use std::f32::consts::{FRAC_PI_2 as E, PI as S};

pub const ROTATION:[(&str,&str);5]=[
    ("switchyard","Switchyard"),
    ("breakwater-docks","Breakwater"),
    ("meridian-ward","Meridian Ward"),
    ("highcross","Highcross"),
    ("blackpine","Blackpine Works"),
];

pub fn is_raid(name:&str)->bool {ROTATION.iter().any(|r|r.0==name)}

pub fn make(name:&str)->Scene {
    if name=="blackpine" {return crate::blackpine::make()}
    if name=="highcross" {return crate::highcross::make()}
    let (json,build):(&str,fn(&mut Plan))=match name {
        "switchyard"=>(include_str!("../assets/raids/switchyard.json"),switchyard),
        "breakwater-docks"=>(include_str!("../assets/raids/breakwater-docks.json"),breakwater),
        "meridian-ward"=>(include_str!("../assets/raids/meridian-ward.json"),meridian),
        _=>panic!("Unknown raid {name}"),
    };
    let mut p=Plan(serde_json::from_str(json).expect("Invalid raid base plan"));
    build(&mut p);
    crate::streets::tighten(&mut p.0);
    // Retain the explicit trees as editable props, with their final offset
    // measured against the generated furniture, walls and planted borders.
    let preview=crate::wfc_solver::solve_scene(&p.0);
    crate::dressing::fit_placed(&mut p.0,&preview);
    p.0
}

type Point=[f32;2];
impl Plan {
    // A replacement bay in the original fence line. Promote generated
    // panels the same way as the editor so the rest of the lot survives.
    pub(crate) fn yard_fence(&mut self,z:f32,[a,b,c,d]:[f32;4],promote:bool) {
        if promote {self.0.suppressed_auto_walls.push([a,z,d,z]);}
        for (kind,left,right) in [("mesh_fence",a,b),("yard_fence",b,c),("mesh_fence",c,d)] {
            self.wall(kind,[left,z],[right,z]);
            if promote {
                let wall=self.0.walls.last_mut().unwrap();
                // Stable across unrelated insertions in the plan. Loot uses the source ID.
                wall.uid=format!("auto_wall_{left}_{z}");
            }
        }
    }
    pub(crate) fn mark(&mut self,kind:&str,[x,z]:Point,label:&str){
        self.0.markers.push(Marker{
            uid:format!("{}_{}_{}",self.0.name,kind,self.0.markers.len()),
            kind:kind.into(),label:label.into(),x,z,
        });
    }
    pub(crate) fn marks(&mut self,kind:&str,points:&[Point]){
        for &point in points {self.mark(kind,point,"")}
    }
    pub(crate) fn exits(&mut self,points:[(Point,&str);4]){
        for (at,name) in points {self.mark("extract",at,name)}
    }
    fn street(&mut self,width:f32,points:&[Point]){
        self.ground("road_tarmac",width,points);
    }
    fn alley(&mut self,width:f32,points:&[Point]){
        self.ground("alley_lane",width,points);
    }
    fn premises(&mut self,shops:&[(&str,Point,[i32;3],f32,&str,&str)]){
        for &(shop,centre,size,turn,sign,tone) in shops {
            self.shop(shop,centre,size,turn,sign,tone);
        }
    }
    /// Extend one local face of a surveyed rectangular parcel. Rotation is
    /// about its centre, so compensate for the moving pivot and hold the
    /// opposite wall in place. Keep the lot ID, ground and upper uses intact.
    fn extend_lot(&mut self, parcel: &str, dx: i32, dz: i32) {
        use crate::model::{key_of, parse_key};
        assert_eq!(dx.abs() + dz.abs(), 1);
        let cells: Vec<_> = self.0.cells.iter().filter(|(_,v)| v.building_id == parcel)
            .map(|(key, cell)| (parse_key(key).unwrap(), cell.clone())).collect();
        let side = cells.iter().map(|((x,z),_)| x*dx+z*dz).max().unwrap();
        for ((x,z),cell) in cells {
            if x*dx+z*dz != side { continue }
            let at=key_of(x+dx,z+dz);
            assert!(!self.0.cells.contains_key(&at), "No spare garden at {parcel}");
            self.0.cells.insert(at,cell);
        }
        let xf=self.0.transforms.entry(parcel.to_owned()).or_default();
        let (sn,cs)=xf.angle.sin_cos();
        let (x,z)=(1.5*dx as f32,1.5*dz as f32);
        xf.ox+=(cs-1.)*x+sn*z;
        xf.oz+=(cs-1.)*z-sn*x;
    }

    fn feature(&mut self,parcel:&str,key:&str){
        let spec=crate::catalogue::building_spec(key);
        assert_eq!(spec.landmark,Some(key));
        for cell in self.0.cells.values_mut().filter(|c|c.building_id==parcel) {
            cell.btype=key.into();
        }
    }
    pub(crate) fn furnishing(&mut self,id:&str,title:&str,[x,z]:Point,angle:f32) {
        let model=crate::assets::measured("street",id).expect("furnishing in Studio asset pack");
        self.0.props.push(crate::model::PlacedProp{
            uid:format!("{}_detail_{}",self.0.name,self.0.props.len()),
            source:"street".into(),asset_id:id.into(),title:title.into(),
            x,y:0.,z,angle,scale:1.,bounds:model.bounds,
        });
    }
    // Gate posts coincide with both wall ends. A stopped motor always
    // leaves the outer flanks usable, independent of the building doors.
    pub(crate) fn checkpoint(&mut self,x:f32,z:f32,west:f32,east:f32){
        self.wall("precast_wall",[west,z],[x-2.,z]);
        self.wall("checkpoint",[x-2.,z],[x+2.,z]);
        self.wall("precast_wall",[x+2.,z],[east,z]);
    }
    // A line of sight from outside an insertion court hits a service wall
    // or the back of the depot. Lateral openings lead to two different streets.
    pub(crate) fn court(&mut self,x:f32,z:f32,flip:f32){
        let inward= -z.signum();
        let a=[x-flip*5.,z+inward*4.];
        self.wall("precast_wall",a,[x+flip*6.5,a[1]]);
        self.wall("precast_wall",a,[a[0],z-inward*4.]);
        self.wall("brick_wall",[x+flip*4.,z-inward*5.5],[x+flip*4.,z+inward*0.5]);
        self.lot("concrete_yard",[x-6.,z-6.,x+6.,z+6.]);
        self.0.strokes.last_mut().unwrap().no_auto_wfc=true;
        self.mark("player_spawn",[x,z],if flip>0.{"East"}else{"West"});
    }
    fn hedge(&mut self,from:Point,to:Point,count:i32) {
        for i in 0..count {
            let t=i as f32/(count-1) as f32;
            self.tree(from[0]+t*(to[0]-from[0]),from[1]+t*(to[1]-from[1]),
                if i%3==1{"apple"}else{"ash"},0.66+0.06*(i%3) as f32,i as f32*2.4);
        }
    }
}

// An old rail town divided along its length by the cut. Four crossings
// link the workers' terraces to the industrial bank. The railyard cuts
// across the southern approach, so either side can change banks late.
fn switchyard(p:&mut Plan){
    p.extend_lot("tr_b_4",0,1);   // Engraver's print room
    p.extend_lot("tr_b_17",-1,0); // Paperback exchange and reader's loft
    p.extend_lot("tr_b_28",0,1);  // Through bay for the scooter hoist
    p.feature("tr_b_46","pump_house");
    let water=p.0.strokes.iter_mut().find(|s|s.uid=="tr_water_1").unwrap().points.as_mut().unwrap();
    let pt=|x,z|Pt2{x,z};
    water.splice(5..5,[pt(40.6,225.),pt(25.6,225.)]);
    water.splice(1..1,[pt(-19.4,-225.),pt(-3.1,-225.)]);
    p.street(8.2,&[[-95.2,-97.5],[-92.,-135.],[-103.,-185.]]);
    p.street(8.2,&[[47.3,-97.5],[48.,-139.],[89.,-183.]]);
    p.street(7.,&[[-92.,-135.],[-43.,-135.],[8.,-135.],[48.,-139.],[122.,-139.]]);
    p.alley(5.2,&[[-68.,-136.],[-68.,-180.]]);
    p.alley(5.4,&[[9.,-136.],[9.,-188.]]);
    p.alley(4.4,&[[7.,32.],[52.,32.]]);
    p.street(8.,&[[-67.1,97.5],[-58.,114.],[-58.,148.],[-42.,187.]]);
    p.street(8.,&[[10.6,97.5],[10.,126.],[6.,150.],[-5.,187.]]);
    p.alley(6.,&[[-118.,148.],[-58.,148.],[6.,150.],[83.,150.],[124.,164.]]);
    p.alley(5.,&[[108.,92.],[109.,128.],[83.,150.],[84.,186.]]);
    p.lot("concrete_yard",[-83.,-126.,-29.,-102.]);
    p.lot("carpark",[60.,-130.,115.,-104.]);
    p.lot("cobble",[-110.,-174.,-72.,-143.]);
    p.lot("grass_garden",[-57.,-184.,-27.,-143.]);
    p.lot("concrete_yard",[18.,-174.,46.,-144.]);
    p.lot("dock_apron",[-46.,104.,20.,140.]);
    p.lot("concrete_yard",[50.,104.,101.,142.]);
    p.lot("gravel_dirt",[-117.,155.,23.,171.]);
    p.lot("dock_apron",[44.,154.,73.,180.]);
    p.premises(&[
        ("garage",[-113.,-115.],[4,5,1],-E,"BAY 3","gold"),
        ("spindle_works",[-71.,-114.],[7,5,2],S,"","gold"),
        ("warehouse",[-40.,-113.],[6,5,1],S,"CABLE 6","gold"),
        ("diner",[-81.,-154.],[4,4,1],0.,"MILE 9","rose"),
        ("hotel",[-45.,-152.],[7,4,4],0.,"ORBIT","rose"),
        ("studio_apartment",[-28.,-164.],[5,3,3],E,"BIRO","blue"),
        ("warehouse",[21.,-117.],[7,6,2],S,"SWITCH","blue"),
        ("pharmacy",[27.,-154.],[4,4,2],0.,"EAST AID","mint"),
        ("workshop",[64.,-115.],[5,4,1],-E,"WAVE","gold"),
        ("post_office",[105.,-117.],[6,5,2],S,"TELEX","rose"),
        ("garage",[95.,-155.],[6,4,1],0.,"COACH","gold"),
        ("warehouse",[-102.,119.],[9,6,2],0.,"TRANSIT","blue"),
        ("bookshop",[-77.,125.],[3,4,2],-E,"MOSS","mint"),
        ("workshop",[-36.,115.],[6,6,1],0.,"BRAKES","gold"),
        ("garage",[-10.,114.],[6,4,1],0.,"FUEL 90","rose"),
        ("warehouse",[72.,118.],[10,6,2],0.,"PARCELS","mint"),
        ("workshop",[116.,110.],[4,4,1],E,"MOTORS","blue"),
        ("post_office",[56.,167.],[5,4,2],S,"DUTY","gold"),
        ("diner",[105.,178.],[5,3,1],S,"RUBY","rose"),
        ("workshop",[-65.,180.],[4,3,1],S,"SIGNAL","mint"),
        // An orchard transmitter above Mile 9, a threshing floor by the
        // freight sidings and a weigh station on the eastern approach.
        ("relay_09",[-112.,-149.],[4,3,1],E,"","rose"),
        ("tithe_barn",[13.,175.],[5,4,1],E,"","gold"),
        ("weighbridge",[115.,-56.],[4,3,1],0.,"","gold"),
        ("workshop",[52.,-176.],[5,4,1],0.,"CHARCOAL","gold"),
        ("garage",[118.,-3.],[4,3,1],-E,"AXLE","mint"),
    ]);
    p.lot("grass_garden",[-121.,-167.,-103.,-136.]);
    p.lot("gravel_dirt",[2.,157.,22.,184.]);
    p.lot("concrete_yard",[104.,-65.,122.,-41.]);
    // The old kiln road runs behind the clinic. Its broken field wall
    // continues around the orchard, with cuts out to the station road.
    p.lot("gravel_dirt",[37.,-184.,60.,-155.]);
    p.wall("stone_wall",[36.,-184.],[43.,-184.]);
    p.wall("brick_wall",[60.,-177.],[60.,-163.]);
    p.wall("stone_wall",[-68.,-182.],[-60.,-182.]);
    p.wall("stone_wall",[-119.,-174.],[-107.,-174.]);
    p.wall("precast_wall",[92.,-183.],[104.,-183.]);
    p.wall("precast_wall",[112.,-151.],[121.,-151.]);
    // Service yards back onto the eastern footpath. Leave the path clear.
    p.lot("concrete_yard",[111.,-28.,123.,7.]);
    p.wall("stone_wall",[118.,-91.],[118.,-72.]);
    p.wall("brick_wall",[119.,-35.],[119.,-19.]);
    p.wall("precast_wall",[122.,23.],[122.,42.]);
    p.wall("brick_wall",[113.,141.],[123.,141.]);
    p.wall("stone_wall",[-91.,176.],[-79.,176.]);
    p.wall("stone_wall",[116.,30.],[122.,30.]);
    // Short lengths of towpath wall on the exposed bank. Leave both
    // bridge approaches and a cut to the warehouse loading doors open.
    p.wall("stone_wall",[1.,-129.],[1.,-119.]);
    p.wall("stone_wall",[2.,-112.],[2.,-103.]);
    p.furnishing("dispatch","Switch dispatch",[40.,-103.],0.);
    p.furnishing("shelter","Orbit waiting shelter",[-55.,-129.7],S);
    p.furnishing("stop-07","Orbit coach stop",[-49.4,-130.6],S);
    p.furnishing("kiln","Charcoal kiln",[48.,-161.],0.);
    p.furnishing("haycart","Tithe Barn cart",[5.,174.],0.24);
    p.furnishing("windfalls","Orchard crates",[-105.,-142.],0.2);
    p.tree(-113.,-165.,"apple",0.97,0.86);
    p.tree(-107.,-165.,"apple",0.88,1.68);
    p.checkpoint(-17.,130.,-44.,1.);
    p.checkpoint(74.,-101.,58.,117.);
    p.wall("precast_wall",[50.,136.],[86.,136.]);
    p.wall("brick_wall",[-83.,139.],[-66.,139.]);
    // A way onto the freight siding west of the stacked machine crates.
    p.yard_fence(155.,[-115.,-112.,-103.,-67.],false);
    p.hedge([-58.,-165.],[-58.,-182.],4);
    p.hedge([-121.,-121.],[-121.,-152.],5);
    // The transfer flat and the covered van share the southern freight line.
    p.mark("siding",[-91.,163.],crate::landmarks::freight::TRANSFER);
    p.mark("siding",[-22.,163.],"East freight siding");
    p.court(-81.,-177.,1.);
    p.court(27.,-177.,-1.);
    p.court(112.,-173.,1.);
    p.court(-103.,181.,-1.);
    p.court(-23.,181.,1.);
    p.court(70.,188.,-1.);
    p.exits([([-46.5,-178.],"Orbit Coach Stop"),([119.,-122.],"Telex Yard"),
        ([-114.,137.],"Transit Ramp"),([47.5,184.5],"Duty Wharf")]);
    p.marks("crossing",&[[-11.,-135.],[10.,-42.],[28.,32.],[33.,150.],[-60.,6.],[-57.,149.]]);
    p.marks("rival_spawn",&[[-107.,-61.],[109.,-48.],[-110.,79.],[104.,61.]]);
    p.marks("militia_zone",&[[-77.,-116.],[25.,-102.],[57.,-36.],[-46.,-51.],[-54.,12.],
        [-9.,-28.],[44.,26.],[78.,40.],[-14.,69.],[-78.,40.],[-75.,130.],[-17.,130.],
        [85.,127.],[53.,154.],[83.,-117.],[-33.,-115.]]);
    p.marks("horror_zone",&[[-33.,77.],[-98.,43.],[4.,47.],[68.,86.],[-78.,-75.],[22.,-68.],
        [-112.,-8.],[-67.,-34.],[86.,31.],[59.,-6.],[-4.,-60.],[-13.,6.],[92.,-76.],[108.,16.]]);
}

// The original dock leaves an open-water shortcut around the quay. Extend
// the channel through the cordon and cut back two basins around a working
// repair pier. The causeway has two short spans and a warehouse in between.
fn breakwater(p:&mut Plan){
    p.extend_lot("tr_b_6",0,1);   // Chart tables at the marine library
    // The two banks have different silhouettes. The wheel and intake
    // pipes face one another across the narrow crossing at Fish Dock.
    p.feature("tr_b_23","bonded_stores");
    p.feature("tr_b_16","saw_mill");
    p.feature("tr_b_19","drain_works");
    p.feature("tr_b_28","red_sluice");
    for stroke in p.0.strokes.iter_mut().filter(|s|s.ground_type=="water_canal") {
        let pts=stroke.points.as_mut().unwrap();
        for pt in pts.iter_mut() {
            if pt.x.abs()>119. {pt.x=pt.x.signum()*156.}
        }
        if stroke.uid=="tr_water_1" {
            pts.splice(3..3,[Pt2{x:88.,z:-2.7},Pt2{x:88.,z:-46.},
                Pt2{x:44.,z:-46.},Pt2{x:44.,z:-6.7}]);
        } else {
            // South edge runs from the sea to the inland basin.
            // Leave a dry loading apron between the service doors and the
            // cut. A two metre heightfield cell samples both sides of a bank.
            // Move the cold store's quay out, and straighten the old inlet
            // behind the workshop, keeping the bridge across it intact.
            let west=pts.iter().position(|p|p.x < -150. && p.z>30.).unwrap();
            pts.insert(west,Pt2{x:-88.,z:29.});
            pts[west+1].z=29.;
            let east=pts.iter().position(|p|p.z>46. && p.z<47. && p.x<2.).unwrap();
            pts.splice(3..east,[Pt2{x:81.,z:96.9},Pt2{x:81.,z:68.},
                Pt2{x:41.,z:68.},Pt2{x:41.,z:96.9},Pt2{x:4.4,z:96.9},Pt2{x:2.6,z:83.}]);
        }
    }
    p.street(8.,&[[5.3,-97.5],[6.,-139.],[-23.,-185.]]);
    p.street(8.,&[[-122.,-134.],[-72.,-134.],[6.,-139.],[91.,-130.],[115.,-164.]]);
    p.street(6.,&[[-48.,-135.],[-48.,-181.]]);
    p.alley(5.6,&[[-94.,-99.],[-94.,-134.]]);
    p.alley(6.,&[[71.,-179.],[71.,-133.],[71.,-96.]]);
    // Customs shed at the end of the main quay. The gap alongside the
    // south fish market uses a narrower footbridge.
    p.alley(4.8,&[[-31.,-3.],[-32.,39.]]);
    p.alley(6.,&[[65.,-72.],[65.,-28.],[65.,-2.],[65.,46.],[65.,78.],[65.,115.]]);
    p.alley(4.4,&[[13.,-6.],[65.,-2.],[110.,3.]]);
    p.alley(4.8,&[[0.,43.],[65.,46.],[109.,51.]]);
    p.street(9.,&[[-106.5,96.7],[-114.,112.],[-60.,114.],[-19.,114.],[65.,115.],[124.,115.]]);
    p.street(7.,&[[-64.3,96.4],[-60.,114.],[-60.,151.],[-82.,185.]]);
    p.alley(6.,&[[-60.,151.],[28.,151.],[87.,141.],[121.,152.]]);
    p.alley(5.4,&[[28.,115.],[28.,151.],[27.,182.]]);
    p.alley(5.4,&[[87.,115.],[87.,141.],[76.,182.]]);
    p.lot("dock_apron",[-117.,-126.,-59.,-100.]);
    p.lot("carpark",[-40.,-130.,0.,-101.]);
    p.lot("common_plaza",[-86.,-157.,-58.,-141.]);
    p.lot("grass_garden",[-39.,-182.,-26.,-148.]);
    p.lot("concrete_yard",[20.,-128.,114.,-104.]);
    p.lot("concrete_yard",[3.,-184.,59.,-148.]);
    p.lot("dock_apron",[44.,-45.,87.,-8.]);
    p.lot("dock_apron",[41.,69.,80.,106.]);
    p.lot("dock_apron",[-120.,29.,-88.,44.]);
    p.lot("dock_apron",[-19.,68.,1.8,83.]);
    p.lot("dock_apron",[-48.,97.,16.,108.]);
    p.lot("dock_apron",[-119.,123.,-71.,171.]);
    p.lot("concrete_yard",[-54.,122.,19.,145.]);
    p.lot("carpark",[36.,124.,82.,138.]);
    p.lot("common_plaza",[-48.,158.,11.,184.]);
    p.lot("concrete_yard",[85.,159.,121.,184.]);
    p.premises(&[
        ("garage",[-110.,-113.],[4,4,2],0.,"NIGHT VAN","gold"),
        ("warehouse",[-71.,-113.],[7,5,1],S,"MACKEREL","blue"),
        ("diner",[-68.,-150.],[4,4,1],0.,"DORY","rose"),
        ("hotel",[-97.,-157.],[5,5,4],0.,"FLUKE","blue"),
        ("video_store",[-33.,-115.],[4,3,1],S,"PLAYBACK","rose"),
        ("pharmacy",[-13.,-116.],[4,3,2],S,"INLET","mint"),
        ("warehouse",[32.,-116.],[10,5,2],0.,"NORTH ICE","mint"),
        ("workshop",[95.,-114.],[7,4,1],0.,"BOAT 5","gold"),
        ("post_office",[15.,-156.],[5,4,2],0.,"PILOT","rose"),
        ("garage",[50.,-154.],[5,4,1],0.,"CABS","blue"),
        ("lumber_mill",[90.,-166.],[6,5,1],E,"WINCH","gold"),
        ("workshop",[78.,-31.],[5,4,2],E,"SOUND","mint"),
        ("ferry_shed",[56.,-19.],[4,3,1],-E,"","rose"),
        ("post_office",[54.,83.],[4,4,2],-E,"TIDE","rose"),
        ("warehouse",[-96.,136.],[10,6,1],S,"NET SHED","gold"),
        ("garage",[-79.,162.],[4,4,1],E,"TRAWL","mint"),
        ("warehouse",[-30.,132.],[8,6,2],0.,"COLD 7","blue"),
        ("workshop",[9.,134.],[5,4,1],0.,"VALVE","gold"),
        ("grocer",[-37.,170.],[4,3,1],S,"FISH 24","mint"),
        ("restaurant",[-14.,170.],[5,4,2],S,"NAUTILUS","rose"),
        ("launderette",[47.,132.],[4,3,2],S,"WASH","mint"),
        ("bookshop",[48.,166.],[4,3,1],S,"LIGHT","gold"),
        ("garage",[107.,130.],[6,4,1],S,"LORRY","blue"),
        ("warehouse",[111.,168.],[6,6,2],S,"SALT","rose"),
        // A fish landing between the slip road and the market. The
        // terminal faces out to sea on the opposite bank.
        ("warehouse",[-80.,97.],[5,4,1],0.,"CANNERY","mint"),
        ("post_office",[117.,-119.],[4,5,1],S,"EAST FERRY","rose"),
        ("restaurant",[-115.,-171.],[4,5,2],E,"EEL PIE","gold"),
        ("workshop",[112.,-176.],[6,4,1],0.,"CAPSTAN","mint"),
        ("diner",[-112.,-65.],[4,3,1],-E,"FLYER","rose"),
    ]);
    p.lot("dock_apron",[-96.,90.,-70.,108.]);
    p.lot("cobble",[-123.,-181.,-107.,-142.]);
    p.lot("concrete_yard",[101.,-183.,123.,-165.]);
    p.lot("grass_garden",[33.,173.,73.,186.]);
    p.wall("brick_wall",[-120.,-149.],[-108.,-149.]);
    p.wall("brick_wall",[-106.,-181.],[-93.,-181.]);
    p.wall("stone_wall",[-74.,-175.],[-60.,-175.]);
    p.wall("brick_wall",[81.,-182.],[99.,-182.]);
    p.wall("precast_wall",[120.,-155.],[120.,-136.]);
    p.wall("precast_wall",[-121.,-33.],[-109.,-33.]);
    p.wall("stone_wall",[-68.,-5.],[-52.,-5.]);
    p.wall("stone_wall",[-120.,64.],[-120.,86.]);
    p.wall("concrete_wall",[-119.,119.],[-119.,149.]);
    p.wall("precast_wall",[-115.,179.],[-100.,179.]);
    p.wall("stone_wall",[38.,177.],[55.,177.]);
    p.wall("stone_wall",[62.,179.],[69.,179.]);
    p.checkpoint(-22.,-101.,-59.,-8.);
    p.checkpoint(107.,105.,88.,122.);
    p.wall("precast_wall",[36.,141.],[63.,141.]);
    p.wall("brick_wall",[-49.,181.],[-20.,181.]);
    p.wall("precast_wall",[50.,-36.],[59.,-36.]);
    p.wall("precast_wall",[70.,-18.],[87.,-18.]);
    p.wall("brick_wall",[71.,79.],[81.,79.]);
    // The service lane beside North Ice leads into the tow yard.
    p.lot("concrete_yard",[-42.,-180.,-23.,-149.]);
    p.wall("precast_wall",[-38.,-172.],[-27.,-172.]);
    p.wall("precast_wall",[-32.,-159.],[-22.,-159.]);
    p.furnishing("gen-trailer","Ice works generator",[-33.,-166.],E);
    p.furnishing("oilskins","Ferry crew lockers",[48.,-15.],0.);
    p.furnishing("shelter","Ferry shift shelter",[70.65,-30.],-E);
    p.furnishing("stop-07","Ferry shift stop",[69.3,-27.],-E);
    p.furnishing("shelter","Tide quay waiting shelter",[54.5,109.2],0.);
    p.furnishing("stop-07","Tide quay stop",[46.,109.9],0.);
    p.furnishing("chain-winch","Ferry winch",[64.,-14.],-E);
    p.furnishing("log-crib","Blade yard",[71.,-74.],-E);
    p.furnishing("flood-rack","Storm boards",[116.,143.],E);
    p.furnishing("ring-stand","Slip lifebelts",[-77.,-7.],S);
    p.hedge([-36.,-154.],[-36.,-179.],5);
    p.hedge([-122.,-141.],[-122.,-158.],4);
    p.court(-83.,-179.,-1.);
    // Clear the diagonal port road. Otherwise the road cut removes the
    // return wall and opens a direct fire lane to North Ice.
    p.court(-5.,-184.,1.);
    p.court(59.,-176.,-1.);
    p.court(-110.,166.,-1.);
    p.court(9.,179.,1.);
    p.court(91.,182.,1.);
    // Between the switchgear and the parked van, clear of Pilot Dispatch.
    p.yard_fence(-184.,[3.,16.,26.,59.],true);
    p.exits([([-103.,-144.25],"Night Van"),([32.,-168.],"Pilot Dispatch"),
        ([-42.,190.],"Fish Steps"),([121.,138.],"Salt Lorry")]);
    p.marks("crossing",&[[-54.,21.],[-32.,17.],[65.,21.],[65.,57.],[-48.,-134.],[28.,115.]]);
    p.marks("rival_spawn",&[[-99.,-26.],[104.,-85.],[-84.,81.],[110.,58.]]);
    p.marks("militia_zone",&[[-60.,-40.],[-80.,-100.],[-23.,-95.],[14.,-75.],[33.,-104.],
        [-41.,-17.],[-11.,-7.],[59.,-32.],[75.,-68.],[-80.,40.],[-37.,53.],[-2.,67.],
        [65.,82.],[91.,106.],[-67.,110.],[-30.,115.]]);
    p.marks("horror_zone",&[[-95.,-47.],[-30.,-30.],[19.,-103.],[-18.,-120.],[75.,-42.],
        [-86.,74.],[-10.,74.],[58.,101.],[114.,112.],[-101.,117.],[-11.,147.],[-69.,-82.]]);
}

// The old telephone exchange forms a public cut-through off the shopping
// spine. Quieter planted lanes connect to a covered night market to the south.
fn meridian(p:&mut Plan){
    p.0.cells.retain(|_,c|c.building_id!="tr_b_11");
    p.0.transforms.remove("tr_b_11");
    p.extend_lot("tr_b_10",1,0);  // Garden bungalow, new sleeping alcove
    p.extend_lot("tr_b_7",0,1);   // Retired couple's kitchen and sitting room
    p.extend_lot("tr_b_7",1,0);   // Extend away from the crossing watchtower
    // Leave a pedestrian lane past the checkpoint wall and both stairs.
    p.0.transforms.get_mut("tr_b_7").unwrap().oz+=1.19;
    p.extend_lot("tr_b_13",-1,0); // Takeaway prep space and cook's flat
    p.extend_lot("tr_b_18",1,0);  // Pharmacy counter and doctor's quarters
    p.extend_lot("tr_b_25",1,0);  // Book exchange and upstairs small press
    p.extend_lot("tr_b_48",0,1);  // Copyist's galley off the print room
    p.extend_lot("tr_b_49",1,0);  // Long bar and upstairs screening room
    p.lot("grass_garden",[1.,-50.,28.,-42.5]);
    p.shop("relay_hall",[13.,-36.],[3,9,1],E,"MERIDIAN","mint");
    p.hedge([4.,-46.],[23.,-46.],4);
    p.street(6.,&[[-72.4,-97.5],[-76.,-130.],[-91.,-180.]]);
    p.street(7.,&[[-9.4,-97.5],[-10.,-139.],[0.,-182.]]);
    p.street(7.,&[[-119.,-131.],[-76.,-130.],[-10.,-139.],[52.,-139.],[119.,-125.]]);
    p.alley(5.,&[[52.,-139.],[53.,-181.]]);
    p.alley(5.,&[[78.,-83.],[79.,-133.]]);
    p.alley(4.6,&[[-42.,-135.],[-42.,-181.]]);
    p.street(6.,&[[-51.7,97.5],[-48.,127.],[-50.,161.],[-46.,188.]]);
    p.street(7.,&[[13.2,97.5],[18.,127.],[29.,163.],[29.,186.]]);
    p.street(8.,&[[86.3,97.5],[85.,127.],[102.,171.]]);
    p.street(6.,&[[-110.,127.],[-48.,127.],[18.,127.],[85.,127.],[118.,122.]]);
    p.alley(4.,&[[-50.,161.],[29.,163.],[90.,163.]]);
    p.alley(5.,&[[-107.8,97.5],[-110.,127.],[-100.,176.]]);
    p.lot("common_plaza",[-67.,-124.,-18.,-104.]);
    p.lot("carpark",[-112.,-163.,-92.,-140.]);
    p.lot("cobble",[-68.,-178.,-19.,-145.]);
    p.lot("grass_garden",[0.,-133.,31.,-102.]);
    p.lot("concrete_yard",[38.,-133.,68.,-100.]);
    p.lot("concrete_yard",[86.,-119.,119.,-90.]);
    p.lot("carpark",[12.,-159.,47.,-145.]);
    p.lot("common_plaza",[-100.,101.,-56.,120.]);
    p.lot("common_plaza",[-39.,102.,5.,121.]);
    p.lot("grass_garden",[-89.,134.,-58.,179.]);
    p.lot("cobble",[-38.,135.,16.,156.]);
    p.lot("common_plaza",[32.,133.,78.,156.]);
    p.lot("concrete_yard",[93.,132.,122.,167.]);
    p.premises(&[
        ("bookshop",[-98.,-113.],[5,4,2],0.,"DUST","rose"),
        ("pharmacy",[-58.,-114.],[4,4,1],0.,"BLUE AID","mint"),
        ("arcade",[-34.,-115.],[6,5,2],0.,"TOKYO","blue"),
        ("hotel",[-103.,-151.],[5,5,4],0.,"FAR STAR","rose"),
        ("terrace",[-59.,-151.],[6,3,3],0.,"","gold"),
        ("terrace",[-25.,-154.],[6,4,3],0.,"","mint"),
        ("library",[15.,-116.],[6,5,2],S,"ARCHIVE","gold"),
        ("post_office",[52.,-115.],[7,4,1],S,"RELAY 6","mint"),
        ("warehouse",[101.,-105.],[7,5,2],0.,"PRESS","rose"),
        ("diner",[30.,-150.],[4,3,1],0.,"KISS","rose"),
        ("studio_apartment",[80.,-157.],[6,4,4],0.,"LUNA","mint"),
        ("garage",[113.,-149.],[4,4,1],E,"METER","gold"),
        ("restaurant",[-92.,111.],[4,4,1],0.,"PLUM","rose"),
        ("grocer",[-70.,110.],[5,4,2],0.,"NEON","mint"),
        ("pharmacy",[-26.,111.],[5,4,2],0.,"REMEDY","mint"),
        ("video_store",[-4.,111.],[4,3,1],0.,"VHS 5","blue"),
        ("workshop",[54.,112.],[6,4,1],0.,"HI FI","gold"),
        ("hotel",[107.,107.],[5,4,3],0.,"AIR","rose"),
        ("tide_chapel",[-74.,151.],[5,7,2],E,"","mint"),
        ("post_office",[-23.,145.],[7,4,2],S,"DESPATCH","mint"),
        ("restaurant",[5.,146.],[4,4,2],S,"PLAZA","rose"),
        ("diner",[47.,143.],[4,4,1],S,"OWL","gold"),
        ("arcade",[69.,144.],[5,5,2],S,"AFTER","rose"),
        ("workshop",[110.,141.],[4,4,1],E,"RADIO","gold"),
        ("garage",[-26.,179.],[4,4,1],S,"TRANSIT","blue"),
        ("studio_apartment",[71.,177.],[5,3,4],S,"FAR B","blue"),
        ("pine_lodge",[-115.,161.],[4,4,2],E,"","gold"),
        ("cold_bunker",[94.,179.],[5,3,1],S,"","rose"),
        ("arcade",[-112.,-17.],[5,4,2],E,"SCALE ROW","gold"),
        ("launderette",[84.,-176.],[4,3,1],0.,"LUNA 2","blue"),
    ]);
    p.lot("cobble",[-122.,-30.,-102.,-7.]);
    p.lot("carpark",[71.,-182.,94.,-167.]);
    p.wall("brick_wall",[-119.,-2.],[-119.,13.]);
    p.wall("brick_wall",[35.,-179.],[49.,-179.]);
    p.wall("brick_wall",[45.,181.],[55.,181.]);
    p.wall("stone_wall",[-120.,182.],[-105.,182.]);
    p.tree(-118.,148.,"wind-pine",1.08,0.4);
    p.tree(-111.,173.,"wind-pine",0.93,-0.7);
    p.lot("grass_garden",[-122.,145.,-109.,179.]);
    // The clinic opens on the north. Leave a trolley run into the
    // pressure door and let the pipes clear the rail on the east.
    p.lot("concrete_yard",[84.,171.5,119.,185.]);
    p.0.strokes.last_mut().unwrap().no_auto_wfc=true;
    p.wall("short_wall",[84.,171.5],[91.65,171.5]);
    p.wall("iron_gate",[91.65,171.5],[96.15,171.5]);
    p.wall("knee_rail",[96.15,171.5],[101.01,171.5]);
    p.wall("brick_wall",[119.,185.],[103.8,185.]);
    p.hedge([-60.,140.],[-60.,167.],5);
    p.hedge([1.,-108.],[1.,-131.],4);
    p.hedge([-121.,-149.],[-121.,-179.],5);
    p.checkpoint(61.,-102.,36.,72.);
    p.checkpoint(-6.,136.,-36.,13.);
    p.wall("brick_pier_railings",[-93.,136.],[-71.,136.]);
    p.wall("brick_wall",[41.,156.],[75.,156.]);
    p.wall("brick_wall",[-114.,-165.],[-97.,-165.]);
    p.wall("precast_wall",[34.,-165.],[46.,-165.]);
    // A covered approach and broken return to the car lift. Keep room
    // for the extraction sign and the cut from the launderette.
    p.wall("brick_wall",[58.,-182.],[69.,-182.]);
    p.wall("brick_wall",[65.,-169.],[71.,-169.]);
    p.furnishing("line-van","Luna service van",[59.,-163.],0.);
    p.furnishing("dispatch","Lift attendant",[60.,-149.],-E);
    p.furnishing("shelter","Far Star taxi rank",[-106.5,-136.3],0.);
    p.furnishing("stop-07","Far Star stop",[-103.4,-135.5],0.);
    p.wall("stone_wall",[-119.,-178.],[-106.,-178.]);
    p.furnishing("news","Park kiosk",[32.,109.],0.);
    p.furnishing("votive","Chapel recording terminal",[-63.,166.],E);
    p.furnishing("trough","Lodge well",[-109.,153.],0.);
    p.furnishing("distribution","Cold Bunker supply",[83.,179.],S);
    p.court(-65.,-176.,-1.);
    p.court(17.,-177.,1.);
    p.court(104.,-169.,-1.);
    p.court(-83.,179.,1.);
    p.court(3.,182.,1.);
    p.court(115.,166.,1.);
    // A route into the press yard west of the sleepers and loaded pallet.
    p.yard_fence(-119.,[86.,95.,104.,119.],true);
    p.exits([([-118.5,-113.5],"Dust Lane"),([63.,-176.],"Luna Car Lift"),
        ([-60.,181.],"Chapel Stairs"),([116.,130.48],"Radio Cabs")]);
    p.marks("crossing",&[[-9.,-58.],[-66.,-10.],[3.,28.],[87.,27.],[-48.,127.],[79.,-133.]]);
    p.marks("rival_spawn",&[[-106.,-62.],[110.,-30.],[-109.,67.],[67.,89.]]);
    p.marks("militia_zone",&[[-15.,-101.],[77.,-94.],[-82.,-83.],[5.,-61.],[46.,-59.],
        [-62.,-34.],[13.,-29.],[44.,11.],[-30.,10.],[-68.,52.],[-9.,51.],[82.,63.],
        [22.,94.],[-55.,117.],[56.,126.],[-75.,140.]]);
    p.marks("horror_zone",&[[-108.,-74.],[-27.,-52.],[-48.,-18.],[69.,-79.],[-107.,12.],
        [-63.,81.],[13.,-84.],[47.,46.],[95.,66.],[-42.,77.],[10.,106.],[83.,113.]]);
}

// Room order is used by job pickups and garrison code. Use a stable parcel
// key, a landmark brush or unique fascia text on new premises.
pub fn landmarks(name:&str)->Option<&'static [(&'static str,&'static str)]>{
    Some(match name {
        "highcross"=>crate::highcross::LANDMARKS,
        "blackpine"=>crate::blackpine::LANDMARKS,
        "switchyard"=>&[
            ("SWITCH","Switch House"),("PARCELS","Parcel Depot"),
            ("tr_b_33","Canal Warehouse"),("spindle_works","Spindle Works"),
            ("relay_09","Relay 09"),("pump_house","Pump House"),
            ("tithe_barn","Tithe Barn")],
        "breakwater-docks"=>&[
            ("COLD 7","Cold Store 7"),("SOUND","Sounding Pier"),
            ("tr_b_23","Bonded Stores"),("NORTH ICE","North Ice"),
            ("NET SHED","Net Shed"),("saw_mill","Saw Mill"),
            ("ferry_shed","Ferry Shed")],
        "meridian-ward"=>&[
            ("MERIDIAN","Meridian Exchange"),("PRESS","Night Press"),
            ("tr_b_26","East Arcade"),("HI FI","Hi Fi Service"),
            ("tide_chapel","Tide Chapel"),("cold_bunker","Cold Bunker"),
            ("pine_lodge","Pine Lodge")],
        _=>return None,
    })
}

/// Replace only fittings that fit inside the reserved envelope. An industrial
/// floor can have dozens of crates, but at most one dedicated inspection bench.
pub fn dress(scene:&Scene,b:&mut crate::wfc_solver::SolvedBuilding){
    let sign=b.style.sign_text.as_str();
    let duty=scene.markers.iter().any(|m|m.kind=="militia_zone" &&
        (m.x-b.world_bounds.cx).hypot(m.z-b.world_bounds.cz)<18.);
    let armed=duty || matches!(sign,"SWITCH"|"PRESS"|"SOUND"|"HI FI"|"COLD 7"|"RADIO");
    let mut bench=false;
    let mut tin=false;
    for p in &mut b.interior_props {
        let choice=match p.asset_id{
            "workbench"|"warehouse-rack" if !bench && armed=>{
                bench=true;
                Some(("review","dispatch-bench",false))
            }
            "Pod"|"WeaponCase" if !tin && (armed || b.seed%4==0)=>{
                tin=true;
                Some(("review","ammo-tin",true))
            }
            "Pod" if !armed=>Some(("container","Duffel",true)),
            "WeaponCase" if !armed=>Some(("container","Service",true)),
            "WeaponCrate" if !armed || b.seed%2==1=>Some(("container","Service",true)),
            _=>None,
        };
        if let Some((source,id,loot))=choice {
            let Some(size)=crate::assets::measured(source,id) else{continue};
            let scale=if id=="dispatch-bench"{0.9}else{1.};
            if size.bounds[0]*scale>p.bounds[0]*p.scale || size.bounds[2]*scale>p.bounds[2]*p.scale {continue}
            let prev=crate::assets::size(p.source,p.asset_id,p.bounds);
            let origin=glam::Vec2::ZERO;
            let off=prev.rect(origin,p.angle,p.scale).c-size.rect(origin,p.angle,scale).c;
            p.wx+=off.x;p.wz+=off.y;
            p.y+=(prev.center[1]-prev.bounds[1]*0.5)*p.scale-(size.center[1]-size.bounds[1]*0.5)*scale;
            p.scale=scale;p.source=source;p.asset_id=id;p.bounds=size.bounds;p.is_loot=loot;
            p.loot_tier=if loot{2}else{0};
        }
    }
}

#[cfg(test)]
#[path = "raid_layout_tests.rs"]
mod layout_tests;
