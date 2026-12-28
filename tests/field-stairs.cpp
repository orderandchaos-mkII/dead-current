#include "net.hpp"
#include "upper-route.hpp"
#include <iostream>
using namespace dc;

namespace {
bool separation(int area,const trial::Stair &s) {
    Game g(364);
    if(!g.selectDistrict(area) || !g.command(0,{Action::Deploy}) || !g.command(1,{Action::Deploy}))return false;
    auto &runner=g.a[0],&lower=g.a[1];
    runner.pos=s.arrival();
    runner.deck=s.height(1)-elevation(runner.pos,g.bits);
    lower.pos=runner.pos+s.axis*.08f;
    const auto baseHp=runner.hp;
    auto shot=g.sweep(1,{lower.pos,runner.pos,lower.eye(g.bits),runner.eye(g.bits)},Kit{Kite}.pulse(),g.bits,0);
    g.pulseDamage(1,shot,70,Impact::Standard,Harm::Spark);
    g.npcAttack(1,0,70,true);
    g.npcAttack(1,0,70,false);
    if(shot.target==0 || shot.loss<1 || runner.hp!=baseHp)return false;

    Snapshot snap{};
    if(!decodeSnapshot(encodeSnapshot(g,1),snap) || std::abs(snap.a[0].eye(g.bits)-runner.eye(g.bits))>.027f)return false;
    // A thrown device should stay on this landing. Smoke, flash, traps
    // and the light source must agree about which room the player is in.
    auto along=s.runs.empty()?s.axis*(-1.f):s.arrival()-s.point(s.runs.back().b);
    runner.yaw=std::atan2(along.x,-along.z);
    for(Item kind:{Glowstick,Flare,FogCapsule,TanglePad,FlareBulb,EchoLure}) {
        g.beacons={};
        auto &device=g.beacons[0];
        auto &guard=g.a[clients];
        guard.hp=80;
        guard.pos=lower.pos;
        guard.faction=1;
        if (kind==Glowstick || kind==Flare) {
            g.p[0].gear.set(0,kind);
            if(!g.use(0,0,0))return false;
        } else if(!g.fieldItem(0,kind))return false;
        if(device.kind!=kind || std::abs(device.floor(g.bits)-s.height(1))>.025f ||
           !decodeSnapshot(encodeSnapshot(g,1),snap) || snap.beacons[0].kind!=kind ||
           std::abs(snap.beacons[0].deck-device.deck)>.02f ||
           !device.to(lower,g.bits,.34f).loss(g.bits,true))return false;
        if(kind==FogCapsule) {
            device.until=g.time+500;
            auto end=device.pos+s.axis*1.6f;
            auto start=device.pos-s.axis*1.6f;
            const float y=device.floor(g.bits)+1.5f;
            if(!g.smoke({start,end,y,y}) || g.smoke(start,end))return false;
        }
        guard.pos=device.pos;
        if(kind==TanglePad || kind==FlareBulb) {
            g.hazards();
            if(g.bots[clients].trapped || g.bots[clients].dazed)return false;
        }
    }
    g.beacons={};
    const int body=int(g.loot.size());
    g.damage(0,800,1,Zone::Chest);
    if(runner.hp || int(g.loot.size())<=body || g.reachable(1,body) || g.effects.empty())return false;
    Strike fall;
    if(!decodeStrike(encodeStrike(g.effects.back()),fall) || fall.kind!=Fx::Fall ||
        std::abs(fall.body.deck-runner.deck)>.02f)return false;
    if(!decodeSnapshot(encodeSnapshot(g,1),snap) || std::abs(snap.deck[body]-runner.deck)>.02f)return false;
    lower.deck=s.height(1)-elevation(lower.pos,g.bits);
    return g.reachable(1,body);
}
}

