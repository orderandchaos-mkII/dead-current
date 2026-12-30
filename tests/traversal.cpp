#include "net.hpp"
#include "navigation.hpp"
#include "human-pose.hpp"
#include "visitor-pose.hpp"
#include "hollow.hpp"
#include "horror-contact.hpp"
#include "choir-pose.hpp"
#include "gait.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
#define CHECK(x) do {if(!(x))throw std::runtime_error(string(__func__)+" line "+std::to_string(__LINE__)+" " #x);}while(false)
// Run the isolated flat test scene on the default profile after both live maps.
constexpr int testDistrict=mapSize::first;
const WorldState bits(0,testDistrict);
constexpr float datum=4.25f;
constexpr Vec spawn{0,.86f};
constexpr Vec forward{0,-1};
Input walk(float yaw=0,bool sprint=false) {
    Input i{};
    i.yaw=yaw;i.z=1;i.sprint=sprint;
    return i;
}
void place(Actor &a,Player &p,Vec start,float yaw,float speed) {
    a={};a.pos=start;a.yaw=yaw;a.hp=maxHealth;
    const Vec vel=front(yaw)*(speed*1000);
    p.velX=int16_t(std::round(vel.x));p.velZ=int16_t(std::round(vel.z));
    p.vy=p.jumpSpeed();
}
float length(V3 d) {return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);}

