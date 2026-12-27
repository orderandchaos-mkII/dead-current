//! Resolve raid positions against the same playable world used for the live
//! layout. A watch is a clear segment, not just two unconnected floor points.
use super::{ExportEdge, ExportDoor, ExportRoom, ExportFixture};
type P=[f32;2];
fn dist(a:P,b:P)->f32{(a[0]-b[0]).hypot(a[1]-b[1])}
fn move_by(p:P,t:f32,d:f32)->P{[p[0]+t.cos()*d,p[1]+t.sin()*d]}
fn away(p:P,others:&[P],gap:f32)->bool{others.iter().all(|&q|dist(p,q)>=gap)}

pub(super) struct Deployment {
    pub posts:Vec<ExportEdge>,
    pub rivals:Vec<P>,
    pub nests:Vec<P>,
    pub visits:Vec<P>,
}

// Try a dense spiral around the authored marker. A first pass keeps the
// preferred breathing room, a second pass tolerates a busier block.
fn find<T>(seed:P,mut accept:impl FnMut(P,f32)->Option<T>)->Option<T>{
    for factor in [1.,0.86] {
        for j in 0..5600 {
            let r=(j as f32).sqrt();
            if let Some(v)=accept(move_by(seed,j as f32*2.399963,r),factor){return Some(v)}
        }
    }
    None
}

#[allow(clippy::too_many_arguments)]
pub(super) fn solve(
    spawns:&[P],militia:&[P],horror:&[P],runners:&[P],
    haunts:Option<&[P;15]>,doors:&[ExportDoor],rooms:&[ExportRoom],poles:&[P],
    phones:&[ExportFixture],breakers:&[ExportFixture],
    clear:impl Fn(f32,f32,f32)->bool,reachable:impl Fn(f32,f32)->bool,
    segment:impl Fn(P,P,f32)->bool,interior:impl Fn(P)->bool,
)->Option<Deployment>{
    let mut exclusion=Vec::from(poles);
    exclusion.extend(phones.iter().chain(breakers).map(|p|[p.px,p.pz]));
    let on_foot=|p:P| ->bool {
        reachable(p[0],p[1]) && clear(p[0],p[1],0.86)
            && away(p,&exclusion,1.32)
            && doors.iter().all(|d|dist(p,[d.x,d.z])>d.width*0.5+1.1)
    };
    // Door stations and occupied compounds are selected by placePatrols.
    let mut guard=vec![[doors[0].x,doors[0].z],[rooms[1].x,rooms[1].z],
                       [doors[4].x,doors[4].z],[rooms[3].x,rooms[3].z]];
    let mut posts=Vec::new();
    for (i,&seed) in militia.iter().take(16).enumerate(){
        let mobile=i>=10;
        let from_spawn=if mobile{64.}else{58.};
        let (a,b)=find(seed,|a,f|{
            if !away(a,spawns,from_spawn) || !away(a,&guard,22.*f) || !on_foot(a) || interior(a){return None}
            for len in [16.,12.,9.] {
                for j in 0..16 {
                    let t=((i*7+j*5)%16) as f32*std::f32::consts::PI/8.;
                    let b=move_by(a,t,len);
                    if !away(b,spawns,from_spawn) || !away(b,&guard,18.*f) ||
                       !on_foot(b) || interior(b) || !segment(a,b,0.74){continue}
                    if (1..16).any(|k|!on_foot(move_by(a,t,len*k as f32/16.))){continue}
                    return Some((a,b));
                }
            }
            None
        })?;
        guard.push(a);
        guard.push(b);
        posts.push(ExportEdge{ax:a[0],az:a[1],bx:b[0],bz:b[1]});
    }
    let mut rivals=Vec::new();
    for &seed in runners{
        let p=find(seed,|p,f|{
            if !away(p,spawns,67.) || !away(p,&guard,38.*f) || !away(p,&rivals,65.*f) ||
               !on_foot(p) || interior(p){return None}
            (0..8).any(|k|segment(p,move_by(p,k as f32*0.7853982,5.),0.55)).then_some(p)
        })?;
        rivals.push(p);
    }
    let mut nests=Vec::new();
    for &seed in horror {
        let p=find(seed,|p,f|{
            (away(p,spawns,54.) && away(p,&rivals,36.) && away(p,&guard,25.*f)
                && away(p,&nests,29.*f) && on_foot(p)).then_some(p)
        })?;
        nests.push(p);
    }
    // A district has five candidate haunts per band. A raid uses one
    // from each band. Leave the nearby nest its own movement space.
    let mut visits=Vec::new();
    const GRID:[P;12]=[
        [-88.,-99.],[-88.,-31.],[-88.,31.],[-88.,99.],
        [0.,-99.],[0.,-31.],[0.,31.],[0.,99.],
        [88.,-99.],[88.,-31.],[88.,31.],[88.,99.],
    ];
    let territories:&[P]=match haunts {Some(points)=>points,None=>&GRID};
    for &[x,z] in territories {
        let p=find([x,z],|p,f|{
            ((p[0]-x).abs()<43. && away(p,spawns,50.) && away(p,&rivals,30.)
                && away(p,&guard,19.*f) && away(p,&nests,17.*f) && away(p,&visits,30.*f)
                && on_foot(p) && (haunts.is_none() || (!interior(p) && clear(p[0],p[1],1.28) &&
                    (0..12).filter(|i|segment(p,move_by(p,*i as f32*std::f32::consts::FRAC_PI_6,5.4),0.94)).count()>=3))
                ).then_some(p)
        })?;
        visits.push(p);
    }
    if posts.len()!=16 || rivals.len()!=runners.len() || nests.len()!=horror.len(){return None}
    Some(Deployment{posts,rivals,nests,visits})
}
