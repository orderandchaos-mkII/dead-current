#include "net.hpp"
#include "ragdoll.hpp"
#include "rig-physics.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
using T=Tumble;
namespace j=rig;
string context;
#define CHECK(x) do {if(!(x))throw std::runtime_error(context+" "+std::to_string(__LINE__)+" " #x);}while(0)
void start(Game &g,int area=0) {
    CHECK(g.selectDistrict(area));
    CHECK(g.command(0,{Action::Deploy}));
    for(int i=clients;i<actors;i++){g.a[i]={};g.bots[i]={};}
    g.time=500;g.events.clear();g.effects.clear();
    g.nextRival=g.relief.checkAt=limit;
    g.invocation.remaining=0;
}
void shot(const Actor &v,WorldState bits) {
    auto hit=bodyPoint(v,Zone::Head);
    CHECK(dist(v.view(),hit.pos)<.0001f && v.eye()==hit.y);
    auto y=hit.y+elevation(v.pos,bits);
    float nearest=1;
    CHECK(bodyHit(v,{hit.pos,hit.pos,y+.102f,y},bits,nearest)==Zone::Head);
    CHECK(nearest==0);
    if(v.fall.age()==T::flight+T::ground-1 && v.eye()<.75f) {
        float cap=1;
        Vec across=right(v.yaw)*1.7f;
        float height=elevation(v.pos,bits)+1.64f;
        CHECK(bodyHit(v,{v.pos-across,v.pos+across,height,height},bits,cap)==Zone::Auto);
        CHECK(cap==1);
    }
}
void impact(bool choir,bool police,int area,int gate,int side) {
    Game g(825+gate*4+area+int(choir));
    start(g,area);
    int id=police?clients:0;
    const auto &d=world(g.bits).doors[gate];
    auto &v=g.a[id];
    v.hp=100;v.faction=police;v.look=police?16:4;
    Vec dir={0,float(side)};
    v.pos=Vec{d.x,d.z}-dir*1.75f;
    v.yaw=side==1?0:pi;
    g.input[0].yaw=v.yaw;
    g.bits.doors=0;
    if(blocked(v.pos,g.bits))return;
    int contacts=0;
    const auto from=v.pos;
    g.launch(id,dir,choir);
    float low=5,high=0,maxAfter=-1,maxMove=0;
    bool stopped=false,step=false;
    for(int frame=0;frame<T::duration;frame++) {
        context=std::to_string(area)+"/"+std::to_string(gate)+" "+std::to_string(side)+
                (choir?" choir ":" tide ")+std::to_string(frame);
        CHECK(v.fall.valid() && v.fall.age()==frame && g.held(id));
        CHECK(!blocked(v.pos,g.bits));
        CHECK(side*(v.pos.z-d.z)<-.34f);
        CHECK(v.eye()>=.05f && v.eye()<3.36f);
        if(frame>=T::flight)low=std::min(low,v.eye());
        high=std::max(high,v.eye());
        if(v.fall.wall && !stopped) {
            stopped=true;
            CHECK(g.impactPose(id).speed==0);
            // Re-opening the door cannot resume the launch.
            if(!police)g.bits.doors|=1u<<gate;
            maxAfter=dist(from,v.pos);
        }
        if(stopped)CHECK(dist(from,v.pos)<=maxAfter+.003f);
        if(frame%7==0)shot(v,g.bits);
        for(int i=0;i<j::CountNodes;i++) {
            auto p=v.fall.point(i);
            float pad=j::radius[i];
            Vec at=v.pos+Vec{p.x,p.z};
            CHECK(p.y+elevation(v.pos,g.bits)>=elevation(at,g.bits)+pad-.026f);
        }
        for(auto &e:g.events) {
            if(e.kind==Sound::Contact)contacts++;
            if(e.kind==Sound::Step && e.tone==4)step=true;
        }
        g.events.clear();
        auto old=v.view();
        ++g.time;g.advanceThrow(choir);
        maxMove=std::max(maxMove,dist(old,v.view()));
    }
    CHECK(stopped && contacts==1 && step);
    CHECK(low<.94f && high<3.36f && maxMove<.53f);
    CHECK(!g.held(id) && !v.jump && !v.fall.active() && v.hp>0);
    CHECK(!blocked(v.pos,g.bits) && v.eye()==1.62f);
}
void movingRail(bool choir,int area,int sign,int delay) {
    Game g(172+area);
    start(g,area);
    const int gate=1;
    const auto &door=world(g.bits).doors[gate];
    g.bits={uint16_t(1u<<gate),uint8_t(area)};
    auto &v=g.a[0];
    Vec dir{.154f*sign,.988f*sign};
    v.pos=Vec{door.x,door.z}-dir*(choir?3.24f:2.1f);
    v.yaw=g.input[0].yaw=std::atan2(-dir.x,dir.z);
    CHECK(!blocked(v.pos,g.bits));
    g.launch(0,dir,choir);
    int impacts=0,changes=0;
    float previous=v.eye();
    for(int age=0;age<T::duration;++age) {
        context="moving door "+std::to_string(area)+" "+std::to_string(sign)+" "+
                std::to_string(delay)+" "+std::to_string(age)+(choir?" choir":" tide");
        if(age==delay)g.shiftDoor(gate);
        CHECK(v.fall.valid() && !blocked(v.pos,g.bits));
        CHECK(std::abs(v.eye()-previous)<.63f);
        previous=v.eye();
        for(auto &event:g.events) {
            if(event.kind==Sound::Contact)++impacts;
            if(event.kind==Sound::Door)++changes;
        }
        g.events.clear();
        ++g.time;
        g.slideDoors();
        g.advanceThrow(choir);
    }
    CHECK(impacts<=1 && changes>=1 && changes<=2);
    CHECK(!g.bits.moving() && !v.fall.active() && !blocked(v.pos,g.bits));
    if(delay==0)CHECK(changes==2);
}

