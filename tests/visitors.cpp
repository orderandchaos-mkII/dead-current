#include "net.hpp"
#include "visitor-pose.hpp"
#include "search-fixture.hpp"
#include "audio.hpp"
#include "navigation.hpp"
#include "puddles.hpp"
#include <iostream>
#include <stdexcept>
#include <set>
using namespace dc;
using V=Visitor;
namespace {
std::string context;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(context+" / "+__func__+" "+std::to_string(__LINE__)+" " #test); } while(false)
constexpr int id=firstVisitor;
bool cue(const Game &g,Call c) {
    return std::any_of(g.events.begin(),g.events.end(),[=](const Event &e){
        return e.kind==Sound::Visitor && e.take==unsigned(c);
    });
}
void clear(Game &g) {
    for (int i=clients;i<actors;++i){g.a[i]={};g.bots[i]={};}
    g.encounter={};
    g.events.clear();
}
void seed(Game &g,V which,float distance=5.5f) {
    CHECK(g.command(0,{Action::Deploy}));
    clear(g);
    g.a[0].pos={42,55};
    auto &v=g.a[id];
    v.hp=255;v.pos=g.a[0].pos+Vec{0,-distance};v.yaw=pi;
    v.faction=2;v.look=8|(int(which)<<4);
    g.bots[id].goal=g.bots[id].home=v.pos;
    g.bots[id].until=400;
    g.encounter[0].start=v.pos;
    CHECK(!blocked(v.pos,g.bits,profile(which).radius));
    CHECK(clear(g.a[0].pos,v.pos,g.bits));
}
void advance(Game &g,int frames) {
    for(int n=0;n<frames;++n){++g.time;g.visitorTurn(id);}
}
bool until(Game &g,Gesture motion,int budget=180) {
    for(int n=0;n<budget;++n) {
        advance(g,1);
        if(g.a[id].action()==motion)return true;
    }
    return false;
}
void snapshot(Game &g,int j) {
    Game echo(72);Snapshot s{};
    auto m=encodeSnapshot(g,0);
    CHECK(decodeSnapshot(m,s));
    applySnapshot(s,echo,0);
    auto &q=echo.a[j];auto &v=g.a[j];
    CHECK(q.visitor()==v.visitor() && q.gesture==v.gesture && q.focusHeight==v.focusHeight &&
          dist(q.pos,v.pos)<.016f && q.stride==v.stride && q.look==v.look);
    if(g.loot.back().outfit)CHECK(echo.loot.back().outfit==g.loot.back().outfit);
}
void populations() {
    for(int area=0;area<districtCount;area++){
        array<int,visitorCount> n{};
        for(unsigned s=0;s<192;++s) {
            context="district "+std::to_string(area)+", seed "+std::to_string(s);
            Game g(s);CHECK(g.selectDistrict(area));
            for(int i=id;i<id+residents;i++) {
                auto &v=g.a[i];
                CHECK(v.named() && v.hp==255 && v.visitor()!=V::Operator);
                CHECK(!blocked(v.pos,g.bits,profile(v.visitor()).radius));
                for(auto p:world(g.bits).spawns)CHECK(dist(v.pos,p)>=25);
                for(int j=firstScav;j<actors;j++) CHECK(dist(v.pos,g.a[j].pos)>24);
                ++n[int(v.visitor())];
            }
            CHECK(g.a[id].visitor()!=g.a[id+1].visitor());
            CHECK(!g.a[operatorSlot].hp);
        }
        for(int i=1;i<visitorCount;i++)CHECK(n[i]>16);
    }
}
Vec stand(Game &g,int k) {
    auto &phone=exchanges[g.bits.district][k];
    auto &v=g.a[0];
    g.time=phone.first;v.yaw=std::atan2(-phone.facing.x,phone.facing.z);
    g.input[0].yaw=v.yaw;
    for(float d:{1.14f,1.45f,1.73f})for(float offset:{0.f,.42f,-.42f,.72f,-.72f}) {
        v.pos=phone.pos+phone.facing*d+right(v.yaw)*offset;
        if(!blocked(v.pos,g.bits) && g.canAnswer(0,k))return v.pos;
    }
    throw std::runtime_error("No working phone");
}
void phones() {
    for(int area=0;area<2;area++)for(int k=0;k<(area?2:3);k++){
        int contacts=0;
        for(int s=0;s<12;s++){
            context="receiver "+std::to_string(area)+"/"+std::to_string(k)+", seed "+std::to_string(s);
            Game g(s);CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));clear(g);
            g.invocation.remaining=0;
            Vec start=stand(g,k);
            g.connect(0,k,handset::Testtone);
            g.time=g.switchboard.lines[k].end()-1;
            g.phones();
            CHECK(!g.a[operatorSlot].hp);
            g.time++;g.phones();
            auto &v=g.a[operatorSlot];
            CHECK(v.visitor()==V::Operator && cue(g,Call::Alert));
            CHECK(dist(v.pos,start)>3.f && !blocked(v.pos,g.bits));
            snapshot(g,operatorSlot);
            for(int j=0;j<400 && g.a[0].hp>=maxHealth;j++)g.step();
            if(g.a[0].hp<maxHealth)++contacts;
        }
        std::cout<<context<<" attacks "<<contacts<<"/12\n";
        CHECK(contacts>=7);
    }
    Game g(271);CHECK(g.command(0,{Action::Deploy}));clear(g);
    stand(g,0);g.invocation.remaining=0;
    g.connect(0,0,handset::Static);g.hangup(0,false);
    CHECK(g.a[operatorSlot].hp==0);
    g.tuneIn(0,handset::Answer,g.a[0].pos);
    CHECK(g.a[operatorSlot].hp==0);
}
// Sample the full wingbeat at fixed simulation cadence, including a
// low lintel. The leading spar must flex and keep a wide silhouette.
void gait() {
    Actor a{};a.hp=255;a.faction=2;a.look=uint8_t(8|(int(V::Moth)<<4));
    a.stride=63;a.speed=profile(V::Moth).charge;
    float widest=0,smallest=9,flex=0,stroke=0;
    const WorldState state{0x3fff};
    float above[2]{},below[2]{};
    for(int pass=0;pass<2;++pass) {
        a.pos=pass?Vec{world(state).doors[1].x,world(state).doors[1].z}:Vec{0,63};
        for(int i=0;i<192;++i) {
            a.animate(i<120?Gesture::Listen:i<144?Gesture::Coil:Gesture::Strike,
                      i<120?0:i<144?(i-120)/24.f:(i-144)/48.f);
            a.jump=pass?0:.82f;
            VisitorPose p(profile(V::Moth).folio,(233+i)*tick);
            p.sample(a);p.shelter(a,state);
            auto j=p.mothJoints();
            float spread=0;
            for(float side:{-1.f,1.f})for(bool high:{true,false}) {
                auto w=p.panel(j.thorax,side,high,j.beat);
                if(high) {
                    spread+=side*w.point(1,0).x;
                    V3 inner=w.point(.43f,0)-w.point(.03f,0);
                    V3 outer=w.point(.97f,0)-w.point(.53f,0);
                    auto bend=V3::cross(V3::unit(inner),V3::unit(outer));
                    if(!pass && i<120) {
                        flex=std::max(flex,VisitorPose::dot(bend,bend));
                        stroke=std::max(stroke,std::abs(outer.z));
                    }
                }
                for(int rib=0;rib<=w.count;++rib)for(float edge:{-1.f,0.f,1.f}) {
                    auto q=p.posture(w.point(rib/float(w.count),edge));
                    CHECK(std::isfinite(q.x+q.y+q.z));
                    above[high]=std::max(above[high],q.y-p.ceiling);
                    below[high]=std::max(below[high],-q.y-a.jump);
                }
            }
            if(!pass && i<120){widest=std::max(widest,spread);smallest=std::min(smallest,spread);}
        }
    }
    for(int j=0;j<2;j++)CHECK(above[j]<.001f && below[j]<.011f);
    CHECK(widest>4.72f && widest-smallest>.54f && flex>.048f && stroke>.68f);

    // One stride advances all four planted feet by exactly the travel of
    // the body. A trotting diagonal starts its swing together.
    a.look=uint8_t(8|(int(V::Negative)<<4));a.jump=0;
    const auto &f=profile(V::Negative);
    for(float speed:{f.pace,f.charge}) {
        a.speed=speed;
        for(float side:{-1.f,1.f})for(bool fore:{false,true}) {
            V3 prev{};
            int planted=0;
            for(int i=0;i<64;i++) {
                a.stride=i;a.animate(Gesture::Listen,0);
                VisitorPose p(f.folio,1.f+i*tick);p.sample(a);
                auto j=p.negativeJoints();
                auto foot=p.negativeLeg(j,side,fore).foot;
                auto blade=p.sickle(j,side);
                CHECK(blade.point.y>.59f && blade.point.x*side>.43f);
                if(i && prev.y<.00001f && foot.y<.00001f) {
                    CHECK(std::abs(prev.z-foot.z-f.stride/64.f)<.0001f);
                    ++planted;
                }
                if(speed>6)CHECK(std::abs(foot.y-p.negativeLeg(j,-side,!fore).foot.y)<.0001f);
                prev=foot;
            }
            CHECK(planted>34);
        }
    }
}