void clearBody(const Actor &a,WorldState world) {
    float y=a.floor(world)+a.jump;
    CHECK(std::isfinite(y) && inDistrict(a.pos,0,world.district));
    CHECK(y>=elevation(a.pos,world)-.01f);
    for(auto b:spatial(world).get(a.pos).solid)if(inside(a.pos,*b,.3599f)) {
        const float bottom=elevation(*b,world)+b->y;
        CHECK(!b->bank() && !b->bridgeEdge());
        CHECK(bottom+b->h<y+.022f || bottom>y+1.875f);
    }
}
// Samples of oblique approaches, worktops, crates and other waist-high cover
// baked by Studio. Cross on the actual grade in each playable district.
void districtsInPlay() {
    struct Lane {int district;Vec start;float yaw;bool climb;};
    constexpr Lane lanes[]={
        {mapSize::highcross,{81.23882294f,243.19593811f},4.94238901f,false},
        {mapSize::highcross,{-231.66163635f,68.73052979f},3.37159276f,false},
        {mapSize::highcross,{-210.91769409f,-353.75878906f},1.80079639f,false},
        {mapSize::highcross,{-299.86755371f,-249.63119507f},4.54238892f,false},
        {mapSize::highcross,{235.04899597f,98.81099701f},3.14159274f,true},
        {mapSize::highcross,{-62.97476578f,314.59353638f},-0.17000000f,true},
        {mapSize::highcross,{-253.36109924f,155.85127258f},1.80079639f,true},
        {mapSize::blackpine,{-124.02108765f,64.97465515f},0.23000000f,false},
        {mapSize::blackpine,{188.36062622f,142.16053772f},1.80079639f,false},
        {mapSize::blackpine,{-200.80615234f,-137.65441895f},1.80079639f,false},
        {mapSize::blackpine,{-178.26940918f,182.23005676f},1.40079641f,false},
        {mapSize::blackpine,{227.56991577f,-301.64135742f},1.40079641f,true},
        {mapSize::blackpine,{-255.81631470f,-11.73270130f},1.69079638f,true},
        {mapSize::blackpine,{-289.49676514f,351.16342163f},0.23000000f,true}
    };
    for(auto lane:lanes)for(float speed:{0.f,3.65f,6.10f}) {
        const WorldState world(0,lane.district);
        Actor a;
        Player p;
        place(a,p,lane.start,lane.yaw,speed);
        const auto input=walk(lane.yaw,speed>4);
        movement(a,p,input,world);
        const auto v=a.vault;
        // These crates support a walk-on finish and can be cleared
        // completely with sprint momentum.
        const bool climb=lane.climb && speed<4.3f;
        CHECK(v.valid(lane.district) && v.climb()==climb);
        for(int j=1;j<v.duration();++j) {
            clearBody(a,world);
            CHECK(a.vault.frame==j && a.vault.valid(lane.district));
            movement(a,p,input,world);
        }
        clearBody(a,world);
        CHECK(!a.jump && !a.vault.active() && a.onCover==climb);
        CHECK(std::abs(a.floor(world)-v.endY)<.022f);
        CHECK(dist(a.pos,v.origin+v.dir*v.distance)<.002f);
    }
}
Block obstacle(float h,float depth=.20f,int tag=0) {
    return {{0,0},10.f,depth,h,0,tag};
}
void scene(vector<Block> blocks) {
    auto &layout=trial::mutableLayout(testDistrict);
    layout.blocks=std::move(blocks);
    layout.doors.clear();
    layout.shutters.clear();
    resetSpatial(testDistrict);
}
Vault plan(float speed=3.65f,Vec start=spawn,Player p={}) {
    Actor a;
    place(a,p,start,0,speed);
    return planVault(a,p,forward,speed,bits);
}
void limits() {
    for(float h:{.68f,.95f,1.08f,1.45f,1.5f,1.58f}) {
        scene({obstacle(h)});
        const auto v=plan(),sprint=plan(6.1f);
        CHECK(v.active() && !v.climb() && sprint.active() && sprint.running());
        CHECK(!v.running() && v.duration()>sprint.duration());
        CHECK(!plan(0,{0,1.61f}).active() && plan(6.1f,{0,1.61f}).active());
        Actor a;
        Player p;
        place(a,p,spawn,0,0);p.vy=0;
        for(int n=0;n<32;++n)movement(a,p,walk(),bits);
        CHECK(a.pos.z>=.46f && !a.jump && !a.onCover);
        p.vy=p.jumpSpeed();
        movement(a,p,walk(),bits);
        CHECK(a.vault.valid(bits.district));
    }
    for(auto b:{obstacle(1.61f),obstacle(2.4f),obstacle(.4f,.2f,-1),
                obstacle(.7f,.2f,-2),obstacle(.5f,.2f,-3),obstacle(.6f,.2f,-4)}) {
        scene({b});
        CHECK(!plan().active());
    }
    scene({obstacle(.95f),{{0,0},3,.21f,.4f,2.32f}});
    CHECK(!plan().active()); // lintel
    scene({obstacle(.95f),{{0,-.77f},3,.25f,3}});
    CHECK(!plan().active()); // no room to put both feet down
    scene({obstacle(1.44f),{{0,0},1,.2f,.36f,1.44f}});
    CHECK(!plan().active()); // stacked
    scene({obstacle(1.45f)});
    Player p;
    p.health.fracture(Zone::LeftLeg);
    CHECK(!plan(3.65f,spawn,p).active());
    p={};p.health.fracture(Zone::LeftArm);p.health.fracture(Zone::RightArm);
    CHECK(!plan(3.65f,spawn,p).active());
    p={};p.reload=.32f;
    CHECK(!plan(3.65f,spawn,p).active());
    scene({});
    auto &doors=trial::mutableLayout(testDistrict).doors;
    doors={{{0,0},0,false,1.8f}};
    resetSpatial(testDistrict);
    CHECK(!plan().active());
}
void speedVault(Renderer &r) {
    // The capsule fits here, but the leading boot would hit the post.
    scene({obstacle(1.04f,.24f),{{.88f,0},.16f,.18f,2.5f}});
    CHECK(!plan(6.1f,{0,1.36f}).active());
    wear::Outfit style;
    style.apply(wear::Dock);
    for(float h:{.551f,.68f,1.04f,1.58f})for(float gap:{.01f,.14f,.88f}) {
        scene({obstacle(h,.24f)});
        const auto v=plan(6.1f,{0,.48f+gap});
        CHECK(v.sideVault() && v.running());
        Actor a{};
        a.hp=maxHealth;a.pos=v.origin;a.vault=v;
        a.dress(1,style,{Shell,Weave,Webbing,Courier});
        float previous=1.62f;
        bool planted=false,descending=false,split=false;
        for(int n=1;n<v.duration();++n) {
            float feet;
            const Vec before=a.pos;
            a.pos=v.at(n,feet);
            a.jump=feet-datum;
            a.vault.frame=n;
            a.speed=dist(before,a.pos)/tick;
            CHECK(a.speed>0);
            if(gap>.8f)CHECK(a.speed>5.7f && a.speed<6.2f);
            const float eye=a.eye();
            if(eye<previous-.0001f)descending=true;
            if(descending)CHECK(eye<previous+.0001f);
            previous=eye;
            const HumanPose pose(a,n*tick,true);
            const auto lead=pose.leg(1),trail=pose.leg(-1);
            for(const auto &leg:{lead,trail}) {
                CHECK(std::abs(length(leg.knee-leg.socket)-.418f)<.001f);
                CHECK(std::abs(length(leg.foot-leg.knee)-.418f)<.001f);
            }
            if(a.vault.plant()>.98f) {
                CHECK(length(pose.arm(-1).glove-pose.edge)<.03f);
                planted=true;
            }
            if(pose.bank>.95f && lead.foot.x>.93f && trail.foot.x>.68f &&
               lead.foot.z-trail.foot.z>.5f)split=true;
            // Check the same dressed boots in local and spectator views.
            for(bool legsOnly:{false,true}) {
                r.data.clear();
                r.human(a,n*tick,{},0,{},1,-1,nullptr,nullptr,legsOnly);
                CHECK(!r.data.empty());
                for(const auto &vertex:r.data)
                    CHECK(std::abs(vertex.p.z)>=.12f || vertex.p.y>=h-.002f);
            }
        }
        CHECK(planted && descending && split);
    }
}
void ordinaryJump() {
    scene({obstacle(.31f)});
    Actor a;
    Player p;
    place(a,p,{0,1.64f},0,5.5f);
    float highest=0;
    for(int n=0;n<46;++n) {
        movement(a,p,walk(0,true),bits);
        CHECK(!a.vault.active());
        highest=std::max(highest,a.jump);
        clearBody(a,bits);
    }
    CHECK(highest>.53f && highest<.60f && a.pos.z<-.8f && !a.jump);
    scene({obstacle(.95f)});
    for(int mode=0;mode<4;++mode) {
        Input i{};
        if(mode==1)i.x=1;
        if(mode==2)i.z=-1;
        if(mode==3){i.ads=1;i.z=1;}
        p={};
        place(a,p,spawn,0,0);
        for(int n=0;n<44;++n) {
            movement(a,p,i,bits);
            CHECK(!a.vault.active() && a.pos.z>.45f);
            if(!mode)CHECK(dist(a.pos,spawn)==0);
        }
        CHECK(!a.jump);
    }
    scene({{{0,0},4,4,.2f,2.13f}});
    p={};
    place(a,p,spawn,0,0);
    for(int n=0;n<44;++n) {
        movement(a,p,{},bits);
        CHECK(a.jump<=.251f);
    }
    CHECK(!a.jump);
}
void mantle() {
    scene({obstacle(1.24f,2.4f)});
    for(bool jump:{false,true}) {
        Actor a;
        Player p;
        place(a,p,{0,1.85f},0,3.7f);
        movement(a,p,walk(),bits);
        CHECK(a.vault.active() && a.vault.climb());
        for(int n=0;n<125 && a.vault.active();++n) {
            clearBody(a,bits);
            movement(a,p,{},bits);
        }
        CHECK(!a.vault.active() && a.onCover && a.deck>1.20f && !a.jump);
        p.vy=0;
        for(int n=0;n<15;++n)movement(a,p,{},bits);
        CHECK(a.onCover && std::abs(a.floor(bits)-datum-1.24f)<.002f);
        if(jump)p.vy=p.jumpSpeed();
        bool falling=false;
        for(int n=0;n<155;++n) {
            const float y=a.floor(bits)+a.jump;
            movement(a,p,walk(),bits);
            CHECK(!a.vault.active());
            clearBody(a,bits);
            CHECK(std::abs(a.floor(bits)+a.jump-y)<.16f);
            if(a.jump)falling=true;
        }
        CHECK(falling && !a.onCover && !a.jump && !a.deck && a.pos.z<-1.6f);
    }
}
void closingGate() {
    scene({obstacle(.91f)});
    auto &m=trial::mutableLayout(testDistrict);
    m.doors={{{0,-.89f},0,false,1.8f}};
    resetSpatial(testDistrict);
    WorldState state(1,testDistrict);
    Actor a;
    Player p;
    place(a,p,spawn,0,3.8f);
    movement(a,p,walk(),state);
    CHECK(a.vault.active());
    state.doors=0;
    for(int n=0;n<123;++n)movement(a,p,{},state);
    CHECK(!a.jump && !a.vault.active() && a.pos.z>-.54f);
}


Snapshot roundTrip(const Game &g,int id) {
    Snapshot state{};
    CHECK(decodeSnapshot(encodeSnapshot(g,0),state));
    CHECK(dist(g.a[id].pos,state.a[id].pos)<.02f);
    CHECK(state.a[id].vault.frame==g.a[id].vault.frame);
    CHECK(state.a[id].onCover==g.a[id].onCover);
    CHECK(state.a[id].leap==g.a[id].leap);
    CHECK(state.a[id].runningLeap()==g.a[id].runningLeap());
    CHECK(state.a[id].overRail==g.a[id].overRail);
    CHECK(std::abs(g.a[id].eye(g.bits)-state.a[id].eye(g.bits))<.027f);
    return state;
}

