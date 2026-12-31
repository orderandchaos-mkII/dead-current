#pragma once
#include "sculpt.hpp"
#include "visitor-pose.hpp"

namespace dc {
// All time and trajectories come from the raid. Append to the existing solid,
// actor, additive and translucent batches so the effects add no render target.
struct EncounterFx {
    Renderer &r;
    const Game &g;
    const View &view;
    Vec eye;
    struct Glow { V3 center; float radius; Color tint; };
    array<Glow,96> glow;
    size_t used = 0;
    static constexpr Color acid{.702f,1,.075f}, electric{.845f,.179f,1}, pearl{1,.91f,.501f};
    static constexpr V3 up{0,1,0};
    EncounterFx(Renderer &out, const Game &game, const View &v, Vec camera)
        : r(out), g(game), view(v), eye(camera) {}
    static V3 at(Vec p,float y) { return {p.x,y,p.z}; }
    V3 floor(Vec p,float y=0) const {
        return at(p,y+elevation(p,g.bits)+(room(p,g.bits)<0 ? .011f : .041f));
    }
    static V3 radial(float angle) { return {std::cos(angle),0,std::sin(angle)}; }
    static float cycle(float t) { return t-std::floor(t); }
    float flash(int left) const {
        float u=clamp(left/42.f,0.f,1.f);
        return (view.lightning ? 1.f : .13f)*u*u;
    }
    void light(V3 p,float radius,Color c) {
        if (used<glow.size()) glow[used++]={p,radius,c};
    }
    template<class Haze> void halos(Haze haze) const {
        for (size_t i=0; i<used; ++i) {
            const auto &a=glow[i];
            haze(a.center.x,a.center.y,a.center.z,a.radius,a.tint);
        }
    }
    static_assert(std::tuple_size<decltype(g.beacons)>::value==12); // scene.frag fogVolumes
    array<float,48> fields;
    int fieldSize=0;
    void fogInputs(const Renderer::SceneInputs &inputs) const {
        glUniform1i(inputs.fogCount,fieldSize/4);
        if(fieldSize)glUniform4fv(inputs.fogVolumes,fieldSize/4,fields.data());
    }
    void prepare() {
        fieldSize=0;
        if (r.encounterRound!=g.round || g.time<r.encounterFrame || view.menu) r.tellEnd.fill(0);
        r.encounterRound=g.round;
        r.encounterFrame=g.time;
        if (view.menu) {
            r.sceneUniforms([&](const auto &inputs){fogInputs(inputs);});
            return;
        }
        // A remote client receives the visible pose flag, never an AI target.
        // Start its clock on the leading edge if no local deadline is present.
        for (int j=clients; j<actors; ++j) {
            auto &a=g.a[j];
            if (a.hp<=0 || a.faction!=2 || a.named() || a.leap || !(a.look&4)) {
                r.tellEnd[j]=0;
                continue;
            }
            const int ticks=tellTicks[hollow(a)];
            int release=g.bots[j].release;
            if (release>g.time && release<=g.time+ticks) r.tellEnd[j]=release;
            else if (a.action()==Gesture::Coil)
                r.tellEnd[j]=g.time+int((1-a.progress())*ticks+.5f);
            else if (!r.tellEnd[j]) r.tellEnd[j]=g.time+ticks;
        }
        for (auto &s:g.beacons) {
            int left=s.until-g.time;
            if (left<=0 || s.kind!=FogCapsule) continue;
            fields[fieldSize++]=s.pos.x;
            fields[fieldSize++]=s.floor(g.bits)+1.245f;
            fields[fieldSize++]=s.pos.z;
            // A signed radius carries the ceiling flag without another uniform.
            fields[fieldSize++]=(s.confined(g.bits)?-4.5f:4.5f)*clamp(std::min(600-left,left)/30.f,.08f,1.f);
        }
        r.sceneUniforms([&](const auto &inputs){fogInputs(inputs);});
    }