void oxGait() {
    const auto &f=profile(V::Kiln);
    auto length=[](V3 p){return std::sqrt(VisitorPose::dot(p,p));};
    auto checkBones=[&](const VisitorPose &p) {
        auto j=p.kilnJoints();
        for(float side:{-1.f,1.f}) {
            auto a=p.kilnArm(j,side);
            auto l=p.kilnLeg(j,side);
            CHECK(std::abs(length(a.shoulder-a.elbow)-.612f)<.0005f);
            CHECK(std::abs(length(a.wrist-a.elbow)-.682f)<.0005f);
            CHECK(std::abs(length(l.hip-l.knee)-.492f)<.0005f);
            CHECK(std::abs(length(l.hock-l.knee)-.528f)<.0005f);
            CHECK(std::abs(length(l.ankle-l.hock)-.291f)<.0005f);
            CHECK(side*a.elbow.x>.38f && side*l.knee.x>.15f);
            CHECK(a.hand.c.y>=0 && l.hoof.c.y>=0);
        }
    };
    Actor v{};v.faction=2;v.hp=255;v.look=8|(int(V::Kiln)<<4);
    for(float speed:{f.pace,f.charge}) {
        v.speed=speed;
        v.animate(Gesture::Listen,.4f);
        for(float s:{-1.f,1.f})for(bool fore:{true,false}) {
            V3 prev{};
            int planted=0,held=0;
            float swing=0,flex=0;
            for(int i=0;i<=64;i++) {
                v.stride=i%64;
                VisitorPose p(f.folio,i*f.stride/(64*speed));
                p.sample(v);
                checkBones(p);
                auto j=p.kilnJoints();
                flex=std::max(flex,length(j.pelvis.z-j.body.z));
                V3 foot=p.kilnStep(s,fore).sole;
                swing=std::max(swing,foot.y);
                if(i && prev.y<.00001f && foot.y<.00001f) {
                    CHECK(std::abs(prev.z-foot.z-f.stride/64.f)<.0001f);
                    CHECK(std::abs(prev.x-foot.x)<.0001f);
                    ++planted;
                }
                if(foot.y<.00001f && p.kilnStep(-s,!fore).sole.y<.00001f)++held;
                prev=foot;
            }
            CHECK(planted>=27 && planted<=40 && held>10);
            CHECK(swing>.2f && flex>.204f);
        }
    }
    // A report behind either shoulder should lead with the skull and
    // step round the planted forefoot without translating the whole Ox.
    for(float sign:{-1.f,1.f}) {
        Game g;seed(g,V::Kiln);
        auto &a=g.a[id];
        a.yaw=pi-sign*2.583f;
        Vec start=a.pos;
        g.provoke(id,0,g.a[0].pos);
        float lift=0,lead=0,lag=0;
        for(int i=0;i<21;++i) {
            advance(g,1);
            VisitorPose p(f.folio,g.time*tick);
            p.sample(a);
            checkBones(p);
            auto j=p.kilnJoints();
            for(float side:{1.f,-1.f})lift=std::max(lift,p.kilnArm(j,side).hand.c.y);
            lead=std::max(lead,-sign*j.head.z.x);
            lag=std::max(lag,sign*(j.pelvis.z.x-j.body.z.x));
            CHECK(dist(start,a.pos)<.001f);
        }
        std::cout<<"Kiln pivot "<<sign<<" lead "<<lead<<" lag "<<lag<<" lift "<<lift<<"\n";
        CHECK(lead>.31f && lag>.18f && lift>.119f);
        CHECK(cue(g,Call::Foot));
    }
    // One walking cycle. The two front thumps and rear taps are
    // separate spatial events, including across the wrapped gait byte.
    {
        Game g;seed(g,V::Kiln);
        auto &a=g.a[id];auto &b=g.bots[id];
        g.a[0].pos={0,16};
        a.pos=b.home={.01f,-3};
        b.goal={.01f,3};
        int feet[2][2]{};
        bool wrapped=false;
        for(int i=0;i<180 && !wrapped;++i) {
            float before=b.gait;
            g.events.clear();
            advance(g,1);
            wrapped=b.gait<before;
            for(const auto &e:g.events)if(e.kind==Sound::Visitor && e.take==int(Call::Foot)) {
                CHECK(e.mass<=1 && e.tone==int(V::Kiln));
                Vec d=e.pos-a.pos;
                auto along=[&](Vec axis){return d.x*axis.x+d.z*axis.z;};
                float lateral=along(right(a.yaw));
                CHECK(std::abs(lateral)>.23f);
                CHECK((along(front(a.yaw))<0)==bool(e.mass));
                ++feet[e.mass][lateral>0];
            }
        }
        CHECK(wrapped);
        for(auto &pair:feet)CHECK(pair[0]==1 && pair[1]==1);
    }
    // Full-speed, host-driven dry and quenched attacks. Sample the
    // changing leg lengths, charge clock and handoff at first impact.
    for(bool wet:{false,true}) {
        Game g;seed(g,V::Kiln);
        auto &a=g.a[id];
        auto &q=g.a[0];
        if(!wet){q.pos={0,5};a.pos={0,-.5f};g.bots[id].home=a.pos;}
        g.provoke(id,0,q.pos);
        CHECK(until(g,Gesture::Coil));
        V3 head{},left{},back{};
        float highest=0,furthest=-1,drive=0,heat=0;
        bool shock=false,vent=false;
        int span=f.wind+f.rush+f.recovery+(wet?63:0);
        for(int i=0;i<span;i++) {
            VisitorPose p(f.folio,g.time*tick);
            p.sample(a);
            checkBones(p);
            auto j=p.kilnJoints();
            auto hand=p.kilnArm(j,1).hand.c,hoof=p.kilnLeg(j,-1).hoof.c;
            if(i) {
                CHECK(length(j.head.c-head)<.205f);
                CHECK(length(hand-left)<.201f && length(hoof-back)<.186f);
            }
            head=j.head.c;left=hand;back=hoof;
            if(a.action()==Gesture::Strike) {
                highest=std::max(highest,left.y);
                furthest=std::max(furthest,left.z);
                drive=std::min(drive,back.z);
                shock|=p.kiln.hitAge>=0;
            }
            if(a.action()==Gesture::Land) {
                CHECK(p.cooled==wet);
                heat=std::max(heat,p.kiln.pressure);
                if(g.time-g.encounter[0].phase==threat::ventAt) {
                    CHECK(p.kiln.open>.99f);
                    CHECK(wet ? p.kiln.slump>.9f : p.kiln.pressure>.99f);
                    vent=true;
                }
            }
            if(i>=f.wind) {
                CHECK(a.focusHeight<0);
                CHECK(std::abs(p.kiln.clock-a.progress())<.022f);
                if(i%17==0)snapshot(g,id);
            }
            advance(g,1);
        }
        CHECK(shock && vent && (wet?heat==0:heat>.99f));
        CHECK(highest>.31f && furthest>1.321f && drive<-1.37f);
    }
}

