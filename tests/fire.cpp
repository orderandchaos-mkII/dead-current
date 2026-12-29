#include "game.hpp"
#include "field-lanes.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace dc;
namespace {
Item frame=None;
#define CHECK(e) do { if(!(e)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #e); } while(false)
bool near(float x,float y,float tolerance=.0001f) {return std::abs(x-y)<tolerance;}
float dot(Vec a,Vec b) {return a.x*b.x+a.z*b.z;}

// Use deployed players and the real district broad phase. Leave the firing
// lanes clear of random patrols, other arrivals and the exchange timer.
std::unique_ptr<Game> range(int district=mapSize::first) {
    auto g=std::make_unique<Game>(1245);
    CHECK(g->selectDistrict(district));
    for(int i:{0,1}) {
        CHECK(g->command(i,{Action::Deploy}));
        g->p[i].gear={};
    }
    for(int i=clients;i<actors;++i)g->a[i].hp=0;
    g->nextRival=g->relief.musterAt=g->relief.checkAt=limit;
    g->switchboard={};
    g->invocation={};
    g->time=570;
    g->events.clear();
    g->effects.clear();
    return g;
}
Kit &equip(Game &g,Item item,Item ammo=None) {
    frame=item;
    auto &l=g.p[0].gear;
    l.active=fits(item);
    auto &kit=l.arms[l.active];
    kit={item};
    if(ammo!=None)kit.choose(ammo);
    kit.charge=kit.capacity();
    CHECK(kit.valid());
    g.a[0].swing={g.p[0].grip()};
    return kit;
}
void aim(Game &g,Vec from,Vec to,float y=1.27f) {
    CHECK(!blocked(from,g.bits) && !blocked(to,g.bits));
    auto &a=g.a[0],&b=g.a[1];
    a.pos=from;
    b.pos=to;
    // Trace fixtures test exact sight lines. Pre-align the sights, then
    // compensate for the same visible drift a player would see.
    g.p[0].shoulder=1;
    g.input[0].ads=1;
    const auto aimOffset=shooterAngles(g.p[0],g.time,a.pose);
    g.input[0].yaw=a.yaw=-aimOffset.x+std::atan2(to.x-from.x,from.z-to.z);
    g.input[1].yaw=b.yaw=a.yaw+pi;
    const float d=dist(from,to),drop=g.p[0].kit().pulse().drop(d);
    g.input[0].pitch=a.pitch=-aimOffset.z+std::atan2(elevation(to,g.bits)+y+drop-a.eye(g.bits),d);
}
int count(const Game &g,Sound kind) {
    return int(std::count_if(g.events.begin(),g.events.end(),[&](const Event &e){return e.kind==kind;}));
}
int count(const Game &g,Fx kind) {
    return int(std::count_if(g.effects.begin(),g.effects.end(),[&](const Strike &s){return s.kind==kind;}));
}
void report(const Game &g,bool hit) {
    CHECK(count(g,Sound::Pulse)==1);
    for(auto &e:g.events)if(e.kind==Sound::Pulse) {
        const int index=frameIndex(frame);
        CHECK(e.tone==index+(index>=3) && e.hit==hit && e.who==0);
        CHECK(e.mass==g.a[0].pose && e.take<4 && near(e.volume,g.p[0].kit().reportGain()));
        CHECK(e.muzzle==g.p[0].kit().parts[2] && e.timbre==g.p[0].kit().reportTone());
    }
    CHECK(g.p[0].shotAge==0 && near(g.p[0].cd,g.p[0].kit().cycleTicks()*tick));
}
vector<Strike> fire(Game &g,bool hit) {
    const int charge=g.p[0].energy();
    g.pulse(0);
    report(g,hit);
    const auto n=g.effects.size();
    g.pulse(0);
    CHECK(g.effects.size()==n && count(g,Sound::Pulse)==1 && g.p[0].energy()==charge-1);
    vector<Strike> trails;
    for(const auto &s:g.effects) {
        CHECK(s.valid());
        if(s.kind>Fx::Contact)continue;
        CHECK(s.owner==0 && s.frame==g.time && s.round==g.round);
        for(const auto &t:trails)CHECK(s.seed!=t.seed && dist(s.to,t.to)>.0001f);
        trails.push_back(s);
    }
    CHECK(trails.size()==(scatterLoad(g.p[0].kit().ammo())?8:1));
    return trails;
}

void distances(int district) {
    const Vec start=field::range[district];
    for(bool shortRange:{false,true}) {
        auto game=range(district);
        auto &g=*game;
        const auto &k=equip(g,shortRange?Vesper:Keel);
        const Vec from=shortRange?field::chase[district]:start;
        const Vec to=shortRange?from+Vec{11,0}:field::target[district];
        CHECK(clear(from,to,g.bits));
        aim(g,from,to);
        const auto trail=fire(g,true).front();
        const float d=dist(trail.from,trail.to);
        CHECK(trail.kind==Fx::Contact && d>(shortRange ? 10.5f:126.5f));
        CHECK(trail.lift>0);
        CHECK(near(maxHealth-g.a[1].hp,std::round(k.power()*k.pulse().retained(d))));
        CHECK(near(g.reports[1].total(),maxHealth-g.a[1].hp));
        CHECK(near(trail.lift,k.pulse().drop(d)*.25f,.002f));
    }
}
void cover(int district) {
    auto game=range(district);
    auto &g=*game;
    equip(g,Lumen);
    const auto &door=world(g.bits).doors.front();
    const Vec axis=door.crosswise?Vec{1,0}:Vec{0,1};
    const Vec offset=axis*.84f+Vec{axis.z,axis.x}*.12f;
    g.bits.doors=0;
    aim(g,door+offset,door-offset);
    auto &past=g.history[(g.time-3)%g.history.size()];
    past.pose=g.a;
    past.frame=g.time-3;
    past.bits=g.bits;
    for(int i:{0,1})past.life[i]=g.user[i].runs;
    g.rewindTicks[0]=3;
    g.bits.doors=1; // open now, closed when the shot happened
    auto closed=std::make_unique<Game>(g);
    const auto stop=fire(*closed,false).front();
    CHECK(stop.kind==Fx::Surface && closed->a[1].hp==maxHealth);
    CHECK(dot(stop.normal,axis)>.999f && near(stop.ny,0));
    const Vec line=stop.to-stop.from;
    const Vec reflected=line-stop.normal*(2*dot(line,stop.normal));
    CHECK(dot(line,axis)<0 && dot(reflected,axis)>0 && near(reflected.len(),line.len()));
    // Rewind uses both the old leaf and the old player, with life guard.
    past.bits=g.bits;
    g.a[1].pos=g.a[1].pos+Vec{axis.z,axis.x}*1.4f;
    auto replaced=std::make_unique<Game>(g);
    replaced->history[(g.time-3)%g.history.size()].life[1]++;
    fire(*replaced,false);
    CHECK(replaced->a[1].hp==maxHealth && fire(g,true).front().kind==Fx::Contact);

    // Add one measured sheet in the clear lane and test its surface,
    // attenuation and penetration independently of the district walls.
    auto glass=range(district);
    auto &k=equip(*glass,Lumen);
    const Vec origin=field::chase[district]+Vec{6,0};
    auto &solids=trial::mutableLayout(district).blocks;
    solids.push_back({origin-Vec{2.4f,0},.10f,1.6f,2.7f,0,1});
    resetSpatial(district);
    aim(*glass,origin,origin-Vec{4.8f,0});
    const auto mark=fire(*glass,true).front();
    CHECK(mark.kind==Fx::Surface && mark.normal.x>.99f && count(*glass,Fx::Blood)==1);
    const float passed=(maxHealth-glass->a[1].hp)/k.power();
    CHECK(passed>.82f && passed<.91f);
    solids.pop_back();
    resetSpatial(district);
}

constexpr Vec aisle=field::yard;
float pattern(Item gun,Item load,Item wave=None) {
    auto game=range();
    auto &g=*game;
    g.a[1].hp=0;
    g.a[0].pos=aisle;
    g.a[0].yaw=0;
    g.input[0].pitch=0;
    auto &k=equip(g,gun,load);
    g.p[0].shoulder=1; // isolate the shell's pattern from the hip cone
    k.parts[2]=wave;
    CHECK(k.valid());
    const auto rays=fire(g,false);
    float radius=0;
    // Recover the angular extent from the impacts themselves. A close
    // shelf and a distant wall should give the same angle after drop.
    for(auto &s:rays) {
        const float travel=s.from.z-s.to.z;
        CHECK(travel>.5f);
        const float y=s.h-s.y+k.pulse().drop(dist(s.from,s.to));
        radius=std::max(radius,std::hypot(s.to.x-s.from.x,y)/travel);
    }
    CHECK(near(radius,k.scatterRadius(1)*std::sqrt(7.36f/8),.003f));
    return radius;
}
void pellets(Item gun) {
    const float buck=pattern(gun,Buck);
    CHECK(pattern(gun,SaltShot)>1.3f*buck && pattern(gun,Buck,Choke)<.6f*buck);
    CHECK(pattern(gun,Slug)<.002f && pattern(gun,Furnace)<.002f);
    auto game=range();
    auto &g=*game;
    const auto &k=equip(g,gun,SaltShot);
    aim(g,aisle,aisle-Vec{0,1.55f});
    const auto full=k.power();
    const auto rays=fire(g,true);
    CHECK(count(g,Fx::Contact)==8 && count(g,Fx::Blood)==1);
    CHECK(near(g.a[1].hp,maxHealth-std::round(full)) && near(g.reports[1].total(),std::round(full)));
    for(auto &r:rays)CHECK(r.strength==std::round(full/8*.067f*32));
    const Vec before=g.a[1].pos;
    CHECK(g.knock[1].z<-2 && near(g.knock[1].x,0));
    for(int i=0;i<48;++i)g.displace();
    CHECK(!g.knock[1].len() && before.z-g.a[1].pos.z>.22f && before.z-g.a[1].pos.z<.54f);

    // Deliberately catch just the outside of the pattern on an unprotected
    // head. No individual fragment may inherit the single-shot head floor.
    auto edge=range();
    equip(*edge,gun,SaltShot);
    aim(*edge,aisle,aisle-Vec{0,2},1.625f);
    bool grazed=false;
    for(int mm=176;mm<=348 && !grazed;mm+=2) {
        auto shot=std::make_unique<Game>(*edge);
        shot->a[1].pos.x+=mm*.001f;
        shot->pulse(0);
        if(count(*shot,Fx::Contact)!=1)continue;
        report(*shot,true);
        CHECK(shot->p[1].lastZone==Zone::Head && near(maxHealth-shot->a[1].hp,std::round(full/8)));
        grazed=true;
    }
    CHECK(grazed);
}
void blast() {
    auto game=range();
    auto &g=*game;
    equip(g,Breaker);
    aim(g,aisle,aisle-Vec{0,1.65f});
    auto shield=std::make_unique<Game>(g);
    auto &armour=shield->p[1].gear;
    armour.worn[Body-Head]=Carapace;
    fire(*shield,true);
    CHECK(count(*shield,Sound::PlateHit)==1 && count(*shield,Fx::Contact)==8);
    CHECK(armour.wornLoss[Body-Head]==39 && shield->a[1].hp>0 && shield->knock[1].z<-5);
    // A second shooter in the same tick must not stack unbounded velocity.
    auto &second=shield->a[2];
    second=shield->a[0];
    second.pos.x+=.68f;
    second.yaw=std::atan2(-.68f,1.65f);
    shield->p[2].gear=shield->p[0].gear;
    shield->p[2].gear.arms[shield->p[2].gear.active].choose(SaltShot);
    shield->input[2].pitch=std::atan2(1.27f-1.62f,std::hypot(.68f,1.65f));
    shield->p[2].shoulder=1;
    shield->pulse(2);
    CHECK(count(*shield,Fx::Contact)==16 && shield->a[1].hp>0 && near(shield->knock[1].len(),7.8f));
    // Resolve the whole pattern before the first death can expose a bystander.
    g.a[2]=g.a[1];
    g.a[2].pos.z-=1;
    g.p[1].health.hp[1]=85;
    g.a[1].hp=g.p[1].health.vitality();
    fire(g,true);
    CHECK(g.a[1].hp<=0 && g.a[2].hp==maxHealth && count(g,Fx::Fall)==1 && count(g,Fx::Contact)==8);
    for(auto &s:g.effects)if(s.kind==Fx::Fall)CHECK(s.impulse.active());

    // A blocked axis loses its impulse. Opening the gate later cannot
    // release a stored shove from behind the leaf.
    auto wall=range();
    equip(*wall,Breaker,Slug);
    const auto &d=world(wall->bits).doors.front();
    const Vec axis=d.crosswise?Vec{1,0}:Vec{0,1};
    wall->bits.doors=0;
    aim(*wall,d+axis*2.2f,d+axis*.496f);
    const Vec start=wall->a[1].pos;
    fire(*wall,true);
    CHECK(dot(wall->knock[1],axis)<-3);
    wall->displace();
    CHECK(wall->knock[1].len()==0 && dist(start,wall->a[1].pos)<.0001f);
    wall->bits.doors=1;
    wall->displace();
    CHECK(dist(start,wall->a[1].pos)<.0001f);
}

void accuracy() {
    auto game=range();
    auto &g=*game;
    auto &p=g.p[0];
    auto &a=g.a[0];
    g.a[1].hp=0;
    a.pos=aisle;
    for(Item f:frames) {
        const Kit &k=equip(g,f);
        const auto d=k.dispersion();
        p.shoulder=p.bloom=p.unsettled=0;
        const auto h=k.handling();
        const float hip=p.spread(0);
        CHECK(near(hip,d.hip*.001f) && p.spread(2)<p.spread(1) && p.spread(1)<hip);
        const int ticks=(h.ms*60+999)/1000;
        for(int i=1;i<=ticks;++i) {
            p.steady(a,true);
            CHECK((p.spread(0)<.0000001f)==(i==ticks));
            if(i==1)CHECK(p.spread(0)>hip*.9f);
        }
        CHECK(near(k.raise(0,true,h.ms*.001f),.95f) && p.spread(0)==0);
        const auto drift=shooterAngles(p,g.time);
        CHECK(drift.len()>0 && shooterAngles(p,g.time,2).len()<drift.len());
        p.bloom=d.impulse;
        for(int i=1;i<=d.resetTicks();++i) {
            p.shotAge=i*tick;
            p.steady(a,true);
            CHECK((p.bloom==0)==(i==d.resetTicks()));
        }
        a.speed=5;
        p.steady(a,true);
        CHECK(p.spread(0)>.16f*hip);
        a.speed=0;
        p.steady(a,true);
        CHECK(p.spread(0)>0);
        for(int i=0;i<11;++i)p.steady(a,true);
        CHECK(p.spread(0)<.00001f);
        a.jump=.1f;
        p.steady(a,false);
        CHECK(p.spread(0)>hip);
        a.jump=0;
    }
    auto &k=equip(g,Lumen);
    p.shoulder=p.unsettled=p.bloom=0;
    const auto stock=k.dispersion();
    const auto standard=k.handling();
    k.parts[4]=Laser;
    CHECK(p.spread(0)<stock.hip*.0007f && k.handling().mrad>standard.mrad);
    k.parts[4]=None;
    k.parts[6]=Rake;
    CHECK(k.handling().ms<standard.ms && k.handling().mrad>standard.mrad);
    k.parts[6]=Post;
    CHECK(k.handling().ms>standard.ms && k.dispersion().resetTicks()<stock.resetTicks());
    k.parts[6]=None;
    // Recover the spread from real impacts. The expected mean squared
    // radius on a uniform disk is 1/2, with no favoured direction.
    a.yaw=g.input[0].pitch=0;
    auto sample=[&](int sequence) {
        g.time=1000+sequence;
        g.effects.clear();
        g.events.clear();
        p.kick={};
        p.cd=p.bloom=0;
        k.charge=k.capacity();
        g.pulse(0);
        CHECK(!g.effects.empty() && near(p.bloom,stock.impulse));
        auto &s=g.effects.front();
        const float travel=s.from.z-s.to.z;
        CHECK(travel>.3f);
        const float y=s.h-s.y+k.pulse().drop(dist(s.from,s.to));
        return Vec{s.to.x-s.from.x,y}*(1000.f/(travel*stock.hip));
    };
    const auto first=sample(1);
    CHECK(dist(sample(1),first)==0);
    g.raidSeed++;
    CHECK(dist(sample(1),first)>.01f);
    float square=0;
    Vec centre{};
    for(int i=0;i<1024;++i) {
        const Vec q=sample(i);
        CHECK(q.len()<1.003f);
        square+=dot(q,q);
        centre=centre+q;
    }
    CHECK(near(square/1024,.5f,.04f) && centre.len()/1024<.055f);
}

void recoil() {
    auto game=range();
    game->a[1].hp=0;
    game->a[0].pos=aisle;
    auto shot=[&](Item gun,int stance,bool ads,bool braced) {
        auto trial=std::make_unique<Game>(*game);
        auto &k=equip(*trial,gun);
        if(braced) {
            k.parts[5]=Walnut;
            k.parts[6]=Post;
            k.parts[7]=Cradle;
        }
        trial->a[0].pose=stance;
        trial->input[0].ads=ads;
        trial->p[0].shoulder=float(ads); // Compare fully shouldered shots.
        fire(*trial,false);
        auto &kick=trial->p[0].kick;
        const float instant=kick.shift.z;
        kick.settle();
        const float rise=kick.shift.z;
        CHECK(rise>instant && instant>0 && kick.valid());
        for(int i=0;i<90;++i)kick.settle();
        CHECK(kick.shift.len()<.0001f && kick.spring.len()<.0001f);
        return rise;
    };
    const auto hip=shot(Breaker,0,false,false);
    CHECK(shot(Toll,0,false,false)>hip && shot(Lumen,0,false,false)<hip*.5f);
    CHECK(shot(Breaker,1,true,false)<hip*.7f && shot(Breaker,2,false,false)<hip*.63f);
    CHECK(shot(Breaker,0,false,true)<hip*.65f);
}

int cadence(Item gun,bool modified) {
    auto game=range();
    auto &g=*game;
    auto &k=equip(g,gun);
    if(modified) {
        k.parts[2]=Veil;
        k.parts[3]=Cascade;
        k.parts[4]=Laser;
        if(!isSidearm(gun)) {
            k.parts[6]=Rake;
            k.parts[8]=Stub;
        }
    }
    CHECK(k.valid());
    g.a[0].pos=aisle;
    g.a[1].hp=0;
    const int full=k.capacity();
    const float cycle=k.cooldown();
    auto step=[&](bool trigger) {
        g.events.clear();
        g.effects.clear();
        g.input[0].fire=trigger;
        g.step();
        const bool shot=count(g,Sound::Pulse)>0;
        if(shot)report(g,false);
        CHECK(g.p[0].triggerHeld==trigger);
        CHECK(g.a[0].laser==modified);
        return shot;
    };
    CHECK(step(true) && k.charge==full-1);
    CHECK(g.p[0].kick.shift.z>0 && g.p[0].kick.valid());
    int wait=0;
    do {
        ++wait;
        const bool fired=step(true);
        if(fired)break;
        CHECK(k.charge==full-1 && wait<90);
    } while(g.p[0].cd>0);
    CHECK(wait==k.cycleTicks());
    CHECK(wait*tick>=cycle-.0001f && wait*tick<=cycle+tick+.0001f);
    if(k.semiAuto()) {
        CHECK(k.charge==full-1 && !step(true) && !step(false));
        CHECK(step(true));
    }
    CHECK(k.charge==full-2);
    return wait;
}

// Count actual replicated events against their expected simulation tick.
// Reloading immediately after a pump/bolt shot queues the magazine sound.
void load(Game &g,bool change) {
    auto &b=g.p[0];
    const auto &k=b.kit();
    const auto &l=b.gear;
    const int before=k.charge,amount=l.reloadAmount(change);
    const Item previous=k.ammo(),next=change?l.nextCharge(l.active):l.reserveType(l.active);
    const float span=k.reloadSeconds(amount)*(1+1.38f*b.health.armLoad());
    const float lead=std::max(0.f,k.cycleEnd()-b.shotAge);
    g.events.clear();
    CHECK(amount && g.command(0,{Action::Reload,int(change)}));
    CHECK(b.reloadCount==amount && near(b.reloadSpan,span) && near(b.reload,span+lead));
    CHECK(!g.command(0,{Action::Reload}) && g.problem==Problem::Busy);
    vector<std::pair<float,Handle>> cues;
    if(k.frame==Breaker) {
        for(int i=0;i<amount;++i)cues.emplace_back(.16f+.7f*(i+.5f)/amount,Handle::Feed);
        cues.emplace_back(.92f,Handle::Lock);
    } else if(k.frame==Toll) {
        cues={{.19f,Handle::Hinge},{.58f,Handle::Feed},{.84f,Handle::Lock}};
    } else {
        cues={{.23f,Handle::Release},{.67f,Handle::Seat},{.84f,Handle::Rack}};
    }
    int elapsed=0,magazines=0;
    size_t index=0;
    auto timed=[&](float f) {
        float delay=elapsed*tick-(lead+f*span);
        return delay>=-.0001f && delay<=tick+.0001f;
    };
    while(true) {
        for(const auto &e:g.events)if(e.who==0) {
            CHECK(e.kind!=Sound::Pulse);
            if(e.kind==Sound::Mag) {
                CHECK(++magazines==1 && timed(0) && e.hit==amount && e.tone==frameIndex(k.frame));
                CHECK(e.mass==std::round(span*20));
            } else if(e.kind==Sound::Handling) {
                CHECK(magazines==1 && index<cues.size());
                const auto cue=cues[index++];
                CHECK(timed(cue.first) && e.tone==handlingTone(k.frame,cue.second));
            }
        }
        if(!b.reload)break;
        CHECK(g.a[0].laser==k.laser() && k.charge==before && k.ammo()==previous);
        g.events.clear();
        g.effects.clear();
        g.pulse(0);
        CHECK(g.effects.empty() && !count(g,Sound::Pulse));
        CHECK(++elapsed<480);
        g.step();
    }
    CHECK(timed(1) && index==cues.size() && magazines==1);
    CHECK(!b.changeLoad && !b.reloadCount && !b.reloadSpan && k.ammo()==next);
    CHECK(k.charge==(change?0:before)+amount && l.valid());
}

void reloads(Item gun) {
    auto game=range();
    auto &g=*game;
    auto &b=g.p[0];
    auto &k=equip(g,gun);
    g.a[0].pos=aisle;
    g.a[1].hp=0;
    k.parts[4]=Laser;
    k.parts[5]=Spur;
    CHECK(k.valid());
    b.gear.set(0,k.ammo(),false,0,k.capacity());
    fire(g,false);
    load(g,false);
    CHECK(k.charge==k.capacity() && b.reserve()==k.capacity()-1);
    // The duration and insert cues must also stretch with an injured arm.
    b.health.fracture(Zone::LeftArm);
    k.charge=1;
    load(g,false);
    CHECK(!b.reserve() && k.charge==k.capacity());
    CHECK(!g.command(0,{Action::Reload,1}) && g.problem==Problem::NoAmmo);

    // Start partly full. Each Shift+R chooses the next payload in the
    // weapon family and returns every remaining round to a real stack.
    const auto kinds=ammoTypes(gun);
    k.charge=1;
    for(int i=0;i<4;i++)b.gear.set(i,kinds[i],false,0,2);
    const float kg=b.load();
    for(int i:{2,3,0,1}) {
        load(g,true);
        CHECK(k.ammo()==kinds[i] && near(b.load(),kg));
        for(int j=0;j<4;j++) {
            int total=b.gear.count(kinds[j])+(i==j?k.charge:0);
            CHECK(total==2+(j==1));
        }
    }
}

void empty() {
    auto game=range();
    auto &g=*game;
    auto &k=equip(g,Breaker);
    k.parts[4]=Laser;
    k.charge=0;
    g.appearance(0);
    CHECK(g.a[0].laser);
    g.a[0].pos=aisle;
    g.a[1].hp=0;
    g.pulse(0);
    CHECK(!count(g,Sound::Pulse) && g.effects.empty() && !g.p[0].cd);
    CHECK(!g.command(0,{Action::Reload}) && g.problem==Problem::NoAmmo);
    g.p[0].gear.set(0,Slug,false,0,5);
    load(g,false);
    CHECK(k.ammo()==Slug && k.charge==5);
}

void guard() {
    auto game=range();
    auto &g=*game;
    constexpr int id=clients;
    frame=Breaker;
    auto &b=g.bots[id];
    b.issued={frame};
    b.firedRounds=b.issued.capacity();
    b.cd=.1f;
    b.dazed=0;
    g.a[id]=g.a[0];
    g.a[id].faction=1;
    g.reloadNPCs();
    CHECK(!count(g,Sound::Mag));
    b.cd=0;
    g.reloadNPCs();
    CHECK(count(g,Sound::Mag)==1 && b.magAt==g.time);
    for(int i=0;i<180;++i) {
        ++g.time;
        g.reloadNPCs();
    }
    CHECK(!b.firedRounds && b.magAt<0 && count(g,Sound::Mag)==1);
    CHECK(count(g,Sound::Handling)==6);
    int feeds=0;
    for(auto &e:g.events)if(e.kind==Sound::Handling) {
        CHECK(e.who==id && e.tone==handlingTone(frame,feeds<5?Handle::Feed:Handle::Lock));
        ++feeds;
    }
}
} // namespace

int main() try {
    for(int i:dc::mapSize::rotation) {
        distances(i);
        cover(i);
    }
    for(auto f:{Breaker,Toll})pellets(f);
    blast();
    accuracy();
    recoil();
    empty();
    guard();
    for(auto f:frames) {
        CHECK(cadence(f,true)<cadence(f,false));
        reloads(f);
    }
    std::cout<<"District firing, rewind, cover, pellet groups, knockback, triggers and reload cues passed\n";
} catch(const std::exception &e) {
    std::cerr<<(isFrame(frame)?items[frame].name:"No frame")<<" "<<e.what()<<'\n';
    return 1;
}
