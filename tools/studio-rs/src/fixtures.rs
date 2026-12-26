//! A small texture-free kit. Use one model for things that only work as a
//! group (booth and table, bench and planter) so a failed placement cannot
//! leave half a set in a walkway. The same vertices feed the picker and game.
use crate::assets::AssetMesh;
use crate::catalogue::{palette::*,tint};
use crate::mesh_builder::{Frame,MeshStream};
use glam::Vec3;

#[path = "fixtures/fittings.rs"]
pub mod fittings;

pub fn catalogue()->[AssetMesh;6] {
    [
        model("lobby-fig","Rubber plant in an enamel tub","Interior",rubber_plant),
        model("studio-daybed","Teak single bed","Interior",daybed),
        model("diner-booth","Vinyl diner booth","Interior",booth),
        model("ammo-tin","Sealed ammunition tin","Interior",ammo),
        model("dispatch-bench","Inspection bench","Interior",bench),
        model("planter-seat","Quay planter with slatted seat","Street",planter),
    ]
}

pub fn machinery()->[AssetMesh;2] {
    use crate::exchange;
    [
        model(exchange::DESK,"Long-distance switchboard","Interior",exchange::island),
        model(exchange::BAY,"Telephone relays","Interior",exchange::bank),
    ]
}

fn model(id:&str,title:&str,group:&str,draw:fn(&mut MeshStream,Frame))->AssetMesh {
    let mut s=MeshStream::with_capacity(900);
    draw(&mut s,Frame::new(0.,0.,0.,0.,1.));
    let mut lo=Vec3::splat(f32::INFINITY);
    let mut hi=-lo;
    let mut verts=Vec::with_capacity(s.verts.len()*10);
    for v in s.verts {
        let p=Vec3::from_array(v.pos);
        lo=lo.min(p); hi=hi.max(p);
        verts.extend(v.pos);verts.extend(v.norm);verts.extend(v.col);verts.push(v.mat);
    }
    AssetMesh{id:id.into(),source:"review".into(),title:title.into(),group:group.into(),
        bounds:(hi-lo).to_array(),center:((lo+hi)*0.5).to_array(),verts}
}

fn daybed(s:&mut MeshStream,f:Frame) {
    // Recessed drawers and a full-depth headboard. Keep the foot of the
    // bed below the sill so a narrow room can use its window wall.
    f.box3(s,0.,0.,0.,1.88,0.12,0.78,TAR,3.);
    f.box3(s,0.,0.12,0.,2.00,0.22,0.90,WOOD,57.);
    for x in [-0.49,0.49] {
        f.box3(s,x,0.135,0.455,0.95,0.19,0.025,[0.52,0.31,0.20],57.);
        f.box3(s,x,0.26,0.475,0.29,0.027,0.023,ZINC,3.);
    }
    f.box3(s,-0.99,0.12,0.,0.09,0.72,0.92,WOOD,57.);
    f.box3(s,0.02,0.34,0.,1.92,0.165,0.87,[0.83,0.77,0.63],4.);
    f.box3(s,-0.67,0.505,0.,0.41,0.115,0.70,[0.91,0.86,0.73],4.);
    f.box3(s,0.28,0.425,0.,1.45,0.13,0.91,[0.10,0.36,0.37],4.);
    f.box3(s,-0.39,0.553,0.,0.145,0.038,0.916,TEAL,4.);
    for (x,width,tone) in [(0.63,0.14,OXIDE),(0.74,0.065,CREAM),(0.81,0.04,OCHRE)]{
        f.box3(s,x,0.419,0.,width,0.14,0.922,tone,4.);
    }
}