void rewindThrow(bool choir) {
    Game g(117);
    start(g);
    context="rewind";
    auto &v=g.a[0];
    v.pos={.04f,64.6f};
    v.yaw=g.input[0].yaw=0;
    g.launch(0,{0,1},choir);
    for(int n=0;n<T::flight+T::ground-2;n++)g.step();
    CHECK(v.fall.age()==T::flight+T::ground-2);
    CHECK(v.eye()<1.f);
    auto ground=elevation(v.pos,g.bits);
    auto skull=v.fall.point(j::Skull);
    auto left=v.fall.point(j::ShoulderL),right=v.fall.point(j::ShoulderR);
    auto up=V3::unit(skull-(left+right)*.5f);
    auto front=V3::unit(V3::cross(left-right,up));
    auto side=V3::cross(up,front);
    auto at=[&](V3 v3){return v.pos+Vec{v3.x,v3.z};};
    for(auto d:{up,front,side,side*-1.f}) {
        auto touch=skull+d*.147f;
        auto expected=j::dot(d,up)>.9f?HeadPart::Crown:
                      j::dot(d,front)>.9f?HeadPart::Face:HeadPart::Ear;
        CHECK(headContact(v,at(touch),ground+touch.y,g.bits)==expected);
    }
    // The face may be pressed against the floor. Fire from above
    // into whichever ear is on the exposed side of the head.
    auto src=skull+side*(side.y<0?-.54f:.54f);
    Ray head{at(src),at(skull),ground+src.y,ground+skull.y};
    Ray high{v.pos-Vec{1.1f,0},v.pos+Vec{1.1f,0},ground+1.62f,ground+1.62f};
    auto normal=g.sweep(clients,head,{44,80,0},g.bits,0);
    CHECK(normal.target==0 && normal.zone==Zone::Head && normal.part==HeadPart::Ear);
    CHECK(g.sweep(clients,high,{44,80,0},g.bits,0).target==-1);
    const int when=g.time;
    g.step();
    const auto past=g.history[when%g.history.size()];
    CHECK(past.frame==when && past.pose[0].fall.active());
    for(int n=1;n<10;n++)g.step();
    auto delayed=g.sweep(clients,head,{44,80,0},past.bits,0,&past);
    CHECK(delayed.target==0 && delayed.zone==Zone::Head && delayed.part==HeadPart::Ear);
    CHECK(dist(delayed.trail.to,normal.trail.to)<.0001f);
    for(int n=10;n<T::duration;n++)g.step();
    CHECK(!v.fall.active() && v.hp>0);
    CHECK(g.sweep(clients,high,{44,80,0},g.bits,0).zone==Zone::Head);
    CHECK(g.sweep(clients,high,{44,80,0},past.bits,0,&past).target==-1);
    CHECK(g.sweep(clients,head,{44,80,0},past.bits,0,&past).zone==Zone::Head);
    g.launch(0,{0,-1},choir);
    g.settle(0,false);
    CHECK(!v.fall.active() && !v.jump && g.thrown[int(choir)].actor<0);
}

