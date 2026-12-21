//! An inhabited horizon, in the same world space as the playable streets.
//! Each edge looks inwards. Its local X runs along the boundary, negative Z
//! goes away from the player. Only the wall belongs to the playable space.
use super::{
    draw_boat, draw_dock_crane_at, draw_power_pylon, draw_shipping_container_stack_at, draw_smokestack,
    draw_tank_farm, draw_watchtower, hash_u, perimeter, DISTANT,
};
use crate::catalogue::{palette::*, tint};
use crate::landmarks::bar;
use crate::mesh_builder::{Frame, MeshStream};
use crate::model::Scene;
use crate::wfc_solver::SolvedScene;
use std::f32::consts::{FRAC_PI_2, PI, TAU};

#[path = "architecture.rs"]
mod architecture;
#[path = "forest.rs"]
mod forest;
#[path = "harbour.rs"]
mod harbour;

type Colour = [f32; 3];

#[derive(Clone, Copy, PartialEq)]
enum District {
    Rail,
    Port,
    City,
    Country,
}

#[derive(Clone, Copy, PartialEq)]
enum Side {
    North,
    East,
    South,
    West,
}

struct Edge<'a> {
    origin: Frame,
    length: f32,
    yaw: f32,
    side: Side,
    district: District,
    world: &'a SolvedScene,
    seed: u32,
}

impl Edge<'_> {
    fn at(&self, u: f32, set_back: f32, y: f32) -> Frame {
        self.origin.local(u, y, -set_back, 0., DISTANT)
    }

    fn ground(&self, u: f32, set_back: f32) -> f32 {
        let [x, _, z] = self.origin.pt(u, 0., -set_back);
        self.world.terrain.macro_height(x, z)
    }

    fn land(&self, u: f32, set_back: f32) -> Frame {
        self.at(u, set_back, self.ground(u, set_back))
    }

    fn wet(&self, u: f32) -> bool {
        // A narrow river can leave the board on either axis. Sample at
        // the actual wall, not the bounding box of the water polygon.
        let [x, _, z] = self.origin.pt(u, 0., 0.);
        self.world.terrain.is_underwater(x, z)
    }

    fn woodland(&self) -> bool {
        match self.district {
            District::Country => true,
            District::Rail => self.side == Side::West,
            District::City => self.side == Side::South,
            District::Port => false,
        }
    }

    fn spans(&self) -> Vec<(f32, f32, bool)> {
        let n = (self.length / 2.).ceil() as usize;
        let step = self.length / n as f32;
        let mut start = -self.length * 0.5;
        let mut water = self.wet(start + step * 0.5);
        let mut out = Vec::new();
        for i in 1..n {
            let u = -self.length * 0.5 + step * i as f32;
            let next = self.wet(u + step * 0.5);
            if water != next {
                out.push((start, u, water));
                start = u;
                water = next;
            }
        }
        out.push((start, self.length * 0.5, water));
        out
    }

    // Capped masonry with a horizontal stripe, joined to the
    // same 3.2 m obstruction as the game. Wet sections use a lock boom.
    fn wall(&self, s: &mut MeshStream, a: f32, b: f32, wet: bool) {
        let count = ((b - a) / 8.).ceil() as usize;
        let width = (b - a) / count as f32;
        let (wall, stripe) = match self.district {
            District::Rail => (SMOKE, OCHRE),
            District::City => (CLAY, BRINE),
            District::Port => (BRINE, OXIDE),
            District::Country => (ZINC, MOSS),
        };
        for i in 0..count {
            let u = a + (i as f32 + 0.5) * width;
            let [x, _, z] = self.origin.pt(u, 0., 0.);
            let h = if wet {
                0.
            } else {
                self.world.terrain.surface(&self.world.road_network, x, z)
            };
            let f = self.at(u, 0., h);
            if wet {
                f.box3(s, 0., -0.32, 0., width + 0.04, 0.87, 0.67, TAR, 3.);
                f.box3(s, 0., 0.55, 0., width + 0.04, 0.22, 0.62, OXIDE, 3.);
                for j in [0.94, 1.65, 2.36, 3.03] {
                    f.box3(s, 0., j, 0., width, 0.085, 0.10, IRON, 3.);
                }
                f.box3(s, -width * 0.5, -0.62, 0., 0.51, 3.83, 0.51, SLATE, 3.);
                if i % 3 == 0 {
                    f.box3(
                        s,
                        -width * 0.5,
                        3.21,
                        0.,
                        0.36,
                        0.35,
                        0.36,
                        if i % 2 == 0 { ROSE } else { MINT },
                        74.,
                    );
                }
                continue;
            }
            let brick = self.district == District::City;
            f.box3(
                s,
                0.,
                -1.55,
                0.,
                width + 0.015,
                4.52,
                0.53,
                tint(wall, 0.84),
                if brick { 58. } else { 55. },
            );
            f.box3(s, 0., 2.97, 0., width + 0.02, 0.21, 0.67, SLATE, 13.);
            f.box3(s, -width * 0.5, -1.5, 0., 0.45, 4.73, 0.70, SMOKE, 55.);
            if self.district != District::Country {
                f.box3(s, 0., 1.95, 0.28, width - 0.4, 0.39, 0.035, stripe, 3.);
                if i % 4 == 1 {
                    f.box3(s, -width * 0.5, 2.69, 0.35, 1.22, 0.36, 0.16, INK, 3.);
                    f.box3(
                        s,
                        -width * 0.5,
                        2.75,
                        0.44,
                        1.06,
                        0.11,
                        0.04,
                        if brick { MINT } else { GOLD },
                        74.,
                    );
                }
            }
        }
    }
}