// Join midway through a crossing with no baseline. Include the entire
// garrison, the rival crew, clients and creatures in one motion datagram.
void crowded(Game &g,int count) {
    const int rivalStart=count-scavCount;
    g.a={};
    for(int id=0;id<count;++id) {
        auto &a=g.a[id];
        const bool beast=id>=clients+militia && id<rivalStart;
        a.faction=id<clients?0:beast?2:id<rivalStart?1:scavFaction;
        a.hp=70+id%19;
        if(id<clients) {
            wear::Outfit style;
            style.apply(id+1);
            a.dress(id%raiderCount,style,{id%2?Visor:Shell,Carapace,Webbing,Hauler});
        }
        a.speed=.76f+(id%12)*.34f;
        a.yaw=std::remainder(id*2.138f,2*pi);
        const Vec start={float(41*std::sin(3.3*id)),float(32*std::cos(1.27*id))};
        if(beast) {
            a.pos=start;
            a.look=id%2?uint8_t(8|((id%visitorCount)<<4)):uint8_t((id%4)<<4);
            a.leap=uint8_t(12+id%30);
            a.overRail=id%3==0;
            a.jump=1.01f+id*.012f;
            continue;
        }
        scene({obstacle(.68f+.19f*(id%5),id%4==0?2.4f:.18f)});
        auto &v=a.vault;
        v=plan(1.2f+(id%21)*.27f,{0,id%4==0?1.88f:.76f});
        CHECK(v.active());
        const Vec d=v.hand-v.origin;
        v.origin=start;
        v.dir=front(a.yaw);
        v.hand=start+right(a.yaw)*d.x-v.dir*d.z;
        v.frame=1+id*13%(v.duration()-1);
        float feet;
        a.pos=v.at(v.frame,feet);
        a.jump=feet-datum;
        a.speed=dist(a.pos,v.at(v.frame-1,feet))/tick;
        if(id<clients){a.yaw+=.835f*id;a.pitch=-.12f*id;}
        CHECK(v.valid(bits.district));
    }
    Snapshot snapshot;
    auto client=std::make_unique<Game>();
    size_t largest=0;
    for(int viewer=0;viewer<clients;++viewer) {
        Replication net;
        StorageSync join;
        CHECK(net.refresh(g,viewer));
        auto m=net.motion(g,viewer);
        largest=std::max(largest,m.size);
        // Keep the old one-datagram budget at 64. A simultaneous jump
        // by the full 96-slot roster can span two unreliable fragments.
        CHECK(m.size<(count<=64?1350:2000));
        auto truncated=m;
        --truncated.size;
        CHECK(!join.observe(truncated,snapshot,*client,viewer));
        CHECK(join.observe(m,snapshot,*client,viewer));
        for(int id=0;id<count;++id) {
            const auto &a=g.a[id],&remote=client->a[id];
            CHECK(dist(a.pos,remote.pos)<.012f);
            CHECK(a.leap==remote.leap && a.overRail==remote.overRail);
            CHECK(a.outfit.codes==remote.outfit.codes && a.fit.bits==remote.fit.bits);
            // A reliable fall may arrive before the motion packet. It has to
            // start in the airborne pose even for a freshly joined observer.
            Strike fall{},decoded{};
            fall.kind=Fx::Fall;fall.owner=int8_t(id);fall.to=a.pos;fall.body=a;
            CHECK(decodeStrike(encodeStrike(fall),decoded));
            CHECK(decoded.body.leap==a.leap && decoded.body.overRail==a.overRail);
            CHECK(decoded.body.vault.frame==a.vault.frame);
            if(a.leap)continue;
            if(id==viewer) {
                // The owner retains the full-precision plan for replay.
                CHECK(a.vault.near==remote.vault.near && a.vault.distance==remote.vault.distance);
                CHECK(dist(a.vault.hand,remote.vault.hand)==0);
            }
            const auto &v=a.vault,&r=remote.vault;
            CHECK(r.valid(bits.district) && r.frame==v.frame && r.running()==v.running());
            CHECK(r.hands()==v.hands() && r.climb()==v.climb() && r.duration()==v.duration());
            CHECK(dist(v.hand,r.hand)<.05f && std::abs(v.handY-r.handY)<.03f);
            CHECK(dist(v.origin+v.dir*v.distance,r.origin+r.dir*r.distance)<.06f);
            CHECK(std::abs(a.speed-remote.speed)<.055f);
            CHECK(std::abs(a.eye(bits)-remote.eye(bits))<.021f);
        }
    }
    std::cout<<count<<" simultaneous crossings / "<<largest<<" bytes at most for "<<clients<<" viewers\n";
    g.a[clients].vault.cross=0;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),snapshot));
    g.a={};

}