int main(){
    int failures=0;
    for(int area:dc::mapSize::rotation) {
        const auto &stairs=trial::layout(area).stairs;
        int successes=0,legs=0,slabs=0,aid=0,clearances=0;
        WorldState bits(0x3fff,area);
        bits.liftTravel=44;
        std::vector<upperRoute::Route> routes;
        for(const auto &site:world(bits).sites)if(site.level){
            auto route=upperRoute::find(site,bits);
            if(!route.stair)std::cerr<<"Unrouted "<<site.name<<" at "<<site.x<<","<<site.z<<" floor "<<site.level<<"\n";
            routes.push_back(std::move(route));
        }
        for(const auto &s:stairs) {
            // A centre-line walk alone misses a low slab edge and a chair
            // blocking the passing lane. Sample a standing player at both
            // rails as well as the centre. Measure from the pitch line,
            // starting the vertical ray above the highest visible riser.
            for(int f=1;f<s.levels;++f)for(const auto &r:s.runs) {
                const Vec along=r.direction(),across{along.z,-along.x};
                // A platform's short axis runs right up to the back wall
                // or the rail of a lightwell. Keep the body inside it.
                const float margin=r.lo==r.hi?.46f:0.f;
                const auto start=r.a+along*margin,end=r.b-along*margin;
                const int n=std::max(1,int(std::ceil(dist(start,end)/.15f)));
                for(int i=0;i<n;++i)for(int lane=-1;lane<=1;++lane) {
                    const float t=(i+.5f)/n,level=r.lo+(r.hi-r.lo)*t;
                    const float y=s.height(f-1)*(1-level)+s.height(f)*level;
                    const Vec q=start+(end-start)*t+across*(lane*(r.span*.5f-.46f));
                    const Vec a=s.point(q);
                    Actor test{};
                    test.hp=maxHealth;
                    test.pos=a;
                    test.deck=y-elevation(a,bits);
                    Vec step=(s.axis*along.z+s.side()*along.x)*.004f;
                    walkPlayer(test,step,bits);
                    const bool overhead=Ray{a,a,y+.27f,y+2.30f}.loss(bits)>0;
                    if(overhead || dist(test.pos,a)<.001f || std::abs(test.floor(bits)-y)>.02f) {
                        if(++failures<14)std::cerr<<"area "<<area<<" stair "<<s.at.x<<", "<<s.at.z
                            <<" level "<<f<<" at "<<q.x<<", "<<q.z
                            <<(overhead?" overhead":" shoulder")<<" clearance\n";
                    } else ++clearances;
                }
            }
            for(int f=1;f<s.levels;++f) {
                const auto at=s.arrival();
                const float y=s.height(f);
                for(int sign:{-1,1}) {
                    Ray ray{at,at,y-sign*.52f,y+sign*.52f};
                    if (ray.loss(bits)<1) {
                        if(++failures<14)std::cerr<<"open slab at "<<at.x<<", "<<y<<", "<<at.z<<"\n";
                    } else ++slabs;
                }
            }
            const int branches=std::max(1,int(std::count_if(s.runs.begin(),s.runs.end(),
                [](const auto &r){return r.hi==1;})));
            for(int branch=0;branch<branches;++branch)for(int hurt:{0,1}) {
                Actor a{};
                Player p{};
                if(hurt) p.health.hp[zoneIndex(Zone::LeftLeg)]=0;
                a.hp=p.health.vitality();
                a.pos=s.departure();
                auto go=[&](float x,float z,float y) {
                    const auto end=s.point(x,z);
                    int rest=0;
                    const int limit=240+int(dist(a.pos,end)*54);
                    for(int frame=0;frame<limit;++frame) {
                        auto d=end-a.pos;
                        if(d.len()<.065f && std::abs(a.floor(bits)-y)<.16f) {
                            ++legs;
                            return true;
                        }
                        Input input{};
                        input.z=1;
                        // Brake at the end of a long straight before
                        // steering around a cabinet into the next leg.
                        input.ads=d.len()<.72f;
                        if(d.len()<.39f && a.speed>1.06f)input.z=0;
                        input.yaw=std::atan2(d.x,-d.z);
                        const float before=a.floor(bits);
                        movement(a,p,input,bits);
                        if(std::abs(a.floor(bits)-before)>.30f || a.jump>0)break;
                        if(a.speed<.02f) {if(++rest>8) break;} else rest=0;
                    }
                    const auto here=s.local(a.pos);
                    if(++failures<14)std::cerr<<"area "<<area<<" stair "<<s.at.x<<", "<<s.at.z
                        <<" wounded "<<hurt<<" at "<<here.x<<", "<<here.z<<" height "<<a.floor(bits)-s.base
                        <<" to "<<x<<", "<<z<<" height "<<y-s.base<<"\n";
                    return false;
                };
                // Walk to the centre of each flat turn, not just the
                // powered slope. The other arm must work independently.
                auto climb=[&](int f,bool up) {
                    std::vector<std::pair<Vec,float>> path;
                    if(s.runs.empty())path={{{.55f,-1.98f},0},{{.55f,.74f},.5f},
                                           {{-.55f,.74f},.5f},{{-.55f,-1.98f},1}};
                    int arm=0;
                    for(const auto &r:s.runs) {
                        if(r.hi==r.lo || (r.hi==1 && arm++!=branch))continue;
                        Vec extra=r.direction()*(s.landing*.5f);
                        path.emplace_back(r.a-extra,r.lo);
                        path.emplace_back(r.b+extra,r.hi);
                    }
                    if(!up)std::reverse(path.begin(),path.end());
                    for(auto [q,t]:path)if(!go(q.x,q.z,s.height(f-1)*(1-t)+s.height(f)*t))return false;
                    return true;
                };
                bool ok=true;
                for (int f=1;f<s.levels && ok;++f) {
                    ok=climb(f,true);
                    if(branch)continue;
                    for(const auto &route:routes) {
                        if(!ok || route.stair!=&s || route.level!=f)continue;
                        auto visit=[&](Vec point) {
                            auto d=s.local(point);
                            ok=ok && go(d.x,d.z,s.height(f));
                        };
                        for(auto point:route.stops)visit(point);
                        for(auto it=route.stops.rbegin()+1;it!=route.stops.rend();++it)visit(*it);
                        if(ok)++aid;
                    }
                    if(f+1<s.levels) {auto d=s.local(s.departure());ok=ok && go(d.x,d.z,s.height(f));}
                }
                for (int f=s.levels-1;f>0 && ok;--f) {
                    ok=climb(f,false);
                }
                if(ok)++successes;
            }
        }
        if(!stairs.empty() && !separation(area,stairs.front())) {
            std::cerr<<"Through-floor shot, search or replication failure in "<<area<<"\n";
            ++failures;
        }
        if(stairs.empty() || aid!=2*std::count_if(world(bits).sites.begin(),world(bits).sites.end(),
            [](const Site &s){return s.level>0;})) ++failures;
        std::cout<<world(bits).name<<" / "<<stairs.size()<<" stairs, "<<successes
            <<" walks up and back, "<<legs<<" legs, "<<slabs<<" floor stops, "<<aid<<" upstairs supply walks, "<<clearances<<" clearance checks\n";
    }
    if(failures) std::cerr<<failures<<" failures\n";
    return failures!=0;
}