    // Local lightning and fluid trails have deterministic, tapered bends.
    void fork(V3 a,V3 b,Color c,float width,float phase) {
        const int count=view.quality ? 7 : 4;
        V3 last=a;
        for (int i=1; i<=count; ++i) {
            float u=float(i)/count, f=std::sin(pi*u);
            V3 jitter{std::sin(phase+27*u),std::cos(phase-33*u),std::sin(phase+18*u)};
            V3 next=a*(1-u)+b*u+jitter*(f*.091f);
            r.beam(last,next,width*(1.14f-.5f*u),c,1);
            last=next;
        }
    }
    void signal(const Actor &a,int id) {
        float charge=clamp(1.f-(r.tellEnd[id]-g.time)/float(tellTicks[hollow(a)]),0.f,1.f);
        signalAt(a,g.time,charge,g.bots[id].trapped>g.time);
    }
    // The archive uses the actual recording cursor in place of the raid
    // deadline. Neither the actor list nor the live encounter clock changes.
    void signalAt(const Actor &a,int frame,float u,bool bound) {
        const auto kind=hollow(a);
        const float t=frame*tick;
        const Vec p=a.view();
        const auto rig=HollowRagdoll::Gait(a,t).frame;
        auto cast=[](Ragdoll::Point v) {return V3{v.x,v.y,v.z};};
        const V3 side=cast(rig.side), f=cast(rig.facing), center=cast(rig.center);
        const bool near=view.quality && dist(eye,p)<20;
        const V3 base=up*a.floor(g.bits);
        auto here=[&](float x,float y,float z){return center+side*x+cast(rig.up)*y+f*z;};
        auto polar=[&](float a,float length,float depth){
            return here(length*std::cos(a),length*std::sin(a),depth);
        };
        if (a.look&2) {
            // A disoriented animal throws off pale static. Only show a
            // binding filament when the simulation confirms a trap.
            for (int i=0; i<7; ++i) {
                float theta=i*2*pi/7+t*2;
                V3 point=polar(theta,.736f,.195f);
                r.beam(point,point+side*.047f+up*.057f,.016f,pearl,1);
            }
            if (!bound) return;
            V3 prev=at(p,.11f)+radial(0)*1.03f;
            for (int i=1; i<=18; ++i) {
                float angle=i*pi/6;
                V3 next=at(p,.11f+i*.021f)+radial(angle)*(1.03f-.116f*std::sin(angle*3.5f));
                r.beam(prev,next,.012f,blue*.68f,1);
                prev=next;
            }
            return;
        }
        if (kind==Rasp && (a.look&1)) {
            for (int j=0; j<8; ++j) {
                V3 start=polar(j*pi*.25f,.652f,.02f);
                r.beam(start,start+f*(-.67f-.25f*std::sin(j+t*9)),.015f,pink,1);
            }
            light(center+base,1.34f,pink*.27f);
            return;
        }
        if (!(a.look&4)) return;
        V3 core=here(0,0,.171f);
        Color tint=kind==Rasp ? pink : kind==Venin ? acid : kind==Halo ? electric : pearl;
        light(core+base,.68f+.67f*u,tint*(.14f+.33f*u));
        if (kind==Rasp) {
            // Each inward tooth locks just before the lunge.
            for (int i=0; i<8; ++i) {
                float a=i*pi*.25f+(1-u)*.83f;
                Sculpt{r}.section(polar(a,.39f,.16f),polar(a+.14f,.24f-.17f*u,.33f),
                                  .032f,.004f,1,pink,4,0,1);
            }
        } else if (kind==Venin) {
            // When the sacs split the player can see daylight between
            // the teeth. Bit zero is replicated for the whole wind-up.
            const bool split=a.look&1;
            const float spread=split ? .21f+.37f*rise(u*1.52f) : 0;
            for (float sign : {-1.f,1.f}) {
                V3 prev=here(.61f*sign,-.323f,.163f);
                for (int i=1;i<=5;++i) {
                    float k=i*.2f;
                    V3 next=here(((1-k)*.61f+spread*k)*sign,-.323f*(1-k)+.086f*std::sin(k*pi),.243f);
                    r.beam(prev,next,.014f+.014f*u,acid,1);
                    prev=next;
                }
                float drip=cycle(t*1.6f+.32f*sign);
                r.organ(here((.14f+spread)*sign,-drip*.44f,.24f),{.021f,.044f,.021f},acid,1,4);
                if (split) {
                    const V3 sac=here(spread*sign,0,.34f);
                    const V3 tip=here((spread+.078f)*sign,-.255f,.55f+.14f*u);
                    const float size=.077f+.118f*u;
                    Sculpt{r}.section(sac,tip,.091f,.005f,1,acid,6,0,1);
                    r.organ(sac,{size,size,size},acid,1,near?7:5);
                    r.organ(sac+f*(.8f*size),{size*.58f,size*.58f,size*.55f},white,1,4);
                    light(sac+base,.65f,acid*.27f);
                }
            }
            if (split) return;
        } else if (kind==Halo) {
            for (float sign : {-1.f,1.f}) {
                V3 tip=here(.119f*sign,1.414f,.055f);
                V3 node=here(.44f*sign,.311f,.213f);
                fork(tip,node,electric,.019f,sign*3+frame/5);
                fork(node,core,orange,.016f,sign*7+frame/4);
                if (near) light(tip+base,.452f,electric*.35f);
            }
        } else {
            for (int i=0; i<5; ++i) {
                float x=(i-2)*.081f;
                float drip=cycle(t*.92f+i*.401f);
                V3 mouth=here(x,-.73f,.272f);
                V3 drop=here(x,-.73f-drip*.533f,.27f);
                r.beam(mouth,mouth*(drip)+core*(1-drip),.012f,pearl,1);
                r.organ(drop,{.022f,.047f,.022f},pearl,1,4);
            }
        }
        if (kind!=Rasp) {
            float charge=.047f+u*(kind==Canker?.202f:.157f);
            r.organ(core,{charge,charge,charge},tint,1,near?7:5);
            r.organ(core+f*(.8f*charge),{charge*.57f,charge*.57f,charge*.54f},white,1,4);
        }
    }