void latency(Game &g) {
    scene({obstacle(1.08f)});
    g.a={};g.bots={};g.walking=false;
    auto &a=g.a[0];auto &p=g.p[0];
    place(a,p,spawn,0,3.72f);
    a.swing.grip=p.grip();
    p.stam=100;p.vy=0;p.xp[2]=0;
    g.acknowledged[0]=0;
    Replication tx;
    StorageSync rx;
    Snapshot ground{},view{};
    auto copy=std::make_unique<Game>();
    CHECK(tx.refresh(g,0));
    auto old=tx.motion(g,0);
    CHECK(rx.observe(old,ground,*copy,0));
    Prediction client;
    client.reconcile(ground,0);
    client.anticipateJump();
    client.anticipateJump();
    auto in=walk();
    CHECK(!client.sample(in,bits,tick*.5f));
    CHECK(client.sample(in,bits,tick*.5f));
    CHECK(client.actor.vault.frame==1 && client.player.stam==80);
    // Hold the authoritative reply for a quarter second. Replay the
    // unacknowledged launch when an older ground update arrives first.
    for(int n=1;n<15;++n)client.advance(in,bits);
    client.reconcile(ground,0);
    CHECK(client.actor.vault.frame==15 && client.player.stam==80 && client.player.xp[2]==1);
    CHECK(g.command(0,{Action::Jump}));
    g.input[0]=in;
    g.step();
    // A reliable request can arrive before its movement packet. Do not
    // launch or pay twice when the server is already airborne.
    CHECK(rx.observe(tx.motion(g,0),view,*copy,0));
    client.reconcile(view,0);
    CHECK(client.player.stam==80 && client.player.xp[2]==1);
    g.acknowledged[0]=1;
    CHECK(rx.observe(tx.motion(g,0),view,*copy,0));
    client.reconcile(view,0);
    CHECK(!rx.observe(old,view,*copy,0));
    CHECK(client.actor.vault.frame==15 && client.player.stam==80);
    for(int i=1;i<15;++i)g.step();
    CHECK(dist(a.pos,client.actor.pos)<.015f && std::abs(a.jump-client.actor.jump)<.014f);
    // An input ack with no launch wins immediately, including the case
    // where a client's last stamina bar was out of date.
    Prediction denied;
    denied.reconcile(ground,0);
    denied.anticipateJump();
    denied.advance(in,bits);
    CHECK(denied.actor.vault.active());
    ground.ack=1;ground.player.stam=12;
    denied.reconcile(ground,0);
    denied.anticipateJump();
    denied.advance(in,bits);
    CHECK(!denied.actor.jump && !denied.actor.vault.active() && denied.player.stam>=12);
    g.acknowledged[0]=0;
}
float player(Game &g,bool sprint,bool mantle,bool stop=false) {
    scene({obstacle(1.17f,mantle?2.4f:.24f)});
    auto &a=g.a[0];auto &p=g.p[0];
    g.a={};g.bots={};g.events.clear();g.walking=true;
    const auto gear=p.gear;
    p={};p.gear=gear;
    place(a,p,mantle?Vec{0,1.88f}:spawn,0,sprint?5.75f:3.71f);
    a.swing.grip=p.grip();
    p.vy=0;
    p.stam=19;
    CHECK(!g.command(0,{Action::Jump}));
    p.stam=100;
    a.pose=1;
    CHECK(!g.command(0,{Action::Jump}));
    a.pose=0;
    CHECK(g.command(0,{Action::Jump}));
    CHECK(p.stam==80 && !g.command(0,{Action::Jump}));
    g.input[0]=walk(0,sprint);
    g.step();
    const auto v=a.vault;
    CHECK(v.valid(bits.district) && v.climb()==mantle);
    CHECK(!g.command(0,{Action::Jump}) && !g.command(0,{Action::Melee}) && !g.command(0,{Action::Reload}));
    int ammo=p.energy();
    auto view=roundTrip(g,0);
    Prediction client;
    client.reconcile(view,0);
    CHECK(client.valid);
    Gait camera;
    float lastEye=a.eye(bits);
    for(int n=1;n<v.duration();++n) {
        CHECK(a.vault.valid(bits.district) && a.jump>0 && !a.onCover);
        if(n==v.rise) {
            // Left hand anchored to the top while the right still owns
            // the weapon, even with the camera facing over the shoulder.
            CHECK(a.vault.plant()>.98f);
            const HumanPose pose(a,g.time*tick,true);
            auto arm=pose.arm(-1);
            CHECK(length(arm.glove-pose.edge)<.075f);
            CHECK(std::abs(length(arm.shoulder-arm.elbow)-.327f)<.001f);
            CHECK(std::abs(length(arm.elbow-arm.glove)-.327f)<.001f);
            auto mark=bodyPoint(a,Zone::Head,g.time);
            CHECK(std::abs(mark.y-a.eye())<.05f);
            const float y=mark.y+a.floor(bits);
            float fraction=1;
            CHECK(bodyHit(a,{mark.pos,mark.pos,y+2,y},bits,fraction,g.time)==Zone::Head);
            g.pulse(0);
            CHECK(ammo==p.energy());
            const auto saved=a.vault;
            a.vault.distance=34;
            Snapshot invalid{};
            CHECK(!decodeSnapshot(encodeSnapshot(g,0),invalid));
            a.vault=saved;
        }
        if(n%5==0)client.reconcile(roundTrip(g,0),0);
        g.input[0].yaw=n>6 && n<v.duration()-8?1.7f:0;
        if(stop)g.input[0].z=0;
        client.predictMotion(g.input[0],bits);
        g.step();
        CHECK(a.vault.frame==client.actor.vault.frame && dist(a.pos,client.actor.pos)<.023f);
        CHECK(std::abs(a.eye(bits)-client.actor.eye(bits))<.03f);
        camera.update(a,p,g.input[0],a.yaw,tick,false,a.floor(bits));
        const float eye=a.eye(bits)+camera.eye(0);
        CHECK(std::abs(eye-lastEye)<.165f);
        lastEye=eye;
        clearBody(a,bits);
    }
    CHECK(!a.vault.active() && !a.jump && a.onCover==mantle && a.hp==maxHealth);
    CHECK(std::abs(p.vy)<.001f);
    CHECK(mantle || stop ? p.velZ==0 : p.velZ<-(sprint?4000:1600));
    roundTrip(g,0);
    int steps=0;
    float volume=0;
    for(const auto &e:g.events)if(e.kind==Sound::Step && e.who==0) {
        CHECK(e.tone==4);++steps;volume=e.volume;
    }
    CHECK(steps==1 && volume>0);
    return volume;
}