// Shots use the actual articulated pose. The trigger may arrive several
// frames later, on the opposite side of an exposure window.
void contacts(V k) {
    Game g(4039);
    seed(g,k);
    auto &v=g.a[id];
    const float ground=elevation(v.pos,g.bits);
    const auto fromLocal=[&](V3 p){
        return v.pos-right(v.yaw)*p.x+front(v.yaw)*p.z;
    };
    for(int i=0;i<32;i++) {
        v.yaw=i*pi*.371f;
        v.speed=i%2?profile(k).charge:0;
        v.stride=(13*i)%64;
        v.glance=int8_t(i%2?-83:67);
        v.jump=i%3?.78f:0;
        v.animate(Gesture((i/4)%8),(i%4+.5f)*.25f);
        g.time=209+i*91;
        VisitorPose p(profile(k).folio,g.time*tick);
        p.sample(v);
        p.shelter(v,g.bits);
        auto shoot=[&](V3 point,V3 toward) {
            const Vec a=fromLocal(point+toward),b=fromLocal(point);
            float y=ground+v.jump+point.y;
            float fraction=1;
            return bodyHit(v,{a,b,y+toward.y,y},g.bits,fraction,g.time);
        };
        if(k==V::Operator || k==V::Hart || k==V::Negative) {
            auto joint=k==V::Operator?p.operatorJoints().tv:k==V::Hart?p.hartJoints().face:p.negativeJoints().lens;
            auto at=p.posture(joint.c);
            // A short ray normal to the visible screen, skull or opening.
            CHECK(shoot(at,joint.z*.525f)==Zone::Head);
            if(k==V::Hart) {
                // The solid nose ends about 20 cm ahead of the face joint.
                // A round stopping in the air beyond it must keep travelling.
                auto brow=p.posture(joint.at(0,.154f,0));
                CHECK(shoot(brow+joint.z*.236f,joint.z*.14f)==Zone::Auto);
                CHECK(shoot(brow,joint.z*.38f)==Zone::Head);
            }
        }
        if(k==V::Bell || k==V::Negative) {
            auto c=p.posture(k==V::Bell?p.bellJoints().clapper.c:p.negativeJoints().lens.c);
            for(float eye:{1.62f,1.04f})CHECK(shoot(c,{0,eye-v.jump-c.y,3})==Zone::Head);
        }
        if(k==V::Negative) {
            auto j=p.negativeJoints();
            for(int ring=8;ring<=16;ring++)
                CHECK(VisitorPose::dot(j.neck(ring/16.f)-j.lens.c,j.lens.z)<-.201f);
            for(float side:{-1.f,1.f}) {
                for(bool front:{false,true}) {
                    auto hip=p.negativeLeg(j,side,front);
                    CHECK(shoot(p.posture(hip.hock),{.145f*side,0,0})!=Zone::Auto);
                }
                auto blade=p.sickle(j,side);
                CHECK(shoot(p.posture(blade.at(.5f)),{.15f*side,0,0})!=Zone::Auto);
            }
        }
        if(k==V::Kiln) {
            auto j=p.kilnJoints();
            CHECK(shoot(j.head.c,j.head.z*.347f)==Zone::Head);
            for(float side:{-1.f,1.f}) {
                auto a=p.kilnArm(j,side);
                auto l=p.kilnLeg(j,side);
                CHECK(shoot(a.hand.at(0,.128f,0),{.17f*side,0,0})==(side>0?Zone::LeftArm:Zone::RightArm));
                CHECK(shoot(l.hock,{.09f*side,0,0})!=Zone::Auto);
            }
        }
        if(k==V::Moth)for(float s:{1.f,-1.f})for(bool high:{true,false}) {
            auto j=p.mothJoints();
            auto w=p.panel(j.thorax,s,high,j.beat);
            CHECK(shoot(p.posture(w.eye()),w.axes.z*.19f)!=Zone::Auto);
        }
        for(Zone z:{Zone::Head,Zone::Chest,Zone::LeftLeg,Zone::RightArm}) {
            auto a=bodyPoint(v,z,g.time);
            float nearest=1;
            Ray ray{a.pos+front(v.yaw)*2.3f,a.pos,ground+a.y,ground+a.y};
            CHECK(bodyHit(v,ray,g.bits,nearest,g.time)!=Zone::Auto);
            CHECK(nearest>=0 && nearest<1);
            auto old=nearest;
            CHECK(bodyHit(v,ray,g.bits,nearest,g.time)==Zone::Auto && nearest==old);
            // The Moth's upstroke crosses the old 4.2 m test plane.
            ray.y=ray.h=ground+v.jump+(k==V::Moth?5.f:4.2f);
            CHECK(bodyHit(v,ray,g.bits,nearest,g.time)==Zone::Auto && nearest==old);
        }
    }
    if(k!=V::Negative && k!=V::Kiln)return;
    for(bool exposed:{false,true}) {
        g.time=993;
        v.hp=255;v.yaw=pi;v.speed=v.jump=v.glance=0;
        const auto open=k==V::Negative?Gesture::Coil:Gesture::Land;
        v.animate(exposed?open:Gesture::Rest,.39f);
        const auto zone=k==V::Negative?Zone::Head:Zone::Chest;
        const auto point=bodyPoint(v,zone,g.time);
        float y=ground+point.y;
        Ray ray{point.pos+Vec{0,3},point.pos,y,y};
        auto shot=g.sweep(0,ray,{44,80,0},g.bits);
        CHECK(shot.target==id && shot.zone==zone && shot.impulse.active());
        if(k==V::Kiln) {
            auto rear=g.sweep(0,{point.pos-Vec{0,4},point.pos,y,y},{44,80,0},g.bits);
            CHECK(rear.target==id && rear.zone==Zone::Abdomen);
            CHECK(rear.visitorScale==profile(k).resistance);
        }
        History past{};
        past.frame=g.time;past.pose=g.a;past.bits=g.bits;
        g.time+=9;
        v.animate(exposed?Gesture::Rest:open,.39f);
        auto delayed=g.sweep(0,ray,{44,80,0},past.bits,id,&past);
        CHECK(delayed.target==id && delayed.zone==zone);
        CHECK(dist(delayed.trail.to,shot.trail.to)<.0001f);
        CHECK(delayed.visitorScale==shot.visitorScale);
        CHECK((delayed.visitorScale>1)==exposed);
        g.pulseDamage(0,delayed,44,Impact::Standard,Harm::Shard);
        CHECK((255-v.hp>55)==exposed);
        CHECK(g.effects.back().kind==Fx::Blood && g.effects.back().valid());
        CHECK(dist(g.effects.back().to,shot.trail.to)<.017f);
    }
}
void harmAndEscape(V k) {
    for(bool dodge:{false,true}) {
        Game g(5142);seed(g,k);
        auto &v=g.a[id];auto &q=g.a[0];
        if(k==V::Negative || k==V::Moth)q.look|=8;
        if(k==V::Collector)q.speed=5;
        g.provoke(id,0,q.pos);
        CHECK(cue(g,Call::Alert));
        CHECK(until(g,Gesture::Coil));
        const Vec locked=g.encounter[0].mark;
        CHECK(cue(g,Call::Wind) && q.hp==maxHealth);
        if(dodge) {
            if(k==V::Operator)q.yaw=pi;
            if(k==V::Bell)q.jump=.6f;
            else q.pos.x+=3.51f;
        }
        int at=g.time;
        CHECK(until(g,Gesture::Strike));
        CHECK(g.time-at==profile(k).wind && q.hp==maxHealth && cue(g,Call::Strike));
        CHECK(dist(locked,g.encounter[0].mark)==0);
        for(int i=0;i<profile(k).rush;i++) {
            if(i==8)snapshot(g,id);
            advance(g,1);
            CHECK(!blocked(v.pos,g.bits,profile(k).radius));
            CHECK(v.jump>=0 && v.jump<1.35f);
        }
        CHECK(v.action()==Gesture::Land && v.jump==0);
        if(dodge)CHECK(q.hp==maxHealth);
        else {
            std::cout<<profile(k).name<<" damage "<<maxHealth-q.hp<<" hp\n";
            CHECK(q.hp<=maxHealth-20 && q.hp>0);
        }
        g.damage(id,1200,0);
        if(k==V::Porter) {
            CHECK(v.hp>0 && v.hp<100);
            g.damage(id,1200,0);
            CHECK(g.luggageBody(int(g.loot.size())-1)==int(g.loot.size())-1);
        }
        CHECK(v.hp<=0 && cue(g,Call::Death));
        CHECK(g.loot.back().outfit==13+int(k) && g.loot.back().bag.validLayout());
        CHECK(g.reports[0].horrorKills[int(HorrorKind::Operator)+int(k)]==1);
        for(int i=0;i<Count;i++)if(g.loot.back().bag[i])CHECK(specimen(i));
        CHECK(g.effects.back().kind==Fx::Fall && g.effects.back().valid());
        auto m=encodeStrike(g.effects.back());
        Strike decoded;
        Type type;
        CHECK(m.read(type) && decodeStrike(m,decoded) && decoded.body.visitor()==k);
        snapshot(g,id);
    }
}
void triggers(V k) {
    Game g;seed(g,k,7.2f);
    auto &q=g.a[0];
    // In daylight the Moth can now spot even a stationary, unlit raider.
    if(k==V::Moth)g.night=true;
    advance(g,12);
    if(k!=V::Operator)CHECK(!cue(g,Call::Alert));
    switch(k) {
        case V::Operator:break;
        case V::Listener:
            g.hear(q.pos,11,0,false,Game::Noise::Step);
            advance(g,11);CHECK(!cue(g,Call::Alert));
            g.hear(q.pos,11,0,false,Game::Noise::Step);
            break;
        case V::Hart:case V::Collector:q.speed=5.5f;break;
        case V::Porter:g.rummage(0,1);break;
        case V::Bell:q.pos.z-=2.3f;break;
        case V::Negative:case V::Moth:q.look|=8;break;
        case V::Kiln:q.wound=Bleed::Light;break;
        default:break;
    }
    advance(g,10);CHECK(cue(g,Call::Alert));
    if(k==V::Collector) {
        q.speed=0;advance(g,110);
        CHECK(!cue(g,Call::Wind) && q.hp==maxHealth);
    } else {
        CHECK(until(g,Gesture::Coil));
        g.disturb(id,75,false);
        advance(g,69);
        CHECK(q.hp==maxHealth && !cue(g,Call::Strike) && g.a[id].action()==Gesture::Ram);
    }
}
// No direct pose or position edits after the warning. These timings
// exercise the same movement, stamina, airborne and noise rules as play.
void movementEscape(V k) {
    Game g(5142);seed(g,k);
    auto &v=g.a[id];auto &q=g.a[0];auto &in=g.input[0];
    auto &f=profile(k);
    g.nextRival=g.relief.checkAt=limit;
    if(k==V::Collector)q.speed=5;
    if(k==V::Moth || k==V::Negative){q.look|=8;g.p[0].torch=1;}
    g.provoke(id,0,q.pos);
    CHECK(until(g,Gesture::Coil));
    const Vec start=q.pos;
    for(int frame=0;frame<=f.wind+f.rush;++frame) {
        if(k==V::Bell) {
            if(frame==f.wind || frame==f.wind+f.rush/2)CHECK(g.command(0,{Action::Jump}));
        } else if(frame==10) {
            in.x=1;in.sprint=1;
            if(k==V::Operator){in.yaw=pi;in.x=-1;}
        }
        g.step();
        CHECK(q.hp==maxHealth);
    }
    CHECK(cue(g,Call::Strike) && v.action()==Gesture::Land);
    CHECK(!blocked(q.pos,g.bits) && g.p[0].stam<100);
    if(k!=V::Bell)CHECK(dist(start,q.pos)>3.4f);
    if(k==V::Moth)CHECK(!(q.look&8) && !g.p[0].torch);
}
// A moving shutter between the wind-up and the strike must provide
// real cover even against an attack already committed to this lane.
void shutter(V k) {
    Game g;seed(g,k);
    auto &v=g.a[id];auto &q=g.a[0];auto &f=profile(k);
    bool found=false;
    for(int gate=0;gate<WorldState::gates;++gate) {
        g.bits.doors=1<<gate;
        auto d=world(g.bits).doors[gate];
        v.pos=Vec{d.x,d.z-std::max(3.01f,nav::body(k).radius+.42f)};q.pos={d.x,d.z+2.81f};
        if(!nav::walkable(v.pos,q.pos,g.bits,f.radius) || !visitorPath(v.pos,q.pos,g.bits))continue;
        found=true;
        if(k==V::Collector)q.speed=5;
        if(k==V::Moth || k==V::Negative)q.look|=8;
        g.bots[id].home=v.pos;
        g.provoke(id,0,q.pos);
        CHECK(until(g,Gesture::Coil));
        g.shiftDoor(gate);
        for(int n=0;n<WorldState::travel;++n) {g.slideDoors();advance(g,1);}
        CHECK(!open(g.bits,gate) && !visitorPath(v.pos,q.pos,g.bits));
        advance(g,f.wind+f.rush+25-WorldState::travel);
        CHECK(cue(g,Call::Strike) && q.hp==maxHealth && v.pos.z<d.z);
        CHECK(!blocked(v.pos,g.bits,f.radius));
        break;
    }
    CHECK(found);
}
void otherRaiders(V k) {
    for(int victim:{firstScav,clients}) {
        Game g;seed(g,k);
        auto &enemy=g.a[victim];enemy=g.a[0];
        enemy.hp=100;enemy.faction=victim==firstScav?scavFaction:1;
        enemy.look=8;enemy.speed=5;enemy.yaw=0;
        g.a[0].pos={0,5};
        g.provoke(id,victim,enemy.pos);
        CHECK(until(g,Gesture::Land));
        CHECK(enemy.hp<100 && g.a[0].hp==maxHealth);
        if(k==V::Moth)CHECK(!(enemy.look&8));
    }
}
void hartStrike() {
    context="Relay Hart contact and follow-through";
    for(float range:{1.6f,6.69f,11.7f}) {
        const bool close=range<2.76f;
        Game g(5142);
        seed(g,V::Hart,range);
        auto &victim=g.a[0],&hart=g.a[id];
        const Vec start=victim.pos;
        g.provoke(id,0,start);
        CHECK(until(g,Gesture::Strike));
        CHECK(g.encounter[0].close==close);
        // The lowered rack sweeps the adjacent shoulder on a short strike.
        // During a leap those same tines pass above the bystander.
        for(int j=1;j<=3;j++) {
            g.a[j]=victim;g.p[j]=g.p[0];
        }
        g.a[1].pos.x+=.87f;
        g.a[2].deck=3.8f;
        g.a[3].pose=2;
        float largest=0;
        Vec stride{};
        int hits=0;
        for(int i=0;i<80;i++) {
            const Vec before=victim.pos;
            const float hp=victim.hp;
            g.displace();
            const Vec prior=hart.pos;
            advance(g,1);
            if(!i)stride=hart.pos-prior;
            if(hart.jump>0)CHECK(dist(hart.pos-prior,stride)<.00002f);
            largest=std::max(largest,dist(victim.pos,before));
            if(victim.hp==hp)continue;
            CHECK(++hits==1 && hart.action()==Gesture::Strike);
            CHECK(dist(victim.pos,before)<.0001f);
            CHECK((g.knock[0].len()>0)==!close);
            CHECK(dist(victim.pos,hart.pos)<1.75f);
            CHECK(g.encounter[0].struck[0]);
            snapshot(g,id);
        }
        CHECK(hits==1 && largest<.281f && !g.knock[0].len());
        const auto travel=dist(start,victim.pos);
        CHECK(close ? travel==0 : travel>1.73f && travel<1.751f);
        CHECK((g.a[1].hp<maxHealth)==close);
        CHECK(g.a[2].hp==maxHealth && g.a[3].hp==maxHealth);
    }
    // Crouching delays contact until the skull descends. A crouched raider
    // in the path can still take the hit.
    Game g(5142);seed(g,V::Hart,6.69f);
    g.provoke(id,0,g.a[0].pos);
    CHECK(until(g,Gesture::Strike));
    g.a[0].pose=1;
    advance(g,23);
    CHECK(g.a[0].hp==maxHealth);
    CHECK(until(g,Gesture::Land) && g.a[0].hp<maxHealth);
}
void killerDetails() {
    {
        // Same charge over the dry factory lane and standing water.
        int damage[2]{};
        for(int wet=0;wet<=1;++wet) {
            Game g;seed(g,V::Kiln);
            auto &v=g.a[id];auto &q=g.a[0];
            if(!wet) {q.pos={0,5};v.pos={0,-.5f};g.bots[id].home=v.pos;}
            g.provoke(id,0,q.pos);
            CHECK(until(g,Gesture::Land));
            damage[wet]=maxHealth-q.hp;
            CHECK(g.encounter[0].cooled==bool(wet));
            auto variant=[&](Call call,int value) {
                return std::any_of(g.events.begin(),g.events.end(),[&](const Event &e){
                    return e.kind==Sound::Visitor && e.take==int(call) && e.mass==value;
                });
            };
            CHECK(variant(Call::Land,wet));
            CHECK(variant(Call::Strike,0) && !variant(Call::Strike,1));
            const int recovery=g.encounter[0].until-g.time;
            CHECK(recovery==profile(V::Kiln).recovery+63*wet);
            const float hp=q.hp;
            advance(g,24);
            CHECK((q.hp<hp)==!wet);
            CHECK(variant(Call::Strike,1)==!wet);
        }
        CHECK(damage[0]>damage[1] && damage[1]>0);
    }
    {
        Game g;seed(g,V::Bell,12.32f);
        auto &v=g.a[id];auto &q=g.a[0];
        g.provoke(id,0,q.pos);
        CHECK(until(g,Gesture::Strike));
        // Leaving the first shell at its edge cannot buy it a second hit.
        q.pos.z=v.pos.z+12.44f;
        for(int age=1;age<=39;age++) {
            advance(g,1);
            CHECK(v.focusHeight==age);
            CHECK(std::abs(threat::toll(v.focusHeight)-age*.325f)<.001f);
            if(age%13==0)snapshot(g,id);
        }
        CHECK(q.hp==maxHealth-26);
        q.pos.z+=.36f;
        advance(g,1);
        CHECK(q.hp==maxHealth-26);
        CHECK(v.focusHeight==40 && threat::toll(v.focusHeight)==13);
        advance(g,1);
        CHECK(v.focusHeight==41 && threat::toll(v.focusHeight)==.325f);
        snapshot(g,id);
        advance(g,39);
        CHECK(q.hp==maxHealth-52 && v.action()==Gesture::Land && v.focusHeight==80);
    }
    // Pick a range between network increments. The two players straddle
    // the *displayed* perimeter and still agree with the shot on the host.
    for(bool inside:{true,false}) {
        Game g;seed(g,V::Negative,6.078f);
        auto &v=g.a[id];auto &q=g.a[0];
        q.look|=8;g.provoke(id,0,q.pos);
        CHECK(until(g,Gesture::Coil));
        CHECK(g.exposureClear(v));
        const auto mark=v.exposureMark();
        Snapshot s{};CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
        CHECK(dist(mark,s.a[id].exposureMark())<.012f);
        q.pos=mark+front(v.yaw)*(threat::negative+(inside?-.024f:.024f));
        CHECK(until(g,Gesture::Land));
        CHECK((q.hp<maxHealth)==inside);
    }
}
void attention() {
    for(V k:{V::Moth,V::Negative}) {
        Game g;seed(g,k);
        Vec lure=g.a[0].pos+Vec{4.6f,-1.04f};
        g.beacons[0]={lure,g.time+180,Flare};
        g.a[0].look|=8;
        CHECK(until(g,Gesture::Coil));
        CHECK(dist(g.encounter[0].mark,lure)<.02f && g.bots[id].target==-1);
        CHECK(until(g,Gesture::Land) && g.a[0].hp==maxHealth);
    }
    for(V k:{V::Operator,V::Negative}) {
        Game g;seed(g,k,9.f);
        auto &q=g.a[0];q.look|=8;g.provoke(id,0,q.pos);
        CHECK(until(g,Gesture::Coil));
        g.beacons[0]={(q.pos+g.a[id].pos)*.5f,g.time+400,FogCapsule};
        CHECK(until(g,Gesture::Land) && q.hp==maxHealth);
    }
    {
        Game g;seed(g,V::Listener);
        g.hear(g.a[0].pos,12,0,false,Game::Noise::Step);
        advance(g,13);
        CHECK(!cue(g,Call::Alert) && g.a[id].speed>0);
        g.hear(g.a[0].pos,12,0,false,Game::Noise::Step);
        CHECK(until(g,Gesture::Coil));
        Vec lure=g.a[0].pos+Vec{4.6f,-1.04f};
        g.hear(lure,25,0,true);
        advance(g,104);
        CHECK(g.bots[id].target==-1 && g.a[0].hp==maxHealth && !cue(g,Call::Strike));
    }
    {
        Game g;seed(g,V::Collector);
        g.damage(id,20,0);
        CHECK(until(g,Gesture::Strike));
    }
}
void ambush() {
    constexpr int slot=BagWake::slot;
    int eligible=0,draws=0,npc=0,natural=0,threats=0;
    int hits=0;
    for(int area=0;area<districtCount;area++) {
        Game root;CHECK(root.selectDistrict(area) && root.command(0,{Action::Deploy}));
        clear(root);
        const auto &sites=world(root.bits).sites;
        for(int k=0;k<int(sites.size());++k) {
            const auto &s=sites[k];
            if(!s.luggage())continue;
            for(auto j:jobs)CHECK(j.district!=area || j.site!=k);
            eligible++;
            array<unsigned,2> first{};
            unsigned ordinary=0;
            for(unsigned seed=1;seed<=10000;seed++) {
                if(BagWake::triggers(seed,area,k)) {
                    ++hits;
                    if(!first[0])first[0]=seed;
                    else if(!first[1])first[1]=seed;
                } else ordinary=seed;
                draws++;
            }
            CHECK(first[0] && first[1] && ordinary);
            root.time=890;
            Vec approach=s;
            for(int i=0;i<16;i++) {
                Vec p=s+front(i*pi/8)*1.28f;
                if(!blocked(p,root.bits) && clear(s,p,root.bits)) {approach=p;break;}
            }
            CHECK(dist(s,approach)>.1f);
            root.a[0].pos=approach;
            context=string(s.name)+" "+std::to_string(area)+" / "+std::to_string(k);
            CHECK(root.reachable(0,k));
            auto copy=[&](unsigned seed) {
                auto g=std::make_unique<Game>(root);
                g->raidSeed=seed;
                return g;
            };
            {
                auto g=copy(ordinary);
                CHECK(g->command(0,{Action::Inspect,k}) && g->p[0].opened==k);
                CHECK(g->command(0,{Action::Close}));
                g->raidSeed=first[0]; // no second chance, even on a winning seed
                CHECK(g->command(0,{Action::Inspect,k}) && !g->bags.active());
                CHECK(g->p[0].opened==k);
            }
            for(int mode=0;mode<2;++mode) {
                auto game=copy(first[mode]);auto &g=*game;
                auto &v=g.a[slot];
                g.a[1]=g.a[0];
                CHECK(g.command(0,{Action::Inspect,k}));
                CHECK(v.emerging() && v.hp==255 && g.bags.claimed(k));
                CHECK(g.bags.began==g.time && !blocked(v.pos,g.bits,.59f));
                CHECK(g.p[0].opened<0 && !g.reachable(0,k) && g.loot[k].searched && !g.loot[k].stocked());
                CHECK(!g.command(1,{Action::Inspect,k}));
                CHECK(!g.snareBag(firstScav,k));
                CHECK(g.events.back().kind==Sound::BagBreak);
                g.a[1]={};
                for(int t=0;t<BagWake::duration;++t) {
                    CHECK(v.emerging() && v.glance==k && -1-v.focusHeight==t && v.action()==Gesture::Forage);
                    if(!(t%30)) {
                        Snapshot s{};CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
                        CHECK(s.bags.claimed(k) && s.bags.began==g.bags.began &&
                              s.a[slot].glance==k && s.a[slot].focusHeight==v.focusHeight);
                    }
                    CHECK(g.a[0].hp==maxHealth);
                    ++g.time;g.visitorTurn(slot);
                }
                CHECK(v.action()==Gesture::Challenge && !v.emerging() && cue(g,Call::Alert));
                if(mode) {
                    for(int j=0;j<300 && g.a[0].hp==maxHealth;j++) {++g.time;g.visitorTurn(slot);}
                    if(g.a[0].hp<maxHealth)threats++;
                }
                g.damage(slot,5000,0);
                CHECK(g.a[slot].hp<=0 && g.bags.claimed(k) && !g.reachable(0,k));
                snapshot(g,slot);
                const int body=int(g.loot.size())-1, first=body-carriedBags;
                CHECK(g.loot[body].outfit==porterRemains && g.luggageBody(body)==body);
                CHECK(g.effects.back().index==body);
                const int bait=first+(s.pool==Pool::Duffel?0:s.pool==Pool::Suitcase?1:2);
                CHECK(g.loot[bait].bag==root.loot[k].bag && !g.bait.stocked());
                CHECK(g.loot[first+3].packs.kitAt(Pockets::storeKey(Vesper)).has(Prism));
                g.a[0].hp=maxHealth;g.a[0].pos=v.pos;
                if(g.p[0].result)g.p[0].result=0;
                for(int n=first;n<=body;++n) {
                    auto &item=g.loot[n];
                    CHECK(item.bag.validLayout() && item.packs.valid(item.bag));
                    // Salvage can miss every roll. Actual bags still travel with him.
                    CHECK((n==body || item.stocked()) && !item.searched && g.luggageBody(n)==body);
                    CHECK(g.command(0,{Action::Inspect,n}) && g.p[0].opened==n);
                    CHECK(!g.visibleBag(0).slots() && (g.p[0].searchUntil>g.time)==item.stocked());
                    if(item.stocked())finishSearch(g);
                    CHECK(g.visibleBag(0).slots()==item.bag.slots());
                    Snapshot snapshot{};CHECK(decodeSnapshot(encodeSnapshot(g,0),snapshot));
                    CHECK(snapshot.inspected==item.bag);
                    if(n<body)CHECK(snapshot.kind[n]==3 && snapshot.pouch[n]==n-first);
                }
                g.loot[first+2].pouch=0;
                Snapshot malformed{};CHECK(!decodeSnapshot(encodeSnapshot(g,0),malformed));
                g.loot[first+2].pouch=2;
                g.bags.site=0; // mission box is never a valid anchor
                Snapshot bad{};CHECK(!decodeSnapshot(encodeSnapshot(g,0),bad));
            }
            {
                auto game=copy(first[0]);auto &g=*game;
                g.loot[k].deposited.set(0);
                CHECK(!g.snareBag(0,k));
                g.loot[k].deposited.reset();
                g.a[id].faction=2;g.a[id].hp=255;g.a[id].look=8|(int(V::Porter)<<4);
                CHECK(!g.snareBag(0,k));
                g.a[id]={};
                int n=int(g.loot.size());g.loot.push_back(g.loot[k]);
                CHECK(!g.snareBag(0,n));
                g.a[0].pos={42,58};
                g.enterScav(0,approach);g.scavs[0].site=k;
                g.scavenge(firstScav);
                if(g.bags.active()) {
                    CHECK(g.bags.opener==firstScav && g.scavs[0].site==-1 && !g.scavs[0].waitUntil);
                    npc++;
                }
            }
            // Use the original raid's actual table and occupants as well.
            for(unsigned v:first) {
                Game raid(v);CHECK(raid.selectDistrict(area) && raid.command(0,{Action::Deploy}));
                raid.a[0].pos=approach;
                CHECK(raid.command(0,{Action::Inspect,k}));
                if(raid.bags.active())natural++;
            }
        }
    }
    context="luggage ambush";
    std::cout<<eligible<<" placed bags, "<<npc<<" rival triggers, "<<natural<<" natural, "
             <<threats<<" attacks, "<<hits<<" ruptures / "<<draws<<"\n";
    CHECK(eligible==10 && npc>=8 && natural>=7 && threats>=8);
    CHECK(hits>draws*.022 && hits<draws*.028);
    BagWake b{};b.began=147;
    CHECK(b.seal(147+55)==0 && b.seal(147+BagWake::duration)>.45f && b.seal(147+106)==1);
    for(int i=0;i<=120;++i)CHECK(b.seal(147+i)<=b.seal(148+i));
    const auto crack=bagEntrance();
    double energy=0,close=0;
    for(size_t i=0;i<crack.size();++i) {
        const float v=crack[i];
        CHECK(std::isfinite(v) && std::abs(v)<.81f);
        energy+=v*v;
        if(i>=crack.size()*3/4)close+=v*v;
    }
    CHECK(std::sqrt(energy/crack.size())>.095f && close>energy*.025f);
}
void closeFight() {
    namespace timing=threat::porter;
    context="weight and reach";
    for(bool prone:{false,true}) {
        Game g(5142);seed(g,V::Porter,1.64f);
        auto &q=g.a[0],&v=g.a[id];
        g.provoke(id,0,q.pos);
        CHECK(until(g,Gesture::Coil));
        CHECK(until(g,Gesture::Strike));
        CHECK((v.look&1) && v.focusHeight==0);
        if(prone)q.pose=2;
        float previous=q.hp,highest=0,angle=0,low=4,high=-4;
        int hits=0;
        for(int age=1;age<=timing::finish;++age) {
            advance(g,1);
            highest=std::max(highest,v.jump);
            if(age<timing::finish) {
                CHECK(v.action()==Gesture::Strike && v.focusHeight==age);
                VisitorPose p(profile(V::Porter).folio,age*tick);p.sample(v);
                auto load=p.porterJoints().load;
                for(float s:{1.f,-1.f}) {
                    auto j=p.porterArm(load,s);
                    auto length=[](V3 p){return std::sqrt(VisitorPose::dot(p,p));};
                    CHECK(std::abs(length(j.bend-j.start)-.692f)<.002f);
                    CHECK(std::abs(length(j.end-j.bend)-.649f)<.002f);
                    auto hand=p.posture(j.end);
                    if(age==timing::impact)CHECK(hand.y<.36f && hand.y>.13f && hand.z>.82f);
                }
                angle=p.twist;
                low=std::min(low,angle);high=std::max(high,angle);
                if(age%12==0)snapshot(g,id);
            }
            if(prone && age<timing::impact)CHECK(q.hp==maxHealth);
            if(q.hp<previous) {
                std::cout<<"Porter "<<(prone?"prone":"standing")<<" contact "<<age<<" / "<<q.hp<<" hp\n";
                if(prone)CHECK(age>=timing::impact);
                else if(hits==0)CHECK(age>=4 && age<=21);
                else if(hits==1)CHECK(age>=timing::cross+4 && age<=timing::cross+21);
                else CHECK(age>=timing::impact);
                hits++;previous=q.hp;
            }
        }
        CHECK(hits==(prone?1:3));
        CHECK(low<-1.1f && high>1.1f && highest>1 && v.jump==0 && v.action()==Gesture::Land);
        auto sounded=[&](Sound k){return std::count_if(g.events.begin(),g.events.end(),
                                                 [&](auto &e){return e.kind==k;});};
        CHECK(sounded(Sound::BagSlam)==1 && sounded(Sound::BagSweep)==3);
    }
    CHECK(porterShake(-1,0)==0 && porterShake(0,0)>.99f && porterShake(0,16)==0 &&
          porterShake(8,2)<porterShake(0,3) && porterShake(0,4)>porterShake(0,10));
    for(bool slam:{true,false}) {
        auto clip=porterFoley(slam);
        double power=0;
        for(float v:clip){CHECK(std::isfinite(v) && std::abs(v)<.9f);power+=v*v;}
        CHECK(std::sqrt(power/clip.size())>.043);
    }
}
void audio() {
    std::set<uint32_t> unique;
    auto validate=[&](V k,Call c,bool alternate=false) {
        auto &clip=visitorClip(k,c,alternate);
        CHECK(!clip.empty());
        float peak=0;double power=0;uint32_t hash=0;
        for(float x:clip){CHECK(std::isfinite(x));peak=std::max(peak,std::abs(x));power+=x*x;hash=hash*31+uint32_t((x+1)*16000);}
        CHECK(peak<.69f && std::sqrt(power/clip.size())>.035);
        CHECK(unique.insert(hash).second);
        if(c==Call::Wind)CHECK(int(clip.size())==profile(k).wind*800);
    };
    for(int k=0;k<visitorCount;++k)for(int c=0;c<int(Call::Count);++c)validate(V(k),Call(c));
    for(Call c:{Call::Foot,Call::Strike,Call::Land})validate(V::Kiln,c,true);
}
} // namespace
int main() {
    try {
        for(int i=0;i<visitorCount;++i) {
            context=profile(V(i)).name;
            contacts(V(i));
            harmAndEscape(V(i));
            triggers(V(i));
            movementEscape(V(i));
            shutter(V(i));
            otherRaiders(V(i));
        }
        context="wingbeats and foot planting";gait();
        context="Ox support and thrust";oxGait();
        hartStrike();
        context="recovery and shock fronts";killerDetails();
        context="misdirection";attention();
        context="spatial cue bank";audio();
        closeFight();populations();phones();ambush();
        std::cout<<"Visitor encounters passed\n";
    }catch(std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
}