fn booth(s:&mut MeshStream,f:Frame) {
    // Side entry. The bright piping, chrome trim and milk glass top stay
    // readable in a cutaway as well as from a low viewpoint.
    for side in [-1.,1.]{
        f.box3(s,0.82*side,0.,0.,0.46,0.34,1.18,TAR,3.);
        f.box3(s,0.82*side,0.07,0.,0.49,0.22,1.22,[0.40,0.08,0.12],4.);
        f.box3(s,0.82*side,0.33,0.,0.56,0.13,1.24,DINER_RED,4.);
        f.box3(s,0.82*side,0.445,0.,0.57,0.02,1.25,CREAM,4.);
        // The back stops inside the seat piping. A 1 mm difference
        // disappeared in the packed mesh and the two colours flashed.
        f.box3(s,1.005*side,0.45,0.,0.158,0.58,1.24,DINER_RED,4.);
        f.box3(s,1.012*side,1.023,0.,0.19,0.032,1.25,CREAM,3.);
        for i in 0..5 {
            let z=(i as f32-2.)*0.24;
            for dir in [-1.,1.]{
                let a=f.pt(0.926*side,0.48,z+dir*0.11);
                let b=f.pt(0.896*side,0.48,z);
                let c=f.pt(0.896*side,0.97,z);
                let d=f.pt(0.926*side,0.97,z+dir*0.11);
                s.quad(a,b,c,d,tint(DINER_RED,1.05+dir*0.12),4.,1.,Some([-side,0.,0.]));
            }
        }
    }
    f.cyl(s,0.,0.,0.,0.28,0.045,SLATE,3.,8,0.23,1.);
    f.cyl(s,0.,0.045,0.,0.073,0.66,ZINC,3.,6,0.073,1.);
    f.box3(s,0.,0.70,0.,0.75,0.055,1.14,ZINC,3.);
    f.box3(s,0.,0.755,0.,0.73,0.016,1.12,[0.88,0.75,0.56],4.);
    f.box3(s,0.,0.771,-0.43,0.18,0.165,0.13,[0.58,0.63,0.69],3.);
    f.box3(s,0.,0.931,-0.43,0.11,0.037,0.02,CREAM,4.);
}

fn planter(s:&mut MeshStream,f:Frame) {
    f.box3(s,0.,0.,-0.21,2.75,0.14,0.62,TAR,3.);
    f.box3(s,0.,0.12,-0.21,2.89,0.54,0.75,[0.30,0.34,0.42],55.);
    f.box3(s,0.,0.66,-0.21,2.96,0.064,0.80,CHALK,55.);
    f.box3(s,0.,0.724,-0.21,2.73,0.016,0.62,[0.12,0.09,0.08],13.);
    for x in [-0.87,0.87]{f.box3(s,x,0.,0.37,0.12,0.39,0.43,SLATE,3.);}
    for i in 0..4{f.box3(s,0.,0.39,0.24+0.129*i as f32,2.36,0.065,0.116,WOOD,57.);}
    f.box3(s,0.,0.47,0.188,2.35,0.132,0.048,WOOD,57.);
    f.box3(s,0.,0.24,0.166,1.62,0.038,0.018,[1.,0.54,0.24],74.);
    for plant in 0..6{
        let x=-1.08+plant as f32*0.43;
        for j in 0..8 {
            let g=f.local(x,0.732,-0.21,(j*13+plant*7) as f32*0.67,1.);
            let h=0.14+((plant*5+j*7)%11) as f32*0.036;
            let tip=g.pt(0.02,h,0.31-h*0.27);
            let mid=g.pt(0.,h*0.45,0.125);
            let a=g.pt(-0.085,0.,0.);
            let b=g.pt(0.085,0.,0.);
            let tone=if j%3==1 {MOSS}else{tint(LEAF,0.75+h)};
            s.tri(a,b,mid,tone,13.,1.,None);
            s.tri(a,mid,tip,tone,13.,1.,None);
            s.tri(mid,b,tip,tint(tone,1.12),13.,1.,None);
        }
    }
}