fn district(scene: &Scene, world: &SolvedScene) -> District {
    match scene.name.as_str() {
        "switchyard" => District::Rail,
        "meridian-ward" | "meridian" => District::City,
        "breakwater" | "breakwater-docks" => District::Port,
        _ => {
            let count = world.buildings.len();
            let works = world.buildings.iter().filter(|b| b.spec.industrial).count();
            let town = world
                .buildings
                .iter()
                .filter(|b| b.spec.shopfront || b.style.max_floors >= 3)
                .count();
            if world
                .road_network
                .closed_zones
                .iter()
                .any(|z| z.gt.id == "dock_apron")
            {
                District::Port
            } else if works >= 2 && works * 3 >= count {
                District::Rail
            } else if town >= 3 && town * 3 >= count {
                District::City
            } else {
                District::Country
            }
        }
    }
}

pub fn build_outskirts(s: &mut MeshStream, scene: &Scene, world: &SolvedScene) {
    if world.buildings.is_empty() && world.road_network.roads.is_empty() {
        return;
    }
    let [x0, z0, x1, z1] = perimeter(world);
    let (cx, cz) = ((x0 + x1) * 0.5, (z0 + z1) * 0.5);
    let district = district(scene, world);
    for (side, x, z, yaw, length) in [
        (Side::North, cx, z0, 0., x1 - x0),
        (Side::East, x1, cz, -FRAC_PI_2, z1 - z0),
        (Side::South, cx, z1, PI, x1 - x0),
        (Side::West, x0, cz, FRAC_PI_2, z1 - z0),
    ] {
        let edge = Edge {
            origin: Frame::new(x, 0., z, yaw, 1.),
            length,
            yaw,
            side,
            district,
            world,
            seed: hash_u((scene.seed ^ (side as u32 * 197)) as i32),
        };
        let spans = edge.spans();
        for &(a, b, wet) in &spans {
            edge.wall(s, a, b, wet);
        }
        let first = s.verts.len();
        for (a, b, wet) in spans {
            if wet {
                harbour::channel(s, &edge, a, b);
            } else {
                architecture::street(s, &edge, a, b);
            }
        }
        if district == District::Rail && side == Side::South {
            architecture::viaduct(s, &edge);
        }
        // Round the corners with a continuation of the canopy rather
        // than letting two independent rows end at right angles.
        for i in 0..7 {
            let u = length * 0.5 + 4. + i as f32 * 4.;
            let d = 8. + (hash_u(i + side as i32 * 23) % 23) as f32;
            forest::plant(
                s,
                &edge,
                u,
                d,
                12. + d * 0.33,
                hash_u(edge.seed.wrapping_add(i as u32) as i32),
            );
        }
        // Some reused ship and tower components have their own Studio
        // layers. Keep the entire skyline out of game lamps and collision.
        for v in &mut s.verts[first..] {
            v.layer = DISTANT;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::examples::Plan;
    use crate::wfc_solver::solve_scene;

    #[test]
    fn harbour_follows_the_water_on_all_four_edges() {
        for yaw in [0., FRAC_PI_2, PI, -FRAC_PI_2] {
            let mut p = Plan(Scene::default());
            let (sin, cos) = yaw.sin_cos();
            let pt = |x: f32, z: f32| [x * cos + z * sin, z * cos - x * sin];
            p.ground(
                "road_tarmac",
                crate::streets::STREET,
                &[pt(-74., 0.), pt(74., 0.)],
            );
            p.ground(
                "water_canal",
                0.,
                &[pt(-62., 15.), pt(62., 15.), pt(62., 90.), pt(-62., 90.)],
            );
            let world = solve_scene(&p.0);
            let [west, north, east, south] = perimeter(&world);
            let mut s = MeshStream::with_capacity(0);
            build_outskirts(&mut s, &p.0, &world);
            let mut beacons = 0;
            let mut bridge = false;
            for v in &s.verts {
                assert_eq!(v.layer, DISTANT);
                let [x, y, z] = v.pos;
                assert!(
                    x <= west + 0.55 || x >= east - 0.55 || z <= north + 0.55 || z >= south - 0.55,
                    "Intrusion at {:?}, shore yaw {yaw}",
                    v.pos
                );
                let offshore = x * sin + z * cos;
                if offshore > 47. && y > 40. && v.mat == 74. {
                    bridge = true;
                }
                if offshore > 36. && y > 8. && v.mat == 74. {
                    beacons += 1;
                }
            }
            assert!(bridge && beacons > 12, "Empty harbour facing {yaw}");
        }
    }

    #[test]
    fn a_blank_plan_has_no_scenery() {
        let mut s = MeshStream::with_capacity(0);
        let plan = Scene::default();
        build_outskirts(&mut s, &plan, &solve_scene(&plan));
        assert!(s.verts.is_empty());
    }
}