void liveNetwork() {
    context="network";
    Game g(527),copy;
    Replication out;StorageSync in;Snapshot s;
    CHECK(g.command(0,{Action::Deploy}) && g.command(1,{Action::Deploy}));
    g.time=180;
    g.a[0].pos={0,66};g.a[1].pos={0,76};g.a[1].yaw=pi;
    for(auto &q:g.bolts)q={{1,2},{3,4},1,1,179,310,0,7,Halo};
    for(auto &b:g.beacons)b={{0,1},320,Flare};
    CHECK(out.refresh(g,0));
    const size_t size=out.motion(g,0).size;
    g.launch(0,{0,1},false);
    g.launch(1,{0,-1},true);
    {
        auto busy=g;
        busy.switchboard.answered=1;
        busy.haunt.choirAt=busy.time-140;
        busy.choir.health=Choir::strength;
        busy.choir.enter(Choir::Toss,busy.time);
        busy.choir.captive=1;
        busy.rite.seals=3;
        busy.bits.reverse(0);
        size_t largest=0,smallest=1200;
        auto point=[&]() {return Vec{busy.roll()*160-80,busy.roll()*160-80};};
        for(int trial=0;trial<128;trial++) {
            for(int i=2;i<actors;i++) {
                Actor &v=busy.a[i];
                if(v.hp<=0){v.hp=100;v.faction=i<clients?0:1;}
                v.hp=1+busy.roll()*94;v.yaw=busy.roll()*6-3;v.pos=point();
                v.speed=.5f+5.f*busy.roll();
                v.lean=(busy.roll()-.5f)*.7f;v.pitch=busy.roll()*1.4f-.7f;
                v.jump=busy.roll();
                if(v.faction==2) {
                    v.glance=int8_t(busy.roll()*222-111);
                    v.focusHeight=int8_t(busy.roll()*111);
                    v.stride=uint8_t(busy.roll()*63);
                    v.animate(Gesture::Strike,busy.roll());
                }
            }
            for(auto &q:busy.bolts) {
                q.start=point();q.end=point();
                q.y=busy.roll()*3.1f;q.h=busy.roll()*2.4f;
                q.fired=busy.time-2-int(busy.roll()*19);
                q.arrival=q.fired+27+int(busy.roll()*50);
                q.kind=Hollow(1+int(busy.roll()*2.999f));q.owner=clients+int(busy.roll()*13);
            }
            for(auto &b:busy.beacons) {b.pos=point();b.until=busy.time+int(19+800*busy.roll());}
            auto all=out.motion(busy,0);
            largest=std::max(largest,all.size);
            smallest=std::min(smallest,all.size);
            CHECK(all.size<1200 && all.data[0]==uint8_t(Type::PackedMotion));
            if(!trial) {
                auto bad=all;
                // A bit in the middle may be unused DEFLATE padding. Damage
                // the zlib trailer so a valid payload must fail validation.
                bad.data[bad.size-1]^=128;
                CHECK(!in.observe(bad,s,copy,0));
                bad=all;bad.put(uint8_t(0));
                CHECK(!in.observe(bad,s,copy,0));
                bad=all;bad.size--;
                CHECK(!in.observe(bad,s,copy,0));
            }
            if(trial%4==1)continue; // drop 1 in 4, including the previous complete state
            CHECK(in.observe(all,s,copy,0));
            CHECK(!in.observe(all,s,copy,0));
            for(int i=0;i<2;i++)CHECK(!std::memcmp(&busy.a[i].fall,&copy.a[i].fall,sizeof(T)));
            CHECK(dist(copy.bolts[0].start,busy.bolts[0].start)<.011f);
            CHECK(copy.bolts.back().arrival==busy.bolts.back().arrival);
        }
        std::cout<<"Every slot moving "<<smallest<<" to "<<largest<<" B\n";
    }
    Prediction player;
    T previous{};
    for(int t=0;t<=T::duration;t++) {
        auto wire=out.motion(g,0);
        CHECK(wire.size<1200);
        if(t==0)std::cout<<"Two active throws "<<wire.size<<" B (baseline "<<size<<")\n";
        if(t!=1 && t!=2 && t!=25) {
            CHECK(in.observe(wire,s,copy,0));
            for(int i=0;i<2;i++) {
                auto &a=g.a[i];auto &b=copy.a[i];
                CHECK(!std::memcmp(&a.fall,&b.fall,sizeof(T)));
                CHECK(dist(a.view(),b.view())<.012f && a.eye()==b.eye());
                auto pose=b.fall;
                if(i==0 && t<T::duration && t>0) {
                    pose.interpolate(previous,.5f);
                    CHECK(pose.valid());
                    CHECK(pose.frame>=previous.frame && pose.frame<=b.fall.frame);
                }
            }
            previous=s.a[0].fall;
            player.reconcile(s,0);
            CHECK(player.valid==(t==T::duration));
        }
        if(t==T::flight) {
            auto damaged=g;
            damaged.a[1].fall.frame=255;
            Snapshot bad;
            CHECK(!decodeSnapshot(encodeSnapshot(damaged,0),bad));
            wire.size--;
            CHECK(!in.observe(wire,s,copy,0));
        }
        ++g.time;
        g.advanceThrow(false);g.advanceThrow(true);
    }
}
void interrupted(bool choir,int age) {
    context="death";
    Game g;start(g);
    auto &v=g.a[0];v.pos={0,69};
    g.launch(0,{0,1},choir);
    for(int t=0;t<age;t++){++g.time;g.advanceThrow(choir);}
    const auto before=v;
    const float ground=elevation(v.pos,g.bits);
    g.damage(0,1500,clients,Zone::Chest,Impact::Standard,Harm::Shard);
    CHECK(v.hp==0 && !g.effects.empty());
    CHECK(!v.fall.active() && !v.jump && g.thrown[int(choir)].actor<0);
    Strike s{};
    CHECK(decodeStrike(encodeStrike(g.effects.back()),s));
    CHECK(s.kind==Fx::Fall && s.body.fall.frame==age+1);
    if(age<=19)CHECK(s.body.carry().z>3 && s.body.ascent<=0);
    if(age>=T::flight)CHECK(s.body.speed==0);
    Ragdoll corpse;
    corpse.start(s.body,{0,1},s.seed,g.bits,s.frame,s.owner);
    const auto p=corpse.pose();
    for(int i=0;i<j::CountNodes;i++) {
        auto expected=before.fall.point(i)+V3{v.pos.x,ground,v.pos.z};
        CHECK(j::sq(p[i]-expected)<.034f);
    }
    float highest=v.eye()+ground;
    for(auto q:p)highest=std::max(highest,q.y);
    for(int i=0;i<260;i++) {
        corpse.advance(tick,g.bits);
        for(auto q:corpse.pose())CHECK(q.y<highest+.35f);
    }
    CHECK(corpse.asleep());
}
} // namespace
int main() {
    try {
        liveNetwork();
        for(bool choir:{false,true}) {
            rewindThrow(choir);
            for(int age:{1,19,36,54,78,100})interrupted(choir,age);
            for(int area=0;area<districtCount;area++)
                for(int sign:{-1,1})for(int delay:{0,6,17,29})movingRail(choir,area,sign,delay);
            for(int area=0;area<districtCount;area++)
                for(int gate=0;gate<int(districts[area].doors.size());gate++)
                    for(int side:{1,-1})for(bool npc:{false,true})
                        impact(choir,npc,area,gate,side);
        }
        std::cout<<"Live falls, walls, recovery, rewind and interruption passed\n";
    }catch(std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
}