    void equipment(const Beacon &s) {
        const int left=s.until-g.time;
        if (left<=0 || dist(s.pos,eye)>42) return;
        const V3 c=floor(s.pos)+V3{0,s.deck,0};
        const bool near=view.quality && dist(eye,s.pos)<13;
        Sculpt cast{r};
        auto box=[&](float x,float y,float z,float w,float h,float d,Color tint,float m=13) {
            r.box(c.x+x,c.y+y,c.z+z,w,h,d,tint,m);
        };
        if (s.kind==EchoLure) {
            // Salvaged tape deck with a sprung aerial and dual reels.
            box(0,0,0,.419f,.219f,.224f,ink);
            box(0,.049f,0,.429f,.136f,.233f,{.18f,.34f,.347f});
            box(-.079f,.092f,0,.213f,.066f,.246f,ink);
            if (near) {
                for (float sign: {-1.f,1.f}) {
                    for (float x:{-.124f,-.039f})
                        cast.section(c+V3{x,.127f,.118f*sign},c+V3{x,.127f,.13f*sign},.024f,.024f,1,pearl,6,2);
                    for (int k=0;k<4;k++) box(.107f,.068f+k*.027f,.119f*sign,.122f,.013f,.013f,ink);
                }
                r.beam(c+V3{-.13f,.22f,0},c+V3{-.13f,.28f,0},.012f,steel);
                r.beam(c+V3{.06f,.22f,0},c+V3{.06f,.28f,0},.012f,steel);
                box(-.035f,.271f,0,.203f,.017f,.026f,steel);
            }
            V3 aerial=c+V3{.261f,.54f,0};
            r.beam(c+V3{.151f,.207f,0},aerial,.011f,gray);
            float age=((480-left)%96)/96.f;
            r.organ(aerial,{.031f,.039f,.031f},pink,1,5);
            light(aerial,.17f+.56f*(1-age),pink*(.18f+.32f*(1-age)));
            box(0,.216f,.084f,.302f,.011f,.033f,blue,1);
            for (int i=0;i<2;++i) {
                float u=age*1.85f-i*.21f;
                if (u<0 || u>=1) continue;
                for (int k=0;k<18;++k) {
                    float theta=k*pi/9;
                    auto pt=[&](float a){return c+up*(.167f+.07f*u)+radial(a)*(.249f+u*1.317f);};
                    r.beam(pt(theta),pt(theta+.258f),.009f,blue*(1-u),1);
                }
            }
        } else if (s.kind==TanglePad) {
            cast.section(c,c+up*.069f,.357f,.301f,1,ink,8,2);
            cast.section(c+up*.07f,c+up*.094f,.223f,.191f,1,steel,8,2);
            cast.section(c+up*.094f,c+up*.108f,.116f,.116f,1,pink,8,2,1);
            for (int i=0;i<8;++i) {
                V3 dir=radial(i*pi/4);
                V3 hinge=c+dir*.304f+up*.076f, tip=c+dir*.412f+up*.141f;
                cast.section(hinge,tip,.049f,.024f,1,i%2 ? rust : gold,4,2);
                if (near) {
                    r.beam(tip,c+dir*.347f+up*.184f,.013f,steel);
                    r.beam(hinge,c+radial((i+1)*pi/4)*.304f+up*.076f,.012f,blue,1);
                }
            }
            light(c+up*.112f,.317f,pink*.24f);
        } else if (s.kind==FogCapsule) {
            cast.section(c,c+up*.255f,.107f,.094f,1,ink,8,2);
            cast.section(c+up*.044f,c+up*.179f,.109f,.101f,1,steel,8);
            cast.section(c+up*.172f,c+up*.197f,.104f,.104f,1,mint,8,0,1);
            for (float y : {.229f,.267f}) cast.section(c+up*y,c+up*(y+.016f),.112f,.11f,1,gray,8,2);
            light(c+up*.198f,.45f,mint*.31f);
        } else if (s.kind==FlareBulb) {
            const float power=flash(left);
            V3 bulb=c+up*.205f;
            cast.section(c,c+up*.14f,.128f,.086f,1,steel,6,2);
            r.organ(bulb,{.131f,.156f,.131f},white,1,6);
            light(bulb,.54f+1.72f*power,white*(.29f+.67f*power));
            if (near)
                for (int j=0;j<10;++j) {
                    float u=1-left/42.f;
                    V3 spark=bulb+radial(j*2.4f)*(.169f+u*.69f)+up*(u*(1-u)*(1.51f+.53f*std::sin(j)));
                    r.beam(spark,spark+up*.033f,.009f,pearl*power,1);
                }
        }
    }

#include "attack-fx.inc"
    void projectile(const Bolt &b) {
        Vec pos=b.impact?b.end:b.pos(g.time);
        if(dist(pos,eye)>48)return;
        bool near=fine(pos),goo=b.kind==Canker,halo=b.kind==Halo;
        if(!b.impact) {
            V3 center=at(pos,b.height(g.time));
            float before=g.time-.65f;
            V3 dir=Sculpt::unit(center-at(b.pos(before),b.height(before)));
            float size=goo?.159f:halo?.083f:.061f;
            if(halo) {
                r.organ(center,{size,size,size},white,1,near?7:5);
                return;
            }
            // A dark outer barb or clotted mass under the emissive wake.
            Sculpt mesh{r};
            const Color membrane=goo?Color{.269f,.166f,.039f}:Color{.188f,.37f,.028f};
            mesh.section(center-dir*size*2.52f,center,.018f,size,1,membrane,near?9:5);
            mesh.section(center,center+dir*size*(goo?1.28f:2.97f),size,.009f,1,goo?pearl:acid,near?9:5,1);
            if(goo || near)for(int i=0;i<6;i++) {
                float u=i/6.f;
                V3 offset=radial(i*2.39f+seconds()*4)*size*.59f+up*(size*(u-.5f));
                float w=size*(.58f-.26f*u);
                r.organ(center+offset-dir*(u*2.07f*size),{w,w,w},i%2?membrane:goo?pearl:acid,i%2?0:1,4);
            }
            return;
        }
        int age=g.time-b.impact;
        if(goo && age<290 && near) {
            for(int i=0;i<8;i++) {
                float u=cycle(.025f*age+i*.833f);
                Vec pt=b.end+flat(radial(i*2.43f))*(.42f+i*.247f);
                if(!clear(b.end,pt,g.bits))continue;
                V3 pop=floor(pt,.068f*u);
                float w=.058f*u+.028f;
                r.organ(pop,{w,w,w},pearl*.89f,1,4);
            }
        }
        if(halo || age<0 || age>=32)return;
        float u=age/32.f;
        for(int i=0;i<(near?14:7);i++) {
            V3 ray=radial(i*2.39f)*(.51f+.28f*std::sin(i*11.f));
            V3 motion=ray*(goo?3.38f:1.4f)+up*(1.9f+.59f*std::cos(i));
            V3 next=at(pos,b.h)+motion*u+up*(-2.56f*u*u);
            if(next.y<elevation(flat(next),g.bits) || !clear(pos,flat(next),g.bits))continue;
            float w=(goo?.073f:.034f)*(1-u);
            r.organ(next,{w,w*1.61f,w},goo?pearl:acid,1,4);
        }
    }
    void worldObjects() {
        if(g.bags.active())luggageDebris(false);
        for (auto &s:g.beacons) equipment(s);
        for (auto &bolt:g.bolts) if (bolt.live(g.time)) projectile(bolt);
    }