fn rubber_plant(s:&mut MeshStream,f:Frame){
    f.box3(s,0.,0.,0.,0.76,0.09,0.76,TAR,3.);
    f.box3(s,0.,0.09,0.,0.88,0.46,0.88,[0.12,0.17,0.23],3.);
    f.box3(s,0.,0.49,0.,0.91,0.075,0.91,SLATE,3.);
    f.box3(s,0.,0.565,0.,0.8,0.018,0.8,[0.105,0.08,0.07],13.);
    for (i,(x,z,h)) in [(0.,0.,1.85),(-0.16,0.10,1.22),(0.2,-0.06,1.48)].into_iter().enumerate() {
        f.cyl(s,x,0.58,z,0.04,h,[0.26,0.18,0.12],57.,5,0.012,1.);
        for j in 0..13 {
            let k=j as f32/13.;
            let g=f.local(x,0.58+h*(0.52+0.46*k),z,j as f32*2.399+i as f32*1.3,1.);
            let reach=0.38+(j*5%7) as f32*0.036-0.15*k;
            let rise=0.11+0.17*k;
            let a=g.pt(0.,0.,0.);
            let b=g.pt(0.,rise,reach*0.52);
            let c=g.pt(0.,rise*(0.45+k),reach);
            let left=g.pt(-0.127,rise-0.055,reach*0.55);
            let right=g.pt(0.127,rise-0.055,reach*0.55);
            let col=tint([0.12,0.38,0.23],0.66+0.42*k);
            s.tri(a,left,b,col,13.,1.,None);
            s.tri(left,c,b,col,13.,1.,None);
            s.tri(a,b,right,tint(col,1.22),13.,1.,None);
            s.tri(b,c,right,tint(col,1.22),13.,1.,None);
        }
    }
}

#[cfg(test)]
mod tests {
    #[test]
    fn compact_grounded_kit(){
        for a in super::catalogue(){
            let triangles=a.verts.len()/30;
            println!("{} {triangles} tris",a.id);
            assert_eq!(a.verts.len()%30,0);
            assert!((1..=300).contains(&triangles),"{} {triangles}",a.id);
            assert!(a.verts.iter().all(|v|v.is_finite()));
            assert!((a.center[1]-a.bounds[1]*0.5).abs()<0.001);
            assert!(a.bounds.iter().all(|n| *n>0.1 && *n<3.));
        }
    }
}

// Keep the work surface clear. A native district may place a loose arm
// and a matching packet of ammunition here, independently searchable.
fn bench(s:&mut MeshStream,f:Frame){
    for u in [-0.91,0.91] {
        for v in [-0.31,0.31] {
            f.box3(s,u,0.,v,0.09,0.84,0.09,IRON,3.);
            f.box3(s,u,0.06,v,0.11,0.06,0.11,OXIDE,13.);
        }
    }
    f.box3(s,0.,0.22,0.,1.82,0.064,0.66,SLATE,13.);
    f.box3(s,0.,0.69,0.,2.0,0.15,0.73,[0.12,0.29,0.28],13.);
    for u in [-0.59,0.,0.59] {
        f.box3(s,u,0.707,0.367,0.57,0.116,0.034,TEAL,13.);
        f.box3(s,u,0.765,0.389,0.22,0.022,0.024,ZINC,3.);
    }
    f.box3(s,0.,0.84,0.,2.08,0.06,0.8,WOOD,57.);
    f.box3(s,0.,0.9,0.,2.08,0.021,0.8,[0.08,0.15,0.17],3.);
    f.box3(s,0.,0.85,0.401,1.92,0.019,0.005,GOLD,3.);
}

fn ammo(s:&mut MeshStream,f:Frame){
    let olive=[0.19,0.25,0.16];
    f.box3(s,0.,0.,0.,0.44,0.25,0.24,olive,13.);
    f.box3(s,0.,0.25,0.,0.45,0.044,0.256,IRON,13.);
    f.box3(s,0.,0.295,0.,0.18,0.021,0.05,ZINC,3.);
    for x in [-0.17,0.17] {
        f.box3(s,x,0.155,0.124,0.04,0.108,0.017,ZINC,3.);
    }
    f.box3(s,0.,0.085,0.122,0.31,0.022,0.008,GOLD,3.);
    for x in [-0.05,0.,0.05] {
        f.box3(s,x,0.135,0.122,0.022,0.072,0.008,CREAM,3.);
    }
}
