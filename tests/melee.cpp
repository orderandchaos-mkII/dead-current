#include "app.hpp"
#include "human-pose.hpp"
#include "foley.hpp"
#include <iostream>
#include <stdexcept>
using namespace dc;
using Op=Action;
#define CHECK(x) do {if(!(x))throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#x);}while(false)
namespace {
constexpr Vec groundZero{9.14f,-18.9f};
void set(Game &g,Grip kind,float distance=.93f) {
    CHECK(g.command(0,{Op::Deploy}));
    CHECK(g.command(1,{Op::Deploy}));
    for(int i=clients;i<actors;++i)g.a[i].hp=0;
    g.a[0].pos=groundZero;
    g.a[1].pos=groundZero+Vec{0,-distance};
    g.input[0]={};g.input[1]={pi};
    g.a[0].yaw=0;g.a[1].yaw=pi;
    if(kind==Grip::Fists)g.p[0].holstered=1;
    if(kind==Grip::Short) {
        auto &l=g.p[0].gear;
        l.arms[Holster]={Kite};
        l.active=Holster;
    }
    g.p[1].gear.clearGear();
    for(int i=0;i<2;++i)g.appearance(i);
    g.events.clear();
    g.nextRival=g.relief.checkAt=limit;
    CHECK(g.p[0].grip()==kind);
}
int heard(Game &g,Sound sound) {
    int num=0;
    for(auto &e:g.events)if(e.kind==sound)++num;
    return num;
}
void test(Grip grip,float gap,bool connects) {
    Game g(1986);
    set(g,grip,gap);
    auto &body=g.a[0];
    auto &p=g.p[0];
    auto &victim=g.a[1];
    if(grip!=Grip::Fists)p.gear.arms[p.gear.active].parts[4]=Laser;
    g.appearance(0);
    const auto rule=body.swing.rule();
    int charge=p.energy();
    auto pos=body.pos;
    // Ignore an invented target, amount or swing type from a client.
    CHECK(g.command(0,{Op::Melee,99,999}));
    CHECK(p.stam==100-rule.stamina);
    CHECK(!g.command(0,{Op::Melee}) && !g.command(0,{Op::Holster}));
    CHECK(!g.command(0,{Op::Reload}) && !g.command(0,{Op::Select,Sling}));
    g.input[0].fire=1;
    for(int i=1;i<rule.finish;++i) {
        CHECK(body.swing.frame==i);
        CHECK(body.laser==(grip!=Grip::Fists));
        CHECK(body.swing.valid());
        if(i<rule.strike)CHECK(victim.hp==maxHealth && !body.swing.contact);
        if(i==rule.strike+2) {
            Snapshot s;
            CHECK(decodeSnapshot(encodeSnapshot(g,1),s));
            CHECK(s.a[0].swing.frame==i && s.a[0].swing.grip==grip);
            CHECK(s.a[0].swing.contact==body.swing.contact);
            CHECK(s.a[0].laser==body.laser);
            if(connects) {
                CHECK(body.swing.contact);
                CHECK(std::abs(body.swing.pose().drive-1)<.001f);
            }
        }
        g.step();
    }
    CHECK(!body.swing.frame && body.pos.x==pos.x && body.pos.z==pos.z);
    CHECK(p.energy()==charge && !heard(g,Sound::Pulse));
    CHECK(heard(g,Sound::Swipe)==1 && heard(g,Sound::Contact)==int(connects));
    const auto &report=g.reports[1];
    CHECK(std::abs(report.loss[0][int(rule.cause)]-(connects?rule.power:0.f))<.001f);
    CHECK(victim.hp>0 && std::abs(maxHealth-victim.hp-report.total())<.001f);
    CHECK(g.command(0,{Op::Melee}));
}
void swingPoses() {
    // The rehearsal uses the real human pose with the original uniform.
    // A faction-only grip gate used to leave seven outfits motionless.
    for(int uniform=0;uniform<8;++uniform) {
        Actor a{};
        a.faction=!uniform?0:uniform<=3?1:scavFaction;
        a.look=uint8_t((uniform<=3?std::max(0,uniform-1):uniform-4)<<4);
        const HumanPose rest(a,0,true);
        a.swing.frame=uint8_t(a.swing.rule().strike);
        const HumanPose hit(a,0,true),held(a,0,true,1);
        CHECK(hit.melee.drive>.99f && held.melee.drive==0);
        CHECK(hit.hand.z>rest.hand.z+.26f && hit.aim.z<0);
        CHECK(hit.neck.z>rest.neck.z+.1f);
    }
}
void moves() {
    Game g(1986);
    set(g,Grip::Long);
    CHECK(g.command(0,{Op::Melee}));
    g.input[1].x=1;
    for(int i=0;i<25;++i)g.step();
    CHECK(g.a[1].hp==maxHealth && heard(g,Sound::Contact)==0);
    g.p[0].stam=1;
    for(int i=0;i<25;++i)g.step();
    CHECK(!g.command(0,{Op::Melee}) && g.problem==Problem::Winded);
    g.p[0].stam=60;g.p[0].reload=1;
    CHECK(!g.command(0,{Op::Melee}));
    g.p[0].reload=0;
    CHECK(g.command(0,{Op::Melee}));
    g.choir.captive=0;
    g.choir.stage=Choir::Hold;
    g.advanceMelee(0);
    CHECK(!g.a[0].swing.frame && !g.command(0,{Op::Melee}));
}
void gates() {
    for(int area=0;area<2;++area)for(int pass=0;pass<3;++pass) {
        Game g(1986);
        CHECK(g.selectDistrict(area));
        set(g,Grip::Long);
        auto door=world(g.bits).doors[0];
        g.a[0].pos=door+Vec{0,.65f};
        g.a[1].pos=door+Vec{0,-.64f};
        g.bits=WorldState(1,area);
        CHECK(g.command(0,{Op::Melee}));
        while(g.a[0].swing.frame) {
            if(g.a[0].swing.frame==11 && pass) {
                g.bits=WorldState(0,area);
                if(pass==2)g.bits.position(0,2);
            }
            g.advanceMelee(0);
        }
        if((g.a[1].hp==maxHealth)!=bool(pass))std::cerr<<area<<" "<<pass<<" aperture "<<g.bits.aperture(0)<<" hp "<<g.a[1].hp<<"\n";
        CHECK((g.a[1].hp==maxHealth)==bool(pass));
        CHECK(heard(g,Sound::Contact)==1);
        for(auto &e:g.events) if(e.kind==Sound::Contact) {
            CHECK(e.hit==!pass);
            if(pass)CHECK(e.tone==unsigned(ContactSound::Metal));
        }
    }
}
void hit() {
    for(int type=0;type<6;++type) {
        Game g(1986);set(g,Grip::Long);
        const auto &enemy=g.a[1];
        if(type==0 || type==1) {
            g.p[1].gear.worn[0]=type?Shell:Visor;
            g.appearance(1);
        } else if(type==2) {
            g.p[1].health.hp[0]=15;
            g.a[1].hp=g.p[1].health.vitality();
        } else if(type==3) {
            g.a[2]=g.a[1];g.a[2].pos.z-=.18f;
            g.a[0].pitch=-.36f;
        } else if(type==4) {
            g.a[clients]=g.a[1];g.a[clients].faction=2;g.a[clients].hp=100;
            g.a[1].hp=0;
        } else {
            g.a[1].pos=groundZero+Vec{0,.82f};
        }
        CHECK(g.command(0,{Op::Melee}));
        while(g.a[0].swing.frame)g.advanceMelee(0);
        if(type==0)CHECK(enemy.hp>maxHealth-26 && g.p[1].gear.wornLoss[0]);
        if(type==1)CHECK(enemy.hp==maxHealth-26 && !g.p[1].gear.wornLoss[0]);
        if(type==2) {
            CHECK(!enemy.hp && g.p[0].kills==1 && g.reports[1].outcome==End::Killed);
            CHECK(g.effects.size()==1 && g.effects[0].kind==Fx::Fall && g.effects[0].impulse.active());
            Snapshot s;
            CHECK(decodeSnapshot(encodeSnapshot(g,1),s) && s.report.loss[0][int(Harm::Stock)]==15);
        }
        if(type==3)CHECK(g.a[2].hp==maxHealth && g.reports[1].loss[1][int(Harm::Stock)]==26);
        if(type==4)CHECK(g.a[clients].hp==74);
        if(type==5)CHECK(enemy.hp==maxHealth && !heard(g,Sound::Contact));
    }
}
void crossing() {
    // Step back on the contact tick. The result must be independent of
    // which of the two players arrived on the server first.
    for(int j=0;j<3;++j) for(int who:{0,1}) for(int back:{0,1}) {
        Game g(1986);set(g,Grip(j),swings[j].reach+.14f);
        if(who) {
            std::swap(g.a[0],g.a[1]);
            std::swap(g.p[0],g.p[1]);
            std::swap(g.input[0],g.input[1]);
        }
        CHECK(g.command(who,{Op::Melee}));
        auto &s=g.a[who].swing;
        while(s.frame<swings[j].strike-1) g.step();
        g.input[1-who].z=-back;
        g.step();
        CHECK((g.a[1-who].hp==maxHealth)==bool(back));
        CHECK(heard(g,Sound::Contact)==1-back);
        CHECK(heard(g,Sound::Swipe)==1);
    }
}
void windup() {
    for(int i=0;i<3;++i)for(int latency:{2,8,14}) {
        Prediction prediction;
        Snapshot s{};
        s.a[0].pos=groundZero;s.a[0].hp=maxHealth;
        s.a[0].swing={Grip(i)};
        prediction.reconcile(s,0);
        prediction.anticipate(Grip(i));
        for(int frame=0;frame<latency;frame++) {
            prediction.sample({},0,tick);
            prediction.reconcile(s,0);
            auto pose=prediction.viewSwing();
            CHECK(pose.frame>0 && pose.frame<swings[i].strike && !pose.contact);
            CHECK(!prediction.actor.swing.frame && prediction.player.stam==s.player.stam);
        }
        auto &authoritative=s.a[0].swing;
        int previous=prediction.viewSwing().frame;
        for(int frame=1;frame<swings[i].finish;frame+=2) {
            authoritative.frame=uint8_t(frame);
            if(frame>=swings[i].strike)authoritative.contact=uint8_t(swings[i].strike);
            prediction.sample({},0,2*tick);
            prediction.reconcile(s,0);
            auto pose=prediction.viewSwing();
            CHECK(pose.valid() && pose.frame>=previous && pose.contact==authoritative.contact);
            if(frame>=swings[i].strike)CHECK(pose.frame==frame && !prediction.winding);
            previous=pose.frame;
        }
        authoritative={Grip(i)};
        prediction.reconcile(s,0);
        prediction.anticipate(Grip(i));
        for(int step=0;step<32;step++) prediction.sample({},0,tick);
        CHECK(!prediction.winding && !prediction.viewSwing().frame);
        prediction.anticipate(Grip(i));
        s.a[0].hp=0;prediction.reconcile(s,0);
        CHECK(!prediction.winding && !prediction.viewSwing().frame);
    }
}
void surfaces() {
    // Sample actual ground in both districts. A prone actor can make
    // contact with the floor. A standing swing over it stays silent.
    constexpr ContactSound expected[]={ContactSound::Hard,ContactSound::Metal,ContactSound::Water,
                                       ContactSound::Dirt,ContactSound::Wood};
    std::bitset<5> covered;
    for(int area:{0,1}) {
        Game g(1986);CHECK(g.selectDistrict(area));set(g,Grip::Fists);
        g.a[1].hp=0;
        auto &v=g.a[0];
        auto check=[&](ContactSound sound) {
            g.events.clear();
            g.p[0].stam=100;
            CHECK(g.command(0,{Op::Melee}));
            while(v.swing.frame)g.advanceMelee(0);
            CHECK(heard(g,Sound::Swipe)==1 && heard(g,Sound::Contact)==1);
            for(auto &e:g.events)if(e.kind==Sound::Contact)
                CHECK(!e.hit && !e.mass && e.tone==uint8_t(sound));
        };
        v.pose=2;v.pitch=-1.43f;
        for(int x=-70;x<=70;x+=2)for(int z=-70;z<=70;z+=2) {
            Vec p{float(x),float(z)};
            auto floor=ground(p,g.bits);
            if(covered[floor] || blocked(p,g.bits,.81f) ||
               ground(p+Vec{0,-.17f},g.bits)!=floor)continue;
            v.pos=p;
            check(expected[floor]);
            covered.set(floor);
        }
        v.pose=0;v.pitch=0;v.yaw=0;
        bool tree=false;
        for(auto &trunk:world(g.bits).trunks) {
            if(trunk.h<2.1f)continue;
            v.pos=Vec{trunk.x,trunk.z+.62f+trunk.d*.5f};
            if(blocked(v.pos,g.bits,.4f)) continue;
            check(ContactSound::Wood);
            tree=true;
            break;
        }
        CHECK(tree);
    }
    CHECK(covered.all());
}
void audio() {
    Mixer mix;
    Game g(1986);set(g,Grip::Fists);
    for(Sound kind:{Sound::Swipe,Sound::Contact}) {
        int types=kind==Sound::Swipe ? 3 : int(ContactSound::Count);
        for(int tone=0;tone<types;++tone) {
            std::bitset<4> variations;
            for(int i=0;i<4;++i) {
                g.emit(kind,0,groundZero,1);
                auto &evt=g.events.back();evt.tone=uint8_t(tone);
                CHECK(evt.take<4 && !variations.test(evt.take));
                variations.set(evt.take);
                const auto &sample=mix.sampleFor(evt);
                CHECK(sample==mix.originals->clips[(kind==Sound::Swipe ? foley::swipe : foley::contact)+tone][evt.take]);
                float peak=0;
                int leading=-1;
                for(int n=0;n<int(sample.size());++n) {
                    CHECK(std::isfinite(sample[n]));
                    peak=std::max(peak,std::abs(sample[n]));
                    if(leading<0 && peak>.018f)leading=n;
                }
                CHECK(leading>=0 && leading<(kind==Sound::Swipe ? 1450 : 384));
                CHECK(peak>.25f && peak<=1);
            }
            auto &e=g.events.back();
            auto ear=g.a[1];
            ear.pos=groundZero+Vec{16,0};
            for(auto &v:mix.voices)v={};
            mix.sound(e,ear,1,g.bits);
            auto audible=[&](){return std::any_of(mix.voices.begin(),mix.voices.end(),
                [&](const Mixer::Voice &v){return v.data==&mix.sampleFor(e) && v.rate==1;});};
            CHECK(!audible());
            ear.pos=groundZero+Vec{1.5f,0};
            mix.sound(e,ear,1,g.bits);
            CHECK(audible());
        }
    }
}
void controls() {
    App app(1986);
    auto &g=app.game;
    set(g,Grip::Long);
    app.alive=true;app.show(Raid);app.focused=true;
    auto key=[&](SDL_Scancode code) {
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.scancode=code;
        app.event(event);
    };
    key(SDL_SCANCODE_J);CHECK(app.pack().holstered && app.pack().grip()==Grip::Fists);
    for(int j=0;j<15;++j)g.step();
    SDL_Event tap{};tap.type=SDL_EVENT_MOUSE_BUTTON_DOWN;tap.button.button=SDL_BUTTON_LEFT;
    app.event(tap);
    CHECK(app.me().swing.frame && !app.fire && !app.fired);
    for(int j=0;j<33;++j)g.step();
    key(SDL_SCANCODE_2);CHECK(!app.pack().holstered && app.pack().grip()==Grip::Long);
    for(int j=0;j<15;++j)g.step();
    tap.button.button=SDL_BUTTON_MIDDLE;
    app.event(tap);CHECK(app.me().swing.frame);
    while(app.me().swing.frame)g.step();
    key(SDL_SCANCODE_Y);CHECK(app.me().swing.frame);
    app.me().swing.frame=63;
    Snapshot s;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));
}
}
int main() {
    try {
        for(int i=0;i<3;++i) {
            const auto &r=swings[i];
            test(Grip(i),.76f,true);
            test(Grip(i),r.reach+.14f,true);
            test(Grip(i),r.reach+.21f,false);
        }
        swingPoses();moves();gates();hit();controls();crossing();windup();surfaces();audio();
        std::cout<<"Melee distance, grip, contact, timing, doors, damage, audio, controls and replication passed\n";
    } catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
}