    void pools() {
        constexpr float radius=poolRadius;
        for (size_t i=0; i<g.bolts.size(); ++i) {
            const Bolt &b=g.bolts[i];
            if (b.kind!=Canker || !b.impact || !b.live(g.time) || dist(eye,b.end)>48) continue;
            float fade=clamp((300-g.time+b.impact)/23.f,.15f,1.f);
            // Like the hazard check, stop at walls and closed doors. The
            // half-metre visibility grid is static until a door moves.
            auto &mask=r.slick[i];
            int ox=int(std::round(b.end.x*2))-6, oz=int(std::round(b.end.z*2))-6;
            if (!mask.ready || mask.bits.doors!=g.bits.doors || mask.bits.unlatched!=g.bits.unlatched ||
                mask.bits.rails!=g.bits.rails || mask.bits.district!=g.bits.district ||
                mask.end.x!=b.end.x || mask.end.z!=b.end.z) {
                mask.end=b.end;
                mask.bits=g.bits;
                mask.ready=mask.whole=true;
                for (int z=0; z<=12; ++z) {
                    mask.rows[z]=0;
                    for (int x=0; x<=12; ++x) {
                        Vec p={(ox+x)*.5f,(oz+z)*.5f};
                        if (clear(b.end,p,g.bits)) mask.rows[z]|=1<<x;
                        else mask.whole=false;
                    }
                }
            }
            // Match the baked two-metre heightfield and its diagonal in
            // the open. Subdivide only the obstructed pools.
            int step=mask.whole ? 4 : 1;
            int x0=mask.whole ? int(std::floor((b.end.x-radius)*.5f))*4 : ox;
            int z0=mask.whole ? int(std::floor((b.end.z-radius)*.5f))*4 : oz;
            auto corner=[&](int x,int z) {
                Vec pt={x*.5f,z*.5f};
                bool wet=mask.whole || (mask.rows[z-oz] & (1<<(x-ox)));
                return Vertex{floor(pt,.009f),pearl,{(pt.x-b.end.x)/radius,(pt.z-b.end.z)/radius,wet?fade:0.f},16};
            };
            for (int z=z0; z*.5f<b.end.z+radius; z+=step)
                for (int x=x0; x*.5f<b.end.x+radius; x+=step) {
                    auto a=corner(x,z), b0=corner(x,z+step), c=corner(x+step,z+step), d=corner(x+step,z);
                    if (a.n.z+b0.n.z+c.n.z+d.n.z>0) r.data.insert(r.data.end(),{a,b0,c,a,c,d});
                }
        }
    }
};
} // namespace dc