void npc(Game &g,int id,Vec position) {
    auto &v=g.a[id];auto &b=g.bots[id];
    v={};b={};
    v.hp=80;
    v.faction=id>=firstScav?scavFaction:1;
    v.pos=position;
    b.issued=Kit{Vesper};
    b.goal={0,-6};
    b.alert=true;
    b.searchUntil=g.time+660;
    b.response=Bot::Response::Rush;
}
// Real fence bays and their uncut neighbours in the shipped districts.
// Let AI choose a path from a noise on the other side, with no staged route.
void yardFences() {
    auto game=std::make_unique<Game>(217);
    auto &g=*game;
    g.walking=false;
    for(int k:mapSize::rotation)for(float side:{-1.f,1.f}) {
        const auto c=k==mapSize::highcross?Vec{-145,-28}:Vec{195,332};
        const Vec d={0,side};
        const float yaw=side<0?0:pi;
        g.bits=WorldState(0,k);
        Actor player;
        Player kit;
        place(player,kit,c-d*.81f,yaw,3.65f);
        const auto v=planVault(player,kit,d,3.65f,g.bits);
        CHECK(v.active() && !v.climb() && v.hands());
        CHECK(dist(v.hand,c)<.26f);
        Actor runner=player;
        Player runnerKit=kit;
        for(int j=0;j<v.duration();++j) {
            movement(runner,runnerKit,walk(yaw),g.bits);
            clearBody(runner,g.bits);
        }
        CHECK(!runner.jump && !runner.vault.active() && (runner.pos.z-c.z)*side>.45f);
        player.pos.x+=6.3f;
        CHECK(!planVault(player,kit,d,6.1f,g.bits).active());
        for(int id:{clients,firstScav,clients+1}) {
            g.a={};g.bots={};g.scavs={};g.time=2050;
            const bool hollow=id==clients+1;
            if(id==firstScav) {
                g.enterScav(0,c-d*1.72f);
                auto &bot=g.bots[id];
                bot.alert=true;bot.searchUntil=g.time+660;bot.response=Bot::Response::Rush;
            } else npc(g,id,c-d*1.72f);
            auto &a=g.a[id];
            auto &b=g.bots[id];
            a.yaw=yaw;
            if(hollow) {
                a.faction=2;
                a.pos=c-d*(nav::body(a).radius+1.32f);
            }
            b.goal=c+d*(hollow?8.f:4.25f);
            bool airborne=false;
            for(int n=0;n<205;++n) {
                ++g.time;
                g.think(id);
                if(hollow && a.leap)CHECK(a.overRail);
                airborne|=hollow?a.leap!=0:a.vault.active();
                if(airborne && !a.leap && !b.crossing.moving)break;
            }
            CHECK(airborne && !a.jump && !a.leap && !a.vault.active());
            CHECK((a.pos.z-c.z)*side>.45f && !blocked(a.pos,g.bits));
        }
    }
}
void humans(Game &g) {
    g.walking=false;
    g.a[0].pos={40,40};g.a[0].deck=0;g.a[0].onCover=false;
    for(const int id:{clients,firstScav})for(float depth:{.20f,2.31f}) {
        const bool wide=depth>1;
        scene({obstacle(wide?1.24f:1.46f,depth)});
        npc(g,id,{0,3.26f});
        auto &v=g.a[id];
        auto &b=g.bots[id];
        vector<Vec> around{{0,-6},{6,-2},{6,2}};
        bool mounted=false,launched=false;
        for(int n=0;n<260;++n) {
            ++g.time;
            if(!b.crossing.moving)CHECK(nav::shortcut(g,id,around,b.goal,4.6f,nav::Intent::Hurry));
            else g.think(id);
            if(v.vault.active()) {
                CHECK(!g.fireGuard(id,0,14));
                launched=true;
            }
            if(v.onCover)mounted=true;
            if(n%9==0)roundTrip(g,id);
            clearBody(v,bits);
            if(launched && !b.crossing.moving)break;
        }
        CHECK(launched && mounted==wide && !b.crossing.moving && !v.vault.active());
        CHECK(v.pos.z<-.51f && !v.jump && !v.onCover && !v.deck);
        CHECK(around.size()==1 && nav::walkable(v.pos,around.back(),bits));
        v={};
    }
    scene({obstacle(.93f)});
    vector<Vec> around{{0,-6},{6,-2},{6,2}};
    npc(g,clients,spawn);
    auto &guard=g.a[clients];
    auto &b=g.bots[clients];
    b.order=Bot::Order::Peek;
    CHECK(!nav::shortcut(g,clients,around,b.goal,3,nav::Intent::Travel));
    b.order=Bot::Order::None;
    npc(g,firstScav,{0,-1});
    CHECK(!nav::shortcut(g,clients,around,b.goal,3,nav::Intent::Travel));
    CHECK(around.size()==3);
    g.a[firstScav]={};b.crossing={};
    CHECK(nav::shortcut(g,clients,around,b.goal,3,nav::Intent::Travel));
    CHECK(guard.vault.active());
    npc(g,firstScav,{.1f,.86f});
    auto &r=g.bots[firstScav];
    CHECK(!nav::shortcut(g,firstScav,around,r.goal,3,nav::Intent::Attack));
    g.a[clients]=g.a[firstScav]={};
    g.bots[clients]=g.bots[firstScav]={};
    scene({obstacle(2.4f)});
    for(int id:{clients,firstScav}) {
        npc(g,id,spawn);
        vector<Vec> path;
        CHECK(!nav::shortcut(g,id,path,{0,-6},4.3f,nav::Intent::Hurry));
        g.a[id]={};
    }
}


