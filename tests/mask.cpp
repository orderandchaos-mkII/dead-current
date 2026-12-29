// The equipped filter is one rigid assembly. Check the rendered vertices
// in both lenses and the arm target between frames, including the refit.
#include "render.hpp"
#include "human-pose.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
using namespace dc;
namespace w=dc::wear;
using G=GarmentRange;
#define CHECK(x) do{if(!(x))throw std::runtime_error(string(__func__)+" line "+std::to_string(__LINE__)+" " #x);}while(false)
float length3(V3 v) {return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);}
V3 local(const WeaponJoint &q,V3 v) {
    const auto d=v-q.origin;
    const auto proj=[&](V3 a){return a.x*d.x+a.y*d.y+a.z*d.z;};
    return {proj(q.x),proj(q.y),proj(q.z)};
}
void timing() {
    for(int stance:{0,1,2})for(float pitch:{-.59f,0.f,.63f}) {
        Actor a{};
        a.hp=maxHealth;
        a.dress(0,{});
        a.pose=stance;
        a.pitch=pitch;
        a.swing.grip=Grip::Fists;
        V3 last{};
        for(int f=1;f<=heaveFrames;++f) {
            a.heave=f;
            const HumanPose pose(a,0,true);
            const auto &h=pose.heave;
            CHECK(h.masked && !HeavePose(f,false).release);
            CHECK((h.release>0)==(f>14 && f<149));
            CHECK(!h.release || (h.reach==1 && h.grasp==1 && h.guardLift==1));
            if(h.release) {
                CHECK(length3(pose.arm(-1).glove-pose.bracingWrist())<.001f);
                CHECK(length3(last-pose.filter.origin)<.08f);
            }
            if(f>=firstHeave && f<=secondHeave+28) {
                CHECK(h.aside==1 && h.release==1);
                CHECK(pose.filter.origin.x<pose.mouth().x-.21f);
            }
            if(f==heaveFrames)CHECK(!h.guardLift && !h.reach && !h.brace && !h.gape);
            last=pose.filter.origin;
        }
    }
}
// Check every actual cartridge vertex on both sides of a live gate.
void doorways(Renderer &r) {
    for(int district:mapSize::rotation) {
        WorldState bits{0,uint8_t(district)};
        const auto &gate=world(bits).doors[0];
        const Vec axis=gate.crosswise?Vec{1,0}:Vec{0,1};
        for(float sign:{1.f,-1.f})for(int stance:{0,1,2}) {
            Actor a{};
            a.hp=maxHealth;
            a.pos=gate-axis*(.61f*sign);
            a.yaw=std::atan2(sign*axis.x,-sign*axis.z);
            a.pose=stance;
            w::Outfit style;
            style.set(w::Mask,w::Furnace);
            a.dress(0,style);
            const auto side=right(a.yaw),forward=front(a.yaw);
            for(int frame:{24,38,65,94,132}) {
                a.heave=frame;
                const HumanPose pose(a,0,true);
                for(int left:{31,19,0}) {
                    bits.doors=1;
                    bits.position(0,left);
                    auto joint=pose.filter;
                    maskPose::clearance(joint,a,a.yaw,bits,pose.heave.release);
                    if(!left && !stance && frame==38)CHECK(length3(joint.origin-pose.filter.origin)<.001f);
                    if(left==31 && !stance && frame==38)CHECK(joint.origin.z<pose.filter.origin.z-.15f);
                    vector<G> seams;
                    r.data.clear();
                    r.human(a,0,a.pos,0,{},1,-1,nullptr,nullptr,false,false,&seams,&bits);
                    int count=0;
                    for(size_t i=0;i<seams.size();++i)if(seams[i].part==G::Respirator) {
                        const auto end=i+1<seams.size()?seams[i+1].begin:r.data.size();
                        for(size_t j=seams[i].begin;j<end;++j) {
                            const auto p=r.data[j].p;
                            auto at=a.pos+side*p.x+forward*p.z;
                            CHECK(!gateContact(bits,0,gate,[&](const Block &leaf){return inside(at,leaf);}));
                            ++count;
                        }
                    }
                    CHECK(count>0);
                }
            }
        }
    }
}
void lenses(Renderer &r,int mask,Item helmet) {
    w::Outfit style;
    style.set(w::Mask,mask,mask && mask<w::Lines?w::Oxide:0);
    style.set(w::Goggles,w::Dock);
    if(!mask)style.set(w::Accessory,w::Radio);
    Actor a{};
    a.hp=maxHealth;
    a.dress(0,style,{helmet,None,None,None});
    a.swing.grip=Grip::Fists;
    CHECK(a.validDress());
    Player p{};
    p.gear.worn[Head-Head]=helmet;
    p.gear.arms[p.gear.active]={Lumen};
    vector<Vertex> seated;
    for(int f:{0,14,15,firstHeave,secondHeave,137,148,149,heaveFrames}) {
        a.heave=f;
        const HumanPose pose(a,0,true);
        const auto &h=pose.heave;
        const bool bare=mask==w::Off;
        const auto skull=WeaponJoint::pose(pose.head,0,-pose.pitch*.78f);
        vector<G> seams;
        r.data.clear();
        r.human(a,0,{2,0},0,{},1,-1,nullptr,nullptr,false,false,&seams);
        vector<Vertex> filter;
        int guard=0,eyes=0;
        float top=-1;
        for(size_t i=0;i<seams.size();++i) {
            const auto end=i+1<seams.size()?seams[i+1].begin:r.data.size();
            for(size_t j=seams[i].begin;j<end;++j) {
                auto v=r.data[j];
                if(seams[i].part==G::Eyewear)++eyes;
                if(seams[i].part==G::Guard) {
                    top=std::max(top,local(skull,v.p).y);
                    ++guard;
                }
                if(seams[i].part!=G::Respirator)continue;
                v.p=local(h.release?pose.filter:skull,v.p);
                if(h.release)CHECK(length3(v.p)<.201f);
                filter.push_back(v);
            }
        }
        CHECK(eyes>0 && (guard>0)==(helmet==Visor));
        if(guard)CHECK((top>.17f)==(h.guardLift==1));
        CHECK(bare==filter.empty());
        if(!f)seated=filter;
        if(!h.release) {
            CHECK(seated.size()==filter.size());
            for(size_t i=0;i<filter.size();++i)CHECK(length3(seated[i].p-filter[i].p)<.0001f);
        } else {
            CHECK(filter.size()>seated.size()); // Includes the inner seal.
            View v;
            v.heave=h;
            r.data.clear();
            r.device(p,v,Swing{p.grip()},{},{},1.47f,{},style);
            CHECK(r.data.size()>filter.size());
            const auto joint=maskPose::view(h);
            for(size_t i=0;i<filter.size();++i) {
                CHECK(length3(joint.at(filter[i].p)-r.data[i].p)<.0001f);
                CHECK(length3(filter[i].c-r.data[i].c)<.0001f);
            }
        }
        CHECK(a.validDress() && a.outfit.codes==style.codes);
    }
}
}
int main() {
    try {
        timing();
        const auto r=std::make_unique<Renderer>();
        doorways(*r);
        for(auto helmet:{dc::None,dc::Visor,dc::Shell})
            for(int mask:{0,1,2,3,4,5,6,w::Classic+1,w::Classic+2,w::Off})lenses(*r,mask,helmet);
        std::cout<<"Mask removal, clear mouth, refit, helmet guard and shared wearer/observer meshes passed\n";
    } catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
}
