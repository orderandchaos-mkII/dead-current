#include "render.hpp"
#include "human-pose.hpp"
#include "spatter.hpp"
#include "spill.hpp"

namespace dc {
namespace {
using Spill=Renderer::Spill;
constexpr Color olive{.341f,.320f,.081f}, bile{.649f,.566f,.178f}, curd{.848f,.775f,.388f};
constexpr float stain=1024+19, liquid=1024+51;
constexpr V3 up{0,1,0};
constexpr int life=48*60;

V3 flat(Vec p,float y) {return {p.x,y,p.z};}
Vec groundPoint(V3 p) {return {p.x,p.z};}
float noise(unsigned i) {
    i=1664525u*i+1013904223u;
    i^=i>>15;
    i*=0x9e3779b9u;
    return float(i>>8)/16777215.f;
}
V3 mouthAt(const Game &g,int id,const ActorRig &rig) {
    const auto &a=g.a[id];
    HumanPose pose(a,g.time*tick,true,0,{},&rig);
    auto at=pose.mouth();
    float yaw=pose.bodyYaw(a,&rig);
    return flat(a.pos+front(yaw)*at.z+right(yaw)*at.x,a.floor(g.bits)+a.jump+at.y);
}
void cast(Spill &s,const Game &g,const ActorRig &rig) {
    const auto &a=g.a[s.owner];
    s.mouth=mouthAt(g,s.owner,rig);
    const auto contact=spill::cast(a,g.bits,s.burst);
    const float angle=contact.angle;
    s.along=front(angle);
    s.hit=flat(contact.point,contact.y);
    s.flight=contact.flight;
    for(int n=0;n<Spill::sectors;++n) {
        const Vec dir=front(angle+2*pi*n/Spill::sectors);
        float radius=(s.burst?.362f:.464f)*(.83f+.17f*noise(n+s.began));
        for(int j=0;j<6;++j) {
            const Vec to=groundPoint(s.hit)+dir*radius;
            const float y=spill::landing(g.bits,to,s.hit.y+.18f);
            if(std::abs(y-s.hit.y)<.088f &&
               Ray{groundPoint(s.hit),to,s.hit.y+.107f,y+.107f}.loss(g.bits,true)==0) {
                s.edge[n]=flat(to,y);
                break;
            }
            radius*=.63f;
            s.edge[n]=s.hit;
        }
    }
}

void pool(Renderer &r,const Spill &s,int age,bool near) {
    const float growth=.24f+.76f*HeavePose::ease(age,-3,38);
    const float fade=1-HeavePose::ease(age,life-420,life);
    const float stretch=growth*fade;
    const auto across=flat({-s.along.z,s.along.x},0);
    const auto along=flat(s.along,0);
    const float size=s.burst?.437f:.543f;
    auto dot=[](V3 a,V3 b){return a.x*b.x+a.z*b.z;};
    auto point=[&](V3 delta,int layer) {
        const float u=dot(delta,across)/size,v=dot(delta,along)/size;
        const V3 sample{.5f+u*.52f,.5f+v*.47f,float(layer)};
        V3 pt=s.hit+delta*stretch;
        const float veins=.06f*std::sin(27*u+7*v)+.087f*std::cos(34*v);
        auto dye=(s.burst?bile*.87f:bile)*(.94f+veins+.12f*v);
        return Vertex{pt,dye,up,stain,sample};
    };
    auto centre=point({},Spatter::Pool);
    const int step=near?1:2;
    for(int i=0;i<Spill::sectors;i+=step) {
        auto a=s.edge[i]-s.hit,b=s.edge[(i+step)%Spill::sectors]-s.hit;
        r.data.push_back(centre);
        r.data.push_back(point(a,Spatter::Pool));
        r.data.push_back(point(b,Spatter::Pool));
        if(!near)continue;
        // Broken lip and satellite spatters. Never grow past the ray-tested rim.
        auto origin=s.hit+(a+b)*(.5f*(.56f+.17f*noise(s.began+i))*stretch)+up*.0019f;
        const float k=stretch*(.78f+.62f*noise(s.began+17*i));
        V3 dx=(b-a)*(.71f*k),dy=(a+b)*(.159f*k);
        for(int j:{0,1,2,0,2,3}) {
            float x=j==0 || j==3 ? -1.f:1.f,y=j<2?-1.f:1.f;
            r.data.push_back({origin+dx*x+dy*y,i%3?olive:bile,up,stain,
                {.5f+.5f*x,.5f+.5f*y,float((i+s.began)%4)}});
        }
    }
}

// A falling ribbon with a rounded, uneven cross-section. Evaluate the
// emission envelope at the time each parcel actually left the mouth.
void drawBurst(Renderer &r,const Spill &s,int frame,V3 mouth,bool local,bool near) {
    const int span=s.burst?16:23;
    if(frame>span+s.flight+20)return;
    const V3 side=flat({-s.along.z,s.along.x},0);
    const float duration=s.flight*tick;
    const float seed=float(s.began%223)*1.17f;
    auto arc=[&](float f) {
        const float u=clamp(f/s.flight,0.f,1.f),lag=frame-f;
        const float lagging=HeavePose::ease(u,0,1);
        const auto start=local ? mouth : mouth+(s.mouth-mouth)*lagging;
        auto p=start+(s.hit-start)*u+up*(4.905f*duration*duration*u*(1-u));
        // The leading edge goes furthest. Flow slackens into a broken
        // tail and the next pulse splashes a little closer to the boots.
        const float surge=std::sin(lag*.48f+seed)*.036f+std::sin(lag*.93f)*.017f;
        p=p+flat(s.along,0)*(u*(surge+.071f-.21f*HeavePose::ease(lag,4,span)));
        return p+side*(u*(.047f*std::sin(lag*.39f+seed)+.026f*std::cos(f*.83f)));
    };
    const float front=std::min(float(frame),float(s.flight));
    const float back=std::max(0.f,float(frame-span));
    if(front>back) {
        constexpr int sides=6;
        std::array<Vertex,sides> prev{};
        int sections=near?19:8;
        for(int j=0;j<=sections;++j) {
            const float f=back+(front-back)*j/sections;
            const float age=frame-f;
            const V3 centre=arc(f);
            const auto axis=V3::unit(arc(f+.5f)-arc(f-.5f));
            const V3 other=V3::unit(V3::cross(axis,side));
            float r0=(s.burst?.018f:.023f)*(1-.33f*f/s.flight);
            const float tap=HeavePose::ease(age,-.2f,2.7f)*(1-HeavePose::ease(age,span-6.f,span));
            const float breakup=HeavePose::ease(age,.43f*span,.94f*span);
            const float knot=.94f+.28f*std::sin(age*1.26f+seed)+.16f*std::cos(age*2.64f);
            float radius=r0*(.025f+.975f*tap)*knot*(1.f-.92f*breakup*std::abs(std::sin(age*1.51f)));
            if(local)radius*=.31f+.69f*HeavePose::ease(f,0,s.flight*.53f);
            std::array<Vertex,sides> curr{};
            for(int n=0;n<sides;++n) {
                float angle=n*(2*pi/sides)+.19f*std::sin(.64f*age);
                V3 normal=side*(1.25f*std::sin(angle))+other*(.74f*std::cos(angle));
                float highlight=.53f+.35f*std::cos(angle+age*.42f);
                const Color shade=olive*(1-highlight)+bile*highlight;
                curr[n]={centre+normal*radius,shade,V3::unit(normal),liquid};
            }
            if(j)for(int n=0;n<sides;++n) {
                int k=(n+1)%sides;
                for(auto vert:{prev[n],curr[n],curr[k],prev[n],curr[k],prev[k]})r.data.push_back(vert);
            }
            prev=curr;
        }
    }
    if(!near)return;
    // Secondary droplets trace their own shorter arcs. After impact they
    // kick out onto the lip of the pool and fall under gravity.
    for(unsigned i=0;i<48;++i) {
        const unsigned k=s.began+i*137u;
        float t=frame-noise(k)*span;
        if(t<=0 || t>s.flight+20)continue;
        float size=.0028f+.0079f*noise(k+1);
        const Color shade=i%5 ? bile*.84f:curd;
        const float offset=noise(k+2)*2.f-1.f;
        V3 p{};
        if(t<s.flight) {
            float u=t/s.flight;
            if(u<.27f && local)continue;
            const float spread=i<30?.178f:.071f;
            auto spray=side*(offset*spread)+flat(s.along,0)*((noise(k+3)-.5f)*.28f);
            p=arc(t)+spray*u;
            if(i%4==0 && t>2.f) {
                // Thin ropes separate from the outside of each pulse.
                auto tail=arc(t-1.88f)+spray*((t-1.88f)/s.flight);
                // Taper the trailing edge so isolated drops read as fluid,
                // including when they pass close by the camera.
                V3 axis=V3::unit(p-tail),across=V3::unit(V3::cross(axis,side));
                for(auto off:{across,side}) {
                    const V3 w=off*(size*.72f);
                    for(auto v:{p+w,p-w,tail})
                        r.data.push_back({v,shade,up,liquid});
                }
            }
            r.organ(p,{size,size*1.48f,size},shade,liquid,local?6:4);
        } else {
            const float dt=(t-s.flight)*tick,vy=.63f+noise(k+3)*.93f;
            float lift=vy*dt-4.905f*dt*dt;
            if(lift<0)continue;
            p=s.hit+flat(dc::front(seed+i*2.4f),0)*(dt*(.67f+noise(k+4)*.42f))+up*lift;
            r.organ(p,{size,size*.84f,size},shade,liquid,4);
        }
    }
}
} // namespace

void Renderer::emesis(const Game &g,int id,const View &v,V3 camera,bool puddles) {
    if(!puddles) {
        if(g.round!=spillRound || g.bits.district!=spillMap || g.time<spillTime){
            spills={};spillNext=0;spillRound=g.round;spillMap=g.bits.district;
        }
        spillTime=g.time;
        for(int j=0;j<clients;++j) {
            const auto &a=g.a[j];
            if(a.hp<=0 || !a.heave || a.fall.active() || g.held(j))continue;
            for(int burst:{0,1}) {
                const int age=a.heave-(burst?secondHeave:firstHeave);
                if(age<0)continue;
                const int start=g.time-age;
                if(std::any_of(spills.begin(),spills.end(),[&](const Spill &s) {
                    return s.began==start && s.owner==j && s.burst==burst;
                }))continue;
                auto &s=spills[spillNext++%spills.size()];
                s={};s.owner=j;s.began=start;s.burst=burst;
                cast(s,g,rigs[j]);
            }
        }
    }
    if(!spillNext)return;
    for(const auto &s:spills) {
        if(s.owner<0)continue;
        const int frame=g.time-s.began,age=frame-s.flight;
        if(age>=life || frame<0)continue;
        float d=dist(groundPoint(camera),groundPoint(s.hit));
        if(d>28)continue;
        if(puddles) {
            if(age>=0)pool(*this,s,age,d<8.f);
            continue;
        }
        if(age>44)continue;
        const auto &a=g.a[s.owner];
        if(!a.heave || a.hp<=0 || g.held(s.owner))continue;
        const bool local=id==s.owner && !v.cleanPlate;
        const V3 m=local?camera+flat(front(v.yaw),0)*-.098f-up*.121f:
                         mouthAt(g,s.owner,rigs[s.owner]);
        drawBurst(*this,s,frame,m,local,d<9.f);
    }
}
} // namespace dc