// Render the posed geometry, including legs, carried gear and trailing
// antennae. The movement capsule alone cannot detect a snagged extremity.
void checkMesh(const Renderer &r,float ground,int kind,int frame) {
    const auto &barrier=trial::layout(testDistrict).blocks.front();
    CHECK(!r.data.empty());
    for(const auto &v:r.data) {
        const auto &p=v.p;
        CHECK(std::isfinite(p.x+p.y+p.z));
        if(p.y>ground && p.y<ground+barrier.h && inside(Vec{p.x,p.z},barrier))
            throw std::runtime_error("Barrier clips form "+std::to_string(kind)+" frame "+std::to_string(frame)+
                                     " at height "+std::to_string(p.y-ground));
    }
}
// Test the mass path independently of skinning. Compression belongs
// before the push and after contact. Gravity never changes at the lip.
void timing(const Bot::Bound &lane,leap::Profile p) {
    const auto loaded=leap::pose(p,p.load-p.push(),lane.rail);
    const auto off=leap::pose(p,p.load,lane.rail);
    const auto touch=leap::pose(p,p.touchdown(),lane.rail);
    const auto hit=leap::pose(p,p.touchdown()+p.catchTicks(),lane.rail);
    CHECK(loaded.gather>.59f && loaded.drive<.01f && off.drive>.99f && off.gather<.22f);
    CHECK(touch.land<.01f && hit.land>.69f && hit.follow<hit.land);
    CHECK(leap::pose(p,p.duration()-1,lane.rail).land<.1f);
    float y,prior=0,vertical=0,gravity=0,speed=0;
    Vec previous=lane.origin;
    const Vec displacement=lane.dir*(lane.speed*tick);
    for(int i=0;i<=p.duration();++i) {
        const auto at=leap::sample(lane,p,i,y);
        const float pace=dist(previous,at)/tick;
        if(i>0)CHECK(dist(at-previous,displacement)<.00002f);
        if(!p.running)CHECK(dist(at,lane.origin)==0);
        if(i==p.load+1)speed=pace;
        if(i>p.load+1 && i<=p.touchdown()) {
            const float dv=y-prior-vertical;
            if(i==p.load+2)gravity=dv;
            CHECK(dv<0 && std::abs(dv-gravity)<.00001f);
            CHECK(std::abs(pace-speed)<.001f);
        }
        vertical=y-prior;
        prior=y;previous=at;
    }
    CHECK(dist(previous,lane.landing())<.001f && std::abs(prior-lane.end)<.001f);
}
void horrors(Game &g,Renderer &r) {
    const int guard=clients;
    for(int k=0;k<4+visitorCount;++k) {
        const int id=k<4?clients+1:firstVisitor;
        auto &a=g.a[id];
        auto &b=g.bots[id];
        const auto stage=[&]() {
            b={};a={};
            a.faction=2;a.hp=80;
            a.look=k<4?k<<4:8|((k-4)<<4);
            a.pos={0,nav::body(a).radius+1.f};
            b.goal={0,-10};
            b.alert=true;b.searchUntil=g.time+480;
            if(a.visitor()==Visitor::Moth)a.jump=.81f;
        };
        stage();
        const auto hull=nav::body(a);
        const auto &form=leap::profile(a);
        for(auto wall:{obstacle(.88f,.2f,-1),obstacle(.93f,.2f,-4),obstacle(2.4f),
                       obstacle(form.limit+.01f),obstacle(form.limit+.01f,.20f,-5)}) {
            scene({wall});stage();
            CHECK(!nav::tryLeap(g,id) && !a.leap);
        }
        scene({obstacle(.82f),{{0,0},8,.35f,1.2f,hull.height+.31f}});
        stage();
        CHECK(!nav::tryLeap(g,id));
        scene({obstacle(.91f)});
        stage();
        npc(g,guard,{0,-hull.radius-1.29f});
        CHECK(!nav::tryLeap(g,id));
        g.a[guard]={};
        // A jump command is relative to the body, never the quarry.
        // Test a jump beside a wall and a moving jump across open ground
        // with two simultaneous changes to the perceived target.
        for(float speed:{0.f,1.7f,6.75f}) {
            stage();
            scene(speed?vector<Block>{}:vector<Block>{obstacle(.97f)});
            a.speed=speed;
            a.yaw=.71f;
            const auto origin=a.pos;
            const auto facing=front(a.yaw);
            const auto before=a.jump;
            CHECK(nav::jump(g,id) && a.leap);
            const auto shape=leap::profile(a);
            timing(b.bound,shape);
            float peak=0;
            for(int n=1;n<shape.duration();++n,++g.time) {
                CHECK(a.leap==n && a.yaw==.71f && std::abs(a.speed-speed)<.0001f);
                CHECK(dist(a.pos,origin+facing*(speed*tick*n))<.00002f);
                if(!a.named()) {
                    const auto root=HollowRagdoll::Gait(a,g.time*tick).frame.center;
                    CHECK(dist(Vec{root.x,root.z},a.pos)<.00002f);
                }
                peak=std::max(peak,a.jump);
                if(n==shape.load || n==shape.load+shape.rise)b.goal={float(n),13};
                if(n%8==0)roundTrip(g,id);
                if(a.named())g.visitorTurn(id);
                else {const auto prior=a;g.think(id);g.perform(id,prior);}
            }
            CHECK(peak>1.27f && !a.leap && std::abs(a.jump-before)<.001f);
            CHECK(dist(a.pos,origin+facing*(speed*tick*shape.duration()))<.0001f);
        }
        stage();
        scene({{{0,a.pos.z},8,5,.4f,hull.height+.51f}});
        CHECK(!nav::jump(g,id));
        scene({obstacle(.8f)});
        stage();
        a.pos.z=hull.radius+5.9f;a.speed=6.7f;a.yaw=pi*.5f;
        CHECK(!nav::tryLeap(g,id));
        for(int tag:{0,-5})for(float height:{.68f,.95f,1.04f,form.limit-.005f}) {
            scene({obstacle(height,.20f,tag)});
            stage();
            CHECK(!nav::horrorWalk(a.pos,b.goal,bits,hull));
            a.pos.z=hull.radius+5.77f;
            b.goal={2.25f,-14}; // a pursuit off the launch axis
            for(int n=0;n<100 && !a.leap;++n,++g.time) {
                if(!nav::tryLeap(g,id))throw std::runtime_error("No runway "+std::to_string(k)+" tag "+
                    std::to_string(tag)+" h "+std::to_string(height)+" step "+std::to_string(n));
            }
            CHECK(a.leap==1 && a.runningLeap());
            const auto flight=leap::profile(a);
            CHECK(a.overRail==(tag==-5));
            CHECK((flight.arc>leap::profile(form,false,true).arc)==a.overRail);
            timing(b.bound,leap::profile(a));
            bool crossed=false,folded=false;
            for(int t=1;t<=flight.duration() && a.leap;++t) {
                ++g.time;
                const Actor before=a;
                CHECK(a.leap==t && a.action()==Gesture::Rest);
                if(t==flight.load && a.named()) {
                    const Vec noise={5,4};
                    g.disturb(id,0,noise,20,true,Game::Noise::Step);
                    CHECK(dist(noise,b.goal)<.01f && a.action()==Gesture::Rest);
                    roundTrip(g,id);
                }
                if(t%6==0)roundTrip(g,id);
                CHECK(std::abs(a.pos.x)<.0001f && a.yaw==0);
                const auto phase=leap::pose(a);
                if(phase.fold>.98f) {
                    CHECK((phase.rail>.95f)==a.overRail);
                    folded=true;
                    if(a.named()) {
                        VisitorPose pose(profile(a.visitor()).folio,g.time*tick);
                        pose.sample(a);
                        CHECK(pose.bound.fold>.98f && pose.attack==0);
                    } else {
                        HollowRagdoll::Gait pose(a,g.time*tick);
                        CHECK(pose.bound.fold>.98f && pose.snap==0);
                        for(int j=0;j<6;++j) {
                            auto foot=pose.frame.place(pose.plant(j,&g.bits)[4]);
                            CHECK(std::isfinite(foot.y) && foot.y>height);
                        }
                    }
                }
                r.data.clear();
                if(a.named())r.visitor(a,g.time*tick,{},nullptr,bits);
                else r.hollow(a,g.time*tick,{},nullptr,&bits);
                containReach(r.data,0,a.pos,bits,hull.lifted(a.jump));
                checkMesh(r,0,k,t);
                if(std::abs(a.pos.z)<hull.radius+.099f) {
                    CHECK(a.jump>height+.045f);
                    crossed=true;
                }
                if(a.named())g.visitorTurn(id);
                else {g.think(id);g.perform(id,before);}
                CHECK(nav::leapClear(before.pos,a.pos,before.floor(bits)+before.jump,
                                     a.floor(bits)+a.jump,bits,hull));
                CHECK(a.jump>=0 && a.jump<2.5f);
            }
            CHECK(crossed && folded && !a.leap && !a.overRail && a.pos.z<-hull.radius-.1f);
            CHECK(nav::fits(a.pos,bits,hull.lifted(a.jump)));
            CHECK(!nav::tryLeap(g,id));
        }
        for(int tag:{0,-5}) {
            scene({obstacle(.97f,.2f,tag)});
            stage();
            a.pos.z=hull.radius+5.77f;
            a.speed=k<4?gaitTable[k].chase:6.7f;
            b.goal={0,-14};
            b.distracted=g.time+120;
            if(a.named())g.encounter[id-firstVisitor]={};
            auto pursue=[&] {
                const auto prior=a;
                if(a.named())g.visitorTurn(id);
                else {g.think(id);g.perform(id,prior);}
                if(!a.leap && !prior.leap && a.visitor()!=Visitor::Moth)CHECK(a.stride!=prior.stride);
            };
            for(int n=0;n<120 && !a.leap;++n) {
                ++g.time;
                pursue();
                CHECK(a.speed>3.4f);
            }
            if(!a.runningLeap())throw std::runtime_error("Missing running bound "+std::to_string(k));
            timing(b.bound,leap::profile(a));
            while(a.leap) {
                ++g.time;
                if(a.leap%11==1)roundTrip(g,id);
                r.data.clear();
                if(a.named())r.visitor(a,g.time*tick,{},nullptr,bits);
                else r.hollow(a,g.time*tick,{},nullptr,&bits);
                containReach(r.data,0,a.pos,bits,hull.lifted(a.jump));
                checkMesh(r,0,k,a.leap);
                pursue();
                CHECK(a.speed>2.7f);
            }
            CHECK(!a.runningLeap() && !a.overRail && a.pos.z<-hull.radius-1.5f);
        }
        a={};b={};
    }
}

