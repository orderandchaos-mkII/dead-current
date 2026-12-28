//! Unpowered lifts. A single solid riser passes through every storey.
//! The plane of the door and its clear apron share the same orientation.
//! Stairs always provide the route. There is no call prompt or moving car.
use crate::{
    footprint::{Rect, FLOOR},
    mesh_builder::{Frame, MeshStream},
    wfc_solver::SolvedBuilding,
};
use glam::{vec2, Vec2};

#[derive(Debug, Clone, Copy, PartialEq)]
pub enum Kind {
    Passenger,
    Hospital,
    Trolley,
    Goods,
    Service,
    Dumbwaiter,
}

#[derive(Debug, Clone, Copy)]
pub struct Lift {
    pub kind: Kind,
    pub shaft: Rect,
    pub lobby: Rect,
    pub door: f32,
}

impl Lift {
    #[rustfmt::skip]
    pub fn for_building(b:&SolvedBuilding)->Option<Self>{
        use Kind::*;
        // From the NW corner. The front faces south, east, north or west.
        let (kind,x,z,q)=match b.occupant?.address {
            "H-A09" => (Passenger, 6.00, 8.00, 3),
            "H-B01" => (Hospital, 12.00, 10.25, 3),
            "H-B02" => (Passenger, 10.25, 3.50, 0),
            "H-B03" => (Passenger, 13.25, 21.00, 2),
            "H-B05" => (Dumbwaiter, 9.00, 9.00, 0),
            "H-B10" => (Passenger, 12.25, 15.00, 2),
            "H-B12" => (Trolley, 3.10, 5.90, 1),
            "H-B13" => (Goods, 3.25, 17.85, 1),
            "H-B15" => (Passenger, 6.50, 7.75, 1),
            "H-C01" => (Service, 12.75, 20.50, 2),
            "H-C03" => (Service, 11.50, 9.75, 0),
            "H-C07" => (Passenger, 3.00, 20.75, 1),
            "H-C10" => (Goods, 12.00, 12.00, 0),
            "H-D01" => (Goods, 15.00, 12.00, 1),
            "H-D02" => (Passenger, 9.50, 3.50, 3),
            "H-D06" => (Passenger, 14.75, 9.00, 2),
            "H-D10" => (Dumbwaiter, 7.75, 5.50, 0),
            "H-D14" => (Goods, 8.75, 17.75, 2),
            "H-E11" => (Passenger, 6.00, 11.75, 1),
            "H-E12" => (Passenger, 11.75, 15.00, 2),
            "H-F05" => (Goods, 12.50, 9.00, 1),
            "H-F12" => (Passenger, 21.75, 21.75, 2),
            "H-F14" => (Passenger, 3.50, 12.25, 1),
            "P-B05" => (Trolley, 3.65, 6.30, 1),
            "P-F01" => (Service, 23.75, 5.00, 3),
            "P-G01" => (Dumbwaiter, 21.50, 13.50, 3),
            "P-H07" => (Service, 5.25, 3.00, 0),
            _=>return None
        };
        // Structural width and depth, depth of the landing, clear opening.
        let (w,d,front,door):(f32,f32,f32,f32)=match kind {
            Passenger=>(2.20,2.35,1.90,1.05),
            Hospital=>(2.76,2.40,2.25,1.40),
            Trolley=>(2.45,3.28,2.96,1.40),
            Goods=>(2.71,3.53,2.75,1.50),
            Service=>(2.18,2.45,1.96,1.16),
            Dumbwaiter=>(1.20,1.22,1.42,0.68)
        };
        let n=[Vec2::Y,Vec2::X,-Vec2::Y,-Vec2::X][q];
        let p=vec2(b.bounds.x0+x,b.bounds.z0+z);
        Some(Self{kind,door,shaft:Rect::aligned(p,n,vec2(w,d)*0.5),
            lobby:Rect::aligned(p+n*((d+front)*0.5),n,vec2(w.min(2.1),front)*0.5)})
    }
    pub fn build(&self, s: &mut MeshStream, levels: u32, h: f32, accent: [f32; 3]) {
        use crate::catalogue::palette::{INK, IRON, ZINC};
        let r = self.shaft;
        let (w, d) = (r.half.x * 2., r.half.y * 2.);
        let hatch = self.kind == Kind::Dumbwaiter;
        let heavy = matches!(self.kind, Kind::Service | Kind::Goods);
        let door = self.door;
        let sill = if hatch { 0.86 } else { 0. };
        let height = if hatch {
            0.83
        } else if heavy {
            2.41
        } else {
            2.16
        };
        let trim = if heavy { [0.85, 0.51, 0.17] } else { accent };
        let shaft = if heavy {
            [0.29, 0.34, 0.37]
        } else {
            [0.48, 0.50, 0.53]
        };
        for level in 0..levels {
            let base = if level == 0 { FLOOR } else { h * level as f32 };
            let ceiling = (level + 1) as f32 * h - base;
            let p = r.c + r.front * (r.half.y - 0.09);
            let layer = if level == 0 { 1. } else { 2. };
            let f = Frame::new(p.x, base, p.y, r.front.x.atan2(r.front.y), layer);
            f.box3(
                s,
                0.,
                0.,
                -(d - 0.09) * 0.5,
                w,
                ceiling,
                d - 0.09,
                shaft,
                55.,
            );
            f.box3(
                s,
                0.,
                sill,
                0.012,
                door + 0.15,
                height + 0.09,
                0.04,
                INK,
                3.,
            );
            f.box3(s, 0., sill, 0.044, door + 0.19, 0.042, 0.09, ZINC, 3.);
            for sign in [-1., 1.] {
                let edge = sign * (door * 0.5 + 0.092);
                f.box3(s, edge, sill, 0.038, 0.07, height + 0.11, 0.085, trim, 3.);
                let dye = if sign < 0. {
                    [0.38, 0.44, 0.50]
                } else {
                    [0.34, 0.39, 0.45]
                };
                if hatch || heavy {
                    f.box3(
                        s,
                        0.,
                        sill + height * (0.25 + sign * 0.25) + 0.022,
                        0.042,
                        door,
                        height * 0.5 - 0.042,
                        0.032,
                        dye,
                        3.,
                    );
                    f.box3(
                        s,
                        0.,
                        sill + height * 0.5 + sign * 0.11,
                        0.071,
                        door * 0.44,
                        0.05,
                        0.04,
                        IRON,
                        3.,
                    );
                } else {
                    f.box3(
                        s,
                        sign * (door * 0.25 + 0.006),
                        sill + 0.046,
                        0.042,
                        door * 0.5 - 0.014,
                        height - 0.049,
                        0.032,
                        dye,
                        3.,
                    );
                    f.box3(
                        s,
                        sign * door * 0.25,
                        0.075,
                        0.063,
                        door * 0.5 - 0.018,
                        0.224,
                        0.018,
                        IRON,
                        3.,
                    );
                }
                f.box3(
                    s,
                    sign * (w * 0.5 - 0.055),
                    0.,
                    -d * 0.5 + 0.014,
                    0.125,
                    0.18,
                    d - 0.024,
                    IRON,
                    3.,
                );
            }
            // Disconnected call plate, shutter lock and painted storey tab.
            let x = door * 0.5 + if hatch { 0.19 } else { 0.26 };
            f.box3(s, x, 1.01, 0.021, 0.115, 0.31, 0.056, IRON, 3.);
            for j in 0..2 {
                f.box3(
                    s,
                    x,
                    1.08 + j as f32 * 0.12,
                    0.057,
                    0.067,
                    0.054,
                    0.021,
                    ZINC,
                    3.,
                );
            }
            let y = sill + height + 0.14;
            f.box3(s, 0., y, 0.025, 0.56, 0.255, 0.057, INK, 3.);
            super::finish::lettering(
                s,
                f,
                layer,
                &format!("0{level}"),
                y + 0.128,
                0.058,
                0.024,
                [0.81, 0.77, 0.6],
            );
            let band = if hatch { 0.11 } else { 0.145 };
            let y = sill + height * 0.48;
            let sticker = |s: &mut MeshStream, l: f32, r: f32, z: f32, color| {
                let mark = |x: f32, v: f32| f.pt(x, y + v + x * 0.165, z);
                s.quad(
                    mark(l, 0.),
                    mark(r, 0.),
                    mark(r, band),
                    mark(l, band),
                    color,
                    3.,
                    layer,
                    None,
                )
            };
            let half = door * 0.5 + 0.095;
            sticker(s, -half, half, 0.098, [0.86, 0.58, 0.19]);
            let mut x = -half + 0.055;
            while x + 0.085 < half {
                sticker(s, x, x + 0.085, 0.103, INK);
                x += 0.215;
            }
        }
    }
}