void fallenGear(Game &g) {
    g.choir={};g.haunt={};g.walking=false;
    for(int id:{clients,firstScav,firstVisitor,0}) {
        const bool porter=id==firstVisitor;
        const float lip=porter?1.03f:1.56f;
        scene({obstacle(lip,.28f,porter?-5:0)});
        g.bots={};g.a={};g.effects.clear();
        auto &a=g.a[id];
        if(porter) {
            a.faction=2;a.look=8|(int(Visitor::Porter)<<4);a.hp=80;
            a.pos={0,nav::body(a).radius+5.77f};
            auto &b=g.bots[id];
            b.goal={0,-14};b.alert=true;b.searchUntil=g.time+490;
            for(int n=0;n<100 && !a.leap;++n,++g.time)CHECK(nav::tryLeap(g,id));
            CHECK(a.leap);
            while(a.pos.z>.12f && a.leap)nav::advanceLeap(g,id);
            CHECK(a.leap && a.overRail);
        } else {
            if(id==firstScav)g.enterScav(0,spawn);
            else if(id)npc(g,id,spawn);
            else {a.pos=spawn;a.hp=maxHealth;}
            Player kit;
            kit.vy=3.9f;
            for(int t=0;t<64 && a.pos.z>.12f;++t)movement(a,kit,walk(),bits);
            CHECK(a.vault.active());
        }
        CHECK(std::abs(a.pos.z)<.14f && a.jump>lip);
        auto &looter=g.a[1];
        looter.hp=maxHealth;looter.pos=spawn;
        const int base=int(g.loot.size());
        g.damage(id,10000,1,Zone::Head);
        CHECK(!a.hp && !a.vault.active() && !a.leap);
        CHECK(int(g.loot.size())==base+1+(porter?carriedBags:0));
        CHECK(std::abs(g.loot.back().deck-lip)<.01f);
        Snapshot copy{};
        CHECK(decodeSnapshot(encodeSnapshot(g,0),copy));
        CHECK(std::abs(copy.deck[g.loot.size()-1]-lip)<.012f);
        for(int i=base;i<int(g.loot.size());++i)CHECK(g.reachable(1,i));
        CHECK(!g.effects.empty());
        const auto &death=g.effects.back();
        CHECK(death.kind==Fx::Fall && (porter?death.body.leap!=0:death.body.vault.active()));
        looter.pos={0,5};
        CHECK(!g.reachable(1,base));
    }
}
void manifestations(Game &g,Renderer &r) {
    for(bool choir:{true,false})for(int tag:{0,-5})
    for(float height:{.68f,.96f,1.04f,(choir?leap::choir:leap::tide).limit-.005f}) {
        g.choir={};g.haunt={};g.tideHunt={};g.pursuit={};g.a={};g.events.clear();
        scene({obstacle(height,.18f,tag)});
        auto &q=g.a[0];
        q.hp=maxHealth;q.pos={0,-11};
        auto &c=g.choir;
        auto &h=g.haunt;
        auto &pos=choir?c.pos:h.breach;
        auto &cross=choir?c.crossing:h.crossing;
        const auto hull=choir?nav::choirBody:nav::tideBody;
        const auto form=leap::profile(choir?leap::choir:leap::tide,tag==-5,true);
        pos={0,hull.radius+6.3f};
        q.pos={0,-14};
        if(choir) {
            h.choirAt=g.time-315;
            c.health=Choir::strength;c.enter(Choir::Hunt,g.time-100);c.bearing=31416;
            g.pursuit.quarry=0;g.pursuit.singAt=g.time+175;
        } else {
            // Let the decorative rift finish before measuring shell vertices.
            h.breachAt=g.time-Haunting::commit-130;h.stance=31416;
            g.tideHunt.jumps=2;g.tideHunt.quarry=0;g.tideHunt.nextJump=g.time;
        }
        bool airborne=false;
        for(int n=0;n<120 && !cross.phase;++n,++g.time) {
            if(choir)g.updateChoir();
            else g.undertide(g.time-h.breachAt);
        }
        CHECK(cross.frame()==1 && cross.running);
        timing(choir?g.pursuit.bound:g.tideHunt.bound,form);
        for(int frame=2;frame<=form.duration();++frame,++g.time) {
            const Vec prev=pos;
            const float before=cross.height();
            if(choir)g.updateChoir();
            else g.undertide(g.time-h.breachAt);
            CHECK(q.hp==maxHealth && !g.held(0));
            CHECK(!h.leapAt && (choir || g.tideHunt.jumps==2));
            CHECK(nav::leapClear(prev,pos,datum+before,datum+cross.height(),g.bits,hull));
            if(frame==form.duration())break;
            CHECK(cross.frame()==frame && cross.rail()==(tag==-5));
            r.data.clear();
            r.horrors(g,q.pos);
            checkMesh(r,datum,choir?13:14,frame);
            if(frame%5==0) {
                Snapshot s;
                CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
                const auto &other=choir?s.choir.crossing:s.haunt.crossing;
                CHECK(other.phase==cross.phase && other.lift==cross.lift);
            }
            if(std::abs(pos.z)<hull.radius+.09f) {
                airborne=true;
                CHECK(cross.height()>height+.09f);
                if(choir) {
                    ChoirPose pose(c,g.time,bits);
                    CHECK(pose.floor>datum+height+.09f && pose.bound.fold>.9f);
                    float hit=1;
                    CHECK(!c.contact({pos,pos,datum,datum+.7f},bits,hit,g.time));
                    CHECK(c.contact({pos,pos,datum+7,datum},bits,hit,g.time));
                }
            }
        }
        CHECK(airborne && !cross.phase && !cross.lift && pos.z<-hull.radius);
        CHECK(nav::fits(pos,bits,hull));
        cross.phase=255;
        Snapshot broken;
        CHECK(!decodeSnapshot(encodeSnapshot(g,0),broken));
    }
}
void jumpManifestations(Game &g) {
    scene({});
    for(bool choir:{true,false})for(float speed:{0.f,1.7f,6.75f}) {
        g.choir={};g.haunt={};g.tideHunt={};g.pursuit={};g.a={};
        const int source=choir?choirSource:tideSource;
        CHECK(!nav::jump(g,source));
        auto &c=g.choir;auto &h=g.haunt;
        auto &cross=choir?c.crossing:h.crossing;
        auto &pos=choir?c.pos:h.breach;
        auto &plan=choir?g.pursuit.bound:g.tideHunt.bound;
        const Vec start{-2,3};
        pos=start;
        if(choir) {
            h.choirAt=g.time-315;c.health=Choir::strength;
            c.enter(Choir::Hunt,g.time-100);c.bearing=7100;
        } else {
            h.breachAt=g.time-Haunting::commit-130;h.stance=7100;
        }
        // A fading running pose alone must never propel a stationary body.
        (choir?c.pace:h.pace)=212;
        if(speed)plan.step(g.time-1,speed*tick);
        else plan.step(g.time-2,6.1f*tick);
        const auto p=leap::profile(choir?leap::choir:leap::tide,false,speed>0);
        CHECK(nav::jump(g,source) && !nav::jump(g,source));
        timing(plan,p);
        const Vec facing{std::sin(.71f),std::cos(.71f)};
        float peak=0;
        for(int n=1;n<p.duration();++n) {
            CHECK(cross.frame()==n && cross.running==(speed>0));
            CHECK(dist(pos,start+facing*(speed*tick*n))<.00002f);
            peak=std::max(peak,cross.height());
            (choir?g.pursuit.goal:g.tideHunt.last)={float(n),-6};
            if(n%13==0) {
                Snapshot state;
                CHECK(decodeSnapshot(encodeSnapshot(g,0),state));
                const auto &seen=choir?state.choir.crossing:state.haunt.crossing;
                CHECK(seen.phase==cross.phase && seen.running==cross.running && seen.lift==cross.lift);
            }
            ++g.time;
            if(choir)g.updateChoir();
            else g.undertide(g.time-h.breachAt);
        }
        CHECK(!cross.phase && !cross.lift && peak>1.27f);
        CHECK(dist(pos,start+facing*(speed*tick*p.duration()))<.00002f);
        CHECK(!nav::jump(g,source));
    }
}
void runningManifestations(Game &g) {
    for(bool choir:{true,false})for(int tag:{-5,0}) {
        scene({obstacle(.94f,.18f,tag)});
        g.choir={};g.haunt={};g.tideHunt={};g.pursuit={};g.a={};
        auto &c=g.choir;auto &h=g.haunt;
        auto &cross=choir?c.crossing:h.crossing;
        auto &pos=choir?c.pos:h.breach;
        const auto hull=choir?nav::choirBody:nav::tideBody;
        pos={0,hull.radius+6.36f};
        if(choir) {
            h.choirAt=g.time-315;c.health=Choir::strength;c.enter(Choir::Hunt,g.time-100);
            c.bearing=31416;c.pace=165;g.pursuit.goal={0,-14};
        } else {
            h.breachAt=g.time-Haunting::commit-130;h.stance=31416;h.pace=215;g.tideHunt.last={0,-14};
        }
        const auto p=leap::profile(choir?leap::choir:leap::tide,tag==-5,true);
        bool jumped=false;
        for(int n=0;n<184;++n) {
            ++g.time;
            const auto prior=pos;
            CHECK(nav::crossBarrier(g,choir?choirSource:tideSource));
            CHECK(dist(prior,pos)>tick*3);
            if(cross.frame()==1)timing(choir?g.pursuit.bound:g.tideHunt.bound,p);
            if(cross.phase) {
                CHECK(cross.running && cross.rail()==(tag==-5));
                jumped=true;
                if(n%11==5) {
                    Snapshot state;
                    CHECK(decodeSnapshot(encodeSnapshot(g,0),state));
                    CHECK((choir?state.choir.crossing:state.haunt.crossing).running);
                }
            } else if(jumped)break;
        }
        CHECK(jumped && !cross.running && !cross.phase && pos.z<-hull.radius-1.5f);
    }
}
void fallingChoir(Game &g) {
    // A lethal hit above the bars should carry through to a safe,
    // searchable landing, without leaving a mid-air attack or body.
    scene({obstacle(1.04f,.18f,-5)});
    g.choir={};g.haunt={};g.pursuit={};g.a={};g.events.clear();
    auto &q=g.a[0];
    q.hp=maxHealth;q.pos={0,-11};
    auto &c=g.choir;
    c.pos={0,nav::choirBody.radius+6.3f};
    g.haunt.choirAt=g.time-315;
    c.health=Choir::strength;c.enter(Choir::Hunt,g.time-100);c.bearing=31416;
    g.pursuit.quarry=0;g.pursuit.singAt=g.time+175;
    for(int t=0;t<leap::choir.duration() && c.pos.z>0;++t) {
        ++g.time;
        g.updateChoir();
    }
    CHECK(c.crossing.rail() && c.crossing.height()>1.04f && c.pos.z<=0);
    const Vec end=g.pursuit.bound.landing();
    const auto count=g.loot.size();
    g.hurtChoir(0,Choir::strength);
    CHECK(c.stage==Choir::Collapse && g.loot.size()==count+1);
    CHECK(dist(g.loot.back().pos,end)<.001f);
    for(int t=0;t<Choir::decay;++t) {
        ++g.time;
        g.updateChoir();
        CHECK(q.hp==maxHealth && !g.held(0));
    }
    CHECK(c.stage==Choir::Gone && !c.crossing.phase && !c.crossing.lift);
    CHECK(dist(c.pos,end)<.001f && nav::fits(c.pos,bits,nav::choirBody));
    q.pos=end;
    CHECK(g.reachable(0,int(count)));
}
} // namespace
int main(int argc,char **argv) {
    try {
        auto renderer=std::make_unique<Renderer>();
        CHECK(argc==2);renderer->anatomy.read(argv[1]);
        districtsInPlay();
        yardFences();
        auto game=std::make_unique<Game>(364);
        auto &g=*game;
        CHECK(g.selectDistrict(testDistrict) && g.command(0,{Action::Deploy}));
        g.bits=bits;
        auto &m=trial::mutableLayout(testDistrict);
        m.stairs.clear();m.trunks.clear();m.bushes.clear();
        m.lifts.front()={{20,20},{0,1},0};
        auto &samples=terrain::samples[testDistrict];
        std::fill(std::begin(samples),std::end(samples),int16_t(datum*256));
        limits();
        speedVault(*renderer);
        ordinaryJump();
        mantle();
        closingGate();
        crowded(g,64);
        crowded(g,actors);
        latency(g);
        const float quiet=player(g,false,false),loud=player(g,true,false);
        CHECK(loud>quiet);
        player(g,true,false,true);
        player(g,false,true);
        humans(g);
        horrors(g,*renderer);
        manifestations(g,*renderer);
        jumpManifestations(g);
        runningManifestations(g);
        fallingChoir(g);
        fallenGear(g);
        std::cout<<"District traversal, prediction, AI shortcuts and 15 distinct creature leaps passed\n";
    } catch(const std::exception &e) {
        std::cerr<<e.what()<<"\n";
        return 1;
    }
    return 0;
}
